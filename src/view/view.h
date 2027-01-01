// Darstellung. Liest die Welt, ändert sie nie.
#pragma once
#include "../sim/sim.h"
#include <raylib.h>
#include <string>
extern float viewFein;  // so fein wird die Welt sonst gezeichnet: 1 = 1280 x 720, 1.5 = Full HD
inline int viewProben = 4;  // STAUB_PROBEN=0: Prüfbilder ohne Glättung, auf GitHub rechnet das der Prozessor
struct Einstellung {
    bool schatten = true, unschaerfe = true;
    float aufloesung = viewFein;
    int proben = viewProben;  // je Bildpunkt, für glatte Kanten. 0: keine Glättung
};
constexpr int KOSTUEME = 10;
struct Platz {
    bool dabei = false, bereit = false, computer = false;
    int held = 0;
    bool engel = false;  // Schutzengel
    int kostuem = 0;     // 0 = normal, sonst 1 bis KOSTUEME
};
void viewStart(const std::string& daten);
// Vor einem heiklen Farbprogramm mit Namen: darf es benutzt werden? Danach mit nullptr: Es ging gut.
extern bool (*viewWagt)(const char*);
extern bool viewMisst;  // jeden Malschritt einzeln melden, nicht nur die ersten Bilder
extern void (*viewSpur)(const char*);  // meldet jeden Schritt beim Laden und in den ersten Bildern
void viewStaubFrei();  // alles schon sauber: nach der Lernseite am geschafften Ziel
void viewBuehne(const sim::LevelPlan* plan);  // Kulisse aufbauen, nullptr = Arena
void viewEreignisse(const sim::Welt& w);      // nach jedem Takt aufrufen
void viewTakt(const sim::Welt& w);            // Effekte und Kamera um einen Takt weiter
void viewZeichne(const sim::Welt& w, const Einstellung& e, bool anzeige);
struct TorBild {  // Sterntor vor einer Station
    bool da = false, offen = false;
    int nr = 0, sterne = 0, vonSterne = 1, schwer = 0, vonSchwer = 1;
    std::string fehlt;  // im ersten Level, in dem noch ein Stern zu holen ist
};
struct KartenFeld {  // eine Station auf der Levelkarte
    std::string nummer, name;
    bool gebaut = false, offen = false, frisch = false;  // frisch: gerade freigespielt, der Staub fliegt davon
    std::array<bool, 3> ziele{};
    std::array<std::string, 3> text;
    int bild = 7, stufe = -1;  // bild: Zeichen fürs dritte Ziel
    bool wolke = false;        // W-1 bis W-6: eine feste Stufe
    int weit = 0;              // dort: bester Versuch in Prozent
    TorBild tor;
};
// Levelkarte. wo: Weg der Gruppe in Metern, stellt sich beim Zeichnen auf die gewählte Station ein
void viewKarte(const sim::Karte& k, const std::vector<KartenFeld>& f, int wahl, const std::array<Platz, 4>& p,
               const Einstellung& e, float zeit, float dt, bool sofort, int dorf = 0, float schloss = 99, float torAuf = 99);  // dorf: 1 offen, 2 mit Neuem. schloss: so lange ist es her, dass jemand gegen das nächste Schloss lief. torAuf: so lange, dass ein Sterntor aufging
void viewTitel(const Einstellung& e, float zeit, int art);  // Startbild. art: 0 kein Controller da, 1 ja, 2 nur das Bild fürs Symbol
enum { M_ABENTEUER, M_SPIELE, M_ARENA, M_ERFOLGE, M_OPTIONEN, MENUE };  // Zeilen im Hauptmenü
void viewMenue(const std::array<Platz, 4>& p, sim::Stufe s, const std::string& abenteuer, int modus,
               const std::array<bool, 4>& verbunden, const Einstellung& e, float zeit, int waehlt = -1);  // waehlt: dieser Computerplatz wird gerade besetzt
