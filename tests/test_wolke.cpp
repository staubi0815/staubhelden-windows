// Die Wolken (W-1 bis W-6): Aufwind und Federn. Aufruf: test_wolke [spur]
#include <cmath>
#include <cstdio>
#include <cstring>
#include "../src/sim/sim.h"
#include <fstream>
#include <sstream>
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
// Insel, Aufwind, Aufwind, Wolkeninsel, Aufwind, Insel. Dazwischen nur Himmel
static const char* STRECKE = R"({"nummer": "W-1", "name": "Probe", "musik": "hoehle", "strand": true, "moor": true, "wolke": true, "haerte": [1, 1, 1, 1],
 "start": [0, 0], "ziel": [70, 0],
 "boden": [{"x": [-9, 14], "z": [-6, 6]}, {"x": [12, 47], "z": [-12, 12], "nass": true}, {"x": [30, 35], "z": [-3, 3]}, {"x": [45, 76], "z": [-6, 6]}],
 "blatt": [[17.5, 0, "w", 1.6], [25, 2, "w", 1.6], [38.2, 0, "w", 1.6]],
 "weg": [[0, 0], [12, 0], [17.5, 0], [25, 2], [32, 0], [38.2, 0], [47, 0], [70, 0]], "dinge": [], "ziele": ["a", "b", "c"], "buch": {"vor": [], "nach": []}, "kampf": [{"x": [54, 66], "z": [-6, 6], "wellen": [{"schleim": 1}]}]})";
