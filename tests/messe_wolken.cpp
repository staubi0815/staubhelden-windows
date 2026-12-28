// messe_wolken <Level> <Runden> <Härte…>: Computerspieler ab drei in den Wolkenleveln, ohne und mit Steinen. So wird die Härte bestimmt
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <thread>
#include <vector>
#include "../src/sim/sim.h"
using namespace sim;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main(int n, char** a) {
    if (n < 3) return puts("messe_wolken <Level> <Runden> <Härte…>"), 1;
    const std::string nr = a[1];
    const int runden = std::max(1, atoi(a[2]));
    const int gold = getenv("GOLD") ? atoi(getenv("GOLD")) : (1 << (nr.back() - '1')) - 1;  // was man bis dahin gewonnen hat. 31: die erwachte Rüstung
    Werte w = Werte::lade(lies("data/werte.json"));
    if (const char* o = getenv("WUCHT")) w.k.wolken_wucht = float(atof(o));
    const LevelPlan urplan = LevelPlan::lade(lies("data/level-" + nr + ".json"), nr);
    const char* team = getenv("TEAM");  // 0421: feste Helden wie in messe_kampagne, sonst jede Runde andere
    const char* wahl = getenv("WAHL");  // 0120: ihre Waffen
    for (int h = 3; h < std::max(4, n); h++) {
        LevelPlan plan = urplan;
        if (h < n) plan.haerte[3] = float(atof(a[h]));
        printf("%s, Härte %.2f\n", nr.c_str(), double(plan.haerte[3]));
        for (int stein = getenv("KURZ") != nullptr; stein < 2; stein++)  // KURZ: nur mit Steinen, Können .95, zu dritt
            for (float k : {.8f, .95f})
                for (int viele = 3; viele <= 4; viele++) {
                    if (getenv("KURZ") && (k < .9f || viele > 3)) continue;
                    struct R { bool gut = false; int weit = 0, t = 0, blasen = 0, kampf = 0; std::array<int, 18> ort{}; std::array<int, 8> lang{}, weh{}; };
                    std::vector<R> r(static_cast<size_t>(runden));
                    std::vector<std::thread> faden;
                    const int kerne = std::max(1, std::min(4, int(std::thread::hardware_concurrency())));
                    for (int f = 0; f < kerne; f++)
                        faden.emplace_back([&, f] {
                            for (int s = f; s < runden; s += kerne) {
                                Welt x;
                                std::array<int, 4> wer{-1, -1, -1, -1};
                                for (int i = 0; i < viele; i++) wer[size_t(i)] = team ? team[i] - '0' : (s + i) % 5;
                                x.starteLevel(w, plan, Stufe::Hardcore, wer, uint32_t(s * 77 + 5));
                                x.lerne(6);
                                for (int i = 0; i < viele; i++) {
                                    auto& p = x.sp[size_t(i)];
                                    p.computer = p.gelernt = true, p.wahl = wahl ? wahl[i] - '0' : team ? i % 3 : (s + i) % 3;
                                    p.gold = gold;
                                    if (stein) x.steineTragen(i, {3, 3, 0, 3, 0, 0, 0, 0});
                                }
                                auto& q = r[size_t(s)];
                                for (; q.t < TAKT * 1200 && !x.gewonnen && !x.verloren; q.t++) {
                                    std::array<Eingabe, 4> e;
                                    for (int i = 0; i < viele; i++) e[size_t(i)] = computerspieler(x, i, k);
                                    int vor = 0, nach = 0;
                                    for (auto& p : x.sp) vor += p.aktiv ? p.leben : 0;
                                    x.tick(e);
                                    for (auto& p : x.sp) nach += p.aktiv ? p.leben : 0;
                                    if (x.kampf >= 0) q.lang[size_t(std::min(x.kampf, 7))]++, q.weh[size_t(std::min(x.kampf, 7))] += std::max(0, vor - nach);
                                    if (getenv("STURZ"))
                                        for (auto& z : x.ereignisse)
                                            if (z.art == EA::TeichPlumps) printf("Sturz %s Held %d bei %.0f %.0f\n", nr.c_str(), int(x.sp[size_t(z.wert)].held), double(z.pos.x), double(z.pos.z));
                                    for (auto& z : x.ereignisse)
                                        if (z.art == EA::Blase) q.blasen++, q.ort[size_t(x.kampf >= 0 ? std::min(x.kampf, 5) : x.zug.k >= 0 ? 6 + std::min(x.zug.k, 5) : 12 + std::min(x.kampfZahl, 5))]++;
                                }
                                q.gut = x.gewonnen, q.weit = x.wolkeWeit(), q.kampf = x.kampfZahl;
                            }
                        });
                    for (auto& t : faden) t.join();
                    int gut = 0, weit = 0, zeit = 0, blasen = 0;
                    std::array<int, 8> wo{};
                    for (auto& q : r) gut += q.gut, weit += q.weit, zeit += q.t / TAKT, blasen += q.blasen, wo[size_t(q.gut ? 7 : std::min(q.kampf, 6))]++;
                    printf("  Steine %d Können %.2f zu %d: %3d%% geschafft, weit %3d%%, %4d s, %.1f Blasen | verloren nach 0 bis 6 Kämpfen: %d %d %d %d %d %d %d\n", stein, double(k), viele, gut * 100 / runden, weit / runden, zeit / runden,
                           double(blasen) / runden, wo[0], wo[1], wo[2], wo[3], wo[4], wo[5], wo[6]);
                    if (getenv("WO")) {  // wo die Blasen herkommen: im Kampf, im Flug, unterwegs nach so vielen Kämpfen
                        std::array<int, 18> o{};
                        for (auto& q : r)
                            for (size_t j = 0; j < 18; j++) o[j] += q.ort[j];
                        printf("    Blasen je Runde:");
                        for (size_t j = 0; j < 18; j++)
                            if (o[j]) printf(" %s%d %.2f", j < 6 ? "K" : j < 12 ? "F" : "U", int(j % 6) + (j < 12), double(o[j]) / runden);
                        printf("\n    Kampf für Kampf Sekunden/Schaden:");
                        for (size_t j = 0; j < 8; j++) {
                            int l = 0, h2 = 0;
                            for (auto& q : r) l += q.lang[j], h2 += q.weh[j];
                            if (l) printf(" %d: %d/%.1f", int(j) + 1, l / TAKT / runden, double(h2) / runden);
                        }
                        puts("");
                    }
                    fflush(stdout);
                }
    }
}
