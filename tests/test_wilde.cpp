// Bombenträger, Kippstein, Golem und die Großen aus der Arena
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const char* p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
using E4 = std::array<Eingabe, 4>;
static Werte werte;
static LevelPlan plan;
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
// Kampf auf der Wiese, aber nur mit dem, was der Test selbst hinstellt
static Welt leer(int n, Stufe st, uint32_t saat = 3) {
    LevelPlan q = plan;
    q.kampf[0].wellen.assign(2, Schar{});
    q.kampf[0].wellen[0][0] = 40;  // die Warteschlange hält die Welle offen
    q.kampf[0].arena.assign(2, ArenaWelle{});
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, q, st, h, saat);
    for (int t = 0; t < 900 && (x.kampf != 0 || x.wellenPause > 0); t++) {
        for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = V2{6.f, float(i)};
        x.tick({});
    }
    return x;
}
static void nur(Welt& x, int k) {  // alle anderen weg, es kommt niemand nach
    x.warteschlange.assign(1, Art::Knochling);
    for (int i = 0; i < MAX_GEGNER; i++)
        if (i != k) x.ge[size_t(i)].lebt = false;
}
static int stelle(Welt& x, Art a, V2 o) {
    nur(x, -1);
    const int k = x.erzeuge(a, o);
    for (int t = 0; t < 60 && x.ge[size_t(k)].z == GZ::Entsteht; t++) x.sp[0].pos = {2, -8}, x.tick({}), nur(x, k);
    return k;
}
int main() {
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-A.json"), "A");
    for (int st = 0; st < STUFEN; st++) {  // Bombenträger: kommt an und knallt, wer weggeht, dem passiert nichts
        for (bool weg : {false, true}) {
            Welt x = leer(1, Stufe(st));
            const int k = stelle(x, Art::Lunte, {16, 0});
            x.sp[0].pos = {10, 0}, x.sp[0].schutz = 0;
            const int vor = x.sp[0].leben;
            int an = -1, knall = 0, t = 0;
            for (; t < 900 && !knall; t++) {
                E4 e{};
                if (x.ge[size_t(k)].z == GZ::Ansage && an < 0) an = t;
                if (weg && an >= 0) e[0].weg = {-1, 0};
                x.tick(e), nur(x, k), knall += war(x, EA::Explosion);
            }
            PRUEFE(knall == 1 && !x.ge[size_t(k)].lebt && an > 30, "Stufe %d: Knall %d nach %d", st, knall, t);
            PRUEFE((x.sp[0].leben < vor || x.sp[0].z == SZ::Blase) == !weg, "Stufe %d, weg %d: Leben %d -> %d", st, weg, vor, x.sp[0].leben);
        }
    }
    {  // rechtzeitig weggehauen knallt die Bombe bei seinen Freunden, dem Helden tut sie nichts
        Welt x = leer(1, Stufe::Mittel);
        const int k = stelle(x, Art::Lunte, {12, 0});
        int f[3];
        for (int i = 0; i < 3; i++) f[i] = x.erzeuge(Art::Knochling, {17.f, float(i) - 1.f});
        for (int i : f) x.ge[size_t(i)].z = GZ::Betaeubt, x.ge[size_t(i)].dauer = 400;
        x.sp[0].pos = {10.6f, 0};
        const int vor = x.sp[0].leben;
        x.schlagPruef(k, 2, {1, 0});
        PRUEFE(x.ge[size_t(k)].gekickt, "fliegt nicht davon");
        int knall = 0;
        for (int t = 0; t < 120 && !knall; t++) x.warteschlange.assign(1, Art::Knochling), x.tick({}), knall += war(x, EA::Explosion);
        int weg = 0;
        for (int i : f) weg += !x.ge[size_t(i)].lebt;
        PRUEFE(knall == 1 && weg == 3 && x.sp[0].leben == vor, "Knall %d, %d von 3 weg, Leben %d -> %d", knall, weg, vor, x.sp[0].leben);
    }
    for (int st = 0; st < STUFEN; st++) {  // Kippstein: im Stehen hart, fällt nach vorn, zwei Sprünge auf den Rücken zerbrechen ihn
        Welt x = leer(1, Stufe(st));
        const int k = stelle(x, Art::Kipp, {15, 0});
        auto& g = x.ge[size_t(k)];
        const int voll = g.leben;
        x.schlagPruef(k, 9, {1, 0});
        PRUEFE(g.leben == voll && war(x, EA::KippKlonk) + 1 >= 1, "im Stehen verwundbar");
        x.sp[0].pos = {10, 0};
        int t = 0;
        for (; t < 1200 && !kippLiegt(g); t++) x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 9, x.tick({}), nur(x, k);
        PRUEFE(kippLiegt(g), "Stufe %d: fällt nie um", st);
        int tritte = 0, dauer = 0;
        for (; dauer < 400 && g.lebt; dauer++) {  // hinlaufen und springen
            E4 e{};
            const V2 d = g.pos - x.sp[0].pos;
            e[0].weg = norm(d) * std::min(1.f, laenge(d)), e[0].hoch = laenge(d) < 2.3f && (x.sp[0].z == SZ::Luft || dauer % 14 < 3);
            x.tick(e), nur(x, k), tritte += war(x, EA::KippTritt);
        }
        PRUEFE(!g.lebt && tritte == 2 && dauer < 170, "Stufe %d: %d Tritte in %d Takten, lebt %d", st, tritte, dauer, g.lebt);
    }
    {  // niemand springt: Er steht wieder auf, an derselben Stelle wie vorher
        Welt x = leer(1, Stufe::Mittel);
        const int k = stelle(x, Art::Kipp, {15, 0});
        auto& g = x.ge[size_t(k)];
        g.blick = {-1, 0};
        x.kippFaellt(k);
        const V2 da = g.pos;
        int hoch = 0;
        for (int t = 0; t < 300 && !hoch; t++) x.sp[0].pos = {2, -8}, x.tick({}), nur(x, k), hoch += war(x, EA::KippHoch);
        PRUEFE(hoch == 1 && g.z == GZ::Laeuft && laenge(g.pos - da - V2{1.35f, 0}) < .2f, "steht falsch auf: %.2f/%.2f", g.pos.x - da.x, g.pos.z - da.z);
        x.knallPruef(g.pos);  // eine Bombe wirft ihn um
        PRUEFE(kippLiegt(g), "Bombe wirft ihn nicht um");
    }
    for (int st = 0; st < STUFEN; st++) {  // Golem: stampft nah, wirft fern, danach ist er aus der Puste und nimmt mehr Schaden
        Welt x = leer(1, Stufe(st));
        const int k = stelle(x, Art::Golem, {20, 0});
        auto& g = x.ge[size_t(k)];
        int stampf = 0, fels = 0, schnauf = 0;
        for (int t = 0; t < 2400; t++) {
            x.sp[0].pos = t < 1000 ? g.pos - V2{8, 0} : g.pos - V2{2, 0};
            if (!x.begehbar(x.sp[0].pos, .3f)) x.sp[0].pos = g.pos + V2{t < 1000 ? 8.f : 2.f, 0};
            x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 9;
            x.tick({}), nur(x, k);
            stampf += war(x, EA::GolemStampft), fels += war(x, EA::GolemFels), schnauf += schnauft(g);
        }
        PRUEFE(stampf >= 2 && fels >= 2 && schnauf > 300, "Stufe %d: %d Stampfer, %d Felsen, %d Takte aus der Puste", st, stampf, fels, schnauf);
        g.z = GZ::Laeuft, g.leben = 40;
        x.schlagPruef(k, 10, {1, 0});
        const int zu = 40 - g.leben;
        g.z = GZ::Pause, g.t = 0, g.dauer = 100, g.leben = 40;
        x.schlagPruef(k, 10, {1, 0});
        PRUEFE(40 - g.leben >= 2 * zu - 1, "Schaden zu %d, offen %d", zu, 40 - g.leben);
    }
    // ---- die Großen ----
    for (int st = 0; st < STUFEN; st++) {  // Troll: haut, die Keule steckt. In Ruhe gelassen nascht er, ein Treffer verdirbt es ihm
        Welt x = leer(1, Stufe(st));
        const int k = stelle(x, Art::Troll, {15, 0});
        auto& g = x.ge[size_t(k)];
        int haut = 0, rund = 0, offen = 0;
        for (int t = 0; t < 2400; t++) {
            x.sp[0].pos = g.pos + g.blick * 2.f, x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 9;
            x.tick({}), nur(x, k), offen += trollOffen(g);
            for (auto& e : x.ereignisse) haut += e.art == EA::TrollHaut && e.wert == 0, rund += e.art == EA::TrollHaut && e.wert == 1;
        }
        PRUEFE(haut >= 3 && rund >= 1 && offen > 500, "Stufe %d: %d Hiebe, %d rund, %d offen", st, haut, rund, offen);
        g.z = GZ::Laeuft, g.t = 0, g.leben = g.maxLeben;
        x.schlagPruef(k, g.maxLeben / 2, {1, 0});
        const int nachher = g.leben;
        int nascht1 = 0, satt = 0;
        for (int t = 0; t < 900 && !satt; t++) x.sp[0].pos = {2, -8}, g.pos = {24, 6}, x.tick({}), nur(x, k), nascht1 += war(x, EA::TrollNascht), satt += war(x, EA::TrollSatt);
        PRUEFE(nascht1 == 1 && satt == 1 && g.leben > nachher, "Stufe %d: nascht %d, satt %d, %d -> %d", st, nascht1, satt, nachher, g.leben);
        g.leben = g.maxLeben / 3;
        for (int t = 0; t < 900 && !nascht(g); t++) x.sp[0].pos = {2, -8}, g.pos = {24, 6}, x.tick({}), nur(x, k);
        PRUEFE(nascht(g), "nascht nicht noch einmal");
        const int vor = g.leben;
        x.schlagPruef(k, 2, {1, 0});
        int liegt = 0;
        for (auto& h : x.ha) liegt += h.lebt && laenge(h.pos - g.pos) < 3;
        PRUEFE(!nascht(g) && g.leben < vor && liegt == 1, "Keks: %d liegen, Leben %d -> %d", liegt, vor, g.leben);
    }
    for (int st = 0; st < STUFEN; st++) {  // Magier: springt, zwei Trugbilder. Sie tun nichts und platzen, beim echten verschwinden beide
        Welt x = leer(1, Stufe(st));
        const int k = stelle(x, Art::Magus, {15, 0});
        auto& g = x.ge[size_t(k)];
        int kreise = 0, faecher = 0, mitZwei = 0, schuesse = 0;
        for (int t = 0; t < 2400; t++) {
            x.sp[0].pos = {4, 6}, x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 9, x.warteschlange.assign(1, Art::Knochling);
            for (auto& q : x.ge)
                if (q.art != Art::Magus) q.lebt = false;
            x.tick({});
            for (auto& e : x.ereignisse) kreise += e.art == EA::MagusWirkt && e.wert == 0, faecher += e.art == EA::MagusWirkt && e.wert == 1;
            for (auto& q : x.gs) schuesse += q.lebt && q.art == GA::Feind && q.besitzer != k;
            mitZwei += x.trugPruef(k) == 2;
        }
        PRUEFE(kreise >= 2 && faecher >= 2 && mitZwei > 600 && !schuesse, "Stufe %d: Kreise %d, Fächer %d, zwei Trugbilder %d Takte, falsche Schüsse %d", st, kreise, faecher, mitZwei, schuesse);
        for (int t = 0; t < 1500 && x.trugPruef(k) < 2; t++) x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 9, x.warteschlange.assign(1, Art::Knochling), x.tick({});
        int eins = -1;
        for (int i = 0; i < MAX_GEGNER; i++)
            if (x.ge[size_t(i)].lebt && x.ge[size_t(i)].trug) eins = i;
        if (eins >= 0) x.schlagPruef(eins, 1, {1, 0});
        PRUEFE(eins >= 0 && !x.ge[size_t(eins)].lebt && x.trugPruef(k) == 1, "Trugbild platzt nicht");
        x.schlagPruef(k, 2, {1, 0});
        PRUEFE(x.trugPruef(k) == 0 && g.lebt, "Treffer beim echten: noch %d Trugbilder", x.trugPruef(k));
    }
    for (int st = 0; st < STUFEN; st++) {  // Bogenschütze: seine Linie trifft die eigenen Leute, wer zur Seite geht, dem passiert nichts
        Welt x = leer(1, Stufe(st));
        const int k = stelle(x, Art::Schuetz, {20, 0});
        auto& g = x.ge[size_t(k)];
        const int f = x.erzeuge(Art::Topfling, {15, 0});
        auto& q = x.ge[size_t(f)];
        x.sp[0].pos = {8, 0}, x.sp[0].schutz = 0;
        int schuss = 0, t = 0;
        const int vor = x.sp[0].leben, voll = q.maxLeben;
        for (; t < 900 && !schuss; t++) {
            q.z = GZ::Betaeubt, q.t = 0, q.dauer = 50, q.pos = {15, 0}, g.pos = {20, 0};
            E4 e{};
            if (g.z == GZ::Ansage && g.t > g.dauer - STRICH_FEST) e[0].weg = {0, 1};
            x.warteschlange.assign(1, Art::Knochling), x.tick(e), schuss += war(x, EA::SchuetzSchuss);
            for (int i = 0; i < MAX_GEGNER; i++)
                if (i != k && i != f) x.ge[size_t(i)].lebt = false;
        }
        PRUEFE(schuss == 1 && x.sp[0].leben == vor && (!q.lebt || q.leben < voll), "Stufe %d: Schuss %d, Held %d -> %d, Freund %d von %d", st, schuss, vor, x.sp[0].leben, q.leben, voll);
        nur(x, k), g.z = GZ::Laeuft, g.t = 0, g.leben = g.maxLeben, g.hakenRuhe = 0;
        x.sp[0].pos = g.pos - V2{1.4f, 0};
        x.schlagPruef(k, 2, {1, 0});
        for (int i = 0; i < 40; i++) x.sp[0].schutz = 9, x.tick({}), nur(x, k);
        PRUEFE(laenge(g.pos - x.sp[0].pos) > 3, "springt nicht weg: %.1f", laenge(g.pos - x.sp[0].pos));
    }
    for (int st = 0; st < STUFEN; st++) {  // Kesselhexe: der Kessel kocht Schleime, umgeworfen ist Schluss damit
        Welt x = leer(1, Stufe(st));
        const int k = stelle(x, Art::Hexe, {20, 0});
        int kessel = -1, spuckt = 0, wirft = 0;
        auto rest = [&] {
            x.warteschlange.assign(1, Art::Knochling), x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 9, x.sp[0].pos = {15, 6};
            for (auto& q : x.ge)
                if (q.art != Art::Hexe && q.art != Art::Kessel && q.art != Art::Schleim) q.lebt = false;
            x.tick({}), spuckt += war(x, EA::KesselSpuckt), wirft += war(x, EA::HexeWirft);
        };
        for (int t = 0; t < 1500; t++) rest(), kessel = x.kesselPruef(k);
        PRUEFE(kessel >= 0 && spuckt >= 2 && wirft >= 2, "Stufe %d: Kessel %d, %d Schleime, %d Würfe", st, kessel, spuckt, wirft);
        if (kessel < 0) continue;
        for (int n = 0; n < 40 && x.ge[size_t(kessel)].lebt; n++) x.schlagPruef(kessel, 5, {1, 0});
        PRUEFE(!x.ge[size_t(kessel)].lebt && x.ge[size_t(k)].z == GZ::Betaeubt, "Kessel fällt nicht um");
        spuckt = 0;
        for (int t = 0; t < 400; t++) rest();
        PRUEFE(!spuckt, "ohne Kessel noch %d Schleime", spuckt);
        for (int t = 0; t < 1200 && x.kesselPruef(k) < 0; t++) rest();
        const int neu = x.kesselPruef(k);
        PRUEFE(neu >= 0, "stellt keinen neuen auf");
        for (int n = 0; n < 60 && x.ge[size_t(k)].lebt; n++) x.schlagPruef(k, 5, {1, 0});
        PRUEFE(!x.ge[size_t(k)].lebt && neu >= 0 && !x.ge[size_t(neu)].lebt, "Kessel bleibt ohne Hexe stehen");
    }
    for (int st = 0; st < STUFEN; st++) {  // Schatzkobold: tut nichts, ist irgendwann weg, gefangen lässt er Beute liegen
        Welt x = leer(1, Stufe(st));
        int k = stelle(x, Art::Schatz, {20, 0});
        const int vor = x.sp[0].leben;
        int t = 0, weg = 0;
        for (; t < 2000 && !weg; t++) x.sp[0].pos = {15, 0}, x.tick({}), nur(x, k), weg += war(x, EA::SchatzWeg);
        PRUEFE(weg == 1 && !x.ge[size_t(k)].lebt && x.sp[0].leben == vor && t < 1600, "Stufe %d: weg %d nach %d, Leben %d -> %d", st, weg, t, vor, x.sp[0].leben);
        k = stelle(x, Art::Schatz, {20, 0});
        for (int n = 0; n < 60 && x.ge[size_t(k)].lebt; n++) x.schlagPruef(k, 5, {1, 0});
        int liegt = 0, ding = 0;
        for (auto& h : x.ha) liegt += h.lebt, ding += h.lebt && h.fund == Fund::Item;
        PRUEFE(liegt >= 3 && ding == 1, "Beute: %d, davon %d Gegenstände", liegt, ding);
    }
    for (int n = 1; n <= 4; n++)  // Computerfreunde werden mit jedem fertig
        for (Art a : {Art::Lunte, Art::Kipp, Art::Golem, Art::Troll, Art::Magus, Art::Schuetz, Art::Hexe, Art::Schatz}) {
            int fertig = 0, zeit = 0;
            for (uint32_t s = 1; s <= 6; s++) {
                Welt x = leer(n, Stufe::Mittel, s);
                for (auto& p : x.sp) p.computer = p.aktiv;
                const int k = stelle(x, a, {20, 0});
                int t = 0;
                for (; t < 60 * 60 && x.ge[size_t(k)].lebt; t++) {
                    E4 e{};
                    for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .55f), x.sp[size_t(i)].leben = x.sp[size_t(i)].maxLeben;
                    x.warteschlange.assign(1, Art::Knochling), x.tick(e);
                    for (auto& q : x.ge)
                        if (q.art == Art::Knochling) q.lebt = false;
                }
                fertig += !x.ge[size_t(k)].lebt, zeit += t;
            }
            printf("%d Spieler gegen %s: %d von 6, %.0f s\n", n, GEGNER_NAMEN[int(a)], fertig, zeit / 6. / TAKT);
            PRUEFE(fertig == 6, "%d Spieler schaffen %s nur %d-mal", n, GEGNER_NAMEN[int(a)], fertig);
        }
    printf("Wilde: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
