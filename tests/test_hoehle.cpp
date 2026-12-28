// 9-1 „Hinab!": Klingkristalle, Lichtbrücken, Fledermausschwarm und Buddelschacht. Aufruf: test_hoehle [messen [Runden [Stufe]]]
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
    static void klingt(Welt& x, int k, int held) { x.klingt(k, held); }
    static void faellt(Welt& x) { x.buFaellt(); }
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
    for (auto& p : x.sp) p.gelernt = p.computer = p.aktiv, p.wahl = int(saat % 3);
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
    stelle(x, plan.kampf[platz].f.mitte());
    x.kampfZahl = x.kampf = int(platz), x.wellenPause = 0;
    x.keinerKommt();
    return x;
}
static void bruecken() {
    PRUEFE(plan.bruecken == 4 && plan.klang.size() >= 8, "%d Brücken, %zu Kristalle", plan.bruecken, plan.klang.size());
    for (int k = 0; k < plan.bruecken; k++) {
        const auto& s = plan.steg9[size_t(k)];
        printf("Brücke %d: %.1f m, Ufer %d und %d\n", k, double(s.lang), s.hier, s.dort);
        PRUEFE(s.lang / 4.6f * 60 + 25 < 310, "Brücke %d ist für Hardcore zu lang (%.1f m)", k, double(s.lang));
    }
    {  // ohne Klang plumpst man hinein, mit Klang geht man trocken hinüber
        for (int klang = 0; klang < 2; klang++) {
            Welt x = neu(1);
            stelle(x, {24, 3});
            int plumps = 0, klingt = 0, aus = 0;
            for (int t = 0; t < 420; t++) {
                E4 e;
                if (klang && !t) {
                    x.sp[0].pos = plan.klang[0].pos + V2{-1.1f, 0};
                } else if (klang && !klingt) e[0].weg = e[0].ziel = {.2f, 0}, e[0].angriff = t % 20 < 4;
                else if (x.sp[0].pos.x < 38) e[0].weg = norm(V2{x.sp[0].pos.x < 25.8f ? 26.f : 38.f, 2} - x.sp[0].pos);
                x.tick(e), plumps += zaehl(x, EA::TeichPlumps), klingt += zaehl(x, EA::Klingt), aus += zaehl(x, EA::KlangAus);
            }
            PRUEFE(klang == (klingt > 0) && klang == (plumps == 0), "Klang %d: %d-mal geklungen, %d Plumpser", klang, klingt, plumps);
            if (klang) PRUEFE(x.sp[0].pos.x > 36, "er ist drüben (%.1f)", double(x.sp[0].pos.x));
            else PRUEFE(x.sp[0].pos.x < 27 && x.sp[0].leben == x.sp[0].maxLeben, "Olli trägt ihn zurück, ohne Aua (%.1f)", double(x.sp[0].pos.x));
        }
    }
    {  // das Licht geht wieder aus, und jeder Plumps macht es ein wenig länger
        int kurz = 0;
        for (int st = 0; st < STUFEN; st++) {
            Welt x = neu(1, Stufe(st));
            stelle(x, {22, 3});
            Pruefer::klingt(x, 0, 0);
            const int rest = x.brueckeRest(0);
            int aus = 0, flackert = 0, t = 0;
            for (; t < 900 && !aus; t++) x.tick(E4{}), aus += zaehl(x, EA::KlangAus), flackert += zaehl(x, EA::KlangFlackert);
            PRUEFE(aus == 1 && flackert == 1, "Stufe %d: aus nach %d Takten, geflackert %d", st, t, flackert);
            PRUEFE(!st || rest < kurz, "schwerer heißt kürzer (%d, %d)", rest, kurz);
            kurz = rest;
            x.brueckeNass[0] = 3, Pruefer::klingt(x, 0, 0);
            PRUEFE(x.brueckeRest(0) > rest, "nach Plumpsern bleibt es länger hell");
        }
    }
}
static void computer() {  // Computerfreunde kommen über jede Brücke, allein und zu viert
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++)
            for (float k : {.35f, 1.f}) {
                int schlecht = 0, lang = 0, plumps = 0;
                for (int b : {0, 1, 3})
                    for (uint32_t saat = 1; saat <= 3; saat++) {
                        Welt x = neu(n, Stufe(st), saat);
                        const auto& s = plan.steg9[size_t(b)];
                        const V2 von = plan.blatt[size_t(s.von)].pos, bis = plan.blatt[size_t(s.bis)].pos;
                        stelle(x, von - V2{4, 0});
                        int t = 0;
                        int klang = 0;
                        for (; t < 60 * 60; t++) {
                            bool drueben = true;
                            for (auto& p : x.sp)
                                if (p.aktiv) drueben &= p.pos.x > bis.x + 1.2f;
                            if (drueben || x.kampf >= 0) break;
                            E4 e;
                            for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                            x.tick(e), plumps += zaehl(x, EA::TeichPlumps), klang += zaehl(x, EA::Klingt);
                        }
                        schlecht += t >= 60 * 60, lang = std::max(lang, t);
                        if (t >= 60 * 60) {
                            printf("   hängt an Brücke %d, Saat %u:", b, saat);
                            for (auto& p : x.sp) if (p.aktiv) printf(" (%.1f %.1f) Held %d", double(p.pos.x), double(p.pos.z), int(p.held));
                            printf(" Rest %d, geklungen %d, z %d, wahl %d, Blick %.1f %.1f\n", x.brueckeRest(b), klang, int(x.sp[0].z), x.sp[0].wahl, double(x.sp[0].blick.x), double(x.sp[0].blick.z));
                        }
                    }
                PRUEFE(!schlecht, "Stufe %d, %d Helden, können %.2f: %d hängen", st, n, double(k), schlecht);
                if (k == 1 || st == 3) printf("Brücken Stufe %d, %d Helden, können %.2f: längstens %d s, %d Plumpser\n", st, n, double(k), lang / 60, plumps);
            }
}
static void schwarm() {
    {  // jeder Hieb geht hindurch, bis der Kristall klingt
        Welt x = kampf(2, Stufe::Mittel, 5, 0);
        const V2 q = plan.klang[8].pos;
        const int i = Pruefer::neu(x, Art::Schwarm, q + V2{3, 2});
        auto& g = x.ge[size_t(i)];
        g.z = GZ::Laeuft;
        const int leben = g.leben;
        Pruefer::hau(x, i, 5, {1, 0}, 0);
        PRUEFE(g.lebt && g.leben == leben, "der Hieb geht hindurch (%d von %d)", g.leben, leben);
        Pruefer::klingt(x, 8, 0);
        PRUEFE(g.starr > 0 && zaehl(x, EA::SchwarmFaellt) == 1, "beim Klang fallen sie hin (%d)", g.starr);
        const V2 o = g.pos;
        x.tick(E4{});
        Pruefer::hau(x, i, 5, {1, 0}, 0);
        PRUEFE(!g.lebt || g.leben < leben, "jetzt zählt jeder Treffer (%d)", g.leben);
        PRUEFE(laenge(g.pos - o) < 1, "sie liegen still");
        int hoch = 0;
        for (int t = 0; t < 400 && g.lebt; t++) x.sp[0].leben = x.sp[1].leben = 9, x.tick(E4{}), hoch += zaehl(x, EA::SchwarmHoch);
        PRUEFE(hoch == 1, "danach fliegen sie wieder auf (%d)", hoch);
    }
    {  // weit weg hört er nichts
        Welt x = kampf(1, Stufe::Mittel, 5, 0);
        const int i = Pruefer::neu(x, Art::Schwarm, plan.klang[8].pos + V2{KLANG_WEIT + 2, 6});
        x.ge[size_t(i)].z = GZ::Laeuft;
        Pruefer::klingt(x, 8, 0);
        PRUEFE(x.ge[size_t(i)].starr <= 0, "zu weit weg");
    }
    {  // zerzaust, tut aber nur mäßig weh und lässt wieder los
        Welt x = kampf(1, Stufe::Mittel, 5, 0);
        const int i = Pruefer::neu(x, Art::Schwarm, x.sp[0].pos + V2{5, 0});
        x.ge[size_t(i)].z = GZ::Laeuft;
        int packt = 0, zaust = 0, los = 0;
        const int leben = x.sp[0].leben;
        for (int t = 0; t < 1100 && !los; t++) x.tick(E4{}), packt += zaehl(x, EA::SchwarmPackt), zaust += zaehl(x, EA::SchwarmZaust), los += zaehl(x, EA::SchwarmLos);
        PRUEFE(packt >= 1 && zaust >= 1 && zaust <= 3 && los >= 1, "packt %d, zaust %d, lässt los %d", packt, zaust, los);
        PRUEFE(x.sp[0].leben >= leben - 6 && x.sp[0].leben < leben, "Leben %d von %d, %d-mal", x.sp[0].leben, leben, zaust);
    }
    for (int k = 0; k < int(plan.kampf.size()); k++) {  // Computerfreunde laufen nur zu Kristallen auf dem Kampfplatz, nicht zu einem näheren dahinter
        const auto& f = plan.kampf[size_t(k)].f;
        if (plan.kampf[size_t(k)].spiel != SA::Keins) continue;
        for (float z : {f.a.z + .6f, f.b.z - .6f})
            for (float px : {f.a.x + .6f, f.b.x - .6f}) {
                Welt x = kampf(4, Stufe::Leicht, 7, k);
                const int i = Pruefer::neu(x, Art::Schwarm, {px, z});
                x.ge[size_t(i)].z = GZ::Laeuft;
                for (int q = 0; q < 4; q++) x.sp[size_t(q)].pos = {std::clamp(px, f.a.x + .6f, f.b.x - .6f), f.mitte().z + float(q)};
                int fiel = 0;
                for (int t = 0; t < 60 * 25 && !fiel; t++) {
                    E4 e;
                    for (int q = 0; q < 4; q++) x.sp[size_t(q)].leben = 8, e[size_t(q)] = computerspieler(x, q, .9f);
                    x.tick(e), fiel += zaehl(x, EA::SchwarmFaellt);
                }
                PRUEFE(fiel, "Kampf %d, Schwarm in der Ecke %.0f %.0f: keiner klopft", k, double(px), double(z));
            }
    }
    for (int st = 0; st < STUFEN; st++)  // Computerfreunde werden mit zweien fertig
        for (float k : {.35f, 1.f}) {
            int gut = 0, sek = 0;
            for (uint32_t saat = 1; saat <= 6; saat++) {
                Welt x = kampf(2, Stufe(st), saat, 1);
                for (int q = 0; q < 2; q++) Pruefer::neu(x, Art::Schwarm, plan.kampf[1].f.mitte() + V2{q ? 7.f : -7.f, 4});
                int t = 0;
                for (; t < 60 * 70; t++) {
                    bool da = false;
                    for (auto& g : x.ge) da |= g.lebt && g.art == Art::Schwarm;
                    if (!da) break;
                    for (auto& p : x.sp) p.leben = p.maxLeben;
                    E4 e;
                    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                    x.tick(e);
                }
                gut += t < 60 * 70, sek += t / 60;
            }
            printf("Zwei Schwärme, Stufe %d, können %.2f: %d von 6, %d s\n", st, double(k), gut, sek / 6);
            PRUEFE(gut == 6, "Schwarm Stufe %d, können %.2f: nur %d von 6", st, double(k), gut);
        }
}
static size_t schacht() {
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Buddeln) return k;
    return 0;
}
static Welt buddeln(int n, Stufe st, uint32_t saat) {
    Welt x = neu(n, st, saat);
    stelle(x, plan.kampf[schacht()].f.mitte() + V2{-10, 0});
    for (int t = 0; t < 300 && !x.buLaeuft(); t++) {
        E4 e;
        for (auto& q : e) q.weg = {1, 0};
        x.tick(e);
    }
    for (int t = 0; t < 300 && x.wellenPause > 0; t++) x.tick(E4{});
    return x;
}
static void leer(Welt& x, int ab = 3) {  // nur noch die Platte ganz unten
    for (size_t y = size_t(ab); y + 1 < x.buddel.reihen.size(); y++)
        for (auto& f : x.buddel.reihen[y]) f = {};
}
static void graben() {
    {
        Welt x = buddeln(2, Stufe::Mittel, 4);
        PRUEFE(x.buLaeuft() && x.buddel.platte > 5, "der Buddelschacht beginnt (Platte in Reihe %d)", x.buddel.platte);
        for (int t = 0; t < 60; t++) x.tick(E4{});
        PRUEFE(std::fabs(x.buddel.wer[0].y - 3) < .01f, "steht oben auf den Blöcken (%.2f)", double(x.buddel.wer[0].y));
        // eine Gruppe aus vieren
        auto& r = x.buddel.reihen;
        const int f = int(std::floor(x.buddel.wer[0].x));
        for (int y = 3; y < 6; y++)
            for (auto& q : r[size_t(y)]) q = BuFeld{}, q.art = uint8_t(y % 2 ? 1 : 2);
        for (int q = 0; q < BU_W; q++)
            if (q != f && q != f + 1) r[3][size_t(q)].art = 3;
        r[3][size_t(f)].gem = true;
        E4 e;
        e[0].weg = {0, 1}, e[0].angriff = true;
        int weg = 0, fund = 0;
        for (int t = 0; t < 18; t++) x.tick(e), weg += zaehl(x, EA::BuWeg), fund += zaehl(x, EA::BuFund);
        PRUEFE(weg == 2 && fund == 1 && x.buddel.funde == 1, "beide gleichen Felder sind weg (%d), Edelstein %d", weg, fund);
    }
    {  // B während des Grabens wird gemerkt
        Welt x = buddeln(1, Stufe::Mittel, 4);
        for (int t = 0; t < 60; t++) x.tick(E4{});
        const int f = int(std::floor(x.buddel.wer[0].x)), v = f > 1 ? -1 : 1;
        x.sp[0].computer = false;
        for (auto& q : x.buddel.reihen[3]) q.art = 2;
        x.buddel.reihen[2][size_t(f + v)].art = 3;
        E4 e;
        e[0].weg = {float(v), 0}, e[0].angriff = true;
        for (int t = 0; t < 20 && !x.buddel.wer[0].graebt; t++) x.tick(e);
        PRUEFE(x.buddel.wer[0].graebt > 0, "er gräbt zur Seite");
        int hopp = 0;
        for (int t = 0; t < 30; t++) e = E4{}, e[0].hoch = t < 3, x.tick(e), hopp += zaehl(x, EA::BuHopp);
        PRUEFE(hopp == 1, "B beim Graben: %d Hüpfer", hopp);
    }
    for (int v : {-1, 1}) {  // mit B kommt man auf den Klotz nebenan
        Welt x = buddeln(1, Stufe::Mittel, 3);
        leer(x);
        for (int t = 0; t < 170; t++) x.tick(E4{});
        auto& b = x.buddel.wer[0];
        b.x = float(BU_W / 2) + .5f;
        const int f = BU_W / 2, y = int(std::floor(b.y - .05f));
        for (int k = 1; k < 4; k++) x.buddel.reihen[size_t(y)][size_t(f + v * k)].art = uint8_t(1 + k % 2);
        const float unten = b.y;
        E4 e;
        e[0].weg = {float(v), 0};
        for (int t = 0; t < 60; t++) e[0].hoch = t == 10, x.tick(e);
        PRUEFE(b.y < unten - .9f, "hüpft auf den Nachbarklotz (%.2f statt %.2f)", double(b.y), double(unten));
    }
    {  // was keinen Halt hat, wackelt erst und fällt dann. Wer darunter steht, ist platt
        Welt x = buddeln(1, Stufe::Mittel, 3);
        leer(x);
        for (int t = 0; t < 170; t++) x.tick(E4{});
        auto& b = x.buddel.wer[0];
        const int f = int(std::floor(b.x)), y = int(std::floor(b.y - .05f));
        PRUEFE(y == x.buddel.platte - 1, "er steht auf der Platte (%d, %d)", y, x.buddel.platte);
        x.buddel.reihen[size_t(y - 4)][size_t(f)].art = 2;
        int wackelt = 0, platt = 0, wann = 0;
        for (int t = 0; t < 240 && !platt; t++) x.tick(E4{}), wackelt += zaehl(x, EA::BuWackelt), platt += zaehl(x, EA::BuPlatt), wann = t;
        PRUEFE(wackelt == 1 && platt == 1 && wann > 40, "gewackelt %d, platt %d nach %d Takten", wackelt, platt, wann);
        PRUEFE(b.platt > 0 && x.sp[0].leben == x.sp[0].maxLeben, "platt tut nicht weh");
        // Fällt noch einer hinterher, zerbröselt auch der und steckt nicht in ihm fest
        x.buddel.reihen[size_t(y - 4)][size_t(f)].art = 2;
        int weg = 0;
        platt = 0;
        for (int t = 0; t < 240 && !weg; t++) b.platt = 30, x.tick(E4{}), weg += zaehl(x, EA::BuWeg), platt += zaehl(x, EA::BuPlatt);
        PRUEFE(weg == 1 && !platt && x.buddel.reihen[size_t(y)][size_t(f)].art == BU_LUFT, "zweiter Klotz: weg %d, platt %d, Feld %d", weg, platt, int(x.buddel.reihen[size_t(y)][size_t(f)].art));
    }
    {  // ohne Edelsteine bricht sie gar nicht
        Welt x = buddeln(2, Stufe::Mittel, 3);
        leer(x);
        for (int t = 0; t < 170; t++) x.tick(E4{});
        int bricht = 0, stampft = 0;
        for (int t = 0; t < 120; t++) {
            E4 e;
            for (int i = 0; i < 2; i++) e[size_t(i)].weg = {0, 1}, e[size_t(i)].angriff = t % 20 < 4;
            x.tick(e), bricht += zaehl(x, EA::BuBricht), stampft += zaehl(x, EA::BuStampft);
        }
        PRUEFE(!bricht && stampft >= 4, "ohne Edelsteine hält sie (%d, %d)", bricht, stampft);
    }
    {  // die Platte: einer allein schafft es zu zweit nicht
        for (int zwei = 0; zwei < 2; zwei++) {
            Welt x = buddeln(2, Stufe::Mittel, 3);
            leer(x);
            for (int t = 0; t < 170; t++) x.tick(E4{});
            int bricht = 0;
            const int runde = x.spiel.runde;
            x.buddel.hier = x.buddel.brauch;
            for (int t = 0; t < 240 && !bricht; t++) {
                E4 e;
                for (int i = 0; i <= zwei; i++) e[size_t(i)].weg = {0, 1}, e[size_t(i)].angriff = t % 20 < 4;
                x.tick(e), bricht += zaehl(x, EA::BuBricht);
            }
            PRUEFE(bricht == zwei, "%d stampfen: gebrochen %d", zwei + 1, bricht);
            if (!zwei) continue;
            x.tick(E4{});
            PRUEFE(x.spiel.runde == runde + 1, "der nächste Abschnitt beginnt (%d)", x.spiel.runde);
        }
    }
}
static void messen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4 && (nur < 0 || nur == st); n++)
            for (float k : {.35f, .7f, 1.f}) {
                int gut = 0, sek = 0, platt = 0, fund = 0;
                for (int r = 1; r <= runden; r++) {
                    Welt x = buddeln(n, Stufe(st), uint32_t(r));
                    int t = 0;
                    for (; t < 60 * 300 && x.buLaeuft(); t++) {
                        E4 e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), platt += zaehl(x, EA::BuPlatt), fund += zaehl(x, EA::BuFund);
                    }
                    gut += t < 60 * 300, sek += t / 60;
                    if (t >= 60 * 300) {
                        printf("   hängt: Runde %d, Platte %d,", x.spiel.runde, x.buddel.platte);
                        for (int i = 0; i < n; i++) printf(" (%.2f %.2f)", double(x.buddel.wer[size_t(i)].x), double(x.buddel.wer[size_t(i)].y));
                        printf(" %d von %d\n", x.buddel.hier, x.buddel.brauch);
                        for (int y = std::max(0, x.buddel.platte - 9); y <= x.buddel.platte; y++, puts(""))
                            for (int f = 0; f < BU_W; f++) {
                                const auto& q = x.buddel.reihen[size_t(y)][size_t(f)];
                                char c = q.gem ? '*' : " 1234OPW"[q.art];
                                for (int i = 0; i < n; i++)
                                    if (int(x.buddel.wer[size_t(i)].x) == f && int(std::floor(x.buddel.wer[size_t(i)].y - .05f)) == y) c = '@';
                                printf("%c%c", c, q.wackelt ? '~' : ' ');
                            }
                    }
                }
                printf("Buddelschacht Stufe %d, %d Helden, können %.2f: %d von %d, %d s, platt %.1f, Edelsteine %.1f\n", st, n, double(k), gut, runden, sek / runden, double(platt) / runden, double(fund) / runden);
                if (nur < 0) PRUEFE(gut == runden, "Buddelschacht Stufe %d, %d Helden, können %.2f hängt", st, n, double(k));
            }
}
static void spur() {  // zum Nachsehen: das ganze Level, und wo es klemmt
    for (uint32_t saat = 1; saat < 9; saat++) {
        Welt x = neu(4, Stufe::Mittel, saat);
        int nr = -1, seit = 0;
        for (int t = 0; t < 60 * 60 * 12 && !x.gewonnen; t++) {
            E4 e;
            for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .6f);
            if (x.wahlZeit) for (auto& q : e) q.ok = t % 20 < 3;
            x.tick(e);
            const int jetzt = x.wegNr + 100 * x.kampfZahl;
            if (jetzt != nr) nr = jetzt, seit = t;
            if (x.kampf >= 0 || t - seit < 3600) continue;
            if (t - seit > 4000) break;
            if (t % 40) continue;
            printf("Saat %u %d Weg %d Rest", saat, t / 60, x.wegNr);
            for (int r : x.brueckeT) printf(" %d", r);
            for (int i = 0; i < 4; i++) printf(" | %.1f %.1f u%d z%d w%.1f/%.1f a%d", double(x.sp[size_t(i)].pos.x), double(x.sp[size_t(i)].pos.z), x.plan.uferBei(x.sp[size_t(i)].pos), int(x.sp[size_t(i)].z), double(e[size_t(i)].weg.x), double(e[size_t(i)].weg.z), e[size_t(i)].angriff);
            puts("");
        }
        printf("Saat %u %s\n", saat, x.gewonnen ? "fertig" : "klemmt");
    }
}
int main(int argc, char** argv) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("9-1");
    if (argc > 1 && !strcmp(argv[1], "spur")) return spur(), 0;
    if (argc > 1) return messen(argc > 2 ? atoi(argv[2]) : 4, argc > 3 ? atoi(argv[3]) : -1), 0;
    bruecken(), schwarm(), graben(), computer(), messen(2, -1);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
