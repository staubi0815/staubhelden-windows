// 4-5 „Ponyjagd": Möhren, Hürden, rote Bahn, Draufhauen, vier Runden bis zum Ausgang, Computerspieler.
// Aufruf: test_ponyjagd [Runden]. Gibt Dauer, Rumpler und Plumpser je Stufe und Spielerzahl aus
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
using E4 = std::array<Eingabe, 4>;
static const E4 NIX{};
static Welt neu(int n, Stufe st, uint32_t saat = 5, bool nur = true) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    if (nur)
        x.nurSpielen(1);
    else
        x.kampfZahl = 1;
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) {
        if (!nur)
            for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = {plan.kampf[1].f.a.x + 5, 1 + float(i)};
        x.tick(NIX);
    }
    return x;
}
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static void los(Welt& x) {  // bis die Ponys losreiten
    for (int t = 0; t < 400 && x.jagd.z != 1; t++) x.tick(NIX);
    x.jagd.dinge.clear(), x.jagd.naechst = 1e6f;  // freie Bahn, jede Prüfung legt hin, was sie braucht
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 2;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-4-5.json"), "4-5");
    PRUEFE(plan.kampf[1].spiel == SA::Ponyjagd, "Leveldatei");
    for (int n = 1; n <= 4; n++) {
        Welt x = neu(n, Stufe::Mittel);
        PRUEFE(x.pjLaeuft() && x.spiel.runde == 1, "startet nicht");
        for (int t = 0; t < 400 && x.jagd.z != 1; t++) x.tick(NIX);
        PRUEFE(x.jagd.z == 1 && !x.jagd.dinge.empty() && x.jagd.fern > PJ_FERN - 1, "reitet nicht los: z %d, fern %.1f", x.jagd.z, double(x.jagd.fern));
        for (int i = 0; i < n; i++)
            for (int k = i + 1; k < n; k++) PRUEFE(std::fabs(x.jagd.r[size_t(i)].z - x.jagd.r[size_t(k)].z) > .9f, "%d und %d reiten ineinander", i, k);
    }
    for (int was = 0; was < 4; was++) {  // 0 freie Bahn, 1 Möhren, 2 Hürde ohne Sprung, 3 Hürde mit Sprung
        Welt x = neu(1, Stufe::Mittel);
        los(x);
        auto& s = x.jagd;
        for (int k = 0; k < 3 && was == 1; k++) s.dinge.push_back({0, {s.fahrt + 6 + float(k), s.r[0].z}});
        if (was > 1) s.dinge.push_back({1, {s.fahrt + 8, s.r[0].z}});
        int moehren = 0, rums = 0, drueber = 0;
        for (int t = 0; t < 2 * TAKT; t++) {
            E4 e{};
            e[0].hoch = was == 3 && !s.dinge.empty() && s.dinge[0].pos.x - s.fahrt < 3.2f && s.r[0].hops < 0 && !drueber;
            x.tick(e), moehren += war(x, EA::PjMoehre), rums += war(x, EA::PjRumpelt);
            for (auto& q : x.ereignisse) drueber += q.art == EA::PjLandet && q.nach.x > .5f;
        }
        static float frei = 0;
        if (!was) frei = s.fern;
        PRUEFE(moehren == 3 * (was == 1) && rums == (was == 2) && drueber == (was == 3), "Fall %d: %d Möhren, %d Rumpler, %d drüber", was, moehren, rums, drueber);
        PRUEFE(was == 1 ? s.fern < frei - .5f : was == 2 ? s.fern > frei + .8f : std::fabs(s.fern - frei) < .05f, "Fall %d: Abstand %.1f, auf freier Bahn %.1f", was, double(s.fern), double(frei));
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Hardcore})  // B: Das Pony springt sofort, nie erst später von selbst
        for (float frueh : {.1f, .3f, .5f, .7f, .78f}) {
            Welt x = neu(1, st);
            los(x);
            auto& s = x.jagd;
            for (int t = 0; t < 90; t++) x.tick(NIX);
            const float vorn = pjVersatz(0);
            s.dinge = {{1, {s.fahrt + vorn + 1.2f * s.tempo, s.r[0].z}}};
            int hoch = 0, rums = 0, drueber = 0, gedrueckt = -1, spaet = 0;
            for (int t = 0; t < 130; t++) {
                E4 e{};
                e[0].hoch = !hoch && !s.dinge.empty() && s.dinge[0].pos.x - s.fahrt - vorn < frueh * s.tempo;
                if (e[0].hoch && gedrueckt < 0) gedrueckt = t;
                x.tick(e);
                if (war(x, EA::PjHuepft)) spaet = t - gedrueckt;
                hoch += war(x, EA::PjHuepft), rums += war(x, EA::PjRumpelt);
                for (auto& q : x.ereignisse) drueber += q.art == EA::PjLandet && q.nach.x > .5f;
            }
            const bool reicht = frueh < .55f;
            PRUEFE(hoch == 1 && spaet == 0 && rums == !reicht && drueber == reicht, "Stufe %d, B %.2f s vorher: gesprungen %d nach %d Takten, gerumpelt %d, drüber %d", int(st), double(frueh), hoch, spaet, rums, drueber);
        }
    for (bool ganz : {false, true}) {  // Eine ganze Reihe gibt Vollgalopp: Dann kracht das Pony durch die Hürde. Fehlt eine Möhre, rumpelt es
        Welt x = neu(1, Stufe::Mittel);
        los(x);
        auto& s = x.jagd;
        for (int t = 0; t < 90; t++) x.tick(NIX);
        const float vorn = s.fahrt + pjVersatz(0);
        for (int k = 0; k < PJ_REIHE; k++)
            if (ganz || k != 2) s.dinge.push_back({.art = 0, .pos = {vorn + 4 + float(k) * 1.2f, s.r[0].z}, .reihe = 7});
        s.dinge.push_back({1, {vorn + 14, s.r[0].z}});
        int voll = 0, durch = 0, rums = 0;
        float schnell = 0;
        for (int t = 0; t < 2 * TAKT; t++) x.tick(NIX), voll += war(x, EA::PjVoll), durch += war(x, EA::PjDurch), rums += war(x, EA::PjRumpelt), schnell = std::max(schnell, s.tempo);
        PRUEFE(voll == ganz && durch == ganz && rums == !ganz && (schnell > 9.5f) == ganz, "ganze Reihe %d: Vollgalopp %d, hindurch %d, gerumpelt %d, Tempo %.1f", ganz, voll, durch, rums, double(schnell));
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {  // Schanze: Das Pony fliegt von selbst, ruckt nicht und bekommt alle fünf Möhren
        Welt x = neu(1, st);
        x.pjTest(3);
        for (int t = 0; t < 400 && x.jagd.z != 1; t++) x.tick(NIX);
        auto& s = x.jagd;
        int flug = 0, moehren = 0, lang = 0;
        float ruck = 0, vor = 0, hoch = 0;
        for (int t = 0; t < 30 * TAKT && lang < 120; t++) {
            s.wurfIn = 999, s.fern = 9;
            for (auto& q : s.dinge)
                if (q.art == 3 && q.pos.x > s.fahrt - 1) {
                    s.r[0].z = std::clamp(q.pos.z, s.r[0].z - .1f, s.r[0].z + .1f);
                    break;
                }
            x.tick(NIX), flug += war(x, EA::PjSchanze);
            if (flug) lang++, moehren += war(x, EA::PjMoehre);
            ruck = std::max(ruck, std::fabs(s.r[0].hoch() - vor)), vor = s.r[0].hoch(), hoch = std::max(hoch, vor);
            if (flug && s.r[0].hops < 0 && lang > 5) break;
        }
        PRUEFE(flug == 1 && moehren >= 5 && hoch > 2.5f && lang > 50 && ruck < .36f, "Stufe %d, Schanze: %d Flüge, %d Möhren, %.1f m hoch, %d Takte, Ruck %.2f", int(st), flug, moehren, double(hoch), lang, double(ruck));
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})
        for (float frueh : {.12f, .25f, .38f}) {  // Fass: A schlägt es zurück, es trifft den Ritter und alle kommen näher
            Welt x = neu(1, st);
            los(x);
            auto& s = x.jagd;
            for (int t = 0; t < 60; t++) x.tick(NIX);
            s.fern = 9;
            s.dinge = {{2, {s.fahrt + pjVersatz(0) + 9, s.r[0].z}, -2.4f}};
            int haut = 0, bumm = 0, plumps = 0;
            for (int t = 0; t < 3 * TAKT; t++) {
                E4 e{};
                e[0].angriff = !s.dinge.empty() && s.dinge[0].pos.x - s.fahrt - pjVersatz(0) < frueh * (s.tempo + 2.4f) + .5f;
                x.tick(e), haut += war(x, EA::PjZurueck), bumm += war(x, EA::PjBumm), plumps += war(x, EA::PjPlumps);
            }
            PRUEFE(haut == 1 && bumm == 1 && !plumps && s.fern < 9 - 2, "Stufe %d, A %.2f s vorher: %d zurück, %d getroffen, %d Plumpser, Abstand %.1f", int(st), double(frueh), haut, bumm, plumps, double(s.fern));
        }
    for (int zweit : {0, 8, 16, 26}) {  // Doppelsprung wie zu Fuß: zu früh gesprungen, in der Luft noch einmal
        Welt x = neu(1, Stufe::Mittel);
        los(x);
        auto& s = x.jagd;
        for (int t = 0; t < 90; t++) x.tick(NIX);
        s.dinge = {{1, {s.fahrt + pjVersatz(0) + .68f * s.tempo, s.r[0].z}}};
        int hoch = 0, rums = 0;
        float ruck = 0, vor = 0;
        for (int t = 0; t < 80; t++) {
            E4 e{};
            e[0].hoch = t == 0 || (zweit && t == zweit);
            x.tick(e), hoch += war(x, EA::PjHuepft), rums += war(x, EA::PjRumpelt);
            ruck = std::max(ruck, std::fabs(s.r[0].hoch() - vor)), vor = s.r[0].hoch();
        }
        PRUEFE(rums == !zweit && hoch == 1 + (zweit > 0) && ruck < .35f, "zweiter Druck nach %d: gesprungen %d, gerumpelt %d, Ruck %.2f", zweit, hoch, rums, double(ruck));
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})
        for (bool weicht : {false, true}) {  // Fass: Erst wird die Bahn rot, wer sie verlässt, dem passiert nichts. Zeit zum Ausweichen bleibt auch dem, der spät schaut
            Welt x = neu(1, st);
            x.pjTest(3);
            los(x);
            int plumps = 0, seit = -1;
            float seite = 0;
            for (int t = 0; t < 20 * TAKT && (seit < 0 || t < seit + 4 * TAKT); t++) {
                x.jagd.fern = std::max(x.jagd.fern, 8.f);
                if (seit < 0 && war(x, EA::PjZielt)) seit = t, seite = x.jagd.spur > (PJ_OBEN + PJ_UNTEN) / 2 ? -1.f : 1.f;
                E4 e{};
                if (weicht && seit >= 0 && t > seit + 30 && std::fabs(x.jagd.r[0].z - x.jagd.spur) < PJ_SPUR + .4f) e[0].weg = {0, seite};
                x.tick(e), plumps += war(x, EA::PjPlumps);
                if (plumps) break;
            }
            PRUEFE(seit >= 0 && plumps == !weicht, "Stufe %d, weicht aus %d: rote Bahn nach %d, %d Plumpser", int(st), weicht, seit, plumps);
        }
    for (int n : {1, 4}) {  // A: von weitem ohne Folgen, nah trifft jeder Hieb. Dann fliegt ein Stück Rüstung und er reißt aus
        Welt x = neu(n, Stufe::Mittel);
        los(x);
        auto& s = x.jagd;
        int weit = 0;
        for (int t = 0; t < 2 * TAKT; t++) {
            E4 e{};
            e[0].angriff = t % 10 < 4;
            x.tick(e), weit += war(x, EA::PjTrifft);
        }
        PRUEFE(!weit && s.fern > 5, "trifft von weitem %d-mal", weit);
        const float vorher = s.fern;
        s.fern = 0, s.ritter = s.hin = s.r[0].z;
        int treffer = 0, kracht = 0, hiebe = 0;
        const int soll = x.pjSoll();
        for (int t = 0; t < 20 * TAKT && !kracht; t++) {
            E4 e{};
            e[0].angriff = t % 26 < 4, e[0].weg = {1, std::clamp(s.ritter - s.r[0].z, -1.f, 1.f)};
            x.tick(e), treffer += war(x, EA::PjTrifft), kracht += war(x, EA::PjKracht), hiebe += war(x, EA::PjHieb);
        }
        PRUEFE(kracht == 1 && treffer == soll && hiebe <= soll + 2 && x.spiel.runde == 2 && s.z == 2, "%d Helden: %d Hiebe, %d von %d Treffern, Runde %d", n, hiebe, treffer, soll, x.spiel.runde);
        for (int t = 0; t < 2 * TAKT; t++) x.tick(NIX);
        PRUEFE(s.fern > PJ_FERN - 2.5f && vorher > 0, "reißt nicht aus: %.1f", double(s.fern));
    }
    {  // Wer nur zuschaut, verliert nichts. Und wer nur A hämmert, braucht viel länger als einer, der Möhren holt
        Welt x = neu(1, Stufe::Mittel);
        const int voll = x.sp[0].leben;
        int kracht = 0;
        for (int t = 0; t < 90 * TAKT; t++) x.tick(NIX), kracht += war(x, EA::PjKracht);
        PRUEFE(x.pjLaeuft() && !kracht && x.sp[0].leben == voll, "ohne Tasten: %d-mal gekracht, %d Herzen", kracht, x.sp[0].leben);
    }
    for (Stufe st : {Stufe::Mittel, Stufe::Schwer}) {
        int dauer[2]{};
        for (int gut : {0, 1})
            for (uint32_t saat : {3u, 4u, 5u}) {
                Welt x = neu(1, st, saat);
                for (int t = 0; t < 400 * TAKT && !x.gewonnen && x.pjLaeuft(); t++) {
                    E4 e{};
                    if (gut) e[0] = computerspieler(x, 0, .7f);
                    else e[0].angriff = t % 12 < 5;
                    x.tick(e), dauer[gut]++;
                }
            }
        PRUEFE(dauer[0] > dauer[1] * 3 / 2, "Stufe %d: nur hämmern %d s, mitspielen %d s", int(st), dauer[0] / 180, dauer[1] / 180);
    }
    puts("Ponyjagd: Sekunden / Rumpler / Plumpser bei 1-4 Spielern");
    for (float k : {.4f, .7f})
        for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
            printf("  Können %.1f Stufe %d:", double(k), int(st));
            for (int n = 1; n <= 4; n++) {
                int s = 0, rums = 0, plumps = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = neu(n, st, uint32_t(r * 13 + n));
                    for (auto& q : x.sp) q.computer = q.aktiv;
                    int t = 0;
                    for (; t < 600 * TAKT && !x.gewonnen; t++) {
                        E4 e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), rums += war(x, EA::PjRumpelt), plumps += war(x, EA::PjPlumps);
                        if (x.jagd.z == 4 && x.jagd.t == 1) PRUEFE(std::fabs(std::remainder(x.jagd.kulisse(), PJ_BAHN)) < .05f, "hält neben der Kulisse: %.2f", double(x.jagd.kulisse()));
                    }
                    PRUEFE(x.gewonnen, "Stufe %d mit %d nicht geschafft: Runde %d", int(st), n, x.spiel.runde);
                    s += t;
                }
                printf("  %3d/%.1f/%.1f", s / runden / TAKT, double(rums) / runden, double(plumps) / runden);
                if (k > .5f && st == Stufe::Mittel) PRUEFE(s / runden / TAKT >= 40 && s / runden / TAKT <= 110, "mit %d auf Mittel: %d s", n, s / runden / TAKT);
            }
            puts("");
        }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
