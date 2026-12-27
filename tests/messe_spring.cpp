// Vorübergehend: Wie oft schaffen es Computerspieler ohne Zurückrollen?
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main(int c, char** v) {
    const SA art = SA(atoi(v[1]));
    const int runden = c > 2 ? atoi(v[2]) : 100;
    const float K = c > 3 ? float(atof(v[3])) : .7f;
    const Werte w = Werte::lade(lies("data/werte.json"));
    LevelPlan basis;
    int k = -1;
    for (auto& d : std::filesystem::directory_iterator("data"))
        if (d.path().filename().string().rfind("level-", 0) == 0) {
            const LevelPlan p = LevelPlan::lade(lies(d.path().string()), d.path().string());
            if (p.arena) continue;
            for (int q = 0; q < int(p.kampf.size()); q++)
                if (p.kampf[size_t(q)].spiel == art) basis = p, k = q;
        }
    for (int wie = 0; wie < 4; wie++)  // 0 Computer, 1 nichts, 2 nur B im Takt, 3 B im Takt und lenkt wie ein Computer
        for (int st = 0; st < 4; st++) {
            LevelPlan p = basis;
            p.laenger(k, st);
            for (int n = 1; n <= 4; n++) {
                if (wie && n % 2) continue;
                int glatt = 0, fertig = 0;
                double sek = 0, rums = 0, neu = 0, sprung = 0, doppelt = 0;
                const int R = wie ? runden / 4 : runden;
                for (int r = 0; r < R; r++) {
                    Welt x;
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[size_t(i)] = (i + r) % 5;
                    x.starteLevel(w, p, Stufe(st), h, uint32_t(100 * n + 17 * r + 7));
                    for (auto& q : x.sp) q.computer = q.aktiv && !wie;
                    x.nurSpielen(k, true);
                    int nn = 0, t = 0;
                    for (; t < 5 * 60 * TAKT && !x.gewonnen && !x.verloren; t++) {
                        std::array<Eingabe, 4> e{};
                        for (int i = 0; i < n; i++) {
                            if (wie == 0 || wie == 3) e[size_t(i)] = computerspieler(x, i, K);
                            if (wie == 3) e[size_t(i)].angriff = art == SA::Lanze && e[size_t(i)].angriff;
                            if (wie >= 2) e[size_t(i)].hoch = (t + i * 7) % 40 < 20;
                            if (wie) x.sp[size_t(i)].regt = x.takt;
                        }
                        x.tick(e);
                        for (auto& q : x.ereignisse) {
                            nn += q.art == EA::Neustart || q.art == EA::LzFast;
                            rums += q.art == EA::SchlRumst || q.art == EA::KarrenRumst || q.art == EA::LzRumpelt || q.art == EA::LrRumst;
                            sprung += q.art == EA::SchlHuepft || q.art == EA::KarrenHuepft || q.art == EA::LzHuepft || q.art == EA::LrHuepft || q.art == EA::Sprung;
                            doppelt += q.art == EA::Sprung && q.nach.x > .5f;
                        }
                    }
                    fertig += x.gewonnen, glatt += x.gewonnen && !nn, neu += nn, sek += double(t) / TAKT;
                }
                printf("S %d %s Stufe %d zu %d: glatt %3d %%, fertig %3d %%, neu %.1f, %3.0f s, rums %.1f, spruenge %.1f, doppelt %.1f\n", int(art), std::array{"Computer", "nichts", "B im Takt", "B im Takt + lenkt"}[size_t(wie)], st, n, 100 * glatt / R, 100 * fertig / R, neu / R, sek / R, rums / R, sprung / R, doppelt / R);
                fflush(stdout);
            }
        }
}
