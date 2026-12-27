// Knallfass und Funkenfass für Bosse: rollen vom Rand herein, bleiben liegen und lassen sich aufheben und werfen (tragen.cpp). Das Knallfass zündet, sobald es jemand
// hochhebt: Wer zu lange wartet, dem knallt es in der Hand. Das Funkenfass ist immer sicher. Wen es treffen soll, sagt der Boss: fassTakt(Ziel, Umkreis)
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int LUNTE[STUFEN] = {9 * TAKT, 7 * TAKT, 6 * TAKT, 5 * TAKT}, WARTET = 11 * TAKT, ZISCHT = 110;
constexpr float ROLLT = 6.5f, KNALLT = 2.1f;
}  // namespace
bool Welt::fassDing(int ding, const Knallfass** wo) const {
    for (auto& f : faesser)
        if (f.z && f.ding == ding) {
            if (wo) *wo = &f;
            return true;
        }
    return false;
}
int Welt::fassTraegt(bool funke) const {
    for (int i = 0; i < MAX_SPIELER; i++)
        for (auto& f : faesser)
            if (sp[size_t(i)].aktiv && f.z == FZ_HAND && f.funke == funke && sp[size_t(i)].last == f.ding) return i;
    return -1;
}
int Welt::fassZahl(bool funke) const {
    return int(std::count_if(faesser.begin(), faesser.end(), [&](auto& f) { return f.z && f.funke == funke; }));
}
void Welt::fassFort(Knallfass& f) {
    if (f.ding >= 0) {
        dinge[size_t(f.ding)].fertig = true, dinge[size_t(f.ding)].t = 0;
        for (auto& p : sp)
            if (p.last == f.ding) p.last = -1, p.lastT = 0;
        for (auto& l : lf)
            if (l.lebt && l.ding == f.ding) l.lebt = false;
        if (f.z == FZ_BRENNT)
            for (auto& q : gf)
                if (q.lebt && q.zeigt && q.von < 0 && laenge(q.pos - dinge[size_t(f.ding)].pos) < .1f) q.lebt = false;
    }
    f = Knallfass{};
}
void Welt::fassWeg() {
    for (auto& f : faesser) {
        if (f.z && !dinge.empty()) melde(EA::FassFort, dinge[size_t(f.ding)].pos);
        fassFort(f);
    }
}
void Welt::fassRein(V2 von, V2 nach, bool funke) {
    auto f = std::find_if(faesser.begin(), faesser.end(), [](auto& q) { return !q.z; });
    if (f == faesser.end()) return;
    int n = -1;
    for (size_t q = 0; q < dinge.size() && n < 0; q++)  // ein altes von vorhin
        if (dinge[q].art == DA::Bruch && dinge[q].nr >= int(BR::Knallfass) && dinge[q].fertig && !fassDing(int(q))) n = int(q);
    if (n < 0) n = int(dinge.size()), dinge.push_back({});
    auto& d = dinge[size_t(n)];
    d = Ding{};
    d.art = DA::Bruch, d.nr = int(funke ? BR::Funkenfass : BR::Knallfass), d.fund = Fund::Nichts, d.pos = von, d.fertig = true;
    *f = Knallfass{};
    f->ding = n, f->z = FZ_ROLLT, f->funke = funke, f->von = von, f->nach = nach;
    melde(EA::FassRollt, von, float(funke));
}
// Ein freier Platz in der Nähe von ziel: nicht zu dicht an ihm, an Felsen und an anderen Fässern
bool Welt::fassPlatz(V2 ziel, V2& o) {
    const V2 m = feldMitte(), h = feldHalb();
    for (int n = 0; n < 14; n++) {
        const float x = zufall.f(-.8f, .8f), z = zufall.f(-.7f, .75f);
        o = m + V2{x * h.x, z * h.z};
        const float weit = laenge(o - ziel);
        bool frei = weit > 4.2f && weit < 11 && begehbar(o, .8f);
        for (auto& f : faesser) frei &= !f.z || laenge((f.z == FZ_ROLLT ? f.nach : dinge[size_t(f.ding)].pos) - o) > 3;
        if (boss.art == BA::Drache)
            for (auto& f : drache.fels) frei &= !f.z || laenge(f.o - o) > 2;
        if (frei) return true;
    }
    return false;
}
void Welt::fassKnall(Knallfass& f, V2 o, int wer, bool weh) {
    const bool funke = f.funke;
    fassFort(f);
    melde(EA::FassKnall, o, float(funke));
    for (int g = 0; g < MAX_GEGNER; g++) {  // wer daneben steht, fliegt um
        if (!ge[size_t(g)].lebt || int(ge[size_t(g)].art) >= ARTEN || ge[size_t(g)].z == GZ::Entsteht || laenge(ge[size_t(g)].pos - o) > KNALLT) continue;
        schadeGegner(g, funke ? 4 : 8, ge[size_t(g)].pos - o, 8, wer, Ha::Knall);
        if (ge[size_t(g)].lebt) betaeube(g, funke ? 110 : 60);
    }
    if (weh)
        for (int i = 0; i < MAX_SPIELER; i++)
            if (auto& p = sp[size_t(i)]; p.aktiv && p.z != SZ::Blase && laenge(p.pos - o) < KNALLT - .4f) {
                schadeSpieler(i, 1, o, -1);
                p.schub = p.schub + (laenge(p.pos - o) > .1f ? norm(p.pos - o) : p.blick * -1.f) * 7.f;
            }
}
// Einmal je Takt. da: Eines hat das Ziel getroffen, geworfen von wer
FassTreffer Welt::fassTakt(V2 ziel, float r) {
    FassTreffer t;
    for (auto& f : faesser) {
        if (!f.z) continue;
        auto& d = dinge[size_t(f.ding)];
        f.t++;
        if (f.z == FZ_ROLLT) {
            const float weit = laenge(f.nach - f.von), u = std::min(1.f, float(f.t) * ROLLT * DT / std::max(.1f, weit));
            d.pos = f.von + (f.nach - f.von) * u, d.fertig = true, d.t = 0;
            if (u >= 1) f.z = FZ_LIEGT, f.t = 0, d.fertig = false, melde(EA::FassDa, d.pos, float(f.funke));
            continue;
        }
        const auto l = std::find_if(lf.begin(), lf.end(), [&](auto& q) { return q.lebt && q.ding == f.ding; });
        if (l != lf.end()) {  // fliegt
            const V2 o = l->wo();
            if (l->t >= 3 && laenge(o - ziel) < r) {
                t = {true, l->wer, f.funke, o};
                fassKnall(f, o, l->wer, false);
            } else if (l->t >= l->dauer - 1)
                fassKnall(f, l->nach, l->wer, false);
            continue;
        }
        int wer = -1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv && sp[size_t(i)].last == f.ding) wer = i;
        if (wer >= 0) {
            if (f.z != FZ_HAND) {
                f.z = FZ_HAND, f.t = 0;
                if (!f.funke) f.brennt = LUNTE[int(stufe)], melde(EA::FassZuendet, sp[size_t(wer)].pos, float(wer));
            }
            d.pos = sp[size_t(wer)].pos;
        } else if (f.z == FZ_HAND) {
            if (d.fertig) {  // vor Schreck fallen gelassen
                f = Knallfass{};
                continue;
            }
            f.z = f.funke ? FZ_LIEGT : FZ_BRENNT, f.t = 0;  // abgestellt. Brennt die Lunte schon, dann nichts wie weg
            if (!f.funke) f.brennt = std::max(f.brennt, ZISCHT);
        } else if (f.z == FZ_LIEGT && !f.funke && f.t > WARTET)
            f.z = FZ_BRENNT, f.t = 0, f.brennt = ZISCHT;
        if (f.z == FZ_BRENNT && !d.fertig) {
            d.fertig = true;
            if (f.brennt > ZISCHT) f.brennt = ZISCHT;
            if (auto* q = gefahr(GF::Kreis, d.pos, d.pos, KNALLT - .4f, 0, f.brennt + 1, 1, 0, -1)) q->zeigt = true;  // weh tut der Knall
            melde(EA::FassZuendet, d.pos, -1);
        }
        if (!f.brennt) continue;
        const int je = std::clamp(f.brennt / 5, 4, 26);  // tickt immer schneller, wie es blinkt
        if (f.brennt % je == 0) melde(EA::FassTickt, d.pos, float(wer), El::Kein, {float(f.brennt), 0});
        if (--f.brennt == 0) fassKnall(f, d.pos, -1, true);
    }
    return t;
}
// Computerfreund: holt ein Fass, trägt es bis kurz vor das Ziel und wirft, sobald es darf
bool Welt::fassComputer(int i, float k, V2 ziel, bool darf, bool funke, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (p.z == SZ::Blase || p.kraft != Kr::Keine) return false;
    const Knallfass* meins = nullptr;
    const uint32_t h = uint32_t(takt / 40) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const float wurf = float((h >> 7) % 1000) / 1000;
    if (p.last >= 0) {
        if (!fassDing(p.last, &meins)) return false;
        const V2 d = ziel - p.pos;
        const float l = laenge(d);
        e = Eingabe{};
        if (!darf) {  // wartet in der Nähe
            if (l > 5.2f) e.weg = norm(d);
            else if (l < 3.6f) e.weg = norm(d) * -1.f;
        } else if (l > 3.3f)
            e.weg = norm(d), e.eilig = true;
        else
            e.weg = norm(d) * .25f, e.ziel = norm(d), e.angriff = wurf < .4f + .6f * k && takt % 12 < 4;
        return true;
    }
    if (zielLaesst(i) || wurf > .35f + .7f * k) return false;
    const Knallfass* hin = nullptr;
    V2 z;
    for (auto& f : faesser) {
        if (f.z != FZ_LIEGT || f.funke != funke) continue;
        const V2 q = dinge[size_t(f.ding)].pos - p.pos;
        bool naeher = false;
        for (int s = 0; s < MAX_SPIELER; s++) {  // jedes Fass bekommt, wer am nächsten steht und die Hände frei hat
            const auto& o = sp[size_t(s)];
            if (s != i && o.aktiv && o.computer && o.z != SZ::Blase && o.last < 0) naeher |= laenge(o.pos - dinge[size_t(f.ding)].pos) + (s < i ? 0.f : .01f) < laenge(q);
        }
        if (!naeher && (!hin || laenge(q) < laenge(z))) hin = &f, z = q;
    }
    if (!hin) return false;
    e = Eingabe{};
    if (laenge(z) > 1.1f) e.weg = norm(z), e.eilig = true;
    else e.weg = norm(z) * .25f, e.hilf = takt % 8 < 4;
    return true;
}
}  // namespace sim
