// 6-4 „Der Drache": der Boss mit Deckung und Taschentuch, der Drachenflug und die Computerspieler darin.
// Aufruf: test_drache [Runden]. Gibt Dauer und Zwischenfälle je Stufe und Spielerzahl aus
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
constexpr int DRACHE = 1, FLUG = 2;  // Kampfplätze
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt platz(int nr, std::array<int, 4> h, Stufe st, uint32_t saat, bool freunde) {
    Welt x;
    x.starteLevel(werte, plan, st, h, saat);
    for (auto& q : x.sp) q.computer = q.aktiv && freunde;
    x.nurSpielen(nr);
    for (int t = 0; t < 12 * TAKT && (x.kampf < 0 || x.wellenPause > 0 || (nr == DRACHE && x.boss.z == BZ::Auftritt)); t++) x.tick(NIX);
    return x;
}
static Gegner& kopf(Welt& x) { return x.ge[size_t(x.boss.teil[0])]; }
static void boss() {
    {  // Deckung: hinter dem Felsen passiert nichts, daneben schon
        for (int seite = 0; seite < 3; seite++)
            for (int schutz = 0; schutz < 2; schutz++) {
                Welt x = platz(DRACHE, {0, -1, -1, -1}, Stufe::Mittel, 3, false);
                x.drache.seite = seite, x.drache.quer = 0;
                for (int t = 0; t < 60; t++) x.boss.z = BZ::Luecke, x.boss.t = 0, x.tick(NIX);
                x.bossTest(0);
                x.tick(NIX);
                int weh = 0, ha = 0;
                bool gold = false;
                V2 o;
                for (int k = 0; k < 3 && !gold; k++) {
                    const V2 f = x.drache.fels[size_t(k)].o;
                    o = f + norm(f - kopf(x).pos) * 2.2f;
                    gold = x.drSchutz(o) && punkt(norm(o - kopf(x).pos), x.drache.weht) > .9f;
                }
                PRUEFE(gold, "Seite %d: kein Felsen schützt", seite);
                if (!schutz) o = x.feldMitte() + x.drVor() * 7.f + x.drQuer() * 3.2f;
                for (int k = 1; k < 12 && !schutz && x.drSchutz(o); k++) o = x.feldMitte() + x.drVor() * 7.f + x.drQuer() * (3.2f + (k % 2 ? .7f : -.7f) * float(k));
                for (int t = 0; t < 400 && x.boss.z == BZ::Angriff; t++) {
                    if (x.boss.t < x.boss.ansage + 1) x.sp[0].pos = o;
                    x.sp[0].schutz = 0;
                    x.tick(NIX), weh += x.sp[0].schutz > 50, ha += war(x, EA::DrHa);  // auf Mittel tut nicht jeder Treffer weh
                }
                PRUEFE(schutz ? !weh : weh == 1, "Seite %d Schutz %d: %d Treffer", seite, schutz, weh);
                PRUEFE(ha >= 2 && x.boss.z == BZ::Luecke, "Ha %d", ha);
            }
    }
    // Fässer: 0 Knallfass an die Nase am Boden, 1 Funkenfass am Boden, 2 Funkenfass in der Luft, 3 Knallfass in der Luft, 4 zu lange gehalten, 5 daneben geworfen
    for (int fall = 0; fall < 6; fall++)
        for (int held = 0; held < HELDEN; held++) {
            const bool funke = fall == 1 || fall == 2, oben = fall == 2 || fall == 3;
            Welt x = platz(DRACHE, {held, -1, -1, -1}, Stufe::Mittel, 3, false);
            x.boss.phase = x.haltepunkt = funke ? 1 : 0, x.zielNeu();
            x.boss.z = BZ::Luecke, x.boss.t = 0, x.boss.dauer = 1 << 20;
            int hat = -1;
            for (int t = 0; t < 900 && hat < 0; t++) {  // hinlaufen und mit Y aufheben
                E4 e{};
                x.boss.t = 0;
                for (auto& f : x.faesser)
                    if (f.z == FZ_LIEGT) x.sp[0].pos = x.dinge[size_t(f.ding)].pos + V2{0, .9f}, x.sp[0].blick = {0, -1}, e[0].sprung = e[0].hilf = t % 10 < 5;
                x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 9;
                x.tick(e), hat = x.sp[0].last;
            }
            PRUEFE(hat >= 0 && x.fassDing(hat), "Fall %d Held %d: kein Fass in der Hand", fall, held);
            const int leben = x.sp[0].leben;
            int trifft = 0, nein = 0, knall = 0, schmerz = 0, ab = 0;
            x.sp[0].schutz = 0;
            if (oben) x.boss.zahl = 0, x.bossTest(5);
            for (int t = 0; t < 700; t++) {
                E4 e{};
                if (!oben) x.boss.t = 0;
                for (auto& g : x.ge) g.lebt = g.lebt && g.art == Art::Teil;
                const V2 ort = fall == 5 ? x.drNase() + V2{0, 7.f} : x.drNase() + V2{0, 2.9f};
                if (fall != 4) x.sp[0].pos = ort, x.sp[0].blick = {0, fall == 5 ? 1.f : -1.f}, x.sp[0].schutz = 9;
                else x.sp[0].pos = x.feldMitte() + V2{5, 6};
                if (fall != 4 && t > 20 && (!oben || x.drFliegt())) e[0].angriff = t % 12 < 4;
                x.tick(e);
                trifft += war(x, EA::FassTrifft), nein += war(x, EA::ZielNein), knall += war(x, EA::FassKnall), schmerz += war(x, EA::Schmerz), ab += war(x, EA::PanzerAb);
                if (knall) break;
            }
            for (int t = 0; t < 3; t++) x.tick(NIX), trifft += war(x, EA::FassTrifft), ab += war(x, EA::PanzerAb);
            const bool gut = fall == 0 || fall == 2;
            PRUEFE(knall == 1 && trifft == gut && ab == gut && nein == (fall == 1 || fall == 3), "Fall %d Held %d: Knall %d, trifft %d, Stück %d, nein %d", fall, held, knall, trifft, ab, nein);
            PRUEFE(fall == 4 ? schmerz == 1 && x.sp[0].last < 0 : x.sp[0].leben == leben, "Fall %d Held %d: Schmerz %d", fall, held, schmerz);
            if (gut) PRUEFE(x.boss.z == BZ::Luecke && !x.boss.luft && x.zielFertig() == 1, "Fall %d: Zustand %d", fall, int(x.boss.z));
        }
    for (int seite = 0; seite < 3; seite++)
        for (int a = 0; a < 6; a++) {  // jeder Angriff endet, trifft wen, und der Kopf bleibt auf dem Platz
            Welt x = platz(DRACHE, {0, -1, -1, -1}, Stufe::Mittel, uint32_t(7 + seite), false);
            x.drache.seite = seite;
            for (int t = 0; t < 60; t++) x.boss.z = BZ::Luecke, x.boss.t = 0, x.tick(NIX);
            for (auto& f : x.drache.fels) f.z = a == 1 ? 0 : f.z;
            int weh = 0, t = 0;
            V2 steh = x.feldMitte() + x.drVor() * (a == 2 ? 3.f : 5.5f) + x.drQuer() * (a == 0 ? 3.4f : a == 3 ? 0.f : .5f);
            if (a == 0 && x.drSchutz(steh)) steh = steh + x.drQuer() * -6.f;
            x.sp[0].pos = steh;
            x.bossTest(a), x.boss.zahl = 1;
            for (; t < 1200 && x.boss.z == BZ::Angriff; t++) {
                x.sp[0].pos = steh, x.sp[0].leben = 6, x.sp[0].schutz = 0;
                x.tick(NIX), weh += war(x, EA::Schmerz);
                if (!x.begehbar(kopf(x).pos, .2f) || !std::isfinite(kopf(x).pos.x)) PRUEFE(false, "Seite %d Angriff %d: Kopf draußen %.1f/%.1f", seite, a, kopf(x).pos.x - x.feldMitte().x, kopf(x).pos.z - x.feldMitte().z), t = 9999;
            }
            PRUEFE(x.boss.z != BZ::Angriff, "Angriff %d endet nicht", a);
            PRUEFE(weh > 0, "Seite %d Angriff %d trifft nie", seite, a);
            if (a == 3) PRUEFE(x.drache.seite != seite && !x.boss.luft && kopf(x).z != GZ::Entsteht, "nicht gelandet");
            if (!seite) printf("  Angriff %d: %d Takte, %d Treffer beim Stehenbleiben\n", a, t, weh);
        }
    {  // drei Runden, Taschentuch, frei
        Welt x = platz(DRACHE, {0, 1, -1, -1}, Stufe::Mittel, 3, false);
        x.bossTest();
        for (int r = 1; r < 3; r++) {
            PRUEFE(x.boss.z == BZ::Rappelt && x.haltepunkt == r, "keine Runde %d", r + 1);
            for (int t = 0; t < 280; t++) x.sp[0].schutz = x.sp[1].schutz = 9, x.tick(NIX);
            x.bossTest();
        }
        PRUEFE(x.boss.z == BZ::Zieht && x.boss.leben == 1, "kein Taschentuch: Zustand %d", int(x.boss.z));
        for (int t = 0; t < 300; t++) x.tick(NIX);
        PRUEFE(x.boss.z == BZ::Zieht && x.drache.zieht == 0, "zieht von allein");
        int frei = 0, troet = 0, t = 0;
        for (; t < 900 && !frei; t++) {
            E4 e{};
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = x.drTuchOrt() + V2{-.8f + 1.6f * float(i), .4f}, e[size_t(i)].sprung = true;
            x.tick(e), frei += war(x, EA::BossFrei), troet += war(x, EA::DrTroet);
        }
        PRUEFE(frei == 1 && troet == 1, "nicht frei nach %d Takten, Tröt %d, zieht %.2f", t, troet, x.drache.zieht);
    }
}
static Welt flug(int n, Stufe st, uint32_t saat = 5, bool freunde = false) {
    return platz(FLUG, {0, n > 1 ? 1 : -1, n > 2 ? 2 : -1, n > 3 ? 3 : -1}, st, saat, freunde);
}
static void rueckenRegeln() {
    auto oben = [](Welt& x) {
        for (int t = 0; t < 90; t++) x.tick(NIX);
        x.flug.warte = 99999, x.flug.kommt = -99999, x.flug.flusen.clear();
    };
    auto drauf = [](const Welt& x, int i) { return !x.flug.wolke[size_t(i)] && !x.hopser.fliegt[size_t(i)] && std::fabs(x.dfO(i).z) < 3 && std::fabs(x.dfO(i).x) < 9; };
    {  // Flusen klopfen
        Welt x = flug(1, Stufe::Mittel);
        oben(x);
        PRUEFE(x.dfLaeuft() && drauf(x, 0), "nicht aufgestiegen: %.1f/%.1f", x.dfO(0).x, x.dfO(0).z);
        DfFluse f;
        f.o = {0, 1.4f}, f.t = 99;
        x.flug.flusen.push_back(f);
        x.sp[0].pos = x.feldMitte() + V2{-1.1f, 1.4f}, x.sp[0].blick = {1, 0};
        int fort = 0;
        for (int t = 0; t < 60; t++) {
            E4 e{};
            e[0].angriff = t % 15 < 4;
            x.tick(e), fort += war(x, EA::DfFluse);
        }
        PRUEFE(fort == 1 && x.flug.flusen.empty(), "Fluse sitzt noch");
        PRUEFE(x.flug.kitzel < .1f, "kitzelt %.2f", double(x.flug.kitzel));
        for (int k = 0; k < 5; k++) f.o = {-6.f + 2.6f * float(k), -1.6f}, x.flug.flusen.push_back(f);
        int hatschi = 0, faellt = 0, t = 0;
        x.flug.weg = .5f;
        for (; t < 3000 && !hatschi; t++) x.tick(NIX), hatschi += war(x, EA::DfHatschi), faellt += war(x, EA::DfFaellt);
        PRUEFE(hatschi == 1 && faellt == 1 && t > 300, "Hatschi %d, gefallen %d nach %d", hatschi, faellt, t);
        for (int q = 0; q < 200; q++) x.tick(NIX);
        PRUEFE(drauf(x, 0), "nicht zurückgebracht");
    }
    for (int art = 1; art <= 3; art++)
        for (int gut = 0; gut < 2; gut++) {  // jede Prüfung: richtig bleibt man oben, sonst geht es auf die Wolke
            Welt x = flug(1, Stufe::Mittel);
            oben(x);
            x.sp[0].pos = x.feldMitte() + V2{art == 3 ? 0.f : -1.f, art == 3 ? 1.2f : 1.6f};
            x.flug.art = art, x.flug.t = 0, x.flug.seite = 1;
            int faellt = 0, drueber = 0;
            for (int t = 0; t < 420 && x.flug.art; t++) {
                E4 e{};
                if (gut && art == 1) e[0].hoch = x.dfWelle() < 50 && x.dfWelle() - x.dfO(0).x < 2.f && x.dfWelle() > x.dfO(0).x;
                if (gut && art == 2 && x.dfO(0).z > 0) e[0].weg = {0, -1};
                if (gut && art == 3) e[0].sprung = true;
                x.tick(e), faellt += war(x, EA::DfFaellt), drueber += war(x, EA::DfDrueber);
            }
            PRUEFE(faellt == !gut, "Prüfung %d, richtig %d: gefallen %d", art, gut, faellt);
            if (art == 1 && gut) PRUEFE(drueber == 1, "nicht darüber gesprungen");
        }
    {  // Niemand läuft vom Rücken, und an den Zacken vorbei geht es
        Welt x = flug(1, Stufe::Mittel);
        oben(x);
        for (int a = 0; a < 16; a++)
            for (int t = 0; t < 70; t++) {
                E4 e{};
                e[0].weg = {std::sin(float(a) * 1.1f), std::cos(float(a) * 1.1f)}, e[0].renn = a % 2;
                x.tick(e);
                if (!drauf(x, 0)) PRUEFE(false, "vom Rücken gelaufen: %.1f/%.1f", x.dfO(0).x, x.dfO(0).z), t = a = 999;
            }
    }
    for (int st = 0; st < 2; st++) {  // Ein Sturz kostet ab Mittel ein kleines Stück Weg
        Welt x = flug(1, Stufe(st));
        oben(x);
        x.flug.weg = .5f, x.flug.art = 3, x.flug.t = 0;
        int faellt = 0;
        for (int t = 0; t < 420 && !faellt; t++) x.tick(NIX), faellt += war(x, EA::DfFaellt);
        PRUEFE(faellt && (st ? x.flug.weg < .5f + float(x.flug.t) / (34 * TAKT) - .04f : x.flug.weg >= .5f), "Stufe %d: Weg %.3f", st, double(x.flug.weg));
    }
    {  // Computerfreunde stehen in der Kurve ruhig, statt hin und her zu zappeln
        Welt x = flug(1, Stufe::Mittel, 5, true);
        oben(x);
        int wenden = 0;
        float zuletzt = 0;
        for (int k = 0; k < 4; k++) {
            x.flug.art = 2, x.flug.t = 0, x.flug.seite = k % 2 ? 1 : -1, x.flug.nr++;
            for (int t = 0; t < 300 && x.flug.art; t++) {
                x.tick(NIX);
                const float z = x.sp[0].vorher.weg.z;
                if (std::fabs(z) > .3f) wenden += zuletzt * z < 0, zuletzt = z;
            }
        }
        PRUEFE(wenden < 16, "%d-mal gewendet in vier Kurven", wenden);
    }
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-6-4.json"), "6-4");
    PRUEFE(plan.kampf[DRACHE].boss == BA::Drache && plan.kampf[FLUG].spiel == SA::Drachenflug && plan.glut, "Leveldatei");
    boss(), rueckenRegeln();
    puts("Drachenflug: Sekunden, Nieser, gefallen, Flusen geklopft");
    for (float k : {.7f, .25f})
        for (int st = 0; st < STUFEN; st++)
            for (int n = 1; n <= 4; n++) {
                float zeit = 0, nies = 0, fiel = 0, fort = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = flug(n, Stufe(st), uint32_t(11 + r * 7), true);
                    std::array<int, 4> voll{};
                    for (int i = 0; i < n; i++) voll[size_t(i)] = x.sp[size_t(i)].leben;
                    int t = 0;
                    for (; t < 600 * TAKT && x.kampf == FLUG && !x.gewonnen; t++) {
                        E4 e{};
                        for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e);
                        for (auto& q : x.ereignisse) nies += q.art == EA::DfHatschi && q.wert < .5f, fiel += q.art == EA::DfFaellt, fort += q.art == EA::DfFluse && q.wert >= 0;
                    }
                    PRUEFE(t < 600 * TAKT, "Stufe %d, %d Helden, Können %.2f: hängt in Runde %d, Weg %.2f, Wand %d", st, n, k, x.spiel.runde, double(x.flug.weg), x.flug.wand);
                    for (int i = 0; i < n; i++) PRUEFE(x.sp[size_t(i)].leben >= voll[size_t(i)], "Herz verloren");
                    zeit += float(t) / TAKT;
                }
                const float m = 1.f / float(runden);
                printf("  Können %.2f, Stufe %d, %d Helden: %4.0f s  %4.1f  %4.1f  %4.1f\n", k, st, n, zeit * m, nies * m, fiel * m, fort * m);
            }
    puts("Drache: geschafft, Sekunden, Neustarts, gewankt, Treffer, Angriffe");
    const int viel = std::max(1, runden / 2);
    for (int st = 0; st < STUFEN; st++)
        for (float k : {.3f, .6f, .95f})
            for (int n : {1, 2, 4}) {
                int gut = 0, takte = 0, neu = 0, schmerz = 0, wankt = 0;
                std::array<int, 6> kam{};
                for (int q = 0; q < viel * 2; q++) {
                    Welt x = platz(DRACHE, {q % 5, n > 1 ? (q + 1) % 5 : -1, n > 2 ? (q + 2) % 5 : -1, n > 3 ? (q + 3) % 5 : -1}, Stufe(st), uint32_t(q * 13 + 5), true);
                    for (int t = 0; t < 60 * 60 * 7 && !x.verloren; t++) {
                        E4 e{};
                        for (int i = 0; i < 4; i++)
                            if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), takte++;
                        for (auto& y : x.ereignisse) {
                            neu += y.art == EA::Neustart, wankt += y.art == EA::BossWankt, schmerz += y.art == EA::Schmerz;
                            if (y.art == EA::BossAnsage) kam[size_t(y.wert)]++;
                        }
                        if (x.boss.art == BA::Drache && x.boss.z != BZ::Befreit && (!std::isfinite(kopf(x).pos.x) || !x.begehbar(kopf(x).pos, .2f))) PRUEFE(false, "Kopf draußen"), t = 1 << 28;
                        if (war(x, EA::BossFrei)) {
                            gut++;
                            break;
                        }
                    }
                }
                if (st < 3 && k > .5f && (st < 2 || n > 1 || k > .9f)) PRUEFE(gut == viel * 2, "nur %d von %d geschafft", gut, viel * 2);
                const double j = .5 / viel;
                printf("  Stufe %d Können %.2f %d Helden: %d von %d, %3.0f s, neu %.1f, gewankt %.1f, Treffer %.1f, Angriffe %d %d %d %d %d %d\n", st, double(k), n, gut, viel * 2, takte * j / 60, neu * j, wankt * j, schmerz * j, kam[0], kam[1], kam[2], kam[3], kam[4], kam[5]);
            }
    printf("Drache: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
