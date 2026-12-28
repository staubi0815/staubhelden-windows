// Was in den Minispielen aus dem Menü zählt: feste Zeit, Staubkristalle, Neustart ohne doppelte Punkte, Sterne. Im Abenteuer bleibt alles aus.
// Aufruf: test_wertung [Teil von 0] [Teile]
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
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
static std::map<int, std::pair<LevelPlan, int>> spiele;
static Welt neu(SA a, int n, Stufe st, bool werten = true, uint32_t saat = 7) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    const auto& [p, k] = spiele.at(int(a));
    x.starteLevel(werte, p, st, h, saat);
    for (auto& q : x.sp) q.computer = q.aktiv;
    x.nurSpielen(k, werten);
    return x;
}
static void schritt(Welt& x, float k = .7f) {
    std::array<Eingabe, 4> e;
    for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
    x.tick(e);
}
static bool war(const Welt& x, EA a) { return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }); }
int main(int c, char** v) {
    const int teil = c > 1 ? atoi(v[1]) : 0, teile = c > 2 ? atoi(v[2]) : 1;
    werte = Werte::lade(lies("data/werte.json"));
    for (auto& d : std::filesystem::directory_iterator("data"))
        if (d.path().filename().string().rfind("level-", 0) == 0) {
            const LevelPlan p = LevelPlan::lade(lies(d.path().string()), d.path().string());
            for (int k = 0; !p.arena && !p.wolke && k < int(p.kampf.size()); k++)  // in den Wolken zählt nichts
                if (p.kampf[size_t(k)].spiel != SA::Keins) spiele[int(p.kampf[size_t(k)].spiel)] = {p, k};
        }
    PRUEFE(spiele.size() >= 48, "%d Spiele", int(spiele.size()));
    int nr = 0;
    for (auto& [art, wo] : spiele) {
        const SA a = SA(art);
        const WertRegel r = wertRegel(a);
        for (int st = 0; st < STUFEN; st++) {
            for (int n = 1; n <= 4; n++) {  // Sterne: Der dritte ist nie leichter als der zweite
                const int z = sternGrenze(a, st, n, 2), d = sternGrenze(a, st, n, 3);
                PRUEFE(z > 0 && d > 0, "%s Stufe %d mit %d: keine Grenzen", spielName(a), st, n);
                PRUEFE(r.art == WA::Zeit ? d < z : d > z, "%s Stufe %d mit %d: %d und %d", spielName(a), st, n, z, d);
                PRUEFE(sterneFuer(a, st, n, r.art == WA::Zeit ? 1 << 28 : 0) == 1 && sterneFuer(a, st, n, z) == 2 && sterneFuer(a, st, n, d) == 3, "%s: Sterne", spielName(a));
            }
            if (r.art == WA::Frist) PRUEFE(r.dauer[size_t(st)] >= 60 && r.dauer[size_t(st)] <= 210, "%s: %d Sekunden", spielName(a), r.dauer[size_t(st)]);
        }
        if (nr++ % teile != teil) continue;
        const Stufe st = Stufe(art % 3);
        const int n = 1 + art % 4;
        {
            Welt x = neu(a, n, st);
            PRUEFE(x.wertung.an && x.wertung.art == a, "%s: Wertung aus", spielName(a));
            int zuletzt = 0, summe = 0, spaet = 0, knapp = 0, ende = 0;
            for (int t = 0; t < 8 * 60 * TAKT && !x.gewonnen && !x.verloren; t++) {
                schritt(x);
                for (auto& e : x.ereignisse) summe += e.art == EA::WertPunkt ? int(e.wert) : e.art == EA::WertFehler ? -int(e.wert) : 0;
                knapp += war(x, EA::WertKnapp), ende += war(x, EA::WertEnde);
                if (r.art == WA::Frist) PRUEFE(x.wertung.punkte == summe && summe >= 0, "%s: Punkte %d statt %d", spielName(a), x.wertung.punkte, summe);
                if (x.wertung.punkte > zuletzt && x.wertung.rest < r.dauer[size_t(st)] * TAKT / 3) spaet++;
                zuletzt = x.wertung.punkte;
                for (auto& k : x.wertung.k) PRUEFE(a == SA::Floss || a == SA::Busch || x.begehbar(k.pos, .3f), "%s: Kristall in der Wand", spielName(a));
            }
            PRUEFE(x.gewonnen, "%s Stufe %d mit %d: nicht zu Ende", spielName(a), int(st), n);
            PRUEFE(x.wertung.k.empty(), "%s: Kristalle bleiben liegen", spielName(a));
            if (r.art == WA::Frist) {
                PRUEFE(knapp == 1 && ende == 1, "%s: Ansagen %d/%d", spielName(a), knapp, ende);
                PRUEFE(std::abs(x.spielTakte - r.dauer[size_t(st)] * TAKT) < 60, "%s: %d Takte statt %d s", spielName(a), x.spielTakte, r.dauer[size_t(st)]);
                PRUEFE(spaet > 0 || a == SA::Fussball, "%s: im letzten Drittel zählt nichts mehr", spielName(a));
            }
            if (r.art != WA::Zeit && a != SA::Fussball) PRUEFE(x.wertung.punkte > 0, "%s: nichts gezählt", spielName(a));
            printf("%-12s Stufe %d zu %d: %4d Punkte, %3d s, %d Sterne\n", spielName(a), int(st), n, x.wertung.punkte, x.spielTakte / TAKT, x.sterne());
            Welt y = x;
            for (int t = 0; t < 120; t++) schritt(y);
            PRUEFE(y.wertung.punkte == x.wertung.punkte, "%s: zählt nach dem Schluss weiter", spielName(a));
        }
        {  // im Abenteuer: keine Punkte, keine Kristalle, keine Frist
            Welt x = neu(a, n, st, false);
            for (int t = 0; t < 40 * TAKT && !x.gewonnen; t++) {
                schritt(x);
                PRUEFE(!x.wertung.an && x.wertung.k.empty() && !x.frist() && !war(x, EA::WertPunkt), "%s: Wertung im Abenteuer", spielName(a));
            }
        }
        if (r.art == WA::Strecke && a != SA::Hof) {  // im Hof zählt erst, was am Ende einer Runde noch da ist
             // von vorn: Was in dieser Runde gesammelt wurde, zählt nicht doppelt
            Welt x = neu(a, 2, Stufe::Mittel);
            for (int t = 0; t < 60 * TAKT && !x.gewonnen && x.wertung.punkte <= x.wertung.sicher; t++) schritt(x);
            PRUEFE(x.wertung.punkte > x.wertung.sicher, "%s: nichts gesammelt", spielName(a));
            const int sicher = x.wertung.sicher;
            x.ereignisse.assign(1, Ereignis{EA::Neustart, {}}), x.wertungTakt();
            PRUEFE(x.wertung.punkte == std::max(0, sicher - 5), "%s: nach dem Neustart %d statt %d", spielName(a), x.wertung.punkte, sicher);
        }
    }
    if (teil == 0) {  // Spiele auf Zeit: Nach dem Ziel steht die Uhr, auch solange noch gejubelt wird
        Welt x = neu(SA::Planken, 2, Stufe::Mittel);
        for (int t = 0; t < 200; t++) schritt(x);
        const int vor = x.spielTakte;
        x.planken.fertig = 1;
        PRUEFE(vor > 0 && x.amZiel(), "Planken: nicht am Ziel");
        for (int t = 0; t < 60; t++) schritt(x);
        PRUEFE(x.spielTakte == vor, "Planken: die Uhr läuft nach dem Ziel weiter, %d statt %d", x.spielTakte, vor);
    }
    if (teil == 0) {  // Kristalle: einsammeln, golden zählt fünf, liegen gelassene verschwinden
        Welt x = neu(SA::Billard, 1, Stufe::Leicht);
        for (int t = 0; t < 3 * TAKT; t++) x.tick({});
        x.wertung.k.clear(), x.wertung.kommt = 99999;
        const int vor = x.wertung.punkte;
        x.kristallLegen(x.sp[0].pos, false, 0);
        for (int t = 0; t < 20; t++) x.tick({});
        PRUEFE(x.wertung.punkte == vor + 1 && x.wertung.k.empty(), "Kristall: %d", x.wertung.punkte - vor);
        x.kristallLegen(x.sp[0].pos, true, 0);
        for (int t = 0; t < 20; t++) x.tick({});
        PRUEFE(x.wertung.punkte == vor + 6, "goldener Kristall: %d", x.wertung.punkte - vor);
        x.kristallLegen(x.sp[0].pos + V2{5, 0}, false, 60);
        for (int t = 0; t < 70; t++) x.tick({});
        PRUEFE(x.wertung.k.empty() && x.wertung.punkte == vor + 6, "Kristall verschwindet nicht");
        // Fußball: Auch nach drei Toren geht es weiter, Gegentore werfen nicht zurück
        Welt f = neu(SA::Fussball, 2, Stufe::Mittel);
        for (int t = 0; t < 300; t++) schritt(f);
        f.fuss.tore = FB_SOLL + 2, f.fuss.gegen = 9;
        for (int t = 0; t < 40 * TAKT && !f.gewonnen; t++) schritt(f);
        PRUEFE(!f.gewonnen && f.fuss.tore >= FB_SOLL + 2 && !f.fuss.fertig, "Fußball endet nach Toren");
    }
    printf("%d Pruefungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
