// Kraft-Sprint: A voll aufgeladen halten und R drücken. Jeder Held macht daraus etwas anderes, Plan in docs/KRAFTSPRINT.md
// Er ist eine lange Rolle (SZ::Rolle mit kraftlauf > 0): Alles, was für Rollen gilt, gilt auch hier. Unterwegs trifft ihn nichts, die Ladung ist danach weg
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
//                         Runa   Pimm  Finn   Tamo  Klapper
constexpr int LANG[HELDEN] = {42, 13, 36, 52, 60};
constexpr float TEMPO[HELDEN] = {11.5f, 35.f, 11.5f, 9.6f, 9.5f}, LENKT[HELDEN] = {.10f, 0, .05f, .07f, .12f};
constexpr float WIRBEL_R = 1.9f, SPUR_R = 1.25f, KNOCHEN_R = 1.35f, STAMM_R = 1.25f;
}  // namespace

bool Welt::darfKraftlauf(int i) const {
    const auto& p = sp[size_t(i)];
    return p.ladung >= ladezeit(i) && p.fest <= 0 && p.last < 0 && !p.stein && p.kraft != Kr::Riese && traegt(i) < 0 && unter(p.pos, p.y) < .05f && p.y < .05f &&
           (spiel.art == SA::Keins || (spiel.art == SA::Jux && jux.art == JU_KRUEGE));
}
void Welt::kraftlaufStarten(int i, V2 weg) {
    auto& p = sp[size_t(i)];
    spurtPause(i);
    p.z = SZ::Rolle, p.t = 0, p.kraftlauf = 1;
    p.rolle = laenge(weg) > 0 ? norm(weg) : p.blick;
    if (!p.halten || p.held == Held::Schnitzer) p.blick = p.rolle;
    p.ladung = p.yFrisch = p.yMerken = p.merken = 0, p.voll = p.schlag = p.rennt = false, p.gestossen = 0;
    p.schutz = std::max(p.schutz, 3);
    melde(EA::KraftLauf, p.pos, float(i), elementVon(p), {0, float(LANG[int(p.held)])});
}
// Ein Takt unterwegs
void Welt::kraftlaufen(int i, const Eingabe& e) {
    auto& p = sp[size_t(i)];
    const int h = int(p.held), t = p.kraftlauf++;
    const float st = 1 + w.k.besser_kraft * p.vb[int(Vb::Laden)];
    const El el = elementVon(p);
    p.schutz = std::max(p.schutz, 3), p.schub = {};
    if (p.held == Held::Klapper) p.graebt = p.kraftlauf;  // er ist unter der Erde, das gilt auch für alle anderen Regeln
    if (laenge(e.weg) > .2f && LENKT[h] > 0) p.rolle = norm(p.rolle + norm(e.weg) * LENKT[h]);
    if (!p.halten || p.held == Held::Schnitzer) p.blick = p.rolle;
    const V2 s = p.rolle * (TEMPO[h] * DT), hin = p.pos + s;
    // Am Rand ist Schluss, und ins Wasser geht es auch nicht
    const bool zu = !begehbar(hin + norm(s) * .4f, .1f) || (kampf < 0 && imTeich(hin + norm(s) * .5f) && blattBei(hin + norm(s) * .5f, .15f) < 0);
    if (!zu) p.pos = hin;
    // Wer im Weg steht, bekommt es genau einmal ab. Schwere bleiben stehen
    const auto trifft = [&](V2 m, float r, float schaden, float wucht, bool nochmal, auto dazu) {
        ksQuelle = Quelle::A, ksVoll = true;
        for (int g = 0; g < MAX_GEGNER; g++) {
            if (!ge[size_t(g)].lebt || ge[size_t(g)].z == GZ::Entsteht || (!nochmal && (p.gestossen >> g & 1)) || abstand(ge[size_t(g)], m) > r) continue;
            p.gestossen |= 1ull << g;
            const V2 d = ge[size_t(g)].pos - m;
            schadeGegner(g, std::max(1, int(std::lround(schaden * st))), laenge(d) > .05f ? norm(d) + p.rolle * .6f : p.rolle, schwer(ge[size_t(g)].art) ? 0 : wucht, i, p.held == Held::Magier ? Ha::Zauber : Ha::Nah, el);
            if (ge[size_t(g)].lebt) dazu(g);
        }
        ksQuelle = Quelle::Raten, ksVoll = false;
    };
    const auto nichts = [](int) {};
    switch (p.held) {
        case Held::Ritter:  // Wirbelwind: rundherum, während sie saust
            trifft(p.pos, WIRBEL_R, w.k.lauf_runa, 8, false, nichts);
            if (t % 10 == 1) pfaehleTreffen(p.pos, WIRBEL_R, i);
            break;
        case Held::Magier:  // Zauberspur: weit weg, und sein Weg brennt, friert oder heilt noch eine Weile
            trifft(p.pos, SPUR_R, w.k.lauf_pimm, 3, false, [&](int g) {
                if (el == El::Eis) einfrieren(g, i);
            });
            if (t == 2 || t == 6 || t == 10)
                for (auto& z : zo)
                    if (!z.lebt) {
                        z = Zone{true, el == El::Feuer ? ZA::Feuer : el == El::Eis ? ZA::Frost : ZA::Zauberkreis, p.pos, SPUR_R, 0, int(w.k.lauf_spur), i, 1, el};
                        break;
                    }
            if (el == El::Licht)
                for (int k = 0; k < MAX_SPIELER; k++)  // an wem er vorbeikommt, der bekommt gleich etwas ab
                    if (auto& q = sp[size_t(k)]; k != i && q.aktiv && q.z != SZ::Blase && !(p.gestossen >> (MAX_GEGNER - 1 - k) & 1) && laenge(q.pos - p.pos) < SPUR_R + .4f) {
                        p.gestossen |= 1ull << (MAX_GEGNER - 1 - k);
                        heile(k, 1, i);
                    }
            break;
        case Held::Schuetze:  // Pfeilrolle: nach links und rechts
            if (t % 6 == 2)
                for (float q : {-1.f, 1.f})
                    schiesse(GA::Pfeil, p.pos, V2{p.rolle.z, -p.rolle.x} * (17 * q), 26, std::max(1, int(std::lround(w.k.lauf_finn * st))), i, 1, El::Kein), melde(EA::Schuss, p.pos, 0, El::Kein);
            break;
        case Held::Schnitzer:  // Rollendes Totem: Er tänzelt auf dem Pfahl und rollt alle um
            trifft(p.pos + p.rolle * .3f, STAMM_R, w.k.lauf_tamo, 10, false, [&](int g) {
                if (!schwer(ge[size_t(g)].art)) betaeube(g, 40), ge[size_t(g)].haltVon = i;
            });
            break;
        case Held::Klapper:  // Knochengraben: Hinter ihm schießen Knochen aus der Erde
            for (int g = 0; g < MAX_GEGNER; g++)
                if (ge[size_t(g)].lebt && unten(ge[size_t(g)]) && abstand(ge[size_t(g)], p.pos) < KNOCHEN_R) buddlerRaus(g, 140);
            if (t % 9 == 6) {
                trifft(p.pos - p.rolle * .7f, KNOCHEN_R, w.k.lauf_klapper, 5, false, nichts);
                melde(EA::KraftLauf, p.pos - p.rolle * .7f, float(i), El::Kein, {1, KNOCHEN_R});
            }
            break;
    }
    if (t < LANG[h] && !(zu && t > (p.held == Held::Klapper ? 14 : 5))) return;
    p.kraftlauf = p.graebt = 0, p.z = SZ::Frei, p.t = 0;
    p.schutz = std::max(p.schutz, 16), p.sprungPause = std::max(p.sprungPause, 8);
    if (p.held == Held::Klapper) {
        melde(EA::KnGraebt, p.pos, float(i), El::Kein, {3, w.k.grab_radius});
        grabStoss(i, w.k.grab_radius, w.k.lauf_klapper * st, 7);
    } else {
        if (p.held == Held::Schnitzer) setzePfahl(i, .9f, false);
        if (p.held == Held::Magier && p.anvisiert >= 0) p.blick = norm(ge[size_t(p.anvisiert)].pos - p.pos);
        melde(EA::KraftLauf, p.pos, float(i), el, {2, 1.4f});
    }
}
}  // namespace sim
