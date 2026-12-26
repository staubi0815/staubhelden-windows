// Misst, was Computerspieler in den Minispielen schaffen. Daraus macht tools/sterne.py die Grenzen für zwei und drei Sterne (src/sim/sterne.h).
// Aufruf: messe_spiele [Runden] [Teil von 0] [Teile] [nur Spiel] [Können]. Je Zeile: M Spiel Stufe Spieler Sekunden geschafft/Runden Name P Patzer S Verteilung der Sterne W einzelne Werte
// Ohne Können spielen sie je Stufe besser: Auf Hardcore soll drei Sterne nur bekommen, wer es wirklich kann
#include <algorithm>
#include <array>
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
    const float kann = c > 5 ? float(atof(v[5])) : 0, KANN[4] = {.6f, .7f, .85f, .95f};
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
        for (int st = 0; st < 4; st++) {
            LevelPlan p = wo.first;
            p.laenger(wo.second, st);
            for (int n = 1; n <= 4; n++) {
                if (nr++ % teile != teil || (nur >= 0 && art != nur)) continue;
                std::vector<int> wert;
                double sek = 0, patzer = 0;
                int gut = 0;
                std::array<int, 3> sterne{};
                for (int r = 0; r < runden; r++) {
                    Welt x;
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[size_t(i)] = (i + r) % 5;
                    x.starteLevel(w, p, Stufe(st), h, uint32_t(100 * n + 17 * r + 7));
                    for (auto& q : x.sp) q.computer = q.aktiv;
                    x.nurSpielen(wo.second, true);
                    for (int t = 0; t < 8 * 60 * TAKT && !x.gewonnen && !x.verloren; t++) {
                        std::array<Eingabe, 4> e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, kann > 0 ? kann : KANN[st]);
                        x.tick(e);
                    }
                    if (!x.gewonnen) continue;
                    gut++, wert.push_back(x.wert() - x.wertung.bonus), sek += double(x.spielTakte) / TAKT, patzer += x.wertung.fehler, sterne[size_t(x.sterne() - 1)]++;
                }
                printf("M %d %d %d %.0f %d/%d %s P %.1f S %d-%d-%d W", art, st, n, gut ? sek / gut : 0., gut, runden, spielName(SA(art)), gut ? patzer / gut : 0., sterne[0], sterne[1], sterne[2]);
                for (int v2 : wert) printf(" %d", v2);
                puts("");
                fflush(stdout);
            }
        }
}
