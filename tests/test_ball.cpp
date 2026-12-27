// Bälle: Apfel-Tennis, Schleimbillard, Goldapfel, Kreisel in den Baum, Pilzpfützen, Wurzelknoten
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b)                                                            \
    do {                                                                     \
        anzahl++;                                                            \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d  %s\n", __LINE__, #b); \
    } while (0)
using E4 = std::array<Eingabe, 4>;
static Werte w;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static LevelPlan plan(const std::string& n) { return LevelPlan::lade(lies("data/level-" + n + ".json"), n); }
static bool gab(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static Welt platz(const LevelPlan& p, int k, std::array<int, 4> h, Stufe st, uint32_t saat = 7) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = k;
    const V2 m = p.kampf[k].f.mitte();
    for (int i = 0; i < 4; i++) x.sp[i].pos = m + V2{i * 1.4f - 2, 2}, x.sp[i].computer = true;
    x.tick({});
    return x;
}
struct Lauf {
    int takte = 0, neu = 0, schmerz = 0, steht = 0;
    bool fertig = false;
};
static Lauf spiele(Welt x, float koennen, int hoechstens) {
    Lauf l;
    const int k = x.kampf;
    std::array<V2, 4> ort{};
    std::array<int, 4> still{};
    for (; l.takte < hoechstens; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++) e[i] = computerspieler(x, i, koennen);
        x.tick(e);
        l.neu += gab(x, EA::Neustart), l.schmerz += gab(x, EA::Schmerz);
        for (int i = 0; i < 4; i++) {
            if (!x.sp[i].aktiv) continue;
            still[i] = laenge(x.sp[i].pos - ort[i]) > .02f || x.sp[i].z != SZ::Frei ? 0 : still[i] + 1;
            ort[i] = x.sp[i].pos;
            l.steht = std::max(l.steht, still[i]);
            PRUEFE(std::isfinite(x.sp[i].pos.x) && (x.kampf < 0 || x.begehbar(x.sp[i].pos, .3f)));
        }
        if (x.kampf != k) {
            l.fertig = true;
            for (auto& g : x.ge) PRUEFE(!(g.lebt && g.art == Art::Ball));
            break;
        }
    }
    return l;
}
static const std::array<int, 4> GRUPPE[7] = {{0, -1, -1, -1}, {1, -1, -1, -1}, {2, -1, -1, -1}, {3, -1, -1, -1},
                                             {0, 2, -1, -1},  {1, 3, 0, -1},   {0, 1, 2, 3}};
