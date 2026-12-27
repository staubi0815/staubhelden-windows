// Burgtor, Anklopfer, Wanderwurzeln, Uhrzeiger und Umarmung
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
static LevelPlan plan(const std::string& nr) {
    return LevelPlan::lade(lies("data/level-" + nr + ".json"), "level-" + nr + ".json");
}
static int gab(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
static Welt imKampf(const LevelPlan& p, int nr, std::array<int, 4> h, Stufe s = Stufe::Mittel) {
    Welt x;
    x.starteLevel(w, p, s, h, 5);
    x.kampfZahl = nr;
    for (int i = 0; i < 4; i++) x.sp[i].pos = p.kampf[nr].f.mitte() + V2{-3.f + 2 * i, 5};
    x.tick({});
    return x;
}
static void leer(Welt& x) {
    x.warteschlange.clear();
    for (auto& g : x.ge)
        if (int(g.art) < ARTEN) g.lebt = false;
}
static void gesund(Welt& x) {
    for (auto& p : x.sp) p.leben = p.maxLeben;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    auto tor = plan("2-4"), riese = plan("2-5");
    // drei Wellen hintereinander prüfen auch, dass ein Neustart in der richtigen Welle beginnt
    while (tor.kampf[1].wellen.size() < 3) tor.kampf[1].wellen.push_back(tor.kampf[3].wellen[0]);
    puts("Bretter machen das Tor stärker, ein Kobold schlägt darauf ein, ein Treffer lenkt ihn ab");
    {
        auto x = imKampf(tor, 1, {0, -1, -1, -1});
        const int voll = x.torVoll;
        PRUEFE(x.amTor() && x.torHalt == voll && voll > 20);
        auto y = Welt{};
        y.starteLevel(w, tor, Stufe::Mittel, {0, -1, -1, -1}, 5);
        y.kampfZahl = 1, y.gesammelt = 6, y.sp[0].pos = tor.kampf[1].f.mitte();
        y.tick({});
        PRUEFE(y.torVoll > voll);
        leer(x), x.wellenPause = 1 << 30;
        int g = x.erzeuge(Art::Kobold, tor.kampf[1].tor + V2{8, 0});
        x.sp[0].pos = tor.kampf[1].f.b - V2{2, 2};
        int schlaege = 0;
        for (int i = 0; i < 600; i++) x.tick({}), schlaege += gab(x, EA::TorTreffer);
        PRUEFE(schlaege >= 3 && x.torHalt == voll - schlaege && x.ge[g].dieb == 3);
        x.sp[0].pos = x.ge[g].pos + V2{1.2f, 0};
        x.ge[g].leben = x.ge[g].maxLeben = 99;
        bool ab = false;
        for (int i = 0; i < 60 && !ab; i++) {
            E4 e;
            e[0].angriff = i % 10 < 4;
            gesund(x), x.tick(e), ab = x.ge[g].dieb == 0;
        }
        PRUEFE(ab);
        for (int i = 0; i < 800 && !x.ge[g].dieb; i++) x.sp[0].pos = tor.kampf[1].f.b - V2{2, 2}, x.tick({});
        PRUEFE(x.ge[g].dieb == 3);  // nach einer Weile versucht er es wieder
    }
    puts("Y am Tor halten repariert, danach braucht der Hammer eine Pause");
    {
        auto x = imKampf(tor, 1, {0, -1, -1, -1});
        leer(x), x.wellenPause = 0;
        int g = x.erzeuge(Art::Knochling, tor.kampf[1].f.b - V2{2, 2});
        x.torHalt = 10;
        int heil = 0;
        for (int i = 0; i < 400; i++) {
            x.ge[g].z = GZ::Betaeubt, x.ge[g].dauer = 9999;
            x.sp[0].pos = tor.kampf[1].tor + V2{1.2f, 1};
            E4 e;
            e[0].sprung = i % 200 > 3;
            x.tick(e), heil += gab(x, EA::TorHeil);
        }
        PRUEFE(heil == 1 && x.torHalt == 10 + w.tor.repariert);
    }
    puts("Tor kaputt: dieselbe Welle noch einmal, das Tor hält dann mehr aus");
    {
        auto x = imKampf(tor, 1, {0, 1, -1, -1});
        const int voll = x.torVoll;
        for (int i = 0; i < 200; i++) gesund(x), x.tick({});
        x.torHalt = 1;
        for (int i = 0; i < 1500 && !x.torKaputt; i++) {
            for (auto& p : x.sp) p.pos = tor.kampf[1].f.b - V2{2, 2}, p.schutz = 9;
            x.tick({});
        }
        PRUEFE(x.torKaputt > 0);
        bool neu = false;
        for (int i = 0; i < 130 && !neu; i++) gesund(x), x.tick({}), neu = gab(x, EA::Neustart) > 0;
        PRUEFE(neu && x.versuche == 1 && x.kampf == 1 && x.welle == 0 && x.torHalt > voll && !x.torKaputt);
    }
    puts("Tor bricht, gleich danach zerfällt der letzte Gegner: trotzdem dieselbe Welle noch einmal, genau einmal");
    for (int welle : {0, 2}) {
        auto x = imKampf(tor, 1, {0, 1, -1, -1});
        x.welle = welle, x.wellenPause = 0, leer(x);
        x.torHalt = 0, x.torKaputt = 1;
        int neu = 0;
        for (int i = 0; i < 400; i++) {
            if (!neu) leer(x);
            gesund(x), x.tick({}), neu += gab(x, EA::Neustart);
        }
        PRUEFE(neu == 1 && x.kampf == 1 && x.welle == welle && !x.torKaputt && x.torHalt > 0);
    }
    puts("Wurzel des Baumriesen findet auch jemanden in der fernsten Ecke");
    {
        auto x = imKampf(riese, int(riese.kampf.size()) - 1, {0, -1, -1, -1});
        const auto& f = riese.kampf.back().f;
        x.sp[0].pos = f.b - V2{1, 1};
        const int i = x.erzeuge(Art::Wurzel, f.a + V2{1, 1});
        x.ge[i].jagt = 0;
        PRUEFE(i >= 0 && laenge(x.sp[0].pos - x.ge[i].pos) > 15);
        bool auf = false;
        for (int t = 0; t < 400 && !auf; t++)
            gesund(x), x.tick({}), auf = x.ge[i].art == Art::Wurzel && x.ge[i].z == GZ::Ansage;
        PRUEFE(auf);
    }
    puts("Nach den Wellen kommt kurz darauf der Anklopfer, Runden bis dahin zählen nicht noch einmal");
    {
        auto x = imKampf(tor, 3, {0, 1, -1, -1});
        x.welle = 0, x.wellenPause = 0, leer(x);
        int wann = 0;
        x.tick({});
        PRUEFE(x.kampf < 0 && x.kampfZahl == 4 && x.atem > 100);
        for (int i = 1; i < 600 && !wann; i++) x.tick({}), wann = x.bossKampf() ? i : 0;
        PRUEFE(wann > 100 && wann < 300 && x.boss.art == BA::Anklopfer);
        const V2 b = x.ge[x.boss.teil[0]].pos;
        PRUEFE(b.x > tor.kampf[3].f.mitte().x + 5);
    }
    puts("Anlauf: ohne Gegenwehr trifft er das Tor, genug Treffer legen ihn auf den Rücken");
    for (bool wehren : {false, true}) {
        auto x = imKampf(tor, 4, {2, -1, -1, -1});
        const int voll = x.torHalt;
        bool traf = false, wankt = false;
        for (int i = 0; i < 1500 && !traf && !wankt; i++) {
            gesund(x), x.boss.leben = x.boss.maxLeben, x.boss.panzer.offen = true;
            x.sp[0].pos = tor.kampf[4].f.mitte() + V2{0, 7}, x.sp[0].schutz = 9;
            if (wehren && x.boss.z == BZ::Angriff && x.boss.schritt == 1 && x.boss.t == 40) x.boss.treffer = 99;
            x.tick({}), traf = gab(x, EA::TorTreffer), wankt = x.boss.z == BZ::Wanken;
        }
        PRUEFE(traf == !wehren && wankt == wehren && x.torHalt == voll - (wehren ? 0 : 5));
        if (!wehren) continue;
        for (auto& f : x.gf) PRUEFE(!f.lebt);  // die rote Bahn ist weg
    }
    puts("Wanderwurzel: läuft nach, bricht auf, tut weh, drei Treffer lösen sie und sie zählt");
    {
        Welt x;
        x.starteLevel(w, riese, Stufe::Mittel, {2, -1, -1, -1}, 5);
        size_t n = 0;
        while (x.dinge[n].art != DA::Wurzel) n++;
        x.sp[0].pos = x.dinge[n].pos + V2{-5, 0};
        bool weh = false, bricht = false;
        for (int i = 0; i < 700 && !weh; i++)
            x.tick({}), weh |= gab(x, EA::Schmerz) > 0, bricht |= gab(x, EA::WurzelBricht) > 0;
        PRUEFE(weh && bricht && !x.dinge[n].fertig);
        bool weg = false;
        for (int i = 0; i < 1500 && !weg; i++) {
            E4 e;
            e[0].angriff = i % 14 < 4;
            gesund(x), x.sp[0].schutz = 9, x.sp[0].pos = x.dinge[n].pos + V2{-5, 0}, x.sp[0].blick = {1, 0};
            x.tick(e), weg = gab(x, EA::WurzelWeg) > 0;
        }
        PRUEFE(weg && x.dinge[n].fertig && x.gesammelt == 1);
        for (int i = 0; i < 400; i++) x.tick({});
        for (auto& g : x.ge) PRUEFE(!g.lebt || g.quelle != int(n));  // sie schläft
    }
    puts("Umarmung hält fest ohne wehzutun, ein Freund oder eigene Schläge lösen");
    for (int wer = 0; wer < 3; wer++) {  // 0 niemand, 1 selbst, 2 ein Freund
        auto x = imKampf(riese, int(riese.kampf.size()) - 1, {0, 0, -1, -1});
        for (auto& q : x.sp) q.pos = riese.kampf.back().f.mitte() + V2{0, 4};
        x.sp[1].pos = x.sp[0].pos + V2{1.6f, 0};
        auto& f = x.gf[0];
        f = Gefahr{};
        f.lebt = f.haelt = true, f.pos = x.sp[0].pos, f.r = .8f, f.ansage = 5;
        int voll = x.sp[0].leben, frei = 0;
        for (int i = 1; i < 260 && !frei; i++) {
            E4 e;
            e[0].weg = {-1, 0};
            e[0].angriff = wer == 1 && i % 16 < 4;
            e[1].angriff = wer == 2 && i > 20 && i % 16 < 4;
            x.tick(e), frei = gab(x, EA::Los) ? i : 0;
            if (i == 15) PRUEFE(x.sp[0].fest > 100 && x.sp[1].fest == 0);
        }
        PRUEFE(x.sp[0].leben == voll && frei);
        PRUEFE(wer == 0 ? frei > 170 : wer == 1 ? frei < 130 : frei < 60);
    }
    puts("Uhrzeiger: trifft überall, nur nicht in der Lücke. Mit Richtungswechsel kommt er trotzdem an");
    for (bool wechsel : {false, true}) {
        Gefahr f;
        f.lebt = true, f.form = GF::Zeiger, f.nach = {-1.5f, 1.5f}, f.r = 18, f.breit = .5f, f.ansage = 1;
        f.dauer = 400, f.loch = 6, f.wechselt = wechsel;
        auto je = [&](float weit) {
            bool ja = false;
            for (f.t = 1; f.t < 401; f.t++) ja |= f.trifft({0, weit});
            return ja;
        };
        PRUEFE(je(4.4f) && je(7.6f) && je(3) && je(12) && !je(6) && !je(5) && !je(7));
        float alt = f.winkel(1), sprung = 0;
        for (int t = 2; t < 402; t++) sprung = std::max(sprung, std::fabs(f.winkel(t) - alt)), alt = f.winkel(t);
        PRUEFE(std::fabs(f.winkel(401) - 1.5f) < .01f && sprung < .03f);
    }
    puts("Drei Treffer auf den Knoten halten den Uhrzeiger an");
    {
        auto x = imKampf(riese, int(riese.kampf.size()) - 1, {2, -1, -1, -1});
        x.boss.phase = 1, x.boss.leben = x.boss.maxLeben / 2, x.boss.zahl = 0;
        int knoten = -1;
        for (int i = 0; i < 900 && knoten < 0; i++) {
            gesund(x), x.tick({});
            for (int g = 0; g < MAX_GEGNER; g++)
                if (x.ge[g].lebt && x.ge[g].knoten >= 0) knoten = g;
        }
        PRUEFE(knoten >= 0);
        bool an = false;
        for (int i = 0; i < 400 && !an; i++) {
            E4 e;
            e[0].angriff = i % 14 < 4;
            x.sp[0].pos = x.ge[knoten].pos + V2{0, 2}, x.sp[0].schutz = 9, x.sp[0].anvisiert = knoten;
            x.tick(e);
            for (auto& q : x.ereignisse) an |= q.art == EA::WurzelWeg && q.wert > 0;
        }
        PRUEFE(an);
        for (auto& f : x.gf) PRUEFE(!f.lebt || f.form != GF::Zeiger);
    }
    puts("Astklatsche: der Ast steckt fest und lässt sich abhauen. Dem Riesen selbst tut das nicht weh");
    {
        auto x = imKampf(riese, int(riese.kampf.size()) - 1, {0, 1, 2, -1});
        bool lag = false, weg = false;
        int vorher = 0;
        for (int i = 0; i < 3000 && !weg; i++) {
            gesund(x);
            for (auto& q : x.sp) q.schutz = 9;
            E4 e;
            if (x.boss.teil[1] >= 0) {
                if (!lag) vorher = x.boss.leben;
                lag = true;
                PRUEFE(x.ge[x.boss.teil[1]].lebt && x.ge[x.boss.teil[1]].leben > 0);
                x.sp[0].pos = x.ge[x.boss.teil[1]].pos + V2{0, 1.3f};
                e[0].angriff = i % 10 < 4;
            } else if (lag)
                weg = true;
            x.tick(e);
        }
        PRUEFE(lag && weg && x.boss.leben == vorher && x.zielFertig() > 0);
        int koerper = 0;
        for (auto& g : x.ge) koerper += g.lebt && g.art == Art::Teil;
        PRUEFE(koerper == 1 + (x.boss.teil[2] >= 0) + (x.boss.teil[3] >= 0));
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
