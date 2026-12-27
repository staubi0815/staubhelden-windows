// 4-4: „Suppe kochen" und „Teller fangen". Aufbau, Regeln, Fristen, Computerspieler.
// Aufruf: test_kueche [Runden] [nur Spiel 1-2]. Gibt Dauer, Neustarts und eine Eigenheit je Stufe und Spielerzahl aus
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static Werte werte;
static LevelPlan plan;
static int platz = 1;
static const std::array<Eingabe, 4> NIX{};
static void lade(const char* n) { plan = LevelPlan::lade(lies(std::string("data/level-") + n + ".json"), n); }
static Welt neu(int n, Stufe st, uint32_t saat = 5) {
    Welt x;
    const std::array<int, 4> alle{0, 1, 2, 3};
    std::array<int, 4> h{-1, -1, -1, -1};
    std::copy_n(alle.begin(), n, h.begin());
    x.starteLevel(werte, plan, st, h, saat);
    x.nurSpielen(platz);
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static void hin(Welt& x, int i, V2 o) { x.sp[i].pos = x.feldMitte() + o, x.sp[i].schub = {}; }
static void messen(const char* name, EA nochmal, EA eigen, int runden, int von, int bis) {
    printf("%s: Sekunden / Neustarts / Eigenes bei 1-4 Spielern\n", name);
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
        printf("  Stufe %d:", int(st));
        for (int n = 1; n <= 4; n++) {
            int s = 0, noch = 0, eig = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(n, st, uint32_t(r * 13 + n));
                for (auto& q : x.sp) q.computer = q.aktiv;
                int t = 0;
                for (; t < 900 * TAKT && !x.gewonnen; t++) {
                    std::array<Eingabe, 4> e;
                    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .7f);
                    x.tick(e);
                    noch += war(x, nochmal), eig += war(x, eigen);
                }
                PRUEFE(x.gewonnen, "%s, Stufe %d mit %d nicht geschafft: Runde %d", name, int(st), n, x.spiel.runde);
                s += t;
            }
            printf("  %3d/%.1f/%.1f", s / runden / TAKT, double(noch) / runden, double(eig) / runden);
            if (st == Stufe::Mittel) PRUEFE(s / runden / TAKT >= von && s / runden / TAKT <= bis, "%s mit %d auf Mittel: %d s", name, n, s / runden / TAKT);
        }
        puts("");
    }
}
static void tippe(Welt& x, int i, bool a, bool y) {  // einmal kurz drücken
    std::array<Eingabe, 4> e{};
    e[size_t(i)].angriff = a, e[size_t(i)].sprung = y;
    for (int t = 0; t < 2; t++) x.tick(e);
}
static void warte(Welt& x, int t) {
    while (t-- > 0) x.tick(NIX);
}
static void suppe() {
    platz = 1;
    PRUEFE(plan.kampf[1].spiel == SA::Suppe && plan.tischAb > plan.kampf[1].f.b.x, "Leveldatei");
    for (int n = 1; n <= 4; n++) {
        Welt x = neu(n, Stufe::Mittel);
        PRUEFE(x.suLaeuft() && x.spiel.runde == 1 && int(x.suppe.soll.size()) == 4 + (n - 1) * 3 / 2, "startet nicht: %zu", x.suppe.soll.size());
        for (int i = 0; i < n; i++) PRUEFE(laenge(x.sp[size_t(i)].pos - x.feldMitte()) > SU_KESSEL + .4f, "steht im Kessel");
    }
    {  // Nehmen, werfen, richtig und falsch
        Welt x = neu(1, Stufe::Leicht);
        const int gut = x.suppe.soll[0];
        int falsch = 0;
        while (x.suFehlt(falsch)) falsch++;
        x.sp[0].pos = x.suRegal(gut) + V2{x.suRegal(gut).x < x.feldMitte().x ? 1.4f : -1.4f, 0};
        warte(x, 2);
        PRUEFE(x.suRegalBei(0) == gut, "am falschen Regal: %d statt %d", x.suRegalBei(0), gut);
        tippe(x, 0, false, true);
        PRUEFE(x.suppe.traegt[0] == gut, "nicht genommen");
        warte(x, 12), hin(x, 0, {0, 3});
        tippe(x, 0, true, false), warte(x, 60);
        PRUEFE(x.suppe.traegt[0] < 0 && x.suppe.drin[0] == 1 && x.suppe.zutat.empty(), "nicht im Kessel");
        x.suppe.traegt[0] = falsch, x.suppe.seit[0] = 20;
        tippe(x, 0, true, false), warte(x, 90);
        PRUEFE(x.suppe.zutat.size() == 1 && x.suppe.zutat[0].z == 0 && x.suppe.zutat[0].art == falsch, "Falsches nicht ausgespuckt");
        PRUEFE(std::count(x.suppe.drin.begin(), x.suppe.drin.end(), 1) == 1, "Falsches zählt");
        warte(x, 15 * TAKT);
        PRUEFE(x.suppe.zutat.empty(), "räumt sich nicht weg");
    }
    {  // Zuwerfen und Kürbis
        Welt x = neu(2, Stufe::Leicht);
        hin(x, 0, {-6, 5}), hin(x, 1, {1, 5});
        x.sp[0].blick = {1, 0}, x.suppe.traegt[0] = 0, x.suppe.seit[0] = 20;
        tippe(x, 0, true, false), warte(x, 60);
        PRUEFE(x.suppe.traegt[1] == 0 && x.suppe.traegt[0] < 0, "nicht gefangen");
        x.suppe.traegt = {5, -1, -1, -1};
        const float allein = x.suTempo(0);
        x.sp[1].pos = x.sp[0].pos + V2{1.2f, 0};
        PRUEFE(allein < .6f && x.suTempo(0) > .8f, "Kürbis: %.2f, zu zweit %.2f", allein, x.suTempo(0));
    }
    {  // Überkochen, Rühren, Maus
        Welt x = neu(2, Stufe::Mittel);
        x.spiel.runde = 2, x.suppe.drin[0] = 1, x.suppe.kocht = .999f, x.suppe.mausKommt = 1 << 20;
        hin(x, 0, {0, 3}), hin(x, 1, {8, 5});
        warte(x, 5);
        PRUEFE(x.suppe.drin[0] == 0 && x.suppe.zutat.size() == 1, "kocht nicht über");
        x.suppe.zutat.clear(), x.suppe.drin[0] = 1, x.suppe.kocht = .6f, hin(x, 0, {0, 3});
        warte(x, 20), hin(x, 0, {0, 3}), x.sp[0].blick = {0, -1};
        tippe(x, 0, true, false), warte(x, 10);
        PRUEFE(x.suppe.kocht < .4f, "Rühren hilft nicht: %.2f", x.suppe.kocht);
        x.suppe.mausKommt = 1, hin(x, 0, {-9, 0}), hin(x, 1, {9, 0});
        int hat = 0, fort = 0;
        for (int t = 0; t < 12 * TAKT && !fort; t++) x.tick(NIX), hat += war(x, EA::SuMausHat), fort += war(x, EA::SuMausFort);
        PRUEFE(hat == 1 && fort == 1 && x.suppe.drin[0] == 0, "Maus: hat %d, fort %d", hat, fort);
        x.suppe.drin[0] = 1, x.suppe.mausKommt = 1;
        for (int t = 0; t < 12 * TAKT && x.suppe.maus[0].hat < 0; t++) x.tick(NIX);
        x.sp[0].pos = x.feldMitte() + x.suppe.maus[0].o + V2{.8f, 0};
        tippe(x, 0, true, false), warte(x, 80);
        PRUEFE(x.suppe.drin[0] == 1 && x.suppe.maus[0].hat < 0, "Beute nicht gerettet");
    }
    {  // Nichts kommt in den Kessel: ab Mittel noch einmal mit weniger, auf Leicht nie
        for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {
            Welt x = neu(1, st);
            int noch = 0;
            for (int t = 0; t < 90 * TAKT; t++) x.sp[0].regt = x.takt, x.tick(NIX), noch += war(x, EA::SuNochmal);  // er drückt etwas, es klappt nur nicht
            PRUEFE(st == Stufe::Leicht ? !noch : noch >= 1 && x.suppe.soll.size() <= 3, "Stufe %d: %d-mal von vorn, %zu Zutaten", int(st), noch, x.suppe.soll.size());
        }
    }
}
static TeWurf wurf(int art, V2 o, float r = 1.3f) {
    TeWurf q;
    q.art = art, q.nach = o, q.r = r, q.dauer = 20;
    return q;
}
static void teller() {
    platz = 3;
    PRUEFE(plan.kampf[3].spiel == SA::Teller && plan.aufTisch(plan.kampf[3].f.a.x) && plan.aufTisch(plan.kampf[3].f.b.x), "Leveldatei");
    {  // Fangen, voll, stapeln
        Welt x = neu(1, Stufe::Leicht);
        PRUEFE(x.teLaeuft() && x.spiel.runde == 1, "startet nicht");
        x.teller.kommt = 1 << 20;
        hin(x, 0, {-6, 0});
        for (int k = 0; k < 4; k++) x.teller.wurf.push_back(wurf(0, {-6, 0})), warte(x, 24);
        PRUEFE(x.teller.traegt[0] == TE_VOLL && x.teller.scherben == 1, "trägt %d, Scherben %d", x.teller.traegt[0], x.teller.scherben);
        PRUEFE(x.suTempo(0) < .8f, "läuft mit Tellern zu schnell");
        hin(x, 0, {-1.6f, 2.6f}), warte(x, 60);
        PRUEFE(x.teller.traegt[0] == 0 && x.teller.hat == 3, "Stapel %d", x.teller.hat);
        x.teller.wurf.push_back(wurf(0, {7, -3})), warte(x, 24);
        PRUEFE(x.teller.hat == 3 && x.teller.scherben == 2, "daneben zählt");
        hin(x, 0, {-6, 0}), x.teller.traegt[0] = 2, x.teller.wurf.push_back(wurf(2, {-6, 0})), warte(x, 24);
        PRUEFE(x.teller.traegt[0] == 1 && x.teller.heiss[0] > 0, "Kartoffel ist kalt");
    }
    for (int taste = 0; taste < 3; taste++) {  // B, A und Y hüpfen
        Welt x = neu(1, Stufe::Leicht);
        std::array<Eingabe, 4> e{};
        (taste == 0 ? e[0].hoch : taste == 1 ? e[0].angriff : e[0].hilf) = true;
        float hoch = 0;
        for (int t = 0; t < 20; t++) x.tick(e), hoch = std::max(hoch, x.sp[0].y);
        PRUEFE(hoch > .4f, "Taste %d hüpft nicht: %.1f", taste, hoch);
    }
    {  // Riesenteller nur zu zweit, Torte nur alle
        Welt x = neu(3, Stufe::Mittel);
        x.teller.kommt = 1 << 20;
        hin(x, 0, {-6, 0}), hin(x, 1, {6, 3}), hin(x, 2, {6, -3});
        x.teller.wurf.push_back(wurf(1, {-6, 0}, 2)), warte(x, 24);
        PRUEFE(x.teller.hat == 0 && x.teller.scherben == 2, "Riesenteller allein gefangen");
        hin(x, 1, {-5, 0}), x.teller.wurf.push_back(wurf(1, {-6, 0}, 2)), warte(x, 24);
        PRUEFE(x.teller.hat == 3, "Riesenteller zu zweit: %d", x.teller.hat);
        x.spiel.runde = 3, x.teller.hat = x.teller.soll, warte(x, 2), x.teller.kommt = 1 << 20;
        x.teller.wurf.push_back(wurf(3, {-6, 0}, 2.5f)), warte(x, 24);
        PRUEFE(!x.teller.fertig, "Torte ohne den Dritten");
        hin(x, 0, {-6, 0}), hin(x, 1, {-5, 0}), hin(x, 2, {-6, 1}), x.teller.kommt = 1 << 20;
        x.teller.wurf.push_back(wurf(3, {-6, 0}, 2.5f)), warte(x, 24);
        PRUEFE(x.teller.fertig, "Torte zu dritt nicht gefangen");
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {  // keiner fängt
        Welt x = neu(2, st);
        for (int i = 0; i < 2; i++) hin(x, i, {-9.4f, 6});
        int noch = 0;
        for (int t = 0; t < 60 * TAKT; t++) x.tick(NIX), noch += war(x, EA::TeNochmal);
        PRUEFE(st == Stufe::Leicht ? !noch : noch >= 1, "Stufe %d: %d-mal von vorn", int(st), noch);
    }
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 2, nur = c > 2 ? atoi(v[2]) : 0;
    werte = Werte::lade(lies("data/werte.json"));
    lade("4-4");
    if (nur != 2) suppe(), messen("Suppe", EA::SuNochmal, EA::SuFalsch, runden, 40, 130);
    if (nur != 1) teller(), messen("Teller", EA::TeNochmal, EA::TeScherben, runden, 50, 130);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
