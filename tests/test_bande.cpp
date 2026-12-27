// Staubbande: Topfling, Trommelmaus, Flatterling, Pustepilz und Sockenpaar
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

int main() {
    w = Werte::lade(lies("data/werte.json"));
    puts("Topfling: von vorn prallt es ab, von hinten nicht");
    for (int held : {0, 1, 2}) {
        for (bool hinten : {false, true}) {
            auto x = neu({held, -1, -1, -1});
            int g = setze(x, Art::Topfling, {0, 0});
            x.ge[g].blick = hinten ? V2{0, -1} : V2{0, 1};
            stelle(x, 0, {0, 1.4f}, {0, -1});
            auto z = hau(x, 0, 12);
            const bool heil = x.ge[g].leben == x.ge[g].maxLeben;
            PRUEFE(heil == !hinten);
            PRUEFE((z[EA::Abprall] > 0) == !hinten);
        }
    }
    puts("Topfling: nach fünf gehaltenen Schlägen wankt er, nach seinem Stoß steht er offen da");
    {
        auto x = neu();
        int g = setze(x, Art::Topfling, {0, 0});
        x.ge[g].blick = {0, 1};
        int ab = 0;
        for (int n = 0; n < 12 && x.ge[g].z != GZ::Betaeubt; n++) {
            x.ge[g].z = GZ::Laeuft, x.ge[g].t = 0;
            stelle(x, 0, x.ge[g].pos + V2{0, 1.4f}, {0, -1});
            ab += hau(x, 0, 40)[EA::Abprall];
        }
        PRUEFE(ab == DECKEL_HAELT);
        PRUEFE(x.ge[g].z == GZ::Betaeubt && ungedeckt(x.ge[g]));
        stelle(x, 0, x.ge[g].pos + V2{0, 1.4f}, {0, -1});
        hau(x, 0, 12);
        PRUEFE(x.ge[g].leben < x.ge[g].maxLeben);
        auto y = neu();
        g = setze(y, Art::Topfling, {0, 0});
        y.ge[g].blick = {0, 1};
        stelle(y, 0, {0, 1.3f}, {0, -1});
        bool stand = false;
        lauf(y, 200, [&](int, auto&) { stand |= y.ge[g].z == GZ::Pause && ungedeckt(y.ge[g]); });
        PRUEFE(stand);
        PRUEFE(y.sp[0].verloren > 0);
    }
    puts("Topfling: Schildstoß und Druckwelle öffnen ihn");
    {
        auto x = neu();
        int g = setze(x, Art::Topfling, {0, 0});
        x.ge[g].blick = {0, 1};
        stelle(x, 0, {0, 1.3f}, {0, -1});
        lauf(x, 30, [](int t, auto& e) { e[0].abwehr = t < 28, e[0].angriff = t >= 12 && t < 14, e[0].fix = true; });
        PRUEFE(ungedeckt(x.ge[g]));
    }
    puts("Topfling: dreht sich so langsam, dass man um ihn herumkommt");
    {
        auto x = neu();
        int g = setze(x, Art::Topfling, {0, 0});
        x.ge[g].blick = {0, 1};
        stelle(x, 0, {0, -3}, {0, 1});
        ruhig(x, 30);
        PRUEFE(x.ge[g].blick.z > 0);
    }
    puts("Trommelmaus: treibt andere an, flieht vor Helden und gibt allein auf");
    {
        auto x = neu();
        int m = setze(x, Art::Trommelmaus, {0, -6}), k = setze(x, Art::Knochling, {2, -5});
        stelle(x, 0, {0, 6}, {0, -1});
        auto z = ruhig(x, 60);
        PRUEFE(z[EA::Trommel] >= 1);
        PRUEFE(x.ge[k].munter > 0 && x.ge[m].munter == 0);
        const float mit = x.lauftempo(x.ge[k]);
        x.ge[k].munter = 0;
        PRUEFE(mit > x.lauftempo(x.ge[k]) * 1.3f);
        stelle(x, 0, x.ge[m].pos + V2{0, 3}, {0, -1});
        const float vor = laenge(x.ge[m].pos - x.sp[0].pos);
        ruhig(x, 30);
        PRUEFE(laenge(x.ge[m].pos - x.sp[0].pos) > vor);
        x.ge[k].lebt = false;
        ruhig(x, 5);
        const V2 hier = x.ge[m].pos;
        z = ruhig(x, 120);
        PRUEFE(x.ge[m].bange && z[EA::Trommel] == 0 && laenge(x.ge[m].pos - hier) < .1f);
    }
    puts("Flatterling: kreist, stürzt auf eine angesagte Stelle und sitzt danach am Boden");
    {
        auto x = neu();
        int g = setze(x, Art::Flatterling, {0, -3.4f});
        stelle(x, 0, {0, 0}, {0, -1});
        float nah = 9;
        int sturz = -1, traf = 0;
        lauf(x, 400, [&](int t, auto&) {
            if (x.ge[g].z == GZ::Laeuft && sturz < 0) nah = std::min(nah, laenge(x.ge[g].pos - x.sp[0].pos));
            if (x.ge[g].z == GZ::Ansage && sturz < 0) sturz = t;
            traf |= sturz >= 0 && x.ge[g].z == GZ::Pause;
        });
        PRUEFE(nah > 2.2f);
        PRUEFE(sturz > 0 && traf);
        PRUEFE(x.sp[0].verloren > 0);  // blieb stehen
        auto y = neu();
        g = setze(y, Art::Flatterling, {0, -3.4f});
        stelle(y, 0, {0, 0}, {0, -1});
        lauf(y, 400, [&](int, auto& e) {  // geht weg, sobald der Kreis erscheint
            if (y.ge[g].z == GZ::Ansage) e[0].weg = {1, 0};
        });
        PRUEFE(y.sp[0].verloren == 0);
    }
    puts("Flatterling: ein Pfeil zählt doppelt und holt ihn herunter, sein Sturz fällt aus");
    {
        for (int held : {1, 2}) {
            auto x = neu({held, -1, -1, -1}, Stufe::Hardcore);
            int g = setze(x, Art::Flatterling, {0, -4});
            x.ge[g].leben = x.ge[g].maxLeben = 40;
            stelle(x, 0, {0, 0}, {0, -1});
            for (int t = 0; t < 300 && x.ge[g].z != GZ::Ansage; t++) x.tick({});
            stelle(x, 0, x.ge[g].pos + V2{0, 2.5f}, {0, -1});
            hau(x, 0, 24);
            const int weg = 40 - x.ge[g].leben;
            PRUEFE(weg == (held == 2 ? 2 : 1) * w.held[held].schaden);
            PRUEFE((x.ge[g].z == GZ::Betaeubt) == (held == 2));
            for (auto& f : x.gf) PRUEFE(!f.lebt);
        }
    }
    puts("Pustepilz: ohne Zutun pufft er neben dem Helden, weggeschossen trifft er nur die Bande");
    {
        auto x = neu();
        setze(x, Art::Pustepilz, {0, -1.5f});
        stelle(x, 0, {0, 0}, {0, 1});
        auto z = ruhig(x, 160);
        PRUEFE(z[EA::Puff] == 1 && x.gegnerzahl() == 0);
        PRUEFE(x.sp[0].verloren > 0);
        for (int held : {0, 1, 2}) {
            auto y = neu({held, -1, -1, -1});
            int p = setze(y, Art::Pustepilz, {0, -1.4f}), k = setze(y, Art::Knochling, {0, -5}),
                l = setze(y, Art::Topfling, {.9f, -5.4f});
            for (int g : {k, l}) y.ge[g].netz = y.ge[g].dauer = 400, y.ge[g].z = GZ::Betaeubt;
            stelle(y, 0, {0, 0}, {0, -1});
            const int punkte = y.sp[0].punkte;
            z = hau(y, 0, 90);
            PRUEFE(z[EA::Kick] == 1 && z[EA::Puff] == 1);
            PRUEFE(!y.ge[p].lebt);
            PRUEFE(y.ge[k].leben <= y.ge[k].maxLeben / 2 || !y.ge[k].lebt);
            PRUEFE(y.ge[l].leben <= y.ge[l].maxLeben / 2 || !y.ge[l].lebt);
            PRUEFE(y.sp[0].verloren == 0 && y.sp[0].punkte > punkte);
            for (auto& f : y.gf) PRUEFE(!f.lebt);
        }
    }
    puts("Pustepilz: Kettenreaktion, und ein Schild schießt ihn zurück");
    {
        auto x = neu();
        for (int i = 0; i < 4; i++) setze(x, Art::Pustepilz, {0, -1.4f - i * 1.6f});
        stelle(x, 0, {0, 0}, {0, -1});
        auto z = hau(x, 0, 300);
        PRUEFE(z[EA::Puff] == 4 && x.gegnerzahl() == 0);
        PRUEFE(x.sp[0].verloren == 0);
        auto y = neu();
        setze(y, Art::Pustepilz, {0, -1.5f});
        stelle(y, 0, {0, 0}, {0, -1});
        z = lauf(y, 200, [](int, auto& e) { e[0].abwehr = true, e[0].fix = true; });
        PRUEFE(z[EA::Puff] == 1 && y.sp[0].verloren == 0);
    }
    puts("Socken: immer zu zweit, die eine hilft der anderen auf");
    {
        auto x = neu();
        int a = setze(x, Art::Socke, {-2, -5}), b = x.ge[a].paar;
        PRUEFE(x.gegnerzahl() == 2 && b >= 0 && x.ge[b].paar == a);
        stelle(x, 0, {8, 6}, {0, -1});
        x.ge[a].leben = 1, x.ge[a].z = GZ::Betaeubt, x.ge[a].dauer = 999;
        stelle(x, 0, x.ge[a].pos + V2{0, 1.4f}, {0, -1});
        const int vorher = x.besiegt;
        auto z = hau(x, 0, 14);
        PRUEFE(z[EA::SockeFaellt] == 1 && x.ge[a].flach && x.ge[a].lebt && x.besiegt == vorher);
        x.sp[0].pos = {9, 7};
        z = ruhig(x, 400);
        PRUEFE(z[EA::SockeHoch] == 1 && !x.ge[a].flach && x.ge[a].leben == x.ge[a].maxLeben / 2);
    }
    puts("Socken: wer beide schafft, hat sie erlöst. Ein Treffer stört beim Aufhelfen");
    {
        auto x = neu();
        int a = setze(x, Art::Socke, {0, -2}), b = x.ge[a].paar;
        x.ge[a].flach = true, x.ge[a].leben = 1, x.ge[a].hilfe = 60;
        x.ge[b].leben = 20, x.ge[b].maxLeben = 20;
        x.ge[b].z = GZ::Betaeubt, x.ge[b].dauer = 999;
        x.ge[b].pos = {1, -2};
        stelle(x, 0, {1, -.6f}, {0, -1});
        hau(x, 0, 12);
        PRUEFE(x.ge[a].hilfe == 0 && x.ge[b].lebt);
        x.ge[b].leben = 1;
        const float punkte = x.teamPunkte;
        hau(x, 0, 40);
        PRUEFE(x.gegnerzahl() == 0 && x.besiegt == 2);
        PRUEFE(std::abs(x.teamPunkte - punkte - 2 * x.anteil(Art::Socke)) < .01f);
        auto y = neu();  // die andere verschwindet auf anderem Weg
        a = setze(y, Art::Socke, {0, -4});
        y.ge[a].flach = true, y.ge[a].leben = 1;
        y.ge[y.ge[a].paar].lebt = false;
        ruhig(y, 3);
        PRUEFE(y.gegnerzahl() == 0);
    }
    puts("Pustepilz: pufft auch, wenn man ihn ohne Pause weiterschlägt");
    for (int pause : {10, 14, 22}) {
        auto x = neu();
        int g = setze(x, Art::Pustepilz, {0, -1.4f});
        stelle(x, 0, {0, 0}, {0, -1});
        auto z = lauf(x, 600, [&](int t, auto& e) {
            if (x.ge[g].lebt) e[0].weg = norm(x.ge[g].pos - x.sp[0].pos);
            e[0].fix = t == 0, e[0].angriff = t % pause < 2;
        });
        PRUEFE(z[EA::Puff] == 1 && z[EA::Kick] < 6);
    }
    puts("Pustepilz: der rote Ring bleibt bei ihm, auch wenn er weggeschoben wird");
    {
        auto x = neu();
        int g = setze(x, Art::Pustepilz, {0, -1.5f});
        stelle(x, 0, {0, 0}, {0, 1});
        for (int t = 0; t < 60 && x.ge[g].z != GZ::Ansage; t++) x.tick({});
        x.ge[g].schub = {0, -14};
        ruhig(x, 20);
        for (auto& f : x.gf) PRUEFE(!f.lebt || laenge(f.pos - x.ge[g].pos) < .3f);
    }
    puts("Topfling: Eis kühlt auch von vorn, bis er festfriert");
    {
        auto x = neu({1, -1, -1, -1});
        x.sp[0].gelernt = true, x.sp[0].wahl = EIS;
        int g = setze(x, Art::Topfling, {0, 0});
        bool fest = false;
        for (int n = 0; n < 4 && !fest; n++) {
            x.ge[g].blick = {0, 1};
            stelle(x, 0, x.ge[g].pos + V2{0, 2.5f}, {0, -1});
            lauf(x, 24, [&](int t, auto& e) { e[0].angriff = t == 0, e[0].fix = true, fest |= x.ge[g].eis > 0; });
        }
        PRUEFE(fest);
    }
    puts("Socken: Schüsse fliegen über die liegende hinweg zur anderen, ein Netz wartet auf die andere");
    for (int held : {1, 2}) {
        auto x = neu({held, -1, -1, -1});
        int a = setze(x, Art::Socke, {0, -3}), b = x.ge[a].paar;
        x.ge[a].flach = true, x.ge[a].leben = 1;
        x.ge[b].pos = {0, -4.1f}, x.ge[b].z = GZ::Betaeubt, x.ge[b].dauer = 999;
        x.ge[b].leben = x.ge[b].maxLeben = 40;
        stelle(x, 0, {0, 0}, {0, -1});
        hau(x, 0, 50);
        PRUEFE(x.ge[b].leben < 40);
        PRUEFE(x.ge[a].t > 20);  // danach richtet sich das Bild: sie legt sich hin
    }
    {
        auto x = neu({2, -1, -1, -1});
        int a = setze(x, Art::Socke, {0, -3});
        x.ge[a].flach = true, x.ge[a].leben = 1;
        x.ge[x.ge[a].paar].pos = {9, 7}, x.ge[x.ge[a].paar].z = GZ::Betaeubt, x.ge[x.ge[a].paar].dauer = 999;
        x.fa[0].lebt = true, x.fa[0].pos = x.ge[a].pos, x.fa[0].t = 100;
        stelle(x, 0, {0, 6}, {0, -1});
        ruhig(x, 20);
        PRUEFE(x.fa[0].lebt);
    }
    puts("Wer neu ist, erscheint zuerst");
    for (std::string nr : {"1-2", "1-3", "1-4", "2-1", "2-3"}) {
        auto p = LevelPlan::lade(lies("data/level-" + nr + ".json"), nr);
        for (size_t k = 0; k < p.kampf.size(); k++) {
            const int neuer = p.kampf[k].neu;
            if (neuer < 0) continue;
            for (size_t n = 0; n < p.kampf[k].wellen.size(); n++) {
                if (!p.kampf[k].wellen[n][neuer]) continue;
                Welt x;
                x.starteLevel(w, p, Stufe::Mittel, {0, 1, -1, -1}, 5);
                x.kampf = x.kampfZahl = int(k);
                for (auto& s : x.sp) s.pos = x.feldMitte();
                x.welle = int(n);
                for (auto& s : x.sp)
                    if (s.aktiv) s.z = SZ::Blase, s.leben = 0;
                bool neuStart = false;  // alle in Blasen: dieselbe Welle beginnt neu
                for (int t = 0; t < 300 && !neuStart; t++) {
                    x.tick({});
                    for (auto& q : x.ereignisse) neuStart |= q.art == EA::Neustart;
                }
                PRUEFE(neuStart);
                PRUEFE(!x.warteschlange.empty() && int(x.warteschlange.back()) == neuer);
            }
        }
    }
    puts("Goldene Kugel: Jeder Held schlägt sie zurück, der Zauberer ist danach benommen");
    for (int held : {0, 1, 2, 3}) {
        auto x = neu({held, -1, -1, -1});
        const int g = setze(x, Art::Zauberer, {0, -5});
        x.ge[g].leben = x.ge[g].maxLeben = 400;
        x.ge[g].zahl = 1;  // der nächste Wurf ist golden
        bool gold = false, zurueck = false, benommen = false;
        stelle(x, 0, {0, 2}, {0, -1});
        for (int t = 0; t < 900 && !benommen; t++) {
            std::array<Eingabe, 4> e{};
            e[0].fix = true;
            if (!zurueck) x.sp[0].pos = {0, 2};
            for (auto& s : x.gs)
                if (s.lebt && s.gold && s.art == GA::Feind)
                    gold = true, e[0].angriff = laenge(s.pos - x.sp[0].pos) < 2.f && t % 2;
            x.tick(e);
            for (auto& q : x.ereignisse) zurueck |= q.art == EA::GoldZurueck;
            benommen = zurueck && x.ge[g].z == GZ::Betaeubt;
        }
        PRUEFE(gold && zurueck && benommen);
        PRUEFE(x.sp[0].leben == x.sp[0].maxLeben);
    }
    puts("Zauberer stellt sich hinter den Topfling, auf Leicht bleibt er frei stehen");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {
        auto x = neu({0, -1, -1, -1}, st);
        const int t = setze(x, Art::Topfling, {-3, -2}), z = setze(x, Art::Zauberer, {-4, -6});
        bool gedeckt = false, wirft = false;
        for (int k = 0; k < 420; k++) {
            stelle(x, 0, {4, 0}, {-1, 0});
            x.sp[0].leben = 200;
            x.ge[t].pos = {-3, -2};
            x.tick({});
            wirft |= gedeckt && x.ge[z].z == GZ::Ansage;
            const V2 a = norm(x.ge[t].pos - x.sp[0].pos), b = norm(x.ge[z].pos - x.ge[t].pos);
            gedeckt |= a.x * b.x + a.z * b.z > .85f && laenge(x.ge[z].pos - x.ge[t].pos) < 2.2f;
        }
        PRUEFE(gedeckt == (st != Stufe::Leicht));
        PRUEFE(wirft == gedeckt);
    }
    puts(
        "Kobold: nach dem zweiten schnellen Treffer springt er weg und steht dann offen da. Danach hat er erst einmal "
        "genug");
    for (Stufe st : {Stufe::Leicht, Stufe::Mittel}) {
        auto x = neu({0, -1, -1, -1}, st);
        const int g = setze(x, Art::Kobold, {0, 0});
        x.ge[g].leben = x.ge[g].maxLeben = 900;
        int haken = 0;
        float weit = 0;
        for (int t = 0; t < 150; t++) {
            std::array<Eingabe, 4> e{};
            if (!haken) stelle(x, 0, x.ge[g].pos + V2{0, 1.2f}, {0, -1});
            e[0].angriff = !haken && t % 14 == 0;
            x.tick(e);
            for (auto& q : x.ereignisse) haken += q.art == EA::Haken;
            if (haken) weit = std::max(weit, laenge(x.ge[g].pos - x.sp[0].pos));
        }
        PRUEFE(haken == (st == Stufe::Leicht ? 0 : 1));
        if (haken) PRUEFE(weit > 2.6f);
    }
    puts("Level: jede neue Art wird genau einmal vorgestellt, bevor sie woanders vorkommt");
    {
        std::array<bool, ARTEN> kennt{};
        for (Art a : {Art::Knochling, Art::Krieger, Art::Zauberer, Art::Schleim, Art::Kobold}) kennt[int(a)] = true;
        for (std::string nr :
             {"1-1", "1-2", "1-3", "1-4", "1-5", "2-1", "2-2", "2-3", "2-4", "2-5", "3-1", "3-2", "3-3", "3-4", "3-5", "4-1", "4-2", "4-3", "4-4", "4-5", "5-1", "5-2", "5-3", "5-4", "5-5", "6-1", "6-2", "6-3", "6-4", "6-5", "7-1", "7-2", "7-3", "7-4", "7-5", "8-1", "8-2", "8-3", "8-4", "8-5", "9-1", "9-2", "9-3", "9-4", "9-5", "W-1", "W-2", "W-3"}) {
            auto p = LevelPlan::lade(lies("data/level-" + nr + ".json"), nr);
            for (auto& k : p.kampf) {
                if (k.neu >= 0) {
                    PRUEFE(!kennt[k.neu]);
                    kennt[k.neu] = true;
                }
                for (auto& s : k.wellen)
                    for (int a = 0; a < ARTEN; a++) {
                        if (s[a] && !kennt[a]) printf("  %s: Art %d noch unbekannt\n", nr.c_str(), a);
                        PRUEFE(!s[a] || kennt[a]);
                    }
            }
        }
        for (int a = 0; a < int(Art::Lunte); a++) PRUEFE(kennt[size_t(a)]);  // danach kommen die, die es nur in der Arena gibt
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
