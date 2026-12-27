// Superkräfte, Riesenparade und die gemischten Bosse
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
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
// Mitten im Kampfplatz k, Welle n beginnt sofort
static Welt platz(const LevelPlan& p, int k, int n, std::array<int, 4> h, Stufe st, uint32_t saat = 7) {
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = k;
    const V2 m = p.kampf[k].f.mitte();
    for (int i = 0; i < 4; i++) x.sp[i].pos = m + V2{i * 1.4f - 2, 2}, x.sp[i].computer = true;
    x.tick({});
    // bis zur gewünschten Welle weiterspringen
    for (int i = 0; i < 4000 && x.kampf >= 0 && x.welle < n; i++) {
        if (std::any_of(x.schuebe.begin(), x.schuebe.end(), [&](auto& s) { return s.welle >= n; })) std::erase_if(x.schuebe, [&](auto& s) { return s.welle < n; }), x.warteschlange.clear(), x.schub = 0;
        else x.keinerKommt();
        for (auto& g : x.ge)
            if (g.lebt && !steht(g.art)) g.lebt = false;
        x.teamPunkte = 0;
        x.tick({});
    }
    for (int i = 0; i < 400 && x.bossWartet; i++) x.tick({});  // im Wellenmodus tritt er erst nach dem Countdown auf
    return x;
}
static Welt arena(std::array<int, 4> h) {
    Welt x;
    x.starte(w, Stufe::Mittel, h, 7);
    x.keinerKommt();
    x.wellenPause = 1 << 28;
    for (auto& p : x.sp) p.leben = p.maxLeben = 200;
    return x;
}
static int setze(Welt& x, Art a, V2 p) {
    int i = x.erzeuge(a, p);
    for (auto& g : x.ge)
        if (g.lebt && g.z == GZ::Entsteht) g.z = GZ::Laeuft, g.t = 0;
    return i;
}
static void gib(Welt& x, int i, Kr k, int zeit = 600) {
    x.sp[i].kraft = k, x.sp[i].kraftZeit = x.sp[i].kraftVoll = zeit;
    if (k == Kr::Riese) x.sp[i].gross = w.k.riese_gross;
}

