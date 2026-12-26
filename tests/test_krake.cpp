// Moorkrake in 2-3: am Arm ziehen, Pfeffer ins offene Maul, Festgehaltene befreien, Bewohner kommen frei
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b)                                                            \
    do {                                                                     \
        anzahl++;                                                            \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d  %s\n", __LINE__, #b); \
    } while (0)
using E4 = std::array<Eingabe, 4>;
static Werte w;
static LevelPlan p;
static int nr = -1;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool gab(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static Welt moor(std::array<int, 4> h, Stufe st, uint32_t saat, int runde = 0) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr;
    for (int i = 0; i < 4; i++) x.sp[i].pos = p.kampf[nr].f.mitte() + V2{-2.f + i, 3};
    for (int t = 0; t < 600 && (x.kampf != nr || x.wellenPause > 0); t++) x.tick({});
    if (runde) x.haltepunkt = runde;
    for (int t = 0; t < 200 && x.spiel.runde == 0; t++) x.tick({});
    PRUEFE(x.kampf == nr && x.spiel.art == SA::Krake && x.spiel.runde == runde + 1);
    return x;
}
static void arm(Welt& x, int k, V2 spitze) {  // legt einen Arm hin
    for (auto& a : x.krake.arm) a = KrakeArm{};
    auto& a = x.krake.arm[k];
    a.z = AZ::Liegt, a.fuss = x.krake.ort + V2{0, 3}, a.spitze = spitze;
    x.krake.pause = 9999;
}
struct Lauf {
    int takte = 0, neu = 0, happen = 0, haelt = 0, maul = 0;
    bool fertig = false;
};
static Lauf kaempfe(Welt x, float koennen, int hoechstens = 60 * 480) {
    Lauf l;
    const int frei = x.gesammelt;
    for (; l.takte < hoechstens && !x.verloren; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv) e[i] = computerspieler(x, i, koennen);
        x.tick(e);
        l.neu += gab(x, EA::Neustart), l.happen += gab(x, EA::KrakeHappen), l.haelt += gab(x, EA::KrakeHaelt);
        l.maul += gab(x, EA::KrakeMaul);
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv) {
                PRUEFE(x.begehbar(x.sp[i].pos, .3f) && !x.imMoor(x.sp[i].pos, .3f));
            }
        if (x.kampf != nr) {
            l.fertig = true;
            PRUEFE(x.gesammelt == frei + 2);
            for (auto& d : x.dinge) PRUEFE(!d.gefangen);
            break;
        }
    }
    return l;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-2-3.json"), "2-3");
    for (size_t k = 0; k < p.kampf.size(); k++)
        if (p.kampf[k].spiel == SA::Krake) nr = int(k);
    PRUEFE(nr >= 0);
    const V2 ort = moor({0, -1, -1, -1}, Stufe::Mittel, 1).krake.ort;

    puts("Ziehen: allein geht es, zu zweit viel schneller");
    int dauer[2] = {};
    for (int n = 1; n <= 2; n++) {
        auto x = moor({0, n > 1 ? 1 : -1, -1, -1}, Stufe::Mittel, 3);
        arm(x, 0, ort + V2{0, 10});
        bool maul = false;
        for (; dauer[n - 1] < 400 && !maul; dauer[n - 1]++) {
            x.sp[0].pos = ort + V2{-1, 9.5f}, x.sp[1].pos = ort + V2{1, 9.5f};
            E4 e{};
            e[0].sprung = e[1].sprung = true;
            x.tick(e);
            maul = gab(x, EA::KrakeMaul);
        }
        PRUEFE(maul && x.krake.maul > 200);
    }
    printf("  allein %d, zu zweit %d Takte\n", dauer[0], dauer[1]);
    PRUEFE(dauer[0] < 150 && dauer[1] < dauer[0] * .7f);

    puts("Pfeffer: ins offene Maul zählt, an die Backe nicht. Hauen kitzelt nur");
    for (bool offen : {true, false})
        for (int held : {0, 1, 2, 3}) {
            auto x = moor({held, -1, -1, -1}, Stufe::Mittel, 4);
            for (auto& a : x.krake.arm) a = KrakeArm{};
            x.krake.pause = 9999, x.krake.maul = offen ? 300 : 0;
            x.sp[0].pos = ort + V2{3, 8}, x.sp[0].stein = true;
            bool rein = false, zu = false;
            for (int t = 0; t < 60; t++) {
                E4 e{};
                e[0].angriff = t == 5;
                x.tick(e);
                rein |= gab(x, EA::KrakeHappen), zu |= gab(x, EA::KrakeZu);
            }
            PRUEFE(rein == offen && zu == !offen && !x.sp[0].stein);
        }
    for (int held : {0, 1, 2, 3}) {
        auto x = moor({held, -1, -1, -1}, Stufe::Mittel, 5);
        for (auto& a : x.krake.arm) a = KrakeArm{};
        x.krake.pause = 9999;
        bool kitzel = false;
        for (int t = 0; t < 120; t++) {
            x.sp[0].pos = ort + V2{0, 5.2f}, x.sp[0].blick = {0, -1};
            E4 e{};
            e[0].angriff = t % 20 < 4, e[0].weg = {0, -.3f};
            x.tick(e);
            kitzel |= gab(x, EA::KrakeKitzel);
        }
        PRUEFE(kitzel && x.krake.happen == 0);
    }

    puts("Pfeffer fliegt von beiden Haufen aus ins Maul, und die Arme reichen bis dorthin");
    for (V2 h : {V2{86, -8.2f}, V2{102, -7.8f}})
        for (V2 o : {V2{-1.8f, 0}, V2{1.8f, 0}, V2{0, 1.8f}, V2{0, -1.8f}}) {
            auto x = moor({0, -1, -1, -1}, Stufe::Mittel, 4);
            for (auto& a : x.krake.arm) a = KrakeArm{};
            x.krake.pause = 9999, x.krake.maul = 300;
            x.sp[0].pos = h + o, x.sp[0].stein = true;
            bool rein = false;
            for (int t = 0; t < 60; t++) {
                E4 e{};
                e[0].angriff = t == 5;
                x.tick(e);
                rein |= gab(x, EA::KrakeHappen);
            }
            PRUEFE(rein);
            auto y = moor({0, -1, -1, -1}, Stufe::Mittel, 4);
            for (auto& a : y.krake.arm) a = KrakeArm{};
            y.krake.pause = 0;
            for (int t = 0; t < 40; t++) y.sp[0].pos = h + o, y.tick({});
            bool nah = false;
            for (auto& a : y.krake.arm) nah |= a.z != AZ::Weg && laenge(a.spitze - (h + o)) < 1.5f;
            PRUEFE(nah);
        }

    puts("Beim Ziehen treibt eine Blase heran: es geht weiter. Neu gedrückt wird befreit");
    {
        auto x = moor({0, 1, -1, -1}, Stufe::Mittel, 3);
        arm(x, 0, ort + V2{0, 10});
        E4 e{};
        for (int t = 0; t < 60; t++) {
            x.sp[0].pos = ort + V2{-1, 9.5f}, e[0].sprung = true;
            if (t == 30) x.sp[1].z = SZ::Blase, x.sp[1].leben = 0;
            x.sp[1].pos = ort + V2{t < 30 ? 9.f : -2, 9.5f};
            x.tick(e);
        }
        PRUEFE(x.krake.arm[0].zug > .4f && x.sp[1].z == SZ::Blase);
        e[0].sprung = false, x.tick(e);
        e[0].sprung = true;
        for (int t = 0; t < 20; t++) x.sp[0].pos = ort + V2{-1, 9.5f}, x.sp[1].pos = ort + V2{-2, 9.5f}, x.tick(e);
        PRUEFE(x.sp[1].rettung > 0 || x.sp[1].z != SZ::Blase);
    }

    puts("Schläfer vom Weg bleiben, wo sie sind, auch in der Pause vor dem Kraken");
    {
        Welt x;
        x.starteLevel(w, p, Stufe::Mittel, {0, 1, 2, 3}, 5);
        x.kampfZahl = nr;
        for (int t = 0; t < 400 && x.kampf != nr; t++) {
            for (auto& s : x.sp) s.pos = p.kampf[nr].f.mitte() + V2{0, 4};
            x.tick({});
        }
        for (int t = 0; t < 60; t++) x.tick({});
        int hier = 0, schlaf = 0;
        for (auto& g : x.ge) hier += g.lebt && p.kampf[nr].f.drin(g.pos, -2), schlaf += g.lebt && g.z == GZ::Schlaeft;
        PRUEFE(x.kampf == nr && hier == 0 && schlaf >= 3);
    }

    puts("Festgehalten: ein Freund haut ihn frei, allein klappt es mit A");
    for (bool freund : {true, false}) {
        auto x = moor({0, freund ? 1 : -1, -1, -1}, Stufe::Mittel, 6, 1);
        for (auto& a : x.krake.arm) a = KrakeArm{};
        x.krake.pause = 0, x.krake.zug = 0;
        x.sp[0].pos = ort + V2{2, 9}, x.sp[1].pos = ort + V2{4, 9};
        bool haelt = false, los = false;
        for (int t = 0; t < 2400 && !los; t++) {
            E4 e{};
            for (int i = 0; freund && i < 2; i++)  // es kann jeden der beiden erwischen
                if (x.sp[i].fest > 0) {
                    x.sp[1 - i].pos = x.sp[i].pos + V2{i ? -1.5f : 1.5f, 0}, e[1 - i].weg = {i ? .3f : -.3f, 0};
                    e[1 - i].angriff = t % 12 < 4;
                    break;
                }
            if (!freund && x.sp[0].fest > 0) e[0].angriff = t % 10 < 5;
            x.sp[0].leben = x.sp[0].maxLeben;
            x.sp[1].leben = x.sp[1].maxLeben;
            x.tick(e);
            haelt |= gab(x, EA::KrakeHaelt), los = haelt && gab(x, EA::Los);
        }
        if (!haelt || !los) printf("  Freund %d: hält %d, los %d\n", freund, haelt, los);
        PRUEFE(haelt && los);
    }

    puts("Nach jeder Runde ein Bewohner, nach einem Neustart bleibt er frei");
    {
        auto x = moor({0, -1, -1, -1}, Stufe::Mittel, 7);
        x.krake.happen = x.krake.soll;
        const int vorher = x.gesammelt;
        for (int t = 0; t < 200 && x.spiel.runde == 1; t++) x.tick({});
        PRUEFE(x.gesammelt == vorher + 1 && x.spiel.runde == 2 && x.haltepunkt == 1);
        x.krake.pause = 9999;
        for (auto& p : x.sp) p.leben = 0, p.z = SZ::Blase, p.t = 0, p.rettung = 0;
        bool neu = false;
        for (int t = 0; t < 1200 && !(neu && x.spiel.runde == 2); t++) x.tick({}), neu |= gab(x, EA::Neustart);
        printf("  neu %d Runde %d gesammelt %d (vorher %d)\n", neu, x.spiel.runde, x.gesammelt, vorher);
        PRUEFE(neu && x.spiel.runde == 2 && x.gesammelt == vorher + 1);
    }

    puts("Computerspieler schaffen den Kraken");
    const float koennen[3] = {.35f, .65f, .95f};
    for (int st = 0; st < 4; st++) {
        int gut = 0, alle = 0, neu = 0;
        float zeit[4] = {}, lang = 0;
        for (int n = 1; n <= 4; n++)
            for (int k = 0; k < 3; k++)
                for (uint32_t s = 1; s <= 3; s++) {
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[i] = int(i + s + k) % 4;
                    auto l = kaempfe(moor(h, Stufe(st), s * 17 + n), koennen[k]);
                    alle++, gut += l.fertig, neu += l.neu;
                    zeit[n - 1] += l.takte / 3600.f / 9, lang = std::max(lang, l.takte / 3600.f);
                    if (st < 2) PRUEFE(l.fertig);
                }
        printf("  Stufe %d: %d von %d, %d Neustarts, Minuten je Spielerzahl %.1f %.1f %.1f %.1f, längste %.1f\n", st,
               gut, alle, neu, zeit[0], zeit[1], zeit[2], zeit[3], lang);
    }
    printf("Krake: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
