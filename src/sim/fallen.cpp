// Fallen der Staubburg (4-1). Piekser: Platten, aus denen im Takt stumpfe Stacheln schnellen. Maul: Aus der Wand rollt immer wieder ein Stein.
// Beide warnen vorher und treffen Gegner genauso. Drüberspringen geht immer
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int RUHE[STUFEN] = {125, 100, 80, 62}, WACKELT = 45, OBEN = 34;               // Piekser
constexpr int STEIN_PAUSE[STUFEN] = {150, 115, 90, 70}, STEIN_WARNT = 55;               // Maul
constexpr float STEIN_V[STUFEN] = {5.5f, 6.5f, 7.5f, 8.5f}, STEIN_NAH = .95f, STEIN_HOCH = .8f, STACHEL_HOCH = .45f;
}  // namespace
int Welt::fallRunde(const Ding& d) const {  // so lange dauert es, bis alles von vorn beginnt
    const int s = int(stufe);
    if (d.art == DA::Piekser) return RUHE[s] + WACKELT + OBEN;
    return STEIN_PAUSE[s] + STEIN_WARNT + int(d.loch.x / (STEIN_V[s] * DT));
}
int Welt::fallZeit(const Ding& d) const { return (fallUhr + d.nr) % fallRunde(d); }
FP Welt::fallPhase(const Ding& d, float* wie) const {
    const int s = int(stufe), t = fallZeit(d), ruhe = d.art == DA::Piekser ? RUHE[s] : STEIN_PAUSE[s],
              warnt = d.art == DA::Piekser ? WACKELT : STEIN_WARNT;
    if (wie) *wie = t < ruhe ? float(t) / ruhe : t < ruhe + warnt ? float(t - ruhe) / warnt : float(t - ruhe - warnt) / (fallRunde(d) - ruhe - warnt);
    return t < ruhe ? FP::Ruht : t < ruhe + warnt ? FP::Warnt : FP::Trifft;
}
bool Welt::imPiekser(const Ding& d, V2 p, float rand) const {
    return std::fabs(p.x - d.pos.x) < d.loch.x + rand && std::fabs(p.z - d.pos.z) < d.loch.z + rand;
}
V2 Welt::steinWeg(const Ding& d) const {
    const float w = d.dreh * 3.14159265f / 180;
    return {std::sin(w), std::cos(w)};
}
bool Welt::steinRollt(const Ding& d, V2& wo) const {
    float w = 0;
    if (fallPhase(d, &w) != FP::Trifft || d.prall == (fallUhr + d.nr) / fallRunde(d) + 1) return false;
    wo = d.pos + steinWeg(d) * (w * d.loch.x);
    return true;
}
void Welt::steinBricht(Ding& d, V2 wo, int wer) {
    d.prall = (fallUhr + d.nr) / fallRunde(d) + 1;  // für diese Runde ist er weg
    melde(EA::SteinBricht, wo, float(wer));
    if (wer >= 0) gutschrift(wer, 2);
}
void Welt::fallenTakt() {
    if (wahlZeit || gewonnen) return;
    fallUhr++;
    for (auto& d : dinge) {
        if (d.art != DA::Piekser && d.art != DA::Maul) continue;
        const FP z = fallPhase(d);
        const int s = int(stufe), t = fallZeit(d);
        if (d.art == DA::Piekser) {
            if (t == RUHE[s]) melde(EA::PiekserKlickt, d.pos);
            if (z != FP::Trifft) continue;
            const int seit = t - RUHE[s] - WACKELT;
            if (!seit) melde(EA::PiekserHoch, d.pos);
            for (int i = 0; i < MAX_SPIELER; i++) {
                auto& p = sp[i];
                if (!p.aktiv || p.z == SZ::Blase || p.schutz > 0 || p.z == SZ::Rolle || p.y > STACHEL_HOCH || !imPiekser(d, p.pos, .1f)) continue;
                const V2 o = p.pos - d.pos;  // zur nächsten Kante hinaus
                const bool quer = d.loch.x - std::fabs(o.x) < d.loch.z - std::fabs(o.z);
                const V2 raus = quer ? V2{o.x < 0 ? -1.f : 1.f, 0} : V2{0, o.z < 0 ? -1.f : 1.f};
                schadeSpieler(i, 1, p.pos - raus, -1);
                p.schutz = std::max(p.schutz, 45);
                p.schub = p.schub + raus * 6.f;
                melde(EA::Gepiekst, p.pos, float(i));
            }
            if (seit < 8)
                for (int g = 0; g < MAX_GEGNER; g++) {
                    auto& q = ge[g];
                    if (!q.lebt || q.z == GZ::Entsteht || q.flach || fliegt(q) || steht(q.art) || int(q.art) >= ARTEN || !imPiekser(d, q.pos, .1f) || (seit && q.blitz > 0)) continue;
                    schadeGegner(g, 6, q.pos - d.pos, 5, -1, Ha::Neben);
                    if (q.lebt) q.blitz = std::max(q.blitz, 12), betaeube(g, schwer(q.art) ? 40 : 70);
                    fallTreffer++;
                    melde(EA::Gepiekst, q.pos, -1);
                }
            continue;
        }
        if (t == STEIN_PAUSE[s]) melde(EA::MaulKnurrt, d.pos);
        V2 wo;
        if (!steinRollt(d, wo)) continue;
        if (t == STEIN_PAUSE[s] + STEIN_WARNT) melde(EA::SteinRollt, d.pos);
        const V2 weg = steinWeg(d), quer{weg.z, -weg.x};
        bool ganz = true;
        for (int i = 0; i < MAX_SPIELER && ganz; i++) {
            auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase) continue;
            const V2 o = wo - p.pos;
            const float l = laenge(o);
            const bool haut = (p.z == SZ::Angriff || p.z == SZ::Spezial || p.z == SZ::Stoss) && p.t < 16;
            if ((haut && l < 2.2f && (p.z == SZ::Spezial || punkt(norm(o), p.blick) > .3f)) || kegelt(p, l) ||
                (l < STEIN_NAH + .5f && p.z == SZ::Schild && punkt(norm(o), p.blick) > .2f)) {
                steinBricht(d, wo, i), ganz = false;
                continue;
            }
            if (l > STEIN_NAH || p.y > STEIN_HOCH || p.schutz > 0 || p.z == SZ::Rolle) continue;
            schadeSpieler(i, 1, wo, -1);
            p.schutz = std::max(p.schutz, 55);
            p.schub = weg * 5.f + quer * (punkt(o, quer) > 0 ? -5.f : 5.f);
            melde(EA::Gepiekst, p.pos, float(i));
        }
        if (!ganz) continue;
        for (int g = 0; g < MAX_GEGNER; g++) {
            auto& q = ge[g];
            if (!q.lebt || q.z == GZ::Entsteht || q.flach || fliegt(q) || q.blitz > 0 || int(q.art) >= ARTEN || steht(q.art) || abstand(q, wo) > STEIN_NAH) continue;
            const V2 o = q.pos - wo;
            schadeGegner(g, 8, weg * .6f + quer * (punkt(o, quer) > 0 ? 1.f : -1.f), 9, -1, Ha::Neben);
            if (q.lebt) q.blitz = std::max(q.blitz, 12), betaeube(g, schwer(q.art) ? 45 : 80);
            fallTreffer++;
        }
    }
    for (size_t n = 0, viele = ereignisse.size(); n < viele; n++)
        if (const Ereignis e = ereignisse[n]; e.art == EA::Sprungschlag)
            for (auto& d : dinge)
                if (V2 wo; d.art == DA::Maul && steinRollt(d, wo) && laenge(wo - e.pos) < e.wert + .4f) steinBricht(d, wo, -1);
}
// Computerfreunde: warten vor der Falle, gehen durch, wenn Zeit ist, und springen, wenn es knapp wird. Manche merken es nicht immer
void Welt::fallenComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[i];
    if (p.z == SZ::Blase) return;
    const bool geht = laenge(e.weg) > .2f;
    const V2 r = geht ? norm(e.weg) : V2{};
    constexpr float V = 4.4f * DT;  // Meter je Takt
    for (size_t n = 0; n < dinge.size(); n++) {
        const auto& d = dinge[n];
        if ((d.art != DA::Piekser && d.art != DA::Maul) || laenge(d.pos - p.pos) > 30) continue;
        const int R = fallRunde(d), t = fallZeit(d), s = int(stufe);
        const uint32_t h = (uint32_t(n * 131 + (fallUhr + d.nr) / R) * 2654435761u + i * 40503u) >> 16;
        if (float(h % 100) >= 45 + 60 * k) continue;
        if (d.art == DA::Piekser) {
            const int hoch = RUHE[s] + WACKELT, noch = t >= hoch ? 0 : hoch - t;  // Takte, bis sie herausschnellen
            if (imPiekser(d, p.pos, .3f)) {
                const V2 o = p.pos - d.pos;
                const bool quer = d.loch.x - std::fabs(o.x) < d.loch.z - std::fabs(o.z);
                const V2 raus = quer ? V2{o.x < 0 ? -1.f : 1.f, 0} : V2{0, o.z < 0 ? -1.f : 1.f};
                const float bis = quer ? d.loch.x - std::fabs(o.x) : d.loch.z - std::fabs(o.z);
                if (noch < 40 && noch < bis / V + 16 && begehbar(p.pos + raus * (bis + .6f), .4f)) e.weg = raus, e.angriff = e.abwehr = false;
                if (noch > 0 && noch < 8) e.hoch = true;
                continue;
            }
            if (!geht) continue;
            float rein = -1, durch = 0;  // Weg bis zur Platte und über sie hinweg
            for (float l = .1f; l < 9; l += .3f) {
                const bool drin = imPiekser(d, p.pos + r * l, .35f);
                if (drin && rein < 0) rein = l;
                if (drin) durch = l;
                if (rein < 0 && l > 1.4f) break;
            }
            if (rein < 0) continue;
            const int da = int(rein / V), fort = int(durch / V) + 6;
            const bool frei = t < hoch ? fort < noch : da > R - t;
            if (!frei) e.weg = {}, e.renn = false;
            continue;
        }
        const V2 weg = steinWeg(d), quer{weg.z, -weg.x}, o = p.pos - d.pos;
        const float laengs = punkt(o, weg), ab = punkt(o, quer);
        if (laengs < -1 || laengs > d.loch.x + 1) continue;
        const float v = STEIN_V[s] * DT;
        const int los = STEIN_PAUSE[s] + STEIN_WARNT;
        const bool weg_ = d.prall == (fallUhr + d.nr) / R + 1;
        // Takte, bis der Stein hier ankommt. Schon vorbei: erst in der nächsten Runde
        float noch = los + laengs / v - t;
        if (noch < -1.2f / v || weg_) noch += R;
        if (std::fabs(ab) < STEIN_NAH + .35f) {
            if (noch < 18 && noch > 2) {
                e.hoch = true;
                continue;
            }
            const float raus = (STEIN_NAH + .5f - std::fabs(ab)) / V;
            if (noch < raus + 25 && noch > 0) {
                const V2 hin = quer * (ab < 0 ? -1.f : 1.f);
                if (begehbar(p.pos + hin * 1.5f, .4f)) e.weg = hin, e.angriff = e.abwehr = false;
            }
            continue;
        }
        const float naeher = geht ? -punkt(r, quer) * (ab < 0 ? -1.f : 1.f) : 0;  // so schnell geht es auf die Bahn zu
        if (naeher < .15f || std::fabs(ab) > 2.4f) continue;
        const float bis = (std::fabs(ab) - STEIN_NAH - .3f) / (V * naeher), durch = (std::fabs(ab) + STEIN_NAH + .4f) / (V * naeher);
        if (noch < durch + 6 && noch > bis - 1.4f / v) e.weg = {}, e.renn = false;
    }
}
}  // namespace sim
