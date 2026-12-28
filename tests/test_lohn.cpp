// Der Lohn für Level 51: Wolkenflügel und Walpfeife. Aufruf: test_lohn
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
#include "../src/stand/aufnahme.h"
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
static const char* PROBE = R"({"nummer": "2-9", "name": "Probe", "musik": "hoehle", "haerte": [1, 1, 1, 1],
 "start": [0, 0], "ziel": [116, 0], "boden": [{"x": [-9, 124], "z": [-8, 8]}],
 "weg": [[0, 0], [60, 0], [116, 0]], "dinge": [], "ziele": ["a", "b", "c"], "buch": {"vor": [], "nach": []},
 "kampf": [{"x": [86, 108], "z": [-7, 7], "wellen": [{"knochling": 3}]}]})";
namespace sim {
struct Pruefer {
    static void trifft(Welt& x, int i, int schaden) { x.schadeSpieler(i, schaden, x.sp[size_t(i)].pos + V2{2, 0}, -1); }
    static void kampf(Welt& x) { x.kampf = 0, x.welleStarten(0); }
};
}  // namespace sim
static Welt neu(bool lohn, const LevelPlan& p, int held = 0) {
    aufnahme::Start s;
    s.level = p.nummer, s.stufe = 1, s.saat = 5, s.taschen = true, s.lohn = lohn;
    for (int i = 0; i < 2; i++) s.wer[size_t(i)].held = (held + i) % HELDEN;
    Welt x;
    aufnahme::aufstellen(x, werte, p, s);
    for (auto& q : x.sp) q.gelernt = q.aktiv, q.tasche = {};
    x.tick({}), x.tick({});
    return x;
}
static int zaehl(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static int luft(Welt x, bool haelt) {  // so viele Takte ist er nach einem Sprung oben
    int n = 0;
    for (int t = 0; t < 400; t++) {
        E4 e;
        e[0].hoch = t < 2 || haelt;
        x.tick(e);
        if (x.sp[0].z == SZ::Luft) n++;
        else if (n) break;
    }
    return n;
}
static int pfeife(Welt& x, int lang, int* kommt = nullptr, int* wirkt = nullptr) {
    int k = 0, q = 0;
    for (int t = 0; t < lang; t++) {
        E4 e;
        e[0].item = t < 3;
        x.tick(e);
        k += zaehl(x, EA::WalKommt), q += zaehl(x, EA::WalWirkt);
    }
    if (kommt) *kommt = k;
    if (wirkt) *wirkt = q;
    return k;
}
int main() {
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(PROBE, "2-9");
    puts("Wolkenflügel: nur mit dem Lohn, nur mit gehaltenem B, jeder Held");
    for (int held = 0; held < HELDEN; held++) {
        const int ohne = luft(neu(false, plan, held), true), los = luft(neu(true, plan, held), false), mit = luft(neu(true, plan, held), true);
        PRUEFE(ohne > 5 && los <= ohne && mit > los + 8, "Held %d: ohne %d, losgelassen %d, gehalten %d Takte", held, ohne, los, mit);
    }
    puts("Walpfeife: einmal je Level, alle Gegner weg, alle heil");
    {
        Welt x = neu(true, plan);
        PRUEFE(x.pfeife == 1, "%d Pfeifen", x.pfeife);
        PRUEFE(pfeife(x, 30) == 0 && x.pfeife == 1, "ohne Grund verpustet");
        x.sp[0].pos = {92, 0}, x.sp[1].pos = {94, 1};
        Pruefer::kampf(x);
        for (int t = 0; t < 20 * TAKT && std::count_if(x.ge.begin(), x.ge.end(), [](auto& g) { return g.lebt && g.z == GZ::Laeuft; }) < 3; t++) x.sp[0].leben = x.sp[1].leben = 5, x.tick({});
        Pruefer::trifft(x, 1, 99);
        x.sp[0].leben = 2;
        x.tick({});
        PRUEFE(x.sp[1].z == SZ::Blase, "Zustand %d", int(x.sp[1].z));
        int da = 0;
        for (auto& g : x.ge) da += g.lebt;
        int k, q;
        pfeife(x, 100, &k, &q);
        int noch = 0;
        for (auto& g : x.ge) noch += g.lebt;
        PRUEFE(da >= 3 && k == 1 && q == 1 && noch < da, "%d Gegner, kommt %d, wirkt %d, übrig %d", da, k, q, noch);
        PRUEFE(x.sp[1].z != SZ::Blase && x.sp[0].leben == x.sp[0].maxLeben, "noch in der Blase oder %d Herzen", x.sp[0].leben);
        x.sp[0].leben = 1;
        for (int t = 0; t < 200; t++) x.tick({});
        PRUEFE(pfeife(x, 60) == 0 && x.pfeife == 0, "zweimal in einem Level");
    }
    puts("Ohne Lohn gibt es keine");
    {
        Welt x = neu(false, plan);
        x.sp[0].leben = 1;
        PRUEFE(x.pfeife == 0 && pfeife(x, 60) == 0, "%d", x.pfeife);
    }
    puts("Rucksack: Die Pfeife liegt hinter den sechs und rückt nie von selbst vor die Tränke");
    {
        Welt x = neu(true, plan);
        x.sp[0].tasche = {1, 1, 0, 0, 0, 0}, x.sp[0].mit = {0, 1}, x.sp[0].item = 0, x.sp[0].leben = 1;
        pfeife(x, 5);
        for (int t = 0; t < 30; t++) x.tick({});
        PRUEFE(x.sp[0].item == 1 && x.pfeife == 1, "Item %d nach dem Trank", x.sp[0].item);
        E4 e;
        e[0].kreuz = 1;
        x.tick(e), x.tick({});
        PRUEFE(x.sp[0].item == WALPFEIFE, "Item %d mit dem Steuerkreuz", x.sp[0].item);
        x.tick(e), x.tick({});
        PRUEFE(x.sp[0].item == 1, "Item %d eins weiter", x.sp[0].item);
    }
    puts("Bosse: Sie bleiben unverletzt, ihre Aufgabe gehört den Helden");
    for (const char* n : {"1-5", "3-5", "6-5", "7-5", "W-5"}) {
        const LevelPlan p = LevelPlan::lade(lies(std::string("data/level-") + n + ".json"), n);
        size_t nr = 0;
        while (nr < p.kampf.size() && p.kampf[nr].boss == BA::Keiner) nr++;
        if (nr >= p.kampf.size()) {
            PRUEFE(false, "%s: kein Boss", n);
            continue;
        }
        Welt x = neu(true, p);
        for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = p.kampf[nr].f.mitte() + V2{-3.f + 2 * i, 2};
        x.kampfZahl = int(nr);
        for (int t = 0; t < 60 * TAKT && !(x.bossKampf() && x.boss.z != BZ::Auftritt); t++) x.tick({});
        for (int t = 0; t < 5 * TAKT; t++) {
            for (auto& s : x.sp) s.leben = s.maxLeben;
            x.tick({});
        }
        if (!x.bossKampf() || x.boss.z == BZ::Auftritt) {
            PRUEFE(false, "%s: Boss kommt nicht", n);
            continue;
        }
        const int vor = x.boss.leben;
        int k, q;
        x.sp[0].item = WALPFEIFE;
        pfeife(x, 100, &k, &q);
        PRUEFE(k == 1 && q == 1 && x.bossKampf() && x.boss.leben == vor, "%s: kommt %d, wirkt %d, Boss %d statt %d", n, k, q, x.boss.leben, vor);
        for (int t = 0; t < 60 * TAKT; t++) {  // danach geht der Kampf weiter
            E4 e;
            for (int i = 0; i < 2; i++) e[size_t(i)] = computerspieler(x, i, .9f), x.sp[size_t(i)].leben = std::max(x.sp[size_t(i)].leben, 3);
            x.tick(e);
        }
    }
    printf("Lohn: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
