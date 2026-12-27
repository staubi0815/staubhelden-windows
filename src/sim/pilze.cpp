// 9-2 „Der Pilzgarten". Bauplan in docs/LEVEL-9-2.md
// Leuchtpilz: ein Blatt aus moor.cpp, das nie sinkt. Wer darauf landet, fliegt hoch und lenkt in der Luft. Wer beim Landen B drückt, fliegt höher.
// Riesenpilz: eine Aufgabe für zwei. Er gibt den Takt vor, alle darauf landen gleichzeitig. Drücken zwei bei derselben Landung B, fliegen alle über die Schlucht.
// Tropfsteinschnecke: klebt an der Decke, nur ihr Schatten läuft einem nach. Dann fällt sie, Haus voran, und steckt kopfüber fest
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
constexpr float HUEPFT = 14.5f, BOING = 17.5f;
constexpr int FENSTER[STUFEN] = {24, 20, 16, 13}, GEDULD_RP = 60 * TAKT;  // so viele Takte vor und nach dem Landen zählt das B
constexpr int SN_RUHE[STUFEN] = {150, 125, 100, 80}, SN_ANSAGE[STUFEN] = {62, 54, 46, 40}, SN_STECKT[STUFEN] = {270, 225, 190, 165};
}  // namespace
// ---------- Leuchtpilz ----------
int Welt::pilzBei(V2 p, float rand) const {
    const int k = blattBei(p, rand);
    return k >= 0 && plan.blatt[size_t(k)].pilz ? k : -1;
}
void Welt::pilzTakt() {
    if (!plan.pilze || gewonnen || wahlZeit) return;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (!da(p) || p.z != SZ::Frei || p.y > .3f || p.kraft == Kr::Riese || p.graebt || nass[size_t(i)] || hopser.fliegt[size_t(i)]) continue;
        const int k = pilzBei(p.pos, p.vorher.hoch || p.hMerken > 0 ? .5f : .4f);
        if (k < 0) continue;
        const bool boing = p.hMerken > 0;
        p.z = SZ::Luft, p.t = p.ladung = 0, p.voll = p.rennt = p.schlag = p.gesaust = p.gehagelt = false;
        p.vy = boing ? BOING : HUEPFT, p.y = std::max(p.y, .02f), p.luft = 1, p.kante = p.hMerken = 0, p.puff = true, p.schub = {};
        p.nochSaus = mehrSpurts(i), p.huepf = p.schwebt = 0;
        p.schutz = std::max(p.schutz, 12);
        melde(EA::PilzHuepf, plan.blatt[size_t(k)].pos, float(i), El::Kein, {boing ? 1.f : 0.f, float(k)});
    }
}
// ---------- Riesenpilz (Art 6 unter „zwei") ----------
int Welt::riesenFenster() const { return FENSTER[int(stufe)]; }
float Welt::riesenHoch(int k) const {  // so hoch sind gerade alle, die darauf hüpfen
    const float f = float(zwei[size_t(k)].t % RP_TAKT) / float(RP_TAKT);
    return RP_HOCH * 4 * f * (1 - f);
}
int Welt::riesenPilz(V2 p) const {
    for (size_t k = 0; k < zwei.size(); k++)
        if (plan.zwei[k].art == 6 && !zwei[k].offen && laenge(plan.zwei[k].griff[0] - p) < RP_R) return int(k);
    return -1;
}
bool Welt::riesenHeld(int i, const Eingabe& e, bool neuH) {  // hüpft mit, solange er darauf ist
    auto& p = sp[size_t(i)];
    if (zwei.empty() || kampf >= 0 || p.z == SZ::Blase || hopser.fliegt[size_t(i)] || p.graebt) return false;
    const int k = riesenPilz(p.pos);
    if (k < 0) return false;
    const float h = riesenHoch(k);
    if (p.z != SZ::Frei && (p.y > h + .6f || p.vy > 0)) return false;  // kommt gerade erst von oben
    auto& z = zwei[size_t(k)];
    p.z = SZ::Frei, p.t = 0, p.vy = 0, p.luft = p.ladung = 0, p.schlag = p.rennt = p.voll = p.puff = p.halten = p.taucht = false, p.schub = p.gleit = {}, p.saust = p.hMerken = 0;
    p.y += (h - p.y) * (p.stemmt > 0 ? 1.f : .4f);
    p.stemmt = 2;
    if (const float l = laenge(e.weg); l > .2f) {
        p.pos = p.pos + e.weg * (3.4f * DT), p.blick = norm(e.weg);
        if (riesenPilz(p.pos) < 0) p.z = SZ::Luft, p.luft = 1, p.kante = 0, p.stemmt = 0;  // hinuntergehüpft
    }
    imFeld(p.pos, .4f);
    if (!neuH) return true;
    const int f = z.t % RP_TAKT, n = z.t / RP_TAKT, fen = FENSTER[int(stufe)];
    if (f >= RP_TAKT - fen || f <= fen) z.rein[size_t(i)] = f <= fen ? n : n + 1, melde(EA::RiesenDruck, p.pos, float(i), El::Kein, {1, float(k)});  // diese Landung meint er
    else melde(EA::RiesenDruck, p.pos, float(i), El::Kein, {0, float(k)});
    return true;
}
void Welt::riesenTakt(int k) {
    auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    const int f = z.t % RP_TAKT, n = z.t / RP_TAKT, fen = FENSTER[int(stufe)];
    int da2 = 0, gut = 0, letzter = -1;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = sp[size_t(i)];
        if (!da(p) || p.stemmt <= 0 || riesenPilz(p.pos) != k) continue;
        da2++;
        if (n > 0 && z.rein[size_t(i)] == n) gut++, letzter = i;
    }
    if (da2) z.geduld++;
    if (da2 && !f) melde(EA::RiesenLandet, q.griff[0], float(da2), El::Kein, {float(n), float(k)});
    if (!da2 || f != fen + 4) return;  // abgerechnet wird, wenn das Fenster zu ist und auch der Computerfreund nachgezogen hat
    const bool hilft = gut == 1 && z.geduld > GEDULD_RP;
    if (hilft && !z.wurm) z.wurm = true, melde(EA::ZweiWurm, q.griff[0]);
    if (gut == 1 && !hilft) return melde(EA::RiesenAllein, q.griff[0], float(letzter), El::Kein, {float(da2), float(k)});
    if (!gut) return;
    z.offen = true, z.t = 0, z.auf = 1;
    teamPunkte += 2;
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (!da(p) || laenge(p.pos - q.griff[0]) > RP_R + .3f) continue;
        p.y = 0;
        hopsen(i, q.griff[1] + V2{float(nr / 2) * 1.2f, nr % 2 ? .8f : -.8f}, 84), nr++;
        gutschrift(i, 8);
    }
    melde(EA::RiesenFliegt, q.griff[0], float(gut), El::Kein, q.griff[1]);
    melde(EA::ZweiOffen, q.ort, float(k), El::Kein, {6, 0});
}
bool Welt::riesenComputer(int i, int k, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    e = Eingabe{};
    if (hopser.fliegt[size_t(i)]) return true;
    const V2 platz = q.griff[0] + V2{i % 2 ? .9f : -.9f, i < 2 ? -.8f : .8f}, d = platz - p.pos;
    if (laenge(d) > .4f) e.weg = norm(d) * std::min(1.f, .3f + laenge(d));
    if (p.stemmt <= 0) return true;
    // Ist ein Mensch dabei, gibt der den Ton an: Drückt er, drückt der Computerfreund bei derselben Landung mit. Sonst macht es ihm nur ab und zu einer vor
    bool mensch = false, will = false;
    int vor = -1;
    const int jetzt = z.t / RP_TAKT, seit = z.t % RP_TAKT, dran = seit <= FENSTER[int(stufe)] ? jetzt : jetzt + 1;
    for (int s = 0; s < MAX_SPIELER; s++) {
        const auto& o = sp[size_t(s)];
        if (!da(o)) continue;
        if (o.computer) vor = vor < 0 ? s : vor;
        else mensch = true, will |= z.rein[size_t(s)] == dran && dran > 0;
    }
    if (mensch && will) return e.hoch = z.rein[size_t(i)] != dran && !p.vorher.hoch && (seit <= FENSTER[int(stufe)] || seit >= RP_TAKT - FENSTER[int(stufe)]), true;
    if (mensch && (i != vor || dran % 4)) return true;
    // Bei jeder Landung drückt er, mal etwas zu früh, mal verschläft er sie
    const int f = z.t % RP_TAKT, n = z.t / RP_TAKT + (f > RP_TAKT / 2);
    const uint32_t h = (uint32_t(n * 131 + i * 977) * 2654435761u) >> 16;
    const int wann = int(float(int(h % 17) - 8) * (1.4f - koennen));
    if (int(h / 17 % 100) < 55 + int(40 * koennen)) e.hoch = f == (RP_TAKT + wann) % RP_TAKT;
    return true;
}
// ---------- Tropfsteinschnecke ----------
// zahl: 0 klebt an der Decke, 1 lässt los, 2 steckt kopfüber fest, 3 klettert wieder hinauf
bool schneckeOben(const Gegner& g) { return g.lebt && g.art == Art::Schnecke && g.zahl != 2; }
void Welt::schnecke(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    const int st = int(stufe);
    g.frist++;
    if (g.zahl == 2) {
        if (g.frist < SN_STECKT[st]) return;
        g.zahl = 3, g.frist = 0;
        return melde(EA::SchneckeHoch, g.pos, float(i));
    }
    if (g.zahl == 3) {
        if (g.frist > 55) g.zahl = 0, g.frist = 0;
        return;
    }
    if (g.zahl == 1) {
        if (g.frist < g.dauer) return;
        g.zahl = 2, g.frist = 0;
        melde(EA::SchneckeFaellt, g.pos, float(i));
        for (int k = 0; k < MAX_GEGNER; k++) {  // wer von ihren Freunden darunter steht, ist platt
            auto& o = ge[size_t(k)];
            if (k == i || !o.lebt || steht(o.art) || int(o.art) >= ARTEN || dahin(o) || o.z == GZ::Entsteht || laenge(o.pos - g.pos) > SN_R + o.dick) continue;
            melde(EA::SchneckePlatt, o.pos, float(k));
            schadeGegner(k, 8, o.pos - g.pos, 3, -1, Ha::Neben);
            if (o.lebt && !schwer(o.art)) betaeube(k, 80);
        }
        return;
    }
    const V2 dort = sp[size_t(ziel)].pos, d = dort - g.pos;
    if (weit > .25f) g.pos = g.pos + norm(d) * std::min(laenge(d), lauftempo(g) * DT), g.blick = norm(d);
    if (g.frist < SN_RUHE[st] + i * 29 % 50 || (weit > .8f && g.frist < SN_RUHE[st] * 3) || !darfAngreifen()) return;
    g.zahl = 1, g.frist = 0, g.dauer = std::max(SN_ANSAGE[st], ansagezeit(a.ansage));
    gefahr(GF::Kreis, g.pos, g.pos, SN_R, 0, g.dauer, 3, a.schaden, i);
    melde(EA::SchneckeLos, g.pos, float(i), El::Kein, {float(g.dauer), 0});
}
}  // namespace sim
