// W-6 „Die Zugabe": jeder eine Stimme, drei Teile, verlieren geht nicht. Aufruf: test_chor
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static Werte werte;
static LevelPlan plan;
static int anzahl = 0, fehler = 0;
#define PRUEFE(b, ...)                                                      \
    do {                                                                    \
        anzahl++;                                                           \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""); \
    } while (0)
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static int zaehl(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt buehne(int n, bool computer) {  // nur die Bühne aus dem echten Level
    auto q = plan;
    size_t nr = 0;
    for (size_t k = 0; k < q.kampf.size(); k++)
        if (q.kampf[k].spiel == SA::Zugabe) nr = k;
    q.kampf = {plan.kampf[nr]};
    q.start = q.kampf[0].f.mitte() + V2{-12, 0};
    q.weg = {q.start, q.kampf[0].f.mitte(), q.ziel};
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = (i + 1) % HELDEN;
    x.starteLevel(werte, q, Stufe::Hardcore, h, 7);
    for (auto& p : x.sp) p.gelernt = p.aktiv, p.computer = p.aktiv && computer;
    return x;
}
static Eingabe hin() {
    Eingabe e;
    e.weg = {1, 0};
    return e;
}
int main() {
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-W-6.json"), "level-W-6.json");
    for (int n = 1; n <= 4; n++) {  // Computerspieler: fast jeder Ton sitzt, und jeder kommt dran
        Welt x = buehne(n, true);
        int fertig = 0, teile = 0;
        std::set<int> wer;
        for (int t = 0; t < 120 * TAKT && !fertig; t++) {
            E4 e;
            for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .9f);
            x.tick(e);
            for (auto& q : x.ereignisse)
                if (q.art == EA::ChTon) wer.insert(int(q.nach.x));
            teile += zaehl(x, EA::SpielRunde), fertig += zaehl(x, EA::ChFertig);
        }
        PRUEFE(fertig == 1 && teile == 3, "zu %d: fertig %d, %d Teile", n, fertig, teile);
        PRUEFE(int(wer.size()) == n, "zu %d: nur %d Stimmen klangen", n, int(wer.size()));
        PRUEFE(x.chor.getroffen > x.chor.soll * 8 / 10, "zu %d: nur %d von %d", n, x.chor.getroffen, x.chor.soll);
        for (int t = 0; t < 10 * TAKT && x.kampf >= 0; t++) x.tick({});
        PRUEFE(x.kampf < 0 && !x.verloren, "zu %d: Der Platz geht nicht auf", n);
        printf("zu %d: %d von %d Tönen, %d s\n", n, x.chor.getroffen, x.chor.soll, x.takt / TAKT);
    }
    {  // Noten: genug Luft zwischen zwei Tönen, jeder bekommt in jedem Teil etwas, und niemand muss doppelt drücken
        Welt x = buehne(4, false);
        int teil = 0;
        for (int t = 0; t < 120 * TAKT && !x.chor.fertig; t++) {
            x.tick(x.kampf < 0 ? E4{hin(), hin(), hin(), hin()} : E4{});
            if (!zaehl(x, EA::SpielRunde)) continue;
            teil++;
            std::array<int, 4> viel{}, zuletzt{-999, -999, -999, -999};
            for (auto& k : x.chor.note) {
                PRUEFE(k.wann - zuletzt[size_t(k.wer)] >= x.chor.schlag * .9f, "Teil %d: zu eng", teil);
                zuletzt[size_t(k.wer)] = k.wann, viel[size_t(k.wer)]++;
            }
            for (int i = 0; i < 4; i++) PRUEFE(viel[size_t(i)] >= 4, "Teil %d: Stimme %d hat nur %d Töne", teil, i, viel[size_t(i)]);
        }
        PRUEFE(teil == 3 && x.chor.getroffen == 0 && !x.verloren, "wer nichts tut, verliert nicht: %d Teile", teil);
        for (int i = 0; i < 4; i++) PRUEFE(laenge(x.sp[size_t(i)].pos - x.chorOrt(i)) < .3f, "Held %d steht nicht auf seiner Platte", i);
        PRUEFE(x.federn == FEDERN, "es kostet keine Feder");
    }
    {  // zu früh, zu spät, genau
        Welt x = buehne(2, false);
        for (int t = 0; t < 30 * TAKT && (x.chor.note.empty() || x.chor.t < 0); t++) x.tick(x.kampf < 0 ? E4{hin(), hin()} : E4{});
        PRUEFE(!x.chor.note.empty(), "keine Noten");
        auto naechste = [&](int wer) {
            for (auto& k : x.chor.note)
                if (k.wer == wer && !k.z) return k.wann;
            return 1 << 20;
        };
        auto drueck = [&](int wer, int bei) {  // A im Takt „bei", was gemeldet wird
            while (x.chor.t < bei - 1) x.tick({});
            E4 e;
            e[size_t(wer)].angriff = true;
            x.tick(e);
            const int gut = zaehl(x, EA::ChTon);
            float klonk = -1;
            for (auto& q : x.ereignisse)
                if (q.art == EA::ChKlonk) klonk = q.nach.x;
            x.tick({});
            return std::pair{gut, klonk};
        };
        const int a = naechste(0);
        PRUEFE(drueck(0, a).first == 1, "genau gedrückt klingt nicht");
        const int b = naechste(0);
        const auto frueh = drueck(0, b - x.chor.fenster - 3);
        PRUEFE(!frueh.first && frueh.second == 1, "zu früh: %d %.0f", frueh.first, frueh.second);
        PRUEFE(drueck(0, b).first == 1, "nach zu früh darf er noch treffen");
        const int c = naechste(0);
        const auto spaet = drueck(0, c + x.chor.fenster + 4);
        PRUEFE(!spaet.first && spaet.second >= 1, "zu spät: %d %.0f", spaet.first, spaet.second);
        const auto fremd = drueck(1, x.chor.t + 2);
        PRUEFE(!fremd.first, "die Stimme von jemand anderem");
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
