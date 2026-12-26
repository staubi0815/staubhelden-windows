// Misst, was Computerspieler in den Minispielen schaffen. Daraus macht tools/sterne.py die Grenzen für zwei und drei Sterne (src/sim/sterne.h).
// Aufruf: messe_spiele [Runden] [Teil von 0] [Teile] [nur Spiel]. Je Zeile: M Spiel Stufe Spieler Wert Sekunden geschafft/Runden Name
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "../src/sim/sim.h"
using namespace sim;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 1, teil = c > 2 ? atoi(v[2]) : 0, teile = c > 3 ? atoi(v[3]) : 1, nur = c > 4 ? atoi(v[4]) : -1;
    const Werte w = Werte::lade(lies("data/werte.json"));
    std::map<int, std::pair<LevelPlan, int>> spiele;
    for (auto& d : std::filesystem::directory_iterator("data"))
        if (d.path().filename().string().rfind("level-", 0) == 0) {
            const LevelPlan p = LevelPlan::lade(lies(d.path().string()), d.path().string());
            if (p.arena) continue;
            for (int k = 0; k < int(p.kampf.size()); k++)
                if (p.kampf[size_t(k)].spiel != SA::Keins) spiele[int(p.kampf[size_t(k)].spiel)] = {p, k};
        }
    int nr = 0;
    for (auto& [art, wo] : spiele)
        for (int st = 0; st < 4; st++)
            for (int n = 1; n <= 4; n++) {
                if (nr++ % teile != teil || (nur >= 0 && art != nur)) continue;
                double wert = 0, sek = 0;
                int gut = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x;
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[size_t(i)] = (i + r) % 5;
                    x.starteLevel(w, wo.first, Stufe(st), h, uint32_t(100 * n + 17 * r + 7));
                    for (auto& q : x.sp) q.computer = q.aktiv;
                    x.nurSpielen(wo.second, true);
                    for (int t = 0; t < 8 * 60 * TAKT && !x.gewonnen && !x.verloren; t++) {
                        std::array<Eingabe, 4> e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .6f);
                        x.tick(e);
                    }
                    if (!x.gewonnen) continue;
                    gut++, wert += x.wertung.regel.art == WA::Zeit ? x.spielTakte : x.wertung.punkte, sek += double(x.spielTakte) / TAKT;
                }
                printf("M %d %d %d %.0f %.0f %d/%d %s\n", art, st, n, gut ? wert / gut : 0., gut ? sek / gut : 0., gut, runden, spielName(SA(art)));
                fflush(stdout);
            }
}
