// Das wandernde Gebüsch in 2-1: gemeinsam schleichen, stillhalten, Äste, Nachtwächter und Nasen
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
static Welt wald(std::array<int, 4> h, Stufe st, uint32_t saat, int runde = 0) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr;
    x.haltepunkt = 0;
    const auto& f = p.kampf[nr].f;
    for (int i = 0; i < 4; i++) x.sp[i].pos = V2{f.a.x + 6.f, f.mitte().z - 1.5f + i};
    for (int t = 0; t < 900 && x.kampf != nr; t++) {
        for (int i = 0; i < 4; i++) x.sp[i].pos = V2{f.a.x + 6.f, f.mitte().z - 1.5f + i};
        x.tick({});
    }
    for (int t = 0; t < 300 && x.spiel.runde == 0; t++) x.tick({});
    if (runde) {
        x.haltepunkt = runde;
        x.spiel.runde = 0, x.busch.pos.x += runde * BUSCH_RUNDE;
        x.tick({});
    }
    PRUEFE(x.kampf == nr && x.spiel.art == SA::Busch && x.spiel.runde == runde + 1);
    return x;
}
static void leer(Welt& x) { x.busch.happen.clear(), x.busch.waechter.clear(), x.busch.glocken.clear(); }
struct Lauf {
    int takte = 0, neu = 0, erwischt = 0, happen = 0, glaubt = 0;
    bool fertig = false;
};
static Lauf schleiche(Welt x, float koennen, int hoechstens = 60 * 600) {
    Lauf l;
    for (; l.takte < hoechstens && !x.verloren; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv) e[i] = computerspieler(x, i, koennen);
        x.tick(e);
        l.neu += gab(x, EA::Neustart), l.erwischt += gab(x, EA::BuschErwischt);
        l.happen += gab(x, EA::BuschNascht), l.glaubt += gab(x, EA::EuleGlaubt);
        if (x.kampf != nr) {
            l.fertig = true;
            for (int i = 0; i < 4; i++)
                if (x.sp[i].aktiv) PRUEFE(x.sp[i].pos.x > p.kampf[nr].f.b.x - 9);
            break;
        }
    }
    return l;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-2-1.json"), "2-1");
    for (int k = 0; k < int(p.kampf.size()); k++)
        if (p.kampf[k].spiel == SA::Busch) nr = k;
    PRUEFE(nr >= 0);
    puts("Alle schieben zusammen. Wer nichts drückt, bremst nicht. Gegeneinander steht der Busch");
    {
        auto x = wald({0, 1, -1, -1}, Stufe::Leicht, 1);
        leer(x);
        x.busch.dauer = 99999;
        const float von = x.busch.pos.x;
        E4 e{};
        e[0].weg = {1, 0};
        for (int t = 0; t < 120; t++) x.tick(e);
        PRUEFE(x.busch.pos.x > von + 5.5f);
        PRUEFE(laenge(x.sp[0].pos - x.busch.pos) < 1 && laenge(x.sp[1].pos - x.busch.pos) < 1);
        e[1].weg = {-1, 0};
        for (int t = 0; t < 40; t++) x.tick(e);
        const float da = x.busch.pos.x;
        for (int t = 0; t < 60; t++) x.tick(e);
        PRUEFE(std::fabs(x.busch.pos.x - da) < .1f);
        x.sp[1].computer = true;  // Computerfreunde reden den Menschen nicht hinein
        for (int t = 0; t < 60; t++) x.tick(e);
        PRUEFE(x.busch.pos.x > da + 2);
    }
    puts("Die Eule: Wer beim Hinschauen läuft, fliegt auf. Wer beim Hinweis loslässt, nie");
    for (int st = 0; st < 4; st++)
        for (bool haelt : {true, false}) {
            auto x = wald({0, -1, -1, -1}, Stufe(st), 2 + st);
            leer(x);
            x.busch.dauer = 1;
            E4 e{};
            e[0].weg = {1, 0};
            bool erwischt = false, wieder = false;
            int seit = -1;
            const int reaktion[] = {40, 30, 20, 13};
            for (int t = 0; t < 900 && !wieder; t++) {
                if (seit >= 0) seit++;
                if (gab(x, EA::EuleDreht)) seit = 0;
                if (haelt && seit > reaktion[st]) e[0].weg = {};
                x.tick(e);
                erwischt |= gab(x, EA::BuschErwischt);
                wieder = gab(x, EA::EuleWeg);
                if (erwischt) break;
            }
            PRUEFE(erwischt == !haelt);
        }
    puts("Leckereien werden verputzt, die Eule stört das nicht. Der Nachtwächter sieht nur, was sich bewegt, und geht dann weiter");
    {
        auto x = wald({0, -1, -1, -1}, Stufe::Mittel, 5);
        leer(x);
        x.busch.dauer = 99999;
        x.busch.happen.push_back({x.busch.pos + V2{3, 0}, HP_KUCHEN});
        E4 e{};
        e[0].weg = {1, 0};
        bool happs = false;
        for (int t = 0; t < 120 && !happs; t++) x.tick(e), happs = gab(x, EA::BuschNascht);
        PRUEFE(happs && x.busch.satt == 1 && x.busch.eule == EU::Weg);
    }
    puts("Glocken: Wer daran stößt, macht die Eule sofort neugierig. Wer stillhält, dem tut der Käfer nichts, und an jeder kommt man vorbei");
    for (int st = 0; st < 4; st++) {
        auto x = wald({0, -1, -1, -1}, Stufe(st), 21 + st);
        PRUEFE(x.busch.glocken.size() == (st > 1 ? 8u : st ? 7u : 4u));
        for (auto& g : x.busch.glocken) {
            PRUEFE(std::fabs(g.a.z - x.feldMitte().z) < 3.7f && x.plan.kampf[size_t(nr)].f.drin(g.a) && x.plan.kampf[size_t(nr)].f.drin(g.b));
            PRUEFE(st > 1 || !g.laeuft());  // laufende Glocken gibt es erst ab Schwer
            if (!g.laeuft())  // oben oder unten bleibt genug Platz für den Busch
                PRUEFE(std::max(x.plan.kampf[size_t(nr)].f.b.z - 1.6f - g.a.z, g.a.z - x.plan.kampf[size_t(nr)].f.a.z - 1.6f) > BG_R + .4f);
            for (auto& q : x.busch.happen) PRUEFE(g.laeuft() || laenge(q.pos - g.a) > BG_R + 1);
        }
        leer(x);
        x.busch.dauer = 99999;
        const V2 da = x.busch.pos + V2{4, 0};
        x.busch.glocken.push_back({da, da});
        E4 e{};
        e[0].weg = {1, 0};
        int klingelt = 0, dreht = 0;
        for (int t = 0; t < 90 && x.busch.eule == EU::Weg; t++) x.tick(e), klingelt += gab(x, EA::Glocke), dreht += gab(x, EA::EuleDreht);
        PRUEFE(klingelt == 1 && dreht == 1 && x.busch.eule == EU::Ansage);
        const int zeit = x.busch.dauer;
        for (int t = 0; t < 400; t++) {  // wer gleich loslässt, fliegt nicht auf, auch wenn die nächste Glocke mitten durch ihn läuft
            if (x.busch.eule == EU::Schaut) x.busch.glocken[0] = {x.busch.pos, x.busch.pos};
            const bool schaut = x.busch.eule == EU::Schaut;
            x.tick({});
            PRUEFE(!gab(x, EA::BuschErwischt) && !(schaut && gab(x, EA::Glocke)));
        }
        PRUEFE(zeit >= 25);
    }
    puts("Mit R schiebt es sich schneller, aber die Eule dreht sich eher um. Links und rechts passt jede gleich weit auf");
    {
        float weit[2] = {};
        int bis[2] = {};
        for (int r = 0; r < 2; r++) {
            auto x = wald({0, -1, -1, -1}, Stufe::Mittel, 9);
            leer(x);
            const float von = x.busch.pos.x;
            E4 e{};
            e[0].weg = {1, 0}, e[0].renn = r;
            for (int t = 0; t < 120; t++) x.tick(e);
            weit[r] = x.busch.pos.x - von;
            for (bis[r] = 0; bis[r] < 900 && x.busch.eule == EU::Weg; bis[r]++) x.tick(e);
        }
        printf("  2 s: %.1f m, mit R %.1f m. Eule nach %d und %d Takten\n", weit[0], weit[1], bis[0] + 120, bis[1] + 120);
        PRUEFE(weit[1] > weit[0] * 1.3f && bis[1] < bis[0] - 20);
        auto x = wald({0, -1, -1, -1}, Stufe::Mittel, 9);
        leer(x);
        float links = 0, rechts = 0;
        for (float s = 0; s < 80; s += .5f) {
            x.busch.pos.x = p.kampf[size_t(nr)].f.a.x + BUSCH_AB + s, x.spiel.runde = 1 + int(s / BUSCH_RUNDE), x.busch.eule = EU::Weg, x.busch.t = 0, x.busch.dauer = 999;
            x.tick({});
            const float d = x.busch.pos.x - x.buschEule(x.busch.wo).x;
            if (s > 9 && s < 79) links = std::min(links, d), rechts = std::max(rechts, d);
        }
        printf("  Blick von %.1f bis %.1f m\n", links, rechts);
        PRUEFE(std::fabs(links + rechts) < 1.2f && rechts > 5);
    }
    puts("Miaut einer, dreht sich die Eule früher weg. Es geht aber auch ganz ohne");
    for (int rufer : {2, 1, 0}) {
        auto x = wald({0, 1, -1, -1}, Stufe::Mittel, 7, 1);
        leer(x);
        x.busch.dauer = 1;
        bool glaubt = false, erwischt = false;
        int schaut = 0;
        for (int t = 0; t < 420; t++) {
            E4 e{};
            for (int i = 0; i < rufer; i++) e[size_t(i)].angriff = x.busch.eule == EU::Schaut && t % 4 < 2;
            x.tick(e);
            schaut += x.busch.eule == EU::Schaut, glaubt |= gab(x, EA::EuleGlaubt), erwischt |= gab(x, EA::BuschErwischt);
        }
        PRUEFE(glaubt == (rufer > 0) && !erwischt && (rufer ? schaut < 60 : schaut >= 130));
    }
    {  // Schon beim Umdrehen miaut: Das zählt
        auto x = wald({0, -1, -1, -1}, Stufe::Mittel, 7, 1);
        leer(x);
        x.busch.dauer = 1;
        bool glaubt = false;
        for (int t = 0, seit = 0; t < 420; t++) {
            E4 e{};
            seit = x.busch.eule == EU::Ansage ? seit + 1 : 0;
            e[0].angriff = seit > 0 && x.busch.t > x.busch.dauer - 20;
            x.tick(e), glaubt |= gab(x, EA::EuleGlaubt);
        }
        PRUEFE(glaubt);
    }
    puts("Fallen alle Blätter, geht es beim letzten Abschnitt weiter. Auf Leicht bleibt immer eins");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {
        auto x = wald({0, 1, -1, -1}, st, 8, 1);
        const float von = x.busch.pos.x;
        x.busch.blaetter = 1;
        E4 e{};
        e[0].weg = {1, 0};
        bool neu = false;
        for (int t = 0; t < 60 * 60 && !neu && x.spiel.runde == 2; t++) x.tick(e), neu = gab(x, EA::Neustart);
        PRUEFE(neu == (st != Stufe::Leicht));
        if (neu) {
            for (int t = 0; t < 200; t++) x.tick({});
            PRUEFE(x.spiel.runde == 2 && std::fabs(x.busch.pos.x - von) < .1f && x.busch.blaetter == x.busch.voll);
        }
    }
    puts("Mit Computerspielern, 12 Runden je Feld: geschafft/Neustarts/Sekunden/erwischt/Leckereien/überlistet");
    for (int st = 0; st < 4; st++)
        for (float k : {.2f, .6f, 1.f}) {
            printf("  %d %.1f |", st, k);
            for (int n = 1; n <= 4; n++) {
                Lauf s{};
                int gut = 0;
                for (int r = 0; r < 12; r++) {
                    auto l =
                        schleiche(wald({0, n > 1 ? 1 : -1, n > 2 ? 2 : -1, n > 3 ? 3 : -1}, Stufe(st), 100 + r), k);
                    gut += l.fertig, s.takte += l.takte, s.neu += l.neu, s.erwischt += l.erwischt, s.happen += l.happen,
                        s.glaubt += l.glaubt;
                }
                printf(" %2d/%4.1f/%3d/%4.1f/%3.1f/%3.1f |", gut, s.neu / 12.f, s.takte / 720, s.erwischt / 12.f,
                       s.happen / 12.f, s.glaubt / 12.f);
                if (st < 2) PRUEFE(gut == 12);
            }
            puts("");
        }
    puts("Einfach durchrennen dauert länger als schleichen, auch auf Leicht. Zurück geht es nur bis zum Anfang");
    for (bool mitR : {false, true})
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {
        int rennt = 0, leise = 0;
        for (int r = 0; r < 20; r++) {
            Welt x = wald({0, 1, -1, -1}, st, 300 + r);
            leise += schleiche(x, .6f).takte;
            for (int i = 0; i < 2; i++) x.sp[i].computer = false;
            E4 e{};
            e[0].weg = e[1].weg = {1, 0}, e[0].renn = e[1].renn = mitR;
            for (; x.kampf == nr && !x.busch.fertig && rennt < 60 * 9000; rennt++) x.tick(e);
        }
        printf("  %d: rennen %d s, schleichen %d s\n", int(st), rennt / 1200, leise / 1200);
        PRUEFE(rennt > leise);
    }
    {
        Welt x = wald({0, -1, -1, -1}, Stufe::Mittel, 5, 2);
        leer(x);
        const float von = x.busch.pos.x;
        E4 e{};
        e[0].weg = {-1, 0};
        for (int t = 0; t < 400; t++) {
            x.tick(e);
            PRUEFE(std::fabs(x.busch.pos.x - von) < .01f);
        }
    }
    printf("Gebüsch: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
