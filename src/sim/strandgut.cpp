// 5-2 „Strandgut bergen": Jede Welle spült Fietes verlorene Sachen auf den nassen Sand, und die nächste holt sich wieder, was dort liegen
// bleibt. Mit Y nehmen, zum Karren tragen oder mit A werfen, auch einem Freund zu. Anker, Steuerrad und Truhe sind schwer: Fasst einer mit
// an, geht es flott. Wen die Welle mit einem Stück in der Hand erwischt, dem nimmt sie es ab. Ab der zweiten Runde zwicken sich Krabben
// etwas. Verloren geht nie etwas, und weh tut hier nichts. Orte von der Mitte des Platzes aus
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int WELLEN[STUFEN] = {0, 5, 4, 3}, FERTIG = 190, PAUSE = 120, KRABBENZEIT[STUFEN] = {11 * TAKT, 8 * TAKT, 6 * TAKT, 5 * TAKT};
constexpr float NAH = 2.1f, WURF = 7, KARREN = 1.35f;
bool schwer(int art) { return art >= SG_SCHWER; }
}  // namespace
bool Welt::sgLaeuft() const { return spiel.art == SA::Strandgut && kampf >= 0 && !gewonnen; }
V2 Welt::sgOrt(V2 o) const { return feldMitte() + o; }
int Welt::sgWellen() const { return frist() ? 0 : WELLEN[int(stufe)] ? WELLEN[int(stufe)] + std::min(strandgut.versuch, 4) + (helfer ? 1 : 0) + (spielerzahl() == 1) : 0; }
int Welt::sgBei(int i) const {
    if (!sgLaeuft() || strandgut.fertig || strandgut.pause || strandgut.traegt[size_t(i)] >= 0) return -1;
    int b = -1;
    float nah = NAH;
    for (size_t k = 0; k < strandgut.st.size(); k++)
        if (const auto& q = strandgut.st[k]; q.z == 2)
            if (const float d = laenge(sgOrt(q.o) - sp[i].pos) - (schwer(q.art) ? .4f : 0); d < nah) nah = d, b = int(k);
    return b;
}
bool Welt::sgHilft(int i) const {
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != i && sp[k].aktiv && sp[k].z != SZ::Blase && strandgut.traegt[size_t(k)] < 0 && laenge(sp[k].pos - sp[i].pos) < 2.f) return true;
    return false;
}
float Welt::sgTempo(int i) const {
    if (!sgLaeuft() || strandgut.traegt[size_t(i)] < 0) return 1;
    return !schwer(strandgut.st[size_t(strandgut.traegt[size_t(i)])].art) ? .9f : sgHilft(i) ? .86f : .48f;
}
void Welt::sgRand(V2& p, float r) const {
    for (auto& k : plan.kampf) {
        if (k.spiel == SA::Tauchen && !taLaeuft())  // vorher und nachher steht dort Wasser
            if (const float x = p.x - k.f.a.x; x > TA_UFER - r && x < TA_LANG - TA_UFER + r) p.x = k.f.a.x + (x < TA_LANG / 2 ? TA_UFER - r : TA_LANG - TA_UFER + r);
        if (k.spiel != SA::Strandgut || !k.f.drin(p)) continue;
        const V2 o = k.f.mitte() + SG_KARREN, d = p - o;
        if (const float l = laenge(d); l < KARREN + r) p = o + (l > .01f ? norm(d) : V2{0, -1}) * (KARREN + r);
    }
}
void Welt::sgStarten() {
    strandgut = Strandgut{};
    spiel.runde = std::min(haltepunkt, SG_RUNDEN - 1) + 1;
    sgRunde();
}
void Welt::sgRunde() {
    auto& s = strandgut;
    const int n = spielerzahl(), r = spiel.runde, gross = r - 1 + (n > 2 && r > 1), klein = std::max(2, 3 + 2 * n - (r == 3) - std::min(2, s.versuch));
    s.st.clear(), s.traegt.fill(-1), s.krabbe = {}, s.hat = s.wellen = s.uhr = 0, s.kommt = KRABBENZEIT[int(stufe)];
    for (int k = 0; k < klein + gross; k++) {
        SgStueck q;
        q.art = k < klein ? int(zufall.n() % uint32_t(SG_SCHWER)) : SG_SCHWER + (k - klein + r) % (SG_ARTEN - SG_SCHWER);
        s.st.push_back(q);
    }
    for (auto& p : sp) p.flutNr = 0;  // die Wellen zählen wieder von vorn
    flutUhr = flutRunde() - 1;  // gleich ist wieder Ebbe, und alles liegt da
}
// Aus der Hand: geworfen, hingelegt oder verloren
void Welt::sgAblegen(int i, bool wirft) {
    auto& s = strandgut;
    auto& p = sp[i];
    const size_t n = size_t(i);
    auto& q = s.st[size_t(s.traegt[n])];
    const V2 ich = p.pos - feldMitte();
    s.traegt[n] = -1, s.seit[n] = 0;
    if (!wirft || schwer(q.art)) {
        V2 o = p.pos + p.blick * .9f;
        imFeld(o, .5f), sgRand(o, .5f);
        q.z = 2, q.t = 0, q.wer = -1, q.o = o - feldMitte();
        melde(EA::SgLegt, o, float(i), El::Kein, {float(q.art), 0});
        return;
    }
    V2 nach = ich + p.blick * 4.5f;
    int wer = -1;
    float nah = 9;
    for (int k = 0; k < MAX_SPIELER; k++) {  // einem Freund in Blickrichtung zu
        const V2 d = sp[k].pos - p.pos;
        if (k != i && sp[k].aktiv && sp[k].z != SZ::Blase && s.traegt[size_t(k)] < 0 && laenge(d) > 1.2f && laenge(d) < nah && punkt(norm(d), p.blick) > .85f) nah = laenge(d), wer = k;
    }
    if (const V2 d = SG_KARREN - ich; laenge(d) < WURF && (wer < 0 || punkt(norm(d), p.blick) > .85f))
        nach = SG_KARREN;
    else if (wer >= 0)
        nach = sp[wer].pos - feldMitte();
    else {
        V2 o = sgOrt(nach);
        imFeld(o, .5f), nach = o - feldMitte();
    }
    if (laenge(nach - ich) > .2f) p.blick = norm(nach - ich);
    q.z = 4, q.t = 0, q.wer = i, q.von = q.o = ich, q.nach = nach, q.dauer = 15 + int(laenge(nach - ich) * 3);
    melde(EA::SgWirft, p.pos, float(i), El::Kein, {float(q.art), 0});
}
// Wahr: Y oder A hat hier schon gewirkt
bool Welt::sgHeld(int i, bool neuA, bool neuY, bool winkt) {
    auto& s = strandgut;
    auto& p = sp[i];
    const size_t n = size_t(i);
    s.seit[n]++;
    if (s.traegt[n] < 0) {
        const int b = sgBei(i);
        if (b < 0 && winkt && p.z == SZ::Frei && !s.fertig && !s.pause && wellenPause <= 0 && blaseBei(i) < 0 && dingBei(i) < 0) {
            const bool fast = std::any_of(s.st.begin(), s.st.end(), [&](auto& q) { return q.z == 2 && laenge(sgOrt(q.o) - p.pos) < NAH + 1.4f; });
            melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(fast ? WK_NAEHER : WK_NICHTS), 0});
        }
        if (b < 0 || !(neuY || p.hebT > 0) || p.z != SZ::Frei || blaseBei(i) >= 0 || s.seit[n] < 6) return false;
        auto& q = s.st[size_t(b)];
        for (auto& k : s.krabbe)
            if (k.hat == b) k.hat = -1, k.z = 3, k.t = 0;  // vor der Nase weggeschnappt
        q.z = 3, q.t = 0, q.wer = i, s.traegt[n] = b, s.seit[n] = 0;
        p.hebT = p.yMerken = p.ladung = p.kombo = p.merken = 0, p.voll = false;
        if (const V2 d = sgOrt(q.o) - p.pos; laenge(d) > .1f) p.blick = norm(d);
        melde(EA::SgNimmt, sgOrt(q.o), float(i), El::Kein, {float(q.art), 0});
        return true;
    }
    if (p.z == SZ::Blase || p.z == SZ::Getroffen) return sgAblegen(i, false), false;
    if ((neuA || neuY) && s.seit[n] > 10) sgAblegen(i, neuA);
    return true;
}
bool Welt::sgSpiel() {
    auto& s = strandgut;
    const V2 m = feldMitte();
    if (s.fertig) return ++s.fertig < FERTIG;
    if (s.pause > 0) {
        if (--s.pause == 0) sgRunde(), melde(EA::SgRunde, m, float(spiel.runde));
        return true;
    }
    s.uhr++;
    float wie = 0;
    const FP z = flutPhase(&wie);
    const bool ebbt = z == FP::Ruht && flutUhr % flutRunde() == 0;  // die Welle ist gerade abgelaufen
    if (ebbt && s.uhr > 30) {
        s.wellen++;
        if (const int bis = sgWellen(); bis && s.wellen == bis - 1) melde(EA::SgKnapp, m);
        if (const int bis = sgWellen(); bis && s.wellen >= bis) {
            s.versuch += mitgemacht(), sgRunde();
            melde(EA::SgNochmal, m, float(s.versuch));
            return true;
        }
    }
    auto hinaus = [&](SgStueck& q) {
        q.z = 6, q.t = 0, q.dauer = 60, q.von = q.o, q.nach = {q.o.x, -SG_QUER / 2 - 2.5f}, q.wer = -1;
        melde(EA::SgSpuelt, sgOrt(q.o), float(q.art));
    };
    // Wen die Welle trägt, dem nimmt sie sein Stück ab
    for (int i = 0; i < MAX_SPIELER; i++)
        if (const size_t n = size_t(i); s.traegt[n] >= 0) {
            auto& q = s.st[size_t(s.traegt[n])];
            q.o = sp[i].pos - m;
            if (!sp[i].aktiv)
                q.z = 2, s.traegt[n] = -1;
            else if (sp[i].spuelt > 0)
                s.traegt[n] = -1, s.seit[n] = 0, hinaus(q);
            else if (laenge(q.o - SG_KARREN) < KARREN + 1.15f) {  // da
                q.z = 5, q.t = 0, s.traegt[n] = -1, s.seit[n] = 0, s.hat++;
                gutschrift(i, schwer(q.art) ? 6 : 3), teamPunkte += schwer(q.art) ? 4 : 2;
                if (schwer(q.art))
                    for (int k = 0; k < MAX_SPIELER; k++)
                        if (k != i && sp[k].aktiv && laenge(sp[k].pos - sp[i].pos) < 2.4f) gutschrift(k, 4);
                melde(EA::SgDrin, sgOrt(SG_KARREN), float(i), El::Kein, {float(q.art), float(int(s.st.size()) - s.hat)});
            }
        }
    for (size_t k = 0; k < s.st.size(); k++) {
        auto& q = s.st[k];
        q.t++;
        if (q.z == 0 && z == FP::Ruht && wie < .5f) {  // angespült, jedes an seinem Platz
            q.z = 1, q.t = -int(k) * 7, q.dauer = 55;
            const float breit = (SG_LANG - 5) / float(s.st.size());
            q.nach = {-SG_LANG / 2 + 2.5f + breit * (float((k * 3 + size_t(s.wellen)) % s.st.size()) + zufall.f(.2f, .8f)), zufall.f(-SG_QUER / 2 + 2.2f, .8f)};
            q.von = q.o = {q.nach.x, -SG_QUER / 2 - 2.5f};
            melde(EA::SgAnspuelt, sgOrt(q.nach), float(q.art));
        } else if (q.z == 1 || q.z == 4 || q.z == 6) {
            const float u = std::clamp(float(q.t) / float(q.dauer), 0.f, 1.f);
            q.o = q.von + (q.nach - q.von) * (q.z == 1 ? 1 - (1 - u) * (1 - u) : u);
            if (q.t < q.dauer) continue;
            if (q.z == 1)
                q.z = 2, q.t = 0;
            else if (q.z == 6)
                q.z = 0, q.t = 0;
            else if (laenge(q.o - SG_KARREN) < .5f) {
                q.z = 5, q.t = 0, s.hat++, gutschrift(q.wer, 3), teamPunkte += 2;
                melde(EA::SgDrin, sgOrt(SG_KARREN), float(q.wer), El::Kein, {float(q.art), float(int(s.st.size()) - s.hat)});
            } else {
                int wer = -1;
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (i != q.wer && sp[i].aktiv && sp[i].z != SZ::Blase && s.traegt[size_t(i)] < 0 && laenge(sp[i].pos - m - q.o) < 1.7f) wer = i;
                if (wer >= 0) {
                    gutschrift(q.wer, 1), gutschrift(wer, 1);
                    q.z = 3, s.traegt[size_t(wer)] = int(k), s.seit[size_t(wer)] = 0, q.wer = wer;
                    melde(EA::SgFaengt, sp[wer].pos, float(wer), El::Kein, {float(q.art), 0});
                } else
                    q.z = 2, q.t = 0, q.wer = -1, melde(EA::SgLegt, sgOrt(q.o), -1, El::Kein, {float(q.art), 0});
            }
        } else if (q.z == 2 && z == FP::Trifft)
            for (auto& f : plan.watt)
                if (const V2 o = sgOrt(q.o); f.drin(o) && flutFront(f, wie) > o.z) {
                    for (auto& c : s.krabbe)
                        if (c.hat == int(k)) c.hat = -1, c.z = 1, c.t = 0;
                    hinaus(q);
                    break;
                }
    }
    // Krabben: eine holt sich ein Stück, ein Schlag, und sie purzelt davon
    if (spiel.runde > 1 && z == FP::Ruht && --s.kommt <= 0) {
        s.kommt = int(float(KRABBENZEIT[int(stufe)]) * zufall.f(.8f, 1.2f));
        for (int k = 0; k < (spielerzahl() > 2 ? 2 : 1); k++)
            if (auto& c = s.krabbe[size_t(k)]; !c.z) {
                c = SgKrabbe{}, c.z = 1, c.o = {zufall.n() % 2 ? SG_LANG / 2 - 1 : 1 - SG_LANG / 2, -SG_QUER / 2 + 1.5f};
                melde(EA::SgKrabbe, sgOrt(c.o));
                break;
            }
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || p.z != SZ::Angriff || p.t > 12 || s.traegt[size_t(i)] >= 0) continue;
        for (auto& c : s.krabbe)
            if ((c.z == 1 || c.z == 2) && laenge(sgOrt(c.o) - p.pos) < 2.3f) {
                c.blick = norm(sgOrt(c.o) - p.pos), c.hat = -1, c.z = 3, c.t = 0;
                gutschrift(i, 3);
                melde(EA::SgKrabbeWeg, sgOrt(c.o), float(i));
            }
    }
    for (auto& c : s.krabbe) {
        if (!c.z) continue;
        c.t++;
        if (c.z == 3) {
            c.o = c.o + c.blick * (6 * DT * std::max(0.f, 1 - c.t / 40.f));
            if (c.t > 60) c = SgKrabbe{};
            continue;
        }
        V2 hin{c.o.x, -SG_QUER / 2 - 1.5f};
        if (c.z == 1) {
            float nah = 1e9f;
            int was = -1;
            for (size_t k = 0; k < s.st.size(); k++)
                if (s.st[k].z == 2 && s.st[k].o.z < 3 && std::none_of(s.krabbe.begin(), s.krabbe.end(), [&](auto& a) { return a.z == 2 && a.hat == int(k); }))  // keine zwei am selben Stück
                    if (const float d = laenge(s.st[k].o - c.o); d < nah) nah = d, was = int(k);
            if (was >= 0) hin = s.st[size_t(was)].o;
            if (was >= 0 && nah < .7f) {
                c.z = 2, c.t = 0, c.hat = was;
                melde(EA::SgKrabbeHat, sgOrt(c.o));
                continue;
            }
        }
        const V2 d = hin - c.o;
        if (laenge(d) > .1f) c.blick = norm(d);
        c.o = c.o + c.blick * ((c.z == 2 ? 1.25f : 2.6f) * DT);
        if (c.z == 2 && c.hat >= 0) s.st[size_t(c.hat)].o = c.o + c.blick * -.6f;
        if (c.o.z < -SG_QUER / 2 - .8f) {
            if (c.hat >= 0) hinaus(s.st[size_t(c.hat)]);
            c = SgKrabbe{};
        }
    }
    if (s.hat < int(s.st.size())) return true;
    s.versuch = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) gutschrift(i, 6);
    if (letzteRunde(SG_RUNDEN)) {
        s.fertig = 1;
        melde(EA::SgFertig, m);
        return true;
    }
    haltepunkt = spiel.runde++, s.pause = PAUSE;
    return true;
}
// Jeder holt das nächste Stück, das noch keiner holt. Kommt die Welle, springt er, mit Schwerem in der Hand legt er es ab oder läuft weiter
bool Welt::sgComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = strandgut;
    const auto& p = sp[i];
    const size_t n = size_t(i);
    if (!sgLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause) return true;
    const V2 ich = p.pos - feldMitte();
    const bool tippt = (takt + i * 5) % int(24 - 10 * koennen) < 3;
    const uint32_t h = (uint32_t(s.uhr / 50) * 2654435761u + uint32_t(i + 9) * 40503u) >> 16;
    const float eifer = float(h % 100) < 45 + 60 * koennen ? 1.f : .5f;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - ich;
        if (laenge(d) <= reicht) return e.weg = norm(d) * .15f, true;
        e.weg = norm(d) * eifer;
        const V2 a = SG_KARREN - ich, quer{-e.weg.z, e.weg.x};  // um den Karren herum
        if (laenge(SG_KARREN - hin) > 2 && punkt(a, e.weg) > 0 && laenge(a) < 3 && std::fabs(punkt(a, quer)) < 1.9f) e.weg = norm(e.weg + quer * (punkt(a, quer) > 0 ? -1.3f : 1.3f));
        return false;
    };
    auto naechster = [&](V2 o) {
        int b = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (sp[k].aktiv && sp[k].z != SZ::Blase && s.traegt[size_t(k)] < 0 && (b < 0 || laenge(sp[k].pos - sgOrt(o)) < laenge(sp[b].pos - sgOrt(o)))) b = k;
        return b == i;
    };
    if (s.traegt[n] >= 0) {
        const auto& q = s.st[size_t(s.traegt[n])];
        lauf(SG_KARREN, .3f);
        if (!schwer(q.art) && koennen > .5f && laenge(SG_KARREN - ich) < WURF - 1) e.angriff = tippt;
        flutComputer(i, koennen, e);
        return true;
    }
    for (auto& c : s.krabbe)
        if (c.z == 2 && naechster(c.o)) {
            if (lauf(c.o, 1.6f)) e.angriff = tippt;
            return flutComputer(i, koennen, e), true;
        }
    for (int k = 0; k < MAX_SPIELER; k++)  // mit anfassen
        if (k != i && sp[k].aktiv && s.traegt[size_t(k)] >= 0 && schwer(s.st[size_t(s.traegt[size_t(k)])].art) && naechster(sp[k].pos - feldMitte())) return lauf(sp[k].pos - feldMitte(), 1.2f), flutComputer(i, koennen, e), true;
    std::vector<char> weg(s.st.size());
    std::array<bool, 4> hat{};
    for (int runde = 0; runde < MAX_SPIELER; runde++) {
        float nah = 1e9f;
        int wer = -1, was = -1;
        for (int k = 0; k < MAX_SPIELER; k++) {
            if (!sp[k].aktiv || sp[k].z == SZ::Blase || s.traegt[size_t(k)] >= 0 || hat[size_t(k)]) continue;
            for (size_t q = 0; q < s.st.size(); q++)
                if ((s.st[q].z == 2 || s.st[q].z == 1) && !weg[q])
                    if (const float d = laenge(sp[k].pos - sgOrt(s.st[q].z == 1 ? s.st[q].nach : s.st[q].o)); d < nah) nah = d, wer = k, was = int(q);
        }
        if (wer < 0) break;
        if (wer == i) {
            const auto& q = s.st[size_t(was)];
            if (lauf(q.z == 1 ? q.nach : q.o, 1.1f)) e.sprung = tippt;
            return flutComputer(i, koennen, e), true;
        }
        hat[size_t(wer)] = true, weg[size_t(was)] = 1;
    }
    lauf(V2{-3.f + 2 * i, 3.6f}, .6f);  // im Trockenen auf die nächste Welle warten
    flutComputer(i, koennen, e);
    return true;
}
}  // namespace sim
