// Balancing-Auswertung: Computerspieler spielen viele Runden. Geschafft = höchstens 1 Neustart in 12 Minuten.
// Aufruf: balance [Runden] [tabelle|Level|richtungen|paare|gruppen|verbesserungen|punkte]   ohne zweite Angabe alles
#include "../src/sim/sim.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <sstream>
#include <thread>
using namespace sim;
static Werte w;
static LevelPlan plan;
static bool imLevel = false;  // statt der Arena das Level spielen
struct Summe {
    int gut = 0, fertig = 0;
    double neu = 0, zeit = 0, schmerz = 0, stufen = 0, kombis = 0, blasen = 0, befreit = 0;
    std::array<int, 5> art{};                       // Kombis nach Art
    std::array<double, HELDEN> punkte{}, koepfe{};  // eigene Punkte je Heldenart
};
struct Platz {
    int held = -1, wahl = 0;
};
constexpr int WEGE = HELDEN * RICHTUNGEN;
static const char* WN[WEGE] = {"Klinge", "Hammer", "Waechterin", "Feuer",  "Eis",    "Licht",
                               "Scharf", "Netze",  "Bomben",     "Donner", "Herz", "Kraft", "Werfer", "Schelm", "Kegler"};
static Platz variante(int v) { return {v / 3, v % 3}; }

