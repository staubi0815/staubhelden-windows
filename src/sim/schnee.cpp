// Schellenberg: Auf Eis rutschen Helden und Gegner. Rutschrobbe, Schneewichte, und wer in einen Schneehaufen fliegt,
// steckt kopfüber darin
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float HAUFEN_R = 1.25f, FELS_R = 1.15f;
bool Welt::aufEis(V2 p) const {
    if (regel() == Rg::Eis) return true;
    return std::any_of(plan.eis.begin(), plan.eis.end(), [&](auto& f) { return f.drin(p); });
}
// Gegner steckt jetzt kopfüber im Schneehaufen k
void Welt::plumps(int i, int k) {
    auto& g = ge[i];
    auto& d = dinge[k];
    const int held = g.rutscht && !g.eigen ? -1 : g.geschubst;
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    g.rutscht = g.eigen = false, g.schub = {}, g.gleich = 0;
    g.pos = d.pos, g.steckt = schwer(g.art) ? 150 : 75;
    g.z = GZ::Betaeubt, g.t = 0, g.dauer = 400;
    g.brand = g.eis = g.netz = g.frost = g.muerbe = 0;
    g.gleichVon = held;
    d.t = 0, d.nr++;
    if (plan.sammeln == DA::Schneehaufen && gesammelt < zuSammeln) gesammelt++;
    gutschrift(held, 5);
    melde(EA::Plumps, d.pos, float(held));
}
// Alles, was auf Schnee und Eis mit einem Gegner passiert, bevor er selbst an der Reihe ist
void Welt::schneeTakt(int i) {
    auto& g = ge[i];
    if (g.steckt > 0) {
        if (--g.steckt > 0) return;
        const V2 raus = norm(feldMitte() - g.pos);
        if (schwer(g.art) && g.leben > g.maxLeben / 2) {  // der Große arbeitet sich wieder heraus
            g.leben -= g.maxLeben / 2;
            g.pos = g.pos + raus * 2.2f;
            g.t = 0, g.dauer = 60;
            return;
        }
        geschafft(i, g.gleichVon);
        for (int n = 1; n < g.stapel; n++) teamPunkte += anteil(g.art), besiegt++;
        melde(EA::Staub, g.pos, 1);
        return;
    }
    const float v = laenge(g.schub);
    for (size_t k = 0; k < dinge.size() && (v > 2.6f || g.rutscht); k++) {
        auto& d = dinge[k];
        if (d.art != DA::Schneehaufen || laenge(d.pos - g.pos) > HAUFEN_R + .75f + g.dick) continue;
        if (punkt(g.rutscht ? g.von : g.schub, d.pos - g.pos) < 0) continue;  // fliegt gerade weg davon
        return plumps(i, int(k));
    }
    if (v > 4)  // wer rutscht, reißt andere mit
        for (int k = 0; k < MAX_GEGNER; k++) {
            auto& o = ge[k];
            if (k == i || !o.lebt || steht(o.art) || dahin(o) || o.flach || o.gekickt || o.z == GZ::Entsteht ||
                o.z == GZ::Schlaeft || o.art == Art::Teil || abstand(o, g.pos) > 1.05f ||
                punkt(o.pos - g.pos, g.schub) < 0)
                continue;
            if (!aufEis(g.pos) && !g.gleich) continue;
            const V2 r = norm(norm(o.pos - g.pos) + norm(g.schub));
            o.schub = o.schub + r * (v * (schwer(o.art) ? .3f : .8f));
            o.geschubst = g.geschubst;
            g.schub = g.schub * .45f;
            melde(EA::Rempler, (g.pos + o.pos) * .5f, v);
            if (g.gleich && !schwer(o.art)) betaeube(k, 50);
            break;
        }
    if (g.gleich > 0 && --g.gleich == 0) {
        const V2 p = g.pos;
        geschafft(i, g.gleichVon);
        melde(EA::Staub, p, 1);
    }
}

