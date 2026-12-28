// Aufnahme echter Spielrunden: je Level eine kleine Datei mit Tastendrücken, aus der der PC dasselbe Spiel noch einmal rechnet.
// Kein Netz, keine Namen, kein Konto. Voraussetzung: src/sim rechnet überall gleich (src/sim/gleich.h, tests/test_gleich.cpp).
#pragma once
#include "../sim/sim.h"
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
namespace aufnahme {
constexpr int DATEIEN = 60, SUMME_ALLE = 5 * sim::TAKT, SCHREIBEN_ALLE = 30 * sim::TAKT;
constexpr size_t GROESSTE = 2u << 20;  // länger wird keine Datei
constexpr float FREUND_KANN = .55f;    // so gut spielen die Computerfreunde
enum Geraet { G_UNBEKANNT, G_QUER, G_PAAR, G_PRO, G_HANDHELD, G_TASTATUR, G_GAMEPAD };  // womit gespielt wird: ein halber Controller quer, zwei Hälften, ein großer …
struct Mitspieler {
    int held = -1;  // -1: spielt nicht mit
    int geraet = G_UNBEKANNT;
    bool computer = false, engel = false;
    int gold = 0, waffen = 3, waffe = -1, item = 0;  // waffe -1: noch keine gelernt
    std::array<int, sim::PFADE> pfad{};              // Arena beim Weiterspielen
    std::array<int, sim::ITEMS> tasche{};
    std::array<int, 2> mit{-1, -1};
    std::array<int, sim::KRAFTSTEINE> steine{};
};
struct Start {  // alles, was außer den Tasten über den Verlauf entscheidet
    std::string fassung, level;
    std::string zeit;  // Datum und Uhrzeit, damit man die Runde wiederfindet
    int stufe = 1, platz = -1;  // platz: nur dieses Minispiel, aus dem Menü
    uint32_t saat = 1;
    int lernt = 0, arenaPlatz = 0, arenaLeben = 0;
    bool arena = false, taschen = true, neuland = false, edel = false, lohn = false;
    float freund = FREUND_KANN;
    std::array<Mitspieler, 4> wer;
};
void aufstellen(sim::Welt& w, const sim::Werte& werte, const sim::LevelPlan& plan, const Start& s);  // baut das Level auf, im Spiel und beim Nachspielen
std::string uhrzeit();
void glatt(sim::Eingabe& e, const sim::Eingabe& davor);  // Sticks auf 127 Stufen, ohne Zittern: So passen sie verlustfrei in ein Byte
enum Steht { S_LAEUFT, S_PAUSE, S_TAFEL, S_HILFE, S_FRAGE, S_SMILEY };
enum Ende { E_GESCHAFFT, E_VERLOREN, E_ABBRUCH, E_ZU_LANG };
enum Smiley { SM_KEINER, SM_LACHT, SM_GEHT, SM_TRAURIG };
class Schreiber {
public:
    void beginne(const std::string& ordner, const Start& s, const sim::Welt& w);  // nach dem Aufstellen
    void vor(const sim::Welt& w, const std::array<sim::Eingabe, 4>& in);          // direkt vor w.tick(in)
    void nach(const sim::Welt& w);                                                // direkt danach
    void tausche(int spieler, int waffe);                                         // Waffenwahl in der Pause
    void steht(Steht warum, double jetzt);                                        // jedes Bild: Läuft das Spiel, und wenn nicht, warum?
    void smiley(int platz, const std::array<int, 4>& wahl);
    void ende(Ende wie, const sim::Welt& w);
    bool laeuft() const { return an; }
    const std::string& datei() const { return pfad; }
    size_t groesse() const { return geschrieben + puffer.size(); }

private:
    void byte(int n) { puffer.push_back(char(uint8_t(n))); }
    void zahl(uint32_t n);  // je sieben Bit
    void vier(uint32_t n);
    void eingabe(const sim::Eingabe& e, const sim::Eingabe* davor);
    void warten();          // die gleichen Takte bis hierher
    void merke(const sim::Welt& w);
    void sichere();
    std::string pfad, puffer;
    size_t geschrieben = 0;
    bool an = false;
    uint32_t gleich = 0;
    int takte = 0, zuletzt = 0, versuche = 0;
    Steht grund = S_LAEUFT;
    double seit = 0;
    std::array<sim::Eingabe, 4> letzte{}, vorher{};
    int computer = 0, engel = 0;
    bool helfer = false;
};
// Welche Spiele in dieser Fassung schon nach einem Smiley gefragt haben
bool gefragt(const std::string& ordner, const std::string& fassung, const std::string& spiel);
void merkeGefragt(const std::string& ordner, const std::string& fassung, const std::string& spiel);
std::string spielVon(const sim::LevelPlan& plan, int platz);  // Name des Minispiels oder Bosses, leer: ein gewöhnlicher Kampf

struct Ergebnis {
    bool lesbar = false, gleich = true;
    std::string bericht;
    int takte = 0, abweichung = -1, summen = 0;  // abweichung: Takt der ersten falschen Prüfsumme
    uint32_t schluss = 0;                        // Prüfsumme am Ende
    Start start;
};
using Karte = std::function<sim::LevelPlan(const std::string&)>;
using JeTakt = std::function<void(sim::Welt&, int)>;  // nach jedem Takt, zum Zeichnen
Ergebnis spiele(const std::string& inhalt, const sim::Werte& werte, const Karte& level, const JeTakt& jeTakt = {}, bool wirkung = true, const std::string& alter = "");
// Alle Aufnahmen eines Ordners, je eine Zeile: Zeit, Level, Helden, Menschen oder Computer, Smileys. Ohne Nachspielen, geht sofort.
// alter: was nachher dazugesagt wurde, „Runa=6,Pimm=10" oder „1=6,2=10". Im Spiel wird danach nie gefragt
std::string uebersicht(const std::string& ordner, const Karte& level, const std::string& alter = "");
}  // namespace aufnahme
