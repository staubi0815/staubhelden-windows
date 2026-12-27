// 7-4 „Die Pyramide": Wickelmumie, Freundeswurf, Mumienkegeln und das Gedächtnis der Sphinx.
// Aufruf: test_pyramide [Runden]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
namespace sim {
struct Pruefer {  // darf an die inneren Regeln
    static void spieler(Welt& x, int i, int schaden, V2 von, int wer) { x.schadeSpieler(i, schaden, von, wer); }
    static void gegner(Welt& x, int i, int schaden, Ha art) { x.schadeGegner(i, schaden, {1, 0}, 8, 0, art); }
    static void starr(Welt& x, int i) { x.betaeube(i, 200), x.einfrieren(i, 0); }
    static void welle(Welt& x) { x.keWelle(); }
    static void bricht(Welt& x, int d) { x.bruchTreffer(d, -1); }
};
}  // namespace sim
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
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt neu(int wo, int n, Stufe st, uint32_t saat = 5, bool freunde = false, int held = 0) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = (held + i) % HELDEN;
    x.starteLevel(werte, plan, st, h, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = freunde;
    if (wo >= 0) x.nurSpielen(wo);
    for (int t = 0; wo >= 0 && t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static void leer(Welt& x) {
    for (auto& g : x.ge) g.lebt = false;
    x.warteschlange.clear();
}
static int mumieIn(Welt& x, V2 o) {
    leer(x);
    const int k = x.erzeuge(Art::Mumie, o);
    auto& g = x.ge[size_t(k)];
    g.pos = o, g.z = GZ::Laeuft, g.t = 0, g.frist = 0;
    return k;
}
static void mumie() {
    for (int st = 0; st < STUFEN; st++) {  // Band: hält nur den, der auf der Linie steht. Drüberspringen und Freunde helfen
        Welt x = neu(0, 2, Stufe(st));
        const V2 m = x.feldMitte();
        const int k = mumieIn(x, m);
        auto& g = x.ge[size_t(k)];
        g.blick = {1, 0}, g.frist = 9999;
        x.sp[0].pos = m + V2{7, 0}, x.sp[1].pos = m + V2{7, 4};
        int t = 0;
        for (; t < 200 && !war(x, EA::MumieHolt); t++) g.frist = 9999, x.tick(NIX);
        PRUEFE(g.zahl == 1 && g.z == GZ::Ansage, "Stufe %d: wirft kein Band", st);
        const int leben = x.sp[0].leben;
        for (t = 0; t < 120 && !x.sp[0].fest; t++) x.tick(NIX);
        PRUEFE(x.sp[0].fest > 0 && x.sp[1].fest == 0 && x.sp[0].leben == leben, "Stufe %d: Band hält %d %d", st, x.sp[0].fest, x.sp[1].fest);
        PRUEFE(t >= 40, "Stufe %d: Vorwarnung nur %d Takte", st, t);
        E4 e{};
        for (t = 0; t < 180 && x.sp[0].fest > 0; t++) e[0].angriff = t % 10 < 3, x.tick(e);
        PRUEFE(t < 100, "zappelt sich nicht frei: %d", t);
    }
    for (int n : {1, 2}) {  // ziehen: dreht sich, haut die anderen um, ist danach schwindlig
        Welt x = neu(0, 3, Stufe::Mittel);
        const V2 m = x.feldMitte();
        const int k = mumieIn(x, m);
        auto& g = x.ge[size_t(k)];
        const int o = x.erzeuge(Art::Knochling, m + V2{3.2f, 0});
        x.ge[size_t(o)].z = GZ::Laeuft, x.ge[size_t(o)].leben = x.ge[size_t(o)].maxLeben = 40;
        g.blick = {1, 0};
        x.sp[2].pos = m + V2{8, .5f};
        E4 e{};
        int t = 0;
        for (; t < 200 && g.zahl != 4; t++) {
            g.frist = 0, x.ge[size_t(o)].pos = m + V2{3.2f, 0};
            for (int i = 0; i < n; i++) {
                if (!t) x.sp[size_t(i)].pos = mumieEnde(g) + V2{0, .3f * float(i)};
                e[size_t(i)].sprung = e[size_t(i)].hilf = true;
            }
            x.tick(e);
        }
        PRUEFE(g.zahl == 4 && t > 15 && t < 70, "%d ziehen: %d Takte, Zustand %d", n, t, g.zahl);
        const int vorher = x.ge[size_t(o)].leben;
        for (t = 0; t < 200 && !war(x, EA::MumieFrei); t++) x.tick(NIX);
        PRUEFE(g.zahl == 5 && g.z == GZ::Betaeubt, "%d: nicht ausgewickelt", n);
        PRUEFE(x.ge[size_t(o)].leben < vorher, "%d: der Kreisel haut niemanden um", n);
        PRUEFE(mumieHaelt(g, {-1, 0}) == 2, "schwindlig zählt nicht doppelt");
        for (t = 0; t < 400 && g.zahl == 5; t++) x.tick(NIX);
        PRUEFE(g.zahl != 5 && t > 150, "wickelt sich nicht wieder ein: %d", t);
        PRUEFE(mumieHaelt(g, g.blick * -1.f) < .5f && mumieHaelt(g, g.blick) > .4f, "Binden halten vorn nicht");
    }
    {  // Umarmung: Wer ausweicht, sieht sie stolpern
        Welt x = neu(0, 1, Stufe::Mittel);
        const V2 m = x.feldMitte();
        const int k = mumieIn(x, m);
        auto& g = x.ge[size_t(k)];
        g.blick = {1, 0};
        x.sp[0].pos = m + V2{3.5f, 0};
        int t = 0;
        for (; t < 100 && !war(x, EA::MumieArme); t++) g.frist = 9999, x.tick(NIX);
        PRUEFE(g.zahl == 2, "rennt nicht los");
        x.sp[0].pos = m + V2{3.5f, 4};
        const int leben = x.sp[0].leben;
        for (t = 0; t < 200 && !war(x, EA::MumieStolpert); t++) x.tick(NIX);
        PRUEFE(g.zahl == 3 && x.sp[0].leben == leben && laenge(g.pos - m) > 3, "stolpert nicht: %d, %.1f m", g.zahl, laenge(g.pos - m));
    }
}
static void freunde(int runden) {  // schaffen Computerfreunde drei Mumien, und ziehen sie auch?
    for (int st = 0; st < 3; st++)
        for (int n : {2, 4}) {
            int gut = 0, dreht = 0;
            float zeit = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(0, n, Stufe(st), 40u + uint32_t(r) * 7, true, r);
                leer(x);
                const V2 m = x.feldMitte();
                for (int k = 0; k < 3; k++) x.erzeuge(Art::Mumie, m + V2{5, float(k * 4 - 4)});
                int t = 0;
                bool alle = false;
                for (; t < 90 * TAKT && !alle; t++) {
                    E4 e;
                    for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .6f);
                    x.warteschlange.clear();
                    x.tick(e);
                    dreht += war(x, EA::MumieDreht);
                    alle = std::none_of(x.ge.begin(), x.ge.end(), [](auto& g) { return g.lebt && g.art == Art::Mumie; });
                }
                gut += alle, zeit += float(t) / TAKT;
            }
            printf("Mumien Stufe %d zu %d: %d von %d geschafft, %.0f s, %.1f Kreisel\n", st, n, gut, runden, zeit / float(runden), float(dreht) / float(runden));
            PRUEFE(gut >= runden * 2 / 3 && (dreht * 2 >= runden || !st),  /* auf Leicht zu viert fallen sie schon vorher um */ "Computerfreunde kommen mit Mumien nicht zurecht");
        }
}
// ---------- Freundeswurf ----------
static Welt amGraben(int k, int n, bool computer) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = i;
    x.starteLevel(werte, plan, Stufe::Mittel, h, 9);
    x.kampfZahl = 3;
    const V2 a = plan.zwei[size_t(k)].griff[0];
    if (k) x.zwei[0].offen = true, x.zwei[0].letzt = 0;
    for (int i = 0; i < n; i++) x.sp[size_t(i)].pos = a + V2{-1.4f * float(i), .3f * float(i)}, x.sp[size_t(i)].computer = computer && i;
    while (x.wegNr + 1 < int(plan.weg.size()) && plan.weg[size_t(x.wegNr)].x < a.x) x.wegNr++;
    return x;
}
static bool brueckeOffen(const Welt& x, int k) { return x.begehbar(plan.zwei[size_t(k)].ort, .3f); }
static void wurf() {
    for (int k = 0; k < 2; k++) {
        const auto& q = plan.zwei[size_t(k)];
        Welt x = amGraben(k, 2, false);
        PRUEFE(!brueckeOffen(x, k), "Brücke %d ist schon da", k);
        E4 e{};
        int t = 0, hebt = 0, fliegt = 0;
        for (; t < 60; t++) e[0].hilf = true, x.tick(e), hebt += war(x, EA::WurfHebt);
        PRUEFE(hebt == 1 && x.wurfTraegt(0) == 1 && x.wurfGetragen(1) == 0 && x.wurfHoch(1) > 1.2f && laenge(x.sp[1].pos - x.sp[0].pos) < .1f, "Graben %d: hebt nicht (%d)", k, hebt);
        for (t = 0; t < 90; t++) e[0].hilf = false, x.tick(e), fliegt += war(x, EA::WurfFliegt);
        PRUEFE(fliegt == 1 && x.wurfDrueben(k, x.sp[1].pos) && x.begehbar(x.sp[1].pos, .4f) && x.wurfHoch(1) == 0, "Graben %d: landet nicht drüben (%.1f/%.1f)", k, x.sp[1].pos.x, x.sp[1].pos.z);
        for (t = 0; t < 400 && !x.zwei[size_t(k)].offen; t++) {
            const V2 d = q.griff[1] - x.sp[1].pos;
            e[1] = {};
            if (laenge(d) > .6f) e[1].weg = norm(d);
            else e[1].hilf = true;
            x.tick(e);
        }
        PRUEFE(x.zwei[size_t(k)].offen && brueckeOffen(x, k) && t < 330, "Graben %d: Kurbel nach %d Takten", k, t);
        // Mit B springt er wieder herunter, antippen wirft auch
        Welt y = amGraben(k, 2, false);
        e = {};
        e[0].hilf = true;
        for (t = 0; t < 20; t++) y.tick(e);
        e[1].hoch = true;
        y.tick(e);
        e = {};
        for (t = 0; t < 40; t++) y.tick(e);
        PRUEFE(y.wurfGetragen(1) < 0 && !y.wurfDrueben(k, y.sp[1].pos) && y.begehbar(y.sp[1].pos, .4f), "Graben %d: B hilft nicht herunter", k);
        for (t = 0; t < 120; t++) {
            y.sp[0].pos = q.griff[0], e[0].hilf = t == 60;
            if (t < 60) y.sp[1].pos = q.griff[0] + V2{-1.2f, 0};
            y.tick(e);
        }
        PRUEFE(y.wurfDrueben(k, y.sp[1].pos), "Graben %d: Antippen wirft nicht", k);
        // Niemand macht mit: Nach einer Minute dreht ein Glühwürmchen die Kurbel
        Welt z = amGraben(k, 2, false);
        int wurm = 0;
        for (t = 0; t < 70 * TAKT && !z.zwei[size_t(k)].offen; t++) z.sp[1].pos = q.griff[0] + V2{-8, 0}, z.tick(NIX), wurm += war(z, EA::ZweiWurm);
        PRUEFE(wurm == 1 && z.zwei[size_t(k)].offen && t > 59 * TAKT, "Graben %d: Glühwürmchen %d-mal, offen nach %d s", k, wurm, t / TAKT);
        // Computerfreund: lässt sich heben, hebt selbst, und nur Computer schaffen es auch
        for (int wie = 0; wie < 4; wie++) {
            const int n = wie == 3 ? 4 : 2;
            Welt c = amGraben(k, n, true);
            if (wie == 0 || wie == 3)
                for (auto& p : c.sp) p.computer = true;
            c.sp[1].pos = q.griff[0] + V2{-6, 2};
            int warf = -1;
            for (t = 0; t < 25 * TAKT && !c.zwei[size_t(k)].offen; t++) {
                E4 f{};
                for (int i = 0; i < n; i++)
                    if (c.sp[size_t(i)].computer) f[size_t(i)] = computerspieler(c, i, .5f);
                if (wie == 1) f[0].hilf = c.wurfTraegt(0) >= 0 ? c.zwei[size_t(k)].hebt < 30 : t % 20 < 3;
                if (wie == 2 && c.wurfDrueben(k, c.sp[0].pos)) {
                    const V2 d = q.griff[1] - c.sp[0].pos;
                    if (laenge(d) > .6f) f[0].weg = norm(d);
                    else f[0].hilf = true;
                }
                c.tick(f);
                for (auto& a : c.ereignisse)
                    if (a.art == EA::WurfFliegt) warf = int(a.nach.x);
            }
            PRUEFE(c.zwei[size_t(k)].offen, "Graben %d, Fall %d: nicht offen nach %d s, geworfen hat %d", k, wie, t / TAKT, warf);
            PRUEFE((wie != 1 || warf == 0) && (wie != 2 || warf == 1), "Graben %d, Fall %d: geworfen hat %d", k, wie, warf);
        }
    }
}
// ---------- Mumienkegeln und Gedächtnis ----------
static int platzVon(SA a) {
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == a) return int(k);
    return -1;
}
static void kegeln() {
    Welt x = neu(platzVon(SA::Kegeln), 2, Stufe::Mittel);
    PRUEFE(x.keLaeuft() && x.keSteht() == 8, "Kegeln: %d Mumien", x.keSteht());
    x.sp[0].pos = x.feldMitte() + V2{-9, 0}, x.sp[1].pos = x.feldMitte() + V2{-9, 5};
    E4 e{};
    for (int t = 0; t < 30; t++) e[0].angriff = true, x.tick(e);
    int traf = 0;
    for (int t = 0; t < 200; t++) e[0].angriff = false, x.tick(e), traf += war(x, EA::KeTrifft);
    PRUEFE(traf >= 3 && x.keSteht() == 8 - traf, "ein Wurf in die Mitte trifft %d", traf);
    // Eine Dicke braucht zwei Kugeln
    x.spiel.runde = 3, Pruefer::welle(x);
    int d = 0;
    while (!x.bahn.m[size_t(d)].dick) d++;
    for (auto& m : x.bahn.m) m.da = true;
    for (size_t m = 0; m < x.bahn.m.size(); m++)
        if (int(m) != d && int(m) != (d ? 0 : 1)) x.bahn.m[m].z = KM_WEG;
    x.bahn.m[size_t(d ? 0 : 1)].pos.z = x.feldMitte().z + (x.bahn.m[size_t(d)].pos.z > x.feldMitte().z ? -6.f : 6.f);
    auto rollt = [&] {
        auto& k = x.bahn.k[0];
        k = {}, k.lebt = true, k.pos = x.bahn.m[size_t(d)].pos + V2{-4, 0}, k.v = {12, 0};
        for (int t = 0; t < 40; t++) x.tick(NIX);
    };
    rollt();
    PRUEFE(x.bahn.m[size_t(d)].z == KM_STEHT && x.bahn.m[size_t(d)].wackelt > 0, "die Dicke wackelt nicht");
    rollt();
    PRUEFE(x.bahn.m[size_t(d)].z != KM_STEHT, "die zweite Kugel wirft sie nicht um");
    // Kommt eine an, drückt sie. Zappeln hilft
    Welt y = neu(platzVon(SA::Kegeln), 2, Stufe::Schwer);
    y.spiel.runde = 3, Pruefer::welle(y);
    int t = 0, drueckt = 0;
    const int leben = y.sp[0].leben + y.sp[1].leben;
    for (; t < 60 * TAKT && !drueckt; t++) y.tick(NIX), drueckt += war(y, EA::KeDrueckt);
    PRUEFE(drueckt && t > 6 * TAKT && y.sp[0].leben + y.sp[1].leben == leben, "Mumien kommen nach %d s", t / TAKT);
    // Wer A zu früh drückt und hält, holt aus, sobald die neue Kugel da ist
    x = neu(platzVon(SA::Kegeln), 1, Stufe::Mittel), x.sp[0].pos = x.feldMitte() + V2{-9, 0};
    e = {};
    int wurf = 0;
    for (int k = 0; k < 220; k++) e[0].angriff = k < 4 || (k > 12 && k < 180), x.tick(e), wurf += war(x, EA::KeRollt);
    PRUEFE(wurf == 2, "gehaltenes A: %d Würfe", wurf);
    // Ab Mittel weckt eine Umarmung eine schon gefallene Mumie
    for (int st = 0; st < 2; st++) {
        Welt z = neu(platzVon(SA::Kegeln), 1, Stufe(st));
        z.spiel.runde = 3, Pruefer::welle(z), z.bahn.m[2].z = KM_WEG, z.bahn.t = 200;
        const int steht = z.keSteht();
        z.bahn.m[0].pos.x = z.feldMitte().x + KE_LINIE + 1;
        int auf = 0;
        for (int k = 0; k < 200; k++) z.tick(NIX), auf += war(z, EA::KeAuf);
        PRUEFE(auf == st && z.keSteht() == steht + st, "Stufe %d: %d aufgestanden, %d stehen", st, auf, z.keSteht());
    }
    // Nur angetippt kullert die Kugel ab Mittel aus, auf Leicht rollt sie durch
    for (int st = 0; st < 2; st++) {
        Welt z = neu(platzVon(SA::Kegeln), 1, Stufe(st));
        z.sp[0].pos = z.feldMitte() + V2{-9, 0};
        int trifft = 0, nein = 0;
        for (int k = 0; k < 200; k++) e = {}, e[0].angriff = k > 5 && k < 9, z.tick(e), trifft += war(z, EA::KeTrifft), nein += war(z, EA::WinkNein);
        PRUEFE(st ? !trifft && nein == 1 : trifft > 0 && !nein, "Stufe %d angetippt: %d getroffen, %d X", st, trifft, nein);
    }
}
static void sphinx() {
    Welt x = neu(platzVon(SA::Sphinx), 2, Stufe::Mittel);
    auto& s = x.sphinx;
    PRUEFE(x.sxLaeuft() && s.soll.size() == 3 && s.ist != s.soll, "Gedächtnis fängt nicht richtig an");
    for (int t = 0; t < 80; t++) x.tick(NIX);
    PRUEFE(!x.sxTafelOffen(), "Tafel ist offen, obwohl niemand auf der Platte steht");
    E4 e{};
    for (int t = 0; t < 40; t++) x.sp[0].pos = x.sxPlatte(), x.sp[1].pos = x.sxSaeule(0) + V2{0, -1.2f}, x.tick(NIX);
    PRUEFE(x.sxTafelOffen() && s.wer == 0, "Tafel geht nicht auf");
    const int vor = s.ist[0];
    e[1].hilf = true, x.sp[1].pos = x.sxSaeule(0) + V2{0, -1.2f}, x.tick(e);
    PRUEFE(s.ist[0] == (vor + 1) % SX_ZEICHEN, "Säule dreht nicht");
    int zu = 0;
    for (int t = 0; t < 400; t++) x.sp[0].pos = x.sxPlatte(), x.tick(NIX), zu += war(x, EA::SxZu);
    PRUEFE(zu >= 1, "Mirabella gähnt nie");
    s.ist = s.soll, s.ist[1] = (s.ist[1] + 1) % SX_ZEICHEN;
    e = {}, e[0].hilf = true, x.sp[0].pos = x.sxPlatte(), x.tick(e);
    PRUEFE(war(x, EA::SxFast) && s.richtig == 2 && s.phase == SX_ANTWORT, "Fast: %d", s.richtig);
    for (int t = 0; t < 100; t++) x.tick(NIX);
    s.ist = s.soll, x.sp[0].pos = x.sxPlatte(), x.tick(e);
    PRUEFE(war(x, EA::SxRichtig), "richtig zählt nicht");
    for (int t = 0; t < 100; t++) x.tick(NIX);
    PRUEFE(x.spiel.runde == 2 && s.soll.size() == 4, "zweite Runde: %d, %d Säulen", x.spiel.runde, int(s.soll.size()));
    int dieb = 0, verdreht = 0;
    for (int t = 0; t < 20 * TAKT && !verdreht; t++) x.tick(NIX), dieb += war(x, EA::SxDieb), verdreht += war(x, EA::SxVerdreht);
    PRUEFE(dieb && verdreht, "Dieb kommt nicht: %d %d", dieb, verdreht);
    for (auto& d : s.dieb)
        if (d.lebt) x.sp[0].pos = d.pos + V2{.8f, 0};
    e = {}, e[0].angriff = true, x.tick(e);
    PRUEFE(war(x, EA::SxDiebWeg), "Dieb lässt sich nicht verscheuchen");
    for (int t = 0; t < 60; t++) x.tick(NIX);
    e = {}, e[0].hilf = true, x.sp[0].pos = x.feldMitte() + V2{0, 8}, x.tick(e);
    PRUEFE(war(x, EA::WinkNein) == 1, "Y abseits der Säulen bleibt stumm");
}
// Ein Kind, das nur herumläuft oder zuschaut, und ein Computerfreund: Es muss trotzdem weitergehen
static void zuschauer() {
    for (int k = 0; k < 2; k++) {
        Welt x = amGraben(k, 2, true);
        x.sp[0].pos = plan.zwei[size_t(k)].griff[1] + V2{-2, 2};
        int t = 0;
        for (; t < 80 * TAKT && !x.zwei[size_t(k)].offen; t++) {
            E4 e{};
            e[0].weg = V2{std::cos(float(t) * .05f), std::sin(float(t) * .05f)} * .5f, e[1] = computerspieler(x, 1, .7f);
            x.tick(e);
        }
        PRUEFE(x.zwei[size_t(k)].offen, "Graben %d: drüben findet keiner die Kurbel, und nichts hilft", k);
        Welt y = amGraben(k, 2, false);  // im Flug gibt es keinen Ruck
        float ruck = 0;
        for (t = 0; t < 120; t++) {
            E4 e{};
            e[0].hilf = t < 50;
            const V2 vor = y.sp[1].pos;
            y.tick(e);
            if (y.hopser.fliegt[1]) ruck = std::max(ruck, laenge(y.sp[1].pos - vor));
        }
        PRUEFE(ruck > .1f && ruck < .6f, "Graben %d: im Flug ein Satz von %.2f m", k, ruck);
    }
    for (SA a : {SA::Kegeln, SA::Sphinx})
        for (int st = 0; st < STUFEN; st++) {
            Welt x = neu(platzVon(a), 2, Stufe(st), 77, true, 1);
            x.sp[0].computer = false;
            int t = 0;
            for (; t < 600 * TAKT && !x.gewonnen && x.kampf >= 0; t++) {
                E4 e{};
                e[0].weg = V2{std::cos(float(t) * .03f), std::sin(float(t) * .03f)} * .5f, e[1] = computerspieler(x, 1, .7f);
                x.tick(e);
            }
            printf("%s Stufe %d mit Zuschauer: %d s\n", a == SA::Kegeln ? "Kegeln" : "Sphinx", st, t / TAKT);
            PRUEFE(t < 600 * TAKT, "endet nie");
        }
}
static void spiele(int runden) {
    for (SA a : {SA::Kegeln, SA::Sphinx})
        for (int st = 0; st < STUFEN; st++)
            for (int n : {1, 2, 4}) {
                int gut = 0, dauer = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = neu(platzVon(a), n, Stufe(st), 60u + uint32_t(r) * 13, true, r);
                    int t = 0;
                    for (; t < 300 * TAKT && !x.gewonnen; t++) {
                        E4 e;
                        for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .55f);
                        x.tick(e);
                    }
                    gut += x.gewonnen, dauer += t;
                }
                printf("%s Stufe %d zu %d: %d von %d, %d s\n", a == SA::Kegeln ? "Kegeln" : "Sphinx", st, n, gut, runden, dauer / runden / TAKT);
                PRUEFE(gut == runden, "nicht geschafft");
            }
}
int main(int argc, char** argv) {
    const int runden = argc > 1 ? std::atoi(argv[1]) : 6;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-7-4.json"), "level-7-4.json");
    mumie(), wurf(), kegeln(), sphinx(), zuschauer(), spiele(runden), freunde(runden);
    printf("Pyramide: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
