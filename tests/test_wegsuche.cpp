// Die Wegsuche nennt nie den eigenen Standort als nächstes Ziel, sonst zappelt ein Computerfreund auf der Stelle. Geprüft in allen Leveln, an vielen Stellen und dicht an jedem Rand
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main() {
    const Werte werte = Werte::lade(lies("data/werte.json"));
    std::vector<std::string> alle;
    for (auto& d : std::filesystem::directory_iterator("data"))
        if (const std::string n = d.path().stem().string(); n.rfind("level-", 0) == 0) alle.push_back(n.substr(6));
    std::sort(alle.begin(), alle.end());
    long anzahl = 0, fehler = 0;
    for (auto& nr : alle) {
        const LevelPlan plan = LevelPlan::lade(lies("data/level-" + nr + ".json"), nr);
        Welt x;
        x.starteLevel(werte, plan, Stufe::Mittel, {0, 1, -1, -1}, 1);
        if (x.kampf >= 0) continue;  // in Menüspielen gibt es nur einen Platz
        int hier = 0;
        std::vector<V2> stellen;
        for (auto& f : plan.boden)
            for (float r : {.32f, .46f, .72f, 2.f})
                for (float u : {0.f, .15f, .5f, .85f, 1.f})
                    for (float v : {0.f, .15f, .5f, .85f, 1.f}) {
                        const V2 q{f.a.x + r + u * (f.b.x - f.a.x - 2 * r), f.a.z + r + v * (f.b.z - f.a.z - 2 * r)};
                        if (!f.nass && x.begehbar(q, .45f)) stellen.push_back(q);
                    }
        uint32_t w = 7;
        for (int n = 0; n < 60000 && stellen.size() > 1; n++) {
            w = w * 1664525u + 1013904223u;
            const V2 von = stellen[(w >> 8) % stellen.size()];
            w = w * 1664525u + 1013904223u;
            const V2 nach = stellen[(w >> 8) % stellen.size()];
            if (laenge(nach - von) < 2 || laenge(nach - von) > 45) continue;
            bool geht;
            const V2 q = x.trocken(von, nach, geht);
            anzahl++;
            if (geht && laenge(q - von) < .05f && fehler++ >= 0 && hier++ < 3) printf("  FEHLER %s: von %.2f/%.2f nach %.2f/%.2f heißt stehenbleiben\n", nr.c_str(), double(von.x), double(von.z), double(nach.x), double(nach.z));
        }
        if (hier) printf("%s: %d Stellen\n", nr.c_str(), hier);
    }
    printf("Wegsuche: %ld Prüfungen, %ld Fehler\n", anzahl, fehler);
    return fehler != 0;
}
