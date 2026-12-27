// Testumgebung am PC, siehe docs/TESTUMGEBUNG.md. Nur für Linux im Container, die Fassungen zum Spielen kennen diese Datei nicht
#include "pruefstand.h"
#include "platform/raylib_kern.h"
#include "ton/ereignis.h"
#include "ton/ruettel.h"
#include "ton/ton.h"
#include "view/view.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <map>
#include <poll.h>
#include <raylib.h>
#include <rlgl.h>
#include <set>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>
#include <vector>
using namespace sim;
static int zahlAus(const char* name, int sonst, int von, int bis) {
    const char* v = getenv(name);
    return std::clamp(v && *v ? atoi(v) : sonst, von, bis);
}
static std::string komma(int takte) {  // Sekunden mit einer Stelle
    char z[32];
    snprintf(z, sizeof z, "%d,%d", takte / TAKT, takte % TAKT * 10 / TAKT);
    return z;
}
// Startet das Minispiel. menschen: so viele Helden gelten als echte Spieler, die übrigen sind Computerfreunde
static void starte(Welt& w, const Werte& werte, const LevelPlan& plan, int platz, int spieler, int menschen, int stufe) {
    std::array<int, 4> wer{-1, -1, -1, -1};
    for (int i = 0; i < spieler; i++) wer[size_t(i)] = i;
    for (int i = 0; i < 4; i++) viewArt[i] = i < menschen;
    w.starteLevel(werte, plan, Stufe(stufe), wer, 11);
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[size_t(i)];
        p.gelernt = p.aktiv, p.wahl = 0, p.computer = p.aktiv && i >= menschen;
    }
    w.nurSpielen(platz, true);
    viewKamera(w, true);
}
static Image schirm() {  // was gerade im Fenster steht, immer 1280 x 720
    rlDrawRenderBatchActive(), kernAnzeigeFertig();
    Image b = LoadImageFromScreen();
    if (b.width != 1280 || b.height != 720) ImageResize(&b, 1280, 720);
    return b;
}
static bool speichere(const Image& b, const std::string& pfad) {  // erst fertig schreiben, dann umbenennen: Niemand liest ein halbes Bild
    const std::string neu = pfad + ".neu.png";
    return ExportImage(b, neu.c_str()) && !rename(neu.c_str(), pfad.c_str());
}

// ---------- Spielkabine ----------
// Was ein Kind am eigenen Helden hört. Nur eindeutige Klänge, der Rest ist Untermalung
static const std::map<ton::K, const char*> KLANG{
    {ton::K::Richtig, "Bling! (richtig)"}, {ton::K::Daneben, "Möp (falsch)"}, {ton::K::Schmerz, "Autsch"}, {ton::K::Treffer, "Zack"}, {ton::K::Wucht, "Wumm"},
    {ton::K::Rums, "Rums"}, {ton::K::Block, "Klonk"}, {ton::K::PerfekterBlock, "Kling"}, {ton::K::Kling, "Kling"}, {ton::K::Blase, "Blubb"}, {ton::K::Befreit, "Plopp"},
    {ton::K::Geholt, "Pling"}, {ton::K::Sternchen, "Pling"}, {ton::K::Stueck, "Pling"}, {ton::K::Heilung, "Pling"}, {ton::K::Kick, "Kick"}, {ton::K::Hopp, "Hopp"},
    {ton::K::Platsch, "Platsch"}, {ton::K::Leer, "Pfft"}, {ton::K::Bereit, "Ding"}, {ton::K::Voll, "Ding"}, {ton::K::Schwung, "Wusch"}, {ton::K::Glocke, "Dong"}, {ton::K::Splittern, "Klirr"}};