int main() {
    w = Werte::lade(lies("data/werte.json"));
    const auto p13 = plan("1-3"), p15 = plan("1-5"), p25 = plan("2-5");
    auto welcher = [](const LevelPlan& p, SA a) {
        for (size_t k = 0; k < p.kampf.size(); k++)
            if (p.kampf[k].spiel == a) return int(k);
        return -1;
    };
    const int tn = welcher(p13, SA::Tennis), bl = welcher(p15, SA::Billard);
    PRUEFE(tn >= 0 && bl >= 0);
    for (auto [name, p, k] : {std::tuple{"Apfel-Tennis", &p13, tn}, {"Schleimbillard", &p15, bl}}) {
        printf("%s: jede Gruppe, jede Stufe, stark und schwach\n", name);
        for (int s = 0; s < 4; s++)
            for (float koennen : {.2f, .6f, 1.f}) {
                printf("  Stufe %d Können %.1f:", s, koennen);
                for (auto& h : GRUPPE) {
                    auto l = spiele(platz(*p, k, h, Stufe(s), 5 + s), koennen, 60 * 240);
                    printf(" %5.0fs/%d/%d", l.takte / 60.f, l.neu, l.schmerz);
                    PRUEFE(l.fertig || s == 3 || (s == 2 && koennen < .3f));
                }
                puts("");
            }
    }
    puts("Tennis: ein Schlag im richtigen Moment schickt den Apfel zurück, ohne Schlag tut er weh");
    for (int held = 0; held < 4; held++) {
        auto x = platz(p13, tn, {held, -1, -1, -1}, Stufe::Mittel);
        int zurueck = 0, treffer = 0;
        for (int t = 0; t < 900 && !treffer; t++) {
            E4 e{};
            for (auto& g : x.ge)
                if (g.lebt && g.art == Art::Ball && g.z == GZ::Ansage && laenge(g.pos - x.sp[0].pos) < 1.9f)
                    e[0].angriff = t % 6 < 3;
            x.tick(e);
            zurueck += gab(x, EA::BallSchuss), treffer += gab(x, EA::BaumTreffer);
        }
        if (zurueck != 1 || treffer != 1) printf("  Held %d: %d zurück, %d Treffer\n", held, zurueck, treffer);
        PRUEFE(zurueck == 1 && treffer == 1);
    }
    {
        auto x = platz(p13, tn, {2, -1, -1, -1}, Stufe::Mittel);
        int weh = 0;
        for (int t = 0; t < 600; t++) x.tick({}), weh += gab(x, EA::Schmerz);
        PRUEFE(weh >= 1 && x.spiel.runde == 0);
        // Runas Schild wirft ihn auch zurück
        x = platz(p13, tn, {0, -1, -1, -1}, Stufe::Mittel);
        int zurueck = 0;
        for (int t = 0; t < 600; t++) {
            E4 e{};
            e[0].abwehr = true;
            x.tick(e), zurueck += gab(x, EA::BallSchuss);
        }
        PRUEFE(zurueck >= 1 && x.sp[0].verloren == 0);
    }
    puts("Tennis ab Mittel: Etwas zu früh zählt, viel zu früh nicht. Wer nur hämmert, gewinnt nicht");
    for (int st = 1; st < 3; st++)
        for (int held = 0; held < 4; held++)
            for (int frueh : {0, 12, 32}) {
                auto x = platz(p13, tn, {held, -1, -1, -1}, Stufe(st));
                bool zurueck = false, falsch = false, druck = false;
                for (int t = 0; t < 900 && !gab(x, EA::Schmerz) && !zurueck; t++) {
                    E4 e{};
                    for (auto& g : x.ge)
                        if (g.lebt && g.art == Art::Ball && g.z == GZ::Ansage) {
                            if (laenge(g.nach - x.sp[0].pos) > .4f) e[0].weg = norm(g.nach - x.sp[0].pos);
                            const int rest = g.dauer - g.t;
                            if (laenge(g.nach - x.sp[0].pos) < 2.4f && rest <= x.apfelHaengt() + 8 + frueh && rest > x.apfelHaengt() + 4 + frueh) e[0].angriff = druck = true;
                        }
                    x.tick(e);
                    zurueck |= gab(x, EA::BallSchuss), falsch |= gab(x, EA::WinkNein);
                }
                if (!druck || zurueck != (frueh < 20) || falsch != (frueh > 20)) printf("  Stufe %d Held %d, %d zu früh: zurück %d, falsch %d\n", st, held, frueh, zurueck, falsch);
                PRUEFE(druck && zurueck == (frueh < 20) && falsch == (frueh > 20));
            }
    for (int alle : {16, 30}) {
        int gewonnen = 0;
        for (uint32_t s = 1; s <= 4; s++) {
            auto x = platz(p13, tn, {int(s) % 4, -1, -1, -1}, Stufe::Mittel, s);
            x.sp[0].computer = false;
            for (int t = 0; t < 60 * 120 && x.kampf == tn; t++) {
                E4 e{};
                e[0].angriff = t % alle < 4;
                x.tick(e);
            }
            gewonnen += x.kampf != tn;
        }
        printf("  A alle %d Takte: %d von 4 gewonnen\n", alle, gewonnen);
        PRUEFE(gewonnen <= 1);
    }
    puts("Billard: Zielhilfe, Bande, der dicke zerspringt");
    {
        auto x = platz(p15, bl, {0, -1, -1, -1}, Stufe::Mittel);
        while (!x.baelle(BS::Schleim)) x.tick({});
        int da = x.baelle(BS::Schleim);
        PRUEFE(da == 2);
        int b = -1;
        for (int g = 0; g < MAX_GEGNER; g++)
            if (x.ge[g].lebt && x.ge[g].art == Art::Ball) b = g;
        x.ge[b].pos = {43, 3}, x.sp[0].pos = {43.2f, 1.5f}, x.sp[0].blick = {0, 1};
        for (auto& g : x.ge)
            if (g.lebt && g.art == Art::Ball && &g != &x.ge[b]) g.lebt = false;
        bool rein = false;
        for (int t = 0; t < 120 && !rein; t++) {
            E4 e{};
            e[0].angriff = t < 3;
            x.tick(e), rein |= gab(x, EA::Eingelocht);
        }
        PRUEFE(rein);
    }
    puts("Goldapfel: liegt nach dem Wurf da, drei zurückgeschlagene werfen den Schüttelbaum um");
    const int b13 = int(p13.kampf.size()) - 1;
    {
        auto x = platz(p13, b13, {0, -1, -1, -1}, Stufe::Mittel);
        int gold = -1;
        for (int t = 0; t < 1500 && gold < 0; t++) {
            x.sp[0].leben = x.sp[0].maxLeben;
            x.tick({});
            for (int g = 0; g < MAX_GEGNER; g++)
                if (x.ge[g].lebt && x.ge[g].art == Art::Ball) gold = g;
        }
        PRUEFE(gold >= 0);
        int gewankt = 0, vorher = x.boss.leben;
        for (int n = 0; n < 3; n++) {
            while (x.boss.z != BZ::Laeuft) x.sp[0].leben = x.sp[0].maxLeben, x.tick({});
            auto& g = x.ge[gold];
            auto& t0 = x.ge[x.boss.teil[0]];
            g = Gegner{}, g.lebt = true, g.art = Art::Ball, g.sorte = BS::Gold, g.z = GZ::Pause;
            g.pos = t0.pos + V2{0, 4.5f}, x.imFeld(g.pos, .5f);
            x.sp[0].pos = g.pos + V2{0, 1.3f}, x.sp[0].blick = {0, -1};
            bool traf = false;
            for (int t = 0; t < 60 && !traf; t++) {
                E4 e{};
                e[0].angriff = t < 3;
                x.tick(e), traf |= gab(x, EA::GoldTrifft), gewankt += gab(x, EA::PanzerAb);
            }
            PRUEFE(traf);
        }
        PRUEFE(gewankt == 3 && x.boss.leben == vorher && x.boss.lohn && x.boss.z == BZ::Wanken);
    }
    puts("Kreisel: lockt man ihn auf einen Baum, kracht er hinein, der Baum ist frei");
    {
        int kracht = 0, frei = 0;
        for (uint32_t s = 1; s < 9; s++) {
            auto x = platz(p13, b13, {0, -1, -1, -1}, Stufe::Mittel, s);
            x.haltepunkt = 1;
            x.boss.leben = x.boss.maxLeben / 2, x.boss.phase = 1, x.zielNeu();
            const Ding* baum = nullptr;
            for (auto& d : x.dinge)
                if (d.art == DA::Baum && x.begehbar(d.pos)) baum = &d;
            for (int t = 0; t < 2400 && !gab(x, EA::BaumKracht); t++) {
                x.sp[0].leben = x.sp[0].maxLeben;
                x.sp[0].pos = baum->pos + V2{0, 1.7f};
                x.tick({});
            }
            kracht += gab(x, EA::BaumKracht), frei += baum->fertig;
            if (gab(x, EA::BaumKracht)) PRUEFE(x.boss.z == BZ::Wanken && x.boss.lohn);
        }
        printf("  %d von 8\n", kracht);
        PRUEFE(kracht >= 7 && frei >= 7);
    }
    puts("Wurzelknoten: zwei Wurzeln, die sich kreuzen, verheddern sich");
    {
        int knoten = 0;
        for (uint32_t s = 1; s < 5; s++)
            for (int alle : {1, 2}) {
                auto x = platz(p25, int(p25.kampf.size()) - 1, {0, alle > 1 ? 1 : -1, -1, -1}, Stufe::Mittel, s);
                const V2 m = x.feldMitte();
                x.boss.phase = x.haltepunkt = 1, x.zielNeu();
                for (int t = 0; t < 2400; t++) {
                    // zu zweit die Seiten tauschen, allein im Bogen um die Wurzeln herum
                    for (int i = 0; i < alle; i++) {
                        x.sp[i].leben = x.sp[i].maxLeben;
                        const float a = std::sin(t * .03f + i * 3.14f);
                        const V2 wo = alle > 1 ? m + V2{a * 6, 2.f + i * 1.5f}
                                               : m + V2{std::sin(t * .02f) * 6, 1 + std::cos(t * .02f) * 4};
                        const V2 d = wo - x.sp[i].pos;
                        x.sp[i].pos = x.sp[i].pos + norm(d) * std::min(laenge(d), 5.4f / 60);
                    }
                    x.tick({});
                    if (gab(x, EA::Knoten)) {
                        knoten++;
                        break;
                    }
                }
            }
        printf("  %d von 8\n", knoten);
        PRUEFE(knoten >= 4);
    }
    puts("Netz und Betäubung lassen Äpfel in Ruhe: Ohne Schlag gibt es keinen Treffer am Baum");
    {
        const auto p13b = plan("1-3");
        int k = -1, treffer = 0;
        for (int i = 0; i < int(p13b.kampf.size()); i++)
            if (p13b.kampf[i].spiel == SA::Tennis) k = i;
        PRUEFE(k >= 0);
        auto x = platz(p13b, k, {2, -1, -1, -1}, Stufe::Mittel);
        for (int t = 0; t < 1500; t++) {
            for (int g = 0; g < MAX_GEGNER; g++)
                if (x.ge[g].lebt && x.ge[g].art == Art::Ball) {
                    x.fa[0] = Falle{true, x.ge[g].pos, 99, 0};
                    PRUEFE(x.ge[g].z != GZ::Betaeubt);
                }
            x.sp[0].leben = x.sp[0].maxLeben;
            x.tick({}), treffer += gab(x, EA::BaumTreffer);
        }
        PRUEFE(treffer == 0);
    }
    puts("Zwischen Kampf und Spiel bleibt der Platz zu, und im Abenteuer stört keine Auswahl das Spiel");
    for (const char* n : {"1-3", "1-5", "2-4"}) {
        const auto q = plan(n);
        for (int k = 1; k < int(q.kampf.size()); k++) {
            const auto& f = q.kampf[k].f;
            if (laenge(q.kampf[k - 1].f.mitte() - f.mitte()) > .1f) continue;
            for (int seite = 0; seite < 4; seite++) {
                Welt x;
                x.starteLevel(w, q, Stufe::Mittel, {0, -1, -1, -1}, 5);
                x.kampfZahl = k, x.atem = 200;
                x.sp[0].pos = f.mitte();
                E4 e{};
                e[0].weg = seite < 2 ? V2{seite ? 1.f : -1.f, 0} : V2{0, seite == 2 ? 1.f : -1.f};
                for (int t = 0; t < 190; t++) {
                    x.sp[0].pos = x.sp[0].pos + e[0].weg * .1f;
                    x.tick(e);
                    PRUEFE(f.drin(x.sp[0].pos, .2f));
                }
            }
        }
    }
    {
        const auto q = plan("1-5");
        for (int k = 0; k < int(q.kampf.size()); k++) {
            if (q.kampf[k].spiel == SA::Keins) continue;
            auto x = platz(q, k, {0, 1, 2, 0}, Stufe::Mittel);
            bool auf = false;
            for (int t = 0; t < 60 * 400 && x.kampf == k; t++) {
                E4 e{};
                for (int i = 0; i < 4; i++) e[i] = computerspieler(x, i, .9f);
                if (x.spiel.art != SA::Keins) x.teamPunkte = std::max(x.teamPunkte, x.teamZiel() + 1);
                x.tick(e), auf |= x.wahlZeit > 0;
            }
            PRUEFE(x.kampf != k && !auf);
        }
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
