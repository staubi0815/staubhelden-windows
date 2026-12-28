// 4-5 „Lanzenstechen": Ringe, Hürden, rote Bahn, A im richtigen Augenblick, Wiederholung, Ehrenrunde, Computerspieler.
// Aufruf: test_lanze [Runden]. Gibt Dauer, Wiederholungen und Plumpser je Stufe und Spielerzahl aus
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
static Welt neu(int n, Stufe st, uint32_t saat = 5, bool nur = true) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    if (nur)
        x.nurSpielen(1);
    else
        x.kampfZahl = 1;
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) {
        if (!nur)
            for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = {plan.kampf[1].f.a.x + 5, 1 + float(i)};
        x.tick(NIX);
    }
    return x;
}
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static void los(Welt& x) {  // bis die Ponys losreiten
    for (int t = 0; t < 400 && x.lanze.z != 1; t++) x.tick(NIX);
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 2;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-4-5.json"), "4-5");
    PRUEFE(plan.kampf[1].spiel == SA::Lanze, "Leveldatei");
    for (int n = 1; n <= 4; n++) {
        Welt x = neu(n, Stufe::Mittel);
        PRUEFE(x.lzLaeuft() && x.spiel.runde == 1, "startet nicht");
        los(x);
        PRUEFE(x.lanze.z == 1 && !x.lanze.dinge.empty(), "reitet nicht los");
        for (int i = 0; i < n; i++)
            for (int k = i + 1; k < n; k++) PRUEFE(std::fabs(x.lanze.r[size_t(i)].z - x.lanze.r[size_t(k)].z) > .9f, "%d und %d reiten ineinander", i, k);
    }
    {  // Ring, Hürde ohne und mit Sprung
        Welt x = neu(1, Stufe::Leicht);
        los(x);
        auto& s = x.lanze;
        s.dinge = {{0, {s.x + 3, s.r[0].z}}, {1, {s.x + 9, s.r[0].z}}};
        int ring = 0, rums = 0;
        for (int t = 0; t < 140; t++) x.tick(NIX), ring += war(x, EA::LzRing), rums += war(x, EA::LzRumpelt);
        PRUEFE(ring == 1 && s.schwung > 0 && rums == 1, "Ring %d, Hürde %d", ring, rums);
        s.dinge = {{1, {s.x + 8, s.r[0].z}}}, rums = 0;
        int hoch = 0;
        for (int t = 0; t < 100; t++) {
            E4 e{};
            e[0].hoch = s.dinge[0].pos.x - s.x < 2.6f && !hoch;
            x.tick(e), hoch += war(x, EA::LzHuepft), rums += war(x, EA::LzRumpelt);
        }
        PRUEFE(hoch == 1 && !rums, "gesprungen %d, gerumpelt %d", hoch, rums);
    }
    for (int neben : {0, 12, 40}) {  // genau, gut, daneben
        Welt x = neu(1, Stufe::Leicht);
        los(x);
        x.lanze.dinge.clear();
        int wie = -1, mal = 0;
        for (int t = 0; t < 900 && wie < 0; t++) {
            E4 e{};
            e[0].angriff = x.lanze.z == 1 && x.lzBis() <= LZ_IDEAL + neben && !mal++;  // nur ein einziges Mal
            x.tick(e);
            for (auto& q : x.ereignisse)
                if (q.art == EA::LzTrifft) wie = int(q.nach.x);
        }
        PRUEFE(wie == (neben == 0 ? 2 : neben == 12 ? 1 : 0), "%d Takte daneben: %d", neben, wie);
    }
    {  // in der roten Bahn plumpst man, der Freund trägt den Anritt
        Welt x = neu(2, Stufe::Leicht);
        x.lzTest(3), los(x);
        int plumps = 0, kracht = 0;
        for (int t = 0; t < 900 && x.lanze.z < 3; t++) {
            x.lanze.r[0].z = x.lanze.spur, x.lanze.r[1].z = LZ_OBEN + LZ_UNTEN - x.lanze.spur;
            E4 e{};
            e[1].angriff = x.lanze.z == 1 && x.lzBis() <= LZ_IDEAL;
            x.tick(e), plumps += war(x, EA::LzPlumps), kracht += war(x, EA::LzKracht);
        }
        PRUEFE(plumps == 1 && kracht == 1, "geplumpst %d, gekracht %d", plumps, kracht);
    }
    {  // Es klappt nie: Er wiederholt, und verlangt immer weniger
        Welt x = neu(1, Stufe::Hardcore);
        const float erst = x.lzSoll();
        int fast = 0;
        for (int t = 0; t < 60 * TAKT; t++) x.sp[0].regt = x.takt, x.tick(NIX), fast += war(x, EA::LzFast);
        PRUEFE(fast >= 3 && x.spiel.runde == 1 && x.lzSoll() < erst * .7f, "%d-mal, soll %.2f", fast, x.lzSoll());
    }
    {  // Im Level: Am Ende stehen alle am Ausgang
        for (uint32_t saat : {1u, 2u, 3u}) {
            Welt x = neu(3, Stufe::Mittel, saat, false);
            int t = 0;
            for (; t < 400 * TAKT && x.kampf == 1; t++) {
                E4 e{};
                for (int i = 0; i < 3; i++) e[size_t(i)] = computerspieler(x, i, .7f);
                x.tick(e);
            }
            for (int i = 0; i < 3; i++) PRUEFE(x.kampf < 0 && x.sp[size_t(i)].pos.x > plan.kampf[1].f.b.x - 9 && x.sp[size_t(i)].y < .01f, "%d steht bei %.1f/%.1f nach %d s", i, x.sp[size_t(i)].pos.x, x.sp[size_t(i)].y, t / TAKT);
        }
    }
    for (int fehl : {0, 1, 2}) {  // Finale nach 0, 1, 2 Fehlversuchen: Er liegt dort, wo es gekracht hat, und alle kommen am Ausgang an
        Welt x = neu(2, Stufe::Leicht);
        x.lzTest(4);
        int fast = 0, seite = 0, rund = 0, t = 0;
        for (; t < 200 * TAKT && !x.gewonnen; t++) {
            E4 e{};
            for (int i = 0; i < 2 && x.lanze.fertig == 0; i++) {
                if (x.lanze.spurDa) x.lanze.r[size_t(i)].z = LZ_OBEN + LZ_UNTEN - x.lanze.spur;
                e[size_t(i)].angriff = fast >= fehl && x.lanze.z == 1 && x.lzBis() <= LZ_IDEAL;
            }
            x.tick(e), fast += war(x, EA::LzFast), rund |= x.lanze.z == 4;
            if (war(x, EA::LzFertig)) seite = x.lanze.x > 0 ? 1 : -1, x.lanze.fertig = std::max(1, x.lanze.fertig);
        }
        PRUEFE(x.gewonnen && fast == fehl && x.lanze.seite == seite, "nach %d (%d) Fehlversuchen: Seite %d statt %d", fehl, fast, x.lanze.seite, seite);
        (void)rund;
    }
    {  // Wer beim Start springt, schwebt nicht
        Welt x = neu(2, Stufe::Mittel);
        x.sp[1].z = SZ::Luft, x.sp[1].y = 1.1f, x.sp[1].vy = 2, x.sp[1].luft = 1;
        for (int t = 0; t < 60; t++) x.tick(NIX);
        PRUEFE(x.sp[1].y < .01f, "schwebt bei %.2f", x.sp[1].y);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel})  // Ein Computerfreund gewinnt auch dann, wenn die Menschen nichts tun
        for (int n : {2, 4}) {
            Welt x = neu(n, st);
            x.sp[0].computer = true;
            int fertig = 0, t = 0;
            for (; t < 300 * TAKT && !fertig; t++) {
                E4 e{};
                e[0] = computerspieler(x, 0, .6f);
                x.tick(e), fertig += war(x, EA::LzFertig);
            }
            PRUEFE(fertig, "Stufe %d, %d Helden: Der Computerfreund allein schafft es nicht", int(st), n);
        }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {  // Nur schnell drücken hilft auf Leicht, ab Mittel nicht mehr
        int gut = 0;
        for (int takt = 7; takt < 19; takt++) {
            Welt x = neu(1, st);
            for (int t = 0; t < 60 * TAKT; t++) {
                E4 e{};
                e[0].angriff = t % takt < takt / 2;
                x.tick(e);
                if (war(x, EA::LzKracht)) { gut++; break; }
            }
        }
        PRUEFE(st == Stufe::Leicht ? gut >= 8 : gut <= 1, "Stufe %d: %d von 12 Schnelldrückern kommen durch", int(st), gut);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Hardcore})  // B: Das Pony springt sofort, nie erst später von selbst
        for (float frueh : {.1f, .3f, .5f, .7f, .78f}) {
            Welt x = neu(1, st);
            los(x);
            auto& s = x.lanze;
            s.dinge.clear();
            for (int t = 0; t < 90; t++) x.tick(NIX);
            s.dinge = {{1, {s.x + 1.2f * s.tempo, s.r[0].z}}};
            int hoch = 0, rums = 0, drueber = 0, gedrueckt = -1, spaet = 0;
            for (int t = 0; t < 130; t++) {
                E4 e{};
                e[0].hoch = !hoch && s.dinge[0].pos.x - s.x < frueh * s.tempo;
                if (e[0].hoch && gedrueckt < 0) gedrueckt = t;
                x.tick(e);
                if (war(x, EA::LzHuepft)) spaet = t - gedrueckt;
                hoch += war(x, EA::LzHuepft), rums += war(x, EA::LzRumpelt);
                for (auto& q : x.ereignisse) drueber += q.art == EA::LzLandet && q.nach.x > .5f;
            }
            const bool reicht = frueh < .55f;
            PRUEFE(hoch == 1 && spaet == 0 && rums == !reicht && drueber == reicht, "Stufe %d, B %.2f s vorher: gesprungen %d nach %d Takten, gerumpelt %d, drüber %d", int(st), double(frueh), hoch, spaet, rums, drueber);
        }
    for (int zweit : {0, 8, 16, 26}) {  // Doppelsprung wie zu Fuß: zu früh gesprungen, in der Luft noch einmal
        Welt x = neu(1, Stufe::Mittel);
        los(x);
        auto& s = x.lanze;
        s.dinge.clear();
        for (int t = 0; t < 90; t++) x.tick(NIX);
        s.dinge = {{1, {s.x + .68f * s.tempo, s.r[0].z}}};
        int hoch = 0, rums = 0;
        float ruck = 0, vor = 0;
        for (int t = 0; t < 80; t++) {
            E4 e{};
            e[0].hoch = t == 0 || (zweit && t == zweit);
            x.tick(e), hoch += war(x, EA::LzHuepft), rums += war(x, EA::LzRumpelt);
            ruck = std::max(ruck, std::fabs(s.r[0].hoch() - vor)), vor = s.r[0].hoch();
        }
        PRUEFE(rums == !zweit && hoch == 1 + (zweit > 0) && ruck < .35f, "zweiter Druck nach %d: gesprungen %d, gerumpelt %d, Ruck %.2f", zweit, hoch, rums, double(ruck));
    }
    puts("Lanzenstechen: Sekunden / Wiederholungen / Plumpser bei 1-4 Spielern");
    for (float k : {.4f, .7f})
        for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
            printf("  Können %.1f Stufe %d:", double(k), int(st));
            for (int n = 1; n <= 4; n++) {
                int s = 0, noch = 0, plumps = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = neu(n, st, uint32_t(r * 13 + n));
                    for (auto& q : x.sp) q.computer = q.aktiv;
                    int t = 0;
                    for (; t < 600 * TAKT && !x.gewonnen; t++) {
                        E4 e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), noch += war(x, EA::LzFast), plumps += war(x, EA::LzPlumps);
                    }
                    PRUEFE(x.gewonnen, "Stufe %d mit %d nicht geschafft: Runde %d", int(st), n, x.spiel.runde);
                    s += t;
                }
                printf("  %3d/%.1f/%.1f", s / runden / TAKT, double(noch) / runden, double(plumps) / runden);
                if (k > .5f && st == Stufe::Mittel) PRUEFE(s / runden / TAKT >= 40 && s / runden / TAKT <= 110, "mit %d auf Mittel: %d s", n, s / runden / TAKT);
            }
            puts("");
        }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
