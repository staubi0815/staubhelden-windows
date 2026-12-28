// Tauziehen mit dem Baumriesen in 2-5: festhalten, im richtigen Moment ziehen, Sieg und Niederlage
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b)                                                            \
    do {                                                                     \
        anzahl++;                                                            \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d  %s\n", __LINE__, #b); \
    } while (0)
using E4 = std::array<Eingabe, 4>;
static Werte w;
static LevelPlan p;
static int nr = -1;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool gab(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static Welt seil(int n, Stufe st, uint32_t saat) {
    Welt x;
    x.starteLevel(w, p, st, {0, n > 1 ? 1 : -1, n > 2 ? 2 : -1, n > 3 ? 3 : -1}, saat);
    x.kampfZahl = nr;
    for (int i = 0; i < 4; i++) x.sp[i].pos = p.kampf[nr].f.mitte() + V2{-3.f + 2 * i, 4};
    for (int t = 0; t < 400 && (x.boss.art == BA::Keiner || x.boss.z == BZ::Auftritt); t++) x.tick({});
    x.bossTest();
    for (int t = 0; t < 400 && !x.panzerDa(); t++) {
        for (auto& q : x.sp) q.leben = q.maxLeben;
        x.tick({});
    }
    x.zielTest();  // die Wurzeln sind verknotet
    PRUEFE(x.boss.z == BZ::Zieht && x.tau.z == TZ::Da && x.boss.phase == 1);
    return x;
}
static void hin(Welt& x) {
    int k = 0;
    for (auto& q : x.sp)
        if (q.aktiv) q.z = SZ::Frei, q.pos = x.tauPlatz(k++) + V2{0, .3f};
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-2-5.json"), "level-2-5.json");
    for (size_t i = 0; i < p.kampf.size(); i++)
        if (p.kampf[i].boss == BA::Baumriese) nr = int(i);
    E4 halt{}, zieh{};
    for (int i = 0; i < 4; i++) halt[i].sprung = zieh[i].sprung = zieh[i].angriff = true;
    puts("Alle halten und ziehen gemeinsam, wenn er schnauft: Er plumpst um");
    for (int st = 0; st < 4; st++)
        for (int n = 1; n <= 4; n++) {
            Welt x = seil(n, Stufe(st), 3);
            hin(x);
            const int leben = x.boss.leben;
            int t = 0, zusammen = 0;
            for (; t < 7200 && x.boss.z == BZ::Zieht; t++) {
                for (auto& g : x.ge)
                    if (g.art == Art::Wurzel) g.lebt = false;
                x.tick(x.tau.z == TZ::Schnauft && x.tau.t > 5 ? zieh : halt);
                zusammen += gab(x, EA::TauGemeinsam);
            }
            PRUEFE(x.boss.z == BZ::Wanken && x.boss.lohn && x.boss.leben == leben);
            PRUEFE(zusammen >= 4 && t > 60 * 12 && t < 60 * 45);
            if (n == 1 || n == 4) printf("  Stufe %d, %d Helden: %d s\n", st, n, t / 60);
        }
    puts("Wer zieht, während er sich stemmt, rutscht aus. Nur festhalten verliert langsam, loslassen schnell");
    {
        Welt x = seil(2, Stufe::Schwer, 5);
        hin(x);
        while (x.tau.z != TZ::Stemmt || x.tau.t < 30) x.tick(halt);
        const float vor = x.tau.zug;
        x.tick(zieh);
        PRUEFE(x.tau.zug < vor && x.tau.platz[0] < 0 && x.tau.rutscht[0] > 0 && gab(x, EA::TauRutscht));
        for (int t = 0; t < 60; t++) x.tick({});
        PRUEFE(x.tau.rutscht[0] == 0 && x.sp[0].z == SZ::Frei);
        PRUEFE(x.tau.platz[0] >= 0);  // packt von selbst wieder an
        Welt m = seil(2, Stufe::Mittel, 5);
        hin(m);
        while (m.tau.z != TZ::Stemmt || m.tau.t < 30) m.tick(halt);
        const float zug = m.tau.zug;
        m.tick(zieh);
        PRUEFE(m.tau.zug < zug && m.tau.platz[0] >= 0 && !m.tau.rutscht[0] && gab(m, EA::TauRutscht));
        puts("Y einmal tippen genügt, danach reicht A.");
        Welt a = seil(1, Stufe::Mittel, 5);
        hin(a);
        E4 y{}, nurA{};
        y[0].sprung = nurA[0].angriff = true;
        while (a.tau.t < 40) a.tick({});
        a.tick(y);
        PRUEFE(a.tau.platz[0] >= 0);
        while (a.tau.z != TZ::Schnauft || a.tau.t < 10) a.tick({});
        PRUEFE(a.tau.platz[0] >= 0);
        a.tick(nurA);
        PRUEFE(a.tau.ruck[0] > 0);
        int dauer[2];
        for (int a = 0; a < 2; a++) {
            Welt y = seil(2, Stufe::Mittel, 5);
            hin(y);
            for (int t = 0; t < 300; t++) y.tick(halt);
            if (a) y.tau.platz[1] = -1;  // einer lässt los
            dauer[a] = 0;
            bool verloren = false;
            for (; dauer[a] < 60 * 120 && !verloren; dauer[a]++) {
                for (auto& g : y.ge)
                    if (g.art == Art::Wurzel) g.lebt = false;
                y.tick(a ? E4{} : halt), verloren = gab(y, EA::TauVerloren);
            }
            PRUEFE(verloren && y.boss.z != BZ::Wanken);
        }
        printf("  halten %d s, loslassen %d s\n", dauer[0] / 60, dauer[1] / 60);
        PRUEFE(dauer[1] < dauer[0]);
    }
    puts("Tauziehen heißt hämmern: Wer im Schnaufen weiter zieht, ist schneller fertig, aber nicht beliebig schnell. Beim Stemmen hilft es nicht");
    for (int st = 0; st < 4; st++) {
        int runden[2] = {};
        for (int viel = 0; viel < 2; viel++) {
            Welt x = seil(1, Stufe(st), 3);
            hin(x);
            for (int t = 0; t < 60 * 90 && x.boss.z == BZ::Zieht; t++) {
                E4 e = halt;
                const bool schnauft = x.tau.z == TZ::Schnauft;
                e[0].angriff = schnauft && x.tau.t > 8 && (viel ? t % 6 < 3 : x.tau.t < 12);
                runden[viel] = x.tau.runde;
                x.sp[0].leben = x.sp[0].maxLeben;
                x.tick(e);
                PRUEFE(x.tau.nach[0] <= 5 && (viel || !x.tau.nach[0]));
            }
        }
        printf("  Stufe %d: einmal %d Runden, gehämmert %d\n", st, runden[0], runden[1]);
        PRUEFE(runden[1] < runden[0] && runden[1] >= 3);
    }
    puts("Steht niemand am Seil, geht es trotzdem weiter. Beim Neustart kommt das Seil nicht noch einmal");
    {
        Welt x = seil(1, Stufe::Leicht, 9);
        int t = 0;
        for (; t < 60 * 150 && x.boss.z == BZ::Zieht; t++) x.tick({});
        PRUEFE(x.boss.z != BZ::Zieht && t < 60 * 120);
    }
    puts("Macht jemand nicht mit, gewinnen die anderen trotzdem. Es dauert nie ewig");
    for (int n = 2; n <= 4; n++) {
        int gut = 0, lang = 0;
        for (int r = 0; r < 20; r++) {
            Welt x = seil(n, Stufe::Mittel, 300 + r);
            for (auto& q : x.sp) q.leben = q.maxLeben, q.z = SZ::Frei;
            x.sp[0].pos = p.kampf[nr].f.mitte() + V2{-9, 5};
            int t = 0;
            for (; t < 60 * 120 && x.boss.z == BZ::Zieht; t++) {
                E4 e{};
                for (int i = 1; i < n; i++) e[i] = computerspieler(x, i, .6f);
                x.tick(e);
            }
            gut += x.boss.z == BZ::Wanken, lang = std::max(lang, t / 60);
        }
        printf("  %d Helden, einer schaut zu: %d von 20, längstens %d s\n", n, gut, lang);
        PRUEFE(gut >= 12 && lang < 60);
    }
    puts("Mit Computerspielern, 20 Runden je Feld: gewonnen/Sekunden/ausgerutscht/verlorene Herzen");
    for (int st = 0; st < 4; st++)
        for (float k : {.2f, .6f, 1.f}) {
            printf("  %d %.1f |", st, k);
            for (int n = 1; n <= 4; n++) {
                int gut = 0, takte = 0, rutscht = 0, weh = 0;
                for (int r = 0; r < 20; r++) {
                    Welt x = seil(n, Stufe(st), 100 + r);
                    int vor = 0, nach = 0;
                    for (auto& q : x.sp) {
                        if (!q.aktiv) continue;
                        if (q.z == SZ::Blase) q.z = SZ::Frei;
                        q.leben = q.maxLeben, vor += q.leben, q.computer = true;
                    }
                    int t = 0;
                    for (; t < 60 * 120 && x.boss.z == BZ::Zieht; t++) {
                        E4 e{};
                        for (int i = 0; i < 4; i++)
                            if (x.sp[i].aktiv) e[i] = computerspieler(x, i, k);
                        x.tick(e);
                        rutscht += gab(x, EA::TauRutscht);
                    }
                    PRUEFE(x.boss.z != BZ::Zieht);
                    for (auto& q : x.sp) nach += q.aktiv ? q.leben : 0;
                    gut += x.boss.z == BZ::Wanken, takte += t, weh += vor - nach;
                }
                printf(" %2d/%3d/%4.1f/%4.1f |", gut, takte / 1200, rutscht / 20.f, weh / 20.f);
                if (st < 2 && k > .5f) PRUEFE(gut >= 16);
            }
            puts("");
        }
    printf("Tauziehen: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
