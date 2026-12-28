// Krüge, Kisten, Fässer und Sträucher: treffbar, begrenzter Platz in der Gegnerliste, seltene Funde
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
static int geprueft = 0, fehler = 0;
#define PRUEFE(b)                                                                        \
    do {                                                                                 \
        geprueft++;                                                                      \
        if (!(b)) fehler++, printf("FEHLER Zeile %d: %s (%s)\n", __LINE__, #b, level.c_str()); \
    } while (0)
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    return {std::istreambuf_iterator<char>(f), {}};
}
static int lebende(const Welt& w) {
    return int(std::count_if(w.ge.begin(), w.ge.end(), [](auto& g) { return g.lebt; }));
}
int main() {
    const Werte werte = Werte::lade(lies("data/werte.json"));
    std::string level;
    int herzen = 0, sterne = 0, alle = 0;
    for (auto* n : {"1-1", "1-2", "1-3", "1-4", "1-5", "2-1", "2-2", "2-3", "2-4", "2-5", "3-1", "3-2", "3-3", "3-4", "3-5", "4-1", "4-2", "4-3", "4-4", "4-5", "5-1", "5-2", "5-3", "5-4", "5-5", "6-1", "6-2", "6-3", "6-4", "6-5", "7-1", "7-2", "7-3", "7-4", "7-5", "8-1", "8-2", "8-3", "8-4", "8-5", "9-1", "9-2", "9-3", "9-4", "9-5", "W-1", "W-2", "W-3"}) {
        level = n;
        const LevelPlan plan = LevelPlan::lade(lies("data/level-" + level + ".json"), level);
        int zahl = 0;
        for (auto& d : plan.dinge) zahl += d.art == DA::Bruch;
        PRUEFE(zahl >= 10 && zahl <= (level >= "7" && level < "S" ? 80 : 60));
        for (int held = 0; held < 4; held++) {  // jeder Held zerschlägt jeden, von unten und von der Seite
            Welt w;
            w.starteLevel(werte, plan, Stufe::Mittel, {held, -1, -1, -1}, 5 + held);
            const int soll = w.zuSammeln;
            w.torOffen = true;
            for (auto& z : w.zwei) z.offen = true;
            for (auto& s : w.irr) s.geloest = 1;  // sonst trägt ihn der Nebel aus der Gasse
            if (plan.pyramide) w.kampfZahl = int(plan.kampf.size());  // hinter den Steintoren steht auch etwas
            for (size_t k = 0; k < w.dinge.size(); k++) {
                if (w.dinge[k].art != DA::Bruch) continue;
                const V2 o = w.dinge[k].pos;
                for (int t = 0; t < 90 && !w.dinge[k].fertig; t++) {
                    auto& p = w.sp[0];
                    V2 wo = o;
                    for (int r = 0; r < 4 && wo.x == o.x && wo.z == o.z; r++) {  // wo man auch stehen kann
                        const float a = float(r + int(k)) * 1.5708f;
                        const V2 q = o + V2{std::sin(a), std::cos(a)} * 1.35f;
                        bool frei = w.begehbar(q) && !w.imTeich(q);
                        for (auto& g : w.ge) frei &= !g.lebt || g.art != Art::Haufen || laenge(g.pos - q) > .8f;
                        if (frei) wo = q;
                    }
                    p.pos = wo, p.leben = p.maxLeben, p.z = p.z == SZ::Blase ? SZ::Frei : p.z;
                    for (auto& g : w.ge)
                        if (g.lebt && !steht(g.art)) g.lebt = false;
                    Eingabe e;
                    e.weg = norm(o - p.pos) * .3f, e.angriff = t % 16 < 4;
                    w.kampf = -1;
                    w.tick({e, {}, {}, {}});
                    PRUEFE(lebende(w) <= MAX_GEGNER - 18);
                }
                alle++;
                if (!w.dinge[k].fertig) printf("%s Held %d: %.1f %.1f hält stand\n", n, held, o.x, o.z);
                PRUEFE(w.dinge[k].fertig && w.dinge[k].wer < 0);
                herzen += w.dinge[k].fund == Fund::Herz, sterne += w.dinge[k].fund == Fund::Stern;
            }
            PRUEFE(w.zuSammeln == soll);
        }
    }
    printf("%d zerschlagen: %.1f %% Herz, %.1f %% Stern\n", alle, 100.f * herzen / alle, 100.f * sterne / alle);
    level = "Funde";
    PRUEFE(herzen > alle * .03f && herzen < alle * .08f);
    PRUEFE(sterne > alle * .1f && sterne < alle * .2f);
    {  // Ein Herz heilt, wer es braucht, sonst bleibt es liegen
        Welt w;
        w.starteLevel(werte, LevelPlan::lade(lies("data/level-1-1.json"), "1-1"), Stufe::Mittel, {0, -1, -1, -1}, 3);
        auto& p = w.sp[0];
        w.ha[0] = Happen{true, false, p.pos, 0, Fund::Herz};
        for (int t = 0; t < 60; t++) w.tick({});
        PRUEFE(std::any_of(w.ha.begin(), w.ha.end(), [](auto& h) { return h.lebt; }));
        p.leben -= 2;
        const int vorher = p.leben;
        for (int t = 0; t < 5; t++) w.tick({});
        PRUEFE(p.leben == vorher + 2);
        PRUEFE(std::none_of(w.ha.begin(), w.ha.end(), [](auto& h) { return h.lebt; }));
    }
    printf("Bruch: %d Prüfungen, %d Fehler\n", geprueft, fehler);
    return fehler > 0;
}
