// 6-5 „Der Staubkönig": jeder Angriff für sich, die drei Phasen, die Klangsteine und die Computerspieler darin.
// Aufruf: test_koenig [Runden]. Gibt Dauer und Neuversuche je Stufe und Spielerzahl aus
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
constexpr int SAAL = 0, KOENIG = 1;  // Kampfplätze
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt platz(std::array<int, 4> h, Stufe st, uint32_t saat, bool freunde) {
    Welt x;
    x.starteLevel(werte, plan, st, h, saat);
    for (auto& q : x.sp) q.computer = q.aktiv && freunde;
    x.nurSpielen(KOENIG);
    for (int t = 0; t < 12 * TAKT && (x.kampf < 0 || x.wellenPause > 0 || x.boss.z == BZ::Auftritt); t++) x.tick(NIX);
    return x;
}
static Gegner& koerper(Welt& x) { return x.ge[size_t(x.boss.teil[0])]; }
static void riese(Welt& x) {  // bis in die zweite Phase
    x.bossTest();
    for (int t = 0; t < 260; t++) {
        for (auto& p : x.sp) p.schutz = 9;
        x.tick(NIX);
    }
}
static void sturm(Welt& x) {
    riese(x), x.bossTest();
}
static void angriffe() {
    for (int a = 0; a < 6; a++)
        for (int st = 0; st < STUFEN; st++) {  // jeder Angriff endet, trifft den, der stehen bleibt, und danach ist eine Lücke
            Welt x = platz({0, st > 1 ? 1 : -1, -1, -1}, Stufe(st), uint32_t(7 + st), false);
            if (a > 2) riese(x);
            PRUEFE(x.koenig.riesig == (a > 2), "Angriff %d: riesig %d", a, x.koenig.riesig);
            int weh = 0, t = 0, lag = 0;
            V2 steh = x.feldMitte() + V2{1.5f, 3.f};
            x.sp[0].pos = steh;
            for (int k = 0; k < 12 && !weh; k++) {  // auf Leicht tut nur etwa jeder zweite Treffer weh
                for (int q = 0; q < 30; q++) x.boss.z = BZ::Luecke, x.boss.t = 0, x.sp[0].pos = steh, x.tick(NIX);
                x.bossTest(a);
                for (t = 0; t < 1800 && x.boss.z == BZ::Angriff; t++) {
                    x.sp[0].pos = steh, x.sp[0].leben = 6, x.sp[0].schutz = 0;
                    x.tick(NIX), weh += war(x, EA::Schmerz);
                    const V2 o = koerper(x).pos - x.feldMitte();
                    if (!std::isfinite(o.x) || std::fabs(o.x) > 15.1f || std::fabs(o.z) > 10.1f) PRUEFE(false, "Angriff %d: draußen %.1f/%.1f", a, double(o.x), double(o.z)), t = 9999;
                }
            }
            PRUEFE(x.boss.z == BZ::Luecke || a == 1, "Angriff %d Stufe %d: danach Zustand %d", a, st, int(x.boss.z));
            PRUEFE(!x.boss.luft && koerper(x).z != GZ::Entsteht, "Angriff %d: noch unverwundbar", a);
            PRUEFE(weh > 0, "Angriff %d Stufe %d trifft nie", a, st);
            if (a == 3) {
                for (int q = 0; q < 20; q++) x.tick(NIX), lag += x.boss.teil[1] >= 0 && x.koenig.hand.z == 4;
                PRUEFE(lag > 10, "die Hand bleibt nicht liegen");
            }
            if (st == 1) printf("  Angriff %d: %d Takte, %d Treffer beim Stehenbleiben\n", a, t, weh);
        }
    {  // Staubdecke: im Licht passiert nichts
        for (int drin = 0; drin < 2; drin++) {
            Welt x = platz({0, 1, -1, -1}, Stufe::Mittel, 5, false);
            riese(x), x.bossTest(5), x.tick(NIX);
            const V2 o = x.koenig.licht[0];
            PRUEFE(x.koenig.lichter == 1 && x.begehbar(o, 1.5f), "Licht liegt schlecht: %.1f/%.1f", double(o.x), double(o.z));
            int weh = 0;
            for (int t = 0; t < 400 && x.boss.z == BZ::Angriff; t++) {
                for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = o + V2{(i ? 1.f : -1.f) * (drin ? 1.f : 4.f), 0}, x.sp[size_t(i)].schutz = 0;
                x.tick(NIX), weh += war(x, EA::Schmerz);
            }
            PRUEFE(drin ? !weh : weh > 0, "im Licht %d: %d Treffer", drin, weh);
        }
    }
}
// Erst die Aufgabe: Kristalle zerschlagen, als Riese den Klangstein in der Faust wecken
static void aufgaben() {
    {
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3, false);
        const int voll = x.boss.leben;
        int klirr = 0;
        for (int k = 0; k < 3; k++) PRUEFE(x.koenig.kristall[size_t(k)] >= 0 && x.begehbar(x.ge[size_t(x.koenig.kristall[size_t(k)])].pos, .8f), "Kristall %d fehlt", k);
        for (int t = 0; t < 30 * TAKT && x.boss.z != BZ::Wanken; t++) {
            V2 o;
            E4 e{};
            if (!x.zielpunkt(0, o)) break;
            x.sp[0].pos = o + V2{0, 1.3f}, x.sp[0].schutz = 9;
            e[0].angriff = t % 10 < 4, e[0].ziel = {0, -1};
            x.tick(e), klirr += war(x, EA::StkSplittert);
            if (klirr < 3) PRUEFE(x.boss.leben == voll, "Schaden trotz Panzer");
        }
        PRUEFE(klirr == 3 && x.boss.z == BZ::Wanken, "Kristalle: %d, Zustand %d", klirr, int(x.boss.z));
    }
    for (int wie = 0; wie < 3; wie++) {  // 0 Y halten, 1 nichts tun, 2 nur draufhauen
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3, false);
        riese(x);
        const int voll = x.boss.leben;
        int faust = 0, kling = 0, steckt = 0, war4 = 0;
        for (int t = 0; t < 40 * TAKT && x.boss.z != BZ::Wanken; t++) {
            E4 e{};
            x.sp[0].schutz = 9, x.sp[0].leben = 9;
            if (x.koenig.hand.z == 4) {
                x.sp[0].pos = x.koenig.hand.o + V2{0, 1.9f}, x.sp[0].blick = {0, -1};
                e[0].sprung = wie == 0, e[0].angriff = wie == 2 && t % 10 < 4;
            } else x.sp[0].pos = x.feldMitte() + V2{(t / 200 % 2 ? 6.f : -6.f), 6};
            x.tick(e), faust += war(x, EA::StkFaust), kling += war(x, EA::PanzerKling);
            steckt += x.koenig.hand.z == 4 && war4 != 4, war4 = x.koenig.hand.z;
        }
        PRUEFE(wie ? !faust && x.boss.leben == voll && steckt > 2 : faust == 2 && x.boss.z == BZ::Wanken && x.boss.teil[3] >= 0, "Faust, Weg %d: %d-mal geweckt, steckte %d-mal", wie, faust, steckt);
        PRUEFE(wie != 2 || kling > 5, "kein Kling an der Faust");
    }
}
static void finale() {
    Welt x = platz({0, 1, -1, -1}, Stufe::Mittel, 3, false);
    PRUEFE(x.stkFarbe() < .2f, "am Anfang schon bunt");
    x.bossTest();
    PRUEFE(x.boss.z == BZ::Rappelt && x.haltepunkt == 1, "keine zweite Phase");
    for (int t = 0; t < 260; t++) x.sp[0].schutz = x.sp[1].schutz = 9, x.tick(NIX);
    PRUEFE(x.koenig.riesig, "nicht gewachsen");
    x.sp[1].z = SZ::Blase;
    x.bossTest();
    PRUEFE(x.boss.z == BZ::Zieht && x.haltepunkt == 2 && !x.koenig.riesig && x.sp[1].z != SZ::Blase, "kein Sturm: Zustand %d", int(x.boss.z));
    for (int t = 0; t < 600; t++) x.sp[0].schutz = x.sp[1].schutz = 9, x.tick(NIX);
    PRUEFE(x.boss.z == BZ::Zieht && x.stkKlingen() == 0, "klingt von allein");
    float bunt = x.stkFarbe();
    for (int k = 0; k < STK_STEINE; k++) {
        PRUEFE(x.begehbar(x.stkStein(k), .8f), "Klangstein %d steht nicht auf dem Platz", k);
        int klingt = 0, t = 0;
        for (; t < 400 && !klingt; t++) {
            E4 e{};
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = x.stkStein(k) + V2{i ? .9f : -.9f, .6f}, x.sp[size_t(i)].schutz = 9, e[size_t(i)].sprung = true;
            x.tick(e), klingt += war(x, EA::StkKlingt);
        }
        PRUEFE(klingt == 1 && t < 130, "Stein %d klingt nicht: %d Takte", k, t);
        PRUEFE(x.stkFarbe() > bunt, "keine Farbe dazu"), bunt = x.stkFarbe();
    }
    PRUEFE(x.koenig.stille > 0, "keine Stille");
    for (int t = 0; t < 300; t++) x.tick(NIX);
    PRUEFE(x.koenig.stille >= STK_STILLE && !x.koenig.fertig, "umarmt sich allein");
    int frei = 0, t = 0;
    for (; t < 900 && !frei; t++) {
        E4 e{};
        for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = x.feldMitte() + V2{i ? 1.4f : -1.4f, 1}, e[size_t(i)].sprung = true;
        x.tick(e), frei += war(x, EA::BossFrei);
    }
    PRUEFE(frei == 1 && x.stkFarbe() == 1, "nicht frei nach %d Takten", t);
    // Der Ring hat eine Lücke, und Springen hilft auch
    for (int wie = 0; wie < 3; wie++) {
        Welt y = platz({0, -1, -1, -1}, Stufe::Schwer, 3, false);
        sturm(y);
        int weh = 0, ringe = 0;
        for (int q = 0; q < 1500 && ringe < 3; q++) {
            const Gefahr* f = nullptr;
            for (auto& g : y.gf)
                if (g.lebt && g.form == GF::Ring && g.ring() < 6.5f && (!f || g.t > f->t)) f = &g;
            E4 e{};
            y.sp[0].schutz = f ? 0 : 9, y.sp[0].leben = 6;
            const V2 r = f ? f->nach : V2{0, 1};
            if (wie < 2 || !f) y.sp[0].pos = y.feldMitte() + r * (wie == 1 ? 5.f : -5.f);
            if (wie == 2 && f && f->wirkt()) e[0].hoch = f->ring() > 3.4f && f->ring() < 6;
            y.tick(e), weh += war(y, EA::Schmerz), ringe += war(y, EA::StkRing);
        }
        PRUEFE(wie ? !weh : weh > 0, "Ring, Weg %d: %d Treffer", wie, weh);
    }
    for (int h = 1; h < 3; h++) {  // Haltepunkte
        Welt y = platz({0, -1, -1, -1}, Stufe::Mittel, 4, false);
        h == 1 ? riese(y) : sturm(y);
        int neu = 0;
        for (int q = 0; q < 6000 && !neu; q++) y.sp[0].leben = std::min(1, y.sp[0].leben), y.sp[0].schutz = 0, y.tick(NIX), neu += war(y, EA::Neustart);
        PRUEFE(neu, "kein neuer Versuch");
        for (int q = 0; q < 400; q++) y.sp[0].schutz = 9, y.tick(NIX);
        PRUEFE(h == 1 ? y.koenig.riesig && y.boss.z != BZ::Zieht : y.boss.z == BZ::Zieht && y.koenig.sturm > 0, "Haltepunkt %d: riesig %d, Zustand %d", h, y.koenig.riesig, int(y.boss.z));
    }
}
// Was beim Unterbrechen und beim neuen Versuch übrig bleibt
static void reste() {
    for (int a : {3, 4}) {  // mitten im Angriff ins Wanken gebracht: nichts bleibt stehen
        Welt x = platz({0, 1, -1, -1}, Stufe::Mittel, 6, false);
        riese(x), x.bossTest(a);
        for (int t = 0; t < 80; t++) x.sp[0].schutz = x.sp[1].schutz = 9, x.tick(NIX);
        PRUEFE(a == 3 ? x.koenig.hand.z > 0 : x.koenig.wer >= 0, "Angriff %d hat nicht begonnen", a);
        x.boss.z = BZ::Wanken, x.boss.t = 1, x.boss.dauer = 90, x.tick(NIX);
        const bool rest = std::any_of(x.gf.begin(), x.gf.end(), [](auto& q) { return q.lebt && q.von == -1; });
        PRUEFE(!x.koenig.hand.z && x.koenig.wer < 0 && (a == 3 || !rest), "Angriff %d: Hand %d, Bekannter %d, Gefahr %d", a, x.koenig.hand.z, x.koenig.wer, rest);
    }
    for (int viele : {1, 3, 6}) {  // fertige Klangsteine überstehen den neuen Versuch
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 4, false);
        sturm(x);
        for (int k = 0; k < viele; k++) x.koenig.stein[size_t(k)] = 1;
        int neu = 0;
        for (int q = 0; q < 6000 && !neu; q++) x.sp[0].leben = std::min(1, x.sp[0].leben), x.sp[0].schutz = 0, x.tick(NIX), neu += war(x, EA::Neustart);
        PRUEFE(neu && x.stkKlingen() == viele && (x.koenig.stille > 0) == (viele == STK_STEINE), "%d Steine: danach %d, Stille %d", viele, x.stkKlingen(), x.koenig.stille);
    }
    int knapp = 0;
    for (uint32_t saat = 1; saat <= 60; saat++) {  // Staubdecke: Der Weg ins Licht ist für jeden zu schaffen
        const int n = 1 + int(saat % 4);
        Welt x = platz({0, n > 1 ? 1 : -1, n > 2 ? 2 : -1, n > 3 ? 3 : -1}, Stufe(saat / 4 % 4), saat, false);
        riese(x);
        const V2 m = x.feldMitte(), h = x.feldHalb();
        for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = m + V2{(i % 2 ? 1.f : -1.f) * (h.x - 1.5f), i < 2 ? h.z - 1.5f : 0.f}, x.sp[size_t(i)].schutz = 9;
        x.boss.ziel = 0, x.bossTest(5), x.tick(NIX);
        for (int i = 0; i < n; i++) {
            float d = 1e9f;
            for (int k = 0; k < x.koenig.lichter; k++) d = std::min(d, laenge(x.koenig.licht[size_t(k)] - x.sp[size_t(i)].pos) - STK_LICHT);
            knapp += d > float(x.koenig.bis - 30) / TAKT * 4.5f;
        }
    }
    PRUEFE(!knapp, "Licht zu weit weg: %d-mal", knapp);
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-6-5.json"), "6-5");
    PRUEFE(plan.kampf[KOENIG].boss == BA::Staubkoenig && plan.kampf[SAAL].zwillinge && plan.grau && plan.burg, "Leveldatei");
    angriffe(), aufgaben(), finale(), reste();
    puts("Staubkönig: gewonnen, Sekunden gesamt (Riese ab, Sturm ab), Neuversuche");
    for (float k : {.7f, .25f})
        for (int st = 0; st < STUFEN; st++)
            for (int n = 1; n <= 4; n++) {
                float zeit = 0, ab1 = 0, ab2 = 0;
                int gut = 0, neu = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = platz({r % 4, n > 1 ? (r + 1) % 4 : -1, n > 2 ? (r + 2) % 4 : -1, n > 3 ? (r + 3) % 4 : -1}, Stufe(st), uint32_t(11 + r * 7), true);
                    int t = 0, a = 0, b = 0;
                    for (; t < 900 * TAKT && !x.gewonnen && !x.verloren; t++) {
                        E4 e{};
                        for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), neu += war(x, EA::Neustart);
                        if (!a && x.koenig.riesig) a = t;
                        if (!b && x.koenig.sturm) b = t;
                    }
                    gut += x.gewonnen, zeit += float(t) / TAKT, ab1 += float(a) / TAKT, ab2 += float(b) / TAKT;
                }
                const float q = 1.f / float(runden);
                printf("  Können %.2f Stufe %d zu %d: %d/%d  %4.0f s (%.0f, %.0f)  %.1f\n", double(k), st, n, gut, runden, double(zeit * q), double(ab1 * q), double(ab2 * q), double(float(neu) * q));
                if (st < 2 || (st == 2 && k > .5f)) PRUEFE(gut == runden, "nicht geschafft");
            }
    printf("Staubkönig: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
