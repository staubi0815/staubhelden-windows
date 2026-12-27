// 8-1 „Von Blatt zu Blatt": Seerosen, Blattwippe, Stammkrokodil und Froschmaul. Aufruf: test_moor [messen [Runden [Stufe]]]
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
    static void betaeube(Welt& x, int i, int d) { x.betaeube(i, d); }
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
static int wegBei(V2 o) {
    int b = 0;
    for (size_t k = 0; k < plan.weg.size(); k++)
        if (laenge(plan.weg[k] - o) < laenge(plan.weg[size_t(b)] - o)) b = int(k);
    return b;
}
static int plaetzeVor(float x) {
    int n = 0;
    for (auto& k : plan.kampf) n += k.f.mitte().x < x;
    return n;
}
static void stelle(Welt& x, V2 o) {
    x.wegNr = wegBei(o), x.kampfZahl = plaetzeVor(o.x);
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) x.sp[size_t(i)].pos = x.sicher[size_t(i)] = o + V2{0, float(i) * .9f - 1.f};
}
// ---------- Seerosen ----------
static void seerosen() {
    PRUEFE(plan.ufer >= 5 && plan.blatt.size() > 12, "Netz: %d Ufer, %d Blätter", plan.ufer, int(plan.blatt.size()));
    for (int st = 0; st < STUFEN; st++) {
        Welt x = neu(2, Stufe(st));
        stelle(x, {47, 2});
        x.sp[1].pos = {47, 6};
        const auto& b = plan.blatt[0];
        x.sp[0].pos = b.pos;
        int taucht = 0, wackelt = 0, plumps = 0, spuckt = 0, t = 0, da = 0;
        const int leben = x.sp[0].leben;
        for (; t < 10 * TAKT && !spuckt; t++) {
            x.tick(E4{});
            if (zaehl(x, EA::BlattWackelt)) wackelt = t;
            if (zaehl(x, EA::BlattTaucht)) taucht = t;
            if (zaehl(x, EA::TeichPlumps)) plumps = t;
            spuckt += zaehl(x, EA::TeichSpuckt);
        }
        PRUEFE(wackelt && taucht > wackelt + 50 && plumps > taucht && plumps < taucht + 20, "Stufe %d: wackelt %d, taucht %d, plumpst %d", st, wackelt, taucht, plumps);
        for (; t < 14 * TAKT && x.hopser.fliegt[0]; t++) x.tick(E4{});
        PRUEFE(plan.uferBei(x.sp[0].pos) >= 0 && x.sp[0].leben == leben && x.sp[0].z == SZ::Frei, "Stufe %d: Nach dem Froschmaul steht er bei %.1f/%.1f", st, x.sp[0].pos.x, x.sp[0].pos.z);
        for (t = 0; t < 4 * TAKT && x.blatt[0].weg > 0; t++) x.tick(E4{});
        PRUEFE(x.blattBei(b.pos) == 0, "Das Blatt kommt nicht wieder");
        // Mit Blüte sinkt nie eines
        x.sp[0].pos = plan.blatt[2].pos;
        for (t = 0; t < 12 * TAKT; t++) x.tick(E4{}), da += zaehl(x, EA::TeichPlumps);
        PRUEFE(!da && x.sicher[0].x > 58, "Von der Blüte gefallen");
    }
    // Von der Blüte aus geht es dorthin zurück und nicht ans Ufer
    Welt x = neu(2);
    stelle(x, {47, 2});
    x.sp[0].pos = plan.blatt[2].pos;
    for (int t = 0; t < 30; t++) x.tick(E4{});
    x.sp[0].pos = plan.blatt[2].pos + V2{0, 3.4f};
    for (int t = 0; t < 3 * TAKT; t++) x.tick(E4{});
    PRUEFE(laenge(x.sp[0].pos - plan.blatt[2].pos) < 1.4f, "Der Frosch spuckt ihn nach %.1f/%.1f", x.sp[0].pos.x, x.sp[0].pos.z);
    // Jeder Held kommt mit Laufen und einem Sprung über jede Lücke, ohne Doppelsprung
    for (int h = 0; h < HELDEN; h++)
        for (size_t a = 0; a < plan.blatt.size(); a++)
            for (size_t b = 0; b < plan.blatt.size(); b++) {
                if (a == b || plan.netz[a][b] != 1) continue;
                Welt y = neu(2, Stufe::Leicht, uint32_t(h));
                stelle(y, plan.blatt[a].pos);
                const V2 d = norm(plan.blatt[b].pos - plan.blatt[a].pos);
                y.sp[0].pos = plan.blatt[a].pos - d * .6f, y.sp[1].pos = plan.blatt[a].pos - d * .9f;
                bool da = false;
                for (int t = 0; t < 90 && !da && !y.nass[0]; t++) {
                    E4 e{};
                    const V2 z = plan.blatt[b].pos - y.sp[0].pos;
                    e[0].weg = laenge(z) > .2f ? norm(z) : V2{};
                    e[0].hoch = y.sp[0].z == SZ::Luft || (y.imTeich(y.sp[0].pos + d * .4f) && y.blattBei(y.sp[0].pos + d * .4f) < 0);
                    y.tick(e);
                    da = y.sp[0].z == SZ::Frei && y.blattBei(y.sp[0].pos) == int(b);
                }
                PRUEFE(da, "%s springt nicht von Blatt %d auf %d", h < 5 ? "Held" : "", int(a), int(b));
            }
}
// Computerfreunde kommen über jeden Teich, auch mit einem Menschen, der schon drüben steht
static void hinueber() {
    struct Teich { V2 von, nach; };
    for (const Teich q : {Teich{{47.4f, 2}, {68, 2}}, Teich{{91.6f, 2}, {120.4f, 1}}, Teich{{251, 3}, {287, 3}}})
        for (int st = 0; st < STUFEN; st++)
            for (int n = 2; n <= 4; n++)
                for (int mensch = 0; mensch < 2; mensch++) {
                    Welt x = neu(n, Stufe(st), uint32_t(n + st));
                    stelle(x, q.von);
                    x.kampfZahl = int(plan.kampf.size());  // hier wird nicht gekämpft
                    for (int i = mensch; i < n; i++) x.sp[size_t(i)].computer = true;
                    if (mensch) x.sp[0].pos = q.nach;
                    int plumps = 0, t = 0;
                    auto fertig = [&] {
                        for (int i = 0; i < n; i++)
                            if (x.sp[size_t(i)].pos.x < q.nach.x - 3) return false;
                        return true;
                    };
                    for (; t < 60 * TAKT && !fertig(); t++) {
                        E4 e{};
                        for (int i = mensch; i < n; i++) e[size_t(i)] = computerspieler(x, i, .6f);
                        x.tick(e), plumps += zaehl(x, EA::TeichPlumps);
                    }
                    PRUEFE(fertig(), "Teich bei %.0f, Stufe %d, %d Helden, Mensch %d: nach 60 s nicht drüben, %d-mal hineingefallen", q.von.x, st, n, mensch, plumps);
                    if (!fertig() && getenv("SPUR"))
                        for (int i = 0; i < n; i++) printf("    Held %d bei %.1f/%.1f, z %d, Blatt %d, Weg %d\n", i, x.sp[size_t(i)].pos.x, x.sp[size_t(i)].pos.z, int(x.sp[size_t(i)].z), x.blattBei(x.sp[size_t(i)].pos), x.wegNr);
                    PRUEFE(plumps <= 3 * n, "Teich bei %.0f, Stufe %d, %d Helden, Mensch %d: %d-mal hineingefallen", q.von.x, st, n, mensch, plumps);
                    if (getenv("SPUR")) printf("Teich %.0f Stufe %d zu %d Mensch %d: %.1f s, %d Plumpser\n", q.von.x, st, n, mensch, float(t) / TAKT, plumps);
                }
}
// ---------- Blattwippe ----------
static void wippe() {
    for (int k = 0; k < int(plan.zwei.size()); k++) {
        const auto& q = plan.zwei[size_t(k)];
        for (int n = 2; n <= 4; n++)
            for (int mensch = 0; mensch < (n > 2 ? 4 : 3); mensch++) {  // 0 nur Computer, 1 Mensch steht tief, 2 Mensch springt aufs hohe Ende, 3 Mensch steht nur herum
                Welt x = neu(n, Stufe::Mittel, uint32_t(n + k));
                stelle(x, q.griff[0] - V2{7, 0});
                for (int s = 0; s < k; s++) x.zwei[size_t(s)].offen = true;
                for (int i = mensch > 0; i < n; i++) x.sp[size_t(i)].computer = true;
                int fliegt = 0, t = 0;
                for (; t < 90 * TAKT && !x.zwei[size_t(k)].offen; t++) {
                    E4 e{};
                    for (int i = mensch > 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .6f);
                    if (mensch) {
                        auto& p = x.sp[0];
                        const bool drueben = p.pos.x > q.ort.x;
                        const V2 z = (drueben ? q.griff[1] : mensch == 1 ? q.griff[0] : mensch == 2 ? q.wippe() : q.griff[0] + V2{-2, 4}) - p.pos;
                        if (laenge(z) > .4f) e[0].weg = norm(z);
                        if (drueben && laenge(z) < 1) e[0].hilf = true;
                        if (!drueben && mensch == 2 && laenge(z) < .6f) e[0].hoch = t % 50 < 12;
                    }
                    x.tick(e), fliegt += zaehl(x, EA::WippeFliegt);
                }
                PRUEFE(x.zwei[size_t(k)].offen && fliegt >= 1, "Wippe %d zu %d, Mensch %d: %d Flüge, %d s", k, n, mensch, fliegt, t / TAKT);
                if (mensch < 3) PRUEFE(t < 25 * TAKT, "Wippe %d zu %d, Mensch %d: erst nach %d s", k, n, mensch, t / TAKT);
            }
        Welt x = neu(2);  // allein auf dem hohen Ende passiert nichts, und einfach darüberlaufen zählt nicht
        stelle(x, q.griff[0] - V2{7, 0});
        for (int s = 0; s < k; s++) x.zwei[size_t(s)].offen = true;
        x.sp[1].pos = q.griff[0];
        int fliegt = 0;
        for (int t = 0; t < 3 * TAKT; t++) {
            E4 e{};
            x.sp[0].pos = q.wippe();
            x.tick(e), fliegt += zaehl(x, EA::WippeFliegt);
        }
        PRUEFE(!fliegt, "Die Wippe schleudert ohne Sprung");
    }
}
// ---------- Stammkrokodil ----------
static Welt mitKroko(int n, int st, int& g) {
    Welt x = neu(n, Stufe(st));
    x.kampfZahl = x.kampf = 1, x.wellenPause = 0;
    x.warteschlange.clear();
    const V2 m = plan.kampf[1].f.mitte();
    for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = m + V2{-4, float(i) * 3 - 3};
    g = Pruefer::neu(x, Art::Kroko, m + V2{2, 0});
    x.ge[size_t(g)].z = GZ::Laeuft, x.ge[size_t(g)].blick = {-1, 0};
    return x;
}
static void krokodil() {
    for (int st = 0; st < STUFEN; st++) {
        int g = 0;
        Welt x = mitKroko(2, st, g);
        int rollt = 0, zu = 0, haelt = 0, los = 0, t = 0;
        for (; t < 40 * TAKT && !zu; t++) {
            for (auto& p : x.sp) p.leben = 9;
            if (x.ge[size_t(g)].z != GZ::Ansage) x.sp[0].pos = x.ge[size_t(g)].pos + x.ge[size_t(g)].blick * (rollt ? 2.4f : 5.5f);
            x.sp[1].pos = plan.kampf[1].f.mitte() + V2{-9, 8};
            x.tick(E4{}), rollt += zaehl(x, EA::KrokoRollt), zu += zaehl(x, EA::KrokoZu);
        }
        PRUEFE(rollt && zu, "Stufe %d: rollt %d, schnappt %d", st, rollt, zu);
        auto& k = x.ge[size_t(g)];
        const int offen = k.dauer;
        PRUEFE(krokoFest(k) && offen >= 100, "Stufe %d: Das Maul ist nur %d Takte zu", st, offen);
        x.sp[0].pos = krokoMaul(k) + k.blick * .4f, x.sp[0].z = SZ::Frei, x.sp[0].t = 0;
        int los2 = 0;
        for (t = 0; t < 10 * TAKT && !los; t++) {
            for (auto& p : x.sp) p.leben = 9;
            E4 e{};
            e[0].hilf = t > 2;
            x.tick(e), haelt += zaehl(x, EA::KrokoHaelt), los += zaehl(x, EA::KrokoLos);
            if (t == 30) {
                PRUEFE(k.zahl == 4 && krokoHaelt(k) > 2, "Stufe %d: hält nicht zu, zahl %d", st, k.zahl);
                const int vor = k.leben;
                Pruefer::hau(x, g, 3, k.blick, 1);
                PRUEFE(vor - k.leben >= 6, "Stufe %d: Ein Dreier richtet zugehalten nur %d an", st, vor - k.leben);
                Pruefer::betaeube(x, g, 100);
                PRUEFE(k.zahl == 4 && k.z == GZ::Pause, "Betäuben reißt das Maul los");
            }
            los2 = t;
        }
        PRUEFE(haelt == 1 && los == 1 && los2 > 170 && los2 < 340, "Stufe %d: gehalten %d, los nach %d", st, haelt, los2);
        PRUEFE(x.sp[0].leben == 9, "Das Losreißen tut weh");
    }
    {  // immer wieder loslassen und neu zupacken: Irgendwann zappelt es sich trotzdem los
        int g = 0, los = 0, t = 0;
        Welt x = mitKroko(2, 1, g);
        auto& k = x.ge[size_t(g)];
        k.z = GZ::Pause, k.zahl = 3, k.t = 0, k.dauer = 120, k.frist = 0;
        x.sp[1].pos = plan.kampf[1].f.mitte() + V2{-9, 8};
        x.sp[0].pos = krokoMaul(k) + k.blick * .4f, x.sp[0].z = SZ::Frei, x.sp[0].t = 0;
        for (; t < 20 * TAKT && !los; t++) {
            for (auto& p : x.sp) p.leben = 9;
            E4 e{};
            e[0].hilf = t % 20 < 15;
            x.tick(e), los += zaehl(x, EA::KrokoLos);
        }
        PRUEFE(los == 1, "Mit Loslassen und Zupacken hängt das Krokodil ewig fest");
    }
    // Drüberspringen hilft gegen die Rolle, stehen bleiben nicht
    for (int springt = 0; springt < 2; springt++) {
        int treffer = 0, mal = 0;
        for (uint32_t s = 0; s < 6; s++) {
            int g = 0;
            Welt x = mitKroko(2, 1, g);
            x.sp[1].pos = plan.kampf[1].f.mitte() + V2{-10, 9};
            bool rollt = false;
            for (int t = 0; t < 20 * TAKT && !(rollt && x.ge[size_t(g)].z != GZ::Ansage); t++) {
                auto& k = x.ge[size_t(g)];
                E4 e{};
                if (k.z == GZ::Ansage && k.zahl == 1) rollt = true;
                if (springt && k.rutscht) {
                    const float l = laenge(x.sp[0].pos - k.pos);
                    e[0].hoch = l < 2.6f;
                }
                if (!rollt) x.sp[0].leben = 9, x.sp[0].pos = k.pos + V2{-5, float(s) * .1f};
                x.tick(e);
            }
            mal += rollt, treffer += x.sp[0].leben < 9;
        }
        PRUEFE(mal == 6 && (springt ? treffer <= 1 : treffer >= 5), "Rolle, Springen %d: %d von %d getroffen", springt, treffer, mal);
    }
}
// ---------- Froschmaul ----------
static int platzVon(SA a) {
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == a) return int(k);
    return -1;
}
static Welt vorSpiel(int n, int st, uint32_t saat, bool computer = true) {
    Welt x = neu(n, Stufe(st), saat);
    const int k = platzVon(SA::Froschmaul);
    x.kampfZahl = k;
    stelle(x, plan.kampf[size_t(k)].f.mitte() + V2{0, 5});
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = computer;
    for (int t = 0; t < 10 * TAKT && x.kampf != k; t++) x.tick(E4{});
    return x;
}
struct FmLauf { bool da; int t, happs, daneben, dick; };
static FmLauf fmLauf(int n, int st, float koennen, uint32_t saat, int faul = -1) {
    Welt x = vorSpiel(n, st, saat);
    FmLauf l{};
    for (; l.t < 240 * TAKT && x.kampf >= 0 && x.frosch.fertig < 200; l.t++) {
        E4 e{};
        for (int i = 0; i < n; i++)
            if (i != faul) e[size_t(i)] = computerspieler(x, i, koennen);
        x.tick(e), l.happs += zaehl(x, EA::FmHapps), l.daneben += zaehl(x, EA::FmDaneben), l.dick += zaehl(x, EA::FmPlumps);
    }
    l.da = x.kampf < 0 || x.frosch.fertig >= 200;
    if (!l.da && getenv("SPUR")) {
        printf("    Runde %d satt %d/%d pause %d fertig %d wahl %d\n", x.spiel.runde, x.frosch.satt, x.fmSoll(), x.frosch.pause, x.frosch.fertig, x.wahlZeit);
        for (auto& f : x.frosch.f) printf("    Fliege %d z %d bei %.1f/%.1f\n", f.art, f.z, f.pos.x - x.feldMitte().x, f.pos.z - x.feldMitte().z);
        for (auto& q : x.frosch.z) printf("    Zunge %d hat %d ruht %d\n", q.z, q.hat, q.ruht);
    }
    return l;
}
static void froschmaul() {
    Welt x = vorSpiel(2, 1, 3, false);
    PRUEFE(x.fmLaeuft(), "Froschmaul fängt nicht an: Platz %d", x.kampf);
    for (int t = 0; t < 4 * TAKT; t++) x.tick(E4{});
    PRUEFE(x.sp[0].blick.z < -.9f && x.sp[1].blick.z < -.9f, "am Anfang schaut der Frosch nicht zu den Fliegen");
    PRUEFE(x.frosch.f.size() >= 3 && laenge(x.sp[0].pos - x.fmSitz(0)) < .1f, "%d Fliegen", int(x.frosch.f.size()));
    E4 e{};
    e[0].weg = {1, 0};
    for (int t = 0; t < 60; t++) x.tick(e);
    PRUEFE(x.sp[0].blick.x > .95f, "Zielt nicht nach rechts: %.2f", x.sp[0].blick.x);
    int herum = 0;
    for (e[0].weg = {-1, 0}; herum < 60 && x.sp[0].blick.x > -.9f; herum++) x.tick(e);
    PRUEFE(herum < 18, "von rechts nach links dreht er sich erst nach %d Takten", herum);
    e[0].weg = {0, 1};
    for (int t = 0; t < 60; t++) x.tick(e);
    PRUEFE(x.sp[0].blick.z < .2f, "Schaut vom Teich weg");
    x.frosch.f.clear();
    e = E4{}, e[0].weg = {0, -1};
    for (int t = 0; t < 30; t++) x.frosch.f.clear(), x.tick(e);
    e[0].angriff = true;
    int raus = 0, daneben = 0;
    for (int t = 0; t < 90; t++) x.frosch.f.clear(), x.tick(e), raus += zaehl(x, EA::FmSchnappt), daneben += zaehl(x, EA::FmDaneben);
    PRUEFE(raus == 1 && daneben == 1, "Halten schnappt %d-mal, daneben %d", raus, daneben);
    e[0].angriff = false, x.frosch.f.clear(), x.tick(e);
    x.frosch.z[0] = FmZunge{}, x.frosch.z[0].ruht = 15;  // 15 Takte zu früh gedrückt
    raus = 0;
    for (int t = 0; t < 30; t++) e[0].angriff = t < 4, x.frosch.f.clear(), x.tick(e), raus += zaehl(x, EA::FmSchnappt);
    PRUEFE(raus == 1, "zu früh gedrückt: %d-mal geschnappt", raus);
    for (uint32_t r = 1; r < 4; r++) {  // auf Mittel gewinnt nicht, wer nur A drückt und nie zielt
        Welt y = vorSpiel(2, 1, r, false);
        E4 a{};
        int t = 0;
        for (; t < 150 * TAKT && y.fmLaeuft() && !y.frosch.fertig; t++) a[0].angriff = a[1].angriff = t % 16 < 4, y.tick(a);
        PRUEFE(t == 150 * TAKT, "nur A gedrückt, und nach %d s ist es geschafft", t / TAKT);
    }
    for (int st = 0; st < STUFEN; st++)
        for (int n = 2; n <= 4; n++) {
            const FmLauf l = fmLauf(n, st, .6f, uint32_t(st * 7 + n));
            PRUEFE(l.da && l.t < 150 * TAKT && l.dick >= 2, "Froschmaul Stufe %d zu %d: fertig %d nach %d s, %d Brummer", st, n, l.da, l.t / TAKT, l.dick);
        }
    const FmLauf z = fmLauf(3, 1, .6f, 5, 0);
    PRUEFE(z.da, "Mit einem Zuschauer zu dritt nicht zu schaffen: %d s", z.t / TAKT);
}
// Was der Prüfer gefunden hat: über das Wasser hüpfen, an der Leine ins Wasser fallen, am hohen Ende der Wippe warten
static void geprueft() {
    for (int takte = 6; takte <= 30; takte += 6)
        for (int h = 0; h < HELDEN; h++) {
            Welt x = neu(1, Stufe::Mittel, uint32_t(h));
            stelle(x, {47, 8}), x.sp[0].pos = {47, 8}, x.kampfZahl = int(plan.kampf.size());
            int plumps = 0;
            for (int t = 0; t < 8 * TAKT && x.sp[0].pos.x < 66.5f; t++) {
                E4 e{};
                e[0].weg = {1, 0}, e[0].hoch = t % takte < takte / 2;
                x.tick(e), plumps += zaehl(x, EA::TeichPlumps);
            }
            PRUEFE(plumps > 0, "Held %d hüpft alle %d Takte trocken ohne Blatt über den Teich", h, takte);
        }
    struct T {
        V2 von, nach;
        float still;
    };
    for (const T q : {T{{47.4f, 2}, {68, 2}, 32}, T{{47.4f, 2}, {68, 2}, 36.5f}, T{{91.6f, 2}, {120.4f, 1}, 68.8f}, T{{91.6f, 2}, {120.4f, 1}, 80.5f}, T{{251, 3}, {287, 3}, 242.2f}}) {
        Welt x = neu(2, Stufe::Leicht, 5);
        stelle(x, q.von), x.kampfZahl = int(plan.kampf.size()), x.sp[1].pos = {q.still, 3}, x.imFeld(x.sp[1].pos, .5f);
        int t = 0;
        for (; t < 60 * TAKT && x.sp[0].pos.x < q.nach.x; t++) {
            Welt c = x;
            c.sp[1].aktiv = false, c.sp[0].computer = true;
            E4 e{};
            e[0] = computerspieler(c, 0, .6f);
            x.tick(e);
        }
        PRUEFE(t < 60 * TAKT, "Einer steht bei %.1f still, der andere kommt nicht über den Teich: %.1f", q.still, x.sp[0].pos.x);
    }
    Welt x = neu(2);
    const auto& q = plan.zwei[0];
    stelle(x, q.griff[0] - V2{7, 0});
    int t = 0;
    for (; t < 100 * TAKT && !x.zwei[0].offen; t++) {
        E4 e{};
        const V2 z = q.wippe() - x.sp[0].pos;
        if (laenge(z) > .3f) e[0].weg = norm(z);
        x.tick(e);
    }
    PRUEFE(t < 100 * TAKT, "Wer am hohen Ende wartet, bekommt keine Hilfe");
}
static void messen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++) {
        if (nur >= 0 && st != nur) continue;
        for (int n = 2; n <= 4; n++)
            for (float k : {.35f, .6f, .9f}) {
                int gut = 0, zeit = 0, happs = 0, daneben = 0;
                for (int r = 0; r < runden; r++) {
                    const FmLauf l = fmLauf(n, st, k, uint32_t(r * 31 + n));
                    gut += l.da, zeit += l.t, happs += l.happs, daneben += l.daneben;
                }
                printf("Froschmaul Stufe %d zu %d, Können %.2f: %d von %d, %d s, %d Fliegen, %d daneben\n", st, n, k, gut, runden, zeit / runden / TAKT, happs / runden, daneben / runden);
            }
    }
}
int main(int c, char** v) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("8-1");
    if (c > 1 && !strcmp(v[1], "messen")) return messen(c > 2 ? atoi(v[2]) : 4, c > 3 ? atoi(v[3]) : -1), 0;
    seerosen(), hinueber(), wippe(), krokodil(), froschmaul(), geprueft();
    printf("Moor: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
