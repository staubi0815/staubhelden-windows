// Das Dorf: Hindernisse, Ball und Mitspieler vom Computer. Gekämpft wird hier nicht.
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
constexpr float DORFBALL_R = .4f, UHR_R = 2.3f, KAMMER_R = 2.f, LADEN_R = 1.9f, PUPPE_R = .45f;
constexpr int PUPPE_LEBEN = 5000;

std::pair<DorfOrt, int> Welt::dorfOrt(int i) const {
    if (!imDorf() || !sp[i].aktiv) return {DorfOrt::Nichts, -1};
    std::pair<DorfOrt, int> was{DorfOrt::Nichts, -1};
    float nah = 1.5f;  // vom Rand aus gemessen
    auto pruefe = [&](V2 p, float r, DorfOrt o, int nr) {
        float d = laenge(p - sp[i].pos) - r;
        if (d < nah) nah = d, was = {o, nr};
    };
    pruefe(plan.kammer, KAMMER_R, DorfOrt::Kammer, -1);
    pruefe(plan.uhrOrt, UHR_R, DorfOrt::Uhr, -1);
    if (plan.ladenDa) pruefe(plan.laden, LADEN_R, DorfOrt::Laden, -1);
    for (size_t n = 0; n < plan.leute.size(); n++) pruefe(plan.leute[n].pos, plan.leute[n].r, DorfOrt::Nachbar, int(n));
    return was;
}

// Die Übungspuppen aus Stroh: Gegner, die nur dastehen. So zeigen Zahlen, Eis und Feuer genau das, was sie im Kampf auch tun
// Jeder Schlag zählt für sich: So sieht man, welche Attacke sich lohnt
void Welt::puppenTakt() {
    for (size_t n = 0; n < plan.puppen.size() && n < puppen.size(); n++) {
        auto& q = puppen[n];
        if (q.ge < 0 || !ge[size_t(q.ge)].lebt) {
            q.ge = erzeuge(Art::Knochling, plan.puppen[n]);
            if (q.ge < 0) continue;
        }
        auto& g = ge[size_t(q.ge)];
        if (g.leben < g.maxLeben) q.schlag = float(g.maxLeben - g.leben), q.ruhe = 0;
        if (++q.ruhe > 4 * TAKT) q.schlag = 0;
        g.pos = plan.puppen[n], g.schub = {}, g.hops = 0;
        g.maxLeben = g.leben = PUPPE_LEBEN, g.z = GZ::Pause, g.t = 0, g.dauer = 99;
    }
}
void Welt::dorfTakt() {
    puppenTakt();
    auto feste = [&](auto f) {
        f(plan.kammer, KAMMER_R), f(plan.uhrOrt, UHR_R);
        for (V2 o : plan.puppen) f(o, PUPPE_R);
        if (plan.ladenDa) f(plan.laden, LADEN_R);
        for (auto& n : plan.leute) f(n.pos, n.r);
    };
    for (auto& p : sp) {
        if (!p.aktiv) continue;
        p.energie = 100, p.leben = p.maxLeben;
        for (int n = 0; n < 40; n++) {  // mehrmals, falls es zwischen Hindernissen oder am Zaun eng ist
            const V2 vor = p.pos;
            feste([&](V2 m, float r) {
                V2 d = p.pos - m;
                float l = laenge(d);
                if (l < r + .45f) p.pos = m + (l > 1e-3f ? norm(d) : V2{0, 1}) * (r + .45f);
            });
            imFeld(p.pos, .5f);
            if (laenge(p.pos - vor) < 1e-4f) break;
        }
    }
    auto& b = ball;
    if (b.ruhe > 0) b.ruhe--;
    auto beruehrt = [&](int i) {
        if (b.wer >= 0 && b.wer != i) b.paesse++;
        b.wer = i, b.still = 0, b.best = std::max(b.best, b.paesse);
        melde(EA::BallTritt, b.pos, float(i), El::Kein, {float(b.paesse), 0});
    };
    // Treten: im Vorbeilaufen sanft, mit einem Schlag weit
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || b.ruhe > 0) continue;
        V2 d = b.pos - p.pos;
        float l = laenge(d);
        V2 r = l > 1e-3f ? norm(d) : p.blick;
        bool schlag = (p.z == SZ::Angriff || p.z == SZ::Spezial || p.z == SZ::Stoss) && l < 2.1f &&
                      r.x * p.blick.x + r.z * p.blick.z > .25f && b.y < 1.9f;
        schlag |= kegelt(p, l) && b.y < 1.2f;
        bool lauf = l < .85f && b.y < 1.2f && (p.laeuft || p.z == SZ::Rolle);
        if (!schlag && !lauf) continue;
        b.v = schlag ? norm(r + p.blick) * 12.f : norm(r + p.blick * .6f) * (p.rennt || p.z == SZ::Rolle ? 9.f : 6.f);
        b.vy = schlag ? 5.2f : 1.8f;
        b.ruhe = schlag ? 16 : 10;
        beruehrt(i);
    }
    for (auto& s : gs)  // Pfeile und Zauber schubsen ihn auch
        if (s.lebt && b.ruhe == 0 && b.y < 1.6f && laenge(s.pos - b.pos) < .7f) {
            b.v = norm(s.v) * 9.f, b.vy = 3, b.ruhe = 14;
            beruehrt(s.besitzer);
        }
    V2 alt = b.pos;
    b.pos = b.pos + b.v * DT;
    b.y += b.vy * DT, b.vy -= 15 * DT;
    if (b.y <= 0) {
        b.y = 0;
        if (b.vy < -1.6f) melde(EA::BallTippt, b.pos, -b.vy);
        b.vy = b.vy < -1.6f ? b.vy * -.6f : 0;
        b.v = b.v * (b.vy > 0 ? .9f : .975f);
    }
    feste([&](V2 m, float r) {
        V2 d = b.pos - m;
        float l = laenge(d);
        if (l >= r + DORFBALL_R) return;
        V2 n = l > 1e-3f ? norm(d) : V2{0, 1};
        float hin = b.v.x * n.x + b.v.z * n.z;
        b.pos = m + n * (r + DORFBALL_R);
        if (hin < 0) b.v = b.v - n * (1.7f * hin);
    });
    if (!begehbar(b.pos, DORFBALL_R)) {  // am Zaun prallt er ab
        V2 q = b.pos;
        imFeld(q, DORFBALL_R);
        if (std::fabs(q.x - b.pos.x) > 1e-4f) b.v.x *= -.8f;
        if (std::fabs(q.z - b.pos.z) > 1e-4f) b.v.z *= -.8f;
        b.pos = q;
    }
    if (laenge(b.v) < .05f) b.v = {};
    b.still = laenge(b.pos - alt) < .01f ? b.still + 1 : 0;
    if (b.still > 4 * TAKT) b.paesse = 0, b.wer = -1;
}

