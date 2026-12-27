// „Zwei Wege": Schneeballschlacht über die Schlucht
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, geprueft = 0, nr = -1;
#define PRUEFE(b) (geprueft++, (b) ? 0 : (fehler++, fehler < 40 ? printf("  FEHLER Zeile %d  %s\n", __LINE__, #b) : 0))
using E4 = std::array<Eingabe, 4>;
static Werte w;
static LevelPlan p;
static std::string lies(const char* n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool gab(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static Welt platz(std::array<int, 4> h, Stufe st, uint32_t saat, bool computer = true) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr;
    for (auto& q : x.sp) q.computer = q.aktiv && computer;
    const auto& f = p.kampf[nr].f;
    for (int t = 0; t < 900 && x.kampf != nr; t++) {
        for (int i = 0; i < 4; i++) x.sp[i].pos = V2{f.a.x + 3.f, f.mitte().z - 1.5f + i};
        x.tick({});
    }
    for (int t = 0; t < 300 && (x.wellenPause > 0 || x.spiel.runde == 0); t++) x.tick({});
    PRUEFE(x.kampf == nr && x.spiel.art == SA::Schlacht && x.spiel.runde == 1);
    return x;
}
struct Lauf {
    int takte = 0, neu = 0, mann = 0, frei = 0, wichte = 0, schicht = 0, geworfen = 0, flocken = 0, ring = 0;
    bool fertig = false;
    int bis[3]{};
};
static Lauf laufe(Welt x, float koennen, int hoechstens = 60 * 60 * 6) {
    Lauf l;
    for (; l.takte < hoechstens && !x.verloren; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv) e[i] = computerspieler(x, i, koennen);
        x.tick(e);
        for (auto& q : x.ereignisse) {
            l.neu += q.art == EA::Neustart, l.mann += q.art == EA::SbMann, l.wichte += q.art == EA::SbWicht;
            l.frei += q.art == EA::SbFrei && q.nach.x >= 0, l.schicht += q.art == EA::SbSchicht;
            l.geworfen += q.art == EA::SbWurf, l.flocken += q.art == EA::SbFlocke;
            l.ring += q.art == EA::SbScheibe || q.art == EA::SbZusammen;
            if (q.art == EA::SpielRunde && q.wert > 1) l.bis[int(q.wert) - 2] = l.takte / 60;
            if (q.art == EA::SbGeschafft) l.bis[2] = l.takte / 60;
        }
        const auto& s = x.schlacht;
        for (int i = 0; i < 4 && x.kampf == nr; i++) {
            if (!x.sp[i].aktiv) continue;
            const V2 q = x.sp[i].pos;
            PRUEFE(std::isfinite(q.x) && x.begehbar(q, .3f));
            if (x.spiel.runde == 0 || s.fertig) continue;
            PRUEFE(x.schlachtSeite(q) == s.seite[i]);  // niemand kommt über die Schlucht
            PRUEFE(q.x < s.torX(s.nr) || s.tor[s.nr][s.seite[i]]);
        }
        if (x.kampf != nr) {
            l.fertig = true;
            break;
        }
    }
    return l;
}
int main(int argc, char** argv) {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-3-4.json"), "3-4");
    for (size_t k = 0; k < p.kampf.size(); k++)
        if (p.kampf[k].spiel == SA::Schlacht) nr = int(k);
    PRUEFE(nr >= 0);
    const int runden = argc > 1 ? atoi(argv[1]) : 4;
    {
        puts("Aufteilung und Spiegel");
        Welt x = platz({0, 1, 2, 3}, Stufe::Mittel, 3);
        int s = 0;
        for (int i = 0; i < 4; i++) s += x.schlacht.seite[i];
        PRUEFE(s == 2 && x.schlacht.spiegel < 0);
        Welt y = platz({0, -1, -1, -1}, Stufe::Mittel, 3);
        PRUEFE(y.schlacht.spiegel == 0 && y.schlachtSeite(y.schlacht.ober) != y.schlachtSeite(y.sp[0].pos));
        // Steigt einer aus, springt der Oberwicht ein. Kommt er wieder, geht der Oberwicht
        x.sp[1].aktiv = x.sp[3].aktiv = false;
        x.tick({});
        PRUEFE(x.schlacht.spiegel >= 0);
        x.sp[1].aktiv = true;
        x.tick({}), x.tick({});
        PRUEFE(x.schlacht.spiegel < 0 && x.schlacht.seite[1] != x.schlacht.seite[0]);
    }
    {
        puts("Nur von drüben: Scheibe, Burg, Schneemann");
        Welt x = platz({0, 1, -1, -1}, Stufe::Leicht, 5, false);
        const int a = x.schlacht.seite[0], b = 1 - a;
        auto hin = [&](int i, V2 o) { x.sp[i].pos = o, x.sp[i].schub = {}; };
        const auto& l = x.schlacht;
        hin(0, V2{l.torX(0) - 3, l.mitte + (a ? 4.f : -4.f)}), hin(1, V2{l.ab + 1, l.mitte + (b ? 4.f : -4.f)});
        for (int t = 0; t < 4000 && !l.tor[0][b]; t++) {
            hin(1, V2{l.ab + 1, l.mitte + (b ? 4.f : -4.f)});
            for (auto& q : x.schlacht.burg) q.oben = false, q.t = -99, q.wichte = q.seite == b ? 0 : q.wichte;
            E4 e{};
            e[0].weg = norm(l.scheibe[size_t(b)].pos - x.sp[0].pos) * .3f, e[0].angriff = t % 24 < 14;
            x.tick(e);
        }
        PRUEFE(l.tor[0][b] && !l.tor[0][a]);  // wer links wirft, öffnet nur rechts
        x.schlacht.mann[1] = 400;
        x.sp[1].pos.x = x.sp[0].pos.x - 3;
        int t = 0;
        const V2 da = x.sp[0].pos;
        for (; t < 200 && l.mann[1] > 0; t++) {
            E4 e{};
            e[0].weg = norm(x.sp[1].pos - x.sp[0].pos) * .3f, e[0].angriff = t % 24 < 14;
            hin(0, da), x.tick(e);
        }
        printf("  Schneemann nach %d Takten befreit\n", t);
        PRUEFE(t < 120);
        for (t = 0; t < 60; t++) x.tick({});
        x.schlacht.mann[1] = 400;
        for (t = 0; t < 500 && l.mann[1] > 0; t++) {
            E4 e{};
            e[1].angriff = t % 14 < 5;
            x.tick(e);
        }
        printf("  Er strampelt sich in %d Takten frei\n", t);
        PRUEFE(t > 90 && t < 260);
    }
    {
        puts("Der Ball fliegt geradeaus: daneben gezielt trifft er nichts, genau gezielt trifft er");
        for (float neben : {0.f, .5f, -.5f}) {
            Welt x = platz({0, 1, -1, -1}, Stufe::Leicht, 5, false);
            auto& l = x.schlacht;
            const int a = l.seite[0], b = 1 - a;
            for (auto& q : l.burg) q.wichte = 0;
            for (auto& d : x.dinge)
                if (d.art == DA::Flocke) d.fertig = true;
            x.sp[0].pos = {l.torX(0) - 3, l.mitte + (a ? 4.f : -4.f)}, x.sp[1].pos.x = l.ab + 1;
            const V2 ort = x.sp[0].pos, d = norm(l.scheibe[size_t(b)].pos - ort);
            const float soll = std::atan2(d.x, d.z) + neben;
            int traf = 0;
            for (int t = 0; t < 500; t++) {
                E4 e{};
                e[0].weg = V2{std::sin(soll), std::cos(soll)} * .8f, e[0].angriff = t % 60 < 50;
                x.sp[0].pos = ort, x.tick(e);
                for (auto& q : x.ereignisse) traf += q.art == EA::SbScheibe;
            }
            printf("  %+.1f daneben: %d Treffer\n", neben, traf);
            PRUEFE(neben == 0 ? traf >= 3 : traf == 0);
        }
    }
    {
        puts("Schnell getippt: Kein Druck geht verloren, es wirft so schnell, wie es geht");
        for (int alle : {10, 14, 20}) {
            Welt x = platz({0, 1, -1, -1}, Stufe::Leicht, 5, false);
            int wurf = 0;
            for (int t = 0; t < 600; t++) {
                E4 e{};
                e[0].angriff = t % alle < 4, x.schlacht.mann[0] = 0;
                x.tick(e);
                for (auto& q : x.ereignisse) wurf += q.art == EA::SbWurf && int(q.wert) == 0;
            }
            printf("  alle %d Takte: %d Würfe in 10 s\n", alle, wurf);
            PRUEFE(wurf >= 22);
        }
    }
    {
        puts("Einer steht nur da, oder beide stehen auf derselben Seite: Der Oberwicht springt ein");
        for (int fall = 0; fall < 2; fall++) {
            Welt x = platz({0, 1, -1, -1}, Stufe::Mittel, 9);
            if (fall == 1) x.sp[1].pos.z = x.sp[0].pos.z, x.sp[1].pos.x = x.sp[0].pos.x - 1.2f;
            int t = 0;
            bool oberwicht = false;
            for (; t < 150 * 60 && x.kampf == nr; t++) {
                E4 e{};
                for (int i = 0; i <= fall; i++) e[i] = computerspieler(x, i, .65f);
                x.tick(e);
                oberwicht |= x.schlacht.spiegel >= 0;
            }
            printf("  Fall %d: %d s\n", fall, t / 60);
            PRUEFE(x.kampf != nr && (oberwicht || fall != 0));
        }
    }
    puts("\nComputerspieler: geschafft/Neustarts/Sekunden je Tor/Schneemänner/befreit/Wichte/Würfe/Flocken");
    const std::array<int, 4> teams[4] = {{0, -1, -1, -1}, {0, 1, -1, -1}, {0, 1, 2, -1}, {0, 1, 2, 3}};
    for (int st = 0; st < 4; st++)
        for (float k : {.35f, .65f, .95f}) {
            printf(" %d %.2f |", st, k);
            for (int n = 0; n < 4; n++) {
                int gut = 0, neu = 0, b[3]{}, mann = 0, frei = 0, wi = 0, wu = 0, fl = 0;
                for (int r = 0; r < runden; r++) {
                    auto h = teams[n];
                    if (!n) h[0] = r % 4;
                    const Lauf l = laufe(platz(h, Stufe(st), 100 + r * 17), k);
                    gut += l.fertig, neu += l.neu, mann += l.mann, frei += l.frei, wi += l.wichte, wu += l.geworfen,
                        fl += l.flocken;
                    for (int q = 0; q < 3; q++) b[q] += l.bis[q];
                    PRUEFE(l.fertig || st == 3 || k < .5f);
                }
                printf(" %d/%.1f/%d %d %d/%.1f/%.1f/%d/%d/%.1f |", gut, float(neu) / runden, b[0] / runden,
                       b[1] / runden, b[2] / runden, float(mann) / runden, float(frei) / runden, wi / runden,
                       wu / runden, float(fl) / runden);
            }
            puts("");
        }
    printf("Schneeballschlacht: %d Prüfungen, %d Fehler\n", geprueft, fehler);
    return fehler != 0;
}
