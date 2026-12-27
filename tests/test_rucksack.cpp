// Rucksack: jedes Item wirkt, nichts wird verschwendet, wählen mit Steuerkreuz und Stick, Pause, Quellen
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const char* p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main() {
    const Werte w = Werte::lade(lies("data/werte.json"));
    const E4 nix{};
    auto neu = [&](std::array<int, 4> h, Stufe s = Stufe::Mittel) {
        Welt x;
        x.starte(w, s, h, 5);
        x.taschen = true, x.wellenPause = 1 << 30;
        for (int t = 0; t < 5; t++) x.tick(nix);
        return x;
    };
    auto gegner = [&](Welt& x, Art a, V2 wo) {
        int g = x.erzeuge(a, wo);
        x.ge[g].z = GZ::Laeuft, x.ge[g].t = 0;
        return g;
    };
    auto druck = [&](Welt& x, int i) {  // ZR kurz drücken. wahr: es wurde etwas benutzt
        E4 e{};
        e[i].item = true;
        x.tick(e);
        bool gut = false;
        for (auto& q : x.ereignisse) gut |= q.art == EA::Item;
        x.tick(nix);  // die Stinkbombe fliegt erst beim Loslassen
        for (auto& q : x.ereignisse) gut |= q.art == EA::Item;
        return gut;
    };
    auto gib = [&](Welt& x, int i, It it, int n = 1) { x.sp[i].tasche[int(it)] = n, x.sp[i].item = int(it); };

    puts("Herztrank: drei Herzen, nur wenn eines fehlt, danach Pause");
    {
        auto x = neu({0, -1, -1, -1});
        gib(x, 0, It::Herztrank, 2);
        PRUEFE(!druck(x, 0) && x.sp[0].tasche[0] == 2, "volle Herzen: Trank verschwendet");
        x.sp[0].leben = 1;
        PRUEFE(druck(x, 0) && x.sp[0].leben == 7 && x.sp[0].tasche[0] == 1, "heilt nicht: %d", x.sp[0].leben);
        x.sp[0].leben = 1;
        PRUEFE(!druck(x, 0), "keine Pause");
        for (int t = 0; t < 480; t++) x.tick(nix);
        PRUEFE(druck(x, 0) && x.sp[0].tasche[0] == 0, "nach der Pause geht es nicht");
        x.sp[0].itemPause = 0, x.sp[0].leben = 1;
        PRUEFE(!druck(x, 0), "leerer Rucksack");
    }
    puts("Ohne Rucksack und für Computer geht nichts");
    {
        auto x = neu({0, 1, -1, -1});
        x.sp[1].computer = true;
        gib(x, 0, It::Herztrank), gib(x, 1, It::Herztrank);
        x.sp[0].leben = x.sp[1].leben = 1;
        PRUEFE(!druck(x, 1), "Computer trinkt");
        PRUEFE(!x.itemGeben(1, It::Nebelkugel), "Computer bekommt etwas");
        x.taschen = false;
        PRUEFE(!druck(x, 0), "Rucksack ist aus");
    }
    puts("Heilwolke: heilt Freunde darin nach und nach, draußen niemanden");
    {
        auto x = neu({0, 1, 2, -1});
        gib(x, 0, It::Heilwolke);
        for (int i = 0; i < 3; i++) x.sp[i].leben = 1;
        x.sp[0].pos = {0, 0}, x.sp[1].pos = {1.5f, 0}, x.sp[2].pos = {8, 0};
        PRUEFE(druck(x, 0), "geht nicht");
        for (int t = 0; t < 180; t++) x.tick(nix);
        const int halb = x.sp[1].leben;
        for (int t = 0; t < 240; t++) x.tick(nix);
        PRUEFE(halb > 2 && halb < 6, "nicht nach und nach: %d", halb);
        PRUEFE(x.sp[0].leben == 7 && x.sp[1].leben == 7 && x.sp[2].leben == 1, "%d %d %d", x.sp[0].leben, x.sp[1].leben, x.sp[2].leben);
    }
    puts("Nebelkugel: Gegner finden den Helden nicht, danach wieder");
    {
        auto x = neu({1, -1, -1, -1});
        gib(x, 0, It::Nebelkugel);
        x.sp[0].pos = {0, 0};
        PRUEFE(!druck(x, 0), "ohne Gegner verschwendet");
        for (int k = 0; k < 4; k++) gegner(x, Art::Knochling, V2{k * 2.f - 3, -5});
        PRUEFE(druck(x, 0) && x.versteckt(0), "kein Nebel");
        const int leben = x.sp[0].leben;
        for (int t = 0; t < 340; t++) x.tick(nix);
        PRUEFE(x.sp[0].leben == leben, "im Nebel getroffen: %d", x.sp[0].leben);
        for (int t = 0; t < 900; t++) x.tick(nix);
        PRUEFE(x.sp[0].leben < leben && !x.versteckt(0), "danach greift niemand an");
    }
    puts("Stinkbombe: Gegner werden langsam und verlieren etwas");
    {
        auto x = neu({2, -1, -1, -1});
        gib(x, 0, It::Stinkbombe);
        x.sp[0].pos = {0, 4}, x.sp[0].blick = {0, -1};
        const int g = gegner(x, Art::Krieger, {0, -1});
        const int vorher = x.ge[g].leben;
        PRUEFE(druck(x, 0), "geht nicht");
        for (int t = 0; t < 60; t++) x.tick(nix);
        PRUEFE(x.ge[g].stinkt > 0 && x.lauftempo(x.ge[g]) < w.gegner[int(Art::Krieger)].tempo * .5f, "nicht langsam");
        for (int t = 0; t < 180; t++) x.tick(nix), x.sp[0].leben = x.sp[0].maxLeben;
        PRUEFE(!x.ge[g].lebt || x.ge[g].leben < vorher, "kein Schaden");
    }
    puts("Helfertier: stupst Gegner um, bleibt in der Nähe, geht nach 20 Sekunden");
    {
        auto x = neu({0, -1, -1, -1});
        gib(x, 0, It::Helfertier);
        x.sp[0].pos = {0, 0};
        gegner(x, Art::Krieger, {0, -5});
        PRUEFE(druck(x, 0) && x.helfertier[0].t > 0, "kommt nicht");
        int stupst = 0, weg = 0;
        float weit = 0;
        for (int t = 0; t < 1210; t++) {
            if (t % 200 == 0 && x.ruhig()) gegner(x, Art::Knochling, {5, 0});
            x.tick(nix);
            x.sp[0].leben = x.sp[0].maxLeben;
            for (auto& q : x.ereignisse) stupst += q.art == EA::HelferStupst, weg += q.art == EA::HelferWeg;
            if (x.helfertier[0].t > 0) weit = std::max(weit, laenge(x.helfertier[0].pos - x.sp[0].pos));
        }
        printf("  %d-mal gestupst, höchstens %.1f m weg\n", stupst, weit);
        PRUEFE(stupst > 4 && weg == 1 && x.helfertier[0].t == 0 && weit < 10, "%d %d", stupst, weg);
    }
    puts("Schutztrank: zehn Sekunden unverwundbar, dann nicht mehr");
    {
        auto x = neu({1, -1, -1, -1}, Stufe::Schwer);
        gib(x, 0, It::Schutztrank);
        x.sp[0].pos = {0, 0};
        for (int k = 0; k < 6; k++) gegner(x, Art::Krieger, V2{k * 1.5f - 4, -4});
        PRUEFE(druck(x, 0), "geht nicht");
        const int leben = x.sp[0].leben;
        for (int t = 0; t < 596; t++) x.tick(nix);
        PRUEFE(x.sp[0].leben == leben && x.sp[0].trank > 0, "getroffen: %d", x.sp[0].leben);
        bool weh = false;  // danach beginnt vielleicht schon alles neu
        for (int t = 0; t < 600; t++) x.tick(nix), weh |= x.sp[0].leben < leben;
        PRUEFE(weh, "schützt ewig");
    }
    puts("Wählen: links und rechts überspringen Leeres, Stick kurz benutzt, lang wählt, hoch und runter wechselt die Waffe");
    {
        auto x = neu({0, -1, -1, -1});
        auto& p = x.sp[0];
        p.gelernt = true;
        p.tasche = {1, 0, 1, 0, 0, 1}, p.item = 0;
        auto kreuz = [&](int k) {
            E4 e{};
            e[0].kreuz = k;
            x.tick(e), x.tick(e), x.tick(nix);
        };
        kreuz(1);
        PRUEFE(p.item == 2, "rechts: %d", p.item);
        kreuz(1), kreuz(1);
        PRUEFE(p.item == 0, "rundherum: %d", p.item);
        kreuz(3);
        PRUEFE(p.item == 5 && p.wahl == 0, "links: %d", p.item);
        kreuz(2);
        PRUEFE(p.item == 5 && p.wahl == 1, "runter: Waffe %d", p.wahl);
        kreuz(0), kreuz(0);
        PRUEFE(p.wahl == 2, "hoch: Waffe %d", p.wahl);
        E4 e{};
        e[0].stick = true;
        p.leben = 1;
        for (int t = 0; t < 60; t++) x.tick(e);
        x.tick(nix);
        PRUEFE(p.item == 0 && p.leben == 1, "lange gedrückt: %d", p.item);
        for (int t = 0; t < 8; t++) x.tick(e);
        x.tick(nix);
        PRUEFE(p.leben == 7, "kurz gedrückt benutzt nicht");
    }
    puts("Zwei Sorten kommen mit: Die dritte wartet in der Truhe, ein freier Platz nimmt sie auf");
    {
        auto x = neu({0, -1, -1, -1});
        auto& p = x.sp[0];
        const auto kreuz = [&](int k) {
            E4 e{};
            e[0].kreuz = k;
            x.tick(e), x.tick(nix);
        };
        p.tasche = {1, 1, 1, 0, 0, 0}, p.item = 0, p.mit = {0, 2};
        kreuz(1);
        PRUEFE(p.item == 2, "die nicht getragene kommt dran: %d", p.item);
        kreuz(1);
        PRUEFE(p.item == 0, "zurück: %d", p.item);
        p.item = 1, p.leben = 1;
        druck(x, 0);
        PRUEFE(p.traegtItem(p.item) && p.tasche[1] == 1, "benutzt, was in der Truhe liegt: %d", p.item);
        p.itemPause = 0, p.tasche = {1, 1, 1, 0, 0, 0};
        PRUEFE(x.itemGeben(0, It::Helfertier) && p.tasche[int(It::Helfertier)] == 1 && !p.traegtItem(int(It::Helfertier)), "die dritte Sorte kommt in die Truhe");
        PRUEFE(!x.ereignisse.empty() && x.ereignisse.back().art == EA::ItemDa && x.ereignisse.back().nach.z == 1, "und man erfährt es");
        p.mit = {0, -2};
        PRUEFE(x.itemGeben(0, It::Stinkbombe) && p.mit[1] == int(It::Stinkbombe) && x.ereignisse.back().nach.z == 0, "der freie Platz bleibt leer");
        p.mit = {0, 2}, p.item = 0, p.tasche = {1, 0, 0, 0, 0, 0};
        PRUEFE(x.itemGeben(0, It::Helfertier) && p.mit[0] == 0 && p.mit[1] == int(It::Helfertier), "wo alles verbraucht ist, rückt das Gefundene nach: %d %d", p.mit[0], p.mit[1]);
        p.itemPause = 0, p.mit = {-2, -2}, p.tasche = {3, 3, 0, 0, 0, 0}, p.leben = 1;
        PRUEFE(!druck(x, 0), "nichts dabei, trotzdem benutzt");
    }
    puts("Waffe: im Level fest, in der Pause einmal je Level, Tamo immer");
    {
        const auto level = [&](const char* n, std::array<int, 4> h) {
            Welt x;
            x.starteLevel(w, LevelPlan::lade(lies((std::string("data/level-") + n + ".json").c_str()), n), Stufe::Mittel, h, 5);
            for (auto& p : x.sp) p.gelernt = true;
            for (int t = 0; t < 30; t++) x.tick(nix);
            return x;
        };
        auto x = level("1-2", {0, 3, 1, -1});
        E4 e{};
        for (auto& q : e) q.kreuz = 2;
        x.tick(e), x.tick(nix);
        PRUEFE(x.sp[0].wahl == 0 && x.sp[2].wahl == 0 && x.sp[1].wahl == 1, "%d %d %d", x.sp[0].wahl, x.sp[2].wahl, x.sp[1].wahl);
        PRUEFE(!x.waffeFrei(0) && !x.tausche(0, 0) && !x.sp[0].getauscht, "dieselbe Waffe kostet nichts");
        x.sp[0].waffen = 2;
        PRUEFE(!x.tausche(0, 2) && !x.sp[0].getauscht, "die dritte ist noch zu");
        PRUEFE(x.tausche(0, 1) && x.sp[0].wahl == 1 && !x.tausche(0, 0) && x.sp[0].wahl == 1, "genau einmal");
        PRUEFE(x.tausche(2, 2) && !x.tausche(1, 0) && !x.tausche(3, 1), "jeder für sich, Tamo und leere Plätze nie");
        auto y = level("A", {0, 1, -1, -1});  // Arena: vor der ersten Welle so oft man will, im Kampf mit dem Steuerkreuz nicht
        for (int t = 0; t < 600 && y.kampf < 0; t++) {
            if (t < 6 && y.waffeFrei(0)) PRUEFE(y.tausche(0, (y.sp[0].wahl + 1) % 3) && !y.sp[0].getauscht, "Arena, Takt %d", t);
            E4 r{};
            r[0].weg = r[1].weg = norm(y.plan.weg.empty() ? V2{1, 0} : y.plan.weg[size_t(std::min(y.wegNr, int(y.plan.weg.size()) - 1))] - y.sp[0].pos);
            y.tick(r);
        }
        const int war = y.sp[0].wahl;
        for (int t = 0; t < 200; t++) y.tick(nix);
        y.tick(e), y.tick(nix);
        PRUEFE(y.kampf >= 0 && !y.waffeFrei(0) && y.sp[0].wahl == war, "Kampf %d, Waffe %d statt %d", y.kampf, y.sp[0].wahl, war);
    }
    puts("Woher: Goldtruhe für jeden Menschen eines, Voll bleibt voll, Boss auch");
    {
        const LevelPlan l = LevelPlan::lade(lies("data/level-1-2.json"), "1-2");
        for (int an : {0, 1}) {
            Welt x;
            x.starteLevel(w, l, Stufe::Mittel, {0, 1, 2, -1}, 9);
            x.taschen = an, x.sp[2].computer = true;
            const Ding* gold = nullptr;
            for (auto& d : x.dinge)
                if (d.art == DA::Goldtruhe) gold = &d;
            for (auto& p : x.sp) p.pos = gold->pos + V2{0, 1.4f};
            E4 e{};
            for (int t = 0; t < 400 && !gold->fertig; t++) e[0].hilf = t > 3, x.tick(e);
            int n[3] = {};
            for (int i = 0; i < 3; i++)
                for (int k : x.sp[i].tasche) n[i] += k;
            PRUEFE(gold->fertig && n[0] == an && n[1] == an && n[2] == 0, "Truhe %d: %d %d %d", gold->fertig, n[0], n[1], n[2]);
        }
        auto x = neu({0, -1, -1, -1});
        for (int k = 0; k < 60; k++) x.itemFuerAlle();
        for (int k = 0; k < ITEMS; k++) PRUEFE(x.sp[0].tasche[k] == ITEM_VOLL[k], "%s: %d", ITEM_NAMEN[k], x.sp[0].tasche[k]);
    }
    printf("Rucksack: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