static Welt neu(int n, bool computer, uint32_t saat = 7) {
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
// Läuft nach rechts, springt an der Kante und hält B. Gibt zurück, wie weit er gekommen ist
struct Lauf { float weit = 0, hoch = 0; int plumps = 0, wind = 0; };
static Lauf laufe(Welt& x, bool haelt, int takte) {
    Lauf l;
    for (int t = 0; t < takte; t++) {
        E4 e;
        auto& p = x.sp[0];
        V2 z{p.pos.x + 3, 0};
        for (auto& b : plan.blatt)
            if (b.pos.x > p.pos.x - .3f && b.pos.x < p.pos.x + 9) { z = b.pos; break; }
        const bool drin = x.windBei(p.pos) >= 0;
        if (drin && p.y < WIND_HOCH - .6f) z = p.pos;  // erst oben weiter
        else if (drin) z = p.pos + V2{3, 0};
        if (laenge(z - p.pos) > .1f) e[0].weg = norm(z - p.pos);
        const bool kante = p.z != SZ::Luft && (std::fabs(p.pos.x - 13.4f) < .5f || std::fabs(p.pos.x - 34.4f) < .4f);
        const bool boden = plan.uferBei(p.pos) >= 0 && plan.uferBei(p.pos + V2{1, 0}) >= 0;  // über einer Insel lässt er los
        e[0].hoch = p.z == SZ::Luft ? haelt && !(boden && p.traegt) : kante;
        x.tick(e);
        l.weit = std::max(l.weit, p.pos.x), l.hoch = std::max(l.hoch, p.y);
        l.plumps += zaehl(x, EA::TeichPlumps), l.wind += zaehl(x, EA::WindTraegt);
        if (spur && t % 15 == 0) printf("%4d x %.1f z %.1f y %.2f vy %.2f z%d traegt %d\n", t, double(p.pos.x), double(p.pos.z), double(p.y), double(p.vy), int(p.z), p.traegt);
        if (l.plumps && !haelt) break;
    }
    return l;
}
// Steht mitten im ersten Kampf, eine Spinne hängt über ihm
static int mitSpinne(Welt& x, int n) {
    for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = {58, float(i) * 1.6f};
    x.tick({});
    for (auto& g : x.ge) g.lebt = false;
    const int s = x.erzeuge(Art::Spinne, {58, 0});
    for (int t = 0; t < 120 && x.ge[size_t(s)].z == GZ::Entsteht; t++) x.tick({});
    return s;
}
static void pruefeSpinne() {
    // vom Boden kommt kein Schlag hoch, aus der Luft und mit einem Pfeil plumpst sie. Saat 5: Runa, Saat 7: Finn
    for (int wie = 0; wie < 3; wie++) {
        Welt x = neu(1, false, wie == 2 ? 7 : 5);
        const int s = mitSpinne(x, 1);
        auto& g = x.ge[size_t(s)];
        int hoch = 0, plumps = 0;
        for (int t = 0; t < 150 && !plumps; t++) {
            g.zahl = 0, g.frist = 0, x.sp[0].leben = 60;
            if (wie < 2) g.pos = x.sp[0].pos + V2{.9f, 0};
            else g.pos = {61, 0};
            E4 e;
            if (t == 0) e[0].weg = {1, 0};
            e[0].hoch = wie == 1 && t % 50 > 1 && t % 50 < 20;
            e[0].angriff = wie == 1 ? t % 50 == 14 : t % 30 == 10;
            x.tick(e), hoch += zaehl(x, EA::SpinneZuHoch), plumps += zaehl(x, EA::SpinnePlumpst);
        }
        PRUEFE(plumps == (wie > 0) && (wie || hoch > 0), "%s: %d Plumpse, %d mal zu hoch", wie == 2 ? "Pfeil" : wie ? "aus der Luft" : "vom Boden", plumps, hoch);
    }
    {  // steht einer still, sinkt sie und wickelt ihn ein. Danach steigt sie wieder
        Welt x = neu(1, false);
        const int s = mitSpinne(x, 1);
        int sinkt = 0, fest = 0, steigt = 0;
        for (int t = 0; t < 900 && !steigt; t++) x.sp[0].leben = 60, x.tick({}), sinkt += zaehl(x, EA::SpinneSinkt), fest += x.sp[0].fest > 0, steigt += zaehl(x, EA::SpinneSteigt);
        PRUEFE(sinkt == 1 && fest > 0 && steigt == 1, "sinkt %d, eingewickelt %d Takte, steigt %d, zahl %d", sinkt, fest, steigt, x.ge[size_t(s)].zahl);
    }
    {  // zwei Spinnen: nie sinken beide zugleich
        Welt x = neu(2, false);
        const int s = mitSpinne(x, 2), r = x.erzeuge(Art::Spinne, {58, 1.6f});
        int beide = 0, sinkt = 0;
        for (int t = 0; t < 1500; t++) {
            for (auto& p : x.sp) p.leben = 60;
            x.tick({}), sinkt += zaehl(x, EA::SpinneSinkt);
            beide += x.ge[size_t(s)].lebt && x.ge[size_t(r)].lebt && x.ge[size_t(s)].zahl == 1 && x.ge[size_t(r)].zahl == 1;
        }
        PRUEFE(!beide && sinkt > 1, "zugleich %d Takte, %d mal gesunken", beide, sinkt);
    }
}
static void pruefeBoe() {
    const LevelPlan alt = plan;
    plan.boe = {{-5, 10, 1, 270, 105, 0}};
    float weit[2], hin[2] = {0, 0};
    for (int luft = 0; luft < 2; luft++) {
        Welt x = neu(1, false);
        for (int t = 0; t < 270; t++) {
            if (luft) x.sp[0].y = 1, x.sp[0].z = SZ::Luft, x.sp[0].vy = 0;
            const float z = x.sp[0].pos.z;
            x.wolkeTakt(), x.takt++;
            hin[luft] = std::max(hin[luft], std::fabs(x.sp[0].pos.z - z));
        }
        weit[luft] = x.sp[0].pos.z;
    }
    PRUEFE(weit[0] > .3f && weit[0] < 1.2f, "am Boden %.2f m", double(weit[0]));
    PRUEFE(weit[1] > 2 && weit[1] < 5, "in der Luft %.2f m", double(weit[1]));
    Welt x = neu(1, false);
    x.sp[0].pos.z = 5.9f;
    for (int t = 0; t < 1200; t++) x.wolkeTakt(), x.takt++;
    PRUEFE(plan.uferBei(x.sp[0].pos) >= 0, "vom Rand geweht: %.2f", double(x.sp[0].pos.z));
    plan = alt;
}
// Die Waage im echten Level: Computerfreunde schaffen sie, allein tut sich nichts, stehen bleiben kippt
static void pruefeWaage() {
    const LevelPlan alt = plan;
    plan = LevelPlan::lade(lies("data/level-W-1.json"), "W-1");
    const auto& z = plan.zwei[0];
    auto stelle = [&](Welt& x, int n) {
        for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = x.waOrt(0, i);
    };
    PRUEFE(z.art == 9, "Aufgabe %d", int(z.art));
    {
        Welt x = neu(3, false);
        stelle(x, 3);
        int kippt = 0;
        for (int t = 0; t < 600; t++) x.waageTakt(0), kippt += zaehl(x, EA::WaageKippt), x.ereignisse.clear();
        PRUEFE(kippt > 1 && !x.zwei[0].offen && x.federn == FEDERN, "stehen bleiben: %d mal gekippt, offen %d, %d Federn", kippt, int(x.zwei[0].offen), x.federn);
    }
    for (int n = 3; n <= 4; n++) {
        Welt x = neu(n, true);
        stelle(x, n);
        int t = 0;
        for (; t < 60 * TAKT && !x.zwei[0].offen; t++) {
            E4 e;
            for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .8f);
            x.tick(e);
        }
        PRUEFE(x.zwei[0].offen, "%d Computer: nach %d s nicht offen", n, t / TAKT);
    }
    plan = alt;
}
static void pruefeGold() {  // goldene Schuhe: ein bisschen schneller, aber nicht im Minispiel
    float weit[2];
    for (int g = 0; g < 2; g++) {
        Welt x = neu(1, false);
        x.sp[0].gold = g ? 1 << int(Gold::Schuhe) : 0;
        const float ab = x.sp[0].pos.x;
        E4 e;
        e[0].weg = {1, 0};
        for (int t = 0; t < 90; t++) x.tick(e);
        weit[g] = x.sp[0].pos.x - ab;
        x.spiel.art = SA::Tennis;
        PRUEFE(!x.gold(0, Gold::Schuhe), "Schuhe wirken im Minispiel");
    }
    PRUEFE(weit[1] > weit[0] * 1.03f && weit[1] < weit[0] * 1.05f, "ohne %.2f, mit %.2f", double(weit[0]), double(weit[1]));
}
int main(int n, char** a) {
    spur = n > 1 && !strcmp(a[1], "spur");
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(STRECKE, "W-1");
    PRUEFE(plan.wolke && plan.blatt.size() == 3 && plan.blatt[0].wind, "%zu Aufwinde", plan.blatt.size());
    {
        Welt x = neu(1, false);
        const auto l = laufe(x, true, 900);
        PRUEFE(l.weit > 50 && !l.plumps && l.wind == 3, "mit B: bis %.1f, %d mal gefallen, %d Aufwinde", double(l.weit), l.plumps, l.wind);
        PRUEFE(l.hoch > 3 && l.hoch < 4.2f, "mit B: %.1f m hoch", double(l.hoch));
        PRUEFE(x.federn == FEDERN, "%d Federn", x.federn);
    }
    {
        Welt x = neu(1, false);
        const auto l = laufe(x, false, 900);
        PRUEFE(l.plumps == 1 && l.weit < 30, "ohne B: bis %.1f, %d mal gefallen", double(l.weit), l.plumps);
        x.tick({});
        PRUEFE(x.federn == FEDERN - 1, "ohne B: %d Federn", x.federn);
    }
    {  // zwei fallen zugleich: eine Feder. Fünfmal gefallen: von vorn
        Welt x = neu(2, false);
        x.federWeg({}, 0), x.federWeg({}, 1);
        PRUEFE(x.federn == FEDERN - 1, "zugleich: %d Federn", x.federn);
        x.federDazu({}), x.federDazu({});
        PRUEFE(x.federn == FEDERN, "dazu: %d Federn", x.federn);
        for (int k = 0; k < FEDERN; k++) x.federRuhe = 0, x.federWeg({}, 0);
        PRUEFE(x.verloren && x.federn == 0, "alle weg: verloren %d, %d Federn", int(x.verloren), x.federn);
    }
    for (int viele = 1; viele <= 4; viele += 1) {  // Computerfreunde kommen allein hinüber
        int da = 0, alle = 0, plumps = 0, lang = 0;
        for (uint32_t saat = 1; saat <= 6; saat++) {
            Welt x = neu(viele, true, saat);
            int t = 0;
            for (; t < 3600 && !x.gewonnen && !x.verloren; t++) {
                E4 e;
                for (int i = 0; i < viele; i++) e[size_t(i)] = computerspieler(x, i, .8f);
                x.tick(e), plumps += zaehl(x, EA::TeichPlumps);
                if (spur && viele == 1 && saat == 1 && t % 20 == 0) printf("KI %4d x %.1f z %.1f y %.2f traegt %d\n", t, double(x.sp[0].pos.x), double(x.sp[0].pos.z), double(x.sp[0].y), x.sp[0].traegt);
            }
            lang = std::max(lang, t);
            for (int i = 0; i < viele; i++) da += x.sp[size_t(i)].pos.x > 48, alle++;
        }
        printf("  %d Computer: %d von %d drüben, %d mal gefallen, längstens %d s\n", viele, da, alle, plumps, lang / 60);
        PRUEFE(da == alle && plumps <= viele, "%d Computer: %d von %d drüben, %d mal gefallen", viele, da, alle, plumps);
    }
    pruefeSpinne();
    pruefeBoe();
    pruefeWaage();
    pruefeGold();
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
