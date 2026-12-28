// Spielstand: was die Gruppe geschafft hat und wer zuletzt wie gespielt hat. Kennt weder Bild noch Konsole.
#pragma once
#include <array>
#include <map>
#include <optional>
#include <string>
namespace stand {
struct Level {
    bool geschafft = false;
    std::array<bool, 3> ziele{};  // einmal erreicht bleibt erreicht, auch über mehrere Versuche
    int stufe = -1;               // schwerste geschaffte Stufe, -1 = keine
    std::array<int, 4> je{};      // je Stufe, was dort erreicht wurde: 1 geschafft, 2 Notenblatt, 4 Aufgabe. Seit 0.64
    int auf(int schwer) const;    // für „Erfolge": was schwerer geschafft ist, zählt auch für alles Leichtere
    bool operator==(const Level&) const = default;
};
constexpr int KLEIDER = 10;  // Kostüme je Held, 0 ist immer das normale. Ab 5 die besonderen für eine volle Stufe, seit 0.64.1
constexpr int KLEID_LEVEL = 30, KLEID_STERNE = 75, KLEID_WELLEN = 31;  // so viele Level je Stufe, Sterne aus Minispielen, Wellen am Stück
constexpr int TASCHE = 6;   // so viele verschiedene Items
constexpr int MIT = 2;      // so viele Sorten nimmt jeder mit, der Rest bleibt in der Truhe der Rüstkammer. Seit 0.69
constexpr int NOTEN_FUER_STERNE = 6;
constexpr int STEINE = 8, STEIN_STUFEN = 3, PLAETZE = 3;  // Kraftsteine, seit 0.51. Reihenfolge wie sim::KS
constexpr int STEIN_PREIS[STEIN_STUFEN] = {40, 90, 180};
constexpr int TOR_STERNE[3] = {65, 80, 100}, TOR_LEVEL[3] = {30, 5, 5};  // Sterntore vor Welt 7, 8 und 9: so viele Sterne, oder so viele Level auf Schwer
constexpr int GOLDTEILE = 5;  // goldene Rüstung: eines je Wolke, W-1 bis W-5. Seit 0.71
constexpr int TORE_DA = 3;  // so viele Sterntore stehen schon auf der Karte
struct Tor {  // wie weit die Gruppe vor einem Sterntor ist
    int sterne = 0, schwer = 0;   // gesammelt, auf Schwer geschafft
    std::string fehlt;            // im ersten Level, in dem noch ein Stern zu holen ist
    bool offen = false;
};
struct Platz {
    int held = 0;
    std::array<int, 5> wahl{-1, -1, -1, -1, -1};  // je Held die gelernte Richtung, -1 = noch keine
    bool engel = false;                       // Schutzengel
    std::array<int, 5> kleid{};               // je Held das Kostüm
    std::array<int, TASCHE> tasche{1};        // Rucksack: so viele von jedem Item, seit 0.33
    int item = 0;                             // das gewählte
    std::array<int, MIT> mit{0, -1};          // diese Sorten hat er dabei, -1: der Platz ist frei
    bool operator==(const Platz&) const = default;
};
struct Wunsch {  // Optionen, seit 0.36.3
    int musik = 10, klang = 10;  // Lautstärke 0 bis 10
    int wackeln = 2;             // Bildwackeln: 0 aus, 1 wenig, 2 normal
    int ruettel = 2;             // Vibration: 0 aus, 1 schwach, 2 normal. Seit 0.36.5
    bool zeichen = false;        // Zeichen über den Helden immer groß
    int hilfen = 0;              // 0 Kind: alles erklären, 1 Jugendlich, 2 Erwachsen: nichts. Seit 0.87.0, vorher nur tafeln an oder aus
    int zahlen = 1;              // Schadenszahlen: 0 nie, 1 in der Arena, 2 immer. Seit 0.67.0
    bool aufnahme = true;        // Tastendrücke mitschreiben, siehe aufnahme.h
    bool operator==(const Wunsch&) const = default;
};
struct Stand {
    int zaehler = 0;  // wächst mit jedem Speichern, der größere ist der neuere
    std::map<std::string, Level> level;
    std::array<Platz, 4> platz;
    int stufe = 1;
    bool musik = true;
    std::string zuletzt;  // Level, bei dem die Karte beginnt
    Wunsch wunsch;
    int gesehen = 0;      // so viele Kostüme hingen schon im Schrank, als zuletzt jemand davorstand
    std::map<std::string, std::array<int, 4>> best;  // Minispiele: Bestzeit in Takten je Stufe, 0 = noch keine. Seit 0.34
    bool rekord(const std::string& spiel, int schwer, int takte);  // merkt sie sich, ja: eine neue Bestzeit
    bool punkte(const std::string& spiel, int schwer, int wert);     // Minispiele, bei denen das Größere zählt, eigener Eintrag „…_p"
    bool sterneMerke(const std::string& spiel, int schwer, int n);   // „…_s"
    int wert(const std::string& eintrag, int schwer) const;         // 0: noch keiner
    int wertAuf(const std::string& eintrag, int schwer) const;      // der größte auf dieser oder einer schwereren Stufe
    std::array<bool, 3> tor{};             // Sterntor offen: vor Welt 7, vor Welt 8. Einmal offen bleibt offen
    int diamanten = 0;                     // gemeinsame Kasse
    std::array<int, STEINE> steine{};      // gekaufte Stufe je Kraftstein, gilt für alle Helden
    std::array<std::array<int, PLAETZE>, 5> traegt{{{-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}, {-1, -1, -1}}};  // je Held die Steine in seinen Plätzen, -1: leer
    std::array<int, 5> goldAus{};          // je Held die goldenen Teile, die er gerade nicht trägt, ein Bit je Teil
    bool goldDa(int teil) const;           // gewonnen, gehört dann allen Helden
    int goldTraegt(int held) const;        // ein Bit je Teil
    bool alleWaffen = false;               // Spielstand von vor der Rüstkammer: Da durfte jeder schon alle drei
    int waffen(int held) const;            // so viele Waffen hängen für diesen Helden am Ständer: eine, nach Welt 1 zwei, nach Welt 2 alle
    int waffe(int platz) const;            // die gewählte Waffe des Helden auf diesem Platz, -1: noch keine gelernt
    bool packe(int platz, int item);       // Rüstkammer: hinein oder wieder heraus. Ist der Rucksack voll, geht das Ältere heraus. Ja: ist jetzt dabei
    bool ladenGesehen = false;             // Fips hat schon erklärt, wie es geht
    Tor torStand(int nr) const;
    bool torPruefen();                     // ja: gerade ist eines aufgegangen
    int plaetze() const;                   // so viele Plätze hat jeder Held
    int preis(int stein) const;            // für die nächste Stufe, 0: schon ganz ausgebaut
    bool kaufe(int stein);
    bool stecke(int held, int platz, int stein);  // steckt der Stein schon woanders, tauschen die beiden. -1 leert den Platz
    int anlegen(int held, int stein);      // im Laden: hinein, oder wieder heraus. Ist alles voll, geht der älteste heraus. 0: ging nicht, 1: trägt ihn, 2: abgelegt
    std::array<int, STEINE> stufen(int held) const;  // was dieser Held gerade trägt
    int arena(int schwer) const;                   // so viele Wellen der Arena sind auf dieser Stufe geschafft, nach dem Durchspielen auch über 30
    bool arenaMerke(int schwer, int wellen);
    int arenaWeiter(int schwer) const;             // angefangener Lauf: geschaffte Karten * 10 + übrige Versuche, 0: keiner
    bool arenaHalt(int schwer, int wert);          // merkt ihn sich, 0 löscht ihn
    static int wegNummer(int held, int davor) { return held + 5 * davor; }  // davor: So viele Plätze weiter vorn spielen denselben Helden. Jeder behält seine eigenen Wege
    static bool neueKarte(int alt, int neu) { return neu / 10 != alt / 10; }  // nur dann gelten auch die Wege neu: Wer mitten auf einer Karte verliert, fängt an ihrem Anfang wieder an
    std::array<int, 3> arenaPfad(int schwer, int held) const;                // dazu die drei Wege dieses Helden: Angriff, Spezial, Schutz
    void arenaPfad(int schwer, int held, const std::array<int, 3>& stufen);
    int noten() const;
    bool geschafft(const std::string& nummer) const;
    struct Weg {
        int hat = 0, soll = 1;
    };
    Weg kleidWeg(int k) const;    // 1 Wiese, 2 Flüsterwald, 3 Notenblätter, 4 irgendein Level auf Hardcore, 5 bis 8 Welt 1 bis 6 auf Leicht bis Hardcore, 9 Minispiele, 10 Arena
    bool kleidFrei(int k) const;
    bool alleKleider = false;     // Stand zum Testen: alle hängen im Schrank. Wird nicht gespeichert
    int kleider() const;          // so viele hängen im Schrank, das normale zählt nicht
    int gelernt() const;          // so viel haben alle Helden schon gelernt, folgt aus den geschafften Leveln
    bool frei(int held) const;    // Runa, Pimm und Finn immer, Tamo nach dem alten Baumriesen, Klapper nach dem Knochenritter
    void allesOffen(const std::string& nummer);  // Testspielstand: dieses Level gilt als geschafft, bis Welt 6 mit allen Sternen
    void merke(const std::string& nummer, const std::array<bool, 3>& ziele, int schwer);
};
std::string alsText(const Stand& s);                 // mit Prüfsumme in der ersten Zeile
std::optional<Stand> ausText(const std::string& t);  // nichts, wenn beschädigt oder aus einer neueren Fassung
// Zwei Dateien im Wechsel: Geht beim Schreiben der Strom weg, ist die andere noch heil.
class Ablage {
public:
    explicit Ablage(std::string ordner) : ordner(std::move(ordner)) {}
    Stand lade();            // der neueste heile Stand, sonst ein leerer
    bool sichere(Stand& s);  // schreibt, liest zurück und vergleicht
    // Von vorn: Der alte Stand bleibt als spielstand-alt.txt liegen
    bool neuAnfangen(Stand& s);
    std::string hinweis;     // was beim Laden auffiel, fürs Protokoll

private:
    std::string datei(int n) const { return ordner + (n ? "spielstand-b.txt" : "spielstand-a.txt"); }
    std::string ordner;
    int naechste = 0;
};
}  // namespace stand
