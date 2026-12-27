// Spaß-Level der Arena (jux.cpp) und der Klunkerkönig (klunker.cpp): enden immer, tun nicht weh, zählen nicht als Welle. „mess": Punkte je Spielerzahl
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, geprueft = 0;
#define PRUEFE(b) (geprueft++, (b) ? 0 : (fehler++, fehler < 40 ? printf("  FEHLER Zeile %d  %s\n", __LINE__, #b) : 0))
using E4 = std::array<Eingabe, 4>;
static Werte w;
static LevelPlan p;
static std::string lies(const char* n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static int zahl(const Welt& x, EA a) { return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; })); }
static Welt drin(int platz, int n, Stufe st, uint32_t saat, bool computer) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = int((saat + uint32_t(i)) % 5);
    x.starteLevel(w, p, st, h, saat);
    x.arenaAb(platz), x.offen = 0, x.wahlZeit = 0;
    for (auto& q : x.sp) q.computer = q.aktiv && computer;
    for (int t = 0; t < 900 && x.kampf != platz; t++) {
        for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = p.kampf[size_t(platz)].f.mitte() + V2{-3.f + 2 * float(i), 4};
        x.tick({});
    }
    PRUEFE(x.kampf == platz);
    for (int t = 0; t < 400 && x.wellenPause > 0; t++) x.tick({});
    return x;
}
static void spass(bool zeigen) {
    static const char* N[3] = {"Krüge", "Torten", "Hüpfburg"};
    for (int nr = 0; nr < 3; nr++)
        for (int n = 1; n <= 4; n++)
            for (int st = 0; st < STUFEN; st++)
                for (int faul = 0; faul < 2; faul++) {
                    if (faul && (st || n == 3)) continue;
                    const int platz = 2 + 3 * nr;
                    Welt x = drin(platz, n, Stufe(st), uint32_t(nr * 7 + n + st), !faul);
                    PRUEFE(x.juLaeuft() && x.arenaWelle() == 10 * (nr + 1) && x.arenaGeschafft() == 10 * (nr + 1));
                    const int versuche = x.leben;
                    int t = 0, punkte = 0, sterne = 0, muster = 0, items = 0, riese = 0;
                    for (auto& q : x.sp) q.leben = std::max(1, q.leben - 2);
                    std::array<int, 4> von{};
                    for (; t < 130 * TAKT && x.kampf == platz; t++) {
                        E4 e{};
                        for (int i = 0; i < 4 && !faul; i++)
                            if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, .3f + .2f * float(i));
                        const int vor = x.sp[0].leben;
                        x.tick(e);
                        punkte = std::max(punkte, x.jux.punkte), muster += zahl(x, EA::JuMuster), items += zahl(x, EA::ItemDa), riese += zahl(x, EA::JuFertig), von = x.jux.von;
                        if (x.jux.art) sterne = x.juSterne();
                        PRUEFE(x.sp[0].leben >= vor && !x.verloren);
                        for (auto& q : x.sp)
                            if (q.aktiv) PRUEFE(q.z != SZ::Blase && std::isfinite(q.pos.x + q.pos.z + q.y) && p.kampf[size_t(platz)].f.drin(q.pos, .2f));
                    }
                    if (zeigen && !faul) printf("%-9s Stufe %d, %d Spieler: %3d Punkte, %d Sterne, %3d s, je Spieler %d %d %d %d, Muster %d\n", N[nr], st, n, punkte, sterne, t / TAKT, von[0], von[1], von[2], von[3], muster);
                    if (x.kampf == platz) printf("  %s, Stufe %d, %d Spieler, faul %d: endet nicht\n", N[nr], st, n, faul);
                    PRUEFE(x.kampf < 0 && t < 100 * TAKT && riese == 1 && x.portal() && x.arenaWelle() == 10 * (nr + 1));
                    PRUEFE(faul || (punkte > 5 * n && sterne >= 1));
                    PRUEFE(nr || faul || muster > 1);
                    for (auto& q : x.sp) PRUEFE(!q.aktiv || q.leben == q.maxLeben);
                    PRUEFE(x.leben == versuche + (nr == 2 && Stufe(st) != Stufe::Hardcore));
                    PRUEFE(items >= 0);
                    for (int k = 0; k < 200; k++) x.tick({});  // aus der Hüpfburg landen alle wieder am Boden
                    for (auto& q : x.sp) PRUEFE(!q.aktiv || q.y == 0);
                }
}
static void klunker() {
    for (int n = 1; n <= 4; n += 3)
        for (bool torte : {false, true}) {
            Welt x = drin(9, n, Stufe::Mittel, 5, false);
            for (int t = 0; t < 400 && x.boss.z != BZ::Laeuft; t++) x.tick({});
            PRUEFE(x.boss.art == BA::Klunkerkoenig && x.boss.z == BZ::Laeuft && x.aufgabe() == ZS::Torte);
            for (int t = 0; t < 5 && !x.meister.panzer; t++) x.tick({});
            PRUEFE(x.meister.panzer);
            const int g = x.boss.teil[0], vor = x.boss.leben;
            x.schlagPruef(g, 40, {1, 0});
            PRUEFE(vor == x.boss.leben);
            bool nahm = false, traf = false;
            int t = 0;
            for (; t < 60 * TAKT && x.meister.panzer; t++) {
                E4 e{};
                for (auto& q : x.sp) q.leben = q.maxLeben, q.schutz = 9;
                for (auto& q : x.meister.torte)
                    if (torte && q.z == 2 && x.klTraegt(0) < 0 && x.sp[0].z == SZ::Frei) x.sp[0].pos = q.o;
                if (x.klTraegt(0) >= 0) nahm = true, e[0].fix = x.sp[0].anvisiert < 0 && t % 2, e[0].angriff = x.sp[0].anvisiert >= 0 && t % 6 < 3;  // anvisieren, werfen
                x.tick(e), traf |= zahl(x, EA::KlMatt) > 0;
            }
            PRUEFE(!x.meister.panzer && x.boss.z == BZ::Wanken && x.boss.lohn && nahm == torte && traf == torte && (torte ? t < 12 * TAKT : t > 40 * TAKT));
        }
    {  // zweites Drittel: Die Edelsteine sitzen links und rechts am Mantel und gehen mit ihm mit
        Welt x = drin(9, 2, Stufe::Mittel, 5, false);
        for (int t = 0; t < 400 && x.boss.z != BZ::Laeuft; t++) x.tick({});
        x.boss.phase = 1, x.zielNeu(), x.tick({});
        PRUEFE(x.aufgabe() == ZS::Klunker && x.zielStuecke() == 2 && x.zielOrte().size() == 2);
        const int g = x.boss.teil[0], vor = x.boss.leben;
        for (int k = 0; k < 2; k++) {
            const int s = x.meister.stein[size_t(k)];
            PRUEFE(s >= 0 && laenge(x.ge[size_t(s)].pos - x.ge[size_t(g)].pos) < 2.6f);
            for (int n = 0; n < x.astHerzen(); n++) {
                PRUEFE(x.klStein(s) && x.boss.z != BZ::Wanken);
                x.schlagPruef(s, 5, {1, 0});
                for (int t = 0; t < 10; t++) {
                    for (auto& q : x.sp) q.leben = q.maxLeben, q.schutz = 9, q.pos = x.feldMitte() + V2{0, x.feldHalb().z - 1};
                    x.tick({});
                }
            }
            PRUEFE(!x.klStein(s));
        }
        PRUEFE(x.boss.z == BZ::Wanken && x.boss.leben == vor);
    }
    for (int st = 0; st < STUFEN; st++) {  // zu besiegen, und danach ist die Arena geschafft
        Welt x = drin(9, 4, Stufe(st), 3, true);
        int t = 0, matt = 0, stark = 0;
        for (; t < 60 * 60 * 8 && !x.gewonnen; t++) {
            E4 e{};
            for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .8f), x.sp[size_t(i)].leben = x.sp[size_t(i)].maxLeben;
            x.tick(e), matt += zahl(x, EA::KlMatt), stark += zahl(x, EA::Starker);
        }
        printf("Klunkerkönig Stufe %d: %s nach %d s, %d mal matt, %d Große\n", st, x.gewonnen ? "besiegt" : "steht noch", t / TAKT, matt, stark);
        PRUEFE(x.gewonnen && matt && (stark == 2 || !st) && x.arenaWelle() == 31);  // auf Leicht ist er oft schneller besiegt, als die Großen hereinstapfen
    }
}
int main(int argc, char** argv) {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-A.json"), "A");
    spass(argc > 1 && !strcmp(argv[1], "mess"));
    klunker();
    printf("%d Prüfungen, %d Fehler\n", geprueft, fehler);
    return fehler > 0;
}
