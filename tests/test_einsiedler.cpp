// 5-5 „Der Einsiedler": Sandburg, der Krebs mit seinen drei Häusern und die Computerspieler darin.
// Aufruf: test_einsiedler [Runden]. Gibt Dauer und Zwischenfälle je Stufe und Spielerzahl aus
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
constexpr int BURG = 0, KREBS = 2;  // Kampfplätze
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt platz(int nr, std::array<int, 4> h, Stufe st, uint32_t saat, bool freunde) {
    Welt x;
    x.starteLevel(werte, plan, st, h, saat);
    for (auto& q : x.sp) q.computer = q.aktiv && freunde;
    x.nurSpielen(nr);
    for (int t = 0; t < 12 * TAKT && (x.kampf < 0 || x.wellenPause > 0 || (nr == KREBS && x.boss.z == BZ::Auftritt)); t++) x.tick(NIX);
    return x;
}
static Welt burg(int n, Stufe st, uint32_t saat = 5, bool freunde = false) {
    return platz(BURG, {0, n > 1 ? 1 : -1, n > 2 ? 2 : -1, n > 3 ? 3 : -1}, st, saat, freunde);
}
static void druecken(Welt& x, int i, int mal) {  // A antippen
    for (int k = 0; k < mal; k++)
        for (int t = 0; t < 14; t++) {
            E4 e{};
            e[size_t(i)].angriff = t < 4;
            x.tick(e);
        }
}
static void bauen() {
    {  // Schaufeln, bauen, klopfen
        Welt x = burg(1, Stufe::Mittel);
        PRUEFE(x.wlLaeuft() && x.spiel.runde == 1 && x.burg.frist > 0, "startet nicht");
        auto& s = x.burg;
        s.frist = 99999;
        const V2 m = x.feldMitte();
        x.sp[0].pos = m + WL_SAND[0];
        druecken(x, 0, 3);
        PRUEFE(s.eimer[0] == 1, "Eimer nach dreimal Schaufeln %d", s.eimer[0]);
        x.sp[0].pos = x.wlOrt(2) + V2{0, 1.2f};
        const int vor = s.wall[2].h;
        druecken(x, 0, 1);
        PRUEFE(s.wall[2].h == vor + 1 && !s.eimer[0], "Wall %d, Eimer %d", s.wall[2].h, s.eimer[0]);
        druecken(x, 0, 3);
        PRUEFE(s.wall[2].fest == 1, "nicht festgeklopft");
        s.eimer[0] = 1, s.wall[2].h = WL_HOCH;
        druecken(x, 0, 1);
        PRUEFE(s.wall[2].h == WL_HOCH && s.eimer[0] == 1, "zu hoch gebaut");
        // vor den Wall kommt niemand
        for (int t = 0; t < 90; t++) {
            E4 e{};
            e[0].weg = {0, -1};
            x.tick(e);
        }
        PRUEFE(x.sp[0].pos.z > x.wlOrt(0).z + .5f, "läuft ins Meer");
    }
    for (int stemmt : {0, 1, 2}) {  // Eine Welle der Stärke 3 gegen einen Wall der Höhe 1
        Welt x = burg(2, Stufe::Mittel);
        auto& s = x.burg;
        for (auto& q : s.wall) q.kraft = 0;
        s.wall[4].kraft = 3, s.wall[4].h = 1, s.frist = 2;
        int bricht = 0, haelt = 0, fort = 0;
        for (int t = 0; t < WL_DA + 20; t++) {
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = i < stemmt ? x.wlOrt(4) + V2{.5f * float(i), 1.1f} : x.feldMitte() + V2{-9, 5};
            x.tick(NIX), bricht += war(x, EA::WlBricht), haelt += war(x, EA::WlHaelt), fort += war(x, EA::WlSpuelt);
        }
        PRUEFE(bricht == (stemmt < 2) && haelt == (stemmt == 2) && fort == bricht, "%d stemmen: bricht %d, hält %d, fort %d", stemmt, bricht, haelt, fort);
        if (stemmt) continue;
        int k = -1;  // das Kind heimtragen
        for (int q = 0; q < 6; q++) k = s.kind[size_t(q)].z == 1 ? q : k;
        PRUEFE(k >= 0, "kein Kind fort");
        if (k < 0) continue;
        s.frist = 99999, s.flut = 0;
        for (int t = 0; t < 40; t++) x.tick(NIX);
        x.sp[0].pos = x.feldMitte() + s.kind[size_t(k)].o;
        x.tick(NIX), x.tick(NIX);
        PRUEFE(s.kind[size_t(k)].z == 2 && s.kindVon(0) == k, "nicht aufgehoben: Kind %d z %d t %d bei %.1f/%.1f, Held %.1f/%.1f, Eimer %d, z %d", k, s.kind[size_t(k)].z, s.kind[size_t(k)].t, s.kind[size_t(k)].o.x, s.kind[size_t(k)].o.z, x.sp[0].pos.x - x.feldMitte().x, x.sp[0].pos.z - x.feldMitte().z, s.eimer[0], int(x.sp[0].z));
        x.sp[0].pos = x.feldMitte() + WL_NEST + V2{0, 1.4f};
        x.tick(NIX), x.tick(NIX);
        PRUEFE(s.kind[size_t(k)].z == 0, "nicht heimgebracht");
    }
    {  // Nichts tun: noch einmal, aber milder
        Welt x = burg(4, Stufe::Schwer);
        int nochmal = 0;
        for (int t = 0; t < 200 * TAKT && !nochmal; t++) {
            for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = x.feldMitte() + V2{-6.f + 4 * float(i), 7.5f};
            x.tick(NIX), nochmal += war(x, EA::WlNochmal);
        }
        PRUEFE(nochmal == 1 && x.kampf == BURG, "kein zweiter Versuch");
    }
    {  // Nichtstun gewinnt nie, und A am Wall ohne Eimer sagt, was fehlt
        Welt x = burg(1, Stufe::Mittel);
        E4 e{};
        x.sp[0].pos = x.wlOrt(3), x.tick(NIX), e[0].angriff = true, x.tick(e);
        PRUEFE(war(x, EA::WinkNein) == 1, "A am leeren Wall bleibt stumm");
        for (int t = 0; t < 400 * TAKT && x.kampf >= 0; t++) x.tick(NIX);
        PRUEFE(x.kampf >= 0 && x.spiel.runde == 1, "Nichtstun gewinnt, Runde %d", x.spiel.runde);
    }
}
static Gegner& kr(Welt& x) { return x.ge[size_t(x.boss.teil[0])]; }
static void krebs(int viel) {
    {  // Vorn weich, hinten klingt das Haus
        float weh[2]{};
        for (int hinten = 0; hinten < 2; hinten++) {
            Welt x = platz(KREBS, {0, -1, -1, -1}, Stufe::Mittel, 3, false);
            int kling = 0;
            const int vor = x.boss.leben;
            for (int t = 0; t < 40; t++) {
                E4 e{};
                kr(x).pos = x.feldMitte(), kr(x).blick = {0, 1};
                x.boss.z = BZ::Luecke, x.boss.t = 0;
                x.sp[0].pos = kr(x).pos + V2{0, hinten ? -2.3f : 2.3f}, x.sp[0].blick = {0, hinten ? 1.f : -1.f};
                e[0].angriff = t % 10 < 4, e[0].ziel = x.sp[0].blick;
                x.tick(e), kling += war(x, EA::EsKling);
            }
            weh[hinten] = float(vor - x.boss.leben);
            PRUEFE(hinten ? kling > 0 : !kling, "hinten %d: klingt %d-mal", hinten, kling);
        }
        PRUEFE(weh[0] > weh[1] * 1.6f && weh[1] > 0, "vorn %.0f, hinten %.0f", weh[0], weh[1]);
    }
    {  // Krakenwurf: auf den Arm stellen, aufs Dach fliegen, nach drei Würfen kippt er
        Welt x = platz(KREBS, {0, 1, -1, -1}, Stufe::Mittel, 3, false);
        int wurf = 0, dach = 0, kippt = 0, schmerz = 0;
        for (int t = 0; t < 90 * TAKT && !kippt; t++) {
            if (x.krebs.arm == 2)
                for (int i = 0; i < (wurf < 2 ? 1 : 2); i++)
                    if (!x.esFliegt(i)) x.sp[size_t(i)].pos = x.krebs.armOrt + V2{.5f * float(i), 0};
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].leben = x.sp[size_t(i)].maxLeben;
            const bool flog = x.esFliegt(0);
            x.tick(NIX);
            wurf += war(x, EA::EsWurf), dach += war(x, EA::EsDach), kippt += war(x, EA::EsKippt);
            if (flog && x.esFliegt(0)) schmerz += war(x, EA::Schmerz) && x.sp[0].leben < x.sp[0].maxLeben;
            PRUEFE(x.begehbar(x.sp[0].pos, -.05f) || x.esFliegt(0), "gelandet im Meer");
        }
        PRUEFE(wurf >= 2 && dach >= wurf - 1 && kippt == 1 && !schmerz, "Würfe %d, gelandet %d, gekippt %d, Schmerz %d", wurf, dach, kippt, schmerz);
        PRUEFE(x.boss.z == BZ::Wanken && x.boss.lohn, "keine große Lücke");
    }
    {  // Zwei Umzüge, dann ist er frei. Der Haltepunkt merkt sich das Haus
        Welt x = platz(KREBS, {0, -1, -1, -1}, Stufe::Mittel, 3, false);
        for (int haus = 1; haus < 3; haus++) {
            x.bossTest();
            PRUEFE(x.boss.z == BZ::Wandel && x.haltepunkt == haus, "Umzug %d, Zustand %d", x.haltepunkt, int(x.boss.z));
            for (int t = 0; t < 200; t++) x.sp[0].leben = 6, x.sp[0].schutz = 9, x.tick(NIX);
            PRUEFE(x.krebs.haus == haus && x.boss.leben > 0, "wohnt in %d", x.krebs.haus);
            PRUEFE(x.begehbar(kr(x).pos, .3f), "Krebs steht im Meer: %.1f/%.1f", kr(x).pos.x, kr(x).pos.z);
        }
        x.bossTest();
        PRUEFE(x.boss.z == BZ::Befreit, "nicht frei");
    }
    for (int a = 0; a < 6; a++) {  // Jeder Angriff trifft, wer stehen bleibt, und lässt sich überstehen
        Welt x = platz(KREBS, {0, -1, -1, -1}, Stufe::Mittel, 7, false);
        x.krebs.haus = a / 2;
        kr(x).pos = x.feldMitte(), x.krebs.armUhr = 99999;
        x.sp[0].pos = x.feldMitte() + (a == 4 ? V2{3, 0} : V2{0, 3});
        kr(x).blick = a == 4 ? V2{0, 1} : norm(x.sp[0].pos - kr(x).pos);
        x.bossTest(a);
        int weh = 0, t = 0;
        const V2 steh = x.sp[0].pos;
        for (; t < 900 && x.boss.z == BZ::Angriff; t++) {
            x.sp[0].pos = steh, x.sp[0].leben = 6, x.sp[0].schutz = 0;
            if (a == 4 && t < 2) kr(x).blick = {0, 1};
            x.tick(NIX), weh += war(x, EA::Schmerz);
        }
        PRUEFE(x.boss.z != BZ::Angriff, "Angriff %d endet nicht", a);
        printf("  Angriff %d: %d Takte, %d Treffer beim Stehenbleiben\n", a, t, weh);
        if (a != 4) PRUEFE(weh > 0, "Angriff %d trifft nie", a);
    }
    puts("Einsiedler: geschafft, Sekunden, Neustarts, gewankt, Würfe aufs Dach, Treffer, Angriffe");
    for (int st = 0; st < STUFEN; st++)
        for (float k : {.3f, .6f, .95f})
            for (int n : {1, 2, 4}) {
                int gut = 0, takte = 0, neu = 0, schmerz = 0, wankt = 0, dach = 0;
                std::array<int, 6> kam{};
                for (int v = 0; v < viel * 2; v++) {
                    Welt x = platz(KREBS, {v % 5, n > 1 ? (v + 1) % 5 : -1, n > 2 ? (v + 2) % 5 : -1, n > 3 ? (v + 3) % 5 : -1}, Stufe(st), uint32_t(v * 13 + 5), true);
                    for (int t = 0; t < 60 * 60 * (st == 2 ? 12 : 6) && !x.verloren; t++) {  // allein auf Schwer braucht es auch mal vier Versuche
                        E4 e{};
                        for (int i = 0; i < 4; i++)
                            if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), takte++;
                        for (auto& q : x.ereignisse) {
                            neu += q.art == EA::Neustart, wankt += q.art == EA::BossWankt, schmerz += q.art == EA::Schmerz, dach += q.art == EA::EsDach;
                            if (q.art == EA::BossAnsage) kam[size_t(q.wert)]++;
                        }
                        if (x.boss.art == BA::Einsiedler && x.boss.z != BZ::Befreit && (!std::isfinite(kr(x).pos.x) || !x.begehbar(kr(x).pos, .2f))) PRUEFE(false, "Krebs steht draußen: %.1f/%.1f", kr(x).pos.x, kr(x).pos.z);
                        if (war(x, EA::BossFrei)) {
                            gut++;
                            break;
                        }
                    }
                }
                if (st < 3 && k > .5f) PRUEFE(gut == viel * 2, "nur %d von %d geschafft", gut, viel * 2);
                const double j = .5 / viel;
                printf("  Stufe %d Können %.2f %d Helden: %d von %d, %3.0f s, neu %.1f, gewankt %.1f, Dach %.1f, Treffer %.1f, Angriffe %d %d %d %d %d %d\n", st, double(k), n, gut, viel * 2, takte * j / 60, neu * j, wankt * j, dach * j, schmerz * j,
                       kam[0], kam[1], kam[2], kam[3], kam[4], kam[5]);
            }
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-5-5.json"), "5-5");
    PRUEFE(plan.kampf[BURG].spiel == SA::Sandburg && plan.kampf[KREBS].boss == BA::Einsiedler && plan.strand, "Leveldatei");
    bauen(), krebs(std::max(1, runden / 2));
    puts("Sandburg: Sekunden, noch einmal, gebaut, festgeklopft, gehalten, davon gestemmt, gebrochen, Kinder heim");
    for (float k : {.7f, .25f})
        for (int st = 0; st < STUFEN; st++)
            for (int n = 1; n <= 4; n++) {
                float zeit = 0;
                std::array<float, 7> z{};
                for (int r = 0; r < runden; r++) {
                    Welt x = burg(n, Stufe(st), uint32_t(11 + r * 7), true);
                    std::array<int, 4> voll{};
                    for (int i = 0; i < n; i++) voll[size_t(i)] = x.sp[size_t(i)].leben;
                    int t = 0;
                    for (; t < 600 * TAKT && x.kampf == BURG && !x.gewonnen; t++) {
                        E4 e{};
                        for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e);
                        const EA was[7] = {EA::WlNochmal, EA::WlBaut, EA::WlFest, EA::WlHaelt, EA::WlDa, EA::WlBricht, EA::WlDaheim};
                        for (size_t q = 0; q < 7; q++)
                            if (q != 4) z[q] += float(war(x, was[q]));
                        for (auto& q : x.ereignisse) z[4] += q.art == EA::WlHaelt && q.nach.x > .5f;
                    }
                    PRUEFE(t < 600 * TAKT, "Stufe %d, %d Helden, Können %.2f: hängt in Runde %d", st, n, k, x.spiel.runde);
                    for (int i = 0; i < n; i++) PRUEFE(x.sp[size_t(i)].leben >= voll[size_t(i)], "Herz verloren");
                    zeit += float(t) / TAKT;
                }
                const float m = 1.f / float(runden);
                printf("  Können %.2f, Stufe %d, %d Helden: %4.0f s  %4.1f  %4.1f  %4.1f  %4.1f  %4.1f  %4.1f  %4.1f\n", k, st, n, zeit * m, z[0] * m, z[1] * m, z[2] * m, z[3] * m, z[4] * m, z[5] * m, z[6] * m);
            }
    printf("Einsiedler: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
