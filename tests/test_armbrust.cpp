// „Die Riesenarmbrust" aus 4-3: drehen, spannen, Reihen umwerfen, Schilde, Fässer, Steinklau, Rollturm, Neustart, Computerspieler.
// Aufruf: test_armbrust [Runden] [Können]. Gibt die Dauer je Stufe und Spielerzahl aus
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static Werte werte;
static LevelPlan plan;
static const std::array<Eingabe, 4> NIX{};
static Welt neu(int n, Stufe st, uint32_t saat = 5, bool los = true) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Armbrust) x.nurSpielen(int(k));
    for (int t = 0; t < 14 * TAKT && (x.kampf < 0 || x.wellenPause > 0 || (los && x.schanze.pause > 0)); t++) x.tick(NIX);
    for (int t = 0; los && t < 2 * TAKT; t++) x.tick(NIX);  // alle stehen
    return x;
}
static int zahl(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static void leer(Welt& x) {  // nur ein ferner Nachzügler, damit der Abschnitt nicht endet
    x.schanze.mann.clear();
    AbMann m;
    m.wann = 1 << 28;
    x.schanze.mann.push_back(m);
}
static void stell(Welt& x, V2 o, bool schild = false, AM art = AM::Knochling) {
    AbMann m;
    m.z = 1, m.o = o, m.art = art, m.schild = schild, m.v = 0;
    x.schanze.mann.push_back(m);
}
// hält A so lange, lässt los und wartet, bis der Bolzen fort ist. Zählt ein Ereignis mit
static int schuss(Welt& x, int i, int haelt, EA a = EA::AbTrifft) {
    std::array<Eingabe, 4> e{};
    int n = 0;
    e[size_t(i)].angriff = true;
    for (int t = 0; t < haelt; t++) x.tick(e), n += zahl(x, a);
    for (int t = 0; t < 70; t++) x.tick(NIX), n += zahl(x, a);
    return n;
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 3;
    const float koennen = c > 2 ? float(atof(v[2])) : .6f;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-4-3.json"), "4-3");
    puts("Drehen und schießen: kurz trifft einen, voll gespannt die ganze Reihe");
    {
        Welt x = neu(1, Stufe::Mittel);
        PRUEFE(x.abLaeuft() && x.spiel.runde == 1, "startet nicht: Runde %d", x.spiel.runde);
        PRUEFE(laenge(x.sp[0].pos - x.abPlatz(0)) < .05f, "steht nicht an der Armbrust");
        std::array<Eingabe, 4> e{};
        e[0].weg = {1, 0};
        for (int t = 0; t < 200; t++) x.tick(e);
        PRUEFE(x.schanze.ziel[0].z > 10 && x.abDreh(0) > .5f, "das Fadenkreuz geht nicht bis an den Rand: %.2f", x.schanze.ziel[0].z);
        e[0].weg = {-1, -1};  // schräg: links hinauf, frei in jede Richtung
        const V2 davor = x.schanze.ziel[0];
        for (int t = 0; t < 30; t++) x.tick(e);
        const V2 ging = x.schanze.ziel[0] - davor;
        PRUEFE(ging.x > 1 && ging.z < -1 && std::fabs(ging.x + ging.z) < .1f, "schräg geht nicht: %.1f %.1f", ging.x, ging.z);
        e[0].weg = {}, e[0].ziel = {0, 1};  // der rechte Stick zielt auch
        for (int t = 0; t < 200; t++) x.tick(e);
        PRUEFE(x.schanze.ziel[0].x < AB_MAUER + 2, "der rechte Stick zielt nicht");
        x.schanze.ziel[0] = {14, 8};
        for (int t = 0; t < 10; t++) x.tick(NIX);
        PRUEFE(x.sp[0].blick.z > .4f && laenge(x.sp[0].pos - x.abPlatz(0)) < .05f, "schaut nicht mit oder läuft weg");
        x.schanze.ziel[0] = {20, 0}, leer(x);
        for (int k = 0; k < 5; k++) stell(x, {14 + k * 1.5f, 0});
        PRUEFE(schuss(x, 0, 6) == 1, "ein kurzer Schuss trifft nicht genau einen");
        PRUEFE(schuss(x, 0, x.abSpann() + 3) == 4, "ein voller Schuss wirft nicht alle vier um");
        PRUEFE(x.schanze.best == 4, "so viele auf einen Streich: %d", x.schanze.best);
        const float vorher = x.abDreh(0);
        e = {}, e[0].hoch = e[0].renn = e[0].abwehr = e[0].spezial = e[0].sprung = true;
        for (int t = 0; t < 60; t++) x.tick(t % 20 < 10 ? e : NIX);
        PRUEFE(laenge(x.sp[0].pos - x.abPlatz(0)) < .05f && x.sp[0].z == SZ::Frei && x.abDreh(0) == vorher, "andere Tasten stören");
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {  // Tippen, was das Zeug hält: ab Mittel ruht die Armbrust länger. Zu früh getippt zählt danach
        Welt x = neu(1, st);
        leer(x);
        int n = 0;
        std::array<Eingabe, 4> e{};
        for (int t = 0; t < 180; t++) e[0].angriff = t % 6 < 3, x.tick(e), n += zahl(x, EA::AbSchuss);
        PRUEFE(st == Stufe::Leicht ? n > 11 : n > 6 && n < 11, "Stufe %d: %d Schüsse in drei Sekunden", int(st), n);
        for (int t = 0; t < 60; t++) x.tick(NIX);
        n = 0;
        for (int t = 0; t < 50; t++) e[0].angriff = t < 3 || (t >= 9 && t < 12), x.tick(e), n += zahl(x, EA::AbSchuss);
        PRUEFE(n == 2, "Stufe %d: der zweite Druck ging verloren, %d Schüsse", int(st), n);
    }
    puts("Schilde, Fässer. Der Bolzen fliegt genau dorthin, wo das Fadenkreuz steht, und ist auf den leichten Stufen etwas dicker");
    {
        Welt x = neu(1, Stufe::Mittel);
        leer(x), x.schanze.ziel[0] = {20, 0};
        stell(x, {16, 0}, true), stell(x, {17.5f, 0});
        PRUEFE(schuss(x, 0, 6, EA::AbKlonk) == 1 && x.schanze.mann[1].z == 1, "ein kurzer Schuss prallt nicht am Schild ab");
        PRUEFE(schuss(x, 0, x.abSpann() + 2) == 2, "ein voller Schuss räumt den Schild nicht weg");
        leer(x);
        stell(x, {16, 0}, false, AM::Fass);
        for (float z : {-2.f, 2.f}) stell(x, {16, z}, true), stell(x, {18, z * .8f});
        PRUEFE(schuss(x, 0, 6, EA::AbFass) == 1, "das Fass knallt nicht");
        PRUEFE(std::all_of(x.schanze.mann.begin() + 1, x.schanze.mann.end(), [](auto& m) { return m.z == 2; }), "das Fass wirft nicht alle ringsum um");
        leer(x), stell(x, {22, .9f}), x.schanze.ziel[0] = {20, 0};
        PRUEFE(schuss(x, 0, 6) == 1, "knapp daneben zählt auf Mittel nicht");
        for (float z : {-9.f, -4.3f, 2.7f, 8.8f}) {  // überall, nicht nur in festen Richtungen
            leer(x), stell(x, {15, z}), x.schanze.ziel[0] = {15, z};
            PRUEFE(schuss(x, 0, 6) == 1, "trifft bei %.1f nicht", z);
        }
        x.schanze.ziel[0] = {15, 5}, leer(x), stell(x, {15, 7.2f});
        PRUEFE(schuss(x, 0, 6) == 0 && x.abDreh(0) == arctan2(5 - (x.abPlatz(0) - x.abOrt({})).z, 15 - (x.abPlatz(0) - x.abOrt({})).x), "das Kreuz springt zum Gegner");
        Welt y = neu(1, Stufe::Hardcore);
        leer(y), y.schanze.ziel[0] = {20, 0}, stell(y, {22, 1.4f});
        PRUEFE(schuss(y, 0, 6) == 0, "auf Hardcore hilft jemand beim Zielen");
    }
    puts("Steinklau: Wer ihn trifft, bekommt den Stein wieder. Alle weg heißt noch einmal");
    {
        Welt x = neu(1, Stufe::Mittel);
        leer(x), x.schanze.ziel[0] = {20, 0};
        stell(x, {AB_MAUER + 1.5f, 0});
        x.schanze.mann[1].v = .04f;
        const int voll = x.schanze.stein;
        for (int t = 0; t < 80 && x.schanze.stein == voll; t++) x.tick(NIX);
        PRUEFE(x.schanze.stein == voll - 1 && x.schanze.mann[1].z == 4, "klaut keinen Stein");
        for (int t = 0; t < 100; t++) x.tick(NIX);
        PRUEFE(schuss(x, 0, 6, EA::AbHeim) == 1 && x.schanze.stein == voll, "der Stein kommt nicht zurück: %d", x.schanze.stein);
        x.schanze.stein = 1, leer(x), stell(x, {AB_MAUER + 1.1f, 0}), x.schanze.mann[1].v = .04f;
        bool neustart = false;
        for (int t = 0; t < 90; t++) x.tick(NIX), neustart |= zahl(x, EA::Neustart) > 0;
        PRUEFE(neustart, "kein neuer Versuch ohne Steine");
        for (int t = 0; t < 8 * TAKT && (x.wellenPause > 0 || !x.schanze.da || x.schanze.pause > 0); t++) x.tick(NIX);
        PRUEFE(x.schanze.stein > voll, "beim zweiten Mal gibt es nicht mehr Steine: %d", x.schanze.stein);
        Welt y = neu(1, Stufe::Leicht);
        y.schanze.stein = 1, leer(y), stell(y, {AB_MAUER + 1.1f, 0}), y.schanze.mann[1].v = .04f, neustart = false;
        for (int t = 0; t < 90; t++) y.tick(NIX), neustart |= zahl(y, EA::Neustart) > 0;
        PRUEFE(!neustart && y.schanze.stein == 1, "auf Leicht hält der letzte Stein nicht");
    }
    puts("Rollturm: ein Schloss je Held, sie schnappen wieder zu, zweimal alle auf und er fällt");
    for (int n = 1; n <= 4; n++) {
        Welt x = neu(n, Stufe::Mittel);
        x.haltepunkt = 2, x.schanze.pause = 1, x.tick(NIX);
        PRUEFE(x.spiel.runde == 3 && x.schanze.turm.da && x.abSchloesser() == std::max(2, n), "%d: kein Rollturm mit Schlössern", n);
        leer(x), x.schanze.turm.x = 20;
        for (int et = 2; et > 0; et--) {
            for (int k = 0; k < x.abSchloesser(); k++) {
                const int i = k % n;
                x.schanze.ziel[size_t(i)] = x.abSchloss(k);
                if (k == 0 && et == 2) PRUEFE(schuss(x, i, 6, EA::AbSchloss) == 0, "%d: ein kurzer Schuss öffnet ein Schloss", n);
                PRUEFE(schuss(x, i, x.abSpann() + 2, EA::AbSchloss) == 1, "%d: Schloss %d geht nicht auf", n, k);
            }
            PRUEFE(x.schanze.turm.etagen == et - 1, "%d: Stockwerk %d fällt nicht", n, et);
        }
        PRUEFE(x.schanze.turm.faellt > 0, "%d: der Turm steht noch", n);
        for (int t = 0; t < 10 * TAKT && x.spiel.art == SA::Armbrust; t++) x.tick(NIX);
        PRUEFE(x.spiel.art != SA::Armbrust, "%d: das Spiel endet nicht", n);
    }
    {
        Welt x = neu(2, Stufe::Mittel);
        x.haltepunkt = 2, x.schanze.pause = 1, x.tick(NIX);
        leer(x), x.schanze.turm.x = 26, x.schanze.turm.schloss[0] = 30;
        int zu = 0;
        for (int t = 0; t < 40; t++) x.tick(NIX), zu += zahl(x, EA::AbZu);
        PRUEFE(zu == 1, "das Schloss schnappt nicht zu");
        const int voll = x.schanze.stein;
        x.schanze.turm.x = AB_MAUER + 2.7f;
        for (int t = 0; t < 60; t++) x.tick(NIX);
        PRUEFE(x.schanze.stein == voll - 3 && x.schanze.turm.x > AB_MAUER + 6, "rammt nicht oder rollt nicht zurück: %d, %.1f", x.schanze.stein, x.schanze.turm.x);
    }
    {  // Ist der Turm gefallen, geben alle auf, und es gibt keinen Neustart mehr
        Welt x = neu(2, Stufe::Mittel);
        x.haltepunkt = 2, x.schanze.pause = 1, x.tick(NIX);
        leer(x), stell(x, {9, -3}), stell(x, {12, 4}), x.schanze.turm.x = 20, x.schanze.turm.faellt = 1;
        for (int t = 0; t < 3; t++) x.tick(NIX);
        PRUEFE(std::none_of(x.schanze.mann.begin(), x.schanze.mann.end(), [](auto& m) { return m.z == 1 || m.z == 3 || m.z == 4; }), "nach dem Turm laufen noch welche");
    }
    {  // der Schild bricht beim dritten kurzen Treffer
        Welt x = neu(1, Stufe::Mittel);
        leer(x), stell(x, x.abPlatz(0) - x.abOrt({}) + V2{8, 0}, true);
        x.schanze.ziel[0] = {20, 0};
        for (int k = 0; k < 3; k++) PRUEFE(schuss(x, 0, 6) == 0, "kurzer Schuss %d geht durch den Schild", k);
        PRUEFE(schuss(x, 0, 6) == 1, "der Schild bricht nie");
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {  // ein Kind, das immer nur kurz tippt, kommt trotzdem irgendwann durch
        Welt x = neu(1, st, 5, false);
        int t = 0;
        for (; t < 900 * TAKT && x.spiel.art == SA::Armbrust; t++) {
            std::array<Eingabe, 4> e{};
            e[0] = computerspieler(x, 0, .6f), e[0].angriff = t % 24 < 7;
            x.tick(e);
        }
        printf("nur kurz getippt, Stufe %d: %d s\n", int(st), t / TAKT);
        PRUEFE(x.spiel.art != SA::Armbrust, "Stufe %d: nur Tippen endet nie, Runde %d", int(st), x.spiel.runde);
    }
    puts("Computerspieler: Dauer in Sekunden, Neustarts, Steine am Ende, größter Streich");
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            float dauer = 0, neuS = 0, stein = 0, geklaut = 0;
            int best = 0, geschafft = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(n, Stufe(st), uint32_t(77 + r * 13), false);
                for (auto& p : x.sp) p.computer = p.aktiv;
                int t = 0;
                for (; t < 400 * TAKT && x.spiel.art == SA::Armbrust && !x.verloren; t++) {
                    std::array<Eingabe, 4> e{};
                    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, koennen);
                    x.tick(e);
                    for (int i = 0; i < 4; i++) PRUEFE(!x.sp[size_t(i)].aktiv || (std::isfinite(x.sp[size_t(i)].pos.x) && x.sp[size_t(i)].z != SZ::Blase), "Held %d kaputt", i);
                    neuS += float(zahl(x, EA::Neustart)), geklaut += float(zahl(x, EA::AbStein));
                }
                geschafft += x.spiel.art != SA::Armbrust && !x.verloren;
                PRUEFE(t < 400 * TAKT, "Stufe %d, %d Spieler: hängt in Runde %d", st, n, x.spiel.runde);
                dauer += float(t) / TAKT / runden, stein += float(x.schanze.stein) / runden, best = std::max(best, x.schanze.best);
            }
            printf("  Stufe %d, %d Spieler: %d/%d geschafft, %4.0f s, %.1f neu, %4.1f geklaut, %4.1f Steine, bester Streich %d\n", st, n, geschafft, runden, dauer, neuS / runden, geklaut / runden, stein, best);
            if (st < 2) PRUEFE(geschafft == runden && dauer < 200, "Stufe %d, %d Spieler: %d von %d geschafft, %.0f s", st, n, geschafft, runden, dauer);
        }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
