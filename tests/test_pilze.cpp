// 9-2 „Der Pilzgarten": Leuchtpilze, Riesenpilz zu zweit, Tropfsteinschnecke und die Glühkinder. Aufruf: test_pilze [messen [Runden [Stufe]] | spur]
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
    static void betaeube(Welt& x, int i, int d) { x.betaeube(i, d); }
    static int neu(Welt& x, Art a, V2 o) { return x.erzeuge(a, o); }
    static void hau(Welt& x, int i, int schaden, V2 d, int held) { x.schadeGegner(i, schaden, d, 0, held, Ha::Nah); }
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
    x.warteschlange.clear();
    return x;
}

static void pilze() {
    int n = 0;
    for (auto& b : plan.blatt) n += b.pilz;
    PRUEFE(n >= 10 && plan.pilze, "%d Leuchtpilze", n);
    for (int mitB = 0; mitB < 2; mitB++) {  // stellt sich darauf und wird immer wieder hochgeworfen
        Welt x = neu(1);
        x.sp[0].computer = false;
        stelle(x, plan.blatt[0].pos - V2{3, 0});
        x.sp[0].pos = plan.blatt[0].pos - V2{3, 0};
        float hoch = 0;
        int hops = 0, boing = 0;
        for (int t = 0; t < 400; t++) {
            E4 e;
            const V2 d = plan.blatt[0].pos - x.sp[0].pos;
            if (laenge(d) > .2f) e[0].weg = norm(d) * .6f;
            e[0].hoch = mitB && x.sp[0].z == SZ::Luft && x.sp[0].vy < 0 && x.sp[0].y < 1.6f;
            x.tick(e), hoch = std::max(hoch, x.sp[0].y);
            for (auto& q : x.ereignisse)
                if (q.art == EA::PilzHuepf) hops++, boing += q.nach.x > 0;
        }
        PRUEFE(hops >= 3 && (mitB ? boing >= 2 && hoch > 5 : !boing && hoch > 3.4f && hoch < 4.4f), "mit B %d: %d Hopser, %d Boing, %.1f m hoch", mitB, hops, boing, double(hoch));
    }
    for (int st = 0; st < STUFEN; st++)  // Computerfreunde kommen über beide Seen
        for (int zahl = 1; zahl <= 4; zahl++)
            for (float k : {.35f, 1.f}) {
                int schlecht = 0, lang = 0, plumps = 0;
                for (auto [von, bis] : {std::pair{30.f, 47.f}, {124.f, 152.f}, {253.f, 271.f}})
                    for (uint32_t saat = 1; saat <= 3; saat++) {
                        Welt x = neu(zahl, Stufe(st), saat);
                        stelle(x, {von, 2});
                        int t = 0;
                        for (; t < 60 * 45; t++) {
                            bool drueben = true;
                            for (auto& p : x.sp)
                                if (p.aktiv) drueben &= p.pos.x > bis - 1;
                            if (drueben || x.kampf >= 0) break;
                            E4 e;
                            for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                            x.tick(e), plumps += zaehl(x, EA::TeichPlumps);
                        }
                        if (t >= 60 * 45) {
                            schlecht++, printf("   hängt vor %.0f, Saat %u:", double(bis), saat);
                            for (auto& p : x.sp)
                                if (p.aktiv) printf(" (%.1f %.1f y%.1f z%d)", double(p.pos.x), double(p.pos.z), double(p.y), int(p.z));
                            puts("");
                        }
                        lang = std::max(lang, t);
                    }
                PRUEFE(!schlecht, "Stufe %d, %d Helden, können %.2f: %d hängen", st, zahl, double(k), schlecht);
                if (k == 1 || st == 3) printf("Seen Stufe %d, %d Helden, können %.2f: längstens %d s, %d Plumpser\n", st, zahl, double(k), lang / 60, plumps);
            }
}
static void riesenpilz() {
    const auto& q = plan.zwei[0];
    {  // drückt nur einer, passiert nichts, drücken beide bei derselben Landung, fliegen beide
        for (int fall = 0; fall < 3; fall++) {
            Welt x = neu(2);
            for (auto& p : x.sp) p.computer = false;
            stelle(x, q.griff[0]);
            x.sp[0].pos = q.griff[0] + V2{-1, 0}, x.sp[1].pos = q.griff[0] + V2{1, 0};
            int flog = 0, allein = 0;
            for (int t = 0; t < 400 && !flog; t++) {
                E4 e;
                const int f = x.zwei[0].t % RP_TAKT, n = x.zwei[0].t / RP_TAKT;
                e[0].hoch = f == RP_TAKT - 6 && n % 2 == 0, e[1].hoch = fall == 1 ? f == 4 && n % 2 == 1 : fall == 2 && f == RP_TAKT - 8 && n % 2 == 1;
                x.tick(e), flog += zaehl(x, EA::RiesenFliegt), allein += zaehl(x, EA::RiesenAllein);
            }
            PRUEFE((flog > 0) == (fall == 1) && (allein > 0) == (fall != 1), "Fall %d: geflogen %d, allein %d", fall, flog, allein);
            if (!flog) continue;
            for (int t = 0; t < 120; t++) x.tick(E4{});
            for (int i = 0; i < 2; i++) PRUEFE(x.sp[size_t(i)].pos.x > 175 && x.sp[size_t(i)].y < .1f && x.sp[size_t(i)].leben == x.sp[size_t(i)].maxLeben, "Held %d ist drüben (%.1f)", i, double(x.sp[size_t(i)].pos.x));
            PRUEFE(x.zwei[0].offen, "der Steg ist da");
        }
    }
    {  // der Computerfreund drückt nur mit, wenn der Mensch drückt
        for (int will = 0; will < 2; will++) {
            Welt x = neu(4);
            x.sp[0].computer = false;
            stelle(x, q.griff[0]);
            int flog = 0;
            for (int t = 0; t < 1500 && !flog; t++) {
                E4 e;
                for (int i = 1; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .5f);
                e[0].hoch = will && t > 300 && x.zwei[0].t % RP_TAKT == 5;
                x.tick(e), flog += zaehl(x, EA::RiesenFliegt);
            }
            PRUEFE(flog == will, "Mensch drückt %d, geflogen %d", will, flog);
        }
    }
    {  // allein hilft nach einer Minute ein Glühwürmchen
        Welt x = neu(1);
        x.sp[0].computer = false;
        stelle(x, q.griff[0]);
        x.sp[0].pos = q.griff[0];
        int t = 0;
        for (; t < 60 * 90 && !x.zwei[0].offen; t++) {
            E4 e;
            e[0].hoch = x.zwei[0].t % RP_TAKT == 2;
            x.tick(e);
        }
        PRUEFE(x.zwei[0].offen && t > 55 * 60, "das Glühwürmchen hilft nach %d s", t / 60);
    }
    {  // man kommt auch wieder herunter
        Welt x = neu(1);
        x.sp[0].computer = false;
        stelle(x, q.griff[0]);
        x.sp[0].pos = q.griff[0];
        for (int t = 0; t < 200; t++) {
            E4 e;
            e[0].weg = {-1, 0};
            x.tick(e);
        }
        PRUEFE(x.sp[0].pos.x < q.griff[0].x - 4 && x.sp[0].y < .1f, "wieder unten (%.1f, Höhe %.1f)", double(x.sp[0].pos.x), double(x.sp[0].y));
    }
    for (int st = 0; st < STUFEN; st++)
        for (int n = 2; n <= 4; n++)
            for (float k : {.35f, 1.f}) {
                int lang = 0, schlecht = 0;
                for (uint32_t saat = 1; saat <= 4; saat++) {
                    Welt x = neu(n, Stufe(st), saat);
                    stelle(x, {154, 2});
                    int t = 0;
                    for (; t < 60 * 60; t++) {
                        bool drueben = true;
                        for (auto& p : x.sp)
                            if (p.aktiv) drueben &= p.pos.x > 175;
                        if (drueben || x.kampf >= 0) break;
                        E4 e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e);
                    }
                    schlecht += t >= 60 * 60, lang = std::max(lang, t);
                }
                PRUEFE(!schlecht, "Riesenpilz Stufe %d, %d Helden, können %.2f: %d hängen", st, n, double(k), schlecht);
                if (n == 2) printf("Riesenpilz Stufe %d, können %.2f: längstens %d s\n", st, double(k), lang / 60);
            }
}
static void schnecken() {
    {  // oben trifft sie nichts, dann fällt sie, steckt fest und zählt
        Welt x = kampf(1, Stufe::Mittel, 5, 1);
        x.sp[0].computer = false;
        const int i = Pruefer::neu(x, Art::Schnecke, x.sp[0].pos + V2{5, 0});
        auto& g = x.ge[size_t(i)];
        g.z = GZ::Laeuft;
        const int leben = g.leben;
        Pruefer::hau(x, i, 5, {1, 0}, 0);
        PRUEFE(g.leben == leben, "an der Decke trifft sie nichts");
        int los = 0, faellt = 0, hoch = 0;
        V2 wo{};
        const int herz = x.sp[0].leben;
        for (int t = 0; t < 900 && !faellt; t++) {
            E4 e;
            if (los) e[0].weg = {1, 0};  // zur Seite, sobald der Schatten stehen bleibt
            x.tick(e), los += zaehl(x, EA::SchneckeLos), faellt += zaehl(x, EA::SchneckeFaellt);
            if (los && laenge(wo) == 0) wo = g.pos;
        }
        PRUEFE(los == 1 && faellt == 1 && laenge(g.pos - wo) < .1f && x.sp[0].leben == herz, "sie fällt dorthin, wo der Schatten stand (%d, %d), Leben %d von %d", los, faellt, x.sp[0].leben, herz);
        x.tick(E4{});
        Pruefer::hau(x, i, 5, {1, 0}, 0);
        PRUEFE(g.leben < leben, "kopfüber zählt jeder Treffer");
        for (int t = 0; t < 400 && !hoch; t++) x.tick(E4{}), hoch += zaehl(x, EA::SchneckeHoch);
        PRUEFE(hoch == 1, "danach klettert sie wieder hinauf");
    }
    {  // wer stehen bleibt, wird getroffen, und ihre Freunde sind platt
        Welt x = kampf(1, Stufe::Mittel, 5, 1);
        x.sp[0].computer = false;
        const int i = Pruefer::neu(x, Art::Schnecke, x.sp[0].pos), k = Pruefer::neu(x, Art::Knochling, x.sp[0].pos + V2{1, 0});
        x.ge[size_t(i)].z = x.ge[size_t(k)].z = GZ::Laeuft;
        const int herz = x.sp[0].leben;
        int platt = 0, faellt = 0, tief = herz;
        for (int t = 0; t < 900 && !faellt; t++) tief = std::min(tief, x.sp[0].leben), x.sp[0].leben = herz, x.sp[0].schutz = 0, x.ge[size_t(k)].pos = x.ge[size_t(i)].pos + V2{.8f, 0}, x.tick(E4{}), platt += zaehl(x, EA::SchneckePlatt), faellt += zaehl(x, EA::SchneckeFaellt);
        for (int t = 0; t < 4; t++) x.tick(E4{}), tief = std::min(tief, x.sp[0].leben);
        PRUEFE(faellt && platt == 1 && tief < herz, "platt %d, Leben %d von %d", platt, tief, herz);
    }
    for (int fall = 0; fall < 2; fall++) {  // ganz allein mit ihr: nur ihr Aufschlag kann wehtun. Und an der Decke betäubt sie nichts
        Welt x = kampf(1, Stufe::Mittel, 5, 1);
        x.sp[0].computer = false;
        const int i = Pruefer::neu(x, Art::Schnecke, x.sp[0].pos);
        x.ge[size_t(i)].z = GZ::Laeuft;
        for (int k = 0; k < MAX_GEGNER; k++)
            if (k != i) x.ge[size_t(k)].lebt = false;
        const int herz = x.sp[0].leben;
        int faellt = 0;
        for (int t = 0; t < 900 && !faellt; t++) {
            if (fall) Pruefer::betaeube(x, i, 90);
            x.tick(E4{}), faellt += zaehl(x, EA::SchneckeFaellt);
        }
        for (int t = 0; t < 4; t++) x.tick(E4{});
        PRUEFE(faellt && x.sp[0].leben < herz, "allein mit der Schnecke (%d): gefallen %d, Leben %d von %d", fall, faellt, x.sp[0].leben, herz);
    }
    for (int st = 0; st < STUFEN; st++)  // Computerfreunde werden mit zweien fertig
        for (float k : {.35f, 1.f}) {
            int gut = 0, sek = 0;
            for (uint32_t saat = 1; saat <= 6; saat++) {
                Welt x = kampf(2, Stufe(st), saat, 1);
                for (int q = 0; q < 2; q++) Pruefer::neu(x, Art::Schnecke, plan.kampf[1].f.mitte() + V2{q ? 7.f : -7.f, 4});
                int t = 0;
                for (; t < 60 * 90; t++) {
                    bool da = false;
                    for (auto& g : x.ge) da |= g.lebt && g.art == Art::Schnecke;
                    if (!da) break;
                    E4 e;
                    for (int i = 0; i < 2; i++) x.sp[size_t(i)].leben = 9, e[size_t(i)] = computerspieler(x, i, k);
                    x.tick(e);
                }
                gut += t < 60 * 90, sek += t / 60;
            }
            printf("Schnecken Stufe %d, können %.2f: %d von 6, %d s\n", st, double(k), gut, sek / 6);
            PRUEFE(gut == 6, "Schnecken Stufe %d, können %.2f", st, double(k));
        }
}
static Welt stube(int n, Stufe st, uint32_t saat) {
    int platz = -1;
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Gluehkinder) platz = int(k);
    Welt x = neu(n, st, saat);
    stelle(x, plan.kampf[size_t(platz)].f.mitte() - V2{10, 0});
    for (int t = 0; t < 1200 && !(x.gkLaeuft() && x.wellenPause <= 0); t++) {
        E4 e;
        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, 1);
        x.tick(e);
    }
    return x;
}
static void messen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            if (nur >= 0 && st != nur) continue;
            for (float k : {.35f, .7f, 1.f}) {
                if (n < 2 && k < .5f) continue;  // allein spielt nie ein Computerfreund
                int gut = 0, sek = 0, moos = 0, dick = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = stube(n, Stufe(st), uint32_t(r) + 1);
                    PRUEFE(x.gkLaeuft(), "die Glühkinder beginnen");
                    int t = 0;
                    for (; t < 60 * 420 && x.gkLaeuft(); t++) {
                        E4 e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), moos += zaehl(x, EA::GkMoos), dick += zaehl(x, EA::GkZuDick);
                    }
                    gut += t < 60 * 420, sek += t / 60;
                }
                printf("Glühkinder Stufe %d, %d Helden, können %.2f: %d von %d, %d s, im Moos %.1f, zu dick %.1f\n", st, n, double(k), gut, runden, sek / runden, double(moos) / runden, double(dick) / runden);
                PRUEFE(gut == runden, "Glühkinder Stufe %d, %d Helden, können %.2f hängt", st, n, double(k));
            }
        }
}
static void kinder() {
    {  // B hüpft ein wenig, und wer kurz stehen bleibt, dreht sich nicht gleich nach vorn
        Welt x = stube(1, Stufe::Leicht, 3);
        x.sp[0].computer = false;
        E4 e;
        e[0].weg = {1, 0};
        for (int t = 0; t < 20; t++) x.tick(e);
        e = E4{}, e[0].hoch = true;
        float hoch = 0;
        for (int t = 0; t < 10; t++) x.tick(e), hoch = std::max(hoch, x.sp[0].y);
        PRUEFE(hoch > .2f && x.sp[0].blick.x > .8f, "Hüpfer %.2f, Blick %.2f", double(hoch), double(x.sp[0].blick.x));
    }
    {  // niemand fängt: Alle landen im Moos, es geht trotzdem weiter
        Welt x = stube(1, Stufe::Leicht, 3);
        x.sp[0].computer = false;
        int moos = 0, bett = 0;
        for (int t = 0; t < 1500; t++) {
            E4 e;
            if (x.stube.x[0] < GK_HALB - .1f) e[0].weg = {1, 0};
            x.tick(e), moos += zaehl(x, EA::GkMoos), bett += zaehl(x, EA::GkBett);
        }
        PRUEFE(moos >= 4 && !bett && x.gkLaeuft() && x.sp[0].leben == x.sp[0].maxLeben, "im Moos %d, im Bett %d", moos, bett);
    }
    for (int st = 0; st < STUFEN; st++)  // einer spielt, die anderen haben den Controller weggelegt: Es geht trotzdem zu Ende
        for (int n = 2; n <= 4; n++) {
            Welt x = stube(n, Stufe(st), 7);
            for (int i = 1; i < 4; i++) x.sp[size_t(i)].computer = false;
            int t = 0;
            for (; t < 60 * 600 && x.gkLaeuft(); t++) {
                E4 e;
                e[0] = computerspieler(x, 0, .8f), x.tick(e);
            }
            PRUEFE(!x.gkLaeuft(), "Stufe %d, einer von %d fängt: hängt in Runde %d, %d im Bett", st, n, x.spiel.runde, x.stube.imBett);
        }
    {  // Dickerchen klappt einem allein den Hut um, zwei fangen es
        for (int zwei = 0; zwei < 2; zwei++) {
            Welt x = stube(2, Stufe::Mittel, 3);
            for (auto& p : x.sp) p.computer = false;
            auto& s = x.stube;
            s.kind.clear(), s.kind.push_back({});
            auto& q = s.kind[0];
            q.dick = true, q.z = GK_FLIEGT, q.dauer = 60, q.von = q.x = -9, q.nach = -5, q.vonY = 8, q.nachY = GK_HUT;
            s.x[0] = -5.4f, s.x[1] = zwei ? -4.4f : 6.f;
            int hops = 0, zuDick = 0;
            for (int t = 0; t < 80; t++) x.tick(E4{}), hops += zaehl(x, EA::GkHops), zuDick += zaehl(x, EA::GkZuDick);
            PRUEFE(hops == zwei && zuDick == !zwei, "zu %d: %d Hopser, %d zu dick", zwei + 1, hops, zuDick);
        }
    }
}
static void spur() {  // zum Nachsehen: das ganze Level, und wo es klemmt
    for (uint32_t saat = 1; saat < 7; saat++) {
        Welt x = neu(4, Stufe::Mittel, saat);
        int nr = -1, seit = 0;
        for (int t = 0; t < 60 * 60 * 12 && !x.gewonnen; t++) {
            E4 e;
            for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .6f);
            if (x.wahlZeit) for (auto& q : e) q.ok = t % 20 < 3;
            x.tick(e);
            const int jetzt = x.wegNr + 100 * x.kampfZahl;
            if (jetzt != nr) nr = jetzt, seit = t;
            if (x.kampf >= 0 || t - seit < 3000) continue;
            if (t - seit > 3300) break;
            if (t % 30) continue;
            printf("Saat %u %d Weg %d", saat, t / 60, x.wegNr);
            for (int i = 0; i < 4; i++) printf(" | %.1f %.1f y%.1f z%d w%.1f/%.1f", double(x.sp[size_t(i)].pos.x), double(x.sp[size_t(i)].pos.z), double(x.sp[size_t(i)].y), int(x.sp[size_t(i)].z), double(e[size_t(i)].weg.x), double(e[size_t(i)].weg.z));
            puts("");
        }
        printf("Saat %u %s\n", saat, x.gewonnen ? "fertig" : "klemmt");
    }
}
int main(int argc, char** argv) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("9-2");
    if (argc > 1 && !strcmp(argv[1], "spur")) return spur(), 0;
    if (argc > 1) return messen(argc > 2 ? atoi(argv[2]) : 4, argc > 3 ? atoi(argv[3]) : -1), 0;
    pilze(), riesenpilz(), schnecken(), kinder(), messen(2, -1);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
