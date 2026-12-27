// 8-4 „Das große Quaken": Quak-Echo, Zungenkröte und Blattsumo. Aufruf: test_quaken [messen [Runden [Stufe]]]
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
    static void wuerfeln(Welt& x, int k) { x.echoWuerfeln(k); }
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
static Welt kampf(int n, Stufe st, uint32_t saat, size_t platz) {
    Welt x = neu(n, st, saat);
    const V2 m = plan.kampf[platz].f.mitte();
    stelle(x, m);
    x.kampfZahl = x.kampf = int(platz), x.wellenPause = 0;
    x.warteschlange.clear();
    return x;
}

static bool aufStein(Welt& x, int k, int held, int stein) { return x.sp[size_t(held)].pos = plan.zwei[size_t(k)].griff[stein], true; }
static void echo() {
    int laenge0[4] = {}, laenge2[4] = {};
    for (uint32_t saat = 1; saat <= 60; saat++)
        for (int st = 0; st < STUFEN; st++) {  // jede Folge ist fair: beide kommen dran, nie dreimal derselbe
            Welt x = neu(2, Stufe(st), saat);
            for (int k = 0; k < 3; k++)
                for (int r = 0; r < 3; r++) {
                    auto& q = x.quak[size_t(k)];
                    q.runde = r, Pruefer::wuerfeln(x, k);
                    int eins = 0, reihe = 1, mehr = 1;
                    for (int n = 0; n < q.lang; n++) {
                        eins += q.folge[size_t(n)];
                        if (n) reihe = q.folge[size_t(n)] == q.folge[size_t(n - 1)] ? reihe + 1 : 1, mehr = std::max(mehr, reihe);
                    }
                    if (!eins || eins == q.lang || mehr > 2) PRUEFE(false, "Folge unfair: Stufe %d Tor %d Runde %d", st, k, r);
                    if (!k && !r) laenge0[st] = q.lang;
                    if (k == 2 && r == 2) laenge2[st] = q.lang;
                }
        }
    anzahl += 60;
    for (int st = 0; st < STUFEN; st++) printf("Quak-Echo Stufe %d: %d bis %d Töne\n", st, laenge0[st], laenge2[st]);
    PRUEFE(laenge0[0] == 2 && laenge2[3] > laenge2[0], "schwerer heißt länger");
    {  // Zwei Menschen: erst falsch, dann richtig
        Welt x = neu(2, Stufe::Mittel, 5);
        stelle(x, plan.zwei[0].griff[0]);
        for (int k = 0; k < 3; k++) PRUEFE(!x.begehbar(plan.zwei[size_t(k)].ort + V2{2.5f, 0}, .1f), "das %d. Tor ist zu", k + 1);
        int falsch = 0, richtig = 0, hoer = 0, runden = 0;
        bool einmal = false, frueh = false;
        for (int t = 0; t < 60 * 90 && !x.zwei[0].offen; t++) {
            aufStein(x, 0, 0, 0), aufStein(x, 0, 1, 1);
            E4 e;
            const auto& q = x.quak[0];
            if (q.z == EZ_VOR && q.t == 30 && !frueh) e[0].sprung = frueh = true;
            if (q.z == EZ_NACH && q.t > 15) {
                const int s = q.folge[size_t(q.an)];
                if (!einmal) e[size_t(1 - s)].sprung = einmal = true;
                else e[size_t(s)].sprung = true;
            }
            x.tick(e);
            falsch += zaehl(x, EA::EchoNein), richtig += zaehl(x, EA::EchoJa), hoer += zaehl(x, EA::EchoHoer), runden += zaehl(x, EA::EchoRunde);
            if (zaehl(x, EA::EchoNein)) PRUEFE(x.quak[0].z == EZ_PAUSE && x.sp[0].leben == x.sp[0].maxLeben, "falsch kostet nur eine Pause");
        }
        PRUEFE(x.zwei[0].offen && falsch == 1 && hoer == 1 && runden == 2, "das Tor geht auf (falsch %d, zu früh %d, Runden %d, richtig %d)", falsch, hoer, runden, richtig);
    }
    {  // Allein: Nach einer Weile hilft ein Frosch
        Welt x = neu(1, Stufe::Leicht, 6);
        stelle(x, plan.zwei[0].griff[0]);
        int hilft = 0, t = 0;
        for (; t < 60 * 120 && !x.zwei[0].offen; t++) {
            aufStein(x, 0, 0, 0);
            E4 e;
            const auto& q = x.quak[0];
            if (q.z == EZ_NACH && q.t > 15 && q.folge[size_t(q.an)] == 0) e[0].sprung = true;
            x.tick(e), hilft += zaehl(x, EA::EchoHilft);
        }
        PRUEFE(hilft == 1 && x.zwei[0].offen, "allein hilft ein Frosch (%d, nach %d s)", hilft, t / 60);
    }
    int durch = 0, sek = 0;
    for (uint32_t saat = 1; saat <= 8; saat++)
        for (int k = 0; k < 3; k++) {  // Computerfreunde, mit und ohne Mensch
            Welt x = neu(int(2 + saat % 3), Stufe(saat % 4), saat);
            const auto& z = plan.zwei[size_t(k)];
            for (int j = 0; j < k; j++) x.zwei[size_t(j)].offen = true;
            stelle(x, {z.griff[0].x - 6, 2.5f});
            const bool mensch = saat % 2;
            for (int i = mensch; i < 4; i++) x.sp[size_t(i)].computer = x.sp[size_t(i)].aktiv;
            int t = 0;
            for (; t < 60 * 100 && !x.zwei[size_t(k)].offen; t++) {
                E4 e;
                for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .7f);
                if (mensch) {
                    e[0] = Eingabe{};
                    aufStein(x, k, 0, 0);
                    const auto& q = x.quak[size_t(k)];
                    if (q.z == EZ_NACH && q.t > 25 && q.folge[size_t(q.an)] == 0) e[0].sprung = true;
                }
                x.tick(e);
            }
            durch += x.zwei[size_t(k)].offen, sek += t / 60;
            if (!x.zwei[size_t(k)].offen) printf("  Tor %d Saat %u Mensch %d: Runde %d Zustand %d\n", k, saat, mensch, x.quak[size_t(k)].runde, x.quak[size_t(k)].z);
        }
    for (uint32_t saat = 1; saat <= 40; saat++) {  // die längsten Folgen, nur Computerfreunde
        Welt x = neu(int(2 + saat % 3), saat % 2 ? Stufe::Schwer : Stufe::Hardcore, saat);
        x.zwei[0].offen = x.zwei[1].offen = true;
        stelle(x, {plan.zwei[2].griff[0].x - 6, 2.5f});
        x.kampfZahl = int(plan.kampf.size());
        for (auto& p : x.sp) p.computer = p.aktiv;
        int t = 0;
        for (; t < 60 * 90 && !x.zwei[2].offen; t++) {
            E4 e;
            for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, saat % 3 ? .35f : 1.f);
            x.tick(e);
        }
        const auto& q = x.quak[2];
        PRUEFE(x.zwei[2].offen, "Saat %u: Runde %d Zustand %d t %d an %d/%d dran %d Fehler %d wer %d %d", saat, q.runde, q.z, q.t, q.an, q.lang, q.folge[size_t(q.an)], q.fehler, x.zwei[2].wer[0], x.zwei[2].wer[1]);
        for (int i = 0; i < 2 && !x.zwei[2].offen; i++) printf("    %.1f/%.1f z%d Blase %d ding %d last %d\n", x.sp[size_t(i)].pos.x, x.sp[size_t(i)].pos.z, int(x.sp[size_t(i)].z), 0, 0, x.sp[size_t(i)].last);
    }
    PRUEFE(durch == 24, "%d von 24 Gruppen öffnen das Quaktor", durch);
    printf("Quaktor mit Computerfreunden: im Schnitt %d s\n", sek / 24);
}
static void kroeten() {
    auto aufbau = [&](int n) {
        Welt x = kampf(n, Stufe::Mittel, 3, 1);
        for (auto& g : x.ge) g.lebt = false;
        x.warteschlange.clear();
        return x;
    };
    const V2 m = plan.kampf[1].f.mitte();
    int schluckt = 0, zieht = 0, duckt = 0;
    for (int fall = 0; fall < 3; fall++) {  // 0 ein Knochling steht davor, 1 der Held steht frei, 2 der Held springt
        Welt x = aufbau(1);
        const int k = Pruefer::neu(x, Art::Kroete, m + V2{4, 0});
        const int o = fall ? -1 : Pruefer::neu(x, Art::Knochling, m + V2{2, 0});
        x.sp[0].pos = m;
        const int leben = x.sp[0].leben;
        int s = 0, z = 0;
        for (int t = 0; t < 60 * 12 && !s && !z; t++) {
            E4 e;
            auto& g = x.ge[size_t(k)];
            if (g.z == GZ::Laeuft) g.pos = m + V2{4, 0}, g.blick = {-1, 0};
            if (o >= 0) x.ge[size_t(o)].pos = m + V2{2, 0}, x.ge[size_t(o)].z = GZ::Laeuft, x.ge[size_t(o)].t = 0;
            if (fall == 2 && g.z == GZ::Ansage && g.dauer - g.t < 16) e[0].hoch = true;
            x.sp[0].schutz = 0;
            x.tick(e);
            s += zaehl(x, EA::KroeteSchluckt), z += zaehl(x, EA::KroeteZieht);
            if (fall == 2 && zaehl(x, EA::KroeteZunge)) break;
        }
        if (fall == 0) {
            schluckt = s;
            PRUEFE(s == 1 && x.sp[0].leben == leben && !x.ge[size_t(o)].lebt && kroeteRund(x.ge[size_t(k)]), "sie verschluckt den Knochling");
            // Kugelrund: der nächste Schlag kegelt sie durch ihre Freunde
            const int opfer = Pruefer::neu(x, Art::Knochling, m + V2{8, 0});
            for (int t = 0; t < 70; t++) x.tick(E4{}), x.ge[size_t(opfer)].pos = m + V2{8, 0}, x.sp[0].leben = leben;
            const int vor = x.ge[size_t(opfer)].leben, kvor = x.ge[size_t(k)].leben;
            Pruefer::hau(x, k, 4, {1, 0}, 0);
            int kegelt = zaehl(x, EA::KroeteKegelt), ruelpst = 0;
            for (int t = 0; t < 120; t++) x.tick(E4{}), ruelpst += zaehl(x, EA::KroeteRuelpst);
            PRUEFE(ruelpst == 1 && (!x.ge[size_t(opfer)].lebt || x.ge[size_t(opfer)].leben < vor), "sie kegelt den Freund um (%d, %d)", kegelt, ruelpst);
            PRUEFE(!x.ge[size_t(k)].lebt || x.ge[size_t(k)].leben < kvor / 2 + 1, "danach ist sie ganz benommen (%d von %d)", x.ge[size_t(k)].leben, kvor);
        } else if (fall == 1) {
            zieht = z;
            PRUEFE(z == 1 && x.sp[0].leben < leben, "die Zunge zieht den Helden heran");
            for (int t = 0; t < 20; t++) x.tick(E4{});
            PRUEFE(x.sp[0].pos.x > m.x + 1, "er ist näher dran (%.1f)", x.sp[0].pos.x - m.x);
        } else {
            duckt = z;
            PRUEFE(!z && x.sp[0].leben == leben, "drüberspringen geht");
        }
    }
    printf("Zungenkröte: schluckt %d, zieht %d, gesprungen %d\n", schluckt, zieht, duckt);
}
static Welt sumo(int n, Stufe st, uint32_t saat) {
    Welt x = neu(n, st, saat);
    stelle(x, plan.kampf[2].f.mitte() + V2{-9, 0});
    for (int t = 0; t < 300 && !x.bsLaeuft(); t++) {
        E4 e;
        for (auto& q : e) q.weg = {1, 0};
        x.tick(e);
    }
    return x;
}
static void blatt() {
    for (int st = 0; st < 3; st++)
        for (int k = 0; k < 2; k++) {  // ohne Zutun gewinnt es sich nie, und auf Mittel genügt auch nicht, im Stehen A zu drücken
            if (k && st != 1) continue;
            Welt x = sumo(2, Stufe(st), uint32_t(3 + st));
            for (auto& p : x.sp) p.computer = false;
            int t = 0;
            for (; t < 60 * 150 && x.bsLaeuft() && !x.sumo.fertig; t++) {
                E4 e;
                if (k) e[0].angriff = e[1].angriff = t % 16 < 4;
                x.tick(e);
            }
            PRUEFE(t == 60 * 150, "Stufe %d, %s: nach %d s gewonnen", st, k ? "nur A" : "nichts tun", t / 60);
        }
    {
        Welt x = sumo(2, Stufe::Mittel, 4);
        PRUEFE(x.bsLaeuft(), "das Blattsumo beginnt");
        for (int t = 0; t < 120; t++) x.tick(E4{});
        const V2 o = plan.kampf[2].f.mitte();
        for (int i = 0; i < 2; i++) PRUEFE(laenge(x.sp[size_t(i)].pos - o) < BS_R, "Held %d steht auf dem Blatt (%.1f)", i, laenge(x.sp[size_t(i)].pos - o));
        for (int t = 0; t < 90; t++) {
            E4 e;
            for (int i = 0; i < 2; i++)
                if (x.sp[size_t(i)].pos.x < o.x + BS_R - 1.6f) e[size_t(i)].weg = {1, 0};
            x.tick(e);
        }
        PRUEFE(x.sumo.kipp.x > .2f, "es neigt sich dorthin, wo alle stehen (%.2f)", x.sumo.kipp.x);
        const int leben = x.sp[0].leben;
        int plumps = 0;
        for (int t = 0; t < 200; t++) {
            E4 e;
            if (!plumps) e[0].weg = {1, 0};
            x.tick(e), plumps += zaehl(x, EA::TeichPlumps);
        }
        PRUEFE(plumps >= 1 && laenge(x.sp[0].pos - o) < BS_R, "wer hineinfällt, klettert wieder heraus (%d, %.1f)", plumps, laenge(x.sp[0].pos - o));
        PRUEFE(x.sp[0].leben >= leben - 2, "das Wasser tut kaum weh (%d von %d)", x.sp[0].leben, leben);
    }
    {  // Oma Unk: gegen einen allein zu schwer, aber wenn alle auf eine Seite gehen, rutscht sie
        for (int zusammen = 0; zusammen < 2; zusammen++) {
            Welt x = sumo(3, Stufe::Leicht, 9);
            const V2 o = plan.kampf[2].f.mitte();
            for (auto& g : x.ge) g.lebt = false;
            x.spiel.runde = 3, x.sumo.t = 0, x.sumo.soll = 0, x.sumo.da = 0, x.sumo.oma = -1;
            int weg = 0, t = 0;
            for (; t < 60 * 25 && !weg; t++) {
                E4 e;
                for (int i = 0; i < 3; i++) {
                    const V2 hin = o + (zusammen || !i ? V2{BS_R - 1.5f, float(i) - 1} : V2{-(BS_R - 1.5f) * (i == 1 ? 1.f : 0.f), float(i) - 1});
                    if (laenge(hin - x.sp[size_t(i)].pos) > .4f) e[size_t(i)].weg = norm(hin - x.sp[size_t(i)].pos);
                    else if (t % 200 < 3) e[size_t(i)].weg = {0, .3f};
                }
                x.tick(e);
                for (auto& q : x.ereignisse) weg += q.art == EA::BsPlatsch && q.nach.x > 2.5f;
            }
            PRUEFE(weg == zusammen, "Oma Unk %s (%d nach %d s)", zusammen ? "rutscht, wenn alle auf eine Seite gehen" : "bleibt sonst sitzen", weg, t / 60);
        }
    }
}
static void nachher() {  // Auch nach dem Sieg geht niemand über das Wasser, und keiner bleibt darin hängen
    Welt x = sumo(2, Stufe::Leicht, 6);
    const V2 o = plan.kampf[2].f.mitte();
    for (auto& g : x.ge) g.lebt = false;
    x.sumo.fertig = 1;
    int plumps = 0;
    for (int t = 0; t < 60 * 12; t++) {
        E4 e;
        if (x.bsLaeuft()) e[0].weg = norm(V2{-1, -1});
        x.tick(e), plumps += zaehl(x, EA::TeichPlumps);
    }
    PRUEFE(plumps >= 1 && plumps <= 4, "nach dem Sieg plumpst er hinein und klettert heraus (%d)", plumps);
    PRUEFE(!x.nass[0] && x.blattBei(x.sp[0].pos, .2f) >= 0, "er steht am Ende auf dem Blatt (%.1f %.1f)", double(x.sp[0].pos.x - o.x), double(x.sp[0].pos.z - o.z));
}
static void messen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4 && (nur < 0 || nur == st); n++)
            for (float k : {.35f, .7f, 1.f}) {
                int gut = 0, sek = 0, plumps = 0;
                for (int r = 1; r <= runden; r++) {
                    Welt x = sumo(n, Stufe(st), uint32_t(r));
                    int t = 0;
                    for (; t < 60 * 300 && x.bsLaeuft(); t++) {
                        E4 e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), plumps += zaehl(x, EA::TeichPlumps);
                    }
                    gut += t < 60 * 300, sek += t / 60;
                }
                printf("Blattsumo Stufe %d, %d Helden, können %.2f: %d von %d, %d s, %.1f Plumpser\n", st, n, double(k), gut, runden, sek / runden, double(plumps) / runden);
                if (nur < 0) PRUEFE(gut == runden, "Blattsumo Stufe %d, %d Helden, können %.2f hängt", st, n, double(k));
            }
}
int main(int argc, char** argv) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("8-4");
    if (argc > 1) return messen(argc > 2 ? atoi(argv[2]) : 4, argc > 3 ? atoi(argv[3]) : -1), 0;
    echo(), kroeten(), blatt(), nachher(), messen(2, -1);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
