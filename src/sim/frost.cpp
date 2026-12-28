// 6-2 Kalte Füße: Mit Eisschuhen über die Lava. Hinter jedem bleibt eine Spur aus Eis. Kommt er zurück auf Stein oder trifft er eine andere Spur,
// kühlt alles ab, was eingeschlossen ist und keinen Glutgeist enthält. Berührt ein Geist eine offene Spur, schmilzt sie.
// Prinzip: Flächen umranden, wie im Klassiker Qix (1981). Orte: x vom linken Rand des Platzes, z von seiner Mitte
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int PAUSE = 170, WARM[STUFEN] = {15 * TAKT, 11 * TAKT, 9 * TAKT, 7 * TAKT}, PUSTET = FR_PUSTET, STARR = 110;
constexpr float TEMPO[STUFEN] = {2, 2.8f, 3.5f, 4.3f}, PUST_WEIT = 3.8f, GEIST_R = .55f, SPUR_R = .55f;
constexpr int SOLL[STUFEN][FR_RUNDEN] = {{45, 50, 50}, {55, 60, 60}, {60, 65, 65}, {70, 75, 75}}, GEISTER[STUFEN][FR_RUNDEN] = {{1, 1, 2}, {1, 2, 3}, {1, 2, 3}, {2, 3, 4}};
constexpr uint16_t KALT = KR_FEST - 1;  // abgekühlt, im Gegensatz zum Rand
constexpr int FANG = 84;                // in so vielen Zellen (21 m²) ist ein Geist gefangen
V2 richtung(float w) { return {kosinus(w), sinus(w)}; }
}  // namespace
bool Welt::frLaeuft() const { return spiel.art == SA::Frost && kampf >= 0 && !gewonnen; }
int Welt::frWarm(int i) const { return std::clamp(100 - 100 * frost.warm[size_t(i)] / std::max(1, WARM[int(stufe)]), 0, 100); }
std::vector<Flaeche> frInseln(int runde) {  // Stein von Anfang an, von der Mitte des Platzes aus
    if (runde == 2) return {{{-3, -2}, {3, 2}}};
    if (runde == 3) return {{{-8, -4.5f}, {-5, -1.5f}}, {{5, 1.5f}, {8, 4.5f}}};
    return {};
}
void Welt::frRand(V2& p, float r) const {  // vorher bleibt man am Rand, danach ist alles Stein
    if (frLaeuft() || frost.fertig) return;
    for (auto& k : plan.kampf) {
        if (k.spiel != SA::Frost || !k.f.drin(p, -1) || kampfZahl > int(&k - plan.kampf.data())) continue;
        const V2 m = k.f.mitte(), d = p - m, h{FR_LANG / 2 - FR_RAND + r, FR_QUER / 2 - FR_RAND + r};
        if (std::fabs(d.x) >= h.x || std::fabs(d.z) >= h.z) continue;
        if (h.x - std::fabs(d.x) < h.z - std::fabs(d.z)) p.x = m.x + (d.x < 0 ? -h.x : h.x);
        else p.z = m.z + (d.z < 0 ? -h.z : h.z);
    }
}
void Welt::frRunde() {
    auto& s = frost;
    s.kr.anlegen(FR_LANG, FR_QUER);
    const V2 m{FR_LANG / 2, 0};
    s.ganz = s.stein = s.lang = 0;
    for (int k = 0; k < s.kr.nx * s.kr.nz; k++) {
        const V2 o = s.kr.ort(k) - m;
        bool lava = std::fabs(o.x) < FR_LANG / 2 - FR_RAND && std::fabs(o.z) < FR_QUER / 2 - FR_RAND;
        for (auto& f : frInseln(spiel.runde)) lava = lava && !f.drin(o);
        if (lava) s.kr.halt[size_t(k)] = 0, s.ganz++;
    }
    s.spur.assign(s.kr.halt.size(), 0), s.seit.assign(s.kr.halt.size(), 0);
    s.soll = std::max(30, SOLL[int(stufe)][spiel.runde - 1] - (helfer ? 10 : 0) - (spielerzahl() == 1 ? 5 : 0));
    s.geist.clear();
    const int n = std::max(1, GEISTER[int(stufe)][spiel.runde - 1] - (spielerzahl() == 1 && spiel.runde > 1));
    for (int k = 0; k < n; k++) {
        FrGeist g;
        g.o = m + V2{k % 2 ? 6.f : -1.5f, k < 2 ? -5.5f + float(k) * 2 : 5.5f}, g.v = richtung(zufall.f(0, 6.28f));
        s.geist.push_back(g);
    }
    for (int i = 0; i < MAX_SPIELER; i++) s.zellen[size_t(i)] = s.warm[size_t(i)] = 0, s.weg[size_t(i)].clear();
}
void Welt::frStarten() {
    frost = Frost{}, hopser = Hopser{};
    spiel.runde = std::min(haltepunkt, FR_RUNDEN - 1) + 1;
    frRunde();
    melde(EA::FrLos, lavaOrt({2, 0}), float(spiel.runde));
}
void Welt::frSpurWeg(int i) {
    auto& s = frost;
    for (auto& c : s.spur)
        if (c == i + 1) c = 0;
    s.zellen[size_t(i)] = 0, s.kr.stand++;
}
void Welt::frHeiss(int i, EA warum) {
    auto& s = frost;
    melde(warum, sp[size_t(i)].pos, float(i));
    frSpurWeg(i);
    s.warm[size_t(i)] = 0, s.weg[size_t(i)].clear();
    if (!s.kr.fest(lavaO(i))) auftauchen(i, lavaOrt(s.kr.naechster(lavaO(i), FR_LANG)), true);
}
// Alles, was kein Geist mehr erreicht, kühlt ab
void Welt::frSchliessen(int i, bool aufStein) {
    auto& s = frost;
    const int nx = s.kr.nx, n = nx * s.kr.nz;
    std::vector<char> da(size_t(n), 0);
    std::vector<int> r;
    int gefangen = 0;
    for (auto& g : s.geist) {
        if (g.z == 2) continue;
        r.clear();
        const int k0 = s.kr.zelle(g.o);
        if (k0 < 0) continue;
        if (da[size_t(k0)] == 2) {  // steckt mit einem anderen im selben Loch
            g.z = 2, g.t = 0, gefangen++;
            melde(EA::FrFang, lavaOrt(g.o), float(i));
            continue;
        }
        if (da[size_t(k0)]) continue;
        r.push_back(k0), da[size_t(k0)] = 1;
        for (size_t q = 0; q < r.size(); q++)
            for (int e : {r[q] + 1, r[q] - 1, r[q] + nx, r[q] - nx})
                if (e >= 0 && e < n && !da[size_t(e)] && !s.kr.halt[size_t(e)] && !s.spur[size_t(e)]) da[size_t(e)] = 1, r.push_back(e);
        if (int(r.size()) > FANG) continue;
        for (int q : r) da[size_t(q)] = 2;  // gefangen: hier wird es auch kalt
        g.z = 2, g.t = 0, gefangen++;
        gutschrift(i, 8), teamPunkte += 2;
        melde(EA::FrFang, lavaOrt(g.o), float(i));
    }
    int neu = 0;
    V2 mitte{};
    std::array<bool, 4> zu{};
    if (aufStein) zu[size_t(i)] = true;
    for (int k = 0; k < n; k++) {
        if (s.kr.halt[size_t(k)] || s.spur[size_t(k)] || da[size_t(k)] == 1) continue;
        neu++, mitte = mitte + s.kr.ort(k);
        da[size_t(k)] = 2;
        for (int e : {1, -1, nx, -nx, nx + 1, nx - 1, -nx + 1, -nx - 1})
            if (k + e >= 0 && k + e < n && s.spur[size_t(k + e)]) zu[size_t(s.spur[size_t(k + e)] - 1)] = true;
    }
    for (int k = 0; k < n; k++)
        if ((!s.kr.halt[size_t(k)] && !s.spur[size_t(k)] && da[size_t(k)] == 2) || (s.spur[size_t(k)] && zu[size_t(s.spur[size_t(k)] - 1)])) s.kr.halt[size_t(k)] = KALT, s.spur[size_t(k)] = 0, s.stein++;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (zu[size_t(k)]) s.zellen[size_t(k)] = 0, s.warm[size_t(k)] = 0;
    s.kr.stand++;
    if (neu < 6 && !gefangen) return;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (zu[size_t(k)]) gutschrift(k, 2 + neu / 60);
    if (neu) melde(EA::FrKuehlt, lavaOrt(mitte * (1 / float(neu))), float(i), El::Kein, {float(neu), float(std::count(zu.begin(), zu.end(), true))});
}
// A: rundum pusten. Geister fliegen weg und erstarren kurz
void Welt::frPusten(int i, bool neu) {
    auto& s = frost;
    auto& vor = s.vor[size_t(i)];
    vor = neu ? 18 : std::max(0, vor - 1);
    if (!vor || s.fertig || s.pause || sp[size_t(i)].z == SZ::Blase) return;
    if (const int rest = s.puste[size_t(i)]; rest > 0) {  // gleich hat er wieder Luft, dann pustet er von selbst
        if (neu && rest > 18) vor = 0, melde(EA::WinkNein, sp[size_t(i)].pos, float(i), El::Kein, {WK_LUFT, 0});
        return;
    }
    vor = 0;
    s.puste[size_t(i)] = PUSTET;
    melde(EA::FrPustet, sp[size_t(i)].pos, float(i));
    for (auto& g : s.geist)
        if (const V2 d = g.o - lavaO(i); g.z < 2 && laenge(d) < PUST_WEIT) {
            g.z = 1, g.t = STARR, g.v = (laenge(d) > .1f ? norm(d) : V2{1, 0}) * 9.f;
            gutschrift(i, 1);
            melde(EA::FrStarr, lavaOrt(g.o), float(i));
        }
}
void Welt::frGeister() {
    auto& s = frost;
    const int st = int(stufe);
    for (auto& g : s.geist) {
        if (g.z == 2) {
            g.t++;
            continue;
        }
        if (g.z == 1 && --g.t <= 0) g.z = 0, g.v = richtung(zufall.f(0, 6.28f));
        if (g.satt > 0) g.satt--;
        const float soll = g.z ? 0 : (TEMPO[st] + .25f * float(spiel.runde - 1)) * (helfer ? .8f : 1.f) * (g.satt > 0 ? .4f : 1.f);
        const float l = std::max(.01f, laenge(g.v));
        V2 r = g.v * (1 / l);
        if (!g.z) {
            const float w = .028f * sinus(float(s.uhr) * .021f + g.o.z);
            r = {r.x * kosinus(w) - r.z * sinus(w), r.x * sinus(w) + r.z * kosinus(w)};
            if (st > 1 && s.uhr % 8 == 0) {  // auf Schwer zieht es sie zu offenen Spuren
                float nah = 7;
                V2 hin{};
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (sp[size_t(i)].aktiv && s.zellen[size_t(i)] && laenge(lavaO(i) - g.o) < nah) nah = laenge(lavaO(i) - g.o), hin = norm(lavaO(i) - g.o);
                if (nah < 7) r = norm(r + hin * .22f);
            }
        }
        g.v = r * (l + (soll - l) * (g.z ? .08f : .15f));
        const V2 x{g.v.x * DT, 0}, z{0, g.v.z * DT};
        const auto zu = [&](V2 o) { return s.kr.fest(o); };
        bool prall = false;
        if (zu(g.o + x + V2{x.x > 0 ? GEIST_R : -GEIST_R, 0})) g.v.x *= -1, prall = true;
        else g.o = g.o + x;
        if (zu(g.o + z + V2{0, z.z > 0 ? GEIST_R : -GEIST_R})) g.v.z *= -1, prall = true;
        else g.o = g.o + z;
        if (prall && !g.z && st > 1 && s.uhr - g.biss > (st > 2 ? 70 : 130)) {  // knabbert am Stein
            g.biss = s.uhr;
            const int vorher = s.kr.scheibe(g.o, GEIST_R + .7f, 0);
            s.stein = std::max(0, s.stein - vorher);
            if (vorher) melde(EA::FrKnabbert, lavaOrt(g.o));
        }
        if (zu(g.o)) {  // er wurde überdeckt: in die nächste freie Lava
            float nah = 1e9f;
            V2 best = g.o;
            for (int k = 0; k < s.kr.nx * s.kr.nz; k++)
                if (!s.kr.halt[size_t(k)] && laenge(s.kr.ort(k) - g.o) < nah) nah = laenge(s.kr.ort(k) - g.o), best = s.kr.ort(k);
            g.o = best;
        }
        if (g.z) continue;
        for (V2 e : {V2{}, {GEIST_R, 0}, {-GEIST_R, 0}, {0, GEIST_R}, {0, -GEIST_R}}) {
            const int k = s.kr.zelle(g.o + e);
            if (k < 0 || !s.spur[size_t(k)]) continue;
            const int wer = s.spur[size_t(k)] - 1;
            g.v = norm(g.o - s.kr.ort(k)) * laenge(g.v), g.satt = 100;
            melde(EA::FrSchmilzt, lavaOrt(s.kr.ort(k)), float(wer));
            frHeiss(wer, EA::KrHeiss);
            break;
        }
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv && !hopser.fliegt[size_t(i)] && sp[size_t(i)].z != SZ::Blase && laenge(lavaO(i) - g.o) < GEIST_R + .4f && !s.kr.fest(lavaO(i))) g.satt = 100, frHeiss(i, EA::KrHeiss);
    }
}
bool Welt::frSpiel() {
    auto& s = frost;
    if (s.fertig) return ++s.fertig < FR_FERTIG;
    s.uhr++;
    if (s.pause) {
        if (--s.pause) return true;
        spiel.runde++;
        frRunde();
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv && !hopser.fliegt[size_t(i)] && !s.kr.fest(lavaO(i))) auftauchen(i, lavaOrt(s.kr.naechster(lavaO(i), FR_LANG)), true);
        melde(EA::FrRunde, lavaOrt({FR_LANG / 2, 0}), float(spiel.runde));
        return true;
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        const size_t n = size_t(i);
        if (s.puste[n] > 0) s.puste[n]--;
        if (!p.aktiv || p.z == SZ::Blase) {
            if (s.zellen[n]) frSpurWeg(i);
            continue;
        }
        if (hopser.fliegt[n]) continue;
        const V2 o = lavaO(i);
        if (auto& w = s.weg[n]; size_t(s.wegN[n]) < w.size() && laenge(w[size_t(s.wegN[n])] - o) < .45f) s.wegN[n]++;
        const int k = s.kr.zelle(o);
        if (k < 0) continue;
        if (s.kr.halt[size_t(k)]) {
            if (s.zellen[n]) frSchliessen(i, true);
            s.warm[n] = std::max(0, s.warm[n] - 12);
            continue;
        }
        if (++s.warm[n] > WARM[int(stufe)]) {
            frHeiss(i, EA::FrWarm);
            continue;
        }
        const int c = s.spur[size_t(k)];
        const bool alt = c && (c != i + 1 || s.uhr - s.seit[size_t(k)] > 50);
        if (alt && !s.drauf[n]) frSchliessen(i, false);
        s.drauf[n] = alt;
        if (s.kr.halt[size_t(k)]) continue;
        bool neu = false;
        for (int z = -2; z <= 2; z++)
            for (int x = -2; x <= 2; x++) {
                const int q = k + z * s.kr.nx + x;
                if (q < 0 || q >= int(s.spur.size()) || s.kr.halt[size_t(q)] || laenge(s.kr.ort(q) - o) > SPUR_R || s.spur[size_t(q)]) continue;
                s.spur[size_t(q)] = uint8_t(i + 1), s.seit[size_t(q)] = s.uhr, s.zellen[n]++, neu = true;
            }
        if (neu) s.kr.stand++;
    }
    if (++s.lang > KR_ZAEH && s.lang % (6 * TAKT) == 0 && s.soll > 25) s.soll--;
    frGeister();
    if (s.uhr % 6 == 0)
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) frPlan(i);
    const bool alle = std::all_of(s.geist.begin(), s.geist.end(), [](auto& g) { return g.z == 2; });
    if (!alle && s.stein * 100 < s.soll * s.ganz) return true;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (sp[size_t(i)].aktiv) gutschrift(i, 6);
        s.zellen[size_t(i)] = s.warm[size_t(i)] = 0, s.weg[size_t(i)].clear();
    }
    teamPunkte += 2 * anteil(Art::Knochling);
    for (auto& g : s.geist)
        if (g.z < 2) g.z = 2, g.t = 0;
    for (auto& h : s.kr.halt)
        if (!h) h = KALT;
    std::fill(s.spur.begin(), s.spur.end(), uint8_t(0));
    s.kr.stand++, s.stein = s.ganz;
    if (spiel.runde == FR_RUNDEN) {
        s.fertig = 1;
        melde(EA::FrFertig, lavaOrt({FR_LANG / 2, 0}));
        return true;
    }
    haltepunkt = spiel.runde, s.pause = PAUSE;
    melde(EA::FrKalt, lavaOrt({FR_LANG / 2, 0}), float(spiel.runde), El::Kein, {alle ? 1.f : 0.f, 0});
    return true;
}
// Sucht für einen Computerfreund ein Rechteck am Rand, in dessen Nähe gerade kein Geist ist
void Welt::frPlan(int i) {
    auto& s = frost;
    auto& w = s.weg[size_t(i)];
    const V2 o = lavaO(i);
    const bool steht = s.kr.fest(o);
    if (!w.empty()) {
        s.wegT[size_t(i)] += 6;
        if ((steht && s.wegN[size_t(i)] > 1 && !s.zellen[size_t(i)]) || s.wegN[size_t(i)] >= int(w.size()) || s.wegT[size_t(i)] > 900) w.clear();
    }
    if (!steht) {
        if (w.empty()) w = {s.kr.naechster(o, FR_LANG)}, s.wegT[size_t(i)] = s.wegN[size_t(i)] = 0;
        return;
    }
    if (!w.empty()) return;
    const float tempo = 4.6f, reicht = float(WARM[int(stufe)]) / TAKT * tempo * .75f;
    float best = 0;
    std::vector<V2> beste;
    for (int n = 0; n < 14; n++) {
        const int k = int(zufall.n() % uint32_t(s.kr.nx * s.kr.nz));
        if (s.kr.halt[size_t(k)] || s.spur[size_t(k)]) continue;
        const V2 a = s.kr.ort(k);
        for (V2 d : {V2{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
            if (!s.kr.fest(a - d * .5f) || laenge(a - o) > 12) continue;
            const float t = zufall.f(1.8f, 5.5f), weg = zufall.f(2.5f, 7.5f), q = zufall.n() % 2 ? weg : -weg;
            const V2 b = a + d * t, c = b + V2{d.z, d.x} * q;
            if (s.kr.fest(b) || s.kr.zelle(c) < 0) continue;
            V2 e = c;
            float zurueck = 0;
            while (!s.kr.fest(e) && zurueck < t + 5) e = e - d * .5f, zurueck += .5f;
            if (!s.kr.fest(e)) continue;
            const float lang = t + std::fabs(q) + zurueck;
            if (lang > reicht) continue;
            float gefahr = 99;
            for (auto& g : s.geist)
                if (g.z < 2)
                    for (V2 u : {a, (a + b) * .5f, b, (b + c) * .5f, c, (c + e) * .5f}) gefahr = std::min(gefahr, laenge(g.o - u) + (g.z == 1 ? 1.5f : 0));
            if (gefahr < 2.6f) continue;
            const float wert = t * std::fabs(q) * std::min(1.f, gefahr / 6) / (lang + laenge(a - o) * .8f + 3);
            if (wert > best) best = wert, beste = {a - d * .6f, b, c, e - d * .5f};
        }
    }
    if (!beste.empty()) w = beste, s.wegT[size_t(i)] = s.wegN[size_t(i)] = 0;
}
bool Welt::frComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = frost;
    const auto& p = sp[size_t(i)];
    if (!frLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause || hopser.fliegt[size_t(i)]) return true;
    const V2 o = lavaO(i);
    const uint32_t h = (uint32_t(s.uhr / 24) * 2654435761u + uint32_t(i + 5) * 40503u) >> 16;
    if (float(h % 100) > 55 + 50 * koennen) return true;  // schaut kurz in die Luft
    for (auto& g : s.geist)  // ein Geist kommt: pusten
        if (g.z == 0 && s.puste[size_t(i)] == 0 && laenge(g.o - o) < 3.2f && !s.kr.fest(o)) e.angriff = !p.vorher.angriff;
    const auto& w = s.weg[size_t(i)];
    const size_t n = size_t(s.wegN[size_t(i)]);
    if (n >= w.size()) return true;
    const V2 d = w[n] - o;
    e.weg = laenge(d) > .2f ? norm(d) : V2{};
    return true;
}
}  // namespace sim
