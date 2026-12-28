// 7-1 „Achtung, Treibsand!": Treibsand für Helden und Gegner, der Rollskorpion, der fliegende Teppich und die Computerspieler darin.
// Aufruf: test_wueste [Runden]. Gibt Dauer und Zwischenfälle je Stufe und Spielerzahl aus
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
constexpr int SKORPIONE = 0, SENKE = 1, TEPPICH = 2;  // Kampfplätze
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt neu(int wo, int n, Stufe st, uint32_t saat = 5, bool freunde = false, int held = 0) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = (held + i) % HELDEN;
    x.starteLevel(werte, plan, st, h, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = freunde;
    x.nurSpielen(wo);
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static E4 taste(V2 weg, bool a = false, bool b = false, bool r = false) {
    E4 e{};
    e[0].weg = weg, e[0].angriff = a, e[0].hoch = b, e[0].renn = r;
    return e;
}
static void leer(Welt& x) {
    for (auto& g : x.ge) g.lebt = false;
}
static void treibsand() {
    for (int held = 0; held < HELDEN; held++) {  // hineinsinken, unten durch, am anderen Feld hoch in die Luft. Danach trägt der Sand eine Weile
        Welt x;
        x.starteLevel(werte, plan, Stufe::Mittel, {held, -1, -1, -1}, 5);
        const V2 a = plan.treibsand[0].pos, b = plan.treibsand[1].pos;
        x.sp[0].pos = a + V2{1.6f, 0};
        int zieht = 0, sinkt = 0, raus = 0, bis = 0;
        float hoch = 0;
        for (int t = 0; t < 400 && !raus; t++) x.tick(NIX), zieht += war(x, EA::SandZieht), sinkt += war(x, EA::SandSinkt), raus += war(x, EA::SandRaus), bis = t;
        PRUEFE(zieht == 1 && sinkt == 1 && raus == 1 && laenge(x.sp[0].pos - b) < .5f && bis < 260, "Held %d: zieht %d sinkt %d raus %d nach %d", held, zieht, sinkt, raus, bis);
        for (int t = 0; t < 100; t++) x.tick(NIX), hoch = std::max(hoch, x.sp[0].y), sinkt += war(x, EA::SandSinkt);
        PRUEFE(hoch > PODEST_H[3] + .2f && x.sp[0].y == 0 && x.sp[0].leben == x.sp[0].maxLeben && sinkt == 1, "Held %d: Höhe %.1f, sinkt %d", held, hoch, sinkt);
        for (int t = 0; t < 400; t++) x.tick(NIX), sinkt += war(x, EA::SandSinkt);
        PRUEFE(sinkt >= 2, "Held %d: zurück geht es nicht", held);
    }
    {  // Wer läuft, rennt oder springt, kommt immer heraus und quer hindurch
        for (int wie = 0; wie < 3; wie++) {
            Welt x;
            x.starteLevel(werte, plan, Stufe::Mittel, {0, -1, -1, -1}, 5);
            x.sp[0].pos = plan.treibsand[0].pos - V2{3.5f, 0};
            int sinkt = 0;
            for (int t = 0; t < 160; t++) x.tick(taste({1, 0}, false, wie == 1 && t % 40 < 4, wie == 2)), sinkt += war(x, EA::SandSinkt);
            PRUEFE(!sinkt && x.sp[0].pos.x > plan.treibsand[0].pos.x + 3, "Art %d: sinkt %d, steht bei %.1f", wie, sinkt, x.sp[0].pos.x);
            Welt y;
            y.starteLevel(werte, plan, Stufe::Mittel, {0, -1, -1, -1}, 5);
            y.sp[0].pos = plan.treibsand[0].pos, sinkt = 0;
            for (int t = 0; t < 70; t++) y.tick(t < 30 ? NIX : taste({0, 1}, false, wie == 1 && t % 40 < 4, wie == 2)), sinkt += war(y, EA::SandSinkt);
            PRUEFE(!sinkt && laenge(y.sp[0].pos - plan.treibsand[0].pos) > 1.8f, "Art %d: kommt nicht heraus, sinkt %d", wie, sinkt);
        }
    }
    for (int wer = 0; wer < 5 * 2 * 2; wer++) {  // Blase mitten im Sand: Mensch und Computerfreund können sie befreien, ohne selbst zu versinken
        const int held = wer % 5;
        const bool mensch = wer < 10, kampf = wer / 5 % 2;
        Welt x;
        x.starteLevel(werte, plan, Stufe::Mittel, {held, (held + 1) % 5, -1, -1}, 5);
        x.sp[0].computer = !mensch;
        const V2 s = plan.treibsand[0].pos;
        x.sp[1].pos = s + V2{kampf ? .5f : 0.f, 0}, x.sp[1].z = SZ::Blase, x.sp[1].t = 0, x.sp[1].leben = 0;
        x.sp[0].pos = s + V2{mensch ? 1.1f : -4.f, 0};
        bool frei = false;
        int sinkt = 0;
        for (int t = 0; t < 12 * TAKT && !frei; t++) {
            auto e = NIX;
            if (mensch) e[0].sprung = true;
            else e[0] = computerspieler(x, 0, .8f);
            x.tick(e), sinkt += war(x, EA::SandSinkt), frei = x.sp[1].z != SZ::Blase;
        }
        PRUEFE(frei && !sinkt, "Blase im Sand, Held %d %s: frei %d, versunken %d", held, mensch ? "Mensch" : "Computer", frei, sinkt);
    }
    const auto weit = LevelPlan::lade(lies("data/level-7-3.json"), "7-3");  // hier liegt die Insel am weitesten draußen
    for (bool freund : {true, false}) {  // Steht hinten auf der Insel ein Computerfreund, geht es trotzdem hinaus. Ein Mensch dort hinten hält einen zurück
        Welt x;
        x.starteLevel(werte, weit, Stufe::Mittel, {0, 1, -1, -1}, 5);
        const V2 insel = weit.treibsand[1].pos, unten = weit.treibsand[0].pos;
        x.sp[1].computer = freund;
        x.sp[0].pos = insel, x.sp[1].pos = insel - V2{3, 2};
        bool drueben = false, folgt = false;
        for (int t = 0; t < 20 * TAKT && !folgt && (drueben || t < 6 * TAKT); t++) {
            auto e = NIX;
            if (drueben) e = taste({1, 0});
            if (freund) e[1] = computerspieler(x, 1, .8f);
            x.tick(e), drueben |= laenge(x.sp[0].pos - unten) < 3, folgt = drueben && x.sp[1].pos.z > unten.z - 9;
        }
        PRUEFE(drueben == freund && folgt == freund, "Computerfreund %d: drüben %d, folgt %d", freund, drueben, folgt);
    }
    {  // Auf das hohe Podest kommt man nur mit dem Schwung, und die Insel hat keinen anderen Zugang
        const V2 podest = std::find_if(plan.dinge.begin(), plan.dinge.end(), [](auto& d) { return d.art == DA::Podest && d.nr == 3; })->pos;
        Welt x;
        x.starteLevel(werte, plan, Stufe::Mittel, {0, -1, -1, -1}, 5);
        x.sp[0].pos = plan.treibsand[0].pos;
        bool oben = false;
        for (int t = 0; t < 400 && !oben; t++) {
            const V2 d = podest - x.sp[0].pos;
            x.tick(taste(x.sp[0].y > .3f && laenge(d) > .15f ? norm(d) : V2{}));
            oben = x.sp[0].y > PODEST_H[3] - .05f && x.sp[0].vy == 0 && laenge(d) < 1.2f;
        }
        PRUEFE(oben, "Podest nicht erreicht: %.1f %.1f Höhe %.1f", x.sp[0].pos.x, x.sp[0].pos.z, x.sp[0].y);
        for (int k : {2, 6}) {
            Welt y;
            y.starteLevel(werte, plan, Stufe::Mittel, {0, -1, -1, -1}, 5);
            y.nurSpielen(k == 2 ? SKORPIONE : TEPPICH), y.kampfZahl = 99;
            y.sp[0].pos = plan.treibsand[size_t(k)].pos;
            for (int t = 0; t < 180; t++) y.tick(NIX);
            PRUEFE(y.sp[0].pos.z < -8.5f, "Insel %d nicht erreicht: %.1f %.1f", k, y.sp[0].pos.x, y.sp[0].pos.z);
            // Zu zweit: Einer sinkt ein, der andere steht ganz unten am Weg. Er darf auf die Insel und dort bleiben
            Welt z;
            z.starteLevel(werte, plan, Stufe::Mittel, {0, 2, -1, -1}, 5);
            z.nurSpielen(k == 2 ? SKORPIONE : TEPPICH), z.kampfZahl = 99;
            z.sp[0].pos = plan.treibsand[size_t(k)].pos, z.sp[1].pos = {plan.treibsand[size_t(k)].pos.x + 3, 7.4f};
            const V2 kiste = std::find_if(plan.dinge.begin(), plan.dinge.end(), [&](auto& d) { return d.art == (k == 2 ? DA::Klangkiste : DA::Goldtruhe); })->pos;
            for (int t = 0; t < 420; t++) z.tick(t < 160 ? NIX : taste(laenge(kiste - z.sp[0].pos) > 1.2f ? norm(kiste - z.sp[0].pos) : V2{}));
            PRUEFE(laenge(z.sp[0].pos - kiste) < 1.6f && z.sp[1].pos.z > 6, "Insel %d zu zweit: %.1f %.1f, der andere %.1f", k, z.sp[0].pos.x, z.sp[0].pos.z, z.sp[1].pos.z);
        }
    }
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore})  // Gegner stecken fest, danach trägt der Sand sie. Ein Schlag zählt doppelt
        for (Art a : {Art::Knochling, Art::Krieger, Art::Topfling, Art::Skorpion}) {
            int leben[2]{};
            for (int sand = 0; sand < 2; sand++) {
                Welt x = neu(SENKE, 1, st);
                leer(x);
                const V2 q = plan.treibsand[4].pos;
                const int k = x.erzeuge(a, sand ? q : q + V2{4, 4});
                x.sp[0].pos = {98, 10};
                int steckt = 0;
                for (int t = 0; t < 60 && !steckt; t++) x.tick(NIX), steckt += war(x, EA::SandSteckt);
                auto& g = x.ge[size_t(k)];
                PRUEFE(steckt == sand, "Stufe %d Art %d: steckt %d", int(st), int(a), steckt);
                if (!sand) g.z = GZ::Betaeubt, g.t = 0, g.dauer = 300;
                const V2 p0 = g.pos;
                g.leben = g.maxLeben = 200;
                x.sp[0].pos = g.pos + V2{1.4f, 0}, x.sp[0].blick = {-1, 0};
                for (int t = 0; t < 60; t++) {
                    E4 e = taste({}, t % 20 < 3);
                    e[0].ziel = {-1, 0};
                    x.sp[0].leben = x.sp[0].maxLeben, x.tick(e);
                }
                leben[sand] = 200 - g.leben;
                if (!sand) continue;
                PRUEFE(laenge(g.pos - p0) < .5f, "steckt nicht fest");
                int noch = 0, frei = 0;
                for (int t = 0; t < 400 && frei < 90; t++) x.sp[0].pos = {76, 10}, x.sp[0].leben = x.sp[0].maxLeben, x.tick(NIX), noch += std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == EA::SandSteckt && int(e.wert) == k; }), frei += g.lebt && g.sand <= 0;
                PRUEFE(!noch && frei >= 90, "Stufe %d Art %d: gleich wieder %d, frei %d", int(st), int(a), noch, frei);
            }
            if (a == Art::Knochling || a == Art::Krieger) PRUEFE(leben[1] > leben[0] * 1.2f, "Art %d: Schaden %d im Sand, %d sonst", int(a), leben[1], leben[0]);
        }
}
static void skorpione() {
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {  // Bleibt man stehen, sitzt der Stich. Geht man zur Seite, steckt er
        for (bool weg : {false, true}) {
            Welt x = neu(SKORPIONE, 1, st);
            leer(x);
            const int k = x.erzeuge(Art::Skorpion, x.feldMitte());
            int sitzt = 0, steckt = 0, an = 0, lang = 0;
            x.sp[0].pos = x.feldMitte() + V2{2.2f, 0};
            for (int t = 0; t < 300 && !sitzt && !steckt; t++) {
                an += war(x, EA::StichAnsage);
                x.tick(weg && an ? taste({0, 1}) : NIX), sitzt += war(x, EA::StichSitzt), steckt += war(x, EA::StichSteckt);
            }
            if (!weg && st == Stufe::Leicht && steckt && x.sp[0].schutz > 50) sitzt = 1, steckt = 0;  // auf Leicht schubst nicht jeder Stich
            PRUEFE(sitzt == !weg && steckt == weg, "Stufe %d weg %d: sitzt %d, steckt %d", int(st), weg, sitzt, steckt);
            if (!weg) continue;
            auto& g = x.ge[size_t(k)];
            PRUEFE(stachelSteckt(g), "steckt nicht");
            g.leben = g.maxLeben = 200;
            for (int t = 0; t < 400 && stachelSteckt(g); t++, lang++) {  // Schläge befreien ihn nicht vorzeitig
                x.sp[0].pos = g.pos + V2{0, 1.4f}, x.sp[0].leben = x.sp[0].maxLeben;
                E4 e = taste({}, t % 20 < 3);
                e[0].ziel = {0, -1};
                x.tick(e);
            }
            PRUEFE(lang > 60 && lang < 160 && g.leben < 190, "Stufe %d: steckt %d Takte, Leben %d", int(st), lang, g.leben);
        }
    }
    {  // Das Rad: durch das Ziel hindurch, im Bogen
        Gegner g;
        g.von = {0, 0}, g.nach = {8, 0};
        for (int seite : {-1, 1}) {
            g.praller = seite;
            float nah = 9, breit = 0;
            for (float s = 0; s < radLang(g); s += .05f) nah = std::min(nah, laenge(radOrt(g, s) - g.nach)), breit = std::max(breit, std::fabs(radOrt(g, s).z));
            PRUEFE(nah < .1f && breit > 1 && laenge(radOrt(g, 0) - g.von) < .01f && radLang(g) > 12, "Seite %d: Abstand %.2f, Bauch %.1f, Länge %.1f", seite, nah, breit, radLang(g));
        }
    }
    int gerollt = 0, getroffen = 0, gekippt = 0, geklonkt = 0, geblockt = 0, sand = 0;
    for (uint32_t saat = 1; saat <= 14; saat++) {
        Welt x = neu(saat % 2 ? SKORPIONE : SENKE, 1, Stufe::Mittel, saat);
        leer(x);
        const int k = x.erzeuge(Art::Skorpion, x.feldMitte() + V2{-6, float(saat % 5) - 2});
        auto& g = x.ge[size_t(k)];
        for (int t = 0; t < 1500; t++) {
            if (t % 500 == 0) g.leben = g.maxLeben;
            E4 e = NIX;
            if (g.z != GZ::Ansage && g.z != GZ::Betaeubt) x.sp[0].pos = g.pos + norm(x.feldMitte() - g.pos + V2{.1f, 0}) * 7.f;
            const V2 zu = g.pos - x.sp[0].pos;
            if (saat % 3 == 1 && g.rutscht) e[0].abwehr = true, e[0].weg = norm(zu) * .3f;               // Schild
            if (saat % 3 == 2 && g.rutscht && laenge(zu) < 2.2f) e[0].angriff = t % 8 < 3, e[0].ziel = norm(zu);  // hauen
            const bool roll = g.rutscht;
            x.sp[0].leben = x.sp[0].maxLeben;
            x.tick(e);
            gerollt += war(x, EA::RadRollt), gekippt += war(x, EA::RadKippt), geklonkt += war(x, EA::RadKlonk), sand += war(x, EA::SandSteckt);
            getroffen += roll && war(x, EA::Schmerz), geblockt += roll && (war(x, EA::Block) || war(x, EA::PerfekterBlock));
        }
    }
    printf("  Rad: gerollt %d, getroffen %d, gekippt %d, abgeprallt %d, geblockt %d, im Sand %d\n", gerollt, getroffen, gekippt, geklonkt, geblockt, sand);
    PRUEFE(gerollt > 20 && getroffen > 3 && gekippt > 5 && geklonkt > 0 && geblockt > 0, "Rad zu selten");
}
static void teppich() {
    {  // Ohne Drücken streift er den Sand, mit Drücken steigt er. Weh tut nichts
        Welt x = neu(TEPPICH, 1, Stufe::Mittel);
        PRUEFE(x.tpLaeuft() && x.spiel.runde == 1, "startet nicht");
        int streift = 0, noch = 0;
        const int leben = x.sp[0].leben;
        for (int t = 0; t < 20 * TAKT; t++) x.tick(NIX), streift += war(x, EA::TpStreift), noch += war(x, EA::TpNochmal);
        PRUEFE(streift > 4 && x.sp[0].leben == leben, "streift %d", streift);
        Welt y = neu(TEPPICH, 1, Stufe::Mittel);
        float hoch = 0;
        for (int t = 0; t < 6 * TAKT; t++) y.teppich.dinge.clear(), y.tick(taste({}, false, t % 12 < 4)), hoch = std::max(hoch, y.teppich.y);
        PRUEFE(hoch > TP_OBEN - .5f && hoch <= TP_OBEN, "steigt nur auf %.1f", hoch);
    }
    {  // Das Abheben ist genau einmal zu hören. Zerfranst: Die Kristalle zählen wieder ab dem Anfang der Strecke
        Welt x = neu(TEPPICH, 1, Stufe::Mittel);
        int los = 0;
        for (int t = 0; t < 4 * TAKT; t++) x.tick(NIX), los += war(x, EA::TpLos);
        x.teppich.sicher = 7, x.teppich.kristalle = 40, x.teppich.faden = 0, x.tick(NIX);
        PRUEFE(los == 1 && x.teppich.kristalle == 7, "abgehoben %d, Kristalle %d", los, x.teppich.kristalle);
    }
    for (int st = 0; st < 3; st++)  // Wer gar nichts drückt, kommt nie zur Oase
        for (int n : {1, 2, 4}) {
            Welt x = neu(TEPPICH, n, Stufe(st));
            for (int t = 0; t < 300 * TAKT && x.tpLaeuft(); t++) x.tick(NIX);
            PRUEFE(x.tpLaeuft() && x.spiel.runde < 3, "Stufe %d, %d Helden: Nichtstun kommt bis Strecke %d", st, n, x.spiel.runde);
        }
    {  // Der Sand kostet ab Mittel einen Faden, auf Leicht keinen
        for (int st : {0, 1}) {
            Welt x = neu(TEPPICH, 1, Stufe(st));
            while (x.teppich.ein) x.tick(NIX);
            const int vor = x.teppich.faden;
            for (int t = 0; t < 4 * TAKT && !war(x, EA::TpStreift); t++) x.teppich.dinge.clear(), x.tick(NIX);
            PRUEFE(x.teppich.faden == vor - st, "Stufe %d: %d von %d Fäden", st, x.teppich.faden, vor);
        }
    }
    {  // Wer vorn sitzt und drückt, hebt die Nase, wer hinten sitzt, das Heck
        for (int wer : {0, 3}) {
            Welt x = neu(TEPPICH, 4, Stufe::Mittel);
            while (x.teppich.ein) x.tick(NIX);
            float neig = 0;
            for (int t = 0; t < 30; t++) {
                E4 e{};
                e[size_t(wer)].hoch = t < 3;
                x.teppich.dinge.clear(), x.tick(e), neig += x.teppich.neig;
            }
            PRUEFE(wer == 0 ? neig > .5f : neig < -.5f, "Held %d drückt: Neigung %.2f", wer, neig);
        }
    }
    {  // Anstoßen: ein Faden weniger, einer hängt, strampelt sich hoch. Der Letzte fällt nie
        Welt x = neu(TEPPICH, 3, Stufe::Mittel);
        while (x.teppich.ein) x.tick(NIX);
        const int vor = x.teppich.faden;
        for (int n = 0; n < 4; n++) x.teppich.wackelt = 0, x.teppich.faden = 5, x.wuestePruef(1);
        int haengt = 0, hoch = 0;
        for (int i = 0; i < 3; i++) haengt += x.teppich.haengt[size_t(i)] > 0;
        PRUEFE(haengt == 2, "%d hängen", haengt);
        int lang = 0;
        for (int t = 0; t < 400 && hoch < 2; t++) {
            E4 e{};
            for (int i = 0; i < 3; i++) e[size_t(i)].hoch = t % 16 < 3;
            x.teppich.dinge.clear(), x.tick(e), hoch += war(x, EA::TpHoch), lang = t;
        }
        PRUEFE(hoch == 2 && lang < 120 && vor > 3, "hoch %d nach %d, Fäden %d", hoch, lang, vor);
    }
}
static void computer(int runden) {
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            int geschafft = 0, dauer = 0, rumst = 0, noch = 0, ringe = 0, kristalle = 0, weg = 0, klaut = 0, streift = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(TEPPICH, n, Stufe(st), uint32_t(100 + r * 7 + n), true, r);
                int t = 0;
                for (; t < 240 * TAKT && x.tpLaeuft(); t++) {
                    E4 e{};
                    for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .75f);
                    x.tick(e);
                    rumst += war(x, EA::TpRumst), noch += war(x, EA::TpNochmal), ringe += war(x, EA::TpRing), kristalle += war(x, EA::TpKristall), weg += war(x, EA::TpGeierWeg), klaut += war(x, EA::TpKlaut), streift += war(x, EA::TpStreift);
                    for (int i = 0; i < n; i++) PRUEFE(std::isfinite(x.sp[size_t(i)].y) && x.sp[size_t(i)].y < 14, "Held %d Höhe %.1f", i, x.sp[size_t(i)].y);
                }
                geschafft += !x.tpLaeuft(), dauer += t;
            }
            printf("  Teppich Stufe %d, %d Spieler: %d von %d, %3d s, Rums %.1f, neu %.1f, Ringe %.1f, Kristalle %.0f, Geier weg %.1f, klaut %.1f, Sand %.1f\n", st, n, geschafft, runden, dauer / runden / TAKT, float(rumst) / float(runden),
                   float(noch) / float(runden), float(ringe) / float(runden), float(kristalle) / float(runden), float(weg) / float(runden), float(klaut) / float(runden), float(streift) / float(runden));
            PRUEFE(geschafft >= (st == 3 ? runden / 2 : runden), "Stufe %d mit %d: nur %d von %d", st, n, geschafft, runden);
        }
}
int main(int argc, char** argv) {
    const int runden = argc > 1 ? std::atoi(argv[1]) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-7-1.json"), "7-1");
    treibsand(), skorpione(), teppich(), computer(runden);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