// ---------- Rutschrobbe ----------
// Watschelt heran, klatscht mit den Flossen und saust dann geradeaus los. Gegen einen Fels gelockt oder von einem
// Helden umgelenkt, holt sie sich eine Beule
void Welt::robbe(int i, int ziel) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 dort = sp[ziel].pos;
    const V2 d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = norm(g.blick + d * .12f);
    const float weit = laenge(dort - g.pos);
    if (weit < a.reichweite && gerade(g.pos, dort) && darfAngreifen())
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(36, ansagezeit(a.ansage)), melde(EA::RobbeAnsage, g.pos);
    else if (weit > 3.5f)
        g.pos = g.pos + d * (lauftempo(g) * DT);
}
void Welt::robbeRutscht(int i) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    auto ende = [&](bool bumm) {
        g.rutscht = false;
        g.t = 0;
        if (bumm || g.eigen) {
            g.z = GZ::Betaeubt, g.dauer = 150;
            melde(EA::RobbeBumm, g.pos);
        } else
            g.z = GZ::Pause, g.dauer = a.pause;
        g.eigen = false;
    };
    const bool eis = aufEis(g.pos);
    if (!eis) g.von = g.von * .988f;  // auf Schnee bleibt sie bald liegen
    if (++g.frist > 170 || laenge(g.von) < 3.6f) return ende(false);
    const V2 vor = g.pos + g.von * DT;
    for (auto& d : dinge)
        if ((d.art == DA::Eisfels || d.art == DA::Brunnen || d.art == DA::Bande) &&
            laenge(d.pos - vor) < FELS_R + .55f && punkt(d.pos - g.pos, g.von) > 0) {
            g.schub = norm(g.pos - d.pos) * 5.f;
            return ende(true);
        }
    if (!begehbar(vor, .55f)) {  // prallt an der Schneewand ab
        const bool x = begehbar({g.pos.x, vor.z}, .55f), z = begehbar({vor.x, g.pos.z}, .55f);
        if (x || !z) g.von.x = -g.von.x;
        if (z || !x) g.von.z = -g.von.z;
        g.prallte = takt;
        g.zahl = 0;  // jetzt darf sie jeden noch einmal treffen
        melde(EA::RobbePrallt, g.pos, float(++g.praller));
        if (g.eigen || g.praller > 1 + int(stufe)) return ende(g.eigen || g.praller > 1);
    } else
        g.pos = vor;
    g.blick = norm(g.von);
    for (int k = 0; k < MAX_SPIELER && !g.eigen; k++) {
        if (!sp[k].aktiv || sp[k].z == SZ::Blase || (g.zahl >> k & 1) || takt - g.prallte < 16 ||
            laenge(sp[k].pos - g.pos) > .95f)
            continue;
        g.zahl |= 1 << k;
        schadeSpieler(k, a.schaden, g.pos, i);
        if (g.z != GZ::Ansage) {  // abgeblockt: Sie kreiselt davon
            g.rutscht = false;
            return melde(EA::RobbeBumm, g.pos);
        }
    }
    for (int k = 0; k < MAX_GEGNER; k++) {  // Kegeln: alle anderen fliegen beiseite
        auto& o = ge[k];
        if (k == i || !o.lebt || steht(o.art) || dahin(o) || o.flach || o.z == GZ::Entsteht || o.gekickt ||
            o.art == Art::Wurzel || o.blitz > 0 || abstand(o, g.pos) > 1.15f)
            continue;
        const V2 r = norm(norm(o.pos - g.pos) + norm(g.von) * .6f);
        const int held = g.eigen ? g.geschubst : -1;
        schadeGegner(k, g.eigen ? 4 : 1, r, 10, still(held), Ha::Knall);
        if (o.lebt && !schwer(o.art) && !dahin(o)) betaeube(k, 60), o.geschubst = held;
    }
}

