// Rechnet jedes Gerät gleich? Sonst läuft eine Aufnahme von der Konsole am PC auseinander.
// Zwölf Level und Minispiele mit Computerspielern, je 60 Sekunden, alle zehn Sekunden eine Prüfsumme. Muss mit jedem Compiler und auf x86-64 und ARM stimmen.
// test_gleich            vergleicht mit SOLL
// test_gleich neu        druckt SOLL neu, nach gewollten Änderungen an den Regeln
// test_gleich alle       jeder Kampfplatz aller Level, eine Zeile je Platz: auf zwei Rechnern laufen lassen und vergleichen
// test_gleich takt 1-1 0 2 1 7 [ab bis]   Level, Platz (-1: ganzes Level), Spieler, Stufe, Zufallsstart: je Takt eine Zeile, zum Eingrenzen
// test_gleich zeit       Kosten der Winkelfunktionen und eines Takts
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "../src/sim/sim.h"
using namespace sim;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
struct Fall {
    const char* level;
    int platz, spieler, stufe;
    uint32_t saat;
    std::array<uint32_t, 6> soll;
};
static const Fall FALL[] = {
#include "gleich_soll.h"
};
static Werte werte;
static Welt baue(const LevelPlan& p, int platz, int n, int stufe, uint32_t saat) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = (int(saat) + i) % HELDEN;
    x.starteLevel(werte, p, Stufe(stufe), h, saat);
    for (int i = 0; i < 4; i++) x.sp[size_t(i)].computer = x.sp[size_t(i)].aktiv, x.sp[size_t(i)].gelernt = x.sp[size_t(i)].aktiv, x.sp[size_t(i)].wahl = i % 3;
    x.lerne(3);
    if (platz >= 0) x.nurSpielen(platz);
    return x;
}
static void schritt(Welt& x) {
    std::array<Eingabe, 4> e;
    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .7f);
    x.tick(e);
}
static LevelPlan plan(const std::string& nr) { return LevelPlan::lade(lies("data/level-" + nr + ".json"), nr); }
static double jetzt() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
template <class F> static void misst(const char* was, F f) {
    volatile float senke = 0;
    double best = 1e9;
    for (int r = 0; r < 5; r++) {
        const double ab = jetzt();
        float s = 0;
        for (int i = 0; i < 2000000; i++) s += f(float(i % 1000) * .0063f + s * 1e-9f);
        senke = s, best = std::min(best, jetzt() - ab);
    }
    (void)senke;
    printf("%-10s %.1f ns\n", was, best / 2e6 * 1e9);
}
int main(int c, char** v) {
    werte = Werte::lade(lies("data/werte.json"));
    const std::string was = c > 1 ? v[1] : "";
    if (was == "zeit") {
        misst("sinus", [](float x) { return sinus(x); }), misst("sinf", [](float x) { return std::sin(x); });
        misst("kosinus", [](float x) { return kosinus(x); }), misst("cosf", [](float x) { return std::cos(x); });
        misst("arctan2", [](float x) { return arctan2(x - 3, 1.5f - x); }), misst("atan2f", [](float x) { return std::atan2(x - 3, 1.5f - x); });
        misst("arccos", [](float x) { return arccos(x * .15f); }), misst("acosf", [](float x) { return std::acos(x * .15f); });
        for (auto& f : FALL) {
            const LevelPlan p = plan(f.level);
            Welt x = baue(p, f.platz, f.spieler, f.stufe, f.saat);
            const double ab = jetzt();
            for (int t = 0; t < 3600; t++) schritt(x);
            printf("%-4s %2d  %.1f us je Takt\n", f.level, f.platz, (jetzt() - ab) / 3600 * 1e6);
        }
        return 0;
    }
    if (was == "takt" && c > 6) {
        const int ab = c > 7 ? atoi(v[7]) : 0, bis = c > 8 ? atoi(v[8]) : 60 * 90;
        const LevelPlan p = plan(v[2]);
        Welt x = baue(p, atoi(v[3]), atoi(v[4]), atoi(v[5]), uint32_t(atoi(v[6])));
        for (int t = 0; t < bis; t++) {
            if (t >= ab) {
                printf("%d %08x %08x", t, pruefsumme(x), x.zufall.s);
                if (c > 7)
                    for (auto& q : x.sp)
                        if (q.aktiv) printf(" | %.9g %.9g y %.9g b %.9g %.9g z%d t%d l%d", double(q.pos.x), double(q.pos.z), double(q.y), double(q.blick.x), double(q.blick.z), int(q.z), q.t, q.leben);
                if (c > 7)
                    for (auto& g : x.ge)
                        if (g.lebt) printf(" # %d %.9g %.9g l%d z%d", int(g.art), double(g.pos.x), double(g.pos.z), g.leben, int(g.z));
                puts("");
            }
            schritt(x);
        }
        return 0;
    }
    if (was == "alle") {
        std::vector<std::string> d;
        for (auto& q : std::filesystem::directory_iterator("data"))
            if (q.path().filename().string().rfind("level-", 0) == 0) d.push_back(q.path().string());
        std::sort(d.begin(), d.end());
        for (auto& f : d) {
            const LevelPlan p = LevelPlan::lade(lies(f), f);
            for (int k = -1; k < int(p.kampf.size()); k++) {
                const int n = 2 + (k + 1) % 3, st = (k + 2) % 4;
                Welt x = baue(p, k, n, st, uint32_t(77 + k));
                printf("%s %d %d %d %d ", p.nummer.c_str(), k, n, st, 77 + k);
                for (int t = 1; t <= 60 * 90; t++) {
                    schritt(x);
                    if (t % 600 == 0) printf(" %08x", pruefsumme(x));
                }
                puts("");
            }
        }
        return 0;
    }
    int schlecht = 0;
    const auto nah = [&](const char* name, float a, float b, float x) {
        if (std::fabs(a - b) <= 2.5e-7f * std::max(1.f, std::fabs(b)) || schlecht > 9) return;
        printf("FEHLER %s(%.9g) = %.9g statt %.9g\n", name, double(x), double(a), double(b)), schlecht++;
    };
    for (float x = -40; x < 40; x += .00137f) nah("sinus", sinus(x), std::sin(x), x), nah("kosinus", kosinus(x), std::cos(x), x);
    for (float x = -7; x < 7; x += .0137f)
        for (float y = -7; y < 7; y += .0171f) nah("arctan2", arctan2(y, x), std::atan2(y, x), x), nah("laengeXY", laengeXY(x, y), std::hypot(x, y), x);
    for (float x = -1; x <= 1; x += .000137f) nah("arccos", arccos(x), std::acos(x), x), nah("arcsin", arcsin(x), std::asin(x), x);
    for (float a : {0.f, -0.f, 1.f, -1.f})
        for (float b : {0.f, -0.f, 1.f, -1.f}) nah("arctan2 am Rand", arctan2(a, b), std::atan2(a, b), b);
    // Wer die alten Funktionen wieder hineinschreibt, macht jede Aufnahme unbrauchbar
    for (auto& q : std::filesystem::directory_iterator("src/sim")) {
        const std::string t = lies(q.path().string());
        for (const char* f : {"std::sin(", "std::cos(", "std::tan(", "std::atan", "std::acos(", "std::asin(", "std::hypot(", "std::pow(", "std::exp(", "std::log(", " sinf(", " cosf(", "powf(", "_distribution", "std::shuffle"})
            if (q.path().extension() == ".cpp" && t.find(f) != std::string::npos) printf("FEHLER %s benutzt %s, das ist nicht überall gleich. Siehe gleich.h\n", q.path().filename().c_str(), f), schlecht++;
    }
    for (auto& f : FALL) {
        const LevelPlan p = plan(f.level);
        Welt x = baue(p, f.platz, f.spieler, f.stufe, f.saat);
        std::array<uint32_t, 6> ist{};
        for (int t = 1; t <= 3600; t++) {
            schritt(x);
            if (t % 600 == 0) ist[size_t(t / 600 - 1)] = pruefsumme(x);
        }
        if (was == "neu") {
            printf("    {\"%s\", %d, %d, %d, %u, {", f.level, f.platz, f.spieler, f.stufe, f.saat);
            for (size_t n = 0; n < 6; n++) printf("%s0x%08x", n ? ", " : "", ist[n]);
            puts("}},");
            continue;
        }
        printf("%-4s %2d %d Spieler:", f.level, f.platz, f.spieler);
        for (uint32_t n : ist) printf(" %08x", n);
        puts(ist == f.soll ? "" : "  FEHLER, anders als SOLL");
        schlecht += ist != f.soll;
    }
    puts(schlecht ? "Nicht gleich" : "Überall gleich");
    return schlecht != 0;
}
