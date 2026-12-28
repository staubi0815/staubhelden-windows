// Klänge werden beim Start berechnet, die Musik spielt eine Band aus freien Aufnahmen (instrumente.bin) nach
// data/musik.json. Kennt weder SDL noch raylib.
#pragma once
#include <string>
#include <vector>
namespace ton {
enum class K {
    Schwung,
    SchwungGross,
    Treffer,
    Wucht,
    Staub,
    Haufen,
    Block,
    PerfekterBlock,
    Schmerz,
    Blase,
    Befreit,
    Heilung,
    Schuss,
    Zauber,
    Entsteht,
    Welle,
    Neustart,
    Teleport,
    Bereit,
    Leer,
    Wechsel,
    Kette,
    Explosion,
    Gefroren,
    Splittern,
    Brand,
    Netz,
    Stoss,
    Ring,
    Rolle,
    Aufstieg,
    Gewaehlt,
    Kombi,
    Voll,
    Kuppel,
    Anvisiert,
    Platz,
    PlatzFrei,
    Truhe,
    Stueck,
    Herz,
    Klangkiste,
    Saft,
    Platte,
    Tor,
    Geholt,
    Tick,
    Knopf,
    Blatt,
    Niesen,
    Klappern,
    Sieg,
    Motiv,
    Frage,
    Laterne,
    Wind,
    Brummen,
    Knarren,
    Rums,
    Schwindel,
    Wandel,
    Erloest,
    Plopp,
    Klonk,
    Bluete,
    Mampf,
    Platsch,
    Blubber,
    Rascheln,
    Geklaut,
    Gerettet,
    Krone,
    Glocke,
    Gefunden,
    FahneHoch,
    Daheim,
    Ruf,
    TorSchlag,
    TorHeil,
    TorBricht,
    Eimer,
    Wurzel,
    Fest,
    Los,
    Trommel,
    Trommeln,
    Kick,
    Puff,
    Fell,
    FellGross,
    Pfahl,
    Donner,
    Sog,
    Mut,
    Eule,
    Knack,
    Quak,
    Robbe,
    Pluff,
    Rutsch,
    Schelle,
    Sturm,
    Fauchen,
    Pfft,
    Pust,
    Tauen,
    Knirsch,
    Kichern,
    Troete,
    Klangstab,
    Bimm,
    KrugBricht,
    HolzBricht,
    Sternchen,
    Hopp,
    Tapp,
    Pfiff,
    Pfeife,
    Miau,
    Muh,
    Maeh,
    Wuff,
    Schnarch,  // Opa Granit: Chrrr … püüüh
    Richtig,  // Taste im richtigen Moment: helles Bling
    Daneben,
    SchildAuf,  // ein goldener Schild geht auf
    Kling,      // und lässt alles abprallen
    Puuuh,
    Zahl
};
enum class M {
    Aus,
    Schlaflied,
    Dorf,
    Lied,
    Lied2,
    Weg,
    Nacht,
    Apfel,
    Karren,
    Schleim,
    Wald,
    Fahnen,
    Suche,
    Tor,
    Riese,
    Schnee,
    Burg,
    Arena,
    Boss,
    BossKoenig,
    BossRiese,
    BossYeti,
    Turnier,
    BossRitter,
    Strand,
    Glut,
    Wueste,
    Hoehle,
    Wolken,
    Donner,
    Hagel,
    Vogelzug,
    Auge,
    Nimbus,
    Still,
    Orchester,
    Jux,
    Zahl
};
M liedVon(const std::string& name);  // so heißt es in data/musik.json, Aus = gibt es nicht
// Die Spieluhr hat zwei Lieder: Je Notenblatt erklingt ein Teil mehr, alle sind gleich lang
constexpr int LIEDTEILE = 10, UHRLIEDER = 2;
// Rechnet alle Klänge aus, liest Aufnahmen und Noten. Wirft bei falschen Noten einen Fehler mit Teil und Takt.
void start(const std::string& noten, const std::string& instrumente);
// seite -1 links bis 1 rechts, hoehe 2 = eine Oktave höher
void spiel(K k, float laut = 1, float seite = 0, float hoehe = 1);
extern void (*hoert)(K k);  // Prüfstand: erfährt jeden Klang, auch ohne Lautsprecher
void musik(M m, bool ausleiern = false);  // ausleiern: die Spieluhr wird langsamer und bleibt stehen
void vonVorn();                           // das laufende Lied beginnt neu
// Im Kampf wird dasselbe Lied schneller und voller. hitze 0 bis 1: wie viel gerade los ist, ganz heiß einen Halbton
// höher
void kampf(bool an, float hitze = 0);
void superkraft(bool an);  // Trommeln dazu, solange jemand eine Superkraft hat
void orchester(int n);     // im Finale: so viele der sechs Gruppen spielen mit
void leiser(float f);      // Musik zurücknehmen, 1 = volle Lautstärke
void lautstaerke(float musik, float klang);  // aus den Optionen, je 0 bis 1
void musikAn(bool an);
bool musikAn();
void mische(float* stereo, int bilder);  // 48 kHz, links und rechts im Wechsel
const std::vector<short>& probe(K k);    // nur für die Prüfung
float dauer(M m);                        // Länge eines Durchlaufs in Sekunden
const char* name(K k);
}  // namespace ton
bool tonGeraet();  // Lautsprecher öffnen. Ohne Lautsprecher läuft das Spiel stumm weiter.
void tonEnde();