Eingabe dorfspieler(const Welt& w, int i) {
    Eingabe e;
    auto& p = w.sp[i];
    if (!p.aktiv) return e;
    int m = -1;  // der nächste Mensch
    for (int k = 0; k < MAX_SPIELER; k++)
        if (w.sp[k].aktiv && !w.sp[k].computer && (m < 0 || laenge(w.sp[k].pos - p.pos) < laenge(w.sp[m].pos - p.pos)))
            m = k;
    if (m < 0) return e;
    auto hin = [&](V2 z, float nah) {
        V2 d = z - p.pos;
        if (laenge(d) > nah) e.weg = norm(d) * std::min(1.f, laenge(d));
    };
    const V2 mensch = w.sp[m].pos, zu = norm(mensch - w.ball.pos);
    // Der Ball kommt zu mir, und ich bin der Nächste, der nicht zuletzt dran war: zurückspielen
    bool dran = w.ball.wer >= 0 && w.ball.wer != i && laenge(w.ball.pos - p.pos) < 7;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != i && w.sp[k].aktiv && k != w.ball.wer && laenge(w.ball.pos - w.sp[k].pos) < laenge(w.ball.pos - p.pos))
            dran = false;
    if (dran && laenge(mensch - w.ball.pos) > 2) {
        V2 hinter = w.ball.pos - zu * 1.1f;  // von hier aus fliegt er zum Menschen
        V2 r = norm(w.ball.pos - p.pos);
        bool gut = r.x * zu.x + r.z * zu.z > .8f && laenge(w.ball.pos - p.pos) < 1.7f;
        if (gut)
            e.weg = r * .5f, e.angriff = w.takt % 12 < 4;
        else
            hin(hinter, .15f);
        return e;
    }
    float w0 = float(i) * 1.9f + .6f;  // jeder hat seinen eigenen Platz neben dem Menschen
    V2 platz = mensch + V2{sinus(w0), kosinus(w0)} * 2.6f;
    if (laenge(platz - p.pos) > (p.laeuft ? .5f : 2.2f)) hin(platz, .4f);
    return e;
}
}  // namespace sim
