// Kraft-Sprint: A voll laden, halten und R drücken
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b)                                                            \
    do {                                                                     \
        anzahl++;                                                            \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d  %s\n", __LINE__, #b); \
    } while (0)
static Werte w;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
// Leere Arena, die Welle kommt nie
static Welt neu(std::array<int, 4> h = {0, -1, -1, -1}, Stufe st = Stufe::Mittel) {
    Welt x;
    x.starte(w, st, h, 7);
    x.warteschlange.clear();
    x.wellenPause = 1 << 28;
    for (auto& p : x.sp) p.leben = p.maxLeben = 200;
    return x;
}
static int setze(Welt& x, Art a, V2 p) {
    int i = x.erzeuge(a, p);
    for (auto& g : x.ge)
        if (g.lebt && g.z == GZ::Entsteht) g.z = GZ::Laeuft, g.t = 0;
    return i;
}
struct Zaehler {
    int e[1024] = {};
    int operator[](EA a) const { return e[int(a)]; }
};
template <class F>
static Zaehler lauf(Welt& x, int takte, F ein) {
    Zaehler z;
    for (int t = 0; t < takte; t++) {
        std::array<Eingabe, 4> e{};
        ein(t, e);
        x.tick(e);
        for (auto& q : x.ereignisse) z.e[int(q.art)]++;
    }
    return z;
}
static Zaehler ruhig(Welt& x, int takte) {
    return lauf(x, takte, [](int, auto&) {});
}
static void stelle(Welt& x, int i, V2 p, V2 blick) { x.sp[i].pos = p, x.sp[i].blick = norm(blick); }
static void lerne(Welt& x, int i, int wahl) { x.sp[i].gelernt = true, x.sp[i].wahl = wahl; }
// lädt in Ruhe voll auf und drückt dann R
static void lade(Welt& x, int i) {
    lauf(x, x.ladezeit(i) + 30, [&](int, auto& e) { e[i].angriff = true; });
}
static Zaehler los(Welt& x, int i, V2 weg = {1, 0}, int takte = 70) {
    return lauf(x, takte, [&](int t, auto& e) { e[i].angriff = t < 2, e[i].renn = t == 0, e[i].weg = weg; });
}
int main() {
    std::string s = lies("data/werte.json");
    w = Werte::lade(s);
    const char* NAME[] = {"Runa", "Pimm", "Finn", "Tamo", "Klapper"};
    for (int h = 0; h < HELDEN; h++) {
        {  // weit, unverwundbar, danach ist die Ladung weg
            Welt x = neu({h, -1, -1, -1});
            stelle(x, 0, {-5, 0}, {1, 0});
            lade(x, 0);
            PRUEFE(x.sp[0].ladung >= x.ladezeit(0) && x.darfKraftlauf(0));
            const float ab = x.sp[0].pos.x;
            bool heil = true;
            int unterwegs = 0;
            float weit = 0;
            const int voll = x.sp[0].leben;
            lauf(x, 90, [&](int t, auto& e) {
                e[0].angriff = t < 2, e[0].renn = t == 0, e[0].weg = t < 70 && (t < 2 || x.sp[0].kraftlauf) ? V2{1, 0} : V2{};
                unterwegs += x.sp[0].kraftlauf > 0, heil &= !x.sp[0].kraftlauf || x.sp[0].schutz > 0;
                weit = std::max(weit, x.sp[0].pos.x - ab);
            });
            printf("%s: %.1f m weit, %d Takte\n", NAME[h], double(weit), unterwegs);
            PRUEFE(weit > 6.5f && weit < 11 && unterwegs > 8 && heil && x.sp[0].leben == voll);
            PRUEFE(x.sp[0].kraftlauf == 0 && x.sp[0].z == SZ::Frei && x.sp[0].ladung == 0 && x.sp[0].graebt == 0);
        }
        {  // ohne Ladung bleibt es die normale Rolle
            Welt x = neu({h, -1, -1, -1});
            stelle(x, 0, {-5, 0}, {1, 0});
            auto z = los(x, 0);
            PRUEFE(z[EA::KraftLauf] == 0);
        }
        {  // trifft jeden im Weg, aber keinen stärker als die aufgeladene Attacke an einem einzelnen
            Welt x = neu({h, -1, -1, -1}), y = x;
            for (Welt* q : {&x, &y}) stelle(*q, 0, {-5, 0}, {1, 0}), lade(*q, 0);
            int a[3], summe = 0;
            for (int k = 0; k < 3; k++) {
                const float seit = h == 2 ? (k % 2 ? 1.6f : -1.6f) : 0;
                a[k] = setze(x, Art::Knochling, {-2.5f + 2 * float(k), seit}), x.ge[size_t(a[k])].leben = x.ge[size_t(a[k])].maxLeben = 99;
            }
            lauf(x, 80, [&](int t, auto& e) {
                e[0].angriff = t < 2, e[0].renn = t == 0, e[0].weg = t < 2 || x.sp[0].kraftlauf ? V2{1, 0} : V2{};
                for (int k : a) x.ge[size_t(k)].t = 0;
            });
            for (int k : a) {
                const int weg = 99 - x.ge[size_t(k)].leben;
                summe += weg;
                if (weg < 1 || weg > 13) printf("  %s trifft Gegner mit %d\n", NAME[h], weg);
                PRUEFE(weg >= 1 && weg <= 13);
            }
            printf("%s: Schaden an drei Gegnern im Weg %d\n", NAME[h], summe);
        }
        {  // an der Wand ist früh Schluss, und er bleibt im Feld
            Welt x = neu({h, -1, -1, -1});
            stelle(x, 0, {FELD_X - 1.2f, 0}, {1, 0}), lade(x, 0), los(x, 0);
            PRUEFE(x.sp[0].z == SZ::Frei && std::fabs(x.sp[0].pos.x) <= FELD_X);
        }
    }
    {  // Tamo: am Ende steht der Pfahl
        Welt x = neu({3, -1, -1, -1});
        stelle(x, 0, {-5, 0}, {1, 0}), lade(x, 0);
        const auto z = los(x, 0);
        int steht_ = 0;
        for (auto& q : x.pf) steht_ += q.lebt && q.pos.x > 1;
        PRUEFE(steht_ == 1 && z[EA::PfahlSteht] == 1);
    }
    for (int wahl = 0; wahl < 3; wahl++) {  // Pimm: Feuer brennt, Eis friert, Licht heilt
        Welt x = neu({1, 0, -1, -1});
        lerne(x, 0, wahl);
        stelle(x, 0, {-5, 0}, {1, 0}), stelle(x, 1, {-1, .4f}, {1, 0});
        x.sp[1].leben = 50;
        lade(x, 0);
        const int g = setze(x, Art::Knochling, {-3, 0});
        x.ge[size_t(g)].leben = x.ge[size_t(g)].maxLeben = 99;
        int zonen = 0;
        bool eis = false;
        lauf(x, 100, [&](int t, auto& e) {
            e[0].angriff = t < 2, e[0].renn = t == 0, e[0].weg = t < 12 ? V2{1, 0} : V2{};
            int n = 0;
            for (auto& q : x.zo) n += q.lebt;
            zonen = std::max(zonen, n), eis |= x.ge[size_t(g)].eis > 0;
        });
        PRUEFE(zonen == 3);
        const El el = El(wahl + 1);
        if (el == El::Eis) PRUEFE(eis);
        if (el == El::Licht) PRUEFE(x.sp[0].geheilt > 0);  // der Gegner haut ihn nebenbei auch einmal
        if (el == El::Feuer) PRUEFE(x.ge[size_t(g)].leben < 94);
    }
    {  // ein Riese wird nicht weggeschoben
        Welt x = neu();
        stelle(x, 0, {-4, 0}, {1, 0}), lade(x, 0);
        const int g = setze(x, Art::Golem, {-1, 0});
        x.ge[size_t(g)].leben = x.ge[size_t(g)].maxLeben = 99;
        los(x, 0, {1, 0}, 8);
        PRUEFE(x.ge[size_t(g)].leben < 99 && laenge(x.ge[size_t(g)].schub) < 1);
    }
    {  // halber Controller: Dort heißt die Taste sprung, nicht renn
        Welt x = neu();
        stelle(x, 0, {-5, 0}, {1, 0}), lade(x, 0);
        bool lief = false;
        lauf(x, 30, [&](int t, auto& e) { e[0].angriff = t < 2, e[0].sprung = t == 0, e[0].weg = {1, 0}, lief |= x.sp[0].kraftlauf > 0; });
        PRUEFE(lief && x.sp[0].pos.x > -1);
    }
    {  // mitten im Lauf in die Auswahl gerutscht: Nichts bleibt hängen
        Welt x = neu({4, 1, -1, -1});
        stelle(x, 0, {-5, 0}, {1, 0}), lade(x, 0);
        lauf(x, 12, [&](int t, auto& e) { e[0].angriff = t < 2, e[0].renn = t == 0, e[0].weg = {1, 0}; });
        PRUEFE(x.sp[0].kraftlauf > 0 && x.sp[0].graebt > 0);
        x.offen = 1, x.teamPunkte = 0, x.wellenPause = 0;
        for (auto& p : x.sp) p.gelernt = p.aktiv;  // sonst bekommt jeder nur still seine Waffe
        for (int t = 0; t < 40 && !x.wahlZeit && x.sp[0].kraftlauf; t++) {
            for (auto& g : x.ge) g.lebt = false;
            x.warteschlange.clear(), x.tick({});
        }
        PRUEFE(x.wahlZeit > 0);
        PRUEFE(!x.sp[0].kraftlauf && !x.sp[0].graebt);
    }
    {  // Computerfreunde laden noch auf und lassen auch noch gewöhnlich los, nicht nur mit Kraft-Sprint
        int voll = 0, sprint = 0, kraeftig = 0;
        for (int runde = 0; runde < 6; runde++) {
            Welt x = neu({0, 1, 2, 3});
            x.zufall.s += uint32_t(runde) * 977;  // jede Runde anders
            for (auto& p : x.sp) p.computer = p.gelernt = true;
            for (int n = 0; n < 9; n++) setze(x, n % 3 ? Art::Knochling : Art::Krieger, {-4 + float(n), n % 2 ? 1.5f : -1.5f});  // Krieger halten länger durch
            std::array<int, 4> vor{};
            for (int t = 0; t < 900 && x.gegnerzahl() > 0; t++) {
                std::array<Eingabe, 4> e{};
                for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .8f), vor[size_t(i)] = x.sp[size_t(i)].ladung;
                x.tick(e);
                for (int i = 0; i < 4; i++) kraeftig += vor[size_t(i)] >= x.ladezeit(i) && !x.sp[size_t(i)].ladung && !x.sp[size_t(i)].kraftlauf;
                for (auto& q : x.ereignisse) voll += q.art == EA::Voll, sprint += q.art == EA::KraftLauf && !int(q.nach.x);
            }
        }
        printf("Computerfreunde: %d mal voll geladen, %d Kraft-Sprints, %d gewöhnlich losgelassen\n", voll, sprint, kraeftig);
        PRUEFE(voll > 10 && kraeftig > 5);
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
