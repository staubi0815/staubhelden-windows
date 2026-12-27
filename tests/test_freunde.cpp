// 6-3: Feuerwerk und Alles auf einmal, samt der Computerspieler darin.
// Aufruf: test_freunde [Runden]. Gibt Dauer und Zwischenfälle je Stufe und Spielerzahl aus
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
static const char* const SN[STUFEN] = {"leicht", "mittel", "schwer", "hardcore"};
constexpr int FEUERWERK = 1, ZUGLEICH = 3;  // Kampfplätze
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
static E4 taste(V2 weg, bool a = false, bool b = false, bool y = false, bool xx = false) {
    E4 e{};
    e[0].weg = weg, e[0].angriff = a, e[0].hoch = b, e[0].sprung = y, e[0].spezial = xx;
    return e;
}
static void geh(Welt& x, V2 wo, float nah = .25f) {  // Platz 1 läuft geradewegs dorthin
    for (int t = 0; t < 900 && laenge(wo - x.lavaO(0)) > nah; t++) x.tick(taste(norm(wo - x.lavaO(0)) * std::min(1.f, laenge(wo - x.lavaO(0)))));
}
static void feuerwerk() {
    {  // Zielkreis bewegen, schießen, Vorrat, Kette
        Welt x = neu(FEUERWERK, 1, Stufe::Mittel);
        auto& s = x.feuerwerk;
        PRUEFE(x.fwLaeuft() && x.spiel.runde == 1 && s.kommt == 19, "startet nicht, %d Funken", s.kommt);
        for (int t = 0; t < 90; t++) x.tick(NIX);
        PRUEFE(laenge(x.lavaO(0) - x.fwPosten(0)) < .1f, "steht bei %.1f %.1f", x.lavaO(0).x, x.lavaO(0).z);
        const V2 z = s.ziel[0];
        for (int t = 0; t < 20; t++) x.tick(taste({0, -1}));
        PRUEFE(s.ziel[0].z < z.z - 3 && std::fabs(s.ziel[0].x - z.x) < .1f, "Zielkreis bei %.1f %.1f", s.ziel[0].x, s.ziel[0].z);
        for (int t = 0; t < 30; t++) x.tick(NIX);
        s.kommt = 0, s.funken.clear();
        FwFunke f;
        f.o = s.ziel[0], f.v = {0, .01f}, f.haus = 0, s.funken.push_back(f), f.o.x += 2.5f, s.funken.push_back(f), f.o.x += 1.7f, s.funken.push_back(f), f.o.x += 9, s.funken.push_back(f);
        int schuss = 0, faengt = 0;
        for (int t = 0; t < 120; t++) x.tick(taste({}, t == 1)), schuss += war(x, EA::FwSchuss), faengt += war(x, EA::FwFaengt);
        PRUEFE(schuss == 1 && faengt == 3 && s.kette == 2, "%d Schüsse, %d gefangen, %d übrig, Kette %d", schuss, faengt, int(s.funken.size()), s.kette);
        schuss = 0;
        for (int t = 0; t < 40; t++) x.tick(taste({}, t % 2)), schuss += war(x, EA::FwSchuss);
        PRUEFE(schuss == 3, "%d Raketen auf einmal", schuss);
    }
    {  // Der Riesenfunke braucht drei Treffer. Goldregen
        Welt x = neu(FEUERWERK, 1, Stufe::Mittel);
        auto& s = x.feuerwerk;
        for (int t = 0; t < 90; t++) x.tick(NIX);
        s.funken.clear(), s.kommt = 5, s.warte = 9999;
        FwFunke f;
        f.art = 2, f.leben = 3, f.o = s.ziel[0], f.v = {0, .01f}, s.funken.push_back(f);
        int n = 0;
        auto ruhig = [&](const E4& e) { s.warte = 9999, x.tick(e); };
        for (; n < 6 && !s.funken.empty(); n++)
            for (int t = 0; t < 100; t++) ruhig(taste({}, t == 1));
        PRUEFE(n == 3, "%d Treffer", n);
        f.leben = 3, f.o = s.ziel[0], s.funken = {f}, s.knalle.clear(), s.vorrat[0] = 3;  // zwei Kugeln, die sich überlappen, zählen zweimal, nicht im Wechsel
        for (int t = 0; t < 100; t++) ruhig(taste({}, t == 1 || t == 11));
        PRUEFE(s.funken.size() == 1 && s.funken[0].leben == 1, "zwei Kugeln zugleich: %d übrig", s.funken.empty() ? 0 : s.funken[0].leben);
        s.funken.clear(), s.knalle.clear();
        s.topf = x.fwTopfVoll();
        for (int k = 0; k < 6; k++) f.art = 0, f.leben = 1, f.o = s.ziel[0] + V2{2.f * float(k) - 5, 0}, s.funken.push_back(f);
        for (int t = 0; t < 120; t++) ruhig(taste({}, false, false, false, t == 1));
        PRUEFE(s.funken.empty() && s.topf < 9, "Gold: %d übrig, Topf %d", int(s.funken.size()), s.topf);
    }
    {  // Niemand tut etwas: Die Lichter gehen aus, dann beginnt die Welle leichter von vorn
        Welt x = neu(FEUERWERK, 2, Stufe::Hardcore);
        auto& s = x.feuerwerk;
        const int zuerst = s.ganz;
        int aus = 0, nochmal = 0;
        for (int t = 0; t < 120 * TAKT && !nochmal; t++) {
            aus += war(x, EA::FwHaus);
            x.sp[0].regt = x.takt;  // dabei ist er, er trifft nur nichts. Wer gar nicht spielt, dem wird es auch nicht leichter gemacht
            x.tick(NIX), nochmal += war(x, EA::FwNochmal);
        }
        PRUEFE(aus >= 6 && nochmal == 1 && s.versuch == 1 && (x.spiel.runde > 1 || s.ganz < zuerst) && s.licht[0] && x.sp[0].leben == x.sp[0].maxLeben, "%d Häuser, %d-mal neu, %d statt %d", aus, nochmal, s.ganz, zuerst);
    }
    {  // Jeder steht am Golem in seiner Farbe, allein in der Mitte. Kein Goldregen ohne vollen Topf, und knapp zu früh wird gemerkt
        Welt x = neu(FEUERWERK, 1, Stufe::Mittel), y = neu(FEUERWERK, 4, Stufe::Mittel);
        PRUEFE(x.fwGolemVon(0) == 1 && y.fwGolemVon(0) == 0 && y.fwGolemVon(1) == 1 && y.fwGolemVon(2) == 2 && y.fwGolemVon(3) == 1, "falscher Golem");
        for (int t = 0; t < 90; t++) x.tick(NIX);
        x.tick(taste({}, false, false, false, true));
        PRUEFE(war(x, EA::WinkNein) == 1, "X bleibt stumm");
        x.tick(NIX), x.feuerwerk.vorrat[0] = .8f;
        int schuss = 0;
        for (int t = 0; t < 40; t++) x.tick(taste({}, t == 0)), schuss += war(x, EA::FwSchuss);
        PRUEFE(schuss == 1, "knapp zu früh: %d Schüsse", schuss);
    }
    {  // Wer nie etwas drückt, gewinnt nicht
        Welt x = neu(FEUERWERK, 1, Stufe::Leicht);
        for (int t = 0; t < 300 * TAKT && x.kampf >= 0; t++) x.tick(NIX);
        PRUEFE(x.kampf >= 0 && x.feuerwerk.versuch <= 1, "Nichtstun gewinnt, Versuch %d", x.feuerwerk.versuch);
    }
}
static void zugleich() {
    {  // Eis holen und dem Yeti bringen, auf dem Schleimkönig hüpfen
        Welt x = neu(ZUGLEICH, 1, Stufe::Mittel);
        auto& s = x.zg;
        PRUEFE(x.zgLaeuft() && s.freund[ZG_SCHLEIM].da && s.freund[ZG_YETI].da && !s.freund[ZG_GOLEM].da, "startet nicht");
        x.sp[0].pos = x.lavaOrt(ZG_EIS + V2{-2, 0}), x.tick(taste({}, false, false, true)), x.tick(NIX);
        PRUEFE(x.zgTraegt(0) >= 0 && s.dinge[0].art == ZG_YETI, "kein Eis");
        x.sp[0].pos = x.lavaOrt(ZG_ORT[ZG_YETI] + V2{0, 6});
        geh(x, ZG_ORT[ZG_YETI] + V2{0, 2.2f});
        PRUEFE(s.freund[ZG_YETI].hat == 1 && x.zgTraegt(0) < 0, "Yeti hat %d", s.freund[ZG_YETI].hat);
        // geworfen geht es auch
        x.sp[0].pos = x.lavaOrt(ZG_EIS + V2{-2, 0}), x.tick(taste({}, true)), x.tick(NIX);
        x.sp[0].pos = x.lavaOrt(ZG_ORT[ZG_YETI] + V2{0, 6.5f}), x.tick(taste({0, -.3f})), x.tick(taste({}, true));
        for (int t = 0; t < 50; t++) x.tick(NIX);
        PRUEFE(s.freund[ZG_YETI].hat == 2, "Yeti hat %d", s.freund[ZG_YETI].hat);
        x.sp[0].pos = x.lavaOrt(ZG_ORT[ZG_SCHLEIM] + V2{-2.6f, 0}), x.tick(taste({}, false, true)), x.tick(NIX);
        PRUEFE(s.auf[0] > 0, "nicht auf dem Schleimkönig");
        for (int t = 0; t < 3 * ZG_HUPF; t++) x.tick(NIX);
        PRUEFE(s.freund[ZG_SCHLEIM].hat == 0, "zählt von allein: %d", s.freund[ZG_SCHLEIM].hat);
        for (int k = 0; k < 2; k++) {
            while (s.auf[0] != (k ? ZG_HUPF - 5 : 10)) x.tick(NIX);
            x.tick(taste({}, false, true));
            while (s.auf[0] != 3) x.tick(NIX);
        }
        PRUEFE(s.freund[ZG_SCHLEIM].hat == 3, "zwei Hüpfer, einer im Takt: %d", s.freund[ZG_SCHLEIM].hat);
        for (int t = 0; t < 80; t++) x.tick(taste({-1, 0}));
        PRUEFE(!s.auf[0] && x.lavaO(0).x < ZG_ORT[ZG_SCHLEIM].x - 2, "kommt nicht herunter");
        // Alles beisammen: Superkraft, dann die zweite Runde. Dort niest der Drache
        s.freund[ZG_YETI].bereit = s.freund[ZG_SCHLEIM].bereit = 1;
        int knall = 0;
        for (int t = 0; t < 240; t++) x.tick(NIX), knall += war(x, EA::ZgKnall);
        PRUEFE(knall == 1 && x.spiel.runde == 2 && s.tor == 1 && s.freund[ZG_GOLEM].da && s.dinge.size() == 1 && s.dinge[0].art == ZG_KOPF, "Runde %d, Tor %d", x.spiel.runde, s.tor);
        int purzelt = 0, ha = 0;
        x.sp[0].pos = x.lavaOrt({20, 1});
        for (int t = 0; t < 30 * TAKT && !purzelt; t++) x.tick(NIX), ha += war(x, EA::ZgHa), purzelt += war(x, EA::ZgPurzelt);
        for (int t = 0; t < 70; t++) x.tick(NIX);
        PRUEFE(ha == 1 && purzelt == 1 && x.lavaO(0).x < 15 && x.sp[0].leben == x.sp[0].maxLeben, "Ha %d, purzelt %d, steht bei %.1f", ha, purzelt, x.lavaO(0).x);
        x.sp[0].pos = x.lavaOrt(ZG_STEIN[1] - V2{1.6f, 0}), purzelt = 0;
        int hatschi = 0;
        for (int t = 0; t < 30 * TAKT && !hatschi; t++) x.tick(NIX), hatschi += war(x, EA::ZgHatschi), purzelt += war(x, EA::ZgPurzelt);
        PRUEFE(hatschi == 1 && !purzelt, "hinter dem Stein purzelt man");
    }
    {  // Glut ist heiß: Man lässt sie fallen. Ein Freund fängt sie. Der Kopf läuft davon, wird gefangen und fällt wieder ab
        Welt x = neu(ZUGLEICH, 2, Stufe::Mittel);
        auto& s = x.zg;
        x.spiel.runde = 2;
        s.freund = {}, s.freund[ZG_GOLEM].da = s.freund[ZG_RITTER].da = true;
        ZgDing d;
        d.art = ZG_GOLEM, d.z = 1, d.wer = 0, s.dinge = {d};
        x.sp[0].pos = x.lavaOrt({5, 1}), x.sp[1].pos = x.lavaOrt({12, 1});
        int autsch = 0, faengt = 0;
        for (int t = 0; t < 130; t++) x.tick(NIX), autsch += war(x, EA::ZgAutsch);
        PRUEFE(autsch == 1 && s.dinge[0].z == 0, "Autsch %d", autsch);
        for (int t = 0; t < 50; t++) x.tick(NIX);
        geh(x, s.dinge[0].o, 1.2f), x.tick(taste({.3f, 0}, false, false, true)), x.tick(taste({.3f, 0})), x.tick(taste({.3f, 0}, true));
        for (int t = 0; t < 50; t++) x.tick(NIX), faengt += war(x, EA::ZgFaengt);
        PRUEFE(faengt == 1 && x.zgTraegt(1) == 0, "gefangen %d", faengt);
        d.art = ZG_KOPF, d.z = 0, d.wer = -1, d.t = 0, d.o = {13, 1}, s.dinge = {d};
        x.sp[0].pos = x.lavaOrt({11, 1}), x.sp[1].pos = x.lavaOrt({2, 8});
        for (int t = 0; t < 60; t++) x.tick(NIX);
        PRUEFE(laenge(s.dinge[0].o - x.lavaO(0)) > 3, "Kopf bleibt liegen, %.1f m", laenge(s.dinge[0].o - x.lavaO(0)));
        s.dinge[0].z = 1, s.dinge[0].wer = 0, x.sp[0].pos = x.lavaOrt(ZG_ORT[ZG_RITTER] + V2{0, -2.5f});
        int ab = 0;
        x.tick(NIX);
        PRUEFE(s.freund[ZG_RITTER].hat == 1 && x.zgTraegt(0) < 0, "Ritter hat %d", s.freund[ZG_RITTER].hat);
        for (int t = 0; t < 100; t++) x.tick(NIX), ab += war(x, EA::ZgKopfAb);
        PRUEFE(ab == 1, "Kopf fällt %d-mal ab", ab);
    }
    {  // Letzte Runde: Wer zu lange wartet, wird müde
        Welt x = neu(ZUGLEICH, 2, Stufe::Mittel);
        auto& s = x.zg;
        x.spiel.runde = 3;
        for (auto& f : s.freund) f.da = true;
        s.freund[ZG_YETI].hat = x.zgSoll(ZG_YETI), s.freund[ZG_YETI].bereit = 1;
        int muede = 0;
        for (int t = 0; t < 60 * TAKT; t++) x.tick(NIX), muede += war(x, EA::ZgMuede);
        s.freund[ZG_RITTER].hat = x.zgSoll(ZG_RITTER) - 1, s.freund[ZG_GOLEM].hat = x.zgSoll(ZG_GOLEM) - 1, s.freund[ZG_GOLEM].bereit = 0;
        PRUEFE(muede == 1 && !s.freund[ZG_YETI].bereit && s.freund[ZG_YETI].hat == x.zgSoll(ZG_YETI) - 1, "müde %d", muede);
        s.uhr = 200 * TAKT - 2;  // nach langer Zeit wird weniger verlangt, und das gilt sofort
        for (int t = 0; t < 5; t++) x.tick(NIX);
        PRUEFE(s.freund[ZG_GOLEM].bereit && s.freund[ZG_YETI].bereit && s.freund[ZG_GOLEM].hat == x.zgSoll(ZG_GOLEM), "Golem hat %d von %d", s.freund[ZG_GOLEM].hat, x.zgSoll(ZG_GOLEM));
    }
    {  // Was nicht geht, sagt ein rotes X: nichts zum Nehmen, Springen mit Ding, das Falsche für diesen Freund
        Welt x = neu(ZUGLEICH, 1, Stufe::Mittel);
        auto& s = x.zg;
        x.sp[0].pos = x.lavaOrt({18, 0}), x.tick(NIX), x.tick(taste({}, true));
        PRUEFE(war(x, EA::WinkNein) == 1, "A ins Leere bleibt stumm");
        ZgDing d;
        d.art = ZG_YETI, d.z = 1, d.wer = 0, s.dinge = {d};
        x.tick(NIX), x.tick(taste({}, false, true));
        PRUEFE(war(x, EA::WinkNein) == 1 && x.sp[0].y < .1f, "B mit Eis bleibt stumm");
        x.sp[0].pos = x.lavaOrt(ZG_ORT[ZG_SCHLEIM] + V2{0, -4}), x.tick(taste({0, .3f})), x.tick(taste({}, true));
        PRUEFE(war(x, EA::ZgWirft) == 1 && war(x, EA::WinkNein) == 1, "Eis für den Schleimkönig: geworfen %d, X %d", war(x, EA::ZgWirft), war(x, EA::WinkNein));
        x = neu(ZUGLEICH, 1, Stufe::Mittel);  // herunter vom Schleimkönig: ein Viertel Sekunde weglaufen
        x.sp[0].pos = x.lavaOrt(ZG_ORT[ZG_SCHLEIM] + V2{-2.6f, 0}), x.tick(taste({}, false, true)), x.tick(NIX);
        for (int t = 0; t < 16; t++) x.tick(taste({-1, 0}));
        PRUEFE(!x.zg.auf[0], "kommt nicht herunter");
    }
}
int main(int c, char** v) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-6-3.json"), "6-3");
    PRUEFE(plan.kampf[FEUERWERK].spiel == SA::Feuerwerk && plan.kampf[ZUGLEICH].spiel == SA::Zugleich && plan.glut, "Leveldatei");
    feuerwerk(), zugleich();
    for (int wo : {FEUERWERK, ZUGLEICH}) {
        const std::array<EA, 6> was = wo == FEUERWERK ? std::array<EA, 6>{EA::FwSchuss, EA::FwFaengt, EA::FwHaus, EA::FwGold, EA::FwNochmal, EA::FwLeer}
                                                      : std::array<EA, 6>{EA::ZgGibt, EA::ZgPurzelt, EA::ZgAutsch, EA::ZgSchmilzt, EA::ZgMuede, EA::ZgFaengt};
        puts(wo == FEUERWERK ? "Feuerwerk: Sekunden, Schüsse, gefangen, Häuser, Gold, noch mal, leer" : "Alles auf einmal: Sekunden, gegeben, gepurzelt, autsch, geschmolzen, müde, gefangen");
        for (float k : {.95f, .6f, .25f})
            for (int st = 0; st < STUFEN; st++)
                for (int n = 1; n <= 4; n++) {
                    float zeit = 0;
                    std::array<float, 6> z{};
                    for (int r = 0; r < runden; r++) {
                        Welt x = neu(wo, n, Stufe(st), uint32_t(11 + r * 7), true);
                        int t = 0;
                        for (; t < 15 * 60 * TAKT && x.kampf >= 0; t++) {
                            E4 e{};
                            for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
                            x.tick(e);
                            for (size_t q = 0; q < 6; q++) z[q] += float(war(x, was[q])) / float(runden);
                        }
                        PRUEFE(x.kampf < 0, "Platz %d, Stufe %d, %d Spieler, Können %.2f, Saat %d hängt in Runde %d (Schleim %d, Yeti %d, Golem %d, Ritter %d)", wo, st, n, k, r, x.spiel.runde, x.zg.freund[0].hat, x.zg.freund[1].hat, x.zg.freund[2].hat, x.zg.freund[3].hat);
                        float ruck = 0;  // danach versetzt es niemanden
                        for (int m = 0; m < 90 && x.kampf < 0; m++) {
                            const auto alt = x.sp;
                            x.tick(NIX);
                            for (size_t i = 0; i < size_t(n); i++) ruck = std::max(ruck, laenge(x.sp[i].pos - alt[i].pos));
                        }
                        PRUEFE(ruck < 1, "Platz %d, Stufe %d, %d Spieler: Ruck von %.1f m nach dem Ende", wo, st, n, ruck);
                        zeit += float(t) / TAKT / float(runden);
                    }
                    printf("  Können %.2f %-9s %d: %4.0f s", k, SN[st], n, zeit);
                    for (float q : z) printf(" %5.1f", q);
                    puts("");
                }
    }
    printf("Freunde: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
