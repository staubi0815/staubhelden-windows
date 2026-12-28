// Die Klassiker im Menü: „Staubgeschwader", „Kobolde im Loch", „Mauerball", „Nachts im Heckengarten". Aufbau, Regeln, Fristen, Computerspieler.
// Aufruf: test_klassiker [Runden] [nur Spiel 1-4]. Gibt Dauer, Neustarts und eine Eigenheit je Stufe und Spielerzahl aus
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
namespace sim {
struct Pruefer {
    static void gwRunde(Welt& w) { w.gwRunde(); }
};
}  // namespace sim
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
static void lade(const char* n) { plan = LevelPlan::lade(lies(std::string("data/level-") + n + ".json"), n); }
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
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static void hin(Welt& x, int i, V2 o) { x.sp[i].pos = x.feldMitte() + o, x.sp[i].schub = {}; }
static void messen(const char* name, EA nochmal, EA eigen, int runden, int von, int bis) {
    printf("%s: Sekunden / Neustarts / Eigenes bei 1-4 Spielern\n", name);
    int hart = 0;
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
        printf("  Stufe %d:", int(st));
        for (int n = 1; n <= 4; n++) {
            int s = 0, noch = 0, eig = 0, siege = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(n, st, uint32_t(r * 13 + n));
                for (auto& q : x.sp) q.computer = q.aktiv;
                int t = 0;
                for (; t < 900 * TAKT && !x.gewonnen && !x.verloren; t++) {
                    std::array<Eingabe, 4> e;
                    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .7f);
                    x.tick(e);
                    noch += war(x, nochmal), eig += war(x, eigen);
                }
                PRUEFE(x.gewonnen || (x.verloren && st == Stufe::Hardcore), "%s, Stufe %d mit %d nicht geschafft: Runde %d", name, int(st), n, x.spiel.runde);
                s += t, siege += x.gewonnen, hart += x.gewonnen && st == Stufe::Hardcore;
            }
            if (st == Stufe::Hardcore) printf("  [%d von %d]", siege, runden);
            printf("  %3d/%.1f/%.1f", s / runden / TAKT, double(noch) / runden, double(eig) / runden);
            if (st == Stufe::Mittel) PRUEFE(s / runden / TAKT >= von && s / runden / TAKT <= bis, "%s mit %d auf Mittel: %d s", name, n, s / runden / TAKT);
        }
        puts("");
    }
    printf("  Hardcore: %d-mal geschafft\n", hart);
    PRUEFE(hart > 0, "%s: auf Hardcore nie geschafft", name);
}
static void geschwader() {
    lade("S-2");
    PRUEFE(plan.tief > 5 && !plan.rund && plan.kampf[0].spiel == SA::Geschwader, "Leveldatei");
    for (int n = 1; n <= 4; n++) {
        Welt x = neu(n, Stufe::Mittel);
        PRUEFE(x.kampf == 0 && x.gwLaeuft() && x.spiel.runde == 1, "startet nicht");
        PRUEFE(x.geschwader.flieger.size() >= 15, "%zu Flieger", x.geschwader.flieger.size());
        PRUEFE(std::none_of(x.ge.begin(), x.ge.end(), [](auto& g) { return g.lebt; }), "hier kämpft keiner");
    }
    {  // Ein Schuss nach dem anderen, gerade nach oben; niemand läuft über die Kante
        Welt x = neu(1, Stufe::Hardcore);
        hin(x, 0, {0, 1.5f});
        std::array<Eingabe, 4> e{};
        e[0].weg = {0, -1};
        int schuss = 0;
        for (int t = 0; t < 120; t++) {
            e[0].angriff = t % 8 < 4;  // hämmert
            x.tick(e), schuss += war(x, EA::GwSchuss);
            PRUEFE(x.sp[0].pos.z >= x.feldMitte().z + GW_VORN - .1f, "über die Mauer: %.2f", x.sp[0].pos.z);
        }
        PRUEFE(schuss >= 4 && schuss <= 5, "%d Schüsse in zwei Sekunden", schuss);
    }
    {  // Halten lädt auf: einer sofort, der dicke beim Loslassen. Er nimmt die ganze Spalte mit und zieht einem Dicken drei ab
        for (int halt : {20, 60}) {
            Welt x = neu(1, Stufe::Mittel);
            for (int t = 0; t < 120; t++) x.geschwader.wirft = 999, x.tick(NIX);
            auto& s = x.geschwader;
            s.flieger.clear();
            for (int q = 0; q < 5; q++) {
                GwFlieger f;
                f.platz = {float(q == 4) * 5, float(q == 4 ? 0 : -q) * 1.4f}, f.art = q == 4, f.leben = q == 4 ? 3 : 1;
                s.flieger.push_back(f);
            }
            s.alle = 5, s.mitte = {0, -8}, s.goldKommt = 9999, s.wirft = 9999, s.richtung = 0;
            hin(x, 0, {0, 1.5f});
            std::array<Eingabe, 4> e{};
            int dick = 0, duenn = 0;
            auto geh = [&](int bis) {
                for (int t = 0; t < 120; t++) {
                    e[0].angriff = t < bis, x.tick(e);
                    for (auto& q : x.ereignisse)
                        if (q.art == EA::GwSchuss) (q.nach.z > 0 ? dick : duenn)++;
                }
            };
            geh(halt);
            const int weg = int(std::count_if(s.flieger.begin(), s.flieger.end(), [](auto& f) { return f.z != 1; }));
            PRUEFE(duenn == 1 && dick == (halt > GW_LAEDT) && weg == (halt > GW_LAEDT ? 4 : 1), "%d Takte gehalten: %d dünne, %d dicke, %d weg", halt, duenn, dick, weg);
            if (halt < GW_LAEDT) continue;
            hin(x, 0, {5, 1.5f}), geh(halt);
            PRUEFE(s.flieger[4].z != 1, "der Dicke hat noch %d", s.flieger[4].leben);
        }
    }
    for (int n = 1; n <= 4; n++)  // jede Welle passt ganz ins Bild und lässt sich treffen
        for (int form = 0; form < GW_FORMEN; form++) {
            Welt x = neu(n, Stufe::Mittel);
            auto& s = x.geschwader;
            s.flieger.clear(), s.welle = form + 1;
            Pruefer::gwRunde(x);
            for (int t = 0; t < 200; t++) {
                x.tick(NIX);
                if (t < 82) continue;
                for (auto& f : s.flieger) PRUEFE(f.o.z > GW_AB - 1.6f && std::fabs(f.o.x) < GW_BREIT + .3f, "Welle %d zu %d: einer bei %.1f/%.1f", form + 1, n, f.o.x, f.o.z);
            }
        }
    {  // Wer läuft und schießt, schaut dabei nach oben. Wer steht, bekommt ab Mittel gezielt Staub ab
        Welt x = neu(1, Stufe::Mittel);
        std::array<Eingabe, 4> e{};
        e[0].angriff = true, e[0].weg = {1, 0};
        for (int t = 0; t < 30; t++) x.tick(e);
        PRUEFE(x.sp[0].blick.z < -.9f, "schaut beim Schießen zur Seite: %.1f/%.1f", x.sp[0].blick.x, x.sp[0].blick.z);
        int nase[2]{};
        for (int st = 0; st < 2; st++) {
            x = neu(1, Stufe(st));
            hin(x, 0, {3.3f, 1.5f});
            for (int t = 0; t < 25 * TAKT; t++) x.tick(NIX), nase[st] += war(x, EA::GwHatschi);
        }
        PRUEFE(nase[1] >= 5 && nase[0] < nase[1], "im Stehen geniest: Leicht %d, Mittel %d", nase[0], nase[1]);
        for (int st = 0; st < 3; st++) {  // stehen bleiben und nur drücken reicht ab Mittel nicht
            x = neu(1, Stufe(st));
            for (int t = 0; t < 150 * TAKT && !x.gewonnen; t++) x.sp[0].regt = x.takt, e = {}, e[0].angriff = t % 16 < 4, x.tick(e);
            PRUEFE(st == 0 || !x.gewonnen, "Stufe %d: im Stehen gewonnen", st);
        }
    }
    for (int k = 0; k < 4; k++) {  // Staub: trifft, wird übersprungen, vom Schild oder vom Heu gehalten
        Welt x = neu(1, Stufe::Mittel);
        for (int t = 0; t < 90; t++) x.tick(NIX);
        auto& s = x.geschwader;
        s.staub.clear();
        const float wo = k == 3 ? x.gwHeu(1).x : 3.3f;
        hin(x, 0, {wo, .5f});
        s.staub.push_back({wo, -3});
        const int leben = x.sp[0].leben;
        int hat = 0, heu = 0;
        for (int t = 0; t < 90; t++) {
            std::array<Eingabe, 4> e{};
            e[0].hoch = k == 1 && !s.staub.empty() && s.staub[0].z > -.45f;
            s.wirft = 1000;
            x.tick(e), hat += war(x, EA::GwHatschi), heu += war(x, EA::GwHeu);
        }
        PRUEFE((hat > 0) == (k == 0 || k == 2) && (heu > 0) == (k == 3), "Staub Fall %d: geniest %d, Heu %d", k, hat, heu);
        PRUEFE(x.sp[0].leben == leben, "Staub tut nicht weh");
    }
    {  // Zwei zusammen: der Dicke platzt schneller und nimmt mehr mit
        int weg[2], treffer[2];
        for (int k = 0; k < 2; k++) {
            Welt x = neu(2, Stufe::Mittel);
            auto& s = x.geschwader;
            x.spiel.runde = 2;
            s.flieger.clear();
            for (int q = 0; q < 7; q++) {
                GwFlieger f;
                f.platz = {float(q - 3) * 1.2f, 0}, f.art = q == 3, f.leben = q == 3 ? 3 : 1;
                s.flieger.push_back(f);
            }
            s.alle = 7, s.t = 200, s.mitte = {0, -8}, s.wirft = 9999, s.goldKommt = 9999;
            x.tick(NIX);
            treffer[k] = 0;
            for (int t = 0; t < 200 && s.flieger[3].z == 1; t++) {
                if (t % 10 == 0) {
                    GwBolzen b;
                    b.o = s.flieger[3].o + V2{0, .8f}, b.wer = k ? t / 10 % 2 : 0;
                    s.bolzen.push_back(b), treffer[k]++;
                }
                x.tick(NIX);
            }
            weg[k] = int(std::count_if(s.flieger.begin(), s.flieger.end(), [](auto& f) { return f.z == 2; }));
        }
        PRUEFE(treffer[0] == 3 && treffer[1] == 2 && weg[1] > weg[0] && weg[0] > 1, "allein %d Treffer, %d weg; zusammen %d, %d", treffer[0], weg[0], treffer[1], weg[1]);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {  // Niemand schießt: sie kommen an, die Runde beginnt neu und geht dann langsamer
        Welt x = neu(1, st);
        int durch = 0, wann[2] = {}, t = 0;
        for (; t < 400 * TAKT && durch < 2; t++) {
            x.tick(NIX);
            if (war(x, EA::GwDurch)) wann[durch++] = t;
        }
        PRUEFE(!x.gewonnen && x.spiel.runde == 1 && !x.verloren, "läuft weiter");
        PRUEFE(durch == (st == Stufe::Leicht ? 0 : 2), "Stufe %d: %d mal durch", int(st), durch);
        if (durch == 2) {
            printf("Geschwader an der Mauer nach %d s, beim zweiten Mal %d s\n", wann[0] / TAKT, (wann[1] - wann[0]) / TAKT);
            PRUEFE(wann[1] - wann[0] > wann[0] && wann[0] > 35 * TAKT, "beim zweiten Mal mehr Zeit");
        }
    }
}
static void loecher() {
    lade("S-3");
    PRUEFE(plan.tief > 1 && plan.kampf[0].spiel == SA::Loecher, "Leveldatei");
    {  // Niemand steht im Loch oder fällt vom Käse
        Welt x = neu(4, Stufe::Mittel);
        std::array<Eingabe, 4> e{};
        for (int t = 0; t < 2400; t++) {
            for (int i = 0; i < 4; i++) {
                const float w = float(t) * .011f + float(i) * 1.57f + std::sin(float(t) * .003f) * 3;
                e[size_t(i)].weg = {std::sin(w), std::cos(w)}, e[size_t(i)].renn = t % 90 == i * 7;
            }
            x.tick(e);
            for (auto& p : x.sp) {
                PRUEFE(laenge(p.pos - x.feldMitte()) < LO_RADIUS, "vom Käse gefallen");
                if (p.z != SZ::Luft)
                    for (int k = 0; k < LOECHER; k++) PRUEFE(laenge(p.pos - x.loOrt(k)) > LO_R, "steht im Loch %d", k);
            }
        }
    }
    auto einer = [](Welt& x, int k, int art) {
        for (auto& l : x.loecher.loch) l = Loch{};
        Loch l;
        l.z = 2, l.art = art, l.leben = art == 2 ? 3 : 1, l.dauer = 400;
        x.loecher.loch[size_t(k)] = l, x.loecher.kommt = 100000;
    };
    for (int held = 0; held < 4; held++) {  // Jeder Held trifft mit A, in Blickrichtung
        Welt x = neu(4, Stufe::Mittel);
        einer(x, 4, 0);
        for (int i = 0; i < 4; i++) hin(x, i, i == held ? V2{0, 1.9f} : V2{float(i) * 2 - 3, 8});
        x.sp[held].blick = {0, -1};
        std::array<Eingabe, 4> e{};
        int traf = 0;
        for (int t = 0; t < 60; t++) {
            e[size_t(held)].angriff = t % 30 < 3;
            x.loecher.kommt = 100000;
            x.tick(e), traf += war(x, EA::LoTreffer);
        }
        PRUEFE(traf == 1 && x.loecher.hat == 1, "Held %d trifft %d mal", held, traf);
    }
    {  // Ein Hieb ins leere Loch bleibt nicht ohne Antwort
        Welt x = neu(1, Stufe::Mittel);
        einer(x, 0, 0), x.loecher.loch[0] = Loch{};
        hin(x, 0, {0, 1.6f}), x.sp[0].blick = {0, -1};
        std::array<Eingabe, 4> e{};
        int leer = 0;
        for (int t = 0; t < 60; t++) e[0].angriff = t < 3, x.loecher.kommt = 100000, x.tick(e), leer += war(x, EA::LoLeer);
        PRUEFE(leer == 1, "leeres Loch: %d-mal gemeldet", leer);
    }
    for (int k = 0; k < 2; k++) {  // Der Dicke: allein drei Hiebe, zu zweit zwei
        Welt x = neu(2, Stufe::Mittel);
        einer(x, 4, 2);
        int hiebe = 0;
        bool weg = false;
        for (int t = 0; t < 200 && !weg; t++) {
            x.loecher.kommt = 100000;
            if (t % 24 == 0) x.loHieb(4, k ? hiebe % 2 : 0), hiebe++;
            x.tick(NIX), weg = x.loecher.loch[4].z != 2;
        }
        PRUEFE(hiebe == (k ? 2 : 3) && x.loecher.hat == 2, "Dicker Fall %d: %d Hiebe, zählt %d", k, hiebe, x.loecher.hat);
    }
    {  // Das Huhn: alle ducken sich, einer weniger, dann geht es weiter
        Welt x = neu(1, Stufe::Mittel);
        einer(x, 4, 1);
        x.loecher.loch[0].z = 2, x.loecher.loch[0].dauer = 400, x.loecher.hat = 3;
        x.loHieb(4, 0);
        PRUEFE(x.loecher.hat == 2 && x.loecher.loch[0].z == 4 && x.loecher.ruhe > 60, "Huhn: %d", x.loecher.hat);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {  // Frist
        Welt x = neu(1, st);
        hin(x, 0, {0, 8});
        const int z = x.loZeit();
        int noch = 0;
        for (int t = 0; t < 60 * TAKT; t++) x.sp[0].regt = x.takt, x.tick(NIX), noch += war(x, EA::LoNochmal);  // er spielt mit, nur zu langsam
        PRUEFE(noch == (st == Stufe::Leicht ? 0 : 1) && !x.gewonnen && (z == 0 || x.loZeit() > z), "Stufe %d: %d mal neu", int(st), noch);
    }
}
static void mauerball() {
    lade("S-4");
    PRUEFE(plan.burg && plan.kampf[0].spiel == SA::Mauer, "Leveldatei");
    {  // Alle bleiben hinter der Linie, die Kugel im Hof
        Welt x = neu(4, Stufe::Hardcore);
        std::array<Eingabe, 4> e{};
        for (int t = 0; t < 60 * TAKT; t++) {
            for (int i = 0; i < 4; i++) {
                const float w = float(t) * .013f + float(i) * 1.57f;
                e[size_t(i)].weg = {std::sin(w), std::cos(w * 1.7f)}, e[size_t(i)].renn = t % 90 == i * 7, e[size_t(i)].angriff = t % 40 < 5, e[size_t(i)].spezial = t % 400 == i * 30;
            }
            x.tick(e);
            for (auto& p : x.sp) PRUEFE(p.pos.z > x.feldMitte().z + MB_LINIE, "über der Linie: %.2f", p.pos.z);
            for (auto& k : x.mauerball.kugel)
                if (k.lebt) PRUEFE(std::fabs(k.o.x) < MB_BREIT && k.o.z > MB_OBEN && laenge(k.v) < 16, "Kugel bei %.1f %.1f", k.o.x, k.o.z);
        }
    }
    for (int k = 0; k < 2; k++) {  // Im Weg stehen reicht, mit A bricht sie durch zwei
        Welt x = neu(1, Stufe::Mittel);
        auto& s = x.mauerball;
        for (auto& q : s.kugel) q.lebt = false;
        s.kugel[0] = MbKugel{}, s.kugel[0].lebt = true, s.kugel[0].o = {0, 2}, s.kugel[0].v = {0, 6};
        hin(x, 0, {0, 5}), x.sp[0].blick = {0, -1};
        const int vorher = x.mbSteine();
        int schlag = 0, weg = 0;
        for (int t = 0; t < 100; t++) {
            std::array<Eingabe, 4> e{};
            e[0].angriff = k && s.kugel[0].v.z > 0 && s.kugel[0].o.z > 2.7f && t % 6 < 3;
            x.tick(e), schlag += war(x, EA::MbSchlag);
            if (s.kugel[0].v.z > 0 && schlag) break;
        }
        weg = vorher - x.mbSteine();
        PRUEFE(schlag == 1 && weg == (k ? 2 : 1), "Fall %d: %d Schläge, %d Steine weg", k, schlag, weg);
    }
    {  // Kugelstein: es sind danach zwei. Fällt eine durch, kostet das nichts, solange noch eine rollt
        Welt x = neu(1, Stufe::Mittel);
        auto& s = x.mauerball;
        for (auto& q : s.kugel) q.lebt = false;
        auto b = std::find_if(s.stein.begin(), s.stein.end(), [](auto& q) { return q.art == 2; });
        PRUEFE(b != s.stein.end(), "kein Kugelstein");
        s.kugel[0] = MbKugel{}, s.kugel[0].lebt = true, s.kugel[0].o = b->o + V2{0, 1.2f}, s.kugel[0].v = {0, -6}, s.kugel[0].feuer = 1;
        const int vorrat = s.vorrat;
        hin(x, 0, {-8, 7});
        for (int t = 0; t < 30; t++) x.tick(NIX);
        PRUEFE(std::count_if(s.kugel.begin(), s.kugel.end(), [](auto& q) { return q.lebt; }) == 2, "keine zweite Kugel");
        s.kugel[0].o = {5, 7.5f}, s.kugel[0].v = {0, 6};
        for (int t = 0; t < 30; t++) x.tick(NIX);
        PRUEFE(s.vorrat == vorrat, "Vorrat %d statt %d", s.vorrat, vorrat);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {  // Niemand spielt mit: auf Mittel beginnt die Runde neu, mit mehr Kugeln
        Welt x = neu(1, st);
        int noch = 0;
        for (int t = 0; t < 40 * TAKT; t++) x.tick(NIX), hin(x, 0, {x.mauerball.kugel[0].o.x > 0 ? -8.f : 8.f, 7}), noch += war(x, EA::MbNochmal);
        PRUEFE((noch > 0) == (st != Stufe::Leicht) && !x.gewonnen && !x.verloren, "Stufe %d: %d mal neu", int(st), noch);
    }
}
static void garten() {
    lade("S-5");
    PRUEFE(plan.kampf[0].spiel == SA::Garten, "Leveldatei");
    for (int n = 1; n <= 4; n++) {  // Karten: gespiegelt, alles erreichbar, vorn frei
        Welt x = neu(n, Stufe::Mittel);
        auto& s = x.garten;
        PRUEFE(x.gaLaeuft() && x.spiel.runde == 1 && s.rest > 30, "startet nicht: %d Noten", s.rest);
        for (int k = 0; k < 3; k++) {
            s.karte = k;
            std::array<int, GA_ZELLEN> weit;
            x.gaWeite(6 * GA_X + 7, weit, false);
            for (int c = 0; c < GA_ZELLEN; c++) {
                const char f = x.gaFeld(c % GA_X, c / GA_X);
                PRUEFE(f == x.gaFeld(GA_X - 1 - c % GA_X, c / GA_X), "Karte %d nicht gespiegelt in Reihe %d", k, c / GA_X);
                PRUEFE((f == '#' || f == 'G') == (weit[size_t(c)] < 0), "Karte %d, Feld %d %d: %c, Weg %d", k, c % GA_X, c / GA_X, f, weit[size_t(c)]);
                if (c / GA_X == 6) PRUEFE(f == '.', "vorn steht etwas");
            }
        }
    }
    {  // Wilde Eingaben: niemand steckt in einer Hecke, kein Geist verlässt die Wege
        for (int r = 1; r <= 3; r++) {
            Welt x = neu(4, Stufe::Mittel, uint32_t(r));
            x.spiel.runde = r, x.gaRunde(false);
            std::array<Eingabe, 4> e{};
            for (int t = 0; t < 40 * TAKT; t++) {
                for (auto& p : x.sp) if (p.z == SZ::Blase && p.t > 60) p.z = SZ::Frei, p.leben = p.maxLeben, p.schutz = 60;  // es soll lange wild zugehen
                PRUEFE(!x.verloren, "wildes Spiel endet zu früh");
                for (int i = 0; i < 4; i++) {
                    const float w = float(t) * .021f + float(i) * 1.57f;
                    auto& q = e[size_t(i)];
                    q.weg = {std::sin(w), std::cos(w * 1.7f)}, q.renn = t % 70 == i * 7, q.angriff = t % 40 < 5, q.spezial = t % 300 == i * 30, q.hoch = t % 110 == i * 11, q.abwehr = t % 200 > 170;
                }
                x.tick(e);
                for (auto& p : x.sp) {
                    const int c = x.gaZelle(p.pos);
                    const char f = x.gaFeld(c % GA_X, c / GA_X);
                    PRUEFE(f == '.' || f == 'B', "Held in %c bei %.2f %.2f", f, p.pos.x, p.pos.z);
                }
                for (auto& g : x.garten.geist)
                    if (g.z == 1 || g.z == 2) {
                        const int c = x.gaZelle(x.feldMitte() + g.o);
                        PRUEFE(x.gaFeld(c % GA_X, c / GA_X) != '#', "Geist %d in der Hecke", g.art);
                    }
            }
        }
    }
    for (int fall = 0; fall < 5; fall++) {  // Ein Geist kommt: erwischt, übersprungen, geschlagen, bei Glocke verpufft, allein zurück an den Anfang
        Welt x = neu(fall == 4 ? 1 : 2, Stufe::Mittel);
        auto& s = x.garten;
        const int leben = x.sp[0].leben;
        s.geist.resize(1);
        auto& g = s.geist[0];
        g.z = 1, g.art = 0, g.von = 6 * GA_X + 3, g.nach = 6 * GA_X + 4, g.o = x.gaOrt(g.von) - x.feldMitte(), s.ruhe = 0;
        hin(x, 0, {-3, 4}), x.sp[0].schutz = 0, x.sp[0].blick = {-1, 0};
        if (fall != 4) hin(x, 1, {13, 8}), x.sp[1].schutz = 9999;
        if (fall == 3) s.angst = 300;
        int blase = 0, wirr = 0, puff = 0, weg = 0;
        for (int t = 0; t < 150 && !weg && !wirr && !puff; t++) {
            std::array<Eingabe, 4> e{};
            const float nah = x.sp[0].pos.x - x.feldMitte().x - g.o.x;
            e[0].hoch = fall == 1 && nah < 1.5f, e[0].angriff = fall == 2 && nah < 2 && t % 6 < 3;
            if (fall == 3) e[0].weg = {-1, 0};
            x.tick(e), blase += war(x, EA::Blase), wirr += war(x, EA::GaWirr), puff += war(x, EA::GaPuff), weg += war(x, EA::GaErwischt);
            if (fall == 1 && nah < -1.2f) break;
        }
        PRUEFE((blase > 0) == (fall == 0), "Fall %d: Blase %d", fall, blase);
        PRUEFE((weg > 0) == (fall == 0 || fall == 4), "Fall %d: erwischt %d", fall, weg);
        PRUEFE((wirr > 0) == (fall == 2) && (puff > 0) == (fall == 3), "Fall %d: schwindlig %d, verpufft %d", fall, wirr, puff);
        if (fall == 4) PRUEFE(x.sp[0].z == SZ::Frei && x.sp[0].leben == leben && laenge(x.sp[0].pos - x.feldMitte() - V2{0, 4}) < .5f, "allein nicht zurück am Anfang");
    }
    {  // Glocke: hinlaufen löst sie aus, die Geister kehren um, danach lädt sie wieder auf
        Welt x = neu(2, Stufe::Mittel);
        auto& s = x.garten;
        int ort = -1;
        for (int k = 0; k < GA_ZELLEN; k++)
            if (x.gaFeld(k % GA_X, k / GA_X) == 'B') ort = k;
        s.geist.resize(1);
        auto& g = s.geist[0];
        g.z = 1, g.von = 6 * GA_X + 3, g.nach = 6 * GA_X + 4, g.o = (x.gaOrt(g.von) + x.gaOrt(g.nach)) * .5f - x.feldMitte();
        const V2 blick{1, 0};
        g.blick = blick, x.sp[0].pos = x.gaOrt(ort), x.sp[1].schutz = 99999;
        x.tick(NIX);
        PRUEFE(war(x, EA::GaGlocke) == 1 && s.angst > 100 && s.glocke[size_t(ort)] > 0, "Glocke: Angst %d", s.angst);
        PRUEFE(g.nach == 6 * GA_X + 3, "Geist kehrt nicht um: %d", g.nach);
        int laut = 0, wieder = 0, mutig = 0;
        for (int t = 0; t < 60 * TAKT && !wieder; t++) {
            x.sp[0].pos = x.gaOrt(ort) + V2{0, 0}, x.sp[0].schutz = 9999, s.geist[0].z = 3, s.geist[0].t = 0;
            x.tick(NIX), laut += war(x, EA::GaGlocke), wieder += war(x, EA::GaGlockeNeu), mutig += war(x, EA::GaMutig);
        }
        PRUEFE(mutig == 1 && wieder == 1 && laut <= 1, "Glocke: mutig %d, wieder da %d, geläutet %d", mutig, wieder, laut);
    }
    {  // Befreien mit Y: Danach haben beide einen Augenblick Ruhe
        Welt x = neu(2, Stufe::Schwer);
        x.garten.geist.resize(1), x.garten.geist[0].t = -99999;
        hin(x, 0, {-3, 4}), hin(x, 1, {-1.8f, 4});
        x.sp[1].z = SZ::Blase, x.sp[1].leben = 0, x.sp[1].t = 0, x.garten.ruhe = 0;
        std::array<Eingabe, 4> e{};
        int frei = 0;
        for (int t = 0; t < 4 * TAKT && !frei; t++) e[0].sprung = t > 5, x.tick(e), frei += war(x, EA::Befreit);
        PRUEFE(frei == 1 && x.sp[1].z == SZ::Frei && x.sp[0].schutz >= 50 && x.garten.ruhe >= 100, "befreit %d, Schutz %d, Ruhe %d", frei, x.sp[0].schutz, x.garten.ruhe);
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {  // Geister je Runde, allein und zu viert. Allein zählen die Versuche
        for (int n : {1, 2, 4}) {
            size_t davor = 0;
            for (int r = 1; r <= 3; r++) {
                Welt x = neu(n, st);
                x.spiel.runde = r, x.gaRunde(false);
                PRUEFE(x.garten.geist.size() >= davor && x.garten.geist.size() <= 4, "Runde %d: %d Geister", r, int(x.garten.geist.size()));
                PRUEFE(x.garten.strophen == (n > 2 ? 2 : 1), "Strophen %d bei %d", x.garten.strophen, n);
                davor = x.garten.geist.size();
            }
        }
        Welt x = neu(1, st);
        int neu_ = 0, weg = 0;
        for (int t = 0; t < 30 * TAKT && !neu_ && !x.verloren && weg < 7; t++) {
            x.garten.geist.resize(1);
            auto& g = x.garten.geist[0];
            g.z = 1, g.fest = 0, g.von = g.nach = x.gaZelle(x.sp[0].pos), g.o = x.sp[0].pos - x.feldMitte(), x.sp[0].schutz = 0;
            x.tick(NIX), weg += war(x, EA::GaErwischt), neu_ += war(x, EA::Neustart);
        }
        const int darf = x.gaDarf();
        PRUEFE(darf ? weg == darf && (neu_ || x.verloren) : weg == 7 && !neu_, "Stufe %d: %d-mal erwischt, erlaubt %d", int(st), weg, darf);
        PRUEFE(x.verloren == (st == Stufe::Hardcore), "Stufe %d: verloren %d", int(st), x.verloren);
    }
    {  // Alle erwischt: Es geht weiter, wo man war, die Noten bleiben
        Welt x = neu(2, Stufe::Mittel);
        for (int k = 0; k < 20; k++) x.sp[0].pos = x.gaOrt(k * 2 % GA_ZELLEN), x.tick(NIX);
        const int rest = x.garten.rest;
        for (auto& p : x.sp)
            if (p.aktiv) p.z = SZ::Blase, p.leben = 0, p.t = 0;
        int neu_ = 0;
        for (int t = 0; t < 200; t++) x.tick(NIX), neu_ += war(x, EA::Neustart);
        PRUEFE(neu_ == 1 && x.garten.rest == rest && x.gaLaeuft(), "Neustarts %d, Noten %d statt %d", neu_, x.garten.rest, rest);
    }
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 4, nur = c > 2 ? atoi(v[2]) : 0;
    werte = Werte::lade(lies("data/werte.json"));
    if (!nur || nur == 1) geschwader(), messen("Geschwader", EA::GwDurch, EA::GwHatschi, runden, 25, 110);
    if (!nur || nur == 2) loecher(), messen("Löcher", EA::LoNochmal, EA::LoHuhn, runden, 40, 110);
    if (!nur || nur == 3) mauerball(), messen("Mauerball", EA::MbNochmal, EA::MbFaellt, runden, 40, 120);
    if (!nur || nur == 4) garten(), messen("Heckengarten", EA::GaErwischt, EA::GaPuff, runden, 45, 200);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