struct SpielFeld {  // ein Minispiel in der Auswahl
    int bild = 0;   // SA
    bool offen = false;
    std::string ab;  // Level, das es freischaltet
    std::array<int, 4> best{}, sterne{};  // je Stufe: Zeit in Takten oder Punkte, 0: noch nicht gespielt
};
void viewSpiele(const std::vector<SpielFeld>& f, int wahl, float zeit);
void viewSpielStufen(const SpielFeld& f, sim::Stufe s, float zeit);  // Seite zu einem Spiel: vier Stufen, was zählt, was schwerer wird
struct ErfolgZeile {
    std::string nummer, name;          // ohne Nummer und mit kopf: Überschrift einer Welt
    bool kopf = false, offen = false;  // offen: schon einmal so weit gewesen
    std::array<int, 4> sterne{};       // je Stufe: 1 geschafft, 2, 4 die beiden anderen Sterne
    std::array<std::string, 4> best{};  // Minispiele: der Rekord darunter
};
struct ErfolgBild {
    int reiter = 0, oben = 0;  // 0 Kampagne, 1 Minispiele, 2 Wellen, 3 Kostüme. oben: erste sichtbare Zeile
    std::vector<ErfolgZeile> zeilen;
    std::array<int, 4> wellen{};
    std::array<std::array<int, 2>, KOSTUEME + 1> kleid{};  // hat und braucht
    std::array<bool, KOSTUEME + 1> frei{};
};
constexpr int ERFOLG_SEITEN = 4, ERFOLG_ZEILEN = 9;  // so viele passen ins Bild
void viewErfolge(const ErfolgBild& b, float zeit);
const char* viewSpielTitel(int spiel);
std::string viewRekord(int spiel, int wert);  // Zeit oder Punkte als Text, leer: noch keiner
void viewArena(int best, int weiter, int leben, sim::Stufe s, float zeit, bool kammer = true);  // Startseite. best: so viele Wellen geschafft, weiter: gespeichert ab dieser Welle oder 0
void viewArenaErgebnis(const sim::Welt& w, const Einstellung& e, float zeit, int best, int vorher);  // vorher: Rekord vor diesem Lauf
void viewSpielErgebnis(const sim::Welt& w, const Einstellung& e, float zeit, int spiel, int best, bool neu);  // best: Rekord vor oder nach diesem Lauf
void viewBuch(const sim::Seite& s, int nr, int von, float zeit, const Einstellung& e);  // Bilderbuchseite
// Schlussseite im Level. gespeichert: 1 ja, 0 ging nicht, -1 nichts sagen. neu: Level, das jetzt offen ist
void viewErgebnis(const sim::Welt& w, const Einstellung& e, float zeit, int gespeichert, const std::string& neu,
                  const std::string& held = "", int kleid = 0);  // held: gerade frei geworden. kleid: neues Kostüm
