// W-2 „Das Donnerorchester": Blitzfeld, Kugelblitz, Blitzkette. Aufruf: test_donner [spur]
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static Werte werte;
static LevelPlan plan;
static int anzahl = 0, fehler = 0;
static bool spur = false;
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
static const char* PROBE = R"({"nummer": "W-2", "name": "Probe", "musik": "hoehle", "strand": true, "moor": true, "wolke": true, "haerte": [1, 1, 1, 1],
 "start": [0, 0], "ziel": [80, 0],
 "boden": [{"x": [-9, 46], "z": [-8, 8]}, {"x": [44, 54], "z": [-2, 2], "nach": "zwei0"}, {"x": [52, 90], "z": [-8, 8]}],
 "blitz": [[0, 0, 0], [6, 0, 1], [6, 4, 2]], "ableiter": [[66, 4], [74, -4]],
 "zwei": [{"was": "kette", "griffe": [[31.3, 0], [32, -4], [32, 4]], "tor": [42.5, 0], "ort": [49, 0]}],
 "weg": [[0, 0], [32, 0], [42, 0], [49, 0], [60, 0], [80, 0]], "dinge": [], "ziele": ["a", "b", "c"], "buch": {"vor": [], "nach": []},
 "kampf": [{"x": [60, 78], "z": [-7, 7], "wellen": [{"kugelblitz": 2}]}]})";
