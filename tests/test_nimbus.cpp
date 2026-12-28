// W-6 „Nimbus, der Himmelswal": Luft anhalten, trinken, erschrecken. Aufruf: test_nimbus [messe <Runden>]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static Werte werte;
static LevelPlan plan;
static int anzahl = 0, fehler = 0;
#define PRUEFE(b, ...)                                                      \
    do {                                                                    \
        anzahl++;                                                           \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""); \
    } while (0)
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static const char* PROBE = R"({"nummer": "W-6", "name": "Probe", "musik": "hoehle", "strand": true, "moor": true, "wolke": true, "haerte": [1, 1, 1, 1],
 "start": [0, 0], "ziel": [180, 0], "boden": [{"x": [-9, 190], "z": [-11, 11]}],
 "weg": [[0, 0], [30, 0], [70, 0], [110, 0], [150, 0], [180, 0]], "dinge": [], "ziele": ["a", "b", "c"], "buch": {"vor": [], "nach": []},
 "kampf": [{"x": [17, 43], "z": [-10, 10], "boss": "nimbus", "nimbus": 0}, {"x": [57, 83], "z": [-10, 10], "boss": "nimbus", "nimbus": 1},
  {"x": [97, 123], "z": [-10, 10], "boss": "nimbus", "nimbus": 2}]})";
