// 5-2 „Flaschenpost": Strandgut bergen, Schatztauchen und die Computerspieler darin.
// Aufruf: test_tiefe [Runden]. Gibt Dauer und Fehlversuche der zwei Spiele je Stufe und Spielerzahl aus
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
static bool freunde = false;
constexpr int GUT = 0, TIEF = 2;  // Kampfplätze
static Welt neu(int n, Stufe st, int platz, uint32_t saat = 5) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = freunde;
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
static SgStueck stueck(int art, V2 o) {
    SgStueck q;
    q.art = art, q.z = 2, q.o = o;
    return q;
}
static void strandgut() {
    {  // Y nimmt, A wirft in den Karren, danach kommt die nächste Runde
        Welt x = neu(1, Stufe::Leicht, GUT);
        auto& s = x.strandgut;
        auto& p = x.sp[0];
        PRUEFE(x.sgLaeuft() && x.spiel.runde == 1 && s.st.size() == 5, "startet nicht: %zu Stücke", s.st.size());
        s.st = {stueck(0, {3, 2})};
        p.pos = x.sgOrt({3, 3});
        PRUEFE(x.sgBei(0) == 0, "kein Stück in der Nähe");
        E4 e{};
        e[0].hilf = true;
        int nimmt = 0, wirft = 0, drin = 0, runde = 0;
        x.tick(e), nimmt += war(x, EA::SgNimmt);
        PRUEFE(nimmt == 1 && s.traegt[0] == 0, "nicht genommen");
        for (int t = 0; t < 14; t++) x.tick(NIX);
        const V2 weg = SG_KARREN - (p.pos - x.feldMitte());
        p.blick = norm(weg);
        e = E4{}, e[0].angriff = true;
        for (int t = 0; t < 300 && !runde; t++) x.tick(t < 3 ? e : NIX), wirft += war(x, EA::SgWirft), drin += war(x, EA::SgDrin), runde += war(x, EA::SgRunde);
        PRUEFE(wirft == 1 && drin == 1 && runde == 1 && x.spiel.runde == 2, "geworfen %d, drin %d, Runde %d", wirft, drin, x.spiel.runde);
        PRUEFE(!s.krabbe[0].z, "die Krabbe ist zu früh da");
    }
    for (bool hilft : {false, true}) {  // Schweres ist allein langsam und zu zweit schnell
        Welt x = neu(2, Stufe::Leicht, GUT);
        auto& s = x.strandgut;
        s.st = {stueck(3, {-9, 4}), stueck(0, {12, 4})};
        s.traegt[0] = 0, s.st[0].z = 3;
        x.sp[0].pos = x.sgOrt({-9, 4}), x.sp[1].pos = x.sgOrt({10, 6});
        for (int t = 0; t < TAKT; t++) {
            E4 e{};
            e[0].weg = {1, 0};
            if (hilft) x.sp[1].pos = x.sp[0].pos + V2{0, 1.3f};
            x.tick(e);
        }
        const float weit = x.sp[0].pos.x - x.sgOrt({-9, 4}).x;
        PRUEFE(hilft ? weit > 3 : weit > 1 && weit < 2.8f, "Hilfe %d: %.1f m in einer Sekunde", hilft, weit);
    }
    {  // Mit Schwerem springt keiner, aber der Druck bekommt eine Antwort. Mit Leichtem geht es
        for (int art : {0, 3}) {
            Welt x = neu(1, Stufe::Leicht, GUT);
            x.strandgut.st = {stueck(art, {-9, 4})}, x.strandgut.traegt[0] = 0, x.strandgut.st[0].z = 3;
            x.sp[0].pos = x.sgOrt({-9, 4});
            int schwer = 0;
            float hoch = 0;
            for (int t = 0; t < 20; t++) {
                E4 e{};
                e[0].hoch = t < 4;
                x.tick(e), schwer += war(x, EA::EiSchwer), hoch = std::max(hoch, x.sp[0].y);
            }
            PRUEFE(art ? schwer == 1 && hoch < .1f : !schwer && hoch > .4f, "Art %d: %d-mal zu schwer, %.1f hoch", art, schwer, hoch);
        }
    }
    {  // Die Welle nimmt es einem aus der Hand, holt Liegendes, und alles kommt wieder. Kein Herz weg
        Welt x = neu(1, Stufe::Leicht, GUT);
        auto& s = x.strandgut;
        s.st = {stueck(1, {-6, -3}), stueck(2, {5, -4})};
        s.traegt[0] = 0, s.st[0].z = 3;
        x.sp[0].pos = x.sgOrt({-6, -3});
        const int voll = x.sp[0].leben;
        int spuelt = 0, da = 0;
        for (int t = 0; t < x.flutRunde() + 200; t++) x.tick(NIX), spuelt += war(x, EA::SgSpuelt), da += war(x, EA::SgAnspuelt);
        PRUEFE(spuelt == 2 && da == 2 && s.traegt[0] < 0 && x.sp[0].leben == voll, "weg %d, wieder da %d, Leben %d von %d", spuelt, da, x.sp[0].leben, voll);
        PRUEFE(s.st.size() == 2 && s.hat == 0, "etwas ging verloren");
    }
    {  // Zuwerfen
        Welt x = neu(2, Stufe::Leicht, GUT);
        auto& s = x.strandgut;
        s.st = {stueck(0, {-10, 4}), stueck(1, {12, 4})};
        s.traegt[0] = 0, s.st[0].z = 3, s.seit[0] = 30;
        x.sp[0].pos = x.sgOrt({-10, 4}), x.sp[1].pos = x.sgOrt({-10, 9}), x.sp[0].blick = {0, 1};
        int faengt = 0;
        for (int t = 0; t < 60; t++) {
            E4 e{};
            e[0].angriff = t < 3;
            x.tick(e), faengt += war(x, EA::SgFaengt);
        }
        PRUEFE(faengt == 1 && s.traegt[1] == 0, "Freund fängt nicht");
    }
    {  // Krabbe zieht ein Stück fort, ein Schlag verjagt sie
        Welt x = neu(1, Stufe::Leicht, GUT);
        auto& s = x.strandgut;
        s.st = {stueck(0, {4, 1.5f}), stueck(1, {-8, 4})};
        s.krabbe[0].z = 1, s.krabbe[0].o = {6, 1.5f};
        x.sp[0].pos = x.sgOrt({4, 6});
        int hat = 0, weg = 0;
        for (int t = 0; t < 400 && !weg; t++) {
            E4 e{};
            if (hat) e[0].weg = norm(x.sgOrt(s.krabbe[0].o) - x.sp[0].pos), e[0].angriff = t % 24 < 4;
            x.tick(e), hat += war(x, EA::SgKrabbeHat), weg += war(x, EA::SgKrabbeWeg);
        }
        PRUEFE(hat == 1 && weg == 1, "Krabbe hat %d, weg %d", hat, weg);
    }
    {  // Niemand rührt sich: auf Leicht läuft es ewig, sonst beginnt die Runde neu und wird kleiner
        for (Stufe st : {Stufe::Leicht, Stufe::Hardcore}) {
            Welt x = neu(1, st, GUT);
            const size_t zuerst = x.strandgut.st.size();
            int nochmal = 0;
            for (int t = 0; t < 90 * TAKT; t++) x.sp[0].regt = x.takt, x.tick(NIX), nochmal += war(x, EA::SgNochmal);  // kleiner nur, wenn jemand etwas drückt
            PRUEFE(st == Stufe::Leicht ? nochmal == 0 : nochmal > 0 && x.strandgut.st.size() < zuerst, "Stufe %d: %d-mal", int(st), nochmal);
        }
    }
}
static void tauchen() {
    {  // Luft geht aus, dann treibt man als Blase zum Korb und atmet wieder. Kein Herz weg
        Welt x = neu(1, Stufe::Mittel, TIEF);
        auto& s = x.tauchen;
        PRUEFE(x.taLaeuft() && x.spiel.runde == 1 && s.luft[0] > .9f, "startet nicht");
        const int voll = x.sp[0].leben;
        x.sp[0].pos = x.taOrt({13, 9});
        s.luft[0] = .31f, s.traegt[0] = 1;
        int knapp = 0, schlapp = 0, auf = 0, faellt = 0;
        for (int t = 0; t < 25 * TAKT && !auf; t++) {
            s.blasen.clear();
            x.tick(NIX), knapp += war(x, EA::TaKnapp), schlapp += war(x, EA::TaSchlapp), auf += war(x, EA::TaGerettet), faellt += war(x, EA::TaFaellt);
        }
        PRUEFE(knapp == 1 && schlapp == 1 && auf == 1 && faellt == 1 && x.sp[0].leben == voll, "knapp %d, schlapp %d, wieder da %d, fallen gelassen %d", knapp, schlapp, auf, faellt);
        for (int k = 0; k < WEG_DAUER; k++) s.blasen.clear(), x.tick(NIX);
        PRUEFE(laenge(x.sp[0].pos - x.feldMitte()) < 4.5f && x.sp[0].schutz > 0 && !x.fort(0), "taucht nicht blinkend beim Korb auf");
    }
    {  // Wer nah beieinander ist, teilt. Allein nicht
        for (bool nah : {false, true}) {
            Welt x = neu(2, Stufe::Leicht, TIEF);
            auto& s = x.tauchen;
            s.luft = {1, .3f, 1, 1};
            for (int t = 0; t < 2 * TAKT; t++) {
                s.blasen.clear();
                x.sp[0].pos = x.taOrt({-3, 0}), x.sp[1].pos = x.taOrt({nah ? -1.5f : 6, 0});
                x.tick(NIX);
            }
            PRUEFE(nah ? std::fabs(s.luft[0] - s.luft[1]) < .1f && s.luft[1] > .5f : s.luft[1] < .3f, "nah %d: %.2f und %.2f", nah, s.luft[0], s.luft[1]);
        }
    }
    {  // B etwas zu früh zählt gleich danach, viel zu früh nicht. A ohne Blase rudert nur
        for (int zuFrueh : {10, 30}) {
            Welt x = neu(1, Stufe::Leicht, TIEF);
            int n = 0;
            for (int t = 0; t < 80; t++) {
                E4 e{};
                e[0].hoch = t < 3 || (t >= 46 - zuFrueh && t < 49 - zuFrueh);
                x.tick(e), n += war(x, EA::TaStoss);
            }
            PRUEFE(n == (zuFrueh == 10 ? 2 : 1), "%d Takte zu früh: %d Stöße", zuFrueh, n);
        }
        Welt x = neu(1, Stufe::Leicht, TIEF);
        x.tauchen.blasen.clear();
        E4 e{};
        e[0].angriff = true;
        x.tick(e);
        const auto q = std::find_if(x.ereignisse.begin(), x.ereignisse.end(), [](auto& a) { return a.art == EA::TaStupst; });
        PRUEFE(q != x.ereignisse.end() && q->nach.x < -1.5f, "A ohne Blase bleibt ohne Antwort");
    }
    {  // Blase zum Freund stupsen, auch wenn er schon ohne Luft treibt
        Welt x = neu(2, Stufe::Leicht, TIEF);
        auto& s = x.tauchen;
        for (auto& l : s.loch) l = 9999;
        s.luft = {1, .2f, 1, 1};
        x.sp[0].pos = x.taOrt({-8, 0}), x.sp[1].pos = x.taOrt({0, 5});
        TaBlase b;
        b.o = {-7, 0}, b.t = 40;
        s.blasen = {b};
        int stups = 0, atmet = 0;
        for (int t = 0; t < 4 * TAKT && !atmet; t++) {
            E4 e{};
            e[0].angriff = t < 3;
            x.tick(e), stups += war(x, EA::TaStupst), atmet += war(x, EA::TaAtmet);
        }
        PRUEFE(stups == 1 && atmet == 1 && s.luft[1] > .8f, "gestupst %d, geatmet %d, Luft %.2f", stups, atmet, s.luft[1]);
    }
    {  // Muschel: zu gibt sie nichts, offen schon. Danach zum Korb
        Welt x = neu(1, Stufe::Leicht, TIEF);
        auto& s = x.tauchen;
        auto& m = s.muschel[2];
        m.t = 0;
        x.sp[0].pos = x.taOrt(m.o);
        int nimmt = 0, drin = 0;
        for (int t = 0; t < 120; t++) x.tick(NIX), nimmt += war(x, EA::TaNimmt);
        PRUEFE(nimmt == 0, "nimmt aus der zuen Muschel");
        for (int t = 0; t < 320; t++) s.luft[0] = 1, x.tick(NIX), nimmt += war(x, EA::TaNimmt);
        PRUEFE(nimmt == 1 && m.leer, "nimmt nicht");
        for (int t = 0; t < 6 * TAKT && !drin; t++) {
            E4 e{};
            e[0].weg = norm(x.feldMitte() - x.sp[0].pos);
            x.tick(e), drin += war(x, EA::TaDrin);
        }
        PRUEFE(drin == 1 && s.hat >= 1, "nicht abgegeben");
    }
    {  // Schwimmstoß trägt weit, Qualle kitzelt und lässt fallen
        Welt x = neu(1, Stufe::Leicht, TIEF);
        auto& s = x.tauchen;
        x.sp[0].pos = x.taOrt({-10, 0}), x.sp[0].blick = {1, 0};
        for (int t = 0; t < TAKT; t++) {
            E4 e{};
            e[0].hoch = t < 3;
            x.tick(e);
        }
        const float weit = x.sp[0].pos.x - x.taOrt({-10, 0}).x;
        PRUEFE(weit > 1.4f && weit < 4, "Stoß trägt %.1f m", weit);
        s.qualle[0].da = true, s.qualle[0].heim = {0, 0}, s.traegt[0] = 2, s.seit[0] = 0;
        int kitzelt = 0;
        for (int t = 0; t < 20 * TAKT && !kitzelt; t++) x.sp[0].pos = x.taOrt(s.qualle[0].o), s.luft[0] = 1, s.traegt[0] = 2, x.tick(NIX), kitzelt += war(x, EA::TaKitzelt);
        PRUEFE(kitzelt == 1 && s.traegt[0] < 0, "kitzelt nicht");
    }
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-5-2.json"), "5-2");
    PRUEFE(plan.kampf[GUT].spiel == SA::Strandgut && plan.kampf[TIEF].spiel == SA::Tauchen && plan.strand, "Leveldatei");
    strandgut(), tauchen();
    freunde = true;
    for (int platz : {GUT, TIEF}) {
        puts(platz == GUT ? "Strandgut: Sekunden, noch einmal, weggespült, Krabben verjagt, gefangen" : "Tauchen: Sekunden, noch einmal, ohne Luft, vom Freund gerettet, Schätze");
        for (float k : {.7f, .25f})
            for (int st = 0; st < STUFEN; st++)
                for (int n = 1; n <= 4; n++) {
                    float zeit = 0;
                    std::array<float, 4> z{};
                    for (int r = 0; r < runden; r++) {
                        Welt x = neu(n, Stufe(st), platz, uint32_t(11 + r * 7));
                        std::array<int, 4> voll{};
                        for (int i = 0; i < n; i++) voll[size_t(i)] = x.sp[size_t(i)].leben;
                        int t = 0;
                        for (; t < 600 * TAKT && x.kampf == platz && !x.gewonnen; t++) {
                            x.tick(alle(x, k));
                            const std::array<EA, 4> was = platz == GUT ? std::array<EA, 4>{EA::SgNochmal, EA::SgSpuelt, EA::SgKrabbeWeg, EA::SgFaengt} : std::array<EA, 4>{EA::TaNochmal, EA::TaSchlapp, EA::TaGerettet, EA::TaDrin};
                            for (size_t q = 0; q < 4; q++) z[q] += float(war(x, was[q]));
                        }
                        PRUEFE(t < 600 * TAKT, "Platz %d, Stufe %d, %d Helden, Können %.2f: hängt in Runde %d", platz, st, n, k, x.spiel.runde);
                        for (int i = 0; i < n; i++) PRUEFE(x.sp[size_t(i)].leben >= voll[size_t(i)], "Herz verloren");
                        zeit += float(t) / TAKT;
                    }
                    const float m = 1.f / float(runden);
                    printf("  Können %.2f, Stufe %d, %d Helden: %4.0f s  %4.1f  %4.1f  %4.1f  %4.1f\n", k, st, n, zeit * m, z[0] * m, z[1] * m, z[2] * m, z[3] * m);
                }
    }
    printf("Tiefe: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
