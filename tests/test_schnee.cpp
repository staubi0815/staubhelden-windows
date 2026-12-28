// Welt 3: Eis, Schneehaufen, Rutschrobbe, Schneewichte und die Schlittenfahrt in 3-1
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
static void leer(Welt& x) {
    for (auto& g : x.ge) g.lebt = false;
}
// Kampfplatz k, die erste Welle ist schon weggeräumt
static Welt platz(int k, std::array<int, 4> h, Stufe st, uint32_t saat) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = k;
    for (int t = 0; t < 600 && x.kampf != k; t++) {
        for (int i = 0; i < 4; i++) x.sp[i].pos = p.kampf[k].f.mitte() + V2{-2.f + i, 0};
        x.tick({});
    }
    PRUEFE(x.kampf == k);
    return x;
}
static Welt hang(std::array<int, 4> h, Stufe st, uint32_t saat) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr;
    for (int t = 0; t < 900 && x.kampf != nr; t++) {
        for (int i = 0; i < 4; i++) x.sp[i].pos = V2{p.kampf[nr].f.a.x + 5.f, p.kampf[nr].f.mitte().z - 1.5f + i};
        x.tick({});
    }
    PRUEFE(x.kampf == nr && x.spiel.art == SA::Schlitten);
    return x;
}
struct Lauf {
    int takte = 0, neu = 0, rums = 0, tore = 0, kugel = 0, sterne = 0, zusammen = 0, alle = 0;
    float nah = 99;
    bool unten = false;
};
static Lauf fahre(Welt x, float koennen, int hoechstens = 60 * 240) {
    Lauf l;
    for (; l.takte < hoechstens && !x.verloren; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv && koennen >= 0) e[i] = computerspieler(x, i, koennen);
        x.tick(e);
        if (x.kampf == nr && !x.schlitten.geplatzt) l.nah = std::min(l.nah, x.schlitten.abstand);
        for (auto& q : x.ereignisse) {
            l.neu += q.art == EA::Neustart, l.rums += q.art == EA::SchlRumst, l.tore += q.art == EA::SchlTorJa;
            l.kugel += q.art == EA::SchlKugel, l.sterne += q.art == EA::SternDa, l.alle += q.art == EA::SchlAlle;
            l.zusammen += q.art == EA::SchlTorJa && q.wert > 0;
        }
        for (int i = 0; i < 4 && x.kampf == nr; i++)
            if (x.sp[i].aktiv) PRUEFE(std::isfinite(x.sp[i].pos.x) && x.begehbar(x.sp[i].pos, .3f));
        if (x.kampf != nr) {
            l.unten = true;
            break;
        }
    }
    return l;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-3-1.json"), "3-1");
    for (int k = 0; k < int(p.kampf.size()); k++)
        if (p.kampf[k].spiel == SA::Schlitten) nr = k;
    PRUEFE(nr >= 0 && p.eis.size() > 3 && p.schneeAb < 0);
    puts("Auf Eis rutscht man weiter, auf Schnee bleibt man stehen");
    {
        float weg[2];
        for (int eis : {0, 1}) {
            Welt x;
            x.starteLevel(w, p, Stufe::Leicht, {0, -1, -1, -1}, 3);
            x.sp[0].pos = {eis ? 18.f : 2.f, 2};
            E4 e{};
            e[0].weg = {1, 0};
            for (int t = 0; t < 45; t++) x.tick(e);
            const float ab = x.sp[0].pos.x;
            for (int t = 0; t < 90; t++) x.tick({});
            weg[eis] = x.sp[0].pos.x - ab;
        }
        printf("  Schnee %.2f m, Eis %.2f m\n", weg[0], weg[1]);
        PRUEFE(weg[0] < .4f && weg[1] > .8f && weg[1] < 5);
    }
    puts("Ein kräftiger Schlag befördert einen Knochling kopfüber in den Haufen. Das zählt fürs dritte Ziel");
    {
        int drin = 0;
        for (int held : {0, 1, 2, 3}) {
            auto x = platz(0, {held, -1, -1, -1}, Stufe::Leicht, 4);
            leer(x);
            const Ding* h = nullptr;
            for (auto& d : x.dinge)
                if (d.art == DA::Schneehaufen && d.pos.x > 103 && d.pos.x < 105 && d.pos.z < 0) h = &d;
            const int g = x.erzeuge(Art::Knochling, h->pos + V2{0, 3.2f}, true);
            x.ge[g].z = GZ::Betaeubt, x.ge[g].dauer = 999, x.ge[g].leben = x.ge[g].maxLeben = 60;
            x.sp[0].pos = h->pos + V2{0, 4.4f}, x.sp[0].blick = {0, -1};
            const int vorher = x.gesammelt;
            for (int t = 0; t < 900 && x.gesammelt == vorher; t++) {
                E4 e{};
                if (laenge(x.ge[g].pos - x.sp[0].pos) > 2.2f) e[0].weg = norm(x.ge[g].pos - x.sp[0].pos);
                x.sp[0].leben = x.sp[0].maxLeben;
                e[0].angriff = t % 70 < 45;
                x.ge[g].leben = 60;
                x.tick(e);
            }
            drin += x.gesammelt == vorher + 1;
            for (int t = 0; t < 200; t++) x.tick({});
            PRUEFE(!x.ge[g].lebt || x.ge[g].steckt == 0);
        }
        printf("  %d von 4 Helden\n", drin);
        PRUEFE(drin >= 3);
    }
    puts("Mitten im Eisfels aus der Blase befreit: gleitet heraus, statt zu springen");
    {
        Welt x = platz(0, {0, -1, -1, -1}, Stufe::Leicht, 3);
        leer(x);
        int fels = -1;
        for (size_t k = 0; k < x.dinge.size(); k++)
            if (x.dinge[k].art == DA::Eisfels && x.begehbar(x.dinge[k].pos, .5f)) fels = int(k);
        PRUEFE(fels >= 0);
        if (fels >= 0) {
            const V2 o = x.dinge[size_t(fels)].pos;
            x.sp[0].pos = o + V2{.1f, 0};
            float weit = 0;
            for (int t = 0; t < 40; t++) {
                const V2 da = x.sp[0].pos;
                x.tick({});
                leer(x);
                weit = std::max(weit, laenge(x.sp[0].pos - da));
            }
            PRUEFE(weit < .6f);
            PRUEFE(laenge(x.sp[0].pos - o) > 1);
        }
    }
    puts("Rutschrobbe: saust, prallt ab, holt sich am Eisfels eine Beule, ein Schlag lenkt sie um");
    {
        int saust = 0, beule = 0, weh = 0;
        for (uint32_t s = 1; s <= 12; s++) {
            auto x = platz(0, {0, -1, -1, -1}, Stufe::Mittel, s);
            leer(x);
            const V2 fels{98, -1.6f};
            x.sp[0].pos = fels + V2{-2.2f, 0};
            const V2 hier = x.sp[0].pos;
            const int g = x.erzeuge(Art::Robbe, fels + V2{6.5f, 0}, true);
            for (int t = 0; t < 900; t++) {
                x.sp[0].pos = hier + V2{0, 0};
                x.sp[0].leben = x.sp[0].maxLeben;
                x.tick({});
                saust += gab(x, EA::RobbeLos), beule += gab(x, EA::RobbeBumm), weh += gab(x, EA::Schmerz);
                if (x.ge[g].lebt && x.ge[g].art == Art::Robbe) PRUEFE(x.begehbar(x.ge[g].pos, .2f));  // auf ihrem Platz kann längst jemand Neues hereinkommen
            }
        }
        printf("  %d mal gesaust, %d Beulen, %d Treffer\n", saust, beule, weh);
        PRUEFE(saust > 12 && beule > 5);
    }
    puts("Schneewichte klettern übereinander. Ein Schlag holt einen heraus, der kräftige wirft alle um");
    {
        auto x = platz(1, {0, -1, -1, -1}, Stufe::Leicht, 5);
        leer(x);
        x.sp[0].pos = {146, 9};
        for (int k = 0; k < 3; k++) x.erzeuge(Art::Wicht, {160.f + k * 1.5f, -2}, true);
        int turm = 0, t = 0;
        for (; t < 900 && turm < 3; t++) {
            x.sp[0].leben = x.sp[0].maxLeben;
            x.tick({});
            for (auto& g : x.ge)
                if (g.lebt && g.art == Art::Wicht) turm = std::max(turm, g.stapel);
        }
        printf("  Turm nach %.1f s\n", t / 60.f);
        PRUEFE(turm == 3);
        int i = -1;
        for (int k = 0; k < MAX_GEGNER; k++)
            if (x.ge[k].lebt && x.ge[k].stapel == 3) i = k;
        x.sp[0].pos = x.ge[i].pos + V2{-1.4f, 0}, x.sp[0].blick = {1, 0};
        bool purzelt = false;
        E4 e{};
        for (int t = 0; t < 40 && !purzelt; t++) {
            e[0].angriff = t < 3;
            x.tick(e), purzelt |= gab(x, EA::WichtPurzelt);
        }
        PRUEFE(purzelt && x.ge[i].stapel == 2);
    }
    puts("Springen wie zu Fuß: sofort, kurz, lang, doppelt, und in der Luft lenkt man");
    {
        const auto leer = [&](int st) {
            Welt x = hang({0, -1, -1, -1}, Stufe(st), 3);
            for (int t = 0; t < 400 && x.schlitten.tempo < 7; t++) x.tick({});
            x.schlitten.strecke.clear(), x.schlitten.tore.clear();
            return x;
        };
        const auto huepfe = [&](int haelt, int nochmal, float lenk) {  // wie hoch, wie lange, wie weit zur Seite
            Welt x = leer(1);
            const float z = x.schlitten.r[0].pos.z;
            std::array<float, 4> aus{};
            for (int t = 0; t < 90; t++) {
                E4 e{};
                e[0].hoch = t < haelt || (nochmal && t >= nochmal && t < nochmal + 12), e[0].weg = {0, lenk};
                x.schlitten.abstand = 12, x.tick(e);
                if (t == 1) aus[3] = x.sp[0].y;
                aus[0] = std::max(aus[0], x.sp[0].y), aus[1] += x.sp[0].y > 0;
                if (x.sp[0].y > 0) aus[2] = std::fabs(x.schlitten.r[0].pos.z - z);
            }
            return aus;
        };
        const auto kurz = huepfe(2, 0, 0), lang = huepfe(20, 0, 0), zwei = huepfe(14, 20, 0), quer = huepfe(20, 0, 1);
        printf("  kurz %.2f m, lang %.2f m, doppelt %.2f m, in der Luft %.2f m zur Seite\n", kurz[0], lang[0], zwei[0], quer[2]);
        PRUEFE(kurz[3] > .1f && lang[3] > .1f);  // sofort
        PRUEFE(lang[0] > 1.1f && kurz[0] < lang[0] - .3f && zwei[0] > lang[0] + .5f && zwei[1] > lang[1] + 12);
        PRUEFE(quer[2] > 1);
        for (int st = 0; st < 4; st++)  // auch wenn gleich ein Stamm kommt, springt er sofort, nicht erst später
            for (float vorher : {.15f, .3f, .45f, .55f}) {
                Welt x = leer(st);
                auto& s = x.schlitten;
                for (auto& r : s.r) r.wackelt = r.schutz = 0;
                s.strecke.push_back({SD::Stamm, {s.r[0].pos.x + s.tempo * vorher, x.feldMitte().z}});
                int rums = 0;
                bool sofort = false;
                for (int t = 0; t < 70; t++) {
                    E4 e{};
                    e[0].hoch = t < 20;
                    s.abstand = 12, x.tick(e), rums += gab(x, EA::SchlRumst);
                    if (t == 1) sofort = x.sp[0].y > .1f;
                }
                if (!sofort || (rums && vorher < .5f)) printf("  Stufe %d, %.2f s vorher: sofort %d, Rums %d\n", st, vorher, sofort, rums);
                PRUEFE(sofort && (!rums || vorher > .5f));
            }
        int heil[2]{};  // mit dem zweiten Sprung geht es sogar über einen Felsen, mit einem nie
        for (int doppelt = 0; doppelt < 2; doppelt++)
            for (int vor = 15; vor <= 45; vor += 3) {
                Welt x = leer(1);
                auto& s = x.schlitten;
                s.strecke.push_back({SD::Fels, {s.r[0].pos.x + s.tempo * float(vor) / 60, s.r[0].pos.z}});
                int rums = 0;
                for (int t = 0; t < 90; t++) {
                    E4 e{};
                    e[0].hoch = t < 14 || (doppelt && t > 15 && t < 30);
                    s.abstand = 12, x.tick(e), rums += gab(x, EA::SchlRumst);
                }
                heil[doppelt] += !rums;
            }
        printf("  über den Felsen: einfach %d, doppelt %d von 11 Zeitpunkten\n", heil[0], heil[1]);
        PRUEFE(!heil[0] && heil[1] >= 2);
    }
    puts("Wer gar nichts tut, kommt nicht heil unten an, auch auf Leicht nicht");
    for (int st = 0; st < 2; st++)
        for (uint32_t s = 1; s <= 4; s++) PRUEFE(fahre(hang({0, -1, -1, -1}, Stufe(st), s), -1).neu > 0);
    puts("Computerspieler auf dem Schlitten: unten/Neustarts/Sekunden/Rumser/Tore/verschluckt/kleinster Vorsprung");
    for (int st = 0; st < 4; st++)
        for (float koennen : {-1.f, .2f, .6f, 1.f}) {
            printf("  %d %4.1f |", st, koennen);
            for (int n = 1; n <= 4; n++) {
                int gut = 0;
                float neu = 0, zeit = 0, rums = 0, tore = 0, kugel = 0, nah = 0;
                for (uint32_t s = 1; s <= 8; s++) {
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[i] = int(i + s) % 4;
                    auto l = fahre(hang(h, Stufe(st), s * 7 + n), koennen);
                    gut += l.unten, neu += l.neu, zeit += l.takte / 60.f, rums += l.rums, tore += l.tore,
                        kugel += l.kugel, nah += l.nah;
                    if (st < 2 && koennen > .5f) PRUEFE(l.unten);
                }
                printf(" %d/%.1f/%3.0f/%4.1f/%4.1f/%3.1f/%2.0f |", gut, neu / 8, zeit / 8, rums / 8, tore / 8,
                       kugel / 8, nah / 8);
            }
            puts("");
        }
    printf("Schnee: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
