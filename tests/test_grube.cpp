// 9-3 „Die Grube": Loren, Weichen, Fracht, Karrenmaulwurf und Berta. Aufruf: test_grube [messen [Runden [Stufe]] | spur [Saat [Stufe]]]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
namespace sim {
struct Pruefer {
    static int neu(Welt& x, Art a, V2 o) { return x.erzeuge(a, o); }
    static void hau(Welt& x, int i, int schaden, V2 d, int held) { x.schadeGegner(i, schaden, d, 0, held, Ha::Nah); }
    static void klingt(Welt& x, int k, int held) { x.btKlingt(k, held); }
    static void vonVorn(Welt& x) { x.btStarten(); }
    static void wandelt(Welt& x) { x.bossZustand(BZ::Wandel, 60); }
    static void graebt(Welt& x) { x.boss.angriff = 4, x.bossZustand(BZ::Angriff, 9999); }
};
}  // namespace sim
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
static LevelPlan lade(const std::string& n) { return LevelPlan::lade(lies("data/level-" + n + ".json"), n); }
static Welt neu(int n, Stufe st = Stufe::Mittel, uint32_t saat = 7) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = int((uint32_t(i) + saat) % HELDEN);
    x.starteLevel(werte, plan, st, h, saat);
    for (auto& p : x.sp) p.gelernt = p.aktiv, p.wahl = int(saat % 3);
    return x;
}
static int zaehl(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
static void stelle(Welt& x, int wegNr, int kampf, V2 o) {
    x.wegNr = wegNr, x.kampfZahl = kampf;
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) x.sp[size_t(i)].pos = o + V2{0, float(i) * .9f - 1.f}, x.imFeld(x.sp[size_t(i)].pos, .5f);
}
static int wegBei(V2 o) {
    int b = 0;
    for (size_t k = 0; k < plan.weg.size(); k++)
        if (laenge(plan.weg[k] - o) < laenge(plan.weg[size_t(b)] - o)) b = int(k);
    return b;
}