void viewNeuesKleid(int kleid, float zeit);  // Banner auf den Schlussseiten von Minispiel und Arena, 0: keins
struct DorfBild {
    float lied = -1;                        // Sekunden, seit die Spieluhr spielt, -1 = still
    bool zweites = false;                   // welches ihrer beiden Lieder
    int noten = 0, klangsteine = 0;         // gefunden
    std::array<bool, KOSTUEME + 1> frei{};  // Kostüme in der Rüstkammer
    std::array<int, 4> denkmal{0, 1, 2, 3};  // diese Helden stehen in Gold auf dem Sockel
    std::array<int, 32> satz{};             // je Nachbar der Satz, den er gerade sagt
};
void viewDorf(const sim::Welt& w, const Einstellung& e, const std::array<Platz, 4>& p, const DorfBild& d, float zeit);
struct KammerPlatz {  // ein Feld in der Rüstkammer
    bool dabei = false, computer = false, fertig = false, verbraucht = false;  // verbraucht: hat in diesem Level schon getauscht
    int held = 0, zeile = 0, waffe = 0, waffen = 3, stein = 0, item = 0, kostuem = 0;
    std::array<int, 3> traegt{-1, -1, -1};
    std::array<int, 2> mit{-1, -1};
    std::array<int, sim::ITEMS> tasche{};
    int gold = 0, teil = 0;  // goldene Rüstung: was er trägt, je Teil ein Bit, und wo der Zeiger steht
};
struct KammerBild {
    std::array<KammerPlatz, 4> p;
    std::array<int, sim::KRAFTSTEINE> stufe{};  // gekaufte Kraftsteine
    std::array<bool, KOSTUEME + 1> frei{};
    int plaetze = 0, gelernt = 0;  // gelernt: so viele aus LERNT
    int goldDa = 0;                // gewonnene Teile, 0: Die Zeile gibt es noch nicht
    bool nurWaffe = false, arenaPause = false;  // aus der Pause heraus. arenaPause: zwischen zwei Karten, da zählt keiner mit
};
void viewKammer(const KammerBild& d, const Einstellung& e, float zeit);
// „Hat etwas gelernt!": held -1: Platz frei. nr: die wievielte Fähigkeit aus LERNT
struct LernBild {
    std::array<int, 4> held{-1, -1, -1, -1}, kostuem{}, waffe{};
    int nr = 0, gold = -1;  // gold: stattdessen ein goldenes Teil für alle
    bool erwacht = false;   // alle fünf sind da: Die goldene Rüstung erwacht
    bool lohn = false;     // Nimbus ist befreit: Walpfeife, Wolkenflügel und das Denkmal
};
void viewLernt(const LernBild& d, const Einstellung& e, float zeit);
struct LadenBild {  // Fips' Laden
    int diamanten = 0, plaetze = 1, wahl = 0, held = 0, erklaert = 0;  // erklaert: Seite 1 bis 3, 0 = fertig
    std::array<int, sim::KRAFTSTEINE> stufe{}, preis{};                // preis der nächsten Stufe, 0: ganz ausgebaut
    std::array<int, 3> traegt{-1, -1, -1};
    float seitKauf = 99;
};
void viewLaden(const LadenBild& d, float zeit);
void viewErnte(int geerntet, int kasse, float zeit);  // auf den Schlussseiten: so viele Diamanten gab es
void viewUmziehen(const sim::Welt& w, int i);  // Sternchen beim Kostümwechsel
void viewWesen(bool bande = false);            // Übersicht aller Modelle, zum Prüfen
void viewKamera(const sim::Welt& w, bool sofort);
void viewText(const char* t, float x, float y, float gr, Color f, int ausrichtung = 0);  // 0 links, 1 mitte, 2 rechts
// Wie viewText, aber einzelne A, B, X, Y werden als Taste gezeichnet. art wie viewArt, 3 = beides, 0 = was gerade
// benutzt wird
void viewTasten(const char* t, float x, float y, float gr, Color f, int ausrichtung = 1, int art = 0);
float viewMitte();                // Bildmitte in Metern, für die Seite eines Klangs
bool viewImBild(sim::V2 p);       // liegt der Punkt im sichtbaren Bereich über der Anzeige?
extern int viewGold[5];           // goldene Teile je Spieler, auf der Karte und in der Rüstkammer. Zuletzt: alle gewonnenen
extern int viewKostuem[4];        // Kostüm je Spieler
void viewKleider(int seite);      // alle Kostüme, zum Prüfen. ab 3: die besonderen, eins je Seite allein ab 10
extern const char *viewHalbe, *viewBrummt;  // Hinweise, die nur auf manchen Geräten gelten
extern int viewPlus;             // Starttaste im Bild: 1 Plus, 2 Minus (linker halber Controller), 3 beide
extern bool viewAbgegeben[4];     // hat in der Pause aufgehört, der Computer spielt für ihn
extern int viewArt[4];            // je Spieler: 0 Computer, 1 voller Controller, 2 halber Controller
struct OptBild {
    int zeile = 0, musik = 10, klang = 10, wackeln = 2, ruettel = 2, konten = 1, zahlen = 1, hilfen = 0;
    bool zeichen = false, aufnahme = true, imSpiel = false, hart = false;  // imSpiel: ohne Spielstand und Zurücksetzen
    std::array<Platz, 4> platz;
    std::string konto, stand;      // Name und was darin geschafft ist
    bool anderes = false, leer = false, test = false;  // anderes: gerade nicht geladen. test: der Stand zum Ausprobieren
};
enum { O_MUSIK, O_KLANG, O_WACKELN, O_RUETTEL, O_ZEICHEN, O_HILFEN, O_ZAHLEN, O_AUFNAHME, O_ENGEL, O_STAND, O_NEU, OPTIONEN };  // Zeilen der Optionen, die letzten zwei nur im Menü
void viewOptionen(const OptBild& o, float zeit);
// Testmodus: L und R halten, dann X X A A B B Y Y
enum { T_HEIL, T_STARK, T_ITEMS, T_STERNE, T_ZAHLEN, T_OFFEN, T_KAMPF, T_BOSS, T_ZIEL, T_AUS, TESTZEILEN };
struct TestBild {
    int zeile = 0;
    std::array<bool, TESTZEILEN> an{}, geht{};
};
struct TestZahlen {
    int sekunden = 0, treffer = 0, blasen = 0, neustarts = 0, kampf = 0, kaempfe = 0, dauer = 0, davor = 0;  // dauer: dieser Kampf, davor: der letzte
    float boss = -1;  // so viel hat er noch, unter 0: keiner da
};
void viewTestmodus(const TestBild& t);
void viewTestZahlen(const TestZahlen& z);
void viewTestZeichen();
extern int viewWackeln;        // 0 aus, 1 wenig, 2 normal
extern int viewZahlen;         // Schadenszahlen: 0 nie, 1 in der Arena, 2 immer
extern bool viewZeichenGross;  // Zeichen über den Helden immer groß
std::string viewLesbar(const std::string& t);  // lässt weg, was die Schrift nicht kann
void viewNeu(float halten);       // „Alles neu anfangen?“ halten: 0 bis 1, so voll ist der Balken
struct SmileyBild {  // „Wie war das?“ nach einem Minispiel oder Boss: Jeder läuft mit seinem Helden in den Kreis, der passt
    int art = 0;  // SA, 0: ein Boss
    std::array<bool, 4> dabei{}, fertig{}, laeuft{};
    std::array<int, 4> wahl{-1, -1, -1, -1};  // 0 lacht, 1 geht so, 2 traurig, -1: steht in keinem
    std::array<int, 4> held{}, waffe{};
    std::array<sim::V2, 4> ort{sim::V2{-3.6f, 3.9f}, {-1.2f, 4.4f}, {1.2f, 4.4f}, {3.6f, 3.9f}}, blick{sim::V2{0, 1}, {0, 1}, {0, 1}, {0, 1}};
    std::array<float, 4> steht{};  // so lange schon im Kreis, ab SM_STEHT zählt es
    float uebrig = 1;              // so viel Zeit ist noch, 1 bis 0
};
constexpr float SM_STEHT = 1.3f, SM_WEIT = 2, SM_Z = 1, SM_ZEIT = 20;
inline sim::V2 smKreis(int k) { return {float(k - 1) * 6.2f, SM_Z}; }
// Ein Bild lang laufen. wahl: 0 bis 2, wenn einer gerade neu in einem Kreis steht, sofort: A gedrückt
void smileyTakt(SmileyBild& b, const std::array<sim::V2, 4>& weg, const std::array<bool, 4>& sofort, float dt);
void viewSmiley(const SmileyBild& b, const Einstellung& e, float zeit);
void viewNurErster(float an);     // Schild „Hier wählt nur der erste Controller“, an: 0 bis 1
void viewFrage(float zeit);       // Glühwürmchen bieten Hilfe an
int tafelNr(const sim::Welt& w);  // „So geht's“ für diesen Kampfplatz: Minispiel, Aufgabe oder Boss, 0: nichts
bool viewTafel(const sim::Welt& w, int nr, float zeit);
void viewPause(const sim::Welt& w, int wohin,  // 0 Karte, 1 Menü, 2 Minispiele und Arena
                bool fehlt, bool musik, float bHalten, float zeit, bool tauschen = false, bool abgeben = false);  // tauschen: A Waffe tauschen steht dabei. abgeben: ZL Computer übernimmt
