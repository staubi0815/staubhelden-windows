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
            E4 e{};
            for (int i = 0; i < stemmt; i++) e[size_t(i)].angriff = true;  // stemmen heißt: A gedrückt halten
            x.tick(e), bricht += war(x, EA::WlBricht), haelt += war(x, EA::WlHaelt), fort += war(x, EA::WlSpuelt);
        }
        PRUEFE(bricht == (stemmt < 2) && haelt == (stemmt == 2) && fort == bricht, "%d stemmen: bricht %d, hält %d, fort %d", stemmt, bricht, haelt, fort);
        if (stemmt == 2) {  // nur dastehen reicht nicht
            Welt y = burg(2, Stufe::Mittel);
            for (auto& q : y.burg.wall) q.kraft = 0;
            y.burg.wall[4].kraft = 3, y.burg.wall[4].h = 1, y.burg.frist = 2;
            int weg = 0;
            for (int t = 0; t < WL_DA + 20; t++) {
                for (int i = 0; i < 2; i++) y.sp[size_t(i)].pos = y.wlOrt(4) + V2{.5f * float(i), 1.1f};
                y.tick(NIX), weg += war(y, EA::WlBricht);
            }
            PRUEFE(weg == 1, "Wall hält ohne A: %d", weg);
        }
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
    auto runde = [&](Welt& x, int r) { x.boss.phase = x.haltepunkt = r, x.krebs = Einsiedler{}, x.krebs.haus = r, x.zielNeu(), x.boss.z = BZ::Laeuft; };
    auto gesund = [](Welt& x) { for (auto& p : x.sp) p.leben = p.maxLeben, p.schutz = std::max(p.schutz, 9); };
    for (int held = 0; held < HELDEN; held++) {  // Kanne: Nur wer auf dem Arm steht, fliegt aufs Dach. Zwei Risse, dann liegt er
        Welt x = platz(KREBS, {held, -1, -1, -1}, Stufe::Mittel, 3, false);
        int wurf = 0, dach = 0, stueck = 0, ko = 0, schmerz = 0;
        const int vor = x.boss.leben;
        for (int t = 0; t < 40 * TAKT && !ko; t++) {
            gesund(x);
            if (x.krebs.arm == 2 && !x.esFliegt(0)) x.sp[0].pos = x.krebs.armOrt;
            const bool flog = x.esFliegt(0);
            x.tick(NIX);
            wurf += war(x, EA::EsWurf), dach += war(x, EA::EsDach), stueck += war(x, EA::PanzerAb), ko += war(x, EA::BossKo);
            if (flog && x.esFliegt(0)) schmerz += war(x, EA::Schmerz) && x.sp[0].leben < x.sp[0].maxLeben;
            PRUEFE(x.begehbar(x.sp[0].pos, -.05f) || x.esFliegt(0), "gelandet im Meer");
        }
        PRUEFE(wurf == 2 && dach == 2 && stueck == 2 && ko == 1 && !schmerz && x.krebs.risse == 2, "Held %d: Würfe %d, gelandet %d, Stücke %d, K.O. %d, Schmerz %d, Risse %d", held, wurf, dach, stueck, ko, schmerz, x.krebs.risse);
        PRUEFE(x.boss.leben == vor, "Das Dach darf nichts abziehen");
    }
    for (int held = 0; held < HELDEN; held++) {  // Truhe: Nach der Rutschpartie hängen zwei Schlösser vorn dran
        Welt x = platz(KREBS, {held, -1, -1, -1}, Stufe::Mittel, 4, false);
        runde(x, 1);
        int hieb = 0, ab = 0, ko = 0, offen = 0;
        for (int t = 0; t < 60 * TAKT && !ko; t++) {
            gesund(x);
            E4 e{};
            const int k = x.krebs.schlossTeil[0] >= 0 ? 0 : 1;
            offen += x.esSitzt();
            if (x.krebs.schlossTeil[size_t(k)] >= 0) {
                const V2 o = x.esSchlossOrt(k), r = kr(x).blick;
                x.sp[0].pos = o + r * 1.2f;
                e[0].angriff = t % 12 < 4, e[0].ziel = r * -1.f;
            }
            x.tick(e);
            hieb += war(x, EA::EsSchloss), ab += war(x, EA::EsSchlossAb), ko += war(x, EA::BossKo);
        }
        PRUEFE(ab == 2 && ko == 1 && hieb >= 6, "Held %d: Schloss getroffen %d, ab %d, K.O. %d, saß %d Takte", held, hieb, ab, ko, offen);
    }
    for (int held = 0; held < HELDEN; held++) {  // Schiff: Anker packen und wegrennen, dazwischen einmal der Krake
        Welt x = platz(KREBS, {held, -1, -1, -1}, Stufe::Mittel, 5, false);
        runde(x, 2);
        int packt = 0, planke = 0, ko = 0, dach = 0, zieht = 0;
        for (int t = 0; t < 90 * TAKT && !ko; t++) {
            gesund(x);
            E4 e{};
            const auto& s = x.krebs;
            auto& p = x.sp[0];
            if (s.zieht[0]) e[0].weg = norm(p.pos - kr(x).pos), zieht++;
            else if (s.anker == 2) {
                const V2 r = norm(s.ankerOrt - kr(x).pos);
                if (laenge(p.pos - s.ankerOrt) > 1.6f) p.pos = s.ankerOrt + r * 1.1f;
                e[0].ziel = r * -1.f, e[0].angriff = t % 12 < 4;
            } else if (s.arm == 2 && !x.esFliegt(0))
                p.pos = s.armOrt;
            x.tick(e);
            packt += war(x, EA::EsPackt), planke += war(x, EA::EsPlanke), ko += war(x, EA::BossKo), dach += war(x, EA::EsDach);
        }
        PRUEFE(planke == 2 && dach == 1 && ko == 1, "Held %d: gepackt %d, Planken %d, Dach %d, K.O. %d, gezogen %d Takte", held, packt, planke, dach, ko, zieht);
        PRUEFE(zieht < 8 * TAKT, "Held %d zieht zu lange: %d", held, zieht);
    }
    {  // Wer nur festhält und nicht zieht, reißt nichts heraus, und der Anker bleibt nicht ewig
        Welt x = platz(KREBS, {0, -1, -1, -1}, Stufe::Mittel, 6, false);
        runde(x, 2);
        int planke = 0, steckt = 0, laengste = 0;
        for (int t = 0; t < 40 * TAKT; t++) {
            gesund(x);
            E4 e{};
            if (x.krebs.anker == 2 && !x.krebs.zieht[0]) x.sp[0].pos = x.krebs.ankerOrt + V2{0, 1.1f}, e[0].ziel = {0, -1}, e[0].angriff = t % 12 < 4;
            x.tick(e), planke += war(x, EA::EsPlanke);
            steckt = x.krebs.anker == 2 ? steckt + 1 : 0, laengste = std::max(laengste, steckt);
        }
        PRUEFE(!planke && laengste > 0 && laengste < 9 * TAKT, "Planken %d, steckt %d Takte", planke, laengste);
    }
    {  // Zwei Umzüge, dann ist er frei. Der Haltepunkt merkt sich das Haus
        Welt x = platz(KREBS, {0, -1, -1, -1}, Stufe::Mittel, 3, false);
        for (int haus = 1; haus < 3; haus++) {
            x.bossTest();
            for (int t = 0; t < 90 && x.boss.z == BZ::Rappelt; t++) x.sp[0].schutz = 9, x.tick(NIX);  // erst rappelt er sich auf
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
        x.boss.phase = a / 2, x.zielNeu(), x.krebs.haus = a / 2;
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
    puts("Einsiedler: geschafft, Sekunden, Neustarts, K.O., Würfe aufs Dach, Treffer, Angriffe");
    for (int st = 0; st < STUFEN; st++)
        for (float k : {.3f, .6f, .95f})
            for (int n : {1, 2, 4}) {
                int gut = 0, takte = 0, neu = 0, schmerz = 0, wankt = 0, dach = 0;
                std::array<int, 6> kam{};
                for (int v = 0; v < viel * 2; v++) {
                    Welt x = platz(KREBS, {v % 5, n > 1 ? (v + 1) % 5 : -1, n > 2 ? (v + 2) % 5 : -1, n > 3 ? (v + 3) % 5 : -1}, Stufe(st), uint32_t(v * 13 + 5), true);
                    for (int t = 0; t < 60 * 60 * (st ? 12 : 6) && !x.verloren; t++) {  // allein auf Schwer braucht es auch mal vier Versuche
                        E4 e{};
                        for (int i = 0; i < 4; i++)
                            if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), takte++;
                        for (auto& q : x.ereignisse) {
                            neu += q.art == EA::Neustart, wankt += q.art == EA::BossKo, schmerz += q.art == EA::Schmerz, dach += q.art == EA::EsDach;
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
                printf("  Stufe %d Können %.2f %d Helden: %d von %d, %3.0f s, neu %.1f, K.O. %.1f, Dach %.1f, Treffer %.1f, Angriffe %d %d %d %d %d %d\n", st, double(k), n, gut, viel * 2, takte * j / 60, neu * j, wankt * j, dach * j, schmerz * j,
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
