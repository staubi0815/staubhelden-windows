// 5-1 „Plankenhüpfen": Zwischen den Sandbänken treiben Planken in Reihen hin und her, jede Reihe gegen die nächste. Mit B von einer zur
// anderen. Wer steht, mit dem sinkt sie langsam. Ab der zweiten Strecke springen Fische darüber, in der dritten rollen Fässer unter den
// Füßen weg. Wer hineinplumpst, treibt in einer Blase zurück, wer es oft tut, den holen die Freunde nach. Weh tut hier nichts.
// Orte: x vom linken Rand des Platzes aus, z von seiner Mitte
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int REIHEN[3] = {5, 5, 5}, FERTIG = 170, WARNT = 70, FLIEGT = 40;
constexpr float HALBX[3] = {1.2f, 1.1f, 1.05f}, HALBZ[3] = {1.8f, 1.45f, 1.2f}, AUS = 2.4f, ABSTAND = 5.2f, RAND = .24f;
constexpr float TREIBT[STUFEN] = {.45f, .75f, 1.1f, 1.45f}, SINKT[STUFEN] = {6.5f, 4.4f, 3.3f, 2.5f};
constexpr int GNADE[STUFEN] = {2, 8, 14, 99}, FISCH[STUFEN] = {480, 340, 240, 170}, ZEIT[STUFEN] = {0, 0, 50, 32};
}  // namespace
bool Welt::plLaeuft() const { return spiel.art == SA::Planken && kampf >= 0 && !gewonnen; }
V2 Welt::plOrt(V2 o) const { return V2{plan.kampf[size_t(kampf)].f.a.x, feldMitte().z} + o; }
static bool land(float x) { return x >= 0 && std::fmod(x, PL_RUNDE) < PL_UFER; }
int Welt::plAuf(V2 o, float rand) const {  // auf dieser Planke, -1: keine
    for (size_t k = 0; k < planken.p.size(); k++)
        if (const auto& q = planken.p[k]; !q.weg && std::fabs(o.x - q.o.x) < q.halb.x + rand && std::fabs(o.z - q.o.z) < q.halb.z + rand) return int(k);
    return -1;
}
void Welt::plBauen() {  // schon beim Levelstart, damit man sie von weitem sieht
    planken = Planken{};
    auto& s = planken;
    int teile = 3;
    for (auto& k : plan.kampf)
        if (k.spiel == SA::Planken) teile = k.teile();
    for (int nr = 0; nr < teile; nr++) {
        const int r = nr < 3 ? nr : 1 + nr % 2;  // was dazukommt, wechselt sich ab
        const int n = REIHEN[r];
        const float wasser = PL_RUNDE - PL_UFER, frei = (wasser - n * 2 * HALBX[r]) / (n + 1);
        for (int k = 0; k < n; k++)
            for (int z = -1; z < 2; z++) {
                PlPlanke q;
                q.runde = nr, q.reihe = k, q.mitte = z * ABSTAND;
                q.fass = r == 2 && k % 2;
                q.halb = {q.fass ? .95f : HALBX[r], HALBZ[r]};
                q.o = {float(nr) * PL_RUNDE + PL_UFER + frei + HALBX[r] + k * (2 * HALBX[r] + frei), q.mitte};
                q.muschel = r == 2 ? k % 2 == 0 && (k + z + 5) % 3 == 0 : (k * 2 + z + r + 4) % 4 == 0;  // auf Fässern liegt nichts
                s.alle += q.muschel;
                s.p.push_back(q);
            }
    }
    s.letzte.fill(-1), s.kommt = FISCH[int(stufe)];
}
void Welt::plStarten() {
    plBauen();
    spiel.runde = std::min(haltepunkt, teile() - 1) + 1;
    const float ab = haltepunkt * PL_RUNDE + 2.2f;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && (haltepunkt || sp[i].pos.x > plOrt({PL_UFER, 0}).x)) sp[i].pos = plOrt({ab, -2.4f + i * 1.6f});
}
// In der Blase zurück: zur letzten Planke oder Sandbank. Wer es oft springend versucht hat, den setzt sie eine Reihe weiter vorn ab,
// und warten schon alle anderen drüben, holen sie ihn hinüber
void Welt::plPlatsch(int i) {
    auto& s = planken;
    auto& p = sp[i];
    const size_t n = size_t(i);
    const int teil = std::clamp(int(plO(i).x / PL_RUNDE), spiel.runde - 1, teile() - 1);  // wer vorausläuft, bleibt auf seiner Strecke
    const float ab = float(teil) * PL_RUNDE;
    int drueben = 0;
    for (int k = 0; k < MAX_SPIELER; k++) drueben += k != i && sp[k].aktiv && plO(k).x > ab + PL_RUNDE - .2f;
    s.nass[n] += s.huepft[n] || s.nass[n] >= 99;  // hineingelaufen ist kein Versuch
    s.huepft[n] = false;
    bool hinueber = drueben && (s.nass[n] >= 99 || (drueben == spielerzahl() - 1 && s.nass[n] > 1));
    const bool weiter = !hinueber && s.nass[n] >= GNADE[int(stufe)];
    s.von[n] = plO(i), s.faellt[n] = 1;
    s.nachP[n] = !hinueber && stufe < Stufe::Schwer && s.letzte[n] >= 0 && s.p[size_t(s.letzte[n])].runde == teil ? s.letzte[n] : -1;
    if (weiter) {  // die Planke in der nächsten Reihe, die ihm am nächsten treibt. Nach der letzten Reihe kommt das Ufer
        const int l = s.letzte[n], reihe = l >= 0 && s.p[size_t(l)].runde == teil ? s.p[size_t(l)].reihe + 1 : 0;
        float nah = 1e9f;
        for (int r = reihe; r < reihe + 2 && nah > 1e8f; r++)  // eine Reihe aus lauter Fässern lässt er aus
            for (size_t k = 0; k < s.p.size(); k++)
                if (const auto& q = s.p[k]; q.runde == teil && q.reihe == r && !q.weg && !q.fass)
                    if (const float d = std::fabs(q.o.z - s.von[n].z); d < nah) nah = d, s.nachP[n] = int(k);
        hinueber = nah > 1e8f;
        if (hinueber) s.nachP[n] = -1;
    }
    s.nach[n] = {ab + (hinueber ? PL_RUNDE : 0) + 2.f, -2.4f + i * 1.6f};
    if (hinueber || weiter) s.nass[n] = 0;
    p.z = SZ::Frei, p.y = p.vy = 0, p.luft = p.ladung = 0, p.schlag = p.rennt = false, p.schub = {};
    melde(EA::PlPlatsch, p.pos, float(i), El::Kein, {hinueber || weiter ? 1.f : 0.f, 0});
}
V2 Welt::plO(int i) const { return sp[i].pos - plOrt({}); }
// Wahr: Er treibt gerade in der Blase und tut sonst nichts
bool Welt::plHeld(int i) {
    auto& s = planken;
    auto& p = sp[i];
    const size_t n = size_t(i);
    if (!s.faellt[n]) return false;
    V2 nach = s.nach[n];
    if (s.nachP[n] >= 0) nach = s.p[size_t(s.nachP[n])].o;
    const float w = float(++s.faellt[n]) / PL_HOLT, f = w * w * (3 - 2 * w);
    p.pos = plOrt(s.von[n] + (nach - s.von[n]) * std::min(1.f, f));
    p.z = SZ::Frei, p.y = 0, p.t = 0, p.laeuft = p.rennt = false, p.ladung = 0;
    if (s.faellt[n] < PL_HOLT) return true;
    s.faellt[n] = 0, p.schutz = 40;
    p.z = SZ::Luft, p.y = .7f, p.vy = 0, p.luft = 1, p.kante = 0;
    if (s.nachP[n] >= 0) s.p[size_t(s.nachP[n])].last = 0;
    melde(EA::PlDa, p.pos, float(i));
    return true;
}
void Welt::plFisch() {
    auto& s = planken;
    if (spiel.runde < 2) return;
    if (s.fisch == 0) {
        if (--s.kommt > 0) return;
        std::vector<int> wo;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && !s.faellt[size_t(i)])
                if (const int k = plAuf(plO(i)); k >= 0) wo.push_back(k);
        s.kommt = 30;
        if (wo.empty()) return;
        s.fischP = wo[zufall.n() % wo.size()], s.fisch = 1, s.seite = zufall.n() % 2 ? 1 : -1;
        s.kommt = int(FISCH[int(stufe)] * zufall.f(.8f, 1.25f)) * 6 / (5 + spielerzahl());
        melde(EA::PlBlubbert, plOrt(s.p[size_t(s.fischP)].o), float(s.fischP));
        return;
    }
    auto& q = s.p[size_t(s.fischP)];
    if (++s.fisch == WARNT) melde(EA::PlFisch, plOrt(q.o), float(s.seite));
    if (s.fisch == WARNT + FLIEGT / 2)
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[i];
            const V2 o = plO(i);
            if (!p.aktiv || s.faellt[size_t(i)] || p.y > .45f || p.schutz > 0 || std::fabs(o.x - q.o.x) > q.halb.x + .2f || std::fabs(o.z - q.o.z) > .95f) continue;
            p.schub = {0, (o.z > q.o.z ? 1.f : -1.f) * (stufe < Stufe::Schwer ? 6.f : 11.f)}, p.schutz = 30;
            melde(EA::PlFischTrifft, p.pos, float(i));
        }
    if (s.fisch > WARNT + FLIEGT) s.fisch = 0;
}
float Welt::plFischWeg() const { return planken.fisch < WARNT ? -1 : float(planken.fisch - WARNT) / FLIEGT; }
bool Welt::plSpiel() {
    auto& s = planken;
    const int st = int(stufe);
    if (s.fertig) return ++s.fertig < FERTIG;
    s.t++, s.uhr++;
    const float ruhig = 1 - .08f * float(std::min(s.versuch, 4)) - (helfer ? .1f : 0);
    std::vector<int> steht(s.p.size());
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        const size_t n = size_t(i);
        if (!p.aktiv || p.z == SZ::Blase || s.faellt[n]) continue;
        s.huepft[n] |= p.z == SZ::Luft && p.vy > 0;
        s.still[n] = p.laeuft || p.z == SZ::Luft ? 0 : s.still[n] + 1;
        if (p.z == SZ::Luft || p.y > .05f || p.z == SZ::Rolle) continue;
        const V2 o = plO(i);
        if (const int k = plAuf(o, RAND); k >= 0) {
            auto& q = s.p[size_t(k)];
            steht[size_t(k)]++, s.letzte[n] = k;
            p.pos.z += (q.v + (q.fass ? 1.15f * (q.reihe % 4 == 1 ? 1.f : -1.f) : 0)) * DT;
            if (q.muschel == 1) {
                q.muschel = 2, s.hat++, gutschrift(i, 4), teamPunkte++;
                melde(EA::PlMuschel, p.pos, float(i), El::Kein, {float(s.hat), float(s.alle)});
            }
        } else if (land(o.x))
            s.letzte[n] = -1;
        else
            plPlatsch(i);
    }
    for (size_t k = 0; k < s.p.size(); k++) {
        auto& q = s.p[k];
        const float w = TREIBT[st] * ruhig * (1 + .1f * float(std::min(q.runde, 3))), a = float(s.t) * DT * w + q.reihe * 1.9f + q.runde, r = q.reihe % 2 ? 1.f : -1.f;
        q.o.z = q.mitte + r * AUS * sinus(a), q.v = r * AUS * w * kosinus(a);
        q.kippt = q.kippt * .93f + (steht[k] ? .07f : 0);
        if (q.weg) {
            if ((q.last -= DT / 1.6f) <= 0) q.weg = false, q.last = 0, melde(EA::PlAuf, plOrt(q.o));
        } else if (q.fass || !steht[k])
            q.last = std::max(0.f, q.last - DT / 1.4f);
        else if ((q.last += DT / SINKT[st] * ruhig * (1 + .25f * (steht[k] - 1))) >= 1)
            q.weg = true, melde(EA::PlSinkt, plOrt(q.o), float(k));
        else if (q.last > .6f && q.last - DT / SINKT[st] <= .6f)
            melde(EA::PlKnarrt, plOrt(q.o), float(k));
    }
    plFisch();
    const float ziel = float(spiel.runde) * PL_RUNDE;
    int da = 0, fehlt = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv)  // wer schon auf der nächsten Strecke ist, war längst da, auch wenn er dort gerade ins Wasser plumpst
            plO(i).x > ziel + PL_UFER || (plO(i).x > ziel - .1f && !s.faellt[size_t(i)] && sp[i].y < .05f) ? da++ : fehlt++;
    if (da && fehlt && da + fehlt > 1)  // wer sich gar nicht rührt, hält die anderen nicht auf
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && !s.faellt[size_t(i)] && plO(i).x < ziel - .1f && s.still[size_t(i)] > 9 * TAKT) s.nass[size_t(i)] = 99, plPlatsch(i);
    if (!fehlt) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, 6);
        teamPunkte += 2 * anteil(Art::Knochling);
        s.nass.fill(0), s.uhr = s.versuch = 0, s.fisch = 0;
        if (spiel.runde == teile()) {
            s.fertig = 1;
            melde(EA::PlFertig, feldMitte(), float(s.hat));
            return true;
        }
        haltepunkt = spiel.runde++;
        melde(EA::PlRunde, plOrt({ziel + 2, 0}), float(spiel.runde));
        return true;
    }
    if (const int z = ZEIT[st] * TAKT * (5 + std::min(s.versuch, 5) + (helfer ? 2 : 0)) / 5; z > 0) {
        if (s.uhr == z - 12 * TAKT) melde(EA::PlKnapp, feldMitte());
        if (s.uhr >= z) {  // die Flut spült alle auf die Sandbank zurück
            s.uhr = 0, s.versuch += mitgemacht();
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) plPlatsch(i), s.nass[size_t(i)] = 0, s.nachP[size_t(i)] = -1, s.nach[size_t(i)].x = ziel - PL_RUNDE + 2;
            melde(EA::PlNochmal, feldMitte(), float(s.versuch));
        }
    }
    return true;
}
// Sucht in der nächsten Reihe die Planke, die bei der Landung am besten liegt, geht ihr auf der eigenen entgegen und springt
bool Welt::plComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = planken;
    const auto& p = sp[i];
    if (!plLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.faellt[size_t(i)]) return true;
    const V2 o = plO(i);
    const float ziel = float(spiel.runde) * PL_RUNDE;
    const uint32_t h = (uint32_t(s.t / 50) * 2654435761u + uint32_t(i + 3) * 40503u) >> 16;
    const bool wach = float(h % 100) < 45 + 60 * koennen;
    if (o.x > ziel && p.y < .1f) {  // da! Platz machen für die anderen
        const V2 d = V2{ziel + 2.6f, -2.4f + i * 1.6f} - o;
        if (laenge(d) > .5f) e.weg = norm(d) * .8f;
        return true;
    }
    const int hier = plAuf(o, RAND);
    const float vorn = hier >= 0 ? s.p[size_t(hier)].o.x + s.p[size_t(hier)].halb.x : std::floor(o.x / PL_RUNDE) * PL_RUNDE + PL_UFER;
    auto dann = [&](const PlPlanke& q, float sek) { return q.o.z + q.v * sek; };
    int best = -1;
    float gut = 1e9f, naechste = 1e9f;
    for (auto& q : s.p)
        if (q.o.x > o.x + (p.z == SZ::Luft ? -.2f : hier >= 0 ? 1.f : .2f)) naechste = std::min(naechste, q.o.x);
    for (size_t k = 0; k < s.p.size(); k++)
        if (const auto& q = s.p[k]; std::fabs(q.o.x - naechste) < .1f && !q.weg && q.last < .7f)
            if (const float a = std::fabs(dann(q, .45f) - o.z) + 2 * q.last; a < gut && std::fabs(dann(q, .45f)) < 7) gut = a, best = int(k);
    const bool ufer = naechste > ziel;  // die letzte Reihe liegt hinter ihm: hinüber auf den Sand
    if (p.z == SZ::Luft) {
        const V2 hin = ufer ? V2{ziel + 1.2f, o.z} : best >= 0 ? V2{s.p[size_t(best)].o.x, dann(s.p[size_t(best)], .15f)} : o;
        const V2 d = hin - o;
        if (laenge(d) > .15f) e.weg = norm(d) * std::min(1.f, laenge(d) * 1.6f);
        e.hoch = p.vy > 0;
        return true;
    }
    if (p.z != SZ::Frei) return true;
    const float knapp = hier >= 0 ? s.p[size_t(hier)].last : 0;
    const float passt = best >= 0 ? s.p[size_t(best)].halb.z + .5f + knapp : 0;
    if (!wach && knapp < .5f) return true;
    if (ufer || (best >= 0 && gut < passt)) {
        const V2 hin = ufer ? V2{ziel + 1, o.z} : V2{s.p[size_t(best)].o.x, dann(s.p[size_t(best)], .45f)};
        e.weg = norm(hin - o);
        if (vorn - o.x < .42f) e.hoch = s.t % 2;
        return true;
    }
    // noch nicht: auf der eigenen Planke oder am Ufer der nächsten entgegen
    float z = best >= 0 ? dann(s.p[size_t(best)], .45f) : o.z;
    if (hier >= 0) {
        const auto& q = s.p[size_t(hier)];
        z = std::clamp(z, q.o.z - q.halb.z + .45f, q.o.z + q.halb.z - .45f);
        if (knapp > .85f) e.hoch = s.t % 2;
    }
    const V2 d = V2{vorn - .5f, z} - o;
    if (laenge(d) > .2f) e.weg = norm(d) * std::min(1.f, laenge(d) * 1.5f);
    return true;
}
}  // namespace sim
