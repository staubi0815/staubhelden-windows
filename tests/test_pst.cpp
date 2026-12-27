// 9-4 „Pst!": Schäfchen im See und im Kampf, Kristalligel, Decke und Ochs am Berg. Aufruf: test_pst [messen [Runden [Stufe]]]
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
    static void hau(Welt& x, int i, int schaden, V2 d, int held, Ha art = Ha::Nah) { x.schadeGegner(i, schaden, d, 0, held, art); }
    static void betaeubt(Welt& x, int i) { x.betaeube(i, 20); }
    static void brennt(Welt& x, int i) { x.schadeGegner(i, 1, {}, 0, -1, Ha::Neben); }
    static Gefahr* ring(Welt& x, V2 o) { return x.gefahr(GF::Ring, o, o, 4.6f, .7f, 2, 34, 1, -1); }
    static void schlaf(Welt& x, int i) { x.einschlaefern(i, 200); }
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
    for (auto& p : x.sp) p.gelernt = p.computer = p.aktiv, p.wahl = int(saat % 3);
    return x;
}
static int zaehl(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
static int wegBei(V2 o) {
    int b = 0;
    for (size_t k = 0; k < plan.weg.size(); k++)
        if (laenge(plan.weg[k] - o) < laenge(plan.weg[size_t(b)] - o)) b = int(k);
    return b;
}
static void stelle(Welt& x, V2 o) {
    x.wegNr = wegBei(o), x.kampfZahl = 0;
    for (auto& k : plan.kampf) x.kampfZahl += k.f.mitte().x < o.x;
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) x.sp[size_t(i)].pos = x.sicher[size_t(i)] = o + V2{0, float(i) * .9f - 1.f};
}
static E4 rechner(const Welt& x, float k) {
    E4 e;
    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
    return e;
}
static void leer(Welt& x) {
    x.keinerKommt();
    for (auto& g : x.ge)
        if (!steht(g.art)) g.lebt = false;
}
static Welt imKampf(int k, int n, Stufe st, uint32_t saat) {
    Welt x = neu(n, st, saat);
    const V2 m = plan.kampf[size_t(k)].f.mitte();
    stelle(x, m), x.kampfZahl = k;
    for (int t = 0; t < 900 && !(x.kampf == k && x.wellenPause <= 0); t++) x.tick(E4{});
    return x;
}
static void see() {
    for (auto [von, bis] : {std::pair<float, float>{16, 36}, {123, 157.5f}, {266, 285}})
        for (int st = 0; st < STUFEN; st++)
            for (int n : {2, 4})
                for (float k : {.35f, 1.f}) {
                    int gut = 0, sek = 0, plumps = 0;
                    for (uint32_t saat = 1; saat <= 4; saat++) {
                        Welt x = neu(n, Stufe(st), saat);
                        stelle(x, {von, 2});
                        int t = 0;
                        for (; t < 60 * TAKT; t++) {
                            bool drueben = true;
                            for (auto& p : x.sp) drueben &= !p.aktiv || p.pos.x > bis;
                            if (drueben) break;
                            x.tick(rechner(x, k)), plumps += zaehl(x, EA::TeichPlumps);
                        }
                        gut += t < 60 * TAKT, sek += t / TAKT;
                    }
                    if (k < .5f || gut < 4) printf("See ab %.0f, Stufe %d, zu %d, können %.2f: %d von 4, %d s, plumps %.1f\n", double(von), st, n, double(k), gut, sek / 4, double(plumps) / 4);
                    PRUEFE(gut == 4, "See ab %.0f Stufe %d zu %d", double(von), st, n);
                }
    {  // wer darauf stehen bleibt oder darauf hüpft, fährt mit bis ans andere Ufer
        for (int huepft = 0; huepft < 2; huepft++) {
            Welt x = neu(2);
            stelle(x, {18, 2});
            const int k = 2;  // die ersten beiden Blätter sind Seerosen
            PRUEFE(plan.blatt[size_t(k)].schaf, "Blatt %d ist ein Schäfchen", k);
            for (auto& p : x.sp) p.computer = false;
            x.sp[0].pos = x.plan.blatt[size_t(k)].pos;
            int plumps = 0;
            for (int t = 0; t < 420 && x.sp[0].pos.x < 31.5f; t++) {
                E4 e{};
                e[0].hoch = huepft && t % 40 < 8;
                x.tick(e), plumps += zaehl(x, EA::TeichPlumps);
            }
            PRUEFE(x.sp[0].pos.x > 31.4f && !plumps, "mitgeritten, hüpft %d: bis %.1f, plumps %d", huepft, double(x.sp[0].pos.x), plumps);
        }
    }
}
// Nur diese beiden Gegner bleiben, nachkommende verschwinden sofort
static void nur(Welt& x, int a, int b = -1) {
    for (int i = 0; i < MAX_GEGNER; i++)
        if (i != a && i != b) x.ge[size_t(i)].lebt = false;
}
static void herde() {
    Welt x = imKampf(0, 2, Stufe::Mittel, 3);
    PRUEFE(x.kampf == 0, "Kampf 0");
    leer(x);
    const V2 m = plan.kampf[0].f.mitte();
    x.sp[0].pos = m + V2{-8, 0}, x.sp[1].pos = m + V2{-8, 6};
    const int i = Pruefer::neu(x, Art::Krieger, {63, 1});
    auto& g = x.ge[size_t(i)];
    int schlaeft = 0, los = 0, klingelt = 0;
    for (int t = 0; t < 14 * TAKT && !schlaeft; t++) {
        for (auto& p : x.sp) p.leben = 9, p.schutz = 5;
        g.pos = {63, 1}, g.z = g.traum ? g.z : GZ::Laeuft;
        nur(x, i), x.tick(E4{}), schlaeft += zaehl(x, EA::TraumSchlaeft), los += zaehl(x, EA::HerdeLos), klingelt += zaehl(x, EA::HerdeKlingelt);
    }
    PRUEFE(klingelt == 1 && los == 1 && schlaeft == 1 && g.z == GZ::Betaeubt && g.traum > 100, "die Herde schläfert ein: klingelt %d, los %d, schläft %d", klingelt, los, schlaeft);
    g.leben = g.maxLeben = 99;
    Pruefer::brennt(x, i);
    PRUEFE(g.traum > 0 && g.leben > 96, "Brennen weckt keinen: Traum %d, Leben %d", g.traum, g.leben);
    g.leben = 99;
    Pruefer::hau(x, i, 5, {1, 0}, 0);
    const int eins = 99 - g.leben;
    for (int t = 0; t < 40; t++) x.herde[0].s = -1, x.herde[0].t = 0, nur(x, i), x.tick(E4{});
    const int l = g.leben;
    g.z = GZ::Pause, g.t = 0, g.dauer = 90;
    Pruefer::hau(x, i, 5, {1, 0}, 0);
    PRUEFE(!g.traum && eins >= 2 * (l - g.leben) && l > g.leben, "der erste Schlag zählt doppelt: %d und %d", eins, l - g.leben);
}
static void zweiRinge() {  // zwei Igel schießen fast gleichzeitig: Jeder Ring trifft den Knochling dazwischen genau einmal
    Welt x = imKampf(0, 2, Stufe::Mittel, 3);
    leer(x);
    const int i = Pruefer::neu(x, Art::Krieger, {63, 1});
    auto& g = x.ge[size_t(i)];
    g.leben = g.maxLeben = 200;
    for (int k : {-1, 1})
        if (auto* f = Pruefer::ring(x, V2{63.f + 2.2f * k, 1})) f->stachel = true;
    for (int t = 0; t < 90; t++) {
        for (auto& p : x.sp) p.pos = {63, 9}, p.leben = 9, p.schutz = 5;
        g.pos = {63, 1}, g.z = GZ::Pause, g.t = 0, g.dauer = 90;
        nur(x, i), x.tick(E4{});
    }
    PRUEFE(200 - g.leben >= 8 && 200 - g.leben <= 14, "zwei Ringe, zwei Treffer: %d Schaden", 200 - g.leben);
}
static void igel() {
    for (int st = 0; st < STUFEN; st++) {
        Welt x = imKampf(1, 2, Stufe(st), 3);
        leer(x);
        const V2 m = plan.kampf[1].f.mitte();
        x.sp[0].computer = x.sp[1].computer = false, x.sp[0].pos = m + V2{-1.5f, 0}, x.sp[1].pos = m + V2{-9, 7};
        const int i = Pruefer::neu(x, Art::Igel, m), o = Pruefer::neu(x, Art::Krieger, m + V2{2.5f, 0});
        auto& g = x.ge[size_t(i)];
        g.z = x.ge[size_t(o)].z = GZ::Laeuft;
        x.tick(E4{});
        const int leben = g.leben;
        Pruefer::hau(x, i, 5, {1, 0}, 0);
        PRUEFE(g.leben == leben && zaehl(x, EA::IgelPieks) == 1 && g.z == GZ::Ansage && zaehl(x, EA::IgelRollt) == 1, "piekst und rollt sich ein, Stufe %d", st);
        Pruefer::betaeubt(x, i);
        PRUEFE(g.z == GZ::Ansage, "zusammengerollt wird er nicht schwindlig, sonst schösse er nie");
        int schuss = 0, freund = 0;
        x.sp[0].pos = m + V2{-7, 0};
        const int fl = x.ge[size_t(o)].leben;
        for (int t = 0; t < 200 && !schuss; t++) x.tick(E4{}), schuss += zaehl(x, EA::IgelSchiesst);
        for (int t = 0; t < 40; t++) x.sp[0].schutz = x.sp[1].schutz = 5, x.tick(E4{});
        freund = fl - x.ge[size_t(o)].leben;
        PRUEFE(schuss == 1 && igelNacktIst(g) && freund > 0, "Schuss %d, danach nackt %d, Freund verliert %d", schuss, igelNacktIst(g), freund);
        g.leben = g.maxLeben = 99;
        for (int n = 0; n < 2; n++) {
            const int vor = g.leben;
            Pruefer::hau(x, i, 5, {1, 0}, 0);
            PRUEFE(g.leben < vor && igelNacktIst(g), "nackt zählt Hieb %d, Stufe %d", n, st);
            for (int t = 0; t < 26; t++) x.sp[0].schutz = x.sp[1].schutz = 5, x.tick(E4{});
        }
        int wieder = 0;
        for (int t = 0; t < 400 && !wieder; t++) x.sp[0].schutz = x.sp[1].schutz = 5, x.tick(E4{}), wieder += zaehl(x, EA::IgelWieder);
        PRUEFE(wieder == 1 && igelStachlig(g), "die Stacheln wachsen nach");
        const int vor = g.leben;
        Pruefer::schlaf(x, i), Pruefer::hau(x, i, 5, {1, 0}, 0);
        PRUEFE(g.leben < vor, "schlafend piekst er nicht");
    }
    for (int st = 0; st < STUFEN; st++) {  // springt man, tun die Stacheln nichts. Bleibt man stehen, schon
        int traf[2] = {0, 0};
        for (int spr = 0; spr < 2; spr++) {
            Welt x = imKampf(1, 2, Stufe(st), 3);
            leer(x);
            const V2 m = plan.kampf[1].f.mitte();
            x.sp[0].computer = x.sp[1].computer = false, x.sp[0].pos = m + V2{-3, 0}, x.sp[1].pos = m + V2{-9, 7};
            const int i = Pruefer::neu(x, Art::Igel, m);
            x.ge[size_t(i)].z = GZ::Laeuft;
            Pruefer::hau(x, i, 5, {1, 0}, 0);
            int seit = -1;
            for (int t = 0; t < 160; t++) {
                E4 e{};
                if (x.ge[size_t(i)].zahl == 3 && seit < 0) seit = t;
                e[0].hoch = spr && seit >= 0 && t - seit < 14;
                x.sp[1].schutz = 5;
                const int vor = x.sp[0].schutz;
                nur(x, i), x.tick(e), traf[spr] += x.sp[0].schutz > vor;  // auf Leicht tut nicht jeder Treffer weh
            }
        }
        PRUEFE(traf[0] > 0 && traf[1] == 0, "Stufe %d: stehend %d, springend %d", st, traf[0], traf[1]);
    }
    for (int st = 0; st < STUFEN; st++) {
        int gut = 0, sek = 0;
        for (uint32_t saat = 1; saat <= 6; saat++) {
            Welt x = imKampf(1, 2, Stufe(st), saat);
            leer(x);
            for (int q = 0; q < 2; q++) Pruefer::neu(x, Art::Igel, plan.kampf[1].f.mitte() + V2{q ? 6.f : -6.f, -4});
            int t = 0;
            for (; t < 90 * TAKT; t++) {
                bool lebt = false;
                for (auto& g : x.ge) lebt |= g.lebt && g.art == Art::Igel;
                if (!lebt) break;
                for (int i = 0; i < 2; i++) x.sp[size_t(i)].schutz = 5;
                x.tick(rechner(x, .6f));
            }
            gut += t < 90 * TAKT, sek += t / TAKT;
        }
        printf("Igel Stufe %d: %d von 6, %d s\n", st, gut, sek / 6);
        PRUEFE(gut == 6, "Igel Stufe %d", st);
    }
}
static Welt vorDecke(int n, Stufe st, uint32_t saat) {
    Welt x = neu(n, st, saat);
    stelle(x, {166, 2});
    return x;
}
static void decke() {
    {  // allein geht es nur ein Stück, losgelassen rutscht sie zurück
        Welt x = vorDecke(2, Stufe::Mittel, 3);
        for (auto& p : x.sp) p.computer = false;
        x.sp[0].pos = plan.zwei[0].griff[0], x.sp[1].pos = {164, 4};
        int spannt = 0;
        E4 e{};
        e[0].hilf = e[0].sprung = true, e[0].weg = {1, 0};
        for (int t = 0; t < 400; t++) x.tick(e), spannt += zaehl(x, EA::DeckeSpannt);
        PRUEFE(!x.zwei[0].offen && spannt >= 1 && x.decke.s[0] < DK_SPANNT + .2f && x.decke.s[0] > 1.5f, "einer allein: %.1f m, spannt %d", double(x.decke.s[0]), spannt);
        for (int t = 0; t < 300; t++) x.tick(E4{});
        PRUEFE(x.decke.s[0] < .1f && x.decke.wer[0] < 0, "losgelassen rutscht sie zurück: %.1f", double(x.decke.s[0]));
    }
    for (int st = 0; st < STUFEN; st++)
        for (int art = 0; art < 3; art++)  // 0 alle Computer, 1 ein Mensch zieht am oberen Zipfel, 2 der Mensch tut nichts
            for (int n : {2, 4}) {
                int gut = 0, sek = 0;
                for (uint32_t saat = 1; saat <= 3; saat++) {
                    Welt x = vorDecke(n, Stufe(st), saat);
                    if (art) x.sp[0].computer = false;
                    if (art == 1) x.sp[0].pos = plan.zwei[0].griff[0] + V2{-.4f, 0};
                    if (art == 2) x.sp[0].pos = {164, 6};
                    int t = 0;
                    for (; t < 100 * TAKT && !x.zwei[0].offen; t++) {
                        E4 e = rechner(x, .7f);
                        if (art == 1) e[0] = Eingabe{}, e[0].hilf = e[0].sprung = true, e[0].weg = {t % 300 < 200 ? 1.f : 0.f, 0};
                        if (art == 2) e[0] = Eingabe{};
                        x.tick(e);
                    }
                    gut += x.zwei[0].offen, sek += t / TAKT;
                }
                if (!st || gut < 3) printf("Decke Stufe %d, Art %d, zu %d: %d von 3, %d s\n", st, art, n, gut, sek / 3);
                PRUEFE(gut == 3, "Decke Stufe %d, Art %d, zu %d", st, art, n);
            }
}
static Welt spiel(int n, Stufe st, uint32_t saat) {
    int platz = -1;
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Pst) platz = int(k);
    Welt x = neu(n, st, saat);
    stelle(x, plan.kampf[size_t(platz)].f.mitte() - V2{10, 0});
    for (int t = 0; t < 1200 && !(x.psLaeuft() && x.wellenPause <= 0); t++) x.tick(rechner(x, 1));
    return x;
}
static void messen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            if (nur >= 0 && st != nur) continue;
            for (float k : {.35f, .7f, 1.f}) {
                if (n < 2 && k < .5f) continue;
                int gut = 0, sek = 0, erwischt = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = spiel(n, Stufe(st), uint32_t(r) + 1);
                    PRUEFE(x.psLaeuft(), "Pst beginnt");
                    int t = 0;
                    for (; t < 60 * 420 && x.psLaeuft(); t++) x.tick(rechner(x, k)), erwischt += zaehl(x, EA::PsErwischt);
                    gut += t < 60 * 420, sek += t / 60;
                }
                printf("Pst Stufe %d, %d Helden, können %.2f: %d von %d, %d s, erwischt %.1f\n", st, n, double(k), gut, runden, sek / runden, double(erwischt) / runden);
                PRUEFE(gut == runden, "Pst Stufe %d, %d Helden, können %.2f hängt", st, n, double(k));
            }
        }
}
static void pst() {
    for (int st = 0; st < STUFEN; st++) {  // wer immer läuft, wird erwischt, aber nur bis zum letzten Kissen
        Welt x = spiel(1, Stufe(st), 3);
        x.sp[0].computer = false;
        const float m = x.feldMitte().x;
        int erwischt = 0;
        float weit = -99;
        E4 e{};
        e[0].weg = {1, 0};
        for (int t = 0; t < 1200 && !erwischt; t++) weit = x.sp[0].pos.x - m, x.tick(e), erwischt += zaehl(x, EA::PsErwischt);
        const float kissen = x.psKissen(weit);
        for (int t = 0; t < 60; t++) x.tick(E4{});
        PRUEFE(erwischt == 1 && std::fabs(x.sp[0].pos.x - m - kissen) < .4f, "Stufe %d: erwischt %d bei %.1f, liegt bei %.1f", st, erwischt, double(weit), double(x.sp[0].pos.x - m));
    }
    for (int k = 0; k < 3; k++) {  // R rennt. Am kleinen Controller rennt die linke Taste, Y am großen hilft nur
        Welt x = spiel(1, Stufe::Mittel, 3);
        x.sp[0].computer = false;
        for (int t = 0; t < 900 && x.pst.z != PS_SCHNARCHT; t++) x.tick(E4{});
        E4 e{};
        e[0].weg = {1, 0}, e[0].renn = k == 0, e[0].sprung = k == 1, e[0].hilf = k == 2;
        for (int t = 0; t < 12; t++) x.tick(e);
        PRUEFE(x.sp[0].rennt == (k < 2), "Taste %d: rennt %d", k, x.sp[0].rennt);
    }
    for (int rennt = 0; rennt < 2; rennt++)
        for (int st = 0; st < STUFEN; st++) {  // wer beim „Gleich" loslässt, wird nie erwischt, auch wer rennt
            Welt x = spiel(1, Stufe(st), 5);
            x.sp[0].computer = false;
            int erwischt = 0, t = 0;
            for (; t < 240 * TAKT && x.psLaeuft(); t++) {
                E4 e{};
                if (x.pst.z == PS_SCHNARCHT || (x.pst.z == PS_GLEICH && x.pst.zt < 20)) e[0].weg = {1, 0}, e[0].renn = rennt;
                x.tick(e), erwischt += zaehl(x, EA::PsErwischt);
            }
            PRUEFE(!erwischt && !x.psLaeuft(), "Stufe %d, rennt %d: erwischt %d, nach %d s", st, rennt, erwischt, t / TAKT);
        }
    for (int st = 0; st < STUFEN; st++)  // einer spielt, die anderen haben den Controller weggelegt: Es geht trotzdem zu Ende
        for (int n = 2; n <= 4; n++) {
            Welt x = spiel(n, Stufe(st), 4);
            for (int i = 1; i < n; i++) x.sp[size_t(i)].computer = false;
            int t = 0;
            for (; t < 700 * TAKT && x.psLaeuft(); t++) {
                E4 e = rechner(x, .8f);
                for (int i = 1; i < n; i++) e[size_t(i)] = Eingabe{};
                x.tick(e);
            }
            PRUEFE(!x.psLaeuft(), "Stufe %d zu %d: nur einer spielt, hängt nach %d s", st, n, t / TAKT);
        }
}
int main(int c, char** v) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("9-4");
    if (c > 1 && !strcmp(v[1], "messen")) return messen(c > 2 ? atoi(v[2]) : 6, c > 3 ? atoi(v[3]) : -1), fehler > 0;
    see(), herde(), zweiRinge(), igel(), decke(), pst();
    printf("Pst: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