static std::vector<std::string> gehoert;
static void merkeKlang(ton::K k) {
    if (auto q = KLANG.find(k); q != KLANG.end() && std::find(gehoert.begin(), gehoert.end(), q->second) == gehoert.end()) gehoert.push_back(q->second);
}
struct Griff {  // so lange werden diese Tasten zusammen gehalten
    int takte = 4;
    Eingabe e;
};
constexpr int GRIFF_MAX = 300;  // fünf Sekunden blind sind für jedes Spiel genug
// „20:rechts 3:B+rechts A". Gibt zurück, was nicht zu verstehen war
static std::string lies(const std::string& t, std::vector<Griff>& g) {
    static const std::map<std::string, V2> RICHTUNG{{"links", {-1, 0}}, {"rechts", {1, 0}}, {"hoch", {0, -1}}, {"runter", {0, 1}}, {"oben", {0, -1}}, {"unten", {0, 1}}};
    std::stringstream ss(t);
    int alle = 0;
    for (std::string wort; ss >> wort;) {
        Griff q;
        std::string tasten = wort;
        if (const size_t d = wort.find(':'); d != wort.npos) {
            q.takte = atoi(wort.substr(0, d).c_str()), tasten = wort.substr(d + 1);
            if (q.takte < 1) return wort;
        }
        for (char& c : tasten)
            if (c == '-') c = '+';  // rechts-hoch
        std::stringstream st(tasten);
        for (std::string k; std::getline(st, k, '+');) {
            if (k.empty() || k == "nichts" || k == "warte") continue;
            if (auto r = RICHTUNG.find(k); r != RICHTUNG.end()) q.e.weg = q.e.weg + r->second;
            else if (k == "A") q.e.angriff = q.e.ok = true;
            else if (k == "B") q.e.hoch = true;
            else if (k == "X") q.e.spezial = true;
            else if (k == "Y") q.e.hilf = true;
            else if (k == "R") q.e.renn = true;
            else if (k == "L") q.e.fix = true;
            else if (k == "ZL") q.e.abwehr = true;
            else if (k == "ZR") q.e.item = true;
            else if (isdigit((unsigned char)k[0]) && atoi(k.c_str()) <= 360 && (k.find("grad") != k.npos || k.find("°") != k.npos)) {
                const float a = float(atoi(k.c_str())) * PI / 180;  // 0 rechts, 90 hoch
                q.e.weg = {cosf(a), -sinf(a)};
            } else
                return wort;
        }
        if (laenge(q.e.weg) > 1) q.e.weg = norm(q.e.weg);
        if ((alle += q.takte) > GRIFF_MAX) return "zu lang, höchstens " + std::to_string(GRIFF_MAX) + " Takte auf einmal";
        g.push_back(q);
    }
    return g.empty() ? "leerer Befehl" : "";
}
int pruefKabine(const Werte& werte, const LevelPlan& plan, int platz, const std::string& name, const std::string& ausgabe) {
    const char* wie = getenv("KABINE");
    const std::string ordner = ausgabe + "kabine-" + (wie && *wie ? wie : "probe") + "/", befehle = ordner + "befehl", antwortDatei = ordner + "antwort.txt";
    mkdir(ordner.c_str(), 0775);
    unlink(antwortDatei.c_str()), unlink(befehle.c_str());
    if (mkfifo(befehle.c_str(), 0664)) return perror("befehl"), 1;
    FILE* verlauf = fopen((ordner + "verlauf.txt").c_str(), "w");
    if (!verlauf) return perror("verlauf"), 1;
    const int spieler = zahlAus("SPIELER", 1, 1, 4), stufe = zahlAus("STUFE", 1, 0, 3);
    fprintf(verlauf, "# %s spieler %d stufe %d\n", name.c_str(), spieler, stufe), fflush(verlauf);
    static Welt w;
    const Einstellung e;
    starte(w, werte, plan, platz, spieler, 1, stufe);
    ton::hoert = merkeKlang;
    ruettel::still();
    int gespielt = 0, bildNr = 0, nachher = 0;
    float zittert = 0;
    const auto takt = [&](const Eingabe& ich) {
        std::array<Eingabe, 4> ein{};
        ein[0] = ich;
        for (int i = 1; i < spieler; i++) ein[size_t(i)] = computerspieler(w, i, .55f);
        w.tick(ein), viewEreignisse(w), viewTakt(w);
        // nur was am eigenen Helden geschieht, wird zu Wörtern
        auto alle = w.ereignisse;
        std::erase_if(w.ereignisse, [&](auto& q) {
            const float weit = laenge(q.pos - w.sp[0].pos);
            for (int i = 1; i < spieler; i++)
                if (laenge(q.pos - w.sp[size_t(i)].pos) < weit) return true;
            return weit > 1.6f;
        });
        tonEreignisse(w, viewMitte());
        std::swap(w.ereignisse, alle);
        if (const int a = std::exchange(viewAntwort, 0)) merkeKlang(a & 1 ? ton::K::Richtig : ton::K::Daneben);
        ruettel::takt(w);
        const auto r = ruettel::werte()[0];
        zittert = std::max({zittert, r.tief, r.hoch});
    };
    const auto vorbei = [&] { return w.gewonnen || w.verloren || w.kampfZahl > platz; };
    // hinein bis kurz nach dem Anfang, dort zeigt das Spiel die Tafel. Der eigene Held steht dabei still
    for (int t = 0; t < 900 && w.kampf != platz; t++) takt(t < 300 ? Eingabe{} : computerspieler(w, 0, .5f));
    for (int t = 0; t < 45; t++) takt({});
    const auto szene = [&](bool tafel) {
        Image b{};
        for (int i = 0; i < 2; i++) {  // Überblendungen brauchen ein zweites Bild
            if (!i && !tafel) continue;
            BeginDrawing();
            viewRuhig = tafel, viewZeichne(w, e, true), viewRuhig = false;
            if (const int nr = tafelNr(w); tafel && nr) viewTafel(w, nr, 2);
            if (i) b = schirm();
            EndDrawing();
        }
        return b;
    };
    const auto antworte = [&](int nr, const std::string& t) {
        const std::string neu = antwortDatei + ".neu";
        if (FILE* f = fopen(neu.c_str(), "w")) fprintf(f, "%d\n%s\n", nr, t.c_str()), fclose(f), rename(neu.c_str(), antwortDatei.c_str());
    };
    const auto tafelBild = [&] {
        Image b = szene(true);
        speichere(b, ordner + "bild.png"), UnloadImage(b);
        return std::string(tafelNr(w) ? "Das ist die Tafel vor dem Spiel. Danach geht es los." : "Zu diesem Augenblick gibt es keine Tafel.");
    };
    gehoert.clear(), zittert = 0;
    antworte(0, tafelBild() + " Du bist Spieler 1, dein Feld ist unten links.");
    const int rohr = open(befehle.c_str(), O_RDWR | O_NONBLOCK);
    std::string rest;
    while (true) {
        size_t ende = rest.find('\n');
        while (ende == rest.npos) {
            pollfd p{rohr, POLLIN, 0};
            if (poll(&p, 1, 45 * 60 * 1000) <= 0) return fclose(verlauf), 0;  // vergessen worden
            char z[512];
            const ssize_t n = read(rohr, z, sizeof z);
            if (n > 0) rest.append(z, size_t(n));
            ende = rest.find('\n');
        }
        std::stringstream zeile(rest.substr(0, ende));
        rest.erase(0, ende + 1);
        int nr = 0;
        std::string was, tasten;
        zeile >> nr >> was, std::getline(zeile, tasten);
        if (was == "ende") {
            antworte(nr, "Beendet.");
            break;
        }
        if (was == "tafel") {
            antworte(nr, tafelBild());
            continue;
        }
        std::vector<Griff> g;
        if (const std::string f = was == "spiel" ? lies(tasten, g) : was; !f.empty()) {
            antworte(nr, "Nicht verstanden: " + f + ". Es ist keine Zeit vergangen.");
            continue;
        }
        if (vorbei() && nachher > 150) {
            antworte(nr, "Das Spiel ist vorbei.");
            continue;
        }
        int alle = 0, t = 0, wo = 0;
        for (auto& q : g) alle += q.takte;
        const int ab = gespielt;
        gehoert.clear();
        std::array<Image, 4> b{};
        std::array<int, 4> wann{};
        std::string fuehlt;  // vor diesen Bildern rüttelte es
        float stark = 0;
        for (auto& q : g)
            for (int n = 0; n < q.takte; n++) {
                nachher += vorbei(), gespielt += !vorbei();
                zittert = 0;
                takt(q.e);
                stark = std::max(stark, zittert);
                if (zittert > .1f && (fuehlt.empty() || fuehlt.back() != char('1' + wo))) fuehlt += (fuehlt.empty() ? "" : ", ") + std::to_string(wo + 1);
                t++;
                while (wo < 4 && t >= alle * (wo + 1) / 4) {
                    if (wo && wann[size_t(wo) - 1] == gespielt) b[size_t(wo)] = ImageCopy(b[size_t(wo) - 1]);
                    else b[size_t(wo)] = szene(false);
                    wann[size_t(wo++)] = gespielt;
                }
            }
        bildNr++;
        std::array<Texture2D, 4> tex{};
        for (size_t i = 0; i < 4; i++) tex[i] = LoadTextureFromImage(b[i]), SetTextureFilter(tex[i], TEXTURE_FILTER_BILINEAR), UnloadImage(b[i]);
        BeginDrawing();
        ClearBackground({24, 20, 36, 255});
        for (int i = 0; i < 4; i++) {
            const bool gross = i == 3;
            const Rectangle r = gross ? Rectangle{320, 0, 960, 540} : Rectangle{0, i * 180.f, 318, 178};
            DrawTexturePro(tex[size_t(i)], {0, 0, 1280, 720}, r, {}, 0, WHITE);
            DrawRectangleRounded({r.x + 4, r.y + 4, gross ? 104.f : 30.f, 30}, .4f, 6, {24, 20, 36, 220});
            viewText(gross ? "4: jetzt" : TextFormat("%d", i + 1), r.x + (gross ? 56.f : 19.f), r.y + 6, 25, {255, 230, 120, 255}, 1);
        }
        const std::string kopf = "Bild " + std::to_string(bildNr) + "   " + komma(gespielt) + " Sekunden gespielt" + (vorbei() ? "   Das Spiel ist vorbei." : "");
        viewText(kopf.c_str(), 12, 548, 28, WHITE);
        Image fertig = schirm();
        EndDrawing();
        for (auto& q : tex) UnloadTexture(q);
        ImageCrop(&fertig, {0, 0, 1280, 584});
        speichere(fertig, ordner + "bild.png"), UnloadImage(fertig);
        std::string hoert;
        for (auto& q : gehoert) hoert += (hoert.empty() ? "" : ", ") + q;
        const std::string text = kopf + (hoert.empty() ? "" : "   Gehört: " + hoert) + (fuehlt.empty() ? "" : std::string("   Gespürt: ") + (stark > .45f ? "starkes" : "leichtes") + " Rütteln vor Bild " + fuehlt);
        fprintf(verlauf, "%d-%d |%s | %s\n", ab, gespielt, tasten.c_str(), text.c_str()), fflush(verlauf);
        antworte(nr, text);
    }
    fclose(verlauf), close(rohr), unlink(befehle.c_str());
    return 0;
}

