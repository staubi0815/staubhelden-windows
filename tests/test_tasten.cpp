// Geht ein Tastendruck verloren? Jede Taste, in jedem Zustand, zu jedem Augenblick nur ganz kurz angetippt
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static int fehler = 0, anzahl = 0;
static char zeile[200];
static std::vector<std::string> schlimm;  // erst nach der Tabelle zeigen
#define PRUEFE(b, ...) \
    (anzahl++,         \
     (b) ? 0 : (fehler++, snprintf(zeile, sizeof zeile, "  FEHLER: " __VA_ARGS__), schlimm.push_back(zeile), 0))
static std::string lies(const char* p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main() {
    const Werte w = Werte::lade(lies("data/werte.json"));
    const char* HN[] = {"Runa", "Pimm", "Finn", "Tamo", "Klapper"};
    const char* TN[] = {"A", "ZL", "X", "Y", "R", "B"};
    struct Fall {
        const char* name;
        int taste;  // damit beginnt der Zustand, -1: getroffen
        int lang;
    };
    const Fall FALL[] = {
        {"Schlag", 0, 30}, {"Rolle", 4, 24}, {"Abwehr", 1, 26}, {"Spezial", 2, 60}, {"getroffen", -1, 15}, {"Sprung", 5, 34}};
    auto druck = [](Eingabe& e, int t, bool an) {
        (t == 0 ? e.angriff : t == 1 ? e.abwehr : t == 2 ? e.spezial : t == 3 ? e.sprung : t == 4 ? e.renn : e.hoch) = an;
    };
    // Klapper ist beim Kegeln nur ein Kopf und kann nichts anderes. Sonst: Nur Schlag und Abwehr mitten in der Spezialattacke dürfen verfallen: Sonst käme der Schlag erst viel später
    puts("Verzögerung in Takten (60 je Sekunde): Mittel und schlechtester Fall je Held, Zustand und Taste");
    for (int h = 0; h < HELDEN; h++)
        for (auto& f : FALL) {
            printf("%-5s %-9s", HN[h], f.name);
            for (int taste = 0; taste < 6; taste++) {
                if (taste == f.taste && taste > 0) {
                    printf(" | %-2s   --    ", TN[taste]);
                    continue;
                }
                int summe = 0, schlecht = 0, weg = 0, zahl = 0;
                for (int ab = 1; ab < f.lang; ab++) {
                    Welt x;
                    x.starte(w, Stufe::Leicht, {h, -1, -1, -1}, 5);
                    auto& p = x.sp[0];
                    x.wellenPause = 9999;
                    E4 nix{}, e{};
                    for (int t = 0; t < 5; t++) x.tick(nix);
                    p.energie = 100, p.sprungPause = p.abwehrPause = 0;
                    if (f.taste >= 0)
                        druck(e[0], f.taste, true), x.tick(e), x.tick(e), x.tick(nix);
                    else
                        p.z = SZ::Getroffen, p.t = 0;
                    p.energie = 100;
                    for (int t = 0; t < ab; t++) x.tick(nix);
                    p.sprungPause = p.abwehrPause = 0;
                    if (p.z == SZ::Frei) continue;  // der Zustand war schon vorbei
                    const V2 wo = p.pos;
                    E4 d{};
                    druck(d[0], taste, true);
                    int geht = -1;
                    for (int t = 0; t < 60 && geht < 0; t++) {
                        x.tick(taste == 1 && h == 0 ? d : t < 3 ? d : nix);  // den Schild hält man
                        const SZ will = taste == 0   ? SZ::Angriff
                                        : taste == 2 ? h == 4 ? SZ::Kegeln : SZ::Spezial
                                        : taste == 5 ? SZ::Luft
                                        : taste > 2  ? SZ::Rolle
                                        : h == 0     ? SZ::Schild
                                        : h == 1     ? SZ::Kuppel
                                        : h == 2     ? SZ::Wurf
                                        : h == 3     ? SZ::Setzen
                                                     : SZ::Haufen;
                        if (p.z == will && p.t <= 1 && (taste != f.taste || t > 0)) geht = t;
                        if ((taste == 3 || taste == 4) && p.saust > 0) geht = t;  // und Rennen ist dort der Luftsprint
                        if (taste == 0 && (p.schlag || p.hagel > 0)) geht = t;  // in der Luft heißt A Sprungschlag, bei Finn Pfeilregen
                        if (taste > 2 && taste < 5 && h == 1 && laenge(p.pos - wo) > 3) geht = t;  // Pimm springt sofort
                    }
                    zahl++;
                    if (geht < 0)
                        weg++;
                    else
                        summe += geht, schlecht = std::max(schlecht, geht);
                }
                printf(" | %-2s %4.1f %2d %s", TN[taste], zahl - weg ? float(summe) / (zahl - weg) : 0.f, schlecht,
                       weg ? ("-" + std::to_string(100 * weg / zahl) + "%").c_str() : "   ");
                PRUEFE((weg == 0 || (f.taste == 2 && (taste < 2 || h == 4))) && schlecht <= (f.taste == 2 ? 50 : 25),
                       "%s, %s: %s kommt %d von %d Mal nicht an, längstens %d Takte", HN[h], f.name, TN[taste], weg,
                       zahl, schlecht);
            }
            puts("");
        }
    for (auto& q : schlimm) puts(q.c_str());
    printf("Tasten: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
