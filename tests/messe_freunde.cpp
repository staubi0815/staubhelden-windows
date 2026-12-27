// Wer ist in der Arena der Held? Ein guter Mensch mit einem oder drei Computerfreunden: Anteil an Schaden, besiegten Gegnern und letzten Schlägen am Großen.
// Aufruf: messe_freunde <Runden> [Können des Menschen] [Stufe]
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 5, st = c > 3 ? atoi(v[3]) : 1;
    const float kann = c > 2 ? float(atof(v[2])) : .85f;
    const Werte w = Werte::lade(lies("data/werte.json"));
    const LevelPlan p = LevelPlan::lade(lies("data/level-A.json"), "level-A.json");
    printf("Arena Stufe %d, Mensch %.2f, Freunde .55: Anteil des Menschen an Schaden, Besiegten, Großen\n", st, double(kann));
    for (int n : {2, 4}) {
        double alle[8]{}, je[HELDEN][2]{};
        for (int k = 0; k < int(p.kampf.size()); k++) {
            if (p.kampf[size_t(k)].spiel != SA::Keins || k == 9) continue;
            double haut = 0, haute = 0, weg = 0, wegAlle = 0, gross = 0, grossAlle = 0, takte = 0, neu = 0, hilft = 0, blase = 0;
            for (int r = 0; r < runden; r++) {
                Welt x;
                std::array<int, 4> h{-1, -1, -1, -1};
                for (int i = 0; i < n; i++) h[size_t(i)] = (i + r) % 5;
                x.starteLevel(w, p, Stufe(st), h, uint32_t(100 * n + 17 * r + 7));
                for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = i > 0, x.sp[size_t(i)].gelernt = true, x.sp[size_t(i)].wahl = (r / 5 + i) % 3;
                x.arenaAb(k);
                for (int t = 0; t < 12 * 60 * TAKT && !x.gewonnen && !x.verloren && x.kampfZahl == k; t++) {
                    std::array<Eingabe, 4> e;
                    for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, i ? .55f : kann);
                    std::array<int, 4> vor{};
                    for (int i = 0; i < n; i++) vor[size_t(i)] = x.sp[size_t(i)].besiegt;
                    const auto davor = x.ge;
                    const int versuche = x.versuche;
                    const bool unten = x.sp[0].z == SZ::Blase;
                    x.leben = 9, x.tick(e);
                    takte++, neu += x.versuche - versuche, blase += unten;
                    int grosse = 0;
                    for (size_t g = 0; g < davor.size(); g++) grosse += davor[g].lebt && !x.ge[g].lebt && (davor[g].gross || riesig(davor[g].art));
                    for (int i = 0; i < n; i++)
                        if (x.sp[size_t(i)].besiegt > vor[size_t(i)] && grosse) grossAlle++, gross += !i;
                    hilft += unten && x.sp[0].z != SZ::Blase;
                }
                for (int i = 0; i < n; i++) {
                    const auto& q = x.sp[size_t(i)];
                    haute += q.haute, wegAlle += q.besiegt, je[r % 5][1] += q.haute, je[r % 5][0] += i ? 0 : q.haute;
                    if (!i) haut += q.haute, weg += q.besiegt;
                }
            }
            printf("1+%d ab Platz %2d: Schaden %3.0f%%, Besiegte %3.0f%%, Große %3.0f%% von %3.0f, %4.0f s, %.1f neu, %.1f-mal geholt, %4.1f s in der Blase\n", n - 1, k, 100 * haut / std::max(1., haute), 100 * weg / std::max(1., wegAlle),
                   100 * gross / std::max(1., grossAlle), grossAlle / runden, takte / runden / TAKT, neu / runden, hilft / runden, blase / runden / TAKT);
            fflush(stdout);
            const double z[8] = {haut, haute, weg, wegAlle, gross, grossAlle, takte / runden / TAKT, neu / runden};
            for (int q = 0; q < 8; q++) alle[q] += z[q];
        }
        printf("1+%d ZUSAMMEN: Schaden %3.0f%%, Besiegte %3.0f%%, Große %3.0f%%, %4.0f s, %.1f neu\n", n - 1, 100 * alle[0] / alle[1], 100 * alle[2] / alle[3], 100 * alle[4] / std::max(1., alle[5]), alle[6], alle[7]);
        for (int q = 0; q < HELDEN; q++) printf("  Held %d: %.0f%% vom Schaden\n", q, 100 * je[q][0] / std::max(1., je[q][1]));
    }
}
