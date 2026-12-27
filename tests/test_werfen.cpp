// Zielring und Anvisieren: Der Wurf landet, wo der Ring liegt, und sucht sich nichts mehr selbst. Regeln: docs/WERFEN.md
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static int geprueft = 0, fehler = 0;
#define PRUEFE(b, ...)                                                                                   \
    do {                                                                                                 \
        geprueft++;                                                                                      \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts("");       \
    } while (0)
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    return {std::istreambuf_iterator<char>(f), {}};
}
static Werte werte;
static LevelPlan lade(const std::string& n) { return LevelPlan::lade(lies("data/level-" + n + ".json"), n); }
static int krug = -1;
// Held 0 hat schon etwas in der Hand und viel Platz vor sich
static Welt traegt(int held, BR art = BR::Krug, Stufe st = Stufe::Mittel) {
    Welt x;
    x.starteLevel(werte, lade("1-1"), st, {held, -1, -1, -1}, 3);
    for (auto& g : x.ge) g.lebt = false;
    for (auto& d : x.dinge)
        if (d.art == DA::Bruch || d.art == DA::Haufen) d.fertig = true, d.wer = -1;
    krug = int(x.dinge.size());
    Ding d;
    d.art = DA::Bruch, d.nr = int(art), d.fund = Fund::Nichts;
    x.sp[0].pos = x.sp[0].pos + V2{1.5f, 0}, x.sp[0].blick = {1, 0};
    d.pos = x.sp[0].pos + V2{1.1f, 0};
    x.dinge.push_back(d);
    for (int t = 0; t < 30; t++) {
        E4 e{};
        e[0].hilf = t < 3;
        x.tick(e);
    }
    PRUEFE(x.sp[0].last == krug, "Held %d hebt nichts auf", held);
    x.sp[0].blick = {1, 0};
    return x;
}
static int gegner(Welt& x, V2 p, Art art = Art::Knochling) {
    const int g = x.erzeuge(art, p);
    x.ge[g].z = GZ::Pause, x.ge[g].dauer = 9999, x.ge[g].t = 0, x.ge[g].leben = x.ge[g].maxLeben = 60;
    return g;
}
static bool war(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& q) { return q.art == a; });
}
enum { STICK, KREUZ, RECHTS };
// Hält A, schiebt den Ring bis zum Ort, lässt los und wartet auf den Aufschlag. So weit lag er daneben
static float wirf(Welt& x, V2 wohin, int womit = STICK) {
    static const V2 K[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    int ruhig = 0;
    for (int t = 0; t < 200 && ruhig < 3; t++) {
        E4 e{};
        e[0].angriff = true;
        if (x.ringAn(0)) {
            const V2 d = wohin - x.sp[0].ziel;
            if (laenge(d) < .12f) ruhig++;
            else if (womit == KREUZ) {
                float best = 0;
                for (int k = 0; k < 4; k++)
                    if (const float q = punkt(d, K[k]); q > best) best = q, e[0].kreuz = k;
            } else
                (womit == STICK ? e[0].weg : e[0].ziel) = norm(d) * std::clamp(laenge(d) * 1.5f, .25f, 1.f);
        }
        x.tick(e);
    }
    for (int t = 0; t < 90; t++) {
        x.tick(E4{});
        for (auto& q : x.ereignisse)
            if (q.art == EA::LastKracht) return laenge(q.pos - wohin);
    }
    return 99;
}
static void druecke(Welt& x, int takte, auto f, int danach = 60) {
    for (int t = 0; t < takte + danach; t++) {
        E4 e{};
        if (t < takte) f(e[0]);
        x.tick(e);
    }
}
static Welt mitBoss(BA wen, const char* level, int n = 2, Stufe st = Stufe::Mittel) {
    LevelPlan q = lade(level);
    if (level[0] == 'A') {
        q.kampf[0].wellen.assign(1, Schar{});
        ArenaWelle a;
        a.boss = wen;
        q.kampf[0].arena.assign(1, a);
    }
    Welt x;
    x.starteLevel(werte, q, st, {0, n > 1 ? 2 : -1, -1, -1}, 5);
    for (int t = 0; t < 900 && x.kampf != 0; t++) {
        for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = V2{q.kampf[0].f.a.x + 3.f, -1.5f + float(i)};
        x.tick({});
    }
    for (int t = 0; t < 300 && x.boss.z != BZ::Laeuft; t++) x.tick({});
    PRUEFE(x.boss.art == wen && x.boss.z == BZ::Laeuft, "Boss ist nicht da");
    return x;
}
int main() {
    werte = Werte::lade(lies("data/werte.json"));
    puts("Wohin der Ring zeigt, dorthin fliegt es: jeder Held, nah, mittel, ganz weit, mit Stick, Steuerkreuz und rechtem Stick");
    for (int held = 0; held < HELDEN; held++)
        for (int womit : {STICK, KREUZ, RECHTS}) {
            float schlimm = 0;
            for (V2 d : {V2{1.6f, .4f}, V2{4.4f, -1.2f}, V2{6.8f, .8f}, V2{-1.5f, 1.f}}) {
                auto x = traegt(held);
                const V2 wo = x.sp[0].pos;
                const float l = wirf(x, wo + d, womit);
                schlimm = std::max(schlimm, l);
                PRUEFE(l < .3f, "Held %d, Ziel %.1f %.1f: %.2f m daneben", held, d.x, d.z, l);
                PRUEFE(laenge(x.sp[0].pos - wo) < .2f, "Held %d läuft beim Zielen %.2f m", held, laenge(x.sp[0].pos - wo));
            }
            printf("  Held %d, %s: höchstens %.2f m daneben\n", held, womit == STICK ? "Stick" : womit == KREUZ ? "Steuerkreuz" : "rechter Stick", schlimm);
        }
    puts("Eine größte Weite gibt es, für Schweres ist sie kleiner");
    for (BR art : {BR::Krug, BR::Kiste, BR::Fass}) {
        auto x = traegt(0, art);
        const V2 wo = x.sp[0].pos;
        const float l = 12 - wirf(x, wo + V2{12, 0});
        printf("  %d: %.2f m\n", int(art), l);
        PRUEFE(std::fabs(l - (art == BR::Krug ? 7 : art == BR::Kiste ? 6.5f : 5.6f)) < .15f, "Art %d fliegt %.2f m", int(art), l);
    }
    puts("Ohne Zielen trifft niemand jemanden, der schräg vorn steht (früher flog es von selbst hin)");
    for (int held = 0; held < HELDEN; held++)
        for (bool lang : {false, true})
            for (float seite : {-1.f, 1.f}) {
                auto x = traegt(held);
                const int g = gegner(x, x.sp[0].pos + V2{3.9f, 2.9f * seite});
                druecke(x, lang ? 40 : 4, [](auto& e) { e.angriff = true; });
                PRUEFE(x.sp[0].last < 0 && x.ge[g].leben == 60, "Held %d %s trifft von selbst", held, lang ? "gehalten" : "getippt");
            }
    puts("Kurz getippt fällt es ein Stück vor die Füße, auch im Laufen");
    {
        auto x = traegt(0);
        V2 wo{}, los{};
        for (int t = 0; t < 70; t++) {
            E4 e{};
            e[0].weg = t < 20 ? V2{1, 0} : V2{}, e[0].angriff = t > 8 && t < 14;
            x.tick(e);
            for (auto& q : x.ereignisse) {
                if (q.art == EA::Geworfen) los = q.pos;
                if (q.art == EA::LastKracht) wo = q.pos;
            }
        }
        PRUEFE(std::fabs(laenge(wo - los) - WURF_KURZ) < .3f, "fliegt %.2f m", laenge(wo - los));
    }
    puts("Anvisiert: trifft, wer steht. Wer schnell quer läuft, kommt davon. Mit L und quer mit SL");
    for (int held = 0; held < HELDEN; held++)
        for (bool quer : {false, true})
            for (bool rennt : {false, true})
                for (int halt : {4, 40}) {
                    auto x = traegt(held);
                    const int g = gegner(x, x.sp[0].pos + V2{5.2f, rennt ? -3.2f : 1.5f});
                    for (int t = 0; t < 40 && x.sp[0].anvisiert < 0; t++) {
                        E4 e{};
                        e[0].fix = t < 3, e[0].naechster = quer && t < 3;
                        x.tick(e);
                    }
                    for (int t = 0; t < 10; t++) x.tick(E4{});
                    PRUEFE(x.sp[0].anvisiert == g, "Held %d %s: visiert nicht an", held, quer ? "quer" : "groß");
                    float ring = 9;
                    for (int t = 0; t < halt + 60; t++) {
                        E4 e{};
                        e[0].angriff = t < halt, e[0].weg = t < halt && halt > 20 ? V2{-1, 0} : V2{};  // der Stick zieht den Ring nicht vom Ziel
                        x.ge[g].schub = {};
                        if (rennt) x.ge[g].pos = x.ge[g].pos + V2{0, 6 * DT};
                        x.tick(e);
                        if (t == halt - 1 && halt > 20) ring = laenge(x.sp[0].ziel - x.ge[g].pos);
                    }
                    PRUEFE(halt < 20 || ring < .3f, "Ring liegt %.2f m neben dem Ziel", ring);
                    PRUEFE((x.ge[g].leben < 60) == !rennt, "Held %d %s %s, %d Takte gehalten: Leben %d", held, quer ? "quer" : "groß", rennt ? "rennt" : "steht", halt, x.ge[g].leben);
                }
    puts("Zu weit weg: Der Ring bleibt an der größten Weite stehen und zeigt aufs Ziel");
    {
        auto x = traegt(0);
        const int g = gegner(x, x.sp[0].pos + V2{10.5f, 0});
        druecke(x, 3, [](auto& e) { e.fix = true; }, 5);
        druecke(x, 30, [](auto& e) { e.angriff = true; }, 0);
        const V2 d = x.lastZiel(0) - x.sp[0].pos;
        PRUEFE(x.sp[0].anvisiert == g && std::fabs(laenge(d) - 7) < .1f && std::fabs(d.z) < .1f, "Ring bei %.2f %.2f", d.x, d.z);
        druecke(x, 0, [](auto&) {});
        PRUEFE(x.ge[g].leben == 60, "trifft trotzdem");
    }
    puts("Weit geworfen geht es über den Vordersten hinweg, kurz getippt trifft es ihn");
    {
        auto x = traegt(0);
        const int g = gegner(x, x.sp[0].pos + V2{2.4f, 0});
        const float l = wirf(x, x.sp[0].pos + V2{6.4f, 0});
        PRUEFE(l < .3f && x.ge[g].leben == 60, "%.2f m daneben, Leben %d", l, x.ge[g].leben);
        auto y = traegt(0);
        const int h = gegner(y, y.sp[0].pos + V2{2.4f, 0});
        druecke(y, 4, [](auto& e) { e.angriff = true; });
        PRUEFE(y.ge[h].leben < 60, "vor der Nase verfehlt");
    }
    puts("B und R brechen ab, und er behält alles in der Hand. Quer rollt die linke Taste. Ein Treffer lässt es fallen");
    for (int held = 0; held < HELDEN; held++)
        for (int wie = 0; wie < 3; wie++) {
            auto x = traegt(held);
            const V2 wo = x.sp[0].pos;
            bool weg = false, warf = false;
            for (int t = 0; t < 70; t++) {
                E4 e{};
                e[0].angriff = t < 45;  // hält A dabei weiter fest
                if (t >= 20 && t < 24) (wie == 0 ? e[0].hoch : wie == 1 ? e[0].renn : e[0].sprung) = true, e[0].weg = {0, 1};
                x.tick(e);
                weg |= wie == 0 ? x.sp[0].z == SZ::Luft : laenge(x.sp[0].pos - wo) > 1.5f;
                warf |= war(x, EA::Geworfen) || war(x, EA::Abgestellt);
            }
            PRUEFE(weg && !warf && x.sp[0].last == krug, "Held %d, Art %d: weicht %d, wirft %d, trägt %d", held, wie, weg, warf, x.sp[0].last);
            PRUEFE(wirf(x, x.sp[0].pos + V2{3, 0}) < .3f, "Held %d kann danach nicht mehr zielen", held);
        }
    {
        auto x = traegt(0);
        druecke(x, 20, [](auto& e) { e.angriff = true; }, 0);
        PRUEFE(x.sp[0].zielt > 9, "zielt gar nicht");
        x.sp[0].z = SZ::Getroffen, x.sp[0].t = 0;
        E4 e{};
        e[0].angriff = true;
        x.tick(e);
        PRUEFE(x.sp[0].last < 0 && x.sp[0].zielt == 0 && !war(x, EA::Geworfen), "lässt vor Schreck nicht los");
    }
    puts("Auf Leicht rutscht es höchstens 0,6 m zum Ziel, sonst gar nicht");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer}) {
        auto x = traegt(0, BR::Krug, st);
        const V2 wo = x.sp[0].pos + V2{4.5f, 0};
        gegner(x, wo + V2{0, 1.4f});
        const float l = wirf(x, wo);
        PRUEFE(st == Stufe::Leicht ? l > .45f && l < .75f : l < .15f, "Stufe %d: %.2f m gezogen", int(st), l);
    }
    puts("Finns Bombe und die Stinkbombe zielen genauso");
    {
        auto x = traegt(2);
        x.sp[0].last = -1, x.taschen = true, x.sp[0].item = int(It::Stinkbombe);
        for (int n : {int(It::Stinkbombe), int(It::Herztrank)}) x.sp[0].tasche[n] = 1;
        const int g = gegner(x, x.sp[0].pos + V2{4.2f, 2.6f});
        druecke(x, 20, [](auto& e) { e.abwehr = true; }, 0);
        PRUEFE(x.sp[0].z == SZ::Wurf && laenge(x.wurfZiel(0) - (x.sp[0].pos + V2{4, 0})) < .1f, "Finns Ring springt von selbst");
        druecke(x, 25, [](auto& e) { e.abwehr = true, e.kreuz = 2; }, 0);
        PRUEFE(x.wurfZiel(0).z > x.sp[0].pos.z + 2, "Steuerkreuz schiebt nicht");
        druecke(x, 10, [](auto& e) { e.abwehr = true, e.kreuz = 1; }, 0);
        PRUEFE(x.sp[0].item == int(It::Stinkbombe), "Steuerkreuz wechselt beim Zielen das Item");
        E4 e{};
        e[0].abwehr = e[0].hoch = true;
        x.tick(e);
        PRUEFE(x.sp[0].z != SZ::Wurf && x.sp[0].abwehrPause == 0 && x.ge[g].leben == 60, "B bricht nicht ab");
        auto y = traegt(0);
        y.sp[0].last = -1, y.taschen = true, y.sp[0].tasche[int(It::Stinkbombe)] = 2, y.sp[0].item = int(It::Stinkbombe);
        const int h = gegner(y, y.sp[0].pos + V2{3.5f, 3});
        V2 nach{};
        for (int t = 0; t < 90; t++) {
            E4 q{};
            q[0].item = t < 50, q[0].weg = t > 12 && t < 40 ? V2{.3f, 1} : V2{};
            y.tick(q);
            y.ge[h].pos = y.sp[0].pos + V2{3.5f, 3};
            for (auto& f : y.wu)
                if (f.lebt) nach = f.nach;
        }
        PRUEFE(nach.z > y.sp[0].pos.z + 2.5f && y.sp[0].tasche[int(It::Stinkbombe)] == 1, "Stinkbombe bei %.1f, übrig %d", nach.z - y.sp[0].pos.z, y.sp[0].tasche[int(It::Stinkbombe)]);
    }
    puts("L nimmt den wunden Punkt zuerst, dann reihum die Gegner und wieder den Punkt. Geht er zu, bleibt der Boss");
    for (bool quer : {false, true}) {
        auto x = mitBoss(BA::Klunkerkoenig, "A");
        const int b = x.boss.teil[0];
        // Rassel und Zahn gibt es hier nicht, dafür steckt die Torte: Sein Gesicht zählt als Punkt, solange er glänzt
        x.meister.panzer = true, x.meister.seit = 0;
        x.sp[0].pos = x.ge[size_t(b)].pos + V2{-6, 0};
        const int n = gegner(x, x.sp[0].pos + V2{-1.4f, 1}), m = gegner(x, x.sp[0].pos + V2{0, -3});
        auto tipp = [&] {
            for (int t = 0; t < 6; t++) {
                E4 e{};
                e[0].fix = t < 2, e[0].naechster = quer && t < 2;
                for (auto& p : x.sp) p.leben = p.maxLeben, p.schutz = 9;
                x.meister.panzer = true;
                x.boss.t = 0;
                x.tick(e);
            }
        };
        tipp();
        PRUEFE(x.sp[0].wunder() && x.sp[0].anvisiert == b, "erster Druck nimmt %d statt den Punkt am Boss %d", x.sp[0].anvisiert, b);
        tipp();
        const int eins = x.sp[0].anvisiert;
        tipp();
        const int zwei = x.sp[0].anvisiert;
        PRUEFE(!x.sp[0].wund && eins != zwei && std::min(eins, zwei) == std::min(n, m) && std::max(eins, zwei) == std::max(n, m), "reihum: %d %d statt %d %d", eins, zwei, n, m);
        tipp();
        PRUEFE(x.sp[0].wunder(), "danach nicht wieder der Punkt");
        x.meister.panzer = false, x.meister.ruhe = 999, x.boss.z = BZ::Laeuft;
        x.tick(E4{});
        PRUEFE(!x.sp[0].wund && x.sp[0].anvisiert == b, "zu, aber das Ziel ist %d", x.sp[0].anvisiert);
    }
    puts("Ein wunder Punkt ohne eigenen Körper: Rasselinas Rassel im Boden, einmal am Tier vorbei");
    {
        const LevelPlan q = lade("7-5");
        Welt x;
        x.starteLevel(werte, q, Stufe::Mittel, {0, 2, -1, -1}, 5);
        const auto& f = q.kampf.back().f;
        x.kampfZahl = int(q.kampf.size()) - 1, x.wegNr = int(q.weg.size()) - 1;
        for (auto& z : x.zwei) z.offen = true;
        for (int t = 0; t < 20 * TAKT && !(x.boss.art == BA::Rasselina && x.boss.z == BZ::Laeuft); t++) {
            for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = f.mitte() + V2{-3, float(i)};
            x.tick(E4{});
        }
        PRUEFE(x.boss.art == BA::Rasselina && x.boss.z == BZ::Laeuft, "Rasselina ist nicht da");
        const int b = x.boss.teil[0];
        x.sp[0].pos = f.mitte() + V2{-3, 2}, x.ge[size_t(b)].pos = f.mitte() + V2{4, -2};
        x.rassel.ort = x.sp[0].pos + V2{2, 3}, x.rassel.steckt = x.rassel.lang = 500;
        E4 e{};
        e[0].fix = true;
        x.tick(e);
        PRUEFE(x.sp[0].wunder() && laenge(x.sp[0].wundOrt - x.rassel.ort) < .1f, "nimmt nicht die Rassel");
        PRUEFE(punkt(x.sp[0].blick, norm(x.rassel.ort - x.sp[0].pos)) > .99f, "schaut nicht hin");
        x.rassel.steckt = 0;
        x.tick(E4{});
        PRUEFE(!x.sp[0].wund && x.sp[0].anvisiert == b, "springt nicht auf Rasselina");
    }
    puts("Torte beim Klunkerkönig: von Hand gezielt und anvisiert, sonst daneben");
    for (int wie = 0; wie < 3; wie++) {  // 0 nur getippt, schräg am König vorbei, 1 anvisiert, 2 Stick
        auto x = mitBoss(BA::Klunkerkoenig, "A");
        auto& t0 = x.meister.torte[0];
        auto& g = x.ge[size_t(x.boss.teil[0])];
        x.meister.panzer = true, x.meister.seit = 0;
        x.sp[0].pos = g.pos + V2{-5, 0}, x.sp[0].blick = norm(V2{1, .75f});
        t0.z = 3, t0.wer = 0;
        bool platsch = false, traf = false;
        for (int t = 0; t < 140 && !platsch; t++) {
            E4 e{};
            if (wie == 1) e[0].fix = t < 2;
            e[0].angriff = wie ? t > 4 && t < 60 : t > 4 && t < 9;
            if (wie == 2 && x.ringAn(0))
                if (const V2 d = g.pos - x.sp[0].ziel; laenge(d) > .3f) e[0].weg = norm(d);
            for (auto& p : x.sp) p.leben = p.maxLeben, p.schutz = 9;
            x.boss.z = BZ::Laeuft, x.boss.t = 0, x.boss.dauer = 999, g.pos = g.von = x.sp[0].pos + V2{5, 0};
            x.tick(e);
            for (auto& q : x.ereignisse)
                if (q.art == EA::KlPlatsch) platsch = true, traf = q.nach.x > 0;
        }
        PRUEFE(platsch && traf == (wie > 0), "Torte Art %d: Platsch %d, traf %d", wie, platsch, traf);
    }
    puts("Computerfreunde zielen selbst: starke fast immer, schwache oft, beide nicht unfehlbar");
    for (float k : {.25f, .55f, .9f}) {
        int traf = 0;
        float weit = 0;
        const int N = 60;
        for (int n = 0; n < N; n++) {
            auto x = traegt(n % HELDEN);
            x.sp[0].computer = true;
            const V2 soll = x.sp[0].pos + V2{4 + float(n % 5) * .5f, float(n % 7) * .5f - 1.5f};
            const int g = gegner(x, soll);
            for (int t = 0; t < n * 7; t++) x.takt++;
            for (int t = 0; t < 160 && x.sp[0].last >= 0; t++) {
                E4 e{};
                x.ringComputer(0, k, x.ge[g].pos, e[0]);
                x.tick(e);
            }
            PRUEFE(x.sp[0].last < 0, "Können %.2f wirft nie", k);
            for (auto& f : x.lf)
                if (f.lebt) weit += laenge(f.nach - soll) / N;
            for (int t = 0; t < 60; t++) x.tick(E4{});
            traf += x.ge[g].leben < 60;
        }
        printf("  Können %.2f: %d von %d getroffen, im Mittel %.2f m neben der Mitte\n", k, traf, N, weit);
        PRUEFE(traf >= N * (k < .4f ? .55f : .85f) && (k > .4f || traf < N) && weit > .1f, "%d Treffer, %.2f m", traf, weit);
    }
    printf("Werfen: %d Prüfungen, %d Fehler\n", geprueft, fehler);
    return fehler > 0;
}
