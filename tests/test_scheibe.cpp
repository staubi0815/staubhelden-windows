// „Die Drehscheibe": Aufbau, der Boden trägt, Lichter und Balken, Fässer, Frist, Runden, Computerspieler.
// Aufruf: test_scheibe [Runden]. Gibt die Dauer je Stufe und Spielerzahl aus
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
static const std::array<Eingabe, 4> NIX{};
static Welt neu(int n, Stufe st, uint32_t saat = 5) {
    Welt x;
    const std::array<int, 4> alle{0, 1, 2, 3};
    std::array<int, 4> h{-1, -1, -1, -1};
    std::copy_n(alle.begin(), n, h.begin());
    x.starteLevel(werte, plan, st, h, saat);
    x.nurSpielen(0);
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static bool war(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static void hin(Welt& x, int i, V2 p) { x.sp[i].pos = p, x.sp[i].schub = {}; }
static void ohneFass(Welt& x) {
    x.scheibe.kommt = 100000;
    for (auto& f : x.scheibe.fass) f.z = 0;
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 4;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-S-1.json"), "S-1");
    PRUEFE(plan.rund && plan.kampf.size() == 1 && plan.kampf[0].spiel == SA::Scheibe, "Leveldatei");
    for (int n = 1; n <= 4; n++) {  // Aufbau
        Welt x = neu(n, Stufe::Mittel);
        PRUEFE(x.kampf == 0 && x.spiel.art == SA::Scheibe && x.spiel.runde == 1, "startet nicht: %d", x.kampf);
        PRUEFE(x.scheibe.lichter == n, "%d Lichter bei %d Spielern", x.scheibe.lichter, n);
        PRUEFE(std::none_of(x.ge.begin(), x.ge.end(), [](auto& g) { return g.lebt; }), "hier kämpft keiner");
        for (int saat = 0; saat < 40; saat++) {
            x = neu(n, Stufe::Mittel, uint32_t(saat));
            for (int k = 0; k < n; k++) {
                PRUEFE(laenge(x.scheibe.licht[size_t(k)] - x.feldMitte()) < DS_RADIUS - DS_LICHT + .3f, "Licht außerhalb");
                for (int q = 0; q < k; q++)
                    PRUEFE(laenge(x.scheibe.licht[size_t(k)] - x.scheibe.licht[size_t(q)]) > 1.9f, "Lichter übereinander");
            }
        }
    }
    {  // Wer steht, fährt im Kreis mit; wer springt, bleibt, wo er ist
        Welt x = neu(1, Stufe::Mittel);
        ohneFass(x);
        for (int t = 0; t < 200; t++) x.tick(NIX);
        hin(x, 0, x.feldMitte() + V2{7, 0});
        const V2 a = x.sp[0].pos;
        for (int t = 0; t < 60; t++) x.tick(NIX);
        const float weg = laenge(x.sp[0].pos - a), r = laenge(x.sp[0].pos - x.feldMitte());
        PRUEFE(weg > 1.2f && weg < 2.6f, "der Boden trägt %.2f m in einer Sekunde", weg);
        PRUEFE(std::fabs(r - 7) < .15f, "bleibt auf dem Kreis: %.2f", r);
        std::array<Eingabe, 4> e{};
        e[0].hoch = true;
        x.tick(e);
        for (int t = 0; t < 4; t++) x.tick(NIX);
        const V2 b = x.sp[0].pos;
        for (int t = 0; t < 8; t++) x.tick(NIX);
        PRUEFE(x.sp[0].z == SZ::Luft && laenge(x.sp[0].pos - b) < .02f, "in der Luft trägt der Boden nicht: %.3f", laenge(x.sp[0].pos - b));
    }
    {  // Niemand kommt vom Rand herunter, auch nicht rennend
        Welt x = neu(4, Stufe::Hardcore);
        std::array<Eingabe, 4> e{};
        float weit = 0;
        for (int t = 0; t < 1500; t++) {
            for (int i = 0; i < 4; i++) {
                const float w = t * .004f + i * 1.57f;
                e[size_t(i)].weg = {std::sin(w), std::cos(w)}, e[size_t(i)].renn = t % 90 == i * 7, e[size_t(i)].hoch = t % 70 == i * 9;
            }
            x.tick(e);
            for (auto& p : x.sp) weit = std::max(weit, laenge(p.pos - x.feldMitte()));
        }
        PRUEFE(weit < DS_RADIUS, "bis %.2f hinaus", weit);
    }
    {  // Der Balken: zwei von zwei füllen, einer allein nur ein Viertel so schnell
        float voll[2];
        for (int k = 0; k < 2; k++) {
            Welt x = neu(2, Stufe::Mittel);
            ohneFass(x);
            for (int t = 0; t < 40; t++) {
                hin(x, 0, x.scheibe.licht[0]);
                hin(x, 1, k ? x.scheibe.licht[1] : x.scheibe.licht[0] + V2{x.scheibe.licht[0].x > 0 ? -.8f : .8f, 0});
                x.tick(NIX);
            }
            voll[k] = x.scheibe.voll;
        }
        PRUEFE(voll[0] > .01f && voll[1] > voll[0] * 3.5f && voll[1] < voll[0] * 4.5f, "allein %.3f, zusammen %.3f", voll[0], voll[1]);
    }
    {  // Drei Runden mit 2, 3 und 3 Tönen, in Runde 2 gegeneinander, in Runde 3 mit Wechsel
        Welt x = neu(3, Stufe::Mittel);
        int toene = 0, wechsel = 0, runde = 1;
        bool gegen = false, fertig = false;
        for (int t = 0; t < 200 * TAKT && !x.gewonnen; t++) {
            if (x.spiel.runde < 3 || t % 3) ohneFass(x);
            if (!x.scheibe.fertig && !(x.spiel.runde == 3 && x.scheibe.ton == 2 && wechsel < 2))
                for (int i = 0; i < 3; i++) hin(x, i, x.scheibe.licht[size_t(i)]);
            x.tick(NIX);
            toene += war(x, EA::DsTon), wechsel += war(x, EA::DsWechsel), fertig |= war(x, EA::DsFertig);
            runde = std::max(runde, x.spiel.runde);
            if (x.spiel.runde == 2 && x.scheibe.v[0] * x.scheibe.v[1] < -.01f) gegen = true;
            if (x.spiel.runde == 1) PRUEFE(x.scheibe.v[0] * x.scheibe.v[1] >= 0, "Runde 1 dreht sich gegeneinander");
        }
        PRUEFE(toene == 10 && runde == 3 && gegen && wechsel >= 2 && fertig && x.gewonnen,
               "Töne %d, Runde %d, gegeneinander %d, Wechsel %d, fertig %d, gewonnen %d", toene, runde, gegen, wechsel, fertig, x.gewonnen);
    }
    for (int k = 0; k < 4; k++) {  // Fass: trifft, wird übersprungen, zerhauen, geblockt
        Welt x = neu(1, Stufe::Mittel);
        ohneFass(x);
        for (int t = 0; t < 30; t++) x.tick(NIX);
        const V2 m = x.feldMitte();
        hin(x, 0, m + V2{0, 1});
        x.sp[0].blick = {-1, 0}, x.sp[0].schutz = 0;
        x.scheibe.voll = .5f;
        const int leben = x.sp[0].leben;
        auto& f = x.scheibe.fass[0];
        f = Rollfass{}, f.z = 2, f.pos = m + V2{-5, 1}, f.r = {1, 0};
        bool bums = false, krach = false;
        for (int t = 0; t < 120; t++) {
            std::array<Eingabe, 4> e{};
            const float ab = x.sp[0].pos.x - f.pos.x;
            if (k == 1) e[0].hoch = f.z == 2 && ab < 1.9f && ab > -1;
            if (k == 2) x.sp[0].blick = {-1, 0}, e[0].angriff = f.z == 2 && ab < 2.4f && ab > 0;
            if (k == 3) x.sp[0].blick = {-1, 0}, e[0].abwehr = f.z == 2;
            if (!bums) x.sp[0].pos.z = f.pos.z;
            x.tick(e);
            bums |= war(x, EA::DsBums), krach |= war(x, EA::DsKrach);
        }
        PRUEFE(bums == (k == 0) && krach == (k > 1), "Fass Fall %d: Treffer %d, zerbrochen %d", k, bums, krach);
        PRUEFE(x.sp[0].leben == leben, "ein Fass tut nicht weh");
        PRUEFE(k != 0 || x.scheibe.voll < .4f, "der Treffer kostet Schwung: %.2f", x.scheibe.voll);
    }
    puts("Spielraum beim Sprung über ein Fass in Takten, angetippt / gehalten:");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
        int gut[2] = {};
        for (int lang : {0, 1})
            for (int ab = 0; ab < 70; ab++) {
                Welt x = neu(1, st);
                ohneFass(x);
                const V2 m = x.feldMitte();
                hin(x, 0, m);
                x.sp[0].schutz = 0;
                auto& f = x.scheibe.fass[0];
                f = Rollfass{}, f.z = 2, f.pos = m + V2{-5, 0}, f.r = {1, 0};
                bool bums = false;
                for (int t = 0; t < 130 && f.z; t++) {
                    std::array<Eingabe, 4> e{};
                    e[0].hoch = t >= ab && t < ab + (lang ? 40 : 4);
                    x.tick(e);
                    bums |= war(x, EA::DsBums);
                }
                gut[lang] += !bums;
            }
        printf("  Stufe %d: %d / %d\n", int(st), gut[0], gut[1]);
        PRUEFE(gut[0] >= (st == Stufe::Hardcore ? 4 : 6) && gut[1] >= 10, "Stufe %d: Sprung zu knapp, %d / %d Takte", int(st), gut[0], gut[1]);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Hardcore}) {  // Frist: die Runde beginnt neu, sonst nichts
        Welt x = neu(2, st);
        const int z = x.dsZeit();
        PRUEFE((z == 0) == (st == Stufe::Leicht), "Frist %d", z);
        int noch = 0;
        for (int t = 0; t < 60 * TAKT; t++) {
            ohneFass(x);
            for (int i = 0; i < 2; i++) hin(x, i, x.feldMitte() - x.scheibe.licht[0] * .1f + V2{0, 0});
            for (auto& l : x.scheibe.licht) l = x.feldMitte() + V2{6, 0};
            for (auto& p : x.sp) p.regt = x.takt;  // sie spielen mit, nur zu langsam
            x.tick(NIX);
            noch += war(x, EA::DsNochmal);
        }
        PRUEFE(noch == (st == Stufe::Leicht ? 0 : 1), "Stufe %d: %d mal neu", int(st), noch);
        PRUEFE(!x.gewonnen && x.kampf == 0 && x.spiel.runde == 1, "läuft weiter");
        PRUEFE(st == Stufe::Leicht || x.dsZeit() > z, "beim zweiten Mal mehr Zeit");
    }
    // Computerspieler
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
        printf("Stufe %d, Sekunden / Neustarts / Treffer bei 1-4 Spielern:", int(st));
        for (int n = 1; n <= 4; n++) {
            int s = 0, nochmal = 0, bums = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(n, st, uint32_t(r * 13 + n));
                for (auto& q : x.sp) q.computer = q.aktiv;
                int t = 0;
                for (; t < 600 * TAKT && !x.gewonnen; t++) {
                    std::array<Eingabe, 4> e;
                    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .7f);
                    x.tick(e);
                    nochmal += war(x, EA::DsNochmal), bums += war(x, EA::DsBums);
                }
                PRUEFE(x.gewonnen, "Stufe %d mit %d nicht geschafft: Runde %d, Ton %d", int(st), n, x.spiel.runde, x.scheibe.ton);
                s += t;
            }
            printf("  %3d/%.1f/%.1f", s / runden / TAKT, double(nochmal) / runden, double(bums) / runden);
        }
        puts("");
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
