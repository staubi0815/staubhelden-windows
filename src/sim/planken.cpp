// 5-1 „Plankenhüpfen": Zwischen den Sandbänken liegen große Planken in Reihen. Mit B von einer zur anderen. An der Kante bleibt jeder
// stehen, ins Wasser fällt nur, wer zu kurz springt. Je Strecke eine Regel: Erst liegen sie fest, dann treiben sie, dann kommen Walzen,
// die sich drehen und jeden nach hinten tragen. Ab Schwer werfen die Walzen hinten ab. Eine vierte Strecke gibt es nur im Menü, dort sinken sie. Wer hineinplumpst, treibt in einer Blase zurück, wer es oft tut, den holen die Freunde nach. Weh tut hier nichts.
// Orte: x vom linken Rand des Platzes aus, z von seiner Mitte
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int REIHEN = 4, FERTIG = 170;
constexpr float HALBX = 1.9f, HALBZ = 2.1f, AUS = 1.5f, SEITE = 3.7f;
constexpr float RAND = .35f, HALT = .25f, RUTSCHT = .16f;  // berührt er beim Landen noch die Kante, steht er oben. So weit vor ihr hält er beim Laufen an
constexpr float TREIBT[STUFEN] = {.45f, .75f, 1.1f, 1.45f}, SINKT[STUFEN] = {6.5f, 4.4f, 3.3f, 2.5f}, ROLLT[STUFEN] = {.8f, 1.2f, 1.6f, 2.f};
constexpr int FAENGT = 24, GNADE[STUFEN] = {2, 8, 14, 99}, ZEIT[STUFEN] = {0, 0, 50, 32};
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
        const int r = nr < 4 ? nr : 1 + (nr - 1) % 3;  // was dazukommt, wechselt sich ab
        const float frei = (PL_RUNDE - PL_UFER - REIHEN * 2 * HALBX) / (REIHEN + 1);
        for (int k = 0; k < REIHEN; k++)
            for (int z = -1; z < 2; z += 2) {
                PlPlanke q;
                q.runde = nr, q.reihe = k, q.mitte = float(z) * SEITE + (r == 1 ? 0 : k % 2 ? .8f : -.8f);
                q.rollt = r == 2 && k % 2 ? ROLLT[int(stufe)] : 0;
                q.treibt = r == 1 || (r == 3 && stufe >= Stufe::Schwer), q.sinkt = r == 3;
                q.halb = {HALBX, HALBZ};
                q.o = {float(nr) * PL_RUNDE + PL_UFER + frei + HALBX + float(k) * (2 * HALBX + frei), q.mitte};
                q.muschel = r == 2 ? !q.rollt : (k + (z + 1) / 2 + r) % 2 == 0;  // auf den Walzen bleibt nichts liegen
                s.alle += q.muschel;
                s.p.push_back(q);
            }
    }
    s.letzte.fill(-1), s.steht.fill(true);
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
    s.nass[n] += s.huepft[n] || s.nass[n] >= 99;  // mit der Planke untergegangen ist kein Versuch
    s.huepft[n] = false;
    bool hinueber = drueben && (s.nass[n] >= 99 || (drueben == spielerzahl() - 1 && s.nass[n] > 1));
    const bool weiter = !hinueber && s.nass[n] >= GNADE[int(stufe)];
    s.von[n] = plO(i), s.faellt[n] = 1, s.steht[n] = false;
    s.nachP[n] = !hinueber && stufe < Stufe::Schwer && s.letzte[n] >= 0 && s.p[size_t(s.letzte[n])].runde == teil ? s.letzte[n] : -1;
    if (weiter) {  // die Planke in der nächsten Reihe, die ihm am nächsten treibt. Nach der letzten Reihe kommt das Ufer
        const int l = s.letzte[n], reihe = l >= 0 && s.p[size_t(l)].runde == teil ? s.p[size_t(l)].reihe + 1 : 0;
        float nah = 1e9f;
        for (int r = reihe; r < reihe + 2 && nah > 1e8f; r++)
            for (size_t k = 0; k < s.p.size(); k++)
                if (const auto& q = s.p[k]; q.runde == teil && q.reihe == r && !q.weg)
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
// Wer steht oder läuft, kommt nicht über die Kante. True: Er steht irgendwo
bool Welt::plKante(int i) {
    auto& s = planken;
    const size_t n = size_t(i);
    const V2 o = plO(i);
    V2 a, b;
    if (!s.steht[n]) {  // eben gelandet: worauf?
        s.letzte[n] = plAuf(o, RAND);
        if (s.letzte[n] < 0 && !land(o.x + RAND) && !land(std::max(0.f, o.x - RAND))) return false;
        s.steht[n] = true, s.oben[n] = 0;
    }
    s.oben[n]++;
    if (const int k = s.letzte[n]; k >= 0) {
        const auto& q = s.p[size_t(k)];
        if (q.weg) return false;
        const bool wirft = q.rollt > 0 && stufe >= Stufe::Schwer && s.oben[n] > FAENGT;  // hinten hinunter, aber wer knapp gelandet ist, fängt sich erst
        if (wirft && o.x < q.o.x - q.halb.x - .05f) return false;
        a = q.o - q.halb + V2{wirft ? -1.f : HALT, HALT}, b = q.o + q.halb - V2{HALT, HALT};
    } else {
        const int bank = std::clamp(int(std::lround((o.x - PL_UFER / 2) / PL_RUNDE)), 0, teile());
        const float ab = float(bank) * PL_RUNDE;
        a = {bank ? ab + HALT : -99, -99}, b = {bank < teile() ? ab + PL_UFER - HALT : 999, 99};
    }
    const V2 d = V2{std::clamp(o.x, a.x, b.x), std::clamp(o.z, a.z, b.z)} - o;
    if (const float l = laenge(d); l > 0) sp[i].pos = sp[i].pos + d * std::min(1.f, RUTSCHT / l);
    return true;
}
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
        if (p.z == SZ::Luft || p.y > .05f) {
            s.steht[n] = false;
            continue;
        }
        if (!plKante(i)) {
            plPlatsch(i);
            continue;
        }
        if (const int k = s.letzte[n]; k >= 0) {
            auto& q = s.p[size_t(k)];
            steht[size_t(k)]++;
            p.pos.x -= q.rollt * DT, p.pos.z += q.v * DT;
            if (q.muschel == 1) {
                q.muschel = 2, s.hat++, gutschrift(i, 4), teamPunkte++;
                melde(EA::PlMuschel, p.pos, float(i), El::Kein, {float(s.hat), float(s.alle)});
            }
        }
    }
    for (size_t k = 0; k < s.p.size(); k++) {
        auto& q = s.p[k];
        const float w = TREIBT[st] * ruhig * (1 + .1f * float(std::min(q.runde, 3))), a = float(s.t) * DT * w + q.reihe * 1.9f + q.runde, r = q.reihe % 2 ? 1.f : -1.f;
        if (q.treibt) q.o.z = q.mitte + r * AUS * sinus(a), q.v = r * AUS * w * kosinus(a);
        q.kippt = q.kippt * .93f + (steht[k] ? .07f : 0);
        if (q.weg) {
            if ((q.last -= DT / 1.6f) <= 0) q.weg = false, q.last = 0, melde(EA::PlAuf, plOrt(q.o));
        } else if (!q.sinkt || !steht[k])
            q.last = std::max(0.f, q.last - DT / 1.4f);
        else if ((q.last += DT / SINKT[st] * ruhig * (1 + .25f * (steht[k] - 1))) >= 1)
            q.weg = true, melde(EA::PlSinkt, plOrt(q.o), float(k));
        else if (q.last > .6f && q.last - DT / SINKT[st] <= .6f)
            melde(EA::PlKnarrt, plOrt(q.o), float(k));
    }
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
        s.nass.fill(0), s.uhr = s.versuch = 0;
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
    const int hier = s.steht[size_t(i)] ? s.letzte[size_t(i)] : plAuf(o, RAND);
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
