// 9-4 „Pst!": Ochs am Berg auf dem Bauch von Opa Granit. Schnarcht er, laufen alle. Ist er still, stehen alle. Jeder trägt eine Kuschelsache zu seiner Hand.
// Vorher wird das Schnarchen leiser, dann weiß man: gleich. Auf dem Moos rutscht man nach, wer rennt, weiter. Erwischt? Er pustet nur diesen einen bis zum letzten Mooskissen zurück.
// Zuletzt tragen alle zusammen den Riesenteddy. x von der Platzmitte aus
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float GEHT = 4.4f, RENNT = 6.6f, TEDDY = 3.4f, REGT_SICH = .45f, BREMST = .87f, BREMST_RENNT = .905f;
constexpr int GLEICH[STUFEN] = {74, 62, 54, 48}, GNADE[STUFEN] = {34, 27, 22, 18};
constexpr int CHRR_AB[STUFEN] = {170, 145, 120, 100}, CHRR_BIS[STUFEN] = {260, 235, 210, 190}, STILL_AB[STUFEN] = {70, 70, 74, 78}, STILL_BIS[STUFEN] = {100, 112, 124, 136};
constexpr int JE_HELD[STUFEN] = {1, 2, 2, 3}, PUSTET = 44, HEIM = WEG_DAUER - WEG_SINKT, RUHT = 10 * TAKT;
}  // namespace
bool Welt::psLaeuft() const { return spiel.art == SA::Pst && kampf >= 0 && !gewonnen; }
int Welt::psSoll() const {
    int m = 0;
    for (int i = 0; i < MAX_SPIELER; i++) m += sp[size_t(i)].aktiv && !pst.faul[size_t(i)];
    return std::max(1, m) * (JE_HELD[int(stufe)] + (spiel.runde > 2)) + (spielerzahl() < 2);
}
float Welt::psKissen(float x) const {  // das letzte Mooskissen hinter diesem Ort
    float b = PS_START;
    for (float k : PS_KISSEN)
        if (k <= x + .2f) b = k;
    return b;
}
V2 Welt::psTeddy() const { return feldMitte() + V2{pst.teddy, 0}; }
void Welt::psStarten() {
    pst = Pst{};
    hopser.fliegt.fill(0);
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) sp[size_t(i)].pos = feldMitte() + V2{PS_START - .6f, (float(nr++) - float(spielerzahl() - 1) / 2) * 2.4f - .5f}, sp[size_t(i)].blick = {1, 0};
    spiel.runde = std::min(haltepunkt, 2) + 1;
    psRunde();
}
void Welt::psRunde() {
    auto& s = pst;
    s.da = s.geholt = 0, s.z = PS_SCHNARCHT, s.zt = 0, s.dauer = 200;
    for (int i = 0; i < MAX_SPIELER; i++) {
        s.traegt[size_t(i)] = -1, s.v[size_t(i)] = {}, s.ruht[size_t(i)] = 0, s.faul[size_t(i)] = false;
        if (sp[size_t(i)].aktiv) s.traegt[size_t(i)] = s.geholt++;
    }
    melde(EA::PsRunde, feldMitte(), float(spiel.runde), El::Kein, {float(psSoll()), 0});
}
void Welt::psErwischt(int i, float x) {  // i < 0: alle zusammen mit dem Teddy
    auto& s = pst;
    s.erwischt++;
    melde(EA::PsErwischt, feldMitte() + V2{x, i < 0 ? 0.f : sp[size_t(i)].pos.z - feldMitte().z}, float(i), El::Kein, {psKissen(x), 0});
    if (i < 0) {
        s.teddyVon = x, s.teddyNach = psKissen(x), s.teddyT = PUSTET, s.teddyV = 0;
        return;
    }
    s.von[size_t(i)] = x, s.nach[size_t(i)] = psKissen(x), s.weg[size_t(i)] = PUSTET, s.v[size_t(i)] = {};
}
bool Welt::psSpiel() {
    auto& s = pst;
    s.t++;
    if (s.fertig) return ++s.fertig < PS_FERTIG;
    const int st = int(stufe);
    const V2 m = feldMitte();
    if (++s.zt >= s.dauer) {
        s.zt = 0;
        if (s.z == PS_SCHNARCHT) s.z = PS_GLEICH, s.dauer = GLEICH[st], melde(EA::PsGleich, m);
        else if (s.z == PS_GLEICH) s.z = PS_STILL, s.dauer = GNADE[st] + int(zufall.f(float(STILL_AB[st]), float(STILL_BIS[st]))), melde(EA::PsStill, m);
        else s.z = PS_SCHNARCHT, s.dauer = int(zufall.f(float(CHRR_AB[st]), float(CHRR_BIS[st]))), melde(EA::PsSchnarcht, m);
    }
    const bool schaut = s.z == PS_STILL && s.zt > GNADE[st];
    if (s.grosse) {
        if (s.teddyT > 0) {
            const float u = 1 - float(--s.teddyT) / PUSTET;
            s.teddy = s.teddyVon + (s.teddyNach - s.teddyVon) * u * (2 - u);
            return true;
        }
        float zieht = 0;
        int n = 0;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) zieht += s.will[size_t(i)], n++;
        const float soll = n ? zieht / float(n) * TEDDY : 0;
        s.teddyV = std::fabs(soll) > .1f ? s.teddyV + std::clamp(soll - s.teddyV, -.16f, .16f) : s.teddyV * BREMST;
        s.teddy = std::max(PS_START, s.teddy + s.teddyV * DT);
        if (schaut && std::fabs(s.teddyV) > REGT_SICH) return psErwischt(-1, s.teddy), true;
        if (s.teddy < PS_ZIEL) return true;
        s.teddy = PS_ZIEL, s.fertig = 1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) gutschrift(i, 8);
        return melde(EA::PsFertig, m + V2{PS_ZIEL, 0}, 0), true;
    }
    int rest = psSoll() - s.da;  // so viele Sachen trägt gerade keiner
    for (int t : s.traegt) rest -= t >= 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        const size_t n = size_t(i);
        if (!p.aktiv) continue;
        const float x = p.pos.x - m.x;
        if (s.weg[n] > 0) continue;
        if (schaut && laenge(s.v[n]) > REGT_SICH) {
            psErwischt(i, x);
            continue;
        }
        s.ruht[n] = laenge(s.v[n]) > .3f ? 0 : s.ruht[n] + 1;
        // Hat den Controller weggelegt: Ein anderer nimmt seine Sache
        if (s.traegt[n] >= 0 && s.ruht[n] > RUHT && spielerzahl() > 1) {
            const int soll = psSoll();
            s.traegt[n] = -1, s.faul[n] = true, rest += 1 + psSoll() - soll;
        }
        if (s.traegt[n] < 0) {
            if (rest <= 0) continue;
            if (x > PS_ZIEL - 2) s.von[n] = x, s.nach[n] = PS_START, s.weg[n] = HEIM, s.heim[n] = true, s.v[n] = {}, s.ruht[n] = 0;  // sein Finger schnippt ihn sanft zurück zum Nächsten
            else if (s.ruht[n] < 30) s.traegt[n] = s.geholt++, rest--;
            continue;
        }
        if (x < PS_ZIEL) continue;
        s.da++, gutschrift(i, 3);
        melde(EA::PsBringt, p.pos, float(i), El::Kein, {float(s.da), float(s.traegt[n])});
        s.traegt[n] = -1;
    }
    if (s.da < psSoll()) return true;
    for (auto& p : sp)
        if (p.aktiv) p.leben = std::min(p.maxLeben, p.leben + 2);
    if (spiel.runde >= 3 && letzteRunde(3)) {
        s.grosse = true, s.weg.fill(0), s.heim.fill(false), s.teddy = PS_START, s.z = PS_SCHNARCHT, s.zt = 0, s.dauer = 210;
        return melde(EA::PsTeddy, m), true;
    }
    haltepunkt = std::min(2, spiel.runde), spiel.runde++;
    psRunde();
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) s.von[size_t(i)] = sp[size_t(i)].pos.x - m.x, s.nach[size_t(i)] = PS_START, s.weg[size_t(i)] = HEIM, s.heim[size_t(i)] = true;
    return true;
}
bool Welt::psHeld(int i, const Eingabe& e) {
    auto& p = sp[size_t(i)];
    auto& s = pst;
    const size_t n = size_t(i);
    const V2 m = feldMitte();
    p.z = SZ::Frei, p.t = 0, p.schub = p.gleit = {}, p.vy = p.y = 0, p.laeuft = p.rennt = p.voll = p.halten = false, p.ladung = 0, p.schutz = 2, p.luft = 0, p.anvisiert = -1;
    s.will[n] = 0;
    if (s.grosse) {
        int nr = 0;
        for (int k = 0; k < i; k++) nr += sp[size_t(k)].aktiv;
        static constexpr std::array<V2, 4> UM{V2{-1.1f, -1.2f}, V2{-1.1f, 1.3f}, V2{1.1f, -1.2f}, V2{1.1f, 1.3f}};
        const V2 d = psTeddy() + UM[size_t(nr % 4)] - p.pos;
        const float l = laenge(d);
        p.pos = p.pos + d * std::min(l > 1 ? .09f : .3f, .5f / std::max(.5f, l)), p.blick = {1, 0};  // von der Hand hüpft er zurück an seinen Platz
        p.y = std::clamp((l - 1) * .3f, 0.f, 1.2f);
        if (!s.fertig && wellenPause <= 0) s.will[n] = std::clamp(e.weg.x, -.4f, 1.f);
        p.laeuft = std::fabs(s.teddyV) > .3f && !s.teddyT;
        return true;
    }
    if (s.weg[n] > 0) {
        const float ganz = s.heim[n] ? HEIM : PUSTET, u = 1 - float(--s.weg[n]) / ganz;
        p.pos.x = m.x + s.von[n] + (s.nach[n] - s.von[n]) * u * (2 - u);
        p.y = 0;
        if (s.heim[n]) {  // jeder landet auf seiner Bahn, sonst stehen sie aufeinander
            int nr = 0;
            for (int k = 0; k < i; k++) nr += sp[size_t(k)].aktiv;
            p.pos.z += (m.z + (float(nr) - float(spielerzahl() - 1) / 2) * 2.4f - .5f - p.pos.z) * .12f;
        }
        p.blick = {1, 0};
        s.ruht[n] = 0;
        if (!s.weg[n]) {
            if (s.heim[n]) p.schutz = WEG_BLINKT, melde(EA::WiederDa, p.pos, float(i));
            s.heim[n] = false;
        }
        return true;
    }
    const float l = std::min(1.f, laenge(e.weg));
    const bool rennt = e.renn || (e.sprung && !e.hilf);  // am kleinen Controller rennt man mit Y
    auto& v = s.v[n];
    if (l > .2f && !s.fertig && wellenPause <= 0) {
        const V2 soll = norm(e.weg) * (l * (rennt ? RENNT : GEHT)), d = soll - v;
        v = v + d * std::min(1.f, .3f / std::max(.3f, laenge(d)));
        s.rutscht[n] = rennt, p.blick = norm(e.weg), p.laeuft = true, p.rennt = rennt;
    } else {
        v = v * (s.rutscht[n] ? BREMST_RENNT : BREMST);
        if (laenge(v) < .1f) v = {};
    }
    p.pos = p.pos + v * DT;
    p.pos.x = std::clamp(p.pos.x, m.x + PS_START - 1.6f, m.x + PS_ZIEL + 1);
    p.pos.z = std::clamp(p.pos.z, m.z - PS_QUER / 2 + 2.6f, m.z + PS_QUER / 2 - 1.2f);
    return true;
}
bool Welt::psComputer(int i, float koennen, Eingabe& e) const {
    if (!psLaeuft()) return false;
    const auto& s = pst;
    const size_t n = size_t(i);
    e = Eingabe{};
    if (s.fertig || s.weg[n] > 0 || wellenPause > 0) return true;
    // Er bleibt stehen, sobald es leiser wird. Wer weniger kann, merkt es später, und ab und zu verpennt er es
    const uint32_t h = (uint32_t((s.t - s.zt) * 131 + i * 977) * 2654435761u) >> 16;
    const bool rennt = koennen > .55f && s.z == PS_SCHNARCHT && s.dauer - s.zt > 50;
    const int merkt = int(8 + float(h % 30) * (1.5f - koennen)) + (int(h / 31 % 100) < int(22 * (1.15f - koennen)) ? 60 : 0);
    const bool los = s.z == PS_SCHNARCHT ? s.zt > 6 + int(h % 14) : s.z == PS_GLEICH ? s.zt < merkt : s.zt + GLEICH[int(stufe)] < merkt;
    if (!los) return true;
    if (s.grosse) {  // so schnell wie der Mensch: Zieht der noch nicht, wartet er
        bool mensch = false, will = false;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (sp[size_t(k)].aktiv && !sp[size_t(k)].computer) mensch = true, will |= s.will[size_t(k)] > .2f;
        if (!mensch || will || s.z == PS_SCHNARCHT) e.weg = {1, 0};
        return true;
    }
    const V2 hin{feldMitte().x + PS_ZIEL + 1, feldMitte().z + (float(i) - 1.5f) * 2.4f - .5f};
    if (s.traegt[n] < 0 && sp[n].pos.x - feldMitte().x > PS_ZIEL - .5f) return true;
    e.weg = norm(hin - sp[n].pos), e.renn = rennt;
    return true;
}
}  // namespace sim
