// 5-3 „Spiegel drehen": Der Strahl der Laterne geht von Spiegel zu Spiegel bis zu den Gläsern am Tor. Jeder Spiegel schickt das Licht dorthin,
// wohin sein Pfeil zeigt, Y dreht ihn eine Achteldrehung weiter. Der Doppelspiegel schickt zwei Strahlen im rechten Winkel los, ein Spiegel
// steht auf einer Schiene und lässt sich schieben. Staubmotten setzen sich auf die Spiegel und machen sie blind: mit A verscheuchen, mit Y
// blank putzen, oder den Strahl über sie schwenken. Hier geht nichts verloren, es gibt keine Zeit. Orte von der Mitte des Platzes aus
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int FERTIG = 190, PAUSE = 130, HELL = 70, TIPP = 26 * TAKT, MOTTE[STUFEN] = {13 * TAKT, 9 * TAKT, 6 * TAKT, 4 * TAKT};
constexpr float NAH = 2.3f, DICK = .62f, W2 = .70710678f;
constexpr V2 RICHTUNG[8] = {{1, 0}, {W2, W2}, {0, 1}, {-W2, W2}, {-1, 0}, {-W2, -W2}, {0, -1}, {W2, -W2}};
struct Bau {
    V2 lampe;
    std::vector<SpSpiegel> sp;
    std::vector<V2> glas, fels;
};
SpSpiegel steht(V2 o, int soll, bool doppelt = false, int schiene = -1) {
    SpSpiegel s;
    s.o = o, s.soll = soll, s.doppelt = doppelt, s.schiene = schiene < 0 ? -1 : 0, s.sollS = std::max(0, schiene);
    return s;
}
Bau bau(int runde) {
    if (runde == 1) return {{-12, 4}, {steht({-4, 4}, 6), steht({-4, -4}, 0)}, {{11.5f, -4}}, {{4, 4}, {1.5f, 0}}};
    if (runde == 2) return {{-12, -1}, {steht({-6, -1}, 7, true), steht({-1, -6}, 0), steht({1, 6}, 0)}, {{11.5f, -6}, {11.5f, 6}}, {{3, -1}, {-7, 5}}};
    // unten entlang, hinauf zum Doppelspiegel, von dort nach oben zu einem festen Spiegel und nach unten zu dem auf der Schiene
    return {{-12, 6}, {steht({-7, 6}, 6), steht({-7, -3}, 7, true), steht({-3, -7}, 0), steht({0, 1}, 0, false, 1)}, {{11.5f, -7}, {11.5f, 4}}, {{2, 7.4f}, {5, -1.5f}}};
}
}  // namespace
bool Welt::spLaeuft() const { return spiel.art == SA::Spiegel && kampf >= 0 && !gewonnen; }
V2 Welt::spOrt(V2 o) const { return feldMitte() + o; }
V2 Welt::spPlatz(const SpSpiegel& s) const { return s.o + V2{0, s.schiene > 0 ? SP_SCHIENE * float(s.schiene) : 0}; }
std::vector<SpStrahl> Welt::spRechne(const std::vector<SpSpiegel>& sp) const {
    std::vector<SpStrahl> aus;
    std::vector<char> war(sp.size());
    std::vector<std::pair<V2, int>> offen{{spiegel.lampe, 0}};
    std::vector<int> von{-1};
    for (size_t n = 0; n < offen.size() && n < 12; n++) {
        const V2 a = offen[n].first, d = RICHTUNG[offen[n].second & 7];
        SpStrahl s;
        s.a = a;
        float weit = 60;
        const float rx = SP_LANG / 2 + 3, rz = SP_QUER / 2 + 3;
        if (std::fabs(d.x) > .01f) weit = std::min(weit, ((d.x > 0 ? rx : -rx) - a.x) / d.x);
        if (std::fabs(d.z) > .01f) weit = std::min(weit, ((d.z > 0 ? rz : -rz) - a.z) / d.z);
        auto trifft = [&](V2 o, float r, int was) {
            const V2 q = o - a;
            const float l = punkt(q, d), quer = std::fabs(q.x * d.z - q.z * d.x);
            if (l > .8f && l < weit && quer < r) weit = l, s.bei = was;
        };
        for (V2 o : spiegel.fels) trifft(o, 1.05f, -2);
        for (size_t k = 0; k < sp.size(); k++)
            if (int(k) != von[n]) trifft(spPlatz(sp[k]), DICK, int(k));
        for (size_t k = 0; k < spiegel.glas.size(); k++) trifft(spiegel.glas[k], .9f, 100 + int(k));
        s.b = a + d * weit;
        if (s.bei >= 0 && s.bei < 100) {
            const auto& q = sp[size_t(s.bei)];
            s.b = spPlatz(q);
            if (!q.blind && !war[size_t(s.bei)]) {
                war[size_t(s.bei)] = 1;
                offen.push_back({s.b, q.dir}), von.push_back(s.bei);
                if (q.doppelt) offen.push_back({s.b, q.dir + 2}), von.push_back(s.bei);
            }
        }
        aus.push_back(s);
    }
    return aus;
}
bool Welt::spAlle(const std::vector<SpStrahl>& s) const {
    for (size_t k = 0; k < spiegel.glas.size(); k++)
        if (std::none_of(s.begin(), s.end(), [&](auto& q) { return q.bei == 100 + int(k); })) return false;
    return !spiegel.glas.empty();
}
int Welt::spBei(int i) const {
    if (!spLaeuft() || spiegel.fertig || spiegel.pause) return -1;
    int b = -1;
    float nah = NAH;
    for (size_t k = 0; k < spiegel.sp.size(); k++)
        if (const float d = laenge(spOrt(spPlatz(spiegel.sp[k])) - sp[i].pos); d < nah) nah = d, b = int(k);
    return b;
}
void Welt::spRand(V2& p, float r) const {
    if (!spLaeuft()) return;
    auto rund = [&](V2 o, float dick) {
        const V2 d = p - spOrt(o);
        if (const float l = laenge(d); l < dick + r) p = p + (l > .01f ? norm(d) : V2{0, 1}) * std::min(dick + r - l, .13f);  // steht plötzlich ein Fels da, schiebt er sanft
    };
    for (auto& s : spiegel.sp) rund(spPlatz(s), .55f);
    for (V2 o : spiegel.fels) rund(o, 1);
    for (V2 o : spiegel.glas) rund(o, .6f);
    rund(spiegel.lampe, .7f);
}
void Welt::spStarten() {
    spiegel = Spiegel{};
    spiel.runde = std::min(haltepunkt, SP_RUNDEN - 1) + 1;
    spRunde();
}
void Welt::spRunde() {
    auto& s = spiegel;
    const Bau b = bau(spiel.runde == SP_RUNDEN && wertung.dran % 2 ? 2 : spiel.runde);  // was dazukommt, wechselt sich ab
    s.lampe = b.lampe, s.sp = b.sp, s.glas = b.glas, s.fels = b.fels;
    if (zufall.n() % 2) {  // gespiegelt, damit es nicht immer gleich aussieht. Die Schiene braucht ihre Richtung
        if (std::none_of(s.sp.begin(), s.sp.end(), [](auto& q) { return q.schiene >= 0 || q.doppelt; })) {
            s.lampe.z *= -1;
            for (auto& q : s.sp) q.o.z *= -1, q.soll = (8 - q.soll) % 8;
            for (V2& o : s.glas) o.z *= -1;
            for (V2& o : s.fels) o.z *= -1;
        }
    }
    for (auto& q : s.sp) {
        q.dir = (q.soll + 2 + int(zufall.n() % 5)) % 8;  // nie schon richtig, nie nur einen Dreh entfernt
        if (q.schiene >= 0) q.schiene = q.sollS == 0 ? 2 : 0;
    }
    s.motte = {}, s.hell = s.uhr = 0, s.tipp = -1, s.dreht = 0, s.kommt = MOTTE[int(stufe)];
    s.strahl = spRechne(s.sp);
}
// Wahr: Y hat hier schon gewirkt
bool Welt::spHeld(int i, bool neuY, bool winkt) {
    auto& s = spiegel;
    auto& p = sp[i];
    s.ruhe[size_t(i)] = std::max(0, s.ruhe[size_t(i)] - 1);
    const int b = spBei(i);
    if (b < 0) {
        if (winkt && spLaeuft() && !s.fertig && !s.pause && wellenPause <= 0 && p.z == SZ::Frei && blaseBei(i) < 0 && std::any_of(s.sp.begin(), s.sp.end(), [&](auto& q) { return laenge(spOrt(spPlatz(q)) - p.pos) < NAH + 1.4f; }))
            melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_NAEHER), 0});
        return false;
    }
    auto& q = s.sp[size_t(b)];
    if (q.schiene >= 0 && p.laeuft && laenge(spOrt(spPlatz(q)) - p.pos) < 1.35f) {  // dagegenlaufen schiebt ihn eine Raste weiter
        const V2 d = spOrt(spPlatz(q)) - p.pos;
        const float hin = d.z > 0 ? 1.f : -1.f;
        const int neu = q.schiene + int(hin);
        if (std::fabs(d.z) > std::fabs(d.x) * 1.2f && p.blick.z * hin > .75f && neu >= 0 && neu <= 2) {
            if (++q.schub > 26) q.schiene = neu, q.schub = 0, q.t = 0, gutschrift(i, 1), melde(EA::SpSchiebt, spOrt(spPlatz(q)), float(i), El::Kein, {float(b), 0});
            q.wer = i;
        }
    }
    if (!neuY || p.z != SZ::Frei || blaseBei(i) >= 0 || s.ruhe[size_t(i)]) return false;
    if (s.hell && !q.blind) return true;  // alles leuchtet schon: Jetzt dreht keiner mehr etwas weg
    s.ruhe[size_t(i)] = 7;
    if (const V2 d = spOrt(spPlatz(q)) - p.pos; laenge(d) > .1f) p.blick = norm(d);
    if (q.blind) {
        for (auto& m : s.motte)
            if (m.z == 2 && m.ziel == b) m.z = 3, m.t = 0;
        q.blind = 0, q.t = 0, gutschrift(i, 2);
        melde(EA::SpPutzt, spOrt(spPlatz(q)), float(i), El::Kein, {float(b), 0});
        return true;
    }
    q.dir = (q.dir + 1) % 8, q.t = 0, s.dreht++;
    melde(EA::SpDreht, spOrt(spPlatz(q)), float(i), El::Kein, {float(b), q.dir == q.soll ? 1.f : 0.f});
    return true;
}
bool Welt::spSpiel() {
    auto& s = spiegel;
    const V2 m = feldMitte();
    if (s.fertig || s.pause > 0)
        for (auto& k : s.motte)  // auch die letzten Motten zerfallen
            if (k.z == 3 && ++k.t > 30) k.z = 0;
    if (s.fertig) return ++s.fertig < FERTIG;
    if (s.pause > 0) {
        if (--s.pause == 0) spRunde(), melde(EA::SpRunde, m, float(spiel.runde));
        return true;
    }
    s.uhr++;
    for (auto& q : s.sp) {
        q.t++;
        if (q.wer < 0) q.schub = std::max(0, q.schub - 1);
        q.wer = -1;
    }
    const auto vor = s.strahl;
    s.strahl = spRechne(s.sp);
    for (size_t k = 0; k < s.glas.size(); k++) {  // klingt, sobald eines aufleuchtet
        auto da = [&](auto& v) { return std::any_of(v.begin(), v.end(), [&](auto& q) { return q.bei == 100 + int(k); }); };
        if (da(s.strahl) && !da(vor)) melde(EA::SpGlas, spOrt(s.glas[k]), float(k));
    }
    // Motten
    if (--s.kommt <= 0) {
        s.kommt = int(float(MOTTE[int(stufe)]) * zufall.f(.8f, 1.2f) / (.75f + .25f * float(spielerzahl())));
        int da = 0;
        for (auto& k : s.motte) da += k.z == 1 || k.z == 2;
        for (auto& k : s.motte)
            if (!k.z && da < std::min(SP_MOTTEN, 1 + int(stufe) / 2 + spielerzahl() / 2)) {
                k = SpMotte{}, k.z = 1, k.ziel = int(zufall.n() % uint32_t(s.sp.size()));
                k.o = {zufall.f(-SP_LANG / 2, SP_LANG / 2), -SP_QUER / 2 - 1};
                melde(EA::SpMotte, spOrt(k.o));
                break;
            }
    }
    for (auto& k : s.motte) {
        if (!k.z) continue;
        k.t++;
        if (k.z == 3) {
            if (k.t > 30) k = SpMotte{};
            continue;
        }
        const V2 hin = spPlatz(s.sp[size_t(k.ziel)]), d = hin - k.o;
        int wer = -2;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].z == SZ::Angriff && sp[i].t < 13 && laenge(spOrt(k.o) - sp[i].pos) < 2.4f) wer = i;
        if (k.z == 1)
            for (auto& q : s.strahl)  // im Licht zerfällt sie
                if (const V2 l = q.b - q.a; laenge(l) > .5f)
                    if (const float u = std::clamp(punkt(k.o - q.a, l) / punkt(l, l), 0.f, 1.f); laenge(q.a + l * u - k.o) < .6f && laenge(d) > 1.2f) wer = std::max(wer, -1);
        if (wer > -2) {
            if (k.z == 2 && s.sp[size_t(k.ziel)].blind) s.sp[size_t(k.ziel)].blind = 0;
            k.z = 3, k.t = 0;
            if (wer >= 0) gutschrift(wer, 3);
            melde(EA::SpMotteWeg, spOrt(k.o), float(wer));
            continue;
        }
        if (k.z == 2) {
            k.o = hin;
            continue;
        }
        if (laenge(d) > .1f) k.blick = norm(d);
        const V2 quer{-k.blick.z, k.blick.x};
        k.o = k.o + (k.blick * 2.5f + quer * (1.6f * sinus(float(k.t) * .09f))) * DT;
        if (laenge(d) < .5f) {
            k.z = 2, k.t = 0, k.o = hin, s.sp[size_t(k.ziel)].blind = 1;
            melde(EA::SpSetzt, spOrt(hin));
        }
    }
    // Hilfe: Nach einer Weile funkelt der erste Spiegel, der noch falsch steht
    s.tipp = -1;
    if (s.uhr > TIPP / (helfer || stufe == Stufe::Leicht ? 2 : 1))
        for (size_t k = 0; k < s.sp.size() && s.tipp < 0; k++)
            if (s.sp[k].dir != s.sp[k].soll || (s.sp[k].schiene >= 0 && s.sp[k].schiene != s.sp[k].sollS)) s.tipp = int(k);
    s.hell = spAlle(s.strahl) ? s.hell + 1 : 0;
    if (s.hell < HELL) return true;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) gutschrift(i, 6);
    teamPunkte += 6;
    for (auto& k : s.motte)
        if (k.z == 1 || k.z == 2) k.z = 3, k.t = 0;
    if (letzteRunde(SP_RUNDEN)) {
        s.fertig = 1;
        melde(EA::SpFertig, m);
        return true;
    }
    haltepunkt = spiel.runde++, s.pause = PAUSE;
    melde(EA::SpGeschafft, m, float(spiel.runde - 1));
    return true;
}
bool Welt::spComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = spiegel;
    const auto& p = sp[i];
    if (!spLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause) return true;
    const V2 ich = p.pos - feldMitte();
    const uint32_t h = (uint32_t(s.uhr / 45) * 2654435761u + uint32_t(i + 3) * 40503u) >> 16;
    const bool wach = float(h % 100) < 40 + 65 * koennen;
    const bool tippt = (takt + i * 5) % int(34 - 14 * koennen) < 3;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - ich;
        if (laenge(d) <= reicht) return e.weg = norm(d) * .12f, true;
        e.weg = norm(d) * (wach ? 1.f : .5f);
        auto um = [&](V2 o, float r) {  // um Steine und Spiegel herum
            const V2 a = o - ich, quer{-e.weg.z, e.weg.x};
            if (laenge(o - hin) > .5f && punkt(a, e.weg) > 0 && laenge(a) < r + 1.4f && std::fabs(punkt(a, norm(quer))) < r) e.weg = norm(norm(d) + norm(quer) * (punkt(a, quer) > 0 ? -1.4f : 1.4f));
        };
        for (V2 o : s.fels) um(o, 1.6f);
        for (auto& q : s.sp) um(spPlatz(q), 1.15f);
        return false;
    };
    auto naechster = [&](V2 o, int ohne) {
        int b = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (dabei(k) && sp[k].z != SZ::Blase && k != ohne && (b < 0 || laenge(sp[k].pos - spOrt(o)) < laenge(sp[b].pos - spOrt(o)))) b = k;
        return b;
    };
    int motte = -1;
    for (auto& k : s.motte)
        if ((k.z == 1 && k.o.z > -SP_QUER / 2 + .5f) || k.z == 2)
            if (naechster(k.o, -1) == i && (motte < 0 || k.z == 2)) motte = int(&k - s.motte.data());
    if (motte >= 0) {
        const V2 o = s.motte[size_t(motte)].o;
        if (lauf(o, 1.9f)) e.weg = norm(o - ich) * .2f, e.angriff = tippt;
        return true;
    }
    std::vector<char> weg(s.sp.size());
    std::array<bool, 4> hat{};
    for (int runde = 0; runde < MAX_SPIELER; runde++) {
        float nah = 1e9f;
        int wer = -1, was = -1;
        for (int k = 0; k < MAX_SPIELER; k++) {
            if (!dabei(k) || sp[k].z == SZ::Blase || hat[size_t(k)]) continue;
            for (size_t q = 0; q < s.sp.size(); q++) {
                const auto& t = s.sp[q];
                if (weg[q] || (t.dir == t.soll && !t.blind && (t.schiene < 0 || t.schiene == t.sollS))) continue;
                if (const float d = laenge(sp[k].pos - spOrt(spPlatz(t))) + float(q) * 1.5f; d < nah) nah = d, wer = k, was = int(q);
            }
        }
        if (wer < 0) break;
        if (wer == i) {
            const auto& t = s.sp[size_t(was)];
            const V2 o = spPlatz(t);
            if (t.schiene >= 0 && t.schiene != t.sollS) {  // von der anderen Seite dagegenlaufen
                const float hin = t.sollS > t.schiene ? 1.f : -1.f;
                const V2 hinten = o - V2{0, 1.15f * hin};
                if (std::fabs(ich.x - o.x) < .35f && (o.z - ich.z) * hin > .5f) e.weg = {std::clamp(o.x - ich.x, -.3f, .3f), hin};
                else if ((o.z - ich.z) * hin < .6f && std::fabs(ich.x - o.x) < 1.5f) e.weg = norm(V2{ich.x >= o.x ? 1.f : -1.f, -hin * .8f});
                else lauf(hinten, .2f);
                return true;
            }
            if (lauf(o, 1.55f) && wach) e.sprung = tippt;
            return true;
        }
        hat[size_t(wer)] = true, weg[size_t(was)] = 1;
    }
    lauf(V2{-2.f + 2.2f * float(i), 8}, .6f);
    return true;
}
}  // namespace sim