static Welt neu(int n, bool computer, uint32_t saat = 5) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = int((uint32_t(i) + saat) % HELDEN);
    x.starteLevel(werte, plan, Stufe::Mittel, h, saat);
    for (auto& p : x.sp) p.gelernt = p.aktiv, p.computer = p.aktiv && computer;
    return x;
}
static int zaehl(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
static void blitzfeld() {
    Welt x = neu(1, false);  // steht mitten im ersten Feld
    const int voll = x.sp[0].leben;
    int erster = -1, schlaege[3] = {0, 0, 0}, tick = 0;
    for (int t = 0; t < 4 * DO_LANG; t++) {
        const int vorher = x.takt;
        x.sp[0].pos = {0, 0};
        x.tick({}), tick += zaehl(x, EA::DonnerTick);
        if (x.sp[0].leben < voll && erster < 0) erster = vorher % DO_LANG;
        for (auto& q : x.ereignisse)
            if (q.art == EA::BlitzSchlag)
                for (int k = 0; k < 3; k++) schlaege[k] += laenge(q.pos - plan.blitz[size_t(k)].pos) < .1f;
    }
    PRUEFE(std::abs(erster - (DO_LANG - DO_SCHLAG)) <= 2, "getroffen bei Takt %d", erster);
    PRUEFE(schlaege[0] == 4 && schlaege[1] == 2 && schlaege[2] == 2, "Schläge %d %d %d", schlaege[0], schlaege[1], schlaege[2]);
    PRUEFE(tick == 16, "%d Ticks", tick);
    Welt y = neu(1, false);  // geht rechtzeitig weg
    const int da = y.sp[0].leben;
    for (int t = 0; t < 2 * DO_LANG; t++) {
        E4 e;
        if (y.sp[0].pos.x > -4) e[0].weg = {-1, 0};
        y.tick(e);
    }
    PRUEFE(y.sp[0].leben == da, "weggegangen und doch getroffen");
}
static int inKampf(Welt& x, int n) {
    for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = {68, float(i) * 2.4f - 2};
    x.tick({});
    for (auto& g : x.ge) g.lebt = false;
    const int s = x.erzeuge(Art::Kugelblitz, {70, 0});
    for (int t = 0; t < 120 && x.ge[size_t(s)].z == GZ::Entsteht; t++) x.tick({});
    return s;
}
static void kugelblitz() {
    {  // Hiebe schubsen ihn nur, erst am Ableiter wird er verwundbar
        Welt x = neu(1, false);
        const int s = inKampf(x, 1);
        auto& g = x.ge[size_t(s)];
        int fliegt = 0, leer = 0;
        for (int t = 0; t < 900 && !leer && g.lebt; t++) {
            auto& p = x.sp[0];
            p.leben = 60;
            const V2 hin = norm(plan.ableiter[0] - g.pos);
            if (g.zahl == 0) p.pos = g.pos - hin * 1.1f, p.blick = hin;  // von der richtigen Seite
            E4 e;
            e[0].weg = hin * .1f, e[0].angriff = t % 30 < 2;
            const int l = g.leben;
            x.tick(e), fliegt += zaehl(x, EA::KbFliegt), leer += zaehl(x, EA::KbEntlaedt);
            PRUEFE(g.leben == l || g.zahl == 3, "geladen verliert er Leben");
        }
        PRUEFE(fliegt >= 1 && fliegt < 6 && leer == 1 && g.zahl == 3 && x.ableiterRuhe[0] > 0, "%d mal geschubst, entladen %d, zahl %d", fliegt, leer, g.zahl);
        for (int t = 0; t < 300 && g.lebt; t++) {
            x.sp[0].pos = g.pos - V2{1, 0}, x.sp[0].blick = {1, 0};
            E4 e;
            e[0].weg = {.1f, 0}, e[0].angriff = t % 30 < 2;
            x.tick(e);
        }
        PRUEFE(!g.lebt, "das Fünkchen lebt noch: %d Leben, zahl %d", g.leben, g.zahl);
    }
    for (int weit = 0; weit < 2; weit++) {  // stehen sie beisammen, springt er weiter. Mit Abstand nicht
        Welt x = neu(2, false);
        inKampf(x, 2);
        int kette = 0, sprung = 0;
        for (int t = 0; t < 1500; t++) {
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].leben = 60, x.sp[size_t(i)].pos = {68, weit ? -5 + 10.f * i : 1.4f * i};
            x.tick({});
            for (auto& q : x.ereignisse)
                if (q.art == EA::KbKnistert) sprung++, kette += q.nach.z > 0;
        }
        PRUEFE(sprung > 2 && (kette > 0) == !weit, "%s: %d Sprünge, %d davon weiter", weit ? "auseinander" : "beisammen", sprung, kette);
    }
}
static void kette() {
    auto reihe = [&](Welt& x, int n, bool haelt, int takte) {  // alle auf ihrem Platz
        struct { int gut = 0, reisst = 0, weh = 0; } r;
        for (int t = 0; t < takte && !x.zwei[0].offen; t++) {
            E4 e;
            const V2 a = x.keWolke(0), b = plan.zwei[0].tor;
            for (int i = 0; i < n; i++) x.sp[size_t(i)].leben = std::max(x.sp[size_t(i)].leben, 20), x.sp[size_t(i)].pos = a + (b - a) * (float(i + 1) / 4), e[size_t(i)].hilf = haelt && t % DO_LANG > 10;
            x.tick(e);
            for (auto& q : x.ereignisse) r.gut += q.art == EA::KetteGut, r.reisst += q.art == EA::KetteReisst, r.weh += q.art == EA::KetteReisst && q.wert > 0;
        }
        return r;
    };
    {
        Welt x = neu(3, false);
        const auto r = reihe(x, 3, true, 6 * DO_LANG);
        PRUEFE(x.zwei[0].offen && r.gut == KE_LAMPEN && !r.reisst, "zu dritt: offen %d, %d gut, %d gerissen", int(x.zwei[0].offen), r.gut, r.reisst);
    }
    {
        Welt x = neu(3, false);
        const auto r = reihe(x, 3, false, 4 * DO_LANG);
        PRUEFE(!x.zwei[0].offen && r.reisst > 2 && !r.weh, "niemand hält: offen %d, %d gerissen, %d weh", int(x.zwei[0].offen), r.reisst, r.weh);
    }
    {
        Welt x = neu(3, false);
        const auto r = reihe(x, 2, true, 4 * DO_LANG);
        PRUEFE(!x.zwei[0].offen && r.weh > 2, "einer fehlt: offen %d, %d weh", int(x.zwei[0].offen), r.weh);
    }
    for (int n = 3; n <= 4; n++)
        for (uint32_t saat = 1; saat <= 4; saat++) {
            Welt x = neu(n, true, saat);
            for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = {30, float(i) - 1.5f};
            x.sp[1].rettet = 0;  // eben noch hat er jemanden geweckt
            int t = 0, blasen = 0;
            for (; t < 60 * TAKT && !x.zwei[0].offen; t++) {
                E4 e;
                for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .8f);
                x.tick(e), blasen += zaehl(x, EA::Blase);
            }
            if (spur) printf("  %d Computer: %d s, %d Blasen\n", n, t / TAKT, blasen);
            PRUEFE(x.zwei[0].offen && blasen < 2, "%d Computer, Saat %u: nach %d s offen %d, %d Blasen", n, saat, t / TAKT, int(x.zwei[0].offen), blasen);
        }
}
static void wecken() {  // Einen Freund wecken geht vor: Y gehört sonst der Kette, und wer allein übrig ist, käme nie weiter
    Welt x = neu(3, false, 3);
    const V2 m = (x.keWolke(0) + plan.zwei[0].tor) * .5f;
    for (int i = 0; i < 3; i++) x.sp[size_t(i)].pos = m + V2{0, .5f * float(i)};
    for (int i = 1; i < 3; i++) x.sp[size_t(i)].z = SZ::Blase, x.sp[size_t(i)].leben = 0, x.sp[size_t(i)].t = 0;
    int t = 0;
    for (; t < 20 * TAKT && (x.sp[1].z == SZ::Blase || x.sp[2].z == SZ::Blase); t++) {
        E4 e;
        e[0].hilf = e[0].sprung = t % 200 > 3;
        x.tick(e);
    }
    PRUEFE(x.sp[1].z != SZ::Blase && x.sp[2].z != SZ::Blase, "an der Kette nach %d s nicht wach", t / TAKT);
}
static void ecke() {  // in der Ecke gefangen? Er prallt ab und fliegt wieder ins Feld
    Welt x = neu(1, false, 7);
    x.zwei[0].offen = true, x.sp[0].pos = {64, 0};
    for (int t = 0; t < 600 && !std::any_of(x.ge.begin(), x.ge.end(), [](auto& q) { return q.lebt && q.art == Art::Kugelblitz && q.z != GZ::Entsteht; }); t++) x.sp[0].leben = x.sp[0].maxLeben, x.tick({});
    int g = -1;
    for (int i = 0; i < MAX_GEGNER; i++)
        if (x.ge[size_t(i)].lebt && x.ge[size_t(i)].art == Art::Kugelblitz && !x.ge[size_t(i)].kommt) g = i;
    PRUEFE(g >= 0 && x.kampf == 0, "kein Kugelblitz da");
    if (g < 0) return;
    auto& q = x.ge[size_t(g)];
    q.pos = {77.4f, 6.4f}, q.z = GZ::Laeuft, q.blitz = 0, q.zahl = 0;
    x.sp[0].pos = {76, 5};
    q.zahl = 2, q.frist = 0, q.nach = {7, 7};
    for (int t = 0; t < 25; t++) x.tick({});
    PRUEFE(q.pos.x < 76.2f && q.pos.z < 5.2f, "klemmt in der Ecke bei %.1f/%.1f", q.pos.x, q.pos.z);
}
static void alleWeg() {  // alle drei zugleich in der Blase, mitten auf dem Weg: Es geht dort weiter, solange Federn da sind
    Welt x = neu(3, false, 5);
    PRUEFE(x.kampf < 0, "Kampf %d", x.kampf);
    for (int i = 0; i < 3; i++) x.sp[size_t(i)].z = SZ::Blase, x.sp[size_t(i)].t = 0, x.sp[size_t(i)].leben = 0;
    for (int t = 0; t < 200; t++) x.tick({});
    int frei = 0;
    for (int i = 0; i < 3; i++) frei += x.sp[size_t(i)].z != SZ::Blase;
    PRUEFE(frei == 3 && !x.verloren && x.federn > 0 && x.warteschlange.empty(), "%d frei, verloren %d, %d Federn", frei, int(x.verloren), x.federn);
}
static void kampf() {  // Computerfreunde werden mit zwei Kugelblitzen fertig
    int zeit = 0;
    for (uint32_t saat = 1; saat <= 6; saat++) {
        Welt x = neu(3, true, saat);
        x.zwei[0].offen = true;
        for (int i = 0; i < 3; i++) x.sp[size_t(i)].pos = {60, float(i) * 1.5f - 1.5f};
        int t = 0;
        for (; t < 120 * TAKT && !x.gewonnen && !x.verloren; t++) {
            E4 e;
            for (int i = 0; i < 3; i++) e[size_t(i)] = computerspieler(x, i, .8f);
            x.tick(e);
        }
        PRUEFE(x.gewonnen, "Saat %u: nach %d s nicht fertig, Kampf %d", saat, t / TAKT, x.kampf);
        zeit += t / TAKT;
    }
    printf("  Kampf mit Kugelblitzen: %d s\n", zeit / 6);
}
int main(int n, char** a) {
    spur = n > 1 && !strcmp(a[1], "spur");
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(PROBE, "W-2");
    blitzfeld(), kugelblitz(), kette(), wecken(), ecke(), alleWeg(), kampf();
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
