// W-4 „Der große Vogelzug": abwechselnd vorn fliegen, Windschatten, Böe, langer Drache, Papierdrache. Aufruf: test_vogelzug [spur]
#include <algorithm>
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
static const char* PROBE = R"({"nummer": "W-4", "name": "Probe", "musik": "hoehle", "strand": true, "moor": true, "wolke": true, "haerte": [1, 1, 1, 1],
 "start": [0, 0], "ziel": [150, 0],
 "boden": [{"x": [-9, 26], "z": [-8, 8]}, {"x": [24, 74], "z": [-15, 15], "nass": true}, {"x": [72, 160], "z": [-8, 8]}],
 "zwei": [{"was": "flug", "griffe": [[20, 0], [72, 0]], "ort": [46, 0], "lang": 330, "kommt": []}],
 "weg": [[0, 0], [20, 0], [72, 0], [90, 0], [110, 0], [150, 0]], "dinge": [], "ziele": ["a", "b", "c"], "buch": {"vor": [], "nach": []},
 "kampf": [{"x": [90, 112], "z": [-7, 7], "wellen": [{"papierdrache": 2, "knochling": 2}]}]})";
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
static Welt oben(int n, bool computer, uint32_t saat = 5) {  // schon in der Luft
    Welt x = neu(n, computer, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = {19.f + float(i % 2), float(i) - 1.5f};
    for (int t = 0; t < 400 && (!x.vzFliegt() || x.zug.t <= VZ_AB + 1); t++) x.tick({});
    PRUEFE(x.vzFliegt(), "die Gänse heben nicht ab");
    return x;
}
static E4 rechner(const Welt& x, float k) {
    E4 e;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
    return e;
}
static void hin(Eingabe& e, V2 d) { e.weg = laenge(d) > .15f ? norm(d) * std::min(1.f, laenge(d)) : V2{}; }
static void abflug() {  // erst wenn alle da sind
    Welt x = neu(3, false);
    x.sp[0].pos = {20, 0}, x.sp[1].pos = {19, 1}, x.sp[2].pos = {5, 0};
    for (int t = 0; t < 300; t++) x.tick({});
    PRUEFE(!x.vzFliegt(), "fliegt los, obwohl einer fehlt");
    x.sp[2].pos = {20, -1.4f};
    int da = 0;
    for (int t = 0; t < 80; t++) x.tick({}), da += zaehl(x, EA::VzAlleDa);
    PRUEFE(x.vzFliegt() && da == 1, "alle da und fliegt nicht");
}
static void wechsel() {
    {  // Nichtstun gewinnt nie: der Erste wird müde, das Gewitter holt alle ein
        Welt x = oben(3, false);
        x.stufe = Stufe::Hardcore;
        int matt = 0, blitz = 0;
        for (int t = 0; t < 90 * TAKT && x.vzFliegt() && !x.verloren; t++) {
            x.tick({}), matt += zaehl(x, EA::VzMatt), blitz += zaehl(x, EA::VzBlitz);
        }
        PRUEFE(!x.zwei[0].offen && matt > 0 && blitz > 2, "ohne Tasten angekommen: %d, %d mal müde, %d Blitze", int(x.zwei[0].offen), matt, blitz);
    }
    {  // Wer sich abwechselt, kommt ohne Kratzer an
        Welt x = oben(3, false);
        int dran = 0, gut = 0, blitz = 0, matt = 0, t = 0;
        for (; t < 90 * TAKT && x.vzFliegt(); t++) {
            if (x.zug.puste[size_t(dran)] < .4f) dran = (dran + 1) % 3;
            E4 e;
            for (int i = 0; i < 3; i++) {
                const int r = (i - dran + 3) % 3;
                hin(e[size_t(i)], V2{r ? -.6f : 2.2f, r == 1 ? 1.f : r == 2 ? -1.f : 0.f} - x.zug.o[size_t(i)]);
            }
            x.tick(e);
            blitz += zaehl(x, EA::VzBlitz), matt += zaehl(x, EA::VzMatt);
            for (auto& q : x.ereignisse) gut += q.art == EA::VzVorn && q.nach.x > 0;
        }
        PRUEFE(x.zwei[0].offen && gut >= 4 && !blitz && !matt, "abgewechselt: offen %d, %d gute Wechsel, %d Blitze, %d matt", int(x.zwei[0].offen), gut, blitz, matt);
        PRUEFE(std::fabs(x.sp[0].pos.x - 72) < 4 && !x.vzFliegt(), "gelandet bei %.1f", x.sp[0].pos.x);
        if (spur) printf("  Flug %d s, %d Wechsel\n", t / TAKT, gut);
    }
}
static void lenken() {  // jede Taste antwortet sofort, und es zappelt nicht
    Welt x = oben(3, false);
    for (int t = 0; t < 40; t++) x.tick({});
    const V2 a = x.zug.o[1];
    E4 e;
    e[1].weg = {0, x.zug.o[1].z > 0 ? 1.f : -1.f};
    for (int t = 0; t < 12; t++) x.tick(e);
    PRUEFE(std::fabs(x.zug.o[1].z - a.z) > .5f, "nach 12 Takten erst %.2f m", x.zug.o[1].z - a.z);
    for (int t = 0; t < 20; t++) x.tick({});
    const V2 b = x.zug.o[1];
    for (int t = 0; t < 30; t++) x.tick({});
    PRUEFE(laenge(x.zug.o[1] - b) < .3f, "wandert ohne Taste um %.2f m", laenge(x.zug.o[1] - b));
    int r = 0;
    for (int w = 0; w < 4; w++) {  // B, Y, R und Sprung rollen alle
        for (int t = 0; t < 50; t++) x.tick({});
        E4 f;
        (w == 0 ? f[1].hoch : w == 1 ? f[1].hilf : w == 2 ? f[1].renn : f[1].sprung) = true;
        x.zug.puste[1] = 1, x.tick(f), r += zaehl(x, EA::VzRolle);
    }
    PRUEFE(r == 4, "nur %d von 4 Tasten rollen", r);
    for (int t = 0; t < 50; t++) x.tick({});
    E4 f;
    f[1].hoch = true, x.zug.puste[1] = .02f, x.tick(f);
    PRUEFE(zaehl(x, EA::VzNein) == 1, "ohne Puste keine Antwort");
}
static void wolken() {
    for (int rollt = 0; rollt < 2; rollt++) {
        Welt x = oben(3, false);
        const float z = x.zug.o[0].z;
        plan.flug[0].dinge = {{x.zug.s + 8, z, 1.4f, VD_WOLKE}};
        x.plan.flug[0].dinge = plan.flug[0].dinge, x.zug.weg.assign(1, 0);
        const int l = x.sp[0].leben;
        int bums = 0;
        for (int t = 0; t < 130; t++) {
            E4 e;
            const float dx = x.plan.flug[0].dinge[0].s - x.zug.s - x.zug.o[0].x;
            e[0].hoch = rollt && dx < 1.9f && dx > 0, e[0].weg = {rollt && dx < 2 && dx > -1 ? 1.f : 0.f, 0};
            x.zug.puste[0] = 1, x.tick(e), bums += std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [](auto& q) { return q.art == EA::VzBums && q.wert == 0; });
        }
        PRUEFE((x.sp[0].leben < l) == !rollt && (bums > 0) == !rollt, "Wolke, rollt %d: %d Leben weg, %d Rumse", rollt, l - x.sp[0].leben, bums);
        plan.flug[0].dinge.clear();
    }
}
static void boe() {
    Welt x = oben(3, false);
    x.plan.flug[0].dinge = {{x.zug.s + 14, 0, 1, VD_BOE}}, x.zug.weg.assign(1, 0);
    const float vorn = x.zug.o[0].x, hinten = x.zug.o[1].x;
    int sagt = 0, weht = 0;
    for (int t = 0; t < VZ_BOE_SAGT + VZ_BOE + 2; t++) {
        E4 e;
        e[0].weg = {t > 82 ? .5f : 0.f, 0};
        x.zug.puste[0] = 1, x.tick(e), sagt += zaehl(x, EA::VzBoeSagt), weht += zaehl(x, EA::VzBoe);
    }
    PRUEFE(sagt == 1 && weht == 1 && std::fabs(x.zug.o[1].x - hinten) < 1.2f && std::fabs(x.zug.o[0].x - vorn) < 1.5f, "Böe: %d/%d, vorn %.1f, hinten %.1f", sagt, weht, x.zug.o[0].x - vorn, x.zug.o[1].x - hinten);
}
static void schuesse() {  // jeder Held trifft auf seine Art
    for (int h = 0; h < HELDEN; h++) {
        Welt x = neu(3, false, uint32_t(h));
        for (int i = 0; i < 3; i++) x.sp[size_t(i)].pos = {19.f + float(i % 2), float(i) - 1.f};
        for (int t = 0; t < 400 && (!x.vzFliegt() || x.zug.t <= VZ_AB + 1); t++) x.tick({});
        for (int k = 0; k < 2; k++) x.zug.feind[size_t(k)] = {true, false, x.zug.o[0] + V2{2.6f + float(k), 0}, {0, 0}, 0};
        int traf = 0, schuss = 0;
        for (int t = 0; t < 120; t++) {
            E4 e;
            e[0].angriff = true;
            x.tick(e), traf += zaehl(x, EA::VzTrifft), schuss += zaehl(x, EA::VzSchuss);
        }
        PRUEFE(traf == 2 && schuss >= 3, "Held %d: %d Treffer, %d Schüsse", int(x.sp[0].held), traf, schuss);
    }
}
static void langerDrache() {
    Welt x = oben(3, false);
    x.plan.flug[0].drache = x.zug.s + 1;
    auto& d = x.zug.drache;
    for (int t = 0; t < 200 && d.z != VK_SCHWEBT; t++) x.zug.puste.fill(1), x.tick({});
    const int voll = d.leben;
    for (int t = 0; t < 150; t++) {  // ohne Halter geht jeder Schuss daneben
        E4 e;
        for (int i = 0; i < 3; i++) e[size_t(i)].angriff = true, x.sp[size_t(i)].leben = 20;
        x.zug.puste.fill(1), x.tick(e);
    }
    PRUEFE(d.leben == voll && d.haelt < 0, "ohne Halter %d von %d", d.leben, voll);
    int schleifen = 0, fasst = 0, los = 0, t = 0;
    for (; t < 100 * TAKT && x.vzFliegt() && d.z != VK_WEG; t++) {
        E4 e;
        for (int i = 0; i < 3; i++) x.sp[size_t(i)].leben = 20;
        x.zug.puste[0] = 1;
        hin(e[1], (d.haelt == 1 ? V2{-1, 0} : d.ende) - x.zug.o[1]), hin(e[0], V2{2, 0} - x.zug.o[0]);
        e[1].hilf = laenge(d.ende - x.zug.o[1]) < 1.5f, e[2].weg = V2{0, 0};
        hin(e[2], V2{0, d.o.z} - x.zug.o[2]), e[2].angriff = e[0].angriff = d.z == VK_HAENGT;
        x.tick(e), schleifen += zaehl(x, EA::VzSchleife), fasst += zaehl(x, EA::VzDraFasst), los += zaehl(x, EA::VzDraLos);
    }
    PRUEFE(schleifen == VZ_SCHLEIFEN && d.z == VK_WEG, "langer Drache: %d Schleifen, %d mal gefasst, Zustand %d", schleifen, fasst, d.z);
    if (spur) printf("  langer Drache %d s, %d mal gefasst, %d mal los\n", t / TAKT, fasst, los);
}
static void blasen() {  // Wer die Schnur hält und umfällt, lässt sie los. Schläft der ganze Zug, geht es nach kurzer Zeit weiter
    Welt x = oben(3, false);
    auto& d = x.zug.drache;
    x.plan.flug[0].drache = x.zug.s + 1;
    for (int t = 0; t < 200 && d.z != VK_SCHWEBT; t++) x.zug.puste.fill(1), x.tick({});
    d.z = VK_HAENGT, d.haelt = 1, d.t = 0;
    x.sp[1].leben = 0, x.sp[1].z = SZ::Blase, x.sp[1].t = 0;
    x.tick({});
    PRUEFE(d.haelt < 0 && d.z != VK_HAENGT && zaehl(x, EA::VzDraLos) == 1, "Schnur: Halter %d, Zustand %d", d.haelt, d.z);
    for (int i = 0; i < 3; i++) x.sp[size_t(i)].leben = 0, x.sp[size_t(i)].z = SZ::Blase, x.sp[size_t(i)].t = 0;
    int t = 0, wach = 0;
    for (; t < 400 && !wach; t++) {
        x.tick({});
        for (int i = 0; i < 3; i++) wach += x.sp[size_t(i)].z != SZ::Blase;
    }
    PRUEFE(wach == 3 && t < 200 && x.vzFliegt(), "alle in der Blase: nach %d Takten %d wach", t, wach);
}
static void computer() {  // kommen mit dem echten Himmel zurecht, zu dritt und zu viert
    const LevelPlan echt = LevelPlan::lade(lies("data/level-W-4.json"), "W-4");
    for (size_t k = 0; k < 3; k++) {
        int da = 0, blasen = 0, zeit = 0, matt = 0, blitz = 0, bums = 0, wechselt = 0;
        for (int n = 3; n <= 4; n++)
            for (uint32_t saat = 1; saat <= 4; saat++) {
                Welt x = neu(n, true, saat);
                x.plan.flug[0] = echt.flug[k];
                for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = {14, float(i) - 1.5f};
                int t = 0;
                for (; t < 200 * TAKT && !x.zwei[0].offen && !x.verloren; t++)
                    x.tick(rechner(x, .8f)), blasen += zaehl(x, EA::Blase), matt += zaehl(x, EA::VzMatt), blitz += zaehl(x, EA::VzBlitz), bums += zaehl(x, EA::VzBums), wechselt += zaehl(x, EA::VzVorn);
                da += x.zwei[0].offen, zeit += t / TAKT;
                if (spur) printf("    Flug %d zu %d Saat %u: %d s, da %d\n", int(k) + 1, n, saat, t / TAKT, int(x.zwei[0].offen));
            }
        printf("  Flug %d: %d von 8 da, %d s, je Flug %.1f Blasen, %.1f matt, %.1f Blitze, %.1f Rumse, %.1f Wechsel\n", int(k) + 1, da, zeit / 8, blasen / 8., matt / 8., blitz / 8., bums / 8., wechselt / 8.);
        PRUEFE(da >= 7, "Flug %d: nur %d von 8 kommen an", int(k) + 1, da);
    }
}
static int papier(Welt& x) {
    x.zwei[0].offen = true;
    for (int i = 0; i < 3; i++) x.sp[size_t(i)].pos = {100, float(i) * 2 - 2};
    x.tick({});
    for (auto& g : x.ge) g.lebt = false;
    const int s = x.erzeuge(Art::Papierdrache, {105, 0});
    for (int t = 0; t < 120 && x.ge[size_t(s)].z == GZ::Entsteht; t++) x.tick({});
    return s;
}
static void papierdrache() {
    Welt x = neu(3, false);
    const int s = papier(x);
    auto& g = x.ge[size_t(s)];
    int hoch = 0;
    const int voll = g.leben;
    for (int t = 0; t < 240; t++) {
        E4 e;
        x.sp[0].leben = 20, x.sp[0].pos = g.pos - V2{1, 0}, x.sp[0].blick = {1, 0}, e[0].angriff = t % 30 < 2;
        x.tick(e), hoch += zaehl(x, EA::PdZuHoch);
    }
    PRUEFE(g.leben == voll && hoch > 1, "oben getroffen: %d von %d, %d mal gesagt", g.leben, voll, hoch);
    int fasst = 0, los = 0, haelt = 0;
    for (int t = 0; t < 420; t++) {  // Spieler 1 hält bis die Schnur durchrutscht
        E4 e;
        for (int i = 0; i < 3; i++) x.sp[size_t(i)].leben = 20;
        if (g.zahl != 3 && !los) x.sp[1].pos = g.nach;
        e[1].hilf = e[1].sprung = true, haelt += drachenHaengt(g);
        x.tick(e), fasst += zaehl(x, EA::PdFasst), los += zaehl(x, EA::PdLos);
        if (los) break;
    }
    PRUEFE(fasst == 1 && los == 1 && haelt > 200 && haelt < 300, "gefasst %d, los %d, hing %d Takte", fasst, los, haelt);
    x.schnur.fill(1);
    int ab = 0;
    for (int t = 0; t < 900 && g.lebt; t++) {  // zwei lösen sich ab, der dritte haut
        E4 e;
        for (int i = 0; i < 3; i++) x.sp[size_t(i)].leben = 20;
        const int h = g.zahl == 3 ? g.hilfe - 1 : -1, wer = h < 0 ? 1 : x.schnur[size_t(h)] < .3f ? 3 - h : h;
        if (wer != h) x.sp[size_t(wer)].pos = g.nach;
        if (h > 0) e[size_t(h)].hilf = true;
        if (wer != h) e[size_t(wer)].hilf = t % 4 < 2;
        if (h > 0) x.sp[0].pos = g.pos - V2{1, 0}, x.sp[0].blick = {1, 0}, e[0].angriff = t % 24 < 2 && t > 0;
        x.tick(e);
        for (auto& q : x.ereignisse) ab += q.art == EA::PdFasst && q.nach.x > 0;
    }
    PRUEFE(!g.lebt, "an der Schnur und doch noch %d Leben, %d mal abgelöst", g.leben, ab);
}
static void kampf() {  // Computerfreunde halten und hauen
    int zeit = 0;
    for (uint32_t saat = 1; saat <= 6; saat++) {
        Welt x = neu(3, true, saat);
        x.zwei[0].offen = true;
        for (int i = 0; i < 3; i++) x.sp[size_t(i)].pos = {88, float(i) * 1.5f - 1.5f};
        int t = 0;
        for (; t < 120 * TAKT && !x.gewonnen && !x.verloren; t++) x.tick(rechner(x, .8f));
        PRUEFE(x.gewonnen, "Saat %u: nach %d s nicht fertig, Kampf %d", saat, t / TAKT, x.kampf);
        zeit += t / TAKT;
    }
    printf("  Kampf mit Papierdrachen: %d s\n", zeit / 6);
}
int main(int n, char** a) {
    spur = n > 1 && !strcmp(a[1], "spur");
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(PROBE, "W-4");
    abflug(), wechsel(), lenken(), wolken(), boe(), schuesse(), langerDrache(), blasen(), papierdrache(), kampf(), computer();
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
