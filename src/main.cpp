// Ablauf: Menü -> Karte -> Spiel -> Karte. Dazu Messung (Konsole) und Bilder (PC).
#include "platform/platform.h"
#include "pruefstand.h"
#include "stand/aufnahme.h"
#include "stand/stand.h"
#include "ton/ereignis.h"
#include "ton/ruettel.h"
#include "ton/ton.h"
#include "view/view.h"
#include <sstream>
#include <utility>
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include "platform/raylib_kern.h"
#include <raylib.h>
#include <rlgl.h>
#include <stdexcept>
using namespace sim;
enum class Bildschirm { Titel, Menue, Karte, Dorf, Laden, Vorher, Spiel, Nachher, Ergebnis, Spiele, SpielStufen, SpielErgebnis, Arena, ArenaErgebnis, Optionen, Messung, Erfolge, Kammer, Lernt };
// Je Ort drei Sekunden mit jeder Einstellung. einzeln: nach jedem Malschritt auf die Grafik warten und die Zeiten notieren
struct MessPunkt {
    const char *name, *ort;  // Level, leer: 20 Gegner auf dem Kampfplatz
    Einstellung e;
    int anzeige;
    bool einzeln;
    int takt;  // siehe pfTakt
};
static const MessPunkt MESS[] = {{"einzeln-2", "S-1", {true, true, 1, 2}, 0, true, 0},
                                 {"2-307", "S-1", {true, true, 1, 2}, 0, false, 0},
                                 {"0-384", "S-1", {true, true, 1, 0}, 0, false, 1},
                                 {"2-384", "S-1", {true, true, 1, 2}, 0, false, 1},
                                 {"4-4-384", "S-1", {true, true, 1, 4}, 4, false, 1},
                                 {"0-460", "S-1", {true, true, 1, 0}, 0, false, 2},
                                 {"2-460", "S-1", {true, true, 1, 2}, 0, false, 2},
                                 {"4-4-460", "S-1", {true, true, 1, 4}, 4, false, 2},
                                 {"einzeln-2", "1-2", {true, true, 1, 2}, 0, true, 0},
                                 {"2-307", "1-2", {true, true, 1, 2}, 0, false, 0},
                                 {"0-384", "1-2", {true, true, 1, 0}, 0, false, 1},
                                 {"2-384", "1-2", {true, true, 1, 2}, 0, false, 1},
                                 {"4-4-384", "1-2", {true, true, 1, 4}, 4, false, 1},
                                 {"0-460", "1-2", {true, true, 1, 0}, 0, false, 2},
                                 {"2-460", "1-2", {true, true, 1, 2}, 0, false, 2},
                                 {"4-4-460", "1-2", {true, true, 1, 4}, 4, false, 2},
                                 {"einzeln-2", "", {true, true, 1, 2}, 0, true, 0},
                                 {"2-307", "", {true, true, 1, 2}, 0, false, 0},
                                 {"0-384", "", {true, true, 1, 0}, 0, false, 1},
                                 {"2-384", "", {true, true, 1, 2}, 0, false, 1},
                                 {"4-4-384", "", {true, true, 1, 4}, 4, false, 1},
                                 {"0-460", "", {true, true, 1, 0}, 0, false, 2},
                                 {"2-460", "", {true, true, 1, 2}, 0, false, 2},
                                 {"4-4-460", "", {true, true, 1, 4}, 4, false, 2}};
static std::vector<std::pair<std::string, double>> messZeit;  // Malschritt, Sekunden
static double messUhr = 0;
static bool messTakt = false;
static void messSpur(const char* was) {
    kernWarte();
    const double t = GetTime();
    auto q = std::find_if(messZeit.begin(), messZeit.end(), [&](auto& x) { return x.first == was; });
    if (q == messZeit.end()) q = messZeit.insert(q, {was, 0});
    q->second += t - messUhr, messUhr = t;
}
// Von schön bis schnell. Schafft die Konsole die 60 Bilder nicht, geht es von selbst eine Stufe weiter
struct Guete {
    float fein;
    int proben, anzeige;  // Glättung der Welt, Glättung von Schrift und Zeichen
};
static const std::vector<Guete> GUETE[2] = {{{1, 4, 4}, {1, 4, 0}, {1, 2, 0}, {1, 0, 0}, {.85f, 0, 0}},  // in der Hand
                                            {{1.5f, 4, 4}, {1.5f, 2, 4}, {1.5f, 2, 0}, {1.25f, 2, 0}, {1, 2, 0}, {1, 0, 0}}};
constexpr int MESSZEIT = 3;

static Werte werte;
static std::map<std::string, LevelPlan> alleLevel;  // nach Nummer, nur die schon gebauten
static Karte karte;
static LevelPlan plan;  // das gewählte
static LevelPlan dorfPlan;
static_assert(KOSTUEME == stand::KLEIDER);
static void schreibe(const char* datei, const char* zeile, bool neu = false) {
    FILE* f = fopen((std::string(PF_AUSGABE) + datei).c_str(), neu ? "w" : "a");
    if (f) {
        fputs(zeile, f);
        fclose(f);
    }
}
static std::string liesDatei(const std::string& pfad) {
    std::string t;
    char z[256];
    if (FILE* f = fopen(pfad.c_str(), "rb")) {
        for (size_t n; (n = fread(z, 1, sizeof z, f)) > 0;) t.append(z, n);
        fclose(f);
    }
    return t;
}
static bool schreibDatei(const std::string& pfad, const std::string& t) {
    FILE* f = fopen(pfad.c_str(), "wb");
    if (!f) return false;
    const bool gut = fwrite(t.data(), 1, t.size(), f) == t.size();
    return fclose(f) == 0 && gut && liesDatei(pfad) == t;
}
// Heikle Farbprogramme: Steht in probe.txt noch ein Name, ist der letzte Start genau dabei abgestürzt. Der kommt nach
// kaputt.txt, und diese Fassung lässt ihn weg. Eine neue Fassung versucht es wieder.
static bool wagt(const char* was) {
    const std::string probe = std::string(PF_AUSGABE) + "probe.txt";
    if (!was) {
        pfSpur("  ging gut");
        remove(probe.c_str());
        return true;
    }
    char* k = FileExists((std::string(PF_AUSGABE) + "kaputt.txt").c_str()) ? LoadFileText((std::string(PF_AUSGABE) + "kaputt.txt").c_str()) : nullptr;
    const std::string zeile = std::string(PF_FASSUNG) + " " + was + "\n";
    const bool geht = !k || !strstr(k, zeile.c_str());
    if (k) UnloadFileText(k);
    pfSpur((std::string(geht ? "Probe " : "ohne ") + was).c_str());
    if (geht) schreibe("probe.txt", zeile.c_str(), true);
    return geht;
}
constexpr int EDEL_LEVELSTERN = 10, EDEL_SPIELSTERN = 5;  // Diamanten für jeden neuen Stern
static void waehle(const std::string& nummer) {
    plan = alleLevel.at(nummer);
    viewBuehne(&plan);
}
static std::vector<KartenFeld> felder(const stand::Stand& s) {
    std::vector<KartenFeld> f;
    bool offen = true;  // das erste Level ist immer offen, jedes weitere nach dem davor
    for (auto& q : karte.stationen) {
        KartenFeld k{q.nummer, q.name};
        auto l = alleLevel.find(q.nummer);
        auto g = s.level.find(q.nummer);
        k.gebaut = l != alleLevel.end();
        if (q.nummer == "7-1" || q.nummer == "8-1" || q.nummer == "9-1") {  // davor steht ein Sterntor
            const int nr = q.nummer[0] - '7';
            const auto t = s.torStand(nr);
            k.tor = {true, t.offen, nr, t.sterne, stand::TOR_STERNE[nr], t.schwer, stand::TOR_LEVEL[nr], t.fehlt};
        }
        k.offen = k.gebaut && offen && (!k.tor.da || k.tor.offen);
        if (k.wolke = q.nummer[0] == 'W'; k.wolke) {  // die fünf Wolken gehen in jeder Reihenfolge, das Finale erst mit der ganzen Rüstung
            bool ganz = true;
            for (int t = 0; t < stand::GOLDTEILE; t++) ganz &= s.goldDa(t);
            k.offen = k.gebaut && (q.nummer == "W-6" ? ganz : s.geschafft("9-5")), k.weit = s.wert("wolke_" + q.nummer + "_p", 0);
        }
        if (k.gebaut) {
            k.text = l->second.ziele;
            k.bild = viewZeichen(l->second.sammeln);
        }
        offen = g != s.level.end() && g->second.geschafft;
        if (g != s.level.end()) k.ziele = g->second.ziele, k.stufe = g->second.stufe;
        f.push_back(k);
    }
    return f;
}
// Alle Minispiele in der Reihenfolge des Abenteuers. Wer sie dort geschafft hat, darf sie einzeln spielen
struct MiniSpiel {
    std::string level;
    int platz = 0;
    SA art = SA::Keins;
};
static std::vector<MiniSpiel> miniSpiele() {
    std::vector<MiniSpiel> m;
    for (auto& [nummer, p] : alleLevel)
        for (size_t k = 0; k < p.kampf.size() && !p.arena && !p.wolke; k++)  // die Spaß-Level gehören zur Arena
            if (p.kampf[k].spiel != SA::Keins) m.push_back({nummer, int(k), p.kampf[k].spiel});
    std::stable_partition(m.begin(), m.end(), [](auto& q) { return q.level[0] == 'S'; });  // was gleich offen ist, steht vorn
    return m;
}
// Einträge im Spielstand. Die Zwei: Seit 0.53.0 kosten Fehler etwas und die Strecken sind länger, die alten Rekorde und Sterne wären nicht vergleichbar. Sie stehen noch da, zählen aber nicht mehr
static std::string wertStamm(SA a) { return std::string(spielName(a)) + "_2"; }
static std::string wertName(SA a) { return wertStamm(a) + (wertRegel(a).art == WA::Zeit ? "" : "_p"); }
static std::vector<SpielFeld> spielFelder(const std::vector<MiniSpiel>& m, const stand::Stand& s) {
    std::vector<SpielFeld> f;
    for (auto& q : m) {
        SpielFeld k{int(q.art), q.level[0] == 'S' || s.geschafft(q.level), q.level, {}, {}};
        for (int st = 0; st < STUFEN; st++) k.best[size_t(st)] = s.wert(wertName(q.art), st), k.sterne[size_t(st)] = s.wertAuf(wertStamm(q.art) + "_s", st);  // schwerer geschafft zählt auch leichter
        f.push_back(k);
    }
    return f;
}
static ErfolgBild erfolge(const std::vector<MiniSpiel>& m, const stand::Stand& s, int reiter) {
    ErfolgBild b;
    b.reiter = reiter;
    if (reiter == 0) {
        const auto f = felder(s);
        std::string welt;
        for (size_t i = 0; i < f.size(); i++) {
            if (!f[i].gebaut) continue;
            if (karte.stationen[i].welt != welt) b.zeilen.push_back({"", welt = karte.stationen[i].welt, true, true, {}, {}});
            ErfolgZeile z{f[i].nummer, f[i].name, false, f[i].offen, {}, {}};
            if (auto l = s.level.find(f[i].nummer); l != s.level.end())
                for (int k = 0; k < STUFEN; k++) z.sterne[size_t(k)] = l->second.auf(f[i].wolke ? 0 : k);  // eine Wolke hat nur eine Stufe
            b.zeilen.push_back(z);
        }
    } else if (reiter == 1)
        for (auto& q : spielFelder(m, s)) {
            ErfolgZeile z{"", viewSpielTitel(q.bild), false, q.offen, {}, {}};
            for (size_t k = 0; k < 4; k++) z.sterne[k] = (1 << q.sterne[k]) - 1, z.best[k] = viewRekord(q.bild, q.best[k]);
            b.zeilen.push_back(z);
        }
    else if (reiter == 2)
        for (int k = 0; k < STUFEN; k++) b.wellen[size_t(k)] = s.wertAuf("arena", k);
    else
        for (int k = 1; k <= KOSTUEME; k++) {
            const auto g = s.kleidWeg(k);
            b.kleid[size_t(k)] = {std::min(g.hat, g.soll), g.soll}, b.frei[size_t(k)] = s.kleidFrei(k);
        }
    return b;
}
// Das Dorf, wie es nach diesem Spielstand aussieht: Es wohnt dort, wer schon befreit ist
static LevelPlan dorfJetzt(const stand::Stand& s) {
    LevelPlan p = dorfPlan;
    std::erase_if(p.leute, [&](auto& n) { return !s.geschafft(n.ab); });
    p.ladenDa = p.ladenDa && s.torStand(0).offen;  // Fips kommt aus der Wüste
    for (auto& n : p.leute)  // Hinweise auf Kostüme, die noch fehlen
        if (!n.tipp.empty() && !s.kleidFrei(n.kleid)) n.sagt.push_back(n.tipp);
    if (const auto d = s.best.find("denkmal"); d != s.best.end() && d->second[1] > 20260000)
        for (auto& n : p.leute)
            if (n.wer == "denkmal") n.sagt.push_back(TextFormat("Am %d.%d.%d haben sie Nimbus geholfen.", d->second[1] % 100, d->second[1] / 100 % 100, d->second[1] / 10000));
    return p;
}
// Beim ersten Mal kommen die vier auf den Sockel, mit dem Tag dazu
static void denkmalSetzen(stand::Stand& s, const Welt& w) {
    int wer = 0, tag = 0, mal = 1;
    for (int i = 0; i < 4; i++, mal *= 10)
        if (w.sp[i].aktiv) wer += (int(w.sp[i].held) + 1) * mal;
    for (char c : aufnahme::uhrzeit().substr(0, 10))
        if (c >= '0' && c <= '9') tag = tag * 10 + c - '0';
    s.best["denkmal"] = {wer, tag, 0, 0};
}
static DorfBild dorfStand(const stand::Stand& s) {
    DorfBild d;
    d.noten = std::min(s.noten(), ton::LIEDTEILE * ton::UHRLIEDER);
    d.klangsteine = s.geschafft("1-5") + s.geschafft("2-5") + s.geschafft("3-5") + s.geschafft("4-5") + s.geschafft("5-5") + s.geschafft("6-4") + s.geschafft("7-5") + s.geschafft("8-5") + s.geschafft("9-5");
    for (int k = 0; k <= KOSTUEME; k++) d.frei[k] = s.kleidFrei(k);
    if (const auto q = s.best.find("denkmal"); q != s.best.end())  // vier Stellen, je Platz der Held + 1
        for (int i = 0, n = q->second[0]; i < 4; i++, n /= 10) d.denkmal[size_t(i)] = n % 10 - 1;
    return d;
}
static void bildSpeichern(const char* name) {
    rlDrawRenderBatchActive(), kernAnzeigeFertig();
    Image im = LoadImageFromScreen();
    ExportImage(im, (std::string(PF_AUSGABE) + name + ".png").c_str());
    UnloadImage(im);
}
static void richte(Welt& w, std::array<int, 4> wahl) {  // Richtungen vorgeben, für Bilder und Messung
    for (int i = 0; i < 4; i++) w.sp[i].gelernt = wahl[i] >= 0 || w.sp[i].held == Held::Schnitzer, w.sp[i].wahl = std::max(0, wahl[i]);
}
static void rechne(Welt& w, int takte, float k = .6f) {
    for (int t = 0; t < takte; t++) {
        std::array<Eingabe, 4> e;
        for (int i = 0; i < 4; i++) e[i] = computerspieler(w, i, k);
        if (w.plan.hoehle && w.kampf < 0 && w.brueckeNass.size() > 1 && !w.brueckeNass[1] && w.plan.uferBei(w.sp[0].pos) < 0 && w.sp[0].pos.x > 95) e[0] = {}, e[0].weg = {0, 1};  // einmal hineinplumpsen, sonst gäbe es von Olli kein Bild
        if (!w.quak.empty() && w.quak[0].z == EZ_NACH && w.quak[0].runde == 1 && !w.quak[0].fehler) {  // einmal falsch quaken, sonst gäbe es davon kein Bild
            const int falsch = w.zwei[0].wer[size_t(1 - w.quak[0].folge[0])];
            for (int i = 0; i < 4; i++) e[i].sprung = i == falsch && w.takt % 2;
        }
        w.tick(e);
        viewEreignisse(w);
        viewTakt(w);
    }
}

static void zweimal(const char* n, auto zeichne) {  // Überblendungen brauchen ein zweites Bild
    static const char* const nur = getenv("BILD");  // nur Bilder, deren Name das enthält: spart viel Zeit beim Nachsehen
    if (nur && !strstr(n, nur)) return;
    for (int i = 0; i < 2; i++) {
        BeginDrawing();
        zeichne();
        if (i) bildSpeichern(n);
        EndDrawing();
    }
    printf("%s: %d Dreiecke, %d Aufrufe\n", n, viewDreiecke, viewAufrufe);
}
// Levelkarte am Anfang und mitten im Abenteuer
static int wesenBilder() {  // alle Modelle nebeneinander
    viewBuehne(nullptr);
    zweimal("w-wesen", [&] { viewWesen(); });
    zweimal("w-bande", [&] { viewWesen(true); });
    zweimal("w-kostueme-vorn", [&] { viewKleider(0); });
    zweimal("w-kostueme-hinten", [&] { viewKleider(1); });
    zweimal("w-kostueme-lauf", [&] { viewKleider(2); });
    zweimal("w-besondere-vorn", [&] { viewKleider(3); });
    zweimal("w-besondere-hinten", [&] { viewKleider(4); });
    zweimal("w-besondere-lauf", [&] { viewKleider(5); });
    for (int k = 1; k <= KOSTUEME; k++) zweimal(("w-kleid-" + std::to_string(k)).c_str(), [&] { viewKleider(10 + k); });
    return 0;
}
// Walpfeife, Wolkenflügel und das Fach im Rucksack, mitten in einem alten Level
static void lohnBilder() {
    const auto& plan = alleLevel.at("1-2");
    viewBuehne(&plan);
    Welt w;
    aufnahme::Start q;
    q.level = "1-2", q.lohn = q.taschen = true;
    for (int i = 0; i < 4; i++) q.wer[size_t(i)].held = i, viewKostuem[i] = 0, viewArt[i] = 1;
    aufnahme::aufstellen(w, werte, plan, q);
    for (int i = 0; i < 4; i++) w.sp[i].gelernt = true, w.sp[i].tasche = {2, 1, 0, 0, 1, 0}, w.sp[i].leben = 2;
    auto lauf = [&](int lang, auto tut) {
        for (int t = 0; t < lang; t++) {
            std::array<Eingabe, 4> e;
            tut(e, t), w.tick(e), viewEreignisse(w), viewTakt(w);
        }
        viewKamera(w, true);
    };
    for (int i = 0; i < 9; i++) w.ge[size_t(w.erzeuge(Art(i % 3), w.sp[0].pos + V2{i * 1.5f - 3.f, -3.6f + i % 2}))].z = GZ::Laeuft;
    lauf(12, [](auto& e, int t) { e[0].kreuz = t < 3 ? 3 : -1, e[1].kreuz = t < 3 ? 1 : -1; });
    zweimal("d16-fach", [&] { viewZeichne(w, {}, true); });
    w.sp[0].item = WALPFEIFE;
    int war = 0;
    for (int bis : {34, 62, 86, 130}) {
        lauf(bis - war, [&](auto& e, int t) { e[0].item = war + t < 3; }), war = bis;
        zweimal(("d17-wal-" + std::to_string(bis)).c_str(), [&] { viewZeichne(w, {}, true); });
    }
    lauf(120, [](auto&, int) {});
    lauf(46, [](auto& e, int t) { for (int i = 0; i < 4; i++) e[size_t(i)].hoch = t != 20; });
    zweimal("d18-fluegel", [&] { viewZeichne(w, {}, true); });
    lauf(14, [](auto& e, int) { for (int i = 0; i < 4; i++) e[size_t(i)].hoch = true; });
    zweimal("d18b-fluegel", [&] { viewZeichne(w, {}, true); });
    // Die Zugabe
    const auto& ende = alleLevel.at("W-6");
    size_t nr = 0;
    while (ende.kampf[nr].spiel != SA::Zugabe) nr++;
    viewBuehne(&ende);
    w = {};
    w.starteLevel(werte, ende, Stufe::Mittel, {0, 1, 2, 3}, 5);
    w.kampfZahl = int(nr);
    for (int i = 0; i < 4; i++) w.sp[i].gelernt = true, w.sp[i].computer = true, w.sp[i].pos = ende.kampf[nr].f.mitte() + V2{i * 2.f - 3, 2};
    war = 0;
    for (int bis : {150, 700, 2100, 3300, 3700}) {
        for (; war < bis; war++) {
            std::array<Eingabe, 4> e;
            for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(w, i, .9f);
            w.tick(e), viewEreignisse(w), viewTakt(w), viewKamera(w, war < 2);
        }
        for (auto& q : w.sp) q.computer = false;
        zweimal(("d19-zugabe-" + std::to_string(bis)).c_str(), [&] { viewZeichne(w, {}, true); });
        for (auto& q : w.sp) q.computer = true;
    }
}
static int dorfBilder() {
    stand::Stand s;
    std::array<Platz, 4> p;
    for (int i = 0; i < 4; i++) p[i] = {true, true, false, i};
    const char* ALLE[15] = {"1-1", "1-2", "1-3", "1-4", "1-5", "2-1", "2-2", "2-3",
                            "2-4", "2-5", "3-1", "3-2", "3-3", "3-4", "3-5"};
    auto mach = [&](const char* n, std::array<V2, 4> wo, std::array<int, 4> kleid, float lied, auto extra) {
        LevelPlan d = dorfJetzt(s);
        viewBuehne(&d);
        Welt w;
        w.starteLevel(werte, d, Stufe::Leicht, {0, 1, 2, 3}, 5);
        DorfBild b = dorfStand(s);
        b.lied = lied;
        for (int i = 0; i < 4; i++) w.sp[i].pos = wo[i], p[i].kostuem = viewKostuem[i] = kleid[i];
        extra(w);
        for (int t = 0; t < 70; t++) w.tick({}), viewEreignisse(w), viewTakt(w);
        viewKamera(w, true);
        int raus = 0;
        for (auto& q : w.sp) raus += !viewImBild(q.pos);
        zweimal(n, [&] { viewDorf(w, {}, p, b, 9); });
        return raus;
    };
    int raus = 0;
    auto nichts = [](Welt&) {};
    s.merke("1-1", {true, false, false}, 1);
    raus += mach("d1-dorf-anfang", {V2{-3, 1}, {-1, 2}, {1, 2}, {-5, 3.6f}}, {}, -1, nichts);
    raus += mach("d2-dorf-kammer-leer", {V2{6.6f, -2}, {-1, -2.4f}, {1, 2}, {3, 3}}, {}, -1, nichts);
    for (int i = 0; i < 10; i++) s.merke(ALLE[i], {true, i != 4 && i != 7, true}, i == 0 ? 3 : 1);
    raus += mach("d3-dorf-voll", {V2{-1, 2}, {1, 1}, {2.4f, 2}, {-2.6f, 1}}, {1, 2, 3, 4}, -1, nichts);
    raus += mach("d4-kammer", {V2{5.2f, -2.6f}, {4.6f, 1}, {7.8f, 1.2f}, {8.4f, -2.6f}}, {2, 1, 2, 1}, -1, nichts);
    raus += mach("d4b-puppe", {V2{2.5f, .3f}, {4.6f, 1.9f}, {5.6f, 3.4f}, {9.6f, 3.4f}}, {}, -1, [](Welt& w) {
        for (auto& p : w.sp) p.gelernt = true;
        for (int t = 0; t < 50; t++) {
            std::array<Eingabe, 4> e;
            for (int i = 0; i < 4; i++) w.sp[i].blick = sim::norm(w.plan.puppen[i ? 1 : 0] - w.sp[i].pos), e[i].angriff = i != 3 && t % 20 < 3;
            w.tick(e), viewEreignisse(w), viewTakt(w);
        }
    });
    raus += mach("d5-spieluhr", {V2{-1.4f, -2.6f}, {0, -2.4f}, {1.4f, -2.6f}, {3, 3}}, {3, 3, 3, 3}, -1, nichts);
    raus += mach("d6-spieluhr-spielt", {V2{-1.4f, -2.6f}, {0, -2.4f}, {1.4f, -2.6f}, {3, 3}}, {4, 4, 4, 4}, 3, nichts);
    raus += mach("d7-links", {V2{-8, 3.4f}, {-10, 3}, {-12, -1}, {-14, -3.9f}}, {1, 1, 1, 2}, -1, nichts);
    raus += mach("d8-rechts", {V2{10, 1}, {8.8f, 4.6f}, {12.6f, -2.6f}, {3.4f, 4.8f}}, {2, 2, 2, 1}, -1, nichts);
    raus += mach("d9-ball", {V2{-2, 5}, {2, 5}, {0, 1}, {4, 3}}, {}, -1,
                 [](Welt& w) { w.ball.paesse = 10, w.ball.wer = 0, w.ball.v = {1, -1}, w.ball.vy = 7; });
    raus += mach("d10-weit", {V2{-15, 6.5f}, {10, -4}, {-3, 6.7f}, {10.5f, 6.7f}}, {}, -1, nichts);
    for (auto* n : ALLE) s.merke(n, {true, true, true}, 1);
    viewPlus = 3, viewAbgegeben[1] = true;
    raus += mach("d11-zwei-lieder", {V2{-1.4f, -2.6f}, {0, -2.4f}, {1.4f, -2.6f}, {3, 3}}, {3, 3, 3, 3}, -1, nichts);
    viewPlus = 1, viewAbgegeben[1] = false;
    s.tor[0] = true;
    s.merke("W-6", {true, true, true}, 1), s.best["denkmal"] = {5421, 20270106, 0, 0};
    raus += mach("d15-denkmal", {V2{12, 7.4f}, {8, 1}, {9.4f, 4}, {6, 3}}, {}, -1, nichts);
    raus += mach("d15b-denkmal", {V2{9.6f, 1.4f}, {8, 1}, {9.4f, 4}, {6, 3}}, {}, -1, nichts);
    raus += mach("d15c-nimbus", {V2{-3, 1}, {-1, 2}, {1, 2}, {-5, 3.6f}}, {}, -1, [](Welt& w) { w.takt = 60 * 18; });
    lohnBilder();
    raus += mach("d12-laden", {V2{-13, 6}, {-11.4f, 6.2f}, {-4, 2}, {-2, 3}}, {}, -1, nichts);
    LadenBild l;
    l.diamanten = 63, l.preis = {40, 40, 40, 90, 40, 180, 40, 40}, l.stufe = {0, 0, 0, 1, 0, 2, 0, 0}, l.traegt = {3, -1, -1}, l.held = 1;
    zweimal("d13-laden-kaufen", [&] { viewLaden(l, 9); });
    l.wahl = 5, l.diamanten = 1240, l.plaetze = 3, l.traegt = {3, 5, 6}, l.stufe[6] = 3, l.preis[6] = 0, l.seitKauf = .4f;
    zweimal("d14-laden-voll", [&] { viewLaden(l, 9); });
    l.wahl = 6, l.seitKauf = 99;
    zweimal("d15-laden-fertig", [&] { viewLaden(l, 9); });
    for (int k = 1; k < 4; k++) l.erklaert = k, zweimal(("d1" + std::to_string(5 + k) + "-laden-erklaert").c_str(), [&] { viewLaden(l, 9.3f); });
    // Die Seite der Rüstkammer: ganz am Anfang, später mit vollem Schrank, und aus der Pause heraus
    KammerBild q;
    q.frei[0] = true;
    for (int i = 0; i < 4; i++) {
        auto& f = q.p[size_t(i)];
        f.dabei = i < 3, f.held = i, f.waffen = i == 3 ? 3 : 1, f.zeile = std::array{0, 1, 2, 3}[size_t(i)], f.mit = {0, -1}, f.tasche[0] = 1;
    }
    zweimal("d30-kammer-anfang", [&] { viewKammer(q, {}, 9); });
    q.gelernt = 3, q.plaetze = 3, q.stufe = {1, 2, 0, 3, 0, 1, 1, 0}, q.frei.fill(true), q.frei[7] = q.frei[9] = false;
    for (int i = 0; i < 4; i++) {
        auto& f = q.p[size_t(i)];
        f.dabei = true, f.held = std::array{0, 1, 3, 2}[size_t(i)], f.waffen = 3, f.waffe = std::array{1, 2, 0, 1}[size_t(i)], f.traegt = {3, i, -1}, f.stein = 3, f.item = 2, f.mit = {0, 2};
        f.tasche = {3, 1, 2, 0, 1, 0}, f.kostuem = std::array{2, 4, 0, 10}[size_t(i)];
    }
    zweimal("d31-kammer-voll", [&] { viewKammer(q, {}, 9); });
    for (int i = 0; i < 4; i++) q.p[size_t(i)].zeile = std::array{3, 0, 0, 1}[size_t(i)];
    q.p[3].held = 4, q.p[3].fertig = true, q.p[1].computer = true;
    LernBild lb;  // nach 1-3, 4-3 und 6-3
    lb.held = {0, 1, 2, 3}, lb.nr = 0;
    zweimal("d36-lernt", [&] { viewLernt(lb, {}, 9); });
    lb.held = {4, 1, 0, 2}, lb.nr = 3, lb.kostuem = {1, 3, 2, 5};
    zweimal("d37-lernt", [&] { viewLernt(lb, {}, 1.2f); });
    lb.held = {-1, 3, -1, -1}, lb.nr = 5;
    zweimal("d38-lernt-allein", [&] { viewLernt(lb, {}, 9.3f); });
    zweimal("d32-kammer-fertig", [&] { viewKammer(q, {}, 9.4f); });
    // Die goldene Rüstung: Zeile in der Kammer, und die Seite, wenn es ein Teil gibt
    q.goldDa = 1, q.p[1].computer = q.p[3].fertig = false;
    for (int i = 0; i < 4; i++) q.p[size_t(i)].zeile = i == 1 ? 0 : 4, q.p[size_t(i)].gold = i != 2, q.p[size_t(i)].teil = i == 3 ? 2 : 0, viewGold[i] = 1;
    zweimal("d39-kammer-gold", [&] { viewKammer(q, {}, 9); });
    lb.held = {0, 1, 2, 3}, lb.kostuem = {}, lb.nr = 0, lb.gold = 0, viewGold[4] = 1;
    zweimal("d40-gold", [&] { viewLernt(lb, {}, 9); });
    lb.held = {4, 1, 0, 2}, lb.kostuem = {0, 3, 2, 5}, lb.gold = 3, viewGold[4] = 15;
    for (int i = 0; i < 4; i++) viewGold[i] = 15;
    zweimal("d41-gold", [&] { viewLernt(lb, {}, 9); });
    lb.erwacht = true, viewGold[4] = 31;
    for (float t : {1.4f, 2.3f, 3.2f, 9.f}) zweimal(("d42-erwacht-" + std::to_string(int(t * 10))).c_str(), [&, t] { viewLernt(lb, {}, t); });
    lb.erwacht = false, lb.gold = -1, lb.lohn = true;
    for (float t : {.9f, 9.f}) zweimal(("d43-lohn-" + std::to_string(int(t * 10))).c_str(), [&, t] { viewLernt(lb, {}, t); });
    lb.lohn = false;
    for (int& g : viewGold) g = 0;
    {
        waehle("1-2");
        Welt w;
        w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 3, -1}, 3);
        viewKamera(w, true);
        for (int t = 0; t < 60; t++) w.tick({}), viewEreignisse(w), viewTakt(w);
        q.nurWaffe = true, q.p[3].dabei = false, q.p[1].computer = false, q.p[0].verbraucht = true, q.p[2].fertig = true;
        for (int i = 0; i < 3; i++) q.p[size_t(i)].zeile = 0;
        zweimal("d33-pause-tauschen", [&] { viewZeichne(w, {}, true), viewPause(w, 0, false, true, 0, 1, true); });
        zweimal("d34-kammer-pause", [&] { viewZeichne(w, {}, true), viewKammer(q, {}, 9); });
        // Lichtstab: das Band zum Freund
        w.sp[1].gelernt = true, w.sp[1].wahl = 2, w.sp[0].leben = 1, w.sp[0].pos = w.sp[1].pos + V2{3.2f, .6f};
        for (int t = 0; t < 200 && w.sp[0].leben == 1; t++) {  // voll laden und loslassen: Lichtwelle
            std::array<Eingabe, 4> e;
            e[1].angriff = t < 110;
            w.tick(e), viewEreignisse(w), viewTakt(w);
        }
        viewKamera(w, true);
        for (int t = 0; t < 20; t++) w.tick({}), viewEreignisse(w), viewTakt(w);
        zweimal("d35-lichtband", [&] { viewZeichne(w, {}, true); });
    }
    // Diamanten und Freundschaftsleuchten in einem Level
    waehle("7-1");
    for (int art = 0; art < 3; art++) {
        Welt w;
        w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 2, 4}, 3);
        w.edel = true, w.beute = 37;
        for (int i = 0; i < 4; i++) w.sp[size_t(i)].pos = plan.start + V2{3 + float(i % 2) * 2.2f + (i > 1 ? 6.f : 0.f), float(i / 2) * 1.4f - .8f}, w.steineTragen(i, i < 2 ? std::array{0, 2, 0, 0, 0, 1, 0, 0} : std::array{1, 0, 0, int(i == 2), 0, 0, 2, int(i == 3)});
        viewKamera(w, true);
        for (int t = 0; t < (art == 0 ? 60 : 330); t++) {
            if (art && t == 300)
                for (int q = 0; q < 6; q++) {
                    Diamant d{true, Dia(q % 3), plan.start + V2{7, 2}, plan.start + V2{5 + float(q) * 1.1f, 3.6f}, plan.start + V2{7, 2}, 0, -1, 0};
                    w.dia[size_t(q)] = d;
                }
            w.tick({}), viewEreignisse(w), viewTakt(w);
            if (art == 1 && t == 312) break;
        }
        zweimal(std::array{"d20-steine-start", "d21-diamanten-fliegen", "d22-diamanten"}[size_t(art)], [&] { viewZeichne(w, {}, true); });
        if (art == 2) zweimal("d23-ernte", [&] { viewErgebnis(w, {}, 4, 1, "7-2 Drei Oasen"), viewErnte(63, 412, 4); });
    }
    printf("Dorf: %d Spieler außerhalb des Bildes\n", raus);
    return raus > 0;
}
static int kartenBilder() {
    stand::Stand s;
    std::array<Platz, 4> p;
    for (int i = 0; i < 3; i++) p[i] = {true, true, false, i};
    viewBuehne(&karte.plan);
    float schloss = 99, torAuf = 99;
    auto mach = [&](const char* n, int wahl, int bis, int dorf = 0) {
        for (int i = 0; i < bis; i++) {
            BeginDrawing();
            auto f = felder(s);
            f[wahl].frisch = wahl;
            viewKarte(karte, f, wahl, p, {}, i / 60.f, 1 / 60.f, i == 0 && bis > 20, dorf, schloss, torAuf);
            if (i == bis - 1) bildSpeichern(n);
            EndDrawing();
        }
    };
    mach("k1-karte-neu", 0, 24);
    s.merke("1-1", {true, true, false}, 1);
    mach("k2-karte-laeuft", 1, 20);
    mach("k3-karte-nacht", 1, 60);
    s.merke("1-2", {true, false, true}, 2);
    mach("k4-karte-weiter", 2, 90);
    schloss = .35f, mach("k6-karte-schloss", 2, 30), schloss = 99;
    for (auto* n : {"1-3", "1-4", "1-5", "2-1"}) s.merke(n, {true, true, true}, 2);
    mach("k7-karte-wiese", 1, 60, 1);  // alles geschafft: über der Wiese liegt kein Staub mehr
    mach("k8-karte-wald", 6, 60, 2);
    s.merke("1-2", {true, true, true}, 3);
    mach("k9-karte-hardcore", 1, 60);
    for (auto* n : {"2-2", "2-3", "2-4", "2-5"}) s.merke(n, {true, true, true}, 2);
    mach("k10-karte-schnee", 10, 60);
    for (auto* n : {"3-1", "3-2", "3-3", "3-4", "3-5"}) s.merke(n, {true, true, false}, 1);
    mach("k11-karte-burg", 15, 60);
    for (auto* n : {"4-1", "4-2", "4-3", "4-4", "4-5"}) s.merke(n, {true, false, true}, 2);
    mach("k12-karte-strand", 20, 60);
    for (auto* n : {"5-1", "5-2", "5-3", "5-4", "5-5"}) s.merke(n, {true, true, true}, 1);
    mach("k13-karte-glut", 25, 60);
    for (auto* n : {"6-1", "6-2", "6-3", "6-4", "6-5"}) s.merke(n, {true, true, true}, 1);
    // Sterntor: zu, gerade aufgegangen, offen
    s.level["6-3"].ziele[1] = s.level["6-2"].ziele[2] = false;
    for (int k = 0; k < 24; k++) s.level[std::to_string(k / 5 + 1) + "-" + std::to_string(k % 5 + 1)].ziele[2] = false;
    mach("k14-tor-zu", 29, 60);
    schloss = .35f, mach("k14-tor-schloss", 29, 30), schloss = 99;
    s.tor[0] = true, torAuf = 1.4f, mach("k14-tor-auf", 29, 70), torAuf = 99;
    mach("k14-karte-wueste", 30, 60);
    s.merke("7-1", {true, true, false}, 1);
    mach("k15-karte-oasen", 31, 60);
    for (auto* n : {"7-2", "7-3"}) s.merke(n, {true, true, false}, 1);
    mach("k16-karte-pyramide", 33, 60);
    for (auto* n : {"7-4", "7-5"}) s.merke(n, {true, true, false}, 1);
    s.tor[1] = false;
    for (auto& [n, l] : s.level) l.ziele[1] = l.ziele[1] && n < "4";
    mach("k17-tor2-zu", 34, 60);
    s.tor[1] = true, torAuf = 1.4f, mach("k17-tor2-auf", 34, 70), torAuf = 99;
    mach("k18-karte-moor", 35, 60);
    s.merke("8-1", {true, true, false}, 1), mach("k19-karte-nebel", 36, 60);
    s.merke("8-2", {true, true, false}, 1), s.merke("8-3", {true, true, false}, 1), s.merke("8-4", {true, true, false}, 1), mach("k20-karte-grossmaul", 39, 60);
    s.merke("8-5", {true, true, false}, 1), s.tor[2] = false, mach("k21-tor3-zu", 39, 60);
    s.tor[2] = true, torAuf = 1.4f, mach("k21-tor3-auf", 39, 70), torAuf = 99;
    mach("k22-karte-hoehle", 40, 60);
    for (auto* q : {"8-1", "8-2", "8-3", "8-4", "8-5", "9-1", "9-2", "9-3", "9-4", "9-5"}) s.merke(q, {true, true, true}, 1);
    s.tor = {true, true, true};
    for (int& g : viewGold) g = 1;
    s.punkte("wolke_W-1", 0, 63), mach("k30-karte-wolken", 45, 90);
    s.merke("W-1", {true, false, true}, 2), schloss = .35f, mach("k31-karte-wolken", 45, 60), schloss = 99;
    mach("k32-karte-hoehle-ende", 44, 60), mach("k33-karte-wolken-mitte", 48, 60);
    for (int& g : viewGold) g = 0;
    waehle("1-2");
    Welt w;
    w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 2, -1}, 3);
    viewKamera(w, true);
    zweimal("k6-neu", [&] { viewZeichne(w, {}, true), viewNeu(.4f); });
    OptBild o;
    o.platz = {{{true}, {true, false, false, 1, true}, {true, false, true, 2}, {}}};
    o.konto = "Gemeinsam", o.stand = "12 Level geschafft, 7 Notenblätter.", o.konten = 4, o.musik = 6;
    for (int i = 0; i < OPTIONEN; i++) o.zeile = i, zweimal(("o" + std::to_string(i) + "-optionen").c_str(), [&] { viewOptionen(o, 1.f); });
    o.zeile = O_STAND, o.konto = "Mia", o.anderes = o.leer = true, o.stand = "Noch leer.";
    zweimal("oa-konto", [&] { viewOptionen(o, 1.f); });
    o.konto = "Zum Testen", o.leer = false, o.test = true, o.stand = "Hier ist alles offen, mit vielen Diamanten.";
    zweimal("oc-testen", [&] { viewOptionen(o, 1.f); });
    o.zeile = O_ENGEL, o.imSpiel = true, o.hart = true;
    zweimal("ob-im-spiel", [&] { viewOptionen(o, 1.f); });
    viewPlus = 2, viewAbgegeben[1] = true;
    zweimal("k7-pause-minus", [&] { viewZeichne(w, {}, true), viewPause(w, false, false, true, 0, 1, true, true); });
    viewPlus = 1, viewAbgegeben[1] = false;
    zweimal("k5-frage", [&] { viewZeichne(w, {}, true), viewFrage(2); });
    return 0;
}
// Zum Prüfen am PC: STAUB_TASTEN="A.A*" drückt Tasten von selbst. A B X Y P(lus), u d l r, . wartet, [ ] hält L und R, Z ist ZL, 2 und 1 wechseln den Controller, * macht ein Bild (tast-1.png …)
static bool tastenBild = false;
static constexpr const char* KREUZ = "urdl";
static void tastenSpur(std::array<Knoepfe, 4>& alle, bool& ende) {
    static const char* s = getenv("STAUB_TASTEN");
    static int t = 0;
    static bool haelt = false;
    static size_t wer = 0;
    if (!s) return;
    static const bool zwei = strchr(s, '2') != nullptr;
    if (zwei) alle[1].da = true;
    if (!*s) return void(ende = true);
    const char c = *s;
    if (c == '1' || c == '2') wer = size_t(c - '1');
    Knoepfe& q = alle[wer];
    if (c == '[' || c == ']') haelt = c == '[';
    if (t < 2) {
        q.ok |= c == 'A', q.spiel.angriff |= c == 'A', q.zurueck |= c == 'B', q.spiel.hoch |= c == 'B', q.spiel.spezial |= c == 'X';
        q.spiel.abwehr |= c == 'Z', q.zusatz |= c == 'Y', q.spiel.sprung |= c == 'Y', q.start |= c == 'P';
        if (const char* k = strchr(KREUZ, c)) q.spiel.kreuz = int(k - KREUZ);
        q.spiel.ok = q.ok;
    }
    q.spiel.fix |= haelt, q.spiel.renn |= haelt;
    tastenBild = c == '*' && t == 3;
    if (++t >= (c == '.' ? 12 : 4)) t = 0, s++;
}
static Knoepfe ruhe(const Knoepfe& q) {  // nichts gedrückt, aber der Controller ist noch da
    Knoepfe r;
    r.da = q.da, r.einzeln = q.einzeln, r.links = q.links;
    return r;
}
static std::string naechstes(const std::string& nummer) {  // Name des Levels danach auf der Karte
    for (size_t i = 0; i + 1 < karte.stationen.size(); i++)
        if (karte.stationen[i].nummer == nummer)
            return karte.stationen[i + 1].nummer + " " + karte.stationen[i + 1].name;
    return "";
}
// Ein Level: Buchseiten, wichtige Stellen unterwegs, Schlussseite
static int levelBilder(std::string nummer) {  // „3-4a“: dasselbe allein
    const bool allein = nummer.size() > 1 && nummer.back() == 'a';
    if (allein) nummer.pop_back();
    if (!alleLevel.count(nummer)) return puts("Dieses Level gibt es nicht"), 1;
    waehle(nummer);
    Einstellung e;
    int nr = 0;
    for (auto* b : {&plan.vor, &plan.nach})
        for (size_t i = 0; i < b->size(); i++) {
            auto n = TextFormat("%s-buch-%d", plan.nummer.c_str(), ++nr);
            std::string name = n;
            for (int q = 0; q < 40; q++) {
                BeginDrawing();
                viewBuch((*b)[i], int(i), int(b->size()), .1f + q * .08f, e);
                if (q == 39) bildSpeichern(name.c_str());
                EndDrawing();
                if (q == 2) q = 26;
            }
        }
    viewBuehne(&plan);
    Welt w;
    w.starteLevel(werte, plan, Stufe::Mittel, allein ? std::array{0, -1, -1, -1} : std::array{0, 1, 2, 0}, 11);
    for (int i = 1; i < 4; i++) w.sp[i].computer = true;
    w.sp[0].computer = true;
    viewKamera(w, true);
    std::array<bool, 2000> da{};  // at(): lieber laut abbrechen als fremden Speicher überschreiben
    int nachBonk = 0, schmolz = 0;
    bool patsch = false;
    int raus = 0, bilder = 0;
    auto mach = [&](int n, const char* name, bool jetzt) {
        if (da.at(size_t(n)) || !jetzt) return;
        da.at(size_t(n)) = true;
        zweimal((plan.nummer + (allein ? "a-" : "-") + name).c_str(), [&] { viewZeichne(w, e, true); });
    };
    int frei = 0, puff = -99, seil = 0;
    mach(0, "l00-start", true);
    if (plan.nummer == "1-1") {  // alle springen, jeder anders
        const Welt vorher = w;
        for (int t = 0; t < 64; t++) {
            std::array<Eingabe, 4> s;
            s[0].hoch = s[1].hoch = s[2].hoch = s[3].hoch = t > 3 && t < 17;
            s[1].hoch |= t > 21 && t < 34, s[2].hoch |= t > 26 && t < 38;
            s[3].angriff = t > 21 && t < 25;
            for (auto& q : s) q.weg = {.5f, 0};
            w.tick(s);
            viewEreignisse(w);
            viewTakt(w);
            for (int n : {8, 18, 27, 31, 36, 44, 50}) mach(280 + n / 7, TextFormat("s%02d-sprung", n), t == n);
        }
        w = vorher;
    }
    for (auto& d : w.dinge)  // die Podeste: einer oben, die anderen daneben
        if (d.art == DA::Podest) {
            const Welt vorher = w;
            w.torOffen = true;
            for (int i = 0; i < 4; i++) w.sp[i].pos = d.pos + V2{i > 1 ? 1.f + i : i - 3.f, .4f};
            w.sp[1].z = SZ::Luft, w.sp[1].y = .7f, w.sp[1].vy = 3, w.sp[1].luft = 1;
            for (int t = 0; t < 20; t++) {
                if (t < 6) viewKamera(w, true);
                if (t == 5) mach(290 + d.nr, TextFormat("s9%d-podest", d.nr), true);
                if (t == 5) w.sp[0].pos = d.pos, w.sp[0].y = PODEST_H[d.nr];
                w.tick({});
                viewEreignisse(w);
                viewTakt(w);
            }
            mach(293 + d.nr, TextFormat("s9%d-podest-geholt", d.nr), true);
            w = vorher;
            viewKamera(w, true);
        }
    while (!w.gewonnen && w.takt < 60 * 900) {
        rechne(w, 1, .8f);
        for (auto& q : w.ereignisse)
            if (q.art == EA::PlatzFrei)
                frei = w.takt;
            else if (q.art == EA::Puff)
                puff = w.takt;
        if (w.takt % 30 == 0)
            for (auto& s : w.sp) {
                const bool weg = s.aktiv && s.z != SZ::Rolle && w.spiel.art != SA::Teppich && !viewImBild(s.pos);  // auf dem Teppich fliegen sie, am Boden ist da nur ihr Schatten
                if (weg) printf("nicht im Bild: Takt %d, Kampf %d, Spieler %d bei %.1f/%.1f, Zustand %d\n", w.takt, w.kampf, int(&s - w.sp.data()), s.pos.x, s.pos.z, int(s.z));
                raus += weg, bilder++;
            }
        float x = w.sp[0].pos.x;
        bool truhe = false, platte = false;
        for (auto& s : w.stuecke) truhe |= s.lebt && s.t == 24;
        for (auto& d : w.dinge) platte |= d.art == DA::Platte && d.wer >= 0;
        mach(1, "l01-haufen", x > 15.2f);
        static int seit = 0, platzVor = -1;  // die Tafeln „So geht's“, groß und in der Pause
        seit = platzVor == w.kampf ? seit + 1 : 0, platzVor = w.kampf;
        if (const int n = tafelNr(w); n && seit == 45)
            for (int art = 1; art < 4; art++) {
                viewArt[0] = art & 1, viewArt[1] = art & 2;
                zweimal(
                    (nummer + (allein ? "a" : "") + "-tafel" + std::to_string(n) + "-" + std::to_string(art)).c_str(),
                    [&] {
                        viewRuhig = true;
                        viewZeichne(w, {}, true);
                        viewRuhig = false;
                        if (art < 3)
                            viewTafel(w, n, 2);
                        else
                            viewPause(w, false, false, true, 0, 2);
                    });
                viewArt[0] = viewArt[1] = 0;
            }
        mach(2, "l02-kampf1", w.kampf == 0 && w.gegnerzahl() >= 5 && w.wellenPause == 0 && w.takt % 7 == 0);
        mach(3, "l03-frei", frei && w.takt == frei + 34);
        mach(4, "l04-truhe", w.kampfZahl == 1 && w.kampf < 0 && truhe);
        mach(5, "l05-platten", platte);
        mach(6, "l06-kampf2", w.kampf == 1 && w.gegnerzahl() >= 6);
        mach(7, "l07-suedweg", w.kampfZahl == 2 && w.kampf < 0 && w.sp[0].pos.z > -11);
        mach(8, "l08-kampf3", w.kampf == 2 && w.gegnerzahl() >= 8);
        mach(9, "l09-gold", w.kampfZahl == 3 && truhe);
        mach(10, "l10-ziel",
             w.kampf < 0 && w.kampfZahl == int(w.plan.kampf.size()) && laenge(w.sp[0].pos - w.plan.ziel) < 14);
        if (w.karren.da) {
            auto& k = w.karren;
            bool dieb = false;
            for (auto& g : w.ge) dieb |= g.lebt && g.dieb == 2;
            mach(24, "n1-karren", k.halt == KH::Faehrt && k.strecke > 12);
            mach(25, "n2-dieb", dieb);
            mach(26, "n3-heim", k.kuchen < KUCHEN && !dieb && w.kampf >= 0);
            mach(27, "n4-kampf", k.halt == KH::Kampf && w.takt % 50 == 0 && w.gegnerzahl() > 3);
            mach(28, "n5-staub", k.halt == KH::Staub);
            mach(29, "n6-schieben", k.halt == KH::Faehrt && k.strecke > 40);
        }
        if (plan.nummer[0] == '2') {  // Flüsterwald
            bool laut = false, schlaeft = false, kaefer = false, leute = false;
            for (auto& d : w.dinge) {
                float nah = laenge(d.pos - w.sp[0].pos);
                laut |= d.art == DA::Glocke && d.nr > 130 && nah < 9;
                kaefer |= d.art == DA::Glocke && d.pendelt && nah < 9;
                leute |= d.art == DA::Bewohner && d.fertig && d.nr > 0 && nah < 7;
            }
            for (auto& g : w.ge) schlaeft |= g.lebt && g.z == GZ::Schlaeft && laenge(g.pos - w.sp[0].pos) < 9;
            bool traegt = false, raub = false;
            for (int i = 0; i < 4; i++) traegt |= w.traegt(i) >= 0;
            for (int i = 0; i < w.fahnenZahl(); i++) raub |= w.fahnen[i].z == FZ::Kobold;
            mach(24, "n1-laut", laut);
            mach(25, "n2-schlaeft", schlaeft);
            mach(26, "n3-kaefer", kaefer);
            mach(27, "n4-kampf", w.kampf >= 0 && w.takt % 50 == 0 && w.gegnerzahl() > 3);
            mach(28, "n5-leute", leute);
            mach(29, "n6-fahne", traegt && w.takt % 30 == 0);
            mach(30, "n7-raub", raub);
            mach(31, "n8-daheim", w.fahnenZahl() && w.daheim() > 1);
        }
        if (w.amTor()) {
            bool schlaegt = false;
            for (auto& g : w.ge) schlaegt |= g.lebt && g.dieb == 3 && g.pos.x < w.plan.kampf[w.kampf].tor.x + 2.6f;
            mach(32, "n9-am-tor", schlaegt);
            mach(33, "n10-tor-halb", w.torHalt * 5 < w.torVoll * 2 && w.boss.art == BA::Keiner);
            mach(34, "n11-flickt", w.torHalt < w.torVoll && w.sp[0].oeffnet >= 0);
        }
        for (auto& s : w.sp) mach(35, "n12-fest", s.aktiv && s.fest > 100);
        for (auto& g : w.ge) {
            mach(36, "n13-wurzel", g.lebt && g.art == Art::Wurzel && g.z == GZ::Ansage && g.t > g.dauer * 3 / 4);
            mach(37, "n14-wurzel-auf", g.lebt && g.art == Art::Wurzel && g.z == GZ::Pause && g.knoten < 0 && g.t == 14);
        }
        for (auto& g : w.ge) {  // Staubbande
            if (!g.lebt || g.eis > 0) continue;
            const float v = float(g.t) / std::max(1, g.dauer);
            const bool sagt = g.z == GZ::Ansage;
            mach(48, "o0-neu",
                 w.kampf >= 0 && plan.kampf[w.kampf].neu == int(g.art) && g.z == GZ::Entsteht && g.t > 40);
            mach(49, "o1-topfling", g.art == Art::Topfling && g.z == GZ::Laeuft && laenge(g.pos - w.sp[0].pos) < 5);
            mach(
                124, "t1-haken",
                g.art == Art::Kobold && g.hakenRuhe > 0 && g.lebt && g.schub.x * g.schub.x + g.schub.z * g.schub.z > 9);
            mach(125, "t2-deckung", g.lebt && g.art == Art::Zauberer && g.lauert == 30);
            mach(50, "o2-topf-offen", g.art == Art::Topfling && ungedeckt(g) && g.t == 20);
            mach(51, "o3-trommel", g.art == Art::Trommelmaus && g.z == GZ::Laeuft && g.frist == 9);
            mach(52, "o4-kreist", g.art == Art::Flatterling && g.z == GZ::Laeuft && g.frist > 40);
            mach(53, "o5-sturz", g.art == Art::Flatterling && sagt && v > .6f);
            mach(54, "o6-sitzt", g.art == Art::Flatterling && g.z == GZ::Pause && g.dauer > 40 && g.t == 20);
            mach(55, "o7-pilz", g.art == Art::Pustepilz && sagt && !g.gekickt && v > .5f);
            mach(56, "o8-kick", g.gekickt && g.t == 16);
            mach(58, "o9-socken", g.art == Art::Socke && g.z == GZ::Laeuft && laenge(g.pos - w.sp[0].pos) < 5);
            mach(59, "o10-liegt", g.flach && g.t == 24);
        }
        mach(57, "o8-puff", w.takt == puff + 5);
        for (auto& s : w.sp) {  // Superkräfte
            if (!s.aktiv || s.kraft == Kr::Keine) continue;
            const std::string k = s.kraft == Kr::Riese ? "riese" : "stern";
            const int n = s.kraft == Kr::Riese ? 61 : 65;
            mach(n, ("k1-" + k).c_str(), s.kraftVoll - s.kraftZeit > 60 && s.laeuft && w.gegnerzahl() > 4);
            mach(n + 1, ("k2-" + k).c_str(), s.z == SZ::Stampf && s.t == 7);
            mach(n + 2, ("k3-" + k).c_str(), s.z == SZ::Stampf && s.t == STAMPF_WIRK + 3);
        }
        mach(60, "k0-kugel", w.kugel.lebt && w.kugel.t == 36);
        mach(70, "k4-berge", w.parade.z == PZ::Berge && w.parade.t == 150);
        mach(71, "k5-runde2", w.parade.z == PZ::Berge && w.parade.runde && w.parade.t == 100);
        mach(72, "k6-riesenknochling", w.parade.z == PZ::Riese && w.parade.t == 130);
        for (auto& g : w.ge) {  // Bälle
            if (!g.lebt || g.art != Art::Ball) continue;
            const bool fliegt = g.sorte == BS::Apfel || g.sorte == BS::Riesig;
            mach(76, "p0-tennis", g.sorte == BS::Apfel && g.z == GZ::Ansage && g.t > g.dauer * .6f);
            mach(77, "p1-zurueck", fliegt && g.z == GZ::Laeuft && g.t == 8);
            mach(78, "p2-riesenapfel", g.sorte == BS::Riesig && g.z == GZ::Ansage && g.t == g.dauer - 10);
            mach(79, "p3-billard", w.spiel.runde == 2 && !fliegt && laenge(g.schub) > 6);
            mach(80, "p4-dick", g.sorte == BS::Dick && g.t == 30);
            mach(81, "p5-gold", g.sorte == BS::Gold && g.t == 20);
            mach(82, "p6-huepft", g.sorte == BS::Schleim && g.z == GZ::Ansage && g.t == g.dauer - 11);
        }
        if (w.boss.art == BA::Schleimkoenig) {
            auto& k = w.krone;
            mach(167, "y0-kullert", k.z == KZ::Liegt && k.t == 22);
            mach(168, "y1-jagd", w.boss.z == BZ::Klau && k.z == KZ::Kopf && k.satz == -4);
            mach(169, "y2-weg", w.boss.z == BZ::Klau && k.z == KZ::Kopf && k.satz == 24 && k.bonk == 1);
            for (auto& e : w.ereignisse) nachBonk = e.art == EA::KroneBonk ? 1 : nachBonk;
            if (nachBonk) mach(170, "y3-bonk", ++nachBonk == 8);
        }
        if (w.boss.z == BZ::Zieht || w.boss.art == BA::Baumriese) {
            auto& t = w.tau;
            const bool an = w.tauLaeuft();
            int haelt = 0;
            for (int k : t.platz) haelt += k >= 0;
            mach(161, "x0-seil", an && t.z == TZ::Da && t.t == 60);
            mach(162, "x1-stemmt", an && t.z == TZ::Stemmt && t.t == 40 && haelt > 2);
            mach(163, "x2-schnauft", an && t.z == TZ::Schnauft && t.t == 8);
            mach(164, "x3-ruck", an && t.gemeinsam && t.z == TZ::Schnauft && t.t > 24);
            mach(165, "x4-fast", an && t.zug > .75f && t.z == TZ::Stemmt && t.t == 30);
            mach(166, "x5-plumps", w.boss.z == BZ::Wanken && w.boss.lohn && w.boss.t == 24 && t.runde > 0);
        }
        if (w.spiel.art == SA::Bruecke) {
            auto& b = w.bruecke;
            auto& q = b.bach[b.nr];
            int liegt = 0, traegt = 0;
            for (int l : q.liegt) liegt += l != 0;
            for (auto& p : w.sp) traegt += p.stein;
            mach(151, "w0-auf", w.spiel.runde == 0 && w.wellenPause == 30);
            mach(152, "w1-holen", b.nr == 0 && w.spiel.runde && traegt == 2);
            mach(153, "w2-legen", b.nr == 0 && liegt == 3 && traegt);
            mach(154, "w3-drueber", b.nr == 0 && q.fertig && w.sp[0].pos.x > q.a + 2);
            mach(155, "w4-zweiter", b.nr == 1 && liegt == 3 && traegt);
            for (auto& g : w.ge) mach(156, "w5-frosch", g.lebt && g.frosch && g.z == GZ::Ansage && g.t == g.dauer - 12);
            if (b.nr == 1 && liegt == 5 && !da[157] && !b.flut && !q.fertig) {
                b.frist = std::min(b.frist, 40);  // Flut nur fürs Bild
            }
            mach(157, "w6-flut", b.flut == 45);
            mach(158, "w7-dritter", b.nr == 2 && liegt >= 5 && traegt);
            mach(159, "w8-fels", b.nr == 2 && b.schiebt && b.rollt > 1);
            mach(160, "w9-rumms", b.nr == 2 && b.fertig == 30);
        }
        if (plan.nummer[0] == '3') {  // Schellenberg
            for (auto& s : w.sp) mach(180, "a0-eis", s.aktiv && w.aufEis(s.pos) && laenge(s.gleit) > 4 && w.takt > 200);
            for (auto& g : w.ge) {
                if (!g.lebt) continue;
                mach(181, "a1-plumps", g.steckt == 62);
                mach(182, "a2-robbe-ansage", g.art == Art::Robbe && g.z == GZ::Ansage && g.t > g.dauer * 3 / 5);
                mach(183, "a3-robbe-saust", g.art == Art::Robbe && g.rutscht && g.frist == 20);
                mach(184, "a4-robbe-beule", g.art == Art::Robbe && g.z == GZ::Betaeubt && g.dauer > 100 && g.t == 30);
                mach(185, "a5-turm", g.art == Art::Wicht && g.stapel == 3 && g.z == GZ::Ansage && g.t > 20);
                mach(187, "a7-kampf", w.kampf == 1 && w.gegnerzahl() > 5 && w.takt % 40 == 0);
            }
            for (auto& q : w.ereignisse) mach(186, "a6-purzelt", q.art == EA::WichtPurzelt && w.takt % 2);
            for (auto& q : w.gf) mach(188, "a8-schneeball", q.lebt && q.schnee && q.t * 2 > q.ansage);
        }
        static int bruchTakt[4] = {-99, -99, -99, -99};
        for (auto& q : w.ereignisse)
            if (q.art == EA::Bruch && int(q.wert) < 4) bruchTakt[int(q.wert)] = w.takt;
        for (int n = 0; n < 4; n++) mach(270 + n, TextFormat("p%d-bruch", n), w.takt == bruchTakt[n] + 7);
        for (auto& h : w.ha) {
            mach(274, "p4-herz", h.lebt && h.fund == Fund::Herz && h.t == 24);
            mach(275, "p5-stern", h.lebt && h.fund == Fund::Stern && h.t == 24);
        }
        if (w.spiel.art == SA::Licht) {
            auto& l = w.licht;
            const bool hand = l.z == LZ::Hand && w.wellenPause <= 0;
            mach(200, "c0-bereit", w.wellenPause == 40);
            mach(201, "c1-schale", w.spiel.runde == 1 && l.z == LZ::Schale && l.t == 38);
            auto nah = [&](int nr, const char* n, bool b) {  // so, wie es jemand mit halbem Controller sieht
                if (!b || da[nr]) return;
                const int alt = std::exchange(viewArt[l.wer], 1);
                mach(nr, n, true);
                viewArt[l.wer] = alt;
            };
            if (hand) {
                mach(202, "c2-traegt", l.t == 80);
                nah(203, "c3-ansage", l.wz == WZ::Ansage && l.wt == 24 && l.schutz != 1);
                mach(204, "c4-freund", l.wz == WZ::Weht && l.schutz == 1 && l.wt > 30);
                nah(205, "c5-haende", l.wz == WZ::Weht && l.schutz == 3 && l.wt > 20);
                mach(206, "c6-fels", l.wz == WZ::Weht && l.schutz == 2 && l.wt > 20);
                nah(208, "c8-schwach", l.kraft < .3f);
                mach(213, "d3-vorn", l.nr == 2 && l.wz == WZ::Weht && l.wt == 60);
                mach(214, "d4-wichte", l.nr == 1 && w.gegnerzahl() > 2 && l.t > 30);
            }
            for (auto& q : w.ereignisse) mach(207, "c7-schale-an", q.art == EA::SchaleAn && !q.wert);
            static int stoss = 0;
            for (auto& q : w.ereignisse)
                if (q.art == EA::LichtStoss) stoss = w.takt;
            mach(209, "c9-faucht", stoss && w.takt == stoss + 6);
            mach(210, "d0-taut", l.taut == 45);
            mach(211, "d1-pusten", l.pusten && l.glut > .5f);
            mach(212, "d2-brennt", l.fertig == 60);
            for (auto& d : w.dinge) mach(215, "d5-gloeckchen", d.art == DA::Gloeckchen && d.auf > .5f && !d.fertig);
        }
        if (w.spiel.art == SA::Rollen) {
            auto& k = w.roll;
            const bool an = w.wellenPause <= 0 && w.spiel.runde > 0, mitte = k.pos.x > k.platz && k.v.x > 2;
            if (an && k.nr > 0 && k.gefangen > 3 && w.takt % 200 == 0 && !da[230]) k.klebt[0] = k.klebt[1] = RO_KLEBT;  // damit man auch das sieht
            mach(220, "e0-bereit", w.wellenPause == 40);
            mach(221, "e1-los", an && !k.schiebt && k.zeit == 20);
            mach(222, "e2-rollt", an && k.nr == 0 && mitte && k.r > 1.05f);
            mach(223, "e3-klebt", an && k.gefangen > 4 && k.v.x > 1 && w.takt % 30 == 0);
            mach(224, "e4-passt", an && k.nr == 0 && w.rollPasst() && w.rollMauer(0) - k.pos.x < 9);
            mach(227, "e7-gross", k.nr == 2 && k.r > 2.3f && mitte);
            mach(228, "e8-schmilzt", an && k.frist && k.zeit == k.frist + 60);
            mach(229, "e9-durch", k.fertig == 50);
            for (int i = 0; i < 4; i++)
                if (k.klebt[i] > 20 && k.klebt[i] < 60 && !da[230]) {
                    const int alt = std::exchange(viewArt[i], 1);
                    mach(230, "f0-steckt", true);
                    viewArt[i] = alt;
                }
            static int krach = 0, klein = 0;
            for (auto& q : w.ereignisse)
                krach = q.art == EA::RollBricht ? w.takt : krach, klein = q.art == EA::RollKlein ? w.takt : klein;
            mach(225, "e5-krach", krach && w.takt == krach + 14);
            mach(226, "e6-klein", klein && w.takt == klein + 6);
        }
        if (w.spiel.art == SA::Schlacht) {
            auto& l = w.schlacht;
            const bool an = w.wellenPause <= 0 && w.spiel.runde > 0;
            if (an && l.nr == 1 && w.spiel.t == 260 && !da[248]) l.mann[1] = SB_MANN;  // damit man auch das sieht
            int laden = 0, flug = 0, eis = 0, schnee = 0;
            for (int i = 0; i < 4; i++) laden += l.ladung[i] > 25, schnee += l.schicht[i];
            for (auto& q : l.wurf) flug += q.lebt, eis += q.lebt && q.wer < 0 && q.t * 2 > q.dauer;
            mach(240, "g0-bereit", w.wellenPause == 40);
            mach(241, "g1-los", an && l.nr == 0 && w.spiel.t == 80);
            for (int n : {242, 243, 238})  // mit der Ziellinie, wie ein Mensch sie sieht
                if (n == 242 ? an && l.nr == 0 && flug > 1 && w.spiel.t > 150 : an && laden && (n == 243 || l.nr == 2) && !da[size_t(n)]) {
                    const auto alt = std::array{viewArt[0], viewArt[1], viewArt[2], viewArt[3]};
                    for (int i = 0; i < 4; i++) viewArt[i] = 1;
                    mach(n, n == 242 ? "g2-wirft" : n == 243 ? "g3-laedt" : "g3b-laedt", true);
                    for (int i = 0; i < 4; i++) viewArt[i] = alt[size_t(i)];
                }
            mach(244, "g4-wichte", an && eis && l.nr == 1);
            mach(245, "g5-schicht", an && schnee > 1);
            mach(246, "g6-offen", an && l.nr == 1 && l.scheibe[0].offen && l.scheibe[1].offen);
            mach(247, "g7-leuchtet", an && l.nr == 2 && (l.scheibe[0].an > 60 || l.scheibe[1].an > 60));
            mach(250, "h0-ein-tor", an && ((l.tor[l.nr][0] == 15) != (l.tor[l.nr][1] == 15)));
            mach(251, "h1-fertig", l.fertig == 40);
            for (int i = 0; i < 4; i++)
                if (l.mann[i] > 0 && l.mann[i] < SB_MANN - 25 && !da[248]) {
                    const int alt = std::exchange(viewArt[i], 1);
                    mach(248, "g8-schneemann", true);
                    viewArt[i] = alt;
                }
            static int frei = 0;
            for (auto& q : w.ereignisse) frei = q.art == EA::SbFrei && !l.fertig ? w.takt : frei;
            mach(249, "g9-befreit", frei && w.takt == frei + 8);
        }
        if (w.spiel.art == SA::Glocken) {
            auto& l = w.glocken;
            const bool an = w.spiel.runde && !l.pause;
            mach(252, "i0-bereit", w.wellenPause == 40);
            mach(253, "i1-zaehlt", an && l.eis == 3 && l.t > -40);
            mach(254, "i2-spielt", an && l.eis == 3 && l.getroffen > 6 && l.klingt[2] == 14);
            mach(255, "i3-schmilzt", l.eis == 2 && l.pause == 60);
            mach(256, "i4-zweite", an && l.eis == 2 && l.getroffen > 8);
            for (auto& k : l.note) mach(257, "i5-verpasst", an && k.z == 3 && l.t == k.wann + l.fenster + 14);
            mach(258, "i6-schnell", an && l.eis == 1 && l.t > 20 * l.schlag);
            mach(259, "i7-frei", l.fertig == 90);
            if (an && l.getroffen == 3 && !da[260]) {
                const int alt = std::exchange(viewArt[0], 1);
                mach(260, "i8-taste", true);
                viewArt[0] = alt;
            }
        }
        if (w.spiel.art == SA::Scheibe && w.kampf >= 0) {
            const auto& s = w.scheibe;
            static int bums = 0;
            for (auto& q : w.ereignisse)
                if (q.art == EA::DsBums) bums = w.takt;
            mach(320, "x0-bereit", w.wellenPause == 40);
            mach(321, "x1-anfang", w.wellenPause <= 0 && s.uhr == 50);
            mach(322, "x2-voll", s.voll > .6f && s.pause <= 0);
            mach(323, "x3-ton", s.pause == 38 && s.ton == 1);
            for (auto& f : s.fass) mach(324, "x4-ansage", f.z == 1 && f.t == 50), mach(325, "x5-rollt", f.z == 2 && f.weg > 6);
            mach(326, "x6-bums", bums && w.takt == bums + 6);
            mach(327, "x7-runde2", w.spiel.runde == 2 && s.pause == 50);
            mach(328, "x8-gegen", w.spiel.runde == 2 && s.uhr == 240);
            mach(329, "x9-wechsel", w.spiel.runde == 3 && s.wechsel == 55);
            mach(330, "x10-fertig", s.fertig == 60);
        }
        for (auto& g : w.ge)
            if (g.lebt && g.art == Art::Guckguck && w.level) {
                mach(331, "gu0-zu", g.starr > 0 && g.t > 40);
                mach(332, "gu1-kommt", g.starr <= 0 && g.z == GZ::Laeuft && g.t > 30);
                mach(333, "gu2-ansage", g.z == GZ::Ansage && g.t > g.dauer / 2);
            }
        if (w.spiel.art == SA::Kristalle && w.kampf >= 0) {
            const auto& q = w.kristalle;
            mach(370, "v0-bereit", w.wellenPause == 40);
            mach(371, "v1-zeigt", q.z == KL::Zeigt && q.schritt == 2 && q.leuchtet[size_t(std::countr_zero(q.folge[1]))] > 18);
            mach(372, "v2-spielt", q.z == KL::Spielt && q.schritt == 1 && q.t == 10);
            mach(373, "v3-richtig", q.z == KL::Richtig && q.t == 20);
            mach(374, "v4-zwei", q.z == KL::Spielt && w.spiel.runde == 3 && q.schritt + 1 == int(q.folge.size()) && q.t == 3);
            mach(375, "v5-lied", q.z == KL::Lied && q.t == 66);
            mach(376, "v6-falsch", q.z == KL::Falsch && q.t == 16);
        }
        if (w.spiel.art == SA::Orgel && w.kampf >= 0) {
            const auto& o = w.orgel;
            mach(380, "o0-bereit", w.wellenPause == 40);
            mach(381, "o1-anfang", w.spiel.runde == 1 && o.t == int(3.5f * o.schlag));
            mach(382, "o2-spielt", w.spiel.runde == 1 && o.t == int(14.3f * o.schlag));
            for (auto& k : o.note) {
                mach(383, "o3-hui", k.z == 1 && k.t == 16 && o.getroffen > 5);
                mach(384, "o4-klaut", k.z == 2 && k.t == 30);
                mach(385, "o5-dick", k.breit && !k.z && k.wer >= 0 && k.wann - o.t < 1.4f * o.schlag);
                mach(386, "o6-dickhui", k.breit && k.z == 1 && k.t == 14);
            }
            mach(387, "o7-teil3", w.spiel.runde == 3 && o.t == int(12.4f * o.schlag));
            mach(388, "o8-finale", o.finale == 70);
            mach(389, "o9-alle", o.finale == 125);
            mach(390, "o10-frei", o.fertig == 60);
            mach(391, "o11-ende", o.fertig == 190);
        }
        if (w.spiel.art == SA::Hof && w.kampf >= 0) {
            const auto& h = w.hof;
            static int legt = 0, schlag = 0, platsch = 0, bumm = 0, feuer = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::HofFeuer) feuer = w.takt;
                if (q.art == EA::HofBaut) legt = w.takt;
                if (q.art == EA::HofSchuss) schlag = w.takt;
                if (q.art == EA::HofPlatsch) platsch = w.takt;
                if (q.art == EA::HofBumm) bumm = w.takt;
            }
            const int r = w.spiel.runde;
            mach(400, "p0-bereit", w.wellenPause == 40);
            mach(401, "p1-kisten", r == 1 && !h.los && h.t == 30);
            for (int i = 0; i < 4; i++) {
                mach(402, "p2-traegt", !h.los && w.hofTraegt(i) >= 0 && laenge(w.sp[i].pos - hofKisteOrt(w.plan.kampf[size_t(w.kampf)].f, 1)) > 6);
                if (w.sp[i].aktiv && w.hofKisteBei(i) >= 0 && !da[403] && h.t > 20) {
                    const int alt = std::exchange(viewArt[i], 1);
                    mach(403, "p3-taste", true);
                    viewArt[i] = alt;
                }
            }
            mach(404, "p4-steht", legt && w.takt == legt + 14);
            mach(405, "p5-welle1", r == 1 && h.los && h.t == 330);
            mach(406, "p6-schuss", schlag && w.takt == schlag + 5 && r == 2);
            mach(407, "p7-eis", platsch && w.takt == platsch + 8 && r > 1);
            mach(413, "p13-glocke", h.laeutet == 20);
            mach(414, "p14-feuer", feuer && w.takt == feuer + 5 && r > 1);
            mach(408, "p8-bumm", bumm && w.takt == bumm + 8);
            for (auto& g : w.ge) mach(409, "p9-dieb", g.lebt && g.dieb == 6 && laenge(g.pos - hofTorteOrt(w.plan.kampf[size_t(w.kampf)].f)) > 4);
            mach(410, "p10-wege3", r == 3 && !h.los && h.t == 200);
            mach(411, "p11-voll", r == 4 && h.los && h.t == 700);
            mach(412, "p12-geschafft", h.fertig == 60);
        }
        if (w.spiel.art == SA::Geschwader && w.kampf >= 0) {
            const auto& s = w.geschwader;
            static int platzt = 0, niest = 0, treffer = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::GwPlatzt) platzt = w.takt;
                if (q.art == EA::GwHatschi) niest = w.takt;
                if (q.art == EA::GwTrifft) treffer = w.takt;
            }
            const int r = w.spiel.runde;
            if (r == 2 && s.t == 170 && !niest) w.geschwader.staub.push_back(w.sp[1].pos - w.feldMitte() + V2{0, -.3f});  // fürs Bild
            mach(500, "gw0-bereit", w.wellenPause == 40);
            mach(501, "gw1-anfang", r == 1 && s.t == 100);
            mach(502, "gw2-treffer", r == 1 && treffer && w.takt == treffer + 6 && s.t > 200);
            mach(503, "gw3-niest", niest && w.takt == niest + 8);
            mach(504, "gw4-gold", s.goldDa && std::fabs(s.gold) < 9);
            mach(505, "gw5-dreier", s.dreier == 300);
            mach(506, "gw6-runde2", s.welle == 2 && s.t == 90);
            mach(507, "gw7-platzt", platzt && w.takt == platzt + 7);
            mach(508, "gw8-runde3", s.welle == 3 && s.t == 90);
            mach(1545, "gw10-schwaerme", s.welle == 4 && s.t == 90);
            mach(1546, "gw11-schlangen", s.welle == 5 && s.t == 90);
            mach(1547, "gw12-leibwache", s.welle == 6 && s.t == 90);
            mach(1548, "gw13-ansage", s.welle == 2 && s.pause == 40);
            mach(1549, "gw14-dick", std::any_of(s.bolzen.begin(), s.bolzen.end(), [](auto& b) { return b.voll && b.o.z < -5; }));
            mach(509, "gw9-fertig", s.fertig == 40);
        }
        if (w.spiel.art == SA::Suppe && w.kampf >= 0) {
            const auto& s = w.suppe;
            static int platsch = 0, ueber = 0, falsch = 0, faengt = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::SuPlatsch) platsch = w.takt;
                if (q.art == EA::SuUeber) ueber = w.takt;
                if (q.art == EA::SuFalsch) falsch = w.takt;
                if (q.art == EA::SuFaengt) faengt = w.takt;
            }
            const int r = w.spiel.runde;
            mach(530, "su0-bereit", w.wellenPause == 40);
            mach(531, "su1-anfang", r == 1 && s.uhr == 60);
            for (int i = 0; i < 4; i++) mach(532, "su2-traegt", s.traegt[size_t(i)] >= 0 && s.seit[size_t(i)] == 25 && s.uhr > 200);
            mach(533, "su3-platsch", platsch && w.takt == platsch + 5 && s.uhr > 300);
            if (r == 2 && s.uhr == 200) w.suppe.kocht = .8f;  // fürs Bild
            mach(534, "su4-kocht", r == 2 && s.uhr == 220);
            for (auto& q : s.maus) mach(535, "su5-maus", q.z == 1 && q.t == 40), mach(536, "su6-klettert", q.z == 2 && q.t == 30), mach(537, "su7-klaut", q.z == 3 && q.hat >= 0 && q.t == 20);
            mach(538, "su8-regale", s.faehrt == 35);
            for (int i = 0; i < 4; i++) mach(539, "su9-kuerbis", s.traegt[size_t(i)] == SU_ARTEN - 1 && s.seit[size_t(i)] == 40);
            mach(540, "su10-ruehren", s.alles && !s.pause && s.hiebe > w.suHiebe() / 2 && r == 3);
            mach(541, "su11-uebergekocht", ueber && w.takt == ueber + 6);
            mach(542, "su12-falsch", falsch && w.takt == falsch + 10), mach(543, "su13-faengt", faengt && w.takt == faengt + 6);
            mach(544, "su14-fertig", s.fertig == 60);
        }
        if (w.spiel.art == SA::Teller && w.kampf >= 0) {
            const auto& s = w.teller;
            static int faengt = 0, scherben = 0, heiss = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::TeFaengt) faengt = w.takt;
                if (q.art == EA::TeScherben) scherben = w.takt;
                if (q.art == EA::TeHeiss) heiss = w.takt;
            }
            const int r = w.spiel.runde;
            mach(550, "te0-bereit", w.wellenPause == 40);
            mach(551, "te1-holtaus", s.holtAus == 6 && s.geworfen > 1);
            mach(552, "te2-ring", r == 1 && s.wurf.size() > 1 && s.wurf[0].t * 2 > s.wurf[0].dauer);
            mach(553, "te3-faengt", faengt && w.takt == faengt + 6);
            mach(554, "te4-scherben", scherben && w.takt == scherben + 6);
            for (auto& q : s.wurf) mach(555, "te5-riese", q.art == 1 && q.t * 3 > q.dauer * 2), mach(556, "te6-kartoffel", q.art == 2 && q.t * 3 > q.dauer * 2), mach(557, "te7-torte", q.art == 3 && q.t * 3 > q.dauer * 2);
            mach(558, "te8-heiss", heiss && w.takt == heiss + 8);
            mach(559, "te9-runde3", r == 3 && s.hat > s.soll / 2);
            mach(560, "te10-fertig", s.fertig == 70);
        }
        if (w.spiel.art == SA::Ponyjagd && w.kampf >= 0) {
            const auto& s = w.jagd;
            static int frisst = 0, kracht = 0, plumps = 0, rumpelt = 0, trifft = 0, durch = 0, haut = 0, bumm = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::PjMoehre) frisst = w.takt;
                if (q.art == EA::PjKracht) kracht = w.takt;
                if (q.art == EA::PjPlumps) plumps = w.takt;
                if (q.art == EA::PjRumpelt) rumpelt = w.takt;
                if (q.art == EA::PjTrifft) trifft = w.takt;
                if (q.art == EA::PjDurch) durch = w.takt;
                if (q.art == EA::PjZurueck) haut = w.takt;
                if (q.art == EA::PjBumm) bumm = w.takt;
            }
            const int r = w.spiel.runde;
            mach(580, "pj0-bereit", w.wellenPause == 40), mach(581, "pj1-stehen", w.spiel.t > 0 && s.z == 0 && s.t == 40), mach(582, "pj2-reisst-aus", r == 1 && s.z == 2 && s.t == 50);
            mach(583, "pj3-moehre", frisst && w.takt == frisst + 6), mach(584, "pj4-hinterher", r == 1 && s.z == 1 && s.t == 100);
            if (s.z == 1 && s.fern < .05f && s.dran > 20) {  // mit den Tasten, wie Menschen es sehen
                Welt q = w;
                for (auto& p : q.sp) p.computer = false;
                const auto alt = std::array{viewArt[0], viewArt[1], viewArt[2], viewArt[3]};
                for (int i = 0; i < 4; i++) viewArt[i] = 1;
                std::swap(w, q), mach(585, "pj5-dran", true), std::swap(w, q);
                for (int i = 0; i < 4; i++) viewArt[i] = alt[size_t(i)];
            }
            mach(586, "pj6-klonk", trifft && w.takt == trifft + 4), mach(587, "pj7-kracht", kracht && w.takt == kracht + 16);
            mach(589, "pj9-huerden", r == 2 && s.z == 1 && s.t == 60);
            for (auto& q : s.r) mach(590, "pj10-sprung", q.hops == 18), mach(591, "pj11-am-boden", q.raus == 50);
            mach(592, "pj12-zielt", s.wirft == 40), mach(588, "pj8-fass", s.wirft == w.pjAnsage() + 24), mach(593, "pj13-plumps", plumps && w.takt == plumps + 8);
            mach(594, "pj14-rumpelt", rumpelt && w.takt == rumpelt + 6), mach(595, "pj15-vom-gaul", s.fertig == 14), mach(596, "pj16-im-sand", s.z == 3 && s.t == 125), mach(597, "pj17-hinaus", s.z == 4 && s.t == 90);
            for (auto& q : s.r) mach(1534, "pj18-voll", q.voll == 80), mach(1535, "pj19-schanze", q.satz > 1 && q.hops == 24);
            mach(1536, "pj20-zurueck", haut && w.takt == haut + 5), mach(1537, "pj21-bumm", bumm && w.takt == bumm + 5), mach(1538, "pj22-durch", durch && w.takt == durch + 6);
            mach(1539, "pj23-wiese", r == 2 && s.z == 1 && s.t == 260), mach(1540, "pj24-dorf", r == 3 && s.z == 1 && s.t == 300);
            for (int k = 1; k < 4; k++) mach(1540 + k, TextFormat("pj%d-tor", 24 + k), std::fabs(s.ab[size_t(k)] - s.kulisse() - 4) < .1f);
        }
        if (w.boss.art == BA::Knochenritter && w.bossKampf()) {
            const auto& b = w.boss;
            const auto& r = w.ritter;
            const bool an = b.z == BZ::Angriff;
            mach(600, "ri0-auftritt", b.z == BZ::Auftritt && b.t == 90), mach(601, "ri1-laeuft", b.z == BZ::Laeuft && b.t == 20);
            mach(602, "ri2-holt-aus", an && !b.angriff && !b.schritt && b.t == b.ansage - 8), mach(603, "ri3-zack", an && !b.angriff && b.schritt == 2 && b.t == 20);
            mach(604, "ri4-steckt", b.z == BZ::Wanken && !b.angriff && b.t == 30), mach(605, "ri5-wache", r.wache && b.t == 60), mach(606, "ri6-stoesst", an && b.angriff == 1 && b.schritt && b.t == 20);
            mach(607, "ri7-wirft", an && b.angriff == 2 && r.wurf[0].fliegt(b.t)), mach(608, "ri8-beide", an && b.angriff == 2 && r.wurf[1].fliegt(b.t));
            mach(609, "ri9-wackelt", b.z == BZ::Wandel && b.t == 80), mach(610, "ri10-kopf-ab", b.z == BZ::Wandel && b.t == 112);
            mach(611, "ri11-kopflos", r.ab && b.z == BZ::Laeuft && b.t == 30), mach(612, "ri12-ruft", an && b.angriff == 3 && b.t == b.ansage - 10), mach(613, "ri13-wirbelt", an && b.angriff == 3 && b.t == b.ansage + 40);
            for (auto& q : w.ereignisse) mach(614, "ri14-stolpert", q.art == EA::RiStolpert);
            mach(615, "ri15-gewankt", b.z == BZ::Wanken && b.angriff == 3 && b.t == 40), mach(616, "ri16-frei", b.z == BZ::Befreit && b.t == 40), mach(617, "ri17-verkehrt", b.z == BZ::Befreit && b.t == 100);
            for (int k = 0; k < int(r.leuchter.size()); k++) mach(618, "ri18-reif", b.z == BZ::Laeuft && w.leuchterReif(k)), mach(619, "ri19-kracht", r.leuchter[size_t(k)].z == LZ_LIEGT && r.leuchter[size_t(k)].t == 6);
        }
        if (w.plan.tischAb < 1e8f && w.kampf < 0) {
            for (auto& q : w.ereignisse) mach(570, "ta0-winzig", q.art == EA::Winzig);
            for (int k = 0; k < 5; k++) mach(571 + k, TextFormat("ta%d-tafel", k + 1), w.sp[0].pos.x > 112 + k * 9.f * 2);
        }
        if (w.plan.nummer == "6-5") {
            const auto& b = w.boss;
            const auto& s = w.koenig;
            const bool da = b.art == BA::Staubkoenig && w.bossKampf();
            auto an = [&](int a, int t) { return da && b.z == BZ::Angriff && b.angriff == a && b.t == t; };
            static int klingt = 0, geschafft = 0, zahl = 0;
            for (auto& q : w.ereignisse) klingt = q.art == EA::StkKlingt ? w.takt : klingt, zahl += q.art == EA::StkKlingt, geschafft = q.art == EA::StkGeschafft ? w.takt : geschafft;
            mach(700, "kg0-start", w.takt == 60), mach(701, "kg1-zwilling", w.kampf == 0 && w.wellenPause <= 0 && w.gegnerzahl() > 2 && w.takt % 97 == 0), mach(702, "kg2-warten", w.kampf < 0 && w.kampfZahl == 1 && w.sp[0].pos.x > 72);
            mach(703, "kg3-auftritt", da && b.z == BZ::Auftritt && b.t == 60), mach(704, "kg4-sog", an(0, b.ansage + 90)), mach(705, "kg5-hustet", da && !s.riesig && b.z == BZ::Luecke && b.schritt < 0 && b.t == 20), mach(706, "kg6-haende", an(1, std::max(26, b.ansage * 3 / 4) - 6)), mach(707, "kg7-sucht", an(2, 50)), mach(708, "kg8-taucht", an(2, 24 + 44 + std::max(26, b.ansage * 3 / 4) + 22));
            mach(709, "kg9-wandel", da && b.z == BZ::Wandel && b.t == 80), mach(710, "kg10-riese", da && s.riesig && b.z == BZ::Laeuft && b.t == 20), mach(711, "kg11-patscht", an(3, 46 + std::max(26, b.ansage * 3 / 4) + 16)), mach(712, "kg12-hand", da && s.hand.z == 4 && b.t == 30);
            for (int k = 0; k < 3; k++) mach(713 + k, TextFormat("kg%d-erinnert", 13 + k), da && s.wer == k && s.geist.t == 40 + b.ansage + 20);
            mach(716, "kg16-licht", an(5, 110)), mach(717, "kg17-sturm", da && s.sturm == 60), mach(718, "kg18-ring", da && s.sturm > 230 && s.ring == 85 && !s.stille), mach(719, "kg19-spielt", da && s.spielt[0] >= 0 && s.stein[size_t(s.spielt[0])] > .5f), mach(720, "kg20-klingt", klingt && w.takt == klingt + 16);
            mach(721, "kg21-vier", zahl >= 4 && w.takt == klingt + 70), mach(722, "kg22-still", s.stille == 90), mach(723, "kg23-druecken", s.umarmt > .4f), mach(724, "kg24-fertig", geschafft && w.takt == geschafft + 70), mach(725, "kg25-frei", geschafft && w.takt == geschafft + 240), mach(726, "kg26-ziel", geschafft && w.kampf < 0 && w.sp[0].pos.x > 112);
        }
        if (w.plan.nummer == "7-4") {
            static std::array<int, 12> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja ? w.takt : am[k]; };
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::MumieBand), merk(1, q.art == EA::MumieStolpert), merk(2, q.art == EA::MumieZieht), merk(3, q.art == EA::MumieDreht), merk(4, q.art == EA::MumieFrei), merk(5, q.art == EA::WurfHebt);
                merk(6, q.art == EA::WurfFliegt), merk(7, q.art == EA::KurbelDreht), merk(8, q.art == EA::KeTrifft), merk(9, q.art == EA::SxFast), merk(10, q.art == EA::SxRichtig), merk(11, q.art == EA::KeWackelt);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1380, "py0-band", nach(0, 5)), mach(1381, "py1-liegt", nach(1, 12)), mach(1382, "py2-zieht", nach(2, 25)), mach(1383, "py3-kreisel", nach(3, 20)), mach(1384, "py4-frei", nach(4, 20)), mach(1385, "py5-hebt", nach(5, 12));
            mach(1386, "py6-fliegt", nach(6, 16)), mach(1387, "py7-kurbel", nach(7, 40)), mach(1388, "py8-kegelt", nach(8, 8)), mach(1389, "py9-wackelt", nach(11, 8)), mach(1390, "py10-fast", nach(9, 25)), mach(1391, "py11-richtig", nach(10, 25));
            if (w.kampf >= 0 && w.spiel.art == SA::Kegeln) mach(1392, "py12-bahn", w.wellenPause == 40), mach(1393, "py13-bahn-fertig", w.bahn.fertig == 60);
            if (w.kampf >= 0 && w.spiel.art == SA::Sphinx)
                mach(1394, "py14-sphinx", w.wellenPause == 40), mach(1395, "py15-tafel", w.sphinx.offen == 30), mach(1396, "py16-dieb", std::any_of(w.sphinx.dieb.begin(), w.sphinx.dieb.end(), [](auto& q) { return q.lebt && q.t == 60; })), mach(1397, "py17-fertig", w.sphinx.fertig == 90);
            for (int k = 0; k < 8; k++) mach(1398 + k, TextFormat("py%d-weg", k + 20), w.kampf < 0 && w.sp[0].pos.x > std::array{6.f, 22.f, 66.f, 80.f, 122.f, 142.f, 150.f, 162.f}[size_t(k)]);
            mach(1406, "py28-nord", w.kampf == 2 && w.wellenPause == 0);
        }
        if (w.plan.nummer == "7-5") {
            static std::array<int, 14> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja ? w.takt : am[k]; };
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::KorbBoing), merk(1, q.art == EA::KorbVorbei), merk(2, q.art == EA::ZweiOffen), merk(3, q.art == EA::RkSticht), merk(4, q.art == EA::RkRuettelt), merk(5, q.art == EA::RkStaub), merk(6, q.art == EA::RkRollt);
                merk(7, q.art == EA::RkSchere), merk(8, q.art == EA::RkTakt), merk(9, q.art == EA::RkKind), merk(10, q.art == EA::RkKichert), merk(11, q.art == EA::RkPrallt && q.wert < .5f), merk(12, q.art == EA::RkMerkt);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1409, "rk0-boing", nach(0, 6)), mach(1410, "rk1-vorbei", nach(1, 6)), mach(1411, "rk2-schlaeft", nach(2, 70)), mach(1412, "rk3-sticht", nach(3, 4)), mach(1413, "rk4-ruettelt", nach(4, 20) && w.rkSteckt()), mach(1414, "rk5-staub", nach(5, 12));
            mach(1415, "rk6-rollt", nach(6, 26)), mach(1416, "rk7-schere", nach(7, 5)), mach(1417, "rk8-tschk", nach(8, 8)), mach(1418, "rk9-kinder", nach(9, 60)), mach(1419, "rk10-kichert", nach(10, 12)), mach(1420, "rk11-prallt", nach(11, 3)), mach(1421, "rk12-merkt", nach(12, 8));
            for (size_t k = 0; k < w.zwei.size() && k < 3; k++) mach(1422 + int(k), TextFormat("rk%d-korb", int(k) + 13), !w.zwei[k].offen && w.zwei[k].auf < .1f && laenge(w.sp[0].pos - w.plan.zwei[k].griff[0]) < 4), mach(1425 + int(k), TextFormat("rk%d-tanzt", int(k) + 16), !w.zwei[k].offen && w.zwei[k].auf > .97f);
            if (w.kampf >= 0 && w.boss.art == BA::Rasselina) {
                const auto& b = w.boss;
                const bool an = b.z == BZ::Angriff;
                mach(1428, "rk19-auftritt", b.z == BZ::Auftritt && b.t == 60), mach(1429, "rk20-laeuft", b.z == BZ::Laeuft && b.t == 20), mach(1430, "rk21-wankt", b.z == BZ::Wanken && b.t == 60), mach(1431, "rk22-frei", b.z == BZ::Befreit && b.t == 90), mach(1432, "rk23-holt-aus", an && b.angriff == 2 && b.t == 20), mach(1433, "rk24-steckt", w.rkSteckt() && w.rassel.lang - w.rassel.steckt == 40);
            }
            for (int k = 0; k < 9; k++) mach(1434 + k, TextFormat("rk%d-weg", k + 25), w.kampf < 0 && laenge(w.sp[0].pos - std::array{V2{8, 2}, V2{50, 2}, V2{100, 2}, V2{113, 22}, V2{116, 38}, V2{66, 38}, V2{14, 54}, V2{41, 74}, V2{88, 74}}[size_t(k)]) < 3);
            mach(1443, "rk34-wartet", w.kampf < 0 && w.kampfZahl == int(w.plan.kampf.size()) - 1 && w.sp[0].pos.x > 97 && w.sp[0].pos.z > 60);
        }
        if (w.plan.nebel) {
            static std::array<int, 14> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja ? w.takt : am[k]; };
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::IrrNah), merk(1, q.art == EA::IrrFalsch), merk(2, q.art == EA::IrrRichtig), merk(3, q.art == EA::KnJagt), merk(4, q.art == EA::KnZischt), merk(5, q.art == EA::KnKnoten), merk(6, q.art == EA::KnLos), merk(7, q.art == EA::NbHat);
                merk(8, q.art == EA::NbBlitz && q.nach.x > .5f), merk(9, q.art == EA::NbBuh), merk(10, q.art == EA::NbHusch), merk(11, q.art == EA::NbKommt && q.wert > .5f);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1480, "nb0-gabel", nach(0, 100)), mach(1481, "nb1-falsch", nach(1, 24)), mach(1482, "nb2-richtig", nach(2, 50)), mach(1483, "nb3-jagt", nach(3, 90)), mach(1484, "nb4-zischt", nach(4, 24)), mach(1485, "nb5-knoten", nach(5, 60)), mach(1486, "nb6-los", nach(6, 14));
            mach(1487, "nb7-leuchtet", nach(7, 160)), mach(1488, "nb8-blitz", nach(8, 6)), mach(1489, "nb9-buh", nach(9, 5)), mach(1490, "nb10-husch", nach(10, 16)), mach(1491, "nb11-muhme", nach(11, 200));
            if (w.nbLaeuft()) mach(1492, "nb12-anfang", w.spiel.runde == 1 && w.nb.t == 60), mach(1493, "nb13-zwei", w.spiel.runde == 2 && w.nb.t == 330), mach(1494, "nb14-fertig", w.nb.fertig == 80);
            mach(1495, "nb15-haus", w.sp[0].pos.x > w.plan.ziel.x - 5 && w.kampf < 0);
            for (int k = 0; k < 10; k++) mach(1500 + k, TextFormat("nb%d-weg", k + 20), w.kampf < 0 && w.sp[0].pos.x > 6 + 33.f * float(k));
        }
        if (w.plan.moor) {
            static std::array<int, 14> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja ? w.takt : am[k]; };
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::TeichPlumps), merk(1, q.art == EA::WiederDa), merk(2, q.art == EA::BlattWackelt), merk(3, q.art == EA::WippeFliegt), merk(4, q.art == EA::KrokoRollt), merk(5, q.art == EA::KrokoAuf), merk(6, q.art == EA::KrokoSchnapp);
                merk(7, q.art == EA::KrokoHaelt), merk(8, q.art == EA::FmSchnappt), merk(9, q.art == EA::FmKlebt), merk(10, q.art == EA::FmPlumps), merk(11, q.art == EA::KrokoSteht), merk(12, q.art == EA::KurbelDreht), merk(13, q.art == EA::ZweiOffen);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            for (int i = 0; i < 4; i++) mach(793, "mo18-blattsprung", w.sp[size_t(i)].aktiv && w.sp[size_t(i)].z == SZ::Luft && w.sp[size_t(i)].vy < 0 && w.blattBei(w.sp[size_t(i)].pos) >= 0);
            mach(1450, "mo0-plumps", nach(0, 14)), mach(1451, "mo1-wieder", nach(1, 9)), mach(1452, "mo2-wackelt", nach(2, 20)), mach(1453, "mo3-wippe", nach(3, 18)), mach(1454, "mo4-rollt", nach(4, 20)), mach(1455, "mo5-auf", nach(5, 16));
            mach(1456, "mo6-schnapp", nach(6, 6)), mach(1457, "mo7-haelt", nach(7, 20)), mach(1458, "mo8-zunge", nach(8, 7)), mach(1459, "mo9-klebt", nach(9, 20)), mach(1460, "mo10-plumps", nach(10, 10)), mach(1461, "mo11-steht", nach(11, 12)), mach(1462, "mo12-seil", nach(12, 20)), mach(1463, "mo13-bruecke", nach(13, 60));
            if (w.kampf >= 0 && w.spiel.art == SA::Froschmaul) mach(1464, "mo14-maul", w.wellenPause == 40), mach(1465, "mo15-schwarm", w.spiel.runde == 2 && w.frosch.t == 200), mach(1466, "mo16-brummer", w.spiel.runde == 3 && w.frosch.t == 160), mach(1467, "mo17-fertig", w.frosch.fertig == 80);
            for (int k = 0; k < 12; k++) mach(1468 + k, TextFormat("mo%d-weg", k + 20), w.kampf < 0 && w.sp[0].pos.x > 6 + 25.f * float(k));
        }
        if (!w.quak.empty() && w.plan.zwei[0].art == 5) {
            static std::array<int, 20> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja ? w.takt : am[k]; };
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::EchoVor), merk(1, q.art == EA::EchoIhr), merk(2, q.art == EA::EchoJa), merk(3, q.art == EA::EchoNein), merk(4, q.art == EA::ZweiOffen), merk(5, q.art == EA::KroeteBlaeht), merk(6, q.art == EA::KroeteZunge), merk(7, q.art == EA::KroeteSchluckt);
                merk(8, q.art == EA::KroeteKegelt), merk(9, q.art == EA::KroeteRuelpst), merk(10, q.art == EA::BsDuckt), merk(11, q.art == EA::BsHuepft), merk(12, q.art == EA::BsRutscht), merk(13, q.art == EA::BsPlatsch), merk(14, q.art == EA::BsPlatsch && q.nach.x > 2.5f), merk(15, q.art == EA::BsKommt && q.wert > 2.5f), merk(16, q.art == EA::TeichPlumps);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1550, "qk0-vor", nach(0, 10)), mach(1551, "qk1-ihr", nach(1, 12)), mach(1552, "qk2-ja", nach(2, 8)), mach(1553, "qk3-nein", nach(3, 14)), mach(1554, "qk4-offen", nach(4, 40)), mach(1555, "qk5-blaeht", nach(5, 34)), mach(1556, "qk6-zunge", nach(6, 3)), mach(1557, "qk7-schluckt", nach(7, 6));
            mach(1558, "qk8-rund", nach(7, 60)), mach(1559, "qk9-kegelt", nach(8, 14)), mach(1560, "qk10-ruelpst", nach(9, 10)), mach(1561, "qk11-duckt", nach(10, 28)), mach(1562, "qk12-huepft", nach(11, 7)), mach(1563, "qk13-rutscht", nach(12, 12)), mach(1564, "qk14-platsch", nach(13, 8)), mach(1565, "qk15-omaweg", nach(14, 12)), mach(1566, "qk16-oma", nach(15, 120)), mach(1567, "qk17-nass", nach(16, 20));
            if (w.bsLaeuft()) mach(1568, "qk18-anfang", w.spiel.runde == 1 && w.sumo.t == 90), mach(1569, "qk19-zwei", w.spiel.runde == 2 && w.sumo.t == 330), mach(1570, "qk20-fertig", w.sumo.fertig == 80), mach(1571, "qk21-kippt", laenge(w.sumo.kipp) > .5f);
            mach(1572, "qk22-ziel", w.sp[0].pos.x > w.plan.ziel.x - 5 && w.kampf < 0), mach(1573, "qk23-bruecke", nach(4, 170));
            for (int k = 0; k < 10; k++) mach(1580 + k, TextFormat("qk%d-weg", k + 30), w.kampf < 0 && w.sp[0].pos.x > 6 + 32.f * float(k));
        }
        if (w.plan.nummer == "8-5" || w.zpLaeuft()) {
            static std::array<int, 26> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja && !am[k] ? w.takt : am[k]; };  // das erste Mal
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::GmAuf), merk(1, q.art == EA::GmKlemmt), merk(2, q.art == EA::GmSchnapp), merk(3, q.art == EA::GmHaps), merk(4, q.art == EA::GmKaut), merk(5, q.art == EA::GmRollt), merk(6, q.art == EA::GmHebt), merk(7, q.art == EA::GmFegt), merk(8, q.art == EA::GmHicks), merk(9, q.art == EA::GmSpritzt);
                merk(10, q.art == EA::GmTaucht), merk(11, q.art == EA::GmNimmt), merk(12, q.art == EA::ZpBlank), merk(13, q.art == EA::ZpKlebt), merk(14, q.art == EA::ZpSpuelt), merk(15, q.art == EA::ZpAaa), merk(16, q.art == EA::ZpMmm), merk(17, q.art == EA::ZpKneift), merk(18, q.art == EA::ZpPlopp), merk(19, q.art == EA::BossFrei), merk(20, q.art == EA::GmBlubbert), merk(21, q.art == EA::GmKnackt);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1600, "gm0-auf", nach(0, 40)), mach(1601, "gm1-klemmt", nach(1, 60)), mach(1602, "gm2-schnapp", nach(2, 6)), mach(1603, "gm3-haps", nach(3, 3)), mach(1604, "gm4-kaut", nach(4, 16)), mach(1605, "gm5-rollt", nach(5, 80)), mach(1606, "gm6-hebt", nach(6, 34)), mach(1607, "gm7-fegt", nach(7, 0)), mach(1608, "gm8-hicks", nach(8, 24)), mach(1609, "gm9-strahl", nach(9, 60));
            mach(1610, "gm10-taucht", nach(20, 30)), mach(1611, "gm11-traegt", nach(11, 60)), mach(1612, "gm12-blank", nach(12, 6)), mach(1613, "gm13-klebt", nach(13, 4)), mach(1614, "gm14-spuelt", nach(14, 34)), mach(1615, "gm15-welle", nach(14, 95)), mach(1616, "gm16-aaa", nach(15, 50)), mach(1617, "gm17-mmm", nach(16, 30)), mach(1618, "gm18-kneift", nach(17, 10)), mach(1619, "gm19-plopp", nach(18, 24)), mach(1620, "gm20-tuba", nach(18, 120));
            mach(1621, "gm21-frei", nach(19, 100)), mach(1622, "gm22-knackt", nach(21, 20)), mach(1623, "gm23-putzen", w.zpLaeuft() && w.spiel.runde == 1 && w.zaehne.t == 60), mach(1624, "gm24-schleime", w.zpLaeuft() && w.spiel.runde == 2 && w.zaehne.t == 420), mach(1625, "gm25-auftritt", w.boss.art == BA::Grossmaul && w.boss.z == BZ::Auftritt && w.boss.t == 60), mach(1626, "gm26-hicks2", nach(8, 58)), mach(1627, "gm27-rollt2", nach(5, 130));
            for (int k = 0; k < 9; k++) mach(1630 + k, TextFormat("gm%d-weg", k + 30), w.kampf < 0 && w.sp[0].pos.x > 6 + 24.5f * float(k));
        }
        if (w.plan.pilze) {
            static std::array<int, 20> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja && !am[k] ? w.takt : am[k]; };  // das erste Mal
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::PilzHuepf), merk(1, q.art == EA::PilzHuepf && q.pos.x > 30), merk(2, q.art == EA::RiesenLandet && q.wert > 1.5f), merk(3, q.art == EA::RiesenFliegt), merk(4, q.art == EA::SchneckeLos), merk(5, q.art == EA::SchneckeFaellt), merk(6, q.art == EA::SchneckeHoch), merk(7, q.art == EA::SchneckePlatt);
                merk(8, q.art == EA::GkHops), merk(9, q.art == EA::GkMoos), merk(10, q.art == EA::GkBett), merk(11, q.art == EA::GkZuDick), merk(12, q.art == EA::GkFertig), merk(13, q.art == EA::GkRunde && q.wert > 2.5f), merk(14, q.art == EA::RiesenAllein);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1740, "pg0-huepf", nach(0, 4)), mach(1741, "pg1-luft", nach(0, 34)), mach(1742, "pg2-see", nach(1, 26)), mach(1743, "pg3-riese", nach(2, 0)), mach(1744, "pg4-riesehoch", nach(2, 39)), mach(1745, "pg5-fliegt", nach(3, 10)), mach(1746, "pg6-steg", nach(3, 130)), mach(1747, "pg7-schatten", nach(4, 30)), mach(1748, "pg8-faellt", nach(5, -4) || nach(5, 1)), mach(1749, "pg9-steckt", nach(5, 50)), mach(1750, "pg10-klettert", nach(6, 26)), mach(1751, "pg11-platt", nach(7, 6));
            if (w.gkLaeuft()) mach(1752, "pg12-stube", w.spiel.runde == 1 && w.stube.t == 60), mach(1753, "pg13-fangen", w.spiel.runde == 1 && w.stube.t == 520), mach(1754, "pg14-mehr", w.spiel.runde == 2 && w.stube.imBett > 4);
            mach(1755, "pg15-hops", nach(8, 4)), mach(1756, "pg16-moos", nach(9, 6)), mach(1757, "pg17-bett", nach(10, 14)), mach(1758, "pg18-zudick", nach(11, 8)), mach(1759, "pg19-wach", nach(12, 70)), mach(1760, "pg20-dick", w.gkLaeuft() && w.spiel.runde == 3 && std::any_of(w.stube.kind.begin(), w.stube.kind.end(), [](auto& q) { return q.dick && q.z == GK_FLIEGT && q.t == 60; }));
            for (int k = 0; k < 14; k++) mach(1761 + k, TextFormat("pg%d-weg", k + 21), w.kampf < 0 && w.sp[0].pos.x > 4 + 24.f * float(k));
        }
        if (!w.plan.gleis.empty()) {
            static std::array<int, 32> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja && !am[k] ? w.takt : am[k]; };  // das erste Mal
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::LoreKlingelt), merk(1, q.art == EA::LoreRollt), merk(2, q.art == EA::LorePlatt), merk(3, q.art == EA::WeicheKlackt), merk(4, q.art == EA::FrachtLos), merk(5, q.art == EA::FrachtRichtig), merk(6, q.art == EA::FrachtFalsch), merk(7, q.art == EA::FrachtHeu), merk(8, q.art == EA::FrachtRums);
                merk(9, q.art == EA::KarreScharrt), merk(10, q.art == EA::KarreLos), merk(11, q.art == EA::KarreKippt), merk(12, q.art == EA::BtKlingt && q.nach.z > .5f), merk(13, q.art == EA::BtLos), merk(14, q.art == EA::BtSteckt), merk(15, q.art == EA::BtRattert), merk(16, q.art == EA::BtDreht && q.wert > .5f), merk(17, q.art == EA::BtTaucht), merk(18, q.art == EA::BtHoch);
                merk(19, q.art == EA::BtSchicht), merk(20, q.art == EA::BtRums), merk(21, q.art == EA::LoreRollt && w.kampf >= 0);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1775, "gb0-klingelt", nach(0, 40)), mach(1776, "gb1-rollt", nach(1, 50)), mach(1777, "gb2-platt", nach(2, 6)), mach(1778, "gb3-weiche", nach(3, 20)), mach(1779, "gb4-fracht", nach(4, 40)), mach(1780, "gb5-richtig", nach(5, 5)), mach(1781, "gb6-falsch", nach(6, 14)), mach(1782, "gb7-heu", nach(7, 14)), mach(1783, "gb8-rums", nach(8, 12)), mach(1784, "gb9-scharrt", nach(9, 24)), mach(1785, "gb10-rennt", nach(10, 16)), mach(1786, "gb11-kippt", nach(11, 40));
            mach(1787, "gb12-laeutet", nach(12, 12)), mach(1788, "gb13-faehrt", nach(13, 8)), mach(1789, "gb14-steckt", nach(14, 60)), mach(1790, "gb15-brocken", nach(15, 30)), mach(1791, "gb16-dreht", nach(16, 3)), mach(1792, "gb17-taucht", nach(17, 40)), mach(1793, "gb18-hoch", nach(18, 5)), mach(1794, "gb19-schicht", nach(19, 80)), mach(1795, "gb20-nurfels", nach(20, 8)), mach(1796, "gb21-kampflore", nach(21, 40)), mach(1797, "gb22-rums2", nach(8, 60));
            mach(1798, "gb23-berta", w.bossKampf() && w.boss.t == 40);
            for (int k = 0; k < 20; k++) mach(1800 + k, TextFormat("gb%d-weg", k + 24), w.kampf < 0 && w.sp[0].pos.x > 4 + 16.f * float(k));
        }
        if (std::any_of(w.plan.kampf.begin(), w.plan.kampf.end(), [](auto& k) { return k.boss == BA::Granit; })) {
            static std::array<int, 32> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja && !am[k] ? w.takt : am[k]; };  // das erste Mal
            for (auto& q : w.ereignisse) merk(0, q.art == EA::GrDroht), merk(1, q.art == EA::GrSperrt), merk(2, q.art == EA::GrSaust), merk(3, q.art == EA::GrDaneben), merk(4, q.art == EA::GrSteckt), merk(5, q.art == EA::GrKichert), merk(6, q.art == EA::GrHoch), merk(7, q.art == EA::Sprung && w.granit.auf[size_t(std::clamp(int(q.wert), 0, 3))] > 0), merk(8, q.art == EA::GrOben), merk(9, q.art == EA::GrHaut), merk(10, q.art == EA::GrStolpert), merk(11, q.art == EA::GrRutscht), merk(12, q.art == EA::GrWischt), merk(13, q.art == EA::GrWischtLos), merk(14, q.art == EA::GrHolt), merk(15, q.art == EA::GrKlatscht), merk(16, q.art == EA::GrHaa), merk(17, q.art == EA::GrTschi), merk(18, q.art == EA::GrHilft), merk(19, q.art == EA::DnRunde), merk(20, q.art == EA::DnSagt), merk(21, q.art == EA::DnKippt), merk(22, q.art == EA::DnFaellt), merk(23, q.art == EA::DnFaellt), merk(24, q.art == EA::DnStellt), merk(25, q.art == EA::DnHaelt), merk(26, q.art == EA::DnWeiter), merk(27, q.art == EA::DnFertig);
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1862, "gt0-droht", nach(0, 70)), mach(1863, "gt1-sperrt", nach(1, 12)), mach(1864, "gt2-saust", nach(2, 3)), mach(1865, "gt3-daneben", nach(3, 14)), mach(1866, "gt4-steckt", nach(4, 50)), mach(1867, "gt5-kichert", nach(5, 40)), mach(1868, "gt6-hoch", nach(6, 50)), mach(1869, "gt7-hopst", nach(7, 12)), mach(1870, "gt8-oben", nach(8, 20)), mach(1871, "gt9-haut", nach(9, 4)), mach(1872, "gt10-stolpert", nach(10, 10)), mach(1873, "gt11-rutscht", nach(11, 20)), mach(1874, "gt12-wischt", nach(12, 30)), mach(1875, "gt13-fegt", nach(13, 40)), mach(1876, "gt14-holt", nach(14, 30)), mach(1877, "gt15-klatscht", nach(15, 3)), mach(1878, "gt16-haa", nach(16, 36)), mach(1879, "gt17-tschi", nach(17, 30)), mach(1880, "gt18-hilft", nach(18, 20)), mach(1881, "gt19-dorf", nach(19, 60)), mach(1882, "gt20-sagt", nach(20, 40)), mach(1883, "gt21-kippt", nach(21, 60)), mach(1884, "gt22-faellt", nach(22, 24)), mach(1885, "gt23-faengt", nach(23, 80)), mach(1886, "gt24-stellt", nach(24, 14)), mach(1887, "gt25-haelt", nach(25, 14)), mach(1888, "gt26-weiter", nach(26, 14)), mach(1889, "gt27-fertig", nach(27, 100));
            mach(1892, "gt30-auftritt", w.boss.art == BA::Granit && w.boss.z == BZ::Auftritt && w.boss.t == 50), mach(1893, "gt31-stille", w.boss.art == BA::Granit && w.boss.z == BZ::Befreit && w.boss.t == 110), mach(1894, "gt32-schlaeft", w.boss.art == BA::Granit && w.boss.z == BZ::Befreit && w.boss.t == 230);
            mach(1895, "gt33-vorher", w.kampf < 0 && w.sp[0].pos.x > 243), mach(1896, "gt34-kopf", w.kampf < 0 && w.sp[0].pos.x > 276);
        }
        if (w.plan.schafe) {
            static std::array<int, 24> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja && !am[k] ? w.takt : am[k]; };  // das erste Mal
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::HerdeKlingelt), merk(1, q.art == EA::HerdeLos), merk(2, q.art == EA::TraumSchlaeft), merk(3, q.art == EA::IgelRollt), merk(4, q.art == EA::IgelSchiesst), merk(5, q.art == EA::IgelWieder), merk(6, q.art == EA::DeckeFasst), merk(7, q.art == EA::DeckeSpannt), merk(8, q.art == EA::ZweiOffen);
                merk(9, q.art == EA::PsRunde), merk(10, q.art == EA::PsGleich), merk(11, q.art == EA::PsStill), merk(12, q.art == EA::PsErwischt), merk(13, q.art == EA::PsBringt), merk(14, q.art == EA::PsTeddy), merk(15, q.art == EA::PsFertig), merk(16, q.art == EA::IgelPieks);
            }
            for (int i = 0; i < 4; i++) merk(17, w.sp[size_t(i)].aktiv && w.kampf < 0 && w.schafMit[size_t(i)] >= 0);
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1820, "ps0-klingelt", nach(0, 50)), mach(1821, "ps1-herde", nach(1, 90)), mach(1822, "ps2-schlaeft", nach(2, 40)), mach(1823, "ps3-rollt", nach(3, 30)), mach(1824, "ps4-schiesst", nach(4, 14)), mach(1825, "ps5-nackt", nach(4, 80)), mach(1826, "ps6-decke", nach(6, 60)), mach(1827, "ps7-straff", nach(7, 5)), mach(1828, "ps8-warm", nach(8, 30));
            mach(1829, "ps9-start", nach(9, 60)), mach(1830, "ps10-gleich", nach(10, 40)), mach(1831, "ps11-still", nach(11, 40)), mach(1832, "ps12-erwischt", nach(12, 10)), mach(1833, "ps13-bringt", nach(13, 8)), mach(1834, "ps14-teddy", nach(14, 200)), mach(1835, "ps15-fertig", nach(15, 60)), mach(1836, "ps16-reitet", nach(17, 70)), mach(1837, "ps17-pieks", nach(16, 3));
            for (int k = 0; k < 22; k++) mach(1840 + k, TextFormat("ps%d-weg", k + 20), w.kampf < 0 && w.sp[0].pos.x > 4 + 15.f * float(k));
        }
        if (w.plan.hoehle && w.plan.nummer == "9-1") {
            static std::array<int, 20> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja && !am[k] ? w.takt : am[k]; };  // das erste Mal
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::Klingt && w.kampf < 0), merk(1, q.art == EA::KlangFlackert), merk(2, q.art == EA::TeichPlumps), merk(3, q.art == EA::WiederDa), merk(4, q.art == EA::SchwarmPackt), merk(5, q.art == EA::SchwarmFaellt), merk(6, q.art == EA::BuFund);
                merk(7, q.art == EA::BuWeg && q.nach.z > 5), merk(8, q.art == EA::BuPlatt), merk(9, q.art == EA::BuStampft && q.nach.z > .5f), merk(10, q.art == EA::BuBricht), merk(11, q.art == EA::BuFertig), merk(12, q.art == EA::BuWackelt), merk(13, q.art == EA::BuKlonk), merk(14, q.art == EA::BuRunde && q.wert > 1.5f);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1700, "hl0-klingt", nach(0, 8)), mach(1701, "hl1-bruecke", nach(0, 130)), mach(1702, "hl2-flackert", nach(1, 60)), mach(1703, "hl3-olli", nach(2, 24)), mach(1704, "hl4-spuckt", nach(3, 14)), mach(1705, "hl5-schwarm", nach(4, -1) || nach(4, 30)), mach(1706, "hl6-faellt", nach(5, 6)), mach(1707, "hl7-liegt", nach(5, 60));
            if (w.buLaeuft()) mach(1708, "hl8-schacht", w.spiel.runde == 1 && w.buddel.t == 40), mach(1709, "hl9-buddeln", w.spiel.runde == 1 && w.buddel.t == 420), mach(1710, "hl10-tiefer", w.spiel.runde == 2 && w.buddel.hier > 3);
            mach(1711, "hl11-fund", nach(6, 4)), mach(1712, "hl12-gruppe", nach(7, 3)), mach(1713, "hl13-platt", nach(8, 10)), mach(1714, "hl14-stampft", nach(9, 6)), mach(1715, "hl15-bricht", nach(10, 5)), mach(1716, "hl16-fertig", nach(11, 40)), mach(1717, "hl17-wackelt", nach(12, 20)), mach(1718, "hl18-klonk", nach(13, 2)), mach(1719, "hl19-runde", nach(14, 30));
            for (int k = 0; k < 13; k++) mach(1720 + k, TextFormat("hl%d-weg", k + 20), w.kampf < 0 && w.sp[0].pos.x > 6 + 24.f * float(k));
        }
        if (!w.plan.stapf.empty()) {
            static std::array<int, 20> am{};
            const auto merk = [&](size_t k, bool ja) { am[k] = ja ? w.takt : am[k]; };
            for (auto& q : w.ereignisse) {
                merk(0, q.art == EA::StapfTritt && w.kampf < 0), merk(1, q.art == EA::StapfPlatt && q.wert >= 0), merk(2, q.art == EA::StapfPlatt && q.wert < 0), merk(3, q.art == EA::KzHebt), merk(4, q.art == EA::KzStampft), merk(5, q.art == EA::KzSteckt), merk(6, q.art == EA::KzSchlaeft);
                merk(7, q.art == EA::KzWackelt), merk(8, q.art == EA::KzBeide), merk(9, q.art == EA::KzSitzt), merk(10, q.art == EA::KzSchuettelt), merk(11, q.art == EA::KzGeht), merk(12, q.art == EA::KzHinein), merk(13, q.art == EA::KzHuepft), merk(14, q.art == EA::KzRuecken);
                merk(15, q.art == EA::KzZeiger), merk(16, q.art == EA::KzSessel), merk(17, q.art == EA::KzRuht), merk(18, q.art == EA::KzFasst), merk(19, q.art == EA::StapfTritt && w.kampf >= 0);
            }
            const auto nach = [&](size_t k, int t) { return am[k] && w.takt == am[k] + t; };
            mach(1510, "kz0-tritt", nach(0, 4)), mach(1511, "kz1-platt", nach(1, 16)), mach(1512, "kz2-gegner-platt", nach(2, 5)), mach(1513, "kz3-hebt", nach(3, 18)), mach(1514, "kz4-stampft", nach(4, 3)), mach(1515, "kz5-steckt", nach(5, 50));
            mach(1516, "kz6-schlaeft", nach(6, 20)), mach(1517, "kz7-wackelt", nach(7, 45)), mach(1518, "kz8-ziehen", nach(8, 40)), mach(1519, "kz9-sitzt", nach(9, 40)), mach(1520, "kz10-ziegel", nach(10, 24)), mach(1521, "kz11-geht", nach(11, 70));
            mach(1522, "kz12-stube", nach(12, 50)), mach(1523, "kz13-huepft", nach(13, 18)), mach(1524, "kz14-ruecken", nach(14, 30)), mach(1525, "kz15-zeiger", nach(15, 40)), mach(1526, "kz16-sessel", nach(16, 62)), mach(1527, "kz17-ruht", nach(17, 60)), mach(1528, "kz18-einer-zieht", nach(18, 12));
            mach(1529, "kz19-tritt-im-kampf", nach(19, 3)), mach(1530, "kz20-schatten", nach(0, 38)), mach(1531, "kz21-hinein", w.boss.art == BA::Knarz && w.boss.z == BZ::Wandel && w.boss.t == 55), mach(1532, "kz22-auftritt", w.boss.art == BA::Knarz && w.boss.z == BZ::Auftritt && w.boss.t == 60);
            for (int k = 0; k < 10; k++) mach(1533 + k, TextFormat("kz%d-weg", k + 23), w.kampf < 0 && w.sp[0].pos.x > 6 + 33.f * float(k));
        }
        if (!w.plan.strand)
            for (size_t k = 0; k < w.zwei.size() && k < 2; k++) mach(1407 + int(k), TextFormat("zw%d-vor-der-schlucht", int(k)), w.kampf < 0 && !w.zwei[k].offen && laenge(w.sp[0].pos - w.plan.zwei[k].griff[0]) < 4);
        if (w.plan.strand) {
            static int hoch = 0, bums = 0, packt = 0, nass = 0, muschel = 0, glocke = 0, rums = 0, krabbe = 0, gespuelt = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::BuddlerHoch) hoch = w.takt;
                if (q.art == EA::BuddlerBums) bums = w.takt;
                if (q.art == EA::KrabbePackt) packt = w.takt;
                if (q.art == EA::FlutTrifft) gespuelt = w.takt;
                if (q.art == EA::PlPlatsch) nass = w.takt;
                if (q.art == EA::PlMuschel) muschel = w.takt;
                if (q.art == EA::FlGlocke) glocke = w.takt;
                if (q.art == EA::FlRumst) rums = w.takt;
                if (q.art == EA::FlKrabbeWeg) krabbe = w.takt;
            }
            float wie = 0;
            const FP flut = w.flutPhase(&wie);
            mach(620, "st0-warnt", flut == FP::Warnt && wie > .6f && w.sp[0].pos.x > 10), mach(621, "st1-welle", flut == FP::Trifft && wie > .45f && w.sp[0].pos.x > 10);
            mach(622, "st2-gespuelt", gespuelt && w.takt == gespuelt + 6), mach(623, "st3-packt", packt && w.takt == packt + 12), mach(624, "st4-buddler", hoch && w.takt == hoch + 14), mach(625, "st5-holz", bums && w.takt == bums + 10);
            for (auto& q : w.ge) mach(626, "st6-huegel", q.lebt && q.art == Art::Buddler && q.z == GZ::Ansage && q.t == 25), mach(627, "st7-schnappt", q.lebt && q.art == Art::Krabbe && q.z == GZ::Ansage && q.t == q.dauer - 12);
            if (w.spiel.art == SA::Planken && w.kampf >= 0) {
                const auto& s = w.planken;
                const int r = w.spiel.runde;
                mach(630, "pl0-bereit", w.wellenPause == 40), mach(631, "pl1-huepft", r == 1 && s.t == 150), mach(632, "pl2-platsch", nass && w.takt == nass + 8), mach(633, "pl3-blase", nass && w.takt == nass + 45);
                mach(634, "pl4-muschel", muschel && w.takt == muschel + 6), mach(635, "pl5-treibt", r == 2 && s.t % 400 == 200), mach(636, "pl6-luft", r == 2 && w.sp[0].z == SZ::Luft && w.sp[0].vy < 0);
                mach(638, "pl8-walze", r == 3 && w.plO(0).x > 2 * PL_RUNDE + 11), mach(639, "pl9-fertig", s.fertig == 60);
                for (auto& q : s.p) mach(640, "pl10-sinkt", q.last > .75f && !q.weg);
            }
            if (w.spiel.art == SA::Strandgut && w.kampf >= 0) {
                const auto& s = w.strandgut;
                const int r = w.spiel.runde;
                static int drin = 0, weg = 0;
                for (auto& q : w.ereignisse) drin = q.art == EA::SgDrin ? w.takt : drin, weg = q.art == EA::SgKrabbeWeg ? w.takt : weg;
                mach(670, "sg0-bereit", w.wellenPause == 40), mach(671, "sg1-angespuelt", r == 1 && s.uhr == 100), mach(672, "sg2-traegt", s.traegt[0] >= 0 && s.seit[0] == 20), mach(673, "sg3-drin", drin && w.takt == drin + 7);
                for (auto& q : s.st) mach(674, "sg4-fliegt", q.z == 4 && q.t == q.dauer / 2), mach(675, "sg5-spuelt", q.z == 6 && q.t == 25);
                for (auto& q : s.krabbe) mach(676, "sg6-krabbe", q.z == 1 && q.t == 60), mach(677, "sg7-klaut", q.z == 2 && q.t == 30);
                mach(678, "sg8-weg", weg && w.takt == weg + 14), mach(679, "sg9-schwer", r == 3 && std::any_of(s.traegt.begin(), s.traegt.end(), [&](int t) { return t >= 0 && s.st[size_t(t)].art >= SG_SCHWER; })), mach(680, "sg10-fertig", s.fertig == 60);
            }
            if (w.spiel.art == SA::Tauchen && w.kampf >= 0) {
                const auto& s = w.tauchen;
                const int r = w.spiel.runde;
                static int nimmt = 0, stupst = 0, kitzelt = 0, drin = 0;
                for (auto& q : w.ereignisse) nimmt = q.art == EA::TaNimmt ? w.takt : nimmt, stupst = q.art == EA::TaStupst ? w.takt : stupst, kitzelt = q.art == EA::TaKitzelt ? w.takt : kitzelt, drin = q.art == EA::TaDrin ? w.takt : drin;
                mach(690, "ta0-guss", w.wellenPause == 70), mach(691, "ta1-unten", w.wellenPause == 10), mach(692, "ta2-taucht", r == 1 && s.uhr == 200), mach(693, "ta3-schatz", nimmt && w.takt == nimmt + 6), mach(694, "ta4-drin", drin && w.takt == drin + 6);
                mach(695, "ta5-stupst", stupst && w.takt == stupst + 10), mach(696, "ta6-stroemung", r == 2 && s.uhr == 260), mach(697, "ta7-truhe", std::any_of(s.traegt.begin(), s.traegt.end(), [](int t) { return t == TA_GROSS; }));
                mach(698, "ta8-schlapp", std::any_of(s.schlapp.begin(), s.schlapp.end(), [](int t) { return t == 40; })), mach(699, "ta9-dunkel", r == 3 && s.uhr == 240), mach(700, "ta10-kitzelt", kitzelt && w.takt == kitzelt + 8);
                mach(701, "ta11-knapp", *std::min_element(s.luft.begin(), s.luft.end()) < .22f && !s.pause), mach(702, "ta12-hoch", s.fertig == 80), mach(703, "ta13-draussen", s.fertig == TA_HOCH + 55);
            }
            if (w.spiel.art == SA::Spiegel && w.kampf >= 0) {
                const auto& s = w.spiegel;
                const int r = w.spiel.runde;
                static int dreht = 0, schiebt = 0, weg = 0;
                for (auto& q : w.ereignisse) dreht = q.art == EA::SpDreht ? w.takt : dreht, schiebt = q.art == EA::SpSchiebt ? w.takt : schiebt, weg = q.art == EA::SpMotteWeg ? w.takt : weg;
                if (r == 2 && s.uhr == 90) w.spiegel.kommt = 1;  // fürs Bild kommt die Motte gleich
                mach(710, "sp0-bereit", w.wellenPause == 40), mach(711, "sp1-start", r == 1 && s.uhr == 60), mach(712, "sp2-dreht", dreht && w.takt == dreht + 5), mach(713, "sp3-hell", r == 2 && s.pause == 100);
                mach(714, "sp4-zwei", r == 2 && s.uhr == 120), mach(715, "sp5-zwei-hell", r == 3 && s.pause == 100), mach(716, "sp6-schiene", r == 3 && s.uhr == 60), mach(717, "sp7-schiebt", schiebt && w.takt == schiebt + 8);
                for (auto& q : s.motte) mach(718, "sp8-motte", q.z == 1 && q.t == 80), mach(719, "sp9-blind", q.z == 2 && q.t == 20);
                mach(720, "sp10-weg", weg && w.takt == weg + 8), mach(721, "sp11-fertig", s.fertig == 60);
            }
            if (w.spiel.art == SA::Schiff && w.kampf >= 0) {
                const auto& s = w.schiff;
                const int r = w.spiel.runde;
                static int schuss = 0, turm = 0, knall = 0, leck = 0, rums = 0, burg = 0;
                for (auto& q : w.ereignisse) schuss = q.art == EA::SfSchuss ? w.takt : schuss, turm = q.art == EA::SfTurmWeg ? w.takt : turm, knall = q.art == EA::SfEinschlag ? w.takt : knall, leck = q.art == EA::SfFlickt ? w.takt : leck, rums = q.art == EA::SfRumst ? w.takt : rums, burg = q.art == EA::SfFestungWeg ? w.takt : burg;
                mach(740, "sf0-blende", w.wellenPause == 80), mach(741, "sf1-bereit", w.wellenPause == 30), mach(742, "sf2-start", r == 1 && s.uhr == 300), mach(743, "sf3-schuss", schuss && w.takt == schuss + 6), mach(744, "sf4-turm", turm && w.takt == turm + 10);
                mach(745, "sf5-ziel", std::any_of(s.schuss.begin(), s.schuss.end(), [](auto& q) { return q.t > q.dauer * 6 / 10; })), mach(746, "sf6-einschlag", knall && w.takt == knall + 6), mach(747, "sf7-flickt", leck && w.takt == leck + 4), mach(748, "sf8-rums", rums && w.takt == rums + 6);
                mach(749, "sf9-traegt", std::any_of(s.traegt.begin(), s.traegt.end(), [](int t) { return t > 0; })), mach(750, "sf10-nass", s.wasser > .3f), mach(751, "sf11-zwei", r == 2 && s.uhr == 900), mach(752, "sf12-festung", s.festung == 120), mach(753, "sf13-burg-weg", burg && w.takt == burg + 14), mach(754, "sf14-fertig", s.fertig == 60), mach(755, "sf15-land", s.fertig == SF_LAND + 40);
            }
            if (w.spiel.art == SA::Sandburg && w.kampf >= 0) {
                const auto& s = w.burg;
                const int r = w.spiel.runde;
                static int baut = 0, bricht = 0, daheim = 0, gestemmt = 0;
                for (auto& q : w.ereignisse) baut = q.art == EA::WlBaut ? w.takt : baut, bricht = q.art == EA::WlBricht ? w.takt : bricht, daheim = q.art == EA::WlDaheim ? w.takt : daheim, gestemmt = q.art == EA::WlHaelt && q.nach.x > .5f ? w.takt : gestemmt;
                mach(780, "wl0-blende", w.wellenPause == 80), mach(781, "wl1-bereit", w.wellenPause == 30), mach(782, "wl2-schaufelt", r == 1 && s.uhr == 200), mach(783, "wl3-baut", baut && w.takt == baut + 8 && s.uhr > 500), mach(784, "wl4-gleich", r == 1 && s.welle == 1 && s.frist == 100);
                mach(785, "wl5-rollt", r > 1 && s.flut == WL_DA - 30), mach(786, "wl6-stemmt", gestemmt && w.takt == gestemmt + 6), mach(787, "wl7-bricht", bricht && w.takt == bricht + 14), mach(788, "wl8-fort", std::any_of(s.kind.begin(), s.kind.end(), [](auto& q) { return q.z == 1 && q.t == 40; })), mach(789, "wl9-traegt", std::any_of(s.kind.begin(), s.kind.end(), [](auto& q) { return q.z == 2 && q.t == 20; }));
                mach(790, "wl10-daheim", daheim && w.takt == daheim + 10), mach(791, "wl11-drei", r == 3 && s.frist == 60), mach(792, "wl12-fertig", s.fertig == 70);
            }
            if (w.plan.wueste) {
                static int zieht = 0, sinkt = 0, raus = 0, steckt = 0, sitzt = 0, daneben = 0, kippt = 0, klonk = 0;
                for (auto& q : w.ereignisse) zieht = q.art == EA::SandZieht ? w.takt : zieht, sinkt = q.art == EA::SandSinkt ? w.takt : sinkt, raus = q.art == EA::SandRaus ? w.takt : raus, steckt = q.art == EA::SandSteckt ? w.takt : steckt, sitzt = q.art == EA::StichSitzt ? w.takt : sitzt, daneben = q.art == EA::StichSteckt ? w.takt : daneben, kippt = q.art == EA::RadKippt ? w.takt : kippt, klonk = q.art == EA::RadKlonk ? w.takt : klonk;
                mach(1300, "wu0-anfang", w.takt == 40), mach(1301, "wu1-zieht", zieht && w.takt == zieht + 24), mach(1302, "wu2-sinkt", sinkt && w.takt == sinkt + 10), mach(1303, "wu3-raus", raus && w.takt == raus + 12), mach(1304, "wu4-steckt", steckt && w.takt == steckt + 30);
                mach(1305, "wu5-stich", sitzt && w.takt == sitzt + 2), mach(1306, "wu6-daneben", daneben && w.takt == daneben + 14), mach(1307, "wu7-kippt", kippt && w.takt == kippt + 20), mach(1308, "wu8-klonk", klonk && w.takt == klonk + 4);
                for (auto& q : w.ge) mach(1309, "wu9-ansage", q.lebt && q.art == Art::Skorpion && q.z == GZ::Ansage && q.t == q.dauer - 6), mach(1310, "wu10-rollt", q.lebt && q.rad > 2.5f);
                if (w.takt == 60 && w.plan.nummer == "7-1") {  // die Computerhelden gehen drum herum, also fürs Bild nachgestellt
                    Welt q = w;
                    q.sp[0].pos = w.plan.treibsand[0].pos, q.sp[0].sinkt = 9, q.sp[0].sinkAus = 1, q.sp[1].pos = w.plan.treibsand[0].pos + V2{-1.5f, .2f};
                    q.sp[2].pos = w.plan.treibsand[1].pos, q.sp[2].z = SZ::Luft, q.sp[2].y = 2.2f, q.sp[2].vy = 6;
                    zweimal("7-1-wu2-sinkt", [&] { viewZeichne(q, e, true); });
                }
                for (int k = 0; k < 5; k++) mach(1311 + k, TextFormat("wu%d-weg", k + 11), w.kampf < 0 && w.sp[0].pos.x > std::array{12.f, 34.f, 62.f, 96.f, 130.f}[size_t(k)]);
            }
            for (size_t k = 0; k < w.zwei.size() && k < 2; k++) {
                static int offen = 0;
                for (auto& q : w.ereignisse) offen = q.art == EA::ZweiOffen ? w.takt : offen;
                mach(1200 + int(k), TextFormat("zw%d-tor", int(k)), !w.zwei[k].offen && w.zwei[k].auf > .4f), mach(1202, "zw2-offen", offen && w.takt == offen + 25);
                mach(1209, "zw3-davor", w.kampf < 0 && !w.zwei[k].offen && laenge(w.sp[0].pos - w.plan.zwei[k].ort) < 9);
            }
            if (w.plan.nummer == "7-3") {
                static int haelt = 0, weg = 0, bumm = 0, welle = 0, patsch = 0, happs = 0, satt = 0, spuckt = 0, pustet = 0;
                for (auto& q : w.ereignisse)
                    haelt = q.art == EA::SturmHaelt ? w.takt : haelt, weg = q.art == EA::SturmWeg ? w.takt : weg, bumm = q.art == EA::SturmBumm ? w.takt : bumm, welle = q.art == EA::RuSpringt ? w.takt : welle,
                    patsch = q.art == EA::RuPatsch ? w.takt : patsch, happs = q.art == EA::RuHapps ? w.takt : happs, satt = q.art == EA::RuSatt ? w.takt : satt, spuckt = q.art == EA::RuKern ? w.takt : spuckt, pustet = q.art == EA::RuPustet ? w.takt : pustet;
                mach(1203, "ru2-haelt", haelt && w.takt == haelt + 20 && w.sturm.kraft > .5f), mach(1204, "ru3-weg", weg && w.takt == weg + 8), mach(1205, "ru4-bumm", bumm && w.takt == bumm + 5);
                mach(1206, "ru5-zieht", w.sturm.z == SW::Zieht && w.sturm.t == 40 && w.kampf < 0), mach(1207, "ru6-pustet", w.sturm.z == SW::Pustet && w.sturm.t == 40 && w.kampf < 0);
                for (auto& l : w.sturm.lauf) mach(1208, "ru7-laeufer", l.lebt && l.t > 60 && fabsf(l.pos.x - w.sp[0].pos.x) < 7);
                if (w.kampf >= 0 && w.boss.art == BA::Ruediger) {
                    const auto& b = w.boss;
                    const auto& r = w.ruediger;
                    const bool an = b.z == BZ::Angriff;
                    mach(1210, "rb0-auftritt", b.z == BZ::Auftritt && b.t == 60), mach(1211, "rb1-huegel", b.z == BZ::Laeuft && b.luft && b.t == 20), mach(1212, "rb2-raus", welle && w.takt == welle + 8), mach(1213, "rb3-buckel", an && b.angriff == 1 && b.luft && laenge(w.ge[size_t(b.teil[0])].pos - b.von) > 5);
                    mach(1214, "rb4-spuckt", spuckt && w.takt == spuckt + 14), mach(1215, "rb5-saugt", an && b.angriff == 3 && b.t == b.ansage + 50), mach(1216, "rb6-pustet", pustet && w.takt == pustet + 12);
                    mach(1217, "rb7-schwanz", an && b.angriff == 4 && r.schwanzT == r.schwanzLang * 2 / 3), mach(1218, "rb8-patsch", patsch && w.takt == patsch + 3), mach(1219, "rb9-schaut", an && b.angriff == 5 && b.t == 60);
                    mach(1220, "rb10-happs", happs && w.takt == happs + 8), mach(1221, "rb11-satt", satt && w.takt == satt + 40), mach(1222, "rb12-trudi", r.hoerer == 4 && an && b.t > 20), mach(1223, "rb13-frei", b.z == BZ::Befreit && b.t == 90);
                }
                for (int k = 0; k < 7; k++) mach(1224 + k, TextFormat("ru%d-weg", k + 11), w.kampf < 0 && w.sp[0].pos.x > std::array{6.f, 30.f, 84.f, 131.f, 172.f, 250.f, 362.f}[size_t(k)]);
            }
            if (w.plan.nummer == "7-2") {
                static int pffft = 0, echt = 0, schnapp = 0, raus = 0, da_ = 0;
                for (auto& q : w.ereignisse) pffft = q.art == EA::LuftWeg ? w.takt : pffft, echt = q.art == EA::OaseEcht ? w.takt : echt, schnapp = q.art == EA::Schnapp ? w.takt : schnapp, raus = q.art == EA::LoeweRaus ? w.takt : raus, da_ = q.art == EA::KlumpenDa ? w.takt : da_;
                mach(1350, "oa0-pffft", pffft && w.takt == pffft + 7), mach(1351, "oa1-echt", echt && w.takt == echt + 30), mach(1352, "oa2-schnapp", schnapp && w.takt == schnapp + 6), mach(1353, "oa3-raus", raus && w.takt == raus + 25), mach(1354, "oa4-klumpen", da_ && w.takt == da_ + 5);
                for (auto& q : w.ge) {
                    if (!q.lebt || q.art != Art::Loewe) continue;
                    mach(1355, "oa5-sitzt", q.zahl == 1 && q.z == GZ::Laeuft && q.t > 20), mach(1356, "oa6-zielt", q.zahl == 2 && q.t == 22), mach(1357, "oa7-wirft", q.zahl == 2 && q.t == q.dauer - 12), mach(1358, "oa8-sog", q.zahl == 3 && q.t == 70), mach(1359, "oa9-graebt", q.zahl == 5 && q.t == 14);
                }
                mach(1360, "oa10-luft", w.kampf == 1 && !w.trugOffen && w.wellenPause == 0 && std::count_if(w.ge.begin(), w.ge.end(), [](auto& q) { return nurLuft(q) && q.z == GZ::Laeuft; }) > 2);
                for (int k = 0; k < 5; k++) mach(1361 + k, TextFormat("oa%d-weg", k + 11), w.kampf < 0 && w.sp[0].pos.x > std::array{6.f, 24.f, 78.f, 90.f, 150.f}[size_t(k)]);
            }
            if (w.spiel.art == SA::Huetchen && w.kampf >= 0) {
                const auto& s = w.huetchen;
                const int r = w.spiel.runde;
                mach(1370, "hu0-bereit", w.wellenPause == 40), mach(1371, "hu1-zeigt", r == 1 && s.phase == HU_ZEIGT && s.t == 70), mach(1372, "hu2-mischt", r == 1 && s.phase == HU_MISCHT && s.zug == 1 && s.t == s.dauer / 2), mach(1373, "hu3-waehlt", s.phase == HU_WAEHLT && s.sicher == 20), mach(1374, "hu4-hoch", r == 1 && s.phase == HU_HOCH && s.t == 60);
                mach(1375, "hu5-alle", s.phase == HU_HOCH && s.t == 128), mach(1376, "hu6-drei", r == 3 && s.phase == HU_ZEIGT && s.t == 70), mach(1377, "hu7-kreis", r == 3 && s.phase == HU_MISCHT && s.zug == 2 && s.t == s.dauer / 2), mach(1378, "hu8-fertig", s.fertig == 60);
            }
            if (w.spiel.art == SA::Teppich && w.kampf >= 0) {
                const auto& s = w.teppich;
                const int r = w.spiel.runde;
                static int ring = 0, rumst = 0, haengt = 0, geier = 0, sprung = 0;
                for (auto& q : w.ereignisse) ring = q.art == EA::TpRing ? w.takt : ring, rumst = q.art == EA::TpRumst ? w.takt : rumst, haengt = q.art == EA::TpHaengt ? w.takt : haengt, geier = q.art == EA::TpGeierWeg ? w.takt : geier, sprung = q.art == EA::TpSprung ? w.takt : sprung;
                mach(1330, "tp0-bereit", w.wellenPause == 40), mach(1331, "tp1-ein", s.ein == 60), mach(1332, "tp2-start", r == 1 && s.uhr == 60), mach(1333, "tp3-fliegt", r == 1 && s.uhr == 420), mach(1334, "tp4-hoch", s.y > 7 && s.vy > 0);
                mach(1335, "tp5-ring", ring && w.takt == ring + 4), mach(1336, "tp6-rumst", rumst && w.takt == rumst + 5), mach(1337, "tp7-haengt", haengt && w.takt == haengt + 60), mach(1338, "tp8-geier-weg", geier && w.takt == geier + 6);
                for (auto& q : s.geier) mach(1339, "tp9-geier", q.z == 2 && q.t == 20);
                if (!da[1337] && r == 1 && s.fahrt > 60) {
                    da[1337] = true;
                    Welt q = w;
                    q.teppich.haengt = {120, 0, 90, 0}, q.teppich.wackelt = 30, q.teppich.faden = 2;
                    for (int t = 0; t < 45; t++) q.tick({});
                    zweimal("7-1-tp7-haengt", [&] { viewZeichne(q, e, true); });
                }
                mach(1340, "tp10-zwei", r == 2 && !s.pause && s.fahrt > s.bis * .5f), mach(1341, "tp11-drei", r == 3 && !s.pause && s.fahrt > s.bis * .6f), mach(1342, "tp12-sprung", sprung && w.takt == sprung + 40), mach(1343, "tp13-fertig", s.fertig == 60), mach(1344, "tp14-da", s.fertig == TP_LAND + 40);
            }
            if (w.plan.glut) {
                static int teilt = 0, hebt = 0, klebt = 0, kalt = 0, welle = 0;
                for (auto& q : w.ereignisse) teilt = q.art == EA::MurmelTeilt ? w.takt : teilt, hebt = q.art == EA::SchlotHebt && q.wert >= 0 ? w.takt : hebt, klebt = q.art == EA::MurmelKlebt ? w.takt : klebt, kalt = q.art == EA::KaeferKalt ? w.takt : kalt, welle = q.art == EA::KaeferWelle ? w.takt : welle;
                mach(820, "gl0-anfang", w.takt == 40), mach(821, "gl1-hebt", hebt && w.takt == hebt + 14), mach(822, "gl2-teilt", teilt && w.takt == teilt + 12), mach(823, "gl3-klebt", klebt && w.takt == klebt + 8), mach(824, "gl4-kalt", kalt && w.takt == kalt + 10), mach(825, "gl5-welle", welle && w.takt == welle + 6);
                for (auto& q : w.ge) mach(826, "gl6-springt", q.lebt && q.art == Art::Murmel && q.z == GZ::Ansage && q.t == q.dauer - 9), mach(827, "gl7-gluehend", q.lebt && gluehend(q) && q.z == GZ::Laeuft && q.zahl == KAEFER_KALT + 40);
                for (int k = 0; k < 5; k++) mach(828 + k, TextFormat("gl%d-weg", k + 8), w.kampf < 0 && w.sp[0].pos.x > (w.plan.nummer == "6-4" ? std::array{16.f, 26.f, 66.f, 118.f, 172.f} : w.plan.nummer == "6-3" ? std::array{16.f, 64.f, 112.f, 152.f, 204.f} : w.eimer.kr.nx || w.plan.nummer == "6-2" ? std::array{16.f, 50.f, 95.f, 112.f, 200.f} : std::array{20.f, 50.f, 216.f, 257.f, 314.f})[size_t(k)]);
            }
            if (w.spiel.art == SA::Flucht && w.kampf >= 0) {
                const auto& s = w.flucht;
                const int r = w.spiel.runde;
                static int heiss = 0, bricht = 0, maus = 0, puff = 0;
                for (auto& q : w.ereignisse) heiss = q.art == EA::FuHeiss || q.art == EA::FuFaellt ? w.takt : heiss, bricht = q.art == EA::FuBricht ? w.takt : bricht, maus = q.art == EA::FuMaus ? w.takt : maus, puff = q.art == EA::SchlotHebt && q.wert >= 0 ? w.takt : puff;
                mach(840, "fu0-bereit", w.wellenPause == 40), mach(841, "fu1-start", r == 1 && s.uhr == 60), mach(842, "fu2-rennt", r == 1 && s.uhr == 300), mach(843, "fu3-geroell", bricht && w.takt == bricht + 5), mach(844, "fu4-maus", maus && w.takt == maus + 12);
                mach(845, "fu5-heiss", heiss && w.takt == heiss + 22), mach(846, "fu6-puff", puff && w.takt == puff + 20), mach(847, "fu7-knapp", s.kommt && s.uhr == s.kommt + 20), mach(848, "fu8-pause", s.pause == 70), mach(849, "fu9-stein", std::any_of(s.stein.begin(), s.stein.end(), [](auto& q) { return q.t == FU_FAELLT - 14; }));
                mach(850, "fu10-drei", r == 3 && s.uhr > 400), mach(851, "fu11-fertig", s.fertig == 60);
            }
            if (w.spiel.art == SA::Loren && w.kampf >= 0) {
                const auto& s = w.loren;
                const int r = w.spiel.runde;
                static int rums = 0, kaputt = 0, bricht = 0, sprung = 0;
                for (auto& q : w.ereignisse) rums = q.art == EA::LrRumst ? w.takt : rums, kaputt = q.art == EA::LrZerfaellt ? w.takt : kaputt, bricht = q.art == EA::LrBricht ? w.takt : bricht, sprung = q.art == EA::LrSprung ? w.takt : sprung;
                mach(860, "lr0-bereit", w.wellenPause == 40), mach(861, "lr1-ein", s.ein == 16), mach(862, "lr2-start", r == 1 && s.uhr == 200), mach(863, "lr3-hops", s.lore[0].hoch > .9f), mach(864, "lr4-rums", rums && w.takt == rums + 8), mach(865, "lr5-zerfaellt", kaputt && w.takt == kaputt + 12);
                mach(866, "lr6-mit", kaputt && w.takt == kaputt + 120), mach(867, "lr7-bricht", bricht && w.takt == bricht + 4), mach(868, "lr8-tor", s.bis - s.fahrt < 6 && !s.pause && !s.fertig), mach(869, "lr9-sprung", sprung && w.takt == sprung + 90);
                for (auto& q : s.maus) mach(870, "lr10-fleder", q.z == 2 && q.t == 30);
                mach(871, "lr11-drei", r == 3 && s.fahrt > 80), mach(872, "lr12-satz", s.fertig == 80), mach(873, "lr13-da", s.fertig == LR_LAND + 40);
            }
            if (w.spiel.art == SA::Eimer && w.kampf >= 0) {
                const auto& s = w.eimer;
                const int r = w.spiel.runde;
                static int guss = 0, faengt = 0, landet = 0, heiss = 0, bruecke = 0, fels = 0, platzt = 0;
                for (auto& q : w.ereignisse) guss = q.art == EA::EiGiesst ? w.takt : guss, faengt = q.art == EA::EiFaengt ? w.takt : faengt, landet = q.art == EA::EiLandet ? w.takt : landet, heiss = q.art == EA::KrHeiss ? w.takt : heiss, bruecke = q.art == EA::EiBruecke ? w.takt : bruecke, fels = q.art == EA::EiBlaseFest ? w.takt : fels, platzt = q.art == EA::EiBlasePlatzt ? w.takt : platzt;
                mach(880, "ei0-bereit", w.wellenPause == 40), mach(881, "ei1-start", r == 1 && s.uhr == 90), mach(882, "ei2-giesst", guss && w.takt == guss + 10), mach(883, "ei3-faengt", faengt && w.takt == faengt + 6), mach(884, "ei4-landet", landet && w.takt == landet + 10), mach(885, "ei5-heiss", heiss && w.takt == heiss + 20);
                mach(886, "ei6-bruecke", bruecke && w.takt == bruecke + 80), mach(887, "ei7-blase", s.blase.t == 150), mach(888, "ei8-fels", fels && w.takt == fels + 8), mach(889, "ei9-platzt", platzt && w.takt == platzt + 6), mach(890, "ei10-drei", r == 3 && guss && w.takt == guss + 30), mach(891, "ei11-fertig", s.fertig == 70);
                for (auto& q : s.e) mach(892, "ei12-fliegt", q.z == 2 && q.t == 16 && q.voll);
            }
            if (w.spiel.art == SA::Frost && w.kampf >= 0) {
                const auto& s = w.frost;
                const int r = w.spiel.runde;
                static int kuehlt = 0, faengt = 0, schmilzt = 0, pustet = 0, starr = 0;
                for (auto& q : w.ereignisse) kuehlt = q.art == EA::FrKuehlt ? w.takt : kuehlt, faengt = q.art == EA::FrFang ? w.takt : faengt, schmilzt = q.art == EA::FrSchmilzt ? w.takt : schmilzt, pustet = q.art == EA::FrPustet ? w.takt : pustet, starr = q.art == EA::FrStarr ? w.takt : starr;
                mach(900, "fr0-bereit", w.wellenPause == 40), mach(901, "fr1-start", r == 1 && s.uhr == 100), mach(902, "fr2-spur", s.zellen[0] > 60), mach(903, "fr3-kuehlt", kuehlt && w.takt == kuehlt + 8), mach(904, "fr4-faengt", faengt && w.takt == faengt + 14), mach(905, "fr5-schmilzt", schmilzt && w.takt == schmilzt + 10);
                mach(906, "fr6-pustet", pustet && w.takt == pustet + 8), mach(907, "fr7-starr", starr && w.takt == starr + 30), mach(908, "fr8-kalt", s.pause == 90), mach(909, "fr9-zwei", r == 2 && s.uhr > 600 && s.prozent() > 25), mach(910, "fr10-drei", r == 3 && s.prozent() > 30), mach(911, "fr11-fertig", s.fertig == 70);
                for (int i = 0; i < 4; i++) mach(912, "fr12-warm", w.sp[size_t(i)].aktiv && w.frWarm(i) < 30);
            }
            if (w.spiel.art == SA::Feuerwerk && w.kampf >= 0) {
                const auto& s = w.feuerwerk;
                const int r = w.spiel.runde;
                static int gold = 0, haus = 0, trifft = 0, kette = 0;
                for (auto& q : w.ereignisse) gold = q.art == EA::FwGold ? w.takt : gold, haus = q.art == EA::FwHaus ? w.takt : haus, trifft = q.art == EA::FwTrifft ? w.takt : trifft, kette = q.art == EA::FwFaengt && q.nach.x > 2.5f ? w.takt : kette;
                mach(920, "fw0-bereit", w.wellenPause == 40), mach(921, "fw1-start", r == 1 && s.uhr == 220), mach(922, "fw2-kette", kette && w.takt == kette + 12), mach(923, "fw3-gold", gold && w.takt == gold + 20), mach(924, "fw4-haus", haus && w.takt == haus + 10), mach(925, "fw5-freund", s.steht == 130);
                mach(926, "fw6-zwei", r == 2 && s.uhr == 700), mach(927, "fw7-riese", trifft && w.takt == trifft + 8), mach(928, "fw8-drei", r == 3 && s.uhr == 900), mach(929, "fw9-dunkel", s.dunkel == 60), mach(930, "fw10-fertig", s.fertig == 120), mach(931, "fw11-ende", s.fertig == 280);
            }
            if (w.spiel.art == SA::Zugleich && w.kampf >= 0) {
                const auto& s = w.zg;
                const int r = w.spiel.runde;
                static int huepft = 0, gibt = 0, ha = 0, hatschi = 0, kopf = 0, wirft = 0;
                for (auto& q : w.ereignisse) huepft = q.art == EA::ZgHuepft ? w.takt : huepft, gibt = q.art == EA::ZgGibt && q.nach.x > .5f ? w.takt : gibt, ha = q.art == EA::ZgHa ? w.takt : ha, hatschi = q.art == EA::ZgHatschi ? w.takt : hatschi, kopf = q.art == EA::ZgKopfAb ? w.takt : kopf, wirft = q.art == EA::ZgWirft ? w.takt : wirft;
                mach(940, "zg0-bereit", w.wellenPause == 40), mach(941, "zg1-start", r == 1 && s.uhr == 150), mach(942, "zg2-huepft", huepft && w.takt == huepft + 20), mach(943, "zg3-gibt", gibt && w.takt == gibt + 8), mach(944, "zg4-tat", r == 1 && s.tat == 60), mach(945, "zg5-alle", r == 1 && s.tat == 108), mach(946, "zg6-knall", s.tat == 124);
                mach(947, "zg7-kopf", kopf && w.takt == kopf + 70), mach(948, "zg8-zwei", r == 2 && s.uhr == 400), mach(949, "zg9-ha", ha && w.takt == ha + 100), mach(950, "zg10-hatschi", hatschi && w.takt == hatschi + 10), mach(951, "zg11-wirft", wirft && w.takt == wirft + 16), mach(952, "zg12-drei", r == 3 && s.uhr == 500), mach(953, "zg13-tat3", r == 3 && s.tat == 106), mach(954, "zg14-fertig", s.fertig == 100), mach(955, "zg15-bogen", s.tor == 2 && s.uhr == 200);
            }
            if (w.boss.art == BA::Drache && w.bossKampf()) {
                const auto& s = w.drache;
                const auto& b = w.boss;
                const auto an = [&](int a, int t) { return b.z == BZ::Angriff && b.angriff == a && b.t == t; };
                static int hatschi = 0, landet = 0;
                for (auto& q : w.ereignisse) hatschi = q.art == EA::DrHatschi ? w.takt : hatschi, landet = q.art == EA::DrLandet ? w.takt : landet;
                mach(956, "dr0-auftritt", b.z == BZ::Auftritt && b.t == 50), mach(957, "dr1-ha", an(0, b.ansage * 2 / 5)), mach(958, "dr2-haaa", an(0, b.ansage - 8)), mach(959, "dr3-hatschi", hatschi && w.takt == hatschi + 9), mach(960, "dr4-liegt", s.liegt == 40);
                mach(961, "dr5-wind", an(1, b.ansage + 80)), mach(962, "dr6-feger", an(2, b.ansage + 14)), mach(963, "dr7-klopft", an(2, b.ansage - 10)), mach(964, "dr8-wandel", b.z == BZ::Wandel && b.t == 60), mach(965, "dr9-hebt", an(3, b.ansage - 6)), mach(966, "dr10-fliegt", an(3, b.ansage + 26)), mach(967, "dr11-sinkt", an(3, b.ansage + DR_FLUG + 34));
                mach(968, "dr12-seite", landet && w.takt == landet + 40), mach(969, "dr13-hicks", an(4, b.ansage + 9)), mach(970, "dr14-wankt", b.z == BZ::Wanken && b.t == 40), mach(971, "dr15-tuch", s.tuch == 80 && !s.troet), mach(972, "dr16-zieht", s.zieht > .5f && s.zieht < .56f), mach(973, "dr17-troet", s.troet == 50), mach(974, "dr18-frei", b.z == BZ::Befreit && b.t == 80);
                mach(975, "dr19-ha-seite", s.seite && an(0, b.ansage - 8)), mach(976, "dr20-feger-seite", s.seite && an(2, b.ansage + 14)), mach(977, "dr21-liegt-seite", s.seite == 2 && s.liegt == 40);
            }
            if (w.plan.nummer == "6-4") {
                static int weg = 0;
                for (auto& q : w.ereignisse) weg = q.art == EA::PlatzFrei && w.kampfZahl == 2 ? w.takt : weg;
                mach(996, "dr22-winkt", weg && w.takt == weg + 50), mach(997, "dr23-fort", weg && w.takt == weg + 95);
            }
            if (w.spiel.art == SA::Drachenflug && w.kampf >= 0) {
                const auto& s = w.flug;
                const int r = w.spiel.runde;
                static int faellt = 0, fluse = 0, hatschi = 0;
                for (auto& q : w.ereignisse) faellt = q.art == EA::DfFaellt ? w.takt : faellt, fluse = q.art == EA::DfFluse && q.wert >= 0 ? w.takt : fluse, hatschi = q.art == EA::DfHatschi ? w.takt : hatschi;
                mach(978, "df0-bereit", w.wellenPause == 40), mach(979, "df1-steigt", r == 1 && s.uhr == 24), mach(980, "df2-start", r == 1 && s.uhr == 150), mach(981, "df3-fluse", fluse && w.takt == fluse + 6), mach(982, "df4-hicks", s.art == DF_HICKS && s.t == DF_HOLT + 26), mach(983, "df5-faellt", faellt && w.takt == faellt + 30), mach(984, "df6-wolke", faellt && w.takt == faellt + 70);
                mach(985, "df7-kurve", s.art == DF_KURVE && s.t == 110), mach(986, "df8-sturz", s.art == DF_STURZ && s.t == 130), mach(987, "df9-kitzel", s.kitzel > .6f && !s.wand), mach(988, "df10-ha", s.niest == 60), mach(989, "df11-hatschi", hatschi && w.takt == hatschi + 8), mach(990, "df12-wand", s.wand == 100), mach(991, "df13-kitzelt", s.wand && s.kitzel > .7f), mach(992, "df14-weg", s.fertig == 36), mach(993, "df15-schloss", s.fertig == 170), mach(994, "df16-da", s.fertig == 320), mach(995, "df17-abstieg", s.fertig == DF_ENDE + 40);
            }
            if (w.boss.art == BA::Einsiedler && w.bossKampf()) {
                const auto& s = w.krebs;
                const auto& b = w.boss;
                static int schnapp = 0, dach = 0, kippt = 0, salve = 0, prallt = 0;
                for (auto& q : w.ereignisse) schnapp = q.art == EA::EsSchnapp ? w.takt : schnapp, dach = q.art == EA::EsDach ? w.takt : dach, kippt = q.art == EA::BossKo ? w.takt : kippt, salve = q.art == EA::EsSalve ? w.takt : salve, prallt = q.art == EA::EsRutscht ? w.takt : prallt;
                mach(800, "es0-auftritt", b.z == BZ::Auftritt && b.t == 50), mach(801, "es1-tee", b.z == BZ::Angriff && b.angriff == 0 && b.t == 45), mach(802, "es2-holt", b.z == BZ::Angriff && b.angriff == 1 && b.t == b.ansage - 6), mach(803, "es3-schnapp", schnapp && w.takt == schnapp + 4), mach(804, "es4-arm", s.arm == 2 && s.armT == 10);
                mach(805, "es5-wurf", std::any_of(s.flug.begin(), s.flug.end(), [](int t) { return t == 22; })), mach(806, "es6-dach", dach && w.takt == dach + 5), mach(807, "es7-kippt", kippt && w.takt == kippt + 14), mach(808, "es8-wandel", b.z == BZ::Wandel && b.t == 20), mach(809, "es9-rennt", b.z == BZ::Wandel && b.t == 75), mach(810, "es10-einzug", b.z == BZ::Wandel && b.t == 106);
                mach(811, "es11-truhe", s.haus == 1 && b.z == BZ::Laeuft), mach(812, "es12-rutscht", prallt && w.takt == prallt + 16), mach(813, "es13-klappe", b.z == BZ::Angriff && b.angriff == 3 && b.t == b.ansage + 16), mach(814, "es14-schiff", s.haus == 2 && b.z == BZ::Laeuft), mach(815, "es15-breitseite", b.z == BZ::Angriff && b.angriff == 4 && b.t == b.ansage - 8), mach(816, "es16-salve", salve && w.takt == salve + 5);
                mach(817, "es17-anker", b.z == BZ::Angriff && b.angriff == 5 && b.t == b.ansage + 40), mach(818, "es18-frei", b.z == BZ::Befreit && b.t == 90);
            }
            if (w.boss.art == BA::Kanonengolems && w.bossKampf()) {
                const auto& s = w.golem;
                static int zurueck = 0, trifft = 0, ring = 0, kippt = 0, knall = 0;
                for (auto& q : w.ereignisse) zurueck = q.art == EA::GoZurueck ? w.takt : zurueck, trifft = q.art == EA::GoTrifft ? w.takt : trifft, ring = q.art == EA::GoRing ? w.takt : ring, kippt = q.art == EA::GoKippt ? w.takt : kippt, knall = q.art == EA::GoKnall ? w.takt : knall;
                mach(760, "go0-auftritt", w.boss.z == BZ::Auftritt && w.boss.t == 30), mach(761, "go1-zielt", std::any_of(s.laedt.begin(), s.laedt.end(), [](int t) { return t == 20; })), mach(762, "go2-kugel", std::any_of(s.kugel.begin(), s.kugel.end(), [](auto& q) { return q.z == 2 && q.brennt - q.t == 90; }));
                mach(763, "go3-zurueck", zurueck && w.takt == zurueck + 8), mach(764, "go4-trifft", trifft && w.takt == trifft + 16), mach(765, "go5-hops", std::any_of(s.hoch.begin(), s.hoch.end(), [](float h) { return h > 1.2f; }) && !s.turm), mach(766, "go6-stapeln", s.turm == 1 && w.boss.t == 40), mach(767, "go7-ring", ring && w.takt == ring + 16);
                mach(768, "go8-kippt", kippt && w.takt == kippt + 10), mach(769, "go9-wankt", w.boss.z == BZ::Wanken && w.boss.t == 40), mach(770, "go10-wandel", w.boss.z == BZ::Wandel && w.boss.t == 70), mach(771, "go11-frei", w.boss.z == BZ::Befreit && w.boss.t == 90), mach(772, "go12-knall", knall && w.takt == knall + 5);
            }
            if (w.spiel.art == SA::Feuer && w.kampf >= 0) {
                const auto& s = w.feuer;
                const int r = w.spiel.runde;
                static int trifft = 0, futter = 0;
                for (auto& q : w.ereignisse) trifft = q.art == EA::LfTrifft ? w.takt : trifft, futter = q.art == EA::LfFutter ? w.takt : futter;
                if (r == 2 && s.uhr == 300) w.feuer.staub = 6, w.feuer.glut = .3f;  // fürs Bild: verstaubt und schwach
                mach(725, "lf0-blende", w.wellenPause == 80), mach(726, "lf1-oben", w.wellenPause == 10), mach(727, "lf2-start", r == 1 && s.uhr == 400), mach(728, "lf3-trifft", trifft && w.takt == trifft + 8), mach(729, "lf4-futter", futter && w.takt == futter + 8);
                for (auto& q : s.schiff) mach(730, "lf5-staub", q.z == 1 && !q.boot && q.licht == 20), mach(731, "lf6-boot", q.z == 1 && q.boot && q.licht == 60), mach(732, "lf7-daheim", q.z == 3 && q.t == 20);
                mach(733, "lf8-pustet", s.staub > 0), mach(734, "lf9-voll", r == 3 && s.uhr == 900), mach(735, "lf10-schwach", s.glut < .22f && !s.pause), mach(736, "lf11-fertig", s.fertig == 70);
            }
            if (w.spiel.art == SA::Floss && w.kampf >= 0) {
                const auto& s = w.floss;
                const int r = w.spiel.runde;
                mach(650, "fl0-bereit", w.wellenPause == 40), mach(651, "fl1-los", r == 1 && s.t == 200), mach(652, "fl2-glocke", glocke && w.takt == glocke + 6), mach(653, "fl3-rums", rums && w.takt == rums + 6);
                for (auto& q : s.krabbe) mach(654, "fl4-klettert", q.z == 1 && q.t == 30), mach(655, "fl5-krabbe", q.z == 2 && q.t == 30);
                for (auto& q : s.dinge) mach(657, "fl7-strudel", q.art == 2 && q.o.x - s.o.x < 5 && q.o.x > s.o.x), mach(661, "fl11-ballon", q.art == 3 && !q.weg && q.o.x - s.o.x < 6 && q.o.x > s.o.x), mach(662, "fl12-deck", q.art == 3 && !q.weg && std::fabs(q.o.x - s.o.x) < 1.5f), mach(663, "fl13-geschnappt", q.art == 3 && q.weg && q.t == 8), mach(664, "fl14-riegel", q.art == 0 && r == 2 && q.o.x - s.o.x < 9 && q.o.x > s.o.x);
                mach(656, "fl6-weg", krabbe && w.takt == krabbe + 12), mach(658, "fl8-strecke3", r == 3 && s.o.x > FL_AB + 2 * FL_RUNDE + 30), mach(659, "fl9-welle", s.fertig == 70), mach(660, "fl10-gelandet", s.fertig == 190);
            }
        }
        if (w.spiel.art == SA::Garten && w.kampf >= 0) {
            const auto& s = w.garten;
            for (auto& q : w.ereignisse) mach(633, "ga3-glocke", q.art == EA::GaGlocke), mach(635, "ga5-puff", q.art == EA::GaPuff), mach(636, "ga6-wirr", q.art == EA::GaWirr), mach(637, "ga7-erwischt", q.art == EA::GaErwischt);
            mach(630, "ga0-bereit", w.wellenPause == 40);
            mach(631, "ga1-los", s.uhr == 200 && w.spiel.runde == 1), mach(632, "ga2-mitten", s.uhr == 700 && w.spiel.runde == 1);
            mach(634, "ga4-angst", s.angst == 250), mach(638, "ga8-runde2", w.spiel.runde == 2 && s.uhr == 400), mach(639, "ga9-runde3", w.spiel.runde == 3 && s.uhr == 500);
            mach(640, "ga10-letzte", s.rest == 4), mach(641, "ga11-wandel", s.pause == 100), mach(642, "ga12-fertig", s.fertig == 60);
        }
        if (w.spiel.art == SA::Loecher && w.kampf >= 0) {
            const auto& s = w.loecher;
            static int treffer = 0, halb = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::LoTreffer) treffer = w.takt;
                if (q.art == EA::LoHalb) halb = w.takt;
            }
            mach(510, "lo0-bereit", w.wellenPause == 40);
            for (auto& l : s.loch) {
                mach(511, "lo1-raschelt", l.z == 1 && l.t == 14);
                mach(512, "lo2-schaut", l.z == 2 && l.t == 25);
                mach(514, "lo4-huhn", l.z == 2 && l.art == 1 && l.t == 30);
                mach(515, "lo5-dick", l.z == 2 && l.art == 2 && l.t == 20);
            }
            mach(513, "lo3-treffer", treffer && w.takt == treffer + 12);
            mach(516, "lo6-halb", halb && w.takt == halb + 5);
            mach(517, "lo7-voll", w.spiel.runde == 3 && s.uhr == 500);
            mach(518, "lo8-fertig", s.fertig == 40);
        }
        if (w.spiel.art == SA::Mauer && w.kampf >= 0) {
            const auto& s = w.mauerball;
            static int schlag = 0, frei = 0, stein = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::MbSchlag && q.nach.x > .5f) schlag = w.takt;
                if (q.art == EA::MbKugelFrei) frei = w.takt;
                if (q.art == EA::MbStein) stein = w.takt;
            }
            mach(520, "mb0-bereit", w.wellenPause == 40);
            mach(521, "mb1-anfang", w.wellenPause <= 0 && s.uhr == 60);
            mach(522, "mb2-schlag", schlag && w.takt == schlag + 5);
            mach(523, "mb3-stein", stein && w.takt == stein + 5);
            mach(524, "mb4-frei", frei && w.takt == frei + 25);
            mach(525, "mb5-runde2", w.spiel.runde == 2 && s.uhr == 100 && !s.pause);
            mach(526, "mb6-runde3", w.spiel.runde == 3 && !s.pause && w.mbSteine() < 20 && w.mbSteine() > 6);
            mach(527, "mb7-fertig", s.fertig == 70);
        }
        if (w.spiel.art == SA::Armbrust && w.kampf >= 0) {
            const auto& s = w.schanze;
            const int r = w.spiel.runde;
            static int streich = 0, fass = 0, etage = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::AbStreich) streich = w.takt;
                if (q.art == EA::AbFass) fass = w.takt;
                if (q.art == EA::AbEtage) etage = w.takt;
            }
            mach(420, "r0-bereit", w.wellenPause == 40);
            mach(421, "r1-anfang", r == 1 && s.t == 420);
            if (r == 1 && s.t > 30 && s.laed[0] == w.abSpann() / 2 && !da[422]) {
                const int alt = std::exchange(viewArt[0], 1);
                w.sp[0].computer = false;
                mach(422, "r2-taste", true);
                w.sp[0].computer = true, viewArt[0] = alt;
            }
            mach(423, "r3-streich", streich && w.takt == streich + 6);
            mach(424, "r4-schilde", r == 2 && s.t == 600);
            mach(425, "r5-fass", fass && w.takt == fass + 7);
            for (auto& m : s.mann) mach(426, "r6-dieb", m.z == 4 && m.t == 30);
            mach(427, "r7-turm", r == 3 && s.turm.x < 23);
            for (int z : s.turm.schloss) mach(428, "r8-scheibe", z && r == 3);
            mach(429, "r9-etage", etage && w.takt == etage + 9);
            mach(430, "r10-faellt", s.turm.faellt == 30);
            mach(431, "r11-geschafft", s.fertig == 60);
            mach(432, "r12-danach", s.fertig == 185);
        }
        if (w.spiel.art == SA::Kugel && w.kampf >= 0) {
            const auto& s = w.steinkugel;
            static int huch = 0, platt = 0, rums = 0, kegel = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::SkFaellt) huch = w.takt;
                if (q.art == EA::SkPlatt) platt = w.takt;
                if (q.art == EA::SkRums && q.wert > .5f) rums = w.takt;
                if (q.art == EA::SkKegel && q.wert > 4) kegel = kegel ? kegel : w.takt;
            }
            mach(340, "k0-bereit", w.wellenPause == 70);
            mach(341, "k1-anfang", w.wellenPause <= 0 && w.spiel.t == 90);
            for (auto& d : s.dinge) {
                const float ab = d.pos.x - s.pos.x;
                if (const float vor = ab - 3.1416f * s.r; d.art == SkArt::Teil && !d.weg && w.spiel.t > 0 && !s.alle)
                    mach(1957, "k16-wachen", vor < 9 && vor > 6), mach(1958, "k17-faellt", vor < 2.2f && vor > 0), mach(1959, "k18-steckt", d.steckt && vor < -3 && vor > -6), mach(1960, "k19-kommt", d.steckt && ab > 3 && ab < 6);
                if (d.art == SkArt::Teil && !d.weg && ab < 4 && ab > 2) mach(342, "k2-loch", w.skTeil(0) > .5f && w.spiel.t > 260);
                mach(343, "k3-sprung", d.art == SkArt::Teil && !d.weg && ab < .6f && ab > -.2f);
                if (d.art == SkArt::Saeule && !d.weg && ab < 9 && ab > 7 && !da[344]) {
                    const int alt = std::exchange(viewArt[0], 1);
                    const V2 o = w.steinkugel.reiter[0].o;
                    w.steinkugel.reiter[0].o = {0, .95f * w.skKante()}, w.sp[0].pos = s.pos + w.steinkugel.reiter[0].o;  // so weit unten rudert er
                    mach(344, "k4-saeule", w.skTeil(0) > 2 || w.skTeil(0) < 0);
                    w.steinkugel.reiter[0].o = o, viewArt[0] = alt;
                }
                mach(345, "k5-noten", d.art == SkArt::Note && !d.weg && ab < 4 && ab > 2);
                mach(346, "k6-topf", d.art == SkArt::Topfling && !d.weg && ab < 7 && ab > 5);
            }
            mach(347, "k7-platt", platt && w.takt == platt + 8);
            mach(348, "k8-huch", huch && w.takt == huch + 40);
            for (auto& r : s.reiter) mach(349, "k9-zurueck", r.faellt == SK_HOLT / 2);
            mach(350, "k10-rums", rums && w.takt == rums + 16);
            mach(351, "k11-kegel", s.fertig == 70);
            mach(352, "k12-kegelt", kegel && w.takt == kegel + 12);
            mach(353, "k13-dreht", s.fertig == SK_KRUMM - 5);
            mach(354, "k14-platzt", s.fertig == SK_KRUMM + 12);
            mach(355, "k15-ende", s.fertig == SK_KRUMM + 50);
        }
        if (w.spiel.art == SA::Wuermchen && w.kampf >= 0) {
            const auto& l = w.wuerm;
            int lang = 0;
            for (int i = 0; i < 4; i++) lang = std::max(lang, w.wuSchweif(i));
            static int klau = 0, klaps = 0, lampe = 0;
            for (auto& q : w.ereignisse) {
                if (q.art == EA::WuKlau) klau = w.takt;
                if (q.art == EA::WuKlaps) klaps = w.takt;
                if (q.art == EA::WuLampe) lampe = w.takt;
            }
            mach(300, "w0-bereit", w.wellenPause == 40);
            mach(301, "w1-anfang", w.wellenPause <= 0 && l.uhr == 60);
            mach(302, "w2-schweif", lang >= 3);
            mach(303, "w3-langer", lang >= 5);
            mach(304, "w4-lampe", lampe && w.takt == lampe + 4);
            for (auto& f : l.f) mach(305, "w5-falter", f.zielt == 24), mach(306, "w6-flieht", f.z == 2 && f.t == 30);
            mach(307, "w7-klaps", klaps && w.takt == klaps + 9);
            mach(308, "w8-wind", l.wind == 50);
            mach(309, "w9-zweite", w.spiel.runde == 2 && l.uhr == 420);
            mach(310, "w10-fertig", l.fertig == 60);
            for (int i = 0; i < 4; i++)
                for (auto& q : l.w)
                    if (l.uhr > 90 && q.da && q.wer < 0 && w.sp[i].aktiv && !da[313] && laenge(q.pos - w.sp[i].pos) < 2.2f) {
                        const int alt = std::exchange(viewArt[i], 1);
                        mach(313, "w13-taste", true);
                        viewArt[i] = alt;
                    }
        }
        if (w.spiel.art == SA::Fussball && w.kampf >= 0) {
            const auto& f = w.fuss;
            const bool an = w.wellenPause <= 0;
            auto gab = [&](EA art, float wert) {
                for (auto& q : w.ereignisse)
                    if (q.art == art && (wert < 0 || q.wert == wert)) return true;
                return false;
            };
            static int tor = 0, gegen = 0, purzel = 0, schuss = 0, heiss = 0, gehalten = 0;
            if (gab(EA::FussTor, 1)) tor = w.takt;
            if (gab(EA::FussTor, 0)) gegen = w.takt;
            if (gab(EA::FussPurzelt, -1)) purzel = w.takt;
            if (gab(EA::FussGehalten, -1)) gehalten = w.takt;
            for (auto& q : w.ereignisse)
                if (q.art == EA::FussTritt && q.wert < 4 && q.nach.x > 8) (q.nach.z > .5f ? heiss : schuss) = w.takt;
            mach(300, "f0-bereit", w.wellenPause == 40);
            mach(301, "f1-anstoss", an && f.pause == 34);
            mach(302, "f2-spiel", an && f.pause == 0 && w.spiel.t > 200);
            mach(303, "f3-schuss", schuss && w.takt == schuss + 9);
            mach(304, "f4-feuer", heiss && w.takt == heiss + 10);
            for (int i = 0; i < f.n; i++) mach(305, "f5-holt", f.k[size_t(i)].holt == 9);
            mach(306, "f6-purzelt", purzel && w.takt == purzel + 11);
            mach(307, "f7-sitzt", purzel && w.takt == purzel + 40);
            mach(308, "f8-tor", tor && w.takt == tor + 10);
            mach(309, "f9-gegentor", gegen && w.takt == gegen + 20);
            mach(310, "f10-gehalten", gehalten && w.takt == gehalten + 8);
            mach(311, "f11-gewonnen", f.fertig == 80);
            mach(312, "f12-zerstaubt", f.fertig == 178);
            for (auto& p : w.sp)
                if (an && f.pause == 0 && !f.jubel && p.aktiv && !da[313] && laenge(p.pos - f.ort) < 1.6f) {
                    const int alt = std::exchange(viewArt[int(&p - w.sp.data())], 1);
                    mach(313, "f13-taste", true);
                    viewArt[int(&p - w.sp.data())] = alt;
                }
        }
        if (w.boss.art == BA::Brummelyeti && w.bossKampf()) {
            auto& b = w.boss;
            const bool an = b.z == BZ::Angriff;
            mach(261, "j0-auftritt", b.z == BZ::Auftritt && b.t == 60);
            mach(262, "j1-rollt-an", an && b.angriff == 0 && b.t == b.ansage - 12);
            mach(263, "j2-rollt", an && w.yeti.rollt && w.yeti.weg > 4);
            for (auto& q : w.ereignisse)
                if (q.art == EA::YetiSchmilzt && !da[264]) schmolz = w.takt;
            mach(264, "j3-schmilzt", schmolz && w.takt == schmolz + 10);
            mach(265, "j4-wankt", b.z == BZ::Wanken && b.t == 50 && w.yeti.masse < .3f);
            mach(266, "j5-brummt", an && b.angriff == 1 && b.t == b.ansage - 8);
            mach(267, "j6-zapfen", an && b.angriff == 1 && b.t == b.ansage + 30);
            mach(268, "j7-patscht", an && b.angriff == 2 && b.t == b.ansage - 6);
            for (auto& q : w.ereignisse) patsch |= q.art == EA::YetiPatscht;
            mach(269, "j8-patsch", patsch);
            mach(270, "j9-stampft", an && b.angriff == 3 && b.t == 30);
            for (auto& f : w.gf)
                mach(271, "k9-lawine", f.lebt && f.schnee && f.form == GF::Bahn && f.t == f.ansage + 10);
            for (auto& d : w.dinge) mach(272, "j10-schale-aus", d.art == DA::Feuerschale && d.nr > 60 && d.nr < 200);
        }
        if (w.boss.art == BA::Wichtelturm) {
            static int neune = 0;
            for (auto& q : w.ereignisse) neune = q.art == EA::RollTurm ? w.takt : neune;
            mach(231, "f1-rumms", neune && w.takt == neune + 12);
            mach(232, "f2-tanz", w.turm.laeuft && w.boss.t > w.boss.ansage + 60);
            mach(233, "f3-tanz-zwei", w.turm.laeuft && w.boss.phase && w.boss.t > w.boss.ansage + 60);
            mach(
                234, "f4-hin-her",
                w.boss.z == BZ::Angriff && w.boss.angriff == 3 && w.boss.schritt == 4 && w.boss.dauer - w.boss.t == 25);
            mach(235, "f5-liegt", w.boss.z == BZ::Wanken && w.boss.t == 40 && laenge(w.turm.kippt[0]) > 0);
        }
        if (w.spiel.art == SA::Schlitten) {
            auto& s = w.schlitten;
            bool tor = false, schanze = false, klebt = false, robbe = false;
            for (auto& q : s.tore) tor |= !q.stand && q.x > s.x + 3 && q.x < s.x + 5;
            for (auto& q : s.r)
                schanze |= q.flug && std::fabs(w.sp[size_t(&q - s.r.data())].vy) < .5f, klebt |= q.kugel && cosf(s.dreht + q.klebt) > .8f;
            for (auto& q : s.strecke) robbe |= !q.weg && q.art == SD::Robbe && std::fabs(q.pos.x - s.x - 5) < 1;
            mach(190, "b0-bereit", w.wellenPause == 40);
            for (int q : {0, 1}) {
                const int alt = std::exchange(viewArt[0], 1);
                if (q) mach(1897, "b1b-schwung", s.r[0].rast && s.r[0].schwung < .7f);
                else mach(191, "b1-los", w.spiel.t > 160 && w.sp[0].z != SZ::Luft);
                viewArt[0] = alt;
            }
            mach(192, "b2-tor", w.spiel.t > 120 && tor);
            for (auto& q : s.strecke)
                if (!q.weg && q.art == SD::Stamm && q.pos.x - s.x > 4 && q.pos.x - s.x < 7) {
                    const int alt = std::exchange(viewArt[0], 1);
                    mach(193, "b3-stamm", true);
                    viewArt[0] = alt;
                }
            mach(194, "b4-schanze", schanze);
            mach(195, "b5-robbe", robbe);
            if (w.spiel.runde == 2 && !da[196] && w.spiel.t > 300)
                w.schlTest(std::min(s.abstand, 2.5f));  // nur fürs Bild
            mach(196, "b6-klebt", klebt);
            mach(197, "b7-schnell", w.spiel.runde == 3 && w.takt % 40 == 0);
            mach(198, "b8-platzt", s.geplatzt == 8);
            mach(199, "b9-unten", s.geplatzt && s.tempo < 2);
        }
        if (plan.nummer == "2-1") {  // Wanderndes Gebüsch, Zeitlupe
            auto& b = w.busch;
            const bool an = w.spiel.art == SA::Busch;
            mach(141, "v0-bereit", !an && w.kampfZahl == 2 && w.sp[0].pos.x > 158);
            mach(142, "v1-drunter", an && w.spiel.runde == 0 && w.wellenPause == 30);
            mach(143, "v2-schleicht", an && b.eule == EU::Weg && laenge(b.v) > 2 && b.pos.x > 176);
            mach(144, "v3-dreht", an && b.eule == EU::Ansage && b.t == b.dauer * 6 / 10);
            mach(145, "v4-schaut", an && b.eule == EU::Schaut && b.t == 30);
            if (an && b.eule == EU::Schaut && b.t == 40 && !b.erwischt && !da[146] && w.spiel.runde > 1) w.buschTest();
            mach(146, "v5-erwischt", an && b.erwischt == 60);
            for (auto& q : b.waechter) mach(147, "v6-waechter", an && q.murmelt == 100);
            for (int i = 0; i < 4; i++)
                if (an && b.ruft[i] > 25 && !da[148]) {
                    const int alt = std::exchange(viewArt[1 - (i == 1)], 1);
                    mach(148, "v7-ruft", b.eule == EU::Schaut);
                    viewArt[1 - (i == 1)] = alt;
                }
            mach(149, "v8-raus", an && b.fertig == BUSCH_HATSCHI + 14);
            for (auto& g : b.glocken) {
                mach(1953, "v10-glocke", an && w.wellenPause <= 0 && !g.laeuft() && g.a.x - b.pos.x < 6);
                mach(1954, "v11-kaefer", an && g.laeuft() && g.a.x - b.pos.x < 6 && std::fabs(b.glocke(g, w.takt).z - b.pos.z) > 1.5f);
                mach(1955, "v12-klingelt", an && g.ruht == 135);
            }
            mach(1956, "v13-rechts", an && b.eule == EU::Schaut && b.t == 30 && w.spiel.runde == 2);
            for (auto& q : w.sp) mach(150, "v9-zeitlupe", q.kraft == Kr::Zeit && q.kraftZeit == 400);
        }
        if (plan.nummer == "2-3") {  // Moorkrake
            auto& k = w.krake;
            const bool an = w.spiel.art == SA::Krake;
            mach(126, "u0-augen", w.kampfZahl == 1 && w.sp[0].pos.x > 88);
            mach(127, "u1-taucht-auf", an && w.spiel.runde == 0 && w.spiel.t == 60);
            for (auto& a : k.arm) {
                mach(128, "u2-holt-aus", an && a.z == AZ::Ansage && a.t == a.dauer - 16);
                mach(129, "u3-liegt", an && a.z == AZ::Liegt && a.t == 16);
                mach(130, "u4-zieht", an && a.z == AZ::Liegt && a.zug > .6f);
                mach(131, "u5-greift", an && a.z == AZ::Greift && a.t == a.dauer - 14);
                if (an && a.z == AZ::Greift && a.t == a.dauer - 2 && !da[132])
                    for (auto& p : w.sp)
                        if (p.z == SZ::Frei && p.aktiv) {  // für das Bild einmal erwischen lassen
                            p.pos = a.spitze, p.schutz = 0;
                            break;
                        }
                mach(132, "u6-haelt", an && a.z == AZ::Haelt && a.t == 30);
                if (an && a.z == AZ::Liegt && a.t > 30) {
                    const int alt = std::exchange(viewArt[0], 1);
                    const V2 wo = std::exchange(w.sp[0].pos, a.spitze + V2{1.2f, .6f});
                    mach(133, "u7-taste", true);
                    viewArt[0] = alt, w.sp[0].pos = wo;
                }
            }
            mach(134, "u8-maul", an && k.maul > 0 && k.maulZeit - k.maul == 40);
            for (auto& s : w.steine) mach(135, "u9-pfeffer", an && s.t == 16 && s.r > -1.5f && s.r < 0);
            mach(136, "u10-luft", an && k.niest == 66);
            mach(137, "u11-niest", an && k.niest == 92);
            mach(138, "u12-tinte", an && k.spuckt == 1);
            mach(139, "u13-frei", an && k.frei && k.niest == 200);
            mach(140, "u14-danach", w.kampf < 0 && w.kampfZahl == 3 && w.sp[0].pos.x > 100);
        }
        if (w.spiel.art == SA::Ritt) {  // Schleimritt
            auto& r = w.ritt;
            mach(112, "s0-steigt-auf", w.wellenPause == 40);
            mach(113, "s1-start", w.wellenPause <= 0 && w.spiel.runde == 1 && w.spiel.t > 60);
            for (int i = 0; i < 4; i++) {
                mach(114, "s2-zielt", r.reiter[i].ladung == 20);
                mach(115, "s3-fliegt", r.reiter[i].h.t == 18 && r.reiter[i].gross && w.spiel.runde == 2);
            }
            for (auto& k : r.kobold) {
                mach(116, "s4-muede", k.rast == 140);
                mach(117, "s5-gefangen", k.gefangen == 16);
            }
            mach(118, "s6-chef-zielt", r.chef.t == 30 && r.chef.leben > 0);
            mach(119, "s7-chef-fliegt", r.chef.h.t == 24 && r.chef.h.dauer < 60);
            mach(120, "s8-chef-muede", r.chef.rast == 90);
            mach(121, "s9-chef-weg", r.chef.da && r.chef.leben <= 0 && r.chef.t == 24);
            mach(122, "s10-letzter-satz", r.geschafft && w.spiel.runde == 3 && w.spiel.t == 84);
        }
        if (w.kampfZahl == 3 && w.kampf < 0 && plan.nummer == "2-2") mach(123, "s11-danach", w.sp[0].pos.x > 173);
        if (w.spiel.art == SA::Talfahrt) {  // Omas Karren ohne Bremse
            auto& r = w.fahrt;
            const float kx = w.karren.pos.x;
            bool fels = false, stamm = false, kuchen = false;
            for (auto& h : r.strecke) {
                const float dx = h.pos.x - kx;
                fels |= !h.weg && h.art == FD::Fels && dx > 3 && dx < 6;
                stamm |= !h.weg && h.art == FD::Stamm && std::fabs(dx) < .8f;
                kuchen |= !h.weg && h.art == FD::Kuchen && h.t == -40;
            }
            mach(97, "r0-steigt-auf", w.wellenPause == 40);
            mach(98, "r1-los", w.wellenPause <= 0 && r.tempo > 4);
            mach(99, "r2-fels", fels && r.tempo > 6);
            mach(100, "r3-huepft", stamm && r.hops > 12);
            mach(101, "r4-kuchen", kuchen);
            mach(102, "r5-rad-ab", w.spiel.runde == 3 && w.spiel.t > 0 && kx > w.plan.kampf[w.kampf].f.a.x + 211);
            for (auto& h : r.strecke)
                if (!h.weg && h.art == FD::Stamm && h.pos.x - kx > 2 && h.pos.x - kx < 5 && r.hops < 0) {
                    const int alt = std::exchange(viewArt[0], 1);
                    mach(108, "r11-taste", w.spiel.t > 200);
                    viewArt[0] = alt;
                }
            mach(103, "r6-rampe", !r.aus && w.fahrtHoehe() > 1.f && r.hops < 0);
            mach(104, "r7-flug", r.flug && r.hops == 46);
            mach(105, "r8-gelandet", r.aus && r.hops < 0);
            mach(106, "r9-umgekippt", r.umgekippt == 24);
            mach(107, "r10-lehnt", std::fabs(r.lehnt[0]) > .9f && std::fabs(r.lehnt[1]) > .8f);
        }
        if (plan.nummer == "1-4" && w.karren.rad == 2) {
            const float ab = w.karren.pos.x - (w.kampf >= 0 ? w.plan.kampf[size_t(w.kampf)].f.a.x : 0.f);
            mach(1951, "r12-kuchenrad", w.spiel.art == SA::Talfahrt && w.spiel.t > 0 && ab > 249);
            mach(1952, "r13-ziel", w.kampf < 0);
        }
        if (w.spiel.art == SA::Katapult || w.boss.art == BA::Anklopfer) {  // Katapult und Seil
            for (auto& p : w.sp) mach(87, "q0-traegt", p.aktiv && p.stein && p.laeuft);
            for (auto& d : w.dinge)
                if (d.art == DA::Katapult && d.wer >= 0 && d.spannt > 20) {
                    const int alt = std::exchange(viewArt[d.wer], 1);
                    for (auto& g : w.ge)
                        mach(88, "q1-zielt",
                             g.lebt && g.art == Art::Wagen && g.z == GZ::Laeuft &&
                                 laenge(g.pos - w.katapultZiel(d)) < 1);
                    mach(1379, "q12-zielt-tor", w.katapultZiel(d).x < d.pos.x - 1.5f);
                    viewArt[d.wer] = alt;
                }
            for (auto& g : w.ge)
                if (!da[110] && g.lebt && g.art == Art::Wagen && g.z == GZ::Laeuft &&
                    g.t > 200) {  // gestellt: er rammt
                    const auto alt = g;
                    g.pos = w.plan.kampf[w.kampf].tor + V2{2, 0}, g.frist = 50;
                    mach(110, "q10-am-tor", true);
                    g = alt;
                }
            for (auto& d : w.dinge)
                if (d.art == DA::Seil && w.seilFrei(d)) seil++;
            mach(111, "q11-seil-jetzt", seil == 45);
            for (auto& t : w.steine) mach(89, "q2-fliegt", t.t == 20 && t.r > 2);
            for (auto& g : w.ge) mach(91, "q4-turm", g.lebt && g.art == Art::Wagen && g.dick > 0 && g.t > 100);
            mach(94, "q7-heukopf", w.boss.heu && w.boss.luft && w.boss.t == 178);
        }
        for (auto& q : w.ereignisse) {
            if (q.art == EA::SteinTrifft && q.nach.x > 2 && q.wert > 0) mach(90, "q3-trifft", true);
            if (q.art == EA::WagenBricht && q.wert > 0) mach(92, "q5-stockwerk", true);
            if (q.art == EA::InsHeu) mach(93, "q6-ins-heu", true);
            if (q.art == EA::WagenRammt) mach(95, "q8-rammt", true);
            if (q.art == EA::SeilZug) mach(96, "q9-seil", true);
            if (q.art == EA::Eingelocht) mach(83, "p7-platsch", true);
            if (q.art == EA::BaumKracht) mach(84, "p8-kracht", true);
            if (q.art == EA::Knoten) mach(85, "p9-knoten", true);
            if (q.art == EA::GoldTrifft) mach(86, "p10-gold-trifft", true);
            if (q.art == EA::RiesePlumpst) mach(73, "k7-plumps", true);
            if (q.art == EA::Fliegt) mach(74, "k8-fliegt", true);
            if (q.art == EA::Platt) mach(75, "k9-platt", true);
        }
        auto& b = w.boss;  // ein Bild je Zustand des Bosses und je Angriff und Phase
        if (b.art == BA::Keiner) {
            bool wartet = false;
            for (int i = w.kampfZahl; i < int(plan.kampf.size()); i++)
                wartet |= plan.kampf[i].boss != BA::Keiner && laenge(plan.kampf[i].f.mitte() - w.sp[0].pos) < 13;
            mach(11, "m00-wartet", wartet);
            continue;
        }
        using Z = BZ;
        const float v = float(b.t) / std::max(1, b.ansage);
        mach(12, "m01-auftritt", b.z == Z::Auftritt && b.t == 52);
        mach(13, "m02-laeuft", b.z == Z::Laeuft && b.t == 30);
        // Jemand steht genau dahinter: Der Boss muss trotzdem gut zu sehen sein
        static int hinten = 0;
        if (hinten < 60 && b.teil[0] >= 0 && !b.luft && (b.z == Z::Laeuft || b.z == Z::Angriff || b.z == Z::Wanken) && w.takt > 0) {
            hinten++;
            w.sp[0].pos = w.ge[b.teil[0]].pos + V2{0, -1.7f}, w.sp[0].schutz = 60;
            mach(14, "m03-dahinter", hinten == 60);
        }
        for (int a = 0; a < 6; a++)
            for (int ph = 0; ph < 2; ph++) {
                if (b.angriff != a || b.phase != ph || b.z != Z::Angriff) continue;
                const int n = 16 + a * 4 + ph * 2;
                std::string na = "m1" + std::to_string(a) + (ph ? "b" : "a");
                mach(n, (na + "-ansage").c_str(), v > .7f && v < 1);
                mach(n + 1, (na + "-wirkt").c_str(), b.t == b.ansage + 5);
            }
        mach(40, "m20-wankt", b.z == Z::Wanken && b.t == 40);
        mach(1898, "m26-puste", b.puste && b.t == 40);
        for (auto& q : w.ereignisse) mach(1899, "m27-kling", q.art == EA::SchildKling && b.z == Z::Angriff);
        mach(41, "m21-wandel1", b.z == Z::Wandel && b.t == 60);
        mach(42, "m22-wandel2", b.z == Z::Wandel && b.t == 90);
        mach(43, "m23-befreit1", b.z == Z::Befreit && b.t == 10);
        mach(44, "m24-befreit2", b.z == Z::Befreit && b.t == 120);
        mach(45, "m25-befreit3", b.z == Z::Befreit && b.t == 190);
    }
    rechne(w, 60);
    zweimal((plan.nummer + "-l11-ergebnis").c_str(), [&] {
        viewErgebnis(w, e, 4, 1, naechstes(nummer).c_str(), nummer == "2-5" ? "Tamo, der Totem-Hexer" : nummer == "4-5" ? "Klapper, der Knochling" : "");
    });
    if (nummer == "2-4" || nummer == "2-5") {  // gestellt: Tor halb kaputt, jemand flickt. Held in den Wurzeln
        w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 2, -1}, 3);
        viewBuehne(&plan);
        const bool tor = nummer == "2-4";
        w.kampfZahl = tor ? 1 : int(plan.kampf.size()) - 1;
        const V2 o = tor ? plan.kampf[1].tor + V2{3, 0} : plan.kampf.back().f.mitte() + V2{-4, -3};
        for (int i = 0; i < 3; i++) w.sp[i].pos = o + V2{i * .9f, i * 1.6f - 1.6f};
        rechne(w, tor ? 330 : 150, 0);
        for (int i = 0; i < 3; i++) w.sp[i].pos = o + V2{i * .9f, i * 1.6f - 1.6f};
        if (tor) {
            for (auto& g : w.ge)
                if (g.lebt && g.art == Art::Kobold) g.pos = plan.kampf[1].tor + V2{1.4f, g.pos.z * .3f}, g.dieb = 3;
            w.torHalt = w.torVoll / 3, w.torPause = 0;
            rechne(w, 60, 0);
            viewKamera(w, true);
            zweimal("2-4-n10-tor-halb", [&] { viewZeichne(w, e, true); });
            w.sp[0].pos = plan.kampf[1].tor + V2{1.2f, 1}, w.sp[0].oeffnet = w.dingBei(0);
            for (auto& d : w.dinge)
                if (d.art == DA::Burgtor) d.auf = .6f;
            zweimal("2-4-n11-flickt", [&] { viewZeichne(w, e, true); });
        } else {
            for (int i = 0; i < 3; i++) w.sp[i].pos = o + V2{i * 3.f, 0};
            w.sp[1].fest = 170, w.sp[1].computer = false;
            rechne(w, 2, 0);
            zweimal("2-5-n12-fest", [&] { viewZeichne(w, e, true); });
        }
    }
    if (nummer != "1-1") {
        if (!w.gewonnen)
            for (int i = 0; i < 4; i++)
                if (const auto& s = w.sp[size_t(i)]; s.aktiv) {
                    const auto q = computerspieler(w, i, .8f);
                    printf("nicht fertig: Kampf %d von %d, Weg %d, Spieler bei %.1f/%.1f, Zustand %d, Wahl %d, will %.1f/%.1f, Tasten %d%d%d%d\n", w.kampf, w.kampfZahl, w.wegNr, s.pos.x, s.pos.z, int(s.z), w.wahlZeit, q.weg.x, q.weg.z, q.angriff, q.sprung, q.hoch, q.spezial);
                    for (auto& h : w.ha)
                        if (h.lebt && laenge(h.pos - s.pos) < 6) printf("   da liegt etwas: %.1f/%.1f, Saft %d, Fund %d\n", h.pos.x, h.pos.z, h.saft, int(h.fund));
                    for (auto& h : w.stuecke)
                        if (h.lebt && laenge(h.pos - s.pos) < 6) printf("   Stück: %.1f/%.1f\n", h.pos.x, h.pos.z);
                }
        printf("Level %s: %d von %d Stichproben mit Spieler außerhalb des Bildes\n", nummer.c_str(), raus, bilder);
        return raus > bilder / 200;
    }
    // Versteck mit der Klangkiste, Truhe mit Taste, Schild
    w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 2, -1}, 3);
    viewBuehne(&plan);
    w.kampfZahl = 1;
    viewArt[1] = 2;
    const V2 o[3] = {{26, -23.5f}, {29, -24}, {33.5f, -23}};
    for (int i = 0; i < 3; i++) w.sp[i].pos = o[i];
    for (int t = 0; t < 300; t++) rechne(w, 1, 0), w.sp[0].pos = o[0], w.sp[1].pos = o[1], w.sp[2].pos = o[2];
    viewKamera(w, true);
    zweimal("l12-klangkiste", [&] { viewZeichne(w, e, true); });
    for (int i = 0; i < 3; i++) w.sp[i].pos = V2{45.5f + i * 1.6f, -24.6f};
    for (auto& d : w.dinge)
        if (d.art == DA::Truhe) d.auf = .55f;
    viewKamera(w, true);
    zweimal("l13-truhentaste", [&] { viewZeichne(w, e, true); });
    viewArt[1] = 1;
    printf("Level: %s, %d von %d Stichproben mit Spieler außerhalb des Bildes\n", w.takt ? "fertig" : "?", raus,
           bilder);
    return raus > bilder / 200;
}

// PC ohne Bildschirm: Logik läuft schnell vor, nur einzelne Bilder werden gezeichnet.
static int bilder() {
    Einstellung e;
    auto zeige = [&](const Welt& w, const char* n) {
        viewKamera(w, true);
        for (int i = 0; i < 2; i++) {
            BeginDrawing();
            viewZeichne(w, e, true);
            if (i) {
                bildSpeichern(n);
            }
            EndDrawing();
        }
        printf("%s: %d Dreiecke, %d Aufrufe\n", n, viewDreiecke, viewAufrufe);
    };
    const int war[4] = {viewArt[0], viewArt[1], viewArt[2], viewArt[3]};
    viewArt[0] = 1, viewArt[1] = viewArt[3] = 2, viewArt[2] = 0;  // beide Tastenbilder zeigen
    std::array<Platz, 4> p;
    for (int i = 0; i < 4; i++) p[i] = {i < 3, i == 0, i == 2, i % 3};
    p[3] = {true, true, false, 3};
    for (int i = 0; i < 2; i++) {
        BeginDrawing();
        p[1].engel = true;
        viewMenue(p, Stufe::Mittel, "Abenteuer: Die Wiese", 0, {true, true, false, true}, e, 1.f);
        if (i) bildSpeichern("1-menue");
        EndDrawing();
    }
    for (int i = 0; i < 2; i++) {
        BeginDrawing();
        viewMenue(p, Stufe::Hardcore, "Abenteuer: Die Wiese", 0, {true, true, false, true}, e, 1.f);
        if (i) bildSpeichern("1-menue-hardcore");
        EndDrawing();
    }
    for (int i = 0; i < 2; i++) {  // Computer-Mitspieler wählen
        BeginDrawing();
        viewMenue(p, Stufe::Mittel, "Abenteuer: Die Wiese", 0, {true, true, false, true}, e, 1.f, 2);
        if (i) bildSpeichern("1-menue-wahl");
        EndDrawing();
    }
    std::copy(war, war + 4, viewArt);
    viewBuehne(nullptr);
    Welt w;
    w.starte(werte, Stufe::Mittel, {0, 1, 2, 0}, 42);
    richte(w, {KLINGE, FEUER, BOMBE, HAMMER});
    viewArt[2] = 2;
    rechne(w, 420);
    zeige(w, "2-kampf");
    int vorher = w.besiegt;
    while (w.besiegt == vorher && w.takt < 20000) rechne(w, 1);
    rechne(w, 16);
    zeige(w, "3-staub");
    w.starte(werte, Stufe::Schwer, {0, 1, 2, 1}, 9);
    richte(w, {WAECHTER, EIS, NETZ, LICHT});
    w.welle = 4;
    for (int i = 0; i < 18; i++) w.erzeuge(Art(i % 5 < 3 ? 0 : i % 5 - 2), {-9.f + i * 1.1f, -4.f + (i % 3) * 1.5f});
    for (auto& s : w.sp) s.energie = 100;
    rechne(w, 75);
    w.sp[3].z = SZ::Blase;
    w.sp[3].leben = 0;
    w.sp[3].t = 0, w.sp[3].rettung = .6f, w.sp[3].hilfe = 40;
    w.sp[2].pos = w.sp[3].pos + V2{1.2f, .3f};
    w.zo[0] = Zone{true, ZA::Zauberkreis, w.sp[1].pos, 3.4f, 40, 300, 1, 1};
    rechne(w, 12);
    zeige(w, "4-vielegegner");
    // Vier Spieler in den ungünstigsten Ecken müssen sichtbar bleiben
    int raus = 0;
    const V2 ecken[4] = {{-FELD_X + .5f, -FELD_Z + .5f},
                         {FELD_X - .5f, -FELD_Z + .5f},
                         {-FELD_X + .5f, FELD_Z - .5f},
                         {FELD_X - .5f, FELD_Z - .5f}};
    for (int maske = 1; maske < 256; maske++) {
        for (int n = 0; n < 4; n++) w.sp[n].pos = ecken[(maske >> (2 * n)) & 3];
        viewKamera(w, true);
        for (auto& s : w.sp) raus += !viewImBild(s.pos);
    }
    for (int n = 0; n < 4; n++) w.sp[n].pos = ecken[n];
    for (auto& g : w.ge) g.pos = g.pos + V2{0, 3};
    zeige(w, "5-weit-auseinander");
    for (int i = 0; i < 2; i++) {
        BeginDrawing();
        viewZeichne(w, e, true);
        viewHilfe(w);
        if (i) bildSpeichern("6-tasten");
        EndDrawing();
    }
    // Waffenring, volle Herzleiste, Auszeichnungen
    w.starte(werte, Stufe::Mittel, {0, 1, 2, 0}, 42);
    viewArt[2] = 1;
    richte(w, {0, 0, 0, -1});
    for (int t = 0; t < 8; t++) {
        std::array<Eingabe, 4> in;
        in[0].kreuz = t < 3 ? 2 : -1, in[1].kreuz = t < 3 ? 0 : -1, in[2].kreuz = t < 3 ? 2 : -1;
        w.tick(in);
        viewEreignisse(w);
        viewTakt(w);
    }
    zeige(w, "7-ring");
    // Rucksack: Fach zu und offen, alle sechs Items in der Welt
    w.starte(werte, Stufe::Leicht, {0, 1, 2, 3}, 42);
    richte(w, {0, 0, 0, 0});
    viewArt[0] = viewArt[1] = viewArt[2] = viewArt[3] = 1;
    w.taschen = true, w.wellenPause = 9999;
    for (int i = 0; i < 4; i++) w.sp[i].tasche = {2, 1, 2, 1, 1, 1}, w.sp[i].pos = {i * 5.6f - 8.4f, 2}, w.sp[i].blick = {0, -1};
    for (int i = 0; i < 9; i++) w.ge[w.erzeuge(Art(i % 3), {i * 2.4f - 9.6f, -3.f - i % 2})].z = GZ::Laeuft;
    auto nimm = [&](std::array<int, 4> was, std::array<int, 4> kreuz, int lang) {
        for (int i = 0; i < 4; i++)
            if (was[i] >= 0) w.sp[i].item = was[i], w.sp[i].itemPause = 0;
        for (int t = 0; t < lang; t++) {
            std::array<Eingabe, 4> in;
            for (int i = 0; i < 4; i++) in[i].item = t < 3 && was[i] >= 0, in[i].kreuz = t < 3 ? kreuz[i] : -1;
            w.tick(in);
            for (auto& s : w.sp) s.leben = std::max(s.leben, 3);
            viewEreignisse(w);
            viewTakt(w);
        }
    };
    w.sp[0].leben = w.sp[1].leben = 3;
    nimm({0, 1, 2, 3}, {-1, -1, -1, -1}, 50);
    zeige(w, "7a-rucksack");
    nimm({4, -1, -1, 5}, {-1, 1, -1, -1}, 70);
    w.itemGeben(1, It::Nebelkugel);
    nimm({-1, -1, -1, -1}, {-1, -1, 3, -1}, 6);
    zeige(w, "7b-rucksack");
    w.zo.fill({});
    for (auto& s : w.sp) s.pos = {s.pos.x * .15f, 2};
    nimm({2, -1, -1, -1}, {-1, -1, -1, -1}, 90);
    zeige(w, "7c-nebel");
    w.ha[0] = Happen{true, false, {-3, 3}, 0, Fund::Item, It::Helfertier}, w.ha[1] = Happen{true, false, {3, 3}, 0, Fund::Item, It::Schutztrank};
    viewArt[2] = 2;
    nimm({-1, -1, -1, -1}, {-1, -1, -1, -1}, 260);
    zeige(w, "7d-fach");
    // Aufgeladene Angriffe aller Helden, Anvisieren, Luftsprint
    for (int s = 0; s < 3; s++) {
        w.starte(werte, Stufe::Mittel, {s == 1 ? 4 : 0, 1, 2, s == 2 ? 1 : 3}, 42);
        if (s < 2) richte(w, {s ? 0 : KLINGE, s ? EIS : FEUER, s ? SCHARF : BOMBE, 0});
        if (s == 2) richte(w, {WAECHTER, -1, -1, LICHT});
        w.wellenPause = 9999;
        for (int i = 0; i < 4; i++) w.sp[i].pos = {i * 4.4f - 6.6f, 3}, w.sp[i].blick = {0, -1};
        for (int i = 0; i < 12; i++) {
            const int g = w.erzeuge(Art(i % 3), {(i / 3) * 4.4f - 6.6f + (i % 3 - 1) * .9f, i % 3 == 1 ? -3.f : -2.2f});
            w.ge[g].z = GZ::Betaeubt, w.ge[g].leben = 40, w.ge[g].dauer = 900;
        }
        for (int t = 0; t < 96; t++) {
            std::array<Eingabe, 4> in;
            for (auto& q : in) q.angriff = t < 62;
            w.tick(in);
            viewEreignisse(w);
            viewTakt(w);
            for (int m : {30, 60, 72, 80, 86, 90})
                if (t == m) zeige(w, ("7e-kraft" + std::to_string(s) + "-" + std::to_string(m)).c_str());
        }
    }
    for (int i = 0; i < 4; i++) w.sp[i].pos = {i * 4.4f - 6.6f, 3}, w.sp[i].blick = {0, -1};
    for (int t = 0; t < 60; t++) {
        std::array<Eingabe, 4> in;
        for (int i = 0; i < 4; i++) {
            in[i].fix = i < 3, in[i].weg = i == 0 ? V2{1, 0} : i == 3 && t > 20 ? V2{1, 0} : V2{};
            in[i].hoch = i == 3 && t >= 20 && t < 30, in[i].renn = (i == 3 && t == 30) || (i == 0 && t == 30), in[i].angriff = i == 1 && t == 24;
        }
        w.tick(in);
        viewEreignisse(w);
        viewTakt(w);
        for (int m : {18, 34, 40})
            if (t == m) zeige(w, ("7f-ziel-" + std::to_string(m)).c_str());
    }
    // In der Luft kann jeder etwas anderes
    w.starte(werte, Stufe::Mittel, {0, 1, 2, 4}, 42);
    richte(w, {KLINGE, EIS, BOMBE, WERFER});
    w.wellenPause = 9999;
    for (int i = 0; i < 4; i++) w.sp[i].pos = {i * 4.4f - 6.6f, 2.5f}, w.sp[i].blick = {i == 3 ? 1.f : 0.f, i == 3 ? 0.f : -1.f};
    for (int i = 0; i < 12; i++) {
        const int g = w.erzeuge(i > 8 ? Art::Kobold : Art(i % 3), i > 8 ? V2{8.f + (i - 9) * 1.6f, 2.5f} : V2{(i / 3) * 4.4f - 6.6f + (i % 3 - 1) * .9f, i % 3 == 1 ? -1.6f : -.6f});
        w.ge[g].z = GZ::Betaeubt, w.ge[g].leben = 40, w.ge[g].dauer = 900;
    }
    for (int t = 0; t < 90; t++) {
        std::array<Eingabe, 4> in;
        for (int i = 0; i < 4; i++) in[i].hoch = t < 14 || (t >= 20 && (t < 32 || i == 1)), in[i].angriff = i != 1 && t >= 34 && t < 37;
        in[3].weg = {.8f, 0}, in[3].angriff = w.sp[3].z == SZ::Luft && w.sp[3].vy < 0 && t % 3 == 0;
        w.tick(in);
        viewEreignisse(w);
        viewTakt(w);
        for (int m : {38, 43, 47, 50, 54, 64})
            if (t == m) zeige(w, ("7g-luft-" + std::to_string(m)).c_str());
    }
    w.starte(werte, Stufe::Mittel, {0, 1, 2, 0}, 42);
    viewArt[0] = viewArt[1] = 1, viewArt[2] = 1, viewArt[3] = 0;
    richte(w, {0, 0, 0, -1});
    richte(w, {-1, -1, -1, -1});
    rechne(w, 200);
    w.teamPunkte = w.teamZiel();
    rechne(w, 14);
    zeige(w, "8-aufstieg");
    while (!w.gewonnen && w.takt < 60 * 900) rechne(w, 1, .9f);
    rechne(w, 40);
    zeige(w, "10-orden");
    // Tamo mit den anderen: Pfähle in jeder Richtung, eine Welle mitten im Kampf
    for (int art = 0; art < 3; art++) {
        w.starte(werte, Stufe::Mittel, {3, 0, 1, 2}, 11);
        richte(w, {art, KLINGE, EIS, SCHARF});
        w.teamPunkte = 0;
        for (int n = 0; n < 12; n++) w.erzeuge(Art(n % 5 == 4), {-3.5f + n % 6 * 1.4f, -2.f + n / 6 * 3.f});
        rechne(w, 60);
        for (int t = 0; t < 900 && !(w.pf[0].lebt && w.pf[1].lebt && w.pf[0].schlag == 9); t++) rechne(w, 1, .9f);
        zeige(w, art == 0 ? "11-tamo-donner" : art == 1 ? "12-tamo-herz" : "13-tamo-kraft");
    }
    {  // Riesentotem mitten im Kampf, alle vier stehen darin
        w.starte(werte, Stufe::Mittel, {3, 0, 1, 2}, 11);
        richte(w, {0, KLINGE, EIS, SCHARF});
        w.teamPunkte = 0;
        for (int n = 0; n < 12; n++) w.erzeuge(Art(n % 5 == 4), {-3.5f + n % 6 * 1.4f, -2.f + n / 6 * 3.f});
        rechne(w, 60);
        w.sp[0].z = SZ::Frei, w.sp[0].energie = 100;
        for (int t = 0; t < 20; t++) {
            std::array<Eingabe, 4> ein{};
            ein[0].spezial = t < 3;
            w.tick(ein), viewEreignisse(w), viewTakt(w);
        }
        rechne(w, 110, .9f);
        zeige(w, "16-riesentotem");
    }
    // Klapper in allen drei Richtungen: Arm hin und zurück, voller Wurf, Haufen, Kegeln, umgefallen
    for (int art = 0; art < 3; art++) {
        w.starte(werte, Stufe::Mittel, {4, -1, -1, -1}, 11);
        richte(w, {art, -1, -1, -1});
        w.teamPunkte = 0;
        for (int n = 0; n < 6; n++) w.erzeuge(Art::Knochling, {-3.f + n % 3 * 3.f, -3.4f + n / 3 * 2.2f});
        for (int t = 0; t < 60; t++) w.tick({});
        auto& p = w.sp[0];
        auto spiele = [&](int von, int bis, auto taste, std::initializer_list<std::pair<int, const char*>> bilder) {
            for (int t = von; t < bis; t++) {
                std::array<Eingabe, 4> ein{};
                taste(ein[0], t);
                w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
                for (auto [wann, name] : bilder)
                    if (t == wann) zeige(w, name);
            }
        };
        auto bereit = [&] { p.z = SZ::Frei, p.t = 0, p.pos = {0, 2.6f}, p.blick = {0, -1}, p.leben = p.maxLeben, p.energie = 100, p.abwehrPause = 0; };
        bereit(), viewKamera(w, true);
        if (art == 0) {
            spiele(0, 60, [](Eingabe& e, int t) { e.angriff = t % 16 < 3; }, {{4, "18-klapper-holt-aus"}, {17, "18-klapper-arm"}, {34, "18-klapper-arme-weg"}});
            bereit();
            spiele(0, 110, [](Eingabe& e, int t) { e.angriff = t < 50; }, {{44, "18-klapper-laedt"}, {66, "18-klapper-voll"}});
            bereit(), p.leben = 1;
            spiele(0, 50, [&](Eingabe&, int t) { if (t == 1) p.schutz = 0, p.leben = 1; }, {});
        } else if (art == 1) {
            spiele(0, 120, [](Eingabe& e, int t) { e.abwehr = t < 90; }, {{10, "19-klapper-faellt"}, {40, "19-klapper-haufen"}, {60, "19-klapper-lockt"}, {93, "19-klapper-buh"}, {104, "19-klapper-steht"}});
        } else
            spiele(0, 150, [](Eingabe& e, int t) { e.spezial = t < 3, e.weg = {t < 60 ? .3f : -1.f, t < 60 ? -1.f : .2f}; }, {{14, "20-klapper-kopf-ab"}, {34, "20-klapper-kegelt"}, {70, "20-klapper-kegelt2"}});
        if (art == 0) {  // unter die Erde und woanders wieder heraus, erst vom Boden, dann kopfüber
            viewEreignisse(w);
            bereit(), p.pos = {-3.4f, 1.4f}, p.grabPause = 0;
            spiele(0, 90, [](Eingabe& e, int t) { e.renn = t < 200, e.weg = {1, t < 26 ? -.5f : .2f}; }, {{4, "18-klapper-taucht-ab"}, {24, "18-klapper-graebt"}, {44, "18-klapper-graebt2"}, {57, "18-klapper-kuckuck"}, {66, "18-klapper-kuckuck2"}});
            bereit(), p.pos = {-2.4f, 1.4f}, p.grabPause = 0;
            spiele(0, 60, [](Eingabe& e, int t) { e.hoch = t < 9, e.renn = t > 11 && t < 40, e.weg = {1, 0}; }, {{13, "18-klapper-kopfueber"}, {18, "18-klapper-welle"}, {22, "18-klapper-welle2"}});
        }
    }
    // Tragen und werfen: heben, über dem Kopf mit Zielkreis, im Flug, Treffer
    for (int held = 0; held < HELDEN; held++) {
        waehle("1-1");
        w.starteLevel(werte, plan, Stufe::Mittel, {held, -1, -1, -1}, 5);
        auto& p = w.sp[0];
        for (auto& d : w.dinge)
            if (d.art == DA::Bruch) {
                d.pos = p.pos + V2{2.4f, .3f}, d.nr = held % 3;
                break;
            }
        p.pos = p.pos + V2{1.3f, .3f}, p.blick = {1, 0};
        const int g = w.erzeuge(Art::Knochling, p.pos + V2{5.5f, .4f});
        w.ge[g].z = GZ::Pause, w.ge[g].dauer = 9999, w.ge[g].leben = 60;
        viewKamera(w, true);
        for (int t = 0; t < 62; t++) {
            std::array<Eingabe, 4> ein{};
            ein[0].hilf = t > 7 && t < 11, ein[0].fix = t > 24 && t < 27, ein[0].angriff = t > 26 && t < 44;
            w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
            const char* n = t == 5 ? "a" : t == 13 ? "b" : t == 36 ? "c" : t == 50 ? "d" : nullptr;
            if (n && (held == 0 || t == 36)) zeige(w, (std::string("17-tragen-") + std::to_string(held) + n).c_str());
        }
        viewBuehne(nullptr);
    }
    // Goldene Kugel: kommt an, fliegt zurück, der Zauberer ist benommen
    w.starte(werte, Stufe::Mittel, {0, 1, -1, -1}, 13);
    w.keinerKommt();
    w.wellenPause = 1 << 28;
    const int zau = w.erzeuge(Art::Zauberer, {3, -3});
    w.ge[zau].leben = w.ge[zau].maxLeben = 900, w.ge[zau].zahl = 1;
    int zurueck = -1;
    bool nah = false, wirr = false;
    for (int t = 0; t < 600 && !wirr; t++) {
        std::array<Eingabe, 4> in;
        in[0].fix = in[1].fix = true;
        if (zurueck < 0) w.sp[0].pos = {-1, 2}, w.sp[0].blick = norm(V2{4, -5});
        for (auto& s : w.gs)
            if (s.lebt && s.gold && s.art == GA::Feind) {
                in[0].angriff = laenge(s.pos - w.sp[0].pos) < 2 && t % 2;
                if (!nah && laenge(s.pos - w.sp[0].pos) < 3.6f) nah = true, zeige(w, "15-goldkugel");
            }
        w.tick(in);
        for (auto& q : w.ereignisse)
            if (q.art == EA::GoldZurueck && zurueck < 0) zurueck = t;
        viewEreignisse(w);
        viewTakt(w);
        if (zurueck >= 0 && t == zurueck + 12) zeige(w, "16-gold-zurueck");
        if (zurueck >= 0 && w.ge[zau].z == GZ::Betaeubt && w.ge[zau].t > 20) wirr = true, zeige(w, "17-benommen");
    }
    printf("Kamera: %d Spieler außerhalb des Bildes\n", raus);
    return raus ? 1 : 0;
}

// Bildfolgen der Schläge zum Prüfen: je Reihe zwölf Ausschnitte im Abstand weniger Ticks
static int ablaeufe(const std::string& nur) {
    struct Folge {
        const char* name;
        char
            taste;  // a schnell drücken, l aufladen, b Abwehr, k Schild und Stoß, y Sprung, s Spezial, - Gegner schlägt
        int held, wahl, ab, schritt, bilder;
        Art art;
        float weit;
    };
    const Folge F[] = {{"a-kombo", 'a', 0, 0, 4, 3, 18, Art::Krieger, 1.9f},
                       {"b-klinge-voll", 'l', 0, 0, 60, 4, 12, Art::Knochling, 2.1f},
                       {"c-hammer-voll", 'l', 0, 1, 78, 5, 12, Art::Knochling, 2.1f},
                       {"d-speer-voll", 'l', 0, 2, 60, 3, 12, Art::Knochling, 2.6f},
                       {"e-stoss", 'k', 0, 2, 0, 3, 12, Art::Knochling, 2.f},
                       {"f-feuer-voll", 'l', 1, 0, 55, 6, 12, Art::Knochling, 2.4f},
                       {"g-eis-voll", 'l', 1, 1, 55, 6, 12, Art::Knochling, 2.4f},
                       {"h-licht-voll", 'l', 1, 2, 55, 4, 12, Art::Knochling, 2.4f},
                       {"i-kuppel", 'b', 1, 2, 0, 5, 12, Art::Knochling, 1.6f},
                       {"j-scharf", 'l', 2, 0, 50, 5, 12, Art::Knochling, 2.4f},
                       {"k-netz", 'b', 2, 1, 2, 6, 12, Art::Knochling, 2.4f},
                       {"l-bombe", 'b', 2, 2, 2, 7, 18, Art::Knochling, 2.4f},
                       {"m-rolle", 'y', 2, 0, 0, 2, 12, Art::Knochling, 6.f},
                       {"n-ansturm", 'y', 0, 0, 0, 2, 12, Art::Knochling, 1.7f},
                       {"o-befreien", 'r', 1, 0, 10, 6, 12, Art::Knochling, 2.3f},
                       {"p-trommel", 'a', 3, -1, 2, 2, 18, Art::Knochling, 1.8f},
                       {"q-donner", 't', 3, 0, 2, 4, 18, Art::Knochling, 2.6f},
                       {"r-wirbel", 't', 3, 1, 2, 4, 18, Art::Knochling, 4.2f},
                       {"s-mut", 't', 3, 2, 2, 4, 18, Art::Knochling, 2.6f},
                       {"t-trommelwirbel", 's', 3, 0, 2, 5, 18, Art::Knochling, 2.4f},
                       {"u-tamo-rolle", 'y', 3, 0, 0, 2, 12, Art::Knochling, 6.f},
                       {"w-totem-rollt", 'l', 3, 0, 44, 5, 18, Art::Knochling, 4.f},
                       {"v-tamo-befreit", 'r', 3, 0, 10, 6, 12, Art::Knochling, 2.3f}};
    Einstellung e;
    for (auto& f : F) {
        if (!nur.empty() && nur.find(f.name[0]) == std::string::npos) continue;
        Welt w;
        w.starte(werte, Stufe::Mittel, {f.held, f.taste == 'r' ? 0 : -1, -1, -1}, 5);
        bool geladen = false;
        w.keinerKommt();
        w.wellenPause = 1 << 20;
        w.sp[0].pos = {0, 0};
        richte(w, {f.wahl, -1, -1, -1});
        if (f.taste == 'r') w.sp[1].z = SZ::Blase, w.sp[1].leben = 0, w.sp[1].pos = {1.3f, 0};
        w.sp[0].energie = f.taste == 's' ? 100 : 20;
        int g = w.erzeuge(f.art, {f.weit, 0});
        w.ge[g].leben = w.ge[g].maxLeben = 500;
        bool laeuft = f.taste == '-';
        w.ge[g].z = laeuft ? GZ::Laeuft : GZ::Betaeubt;
        if (f.name[0] != 'a') {  // zweiter Gegner für Kette und Explosion
            int n = w.erzeuge(f.art, {f.weit - .3f, -1.5f});
            w.ge[n].z = w.ge[g].z;
            w.ge[n].dauer = 1 << 20;
            w.ge[n].leben = 500;
        }
        w.ge[g].dauer = 1 << 20;
        w.ge[g].blick = {-1, 0};
        viewKamera(w, true);
        const int B = 320, H = 260, SP = 6, N = f.bilder;
        Image blatt = GenImageColor(B * SP, H * (N / SP), BLACK);
        for (int t = 0, n = 0; n < N; t++) {
            std::array<Eingabe, 4> ein;
            ein[0].angriff =
                (f.taste == 'a' && t % 9 < 4) || (f.taste == 't' && t > 26 && t % 9 < 4) ||
                (f.taste == 'l' && t > 2 && !w.sp[0].voll && w.sp[0].ladung <= w.ladezeit(0) + 8 && !geladen) ||
                (f.taste == 'k' && t > 14 && t < 18);
            ein[0].spezial = f.taste == 's' && t < 3;
            ein[0].abwehr = (f.taste == 'b' && t < 26) || (f.taste == 't' && t < 3) || (f.taste == 'k' && t < 20);
            ein[0].sprung = (f.taste == 'y' && t < 3) || (f.taste == 'r' && t > 16);
            if (f.taste == 'y') ein[0].weg = {t < 14 ? 1.f : 0.f, 0};
            ein[0].fix = t == 1 && f.taste != 'y';
            w.tick(ein);
            geladen |= w.sp[0].ladung > w.ladezeit(0) + 7;
            viewEreignisse(w);
            viewTakt(w);
            if (t < f.ab || (t - f.ab) % f.schritt) continue;
            BeginDrawing();
            viewZeichne(w, e, f.taste == 'r');
            rlDrawRenderBatchActive(), kernAnzeigeFertig();
            Image im = LoadImageFromScreen();
            EndDrawing();
            Rectangle q{640 - B / 2.f, 360 - H / 2.f - 10, B, H};
            ImageDrawImageRec(&blatt, im, q, {float(n % SP * B), float(n / SP * H)}, WHITE);
            UnloadImage(im);
            n++;
        }
        ExportImage(blatt, (std::string(PF_AUSGABE) + f.name + ".png").c_str());
        UnloadImage(blatt);
    }
    return 0;
}

// Für die Auswahl: jedes Spiel mitten im Geschehen, ohne Anzeige. tools/spielbilder.py macht daraus assets/fertig/spiele.png
// Kraft-Sprint: jeder Held einmal quer durch eine Reihe, Pimm in allen drei Richtungen
static int kraftlaufBilder() {
    Einstellung e;
    static Welt w;
    auto zeige = [&](const Welt& w, const char* n) {
        viewKamera(w, true);
        for (int i = 0; i < 2; i++) {
            BeginDrawing();
            viewZeichne(w, e, true);
            if (i) {
                bildSpeichern(n);
            }
            EndDrawing();
        }
        printf("%s: %d Dreiecke, %d Aufrufe\n", n, viewDreiecke, viewAufrufe);
    };
    struct Szene { int held, wahl; const char* name; };
    for (const Szene z : {Szene{0, -1, "runa"}, {1, 0, "pimm-feuer"}, {1, 1, "pimm-eis"}, {1, 2, "pimm-licht"}, {2, -1, "finn"}, {3, -1, "tamo"}, {4, -1, "klapper"}}) {
        w.starte(werte, Stufe::Mittel, {z.held, 0, -1, -1}, 11);
        richte(w, {z.wahl, -1, -1, -1});
        w.teamPunkte = 0;
        for (int n = 0; n < 6; n++) w.erzeuge(n % 3 == 2 ? Art::Krieger : Art::Knochling, {-2.6f + 1.4f * float(n), 1 + (n % 2 ? 1.f : -1.f) * (z.held == 2 ? 1.7f : .5f)});
        for (int t = 0; t < 60; t++) w.tick({});
        for (auto& g : w.ge) g.leben = g.maxLeben = 30;
        auto& p = w.sp[0];
        p.z = SZ::Frei, p.t = 0, p.pos = {-5, 1}, p.blick = {1, 0}, p.leben = p.maxLeben;
        w.sp[1].pos = {0, 3.2f};
        viewKamera(w, true), viewEreignisse(w);
        const int voll = w.ladezeit(0) + 30;
        const auto wo = w.ge;
        for (int t = 0; t < voll + 90; t++) {
            if (t < voll) w.ge = wo, w.sp[1].pos = {-7, 4.5f}, p.pos = {-5, 1}, p.leben = p.maxLeben;
            std::array<Eingabe, 4> ein{};
            ein[0].angriff = t < voll + 2, ein[0].renn = t == voll, ein[0].weg = t >= voll && p.kraftlauf + (t < voll + 2) ? V2{1, 0} : V2{};
            w.sp[1].schutz = 2;
            w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
            for (int wann : {-2, 6, 16, 30, 46, 64, 84})
                if (t == voll + wann) zeige(w, (std::string("kraftlauf-") + z.name + "-" + std::to_string(wann + 2)).c_str());
        }
    }
    return 0;
}
// Das erste Wolkenlevel: Aufwind, Gleiten, Absturz mit Flitz, Federn
static int wolkenBilder(const char* nr) {
    Einstellung e;
    static Welt w;
    waehle(nr);
    const LevelPlan& p = plan;
    w.starteLevel(werte, p, Stufe::Schwer, {0, 1, 2, -1}, 5);
    richte(w, {0, 0, 0, -1});
    viewArt[0] = viewArt[1] = viewArt[2] = 1;
    auto zeige = [&](const char* n) {
        viewKamera(w, true);
        for (int i = 0; i < 2; i++) {
            BeginDrawing();
            viewZeichne(w, e, true);
            if (i) bildSpeichern(n);
            EndDrawing();
        }
        printf("%s: %d Dreiecke, %d Aufrufe\n", n, viewDreiecke, viewAufrufe);
    };
    auto stelle = [&](V2 o) {
        for (int i = 0; i < 3; i++) w.sp[size_t(i)].pos = w.sicher[size_t(i)] = w.stand[size_t(i)] = o + V2{-1.3f * float(i), i == 1 ? 1.4f : i == 2 ? -1.2f : 0.f};
        for (size_t k = 0; k < p.weg.size(); k++)
            if (laenge(p.weg[k] - o) < laenge(p.weg[size_t(w.wegNr)] - o)) w.wegNr = int(k);
        w.kampfZahl = 0;
        for (auto& k : p.kampf) w.kampfZahl += k.f.mitte().x < o.x;
        w.kampf = -1, viewKamera(w, true), viewEreignisse(w);
    };
    auto laufe = [&](int takte, V2 weg, bool hoch) {
        for (int t = 0; t < takte; t++) {
            std::array<Eingabe, 4> ein{};
            ein[0].weg = weg, ein[0].hoch = hoch;
            w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
        }
    };
    if (!strcmp(nr, "W-2")) {  // Blitzfelder, Kugelblitz und Kette
        auto bis = [&](int t) { while (w.takt % DO_LANG != t) laufe(1, {}, false); };
        auto mitte = [&] { for (auto& q : w.sp) q.leben = q.maxLeben, q.schutz = 0; };
        stelle({7, 2}), bis(40), zeige("w2-start");
        stelle({15, 2}), bis(75), zeige("w2-ring-drei"), bis(118), laufe(4, {}, false), zeige("w2-kracht");
        stelle({28, 2}), bis(80), zeige("w2-schachbrett"), laufe(120, {}, false), zeige("w2-schachbrett2");
        stelle({88, 1}), bis(70), zeige("w2-wind-feld");
        for (size_t k = 0; k < p.kampf.size(); k++) {
            if (k != 0 && k != 1 && k != 4) continue;
            stelle(p.kampf[k].f.mitte()), w.kampfZahl = int(k), rechne(w, 330);
            bool knistert = false, fliegt = false, funke = false, glueht = false;
            for (int t = 0; t < 2600 && !(knistert && fliegt && funke && glueht); t++) {
                std::array<Eingabe, 4> ein{};
                for (int i = 0; i < 3; i++) ein[size_t(i)] = computerspieler(w, i, .9f);
                w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false), mitte();
                const std::string vor = "w2-k" + std::to_string(k + 1);
                if (t == 100) zeige((vor + "-kampf").c_str());
                if (k == 0 && t > 100) break;
                for (auto& g : w.ge) {
                    if (!g.lebt || g.art != Art::Kugelblitz) continue;
                    if (!knistert && g.zahl == 1 && g.frist * 4 > g.dauer * 3) knistert = true, zeige((vor + "-knistert").c_str());
                    if (!fliegt && g.zahl == 2) fliegt = true, zeige((vor + "-fliegt").c_str());
                    if (!funke && g.zahl == 3) funke = true, zeige((vor + "-funke").c_str());
                }
                for (int r : w.ableiterRuhe)
                    if (!glueht && r > 30) glueht = true, zeige((vor + "-ableiter").c_str());
            }
        }
        stelle({184, 4}), bis(60), zeige("w2-kette-leer");
        const V2 a = w.keWolke(0), b = p.zwei[0].tor;
        for (int runde = 0; runde < 2; runde++) {
            for (int t = 0; t < 400 && w.kette.lampen < 1 + runde * 2; t++) {
                std::array<Eingabe, 4> ein{};
                const V2 von = w.keWolke(0);
                for (int i = 0; i < 3; i++) w.sp[size_t(i)].pos = von + (b - von) * (float(i + 1) / 4), ein[size_t(i)].hilf = runde || i < 2, ein[size_t(i)].sprung = false;
                w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false), mitte();
                if (t == 80) zeige(runde ? "w2-kette-zu" : "w2-kette-offen");
                if (!runde && t > 130) break;
            }
        }
        printf("Lampen %d, Wolke %.1f %.1f\n", w.kette.lampen, double(a.x), double(a.z));
        zeige("w2-kette-lampen");
        w.zwei[0].offen = true, w.zwei[0].t = 0, laufe(35, {}, false), zeige("w2-bruecke-waechst"), laufe(70, {}, false), zeige("w2-bruecke");
        stelle({300, 3}), laufe(60, {}, false), zeige("w2-ende");
        return 0;
    }
    if (!strcmp(nr, "W-6")) {  // Nimbus
        const auto& b = w.boss;
        auto spiele = [&](int takte, auto bis) {
            for (auto& q : w.sp) q.computer = true;
            for (int t = 0; t < takte && !bis(); t++) {
                std::array<Eingabe, 4> ein{};
                for (int i = 0; i < 4; i++)
                    if (w.sp[size_t(i)].aktiv) ein[size_t(i)] = computerspieler(w, i, .95f);
                w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
                for (auto& q : w.sp) q.leben = q.maxLeben;
            }
            for (auto& q : w.sp) q.computer = false;
        };
        auto hin = [&](size_t k) {
            stelle(p.kampf[k].f.mitte() + V2{-14.6f, 0}), w.kampfZahl = int(k), laufe(20, {}, false), zeige((std::string("w6-vor-") + std::to_string(k)).c_str());
            stelle(p.kampf[k].f.mitte() + V2{0, 4}), w.kampfZahl = int(k);
            spiele(500, [&] { return w.panzerDa(); });
        };
        stelle({4, 2}), laufe(60, {}, false), zeige("w6-start");
        hin(1), laufe(20, {}, false), zeige("w6-ruecken");
        spiele(1500, [&] { return w.niHolt() && b.t > 40; }), zeige("w6-holt");
        spiele(1500, [&] { return w.niHolt() && w.niFest() == w.niStehen() && b.t > b.ansage - 12; }), zeige("w6-alle-fest");
        spiele(1500, [&] { return w.niAn() == NI_REIHEN && b.t > b.ansage + 60; }), zeige("w6-schwall");
        spiele(6000, [&] { return b.z == BZ::Wanken && b.t > 30; }), zeige("w6-pfropf-ko");
        spiele(9000, [&] { return b.phase == 1 && w.niHolt() && b.t > 60; }), laufe(120, {}, false), zeige("w6-hicks");
        hin(3), laufe(60, {}, false), zeige("w6-maul");
        spiele(3000, [&] { return w.niSaugt() && b.t > 40 && (w.sp[0].zielt > 6 || w.sp[1].zielt > 6 || w.sp[2].zielt > 6 || w.sp[3].zielt > 6); }), zeige("w6-saugt");
        spiele(3000, [&] { return w.niAn() == NI_HOLT && b.t > b.ansage + 8; }), zeige("w6-prustet");
        spiele(3000, [&] { return w.niAn() == NI_REIHEN && b.t > b.ansage + 60; }), zeige("w6-boote");
        spiele(9000, [&] { return b.z == BZ::Wanken && b.t > 40; }), zeige("w6-maul-ko");
        spiele(9000, [&] { return b.z == BZ::Befreit && b.t > 30; }), zeige("w6-maul-frei");
        stelle({203, 2}), w.kampfZahl = 4, laufe(90, {}, false), zeige("w6-schlund");
        hin(4), laufe(30, {}, false), zeige("w6-schatten");
        for (int n = 0; n < 3; n++) spiele(200, [&] { return false; }), zeige((std::string("w6-schatten-") + std::to_string(n)).c_str());
        spiele(9000, [&] { return b.z == BZ::Wanken && b.t > 30; }), zeige("w6-urstaub-ko");
        spiele(9000, [&] { return b.phase == 1 && w.nimbus.tausch > 9 * 60 - 30; }), zeige("w6-tausch");
        spiele(9000, [&] { return b.z == BZ::Befreit && b.t > 25; }), zeige("w6-befreit");
        stelle({316, 3}), w.kampfZahl = 5, laufe(200, {}, false), zeige("w6-ende");
        return 0;
    }
    if (!strcmp(nr, "W-5")) {  // die drei Winde
        auto spiele = [&](int takte, auto bis) {
            for (auto& q : w.sp) q.computer = true;
            for (int t = 0; t < takte && !bis(); t++) {
                std::array<Eingabe, 4> ein{};
                for (int i = 0; i < 4; i++)
                    if (w.sp[size_t(i)].aktiv) ein[size_t(i)] = computerspieler(w, i, .95f);
                w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
                for (auto& q : w.sp) q.leben = q.maxLeben;
            }
            for (auto& q : w.sp) q.computer = false;
        };
        stelle({4, 2}), laufe(60, {}, false), zeige("w5-start");
        stelle({117, 2}), laufe(100, {}, false), zeige("w5-blitzweg");
        const auto& b = w.boss;
        auto hin = [&](size_t k) {
            stelle(p.kampf[k].f.mitte() + V2{-14.6f, 0}), w.kampfZahl = int(k), laufe(20, {}, false), zeige((std::string("w5-vor-") + std::to_string(k)).c_str());
            stelle(p.kampf[k].f.mitte() + V2{0, 4}), w.kampfZahl = int(k);
            spiele(400, [&] { return w.panzerDa(); });
        };
        hin(1);
        spiele(900, [&] { return w.wiAn() == WI_HUSCH && w.wiHaelt(0) + w.wiHaelt(1) + w.wiHaelt(2) > -3 && b.t > b.ansage - 12; }), zeige("w5-husch-sack");
        spiele(900, [&] { return b.z == BZ::Wanken && b.t > 20; }), zeige("w5-husch-ko");
        hin(3);
        spiele(900, [&] { return w.wiSaugt() && b.t > 40 && (w.sp[0].zielt > 6 || w.sp[1].zielt > 6 || w.sp[2].zielt > 6); }), zeige("w5-pusta-saugt");
        spiele(900, [&] { return b.z == BZ::Wanken && b.t > 20; }), zeige("w5-pusta-ko");
        hin(5);
        spiele(900, [&] { return w.wiDreht() && b.t > b.ansage + 20; }), zeige("w5-wirbel-dreht");
        spiele(900, [&] { return w.wiAmBand() > 1 && w.winde.zug > 25; }), zeige("w5-wirbel-band");
        for (auto& q : w.sp) q.gold = 31;
        hin(6);
        zeige("w5-alle-da");
        spiele(3000, [&] { return w.zielFertig() == 1 && w.panzerDa() && w.wiAn() >= 0 && b.t > 30; }), zeige("w5-einer-muede");
        spiele(3000, [&] { return w.wiAn() == 3 && b.t > b.ansage + 3; }), zeige("w5-hosen");
        spiele(3000, [&] { return b.z == BZ::Wanken && b.t > 60; }), zeige("w5-alle-ko");
        spiele(6000, [&] { return b.phase == 1 && w.panzerDa() && w.wiAn() >= 0 && b.t > 20; }), zeige("w5-runde2");
        spiele(9000, [&] { return b.z == BZ::Befreit && b.t > 40; }), zeige("w5-befreit");
        laufe(200, {}, false), zeige("w5-schlafen");
        stelle({376, 3}), laufe(60, {}, false), zeige("w5-ende");
        return 0;
    }
    if (!strcmp(nr, "W-4")) {  // Vogelzug und Papierdrachen
        auto heile = [&] { for (auto& q : w.sp) q.leben = q.maxLeben; };
        auto spiele = [&](int takte, auto bis) {
            for (auto& q : w.sp) q.computer = true;  // sonst löst keiner ab: Menschen gehen vor
            for (int t = 0; t < takte && !bis(); t++) {
                std::array<Eingabe, 4> ein{};
                for (int i = 0; i < 4; i++)
                    if (w.sp[size_t(i)].aktiv) ein[size_t(i)] = computerspieler(w, i, .9f);
                w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false), heile();
            }
            for (auto& q : w.sp) q.computer = false;
        };
        auto& s = w.zug;
        auto flug = [&](size_t k, const char* vor) {  // steht bei den Gänsen und fliegt los
            w.kampf = -1, w.ge = {}, w.pf = {};
            for (size_t j = 0; j < k; j++) w.zwei[j].offen = true;
            const std::string v = std::string("w4-") + vor;
            stelle(p.zwei[k].griff[0] + V2{-1, 1}), laufe(20, {}, false), zeige((v + "-gaense").c_str());
            for (int i = 0; i < 4; i++) w.sp[size_t(i)].pos = p.zwei[k].griff[0] + V2{-1.4f + 1.2f * float(i % 2), -1.2f + 1.1f * float(i)};
            spiele(400, [&] { return w.vzFliegt() && s.t > 45; }), zeige((v + "-steigt").c_str());
            spiele(400, [&] { return s.t > VZ_AB + 60; }), zeige((v + "-oben").c_str());
            return v;
        };
        auto v = flug(0, "f1");
        spiele(900, [&] { return s.s > 84; }), zeige((v + "-wolken").c_str());
        spiele(1500, [&] { return s.vorn >= 0 && s.puste[size_t(s.vorn)] < VZ_WARN - .04f; }), zeige((v + "-muede").c_str());
        spiele(1500, [&] { return s.s > 164; }), zeige((v + "-tor").c_str());
        s.sturm = 8, s.puste = {.1f, .05f, .3f, .5f}, s.matt = {true, true, false, false}, laufe(4, {}, false), zeige((v + "-sturm").c_str());
        s.sturm = 5, laufe(40, {}, false), zeige((v + "-blitz").c_str());
        s.sturm = VZ_FERN, s.puste.fill(.8f), s.matt.fill(false);
        spiele(4000, [&] { return !w.vzFliegt() || s.s > w.vzPlan().lang - 9; }), zeige((v + "-landet").c_str());
        spiele(400, [&] { return !w.vzFliegt(); }), laufe(40, {}, false), zeige((v + "-gelandet").c_str());
        stelle(p.kampf[1].f.mitte()), w.kampfZahl = 1, rechne(w, 200);
        bool zielt = false, saust = false, haengt = false, hoch = false;
        int t = 0;
        spiele(4000, [&] {
            t++;
            for (auto& g : w.ge) {
                if (!g.lebt || g.art != Art::Papierdrache || g.z == GZ::Entsteht) continue;
                if (!hoch && g.zahl == 0 && g.frist > 40) hoch = true, zeige("w4-k-hoch");
                if (!zielt && g.zahl == 1 && g.frist > 25) zielt = true, zeige("w4-k-zielt");
                if (!saust && g.zahl == 2 && g.frist > 6) saust = true, zeige("w4-k-saust");
                if (!haengt && g.zahl == 3 && g.frist > 40) haengt = true, zeige("w4-k-haengt");
            }
            return hoch && zielt && saust && haengt;
        });
        printf("Papierdrache: bei %.1f %.1f, Weg %d, verloren %d, Atem %d, fliegt %d, Kampf %d, Zahl %d, Welle %d, hoch %d zielt %d saust %d haengt %d\n", double(w.sp[0].pos.x), double(w.sp[0].pos.z), w.wegNr, int(w.verloren), w.atem, int(w.vzFliegt()), w.kampf, w.kampfZahl, w.welle, hoch, zielt, saust, haengt);
        v = flug(1, "f2");
        spiele(1500, [&] { return s.s > 62; }), zeige((v + "-schwarm").c_str());
        spiele(3000, [&] { return w.vzBoe() && s.boe < VZ_BOE - 30; }), zeige((v + "-boe").c_str());
        w.zug = {}, v = flug(2, "f3");
        spiele(3000, [&] { return s.drache.z == VK_SCHWEBT && s.drache.t > 30; }), zeige((v + "-schwebt").c_str());
        spiele(3000, [&] { return s.drache.z == VK_HAENGT && s.drache.t > 40; }), zeige((v + "-haengt").c_str());
        spiele(3000, [&] { return s.drache.z == VK_ZIELT && s.drache.t > 45; }), zeige((v + "-zielt").c_str());
        spiele(300, [&] { return s.drache.z == VK_FEGT && s.drache.t > 14; }), zeige((v + "-fegt").c_str());
        for (auto& f : s.feind)
            if (!f.lebt) { f = {}, f.lebt = f.papier = true, f.o = {5, 1}, f.v = {-6, .5f}; break; }
        laufe(5, {}, false), zeige((v + "-papier").c_str());
        w.zug = {}, w.zwei[2].offen = true;
        for (auto& q : w.sp) q.gold = 15;
        stelle({376, 3}), laufe(60, {}, false), zeige("w4-ende");
        return 0;
    }
    if (!strcmp(nr, "W-3")) {  // Türme, Ritter, Zugbrücke und Kanone
        auto heile = [&] { for (auto& q : w.sp) q.leben = q.maxLeben; };
        auto spiele = [&](int takte, auto bis) {  // drei Computerfreunde, bis etwas zu sehen ist
            for (int t = 0; t < takte && !bis(); t++) {
                std::array<Eingabe, 4> ein{};
                for (int i = 0; i < 3; i++) ein[size_t(i)] = computerspieler(w, i, .9f);
                w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false), heile();
            }
        };
        auto warte = [&](int takte, auto bis) { for (int t = 0; t < takte && !bis(); t++) laufe(1, {}, false), heile(); };
        auto korn = [&](bool feind, float nah) {
            for (auto& s : w.gs)
                if (s.lebt && s.korn && (s.art == GA::Feind) == feind)
                    for (auto& q : w.sp)
                        if (q.aktiv && laenge(q.pos - s.pos) < nah) return true;
            return false;
        };
        stelle({14, 1}), warte(200, [&] { return w.turmDran >= 0 && w.turmT > 48; }), zeige("w3-start-turm");
        warte(200, [&] { return korn(true, 2.4f); }), zeige("w3-korn-kommt");
        stelle({41, 0}), warte(400, [&] { return w.turmDran >= 0 && w.turmT > 48; }), zeige("w3-feld");
        spiele(500, [&] { return korn(false, 4); }), zeige("w3-zurueck");
        stelle({54, 1}), laufe(30, {}, false), zeige("w3-tor-zu");
        spiele(900, [&] { return w.tuerme[3].heil == 1 || w.tuerme[4].heil == 1; }), laufe(12, {}, false), zeige("w3-riss");
        spiele(1500, [&] { return w.tuerme[3].heil <= 0 || w.tuerme[4].heil <= 0; }), laufe(14, {}, false), zeige("w3-turm-faellt");
        for (int t : {3, 4}) w.tuerme[size_t(t)].heil = 0;
        laufe(28, {}, false), zeige("w3-bruecke-faellt"), laufe(60, {}, false), zeige("w3-bruecke");
        for (size_t k : {size_t(1), size_t(2), size_t(4)}) {
            stelle(p.kampf[k].f.mitte()), w.kampfZahl = int(k), rechne(w, 200);
            bool hebt = false, stampft = false, nackt = false, friert = false;
            const std::string vor = "w3-k" + std::to_string(k + 1);
            int t = 0;
            spiele(4000, [&] {
                if (++t == 160) zeige((vor + "-kampf").c_str());
                for (auto& g : w.ge) {
                    if (!g.lebt || g.art != Art::Hagelritter) continue;
                    if (!hebt && g.zahl == 1 && g.frist * 4 > g.dauer * 3) hebt = true, zeige((vor + "-hebt").c_str());
                    if (!stampft && g.zahl == 2 && g.frist * 2 > g.dauer) stampft = true, zeige((vor + "-stampft").c_str());
                    if (!nackt && g.hilfe > 0 && g.hilfe < HR_OFFEN - 20) nackt = true, zeige((vor + "-geknackt").c_str());
                    if (!friert && g.hilfe > 20 && g.hilfe < 60) friert = true, zeige((vor + "-friert").c_str());
                }
                return hebt && nackt && t > 160 && (k != 1 || (stampft && friert) || t > 2400);
            });
        }
        stelle({186, 3}), laufe(20, {}, false), zeige("w3-kanone-leer");
        auto auf = [&](bool feuert, bool laedt) {  // jeder auf seinem Platz
            std::array<Eingabe, 4> ein{};
            for (int r = 0; r < 3; r++) w.sp[size_t(r)].pos = w.hkPlatz(1, r);
            if (!laedt) w.sp[0].pos = w.hkPlatz(1, 0) + V2{-2.2f, .6f};
            ein[1].hilf = true, ein[2].hilf = feuert;
            if (w.kanone.auf >= 0) ein[1].weg.z = std::clamp((float(w.kanone.auf - 1) - w.kanone.zeigt) * 5, -1.f, 1.f);
            w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false), heile();
        };
        w.kanone.traegt[0] = true;
        for (int t = 0; t < 40; t++) auf(false, false);
        zeige("w3-kanone-traegt");
        for (int t = 0; t < 200 && !(w.kanone.auf >= 0 && w.kanone.aufT > 30 && w.hkTrifft()); t++) w.kanone.geladen = true, auf(false, true);
        zeige("w3-kanone-zielt");
        w.kanone.druck = {}, w.sp[2].vorher.hilf = false, auf(true, true);
        for (int t = 0; t < 13; t++) auf(false, true);
        zeige("w3-kanone-schuss");
        for (int t = 0; t < 18; t++) auf(false, true);
        zeige("w3-kanone-treffer");
        for (int t = 0; t < 400 && !std::any_of(w.gf.begin(), w.gf.end(), [](auto& f) { return f.lebt && f.hagel && f.t > 40; }); t++) auf(false, true);
        zeige("w3-kanone-hagel");
        w.zwei[1].offen = true, w.zwei[1].t = 0, laufe(26, {}, false), zeige("w3-mauer-faellt"), laufe(60, {}, false), zeige("w3-mauer-bruecke");
        for (auto& q : w.sp) q.gold = 7;
        stelle({292, 3}), laufe(60, {}, false), zeige("w3-ende");
        return 0;
    }
    stelle({4, 1}), laufe(60, {}, false), zeige("w1-start");
    stelle({10, -3.4f}), laufe(20, {}, false), zeige("w1-vor-dem-wind");
    laufe(30, {.7f, 0}, true), laufe(40, {}, true), zeige("w1-im-wind");
    stelle({66.2f, -1}), w.sp[0].z = SZ::Luft, w.sp[0].y = 2, w.sp[0].luft = 1, w.sp[0].traegt = 3;
    w.sp[1].pos = {57, 3}, w.sp[2].pos = {56.6f, 1}, laufe(50, {.5f, 0}, true), zeige("w1-saeule");
    laufe(26, {1, .5f}, true), zeige("w1-gleiten");
    laufe(12, {}, false);
    while (!w.nass[0] && w.takt < 100000 && w.sp[0].z == SZ::Luft) laufe(1, {}, false);
    stelle({86.4f, 1}), w.sp[0].pos = {84.6f, 1.5f};
    for (int t = 0; t < 60 && !w.nass[0]; t++) laufe(1, {}, false);
    laufe(8, {}, false), zeige("w1-fall");
    laufe(16, {}, false), zeige("w1-flitz");
    laufe(12, {}, false), zeige("w1-flitz-hoch");
    laufe(18, {}, false), zeige("w1-wurf");
    stelle({126, 2}), laufe(30, {}, false), zeige("w1-inseln");
    laufe(1, {}, false);
    for (int t = 0; t < 400 && w.boeBei({120, 0}) == 0; t++) laufe(1, {}, false);
    w.sp[0].pos = {118, 1}, laufe(40, {}, false), zeige("w1-boe");
    w.sp[0].gold = w.sp[1].gold = w.sp[2].gold = 1;
    stelle({183, 4}), laufe(20, {}, false), zeige("w1-waage-leer");
    for (int g = 0; g < 3; g++) w.sp[size_t(g)].pos = w.waOrt(0, g);
    laufe(100, {}, false), zeige("w1-waage-kippt");
    w.waage.kipp = 0, w.waage.schwung = 2, w.waage.bereit = true, laufe(2, {}, false), zeige("w1-waage-schwung");
    w.zwei[0].offen = true, w.zwei[0].t = 0, laufe(70, {}, false), zeige("w1-waage-offen");
    stelle({45, 1}), w.kampfZahl = 0, rechne(w, 260), zeige("w1-kampf");
    for (size_t k = 0; k < p.kampf.size(); k++)
        if (std::any_of(p.kampf[k].wellen.begin(), p.kampf[k].wellen.end(), [](auto& q) { return q[size_t(Art::Spinne)] > 0; })) {
            stelle(p.kampf[k].f.mitte()), w.kampfZahl = int(k), rechne(w, 300);
            for (int i = 0; i < 3; i++) w.sp[size_t(i)].leben = 99;
            bool liegt = false, sinkt = false, fest = false;
            for (int t = 0; t < 3000 && !(liegt && sinkt && fest); t++) {
                laufe(1, {}, false);
                for (int i = 0; i < 3; i++) w.sp[size_t(i)].leben = 9;
                for (auto& g : w.ge) {
                    if (!g.lebt || g.art != Art::Spinne) continue;
                    if (!sinkt && g.zahl == 1 && g.frist == 40) sinkt = true, zeige("w1-spinne-sinkt");
                    if (!liegt && g.zahl == 2 && g.frist == 40) liegt = true, zeige("w1-spinne-liegt");
                }
                for (int i = 0; i < 3; i++)
                    if (!fest && w.sp[size_t(i)].fest > 30) fest = true, zeige("w1-eingewickelt");
            }
            break;
        }
    stelle({233, 5}), w.sp[0].pos = w.sp[1].pos = w.sp[2].pos = {219, 2}, laufe(20, {}, false), zeige("w1-ende");
    return 0;
}
#ifdef PRUEFSTAND
// docs/TESTUMGEBUNG.md: --kabine und --zeugnis, dazu ein Minispiel wie bei --film
static int pruefstandStart(bool kabine, const std::string& name) {
    std::string nr = name;
    size_t zweites = 0;
    const bool boss = nr.back() == 'x';  // 1-5x: der Boss dort
    if (boss) nr.pop_back();
    if (nr.back() == 'b' || nr.back() == 'c') zweites = size_t(nr.back() - 'a'), nr.pop_back();
    if (!alleLevel.count(nr)) return printf("Level %s gibt es nicht\n", nr.c_str()), 2;
    waehle(nr);
    size_t k = plan.kampf.size();
    for (size_t q = 0, n = 0; q < plan.kampf.size(); q++)
        if ((boss ? plan.kampf[q].boss != BA::Keiner : plan.kampf[q].spiel != SA::Keins) && n++ == zweites) k = q;
    if (k == plan.kampf.size()) return printf("%s: hier gibt es kein Minispiel\n", name.c_str()), 2;
    return kabine ? pruefKabine(werte, plan, int(k), name, PF_AUSGABE) : pruefZeugnis(werte, plan, int(k), name, PF_AUSGABE);
}
#endif
// Ein Minispiel, wie es am Fernseher aussieht: Tafel, dann alle paar Sekunden ein Bild. Aufruf --film 1-4 (oder 6-1b für das zweite im Level)
static int filmBilder(std::string nr) {
    Einstellung e;
    static Welt w;
    size_t zweites = 0;
    if (nr.back() == 'b' || nr.back() == 'c') zweites = size_t(nr.back() - 'a'), nr.pop_back();
    waehle(nr);
    size_t k = 0;
    for (size_t q = 0, n = 0; q < plan.kampf.size(); q++)
        if (plan.kampf[q].spiel != SA::Keins && n++ == zweites) k = q;
    const char *wieviele = getenv("SPIELER"), *wieSchwer = getenv("STUFE"), *zeiten = getenv("WANN");  // sonst zwei Spieler auf Mittel
    const int n4 = std::clamp(wieviele ? atoi(wieviele) : 2, 1, 4);
    std::array<int, 4> wer{-1, -1, -1, -1}, artig{-1, -1, -1, -1};
    for (int i = 0; i < n4; i++) wer[size_t(i)] = i, artig[size_t(i)] = 0, viewArt[i] = 1;
    w.starteLevel(werte, plan, Stufe(std::clamp(wieSchwer ? atoi(wieSchwer) : 1, 0, 3)), wer, 11);
    richte(w, artig);
    for (auto& p : w.sp) p.gelernt = p.aktiv;
    w.nurSpielen(int(k), true);
    std::string kurz = nr + (zweites == 2 ? "c" : zweites ? "b" : "") + (n4 == 2 ? "" : "-" + std::to_string(n4) + "p");
    std::vector<int> wanns{60, 180, 240, 480, 780, 1200, 1500, 2100, 2700, 3600};
    if (zeiten) {
        wanns.clear();
        for (std::stringstream ss(zeiten); ss.good();)
            if (int v; ss >> v) wanns.push_back(v);
            else break;
    }
    auto zeige = [&](const std::string& n) { zweimal(("film-" + kurz + "-" + n).c_str(), [&] { viewZeichne(w, e, true); if (const int nrT = tafelNr(w); nrT && n == "tafel") viewTafel(w, nrT, 2); }); };
    const int faul = getenv("FAUL") ? atoi(getenv("FAUL")) : 1 << 30;  // ab diesem Takt drückt keiner mehr etwas
    int im = 0;
    for (int t = 0; t < 60 * 240 && !w.gewonnen && w.kampfZahl <= int(k); t++) {
        std::array<Eingabe, 4> ein{};
        for (int i = 0; i < n4; i++) if (im < faul) ein[size_t(i)] = computerspieler(w, i, .7f);
        if (w.wahlZeit)
            for (auto& u : ein) u.ok = t % 20 < 3;
        w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
        if (w.kampf != int(k)) continue;
        if (im == 1) zeige("tafel");
        for (int wann : wanns)
            if (im == wann) zeige((wann < 1000 ? "0" : "") + std::string(wann < 100 ? "0" : "") + std::to_string(wann));
        im++;
    }
    return 0;
}
// So kommen sie: Sperre, Staub am Rand, Einlaufen und Weiter-Pfeil im Level, Countdown und letzter Schub im Wellenmodus. Aufruf --ansturm 4-1 oder 4-1.2 (dritter Platz), A.4
static int ansturmBilder(std::string nr) {
    Einstellung e;
    static Welt w;
    int platz = -1;
    if (const size_t d = nr.find('.'); d != std::string::npos) platz = atoi(nr.c_str() + d + 1), nr = nr.substr(0, d);
    waehle(nr);
    const char *wieviele = getenv("SPIELER"), *wieSchwer = getenv("STUFE");
    const int n4 = std::clamp(wieviele ? atoi(wieviele) : 2, 1, 4);
    std::array<int, 4> wer{-1, -1, -1, -1}, artig{-1, -1, -1, -1};
    for (int i = 0; i < n4; i++) wer[size_t(i)] = i, artig[size_t(i)] = 0, viewArt[i] = 1;
    w.starteLevel(werte, plan, Stufe(std::clamp(wieSchwer ? atoi(wieSchwer) : 1, 0, 3)), wer, 11);
    richte(w, artig);
    for (auto& p : w.sp) p.gelernt = p.aktiv;
    for (auto& p : w.sp) p.computer = p.aktiv;
    if (platz > 0 && plan.arena) w.arenaAb(platz);
    std::map<std::string, int> war;
    std::string merk;
    int warten = -1;
    const std::string kurz = "ansturm-" + nr + (platz > 0 ? "." + std::to_string(platz) : "") + "-" + std::to_string(n4) + "p-";
    auto bald = [&](const std::string& n, int takte) {
        if (warten < 0 && !war[n]) war[n] = 1, merk = n, warten = takte;
    };
    for (int t = 0; t < 60 * 300 && !w.gewonnen && war.size() < 9; t++) {
        std::array<Eingabe, 4> ein{};
        for (int i = 0; i < n4; i++) ein[size_t(i)] = computerspieler(w, i, .8f);
        if (w.wahlZeit)
            for (auto& u : ein) u.ok = t % 20 < 3;
        for (auto& p : w.sp)
            if (p.aktiv && p.leben > 0) p.leben = p.maxLeben;
        w.tick(ein), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
        const bool hier = plan.arena || (w.kampf >= 0 && (platz < 0 ? w.sperrt() : w.kampf == platz)) || w.sperreAuf;
        for (auto& q : w.ereignisse) {
            if (q.art == EA::Countdown && (q.wert == 5 || q.wert == 2 || !q.wert)) bald(q.wert == 5 ? "zahl5" : q.wert ? "zahl2" : "los", 14);
            if (!hier) continue;
            if (q.art == EA::SperreZu) bald("zu", 34);
            if (q.art == EA::SchubWarnt) bald(q.wert > 0 ? "letzter-staub" : "staub", 38);
            if (q.art == EA::SperreAuf && war.contains("zu")) bald("auf", 9), war["weiter"] = 0;
        }
        for (auto& g : w.ge)
            if (hier && g.lebt && g.kommt > g.dauer / 2 && g.kommt < g.dauer - 4) {
                if (war.contains("letzter-staub")) bald("letzter", 24);
                else bald("herein", 14);
            }
        if (war.contains("weiter") && w.kampf < 0) bald("weiter", 45);
        if (warten >= 0 && !warten--) zweimal((kurz + merk).c_str(), [&] { viewZeichne(w, e, true); }), printf("%s%s: Takt %d, %d Dreiecke, %d Aufrufe, %d Lücken\n", kurz.c_str(), merk.c_str(), t, viewDreiecke, viewAufrufe, int(w.luecken.size()));
    }
    return 0;
}
// Spielt eine Aufnahme nach und wertet sie aus, bei einem Ordner die Übersicht. WANN="600 1200" zeichnet dazu diese Takte, ALTER="Runa=6,Pimm=10" schreibt
// das Alter dazu. Ohne Fenster kann das auch test_aufnahme
static int abspielen(const std::string& datei) {
    const char* alter = getenv("ALTER");
    if (DirectoryExists(datei.c_str())) return fputs(aufnahme::uebersicht(datei, [](const std::string& nr) { return alleLevel.at(nr); }, alter ? alter : "").c_str(), stdout) < 0;
    const std::string t = liesDatei(datei);
    std::vector<int> wanns;
    if (const char* zeiten = getenv("WANN")) {
        std::stringstream ss(zeiten);
        for (int v; ss >> v;) wanns.push_back(v);
    }
    Einstellung e;
    for (int& q : viewArt) q = 1;
    bool gebaut = false;
    const auto r = aufnahme::spiele(t, werte, [](const std::string& nr) { return alleLevel.at(nr); }, [&](Welt& w, int takt) {
        if (wanns.empty()) return;
        if (!gebaut) plan = w.plan, viewBuehne(&plan), viewEreignisse(w), viewKamera(w, true), gebaut = true;
        viewEreignisse(w), viewTakt(w), viewKamera(w, false);
        if (std::find(wanns.begin(), wanns.end(), takt) == wanns.end()) return;
        const std::string name = TextFormat("abspiel-%05d", takt);
        zweimal(name.c_str(), [&] { viewZeichne(w, e, true); });
    }, true, alter ? alter : "");
    fputs(r.bericht.c_str(), stdout);
    return !r.lesbar || !r.gleich;
}
static int smileyBilder() {
    waehle("4-1");
    static Welt w;
    w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 2, 3}, 5);
    for (int& q : viewArt) q = 1;
    w.nurSpielen(2);
    rechne(w, 200);
    viewKamera(w, true);
    SmileyBild b;
    b.art = int(SA::Kugel), b.dabei = {true}, b.held = {0, 1, 2, 3};
    const auto zeige = [&](const char* n, float zeit) { zweimal(n, [&] { viewSmiley(b, {}, zeit); }); };
    const auto geh = [&](std::array<V2, 4> hin, int takte) {
        for (int t = 0; t < takte; t++) {
            std::array<V2, 4> weg{};
            for (size_t i = 0; i < 4; i++)
                if (laenge(hin[i] - b.ort[i]) > .2f) weg[i] = norm(hin[i] - b.ort[i]);
            smileyTakt(b, weg, {}, 1 / 60.f);
        }
    };
    b.uebrig = .9f, zeige("smiley-1-anfang", .8f);
    geh({smKreis(0)}, 200), b.uebrig = .6f, zeige("smiley-1-fertig", 3.1f);
    b = {}, b.dabei = {true, true, true, true}, b.held = {0, 1, 2, 3}, b.art = int(SA::Hof), zeige("smiley-4-anfang", .5f);
    geh({smKreis(0) + V2{-.6f, 0}, smKreis(0) + V2{.7f, .4f}, smKreis(2), V2{0, 4}}, 68), b.uebrig = .5f, zeige("smiley-4-mitte", 4);
    geh({smKreis(0) + V2{-.6f, 0}, smKreis(0) + V2{.7f, .4f}, smKreis(2), smKreis(1)}, 200), zeige("smiley-4-fertig", 5);
    return 0;
}
// Die drei Wege der Arena: Karten, Zahlen und alles, was jede dritte Stufe sichtbar macht
static int wegeBilder() {
    Einstellung e;
    static Welt w;
    auto zeige = [&](const std::string& n, bool pause = false) {
        viewKamera(w, true);
        zweimal(n.c_str(), [&] { viewZeichne(w, e, true); if (pause) viewPause(w, false, false, true, 0, 1); });
        printf("%s: %d Dreiecke, %d Aufrufe\n", n.c_str(), viewDreiecke, viewAufrufe);
    };
    waehle("A");
    viewBuehne(&plan);
    for (int i = 0; i < 4; i++) viewArt[i] = 1;
    const std::array<std::array<int, 3>, 4> WEG[3] = {{{{0, 0, 0}, {1, 0, 0}, {0, 0, 0}, {0, 1, 0}}}, {{{2, 1, 1}, {1, 2, 0}, {5, 0, 0}, {0, 2, 3}}}, {{{12, 5, 3}, {11, 8, 2}, {8, 11, 5}, {4, 9, 11}}}};
    for (int s = 0; s < 3; s++)
        for (int fertig = 0; fertig < (s == 1 ? 2 : 1); fertig++) {
            w.starteLevel(werte, plan, Stufe::Mittel, {s == 1 ? 4 : 0, 1, 2, 3}, 5);
            for (int t = 0; t < 900 && w.kampf < 0; t++) {
                for (int i = 0; i < 4; i++) w.sp[size_t(i)].pos = plan.kampf[0].f.mitte() + V2{-3.f + 2 * i, 1};
                w.tick({});
            }
            for (int i = 0; i < 4; i++) w.sp[size_t(i)].pfad = WEG[s][size_t(i)], w.sp[size_t(i)].wahl = i % 3;
            if (s == 2) w.welle = int(w.wellen().size()) - 1;
            for (int t = 0; t < 400 && !w.wahlZeit; t++) {  // keiner mehr da: Die Welle ist geschafft
                w.keinerKommt();
                for (auto& g : w.ge) g.lebt = false;
                w.tick({}), viewEreignisse(w), viewTakt(w);
            }
            for (int t = 0; t < 70; t++) {
                std::array<Eingabe, 4> in{};
                in[1].kreuz = t == 20 ? 2 : -1, in[2].kreuz = s && t == 20 ? 2 : -1, in[3].kreuz = t == 20 || t == 30 ? 2 : -1;
                if (fertig) in[0].ok = t == 50, in[3].ok = t == 55;
                w.tick(in), viewEreignisse(w), viewTakt(w);
            }
            zeige("wege-karten-" + std::to_string(s) + (fertig ? "b" : ""));
        }
    struct Szene { const char* name; std::array<int, 4> held; std::array<int, 3> weg; bool x, laden; };
    for (const Szene& z : {Szene{"schlag", {0, 1, 2, 3}, {12, 0, 0}, false, false}, {"laden", {0, 1, 2, 4}, {12, 0, 0}, false, true}, {"spezial", {0, 1, 2, 3}, {0, 12, 0}, true, false}, {"huelle", {0, 1, 2, 4}, {0, 0, 12}, false, false}, {"klapper", {4, 0, 3, 1}, {12, 12, 0}, false, false}}) {
        w.starteLevel(werte, plan, Stufe::Mittel, z.held, 5);
        const V2 m = plan.kampf[0].f.mitte();
        for (int t = 0; t < 900 && (w.kampf < 0 || w.wellenPause > 0); t++) {
            for (int i = 0; i < 4; i++) w.sp[size_t(i)].pos = m + V2{-6.f + 4 * i, 1.5f};
            w.tick({});
        }
        w.keinerKommt();
        for (auto& g : w.ge) g.lebt = false;
        for (int i = 0; i < 4; i++) {
            w.pfadSetzen(i, z.weg), w.sp[size_t(i)].energie = 100;
            for (int n = 0; n < 3; n++)
                if (const int g = w.erzeuge(n == 2 ? Art::Krieger : Art::Knochling, m + V2{-6.f + 4 * i + (n - 1) * 1.1f, -.6f - .5f * (n == 1)}); g >= 0) w.ge[size_t(g)].z = GZ::Laeuft, w.ge[size_t(g)].leben = w.ge[size_t(g)].maxLeben = 90;
        }
        viewEreignisse(w), viewKamera(w, true);
        for (int t = 0; t < 200; t++) {
            std::array<Eingabe, 4> in{};
            for (int i = 0; i < 4; i++) {
                auto& p = w.sp[size_t(i)];
                if (p.z != SZ::Kegeln) p.pos = m + V2{-6.f + 4 * i, 1.f}, p.blick = {0, -1};
                if (z.weg[2] == 0) p.leben = p.maxLeben, p.schutz = 2;
                in[size_t(i)].angriff = z.laden ? t < w.ladezeit(i) + 10 : !z.x && t % 12 < 3, in[size_t(i)].spezial = z.x && (t == 0 || t == 100);
            }
            w.tick(in), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
            for (int wann : {20, 34, 48, 62, 78, 94, 120, 150})
                if (t == wann) zeige(std::string("wege-") + z.name + "-" + std::to_string(wann));
        }
        if (z.x) zeige("wege-pause", true), zeige("wege-pause", true);
    }
    // Runas Waffen nach dem Doppelsprung
    for (int wahl = 0; wahl < 3; wahl++) {
        w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, -1, -1}, 5);
        const V2 m = plan.kampf[0].f.mitte();
        for (int t = 0; t < 900 && (w.kampf < 0 || w.wellenPause > 0); t++) w.sp[0].pos = m, w.sp[1].pos = m + V2{-7, 3}, w.tick({});
        w.keinerKommt();
        for (auto& g : w.ge) g.lebt = false;
        w.sp[0].wahl = wahl, w.sp[0].blick = {0, 1};
        for (int n = 0; n < 7; n++)
            if (const int g = w.erzeuge(n == 3 ? Art::Krieger : n % 2 ? Art::Kobold : Art::Knochling, m + V2{sinf(n * .9f), cosf(n * .9f)} * (1.3f + .3f * (n % 3))); g >= 0) w.ge[size_t(g)].z = GZ::Betaeubt, w.ge[size_t(g)].dauer = 300, w.ge[size_t(g)].leben = w.ge[size_t(g)].maxLeben = 90;
        viewEreignisse(w), viewKamera(w, true);
        for (int t = 0, seit = -1; t < 140 && seit < 60; t++) {
            std::array<Eingabe, 4> in{};
            in[0].hoch = t < 14 || (t >= 20 && t < 34), in[0].angriff = t >= 36 && t < 39;
            w.tick(in);
            for (auto& q : w.ereignisse) if (q.art == EA::Sturzhieb) seit = 0;
            viewEreignisse(w), viewTakt(w), viewKamera(w, false);
            if (seit >= 0) {
                for (int wann : {3, 12, 24, 44}) if (seit == wann) zeige("wege-sturz" + std::to_string(wahl) + "-" + std::to_string(wann));
                seit++;
            } else if (t == 42) zeige("wege-sturz" + std::to_string(wahl) + "-0");
        }
    }
    return 0;
}
// Tamos drei Totems: klein nebeneinander, dann jedes in groß, dazu der Wechsel mitten im Kampf
static int totemBilder() {
    Einstellung e;
    static Welt w;
    auto zeige = [&](const std::string& n) {
        viewKamera(w, true);
        zweimal(n.c_str(), [&] { viewZeichne(w, e, true); });
        printf("%s: %d Dreiecke, %d Aufrufe\n", n.c_str(), viewDreiecke, viewAufrufe);
    };
    waehle("1-1");
    viewBuehne(&plan);
    for (int i = 0; i < 4; i++) viewArt[i] = 1;
    for (int s = 0; s < 4; s++) {
        w.starteLevel(werte, plan, Stufe::Mittel, {3, 0, 1, 2}, 5);
        const V2 m = plan.kampf[0].f.mitte(), ORT[4] = {{0, 1.6f}, {-2.4f, .4f}, {2.4f, .6f}, {.4f, 3.4f}};
        for (int t = 0; t < 900 && (w.kampf < 0 || w.wellenPause > 0); t++) {
            for (int i = 0; i < 4; i++) w.sp[size_t(i)].pos = m + ORT[i];
            w.tick({});
        }
        w.keinerKommt();
        for (auto& g : w.ge) g.lebt = false;
        for (int n = 0; n < 6; n++)
            if (const int g = w.erzeuge(n == 2 ? Art::Krieger : Art::Knochling, m + V2{-4.f + 1.6f * n, -2.4f - .7f * (n % 2)}); g >= 0) w.ge[size_t(g)].leben = w.ge[size_t(g)].maxLeben = 400;
        for (auto& p : w.sp) p.leben = p.maxLeben / 2, p.energie = 100;
        w.sp[0].wahl = s < 3 ? s : 0;
        viewEreignisse(w), viewKamera(w, true);
        for (int t = 0; t < 190; t++) {
            std::array<Eingabe, 4> in{};
            for (int i = 0; i < 4; i++) {
                auto& p = w.sp[size_t(i)];
                p.pos = m + ORT[i], p.schutz = 9;
                in[size_t(i)].angriff = i ? t % 40 < 3 && s < 3 : s < 3 ? t % 34 < 3 && t > 70 : t % 30 < 3;
            }
            if (s < 3) in[0].spezial = t < 3;
            else in[0].kreuz = t == 60 || t == 130 ? 2 : -1;
            w.tick(in), viewEreignisse(w), viewTakt(w), viewKamera(w, false);
            for (int wann : {24, 68, 84, 110, 138, 170})
                if (t == wann) zeige(std::string("totem-") + (s == 0 ? "donner-" : s == 1 ? "herz-" : s == 2 ? "kraft-" : "wechsel-") + std::to_string(wann));
        }
    }
    return 0;
}
static int spielBilder() {
    {
        stand::Stand s;
        for (auto& q : karte.stationen)
            if (q.nummer < "7-3") s.merke(q.nummer, {true, q.ort.x > 0, q.nummer[2] % 2 == 0}, q.nummer < "2-3" ? 2 : q.nummer < "4-1" ? 1 : 0);
        s.merke("1-1", {true, true, true}, 3), s.merke("1-2", {true, true, false}, 3);
        s.arenaMerke(0, 31), s.arenaMerke(1, 24), s.arenaMerke(2, 7);
        for (auto& m : miniSpiele())
            if (m.level < "5-1") {
                const int g = int(m.art) % 3;
                s.sterneMerke(wertStamm(m.art), g, 1 + g), s.best[wertName(m.art)][size_t(g)] = wertRegel(m.art).art == WA::Zeit ? 3000 + g * 700 : 30 + g * 9;
            }
        for (int k = 0; k < 5; k++) {
            auto b = erfolge(miniSpiele(), s, k == 4 ? 0 : k);
            b.oben = k == 4 ? int(b.zeilen.size()) - ERFOLG_ZEILEN : 0;
            zweimal(("spiele-7-erfolge-" + std::to_string(k)).c_str(), [&] { viewErfolge(b, 1.f); });
        }
    }
    for (auto& m : miniSpiele()) {
        waehle(m.level);
        Welt w;
        w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 2, 3}, 9);
        w.nurSpielen(m.platz);
        const int wann = m.art == SA::Dorfnot ? 560 : m.art == SA::Pst ? 620 : m.art == SA::Gluehkinder ? 700 : m.art == SA::Buddeln ? 520 : m.art == SA::Zaehne ? 420 : m.art == SA::Sumo ? 1300 : m.art == SA::Laterne ? 900 : m.art == SA::Froschmaul ? 700 : m.art == SA::Kegeln ? 200 : m.art == SA::Sphinx ? 330 : m.art == SA::Fussball ? 700 : m.art == SA::Wuermchen ? 900 : m.art == SA::Tennis ? 500 : m.art == SA::Scheibe ? 230 : m.art == SA::Krake ? 620 : m.art == SA::Hof ? 1400 : m.art == SA::Geschwader ? 260 : m.art == SA::Mauer ? 330 : m.art == SA::Frost ? 1050 : m.art == SA::Feuerwerk ? 900 : m.art == SA::Zugleich ? 500 : m.art == SA::Drachenflug ? 700 : 800;
        viewKamera(w, true);
        while (w.spielTakte < wann && !w.gewonnen) rechne(w, 1, .7f);
        auto passt = [&] {
            if (m.art == SA::Sphinx) return w.sphinx.offen == 30;
            if (m.art == SA::Sumo) return laenge(w.sumo.kipp) > .25f && std::count_if(w.ge.begin(), w.ge.end(), [](auto& g) { return g.lebt && g.art == Art::Kroete; }) > 2;
            if (m.art == SA::Laterne) return w.nb.wer >= 0 && std::count_if(w.ge.begin(), w.ge.end(), [](auto& g) { return g.lebt && g.art == Art::Nebelgeist && nebelFest(g); }) > 1;
            if (m.art == SA::Froschmaul) return std::count_if(w.frosch.z.begin(), w.frosch.z.end(), [](auto& q) { return q.z == 1 || q.z == 2; }) > 1;
            if (m.art != SA::Kegeln) return true;
            return std::count_if(w.bahn.m.begin(), w.bahn.m.end(), [](auto& q) { return q.z == KM_STEHT; }) > 5 && std::any_of(w.bahn.m.begin(), w.bahn.m.end(), [](auto& q) { return q.z == KM_DREHT; });
        };
        for (int k = 0; k < 3000 && !passt() && !w.gewonnen; k++) rechne(w, 1, .7f);
        zweimal(std::string(TextFormat("spiel-%02d", int(m.art))).c_str(), [&] { viewZeichne(w, {}, false); });
    }
    std::vector<SpielFeld> f;
    for (auto& m : miniSpiele()) {
        const int g = int(m.art), hat = m.level < "1-5" ? 1 + g % 3 : 0;
        f.push_back({g, m.level < "2-4" || m.level[0] == 'S', m.level, {hat ? 3000 + 70 * g : 0, 0, 0, 0}, {hat, 0, 0, 0}});
    }
    zweimal("spiele-1-auswahl", [&] { viewSpiele(f, 5, 1.f); });
    zweimal("spiele-2-zu", [&] { viewSpiele(f, 13, 2.f); });
    zweimal("spiele-3-stufen", [&] { viewSpielStufen({int(SA::Scheibe), true, "", {112, 84, 0, 0}, {3, 1, 0, 0}}, Stufe::Mittel, 1.f); });
    zweimal("spiele-3-stufen2", [&] { viewSpielStufen({int(SA::Schlitten), true, "", {46, 0, 0, 0}, {2, 0, 0, 0}}, Stufe::Hardcore, 1.f); });
    zweimal("spiele-3-stufen3", [&] { viewSpielStufen({int(SA::Mauer), true, "", {4600, 5000, 0, 0}, {2, 3, 0, 0}}, Stufe::Leicht, 1.f); });
    waehle("1-1");
    Welt w;
    w.starteLevel(werte, plan, Stufe::Leicht, {0, 1, 2, 3}, 9);
    for (auto& m : miniSpiele())
        if (m.level == "1-1") w.nurSpielen(m.platz, true);
    for (int t = 0; t < 60 * 200 && !w.gewonnen; t++) rechne(w, 1, .9f);
    rechne(w, 60);
    zweimal("spiele-4-neu", [&] { viewSpielErgebnis(w, {}, 3, int(SA::Fussball), w.wertung.punkte, true), viewNeuesKleid(9, 4); });
    zweimal("spiele-5-ergebnis", [&] { viewSpielErgebnis(w, {}, 3, int(SA::Fussball), w.wertung.punkte + 4, false); });
    std::array<Platz, 4> p;
    for (int i = 0; i < 4; i++) p[size_t(i)] = {true, i == 0, i == 3, i};
    zweimal("spiele-6-menue", [&] { viewMenue(p, Stufe::Hardcore, "Abenteuer: Die Wiese", 1, {true, true, true, false}, {}, 1.f); });
    zweimal("spiele-7-nur-erster", [&] { viewMenue(p, Stufe::Leicht, "Abenteuer: Die Wiese", 0, {true, true, true, false}, {}, 1.f), viewNurErster(1); });
    return !w.gewonnen;
}
// Jedes Minispiel aus dem Menü mitten im Spiel, mit Uhr, Zähler und Sternen. teil: jedes dritte ab hier
static int wertBilder(int teil) {
    const char* wie = getenv("STUFE");  // 0 bis 3
    const Stufe st = Stufe(wie ? std::clamp(atoi(wie), 0, 3) : 1);
    int nr = 0;
    for (auto& m : miniSpiele()) {
        if (nr++ % 3 != teil) continue;
        waehle(m.level);
        plan.laenger(m.platz, int(st)), viewBuehne(&plan);
        Welt w;
        std::array<int, 4> h{0, 1, 2, 3};
        for (int i = 2 + int(m.art) % 3; i < 4; i++) h[size_t(i)] = -1;
        w.starteLevel(werte, plan, st, h, 9);
        w.nurSpielen(m.platz, true);
        viewKamera(w, true);
        for (int t = 0; w.spielTakte < 20 * TAKT && !w.gewonnen; t++) rechne(w, 1, .7f);
        for (int t = 0; t < 8 * TAKT && !w.gewonnen && w.wertung.k.empty(); t++) rechne(w, 1, .7f);  // möglichst mit Kristall im Bild
        zweimal(std::string(TextFormat("wert-%02d", int(m.art))).c_str(), [&] { viewZeichne(w, {}, true); });
        for (int t = 0; t < 240 * TAKT && !w.gewonnen; t++) {
            rechne(w, 1, .7f);
            if (w.wertung.rest == 7 * TAKT) zweimal(std::string(TextFormat("wert-%02d-knapp", int(m.art))).c_str(), [&] { viewZeichne(w, {}, true); });
        }
        rechne(w, 40);
        zweimal(std::string(TextFormat("wert-%02d-schluss", int(m.art))).c_str(), [&] { viewZeichne(w, {}, true); });
        zweimal(std::string(TextFormat("wert-%02d-ergebnis", int(m.art))).c_str(), [&] { viewSpielErgebnis(w, {}, 3, int(m.art), w.wert(), true); });
    }
    return 0;
}
static int arenaPlatzVon(const LevelPlan& p, int karten) {  // so viele Karten sind geschafft: Auf welchem Platz geht es weiter? Ein Spaß-Level davor kommt noch einmal
    const int alle = int(std::count_if(p.kampf.begin(), p.kampf.end(), [](auto& k) { return k.spiel == SA::Keins; }));
    int n = 0, k = 0;
    while (n < karten % alle) n += p.kampf[size_t(k++)].spiel == SA::Keins;
    return k + karten / alle * int(p.kampf.size());
}
// Die Arena: Teil 1 Wellen und Auswahl, Teil 5 Spaß-Level und Klunkerkönig, Teil 2 Kettenkarl und Hammerhans, Teil 3 Bumerang-Bert und Goldritter
// Jeder Boss von Anfang bis Ende, dabei jeder Hinweis genau einmal und die Tafeln. nur: Nummer des Bosses
static int bossBilder(int nur) {
    for (auto& [nummer, l] : alleLevel) {
        const bool arena = nummer == "A";
        for (size_t platz = 0; platz < l.kampf.size(); platz++) {
            if (arena && l.kampf[platz].arena.empty()) continue;
            const int art = int(arena ? l.kampf[platz].arena.back().boss : l.kampf[platz].boss);
            if (!art || (nur && art != nur) || (arena && art < int(BA::Kettenkarl))) continue;
            waehle(nummer);
            if (arena) {  // nur die letzte Welle, die mit dem Meister
                auto& k = plan.kampf[platz];
                k.wellen = {k.wellen.back()}, k.arena = {k.arena.back()};
            }
            viewBuehne(&plan);
            Welt w;
            w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 2, -1}, 7);
            if (arena) w.arenaAb(int(platz));
            else w.kampfZahl = int(platz);
            for (int i = 0; i < 3; i++) w.sp[size_t(i)].pos = plan.kampf[platz].f.mitte() + V2{-3.f + 2 * i, 4};
            viewKamera(w, true);
            std::set<std::string> da;
            std::set<int> tafeln;
            int nr = 0, wart = 0, sprung = 0, antwortBis = -1, antwortArt = 0;
            std::array<int, 2> antworten{};
            viewArt[0] = viewArt[2] = 1, viewArt[1] = 2;
            for (int t = 0; t < 60 * 240 && w.boss.z != BZ::Befreit; t++) {
                for (auto& p : w.sp) p.leben = std::max(p.leben, p.maxLeben), p.computer = false;
                if (t == 60 * 70 && !w.boss.phase) w.bossTest();
                rechne(w, 1, .5f);
                if (w.kampf < 0) continue;
                const std::string n = "b" + std::to_string(art) + "-";
                if (const int k = tafelNr(w); k && w.boss.z != BZ::Auftritt && tafeln.insert(k).second) zweimal((n + "tafel" + std::to_string(k)).c_str(), [&] { viewRuhig = true, viewZeichne(w, {}, true), viewRuhig = false, viewTafel(w, k, 2); });
                const std::string rat = viewRatNun(w);
                wart = rat.empty() || da.count(rat) ? 0 : wart + 1;
                if (wart == 14) da.insert(rat), printf("%s%02d: %s\n", n.c_str(), nr, rat.c_str()), zweimal((n + TextFormat("%02d", nr++)).c_str(), [&] { viewZeichne(w, {}, true); });
                if (const int a = std::exchange(viewAntwort, 0)) antwortBis = t + 8, antwortArt = a;
                if (t == antwortBis && ++antworten[size_t(antwortArt & 1)] <= 5) zweimal((n + (antwortArt & 1 ? "ja" : "nein") + std::to_string(antworten[size_t(antwortArt & 1)])).c_str(), [&] { viewZeichne(w, {}, true); });
                if (viewSpringt && w.takt % 9 == 0 && sprung < 3 && ++sprung) zweimal((n + "sprung" + std::to_string(sprung)).c_str(), [&] { viewZeichne(w, {}, true); });
                if (w.tauLaeuft() && w.tau.runde == 2 && w.tau.t == 30) zweimal((n + (w.tau.z == TZ::Stemmt ? "tau1" : "tau2")).c_str(), [&] { viewZeichne(w, {}, true); });
                if (w.tauLaeuft() && w.tau.z == TZ::Da && w.tau.t == 16) zweimal((n + "tau0").c_str(), [&] { viewZeichne(w, {}, true); });
            }
            printf("Boss %d fertig: %d Hinweise, Takt %d\n", art, nr, w.takt);
        }
    }
    return 0;
}
// Bosse mit Ziel: jeder Abschnitt einmal zu zweit und zu viert. z<Boss>-<Spieler>-<Runde>-<was>. Dazu ein Lauf, in dem niemand etwas tut
static int zielBilder(int nur) {
    for (auto& [nummer, l] : alleLevel)
        for (size_t platz = 0; platz < l.kampf.size(); platz++) {
            BA art = l.kampf[platz].boss;
            int welle = -1;  // in der Arena kommt er mit einer Welle
            for (size_t k = 0; k < l.kampf[platz].arena.size(); k++)
                if (const BA a = l.kampf[platz].arena[k].boss; l.arena && zielPlan(a, ZM::Leicht) && (!nur || int(a) == nur)) art = a, welle = int(k);
            const bool eigen = art == BA::Ruediger || art == BA::Knarz || art == BA::Grossmaul || art == BA::Berta || art == BA::Granit;
            if ((!eigen && !zielPlan(art, l.arena ? ZM::Leicht : ZM::Voll)) || (nur && int(art) != nur)) continue;
            for (int n : {2, 4, 0}) {
                if (eigen && !n) continue;
                waehle(nummer);
                static LevelPlan q;
                q = plan;
                if (auto& k = q.kampf[platz]; welle >= 0) k.wellen = {k.wellen[size_t(welle)]}, k.arena = {k.arena[size_t(welle)]};
                viewBuehne(&q);
                Welt w;
                w.starteLevel(werte, q, Stufe::Mittel, n == 4 ? std::array{0, 1, 2, 3} : std::array{0, 2, -1, -1}, 7);
                if (welle >= 0) w.arenaAb(int(platz));
                else w.kampfZahl = int(platz);
                for (int i = 0; i < 4; i++) w.sp[size_t(i)].pos = plan.kampf[platz].f.mitte() + V2{-3.f + 2 * i, 4};
                viewKamera(w, true), viewArt[0] = 1, viewArt[1] = 2;
                std::set<std::string> da;
                int offen = 0, seitPrall = 99, seitHieb = 99, seitStueck = 99;
                for (int t = 0; t < TAKT * (n ? 300 : 60) && w.boss.z != BZ::Befreit; t++) {
                    for (auto& p : w.sp) p.leben = std::max(p.leben, p.maxLeben), p.schutz = std::max(p.schutz, n ? 0 : 9), p.computer = false;
                    if (n) rechne(w, 1, .5f);
                    else {
                        std::array<Eingabe, 4> e;
                        e[0].angriff = t % 20 < 4, e[0].weg = w.kampf >= 0 && w.boss.teil[0] >= 0 ? norm(w.ge[size_t(w.boss.teil[0])].pos - w.sp[0].pos) : V2{};
                        w.tick(e), viewEreignisse(w), viewTakt(w);
                    }
                    if (w.kampf < 0 || w.boss.z == BZ::Auftritt) continue;
                    const auto orte = w.zielOrte();
                    offen = std::any_of(orte.begin(), orte.end(), [](auto& o) { return o.jetzt; }) ? offen + 1 : 0;
                    seitPrall++, seitHieb++, seitStueck++;
                    for (auto& e : w.ereignisse) seitPrall = e.art == EA::PanzerKling ? 0 : seitPrall, seitHieb = e.art == EA::AstHieb ? 0 : seitHieb, seitStueck = e.art == EA::PanzerAb ? 0 : seitStueck;
                    auto mach = [&](const char* was, bool jetzt) {
                        const std::string name = TextFormat("z%d-%d-%d-%s", int(art), n, w.boss.phase + 1, was);
                        if (jetzt && da.insert(name).second) zweimal(name.c_str(), [&] { viewZeichne(w, {}, true); });
                    };
                    if (!n) {
                        mach("text", w.panzerDa() && w.boss.panzer.seit == 27 * TAKT), mach("nein", w.takt > 400 && seitPrall == 4 && viewAntwort & 2), mach("hilfe", w.boss.panzer.hilfe == 25);
                        continue;
                    }
                    if (n == 4 && t > 200 && !da.count("blase")) {  // Hardcore: Links steckt er zum ersten Mal in einer, rechts zum vierten Mal
                        da.insert("blase");
                        Welt x = w;
                        x.stufe = Stufe::Hardcore;
                        for (int i : {1, 2}) x.sp[size_t(i)].z = SZ::Blase, x.sp[size_t(i)].blasen = i == 1 ? 1 : 4, x.sp[size_t(i)].pos = x.sp[0].pos + V2{i == 1 ? -2.6f : 2.6f, .5f};
                        zweimal((std::string("z") + std::to_string(int(art)) + "-4-blase").c_str(), [&] { viewZeichne(x, {}, true); });
                    }
                    mach("panzer", (w.panzerDa() || w.eigenPanzer()) && !offen && w.boss.t > 6), mach("prallt", (w.panzerDa() || w.eigenPanzer()) && seitPrall == 3), mach("aufgabe", offen > 14 && w.takt % 60 == 30 && seitHieb > 24);
                    mach("angriff", w.boss.z == BZ::Angriff && w.boss.t == w.boss.ansage * 3 / 4), mach("hieb", seitHieb == 3), mach("stueck", seitStueck == 10);
                    mach("ko0", w.boss.z == BZ::Wanken && w.boss.t == 12), mach("ko", w.boss.z == BZ::Wanken && w.boss.t == 90), mach("rappelt", w.boss.z == BZ::Rappelt && w.boss.t == 24), mach("wandel", w.boss.z == BZ::Wandel && w.boss.t == 100), mach("tau", w.tauLaeuft() && w.tau.runde == 1 && w.tau.t == 30);
                }
                printf("Ziel %d zu %d: Runde %d, Takt %d\n", int(art), n, w.boss.phase + 1, w.takt);
            }
        }
    return 0;
}
static int arenaBilder(int teil) {
    waehle("A");
    int fehlt = 0;
    auto bild = [](std::string name, auto f) { zweimal(name.c_str(), f); };
    static const int KARTE[7] = {0, 1, 3, 4, 6, 7, 9};  // dazwischen liegen die Spaß-Level
    auto baue = [&](Welt& w, int runde, int welle, uint32_t saat) {  // nur diese eine Welle
        static LevelPlan q;
        q = plan, runde = KARTE[runde];
        auto& k = q.kampf[size_t(runde)];
        k.wellen = {k.wellen[size_t(welle)]}, k.arena = {k.arena[size_t(welle)]};
        viewBuehne(&q);
        w.starteLevel(werte, q, Stufe::Mittel, {0, 1, 2, 3}, saat);
        w.arenaAb(runde);
        viewKamera(w, true);
        for (auto& p : w.sp) p.computer = p.aktiv;
        for (int t = 0; t < 1500 && (w.kampf < 0 || w.wellenPause > 0 || w.wahlZeit > 0); t++) {
            if (w.kampf < 0 && !w.wahlZeit)  // gleich hinein
                for (int i = 0; i < 4; i++) w.sp[size_t(i)].pos = V2{q.kampf[size_t(runde)].f.a.x + 4.f + i % 2, -3.f + 2 * i};
            rechne(w, 1, .6f);
        }
        viewKamera(w, true);
    };
    if (teil == 4) {  // die Großen, jeder in seinen wichtigsten Momenten
        auto ruhig = [](Welt& w, int n) { for (; n > 0; n--) w.tick({}), viewEreignisse(w), viewTakt(w); };  // niemand haut dazwischen
        struct Bild { Art art; int runde; int hilfe; const char* name; float ab[3]; };  // ab: Anteil der Ansage. über 1: Takte danach / 100
        static const Bild B[] = {{Art::Lunte, 1, 0, "bombe", {.0f, .7f, 1.02f}}, {Art::Kipp, 2, 0, "kipp", {.6f, 1.3f, 1.9f}}, {Art::Golem, 3, 0, "golem", {.6f, 1.02f, 1.4f}},
                                 {Art::Troll, 1, 0, "troll", {.6f, 1.02f, 1.5f}}, {Art::Troll, 4, 2, "troll-rund", {.5f, .95f, 1.3f}}, {Art::Magus, 3, 0, "magier", {.5f, 1.04f, 1.4f}}, {Art::Magus, 4, 1, "magier-faecher", {.5f, 1.15f, 1.5f}},
                                 {Art::Schuetz, 2, 0, "schuetze", {.4f, .95f, 1.05f}}, {Art::Schuetz, 5, 2, "schuetze-regen", {.8f, 1.3f, 1.55f}}, {Art::Hexe, 1, 0, "hexe", {.5f, 1.6f, 3.3f}}, {Art::Schatz, 0, 0, "schatz", {.3f, 2.f, 3.f}}};
        for (auto& b : B) {
            Welt x;
            baue(x, b.runde, 0, 5);
            auto stell = [&](V2 m) { for (int k = 0; k < 4; k++) x.sp[size_t(k)].pos = m + V2{-2.2f - float(k % 2) * 1.6f, 2.2f - float(k) * 1.5f}, x.sp[size_t(k)].leben = x.sp[size_t(k)].maxLeben, x.sp[size_t(k)].schutz = 5; };
            auto nur = [&] {
                x.warteschlange.assign(1, Art::Knochling);
                for (auto& g : x.ge)
                    if (g.art < Art::Lunte) g.lebt = g.lebt && b.art == Art::Hexe && g.art == Art::Schleim;
            };
            const V2 m = plan.kampf[size_t(KARTE[b.runde])].f.mitte() + V2{2.5f, 0};
            nur();
            const int k = x.erzeuge(b.art, m);
            auto& g = x.ge[size_t(k)];
            g.gross = b.art >= Art::Golem, g.hilfe = b.hilfe, g.zahl = b.art == Art::Magus ? 1 - b.hilfe : 0, g.blick = {-1, 0};
            for (auto& p : x.sp) p.computer = false;
            const float weg = b.art == Art::Schuetz ? 7.f : b.art == Art::Magus || b.art == Art::Hexe ? 5.f : 0.f;
            const bool los = b.art == Art::Schatz;
            for (int t = 0; t < 900 && (los ? t < 60 : g.z != GZ::Ansage); t++) stell(g.pos - V2{weg, 0}), nur(), ruhig(x, 1);
            const int an = los ? 60 : g.dauer;
            int t = 0;
            for (int n = 0; n < 3; n++) {
                const int bis = b.ab[n] <= 1 ? int(b.ab[n] * float(an)) : an + int((b.ab[n] - 1) * 100);
                for (; t < bis; t++) {
                    if (b.art == Art::Magus && x.trugPruef(k) && t > an) stell(x.feldMitte());
                    nur(), ruhig(x, 1);
                }
                viewKamera(x, true);
                bild(TextFormat("a6-%s-%d", b.name, n + 1), [&] { viewZeichne(x, {}, true); });
            }
            if (b.art == Art::Troll && !b.hilfe) {  // er nascht
                g.leben = g.maxLeben / 3, g.trefferTakt = -999;
                for (int i = 0; i < 900 && !nascht(g); i++) stell(x.feldMitte() - V2{7, 0}), nur(), ruhig(x, 1);
                ruhig(x, 50), bild("a6-troll-keks", [&] { viewZeichne(x, {}, true); });
            }
            if (b.art == Art::Magus && !b.hilfe) {  // drei Magier, welcher ist es?
                for (int i = 0; i < 1500 && !(x.trugPruef(k) == 2 && g.z == GZ::Ansage && g.t > 30); i++) stell(x.feldMitte() + V2{1, 1}), nur(), ruhig(x, 1);
                bild("a6-magier-drei", [&] { viewZeichne(x, {}, true); });
            }
            if (b.art == Art::Hexe)
                if (const int q = x.kesselPruef(k); q >= 0) {
                    for (int i = 0; i < 20 && x.ge[size_t(q)].lebt; i++) x.schlagPruef(q, 9, {1, 0});
                    viewEreignisse(x), ruhig(x, 14), bild("a6-hexe-um", [&] { viewZeichne(x, {}, true); });
                }
        }
        return 0;
    }
    if (teil == 5) {  // die drei Spaß-Level und der Klunkerkönig
        static const char* const N[3] = {"kruege", "torten", "huepfen"};
        for (int nr = 0; nr < 3; nr++) {
            Welt w;
            viewBuehne(&plan);
            w.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 2, 3}, 9);
            const int platz = nr * 3 + 2;
            w.arenaAb(platz);
            for (auto& p : w.sp) p.computer = p.aktiv;
            for (int t = 0; t < 1500 && (w.kampf < 0 || w.wahlZeit > 0); t++) rechne(w, 1, .6f);
            viewKamera(w, true), rechne(w, 40, .7f);
            bild(TextFormat("a7-%s-1", N[nr]), [&] { viewZeichne(w, {}, true); });
            const int wann[5] = {300, 420, 700, 1200, 2100};
            for (int k = 0; k < 5; k++) {
                for (int t = 0; t < 4000 && w.jux.t < wann[k]; t++) rechne(w, 1, .7f);
                bild(TextFormat("a7-%s-%d", N[nr], k + 2), [&] { viewZeichne(w, {}, true); });
            }
            for (int t = 0; t < 4000 && !w.jux.finale; t++) rechne(w, 1, .7f);
            rechne(w, 32, .7f), bild(TextFormat("a7-%s-7-faellt", N[nr]), [&] { viewZeichne(w, {}, true); });
            for (int t = 0; t < 4000 && !w.jux.fertig && w.jux.hp * 2 > w.jux.maxHp; t++) rechne(w, 1, .7f);
            bild(TextFormat("a7-%s-8-riese", N[nr]), [&] { viewZeichne(w, {}, true); });
            for (int t = 0; t < 4000 && !w.jux.fertig && (w.jux.hp * 5 > w.jux.maxHp || (nr == 1 && w.juMund())); t++) rechne(w, 1, .7f);
            bild(TextFormat("a7-%s-9-gleich", N[nr]), [&] { viewZeichne(w, {}, true); });
            for (int t = 0; t < 4000 && !w.jux.fertig; t++) rechne(w, 1, .7f);
            rechne(w, 14, .7f), bild(TextFormat("a7-%s-a-knall", N[nr]), [&] { viewZeichne(w, {}, true); });
            rechne(w, 100, .7f), bild(TextFormat("a7-%s-b-fest", N[nr]), [&] { viewZeichne(w, {}, true); });
            fehlt += !w.jux.fertig;
        }
        struct Kl { int angriff, phase; float ab; int dazu; const char* name; };
        static const Kl K[] = {{0, 0, 1, 14, "sturm"}, {1, 0, 1, 6, "kette"}, {2, 0, 1, 6, "hammer"}, {6, 0, 1, -18, "springt"}, {6, 1, 1, 8, "landet"}, {7, 2, 1, 60, "sterne"}};
        for (auto& k : K) {
            Welt w;
            baue(w, 6, 0, 11);
            if (&k == K) rechne(w, 50, .6f), bild("a8-koenig-auftritt", [&] { viewZeichne(w, {}, true); });
            for (int t = 0; t < 600 && w.boss.z != BZ::Laeuft; t++) rechne(w, 1, .3f);
            rechne(w, 40, .3f), w.boss.phase = w.meister.stand = k.phase, w.boss.panzer.offen = true, w.bossTest(k.angriff);
            const int soll = int(k.ab * float(w.boss.ansage)) + k.dazu;
            for (int t = 0; t < 700 && w.boss.z == BZ::Angriff && (w.boss.t < soll || w.boss.schritt); t++) rechne(w, 1, .2f);
            bild(TextFormat("a8-koenig-%s", k.name), [&] { viewZeichne(w, {}, true); });
        }
        Welt w;
        baue(w, 6, 0, 12);
        for (int t = 0; t < 600 && w.boss.z != BZ::Laeuft; t++) rechne(w, 1, .3f);
        auto torte = [&](int z) { return std::any_of(std::begin(w.meister.torte), std::end(w.meister.torte), [&](auto& q) { return q.z == z; }); };
        auto heil = [&] { for (auto& p : w.sp) p.leben = p.maxLeben; };
        auto bis = [&](auto was) { for (int t = 0; t < 2400 && !was(); t++) heil(), rechne(w, 1, .8f); };
        bis([&] { return w.meister.panzer && w.meister.seit > 12; }), bild("a8-koenig-glanz", [&] { viewZeichne(w, {}, true); });
        bis([&] { return torte(1) && w.meister.seit > 50; }), bild("a8-koenig-torte-kommt", [&] { viewZeichne(w, {}, true); });
        bis([&] { return torte(2); }), bild("a8-koenig-torte-liegt", [&] { viewZeichne(w, {}, true); });
        bis([&] { return torte(3); }), rechne(w, 6, .8f), bild("a8-koenig-torte-hand", [&] { viewZeichne(w, {}, true); });
        bis([&] { return torte(4); }), rechne(w, 6, .8f), bild("a8-koenig-torte-fliegt", [&] { viewZeichne(w, {}, true); });
        bis([&] { return w.boss.z == BZ::Wanken && w.boss.lohn; }), rechne(w, 20, .8f), bild("a8-koenig-sahne", [&] { viewZeichne(w, {}, true); });
        bis([&] { return w.boss.phase == 2 || w.boss.z == BZ::Befreit; });
        for (int t = 0; t < 60 * 400 && w.boss.z != BZ::Befreit; t++) heil(), rechne(w, 1, 1);
        rechne(w, 110, 1), bild("a8-koenig-frei", [&] { viewZeichne(w, {}, true); });
        fehlt += w.boss.z != BZ::Befreit;
        for (int t = 0; t < 60 * 60 && !w.gewonnen; t++) rechne(w, 1, 1);
        zweimal("a4-ergebnis-31", [&] { viewArenaErgebnis(w, {}, 4, 31, 24), viewNeuesKleid(10, 4); });
        if (fehlt) printf("%d Bilder ohne den richtigen Moment\n", fehlt);
        return fehlt > 0;
    }
    if (teil < 2) {
        const char* const N[6] = {"ritter", "nacht", "eis", "guckguck", "eilig", "sterne"};
        const int WELLE[6] = {3, 2, 2, 3, 2, 2};
        for (int i = 0; i < 6; i++) {
            Welt w;
            baue(w, i, 0, 5);
            rechne(w, 60, .6f);
            bild(TextFormat("a1-runde-%d", i + 1), [&] { viewZeichne(w, {}, true); });
            rechne(w, 150, .5f);
            bild(TextFormat("runde-%d", i + 1), [&] { viewZeichne(w, {}, false); });
            Welt x;
            baue(x, i, WELLE[i], 7);
            rechne(x, 200, .2f);
            bild(TextFormat("a2-%s-1", N[i]), [&] { viewZeichne(x, {}, true); });
            rechne(x, 170, .4f);
            bild(TextFormat("a2-%s-2", N[i]), [&] { viewZeichne(x, {}, true); });
            auto schild = [&](bool danach) { return std::any_of(x.ge.begin(), x.ge.end(), [&](auto& g) { return g.lebt && (danach ? g.puste && g.z == GZ::Pause && g.t > 14 : x.starkSchild(g) && g.t > 14); }); };
            for (int danach = 0; danach < 2; danach++) {  // ein Starker holt hinter seinem Schild aus, danach ist er außer Atem
                for (int t = 0; t < 3000 && !schild(danach); t++) rechne(x, 1, .2f);
                bild(TextFormat("a2-%s-%s", N[i], danach ? "puste" : "schild"), [&] { viewZeichne(x, {}, true); });
            }
        }
        for (int i : {0, 1, 6}) {  // Portal: noch weit weg, davor, einer wartet, drüben
            Welt x;
            viewBuehne(&plan);
            x.starteLevel(werte, plan, Stufe::Mittel, {0, 1, 2, 3}, 9);
            if (i) x.arenaAb(i);
            for (auto& p : x.sp) p.computer = p.aktiv;
            for (int t = 0; t < 900 && x.wahlZeit > 0; t++) rechne(x, 1, .6f);
            x.kampfZahl = i + 1;
            const V2 q = plan.portale[size_t(i)], m = plan.kampf[size_t(i)].f.mitte();
            auto stell = [&](V2 o) { for (int k = 0; k < 4; k++) x.sp[size_t(k)].pos = o + V2{float(k / 2) * 1.2f, float(k % 2) * 1.4f - .7f}; };
            stell(m), viewKamera(x, true), rechne(x, 1, .3f);
            bild(TextFormat("a5-portal-%d-fern", i + 1), [&] { viewZeichne(x, {}, true); });
            for (int t = 0; t < 40; t++) stell(q - V2{6, 0}), rechne(x, 1, .3f);
            viewKamera(x, true);
            bild(TextFormat("a5-portal-%d-nah", i + 1), [&] { viewZeichne(x, {}, true); });
            for (int t = 0; t < 200; t++) stell(q - V2{4, 0}), x.sp[0].pos = q, rechne(x, 1, .3f);
            bild(TextFormat("a5-portal-%d-wartet", i + 1), [&] { viewZeichne(x, {}, true); });
            for (int t = 0; t < 90 && x.portal(); t++) stell(q - V2{.6f, 0}), rechne(x, 1, .3f);
            rechne(x, 8, .3f);
            bild(TextFormat("a5-portal-%d-blitz", i + 1), [&] { viewZeichne(x, {}, true); });
            rechne(x, 80, .3f);
            bild(TextFormat("a5-portal-%d-drueben", i + 1), [&] { viewZeichne(x, {}, true); });
        }
        zweimal("a3-auswahl", [&] { viewArena(13, 11, 1, Stufe::Mittel, 1.f); });
        zweimal("a3-auswahl-neu", [&] { viewArena(0, 0, 0, Stufe::Leicht, 1.f); });
        zweimal("a3-auswahl-endlos", [&] { viewArena(33, 32, 2, Stufe::Schwer, 1.f); });
        {
            Welt x;
            baue(x, 2, 1, 3);
            x.verloren = true, x.besiegt = 143, x.takt = 60 * 60 * 6;
            zweimal("a4-ende", [&] { viewArenaErgebnis(x, {}, 4, 11, 7); });
            zweimal("a4-ende-alt", [&] { viewArenaErgebnis(x, {}, 4, 23, 23); });
        }
        return 0;
    }
    struct Moment { int angriff; float ab; int dazu; const char* name; };  // Ansage mal ab plus dazu
    static const Moment M_[4][7] = {
        {{0, .7f, 0, "0-ansage"}, {0, 1, 40, "0-kreist"}, {1, .8f, 0, "1-schwingt"}, {1, 1, 8, "1-fliegt"}, {2, .8f, 0, "2-ansage"}, {2, 1, 30, "2-fegt"}, {-1, 0, 0, ""}},
        {{0, .6f, 0, "0-holt-aus"}, {0, 1, -10, "0-springt"}, {0, 1, 12, "0-welle"}, {1, 1, 2, "1-klopf"}, {2, .8f, 0, "2-ansage"}, {2, 1, 5, "2-riss"}, {-1, 0, 0, ""}},
        {{0, .8f, 0, "0-ansage"}, {0, 1, 22, "0-hin"}, {0, 1, 70, "0-quer"}, {0, 1, 110, "0-heim"}, {1, .8f, 0, "1-ansage"}, {1, 1, 8, "1-flitzt"}, {-1, 0, 0, ""}},
        {{0, 1, 8, "0-sturm"}, {1, 1, 6, "1-kette"}, {2, 1, 10, "2-hammer"}, {3, 1, 5, "3-riss"}, {4, 1, 40, "4-bumerang"}, {5, 1, 30, "5-fegt"}, {-1, 0, 0, ""}}};
    static const char* const WER[4] = {"karl", "hans", "bert", "gold"};
    static const int RUNDE[4] = {0, 3, 4, 5};
    for (int n = teil == 2 ? 0 : 2; n < (teil == 2 ? 2 : 4); n++) {
        const int welle = 4;
        for (const Moment& m : M_[n]) {
            if (m.angriff < 0) break;
            Welt w;
            baue(w, RUNDE[n], welle, 11);
            if (m.name[0] == '0' && &m == &M_[n][0]) {
                rechne(w, 50, .6f);
                bild(TextFormat("m%d-%s-auftritt", n, WER[n]), [&] { viewZeichne(w, {}, true); });
            }
            for (int t = 0; t < 600 && w.boss.z != BZ::Laeuft; t++) rechne(w, 1, .3f);
            rechne(w, 40, .3f);
            w.bossTest(m.angriff);
            const int soll = int(m.ab * w.boss.ansage) + m.dazu;
            for (int t = 0; t < 700 && w.boss.z == BZ::Angriff && (w.boss.t < soll || w.boss.schritt); t++) rechne(w, 1, .2f);
            bild(TextFormat("m%d-%s-%s", n, WER[n], m.name), [&] { viewZeichne(w, {}, true); });
            if (&m == &M_[n][3]) {
                for (int t = 0; t < 3000 && w.boss.z != BZ::Wanken; t++) rechne(w, 1, .2f);
                rechne(w, 40, .2f);
                bild(TextFormat("m%d-%s-wankt", n, WER[n]), [&] { viewZeichne(w, {}, true); });
                fehlt += w.boss.z != BZ::Wanken;
                for (int t = 0; t < 60 * 120 && w.boss.z != BZ::Befreit; t++) rechne(w, 1, 1);
                rechne(w, 110, 1);
                bild(TextFormat("m%d-%s-frei", n, WER[n]), [&] { viewZeichne(w, {}, true); });
                if (n == 3) zweimal("a4-ergebnis", [&] { viewArenaErgebnis(w, {}, 4, 31, 24); });
            }
        }
    }
    return fehlt;
}
// Startbild in vier Augenblicken und das Bild fürs Symbol (tools/titel_backen.py symbol)
static int titelBilder() {
    for (int n = 1; n <= 48; n++) {
        const char* name = n == 9 ? "titel-1-staub" : n == 18 ? "titel-2-gold" : n == 23 ? "titel-3-fegt" : n == 46 ? "titel-4-fertig" : n == 47 ? "titel-5-symbol" : nullptr;
        BeginDrawing();
        viewTitel({}, n * .1f, n == 47 ? 2 : 1);
        if (name) bildSpeichern(name);
        EndDrawing();
    }
    return 0;
}
// Zielring und Anvisieren: nah, weit, grau, auf dem Ziel, zu viert, wunder Punkt, was gelb leuchtet, was rot blinkt
static int werfenBilder() {
    Einstellung e;
    static Welt w;
    auto zeige = [&](const char* n, bool pause = false) {
        for (int i = 0; i < 2; i++) {
            BeginDrawing();
            viewZeichne(w, e, true);
            if (pause) viewHilfe(w);
            if (i) bildSpeichern(n);
            EndDrawing();
        }
    };
    auto neu = [&](const char* level, std::array<int, 4> h) {
        waehle(level);
        w.starteLevel(werte, plan, Stufe::Mittel, h, 5);
        for (int i = 0; i < 4; i++) viewArt[size_t(i)] = h[size_t(i)] < 0 ? 0 : i == 1 ? 2 : 1;
        w.taschen = true;
    };
    auto hand = [&](int i, BR art) {
        const int k = int(w.dinge.size());
        Ding d;
        d.art = DA::Bruch, d.nr = int(art), d.fertig = true;
        w.dinge.push_back(d), w.sp[size_t(i)].last = k, w.sp[size_t(i)].lastT = 40;
    };
    auto laufe = [&](int takte, auto f) {
        for (int t = 0; t < takte; t++) {
            std::array<Eingabe, 4> in{};
            f(t, in);
            w.tick(in), viewEreignisse(w), viewTakt(w), viewKamera(w, !t);
        }
    };
    const BR DING[4] = {BR::Krug, BR::Kiste, BR::Fass, BR::Krug};
    auto feld = [&](std::array<int, 4> h) {
        neu("1-1", h);
        for (auto& g : w.ge) g.lebt = false;
        for (int i = 0; i < 4; i++)
            if (h[size_t(i)] >= 0) w.sp[size_t(i)].pos = w.sp[0].pos + V2{i % 2 ? 1.6f : 0, i < 2 ? 0.f : 2.4f}, w.sp[size_t(i)].blick = {1, 0}, hand(i, DING[i]);
    };
    auto ringe = [&](std::array<V2, 4> wo, int takte = 30) {  // alle halten A, der Ring liegt dort
        laufe(takte, [&](int, auto& in) {
            for (int i = 0; i < 4; i++)
                if (w.sp[size_t(i)].last >= 0) {
                    in[size_t(i)].angriff = true;
                    if (w.sp[size_t(i)].anvisiert < 0) w.sp[size_t(i)].ziel = w.sp[size_t(i)].pos + wo[size_t(i)];
                }
        });
    };
    auto feind = [&](V2 o, Art a = Art::Knochling) {
        const int g = w.erzeuge(a, o);
        w.ge[size_t(g)].z = GZ::Pause, w.ge[size_t(g)].dauer = 9999, w.ge[size_t(g)].leben = 60;
        return g;
    };
    feld({0, -1, -1, -1}), feind(w.sp[0].pos + V2{5, 1});
    ringe({V2{2, 0}}), zeige("wurf-nah");
    ringe({V2{6.8f, -1}}), zeige("wurf-weit");
    ringe({V2{5, 1}}), zeige("wurf-treffer");
    feld({0, -1, -1, -1}), feind(w.sp[0].pos + V2{10, 1});
    laufe(4, [](int t, auto& in) { in[0].fix = t < 2; });
    ringe({}), zeige("wurf-grau");
    for (int voll = 0; voll < 2; voll++) {
        feld({0, 1, 2, 3});
        for (int n = 0; n < 5; n++) feind(w.sp[0].pos + V2{5 + float(n) * .9f, float(n % 3) * 1.4f - .5f});
        ringe({V2{4, -1}, V2{5.6f, 1}, V2{4.4f, 1}, V2{6, 0}}), zeige(voll ? "wurf-vier-b" : "wurf-vier");
    }
    feld({0, 1, 2, 3});
    feind(w.sp[0].pos + V2{5, 1}, Art::Krieger);
    laufe(4, [](int t, auto& in) { for (auto& q : in) q.fix = t < 2; });
    zeige("wurf-alle-anvisiert"), ringe({}), zeige("wurf-alle-auf-einen");
    laufe(14, [](int, auto&) {}), zeige("wurf-flug");
    // Wunder Punkt: Rasselinas Rassel
    for (int n : {1, 4}) {
        neu("7-5", {0, n > 1 ? 1 : 2, n > 1 ? 2 : -1, n > 1 ? 3 : -1});
        const auto f = plan.kampf.back().f;
        w.kampfZahl = int(plan.kampf.size()) - 1, w.wegNr = int(plan.weg.size()) - 1;
        for (auto& z : w.zwei) z.offen = true;
        for (int t = 0; t < 20 * TAKT && !(w.boss.art == BA::Rasselina && w.boss.z == BZ::Laeuft); t++) {
            for (int i = 0; i < 4; i++) w.sp[size_t(i)].pos = f.mitte() + V2{-3 + 2.f * float(i % 2), 2 + float(i / 2) * 1.6f};
            w.tick({});
        }
        laufe(30, [&](int t, auto& in) {
            w.rassel.ort = f.mitte() + V2{1, -.5f}, w.rassel.steckt = w.rassel.lang = 500;
            for (int i = 0; i < n; i++) in[size_t(i)].fix = t > 5 && t < 8;
        });
        zeige(n > 1 ? "wurf-wund-vier" : "wurf-wund");
    }
    // Ameisenlöwe: gelb leuchten die Bälle, mit einem in der Hand der Trichter
    neu("7-2", {0, 2, -1, -1});
    for (int t = 0; t < 900 && w.kampf < 0; t++) {
        const auto& f = plan.kampf[0].f;
        w.sp[0].pos = f.mitte() + V2{-4, 1}, w.sp[1].pos = f.mitte() + V2{-4, 3};
        w.tick({});
    }
    laufe(300, [&](int, auto&) { for (auto& p : w.sp) p.leben = p.maxLeben; });
    for (int n = 0; n < 5; n++) {
        Ding d;
        d.art = DA::Bruch, d.nr = int(BR::Sandball), d.pos = plan.kampf[0].f.mitte() + V2{-5 + 2.2f * float(n), n % 2 ? 4.f : -3.f};
        w.dinge.push_back(d);
    }
    laufe(20, [&](int, auto&) { for (auto& p : w.sp) p.leben = p.maxLeben; }), zeige("wurf-gelb-baelle");
    hand(0, BR::Sandball), ringe({V2{4, -1}}, 20), zeige("wurf-gelb-loewe");
    // Finns Bombe: Ring, Flug, kurz vor dem Knall. Bombenträger daneben
    neu("1-1", {2, 0, -1, -1});
    for (auto& g : w.ge) g.lebt = false;
    const int lunte = feind(w.sp[0].pos + V2{3, -2}, Art::Lunte);
    feind(w.sp[0].pos + V2{6, 1});
    laufe(40, [](int t, auto& in) { in[0].abwehr = true, in[0].weg = t > 10 && t < 22 ? V2{1, .4f} : V2{}; }), zeige("wurf-bombe-ring");
    w.ge[size_t(lunte)].z = GZ::Ansage, w.ge[size_t(lunte)].t = 0, w.ge[size_t(lunte)].dauer = 60;
    for (int n = 0; n < 5; n++) laufe(n ? 3 : 15, [](int, auto&) {}), zeige(("wurf-bombe-flug" + std::to_string(n)).c_str());
    // Klunkerkönig glänzt: Die Torten leuchten, mit einer in der Hand leuchtet er
    waehle("A");
    plan.kampf[0].wellen.assign(1, Schar{});
    ArenaWelle aw;
    aw.boss = BA::Klunkerkoenig;
    plan.kampf[0].arena.assign(1, aw);
    w.starteLevel(werte, plan, Stufe::Mittel, {0, 2, -1, -1}, 5);
    viewArt[0] = 1, viewArt[1] = 2;
    for (int t = 0; t < 1200 && !(w.kampf == 0 && w.boss.z == BZ::Laeuft); t++) {
        if (w.kampf != 0)
            for (int i = 0; i < 2; i++) w.sp[size_t(i)].pos = V2{plan.kampf[0].f.a.x + 3.f, -1.5f + float(i)};
        w.tick({});
    }
    w.boss.phase = 1, w.boss.z = BZ::Laeuft, w.boss.dauer = 60;
    laufe(170, [&](int, auto&) { for (auto& p : w.sp) p.leben = p.maxLeben, p.schutz = 9; }), zeige("wurf-gelb-torte");
    w.meister.torte[0].z = 3, w.meister.torte[0].wer = 0;
    laufe(24, [&](int t, auto& in) {
        for (auto& p : w.sp) p.leben = p.maxLeben, p.schutz = 9;
        in[0].fix = t < 2, in[0].angriff = t > 4;
    });
    zeige("wurf-gelb-koenig");
    feld({0, 1, 3, 4}), laufe(10, [](int, auto&) {}), zeige("wurf-pause", true);
    return 0;
}
int main(int c, char** v) {
    if (const char* pr = getenv("STAUB_PROBEN")) viewProben = atoi(pr);
    bool willBilder = false, willMessung = false, willAblauf = false, amZiel = false, willKarte = false,
         willWesen = false, willDorf = false, willSpiele = false, willLauf = false, willWerfen = false, willWege = false, willTotem = false, willWolken = false, willTitel = false;
    int abPlatz = 0, willArena = 0, willBoss = -1, willZiel = -1, willWert = -1;
    std::string willLevel, nurAblauf, willFilm, willAnsturm, willAbspiel, willKabine, willZeugnis;
    bool willSmiley = false;
    for (int i = 1; i < c; i++) {
        willBilder |= !strcmp(v[i], "--bilder");
        if (!strcmp(v[i], "--film") && i + 1 < c) willFilm = v[i + 1];
        if (!strcmp(v[i], "--ansturm") && i + 1 < c) willAnsturm = v[i + 1];
        if (!strcmp(v[i], "--kabine") && i + 1 < c) willKabine = v[i + 1];
        if (!strcmp(v[i], "--zeugnis") && i + 1 < c) willZeugnis = v[i + 1];
        if (!strcmp(v[i], "--level")) willLevel = i + 1 < c ? v[i + 1] : "1-1";
        if (!strcmp(v[i], "--abspiel") && i + 1 < c) willAbspiel = v[i + 1];
        willSmiley |= !strcmp(v[i], "--smiley");
        willWesen |= !strcmp(v[i], "--wesen");
        willKarte |= !strcmp(v[i], "--karte");
        willSpiele |= !strcmp(v[i], "--spielbilder");
        willLauf |= !strcmp(v[i], "--kraftlauf");
        willWerfen |= !strcmp(v[i], "--werfen");
        willWolken |= !strcmp(v[i], "--wolken");
        willWege |= !strcmp(v[i], "--wege");
        willTotem |= !strcmp(v[i], "--totem");
        if (!strcmp(v[i], "--arena")) willArena = i + 1 < c ? std::max(1, atoi(v[i + 1])) : 1;
        if (!strcmp(v[i], "--wertung")) willWert = i + 1 < c ? std::max(0, atoi(v[i + 1])) : 0;
        if (!strcmp(v[i], "--bosse")) willBoss = i + 1 < c ? std::max(0, atoi(v[i + 1])) : 0;
        if (!strcmp(v[i], "--ziel")) willZiel = i + 1 < c ? std::max(0, atoi(v[i + 1])) : 0;
        willDorf |= !strcmp(v[i], "--dorf");
        willTitel |= !strcmp(v[i], "--titel");
        amZiel |= !strcmp(v[i], "--ziel");                                    // zum Prüfen kurz vor dem Ziel anfangen
        if (!strcmp(v[i], "--platz") && i + 1 < c) abPlatz = atoi(v[i + 1]);  // oder vor diesem Kampfplatz
        if (!strcmp(v[i], "--ablauf"))
            willAblauf = true, nurAblauf = i + 1 < c ? v[i + 1] : "";  // dazu Anfangsbuchstaben
        willMessung |= !strcmp(v[i], "--messung");
    }
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(1280, 720, "Staubhelden");
    SetExitKey(0);
    pfStart();
    pfSpur("");
    pfSpur("Fenster " PF_FASSUNG);
    pfSpur(pfTakt(2) ? "Grafiktakt 460" : pfTakt(1) ? "Grafiktakt 384" : "Grafiktakt wie immer");
    viewSpur = pfSpur, viewHalbe = PF_HALBE, viewBrummt = PF_BRUMMT;
    if (!PF_KONSOLE) {  // für Prüfbilder am PC. Die Konsole erprobt das erst in den ersten Bildern
        kernFenster(pfFein() * 16 / 9, pfFein()), kernAnzeige(4);
        viewFein = pfFein() / 720.f;
    }
    viewStart(PF_DATEN);
    pfSpur("Grafik geladen");
    char* t = LoadFileText(PF_WERTE);
    try {
        werte = Werte::lade(t ? t : "");
        char* l = LoadFileText(PF_KARTE);
        karte = Karte::lade(l ? l : "", "karte.json");
        UnloadFileText(l);
        std::vector<std::string> nummern{"A", "S-1", "S-2", "S-3", "S-4", "S-5", "W-1", "W-2", "W-3", "W-4", "W-5", "W-6"};  // A: die Arena.  // S: nur unter „Minispiele", nicht auf der Karte
        for (auto& s : karte.stationen) nummern.push_back(s.nummer);
        for (auto& nummer : nummern) {
            const std::string datei = PF_LEVEL + nummer + ".json";
            if (!FileExists(datei.c_str())) continue;
            l = LoadFileText(datei.c_str());
            alleLevel[nummer] = LevelPlan::lade(l ? l : "", datei);
            UnloadFileText(l);
        }
        l = LoadFileText(PF_DORF);
        dorfPlan = LevelPlan::lade(l ? l : "", "dorf.json");
        UnloadFileText(l);
        if (!alleLevel.count("1-1")) throw std::runtime_error("level-1-1.json fehlt");
        char* m = LoadFileText(PF_MUSIK);
        int lang = 0;
        unsigned char* band = LoadFileData((std::string(PF_DATEN) + "instrumente.bin").c_str(), &lang);
        ton::start(m ? m : "", {reinterpret_cast<char*>(band), size_t(lang)});
        UnloadFileData(band);
        UnloadFileText(m);
    } catch (const std::exception& e) {
        schreibe("fehler.txt", e.what(), true);
        puts(e.what());
        return 1;
    }
    pfSpur("Level und Musik");
    waehle("1-1");
    if (!willLevel.empty()) return levelBilder(willLevel);
    if (willWesen) return wesenBilder();
    if (willKarte) return kartenBilder();
    if (willDorf) return dorfBilder();
    if (willTitel) return titelBilder();
    if (willSpiele) return spielBilder();
    if (willLauf) return kraftlaufBilder();
    if (willWerfen) return werfenBilder();
    if (willWolken) return wolkenBilder("W-1") + wolkenBilder("W-2") + wolkenBilder("W-3") + wolkenBilder("W-4") + wolkenBilder("W-5") + wolkenBilder("W-6");
    if (!willFilm.empty()) return filmBilder(willFilm);
    if (!willAnsturm.empty()) return ansturmBilder(willAnsturm);
#ifdef PRUEFSTAND
    if (!willKabine.empty() || !willZeugnis.empty()) return pruefstandStart(!willKabine.empty(), willKabine.empty() ? willZeugnis : willKabine);
#endif
    if (!willAbspiel.empty()) return abspielen(willAbspiel);
    if (willSmiley) return smileyBilder();
    if (willWege) return wegeBilder();
    if (willTotem) return totemBilder();
    if (willArena) return arenaBilder(willArena);
    if (willBoss >= 0) return bossBilder(willBoss);
    if (willZiel >= 0) return zielBilder(willZiel);
    if (willWert >= 0) return wertBilder(willWert);
    if (willBilder) return bilder();
    if (willAblauf) return viewBuehne(nullptr), ablaeufe(nurAblauf);
    if (!tonGeraet()) schreibe("protokoll.txt", "Kein Ton: Lautsprecher lässt sich nicht öffnen\n");
    pfSpur("Lautsprecher");
    // Kam der letzte Start nicht durch das Startbild, geht es diesmal gleich ins Menü
    const std::string merker = std::string(PF_AUSGABE) + "startet.txt";
    const bool vorsicht = FileExists(merker.c_str());
    schreibe("startet.txt", vorsicht ? "2" : "1", true);
    if (vorsicht) pfSpur("Letzter Start kam nicht an, ohne Startbild");
    if (const std::string pr = std::string(PF_AUSGABE) + "probe.txt"; FileExists(pr.c_str())) {
        if (char* k = LoadFileText(pr.c_str())) schreibe("kaputt.txt", k), pfSpur((std::string("Daran lag es: ") + k).c_str()), UnloadFileText(k);
        remove(pr.c_str());
    }
    viewWagt = wagt;
    int startBild = 0;
    Bildschirm wo = vorsicht ? Bildschirm::Menue : Bildschirm::Titel, tonWo = Bildschirm::Messung;
    int tonSeiteNr = -1, nieser = 0;
    Welt w;
    std::array<Platz, 4> platz;
    std::array<Knoepfe, 4> k, a;
    Einstellung e;
    Stufe stufe = Stufe::Mittel;
    int modus = 0;       // im Menü gewählt: M_ABENTEUER …
    int erReiter = 0, erOben = 0;  // Erfolge: Seite und erste Zeile
    double erHalten = 0;           // so lange wird schon geblättert
    bool arena = false;  // M_ARENA
    const auto minis = miniSpiele();
    int miniWahl = 0, mini = -1;  // gewählt und gerade gespielt, -1: Abenteuer oder Arena
    bool miniNeu = false;
    int arenaPlatz = 0, arenaLeben = 0, arenaLief = 0, arenaVor = 0;  // so viele Karten sind schon geschafft und so viele Versuche übrig, zuletzt gesicherter Stand, Rekord vor diesem Lauf
    int seite = 0;
    double seiteAb = 0, titelZeit = 0;
    // Spielstände: der gemeinsame liegt wie immer im Hauptordner, jedes Konto hat einen eigenen Ordner
    std::vector<Konto> konten = pfKonten();
    pfSpur("Konten");
    const std::string merk = liesDatei(std::string(PF_AUSGABE) + "konto.txt"), alle = std::string(PF_AUSGABE) + "konten";
    konten.push_back({"testen", "Zum Testen"});  // alles offen, damit man Neues gleich ausprobieren kann. Gilt nur bis zum Beenden, die eigenen Spielstände bleiben unberührt
    if (DirectoryExists(alle.c_str())) {  // Konto gelöscht oder die Liste nicht lesbar: Der Spielstand bleibt trotzdem erreichbar
        FilePathList f = LoadDirectoryFiles(alle.c_str());
        for (unsigned i = 0, n = 0; i < f.count; i++) {
            const std::string id = GetFileName(f.paths[i]);
            if (DirectoryExists(f.paths[i]) && std::none_of(konten.begin(), konten.end(), [&](const Konto& q) { return q.id == id; }))
                konten.push_back({id, "Früheres Konto " + std::to_string(++n)});
        }
        UnloadDirectoryFiles(f);
    }
    for (size_t i = 0; i < konten.size(); i++) {  // Namen in fremder Schrift und gleiche Namen bekommen eine Nummer
        auto& n = konten[i].name = viewLesbar(konten[i].name);
        while (!n.empty() && n.back() == ' ') n.pop_back();
        if (n.find_first_not_of(' ') == n.npos) n = "Konto " + std::to_string(i + 1);
        for (size_t j = 0; j < i; j++)
            if (konten[j].name == n) n += " (" + std::to_string(i + 1) + ")", j = i;
    }
    konten.insert(konten.begin(), Konto{"", "Gemeinsam"});
    auto ordner = [&](int nr) {
        const std::string& id = konten[size_t(nr)].id;
        return id.empty() ? std::string(PF_AUSGABE) : PF_AUSGABE + ("konten/" + id + "/");
    };
    auto zumTesten = [&](int nr) { return konten[size_t(nr)].id == "testen"; };
    auto oeffnen = [&](int nr, stand::Stand& s) {
        if (zumTesten(nr))
            for (auto& q : karte.stationen) s.allesOffen(q.nummer);
    };
    int konto = 0;
    for (size_t i = 1; i < konten.size(); i++)
        if (merk == konten[i].id) konto = int(i);
    if (!merk.empty() && !konto) schreibe("protokoll.txt", "Zuletzt gespieltes Konto nicht gefunden, weiter mit Gemeinsam\n");
    auto anlegen = [&](int nr) {  // ohne Ordner ließe sich nichts speichern
        if (nr) pfOrdner(alle), pfOrdner(alle + "/" + konten[size_t(nr)].id);
    };
    anlegen(konto);
    stand::Ablage ablage{ordner(konto)};
    stand::Stand st = ablage.lade(), alt = st;  // alt: so liegt er auf der Karte
    if (!ablage.hinweis.empty()) schreibe("protokoll.txt", (ablage.hinweis + "\n").c_str());
    auto wende = [&] {  // Optionen wirken sofort
        ton::lautstaerke(st.wunsch.musik * .07f, st.wunsch.klang * .07f);  // 10 ist halb so laut wie gemischt: ganz aufgedreht war es im Wohnzimmer zu laut
        viewWackeln = st.wunsch.wackeln, viewZeichenGross = st.wunsch.zeichen, viewZahlen = st.wunsch.zahlen;
    };
    auto geladen = [&] {  // ein Spielstand ist neu da
        if (st.zaehler == 0)
            for (int i = 0; i < 4; i++) st.platz[i].held = i % 3;
        stufe = Stufe(st.stufe);
        ton::musikAn(st.musik);
        wende();
    };
    geladen();
    Bildschirm optZurueck = Bildschirm::Menue;
    int optZeile = 0, optKonto = 0;
    std::vector<std::pair<bool, std::string>> optStand;  // je Konto: leer, und was geschafft ist
    int neuesKleid = 0;
    std::array<bool, KOSTUEME + 1> hatteKleid{};  // vor diesem Lauf, dann fällt auf, was dazukam
    auto kleidMerken = [&] {
        neuesKleid = 0;
        for (int k = 0; k <= KOSTUEME; k++) hatteKleid[size_t(k)] = st.kleidFrei(k);
    };
    auto kleidNeu = [&] {  // hängt seit dem Start etwas Neues im Schrank? Das besonderste wird gezeigt
        for (int k = 1; k <= KOSTUEME; k++)
            if (st.kleidFrei(k) && !hatteKleid[size_t(k)]) neuesKleid = k;
    };
    std::optional<stand::Stand> echt;  // Testmodus: So sah der Spielstand davor aus. Solange er läuft, wird nichts gespeichert
    std::array<Platz, 4> echtPlatz;
    Stufe echtStufe = Stufe::Mittel;
    auto sichern = [&] {  // nur wenn sich etwas geändert hat
        if (echt) return true;
        st.stufe = int(stufe), st.musik = ton::musikAn();
        alt.zaehler = st.zaehler;
        if (st.level == alt.level && st.platz == alt.platz && st.stufe == alt.stufe && st.musik == alt.musik &&
            st.zuletzt == alt.zuletzt && st.gesehen == alt.gesehen && st.best == alt.best && st.wunsch == alt.wunsch && st.tor == alt.tor &&
            st.goldAus == alt.goldAus && st.diamanten == alt.diamanten && st.steine == alt.steine && st.traegt == alt.traegt && st.ladenGesehen == alt.ladenGesehen)
            return true;
        bool gut = ablage.sichere(st);
        if (gut)
            alt = st;
        else
            schreibe("protokoll.txt", "Spielstand ließ sich nicht speichern\n");
        return gut;
    };
    int station = 0, gespeichert = -1;  // gewählte Station auf der Karte
    auto stationSuchen = [&] {
        station = 0;
        for (size_t i = 0; i < karte.stationen.size(); i++)
            if (karte.stationen[i].nummer == st.zuletzt) station = int(i);
    };
    stationSuchen();
    std::string frisch;     // Level, das gerade frei wurde
    std::string neuerHeld;  // Held, der gerade frei wurde
    int neuGelernt = -1;    // die wievielte Fähigkeit das Level gerade gebracht hat, -1: keine
    LevelPlan dorfPlanJetzt;
    DorfBild dorfBild;
    KammerBild kammer;
    Bildschirm kammerZurueck = Bildschirm::Dorf;
    bool tauscht = false;   // in der Pause liegt gerade die Waffenwahl über dem Level
    bool karteNeu = false;  // Karte wurde gerade geöffnet
    bool weiter = false;    // nach einem Sieg: die Gruppe läuft zur nächsten Station
    double schlossAb = -9;  // da wollte jemand über ein Schloss laufen
    double torAb = -99;     // da ging ein Sterntor auf
    LadenBild laden;
    double kaufAb = -99;
    int geerntet = 0;       // Diamanten aus diesem Durchgang, für die Schlussseite
    std::array<bool, 4> freunde{};  // Plätze der Computerfreunde, die ab Level 31 von selbst dazukommen
    bool neuLohn = false;   // gerade zum ersten Mal Nimbus befreit
    int neuGold = -1;       // goldenes Teil, das es gerade gab
    bool goldErwacht = false;  // und danach die Seite, auf der die Rüstung erwacht
    int edelGut = 0;        // so viele davon liegen schon in der Kasse
    int gefragt = -1;       // Kampfplatz, auf dem die Glühwürmchen schon gefragt haben
    bool frage = false;
    double frageAb = 0;
    int tafel = 0, tafelTakt = 0, tafelPlatz = -1, tafelPech = 0, tafelWar = 0;  // „So geht's“: jede Tafel einmal, solange es läuft
    double tafelAb = 0;
    bool abgegeben[4] = {};  // hat in der Pause aufgehört: Der Computer spielt für ihn, bis er wieder eine Taste drückt
    std::vector<int> erklaert;
    aufnahme::Schreiber band;  // schreibt die Tasten mit, abschaltbar in den Optionen
    const std::string rolle = std::string(PF_AUSGABE) + "aufnahmen/";
    SmileyBild smiley;         // „Wie war das?“
    bool smileyFrage = false;
    std::array<bool, 4> smileyFrei{};  // hat A und B seit dem Spiel schon losgelassen
    int smileyWar = -1, smileyPlatz = -1;
    double smileyAb = -1, smileyFertig = 0;  // smileyAb: vor so langer Spielzeit war das Minispiel geschafft, danach: seit wann die Tafel da ist
    double neuX = -1;  // Zurücksetzen: so lange ist X schon gehalten, -1: nicht frisch gedrückt
    bool neuFrage = false;
    std::array<bool, 4> engelTaste{};
    std::array<Knoepfe, 4> roh;       // was wirklich gedrückt ist. Der Testmodus hält Tasten von den Menüs fern
    std::array<int, 4> testFolge{};   // so weit ist die Tastenfolge
    TestBild test;
    bool testAuf = false;
    int testKampf = -1, testAb = 0, testDavor = 0, testTreffer = 0, testBlasen = 0;
    bool pause = false, ende = false, hilfe = false;  // hilfe: Tastenbild vor dem ersten Kampf
    double chefSagt = 0;  // so lange steht noch da, dass hier der erste Controller wählt
    int waehlt = -1;  // so lange sucht der erste Spieler aus, welcher Held auf diesem Computerplatz mitkommt
    double fort[4] = {}, bHalten = 0, mHalten = 0;    // Controller fehlt seit, B und Minus gehalten seit
    double rest = 0, letzte = GetTime(), messAb = 0, protAb = GetTime();
    int mess = 0, bildNr = 0, bilder = 0, langsam = 0, zaeh = 0;
    bool glattGeht = false, feinGeht = false;
    int feinBild = -1;  // seit diesem Bild läuft Full HD
    size_t guete[2][2] = {};  // in der Hand und am Fernseher: Stufe aus GUETE, für die Drehscheibe eine eigene
    int warGuete = 0;
    float schlimm = 0, siegZeit = 0, verlorenZeit = 0;
    bool verbucht = false;  // dieser Sieg steht schon im Spielstand
    double summe = 0, cpu = 0, regeln = 0, rechnen = 0;  // rechnen: so lange dauerten zuletzt Tasten und Regeln, noch ohne Malen
    char z[256];
    auto messStart = [&](int n) {
        mess = n;
        const bool neuerOrt = n == 0 || strcmp(MESS[n].ort, MESS[n - 1].ort);
        if (const std::string ort = MESS[n].ort; neuerOrt && !ort.empty() && alleLevel.count(ort)) {
            viewBuehne(&alleLevel[ort]);
            w = Welt{};
            w.starteLevel(werte, alleLevel[ort], Stufe::Mittel, {0, 1, 2, 0}, 7);
            for (int i = 0; i < 4; i++) w.sp[i].computer = true;
            rechne(w, 12 * TAKT);
            viewKamera(w, true);
        } else if (neuerOrt) {
            viewBuehne(nullptr);
            w = Welt{};
            w.starte(werte, Stufe::Mittel, {0, 1, 2, 0}, 7);
            richte(w, {KLINGE, FEUER, BOMBE, HAMMER});
            w.dauerbetrieb = true, w.zielGegner = 20;
            rechne(w, 90);
        }
        viewMisst = MESS[n].einzeln, viewSpur = viewMisst ? messSpur : pfSpur;
        messZeit.clear();
        messTakt = pfTakt(MESS[n].takt);
        messAb = GetTime() + 1;
        bildNr = 0;
        schlimm = 0;
        summe = cpu = 0;
    };
    auto messung = [&] {
        wo = Bildschirm::Messung;
        pfVsync(false);
        snprintf(z, sizeof z, "Staubhelden-Messung;%s;%s\nort;name;fps;schnitt_ms;schlimmstes_ms;cpu_ms;dreiecke;aufrufe\n",
                 PF_NAME, pfGedockt() ? "dock" : "mobil");
        schreibe("messung.csv", z);
        messStart(0);
    };
    snprintf(z, sizeof z, "\n== Start %s\n", pfGedockt() ? "dock" : "mobil");
    schreibe("protokoll.txt", z);
    // Von außen bestellt: Liegt messen.txt im Ordner, misst der nächste Start und beendet sich danach
    if (const std::string b = std::string(PF_AUSGABE) + "messen.txt"; FileExists(b.c_str())) remove(b.c_str()), willMessung = true;
    if (willMessung) messung();
    while (!ende && !WindowShouldClose()) {
        double jetzt = GetTime(), dt = jetzt - letzte;
        letzte = jetzt;
        // Glätten und Full HD einzeln erproben: Stürzt die Konsole dabei ab, lässt der nächste Start es weg (siehe wagt)
        if (startBild == 1) glattGeht = wagt("glatt");
        if (startBild == 4 && glattGeht) wagt(nullptr);
        if (startBild >= 4 && feinBild < 0 && pfFein() > 720) feinBild = startBild, feinGeht = wagt("fein");  // vielleicht erst später im Dock
        if (feinGeht && startBild == feinBild + 4) wagt(nullptr);
        const int zeilen = feinGeht ? pfFein() : 720;
        kernFenster(zeilen * 16 / 9, zeilen);  // auch, wenn sie gerade ins Dock gesteckt wurde
        const bool dock = pfFein() == 1080;
        auto& g = guete[dock][plan.rund];
        if (const int nun = dock * 2 + plan.rund; nun != warGuete) warGuete = nun, bilder = langsam = zaeh = 0;
        if (dt < .2 && wo != Bildschirm::Messung) bilder++, langsam += dt > .0195 && rechnen < .012;  // lange Pausen sind Laden; halten die Regeln auf, hülfe weniger Grafik nichts
        if (bilder >= 90) {
            zaeh = langsam > 25 ? 2 : langsam > 5 ? zaeh + 1 : 0;  // ein kurzer Ruck zählt nicht, zweimal zäh hintereinander schon
            if (zaeh >= 2 && g + 1 < GUETE[dock].size() && PF_KONSOLE) {
                g++, zaeh = 0;
                snprintf(z, sizeof z, "Grafik eine Stufe schneller: %s, %d Zeilen, %d Proben\n", dock ? "dock" : "mobil", int(720 * GUETE[dock][g].fein), GUETE[dock][g].proben);
                schreibe("protokoll.txt", z);
            }
            bilder = langsam = 0;
        }
        viewFein = e.aufloesung = std::min(GUETE[dock][g].fein, feinGeht ? 2.f : 1.f), e.proben = glattGeht ? GUETE[dock][g].proben : 0;
        kernAnzeige(!glattGeht ? 0 : wo == Bildschirm::Messung ? MESS[mess].anzeige : GUETE[dock][g].anzeige);
        a = roh;
        pfLies(k);
        if (!PF_KONSOLE) tastenSpur(k, ende);
        for (int i = 0; i < 4; i++) aufnahme::glatt(k[i].spiel, a[i].spiel);  // was gespielt wird, steht genauso in der Aufnahme
        roh = k;
        for (int i = 0; i < 4; i++) {
            fort[i] = k[i].da ? 0 : fort[i] + dt;
            if (!i) viewPlus = 0;
            if (k[i].da) viewPlus |= k[i].links ? 2 : 1;
            if (i == 3 && !viewPlus) viewPlus = 1;
            viewArt[i] = platz[i].computer || !k[i].da ? 0 : k[i].einzeln ? 2 : 1;
            auto& kleid = platz[i].kostuem;  // jeder Held behält seins
            kleid = platz[i].dabei && !platz[i].computer ? st.platz[i].kleid[platz[i].held] : 0;
            if (!st.kleidFrei(kleid)) kleid = 0;
            viewKostuem[i] = kleid;
        }
        auto neu = [&](int i, auto f) { return f(k[i]) && !f(a[i]); };
        auto A = [](const Knoepfe& q) { return q.ok; };
        auto B = [](const Knoepfe& q) { return q.zurueck; };
        auto X = [](const Knoepfe& q) { return q.spiel.spezial; };
        auto Y = [](const Knoepfe& q) { return q.zusatz; };
        auto P = [](const Knoepfe& q) { return q.start; };
        auto R = [](const Knoepfe& q) { return q.schulterR; };
        auto ZL = [](const Knoepfe& q) { return q.spiel.abwehr; };
        for (int i = 0; i < 4; i++) {
            if (abgegeben[i] && !(pause && (wo == Bildschirm::Spiel || (wo == Bildschirm::Optionen && optZurueck == Bildschirm::Spiel))) && (neu(i, A) || neu(i, B) || neu(i, X) || neu(i, Y))) abgegeben[i] = false, ton::spiel(ton::K::Bereit);  // wieder da
            viewAbgegeben[i] = abgegeben[i] && platz[i].dabei && !platz[i].computer && fort[i] < .5;
        }
        auto M = [](const Knoepfe& q) { return q.minus; };
        // In den Menüs wählt nur der erste Controller, sonst blättern die Kinder durcheinander. Drückt ein anderer, sagt es ein Schild
        int chef = 0;
        for (int i = 3; i >= 0; i--)
            if (k[i].da) chef = i;
        for (int i = 3; i >= 0; i--)
            if (k[i].da && !abgegeben[i]) chef = i;  // hat der erste aufgehört, wählt der nächste
        auto nurChef = [&] {
            return wo == Bildschirm::Karte || wo == Bildschirm::Spiele || wo == Bildschirm::SpielStufen || wo == Bildschirm::Arena || wo == Bildschirm::ArenaErgebnis || wo == Bildschirm::SpielErgebnis ||
                   wo == Bildschirm::Ergebnis || wo == Bildschirm::Erfolge || (wo == Bildschirm::Optionen && optZurueck != Bildschirm::Spiel);
        };
        auto einer = [&](auto f) {
            bool j = false;
            for (int i = 0; i < 4; i++) j |= neu(i, f) && (i == chef || !nurChef());
            return j;
        };
        chefSagt = std::max(0., chefSagt - dt);
        for (int i = 0; i < 4; i++)
            if (i != chef && nurChef() && (neu(i, A) || neu(i, B) || neu(i, X) || neu(i, Y))) chefSagt = 1.6;
        auto ernten = [&] {  // Gesammelte Diamanten in die Kasse. Auch wer abbricht oder verliert, behält sie
            if (w.level && w.plan.wolke && w.takt) st.punkte("wolke_" + w.plan.nummer, 0, w.wolkeWeit());  // der beste Versuch steht auf der Karte
            if (w.edel) st.diamanten += w.diaKasse() - edelGut, geerntet += w.diaKasse() - edelGut, edelGut = w.diaKasse();
        };
        auto freundHeim = [&] {  // die Computerfreunde waren nur für dieses Level da
            for (size_t i = 0; i < 4; i++)
                if (std::exchange(freunde[i], false) && platz[i].computer) platz[i] = {};
        };
        auto start = [&] {  // Spiel aufbauen
            ernten();
            band.ende(w.verloren ? aufnahme::E_VERLOREN : aufnahme::E_ABBRUCH, w);
            kleidMerken();
            // Ab Level 31 geht es nur zu zweit: Wer allein ist, bekommt einen Computerfreund, und davor geht der wieder heim
            freundHeim();
            const auto da = int(std::count_if(platz.begin(), platz.end(), [](auto& q) { return q.dabei; }));
            const int soll = mini >= 0 || arena ? 0 : plan.nummer == "W-6" ? 4 : plan.wolke ? 3 : plan.nummer >= "7-1" && plan.nummer < "S" ? 2 : 0;  // in den Wolken zu dritt, im Finale zu viert
            for (int n = da; da && n < soll; n++)
                for (int i = 0; i < 4; i++)
                    if (!platz[i].dabei) {
                        int held = 0;
                        while (std::any_of(platz.begin(), platz.end(), [&](auto& q) { return q.dabei && q.held == held; })) held++;
                        platz[i] = {true, true, true, held}, freunde[size_t(i)] = true;
                        break;
                    }
            if (mini >= 0) plan.laenger(minis[size_t(mini)].platz, int(stufe));  // schwerer heißt auch länger
            viewBuehne(&plan);
            const Stufe gilt = plan.wolke ? Stufe::Hardcore : stufe;  // die Wolken haben nur eine Stufe, ohne Schutzengel
            aufnahme::Start s;  // alles, was außer den Tasten zählt, steht hier drin und nur hier: Sonst läuft eine Aufnahme anders ab
            s.fassung = PF_FASSUNG, s.zeit = aufnahme::uhrzeit(), s.level = plan.nummer, s.stufe = int(gilt), s.saat = uint32_t(jetzt * 1000) | 1;
            s.platz = mini >= 0 ? minis[size_t(mini)].platz : -1;
            if (arena) {
                s.arena = true, s.arenaPlatz = arenaPlatzVon(plan, arenaPlatz), arenaVor = st.arena(int(stufe)), arenaLief = arenaPlatz * 10 + arenaLeben;
                if (arenaPlatz) s.arenaLeben = arenaLeben;
            }
            s.lernt = mini < 0 && !arena ? st.gelernt() : 0;
            s.taschen = mini < 0, s.neuland = mini < 0 && !arena && !st.geschafft(plan.nummer), s.edel = st.torStand(0).offen && mini < 0, s.lohn = mini < 0 && !arena && st.geschafft("W-6");
            for (int i = 0; i < 4; i++) {
                if (!platz[i].dabei) continue;
                auto& m = s.wer[size_t(i)];
                const bool computer = platz[i].computer;
                m.held = platz[i].held, m.geraet = computer ? 0 : k[i].geraet, m.computer = computer, m.gold = st.goldTraegt(m.held);
                m.engel = platz[i].engel && gilt != Stufe::Hardcore && !plan.wolke;
                if (!computer) st.platz[i].held = platz[i].held;
                m.waffe = computer ? (plan.nummer == "1-1" ? -1 : i % 3) : st.waffe(i);  // aus der Rüstkammer
                if (!computer) m.waffen = st.waffen(m.held);
                if (arena && arenaPlatz) m.pfad = st.arenaPfad(int(stufe), stand::Stand::wegNummer(m.held, int(std::count_if(platz.begin(), platz.begin() + i, [&](auto& q) { return q.dabei && q.held == m.held; }))));
                if (arena)  // in der Arena zählt ein eigener Rucksack, der aus dem Abenteuer bleibt zu
                    m.tasche[0] = 1;
                else if (!computer && s.taschen) {
                    auto& t = st.platz[i];
                    if (!st.geschafft("1-1")) t.tasche[0] = std::max(t.tasche[0], 1);  // einer zum Kennenlernen, danach muss man ihn finden
                    m.tasche = t.tasche, m.item = t.item;
                    for (size_t n = 0; n < t.mit.size(); n++) m.mit[n] = t.mit[n] < 0 ? -2 : t.mit[n];
                }
                if (s.edel) m.steine = st.stufen(m.held);  // auch die Computerfreunde
            }
            edelGut = geerntet = 0;
            aufnahme::aufstellen(w, werte, plan, s);
            smileyFrage = false, smileyAb = -1, smileyWar = w.kampf;
            if (st.wunsch.aufnahme && !echt && !amZiel && !abPlatz) pfOrdner(rolle.substr(0, rolle.size() - 1)), band.beginne(rolle, s, w);
            if (amZiel && !arena && mini < 0)
                for (int i = 0; i < 4; i++)
                    w.sp[i].pos = plan.ziel - V2{8.f - i, 0}, w.kampfZahl = int(plan.kampf.size());
            if (amZiel && !arena && w.karren.da) {  // der Karren kommt mit, der Weg ist frei
                w.karren.pos = plan.ziel - V2{9, 0}, w.karren.nr = int(plan.weg.size()) - 1;
                for (auto& d : w.dinge)
                    if (d.art == DA::Haufen || d.art == DA::Busch) d.fertig = true, d.t = 99;
            }
            if (amZiel && !arena)  // die Leute aus dem Dorf auch
                for (auto& d : w.dinge)
                    if (d.art == DA::Bewohner) d.fertig = true, d.nr = w.gesammelt++, d.pos = w.sp[0].pos;
            if (abPlatz > 0 && !arena && mini < 0 && abPlatz <= int(plan.kampf.size())) {
                w.wegNr = plan.wegBis(abPlatz - 1);
                const V2 o = w.wegNr > 0 ? plan.weg[size_t(w.wegNr - 1)] : plan.start;  // letzter Wegpunkt vor diesem Kampfplatz
                w.kampfZahl = abPlatz - 1;
                if (w.karren.da) w.karren.pos = o, w.karren.nr = w.wegNr;
                for (int i = 0; i < 4; i++) w.sp[i].pos = o + V2{0, i * .8f - 1.2f}, w.imFeld(w.sp[i].pos, .5f);
            }
            viewEreignisse(w);
            viewKamera(w, true);
            pause = frage = tauscht = false;
            tafel = 0, tafelPlatz = -1;
            gefragt = -1;
            hilfe = mini < 0 && st.wunsch.hilfen == 0;  // die Minispiele haben ihre eigene Tafel
            frisch.clear();
            rest = siegZeit = verlorenZeit = 0;
            seite = 0;
            seiteAb = jetzt;
        };
        auto zumMenue = [&] {
            freundHeim();
            wo = Bildschirm::Menue;
            mini = -1;
            viewBuehne(&alleLevel.at("1-1"));  // hinter dem Menü immer die Wiese
            for (auto& p : platz)
                if (!p.computer) p.bereit = false;
        };
        // ---------- Testmodus ----------
        {
            static constexpr int FOLGE[8] = {0, 0, 1, 1, 2, 2, 3, 3};  // X X A A B B Y Y
            const bool imSpiel = wo == Bildschirm::Spiel, geht = wo != Bildschirm::Messung && wo != Bildschirm::Optionen;
            bool auf = false;
            for (int i = 0; i < 4 && geht && !testAuf; i++) {
                const auto beide = [](const Knoepfe& q) { return q.spiel.fix && q.spiel.renn; };
                if (!beide(k[i])) {
                    testFolge[size_t(i)] = 0;
                    continue;
                }
                engelTaste[size_t(i)] = false;  // gleich sieht das Menü beide Tasten als losgelassen
                const bool neuDa[4] = {neu(i, X), neu(i, A), neu(i, B), neu(i, Y)};
                for (int t = 0; t < 4; t++)
                    if (neuDa[t]) testFolge[size_t(i)] = FOLGE[testFolge[size_t(i)]] == t ? testFolge[size_t(i)] + 1 : t == 0;
                if (testFolge[size_t(i)] == 8 || (echt && (!imSpiel || pause) && !beide(a[i]))) auf = true, testFolge[size_t(i)] = 0;
                if (!imSpiel || pause) k[i] = a[i] = ruhe(k[i]);  // die Folge soll im Menü nichts auslösen
            }
            if (auf) {
                testAuf = true, test.zeile = 0;
                if (!echt) ernten(), sichern(), echt = st, echtPlatz = platz, echtStufe = stufe, test.an = {}, test.an[T_ZAHLEN] = true;
                if (imSpiel) pause = true;
                ton::spiel(ton::K::Kombi, .8f);
                for (int i = 0; i < 4; i++) k[i] = a[i] = ruhe(k[i]);
            }
            if (testAuf) {
                const bool level = imSpiel && w.level && !arena && mini < 0 && !w.gewonnen && !w.verloren;
                int boss = -1;
                for (size_t n = 0; level && n < plan.kampf.size(); n++)
                    if (plan.kampf[n].boss != BA::Keiner) boss = int(n);
                test.geht.fill(true);
                const int naechster = w.kampfZahl + (w.kampf >= 0);  // kampfZahl zählt die geschafften
                test.geht[T_KAMPF] = level && naechster < int(plan.kampf.size()), test.geht[T_BOSS] = level && boss >= 0, test.geht[T_ZIEL] = level;
                const auto hoch = [](const Knoepfe& q) { return q.spiel.weg.z < -.5f || q.spiel.kreuz == 0; };
                const auto runter = [](const Knoepfe& q) { return q.spiel.weg.z > .5f || q.spiel.kreuz == 2; };
                const int vor = test.zeile;
                test.zeile = (test.zeile + einer(runter) + (TESTZEILEN - 1) * einer(hoch)) % TESTZEILEN;
                if (vor != test.zeile) ton::spiel(ton::K::Knopf, .6f);
                if (einer(B) || einer(P)) testAuf = false;
                else if (einer(A) && !test.geht[size_t(test.zeile)]) ton::spiel(ton::K::Leer);
                else if (einer(A)) {
                    ton::spiel(ton::K::Bereit, .8f);
                    auto& an = test.an[size_t(test.zeile)];
                    if (test.zeile <= T_OFFEN) an = !an;
                    if (test.zeile == T_OFFEN) {
                        if (an) for (auto& q : karte.stationen) st.allesOffen(q.nummer);
                        else st.level = echt->level, st.tor = echt->tor, st.diamanten = echt->diamanten, st.best = echt->best, st.alleKleider = echt->alleKleider;
                    } else if (test.zeile == T_KAMPF || test.zeile == T_BOSS || test.zeile == T_ZIEL) {
                        const int platzWar = abPlatz;
                        const bool zielWar = amZiel;
                        abPlatz = test.zeile == T_KAMPF ? naechster + 1 : test.zeile == T_BOSS ? boss + 1 : 0, amZiel = test.zeile == T_ZIEL;
                        start(), abPlatz = platzWar, amZiel = zielWar, hilfe = testAuf = false;
                    } else if (test.zeile == T_AUS) {
                        const auto wunsch = st.wunsch;
                        st = *echt, st.wunsch = wunsch, echt.reset(), test.an = {}, testAuf = false, w.schummel = {}, w.edel = false;
                        if (wo != Bildschirm::Menue) zumMenue();
                        stufe = echtStufe; kleidMerken();
                        for (int i = 0; i < 4; i++)
                            if (!platz[i].computer && !echtPlatz[i].computer) {  // Held, Kleid und Schutzengel wie vorher. Wer inzwischen dazukam, bleibt dabei
                                const bool dabei = platz[i].dabei;
                                platz[i] = echtPlatz[i], platz[i].dabei = dabei, platz[i].bereit = false;
                            }
                    }
                }
                if (!testAuf && imSpiel) pause = tauscht = false;
                for (int i = 0; i < 4; i++) {
                    k[i] = a[i] = ruhe(k[i]);
                    if (!testAuf) w.sp[i].vorher = roh[i].spiel;
                }
            }
            auto& s = w.schummel;
            s.heil = echt && test.an[T_HEIL], s.stark = echt && test.an[T_STARK], s.items = echt && test.an[T_ITEMS], s.sterne = echt && test.an[T_STERNE];
            for (int i = 0; i < 4 && wo == Bildschirm::Spiel; i++) {
                if (s.sterne) w.sp[i].energie = 100;
                if (s.items && w.taschen && w.sp[i].aktiv)
                    for (auto& n : w.sp[i].tasche) n = std::max(n, 1);
            }
        }
        auto zuOptionen = [&] {
            optZurueck = wo, wo = Bildschirm::Optionen, seiteAb = jetzt;
            optZeile = 0, optKonto = konto, neuFrage = false;
            optStand.clear();
            for (int i = 0; i < int(konten.size()) && optZurueck != Bildschirm::Spiel; i++) {
                if (zumTesten(i)) {
                    optStand.push_back({false, "Hier ist alles offen, mit vielen Diamanten."});
                    continue;
                }
                stand::Ablage q{ordner(i)};
                const stand::Stand s = i == konto ? st : q.lade();
                int l = 0;
                for (auto& [n, x] : s.level) l += x.geschafft;
                optStand.push_back({!s.zaehler, !s.zaehler ? "Noch leer." : TextFormat("%d Level geschafft, %d Notenblätter.", l, s.noten())});
            }
        };
        auto zurArena = [&] {
            wo = Bildschirm::Arena, seiteAb = jetzt;
        };
        auto zurAuswahl = [&] { wo = Bildschirm::Spiele, mini = -1, seiteAb = jetzt; };
        auto minispielLos = [&](int n) { mini = n, waehle(minis[size_t(n)].level), start(), wo = Bildschirm::Spiel; };
        auto zurKarte = [&] {
            freundHeim();
            wo = Bildschirm::Karte;
            mini = -1, modus = 0, arena = false;  // ab hier ist es sicher das Abenteuer
            viewBuehne(&karte.plan);
            karteNeu = true;
            for (int i = 0; i < 4; i++) viewGold[i] = st.goldTraegt(platz[i].held);
            if (st.torPruefen()) torAb = jetzt, sichern(), ton::spiel(ton::K::Motiv);
        };
        auto ruesten = [&] {  // im Dorf: Waffe und Kraftsteine anlegen, damit man beides an der Puppe ausprobieren kann
            for (int i = 0; i < 4; i++) {
                auto& p = w.sp[i];
                if (!platz[i].dabei || platz[i].computer) continue;
                st.platz[i].held = platz[i].held;
                p.waffen = st.waffen(platz[i].held), p.lernt = st.gelernt();
                if (const int g = st.waffe(i); g >= 0) p.gelernt = true, p.wahl = g, p.kombo = p.ladung = 0, p.voll = p.halten = false;
                w.steineTragen(i, st.stufen(platz[i].held));
                p.gold = st.goldTraegt(platz[i].held);
            }
        };
        auto insDorf = [&] {
            wo = Bildschirm::Dorf;
            dorfPlanJetzt = dorfJetzt(st);
            dorfBild = dorfStand(st);
            viewBuehne(&dorfPlanJetzt);
            std::array<int, 4> h;
            for (int i = 0; i < 4; i++) h[i] = platz[i].dabei ? platz[i].held : -1;
            w.starteLevel(werte, dorfPlanJetzt, Stufe::Leicht, h, uint32_t(jetzt * 1000) | 1);
            for (int i = 0; i < 4; i++) {
                w.sp[i].computer = platz[i].computer;
                w.sp[i].vorher = k[i].spiel;
            }
            ruesten();
            viewKamera(w, true);
            rest = 0, seiteAb = jetzt;
        };
        auto menschen = [&] { return int(std::count_if(platz.begin(), platz.end(), [](auto& p) { return p.dabei && !p.computer; })); };
        auto gelernt = [&] {  // die Waffe merken: nach dem Level, aus der Pause und vom Üben an der Puppe
            for (int i = 0; i < 4; i++)
                if (platz[i].dabei && !platz[i].computer && w.sp[i].gelernt)
                    st.platz[i].wahl[platz[i].held] = w.sp[i].wahl;
        };
        // ---------- Rüstkammer ----------
        auto tauschGeht = [&] {  // Waffenwahl in der Pause: im Abenteuer einmal je Level, in der Arena zwischen zwei Karten
            if (mini >= 0 || !w.level || w.gewonnen || w.verloren || (arena && w.kampf >= 0)) return false;
            for (int i = 0; i < 4; i++)
                if (platz[i].dabei && !platz[i].computer && w.sp[i].gelernt && w.sp[i].held != Held::Schnitzer && w.sp[i].waffen > 1) return true;
            return false;
        };
        auto kammerBild = [&] {  // alles aus dem Spielstand, die Zeiger bleiben, wo sie sind
            kammer.gelernt = st.gelernt(), kammer.plaetze = st.plaetze(), kammer.stufe = st.steine;
            for (int n = 0; n <= KOSTUEME; n++) kammer.frei[size_t(n)] = st.kleidFrei(n);
            kammer.goldDa = 0;
            for (int t = 0; t < stand::GOLDTEILE; t++) kammer.goldDa |= int(st.goldDa(t)) << t;
            for (int i = 0; i < 4; i++) {
                auto& p = kammer.p[size_t(i)];
                const auto& q = st.platz[i];
                p.dabei = platz[i].dabei, p.computer = platz[i].computer, p.held = platz[i].held;
                if (!p.dabei) continue;
                p.gold = viewGold[i] = st.goldTraegt(p.held);
                if (p.computer) {  // nur zum Ansehen
                    p.waffe = i % 3, p.waffen = 3, p.traegt = {-1, -1, -1}, p.mit = {-1, -1}, p.tasche = {}, p.kostuem = 0;
                    continue;
                }
                p.waffen = st.waffen(p.held), p.traegt = st.traegt[size_t(p.held)], p.mit = q.mit, p.tasche = q.tasche, p.kostuem = platz[i].kostuem;
                if (!kammer.nurWaffe) p.waffe = std::max(0, st.waffe(i));
            }
        };
        auto kammerAuf = [&](Bildschirm zurueck, bool nurWaffe) {
            dorfBild.lied = -1;  // die Spieluhr hört auf, sonst tanzen danach alle ohne Lied
            for (int i = 0; i < 4; i++) st.platz[i].held = platz[i].dabei && !platz[i].computer ? platz[i].held : st.platz[i].held;
            kammer = {}, kammer.nurWaffe = nurWaffe, kammer.arenaPause = nurWaffe && arena;
            kammerBild();
            if (nurWaffe) {
                tauscht = true;
                for (int i = 0; i < 4; i++) {
                    auto& p = kammer.p[size_t(i)];
                    p.waffe = w.sp[i].wahl, p.verbraucht = w.sp[i].getauscht && !w.waffenRuhe(), p.fertig = p.dabei && (p.computer || w.sp[i].held == Held::Schnitzer);
                }
            } else {
                kammerZurueck = zurueck, wo = Bildschirm::Kammer, st.gesehen = st.kleider();
                if (zurueck != Bildschirm::Dorf) dorfPlanJetzt = dorfJetzt(st), viewBuehne(&dorfPlanJetzt);  // umgezogen wird immer im Dorf
            }
            seiteAb = jetzt, ton::spiel(ton::K::Truhe, .7f);
        };
        auto kammerSchritt = [&] {  // Eingaben aller Spieler, jeder in seinem Feld. Ja: alle sind fertig
            auto re = [](const Knoepfe& q) { return q.spiel.weg.x > .5f || q.spiel.kreuz == 1; };
            auto li = [](const Knoepfe& q) { return q.spiel.weg.x < -.5f || q.spiel.kreuz == 3; };
            auto hoch = [](const Knoepfe& q) { return q.spiel.weg.z < -.5f || q.spiel.kreuz == 0; };
            auto runter = [](const Knoepfe& q) { return q.spiel.weg.z > .5f || q.spiel.kreuz == 2; };
            if (jetzt - seiteAb < .3) return false;
            bool alle = true;
            for (int i = 0; i < 4; i++) {
                auto& p = kammer.p[size_t(i)];
                if (!p.dabei || p.computer || fort[i] > .5 || abgegeben[i]) continue;  // auf den, der aufgehört hat, wartet keiner
                const int quer = neu(i, re) - neu(i, li), laengs = kammer.nurWaffe ? 0 : neu(i, runter) - neu(i, hoch);
                const bool a_ = neu(i, A), b_ = neu(i, B);
                if (p.fertig) {
                    if ((quer || laengs || a_) && !(kammer.nurWaffe && p.held == int(Held::Schnitzer))) p.fertig = false, ton::spiel(ton::K::Knopf, .6f);
                } else if (b_)
                    p.fertig = true, ton::spiel(ton::K::Bereit, .7f);
                else if (laengs)
                    p.zeile = std::clamp(p.zeile + laengs, 0, kammer.goldDa ? 4 : 3), ton::spiel(ton::K::Knopf, .6f);
                else if (p.zeile == 0 && (quer || a_)) {
                    const int hin = a_ ? (p.waffe + 1) % std::max(1, p.waffen) : p.waffe + quer;
                    if (p.held == int(Held::Schnitzer) || p.verbraucht || hin < 0 || hin >= p.waffen || hin == p.waffe) ton::spiel(ton::K::Leer);
                    else {
                        p.waffe = hin, ton::spiel(ton::K::Wandel, .7f);
                        if (!kammer.nurWaffe) st.platz[i].wahl[size_t(p.held)] = hin;
                    }
                } else if (p.zeile == 1 && a_) {
                    const int ging = st.anlegen(p.held, p.stein);
                    ton::spiel(ging == 1 ? ton::K::Bereit : ging ? ton::K::Blatt : ton::K::Leer);
                } else if (p.zeile == 1 && quer && kammer.plaetze)
                    p.stein = (p.stein + quer + KRAFTSTEINE) % KRAFTSTEINE, ton::spiel(ton::K::Knopf, .6f);
                else if (p.zeile == 2 && a_)
                    ton::spiel(st.packe(i, p.item) ? ton::K::Bereit : ton::K::Blatt);
                else if (p.zeile == 2 && quer)
                    p.item = (p.item + quer + ITEMS) % ITEMS, ton::spiel(ton::K::Knopf, .6f);
                else if (p.zeile == 3 && (quer || a_)) {
                    auto& kleid = st.platz[i].kleid[size_t(p.held)];
                    const int war = p.kostuem, um = quer < 0 ? KOSTUEME : 1;
                    kleid = war;
                    do kleid = (kleid + um) % (KOSTUEME + 1);
                    while (!st.kleidFrei(kleid));
                    platz[i].kostuem = viewKostuem[i] = kleid;
                    ton::spiel(kleid != war ? ton::K::Wandel : ton::K::Leer, .7f);
                }
                else if (p.zeile == 4 && quer)
                    p.teil = (p.teil + quer + stand::GOLDTEILE) % stand::GOLDTEILE, ton::spiel(ton::K::Knopf, .6f);
                else if (p.zeile == 4 && a_) {
                    const bool da = st.goldDa(p.teil);
                    if (da) st.goldAus[size_t(p.held)] ^= 1 << p.teil;
                    ton::spiel(!da ? ton::K::Leer : st.goldTraegt(p.held) >> p.teil & 1 ? ton::K::Bereit : ton::K::Blatt);
                }
                alle &= p.fertig;
            }
            kammerBild();
            return alle || einer(P);
        };
        auto blaettern = [&](const std::vector<Seite>& b, Bildschirm danach) {
            if (einer(P) || b.empty())
                seite = int(b.size());
            else if (einer(A) && jetzt - seiteAb > .5)  // nicht zwei Seiten auf einmal
                seite++, seiteAb = jetzt;
            if (seite >= int(b.size())) {
                wo = danach;
                seite = 0;
                seiteAb = jetzt;
                viewKamera(w, true);
                return;
            }
            viewBuch(b[seite], seite, int(b.size()), float(jetzt - seiteAb), e);
        };
        rechnen = GetTime() - jetzt;
        BeginDrawing();
        if (wo == Bildschirm::Titel) {
            pfHaelften();
            const double war = titelZeit;
            titelZeit += std::min(dt, .1);  // das Laden davor zählt nicht mit
            struct Laut { double ab; ton::K klang; float laut; };
            static const Laut LAUT[] = {{.61, ton::K::Pluff, .8f}, {1.61, ton::K::Klonk, .7f}, {1.75, ton::K::SchwungGross, .9f}, {2.05, ton::K::Staub, .9f}, {2.1, ton::K::Aufstieg, .8f}};
            for (auto& q : LAUT)
                if (war < q.ab && titelZeit >= q.ab) ton::spiel(q.klang, q.laut);
            bool da = false;
            for (auto& q : k) da |= q.da;
            viewTitel(e, float(titelZeit), da ? 1 : 0);
            bool los = einer(B) || einer(X) || einer(Y) || einer(P);
            for (int i = 0; i < 4; i++)
                if (neu(i, A)) platz[i] = {true, false, false, st.platz[i].held, st.platz[i].engel}, los = true;
            if (los && titelZeit < 3)
                titelZeit = 3, los = false;  // der erste Druck springt ans Ende der Bewegung
            if (los) wo = Bildschirm::Menue, ton::spiel(ton::K::Knopf);
        } else if (wo == Bildschirm::Menue) {
            pfHaelften();
            auto frei = [&](int h) { return arena || st.frei(h); };  // in der Arena darf man jeden ausprobieren
            bool optAuf = false, erfAuf = false;
            if (waehlt >= 0 && !platz[size_t(waehlt)].computer) waehlt = -1;  // inzwischen sitzt dort ein Mensch
            // Ein Held, den noch keiner hat, ab h in Richtung d
            auto naechsterHeld = [&](int h, int d, int platzNr) {
                for (int v = 0; v < HELDEN; v++, h = (h + d) % HELDEN) {
                    bool belegt = !frei(h);
                    for (int n = 0; n < 4; n++) belegt |= n != platzNr && platz[size_t(n)].dabei && platz[size_t(n)].held == h;
                    if (!belegt) break;
                }
                return h;
            };
            auto letzterComputer = [&] {  // den nimmt B als Nächstes wieder weg
                for (int n = 3; n >= 0; n--)
                    if (platz[size_t(n)].dabei && platz[size_t(n)].computer) return n;
                return -1;
            };
            for (int i = 0; i < 4; i++) {
                auto& p = platz[i];
                if (p.dabei && !p.computer && fort[i] > 1)
                    p = {};  // Controller weg: Platz frei, sonst wartet das Menü ewig
                auto re = [](const Knoepfe& q) { return q.spiel.weg.x > .5f || q.spiel.kreuz == 1; };
                auto li = [](const Knoepfe& q) { return q.spiel.weg.x < -.5f || q.spiel.kreuz == 3; };
                // Y: noch ein Computerfreund. Sind alle Plätze voll, reihum den nächsten ansehen
                auto noch = [&] {
                    int leer = -1;
                    for (int n = 3; n >= 0; n--)
                        if (!platz[size_t(n)].dabei && (n != chef || leer < 0)) leer = n;  // den eigenen Platz nur, wenn sonst keiner frei ist
                    if (leer >= 0) {
                        platz[size_t(leer)] = {true, true, true, naechsterHeld(leer % HELDEN, 1, leer)};
                        waehlt = leer;
                        return;
                    }
                    for (int n = waehlt + 1; n < 4; n++)
                        if (platz[size_t(n)].computer) {
                            waehlt = n;
                            return;
                        }
                    waehlt = -1;
                };
                if (i == chef && waehlt >= 0) {  // er sucht aus, wer mitkommt. Sein eigener Held bleibt derweil stehen
                    auto& q = platz[size_t(waehlt)];
                    for (int d : {neu(i, re) ? 1 : 0, neu(i, li) ? HELDEN - 1 : 0})
                        if (d) q.held = naechsterHeld((q.held + d) % HELDEN, d, waehlt), ton::spiel(ton::K::Knopf);
                    if (neu(i, A)) waehlt = -1, ton::spiel(ton::K::Knopf);
                    else if (neu(i, B)) q = {}, waehlt = letzterComputer(), ton::spiel(ton::K::Knopf);
                    else if (neu(i, Y)) noch();
                    continue;
                }
                if (p.dabei && !p.computer && !p.bereit) {
                    for (int d : {neu(i, re) ? 1 : 0, neu(i, li) ? HELDEN - 1 : 0})
                        if (d) do
                                p.held = (p.held + d) % HELDEN;
                            while (!frei(p.held));
                }
                if (i == chef && neu(i, A) && modus >= M_ERFOLGE)
                    (modus == M_ERFOLGE ? erfAuf : optAuf) = true;
                else if (neu(i, A)) {
                    if (!p.dabei || p.computer) {
                        p = {true, false, false, st.platz[i].held, st.platz[i].engel};
                    } else
                        p.bereit = true;
                }
                if (neu(i, B)) {
                    if (p.computer)
                        p = {};
                    else if (p.bereit)
                        p.bereit = false;
                    else if (i == chef && letzterComputer() >= 0)  // erst die Computerfreunde, dann man selbst
                        platz[size_t(letzterComputer())] = {}, ton::spiel(ton::K::Knopf);
                    else
                        p.dabei = false;
                }
                auto hoch = [](const Knoepfe& q) { return q.spiel.weg.z < -.6f || q.spiel.kreuz == 0; };
                auto runter = [](const Knoepfe& q) { return q.spiel.weg.z > .6f || q.spiel.kreuz == 2; };
                if (i == chef) modus = (modus + neu(i, runter) + (MENUE - 1) * neu(i, hoch)) % MENUE, arena = modus == M_ARENA;
                else if (neu(i, runter) || neu(i, hoch) || neu(i, X) || neu(i, Y)) chefSagt = 1.6;
                // Schutzengel erst beim Loslassen und nur mit der Taste allein: L+R und SL+SR trennen und verbinden Hälften
                bool r = k[i].schulterR, l = k[i].schulterL;
                if (r && !a[i].schulterR) engelTaste[i] = true;
                if (l || !k[i].da) engelTaste[i] = false;
                if (!r) {
                    if (engelTaste[i] && p.dabei && !p.computer) p.engel = !p.engel;
                    engelTaste[i] = false;
                }
                if (i == chef && neu(i, X)) stufe = Stufe((int(stufe) + 1) % STUFEN);
                if (i == chef && neu(i, Y)) noch();
                if (neu(i, P)) {
                    bool jemand = false;
                    for (auto& q : platz) jemand |= q.dabei;
                    if (!jemand) ende = true;
                }
            }
            bool minus = false;
            for (auto& q : k) minus |= M(q);
            mHalten = minus ? mHalten + dt : 0;
            if (mHalten > 5) mHalten = 0, messung();  // nur für uns, steht deshalb nirgends
            for (int i = 0; i < 4; i++)               // erst hier steht fest, ob alle ins Abenteuer wollen
                if (!frei(platz[i].held)) platz[i].held = i % 3, platz[i].bereit &= platz[i].computer;
            int mensch = 0;
            bool alle = true;
            for (auto& p : platz)
                if (p.dabei) {
                    mensch += !p.computer;
                    alle &= p.bereit;
                }
            if (optAuf)
                zuOptionen();
            else if (erfAuf)
                wo = Bildschirm::Erfolge, seiteAb = jetzt, erReiter = erOben = 0, ton::spiel(ton::K::Knopf);
            else if (wo == Bildschirm::Menue && mensch && alle && modus < M_ERFOLGE) {
                for (int i = 0; i < 4; i++)
                    if (platz[i].dabei && !platz[i].computer)
                        st.platz[i].held = platz[i].held, st.platz[i].engel = platz[i].engel;
                sichern();
                if (arena)
                    zurArena();
                else if (modus == M_SPIELE)
                    zurAuswahl();
                else
                    zurKarte();
            }
            if (wo == Bildschirm::Menue) {
                std::array<bool, 4> da;
                for (int i = 0; i < 4; i++) da[i] = k[i].da;
                viewMenue(platz, stufe, "Abenteuer: " + karte.name, modus, da, e, float(jetzt), waehlt);
            }
        } else if (wo == Bildschirm::Karte) {
            auto f = felder(st);
            for (auto& q : f) q.frisch = karteNeu && frisch == q.nummer + " " + q.name;
            if (karteNeu) frisch.clear();
            auto re = [](const Knoepfe& q) { return q.spiel.weg.x > .5f || q.spiel.kreuz == 1; };
            auto li = [](const Knoepfe& q) { return q.spiel.weg.x < -.5f || q.spiel.kreuz == 3; };
            int davor = station;
            while (station && !f[size_t(station)].offen) station--;
            const int schritt = karteNeu ? 0 : einer(re) - einer(li);
            if (schritt && station + schritt >= 0 && station + schritt < int(f.size())) {
                if (f[size_t(station + schritt)].offen) station += schritt;
                else schlossAb = jetzt, ton::spiel(ton::K::Leer);  // an einem Schloss kommt niemand vorbei
            }
            if (station != davor) ton::spiel(ton::K::Knopf, .6f), schlossAb = -9;
            const bool offenesDorf = st.geschafft("1-1");
            viewKarte(karte, f, station, platz, e, float(jetzt), float(std::min(dt, .1)), karteNeu,
                      !offenesDorf                ? 0
                      : st.kleider() > st.gesehen ? 2
                                                  : 1, float(jetzt - schlossAb), float(jetzt - torAb));
            bool los = !karteNeu && einer(A), weg = !karteNeu && einer(B), dorf = !karteNeu && offenesDorf && einer(Y), ruest = !karteNeu && offenesDorf && einer(R);
            karteNeu = false;
            if (weiter) weiter = false, station += station + 1 < int(f.size()) && f[size_t(station) + 1].offen;  // vom geschafften Level zum nächsten laufen
            if (weg)
                zumMenue();
            else if (dorf)
                insDorf();
            else if (ruest)
                kammerAuf(Bildschirm::Karte, false);
            else if (los && f[station].offen) {
                waehle(f[station].nummer);
                st.zuletzt = f[station].nummer;
                start();
                wo = Bildschirm::Vorher;
            }
        } else if (wo == Bildschirm::Erfolge) {
            auto re = [](const Knoepfe& q) { return q.spiel.weg.x > .5f || q.spiel.kreuz == 1; };
            auto li = [](const Knoepfe& q) { return q.spiel.weg.x < -.5f || q.spiel.kreuz == 3; };
            auto hoch = [](const Knoepfe& q) { return q.spiel.weg.z < -.5f || q.spiel.kreuz == 0; };
            auto runter = [](const Knoepfe& q) { return q.spiel.weg.z > .5f || q.spiel.kreuz == 2; };
            if (const int d = einer(re) - einer(li)) erReiter = (erReiter + d + ERFOLG_SEITEN) % ERFOLG_SEITEN, erOben = 0, ton::spiel(ton::K::Knopf, .6f);
            const auto b0 = erfolge(minis, st, erReiter);
            bool h = false, r = false;
            for (auto& q : k) h |= hoch(q), r |= runter(q);
            int schritt = einer(runter) - einer(hoch);
            const double davor = erHalten;
            erHalten = h != r ? erHalten + dt : 0;  // gehalten läuft es weiter
            if (!schritt && erHalten > .4 && int(erHalten / .08) != int(davor / .08)) schritt = r ? 1 : -1;
            const int neuOben = std::clamp(erOben + schritt, 0, std::max(0, int(b0.zeilen.size()) - ERFOLG_ZEILEN));
            if (neuOben != erOben) erOben = neuOben, ton::spiel(ton::K::Tick, .35f);
            auto b = b0;
            b.oben = erOben;
            viewErfolge(b, float(jetzt));
            if (jetzt - seiteAb > .3 && einer(B)) zumMenue();
        } else if (wo == Bildschirm::Spiele) {
            const auto f = spielFelder(minis, st);
            const int n = int(f.size()), davor = miniWahl;
            auto re = [](const Knoepfe& q) { return q.spiel.weg.x > .5f || q.spiel.kreuz == 1; };
            auto li = [](const Knoepfe& q) { return q.spiel.weg.x < -.5f || q.spiel.kreuz == 3; };
            auto hoch = [](const Knoepfe& q) { return q.spiel.weg.z < -.5f || q.spiel.kreuz == 0; };
            auto runter = [](const Knoepfe& q) { return q.spiel.weg.z > .5f || q.spiel.kreuz == 2; };
            miniWahl = std::clamp(miniWahl + einer(re) - einer(li), 0, n - 1);
            if (einer(runter)) miniWahl = std::min(miniWahl + 4, n - 1);
            if (einer(hoch) && miniWahl >= 4) miniWahl -= 4;
            if (miniWahl != davor) ton::spiel(ton::K::Knopf, .6f);
            viewSpiele(f, miniWahl, float(jetzt));
            const bool waehlt = jetzt - seiteAb > .3 && einer(A);
            int los = -1;
            if (!waehlt && einer(Y)) {  // Überraschung: irgendeins, nur nicht dasselbe noch einmal
                std::vector<int> frei;
                for (int i = 0; i < n; i++)
                    if (f[size_t(i)].offen && i != davor) frei.push_back(i);
                if (!frei.empty()) los = miniWahl = frei[size_t(GetRandomValue(0, int(frei.size()) - 1))];
            }
            if (jetzt - seiteAb > .3 && einer(B))
                zumMenue();
            else if (waehlt && f[size_t(miniWahl)].offen)
                wo = Bildschirm::SpielStufen, seiteAb = jetzt, ton::spiel(ton::K::Knopf);
            else if (los >= 0)
                minispielLos(los);
            else if (waehlt)
                ton::spiel(ton::K::Leer);
        } else if (wo == Bildschirm::SpielStufen) {  // leicht, mittel, schwer oder Hardcore: jedes Spiel hat vier Fassungen
            const auto f = spielFelder(minis, st);
            auto hoch = [](const Knoepfe& q) { return q.spiel.weg.z < -.5f || q.spiel.kreuz == 0; };
            auto runter = [](const Knoepfe& q) { return q.spiel.weg.z > .5f || q.spiel.kreuz == 2; };
            const int davor = int(stufe);
            stufe = Stufe(std::clamp(davor + einer(runter) - einer(hoch), 0, STUFEN - 1));
            if (int(stufe) != davor) ton::spiel(ton::K::Knopf, .6f);
            viewSpielStufen(f[size_t(miniWahl)], stufe, float(jetzt));
            if (jetzt - seiteAb > .3 && einer(B))
                wo = Bildschirm::Spiele, seiteAb = jetzt;
            else if (jetzt - seiteAb > .3 && einer(A))
                minispielLos(miniWahl);
        } else if (wo == Bildschirm::SpielErgebnis) {
            for (rest = std::min(rest + dt, .1); rest >= 1. / TAKT; rest -= 1. / TAKT) w.tick({}), viewTakt(w);
            const auto& m = minis[size_t(mini)];
            viewSpielErgebnis(w, e, float(jetzt - seiteAb), int(m.art), st.wert(wertName(m.art), int(stufe)), miniNeu);
            viewErnte(geerntet, st.diamanten, float(jetzt - seiteAb)), viewNeuesKleid(neuesKleid, float(jetzt - seiteAb));
            if (jetzt - seiteAb > 1.2) {
                if (einer(B))
                    sichern(), zumMenue();
                else if (einer(Y))
                    start(), wo = Bildschirm::Spiel;
                else if (einer(A))
                    zurAuswahl();
            }
        } else if (wo == Bildschirm::Optionen) {
            auto re = [](const Knoepfe& q) { return q.spiel.weg.x > .5f || q.spiel.kreuz == 1; };
            auto li = [](const Knoepfe& q) { return q.spiel.weg.x < -.5f || q.spiel.kreuz == 3; };
            auto hoch = [](const Knoepfe& q) { return q.spiel.weg.z < -.5f || q.spiel.kreuz == 0; };
            auto runter = [](const Knoepfe& q) { return q.spiel.weg.z > .5f || q.spiel.kreuz == 2; };
            const bool imSpiel = optZurueck == Bildschirm::Spiel, bereit = jetzt - seiteAb > .25;
            auto& u = st.wunsch;
            bool raus = false;
            // Im Menü ist vielleicht noch niemand beigetreten: Dort zählt jeder angeschlossene Controller
            auto mitspieler = [&](int i) { return platz[i].dabei ? !platz[i].computer : !imSpiel && k[i].da; };
            if (neuFrage) {  // erst A, dann X lange halten: So passiert es niemandem aus Versehen
                bool da = false;
                for (auto& q : k) da |= X(q);
                neuX = !da ? -1 : neuX >= 0 ? neuX + dt : einer(X) ? 0 : -1;
                if (neuX > 1.5) {
                    neuFrage = false;
                    if (ablage.neuAnfangen(st)) {
                        oeffnen(konto, st), alt = st, station = 0, frisch.clear(), ton::spiel(ton::K::Neustart);
                        zuOptionen(), optZurueck = Bildschirm::Menue, optZeile = OPTIONEN - 1;
                    } else
                        ton::spiel(ton::K::Leer);
                } else if (einer(B))
                    neuFrage = false;
            } else {
                const int zeilen = imSpiel ? OPTIONEN - 2 : OPTIONEN, dazu = einer(re) - einer(li);
                const auto davor = u;
                const bool warAn = ton::musikAn();
                const int zeileDavor = optZeile, kontoDavor = optKonto;
                optZeile = (optZeile + einer(runter) + (zeilen - 1) * einer(hoch)) % zeilen;
                if (optZeile != zeileDavor)
                    optKonto = konto;
                else if (dazu && optZeile == O_MUSIK) {
                    const int v = std::clamp((warAn ? u.musik : 0) + dazu, 0, 10);
                    ton::musikAn(v > 0), u.musik = v;
                } else if (dazu && optZeile == O_KLANG)
                    u.klang = std::clamp(u.klang + dazu, 0, 10);
                else if (dazu && optZeile == O_RUETTEL) {
                    u.ruettel = std::clamp(u.ruettel + dazu, 0, 2);
                    for (int i = 0; i < 4; i++)  // gleich spüren, wie es sich anfühlt
                        if (neu(i, re) || neu(i, li)) ruettel::still(), ruettel::stoss(i, .45f, .25f, 14);
                } else if (dazu && optZeile == O_WACKELN)
                    u.wackeln = std::clamp(u.wackeln + dazu, 0, 2);
                else if (dazu && optZeile == O_ZEICHEN)
                    u.zeichen = !u.zeichen;
                else if (dazu && optZeile == O_HILFEN)
                    u.hilfen = std::clamp(u.hilfen + dazu, 0, 2);
                else if (dazu && optZeile == O_ZAHLEN)
                    u.zahlen = std::clamp(u.zahlen + dazu, 0, 2);
                else if (dazu && optZeile == O_AUFNAHME)
                    u.aufnahme = !u.aufnahme;
                else if (optZeile == O_ENGEL && stufe != Stufe::Hardcore && !(imSpiel && plan.wolke)) {
                    for (int i = 0; i < 4; i++)
                        if (neu(i, A) && bereit && mitspieler(i)) {
                            platz[i].engel = st.platz[i].engel = !(platz[i].dabei ? platz[i].engel : st.platz[i].engel);
                            if (imSpiel) w.sp[i].engel = platz[i].engel;
                            ton::spiel(ton::K::Bereit, .7f);
                        }
                } else if (optZeile == O_STAND) {
                    const int n = int(konten.size());
                    optKonto = (optKonto + dazu + n) % n;
                    const bool mit = einer(Y) && optStand[size_t(optKonto)].first;
                    if (echt && optKonto != konto && (einer(A) || mit)) ton::spiel(ton::K::Leer);  // erst den Testmodus beenden
                    else if (optKonto != konto && bereit && (einer(A) || mit)) {
                        const bool heil = sichern();  // geht das nicht, bleibt das alte Konto offen
                        const stand::Stand jetziger = st;
                        anlegen(optKonto);
                        stand::Ablage neue{ordner(optKonto)};
                        stand::Stand s = neue.lade();
                        const int zaehler = s.zaehler;
                        if (mit) s = jetziger, s.zaehler = zaehler;
                        if (!s.zaehler && !mit)
                            for (int i = 0; i < 4; i++) s.platz[i].held = i % 3;
                        oeffnen(optKonto, s);
                        if (!s.zaehler) s.wunsch = u, s.musik = ton::musikAn(), s.stufe = int(stufe);  // Lautstärke und Co. gelten weiter
                        if (heil && (s.zaehler || neue.sichere(s)) && (zumTesten(optKonto) || schreibDatei(std::string(PF_AUSGABE) + "konto.txt", konten[size_t(optKonto)].id))) {
                            ablage = neue, st = alt = s, konto = optKonto;
                            geladen(), stationSuchen(), frisch.clear();
                            for (int i = 0; i < 4; i++) {
                                if (platz[i].computer) continue;
                                platz[i].held = st.platz[i].held, platz[i].engel = st.platz[i].engel;
                                if (!st.frei(platz[i].held)) platz[i].held = i % 3;
                            }
                            ton::spiel(ton::K::Bereit);
                            zuOptionen(), optZurueck = Bildschirm::Menue, optZeile = O_STAND;
                        } else
                            ton::spiel(ton::K::Leer), schreibe("protokoll.txt", "Konto ließ sich nicht wechseln\n");
                    }
                } else if (optZeile == O_NEU && !echt && bereit && einer(A))
                    neuFrage = true, neuX = -1, ton::spiel(ton::K::Frage);
                if (!(u == davor) || warAn != ton::musikAn() || optZeile != zeileDavor || optKonto != kontoDavor) wende(), ton::spiel(ton::K::Knopf, .6f);
                raus = bereit && einer(B);
            }
            OptBild o;
            o.zeile = optZeile, o.musik = ton::musikAn() ? u.musik : 0, o.klang = u.klang, o.wackeln = u.wackeln, o.ruettel = u.ruettel, o.zeichen = u.zeichen, o.hilfen = u.hilfen, o.zahlen = u.zahlen, o.aufnahme = u.aufnahme;
            o.imSpiel = imSpiel, o.hart = stufe == Stufe::Hardcore || (imSpiel && plan.wolke), o.platz = platz, o.konten = int(konten.size());
            for (int i = 0; i < 4; i++)
                if (!platz[i].dabei && mitspieler(i)) o.platz[i] = {true, false, false, st.platz[i].held, st.platz[i].engel};
            o.konto = konten[size_t(optZeile == O_STAND ? optKonto : konto)].name, o.anderes = optZeile == O_STAND && optKonto != konto;
            if (!imSpiel) o.leer = optStand[size_t(optKonto)].first, o.stand = optStand[size_t(optKonto)].second, o.test = zumTesten(optKonto);
            viewOptionen(o, float(jetzt));
            if (neuFrage) viewNeu(float(std::clamp(neuX / 1.5, 0., 1.)));
            if (raus) {
                sichern();
                bHalten = -1;  // B erst loslassen, sonst zählt es gleich als „Level verlassen“
                wo = optZurueck;
                for (int n = 0; n < 4; n++) w.sp[n].vorher = k[n].spiel;
            }
        } else if (wo == Bildschirm::Arena) {
            if (einer(X)) stufe = Stufe((int(stufe) + 1) % STUFEN), ton::spiel(ton::K::Knopf);
            const int halt = st.arenaWeiter(int(stufe));
            viewArena(st.arena(int(stufe)), halt ? halt / 10 / 7 * 31 + halt / 10 % 7 * 5 + 1 : 0, halt % 10, stufe, float(jetzt), st.geschafft("1-1"));
            const bool weiter = einer(A), neuAb = halt && einer(Y);
            if (jetzt - seiteAb > .3 && einer(B))
                zumMenue();
            else if (jetzt - seiteAb > .3 && (weiter || neuAb)) {
                arenaPlatz = neuAb ? 0 : halt / 10, arenaLeben = neuAb ? 0 : halt % 10;
                waehle("A"), start(), wo = Bildschirm::Spiel;
            } else if (jetzt - seiteAb > .3 && st.geschafft("1-1") && einer(R))
                kammerAuf(Bildschirm::Arena, false);
        } else if (wo == Bildschirm::Kammer) {
            const bool zu = kammerSchritt();
            viewKammer(kammer, e, float(jetzt));
            if (zu) {
                sichern(), wo = kammerZurueck, seiteAb = jetzt;
                if (wo == Bildschirm::Karte) viewBuehne(&karte.plan), karteNeu = true;
                if (wo == Bildschirm::Dorf) {
                    ruesten(), viewKamera(w, true);
                    for (int n = 0; n < 4; n++) {
                        w.sp[size_t(n)].vorher = k[n].spiel;
                        if (platz[n].dabei) viewUmziehen(w, n);
                    }
                }
            }
        } else if (wo == Bildschirm::ArenaErgebnis) {
            for (rest = std::min(rest + dt, .1); rest >= 1. / TAKT; rest -= 1. / TAKT) w.tick({}), viewTakt(w);
            viewArenaErgebnis(w, e, float(jetzt - seiteAb), st.arena(int(stufe)), arenaVor);
            viewErnte(geerntet, st.diamanten, float(jetzt - seiteAb)), viewNeuesKleid(neuesKleid, float(jetzt - seiteAb));
            if (jetzt - seiteAb > 1.5 && einer(A)) {
                if (w.gewonnen)  // endlos: dieselben Helden, von vorn, aber alle sind stärker
                    viewBuehne(&plan), pause = false, w.arenaWeiter(), kleidMerken(), siegZeit = 0, viewKamera(w, true), wo = Bildschirm::Spiel;
                else
                    zurArena();
            } else if (jetzt - seiteAb > 1.5 && einer(B)) {
                if (w.gewonnen) zurArena();
                else zumMenue();
            }
        } else if (wo == Bildschirm::Dorf) {
            std::array<bool, 4> yBelegt{};
            for (int i = 0; i < 4; i++) {
                if (!platz[i].dabei || platz[i].computer) continue;
                w.sp[i].computer = fort[i] > .5 || abgegeben[i];  // Controller weg oder abgegeben: der Computer läuft solange mit
                auto [was, nr] = w.dorfOrt(i);
                yBelegt[i] = was != DorfOrt::Nichts;
                if (!neu(i, Y) || w.sp[i].z == SZ::Rolle) continue;
                if (was == DorfOrt::Nachbar) dorfBild.satz[nr]++, ton::spiel(ton::K::Blatt);
                if (was == DorfOrt::Uhr && dorfBild.lied < 0) {
                    if (dorfBild.noten)
                        // reichen die Notenblätter fürs zweite Lied, wechseln sie sich ab
                        dorfBild.zweites = dorfBild.noten > ton::LIEDTEILE && !dorfBild.zweites, dorfBild.lied = 0,
                        ton::spiel(ton::K::Bereit), ton::musik(dorfBild.zweites ? ton::M::Lied2 : ton::M::Lied),
                        ton::vonVorn();
                    else
                        ton::spiel(ton::K::Leer);
                }
                if (was == DorfOrt::Kammer) {
                    kammerAuf(Bildschirm::Dorf, false);
                    break;
                }
                if (was == DorfOrt::Laden) dorfBild.lied = -1, laden.held = platz[i].held, laden.erklaert = !st.ladenGesehen, kaufAb = -99, wo = Bildschirm::Laden, seiteAb = jetzt, ton::spiel(ton::K::Truhe, .7f);
            }
            if (dorfBild.lied >= 0) {
                dorfBild.lied += float(dt);
                const int teile = dorfBild.zweites ? dorfBild.noten - ton::LIEDTEILE : dorfBild.noten;
                if (dorfBild.lied > ton::dauer(dorfBild.zweites ? ton::M::Lied2 : ton::M::Lied) *
                                            std::min(teile, ton::LIEDTEILE) / ton::LIEDTEILE -
                                        .1f)
                    dorfBild.lied = -1, ton::musik(ton::M::Dorf, true);  // die Feder läuft ab
            }
            rest = std::min(rest + dt, .1);
            while (rest >= 1. / TAKT) {
                rest -= 1. / TAKT;
                std::array<Eingabe, 4> in;
                for (int i = 0; i < 4; i++) {
                    in[i] = w.sp[i].computer ? dorfspieler(w, i) : k[i].spiel;
                    if (yBelegt[i] && Y(k[i])) in[i].sprung = in[i].hilf = false;  // Y redet, statt zu springen
                }
                w.tick(in);
                viewEreignisse(w);
                viewTakt(w);
                tonEreignisse(w, viewMitte());
                if (const int a = std::exchange(viewAntwort, 0)) ton::spiel(a & 1 ? ton::K::Richtig : ton::K::Daneben, a & 1 ? .8f : .6f);
                ruettel::takt(w);
            }
            viewDorf(w, e, platz, dorfBild, float(jetzt - seiteAb));
            gelernt();  // wer an der Puppe eine Waffe lieb gewinnt, nimmt sie auch mit
            if (wo == Bildschirm::Dorf && einer(P) && jetzt - seiteAb > .4) sichern(), zurKarte();
        } else if (wo == Bildschirm::Laden) {
            auto re = [](const Knoepfe& q) { return q.spiel.weg.x > .5f || q.spiel.kreuz == 1; };
            auto li = [](const Knoepfe& q) { return q.spiel.weg.x < -.5f || q.spiel.kreuz == 3; };
            auto hoch = [](const Knoepfe& q) { return q.spiel.weg.z < -.5f || q.spiel.kreuz == 0; };
            auto runter = [](const Knoepfe& q) { return q.spiel.weg.z > .5f || q.spiel.kreuz == 2; };
            auto naechst = [](const Knoepfe& q) { return q.schulterR; };  // R und L, quer SR und SL: anderer Held
            auto davor_ = [](const Knoepfe& q) { return q.schulterL; };
            const bool bereit = jetzt - seiteAb > .3;
            if (laden.erklaert) {
                if (bereit && einer(A)) {
                    seiteAb = jetzt, ton::spiel(ton::K::Blatt);
                    if (++laden.erklaert > 3) laden.erklaert = 0, st.ladenGesehen = true;
                }
            } else {
                const int davor = laden.wahl, wer = laden.held;
                const int x = std::clamp(laden.wahl % 4 + einer(re) - einer(li), 0, 3), z_ = std::clamp(laden.wahl / 4 + einer(runter) - einer(hoch), 0, 1);
                laden.wahl = z_ * 4 + x;
                if (einer(naechst) || einer(davor_)) {
                    const int um = einer(davor_) ? HELDEN - 1 : 1;
                    do laden.held = (laden.held + um) % HELDEN;
                    while (!st.frei(laden.held));
                }
                if (laden.wahl != davor || laden.held != wer) ton::spiel(ton::K::Knopf, .6f);
                if (bereit && einer(A)) {
                    if (st.kaufe(laden.wahl)) {
                        kaufAb = jetzt, ton::spiel(ton::K::Kombi, .8f);
                        auto& t = st.traegt[size_t(laden.held)];  // der erste Stein kommt gleich in einen freien Platz
                        if (std::find(t.begin(), t.end(), laden.wahl) == t.end() && std::find(t.begin(), t.begin() + st.plaetze(), -1) != t.begin() + st.plaetze()) st.anlegen(laden.held, laden.wahl);
                    } else
                        ton::spiel(ton::K::Leer);
                } else if (bereit && einer(X)) {
                    const int ging = st.anlegen(laden.held, laden.wahl);
                    ton::spiel(ging == 1 ? ton::K::Bereit : ging ? ton::K::Blatt : ton::K::Leer);
                }
            }
            laden.diamanten = st.diamanten, laden.plaetze = st.plaetze(), laden.stufe = st.steine, laden.traegt = st.traegt[size_t(laden.held)], laden.seitKauf = float(jetzt - kaufAb);
            for (int n = 0; n < KRAFTSTEINE; n++) laden.preis[size_t(n)] = st.preis(n);
            viewLaden(laden, float(jetzt));
            if (bereit && !laden.erklaert && (einer(B) || einer(P))) {
                sichern(), ruesten(), wo = Bildschirm::Dorf, seiteAb = jetzt;  // Neues wirkt gleich an der Puppe
                for (int n = 0; n < 4; n++) w.sp[size_t(n)].vorher = k[n].spiel;
            }
        } else if (wo == Bildschirm::Vorher) {
            blaettern(plan.vor, Bildschirm::Spiel);
        } else if (wo == Bildschirm::Nachher) {
            blaettern(plan.nach, neuGelernt >= 0 || neuGold >= 0 || neuLohn ? Bildschirm::Lernt : Bildschirm::Ergebnis);
            if (wo == Bildschirm::Lernt) dorfPlanJetzt = dorfJetzt(st), viewBuehne(&dorfPlanJetzt), ton::spiel(ton::K::Motiv);
        } else if (wo == Bildschirm::Lernt) {
            LernBild l;
            l.nr = neuGelernt, l.gold = neuGold, l.erwacht = goldErwacht, l.lohn = neuLohn, viewGold[4] = 0;
            for (int t = 0; t < stand::GOLDTEILE; t++) viewGold[4] |= int(st.goldDa(t)) << t;
            for (int i = 0; i < 4; i++)
                if (platz[i].dabei) viewGold[i] = st.goldTraegt(platz[i].held), l.held[size_t(i)] = platz[i].held, l.waffe[size_t(i)] = w.sp[i].wahl, l.kostuem[size_t(i)] = platz[i].kostuem;
            viewLernt(l, e, float(jetzt - seiteAb));
            if (goldErwacht && jetzt - seiteAb >= 2.2 && jetzt - seiteAb - dt < 2.2) ton::spiel(ton::K::Voll), ton::spiel(ton::K::Motiv);  // der Blitz
            if (neuGold >= 0 && !goldErwacht && viewGold[4] == sim::GOLD_ALLE && jetzt - seiteAb > 2 && einer(A))
                goldErwacht = true, seiteAb = jetzt, ton::spiel(ton::K::Zauber, .8f, 0, .7f);  // das fünfte Teil: Jetzt erwacht die ganze Rüstung
            else if (jetzt - seiteAb > (goldErwacht ? 5 : neuLohn ? 4 : 2) && einer(A)) goldErwacht = neuLohn = false, neuGelernt = neuGold = -1, wo = Bildschirm::Ergebnis, seiteAb = jetzt, viewBuehne(&plan), viewStaubFrei(), viewKamera(w, true);
        } else if (wo == Bildschirm::Ergebnis) {
            for (rest = std::min(rest + dt, .1); rest >= 1. / TAKT; rest -= 1. / TAKT) w.tick({}), viewTakt(w);
            viewErgebnis(w, e, float(jetzt - seiteAb), gespeichert, frisch, neuerHeld, neuesKleid);
            viewErnte(geerntet, st.diamanten, float(jetzt - seiteAb));
            if (jetzt - seiteAb > 2 && einer(B))
                zumMenue();
            else if (jetzt - seiteAb > 2 && einer(Y))
                start(), wo = Bildschirm::Spiel;
            else if (jetzt - seiteAb > 2 && einer(A)) {
                weiter = station + 1 < int(karte.stationen.size());
                zurKarte();
            }
        } else if (wo == Bildschirm::Spiel) {
            if (tauscht) {  // die Waffenwahl liegt über der Pause
                bHalten = -1;  // B erst loslassen, sonst führt „fertig“ gleich aus dem Level
                if (kammerSchritt()) {
                    tauscht = false;
                    for (int i = 0; i < 4; i++)
                        if (platz[i].dabei && !platz[i].computer) w.tausche(i, kammer.p[size_t(i)].waffe), band.tausche(i, kammer.p[size_t(i)].waffe);
                    gelernt(), sichern();
                }
                for (int i = 0; i < 4; i++) k[i] = a[i] = ruhe(k[i]);
            } else if (pause && !frage && !tafel && !hilfe && einer(A) && tauschGeht()) {
                kammerAuf(Bildschirm::Spiel, true);
                for (int i = 0; i < 4; i++) k[i] = a[i] = ruhe(k[i]);
            }
            for (int i = 0; i < 4; i++) {
                if (frage && !pause) {  // A und B kurz sperren, im Kampf drückt man die ständig
                    if (jetzt - frageAb < .8 || !(neu(i, A) || neu(i, B))) continue;
                    w.helfer = neu(i, A);
                    frage = false;
                    for (int n = 0; n < 4; n++) w.sp[n].vorher = k[n].spiel;
                    if (w.helfer) ton::spiel(ton::K::Bereit);
                } else if (tafel && !pause) {
                    if (jetzt - tafelAb < .7 || !(neu(i, A) || neu(i, P))) continue;
                    tafel = 0;
                    for (int n = 0; n < 4; n++) w.sp[n].vorher = k[n].spiel;
                    ton::spiel(ton::K::Bereit);
                } else if (hilfe && (neu(i, A) || neu(i, P))) {
                    hilfe = false;
                    for (int n = 0; n < 4; n++) w.sp[n].vorher = k[n].spiel;  // A soll nicht gleich zuschlagen
                } else if (!hilfe && neu(i, P))
                    pause = !pause;
            }
            bool fehlt =
                false;  // Akku leer oder Verbindung weg: Pause. Geht es ohne ihn weiter, übernimmt der Computer.
            for (int i = 0; i < 4; i++) {
                if (!platz[i].dabei || platz[i].computer) continue;
                fehlt |= fort[i] > .5;
                if (fort[i] > .5 && fort[i] - dt <= .5 && !w.gewonnen) pause = true;
                w.sp[i].computer = fort[i] > .5 || abgegeben[i];
            }
            if (pause && !tauscht)  // wer aufhört, gibt mit ZL an den Computer ab. Der letzte Mensch bleibt
                for (int i = 0; i < 4; i++) {
                    if (!platz[i].dabei || platz[i].computer || fort[i] > .5 || !neu(i, ZL)) continue;
                    int wach = 0;
                    for (int q = 0; q < 4; q++) wach += platz[q].dabei && !platz[q].computer && fort[q] < .5 && !abgegeben[q];
                    if (abgegeben[i] || wach > 1) abgegeben[i] = !abgegeben[i], ton::spiel(ton::K::Blatt);
                }
            // Zum Menü nur mit gehaltenem B: B ist im Kampf die Abwehr, ein Druck darf das Level nicht beenden
            bool bGedrueckt = false;
            for (auto& q : roh) bGedrueckt |= B(q);  // auch wenn das Menü davor die Taste verschluckt hat
            if (!pause)
                bHalten = -1;  // wer beim Pausieren gerade abwehrt, muss erst loslassen
            else if (!bGedrueckt)
                bHalten = 0;
            else if (bHalten >= 0 && !tauscht)
                bHalten += dt;
            if (pause && einer(X)) {
                ton::musikAn(!ton::musikAn());
                if (ton::musikAn() && !st.wunsch.musik) st.wunsch.musik = 5, wende();  // „an“ soll man auch hören
                sichern();
            }
            if (pause && !fehlt && einer(Y)) zuOptionen();
            if (bHalten > 1) {
                bHalten = 0;
                if (arena)
                    ernten(), gelernt(), sichern(), zurArena();
                else if (mini >= 0)
                    zurAuswahl();
                else
                    ernten(), gelernt(), sichern(), zurKarte();
            }
            if (smileyAb > 1.2 && !smileyFrage && !pause && !hilfe && !frage && !tafel && w.kampf < 0) {
                smileyFrage = true, smileyAb = jetzt, smileyFertig = 0, smileyFrei = {}, smiley = {};
                smiley.art = int(plan.kampf[size_t(smileyPlatz)].spiel);
                for (int i = 0; i < 4; i++) smiley.dabei[size_t(i)] = platz[i].dabei && !platz[i].computer && !w.sp[i].computer, smiley.held[size_t(i)] = int(w.sp[i].held), smiley.waffe[size_t(i)] = std::max(0, w.sp[i].wahl);
                aufnahme::merkeGefragt(rolle, PF_FASSUNG, aufnahme::spielVon(plan, smileyPlatz));
                ton::spiel(ton::K::Frage);
            }
            if (smileyFrage && !pause) {
                bool alle = true;
                std::array<V2, 4> weg{};
                std::array<bool, 4> sofort{};
                const auto war = smiley.wahl;
                const auto fest = smiley.fertig;
                for (int i = 0; i < 4; i++) {
                    const size_t n = size_t(i);
                    if (!smiley.dabei[n]) continue;
                    if (jetzt - smileyAb > .4 && !A(k[i])) smileyFrei[n] = true;  // ein A aus dem Spiel zählt nicht
                    const int kr = k[n].spiel.kreuz;
                    weg[n] = kr >= 0 ? V2{kr == 1 ? 1.f : kr == 3 ? -1.f : 0.f, kr == 2 ? 1.f : kr == 0 ? -1.f : 0.f} : k[n].spiel.weg;
                    if (jetzt - smileyAb < .4) weg[n] = {};
                    sofort[n] = smileyFrei[n] && neu(i, A);
                }
                smileyTakt(smiley, weg, sofort, float(dt));
                for (size_t n = 0; n < 4; n++) {
                    if (smiley.dabei[n] && smiley.wahl[n] != war[n] && smiley.wahl[n] >= 0) ton::spiel(ton::K::Knopf, .6f);
                    if (smiley.fertig[n] && !fest[n]) ton::spiel(ton::K::Bereit, .7f);
                    alle &= !smiley.dabei[n] || smiley.fertig[n];
                }
                smileyFertig = alle ? smileyFertig + dt : 0;
                smiley.uebrig = float(1 - (jetzt - smileyAb) / SM_ZEIT);
                if (smileyFertig > .9 || smiley.uebrig <= 0) {
                    std::array<int, 4> r{};
                    for (size_t n = 0; n < 4; n++) r[n] = smiley.dabei[n] && smiley.wahl[n] >= 0 ? smiley.wahl[n] + 1 : 0;
                    band.steht(aufnahme::S_LAEUFT, jetzt), band.smiley(smileyPlatz, r);
                    smileyFrage = false, smileyAb = -1, viewKamera(w, true);
                    for (int n = 0; n < 4; n++) w.sp[n].vorher = k[n].spiel;
                }
            }
            band.steht(pause ? aufnahme::S_PAUSE : hilfe ? aufnahme::S_HILFE : frage ? aufnahme::S_FRAGE : tafel ? aufnahme::S_TAFEL : smileyFrage ? aufnahme::S_SMILEY : aufnahme::S_LAEUFT, jetzt);
            // Neue Aufgaben und Bosse gleich am Anfang erklären. In der Arena die Meister erst, wenn es einmal schiefging
            const int tafelNun = tafelNr(w);
            if (tafelPlatz != w.kampf || tafelPech != w.pech || tafelWar != tafelNun) tafelPlatz = w.kampf, tafelPech = w.pech, tafelWar = tafelNun, tafelTakt = 0;
            viewHilfen = st.wunsch.hilfen, viewRat = viewHilfen == 0;
            const bool tritt = w.bossKampf() && w.boss.z == BZ::Auftritt;  // erst hereinkommen lassen
            if (int n = st.wunsch.hilfen < 2 && !tritt ? tafelNun : 0; n && !tafel && !pause && !hilfe && !frage && !smileyFrage && tafelTakt == 45) {
                tafelTakt++;
                if ((n < 80 ? !w.pech && !w.haltepunkt : n >= 120 || !arena || w.pech > 0) &&
                    std::find(erklaert.begin(), erklaert.end(), n) == erklaert.end())
                    tafel = n, tafelAb = jetzt, erklaert.push_back(n);
            }
            if (w.pech >= 2 && !arena && !plan.wolke && !w.helfer && !pause && !tafel && w.kampf >= 0 && gefragt != w.kampf)
                frage = true, frageAb = jetzt, gefragt = w.kampf;
            rest = std::min(rest + dt, .1);
            while (rest >= 1. / TAKT) {
                rest -= 1. / TAKT;
                if (pause || hilfe || frage || tafel || smileyFrage) continue;
                if (tafelTakt != 45) tafelTakt++;
                if (smileyAb >= 0) smileyAb += 1. / TAKT;
                std::array<Eingabe, 4> in;
                for (int i = 0; i < 4; i++) in[i] = w.sp[i].computer ? computerspieler(w, i, aufnahme::FREUND_KANN) : k[i].spiel;
                band.vor(w, in);
                w.tick(in);
                band.nach(w);
                if (smileyWar >= 0 && w.kampf != smileyWar && band.laeuft() && !arena && smileyAb < 0)  // ein Minispiel oder ein Boss ist geschafft: einmal je Spielfassung fragen, wie es war
                    if (const std::string n = aufnahme::spielVon(plan, smileyWar); (w.kampfZahl > smileyWar || w.gewonnen) && !n.empty() && !aufnahme::gefragt(rolle, PF_FASSUNG, n)) smileyPlatz = smileyWar, smileyAb = 0;
                smileyWar = w.kampf;
                if (w.taschen && !arena)  // was verbraucht oder gefunden ist, bleibt es auch nach einem Abbruch
                    for (int i = 0; i < 4; i++)
                        if (platz[i].dabei && !platz[i].computer) {
                            st.platz[i].tasche = w.sp[i].tasche;
                            if (w.sp[i].item < ITEMS) st.platz[i].item = w.sp[i].item;  // die Walpfeife liegt nicht im Rucksack
                            for (size_t n = 0; n < w.sp[i].mit.size(); n++) st.platz[i].mit[n] = std::max(w.sp[i].mit[n], -1);
                        }
                viewEreignisse(w);
                viewTakt(w);
                tonEreignisse(w, viewMitte());
                if (const int a = std::exchange(viewAntwort, 0)) ton::spiel(a & 1 ? ton::K::Richtig : ton::K::Daneben, a & 1 ? .8f : .6f);
                ruettel::takt(w);
                tonTakt(w, viewMitte());
            }
            // Bosse haben ihr eigenes Lied, danach kommt die Musik des Levels zurück
            const bool glocken = (w.spiel.art == SA::Glocken || w.spiel.art == SA::Kristalle || w.spiel.art == SA::Orgel || w.spiel.art == SA::Zugabe) && w.kampf >= 0 && !w.gewonnen;
            const auto& lied = arena ? plan.kampf[size_t(std::min(w.kampf >= 0 ? w.kampf : w.kampfZahl, int(plan.kampf.size()) - 1))].lied : plan.musik;
            auto koenigLied = [&] {  // im Staubschloss kommt die Musik erst mit den Klangsteinen zurück
                const auto& s = w.koenig;
                const bool sturm = w.boss.art == BA::Staubkoenig && s.sturm, still = s.stille && !s.fertig;
                ton::orchester(still ? 0 : w.stkFarbe() >= 1 || s.fertig ? 6 : w.stkKlingen());
                if (still) return s.stille < STK_STILLE ? ton::M::Aus : ton::M::Orchester;
                if (w.stkFarbe() >= 1 || s.fertig || (sturm && !still && w.stkKlingen())) return ton::M::Orchester;
                return !sturm && s.riesig ? ton::M::Boss : ton::M::Still;
            };
            ton::musik(!w.level                          ? ton::M::Arena
                       : plan.grau                       ? koenigLied()
                       : glocken                         ? ton::M::Aus  // die Helden machen die Musik
                       : w.pjLaeuft()                    ? ton::M::Turnier
                       : !w.bossKampf()                  ? ton::liedVon(lied)
                       : w.boss.art == BA::Schleimkoenig ? ton::M::BossKoenig
                       : w.boss.art == BA::Baumriese     ? ton::M::BossRiese
                       : w.boss.art == BA::Brummelyeti   ? ton::M::BossYeti
                       : w.boss.art == BA::Knochenritter ? ton::M::BossRitter
                       : w.boss.art == BA::Kanonengolems ? ton::M::Arena
                       : w.boss.art == BA::Einsiedler    ? ton::M::BossKoenig
                       : w.boss.art == BA::Drache        ? ton::M::BossYeti
                                                         : ton::M::Boss);
            if (pause) ton::leiser(.35f);
            if (arena) {  // jede geschaffte Welle zählt, gesichert wird nach jeder Runde
                if (st.arenaMerke(int(stufe), w.gewonnen ? w.arenaWellen() * (w.zyklus + 1) : w.arenaGeschafft())) kleidNeu();
                const int alle = w.echteKarten(int(plan.kampf.size())), karten = alle * w.zyklus + (w.gewonnen ? alle : w.echteKarten(w.kampfZahl)), wert = w.verloren ? 0 : karten * 10 + std::min(w.leben, 9);
                if (wert != arenaLief && (karten || w.verloren)) {
                    for (size_t i = 0; i < 4; i++)
                        if (const auto& p = w.sp[i]; p.aktiv && stand::Stand::neueKarte(arenaLief, wert))
                            st.arenaPfad(int(stufe), stand::Stand::wegNummer(int(p.held), int(std::count_if(w.sp.begin(), w.sp.begin() + long(i), [&](auto& q) { return q.aktiv && q.held == p.held; }))), p.pfad);
                    arenaLief = wert, st.arenaHalt(int(stufe), wert), gelernt();
                    ernten(), gespeichert = sichern();
                }
            }
            const bool sieg = w.gewonnen && !verbucht;  // genau einmal: siegZeit steht still, solange die Gesichter zu sehen sind
            verbucht = w.gewonnen;
            if (arena && sieg)
                ernten(), sichern();
            else if (sieg && mini >= 0) {
                const SA art = minis[size_t(mini)].art;
                miniNeu = wertRegel(art).art == WA::Zeit ? st.rekord(wertStamm(art), int(stufe), w.wert()) : st.punkte(wertStamm(art), int(stufe), w.wert());
                const std::string stern = wertStamm(art) + "_s";
                const int hatte = st.wert(stern, int(stufe));
                st.sterneMerke(wertStamm(art), int(stufe), w.sterne()), kleidNeu();
                geerntet = st.torStand(0).offen ? std::max(0, st.wert(stern, int(stufe)) - hatte) * EDEL_SPIELSTERN : 0;
                st.diamanten += geerntet;
                sichern();
            } else if (sieg && w.level) {  // gleich sichern, nicht erst nach dem Buch
                auto vorher = felder(st);
                const bool kannte = st.frei(int(Held::Schnitzer)), kannte2 = st.frei(int(Held::Klapper));
                auto sterne = [&] {
                    const auto l = st.level.find(plan.nummer);
                    return l == st.level.end() ? 0 : int(std::count(l->second.ziele.begin(), l->second.ziele.end(), true));
                };
                const int hatte = sterne(), konnte = st.gelernt();
                const bool hatteGold = plan.wolke && st.geschafft(plan.nummer);
                st.merke(plan.nummer, w.ziele(), int(w.stufe));
                neuGelernt = -1, neuGold = plan.wolke && !hatteGold && plan.nummer < "W-6" ? plan.nummer[2] - '1' : -1;
                neuLohn = plan.nummer == "W-6" && !st.best.contains("denkmal");
                if (neuLohn) denkmalSetzen(st, w);
                for (int n = 0; n < sim::LERNEN && st.gelernt() > konnte; n++)
                    if (plan.nummer == sim::LERN_NACH[n]) neuGelernt = n;
                if (w.edel) {  // Schwer und Hardcore bringen mehr, und jeder neue Stern noch etwas dazu
                    const int mehr = w.diaKasse() * (w.stufe == Stufe::Hardcore ? 2 : w.stufe == Stufe::Schwer ? 1 : 0) / 2 + (sterne() - hatte) * EDEL_LEVELSTERN;
                    ernten(), st.diamanten += mehr, geerntet += mehr;
                }
                neuerHeld = !kannte && st.frei(int(Held::Schnitzer)) ? "Tamo, der Totem-Hexer" : !kannte2 && st.frei(int(Held::Klapper)) ? "Klapper, der Knochling" : "";
                kleidNeu();
                gelernt();
                gespeichert = sichern();
                auto f = felder(st);
                for (size_t i = 0; i < f.size(); i++)
                    if (f[i].offen && !vorher[i].offen) {  // nach 9-5 gehen alle Wolken auf einmal auf, weiter geht es mit der ersten
                        frisch = f[i].nummer + " " + f[i].name;
                        break;
                    }
            }
            siegZeit = w.gewonnen ? siegZeit + (pause || smileyFrage || (smileyAb >= 0 && smileyAb < 1.3) ? 0 : float(dt)) : 0;  // erst die Gesichter, dann weiter
            verlorenZeit = w.verloren ? verlorenZeit + (pause ? 0 : float(dt)) : 0;
            if (verlorenZeit > 3 && arena)  // alle Versuche verbraucht: So weit seid ihr gekommen
                ernten(), sichern(), wo = Bildschirm::ArenaErgebnis, seiteAb = jetzt, verlorenZeit = 0;
            else if (verlorenZeit > 3)
                start(), hilfe = false, verlorenZeit = 0, sichern();  // Hardcore und Wolken: alles auf Anfang
            if (arena) {  // auch die Arena läuft als Level, darum zuerst fragen
                if (siegZeit > 4) wo = Bildschirm::ArenaErgebnis, seiteAb = jetzt;
            } else if (mini >= 0 && siegZeit > 2) {
                wo = Bildschirm::SpielErgebnis;
                seiteAb = jetzt;
            } else if (w.level && siegZeit > 3) {
                wo = Bildschirm::Nachher;
                seite = 0;
                seiteAb = jetzt;
            } else if (!w.level && siegZeit > 1.5f && einer(A))  // nicht aus Versehen wegdrücken
                zumMenue();
            viewRuhig = pause || tafel || hilfe || frage;
            if (!smileyFrage || pause) viewZeichne(w, e, true);  // die Bewertung hat ihre eigene Bühne
            viewRuhig = false;
            if (pause) {
                if (tauscht) viewKammer(kammer, e, float(jetzt));
                else viewPause(w, mini >= 0 || arena ? 2 : 0, fehlt, ton::musikAn(), float(bHalten), float(jetzt), tauschGeht(), menschen() > 1);
            }
            if (pause) frageAb = jetzt, smileyAb += smileyFrage ? dt : 0;
            if (smileyFrage && !pause) viewSmiley(smiley, e, float(jetzt - smileyAb));
            if (frage && !pause) viewFrage(float(jetzt - frageAb));
            if (tafel && !pause) viewTafel(w, tafel, float(jetzt - tafelAb));
            if (hilfe) {
                DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 110});
                viewText("So kämpfst du", 640, 150, 84, {255, 238, 170, 255}, 1);
                viewTasten(plan.nacht && w.level ? "Laterne, Blase oder Truhe? Hingehen und Y halten!"
                                                 : "Blase oder Truhe? Hingehen und Y halten!",
                           640, 246, 36, WHITE);
                viewTasten("Los geht's mit A", 640, 300, 40, {190, 255, 200, 255});
                viewHilfe(w);
            }
        } else {
            rest = std::min(rest + dt, .1);
            while (rest >= 1. / TAKT) {
                rest -= 1. / TAKT;
                rechne(w, 1);
            }
            auto& m = MESS[mess];
            if (einer(B) || einer(P)) {  // abbrechen
                wo = Bildschirm::Menue;
                viewMisst = false, viewSpur = pfSpur, pfTakt(2);
                viewBuehne(&plan);
                pfVsync(true);
            }
            Einstellung me = m.e;
            if (!glattGeht) me.proben = 0;
            if (dock && feinGeht) me.aufloesung *= 1.5f;
            if (m.einzeln) {
                if (jetzt <= messAb) messZeit.clear();
                kernWarte(), messUhr = GetTime();
            }
            viewZeichne(w, me, true);
            if (m.einzeln) messSpur("Anzeige");
            viewTasten("B abbrechen", 640, 100, 26, WHITE);
            viewText(TextFormat("Messung %d von %d: %s   %d FPS", mess + 1, int(std::size(MESS)), m.name, GetFPS()),
                     640, 60, 34, {255, 240, 170, 255}, 1);
        }
        if (band.laeuft() && (echt || !st.wunsch.aufnahme || (wo != Bildschirm::Spiel && wo != Bildschirm::Vorher && (wo != Bildschirm::Optionen || optZurueck != Bildschirm::Spiel))))
            band.ende(w.gewonnen ? aufnahme::E_GESCHAFFT : w.verloren ? aufnahme::E_VERLOREN : aufnahme::E_ABBRUCH, w);
        // Musik passend zum Bildschirm
        if (wo != tonWo || (seite != tonSeiteNr && (wo == Bildschirm::Vorher || wo == Bildschirm::Nachher))) {
            if (wo == Bildschirm::Vorher || wo == Bildschirm::Nachher) {
                auto& b = wo == Bildschirm::Vorher ? plan.vor : plan.nach;
                if (seite < int(b.size())) tonSeite(b[seite].klang);
                nieser = 0;
            } else {
                if (wo != Bildschirm::Ergebnis) ton::kampf(false), ton::superkraft(false);
                ton::leiser(wo == Bildschirm::Spiel ? 1 : .8f);
                if (wo != Bildschirm::Spiel)
                    ton::musik(wo == Bildschirm::Messung ? ton::M::Aus
                               : wo == Bildschirm::Dorf || wo == Bildschirm::Laden || (wo == Bildschirm::Kammer && kammerZurueck == Bildschirm::Dorf) ? ton::M::Dorf
                                                         : ton::M::Schlaflied);
            }
            tonWo = wo;
            tonSeiteNr = seite;
        }
        if (wo == Bildschirm::Vorher && seite < int(plan.vor.size()) && plan.vor[seite].klang == "niesen" &&
            nieser < 2 && jetzt - seiteAb > .1 + nieser * 3.2)  // passend zur Bewegung in viewBuch
            nieser++, ton::spiel(ton::K::Niesen);
        if (wo == Bildschirm::Menue && (einer(A) || einer(B) || einer(X) || einer(Y))) ton::spiel(ton::K::Knopf);
        const double c1 = GetTime() - jetzt;  // mit Malen: Auch dabei wartet der Prozessor auf die Grafik
        if (wo == Bildschirm::Messung) {
            if (jetzt > messAb) {
                bildNr++;
                summe += dt;
                cpu += c1;
                schlimm = std::max(schlimm, float(dt * 1000));
            }
            if (jetzt > messAb + MESSZEIT) {
                auto& m = MESS[mess];
                snprintf(z, sizeof z, "%s;%s%s;%.1f;%.2f;%.1f;%.2f;%d;%d\n", m.ort, m.name, messTakt ? "" : "-abgelehnt", bildNr / summe, summe / bildNr * 1000,
                         schlimm, cpu / bildNr * 1000, viewDreiecke, viewAufrufe);
                schreibe("messung.csv", z);
                for (auto& [was, s] : messZeit) {
                    snprintf(z, sizeof z, "  %-24s %6.2f ms\n", was.c_str(), s / bildNr * 1000);
                    schreibe("messung.csv", z);
                }
                if (mess + 1 < int(std::size(MESS)))
                    messStart(mess + 1);
                else {
                    wo = Bildschirm::Menue;
                    viewMisst = false, viewSpur = pfSpur, pfTakt(2);
                    viewBuehne(&plan);
                    pfVsync(true);
                    if (willMessung) ende = true;
                }
            }
        } else {
            bildNr++;
            summe += dt;
            cpu += c1, regeln += rechnen;
            schlimm = std::max(schlimm, float(dt * 1000));
            if (jetzt > protAb + 10) {
                int menschen = 0, helfer = 0;
                for (auto& p : platz) (p.computer ? helfer : menschen) += p.dabei;
                snprintf(
                    z, sizeof z,
                    "%s %.1f fps, schlimmstes %.1f ms, Regeln %.1f, mit Malen %.1f ms, %d Gegner, Welle %d, Neustarts %d, %s, %d Spieler, %d Computer, "
                    "Stufe %d\n",
                    wo != Bildschirm::Spiel ? "Menue"
                    : w.level               ? w.plan.nummer.c_str()
                                            : "Arena",
                    bildNr / summe, schlimm, regeln / bildNr * 1000, cpu / bildNr * 1000, w.gegnerzahl(), w.welle + 1, w.versuche, pfGedockt() ? "dock" : "mobil",
                    menschen, helfer, int(stufe));
                schreibe("protokoll.txt", z);
                protAb = jetzt;
                bildNr = 0;
                summe = cpu = regeln = 0;
                schlimm = 0;
            }
        }
        if (echt && wo != Bildschirm::Messung) {
            if (wo == Bildschirm::Spiel) {
                if (w.takt < testAb) testKampf = w.kampf, testAb = w.takt, testDavor = testTreffer = testBlasen = 0;  // Sprung oder von vorn
                if (w.kampf != testKampf) {  // ein Kampf beginnt oder ist vorbei
                    if (testKampf >= 0) {
                        testDavor = (w.takt - testAb) / TAKT;
                        snprintf(z, sizeof z, "Testmodus %s Stufe %d, Kampf %d: %d s, %d Treffer, %d Blasen, Neustarts %d%s%s\n", w.plan.nummer.c_str(), int(stufe), testKampf + 1, testDavor,
                                 w.schummel.treffer - testTreffer, w.schummel.blasen - testBlasen, w.versuche, w.schummel.heil ? ", unbesiegbar" : "", w.schummel.stark ? ", superstark" : "");
                        schreibe("protokoll.txt", z);
                    }
                    testKampf = w.kampf, testAb = w.takt, testTreffer = w.schummel.treffer, testBlasen = w.schummel.blasen;
                }
                if (test.an[T_ZAHLEN] && !testAuf && !pause && !tafel && !hilfe) {
                    TestZahlen q;
                    q.sekunden = w.takt / TAKT, q.treffer = w.schummel.treffer, q.blasen = w.schummel.blasen, q.neustarts = w.versuche, q.kampf = w.kampf + 1, q.kaempfe = int(w.plan.kampf.size());
                    q.dauer = (w.takt - testAb) / TAKT, q.davor = testDavor;
                    if (w.bossKampf()) q.boss = float(w.boss.leben) / float(std::max(1, w.boss.maxLeben));
                    viewTestZahlen(q);
                }
            }
            if (testAuf) viewTestmodus(test);
            viewTestZeichen();
        }
        {  // Vibration nur, wenn gerade gespielt wird (oder in den Optionen zur Probe)
            const bool spielt = (wo == Bildschirm::Spiel && !pause && !hilfe && !frage && !tafel && !smileyFrage) || wo == Bildschirm::Dorf;
            const bool probiert = wo == Bildschirm::Optionen && optZeile == O_RUETTEL;
            if (!spielt && !probiert) ruettel::still();
            if (probiert) ruettel::ruhe(float(dt));
            const auto v = ruettel::werte();
            for (int i = 0; i < 4; i++) {
                const float a = platz[i].computer ? 0 : st.wunsch.ruettel * .5f;
                pfRuettel(i, v[size_t(i)].tief * a, v[size_t(i)].hoch * a);
            }
        }
        if (chefSagt > 0) viewNurErster(float(std::min(1., chefSagt * 4)));
        startBild++;
        const bool zeigt = startBild <= 8 || startBild == 10 || startBild == 40 || startBild == 90 || startBild == 150 || startBild == 240;
        if (zeigt) {
            rlDrawRenderBatchActive();
            snprintf(z, sizeof z, "Bild %d gemalt", startBild);
            pfSpur(z);
        }
        if (tastenBild) {
            static int nr = 0;
            bildSpeichern(("tast-" + std::to_string(++nr)).c_str()), tastenBild = false;
        }
        EndDrawing();
        if (zeigt) snprintf(z, sizeof z, "Bild %d gezeigt", startBild), pfSpur(z);
        if (startBild == 240) remove(merker.c_str()), pfSpur("Start geschafft");
    }
    for (int i = 0; i < 4; i++) pfRuettel(i, 0, 0);
    band.ende(aufnahme::E_ABBRUCH, w);
    if (w.edel) st.diamanten += w.diaKasse() - edelGut;  // mitten im Level beendet: Die Diamanten bleiben
    sichern();  // falls im Dorf über Home beendet wurde
    tonEnde();
    CloseWindow();
    return 0;
}
