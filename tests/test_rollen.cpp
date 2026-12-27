// Die große Kugel in 3-3: schieben, wachsen, schlucken, Mauern. Danach der Wichtelturm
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
static int nr = -1, turm = -1;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool gab(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static Welt platz(int k, std::array<int, 4> h, Stufe st, uint32_t saat, int punkt = 0) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = k;
    const auto& f = p.kampf[k].f;
    for (int t = 0; t < 900 && x.kampf != k; t++) {
        for (int i = 0; i < 4; i++) x.sp[i].pos = V2{f.a.x + 3.f, f.mitte().z - 1.5f + i};
        x.haltepunkt = punkt;
        x.tick({});
    }
    for (int t = 0; t < 300 && (x.wellenPause > 0 || (k == nr && x.spiel.runde == 0)); t++) x.tick({});
    PRUEFE(x.kampf == k);
    return x;
}
static void leer(Welt& x) {
    x.roll.gegnerPause = x.roll.wurf = 999999;
    for (auto& g : x.ge) g.lebt = false;
}
struct Lauf {
    int takte = 0, neu = 0, weg = 0, rums = 0, happen = 0, klein = 0, held = 0, wurf = 0, wankt = 0;
    bool fertig = false;
    float mauer[3]{};
};
static Lauf laufe(Welt x, int k, float koennen, int hoechstens = 60 * 60 * 8) {
    Lauf l;
    for (; l.takte < hoechstens && !x.verloren; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv) e[i] = computerspieler(x, i, koennen);
        x.tick(e);
        for (auto& q : x.ereignisse) {
            l.neu += q.art == EA::Neustart, l.weg += q.art == EA::RollWeg, l.rums += q.art == EA::RollRumst;
            l.happen += q.art == EA::RollHappen, l.klein += q.art == EA::RollKlein, l.held += q.art == EA::RollHeld;
            l.wurf += q.art == EA::RollTurm, l.wankt += q.art == EA::BossWankt;
            if (q.art == EA::RollBricht) l.mauer[int(q.wert)] = l.takte / 60.f;
        }
        for (int i = 0; i < 4 && x.kampf == k; i++)
            if (x.sp[i].aktiv) PRUEFE(std::isfinite(x.sp[i].pos.x) && x.begehbar(x.sp[i].pos, .3f));
        if (x.kampf == k && x.roll.da && !x.roll.weg)
            PRUEFE(std::isfinite(x.roll.pos.x) && (x.roll.fertig || x.begehbar(x.roll.pos, x.roll.r * .5f)) &&
                   x.roll.r > .4f && x.roll.r <= RO_MAX + .01f);
        if (x.kampf != k) {
            l.fertig = true;
            break;
        }
    }
    return l;
}
int main(int argc, char** argv) {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-3-3.json"), "3-3");
    for (size_t k = 0; k < p.kampf.size(); k++) {
        if (p.kampf[k].spiel == SA::Rollen) nr = int(k);
        if (p.kampf[k].boss == BA::Wichtelturm) turm = int(k);
    }
    PRUEFE(nr >= 0 && turm >= 0);
    const int runden = argc > 1 ? atoi(argv[1]) : 4;
    {
        puts("Allein schieben: Tempo und Wachsen auf gerader Strecke");
        Welt x = platz(nr, {0, -1, -1, -1}, Stufe::Leicht, 3);
        const float r0 = x.roll.r, x0 = x.roll.pos.x;
        x.sp[0].pos = x.roll.pos - V2{1.5f, 0};
        for (int t = 0; t < 600; t++) {
            leer(x);
            E4 e{};
            e[0].weg = {1, 0};
            x.tick(e);
        }
        printf("  nach 10 s: %.1f m weiter, Radius %.2f -> %.2f\n", x.roll.pos.x - x0, r0, x.roll.r);
        PRUEFE(x.roll.pos.x - x0 > 20 && x.roll.r > r0 + .25f);
    }
    {
        puts("R beim Schieben: Die Kugel rollt schneller, der Held rollt nicht weg");
        float weit[2]{};
        for (int h = 0; h < 5; h++)
            for (int schnell = 0; schnell < 2; schnell++) {
                Welt x = platz(nr, {h, -1, -1, -1}, Stufe::Leicht, 3);
                x.sp[0].pos = x.roll.pos - V2{1.5f, 0};
                const float x0 = x.roll.pos.x;
                bool weg = false;
                for (int t = 0; t < 240; t++) {
                    leer(x);
                    E4 e{};
                    e[0].weg = {1, 0}, e[0].renn = schnell && t > 60;
                    x.tick(e), weg |= x.sp[0].z == SZ::Rolle;
                }
                weit[schnell] = x.roll.pos.x - x0;
                PRUEFE(!weg && (!schnell || weit[1] > weit[0] * 1.08f));
            }
        printf("  4 s: ohne R %.1f m, mit R %.1f m\n", weit[0], weit[1]);
    }
    {
        puts("Zu klein: Die Mauer hält. Groß genug: Sie bricht");
        for (bool gross : {false, true}) {
            Welt x = platz(nr, {0, 1, -1, -1}, Stufe::Mittel, 5);
            leer(x);
            x.roll.pos.x = x.rollMauer(0) - 3;
            x.rollTest(gross ? 1.5f : .9f, {4, 0});
            for (auto& s : x.roll.schnee) s = 1 << 30;
            x.sp[0].pos = x.sp[1].pos = x.roll.pos - V2{3, 0};
            bool klein = false, bricht = false;
            for (int t = 0; t < 200; t++)
                leer(x), x.tick({}), klein |= gab(x, EA::RollKlein), bricht |= gab(x, EA::RollBricht);
            PRUEFE(klein != gross && bricht == gross && x.roll.nr == int(gross));
        }
    }
    {
        puts("Gegner bleiben kleben, ein Held auch. A strampelt ihn frei");
        Welt x = platz(nr, {0, 1, -1, -1}, Stufe::Mittel, 7);
        leer(x);
        auto& g = x.ge[5];
        g = Gegner{};
        g.lebt = true, g.leben = g.maxLeben = 5, g.z = GZ::Laeuft, g.pos = x.roll.pos + V2{4, 0};
        x.sp[1].pos = x.roll.pos + V2{7, 0}, x.sp[1].schutz = 0;
        x.sp[0].pos = x.roll.pos - V2{2, 3};
        const float r = x.roll.r;
        bool happen = false, held = false;
        int drin = 0;
        for (int t = 0; t < 200; t++) {
            if (t < 100) x.rollTest(x.roll.r, {5, 0});
            E4 e{};
            e[1].angriff = t % 10 < 4;
            x.tick(e);
            x.roll.gegnerPause = 9999;
            happen |= gab(x, EA::RollHappen), held |= gab(x, EA::RollHeld), drin += x.roll.klebt[1] > 0;
        }
        printf("  Radius %.2f -> %.2f, der Held steckte %.1f s\n", r, x.roll.r, drin / 60.f);
        PRUEFE(happen && held && drin > 10 && drin < 60 && x.roll.klebt[1] == 0);
    }
    for (int k : {nr, turm}) {
        puts(k == nr ? "\nComputerspieler rollen: geschafft/Neustarts/Sekunden/geschmolzen/Happen/Abpraller/Helden drin"
                     : "\nWichtelturm: geschafft/Neustarts/Sekunden/Kugeltreffer/umgeworfen");
        for (int st = 0; st < 4; st++)
            for (float koennen : {.35f, .65f, .95f}) {
                printf(" %d %.2f |", st, koennen);
                for (int n = 1; n <= 4; n++) {
                    Lauf s;
                    int gut = 0;
                    for (int q = 0; q < runden; q++) {
                        std::array<int, 4> h{-1, -1, -1, -1};
                        for (int i = 0; i < n; i++) h[i] = (q + i) % 4;
                        Welt x = platz(k, h, Stufe(st), 11u * q + n);
                        for (auto& a : x.sp) a.computer = true;
                        const auto l = laufe(x, k, koennen);
                        gut += l.fertig, s.takte += l.takte, s.neu += l.neu, s.weg += l.weg, s.happen += l.happen;
                        s.klein += l.klein, s.held += l.held, s.wurf += l.wurf, s.wankt += l.wankt;
                        if (st < 2) PRUEFE(l.fertig);
                    }
                    const float m = float(runden);
                    if (k == nr)
                        printf(" %d/%.1f/%3.0f/%.1f/%2.0f/%2.0f/%.1f |", gut, s.neu / m, s.takte / 60 / m, s.weg / m,
                               s.happen / m, s.klein / m, s.held / m);
                    else
                        printf(" %d/%.1f/%3.0f/%.1f/%.1f |", gut, s.neu / m, s.takte / 60 / m, s.wurf / m, s.wankt / m);
                }
                puts("");
            }
    }
    printf("Kugel: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
