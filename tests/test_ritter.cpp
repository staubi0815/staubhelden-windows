// 4-5: Der Knochenritter. Aufruf: test_ritter [Runden]   druckt Kampfdauer je Stufe, Können und Zahl der Helden
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0, nr = -1;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
using E4 = std::array<Eingabe, 4>;
static const E4 NIX{};
static Werte w;
static LevelPlan p;
static std::string lies(const char* n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
// direkt: ohne Panzer, so wie in der Arena
static Welt platz(std::array<int, 4> h, Stufe st, uint32_t saat, bool direkt = true) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr;
    const auto& f = p.kampf[size_t(nr)].f;
    for (int t = 0; t < 900 && x.kampf != nr; t++) {
        for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = V2{f.a.x + 3.f, f.mitte().z - 1.5f + float(i)};
        x.tick(NIX);
    }
    for (int t = 0; t < 400 && (x.wellenPause > 0 || x.boss.z != BZ::Laeuft); t++) x.tick(NIX);
    PRUEFE(x.kampf == nr && x.boss.art == BA::Knochenritter, "kein Ritter");
    x.boss.panzer.offen = direkt;
    return x;
}
// Der Held steht fest an seinem Platz vor (oder hinter) dem Ritter und schlägt zu. Zurück: so viel Leben hat es gekostet
static int hiebe(Welt& x, float seite, int takte) {
    const int vorher = x.boss.leben;
    for (int t = 0; t < takte; t++) {
        auto& g = x.ge[size_t(x.boss.teil[0])];
        auto& q = x.sp[0];
        q.pos = g.pos + g.blick * (seite * (1.3f + g.dick)), q.leben = q.maxLeben, q.schutz = 9;
        if (q.z == SZ::Frei) q.blick = g.blick * -seite;
        E4 e{};
        e[0].angriff = t % 10 < 4, e[0].ziel = g.blick * -seite;
        x.tick(e);
    }
    return vorher - x.boss.leben;
}
static void zurHaelfte(Welt& x) {
    x.bossTest();
    for (int t = 0; t < 230; t++) x.sp[0].leben = 6, x.sp[0].pos = x.feldMitte() + V2{-12, 7}, x.tick(NIX);
    PRUEFE(x.boss.phase == 1 && x.ritter.ab, "Kopf sitzt noch");
    x.boss.panzer.offen = true;
}
int main(int argc, char** argv) {
    const int viel = argc > 1 ? std::max(1, atoi(argv[1])) : 2;
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-4-5.json"), "4-5");
    for (size_t k = 0; k < p.kampf.size(); k++)
        if (p.kampf[k].boss == BA::Knochenritter) nr = int(k);
    {  // vorn dick, hinten offen, hinter dem Schild gar nichts
        auto frisch = [] {
            Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3);
            x.boss.wankRuhe = 100000;
            return x;
        };
        Welt a = frisch(), b = frisch(), c = frisch(), d = frisch();
        const int vorn = hiebe(a, 1, 40), hinten = hiebe(b, -1, 40);
        PRUEFE(vorn > 0 && hinten * 10 >= vorn * 20, "vorn %d, hinten %d", vorn, hinten);
        c.bossTest(1), d.bossTest(1), c.tick(NIX), d.tick(NIX);
        const int schild = hiebe(c, 1, 60), ruecken = hiebe(d, -1, 60);
        PRUEFE(!schild && ruecken > 0, "Schildwache vorn %d, hinten %d", schild, ruecken);
        d.boss.wankRuhe = 0;
        hiebe(d, -1, 150);
        PRUEFE(d.boss.z == BZ::Wanken || d.boss.wankRuhe > 0, "wankt nicht");
    }
    {  // Dreiklang, danach steckt das Schwert
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3);
        x.bossTest(0);
        int hieb = 0;
        for (int t = 0; t < 400 && x.boss.z == BZ::Angriff; t++) x.sp[0].leben = 6, x.sp[0].schutz = 9, x.tick(NIX), hieb += war(x, EA::RiHieb);
        PRUEFE(hieb == 3 && x.boss.z == BZ::Wanken && !x.boss.lohn, "%d Hiebe", hieb);
    }
    {  // Gleich danach die Schildwache: Der Rücken bringt ihn ins Wanken, so wie es ihm auf der Tafel steht
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3);
        x.bossTest(0);
        for (int t = 0; t < 900 && x.boss.wankRuhe == 0; t++) x.sp[0].leben = 6, x.sp[0].schutz = 9, x.tick(NIX);
        PRUEFE(x.boss.wankRuhe > 0 && x.boss.wankRuhe < 60, "Ruhe %d", x.boss.wankRuhe);
        x.bossTest(1);
        int wankt = 0;
        for (int k = 0; k < 24 && !wankt; k++) hiebe(x, -1, 10), wankt += x.boss.z == BZ::Wanken;
        PRUEFE(wankt, "wankt hinter dem Schild nie");
    }
    {  // Das Schwert kommt zurück und trifft auch dann
        Welt x = platz({2, -1, -1, -1}, Stufe::Mittel, 3);
        x.sp[0].pos = x.ge[size_t(x.boss.teil[0])].pos + V2{0, 5};
        x.bossTest(2);
        int faengt = 0, hin = 0, zurueck = 0;
        for (int t = 0; t < 400 && x.boss.z == BZ::Angriff; t++) {
            const auto q = x.ritter.wurf[0];
            x.sp[0].leben = 6, x.sp[0].schutz = 0;
            const V2 mitten = q.ab + (q.aus - q.ab) * .5f;
            x.sp[0].pos = x.boss.t > q.start + q.hin + 5 ? mitten : mitten + V2{norm(q.aus - q.ab).z, -norm(q.aus - q.ab).x} * 4.f;
            x.tick(NIX), faengt += war(x, EA::RiFaengt);
            (x.boss.t > q.start + q.hin + q.halt ? zurueck : hin) += war(x, EA::Schmerz);
        }
        PRUEFE(faengt == 1 && !hin && zurueck == 1, "gefangen %d, getroffen hin %d zurück %d", faengt, hin, zurueck);
    }
    {  // Zweite Hälfte: Ein Treffer auf den Kopf beendet den Wirbel. Der Kopf bleibt auf dem Platz
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3);
        zurHaelfte(x);
        x.bossTest(3);
        const int leben = x.boss.leben;
        for (int t = 0; t < 120; t++) x.sp[0].leben = 6, x.sp[0].pos = x.feldMitte() + V2{-12, 7}, x.tick(NIX);
        int stolpert = 0;
        for (int t = 0; t < 60 && !stolpert; t++) {
            x.sp[0].pos = x.ritter.kopf + V2{0, 1.2f}, x.sp[0].leben = 6, x.sp[0].schutz = 9;
            E4 e{};
            e[0].angriff = t % 10 < 4, e[0].ziel = {0, -1};
            x.tick(e), stolpert += war(x, EA::RiStolpert);
        }
        PRUEFE(stolpert == 1 && x.boss.z == BZ::Wanken && x.boss.lohn && x.boss.leben >= leben - 5, "stolpert %d, Zustand %d, Lohn %d, Leben %d statt %d, offen %d", stolpert, int(x.boss.z), int(x.boss.lohn), x.boss.leben, leben, int(x.boss.panzer.offen));
        x.bossTest(3);
        bool drin = true;
        for (int t = 0; t < 20 * TAKT; t++) x.sp[0].leben = 6, x.tick(NIX), drin &= x.begehbar(x.ritter.kopf, .3f);
        PRUEFE(drin, "Kopf ist davongehüpft");
    }
    {  // Mit Ziel: Am Panzer prallt alles ab. Seil durch, Leuchter fällt, ein Stück ist ab
        for (int held = 0; held < HELDEN; held++) {
            Welt x = platz({held, -1, -1, -1}, Stufe::Mittel, 3, false);
            const auto& r = x.ritter;
            const int leben = x.boss.leben;
            hiebe(x, 1, 60);
            PRUEFE(x.boss.leben == leben && x.aufgabe() == ZS::Leuchter && r.leuchter.size() == 3, "Held %d: der Panzer hält nicht", held);
            auto haut = [&](int k, int takte) {  // steht am Seil und schlägt darauf
                int ab = 0;
                for (int t = 0; t < takte && !ab; t++) {
                    auto& q = x.sp[0];
                    q.pos = r.leuchter[size_t(k)].haken + V2{0, 1.3f}, q.leben = q.maxLeben, q.schutz = 9;
                    if (q.z == SZ::Frei) q.blick = {0, -1};
                    E4 e{};
                    e[0].angriff = t % 10 < 4, e[0].ziel = {0, -1};
                    x.tick(e), ab += war(x, EA::RiSeilAb);
                }
                return ab;
            };
            // Steht er nicht darunter, kracht der Leuchter ins Leere und kommt wieder hoch
            x.ge[size_t(x.boss.teil[0])].pos = r.leuchter[2].ort, x.bossTest(2);
            PRUEFE(haut(0, 120) == 1 && !r.leuchter[0].trifft, "Held %d: Seil hält", held);
            int leer = 0;
            for (int t = 0; t < 40; t++) x.sp[0].schutz = 9, x.tick(NIX), leer += war(x, EA::RiLeuchter);
            PRUEFE(leer == 1 && x.zielFertig() == 0, "Held %d: daneben zählt trotzdem", held);
            for (int t = 0; t < 280; t++) x.sp[0].schutz = 9, x.sp[0].leben = 6, x.tick(NIX);
            PRUEFE(r.leuchter[0].z == LZ_HAENGT, "Leuchter bleibt unten");
            // Er gibt an und steht genau darunter
            for (int n = 0; n < 2; n++) {
                for (int t = 0; t < 400 && x.boss.z != BZ::Laeuft; t++) x.sp[0].schutz = 9, x.tick(NIX);
                x.bossTest(4);
                int pose = 0, k = -1;
                for (int t = 0; t < 200 && !pose; t++) x.sp[0].schutz = 9, x.sp[0].pos = x.feldMitte() + V2{0, 8}, x.tick(NIX), pose += war(x, EA::RiPose);
                k = x.leuchterUeber(x.ge[size_t(x.boss.teil[0])].pos);
                PRUEFE(pose == 1 && k >= 0 && x.leuchterReif(k), "Held %d: gibt nicht an", held);
                if (k < 0) break;
                PRUEFE(haut(k, 60) == 1 && r.leuchter[size_t(k)].trifft, "Held %d: trifft nicht", held);
                for (int t = 0; t < 30; t++) x.sp[0].schutz = 9, x.tick(NIX);
                PRUEFE(n ? x.boss.z == BZ::Wanken : x.zielFertig() == 1, "Held %d: Stück %d", held, x.zielFertig());
            }
        }
    }
    {  // Runde 2: Jeder Treffer auf den Kopf lässt den Körper zusammenklappen, dazwischen verschnauft der Kopf
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3, false);
        x.boss.phase = x.haltepunkt = 1, x.zielNeu();
        int treffer = 0, takte = 0;
        for (; takte < 1500 && x.boss.z != BZ::Wanken; takte++) {
            if (x.ritter.ab && x.ritter.ruhe <= 0) x.sp[0].pos = x.ritter.kopf + V2{0, 1.2f};
            x.sp[0].leben = 6, x.sp[0].schutz = 9;
            E4 e{};
            e[0].angriff = takte % 10 < 4, e[0].ziel = {0, -1};
            x.tick(e), treffer += war(x, EA::RiStolpert);
        }
        PRUEFE(treffer == 3 && takte > 280 && x.boss.z == BZ::Wanken, "Kopf %d-mal in %d Takten", treffer, takte);
        const int leben = x.boss.leben;
        for (int t = 0; t < 40; t++) {
            x.sp[0].pos = x.ritter.kopf + V2{0, 1.2f};
            E4 e{};
            e[0].angriff = t % 10 < 4, e[0].ziel = {0, -1};
            x.tick(e);
        }
        PRUEFE(x.boss.leben < leben, "im K.O. zählt der Kopf nicht");
    }
    for (int st = 0; st < STUFEN; st++)
        for (float k : {.3f, .6f, .95f})
            for (int n : {1, 2, 4}) {
                int gut = 0, takte = 0, neu = 0, stolpert = 0, schmerz = 0, wankt = 0;
                std::array<int, 5> kam{};
                for (int v = 0; v < viel * 2; v++) {
                    Welt x = platz({v % 4, n > 1 ? (v + 1) % 4 : -1, n > 2 ? (v + 2) % 4 : -1, n > 3 ? (v + 3) % 4 : -1}, Stufe(st), uint32_t(v * 13 + 5), false);
                    for (auto& q : x.sp) q.computer = q.aktiv;
                    for (int t = 0; t < 60 * 60 * (st ? 12 : 5) && !x.verloren; t++) {
                        E4 e{};
                        for (int i = 0; i < 4; i++)
                            if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), takte++;
                        for (auto& q : x.ereignisse) {
                            neu += q.art == EA::Neustart, stolpert += q.art == EA::RiStolpert, wankt += q.art == EA::BossWankt, schmerz += q.art == EA::Schmerz;
                            if (q.art == EA::BossAnsage) kam[size_t(q.wert)]++;
                        }
                        if (x.boss.art == BA::Knochenritter && x.boss.z != BZ::Befreit) {
                            const auto& g = x.ge[size_t(x.boss.teil[0])];
                            if (!std::isfinite(g.pos.x) || !x.begehbar(g.pos, .3f)) PRUEFE(false, "Ritter steht draußen");
                        }
                        if (war(x, EA::BossFrei)) {
                            gut++;
                            break;
                        }
                    }
                }
                if (st < 3 && k > .5f) PRUEFE(gut == viel * 2, "nur %d von %d geschafft", gut, viel * 2);
                printf("  Stufe %d Können %.2f %d Helden: %d von %d, %3d s, neu %.1f, gewankt %.1f, gestolpert %.1f, Treffer %.1f, Angriffe %d %d %d %d %d\n", st, double(k), n, gut,
                       viel * 2, takte / 60 / viel / 2, neu * .5 / viel, wankt * .5 / viel, stolpert * .5 / viel, schmerz * .5 / viel, kam[0], kam[1], kam[2], kam[3], kam[4]);
            }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