static Summe spiele(int st, float k, int runden, const std::function<std::array<Platz, 4>(int)>& wer, int vb = -1) {
    std::atomic<int> nr{0};
    Summe teil[2];
    auto arbeit = [&](Summe& s) {
        for (int r; (r = nr++) < runden;) {
            auto p = wer(r);
            std::array<int, 4> h;
            int n = 0;
            for (int i = 0; i < 4; i++) h[i] = p[i].held, n += h[i] >= 0;
            Welt x;
            if (imLevel) {
                x.starteLevel(w, plan, Stufe(st), h, 1000 + r * 31);
                // STEINE=1 bis 3: Jeder trägt drei Kraftsteine dieser Stufe, Herz, Kraft und einen dritten, der reihum wechselt
                if (const char* q = std::getenv("STEINE"))
                    for (int i = 0; i < MAX_SPIELER; i++) {
                        std::array<int, KRAFTSTEINE> t{};
                        t[0] = t[1] = t[size_t(2 + (r + i) % 6)] = std::atoi(q);
                        x.steineTragen(i, t);
                    }
                if (getenv("RUCKSACK")) {  // Vergleich: jeder hat einen Herztrank und zwei weitere Items dabei
                    x.taschen = x.computerTaschen = true;
                    for (int i = 0; i < 4; i++) x.itemGeben(i, It::Herztrank);
                    x.itemFuerAlle(), x.itemFuerAlle();
                }
                for (auto& q : x.sp) q.computer = q.aktiv, q.gelernt = plan.nummer != "1-1";  // Richtung aus 1-1
            } else
                x.starte(w, Stufe(st), h, 1000 + r * 31);
            // vb -1: Richtung wie vorgegeben, Verbesserungen aussuchen. -2: gar nichts davon. ab 0: genau diese,
            // dreimal
            for (int i = 0; i < 4; i++) {
                x.sp[i].wahl = p[i].wahl;
                if (vb >= 0) x.sp[i].gelernt = true, x.sp[i].vb[vb] = 2;
                if (vb == int(Vb::Herz)) x.sp[i].maxLeben = x.sp[i].leben += 2 * w.auf.zweiHerzen;
            }
            double weh = 0;
            while (!x.gewonnen && !x.verloren && x.takt < 60 * 720) {
                std::array<Eingabe, 4> e;
                for (int i = 0; i < 4; i++) {
                    e[i] = computerspieler(x, i, k);
                    auto& p = x.sp[i];
                    // Läuft hin und drückt nur A und X, wie beim ersten Versuch. Den Weg dazwischen kennt er
                    if (i == 0 && getenv("AHNUNGSLOS") && (x.wahlZeit || x.kampf >= 0 || !imLevel)) {
                        const bool a = x.wahlZeit ? e[i].angriff : x.takt % 14 < 4;
                        e[i].abwehr = e[i].sprung = e[i].renn = e[i].fix = false, e[i].angriff = a;
                        if (!x.wahlZeit) e[i].spezial = p.energie >= 50 && x.takt % 60 < 4;
                        int z = -1;
                        for (int g = 0; g < MAX_GEGNER; g++)
                            if (x.ge[g].lebt && !steht(x.ge[g].art) && (z < 0 || laenge(x.ge[g].pos - p.pos) < laenge(x.ge[z].pos - p.pos))) z = g;
                        if (z >= 0 && !x.wahlZeit && laenge(x.ge[z].pos - p.pos) > 1.6f) e[i].weg = norm(x.ge[z].pos - p.pos);
                    }
                    if (!x.taschen || !p.aktiv || p.itemPause || x.takt % 20) continue;
                    int nah = 0;  // in der Not: trinken, sonst bei vielen Gegnern ein anderes
                    for (auto& g : x.ge) nah += g.lebt && !steht(g.art) && laenge(g.pos - p.pos) < 5;
                    const bool not_ = p.leben * 3 <= p.maxLeben;
                    int was = -1;
                    if (not_ && p.tasche[0]) was = 0;
                    else if (not_ || nah >= 6 || (x.bossKampf() && p.leben * 2 <= p.maxLeben))
                        for (int n = 1; n < ITEMS; n++)
                            if (p.tasche[n] && was < 0) was = n;
                    if (was >= 0) p.item = was, e[i].item = true;
                }
                if (vb != -1) x.offen = 0;           // vb -2: ganz ohne Auswahl
                x.helfer |= imLevel && x.pech >= 2;  // so weit angeboten, hier immer angenommen
                bool waehlt = x.wahlZeit > 0;
                x.tick(e);
                if (waehlt)  // die erste Wahl ist vorgegeben
                    for (int i = 0; i < 4; i++)
                        if (x.sp[i].vb == std::array<int, 4>{} && x.sp[i].gelernt) x.sp[i].wahl = p[i].wahl;
                for (auto& q : x.ereignisse)
                    if (q.art == EA::Schmerz)
                        weh += q.wert;
                    else if (q.art == EA::Aufstieg)
                        s.stufen++;
                    else if (q.art == EA::Kombi)
                        s.kombis++, s.art[int(q.wert)]++;
                    else if (q.art == EA::Blase)
                        s.blasen++;
                    else if (q.art == EA::Befreit)
                        s.befreit += q.nach.x >= 0;
            }
            if (imLevel && !x.gewonnen && !x.verloren) {  // hängt fest: zeigen, wo
                for (int n = 0; getenv("SPUR") && n < 600; n++) {  // und was sie dort treiben
                    std::array<Eingabe, 4> e;
                    for (int i = 0; i < 4; i++) e[i] = computerspieler(x, i, k);
                    if (n % 20 == 0) {
                        printf("\n   ");
                        for (int i = 0; i < 4; i++) printf(" | %.1f/%.1f z%d w%.1f/%.1f%s", x.sp[i].pos.x, x.sp[i].pos.z, int(x.sp[i].z), e[i].weg.x, e[i].weg.z, e[i].hoch ? "h" : "");
                    }
                    x.tick(e);
                    for (auto& q : x.ereignisse)
                        if (q.art == EA::TeichPlumps) printf(" [plumps %d]", int(q.wert));
                }
                printf("\n  Runde %d hängt: Kampf %d/%d, Weg %d, Tor %d, Gegner %d;", r, x.kampf, x.kampfZahl, x.wegNr,
                       x.torOffen, x.gegnerzahl());
                if (x.spiel.art == SA::Rollen)
                    printf(" Kugel (%.1f %.1f r%.2f v%.1f %.1f weg%d nr%d);", x.roll.pos.x, x.roll.pos.z, x.roll.r,
                           x.roll.v.x, x.roll.v.z, x.roll.weg, x.roll.nr);
                for (auto& q : x.sp)
                    if (q.aktiv) printf(" (%.1f %.1f z%d)", q.pos.x, q.pos.z, int(q.z));
                if (x.spiel.art == SA::Sphinx) {
                    const auto& s = x.sphinx;
                    printf(" Sphinx phase %d t %d offen %d tafel %d wer %d fertig %d runde %d;", s.phase, s.t, s.offen, s.tafel, s.wer, s.fertig, x.spiel.runde);
                    for (size_t k = 0; k < s.ist.size(); k++) printf(" %d/%d r%d", s.ist[k], s.soll[k], s.ruck[k]);
                    for (auto& q : s.dieb)
                        if (q.lebt) printf(" Dieb %d weg %d (%.1f %.1f)", q.saeule, q.weg, q.pos.x, q.pos.z);
                }
                for (auto& q : x.sp)
                    if (q.aktiv) printf(" [t%d fest%d last%d leben%d reg%d y%.1f hopst%d]", q.t, q.fest, q.last, q.leben, x.takt - q.regt, q.y, int(q.halten));
                for (auto& q : x.ge)
                    if (q.lebt && q.art != Art::Haufen)
                        printf(" Gegner %d/%d (%.1f %.1f z%d t%d v%.1f)", int(q.art), int(q.sorte), q.pos.x, q.pos.z, int(q.z), q.t,
                               laenge(q.schub));
                puts("");
            }
            s.fertig += x.gewonnen;
            s.gut += x.gewonnen && x.versuche <= 1;
            s.neu += x.versuche;
            s.zeit += x.takt / 3600.;
            s.schmerz += weh / 2 / n;
            for (int i = 0; i < 4; i++)
                if (x.sp[i].aktiv) s.punkte[h[i]] += x.punkte(i), s.koepfe[h[i]]++;
        }
    };
    std::thread t(arbeit, std::ref(teil[0]));
    arbeit(teil[1]);
    t.join();
    Summe s = teil[0];
    s.gut += teil[1].gut;
    s.fertig += teil[1].fertig;
    s.neu += teil[1].neu;
    s.zeit += teil[1].zeit;
    s.schmerz += teil[1].schmerz;
    s.stufen = (s.stufen + teil[1].stufen) / runden;
    s.kombis = (s.kombis + teil[1].kombis) / runden;
    s.blasen = (s.blasen + teil[1].blasen) / runden;
    s.befreit = (s.befreit + teil[1].befreit) / runden;
    for (int i = 0; i < 5; i++) s.art[i] += teil[1].art[i];
    for (int i = 0; i < HELDEN; i++)
        s.punkte[i] = (s.punkte[i] + teil[1].punkte[i]) / std::max(1., s.koepfe[i] + teil[1].koepfe[i]);
    s.neu /= runden, s.zeit /= runden, s.schmerz /= runden;
    s.gut = s.gut * 100 / runden, s.fertig = s.fertig * 100 / runden;
    return s;
}