static int zaehl(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt platz(int nr, int n, bool computer, Stufe s = Stufe::Hardcore, uint32_t saat = 5) {
    auto q = plan;
    q.kampf = {plan.kampf[size_t(nr)]};
    q.start = q.kampf[0].f.mitte() + V2{0, 5};
    q.weg = {q.start, q.kampf[0].f.mitte(), {180, 0}};
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = int((uint32_t(i) + saat) % HELDEN);
    x.starteLevel(werte, q, s, h, saat);
    for (auto& p : x.sp) p.gelernt = p.aktiv, p.computer = p.aktiv && computer;
    for (int t = 0; t < 400 && x.kampf < 0; t++) x.tick({});
    return x;
}
static void heil(Welt& x) {
    for (auto& p : x.sp)
        if (p.aktiv) p.leben = p.maxLeben;
}
static void leer(Welt& x) {  // ohne sein Gefolge
    x.boss.panzer.schar = 9999;
    for (auto& g : x.ge)
        if (g.lebt && int(g.art) < ARTEN) g.lebt = false;
}
static bool bis(Welt& x, auto wann, int lang, auto tun) {
    for (int t = 0; t < lang; t++) {
        if (wann()) return true;
        E4 e;
        leer(x), tun(e);
        x.tick(e);
    }
    return wann();
}
static void ruecken() {
    for (int fehlt : {0, 1}) {  // halten alle fest, bleibt der Hicks stecken. Lässt einer los, fliegt der
        auto x = platz(0, 3, false);
        PRUEFE(x.boss.art == BA::Nimbus && x.nimbus.teil == NI_RUECKEN && x.zielStuecke() == 2 && x.bossRunden() == 2, "Teil %d, Stücke %d, Runden %d", x.nimbus.teil, x.zielStuecke(), x.bossRunden());
        int steckt = 0, hicks = 0, fliegt = 0;
        const bool ging = bis(x, [&] { steckt += zaehl(x, EA::NiSteckt), hicks += zaehl(x, EA::NiHicks), fliegt += zaehl(x, EA::NiFliegt); return x.boss.z == BZ::Wanken; }, fehlt ? 1500 : 4200, [&](E4& e) {
            heil(x);
            for (int i = 0; i < 3 - fehlt; i++)
                if (x.niHolt()) x.sp[size_t(i)].pos = x.nimbus.seil[size_t(i)] + V2{0, .6f}, e[size_t(i)].hilf = true;
        });
        if (fehlt) PRUEFE(!ging && !steckt && hicks > 0 && fliegt == hicks, "steckt %d, Hicks %d, fliegt %d", steckt, hicks, fliegt);
        else PRUEFE(ging && steckt == 2 && !hicks, "K.O. %d, steckt %d, Hicks %d", ging, steckt, hicks);
    }
}
static void maul() {
    for (bool offen : {true, false}) {
        auto x = platz(1, 1, false);
        int kling = 0, schluck = 0, genommen = 0;
        bis(x, [&] { kling += zaehl(x, EA::PanzerKling), schluck += zaehl(x, EA::NiSchluck), genommen += zaehl(x, EA::WiNimmt); return x.boss.z == BZ::Wanken; }, offen ? 5000 : 420, [&](E4& e) {
            heil(x), x.sp[0].schutz = 5;
            const V2 o = x.ge[size_t(x.boss.teil[0])].pos;
            if (x.wiTraegt(0) < 0) {
                for (auto& q : x.winde.kissen)
                    if (q.z == 2) x.sp[0].pos = q.o;
                e[0].hilf = x.takt % 8 < 4;
            } else {
                x.sp[0].pos = o + V2{-5, 0}, x.sp[0].blick = {1, 0};
                e[0].angriff = x.takt % 10 < 5 && x.niSaugt() == offen && (!offen || x.boss.t > 25);
            }
        });
        PRUEFE(genommen > 0, "keine Regenwolke genommen");
        if (offen) PRUEFE(schluck == 3 && x.boss.z == BZ::Wanken, "Schlucke %d", schluck);
        else PRUEFE(schluck == 0 && kling > 0, "Maul zu: Schlucke %d, Kling %d", schluck, kling);
    }
}
static void bauch() {
    auto x = platz(2, 2, false);
    PRUEFE(x.zielStuecke() == 2, "Schatten %d", x.zielStuecke());
    for (bool eigener : {true, false}) {  // erst haut jeder auf seinen eigenen, dann auf den des anderen
        int traf = 0, weg = 0, kling = 0;
        const bool ging = bis(x, [&] { traf += zaehl(x, EA::NiTrifft), weg += zaehl(x, EA::NiZerplatzt), kling += zaehl(x, EA::PanzerKling); return x.boss.z == BZ::Wanken; }, eigener ? 500 : 1800, [&](E4& e) {
            heil(x);
            for (int i : {0, 1})
                for (auto& q : x.nimbus.schatten)
                    if (q.ge >= 0 && (q.wem == i) == eigener) {
                        const auto& g = x.ge[size_t(q.ge)];
                        x.sp[size_t(i)].schutz = 5, x.sp[size_t(i)].pos = g.pos + V2{0, 1.3f}, x.sp[size_t(i)].blick = {0, -1}, e[size_t(i)].ziel = {0, -1}, e[size_t(i)].angriff = x.takt % 10 < 4;
                    }
        });
        if (eigener) PRUEFE(!ging && !traf && !weg && kling > 0, "eigener: getroffen %d, weg %d, Kling %d", traf, weg, kling);
        else PRUEFE(ging && weg == 2, "anderer: K.O. %d, weg %d, getroffen %d", ging, weg, traf);
    }
    bis(x, [&] { return x.boss.z == BZ::Laeuft; }, 900, [&](E4&) { heil(x); });
    int steht = 0;
    for (auto& q : x.nimbus.schatten) steht += q.ge >= 0;
    PRUEFE(x.panzerDa() && steht == x.zielStuecke() - x.zielFertig() && x.zielFertig() == 1, "nach dem K.O. stehen %d Schatten, es fehlen %d", steht, x.zielStuecke() - x.zielFertig());
    auto y = platz(2, 1, false);  // allein muss es auch gehen
    PRUEFE(y.zielStuecke() == 1 && y.niTrifft(0, y.nimbus.schatten[0].wem), "allein trifft er nicht");
}
struct Mass {
    double zeit = 0;
    int gut = 0, n = 0, stueck = 0, ko = 0, hicks = 0;
    std::array<int, 5> weh{}, kam{};  // Schaden je Angriff, zuletzt: ohne Angriff
};
static Mass lauf(int nr, int n, Stufe s, float k, int runden, float mal = 1) {
    Mass m;
    for (int r = 0; r < runden; r++) {
        auto x = platz(nr, n, true, s, uint32_t(11 + r * 7));
        x.plan.haerte = {mal, mal, mal, mal};
        int t = 0;
        for (; t < 60 * 60 * 10 && x.boss.z != BZ::Befreit && !x.verloren; t++) {
            E4 e;
            for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
            std::array<int, 4> vor{};
            for (int i = 0; i < n; i++) vor[size_t(i)] = x.sp[size_t(i)].leben;
            const int an = x.niAn();
            if (an >= 0 && x.boss.t == 1) m.kam[size_t(an)]++;
            x.tick(e);
            for (int i = 0; i < n; i++) m.weh[size_t(an < 0 ? 4 : an)] += std::max(0, vor[size_t(i)] - x.sp[size_t(i)].leben);
            m.ko += zaehl(x, EA::BossKo), m.stueck += zaehl(x, EA::PanzerAb), m.hicks += zaehl(x, EA::NiHicks);
        }
        m.n++, m.gut += x.boss.z == BZ::Befreit && !x.versuche, m.zeit += t / 60.;
    }
    return m;
}
int main(int argc, char** argv) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(PROBE, "probe");
    const char* const NAME[] = {"Rücken", "Maul  ", "Bauch "};
    if (argc > 1 && !strcmp(argv[1], "messe")) {
        const int runden = argc > 2 ? atoi(argv[2]) : 12;
        for (int nr = 0; nr < 3; nr++)
            for (float k : {.8f, .95f}) {
                printf("%s, Können %.2f:", NAME[nr], k);
                for (int n : {3, 4}) {
                    const auto m = lauf(nr, n, Stufe::Hardcore, k, runden);
                    printf("\n    zu %d %3d %% %4.0f s, Stücke %.1f, K.O. %.1f, Hicks %.1f, Schaden Aufgabe %.1f (%d) Welle %.1f (%d) Regen %.1f (%d) Reihen %.1f (%d) sonst %.1f", n, 100 * m.gut / m.n, m.zeit / m.n, double(m.stueck) / m.n, double(m.ko) / m.n, double(m.hicks) / m.n,
                           double(m.weh[0]) / m.n, m.kam[0], double(m.weh[1]) / m.n, m.kam[1], double(m.weh[2]) / m.n, m.kam[2], double(m.weh[3]) / m.n, m.kam[3], double(m.weh[4]) / m.n);
                }
                puts("");
            }
        return 0;
    }
    ruecken(), maul(), bauch();
    for (int nr = 0; nr < 3; nr++)
        for (int n : {1, 2, 4}) {
            const auto m = lauf(nr, n, Stufe::Leicht, .8f, 4);
            printf("  %s zu %d auf Leicht: %d von %d, %.0f s, Stücke %.1f, Hicks %.1f\n", NAME[nr], n, m.gut, m.n, m.zeit / m.n, double(m.stueck) / m.n, double(m.hicks) / m.n);
            PRUEFE(m.gut >= 3, "Computerfreunde schaffen es nicht");
        }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
