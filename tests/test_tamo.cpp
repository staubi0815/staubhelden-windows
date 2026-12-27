// Tamo, der Totem-Hexer, und seine Totems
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
static Werte w;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
// Leere Arena, die Welle kommt nie
static Welt neu(std::array<int, 4> h = {0, -1, -1, -1}, Stufe st = Stufe::Mittel) {
    Welt x;
    x.starte(w, st, h, 7);
    x.warteschlange.clear();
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
struct Zaehler {
    int e[1024] = {};
    int operator[](EA a) const { return e[int(a)]; }
};
template <class F>
static Zaehler lauf(Welt& x, int takte, F ein) {
    Zaehler z;
    for (int t = 0; t < takte; t++) {
        std::array<Eingabe, 4> e{};
        ein(t, e);
        x.tick(e);
        for (auto& q : x.ereignisse) z.e[int(q.art)]++;
    }
    return z;
}
static Zaehler ruhig(Welt& x, int takte) {
    return lauf(x, takte, [](int, auto&) {});
}
static void stelle(Welt& x, int i, V2 p, V2 blick) { x.sp[i].pos = p, x.sp[i].blick = norm(blick); }
// Ein Schlag oder Schuss in Blickrichtung
static Zaehler hau(Welt& x, int i, int takte = 30) {
    return lauf(x, takte, [&](int t, auto& e) { e[i].angriff = t == 0, e[i].fix = true; });
}

static void pfahl(Welt& x, int k, int wem, V2 p) { x.pf[k] = Pfahl{true, p, 0, wem, 0, 0}, x.pf[k].sorte = x.sp[wem].wahl; }
static void lerne(Welt& x, int i, int wahl) { x.sp[i].gelernt = true, x.sp[i].wahl = wahl; }
static int steif(Welt& x, V2 p, int leben = 60) {  // Knochling, der nur dasteht
    int g = setze(x, Art::Knochling, p);
    x.ge[g].leben = x.ge[g].maxLeben = leben, x.ge[g].z = GZ::Betaeubt, x.ge[g].dauer = 9999;
    return g;
}

int main() {
    w = Werte::lade(lies("data/werte.json"));
    puts("Trommeln trifft rundum, auch hinter ihm");
    {
        auto x = neu({3, -1, -1, -1});
        stelle(x, 0, {0, 0}, {0, 1});
        int a = steif(x, {0, 1.5f}), b = steif(x, {0, -1.5f}), c = steif(x, {5, 0});
        hau(x, 0);
        PRUEFE(x.ge[a].leben < 60 && x.ge[b].leben < 60 && x.ge[c].leben == 60);
    }
    puts("ZL stellt einen Pfahl vor ihn, höchstens zwei, der dritte ersetzt den ältesten");
    {
        auto x = neu({3, -1, -1, -1});
        V2 erster;
        for (int n = 0; n < 3; n++) {
            stelle(x, 0, {-6.f + n * 6, 0}, {0, 1});
            auto z = lauf(x, 90, [](int t, auto& e) { e[0].abwehr = t < 3; });
            PRUEFE(z[EA::PfahlSteht] == 1);
            int da = 0;
            for (auto& q : x.pf) da += q.lebt;
            PRUEFE(da == std::min(n + 1, 2));
            if (!n) erster = x.pf[0].pos;
        }
        for (auto& q : x.pf) PRUEFE(!q.lebt || laenge(q.pos - erster) > 1);
    }
    puts("Von selbst schlägt ein Totem langsam und halb so stark, aber nur, wenn jemand Waches da ist");
    {
        auto x = neu({3, -1, -1, -1});
        stelle(x, 0, {9, 6}, {0, 1});
        pfahl(x, 0, 0, {-4, 0});
        auto z = ruhig(x, 400);
        PRUEFE(!z[EA::PfahlWelle]);
        int g = steif(x, {-4, 1});
        x.ge[g].z = GZ::Schlaeft;
        z = ruhig(x, 200);
        PRUEFE(!z[EA::PfahlWelle] && x.ge[g].leben == 60);
        g = steif(x, {-4, -1});
        z = ruhig(x, int(w.k.pfahl_selbst) * 3 + 5);
        PRUEFE(z[EA::PfahlWelle] >= 3 && z[EA::PfahlWelle] <= 4);
        const int je = (60 - x.ge[g].leben) / z[EA::PfahlWelle];
        x.schlagPfahl(0, 0);
        PRUEFE(je > 0 && 60 - x.ge[g].leben > z[EA::PfahlWelle] * je + je);
        printf("  von selbst %d, getrommelt %d\n", je, 60 - x.ge[g].leben - z[EA::PfahlWelle] * je);
    }
    puts("Donner betäubt nur, wenn jemand trommelt");
    {
        auto x = neu({3, -1, -1, -1});
        lerne(x, 0, DONNER);
        pfahl(x, 0, 0, {0, 0});
        int g = setze(x, Art::Krieger, {2, 0});
        x.ge[g].leben = 60;
        x.schlagPfahl(0, -1);
        PRUEFE(x.ge[g].leben < 60 && x.ge[g].z != GZ::Betaeubt);
        x.schlagPfahl(0, 0);
        PRUEFE(x.ge[g].z == GZ::Betaeubt);
    }
    puts("A trommelt nur. Ein Totem baut erst die Abwehrtaste, der nächste Schlag weckt es");
    {
        auto x = neu({3, -1, -1, -1});
        stelle(x, 0, {0, 0}, {0, 1});
        int g = steif(x, {0, 4});
        for (int k = 0; k < 5; k++) PRUEFE(!hau(x, 0)[EA::PfahlSteht]);
        PRUEFE(x.ge[g].leben == 60);
        auto z = lauf(x, 60, [](int t, auto& e) { e[0].abwehr = t < 3; });
        PRUEFE(z[EA::PfahlSteht] == 1);
        z = hau(x, 0);
        PRUEFE(z[EA::PfahlSteht] == 0 && z[EA::PfahlRuf] == 1 && z[EA::PfahlWelle] == 1 && x.ge[g].leben < 60);
    }
    puts("Voll geladen rollt ein Totem geradeaus: Es wirft Kleine um, weckt Totems auf dem Weg und lässt keins stehen");
    {
        auto x = neu({3, -1, -1, -1});
        stelle(x, 0, {0, 5}, {0, -1});
        const int a = steif(x, {0, 1}, 600), b = steif(x, {0, -2}, 600), c = steif(x, {4, 0}, 600);
        x.ge[a].z = x.ge[b].z = GZ::Pause, x.ge[a].dauer = x.ge[b].dauer = 999;
        bool rollt = false, um = false;
        auto z = lauf(x, 160, [&](int t, auto& e) {
            e[0].angriff = t < 70;
            for (auto& s : x.gs) rollt |= s.lebt && s.rollt;
            um |= x.ge[a].z == GZ::Betaeubt;
        });
        PRUEFE(rollt && um && x.ge[a].leben < 600 && x.ge[b].leben < 600 && x.ge[c].leben == 600 && !z[EA::PfahlSteht]);
    }
    puts("Trommeln wirkt aus der Ferne, aber nicht beliebig weit, und nur auf eigene Totems");
    for (float weg : {7.f, 11.f}) {
        auto x = neu({3, 3, -1, -1});
        stelle(x, 0, {-6, 0}, {0, 1}), stelle(x, 1, {9, 7}, {0, 1});
        pfahl(x, 0, 0, {-6 + weg, 0}), pfahl(x, 1, 1, {-6, 4});
        auto z = hau(x, 0);
        PRUEFE(z[EA::PfahlWelle] == (weg < 9) && z[EA::PfahlRuf] == (weg < 9) && x.pf[1].ruhe == 0);
    }
    puts("Haut ein Freund darauf, ist die Welle stärker und weiter");
    {
        int weh[2], fern[2];
        for (int wer : {0, 1}) {
            auto x = neu({3, 0, -1, -1});
            stelle(x, 0, {-9, 6}, {0, 1}), stelle(x, 1, {9, 6}, {0, 1});
            pfahl(x, 0, 0, {0, 0});
            int g = steif(x, {1.5f, 0}), h = steif(x, {0, w.k.pfahl_radius + .55f});
            x.schlagPfahl(0, wer);
            weh[wer] = 60 - x.ge[g].leben, fern[wer] = 60 - x.ge[h].leben;
        }
        PRUEFE(weh[1] > weh[0] && !fern[0] && fern[1]);
        printf("  %d %d, fern %d %d\n", weh[0], weh[1], fern[0], fern[1]);
    }
    puts("Jeder Held weckt ihn: Schwert, Hammer, Speer, Zauber, Pfeil, Trommel. Der Schuss fliegt weiter");
    for (int held : {0, 1, 2, 3})
        for (int wahl : {-1, 0, 1, 2}) {
            auto x = neu({held, 3, -1, -1});
            if (wahl >= 0) lerne(x, 0, wahl);
            stelle(x, 0, {0, 0}, {0, -1}), stelle(x, 1, {9, 7}, {0, 1});
            pfahl(x, 0, 1, {0, -1.4f});
            int g = steif(x, {1.6f, -2.6f}), h = steif(x, {0, -3.8f});
            auto z = hau(x, 0, 50);
            PRUEFE(z[EA::PfahlWelle] == 1);
            PRUEFE(x.ge[g].leben < 60);
            if (held == 1 || held == 2) PRUEFE(60 - x.ge[h].leben > 60 - x.ge[g].leben);  // Welle und Schuss
        }
    puts("Aufgeladene Schläge, Wirbel, Schildstoß und Bombe wecken ihn auch");
    for (int wahl : {-1, 0, 1, 2}) {
        auto x = neu({0, 3, -1, -1});
        if (wahl >= 0) lerne(x, 0, wahl);
        stelle(x, 0, {0, 0}, {0, -1}), stelle(x, 1, {9, 7}, {0, 1});
        pfahl(x, 0, 1, {0, -1.8f});
        x.pf[0].ruhe = 95;  // der erste, leichte Schlag zählt nicht
        auto z = lauf(x, 150, [](int t, auto& e) { e[0].angriff = t > 2 && t < 100, e[0].fix = true; });
        PRUEFE(z[EA::PfahlWelle] == 1);
    }
    {
        auto x = neu({0, 3, 2, -1});
        stelle(x, 0, {0, 0}, {0, -1}), stelle(x, 1, {9, 7}, {0, 1}), stelle(x, 2, {-9, 0}, {0, -1});
        pfahl(x, 0, 1, {0, -1.6f}), pfahl(x, 1, 1, {-9, -4});
        x.sp[0].energie = 100;
        auto z = lauf(x, 40, [](int t, auto& e) { e[0].spezial = t == 0; });
        PRUEFE(z[EA::PfahlWelle] == 1);
        x.pf[0].ruhe = 0;
        z = lauf(x, 40, [](int t, auto& e) { e[0].abwehr = true, e[0].angriff = t == 25; });
        PRUEFE(z[EA::PfahlWelle] == 1);
        z = lauf(x, 90, [](int t, auto& e) { e[2].abwehr = t < 8; });
        PRUEFE(z[EA::Explosion] == 1 && z[EA::PfahlWelle] == 1);
    }
    puts("Danach ruht er kurz, wildes Draufhauen löst keine Flut aus");
    {
        auto x = neu({3, 3, 0, 0});
        for (int i = 0; i < 4; i++) stelle(x, i, V2{sinf(i * 1.57f), cosf(i * 1.57f)} * 1.3f, {0, 1});
        pfahl(x, 0, 0, {0, 0});
        auto z = lauf(x, 600, [](int t, auto& e) {
            for (auto& q : e) q.angriff = t % 8 < 3, q.fix = true;
        });
        PRUEFE(z[EA::PfahlWelle] >= 9 && z[EA::PfahlWelle] <= 600 / int(w.k.pfahl_ruhe) + 1);
    }
    puts("Donner betäubt, Kraft macht Freunde stärker und Tamo selbst halb so viel");
    {
        auto x = neu({3, -1, -1, -1});
        lerne(x, 0, DONNER);
        stelle(x, 0, {0, 0}, {0, -1});
        pfahl(x, 0, 0, {0, -1.6f});
        int g = setze(x, Art::Krieger, {0, -4});
        x.ge[g].leben = 60;
        hau(x, 0, 20);
        PRUEFE(x.ge[g].z == GZ::Betaeubt && x.ge[g].leben == 60 - int(w.k.donner_schaden));
    }
    {
        auto x = neu({0, 3, 2, -1});
        lerne(x, 1, KRAFT);
        stelle(x, 0, {0, 0}, {0, -1}), stelle(x, 1, {9, 7}, {0, 1}), stelle(x, 2, {1.5f, 0}, {0, 1});
        pfahl(x, 0, 1, {0, -1.4f});
        auto z = hau(x, 0, 25);
        PRUEFE(z[EA::Mut] == 2 && x.sp[0].mut > 100 && x.sp[2].mut > 100 && !x.sp[1].mut);
        int g = steif(x, {0, -1.6f});
        x.pf[0].lebt = false;
        x.sp[0].kombo = x.sp[0].komboZeit = 0;
        x.ge[g].z = GZ::Pause;
        hau(x, 0, 12);
        PRUEFE(60 - x.ge[g].leben == int(std::lround(w.waffe[0].schaden * w.k.mut_kraft)));
        ruhig(x, 400);
        PRUEFE(!x.sp[0].mut);
    }
    puts("Voll aufgeladen antworten alle eigenen Pfähle, egal wie weit, aber nicht die eines anderen");
    {
        auto x = neu({3, 3, -1, -1});
        stelle(x, 0, {0, 0}, {0, 1}), stelle(x, 1, {9, 7}, {0, 1});
        pfahl(x, 0, 0, {-9.4f, 0}), pfahl(x, 1, 0, {9, -6}), pfahl(x, 2, 1, {5, 0});
        auto z = lauf(x, 130, [](int t, auto& e) { e[0].angriff = t > 2 && t < 90; });
        PRUEFE(z[EA::PfahlWelle] == 2 && x.pf[2].ruhe == 0);
    }
    puts("X: Das große Totem kommt zu den anderen dazu und schlägt von selbst: Herz heilt, Kraft macht stark, Donner betäubt");
    for (int art : {DONNER, HERZ, KRAFT})
        for (Stufe st : {Stufe::Mittel, Stufe::Hardcore}) {
            auto x = neu({3, 0, 2, -1}, st);
            lerne(x, 0, art);
            stelle(x, 0, {0, 0}, {0, 1}), stelle(x, 1, {1.5f, 2}, {0, 1}), stelle(x, 2, {9, 6}, {0, 1});
            const int g = steif(x, {-9, -7}, 9000), nah = setze(x, Art::Krieger, {-1.5f, 2.5f});
            x.ge[nah].leben = x.ge[nah].maxLeben = 9000, x.ge[nah].netz = 0;
            pfahl(x, 0, 0, {-3, -6}), pfahl(x, 1, 0, {3, -6});
            for (int i = 0; i < 3; i++) x.sp[i].leben = 50;
            x.sp[0].energie = 100, x.sp[0].herzVorrat = 0, x.sp[0].herzUhr = -99999;
            int wellen = 0, da = 0, riesen = 0, lahm = 0;
            auto schritt = [&](bool druck) {
                std::array<Eingabe, 4> e{};
                e[0].spezial = druck;
                for (int i = 0; i < 3; i++) x.sp[i].schutz = 9;
                x.ge[nah].pos = {-1.5f, 2.5f}, x.ge[g].pos = {-9, -7};
                x.tick(e);
                for (auto& q : x.ereignisse) wellen += q.art == EA::PfahlWelle;
                lahm += x.ge[nah].z == GZ::Betaeubt;
            };
            for (int t = 0; t < 20; t++) schritt(t == 0);
            for (auto& q : x.pf) da += q.lebt, riesen += q.lebt && q.riese > 0 && q.sorte == art;
            PRUEFE(da == 3 && riesen == 1 && x.sp[0].energie < 60);
            for (int t = 0; t < 300; t++) schritt(false);
            PRUEFE(wellen >= (st == Stufe::Hardcore ? 2 : 4));
            PRUEFE(x.sp[1].leben == 50 + (art == HERZ ? wellen * int(w.k.totem_heilt) : 0));       // Freund: jede Welle
            PRUEFE(x.sp[0].leben == 50 + (art == HERZ ? wellen / 2 * int(w.k.totem_heilt) : 0));  // Tamo selbst: jede zweite
            PRUEFE(x.sp[2].leben == 50 && !x.sp[2].mut);
            PRUEFE((x.sp[1].mut > 0) == (art == KRAFT) && (x.sp[0].mut > 0) == (art == KRAFT));
            if (art == KRAFT) PRUEFE(std::fabs(x.sp[1].mutMal - w.k.mut_gross) < .01f && x.sp[0].mutMal < x.sp[1].mutMal && x.sp[0].mutMal > 1.1f);
            PRUEFE((lahm > 0) == (art == DONNER));
            printf("  Sorte %d, Stufe %d: %d Wellen, betäubt %d Takte, Schaden %d\n", art, int(st), wellen, lahm, 9000 - x.ge[nah].leben);
            for (int t = 0; t < 140; t++) schritt(false);
            da = 0;
            for (auto& q : x.pf) da += q.lebt;
            PRUEFE(da == 2 && x.sp[0].z == SZ::Frei);
        }
    puts("Wechsel mitten im Kampf: Jedes Totem bleibt, was es ist, und die Abwehrtaste baut das gewählte dazu");
    {
        auto x = neu({3, 0, -1, -1});
        PRUEFE(x.sp[0].gelernt && x.sp[0].wahl == DONNER);
        stelle(x, 0, {0, 0}, {0, 1}), stelle(x, 1, {1, 1}, {0, 1});
        steif(x, {0, 4}, 9000);
        lauf(x, 80, [](int t, auto& e) { e[0].abwehr = t < 3; });
        auto z = lauf(x, 150, [](int t, auto& e) { e[0].kreuz = t == 5 ? 2 : -1, e[0].abwehr = t == 60; });
        PRUEFE(z[EA::Wechsel] == 1 && x.sp[0].wahl == HERZ);
        int art[3] = {};
        for (auto& q : x.pf)
            if (q.lebt) art[q.sorte]++;
        PRUEFE(art[DONNER] == 1 && art[HERZ] == 1 && !art[KRAFT]);
        lauf(x, 150, [](int t, auto& e) { e[0].kreuz = t == 5 ? 2 : -1, e[0].abwehr = t == 60; });
        art[0] = art[1] = art[2] = 0;
        for (auto& q : x.pf)
            if (q.lebt) art[q.sorte]++;
        PRUEFE(!art[DONNER] && art[HERZ] == 1 && art[KRAFT] == 1);  // das älteste geht
        lauf(x, 90, [](int t, auto& e) { e[0].abwehr = t < 3; });
        art[0] = art[1] = art[2] = 0;
        for (auto& q : x.pf)
            if (q.lebt) art[q.sorte]++;
        PRUEFE(art[HERZ] == 1 && art[KRAFT] == 1);  // ein zweites derselben Sorte zieht nur um
        lauf(x, 10, [](int t, auto& e) { e[0].naechster = e[0].fix = t < 3; });  // halber Controller, quer
        PRUEFE(x.sp[0].wahl == DONNER && x.sp[0].anvisiert < 0);
    }
    puts("Runa darf mitten im Kampf nicht wechseln");
    {
        auto x = neu({0, -1, -1, -1});
        lerne(x, 0, 0), steif(x, {0, 4});
        lauf(x, 20, [](int t, auto& e) { e[0].kreuz = t == 5 ? 2 : -1; });
        PRUEFE(x.sp[0].wahl == 0);
    }
    puts("Kleine Herz-Totems teilen sich einen Vorrat und heilen nur im Kampf");
    {
        auto x = neu({3, 0, 2, -1});
        lerne(x, 0, HERZ);
        stelle(x, 0, {0, 0}, {0, 1}), stelle(x, 1, {1, 1}, {0, 1}), stelle(x, 2, {-1, 1}, {0, 1});
        pfahl(x, 0, 0, {0, 1}), pfahl(x, 1, 0, {0, -1});
        x.sp[1].leben = x.sp[2].leben = 50;
        ruhig(x, 600);
        PRUEFE(x.sp[1].leben == 50 && x.sp[2].leben == 50);  // kein Gegner da
        steif(x, {-9, -7}, 9000);
        const int takte = 1200;
        lauf(x, takte, [&](int, auto&) { x.pf[0].t = x.pf[1].t = 20; });
        const int bekam = x.sp[1].leben + x.sp[2].leben - 100;
        printf("  zwei Totems, 20 Sekunden: %d halbe Herzen\n", bekam);
        PRUEFE(bekam >= int(w.k.herz_vorrat) && bekam <= int(w.k.herz_vorrat + takte / w.k.herz_nach) + 1);
    }
    puts("Mut: Zwei gleiche wirken nicht doppelt, die stärkere zählt");
    {
        auto x = neu({0, -1, -1, -1});
        x.staerken(0, 100, 1.5f), x.staerken(0, 200, 1.3f);
        PRUEFE(x.sp[0].mut == 100 && x.sp[0].mutMal == 1.5f);
        x.staerken(0, 60, 1.5f);
        PRUEFE(x.sp[0].mut == 100);
        x.staerken(0, 60, 1.6f);
        PRUEFE(x.sp[0].mut == 60);
    }
    puts("Trommeln am Riesentotem bremst seine Heilung nicht");
    {
        auto x = neu({3, 0, -1, -1});
        stelle(x, 0, {0, 0}, {0, 1}), stelle(x, 1, {1.5f, 2}, {0, 1});
        lerne(x, 0, HERZ), steif(x, {-9, -7}, 9000);
        x.sp[1].leben = 50, x.sp[0].energie = 100;
        lauf(x, 440, [](int t, auto& e) { e[0].spezial = t == 0, e[0].angriff = t > 40 && t % 14 < 4; });
        PRUEFE(x.sp[1].leben >= 50 + 5 * int(w.k.totem_heilt));
        for (int alle = 24; alle < 34; alle++) {  // sich selbst heilt er nur bei jeder zweiten eigenen Welle, egal wie er trommelt
            auto y = neu({3, 0, -1, -1});
            stelle(y, 0, {0, 0}, {0, 1}), stelle(y, 1, {1.5f, 2}, {0, 1});
            lerne(y, 0, HERZ), steif(y, {-9, -7}, 9000);
            y.sp[0].maxLeben = 40, y.sp[0].leben = 10, y.sp[0].energie = 100;
            int trommelt = 0;
            lauf(y, 440, [&](int t, auto& e) { e[0].spezial = t == 0, e[0].angriff = t > 40 && t % alle < 4, trommelt += e[0].angriff; });
            PRUEFE(trommelt > 20 && y.sp[0].leben > 10 && y.sp[0].leben <= 10 + 4 * int(w.k.totem_heilt));
        }
    }
    puts("Donner wirft den Topfling um, liegende Socken bleiben liegen");
    {
        auto x = neu({3, -1, -1, -1});
        lerne(x, 0, DONNER);
        stelle(x, 0, {0, 0}, {0, -1});
        pfahl(x, 0, 0, {0, -1.6f});
        int g = setze(x, Art::Topfling, {0, -3.4f});
        x.ge[g].blick = {0, 1};
        hau(x, 0, 14);
        PRUEFE(ungedeckt(x.ge[g]));
        int s = setze(x, Art::Socke, {1.5f, -2.4f});
        x.ge[s].flach = true, x.ge[s].leben = 1, x.pf[0].ruhe = 0;
        x.ge[x.ge[s].paar].pos = {9, 7};
        hau(x, 0, 14);
        PRUEFE(x.ge[s].lebt && x.ge[s].flach);
    }
    puts("Pfähle und Mut verschwinden bei einem neuen Versuch und stehen nicht ewig");
    {
        auto x = neu({3, -1, -1, -1});
        pfahl(x, 0, 0, {0, 0});
        ruhig(x, PFAHL_STEHT + 5);
        PRUEFE(!x.pf[0].lebt);
        pfahl(x, 0, 0, {0, 0}), x.sp[0].mut = 200;
        x.sp[0].leben = 0, x.sp[0].z = SZ::Blase, x.sp[0].t = 0;
        auto z = ruhig(x, 130);
        PRUEFE(z[EA::Neustart] == 1 && !x.pf[0].lebt && !x.sp[0].mut);
    }
    puts("Donner betäubt denselben Gegner nicht pausenlos, Schwere kürzer");
    for (Art a : {Art::Knochling, Art::Krieger}) {
        auto x = neu({3, -1, -1, -1});
        lerne(x, 0, DONNER);
        pfahl(x, 0, 0, {0, 0});
        int g = setze(x, a, {1.2f, 0}), lahm = 0;
        x.ge[g].maxLeben = x.ge[g].leben = 9000;
        x.sp[0].pos = {-8, 5};
        for (int t = 0; t < 600; t++) {
            if (x.pf[0].ruhe == 0 && x.pf[0].lebt) x.schlagPfahl(0, 0);
            x.ge[g].pos = {1.2f, 0};
            ruhig(x, 1);
            lahm += x.ge[g].z == GZ::Betaeubt;
        }
        PRUEFE(lahm > 60 && lahm < (a == Art::Krieger ? 130 : 330));
    }
    puts("Fremdes Trommeln und Eisstern wecken Pfähle auch, unverwundbare Bosse zählen nicht");
    {
        auto x = neu({3, 3, 1, -1});
        pfahl(x, 0, 0, {0, 0});
        stelle(x, 0, {-8, 5}, {0, 1}), stelle(x, 1, {1.2f, 0}, {1, 0}), stelle(x, 2, {8, 5}, {1, 0});
        int fremd = 0;
        for (int t = 0; t < 30; t++) {
            lauf(x, 1, [&](int, auto& e) { e[1].angriff = t == 0; });
            for (auto& q : x.ereignisse) fremd += q.art == EA::PfahlWelle && laenge(q.pos) < .2f && q.nach.z == 1;
        }
        PRUEFE(fremd >= 1);
        auto y = neu({3, 1, -1, -1});
        lerne(y, 1, EIS);
        pfahl(y, 0, 0, {0, 0});
        stelle(y, 0, {-8, 5}, {0, 1}), stelle(y, 1, {-4.6f, -1.5f}, {1, 0});
        steif(y, {0, -1.5f}, 900);
        auto z = lauf(y, 160, [&](int t, auto& e) { e[1].angriff = t < 70, e[1].fix = true; });
        PRUEFE(z[EA::Explosion] >= 1 && z[EA::PfahlWelle] >= 1);
    }
    puts("Mut in der Pause gibt Kraft, aber keine Punkte.");
    {
        auto x = neu({3, 0, -1, -1});
        lerne(x, 0, KRAFT);
        pfahl(x, 0, 0, {0, 0});
        stelle(x, 0, {1, 0}, {-1, 0}), stelle(x, 1, {-1, 0}, {1, 0});
        x.kampf = 0;
        int war = x.punkte(0);
        x.schlagPfahl(0, 0);
        PRUEFE(x.sp[1].mut > 0 && x.punkte(0) == war);
    }
    puts("Pfähle am Weg bleiben zurück, wenn der Kampf beginnt. Computer lassen Schläfer schlafen");
    {
        auto plan = LevelPlan::lade(lies("data/level-2-1.json"), "2-1");
        Welt x;
        x.starteLevel(w, plan, Stufe::Mittel, {3, -1, -1, -1}, 5);
        auto& f = plan.kampf[0].f;
        x.pf[0] = Pfahl{true, {f.a.x - 5, f.mitte().z}, 0, 0, 0, 0};
        x.sp[0].pos = f.mitte();
        ruhig(x, 5);
        PRUEFE(x.kampf == 0 && !x.pf[0].lebt);
        auto y = neu({0, 3, -1, -1});
        pfahl(y, 0, 1, {0, 0});
        stelle(y, 0, {-1, 0}, {1, 0}), stelle(y, 1, {-9, 6}, {0, 1});
        int g = setze(y, Art::Knochling, {1.6f, 0}), h = setze(y, Art::Knochling, {-9, -6});
        y.ge[g].z = GZ::Schlaeft, y.ge[h].leben = 9000;
        lauf(y, 200, [&](int, auto& e) { e[0] = computerspieler(y, 0, 1.f); });
        PRUEFE(y.ge[g].lebt && y.ge[g].z == GZ::Schlaeft);
    }
    puts("Computerspieler benutzt die Pfähle und schafft die Arena allein, auch Freunde schlagen darauf");
    for (int n : {1, 4}) {
        Welt x;
        x.starte(w, Stufe::Mittel, n == 1 ? std::array<int, 4>{3, -1, -1, -1} : std::array<int, 4>{0, 1, 2, 3}, 11);
        int steht = 0, eigen = 0, fremd = 0;
        for (int t = 0; t < TAKT * 60 * 10 && !x.gewonnen; t++) {
            std::array<Eingabe, 4> e;
            for (int i = 0; i < n; i++) e[i] = computerspieler(x, i, .8f);
            x.tick(e);
            for (auto& q : x.ereignisse) {
                steht += q.art == EA::PfahlSteht;
                if (q.art == EA::PfahlWelle && q.nach.z >= 0) (x.sp[int(q.nach.z)].held == Held::Schnitzer ? eigen : fremd)++;
            }
        }
        printf("  %d Helden: %s, %.1f min, %d Neustarts, %d Pfähle, %d eigene und %d fremde Wellen\n", n,
               x.gewonnen ? "geschafft" : "NICHT geschafft", x.takt / 3600., x.versuche, steht, eigen, fremd);
        PRUEFE(x.gewonnen && steht > 5 && eigen > 10 && (n == 1 || fremd > 5));
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
