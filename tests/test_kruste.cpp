// 6-2 „Kalte Füße": Raster über der Lava, Eimerkette, Flächen umranden und die Computerspieler darin.
// Aufruf: test_kruste [Runden]. Gibt Dauer und Zwischenfälle je Stufe und Spielerzahl aus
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
static const char* const SN[STUFEN] = {"leicht", "mittel", "schwer", "hardcore"};
constexpr int EIMER = 1, FROST = 3;  // Kampfplätze
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt neu(int wo, int n, Stufe st, uint32_t saat = 5, bool freunde = false) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = freunde;
    x.nurSpielen(wo);
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static E4 taste(V2 weg, bool a = false, bool b = false, bool y = false) {
    E4 e{};
    e[0].weg = weg, e[0].angriff = a, e[0].hoch = b, e[0].sprung = y;
    return e;
}
static void geh(Welt& x, V2 wo) {  // Platz 1 läuft geradewegs dorthin
    for (int t = 0; t < 900 && laenge(wo - x.lavaO(0)) > .25f; t++) x.tick(taste(norm(wo - x.lavaO(0)) * std::min(1.f, laenge(wo - x.lavaO(0)))));
}
static void eimer() {
    {  // Aufheben, füllen, zu schwer zum Springen, in den Aschehaufen werfen, dahinter gießen
        Welt x = neu(EIMER, 1, Stufe::Mittel);
        auto& s = x.eimer;
        PRUEFE(x.eiLaeuft() && s.e.size() == 2 && x.spiel.runde == 1, "startet nicht");
        x.sp[0].pos = x.lavaOrt(s.e[0].o + V2{.8f, 0}), x.tick(taste({-.3f, 0})), x.tick(taste({}, true)), x.tick(NIX);
        PRUEFE(x.eiTraegt(0) == 0, "trägt %d, z %d %d t %d, steht %.1f %.1f, Eimer %.1f %.1f", x.eiTraegt(0), s.e[0].z, s.e[1].z, s.e[0].t, x.lavaO(0).x, x.lavaO(0).z, s.e[0].o.x, s.e[0].o.z);
        geh(x, EI_QUELLE + V2{2.1f, 0});
        for (int t = 0; t < 60; t++) x.tick(NIX);
        PRUEFE(s.e[0].voll, "Eimer bleibt leer");
        geh(x, {EI_G1 - 1.2f, -2});
        float hoch = 0;
        for (int t = 0; t < 40; t++) x.tick(taste({}, false, t < 10)), hoch = std::max(hoch, x.sp[0].y);
        PRUEFE(hoch < .1f, "springt mit vollem Eimer %.1f m hoch", hoch);
        x.tick(taste({.3f, 0})), x.tick(taste({}, true));
        for (int t = 0; t < 50; t++) x.tick(NIX);
        PRUEFE(s.e[0].z == 0 && s.e[0].voll && s.e[0].o.x > EI_G1 + EI_GRABEN, "liegt bei %.1f, voll %d", s.e[0].o.x, s.e[0].voll);
        for (int t = 0; t < 90 && x.lavaO(0).x < EI_G1 + EI_GRABEN + .5f; t++) x.tick(taste({1, 0}, false, x.lavaO(0).x > EI_G1 - .8f && t % 2 == 0));
        PRUEFE(x.lavaO(0).x > EI_G1 + EI_GRABEN && !x.hopser.fliegt[0], "nicht über den Graben, steht bei %.1f", x.lavaO(0).x);
        geh(x, s.e[0].o + V2{-.6f, 0}), x.tick(taste({}, false, false, true)), x.tick(NIX);
        PRUEFE(x.eiTraegt(0) == 0 && s.e[0].voll, "hebt nicht auf");
        geh(x, {EI_STROM - .7f, 0}), x.tick(taste({.3f, 0})), x.tick(taste({}, true));
        PRUEFE(war(x, EA::EiGiesst) == 1 && !s.e[0].voll && s.kr.fest({EI_STROM + 1.5f, 0}), "gießt nicht");
        geh(x, {EI_STROM + 1.4f, 0});
        PRUEFE(!x.hopser.fliegt[0] && x.lavaO(0).x > EI_STROM + 1, "steht nicht auf dem Stein");
        int heiss = 0;
        for (int t = 0; t < 150; t++) x.tick(taste({1, 0})), heiss += war(x, EA::KrHeiss);
        PRUEFE(heiss > 0 && x.sp[0].leben == x.sp[0].maxLeben, "Lava: %d-mal heiß", heiss);
        for (int t = 0; t < 60; t++) x.tick(NIX);
        PRUEFE(s.kr.fest(x.lavaO(0)), "steht in der Lava");
        for (int t = 0; t < 130 * TAKT && s.kr.fest({EI_STROM + 1.5f, 0}); t++) x.tick(NIX);
        PRUEFE(!s.kr.fest({EI_STROM + 1.5f, 0}), "Stein schmilzt nie");
    }
    {  // Ein Freund fängt, ohne etwas zu verschütten. Ins Leere geworfen ist der Eimer leer
        Welt x = neu(EIMER, 2, Stufe::Mittel);
        auto& s = x.eimer;
        s.e[0].z = 1, s.e[0].wer = 0, s.e[0].voll = true;
        x.sp[0].pos = x.lavaOrt({EI_G1 - 1.5f, 3}), x.sp[1].pos = x.lavaOrt({EI_G1 + 4, 4});
        x.tick(taste({.3f, 0})), x.tick(taste({}, true));
        int faengt = 0;
        for (int t = 0; t < 50; t++) x.tick(NIX), faengt += war(x, EA::EiFaengt);
        PRUEFE(faengt == 1 && x.eiTraegt(1) == 0 && s.e[0].voll, "gefangen %d, trägt %d", faengt, x.eiTraegt(1));
        s.e[1].z = 1, s.e[1].wer = 0, s.e[1].voll = true;
        x.sp[0].blick = {0, 1}, x.sp[0].pos = x.lavaOrt({6, -4});
        x.tick(taste({0, .3f})), x.tick(taste({}, true));
        int platsch = 0;
        for (int t = 0; t < 50; t++) x.tick(NIX), platsch += war(x, EA::EiPlatsch);
        PRUEFE(platsch == 1 && !s.e[1].voll && s.e[1].z == 0, "Platsch %d", platsch);
    }
    {  // Kein Eimer kommt von selbst ans andere Ufer, und was dort steht, kommt zurück
        Welt x = neu(EIMER, 1, Stufe::Mittel);
        auto& s = x.eimer;
        s.kr.flaeche(EI_STROM, EI_STROM + 2, 99, 9000);
        s.e[0].z = 1, s.e[0].wer = 0, x.sp[0].pos = x.lavaOrt({EI_STROM + 1, 0});
        x.tick(taste({.3f, 0})), x.tick(taste({}, true));
        for (int t = 0; t < 60; t++) x.tick(NIX);
        PRUEFE(s.e[0].z == 0 && s.e[0].o.x < EI_STROM + 2, "Eimer liegt bei %.1f", s.e[0].o.x);
        s.e[1].o = {EI_LANG - 2, 0}, x.tick(NIX), x.tick(NIX);
        PRUEFE(s.e[1].o.x < 10, "Eimer bleibt drüben, %.1f", s.e[1].o.x);
    }
    {  // Beim Wechsel zu Runde 3 entsteht ein Graben: Wer dort steht, hüpft still weg. Ein Eimer in der Luft landet noch
        Welt x = neu(EIMER, 2, Stufe::Mittel);
        auto& s = x.eimer;
        x.spiel.runde = 2, x.sp[0].pos = x.lavaOrt({EI_G2 + 1, 2}), x.sp[1].pos = x.lavaOrt({EI_G2 - 2, -4});
        s.e[0].z = 1, s.e[0].wer = 0, s.e[1].o = {EI_G2 + 1, -2};
        s.e[2].z = 2, s.e[2].von = {5, 0}, s.e[2].nach = {8, 0};
        s.kr.flaeche(EI_STROM, EI_LANG, 3, KR_FEST);
        int heiss = 0;
        for (int t = 0; t < 60; t++) x.tick(NIX), heiss += war(x, EA::KrHeiss);
        PRUEFE(s.steht && s.e[2].z == 0 && s.e[2].o.x > 7, "steht %d, Eimer %d bei %.1f", s.steht, s.e[2].z, s.e[2].o.x);
        for (int t = 0; t < 250; t++) x.tick(NIX), heiss += war(x, EA::KrHeiss) + war(x, EA::EiWeg);
        PRUEFE(x.spiel.runde == 3 && !heiss && x.eiTraegt(0) == 0 && s.kr.fest(x.lavaO(0)) && s.kr.fest(s.e[1].o), "Runde %d, heiß %d, trägt %d", x.spiel.runde, heiss, x.eiTraegt(0));
    }
    {  // Eine Blase frisst ein Loch, Wasser macht sie zu Fels
        for (int giesst = 0; giesst < 2; giesst++) {
            Welt x = neu(EIMER, 1, Stufe::Mittel);
            auto& s = x.eimer;
            s.kr.scheibe({EI_STROM + 1, 0}, 1.6f, 5000), s.blase.t = 1, s.blase.o = {EI_STROM + 1.2f, 0};
            if (giesst) s.e[0].z = 1, s.e[0].wer = 0, s.e[0].voll = true, x.sp[0].pos = x.lavaOrt({EI_STROM - .8f, 0}), x.tick(taste({.3f, 0})), x.tick(taste({}, true));
            for (int t = 0; t < 300; t++) x.tick(NIX);
            const int k = s.kr.zelle({EI_STROM + 1.2f, 0});
            PRUEFE(s.kr.halt[size_t(k)] == (giesst ? KR_FEST : 0), "Blase, gegossen %d: hält noch %d", giesst, s.kr.halt[size_t(k)]);
        }
    }
    {  // Dicht am Strom wird immer gegossen, auch wenn man wegschaut. Wo nichts steht, sagt es ein rotes X
        Welt x = neu(EIMER, 1, Stufe::Mittel);
        auto& s = x.eimer;
        x.sp[0].pos = x.lavaOrt({EI_STROM - 4, 0}), x.tick(NIX), x.tick(taste({}, true));
        PRUEFE(war(x, EA::WinkNein) == 1, "A ins Leere bleibt stumm");
        s.e[0].z = 1, s.e[0].wer = 0, s.e[0].voll = true, x.sp[0].pos = x.lavaOrt({EI_STROM - .8f, 0});
        x.tick(taste({-.3f, 0})), x.sp[0].pos = x.lavaOrt({EI_STROM - .8f, 0}), x.tick(taste({}, true));
        PRUEFE(war(x, EA::EiGiesst) == 1 && !war(x, EA::EiWirft), "wirft den Eimer weg, statt zu gießen");
    }
}
static Welt eis(int n = 1, Stufe st = Stufe::Mittel) {
    Welt x = neu(FROST, n, st);
    for (auto& g : x.frost.geist) g.z = 1, g.t = 1 << 28, g.v = {}, g.o = {FR_LANG - 5, 0};  // erstarrt weit rechts
    return x;
}
static void frost() {
    {  // Ein Bogen über die Lava und zurück: Alles darin kühlt ab, der Rest nicht
        Welt x = eis();
        auto& s = x.frost;
        PRUEFE(x.frLaeuft() && s.ganz == int((FR_LANG - 2 * FR_RAND) * (FR_QUER - 2 * FR_RAND) * 4), "%d Zellen", s.ganz);
        x.sp[0].pos = x.lavaOrt({6, -FR_QUER / 2 + 1.5f});
        const float oben = -FR_QUER / 2 + FR_RAND;
        geh(x, {6, oben + 3});
        PRUEFE(s.zellen[0] > 8 && !s.stein, "Spur %d, Stein %d", s.zellen[0], s.stein);
        geh(x, {12, oben + 3}), geh(x, {12, oben - .8f});
        PRUEFE(s.stein > 60 && s.stein < 130 && s.zellen[0] == 0, "%d Zellen Stein, Spur %d", s.stein, s.zellen[0]);
        PRUEFE(s.kr.fest({9, oben + 1.5f}) && !s.kr.fest({16, oben + 1.5f}), "falsche Seite");
        // Und eine Linie von oben nach unten kühlt die Seite ohne Geist ganz
        x.sp[0].pos = x.lavaOrt({14, -FR_QUER / 2 + 1.5f}), s.soll = 101;
        geh(x, {14, FR_QUER / 2 - 1});
        PRUEFE(s.prozent() > 30 && s.kr.fest({4, 0}) && !s.kr.fest({20, 0}), "%d %%", s.prozent());
    }
    {  // Der Geist schmilzt eine offene Spur, der Held hüpft zurück und verliert kein Herz
        Welt x = eis();
        auto& s = x.frost;
        x.sp[0].pos = x.lavaOrt({6, -FR_QUER / 2 + 1.5f}), geh(x, {6, 0});
        s.geist[0].o = {9, -5}, s.geist[0].z = 0, s.geist[0].v = {-3, 0};
        int schmilzt = 0;
        for (int t = 0; t < 150; t++) x.tick(NIX), schmilzt += war(x, EA::FrSchmilzt);
        PRUEFE(schmilzt == 1 && s.zellen[0] == 0 && s.kr.fest(x.lavaO(0)) && x.sp[0].leben == x.sp[0].maxLeben, "schmilzt %d, Spur %d", schmilzt, s.zellen[0]);
    }
    {  // Zwei Spuren, die sich treffen, schließen gemeinsam
        Welt x = eis(2);
        auto& s = x.frost;
        x.sp[1].pos = x.lavaOrt({16, -FR_QUER / 2 + 1.5f});
        for (int t = 0; t < 600 && laenge(V2{12, -4} - x.lavaO(1)) > .25f; t++) {
            E4 e{};
            e[1].weg = norm((x.lavaO(1).z < -4.2f && x.lavaO(1).x > 15 ? V2{16, -4} : V2{12, -4}) - x.lavaO(1));
            x.tick(e);
        }
        x.sp[0].pos = x.lavaOrt({8, -FR_QUER / 2 + 1.5f}), geh(x, {8, -4});
        PRUEFE(!s.stein && s.zellen[0] && s.zellen[1], "zu früh: %d", s.stein);
        geh(x, {12.4f, -4});
        PRUEFE(s.stein > 100 && !s.zellen[0] && !s.zellen[1], "Stein %d, Spuren %d %d", s.stein, s.zellen[0], s.zellen[1]);
    }
    {  // Eingesperrt in einer kleinen Fläche: gefangen. War es der letzte, ist die Runde geschafft
        Welt x = eis();
        auto& s = x.frost;
        s.geist[0].o = {6, -7};
        x.sp[0].pos = x.lavaOrt({9.5f, -FR_QUER / 2 + 1.5f});
        geh(x, {9.5f, -5}), geh(x, {1.6f, -5});
        PRUEFE(s.geist[0].z == 2 && s.pause > 0, "Geist %d, Pause %d", s.geist[0].z, s.pause);
        int runde = 0;
        for (int t = 0; t < 200; t++) x.tick(NIX), runde += war(x, EA::FrRunde);
        PRUEFE(runde == 1 && x.spiel.runde == 2 && s.kr.fest({FR_LANG / 2, 0}) && !s.kr.fest({6, 0}), "Runde %d", x.spiel.runde);
        PRUEFE(s.kr.fest(x.lavaO(0)), "steht in der Lava");
    }
    {  // Zu lange auf der Lava: Die Schuhe sind warm. Pusten lässt den Geist erstarren
        Welt x = eis();
        auto& s = x.frost;
        x.sp[0].pos = x.lavaOrt({6, -FR_QUER / 2 + 1.5f}), geh(x, {6, -5});
        int warm = 0;
        for (int t = 0; t < 14 * TAKT; t++) x.tick(NIX), warm += war(x, EA::FrWarm);
        PRUEFE(warm == 1 && s.kr.fest(x.lavaO(0)), "warm %d", warm);
        s.geist[0].o = x.lavaO(0) + V2{0, 2.6f}, s.geist[0].z = 0, s.geist[0].v = {1, 0};
        x.tick(taste({}, true));
        PRUEFE(s.geist[0].z == 1, "Geist %d", s.geist[0].z);
        // Gleich noch einmal: erst Luft holen. Kurz zu früh gedrückt pustet er von selbst, sobald er kann
        for (int rest : {90, 14}) {
            while (s.puste[0] > rest) x.tick(NIX);
            int nein = 0, pustet = 0;
            for (int t = 0; t < 30; t++) x.tick(taste({}, t == 0)), nein += war(x, EA::WinkNein), pustet += war(x, EA::FrPustet);
            PRUEFE(nein == (rest > 18) && pustet == (rest <= 18), "%d Takte vorher gedrückt: nein %d, pustet %d", rest, nein, pustet);
        }
    }
}
int main(int c, char** v) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-6-2.json"), "6-2");
    PRUEFE(plan.kampf[EIMER].spiel == SA::Eimer && plan.kampf[FROST].spiel == SA::Frost && plan.glut, "Leveldatei");
    eimer(), frost();
    for (int wo : {EIMER, FROST}) {
        const std::array<EA, 6> was = wo == EIMER ? std::array<EA, 6>{EA::KrHeiss, EA::EiGiesst, EA::EiFaengt, EA::EiPlatsch, EA::EiBlasePlatzt, EA::EiWeg}
                                                  : std::array<EA, 6>{EA::KrHeiss, EA::FrKuehlt, EA::FrFang, EA::FrSchmilzt, EA::FrWarm, EA::FrPustet};
        puts(wo == EIMER ? "Eimerkette: Sekunden, heißer Po, Güsse, gefangen, verschüttet, Blasen, Eimer weg" : "Kalte Füße: Sekunden, heißer Po, Flächen, Geister gefangen, Spur weg, Schuhe warm, gepustet");
        for (float k : {.95f, .6f, .25f})
            for (int st = 0; st < STUFEN; st++)
                for (int n = 1; n <= 4; n++) {
                    float zeit = 0;
                    std::array<float, 6> z{};
                    for (int r = 0; r < runden; r++) {
                        Welt x = neu(wo, n, Stufe(st), uint32_t(11 + r * 7), true);
                        int t = 0;
                        for (; t < 15 * 60 * TAKT && x.kampf >= 0; t++) {
                            E4 e{};
                            for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
                            x.tick(e);
                            for (size_t q = 0; q < 6; q++) z[q] += float(war(x, was[q])) / float(runden);
                        }
                        PRUEFE(x.kampf < 0, "Platz %d, Stufe %d, %d Spieler, Können %.2f, Saat %d hängt in Runde %d (Eimer %d, %d %%)", wo, st, n, k, r, x.spiel.runde, x.eimer.guss, x.frost.prozent());
                        float ruck = 0;  // danach versetzt es niemanden
                        for (int m = 0; m < 90 && x.kampf < 0; m++) {
                            const auto alt = x.sp;
                            x.tick(NIX);
                            for (size_t i = 0; i < size_t(n); i++) ruck = std::max(ruck, laenge(x.sp[i].pos - alt[i].pos));
                        }
                        PRUEFE(ruck < 1, "Platz %d, Stufe %d, %d Spieler: Ruck von %.1f m nach dem Ende", wo, st, n, ruck);
                        zeit += float(t) / TAKT / float(runden);
                    }
                    printf("  Können %.2f %-9s %d: %4.0f s", k, SN[st], n, zeit);
                    for (float q : z) printf(" %5.1f", q);
                    puts("");
                }
    }
    printf("Kruste: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
