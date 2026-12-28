// W-3 „Die Hagelburg": Hagelturm, Hagelritter, Zugbrücke, Hagelkanone, goldene Rüstung. Aufruf: test_hagel [spur]
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static Werte werte;
static LevelPlan plan;
static int anzahl = 0, fehler = 0;
static bool spur = false;
#define PRUEFE(b, ...)                                                      \
    do {                                                                    \
        anzahl++;                                                           \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""); \
    } while (0)
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static const char* PROBE = R"({"nummer": "W-3", "name": "Probe", "musik": "hoehle", "strand": true, "moor": true, "wolke": true, "haerte": [1, 1, 1, 1],
 "start": [0, 0], "ziel": [116, 0],
 "boden": [{"x": [-9, 40], "z": [-8, 8]}, {"x": [38, 48], "z": [-2, 2], "nach": "zwei0"}, {"x": [46, 72], "z": [-8, 8]}, {"x": [70, 82], "z": [-2, 2], "nach": "zwei1"}, {"x": [80, 124], "z": [-8, 8]}],
 "tuerme": [[8, -9.6, 2], [43, -6], [43, 6]],
 "zwei": [{"was": "zugbruecke", "griffe": [[43, -6], [43, 6]], "ort": [43, 0]}, {"was": "kanone", "griffe": [[62, 0], [78, 0]], "ort": [76, 0]}],
 "weg": [[0, 0], [20, 0], [36, 0], [43, 0], [50, 0], [60, 0], [70, 0], [76, 0], [84, 0], [100, 0], [116, 0]], "dinge": [], "ziele": ["a", "b", "c"], "buch": {"vor": [], "nach": []},
 "kampf": [{"x": [86, 108], "z": [-7, 7], "wellen": [{"hagelritter": 2}]}]})";
