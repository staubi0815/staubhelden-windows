// Schleimritt in 2-2: hüpfen, müde Kobolde fangen, federn, dem Hauptmann ausweichen und ihn erwischen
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
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool gab(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static LevelPlan p;
static int nr = -1;
static Welt teich(std::array<int, 4> h, Stufe st, uint32_t saat, int runde = 0) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr;
    for (int i = 0; i < 4; i++) x.sp[i].pos = p.kampf[nr].f.mitte() + V2{-2.f + i, 2};
    for (int t = 0; t < 600 && (x.kampf != nr || x.spiel.runde == 0); t++) x.tick({});
    if (runde) x.haltepunkt = runde, x.spiel.runde = 0, x.tick({});  // gleich dorthin
    PRUEFE(x.kampf == nr && x.spiel.art == SA::Ritt && x.spiel.runde >= 1);
    return x;
}
struct Lauf {
    int takte = 0, neu = 0, fang = 0, um = 0, feder = 0, chef = 0;
    std::array<int, 3> runde{};
    bool fertig = false;
};
static Lauf reite(Welt x, float koennen, int hoechstens = 60 * 420) {
    Lauf l;
    int alt = 0;
    for (; l.takte < hoechstens && !x.verloren; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv) e[i] = computerspieler(x, i, koennen);
        const int r = x.spiel.runde;
        x.tick(e);
        l.neu += gab(x, EA::Neustart), l.um += gab(x, EA::RittUmgeworfen), l.feder += gab(x, EA::RittFeder);
        for (auto& q : x.ereignisse) {
            l.fang += q.art == EA::RittFang, l.chef += q.art == EA::RittChef && q.wert >= 0;
            if (q.art == EA::RittGeschafft) l.runde[r - 1] = l.takte - alt, alt = l.takte;
        }
        for (int i = 0; i < 4 && x.kampf == nr; i++)
            if (x.sp[i].aktiv) PRUEFE(x.begehbar(x.sp[i].pos, .3f) && x.sp[i].z == SZ::Frei);
        if (x.kampf != nr) {
            l.fertig = true;
            for (int i = 0; i < 4; i++)
                if (x.sp[i].aktiv) PRUEFE(x.sp[i].pos.x > p.kampf[nr].f.b.x - 4);  // alle am anderen Ufer
            break;
        }
    }
    return l;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-2-2.json"), "2-2");
    for (int k = 0; k < int(p.kampf.size()); k++)
        if (p.kampf[k].spiel == SA::Ritt) nr = k;
    PRUEFE(nr >= 0);
    puts("Kleine Hüpfer mit dem Stick, ein großer mit A halten und loslassen");
    {
        auto x = teich({0, -1, -1, -1}, Stufe::Leicht, 3);
        x.sp[0].pos = p.kampf[nr].f.mitte() + V2{-8, 0};
        E4 e{};
        e[0].weg = {1, 0};
        const float vor = x.sp[0].pos.x;
        for (int i = 0; i < 60; i++) x.tick(e);
        PRUEFE(x.sp[0].pos.x > vor + 4 && x.sp[0].pos.x < vor + 9);
        while (x.ritt.reiter[0].h.t >= 0) x.tick({});
        x.sp[0].pos = p.kampf[nr].f.mitte() + V2{-12, 0};
        const float da = x.sp[0].pos.x;
        E4 a{};
        a[0].weg = {1, 0}, a[0].angriff = true;
        for (int i = 0; i < 50; i++) x.tick(a);
        PRUEFE(std::fabs(x.sp[0].pos.x - da) < .1f && x.ritt.reiter[0].ladung > 40);
        x.tick({});
        PRUEFE(x.ritt.reiter[0].h.t >= 0 && x.ritt.reiter[0].gross);
        for (int i = 0; i < 45; i++) x.tick({});
        PRUEFE(x.sp[0].pos.x > da + 7.5f);
    }
    puts("A mitten im kleinen Hüpfer kurz gedrückt: Gleich nach der Landung kommt der große");
    for (int lang : {3, 8, 14}) {
        auto x = teich({0, -1, -1, -1}, Stufe::Leicht, 3);
        x.sp[0].pos = p.kampf[nr].f.mitte() + V2{-8, 0};
        E4 e{};
        e[0].weg = {1, 0};
        while (x.ritt.reiter[0].h.t < 0) x.tick(e);
        bool gross = false;
        for (int t = 0; t < 34; t++) {
            e[0].angriff = t < lang;
            x.tick(e), gross |= x.ritt.reiter[0].gross;
        }
        PRUEFE(gross);
    }
    puts("Ein müder Kobold lässt sich fangen, ein wacher springt weg. Wer auf einem Freund landet, federt weiter");
    {
        auto x = teich({0, 1, -1, -1}, Stufe::Mittel, 5);
        for (int i = 0; i < 200 && (x.ritt.kobold.empty() || x.ritt.kobold[0].h.t >= 0); i++) x.tick({});
        PRUEFE(!x.ritt.kobold.empty());
        x.ritt.kobold[0].rast = 100;
        x.sp[0].pos = x.ritt.kobold[0].pos + V2{2.6f, 0};
        x.sp[1].pos = p.kampf[nr].f.a + V2{1, 1};
        E4 e{};
        e[0].weg = {-1, 0};
        bool fang = false;
        for (int i = 0; i < 30 && !fang; i++) x.tick(e), fang = gab(x, EA::RittFang);
        PRUEFE(fang && x.ritt.geholt == 1);
        while (x.ritt.reiter[0].h.t >= 0) x.tick({});
        x.sp[0].pos = x.sp[1].pos + V2{2.9f, 2};
        x.sp[1].pos = x.sp[0].pos + V2{2.9f, 0};
        e[0].weg = {1, 0};
        bool feder = false;
        for (int i = 0; i < 30 && !feder; i++) x.tick(e), feder = gab(x, EA::RittFeder);
        PRUEFE(feder && x.ritt.reiter[0].h.t >= 0);
    }
    puts("Der Hauptmann wirft um, wer sitzt. Wer in der Luft ist, bleibt oben. Nur müde lässt er sich erwischen");
    {
        auto x = teich({0, 1, -1, -1}, Stufe::Mittel, 5, 2);
        auto& c = x.ritt.chef;
        PRUEFE(c.da);
        while (c.h.t >= 0) x.tick({});
        c.rast = 0, c.zaehlt = 0, c.t = 1, c.ziel = p.kampf[nr].f.mitte();
        while (c.h.t < 45) {
            x.sp[0].pos = c.ziel + V2{2, 0}, x.sp[1].pos = c.ziel + V2{-2, 0};
            x.tick({});
        }
        x.ritt.reiter[1].h = Hops{2, 38, x.sp[1].pos, x.sp[1].pos};
        while (!gab(x, EA::RittBums)) x.tick({});
        PRUEFE(x.ritt.reiter[0].wackelt > 0 && x.ritt.reiter[1].wackelt == 0);
        for (int muede : {0, 100}) {
            const int leben = c.leben;
            for (int i = 0; i < 80; i++) c.t = 1, c.rast = 0, c.h.t = -1, x.tick({});
            c.rast = muede;
            x.sp[0].pos = c.pos + V2{3, 0};
            E4 e{};
            e[0].weg = {-1, 0};
            bool auf = false;
            for (int i = 0; i < 30 && !auf; i++) x.tick(e), c.t = 1, auf = gab(x, EA::RittChef);
            PRUEFE(auf && c.leben == leben - (muede > 0));
        }
    }
    puts("Niemand hängt fest: am Ufer auf dem sitzenden Freund, und wer A einfach festhält, springt trotzdem");
    for (int u = 0; u < 4; u++) {
        auto x = teich({0, 1, -1, -1}, Stufe::Leicht, 40 + u);
        const auto& f = p.kampf[nr].f;
        const V2 m = f.mitte();
        const V2 rand[4] = {{f.a.x + 1, m.z}, {f.b.x - 1, m.z}, {m.x, f.a.z + 1}, {m.x, f.b.z - 1}};
        const V2 hin = norm(rand[u] - m);
        x.sp[1].pos = rand[u], x.sp[0].pos = rand[u] - hin * 2.6f;
        E4 e{};
        e[0].weg = hin;
        int feder = 0, frei = 0;
        for (int t = 0; t < 900; t++) {
            x.tick(e);
            feder += gab(x, EA::RittFeder), frei += x.ritt.reiter[0].h.t < 0;
            if (feder) e[0].weg = {};
        }
        PRUEFE(feder >= 1 && feder <= 2 && frei > 600);
        const V2 da = x.sp[0].pos;
        x.sp[0].blick = hin * -1.f;
        e[0].angriff = true;
        for (int t = 0; t < 200; t++) x.tick(e);
        PRUEFE(laenge(x.sp[0].pos - da) > 3);
    }
    puts("Wer nichts tut, gewinnt nicht. Nach verpasster Zeit gibt es keinen falschen Jubel");
    for (Stufe st : {Stufe::Mittel, Stufe::Schwer})
        for (int n = 1; n <= 4; n++)
            for (int s = 0; s < 6; s++) {
                auto x = teich({0, n > 1 ? 1 : -1, n > 2 ? 2 : -1, n > 3 ? 3 : -1}, st, 70 + s, 2);
                bool sieg = false;
                for (int t = 0; t < 60 * 100; t++) x.tick({}), sieg |= gab(x, EA::RittGeschafft);
                PRUEFE(!sieg);
            }
    for (int r : {1, 2}) {
        auto x = teich({0, 1, -1, -1}, Stufe::Mittel, 9, r);
        x.ritt.frist = 1;
        bool jubel = false, wieder = false;
        for (int t = 0; t < 900 && !wieder; t++) {
            x.tick({});
            jubel |= gab(x, EA::RittGeschafft);
            wieder = t > 100 && gab(x, EA::SpielRunde) && x.spiel.runde == r + 1;
        }
        PRUEFE(wieder && !jubel);
    }
    puts("Verfolger bleiben am Ufer, Blasen platzen, und das Schlussbild läuft");
    {
        Welt x;
        x.starteLevel(w, p, Stufe::Schwer, {0, 1, -1, -1}, 12);
        x.kampfZahl = nr;
        for (int i = 0; i < 2; i++) x.sp[i].pos = p.kampf[nr].f.mitte() + V2{-2.f + i, 2};
        for (int i = 0; i < 5; i++) x.erzeuge(Art::Kobold, p.kampf[nr].f.mitte() + V2{3.f + i, 0});
        for (int t = 0; t < 600 && x.kampf != nr; t++) {
            x.sp[1].z = SZ::Blase, x.sp[1].leben = 0;
            x.tick({});
        }
        PRUEFE(x.kampf == nr && x.sp[1].z == SZ::Frei && x.sp[1].leben > 0);
        PRUEFE(std::none_of(x.ge.begin(), x.ge.end(), [](auto& g) { return g.lebt && g.art == Art::Kobold; }));
        x = teich({0, -1, -1, -1}, Stufe::Leicht, 4, 2);
        x.ritt.chef.leben = 0;
        for (int t = 0; t < 50; t++) x.tick({});
        PRUEFE(x.ritt.geschafft && x.ritt.chef.t > 40);
    }
    puts("Mit Computerspielern, 12 Runden je Feld: geschafft/Neustarts/Sekunden (je Runde)/umgeworfen/gefedert");
    for (int s = 0; s < STUFEN; s++)
        for (float k : {.2f, .6f, 1.f}) {
            printf("  %d %.1f |", s, k);
            for (int n = 1; n <= 4; n++) {
                std::array<int, 4> h{-1, -1, -1, -1};
                for (int i = 0; i < n; i++) h[i] = i % 3;
                int gut = 0, neu = 0, um = 0, fe = 0;
                float sek = 0, r[3] = {};
                for (uint32_t saat = 1; saat <= 12; saat++) {
                    auto l = reite(teich(h, Stufe(s), saat * 17), k);
                    gut += l.fertig, neu += l.neu, um += l.um, fe += l.feder, sek += l.takte / 60.f;
                    for (int q = 0; q < 3; q++) r[q] += l.runde[q] / 60.f;
                }
                printf(" %2d/%4.1f/%3.0f(%2.0f %2.0f %2.0f)/%4.1f/%3.1f |", gut, neu / 12.f, sek / 12, r[0] / 12,
                       r[1] / 12, r[2] / 12, um / 12.f, fe / 12.f);
                if (s == 0) PRUEFE(gut == 12 && neu == 0);
                if (s == 1 && k > .5f) PRUEFE(gut == 12);
            }
            puts("");
        }
    printf("Schleimritt: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