int main(int c, char** v) {
    int runden = c > 1 ? atoi(v[1]) : 60;
    auto will = [&](const char* n) { return c < 3 || !strcmp(v[2], n) || (n[1] == '-' && !strcmp(v[2], "level")); };
    std::ifstream f("data/werte.json");
    std::stringstream s;
    s << f.rdbuf();
    w = Werte::lade(s.str());
    const char* sn[] = {"leicht", "mittel", "schwer", "hardcore"};
    const int nur = c > 3 ? atoi(v[3]) : -1;  // nur diese Stufe
    const char* kn[] = {"schwach", "mittel", "stark"};
    float kw[] = {.25f, .55f, .9f};
    bool gut = true;
    for (const char* was :
         {"tabelle", "1-1", "1-2", "1-3", "1-4", "1-5", "2-1", "2-2", "2-3", "2-4", "2-5", "3-1", "3-2", "3-3", "3-4", "3-5", "4-1", "4-2", "4-3", "4-4", "4-5", "5-1", "5-2", "5-3", "5-4", "5-5", "6-1", "6-2", "6-3", "6-4", "6-5", "7-1", "7-2", "7-3", "7-4", "7-5", "8-1", "8-2", "8-3", "8-4", "8-5", "9-1", "9-2", "9-3", "9-4", "9-5"}) {
        if (!will(was)) continue;
        imLevel = strcmp(was, "tabelle");
        if (imLevel) {
            std::string d = std::string("level-") + was + ".json";
            std::ifstream lf("data/" + d);
            std::stringstream ls;
            ls << lf.rdbuf();
            plan = LevelPlan::lade(ls.str(), d);
            if (const char* q = std::getenv("HAERTE")) plan.haerte.fill(float(std::atof(q)));  // zum Ausprobieren
        }
        printf(imLevel ? "\nLevel %s, ohne Erkunden:\n" : "Arena:\n", was);
        printf("%-8s %-8s | %s\n", "Stufe", "Spieler", "geschafft / Neustarts / Minuten bei 1, 2, 3, 4 Spielern");
        for (int st = nur < 0 ? 0 : nur; st < (nur < 0 ? STUFEN : nur + 1); st++)
            for (int k = 0; k < 3; k++) {
                printf("%-8s %-8s |", sn[st], kn[k]);
                for (int n = 1; n <= 4; n++) {
                    if (n == 1 && imLevel && plan.zuZweit()) {  // ab Level 31 ist nie einer allein
                        printf("     zu zweit    ");
                        continue;
                    }
                    auto a = spiele(st, kw[k], runden, [&](int r) {
                        std::array<Platz, 4> p;
                        for (int i = 0; i < n; i++) p[i] = {(r + i) % 3, (r / 3 + i) % 3};
                        return p;
                    });
                    printf("  %3d%% %4.1f %4.1f", a.gut, a.neu, a.zeit);
                    if (st == 0 && k == 2) gut &= a.fertig == 100;  // stark auf leicht muss immer durchkommen
                }
                puts("");
            }
        imLevel = false;
    }
    if (c > 3 && !strcmp(v[2], "helden")) {  // jede Richtung in einem Level: balance <Runden> helden <Level>
        std::string d = std::string("level-") + v[3] + ".json";
        std::ifstream lf("data/" + d);
        std::stringstream ls;
        ls << lf.rdbuf();
        plan = LevelPlan::lade(ls.str(), d);
        imLevel = true;
        const int ab = c > 4 ? atoi(v[4]) : 0, spalte = c > 5 ? atoi(v[5]) : -1;  // ab dieser Richtung, nur diese Spalte
        for (int i = ab; i < WEGE; i++) {
            printf("%-10s", WN[i]);
            struct {
                int st, n;
                float k;
            } T[4] = {{2, 1, .25f}, {2, 2, .25f}, {2, 3, .25f}, {3, 4, .9f}};
            for (auto& t : T) {
                if (spalte >= 0 && &t != T + spalte) continue;
                auto a = spiele(t.st, t.k, runden, [&](int r) {
                    std::array<Platz, 4> p;
                    p[0] = variante(i);
                    for (int q = 1; q < t.n; q++) p[q] = {(i / 3 + q) % HELDEN, (r + q) % 3};  // die anderen Helden
                    return p;
                });
                printf(" %d %.2f", a.gut, a.schmerz);
            }
            puts("");
        }
        return 0;
    }
    if (will("richtungen")) {
        puts("\nRichtungen, Stufe mittel und schwer, mittlerer Spieler: allein | mit Runa Klinge");
        puts("            geschafft / Minuten / verlorene Herzen je Held");
        for (int i = 0; i < WEGE; i++) {
            printf("%-10s |", WN[i]);
            for (int st = 1; st < 3; st++)
                for (int paar = 0; paar < 2; paar++) {
                    auto a = spiele(st, .55f, runden, [&](int) {
                        std::array<Platz, 4> p;
                        p[0] = variante(i);
                        if (paar) p[1] = {0, 0};
                        return p;
                    });
                    printf("  %3d%% %4.1f %5.1f%s", a.gut, a.zeit, a.schmerz, paar ? " |" : "");
                }
            puts("");
        }
    }
    if (will("paare")) {
        puts("\nZweiergruppen, schwer, mittlerer Spieler: geschafft / Kombis je Runde");
        printf("%-11s", "");
        for (int i = 0; i < WEGE; i++) printf(" %-10s", WN[i]);
        puts("");
        for (int i = 0; i < WEGE; i++) {
            printf("%-11s", WN[i]);
            for (int k = 0; k <= i; k++) {
                auto a = spiele(2, .55f, runden, [&](int) {
                    std::array<Platz, 4> p;
                    p[0] = variante(i), p[1] = variante(k);
                    return p;
                });
                printf(" %3d%% %4.1f ", a.gut, a.kombis);
            }
            puts("");
        }
    }
    if (will("gruppen")) {
        puts("\nDreier- und Vierergruppen, schwer, mittlerer Spieler");
        struct G {
            const char* n;
            std::array<int, 4> v;
        };
        const G g[] = {{"Klinge+Feuer+Bomben", {0, 3, 8, -1}},
                       {"Hammer+Eis+Scharf", {1, 4, 6, -1}},
                       {"Waechterin+Licht+Netze", {2, 5, 7, -1}},
                       {"Klinge+Eis+Netze", {0, 4, 7, -1}},
                       {"Hammer+Licht+Scharf", {1, 5, 6, -1}},
                       {"3 Feuer", {3, 3, 3, -1}},
                       {"3 Bomben", {8, 8, 8, -1}},
                       {"3 Klinge", {0, 0, 0, -1}},
                       {"bunt zu viert", {0, 4, 8, 2}},
                       {"4 Licht", {5, 5, 5, 5}}};
        for (auto& q : g) {
            auto a = spiele(2, .55f, runden, [&](int) {
                std::array<Platz, 4> p;
                for (int i = 0; i < 4; i++)
                    if (q.v[i] >= 0) p[i] = variante(q.v[i]);
                return p;
            });
            printf(
                "%-24s %3d%%  %4.1f min  %5.1f Herzen  %4.1f Neustarts  %5.1f Kombis (%d %d %d %d %d)  %4.1f Blasen, "
                "%4.1f befreit\n",
                q.n, a.gut, a.zeit, a.schmerz, a.neu, a.kombis, a.art[0] / runden, a.art[1] / runden, a.art[2] / runden,
                a.art[3] / runden, a.art[4] / runden, a.blasen, a.befreit);
        }
    }
    if (will("verbesserungen")) {
        puts(
            "\nJede Verbesserung zweimal von Anfang an, schwer, mittlerer Spieler, allein und zu zweit mit Runa "
            "Klinge");
        puts("                 geschafft / Neustarts / verlorene Herzen je Held");
        const char* vn[4] = {"Aufladen", "Abwehr", "Team", "Herz"};
        for (int h = 0; h < HELDEN; h++)
            for (int v = -2; v < 4; v++) {
                if (v == -1) continue;
                printf("%-8s %-9s |",
                       h == 0   ? "Runa"
                       : h == 1 ? "Pimm"
                       : h == 2 ? "Finn"
                                : "Tamo",
                       v < 0 ? "ohne" : vn[v]);
                for (int paar = 0; paar < 2; paar++) {
                    auto a = spiele(
                        2, .55f, runden,
                        [&](int r) {
                            std::array<Platz, 4> p;
                            p[0] = {h, r % 3};
                            if (paar) p[1] = {0, 0};
                            return p;
                        },
                        v);
                    printf("  %3d%% %4.1f %5.1f |", a.gut, a.neu, a.schmerz);
                }
                puts("");
            }
    }
    if (will("punkte")) {
        puts("\nEigene Punkte je Held in Dreiergruppen und Zahl der Aufstiege, mittlerer Spieler");
        for (int st = 0; st < 3; st++) {
            auto a = spiele(st, .55f, runden, [&](int r) {
                std::array<Platz, 4> p;
                for (int i = 0; i < 3; i++) p[i] = {i, (r / (i + 1)) % 3};
                return p;
            });
            printf("%-8s Runa %4.0f  Pimm %4.0f  Finn %4.0f   Aufstiege %.1f, Kombis %.1f\n", sn[st], a.punkte[0],
                   a.punkte[1], a.punkte[2], a.stufen, a.kombis);
        }
    }
    return gut ? 0 : 1;
}
