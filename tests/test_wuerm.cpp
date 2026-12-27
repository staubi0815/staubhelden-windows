// Glühwürmchen fangen: Schweif, Laterne, Falter, Zeit, und wie lange ein Spiel dauert
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const char* p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static Werte w;
static LevelPlan plan;
static int nr = -1;
static bool gab(const Welt& x, EA a) {
    for (auto& q : x.ereignisse)
        if (q.art == a) return true;
    return false;
}
static Welt platz(std::array<int, 4> h, Stufe st, uint32_t saat) {
    Welt x;
    x.starteLevel(w, plan, st, h, saat);
    x.torOffen = true, x.kampfZahl = nr;
    for (auto& q : x.sp) q.computer = q.aktiv;
    const V2 m = plan.kampf[size_t(nr)].f.mitte();
    for (int t = 0; t < 900 && x.kampf != nr; t++) {
        for (int i = 0; i < 4; i++) x.sp[size_t(i)].pos = m + V2{-7.f, -3.f + 2 * i};
        x.tick({});
    }
    for (int t = 0; t < 600 && x.wellenPause > 0; t++) x.tick({});
    PRUEFE(x.kampf == nr, "Kampf %d", x.kampf);
    return x;
}
int main(int argc, char** argv) {
    const int viel = argc > 1 ? std::max(1, atoi(argv[1])) : 3;
    w = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-1-2.json"), "1-2");
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Wuermchen) nr = int(k);
    PRUEFE(nr >= 0, "keine Glühwürmchen in 1-2");
    {  // Schweif voll: A sagt, warum es nicht klappt. Ohne Stick schnappt er auch nach einem hinter sich
        for (int voll = 0; voll < 2; voll++) {
            Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 5);
            for (auto& q : x.wuerm.w) q.da = false;
            for (auto& f : x.wuerm.f) f.z = 0;
            for (int k = 0; k < (voll ? WU_SCHWEIF : 0); k++) x.wuerm.w[size_t(k)].da = true, x.wuerm.w[size_t(k)].wer = 0, x.wuerm.w[size_t(k)].nr = k;
            auto& q = x.wuerm.w[20];
            q = Wurm{}, q.da = true, q.pos = x.sp[0].pos + V2{-1.4f, 0};
            x.sp[0].blick = {1, 0};
            bool nein = false, fang = false;
            for (int t = 0; t < 20; t++) {
                E4 e{};
                e[0].angriff = t < 3;
                x.tick(e), nein |= gab(x, EA::GehtNicht), fang |= gab(x, EA::WuFang);
            }
            PRUEFE(nein == (voll > 0) && fang == !voll, "Voll %d: X %d, gefangen %d", voll, int(nein), int(fang));
        }
    }
    for (int h = 0; h < HELDEN; h++) {  // jeder Held fängt mit A eins, das vor ihm schwirrt
        Welt x = platz({h, -1, -1, -1}, Stufe::Mittel, 5);
        for (auto& q : x.wuerm.w) q.da = false;
        x.wuerm.kommt = 99999;
        x.sp[0].pos = x.feldMitte(), x.sp[0].blick = {1, 0};
        auto& q = x.wuerm.w[0];
        q = Wurm{}, q.da = true, q.pos = x.feldMitte() + V2{1.7f, 0};
        E4 e{};
        e[0].angriff = true;
        bool fang = false;
        for (int t = 0; t < 20; t++) x.tick(e), fang |= gab(x, EA::WuFang);
        PRUEFE(fang && x.wuSchweif(0) >= 1, "Held %d fängt nichts", h);
        PRUEFE(x.dingBei(0) < 0, "Laterne lässt sich von Hand anzünden");
    }
    {  // Schweif zur Laterne: Sie geht an, der Rest bleibt am Helden
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 6);
        PRUEFE(x.wuerm.n == 2, "%d Laternen allein", x.wuerm.n);
        x.wuerm.kommt = 99999;
        const auto& d = x.dinge[size_t(x.wuerm.lampe[0])];
        for (int k = 0; k < 6; k++) x.wuerm.w[size_t(k)].wer = 0, x.wuerm.w[size_t(k)].nr = k, x.wuerm.w[size_t(k)].da = true;
        x.sp[0].pos = d.pos + V2{0, 1.4f};
        for (int t = 0; t < 120; t++) x.tick({});
        PRUEFE(d.fertig && x.wuerm.voll[0] == x.wuSoll() && x.wuSchweif(0) == 6 - x.wuSoll(), "voll %d, Schweif %d", x.wuerm.voll[0], x.wuSchweif(0));
        PRUEFE(x.dunkel() == 1 && x.kampf == nr, "zu früh fertig");
    }
    for (int schlag = 0; schlag < 2; schlag++) {  // Falter klaut vom Schweif, ein Klaps holt alles zurück
        Welt x = platz({0, -1, -1, -1}, Stufe::Mittel, 7);
        x.wuerm.kommt = 99999;
        x.sp[0].pos = x.feldMitte();
        for (int k = 0; k < 3; k++) x.wuerm.w[size_t(k)].wer = 0, x.wuerm.w[size_t(k)].nr = k, x.wuerm.w[size_t(k)].da = true;
        auto& f = x.wuerm.f[0];
        f.z = 1, f.pos = x.feldMitte() + V2{4, 0};
        bool klau = false, klaps = false;
        int vorher = 0;
        for (int t = 0; t < 260 && !klaps && !(klau && !schlag && !f.z); t++) {
            E4 e{};
            if (schlag && f.zielt > 6) x.sp[0].blick = f.blick * -1.f, e[0].weg = f.blick * -.3f, e[0].angriff = t % 6 < 3;
            x.tick(e), klau |= gab(x, EA::WuKlau), klaps |= gab(x, EA::WuKlaps), vorher += f.zielt > 0;
        }
        PRUEFE(schlag ? klaps && !klau : klau && !klaps, "Schlag %d: geklaut %d, Klaps %d", schlag, int(klau), int(klaps));
        PRUEFE(schlag || vorher >= 30, "nur %d Takte Vorwarnung", vorher);
        PRUEFE(schlag || x.wuSchweif(0) >= 2, "zu viel weg");
    }
    {  // Zeit um: halbe Füllung, volle Laterne bleibt an
        Welt x = platz({0, 1, -1, -1}, Stufe::Schwer, 8);
        x.dinge[size_t(x.wuerm.lampe[0])].fertig = true, x.wuerm.voll[0] = x.wuSoll(), x.wuerm.voll[1] = 4, x.spiel.runde = 2;
        x.wuerm.uhr = x.wuZeit() - 2;
        const int zeit = x.wuZeit();
        bool nochmal = false;
        for (int t = 0; t < 4; t++) x.tick({}), nochmal |= gab(x, EA::WuNochmal);
        PRUEFE(nochmal && x.wuerm.voll[1] == 2 && x.dinge[size_t(x.wuerm.lampe[0])].fertig && x.wuZeit() > zeit, "kein neuer Versuch");
    }
    printf("Dauer eines Spiels, Computer mit Können .3 / .55 / .8: Sekunden, geklaut, neue Versuche\n");
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            printf("  Stufe %d, %d Helden:", st, n);
            for (float kann : {.3f, .55f, .8f}) {
                float zeit = 0, klau = 0, versuch = 0;
                int nicht = 0;
                for (int r = 0; r < viel * 4; r++) {
                    Welt x = platz({r % 4, n > 1 ? (r + 1) % 4 : -1, n > 2 ? (r + 2) % 4 : -1, n > 3 ? (r + 3) % 4 : -1}, Stufe(st), 100 + r);
                    for (auto& p : x.sp) p.computer = p.aktiv;
                    int t = 0;
                    for (; t < 60 * 400 && x.kampf >= 0; t++) {
                        E4 e{};
                        for (int i = 0; i < n; i++) e[i] = computerspieler(x, i, kann);
                        x.tick(e);
                        klau += gab(x, EA::WuKlau), versuch += gab(x, EA::WuNochmal);
                        for (auto& q : x.wuerm.w)
                            if (q.da) PRUEFE(std::isfinite(q.pos.x + q.pos.z) && plan.kampf[size_t(nr)].f.drin(q.pos, -2.5f), "Würmchen draußen");
                        for (int i = 0; i < n; i++) PRUEFE(x.wuSchweif(i) <= WU_SCHWEIF && x.sp[size_t(i)].leben == x.sp[size_t(i)].maxLeben, "Schweif oder Herz falsch");
                        if (fehler > 20) return 1;
                    }
                    nicht += x.kampf >= 0;
                    zeit += t / 60.f;
                }
                const float m = viel * 4;
                printf(" | %4.0f s %4.1f %4.1f%s", zeit / m, klau / m, versuch / m, nicht ? " HÄNGT" : "");
                PRUEFE(nicht == 0, "Stufe %d, %d Helden, Können %.2f: %d Spiele hören nicht auf", st, n, kann, nicht);
            }
            puts("");
        }
    printf("Glühwürmchen: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
