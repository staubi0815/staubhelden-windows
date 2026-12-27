// Kronenklau beim Schleimkönig in 1-5: aufheben, zuwerfen, die beiden ineinander locken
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
static Welt koenig(int n, Stufe st, uint32_t saat) {
    Welt x;
    x.starteLevel(w, p, st, {0, n > 1 ? 1 : -1, n > 2 ? 2 : -1, n > 3 ? 3 : -1}, saat);
    x.kampfZahl = nr;
    for (int i = 0; i < 4; i++) x.sp[i].pos = p.kampf[nr].f.mitte() + V2{-3.f + 2 * i, 6};
    for (int t = 0; t < 400 && (x.boss.art == BA::Keiner || x.boss.z == BZ::Auftritt); t++) x.tick({});
    x.boss.phase = x.haltepunkt = 1, x.zielNeu();  // zweite Runde
    for (int t = 0; t < 400 && x.krone.z == KZ::Sitzt; t++) x.tick({});
    for (auto& q : x.sp) q.leben = q.maxLeben;
    PRUEFE(x.boss.phase == 1 && x.boss.teil[1] >= 0 && x.boss.z == BZ::Klau && x.krone.z == KZ::Liegt && x.panzerDa() && x.aufgabe() == ZS::Krone);
    return x;
}
static void nimm(Welt& x, int i) {  // Held i hebt sie auf
    for (int t = 0; t < 30; t++) x.tick({});
    x.sp[i].pos = x.krone.ort;
    x.tick({});
    PRUEFE(x.krone.z == KZ::Kopf && x.kroneTraegt() == i && gab(x, EA::KroneHat));
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-1-5.json"), "level-1-5.json");
    for (size_t i = 0; i < p.kampf.size(); i++)
        if (p.kampf[i].boss == BA::Schleimkoenig) nr = int(i);
    puts("Wer in der Mitte steht und rechtzeitig weggeht, lässt die beiden zusammenknallen");
    for (int st = 0; st < 4; st++) {
        Welt x = koenig(1, Stufe(st), 1);
        nimm(x, 0);
        const int leben = x.boss.leben;
        E4 e{};
        int bonk = 0;
        for (int t = 0; t < 1100 && x.boss.z == BZ::Klau; t++) {
            const V2 m = (x.ge[x.boss.teil[0]].pos + x.ge[x.boss.teil[1]].pos) * .5f, d = m - x.sp[0].pos;
            const V2 q = x.ge[x.boss.teil[0]].pos - m, quer = norm({q.z, -q.x});
            const float weit = std::min(laenge(x.sp[0].pos - x.ge[x.boss.teil[0]].nach),
                                        laenge(x.sp[0].pos - x.ge[x.boss.teil[1]].nach));
            const int bald = x.kroneSprung() + x.kroneRast() - x.krone.satz;
            e[0].weg = {};
            if (x.krone.satz > 6 && x.krone.satz <= x.kroneSprung()) {
                if (weit < 2.6f) e[0].weg = quer * (punkt(quer, x.feldMitte() - m) < 0 ? -1.f : 1.f);
            } else if (laenge(d) > .3f && (x.krone.satz <= 0 || (x.krone.satz > 6 && bald > 5)))
                e[0].weg = norm(d);
            x.tick(e), bonk += gab(x, EA::KroneBonk);
        }
        PRUEFE(bonk == x.zielStuecke() && x.boss.z == BZ::Wanken && x.boss.lohn && x.krone.z == KZ::Sitzt);
        PRUEFE(x.boss.leben == leben);
        PRUEFE(x.sp[0].leben == x.sp[0].maxLeben);
        for (int t = 0; t < 60; t++) x.tick({});
        PRUEFE(x.krone.z == KZ::Sitzt);  // nicht gleich noch einmal
        PRUEFE(laenge(x.ge[x.boss.teil[0]].pos - x.ge[x.boss.teil[1]].pos) > 2);
    }
    puts(
        "Zuwerfen mit A, schlagen geht nicht. Wer getroffen wird, verliert sie. Liegt sie herum, holen sie die "
        "Schleime");
    {
        Welt x = koenig(2, Stufe::Mittel, 5);
        nimm(x, 0);
        x.sp[1].pos = x.sp[0].pos + V2{4, 0};
        E4 e{};
        e[0].angriff = true;
        x.tick(e);
        PRUEFE(x.krone.z == KZ::Fliegt && x.sp[0].z == SZ::Frei);
        for (int t = 0; t < 30; t++) x.tick({});
        PRUEFE(x.kroneTraegt() == 1);
        bool weg = false;
        int t = 0;
        for (; t < 1500 && x.boss.z == BZ::Klau; t++) x.tick({}), weg |= gab(x, EA::KroneWeg);
        PRUEFE(weg && x.krone.z == KZ::Sitzt && t < 1500);
    }
    {
        Welt x = koenig(1, Stufe::Mittel, 5);  // niemand will sie
        x.sp[0].pos = x.feldMitte() + V2{-10, 7};
        int t = 0;
        for (; t < 2000 && x.krone.z != KZ::Sitzt; t++) {
            x.sp[0].leben = x.sp[0].maxLeben;
            x.tick({});
        }
        PRUEFE(x.krone.z == KZ::Sitzt && t < 1200);
        for (t = 0; t < 600; t++) x.sp[0].leben = x.sp[0].maxLeben, x.tick({});
        PRUEFE(x.krone.z == KZ::Sitzt && x.boss.z != BZ::Klau);
    }
    puts("Letzte Runde: Nach dem ersten Bonk kleben sie zusammen, und er spuckt wieder Pustepilze");
    {
        Welt x = koenig(1, Stufe::Mittel, 5);
        x.boss.phase = x.haltepunkt = 2, x.zielNeu();
        PRUEFE(x.aufgabe() == ZS::Krone);
        x.zielTest();
        x.boss.z = BZ::Laeuft;
        x.tick({});
        PRUEFE(x.boss.teil[1] < 0 && x.boss.phase == 2 && x.aufgabe() == ZS::Pilz && x.ge[size_t(x.boss.teil[0])].dick > 1);
        int pilze = 0;
        for (int t = 0; t < 300; t++) x.sp[0].leben = 9, x.tick({}), pilze = std::max(pilze, int(x.zielOrte().size()));
        PRUEFE(pilze > 0);
        // weggeschossen, und zwar quer über den Platz: Er trifft
        for (int t = 0; t < 600 && x.zielOrte().empty(); t++) x.sp[0].leben = 9, x.tick({});
        for (auto& g : x.ge)
            if (g.lebt && g.art == Art::Pustepilz) {
                const V2 o = x.ge[size_t(x.boss.teil[0])].pos;
                x.boss.z = BZ::Laeuft, x.boss.t = 0, x.boss.dauer = 200;
                g.pos = o + norm(x.feldMitte() + V2{3, 0} - o) * 8, g.z = GZ::Laeuft;
                const int vorher = x.zielFertig();
                x.kickTest(int(&g - x.ge.data()), norm(o - g.pos));
                for (int t = 0; t < 90; t++) x.sp[0].leben = 9, x.tick({});
                PRUEFE(x.zielFertig() > vorher || x.boss.z == BZ::Wanken);
                break;
            }
    }
    puts("Ein Computer wirft sie nicht weg, ein Riese stampft lieber");
    for (int r = 0; r < 20; r++) {
        Welt x = koenig(2, Stufe::Mittel, 40 + r);
        nimm(x, 0);
        x.sp[0].computer = true;
        bool wurf = false;
        for (int t = 0; t < 30; t++) x.tick({computerspieler(x, 0, .6f)}), wurf |= gab(x, EA::KroneWurf);
        PRUEFE(!wurf && x.kroneTraegt() == 0);
        x.sp[0].kraft = Kr::Riese, x.sp[0].kraftZeit = 300;
        x.tick({});
        PRUEFE(x.krone.z == KZ::Liegt);
    }
    puts("Mit Computerspielern, 20 Jagden je Feld: Bonk/Sekunden/verlorene Herzen");
    for (int st = 0; st < 4; st++)
        for (float k : {.2f, .6f, 1.f}) {
            printf("  %d %.1f |", st, k);
            for (int n = 1; n <= 4; n++) {
                int gut = 0, takte = 0, weh = 0;
                for (int r = 0; r < 20; r++) {
                    Welt x = koenig(n, Stufe(st), 100 + r);
                    int vor = 0, nach = 0;
                    for (auto& q : x.sp) {
                        if (!q.aktiv) continue;
                        if (q.z == SZ::Blase) q.z = SZ::Frei;
                        q.leben = q.maxLeben, vor += q.leben;
                    }
                    nimm(x, 0);
                    for (auto& q : x.sp) q.computer = true;
                    bool bonk = false;
                    int t = 0;
                    for (; t < 60 * 60 && x.krone.z != KZ::Sitzt && x.kampf == nr; t++) {
                        E4 e{};
                        for (int i = 0; i < 4; i++)
                            if (x.sp[i].aktiv) e[i] = computerspieler(x, i, k);
                        const int leben = x.boss.leben;
                        x.tick(e);
                        if (x.boss.z != BZ::Befreit) x.boss.leben = leben;
                        bonk |= gab(x, EA::KroneBonk);
                    }
                    PRUEFE(t < 60 * 60);
                    for (auto& q : x.sp) nach += q.aktiv ? q.leben : 0;
                    gut += bonk, takte += t, weh += vor - nach;
                }
                printf(" %2d/%3d/%4.1f |", gut, takte / 1200, weh / 20.f);
            }
            puts("");
        }
    printf("Kronenklau: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
