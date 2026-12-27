// „Die Steinkugel" aus 4-1: Lenken, Abrutschen, Blase, Löcher, Säulen, Zurückrollen, Computerspieler.
// Aufruf: test_steinkugel [Runden]. Gibt die Dauer je Stufe und Spielerzahl aus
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
    x.nurSpielen(2);
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static bool war(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static Welt leer(int n, Stufe st) {  // freie Bahn
    Welt x = neu(n, st);
    x.steinkugel.dinge.clear();
    return x;
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 4;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-4-1.json"), "4-1");
    puts("Aufbau: Jede Strecke lässt sich schaffen");
    PRUEFE(plan.kampf.size() == 3 && plan.kampf[2].spiel == SA::Kugel, "Leveldatei");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})
        for (uint32_t saat = 0; saat < 40; saat++) {
            const int n = 1 + int(saat % 4);
            Welt x = neu(n, st, saat);
            const auto& s = x.steinkugel;
            PRUEFE(x.kampf == 2 && x.spiel.art == SA::Kugel && s.da, "startet nicht: %d", x.kampf);
            int kegel = 0, reihen = 0;
            float letzter = -99;
            for (auto& d : s.dinge) {
                kegel += d.art == SkArt::Kegel;
                PRUEFE(d.art == SkArt::Loch ? std::fabs(d.pos.z) < x.skKante() : std::fabs(d.pos.z - x.feldMitte().z) < SK_BREIT / 2, "ragt hinaus: %.1f", d.pos.z);
                if (d.art == SkArt::Loch && d.rennt) {
                    reihen++;
                    PRUEFE(d.pos.x - letzter > 4, "Löcher zu dicht: %.1f", d.pos.x - letzter);
                    letzter = d.pos.x;
                }
                if (d.art == SkArt::Saeule)  // auf der freien Seite passt die Kugel durch
                    PRUEFE(std::fabs(d.pos.z - x.feldMitte().z) + SK_BREIT / 2 - s.r > s.r + SK_SAEULE + .5f, "zu eng bei %d", n);
            }
            PRUEFE(kegel == 10 && reihen >= 2, "%d Kegel, %d Reihen", kegel, reihen);
        }
    puts("Sie rollt von selbst, gleich schnell, egal wo jemand steht. In der Kurve zieht es nach außen");
    {
        float weit[3]{};
        for (int wie = 0; wie < 3; wie++) {
            Welt x = leer(2, Stufe::Mittel);
            const V2 ab = x.steinkugel.pos;
            for (int t = 0; t < 120; t++) {
                for (auto& r : x.steinkugel.reiter) r.o = {wie == 1 ? .9f : 0.f, wie == 2 ? 1.f : 0.f};
                x.tick(NIX);
            }
            weit[wie] = x.steinkugel.pos.x - ab.x;
        }
        PRUEFE(weit[0] > 4 && std::fabs(weit[1] - weit[0]) < .1f && std::fabs(weit[2] - weit[0]) < .1f, "%.1f %.1f %.1f", weit[0], weit[1], weit[2]);
        Welt x = leer(1, Stufe::Mittel);
        float zug = 0;
        for (int t = 0; t < 600; t++) {
            x.steinkugel.reiter[0].o = {};
            x.tick(NIX);
            if (std::fabs(x.steinkugel.neigt) > .15f) PRUEFE(x.steinkugel.neigt * x.steinkugel.v.z < .3f, "zieht nach innen: %.2f bei %.2f", x.steinkugel.neigt, x.steinkugel.v.z);
            zug = std::max(zug, std::fabs(x.steinkugel.neigt));
        }
        PRUEFE(zug > .2f, "Zug %.2f", zug);
    }
    puts("Säulen: Die Kugel findet allein daran vorbei");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})
        for (int n = 1; n <= 4; n++) {
            Welt x = neu(n, st, uint32_t(n * 7 + int(st)));
            int rums = 0;
            for (int t = 0; t < 120 * TAKT && !x.steinkugel.fertig; t++) {
                for (auto& r : x.steinkugel.reiter) r.o = {}, r.schutz = 9;
                x.tick(NIX);
                for (auto& e : x.ereignisse) rums += e.art == EA::SkRums && e.wert > .5f;
            }
            PRUEFE(!rums && x.steinkugel.fertig, "Stufe %d mit %d: %d-mal gegen eine Säule, fertig %d", int(st), n, rums, x.steinkugel.fertig);
        }
    puts("Zu früh gedrückt zählt: Der Sprung kommt im richtigen Augenblick");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
        Welt x = leer(1, st);
        x.steinkugel.dinge.push_back({SkArt::Loch, {x.steinkugel.pos.x + 14, 0}});
        int bumm = 0;
        bool gedrueckt = false;
        for (int t = 0; t < 500; t++) {
            std::array<Eingabe, 4> e{};
            if (!x.steinkugel.reiter[0].faellt) x.steinkugel.reiter[0].o = {0, x.skLochOrt(x.steinkugel.dinge[0]).z};
            if (!gedrueckt && x.skRuft(0)) e[0].hoch = gedrueckt = true;  // im allerersten Augenblick
            x.tick(e);
            bumm += war(x, EA::SkBumm);
        }
        PRUEFE(gedrueckt && !bumm, "Stufe %d: gedrückt %d, %d Treffer", int(st), gedrueckt, bumm);
    }
    puts("Der Stick gilt vom Bild aus: rechts hält nach +z dagegen, hoch geht ein wenig nach vorn");
    for (V2 stick : {V2{0, -1}, V2{1, 0}}) {
        Welt x = leer(1, Stufe::Leicht);
        std::array<Eingabe, 4> e{};
        e[0].weg = stick;
        const V2 o = x.steinkugel.reiter[0].o;
        for (int t = 0; t < 14; t++) x.tick(e);
        const V2 d = x.steinkugel.reiter[0].o - o;
        PRUEFE(stick.x > 0 ? d.z > .4f && std::fabs(d.x) < .3f : d.x > .15f && std::fabs(d.z) < .25f, "%.2f %.2f", d.x, d.z);
    }
    puts("Wer nichts tut, rutscht ab, schwebt in der Blase und kommt von selbst zurück. Ohne Schaden");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
        Welt x = leer(2, st);
        const int l = x.sp[1].leben;
        x.steinkugel.reiter[1].o = {0, 2.9f};
        int gefallen = -1, zurueck = -1;
        for (int t = 0; t < 900 && zurueck < 0; t++) {
            x.steinkugel.reiter[0].o = {};
            x.tick(NIX);
            for (auto& e : x.ereignisse) {
                if (e.art == EA::SkFaellt && e.wert > .5f && gefallen < 0) gefallen = t;
                if (e.art == EA::SkZurueck && e.wert > .5f) zurueck = t;
            }
        }
        PRUEFE(gefallen > 5 && zurueck > gefallen + 60 && zurueck < gefallen + 200, "%d, %d", gefallen, zurueck);
        PRUEFE(x.sp[1].leben == l && !x.steinkugel.alle, "Leben %d", x.sp[1].leben);
    }
    puts("Loch: Stehen wirft herunter, Springen nicht, und wer daneben steht, bleibt oben");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})
        for (int wie : {0, 1, 2}) {
            const bool springt = wie == 1;
            Welt x = leer(1, st);
            x.steinkugel.dinge.push_back({SkArt::Loch, {x.steinkugel.pos.x + 9, 0}});
            int bumm = 0;
            for (int t = 0; t < 420; t++) {
                std::array<Eingabe, 4> e{};
                if (!x.steinkugel.reiter[0].faellt) x.steinkugel.reiter[0].o = {0, x.skLochOrt(x.steinkugel.dinge[0]).z + (wie != 2 ? 0 : x.steinkugel.v.z > 0 ? -1.1f : 1.1f)};  // rollt sie schräg, kommt das Loch von der anderen Seite
                if (x.steinkugel.dinge.size() > 1) x.steinkugel.dinge.resize(1);  // nur dieses eine
                if (wie == 2) PRUEFE(!x.skRuft(0), "ruft neben dem Loch");
                e[0].hoch = springt && std::fabs(x.steinkugel.pos.x + x.steinkugel.v.x * .3f - x.steinkugel.dinge[0].pos.x) < .1f;
                x.tick(e);
                bumm += war(x, EA::SkBumm);
            }
            PRUEFE(wie == 0 ? bumm > 0 : !bumm, "Stufe %d, Art %d: %d Treffer", int(st), wie, bumm);
        }
    puts("Fallen alle, rollt sie zum letzten Tor zurück. Auf Leicht nur ein Stück. Nichtstun hilft nirgends");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer}) {
        Welt x = leer(2, st);
        for (int t = 0; t < 420; t++) {
            for (auto& r : x.steinkugel.reiter) r.o = {.8f, 0};
            x.tick(NIX);
        }
        const float vorn = x.steinkugel.pos.x;
        for (auto& r : x.steinkugel.reiter) r.o = {0, 9};
        bool oben = false;
        float ganz = vorn;
        for (int t = 0; t < 700 && !oben; t++) x.tick(NIX), ganz = std::min(ganz, x.steinkugel.pos.x), oben = war(x, EA::SkZurueck);
        PRUEFE(oben && (st == Stufe::Leicht ? ganz > vorn - 14 && ganz < vorn - 3 : ganz < x.feldMitte().x - SK_LANG / 2 + SK_AB + 2), "von %.1f bis %.1f", vorn, ganz);
    }
    for (int n : {1, 2, 3, 4})
        for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer}) {
            Welt x = neu(n, st);
            int t = 0;
            for (; t < 240 * TAKT && !x.gewonnen; t++) x.tick(NIX);
            PRUEFE(!x.gewonnen, "Stufe %d zu %d: ohne Taste in %d s gewonnen", int(st), n, t / TAKT);
        }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
        printf("Stufe %d, Sekunden / gefallen / alle gefallen / Neustarts bei 1-4 Spielern:", int(st));
        for (int n = 1; n <= 4; n++) {
            int s = 0, fiel = 0, alle = 0, neu_ = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(n, st, uint32_t(r * 13 + n));
                for (auto& q : x.sp) q.computer = q.aktiv;
                int t = 0;
                for (; t < 900 * TAKT && !x.gewonnen; t++) {
                    std::array<Eingabe, 4> e;
                    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .7f);
                    x.tick(e);
                    if (x.verloren) {  // Hardcore: alles noch einmal
                        neu_++, x = neu(n, st, uint32_t(r * 13 + n + t));
                        for (auto& q : x.sp) q.computer = q.aktiv;
                        continue;
                    }
                    for (auto& q : x.ereignisse) fiel += q.art == EA::SkFaellt, alle += q.art == EA::SkAlle, neu_ += q.art == EA::Neustart;
                }
                PRUEFE(x.gewonnen, "Stufe %d mit %d nicht geschafft: Runde %d, x %.0f", int(st), n, x.spiel.runde, x.steinkugel.pos.x);
                s += t;
            }
            printf("  %3d/%.1f/%.1f/%.1f", s / runden / TAKT, double(fiel) / runden, double(alle) / runden, double(neu_) / runden);
        }
        puts("");
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
