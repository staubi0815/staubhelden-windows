// Regeltests ohne Bild. Jeder Test beschreibt gewünschtes Verhalten.
#include "../src/sim/sim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b)                                                   \
    do {                                                            \
        anzahl++;                                                   \
        if (!(b)) {                                                 \
            fehler++;                                               \
            printf("  FEHLER %s:%d  %s\n", __FILE__, __LINE__, #b); \
        }                                                           \
    } while (0)
static Werte lies() {
    std::ifstream f("data/werte.json");
    std::stringstream s;
    s << f.rdbuf();
    return Werte::lade(s.str());
}
using E4 = std::array<Eingabe, 4>;
static Welt leer(const Werte& w, std::array<int, 4> h, Stufe s = Stufe::Mittel) {
    Welt x;
    x.starte(w, s, h, 5);
    x.keinerKommt();
    x.wellenPause = 1 << 30;
    return x;
}
static void lauf(Welt& w, E4 e, int n) {
    for (int i = 0; i < n; i++) w.tick(e);
}
static int setze(Welt& w, Art a, V2 p) {
    int g = w.erzeuge(a, p);
    w.ge[g].z = GZ::Betaeubt;
    w.ge[g].dauer = 1 << 30;
    return g;
}

static Welt gelernt(const Werte& w, std::array<int, 4> h, std::array<int, 4> wahl) {
    auto x = leer(w, h);
    for (int i = 0; i < 4; i++) x.sp[i].gelernt = true, x.sp[i].wahl = wahl[i];
    return x;
}
static bool gab(const Welt& w, EA a) {
    for (auto& q : w.ereignisse)
        if (q.art == a) return true;
    return false;
}
// A so lange halten, bis der Schlag voll ist, dann loslassen und auslaufen lassen
static void auflade(Welt& w, int i, int danach = 60) {
    E4 e{};
    e[i].angriff = true;
    lauf(w, e, w.ladezeit(i) + 40);
    lauf(w, {}, danach);
}

int main() {
    Werte w = lies();
    E4 nix{};
    puts("Werte: Schreibfehler werden gemeldet");
    {
        bool f = false;
        try {
            Werte::lade("{\"helden\":{}}");
        } catch (const std::exception& e) {
            f = strstr(e.what(), "werte.json");
        }
        PRUEFE(f);
    }
    puts("Auch die stehende Wächterin wird getroffen");
    for (int wahl : {KLINGE, WAECHTER})
        for (Art a : {Art::Knochling, Art::Krieger, Art::Kobold}) {
            auto x = gelernt(w, {0, -1, -1, -1}, {wahl, 0, 0, 0});
            x.erzeuge(a, {4, 0});
            const int voll = x.sp[0].leben;
            int schlaege = 0;
            for (int i = 0; i < 600 && x.sp[0].leben == voll; i++) {
                x.sp[0].pos = {}, x.sp[0].schutz = 0;
                x.tick({});
                schlaege += gab(x, EA::Schwung);
            }
            PRUEFE(x.sp[0].leben < voll && schlaege < 4);
        }
    puts("Vier Eingaben wirken getrennt");
    {
        auto x = leer(w, {0, 1, 2, 0});
        auto a = x.sp;
        E4 e{};
        e[0].weg = {-1, 0};
        e[1].weg = {1, 0};
        e[2].weg = {0, -1};
        lauf(x, e, 30);
        PRUEFE(x.sp[0].pos.x < a[0].pos.x - 1);
        PRUEFE(x.sp[1].pos.x > a[1].pos.x + 1);
        PRUEFE(x.sp[2].pos.z < a[2].pos.z - 1);
        PRUEFE(laenge(x.sp[3].pos - a[3].pos) < .01f);
    }
    puts("Helden stehen nicht ineinander");
    {
        auto x = leer(w, {0, 1, 2, 0});
        for (auto& p : x.sp) p.pos = {0, 0};
        lauf(x, nix, 120);
        for (int i = 0; i < 4; i++)
            for (int k = i + 1; k < 4; k++) PRUEFE(laenge(x.sp[i].pos - x.sp[k].pos) > .7f);
    }
    puts("Niemand verlässt das Feld");
    {
        auto x = leer(w, {0, 1, 2, 0});
        E4 e{};
        for (auto& q : e) q.weg = {1, 1};
        lauf(x, e, 600);
        for (auto& p : x.sp) PRUEFE(p.pos.x <= FELD_X && p.pos.z <= FELD_Z);
    }
    puts("Jeder Held trifft mit dem Grundangriff");
    for (int h = 0; h < 3; h++) {
        auto x = leer(w, {h, -1, -1, -1});
        int g = setze(x, Art::Krieger, x.sp[0].pos + V2{0, h ? -4.f : -1.4f});
        int l = x.ge[g].leben;
        E4 e{};
        e[0].angriff = true;
        lauf(x, e, 6);
        lauf(x, nix, 50);
        PRUEFE(x.ge[g].leben < l);
    }
    puts("Durch Gegner kann man nicht hindurchlaufen");
    for (Art art : {Art::Knochling, Art::Krieger, Art::Zauberer}) {
        auto x = leer(w, {0, -1, -1, -1});
        x.sp[0].pos = {-4, 0};
        int g = setze(x, art, {0, 0});
        E4 e{};
        e[0].weg = {1, 0};
        float nah = 9;
        for (int i = 0; i < 240; i++) {
            x.tick(e);
            nah = std::min(nah, laenge(x.sp[0].pos - x.ge[g].pos));
        }
        PRUEFE(nah > .7f);
        PRUEFE(x.sp[0].pos.x < x.ge[g].pos.x);
    }
    puts("Rolle führt durch Gegner hindurch, danach wieder getrennt");
    {
        auto x = leer(w, {2, -1, -1, -1});
        x.sp[0].pos = {-1.5f, 0};
        int g = setze(x, Art::Krieger, {0, 0});
        E4 e{};
        e[0].weg = {1, 0};
        e[0].sprung = true;
        lauf(x, e, 40);
        PRUEFE(x.sp[0].pos.x > x.ge[g].pos.x);
        PRUEFE(laenge(x.sp[0].pos - x.ge[g].pos) > .7f);
    }
    puts("Ohne Stick dreht sich der Schlag sofort zum nächsten Gegner");
    {
        auto x = leer(w, {0, -1, -1, -1});
        int g = setze(x, Art::Krieger, x.sp[0].pos + V2{1.6f, .2f});
        int l = x.ge[g].leben;
        x.sp[0].blick = {0, -1};
        E4 e{};
        e[0].angriff = true;
        lauf(x, e, 2);
        PRUEFE(x.sp[0].blick.x > .9f);
        lauf(x, nix, 14);
        PRUEFE(x.ge[g].leben < l);
    }
    puts("Früh gedrückter Folgeschlag wird gemerkt: drei Schläge am Stück");
    {
        auto x = leer(w, {0, -1, -1, -1});
        setze(x, Art::Krieger, x.sp[0].pos + V2{0, -1.4f});
        int groesste = 0, luecke = 0;
        for (int t = 0; t < 75; t++) {
            E4 e{};
            e[0].angriff = t % 9 < 4;
            x.tick(e);
            groesste = std::max(groesste, x.sp[0].kombo);
            luecke += t < 45 && x.sp[0].z == SZ::Frei;
        }
        PRUEFE(groesste == 3);
        PRUEFE(luecke <= 2);
    }
    puts("Spezial: meldet sich bereit, trifft rundum, endet in Blickrichtung");
    {
        auto x = leer(w, {0, -1, -1, -1});
        auto& p = x.sp[0];
        p.energie = 49;
        E4 x1{};
        x1[0].spezial = true;
        x.takt = 1;
        x.tick(x1);
        bool leerMeldung = false, bereit = false;
        for (auto& q : x.ereignisse) leerMeldung |= q.art == EA::Leer;
        PRUEFE(leerMeldung && p.z == SZ::Frei);
        for (int i = 0; i < 40; i++) {
            x.tick(nix);
            for (auto& q : x.ereignisse) bereit |= q.art == EA::Bereit;
        }
        PRUEFE(bereit);
        int a = setze(x, Art::Krieger, p.pos + V2{2, 0}), b = setze(x, Art::Krieger, p.pos + V2{-2, 0});
        int la = x.ge[a].leben, lb = x.ge[b].leben;
        p.blick = {0, -1};
        x.tick(x1);
        PRUEFE(p.z == SZ::Spezial);
        V2 start = p.pos;
        lauf(x, nix, 60);
        PRUEFE(p.z == SZ::Frei && p.blick.z < -.95f);
        PRUEFE(laenge(p.pos - start) < .3f);
        PRUEFE(x.ge[a].leben < la && x.ge[b].leben < lb);
    }
    puts("X geht immer: mitten im Schlag, im Taumeln, hinter dem Schild, nach der Rolle");
    for (int h = 0; h < HELDEN; h++)
        for (SZ z : {SZ::Angriff, SZ::Getroffen, SZ::Schild, SZ::Rolle}) {
            if (z == SZ::Schild && h != int(Held::Ritter)) continue;
            auto x = leer(w, {h, -1, -1, -1});
            auto& p = x.sp[0];
            p.energie = 100, p.z = z, p.t = 1, p.rolle = {1, 0};
            E4 e{};
            e[0].abwehr = z == SZ::Schild;
            for (int t = 0; t < 3; t++) e[0].spezial = true, x.tick(e);  // nur ganz kurz angetippt
            e[0].spezial = false;
            int wann = 3;
            const SZ will = h == int(Held::Klapper) ? SZ::Kegeln : SZ::Spezial;
            for (; wann < 40 && p.z != will; wann++) x.tick(e);
            PRUEFE(p.z == will && wann <= (z == SZ::Rolle ? 10 : 3));
            PRUEFE(p.energie >= 50 && p.energie < 60);
            lauf(x, nix, 70);
            PRUEFE(p.energie >= 50);  // nur einmal ausgelöst
        }
    puts("Aufladen: volles Halten gibt einen Kraftschlag, zu frühes Loslassen nicht");
    for (int h : {0, 1, 2}) {
        auto x = leer(w, {h, -1, -1, -1});
        int g = setze(x, Art::Krieger, x.sp[0].pos + V2{0, h ? -4.f : -1.4f});
        x.ge[g].leben = 500;
        x.ge[g].dauer = 1 << 30;
        E4 e{};
        e[0].angriff = true;
        lauf(x, e, 30);
        lauf(x, nix, 60);
        int kurz = 500 - x.ge[g].leben, v = x.ge[g].leben;
        bool voll = false;
        for (int t = 0; t < 100; t++) {
            x.tick(e);
            voll |= gab(x, EA::Voll);
        }
        lauf(x, nix, 60);
        PRUEFE(voll && kurz > 0 && v - x.ge[g].leben > kurz * 2);
    }
    puts("Runas drei Richtungen: Klinge rundum, Hammer betäubt, Speer trifft die ganze Reihe");
    for (int r = 0; r < 3; r++) {
        auto x = gelernt(w, {0, -1, -1, -1}, {r, 0, 0, 0});
        V2 p = x.sp[0].pos = {0, 0};
        x.sp[0].blick = {0, -1};
        int v = x.erzeuge(Art::Krieger, p + V2{0, -1.8f}), w2 = x.erzeuge(Art::Krieger, p + V2{0, -4.2f}),
            h = x.erzeuge(Art::Krieger, p + V2{0, 2.4f});
        for (int g : {v, w2, h}) x.ge[g].leben = 500, x.ge[g].z = GZ::Pause, x.ge[g].dauer = 1 << 30;
        x.sp[0].voll = true;
        x.sp[0].z = SZ::Angriff;
        x.sp[0].t = 0;
        lauf(x, nix, 30);
        PRUEFE(x.ge[v].leben < 500);
        PRUEFE((x.ge[h].leben < 500) == (r == KLINGE));
        PRUEFE((x.ge[w2].leben < 500) != (r == KLINGE));
        PRUEFE((x.ge[v].z == GZ::Betaeubt) == (r == HAMMER));
    }
    puts("Pimms drei Richtungen: Feuer brennt nach, Eis friert ein, Licht heilt");
    {
        auto x = gelernt(w, {1, 0, -1, -1}, {FEUER, 0, 0, 0});
        x.sp[0].pos = {0, 4}, x.sp[1].pos = {6, 4};
        int g = setze(x, Art::Krieger, {0, 0}), l = x.ge[g].leben;
        E4 e{};
        e[0].angriff = true;
        x.tick(e);
        lauf(x, nix, 40);
        int direkt = l - x.ge[g].leben;
        lauf(x, nix, 200);
        PRUEFE(direkt >= 2 && l - x.ge[g].leben >= direkt + 2 && x.ge[g].brand == 0);
        x.ge[g].leben = 500;
        x.sp[0].wahl = EIS;
        bool eis = false;
        for (int t = 0; t < 130; t++) {
            e[0].angriff = t % 40 < 3;
            x.tick(e);
            eis |= x.ge[g].eis > 0;
        }
        PRUEFE(eis);
        x.ge[g].leben = 500;
        x.sp[0].wahl = LICHT;
        x.sp[1].leben = 5;
        for (int t = 0; t < 40 * int(w.k.licht_treffer) + 60; t++) {
            e[0].angriff = t % 40 < 3;
            x.tick(e);
        }
        PRUEFE(x.sp[1].leben == 6 && x.sp[0].geheilt == 1);
        x.sp[1].pos = {1.5f, 4};
        auflade(x, 0);
        PRUEFE(x.sp[1].leben >= 6 + int(w.k.licht_heilt));
    }
    puts("Schutzkuppel wandert mit, schluckt Geschosse und mindert Schaden auch für Freunde");
    {
        auto x = leer(w, {1, 2, -1, -1});
        x.sp[0].pos = {0, 0}, x.sp[1].pos = {1, 0};
        E4 e{};
        e[0].abwehr = true;
        lauf(x, e, 10);
        PRUEFE(x.zo[0].lebt && x.zo[0].art == ZA::Kuppel && x.sp[0].abwehrPause > 100);
        x.gs[0] = Geschoss{true, GA::Feind, {4, 0}, {-5, 0}, 200, 2, 0, 0};
        int l = x.sp[1].leben;
        e[0].weg = {.3f, 0};
        lauf(x, e, 60);
        PRUEFE(!x.gs[0].lebt && x.sp[1].leben == l && laenge(x.zo[0].pos - x.sp[0].pos) < .1f);
    }
    puts("Finn wirft: der Punkt am Boden stimmt, Helden bleiben heil");
    {
        auto x = leer(w, {2, 0, -1, -1});
        x.sp[0].pos = {0, 4}, x.sp[1].pos = {1, -1};
        int g = setze(x, Art::Krieger, {0, -1}), l = x.ge[g].leben, l0 = x.sp[1].leben;
        E4 e{};
        e[0].abwehr = e[0].fix = true;  // anvisiert sitzt der Punkt auf ihm
        lauf(x, e, 2);
        e[0].fix = false;
        lauf(x, e, 18);
        PRUEFE(x.sp[0].z == SZ::Wurf && laenge(x.wurfZiel(0) - x.ge[g].pos) < .3f && x.ge[g].leben == l);
        V2 z = x.wurfZiel(0);
        bool knall = false, richtig = false;
        for (int t = 0; t < 70; t++) {
            x.tick(nix);
            for (auto& q : x.ereignisse)
                if (q.art == EA::Explosion) knall = true, richtig = laenge(q.pos - z) < .05f;
        }
        PRUEFE(knall && richtig && x.ge[g].leben < l && x.sp[1].leben == l0 && x.sp[0].abwehrPause > 0);
        x.sp[0].abwehrPause = 0, x.sp[0].anvisiert = -1;  // ohne Ziel verschiebt der Stick den Landepunkt, aber nicht zu weit
        e[0].weg = {1, 0};
        lauf(x, e, 200);
        PRUEFE(laenge(x.wurfZiel(0) - x.sp[0].pos) <= w.k.wurf_weite + .1f && x.wurfZiel(0).x > 5);
    }
    puts("Finns drei Richtungen: Scharfschütze markiert, Netz hält fest und liegt als Falle, Bombe splittert");
    {
        auto x = gelernt(w, {2, 0, -1, -1}, {SCHARF, 0, 0, 0});
        x.sp[0].pos = {0, 4}, x.sp[1].pos = {8, 4};
        int g = setze(x, Art::Krieger, {0, 0});
        x.ge[g].leben = 500;
        auflade(x, 0);
        PRUEFE(x.ge[g].markiert > 0 && x.ge[g].markVon == 0);
        x = gelernt(w, {2, -1, -1, -1}, {NETZ, 0, 0, 0});
        x.sp[0].pos = {0, 4};
        E4 e{};
        for (int n = 0; n < 5; n++) {
            x.sp[0].abwehrPause = 0;
            x.sp[0].pos = {-8.f + n * 3, 4};
            e[0].abwehr = true;
            lauf(x, e, 4);
            lauf(x, nix, 60);
        }
        int n = 0;
        for (auto& f : x.fa) n += f.lebt;
        PRUEFE(n == NETZE_JE);
        V2 da;
        for (auto& f : x.fa)
            if (f.lebt) da = f.pos;
        g = x.erzeuge(Art::Knochling, da);
        x.ge[g].z = GZ::Laeuft;
        lauf(x, nix, 3);
        PRUEFE(x.ge[g].netz > 0 && x.ge[g].z == GZ::Betaeubt);
        x = gelernt(w, {2, -1, -1, -1}, {BOMBE, 0, 0, 0});
        int knalle = 0;
        e[0].abwehr = true;
        lauf(x, e, 4);
        for (int t = 0; t < 90; t++) {
            x.tick(nix);
            for (auto& q : x.ereignisse) knalle += q.art == EA::Explosion;
        }
        PRUEFE(knalle == 4);
    }
    puts("Anvisieren: bleibt am Gegner, Blick folgt, springt nach dem Sieg weiter, zweimal drücken schaltet aus");
    for (int h : {0, 1, 2}) {
        auto x = leer(w, {h, -1, -1, -1});
        x.sp[0].pos = {0, 3};
        int a = setze(x, Art::Krieger, {0, -1}), b = setze(x, Art::Krieger, {5, -3});
        E4 e{};
        e[0].fix = true;
        x.tick(e);
        PRUEFE(x.sp[0].anvisiert == a);
        e[0].fix = false;
        e[0].weg = {-1, 0};
        lauf(x, e, 40);
        PRUEFE(x.sp[0].pos.x < -1.5f && punkt(x.sp[0].blick, norm(x.ge[a].pos - x.sp[0].pos)) > .99f);
        e[0].weg = {};
        e[0].naechster = true;
        x.tick(e);
        PRUEFE(x.sp[0].anvisiert == b);
        e[0].naechster = false;
        x.tick(e);
        x.ge[b].lebt = false;
        x.tick(e);
        PRUEFE(x.sp[0].anvisiert == a);
        e[0].fix = true;
        x.tick(e);
        PRUEFE(x.sp[0].anvisiert == -1);
    }
    puts("Aufgeladen: Pimms Kugel platzt bei jedem Element, Finn schießt drei Pfeile oder einen dicken, Tamos Totem rollt durch alle hindurch");
    for (int h : {1, 2, 3})
        for (int wahl = -1; wahl < 3; wahl++) {
            auto x = leer(w, {h, -1, -1, -1});
            if (wahl >= 0) x.sp[0].gelernt = true, x.sp[0].wahl = wahl;
            x.sp[0].pos = {0, 5}, x.sp[0].blick = {0, -1};
            const int a = setze(x, Art::Krieger, {0, 0}), b = setze(x, Art::Krieger, {.9f, -1.2f}), c = setze(x, Art::Krieger, {0, -2.6f});
            for (int g : {a, b, c}) x.ge[g].leben = 500, x.ge[g].z = GZ::Betaeubt, x.ge[g].dauer = 9999;
            E4 e{};
            int knall = 0, kraft = 0, pfeile = 0, rollt = 0;
            float quer = 0;
            for (int t = 0; t < 180; t++) {
                e[0].angriff = t < 60;
                x.tick(e);
                int n = 0;
                for (auto& s : x.gs)
                    if (s.lebt && s.besitzer == 0) n++, rollt += s.rollt, quer = std::max(quer, fabsf(s.pos.x));
                pfeile = std::max(pfeile, n);
                for (auto& q : x.ereignisse) knall += q.art == EA::Explosion, kraft += q.art == EA::Kraftschlag;
            }
            const int da = 500 - x.ge[a].leben, db = 500 - x.ge[b].leben, dc = 500 - x.ge[c].leben;
            const bool scharf = h == 2 && wahl == SCHARF;
            PRUEFE(kraft == 1 && da > 0);
            if (h == 1) PRUEFE(knall == 1 && db > 0 && quer < .05f);
            if (h == 2) PRUEFE(pfeile == (scharf ? 1 : 3) && dc > 0 && (scharf ? quer < .05f : quer > .5f));
            if (h == 3) PRUEFE(rollt > 30 && dc > 0 && quer < .05f);
        }
    puts("Anvisieren gehalten: bleibt beim selben Gegner, auch wenn andere näher kommen, und endet beim Loslassen");
    for (int h : {0, 1, 2, 3, 4}) {
        auto x = leer(w, {h, -1, -1, -1});
        x.sp[0].pos = {0, 3};
        int a = setze(x, Art::Krieger, {0, -1});
        E4 e{};
        e[0].fix = true;
        x.tick(e);
        PRUEFE(x.sp[0].anvisiert == a);
        int b = setze(x, Art::Krieger, {1, 2});
        bool bleibt = true, schaut = true;
        for (int t = 0; t < 300; t++) {
            e[0].weg = {t / 40 % 2 ? 1.f : -1.f, 0}, e[0].angriff = t % 30 < 3, e[0].renn = t % 90 < 4, e[0].hoch = t % 70 < 5;
            x.ge[a].leben = x.ge[b].leben = 500, x.sp[0].leben = x.sp[0].maxLeben, x.ge[a].pos = {0, -1};
            x.tick(e);
            bleibt &= x.sp[0].anvisiert == a;
            const auto& p = x.sp[0];
            if (p.z != SZ::Getroffen) schaut &= punkt(p.blick, norm(x.ge[a].pos - p.pos)) > .97f;
            if (!schaut && bleibt) printf("    Held %d schaut weg, Takt %d, Zustand %d\n", h, t, int(p.z)), bleibt = false;  // auch beim Rennen, Rollen, Springen
        }
        PRUEFE(bleibt && schaut);
        x.ge[a].lebt = false;
        x.tick(e);
        PRUEFE(x.sp[0].anvisiert == b);
        e[0].fix = false;
        x.tick(e);
        PRUEFE(x.sp[0].anvisiert == -1);
    }
    puts("Alle Schüsse der Helden fliegen schnurgerade, anvisiert genau auf den Gegner zu");
    for (int h : {1, 2})
        for (int fix = 0; fix < 2; fix++)
            for (int voll = 0; voll < 2; voll++) {
                auto x = leer(w, {h, -1, -1, -1});
                x.sp[0].pos = {0, 3}, x.sp[0].blick = {0, -1};
                if (h == 2) x.sp[0].gelernt = true, x.sp[0].wahl = SCHARF;  // der Fächer steht oben
                int g = setze(x, Art::Krieger, {fix ? 3.f : 2.4f, -1.5f});
                E4 e{};
                V2 richtung;
                bool flog = false, gerade = true;
                const V2 hin = norm(x.ge[g].pos - x.sp[0].pos);
                for (int t = 0; t < 150; t++) {
                    e[0].fix = fix, e[0].angriff = voll ? t < 90 : t < 3;
                    x.ge[g].leben = 500, x.ge[g].pos = {fix ? 3.f : 2.4f, -1.5f};
                    x.tick(e);
                    for (auto& s : x.gs)
                        if (s.lebt && s.art != GA::Feind) {
                            if (!flog) flog = true, richtung = norm(s.v);
                            gerade &= punkt(norm(s.v), richtung) > .9999f;
                            if (fix) gerade &= punkt(norm(s.v), hin) > .995f;
                            else gerade &= std::fabs(s.pos.x) < .1f;  // schaut nach oben, der Gegner steht daneben
                        }
                }
                PRUEFE(flog && gerade);
            }
    puts("Rechter Stick zielt frei, Y rennt weiter und ist schneller");
    {
        auto x = leer(w, {2, 2, -1, -1});
        x.sp[0].pos = {-10, -4}, x.sp[1].pos = {-10, 4};
        E4 e{};
        e[0].ziel = {0, 1};
        e[0].weg = {1, 0};
        lauf(x, e, 10);
        PRUEFE(x.sp[0].blick.z > .99f);
        x.sp[0].pos = {-10, -4}, x.sp[1].pos = {-10, 4};
        e[0].ziel = {};
        e[1].weg = {1, 0};
        e[0].sprung = true;
        lauf(x, e, 30);
        float a = x.sp[0].pos.x, b = x.sp[1].pos.x;
        lauf(x, e, 60);
        PRUEFE(x.sp[0].rennt && x.sp[0].pos.x - a > (x.sp[1].pos.x - b) * 1.3f);
    }
    puts("Runas Ansturm schiebt kleine Gegner beiseite, Schildstoß betäubt");
    {
        auto x = leer(w, {0, -1, -1, -1});
        x.sp[0].pos = {0, 0};
        int g = x.erzeuge(Art::Knochling, {1.6f, .1f});
        x.ge[g].z = GZ::Pause, x.ge[g].dauer = 1 << 30;
        E4 e{};
        e[0].weg = {1, 0};
        e[0].sprung = true;
        lauf(x, e, 15);
        PRUEFE(x.sp[0].pos.x > 2 && std::abs(x.ge[g].pos.z) > .5f);
        x = leer(w, {0, -1, -1, -1});
        g = x.erzeuge(Art::Krieger, x.sp[0].pos + V2{0, -1.6f});
        x.ge[g].z = GZ::Pause, x.ge[g].dauer = 1 << 30;
        e = {};
        e[0].abwehr = true;
        lauf(x, e, 5);
        e[0].angriff = true;
        lauf(x, e, 10);
        PRUEFE(x.ge[g].z == GZ::Betaeubt && x.ge[g].leben < x.ge[g].maxLeben);
    }
    puts("Schild: schützt Freunde dahinter und wirft Geschosse zurück");
    {
        auto x = leer(w, {0, 1, -1, -1});
        x.sp[0].pos = {0, 0}, x.sp[1].pos = {0, 1.4f};
        x.sp[0].blick = {0, -1};
        int g = x.erzeuge(Art::Zauberer, {0, -6});
        x.ge[g].z = GZ::Pause, x.ge[g].dauer = 1 << 30;
        x.gs[0] = Geschoss{true, GA::Feind, {0, -3}, {0, -0.01f}, 300, 1, g, 0};
        x.gs[0].v = {0, 5.5f};
        E4 e{};
        e[0].abwehr = true;
        int l = x.ge[g].leben;
        lauf(x, e, 120);
        PRUEFE(x.ge[g].leben < l || !x.ge[g].lebt);
        x.sp[1].pos = {.4f, 1.3f};
        g = x.erzeuge(Art::Knochling, {.6f, 2.3f});
        int l1 = x.sp[1].leben;
        lauf(x, e, 150);
        PRUEFE(x.sp[1].leben == l1);
    }
    puts("Fünf Kombis: Vorbereitung des einen, Treffer des anderen");
    {
        struct K {
            Ko ko;
            int held, wahl;
            std::function<void(Gegner&)> vor;
        };
        const K liste[] = {
            {Ko::Splittern, 0, KLINGE, [](Gegner& g) { g.eis = 100; }},
            {Ko::Dampf, 1, FEUER, [](Gegner& g) { g.eis = 100; }},
            {Ko::Volltreffer, 2, SCHARF, [](Gegner& g) { g.netz = 100; }},
            {Ko::Funkenflug, 0, KLINGE, [](Gegner& g) { g.brand = 100; }},
            {Ko::Feuerball, 2, BOMBE, [](Gegner& g) { g.brand = 100; }},
        };
        for (auto& k : liste) {
            int ohne = 0;
            for (int mit = 0; mit < 2; mit++) {
                auto x = gelernt(w, {k.held, 1, -1, -1}, {k.wahl, 0, 0, 0});
                x.sp[0].pos = {0, 4}, x.sp[1].pos = {9, 4};
                int g = x.erzeuge(Art::Krieger, {0, k.held ? 0 : 2.6f});
                x.ge[g].leben = 500, x.ge[g].z = GZ::Pause, x.ge[g].dauer = 1 << 30;
                if (mit) k.vor(x.ge[g]);
                x.ge[g].brandVon = x.ge[g].haltVon = 1;
                E4 e{};
                (k.ko == Ko::Feuerball ? e[0].abwehr : e[0].angriff) = true;
                lauf(x, e, 3);
                int groesster = 0;
                bool kombi = false;
                for (int t = 0; t < 55; t++) {
                    int v = x.ge[g].leben;
                    x.tick(nix);
                    for (auto& q : x.ereignisse) kombi |= q.art == EA::Kombi && Ko(int(q.wert)) == k.ko;
                    groesster = std::max(groesster, v - x.ge[g].leben);
                }
                if (!mit)
                    ohne = groesster;
                else {
                    PRUEFE(kombi && groesster > ohne);
                    PRUEFE(x.sp[0].kombis == 1 && x.sp[1].kombis == 1);
                }
                PRUEFE(mit || !kombi);
            }
        }
    }
    puts("Besiegte Gegner werden zu Staub");
    {
        auto x = leer(w, {0, -1, -1, -1});
        int g = setze(x, Art::Knochling, x.sp[0].pos + V2{0, -1.2f});
        x.ge[g].leben = 1;
        bool staub = false;
        E4 e{};
        e[0].angriff = true;
        for (int i = 0; i < 30; i++) {
            x.tick(e);
            for (auto& q : x.ereignisse) staub |= q.art == EA::Staub;
        }
        PRUEFE(staub && !x.ge[g].lebt);
    }
    puts("Schild hält von vorn, nicht von hinten");
    for (int hinten = 0; hinten < 2; hinten++) {
        auto x = leer(w, {0, -1, -1, -1});
        int g = x.erzeuge(Art::Knochling, x.sp[0].pos + V2{0, hinten ? 1.f : -1.f});
        int l = x.sp[0].leben;
        E4 e{};
        e[0].abwehr = true;
        bool block = false;
        for (int i = 0; i < 160; i++) {
            e[0].ziel = {0, -1};  // schaut fest nach oben
            x.tick(e);
            for (auto& q : x.ereignisse) block |= q.art == EA::Block || q.art == EA::PerfekterBlock;
        }
        (void)g;
        PRUEFE(hinten ? x.sp[0].leben < l : (x.sp[0].leben == l && block));
    }
    puts("Rechtzeitiger Block betäubt den Angreifer");
    {
        auto x = leer(w, {0, -1, -1, -1});
        int g = x.erzeuge(Art::Knochling, x.sp[0].pos + V2{0, -1.f});
        E4 e{};
        bool ok = false;
        for (int i = 0; i < 200 && !ok; i++) {
            e[0].abwehr = x.ge[g].z == GZ::Ansage && x.ge[g].t > x.ge[g].dauer - 8;
            x.tick(e);
            ok = x.ge[g].z == GZ::Betaeubt && x.ge[g].dauer > 100;
        }
        PRUEFE(ok);
    }
    puts("Rolle macht kurz unverwundbar, Magier springt");
    {
        auto x = leer(w, {2, 1, -1, -1});
        E4 e{};
        e[0].sprung = e[1].sprung = true;
        e[0].weg = {-1, 0};
        e[1].weg = {1, 0};
        float m = x.sp[1].pos.x;
        x.tick(e);
        PRUEFE(x.sp[1].pos.x > m + 3);
        lauf(x, e, 3);
        PRUEFE(x.sp[0].z == SZ::Rolle && x.sp[0].schutz > 0);
    }
    puts("Zauberkreis heilt Freunde und verstärkt Pfeile");
    {
        auto x = leer(w, {1, 2, -1, -1});
        x.sp[0].pos = {0, 0};
        x.sp[1].pos = {0, 2};
        x.sp[1].leben = 4;
        x.sp[0].energie = 100;
        E4 e{};
        e[0].spezial = true;
        lauf(x, e, 200);
        PRUEFE(x.sp[1].leben > 4);
        int g = setze(x, Art::Krieger, {0, -3});
        int l = x.ge[g].leben;
        x.sp[1].blick = {0, -1};
        E4 a{};
        a[1].angriff = true;
        lauf(x, a, 4);
        lauf(x, nix, 60);
        int mit = l - x.ge[g].leben;
        PRUEFE(mit > w.held[2].schaden * 1.5f * 1.2f);
        PRUEFE(x.ge[g].frost > 0);
    }
    puts("Mitspieler nehmen keinen Schaden voneinander");
    {
        auto x = leer(w, {0, 1, 2, 0});
        for (int i = 0; i < 4; i++) x.sp[i].pos = {i * .8f, 0};
        E4 e{};
        for (int t = 0; t < 600; t++) {
            for (auto& q : e) {
                q.angriff = t % 20 < 10;
                q.spezial = t % 60 == 0;
            }
            x.tick(e);
        }
        for (auto& p : x.sp) PRUEFE(p.leben == p.maxLeben);
    }
    puts("Blase: Berühren reicht nicht, Y halten füllt den Ring, loslassen lässt ihn sinken");
    {
        auto x = leer(w, {0, 1, 2, -1});
        x.sp[0].leben = 0;
        x.sp[0].z = SZ::Blase;
        x.sp[0].t = 0;
        x.sp[0].pos = {5, 0};
        x.sp[1].pos = {3.8f, 0};
        x.sp[2].pos = {-8, 0};
        int g = x.erzeuge(Art::Knochling, {5, 1.2f});
        x.ge[g].z = GZ::Pause, x.ge[g].dauer = 1 << 30;
        lauf(x, nix, 120);
        PRUEFE(x.sp[0].z == SZ::Blase && x.rettbar(1) == 0 && x.rettbar(2) == -1);
        E4 e{};
        e[1].sprung = e[2].sprung = true;
        lauf(x, e, int(x.rettzeit(1) / 2));
        float r = x.sp[0].rettung;
        PRUEFE(r > .4f && r < .6f && x.sp[1].rettet == 0 && x.sp[2].rettet == -1);
        lauf(x, nix, 15);
        PRUEFE(x.sp[0].rettung < r && x.sp[0].rettung > 0);
        bool platzt = false;
        for (int t = 0; t < int(w.k.retten) + 5 && !platzt; t++) {
            x.tick(e);
            for (auto& q : x.ereignisse) platzt |= q.art == EA::Befreit && q.wert == 0 && q.nach.x == 1;
        }
        PRUEFE(platzt && x.sp[0].z != SZ::Blase && x.sp[0].leben == x.sp[0].maxLeben / 2 && x.sp[1].befreit == 1);
        lauf(x, nix, 10);
        PRUEFE(laenge(x.ge[g].pos - x.sp[0].pos) > 1.6f);
    }
    puts("Befreien geht weiter, auch wenn eine zweite Blase näher treibt");
    {
        auto x = leer(w, {0, 1, 2, -1});
        for (int i : {0, 2}) x.sp[size_t(i)].leben = 0, x.sp[size_t(i)].z = SZ::Blase, x.sp[size_t(i)].t = 0;
        x.sp[0].pos = {5, 0}, x.sp[1].pos = {3.8f, 0}, x.sp[2].pos = {-8, 0};
        E4 e{};
        e[1].sprung = true;
        lauf(x, e, 40);
        PRUEFE(x.sp[1].rettet == 0);
        bool platzt = false;
        for (int t = 0; t < int(w.k.retten) + 5 && !platzt; t++) {
            x.sp[2].pos = x.sp[1].pos + V2{-.7f, 0};
            x.tick(e);
            for (auto& q : x.ereignisse) platzt |= q.art == EA::Befreit && q.wert == 0;
        }
        PRUEFE(platzt && x.sp[2].z == SZ::Blase);
    }
    puts("Ein Treffer im Kraftschlag schenkt keinen zweiten");
    {
        auto x = leer(w, {0, -1, -1, -1});
        x.sp[0].voll = true, x.sp[0].z = SZ::Angriff, x.sp[0].t = 0;
        for (int t = 0; t < 30 && x.sp[0].z != SZ::Getroffen; t++) x.sp[0].schutz = 0, x.schmerzTest(0, 5, x.sp[0].pos + V2{1, 0}, -1);
        PRUEFE(x.sp[0].z == SZ::Getroffen && !x.sp[0].voll);
    }
    puts("Pimm befreit schneller");
    {
        auto x = leer(w, {0, 1, -1, -1});
        PRUEFE(x.rettzeit(1) < x.rettzeit(0) * .75f);
    }
    puts("Treffer unterbricht das Befreien");
    {
        auto x = leer(w, {0, 1, -1, -1});
        x.sp[0].leben = 0, x.sp[0].z = SZ::Blase, x.sp[0].pos = {5, 0};
        x.sp[1].pos = {3.8f, 0};
        E4 e{};
        e[1].angriff = true;
        lauf(x, e, 10);
        PRUEFE(x.sp[1].rettet == -1 && x.sp[0].rettung == 0);  // A bleibt Angriff
        lauf(x, nix, 60);
        e = {};
        e[1].sprung = true;
        lauf(x, e, 10);
        PRUEFE(x.sp[1].rettet == 0);
        x.gs[0] = Geschoss{true, GA::Feind, {3.8f, .5f}, {0, -1}, 100, 1, 0, 0};
        lauf(x, e, 10);
        PRUEFE(x.sp[1].z == SZ::Getroffen && x.sp[1].rettet == -1 && x.sp[0].z == SZ::Blase);
    }
    puts("Mit R zum Freund rennen und dort Y drücken: hilft, R allein nicht");
    {
        auto x = leer(w, {0, 0, -1, -1});
        x.sp[0].leben = 0, x.sp[0].z = SZ::Blase, x.sp[0].pos = {5, 0};
        x.sp[1].pos = {-2, 0};
        E4 e{};
        e[1].renn = true, e[1].weg = {1, 0};
        lauf(x, e, 60);
        PRUEFE(x.sp[1].rennt);
        x.sp[1].pos = {3.8f, 0}, x.sp[1].z = SZ::Frei;
        e[1].weg = {};
        lauf(x, e, 10);
        PRUEFE(x.sp[1].rettet == -1 && x.sp[0].rettung == 0);
        e[1].sprung = true;
        lauf(x, e, 10);
        PRUEFE(x.sp[1].rettet == 0);
        lauf(x, e, 120);
        PRUEFE(x.sp[0].z != SZ::Blase);
    }
    puts("Mit R springt man sofort");
    {
        auto x = leer(w, {0, -1, -1, -1});
        E4 e{};
        e[0].renn = true, e[0].weg = {1, 0};
        lauf(x, e, 3);
        PRUEFE(x.sp[0].z == SZ::Rolle);
    }
    puts("Alle in Blasen: Welle beginnt neu, Spiel geht weiter");
    {
        auto x = leer(w, {0, 1, -1, -1});
        x.welle = 2;
        for (int i = 0; i < 2; i++) {
            x.sp[i].leben = 0;
            x.sp[i].z = SZ::Blase;
            x.sp[i].t = 0;
            x.sp[i].pos = {i * 9.f, 0};
        }
        lauf(x, nix, 130);
        PRUEFE(x.versuche == 1 && x.welle == 2 && x.sp[0].leben == x.sp[0].maxLeben);
    }
    puts("Mehr Spieler und höhere Stufe bringen mehr Gegner");
    {
        Welt a, b, c;
        a.starte(w, Stufe::Leicht, {0, -1, -1, -1}, 1);
        b.starte(w, Stufe::Schwer, {0, -1, -1, -1}, 1);
        c.starte(w, Stufe::Leicht, {0, 1, 2, 0}, 1);
        PRUEFE(a.kommenNoch().size() < b.kommenNoch().size());
        PRUEFE(a.kommenNoch().size() < c.kommenNoch().size());
    }
    puts("Steuerkreuz lernt um, aber nur in Ruhe");
    {
        auto x = gelernt(w, {0, 2, -1, -1}, {0, 0, 0, 0});
        E4 e{};
        e[0].kreuz = 2, e[1].kreuz = 3;
        lauf(x, e, 2);
        PRUEFE(x.sp[0].wahl == 1 && x.sp[1].wahl == 0);
        setze(x, Art::Krieger, {9, -6});
        e[0].kreuz = 0;
        lauf(x, e, 2);
        PRUEFE(x.sp[0].wahl == 1);
        auto y = leer(w, {0, -1, -1, -1});  // vor dem ersten Aufstieg gibt es noch keine Richtung
        lauf(y, e, 2);
        PRUEFE(y.sp[0].wahl == 0);
    }
    puts("Herzleiste voll: alle gesund, Blase befreit, ein Herz mehr, und der Kampf läuft weiter");
    {
        auto x = leer(w, {0, 1, 2, -1});
        x.sp[0].leben = 1;
        x.sp[1].leben = 0, x.sp[1].z = SZ::Blase;
        int m = x.sp[1].maxLeben;
        x.teamPunkte = x.teamZiel();
        x.tick(nix);
        PRUEFE(x.teamStufe == 2 && x.offen == 0);
        for (int i = 0; i < 3; i++) PRUEFE(x.sp[i].gelernt && x.sp[i].wahl == 0);  // beim ersten Mal ist die Waffe dabei
        PRUEFE(x.sp[1].z != SZ::Blase && x.sp[1].maxLeben == m + w.auf.herz);
        for (int i = 0; i < 3; i++) PRUEFE(x.sp[i].leben == x.sp[i].maxLeben);
        x.wellenPause = 0;
        bool haelt = false;
        for (int t = 0; t < 200; t++) x.tick(nix), haelt |= x.wahlZeit > 0;
        PRUEFE(!haelt && x.welle >= 1);
    }
    puts("Teampunkte: vier Spieler steigen nicht schneller auf als einer");
    {
        auto f = [&](std::array<int, 4> h, int n) {
            auto x = leer(w, h);
            for (int k = 0; k < n; k++) {
                int g = setze(x, Art::Knochling, x.sp[0].pos + V2{0, -1.2f});
                x.ge[g].leben = 1;
                E4 e{};
                e[0].angriff = true;
                x.tick(e);
                lauf(x, nix, 60);
            }
            return x.teamPunkte;
        };
        float a = f({0, -1, -1, -1}, 1), b = f({0, 0, 0, 0}, 4);
        PRUEFE(a > 0 && std::abs(4 * a - b * w.mehrAnzahl[3]) < .01f);
    }
    puts("Was Helden lernen: sechs verschiedene Dinge je Held, der Reihe nach, und nur im Abenteuer");
    {
        for (int h = 0; h < HELDEN; h++) {
            auto x = leer(w, {h, -1, -1, -1});
            for (int n = 0; n <= LERNEN; n++) {
                x.sp[0].lernt = n;
                for (int m = 0; m < LERNEN; m++) PRUEFE(x.kann(0, LERNT[h][m]) == (m < n));
                PRUEFE(std::fabs(x.ladKraft(0) - (1 + w.k.lern_kraft * float(n))) < .001f);
            }
            x.spiel.art = SA::Rollen;  // in den Minispielen sind alle gleich
            PRUEFE(!x.kann(0, LERNT[h][0]));
        }
        for (int n = 1; n < LERNEN; n++) PRUEFE(std::string(LERN_NACH[n - 1]) < LERN_NACH[n]);
    }
    puts("Gelerntes wirkt im Abenteuer: Hülle, Echo und Rückenwind kommen und gehen. Die Gegner wachsen genau einmal mit");
    {
        std::stringstream t;
        t << std::ifstream("data/level-4-4.json").rdbuf();
        const auto p44 = LevelPlan::lade(t.str(), "level-4-4.json");
        for (int h = 0; h < HELDEN; h++) {
            Welt x;
            x.starteLevel(w, p44, Stufe::Leicht, {h, (h + 1) % HELDEN, -1, -1}, 5);
            x.lerne(LERNEN);
            x.kampf = 0, x.keinerKommt(), x.wellenPause = 1 << 20;
            for (int i = 0; i < 2; i++) x.sp[i].pos = x.feldMitte() + V2{float(i) * 2, 0}, x.sp[i].energie = 100;
            bool kam[KANN] = {}, soll[KANN] = {};
            for (Kann k : LERNT[h]) soll[int(k)] = true;
            int wind = 0;
            for (int n = 0; n < 60 * 40; n++) {
                E4 e{};
                e[0].spezial = n == 10;
                x.wellenPause = 1 << 20, x.tick(e), wind = std::max(wind, x.sp[0].wind);
                for (auto& q : x.ereignisse)
                    if (q.art == EA::Pfad && (int(q.wert) == 0 || int(q.nach.x) == int(Kann::Huelle))) kam[int(q.nach.x)] = true;
            }
            if (soll[int(Kann::Echo)]) PRUEFE(kam[int(Kann::Echo)] && x.sp[0].echo == 0);
            if (soll[int(Kann::Huelle)] || soll[int(Kann::Freund)]) PRUEFE(kam[int(Kann::Huelle)]);
            if (soll[int(Kann::Rueckenwind)]) PRUEFE(wind > 0 && x.sp[0].wind == 0);
        }
        Welt x;
        x.starteLevel(w, p44, Stufe::Schwer, {0, 1, -1, -1}, 5);
        const auto vor = x.w.stufe[2];
        x.lerne(6), x.lerne(3);
        const float h = 1 + w.k.lern_haerte * 2;
        PRUEFE(std::fabs(x.w.stufe[2].schaden / vor.schaden - h) < .001f && x.w.stufe[2].anzahl > vor.anzahl && x.sp[1].lernt == 3);
        x.lerne(0);
        PRUEFE(std::fabs(x.w.stufe[2].schaden - vor.schaden) < .001f && std::fabs(x.w.stufe[2].anzahl - vor.anzahl) < .001f);
        PRUEFE(lernZahl("1-3") == 0 && lernZahl("1-4") == 1 && lernZahl("7-1") == LERNEN && lernZahl("A") == 0 && lernZahl("S-2") == 0);
    }
    puts("Eigene Punkte und Auszeichnungen: jeder eine andere, nichts davon macht stärker");
    {
        auto x = leer(w, {0, 1, 2, 0});
        x.sp[0].geblockt = 9, x.sp[1].geheilt = 7, x.sp[2].besiegt = 12, x.sp[3].befreit = 3;
        auto a = auszeichnungen(x);
        PRUEFE(a[0] == 0 && a[1] == 2 && a[2] == 3 && a[3] == 1);
        x = leer(w, {0, 0, -1, -1});
        a = auszeichnungen(x);
        PRUEFE(a[0] >= 6 && a[1] >= 6 && a[2] == -1);
    }
    puts("Gleiche Eingaben, gleiches Ergebnis");
    {
        auto f = [&] {
            Welt x;
            x.starte(w, Stufe::Mittel, {0, 1, 2, 0}, 77);
            for (int t = 0; t < 4000; t++) {
                E4 e;
                for (int i = 0; i < 4; i++) e[i] = computerspieler(x, i, .6f);
                x.tick(e);
            }
            uint64_t h = 7;
            auto m = [&](const void* p, size_t n) {
                for (size_t i = 0; i < n; i++) h = h * 1099511628211ull ^ ((const uint8_t*)p)[i];
            };
            for (auto& s : x.sp) m(&s.pos, 8), m(&s.leben, 4);
            for (auto& g : x.ge) m(&g.pos, 8), m(&g.leben, 4);
            return h;
        };
        PRUEFE(f() == f());
    }
    // ---------- Level 1-1 ----------
    std::ifstream lf("data/level-1-1.json");
    std::stringstream ls;
    ls << lf.rdbuf();
    const auto plan = LevelPlan::lade(ls.str(), "level-1-1.json");
    auto lv = [&](std::array<int, 4> h, Stufe s = Stufe::Mittel) {
        Welt x;
        x.starteLevel(w, plan, s, h, 7);
        return x;
    };
    auto gehe = [&](Welt& x, int i, V2 z, int hoechstens = 1200) {  // geradeaus bis zum Punkt
        for (int t = 0; t < hoechstens && laenge(z - x.sp[i].pos) > .3f; t++) {
            E4 e{};
            e[i].weg = norm(z - x.sp[i].pos);
            x.tick(e);
        }
        return laenge(z - x.sp[i].pos) <= .4f;
    };
    puts("Levelplan: Fehler in der Datei werden verständlich gemeldet");
    {
        auto falsch = [&](const std::string& a, const std::string& b, const char* sagt) {
            auto t = ls.str();
            t.replace(t.find(a), a.size(), b);
            try {
                LevelPlan::lade(t, "level-1-1.json");
            } catch (const std::exception& e) {
                std::string m = e.what();
                return m.find("level-1-1.json") == 0 && m.find(sagt) != std::string::npos;
            }
            return false;
        };
        PRUEFE(falsch("\"was\": \"saft\"", "\"was\": \"suppe\"", "suppe"));
        PRUEFE(falsch("{\"x\": [7, 27], \"z\": [-1, 5]},", "", "zusammen"));
        PRUEFE(falsch("\"start\": [0, 2]", "\"start\": [0, 40]", "Start"));
        PRUEFE(falsch("[[8, 2]", "[[8, 30]", "Wegpunkt"));
        PRUEFE(
            falsch("{\"was\": \"truhe\"", "{\"was\": \"laterne\", \"ort\": [37, 1]}, {\"was\": \"truhe\"", "Laternen"));
    }
    puts("Staubhaufen: versperren den Weg, ein Schlag genügt, geben keine Punkte");
    {
        auto x = lv({0, -1, -1, -1});
        PRUEFE(x.zuSammeln == 14 && x.ruhig() && x.kampf == -1);
        x.sp[0].pos = {15, 2};
        gehe(x, 0, {21, 2}, 200);
        PRUEFE(x.sp[0].pos.x < 18.6f);
        E4 e{};
        for (int t = 0; t < 120; t++) {
            e[0].weg = {.3f, 0};
            e[0].angriff = t % 12 < 4;
            x.tick(e);
        }
        PRUEFE(x.gesammelt >= 1 && x.teamPunkte == 0 && x.besiegt == 0 && x.sp[0].punkte == 0);
        PRUEFE(gehe(x, 0, {21, 2}));
    }
    puts("Niemand verlässt den Weg, das Tor ist zu, bis die Platten gelöst sind");
    {
        auto x = lv({0, 1, -1, -1});
        x.kampfZahl = 1;
        x.sp[0].pos = {79, -22}, x.sp[1].pos = {74, -22};
        E4 e{};
        e[0].weg = {1, 0};
        lauf(x, e, 200);
        PRUEFE(x.sp[0].pos.x <= 82 && !x.torOffen);
        V2 a{1000, 1000};
        x.imFeld(a, .5f);
        PRUEFE(x.begehbar(a, .4f));
        std::vector<V2> pl;
        for (auto& d : x.dinge)
            if (d.art == DA::Platte) pl.push_back(d.pos);
        x.sp[0].pos = pl[0];
        lauf(x, nix, 120);
        PRUEFE(!x.torOffen);  // nur eine Platte
        x.sp[1].pos = pl[1];
        bool auf = false;
        for (int t = 0; t < 60; t++) x.tick(nix), auf |= gab(x, EA::Tor);
        PRUEFE(auf && x.torOffen);
        PRUEFE(gehe(x, 0, {86, -22}));
        auto y = lv({0, 1, -1, -1});  // einer allein probiert lange: dann reicht eine
        y.kampfZahl = 1;
        y.sp[0].pos = pl[0], y.sp[1].pos = {68, -20};
        lauf(y, nix, 41 * TAKT);
        PRUEFE(y.torOffen);
        auto z = lv({1, -1, -1, -1});  // allein genügt eine Platte
        z.kampfZahl = 1;
        z.sp[0].pos = pl[0];
        lauf(z, nix, 40);
        PRUEFE(z.torOffen);
    }
    puts("Gruppentruhe: Y halten, für jeden ein Stück, nach 5 Sekunden kommt es von selbst");
    {
        auto x = lv({0, 1, 2, -1});
        x.kampfZahl = 1;
        int k = -1;
        for (size_t n = 0; n < x.dinge.size(); n++)
            if (x.dinge[n].art == DA::Truhe) k = int(n);
        V2 o = x.dinge[k].pos;
        for (int i = 0; i < 3; i++) x.sp[i].pos = o + V2{i * 1.2f - 1.2f, i == 1 ? 1.5f : 6.f}, x.sp[i].energie = 10;
        E4 e{};
        e[1].angriff = true;
        lauf(x, e, 60);
        PRUEFE(!x.dinge[k].fertig);
        lauf(x, nix, 30);
        e = {};
        e[1].sprung = true;
        lauf(x, e, OEFFNEN / 2);
        PRUEFE(x.sp[1].oeffnet == k && x.dinge[k].auf > .4f && x.sp[1].z == SZ::Frei);
        lauf(x, nix, 5);
        PRUEFE(x.dinge[k].auf < .6f && !x.dinge[k].fertig);
        lauf(x, e, OEFFNEN);
        PRUEFE(x.dinge[k].fertig);
        int n = 0;
        for (auto& s : x.stuecke) n += s.lebt;
        PRUEFE(n == 3);
        int geholt = 0;
        for (int t = 0; t < STUECK_WARTET + 120; t++) {
            x.tick(nix);
            for (auto& q : x.ereignisse) geholt += q.art == EA::Stueck;
        }
        PRUEFE(geholt == 3 && x.sp[0].energie == 100 && x.sp[1].energie == 100 && x.sp[2].energie == 100);
    }
    puts("Goldtruhe gibt jedem ein Herz");
    {
        auto x = lv({0, 1, -1, -1});
        x.kampfZahl = 3;
        int vor = x.sp[1].maxLeben;
        x.sp[0].pos = {160, 2}, x.sp[1].pos = {158, 4}, x.sp[1].leben = 2;
        E4 e{};
        e[0].sprung = true;
        lauf(x, e, OEFFNEN + 5);
        lauf(x, nix, STUECK_WARTET + 120);
        PRUEFE(x.sp[1].maxLeben == vor + 2 && x.sp[1].leben == vor + 2);
    }
    puts("Truhe und Blase: Y mitten im Schlag oder Taumeln hilft und rollt nicht weg, zu jedem Augenblick");
    for (int h = 0; h < 4; h++)
        for (int ab = 0; ab < 30; ab++)
            for (int was = 0; was < 3; was++) {  // Truhe nach Schlag, Truhe nach Treffer, Blase nach Schlag
                auto x = lv({h, 1, -1, -1});
                x.kampfZahl = 1;
                size_t truhe = 0;
                while (x.dinge[truhe].art != DA::Truhe) truhe++;
                const V2 wo = was < 2 ? x.dinge[truhe].pos : V2{54, -19};
                x.sp[0].pos = wo + V2{0, 1.5f}, x.sp[1].pos = was < 2 ? V2{54, -19} : wo;
                if (was == 2) x.sp[1].z = SZ::Blase, x.sp[1].t = 0;
                x.sp[0].blick = {0, -1};
                E4 e{};
                if (was == 1)
                    x.sp[0].z = SZ::Getroffen, x.sp[0].t = 0;
                else
                    e[0].angriff = true, lauf(x, e, 2);
                lauf(x, nix, ab);
                e = {};
                e[0].sprung = true;
                bool rollt = false;
                for (int t = 0; t < 45 + 240 * (was == 2); t++) x.tick(e), rollt |= x.sp[0].z == SZ::Rolle;
                PRUEFE(!rollt && (was == 2 ? x.sp[1].z != SZ::Blase : x.dinge[truhe].fertig));
            }
    puts("Herzsaft heilt alle in der Nähe und bleibt stehen, wenn niemand ihn braucht");
    {
        auto x = lv({0, 1, 2, -1});
        x.kampfZahl = 1;
        x.sp[0].pos = {54, -19}, x.sp[1].pos = {51, -20}, x.sp[2].pos = {40, -20};
        lauf(x, nix, 5);
        auto saft = [&] {
            for (auto& d : x.dinge)
                if (d.art == DA::Saft) return d.fertig;
            return false;
        };
        PRUEFE(!saft());
        x.sp[1].leben = x.sp[2].leben = 1;
        lauf(x, nix, 2);
        PRUEFE(saft() && x.sp[1].leben == 1 + int(w.k.saft_heilt) && x.sp[2].leben == 1);
    }
    puts("Hingelegter Herzsaft wird nicht für einen Freund in der Blase verschwendet");
    {
        auto x = lv({0, 1, -1, -1});
        x.kampfZahl = 1;
        x.sp[0].pos = {42, -20}, x.sp[1].pos = {44, -20};
        lauf(x, nix, 5);
        x.sp[1].z = SZ::Blase, x.sp[1].leben = 0, x.sp[1].t = 0;
        x.ha[0] = {}, x.ha[0].lebt = x.ha[0].saft = true, x.ha[0].pos = x.sp[0].pos;
        const auto da = [&] { return std::count_if(x.ha.begin(), x.ha.end(), [](auto& h) { return h.lebt && h.saft; }); };
        lauf(x, nix, 40);
        PRUEFE(da() == 1);
        x.sp[0].leben = 1, lauf(x, nix, 2);
        PRUEFE(!da() && x.sp[0].leben == 1 + int(w.k.saft_heilt));
    }
    puts("Klangkiste: versteckt, aber erreichbar, zählt als zweites Ziel");
    {
        auto x = lv({0, -1, -1, -1});
        x.kampfZahl = 1;
        x.sp[0].pos = {38, -24};
        E4 e{};
        for (int t = 0; t < 600 && x.sp[0].pos.x > 25; t++) {
            e[0].weg = norm(V2{24.6f, -24.2f} - x.sp[0].pos);
            e[0].angriff = t % 12 < 4;
            x.tick(e);
        }
        e = {};
        lauf(x, e, 20);
        e[0].sprung = true;
        lauf(x, e, OEFFNEN + 5);
        PRUEFE(x.note && x.ziele()[1] && !x.ziele()[0]);
    }
    puts("Kampfplatz: schließt sich, Nachzügler werden geholt, danach ist der Weg frei und jede Blase geplatzt");
    {
        auto x = lv({0, 1, -1, -1});
        x.sp[0].pos = {30, 2}, x.sp[1].pos = {20, 2};
        lauf(x, nix, 100);
        PRUEFE(x.kampf == -1);
        bool geholt = false, beginnt = false;
        for (int t = 0; t < 60; t++) x.tick(nix), geholt |= gab(x, EA::Geholt), beginnt |= gab(x, EA::Platz);
        PRUEFE(geholt && beginnt && x.kampf == 0 && x.plan.kampf[0].f.drin(x.sp[1].pos, .4f));
        E4 e{};
        e[0].weg = {-1, 0};
        lauf(x, e, 60);
        PRUEFE(x.sp[0].pos.x >= 24.4f);
        x.welle = int(x.wellen().size()) - 1;
        x.keinerKommt();
        for (auto& g : x.ge)
            if (g.art != Art::Haufen) g.lebt = false;
        x.wellenPause = 0;
        x.sp[1].z = SZ::Blase, x.sp[1].leben = 0;
        bool frei = false;
        for (int t = 0; t < 5; t++) x.tick(nix), frei |= gab(x, EA::PlatzFrei);
        PRUEFE(frei && x.kampf == -1 && x.kampfZahl == 1 && x.sp[1].z != SZ::Blase && !x.gewonnen);
        PRUEFE(gehe(x, 0, {43, -8}));
    }
    puts("Alle in Blasen: nur der Kampfplatz beginnt neu, Staubhaufen bleiben weg");
    {
        auto x = lv({0, 1, -1, -1});
        x.sp[0].pos = {30, 2}, x.sp[1].pos = {32, 2};
        x.gesammelt = 1;
        lauf(x, nix, 200);
        PRUEFE(x.kampf == 0);
        for (int i = 0; i < 2; i++) x.sp[i].z = SZ::Blase, x.sp[i].leben = 0, x.sp[i].t = 0;
        lauf(x, nix, 110);
        PRUEFE(x.versuche == 1 && x.kampf == 0 && x.gesammelt == 1 && x.begehbar(x.sp[0].pos, .4f));
    }
    puts("Die Gruppe bleibt zusammen: wer lange schiebt, zieht Stehende nach, nie Laufende");
    {
        auto x = lv({0, 1, -1, -1});
        x.kampfZahl = 1;
        x.sp[0].pos = {60, -22}, x.sp[1].pos = {36.5f, -22};
        E4 e{};
        e[0].weg = {1, 0}, e[1].weg = {-1, 0};
        lauf(x, e, 200);
        PRUEFE(x.sp[0].pos.x - x.sp[1].pos.x <= WEITE_X + .2f && x.sp[1].pos.x < 38);
        e[1].weg = {};
        bool geholt = false;
        for (int t = 0; t < 200; t++) x.tick(e), geholt |= gab(x, EA::Geholt);
        PRUEFE(geholt && laenge(x.sp[0].pos - x.sp[1].pos) < WEITE_X);
    }
    puts("Niemand rennt an einem Kampf vorbei, auch nicht allein vorneweg");
    {
        auto x = lv({2, 0, 1, -1});
        x.kampfZahl = 1;
        x.sp[0].pos = {88, -22}, x.sp[1].pos = {84, -22}, x.sp[2].pos = {84, -21};
        const V2 weg[3] = {{100, -17}, {103, -14}, {103, -8}};
        for (int t = 0, k = 0; t < 400 && k < 3 && x.kampf < 0; t++) {
            E4 e{};
            e[0].weg = norm(weg[k] - x.sp[0].pos);
            e[0].sprung = t % 90 < 80;  // rennen
            x.tick(e);
            k += laenge(weg[k] - x.sp[0].pos) < .8f;
        }
        PRUEFE(x.kampf == 1);
        for (int i = 0; i < 3; i++) PRUEFE(plan.kampf[1].f.drin(x.sp[i].pos));
    }
    puts("Tauziehen: nach ein paar Sekunden kommt nach, wer weiter hinten ist");
    {
        auto x = lv({0, 1, 2, -1});
        x.kampfZahl = 1, x.wegNr = 7;
        x.sp[0].pos = {46, -20}, x.sp[1].pos = {37, -5.5f}, x.sp[2].pos = {47, -20};
        E4 e{};
        e[0].weg = e[2].weg = {0, -1}, e[1].weg = {0, 1};
        int geholt = 0;
        for (int t = 0; t < 260 && !geholt; t++) x.tick(e), geholt += gab(x, EA::Geholt);
        PRUEFE(geholt == 1 && x.sp[1].pos.z > -14);  // er wird nicht übers Bild gezogen, sondern verschwindet
        for (int t = 0; t < WEG_DAUER; t++) x.tick({});
        PRUEFE(x.sp[1].pos.z < -14);
    }
    puts("Anvisieren hält sich nie an Staubhaufen fest");
    {
        auto x = lv({2, -1, -1, -1});
        x.sp[0].pos = {16, 1};
        E4 e{};
        e[0].fix = true;
        x.tick(e);
        PRUEFE(x.sp[0].anvisiert == -1);
        x.tick({});
        e[0].fix = false, e[0].naechster = true;
        x.tick(e);
        PRUEFE(x.sp[0].anvisiert == -1);
    }
    puts("Ziel: wartet auf alle, aber nicht ewig");
    {
        auto x = lv({0, 1, -1, -1});
        x.kampfZahl = int(plan.kampf.size());
        x.sp[0].pos = plan.ziel, x.sp[1].pos = plan.ziel - V2{12, 0};
        for (int t = 0; t < 100; t++) x.tick({});
        PRUEFE(!x.gewonnen && x.zielZeit > 90);
        PRUEFE(gehe(x, 1, plan.ziel - V2{3, 0}, 300) || x.gewonnen);
        x.tick({});
        PRUEFE(x.gewonnen);
        auto y = lv({0, 1, -1, -1});
        y.kampfZahl = int(plan.kampf.size());
        y.sp[0].pos = plan.ziel, y.sp[1].pos = plan.ziel - V2{12, 0};
        for (int t = 0; t < ZIEL_WARTET + 5; t++) y.tick({});
        PRUEFE(y.gewonnen);
        for (int t = 0; t < WEG_DAUER; t++) y.tick({});
        PRUEFE(laenge(y.sp[1].pos - plan.ziel) < 3);
    }
    puts("Computerspieler schaffen Level 1-1 mit 1 bis 4 Helden auf allen Stufen");
    for (int s = 0; s < 3; s++)
        for (int n = 1; n <= 4; n++) {
            std::array<int, 4> h{-1, -1, -1, -1};
            for (int i = 0; i < n; i++) h[i] = (i + s) % 3;
            auto x = lv(h, Stufe(s));
            for (auto& p : x.sp) p.computer = p.aktiv;
            bool drin = true;
            int eng = 0;
            while (!x.gewonnen && x.takt < 60 * 900) {
                E4 e;
                for (int i = 0; i < 4; i++) e[i] = computerspieler(x, i, .9f);
                x.tick(e);
                for (auto& p : x.sp)
                    if (p.aktiv) eng += !x.begehbar(p.pos, .27f), drin &= x.begehbar(p.pos, .2f) && eng < 4;  // zwei schieben sich an der Ecke: einen Takt lang fehlt ein Daumenbreit
            }
            printf("  Stufe %d, %d Helden: %s nach %.1f min, %d Neustarts, Haufen %d/%d, Weg %d, x %.0f z %.0f\n", s, n,
                   x.gewonnen ? "geschafft" : "NICHT", x.takt / 3600., x.versuche, x.gesammelt, x.zuSammeln, x.wegNr,
                   x.sp[0].pos.x, x.sp[0].pos.z);
            PRUEFE(x.gewonnen && drin && x.ziele()[0]);
        }
    puts("Mit einem Menschen: Computer bleiben in der Nähe und stellen sich auf die Platten");
    {
        auto x = lv({0, 1, 2, 1});
        for (int i = 1; i < 4; i++) x.sp[i].computer = true;
        x.kampfZahl = 1;
        for (int i = 0; i < 4; i++) x.sp[i].pos = {55.f + i, -22};
        auto mit = [&](V2 z, int takte) {
            for (int t = 0; t < takte; t++) {
                E4 e;
                for (int i = 1; i < 4; i++) e[i] = computerspieler(x, i, .5f);
                if (laenge(z - x.sp[0].pos) > .4f) e[0].weg = norm(z - x.sp[0].pos);
                x.tick(e);
            }
        };
        mit({40, -20}, 400);
        for (int i = 1; i < 4; i++) PRUEFE(laenge(x.sp[i].pos - x.sp[0].pos) < 7);
        mit({62, -22}, 400);
        mit({73, -22}, 600);
        PRUEFE(x.torOffen);
    }
    // ---------- Level 1-2 ----------
    std::ifstream nf("data/level-1-2.json");
    std::stringstream ns;
    ns << nf.rdbuf();
    const auto nacht = LevelPlan::lade(ns.str(), "level-1-2.json");
    auto nv = [&](std::array<int, 4> h, Stufe s = Stufe::Mittel) {  // im ersten Kampf, noch kein Gegner da
        Welt x;
        x.starteLevel(w, nacht, s, h, 7);
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv) x.sp[i].pos = {33.f + i, 1};
        x.tick({});
        return x;
    };
    auto lampe = [](Welt& x, int nr) -> Ding& {
        for (auto& d : x.dinge)
            if (d.art == DA::Laterne && d.platz == 0 && d.nr == nr) return d;
        return x.dinge[0];
    };
    auto halteY = [&](Welt& x, int i, int takte) {
        E4 e{};
        e[i].sprung = true;
        lauf(x, e, takte);
    };
    puts("Laternen am Weg: Y halten, zählen fürs dritte Ziel, brennen weiter");
    {
        Welt x;
        x.starteLevel(w, nacht, Stufe::Mittel, {0, -1, -1, -1}, 7);
        PRUEFE(x.zuSammeln == 10 && x.gesammelt == 0);
        x.sp[0].pos = {8.6f, 1.2f};
        x.tick({});
        halteY(x, 0, OEFFNEN - 5);
        PRUEFE(x.gesammelt == 0);
        halteY(x, 0, 10);
        PRUEFE(x.gesammelt == 1 && !x.ziele()[2]);
        halteY(x, 0, 60);
        PRUEFE(x.gesammelt == 1);
    }
    puts("Laternen im Kampf: Zahl nach Spielern, Gegner kommen aus offenen Löchern");
    for (int n = 1; n <= 4; n++) {
        std::array<int, 4> h{-1, -1, -1, -1};
        for (int i = 0; i < n; i++) h[i] = i % 3;
        auto x = nv(h, Stufe::Leicht);
        PRUEFE(x.kampf == 0 && x.dunkel() == std::min(3, std::max(2, n + 1)));
        while (x.gegnerzahl() < 3 && x.takt < 2000) {
            x.tick({});
            for (auto& q : x.ereignisse)
                if (q.art == EA::Entsteht) {
                    float nah = 99;
                    for (auto& d : x.dinge)
                        if (d.art == DA::Laterne && d.platz == 0 && x.gilt(d))
                            nah = std::min(nah, laenge(d.loch - q.pos));
                    PRUEFE(nah < 1.f);
                }
        }
    }
    puts("Laterne anzünden: erst wenn die Welle läuft, blendet, schließt das Loch, Treffer unterbricht");
    {
        auto x = nv({0, -1, -1, -1});
        auto& a = lampe(x, 0);
        x.sp[0].pos = a.pos + V2{0, 1.2f};
        PRUEFE(x.wellenPause > 0 && x.dingBei(0) < 0);
        while (x.wellenPause > 0) x.tick({});
        x.warteschlange.assign(6, Art::Knochling);
        PRUEFE(x.dingBei(0) >= 0);
        int g = setze(x, Art::Knochling, a.pos + V2{2.5f, 0});
        x.ge[g].z = GZ::Laeuft;
        x.sp[0].schutz = 9999;
        halteY(x, 0, int(x.rettzeit(0)) - 5);
        PRUEFE(!a.fertig && a.auf > .8f);
        x.sp[0].z = SZ::Getroffen, x.sp[0].t = 0;  // Treffer: Balken sinkt
        float voll = a.auf;
        lauf(x, {}, 10);
        PRUEFE(a.auf < voll);
        for (int t = 0; t < 200 && !a.fertig; t++) halteY(x, 0, 1);
        PRUEFE(a.fertig && x.dunkel() == 1);
        PRUEFE(!x.ge[g].lebt || x.ge[g].z == GZ::Betaeubt);
        x.offen = 0;
        for (int t = 0; t < 300; t++) {  // jetzt kommen alle aus dem anderen Loch
            x.tick({});
            for (auto& q : x.ereignisse)
                if (q.art == EA::Entsteht) PRUEFE(laenge(q.pos - lampe(x, 1).loch) < 1.f);
        }
    }
    puts("Letzte Laterne: wer noch unten ist, bleibt unten, die Teampunkte gibt es trotzdem");
    {
        auto x = nv({0, -1, -1, -1});
        while (x.wellenPause > 0) x.tick({});
        x.warteschlange.assign(5, Art::Knochling);
        for (auto& g : x.ge) g.lebt = false;
        lampe(x, 0).fertig = true;
        x.sp[0].pos = lampe(x, 1).pos + V2{0, 1.2f};
        x.sp[0].schutz = 9999;
        x.teamPunkte = 0;
        float einer = x.anteil(Art::Knochling);
        int da = 0;
        bool hell = false;
        for (int t = 0; t < 200 && x.dunkel(); t++) halteY(x, 0, 1), hell |= gab(x, EA::AlleHell);
        for (auto& g : x.ge) da += g.lebt && g.art != Art::Haufen;
        PRUEFE(hell && x.warteschlange.empty() && da >= 1);
        PRUEFE(std::fabs(x.teamPunkte - einer * (5 - da)) < .01f);
        for (auto& g : x.ge) g.lebt = false;
        x.offen = 0, x.teamPunkte = 0;
        bool wind = false;
        for (int t = 0; t < 10; t++) x.tick({}), wind |= gab(x, EA::Wind);
        PRUEFE(wind && x.welle == 1 && x.dunkel() == 2);  // nächste Welle: alles wieder dunkel
    }
    puts("Bleibt ein Loch offen, kommen Nachzügler ohne Punkte, aber nie mehr als eine Handvoll");
    {
        auto x = nv({0, 1, -1, -1});
        while (x.wellenPause > 0) x.tick({});
        x.keinerKommt();
        for (auto& g : x.ge) g.lebt = false;
        for (int i = 0; i < 2; i++) x.sp[i].schutz = 1 << 30;
        lauf(x, {}, TAKT * 60);
        PRUEFE(x.gegnerzahl() >= 2 && x.gegnerzahl() <= 3 && x.welle == 0);
        x.teamPunkte = 0;
        int vor = x.besiegt;
        auto e = E4{};
        for (int t = 0; t < 900; t++) {
            e[0] = Eingabe{};
            int z = -1;
            for (int g = 0; g < MAX_GEGNER; g++)
                if (x.ge[g].lebt && x.ge[g].art != Art::Haufen) z = g;
            if (z >= 0) e[0].weg = norm(x.ge[z].pos - x.sp[0].pos), e[0].angriff = t % 10 < 4;
            x.tick(e);
        }
        PRUEFE(x.besiegt > vor && x.teamPunkte == 0);
    }
    puts("Sternkeks: füllt die Sterne aller in der Nähe, bleibt liegen, wenn alle voll sind");
    {
        Welt x;
        x.starteLevel(w, nacht, Stufe::Mittel, {0, 1, 2, -1}, 7);
        x.kampfZahl = 2;
        V2 k{};
        for (auto& d : x.dinge)
            if (d.art == DA::Keks) k = d.pos;
        for (int i = 0; i < 3; i++) x.sp[i].pos = k + V2{i * 1.5f, 0}, x.sp[i].energie = 100;
        x.tick({});
        bool da = !gab(x, EA::Keks);
        x.sp[2].energie = 10;
        x.tick({});
        PRUEFE(da && gab(x, EA::Keks) && x.sp[2].energie == 100);
    }
    puts("Schutzengel: halber Schaden, Blase platzt nach fünf Sekunden, kein Neustart nur seinetwegen");
    {
        int weh[2] = {};
        for (int en = 0; en < 2; en++) {
            auto x = leer(w, {2, -1, -1, -1});
            x.sp[0].engel = en;
            x.sp[0].maxLeben = x.sp[0].leben = 1000;
            int g = x.erzeuge(Art::Krieger, {1.2f, 4});
            x.ge[g].leben = 9999;
            x.sp[0].pos = {0, 4};
            lauf(x, {}, TAKT * 120);
            weh[en] = 1000 - x.sp[0].leben;
        }
        PRUEFE(weh[0] > 40 && weh[1] > weh[0] * .38f && weh[1] < weh[0] * .62f);
        auto x = leer(w, {1, -1, -1, -1});
        x.sp[0].engel = true;
        x.sp[0].z = SZ::Blase, x.sp[0].leben = 0, x.sp[0].t = 0;
        lauf(x, {}, ENGEL - 10);
        PRUEFE(x.sp[0].z == SZ::Blase);
        lauf(x, {}, 20);
        PRUEFE(x.sp[0].z == SZ::Frei && x.sp[0].leben > 0 && x.versuche == 0);
        auto y = leer(w, {1, -1, -1, -1});
        y.sp[0].z = SZ::Blase, y.sp[0].leben = 0, y.sp[0].t = 0;
        lauf(y, {}, ENGEL + 10);
        PRUEFE(y.versuche == 1);
        // Freund ohne Engel in der Blase: 15 Sekunden Zeit zum Befreien, sonst beginnt der Platz neu
        for (int hilft = 0; hilft < 2; hilft++) {
            auto z = leer(w, {0, 1, -1, -1});
            z.sp[0].engel = true;
            z.sp[1].z = SZ::Blase, z.sp[1].leben = 0, z.sp[1].t = 0;
            z.sp[0].pos = z.sp[1].pos + V2{hilft ? 1.f : 9.f, 0};
            lauf(z, {}, ENGEL_WARTEN - 20);
            PRUEFE(z.sp[1].z == SZ::Blase && z.versuche == 0);
            std::array<Eingabe, 4> y3;
            y3[0].sprung = hilft;
            lauf(z, y3, 200);
            PRUEFE(z.versuche == !hilft && z.pech == !hilft && z.sp[1].z != SZ::Blase);
        }
    }
    puts("Computer lassen Menschen den Vortritt an der Laterne, warten aber nicht ewig");
    {
        auto x = nv({0, 1, -1, -1});
        x.sp[1].computer = true;
        x.wellenPause = 0;
        const Ding* l = nullptr;
        for (auto& d : x.dinge)
            if (!l && d.art == DA::Laterne && d.platz == x.kampf && x.gilt(d)) l = &d;
        const V2 dort = l->pos + V2{.8f, .8f};
        const Ding& ziel = *l;
        bool hell = false;
        for (int t = 0; t < TAKT * 40 && !hell; t++) {
            for (auto& g : x.ge) g.lebt = false;
            x.sp[0].pos = dort, x.sp[0].leben = x.sp[0].maxLeben;
            std::array<Eingabe, 4> e;
            e[1] = computerspieler(x, 1, .8f);
            x.tick(e);
            hell = ziel.fertig;
        }
        PRUEFE(hell);
    }
    puts("Glühwürmchen: helfen nach dem Zuschalten, Pech zählt je Kampfplatz");
    {
        auto x = nv({0, -1, -1, -1});
        for (int k = 0; k < 2; k++) {
            x.sp[0].z = SZ::Blase, x.sp[0].leben = 0, x.sp[0].t = 0;
            lauf(x, {}, 110);
        }
        PRUEFE(x.pech == 2 && x.versuche == 2);
        x.helfer = true;
        x.sp[0].leben = 1;
        x.keinerKommt();
        x.wellenPause = 0;
        for (auto& d : x.dinge)
            if (d.platz == 0) d.fertig = true;
        x.tick({});
        PRUEFE(x.welle == 1 && x.sp[0].leben == x.sp[0].maxLeben);
    }
    puts("Computerspieler schaffen Level 1-2 mit 1 bis 4 Helden auf allen Stufen");
    for (int s = 0; s < 3; s++)
        for (int n = 1; n <= 4; n++) {
            std::array<int, 4> h{-1, -1, -1, -1};
            for (int i = 0; i < n; i++) h[i] = (s + i) % 3;
            Welt x;
            x.starteLevel(w, nacht, Stufe(s), h, 11 + n);
            for (int i = 0; i < n; i++) x.sp[i].computer = true;
            while (!x.gewonnen && x.takt < TAKT * 60 * 12) {
                E4 e;
                for (int i = 0; i < 4; i++) e[i] = computerspieler(x, i, .7f);
                x.tick(e);
            }
            PRUEFE(x.gewonnen);
        }
    puts("Hardcore: fallen alle, ist das Level verloren und nichts läuft weiter. Sonst beginnt nur die Welle neu");
    for (bool unterwegs : {false, true})
        for (Stufe s : {Stufe::Schwer, Stufe::Hardcore}) {
            Welt x;
            x.starteLevel(w, nacht, s, {0, 1, -1, -1}, 7);
            if (!unterwegs) x.kampfZahl = 0, x.sp[0].pos = x.sp[1].pos = nacht.kampf[0].f.mitte();
            x.tick({});
            PRUEFE((x.kampf >= 0) == !unterwegs && !x.verloren);
            for (int i = 0; i < 2; i++) x.sp[i].z = SZ::Blase, x.sp[i].t = 0, x.sp[i].leben = 0;
            int neu = 0;
            for (int t = 0; t < 400; t++) {
                x.tick({});
                for (auto& q : x.ereignisse) neu += q.art == EA::Neustart;
            }
            const bool hart = s == Stufe::Hardcore;
            PRUEFE(x.verloren == hart && x.pech == (hart || unterwegs ? 0 : 1) && neu == (hart || !unterwegs));
            PRUEFE((x.sp[0].z == SZ::Blase) == hart);
        }
    puts("Hardcore: ein einzelner Treffer wirft niemanden mit vollen Herzen um");
    {
        Welt x;
        x.starte(w, Stufe::Hardcore, {1, -1, -1, -1}, 3);
        auto& f = x.gf[0];
        f.lebt = true, f.pos = f.nach = x.sp[0].pos, f.r = 4, f.ansage = 5, f.dauer = 3, f.schaden = 9;
        for (int t = 0; t < 12; t++) x.tick({});
        PRUEFE(x.sp[0].leben == 1 && x.sp[0].z != SZ::Blase);
    }
    auto platz = [&](const char* datei, SA was, int n, uint32_t saat) {
        std::ifstream l(datei);
        std::stringstream t;
        t << l.rdbuf();
        const auto q = LevelPlan::lade(t.str(), datei);
        std::array<int, 4> h{-1, -1, -1, -1};
        for (int i = 0; i < n; i++) h[size_t(i)] = i;
        Welt x;
        x.starteLevel(w, q, Stufe::Mittel, h, saat);
        for (size_t k = 0; k < q.kampf.size(); k++)
            if (q.kampf[k].spiel == was) x.nurSpielen(int(k));
        for (int z = 0; z < 20 * TAKT && (x.kampf < 0 || x.wellenPause > 0); z++) x.tick({});
        return x;
    };
    puts("Schlitten: R macht schneller, bis der Schwung alle ist. Durch einen Fels fährt keiner hindurch");
    {
        float weit[2]{}, rest = 1;
        for (int r : {0, 1}) {
            Welt x = platz("data/level-3-1.json", SA::Schlitten, 1, 4);
            x.schlitten.strecke.clear(), x.schlitten.tore.clear();
            for (int z = 0; z < 130; z++) x.tick({});  // erst in Fahrt kommen
            const float ab = x.schlitten.x;
            std::array<Eingabe, 4> e{};
            for (int z = 0; z < 130; z++) {
                e[0].renn = r;
                x.tick(e);
                if (r) rest = std::min(rest, x.schlitten.r[0].schwung);
            }
            weit[r] = x.schlitten.r[0].pos.x - ab;
        }
        PRUEFE(weit[1] > weit[0] + 3);
        PRUEFE(rest <= 0);
        for (int wackelt : {0, 40}) {  // auch wer noch vom letzten Rums taumelt, schiebt den Fels aus dem Weg
            Welt x = platz("data/level-3-1.json", SA::Schlitten, 1, 4);
            auto& s = x.schlitten;
            s.strecke.clear(), s.tore.clear();
            for (int z = 0; z < 120; z++) x.tick({});
            s.r[0].wackelt = wackelt;
            s.strecke.push_back({SD::Fels, s.r[0].pos + V2{3, 0}});
            bool kracht = false;
            for (int z = 0; z < 60; z++) {
                x.tick({});
                for (auto& q : x.ereignisse) kracht |= q.art == EA::Splittern;
            }
            PRUEFE(kracht && s.strecke[0].weg);
        }
    }
    puts("R macht auch Karren, Loren, Teppich und Ponys schneller, und Schleime hüpfen flinker");
    {
        const struct { const char* datei; SA art; } FAHRT[] = {{"data/level-1-4.json", SA::Talfahrt}, {"data/level-6-1.json", SA::Loren}, {"data/level-7-1.json", SA::Teppich}, {"data/level-4-5.json", SA::Ponyjagd}, {"data/level-2-2.json", SA::Ritt}};
        for (auto& f : FAHRT)
            for (int menschen : {1, 2}) {  // zu zweit hält nur einer R: dann hilft es halb so viel
                float tempo[2]{};
                for (int r : {0, 1}) {
                    Welt x = platz(f.datei, f.art, menschen, 4);
                    float weg = 0;
                    std::array<Eingabe, 4> e{};
                    for (int z = 0; z < 900; z++) {
                        e[0].renn = r;
                        const float vor = f.art == SA::Talfahrt ? x.karren.pos.x : f.art == SA::Loren ? x.loren.fahrt : f.art == SA::Teppich ? x.teppich.fahrt : x.jagd.fahrt;
                        const V2 o = x.sp[0].pos;
                        if (f.art == SA::Ritt) e[0].weg = {z / 60 % 2 ? 1.f : -1.f, 0};
                        x.tick(e);
                        const float nach = f.art == SA::Talfahrt ? x.karren.pos.x : f.art == SA::Loren ? x.loren.fahrt : f.art == SA::Teppich ? x.teppich.fahrt : x.jagd.fahrt;
                        if (f.art == SA::Ritt) weg += laenge(x.sp[0].pos - o);
                        else if (f.art == SA::Ponyjagd) tempo[r] = std::max(tempo[r], x.jagd.z == 1 ? x.jagd.tempo : 0.f);
                        else if (std::fabs(nach - vor) < 1) tempo[r] = std::max(tempo[r], std::fabs(nach - vor) * 60);
                    }
                    if (f.art == SA::Ritt) tempo[r] = weg / 15;
                }
                printf("  %s, %d Menschen: %.1f ohne, %.1f mit R\n", f.datei, menschen, tempo[0], tempo[1]);
                PRUEFE(tempo[1] > tempo[0] * (f.art == SA::Ritt ? 1.12f : menschen > 1 ? 1.1f : 1.25f));
            }
    }
    puts("An einer Ecke zweier Flächen bleibt niemand hängen, der geradeaus drückt");
    for (float schraeg : {0.f, .02f, -.02f}) {
        std::ifstream l("data/level-2-1.json");
        std::stringstream t;
        t << l.rdbuf();
        Welt x;
        x.starteLevel(w, LevelPlan::lade(t.str(), "2-1"), Stufe::Mittel, {2, -1, -1, -1}, 1);
        x.kampfZahl = 1, x.wegNr = 5, x.sp[0].pos = {60.5f, -3.6f};
        std::array<Eingabe, 4> e{};
        e[0].weg = {1, schraeg};
        for (int z = 0; z < 150; z++) x.tick(e);
        PRUEFE(x.sp[0].pos.x > 64);
    }
    puts("Hinter dem Ziel liegt nichts mehr: wer es holen will, beendet sonst das Level");
    for (auto& f : std::filesystem::directory_iterator("data")) {
        const std::string n = f.path().filename().string();
        if (n.rfind("level-", 0) != 0) continue;
        std::ifstream l(f.path());
        std::stringstream t;
        t << l.rdbuf();
        const std::string nr = n.substr(6, n.size() - 11);
        const LevelPlan p = LevelPlan::lade(t.str(), nr);
        if (p.arena || p.weg.size() < 2) continue;
        const V2 vor = norm(p.ziel - p.weg[p.weg.size() - 2]);
        for (auto& d : p.dinge) {
            if (d.art != p.sammeln && d.art != DA::Truhe && d.art != DA::Goldtruhe && d.art != DA::Klangkiste) continue;
            const bool dahinter = laenge(d.pos - p.ziel) < 12 && punkt(d.pos - p.ziel, vor) > -2;
            if (dahinter) printf("  %s: Art %d bei %.1f/%.1f\n", nr.c_str(), int(d.art), double(d.pos.x), double(d.pos.z));
            PRUEFE(!dahinter);
        }
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
