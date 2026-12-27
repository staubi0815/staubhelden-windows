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
    int gut = 0;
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
            while (!frei && x.takt < TAKT * 60 * 12) {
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
            PRUEFE(frei);
            PRUEFE(wandel == 1);
            e.zeit += x.takt / 60. / runden, e.neu += double(x.versuche) / runden, e.weh += weh / n / runden;
            e.wanken += double(wank) / runden;
            e.gut += x.versuche == 0;
        }
    };
    std::thread t(arbeit);
    arbeit();
    t.join();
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
            if (art != BA::Klunkerkoenig && art != BA::Grossmaul && art != BA::Berta && art != BA::Granit) PRUEFE(auf > 0 && puste > 0);
        }
    };
    std::thread t(arbeit);
    arbeit();
    t.join();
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
                if (t == TAKT * 25) x.boss.leben = x.boss.maxLeben / 2 + 1;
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
    x.boss.phase = 1, x.boss.leben = 1, x.krone.gejagt = true;
    int g = x.boss.teil[0];
    x.ge[g].z = GZ::Pause, x.ge[g].brand = 41, x.ge[g].brandVon = 1;
    x.teamPunkte = x.teamZiel() - 1;
    for (int i = 0; i < 2; i++) x.sp[i].z = SZ::Blase, x.sp[i].leben = 0, x.sp[i].t = 80;
    bool frei = false, auf = false;
    for (int i = 0; i < 400; i++) x.tick({}), frei |= gab(x, EA::BossFrei), auf |= gab(x, EA::Aufstieg);
    PRUEFE(frei && !auf && x.versuche == 0 && x.kampf < 0 && x.sp[0].z == SZ::Frei && x.sp[1].z == SZ::Frei);
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 6;
    w = Werte::lade(lies("data/werte.json"));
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
        x.warteschlange.clear();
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
        x.warteschlange.clear(), x.wellenPause = 1 << 30;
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
        x.warteschlange.clear(), x.wellenPause = 0;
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
            x.boss.leben = x.boss.maxLeben / 2 + 1;
            bool rollt = false, weh = false;
            for (int i = 0; i < 6000 && !rollt; i++) {
                x.sp[0].leben = 9, x.sp[0].schutz = 9;
                if (!x.boss.phase) x.sp[0].pos = x.ge[x.boss.teil[0]].pos + V2{0, 1.2f + x.ge[x.boss.teil[0]].dick};
                E4 e;
                e[0].angriff = !x.boss.phase && i % 10 < 4;
                x.tick(e);
                rollt = x.boss.phase && x.boss.angriff == 3 && x.boss.schritt == 3;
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
        haltepunkt(p);
        nurLaufen(p);
        tabelle(p, runden);
    }
    printf("%d Prüfungen, %d Fehler\n", int(anzahl), int(fehler));
    return fehler ? 1 : 0;
}
