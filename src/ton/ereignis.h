#pragma once
#include "../sim/sim.h"
void tonEreignisse(const sim::Welt& w, float mitteX);  // nach jedem Takt
void tonTakt(const sim::Welt& w, float mitteX);        // laufende Klänge: Kampf, Truhe, Klangkiste
void tonSeite(const std::string& klang);               // beim Aufschlagen einer Buchseite
