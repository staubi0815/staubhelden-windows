// Welcher Held richtet wie viel aus? Vier Computerspieler mit gleichem Können, jede Zusammenstellung gleich oft.
// Aufruf: messe_helden [Runden] [Können] [Stufe] [Level …]     ohne Level: Arena, 2-2, 4-3, 6-1
#include "../src/sim/sim.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
using namespace sim;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 5, st = c > 3 ? atoi(v[3]) : 1;
    const float kann = c > 2 ? float(atof(v[2])) : .6f;
    std::vector<std::string> level(v + std::min(c, 4), v + c);
    if (level.empty()) level = {"A", "2-2", "4-3", "6-1"};
    const Werte w = Werte::lade(lies("data/werte.json"));
    static const char* N[HELDEN] = {"Runa", "Pimm", "Schütze", "Tamo", "Klapper"};
    double alle[HELDEN][5]{};
    for (auto& l : level) {
        const LevelPlan p = LevelPlan::lade(lies("data/level-" + l + ".json"), "level-" + l + ".json");
        double z[HELDEN][5]{};
        for (int r = 0; r < runden * HELDEN; r++) {
            Welt x;
            std::array<int, 4> h{};
            for (int i = 0; i < 4; i++) h[size_t(i)] = (i + r) % HELDEN;
            x.starteLevel(w, p, Stufe(st), h, uint32_t(100 + 17 * r));
            const int lernt = l == "A" ? 3 : lernZahl(p.nummer);
            for (auto& q : x.sp) q.computer = q.aktiv, q.gelernt = true;
            for (int i = 0; i < 4; i++) x.sp[size_t(i)].wahl = (r / HELDEN + i) % 3;
            x.lerne(lernt);
            for (int t = 0; t < (l == "A" ? 6 : 10) * 60 * TAKT && !x.gewonnen && !x.verloren; t++) {
                std::array<Eingabe, 4> e;
                for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, kann);
                x.leben = 9, x.tick(e);
            }
            double haut = 0, weg = 0;
            for (auto& q : x.sp) haut += q.haute, weg += q.besiegt;
            for (auto& q : x.sp) {
                auto& s = z[size_t(q.held)];
                s[0]++, s[1] += 100 * q.haute / std::max(1., haut), s[2] += 100 * q.besiegt / std::max(1., weg), s[3] += q.verloren;
            }
        }
        for (int k = 0; k < HELDEN; k++) {
            printf("%-4s %-8s Schaden %4.1f %%  Besiegte %4.1f %%  verloren %4.1f\n", l.c_str(), N[k], z[k][1] / z[k][0], z[k][2] / z[k][0], z[k][3] / z[k][0]);
            for (int q = 0; q < 5; q++) alle[k][q] += z[k][q];
        }
        fflush(stdout);
    }
    for (int k = 0; k < HELDEN; k++) printf("ALLE %-8s Schaden %4.1f %%  Besiegte %4.1f %%  verloren %4.1f   (25 %% wäre gleich viel)\n", N[k], alle[k][1] / alle[k][0], alle[k][2] / alle[k][0], alle[k][3] / alle[k][0]);
}