int main() {
    w = Werte::lade(lies("data/werte.json"));
    puts("Riese: tritt Kleine platt, stampft mit A, Rolle und Abwehr ruhen, danach wieder normal");
    {
        auto x = arena({0, -1, -1, -1});
        gib(x, 0, Kr::Riese, 300);
        x.sp[0].pos = {-4, 0};
        int g = setze(x, Art::Knochling, {-1, 0});
        E4 e;
        e[0].weg = {1, 0};
        bool platt = false;
        for (int i = 0; i < 80; i++) x.tick(e), platt |= gab(x, EA::Platt);
        PRUEFE(platt && (x.ge[g].platt > 0 || !x.ge[g].lebt || x.ge[g].leben < x.ge[g].maxLeben));
        for (auto& q : x.ge) q.lebt = false;
        g = setze(x, Art::Knochling, x.sp[0].pos + V2{2, 0});
        e = {};
        e[0].angriff = true;
        bool stampft = false;
        for (int i = 0; i < 20; i++) x.tick(e), stampft |= gab(x, EA::Stampf);
        PRUEFE(stampft && !x.ge[g].lebt);
        V2 p = x.sp[0].pos;
        e = {};
        for (int i = 0; i < 30; i++) x.tick(e);
        e[0].sprung = e[0].abwehr = e[0].spezial = true;
        for (int i = 0; i < 10; i++) x.tick(e);
        PRUEFE(x.sp[0].z == SZ::Frei && laenge(x.sp[0].pos - p) < .2f);
        bool aus = false, bald = false;
        for (int i = 0; i < 300; i++) x.tick({}), aus |= gab(x, EA::KraftAus), bald |= gab(x, EA::KraftBald);
        PRUEFE(aus && bald && x.sp[0].kraft == Kr::Keine && std::fabs(x.sp[0].gross - 1) < .01f);
    }
    puts("Zwei Riesen stampfen zusammen: Erdbeben. Freunde daneben hopst es, ohne dass es wehtut");
    {
        auto x = arena({0, 1, 2, -1});
        gib(x, 0, Kr::Riese), gib(x, 1, Kr::Riese);
        x.sp[0].pos = {-2, 0}, x.sp[1].pos = {2, 0}, x.sp[2].pos = {0, 1.5f};
        const int leben = x.sp[2].leben;
        E4 e;
        e[0].angriff = e[1].angriff = true;
        bool bebt = false, hopst = false;
        for (int i = 0; i < 40; i++) x.tick(e), bebt |= gab(x, EA::Erdbeben), hopst |= x.sp[2].hopps > 0;
        PRUEFE(bebt && hopst && x.sp[2].leben == leben);
    }
    puts(
        "Sternenglanz: nichts tut weh, Berühren wirft Gegner weg, Abklatschen gibt ihn kurz weiter, aber nicht im "
        "Kreis");
    {
        auto x = arena({0, 1, 2, -1});
        gib(x, 0, Kr::Stern);
        x.sp[0].pos = {0, 0}, x.sp[1].pos = {8, 0}, x.sp[2].pos = {-8, 0};
        int g = setze(x, Art::Krieger, {1.8f, 0});
        const int leben = x.sp[0].leben;
        E4 e;
        bool flog = false;
        float weit = 0;
        for (int i = 0; i < 90; i++)
            e[0].weg = {i < 12 ? 1.f : 0.f, 0}, x.tick(e), flog |= gab(x, EA::Fliegt),
            weit = std::max(weit, laenge(x.ge[g].pos - x.sp[0].pos));
        PRUEFE(x.sp[0].leben == leben && flog && weit > 2);
        x.ge[g].lebt = false;
        x.sp[1].pos = x.sp[0].pos + V2{1, 0};
        x.tick({});
        PRUEFE(x.sp[1].kraft == Kr::Stern && x.sp[1].geliehen && x.sp[1].kraftZeit <= int(w.k.stern_leihen));
        x.sp[0].pos = {0, -6}, x.sp[1].pos = {6, 6}, x.sp[2].pos = {6.9f, 6};
        x.tick({});
        PRUEFE(x.sp[2].kraft == Kr::Keine);
    }
    puts("Kugel: Menschen zuerst, die nächste bekommt ein anderer, ohne Menschen holen sie die Computer");
    {
        auto x = arena({0, 1, -1, -1});
        x.wellenPause = 0, x.dauerbetrieb = true;
        x.sp[1].computer = true;
        x.kugel = {true, false, Kr::Stern, {0, 0}, 50};
        PRUEFE(x.darfKugel(0) && !x.darfKugel(1));
        x.kraftWer = 0, x.sp[1].computer = false;
        PRUEFE(!x.darfKugel(0) && x.darfKugel(1));
        x.kugel.t = 400;
        PRUEFE(x.darfKugel(0));
        x.sp[0].computer = x.sp[1].computer = true, x.kraftWer = -1;
        PRUEFE(x.darfKugel(0) && x.darfKugel(1));
        x.sp[0].pos = {0, 0};
        x.tick({});
        PRUEFE(!x.kugel.lebt && (x.sp[0].kraft == Kr::Stern || x.sp[1].kraft == Kr::Stern));
    }
    puts("Riesenparade in 1-1: Sekunden, Neustarts, verlorene Herzen je Held bei 1, 2, 3, 4 Spielern");
    {
        auto p = plan("1-1");
        for (int s = 0; s < STUFEN; s++)
            for (float k : {.25f, .6f}) {
                printf("  Stufe %d, Können %.2f |", s, k);
                for (int n = 1; n <= 4; n++) {
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[i] = i;
                    auto x = platz(p, 2, 2, h, Stufe(s), 11 + n);
                    PRUEFE(x.parade.z == PZ::Kugel && x.berge() == 3 + n && x.kugel.alle);
                    int t = 0, da = 0;
                    bool riese = false;
                    for (; t < 60 * 400 && x.kampf >= 0 && !x.verloren; t++) {
                        E4 e;
                        for (int i = 0; i < n; i++) e[i] = computerspieler(x, i, k);
                        x.tick(e);
                        riese |= gab(x, EA::RieseDa);
                        da = std::max(da, x.gegnerzahl());
                    }
                    int herz = 0;
                    for (auto& q : x.sp) herz += q.aktiv ? q.verloren : 0;
                    if (!x.verloren) PRUEFE(x.kampf < 0 && riese);
                    PRUEFE(da <= 24);
                    if (!x.verloren)
                        for (auto& g : x.ge) PRUEFE(!g.lebt || g.art == Art::Haufen);
                    if (!x.verloren)
                        for (auto& q : x.sp) PRUEFE(q.kraft == Kr::Keine);
                    printf("  %3d %d %4.1f", t / 60, x.versuche, herz / 2.f / n);
                }
                puts("");
            }
    }
    puts("Parade: Neustart räumt Berge und Kugel auf und beginnt sie neu");
    {
        auto x = platz(plan("1-1"), 2, 2, {0, 1, -1, -1}, Stufe::Mittel);
        for (int i = 0; i < 300; i++) {
            E4 e;
            for (int k = 0; k < 2; k++) e[k] = computerspieler(x, k, .6f);
            x.tick(e);
        }
        PRUEFE(x.sp[0].kraft == Kr::Riese && x.sp[1].kraft == Kr::Riese);
        for (int k = 0; k < 2; k++) x.sp[k].z = SZ::Blase, x.sp[k].leben = 0, x.sp[k].t = 0;
        for (int i = 0; i < 120; i++) x.tick({});
        PRUEFE(x.versuche == 1 && x.parade.z == PZ::Kugel && x.berge() == 5 && x.sp[0].kraft == Kr::Keine);
    }
    puts("Bosse: jeder Angriff kommt vor, die Reihenfolge ist jedes Mal anders, Ketten nur ab Mittel");  // Bosse mit Ziel richten sich nach ihrer Aufgabe: test_boss ziel
    for (auto [nr, kp, art] : {std::tuple{"1-5", 0, 2}, {"2-4", 0, 3}}) {
        auto p = plan(nr);
        for (kp = 0; kp < int(p.kampf.size()) && int(p.kampf[kp].boss) != art; kp++) {
        }
        for (int s : {0, 1, 2}) {
            std::set<std::string> folgen;
            int ketten = 0;
            for (int haelfte : {0, 1}) {
                std::set<int> gesehen;
                for (uint32_t saat = 1; saat <= 4; saat++) {
                    auto x = platz(p, kp, 0, {0, 1, -1, -1}, Stufe(s), saat * 97);
                    x.torVoll = x.torHalt = 100000;
                    if (haelfte) x.haltepunkt = 1, x.versuche++, x.boss.phase = 1;
                    std::string folge;
                    for (int i = 0; i < 60 * 60; i++) {
                        for (auto& q : x.sp) q.leben = q.maxLeben, q.fest = 0;
                        x.boss.leben = x.boss.maxLeben, x.torHalt = x.torVoll, x.boss.panzer.offen = true;  // ohne Aufgabe dazwischen
                        if (x.boss.art == BA::Schleimkoenig && haelfte && x.boss.teil[1] < 0)
                            x.boss.teil[1] = setze(x, Art::Teil, x.ge[x.boss.teil[0]].pos + V2{3, 0});
                        x.tick({});
                        if (gab(x, EA::BossAnsage))
                            folge += char('0' + x.boss.angriff), gesehen.insert(x.boss.angriff), ketten += x.boss.kette;
                    }
                    folgen.insert(folge + char('a' + haelfte));
                    if (saat == 1) printf("  %s Stufe %d Hälfte %d: %s\n", nr, s, haelfte + 1, folge.c_str());
                }
                const size_t kann = art == 2 && haelfte ? 4 : 3;
                PRUEFE(gesehen.size() == kann);
            }
            PRUEFE(folgen.size() >= (s ? 6 : 4));
            PRUEFE(s ? ketten > 0 : ketten == 0);
        }
    }
    puts("Abklatschen unterbricht nichts, der zweite Schleimkönig landet immer in seinem Kreis");
    {
        Welt x;
        x.starte(w, Stufe::Mittel, {0, 1, -1, -1}, 7);
        x.keinerKommt(), x.wellenPause = 1 << 28;
        for (auto& g : x.ge) g.lebt = false;
        x.sp[0].kraft = Kr::Stern, x.sp[0].kraftZeit = x.sp[0].kraftVoll = 500;
        x.sp[1].z = SZ::Spezial, x.sp[1].t = 8;
        x.sp[1].pos = x.sp[0].pos + V2{.8f, 0};
        x.tick({});
        PRUEFE(x.sp[1].kraft == Kr::Stern && x.sp[1].z == SZ::Spezial);
        auto p = plan("2-2");
        int kp = -1;
        for (const char* nr : {"1-5", "2-2", "2-4"}) {
            auto q = plan(nr);
            for (int k = 0; k < int(q.kampf.size()); k++)
                if (q.kampf[k].boss == BA::Schleimkoenig) p = q, kp = k;
        }
        PRUEFE(kp >= 0);
        int sprung = 0, daneben = 0;
        for (int n = 2; kp >= 0 && n <= 4; n++)
            for (int s = 0; s < 4; s++) {
                std::array<int, 4> h{-1, -1, -1, -1};
                for (int i = 0; i < n; i++) h[i] = i;
                auto y = platz(p, kp, 0, h, Stufe(s), 9);
                y.haltepunkt = 1, y.boss.phase = 1;
                if (y.boss.teil[1] < 0) y.boss.teil[1] = setze(y, Art::Teil, y.ge[y.boss.teil[0]].pos + V2{3, 0});
                for (int i = 0; i < 60 * 40; i++) {
                    for (auto& q : y.sp) q.leben = q.maxLeben;
                    y.boss.leben = y.boss.maxLeben, y.boss.panzer.offen = true;
                    y.tick({});
                    if (y.boss.angriff != 1 || y.boss.z != BZ::Angriff) continue;
                    const int o = y.boss.teil[y.boss.krone ^ 1];
                    for (auto& f : y.gf)
                        if (o >= 0 && f.lebt && f.von == o && f.form == GF::Kreis && f.t == f.ansage)
                            sprung++, daneben += laenge(y.ge[o].pos - f.pos) > .5f;
                }
            }
        printf("  %d Hüpfer, %d daneben\n", sprung, daneben);
        PRUEFE(sprung > 10 && !daneben);
    }
    puts("Nach dem Boss: keine Kugel bleibt liegen, die Helden kommen ins Ziel");
    for (auto nr : {"1-3", "1-5", "2-4", "2-5"}) {
        auto p = plan(nr);
        int kp = 0;
        while (kp < int(p.kampf.size()) && p.kampf[kp].boss == BA::Keiner) kp++;
        for (int ab : {0, 1}) {  // einmal mit gerade erschienener Kugel
            auto x = platz(p, kp, 0, {0, 1, 2, -1}, Stufe::Mittel, 5);
            x.torVoll = x.torHalt = 100000;
            x.haltepunkt = 1, x.boss.phase = 1, x.boss.zahl = ab ? 5 : 0;
            if (x.boss.art == BA::Schleimkoenig && x.boss.teil[1] < 0) x.boss.teil[1] = setze(x, Art::Teil, x.ge[x.boss.teil[0]].pos + V2{3, 0});  // zur zweiten Hälfte gehört sein Zwilling
            for (int i = 0; i < 300; i++) x.tick({});
            x.boss.leben = 1;
            bool kugel = false;
            for (int i = 0; i < 60 * 90 && !x.gewonnen; i++) {
                E4 e{};
                for (int k = 0; k < 3; k++) e[k] = computerspieler(x, k, 1);
                x.tick(e);
                kugel |= x.kampf < 0 && x.kugel.lebt;
            }
            PRUEFE(!kugel);
            PRUEFE(x.kampf < 0);
            PRUEFE(x.gewonnen || kp + 1 < int(p.kampf.size()) || x.kampfZahl > 0);
        }
    }
    puts("Zeitlupe: Gegner schleichen, die Helden laufen wie immer. Danach ist alles wie vorher");
    {
        auto p = plan("2-1");
        float weg[2] = {}, held[2] = {};
        for (int lahm : {0, 1}) {
            auto x = platz(p, 1, 0, {0, 1, -1, -1}, Stufe::Mittel, 5);
            for (int t = 0; t < 150; t++) x.tick({});
            for (auto& s : x.sp) s.leben = s.maxLeben;
            if (lahm) gib(x, 0, Kr::Zeit, 540);
            const float von = x.sp[0].pos.x;
            for (int t = 0; t < 60; t++) {
                std::vector<V2> vor;
                for (auto& g : x.ge) vor.push_back(g.pos);
                E4 e{};
                e[0].weg = {t < 30 ? 1.f : -1.f, 0};
                x.tick(e);
                for (size_t g = 0; g < vor.size() && g < x.ge.size(); g++)
                    if (const float l = laenge(x.ge[g].pos - vor[g]); x.ge[g].lebt && l < 1)
                        weg[lahm] += l;  // kein neuer
                held[lahm] = std::max(held[lahm], std::fabs(x.sp[0].pos.x - von));
            }
            if (lahm) {
                for (int t = 0; t < 560; t++) {
                    for (auto& s : x.sp) s.leben = s.maxLeben;
                    x.tick({});
                }
                PRUEFE(x.sp[0].kraft != Kr::Zeit);
            }
        }
        printf("  Gegner %.1f m, in Zeitlupe %.1f m. Held %.1f und %.1f m\n", weg[0], weg[1], held[0], held[1]);
        PRUEFE(weg[0] > 2 && weg[1] < weg[0] * .45f && held[1] > held[0] * .8f);
    }
    printf("Kraft: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
