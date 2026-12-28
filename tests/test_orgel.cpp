// „Vier Lichter" und „Die Riesenorgel" aus 4-2: Reihenfolge, Fehler, Zweiklang, Tasten, Dicke, Notenblätter, Computerspieler.
// Aufruf: test_orgel [Runden]. Gibt die Dauer je Stufe und Spielerzahl aus
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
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
constexpr Stufe ALLE[] = {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore};
static Welt neu(SA was, int n, Stufe st, uint32_t saat = 5) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == was) x.nurSpielen(int(k));
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static int zahl(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static void hau(Welt& x, int i, int k) {  // Held i schlägt Kristall k an
    x.sp[size_t(i)].pos = x.krOrt(k) + V2{0, 1.6f};
    std::array<Eingabe, 4> e{};
    e[size_t(i)].angriff = true;
    x.tick(e);
}
static void warte(Welt& x, KL z) {
    for (int t = 0; t < 40 * TAKT && x.kristalle.z != z; t++) x.tick(NIX);
}
int main(int c, char** v) {
    const int runden = c > 1 ? atoi(v[1]) : 4;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-4-2.json"), "4-2");
    puts("Vier Lichter: Erst vorspielen, dann in derselben Reihenfolge. Vier Runden mit derselben Folge, jede länger");
    for (Stufe st : ALLE)
        for (int n : {1, 3}) {
            Welt x = neu(SA::Kristalle, n, st);
            PRUEFE(x.krLaeuft() && x.spiel.runde == 1, "startet nicht");
            std::vector<uint8_t> davor;
            for (int r = 1; r <= KR_RUNDEN; r++) {
                warte(x, KL::Spielt);
                PRUEFE(x.spiel.runde == r && x.kristalle.folge.size() > davor.size() && std::equal(davor.begin(), davor.end(), x.kristalle.folge.begin()), "Runde %d: %zu nach %zu", x.spiel.runde, x.kristalle.folge.size(), davor.size());
                davor = x.kristalle.folge;
                const auto f = x.kristalle.folge;
                for (int m : f) {
                    int i = 0;
                    for (int k = 0; k < 4; k++)
                        if (m >> k & 1) {
                            for (int t = 0; t < 16; t++) x.tick(NIX);
                            hau(x, i++, k);
                        }
                }
                PRUEFE(x.kristalle.z == KL::Richtig, "Stufe %d mit %d, Runde %d nicht gelöst", int(st), n, r);
            }
            for (int t = 0; t < 8 * TAKT && !x.gewonnen; t++) x.tick(NIX);
            PRUEFE(x.gewonnen, "danach geht es nicht weiter");
        }
    puts("A mitten in der Rolle gilt danach. Doppelt gedrückt ist kein Fehler. Weit weg haut er in die Luft");
    {
        Welt x = neu(SA::Kristalle, 1, Stufe::Mittel);
        x.kristalle.folge = {1, 2, 4};
        warte(x, KL::Spielt);
        x.sp[0].pos = x.krOrt(0) + V2{-3.6f, 1.3f}, x.sp[0].blick = {1, 0};
        std::array<Eingabe, 4> e{};
        e[0].weg = {1, 0}, e[0].renn = true;
        x.tick(e);
        e[0].weg = {}, e[0].renn = false;
        PRUEFE(x.sp[0].z != SZ::Frei, "rollt nicht");
        for (int t = 0; t < 6; t++) x.tick(e);
        x.sp[0].pos = x.krOrt(0) + V2{0, 1.6f}, x.sp[0].schub = {};
        e[0].angriff = true, x.tick(e), e[0].angriff = false;
        for (int t = 0; t < 40; t++) x.tick(e);
        PRUEFE(x.kristalle.schritt == 1 && x.kristalle.z == KL::Spielt, "Schritt %d", x.kristalle.schritt);
        hau(x, 0, 1);
        for (int t = 0; t < 18; t++) x.tick(NIX);
        hau(x, 0, 1);
        PRUEFE(x.kristalle.z == KL::Spielt && x.kristalle.schritt == 2, "doppelt gilt als Fehler");
        x.sp[0].pos = x.feldMitte();
        x.tick(NIX), e[0].angriff = true, x.tick(e);
        PRUEFE(x.sp[0].z == SZ::Angriff && x.kristalle.z == KL::Spielt, "haut nicht in die Luft");
    }
    puts("Zwei zugleich mit Computerfreunden: Der Freund steht schon am anderen Licht und haut mit");
    for (int n = 2; n <= 4; n++)
        for (int k : {0, 3}) {
            Welt x = neu(SA::Kristalle, n, Stufe::Mittel, uint32_t(n));
            for (int i = 1; i < n; i++) x.sp[size_t(i)].computer = true;
            x.spiel.runde = 3, x.kristalle.folge = {9};
            warte(x, KL::Spielt);
            int t = 0, falsch = 0;
            for (; t < 5 * TAKT && x.kristalle.z == KL::Spielt; t++) {
                std::array<Eingabe, 4> e;
                for (int i = 1; i < n; i++) e[size_t(i)] = computerspieler(x, i, 1);
                x.sp[0].pos = x.krOrt(k) + V2{0, 1.6f}, e[0].angriff = t == 4 * TAKT;
                x.tick(e);
                falsch += zahl(x, EA::KrTon) && t < 4 * TAKT;
            }
            PRUEFE(x.kristalle.z == KL::Richtig && t < 4 * TAKT + 40 && !falsch, "zu %d am Licht %d: %d Takte, %d zu früh", n, k, t, falsch);
        }
    puts("Falsch: Es wird noch einmal vorgespielt, dieselbe Folge, und bald glimmt der nächste vor");
    {
        Welt x = neu(SA::Kristalle, 1, Stufe::Mittel);
        const int leben = x.sp[0].leben;
        const auto f = x.kristalle.folge;
        for (int mal = 0; mal < 2; mal++) {
            warte(x, KL::Spielt);
            PRUEFE(!x.krHilft(), "Hilfe zu früh");
            int k = 0;
            while (f[0] >> k & 1) k++;
            hau(x, 0, k);
            PRUEFE(x.kristalle.z == KL::Falsch, "falsch gilt nicht");
        }
        warte(x, KL::Spielt);
        PRUEFE(x.krHilft() && x.kristalle.folge == f && x.sp[0].leben == leben, "keine Hilfe nach zwei Fehlern");
    }
    puts("Orgel: Wer auf der Taste steht, bläst den Knochling weg. Steht niemand da, fehlt ein Blatt");
    for (bool da : {true, false}) {
        Welt x = neu(SA::Orgel, 1, Stufe::Mittel);
        int ton = 0, weg = 0;
        for (int t = 0; t < 12 * TAKT; t++) {
            for (auto& k : x.orgel.note)
                if (!k.z && k.wer >= 0) {
                    x.sp[0].pos = {plan.kampf[3].f.a.x + (da ? 5.f : 2.f), x.ogTaste(k.ton)};
                    break;
                }
            x.tick(NIX);
            weg += zahl(x, EA::OgKlaut);
            for (auto& e : x.ereignisse) ton += e.art == EA::OgTon && e.nach.x >= 0;
        }
        PRUEFE(da ? ton > 6 && !weg : !ton && weg > 1, "da %d: %d Töne, %d geklaut", da, ton, weg);
    }
    puts("Ein Dicker braucht zwei zugleich. Jeder Held findet auf jeder Stufe genug zu tun");
    {
        Welt x = neu(SA::Orgel, 2, Stufe::Mittel);
        while (x.orgel.pause) x.tick(NIX);
        x.orgel.note.resize(1);
        auto& k = x.orgel.note[0];
        k.breit = true, k.ton = k.von = 3, k.wer = 0, k.wer2 = 1;
        while (x.orgel.t < k.wann + 12) x.sp[0].pos = {plan.kampf[3].f.a.x + 5, x.ogTaste(3)}, x.sp[1].pos = {plan.kampf[3].f.a.x + 5, x.ogTaste(7)}, x.tick(NIX);
        PRUEFE(!k.z, "einer genügt");
        for (int t = 0; t < 12; t++) x.sp[0].pos = {plan.kampf[3].f.a.x + 5, x.ogTaste(3)}, x.sp[1].pos = {plan.kampf[3].f.a.x + 5, x.ogTaste(4)}, x.tick(NIX);
        PRUEFE(k.z == 1 && x.orgel.zusammen == 1, "zu zweit geht es nicht: %d", k.z);
    }
    for (Stufe st : ALLE) {
        printf("Stufe %d, Noten für Helden von allen, je Teil:", int(st));
        for (int n = 1; n <= 4; n++) {
            Welt x = neu(SA::Orgel, n, st);
            printf("  %d:", n);
            for (int r = 0; r < 3; r++) {
                x.haltepunkt = r, x.orgel.pause = 1;
                x.tick(NIX);
                int viel[4]{};
                for (auto& k : x.orgel.note) {
                    if (k.wer >= 0) viel[k.wer]++;
                    if (k.wer2 >= 0) viel[k.wer2]++;
                    PRUEFE(k.ton >= 0 && k.ton + k.breit < OG_TOENE && k.von >= 0 && k.von < OG_TOENE, "Taste %d", k.ton);
                }
                for (int i = 0; i < n; i++) PRUEFE(viel[i] >= 4, "Stufe %d, Teil %d: Held %d von %d hat nur %d", int(st), r + 1, i + 1, n, viel[i]);
                printf(" %d/%zu", x.orgel.soll, x.orgel.note.size());
            }
        }
        puts("");
    }
    puts("Der Stick gilt vom Bild aus: rechts nach +z. Niemand verlässt die Tasten");
    {
        Welt x = neu(SA::Orgel, 1, Stufe::Leicht);
        for (int t = 0; t < 60; t++) x.tick(NIX);
        std::array<Eingabe, 4> e{};
        const float z = x.sp[0].pos.z;
        e[0].weg = {1, 0};
        for (int t = 0; t < 30; t++) x.tick(e);
        PRUEFE(x.sp[0].pos.z > z + 1.2f, "%.1f nach %.1f", z, x.sp[0].pos.z);
        for (V2 w : {V2{0, -1}, V2{0, 1}, V2{1, 0}, V2{-1, 0}}) {
            e[0].weg = w;
            for (int t = 0; t < 300; t++) x.tick(e), x.orgel.blatt = 9;
            const V2 o = x.sp[0].pos - V2{plan.kampf[3].f.a.x, x.feldMitte().z};
            PRUEFE(x.ogAuf(x.sp[0].pos) >= 0, "steht neben den Tasten: %.1f %.1f", o.x, o.z);
        }
    }
    {  // Auf Leicht: Wer nichts tut, hört denselben Teil immer wieder. Hüpfen auf der Taste kostet nichts
        Welt x = neu(SA::Orgel, 1, Stufe::Leicht);
        int teil = 0, wieder = 0;
        for (int t = 0; t < 120 * TAKT; t++) {
            x.tick(NIX);
            for (auto& q : x.ereignisse) teil += q.art == EA::OgTeil, wieder += q.art == EA::OgTeil && q.nach.z > .5f;
        }
        PRUEFE(teil >= 3 && wieder == teil && x.spiel.runde == 1, "%d Teile, %d-mal wiederholt, Runde %d", teil, wieder, x.spiel.runde);
        x = neu(SA::Orgel, 1, Stufe::Schwer);
        const int k = x.ogAuf(x.sp[0].pos);
        for (int t = 0; t < 60; t++) {
            std::array<Eingabe, 4> e{};
            e[0].angriff = t % 6 < 3;
            x.tick(e);
            if (t > 1) PRUEFE(x.orgel.auf[0] == k, "Im Sprung steht er nicht auf der Taste (Takt %d)", t);
        }
    }
    {  // Beim Vormachen gedrückt: Er sagt, wer es war und dass man noch zuschaut
        Welt x = neu(SA::Kristalle, 1, Stufe::Leicht);
        hau(x, 0, 1);
        int sagt = 0;
        for (auto& q : x.ereignisse) sagt += q.art == EA::KrKlonk && q.nach.x < .5f && q.nach.z > .5f && q.nach.z < 1.5f;
        PRUEFE(sagt == 1 && x.kristalle.z == KL::Zeigt, "keine Antwort beim Vormachen");
    }
    for (SA was : {SA::Kristalle, SA::Orgel})
        for (Stufe st : ALLE) {
            printf("%s, Stufe %d, Sekunden / Fehler / Neustarts bei 1-4 Spielern:", spielName(was), int(st));
            for (int n = 1; n <= 4; n++) {
                int s = 0, falsch = 0, neu_ = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = neu(was, n, st, uint32_t(r * 13 + n));
                    for (auto& q : x.sp) q.computer = q.aktiv;
                    int t = 0;
                    for (; t < 900 * TAKT && !x.gewonnen; t++) {
                        std::array<Eingabe, 4> e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .7f);
                        x.tick(e);
                        if (x.verloren) {  // Hardcore: alles noch einmal
                            neu_++, x = neu(was, n, st, uint32_t(r * 13 + n + t));
                            for (auto& q : x.sp) q.computer = q.aktiv;
                            continue;
                        }
                        falsch += zahl(x, EA::KrFalsch) + zahl(x, EA::OgKlaut), neu_ += zahl(x, EA::Neustart);
                    }
                    PRUEFE(x.gewonnen, "%s, Stufe %d mit %d nicht geschafft: Runde %d", spielName(was), int(st), n, x.spiel.runde);
                    s += t;
                }
                printf("  %3d/%.1f/%.1f", s / runden / TAKT, double(falsch) / runden, double(neu_) / runden);
            }
            puts("");
        }
    puts("Glockenspiel: A gilt auch mitten im Sprung, und jeder Fehlschlag sagt, woran es lag");
    plan = LevelPlan::lade(lies("data/level-3-5.json"), "3-5");
    for (int fall = 0; fall < 5; fall++) {  // 0 genau, 1 im Sprung, 2 zu früh, 3 falsche Platte, 4 zu spät
        Welt x = neu(SA::Glocken, 1, Stufe::Mittel);
        for (int t = 0; t < 300 && x.glocken.note.empty(); t++) x.tick(NIX);
        auto& l = x.glocken;
        size_t k = 0;
        while (l.note[k].wer < 0) k++;
        const int ton = l.note[k].ton, wann = l.note[k].wann;
        while (l.note.size() > k + 1) l.note.pop_back();
        const int bei = fall == 2 ? wann - l.fenster - 12 : fall == 4 ? wann + l.fenster + 10 : wann;
        int klang = 0, woran = 9;
        for (int t = 0; t < 600 && l.t < bei + 5; t++) {
            x.sp[0].pos = x.glockenOrt(fall == 3 ? (ton + 1) % GS_TOENE : ton);
            std::array<Eingabe, 4> e{};
            e[0].hoch = fall == 1 && l.t >= bei - 8 && l.t < bei - 4;
            e[0].angriff = l.t == bei - 1;
            x.tick(e);
            for (auto& q : x.ereignisse) {
                if (q.art == EA::GsTon && q.nach.x < 3.5f) klang++;
                if (q.art == EA::GsKlonk) woran = int(q.nach.z);
            }
        }
        PRUEFE(klang == (fall < 2) && woran == (fall < 2 ? 9 : fall == 2 ? 1 : fall == 3 ? 0 : 2), "Fall %d: klingt %d, Grund %d", fall, klang, woran);
    }
    for (Stufe st : {Stufe::Mittel, Stufe::Schwer}) {  // Nichtstun taut nichts auf
        Welt x = neu(SA::Glocken, 1, st);
        for (int t = 0; t < 120 * TAKT; t++) x.tick(NIX);
        PRUEFE(x.glocken.eis == 3 && !x.glocken.versuch, "Stufe %d: Eis %d, Versuch %d", int(st), x.glocken.eis, x.glocken.versuch);
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
