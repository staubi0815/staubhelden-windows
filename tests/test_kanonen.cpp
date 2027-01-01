// 5-4 „Kanonenbucht": Schiffsfahrt, Kanonengolems und die Computerspieler darin.
// Aufruf: test_kanonen [Runden]. Gibt Dauer und Zwischenfälle je Stufe und Spielerzahl aus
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
constexpr int FAHRT = 0, GOLEMS = 2;  // Kampfplätze
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt neu(int n, Stufe st, uint32_t saat = 5, bool freunde = false) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, st, h, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = freunde;
    x.nurSpielen(FAHRT);
    for (int t = 0; t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static void ruhig(Welt& x) { x.schiff.dinge.clear(), x.schiff.schuss.clear(), x.schiff.leck.clear(), x.schiff.fahrt = -900; }
static SfDing ding(int art, V2 o, int leben = 1) {
    SfDing d;
    d.art = art, d.o = o, d.leben = d.voll = leben, d.laedt = 99999;
    return d;
}
static void fahren() {
    {  // Steuern: mit Y ans Rad, hoch und runter lenkt, B steht wieder auf
        Welt x = neu(1, Stufe::Mittel);
        PRUEFE(x.sfLaeuft() && x.spiel.runde == 1, "startet nicht");
        ruhig(x);
        auto& s = x.schiff;
        {
            x.sp[0].pos = x.sfOrt(SF_PLATZ[0]);
            const float vor = s.z;
            for (int t = 0; t < TAKT; t++) {
                E4 e{};
                e[0].weg = {0, 1};
                x.tick(e);
            }
            PRUEFE(std::fabs(s.z - vor) < .05f && s.posten[0] < 0, "lenkt ohne den Platz");
            x.sp[0].pos = x.sfOrt(SF_PLATZ[0]);
            E4 e{};
            e[0].hilf = true;
            x.tick(e);
            PRUEFE(s.posten[0] == 0, "Y nimmt das Rad nicht");
        }
        for (float hin : {1.f, -1.f}) {
            const float vor = s.z;
            for (int t = 0; t < TAKT; t++) {
                E4 e{};
                e[0].weg = {0, hin};
                x.tick(e);
            }
            PRUEFE((s.z - vor) * hin > 1.2f, "lenkt %.2f m", s.z - vor);
            PRUEFE(laenge(x.sp[0].pos - x.sfOrt(SF_PLATZ[0])) < .3f, "Held läuft vom Rad weg");
        }
        {
            E4 e{};
            e[0].hoch = true;
            x.tick(e);
            PRUEFE(s.posten[0] < 0, "B steht nicht auf");
        }
        for (int t = 0; t < 60; t++) {  // und dann läuft man wieder
            E4 e{};
            e[0].weg = {1, 0};
            x.tick(e);
        }
        PRUEFE(x.sfPlatz(0) != 0, "klebt am Rad");
        for (int t = 0; t < 300; t++) {  // und nie über Bord
            E4 e{};
            e[0].weg = norm(V2{std::sin(float(t) * .05f), std::cos(float(t) * .037f)}), e[0].renn = t % 90 < 5;
            x.tick(e);
            const V2 o = x.sp[0].pos - x.feldMitte();
            PRUEFE(std::fabs(o.x) < SF_HX && std::fabs(o.z) < SF_HZ, "über Bord bei %.1f %.1f", o.x, o.z);
        }
    }
    {  // Kugel holen, laden, schießen: ohne Knopf bis auf den Schuss
        for (int k = 0; k < 2; k++) {
            Welt x = neu(1, Stufe::Mittel);
            ruhig(x);
            auto& s = x.schiff;
            const size_t n = size_t(k);
            s.laed = {0, 0};
            x.sp[0].pos = x.sfOrt(SF_PLATZ[3]), x.tick(NIX);
            PRUEFE(s.traegt[0] == 1, "keine Kugel genommen");
            x.sp[0].pos = x.sfOrt(SF_PLATZ[k + 1]);
            for (int t = 0; t < 30; t++) x.tick(NIX);
            PRUEFE(s.traegt[0] == 0 && s.laed[n] == 1, "nicht geladen: %d", s.laed[n]);
            const float seite = k ? 1.f : -1.f;
            {
                E4 e{};
                e[0].hilf = true;
                x.tick(e);
                x.tick(NIX);
            }
            s.dinge = {ding(SF_TURM, {s.fahrt + SF_PLATZ[k + 1].x + 1, 7.6f * seite})};
            int schuss = 0, weg = 0, leer = 0;
            for (int t = 0; t < 200; t++) {
                E4 e{};
                e[0].angriff = t % 60 < 3;
                x.tick(e), schuss += war(x, EA::SfSchuss), weg += war(x, EA::SfTurmWeg), leer += war(x, EA::SfLeer);
            }
            PRUEFE(s.posten[0] == k + 1, "sitzt nicht an der Kanone %d", k);
            PRUEFE(schuss == 1 && weg == 1 && leer > 0, "Kanone %d: %d Schüsse, %d Türme, %d leer", k, schuss, weg, leer);
        }
    }
    {  // Zielen: Der Stick dreht das Rohr, die Kugel fliegt schräg
        Welt x = neu(1, Stufe::Mittel);
        ruhig(x);
        auto& s = x.schiff;
        x.sp[0].pos = x.sfOrt(SF_PLATZ[1]);
        E4 e{};
        e[0].hilf = true;
        x.tick(e);
        PRUEFE(s.posten[0] == 1, "Y nimmt die Kanone nicht");
        e = {}, e[0].weg = {1, 0};
        for (int t = 0; t < 2 * TAKT; t++) x.tick(e);
        s.laed = {1, 0};
        e = {}, e[0].angriff = true;
        x.tick(e);
        PRUEFE(s.kugel.size() == 1 && s.kugel[0].v.x > 2, "Rohr %.2f, Kugeln %zu", s.rohr[0], s.kugel.size());
    }
    {  // Fels schlägt ein Leck, das Wasser steigt, dreimal A dichtet ab, dann wird gepumpt
        Welt x = neu(1, Stufe::Mittel);
        ruhig(x);
        auto& s = x.schiff;
        s.dinge = {ding(SF_FELS, {s.fahrt + 9, 1})};
        int rumst = 0;
        for (int t = 0; t < 180; t++) x.tick(NIX), rumst += war(x, EA::SfRumst);
        PRUEFE(rumst == 1 && s.leck.size() == 1 && s.wasser > 0, "Fels: %d, %zu Lecks, Wasser %.2f", rumst, s.leck.size(), s.wasser);
        int dicht = 0;
        for (int t = 0; t < 120 && !s.leck.empty(); t++) {
            x.sp[0].pos = x.sfOrt(s.leck[0].o) + V2{.8f, 0};
            E4 e{};
            e[0].angriff = t % 24 < 3;
            x.tick(e), dicht += war(x, EA::SfDicht);
        }
        const float vor = s.wasser;
        for (int t = 0; t < 60; t++) x.tick(NIX);
        PRUEFE(dicht == 1 && s.wasser < vor, "dicht %d, Wasser %.2f nach %.2f", dicht, vor, s.wasser);
    }
    {  // Fass bringt Punkte, kein Leck. Ein Schuss im Kreis wirft um, kostet aber kein Herz
        Welt x = neu(1, Stufe::Mittel);
        ruhig(x);
        auto& s = x.schiff;
        s.dinge = {ding(SF_FASS, {s.fahrt + 9, 1})};
        for (int t = 0; t < 120; t++) x.tick(NIX);
        PRUEFE(s.schaetze == 1 && s.leck.empty(), "Fass: %d", s.schaetze);
        SfSchuss q;
        q.ziel = {2, 0}, q.von = {0, -8}, q.dauer = 30;
        s.schuss = {q};
        x.sp[0].pos = x.sfOrt({2, .5f}), x.sp[0].schutz = 0;
        const int leben = x.sp[0].leben;
        int purzelt = 0;
        for (int t = 0; t < 40; t++) x.tick(NIX), purzelt += war(x, EA::SfPurzelt);
        PRUEFE(purzelt == 1 && x.sp[0].leben == leben && s.leck.size() == 1, "purzelt %d, Leben %d", purzelt, x.sp[0].leben);
    }
    {  // Voll: noch einmal, mit weniger Kanonen. Auf Leicht nie
        for (Stufe st : {Stufe::Leicht, Stufe::Schwer}) {
            Welt x = neu(1, st);
            auto& s = x.schiff;
            ruhig(x), s.wasser = .8f, s.leck = {{{-3, 0}, 0}, {{3, 1}, 0}};
            int voll = 0, noch = 0;
            for (int t = 0; t < 20 * TAKT; t++) x.tick(NIX), voll += war(x, EA::SfVoll), noch += war(x, EA::SfNochmal);
            PRUEFE((voll > 0) == (st != Stufe::Leicht) && noch == voll, "Stufe %d: voll %d, noch einmal %d", int(st), voll, noch);
        }
    }
    for (uint32_t saat = 1; saat < 40; saat++) {  // Jede Strecke ist fahrbar: neben jedem Felsen ist Platz, Felsen kommen nicht zu dicht
        Welt x = neu(1, Stufe::Hardcore, saat);
        const SfDing* vor = nullptr;
        for (auto& d : x.schiff.dinge) {
            if (d.art != SF_FELS) continue;
            PRUEFE(std::fabs(d.o.z) < SF_HZ + 1.1f && std::fabs(std::fabs(d.o.z) - SF_HZ - 1.45f) <= SF_FREI, "Fels bei z %.1f nicht zu umfahren", d.o.z);
            if (vor) PRUEFE(d.o.x - vor->o.x > 8, "Felsen nur %.1f m auseinander", d.o.x - vor->o.x);
            vor = &d;
        }
    }
    {  // A abseits der Plätze: rotes X
        Welt x = neu(1, Stufe::Mittel);
        ruhig(x);
        E4 e{};
        x.sp[0].pos = x.sfOrt({3.2f, 0}), x.tick(NIX), e[0].angriff = true;
        PRUEFE(x.sfPlatz(0) != 1 && x.sfPlatz(0) != 2, "steht an der Kanone");
        x.tick(e);
        PRUEFE(war(x, EA::WinkNein) == 1, "A abseits bleibt stumm");
    }
}
// ---------- Golems ----------
static Welt platz(std::array<int, 4> h, Stufe st, uint32_t saat) {
    Welt x;
    x.starteLevel(werte, plan, st, h, saat);
    x.kampfZahl = GOLEMS;
    const auto& f = plan.kampf[size_t(GOLEMS)].f;
    for (int t = 0; t < 900 && x.kampf != GOLEMS; t++) {
        for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = V2{f.a.x + 3.f, f.mitte().z - 1.5f + float(i)};
        x.tick(NIX);
    }
    for (int t = 0; t < 400 && (x.wellenPause > 0 || x.boss.z != BZ::Laeuft); t++) x.tick(NIX);
    PRUEFE(x.kampf == GOLEMS && x.boss.art == BA::Kanonengolems, "keine Golems");
    return x;
}
static Gegner& go(Welt& x, int k) { return x.ge[size_t(x.boss.teil[size_t(k)])]; }
static int hiebe(Welt& x, int k, float seite, int takte) {
    const int vorher = x.boss.leben;
    for (int t = 0; t < takte; t++) {
        auto& g = go(x, k);
        auto& q = x.sp[0];
        q.pos = g.pos + g.blick * (seite * (1.3f + g.dick)), q.leben = q.maxLeben, q.schutz = 9;
        if (q.z == SZ::Frei) q.blick = g.blick * -seite;
        E4 e{};
        e[0].angriff = t % 10 < 4, e[0].ziel = g.blick * -seite;
        x.tick(e);
    }
    return vorher - x.boss.leben;
}
static void golems(int viel) {
    {  // drei Körper, und an allen prallt alles ab
        Welt a = platz({0, -1, -1, -1}, Stufe::Mittel, 3);
        for (int k = 0; k < 3; k++) PRUEFE(a.boss.teil[size_t(k)] >= 0 && go(a, k).lebt, "Golem %d fehlt", k);
        for (int k = 0; k < 3; k++) PRUEFE(hiebe(a, k, 1, 40) == 0 && hiebe(a, k, -1, 40) == 0, "Golem %d nimmt am Panzer Schaden", k);
    }
    for (int held : {0, 1, 2, 3}) {  // Jeder Held kann eine liegende Kugel zurückschicken. Der Golem fällt um und bleibt liegen: ein Stück ist ab
        Welt x = platz({held, -1, -1, -1}, Stufe::Mittel, 3);
        x.golemPruef({0, 2.6f});
        const int leben = x.boss.leben;
        int zurueck = 0, faellt = 0;
        for (int t = 0; t < 180 && !faellt; t++) {
            auto& q = x.golem.kugel[0];
            x.sp[0].leben = 6, x.sp[0].schutz = 9;
            if (q.z == 2) x.sp[0].pos = q.o + V2{0, 1.5f};
            E4 e{};
            e[0].angriff = t % 24 < 4, e[0].ziel = {0, -1};
            if (x.sp[0].z == SZ::Frei) x.sp[0].blick = {0, -1};
            x.tick(e), zurueck += war(x, EA::GoZurueck), faellt += war(x, EA::GoFaellt);
        }
        PRUEFE(zurueck == 1 && faellt == 1 && x.boss.leben == leben && x.zielFertig() == 1, "Held %d: zurück %d, fällt %d", held, zurueck, faellt);
    }
    {  // Bleibt sie liegen, knallt sie: Wer daneben steht, verliert ein Herz, wer weg ist, nicht
        for (float weit : {.9f, 3.f}) {
            Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3);
            x.golemPruef({0, 4});
            int schmerz = 0, knall = 0;
            for (int t = 0; t < 420 && !knall; t++) {
                x.sp[0].pos = x.golem.kugel[0].o + V2{weit, 0}, x.sp[0].leben = 6;
                x.boss.z = BZ::Luecke, x.boss.t = 0, x.boss.dauer = 99;
                x.tick(NIX), knall += war(x, EA::GoKnall), schmerz += war(x, EA::Schmerz);
            }
            PRUEFE(knall == 1 && schmerz == (weit < 1), "%.1f m: Knall %d, Schmerz %d", weit, knall, schmerz);
        }
    }
    for (int held = 0; held < HELDEN; held++) {  // Der Turm: Schläge prallen ab, jede Kugel haut unten einen heraus, der dritte bringt das K.O.
        Welt x = platz({held, -1, -1, -1}, Stufe::Mittel, 3);
        x.boss.phase = x.haltepunkt = 1, x.zielNeu();
        x.bossTest(2);
        int raus = 0, ringe = 0;
        float hoch = 0;
        for (int t = 0; t < 1500 && x.boss.z == BZ::Angriff; t++) {
            auto& p = x.sp[0];
            p.leben = 6, p.schutz = 9;
            const GoKugel* da = nullptr;
            for (auto& q : x.golem.kugel)
                if (q.z == 2) da = &q;
            const V2 zu = norm(x.golem.fuss - (da ? da->o : p.pos));
            p.pos = da ? da->o - zu * 1.3f : x.feldMitte() + V2{0, 7};
            if (p.z == SZ::Frei) p.blick = zu;
            E4 e{};
            e[0].angriff = da && t % 24 < 4, e[0].ziel = zu;
            x.tick(e), raus += war(x, EA::GoFaellt), ringe += war(x, EA::GoRing), hoch = std::max(hoch, *std::max_element(x.golem.hoch.begin(), x.golem.hoch.end()));
            if (x.boss.z == BZ::Angriff) PRUEFE(x.zielFertig() == raus, "Stücke %d, raus %d", x.zielFertig(), raus);
        }
        PRUEFE(raus == 3 && ringe >= 3 && hoch > 3 && x.boss.z == BZ::Wanken && x.golem.liegt[0] && x.golem.liegt[1] && x.golem.liegt[2], "Held %d: raus %d, Ringe %d, hoch %.1f", held, raus, ringe, hoch);
        for (int t = 0; t < 60; t++) x.sp[0].schutz = 9, x.tick(NIX);
        for (int k = 0; k < 3; k++)
            for (int l = 0; l < k; l++) PRUEFE(laenge(go(x, k).pos - go(x, l).pos) > 1.5f, "liegen übereinander");
        for (int k = 0; k < 3; k++) PRUEFE(hiebe(x, k, 1, 20) > 0 || x.boss.z != BZ::Wanken, "Golem %d ist im K.O. nicht zu treffen", k);
    }
    {  // Ohne Kugeln steigt er von selbst wieder herunter
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3);
        x.boss.phase = x.haltepunkt = 1, x.zielNeu();
        x.bossTest(2);
        int ringe = 0;
        for (int t = 0; t < 1200 && x.boss.z == BZ::Angriff; t++) x.golem.kugel = {}, x.sp[0].schutz = 9, x.sp[0].leben = 6, x.tick(NIX), ringe += war(x, EA::GoRing);
        PRUEFE(ringe == 4 && x.boss.z != BZ::Angriff && !x.golem.turm, "Ringe %d", ringe);
    }
    {  // Über den Ring kann man springen
        for (bool hopp : {false, true}) {
            Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 3);
            x.bossTest(2);
            int schmerz = 0;
            const V2 steh = x.feldMitte() + V2{0, 5};
            for (int t = 0; t < 600 && x.boss.z == BZ::Angriff; t++) {
                x.golem.kugel = {};
                E4 e{};
                for (auto& f : x.gf)
                    if (f.lebt && f.form == GF::Ring && f.wirkt()) {
                        const float d = laenge(x.sp[0].pos - f.pos) - f.ring();
                        e[0].hoch = hopp && d > .5f && d < 1.4f;
                    }
                x.sp[0].pos = steh, x.sp[0].leben = 6;
                x.tick(e), schmerz += war(x, EA::Schmerz);
            }
            PRUEFE(hopp ? !schmerz : schmerz > 0, "Sprung %d: %d Treffer", hopp, schmerz);
        }
    }
    for (int st = 0; st < STUFEN; st++)
        for (float k : {.3f, .6f, .95f})
            for (int n : {1, 2, 4}) {
                int gut = 0, takte = 0, neu = 0, schmerz = 0, wankt = 0, zurueck = 0, knall = 0;
                std::array<int, 3> kam{};
                for (int v = 0; v < viel * 2; v++) {
                    Welt x = platz({v % 5, n > 1 ? (v + 1) % 5 : -1, n > 2 ? (v + 2) % 5 : -1, n > 3 ? (v + 3) % 5 : -1}, Stufe(st), uint32_t(v * 13 + 5));
                    for (auto& q : x.sp) q.computer = q.aktiv;
                    for (int t = 0; t < 60 * 60 * 5 && !x.verloren; t++) {
                        E4 e{};
                        for (int i = 0; i < 4; i++)
                            if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e), takte++;
                        for (auto& q : x.ereignisse) {
                            neu += q.art == EA::Neustart, wankt += q.art == EA::BossWankt, schmerz += q.art == EA::Schmerz, zurueck += q.art == EA::GoZurueck, knall += q.art == EA::GoKnall;
                            if (q.art == EA::BossAnsage) kam[size_t(q.wert)]++;
                        }
                        if (x.boss.art == BA::Kanonengolems && x.boss.z != BZ::Befreit)
                            for (int g = 0; g < 3; g++)
                                if (!std::isfinite(go(x, g).pos.x) || !x.begehbar(go(x, g).pos, .3f)) PRUEFE(false, "Golem %d steht draußen", g);
                        if (war(x, EA::BossFrei)) {
                            gut++;
                            break;
                        }
                    }
                }
                if (st < 3 && k > .5f) PRUEFE(gut == viel * 2, "nur %d von %d geschafft", gut, viel * 2);
                const double j = .5 / viel;
                printf("  Stufe %d Können %.2f %d Helden: %d von %d, %3.0f s, neu %.1f, gewankt %.1f, Kugeln zurück %.1f, geknallt %.1f, Treffer %.1f, Angriffe %d %d %d\n", st, double(k), n, gut, viel * 2,
                       takte * j / 60, neu * j, wankt * j, zurueck * j, knall * j, schmerz * j, kam[0], kam[1], kam[2]);
            }
}
int main(int c, char** v) {
    const int runden = c > 1 ? std::max(1, atoi(v[1])) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-5-4.json"), "5-4");
    PRUEFE(plan.kampf[FAHRT].spiel == SA::Schiff && plan.kampf[GOLEMS].boss == BA::Kanonengolems && plan.strand, "Leveldatei");
    fahren(), golems(std::max(1, runden / 2));
    puts("Schiffsfahrt: Sekunden, noch einmal, Lecks, geflickt, gerammt, Türme weg, purzelt");
    for (float k : {.7f, .25f})
        for (int st = 0; st < STUFEN; st++)
            for (int n = 1; n <= 4; n++) {
                float zeit = 0;
                std::array<float, 6> z{};
                for (int r = 0; r < runden; r++) {
                    Welt x = neu(n, Stufe(st), uint32_t(11 + r * 7), true);
                    std::array<int, 4> voll{};
                    for (int i = 0; i < n; i++) voll[size_t(i)] = x.sp[size_t(i)].leben;
                    int t = 0;
                    for (; t < 600 * TAKT && x.kampf == FAHRT && !x.gewonnen; t++) {
                        E4 e{};
                        for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e);
                        const EA was[6] = {EA::SfNochmal, EA::SfLeck, EA::SfDicht, EA::SfRumst, EA::SfTurmWeg, EA::SfPurzelt};
                        for (size_t q = 0; q < 6; q++) z[q] += float(war(x, was[q]));
                    }
                    PRUEFE(t < 600 * TAKT, "Stufe %d, %d Helden, Können %.2f: hängt in Runde %d", st, n, k, x.spiel.runde);
                    for (int i = 0; i < n; i++) PRUEFE(x.sp[size_t(i)].leben >= voll[size_t(i)], "Herz verloren");
                    zeit += float(t) / TAKT;
                }
                const float m = 1.f / float(runden);
                printf("  Können %.2f, Stufe %d, %d Helden: %4.0f s  %4.1f  %4.1f  %4.1f  %4.1f  %4.1f  %4.1f\n", k, st, n, zeit * m, z[0] * m, z[1] * m, z[2] * m, z[3] * m, z[4] * m, z[5] * m);
            }
    printf("Kanonenbucht: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