extern int viewHilfen;               // 0 Kind, 1 Jugendlich, 2 Erwachsen: wie viel erklärt wird
extern bool viewRat;                 // Hinweise im Bosskampf: was gerade zu tun ist
extern int viewAntwort;  // Antwort auf eine Taste, für den Klang: 1 geklappt, 2 nicht
extern bool viewSpringt;             // über jemandem steht gerade „Spring!"
std::string viewRatNun(const sim::Welt& w);  // was der Hinweis gerade sagt, für die Prüfbilder
extern bool viewRuhig;               // eine Tafel liegt darüber: keine große Überschrift dahinter
void viewHilfe(const sim::Welt& w);  // Tasten je Spieler, für Start und Pause
int viewZeichen(sim::DA d);          // Zeichen fürs dritte Ziel
extern int viewDreiecke, viewAufrufe;
// Für den Prüfstand am PC (pruefstand.cpp), im Spiel immer aus
struct TextSpur {
    std::string t;
    Rectangle r{};
    float gr = 0;
    int deckt = 255;  // 0: noch durchsichtig
};
extern std::vector<TextSpur>* viewTextSpur;  // schreibt jeden Text eines Bildes mit
extern int viewOhne;                         // diese Helden fehlen im Bild, je Held ein Bit
extern bool viewMessung;                     // Figuren halten still
extern bool viewNurAnzeige;                  // die Welt gar nicht malen, nur Texte und Anzeige
void viewMaske(int i);                       // nur dieser Held aus dem letzten Bild, ganz weiß und durch alles hindurch