static Welt neu(int n, bool computer, uint32_t saat = 5, int held = -1) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = held >= 0 && !i ? held : int((uint32_t(i) + saat) % HELDEN);
    x.starteLevel(werte, plan, Stufe::Mittel, h, saat);
    for (auto& p : x.sp) p.gelernt = p.aktiv, p.computer = p.aktiv && computer;
    return x;
}
static int zaehl(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
static void setze(Welt& x, int i, V2 o) { x.sp[size_t(i)].pos = x.sicher[size_t(i)] = o; }
static void turm() {
    for (int held = 0; held < HELDEN; held++) {  // jeder der fünf schlägt das Korn zurück, zweimal, und der Turm ist weg
        Welt x = neu(1, false, 5, held);
        int zurueck = 0, sagt = 0, faellt = 0, vorher = 0;
        for (int t = 0; t < 1600 && !faellt; t++) {
            auto& p = x.sp[0];
            p.leben = p.maxLeben, setze(x, 0, {8, -4}), p.blick = {0, -1};
            E4 e;
            e[0].weg = {0, -.21f};
            for (auto& s : x.gs)
                if (s.lebt && s.korn && s.art == GA::Feind && laenge(s.pos - p.pos) < 2.f) e[0].angriff = !p.vorher.angriff;
            x.tick(e), zurueck += zaehl(x, EA::HagelZurueck), faellt += zaehl(x, EA::TurmFaellt), sagt += zaehl(x, EA::HagelSagt);
            if (zaehl(x, EA::HagelWirft)) {
                PRUEFE(sagt > vorher, "ein Wurf ohne Ankündigung");
                vorher = sagt;
            }
        }
        PRUEFE(faellt == 1 && zurueck >= 2 && zurueck <= 6, "Held %d: %d-mal zurück, gefallen %d", held, zurueck, faellt);
    }
    {  // stehen bleiben tut weh, weggehen hilft
        Welt x = neu(1, false);
        const int voll = x.sp[0].leben;
        for (int t = 0; t < 400; t++) setze(x, 0, {8, -2}), x.tick({});
        PRUEFE(x.sp[0].leben < voll, "stehen geblieben und nichts abbekommen");
        Welt y = neu(1, false);
        y.tuerme[1].heil = y.tuerme[2].heil = 0;
        int wirft = 0;
        for (int t = 0; t < 600; t++) {
            E4 e;
            for (auto& s : y.gs)
                if (s.lebt && s.korn) e[0].weg = {1, 0};
            if (!zaehl(y, EA::HagelWirft) && y.turmDran >= 0 && !e[0].weg.x) setze(y, 0, {8, -2});
            y.tick(e), wirft += zaehl(y, EA::HagelWirft);
        }
        PRUEFE(wirft > 1 && y.sp[0].leben == voll, "ausgewichen und doch getroffen, %d Würfe", wirft);
    }
    {  // Runas Schild wirft zurück, auch für den Freund daneben
        Welt x = neu(2, false, 5, 0);
        int zurueck = 0;
        const int voll = x.sp[1].leben;
        for (int t = 0; t < 900; t++) {
            x.turmZuletzt = 0;  // immer auf den Freund
            setze(x, 0, {8.9f, -2}), setze(x, 1, {8, -2}), x.sp[0].blick = {0, -1};
            E4 e;
            for (auto& s : x.gs) e[0].abwehr |= s.lebt && s.korn && s.art == GA::Feind;
            x.tick(e), zurueck += zaehl(x, EA::HagelZurueck);
        }
        PRUEFE(zurueck >= 2 && x.sp[1].leben == voll, "Schild: %d zurück, Freund %d von %d", zurueck, x.sp[1].leben, voll);
    }
}
static int ritterDa(Welt& x) {
    for (int i = 0; i < 2; i++) x.zwei[size_t(i)].offen = true;
    setze(x, 0, {98, 0});
    x.tick({});
    for (auto& g : x.ge) g.lebt = false;
    const int s = x.erzeuge(Art::Hagelritter, {103, 0});
    for (int t = 0; t < 120 && x.ge[size_t(s)].z == GZ::Entsteht; t++) x.tick({});
    return s;
}
static void nur(Welt& x, int s) {  // die anderen aus der Welle stören hier nur
    for (int i = 0; i < MAX_GEGNER; i++)
        if (i != s) x.ge[size_t(i)].lebt = false;
}
static void ritter() {
    Welt x = neu(1, false, 5, 0);
    const int s = ritterDa(x);
    auto& g = x.ge[size_t(s)];
    const int voll = g.leben;
    int klonk = 0, knackt = 0, zu = 0, wirft = 0;
    for (int t = 0; t < 300; t++) {  // Draufhauen bringt nichts
        x.sp[0].leben = 60, x.sp[0].pos = g.pos - V2{1.2f, 0}, x.sp[0].blick = {1, 0};
        E4 e;
        e[0].weg = {.21f, 0}, e[0].angriff = t % 30 < 2;
        nur(x, s), x.tick(e), klonk += zaehl(x, EA::RitterKlonk);
    }
    PRUEFE(g.leben == voll && klonk > 3, "im Panzer verletzt: %d von %d, %d Klonk", g.leben, voll, klonk);
    for (int t = 0; t < 1500 && !knackt; t++) {  // sein eigenes Korn schon
        auto& p = x.sp[0];
        p.leben = 60, p.pos = {96, 0}, p.blick = norm(g.pos - p.pos);
        E4 e;
        e[0].weg = p.blick * .21f;
        for (auto& q : x.gs)
            if (q.lebt && q.korn && q.art == GA::Feind && laenge(q.pos - p.pos) < 2.f) e[0].angriff = !p.vorher.angriff;
        nur(x, s), x.tick(e), knackt += zaehl(x, EA::RitterKnackt), wirft += zaehl(x, EA::HagelWirft);
    }
    PRUEFE(knackt == 1 && !imPanzer(g) && wirft >= 1, "geknackt %d, geworfen %d", knackt, wirft);
    Welt y = x;
    for (int t = 0; t < 600 && !zu; t++) y.sp[0].pos = {92, 6}, y.sp[0].leben = 60, nur(y, s), y.tick({}), zu += zaehl(y, EA::RitterZu);
    PRUEFE(zu == 1 && imPanzer(y.ge[size_t(s)]), "friert nicht wieder zu");
    for (int t = 0; t < 400 && g.lebt; t++) {
        x.sp[0].leben = 60, x.sp[0].pos = g.pos - V2{1, 0}, x.sp[0].blick = {1, 0};
        E4 e;
        e[0].weg = {.21f, 0}, e[0].angriff = t % 24 < 2;
        nur(x, s), x.tick(e);
    }
    PRUEFE(!g.lebt, "ohne Panzer lebt er noch: %d", g.leben);
    int zeit = 0;
    for (uint32_t saat = 1; saat <= 6; saat++) {  // drei Computerfreunde gegen zwei Ritter
        Welt z = neu(3, true, saat);
        z.zwei[0].offen = z.zwei[1].offen = true;
        for (auto& t : z.tuerme) t.heil = 0;
        for (int i = 0; i < 3; i++) setze(z, i, {86, float(i) * 1.5f - 1.5f});
        int t = 0;
        for (; t < 150 * TAKT && !z.gewonnen && !z.verloren; t++) {
            E4 e;
            for (int i = 0; i < 3; i++) e[size_t(i)] = computerspieler(z, i, .8f);
            z.tick(e);
        }
        PRUEFE(z.gewonnen, "Saat %u: nach %d s nicht fertig, Kampf %d", saat, t / TAKT, z.kampf);
        zeit += t / TAKT;
    }
    printf("  Kampf gegen zwei Hagelritter: %d s\n", zeit / 6);
}
static void bruecke() {
    for (uint32_t saat = 1; saat <= 5; saat++) {
        Welt x = neu(3, true, saat);
        for (int i = 0; i < 3; i++) setze(x, i, {30, float(i) - 1.f});
        int t = 0, blasen = 0;
        for (; t < 90 * TAKT && !x.zwei[0].offen; t++) {
            E4 e;
            for (int i = 0; i < 3; i++) e[size_t(i)] = computerspieler(x, i, .8f);
            x.tick(e), blasen += zaehl(x, EA::Blase);
        }
        if (spur) printf("  Zugbrücke, Saat %u: %d s, %d Blasen\n", saat, t / TAKT, blasen);
        PRUEFE(x.zwei[0].offen && x.tuerme[1].heil <= 0 && x.tuerme[2].heil <= 0, "Saat %u: Brücke nach %d s noch oben", saat, t / TAKT);
    }
}
static Welt anKanone(int n, bool computer, uint32_t saat = 5) {
    Welt x = neu(n, computer, saat);
    x.zwei[0].offen = true;
    for (auto& t : x.tuerme) t.heil = 0;
    for (int i = 0; i < n; i++) setze(x, i, {58, float(i) * 1.6f - 2.4f});
    return x;
}
static void kanone() {
    {  // leer, dann ohne Zieler, dann richtig
        Welt x = anKanone(3, false);
        auto lauf = [&](int takte, bool zielt, bool feuert, float weg) {
            struct { int klack = 0, was = 0, bumm = 0, trifft = 0, daneben = 0; } r;
            for (int t = 0; t < takte; t++) {
                for (int i = 0; i < 3; i++) x.sp[size_t(i)].leben = 20, x.sp[size_t(i)].schutz = 3, x.sp[size_t(i)].z = SZ::Frei;
                setze(x, 0, x.hkPlatz(1, HK_ZIELEN)), setze(x, 1, x.hkPlatz(1, HK_FEUERN)), setze(x, 2, {55, 7});
                E4 e;
                e[0].hilf = zielt, e[0].weg = {0, weg};
                e[1].hilf = feuert && t % 30 == 29;
                x.tick(e);
                for (auto& q : x.ereignisse) {
                    if (q.art == EA::KanoneKlack) r.klack++, r.was = int(q.nach.x);
                    r.bumm += q.art == EA::KanoneBumm, r.trifft += q.art == EA::KanoneTrifft, r.daneben += q.art == EA::KanoneDaneben;
                }
            }
            return r;
        };
        auto a = lauf(40, true, true, 0);
        PRUEFE(a.klack == 1 && a.was == 1 && !a.bumm, "leer: %d Klack, Art %d", a.klack, a.was);
        x.kanone.geladen = true;
        lauf(60, false, false, 0);
        a = lauf(40, false, true, 0);
        PRUEFE(a.klack == 1 && a.was == 2 && !a.bumm, "ohne Zieler: %d Klack, Art %d", a.klack, a.was);
        x.kanone.auf = 0, x.kanone.aufT = 0, x.kanone.zeigt = 1;
        a = lauf(75, true, true, 0);
        PRUEFE(a.bumm == 1 && a.daneben == 1 && !a.trifft, "falsche Luke: %d Bumm, %d daneben", a.bumm, a.daneben);
        x.kanone.geladen = true, x.kanone.auf = 0, x.kanone.aufT = 0;
        lauf(140, true, false, -1);
        PRUEFE(x.kanone.zeigt < -1, "nach oben gedreht: %.2f", x.kanone.zeigt);
        x.kanone.zeigt = -.95f, x.kanone.auf = 0, x.kanone.aufT = 0;
        a = lauf(75, true, true, 0);
        PRUEFE(a.trifft == 1 && x.kanone.treffer == 1, "Treffer %d", a.trifft);
    }
    {  // Hagel aus der Burg bleibt liegen und lässt sich laden
        Welt x = anKanone(3, false);
        int liegt = 0, nimmt = 0, laedt = 0;
        for (int t = 0; t < 900 && !laedt; t++) {
            for (int i = 0; i < 3; i++) x.sp[size_t(i)].schutz = 3;
            setze(x, 1, {55, 5}), setze(x, 2, {55, 7});
            E4 e;
            const HagelKorn* q = nullptr;
            for (auto& c : x.kanone.korn)
                if (c.lebt) q = &c;
            const V2 d = (x.kanone.traegt[0] ? x.hkPlatz(1, HK_LADEN) : q ? q->pos : x.sp[0].pos) - x.sp[0].pos;
            if (laenge(d) > .1f) e[0].weg = norm(d);
            x.tick(e), liegt += zaehl(x, EA::KornLiegt), nimmt += zaehl(x, EA::KornNimmt), laedt += zaehl(x, EA::KornLaedt);
        }
        PRUEFE(laedt == 1 && nimmt >= 1 && liegt >= 2 && x.kanone.geladen, "%d liegen, %d genommen, %d geladen", liegt, nimmt, laedt);
    }
    for (int n = 3; n <= 4; n++)
        for (int faul = 0; faul < 2; faul++)  // faul: einer schaut nur zu, dann schaffen es die anderen auch, nur langsamer
            for (uint32_t saat = 1; saat <= 4; saat++) {
                Welt x = anKanone(n, true, saat);
                if (faul) x.sp[0].computer = false, setze(x, 0, {54, 6});
                int t = 0, blasen = 0, schuesse = 0;
                for (; t < 150 * TAKT && !x.zwei[1].offen; t++) {
                    E4 e;
                    for (int i = faul; i < n; i++) e[size_t(i)] = computerspieler(x, i, .8f);
                    if (faul) x.sp[0].schutz = 3;
                    x.tick(e), blasen += zaehl(x, EA::Blase), schuesse += zaehl(x, EA::KanoneBumm);
                }
                if (spur) printf("  Kanone, %d Computer, faul %d: %d s, %d Schüsse, %d Blasen\n", n, faul, t / TAKT, schuesse, blasen);
                PRUEFE(x.zwei[1].offen, "%d Helden, faul %d, Saat %u: nach %d s erst %d Treffer", n, faul, saat, t / TAKT, x.kanone.treffer);
            }
    for (int rolle = 0; rolle < 3; rolle++) {  // der Mensch nimmt sich einen Platz, die anderen beiden füllen auf
        Welt x = anKanone(3, true, 3);
        x.sp[0].computer = false;
        int t = 0;
        for (; t < 120 * TAKT && !x.zwei[1].offen; t++) {
            E4 e;
            for (int i = 0; i < 3; i++) e[size_t(i)] = computerspieler(x, i, .9f);
            Welt y = x;
            y.sp[0].computer = true, y.sp[1].computer = y.sp[2].computer = false;  // so spielt er seinen Platz
            if (rolle) setze(x, 0, x.hkPlatz(1, rolle)), e[0] = {}, e[0].hilf = rolle == HK_ZIELEN || (x.kanone.geladen && x.hkTrifft() && t % 20 < 3);
            if (rolle == HK_ZIELEN && x.kanone.auf >= 0) e[0].weg.z = std::clamp((float(x.kanone.auf - 1) - x.kanone.zeigt) * 5, -1.f, 1.f);
            x.sp[0].schutz = 3;
            x.tick(e);
        }
        PRUEFE(x.zwei[1].offen, "Mensch auf Platz %d: nach %d s erst %d Treffer", rolle, t / TAKT, x.kanone.treffer);
    }
}
static void ruhig() {  // Computerfreunde an der Kanone zappeln nicht: selten Richtung umkehren
    Welt x = anKanone(3, true, 2);
    int kehrt = 0;
    std::array<V2, 3> alt{};
    for (int t = 0; t < 30 * TAKT && !x.zwei[1].offen; t++) {
        E4 e;
        for (int i = 0; i < 3; i++) {
            e[size_t(i)] = computerspieler(x, i, .8f);
            const V2 v = e[size_t(i)].weg;
            if (laenge(v) > .2f && laenge(alt[size_t(i)]) > .2f && punkt(norm(v), norm(alt[size_t(i)])) < -.5f && !x.kanone.haelt[size_t(i)]) kehrt++;
            alt[size_t(i)] = v;
        }
        x.tick(e);
    }
    PRUEFE(kehrt < 40, "%d-mal umgekehrt", kehrt);
}
static void ruestung() {
    Welt x = neu(1, false);
    const int voll = x.sp[0].maxLeben;
    x.sp[0].gold = 1 << int(Gold::Ruestung);
    x.tick({}), x.tick({});
    PRUEFE(x.sp[0].maxLeben == voll + GOLD_HERZ && x.sp[0].leben == voll + GOLD_HERZ, "mit Rüstung %d statt %d", x.sp[0].maxLeben, voll + GOLD_HERZ);
    x.spiel.art = SA::Kristalle;
    PRUEFE(!x.gold(0, Gold::Ruestung), "wirkt im Minispiel");
    x.spiel.art = SA::Keins, x.sp[0].gold = 0, x.tick({});
    PRUEFE(x.sp[0].maxLeben == voll, "ausgezogen und doch %d", x.sp[0].maxLeben);
}
int main(int n, char** a) {
    spur = n > 1 && !strcmp(a[1], "spur");
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(PROBE, "W-3");
    turm(), ritter(), bruecke(), kanone(), ruhig(), ruestung();
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
