// Das Dorf Lichtental: niemand bleibt stecken, alles ist erreichbar, der Ball macht mit
#include <cmath>
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b)                                                            \
    do {                                                                     \
        anzahl++;                                                            \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d  %s\n", __LINE__, #b); \
    } while (0)
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static Werte werte;
static LevelPlan plan;
static Welt neu(std::array<int, 4> h = {0, -1, -1, -1}) {
    Welt w;
    w.starteLevel(werte, plan, Stufe::Leicht, h, 3);
    return w;
}
static bool heil(const Welt& w) {  // Zahlen in Ordnung, alle auf dem Platz, niemand im Hindernis
    auto frei = [&](V2 p, float r) {
        if (laenge(p - w.plan.uhrOrt) < 2.3f + r || laenge(p - w.plan.kammer) < 2.f + r || std::any_of(w.plan.puppen.begin(), w.plan.puppen.end(), [&](V2 o) { return laenge(p - o) < .4f + r; }) || laenge(p - w.plan.laden) < 1.9f + r) return false;
        for (auto& n : w.plan.leute)
            if (laenge(p - n.pos) < n.r + r) return false;
        return true;
    };
    for (auto& p : w.sp)
        if (p.aktiv && (!std::isfinite(p.pos.x + p.pos.z) || !w.begehbar(p.pos, .4f) || !frei(p.pos, .3f)))
            return false;
    auto& b = w.ball;
    return std::isfinite(b.pos.x + b.pos.z + b.y) && b.y >= 0 && b.y < 8 && w.begehbar(b.pos, .3f) && frei(b.pos, .2f);
}
int main() {
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/dorf.json"), "dorf.json");
    PRUEFE(plan.dorf && plan.leute.size() == 14 && plan.kampf.empty());
    for (auto& n : plan.leute) {  // jeder Nachbar kommt durch ein Level dazu, das es gibt
        PRUEFE(!n.sagt.empty() && std::ifstream("data/level-" + n.ab + ".json").good());
        for (auto& s : n.sagt) PRUEFE(!s.empty() && s.size() < 75);
    }
    for (int i = 0; i < 4; i++) {  // Start: keiner steht in jemandem
        Welt w = neu({0, 1, 2, 3});
        w.tick({});
        PRUEFE(heil(w) && w.imDorf() && w.dorfOrt(i).first == DorfOrt::Nichts);
    }
    {  // Hierher kommt man zu Fuß: Rüstkammer, Spieluhr und jeder Nachbar lassen sich ansprechen
        auto geh = [&](V2 ziel, DorfOrt was, int nr) {
            Welt w = neu();
            for (int t = 0; t < 60 * 25; t++) {
                if (w.dorfOrt(0) == std::pair{was, nr}) return true;
                Eingabe e;
                e.weg = norm(ziel - w.sp[0].pos);
                if (t / 45 % 3 == 2) e.weg = V2{-e.weg.z, e.weg.x} * (t / 270 % 2 ? 1.f : -1.f);  // um Ecken herum
                w.tick({e});
                if (!heil(w)) return false;
            }
            return false;
        };
        PRUEFE(geh(plan.kammer, DorfOrt::Kammer, -1));
        PRUEFE(geh(plan.uhrOrt, DorfOrt::Uhr, -1));
        PRUEFE(plan.ladenDa && geh(plan.laden, DorfOrt::Laden, -1));
        for (size_t n = 0; n < plan.leute.size(); n++) {
            bool da = geh(plan.leute[n].pos, DorfOrt::Nachbar, int(n));
            if (!da) printf("  %s nicht erreichbar\n", plan.leute[n].wer.c_str());
            PRUEFE(da);
        }
    }
    {  // Kein abgeschlossener Winkel: Von überall kommt man überall hin
        const Welt w = neu();
        const float S = .1f, R = .45f;
        const int B = 311, H = 119;
        auto frei = [&](int k) {
            V2 p{-15.5f + k % B * S, -4.6f + k / B * S};
            if (!w.begehbar(p, .5f)) return false;
            if (laenge(p - plan.uhrOrt) < 2.3f + R || laenge(p - plan.kammer) < 2.f + R || std::any_of(plan.puppen.begin(), plan.puppen.end(), [&](V2 o) { return laenge(p - o) < .55f + R; }) || laenge(p - plan.laden) < 1.9f + R) return false;
            for (auto& n : plan.leute)
                if (laenge(p - n.pos) < n.r + R) return false;
            return true;
        };
        std::vector<char> war(B * H);
        std::vector<int> offen{61 * B + 155};
        war[offen[0]] = 1;
        for (size_t i = 0; i < offen.size(); i++)
            for (int d : {-1, 1, -B, B})
                if (int k = offen[i] + d; k >= 0 && k < B * H && !war[k] && frei(k)) war[k] = 1, offen.push_back(k);
        int alle = 0;
        for (int k = 0; k < B * H; k++) {
            alle += frei(k);
            if (frei(k) && !war[k]) printf("  abgeschnitten: %.1f %.1f\n", -15.5f + k % B * S, -4.6f + k / B * S);
        }
        PRUEFE(alle > 20000 && alle == int(offen.size()));
    }
    {  // Vor der Rüstkammer ist Platz für vier
        Welt w = neu({0, 1, 2, 3});
        for (int i = 0; i < 4; i++) w.sp[i].pos = plan.kammer + V2{(i - 1.5f) * 1.1f, 2.7f};
        for (int t = 0; t < 30; t++) w.tick({});
        for (int i = 0; i < 4; i++) PRUEFE(w.dorfOrt(i).first == DorfOrt::Kammer);
    }
    {  // Hier wird nicht gekämpft, nichts endet von selbst, auch nach zehn Minuten nicht
        Welt w = neu({0, 1, 2, 3});
        for (int t = 0; t < 60 * 600; t++) w.tick({});
        PRUEFE(!w.gewonnen && !w.verloren && w.gegnerzahl() == PUPPEN && heil(w));
        for (auto& p : w.sp) PRUEFE(p.leben == p.maxLeben && p.z == SZ::Frei);
    }
    for (int h = 0; h < 5; h++)  // Die Übungspuppen: stehen, zeigen jeden Schlag und gehen nie kaputt. Im Dorf probiert man jede Waffe, die am Ständer hängt
        for (int wahl = 0; wahl < 3; wahl++) {
            Welt w = neu({h, -1, -1, -1});
            auto& p = w.sp[0];
            p.gelernt = true, p.wahl = wahl, p.pos = plan.puppen[0] - V2{h == 0 || h == 3 ? 1.3f : 4.f, 0}, p.blick = {1, 0};
            float meist = 0;
            for (int t = 0; t < 60 * 20; t++) {
                Eingabe e;
                e.angriff = t % 24 < 4, e.spezial = t % 300 == 200;
                if (h == 3) e.angriff = t % 24 < 4;
                w.tick({e});
                PRUEFE(heil(w) && w.gegnerzahl() == PUPPEN);
                for (size_t n = 0; n < plan.puppen.size(); n++) PRUEFE(w.puppen[n].ge >= 0 && laenge(w.ge[size_t(w.puppen[n].ge)].pos - plan.puppen[n]) < .01f);
                if (!w.puppen[0].ruhe || w.puppen[0].ruhe == 1) meist = std::max(meist, w.puppen[0].schlag);
            }
            if (meist <= 0) printf("  Held %d mit Waffe %d trifft die Puppe nicht\n", h, wahl);
            PRUEFE(meist > 0);
            for (int t = 0; t < 60 * (h == 3 ? 45 : 12); t++) w.tick({});  // Tamos Totem trommelt noch eine Weile
            PRUEFE(w.puppen[0].schlag == 0 && p.leben == p.maxLeben);  // nach einer Pause steht keine Zahl mehr da
        }
    {  // Am Ständer hängt nur eine Waffe: das Steuerkreuz findet auch nur diese
        Welt w = neu();
        auto& p = w.sp[0];
        p.gelernt = true;
        const auto kreuz = [&](int k) {
            Eingabe e;
            e.kreuz = k;
            w.tick({e}), w.tick({});
        };
        p.waffen = 1, kreuz(2);
        PRUEFE(p.wahl == 0);
        p.waffen = 2, kreuz(2);
        PRUEFE(p.wahl == 1);
        kreuz(2);
        PRUEFE(p.wahl == 0);
        p.waffen = 3, kreuz(0);
        PRUEFE(p.wahl == 2);
    }
    {  // Ein Tritt im Laufen schiebt den Ball, ein Schlag schießt ihn weit
        float weit[2];
        for (int s = 0; s < 2; s++) {
            Welt w = neu();
            w.sp[0].pos = {-3.2f, 3.9f}, w.ball.pos = {-2.2f, 3.9f}, w.sp[0].blick = {1, 0};
            std::set<EA> war;
            for (int t = 0; t < 420; t++) {
                Eingabe e;
                if (t < 12 && !s) e.weg = {1, 0};
                e.angriff = s && t == 2;
                w.tick({e});
                for (auto& x : w.ereignisse) war.insert(x.art);
                PRUEFE(heil(w));
            }
            weit[s] = w.ball.pos.x + 2.2f;
            PRUEFE(war.count(EA::BallTritt) && war.count(EA::BallTippt) && laenge(w.ball.v) < .05f);
        }
        printf("Ball rollt %.1f, nach einem Schlag %.1f\n", weit[0], weit[1]);
        PRUEFE(weit[0] > 1 && weit[1] > weit[0] * 1.5f);
    }
    {  // Pässe zählen nur zwischen zweien, und liegt der Ball lange still, beginnt es neu
        Welt w = neu({0, 1, -1, -1});
        auto tritt = [&](int i) {
            w.ball.pos = {0, 2.5f}, w.ball.v = {}, w.ball.y = w.ball.vy = 0, w.ball.ruhe = 0;
            w.sp[i].pos = {-1, 2.5f}, w.sp[1 - i].pos = {-8, 5};
            std::array<Eingabe, 4> e;
            for (int t = 0; t < 20 && w.ball.ruhe == 0; t++) e[i].weg = {1, 0}, w.tick(e);
        };
        tritt(0), tritt(0);
        PRUEFE(w.ball.paesse == 0);
        tritt(1), tritt(0), tritt(1);
        PRUEFE(w.ball.paesse == 3 && w.ball.best == 3);
        for (int t = 0; t < 60 * 10; t++) w.tick({});
        PRUEFE(w.ball.paesse == 0 && w.ball.best == 3);
    }
    {  // Drei Computer bleiben beim Menschen, und ohne Menschen stehen sie still
        Welt w = neu({0, 1, 2, 3});
        for (int i = 1; i < 4; i++) w.sp[i].computer = true;
        bool gut = true;
        for (int t = 0; t < 60 * 90; t++) {
            std::array<Eingabe, 4> e;
            e[0].weg = t % 600 < 300 ? V2{std::cos(t / 200.f), std::sin(t / 130.f)} : V2{};
            if (t == 60 * 60) w.sp[0].computer = true;
            for (int i = 1; i < 4; i++) e[i] = dorfspieler(w, i);
            w.tick(e), gut &= heil(w);
        }
        PRUEFE(gut);
    }
    {  // Allein mit dem Computer: er spielt zurück
        for (int h = 1; h < 4; h++) {
            Welt w = neu({0, h, -1, -1});
            w.sp[1].computer = true;
            w.sp[0].pos = {-3, 2.4f}, w.sp[1].pos = {3, 2.4f}, w.ball.pos = {-2, 2.4f};
            for (int t = 0; t < 60 * 60; t++) {
                std::array<Eingabe, 4> e;
                V2 d = w.ball.pos - w.sp[0].pos;  // der Mensch läuft dem Ball einfach nach
                if (w.ball.wer != 0 && laenge(d) > .1f) e[0].weg = norm(d);
                e[1] = dorfspieler(w, 1);
                w.tick(e);
                if (!heil(w)) {
                    PRUEFE(!"Computer oder Ball steckt fest");
                    break;
                }
            }
            printf("Held %d spielt zurück: %d Pässe\n", h, w.ball.best);
            PRUEFE(w.ball.best >= 3);
        }
    }
    Zufall z{99};  // vier drücken eine Minute lang wild auf alles
    for (int lauf = 0; lauf < 40; lauf++) {
        Welt w = neu({lauf % 4, (lauf + 1) % 4, (lauf + 2) % 4, (lauf + 3) % 4});
        std::array<Eingabe, 4> e;
        bool gut = true;
        for (int t = 0; t < 60 * 60 && gut; t++) {
            for (auto& q : e)
                if (int(z.n() % 20) == 0) {
                    q.weg = {z.f(-1, 1), z.f(-1, 1)};
                    q.angriff = int(z.n() % 2), q.abwehr = int(z.n() % 3) == 0, q.spezial = int(z.n() % 3) == 0,
                    q.sprung = int(z.n() % 2);
                    q.kreuz = int(z.n() % 5) - 1, q.ok = int(z.n() % 2), q.fix = int(z.n() % 4) == 0;
                }
            w.tick(e);
            gut = heil(w) && !w.gewonnen && !w.verloren;
            for (auto& p : w.sp) gut &= p.leben == p.maxLeben && p.z != SZ::Blase;
            if (!gut) {
                printf("  Lauf %d, Takt %d, Ball %.2f %.2f hoch %.2f\n", lauf, t, w.ball.pos.x, w.ball.pos.z, w.ball.y);
                for (auto& p : w.sp)
                    printf("    %.2f %.2f Zustand %d Leben %d/%d, begehbar %d, Uhr %.2f Kammer %.2f\n", p.pos.x,
                           p.pos.z, int(p.z), p.leben, p.maxLeben, w.begehbar(p.pos, .4f),
                           laenge(p.pos - w.plan.uhrOrt), laenge(p.pos - w.plan.kammer));
            }
        }
        PRUEFE(gut);
    }
    printf("Dorf: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
