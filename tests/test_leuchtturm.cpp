// 5-3 „Der Leuchtturm": Spiegel drehen, Leuchtfeuer und die Computerspieler darin.
// Aufruf: test_leuchtturm [Runden]. Gibt Dauer und Fehlversuche der zwei Spiele je Stufe und Spielerzahl aus
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static Werte werte;
static LevelPlan plan;
using E4 = std::array<Eingabe, 4>;
static const E4 NIX{};
static bool freunde = false;
constexpr int SPIEGELN = 0, LEUCHTEN = 2;  // Kampfplätze
static Welt neu(int n, Stufe st, int platz, uint32_t saat = 5) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = freunde;
    x.nurSpielen(platz);
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static E4 alle(const Welt& x, float k) {
    E4 e{};
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
    return e;
}
static void richten(Welt& x) {  // alles so, wie es gedacht ist
    for (auto& q : x.spiegel.sp) q.dir = q.soll, q.blind = 0, q.schiene = q.schiene < 0 ? -1 : q.sollS;
}
static void spiegeln() {
    for (uint32_t saat = 1; saat < 30; saat++) {  // Jede Runde ist lösbar, nie schon gelöst, nichts steht im Weg
        Welt x = neu(1, Stufe::Leicht, SPIEGELN, saat);
        auto& s = x.spiegel;
        PRUEFE(x.spLaeuft(), "startet nicht");
        for (int r = 1; r <= SP_RUNDEN; r++) {
            PRUEFE(x.spiel.runde == r, "Runde %d statt %d", x.spiel.runde, r);
            PRUEFE(!x.spAlle(x.spRechne(s.sp)), "Runde %d, Saat %u: schon gelöst", r, saat);
            for (size_t k = 0; k < s.sp.size(); k++) {
                PRUEFE(s.sp[k].dir != s.sp[k].soll, "Runde %d: Spiegel %zu steht schon richtig", r, k);
                const V2 o = x.spPlatz(s.sp[k]);
                PRUEFE(std::fabs(o.x) < SP_LANG / 2 - 1.2f && std::fabs(o.z) < SP_QUER / 2 - 1.2f, "Runde %d: Spiegel %zu am Rand", r, k);
                for (V2 f : s.fels) PRUEFE(laenge(f - o) > 2.6f, "Runde %d: Fels %.1f m neben Spiegel %zu", r, laenge(f - o), k);
            }
            richten(x);
            PRUEFE(x.spAlle(x.spRechne(s.sp)), "Runde %d, Saat %u: nicht lösbar", r, saat);
            int gut = 0;
            for (int t = 0; t < 400 && x.spiel.runde == r && !s.fertig; t++) x.tick(NIX), gut += war(x, r == SP_RUNDEN ? EA::SpFertig : EA::SpGeschafft);
            PRUEFE(gut == 1, "Runde %d endet nicht", r);
            for (int t = 0; t < 200 && s.pause; t++) x.tick(NIX);
        }
    }
    {  // Y dreht genau eine Achtel je Druck, die Bewegung bleibt
        Welt x = neu(1, Stufe::Leicht, SPIEGELN);
        auto& s = x.spiegel;
        x.sp[0].pos = x.spOrt(x.spPlatz(s.sp[0]) + V2{0, 1.3f});
        const int vor = s.sp[0].dir;
        int dreht = 0;
        for (int t = 0; t < 60; t++) {
            E4 e{};
            e[0].hilf = t % 20 < 6;
            x.tick(e), dreht += war(x, EA::SpDreht);
        }
        PRUEFE(dreht == 3 && s.sp[0].dir == (vor + 3) % 8, "%d Dreher, Richtung %d nach %d", dreht, vor, s.sp[0].dir);
    }
    {  // Motte macht blind, dann kommt kein Licht mehr durch. Y putzt, A verscheucht
        for (bool schlag : {false, true}) {
            Welt x = neu(1, Stufe::Leicht, SPIEGELN);
            auto& s = x.spiegel;
            s.sp[0].dir = s.sp[0].soll;
            const V2 o = x.spPlatz(s.sp[0]);
            s.motte[0].z = 1, s.motte[0].ziel = 0, s.motte[0].o = o + V2{0, s.lampe.z > 0 ? 1.1f : -1.1f};
            x.sp[0].pos = x.spOrt(o + V2{4, 4});
            int sitzt = 0, weg = 0;
            for (int t = 0; t < 200 && !sitzt; t++) x.tick(NIX), sitzt += war(x, EA::SpSetzt);
            x.tick(NIX);
            PRUEFE(sitzt == 1 && s.sp[0].blind && s.strahl.size() == 1, "sitzt %d, %zu Strahlen", sitzt, s.strahl.size());
            x.sp[0].pos = x.spOrt(o + V2{0, 1.3f}), x.sp[0].blick = {0, -1};
            for (int t = 0; t < 30 && !weg; t++) {
                E4 e{};
                (schlag ? e[0].angriff : e[0].hilf) = t < 3;
                x.tick(e), weg += war(x, schlag ? EA::SpMotteWeg : EA::SpPutzt);
            }
            x.tick(NIX);
            PRUEFE(weg == 1 && !s.sp[0].blind && s.sp[0].dir == s.sp[0].soll, "Schlag %d: weg %d, blind %d", schlag, weg, s.sp[0].blind);
        }
    }
    {  // Schiene: dagegenlaufen schiebt eine Raste weiter, in beide Richtungen, nie über das Ende hinaus
        Welt x = neu(1, Stufe::Leicht, SPIEGELN);
        auto& s = x.spiegel;
        for (int r = 1; r < SP_RUNDEN; r++) {
            richten(x);
            for (int t = 0; t < 600 && x.spiel.runde == r; t++) x.tick(NIX);
            for (int t = 0; t < 300 && s.pause; t++) x.tick(NIX);
        }
        size_t k = 0;
        while (k < s.sp.size() && s.sp[k].schiene < 0) k++;
        PRUEFE(k < s.sp.size(), "keine Schiene in Runde %d", x.spiel.runde);
        if (k < s.sp.size())
            for (float hin : {1.f, -1.f}) {
                s.sp[k].schiene = hin > 0 ? 0 : 2;
                x.sp[0].pos = x.spOrt(x.spPlatz(s.sp[k]) - V2{0, 1.6f * hin});
                for (int t = 0; t < 8 * TAKT; t++) {
                    E4 e{};
                    e[0].weg = {0, hin};
                    x.tick(e);
                }
                PRUEFE(s.sp[k].schiene == (hin > 0 ? 2 : 0), "Schiene steht auf %d", s.sp[k].schiene);
            }
    }
}
static LfSchiff schiff(bool boot, V2 o) {
    LfSchiff q;
    q.z = 1, q.boot = boot, q.o = o;
    return q;
}
static void ruhig(Welt& x) { x.feuer.kommt = x.feuer.bootIn = x.feuer.muschelIn = 99999, x.feuer.schiff = {}, x.feuer.muschel = {}, x.feuer.glut = 1; }
static void leuchten() {
    {  // Mit Y an die Lampe, der Stick zeigt, wohin das Licht soll
        Welt x = neu(2, Stufe::Leicht, LEUCHTEN);
        PRUEFE(x.lfLaeuft() && x.spiel.runde == 1, "startet nicht");
        ruhig(x);
        auto& s = x.feuer;
        const V2 m = x.feldMitte();
        x.sp[0].pos = m + V2{0, LF_KRANZ}, x.sp[1].pos = m + V2{-LF_KRANZ, 0};
        x.tick(NIX);
        const float ruht = s.winkel;
        E4 e{};
        e[0].weg = {1, 0};
        for (int t = 0; t < TAKT / 3; t++) x.tick(e);
        PRUEFE(!s.sitzen() && s.winkel == ruht, "dreht ohne den Platz");
        x.sp[0].pos = m + V2{0, LF_KRANZ}, x.sp[0].schub = {};
        e = {}, e[0].hilf = true;
        x.tick(e);
        PRUEFE(s.sitzt[0] && s.sitzen() == 1, "Y nimmt die Lampe nicht");
        for (float a : {0.f, 1.5708f, 3.1416f, -1.5708f}) {
            e = {}, e[0].weg = {std::cos(a), std::sin(a)};
            for (int t = 0; t < 3 * TAKT; t++) x.tick(e);
            const float ab = std::fabs(std::remainder(s.winkel - a, 6.2831853f)), l = laenge(x.sp[0].pos - m);
            PRUEFE(ab < .05f, "Licht %.2f daneben bei %.2f", ab, a);
            PRUEFE(std::fabs(l - LF_KRANZ) < .3f, "Wärter %.2f m von der Lampe", l);
        }
        e = {}, e[0].hoch = true;
        x.tick(e);
        PRUEFE(!s.sitzen(), "B steht nicht auf");
        e = {}, e[0].weg = norm(x.sp[0].pos - m);
        for (int t = 0; t < TAKT; t++) x.tick(e);
        PRUEFE(laenge(x.sp[0].pos - m) > LF_KRANZ + 1.4f, "kommt nicht vom Kranz weg");
    }
    {  // Beide am Kranz: Gegeneinander steht das Licht, zusammen geht es schneller als allein
        Welt x = neu(2, Stufe::Leicht, LEUCHTEN);
        ruhig(x);
        auto& s = x.feuer;
        const V2 m = x.feldMitte();
        x.sp[0].pos = m + V2{0, LF_KRANZ}, x.sp[1].pos = m + V2{-LF_KRANZ, 0}, x.sp[0].schub = x.sp[1].schub = {};
        E4 e{};
        e[0].hilf = e[1].hilf = true;
        x.tick(e);
        PRUEFE(s.sitzt[0] && s.sitzt[1], "nicht beide am Kranz");
        const float ruht = s.winkel;
        e = {}, e[0].weg = {1, 0}, e[1].weg = {-1, 0};
        for (int t = 0; t < TAKT; t++) x.tick(e);
        PRUEFE(s.gegen && std::fabs(std::remainder(s.winkel - ruht, 6.2831853f)) < .01f, "gegeneinander dreht es");
        PRUEFE(s.zug[0].x > .9f && s.zug[1].x < -.9f, "Pfeile fehlen");
        s.winkel = 0, s.dreht = 0, e[0].weg = e[1].weg = {-1, 0};
        for (int t = 0; t < TAKT / 2; t++) x.tick(e);
        const float zwei = std::fabs(s.winkel);
        PRUEFE(!s.gegen && zwei > .45f, "zu zweit nur %.2f", zwei);
        e[1] = {}, e[1].hoch = true, x.tick(e);
        PRUEFE(s.sitzt[0] && !s.sitzt[1], "B nimmt nur den eigenen Platz");
        s.winkel = 0, s.dreht = 0, e[1] = {};
        for (int t = 0; t < TAKT / 2; t++) x.tick(e);
        PRUEFE(std::fabs(s.winkel) < zwei, "allein genauso schnell");
    }
    {  // Ein Computerfreund macht dem Menschen Platz
        Welt x = neu(2, Stufe::Leicht, LEUCHTEN);
        ruhig(x);
        auto& s = x.feuer;
        x.sp[1].computer = true;
        s.sitzt[1] = true;
        x.sp[1].pos = x.feldMitte() + V2{-LF_KRANZ, 0};
        x.sp[0].pos = x.feldMitte() + V2{0, LF_KRANZ}, x.sp[0].schub = {};
        E4 e{};
        e[0].hilf = true;
        x.tick(e);
        PRUEFE(s.sitzt[0] && !s.sitzt[1], "der Computer bleibt sitzen");
        x.sp[1].pos = x.feldMitte() + V2{-LF_KRANZ, 0};
        e = {}, e[1].hilf = true;
        x.tick(e);
        PRUEFE(!s.sitzt[1], "der Computer drückt gegen einen Menschen");
    }
    {  // Im Strahl zerfällt das Staubschiff, daneben nicht. Das Boot fährt nur im Licht
        Welt x = neu(1, Stufe::Leicht, LEUCHTEN);
        auto& s = x.feuer;
        ruhig(x), s.winkel = 0;
        s.schiff[0] = schiff(false, {14, 0}), s.schiff[1] = schiff(false, {0, 10}), s.schiff[2] = schiff(true, {0, -11});
        int trifft = 0;
        for (int t = 0; t < 2 * TAKT; t++) x.tick(NIX), trifft += war(x, EA::LfTrifft);
        PRUEFE(trifft == 1 && s.schiff[1].z == 1 && laenge(s.schiff[1].o) < 9.5f, "getroffen %d", trifft);
        PRUEFE(s.schiff[2].z == 1 && laenge(s.schiff[2].o) > 10.9f, "Boot fährt im Dunkeln");
        s.schiff[1] = {}, s.winkel = -1.5708f;
        int heim = 0;
        for (int t = 0; t < 8 * TAKT && !heim; t++) x.tick(NIX), heim += war(x, EA::LfDaheim);
        PRUEFE(heim == 1 && s.daheim == 1, "Boot kommt nicht heim");
    }
    {  // Angekommen: Linse voll Staub, der Strahl ist aus, A wischt sie blank. Kein Herz weg
        Welt x = neu(1, Stufe::Leicht, LEUCHTEN);
        auto& s = x.feuer;
        const int voll = x.sp[0].leben;
        ruhig(x), s.winkel = 3, s.schiff[0] = schiff(false, {LF_TURM + 1.3f, 0});
        int pustet = 0, blank = 0;
        for (int t = 0; t < 60 && !pustet; t++) x.tick(NIX), pustet += war(x, EA::LfPustet);
        PRUEFE(pustet == 1 && s.staub > 0 && !x.lfImLicht({-10, 0}), "pustet nicht");
        for (int t = 0; t < 10 * TAKT && !blank; t++) {
            E4 e{};
            e[0].weg = laenge(x.sp[0].pos - x.feldMitte()) > LF_KRANZ + 1 ? norm(x.feldMitte() - x.sp[0].pos) : V2{};
            e[0].angriff = t % 16 < 3;
            x.tick(e), blank += war(x, EA::LfBlank);
        }
        PRUEFE(blank == 1 && !s.staub && x.sp[0].leben == voll, "wischt nicht: %d", s.staub);
    }
    {  // Glühmuschel füttert die Lampe. Ist sie leer, gibt es kein Licht
        Welt x = neu(1, Stufe::Leicht, LEUCHTEN);
        auto& s = x.feuer;
        ruhig(x), s.glut = .27f;
        int dunkel = 0, futter = 0;
        for (int t = 0; t < 3 * TAKT; t++) x.tick(NIX), dunkel += war(x, EA::LfDunkel);
        PRUEFE(dunkel == 1, "meldet nicht, dass es dunkel wird");
        s.glut = 0;
        PRUEFE(!x.lfImLicht({std::cos(s.winkel) * 10, std::sin(s.winkel) * 10}), "leuchtet leer");
        s.muschel[0].da = true, s.muschel[0].o = {0, LF_TURM - .9f};
        x.sp[0].pos = x.lfOrt({0, LF_TURM - 1.2f});
        for (int t = 0; t < 4 * TAKT && !futter; t++) {
            E4 e{};
            if (s.traegt[0]) e[0].weg = norm(x.feldMitte() - x.sp[0].pos);
            x.tick(e), futter += war(x, EA::LfFutter);
        }
        PRUEFE(futter == 1 && s.glut > .5f, "füttert nicht");
    }
    {  // Niemand fällt vom Turm: in alle Richtungen laufen, rennen, springen
        Welt x = neu(4, Stufe::Leicht, LEUCHTEN);
        float weit = 0, nah = 99;
        for (int t = 0; t < 30 * TAKT; t++) {
            E4 e{};
            for (int i = 0; i < 4; i++) {
                const float a = float((t / 40 + i * 3) % 16) * .3927f;
                e[size_t(i)].weg = {std::cos(a), std::sin(a)}, e[size_t(i)].renn = t % 90 < 30, e[size_t(i)].hoch = (t + i * 20) % 100 < 5;
            }
            x.tick(e);
            for (int i = 0; i < 4; i++) weit = std::max(weit, laenge(x.sp[size_t(i)].pos - x.feldMitte())), nah = std::min(nah, laenge(x.sp[size_t(i)].pos - x.feldMitte()));
        }
        PRUEFE(weit < LF_TURM + .05f && nah > 1.2f, "zwischen %.2f und %.2f m", nah, weit);
    }
    {  // Niemand rührt sich: auf Leicht läuft es ewig, sonst beginnt die Runde neu
        for (Stufe st : {Stufe::Leicht, Stufe::Hardcore}) {
            Welt x = neu(1, st, LEUCHTEN);
            int nochmal = 0;
            for (int t = 0; t < 180 * TAKT; t++) x.tick(NIX), nochmal += war(x, EA::LfNochmal);
            PRUEFE(st == Stufe::Leicht ? nochmal == 0 : nochmal > 0, "Stufe %d: %d-mal", int(st), nochmal);
        }
    }
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-5-3.json"), "5-3");
    PRUEFE(plan.kampf[SPIEGELN].spiel == SA::Spiegel && plan.kampf[LEUCHTEN].spiel == SA::Feuer && plan.strand, "Leveldatei");
    spiegeln(), leuchten();
    freunde = true;
    for (int platz : {SPIEGELN, LEUCHTEN}) {
        puts(platz == SPIEGELN ? "Spiegel: Sekunden, gedreht, geputzt, Motten weg, geschoben" : "Leuchtfeuer: Sekunden, noch einmal, angepustet, Schiffe zerfallen, gefüttert");
        for (float k : {.7f, .25f})
            for (int st = 0; st < STUFEN; st++)
                for (int n = 1; n <= 4; n++) {
                    float zeit = 0;
                    std::array<float, 4> z{};
                    for (int r = 0; r < runden; r++) {
                        Welt x = neu(n, Stufe(st), platz, uint32_t(11 + r * 7));
                        std::array<int, 4> voll{};
                        for (int i = 0; i < n; i++) voll[size_t(i)] = x.sp[size_t(i)].leben;
                        int t = 0;
                        for (; t < 600 * TAKT && x.kampf == platz && !x.gewonnen; t++) {
                            x.tick(alle(x, k));
                            const std::array<EA, 4> was = platz == SPIEGELN ? std::array<EA, 4>{EA::SpDreht, EA::SpPutzt, EA::SpMotteWeg, EA::SpSchiebt} : std::array<EA, 4>{EA::LfNochmal, EA::LfPustet, EA::LfTrifft, EA::LfFutter};
                            for (size_t q = 0; q < 4; q++) z[q] += float(war(x, was[q]));
                        }
                        PRUEFE(t < 600 * TAKT, "Platz %d, Stufe %d, %d Helden, Können %.2f: hängt in Runde %d", platz, st, n, k, x.spiel.runde);
                        for (int i = 0; i < n; i++) PRUEFE(x.sp[size_t(i)].leben >= voll[size_t(i)], "Herz verloren");
                        zeit += float(t) / TAKT;
                    }
                    const float m = 1.f / float(runden);
                    printf("  Können %.2f, Stufe %d, %d Helden: %4.0f s  %4.1f  %4.1f  %4.1f  %4.1f\n", k, st, n, zeit * m, z[0] * m, z[1] * m, z[2] * m, z[3] * m);
                }
    }
    printf("Leuchtturm: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
