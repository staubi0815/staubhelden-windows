// Testumgebung am PC (docs/TESTUMGEBUNG.md): die Spielkabine und das Bild-Zeugnis. Gehört nicht in die Fassung zum Spielen
#pragma once
#include "sim/sim.h"
#include <string>
// Spielt Held 1 nur nach Befehlen aus einem Ordner, das Spiel steht dazwischen still. Bedient wird sie mit tools/kabine.sh
int pruefKabine(const sim::Werte& werte, const sim::LevelPlan& plan, int platz, const std::string& name, const std::string& ausgabe);
// Computerfreunde spielen, gemessen wird nur am Bild: Findet jeder seine Figur? Kann man die Texte lesen?
int pruefZeugnis(const sim::Werte& werte, const sim::LevelPlan& plan, int platz, const std::string& name, const std::string& ausgabe);
