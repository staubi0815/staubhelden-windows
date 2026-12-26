// Aufheben und werfen: Y nimmt Krug, Kiste oder Fass hoch, A wirft, Y stellt wieder ab. Was drin ist, liegt dann dort, wo es zerbricht
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float HEB_WEIT = 1.55f;
static float staerke(const KampfWerte& k, int nr) {  // je schwerer, desto kräftiger
    return nr == int(BR::Fass) ? k.last_fass : nr == int(BR::Kiste) || nr >= int(BR::Sandball) ? k.last_kiste : k.last_krug;
}
int Welt::lastBei(int i) const {  // was er gerade hochheben kann, sonst -1
    const auto& p = sp[i];
    if (!level || p.last >= 0 || p.stein || p.z == SZ::Blase || p.fest > 0 || p.kraft == Kr::Riese || traegt(i) >= 0 || lichtTraegt() == i ||
        kroneTraegt() == i || (spiel.art != SA::Keins && kampf >= 0))
        return -1;
    int b = -1;
    float nah = HEB_WEIT;
    for (size_t k = 0; k < dinge.size(); k++) {
        const auto& d = dinge[k];
        if (d.art != DA::Bruch || d.fertig || d.nr == int(BR::Strauch)) continue;
        const V2 hin = d.pos - p.pos;
        // Was vor ihm steht, geht vor. Ganz nah reicht auch von der Seite
        const float l = laenge(hin) + (laenge(hin) > .1f && punkt(norm(hin), p.blick) < .2f ? .4f : 0);
        if (l < nah) nah = l, b = int(k);
    }
    return b;
}
void Welt::hebeAuf(int i, int k) {
    auto& p = sp[i];
    auto& d = dinge[k];
    if (d.wer >= 0) ge[d.wer].lebt = false;
    d.wer = -1, d.fertig = true, d.t = 0;  // steht nicht mehr da, ist aber noch heil
    p.last = k, p.lastT = p.hebT = 0;
    p.ladung = p.kombo = p.merken = 0, p.voll = p.rennt = false;
    if (laenge(d.pos - p.pos) > .1f) p.blick = norm(d.pos - p.pos);
    melde(EA::Gehoben, d.pos, float(i), El::Kein, {float(d.nr), 0});
}
void Welt::lastFaellt(int i) {  // vor Schreck fallen gelassen, zerbricht zu seinen Füßen
    auto& p = sp[i];
    if (p.last < 0) return;
    const int k = p.last;
    p.last = -1;
    dinge[k].pos = p.pos + p.blick * .7f;
    imFeld(dinge[k].pos, .3f);
    bruchTreffer(k, -1);
}
V2 Welt::lastZiel(int i) const {
    const auto& p = sp[i];
    const int z = p.anvisiert >= 0 ? p.anvisiert : zielFuer(p.pos, p.blick, w.k.last_weit, .35f);
    V2 nach = p.pos + p.blick * (w.k.last_weit * .75f);
    if (z >= 0) {
        const V2 d = ge[z].pos - p.pos;
        nach = laenge(d) > w.k.last_weit ? p.pos + norm(d) * w.k.last_weit : ge[z].pos;
    }
    imFeld(nach, .3f);
    return nach;
}
// Beide Hände voll: nur laufen, springen, werfen, abstellen
void Welt::lastHeld(int i, Eingabe& e, bool& neuA, bool neuY) {
    auto& p = sp[i];
    p.lastT++;
    if (p.z == SZ::Getroffen || p.z == SZ::Blase || p.kraft == Kr::Riese || (spiel.art != SA::Keins && kampf >= 0)) return lastFaellt(i);
    const bool wirft = neuA;
    if (wirft) {
        auto f = std::find_if(lf.begin(), lf.end(), [](auto& q) { return !q.lebt; });
        if (f != lf.end()) {
            const V2 nach = lastZiel(i);
            if (laenge(nach - p.pos) > .2f) p.blick = norm(nach - p.pos);
            *f = Last{true, p.last, i, 0, 12 + int(laenge(nach - p.pos) * 2.4f), p.pos + p.blick * .4f, nach, p.y};
            melde(EA::Geworfen, p.pos, float(i), El::Kein, {float(dinge[p.last].nr), 0});
            p.last = -1, p.lastT = 0;
            p.abwehrPause = std::max(p.abwehrPause, 8), p.sprungPause = std::max(p.sprungPause, 8);
        }
    } else if (neuY && p.lastT > 10 && p.z == SZ::Frei && blaseBei(i) < 0 && dingBei(i) < 0) {  // abstellen, wo Platz ist
        V2 o = p.pos + p.blick * .95f;
        const V2 soll = o;
        imFeld(o, .45f);
        if (laenge(o - soll) < .1f && laenge(o - p.pos) > .6f && p.y < .1f) {
            auto& d = dinge[p.last];
            d.pos = o, d.fertig = false, d.wer = -1, d.t = 0;
            melde(EA::Abgestellt, o, float(i), El::Kein, {float(d.nr), 0});
            p.last = -1, p.lastT = 0;
        }
    }
    neuA = e.angriff = false;
}
void Welt::lastTakt() {
    for (auto& f : lf) {
        if (!f.lebt) continue;
        f.t++;
        auto& d = dinge[f.ding];
        d.pos = f.wo();
        if (f.t > 3 && ruFrisst(f.ding, f.wer, d.pos)) {
            f.lebt = false;
            continue;
        }
        bool knallt = f.t >= f.dauer;
        if (f.t > 3)
            for (auto& g : ge)
                knallt |= g.lebt && g.z != GZ::Entsteht && !g.flach && !steht(g.art) && g.art != Art::Ball && f.hoehe() < 1.9f && abstand(g, d.pos) < .5f;
        for (int k = 0; k < MAX_PFAEHLE && f.t > 3; k++) knallt |= pf[k].lebt && laenge(pf[k].pos - d.pos) < .6f;
        if (!knallt) continue;
        f.lebt = false;
        imFeld(d.pos, .3f);
        const V2 o = d.pos;
        const int nr = d.nr;
        bruchTreffer(f.ding, f.wer);
        melde(EA::LastKracht, o, w.k.last_radius, El::Kein, {float(nr), 0});
        const float st = staerke(w.k, nr);
        int zahl = 0;
        for (int g = 0; g < MAX_GEGNER; g++) {
            if (!ge[g].lebt || ge[g].z == GZ::Entsteht || ge[g].flach || abstand(ge[g], o) > w.k.last_radius + .3f) continue;
            zahl += !steht(ge[g].art);
            schadeGegner(g, int(st), ge[g].pos - o, 8, f.wer, Ha::Knall);
            if (ge[g].lebt && !steht(ge[g].art)) betaeube(g, int(w.k.last_betaeubt * (schwer(ge[g].art) ? .5f : 1.f)));
        }
        if (zahl) gutschrift(f.wer, 1);
        pfaehleTreffen(o, w.k.last_radius, f.wer);
    }
}
}  // namespace sim
