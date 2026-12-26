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
    bool operator==(const Level&) const = default;
};
constexpr int KLEIDER = 4;  // Kostüme je Held, 0 ist immer das normale
constexpr int TASCHE = 6;   // so viele verschiedene Items
constexpr int NOTEN_FUER_STERNE = 6;
struct Platz {
    int held = 0;
    std::array<int, 5> wahl{-1, -1, -1, -1, -1};  // je Held die gelernte Richtung, -1 = noch keine
    bool engel = false;                       // Schutzengel
    std::array<int, 5> kleid{};               // je Held das Kostüm
    std::array<int, TASCHE> tasche{1};        // Rucksack: so viele von jedem Item, seit 0.33
    int item = 0;                             // das gewählte
    bool operator==(const Platz&) const = default;
};
struct Wunsch {  // Optionen, seit 0.36.3
    int musik = 10, klang = 10;  // Lautstärke 0 bis 10
    int wackeln = 2;             // Bildwackeln: 0 aus, 1 wenig, 2 normal
    int ruettel = 2;             // Vibration: 0 aus, 1 schwach, 2 normal. Seit 0.36.5
    bool zeichen = false;        // Zeichen über den Helden immer groß
    bool tafeln = true;          // Erklärungen von selbst zeigen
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
    int arena(int schwer) const;                   // so viele Wellen der Arena sind auf dieser Stufe geschafft, nach dem Durchspielen auch über 30
    bool arenaMerke(int schwer, int wellen);
    int arenaWeiter(int schwer) const;             // angefangener Lauf: geschaffte Karten * 10 + übrige Versuche, 0: keiner
    bool arenaHalt(int schwer, int wert);          // merkt ihn sich, 0 löscht ihn
    int noten() const;
    bool geschafft(const std::string& nummer) const;
    bool kleidFrei(int k) const;  // 1 Wiese, 2 Flüsterwald, 3 Notenblätter, 4 irgendein Level auf Hardcore
    int kleider() const;          // so viele hängen im Schrank, das normale zählt nicht
    bool frei(int held) const;    // Runa, Pimm und Finn immer, Tamo nach dem alten Baumriesen, Klapper nach dem Knochenritter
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
