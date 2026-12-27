// Trag das Licht in 3-2: Wind, Schutz, Schalen, Zuwerfen, Fauchen, Glöckchen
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
static Welt sturm(std::array<int, 4> h, Stufe st, uint32_t saat, int runde = 0) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr;
    const auto& f = p.kampf[nr].f;
    for (int t = 0; t < 900 && x.kampf != nr; t++) {
        for (int i = 0; i < 4; i++) x.sp[i].pos = V2{f.a.x + 3.f, f.mitte().z - 1.5f + i};
        x.haltepunkt = runde;
        x.tick({});
    }
    for (int t = 0; t < 300 && (x.wellenPause > 0 || x.spiel.runde == 0); t++) x.tick({});
    PRUEFE(x.kampf == nr && x.spiel.art == SA::Licht && x.spiel.runde == runde + 1);
    return x;
}
static void ruhig(Welt& x) {
    x.licht.gegnerPause = 999999;
    for (auto& g : x.ge) g.lebt = false;
}
static void nimm(Welt& x, int i) {  // Held i holt ihn aus der Schale
    for (int t = 0; t < 200 && x.lichtTraegt() != i; t++) {
        for (int k = 0; k < 4; k++) x.sp[k].pos = x.licht.ort + (k == i ? V2{0, 1.7f} : V2{-5.f, 3.f + k});
        x.tick({});
    }
    PRUEFE(x.lichtTraegt() == i);
}
// Steht mit Funkel frei im Wind. Zurück kommt, wie viel Kraft eine Böe kostet
static float boee(Welt x, int wie) {
    x.sp[0].pos = {x.plan.kampf[nr].f.a.x + 8, 5};
    x.licht.wz = WZ::Ruhe, x.licht.wt = 0, x.licht.pause = 1;
    float vor = 1;
    x.lichtTest(1);
    for (int t = 0; t < 900; t++) {
        E4 e{};
        if (wie == 3) e[0].abwehr = true;
        if (wie == 1) x.sp[1].pos = x.lichtPlatz();
        ruhig(x);
        x.tick(e);
        if (gab(x, EA::WindAus) || gab(x, EA::LichtAus)) return gab(x, EA::LichtAus) ? 1 : vor - x.licht.kraft;
    }
    return -1;
}
struct Lauf {
    int takte = 0, neu = 0, aus = 0, faellt = 0, wurf = 0, stoss = 0, glocken = 0, boeen = 0, frei = 0, freund = 0,
        weht = 0;
    bool fertig = false;
};
static Lauf laufe(Welt x, float koennen, int hoechstens = 60 * 60 * 10) {
    Lauf l;
    for (auto& q : x.sp) q.computer = q.aktiv;
    for (; l.takte < hoechstens && !x.verloren; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv) e[i] = computerspieler(x, i, koennen);
        x.tick(e);
        for (auto& q : x.ereignisse)
            l.neu += q.art == EA::Neustart, l.aus += q.art == EA::LichtAus, l.faellt += q.art == EA::LichtFaellt,
                l.wurf += q.art == EA::LichtWurf, l.stoss += q.art == EA::LichtStoss, l.boeen += q.art == EA::WindWeht;
        if (x.licht.wz == WZ::Weht && x.licht.z == LZ::Hand)
            l.weht++, l.frei += !x.licht.schutz, l.freund += x.licht.schutz == 1;
        PRUEFE(x.licht.kraft <= 1.001f);
        if (x.kampf < 0) {
            l.fertig = true;
            break;
        }
    }
    l.glocken = x.gesammelt;
    return l;
}
// Genau auf der Fußspur entlang: Das große Feuer brennt, auch wenn keine kleine Schale nah genug war
static void spurLauf() {
    Welt x = sturm({0, -1, -1, -1}, Stufe::Leicht, 5);
    for (int runde = 0; runde < 3; runde++) {
        PRUEFE(x.licht.nr == runde);
        nimm(x, 0);
        x.sp[0].pos.z = 2;
        for (int t = 0; t < 1800 && !x.licht.taut && !x.licht.pusten; t++) {
            ruhig(x), x.lichtTest(1);
            x.licht.pause = 999999, x.licht.wz = WZ::Ruhe;
            E4 e{};
            e[0].weg = {1, 0};
            x.tick(e);
        }
        PRUEFE(x.licht.taut || x.licht.pusten);
        for (int t = 0; t < 400 && x.licht.taut; t++) x.tick({});
    }
    PRUEFE(x.licht.pusten);
}
// Wer A hämmert, bekommt ihn trotzdem und wirft ihn nicht gleich weiter
static void haemmern() {
    for (int held = 0; held < 4; held++)
        for (int je : {10, 14, 20}) {
            Welt x = sturm({held, -1, -1, -1}, Stufe::Mittel, 9);
            x.sp[0].pos = x.licht.ort + V2{0, 1.75f}, x.sp[0].blick = {0, -1};
            int t = 0;
            for (; t < 200 && x.lichtTraegt() != 0; t++) {
                ruhig(x);
                E4 e{};
                e[0].angriff = t % je < 4;
                x.tick(e);
            }
            PRUEFE(t < 90);
            if (t >= 90) printf("  Held %d je %d: %d\n", held, je, t);
        }
}
// Legt der Träger den Controller weg, kann ein Freund übernehmen
static void traege() {
    Welt x = sturm({0, 1, -1, -1}, Stufe::Mittel, 3);
    nimm(x, 0);
    for (int t = 0; t < 400 && x.lichtTraegt() == 0; t++) {
        ruhig(x);
        x.licht.pause = 999999, x.licht.wz = WZ::Ruhe;
        x.sp[1].pos = x.sp[0].pos + V2{1.2f, 0};
        x.tick({});
        PRUEFE(t > 280 || x.lichtTraegt() == 0);
    }
    PRUEFE(x.lichtTraegt() == 1);
}
int main(int n, char** a) {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-3-2.json"), "3-2");
    for (size_t k = 0; k < p.kampf.size(); k++)
        if (p.kampf[k].spiel == SA::Licht) nr = int(k);
    PRUEFE(nr >= 0);
    if (n < 2) {
        spurLauf(), haemmern(), traege();
        auto x = sturm({0, 1, 2, 3}, Stufe::Mittel, 5);
        ruhig(x);
        nimm(x, 0);
        const float frei = boee(x, 0), freund = boee(x, 1), hand = boee(x, 3);
        printf("  Böe kostet frei %.2f, mit Freund %.2f, mit Händen %.2f\n", frei, freund, hand);
        PRUEFE(frei > .7f);
        PRUEFE(freund < .12f && freund >= 0);
        PRUEFE(hand < .5f && hand > .2f);
        for (int b = 0; b < 2; b++) {  // mit Funkel in der Hand geht kein R und kein B, das zeigt ein rotes X
            auto y = x;
            E4 e{};
            (b ? e[0].hoch : e[0].renn) = true, e[0].weg = {1, 0};
            y.tick(e);
            PRUEFE(gab(y, EA::GehtNicht) && y.sp[0].z == SZ::Frei);
        }
        {  // Zuwerfen und fangen
            auto y = x;
            y.sp[2].pos = y.sp[0].pos + V2{5, 0};
            for (int t = 0; t < 30; t++) y.tick({});
            E4 e{};
            e[0].angriff = true;
            y.tick(e);
            PRUEFE(gab(y, EA::LichtWurf));
            for (int t = 0; t < 40; t++) y.tick({});
            PRUEFE(y.lichtTraegt() == 2);
        }
        {  // Fauchen schubst weg und kostet Kraft
            auto y = x;
            const float k = y.licht.kraft;
            const int g = y.erzeuge(Art::Knochling, y.sp[0].pos + V2{1.6f, 0});
            y.ge[g].z = GZ::Laeuft;
            const int leben = y.ge[g].leben;
            E4 e{};
            e[0].spezial = true;
            y.tick(e);
            PRUEFE(gab(y, EA::LichtStoss) && y.licht.kraft < k - .1f && (!y.ge[g].lebt || y.ge[g].leben < leben));
        }
        {  // Geht er aus, wartet er in der letzten Schale. Ohne Funken beginnt der Abschnitt neu
            auto y = x;
            const int f = y.licht.funken;
            y.lichtTest(.0001f);
            y.sp[0].pos = y.licht.ort + V2{8, 0};
            for (int t = 0; t < 5 && y.licht.z != LZ::Schale; t++) y.tick({});
            PRUEFE(y.licht.z == LZ::Schale && y.licht.funken == f - 1);
            PRUEFE(laenge(y.licht.ort - y.lichtSchale(0)) < .01f);
            y.licht.funken = 0;
            nimm(y, 0);
            y.sp[0].pos = y.licht.ort + V2{8, 0};
            y.lichtTest(.0001f);
            bool neu = false;
            for (int t = 0; t < 200; t++) y.tick({}), neu |= gab(y, EA::Neustart);
            PRUEFE(neu && y.licht.funken >= 6);
        }
        {  // Niemand kommt durch die Eiswand, bevor die große Schale brennt
            auto y = x;
            E4 e{};
            for (auto& q : y.sp) q.pos = {y.lichtWand(0) - 8, 5.5f};  // weit genug weg von der Schale
            for (int i = 1; i < 4; i++) e[i].weg = {1, 0};
            for (int t = 0; t < 900; t++) ruhig(y), y.lichtTest(1), y.tick(e);
            PRUEFE(y.licht.nr == 0 && y.sp[1].pos.x > y.lichtWand(0) - 2);
            for (auto& s : y.sp) PRUEFE(s.pos.x < y.lichtWand(0) + .01f);
        }
    }
    const int runden = n > 1 ? atoi(a[1]) : 2;
    const std::array<int, 4> teams[4] = {{0, -1, -1, -1}, {0, 1, -1, -1}, {0, 1, 2, -1}, {0, 1, 2, 3}};
    for (int st = 0; st < 4; st++)
        for (int k = 0; k < 4; k++)
            for (float gut : {.35f, .9f}) {
                Lauf s;
                int fertig = 0;
                for (int r = 0; r < runden; r++) {
                    auto t = teams[k];
                    if (k == 0) t[0] = r % 4;
                    const Lauf l = laufe(sturm(t, Stufe(st), 100 + r * 17), gut);
                    fertig += l.fertig, s.takte += l.takte, s.neu += l.neu, s.aus += l.aus, s.faellt += l.faellt,
                        s.wurf += l.wurf, s.stoss += l.stoss, s.glocken += l.glocken, s.boeen += l.boeen,
                        s.frei += l.frei, s.freund += l.freund, s.weht += l.weht;
                }
                const float m = float(runden);
                printf(
                    "Stufe %d  zu %d  %.2f  fertig %d/%d  %4.0f s  neu %.1f  aus %.1f  faellt %.1f  wurf %.1f  fauchen "
                    "%.1f  "
                    "glocken %.1f  boeen %.1f  frei %2.0f %%  freund %2.0f %%\n",
                    st, k + 1, gut, fertig, runden, s.takte / 60 / m, s.neu / m, s.aus / m, s.faellt / m, s.wurf / m,
                    s.stoss / m, s.glocken / m, s.boeen / m, 100.f * s.frei / std::max(1, s.weht),
                    100.f * s.freund / std::max(1, s.weht));
                if (st < 2) PRUEFE(fertig == runden);
            }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
