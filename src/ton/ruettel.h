// Vibration: macht aus dem, was in der Welt passiert, kurze Stöße für jeden Controller. Regeln und Quellen in docs/VIBRATION.md
#pragma once
#include <array>
#include "../sim/sim.h"
namespace ruettel {
struct Kraft {
    float tief = 0, hoch = 0;  // 0 bis 1: dumpfes Rumpeln und feines Kribbeln
};
void takt(const sim::Welt& w);                                    // nach jedem Takt
void stoss(int spieler, float tief, float hoch, int takte);       // der stärkere gewinnt, addiert wird nie
void ruhe(float sekunden);                                         // ausklingen lassen, wenn keine Welt läuft
void still();                                                     // sofort Ruhe, auch bei einer neuen Welt aufrufen
std::array<Kraft, 4> werte();                                     // so stark vibriert es gerade
}  // namespace ruettel
