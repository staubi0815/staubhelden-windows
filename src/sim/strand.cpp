// Muschelbucht, die Regeln der ganzen Welt 5. Flutwelle: Alle paar Sekunden läuft eine Welle vom Meer her über den nassen Sand
// (`watt` in der Leveldatei). Wer springt oder erhöht steht, den trägt sie nicht. Weh tut sie niemandem. Dazu zwei Gegner:
// Die Schnappkrabbe hält einen Helden fest, der Buddler wühlt sich unter dem Sand heran. Auf Holz (`steg`) stößt er sich den Kopf
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int RUHE[STUFEN] = {600, 470, 390, 320}, SPUELT = 34;  // Takte bis zur nächsten Welle, so lange trägt sie einen mit
constexpr int PACKT[STUFEN] = {90, 130, 160, 190};
constexpr float SPUELT_V = 7.f, WELLE_HOCH = .35f;
}  // namespace
// ---------- Flutwelle ----------
int Welt::flutRunde() const { return RUHE[int(stufe)] + FLUT_WARNT + FLUT_LAEUFT; }
bool Welt::flutDa() const { return level && !plan.watt.empty(); }
FP Welt::flutPhase(float* wie) const {
    const int t = flutUhr % flutRunde(), ruhe = RUHE[int(stufe)];
    if (wie) *wie = t < ruhe ? float(t) / ruhe : t < ruhe + FLUT_WARNT ? float(t - ruhe) / FLUT_WARNT : float(t - ruhe - FLUT_WARNT) / FLUT_LAEUFT;
    return t < ruhe ? FP::Ruht : t < ruhe + FLUT_WARNT ? FP::Warnt : FP::Trifft;
}
float Welt::flutFront(const Flaeche& f, float wie) const { return f.a.z - 1.5f + wie * (f.b.z - f.a.z + 3); }
bool Welt::imWatt(V2 p, float rand) const {
    return std::any_of(plan.watt.begin(), plan.watt.end(), [&](auto& f) { return f.drin(p, rand); }) && !aufSteg(p);
}
bool Welt::aufSteg(V2 p, float rand) const {
    return std::any_of(plan.steg.begin(), plan.steg.end(), [&](auto& f) { return f.drin(p, rand); });
}
void Welt::flutTakt() {
    if (!flutDa()) return;
    for (auto& p : sp)
        if (p.spuelt > 0) {
            p.spuelt--;
            if (p.z == SZ::Blase || p.y > WELLE_HOCH) {
                p.spuelt = 0;
                continue;
            }
            p.pos.z += SPUELT_V * DT * std::min(1.f, p.spuelt / 14.f);
            imFeld(p.pos, .5f), dingeFest(p.pos, .45f, {0, 1}, p.y);
        }
    for (auto& g : ge)
        if (g.spuelt > 0) {
            g.spuelt--;
            g.pos.z += SPUELT_V * DT * std::min(1.f, g.spuelt / 14.f);
            imFeld(g.pos, .5f), dingeFest(g.pos, .4f, {0, 1});
        }
    if (wahlZeit || gewonnen || (spiel.art != SA::Keins && spiel.art != SA::Strandgut) || boss.art != BA::Keiner) return;  // in den Spielen ist das Meer still
    float w0 = 0, w1 = 0;
    const FP vor = flutPhase(&w0);
    flutUhr++;
    const FP z = flutPhase(&w1);
    const bool nah = std::any_of(plan.watt.begin(), plan.watt.end(), [&](auto& f) {  // sonst hört man sie im ganzen Level
        return std::any_of(sp.begin(), sp.end(), [&](auto& p) { return p.aktiv && f.drin(p.pos, -10); });
    });
    if (z == FP::Warnt && vor == FP::Ruht && (flutTraf = 0, nah)) melde(EA::FlutWarnt, {});
    if (z == FP::Trifft && vor == FP::Warnt && nah) melde(EA::FlutKommt, {});
    if (z != FP::Trifft || vor != FP::Trifft) return;
    const int nr = flutUhr / flutRunde() + 1;
    for (auto& f : plan.watt) {
        const float a = flutFront(f, w0), b = flutFront(f, w1);
        auto trifft = [&](V2 p) { return p.x > f.a.x && p.x < f.b.x && p.z > f.a.z && p.z < f.b.z && p.z > a && p.z <= b && !aufSteg(p); };
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase || p.kraft == Kr::Riese || p.flutNr == nr || !trifft(p.pos)) continue;
            p.flutNr = nr;  // jede Welle nur einmal
            if (p.y > WELLE_HOCH) {
                gutschrift(i, 1), melde(EA::FlutGehuepft, p.pos, float(i));
                continue;
            }
            bool fest = p.z == SZ::Schild || p.z == SZ::Kuppel;  // hinter dem Schild steht man fest, wer dicht dahinter ist, auch
            for (auto& q : sp)
                fest |= q.aktiv && (q.z == SZ::Schild || q.z == SZ::Kuppel) && std::fabs(q.pos.x - p.pos.x) < 1.2f && p.pos.z - q.pos.z > 0 && p.pos.z - q.pos.z < 2.2f;
            if (fest) {
                melde(EA::Block, p.pos);
                continue;
            }
            p.spuelt = SPUELT, p.ladung = 0, p.rennt = p.voll = false;
            if (p.z == SZ::Angriff || p.z == SZ::Rolle) p.z = SZ::Frei, p.t = 0;
            flutTraf |= 1 << i;
            melde(EA::FlutTrifft, p.pos, float(i));
        }
        for (int i = 0; i < MAX_GEGNER; i++) {
            auto& g = ge[i];
            if (!g.lebt || g.z == GZ::Entsteht || steht(g.art) || g.art == Art::Teil || g.art == Art::Wurzel || g.art == Art::Krabbe || g.riese || g.flach || g.flutNr == nr || fliegt(g) || !trifft(g.pos)) continue;
            g.flutNr = nr;
            if (unten(g)) {  // aus dem Sand gespült
                buddlerRaus(i, 150);
                g.spuelt = SPUELT;
                continue;
            }
            if (dahin(g)) continue;
            g.spuelt = SPUELT;
            betaeube(i, schwer(g.art) ? 50 : 100);
            melde(EA::FlutTrifft, g.pos, -1);
        }
    }
}
// Computerfreunde springen über die Welle. Wer wenig kann, passt manchmal nicht auf
void Welt::flutComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[i];
    float w = 0;
    if (!flutDa() || p.z == SZ::Blase || (spiel.art != SA::Keins && spiel.art != SA::Strandgut) || boss.art != BA::Keiner || flutPhase(&w) != FP::Trifft) return;
    const uint32_t h = (uint32_t(flutUhr / flutRunde() + 7) * 2654435761u + uint32_t(i) * 40503u) >> 16;
    if (float(h % 100) >= 35 + 65 * k) return;
    for (auto& f : plan.watt)
        if (f.drin(p.pos, 1)) {
            const float kommt = p.pos.z - flutFront(f, w), v = (f.b.z - f.a.z + 3) / (FLUT_LAEUFT * DT);
            if (kommt > -.6f && kommt < v * .24f) e.hoch = p.y > .05f || flutUhr % 2;
        }
}
// ---------- Schnappkrabbe ----------
void Welt::krabbeLos(int i, int held) {  // lässt los und muss sich erst sammeln
    auto& g = ge[i];
    const int k = g.jagt;
    g.jagt = -1;
    if (k >= 0 && sp[k].fest > 0) losreissen(k, held);
    if (g.lebt) betaeube(i, 100);
}
bool Welt::krabbeHaelt(int i) {
    auto& g = ge[i];
    if (g.jagt < 0) return false;
    const auto& p = sp[g.jagt];
    if (!p.aktiv || p.z == SZ::Blase || p.fest <= 0 || g.z != GZ::Pause || g.eis > 0 || g.netz > 0 || laenge(p.pos - g.pos) > 2.2f) return krabbeLos(i, -1), true;
    g.t = 0;
    return true;
}
void Welt::krabbe(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 dort = sp[ziel].pos;
    if (weit > 5) {  // von weitem kommt sie heran, aber immer seitwärts im Bogen
        const V2 d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos), q{d.z, -d.x};
        g.blick = norm(g.blick + q * (.2f * (i % 2 ? 1.f : -1.f)));
        g.pos = g.pos + norm(d + q * (.5f * std::sin(g.t * .035f + i))) * (lauftempo(g) * DT);
        return;
    }
    const float seite = (g.t / 110 + i) % 2 ? 1.f : -1.f, w0 = std::atan2(g.pos.x - dort.x, g.pos.z - dort.z) + .5f * seite;
    V2 q = dort + V2{std::sin(w0), std::cos(w0)} * 2.5f;
    if (!begehbar(q, .5f)) q = dort;
    g.blick = norm(g.blick + norm(dort - g.pos) * .25f);
    g.pos = g.pos + norm(q - g.pos) * (lauftempo(g) * DT);
    if (++g.frist > 60 + i * 17 % 50 && weit < a.reichweite && sp[ziel].fest <= 0 && darfAngreifen()) {
        g.frist = 0, g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(34, ansagezeit(a.ansage));
        g.blick = norm(dort - g.pos), g.von = g.pos, g.nach = g.pos + g.blick * 1.5f;
        melde(EA::KrabbeHebt, g.pos);
    }
}
void Welt::krabbeSchnappt(int i) {  // springt mit den letzten Takten der Ansage vor
    auto& g = ge[i];
    const int sprung = 8;
    if (g.t >= g.dauer - sprung) g.pos = g.von + (g.nach - g.von) * std::min(1.f, float(g.t - g.dauer + sprung) / sprung), imFeld(g.pos, .5f);
    if (g.t < g.dauer) return;
    g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[int(g.art)].pause;
    int wen = -1;
    float nah = 1.15f;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (const auto& p = sp[k]; p.aktiv && p.z != SZ::Blase && p.fest <= 0 && p.schutz <= 0 && p.z != SZ::Rolle && p.y < .5f && p.kraft != Kr::Riese)
            if (const float l = laenge(g.pos + g.blick * .5f - p.pos); l < nah) nah = l, wen = k;
    if (wen < 0) return void(melde(EA::KrabbeSchnappt, g.pos));
    auto& p = sp[wen];
    if (p.z == SZ::Haufen || ((p.z == SZ::Schild || p.z == SZ::Kuppel) && punkt(norm(g.pos - p.pos), p.blick) > -.2f)) {  // schnappt in den Schild
        p.geblockt++, gutschrift(wen, 2), melde(EA::Block, p.pos);
        return betaeube(i, 90);
    }
    if (stufe >= Stufe::Schwer) {
        schadeSpieler(wen, w.gegner[int(g.art)].schaden, g.pos, i);
        if (p.z == SZ::Blase) return;
    }
    g.jagt = wen, p.fest = PACKT[int(stufe)], p.ladung = 0, p.rennt = false;
    if (p.z != SZ::Luft) p.z = SZ::Frei, p.t = 0;
    melde(EA::KrabbePackt, p.pos, float(wen));
}
// ---------- Buddler ----------
void Welt::buddlerRaus(int i, int benommen) {
    auto& g = ge[i];
    if (g.art == Art::Loewe) return loeweRaus(i, -1);
    g.z = GZ::Pause, g.t = 0, g.dauer = 1, g.frist = 0;
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    betaeube(i, benommen);
    melde(EA::BuddlerHoch, g.pos, 1);
}
void Welt::buddler(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    if (aufSteg(g.pos)) {  // Holz! Autsch
        buddlerRaus(i, 170);
        melde(EA::BuddlerBums, g.pos);
        g.frist = -150;  // danach sucht er erst einmal das Weite
        return;
    }
    V2 d = norm((level && kampf < 0 ? wegZu(g.pos, sp[ziel].pos) : sp[ziel].pos) - g.pos);
    if (g.frist < 0) {
        g.frist++, d = d * -1.f;
        if (!begehbar(g.pos + d * 1.2f, .5f)) d = {d.z, -d.x};
        if (aufSteg(g.pos + d * .6f)) d = d * -1.f;
    }
    g.blick = norm(g.blick + d * .12f);
    if (g.frist >= 0 && weit < a.reichweite && darfAngreifen()) {
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(40, ansagezeit(a.ansage));
        gefahr(GF::Kreis, g.pos, g.pos, 1.25f, 0, g.dauer, 1, a.schaden, i);
        melde(EA::BuddlerWarnt, g.pos);
        return;
    }
    g.pos = g.pos + g.blick * (lauftempo(g) * DT);
    imFeld(g.pos, .5f);
}
}  // namespace sim
