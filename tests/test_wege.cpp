// Drei Wege der Arena: Punkte nach jeder Welle und was jede dritte Stufe bringt. Plan: docs/WEGE.md
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d  %s\n", __LINE__, #b)))
using E4 = std::array<Eingabe, 4>;
static Werte w;
static LevelPlan p;
static std::string lies(const char* n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
// Mitten auf der ersten Karte, keine Gegner, keine Welle
static Welt leer(std::array<int, 4> h, Stufe st = Stufe::Mittel) {
    Welt x;
    x.starteLevel(w, p, st, h, 7);
    for (int t = 0; t < 900 && x.kampf != 0; t++) {
        for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = V2{p.kampf[0].f.a.x + 4.f, -1.5f + i};
        x.tick({});
    }
    x.warteschlange.clear(), x.starke.clear(), x.wellenPause = 1 << 28;
    for (auto& g : x.ge) g.lebt = false;
    const V2 m = p.kampf[0].f.mitte();
    for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = m + V2{-4, -3.f + 2 * i}, x.sp[size_t(i)].blick = {1, 0};
    x.sp[0].pos = m;
    return x;
}
static int setze(Welt& x, V2 da, Art a = Art::Knochling, int leben = 200) {
    const int g = x.erzeuge(a, x.sp[0].pos + da);
    x.ge[size_t(g)].leben = x.ge[size_t(g)].maxLeben = leben, x.ge[size_t(g)].z = GZ::Betaeubt, x.ge[size_t(g)].dauer = 9999;
    return g;
}
static std::map<int, int> lauf(Welt& x, int takte, auto f) {
    std::map<int, int> kam;
    for (int t = 0; t < takte; t++) {
        E4 e{};
        f(t, e);
        x.tick(e);
        for (auto& q : x.ereignisse)
            if (q.art == EA::Pfad) kam[int(q.nach.x)]++;
    }
    return kam;
}
static int weh(const Welt& x) {
    int n = 0;
    for (auto& g : x.ge)
        if (g.maxLeben == 200) n += 200 - g.leben;
    return n;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-A.json"), "A");
    {  // nach der Welle, nicht mitten im Kampf: jeder einen Punkt, was man will. Volles wird übersprungen
        Welt x;
        x.starteLevel(w, p, Stufe::Leicht, {0, 1, -1, -1}, 3);
        for (int welle = 1; welle <= 3; welle++) {
            for (int t = 0; t < 4000 && !x.wahlZeit; t++) {
                if (x.kampf < 0) x.sp[0].pos = p.kampf[0].f.mitte();
                if (x.kampf >= 0 && !x.wellenPause && x.warteschlange.size() < 900) x.warteschlange.clear(), x.starke.clear();
                if (x.kampf >= 0 && !x.wellenPause)
                    for (auto& g : x.ge) g.lebt = false;
                PRUEFE(x.offen == 0);
                x.tick({});
            }
            PRUEFE(x.wahlZeit > 0 && x.offen == 1 && x.gegnerzahl() == 0);
            for (int t = 0; t < 200 && x.wahlZeit; t++) {
                E4 e{};
                e[0].kreuz = welle == 2 && t == 5 ? 2 : -1, e[0].ok = t > 40 && t % 2, e[1].ok = t > 60 && t % 2;
                x.tick(e);
            }
            PRUEFE(!x.wahlZeit && x.sp[0].pfad[0] + x.sp[0].pfad[1] == welle && x.sp[1].pfad[0] == welle);
        }
        PRUEFE(x.sp[0].pfad[1] == 1 && x.teamStufe == 1);
    }
    {  // Verteilen und Setzen, Schutz gibt Herzen
        Welt x = leer({0, 1, 2, 3});
        const int herzen = x.sp[0].maxLeben;
        x.pfadSetzen(0, {0, 0, 12});
        PRUEFE(x.sp[0].maxLeben == herzen + 12 && x.sp[0].huelle && x.sp[0].leben == x.sp[0].maxLeben);
        x.pfadSetzen(0, {12, 0, 0});
        PRUEFE(x.sp[0].maxLeben == herzen && !x.sp[0].huelle);
        x.pfadVerteilen(1, 99);
        PRUEFE((x.sp[1].pfad == std::array{12, 12, 12}) && x.pfadRat(1) == -1);
    }
    for (int held = 0; held < HELDEN; held++) {  // Angriff und Spezial machen mehr Schaden, jeder Held zeigt den dritten Schlag und den Meisterschlag
        std::array<int, 3> schlaege{}, laden{}, x_{};
        for (int s = 0; s < 3; s++) {
            const std::array<int, 3> weg = s == 0 ? std::array{0, 0, 0} : s == 1 ? std::array{6, 6, 0} : std::array{12, 12, 0};
            {
                Welt x = leer({held, -1, -1, -1});
                x.pfadSetzen(0, weg);
                for (V2 q : {V2{1.5f, 0}, {2.2f, .8f}, {2.2f, -.8f}}) setze(x, q);
                const V2 o = x.sp[0].pos;
                auto kam = lauf(x, 420, [&](int t, E4& e) { x.sp[0].pos = o, x.sp[0].blick = {1, 0}, e[0].angriff = t % 12 < 3; });
                schlaege[size_t(s)] = weh(x);
                PRUEFE((kam[int(Kann::Dritter)] > 0) == (s > 0));
            }
            {
                Welt x = leer({held, -1, -1, -1});
                x.pfadSetzen(0, weg);
                for (V2 q : {V2{1.7f, 0}, {2.4f, 1.f}, {2.4f, -1.f}}) setze(x, q);
                const V2 o = x.sp[0].pos;
                auto kam = lauf(x, 260, [&](int t, E4& e) { x.sp[0].pos = o, x.sp[0].blick = {1, 0}, e[0].angriff = t < 120; });
                laden[size_t(s)] = weh(x);
                PRUEFE((kam[int(Kann::Meister)] > 0) == (s == 2));
            }
            {
                Welt x = leer({held, -1, -1, -1});
                x.pfadSetzen(0, weg), x.sp[0].energie = 100;
                for (V2 q : {V2{1.5f, 0}, {2.2f, .8f}, {2.2f, -.8f}}) setze(x, q);
                auto kam = lauf(x, 330, [&](int t, E4& e) { e[0].spezial = t == 0 || t == 200 || t == 250; });
                x_[size_t(s)] = weh(x);
                PRUEFE((kam[int(Kann::Rueckenwind)] > 0) == (s > 0) && (kam[int(Kann::Echo)] > 0) == (s == 2) && (kam[int(Kann::Geschenkt)] > 0) == (s == 2));
            }
        }
        printf("Held %d: Schläge %d / %d / %d, geladen %d / %d / %d, Spezial %d / %d / %d\n", held, schlaege[0], schlaege[1], schlaege[2], laden[0], laden[1], laden[2], x_[0], x_[1], x_[2]);
        PRUEFE(schlaege[1] > schlaege[0] && schlaege[2] > schlaege[1] && laden[2] > laden[0] * 3 / 2 && x_[1] > x_[0] && x_[2] > x_[1]);
    }
    {  // Glut: aufgeladen brennt nach, erst ab Stufe 9
        for (int s : {6, 9}) {
            Welt x = leer({0, -1, -1, -1});
            x.pfadSetzen(0, {s, 0, 0});
            const int g = setze(x, {1.5f, 0});
            bool brennt = false;
            lauf(x, 160, [&](int t, E4& e) { e[0].angriff = t < 100, brennt |= x.ge[size_t(g)].brand > 0; });
            PRUEFE(brennt == (s == 9));
        }
    }
    {  // Eine einzelne Ladung löst keine Kombi mit sich selbst aus, das können nur die Freunde. Auch der Boss brennt, und Klappers kurzer Kegelkopf zählt als Angriff
        for (int held = 0; held < HELDEN; held++)
            for (int wahl = 0; wahl < 3; wahl++) {
                Welt x = leer({held, -1, -1, -1});
                x.sp[0].gelernt = true, x.sp[0].wahl = wahl, x.pfadSetzen(0, {12, 0, 0});
                const int g = setze(x, {1.5f, 0});
                bool brennt = false, kombi = false;
                int eis = 0;
                const V2 o = x.sp[0].pos;
                lauf(x, 130, [&](int t, E4& e) {
                    if (t < 95) x.sp[0].pos = o, x.sp[0].blick = {1, 0};
                    e[0].angriff = t > 2 && t < 90;
                    for (auto& q : x.ereignisse) kombi |= q.art == EA::Kombi && t > 90;
                    brennt |= x.ge[size_t(g)].brand > 0, eis = std::max(eis, x.ge[size_t(g)].eis);
                });
                const bool frost = held == 1 && wahl == EIS;
                if (kombi || (!brennt && !frost && held != 3)) printf("Held %d Waffe %d: brennt %d Kombi %d Eis %d\n", held, wahl, brennt, kombi, eis);
                PRUEFE(!kombi || (held == 1 && wahl == FEUER));
                PRUEFE(frost ? eis > int(x.w.k.eis_dauer) : brennt || held == 3);
            }
    }
    {  // Der Freund macht aus der Glut die Kombi
        Welt x = leer({4, 0, -1, -1});
        x.pfadSetzen(0, {9, 0, 0});
        const int g = setze(x, {1.5f, 0});
        const V2 o = x.sp[0].pos;
        bool kombi = false;
        lauf(x, 220, [&](int t, E4& e) {
            x.sp[0].pos = o, x.sp[0].blick = {1, 0}, x.sp[1].pos = o + V2{3, 0}, x.sp[1].blick = {-1, 0}, x.ge[size_t(g)].pos = o + V2{1.6f, 0};
            if (t < 110) x.ge[size_t(g)].kombiPause = 0;  // sonst zählt noch der erste Treffer
            e[0].angriff = t > 2 && t < 90, e[1].angriff = x.ge[size_t(g)].glut && t % 10 < 4;
            for (auto& q : x.ereignisse) kombi |= q.art == EA::Kombi && Ko(int(q.wert)) == Ko::Funkenflug;
        });
        PRUEFE(kombi);
    }
    {  // Flatterling: ein geladener Pfeil holt ihn mit Glut genauso herunter wie ohne
        int liegt[2]{};
        for (int s = 0; s < 2; s++) {
            Welt x = leer({2, -1, -1, -1});
            x.pfadSetzen(0, {s * 9, 0, 0});
            const int g = setze(x, {3, 0}, Art::Flatterling);
            x.ge[size_t(g)].z = GZ::Laeuft;
            const V2 o = x.sp[0].pos, da = x.ge[size_t(g)].pos;
            lauf(x, 170, [&](int t, E4& e) {
                x.sp[0].pos = o, x.sp[0].blick = {1, 0}, x.sp[0].schutz = 9;
                if (x.ge[size_t(g)].z != GZ::Betaeubt) x.ge[size_t(g)].pos = da;
                e[0].angriff = t > 2 && t < 100, liegt[s] += x.ge[size_t(g)].z == GZ::Betaeubt;
            });
        }
        printf("Flatterling liegt %d Takte ohne, %d mit Glut\n", liegt[0], liegt[1]);
        PRUEFE(liegt[0] > 30 && liegt[1] >= liegt[0] - 5);
    }
    {  // Goldherz gibt es in jeder Welle neu, auch nach einem neuen Versuch. In den Spaß-Leveln ruhen die Wege
        Welt x = leer({0, -1, -1, -1});
        x.pfadSetzen(0, {9, 0, 0}), x.sp[0].goldWeg = true, x.wellenPause = 0, x.schub = 0;
        int sperre = 0;
        lauf(x, 200, [&](int t, E4& e) { e[0].ok = t % 2, sperre += x.wahlZeit > 0; });
        PRUEFE(x.welle == 1 && !x.sp[0].goldWeg && x.kann(0, Kann::Glut) && x.sp[0].pfad[0] == 10);
        PRUEFE(sperre >= 70 && sperre < 80);  // wer dauernd drückt, sieht die Karten trotzdem gut eine Sekunde
        x.spiel.art = SA::Tennis;
        PRUEFE(!x.kann(0, Kann::Glut));
    }
    {  // Hülle fängt genau einen Treffer ab und kommt wieder. Dornen: Wer haut, taumelt. Goldherz: einmal je Welle
        Welt x = leer({1, 0, -1, -1});
        x.pfadSetzen(0, {0, 0, 12});
        const int g = setze(x, {1.2f, 0});
        x.ge[size_t(g)].z = GZ::Pause;
        int voll = x.sp[0].leben;
        x.schmerzTest(0, 3, x.ge[size_t(g)].pos, g);
        PRUEFE(x.sp[0].leben == voll && !x.sp[0].huelle && x.ge[size_t(g)].z == GZ::Betaeubt);
        x.sp[0].schutz = 0;
        x.schmerzTest(0, 1, x.ge[size_t(g)].pos, g);
        PRUEFE(x.sp[0].leben < voll);
        x.ge[size_t(g)].lebt = false;
        x.sp[0].leben = 1, x.sp[0].schutz = 0;
        x.schmerzTest(0, 40, x.sp[0].pos + V2{1, 0}, -1);
        PRUEFE(x.sp[0].z != SZ::Blase && x.sp[0].leben > 1 && x.sp[0].goldWeg);
        x.sp[0].leben = 1, x.sp[0].schutz = 0;
        x.schmerzTest(0, 40, x.sp[0].pos + V2{1, 0}, -1);
        PRUEFE(x.sp[0].z == SZ::Blase);
        Welt y = leer({1, 0, -1, -1});
        y.pfadSetzen(0, {0, 0, 9}), y.sp[0].huelle = false;
        lauf(y, 800, [](int, E4&) {});
        PRUEFE(y.sp[0].huelle && y.sp[1].huelle);  // die eigene und die für den Freund
    }
    {  // Schutz: gleicher Schlag, weniger Schmerz
        int weg[2]{};
        for (int s = 0; s < 2; s++) {
            Welt x = leer({1, -1, -1, -1});
            x.pfadSetzen(0, {0, 0, s * 12});
            x.sp[0].maxLeben = x.sp[0].leben = 400;
            for (int n = 0; n < 100; n++) x.sp[0].huelle = false, x.sp[0].schutz = 0, x.sp[0].z = SZ::Frei, x.schmerzTest(0, 2, x.sp[0].pos + V2{1, 0}, -1);
            weg[s] = 400 - x.sp[0].leben;
        }
        printf("100 Schläge: %d halbe Herzen ohne, %d mit Schutz\n", weg[0], weg[1]);
        PRUEFE(weg[1] < weg[0] * .62f && weg[1] > weg[0] * .4f);
    }
    {  // Zahlen: Jeder Treffer meldet seinen Schaden, die Summe stimmt
        Welt x = leer({0, -1, -1, -1});
        x.pfadSetzen(0, {5, 0, 0});
        const int g = setze(x, {1.4f, 0});
        float summe = 0;
        lauf(x, 300, [&](int t, E4& e) {
            for (auto& q : x.ereignisse)
                if (q.art == EA::Zahl) summe += q.wert, PRUEFE(int(q.nach.x) == g);
            e[0].angriff = t % 14 < 4 && t < 250;
        });
        PRUEFE(int(summe) == 200 - x.ge[size_t(g)].leben && summe > 10);
    }
    {  // Gegner wachsen langsamer als die Helden
        Welt a, b;
        a.starteLevel(w, p, Stufe::Mittel, {0, -1, -1, -1}, 3), b.starteLevel(w, p, Stufe::Mittel, {0, -1, -1, -1}, 3);
        PRUEFE(a.pfadGegner() == 1);
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
