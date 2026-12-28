// Die goldene Rüstung: jedes Teil allein und alle fünf zusammen (erwacht). Aufruf: test_gold
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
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
static const char* PROBE = R"({"nummer": "W-3", "name": "Probe", "musik": "hoehle", "strand": true, "moor": true, "wolke": true, "haerte": [1, 1, 1, 1],
 "start": [0, 0], "ziel": [116, 0], "boden": [{"x": [-9, 124], "z": [-8, 8]}],
 "weg": [[0, 0], [60, 0], [116, 0]], "dinge": [], "ziele": ["a", "b", "c"], "buch": {"vor": [], "nach": []},
 "kampf": [{"x": [86, 108], "z": [-7, 7], "wellen": [{"knochling": 2}]}]})";
namespace sim {
struct Pruefer {
    static void trifft(Welt& x, int schaden) { x.schadeSpieler(0, schaden, x.sp[0].pos + V2{2, 0}, -1); }
    static void haut(Welt& x, int g) { x.schadeGegner(g, 5, {1, 0}, 0, 0, Ha::Nah); }
    static void kampf(Welt& x) { x.kampf = 0, x.welleStarten(0); }
};
}  // namespace sim
static Welt neu(int held, int gold, uint32_t saat = 5) {
    Welt x;
    x.starteLevel(werte, plan, Stufe::Hardcore, {held, (held + 1) % HELDEN, -1, -1}, saat);
    for (auto& p : x.sp) p.gelernt = p.aktiv, p.gold = gold;
    x.tick({}), x.tick({});
    return x;
}
static int zaehl(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
int main() {
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(PROBE, "W-3");
    for (int held = 0; held < HELDEN; held++) {
        const Welt ohne = neu(held, 0), vier = neu(held, GOLD_ALLE & ~1), alle = neu(held, GOLD_ALLE);
        PRUEFE(!ohne.erwacht(0) && !vier.erwacht(0) && alle.erwacht(0), "Held %d: erwacht erst mit allen fünf", held);
        PRUEFE(vier.sp[0].maxLeben == ohne.sp[0].maxLeben + 2 * GOLD_HERZ && alle.sp[0].maxLeben == ohne.sp[0].maxLeben + VOLL_HERZ && alle.sp[0].leben == alle.sp[0].maxLeben, "Held %d: Herzen %d %d %d", held,
               ohne.sp[0].maxLeben, vier.sp[0].maxLeben, alle.sp[0].maxLeben);
        // Zehn Prozent schneller
        float weit[2];
        for (int k = 0; k < 2; k++) {
            Welt x = k ? alle : ohne;
            E4 e;
            e[0].weg = {1, 0};
            const float ab = x.sp[0].pos.x;
            for (int t = 0; t < 60; t++) x.tick(e);
            weit[k] = x.sp[0].pos.x - ab;
        }
        PRUEFE(std::fabs(weit[1] / weit[0] - VOLL_SCHNELLER) < .03f, "Held %d: %.2f statt %.2f Meter", held, double(weit[1]), double(weit[0]));
        PRUEFE(std::fabs(ohne.rettzeit(0) / alle.rettzeit(0) - VOLL_WECKT) < .01f, "Held %d: weckt nicht doppelt so schnell", held);
        // Jeder vierte Treffer prallt ab
        int prallt = 0;
        Welt x = alle;
        for (int t = 0; t < 400; t++) {
            x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 0, x.sp[0].z = SZ::Frei, x.sp[0].huelle = false, x.ereignisse.clear();
            Pruefer::trifft(x, 1), prallt += zaehl(x, EA::GoldPrallt);
        }
        PRUEFE(prallt > 70 && prallt < 130, "Held %d: %d von 400 prallen ab", held, prallt);
        // Goldfunke: einmal je Kampf steht er sofort wieder, das kostet keine Feder. Beim zweiten Mal nicht
        x = alle;
        const int federn = x.federn;
        int funken = 0, blasen = 0;
        for (int t = 0; t < 200; t++) {
            x.sp[0].schutz = 0;
            if (x.sp[0].leben > 0) Pruefer::trifft(x, 60);
            if (zaehl(x, EA::GoldFunke) && !funken) PRUEFE(x.sp[0].leben == x.sp[0].maxLeben / 2 && x.sp[0].z != SZ::Blase && x.federn == federn, "Held %d: steht nicht auf", held);
            funken += zaehl(x, EA::GoldFunke), blasen += x.sp[0].z == SZ::Blase || x.sp[0].z == SZ::Haufen;
            if (blasen) break;
            x.tick({});
        }
        PRUEFE(funken == 1 && blasen, "Held %d: %d Goldfunken", held, funken);
        Pruefer::kampf(x);
        PRUEFE(!x.sp[0].funkeWeg, "neuer Kampf, neuer Goldfunke");
        // In Minispielen und in der Arena wirkt sie nicht
        x = alle, x.spiel.art = SA::Kristalle;
        PRUEFE(!x.erwacht(0), "wirkt im Minispiel");
        x = alle, x.plan.arena = true;
        PRUEFE(!x.erwacht(0), "wirkt in der Arena");
        x = alle, x.sp[0].gold = 0, x.tick({});
        PRUEFE(x.sp[0].maxLeben == ohne.sp[0].maxLeben, "ausgezogen und doch %d", x.sp[0].maxLeben);
    }
    // Zwanzig Prozent stärker
    int schaden[2] = {};
    for (int k = 0; k < 2; k++) {
        Welt x = neu(0, k ? GOLD_ALLE : 0);
        const int g = x.erzeuge(Art::Krieger, x.sp[0].pos + V2{2, 0});
        for (int t = 0; t < 600; t++) {
            x.ge[size_t(g)].leben = 1000, x.ge[size_t(g)].z = GZ::Pause;
            Pruefer::haut(x, g);
            schaden[k] += 1000 - x.ge[size_t(g)].leben;
        }
    }
    PRUEFE(std::fabs(float(schaden[1]) / float(schaden[0]) - 1 - VOLL_STARK) < .04f, "Schaden %d statt %d", schaden[1], schaden[0]);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
