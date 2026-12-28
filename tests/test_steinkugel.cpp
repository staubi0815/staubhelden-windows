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
                PRUEFE(d.art == SkArt::Teil ? std::fabs(d.pos.z) < x.skKante() : std::fabs(d.pos.z - x.feldMitte().z) < SK_BREIT / 2, "ragt hinaus: %.1f", d.pos.z);
                if (d.art == SkArt::Teil && d.rennt) {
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
            std::array<Eingabe, 4> da{};
            da[0].weg = {.3f, 0};  // legen alle die Steuerung weg, bleibt sie nach einer Weile liegen
            for (int t = 0; t < 120 * TAKT && !x.steinkugel.fertig; t++) {
                for (auto& r : x.steinkugel.reiter) r.o = {}, r.schutz = 9;
                x.tick(da);
                for (auto& e : x.ereignisse) rums += e.art == EA::SkRums && e.wert > .5f;
            }
            PRUEFE(!rums && x.steinkugel.fertig, "Stufe %d mit %d: %d-mal gegen eine Säule, fertig %d", int(st), n, rums, x.steinkugel.fertig);
        }
    puts("Von weit unten kommt man mit Rennen immer wieder hoch, auch in der schärfsten Kurve, mit R und am kleinen Controller mit Y");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})
        for (int n = 1; n <= 4; n++)
            for (int wie = 0; wie < 4; wie++) {
                const float seite = wie % 2 ? 1.f : -1.f;
                int dauer[2] = {-1, -1};
                for (int geht = 0; geht < 2; geht++) {
                    Welt x = leer(n, st);
                    x.steinkugel.reiter[0].o = {0, seite * .85f * x.steinkugel.r};
                    bool fiel = false;
                    for (int t = 0; t < 300 && dauer[geht] < 0 && !fiel; t++) {
                        for (int i = 1; i < n; i++) x.steinkugel.reiter[size_t(i)].o = {float(i) - 2, 0};
                        x.steinkugel.neigt = seite;
                        std::array<Eingabe, 4> e{};
                        e[0].weg = {-seite, 0}, (wie < 2 ? e[0].renn : e[0].sprung) = !geht;
                        x.tick(e);
                        fiel = x.steinkugel.reiter[0].faellt > 0;
                        if (x.skTief(0) <= 0) dauer[geht] = t;
                    }
                }
                PRUEFE(dauer[0] > 10 && dauer[0] < 100, "Stufe %d zu %d, Art %d: rennend %d Takte", int(st), n, wie, dauer[0]);
                PRUEFE(dauer[1] < 0 || dauer[1] > dauer[0] * 1.4f, "Stufe %d zu %d: gehend %d, rennend %d", int(st), n, dauer[1], dauer[0]);
            }
    puts("Zum Schluss rollt sie schneller und schwenkt schärfer: Zu Fuß trägt es einen dort hinaus, rennend hält man die Mitte. Auf Leicht reicht Gehen");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
        float tempo[2] = {}, wo[2] = {};
        for (int spaet = 0; spaet < 2; spaet++) {
            Welt x = leer(1, st);
            if (spaet) x.steinkugel.pos.x = plan.kampf[2].f.a.x + SK_AB + 2.6f * SK_RUNDE, x.haltepunkt = 2, x.spiel.runde = 3;
            for (int t = 0; t < 150; t++) x.steinkugel.reiter[0].o = {0, 0}, x.tick({});
            tempo[spaet] = x.steinkugel.v.x;
        }
        for (int rennt = 0; rennt < 2; rennt++) {
            Welt x = leer(1, st);
            x.steinkugel.pos.x = plan.kampf[2].f.a.x + SK_AB + 2.6f * SK_RUNDE, x.haltepunkt = 2, x.spiel.runde = 3;
            for (int t = 0; t < 90 && !x.steinkugel.reiter[0].faellt; t++) {
                x.steinkugel.neigt = 1;
                std::array<Eingabe, 4> e{};
                e[0].weg = {x.steinkugel.reiter[0].o.z > .1f ? -1.f : 0.f, 0}, e[0].renn = rennt;
                x.tick(e), wo[rennt] = std::max(wo[rennt], x.steinkugel.reiter[0].o.z);
            }
        }
        printf("  Stufe %d: Tempo %.1f, am Ende %.1f. In der letzten Kurve gehend %.1f m neben der Mitte, rennend %.1f m\n", int(st), double(tempo[0]), double(tempo[1]), double(wo[0]), double(wo[1]));
        PRUEFE(tempo[1] > tempo[0] * 1.2f, "wird nicht schneller");
        PRUEFE(wo[1] < 1 && (st == Stufe::Leicht ? wo[0] < 2 : wo[0] > wo[1] + .4f), "gehend %.1f, rennend %.1f", double(wo[0]), double(wo[1]));
    }
    puts("Die Kugel überrollt jede Reihe Wachen eine halbe Drehung, bevor deren Sachen oben ankommen. Rollt sie zurück, stehen sie wieder auf");
    for (Stufe st : {Stufe::Leicht, Stufe::Hardcore})
        for (int n = 1; n <= 4; n++) {
            Welt x = neu(n, st, uint32_t(5 + n));
            for (auto& q : x.sp) q.computer = q.aktiv;
            const float erste = [&] { for (auto& d : x.steinkugel.dinge) if (d.art == SkArt::Teil) return d.pos.x; return 0.f; }();
            PRUEFE(erste - 3.1416f * x.steinkugel.r > x.steinkugel.pos.x + 5, "die erste Reihe steht zu nah: %.1f", double(erste - x.steinkugel.pos.x));
            int reihen = 0, wachen = 0, zurueck = 0;
            for (int t = 0; t < 60 * TAKT && !x.verloren && !x.steinkugel.fertig; t++) {
                std::array<Eingabe, 4> e;
                for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .9f);
                x.tick(e);
                for (auto& q : x.ereignisse)
                    if (q.art == EA::SkWache) reihen++, wachen += int(q.wert);
                for (auto& d : x.steinkugel.dinge) {
                    if (d.art != SkArt::Teil || d.weg) continue;
                    const float dreht = x.skDreht(d);
                    PRUEFE(d.steckt || dreht < -3.1f, "kommt aus dem Nichts, Drehung %.2f", double(dreht));
                    PRUEFE(!d.steckt || dreht > -3.4f, "steckt, obwohl die Wache noch steht, Drehung %.2f", double(dreht));
                    zurueck += x.steinkugel.alle > 0;
                }
            }
            printf("  Stufe %d zu %d: %d Reihen, %d Wachen\n", int(st), n, reihen, wachen);
            PRUEFE(reihen >= 5 && wachen >= 2 * reihen, "nur %d Reihen", reihen);
        }
    puts("Ohne Kurve kommt man auf Leicht und Mittel auch zu Fuß hoch. Rennend schießt niemand gleich über die Kante, und vor jedem Sturz rudert er");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})
        for (int wie = 0; wie < 3; wie++) {
            Welt x = leer(1, st);
            PRUEFE(x.skKante() > .87f * x.steinkugel.r, "Kante %.2f", x.skKante() / x.steinkugel.r);
            if (wie != 1) x.steinkugel.reiter[0].o = {0, .85f * x.steinkugel.r};
            int fiel = -1, rudert = 0, t = 0;
            for (; t < 400 && fiel < 0 && !(wie == 0 && x.skTief(0) <= 0); t++) {
                x.steinkugel.neigt = 0;
                std::array<Eingabe, 4> e{};
                if (wie < 2) e[0].weg = {wie ? 1.f : -1.f, 0}, e[0].renn = wie;
                x.tick(e);
                if (x.steinkugel.reiter[0].faellt) fiel = t;
                else rudert += x.skTief(0) > .55f;
            }
            if (wie == 0 && int(st) < 2) PRUEFE(fiel < 0 && t < 250, "Stufe %d: zu Fuß %d Takte, fiel %d", int(st), t, fiel);
            if (wie == 1) PRUEFE(fiel > 60 && rudert > 30, "Stufe %d: rennt in %d Takten hinunter, rudert %d", int(st), fiel, rudert);
            if (wie == 2) PRUEFE(fiel > 20 && rudert > 20, "Stufe %d: rutscht in %d Takten, rudert %d", int(st), fiel, rudert);
        }
    puts("Springen wie überall: sofort, gleich hoch, zweimal, und in der Luft lenkt man");
    {
        Welt x = leer(1, Stufe::Mittel);
        for (int t = 0; t < 30; t++) x.tick(NIX);
        float hoch[2]{}, seit = 0;
        for (int doppelt = 0; doppelt < 2; doppelt++) {
            for (int t = 0; t < 90; t++) {
                std::array<Eingabe, 4> e{};
                e[0].hoch = t < 18 || (doppelt && t > 20 && t < 40);
                if (doppelt && t > 2 && t < 30) e[0].weg = {1, 0};
                x.steinkugel.neigt = 0;
                const float z = x.steinkugel.reiter[0].o.z;
                x.tick(e);
                if (!t) PRUEFE(x.sp[0].z == SZ::Luft, "springt nicht sofort");
                if (x.sp[0].z == SZ::Luft) hoch[doppelt] = std::max(hoch[doppelt], x.sp[0].y), seit += x.steinkugel.reiter[0].o.z - z;
            }
            PRUEFE(x.sp[0].z == SZ::Frei && x.sp[0].y == 0, "steht nicht wieder");
        }
        const float soll = werte.k.luft_ab * werte.k.luft_ab / (2 * werte.k.luft_schwer);
        PRUEFE(std::fabs(hoch[0] - soll) < .12f && hoch[1] > soll + .7f, "einfach %.2f statt %.2f, doppelt %.2f", hoch[0], soll, hoch[1]);
        PRUEFE(seit > .8f, "lenkt in der Luft nur %.2f", seit);
    }
    puts("Ein breites Loch: Ein Sprung reicht nicht, der Doppelsprung trägt hinüber");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})
        for (int doppelt = 0; doppelt < 2; doppelt++) {
            Welt x = leer(1, st);
            for (float da : {14.f, 15.2f, 16.f}) x.steinkugel.dinge.push_back({SkArt::Teil, {x.steinkugel.pos.x + da, 0}});
            int bumm = 0, seit = -1;
            for (int t = 0; t < 420; t++) {
                std::array<Eingabe, 4> e{};
                if (!x.steinkugel.reiter[0].faellt) x.steinkugel.reiter[0].o = {0, x.skTeilOrt(x.steinkugel.dinge[0]).z};
                const float bis = x.skTeil(0);
                if (seit < 0 && bis > 0 && bis < .27f) seit = 0;
                if (seit >= 0) seit++, e[0].hoch = seit < 20 || (doppelt && seit > 24 && seit < 44);
                x.tick(e);
                bumm += war(x, EA::SkBumm);
            }
            PRUEFE(doppelt ? !bumm : bumm > 0, "Stufe %d, doppelt %d: %d Treffer", int(st), doppelt, bumm);
        }
    puts("Knapp am Rand gelandet zählt auf Leicht und Mittel als oben. Am Bild hängt keine Taste mehr");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {
        Welt x = leer(1, st);
        x.steinkugel.dinge.push_back({SkArt::Teil, {x.steinkugel.pos.x + 9, 0}});
        int bumm = 0;
        for (int t = 0; t < 420; t++) {
            x.steinkugel.reiter[0].o = {0, x.skTeilOrt(x.steinkugel.dinge[0]).z + .8f * SK_TEIL};
            x.tick(NIX);
            bumm += war(x, EA::SkBumm);
        }
        PRUEFE(!bumm, "Stufe %d: am Rand hineingefallen", int(st));
    }
    {
        const std::string bild = lies("src/view/steinkugel.h");
        PRUEFE(bild.size() > 1000 && bild.find("tastenRing") == std::string::npos && bild.find("springen!") == std::string::npos && bild.find("antworte(") == std::string::npos, "Tastenzeichen im Bild");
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
        x.steinkugel.reiter[1].o = {0, .8f * x.skKante()};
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
            x.steinkugel.dinge.push_back({SkArt::Teil, {x.steinkugel.pos.x + 9, 0}});
            int bumm = 0, haelt = 0;
            for (int t = 0; t < 420; t++) {
                std::array<Eingabe, 4> e{};
                if (!x.steinkugel.reiter[0].faellt) x.steinkugel.reiter[0].o = {0, wie == 2 ? x.skTeilOrt(x.steinkugel.dinge[0]).z + 1.1f : x.skTeilOrt(x.steinkugel.dinge[0]).z};
                if (springt && std::fabs(x.steinkugel.pos.x + x.steinkugel.v.x * .3f - x.steinkugel.dinge[0].pos.x) < .1f) haelt = 14;
                e[0].hoch = haelt-- > 0;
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
        bool oben = false;
        float ganz = vorn;
        for (int t = 0; t < 700 && !oben; t++) {
            for (auto& r : x.steinkugel.reiter)
                if (!r.faellt && !x.steinkugel.alle) r.o = {0, 9};
            x.tick(NIX), ganz = std::min(ganz, x.steinkugel.pos.x), oben = war(x, EA::SkZurueck);
        }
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
        printf("Stufe %d, Sekunden / gefallen / alle gefallen / Neustarts / ohne Zurückrollen bei 1-4 Spielern:", int(st));
        for (int n = 1; n <= 4; n++) {
            int s = 0, fiel = 0, alle = 0, neu_ = 0, glatt = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(n, st, uint32_t(r * 13 + n));
                for (auto& q : x.sp) q.computer = q.aktiv;
                int t = 0;
                const int vorher = alle + neu_;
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
                s += t, glatt += alle + neu_ == vorher;
            }
            printf("  %3d/%.1f/%.1f/%.1f/%d%%", s / runden / TAKT, double(fiel) / runden, double(alle) / runden, double(neu_) / runden, 100 * glatt / runden);
        }
        puts("");
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
