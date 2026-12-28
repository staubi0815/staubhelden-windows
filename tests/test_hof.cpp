// „Unser Hof" aus 4-3: Kisten tragen, Türme bauen, vergrößern und tauschen, Tortendiebe, die vier Geschütze, Glocke, Neustart, Computerspieler.
// Aufruf: test_hof [Runden]. Gibt die Dauer je Stufe und Spielerzahl aus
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
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Hof) x.nurSpielen(int(k));
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static int zahl(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static void tippe(Welt& x, int i, bool y) {  // kurz Y oder A
    std::array<Eingabe, 4> e{};
    (y ? e[size_t(i)].sprung : e[size_t(i)].angriff) = true;
    x.tick(e);
    for (int t = 0; t < 12; t++) x.tick(NIX);
}
static const Flaeche& feld(const Welt& x) { return plan.kampf[size_t(x.kampf)].f; }
// Held i holt die erste Kiste dieser Art und stellt sie auf den Platz
static bool baue(Welt& x, int i, HT art, int platz) {
    if (x.hofTraegt(i) < 0) {
        int k = 0;
        while (k < int(x.hof.kiste.size()) && x.hof.kiste[size_t(k)].art != art) k++;
        if (k == int(x.hof.kiste.size())) {
            HofKiste q;
            q.art = art, q.pos = x.feldMitte() + V2{-6, 0};
            x.hof.kiste.push_back(q);
        }
        x.sp[size_t(i)].pos = x.hof.kiste[size_t(k)].pos + V2{0, -1};
        tippe(x, i, true);
        if (x.hofTraegt(i) != k) return false;
    }
    x.sp[size_t(i)].pos = hofPlatzOrt(feld(x), platz) + V2{0, 1.6f}, x.sp[size_t(i)].blick = {0, -1};
    tippe(x, i, true);
    return x.hof.turm[size_t(platz)].stufe > 0 && x.hof.turm[size_t(platz)].art == art;
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-4-3.json"), "4-3");
    puts("Wege: Alle führen vom Tor zur Torte, und jeder Punkt darauf wird wiedergefunden");
    {
        Welt x = neu(1, Stufe::Mittel);
        PRUEFE(x.hofLaeuft() && x.spiel.runde == 1 && x.hof.kiste.size() == 5, "startet nicht richtig: %zu Kisten", x.hof.kiste.size());
        for (int w = 0; w < HOF_WEGE; w++) {
            for (float s = 0; s < hofWegLang(w); s += .5f) {
                const float q = hofWegBei(feld(x), w, hofWegOrt(feld(x), w, s));
                PRUEFE(std::fabs(q - s) < .05f, "Weg %d: %.2f statt %.2f", w, q, s);
                for (int k = 0; k < HOF_PLAETZE; k++)
                    PRUEFE(laenge(hofWegOrt(feld(x), w, s) - hofPlatzOrt(feld(x), k)) > 1.9f, "Platz %d liegt auf Weg %d", k, w);
            }
            PRUEFE(laenge(hofWegOrt(feld(x), w, 99) - hofTorteOrt(feld(x))) < 2.2f, "Weg %d endet nicht an der Torte", w);
        }
    }
    puts("Bauen: aufheben, hinstellen, größer machen, tauschen. Wer getroffen wird, lässt fallen");
    {
        Welt x = neu(1, Stufe::Mittel);
        x.hof.kiste.resize(2), x.hof.kiste[0].art = x.hof.kiste[1].art = HT::Bogen;
        PRUEFE(baue(x, 0, HT::Bogen, 0) && x.hof.kiste.size() == 1, "kein Turm");
        PRUEFE(baue(x, 0, HT::Bogen, 0) && x.hof.turm[0].stufe == 2 && x.hof.kiste.empty(), "wird nicht größer");
        PRUEFE(!baue(x, 0, HT::Eis, 0) && x.hofTraegt(0) >= 0 && x.hof.turm[0].stufe == 2, "ein großer Turm bleibt");
        PRUEFE(baue(x, 0, HT::Eis, 1) && x.hof.kiste.empty(), "zweiter Platz geht nicht");
        PRUEFE(baue(x, 0, HT::Feuer, 1), "tauschen geht nicht");
        PRUEFE(x.hofTraegt(0) >= 0 && x.hof.kiste[0].art == HT::Eis, "der alte Turm ist verloren");
        x.sp[0].pos = {feld(x).a.x + 9, feld(x).mitte().z + 9};
        tippe(x, 0, false);
        PRUEFE(x.hofTraegt(0) >= 0, "A wirft die Kiste weg");
        tippe(x, 0, true);
        PRUEFE(x.hofTraegt(0) < 0 && x.hof.kiste.size() == 1, "Y stellt sie nicht ab");
    }
    puts("Los geht es mit der Glocke. Stehen noch Kisten da, erst beim zweiten Schlag. Ohne Glocke nach einer Weile auch");
    for (bool y : {true, false}) {
        Welt x = neu(1, Stufe::Mittel);
        x.sp[0].pos = hofGlockeOrt(feld(x)) + V2{0, 1.8f}, x.sp[0].blick = {0, -1};
        tippe(x, 0, y);
        PRUEFE(!x.hof.laeutet && x.hof.nochmal > 0, "läutet, obwohl noch Kisten da sind");
        x.hof.kiste.clear(), x.hof.nochmal = 0;
        tippe(x, 0, y);
        PRUEFE(x.hof.laeutet, "läutet nicht mit %s", y ? "Y" : "A");
        int t = 0;
        for (; t < 60 * TAKT && !x.hof.los; t++) x.tick(NIX);
        PRUEFE(t < 2 * TAKT, "nach der Glocke los nach %d Takten", t);
    }
    {
        Welt x = neu(1, Stufe::Mittel);
        x.hof.kiste.clear();
        int t = 0;
        for (; t < 60 * TAKT && !x.hof.los; t++) x.tick(NIX);
        PRUEFE(t > 13 * TAKT && t < 17 * TAKT, "alles steht, keiner läutet, los nach %d Takten", t);
        Welt y = neu(1, Stufe::Leicht);
        for (t = 0; t < 150 * TAKT && !y.hof.los; t++) y.tick(NIX);
        PRUEFE(t > 110 * TAKT && t < 122 * TAKT, "nichts steht, los nach %d Takten", t);
    }
    puts("Ein Dieb nimmt ein Stück, wird gefangen und das Stück ist wieder da. Entwischt er, ist es fort");
    for (bool fangen : {true, false}) {
        Welt x = neu(1, Stufe::Mittel);
        x.hof.los = 1, x.hof.gast.resize(2), x.hof.gast[0].wann = 0, x.hof.gast[1].wann = 1 << 28;
        x.sp[0].pos = x.feldMitte() + V2{0, 10};
        const int voll = x.hof.torte;
        int klaut = 0, heim = 0, fort = 0;
        for (int t = 0; t < 60 * TAKT && !heim && !fort; t++) {
            x.tick(NIX);
            klaut += zahl(x, EA::HofKlaut), heim += zahl(x, EA::HofHeim), fort += zahl(x, EA::HofFort);
            for (auto& g : x.ge)
                if (fangen && g.lebt && g.dieb == 6) x.sp[0].pos = g.pos + V2{.8f, 0}, x.sp[0].blick = {-1, 0}, tippe(x, 0, false), heim += x.hof.torte == voll;
        }
        PRUEFE(klaut == 1 && (fangen ? heim && !fort && x.hof.torte == voll : fort == 1 && x.hof.torte == voll - 1), "fangen %d: %d geklaut, %d heim, %d fort, %d von %d", fangen, klaut, heim, fort, x.hof.torte, voll);
    }
    puts("Türme schießen von selbst: Bogen, Mörser und Feuer tun weh, das Eis macht langsam");
    {
        float weit[5]{};
        int leben[5]{};
        for (int was = 0; was < 5; was++) {  // 0: kein Turm
            Welt x = neu(1, Stufe::Mittel);
            x.hof.kiste.clear();
            x.hof.los = 1, x.hof.gast.resize(1), x.hof.gast[0] = {0, 1, Art::Krieger, false};
            if (was)
                for (int k : {0, 1}) x.hof.turm[size_t(k)].stufe = 1, x.hof.turm[size_t(k)].art = HT(was - 1);
            x.sp[0].pos = x.feldMitte() + V2{0, 10};
            for (int t = 0; t < 9 * TAKT; t++) x.tick(NIX);
            for (auto& g : x.ge)
                if (g.lebt && g.dieb >= 5) weit[was] = hofWegBei(feld(x), g.jagt, g.pos), leben[was] = g.leben;
        }
        printf("  nach 9 s ohne, Bogen, Mörser, Eis, Feuer: %.1f %.1f %.1f %.1f %.1f m, Leben %d %d %d %d %d\n", weit[0], weit[1], weit[2], weit[3], weit[4], leben[0], leben[1], leben[2], leben[3], leben[4]);
        PRUEFE(leben[1] < leben[0] && leben[2] < leben[0] && leben[4] < leben[0] && weit[3] < weit[0] - 1, "ein Turm wirkt nicht");
    }
    for (int k = 0; k < HOF_PLAETZE; k++) {  // jeder Turm auf jedem Platz erreicht mindestens einen Weg
        Welt x = neu(1, Stufe::Mittel);
        for (HT a : {HT::Bogen, HT::Moerser, HT::Eis, HT::Feuer}) {
            float nah = 1e9f;
            for (int w = 0; w < HOF_WEGE; w++)
                for (float q = 0; q < hofWegLang(w); q += .5f) nah = std::min(nah, laenge(hofWegOrt(feld(x), w, q) - hofPlatzOrt(feld(x), k)));
            PRUEFE(nah < hofWeit(a, 1) - .3f, "Platz %d, Turm %d reicht nicht bis zum Weg: %.1f", k, int(a), nah);
        }
    }
    puts("Ist die Torte weg, beginnt die Runde neu, mit denselben Türmen und mehr Stücken");
    {
        Welt x = neu(2, Stufe::Mittel);
        baue(x, 0, HT::Bogen, 0), baue(x, 0, HT::Bogen, 1);
        x.haltepunkt = 1, x.hof.vorher = x.hof.turm, x.hof.torte = 0, x.hof.los = 1;
        const int voll = x.hof.voll;
        for (int t = 0; t < 8 * TAKT && (x.hof.torte == 0 || x.wellenPause > 0); t++) x.tick(NIX);
        PRUEFE(x.hof.torte > voll && x.hof.turm[0].stufe && x.hof.turm[1].stufe && x.spiel.runde == 2 && !x.hof.los, "Torte %d nach %d, Runde %d, Türme %d %d", x.hof.torte, voll, x.spiel.runde, x.hof.turm[0].stufe, x.hof.turm[1].stufe);
    }
    {  // Ohne einen einzigen Turm gewinnt auch auf Leicht niemand
        Welt x = neu(1, Stufe::Leicht);
        int neu_ = 0;
        for (int t = 0; t < 700 * TAKT && x.spiel.art == SA::Hof; t++) x.tick(NIX), neu_ += zahl(x, EA::Neustart);
        PRUEFE(x.spiel.art == SA::Hof && neu_ >= 1, "Nichtstun gewinnt, %d Neustarts", neu_);
    }
    {  // A mit einer Kiste abseits der Bauplätze: Klonk, die Kiste bleibt in der Hand
        Welt x = neu(1, Stufe::Leicht);
        x.sp[0].pos = x.hof.kiste[0].pos + V2{0, -1};
        tippe(x, 0, true);
        std::array<Eingabe, 4> e{};
        e[0].angriff = true;
        x.tick(e);
        PRUEFE(zahl(x, EA::HofKlonk) == 1 && x.hofTraegt(0) == 0, "keine Antwort auf A");
    }
    for (uint32_t saat = 1; saat < 5; saat++) {  // Danach tut keiner etwas: An der leeren Torte darf sich nichts stauen
        Welt x = neu(1, Stufe::Leicht, saat);
        x.hof.turm[5].stufe = 1, x.hof.turm[5].art = HT::Eis;
        int t = 0;
        for (; t < 1200 * TAKT && x.spiel.art == SA::Hof; t++) x.tick(NIX);
        PRUEFE(x.spiel.art != SA::Hof, "Saat %u: hängt in Runde %d, Torte %d", saat, x.spiel.runde, x.hof.torte);
    }
    for (int h = 0; h < 3; h++) {  // Y mitten im Schlag oder in der Rolle hebt danach auf, statt wegzurollen
        Welt x = neu(3, Stufe::Mittel);
        std::array<Eingabe, 4> e{};
        x.sp[size_t(h)].pos = x.hof.kiste[0].pos + V2{0, 1.1f};
        (h == 1 ? e[size_t(h)].renn : e[size_t(h)].angriff) = true;
        x.tick(e), x.tick(NIX), x.tick(NIX);
        if (h == 1) x.sp[size_t(h)].pos = x.hof.kiste[0].pos + V2{0, 1.1f};
        e = {}, e[size_t(h)].sprung = true;
        x.tick(e), x.tick(e);
        for (int t = 0; t < 24; t++) x.tick(NIX);
        PRUEFE(x.hofTraegt(h) >= 0, "Held %d: Y geht verloren", h);
    }
    {  // Der Mensch schaut nur zu: Die Freunde bauen nach acht Sekunden trotzdem alles
        Welt x = neu(2, Stufe::Mittel);
        x.sp[1].computer = true;
        x.sp[0].pos = x.hof.kiste[0].pos + V2{1.5f, 0};
        for (int t = 0; t < 60 * TAKT && !x.hof.kiste.empty(); t++) {
            std::array<Eingabe, 4> e{};
            e[1] = computerspieler(x, 1, .6f);
            x.tick(e);
        }
        PRUEFE(x.hof.kiste.empty(), "%zu Kisten stehen noch", x.hof.kiste.size());
    }
    for (float koennen : {.3f, .7f})
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
        printf("Stufe %d, Sekunden / geklaut / entwischt / Neustarts / Türme bei 1-4 Spielern:", int(st));
        for (int n = 1; n <= 4; n++) {
            int s = 0, klaut = 0, fort = 0, neu_ = 0, tuerme = 0, ja = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(n, st, uint32_t(r * 13 + n));
                for (auto& q : x.sp) q.computer = q.aktiv;
                int t = 0;
                for (; t < 900 * TAKT && !x.gewonnen && neu_ < 40; t++) {
                    std::array<Eingabe, 4> e;
                    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, koennen);
                    x.tick(e);
                    if (x.hof.da && x.hof.fertig == 1) tuerme += int(std::count_if(x.hof.turm.begin(), x.hof.turm.end(), [](auto& q) { return q.stufe; }));
                    if (x.verloren) {
                        neu_++, x = neu(n, st, uint32_t(r * 13 + n + t));
                        for (auto& q : x.sp) q.computer = q.aktiv;
                        continue;
                    }
                    neu_ += zahl(x, EA::Neustart), klaut += zahl(x, EA::HofKlaut), fort += zahl(x, EA::HofFort);
                }
                if (!x.gewonnen && t >= 900 * TAKT) {  // Hänger: Wo steht wer?
                    printf("\n  hängt: Runde %d los %d Torte %d Kisten %zu Bolzen %zu\n", x.spiel.runde, x.hof.los, x.hof.torte, x.hof.kiste.size(), x.hof.bolzen.size());
                    for (auto& p : x.sp)
                        if (p.aktiv) printf("  Held %.1f %.1f Zustand %d Leben %d\n", p.pos.x - feld(x).a.x, p.pos.z - x.feldMitte().z, int(p.z), p.leben);
                    for (auto& g : x.ge)
                        if (g.lebt) printf("  Gegner %d dieb %d Weg %d bei %.1f %.1f Zustand %d Leben %d zahl %d\n", int(g.art), g.dieb, g.jagt, g.pos.x - feld(x).a.x, g.pos.z - x.feldMitte().z, int(g.z), g.leben, g.zahl);
                }
                ja += x.gewonnen, s += t;
            }
            PRUEFE(ja == runden || st == Stufe::Hardcore, "Stufe %d mit %d nur %d von %d geschafft", int(st), n, ja, runden);
            printf("  %3d/%.1f/%.1f/%.1f/%.1f", s / runden / TAKT, double(klaut) / runden, double(fort) / runden, double(neu_) / runden, double(tuerme) / runden);
        }
        puts("");
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
