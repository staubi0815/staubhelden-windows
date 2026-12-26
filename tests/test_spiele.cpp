// Minispiele aus dem Menü: Jedes lässt sich allein starten, wird von Computerspielern geschafft und endet dann.
// Aufruf: test_spiele [Runden]. Gibt die Dauer je Spiel aus, danach richten sich die Bestzeiten
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 1;
    const Werte w = Werte::lade(lies("data/werte.json"));
    std::vector<std::string> dateien;
    for (auto& d : std::filesystem::directory_iterator("data"))
        if (d.path().filename().string().rfind("level-", 0) == 0) dateien.push_back(d.path().string());
    std::sort(dateien.begin(), dateien.end());
    int spiele = 0;
    for (auto& d : dateien) {
        const LevelPlan plan = LevelPlan::lade(lies(d), d);
        for (int k = 0; k < int(plan.kampf.size()); k++) {
            if (plan.kampf[size_t(k)].spiel == SA::Keins) continue;
            spiele++;
            printf("%s Platz %d, Sekunden bei 1/2/3/4:", plan.nummer.c_str(), k + 1);
            for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer}) {
                printf("  |");
                for (int n = 1; n <= 4; n++) {
                    int summe = 0;
                    for (int r = 0; r < runden; r++) {
                        Welt x;
                        const std::array<int, 4> alle{0, 1, 2, 0};
                        std::array<int, 4> h{-1, -1, -1, -1};
                        std::copy_n(alle.begin(), n, h.begin());
                        x.starteLevel(w, plan, st, h, uint32_t(100 * n + r + 7));
                        for (auto& q : x.sp) q.computer = q.aktiv;
                        x.nurSpielen(k);
                        int t = 0, los = -1;
                        for (; t < 12 * 60 * TAKT && !x.gewonnen; t++) {
                            std::array<Eingabe, 4> e;
                            for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .7f);
                            x.tick(e);
                            if (los < 0 && x.kampf == k) los = t;
                            if (x.kampf >= 0 && x.kampf != k) break;
                        }
                        PRUEFE(los >= 0 && los < 5 * TAKT, "%s: beginnt erst nach %d Takten", plan.nummer.c_str(), los);
                        PRUEFE(x.gewonnen, "%s mit %d auf Stufe %d nicht geschafft, Kampf %d", plan.nummer.c_str(), n, int(st), x.kampf);
                        PRUEFE(x.kampfZahl == k + 1 && x.spielTakte > 5 * TAKT && x.spielTakte < t, "%s: Zahl %d, Uhr %d von %d",
                               plan.nummer.c_str(), x.kampfZahl, x.spielTakte, t);
                        summe += x.spielTakte;
                    }
                    printf(" %4d", summe / runden / TAKT);
                }
            }
            puts("");
            fflush(stdout);
        }
    }
    PRUEFE(spiele >= 15, "nur %d Spiele gefunden", spiele);
    printf("%d Spiele, %d Prüfungen, %d Fehler\n", spiele, anzahl, fehler);
    return fehler ? 1 : 0;
}
