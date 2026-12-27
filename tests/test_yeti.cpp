// 3-5: Glockenspiel und Brummelyeti
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, geprueft = 0, spielNr = -1, bossNr = -1;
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
static Welt platz(int nr, std::array<int, 4> h, Stufe st, uint32_t saat) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr;
    for (auto& q : x.sp) q.computer = q.aktiv;
    const auto& f = p.kampf[size_t(nr)].f;
    for (int t = 0; t < 900 && x.kampf != nr; t++) {
        for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = V2{f.a.x + 3.f, f.mitte().z - 1.5f + i};
        x.tick({});
    }
    for (int t = 0; t < 300 && x.wellenPause > 0; t++) x.tick({});
    PRUEFE(x.kampf == nr);
    return x;
}
struct Lied {
    bool fertig = false;
    int takte = 0, ton = 0, genau = 0, weg = 0, nochmal = 0, wichte = 0;
    std::array<int, 4> punkte{};
};
static Lied spiele(Welt x, float koennen, int hoechstens = 60 * 60 * 6) {
    Lied l;
    for (; l.takte < hoechstens; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, koennen);
        x.tick(e);
        for (auto& q : x.ereignisse) {
            if (q.art == EA::GsTon) (q.nach.x == 4 ? l.wichte : q.nach.x == 2 ? l.genau : l.ton)++;
            l.weg += q.art == EA::GsVerpasst, l.nochmal += q.art == EA::GsNochmal;
        }
        for (int i = 0; i < 4 && x.kampf == spielNr; i++)
            if (x.sp[size_t(i)].aktiv) PRUEFE(x.begehbar(x.sp[size_t(i)].pos, .3f));
        if (x.kampf != spielNr) {
            l.fertig = true;
            break;
        }
    }
    return l;
}
int main(int argc, char** argv) {
    const int viel = argc > 1 ? std::max(1, atoi(argv[1])) : 2;
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-3-5.json"), "3-5");
    for (size_t k = 0; k < p.kampf.size(); k++) {
        if (p.kampf[k].spiel == SA::Glocken) spielNr = int(k);
        if (p.kampf[k].boss == BA::Brummelyeti) bossNr = int(k);
    }
    {  // Noten: jede erreichbar, das Lied vollständig, alle haben etwas zu tun
        for (int st = 0; st < STUFEN; st++)
            for (int n = 1; n <= 4; n++) {
                Welt x = platz(spielNr, {0, n > 1 ? 1 : -1, n > 2 ? 2 : -1, n > 3 ? 3 : -1}, Stufe(st), 5);
                for (int s = 0; s < 3; s++) {
                    x.glocken.eis = 3 - s;
                    x.glocken.pause = 1;
                    x.tick({});
                    auto& l = x.glocken;
                    int melodie = 0, je[4] = {};
                    float zuletzt[4] = {-1e6f, -1e6f, -1e6f, -1e6f};
                    int wo[4] = {-1, -1, -1, -1};
                    for (auto& k : l.note) {
                        melodie += !k.stimme;
                        if (k.wer < 0) continue;
                        PRUEFE(k.wer < n);
                        je[k.wer]++;
                        if (wo[k.wer] >= 0)
                            PRUEFE(laenge(x.glockenOrt(wo[k.wer]) - x.glockenOrt(k.ton)) <=
                                   (k.wann - zuletzt[k.wer]) / 60 * 4.9f);
                        wo[k.wer] = k.ton, zuletzt[k.wer] = float(k.wann);
                    }
                    PRUEFE(melodie == (s == 0 ? 26 : s == 1 ? 25 : 51));
                    const int dauer = int(l.lang * l.schlag / 60);
                    for (int i = 0; i < n; i++) PRUEFE(je[i] >= (s == 2 ? 14 : 7));
                    printf("  Stufe %d, %d Helden, Strophe %d: %2d s, %2zu Töne, für die Helden %2d (%d %d %d %d)\n", st, n,
                           s + 1, dauer, l.note.size(), l.soll, je[0], je[1], je[2], je[3]);
                }
            }
    }
    {  // zu früh, genau, zu spät, daneben
        Welt x = platz(spielNr, {0, -1, -1, -1}, Stufe::Mittel, 3);
        while (x.glocken.pause) x.tick({});
        size_t erste = 0;
        while (x.glocken.note[erste].wer < 0) erste++;
        const auto k = x.glocken.note[erste];
        auto schlag = [&](Welt y, int wann, V2 wo) {
            while (y.glocken.t < wann - 1) y.sp[0].pos = wo, y.tick({});
            E4 e{};
            e[0].angriff = true;
            y.sp[0].pos = wo;
            y.tick(e);
            return y;
        };
        const V2 da = x.glockenOrt(k.ton);
        PRUEFE(schlag(x, k.wann, da).glocken.note[erste].z == 2);
        PRUEFE(schlag(x, k.wann + 14, da).glocken.note[erste].z == 1);
        PRUEFE(schlag(x, k.wann - 30, da).glocken.note[erste].z == 0);
        PRUEFE(gab(schlag(x, k.wann, da + V2{0, -5}), EA::GsKlonk));
        Welt y = x;
        while (y.glocken.t < k.wann + 40) y.tick({});
        PRUEFE(y.glocken.note[erste].z == 3 && y.sp[0].punkte == 0);
        // auf Leicht genügt Daraufstehen
        Welt z = platz(spielNr, {0, -1, -1, -1}, Stufe::Leicht, 3);
        while (z.glocken.pause) z.tick({});
        erste = 0;
        while (z.glocken.note[erste].wer < 0) erste++;
        while (z.glocken.t < z.glocken.note[erste].wann + 8) z.sp[0].pos = z.glockenOrt(z.glocken.note[erste].ton), z.tick({});
        PRUEFE(z.glocken.note[erste].z == 1);
    }
    for (int st = 0; st < STUFEN; st++)
        for (float k : {.3f, .6f, .95f})
            for (int n : {1, 2, 4}) {
                Lied a;
                int fertig = 0;
                for (int v = 0; v < viel; v++) {
                    Lied l = spiele(platz(spielNr, {v % 4, n > 1 ? (v + 1) % 4 : -1, n > 2 ? (v + 2) % 4 : -1,
                                                   n > 3 ? (v + 3) % 4 : -1},
                                          Stufe(st), uint32_t(v * 7 + 1)),
                                    k);
                    fertig += l.fertig, a.takte += l.takte, a.ton += l.ton, a.genau += l.genau, a.weg += l.weg;
                    a.nochmal += l.nochmal, a.wichte += l.wichte;
                }
                PRUEFE(fertig == viel || st == 3);
                printf("  Lied Stufe %d Können %.2f %d Helden: %3d s, getroffen %2d %% (genau %2d %%), noch einmal %.1f\n", st,
                       k, n, a.takte / 60 / viel, 100 * (a.ton + a.genau) / std::max(1, a.ton + a.genau + a.weg),
                       100 * a.genau / std::max(1, a.ton + a.genau + a.weg), double(a.nochmal) / viel);
            }
    {  // Abenteuer: zweimal ins Feuer, dann K.O. In der letzten Runde fällt der Zapfen einer Wolke, die man über ihn führt
        Welt x = platz(bossNr, {0, -1, -1, -1}, Stufe::Mittel, 3);
        x.sp[0].computer = false;
        while (x.boss.z != BZ::Laeuft) x.tick({});
        auto rein = [&] {  // lockt ihn in ein brennendes Feuer
            for (auto& d : x.dinge)
                if (d.art == DA::Feuerschale && !d.nr) {
                    x.ge[size_t(x.boss.teil[0])].pos = d.pos + V2{d.pos.x < x.feldMitte().x ? 5.f : -5.f, 0};
                    const V2 o = d.pos + V2{d.pos.x < x.feldMitte().x ? -1.6f : 1.6f, 0};
                    x.bossTest(0);
                    x.tick({});
                    for (int t = 0; t < 500 && !gab(x, EA::YetiSchmilzt); t++) x.sp[0].pos = o, x.sp[0].leben = 6, x.sp[0].schutz = 9, x.tick({});
                    return gab(x, EA::YetiSchmilzt);
                }
            return false;
        };
        PRUEFE(x.aufgabe() == ZS::Feuer);
        const int voll = x.boss.leben;
        PRUEFE(rein() && x.zielFertig() == 1 && x.boss.z == BZ::Luecke && x.boss.leben == voll);
        PRUEFE(rein() && x.boss.z == BZ::Wanken && x.yeti.masse < .01f);
        for (int r = 1; r < 3; r++) {
            x.bossTest();
            for (int t = 0; t < 900 && (x.boss.phase < r || x.boss.z != BZ::Laeuft); t++) x.sp[0].leben = 6, x.tick({});
            PRUEFE(x.boss.phase == r && x.boss.z == BZ::Laeuft);
        }
        PRUEFE(x.aufgabe() == ZS::Zapfen);
        int gelb = 0, da = 0;
        for (int t = 0; t < 900 && x.aufgabe() == ZS::Zapfen; t++) {
            const auto& q = x.yeti.wolke[0];
            const V2 g = x.ge[size_t(x.boss.teil[0])].pos;
            x.sp[0].pos = g + (q.da() ? norm(g - q.pos) : V2{0, 1}) * 3.f, x.sp[0].leben = 6, x.sp[0].schutz = 9;
            x.tick({});
            da += q.da(), gelb += !x.zielOrte().empty() && x.zielOrte()[0].jetzt;
        }
        PRUEFE(da > 20 && gelb > 20 && x.zielFertig() == 1 && x.aufgabe() == ZS::Feuer && !x.yeti.wolke[0].da());
        PRUEFE(std::none_of(x.dinge.begin(), x.dinge.end(), [](auto& d) { return d.art == DA::Feuerschale && !d.nr; }));  // erst muss jemand eines anzünden
        PRUEFE(!x.zielOrte().empty() && x.zielOrte()[0].jetzt);
        // Wer mit der Wolke stehen bleibt, bekommt den Zapfen selbst ab
        x.zielNeu();
        bool faellt = false;
        for (int t = 0; t < 700 && !faellt; t++) {
            x.ge[size_t(x.boss.teil[0])].pos = x.feldMitte() + V2{10, 0}, x.sp[0].pos = x.feldMitte() + V2{-10, 0}, x.sp[0].leben = 6;
            x.tick({});
            for (auto& f : x.gf) faellt |= f.lebt && f.zapfen && f.von < 0 && f.r > 1.2f;
        }
        PRUEFE(faellt && x.zielFertig() == 0);
    }
    {  // Arena: ohne Panzer. Rollt in ein Feuer: aller Schnee weg, er wankt, das Feuer ist eine Weile aus
        Welt x = platz(bossNr, {0, -1, -1, -1}, Stufe::Mittel, 3);
        while (x.boss.z != BZ::Laeuft) x.tick({});
        x.boss.panzer.offen = true;
        int schale = -1;
        for (size_t k = 0; k < x.dinge.size(); k++)
            if (x.dinge[k].art == DA::Feuerschale) schale = int(k);
        PRUEFE(schale >= 0);
        const V2 f = x.dinge[size_t(schale)].pos;
        x.bossTest(0);
        bool weg = false;
        for (int t = 0; t < 700 && !weg; t++) {
            auto& g = x.ge[size_t(x.boss.teil[0])];
            if (t < 2) g.pos = f + V2{-7, 0};
            x.sp[0].pos = f + V2{1.6f, 0}, x.sp[0].leben = 6;
            x.tick({});
            weg = gab(x, EA::YetiSchmilzt);
        }
        PRUEFE(weg && x.yeti.masse < .01f && x.boss.z == BZ::Wanken && x.boss.lohn && x.dinge[size_t(schale)].nr > 0);
        for (int t = 0; t < 60 * 13; t++) x.sp[0].leben = 6, x.tick({});
        PRUEFE(x.dinge[size_t(schale)].nr == 0);  // in der ersten Hälfte geht es von allein wieder an
        x.bossTest();
        for (int t = 0; t < 185; t++) x.sp[0].leben = 6, x.tick({});
        PRUEFE(x.boss.phase == 1 && x.dinge[size_t(schale)].nr > 0);
        E4 e{};  // jetzt muss jemand Y halten
        for (int t = 0; t < 200 && x.dinge[size_t(schale)].nr; t++) {
            x.sp[0].pos = f + V2{1.5f, 0}, x.sp[0].leben = 6, x.sp[0].schutz = 9, x.sp[0].z = SZ::Frei;
            e[0].sprung = t > 1;
            x.tick(e);
        }
        PRUEFE(x.dinge[size_t(schale)].nr == 0);
    }
    for (int st = 0; st < STUFEN; st++)
        for (float k : {.3f, .6f, .95f})
            for (int n : {1, 2, 4}) {
                int gut = 0, takte = 0, neu = 0, schmilzt = 0, feuer = 0, schmerz = 0;
                std::array<int, 4> kam{};
                for (int v = 0; v < viel * 2; v++) {
                    Welt x = platz(bossNr, {v % 4, n > 1 ? (v + 1) % 4 : -1, n > 2 ? (v + 2) % 4 : -1,
                                            n > 3 ? (v + 3) % 4 : -1},
                                   Stufe(st), uint32_t(v * 13 + 5));
                    for (int t = 0; t < 60 * 60 * 5 && !x.verloren; t++) {
                        E4 e{};
                        for (int i = 0; i < 4; i++)
                            if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), takte++;
                        for (auto& q : x.ereignisse) {
                            neu += q.art == EA::Neustart, schmilzt += q.art == EA::YetiSchmilzt;
                            feuer += q.art == EA::YetiFeuer, schmerz += q.art == EA::Schmerz;
                            if (q.art == EA::BossAnsage) kam[size_t(q.wert)]++;
                        }
                        if (x.boss.art == BA::Brummelyeti && x.boss.z != BZ::Befreit) {
                            const auto& g = x.ge[size_t(x.boss.teil[0])];
                            PRUEFE(std::isfinite(g.pos.x) && x.begehbar(g.pos, .3f));
                        }
                        if (gab(x, EA::BossFrei)) {
                            gut++;
                            break;
                        }
                    }
                }
                printf("  Yeti Stufe %d Können %.2f %d Helden: %d von %d, %3d s, neu %.1f, geschmolzen %.1f, Feuer %.1f, "
                       "Treffer %.1f, Angriffe %d %d %d %d\n",
                       st, k, n, gut, viel * 2, takte / 60 / viel / 2, neu * .5 / viel, schmilzt * .5 / viel, feuer * .5 / viel,
                       schmerz * .5 / viel, kam[0], kam[1], kam[2], kam[3]);
            }
    printf("%d Prüfungen, %d Fehler\n", geprueft, fehler);
    return fehler ? 1 : 0;
}
