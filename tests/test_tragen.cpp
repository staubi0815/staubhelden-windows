// Aufheben und werfen: Krug, Kiste, Fass
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
static int geprueft = 0, fehler = 0;
#define PRUEFE(b)                                                      \
    do {                                                               \
        geprueft++;                                                    \
        if (!(b)) fehler++, printf("FEHLER Zeile %d: %s\n", __LINE__, #b); \
    } while (0)
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    return {std::istreambuf_iterator<char>(f), {}};
}
static Werte werte;
static int krug = -1;
// Level 1-1 ohne Gegner, ein Gefäß steht vor dem ersten Helden
static Welt neu(std::array<int, 4> h, BR art = BR::Krug, Fund fund = Fund::Nichts) {
    Welt x;
    x.starteLevel(werte, LevelPlan::lade(lies("data/level-1-1.json"), "1-1"), Stufe::Mittel, h, 3);
    for (auto& g : x.ge) g.lebt = false;
    for (auto& d : x.dinge)
        if (d.art == DA::Bruch || d.art == DA::Haufen) d.fertig = true, d.wer = -1;
    krug = int(x.dinge.size());
    Ding d;
    d.art = DA::Bruch, d.nr = int(art), d.fund = fund;
    x.sp[0].pos = x.sp[0].pos + V2{1.5f, 0}, x.sp[0].blick = {1, 0};
    d.pos = x.sp[0].pos + V2{1.1f, 0};
    x.dinge.push_back(d);
    for (int i = 1; i < 4; i++) x.sp[i].pos = x.sp[0].pos - V2{3, 0};
    return x;
}
struct Zahl {
    int e[600] = {};
    int operator[](EA a) const { return e[int(a)]; }
};
template <class F>
static Zahl lauf(Welt& x, int takte, F f) {
    Zahl z;
    for (int t = 0; t < takte; t++) {
        std::array<Eingabe, 4> e{};
        f(t, e);
        x.tick(e);
        for (auto& q : x.ereignisse) z.e[int(q.art)]++;
    }
    return z;
}
static Zahl ruhig(Welt& x, int n) {
    return lauf(x, n, [](int, auto&) {});
}
static Zahl y(Welt& x, int n = 12, int i = 0) {  // großer Controller: Y hilft nur
    return lauf(x, n, [&](int t, auto& e) { e[i].hilf = t < 3; });
}
static Zahl a(Welt& x, int n = 55, int i = 0) {  // L, dann A
    return lauf(x, n, [&](int t, auto& e) { e[i].fix = t < 2, e[i].angriff = t > 3 && t < 7; });
}
static int gegner(Welt& x, V2 p, int leben = 60, Art art = Art::Knochling) {
    const int g = x.erzeuge(art, p);
    x.ge[g].z = GZ::Pause, x.ge[g].dauer = 9999, x.ge[g].t = 0, x.ge[g].leben = x.ge[g].maxLeben = leben;
    return g;
}
int main() {
    werte = Werte::lade(lies("data/werte.json"));
    puts("Jeder Held hebt Krug, Kiste und Fass mit Y auf und wirft mit A. Sträucher bleiben stehen");
    for (int held = 0; held < 4; held++)
        for (BR art : {BR::Krug, BR::Kiste, BR::Fass, BR::Strauch})
            for (bool quer : {false, true}) {
                auto x = neu({held, -1, -1, -1}, art);
                const V2 wo = x.sp[0].pos;
                auto z = lauf(x, 12, [&](int t, auto& e) { (quer ? e[0].sprung : e[0].hilf) = t < 3; });
                if (art == BR::Strauch) {
                    PRUEFE(!z[EA::Gehoben] && x.sp[0].last < 0);
                    continue;
                }
                PRUEFE(z[EA::Gehoben] == 1 && x.sp[0].last == krug && laenge(x.sp[0].pos - wo) < .3f);
                PRUEFE(x.dinge[krug].fertig && !z[EA::Bruch]);
                const int g = gegner(x, x.sp[0].pos + V2{5, 0});
                z = a(x);
                PRUEFE(z[EA::Geworfen] == 1 && z[EA::LastKracht] == 1 && z[EA::Bruch] == 1 && x.sp[0].last < 0);
                PRUEFE(x.ge[g].leben < 60 && x.sp[0].z == SZ::Frei);
            }
    puts("Fass wiegt schwerer als Kiste, Kiste schwerer als Krug. Der Treffer betäubt");
    {
        int weh[3];
        for (int k = 0; k < 3; k++) {
            auto x = neu({0, -1, -1, -1}, BR(k));
            y(x);
            const int g = gegner(x, x.sp[0].pos + V2{4, 0}), h = gegner(x, x.sp[0].pos + V2{4, 3});
            bool lahm = false;
            lauf(x, 50, [&](int t, auto& e) { e[0].fix = t < 2, e[0].angriff = t > 3 && t < 7, lahm |= x.ge[g].z == GZ::Betaeubt; });
            weh[k] = 60 - x.ge[g].leben;
            PRUEFE(lahm && x.ge[h].leben == 60);
        }
        printf("  Schaden %d %d %d\n", weh[0], weh[1], weh[2]);
        PRUEFE(weh[0] < weh[1] && weh[1] < weh[2]);
    }
    puts("Ohne Gegner fliegt er geradeaus. Was drin war, liegt an der Landestelle");
    {
        auto x = neu({2, -1, -1, -1}, BR::Krug, Fund::Herz);
        y(x);
        const V2 wo = x.sp[0].pos;
        a(x);
        bool da = false;
        for (auto& h : x.ha) da |= h.lebt && h.fund == Fund::Herz && h.pos.x > wo.x + 2.5f;
        PRUEFE(da && x.dinge[krug].fertig);
    }
    puts("Y stellt ihn heil wieder ab, danach lässt er sich noch einmal heben oder zerschlagen");
    {
        auto x = neu({0, -1, -1, -1});
        y(x), ruhig(x, 10);
        auto z = y(x, 20);
        PRUEFE(z[EA::Abgestellt] == 1 && !z[EA::Bruch] && x.sp[0].last < 0 && !x.dinge[krug].fertig);
        z = y(x);
        PRUEFE(z[EA::Gehoben] == 1);
        ruhig(x, 10), y(x, 20);
        z = a(x, 40);
        PRUEFE(z[EA::Bruch] == 1 && z[EA::Geworfen] == 0);
    }
    puts("Getroffen lässt er ihn fallen, in der Blase trägt niemand");
    {
        auto x = neu({0, -1, -1, -1});
        y(x);
        x.sp[0].z = SZ::Getroffen, x.sp[0].t = 0;
        auto z = ruhig(x, 3);
        PRUEFE(z[EA::Bruch] == 1 && x.sp[0].last < 0);
        auto v = neu({0, 1, -1, -1});
        y(v);
        v.sp[0].z = SZ::Blase, v.sp[0].leben = 0, v.sp[0].t = 0;
        z = ruhig(v, 3);
        PRUEFE(z[EA::Bruch] == 1 && v.sp[0].last < 0);
    }
    puts("Beide Hände voll: kein Schild, kein X, keine Rolle, aber springen und aus dem Sprung werfen");
    {
        auto x = neu({0, -1, -1, -1});
        y(x);
        x.sp[0].energie = 100;
        lauf(x, 30, [](int t, auto& e) { e[0].spezial = t < 3, e[0].abwehr = t > 5 && t < 12, e[0].renn = t > 14; });
        PRUEFE(x.sp[0].z == SZ::Frei && x.sp[0].energie == 100 && x.sp[0].last == krug && !x.sp[0].rennt);
        auto z = lauf(x, 60, [](int t, auto& e) { e[0].hoch = t < 10, e[0].angriff = t > 12 && t < 16; });
        PRUEFE(z[EA::Sprung] == 1 && z[EA::Geworfen] == 1 && !z[EA::Sprungschlag] && z[EA::LastKracht] == 1);
    }
    puts("Blase und Truhe gehen vor, auch mit vollen Händen befreit man Freunde");
    {
        auto x = neu({0, 1, -1, -1});
        x.sp[1].z = SZ::Blase, x.sp[1].leben = 0, x.sp[1].pos = x.sp[0].pos + V2{0, 1.2f};
        lauf(x, 20, [](int, auto& e) { e[0].hilf = true; });
        PRUEFE(x.sp[0].last < 0 && x.sp[1].rettung > 0);
        x.sp[1].z = SZ::Frei, x.sp[1].leben = 5, x.sp[1].pos = x.sp[0].pos - V2{5, 0}, x.sp[1].rettung = 0;
        ruhig(x, 3), y(x);
        PRUEFE(x.sp[0].last == krug);
        x.sp[1].z = SZ::Blase, x.sp[1].leben = 0, x.sp[1].pos = x.sp[0].pos + V2{0, 1.2f};
        lauf(x, 400, [](int, auto& e) { e[0].hilf = true; });
        PRUEFE(x.sp[1].z != SZ::Blase && x.sp[0].last == krug);
    }
    puts("Ein Tipp von einem Takt reicht: im Stehen sofort, sonst gleich nach Schlag, Rolle oder Landung");
    for (int h = 0; h < 4; h++)
        for (int gross = 0; gross < 2; gross++) {  // großer Controller und quer gehaltener halber
            auto tippt = [&](Eingabe& e) { (gross ? e.hilf : e.sprung) = true; };
            auto x = neu({h, -1, -1, -1});
            auto z = lauf(x, 1, [&](int, auto& e) { tippt(e[0]); });
            PRUEFE(x.sp[0].last == krug && z[EA::Gehoben] == 1);
            z = lauf(x, 2, [&](int t, auto& e) { e[0].angriff = !t; });  // und sofort weiterwerfen
            PRUEFE(x.sp[0].last < 0 && z[EA::Geworfen] == 1);
            int spaet = 0;
            for (int was = 0; was < 2; was++)
                for (int k = !was && (h == 0 || h == 3) ? 14 : 1; k < 26; k++) {
                    auto q = neu({h, -1, -1, -1});
                    q.sp[0].blick = {-1, 0};  // der Krug steht hinter ihm, sonst zerschlägt er ihn
                    int da = -1;
                    for (int t = 0; t < 60 && da < 0; t++) {
                        std::array<Eingabe, 4> e{};
                        (was ? e[0].hoch : e[0].angriff) = t < 2;
                        q.dinge[krug].fertig = t < k;  // Runa und Tamo zerschlagen ihn sonst mit ihrem Hieb
                        if (t == k) tippt(e[0]), q.dinge[krug].pos = q.sp[0].pos + V2{1.1f, 0};
                        q.tick(e);
                        if (q.sp[0].last >= 0) da = t - k;
                    }
                    PRUEFE(da >= 0);
                    spaet = std::max(spaet, da);
                }
            printf("  Held %d %s: höchstens %d Takte später\n", h, gross ? "groß" : "quer", spaet);
            PRUEFE(spaet <= 24);
        }
    puts("Zwei greifen nach demselben Krug: nur einer bekommt ihn");
    {
        auto x = neu({0, 2, -1, -1});
        x.sp[1].pos = x.sp[0].pos + V2{2.2f, 0}, x.sp[1].blick = {-1, 0};
        lauf(x, 10, [](int t, auto& e) { e[0].hilf = e[1].hilf = t < 3; });
        PRUEFE((x.sp[0].last == krug) + (x.sp[1].last == krug) == 1);
    }
    puts("Der Wurf wirft den Topfling um, weckt Totems und lässt sich nicht durch andere Krüge aufhalten");
    {
        auto x = neu({3, -1, -1, -1});
        y(x);
        const int g = gegner(x, x.sp[0].pos + V2{4, 0}, 60, Art::Topfling);
        x.ge[g].blick = {-1, 0};
        a(x, 45);
        PRUEFE(x.ge[g].leben < 60 && ungedeckt(x.ge[g]));
        auto v = neu({3, -1, -1, -1});
        y(v);
        v.pf[0] = Pfahl{true, v.sp[0].pos + V2{2, 0}, 0, 0, 0, 0};
        const int h = gegner(v, v.sp[0].pos + V2{.8f, 2.4f});
        auto z = lauf(v, 40, [](int t, auto& e) { e[0].angriff = t < 3; });
        PRUEFE(z[EA::PfahlWelle] >= 1 && v.ge[h].leben < 60);
    }
    printf("Tragen: %d Prüfungen, %d Fehler\n", geprueft, fehler);
    return fehler > 0;
}
