// Alles, was sich zwischen PC und Konsole unterscheidet.
#pragma once
#include "../sim/sim.h"
#include <string>
#include <vector>
struct Knoepfe {
    sim::Eingabe spiel;
    bool da = false, start = false, minus = false, zusatz = false, ok = false, einzeln = false,
         links = false;  // einzeln: ein halber Controller quer, links: der linke, er hat Minus statt Plus
    int geraet = 0;  // wie aufnahme::Geraet, nur für die Aufnahme
    bool schulterL = false, schulterR = false, zurueck = false;  // fürs Menü
};
void pfStart();
void pfLies(std::array<Knoepfe, 4>& k);
void pfHaelften();  // Controller in zwei Hälften trennen und zusammenfügen, nur im Menü aufrufen
bool pfGedockt();
void pfRuettel(int spieler, float tief, float hoch);  // Vibration 0 bis 1, bleibt bis zum nächsten Aufruf. 0, 0: Ruhe
int pfFein();  // Zeilen des Fensters: 1080 am Fernseher, 720 in der Hand
// Grafiktakt in der Hand, 0 bis 2: 307 (so geht es los), 384 oder 460 MHz. Lauter Stufen, die das System Spielen
// anbietet, am Fernseher sind es von selbst 768. Gibt zurück, ob die Konsole es annimmt
bool pfTakt(int stufe);
void pfVsync(bool an);
struct Konto {
    std::string id, name;  // id: Name des Ordners
};
std::vector<Konto> pfKonten();             // die Nutzer der Konsole, auf dem PC drei feste
bool pfOrdner(const std::string& pfad);    // anlegen, auch wenn es ihn schon gibt
void pfSpur(const char* was);  // Startprotokoll: eine Zeile in start.txt, gleich auf der Karte. Verrät, wo ein Start hängen bleibt
extern const char *PF_DATEN, *PF_AUSGABE, *PF_NAME, *PF_WERTE, *PF_LEVEL, *PF_KARTE, *PF_DORF, *PF_MUSIK;
extern const bool PF_KONSOLE;
extern const char *PF_HALBE, *PF_BRUMMT;  // Hinweise im Menü: halbe Controller, Vibration im System. Leer: gibt es hier nicht
