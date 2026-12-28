// Misst die Kämpfe allein, ohne Weg und Minispiele: Dauer, Neustarts, verlorene Herzen, wie voll der Platz ist.
// Aufruf: messe_ansturm <Runden> <Level oder A> [Können] [Stufe]. Je Zeile ein Kampfplatz oder eine Welle, dahinter je Spielerzahl 1 bis 4
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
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
struct Zelle {
    double takte = 0, neu = 0, weh = 0, da = 0;
    int laeufe = 0, sauber = 0, voll = 0;  // sauber: höchstens ein Neustart
    void zeig() const {
        const double n = std::max(1, laeufe);
        printf(" | %3.0f%% %3.0f s %4.2f neu %5.1f weh %4.1f/%2d da", 100 * sauber / n, takte / n / TAKT, neu / n, weh / n, da / std::max(1., takte), voll);
    }
};
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 10, nur = c > 4 ? atoi(v[4]) : -1;
    const std::string was = c > 2 ? v[2] : "1-1";
    const float kann = c > 3 ? float(atof(v[3])) : .55f;
    const Werte w = Werte::lade(lies("data/werte.json"));
    const LevelPlan p = LevelPlan::lade(lies("data/level-" + was + ".json"), "level-" + was + ".json");
    printf("%s, Können %.2f: höchstens ein Neustart / Sekunden / Neustarts / Schaden je Held / Gegner im Mittel und höchstens, bei 1 2 3 4 Spielern\n", was.c_str(), kann);
    for (int st = 0; st < STUFEN; st++) {
        if (nur >= 0 && st != nur) continue;
        std::map<int, std::array<Zelle, 4>> z;
        for (int k = 0; k < int(p.kampf.size()); k++) {
            const auto& q = p.kampf[size_t(k)];
            if (q.spiel != SA::Keins || (!p.arena && q.boss != BA::Keiner) || k == 9) continue;
            for (int n = 1; n <= 4; n++)
                for (int r = 0; r < runden; r++) {
                    Welt x;
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[size_t(i)] = (i + r) % 5;
                    x.starteLevel(w, p, Stufe(st), h, uint32_t(100 * n + 17 * r + 7));
                    for (int i = 0; i < 4; i++) x.sp[size_t(i)].computer = x.sp[size_t(i)].aktiv, x.sp[size_t(i)].gelernt = true, x.sp[size_t(i)].wahl = (r / 5 + i) % 3;
                    if (p.arena) x.arenaAb(k);
                    else x.nurSpielen(k), x.lerne(lernZahl(p.nummer));
                    std::map<int, Zelle> hier;
                    for (int t = 0; t < 30 * 60 * TAKT && !x.gewonnen && !x.verloren && x.kampfZahl == k; t++) {
                        std::array<Eingabe, 4> e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, kann);
                        const int nr = x.kampf < 0 ? -1 : p.arena ? x.arenaWelle() : k, vor = x.versuche;
                        x.helfer |= !p.arena && x.pech >= 2;
                        if (p.arena) x.leben = 9;
                        x.tick(e);
                        if (nr < 0) continue;
                        auto& s = hier[nr];
                        const int da = x.gegnerzahl();
                        s.takte++, s.neu += x.versuche - vor, s.da += da, s.voll = std::max(s.voll, da);
                        for (auto& q2 : x.ereignisse)
                            if (q2.art == EA::Schmerz) s.weh += q2.wert / n;
                        if (p.arena && hier[nr].neu > 5) break;
                    }
                    for (auto& [nr, s] : hier) {
                        auto& g = z[nr][size_t(n - 1)];
                        g.takte += s.takte, g.neu += s.neu, g.weh += s.weh, g.da += s.da, g.voll = std::max(g.voll, s.voll), g.laeufe++;
                        g.sauber += s.neu <= 1 && !x.verloren;
                    }
                }
        }
        for (auto& [nr, a] : z) {
            printf("Stufe %d %s %2d", st, p.arena ? "Welle" : "Platz", nr);
            for (auto& q : a) q.zeig();
            puts("");
        }
        fflush(stdout);
    }
}