// ---------- Bild-Zeugnis ----------
constexpr int B = 1280, H = 720, MASS_JE = 30, TEXT_JE = 3;
constexpr const char* DAVOR[3] = {"Zeichen und Texte", "Mitspieler", "Dinge"};
struct Sicht {  // ein Held in einem Augenblick
    int ganz = 0, zu_sehen = 0;  // Bildpunkte: allein und im fertigen Bild
    Rectangle kasten{};          // um die ganze Figur
    std::array<int, 3> davor{};  // was die übrigen verdeckt: Zeichen und Texte, Mitspieler, Dinge
    float nah = 9;               // Abstand zum nächsten Mitspieler in Figurenbreiten
    float anteil() const { return ganz ? float(zu_sehen) / float(ganz) : zu_sehen > 60 ? 1.f : 0.f; }
};
static bool anders(const unsigned char* a, const unsigned char* b) { return std::max({abs(a[0] - b[0]), abs(a[1] - b[1]), abs(a[2] - b[2])}) > 24; }
static Sicht vergleiche(const Image& mit, const Image& ohne, const Image& blank, const std::array<Image, 4>& masken, int i) {
    const auto *m = (const unsigned char*)mit.data, *o = (const unsigned char*)ohne.data, *l = (const unsigned char*)blank.data, *k = (const unsigned char*)masken[size_t(i)].data;
    Sicht s;
    int a = B, b = -1, c = H, d = -1, frei = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < B; x++) {
            const size_t q = size_t(y * B + x) * 4;
            const bool drin = k[q] > 127, weg = anders(m + q, o + q);
            frei += weg;
            if (!drin) continue;
            s.ganz++, s.zu_sehen += weg;
            if (!weg) {
                int was = anders(m + q, l + q) ? 0 : 2;
                for (int j = 0; j < 4 && was == 2; j++)
                    if (auto& h = masken[size_t(j)]; j != i && h.data && ((const unsigned char*)h.data)[q] > 127) was = 1;
                s.davor[size_t(was)]++;
            }
            a = std::min(a, x), b = std::max(b, x), c = std::min(c, y), d = std::max(d, y);
        }
    if (s.ganz) s.kasten = {float(a), float(c), float(b - a + 1), float(d - c + 1)};
    else s.zu_sehen = frei;  // steckt in etwas anderem, etwa im Schneemann
    return s;
}
static float flaeche(Rectangle r) { return r.width * r.height; }
static float deckung(Rectangle a, Rectangle b) {  // so viel vom kleineren liegt unter dem anderen
    const float k = std::min(flaeche(a), flaeche(b));
    return k > 0 ? flaeche(GetCollisionRec(a, b)) / k : 0;
}
static float mitte(std::vector<float> v) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}
struct Wort {  // ein Text in einem Bild
    std::string t;       // Ziffern als #, damit eine Uhr ein einziger Text bleibt
    Rectangle r;         // nur die Buchstaben, ohne den Rand der Zeile
    int woerter = 0;
    bool ausruf = false;  // „Treffer!" versteht man auch im Vorbeiflitzen
};
static Wort wort(const TextSpur& s) {
    Wort q;
    bool in = false;
    int buchstaben = 0;
    for (char c : s.t) {
        if (isdigit((unsigned char)c)) {
            if (q.t.empty() || q.t.back() != '#') q.t += '#';
        } else
            q.t += c;
        const bool b = isalpha((unsigned char)c) || (c & 0x80);
        buchstaben += b;
        if (b && !in) q.woerter++;
        in = b || c == '\'';
    }
    if (buchstaben < 3) q.woerter = 0;
    q.ausruf = q.woerter <= 2;
    q.r = {s.r.x, s.r.y + s.r.height * .16f, s.r.width, s.r.height * .66f};
    return q;
}
struct Dauer {  // wie lange etwas am Stück zu sehen war
    int ab = -1, zuletzt = -99, laengste = 0, summe = 0, mal = 0, laengsteAb = 0;
    void sieh(int t, int luecke) {
        if (t - zuletzt > luecke) ab = t, mal++;
        else summe += t - zuletzt;
        zuletzt = t;
        if (t - ab > laengste) laengste = t - ab, laengsteAb = ab;
    }
};
int pruefZeugnis(const Werte& werte, const LevelPlan& plan, int platz, const std::string& name, const std::string& ausgabe) {
    const int spieler = zahlAus("SPIELER", 2, 1, 4), stufe = zahlAus("STUFE", 1, 0, 3);
    const bool alles = zahlAus("ALLES", 0, 0, 1);  // jede Messung einzeln
    static Welt w;
    starte(w, werte, plan, platz, spieler, spieler, stufe);
    const std::string kurz = name + "-" + std::to_string(spieler) + "p";
    Einstellung mess, schoen;
    mess.schatten = mess.unschaerfe = false, mess.aufloesung = 1, mess.proben = 0, schoen.proben = 0;
    kernAnzeige(0);
    std::array<std::vector<Sicht>, 4> sicht;
    std::vector<int> wann;
    std::map<std::string, Dauer> texte, raus;
    std::map<std::string, Wort> kennt;
    std::map<std::pair<std::string, std::string>, Dauer> paare, aufHeld;
    Dauer viele;
    std::string vieleText;
    std::vector<TextSpur> spur;
    const auto male = [&](const Einstellung& e, bool anzeige = true) {
        BeginDrawing();
        viewZeichne(w, e, anzeige);
        Image b = schirm();
        EndDrawing();
        return b;
    };
    float schlimm[2] = {.35f, .2f};  // erst ab hier lohnt sich ein Bild
    const auto beweis = [&](int art, float wie, const std::vector<Rectangle>& wo) {
        if (wie <= schlimm[art] + .02f) return;
        schlimm[art] = wie;
        viewMessung = false;
        Image b = male(schoen);
        for (auto& r : wo) ImageDrawRectangleLinesEx(&b, {r.x - 5, r.y - 5, r.width + 10, r.height + 10}, 3, RED);
        speichere(b, ausgabe + "zeugnis-" + kurz + (art ? "-text.png" : "-figur.png")), UnloadImage(b);
    };
    int im = 0;
    float davor = 0;  // ein Beweisbild nur von dem, was andauert, nicht von einer einzelnen Staubwolke
    for (int t = 0; t < TAKT * 240 && !w.gewonnen && !w.verloren && w.kampfZahl <= platz; t++) {
        std::array<Eingabe, 4> ein{};
        // Beim Nachdenken sind alle Computer: Sonst lassen sie den Menschen den Vortritt, und keiner fängt an. Das Bild zeigt sie als Menschen, mit allen Zeichen
        for (auto& p : w.sp) p.computer = p.aktiv;
        for (int i = 0; i < spieler; i++) ein[size_t(i)] = computerspieler(w, i, .7f);
        for (auto& p : w.sp) p.computer = false;
        w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
        if (w.kampf != platz) continue;
        im++;
        if (im < 45) continue;  // bis dahin steht im Spiel die Tafel davor
        if (im % TEXT_JE == 0) {
            spur.clear(), viewTextSpur = &spur, viewNurAnzeige = true;
            BeginDrawing();
            ClearBackground(BLACK);
            viewZeichne(w, mess, true);
            EndDrawing();
            viewTextSpur = nullptr, viewNurAnzeige = false;
            std::vector<Wort> da;
            for (auto& s : spur)
                if (s.deckt >= 140 && std::any_of(s.t.begin(), s.t.end(), [](char c) { return isalnum((unsigned char)c) || c & 0x80; })) da.push_back(wort(s));
            std::set<std::string> saetze;
            for (auto& q : da) {
                kennt[q.t] = q, texte[q.t].sieh(im, 2 * TEXT_JE);
                if (q.woerter >= 3 && q.r.y < 620) saetze.insert(q.t);
                if (q.woerter && (q.r.x < -4 || q.r.x + q.r.width > B + 4 || q.r.y < -4 || q.r.y + q.r.height > H + 4)) raus[q.t].sieh(im, 2 * TEXT_JE);
            }
            if (saetze.size() > 3) {
                viele.sieh(im, 2 * TEXT_JE), vieleText.clear();
                for (auto& q : saetze) vieleText += (vieleText.empty() ? "" : " / ") + q;
            }
            for (size_t a = 0; a < da.size(); a++)
                for (size_t b = a + 1; b < da.size(); b++) {
                    const Wort &p = da[a], &q = da[b];
                    if (p.t == q.t || (!p.woerter && !q.woerter)) continue;
                    if (const float wie = deckung(p.r, q.r); wie > .25f) {
                        auto& d = paare[{std::min(p.t, q.t), std::max(p.t, q.t)}];
                        d.sieh(im, 2 * TEXT_JE);
                        if (im - d.ab == 45) beweis(1, wie, {p.r, q.r});
                    }
                }
        }
        if (im % (im < TAKT * 45 ? MASS_JE : 2 * MASS_JE)) continue;
        viewMessung = true;
        Image blank = male(mess, false), ganz = male(mess);
        std::array<Image, 4> maske{};
        for (int i = 0; i < spieler; i++) {
            BeginDrawing();
            viewMaske(i);
            maske[size_t(i)] = schirm();
            EndDrawing();
        }
        std::array<Sicht, 4> s;
        for (int i = 0; i < spieler; i++) {
            viewOhne = 1 << i;
            Image ohne = male(mess);
            s[size_t(i)] = vergleiche(ganz, ohne, blank, maske, i);
            UnloadImage(ohne);
        }
        for (auto& q : maske)
            if (q.data) UnloadImage(q);
        viewOhne = 0, viewMessung = false;
        UnloadImage(ganz), UnloadImage(blank);
        std::vector<Rectangle> wo;
        float schlecht = 0;
        for (int i = 0; i < spieler; i++) {
            auto& a = s[size_t(i)];
            for (int j = 0; j < spieler; j++)
                if (auto& b = s[size_t(j)]; i != j && a.ganz && b.ganz)
                    a.nah = std::min(a.nah, std::hypot(a.kasten.x + a.kasten.width / 2 - b.kasten.x - b.kasten.width / 2, a.kasten.y + a.kasten.height / 2 - b.kasten.y - b.kasten.height / 2) / std::max(1.f, (a.kasten.width + b.kasten.width) / 2));
            sicht[size_t(i)].push_back(a);
            const float v = 1 - a.anteil() + (a.nah < 1 ? .3f : 0);
            schlecht += v;
            if (v > .5f) wo.push_back(a.kasten);
            if (a.ganz)
                for (auto& q : spur) {
                    const Wort x = wort(q);
                    if (q.deckt >= 140 && x.woerter && flaeche(GetCollisionRec(x.r, a.kasten)) > .3f * flaeche(a.kasten)) aufHeld[{x.t, std::to_string(i + 1)}].sieh(im, 2 * MASS_JE);
                }
        }
        wann.push_back(im);
        if (!wo.empty()) beweis(0, std::min(davor, schlecht / float(spieler)), wo);
        davor = schlecht / float(spieler);
        if (alles) {
            printf("%5d", im);
            for (int i = 0; i < spieler; i++) printf(" | %3.0fpx %3.0f%% nah %.1f", s[size_t(i)].kasten.height, 100 * s[size_t(i)].anteil(), std::min(9.f, s[size_t(i)].nah));
            puts("");
        }
    }
    // ---------- Urteil
    const float n = std::max(1.f, float(wann.size()));
    std::vector<std::string> rot, gelb;
    const auto prozent = [](float f) { return std::to_string(int(std::lround(f * 100))) + " %"; };
    std::string zahlen;
    struct Figur { float wie; bool rot; std::string t; };
    std::vector<Figur> figur;
    int verstecke = 0, engste = 0;
    for (int i = 0; i < spieler; i++) {
        std::vector<float> hoch, frei;
        float weg = 0, halb = 0, eng = 0;
        std::array<int, 3> davor{};
        for (auto& s : sicht[size_t(i)]) {
            if (s.ganz) hoch.push_back(s.kasten.height);
            frei.push_back(s.anteil());
            weg += s.anteil() < .1f, halb += s.anteil() < .5f, eng += s.nah < 1;
            for (size_t q = 0; q < 3 && s.anteil() < .5f; q++) davor[q] += s.davor[q];
        }
        weg /= n, halb /= n, eng /= n;
        const std::string wer = "Held " + std::to_string(i + 1);
        char z[160];
        snprintf(z, sizeof z, "  %s: %.0f Punkte hoch, frei %.0f %%, mehr als halb verdeckt %.0f %%, unsichtbar %.0f %%, im Knäuel %.0f %%\n", wer.c_str(), mitte(hoch), 100 * mitte(frei), 100 * halb, 100 * weg, 100 * eng);
        zahlen += z;
        const std::string wovon = std::string(", meist ") + DAVOR[std::max_element(davor.begin(), davor.end()) - davor.begin()] + " davor";
        verstecke += halb >= .8f, engste += eng >= .8f;
        // Grenzen: an der Steinkugel in 0.71.0 und 0.71.1 geprüft, siehe docs/TESTUMGEBUNG.md
        if (halb >= .33f || weg >= .15f) figur.push_back({halb + weg, true, wer + " mehr als halb verdeckt " + prozent(halb) + (weg >= .04f ? ", unsichtbar " + prozent(weg) : "") + " der Zeit" + wovon});
        else if (halb >= .2f || weg >= .08f) figur.push_back({halb + weg, false, wer + " mehr als halb verdeckt " + prozent(halb) + (weg >= .04f ? ", unsichtbar " + prozent(weg) : "") + " der Zeit" + wovon});
        if (const float h = mitte(hoch); h > 0 && h < 50) (h < 36 ? rot : gelb).push_back(wer + " nur " + std::to_string(int(h)) + " Punkte hoch");
    }
    if (verstecke == spieler || plan.kampf[size_t(platz)].spiel == SA::Busch) gelb.push_back("alle Figuren fast immer verdeckt: gewolltes Versteck?");  // im Gebüsch zum Beispiel
    else for (auto& q : figur) (q.rot ? rot : gelb).push_back(q.t);
    if (engste) gelb.push_back(std::to_string(engste) + " Helden fast immer im Knäuel");
    // Texte. Was am Schluss abbricht oder schon vor der Tafel dastand, zählt nicht. Oft wiederholt kann man es auch stückweise lesen
    const auto still = [&](const Dauer& d) { return d.laengsteAb < 50 || im - d.zuletzt < 12; };
    std::vector<std::pair<int, std::string>> liste;
    const auto melde = [&](std::vector<std::string>& wohin, size_t hoechstens) {  // die schlimmsten zuerst, der Rest nur als Zahl
        std::sort(liste.rbegin(), liste.rend());
        for (size_t q = 0; q < liste.size() && q < hoechstens; q++) wohin.push_back(liste[q].second);
        if (liste.size() > hoechstens) wohin.push_back("und " + std::to_string(liste.size() - hoechstens) + " weitere davon");
        liste.clear();
    };
    const auto takt = [](int t) { return " (Takt " + std::to_string(t) + ")"; };
    bool langeUeber = false;
    const auto nenne = [](const std::string& t) { return t == "#" ? std::string("eine Zahl") : t.size() == 1 ? "Taste " + t : "„" + t + "“"; };  // Zahl: oft die Nummer über einem Helden
    for (auto& [p, d] : paare) {
        const int woerter = std::max(kennt[p.first].woerter, kennt[p.second].woerter), beide = std::min(kennt[p.first].woerter, kennt[p.second].woerter);
        if (d.laengste < (woerter >= 3 && beide ? 45 : 90)) continue;
        langeUeber |= woerter >= 3 && beide && d.laengste >= 120;
        liste.push_back({d.laengste, "Texte übereinander " + komma(d.laengste) + " s: " + nenne(p.first) + " und " + nenne(p.second) + takt(d.laengsteAb)});
    }
    melde(langeUeber ? rot : gelb, 3);
    for (auto& [t, d] : raus)
        if (d.laengste >= 20) liste.push_back({d.laengste, "Text ragt hinaus " + komma(d.laengste) + " s: „" + t + "“" + takt(d.laengsteAb)});
    melde(gelb, 2);
    for (auto& [p, d] : aufHeld)
        if (d.laengste >= 60) liste.push_back({d.laengste, "Text auf Held " + p.second + " " + komma(d.laengste) + " s: „" + p.first + "“" + takt(d.laengsteAb)});
    melde(gelb, 2);
    for (auto& [t, d] : texte)
        if (const int soll = std::max(60, 24 * kennt[t].woerter); !kennt[t].ausruf && !still(d) && d.laengste < soll * 6 / 10 && d.summe < 3 * soll)
            liste.push_back({soll - d.laengste, "zu kurz " + komma(d.laengste) + " statt " + komma(soll) + " s: „" + t + "“" + takt(d.laengsteAb)});
    melde(gelb, 3);
    if (viele.laengste >= 60) gelb.push_back(komma(viele.laengste) + " s mehr als drei Hinweise zugleich" + takt(viele.laengsteAb) + ": " + vieleText);
    const std::string farbe = !rot.empty() ? "ROT" : !gelb.empty() ? "GELB" : "GRÜN";
    printf("ZEUGNIS %s %d Spieler, %s Sekunden: %s", name.c_str(), spieler, komma(im).c_str(), farbe.c_str());
    for (auto* l : {&rot, &gelb})
        for (auto& q : *l) printf(" | %s", q.c_str());
    printf("\n%s", zahlen.c_str());
    return 0;
}
