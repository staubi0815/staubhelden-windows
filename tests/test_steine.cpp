// Diamanten, Kraftsteine, Sterntor und Laden. Aufruf: test_steine [messen]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
#include "../src/stand/stand.h"
namespace sim {
struct Pruefer {
    static void gegner(Welt& x, int i, int schaden, int von) { x.schadeGegner(i, schaden, {1, 0}, 0, von, Ha::Zauber); }
    static void knall(Welt& x, V2 o, float r, int schaden, int von, El el) { x.knall(o, r, schaden, el, 0, von); }
    static int neu(Welt& x, Art a, V2 o) { return x.erzeuge(a, o); }
};
}  // namespace sim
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
static Welt neu(std::array<int, 4> h, Stufe st = Stufe::Mittel) {
    Welt x;
    x.starteLevel(werte, plan, st, h, 5);
    for (int t = 0; t < 30; t++) x.tick(NIX);
    return x;
}
static std::array<int, KRAFTSTEINE> nur(KS k, int s) {
    std::array<int, KRAFTSTEINE> a{};
    a[size_t(k)] = s;
    return a;
}
// Schaden an einem dicken Gegner über viele Treffer
static int summe(KS k, int s, int von, int je, int n, bool freund = false) {
    Welt x = neu({0, freund ? 1 : -1, -1, -1});
    x.steineTragen(0, nur(k, s));
    if (freund) x.steineTragen(1, nur(k, 1)), x.sp[1].pos = x.sp[0].pos + V2{1, 0};
    const int g = Pruefer::neu(x, Art::Krieger, x.sp[0].pos + V2{2, 0});
    if (g < 0) return -1;
    x.ge[size_t(g)].z = GZ::Pause;
    int weg = 0;
    for (int i = 0; i < n; i++) {
        x.ge[size_t(g)].leben = x.ge[size_t(g)].maxLeben = 1000, x.ge[size_t(g)].z = GZ::Pause;
        Pruefer::gegner(x, g, je, von);
        weg += 1000 - x.ge[size_t(g)].leben;
    }
    return weg;
}
// Höchster Punkt und Weite mit so vielen Sprüngen
static std::pair<float, float> springt(int held, std::array<int, KRAFTSTEINE> ks, int spruenge, int* gelungen = nullptr) {
    Welt x = neu({held, -1, -1, -1});
    x.steineTragen(0, ks);
    x.sp[0].pos = plan.weg[0];
    const float ab = x.sp[0].pos.x;
    float hoch = 0;
    int n = 0, seit = 99;
    for (int t = 0; t < 400; t++) {
        E4 e{};
        e[0].weg = {1, 0};
        seit++;
        if (n < spruenge && (n == 0 ? x.sp[0].z == SZ::Frei : x.sp[0].vy < 1 && seit > 8)) e[0].hoch = true, n++, seit = 0;
        else if (seit < 14) e[0].hoch = seit > 0;
        if (seit == 0) e[0].hoch = true;
        x.tick(e);
        for (auto& q : x.ereignisse)
            if (q.art == EA::Sprung && gelungen) ++*gelungen;
        hoch = std::max(hoch, x.sp[0].y);
        if (t > 20 && x.sp[0].z == SZ::Frei && seit > 5) break;
    }
    return {hoch, x.sp[0].pos.x - ab};
}
static int spurts(int held, int stufe, bool luft) {  // R immer wieder in einer Sekunde
    Welt x = neu({held, -1, -1, -1});
    x.steineTragen(0, nur(KS::Wind, stufe));
    x.sp[0].pos = plan.weg[0];
    int n = 0;
    if (luft) {
        E4 e{};
        e[0].hoch = true;
        x.tick(e);
        for (int t = 0; t < 12; t++) x.tick(e);
    }
    for (int t = 0; t < 58; t++) {
        E4 e{};
        e[0].weg = {t / 20 % 2 ? -1.f : 1.f, 0};
        e[0].renn = t % 4 < 2;
        if (luft && x.sp[0].z != SZ::Luft) break;
        x.tick(e);
        for (auto& q : x.ereignisse) n += luft ? q.art == EA::Luftsprint : q.art == EA::Rolle;
        if (held == 1 && !luft)
            for (auto& q : x.ereignisse) n += q.art == EA::Teleport;
    }
    return held == 1 && !luft ? n / 2 : n;
}
static void steine() {
    // Herz
    for (int s = 0; s <= 3; s++) {
        Welt x = neu({1, -1, -1, -1});
        const int vor = x.sp[0].maxLeben;
        x.steineTragen(0, nur(KS::Herz, s)), x.steineTragen(0, nur(KS::Herz, s));  // zweimal zählt einmal
        PRUEFE(x.sp[0].maxLeben == vor + 2 * s && x.sp[0].leben == x.sp[0].maxLeben, "Herz %d: %d statt %d", s, x.sp[0].maxLeben, vor + 2 * s);
        x.steineTragen(0, {});
        PRUEFE(x.sp[0].maxLeben == vor, "Herz wieder ab: %d statt %d", x.sp[0].maxLeben, vor);
    }
    // Schaden: auch bei kleinen Zahlen genau
    const int a0 = summe(KS::Kraft, 0, 0, 2, 200), x0 = summe(KS::Funken, 0, still(0), 2, 200);
    PRUEFE(a0 >= 400 && x0 >= 400, "Grundschaden %d und %d", a0, x0);
    for (int s = 1; s <= 3; s++) {
        const float a = float(summe(KS::Kraft, s, 0, 2, 200)) / float(a0), x = float(summe(KS::Funken, s, still(0), 2, 200)) / float(x0);
        PRUEFE(std::fabs(a - 1 - KS_WERT[1][s]) < .01f, "Kraftstein %d: mal %.3f", s, a);
        PRUEFE(std::fabs(x - 1 - KS_WERT[3][s]) < .01f, "Funkenstein %d: mal %.3f", s, x);
        PRUEFE(summe(KS::Kraft, s, still(0), 2, 200) == x0 && summe(KS::Funken, s, 0, 2, 200) == a0, "Kraft- und Funkenstein vermischen sich");
        const float b = float(summe(KS::Kraft, s, 0, 2, 200, true)) / float(a0);
        PRUEFE(std::fabs(b - 1 - 1.25f * KS_WERT[1][s]) < .01f, "Freundschaft bei Stufe %d: mal %.3f", s, b);
    }
    // Sterne
    for (int s = 0; s <= 3; s++) {
        Welt x = neu({0, -1, -1, -1});
        x.steineTragen(0, nur(KS::Blitz, s));
        int n = 0;
        for (int i = 0; i < 100; i++) x.sp[0].energie = 0, x.sterneDazu(0, 3), n += x.sp[0].energie;
        PRUEFE(std::abs(float(n) - 300 * (1 + KS_WERT[4][s])) < 2, "Blitzstein %d: %d Sterne", s, n);
    }
    // Springen
    for (int h = 0; h < HELDEN; h++) {
        const auto ohne = springt(h, {}, 1);
        for (int s = 1; s <= 3; s++) {
            const auto mit = springt(h, nur(KS::Feder, s), 1);
            PRUEFE(std::fabs(mit.first / ohne.first - 1 - KS_WERT[5][s]) < .05f, "Federstein %d, Held %d: %.2f m statt %.2f m", s, h, mit.first, ohne.first);
            PRUEFE(mit.second > ohne.second * (1 + .4f * KS_WERT[5][s]), "Federstein %d, Held %d: %.2f m weit statt %.2f m", s, h, mit.second, ohne.second);
        }
        for (int s = 0; s <= 3; s++) {
            int n = 0;
            springt(h, nur(KS::Wolken, s), 6, &n);
            PRUEFE(n == (s == 0 ? 2 : s == 3 ? 4 : 3), "Wolkenstein %d, Held %d: %d Sprünge", s, h, n);
        }
    }
    for (int s = 0; s <= 3; s++) {
        const int soll = s == 0 ? 1 : s == 1 ? 2 : 3;
        for (int h : {0, 1, 2, 3}) {
            const int n = spurts(h, s, false);
            PRUEFE(n >= soll && n <= soll + 1, "Windstein %d, Held %d: %d Spurts in einer Sekunde", s, h, n);
        }
        const int l = spurts(0, s, true);
        PRUEFE(l == soll || (s >= 2 && l == 2), "Windstein %d in der Luft: %d", s, l);
    }
    // Reichweite: Finns Pfeil fliegt weiter
    auto weit = [](int held, int s) {
        Welt x = neu({held, -1, -1, -1});
        x.steineTragen(0, nur(KS::Weit, s));
        x.sp[0].pos = plan.weg[0], x.sp[0].blick = {1, 0};
        E4 e{};
        e[0].angriff = true;
        float l = 0;
        for (int t = 0; t < 120; t++) {
            x.tick(t < 2 ? e : NIX);
            for (auto& g : x.gs)
                if (g.lebt && g.besitzer == 0) l = std::max(l, laenge(g.pos - x.sp[0].pos));
        }
        return l;
    };
    for (int h : {1, 2, 4})
        for (int s = 1; s <= 3; s++) {
            const float a = weit(h, 0), b = weit(h, s);
            PRUEFE(a > 3 && std::fabs(b / a - 1 - KS_WERT[2][s]) < .07f, "Weitstein %d, Held %d: %.1f m statt %.1f m", s, h, b, a);
        }
    // In Minispielen ruhen sie
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel != SA::Keins) {
            Welt x = neu({0, 1, -1, -1});
            for (int i = 0; i < 2; i++) x.steineTragen(i, {3, 3, 3, 3, 3, 3, 3, 3});
            x.nurSpielen(int(k));
            for (int t = 0; t < 600 && x.kampf < 0; t++) x.tick(NIX);
            for (int s = 0; s < KRAFTSTEINE; s++) PRUEFE(x.ksStufe(0, KS(s)) == 0 && x.ksWert(0, KS(s)) == 0, "Stein %d wirkt im Minispiel", s);
            PRUEFE(x.maxSpruenge(0) == 2 && x.mehrSpurts(0) == 0, "dritter Sprung im Minispiel");
        }
}
// Geladene Kugel und Totem kommen von A, also Kraftstein. Die Bombe bekommt von keinem etwas
static int knallt(KS k, int s, El el) {
    Welt x = neu({1, -1, -1, -1});
    x.steineTragen(0, nur(k, s));
    const V2 o = x.sp[0].pos + V2{6, 0};
    const int g = Pruefer::neu(x, Art::Schleim, o);
    x.ge[size_t(g)].z = GZ::Pause, x.ge[size_t(g)].leben = x.ge[size_t(g)].maxLeben = 100000;
    for (int i = 0; i < 20; i++) Pruefer::knall(x, o, 2, 40, 0, el);
    return 100000 - x.ge[size_t(g)].leben;
}
static void herkunft() {
    const int kugel = knallt(KS::Kraft, 0, El::Kein), bombe = knallt(KS::Kraft, 0, El::Bombe);
    PRUEFE(kugel > 0 && bombe > 0, "Es knallt nicht: %d, %d", kugel, bombe);
    PRUEFE(std::fabs(float(knallt(KS::Kraft, 3, El::Kein)) / float(kugel) - 1 - KS_WERT[1][3]) < .02f, "Kraftstein und geladene Kugel");
    PRUEFE(knallt(KS::Funken, 3, El::Kein) == kugel, "Funkenstein wirkt auf A");
    PRUEFE(knallt(KS::Kraft, 3, El::Bombe) == bombe && knallt(KS::Funken, 3, El::Bombe) == bombe, "Ein Stein macht die Bombe stärker");
    // Mit Windstein: Der zweite Druck ist ein zweiter Luftsprint. Danach rollt beim Landen niemand von selbst los
    for (int held : {0, 2, 3}) {
        Welt x = neu({held, -1, -1, -1});
        x.steineTragen(0, nur(KS::Wind, 3));
        x.sp[0].pos = plan.weg[0];
        E4 e{};
        e[0].hoch = true, x.tick(e);
        for (int t = 0; t < 8; t++) x.tick(e);
        int n = 0, rolle = 0;
        for (int t = 0; t < 90; t++) {
            E4 f{};
            f[0].weg = {1, 0}, f[0].renn = (t < 3 || (t >= 6 && t < 9)) && x.sp[0].z == SZ::Luft;
            x.tick(f);
            for (auto& q : x.ereignisse) n += q.art == EA::Luftsprint, rolle += q.art == EA::Rolle;
        }
        PRUEFE(n == 2 && rolle == 0, "Held %d: %d Luftsprints, %d Rollen beim Landen", held, n, rolle);
    }
}
static void diamanten() {
    Welt x = neu({0, 1, -1, -1});
    x.diaLegen({0, 0}, Dia::Rot);
    PRUEFE(x.diaKasse() == 0, "Diamanten vor dem Sterntor");
    x.edel = true;
    for (int i = 0; i < 40; i++) x.diaLegen(x.sp[0].pos, Dia(i % 3));  // mehr, als Platz haben
    const int soll = 14 + 13 * 10 + 13 * 20;
    PRUEFE(x.diaKasse() == soll, "%d statt %d in der Kasse", x.diaKasse(), soll);
    int geholt = 0;
    for (int t = 0; t < 300; t++) {
        x.tick(NIX);
        for (auto& q : x.ereignisse) geholt += q.art == EA::DiaGeholt;
        PRUEFE(x.diaKasse() == soll, "Takt %d: %d statt %d", t, x.diaKasse(), soll);
    }
    PRUEFE(geholt == 24 && x.beute == soll && x.diaZahl[0] == 14 && x.diaZahl[1] == 13 && x.diaZahl[2] == 13, "%d geholt, Beute %d", geholt, x.beute);
    // weit weg: kommt nach einer Weile von selbst
    x.diaLegen(x.sp[0].pos + V2{9, 0}, Dia::Blau);
    for (int t = 0; t < 60; t++) x.tick(NIX);
    PRUEFE(x.beute == soll, "Blauer flog zu früh los");
    for (int t = 0; t < 240; t++) x.tick(NIX);
    PRUEFE(x.beute == soll + 1, "Blauer blieb liegen");
}
static void spielstand() {
    stand::Stand s;
    PRUEFE(!s.torStand(0).offen && s.torStand(0).fehlt == "1-1" && s.plaetze() == 0 && !s.torPruefen(), "Tor am Anfang");
    auto n = [](int k) { return std::to_string(k / 5 + 1) + "-" + std::to_string(k % 5 + 1); };
    for (int k = 0; k < 30; k++) s.merke(n(k), {true, k < 30, k < 4}, 1);
    PRUEFE(s.torStand(0).sterne == 64 && !s.torPruefen() && s.torStand(0).fehlt == "1-5", "64 Sterne: %d, fehlt %s", s.torStand(0).sterne, s.torStand(0).fehlt.c_str());
    s.diamanten = 500;
    PRUEFE(!s.kaufe(0) && !s.stecke(0, 0, 0), "Laden vor dem Tor");
    s.merke("1-5", {true, true, true}, 1);
    PRUEFE(s.torStand(0).offen && s.torPruefen() && !s.torPruefen() && s.tor[0] && !s.tor[1] && s.plaetze() == 1, "65 Sterne");
    stand::Stand h;
    for (int k = 0; k < 30; k++) h.merke(n(k), {true, false, false}, k == 7 ? 1 : 2 + k % 2);
    PRUEFE(!h.torPruefen() && h.torStand(0).schwer == 29, "29 auf Schwer: %d", h.torStand(0).schwer);
    h.merke("2-3", {true, false, false}, 3);
    PRUEFE(h.torPruefen(), "30 auf Schwer");
    stand::Stand alt;
    alt.merke("7-1", {true, false, false}, 0);
    PRUEFE(alt.torPruefen() && alt.tor[0] && !alt.tor[1], "wer drüben war, bleibt es");
    // kaufen und stecken
    PRUEFE(s.preis(2) == 40 && s.kaufe(2) && s.preis(2) == 90 && s.kaufe(2) && s.preis(2) == 180 && s.kaufe(2) && s.preis(2) == 0 && !s.kaufe(2) && s.diamanten == 190, "Preise: noch %d", s.diamanten);
    PRUEFE(s.kaufe(5) && s.kaufe(5) && !s.kaufe(5) && s.diamanten == 60, "zu teuer: noch %d", s.diamanten);
    PRUEFE(s.stecke(3, 0, 2) && !s.stecke(3, 1, 5) && !s.stecke(3, 0, 1) && s.stufen(3)[2] == 3 && s.stufen(2)[2] == 0, "stecken");
    for (int k = 0; k < 5; k++) s.merke("7-" + std::to_string(k + 1), {true, true, true}, 1);
    PRUEFE(s.plaetze() == 3 && s.torStand(1).offen && s.torPruefen() && s.tor[1] && !s.torPruefen(), "drei Plätze, und das Tor zu Welt 8 meldet sich genau einmal");
    PRUEFE(s.stecke(3, 1, 5) && s.stecke(3, 0, 5) && s.traegt[3] == (std::array<int, 3>{5, 2, -1}), "tauschen");
    for (int k = 0; k < 5; k++) s.merke("8-" + std::to_string(k + 1), {true, k < 2, false}, k < 4 ? 2 : 1);
    PRUEFE(!s.torStand(2).offen && s.torStand(2).schwer == 4 && !s.torPruefen(), "Tor 3 ist noch zu (%d Sterne)", s.torStand(2).sterne);
    s.merke("8-5", {true, false, false}, 2);
    PRUEFE(s.torPruefen() && s.tor[2] && !s.torPruefen(), "Welt 8 auf Schwer öffnet das dritte Tor");
    // anlegen wie im Laden: in den nächsten freien Platz, noch einmal drücken legt ab, sind alle voll, geht der älteste heraus
    {
        stand::Stand q = s;
        q.steine = {1, 1, 1, 1, 1, 0, 0, 0}, q.traegt[1] = {-1, -1, -1};
        PRUEFE(!q.anlegen(1, 5) && q.anlegen(1, 0) == 1 && q.anlegen(1, 1) == 1 && q.anlegen(1, 2) == 1 && q.traegt[1] == (std::array<int, 3>{0, 1, 2}), "anlegen");
        PRUEFE(q.anlegen(1, 3) == 1 && q.traegt[1] == (std::array<int, 3>{1, 2, 3}), "der älteste geht heraus");
        PRUEFE(q.anlegen(1, 1) == 2 && q.traegt[1] == (std::array<int, 3>{2, 3, -1}) && q.anlegen(1, 4) == 1 && q.traegt[1] == (std::array<int, 3>{2, 3, 4}), "ablegen und auffüllen");
        q.level.erase("7-3"), q.level.erase("7-5"), q.traegt[1] = {0, -1, -1};
        PRUEFE(q.plaetze() == 1 && q.anlegen(1, 1) == 1 && q.traegt[1] == (std::array<int, 3>{1, -1, -1}), "ein Platz: tauschen");
    }
    s.ladenGesehen = true;
    const auto t = stand::ausText(stand::alsText(s));
    PRUEFE(t && t->steine == s.steine && t->traegt == s.traegt && t->diamanten == 60 && t->tor == s.tor && t->ladenGesehen, "Spielstand");
}
// Was bringt ein Durchgang? Etwa 50 auf Mittel, gleich mit wie vielen Spielern
static void ertrag(bool zeigen) {
    int sum = 0, zahl = 0;
    for (const char* nr : {"1-1", "1-3", "3-2", "4-1", "5-2", "6-3", "7-1", "7-2"}) {
        const LevelPlan p = LevelPlan::lade(lies(std::string("data/level-") + nr + ".json"), nr);
        for (int n : {1, 4}) {
            Welt x;
            std::array<int, 4> h{-1, -1, -1, -1};
            for (int i = 0; i < n; i++) h[size_t(i)] = i;
            x.starteLevel(werte, p, Stufe::Mittel, h, 7);
            for (auto& q : x.sp) q.computer = q.aktiv;
            x.edel = true;
            for (int t = 0; t < 25 * 60 * TAKT && !x.gewonnen; t++) {
                E4 e;
                for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .6f);
                x.tick(e);
            }
            if (zeigen) printf("%s zu %d: %d Diamanten (%d blau, %d grün, %d rot) in %.1f min%s\n", nr, n, x.diaKasse(), x.diaZahl[0], x.diaZahl[1], x.diaZahl[2], x.takt / 3600., x.gewonnen ? "" : " nicht fertig");
            if (x.gewonnen) sum += x.diaKasse(), zahl++, PRUEFE(x.diaKasse() >= 5 && x.diaKasse() <= 95, "%s zu %d: %d Diamanten", nr, n, x.diaKasse());
        }
    }
    printf("Im Schnitt %d Diamanten\n", zahl ? sum / zahl : 0);
}
int main(int c, char** v) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-7-2.json"), "7-2");
    steine(), herkunft(), diamanten(), spielstand(), ertrag(c > 1 && !strcmp(v[1], "messen"));
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
