// 8-5: König Großmaul und das Zähneputzen. Aufruf: test_grossmaul [boss|zaehne [Runden [Stufe]]]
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
static Welt vorIhm(int n, Stufe st = Stufe::Mittel, uint32_t saat = 5) {
    Welt x = neu(n, st, saat);
    stelle(x, plan.kampf[3].f.mitte() + V2{-10, 0});
    for (int t = 0; t < 900 && x.boss.art != BA::Grossmaul; t++) {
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
static void bisAuf(Welt& x) {  // wartet, bis er Haaa macht
    Pruefer::ansage(x, 0);
    for (int t = 0; t < 60 && x.gross.maul != GM_AUF; t++) heil(x), x.tick(E4{});
}
static void balken() {
    {  // aufheben, zu früh drücken, einklemmen, die anderen hauen
        Welt x = vorIhm(2);
        PRUEFE(x.boss.art == BA::Grossmaul && x.boss.z == BZ::Laeuft, "der Boss ist da");
        x.sp[0].pos = x.gross.balken[0].pos;
        E4 y;
        y[0].sprung = true;
        x.tick(E4{}), x.tick(y);
        PRUEFE(x.gmTraegt(0) == 0 && zaehl(x, EA::GmNimmt) == 1, "Y nimmt den Balken");
        for (int t = 0; t < 20; t++) x.tick(E4{});
        x.sp[0].pos = x.gmMund() + x.ge[size_t(x.boss.teil[0])].blick;
        x.tick(E4{}), x.tick(y);
        PRUEFE(zaehl(x, EA::GmFrueh) == 1 && x.gmTraegt(0) == 0, "zu früh: Er behält den Balken");
        bisAuf(x);
        PRUEFE(x.gross.maul == GM_AUF, "Haaa!");
        x.sp[0].pos = x.gmMund() + x.ge[size_t(x.boss.teil[0])].blick * .6f;
        x.tick(E4{}), x.tick(y);
        PRUEFE(x.gmGlaenzt() && x.boss.z == BZ::Wanken && x.gross.klemmt == 0 && x.gmTraegt(0) < 0, "das Maul klemmt");
        const int vorher = x.boss.leben;
        x.sp[1].pos = x.gmMund() + x.ge[size_t(x.boss.teil[0])].blick * 3.f + V2{0, 2};
        int t = 0;
        for (; t < 200 && x.gmGlaenzt(); t++) {
            E4 e = y;
            x.sp[1].computer = true, e[1] = computerspieler(x, 1, 1);
            heil(x), x.tick(e);
        }
        PRUEFE(t == 200 && vorher - x.boss.leben > x.boss.maxLeben / 60, "solange er hält, hauen die anderen (%d Takte, %d von %d)", t, vorher - x.boss.leben, x.boss.maxLeben);
        int schnapp = 0;
        for (t = 0; t < 60 && !schnapp; t++) heil(x), x.tick(E4{}), schnapp += zaehl(x, EA::GmSchnapp);
        PRUEFE(schnapp && t < 40 && x.boss.z != BZ::Wanken, "lässt er los, schnappt es zu (%d)", t);
        for (t = 0; t < 400 && x.gross.balken[0].neu; t++) heil(x), x.tick(E4{});
        PRUEFE(!x.gross.balken[0].neu && x.gross.balken[0].wer < 0, "ein neuer Balken wird angeschwemmt");
    }
    {  // Trägt der Computerfreund auch einen Balken, lässt er ihn fallen und haut
        Welt x = vorIhm(2);
        x.gross.balken[0].wer = 0, x.gross.balken[1].wer = 1, x.sp[1].computer = true;
        bisAuf(x);
        x.sp[0].pos = x.gmMund() + x.ge[size_t(x.boss.teil[0])].blick * .6f;
        E4 y;
        y[0].sprung = true;
        x.tick(E4{}), x.tick(y);
        PRUEFE(x.gross.klemmt == 0 && x.gmTraegt(1) < 0, "der zweite Balken fällt hin");
        x.sp[1].pos = x.gmMund() + x.ge[size_t(x.boss.teil[0])].blick * 3.f + V2{0, 2};
        const int vorher = x.boss.leben;
        for (int t = 0; t < 220 && x.gmGlaenzt(); t++) {
            E4 e = y;
            e[1] = computerspieler(x, 1, 1), heil(x), x.tick(e);
        }
        PRUEFE(vorher - x.boss.leben > x.boss.maxLeben / 60, "und der Freund haut (%d)", vorher - x.boss.leben);
    }
    {  // Mit Balken in der Hand einen Freund befreien
        Welt x = vorIhm(2);
        x.gross.balken[0].wer = 0, x.sp[1].z = SZ::Blase, x.sp[1].leben = 0, x.sp[1].rettung = 0, x.sp[1].t = 0;
        x.sp[1].pos = plan.kampf[3].f.mitte() + V2{-6, 4};
        E4 y;
        y[0].sprung = true;
        x.tick(E4{});
        for (int t = 0; t < 300 && x.sp[1].z == SZ::Blase; t++) x.sp[0].pos = x.sp[1].pos + V2{1, 0}, x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 9, x.tick(y);
        PRUEFE(x.gmTraegt(0) < 0 && x.sp[1].z != SZ::Blase, "Balken hinlegen, Freund befreien");
    }
    {  // Wer in der Bahn bleibt, wird gekaut, wer daneben steht, nicht
        Welt x = vorIhm(2);
        bisAuf(x);
        int gekaut = 0, wer = -1;
        for (int t = 0; t < 200 && !gekaut; t++) {
            const V2 b = x.ge[size_t(x.boss.teil[0])].blick;
            x.sp[0].pos = x.gmMund() + b * 3, x.sp[1].pos = x.gmMund() + b * 3 + V2{b.z, -b.x} * 2.4f;
            x.sp[0].schutz = 0;
            x.tick(E4{});
            for (auto& q : x.ereignisse)
                if (q.art == EA::GmKaut) gekaut++, wer = int(q.wert);
        }
        PRUEFE(gekaut == 1 && wer == 0, "Haps! (%d, Held %d)", gekaut, wer);
    }
    for (int springt = 0; springt < 2; springt++) {  // die Rolle: darüberspringen hilft
        Welt x = vorIhm(1, Stufe::Schwer);
        Pruefer::ansage(x, 1);
        const int vorher = x.sp[0].leben = x.sp[0].maxLeben;
        bool rollte = false;
        for (int t = 0; t < 320; t++) {
            E4 e;
            for (auto& f : x.gf)
                if (f.lebt && f.stamm) {
                    rollte = true;
                    const float wo = f.pos.x + (f.nach.x - f.pos.x) * std::max(0.f, float(f.t - f.ansage) / float(f.dauer)), vor = (x.sp[0].pos.x - wo) * (f.nach.x > f.pos.x ? 1.f : -1.f);
                    e[0].hoch = springt && f.wirkt() && vor > 0 && vor < 3;
                }
            x.tick(e);
            if (x.boss.z != BZ::Angriff) break;
        }
        PRUEFE(rollte && (x.sp[0].leben == vorher) == (springt == 1), "Rolle %s: %d von %d", springt ? "übersprungen" : "stehen geblieben", x.sp[0].leben, vorher);
    }
    {  // Trägt nie jemand einen Balken, hilft irgendwann das Glühwürmchen
        Welt x = vorIhm(2);
        int hilft = 0, t = 0;
        for (; t < 100 * TAKT && !hilft; t++) heil(x), x.tick(E4{}), hilft += zaehl(x, EA::GmHilft);
        PRUEFE(hilft && x.gmGlaenzt(), "das Glühwürmchen hilft nach %d s", t / 60);
    }
}
static void bossMessen(int runden, int nur, bool pruefen) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4 && (nur < 0 || nur == st); n++)
            for (float k : {.35f, .7f, 1.f}) {
                int auf = 0, nimmt = 0, legt = 0;
                int gut = 0, blase = 0, klemm = 0, sek = 0, haengt = 0, rest = 0;
                for (int r = 1; r <= runden; r++) {
                    Welt x = vorIhm(n, Stufe(st), uint32_t(r) * 7);
                    for (auto& p : x.sp) p.computer = p.aktiv;
                    int t = 0;
                    int neustart = 0;
                    for (; t < 60 * 420 && x.boss.art == BA::Grossmaul && x.boss.z != BZ::Befreit && !neustart; t++) {
                        E4 e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), neustart += zaehl(x, EA::Neustart), klemm += zaehl(x, EA::GmKlemmt), blase += zaehl(x, EA::Blase), auf += zaehl(x, EA::GmAuf), nimmt += zaehl(x, EA::GmNimmt), legt += zaehl(x, EA::GmLegt);
                        if (x.boss.art == BA::Grossmaul) rest = x.boss.leben * 100 / x.boss.maxLeben;
                    }
                    gut += x.boss.z == BZ::Befreit, sek += t / 60, haengt += t >= 60 * 420;
                }
                printf("Großmaul Stufe %d, %d Helden, können %.2f: %d von %d, %d s, %.1f geklemmt, %.1f Blasen, zuletzt %d %%  (Haaa %d, nimmt %d, legt %d)\n", st, n, double(k), gut, runden, sek / runden, double(klemm) / runden, double(blase) / runden, rest, auf / runden, nimmt / runden, legt / runden);
                if (pruefen) PRUEFE(!haengt, "Großmaul Stufe %d, %d Helden, können %.2f hängt", st, n, double(k));
            }
}
static Welt imMaul(int n, Stufe st, uint32_t saat) {
    Welt x = neu(n, st, saat);
    stelle(x, plan.kampf[4].f.mitte() + V2{-9, 0});
    for (int t = 0; t < 400 && !x.zpLaeuft(); t++) {
        E4 e;
        for (auto& q : e) q.weg = {1, 0};
        x.tick(e);
    }
    return x;
}
static void zaehne() {
    {
        Welt x = imMaul(2, Stufe::Mittel, 3);
        PRUEFE(x.zpLaeuft() && x.zpStaubig() > 4, "staubige Zähne: %d", x.zpStaubig());
        for (int t = 0; t < 130; t++) x.tick(E4{});
        int k = 0;
        while (x.zaehne.schmutz[size_t(k)] <= 0) k++;
        const int vor = x.zpStaubig();
        x.sp[0].pos = x.zpZahn(k) + V2{0, k < 5 ? 1.2f : -1.2f};
        E4 y;
        y[0].hilf = true;
        int t = 0;
        for (; t < 300 && x.zaehne.schmutz[size_t(k)] > 0; t++) x.tick(y);
        PRUEFE(x.zpStaubig() == vor - 1 && t > 60 && t < 200, "ein Zahn ist nach %d Takten blank", t);
    }
    {  // Ein Zuckerschleim muss bis zum Zahn, erst dort klebt er
        Welt x = imMaul(2, Stufe::Mittel, 5);
        for (int t = 0; t < 130; t++) x.tick(E4{});
        x.zaehne.schmutz.fill(0), x.zaehne.schmutz[0] = 1, x.zaehne.soll = 0, x.zaehne.welle = 0;
        const int k = Pruefer::neu(x, Art::Schleim, x.feldMitte() + V2{8, 0});
        PRUEFE(k >= 0, "Schleim da");
        x.ge[size_t(k)].jagt = -1;
        V2 zuletzt;
        int klebt = -1;
        for (int t = 0; t < 1200 && klebt < 0; t++) {
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = x.feldMitte() + V2{-9, float(i)};
            zuletzt = x.ge[size_t(k)].pos, x.tick(E4{});
            for (auto& q : x.ereignisse)
                if (q.art == EA::ZpKlebt) klebt = int(q.wert);
        }
        PRUEFE(klebt >= 0 && laenge(zuletzt - x.zpZahn(std::max(0, klebt))) < 1.2f, "klebt am Zahn %d, Abstand %.1f", klebt, double(laenge(zuletzt - x.zpZahn(std::max(0, klebt)))));
    }
    {  // Tuba auf Leicht: Wer beim Mmmh noch eine halbe Sekunde hält, dem passiert nichts
        Welt x = imMaul(2, Stufe::Leicht, 4);
        for (int t = 0; t < 130; t++) x.tick(E4{});
        x.zaehne.schmutz.fill(0), x.zaehne.soll = 0, x.spiel.runde = 3, x.zaehne.welle = 0, x.zaehne.offen = false, x.zaehne.takt = 0, x.zaehne.lang = 200;
        for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = x.zpTuba() + V2{-1.8f, float(i)};
        E4 e;
        e[0].hilf = true;
        int kneift = 0, wann = 0;
        for (int t = 1; t < 80 && !wann; t++) x.tick(e), kneift += zaehl(x, EA::ZpKneift), wann = kneift ? t : 0;
        PRUEFE(wann > 40 && wann < 60, "er kneift nach %d Takten", wann);
    }
    {  // Tuba: Wer beim Mmmh zieht, fliegt weg, beim Aaaa kommt sie heraus
        for (int schlau = 0; schlau < 2; schlau++) {
            Welt x = imMaul(2, Stufe::Leicht, 4);
            for (int t = 0; t < 130; t++) x.tick(E4{});
            x.zaehne.schmutz.fill(0), x.zaehne.soll = 0, x.spiel.runde = 3, x.zaehne.welle = 0, x.zaehne.offen = false, x.zaehne.takt = 0, x.zaehne.zug = 0;
            int kneift = 0, plopp = 0, t = 0;
            for (; t < 60 * 40 && !plopp && x.zpLaeuft(); t++) {
                E4 e;
                for (int i = 0; i < 2; i++) {
                    const V2 d = x.zpTuba() + V2{-1.8f, float(i)} - x.sp[size_t(i)].pos;
                    if (laenge(d) > .6f) e[size_t(i)].weg = norm(d);
                    else e[size_t(i)].hilf = !schlau || x.zaehne.offen;
                }
                x.tick(e), kneift += zaehl(x, EA::ZpKneift), plopp += zaehl(x, EA::ZpPlopp);
            }
            PRUEFE(schlau ? plopp && !kneift : kneift > 0, "%s: %d-mal gekniffen, Plopp %d nach %d s", schlau ? "nur beim Aaaa" : "immer ziehen", kneift, plopp, t / 60);
        }
    }
}
static void zaehneMessen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4 && (nur < 0 || nur == st); n++)
            for (float k : {.35f, .7f, 1.f}) {
                int gut = 0, sek = 0, klebt = 0, nass = 0, kneift = 0;
                for (int r = 1; r <= runden; r++) {
                    Welt x = imMaul(n, Stufe(st), uint32_t(r));
                    int t = 0;
                    for (; t < 60 * 300 && x.zpLaeuft(); t++) {
                        E4 e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), klebt += zaehl(x, EA::ZpKlebt), nass += zaehl(x, EA::ZpNass), kneift += zaehl(x, EA::ZpKneift);
                    }
                    gut += t < 60 * 300, sek += t / 60;
                }
                printf("Zähne Stufe %d, %d Helden, können %.2f: %d von %d, %d s, klebt %.1f nass %.1f kneift %.1f\n", st, n, double(k), gut, runden, sek / runden, double(klebt) / runden, double(nass) / runden, double(kneift) / runden);
                PRUEFE(gut == runden, "Zähne Stufe %d, %d Helden, können %.2f hängt", st, n, double(k));
            }
}
int main(int argc, char** argv) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("8-5");
    const int runden = argc > 2 ? atoi(argv[2]) : 8, nur = argc > 3 ? atoi(argv[3]) : -1;
    if (argc > 1 && !strcmp(argv[1], "boss")) return bossMessen(runden, nur, false), 0;
    if (argc > 1) return zaehneMessen(runden, nur), 0;
    balken(), zaehne(), bossMessen(2, -1, true), zaehneMessen(2, -1);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
