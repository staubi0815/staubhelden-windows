// Die Brückenbauer in 2-5: Steine tragen, werfen, fangen, Frösche, Flut und der Fels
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
using E4 = std::array<Eingabe, 4>;
static Werte w;
static LevelPlan p;
static int nr = -1;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool gab(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static Welt bach(std::array<int, 4> h, Stufe st, uint32_t saat, int runde = 0) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr;
    const auto& f = p.kampf[nr].f;
    for (int t = 0; t < 900 && x.kampf != nr; t++) {
        for (int i = 0; i < 4; i++) x.sp[i].pos = V2{f.a.x + 5.f, f.mitte().z - 1.5f + i};
        x.tick({});
    }
    if (runde) {
        x.haltepunkt = runde;
        x.bruecke.nr = runde;
        for (int r = 0; r < runde; r++) x.bruecke.bach[r].liegt.fill(1), x.bruecke.bach[r].fertig = true;
        for (int i = 0; i < 4; i++) x.sp[i].pos = V2{f.a.x + runde * BR_RUNDE + 5, f.mitte().z - 1.5f + i};
        x.spiel.runde = 0, x.spiel.t = 0;
    }
    for (int t = 0; t < 300 && (x.wellenPause > 0 || x.spiel.runde == 0); t++) x.tick({});
    PRUEFE(x.kampf == nr && x.spiel.art == SA::Bruecke && x.spiel.runde == runde + 1);
    return x;
}
static void ruhig(Welt& x) { x.bruecke.froschPause = 999999; }
static bool trocken(const Welt& x, V2 q) {  // steht nicht im Wasser
    const auto& b = x.bruecke;
    for (auto& h : b.bach) {
        if (q.x < h.a - .1f || q.x > h.b + .1f) continue;
        if (std::fabs(q.z - b.mitte) > BR_BREIT + .01f) return false;
        const int s = int((q.x - h.a) / BR_SPALTE), bahn = q.z > b.mitte;
        if (s < h.spalten && !h.liegt[s * 2 + bahn] && std::fabs(q.z - b.mitte) > .3f) return false;
        if (s < h.spalten && !h.liegt[s * 2] && !h.liegt[s * 2 + 1]) return false;
        if (s >= h.spalten && !h.fertig) return false;
    }
    return true;
}
struct Lauf {
    int takte = 0, neu = 0, flut = 0, frosch = 0, platsch = 0, fang = 0, treffer = 0, nass = 0;
    std::array<int, 3> rest{};
    bool fertig = false;
};
static Lauf baue(Welt x, float koennen, int hoechstens = 60 * 60 * 12) {
    Lauf l;
    for (; l.takte < hoechstens && !x.verloren; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv) e[i] = computerspieler(x, i, koennen);
        x.tick(e);
        for (auto& q : x.ereignisse) {
            l.neu += q.art == EA::Neustart, l.flut += q.art == EA::BrueckeFlut, l.frosch += q.art == EA::FroschDa;
            l.platsch += q.art == EA::BrueckePlatsch, l.fang += q.art == EA::BrueckeFang;
            l.treffer += q.art == EA::Schmerz;
            if (q.art == EA::BrueckeFertig) l.rest[int(q.wert) - 1] = x.bruecke.frist / 60;
        }
        for (auto& s : x.sp) l.nass += s.aktiv && !trocken(x, s.pos) && !x.bruecke.flut;
        if (x.kampf < 0) {
            l.fertig = true;
            break;
        }
    }
    if (!l.fertig && !x.verloren) {
        auto& b = x.bruecke;
        printf("  steht: Bach %d Frist %d Flut %d Fels %.1f von %.1f\n", b.nr, b.frist, b.flut, b.fels.x,
               b.bach[b.nr].b);
        for (auto& s : x.sp)
            if (s.aktiv) printf("    %.1f,%.1f z%d stein %d\n", s.pos.x - b.bach[b.nr].a, s.pos.z, int(s.z), s.stein);
    }
    return l;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-2-5.json"), "2-5");
    for (int k = 0; k < int(p.kampf.size()); k++)
        if (p.kampf[k].spiel == SA::Bruecke) nr = k;
    PRUEFE(nr >= 0);
    puts("Ohne Brücke kommt niemand hinüber, auch nicht mit Rolle und Sprung");
    for (int held : {0, 1, 2, 3}) {
        auto x = bach({held, -1, -1, -1}, Stufe::Leicht, 2);
        ruhig(x);
        for (int t = 0; t < 900; t++) {
            E4 e{};
            e[0].weg = {1, (t / 200 % 3 - 1) * .4f}, e[0].renn = true;
            e[0].spezial = t % 50 == 1, e[0].abwehr = t % 70 > 60, e[0].angriff = t % 40 == 5;
            x.tick(e);
            PRUEFE(x.sp[0].pos.x < x.bruecke.bach[0].a);
        }
    }
    puts("Y durchgehend: aufheben, hintragen, hinlegen. Allein deckt eine Platte die ganze Reihe");
    for (int n : {1, 2}) {
        auto x = bach({0, n > 1 ? 1 : -1, -1, -1}, Stufe::Mittel, 3);
        ruhig(x);
        const Ding* h = nullptr;
        for (auto& d : x.dinge)
            if (d.art == DA::Steine && !h) h = &d;
        x.sp[0].pos = h->pos + V2{1.7f, 0}, x.sp[1].pos = x.sp[0].pos + V2{-4, -8};
        E4 e{};
        e[0].sprung = true;
        for (int t = 0; t < 60 && !x.sp[0].stein; t++) x.tick(e);
        PRUEFE(x.sp[0].stein);
        const int k = x.brueckeFrei(x.sp[0].pos);
        bool liegt = false;
        for (int t = 0; t < 400 && !liegt; t++) {
            e[0].weg = norm(x.brueckePlatz(k) - x.sp[0].pos);
            x.tick(e);
            liegt = gab(x, EA::BrueckeLiegt);
        }
        PRUEFE(liegt && !x.sp[0].stein);
        PRUEFE(x.bruecke.bach[0].liegt[0] + x.bruecke.bach[0].liegt[1] == (n > 1 ? 1 : 4));
    }
    puts("Werfen: zum Freund, der fängt, und auf den Umriss. Ohne Ziel behält man den Stein");
    {
        auto x = bach({0, 2, -1, -1}, Stufe::Mittel, 4);
        ruhig(x);
        const float a = x.bruecke.bach[0].a, m = x.bruecke.mitte;
        auto wirf = [&](int wer) {
            E4 e{};
            e[wer].angriff = true;
            x.tick(e), x.tick(e);
            for (int t = 0; t < 70; t++) x.tick({});
        };
        x.sp[0].stein = true;
        x.sp[0].pos = {a - 11, m}, x.sp[1].pos = {a - 11.5f, m + 3};
        E4 druck{};
        druck[0].angriff = true;
        x.tick(druck);
        PRUEFE(gab(x, EA::GehtNicht) && x.sp[0].stein);  // zu weit weg: Das sagt ihm ein rotes X
        x.tick({});
        wirf(0);
        PRUEFE(x.sp[0].stein);
        x.sp[1].pos = {a - 2, m + 1};
        wirf(0);
        PRUEFE(!x.sp[0].stein && x.sp[1].stein);
        wirf(1);
        PRUEFE(!x.sp[1].stein && x.bruecke.bach[0].liegt[0] + x.bruecke.bach[0].liegt[1] == 1);
        // läuft der Freund weg, platscht es
        x.sp[0].stein = true, x.sp[0].pos = {a - 11, m}, x.sp[1].pos = {a - 2, m + 1};
        E4 e{};
        e[0].angriff = true;
        x.tick(e);
        bool weg = false;
        for (int t = 0; t < 70; t++) x.sp[1].pos = {a - 6, m - 5}, x.tick({}), weg |= gab(x, EA::BrueckePlatsch);
        PRUEFE(weg && !x.sp[1].stein);
    }
    puts("Der Fels rollt erst, wenn alle Steine liegen, zu zweit schneller");
    {
        int dauer[2] = {};
        for (int zwei : {0, 1}) {
            auto x = bach({0, 1, -1, -1}, Stufe::Mittel, 5, 2);
            ruhig(x);
            auto schieb = [&] {
                E4 e{};
                for (int i = 0; i <= zwei; i++) e[i].weg = {1, (x.bruecke.mitte - .5f + i - x.sp[i].pos.z) * .5f};
                x.tick(e);
            };
            auto hin = [&] {
                for (int i = 0; i < 2; i++) x.sp[i].pos = x.bruecke.fels + V2{-2.2f, i - .5f};
                if (!zwei) x.sp[1].pos.x -= 5;
            };
            hin();
            const float vorher = x.bruecke.fels.x;
            for (int t = 0; t < 60; t++) schieb();
            PRUEFE(x.bruecke.fels.x == vorher);
            x.bruecke.bach[2].liegt.fill(1);
            hin();
            for (; dauer[zwei] < 1500 && !x.bruecke.bach[2].fertig; dauer[zwei]++) {
                schieb();
            }
            if (!x.bruecke.bach[2].fertig)
                printf("  Fels %.2f Ufer %.2f, Held %.2f %.2f z%d, Freund %.2f %.2f\n", x.bruecke.fels.x,
                       x.bruecke.bach[2].b, x.sp[0].pos.x, x.sp[0].pos.z, int(x.sp[0].z), x.sp[1].pos.x, x.sp[1].pos.z);
            PRUEFE(x.bruecke.bach[2].fertig);
        }
        printf("  einer schiebt %.1f s, zwei %.1f s\n", dauer[0] / 60.f, dauer[1] / 60.f);
        PRUEFE(dauer[1] < dauer[0] * .8f);
    }
    puts("Flut: nimmt nur den laufenden Bach mit, niemand bleibt im Wasser, danach geht es genau dort weiter");
    for (int r = 0; r < 3; r++) {
        auto x = bach({0, 1, 2, 3}, Stufe::Mittel, 6, r);
        ruhig(x);
        for (int k = 0; k < 4; k++) x.bruecke.bach[r].liegt[k] = 1;
        for (int i = 0; i < 4; i++) x.sp[i].pos = x.brueckePlatz(i);
        x.bruecke.frist = 5;
        bool flut = false, neu = false;
        for (int t = 0; t < 400; t++) {
            x.tick({});
            flut |= gab(x, EA::BrueckeFlut), neu |= gab(x, EA::Neustart);
        }
        PRUEFE(flut && neu && x.bruecke.nr == r && x.spiel.runde == r + 1 && x.bruecke.frist > 0);
        for (int k = 0; k < 3; k++) PRUEFE(x.bruecke.bach[k].fertig == (k < r) && x.brueckeSteht(k) == (k < r));
        for (auto& s : x.sp)
            PRUEFE(trocken(x, s.pos) && s.pos.x < x.bruecke.bach[r].a && s.pos.x > x.bruecke.bach[r].a - BR_BACH);
    }
    puts("Trifft ein Frosch einen Träger, ist der Stein weg");
    {
        int los = 0;
        for (uint32_t s = 1; s <= 6; s++) {
            auto x = bach({0, -1, -1, -1}, Stufe::Mittel, s, 1);
            x.bruecke.froschPause = 1;
            const V2 wo = x.sp[0].pos = {x.bruecke.bach[1].a - 1, x.bruecke.mitte};
            x.sp[0].stein = true;
            for (int t = 0; t < 900 && x.sp[0].stein; t++) x.sp[0].pos = wo, x.tick({});
            los += !x.sp[0].stein;
        }
        PRUEFE(los == 6);
    }
    puts(
        "Steht ein Mensch nur herum, auch mit einem Stein in der Hand, bauen die Helfer trotzdem. Alle bleiben im "
        "Bild");
    for (int wer : {0, 2})
        for (bool stein : {false, true}) {
            auto x = bach({0, 1, 2, -1}, Stufe::Leicht, 20 + wer);
            for (int i = 0; i < 3; i++) x.sp[i].computer = i != wer;
            float weit = 0;
            int t = 0;
            for (; t < 60 * 60 * 6 && x.kampf >= 0; t++) {
                if (stein && t % 600 == 0) x.sp[wer].stein = true;
                E4 e{};
                for (int i = 0; i < 3; i++)
                    if (i != wer) e[i] = computerspieler(x, i, .6f);
                x.tick(e);
                for (int i = 0; i < 3; i++) weit = std::max(weit, std::fabs(x.sp[i].pos.x - x.sp[wer].pos.x));
            }
            printf("  Platz %d%s: %d s, größter Abstand %.0f m\n", wer + 1, stein ? " mit Stein" : "", t / 60, weit);
            PRUEFE(x.kampf < 0 && weit < 35);
        }
    puts("Computerspieler bauen alle drei Brücken: geschafft/Neustarts/Sekunden/Rest je Bach/Frösche/Würfe gefangen");
    for (int st = 0; st < 4; st++)
        for (float koennen : {.2f, .6f, 1.f}) {
            printf("  %d %.1f |", st, koennen);
            for (int n = 1; n <= 4; n++) {
                int gut = 0;
                float neu = 0, zeit = 0, fr = 0, fang = 0, treffer = 0;
                std::array<float, 3> rest{};
                for (uint32_t s = 1; s <= 8; s++) {
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[i] = int(i + s) % 4;
                    auto l = baue(bach(h, Stufe(st), s * 13 + n), koennen);
                    gut += l.fertig, neu += l.neu, zeit += l.takte / 60.f, fr += l.frosch, fang += l.fang;
                    treffer += l.treffer;
                    for (int k = 0; k < 3; k++) rest[k] += l.rest[k] / 8.f;
                    PRUEFE(l.nass == 0);
                    if (st < 2) PRUEFE(l.fertig);
                }
                printf(" %d/%.1f/%3.0f/%.0f %.0f %.0f/%.1f/%.1f |", gut, neu / 8, zeit / 8, rest[0], rest[1], rest[2],
                       fr / 8, fang / 8);
            }
            puts("");
        }
    printf("Brücke: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
