// Fußball gegen die Knochlinge: Schuss, Hüter, Feuerschuss, Ausrutscher, noch einmal, und wie lange ein Spiel dauert
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const char* p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static Werte w;
static LevelPlan plan;
static int nr = -1;
static bool gab(const Welt& x, EA a) {
    for (auto& q : x.ereignisse)
        if (q.art == a) return true;
    return false;
}
static Welt platz(std::array<int, 4> h, Stufe st, uint32_t saat) {
    Welt x;
    x.starteLevel(w, plan, st, h, saat);
    x.torOffen = true, x.kampfZahl = nr;
    for (auto& q : x.sp) q.computer = q.aktiv;
    const V2 m = plan.kampf[size_t(nr)].f.mitte();
    for (int t = 0; t < 900 && x.kampf != nr; t++) {
        for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = m + V2{-7.f, -3.f + 2 * i};
        x.tick({});
    }
    for (int t = 0; t < 600 && (x.wellenPause > 0 || x.fuss.pause > 0); t++) x.tick({});
    PRUEFE(x.kampf == nr, "Kampf %d", x.kampf);
    return x;
}
int main(int argc, char** argv) {
    const int viel = argc > 1 ? std::max(1, atoi(argv[1])) : 3;
    w = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-1-1.json"), "1-1");
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Fussball) nr = int(k);
    PRUEFE(nr >= 0, "kein Fußball in 1-1");
    const V2 tor = platz({0, -1, -1, -1}, Stufe::Mittel, 1).fussTor(true);
    for (int h = 0; h < HELDEN; h++) {  // Schuss geht aufs Tor, wenn man grob hinschaut, und gewinnt gegen ein leeres Tor
        Welt x = platz({h, -1, -1, -1}, Stufe::Mittel, 4);
        PRUEFE(x.spiel.art == SA::Fussball && x.fuss.n >= 3, "Spiel läuft nicht: %d Knochlinge", x.fuss.n);
        for (int i = 0; i < x.fuss.n; i++) x.fuss.k[size_t(i)].pos = tor + V2{-15, 7}, x.fuss.k[size_t(i)].purzel = 999;
        x.sp[0].pos = tor + V2{-9, 2}, x.sp[0].blick = {1, 0};
        x.fuss.ort = x.sp[0].pos + V2{1.2f, 0}, x.fuss.v = {}, x.fuss.y = 0;
        bool tritt = false, drin = false;
        for (int t = 0; t < 160 && !drin; t++) {
            E4 e{};
            e[0].angriff = t < 3;
            x.tick(e);
            tritt |= gab(x, EA::FussTritt), drin |= gab(x, EA::FussTor);
        }
        PRUEFE(tritt && drin && x.fuss.tore == 1, "Held %d: Tritt %d, Tor %d", h, int(tritt), int(drin));
        PRUEFE(x.sp[0].leben == x.sp[0].maxLeben, "Fußball tut weh");
    }
    for (int h = 0; h < HELDEN; h++)  // am Ball A halten: Feuerschuss. Auch ein Ball neben oder hinter ihm fliegt dorthin, wo er hinschaut
        for (int wie = 0; wie < 3; wie++) {
            Welt x = platz({h, -1, -1, -1}, Stufe::Mittel, 4);
            for (int i = 0; i < x.fuss.n; i++) x.fuss.k[size_t(i)].pos = tor + V2{-15, 7}, x.fuss.k[size_t(i)].purzel = 999;
            x.sp[0].pos = tor + V2{-9, 2}, x.sp[0].blick = {1, 0};
            x.fuss.ort = x.sp[0].pos + (wie == 0 ? V2{1.2f, 0} : wie == 1 ? V2{0, 1.2f} : V2{-1.2f, 0}), x.fuss.v = {}, x.fuss.y = 0;
            bool feuer = false, schuss = false;
            for (int t = 0; t < 110 && !schuss; t++) {
                E4 e{};
                e[0].angriff = wie == 0 ? t < 100 : t < 4;
                x.tick(e);
                for (auto& q : x.ereignisse)
                    if (q.art == EA::FussTritt) schuss = true, feuer = q.nach.z > .5f;
            }
            PRUEFE(schuss && feuer == (wie == 0) && x.fuss.v.x > 4, "Held %d, Fall %d: Schuss %d, Feuer %d, nach vorn %.1f", h, wie, int(schuss), int(feuer), x.fuss.v.x);
        }
    {  // Hüter hält einen lahmen Ball, ein Feuerschuss nimmt ihn mit
        for (int feuer = 0; feuer < 2; feuer++) {
            Welt x = platz({0, -1, -1, -1}, Stufe::Schwer, 6);
            for (int i = 1; i < x.fuss.n; i++) x.fuss.k[size_t(i)].purzel = 999;
            x.fuss.k[0].pos = tor + V2{-1.1f, 0};
            x.sp[0].pos = tor + V2{-14, 5};
            x.fuss.ort = tor + V2{-6, 0}, x.fuss.v = {feuer ? 17.f : 9.f, 0}, x.fuss.y = 0, x.fuss.wer = 0, x.fuss.feuer = feuer ? 70 : 0;
            bool drin = false, gehalten = false;
            for (int t = 0; t < 70 && !drin; t++) x.tick({}), drin |= gab(x, EA::FussTor), gehalten |= gab(x, EA::FussGehalten);
            PRUEFE(feuer ? drin && !gehalten : gehalten && !drin, "Feuer %d: Tor %d, gehalten %d", feuer, int(drin), int(gehalten));
        }
    }
    {  // holt einer aus und der Ball ist weg, rutscht er aus. Ein Schlag lässt ihn purzeln
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 7);
        x.fuss.ort = x.fuss.k[1].pos + V2{-.8f, 0}, x.fuss.v = {}, x.fuss.y = 0, x.fuss.ruhe = 0;
        int holt = 0;
        for (int t = 0; t < 60 && !holt; t++) x.tick({}), holt = x.fuss.k[1].holt;
        PRUEFE(holt > 0, "holt nicht aus");
        x.fuss.ort = x.fuss.ort + V2{-6, 0};
        bool rutscht = false;
        for (int t = 0; t < 60; t++) x.tick({}), rutscht |= gab(x, EA::FussPurzelt);
        PRUEFE(rutscht, "rutscht nicht aus");
        Welt y = platz({0, -1, -1, -1}, Stufe::Mittel, 7);
        y.sp[0].pos = y.fuss.k[2].pos + V2{-1.3f, 0}, y.sp[0].blick = {1, 0};
        E4 e{};
        e[0].angriff = true;
        for (int t = 0; t < 3; t++) y.tick(e);
        PRUEFE(y.fuss.k[2].purzel > 0, "purzelt nicht");
    }
    {  // zu viele Gegentore: noch einmal, etwas leichter
        Welt x = platz({0, -1, -1, -1}, Stufe::Schwer, 8);
        x.fuss.tore = 2, x.fuss.gegen = 3;
        x.fuss.ort = x.fussTor(false) + V2{.5f, 0}, x.fuss.v = {-9, 0}, x.fuss.y = 0;
        bool nochmal = false;
        for (int t = 0; t < 40; t++) x.tick({}), nochmal |= gab(x, EA::FussNochmal);
        PRUEFE(nochmal && x.fuss.versuch == 1 && x.fuss.tore == 0 && x.fussMuede() < 1, "kein neuer Versuch");
    }
    {  // der Ball zappelt am Rand, liegt aber nie still. Nach acht Sekunden gibt es Einwurf
        Welt x = platz({0, 1, -1, -1}, Stufe::Leicht, 9);
        for (int i = 0; i < x.fuss.n; i++) x.fuss.k[size_t(i)].purzel = 9999;
        const V2 m = x.feldMitte(), rand = m + V2{9, x.feldHalb().z - .5f};
        x.fuss.ort = rand, x.fuss.v = {}, x.fuss.y = 0;
        float nah = 99;
        int frei = 0;
        for (int t = 0; t < 14 * TAKT; t++) {
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = m + V2{-9, i - .5f};
            if (!frei) x.fuss.ort = rand + V2{std::sin(float(t) * .3f) * .8f, 0}, x.fuss.v = {2, 0}, x.fuss.y = 0;  // hält ihn dort und bewegt ihn dabei
            x.tick({});
            for (auto& q : x.ereignisse) frei = !frei && q.art == EA::FussTritt && q.wert < 0 ? t : frei;
            if (frei) nah = std::min(nah, laenge(x.fuss.ort - m));
        }
        PRUEFE(frei > 6 * TAKT && frei < 10 * TAKT && nah < 4, "kein Einwurf: frei bei %d, höchstens %.1f an die Mitte", frei, double(nah));
    }
    printf("Dauer eines Spiels, Computer mit Können .3 / .55 / .8: Sekunden, Gegentore, neue Versuche\n");
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            printf("  Stufe %d, %d Helden:", st, n);
            for (float kann : {.3f, .55f, .8f}) {
                float zeit = 0, gegen = 0, versuch = 0;
                int nicht = 0;
                for (int r = 0; r < viel * 4; r++) {
                    Welt x = platz({r % 4, n > 1 ? (r + 1) % 4 : -1, n > 2 ? (r + 2) % 4 : -1, n > 3 ? (r + 3) % 4 : -1}, Stufe(st), 100 + r);
                    for (auto& p : x.sp) p.computer = p.aktiv;
                    int t = 0;
                    for (; t < 60 * 400 && x.kampf >= 0; t++) {
                        E4 e{};
                        for (int i = 0; i < n; i++) e[i] = computerspieler(x, i, kann);
                        x.tick(e);
                        for (auto& q : x.ereignisse) gegen += q.art == EA::FussTor && q.wert == 0, versuch += q.art == EA::FussNochmal;
                        for (int i = 0; i < x.fuss.n; i++) PRUEFE(plan.kampf[nr].f.drin(x.fuss.k[i].pos, .3f), "Knochling draußen");
                        if (fehler > 20) return 1;
                    }
                    nicht += x.kampf >= 0;
                    zeit += t / 60.f;
                }
                const float m = viel * 4;
                printf(" | %4.0f s %4.1f %4.1f%s", zeit / m, gegen / m, versuch / m, nicht ? " HÄNGT" : "");
                PRUEFE(nicht == 0 || (st == 3 && (kann < .8f || nicht <= 1)) || (st == 2 && kann < .5f && nicht <= viel), "Stufe %d, %d Helden, Können %.2f: %d Spiele hören nicht auf", st, n, kann, nicht);
            }
            puts("");
        }
    printf("Fußball: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
