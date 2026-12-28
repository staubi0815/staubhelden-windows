// Balancing der Figuren: Runas Schild zerplatzt, Finns Serie, Pimms mürbes Eis, Tamos Totem, Klapper auf Schwer
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
namespace sim {
struct Pruefer {
    static void triff(Welt& x, int i, int schaden, V2 von) { x.schadeSpieler(i, schaden, von, -1); }
    static int liegt(Welt& x) { return x.bossStarten(BA::Schleimkoenig), x.bossZustand(BZ::Wanken, 99999), x.boss.lohn = true, x.boss.teil[0]; }
    static void haut(Welt& x, int g, int schaden, int von, Ha art) { x.schadeGegner(g, schaden, {1, 0}, 0, von, art); }
    static void friert(Welt& x, int g, int von) { x.einfrieren(g, von); }
    static bool faellt(Welt& x, int i) { return x.klapperFaellt(i); }
};
}  // namespace sim
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b)                                                            \
    do {                                                                     \
        anzahl++;                                                            \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d  %s\n", __LINE__, #b); \
    } while (0)
static Werte w;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
// Leere Arena, die Welle kommt nie
static Welt neu(std::array<int, 4> h = {0, -1, -1, -1}, Stufe st = Stufe::Mittel) {
    Welt x;
    x.starte(w, st, h, 7);
    x.keinerKommt();
    x.wellenPause = 1 << 28;
    for (auto& p : x.sp) p.leben = p.maxLeben = 200;
    return x;
}
static int setze(Welt& x, Art a, V2 p) {
    int i = x.erzeuge(a, p);
    for (auto& g : x.ge)
        if (g.lebt && g.z == GZ::Entsteht) g.z = GZ::Laeuft, g.t = 0;
    return i;
}
struct Zaehler {
    int e[2048] = {};
    int operator[](EA a) const { return e[int(a)]; }
};
template <class F>
static Zaehler lauf(Welt& x, int takte, F ein) {
    Zaehler z;
    for (int t = 0; t < takte; t++) {
        std::array<Eingabe, 4> e{};
        ein(t, e);
        x.tick(e);
        for (auto& q : x.ereignisse) z.e[int(q.art)]++;
    }
    return z;
}
static Zaehler ruhig(Welt& x, int takte) {
    return lauf(x, takte, [](int, auto&) {});
}
static void stelle(Welt& x, int i, V2 p, V2 blick) { x.sp[i].pos = p, x.sp[i].blick = norm(blick); }
int main() {
    w = Werte::lade(lies("data/werte.json"));
    puts("Runas Schild schluckt eine Menge, dann knallt er, ist eine Weile fort und kommt wieder");
    int hielt[4]{};
    for (int st = 0; st < 4; st++) {
        Welt x = neu({0, -1, -1, -1}, Stufe(st));
        auto& p = x.sp[0];
        stelle(x, 0, {0, 0}, {1, 0});
        const int nah = setze(x, Art::Krieger, {2.2f, 0}), fern = setze(x, Art::Krieger, {6, 0});
        x.ge[nah].leben = x.ge[fern].leben = 900;
        auto schild = [](int, auto& e) { e[0].abwehr = true; };
        lauf(x, 40, schild);
        int knall = 0;
        for (int t = 0; t < 60 && !knall; t++) {
            x.ge[nah].pos = {2.2f, 0}, x.ge[fern].pos = {6, 0}, x.ge[nah].z = x.ge[fern].z = GZ::Betaeubt, x.ge[nah].dauer = x.ge[fern].dauer = 999;
            p.schutz = 0, p.pos = {0, 0}, p.blick = {1, 0}, p.schub = {};
            Pruefer::triff(x, 0, 2, {3, 0});
            hielt[st]++;
            knall += lauf(x, 1, schild)[EA::SchildPlatzt];
        }
        PRUEFE(knall == 1 && p.leben == 200 && p.z != SZ::Schild && p.schildAus > 200);
        PRUEFE(x.ge[nah].leben < 900 && x.ge[fern].leben == 900);  // nur ringsum
        auto z = lauf(x, 200, schild);
        PRUEFE(z[EA::SchildHeil] == 0 && p.z != SZ::Schild);  // ZL hebt ihn so lange nicht
        x.ge[nah].lebt = x.ge[fern].lebt = false;
        z = lauf(x, 140, schild);
        PRUEFE(z[EA::SchildHeil] == 1 && p.z == SZ::Schild && p.schildWeg == 0);
        Pruefer::triff(x, 0, 2, {3, 0});
        PRUEFE(p.schildWeg > 0);
        lauf(x, 90 + 260, [](int, auto&) {});
        PRUEFE(p.schildWeg == 0);  // in Ruhe heilt er
        lauf(x, 5, schild);
        Pruefer::triff(x, 0, 2, {3, 0});
        PRUEFE(p.schildWeg == 0);  // im richtigen Augenblick gehoben kostet es nichts
    }
    printf("  Treffer bis zum Knall: %d %d %d %d\n", hielt[0], hielt[1], hielt[2], hielt[3]);
    PRUEFE(hielt[0] > hielt[1] && hielt[1] > hielt[2] && hielt[2] > hielt[3] && hielt[3] >= 4);
    puts("Finns Pfeile werden mit jedem Treffer in Folge stärker, ein Treffer auf ihn oder eine Pause beendet die Serie");
    {
        long schaden[2]{};
        for (int serie = 0; serie < 2; serie++) {
            Welt x = neu({2, -1, -1, -1});
            const int g = setze(x, Art::Krieger, {4, 0});
            for (int r = 0; r < 400; r++) {
                x.ge[g].leben = 900, x.ge[g].pos = {4, 0}, x.ge[g].z = GZ::Laeuft, x.ge[g].kombiPause = 9;
                if (!serie) x.sp[0].serie = 0;
                Pruefer::haut(x, g, 2, 0, Ha::Pfeil);
                schaden[serie] += 900 - x.ge[g].leben;
                x.sp[0].serieZeit -= 20;
            }
            if (serie) {
                PRUEFE(x.sp[0].serie == 5);
                x.sp[0].schutz = 0, Pruefer::triff(x, 0, 4, {1, 0});
                PRUEFE(x.sp[0].serie == 0);
                x.sp[0].serie = 5, x.sp[0].serieZeit = 80;
                lauf(x, 85, [](int, auto&) {});
                PRUEFE(x.sp[0].serie == 0);
            }
        }
        printf("  %ld ohne, %ld mit Serie\n", schaden[0], schaden[1]);
        PRUEFE(schaden[1] > schaden[0] * 1.18f && schaden[1] < schaden[0] * 1.32f);
    }
    puts("Wen Pimm einfriert, dem tut noch eine Weile alles mehr weh, auch von den anderen");
    {
        for (int wer = 0; wer < 5; wer++) {
            Welt x = neu({wer, 3, -1, -1});
            const int g = setze(x, Art::Krieger, {4, 0});
            Pruefer::friert(x, g, 0);
            PRUEFE((x.ge[g].muerbe > 0) == (wer == 1));
            x.ge[g].eis = 0, x.ge[g].z = GZ::Laeuft, x.ge[g].kombiPause = 9, x.ge[g].leben = 900;
            Pruefer::haut(x, g, 8, 1, Ha::Neben);
            PRUEFE(900 - x.ge[g].leben == (wer == 1 ? 10 : 8));
        }
    }
    puts("Klapper setzt sich auf Schwer nur einmal je Level zusammen, auf Mittel einmal je Kampf");
    for (Stufe st : {Stufe::Mittel, Stufe::Schwer}) {
        Welt x;
        const auto plan = LevelPlan::lade(lies("data/level-1-1.json"), "1-1");
        x.starteLevel(w, plan, st, {4, -1, -1, -1}, 7);
        int auf = 0;
        for (int k = 0; k < 3; k++) {
            x.kampf = 0, x.kampfZahl = k;
            auf += Pruefer::faellt(x, 0);
            x.sp[0].z = SZ::Frei;
        }
        PRUEFE(auf == (st == Stufe::Mittel ? 3 : 1));
    }
    puts("Langsame Schläge auf den liegenden Boss: auf Leicht und Mittel fast so viel wert wie schnelle, sonst und für Computer nicht");
    for (int st = 0; st < 4; st++) {
        auto weg = [&](int pause, bool computer) {
            Welt x = neu({0, -1, -1, -1}, Stufe(st));
            const int g = Pruefer::liegt(x);
            x.boss.leben = x.boss.maxLeben = 100000, x.sp[0].computer = computer;
            for (int t = 0; t < 1200; t++) {
                x.sp[0].pos = x.ge[size_t(g)].pos + V2{4, 0}, x.boss.z = BZ::Wanken, x.boss.t = 0, x.boss.lohn = true;
                if (t % pause == 0) Pruefer::haut(x, g, 3, 0, Ha::Nah);
                ruhig(x, 1);
            }
            return 100000 - x.boss.leben;
        };
        const int schnell = weg(24, false), langsam = weg(60, false), pc = weg(60, true);
        printf("  Stufe %d: schnell %d, langsam %d, Computer langsam %d\n", st, schnell, langsam, pc);
        PRUEFE(schnell >= langsam);
        PRUEFE(st < 2 ? langsam * 10 > schnell * 6 && langsam > pc : langsam == pc);
    }
    puts("Wer dreimal knapp vor einem Gegner ins Leere haut, hört „Noch näher heran!“, wer trifft oder weit weg steht, nicht");
    for (const float weit : {3.6f, 1.6f, 9.f}) {
        Welt x = neu({0, -1, -1, -1});
        const auto plan = LevelPlan::lade(lies("data/level-2-2.json"), "level-2-2.json");
        x.starteLevel(w, plan, Stufe::Mittel, {0, -1, -1, -1}, 7);
        x.kampf = 0, x.wellenPause = 1 << 28;
        for (auto& g : x.ge) g.lebt = false;
        const V2 da = x.sp[0].pos;
        const int g = setze(x, Art::Krieger, da + V2{weit, 0});
        x.ge[g].leben = 900;
        int wink = 0;
        for (int t = 0; t < 240; t++) {
            for (int k = 0; k < MAX_GEGNER; k++)
                if (k != g) x.ge[k].lebt = false;
            x.ge[g].pos = da + V2{weit, 0}, x.ge[g].z = GZ::Betaeubt, x.ge[g].dauer = 999, x.ge[g].t = 0;
            x.sp[0].pos = da, x.sp[0].blick = {1, 0};
            wink += lauf(x, 1, [&](int, auto& e) { e[0].angriff = t % 30 < 3; })[EA::WinkNein];
        }
        PRUEFE(weit == 3.6f ? wink >= 1 && wink <= 3 : wink == 0);
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
