// Prüfung zu 7-3 und „Zu zweit ab Level 31": Zweier, Schnarchwind, Seil, Steppenläufer, Rüdiger. Aufruf: test_sturm [messen [Runden]]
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
static void ab(Welt& x, float bis) {  // alle an diese Stelle des Weges
    V2 o = plan.start;
    x.wegNr = 0;
    for (V2 q : plan.weg) {
        if (q.x > bis) break;
        o = q, x.wegNr++;
    }
    x.kampfZahl = 0;
    for (auto& k : plan.kampf) x.kampfZahl += k.f.b.x < bis;
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) x.sp[size_t(i)].pos = V2{bis, o.z + float(i) * .8f - 1.2f}, x.imFeld(x.sp[size_t(i)].pos, .5f);
}
static int zaehl(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
// ---------- Zweier ----------
static void zweier(const char* nr) {
    plan = lade(nr);
    const auto& q = plan.zwei.at(0);
    auto dran = [&](Welt& x, int wer, int griff, E4& e) { x.sp[size_t(wer)].pos = q.griff[griff], e[size_t(wer)].hilf = !q.art; };
    auto frei = [&](Welt& x) {
        for (auto& f : plan.boden)
            if (f.nachZwei == 0) return x.begehbar(f.mitte(), .3f);
        return false;
    };
    Welt x = neu(2);
    ab(x, q.ort.x - 4);
    PRUEFE(!frei(x), "%s: Das Tor ist schon offen", nr);
    for (int t = 0; t < 20 * TAKT; t++) {  // allein: nur ein Stück
        E4 e{};
        dran(x, 0, 0, e), x.sp[1].pos = q.ort + V2{-6, 0};
        x.tick(e);
    }
    PRUEFE(!x.zwei[0].offen && x.zwei[0].auf > .15f && x.zwei[0].auf < .3f, "%s: allein offen %.2f", nr, x.zwei[0].auf);
    int t = 0;
    for (; t < 5 * TAKT && !x.zwei[0].offen; t++) {
        E4 e{};
        dran(x, 0, 0, e), dran(x, 1, 1, e);
        x.tick(e);
    }
    PRUEFE(x.zwei[0].offen && t > 40 && t < 130, "%s: zu zweit nach %d Takten", nr, t);
    PRUEFE(frei(x), "%s: offen, aber nicht begehbar", nr);
    // Einer spielt nicht mit: Nach einer Minute hilft das Glühwürmchen
    Welt y = neu(2);
    ab(y, q.ort.x - 4);
    int wurm = 0;
    for (t = 0; t < 70 * TAKT && !y.zwei[0].offen; t++) {
        E4 e{};
        dran(y, 0, 1, e), y.sp[1].pos = q.ort + V2{-6, 0};
        y.tick(e), wurm += zaehl(y, EA::ZweiWurm);
    }
    PRUEFE(wurm == 1 && y.zwei[0].offen && t > 59 * TAKT, "%s: Glühwürmchen %d-mal, offen nach %d s", nr, wurm, t / TAKT);
    // Der Computerfreund geht an den anderen Griff, egal welchen der Mensch nimmt
    for (int g = 0; g < 2; g++) {
        Welt z = neu(2);
        ab(z, q.ort.x - 6);
        z.sp[1].computer = true;
        for (t = 0; t < 12 * TAKT && !z.zwei[0].offen; t++) {
            E4 e{};
            e[1] = computerspieler(z, 1, .4f);
            dran(z, 0, g, e);
            z.tick(e);
        }
        PRUEFE(z.zwei[0].offen, "%s: Der Computerfreund findet Griff %d nicht (steht %.1f/%.1f)", nr, 1 - g, z.sp[1].pos.x, z.sp[1].pos.z);
    }
}
// ---------- Wind und Seil ----------
static void seil() {
    plan = lade("7-3");
    const auto& s = plan.seil[0];
    // Keiner hält: Es bläst zurück, aber nie weiter als bis zum letzten Pfosten
    Welt x = neu(2);
    ab(x, s.pfosten[0].x + 7), x.sp[1].pos = {s.pfosten[0].x + 6, 2};
    int weg = 0, ziehen = 0;
    while (x.sturm.z != SW::Pustet && x.takt < 9999) x.tick(E4{}), ziehen += zaehl(x, EA::SturmZieht);
    PRUEFE(ziehen == 1, "Vorwarnung kam %d-mal", ziehen);
    while (x.sturm.z == SW::Pustet) x.tick(E4{}), weg += zaehl(x, EA::SturmWeg);
    PRUEFE(weg == 2 && std::fabs(x.sp[0].pos.x - s.pfosten[0].x) < 1.2f, "weggeblasen %d, steht %.1f m hinter dem Pfosten", weg, x.sp[0].pos.x - s.pfosten[0].x);
    for (int t = 0; t < 20 * TAKT; t++) x.tick(E4{});
    PRUEFE(x.sp[0].pos.x > s.pfosten[0].x - 1.5f, "weiter zurück als bis zum Pfosten");
    // Einer hält: Der andere hängt am Seil
    Welt y = neu(2);
    ab(y, s.pfosten[0].x + 8);
    y.sp[0].pos = s.pfosten[0] + V2{-.7f, 0};
    E4 h{};
    h[0].hilf = true;
    while (y.sturm.z != SW::Pustet && y.takt < 9999) y.tick(h);
    const float vor = y.sp[1].pos.x;
    PRUEFE(y.seilAnker(1) == 0 && y.sturm.haelt[0] == 0, "hängt nicht am Seil");
    while (y.sturm.z == SW::Pustet) y.tick(h);
    PRUEFE(vor - y.sp[1].pos.x > .3f && vor - y.sp[1].pos.x < 3, "am Seil %.1f m zurück", vor - y.sp[1].pos.x);
    // Zwei Computer kommen hinüber, auch schwache. Wer keinen Freund hat, der mitmacht, wartet auf das Glühwürmchen
    for (int st = 0; st < STUFEN; st++)
        for (int n : {2, 3, 4}) {
            Welt z = neu(n, Stufe(st), uint32_t(st * 4 + n));
            ab(z, s.f.a.x - 3);
            for (auto& p : z.sp) p.computer = p.aktiv;
            auto da = [&] {
                bool j = true;
                for (auto& p : z.sp) j &= !p.aktiv || p.pos.x > s.f.b.x;
                return j;
            };
            int t = 0;
            for (; t < 90 * TAKT && !da(); t++) {
                E4 e{};
                for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(z, i, .35f);
                z.tick(e);
            }
            PRUEFE(da(), "Stufe %d zu %d: nicht über das Seil in 90 s (%.0f, %.0f)", st, n, z.sp[0].pos.x, z.sp[1].pos.x);
            PRUEFE(!z.sturm.wurm, "Stufe %d zu %d: das Glühwürmchen musste helfen", st, n);
        }
    Welt a = neu(2);
    ab(a, s.f.a.x - 3);
    int t = 0;
    for (; t < 200 * TAKT && a.sp[0].pos.x < s.f.b.x; t++) {  // der eine läuft nur, der andere schläft
        E4 e{};
        e[0].weg = {1, 0};
        a.tick(e);
    }
    PRUEFE(a.sp[0].pos.x >= s.f.b.x && t > 40 * TAKT, "allein: %.0f nach %d s", a.sp[0].pos.x, t / TAKT);
}
static void wind() {
    plan = lade("7-3");
    Welt x = neu(1);
    ab(x, 45);
    for (int t = 0; t < 60 && x.kampf < 0; t++) x.tick(E4{});
    for (int t = 0; t < 400 && (x.sturm.z != SW::Ruhe || x.wellenPause > 0 || t < 200); t++) x.sp[0].leben = 9, x.tick(E4{});
    const int g = Pruefer::neu(x, Art::Knochling, {44, 2});
    x.ge[size_t(g)].z = GZ::Laeuft;
    int bumm = 0;
    for (int t = 0; t < 700; t++) x.sp[0].leben = 9, x.sp[0].pos = {41, 2}, x.ge[size_t(g)].leben = 50, x.tick(E4{}), bumm += zaehl(x, EA::SturmBumm);
    if (!bumm) printf("  kampf %d Pause %.1f wahl %d g lebt %d z %d x %.1f Sturm %d\n", x.kampf, double(x.wellenPause), int(x.wahlZeit), x.ge[size_t(g)].lebt, int(x.ge[size_t(g)].z), x.ge[size_t(g)].pos.x, int(x.sturm.z));
    PRUEFE(bumm > 0, "Kleine Gegner purzeln nicht an den Rand");
}
// ---------- Rüdiger ----------
struct Lauf {
    int t = 0, melonen = 0, schaut = 0, satt = 0, blasen = 0, neu = 0, trudi = 0;
    bool fertig = false;
};
static Lauf kampf(int n, int st, float k, uint32_t saat, int faul = 0, int minuten = 10) {
    plan = lade("7-3");
    Welt x = neu(n, Stufe(st), saat);
    ab(x, 316);
    for (auto& p : x.sp) p.computer = p.aktiv;
    if (faul) x.sp[0].computer = false;
    Lauf l;
    const int vorher = x.versuche;
    for (; l.t < minuten * 60 * TAKT; l.t++) {
        E4 e{};
        for (int i = 0; i < n; i++)
            if (i || !faul || x.kampf < 0) e[size_t(i)] = computerspieler(x, i, k);
        x.tick(e);
        l.melonen += zaehl(x, EA::RuHapps), l.schaut += zaehl(x, EA::RuSchaut), l.satt += zaehl(x, EA::RuSatt), l.blasen += zaehl(x, EA::Blase), l.trudi += zaehl(x, EA::RuTrudi);
        if (getenv("SPUR") && l.t % 60 == 0) printf("%d s: z %d ang %d t %d ruhe %d hoerer %d geduld %d ver %d kampf %d leben %d | %d/%d z%d last %d %.0f/%.0f | z%d last %d %.0f/%.0f | boss %.0f/%.0f\n", l.t / 60, int(x.boss.z), x.boss.angriff, x.boss.t, x.ruediger.ruhe, x.ruediger.hoerer, x.ruediger.geduld, x.versuche, x.kampf, x.boss.leben, x.ruediger.zaehlt[0], x.ruediger.zaehlt[1], int(x.sp[0].z), x.sp[0].last, double(x.sp[0].pos.x), double(x.sp[0].pos.z), int(x.sp[1].z), x.sp[1].last, double(x.sp[1].pos.x), double(x.sp[1].pos.z), double(x.ge[size_t(std::max(0, x.boss.teil[0]))].pos.x), double(x.ge[size_t(std::max(0, x.boss.teil[0]))].pos.z));
        if (x.verloren) break;
        if (x.kampfZahl > 4) {
            l.fertig = true;
            break;
        }
    }
    l.neu = x.versuche - vorher;
    return l;
}
static void messen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n : {2, 4})
            for (float k : {.4f, .7f}) {
                if (nur >= 0 && nur != st) continue;
                Lauf s;
                int gut = 0;
                for (int r = 0; r < runden; r++) {
                    const Lauf l = kampf(n, st, k, uint32_t(r * 13 + 3));
                    gut += l.fertig, s.t += l.t, s.melonen += l.melonen, s.schaut += l.schaut, s.satt += l.satt, s.blasen += l.blasen, s.neu += l.neu, s.trudi += l.trudi;
                }
                const float f = 1.f / float(runden);
                printf("Stufe %d zu %d k %.1f: fertig %d/%d, %4.0f s, schaut %.1f, Melonen %.1f, satt %.1f, Blasen %.1f, neu %.1f, Trudi %.1f\n", st, n, k, gut, runden, float(s.t) * f / 60, float(s.schaut) * f, float(s.melonen) * f, float(s.satt) * f, float(s.blasen) * f, float(s.neu) * f, float(s.trudi) * f);
            }
}
static void ruediger() {
    for (int st = 0; st < 3; st++) {
        const Lauf l = kampf(2, st, .6f, 5);
        PRUEFE(l.fertig && l.satt > 0, "Stufe %d: %d s, satt %d, neu %d", st, l.t / TAKT, l.satt, l.neu);
    }
    const Lauf f = kampf(2, 0, .6f, 9, 1);
    PRUEFE(f.fertig && f.trudi > 0, "Einer tut nichts: fertig %d nach %d s, Trudi %d", f.fertig, f.t / TAKT, f.trudi);
}
int main(int c, char** v) {
    werte = Werte::lade(lies("data/werte.json"));
    if (c > 1 && !strcmp(v[1], "spur")) return kampf(2, 3, .4f, uint32_t(c > 2 ? atoi(v[2]) : 3)), 0;
    if (c > 1 && !strcmp(v[1], "messen")) return messen(c > 2 ? atoi(v[2]) : 4, c > 3 ? atoi(v[3]) : -1), 0;
    zweier("7-1"), zweier("7-2"), seil(), wind(), ruediger();
    printf("Sturm: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