// ---------- Schneewichte ----------
// Bis zu drei stehen übereinander und werfen Schneebälle, jeder einen. Ein Schlag trifft immer den untersten: Er saust
// davon, und der Turm sackt nach unten. Ein kräftiger Schlag wirft alle um. Wer übrig bleibt, klettert wieder hinauf
bool Welt::wicht(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 dort = sp[ziel].pos;
    const float v = lauftempo(g);
    if (g.stapel < 3) {
        int hin = -1;
        float nah = 12;
        for (int k = 0; k < MAX_GEGNER; k++) {
            auto& o = ge[k];
            if (k == i || !o.lebt || o.art != Art::Wicht || dahin(o) || o.stapel + g.stapel > 3 ||
                o.z == GZ::Entsteht || o.z == GZ::Betaeubt || o.eis > 0 || o.netz > 0)
                continue;
            if (o.stapel < g.stapel || (o.stapel == g.stapel && k > i)) continue;  // der kleinere Turm klettert
            if (const float l = laenge(o.pos - g.pos); l < nah) nah = l, hin = k;
        }
        if (hin >= 0) {
            const V2 d = norm(ge[hin].pos - g.pos);
            g.blick = norm(g.blick + d * .3f);
            if (nah > 1.15f) {
                g.pos = g.pos + d * (v * 1.7f * DT);
                return true;
            }
            auto& o = ge[hin];
            o.stapel += g.stapel;
            o.matt &= g.matt;
            o.z = GZ::Pause, o.t = 0, o.dauer = 24;
            g.lebt = false;
            melde(EA::WichtHoch, o.pos, float(o.stapel));
            return true;
        }
    }
    const V2 d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = norm(g.blick + d * .2f);
    if (weit > a.reichweite || !gerade(g.pos, dort))
        g.pos = g.pos + d * (v * DT);
    else if (darfAngreifen())
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(30, ansagezeit(a.ansage));
    else if (weit > 5)
        g.pos = g.pos + d * (v * .6f * DT);
    return true;
}
bool Welt::wichtGetroffen(int i, V2 richtung, float stoss, int held, Ha art, int schaden) {
    auto& g = ge[i];
    if (g.stapel < 2 || art == Ha::Neben) return false;
    if (g.blitz > 0) return true;  // der Turm sackt gerade nach unten
    const bool alle = stoss >= 9 || art == Ha::Knall || (held >= 0 && sp[held].z == SZ::Angriff && sp[held].voll);
    const V2 r = laenge(richtung) > .01f ? norm(richtung) : g.blick * -1.f;
    const int weg = alle ? g.stapel : 1;
    int uebrig = g.stapel - weg;
    const V2 p = g.pos;
    const bool matt = g.matt;
    melde(EA::WichtPurzelt, p, float(uebrig));
    gutschrift(held, 2 * weg);
    for (int n = 0; n < weg; n++) {
        int k = i;  // der letzte ist er selbst
        if (n + 1 < weg || uebrig > 0) k = erzeuge(Art::Wicht, p, true);
        if (k < 0) {  // kein Platz mehr: dann ist er eben gleich Staub
            besiegt++, teamPunkte += matt ? 0 : anteil(Art::Wicht);
            continue;
        }
        auto& o = ge[k];
        const float a = (n - (weg - 1) * .5f) * .75f, c = kosinus(a), s = sinus(a);
        const V2 q{r.x * c - r.z * s, r.x * s + r.z * c};
        o.stapel = 1, o.matt = matt;
        o.pos = p + q * .4f;
        o.z = GZ::Betaeubt, o.t = 0, o.dauer = 110;
        o.blitz = 0;
        schadeGegner(k, std::max(1, schaden * 2 / 3), q, 9, still(held), Ha::Nah);
        if (o.lebt) o.schub = q * 11.f, o.geschubst = held;
    }
    if (uebrig > 0) {
        auto& o = ge[i];
        o.stapel = uebrig, o.blitz = 12;
        o.z = GZ::Pause, o.t = 0, o.dauer = 34;
    }
    return true;
}
}  // namespace sim
