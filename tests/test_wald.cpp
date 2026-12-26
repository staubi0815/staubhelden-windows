// Flüsterwald: Glocken und Schläfer, Blumen und Bewohner, Fahnen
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
static Welt neu(const LevelPlan& p, std::array<int, 4> h = {0, -1, -1, -1}) {
    Welt x;
    x.starteLevel(w, p, Stufe::Mittel, h, 5);
    for (auto& s : x.sp) s.gelernt = true;
    return x;
}
static int schlafende(const Welt& x) {
    int n = 0;
    for (auto& g : x.ge) n += g.lebt && g.z == GZ::Schlaeft;
    return n;
}
// Stellt die Helden auf den Kampfplatz und wartet, bis die Welle läuft
static Welt imKampf(const LevelPlan& p, int nr, std::array<int, 4> h) {
    auto x = neu(p, h);
    x.kampfZahl = nr;
    for (int i = 0; i < 4; i++) x.sp[i].pos = p.kampf[nr].heim + V2{4, i * 1.f};
    for (int i = 0; i < 120; i++) x.tick({});
    return x;
}
static void wehrlos(Welt& x) {  // Gegner stören nicht
    x.warteschlange.clear();
    for (auto& g : x.ge)
        if (g.lebt) g.lebt = false;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    auto leise = plan("2-1"), fahnen = plan("2-2"), weg = plan("2-3");
    puts("Ein Kampf weckt die Schläfer am restlichen Weg nicht und löscht sie nicht");
    for (auto* p : {&leise, &weg}) {
        auto x = neu(*p);
        for (int i = 0; i < 5; i++) x.tick({});
        const int vor = schlafende(x);
        PRUEFE(vor >= 3 && x.ruhig());
        std::vector<V2> orte;
        for (auto& g : x.ge)
            if (g.lebt && g.z == GZ::Schlaeft) orte.push_back(g.pos);
        x.sp[0].pos = p->kampf[0].f.mitte();
        for (int i = 0; i < 200; i++) x.tick({});
        PRUEFE(x.kampf == 0 && x.gegnerzahl() > 0);
        int noch = 0;
        for (auto& g : x.ge)
            if (g.lebt && g.z == GZ::Schlaeft)
                for (V2 o : orte) noch += laenge(o - g.pos) < .01f;
        PRUEFE(noch == vor);
        for (int i = 0; i < 20000 && x.kampf >= 0; i++) {
            for (auto& g : x.ge)
                if (g.lebt && g.z != GZ::Schlaeft) g.lebt = false;
            x.offen = 0;
            x.tick({});
        }
        PRUEFE(x.kampf < 0 && schlafende(x) == vor);
    }
    puts("Computer läuten keine Glocke, solange ein Mensch dabei ist");
    {
        auto x = neu(leise, {0, 1, -1, -1});
        x.sp[1].computer = true;
        const Ding* fest = nullptr;
        for (auto& d : x.dinge)
            if (d.art == DA::Glocke && !d.pendelt && !fest) fest = &d;
        x.sp[1].pos = fest->pos, x.sp[0].pos = fest->pos + V2{-5, 0};
        x.tick({});
        PRUEFE(gab(x, EA::Glocke) == 0);
        x.sp[1].computer = false, x.sp[1].pos = fest->pos;
        x.tick({});
        PRUEFE(gab(x, EA::Glocke) == 1);
    }
    puts("Steht ein Träger nur herum, übernimmt ein Freund die Fahne");
    {
        auto x = imKampf(fahnen, 0, {0, 1, -1, -1});
        wehrlos(x);
        const V2 weit = fahnen.kampf[0].lager;
        x.fahnen[0].z = FZ::Held, x.fahnen[0].wer = 0;
        auto steht = [&](int n, V2 freund) {
            for (int i = 0; i < n; i++) {
                wehrlos(x);
                x.sp[0].pos = weit + V2{-5, 0}, x.sp[1].pos = freund;
                x.tick({});
            }
        };
        steht(200, weit + V2{-6, 0});
        PRUEFE(x.traegt(0) == 0);
        steht(200, weit + V2{-6, 0});
        PRUEFE(x.traegt(0) < 0 && x.traegt(1) == 0);
        steht(60, weit + V2{-6, 0});
        PRUEFE(x.traegt(1) == 0);  // wird nicht gleich zurückgeholt
    }
    puts("Schläfer schlafen, bis es klingelt");
    {
        auto x = neu(leise);
        for (int i = 0; i < 300; i++) x.sp[0].pos = {8, 2}, x.tick({});
        const int alle = schlafende(x);
        PRUEFE(alle >= 8 && x.kampf < 0);
        const Ding* fest = nullptr;
        for (auto& d : x.dinge)
            if (d.art == DA::Glocke && !d.pendelt && !fest) fest = &d;
        x.sp[0].pos = fest->pos + V2{GLOCKE_R + .15f, 0};  // knapp daneben ist erlaubt
        x.tick({});
        PRUEFE(!gab(x, EA::Glocke) && schlafende(x) == alle);
        int nah = 0;
        for (auto& g : x.ge) nah += g.lebt && g.z == GZ::Schlaeft && laenge(g.pos - fest->pos) < GLOCKE_WEIT;
        x.sp[0].pos = fest->pos + V2{GLOCKE_R - .1f, 0};
        x.tick({});
        PRUEFE(gab(x, EA::Glocke) == 1 && nah > 0 && schlafende(x) == alle - nah);
        x.tick({});
        PRUEFE(!gab(x, EA::Glocke));  // klingt aus, statt ununterbrochen zu läuten
    }
    puts("Wer einen Schläfer trifft, weckt ihn");
    {
        auto x = neu(leise);
        for (int i = 0; i < 5; i++) x.tick({});
        int s = -1;
        for (int g = 0; g < MAX_GEGNER && s < 0; g++)
            if (x.ge[g].lebt && x.ge[g].z == GZ::Schlaeft) s = g;
        x.sp[0].pos = x.ge[s].pos + V2{-1.3f, 0}, x.sp[0].blick = {1, 0};
        for (int i = 0; i < 60; i++) {
            E4 e;
            e[0].angriff = i % 10 < 4;
            x.tick(e);
        }
        PRUEFE(!x.ge[s].lebt || x.ge[s].z != GZ::Schlaeft);
    }
    puts("Glockenkäfer wandert zwischen beiden Enden");
    {
        for (auto& d : leise.dinge) {
            if (!d.pendelt) continue;
            float a = 1e9f, b = 1e9f, schnell = 0;
            for (int t = 0; t < PENDEL; t++) {
                V2 o = glockeOrt(d, t);
                a = std::min(a, laenge(o - d.pos)), b = std::min(b, laenge(o - d.loch));
                schnell = std::max(schnell, laenge(glockeOrt(d, t + 1) - o) * TAKT);
            }
            PRUEFE(a < .05f && b < .05f && schnell < 6.5f);
        }
    }
    puts("Blumen zählen im Vorbeigehen, jede einmal");
    {
        auto x = neu(leise);
        int n = 0, soll = 0;
        for (size_t k = 0; k < x.dinge.size(); k++) {
            if (x.dinge[k].art != DA::Blume) continue;
            soll++;
            for (int i = 0; i < 3; i++)
                x.sp[0].leben = 16, x.sp[0].pos = x.dinge[k].pos, x.tick({}), n += gab(x, EA::Gefunden);
        }
        PRUEFE(n == soll && x.gesammelt == soll && x.zuSammeln == soll);
    }
    puts("Bewohner laufen mit, ohne drei von ihnen geht es nicht weiter");
    {
        auto x = neu(weg, {0, 1, -1, -1});
        x.kampfZahl = int(weg.kampf.size());
        for (auto& g : x.ge) g.lebt = false;
        for (auto& d : x.dinge)
            if (d.art == DA::Busch || d.art == DA::Schlaefer) d.fertig = true;
        auto amZiel = [&](int n) {
            int fehlt = 0;
            for (int i = 0; i < n && !x.gewonnen; i++) {
                for (int k = 0; k < 2; k++) x.sp[k].pos = weg.ziel + V2{k * 1.f, 0};
                x.tick({}), fehlt += gab(x, EA::Fehlt);
            }
            return fehlt;
        };
        PRUEFE(amZiel(400) > 0 && !x.gewonnen);
        int n = 0;
        for (size_t k = 0; k < x.dinge.size() && n < weg.mindestens; k++)
            if (x.dinge[k].art == DA::Bewohner) {
                for (int q = 0; q < 2; q++) x.sp[q].pos = x.dinge[k].pos;
                x.tick({}), n++;
            }
        PRUEFE(x.gesammelt == weg.mindestens);
        amZiel(400);
        PRUEFE(x.gewonnen);
        for (auto& d : x.dinge)
            if (d.art == DA::Bewohner && d.fertig) PRUEFE(laenge(d.pos - weg.ziel) < 9);  // alle sind dabei
    }
    puts("Fahne: aufheben, fallen lassen, heimbringen");
    {
        auto x = imKampf(fahnen, 0, {0, -1, -1, -1});
        PRUEFE(x.kampf == 0 && x.fahnenZahl() == 2 && x.daheim() == 0);
        V2 o = x.fahnenplatz(0, false);
        for (int i = 0; i < 30 && x.traegt(0) < 0; i++) wehrlos(x), x.sp[0].pos = o, x.tick({});
        PRUEFE(x.traegt(0) == 0);
        x.sp[0].pos = x.feldMitte(), x.sp[0].z = SZ::Getroffen, x.sp[0].t = 0;
        x.tick({});
        PRUEFE(x.traegt(0) < 0 && x.fahnen[0].z == FZ::Liegt && laenge(x.fahnen[0].pos - x.feldMitte()) < 3);
        x.sp[0].z = SZ::Frei;
        for (int i = 0; i < 60 && x.traegt(0) < 0; i++) wehrlos(x), x.sp[0].pos = x.fahnen[0].pos, x.tick({});
        for (int k = 0; k < 2; k++) {
            for (int i = 0; i < 60 && x.traegt(0) < 0; i++)
                wehrlos(x), x.sp[0].pos = x.fahnenplatz(k, false), x.tick({});
            PRUEFE(x.traegt(0) == k);
            wehrlos(x), x.sp[0].pos = fahnen.kampf[0].heim, x.tick({});
            PRUEFE(x.kampf < 0 || x.daheim() == k + 1);
        }
        for (int i = 0; i < 200; i++) x.tick({});
        PRUEFE(x.kampf < 0 && x.kampfZahl == 1);  // alle daheim: geschafft
    }
    puts("Kobold holt eine liegende Fahne und verliert sie, wenn er getroffen zerfällt");
    {
        auto x = imKampf(fahnen, 0, {0, 1, 2, 0});
        PRUEFE(x.fahnenZahl() == fahnen.kampf[0].fahnen);
        wehrlos(x);
        x.fahnen[1].z = FZ::Liegt, x.fahnen[1].t = 0, x.fahnen[1].pos = x.feldMitte();
        int k = x.erzeuge(Art::Kobold, x.feldMitte() + V2{3, 0});
        bool raub = false;
        for (int i = 0; i < 600 && !raub; i++) {
            for (int q = 0; q < 4; q++) x.sp[q].pos = fahnen.kampf[0].heim + V2{0, q * 1.f}, x.sp[q].leben = 9;
            for (int g = 0; g < MAX_GEGNER; g++)
                if (g != k) x.ge[g].lebt = false;
            x.tick({}), raub |= gab(x, EA::FahneRaub) > 0;
        }
        PRUEFE(raub && x.fahnen[1].z == FZ::Kobold && x.ge[k].dieb == 2);
        x.ge[k].lebt = false;
        x.tick({});
        PRUEFE(x.fahnen[1].z == FZ::Liegt);
    }
    puts("Karte: jede Station liegt auf dem Weg, der Wald beginnt nach der Wiese");
    {
        auto k = Karte::lade(lies("data/karte.json"), "karte.json");
        PRUEFE(k.stationen.size() == 32 && k.stationen[20].ort.x > k.plan.strandAb && k.stationen[4].welt != k.stationen[5].welt);
        PRUEFE(k.stationen[4].ort.x < k.plan.waldAb && k.stationen[5].ort.x > k.plan.waldAb);
        PRUEFE(k.stationen[9].ort.x < k.plan.schneeAb && k.stationen[10].ort.x > k.plan.schneeAb);
    }
    puts("Computerfreund holt jemanden aus der Blase, auch weit weg und um die Ecke, Menschen wie Computer");
    for (bool mensch : {true, false})
        for (float nische : {126.8f, 122.6f}) {
            const V2 wo{115.5f, 10.2f};
            auto x = neu(fahnen, {0, 1, -1, -1});
            x.kampfZahl = 2;  // beide Kämpfe geschafft
            for (auto& q : x.sp) q.computer = q.aktiv, q.gelernt = true;
            x.sp[0].computer = !mensch;
            for (auto& g : x.ge)
                if (g.lebt && !steht(g.art)) g.lebt = false;
            for (auto& d : x.dinge) d.fertig = true;  // nichts lenkt ihn ab
            x.sp[0].pos = wo, x.sp[1].pos = {nische, 10.2f}, x.wegNr = 9;
            x.sp[0].z = SZ::Blase, x.sp[0].t = 0, x.sp[0].leben = 0;
            int t = 0;
            for (; t < 1200 && x.sp[0].z == SZ::Blase; t++)
                x.tick({mensch ? Eingabe{} : computerspieler(x, 0, .55f), computerspieler(x, 1, .55f)});
            PRUEFE(x.sp[0].z != SZ::Blase);
        }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
