// 8-3 „Das Haus auf Beinen": Riesenfüße, Knarz draußen und drinnen. Aufruf: test_haus [messen [Runden [Stufe]] | spur [Saat [Stufe]]]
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
static int zaehl(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
static void stelle(Welt& x, int wegNr, int kampf, V2 o) {
    x.wegNr = wegNr, x.kampfZahl = kampf;
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) x.sp[size_t(i)].pos = o + V2{0, float(i) * .9f - 1.f}, x.imFeld(x.sp[size_t(i)].pos, .5f);
}
static int wegBei(V2 o) {
    int b = 0;
    for (size_t k = 0; k < plan.weg.size(); k++)
        if (laenge(plan.weg[k] - o) < laenge(plan.weg[size_t(b)] - o)) b = int(k);
    return b;
}

static const int BOSSPLATZ = 4;
struct Lauf {
    bool fertig = false;
    int t = 0, sass = 0, schlaeft = 0, blasen = 0, neu = 0, hilft = 0, wach = 0, innen = 0;
};
static Welt vorIhm(int n, Stufe st = Stufe::Mittel, uint32_t saat = 7) {
    Welt x = neu(n, st, saat);
    stelle(x, wegBei(plan.kampf[BOSSPLATZ].f.mitte()), BOSSPLATZ, plan.kampf[BOSSPLATZ].f.mitte() + V2{0, 5});
    return x;
}
static Lauf kampf(int n, int st, float k, uint32_t saat, int faul = 0, bool spur = false) {
    Welt x = vorIhm(n, Stufe(st), saat);
    for (auto& p : x.sp) p.computer = p.aktiv;
    Lauf l;
    for (; l.t < 6 * 60 * TAKT; l.t++) {
        E4 e{};
        for (int i = faul; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
        for (int i = 0; i < faul; i++) x.sp[size_t(i)].leben = std::max(x.sp[size_t(i)].leben, 5);
        x.tick(e);
        l.sass += zaehl(x, EA::KzSitzt), l.schlaeft += zaehl(x, EA::KzSchlaeft), l.blasen += zaehl(x, EA::Blase), l.neu += zaehl(x, EA::Neustart), l.hilft += zaehl(x, EA::KzHilft), l.wach += zaehl(x, EA::KzWach);
        if (zaehl(x, EA::KzHinein) && !l.innen) l.innen = l.t;
        if (spur)
            for (auto& q : x.ereignisse)
                if (q.art >= EA::KzHebt && q.art <= EA::KzRuht && q.art != EA::KzTick && q.art != EA::KzTapp) printf("%5.1f s Ereignis %d wert %.2f  Leben %d/%d Zustand %d Zug %.2f Schlafen %d\n", float(l.t) / 60, int(q.art) - int(EA::KzHebt), q.wert, x.boss.leben, x.boss.maxLeben, int(x.boss.z), x.knarz.zug, x.kzSchlafen());
        if (zaehl(x, EA::BossFrei)) {
            l.fertig = true;
            break;
        }
    }
    return l;
}
static void messen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 2; n <= 4 && (nur < 0 || nur == st); n++)
            for (float k : {.35f, .7f, 1.f}) {
                Lauf s;
                int gut = 0;
                for (int r = 0; r < runden; r++) {
                    const Lauf l = kampf(n, st, k, uint32_t(r * 17 + 3));
                    gut += l.fertig, s.t += l.t, s.sass += l.sass, s.schlaeft += l.schlaeft, s.blasen += l.blasen, s.neu += l.neu, s.hilft += l.hilft, s.wach += l.wach, s.innen += l.innen;
                }
                const float f = 1.f / float(runden);
                printf("Stufe %d zu %d k %.2f: fertig %d/%d, %4.0f s (hinein %3.0f s), eingeschlafen %.1f, gesessen %.1f, Blasen %.1f, neu %.1f, Funzel %.1f, aufgewacht %.1f\n", st, n, double(k), gut, runden, float(s.t) * f / 60, float(s.innen) * f / 60, float(s.schlaeft) * f, float(s.sass) * f, float(s.blasen) * f, float(s.neu) * f, float(s.hilft) * f, float(s.wach) * f);
            }
}
static void fuesse() {
    const auto& f = plan.stapf[0];
    Welt x = neu(2);
    stelle(x, wegBei(f.mitte()), 1, f.mitte());
    int tritte = 0, traf = 0, gaehnt = 0, links = 0, pfann = 0;
    float weit = 0;
    for (int t = 0; t < 40 * TAKT; t++) {
        for (auto& p : x.sp) p.leben = 9;
        x.tick(E4{});
        for (auto& q : x.ereignisse)
            if (q.art == EA::StapfTritt) {
                tritte++, links += q.wert < .5f, weit = std::max(weit, std::fabs(q.pos.x - f.mitte().x));
                PRUEFE(f.drin(q.pos), "der Fuß tritt daneben (%.1f/%.1f)", double(q.pos.x), double(q.pos.z));
            }
        gaehnt += zaehl(x, EA::StapfGaehnt);
        for (auto& q : x.ereignisse) pfann += q.art == EA::StapfPlatt && q.wert >= 0;
        for (auto& p : x.sp) traf += p.aktiv && p.leben < 9;
    }
    PRUEFE(tritte > 20 && std::abs(links * 2 - tritte) <= 2, "links und rechts im Wechsel (%d von %d)", links, tritte);
    PRUEFE(gaehnt >= 2 && weit > f.halb().x - 4, "er läuft hin und zurück (%d, %.1f)", gaehnt, double(weit));
    PRUEFE(traf > 0 && pfann == traf, "wer stehen bleibt, wird platt (%d Treffer, %d Pfannkuchen)", traf, pfann);
    // Weit weg ist Ruhe
    Welt y = neu(2);
    int fern = 0;
    for (int t = 0; t < 600; t++) y.tick(E4{}), fern += zaehl(y, EA::StapfTritt);
    PRUEFE(!fern, "am Anfang tritt noch niemand");
    // Im Kampf trifft er auch Gegner
    Welt z = neu(2);
    stelle(z, wegBei(plan.kampf[2].f.mitte()), 2, plan.kampf[2].f.mitte());
    int platt = 0;
    for (int t = 0; t < 60 * TAKT; t++) {
        for (auto& p : z.sp) p.leben = 9, p.pos.x = plan.kampf[2].f.mitte().x + (t / 300 % 2 ? 8.f : -8.f);  // mal hüben, mal drüben: Sie laufen hinterher, quer durch seine Schritte
        z.tick(E4{});
        for (auto& q : z.ereignisse) platt += q.art == EA::StapfPlatt && q.wert < 0;
    }
    PRUEFE(platt > 2, "Knochlinge werden platt (%d)", platt);
}
static void wackeln(Welt& x) {  // zwei Füße schlafen schon, es wackelt
    for (int t = 0; t < 20 * TAKT && !(x.boss.art == BA::Knarz && x.boss.z == BZ::Laeuft); t++) x.tick(E4{});
    x.knarz.fuss[0].z = x.knarz.fuss[1].z = KZF_SCHLAEFT;
    x.boss.z = BZ::Zieht, x.boss.t = 0;
}
static void haus() {
    {  // Der Fuß steckt, Hauen macht ihn müde
        Welt x = vorIhm(2);
        for (int t = 0; t < 60 * TAKT && x.boss.teil[1] < 0; t++) {
            for (auto& p : x.sp) p.leben = 9;
            x.tick(E4{});
        }
        PRUEFE(x.boss.teil[1] >= 0, "kein Fuß bleibt stecken");
        int schlaeft = 0;
        const int vorher = x.boss.leben;
        for (int t = 0; t < 40 * TAKT && !schlaeft; t++) {
            E4 e{};
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].leben = 9, x.sp[size_t(i)].computer = true, e[size_t(i)] = computerspieler(x, i, 1);
            x.tick(e), schlaeft += zaehl(x, EA::KzSchlaeft);
        }
        PRUEFE(schlaeft == 1 && x.kzSchlafen() == 1, "der Fuß schläft nicht ein");
        PRUEFE(vorher - x.boss.leben < x.boss.maxLeben / 4, "am Fuß verliert Knarz kaum etwas (%d)", vorher - x.boss.leben);
    }
    for (int n = 1; n <= 2; n++) {  // einer allein schafft es nicht, zwei schon
        Welt x = vorIhm(2);
        wackeln(x);
        int sitzt = 0, t = 0;
        for (; t < 6 * TAKT && !sitzt; t++) {
            E4 e{};
            for (int i = 0; i < 2; i++) {
                x.sp[size_t(i)].leben = 9;
                if (i < n && laenge(x.sp[size_t(i)].pos - x.kzKordel(i)) > .8f) x.sp[size_t(i)].pos = x.kzKordel(i);
                e[size_t(i)].sprung = i < n;
            }
            x.tick(e), sitzt += zaehl(x, EA::KzSitzt);
        }
        PRUEFE(sitzt == (n == 2), "%d ziehen: gesessen %d", n, sitzt);
        PRUEFE(n < 2 || (x.boss.z == BZ::Wanken && x.boss.lohn && t < 150), "nach %d Takten sitzt es", t);
        PRUEFE(n > 1 || (x.knarz.zug > .15f && x.knarz.zug < .3f), "allein nur ein Stück (%.2f)", double(x.knarz.zug));
    }
    {  // zieht nur einer, hilft irgendwann Funzel
        Welt x = vorIhm(2, Stufe::Leicht);
        int hilft = 0, sitzt = 0;
        for (int mal = 0; mal < 4 && !sitzt; mal++) {
            wackeln(x);
            for (int t = 0; t < 30 * TAKT && !sitzt && x.kzWackelt(); t++) {
                E4 e{};
                for (auto& p : x.sp) p.leben = 9;
                if (laenge(x.sp[0].pos - x.kzKordel(0)) > .8f) x.sp[0].pos = x.kzKordel(0);
                e[0].sprung = true;
                x.tick(e), hilft += zaehl(x, EA::KzHilft), sitzt += zaehl(x, EA::KzSitzt);
            }
        }
        PRUEFE(hilft == 1 && sitzt == 1, "Funzel zieht mit (%d, %d)", hilft, sitzt);
    }
    {  // drinnen: niemand verlässt die Stube, und nach einem Neustart geht es dort weiter
        Welt x = vorIhm(3);
        for (int t = 0; t < 20 * TAKT && !(x.boss.art == BA::Knarz && x.boss.z == BZ::Laeuft); t++) x.tick(E4{});
        x.boss.leben = x.boss.maxLeben / 2 + 1, x.boss.z = BZ::Wanken, x.boss.dauer = 200, x.boss.t = 0, x.sp[0].pos = x.ge[size_t(x.boss.teil[0])].pos + V2{0, 3};
        int hinein = 0, neust = 0;
        for (int t = 0; t < 90 * TAKT; t++) {
            E4 e{};
            e[0].weg = {std::sin(float(t) * .02f), -.4f}, e[0].angriff = t % 12 < 4;
            x.tick(e), hinein += zaehl(x, EA::KzHinein), neust += zaehl(x, EA::Neustart);
            if (x.knarz.innen && x.kampf >= 0 && x.wellenPause <= 0)
                for (auto& p : x.sp)
                    if (p.aktiv && p.z != SZ::Blase && !x.hopser.fliegt[0]) PRUEFE(x.platz().drin(p.pos, -.2f) || x.knarz.seit < 60, "draußen vor der Stube bei %.1f/%.1f", double(p.pos.x), double(p.pos.z));
        }
        PRUEFE(hinein >= 1 && (!neust || hinein >= 2), "alle sind drin (%d, neu %d)", hinein, neust);
    }
    for (int st = 0; st < 3; st++) {
        const Lauf l = kampf(2, st, st > 1 ? 1.f : .7f, 5);  // auf Schwer verlieren mittelgute Spieler auch einmal
        PRUEFE(l.fertig && l.sass > 0, "Stufe %d: %d s, gesessen %d, neu %d", st, l.t / TAKT, l.sass, l.neu);
    }
    const Lauf f = kampf(2, 0, .7f, 9, 1);
    PRUEFE(f.fertig, "Einer tut nichts: %d s, gesessen %d, Funzel %d", f.t / TAKT, f.sass, f.hilft);
}
int main(int c, char** v) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("8-3");
    if (c > 1 && !strcmp(v[1], "spur")) return kampf(2, c > 3 ? atoi(v[3]) : 1, .7f, uint32_t(c > 2 ? atoi(v[2]) : 3), 0, true), 0;
    if (c > 1 && !strcmp(v[1], "messen")) return messen(c > 2 ? atoi(v[2]) : 4, c > 3 ? atoi(v[3]) : -1), 0;
    fuesse(), haus();
    printf("Haus: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
