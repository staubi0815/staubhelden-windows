// W-5 „Das Auge des Sturms": Husch, Pusta, Wirbel, einzeln und zu dritt. Aufruf: test_winde [spur | messe <Runden>]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
namespace sim {
struct Pruefer {
    static void hieb(Welt& x, int g) { x.wiHieb(g, 0, {1, 0}); }
};
}  // namespace sim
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
static const char* PROBE = R"({"nummer": "W-5", "name": "Probe", "musik": "hoehle", "strand": true, "moor": true, "wolke": true, "haerte": [1, 1, 1, 1],
 "start": [0, 0], "ziel": [180, 0], "boden": [{"x": [-9, 190], "z": [-11, 11]}],
 "weg": [[0, 0], [30, 0], [70, 0], [110, 0], [150, 0], [180, 0]], "dinge": [], "ziele": ["a", "b", "c"], "buch": {"vor": [], "nach": []},
 "kampf": [{"x": [17, 43], "z": [-10, 10], "boss": "dreiwinde", "winde": [0]}, {"x": [57, 83], "z": [-10, 10], "boss": "dreiwinde", "winde": [1]},
  {"x": [97, 123], "z": [-10, 10], "boss": "dreiwinde", "winde": [2]}, {"x": [137, 163], "z": [-10, 10], "boss": "dreiwinde"}]})";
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
static void husch() {
    auto x = platz(0, 2, false);
    PRUEFE(x.kampf == 0 && x.boss.art == BA::DreiWinde && x.winde.zahl == 1 && x.zielStuecke() == 1, "Kampf %d, Winde %d, Stücke %d", x.kampf, x.winde.zahl, x.zielStuecke());
    const auto sack = x.winde.sack[0].ort;
    auto stehen = [&](E4& e, bool haelt) {  // 0 hält auf, 1 steht dahinter
        heil(x);
        const V2 h = x.ge[size_t(x.boss.teil[0])].pos;
        x.sp[0].pos = sack + V2{0, 1.1f}, e[0].hilf = haelt;
        if (x.wiAn() != WI_HUSCH || x.boss.t < x.boss.ansage) x.sp[1].pos = sack + norm(sack - h) * 2.2f;
    };
    int traf = 0, faengt = 0;
    PRUEFE(bis(x, [&] { traf += zaehl(x, EA::WiFaengt); return x.boss.z == BZ::Wanken; }, 900, [&](E4& e) { stehen(e, true), faengt += x.boss.ziel == 0 && x.wiAn() == WI_HUSCH && x.boss.t == 5; }), "Husch läuft nicht in den Sack");
    PRUEFE(faengt == 0, "Zu zweit zielt er auf den, der hält");
    PRUEFE(traf == 1, "gefangen %d", traf);
    auto y = platz(0, 2, false);
    int weh = 0;
    bis(y, [&] { return false; }, 700, [&](E4&) {
        for (auto& p : y.sp) weh += p.aktiv && p.leben < p.maxLeben;
        heil(y);
        for (int i : {0, 1}) y.sp[size_t(i)].pos = sack + V2{float(i) * 2, 2};
    });
    PRUEFE(weh > 0 && y.boss.z != BZ::Wanken, "Ohne Sack muss er treffen, weh %d", weh);
}
static void pusta() {
    for (bool offen : {true, false}) {
        auto x = platz(1, 1, false);
        int kling = 0, hatschi = 0, genommen = 0;
        bis(x, [&] { kling += zaehl(x, EA::PanzerKling), hatschi += zaehl(x, EA::WiHatschi), genommen += zaehl(x, EA::WiNimmt); return x.boss.z == BZ::Wanken; }, offen ? 1200 : 420, [&](E4& e) {
            heil(x), x.sp[0].schutz = 5;
            const V2 o = x.ge[size_t(x.boss.teil[0])].pos;
            if (x.wiTraegt(0) < 0) {
                for (auto& q : x.winde.kissen)
                    if (q.z == 2) x.sp[0].pos = q.o;
                e[0].hilf = x.takt % 8 < 4;
            } else {
                x.sp[0].pos = o + V2{0, 3.4f}, x.sp[0].blick = {0, -1};
                x.imFeldTest(x.sp[0].pos);
                e[0].angriff = x.winde.zahl && x.takt % 10 < 5 && x.wiSaugt() == offen && (!offen || x.boss.t > 25);
            }
        });
        PRUEFE(genommen > 0, "kein Kissen genommen");
        if (offen) PRUEFE(hatschi == 1 && x.boss.z == BZ::Wanken, "Hatschi %d", hatschi);
        else PRUEFE(hatschi == 0 && kling > 0, "Mund zu: Hatschi %d, Kling %d", hatschi, kling);
    }
}
static void wirbel() {
    for (int n : {1, 2}) {  // zu zweit hängt erst einer allein daran, dann beide
        auto x = platz(2, n, false);
        int auf = 0, rutscht = 0, band = 0;
        const bool ging = bis(x, [&] { auf += zaehl(x, EA::WiAuf), rutscht += zaehl(x, EA::WiRutscht), band += zaehl(x, EA::WiBand); return x.boss.z == BZ::Wanken; }, 2400, [&](E4& e) {
            heil(x);
            const bool zusammen = n == 1 || rutscht > 0;
            for (int i = 0; i < (zusammen ? n : 1); i++)
                if (x.wiDreht()) {
                    if (x.wiHaelt(i) < 0 && !x.winde.ruhe[size_t(i)]) x.sp[size_t(i)].pos = x.winde.band;
                    e[size_t(i)].hilf = true;
                }
            if (!zusammen) x.sp[1].pos = x.feldMitte() + V2{-11, 8}, x.sp[1].schutz = 5;
        });
        PRUEFE(ging && auf == 1, "zu %d: aufgedreht %d", n, auf);
        PRUEFE(n == 1 ? rutscht == 0 : rutscht > 0, "zu %d: gerutscht %d", n, rutscht);
    }
}
static void muede() {
    auto x = platz(3, 4, false);
    PRUEFE(x.winde.zahl == 3 && x.zielStuecke() == 3 && x.bossRunden() == 3, "drei Winde: %d, %d, %d", x.winde.zahl, x.zielStuecke(), x.bossRunden());
    auto fern = [&](E4&) {
        heil(x);
        for (int i = 0; i < 4; i++) x.sp[size_t(i)].schutz = 5, x.sp[size_t(i)].pos = x.feldMitte() + V2{-10.f + float(i), 8};
    };
    bis(x, [&] { return x.panzerDa(); }, 400, fern);
    x.windeTest(0);
    x.tick({});
    PRUEFE(x.wiMuede(0) && !x.wiMuede(1) && x.zielFertig() == 1, "Husch schläft nicht");
    int t = 0;
    PRUEFE(bis(x, [&] { t++; return !x.wiMuede(0); }, 1200, fern) && std::abs(t - x.wiLang()) < 8, "wacht nach %d statt %d auf", t, x.wiLang());
    x.windeTest(0), x.tick({});
    int wach = 0, knufft = 0;
    bis(x, [&] { knufft += zaehl(x, EA::WiKnufft), wach += zaehl(x, EA::WiWach); return false; }, 1500, [&](E4& e) {  // einer haut immer weiter, dann schläft er weiter
        fern(e);
        const auto& g = x.ge[size_t(x.boss.teil[0])];
        x.sp[0].pos = g.pos + V2{0, 1.5f}, e[0].ziel = {0, -1}, e[0].angriff = x.takt % 10 < 4;
    });
    PRUEFE(wach == 0 && x.wiMuede(0), "ist trotzdem %d mal aufgewacht, %d Schläge", wach, knufft);
    // Ein Schlag genau beim Einschlafen verkürzt den Schlaf nicht
    auto y = platz(3, 4, false);
    bis(y, [&] { return y.panzerDa(); }, 400, [&](E4&) { heil(y); });
    y.windeTest(0), Pruefer::hieb(y, y.boss.teil[0]);
    PRUEFE(y.winde.muede[0] == y.wiLang() && zaehl(y, EA::WiMuede) == 1, "Schlag beim Einschlafen: noch %d statt %d", y.winde.muede[0], y.wiLang());
    x.windeTest(1), x.windeTest(2);
    PRUEFE(x.boss.z == BZ::Wanken, "alle drei schlafen, aber kein K.O.");
}
struct Mass {
    double zeit = 0, bz = 0;
    int gut = 0, n = 0, stueck = 0, wach = 0, ko = 0;
    std::array<int, 5> weh{}, kam{};  // Schaden je Angriff, zuletzt: ohne Angriff
    std::array<int, 3> runde{}, lang{};
    int aussen = 0;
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
            const int an = x.wiAn();
            if (an >= 0 && x.boss.t == 1) m.kam[size_t(an)]++;
            x.tick(e);
            const int ph = std::clamp(x.boss.phase, 0, 2);
            m.lang[size_t(ph)]++;
            for (int i = 0; i < n; i++)
                if (const int d = vor[size_t(i)] - x.sp[size_t(i)].leben; d > 0) m.runde[size_t(ph)] += d, m.aussen += x.wiAussen(x.sp[size_t(i)].pos) ? d : 0;
            for (int i = 0; i < n; i++) m.weh[size_t(an < 0 ? 4 : an)] += std::max(0, vor[size_t(i)] - x.sp[size_t(i)].leben);
            m.ko += zaehl(x, EA::BossKo);
            m.stueck += zaehl(x, EA::PanzerAb), m.wach += zaehl(x, EA::WiWach);
        }
        m.n++, m.gut += x.boss.z == BZ::Befreit && !x.versuche, m.zeit += t / 60.;
    }
    return m;
}
int main(int argc, char** argv) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(PROBE, "probe");
    if (argc > 1 && !strcmp(argv[1], "messe")) {
        const int runden = argc > 2 ? atoi(argv[2]) : 12;
        for (int nr = 0; nr < 4; nr++)
            for (float k : {.8f, .95f}) {
                printf("%s, Können %.2f:", nr == 0 ? "Husch " : nr == 1 ? "Pusta " : nr == 2 ? "Wirbel" : "Alle  ", k);
                for (int n : {3, 4}) {
                    const auto m = lauf(nr, n, Stufe::Hardcore, k, runden);
                    printf("\n    zu %d %3d %% %4.0f s, Stücke %.1f, K.O. %.1f, wach %.1f, Schaden Husch %.1f (%d) Pusta %.1f (%d) Wirbel %.1f (%d) Hosen %.1f (%d) sonst %.1f", n, 100 * m.gut / m.n, m.zeit / m.n, double(m.stueck) / m.n, double(m.ko) / m.n, double(m.wach) / m.n,
                           double(m.weh[0]) / m.n, m.kam[0], double(m.weh[1]) / m.n, m.kam[1], double(m.weh[2]) / m.n, m.kam[2], double(m.weh[3]) / m.n, m.kam[3], double(m.weh[4]) / m.n);
                    if (nr == 3) printf("\n        je Runde Schaden %.0f %.0f %.0f, Sekunden %.0f %.0f %.0f, davon außen %.0f", double(m.runde[0]) / m.n, double(m.runde[1]) / m.n, double(m.runde[2]) / m.n, double(m.lang[0]) / 60 / m.n, double(m.lang[1]) / 60 / m.n, double(m.lang[2]) / 60 / m.n, double(m.aussen) / m.n);
                }
                puts("");
            }
        return 0;
    }
    husch(), pusta(), wirbel(), muede();
    for (int nr = 0; nr < 4; nr++)
        for (int n : {1, 2, 4}) {
            const auto m = lauf(nr, n, Stufe::Leicht, .8f, 4);
            printf("  Kampf %d zu %d auf Leicht: %d von %d, %.0f s, Stücke %.1f, aufgewacht %.1f\n", nr + 1, n, m.gut, m.n, m.zeit / m.n, double(m.stueck) / m.n, double(m.wach) / m.n);
            PRUEFE(m.gut >= 3, "Computerfreunde schaffen es nicht");
        }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
