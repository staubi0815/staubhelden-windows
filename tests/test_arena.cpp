// Arena: 31 Wellen, Regeln und Meister. „mess N": N Läufe je Zelle mit Zahlen je Runde
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <numeric>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, geprueft = 0;
#define PRUEFE(b) (geprueft++, (b) ? 0 : (fehler++, fehler < 40 ? printf("  FEHLER Zeile %d  %s\n", __LINE__, #b) : 0))
using E4 = std::array<Eingabe, 4>;
static Werte w;
static LevelPlan p;
static std::string lies(const char* n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool gab(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static std::array<int, 4> gruppe(int n, int v) {
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = (v + i) % 4;
    return h;
}
// Welt mitten im Kampf gegen diesen Meister
static Welt gegen(BA wen, std::array<int, 4> h, Stufe st, uint32_t saat) {
    LevelPlan q = p;
    q.kampf[0].wellen.assign(1, Schar{});
    ArenaWelle a;
    a.boss = wen;
    q.kampf[0].arena.assign(1, a);
    Welt x;
    x.starteLevel(w, q, st, h, saat);
    for (int t = 0; t < 900 && x.kampf != 0; t++) {
        for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = V2{q.kampf[0].f.a.x + 3.f, -1.5f + i};
        x.tick({});
    }
    for (int t = 0; t < 700 && x.boss.z != BZ::Laeuft; t++) x.tick({});
    PRUEFE(x.boss.art == wen && x.boss.z == BZ::Laeuft);
    return x;
}
struct Lauf {
    bool fertig = false;
    std::array<int, 33> takte{}, neu{};
    int blasen = 0, stufe = 0, items = 0, happen = 0;
};
static Lauf spiele(Welt& x, float koennen, int bis, int hoechstens, bool ewig = true) {
    Lauf l;
    for (int t = 0; t < hoechstens; t++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, koennen);
        const int nr = x.kampf >= 0 ? x.arenaWelle() : 0, vor = x.versuche;
        x.tick(e);
        if (nr) l.takte[size_t(nr)]++, l.neu[size_t(nr)] += x.versuche - vor;
        for (auto& q : x.ereignisse) l.blasen += q.art == EA::Blase, l.items += q.art == EA::ItemDa;
        l.happen = std::max(l.happen, int(std::count_if(x.ha.begin(), x.ha.end(), [](auto& h) { return h.lebt; })));
        l.stufe = x.teamStufe;
        if (x.kampf >= 0 && x.arenaDa() && x.wellenPause > 0 && !x.offen) {  // nach jedem Boss ein Herz, nach jeder Welle ein Punkt für jeden
            PRUEFE(x.teamStufe == 1 + x.echteKarten(x.kampf));
            for (auto& q : x.sp)
                if (q.aktiv && std::accumulate(q.pfad.begin(), q.pfad.end(), 0) != x.arenaWelle() - 1) {
                    if (fehler++ < 9) printf("  FEHLER Punkte: Welle %d (Kampf %d, Teil %d), Held %d hat %d, vergeben bis %d\n", x.arenaWelle(), x.kampf, x.welle, int(q.held), std::accumulate(q.pfad.begin(), q.pfad.end(), 0), x.pfadWelle);
                }
        }
        for (auto& q : x.sp)
            if (q.aktiv && !std::isfinite(q.pos.x + q.pos.z)) PRUEFE(false);
        if (x.verloren) return l;
        PRUEFE(x.gewonnen || x.kampfZahl < int(p.kampf.size()));  // mit dem letzten Boss ist gewonnen, ohne Weg zum Ziel
        if (ewig) x.leben = 9;
        if (x.gewonnen || x.kampfZahl > bis) {
            l.fertig = true;
            break;
        }
    }
    return l;
}
// Von Welle 1 an mit gezählten Versuchen, so wie im Spiel: Bei welcher Welle ist Schluss?
static void messen(int viel, int nurStufe, float koennen) {
    for (int st = 0; st < STUFEN; st++) {
        if (nurStufe >= 0 && st != nurStufe) continue;
        for (int n = 1; n <= 4; n++) {
            std::vector<int> bis;
            double zeit = 0;
            int ganz = 0;
            std::map<int, int> wo;
            for (int v = 0; v < viel; v++) {
                Welt x;
                x.starteLevel(w, p, Stufe(st), gruppe(n, v), uint32_t(v * 31 + 1));
                for (auto& q : x.sp) q.computer = q.aktiv;
                Lauf l = spiele(x, koennen, 10, 60 * 60 * 40, false);
                ganz += x.gewonnen, bis.push_back(x.gewonnen ? 32 : x.arenaWelle());
                for (int k = 1; k <= 31; k++) zeit += l.takte[size_t(k)], wo[k] += l.neu[size_t(k)];
            }
            std::sort(bis.begin(), bis.end());
            printf("Stufe %d, %d Spieler, Können %.2f: ganz %3d%%  Welle %d / %d / %d  (schwach, Mitte, stark)  %.0f min   Neustarts:", st, n, koennen, ganz * 100 / viel,
                   bis[bis.size() / 6], bis[bis.size() / 2], bis[bis.size() * 5 / 6], zeit / viel / TAKT / 60);
            for (auto& [k, m] : wo)
                if (m) printf(" %d:%d", k, m);
            puts("");
            fflush(stdout);
        }
    }
}
// Hammerhans und der Klunkerkönig: erst die Aufgabe, dann K.O., danach ein ganz normaler Kampf bis zur nächsten Runde
static void aufgaben() {
    for (BA wen : {BA::Hammerhans, BA::Klunkerkoenig}) {
        const char* name = w.boss[size_t(int(wen)) - 1].name.c_str();
        for (int n : {1, 4}) {  // draufhauen allein hilft nicht, und auf Schwer hilft auch niemand
            auto x = gegen(wen, gruppe(n, 0), Stufe::Schwer, 5);
            const int voll = x.boss.leben;
            int kling = 0, ko = 0;
            for (int t = 0; t < 40 * TAKT; t++) {
                E4 e;
                const auto& g = x.ge[size_t(x.boss.vorn())];
                for (int i = 0; i < n; i++) {
                    auto& q = x.sp[size_t(i)];
                    q.leben = q.maxLeben, q.schutz = 9, q.fest = 0, q.computer = false;
                    q.pos = g.pos + V2{std::sin(float(i) * 1.57f), std::cos(float(i) * 1.57f)} * (g.dick + 1.1f);
                    e[size_t(i)].angriff = t % 10 < 4, e[size_t(i)].ziel = norm(g.pos - q.pos);
                }
                x.tick(e), kling += gab(x, EA::PanzerKling), ko += gab(x, EA::BossKo);
            }
            PRUEFE(kling > 20 && !ko && x.boss.leben == voll);
        }
        for (int held = 0; held <= HELDEN; held++) {  // jede Aufgabe allein mit jedem Helden und zu viert, ohne Hilfe aus der Welt
            int ohne = 0, zeit = 0, ko = 0, stueck = 0, hilfe = 0;
            for (uint32_t r = 0; r < 3; r++) {
                auto x = gegen(wen, held < HELDEN ? std::array{held, -1, -1, -1} : std::array{int(r), 3, 4, int(r + 1) % 3}, Stufe::Schwer, 40 + r * 7);
                for (auto& q : x.sp) q.computer = q.aktiv;
                int t = 0;
                for (; t < 8 * 60 * TAKT && x.boss.z != BZ::Befreit; t++) {
                    E4 e;
                    for (int i = 0; i < 4; i++)
                        if (x.sp[size_t(i)].aktiv) x.sp[size_t(i)].leben = x.sp[size_t(i)].maxLeben, e[size_t(i)] = computerspieler(x, i, .6f);
                    x.tick(e);
                    if (x.panzerDa()) ohne = std::max(ohne, x.boss.panzer.ohne);
                    ko += gab(x, EA::BossKo), stueck += gab(x, EA::PanzerAb), hilfe += gab(x, EA::ZielHilfe);
                }
                PRUEFE(x.boss.z == BZ::Befreit);
                zeit += t;
            }
            PRUEFE(ohne <= 6 * TAKT && ko == 3 * (wen == BA::Hammerhans ? 2 : 3) && !hilfe);
            printf("  %-16s Held %d: %3d s, Stücke %d, K.O. %d, längste Zeit ohne Gelegenheit %.1f s\n", name, held, zeit / 3 / TAKT, stueck, ko, double(ohne) / TAKT);
        }
        for (int n : {1, 2, 4})  // niemand tut etwas: Auf Leicht und Mittel hilft nach 45 Sekunden ein Freund
            for (int st = 0; st < STUFEN; st++) {
                int hilfe = 0, ohne = 0;
                for (int ph = 0; ph < (wen == BA::Hammerhans ? 2 : 3); ph++) {
                    auto x = gegen(wen, gruppe(n, 1), Stufe(st), uint32_t(11 + ph));
                    x.boss.phase = ph, x.zielNeu();
                    for (int t = 0; t < 60 * TAKT; t++) {
                        for (auto& q : x.sp) q.leben = q.maxLeben, q.schutz = 9;
                        x.tick({}), hilfe += gab(x, EA::ZielHilfe), ohne = std::max(ohne, x.boss.panzer.ohne);
                    }
                }
                PRUEFE(ohne <= 6 * TAKT && (st < 2 ? hilfe > 0 : !hilfe));
                if (ohne > 6 * TAKT) printf("  %s Stufe %d zu %d: %.1f s ohne Gelegenheit\n", name, st, n, double(ohne) / TAKT);
            }
    }
}
// boss N: Schwere der beiden allein. Geschafft heißt ohne Neustart
static void bossMessen(int runden) {
    for (BA wen : {BA::Hammerhans, BA::Klunkerkoenig}) {
        int platz = 0, welle = 0;
        for (size_t k = 0; k < p.kampf.size(); k++)
            for (size_t a = 0; a < p.kampf[k].arena.size(); a++)
                if (p.kampf[k].arena[a].boss == wen) platz = int(k), welle = int(a);
        LevelPlan q = p;
        auto& k = q.kampf[size_t(platz)];
        k.wellen = {k.wellen[size_t(welle)]}, k.arena = {k.arena[size_t(welle)]};
        for (int st = 0; st < STUFEN; st++) {
            printf("  %s Stufe %d |", w.boss[size_t(int(wen)) - 1].name.c_str(), st);
            for (int n : {1, 2, 4}) {
                int gut = 0, takte = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x;
                    x.starteLevel(w, q, Stufe(st), gruppe(n, r), uint32_t(r * 17 + 3)), x.arenaAb(platz);
                    for (int i = 0; i < 4; i++) x.sp[size_t(i)].computer = x.sp[size_t(i)].aktiv;
                    int neu = 0, t = 0;
                    for (int alle = 0; alle < 10 * 60 * TAKT && !neu && !x.verloren && x.kampfZahl <= platz && !x.gewonnen; alle++) {
                        E4 e{};
                        for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .6f);
                        x.tick(e), neu += gab(x, EA::Neustart), t += x.kampf == platz;
                    }
                    if (!neu && !x.verloren && (x.kampfZahl > platz || x.gewonnen)) gut++, takte += t;
                }
                printf("  %3d %% %4d s", 100 * gut / runden, gut ? takte / gut / TAKT : 0);
            }
            puts("");
        }
    }
}
int main(int argc, char** argv) {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-A.json"), "A");
    if (argc > 1 && !strcmp(argv[1], "mess")) {
        messen(argc > 2 ? atoi(argv[2]) : 4, argc > 3 ? atoi(argv[3]) : -1, argc > 4 ? float(atof(argv[4])) : .55f);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "boss")) return bossMessen(argc > 2 ? atoi(argv[2]) : 20), 0;
    if (argc > 1 && !strcmp(argv[1], "ziel")) return aufgaben(), printf("%d Prüfungen, %d Fehler\n", geprueft, fehler), fehler > 0;
    const int viel = argc > 1 ? std::max(1, atoi(argv[1])) : 1;
    {  // sechsmal fünf Wellen und der große Endboss, dazwischen drei Spaß-Level
        int nr = 0;
        int grosse = 0;
        std::array<bool, REGELN> regel{};
        for (auto& k : p.kampf)
            for (size_t i = 0; i < k.arena.size(); i++) {
                nr++;
                const auto& a = k.arena[i];
                PRUEFE((nr % 5 == 0 || nr == 31) == (a.boss != BA::Keiner));  // jede fünfte bringt einen Boss, und der kommt nie allein
                PRUEFE(std::accumulate(k.wellen[i].begin(), k.wellen[i].end(), 0) > 0 && !a.tor);
                regel[size_t(a.regel)] = true, grosse += std::accumulate(a.grosse.begin(), a.grosse.end(), 0);
            }
        PRUEFE(nr == 31 && p.kampf.size() == 10);
        for (int k = 0; k < 10; k++) PRUEFE(p.kampf[size_t(k)].jux == (k == 2 ? 1 : k == 5 ? 2 : k == 8 ? 3 : 0) && (p.kampf[size_t(k)].spiel == SA::Jux) == (k == 2 || k == 5 || k == 8));
        PRUEFE(std::count(regel.begin(), regel.end(), true) >= 4 && grosse >= 8);
        PRUEFE(p.kampf[7].arena.back().boss == BA::Goldritter && p.kampf.back().arena.back().boss == BA::Klunkerkoenig);
    }
    {  // Ohne Eintrag für die Arena hat dort kein Boss einen Panzer: Daneben stehen und draufhauen gewinnt
        for (BA wen : {BA::Kettenkarl, BA::Brummelyeti, BA::BumerangBert, BA::Knochenritter, BA::Goldritter, BA::Schuettelbaum, BA::Baumriese})
            for (int n : {1, 4}) {
                auto x = gegen(wen, {0, n > 1 ? 1 : -1, n > 1 ? 2 : -1, n > 1 ? 3 : -1}, Stufe::Mittel, 5);
                PRUEFE(x.zielArt() == ZM::Aus && !x.panzerDa());
                int kling = 0, t = 0;
                for (; t < 360 * TAKT && x.boss.z != BZ::Befreit; t++) {
                    std::array<Eingabe, 4> e;
                    const auto& g = x.ge[size_t(x.boss.vorn())];
                    for (int i = 0; i < n; i++) {
                        auto& q = x.sp[size_t(i)];
                        q.leben = q.maxLeben, q.schutz = 9, q.fest = 0;
                        q.pos = g.pos + V2{std::sin(float(i) * 1.57f), std::cos(float(i) * 1.57f)} * (g.dick + 1.1f);
                        e[size_t(i)].angriff = t % 10 < 4, e[size_t(i)].ziel = norm(g.pos - q.pos);
                    }
                    x.tick(e);
                    for (auto& q : x.ereignisse) kling += q.art == EA::PanzerKling;
                }
                PRUEFE(x.boss.z == BZ::Befreit && !kling);
                printf("  Arena, nur draufhauen zu %d: %-16s %3d s\n", n, x.bossWerte().name.c_str(), t / TAKT);
            }
    }
    {  // Mit Eintrag: ein Stück Panzer am Anfang und eines bei der Hälfte, danach langes K.O., dazwischen normal verwundbar
        zielTestPlan({BA::Schuettelbaum, {{ZS::Apfel}, {ZS::Apfel}}, {{1}, {1}}, Art::Knochling});
        auto x = gegen(BA::Schuettelbaum, {0, 1, -1, -1}, Stufe::Mittel, 5);
        auto lauf = [&](auto bis) {
            for (int t = 0; t < 1200 && !bis(); t++) {
                for (auto& q : x.sp) q.leben = q.maxLeben, q.schutz = 9, q.pos = x.feldMitte() + V2{0, x.feldHalb().z - 1};
                x.tick({});
            }
        };
        const int boss = x.boss.vorn(), lang = x.koZeit();
        PRUEFE(x.zielArt() == ZM::Leicht && x.bossRunden() == 2 && zielPlan(BA::Schuettelbaum)->was[0][1] == ZS::Apfel);
        for (int r = 0; r < 2; r++) {
            PRUEFE(x.panzerDa() && x.zielStuecke() == 1 && x.boss.phase == r);
            const int vor = x.boss.leben;
            x.schlagTest(boss, 40);
            PRUEFE(x.boss.leben == vor);
            x.zielTest();
            PRUEFE(x.boss.z == BZ::Wanken && x.boss.dauer == lang && lang == 390 * 3 / 2);
            lauf([&] { return x.boss.z == BZ::Laeuft; });
            PRUEFE(!x.panzerDa() && x.hatZiel() && x.aufgabe() == ZS::Keine);
            x.schlagTest(boss, 7);
            PRUEFE(x.boss.leben < vor && x.boss.phase == r);
            x.schlagTest(boss, 100000);  // auch hier höchstens bis zur Hälfte, dann verwandelt er sich
            PRUEFE(r ? x.boss.z == BZ::Befreit : x.boss.z == BZ::Wandel && x.boss.phase == 1 && x.boss.leben == x.boss.maxLeben / 2);
            if (!r) lauf([&] { return x.boss.z == BZ::Laeuft; });
        }
    }
    for (int st = 0; st < STUFEN; st++) {  // jede Welle kommt in Schüben, der letzte ist angesagt. Sein Gefolge bringt der Boss in höchstens zweien
        Welt x;
        x.starteLevel(w, p, Stufe(st), {0, 1, -1, -1}, 7);
        for (auto& q : x.sp) q.computer = q.aktiv;
        std::array<int, 8> schub{}, letzter{};
        for (int t = 0; t < 60 * 60 * 9 && x.kampfZahl < 1; t++) {
            E4 e{};
            for (int i = 0; i < 2; i++) e[size_t(i)] = computerspieler(x, i, .8f), x.sp[size_t(i)].leben = x.sp[size_t(i)].maxLeben;
            const size_t nr = size_t(std::min(x.kampf >= 0 ? x.arenaWelle() : 0, 7));
            x.tick(e);
            for (auto& q : x.ereignisse)
                if (q.art == EA::SchubWarnt && !q.nach.z) schub[nr]++, letzter[nr] += q.wert > 0;
        }
        PRUEFE(x.kampfZahl == 1 && schub[5] <= 2 && letzter[5] <= 1);
        for (size_t n = 1; n < 5; n++) PRUEFE(schub[n] >= 2 && schub[n] <= 14 && letzter[n] == 1);  // bis zu drei Drehbücher hintereinander
    }
    {  // später einsteigen: Welle zählt richtig, die Punkte sind nachgeholt
        Welt x;
        x.starteLevel(w, p, Stufe::Mittel, {0, 1, -1, -1}, 3);
        PRUEFE(x.arenaWelle() == 0);
        x.arenaAb(2);
        PRUEFE(x.arenaWelle() == 10 && x.offen == 0 && x.wahlZeit == 0 && x.kampfZahl == 2 && !x.portal());
        for (auto [platz, welle, auf] : {std::array{3, 10, 2}, {5, 20, 4}, {6, 20, 4}, {9, 30, 6}, {10, 31, 6}}) {
            Welt y;
            y.starteLevel(w, p, Stufe::Mittel, {0, 1, -1, -1}, 3), y.arenaAb(platz);
            PRUEFE(y.arenaWelle() == welle && y.teamStufe == 1 + auf && y.zyklus == platz / 10);
            for (int i = 0; i < 2; i++) PRUEFE(std::accumulate(y.sp[size_t(i)].pfad.begin(), y.sp[size_t(i)].pfad.end(), 0) == std::min(welle, 30));
        }
    }
    {  // Portal: nach dem Boss geht es auf, alle zusammen gehen sofort durch, einer allein holt die anderen nach
        for (bool alle : {false, true}) {
            Welt x;
            x.starteLevel(w, p, Stufe::Mittel, {0, 1, -1, -1}, 3);
            PRUEFE(!x.portal());
            x.kampfZahl = 1;
            PRUEFE(x.portal() != nullptr);
            const V2 o = *x.portal();
            int t = 0, durch = 0;
            for (; t < 900 && !durch; t++) {
                x.sp[0].pos = o, x.sp[1].pos = alle ? o + V2{0, 1} : o - V2{8, 0};
                x.tick({}), durch += gab(x, EA::Portal);
            }
            PRUEFE(durch == 1 && (alle ? t < 60 : t > 400) && !x.portal());
            for (int i = 0; i < 2; i++) PRUEFE(p.kampf[1].f.drin(x.sp[size_t(i)].pos, 1));
            for (t = 0; t < 300 && x.kampf < 0; t++) x.tick({});
            PRUEFE(x.kampf == 1 && x.arenaWelle() == 6);
        }
    }
    {  // Versuche sind gezählt: Leicht 3, Mittel 2, Schwer 1, Hardcore keiner
        for (int st = 0; st < STUFEN; st++) {
            Welt x;
            x.starteLevel(w, p, Stufe(st), {1, -1, -1, -1}, 3);
            int neu = 0;
            for (int t = 0; t < 40000 && !x.verloren; t++) {
                if (x.kampf < 0) x.sp[0].pos = p.kampf[0].f.mitte();
                x.sp[0].leben = std::min(x.sp[0].leben, 1), x.sp[0].schutz = 0;
                x.tick({}), neu += gab(x, EA::Neustart);
            }
            PRUEFE(x.verloren && neu == 4 - st && x.arenaWelle() == 1);
        }
    }
    {  // Endlos: noch einmal von vorn, mit allem, was man hat, und stärkeren Gegnern
        Welt x;
        x.starteLevel(w, p, Stufe::Mittel, {0, 1, -1, -1}, 3);
        x.arenaAb(7), x.pfadSetzen(0, {12, 8, 0}), x.sp[0].maxLeben = 30, x.leben = 1;
        const int stufe = x.teamStufe;
        x.arenaWeiter();
        PRUEFE(x.zyklus == 1 && x.arenaWelle() == 31 && (x.sp[0].pfad == std::array{12, 8, 0}) && x.sp[0].maxLeben == 30 && x.teamStufe == stufe && x.leben == 1 && x.kampfZahl == 0);
        for (int t = 0; t < 300 && x.kampf < 0; t++) x.sp[0].pos = x.sp[1].pos = p.kampf[0].f.mitte(), x.tick({});
        PRUEFE(x.arenaWelle() == 32 && x.arenaStark(1) > 2);
    }
    {  // Kette: wer in der Bahn steht, wird getroffen, wer daneben steht nicht. Danach steckt sie fest
        for (bool weg : {false, true}) {
            Welt x = gegen(BA::Kettenkarl, {0, -1, -1, -1}, Stufe::Mittel, 5);
            x.sp[0].pos = x.ge[size_t(x.boss.teil[0])].pos + V2{-6, 0};  // so weit reicht die Kette
            x.bossTest(1);
            const int vor = x.sp[0].leben;
            const V2 da = x.sp[0].pos, r = norm(da - x.ge[size_t(x.boss.teil[0])].pos);
            int t = 0;
            for (; t < 600 && x.boss.z == BZ::Angriff; t++) {
                x.sp[0].pos = weg && x.boss.t > 5 ? da + V2{r.z, -r.x} * 4 : da;
                x.tick({});
            }
            PRUEFE((x.sp[0].leben < vor) == !weg);
            PRUEFE(x.boss.z == BZ::Wanken && x.meister.los);
        }
    }
    {  // Kette fegt und Hammerwelle: ein Sprung im richtigen Moment hilft, stehen bleiben tut weh
        for (int was = 0; was < 2; was++)
            for (bool springt : {false, true}) {
                Welt x = gegen(was ? BA::Hammerhans : BA::Kettenkarl, {2, -1, -1, -1}, Stufe::Mittel, 7);
                const V2 b0 = x.ge[size_t(x.boss.teil[0])].pos;
                x.sp[0].pos = b0 + V2{0, 5};
                x.boss.panzer.offen = true, x.bossTest(was ? 0 : 2);
                const int vor = x.sp[0].leben;
                V2 da = b0 + V2{0, 5};
                for (int t = 0; t < 700 && (x.boss.z == BZ::Angriff || t < 200); t++) {
                    E4 e{};
                    if (was && x.boss.t == 3 && x.boss.z == BZ::Angriff) da = x.boss.nach + V2{0, 4.6f};  // neben den Einschlag
                    if (x.sp[0].y <= 0) x.sp[0].pos = da;
                    if (springt)
                        for (auto& f : x.gf) {
                            if (!f.lebt || f.schaden <= 0) continue;
                            if (f.form == GF::Ring && f.wirkt() && f.ring() < laenge(da - f.pos)) {
                                Gefahr g = f;
                                g.t += 9;
                                e[0].hoch |= g.ring() > laenge(da - f.pos) - .6f;
                            }
                            if (f.form == GF::Zeiger && f.t > f.ansage - 9) {
                                const V2 d = da - f.pos;
                                e[0].hoch |= std::fabs(std::remainder(std::atan2(d.x, d.z) - f.winkel(f.t + 9), 6.2832f)) < .15f;
                            }
                        }
                    x.tick(e);
                }
                if ((x.sp[0].leben < vor) == springt) printf("  %s springt=%d Leben %d -> %d\n", was ? "Hammer" : "Kette", springt, vor, x.sp[0].leben);
                PRUEFE((x.sp[0].leben < vor) == !springt);
            }
    }
    {  // Bumerang: auf dem Rückweg getroffen fliegt er Bert an den Hut
        for (int held = 0; held < 4; held++) {
            int bonk = 0, wankt = 0;
            for (uint32_t s = 1; s < 9; s++) {
                Welt x = gegen(BA::BumerangBert, {held, -1, -1, -1}, Stufe::Mittel, s);
                x.bossTest(0);
                for (int t = 0; t < 500 && x.boss.z == BZ::Angriff; t++) {
                    const auto& f = x.meister.flug[0];
                    E4 e{};
                    if (f.lebt && f.t > 0) {
                        const float l = laenge(f.aus - f.ab), weg = f.t * BUMERANG_TEMPO * DT;
                        x.sp[0].schutz = 9;
                        if (weg > l) {
                            x.sp[0].pos = f.pos + V2{1.4f, 0}, x.sp[0].blick = {-1, 0};
                            e[0].ziel = {-1, 0}, e[0].angriff = t % 6 < 3;
                        }
                    }
                    x.tick(e);
                    bonk += gab(x, EA::BumerangBonk);
                }
                wankt += x.boss.z == BZ::Wanken;
            }
            if (bonk < 8) printf("  Held %d: %d von 8 zurückgeschlagen\n", held, bonk);
            PRUEFE(bonk >= 7 && wankt >= 7);
        }
    }
    {  // jeder Angriff jedes Meisters endet, und niemand landet außerhalb
        for (BA b : {BA::Kettenkarl, BA::Hammerhans, BA::BumerangBert, BA::Goldritter, BA::Klunkerkoenig})
            for (int st = 0; st < STUFEN; st++)
                for (int a = 0; a < (b == BA::Klunkerkoenig ? 8 : b == BA::Goldritter ? 6 : b == BA::BumerangBert ? 2 : 3); a++)
                    for (int ph = 0; ph < 4; ph++) {  // ab 2: ohne Panzer
                        Welt x = gegen(b, {0, 1, 2, 3}, Stufe(st), uint32_t(a + 5));
                        x.boss.phase = ph % 2, x.boss.panzer.offen = ph > 1 || !x.hatZiel();
                        x.bossTest(a);
                        int t = 0;
                        for (; t < 1500 && x.boss.z == BZ::Angriff; t++) {
                            for (auto& q : x.sp) q.leben = q.maxLeben;
                            x.tick({});
                            PRUEFE(x.begehbar(x.ge[size_t(x.boss.teil[0])].pos, .4f));
                        }
                        if (t >= 1500) printf("  Meister %d Angriff %d Stufe %d Hälfte %d endet nicht\n", int(b), a, st, ph);
                        PRUEFE(t < 1500);
                    }
    }
    {  // Regeln wirken
        for (Rg r : {Rg::Winzig, Rg::Riesen, Rg::Eis, Rg::Eilig, Rg::Sterne}) {
            LevelPlan q = p;
            q.kampf[0].arena[0].regel = r;
            Welt x;
            x.starteLevel(w, q, Stufe::Mittel, {0, -1, -1, -1}, 4);
            for (int t = 0; t < 900; t++) {
                x.sp[0].pos = V2{x.plan.kampf[0].f.a.x + 3.f, 0}, x.sp[0].leben = x.sp[0].maxLeben;
                x.tick({});
            }
            PRUEFE(x.kampf == 0 && x.gegnerzahl() > 0);
            for (auto& g : x.ge)
                if (g.lebt && int(g.art) < ARTEN) PRUEFE(r == Rg::Winzig ? g.mal < 1 : r == Rg::Riesen ? g.mal > 1 && g.maxLeben > 12 : g.mal == 1);
            PRUEFE(x.aufEis(x.sp[0].pos) == (r == Rg::Eis));
        }
    }
    aufgaben();
    // Der ganze Weg am Stück und jede Runde für sich
    for (int v = 0; v < viel; v++) {
        Welt x;
        x.starteLevel(w, p, Stufe::Leicht, {0, 1, 2, 3}, uint32_t(v + 1));
        for (auto& q : x.sp) q.computer = q.aktiv;
        Lauf l = spiele(x, .8f, 9, 60 * 60 * 60);
        int s = 0;
        for (int t : l.takte) s += t;
        if (!l.fertig)
            for (int k = 1; k <= 31; k++) printf("  Welle %d: %d s, %d Neustarts\n", k, l.takte[size_t(k)] / TAKT, l.neu[size_t(k)]);
        printf("Leicht zu viert am Stück: %s, %d min, Aufstiege %d, Blasen %d\n", l.fertig ? "geschafft" : "NICHT fertig", s / TAKT / 60, l.stufe, l.blasen);
        PRUEFE(l.fertig);
    }
    printf("%d Prüfungen, %d Fehler\n", geprueft, fehler);
    return fehler > 0;
}
