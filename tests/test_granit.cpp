// 9-5: Opa Granit wacht auf, und das Dorf in Not. Aufruf: test_granit [boss|dorf [Runden [Stufe]]]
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
    static void ansage(Welt& x, int a) { x.bossAnsage(a, 60); }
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
static E4 rechner(Welt& x, float k) {
    E4 e;
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
    return e;
}
static Welt vorIhm(int n, Stufe st = Stufe::Mittel, uint32_t saat = 5) {
    Welt x = neu(n, st, saat);
    stelle(x, plan.kampf[4].f.mitte() + V2{-10, 0});
    for (int t = 0; t < 900 && x.boss.art != BA::Granit; t++) {
        E4 e;
        for (auto& q : e) q.weg = {1, 0};
        x.tick(e);
    }
    for (int t = 0; t < 600 && x.boss.z != BZ::Laeuft; t++) x.tick(E4{});
    return x;
}
static void heil(Welt& x) {
    for (auto& p : x.sp)
        if (p.aktiv && p.z != SZ::Blase) p.leben = p.maxLeben;
}
static bool steckt(Welt& x, int moos) {  // lockt die Faust auf dieses Moos und geht im letzten Moment weg
    Pruefer::ansage(x, 0);
    for (int t = 0; t < 500 && !x.grSteckt(); t++) {
        for (int i = 0; i < 4; i++)
            if (x.sp[size_t(i)].aktiv) x.sp[size_t(i)].pos = x.granit.gesperrt ? x.grMoos(moos) + V2{(float(i) - 1.5f) * 1.2f, moos == 1 ? 5.f : -4.f} : x.grMoos(moos);
        heil(x), x.tick(E4{});
        if (x.boss.z != BZ::Angriff && x.boss.z != BZ::Wanken) return false;
    }
    return x.grSteckt();
}
static void faust() {
    for (int m = 0; m < GR_MOOSE; m++) {  // auf jedem Moos bleibt sie stecken
        Welt x = vorIhm(2);
        PRUEFE(x.boss.art == BA::Granit && x.boss.z == BZ::Laeuft, "Opa Granit ist wach");
        PRUEFE(steckt(x, m) && x.boss.z == BZ::Wanken && x.granit.platt[size_t(m)] > 0, "Moos %d: Die Faust steckt", m);
        PRUEFE(x.sp[0].leben == x.sp[0].maxLeben && x.sp[1].leben == x.sp[1].maxLeben, "wer weggeht, dem passiert nichts");
    }
    {  // auf dem Stein bleibt sie nicht stecken
        Welt x = vorIhm(1);
        Pruefer::ansage(x, 0);
        int daneben = 0;
        const V2 o = x.feldMitte() + V2{4, 6.5f};
        for (int t = 0; t < 400 && !daneben; t++) x.sp[0].pos = x.granit.gesperrt ? o + V2{-7, -4} : o, x.tick(E4{}), daneben += zaehl(x, EA::GrDaneben);
        PRUEFE(daneben == 1 && !x.grSteckt(), "auf Stein: daneben");
        const int vorher = x.boss.leben;
        Pruefer::hau(x, x.boss.teil[0], 20, {0, -1}, 0);
        PRUEFE(vorher - x.boss.leben > 0 && vorher - x.boss.leben <= 9, "die Faust ist aus Stein: %d von 20", vorher - x.boss.leben);
    }
    {  // Ohne Kitzeln hält es kurz, mit Kitzeln viel länger
        int lang[2] = {0, 0};
        for (int mit = 0; mit < 2; mit++) {
            Welt x = vorIhm(1);
            PRUEFE(steckt(x, 1), "steckt");
            x.sp[0].pos = x.grDaumen();
            E4 e;
            e[0].hilf = e[0].sprung = mit;
            for (; lang[mit] < 1500 && x.grSteckt(); lang[mit]++) heil(x), x.tick(e);
        }
        PRUEFE(lang[0] < 230 && lang[1] > 2 * lang[0], "ohne %d, mit Kitzeln %d Takte", lang[0], lang[1]);
    }
    for (int m = 0; m < GR_MOOSE; m++) {  // den Arm hinauf, über die Kiesel, oben hauen, dann rutscht er herunter
        Welt x = vorIhm(2);
        PRUEFE(steckt(x, m), "steckt");
        x.sp[0].pos = x.grGelenk() + V2{0, .5f}, x.sp[1].pos = x.grDaumen();
        const int vorher = x.boss.leben;
        int hoch = 0, oben = 0, haut = 0, runter = 0, drueber = 0;
        for (int t = 0; t < 1500 && x.boss.z != BZ::Befreit && !runter; t++) {
            E4 e;
            e[1].hilf = e[1].sprung = true;
            e[0].weg = {0, -1};
            for (float k : x.granit.kiesel) e[0].hoch |= k > x.granit.auf[0] && k - x.granit.auf[0] < .16f;
            if (x.granit.auf[0] >= 1) e[0] = Eingabe{}, e[0].angriff = t % 20 < 3;
            heil(x), x.tick(e), hoch += zaehl(x, EA::GrHoch), oben += zaehl(x, EA::GrOben), haut += zaehl(x, EA::GrHaut), runter += zaehl(x, EA::GrRutscht), drueber += zaehl(x, EA::GrDrueber);
            if (x.granit.auf[0] > 0) PRUEFE(laenge(x.sp[0].pos - x.grAufArm(x.granit.auf[0])) < 2.2f, "er bleibt auf dem Arm (%.1f)", double(laenge(x.sp[0].pos - x.grAufArm(x.granit.auf[0]))));
            else if (!x.amArm(0)) PRUEFE(x.sp[0].pos.z > plan.kampf[4].f.a.z - 1.7f, "er bleibt auf dem Platz (%.1f)", double(x.sp[0].pos.z));
            if (x.granit.auf[0] >= 1 && haut > 4) PRUEFE(laenge(x.sp[0].pos - x.grSchulter()) < 1.6f, "oben steht er am Ohr (%.1f)", double(laenge(x.sp[0].pos - x.grSchulter())));
        }
        PRUEFE(hoch == 1 && oben == 1 && haut > 8 && runter == 1, "Moos %d: hoch %d, oben %d, haut %d, rutscht %d", m, hoch, oben, haut, runter);
        PRUEFE(vorher - x.boss.leben > x.boss.maxLeben / 12, "oben tut es: %d von %d", vorher - x.boss.leben, x.boss.maxLeben);
        for (int t = 0; t < 90; t++) x.tick(E4{});
        PRUEFE(x.granit.auf[0] == 0 && x.sp[0].z != SZ::Blase, "wieder unten");
    }
    {  // Wer nicht hüpft, stolpert, verliert aber kein Herz
        Welt x = vorIhm(2);
        PRUEFE(steckt(x, 0), "steckt");
        x.sp[0].pos = x.grGelenk() + V2{0, .5f}, x.sp[1].pos = x.grDaumen();
        x.granit.kieselT = 5;
        int stolpert = 0;
        const int leben = x.sp[0].leben;
        for (int t = 0; t < 200; t++) {
            E4 e;
            e[1].hilf = e[1].sprung = true, e[0].weg = {0, -1};
            x.tick(e), stolpert += zaehl(x, EA::GrStolpert);
        }
        PRUEFE(stolpert > 0 && x.sp[0].leben == leben, "stolpert %d, Leben %d von %d", stolpert, x.sp[0].leben, leben);
    }
    {  // Auf dem Arm springt man wie überall: sofort, kurz, lang, doppelt
        float hoch[3] = {}, erst[3] = {};
        for (int wie = 0; wie < 3; wie++) {  // 0 kurz, 1 lang, 2 doppelt
            Welt x = vorIhm(2);
            PRUEFE(steckt(x, 0), "steckt");
            x.sp[1].pos = x.grDaumen(), x.sp[0].pos = x.grGelenk(), x.granit.auf[0] = .3f;
            E4 e;
            e[1].hilf = e[1].sprung = true, x.tick(e);
            int zwei = 0;
            for (int t = 0; t < 60; t++) {
                x.granit.kieselT = 999, x.granit.kiesel.clear();
                e[0].hoch = t < (wie ? 14 : 2) || (wie == 2 && t > 19 && t < 32);
                x.tick(e), zwei += zaehl(x, EA::Sprung);
                hoch[wie] = std::max(hoch[wie], x.sp[0].y);
                if (t == 1) erst[wie] = x.sp[0].y;
            }
            PRUEFE(zwei == 1 + (wie == 2) && x.granit.auf[0] > 0, "Arm: %d Sprünge", zwei);
        }
        PRUEFE(erst[0] > .1f && hoch[1] > hoch[0] + .3f && hoch[2] > hoch[1] + .4f, "Arm: kurz %.2f, lang %.2f, doppelt %.2f", double(hoch[0]), double(hoch[1]), double(hoch[2]));
    }
    for (int st = 0; st < STUFEN; st++) {  // Klatscher, Wischer und Hatschi treffen den, der stehen bleibt, und den Hüpfer nicht
        for (int a = 1; a < 4; a++) {
            Welt x = vorIhm(1, Stufe(st));
            Pruefer::ansage(x, a);
            const int leben = x.sp[0].leben;
            int t = 0;
            for (; t < 900 && x.boss.z == BZ::Angriff && x.sp[0].leben == leben && x.sp[0].schutz < 50 && x.sp[0].z != SZ::Blase; t++) x.sp[0].pos = x.feldMitte() + V2{0, 1}, x.tick(E4{});
            if (a != 1 || st > 1) PRUEFE(x.sp[0].leben < leben || x.sp[0].schutz >= 50, "Stufe %d, Angriff %d trifft den, der stehen bleibt", st, a);
        }
    }
}
static void bossMessen(int runden, int nur, bool streng) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            if (nur >= 0 && nur != st) continue;
            for (float k : {.35f, .7f, 1.f}) {
                int gut = 0, sek = 0, male = 0, oben = 0, stolpert = 0, blasen = 0;
                for (int r = 1; r <= runden; r++) {
                    Welt x = vorIhm(n, Stufe(st), uint32_t(r));
                    int t = 0;
                    for (; t < 60 * 400 && x.boss.z != BZ::Befreit && !x.verloren; t++) {
                        if (streng) heil(x);
                        x.tick(rechner(x, k)), oben += zaehl(x, EA::GrOben), stolpert += zaehl(x, EA::GrStolpert), blasen += zaehl(x, EA::Blase);
                    }
                    gut += x.boss.z == BZ::Befreit, sek += t / 60, male += x.granit.male;
                }
                printf("Granit Stufe %d, %d Helden, können %.2f: %d von %d, %d s, steckt %.1f, oben %.1f, stolpert %.1f, Blasen %.1f\n", st, n, double(k), gut, runden, sek / runden, double(male) / runden, double(oben) / runden, double(stolpert) / runden, double(blasen) / runden);
                if (streng && n > 1) PRUEFE(gut == runden, "Granit Stufe %d, %d Helden, können %.2f hängt", st, n, double(k));
            }
        }
}
// Nur einer spielt, die anderen stehen herum
static void allein() {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            Welt x = vorIhm(n, Stufe(st), 3);
            int t = 0, oben = 0, haut = 0, blasen = 0, faust = 0, daneben = 0;
            for (; t < 60 * 420 && x.boss.z != BZ::Befreit && !x.verloren; t++) {
                heil(x);
                E4 e;
                e[0] = computerspieler(x, 0, .7f);
                x.tick(e), oben += zaehl(x, EA::GrOben), haut += zaehl(x, EA::GrHaut), blasen += zaehl(x, EA::Blase), faust += zaehl(x, EA::GrSaust), daneben += zaehl(x, EA::GrDaneben);
            }
            printf("Einer von %d, Stufe %d: %d s, befreit %d, Faust %d, daneben %d, steckt %d, oben %d, haut %d, Blasen %d, Leben %d von %d\n", n, st, t / 60, x.boss.z == BZ::Befreit, faust, daneben, x.granit.male, oben, haut, blasen, x.boss.leben, x.boss.maxLeben);
            PRUEFE(x.boss.z == BZ::Befreit, "einer von %d, Stufe %d: Er wird nicht fertig", n, st);
        }
}
static Welt aufDemKopf(int n, Stufe st, uint32_t saat) {
    Welt x = neu(n, st, saat);
    stelle(x, plan.kampf[5].f.mitte() - V2{9, 0});
    for (int t = 0; t < 1200 && !(x.dnLaeuft() && x.wellenPause <= 0); t++) x.tick(rechner(x, 1));
    return x;
}
static void dorfMessen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            if (nur >= 0 && nur != st) continue;
            for (float k : {.35f, .7f, 1.f}) {
                int gut = 0, sek = 0, faellt = 0, weiter = 0;
                for (int r = 1; r <= runden; r++) {
                    Welt x = aufDemKopf(n, Stufe(st), uint32_t(r));
                    PRUEFE(x.dnLaeuft(), "das Dorf ist in Not");
                    int t = 0;
                    for (; t < 60 * 420 && x.dnLaeuft(); t++) x.tick(rechner(x, k)), faellt += zaehl(x, EA::DnFaellt), weiter += zaehl(x, EA::DnWeiter);
                    gut += t < 60 * 420, sek += t / 60;
                }
                printf("Dorf Stufe %d, %d Helden, können %.2f: %d von %d, %d s, gefallen %.1f, noch einmal %.1f\n", st, n, double(k), gut, runden, sek / runden, double(faellt) / runden, double(weiter) / runden);
                PRUEFE(gut == runden, "Dorf Stufe %d, %d Helden, können %.2f hängt", st, n, double(k));
            }
        }
}
static void dorf() {
    for (int st = 0; st < STUFEN; st++) {  // Wer nichts tut, dem fallen die Häuser herunter, und er gewinnt auch nicht von selbst
        int summe = 0;
        for (uint32_t r = 1; r <= 8; r++) {
            Welt x = aufDemKopf(2, Stufe(st), r);
            for (auto& p : x.sp) p.computer = false;
            int t = 0;
            for (; t < 60 * 200 && x.dnLaeuft(); t++) x.tick(E4{}), summe += zaehl(x, EA::DnFaellt);
            PRUEFE(x.dnLaeuft(), "Stufe %d, Runde %u: keiner tut etwas, und nach %d s ist es geschafft", st, r, t / 60);
            PRUEFE(x.sp[0].z != SZ::Blase && x.sp[0].leben > 0, "das tut nicht weh");
        }
        printf("Dorf Stufe %d, keiner tut etwas: gefallen %.1f\n", st, summe / 8.);
        PRUEFE(summe > 8 * 6, "Stufe %d: keiner tut etwas, trotzdem fallen im Schnitt nur %.1f", st, summe / 8.);
    }
}
int main(int argc, char** argv) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("9-5");
    const int runden = argc > 2 ? atoi(argv[2]) : 8, nur = argc > 3 ? atoi(argv[3]) : -1;
    if (argc > 1 && !strcmp(argv[1], "boss")) return bossMessen(runden, nur, false), 0;
    if (argc > 1 && !strcmp(argv[1], "allein")) return allein(), fehler != 0;
    if (argc > 1) return dorfMessen(runden, nur), 0;
    faust(), allein(), dorf(), bossMessen(2, -1, true), dorfMessen(2, -1);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
