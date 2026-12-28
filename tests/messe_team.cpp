// Was ist jeder Held wert? Allein, zu zweit und als Teil einer Vierergruppe (dieselbe Gruppe mit und ohne ihn), bei verschiedenem Können.
// Aufruf: messe_team [Runden] [Stufe] [Können] [Level …]   Gezählt wird nur die Zeit im Kampf, nicht Weg und Minispiel
#include "../src/sim/sim.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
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
struct Wert {
    double n = 0, gut = 0, zeit = 0, weh = 0, neu = 0, blase = 0;
    void dazu(const Wert& o) { n += o.n, gut += o.gut, zeit += o.zeit, weh += o.weh, neu += o.neu, blase += o.blase; }
    void zeige(const char* wer) const {
        printf("  %-26s geschafft %3.0f %%  Kampf %5.0f s  Herzen weg %5.1f  Blasen %4.1f  Neustarts %4.2f\n", wer, 100 * gut / n, zeit / n, weh / n / 2, blase / n, neu / n);
        fflush(stdout);
    }
};
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 6, st = c > 2 ? atoi(v[2]) : 1;
    const float kann = c > 3 ? float(atof(v[3])) : .6f;
    std::vector<std::string> level(v + std::min(c, 4), v + c);
    if (level.empty()) level = {"1-4", "2-2", "3-2", "4-4", "6-1"};
    const Werte w = Werte::lade(lies("data/werte.json"));
    static const char* N[HELDEN] = {"Runa", "Pimm", "Schütze", "Tamo", "Klapper"};
    std::vector<LevelPlan> plaene;
    for (auto& l : level) plaene.push_back(LevelPlan::lade(lies("data/level-" + l + ".json"), "level-" + l + ".json"));
    auto spiele = [&](std::array<int, 4> h) {
        Wert s;
        for (auto& p : plaene)
            for (int r = 0; r < runden; r++) {
                Welt x;
                x.starteLevel(w, p, Stufe(st), h, uint32_t(500 + 31 * r));
                for (auto& q : x.sp) q.computer = q.aktiv, q.gelernt = true;
                for (int i = 0; i < 4; i++) x.sp[size_t(i)].wahl = (r + i) % 3;
                x.lerne(lernZahl(p.nummer));
                int kampf = 0, t = 0;
                for (; t < 12 * 60 * TAKT && !x.gewonnen && !x.verloren; t++) {
                    std::array<Eingabe, 4> e;
                    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, kann);
                    x.tick(e), kampf += x.kampf >= 0;
                    for (auto& q : x.ereignisse) s.weh += q.art == EA::Schmerz ? q.wert : 0, s.blase += q.art == EA::Blase;
                }
                s.n++, s.gut += x.gewonnen && x.versuche <= 1, s.zeit += kampf / double(TAKT), s.neu += x.versuche;
            }
        return s;
    };
    printf("Stufe %d, Können %.2f, %d Runden je Level\nAllein\n", st, double(kann), runden);
    for (int k = 0; k < HELDEN; k++) spiele({k, -1, -1, -1}).zeige(N[k]);
    puts("Zu zweit, jeder Held mit jedem anderen");
    std::array<Wert, HELDEN> paar{};
    for (int a = 0; a < HELDEN; a++)
        for (int b = a + 1; b < HELDEN; b++) {
            const Wert q = spiele({a, b, -1, -1});
            q.zeige((std::string(N[a]) + " + " + N[b]).c_str()), paar[size_t(a)].dazu(q), paar[size_t(b)].dazu(q);
        }
    puts("Zu zweit, Mittel über alle Partner");
    for (int k = 0; k < HELDEN; k++) paar[size_t(k)].zeige(N[k]);
    puts("Zu viert, einer fehlt. Je schlechter das Team, desto mehr war er wert");
    for (int k = 0; k < HELDEN; k++) {
        std::array<int, 4> h{};
        for (int i = 0, n = 0; i < HELDEN; i++)
            if (i != k) h[size_t(n++)] = i;
        spiele(h).zeige((std::string("ohne ") + N[k]).c_str());
    }
}
