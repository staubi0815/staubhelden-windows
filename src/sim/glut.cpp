// Glutberg, die Regeln der ganzen Welt 6. Dampfschlot: Steht jemand darauf, blubbert er und pufft ihn dann hoch in die Luft. Weh tut das
// nicht, Gegner plumpsen benommen herunter. Dazu zwei Gegner: Die Magmurmel zerplatzt in immer kleinere, die auf Dauer wieder zusammenkleben.
// Der Glutkäfer glüht auf (dann prallt jeder Nahschlag ab), lässt die Hitze in einer Welle heraus und ist danach schwarz und offen
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float PUFFT = 14, SPRUNGWEIT[4] = {0, 2.6f, 3.2f, 3.8f};
constexpr int KLEBT[STUFEN] = {0, 330, 250, 190};  // Leicht: nie
bool amBoden(const Gegner& g) {
    return g.lebt && g.z != GZ::Entsteht && !steht(g.art) && g.art != Art::Teil && g.art != Art::Wurzel && !g.riese && !g.flach && !fliegt(g) && !dahin(g) && g.hops <= 0;
}
}  // namespace
// ---------- Dampfschlot ----------
void Welt::schlotPufft(Schlot& s) {
    s.t = s.eilig ? -30 : -SCHLOT_RUHT;
    melde(EA::SchlotPufft, s.pos);
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || p.z == SZ::Blase || p.kraft == Kr::Riese || p.y > .5f || flucht.fliegt[size_t(i)] || laenge(p.pos - s.pos) > SCHLOT_R + .25f) continue;
        p.z = SZ::Luft, p.t = p.ladung = 0, p.voll = p.rennt = p.schlag = false;
        p.vy = s.eilig ? PUFFT + 1.5f : PUFFT, p.luft = 1, p.kante = 0, p.puff = true, p.schub = {};
        p.schutz = std::max(p.schutz, 25);
        melde(EA::SchlotHebt, p.pos, float(i));
    }
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = ge[i];
        if (!amBoden(g) || laenge(g.pos - s.pos) > SCHLOT_R + .35f) continue;
        for (auto& f : gf)
            if (f.von == i) f.lebt = false;
        betaeube(i, HOPS_DAUER + (schwer(g.art) ? 70 : 110));
        g.hops = HOPS_DAUER, g.schub = {};
        if (g.art == Art::Kaefer) kaeferKalt(i, 0);  // der Dampf löscht ihn
        melde(EA::SchlotHebt, g.pos, -1);
    }
}
void Welt::schlotTakt() {
    if (wahlZeit || gewonnen) return;
    for (auto& s : schlote) {
        if (s.t < 0) {
            s.t++;
            continue;
        }
        bool drauf = false;
        for (auto& p : sp) drauf |= p.aktiv && p.z != SZ::Blase && p.kraft != Kr::Riese && p.y < .3f && laenge(p.pos - s.pos) < SCHLOT_R;
        for (auto& g : ge) drauf |= amBoden(g) && g.z != GZ::Schlaeft && g.z != GZ::Betaeubt && laenge(g.pos - s.pos) < SCHLOT_R;
        if (!drauf) {
            s.t = std::max(0, s.t - 2);
            continue;
        }
        if (s.t == 0) melde(EA::SchlotBlubbert, s.pos);
        if ((s.t += s.eilig ? 3 : 1) >= SCHLOT_WARNT) schlotPufft(s);
    }
}
// ---------- Magmurmel ----------
void Welt::murmel(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const int gr = std::clamp(g.stapel, 1, 3);
    if (gr == 1 && KLEBT[int(stufe)]) {  // kommen sich zwei Kleine zu nahe, kleben sie irgendwann zusammen
        int mit = -1;
        for (int k = 0; k < MAX_GEGNER && mit < 0; k++)
            if (k != i && ge[k].lebt && ge[k].art == Art::Murmel && ge[k].stapel == 1 && ge[k].z == GZ::Laeuft && ge[k].eis <= 0 && laenge(ge[k].pos - g.pos) < 1.5f) mit = k;
        g.hilfe = mit >= 0 ? g.hilfe + 1 : std::max(0, g.hilfe - 1);
        if (mit >= 0 && g.hilfe >= KLEBT[int(stufe)]) {
            auto& o = ge[mit];
            g.pos = (g.pos + o.pos) * .5f, imFeld(g.pos, .5f);
            o.lebt = false, g.hilfe = 0, g.stapel = 2;
            g.leben = g.maxLeben = std::max(2, g.maxLeben * 2);
            g.z = GZ::Pause, g.t = 0, g.dauer = 45;
            return void(melde(EA::MurmelKlebt, g.pos, 2));
        }
    }
    const V2 dort = sp[ziel].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = norm(g.blick + d * .15f);
    if (weit < SPRUNGWEIT[gr] && darfAngreifen()) {
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(34, ansagezeit(a.ansage));
        g.von = g.pos, g.nach = dort, g.blick = norm(dort - g.pos);
        gefahr(GF::Kreis, g.nach, g.nach, MURMEL_R[gr], 0, g.dauer, 1, a.schaden, i);
        return;
    }
    const float hopst = std::fabs(std::sin(g.t * .14f + i));  // hüpft in kleinen Sätzen
    if (weit > 1.2f) g.pos = g.pos + d * (lauftempo(g) * (gr == 1 ? 1.25f : gr == 2 ? 1.f : .82f) * (.5f + .8f * hopst) * DT);
}
void Welt::murmelTeilt(int i, V2 richtung) {  // die große ist geplatzt
    const auto alt = ge[i];
    if (alt.art != Art::Murmel || alt.stapel < 2) return;
    V2 q = laenge(richtung) > .01f ? norm(richtung) : V2{1, 0};
    for (float s : {-1.f, 1.f}) {
        const V2 r = norm(V2{-q.z, q.x} * s + q * .5f);
        const int k = erzeuge(Art::Murmel, alt.pos + r * .6f);
        if (k < 0) continue;
        auto& g = ge[k];
        g.stapel = alt.stapel - 1, g.matt = true, g.mal = alt.mal;
        g.leben = g.maxLeben = std::max(1, alt.maxLeben / 2);
        g.t = 26, g.schub = r * 9.f, g.blick = r * -1.f;  // entsteht noch: Derselbe Schlag trifft sie nicht auch
    }
    melde(EA::MurmelTeilt, alt.pos, float(alt.stapel - 1));
}
// ---------- Glutkäfer ----------
void Welt::kaeferKalt(int i, int benommen) {
    auto& g = ge[i];
    const bool war = g.zahl >= KAEFER_KALT - KAEFER_WARNT;
    g.zahl = 0;
    if (war) melde(EA::KaeferKalt, g.pos);
    for (auto& f : gf)
        if (benommen && f.von == i) f.lebt = false;
    if (benommen) betaeube(i, benommen);
}
void Welt::kaefer(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 dort = sp[ziel].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    const bool heiss = g.zahl >= KAEFER_KALT;
    if (++g.zahl == KAEFER_KALT) melde(EA::KaeferGlueht, g.pos);
    if (g.zahl > KAEFER_KALT + KAEFER_HEISS) return kaeferKalt(i, 60);  // niemanden erwischt: ausgekühlt und müde
    g.blick = norm(g.blick + d * (heiss ? .1f : .05f));
    if (heiss && weit < a.reichweite && darfAngreifen()) {
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(40, ansagezeit(a.ansage));
        gefahr(GF::Kreis, g.pos, g.pos, KAEFER_WELLE, 0, g.dauer, 1, a.schaden, i);
        return;
    }
    if (heiss) g.pos = g.pos + g.blick * (lauftempo(g) * 1.35f * DT);
    else if (weit > 4.5f) g.pos = g.pos + d * (lauftempo(g) * .7f * DT);  // kalt bleibt er lieber auf Abstand
    else if (weit < 3) {
        const V2 weg = g.pos - d * (lauftempo(g) * .55f * DT);
        if (begehbar(weg, .6f)) g.pos = weg;
    }
}
}  // namespace sim
