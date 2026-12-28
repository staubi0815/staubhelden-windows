// Fallen der Staubburg: Piekser und Steinmäuler aus Level 4-1
#include <cstdio>
#include <fstream>
#include <iterator>
#include "../src/sim/sim.h"
using namespace sim;
static int zahl = 0, fehler = 0;
#define PRUEFE(x) (zahl++, (x) ? void() : (void)(fehler++, printf("FEHLER Zeile %d: %s\n", __LINE__, #x)))
static std::string lies(const char* n) {
    std::ifstream f(n);
    return std::string(std::istreambuf_iterator<char>(f), {});
}
static Werte werte;
// Level 4-1, nur eine Falle, der erste Held steht daneben
static Welt neu(DA art, int held, Stufe s = Stufe::Mittel) {
    Welt x;
    x.starteLevel(werte, LevelPlan::lade(lies("data/level-4-1.json"), "4-1"), s, {held, -1, -1, -1}, 3);
    for (auto& g : x.ge) g.lebt = false;
    x.dinge.clear();
    Ding d;
    d.art = art, d.pos = art == DA::Maul ? V2{2, -5} : V2{2, 2}, d.loch = art == DA::Maul ? V2{14, 0} : V2{1.3f, 1.3f};
    x.dinge.push_back(d);
    x.sp[0].pos = {-4, 2};
    return x;
}
static bool bis(Welt& x, FP z) {  // weiter, bis diese Phase gerade anfängt
    for (int t = 0; t < 900; t++) {
        const FP v = x.fallPhase(x.dinge[0]);
        x.tick({});
        if (v != z && x.fallPhase(x.dinge[0]) == z) return true;
    }
    return false;
}
static void guckguck() {
    for (int st = 0; st < STUFEN; st++) {
        auto x = neu(DA::Piekser, 0, Stufe(st));
        x.dinge.clear();
        auto setze = [&](V2 p, V2 blick) {
            for (auto& g : x.ge) g.lebt = false;
            const int g = x.erzeuge(Art::Guckguck, p);
            x.ge[g].pos = p, x.ge[g].blick = blick, x.ge[g].z = GZ::Laeuft, x.ge[g].leben = x.ge[g].maxLeben = 60;
            return g;
        };
        // Der Held schaut hin: Sie rührt sich nicht. Schaut er weg, kommt sie und stößt zu
        x.sp[0].leben = x.sp[0].maxLeben = 40;
        int g = setze({4, 2}, {-1, 0});
        x.sp[0].pos = {-4, 2}, x.sp[0].blick = {1, 0};
        for (int t = 0; t < 36; t++) x.tick({});
        PRUEFE(laenge(x.ge[g].pos - V2{4, 2}) < .1f && x.ge[g].z == GZ::Laeuft);
        int kam = 0;  // starrt er weiter, hält sie es nicht mehr aus und stößt trotzdem zu
        for (int t = 0; t < 420 && !kam; t++) x.tick({}), kam = x.ge[g].z == GZ::Ansage;
        PRUEFE(kam);
        x.sp[0].leben = 40, g = setze({4, 2}, {-1, 0});
        int los = 0, offen = 0;
        x.sp[0].blick = {-1, 0};
        for (int t = 0; t < 400 && !offen; t++) {
            x.tick({});
            for (auto& e : x.ereignisse) los += e.art == EA::GuckLos;
            offen = ungedeckt(x.ge[g]);
        }
        PRUEFE(los == 1 && offen && (x.sp[0].leben < 40 || x.sp[0].schutz > 0) && x.sp[0].leben > 30);
        // Erwischt: Sie schleicht schon, dann dreht sich jemand um
        g = setze({4, 2}, {-1, 0});
        x.sp[0].pos = {-4, 2}, x.sp[0].blick = {-1, 0}, x.sp[0].z = SZ::Frei;
        int starr = 0;
        for (int t = 0; t < 100; t++) {
            if (t == 60) x.sp[0].blick = {1, 0};
            x.tick({});
            for (auto& e : x.ereignisse) starr += e.art == EA::GuckStarr;
        }
        PRUEFE(starr == 1 && x.ge[g].z == GZ::Laeuft && x.ge[g].pos.x < 3.5f);
        // Von vorn prallt es ab, von hinten nicht
        for (float seite : {-1.f, 1.f}) {
            g = setze({4, 2}, {-1, 0});
            x.sp[0].pos = {4 + 1.4f * seite, 2}, x.sp[0].blick = {-seite, 0}, x.sp[0].z = SZ::Frei;
            for (int t = 0; t < 14; t++) {
                std::array<Eingabe, 4> e{};
                e[0].angriff = t == 0, e[0].fix = true;
                x.tick(e);
            }
            PRUEFE((x.ge[g].leben < 60) == (seite > 0));
        }
    }
}
int main() {
    werte = Werte::lade(lies("data/werte.json"));
    puts("Piekser: erst Ruhe, dann Warnung, dann Stacheln. Schwerer heißt kürzere Ruhe");
    int alt = 9999;
    for (int s = 0; s < STUFEN; s++) {
        auto x = neu(DA::Piekser, 0, Stufe(s));
        PRUEFE(x.fallRunde(x.dinge[0]) < alt);
        alt = x.fallRunde(x.dinge[0]);
        int n[3] = {};
        for (int t = 0; t < alt; t++) n[int(x.fallPhase(x.dinge[0]))]++, x.tick({});
        PRUEFE(n[1] >= 40 && n[2] >= 20 && n[0] > n[2]);
        printf("  Stufe %d: %d Ruhe, %d Warnung, %d oben\n", s, n[0], n[1], n[2]);
    }
    puts("Wer daraufsteht, verliert höchstens ein Herz und wird hinausgeschubst. Wer springt oder daneben steht, nicht");
    for (int h = 0; h < 4; h++)
        for (int wie = 0; wie < 3; wie++) {
            auto x = neu(DA::Piekser, h);
            PRUEFE(bis(x, FP::Warnt));
            x.sp[0].pos = wie == 2 ? V2{4, 2} : V2{2.6f, 2}, x.sp[0].leben = x.sp[0].maxLeben = 40;
            const int l = x.sp[0].leben;
            int pieks = 0;
            for (int t = 0; t < 45 + 34 + 20; t++) {
                std::array<Eingabe, 4> e{};
                if (wie == 1) e[0].hoch = t >= 38 && t < 60, e[0].weg = t >= 38 ? V2{1, 0} : V2{};
                x.tick(e);
                for (auto& q : x.ereignisse) pieks += q.art == EA::Gepiekst;
            }
            PRUEFE((wie == 0) == (pieks == 1));
            PRUEFE(wie ? x.sp[0].leben == l : x.sp[0].leben >= l - 3);
            if (!wie) PRUEFE(!x.imPiekser(x.dinge[0], x.sp[0].pos, 0));
        }
    puts("Gegner pieksen sie auch, und sie sind danach benommen");
    for (Art a : {Art::Knochling, Art::Krieger, Art::Topfling}) {
        auto x = neu(DA::Piekser, 0);
        PRUEFE(bis(x, FP::Warnt));
        const int g = x.erzeuge(a, {2, 2});
        x.ge[g].pos = {2, 2}, x.ge[g].z = GZ::Pause, x.ge[g].dauer = 9999, x.ge[g].leben = x.ge[g].maxLeben = 60;
        PRUEFE(bis(x, FP::Trifft));
        for (int t = 0; t < 10; t++) x.tick({});
        PRUEFE(x.ge[g].leben < 60 && x.ge[g].blitz > 0 && x.fallTreffer == 1);
    }
    puts("Maul: Der Stein rollt die Bahn entlang, stupst, zerbricht am Schild und unter dem Schlag. Drüberspringen geht");
    for (int h = 0; h < 4; h++)
        for (int wie = 0; wie < 4; wie++) {
            if (wie == 3 && h) continue;  // nur Runa hat einen Schild
            auto x = neu(DA::Maul, h);
            x.sp[0].leben = x.sp[0].maxLeben = 40;
            if (wie) PRUEFE(bis(x, FP::Trifft));
            x.sp[0].pos = {wie ? 2.f : 5.f, 2}, x.sp[0].blick = {0, -1};
            int stups = 0, bruch = 0;
            for (int t = 0; t < 420 && !(wie && x.fallPhase(x.dinge[0]) == FP::Ruht); t++) {
                std::array<Eingabe, 4> e{};
                V2 wo;
                const bool rollt = x.steinRollt(x.dinge[0], wo);
                const float weit = rollt ? x.sp[0].pos.z - wo.z : 99;
                if (wie == 1) e[0].hoch = weit < 2.1f && weit > -1;
                if (wie == 3) e[0].abwehr = true;
                x.tick(e);
                for (auto& q : x.ereignisse) stups += q.art == EA::Gepiekst, bruch += q.art == EA::SteinBricht;
            }
            if (wie == 0) PRUEFE(!stups && !bruch);
            if (wie == 1) PRUEFE(!stups);
            if (wie == 2) PRUEFE(stups == 1 && x.sp[0].leben >= 37);
            if (wie == 3) PRUEFE(bruch == 1 && !stups && x.sp[0].leben == 40);
        }
    {
        auto x = neu(DA::Maul, 0);
        PRUEFE(bis(x, FP::Trifft));
        x.sp[0].pos = {2, 2}, x.sp[0].blick = {0, -1};
        int bruch = 0;
        for (int t = 0; t < 120; t++) {
            std::array<Eingabe, 4> e{};
            V2 wo;
            e[0].angriff = x.steinRollt(x.dinge[0], wo) && x.sp[0].pos.z - wo.z < 2.6f && t % 8 < 3;
            x.tick(e);
            for (auto& q : x.ereignisse) bruch += q.art == EA::SteinBricht;
        }
        PRUEFE(bruch == 1);
    }
    puts("Der Stein nimmt auch Gegner mit");
    {
        auto x = neu(DA::Maul, 0);
        PRUEFE(bis(x, FP::Trifft));
        const int g = x.erzeuge(Art::Knochling, {2.2f, 2});
        x.ge[g].pos = {2.2f, 2}, x.ge[g].z = GZ::Pause, x.ge[g].dauer = 9999, x.ge[g].leben = x.ge[g].maxLeben = 60;
        for (int t = 0; t < 90; t++) x.tick({});
        PRUEFE(x.ge[g].leben < 60 && x.fallTreffer == 1);
    }
    puts("Guckguck-Rüstung: erstarrt kurz, wenn ihr Held hinsieht, und kommt sonst. Von hinten ist sie verwundbar");
    guckguck();
    puts("Computerfreunde kommen auf allen Stufen durch 4-1 und passen auf die Fallen auf");
    for (int s = 0; s < STUFEN; s++)
        for (int n = 1; n <= 4; n++) {
            Welt x;
            std::array<int, 4> h{-1, -1, -1, -1};
            for (int i = 0; i < n; i++) h[size_t(i)] = i;
            x.starteLevel(werte, LevelPlan::lade(lies("data/level-4-1.json"), "4-1"), Stufe(s), h, 5 + n);
            for (auto& p : x.sp) p.computer = true;
            int stups = 0, tritt = 0, neust = 0, weg = 0, haengt = 0, wo = 0;
            while (!x.gewonnen && !x.verloren && x.takt < 60 * 60 * 14) {
                std::array<Eingabe, 4> e{};
                for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .8f);
                x.tick(e);
                for (auto& q : x.ereignisse) stups += q.art == EA::Gepiekst && q.wert >= 0, neust += q.art == EA::Neustart;
                if (x.wegNr != weg) weg = x.wegNr, haengt = 0;
                else if (x.kampf < 0 && ++haengt > 60 * 60 && !wo) wo = weg;
            }
            tritt = x.fallTreffer;
            printf("  Stufe %d, %d Helden: %s nach %.1f min, %d-mal gepiekst, %d Gegner getroffen, %d Neustarts, x %.0f\n", s, n, x.gewonnen ? "geschafft" : "OFFEN",
                   x.takt / 3600., stups, tritt, neust, x.sp[0].pos.x);
            PRUEFE((x.gewonnen || (x.verloren && s == 3)) && !wo);
        }
    printf("Fallen: %d Prüfungen, %d Fehler\n", zahl, fehler);
    return fehler ? 1 : 0;
}
