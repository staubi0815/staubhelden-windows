// 5-1 „Ebbe und Flut": Flutwelle, Schnappkrabbe, Buddler, Plankenhüpfen, Floßfahrt und die Computerspieler darin.
// Aufruf: test_strand [Runden]. Gibt Dauer und Fehlversuche der zwei Spiele je Stufe und Spielerzahl aus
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
static bool freunde = false;  // alle sind Computerfreunde: Sie lenken selbst, statt sich nach Menschen zu richten
static Welt neu(int n, Stufe st, int platz, uint32_t saat = 5) {  // platz -1: am Anfang des Levels
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = freunde;
    if (platz < 0) return x;
    x.nurSpielen(platz);
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static E4 alle(const Welt& x, float k) {
    E4 e{};
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
    return e;
}
static int gegner(Welt& x, Art a, V2 wo) {
    const int k = x.erzeuge(a, wo);
    x.ge[size_t(k)].z = GZ::Laeuft, x.ge[size_t(k)].t = 0;
    return k;
}
static void flut() {
    for (int fall = 0; fall < 3; fall++) {  // steht im nassen Sand, springt, steht im Trockenen
        Welt x = neu(1, Stufe::Leicht, -1);
        auto& p = x.sp[0];
        const V2 ab{20, fall == 2 ? 4.f : -2.f};
        p.pos = ab;
        const int voll = p.leben;
        int nass = 0, huepft = 0, warnt = 0;
        bool hoch = false;
        for (int t = 0; t < x.flutRunde() + 20; t++) {
            E4 e{};
            float wie = 0;
            if (fall == 1 && x.flutPhase(&wie) == FP::Trifft && x.flutFront(plan.watt[0], wie) > p.pos.z - 1.2f) e[0].hoch = !hoch || p.y > 0, hoch = true;
            x.tick(e), nass += war(x, EA::FlutTrifft), huepft += war(x, EA::FlutGehuepft), warnt += war(x, EA::FlutWarnt);
        }
        PRUEFE(warnt == 1, "%d-mal gewarnt", warnt);
        PRUEFE(nass == (fall == 0) && huepft == (fall == 1), "Fall %d: nass %d, gehüpft %d", fall, nass, huepft);
        PRUEFE(fall ? std::fabs(p.pos.z - ab.z) < .3f : p.pos.z - ab.z > 2.f && p.pos.z - ab.z < 5, "Fall %d: %.1f m gespült", fall, p.pos.z - ab.z);
        PRUEFE(p.leben == voll, "Die Welle tut weh");
    }
}
static void tiere() {
    {  // Krabbe packt, A befreit
        Welt x = neu(1, Stufe::Leicht, -1);
        auto& p = x.sp[0];
        p.pos = {20, 4};
        const int k = gegner(x, Art::Krabbe, {22, 4}), voll = p.leben;
        int packt = 0, bis = 0;
        for (int t = 0; t < 900 && !packt; t++) x.tick(NIX), packt += war(x, EA::KrabbePackt);
        PRUEFE(packt == 1 && p.fest > 0 && x.ge[k].jagt == 0, "packt nicht");
        for (; bis < 200 && p.fest > 0; bis++) {
            E4 e{};
            e[0].angriff = bis % 10 < 5;
            x.tick(e);
        }
        PRUEFE(bis < 88 && p.leben == voll, "hängt %d Takte, Leben %d von %d", bis, p.leben, voll);
        x.tick(NIX), x.tick(NIX);
        PRUEFE(x.ge[k].jagt < 0, "Krabbe hält noch");
    }
    {  // Buddler: Wer weitergeht, den verfehlt er, und dann ist er benommen
        for (bool geht : {false, true}) {
            Welt x = neu(1, Stufe::Leicht, -1);
            auto& p = x.sp[0];
            p.pos = {20, 4};
            const int voll = p.leben;
            gegner(x, Art::Buddler, {24, 4});
            int hoch = 0, warnt = 0;
            for (int t = 0; t < 900 && !hoch; t++) {
                E4 e{};
                if (geht && warnt) e[0].weg = {-1, 0};
                x.tick(e), warnt += war(x, EA::BuddlerWarnt), hoch += war(x, EA::BuddlerHoch);
            }
            PRUEFE(hoch == 1 && (p.leben < voll || p.schutz > 40) == !geht, "geht %d: hoch %d, Leben %d von %d", geht, hoch, p.leben, voll);
        }
    }
    {  // auf Holz stößt er sich
        Welt x = neu(1, Stufe::Leicht, -1);
        x.sp[0].pos = {35, -2};
        const int k = gegner(x, Art::Buddler, {40, -2});
        int bums = 0;
        for (int t = 0; t < 900 && !bums; t++) x.tick(NIX), bums += war(x, EA::BuddlerBums);
        PRUEFE(bums == 1 && !unten(x.ge[k]), "stößt sich nicht");
    }
}
static void planken() {
    for (int n = 1; n <= 4; n++) {
        Welt x = neu(n, Stufe::Mittel, 1);
        PRUEFE(x.plLaeuft() && x.spiel.runde == 1 && x.planken.alle >= 6, "startet nicht, %d Muscheln", x.planken.alle);
        for (int t = 0; t < 30 * TAKT; t++) x.tick(NIX);
        for (int i = 0; i < n; i++) PRUEFE(x.plO(i).x < PL_UFER + .1f && x.planken.nass[size_t(i)] == 0, "%d ist von allein losgelaufen: %.1f", i, x.plO(i).x);
    }
    for (V2 hin : {V2{1, 0}, V2{1, .5f}, V2{.3f, 1}, V2{-1, 0}})  // Nichts hält ihn an der Kante: Wer weiterläuft, fällt hinein, aber erst, wenn man es auch sieht
        for (int wo = -1; wo < 24; wo += 5) {
            if (wo < 0 && hin.x < 1) continue;
            Welt x = neu(1, Stufe::Leicht, 1);
            auto& s = x.planken;
            if (wo >= 0) x.sp[0].pos = x.plOrt(s.p[size_t(wo)].o), x.sp[0].y = 0, s.steht[0] = false;
            int nass = 0;
            V2 o, q;
            for (int t = 0; t < 6 * TAKT && !nass; t++) {
                E4 e{};
                e[0].weg = hin;
                o = x.plO(0), q = wo < 0 ? V2{PL_UFER, o.z} : V2{std::fabs(o.x - s.p[size_t(wo)].o.x) - s.p[size_t(wo)].halb.x, std::fabs(o.z - s.p[size_t(wo)].o.z) - s.p[size_t(wo)].halb.z};
                x.tick(e), nass += war(x, EA::PlPlatsch);
            }
            const float ueber = wo < 0 ? o.x - PL_UFER : std::max(q.x, q.z);
            PRUEFE(nass == 1 && ueber > .05f && ueber < 1.1f, "Planke %d nach %.1f/%.1f: nass %d, %.2f über der Kante", wo, hin.x, hin.z, nass, ueber);
            PRUEFE(x.fort(0) && x.sp[0].z == SZ::Frei, "er müsste gerade versinken");
            for (int t = 0; t < WEG_DAUER + 2; t++) x.tick(NIX);
            PRUEFE(!x.fort(0) && x.sp[0].schutz > 40 && x.plLaeuft() && !s.faellt[0], "taucht nicht blinkend wieder auf");
        }
    {  // zu kurz gesprungen: weg, am Ufer wieder da, kein Herz verloren
        Welt x = neu(1, Stufe::Leicht, 1);
        auto& p = x.sp[0];
        const int voll = p.leben;
        int nass = 0, da = 0;
        p.pos = x.plOrt({PL_UFER - .4f, 0});  // zwischen den beiden Planken
        for (int t = 0; t < 400 && !da; t++) {
            E4 e{};
            if (!nass) e[0].weg = {1, 0}, e[0].hoch = t == 5;
            x.tick(e), nass += war(x, EA::PlPlatsch), da += war(x, EA::WiederDa);
        }
        for (int t = 0; t < 40; t++) x.tick(NIX), nass += war(x, EA::PlPlatsch);
        PRUEFE(nass == 1 && da == 1 && p.leben == voll && x.plO(0).x < PL_UFER, "nass %d, da %d, Leben %d von %d, x %.1f", nass, da, p.leben, voll, x.plO(0).x);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Hardcore})  // Ein Sprung von der Kante geradeaus trägt auf die nächste Planke, ob kurz oder lang gedrückt
        for (int lang : {1, 12}) {
            Welt x = neu(1, st, 1);
            x.sp[0].pos = x.plOrt({PL_UFER - .3f, x.planken.p[1].o.z});
            int nass = 0;
            for (int t = 0; t < 60; t++) {
                E4 e{};
                e[0].weg = {1, 0}, e[0].hoch = t >= 3 && t < 3 + lang;
                x.tick(e), nass += war(x, EA::PlPlatsch);
            }
            PRUEFE(!nass && x.planken.letzte[0] == 1, "Stufe %d, %d Takte gedrückt: nass %d, steht auf %d", int(st), lang, nass, x.planken.letzte[0]);
        }
    {  // Wer stehen bleibt, sinkt
        Welt x = neu(1, Stufe::Mittel, 1);
        int sinkt = 0, nass = 0, t = 0;
        x.planken.p[17].sinkt = true;
        for (; t < 12 * TAKT && !nass; t++) {
            if (!nass) x.sp[0].pos = x.plOrt(x.planken.p[17].o), x.sp[0].y = 0, x.planken.letzte[0] = 17;
            x.tick(NIX), sinkt += war(x, EA::PlSinkt), nass += war(x, EA::PlPlatsch);
        }
        PRUEFE(sinkt == 1 && nass == 1 && t > 2 * TAKT, "gesunken %d, nass %d nach %d Takten", sinkt, nass, t);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})  // Die Walze trägt nach hinten und wirft ab. Dagegen anlaufen geht immer
        for (bool laeuft : {false, true}) {
            Welt x = neu(1, st, 1);
            const auto& q = x.planken.p[18];
            PRUEFE(q.rollt > 0 && q.reihe == 1 && q.runde == 2, "keine Walze: %.1f", q.rollt);
            x.sp[0].pos = x.plOrt(q.o), x.sp[0].y = 0, x.planken.steht[0] = false;
            int nass = 0;
            float weit = 0;
            for (int t = 0; t < 5 * TAKT && !nass; t++) {
                E4 e{};
                if (laeuft) e[0].weg = {std::clamp((x.planken.p[18].o.x + 1.35f - x.plO(0).x) * 4, 0.f, 1.f), 0};
                x.tick(e), nass += war(x, EA::PlPlatsch);
                if (!nass) weit = x.plO(0).x - x.planken.p[18].o.x;
            }
            PRUEFE(nass == !laeuft && (laeuft ? weit > 1.2f : weit < -1.2f), "Stufe %d, läuft %d: nass %d, steht bei %.2f", int(st), laeuft, nass, weit);
        }
    {  // Knapp auf der Hinterkante gelandet und gleich weitergelaufen: Er fängt sich
        Welt x = neu(1, Stufe::Hardcore, 1);
        const auto& q = x.planken.p[18];
        x.sp[0].pos = x.plOrt(q.o - V2{q.halb.x + .3f, 0}), x.sp[0].y = 0, x.planken.steht[0] = false;
        int nass = 0;
        for (int t = 0; t < 2 * TAKT; t++) {
            E4 e{};
            if (t > 6) e[0].weg = {std::clamp((q.o.x + 1.35f - x.plO(0).x) * 4, 0.f, 1.f), 0};
            x.tick(e), nass += war(x, EA::PlPlatsch);
        }
        PRUEFE(!nass && x.plO(0).x > q.o.x + 1, "knapp gelandet: nass %d, x %.1f", nass, x.plO(0).x - q.o.x);
    }
    {  // Hinunter geht es schneller als hinauf, und aus dem Rennen gesprungen bleibt das Tempo
        float weit[2] = {};
        for (int rennt = 0; rennt < 2; rennt++) {
            Welt x = neu(1, Stufe::Mittel, 1);
            x.sp[0].pos = x.plOrt({-20, 0});
            int auf = 0, ab = 0;
            V2 von;
            for (int t = 0; t < 90 && !(ab && x.sp[0].z != SZ::Luft); t++) {
                E4 e{};
                e[0].weg = {1, 0}, e[0].renn = rennt, e[0].hoch = t >= 30;
                x.tick(e);
                if (x.sp[0].z != SZ::Luft) von = x.sp[0].pos;
                else (x.sp[0].vy > 0 ? auf : ab)++, weit[rennt] = laenge(x.sp[0].pos - von);
            }
            PRUEFE(auf > 14 && ab > 10 && ab < auf, "hinauf %d, hinunter %d Takte", auf, ab);
        }
        PRUEFE(weit[1] > weit[0] * 1.25f, "Sprung aus dem Gehen %.2f m, aus dem Rennen %.2f m", weit[0], weit[1]);
    }
    {  // Einer rührt sich nicht: Die Freunde holen ihn
        Welt x = neu(2, Stufe::Mittel, 1);
        int runde = 0;
        for (int t = 0; t < 60 * TAKT && !runde; t++) {
            E4 e{};
            e[0] = computerspieler(x, 0, 1);
            x.tick(e), runde += war(x, EA::PlRunde);
        }
        PRUEFE(runde == 1, "wartet ewig");
    }
    for (int n : {1, 2})  // Nur den Stick nach rechts halten: Es trägt niemanden hinüber
        for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer}) {
            Welt x = neu(n, st, 1);
            E4 e{};
            for (int i = 0; i < n; i++) e[size_t(i)].weg = {1, 0};
            int runde = 0;
            for (int t = 0; t < 60 * TAKT; t++) x.tick(e), runde += war(x, EA::PlRunde);
            PRUEFE(!runde, "Stufe %d zu %d: ohne Sprung weitergekommen", int(st), n);
        }
    {  // Oft springend hineingefallen: eine Reihe weiter, aber nicht hinüber. A springt auch
        Welt x = neu(1, Stufe::Leicht, 1);
        int nass = 0, hilfe = 0;
        for (int t = 0; t < 20 * TAKT && !hilfe; t++) {
            E4 e{};
            if (!x.planken.faellt[0] && x.sp[0].z != SZ::Luft) x.sp[0].pos = x.plOrt({PL_UFER - .3f, 7.4f});
            e[0].weg = {1, 0}, e[0].angriff = t % 2;
            x.tick(e);
            for (auto& q : x.ereignisse) nass += q.art == EA::PlPlatsch, hilfe += q.art == EA::PlPlatsch && q.nach.x > .5f;
        }
        for (int t = 0; t < 90; t++) x.tick(NIX);
        PRUEFE(hilfe == 1 && nass == 2 && x.plO(0).x > PL_UFER && x.plO(0).x < PL_UFER + 5, "nass %d, Hilfe %d, steht bei %.1f", nass, hilfe, x.plO(0).x);
    }
}
static void floss() {
    for (int seite : {-1, 0, 1}) {  // fährt dorthin, wohin der Stick zeigt. Es zählen nur die, die drücken
        Welt x = neu(3, Stufe::Leicht, 3);
        PRUEFE(x.flLaeuft() && x.spiel.runde == 1, "startet nicht");
        x.floss.dinge.clear();
        const float ab = x.floss.o.x;
        for (int t = 0; t < 2 * TAKT; t++) {
            E4 e{};
            e[1].weg = {0, float(seite)};
            x.tick(e);
        }
        PRUEFE(seite ? x.floss.o.z * float(seite) > 2.5f : std::fabs(x.floss.o.z) < .1f, "Seite %d: fährt nach %.1f", seite, x.floss.o.z);
        PRUEFE(x.floss.o.x > ab + 3, "kommt nicht voran: %.1f", x.floss.o.x - ab);
        const float da = x.floss.o.z;
        for (int t = 0; t < TAKT; t++) x.tick(NIX);
        PRUEFE(std::fabs(x.floss.o.z - da) < 1.f, "losgelassen rutscht es noch %.1f m", x.floss.o.z - da);
        for (int i = 0; i < 3; i++) PRUEFE(std::fabs(x.sp[size_t(i)].pos.x - x.flOrt(x.floss.o).x) < FL_HX, "%d ist nicht mehr an Bord", i);
    }
    {  // Die Vorschau stimmt: Dort ist es eine Sekunde später
        Welt x = neu(1, Stufe::Mittel, 3);
        x.floss.dinge.clear();
        E4 e{};
        e[0].weg = {0, -1};
        for (int t = 0; t < 90; t++) x.tick(t < 70 ? NIX : e);
        const V2 soll = x.flWeg(1);
        for (int t = 0; t < TAKT; t++) x.tick(e);
        PRUEFE(laenge(x.floss.o - soll) < .4f, "Vorschau %.1f %.1f, dort ist es %.1f %.1f", soll.x, soll.z, x.floss.o.x, x.floss.o.z);
    }
    {  // Rums am Felsen, kein Herz weg. Glocke gesammelt
        Welt x = neu(1, Stufe::Mittel, 3);
        auto& s = x.floss;
        FlDing f, g;
        f.o = s.o + V2{10, 0}, g.art = 1, g.o = s.o + V2{6, 0};
        s.dinge = {f, g};
        const int voll = x.sp[0].leben;
        int rums = 0, glocke = 0;
        for (int t = 0; t < 4 * TAKT; t++) x.tick(NIX), rums += war(x, EA::FlRumst), glocke += war(x, EA::FlGlocke);
        PRUEFE(rums == 1 && glocke == 1 && x.sp[0].leben == voll, "Rums %d, Glocke %d", rums, glocke);
    }
    for (bool haut : {true, false}) {  // Krabbe: lenkt nicht, A wirft sie hinunter, sonst klaut sie eine Glocke
        Welt x = neu(1, Stufe::Mittel, 3);
        auto& s = x.floss;
        s.dinge.clear();
        s.krabbe[0].z = 2, s.krabbe[0].o = {0, 1.9f}, s.glocken = 5;
        x.sp[0].pos = x.flOrt(s.o);
        for (int t = 0; t < TAKT; t++) x.tick(NIX);
        PRUEFE(std::fabs(s.o.z) < .1f, "Krabbe lenkt: %.2f", s.o.z);
        int weg = 0, klaut = 0;
        for (int t = 0; t < 7 * TAKT; t++) {
            E4 e{};
            if (haut) e[0] = computerspieler(x, 0, 1);
            x.tick(e), weg += war(x, EA::FlKrabbeWeg), klaut += war(x, EA::FlKrabbeKlaut);
        }
        PRUEFE(weg == haut && klaut == !haut && s.glocken == 5 - !haut, "haut %d: weg %d, klaut %d, Glocken %d", haut, weg, klaut, s.glocken);
    }
    {  // Niemand lenkt: Der Abschnitt beginnt von vorn und wird leichter
        Welt x = neu(1, Stufe::Hardcore, 3);
        int nochmal = 0;
        for (int t = 0; t < 120 * TAKT && nochmal < 2; t++) {
            x.sp[0].pos.z = x.flOrt(x.floss.o).z;
            x.sp[0].regt = x.takt, x.tick(NIX), nochmal += war(x, EA::FlNochmal);
        }
        PRUEFE(nochmal == 2 && x.floss.versuch == 2 && x.spiel.runde == 1, "%d-mal, Versuch %d, Runde %d", nochmal, x.floss.versuch, x.spiel.runde);
    }
    for (int n : {2, 4}) {  // Ein Computerfreund bringt es an Land, auch wenn die Menschen nichts tun
        Welt x = neu(n, Stufe::Mittel, 3);
        x.sp[0].computer = true;
        int da = 0;
        for (int t = 0; t < 300 * TAKT && !da; t++) {
            E4 e{};
            e[0] = computerspieler(x, 0, .6f);
            x.tick(e), da += war(x, EA::FlWelle);
        }
        PRUEFE(da, "%d Helden: Der Computerfreund allein bringt das Floß nicht an Land", n);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer})  // Nichtstun bringt das Floß nicht an Land
        for (uint32_t saat : {1u, 2u, 3u}) {
            Welt x = neu(1, st, 3, saat);
            int gelandet = 0;
            for (int t = 0; t < 180 * TAKT; t++) x.tick(NIX), gelandet += war(x, EA::FlWelle);
            PRUEFE(!gelandet, "Stufe %d, Saat %u: von selbst angekommen", int(st), saat);
        }
}
// Der Weg zu allen Glocken: Wer ihm folgt und unter den Ballons springt, bekommt jede und stößt nirgends an. Auf Leicht reicht dafür halber Druck am Stick
static void flossWeg() {
    constexpr float DRUCK[STUFEN] = {.55f, .7f, .85f, 1.f};
    for (int st = 0; st < STUFEN; st++)
        for (int n : {1, 2, 4})
            for (uint32_t saat = 1; saat <= 6; saat++) {
                Welt x = neu(n, Stufe(st), 3, saat);
                int rums = 0, geholt = 0, hoch = 0, alle = x.floss.alle, sprung = 0;
                for (int t = 0; t < 200 * TAKT && x.flLaeuft() && !x.floss.fertig; t++) {
                    auto& s = x.floss;
                    for (auto& k : s.krabbe) k.z = 0;
                    E4 e{};
                    const float soll = x.flSpur(s.o.x + s.tempo * .45f), lenkt = std::clamp((soll - s.o.z) * 1.4f - s.quer * .3f, -1.f, 1.f) * DRUCK[st];
                    for (int i = 0; i < n; i++) e[size_t(i)].weg = {0, std::fabs(lenkt) < .25f ? 0 : lenkt * .8f};
                    for (auto& d : s.dinge)
                        if (d.art == 3 && !d.weg && d.o.x > s.o.x - FL_HX && d.o.x < s.o.x + 11) {  // Held 0 sieht den Ballon kommen, stellt sich vorn hin und springt, einmal je Landung
                            const V2 q = x.flOrt(d.o) - x.sp[0].pos, hin = q - V2{s.tempo * .3f, 0};
                            e[0].weg = laenge(hin) > .3f ? norm(hin) * std::min(1.f, laenge(hin)) : V2{};
                            if (std::fabs(d.o.z - s.o.z) > 1.5f || d.o.x > s.o.x + FL_HX + 1) e[0].weg.z = e[1].weg.z = n > 1 ? e[1].weg.z : std::fabs(lenkt) < .25f ? 0 : lenkt * .8f;  // allein lenkt er vorher noch
                            e[0].hoch = x.sp[0].y > .02f ? x.sp[0].vy > 0 : laenge(q) < 1.1f && ++sprung % 3 == 0;
                            break;
                        }
                    x.tick(e);
                    rums += war(x, EA::FlRumst);
                    for (auto& q : x.ereignisse) geholt += q.art == EA::FlGlocke, hoch += q.art == EA::FlGlocke && q.nach.x > 0;
                }
                if (geholt < alle && getenv("SPUR"))
                    for (auto& d : x.floss.dinge)
                        if ((d.art == 1 || d.art == 3) && !d.weg) printf("    übrig: Art %d bei x %.1f z %.1f, Weg dort %.1f\n", d.art, d.o.x, d.o.z, x.flSpur(d.o.x));
                PRUEFE(!rums && geholt == alle && hoch >= 4 && alle >= 24 && x.floss.fertig, "Stufe %d, %d Helden, Saat %u: %d Rumser, %d von %d Glocken, %d aus der Luft", st, n, saat, rums, geholt, alle, hoch);
                if (saat == 1) printf("  Floßweg Stufe %d, %d Helden: %d Glocken, %d davon hoch, %d Felsgruppen\n", st, n, alle, hoch, int(std::count_if(x.floss.dinge.begin(), x.floss.dinge.end(), [](auto& d) { return !d.art; })));
            }
}
int main(int c, char** v) {
    const float wie = getenv("KOENNEN") ? float(atof(getenv("KOENNEN"))) : .7f;
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-5-1.json"), "5-1");
    PRUEFE(plan.kampf[1].spiel == SA::Planken && plan.kampf[3].spiel == SA::Floss && plan.strand, "Leveldatei");
    flut(), tiere(), planken(), floss(), flossWeg();
    freunde = true;
    for (int platz : {1, 3}) {  // zu Ende spielen, alle stehen danach am Ausgang
        puts(platz == 1 ? "Plankenhüpfen: Sekunden, ins Wasser, Zeit um" : "Floßfahrt: Sekunden, Rumser, noch einmal, Glocken, Krabben hinunter");
        for (int st = 0; st < STUFEN; st++)
            for (int n = 1; n <= 4; n++) {
                float zeit = 0, a = 0, b = 0, g = 0, k = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = neu(n, Stufe(st), platz, uint32_t(11 + r * 7));
                    std::array<int, 4> voll{};
                    for (int i = 0; i < n; i++) voll[size_t(i)] = x.sp[size_t(i)].leben;
                    int t = 0;
                    for (; t < 500 * TAKT && x.kampf == platz && !x.gewonnen; t++) {
                        x.tick(alle(x, wie));
                        if (getenv("SPUR") && platz == 1)  // wo geht es daneben?
                            for (auto& e : x.ereignisse)
                                if (e.art == EA::PlPlatsch) printf("    %d s: Held %d, Strecke %d, x %.1f z %.1f, zuletzt auf %d\n", t / TAKT, int(e.wert), x.spiel.runde, std::fmod((e.pos - x.plOrt({})).x, PL_RUNDE), (e.pos - x.plOrt({})).z, x.planken.letzte[size_t(e.wert)]);
                        a += float(war(x, platz == 1 ? EA::PlPlatsch : EA::FlRumst)), b += float(war(x, platz == 1 ? EA::PlNochmal : EA::FlNochmal));
                        g += float(war(x, EA::FlGlocke)), k += float(war(x, EA::FlKrabbeWeg));
                        if (platz == 3 && x.flLaeuft())
                            for (int i = 0; i < n; i++) PRUEFE(std::fabs(x.sp[size_t(i)].pos.x - x.flOrt(x.floss.o).x) < FL_HX + .1f, "%d über Bord", i);
                    }
                    PRUEFE(t < 500 * TAKT, "Platz %d, Stufe %d, %d Helden: hängt in Runde %d", platz, st, n, x.spiel.runde);
                    for (int i = 0; i < n; i++) PRUEFE(x.sp[size_t(i)].leben >= voll[size_t(i)], "Herz verloren");
                    zeit += float(t) / TAKT;
                }
                const float m = 1.f / float(runden);
                if (platz == 1)
                    printf("  Stufe %d, %d Helden: %4.0f s  %4.1f  %3.1f\n", st, n, zeit * m, a * m, b * m);
                else
                    printf("  Stufe %d, %d Helden: %4.0f s  %4.1f  %3.1f  %4.1f  %4.1f\n", st, n, zeit * m, a * m, b * m, g * m, k * m);
            }
    }
    printf("Strand: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
