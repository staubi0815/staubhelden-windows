// 6-2: Kruste über der Lava. Ein Raster aus Zellen zu einem halben Meter, jede ist Lava, Stein auf Zeit oder Stein für immer.
// Dazu der Hopser und das Auftauchen fürs ganze Spiel: Wer hineinfällt, versinkt und steht blinkend wieder am Rand.
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
void Kruste::anlegen(float lang, float quer) {
    nx = int(lang / KR_M + .5f), nz = int(quer / KR_M + .5f);
    halt.assign(size_t(nx * nz), KR_FEST);
    stand++;
}
int Kruste::zelle(V2 o) const {
    const int x = int(std::floor(o.x / KR_M)), z = int(std::floor(o.z / KR_M + float(nz) / 2));
    return x < 0 || z < 0 || x >= nx || z >= nz ? -1 : z * nx + x;
}
V2 Kruste::ort(int k) const { return {(float(k % nx) + .5f) * KR_M, (float(k / nx) + .5f - float(nz) / 2) * KR_M}; }
bool Kruste::fest(V2 o) const {
    const int k = zelle(o);
    return k < 0 || halt[size_t(k)] > 0;
}
void Kruste::flaeche(float ab, float bis, float halb, uint16_t wie) {
    for (int k = 0; k < nx * nz; k++)
        if (const V2 q = ort(k); q.x > ab && q.x < bis && std::fabs(q.z) < halb) halt[size_t(k)] = wie;
    stand++;
}
int Kruste::scheibe(V2 o, float r, uint16_t wie) {  // wie 0: schmilzt weg, sonst wird Lava zu Stein. Zurück kommt, wie viele Zellen es waren
    int n = 0;
    for (int k = 0; k < nx * nz; k++) {
        auto& h = halt[size_t(k)];
        if (h == KR_FEST || laenge(ort(k) - o) > r) continue;
        if (wie ? h < wie : h > 0) n += !wie || !h, h = wie;
    }
    if (n) stand++;
    return n;
}
void Kruste::takt() {
    bool weg = false;
    for (auto& h : halt)
        if (h && h != KR_FEST) weg |= --h == 0 || h == 120;  // zwei Sekunden vorher sieht man es glühen
    if (weg) stand++;
}
V2 Kruste::naechster(V2 o, float hoechstens) const {  // der nächste sichere Fleck, nicht ganz am Rand
    V2 best = o;
    float nah = 1e9f;
    for (int k = 0; k < nx * nz; k++) {
        const V2 q = ort(k);
        const float d = laenge(q - o);
        if (d >= nah || q.x > hoechstens || q.x < 1 || q.x > float(nx) * KR_M - 1 || std::fabs(q.z) > float(nz) * KR_M / 2 - 1) continue;
        bool gut = halt[size_t(k)] > 90;
        for (V2 e : {V2{.7f, 0}, {-.7f, 0}, {0, .7f}, {0, -.7f}}) gut = gut && fest(q + e);
        if (gut) nah = d, best = q;
    }
    return best;
}
V2 Welt::lavaOrt(V2 o) const { return V2{plan.kampf[size_t(std::max(0, kampf))].f.a.x, feldMitte().z} + o; }
V2 Welt::lavaO(int i) const { return sp[size_t(i)].pos - lavaOrt({}); }
float Welt::hopsBogen(int i) const {
    const size_t n = size_t(i);
    const float u = float(hopser.fliegt[n]) / float(std::max(1, hopser.dauer[n]));
    return u > 0 && !hopser.weg[n] ? (8 + float(hopser.dauer[n]) * .1f) * u * (1 - u) : 0;
}
void Welt::hopsen(int i, V2 nach, int dauer) {
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    hopser.von[n] = p.pos, hopser.nach[n] = nach, hopser.fliegt[n] = 1, hopser.weg[n] = 0;
    hopser.dauer[n] = std::max(dauer, int(laenge(nach - p.pos) * 2.6f));  // weite Wege dauern länger
    p.z = SZ::Frei, p.y = p.vy = 0, p.luft = p.ladung = 0, p.schlag = p.rennt = p.puff = false, p.schub = {};
}
void Welt::auftauchen(int i, V2 nach, bool sinkt) {
    hopsen(i, nach, 0);
    hopser.dauer[size_t(i)] = sinkt ? WEG_DAUER : WEG_DAUER - WEG_SINKT, hopser.weg[size_t(i)] = sinkt ? 2 : 1;
}
Fort Welt::fort(int i) const {
    const size_t n = size_t(i);
    if (nass[n] > 0) return {nass[n], sicher[n], true};
    if (hopser.fliegt[n] && hopser.weg[n]) return {hopser.fliegt[n], hopser.nach[n], hopser.weg[n] == 2};
    if (dfLaeuft() && flug.wolke[n]) return {flug.wolke[n], flug.taucht[n], true};
    if (plLaeuft() && planken.faellt[n]) return {planken.faellt[n], plOrt(plNach(i)), true};
    if (fuLaeuft() && flucht.fliegt[n]) return {flucht.fliegt[n], fuOrt(flucht.nach[n]), flucht.dauer[n] <= WEG_DAUER};
    if (steinkugel.da && spiel.art == SA::Kugel && steinkugel.reiter[n].faellt > 0) return {steinkugel.reiter[n].weg, steinkugel.pos + skSteht(i), true};
    if (spiel.art == SA::Pst && kampf >= 0 && pst.heim[n] && pst.weg[n] > 0) return {WEG_DAUER - WEG_SINKT - pst.weg[n] + 1, feldMitte() + V2{pst.nach[n], sp[n].pos.z - feldMitte().z}, false};
    return {};
}
// Während er weg ist, wandert sein Ort schon hinüber. Man sieht es nicht, aber die Kamera kommt so ruhig mit
V2 wandert(V2 von, V2 nach, int t, int dauer, bool sinkt) {
    const int ab = sinkt ? WEG_SINKT : 0;
    const float u = std::clamp(float(t - ab) / float(std::max(1, dauer - ab)), 0.f, 1.f);
    return von + (nach - von) * (u * u * (3 - 2 * u));
}
bool Welt::hopsHeld(int i) {  // wahr: er fliegt gerade und tut sonst nichts
    auto& s = hopser;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    if (!s.fliegt[n]) return false;
    const float u = std::min(1.f, float(++s.fliegt[n]) / float(s.dauer[n]));
    p.pos = s.weg[n] ? wandert(s.von[n], s.nach[n], s.fliegt[n], s.dauer[n], s.weg[n] == 2) : s.von[n] + (s.nach[n] - s.von[n]) * u;
    p.z = SZ::Frei, p.y = 0, p.t = 0, p.laeuft = p.rennt = false, p.ladung = 0;
    if (s.fliegt[n] < s.dauer[n]) return true;
    s.fliegt[n] = 0, p.schutz = s.weg[n] ? WEG_BLINKT : 40;
    melde(s.weg[n] ? EA::WiederDa : EA::KrLandet, p.pos, float(i));
    return true;
}
}  // namespace sim
