// 6-1 „Lauf!": Dampfschlote, Magmurmel, Glutkäfer, die Flucht vor der Lava, die Lorenfahrt und die Computerspieler darin.
// Aufruf: test_glut [Runden]. Gibt Dauer und Zwischenfälle je Stufe und Spielerzahl aus
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static Werte werte;
static LevelPlan plan;
using E4 = std::array<Eingabe, 4>;
static const E4 NIX{};
constexpr int MURMELN = 0, FLUCHT = 1, KAEFER = 2, LOREN = 3;  // Kampfplätze
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt neu(int wo, int n, Stufe st, uint32_t saat = 5, bool freunde = false) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = freunde;
    x.nurSpielen(wo);
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static Welt frei(Stufe st = Stufe::Mittel) {
    Welt x;
    x.starteLevel(werte, plan, st, {0, -1, -1, -1}, 5);
    return x;
}
static E4 taste(V2 weg, bool a = false, bool b = false) {
    E4 e{};
    e[0].weg = weg, e[0].angriff = a, e[0].hoch = b;
    return e;
}
static void schlote() {
    {  // Er geht von selbst im Takt los, trägt höher als jeder Doppelsprung und hält drei Sekunden oben
        Welt x = frei();
        x.sp[0].pos = {4, 5};
        std::vector<int> wann;
        for (int t = 0; t < 3 * SCHLOT_TAKT; t++)
            if (x.tick(NIX), x.schlote[0].t == SCHLOT_TAKT - SCHLOT_SPEIT) wann.push_back(t);
        PRUEFE(wann.size() == 3 && wann[1] - wann[0] == SCHLOT_TAKT, "Takt: %zu Mal", wann.size());
        int zugleich = 0;
        for (int t = 0; t < SCHLOT_TAKT; t++) x.tick(NIX), zugleich = std::max(zugleich, int(std::count_if(x.schlote.begin(), x.schlote.end(), [](auto& q) { return q.speit(); })));
        PRUEFE(zugleich < int(x.schlote.size()), "alle speien zugleich");
        x.sp[0].pos = plan.schlote[0];
        float hoch = 0;
        int puff = 0, oben = 0, seit = -1;
        for (int t = 0; t < 600 && (seit < 30 || x.sp[0].y > 0); t++) {  // bis er wieder steht
            x.tick(NIX), seit = seit < 0 ? (war(x, EA::SchlotHebt) ? 0 : -1) : seit + 1, puff += war(x, EA::SchlotHebt);
            hoch = std::max(hoch, x.sp[0].y), oben += seit >= 0 && x.sp[0].vy == 0 && x.sp[0].y > 3.3f;
        }
        PRUEFE(puff == 1 && hoch > 3.4f && x.sp[0].leben == x.sp[0].maxLeben, "Puff %d, Höhe %.1f", puff, hoch);
        PRUEFE(std::abs(oben - SCHLOT_TRAEGT) < 8 && x.sp[0].y == 0, "oben %d Takte, jetzt %.1f", oben, x.sp[0].y);
        Welt z = frei();  // Wer im Dampf B drückt, bleibt trotzdem oben
        z.sp[0].pos = plan.schlote[0];
        int drin = -1, tief = 0;
        for (int t = 0; t < 600 && drin < 150; t++) {
            z.tick(taste({}, false, drin > 5 && drin % 12 < 3)), drin = drin < 0 ? (war(z, EA::SchlotHebt) ? 0 : -1) : drin + 1;
            tief += drin > 60 && z.sp[0].y < 3.3f;
        }
        PRUEFE(!tief, "mit B %d Takte tiefer", tief);
        Welt y = frei();
        y.sp[0].pos = {4, 5};
        float dop = 0;
        for (int t = 0; t < 90; t++) y.tick(taste({}, false, t < 4 || (t > 18 && t < 22))), dop = std::max(dop, y.sp[0].y);
        PRUEFE(dop > 1.2f && dop < PODEST_H[3] - .1f, "Doppelsprung %.2f m", dop);
        const V2 podest = std::find_if(plan.dinge.begin(), plan.dinge.end(), [](auto& d) { return d.art == DA::Podest && d.nr == 3; })->pos, ab = plan.schlote[1];
        Welt p = frei();
        p.sp[0].pos = ab;
        bool steht = false;
        for (int t = 0; t < 700 && !steht; t++) {
            const V2 d = podest - p.sp[0].pos;
            p.tick(taste(p.sp[0].y > .3f && laenge(d) > .15f ? norm(d) : V2{}));
            steht = p.sp[0].y > PODEST_H[3] - .05f && p.sp[0].vy == 0 && p.sp[0].z == SZ::Frei && laenge(d) < 1.2f;
        }
        PRUEFE(steht, "Podest nicht erreicht: %.1f %.1f Höhe %.1f", p.sp[0].pos.x, p.sp[0].pos.z, p.sp[0].y);
    }
    {  // Gegner fliegen und sind benommen
        Welt x = neu(MURMELN, 1, Stufe::Mittel);
        for (auto& g : x.ge) g.lebt = false;
        x.sp[0].pos = {58, 9};
        const int k = x.erzeuge(Art::Krieger, plan.schlote[3]);
        int ben = 0;
        for (int t = 0; t < 40 + SCHLOT_TAKT; t++) {  // er steht, bis die Säule das nächste Mal speit
            if (!ben) x.ge[size_t(k)].pos = plan.schlote[3];
            x.tick(NIX), ben += x.ge[size_t(k)].z == GZ::Betaeubt;
        }
        PRUEFE(ben > 60, "Krieger: benommen %d Takte", ben);
    }
}
static void gegnerarten() {
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {  // Groß wird zwei mittlere, die werden je zwei kleine. Kleine kleben auf Dauer zusammen, auf Leicht nie
        Welt x = neu(MURMELN, 1, st);
        for (auto& g : x.ge) g.lebt = false;
        const int k = x.erzeuge(Art::Murmel, x.feldMitte());
        x.sp[0].pos = x.feldMitte() + V2{0, 7};
        for (int t = 0; t < 60; t++) x.tick(NIX);
        PRUEFE(k >= 0 && x.ge[size_t(k)].stapel == 3, "Größe %d", k < 0 ? -1 : x.ge[size_t(k)].stapel);
        int zahl[2] = {};
        for (int i = 0; i < MAX_GEGNER; i++)
            if (i != k) x.ge[size_t(i)].lebt = false;
        for (int r = 0; r < 2; r++) {
            for (int i = 0; i < MAX_GEGNER; i++)
                if (auto& g = x.ge[size_t(i)]; g.lebt && g.art == Art::Murmel && g.stapel == 3 - r) x.glutPruef(0, i), g.lebt = false;
            for (int t = 0; t < 40; t++) x.tick(NIX);
            zahl[r] = int(std::count_if(x.ge.begin(), x.ge.end(), [&](auto& g) { return g.lebt && g.art == Art::Murmel && g.stapel == 2 - r; }));
        }
        PRUEFE(zahl[0] == 2 && zahl[1] == 4, "teilt sich in %d, dann %d", zahl[0], zahl[1]);
        int klebt = 0;
        for (int t = 0; t < 12 * TAKT && !klebt; t++) {
            int nr = 0;
            for (auto& g : x.ge)
                if (g.lebt && g.art == Art::Murmel && g.z == GZ::Laeuft) g.pos = x.feldMitte() + V2{-9 + .9f * float(nr % 2) + 5 * float(nr / 2), -7}, nr++;
            x.sp[0].leben = x.sp[0].maxLeben, x.tick(NIX), klebt += war(x, EA::MurmelKlebt);
        }
        PRUEFE((klebt > 0) == (st != Stufe::Leicht), "Stufe %d klebt %d", int(st), klebt);
    }
    {  // Wer die Murmel im Ducken erwischt, muss den roten Kreis nicht mehr fürchten
        Welt x = neu(MURMELN, 1, Stufe::Mittel);
        for (auto& g : x.ge) g.lebt = false;
        const int k = x.erzeuge(Art::Murmel, x.feldMitte());
        auto kreis = [&] { return std::any_of(x.gf.begin(), x.gf.end(), [&](auto& f) { return f.lebt && f.von == k; }); };
        for (int t = 0; t < 15 * TAKT && !kreis(); t++) x.sp[0].pos = x.feldMitte() + V2{3, 0}, x.sp[0].leben = x.sp[0].maxLeben, x.tick(NIX);
        const bool da = kreis();
        if (k >= 0) x.ge[size_t(k)].lebt = false;
        x.tick(NIX);
        PRUEFE(da && !kreis(), "roter Kreis: vorher %d, nachher %d", da, kreis());
    }
    for (int held : {0, 1, 2, 3, 4})  // Glüht er, prallt der Nahschlag ab. Ist er schwarz, trifft jeder
        for (bool heiss : {false, true}) {
            Welt x;
            x.starteLevel(werte, plan, Stufe::Mittel, {held, -1, -1, -1}, 5);
            x.nurSpielen(KAEFER);
            for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
            for (auto& g : x.ge) g.lebt = false;
            const V2 q = x.feldMitte();
            const int k = x.erzeuge(Art::Kaefer, q);
            x.sp[0].pos = q + V2{8, 0};
            for (int t = 0; t < 50; t++) x.tick(NIX), x.ge[size_t(k)].pos = q;
            const int vor = x.ge[size_t(k)].leben;
            int prall = 0;
            for (int t = 0; t < 70; t++) {
                auto& g = x.ge[size_t(k)];
                g.pos = q, g.z = GZ::Laeuft, g.zahl = heiss ? KAEFER_KALT + 5 : 5;
                x.sp[0].leben = x.sp[0].maxLeben;
                const bool fern = held == 1 || held == 2;
                if (x.sp[0].z == SZ::Frei) x.sp[0].pos = q + V2{fern ? 4.f : 1.5f, 0}, x.sp[0].blick = {-1, 0};
                E4 e = taste({}, t % 24 < 4);
                e[0].ziel = {-1, 0};
                x.tick(e), prall += war(x, EA::KaeferHeiss);
            }
            const int weg = vor - x.ge[size_t(k)].leben;
            if (!heiss) PRUEFE(weg > 0 && !prall, "Held %d, kalt: %d Schaden, %d abgeprallt", held, weg, prall);
            else PRUEFE((held == 0 ? weg == 0 : held > 2 || weg > 0) && (held != 0 || prall > 0), "Held %d, heiß: %d Schaden, %d abgeprallt", held, weg, prall);
        }
}
static float rechts(const Welt& x) { return x.fuO(0).x; }
static void flucht() {
    {  // Vorher ist am Ufer Schluss, dann kommt die Lava, und wen sie erwischt, der fliegt nach vorn
        Welt x = neu(FLUCHT, 1, Stufe::Mittel);
        PRUEFE(x.fuLaeuft() && x.spiel.runde == 1, "startet nicht");
        int heiss = 0, noch = 0;
        const int leben = x.sp[0].leben;
        for (int t = 0; t < 40 * TAKT && !noch; t++) x.tick(NIX), heiss += war(x, EA::FuHeiss), noch += war(x, EA::FuNochmal);
        PRUEFE(heiss > 3 && noch == 1 && x.sp[0].leben == leben, "heißer Po %d, noch einmal %d", heiss, noch);
    }
    {  // Spalte ohne Sprung: hinein und im Bogen hinüber. Mit Sprung geht es glatt
        for (bool hopp : {false, true}) {
            Welt x = neu(FLUCHT, 1, Stufe::Mittel);
            auto& s = x.flucht;
            std::erase_if(s.dinge, [](auto& d) { return d.art != FU_SPALTE; });
            x.schlote.clear();
            const auto d = s.dinge.front();
            int faellt = 0;
            for (int t = 0; t < 400 && rechts(x) < d.o.x + d.halb + 1.5f; t++) {
                const float bis = d.o.x - d.halb - rechts(x);
                x.tick(taste({1, 0}, false, hopp && bis < .5f && bis > -1.2f)), faellt += war(x, EA::FuFaellt);
            }
            PRUEFE(faellt == !hopp && rechts(x) > d.o.x + d.halb, "Sprung %d: fällt %d", hopp, faellt);
        }
    }
    {  // Über die breite trägt der Dampf jeden, der nach rechts drückt
        Welt x = neu(FLUCHT, 1, Stufe::Mittel);
        auto& s = x.flucht;
        std::erase_if(s.dinge, [](auto& d) { return d.art != FU_SPALTE || d.halb < FU_SPALT; });
        const auto d = s.dinge.front();
        x.sp[0].pos = x.fuOrt({d.o.x - d.halb - FU_VOR, 0});
        int faellt = 0;
        for (int t = 0; t < 200; t++) s.lava = -40, x.tick(taste({x.sp[0].y > .05f ? 1.f : 0.f, 0})), faellt += war(x, EA::FuFaellt);
        PRUEFE(!faellt && rechts(x) > d.o.x + d.halb, "breite Spalte: fällt %d, steht %.1f m dahinter", faellt, rechts(x) - d.o.x - d.halb);
    }
    {  // Geröll sperrt, bis es weg ist
        Welt x = neu(FLUCHT, 1, Stufe::Mittel);
        auto& s = x.flucht;
        std::erase_if(s.dinge, [](auto& d) { return d.art != FU_GEROELL; });
        const auto d = s.dinge[1];
        s.lava = -40;
        x.sp[0].pos = x.fuOrt({d.o.x - 3, d.o.z});
        for (int t = 0; t < 90; t++) x.tick(taste({1, 0})), s.lava = -40;
        PRUEFE(rechts(x) < d.o.x, "läuft durchs Geröll");
        int weg = 0;
        for (int t = 0; t < 400 && !weg; t++) x.tick(taste({}, t % 26 < 3)), s.lava = -40, weg += war(x, EA::FuBricht);
        for (int t = 0; t < 90; t++) x.tick(taste({1, 0})), s.lava = -40;
        PRUEFE(weg == 1 && rechts(x) > d.o.x + 1, "Geröll weg %d, steht bei %.1f", weg, rechts(x) - d.o.x);
    }
    {  // Mäuse laufen mit
        Welt x = neu(FLUCHT, 1, Stufe::Mittel);
        for (auto& d : x.flucht.dinge)
            if (d.art == FU_MAUS && !d.weg && x.flucht.maeuse < 1) x.sp[0].pos = x.fuOrt(d.o), x.tick(NIX);
        PRUEFE(x.flucht.maeuse == 1, "%d Mäuse", x.flucht.maeuse);
        int alle = 0;
        for (auto& d : x.flucht.dinge) alle += d.art == FU_MAUS;
        PRUEFE(alle == 3 * FU_RUNDEN, "%d Mäuse am Weg", alle);
    }
}
static LrDing ding(int art, int gleis, float x) {
    LrDing d;
    d.art = art, d.gleis = gleis, d.x = x;
    return d;
}
static Welt gleis(int n = 1, Stufe st = Stufe::Mittel) {
    Welt x = neu(LOREN, n, st);
    for (int t = 0; t < 90 && x.loren.ein; t++) x.tick(NIX);
    x.loren.dinge.clear(), x.loren.bis = 9999, x.loren.kommt = 99999;
    return x;
}
static void loren() {
    {  // Aus der Lore geht es auch doppelt, aber nur einmal je Sprung
        float hoch[2] = {};
        for (int zwei = 0; zwei < 2; zwei++) {
            Welt x = gleis();
            int huepft = 0;
            for (int t = 0; t < 70; t++) x.tick(t == 0 || (zwei && (t == 16 || t == 24)) ? taste({}, false, true) : NIX), huepft += war(x, EA::LrHuepft), hoch[zwei] = std::max(hoch[zwei], x.loren.lore[0].hoch);
            PRUEFE(huepft == 1 + zwei, "%d Sprünge", huepft);
        }
        PRUEFE(hoch[1] > hoch[0] + .5f, "einfach %.2f, doppelt %.2f", hoch[0], hoch[1]);
    }
    {  // Antippen: ein Gleis weiter, halten: noch eins. Am Rand ist Schluss
        Welt x = gleis();
        PRUEFE(x.lrLaeuft() && !x.loren.ein && x.loren.lore[0].gleis == 1, "startet nicht");
        x.tick(taste({0, 1})), x.tick(NIX);
        PRUEFE(x.loren.lore[0].gleis == 2, "Gleis %d", x.loren.lore[0].gleis);
        for (int t = 0; t < 15; t++) x.tick(NIX);
        PRUEFE(std::fabs(x.loren.lore[0].z - x.lrGleis(2)) < .05f, "noch nicht drüben");
        for (int t = 0; t < 90; t++) x.tick(taste({0, -1}));
        PRUEFE(x.loren.lore[0].gleis == 0, "Gleis %d", x.loren.lore[0].gleis);
    }
    {  // Reichen die Steine nicht, geht es ab Mittel einmal durch die Steinkammer, danach von vorn
        Welt x = gleis();
        auto& s = x.loren;
        int nochmal = 0, schleife = 0;
        for (int k = 0; k < 2; k++) {
            s.steine = 0, s.dinge.clear(), s.maus.fill({}), s.fahrt = s.bis;
            x.tick(taste({0, k ? 1.f : -1.f})), nochmal += war(x, EA::LrNochmal), schleife += war(x, EA::LrSchleife);
            x.tick(NIX);
        }
        PRUEFE(schleife == 1 && nochmal == 1, "Steinkammer %d, noch einmal %d", schleife, nochmal);
    }
    for (int art : {LR_LUECKE, LR_FELS, LR_BALKEN})
        for (int tut = 0; tut < 3; tut++) {  // nichts, hüpfen, hauen
            Welt x = gleis();
            auto& s = x.loren;
            const float ich = x.lrSpalte(0);
            s.dinge = {ding(art, 1, s.fahrt + ich + 8)};
            int rumst = 0;
            for (int t = 0; t < 130; t++) {
                const float dx = s.dinge.empty() ? 99 : s.dinge[0].x - s.fahrt - ich;
                x.tick(taste({}, tut == 2 && t % 22 < 3, tut == 1 && dx < 1.6f && dx > 1)), rumst += war(x, EA::LrRumst);
            }
            const bool gut = (art == LR_LUECKE && tut == 1) || (art == LR_FELS && tut == 2);
            PRUEFE(rumst == !gut, "Ding %d, Antwort %d: %d-mal angeeckt", art, tut, rumst);
        }
    for (int frueh : {4, 16, 30}) {  // Der zweite Druck in der Luft ist der Doppelsprung. Der dritte kurz vor dem Landen wird vorgemerkt, viel zu früh nicht
        int lang = 0, zwei = 0, huepft = 0;
        for (int lauf = 0; lauf < 2; lauf++) {
            Welt x = gleis();
            for (int t = 0; t < (lauf ? 2 * lang : 200); t++) {
                x.tick(taste({}, false, t == 0 || t == 10 || (lauf && t == lang - frueh)));
                for (auto& e : x.ereignisse)
                    if (e.art == EA::LrHuepft && t) (e.nach.x > 0 ? zwei : huepft)++;
                if (!lauf && !lang && t > 12 && x.loren.lore[0].hoch <= 0) lang = t;
            }
        }
        PRUEFE(zwei == 2 && lang > 40, "Doppelsprung %d-mal, gelandet nach %d Takten", zwei, lang);
        PRUEFE(huepft == (frueh < 20), "%d Takte zu früh: %d-mal gehüpft", frueh, huepft);
    }
    {  // Ein Schlag kurz bevor der Fels in Reichweite ist, trifft noch. Wer gerade wackelt, fährt nicht durch den nächsten Fels
        Welt x = gleis();
        auto& s = x.loren;
        const float ich = x.lrSpalte(0);
        s.dinge = {ding(LR_FELS, 1, s.fahrt + ich + 6.2f)};
        int bricht = 0, rumst = 0;
        for (int t = 0; t < 60; t++) x.tick(taste({}, t == 1)), bricht += war(x, EA::LrBricht), rumst += war(x, EA::LrRumst);
        PRUEFE(bricht == 1 && !rumst, "zu früh gehauen: bricht %d, rumst %d", bricht, rumst);
        s.dinge = {ding(LR_FELS, 1, s.fahrt + ich + 2), ding(LR_FELS, 1, s.fahrt + ich + 4), ding(LR_BALKEN, 1, s.fahrt + ich + 6)};
        bricht = rumst = 0;
        for (int t = 0; t < 45; t++) x.tick(NIX), bricht += war(x, EA::LrBricht), rumst += war(x, EA::LrRumst);
        PRUEFE(rumst == 1 && bricht == 2, "im Wackeln: rumst %d, zerspringt %d", rumst, bricht);
    }
    for (int wo : {FLUCHT, LOREN})  // Wer gar nichts drückt, kommt nicht ans Ziel
        for (int st = 0; st < 3; st++)
            for (int n : {1, 2, 4}) {
                Welt x = neu(wo, n, Stufe(st));
                for (int t = 0; t < 300 * TAKT && x.kampf == wo && !x.gewonnen; t++) x.tick(NIX);
                PRUEFE(x.kampf == wo && !x.gewonnen, "Spiel %d, Stufe %d, %d Helden: Nichtstun gewinnt", wo, st, n);
            }
    {  // Zu oft angeeckt: Die Lore zerfällt, er fährt beim Freund mit und bekommt eine neue
        Welt x = gleis(2);
        int zerfaellt = 0, da = 0, mit = 0;
        for (int t = 0; t < 40 * TAKT && !da; t++) {
            if (t % 80 == 0 && !zerfaellt) x.loren.lore[0].wackelt = 0, x.glutPruef(1);
            zerfaellt = std::max(zerfaellt, int(x.loren.lore[0].raus > 0));
            x.tick(NIX), da += war(x, EA::LrNeu), mit += x.loren.lore[0].mit == 1;
        }
        PRUEFE(zerfaellt == 1 && da == 1 && mit > 5 * TAKT, "zerfällt %d, neu %d, fährt mit %d Takte", zerfaellt, da, mit);
    }
    {  // Steine sammeln. Reichen sie nicht, kommt eine Schleife, und dort liegen genug
        Welt x = gleis();
        auto& s = x.loren;
        s.dinge = {ding(LR_STEIN, 1, s.fahrt + x.lrSpalte(0) + 3), ding(LR_STEIN, 2, s.fahrt + x.lrSpalte(0) + 3)};
        for (int t = 0; t < 60; t++) x.tick(NIX);
        PRUEFE(s.steine == 1, "%d Steine", s.steine);
        s.bis = s.fahrt + 1;
        int schleife = 0;
        for (int t = 0; t < 60; t++) x.tick(NIX), schleife += war(x, EA::LrSchleife);
        PRUEFE(schleife == 1 && s.dinge.size() > 15, "Schleife %d, %zu Steine", schleife, s.dinge.size());
    }
    for (int st = 0; st < STUFEN; st++)
        for (uint32_t saat = 1; saat < 30; saat++) {  // In jeder Reihe bleibt ein Gleis frei, und von Reihe zu Reihe ist es nie weiter als zwei
            Welt x = neu(LOREN, 1, Stufe(st), saat);
            for (int r = 1; r <= LR_RUNDEN; r++) {
                x.spiel.runde = r, x.glutPruef(2);
                std::array<bool, LR_GLEISE> kann;
                kann.fill(true);
                auto& L = x.loren.dinge;
                for (size_t k = 0; k < L.size();) {
                    std::array<bool, LR_GLEISE> zu{};
                    const float wo = L[k].x;
                    for (; k < L.size() && std::fabs(L[k].x - wo) < 2.5f; k++)
                        if (L[k].art != LR_STEIN) zu[size_t(L[k].gleis)] = true, zu[size_t(L[k].gleis + (L[k].art == LR_BALKEN))] = true;
                    std::array<bool, LR_GLEISE> neuK{};
                    for (int g = 0; g < LR_GLEISE; g++)
                        for (int h = std::max(0, g - 1); h <= std::min(LR_GLEISE - 1, g + 1); h++) neuK[size_t(g)] = neuK[size_t(g)] || (kann[size_t(h)] && !zu[size_t(g)]);
                    kann = neuK;
                    if (std::count(kann.begin(), kann.end(), true) == 0) {
                        PRUEFE(false, "Stufe %d, Strecke %d: bei %.0f m kein Weg", st, r, wo);
                        break;
                    }
                }
                PRUEFE(L.size() > 20, "nur %zu Dinge", L.size());
            }
        }
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-6-1.json"), "6-1");
    PRUEFE(plan.kampf[FLUCHT].spiel == SA::Flucht && plan.kampf[LOREN].spiel == SA::Loren && plan.glut && plan.schlote.size() > 3, "Leveldatei");
    schlote(), gegnerarten(), flucht(), loren();
    for (int wo : {FLUCHT, LOREN}) {
        const std::array<EA, 6> was = wo == FLUCHT ? std::array<EA, 6>{EA::FuNochmal, EA::FuHeiss, EA::FuFaellt, EA::FuBricht, EA::FuMaus, EA::FuTrifft}
                                                   : std::array<EA, 6>{EA::LrNochmal, EA::LrRumst, EA::LrZerfaellt, EA::LrStein, EA::LrSchleife, EA::LrKlaut};
        puts(wo == FLUCHT ? "Flucht: Sekunden, noch einmal, heißer Po, Spalte, Geröll weg, Mäuse, Steinschlag" : "Loren: Sekunden, noch einmal, angeeckt, zerfallen, Steine, Schleifen, geklaut");
        for (float k : {.95f, .6f, .25f})
            for (int st = 0; st < STUFEN; st++)
                for (int n = 1; n <= 4; n++) {
                    float zeit = 0;
                    std::array<float, 6> z{};
                    for (int r = 0; r < runden; r++) {
                        Welt x = neu(wo, n, Stufe(st), uint32_t(11 + r * 7), true);
                        std::array<int, 4> voll{};
                        for (int i = 0; i < n; i++) voll[size_t(i)] = x.sp[size_t(i)].leben;
                        int t = 0;
                        for (; t < 600 * TAKT && x.kampf == wo && !x.gewonnen; t++) {
                            E4 e{};
                            for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
                            x.tick(e);
                            for (size_t q = 0; q < 6; q++) z[q] += float(war(x, was[q]));
                            for (int i = 0; i < n; i++)
                                if (!std::isfinite(x.sp[size_t(i)].pos.x) || !plan.kampf[size_t(wo)].f.drin(x.sp[size_t(i)].pos, -1.5f)) PRUEFE(false, "Held %d steht draußen", i), t = 1 << 20;
                        }
                        PRUEFE(t < 600 * TAKT || k < .5f || st == 3, "Spiel %d, Stufe %d, %d Helden, Können %.2f: hängt in Runde %d", wo, st, n, k, x.spiel.runde);
                        for (int i = 0; i < n; i++) PRUEFE(x.sp[size_t(i)].leben >= voll[size_t(i)], "Herz verloren");
                        zeit += float(t) / TAKT;
                    }
                    const float m = 1.f / float(runden);
                    printf("  Können %.2f, Stufe %d, %d Helden: %4.0f s  %4.1f  %4.1f  %4.1f  %4.1f  %4.1f  %4.1f\n", k, st, n, zeit * m, z[0] * m, z[1] * m, z[2] * m, z[3] * m, z[4] * m, z[5] * m);
                }
    }
    printf("Glutberg: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
