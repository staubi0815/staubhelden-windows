// Katapult in 2-4: tragen, laden, zielen, treffen. Dazu das Seil am Burgtor
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static int anzahl = 0, fehler = 0;
#define PRUEFE(b) (anzahl++, (b) ? (void)0 : (void)(fehler++, printf("FEHLER Zeile %d: %s\n", __LINE__, #b)))
static Werte w;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool gab(const Welt& x, EA a) {
    for (auto& e : x.ereignisse)
        if (e.art == a) return true;
    return false;
}
static Welt platz(int k, std::array<int, 4> h, Stufe st, uint32_t saat = 7) {
    Welt x;
    auto p = LevelPlan::lade(lies("data/level-2-4.json"), "2-4");
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = k;
    const V2 m = p.kampf[k].f.mitte();
    for (int i = 0; i < 4; i++) x.sp[i].pos = m + V2{i * 1.4f - 6, 2}, x.sp[i].computer = true;
    x.tick({});
    return x;
}
static int finde(const Welt& x, DA a) {
    for (size_t k = 0; k < x.dinge.size(); k++)
        if (x.dinge[k].art == a) return int(k);
    return -1;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    puts("Tragen, laden, zielen, schießen");
    {
        auto x = platz(2, {0, -1, -1, -1}, Stufe::Mittel);
        PRUEFE(x.spiel.art == SA::Katapult);
        while (x.wellenPause > 0) x.tick({});
        const int kat = finde(x, DA::Katapult), haufen = finde(x, DA::Steine);
        PRUEFE(kat >= 0 && haufen >= 0 && x.dinge[kat].nr == 1);
        auto halte = [&](V2 wo, int takte) {
            x.sp[0].pos = wo;
            x.tick({});
            E4 e{};
            e[0].sprung = true;
            for (int i = 0; i < takte; i++) x.tick(e);
        };
        halte(x.dinge[kat].pos + V2{0, 1.7f}, 40);
        PRUEFE(x.sp[0].schuetze == kat);
        {  // nur angetippt: Das reicht nicht, und ein rotes X sagt es
            auto y = x;
            bool nein = false, schuss = false;
            for (int t = 0; t < 40; t++) {
                E4 e{};
                e[0].sprung = t >= 10 && t < 15;
                y.tick(e), nein |= gab(y, EA::GehtNicht), schuss |= t > 9 && gab(y, EA::KatapultSchuss);
                if (t < 10) y.dinge[size_t(kat)].nr = 1;
            }
            PRUEFE(nein && !schuss);
        }
        const V2 a = x.katapultZiel(x.dinge[kat]);
        E4 e{};
        e[0].sprung = true;
        for (int i = 0; i < 60; i++) x.tick(e);
        PRUEFE(laenge(x.katapultZiel(x.dinge[kat]) - a) < .01f);  // ohne Stick bleibt der Kreis liegen
        e[0].weg = {0, 1};
        for (int i = 0; i < 20; i++) x.tick(e);
        PRUEFE(x.katapultZiel(x.dinge[kat]).z > a.z + 3 && std::fabs(x.katapultZiel(x.dinge[kat]).x - a.x) < .01f);
        // jeder Ort auf dem Platz ist erreichbar, auch das Tor hinter dem Katapult
        const auto f = x.plan.kampf[2].f;
        for (V2 hin : {x.plan.kampf[2].tor + V2{2, 0}, V2{f.b.x - 2, f.a.z + 2}, V2{f.a.x + 2, f.b.z - 2}, V2{f.b.x - 2, f.b.z - 2}, x.plan.kampf[2].tor + V2{2, 0}}) {
            for (int i = 0; i < 400; i++) {
                const V2 d = hin - x.katapultZiel(x.dinge[kat]);
                e[0].weg = laenge(d) > .2f ? norm(d) : V2{};
                x.tick(e);
                PRUEFE(laenge(x.katapultZiel(x.dinge[kat]) - x.dinge[kat].pos) > SPANN_NAH - .1f);
            }
            PRUEFE(laenge(x.katapultZiel(x.dinge[kat]) - hin) < .5f && x.sp[0].schuetze == kat);
        }
        const V2 ziel = x.katapultZiel(x.dinge[kat]);
        x.tick({});
        PRUEFE(gab(x, EA::KatapultSchuss) && x.dinge[kat].nr == 0 && x.sp[0].schuetze < 0);
        bool traf = false;
        for (int i = 0; i < 60 && !traf; i++) {
            x.tick({});
            for (auto& q : x.ereignisse)
                if (q.art == EA::SteinTrifft) traf = true, PRUEFE(laenge(q.pos - ziel) < .5f);
        }
        PRUEFE(traf);
        halte(x.dinge[haufen].pos + V2{0, 1.5f}, 14);
        PRUEFE(x.sp[0].stein);
        halte(x.dinge[kat].pos + V2{0, 1.7f}, 14);
        PRUEFE(!x.sp[0].stein && x.dinge[kat].nr == 1);
    }
    puts(
        "Ein Stein vom Katapult räumt einen Wagen, der Turm verliert ein Stockwerk nach dem anderen. Schläge gehen "
        "auch");
    auto wagen = [](Welt& x) {  // wartet auf den ersten Wagen
        for (int t = 0; t < 900; t++) {
            for (int g = 0; g < MAX_GEGNER; g++)
                if (x.ge[g].lebt && x.ge[g].art == Art::Wagen && x.ge[g].z == GZ::Laeuft) return g;
            x.tick({});
        }
        return 0;
    };
    for (int stock : {1, 3}) {
        auto x = platz(2, {0, -1, -1, -1}, Stufe::Mittel, 5);
        const int n = wagen(x);
        x.ge[n].zahl = stock, x.ge[n].dick = stock > 1 ? .5f : 0;
        for (int k = stock; k > 0; k--) {
            PRUEFE(x.ge[n].art == Art::Wagen && x.ge[n].lebt && x.ge[n].zahl == k);
            x.steine[0] = Stein{0, 1, 0, x.ge[n].pos, x.ge[n].pos, 2.3f};
            x.tick({});
            PRUEFE(gab(x, EA::WagenBricht));
        }
        PRUEFE(!x.ge[n].lebt || x.ge[n].art != Art::Wagen);
    }
    {
        auto x = platz(2, {0, -1, -1, -1}, Stufe::Mittel, 5);
        const int n = wagen(x);
        x.ge[n].netz = 30;
        bool bricht = false;
        for (int t = 0; t < 900 && !bricht; t++) {
            x.sp[0].pos = x.ge[n].pos + V2{-1.9f, 0}, x.sp[0].blick = {1, 0};
            E4 e{};
            e[0].angriff = t % 20 < 4;
            x.tick(e);
            bricht = gab(x, EA::WagenBricht);
            if (t == 40) PRUEFE(x.ge[n].netz == 0);
        }
        PRUEFE(bricht);
    }
    puts("Y gedrückt lassen: aufheben, laden und zielen gehen ineinander über. Mit Stein ist kein Superschlag möglich");
    {
        auto x = platz(2, {0, -1, -1, -1}, Stufe::Mittel, 5);
        const int kat = finde(x, DA::Katapult), haufen = finde(x, DA::Steine);
        E4 e{};
        e[0].sprung = true;
        while (x.wellenPause > 0) x.tick(e);
        for (int i = 0; i < 40; i++) x.tick(e);
        x.dinge[kat].nr = 0;
        x.sp[0].pos = x.dinge[haufen].pos + V2{0, 1.5f};
        for (int i = 0; i < 14; i++) x.tick(e);
        PRUEFE(x.sp[0].stein);
        x.sp[0].energie = 100;
        E4 s = e;
        s[0].spezial = true;
        x.tick(s);
        PRUEFE(x.sp[0].energie == 100 && x.sp[0].stein);
        x.sp[0].pos = x.dinge[kat].pos + V2{0, 1.7f};
        for (int i = 0; i < 20; i++) x.tick(e);
        PRUEFE(!x.sp[0].stein && x.sp[0].schuetze == kat);
        x.sp[0].pos = x.dinge[kat].pos + V2{0, 6};  // weggeschoben: aus
        x.tick(e);
        PRUEFE(x.sp[0].schuetze < 0 && x.dinge[kat].wer < 0);
    }
    puts("Computerspieler schaffen das Spiel: Sekunden / Neustarts / Schüsse / kaputte Wagen");
    for (int s = 0; s < STUFEN; s++)
        for (float k : {.2f, .6f, 1.f}) {
            printf("  Stufe %d Können %.1f:", s, k);
            for (int n = 1; n <= 4; n++) {
                std::array<int, 4> h{-1, -1, -1, -1};
                for (int i = 0; i < n; i++) h[i] = i;
                auto x = platz(2, h, Stufe(s), 7 + n);
                int schuss = 0, bricht = 0, t = 0, trifft = 0;
                for (; t < 60 * 300 && x.kampf >= 0 && !x.verloren; t++) {
                    E4 e{};
                    for (int i = 0; i < n; i++) e[i] = computerspieler(x, i, k);
                    x.tick(e);
                    for (auto& q : x.ereignisse)
                        schuss += q.art == EA::KatapultSchuss, bricht += q.art == EA::WagenBricht,
                            trifft += q.art == EA::SteinTrifft && q.wert > 0 && q.nach.x > 2;
                }
                printf("  %3ds/%d/%d(%d)/%d", t / 60, x.versuche, schuss, trifft, bricht);
                if (s < 2) PRUEFE(x.kampf < 0);
                if (s < 3 && k > .5f) PRUEFE(x.kampf < 0 || x.versuche > 0);
            }
            puts("");
        }
    puts("Seil: Wer rechtzeitig zieht, schickt den Anklopfer ins Heu, das Tor bleibt heil");
    {
        int gut = 0, zahl = 0;
        for (uint32_t saat = 1; saat <= 6; saat++) {
            auto x = platz(4, {0, -1, -1, -1}, Stufe::Mittel, saat);
            const int seil = finde(x, DA::Seil);
            PRUEFE(seil >= 0 && x.boss.art == BA::Anklopfer);
            bool heu = false, raus = false, zu = false;
            int leben = 0;
            for (int t = 0; t < 60 * 40 && !raus; t++) {
                E4 e{};
                x.sp[0].leben = x.sp[0].maxLeben;
                if (x.seilFrei(x.dinge[seil])) {
                    x.sp[0].pos = x.dinge[seil].pos + V2{0, 1.4f}, x.sp[0].z = SZ::Frei;
                    e[0].sprung = x.sp[0].oeffnet >= 0 || t % 2;
                    zu = true, leben = x.boss.leben;
                }
                const int tor = x.torHalt;
                x.tick(e);
                if (gab(x, EA::InsHeu)) heu = true, PRUEFE(x.torHalt == tor);
                if (gab(x, EA::AusHeu)) PRUEFE(x.boss.luft);
                if (heu && x.boss.z == BZ::Wanken) {
                    raus = true;
                    PRUEFE(x.boss.lohn && !x.boss.offen && x.boss.leben < leben);
                }
            }
            zahl += zu, gut += raus;
        }
        printf("  %d von %d\n", gut, zahl);
        PRUEFE(gut == zahl && zahl >= 5);
    }
    printf("Katapult: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