static const int BOSSPLATZ = 4;
static Welt vorKampf(int k, int n, Stufe st = Stufe::Mittel, uint32_t saat = 7) {
    Welt x = neu(n, st, saat);
    stelle(x, wegBei(plan.kampf[size_t(k)].f.mitte()), k, plan.kampf[size_t(k)].f.mitte() + V2{0, 4});
    return x;
}
static void leer(Welt& x) {
    for (auto& g : x.ge) g.lebt = false;
}
struct Lauf {
    bool fertig = false;
    int t = 0, steckt = 0, klingt = 0, rums = 0, blasen = 0, neu = 0, hilft = 0, trifft = 0;
};
static Lauf kampf(int n, int st, float k, uint32_t saat, int faul = 0, bool spur = false) {
    Welt x = vorKampf(BOSSPLATZ, n, Stufe(st), saat);
    for (auto& p : x.sp) p.computer = p.aktiv;
    Lauf l;
    for (; l.t < 6 * 60 * TAKT; l.t++) {
        E4 e{};
        for (int i = faul; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
        for (int i = 0; i < faul; i++) x.sp[size_t(i)].leben = std::max(x.sp[size_t(i)].leben, 5), x.sp[size_t(i)].computer = false;
        x.tick(e);
        l.steckt += zaehl(x, EA::BtSteckt), l.klingt += zaehl(x, EA::BtKlingt), l.rums += zaehl(x, EA::BtRums), l.blasen += zaehl(x, EA::Blase), l.neu += zaehl(x, EA::Neustart), l.hilft += zaehl(x, EA::BtHilft), l.trifft += zaehl(x, EA::BtTrifft);
        if (spur)
            for (auto& q : x.ereignisse)
                if (q.art >= EA::BtKlingt && q.art <= EA::BtHoch) printf("%5.1f s Ereignis %d wert %.1f  Leben %d/%d Zustand %d Angriff %d Klang %d bei %.1f/%.1f\n", double(l.t) / TAKT, int(q.art) - int(EA::BtKlingt), double(q.wert), x.boss.leben, x.boss.maxLeben, int(x.boss.z), x.boss.angriff, x.berta.klang, double(q.pos.x), double(q.pos.z));
        if (zaehl(x, EA::BossFrei)) {
            l.fertig = true;
            break;
        }
    }
    return l;
}
static void messen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 2; n <= 4 && (nur < 0 || nur == st); n++)
            for (float k : {.35f, .7f, 1.f}) {
                Lauf s;
                int gut = 0;
                for (int r = 0; r < runden; r++) {
                    const Lauf l = kampf(n, st, k, uint32_t(r * 17 + 3));
                    gut += l.fertig, s.t += l.t, s.steckt += l.steckt, s.klingt += l.klingt, s.rums += l.rums, s.blasen += l.blasen, s.neu += l.neu, s.hilft += l.hilft, s.trifft += l.trifft;
                }
                const double f = 1. / runden;
                printf("Stufe %d zu %d k %.2f: fertig %d/%d, %4.0f s, geklingelt %.1f, gesteckt %.1f, Rums %.1f, überfahren %.1f, Blasen %.1f, neu %.1f, Glühwurm %.1f\n", st, n, double(k), gut, runden, f * s.t / TAKT, f * s.klingt, f * s.steckt, f * s.rums, f * s.trifft, f * s.blasen, f * s.neu, f * s.hilft);
            }
}
static void loren() {
    {  // wer auf dem Gleis stehen bleibt, wird platt. Vorher klingelt es
        Welt x = neu(2);
        stelle(x, wegBei({19, 2}), 0, {19, 2});
        int klingelt = 0, rollt = 0, platt = 0, weg = 0, vorher = 0;
        for (int t = 0; t < 25 * TAKT; t++) {
            for (auto& p : x.sp) p.leben = 9, p.pos.x = 19;
            x.tick(E4{});
            klingelt += zaehl(x, EA::LoreKlingelt), rollt += zaehl(x, EA::LoreRollt), platt += zaehl(x, EA::LorePlatt), weg += zaehl(x, EA::LoreWeg), vorher += zaehl(x, EA::LoreRollt) && !klingelt;
        }
        PRUEFE(klingelt >= 3 && rollt >= 3 && weg >= 2 && !vorher && platt >= 4, "Loren: klingelt %d, rollt %d, weg %d, platt %d", klingelt, rollt, weg, platt);
    }
    {  // im Kampf rollen sie Knochlinge platt, und ohne Kampf ist dort Ruhe
        Welt x = vorKampf(2, 2);
        int platt = 0;
        for (int t = 0; t < 60 * TAKT; t++) {
            for (auto& p : x.sp) p.leben = 9, p.pos = {t / 300 % 2 ? 206.f : 192.f, p.pos.z};  // mal hüben, mal drüben: Sie kommen hinterher, quer übers Gleis
            x.tick(E4{});
            for (auto& q : x.ereignisse) platt += q.art == EA::LorePlatt && q.wert < 0;
        }
        PRUEFE(platt > 1, "Loren rollen Knochlinge platt (%d)", platt);
        Welt y = neu(2);
        int fern = 0;
        for (int t = 0; t < 900; t++) {
            y.sp[0].pos = y.sp[1].pos = {60, 0};
            y.tick(E4{});
            for (auto& q : y.ereignisse) fern += q.art == EA::LoreKlingelt && q.wert > 1.5f && y.kampf < 0;
        }
        PRUEFE(!fern, "vor dem Kampf ist es still (%d)", fern);
    }
    for (int ab = 0; ab < 3; ab++) {  // der Hebel legt die Weiche um, bei 2 erst, wenn die Lore schon rollt
        Welt x = vorKampf(2, 2);
        const int k = 4;
        const auto& q = plan.gleis[size_t(k)];
        for (int t = 0; t < 10 * TAKT && x.kampf < 0; t++) x.tick(E4{});
        leer(x);
        PRUEFE(x.kampf == 2 && q.weiche, "Kampf %d", x.kampf);
        int klackt = 0, weg = 0, blind = 0;
        V2 wo;
        for (int t = 0; t < 30 * TAKT && !weg; t++) {
            for (auto& p : x.sp) p.leben = 9;
            x.sp[1].pos = plan.kampf[2].f.mitte() + V2{9, 6};
            x.sp[0].pos = q.hebel + V2{.2f, .5f}, x.sp[0].z = SZ::Frei;
            E4 e{};
            e[0].sprung = ab == 1 ? t == 120 : ab == 2 && !klackt && x.gleis[size_t(k)].s > 1;
            x.tick(e);
            if (const auto& g = x.gleis[size_t(k)]; g.s > .5f && g.s < q.lang(g.fest) - .5f)  // wo sie rollt, liegt auch die Bahn am Boden
                blind += std::none_of(x.gf.begin(), x.gf.end(), [&](auto& f) { return f.lebt && f.lore == k + 1 && f.drin(q.ort(g.s, g.fest), .1f); });
            klackt += zaehl(x, EA::WeicheKlackt);
            for (auto& r : x.ereignisse)
                if (r.art == EA::LoreWeg && int(r.wert) == k) weg++, wo = r.pos;
        }
        PRUEFE(weg == 1 && klackt == (ab > 0) && !blind && laenge(wo - (ab ? q.c : q.b)) < 1, "Weiche %d: klackt %d, ohne Bahn %d, kommt an bei %.1f/%.1f", ab, klackt, blind, double(wo.x), double(wo.z));
    }
}
static Welt anDerLore(int n, Stufe st, uint32_t saat) {
    Welt x = neu(n, st, saat);
    stelle(x, wegBei(plan.zwei[0].griff[0]) - 1, 2, plan.zwei[0].griff[0] + V2{-3, 0});
    return x;
}
static void fracht() {
    for (int halten = 0; halten < 2; halten++) {  // einer fährt. Hält niemand die Weiche, plumpst er ins Heu und kommt zurück
        Welt x = anDerLore(2, Stufe::Mittel, 3);
        x.sp[1].computer = false;
        int rein = 0, los = 0, falsch = 0, heu = 0, richtig = 0, rums = 0, steht = 0;
        for (int t = 0; t < 30 * TAKT && !rums && steht < 1; t++) {
            E4 e{};
            if (t < 5) x.sp[0].pos = x.frOrt(0) + V2{0, 1};
            e[0].sprung = t == 6;
            if (halten) {
                x.sp[1].pos = x.frHebel(0, std::min(2, x.fracht.weiche)) + V2{0, .5f}, e[1].sprung = true;
            } else
                x.sp[1].pos = plan.zwei[0].griff[0] + V2{-4, 3};
            x.tick(e);
            rein += zaehl(x, EA::FrachtRein), los += zaehl(x, EA::FrachtLos), falsch += zaehl(x, EA::FrachtFalsch), heu += zaehl(x, EA::FrachtHeu), richtig += zaehl(x, EA::FrachtRichtig), rums += zaehl(x, EA::FrachtRums), steht += zaehl(x, EA::FrachtSteht);
        }
        if (halten) PRUEFE(rein == 1 && los == 1 && richtig == 3 && rums == 1 && !falsch && x.zwei[0].offen, "mit Freund: rein %d los %d richtig %d rums %d", rein, los, richtig, rums);
        else PRUEFE(rein == 1 && falsch == 1 && heu == 1 && steht == 1 && !x.zwei[0].offen && x.fracht.wer < 0, "ohne Freund: falsch %d heu %d steht %d", falsch, heu, steht);
    }
    for (int n = 2; n <= 4; n++)  // Computerfreunde: allein, mit einem Menschen, der nichts tut, der einsteigt oder am Hebel steht
        for (int art = 0; art < 4; art++) {
            int gut = 0, sek = 0;
            for (uint32_t saat = 1; saat <= 4; saat++) {
                Welt x = anDerLore(n, Stufe(saat % 4), saat);
                for (auto& p : x.sp) p.computer = p.aktiv;
                x.sp[0].computer = !art;
                int t = 0;
                for (; t < 120 * TAKT && !x.zwei[0].offen; t++) {
                    E4 e{};
                    for (int i = 0; i < n; i++) e[size_t(i)] = x.sp[size_t(i)].computer ? computerspieler(x, i, .7f) : Eingabe{};
                    if (art == 2 && x.fracht.wer < 0) {
                        const V2 d = x.frOrt(0) - x.sp[0].pos;
                        if (laenge(d) > 1.2f) e[0].weg = norm(d);
                        else e[0].sprung = t % 20 < 3;
                    }
                    if (art == 3) {
                        const V2 d = x.frHebel(0, std::min(2, x.fracht.z == FR_ROLLT ? x.fracht.weiche : 0)) + V2{0, .5f} - x.sp[0].pos;
                        if (laenge(d) > .5f) e[0].weg = norm(d);
                        else e[0].sprung = true;
                    }
                    x.tick(e);
                }
                gut += x.zwei[0].offen, sek += t / TAKT;
            }
            printf("Fracht zu %d, Mensch %d: %d von 4, %d s\n", n, art, gut, sek / 4);
            PRUEFE(gut == 4, "Fracht zu %d, Art %d", n, art);
        }
}
static void maulwurf() {
    for (int st = 0; st < STUFEN; st++) {  // von vorn prallt alles ab. Er rennt los, kippt um, dann zählt jeder Treffer
        Welt x = vorKampf(1, 1, Stufe(st));
        for (int t = 0; t < 10 * TAKT && x.kampf < 0; t++) x.tick(E4{});
        leer(x);
        x.sp[0].computer = false, x.sp[0].pos = plan.kampf[1].f.mitte() + V2{-7, 0};
        const int i = Pruefer::neu(x, Art::Maulwurf, plan.kampf[1].f.mitte() + V2{1, 0});
        auto& g = x.ge[size_t(i)];
        g.z = GZ::Laeuft, g.blick = {-1, 0};
        x.tick(E4{});
        const int leben = g.leben;
        Pruefer::hau(x, i, 5, {1, 0}, 0);
        PRUEFE(g.leben == leben && zaehl(x, EA::KarreKlonk) == 1, "von vorn prallt es ab");
        Pruefer::hau(x, i, 5, {-1, 0}, 0);
        PRUEFE(g.leben < leben, "von hinten zählt es");
        g.leben = g.maxLeben;
        int scharrt = 0, los = 0, kippt = 0, traf = 0;
        for (int t = 0; t < 12 * TAKT && !kippt; t++) {
            if (los) x.sp[0].pos.z = plan.kampf[1].f.mitte().z + 3;
            x.sp[0].schutz = 0;
            x.tick(E4{}), scharrt += zaehl(x, EA::KarreScharrt), los += zaehl(x, EA::KarreLos), kippt += zaehl(x, EA::KarreKippt), traf += x.sp[0].leben < x.sp[0].maxLeben;
        }
        PRUEFE(scharrt >= 1 && los == 1 && kippt == 1 && !traf, "ausgewichen: scharrt %d, los %d, kippt %d, traf %d", scharrt, los, kippt, traf);
        Pruefer::hau(x, i, 5, g.blick * -1.f, 0);
        PRUEFE(g.leben < g.maxLeben, "umgekippt zählt es auch von vorn");
        g.leben = g.maxLeben = 99;
        for (int n = 0; n < 2; n++) {  // auch wer langsam haut, trifft ihn noch
            for (int t = 0; t < 40; t++) x.sp[0].schutz = 5, x.tick(E4{});
            const int vorher = g.leben;
            Pruefer::hau(x, i, 5, g.blick * -1.f, 0);
            PRUEFE(g.leben < vorher && !karreVorn(g), "Hieb %d nach 40 Takten Pause, Stufe %d", n + 2, st);
        }
    }
    for (int st = 0; st < STUFEN; st++) {
        int gut = 0, sek = 0;
        for (uint32_t saat = 1; saat <= 6; saat++) {
            Welt x = vorKampf(1, 2, Stufe(st), saat);
            for (int t = 0; t < 10 * TAKT && x.kampf < 0; t++) x.tick(E4{});
            leer(x);
            for (int q = 0; q < 2; q++) Pruefer::neu(x, Art::Maulwurf, plan.kampf[1].f.mitte() + V2{q ? 6.f : -6.f, -4});
            int t = 0;
            for (; t < 120 * TAKT; t++) {
                bool da = false;
                for (auto& g : x.ge) da |= g.lebt && g.art == Art::Maulwurf;
                if (!da) break;
                E4 e;
                for (int i = 0; i < 2; i++) x.sp[size_t(i)].schutz = 5, x.sp[size_t(i)].computer = true, e[size_t(i)] = computerspieler(x, i, .6f);
                x.tick(e);
            }
            gut += t < 120 * TAKT, sek += t / TAKT;
        }
        printf("Karrenmaulwürfe Stufe %d: %d von 6, %d s\n", st, gut, sek / 6);
        PRUEFE(gut == 6, "Karrenmaulwürfe Stufe %d", st);
    }
}
static Welt vorBerta(int n, Stufe st, uint32_t saat) {
    Welt x = vorKampf(BOSSPLATZ, n, st, saat);
    for (int t = 0; t < 20 * TAKT && !(x.boss.art == BA::Berta && x.boss.z == BZ::Laeuft); t++) x.tick(E4{});
    return x;
}
static void berta() {
    for (int k = 0; k < BT_GLOCKEN; k++)  // sie fährt zur Glocke, bohrt sich fest, und die Glocke ist verbogen
        for (int st = 0; st < STUFEN; st++) {
            Welt x = vorBerta(2, Stufe(st), uint32_t(k + 2));
            PRUEFE(x.boss.art == BA::Berta && x.boss.z == BZ::Laeuft, "Berta ist da");
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = plan.kampf[BOSSPLATZ].f.mitte() + V2{i ? 2.f : -2.f, 7.5f};
            Pruefer::klingt(x, k, 0);
            int steckt = 0, t = 0, trifft = 0;
            for (; t < 8 * TAKT && !steckt; t++) {
                for (auto& p : x.sp) p.leben = 9;
                x.tick(E4{}), steckt += zaehl(x, EA::BtSteckt), trifft += zaehl(x, EA::BtTrifft);
            }
            PRUEFE(steckt == 1 && x.btSteckt() && x.boss.z == BZ::Wanken && x.boss.lohn && x.berta.glocke[size_t(k)].verbogen > 0, "Glocke %d Stufe %d: steckt %d nach %d", k, st, steckt, t);
            const int nr = x.boss.teil[0], leben = x.boss.leben;
            Pruefer::hau(x, nr, 10, {0, -1}, 0);
            const int fest = leben - x.boss.leben;
            int frei = 0;
            for (int u = 0; u < 10 * TAKT && !frei; u++) {
                for (auto& p : x.sp) p.leben = 9;
                x.tick(E4{}), frei += zaehl(x, EA::BtFrei);
            }
            const int l2 = x.boss.leben;
            x.ge[size_t(nr)].z = GZ::Pause;
            Pruefer::hau(x, nr, 10, {0, -1}, 0);
            PRUEFE(frei == 1 && fest > 2 * (l2 - x.boss.leben), "festgebohrt tut es mehr weh: %d statt %d, frei %d", fest, l2 - x.boss.leben, frei);
            Pruefer::klingt(x, k, 0);
            PRUEFE(x.berta.klang != k, "verbogen klingt sie dumpf");
        }
    {  // läutet es, während sie sich verwandelt, fährt sie danach hin
        Welt x = vorBerta(2, Stufe::Mittel, 5);
        for (int t = 0; t < 20 * TAKT && x.boss.z != BZ::Laeuft; t++) x.tick(E4{});
        Pruefer::wandelt(x), Pruefer::klingt(x, 1, 0);
        int gehoert = 0, steckt = 0;
        for (int t = 0; t < 15 * TAKT && !steckt; t++) {
            for (auto& p : x.sp) p.leben = 9;
            x.tick(E4{}), gehoert += zaehl(x, EA::BtHoert), steckt += zaehl(x, EA::BtSteckt);
        }
        PRUEFE(gehoert && steckt == 1 && x.berta.steckt == 1, "beim Verwandeln überhört: gehört %d, steckt %d", gehoert, x.berta.steckt);
    }
    {  // nach einer Niederlage liegen keine alten Glocken herum
        Welt x = vorBerta(2, Stufe::Mittel, 3);
        x.tick(E4{}), Pruefer::vonVorn(x), x.tick(E4{});
        int haufen = 0;
        for (auto& g : x.ge)
            for (int k = 0; k < BT_GLOCKEN; k++) haufen += g.lebt && g.art == Art::Haufen && laenge(g.pos - x.btGlocke(k)) < .3f;
        PRUEFE(haufen == BT_GLOCKEN, "%d Glockenkörper", haufen);
    }
    for (float weg : {.45f, .8f, 1.7f, 2.9f})
    for (int k = 0; k < 2; k++) {  // sie steht dicht an derselben Wand und fährt schräg an
        Welt x = vorBerta(2, Stufe::Mittel, 3);
        for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = plan.kampf[BOSSPLATZ].f.mitte() + V2{i ? 2.f : -2.f, 7.5f};
        x.ge[size_t(x.boss.teil[0])].pos = x.btGlocke(1 - k) + V2{0, weg};
        Pruefer::klingt(x, k, 0);
        int steckt = 0, rums = 0;
        for (int t = 0; t < 8 * TAKT && !steckt; t++) {
            for (auto& p : x.sp) p.leben = 9;
            x.tick(E4{}), steckt += zaehl(x, EA::BtSteckt), rums += zaehl(x, EA::BtRums);
        }
        PRUEFE(steckt == 1 && !rums, "flach an Glocke %d aus %.1f m: steckt %d, rums %d", k, double(weg), steckt, rums);
    }
    for (int spaet : {5, 60}) {  // im Tunnel geläutet: Sie gräbt bis zur Glocke
        Welt x = vorBerta(2, Stufe::Mittel, 3);
        for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = plan.kampf[BOSSPLATZ].f.mitte() + V2{i ? 2.f : -2.f, 7.5f};
        x.ge[size_t(x.boss.teil[0])].pos = x.btGlocke(3) + V2{-3, 2};
        Pruefer::graebt(x);
        int steckt = 0, t = 0;
        for (; t < 6 * TAKT && !steckt; t++) {
            if (t == spaet) Pruefer::klingt(x, 0, 0);
            for (auto& p : x.sp) p.leben = 9;
            x.tick(E4{}), steckt += zaehl(x, EA::BtSteckt);
        }
        PRUEFE(steckt == 1 && x.berta.steckt == 0, "Tunnel, geläutet bei %d: steckt %d nach %d", spaet, steckt, t);
    }
    for (int h = 0; h < HELDEN; h++)  // A an der Glocke läutet auch, wenn er Berta anvisiert
        for (float weit : {1.f, 1.6f, 2.2f}) {
            Welt x;
            std::array<int, 4> wer{h, -1, -1, -1};
            x.starteLevel(werte, plan, Stufe::Leicht, wer, 5);
            x.sp[0].gelernt = true;
            const V2 bm = plan.kampf[BOSSPLATZ].f.mitte();
            stelle(x, wegBei(bm), BOSSPLATZ, bm);
            for (int t = 0; t < 20 * TAKT && !(x.boss.art == BA::Berta && x.boss.z == BZ::Laeuft); t++) x.tick(E4{});
            int klingt = 0;
            x.sp[0].pos = x.btGlocke(2) + V2{weit, .3f}, x.sp[0].anvisiert = x.boss.teil[0];
            for (int t = 0; t < 50 && !klingt; t++) {
                x.sp[0].leben = 9, x.sp[0].schutz = 5;
                E4 e{};
                e[0].angriff = t < 3;
                x.tick(e), klingt += zaehl(x, EA::BtKlingt);
            }
            PRUEFE(klingt == 1, "Held %d läutet aus %.1f m", h, weit);
        }
    {  // A an der Glocke läutet
        Welt x = vorBerta(1, Stufe::Leicht, 4);
        int klingt = 0;
        for (int t = 0; t < 200 && !klingt; t++) {
            x.sp[0].leben = 9, x.sp[0].pos = x.btGlocke(2) + V2{1, 0}, x.sp[0].blick = {-1, 0};
            E4 e{};
            e[0].angriff = t % 20 < 4;
            x.tick(e), klingt += zaehl(x, EA::BtKlingt);
        }
        PRUEFE(klingt == 1, "mit A geläutet (%d)", klingt);
    }
    for (int st = 0; st < 3; st++) {
        const Lauf l = kampf(2, st, st > 1 ? 1.f : .7f, 5);
        PRUEFE(l.fertig && l.steckt > 0, "Stufe %d: %d s, gesteckt %d, neu %d", st, l.t / TAKT, l.steckt, l.neu);
    }
    const Lauf f = kampf(2, 0, .7f, 9, 1);
    PRUEFE(f.fertig, "Einer tut nichts: %d s, gesteckt %d, Glühwurm %d", f.t / TAKT, f.steckt, f.hilft);
}
int main(int c, char** v) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("9-3");
    if (c > 1 && !strcmp(v[1], "spur")) return kampf(2, c > 3 ? atoi(v[3]) : 1, .7f, uint32_t(c > 2 ? atoi(v[2]) : 3), 0, true), 0;
    if (c > 1 && !strcmp(v[1], "messen")) return messen(c > 2 ? atoi(v[2]) : 4, c > 3 ? atoi(v[3]) : -1), 0;
    loren(), fracht(), maulwurf(), berta();
    printf("Grube: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
