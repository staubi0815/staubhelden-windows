// Bosse und Level ab 1-3. Aufruf: test_boss [Runden]   druckt je Boss die Kampfdauer
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <mutex>
#include <sstream>
#include <thread>
#include "../src/sim/sim.h"
using namespace sim;
static std::atomic<int> fehler{0}, anzahl{0};
#define PRUEFE(b)                                                   \
    do {                                                            \
        anzahl++;                                                   \
        if (!(b)) {                                                 \
            fehler++;                                               \
            printf("  FEHLER %s:%d  %s\n", __FILE__, __LINE__, #b); \
        }                                                           \
    } while (0)
using E4 = std::array<Eingabe, 4>;
static Werte w;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static LevelPlan plan(const std::string& nr) {
    return LevelPlan::lade(lies("data/level-" + nr + ".json"), "level-" + nr + ".json");
}
static bool gab(const Welt& x, EA a) {
    for (auto& q : x.ereignisse)
        if (q.art == a) return true;
    return false;
}
// Stellt die Gruppe auf den Kampfplatz mit dieser Nummer und lässt den Kampf beginnen
static Welt platz(const LevelPlan& p, int nr, std::array<int, 4> h, Stufe s, uint32_t saat = 7) {
    Welt x;
    x.starteLevel(w, p, s, h, saat);
    x.kampfZahl = nr;
    for (int i = 0; i < 4; i++)
        if (x.sp[i].aktiv) {
            x.sp[i].computer = true, x.sp[i].gelernt = true, x.sp[i].wahl = int((saat + i) % 3);
            x.sp[i].pos = p.kampf[nr].f.mitte() + V2{-3.f + 2 * i, p.kampf[nr].f.halb().z * .6f};
            // bis hierher sind die Helden etwa zwei Stufen aufgestiegen
            x.sp[i].maxLeben += 4, x.sp[i].leben = x.sp[i].maxLeben;
        }
    x.tick({});
    return x;
}
static int bossPlatz(const LevelPlan& p) {
    for (size_t i = 0; i < p.kampf.size(); i++)
        if (p.kampf[i].boss != BA::Keiner) return int(i);
    return -1;
}
struct Ergebnis {
    double zeit = 0, neu = 0, weh = 0, wanken = 0;
    int gut = 0, frei = 0;
};
// Computerspieler gegen den Boss. nurLaufen: ein Unverwundbarer schlägt nicht, zählt aber die Treffer
static Ergebnis kampf(const LevelPlan& p, int n, Stufe s, float k, int runden, int held = -1) {
    std::atomic<int> nr{0};
    std::mutex m;
    Ergebnis e;
    auto arbeit = [&] {
        for (int r; (r = nr++) < runden;) {
            std::array<int, 4> h{-1, -1, -1, -1};
            for (int i = 0; i < n; i++) h[i] = held >= 0 ? held : (r + i) % 3;
            auto x = platz(p, bossPlatz(p), h, s, 100 + r * 17);
            int wandel = 0, wank = 0, vorher = x.boss.leben;
            double weh = 0;
            bool frei = false;
            while (!frei && !x.verloren && x.takt < TAKT * 60 * 12) {
                E4 in;
                for (int i = 0; i < n; i++) in[i] = computerspieler(x, i, k);
                std::array<int, 4> voll;
                for (int i = 0; i < 4; i++) voll[i] = x.sp[i].leben == x.sp[i].maxLeben;
                int versuche = x.versuche;
                x.tick(in);
                if (x.pech >= 2) x.helfer = true;
                wandel += gab(x, EA::BossWandel), wank += gab(x, EA::BossWankt);
                for (auto& q : x.ereignisse) {
                    if (q.art == EA::Schmerz) weh += q.wert / 2;
                    if (q.art == EA::Blase && voll[int(q.wert)]) PRUEFE(!"von voll auf null");
                }
                if (x.versuche == versuche && x.boss.leben > vorher) PRUEFE(!"Boss heilt sich");
                vorher = x.boss.leben;
                for (auto& g : x.ge)
                    if (!(x.boss.heu && x.boss.luft) && g.lebt && g.art == Art::Teil &&
                        !x.plan.kampf[x.kampf].f.drin(g.pos, g.dick * .5f))
                        PRUEFE(!"Boss außerhalb des Platzes");
                frei = gab(x, EA::BossFrei);
            }
            std::lock_guard<std::mutex> l(m);
            if (!frei && !x.verloren) printf("  hängt: Lauf %d zu %d, Runde %d, Zustand %d, Aufgabe %d, Angriff %d, Krone %d, Neustarts %d\n", r, n, x.boss.phase, int(x.boss.z), int(x.aufgabe()), x.boss.angriff, int(x.krone.z), x.versuche);
            PRUEFE(frei || (s == Stufe::Hardcore && x.verloren) || (s >= Stufe::Schwer && x.versuche >= 1));  // neu angefangen heißt: verloren, nicht hängen geblieben
            if (frei) PRUEFE(x.versuche ? wandel < x.bossRunden() : wandel == x.bossRunden() - 1);  // ein Neustart kurz vor der Verwandlung überspringt sie
            if (frei) e.zeit += x.takt / 60., e.frei++;
            e.neu += double(x.versuche) / runden, e.weh += weh / n / runden;
            e.wanken += double(wank) / runden;
            e.gut += frei && x.versuche == 0;
        }
    };
    std::thread t(arbeit);
    arbeit();
    t.join();
    e.zeit /= std::max(1, e.frei);
    return e;
}
// Der goldene Schild: lässt nichts durch, dauert nicht ewig, und danach steht der Boss offen. Für alle Bosse
static void schilde() {
    std::vector<LevelPlan> alle;
    for (int welt = 1; welt <= 9; welt++)
        for (int l = 1; l <= 5; l++)
            if (auto p = plan(std::to_string(welt) + "-" + std::to_string(l)); bossPlatz(p) >= 0) alle.push_back(p);
    for (BA a : {BA::Kettenkarl, BA::Hammerhans, BA::BumerangBert, BA::Goldritter, BA::Klunkerkoenig}) {
        auto p = plan("1-3");
        p.kampf[size_t(bossPlatz(p))].boss = a, alle.push_back(p);
    }
    std::atomic<size_t> nr{0};
    std::mutex m;
    auto arbeit = [&] {
        for (size_t r; (r = nr++) < alle.size();) {
            const auto& p = alle[r];
            const BA art = p.kampf[size_t(bossPlatz(p))].boss;
            auto x = platz(p, bossPlatz(p), {0, 1, 2, -1}, Stufe::Mittel, 11);
            int zu = 0, laengste = 0, summe = 0, auf = 0, kling = 0, puste = 0, durch = 0;
            for (int t = 0; t < TAKT * 240 && x.boss.z != BZ::Befreit; t++) {
                E4 in;
                for (int i = 0; i < 3; i++) in[size_t(i)] = computerspieler(x, i, .3f), x.sp[size_t(i)].leben = x.sp[size_t(i)].maxLeben;
                const bool vor = x.bossSchild() && x.boss.z == BZ::Angriff;
                const int leben = x.boss.leben;
                x.tick(in);
                bool riese = false;  // der darf
                for (auto& q : x.sp) riese |= q.kraft == Kr::Riese;
                durch += vor && x.bossSchild() && x.boss.leben < leben && !riese && !gab(x, EA::GoldTrifft) && !gab(x, EA::RollTurm);  // Goldapfel und Schneekugel sind die Aufgabe, die treffen immer
                zu = x.bossSchild() && x.boss.z == BZ::Angriff ? zu + 1 : 0, laengste = std::max(laengste, zu), summe += zu > 0;
                auf += gab(x, EA::SchildAuf), kling += gab(x, EA::SchildKling), puste += x.boss.puste && x.boss.t == 1;
            }
            std::lock_guard<std::mutex> l(m);
            printf("  %-24s Schild %2d-mal, längster %4.1f s, %2.0f %% der Zeit, Kling %3d, außer Puste %2d, frei %d\n", x.bossWerte().name.c_str(), auf, laengste / 60., 100. * summe / std::max(1, x.takt), kling, puste, x.boss.z == BZ::Befreit);
            if (art != BA::Einsiedler) PRUEFE(!durch);  // wer beim Krebs auf dem Dach landet, kommt auch so durch
            PRUEFE(laengste < 60 * 9);
            if (zielPlan(art)) {  // Bosse mit Ziel tragen Gold nur beim Verwandeln und Aufrappeln
                PRUEFE(!summe && !puste && auf > 0);
                continue;
            }
            if (art != BA::Klunkerkoenig && art != BA::Grossmaul && art != BA::Berta && art != BA::Granit) PRUEFE(auf > 0 && puste > 0);
        }
    };
    std::thread t(arbeit);
    arbeit();
    t.join();
}
// ---------- Bosse mit Ziel: erst die Aufgabe, dann das K.O. ----------
static std::vector<std::string> zielLevel() {
    std::vector<std::string> v;
    for (int welt = 1; welt <= 9; welt++)
        for (int l = 1; l <= 5; l++) {
            const auto nr = std::to_string(welt) + "-" + std::to_string(l);
            if (auto p = plan(nr); bossPlatz(p) >= 0 && zielPlan(p.kampf[size_t(bossPlatz(p))].boss)) v.push_back(nr);
        }
    return v;
}
static void heil(Welt& x) {
    for (auto& q : x.sp)
        if (q.aktiv) q.leben = q.maxLeben;
}
// Schaden gibt es nur im K.O., je K.O. höchstens eine Runde, und die Gelegenheit kommt rechtzeitig
struct Wache {
    int phase = 0, leben = 0, ohne = 0, ko = 0, stuecke = 0, versuche = 0;
    void sieh(const Welt& x, BZ vorher) {
        if (x.boss.leben < leben && x.versuche == versuche) PRUEFE(vorher == BZ::Wanken || vorher == BZ::Zieht || gab(x, EA::BossKo));  // Zieht: beim Drachen kommt zuletzt das Taschentuch
        PRUEFE(x.boss.phase <= phase + 1);
        if (x.boss.z != BZ::Befreit) PRUEFE(x.boss.leben >= x.boss.maxLeben * (x.bossRunden() - 1 - x.boss.phase) / x.bossRunden());
        phase = x.boss.phase, leben = x.boss.leben, versuche = x.versuche;  // nach einem Neustart hält er weniger aus
        ohne = std::max(ohne, x.boss.panzer.ohne);
        ko += gab(x, EA::BossKo), stuecke += gab(x, EA::PanzerAb);
    }
};
static void ziele() {
    for (const auto& nr : zielLevel()) {
        const auto p = plan(nr);
        const int platzNr = bossPlatz(p);
        const auto name = w.boss[size_t(p.kampf[size_t(platzNr)].boss) - 1].name;
        // Nur draufhauen: Der Held steht vier Minuten daneben und drückt A
        for (int n : {1, 4})
            for (uint32_t saat : {3u, 4u, 5u}) {
                auto x = platz(p, platzNr, {0, n > 1 ? 1 : -1, n > 1 ? 2 : -1, n > 1 ? 3 : -1}, Stufe::Schwer, saat);
                Wache wache{0, x.boss.leben};
                int kling = 0, nein = 0;
                for (int t = 0; t < 240 * TAKT && x.boss.z != BZ::Befreit; t++) {
                    E4 e;
                    const auto& g = x.ge[size_t(x.boss.vorn())];
                    heil(x), x.golem.kugel = {};  // sonst lägen ihre Kugeln dem Versetzten vor den Füßen
                    for (int i = 0; i < n; i++) {
                        x.sp[size_t(i)].pos = g.pos + V2{std::sin(i * 1.57f), std::cos(i * 1.57f)} * (g.dick + 1.1f);
                        x.sp[size_t(i)].schutz = 9;
                        e[size_t(i)].angriff = t % 10 < 4, e[size_t(i)].ziel = norm(g.pos - x.sp[size_t(i)].pos);
                    }
                    const auto vorher = x.boss.z;
                    x.tick(e);
                    wache.sieh(x, vorher);
                    kling += gab(x, EA::PanzerKling);
                    for (auto& q : x.ereignisse) nein += q.art == EA::ZielNein && int(q.wert) == 0;
                }
                PRUEFE(x.boss.z != BZ::Befreit && x.boss.phase < x.bossRunden() - 1);
                PRUEFE(kling > 20 && nein > 5 && nein <= 81);
                printf("  %-15s nur draufhauen zu %d: K.O. %d, Runde %d, Kling %d, Hinweise %d\n", name.c_str(), n, wache.ko, x.boss.phase + 1, kling, nein);
            }
        // Jede Aufgabe allein mit jedem Helden und zu viert, ohne Hilfe aus der Welt (die gibt es auf Schwer nicht)
        for (int held = 0; held <= HELDEN; held++) {
            double zeit = 0;
            int ohne = 0, stuecke = 0, ko = 0;
            for (int r = 0; r < 3; r++) {
                auto x = platz(p, platzNr, held < HELDEN ? std::array{held, -1, -1, -1} : std::array{r, 3, 4, (r + 1) % 3}, Stufe::Schwer, uint32_t(40 + r * 7));
                Wache wache{0, x.boss.leben};
                while (x.boss.z != BZ::Befreit && x.takt < 60 * TAKT * 8) {
                    E4 e;
                    heil(x);
                    for (int i = 0; i < 4; i++)
                        if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, .6f);
                    const auto vorher = x.boss.z;
                    x.tick(e);
                    wache.sieh(x, vorher);
                    if (x.boss.panzer.ohne == 6 * TAKT + 1) printf("  zu lange ohne Gelegenheit: Held %d Zustand %d Angriff %d Takt %d, Aufgabe %d, Ziel %d\n", held, int(x.boss.z), x.boss.angriff, x.boss.t, int(x.aufgabe()), x.boss.ziel);
                }
                PRUEFE(x.boss.z == BZ::Befreit);
                zeit += x.takt / 180., ohne = std::max(ohne, wache.ohne), stuecke += wache.stuecke, ko += wache.ko;
            }
            PRUEFE(ohne <= 6 * TAKT);
            printf("  %-15s Held %d: %3.0f s, Stücke %d, K.O. %d, längste Zeit ohne Gelegenheit %.1f s\n", name.c_str(), held, zeit, stuecke, ko, ohne / 60.);
        }
        // Gelegenheit spätestens alle sechs Sekunden, auch wenn niemand etwas tut. Hilfe kommt auf Leicht und Mittel nach 45 Sekunden
        for (int s = 0; s < STUFEN; s++)
            for (int n : {1, 2, 4}) {
                int ohne = 0, hilfe = 0;
                for (int phase = 0; phase < ZIEL_RUNDEN; phase++) {
                    auto x = platz(p, platzNr, {0, n > 1 ? 1 : -1, n > 2 ? 2 : -1, n > 2 ? 3 : -1}, Stufe(s), uint32_t(11 + phase));
                    if (phase >= x.bossRunden()) break;
                    x.boss.phase = x.haltepunkt = phase, x.zielNeu();
                    for (int t = 0; t < 60 * TAKT; t++) {
                        heil(x);
                        for (int i = 0; i < n; i++) x.sp[size_t(i)].schutz = 9;
                        x.tick({});
                        if (x.boss.panzer.ohne == 6 * TAKT + 1) printf("  zu lange ohne Gelegenheit: Runde %d Zustand %d Angriff %d Takt %d, Aufgabe %d\n", phase, int(x.boss.z), x.boss.angriff, x.boss.t, int(x.aufgabe()));
                        ohne = std::max(ohne, x.boss.panzer.ohne), hilfe += gab(x, EA::ZielHilfe) + gab(x, EA::RkHilft);  // bei Rasselina zieht Zischel mit
                    }
                }
                PRUEFE(ohne <= 6 * TAKT);
                PRUEFE(s <= 1 ? hilfe > 0 : !hilfe);
                printf("  %-15s Stufe %d zu %d: niemand tut etwas, längste Zeit ohne Gelegenheit %.1f s, Hilfe %d\n", name.c_str(), s, n, ohne / 60., hilfe);
            }
        // Computerfreunde lösen jede Aufgabe zügig selbst. Ist ein Mensch dabei, hat er zuerst den Vortritt
        for (int phase = 0; phase < ZIEL_RUNDEN; phase++) {
            double allein = 0, mit = 0;
            int runden = 0;
            for (uint32_t saat = 1; saat <= 12; saat++)
                for (bool mensch : {false, true}) {
                    auto x = platz(p, platzNr, {mensch ? 0 : 2, mensch ? 2 : -1, -1, -1}, Stufe::Schwer, saat * 13);
                    if (phase >= (runden = x.bossRunden())) break;
                    const int wer = mensch;
                    x.sp[0].computer = !mensch, x.sp[size_t(wer)].computer = true;
                    x.boss.phase = x.haltepunkt = phase, x.zielNeu();
                    int t = 0;
                    for (bool da = false; t < 90 * TAKT && !da; t++) {
                        E4 e;
                        heil(x);
                        e[size_t(wer)] = computerspieler(x, wer, .8f);
                        if (mensch) x.sp[0].schutz = 9, e[0].weg = {t % 60 < 30 ? .3f : -.3f, 0};  // tritt auf der Stelle
                        x.tick(e);
                        da = gab(x, EA::PanzerAb);
                    }
                    (mensch ? mit : allein) += t / 12. / TAKT;
                }
            if (phase >= runden) break;
            printf("  %-15s Runde %d: erstes Stück eines Computerfreunds nach %.1f s, neben einem Menschen nach %.1f s\n", name.c_str(), phase + 1, allein, mit);
            PRUEFE(allein < 35 && mit > 6 && mit < 45);  // Rasselina allein in Runde 3: 30 s. Wichtelturm: Schüsse der Freunde stoßen die Kugel auch versehentlich an
        }
        // Deckel, Aufrappeln und Neustart an der richtigen Runde
        for (int s = 0; s < STUFEN; s++) {
            auto x = platz(p, platzNr, {0, -1, -1, -1}, Stufe(s));
            x.sp[0].computer = false;
            for (int i = 0; i < 200; i++) heil(x), x.tick({});
            const int runden = x.bossRunden();
            for (int r = 0; r < runden; r++) {
                PRUEFE(x.boss.phase == r && x.boss.leben == x.boss.maxLeben * (runden - r) / runden && x.zielFertig() == 0);
                // ein Neustart mitten in der Runde fängt genau diese wieder an. Auf Hardcore gibt es keinen
                if (s < 3) {
                    x.zielTest();
                    x.sp[0].z = SZ::Blase, x.sp[0].leben = 0, x.sp[0].t = 0;
                    for (int i = 0; i < 110; i++) x.tick({});
                    PRUEFE(x.versuche == r + 1 && x.boss.phase == r && x.boss.leben == x.boss.maxLeben * (runden - r) / runden && x.zielFertig() == 0);
                    for (int i = 0; i < 200; i++) heil(x), x.tick({});
                }
                // ein K.O. ohne Schaden: Er rappelt sich auf, und die Aufgabe ist kürzer
                x.bossKoTest();
                PRUEFE(x.boss.z == BZ::Wanken && x.boss.dauer == x.koZeit());
                for (int i = 0; i < x.koZeit() + 2; i++) heil(x), x.sp[0].pos = x.feldMitte() + V2{0, x.feldHalb().z - 1}, x.tick({});
                PRUEFE(x.boss.z == BZ::Rappelt && x.bossSchild() && x.boss.phase == r);
                for (int i = 0; i < 60; i++) heil(x), x.tick({});
                PRUEFE(x.panzerDa() && !x.bossSchild() && x.aufgabe() != ZS::Keine && (x.zielFertig() > 0 || x.zielStuecke() == 1));
                // ein riesiger Schlag im K.O. nimmt höchstens diese eine Runde
                x.bossKoTest();
                x.schlagTest(x.boss.teil[0], 100000);
                PRUEFE(r + 1 < runden ? x.boss.z == BZ::Rappelt && x.boss.phase == r + 1 && x.boss.leben == x.boss.maxLeben * (runden - r - 1) / runden : x.boss.z == BZ::Befreit || x.boss.z == BZ::Zieht);
                for (int i = 0; i < 300 && x.boss.z != BZ::Laeuft && x.boss.z != BZ::Befreit && x.boss.z != BZ::Zieht; i++) heil(x), x.tick({});
            }
        }
    }
}
// Schwere und Dauer: allein, zu zweit, zu viert. Geschafft heißt ohne Neustart. Aufruf: test_boss messe [Runden] [Level]
// Bosse mit eigenem Ablauf zeigen dieselben Zeichen: nie Gelb für mehr als drei Dinge, nie Panzer und Grün zugleich, und es dauert nie lange, bis wieder etwas zu tun ist
static void eigene() {
    for (const char* nr : {"7-3", "8-3", "8-5", "9-3", "9-5"}) {
        const auto p = plan(nr);
        for (int n : {1, 2, 4}) {
            Welt x = platz(p, bossPlatz(p), {0, n > 1 ? 2 : -1, n > 2 ? 1 : -1, n > 2 ? 3 : -1}, Stufe::Mittel, 5);
            int viel = 0, beides = 0, draussen = 0, ohne = 0, laengste = 0, gelb = 0, gruen = 0, klingt = 0, falsch = 0, voll = 0;
            for (int t = 0; t < 60 * 420 && x.boss.z != BZ::Befreit; t++) {
                E4 e;
                heil(x);
                for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = true, e[size_t(i)] = computerspieler(x, i, .8f);
                x.tick(e);
                if (!x.bossKampf() || x.boss.z == BZ::Auftritt || x.boss.z == BZ::Wandel || x.boss.z == BZ::Befreit) continue;
                int jetzt = 0;
                for (auto& o : x.zielOrte()) jetzt += o.jetzt, draussen += std::fabs(o.ort.x - x.feldMitte().x) > x.feldHalb().x + 2 || std::fabs(o.ort.z - x.feldMitte().z) > x.feldHalb().z + 2;  // bis dahin reicht ein Arm
                ZielOrt o;
                const bool offen = x.eigenOffen(o), innen = x.boss.art == BA::Knarz && x.knarz.innen;
                V2 q;
                viel += jetzt > 3, beides += offen && x.eigenPanzer(), gelb += jetzt > 0, gruen += offen, klingt += gab(x, EA::PanzerKling);
                falsch += offen && !x.zielpunkt(0, q), voll = std::max(voll, x.eigenFertig());
                ohne = jetzt || offen || innen ? 0 : ohne + 1, laengste = std::max(laengste, ohne);
            }
            printf("  %s zu %d: Gelb %d s, Grün %d s, längste Pause %.1f s, klingt %d mal, zu viel %d, beides %d, draußen %d, ohne Ziel %d\n", nr, n, gelb / 60, gruen / 60, laengste / 60., klingt, viel, beides, draussen, falsch);
            PRUEFE(viel == 0 && beides == 0 && draussen == 0 && falsch == 0);
            PRUEFE(gelb > 200 && gruen > 200);
            PRUEFE(x.boss.z == BZ::Befreit);
        }
    }
}
static void messe(int runden, const std::string& nur) {
    for (const auto& nr : zielLevel()) {
        if (!nur.empty() && nr != nur) continue;
        const auto p = plan(nr);
        printf("%s: geschafft ohne Neustart / Sekunden / Herzen je Held\n", w.boss[size_t(p.kampf[size_t(bossPlatz(p))].boss) - 1].name.c_str());
        for (float k : {.3f, .6f, .85f})
            for (int s = getenv("NUR") ? atoi(getenv("NUR")) : 0; s < (getenv("NUR") ? atoi(getenv("NUR")) + 1 : STUFEN); s++) {
                printf("  Können %.2f Stufe %d |", k, s);
                for (int n : {1, 2, 4}) {
                    const auto e = kampf(p, n, Stufe(s), k, runden);
                    printf("  %3.0f %% %4.0f s %4.1f", 100. * e.gut / runden, e.zeit, e.weh);
                }
                puts("");
            }
    }
}
static void tabelle(const LevelPlan& p, int runden) {
    printf("%s: Sekunden / Neustarts / verlorene Herzen / Wanken bei 1, 2, 3, 4 Spielern\n",
           w.boss[int(p.kampf[bossPlatz(p)].boss) - 1].name.c_str());
    const char* sn[3] = {"leicht", "mittel", "schwer"};
    for (int s = 0; s < 3; s++)
        for (float k : {.25f, .6f}) {
            printf("  %s %s |", sn[s], k < .5f ? "schwach" : "mittel ");
            for (int n = 1; n <= 4; n++) {
                auto e = kampf(p, n, Stufe(s), k, runden);
                printf("  %4.0f %3.1f %4.1f %3.1f", e.zeit, e.neu, e.weh, e.wanken);
            }
            puts("");
        }
    printf("  allein, mittel |");
    for (int h = 0; h < HELDEN; h++) {
        auto e = kampf(p, 1, Stufe::Mittel, .6f, runden, h);
        printf("  %s %.0f %.1f %.1f",
               h == 0   ? "Runa"
               : h == 1 ? "Pimm"
               : h == 2 ? "Finn"
                        : "Tamo",
               e.zeit, e.neu, e.weh);
    }
    puts("");
}
// Wer nur läuft und gut hinsieht, wird fast nie getroffen: jeder Angriff ist ohne Abwehr zu vermeiden
static void nurLaufen(const LevelPlan& p) {
    for (int s = 0; s < 3; s++) {
        int treffer = 0, sekunden = 0, je[2][6]{};
        for (int r = 0; r < 6; r++) {
            auto x = platz(p, bossPlatz(p), {2, -1, -1, -1}, Stufe(s), 50 + r);
            for (int t = 0; t < TAKT * 60; t++) {
                x.sp[0].leben = x.sp[0].maxLeben, x.torHalt = x.torVoll;
                for (auto& g : x.ge)  // nur der Boss selbst zählt
                    if (int(g.art) < ARTEN) g.lebt = false;
                if (t == TAKT * 25 && x.hatZiel())
                    x.bossTest();
                else if (t == TAKT * 25)
                    x.boss.leben = x.boss.maxLeben / 2 + 1;
                E4 e;
                e[0] = computerspieler(x, 0, 1.f);
                e[0].sprung = e[0].abwehr = e[0].spezial = e[0].angriff = false;
                if (t > TAKT * 25 && x.boss.phase == 0) e[0].angriff = t % 20 < 4;
                x.tick(e);
                for (auto& q : x.ereignisse)
                    if (q.art == EA::Schmerz) treffer++, je[x.boss.phase > 0][std::clamp(x.boss.angriff, 0, 5)]++;
            }
            sekunden += 60;
        }
        printf("  nur laufen, Stufe %d: %d Treffer in %d Sekunden, je Angriff", s, treffer, sekunden);
        for (auto& a : je) printf("  %d %d %d %d", a[0], a[1], a[2], a[3]);
        puts("");
        PRUEFE(treffer <= sekunden / (s == 2 ? 15 : 25));
    }
}
static void haltepunkt(const LevelPlan& p) {
    auto x = platz(p, bossPlatz(p), {0, -1, -1, -1}, Stufe::Mittel);
    const int voll = x.boss.maxLeben;
    PRUEFE(x.bossKampf() && x.boss.leben == voll && x.gegnerzahl() == 1 && gab(x, EA::BossDa));
    auto sterben = [&] {
        x.sp[0].z = SZ::Blase, x.sp[0].leben = 0, x.sp[0].t = 0;
        for (int i = 0; i < 110; i++) x.tick({});
    };
    x.boss.leben = voll * 3 / 4;
    sterben();
    PRUEFE(x.versuche == 1 && x.boss.leben == voll && x.gegnerzahl() == 1);
    for (int i = 0; i < 200; i++) x.tick({}), x.sp[0].leben = x.sp[0].maxLeben;
    x.boss.leben = voll / 2 + 1;
    int teil = x.boss.teil[0];
    bool da = false;
    for (int i = 0; i < 1200 && !da; i++) {
        x.sp[0].leben = x.sp[0].maxLeben;
        x.sp[0].schutz = 50;
        x.sp[0].pos = x.ge[teil].pos + V2{0, 1.2f + x.ge[teil].dick};
        E4 e;
        e[0].angriff = i % 10 < 4;
        x.tick(e);
        da = gab(x, EA::BossWandel);
    }
    PRUEFE(da && x.boss.leben == voll / 2 && x.boss.phase == 1);
    sterben();
    PRUEFE(x.boss.phase == 1 && x.boss.leben == voll / 2 && x.gegnerzahl() >= 1);
}
// Alle in Blasen, da zerfällt der letzte Staub: Der Sieg bleibt, die Helden kommen frei
static void siegBleibt(const LevelPlan& p) {
    auto x = platz(p, bossPlatz(p), {0, 1, -1, -1}, Stufe::Leicht);
    for (int i = 0; i < 200; i++) x.tick({}), x.sp[0].leben = x.sp[1].leben = 9;
    x.boss.phase = x.bossRunden() - 1, x.boss.leben = 1;
    if (x.hatZiel()) x.boss.z = BZ::Wanken, x.boss.t = 0, x.boss.dauer = 1 << 20;
    int g = x.boss.teil[0];
    x.ge[g].z = GZ::Pause, x.ge[g].brand = 41, x.ge[g].brandVon = 1;
    x.teamPunkte = x.teamZiel() - 1;
    for (int i = 0; i < 2; i++) x.sp[i].z = SZ::Blase, x.sp[i].leben = 0, x.sp[i].t = 80;
    bool frei = false, auf = false;
    for (int i = 0; i < 400; i++) x.tick({}), frei |= gab(x, EA::BossFrei), auf |= gab(x, EA::Aufstieg);
    PRUEFE(frei && !auf && x.versuche == 0 && x.kampf < 0 && x.sp[0].z == SZ::Frei && x.sp[1].z == SZ::Frei);
}
// Auf Schwer und Hardcore dauert das Wecken mit jedem Mal länger, auf Leicht und Mittel nie, und im neuen Kampf ist alles vergessen
static void dickeBlase() {
    const auto p = plan("1-3");
    std::array<std::array<int, 2>, STUFEN> dauer{};
    for (int st = 0; st < STUFEN; st++)
        for (int mal : {1, 4}) {
            Welt x = platz(p, bossPlatz(p), {0, 2, -1, -1}, Stufe(st), 5);
            x.keinerKommt();
            auto& b = x.sp[1];
            b.z = SZ::Blase, b.leben = 0, b.t = 0, b.blasen = mal, b.pos = x.sp[0].pos + V2{1.1f, 0};
            int t = 0;
            for (; t < 900 && b.z == SZ::Blase; t++) {
                E4 e;
                e[0].hilf = e[0].sprung = t > 2;
                heil(x), b.leben = b.z == SZ::Blase ? 0 : b.leben;
                x.sp[0].schutz = 9;
                x.tick(e);
            }
            dauer[size_t(st)][mal > 1] = t;
            if (mal == 1 || st == int(Stufe::Hardcore)) continue;
            for (int i : {0, 1}) x.sp[size_t(i)].z = SZ::Blase, x.sp[size_t(i)].leben = 0, x.sp[size_t(i)].t = 0;  // alle weg: neuer Versuch
            for (int t2 = 0; t2 < 200 && !x.versuche; t2++) x.tick({});
            PRUEFE(x.versuche == 1 && b.blasen == 0);
        }
    for (auto& d : dauer) printf("  Blase: erstes Mal %d, viertes Mal %d\n", d[0], d[1]);
    PRUEFE(dauer[0][0] == dauer[0][1] && dauer[1][0] == dauer[1][1]);
    PRUEFE(dauer[2][1] > dauer[2][0] * 3 / 2 && dauer[3][1] > dauer[3][0] * 5 / 2 && dauer[3][1] < 400);
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 6;
    w = Werte::lade(lies("data/werte.json"));
    const std::string nur = c > 1 ? v[1] : "";
    if (nur == "messe") return messe(c > 2 ? atoi(v[2]) : 20, c > 3 ? v[3] : ""), printf("%d Prüfungen, %d Fehler\n", int(anzahl), int(fehler)), fehler ? 1 : 0;
    puts("Bosse mit Ziel");
    ziele();
    puts("Bosse mit eigenem Ablauf");
    eigene();
    dickeBlase();
    if (nur == "ziel") return printf("%d Prüfungen, %d Fehler\n", int(anzahl), int(fehler)), fehler ? 1 : 0;
    auto apfel = plan("1-3");
    puts("Apfelbaum: vier Schläge befreien ihn, danach wirft er nicht mehr und lässt Äpfel fallen");
    {
        Welt x;
        x.starteLevel(w, apfel, Stufe::Mittel, {0, -1, -1, -1}, 3);
        Ding* b = nullptr;
        for (auto& d : x.dinge)
            if (d.art == DA::Baum && !b) b = &d;
        x.sp[0].pos = b->pos + V2{0, 4};
        bool wirft = false;
        for (int i = 0; i < 400 && !wirft; i++) {
            x.tick({});
            for (auto& f : x.gf) wirft |= f.lebt && f.apfel;
        }
        PRUEFE(wirft);
        x.sp[0].pos = b->pos + V2{0, 1.3f};
        E4 e;
        for (int i = 0; i < 300 && !b->fertig; i++) e[0].angriff = i % 10 < 4, x.sp[0].leben = 16, x.tick(e);
        int n = 0;
        for (auto& h : x.ha) n += h.lebt;
        PRUEFE(b->fertig && x.gesammelt == 1 && n >= 2 && gab(x, EA::BaumFrei));
        for (auto& f : x.gf) f.lebt = false;
        x.sp[0].leben = 4, x.sp[0].pos = b->pos + V2{-.9f, 1.4f}, x.sp[0].z = SZ::Frei;
        for (int i = 0; i < 300; i++) x.tick({});
        PRUEFE(x.sp[0].leben > 4);
        wirft = false;
        for (auto& f : x.gf) wirft |= f.lebt;
        PRUEFE(!wirft);
    }
    puts("Äpfel treffen Helden und Knochlinge, ein erhobener Schild hält sie ab");
    {
        auto x = platz(apfel, 0, {0, 2, -1, -1}, Stufe::Mittel);
        x.keinerKommt();
        x.wellenPause = 1 << 30;
        int g = x.erzeuge(Art::Knochling, {41, 1});
        x.ge[g].z = GZ::Betaeubt, x.ge[g].dauer = 1 << 30;
        x.sp[0].pos = {40.2f, 2}, x.sp[1].pos = {47, -4};
        for (auto& q : x.sp) q.computer = false;
        for (V2 z : {V2{40.6f, 1.6f}, V2{47, -4}}) {
            auto& f = x.gf[z.x > 45];
            f = Gefahr{};
            f.lebt = f.apfel = true, f.pos = z, f.r = 1.3f, f.ansage = 60, f.nr = 1;
        }
        E4 e;
        e[0].abwehr = true;
        int a = x.sp[0].leben, b = x.sp[1].leben, k = x.ge[g].leben;
        for (int i = 0; i < 70; i++) x.tick(e);
        PRUEFE(x.sp[0].leben == a && x.sp[1].leben < b && (x.ge[g].leben < k || !x.ge[g].lebt));
    }
    puts("Alle unterwegs in Blasen: es geht ohne Neustart weiter");
    {
        Welt x;
        x.starteLevel(w, apfel, Stufe::Mittel, {0, 1, -1, -1}, 3);
        for (int i = 0; i < 2; i++) x.sp[i].z = SZ::Blase, x.sp[i].leben = 0;
        for (int i = 0; i < 130; i++) x.tick({});
        PRUEFE(x.versuche == 0 && x.sp[0].z == SZ::Frei && x.sp[1].z == SZ::Frei);
    }
    puts("Schleime springen auf den Platz, an dem man stand. Ein Treffer davor hält sie auf");
    {
        auto x = platz(plan("1-5"), 0, {0, -1, -1, -1}, Stufe::Mittel);
        x.keinerKommt(), x.wellenPause = 1 << 30;
        x.sp[0].computer = false, x.sp[0].pos = {43, 1};
        int g = x.erzeuge(Art::Schleim, {45.6f, 1}), voll = x.sp[0].leben, flaechen = 0;
        for (int i = 0; i < 90 && !flaechen; i++) {
            x.tick({});
            for (auto& f : x.gf) flaechen += f.lebt && f.nass;
        }
        PRUEFE(flaechen == 1);
        E4 e;
        e[0].weg = {0, 1};
        for (int i = 0; i < 90; i++) x.tick(i < 50 ? e : E4{});
        PRUEFE(x.sp[0].leben == voll);  // weggelaufen
        bool weh = false;
        for (int i = 0; i < 400; i++) x.tick({}), weh |= gab(x, EA::Schmerz);
        PRUEFE(weh);
        for (int i = 0; i < 300 && x.ge[g].z != GZ::Ansage; i++) x.tick({});
        x.ge[g].z = GZ::Betaeubt, x.ge[g].dauer = 100, x.ge[g].t = 0;
        x.tick({});
        for (auto& f : x.gf) PRUEFE(!f.lebt);
    }
    puts("Omas Karren: fährt mit Helden, hält vor Staub, Kuchen kommen zurück");
    {
        auto p = plan("1-4");
        Welt x;
        x.starteLevel(w, p, Stufe::Mittel, {0, -1, -1, -1}, 3);
        PRUEFE(x.karren.da && x.karren.kuchen == KUCHEN && x.zuSammeln == KUCHEN);
        x.sp[0].pos = {-8, 6};
        for (int i = 0; i < 60; i++) x.tick({});
        x.sp[0].pos = x.karren.pos + V2{0, 9};
        float weg = x.karren.strecke;
        x.karren.tempo = 0;
        x.sp[0].pos = {-8.4f, 6.4f}, x.karren.pos = {4, 1};
        for (int i = 0; i < 60; i++) x.tick({});
        PRUEFE(x.karren.halt == KH::Allein && x.karren.strecke == weg);
        for (int i = 0; i < 1500; i++) x.sp[0].pos = x.karren.pos + V2{-1.5f, 1.2f}, x.tick({});
        PRUEFE(x.karren.halt == KH::Staub && x.karren.pos.x > 16 && x.karren.pos.x < 21 && x.kampf < 0);
        for (auto& g : x.ge)
            if (g.art == Art::Haufen) g.lebt = false;
        for (auto& d : x.dinge)
            if (d.art == DA::Haufen) d.fertig = true;
        for (int i = 0; i < 1500 && x.kampf < 0; i++) x.sp[0].pos = x.karren.pos + V2{-1.5f, 1.2f}, x.tick({});
        PRUEFE(x.kampf == 0 && laenge(x.karren.pos - p.kampf[0].f.mitte()) < 1.2f);
        x.keinerKommt(), x.wellenPause = 0;
        int g = x.erzeuge(Art::Schleim, x.karren.pos + V2{5, 3});
        x.sp[0].pos = x.karren.pos + V2{-9, 0};
        bool weg1 = false, heim = false, weg2 = false;
        for (int i = 0; i < 700 && !weg1; i++) x.sp[0].leben = 16, x.tick({}), weg1 = gab(x, EA::Geklaut);
        PRUEFE(weg1 && x.karren.kuchen == KUCHEN - 1 && x.ge[g].dieb == 2);
        for (int i = 0; i < 300 && !heim; i++) {
            x.sp[0].pos = x.ge[g].pos + V2{0, 1.2f};
            E4 e;
            e[0].angriff = i % 10 < 4;
            x.tick(e), heim = gab(x, EA::KuchenHeim);
        }
        PRUEFE(heim && x.karren.kuchen == KUCHEN);
        x.starteLevel(w, p, Stufe::Mittel, {0, -1, -1, -1}, 3);
        x.kampf = 0, x.karren.pos = p.kampf[0].f.mitte();
        g = x.erzeuge(Art::Schleim, x.karren.pos + V2{5, 3});
        for (int i = 0; i < 1500 && !weg2 && x.ge[g].lebt; i++)
            x.sp[0].leben = 16, x.sp[0].schutz = 60, x.sp[0].pos = x.feldMitte() + V2{-11, 7}, x.tick({}),
            weg2 = gab(x, EA::KuchenWeg);
        PRUEFE(weg2 && x.karren.kuchen == KUCHEN - 1 && x.ge[g].dieb == 0);
    }
    puts("Abgehängt: niemand sperrt sich vom Karren aus");
    for (V2 fern : {V2{55, -5}, V2{53, -4}, V2{57, -6}}) {
        auto p = plan("1-4");
        Welt x;
        x.starteLevel(w, p, Stufe::Leicht, {0, 1, -1, -1}, 3);
        x.kampfZahl = 1, x.karren.pos = {77, -15}, x.karren.halt = KH::Faehrt;
        while (x.karren.nr < int(p.weg.size()) && p.weg[x.karren.nr].x < 77) x.karren.nr++;
        x.sp[0].pos = {77, -13}, x.sp[1].pos = fern;
        for (auto& d : x.dinge)
            if (d.art == DA::Haufen || d.art == DA::Busch) d.fertig = true;
        for (auto& g : x.ge) g.lebt = false;
        float weg = x.karren.strecke;
        for (int i = 0; i < 30 * TAKT; i++) {  // einer wartet, der andere drückt zum Ausgang
            E4 e;
            e[1].weg = {1, i / 90 % 2 ? 1.f : 0.f};
            x.tick(e);
        }
        PRUEFE(x.karren.strecke > weg + 5 && laenge(x.sp[0].pos - x.karren.pos) < 16);
    }
    puts("Zusammenrollen trifft auch genau in der Mitte");
    {
        auto p = plan("1-5");
        for (float neben : {0.f, .6f, 1.f}) {
            Welt x;  // Phase 2 abwarten, dann neben der angesagten Mitte stehen bleiben
            x = platz(p, bossPlatz(p), {0, -1, -1, -1}, Stufe::Mittel);
            for (int i = 0; i < 200; i++) x.sp[0].leben = 9, x.sp[0].schutz = 9, x.tick({});
            x.sp[0].computer = false;
            x.boss.phase = x.haltepunkt = 1, x.zielNeu();
            bool rollt = false, weh = false;
            for (int i = 0; i < 6000 && !rollt; i++) {
                x.sp[0].leben = 9, x.sp[0].schutz = 9;
                x.tick({});
                rollt = x.boss.angriff == 3 && x.boss.schritt == 3;
            }
            PRUEFE(rollt);
            V2 m = (x.ge[x.boss.teil[0]].pos + x.ge[x.boss.teil[1]].pos) * .5f;
            x.sp[0].schutz = 0;
            for (int i = 0; i < 150; i++)
                x.sp[0].leben = 9, x.sp[0].pos = m + V2{neben, 0}, x.tick({}), weh |= gab(x, EA::Schmerz);
            PRUEFE(weh);
        }
    }
    puts("Goldener Schild");
    schilde();
    if (c > 1 && std::string(v[1]) == "schild") return printf("%d Prüfungen, %d Fehler\n", int(anzahl), int(fehler)), fehler ? 1 : 0;
    puts("Bahn trifft genau dort, wo sie gezeichnet ist");
    {
        Gefahr f;
        f.lebt = true, f.form = GF::Bahn, f.pos = {0, 0}, f.nach = {10, 0}, f.breit = 1.25f, f.ansage = 1, f.dauer = 60;
        auto je = [&](V2 q) {
            bool ja = false;
            for (f.t = 1; f.t < 62; f.t++) ja |= f.trifft(q);
            return ja;
        };
        PRUEFE(je({5, 1.2f}) && je({.1f, 0}) && je({9.9f, -1}));
        PRUEFE(!je({5, 1.3f}) && !je({-.1f, 0}) && !je({10.1f, 0}));
    }
    for (const char* nr : {"1-3", "1-5", "2-4", "2-5"}) {
        auto p = plan(nr);
        siegBleibt(p);
        puts("Boss: Haltepunkt bei der Hälfte, Laufen genügt, Dauer");
        if (!zielPlan(p.kampf[size_t(bossPlatz(p))].boss)) haltepunkt(p);  // die mit Ziel: siehe ziele()
        nurLaufen(p);
        tabelle(p, runden);
    }
    printf("%d Prüfungen, %d Fehler\n", int(anzahl), int(fehler));
    return fehler ? 1 : 0;
}
