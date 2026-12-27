// 6-1 „Lauf!": Von links wälzt sich die Lava heran, alle rennen nach rechts. Spalten überspringen (B), über die breiten hilft ein
// Dampfschlot, Geröll weghauen (A), Grubenmäuse antippen, dann laufen sie mit. Wen die Lava erwischt oder wer in eine Spalte tritt, der hüpft
// mit heißem Po im Bogen nach vorn. Niemand bleibt zurück, weh tut es nicht. Zu oft: dieselbe Strecke noch einmal, etwas ruhiger.
// Orte: x vom linken Rand des Platzes, z von seiner Mitte
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float TEMPO[STUFEN] = {2.3f, 3.4f, 4, 4.6f}, WEIT = 13;
constexpr int DARF[STUFEN] = {12, 5, 3, 1}, HAELT[STUFEN] = {2, 3, 4, 5}, BROCKEN_ALLE[STUFEN] = {150, 105, 75, 50};
constexpr int WARTE = 130, PAUSE = 130, FLIEGEN = FU_FLIEGT;
constexpr const char* PLAN[FU_RUNDEN] = {"SGSBG", "GSBSG", "SBGBS"};
const char* plan3(int r) { return PLAN[r % FU_RUNDEN]; }  // wird es länger, wechseln sie sich ab
int teileVon(const Flaeche& f) { return FU_RUNDEN + int(std::lround((f.b.x - f.a.x - FU_LANG) / FU_RUNDE)); }
float strecke(int r) { return FU_AB + float(r) * FU_RUNDE; }
}  // namespace
std::vector<Flaeche> fuSpalten(const Flaeche& feld) {
    std::vector<Flaeche> L;
    for (int r = 0; r < teileVon(feld); r++) {
        float x = feld.a.x + strecke(r) + 2.5f;
        for (const char* c = plan3(r); *c; c++) {
            const float breit = *c == 'G' ? 1.5f : *c == 'B' ? FU_BREIT : FU_SPALT;
            x += *c == 'B' ? 7.2f : 4.5f;
            if (*c != 'G') L.push_back({{x, feld.a.z}, {x + breit, feld.b.z}});
            x += breit;
        }
    }
    return L;
}
bool Welt::fuLaeuft() const { return spiel.art == SA::Flucht && kampf >= 0 && !gewonnen; }
V2 Welt::fuOrt(V2 o) const { return V2{feldMitte().x - feldHalb().x, feldMitte().z} + o; }
V2 Welt::fuO(int i) const { return sp[size_t(i)].pos - fuOrt({}); }
float Welt::fuBogen(int i) const {
    const float u = float(flucht.fliegt[size_t(i)]) / float(std::max(1, flucht.dauer[size_t(i)]));
    return u > 0 ? 13.5f * u * (1 - u) : 0;
}
static bool inSpalte(const Flucht& s, float x, float rand = 0) {
    return std::any_of(s.dinge.begin(), s.dinge.end(), [&](auto& d) { return d.art == FU_SPALTE && std::fabs(x - d.o.x) < d.halb + rand; });
}
void Welt::fuRand(V2& p, float r) const {
    for (auto& k : plan.kampf) {
        if (k.spiel != SA::Flucht || !k.f.drin(p, -1)) continue;
        const float x = p.x - k.f.a.x, z = p.z - k.f.mitte().z;
        if (!fuLaeuft()) {  // vorher ist hier Schluss, danach liegt die Lava da
            if (x > FU_AB && x < strecke(k.teile()) + 1) p.x = x < k.f.halb().x ? k.f.a.x + FU_AB : p.x + std::min(strecke(k.teile()) + 1 - x, .45f);  // rechts gleitet, wer am Ende noch in der Luft war
            continue;
        }
        if (spiel.runde < teile() && x > strecke(spiel.runde) + 5) p.x -= std::min(x - strecke(spiel.runde) - 5, .3f);  // hier warten alle aufeinander
        for (auto& d : flucht.dinge)
            if (d.art == FU_GEROELL && !d.weg && std::fabs(z - d.o.z) < FU_BROCKEN / 2 + .1f && std::fabs(x - d.o.x) < .75f + r)
                p.x += std::clamp(d.o.x + (x < d.o.x ? -1.f : 1.f) * (.75f + r) - x, -.2f, .2f);  // sanft, auch wer daraufspringt
    }
}
void Welt::fuStrecke() {  // alle drei Strecken auf einmal, damit man sie schon von weitem sieht
    auto& s = flucht;
    s.dinge.clear(), s.stein.clear();
    std::erase_if(schlote, [](auto& q) { return q.eilig; });
    const int n = spielerzahl(), haelt = std::max(1, HAELT[int(stufe)] + (n > 2) - std::min(s.versuch, 2));
    for (int r = 0; r < teile(); r++) {
        float x = strecke(r) + 2.5f;
        int maus = 0;
        auto lege = [&](int art, V2 o, float halb = 0) {
            FuDing d;
            d.art = art, d.o = o, d.halb = halb, d.t = int(zufall.n() % 60);
            if (art == FU_GEROELL) d.leben = d.voll = haelt;
            s.dinge.push_back(d);
        };
        for (const char* c = plan3(r); *c; c++) {
            const float frei = *c == 'B' ? 7.2f : 4.5f;
            if (maus < 3 && c != plan3(r) + 1) {
                const float dx = zufall.f(-.3f, .3f), seite = zufall.n() % 2 ? 1.f : -1.f, z = zufall.f(3, 5.6f);
                maus++, lege(FU_MAUS, {x + 1.6f + dx, seite * z});
            }
            x += frei;
            if (*c == 'G') {
                for (int k = 0; k < 4; k++) lege(FU_GEROELL, {x + .75f + (k % 2 ? .12f : -.12f), (float(k) - 1.5f) * FU_BROCKEN});
                x += 1.5f;
            } else {
                const float breit = *c == 'B' ? FU_BREIT : FU_SPALT;
                if (*c == 'B')
                    for (float z : {-4.6f, 0.f, 4.6f}) schlote.push_back({fuOrt({x - FU_VOR, z}), 0, true});
                lege(FU_SPALTE, {x + breit / 2, 0}, breit / 2);
                x += breit;
            }
        }
    }
}
void Welt::fuStarten() {
    flucht = Flucht{};
    spiel.runde = std::min(haltepunkt, teile() - 1) + 1;
    fuStrecke();
    const float ab = strecke(spiel.runde - 1);
    flucht.lava = ab - 10, flucht.warte = WARTE;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && (haltepunkt || fuO(i).x > FU_AB)) sp[i].pos = fuOrt({ab - 1.5f, -2.4f + i * 1.6f});
    melde(EA::FuLos, fuOrt({ab, 0}), float(spiel.runde));
}
// Mit heißem Po nach vorn: aus einer Spalte hinüber, von der Lava zu den anderen
void Welt::fuHeiss(int i, bool spalte) {
    auto& s = flucht;
    auto& p = sp[i];
    const size_t n = size_t(i);
    const V2 o = fuO(i);
    const float ende = strecke(spiel.runde);
    float x = o.x;
    if (spalte) {
        for (auto& d : s.dinge)
            if (d.art == FU_SPALTE && std::fabs(o.x - d.o.x) < d.halb + .1f) x = d.o.x + d.halb + 1;
    } else {
        float vorn = s.lava + (keinerDa() ? 4.f : 7.f);  // wer nur dasteht, kommt so nicht ans Ziel
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != i && sp[k].aktiv && !s.fliegt[size_t(k)]) vorn = std::max(vorn, std::min(fuO(k).x, s.lava + 11));
        x = std::min(vorn, ende + 1);
    }
    for (int k = 0; k < 30; k++) {  // nicht gleich in die nächste Spalte und nicht ins Geröll
        const bool zu = std::any_of(s.dinge.begin(), s.dinge.end(), [&](auto& d) { return d.art == FU_GEROELL && !d.weg && std::fabs(d.o.x - x) < 1.4f; });
        if (!zu && !inSpalte(s, x, .7f)) break;
        x += .4f;
    }
    s.von[n] = o, s.nach[n] = {x, std::clamp(o.z, -5.5f, 5.5f)};
    s.fliegt[n] = 1, s.dauer[n] = FLIEGEN, s.heiss[n]++, s.patzer += keinerDa() ? 3 : 1;
    p.z = SZ::Frei, p.y = p.vy = 0, p.luft = p.ladung = 0, p.schlag = p.rennt = p.puff = false, p.schub = {}, p.blick = {1, 0};
    melde(spalte ? EA::FuFaellt : EA::FuHeiss, p.pos, float(i));
    melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(spalte ? WK_SPALTE : WK_LAVA), 0});
}
// Wahr: Er fliegt gerade und tut sonst nichts
bool Welt::fuHeld(int i) {
    auto& s = flucht;
    auto& p = sp[i];
    const size_t n = size_t(i);
    if (!s.fliegt[n]) return false;
    const float u = std::min(1.f, float(++s.fliegt[n]) / float(s.dauer[n]));
    p.pos = fuOrt(s.von[n] + (s.nach[n] - s.von[n]) * u);
    p.z = SZ::Frei, p.y = 0, p.t = 0, p.laeuft = p.rennt = false, p.ladung = 0;
    if (s.fliegt[n] < s.dauer[n]) return true;
    s.fliegt[n] = 0, p.schutz = 40;
    melde(EA::FuLandet, p.pos, float(i));
    return true;
}
void Welt::fuSchlag(int i) {
    auto& s = flucht;
    auto& p = sp[i];
    if (s.fertig || p.z == SZ::Blase || s.fliegt[size_t(i)]) return;
    const V2 o = fuO(i);
    const bool fern = p.held == Held::Magier || p.held == Held::Schuetze || p.held == Held::Klapper;
    FuDing* was = nullptr;
    float nah = fern ? 5.5f : 2.7f;
    for (auto& d : s.dinge)
        if (d.art == FU_GEROELL && !d.weg && std::fabs(d.o.z - o.z) < 2.6f)
            if (const float l = std::fabs(d.o.x - o.x) + .4f * std::fabs(d.o.z - o.z); l < nah) nah = l, was = &d;
    if (!was) return;
    if (std::fabs(was->o.x - o.x) > .3f) p.blick = norm(was->o - o);
    was->t = 0, was->wer = i;
    const V2 q = fuOrt(was->o);
    if (--was->leben > 0) return void(melde(EA::FuHaut, q, float(i), El::Kein, {float(was->leben), 0}));
    was->weg = true;
    if (!s.versuch) gutschrift(i, 4), teamPunkte++;
    melde(EA::FuBricht, q, float(i));
}
bool Welt::fuSpiel() {
    auto& s = flucht;
    const int st = int(stufe), n = spielerzahl();
    if (s.fertig) return ++s.fertig < FU_FERTIG;
    for (auto& d : s.dinge) d.t++;
    const auto maus = [&](int i, V2 o) {
        for (auto& m : s.dinge)
            if (m.art == FU_MAUS && !m.weg && laenge(m.o - o) < 1.25f && sp[i].y < 1.4f) {
                m.weg = true, m.t = 0, m.wer = i, s.maeuse++;
                gutschrift(i, 4), teamPunkte++;
                melde(EA::FuMaus, sp[i].pos, float(i), El::Kein, {float(s.maeuse), float(3 * teile())});
            }
    };
    const float ab = strecke(spiel.runde - 1), ende = strecke(spiel.runde);
    if (s.pause > 0) {
        s.lava += (ab - 5 - s.lava) * .03f;  // sie kühlt am Rand kurz ab
        for (int i = 0; i < MAX_SPIELER; i++) {  // wer schon weiterläuft, für den gelten Spalten und Mäuse trotzdem
            auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase || s.fliegt[size_t(i)]) continue;
            const V2 o = fuO(i);
            if (p.y < .05f && p.z != SZ::Luft && p.z != SZ::Rolle && inSpalte(s, o.x, -.2f)) fuHeiss(i, true), s.patzer = 0;
            else maus(i, o);
        }
        if (--s.pause == 0) s.warte = 40, melde(EA::FuLos, fuOrt({ab, 0}), float(spiel.runde));
        return true;
    }
    s.uhr++;
    if (s.warte > 0) s.warte--;
    // Die Lava: hängt sie weit zurück, holt sie auf, ist sie jemandem dicht auf den Fersen, zögert sie
    float letzter = 1e9f;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && !s.fliegt[size_t(i)]) letzter = std::min(letzter, fuO(i).x);
    if (letzter > 1e8f) letzter = s.lava + WEIT;
    const float d = letzter - s.lava, ruhig = (1 - .1f * float(std::min(s.versuch, 4))) * (helfer ? .85f : 1.f);
    float v = TEMPO[st] * (1 + .05f * float(spiel.runde - 1)) * ruhig * (d > WEIT ? std::min(2.6f, 1 + (d - WEIT) * .3f) : d < 2.2f ? .72f : 1.f);
    if (s.warte) v = d > WEIT ? v : 0;
    s.lava = std::min(s.lava + v * DT, ende + .5f);
    if (d < 3 && s.uhr - s.kommt > 5 * TAKT && !s.warte) s.kommt = s.uhr, melde(EA::FuKnapp, fuOrt({letzter, 0}));
    int da = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        const size_t k = size_t(i);
        if (!p.aktiv || p.z == SZ::Blase || s.fliegt[k]) continue;
        const V2 o = fuO(i);
        if (o.x < s.lava + .3f && p.y < .7f) {
            fuHeiss(i, false);
            continue;
        }
        if (p.y < .05f && p.z != SZ::Luft && p.z != SZ::Rolle && inSpalte(s, o.x, -.2f)) {
            fuHeiss(i, true);
            continue;
        }
        da += o.x > ende - .3f && p.y < .05f;
        maus(i, o);
    }
    // Steinschlag ab der zweiten Strecke, immer ein Stück voraus
    if (spiel.runde > 1 && !s.warte && s.uhr % std::max(24, BROCKEN_ALLE[st] * 3 / (2 + n)) == 0 && s.stein.size() < 6) {
        const int i = int(zufall.n() % MAX_SPIELER);
        if (sp[i].aktiv && !s.fliegt[size_t(i)]) {
            const V2 o{fuO(i).x + zufall.f(1.2f, 5.5f), std::clamp(fuO(i).z + zufall.f(-1.6f, 1.6f), -6.f, 6.f)};
            if (o.x < ende - 1 && !inSpalte(s, o.x, .8f)) s.stein.push_back({o, 0}), melde(EA::FuStein, fuOrt(o));
        }
    }
    for (auto& q : s.stein)
        if (++q.t == FU_FAELLT) {
            melde(EA::FuTrifft, fuOrt(q.o), -1);
            for (int i = 0; i < MAX_SPIELER; i++) {
                auto& p = sp[i];
                const V2 r = fuO(i) - q.o;
                if (!p.aktiv || p.z == SZ::Blase || s.fliegt[size_t(i)] || p.schutz > 0 || p.y > 1 || laenge(r) > 1.25f) continue;
                p.schub = (laenge(r) > .1f ? norm(r) : V2{-1, 0}) * 5.f + V2{-7, 0}, p.schutz = 40, p.rennt = false;
                melde(EA::FuTrifft, p.pos, float(i)), melde(EA::WinkNein, p.pos, float(i), El::Kein, {WK_STEINSCHLAG, 0});
            }
        }
    std::erase_if(s.stein, [](auto& q) { return q.t > FU_FAELLT + 40; });
    if (da == n) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, 6);
        teamPunkte += 2 * anteil(Art::Knochling);
        s.patzer = s.versuch = 0, s.stein.clear();
        if (spiel.runde == teile()) {
            s.fertig = 1, s.lava = ende - 1;
            melde(EA::FuFertig, fuOrt({ende, 0}), float(s.maeuse));
            return true;
        }
        haltepunkt = spiel.runde++, s.pause = PAUSE;
        melde(EA::FuRunde, fuOrt({ende + 2, 0}), float(spiel.runde));
        return true;
    }
    if (s.patzer > DARF[st] * (n + 1) / 2 + 2 * s.versuch + (helfer ? 2 : 0)) {
        s.versuch += mitgemacht(), s.patzer = 0;
        const int haelt = std::max(1, HAELT[st] + (n > 2) - std::min(s.versuch, 2));
        for (auto& q : s.dinge)
            if (q.art == FU_GEROELL && q.o.x > ab) q.weg = false, q.leben = q.voll = haelt;
        s.lava = ab - 10, s.warte = WARTE, s.stein.clear();
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].z != SZ::Blase) {
                const size_t k = size_t(i);
                s.von[k] = fuO(i), s.nach[k] = {ab - 1.5f, -2.4f + i * 1.6f}, s.fliegt[k] = 1, s.dauer[k] = 2 * FLIEGEN;  // weit zurück, darum langsamer
                sp[i].z = SZ::Frei, sp[i].y = sp[i].vy = 0, sp[i].schub = {}, sp[i].puff = sp[i].schlag = false, sp[i].luft = 0;
            }
        melde(EA::FuNochmal, fuOrt({ab, 0}), float(s.versuch));
    }
    return true;
}
// Rennt nach rechts, springt an der Kante, stellt sich auf Schlote, haut Geröll weg und nimmt mit, was am Weg sitzt
bool Welt::fuComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = flucht;
    const auto& p = sp[i];
    if (!fuLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.fliegt[size_t(i)]) return true;
    const V2 o = fuO(i);
    const float ende = strecke(spiel.runde);
    const uint32_t h = (uint32_t(s.uhr / 40) * 2654435761u + uint32_t(i + 3) * 40503u) >> 16;
    const bool wach = float(h % 100) < 55 + 50 * koennen;
    if (o.x > ende + .6f + .7f * i && p.y < .1f) return e.weg = V2{.0f, (-2.4f + i * 1.6f - o.z) * .4f}, true;
    if (s.pause) return e.weg = o.x < ende ? V2{1, 0} : V2{}, true;
    const float bahn = spielerzahl() > 1 ? -4.5f + 3 * float(i) : 0;  // jeder läuft in seiner Bahn, sonst sieht man niemanden
    const FuDing *spalte = nullptr, *geroell = nullptr, *maus = nullptr;
    for (auto& d : s.dinge) {
        const float dx = d.o.x - o.x;
        if (d.art == FU_SPALTE && dx + d.halb > -.3f && (!spalte || d.o.x < spalte->o.x)) spalte = &d;
        if (d.art == FU_GEROELL && dx > -.4f && dx < 7) {  // ist in der Reihe schon ein Loch, dorthin
            const float wert = std::fabs(d.o.z - o.z) + .7f * std::fabs(d.o.z - bahn) + (d.weg ? -3 : .8f * float(d.leben));
            if (!geroell || d.o.x < geroell->o.x - 2 || (std::fabs(d.o.x - geroell->o.x) < 2 && wert < std::fabs(geroell->o.z - o.z) + .7f * std::fabs(geroell->o.z - bahn) + (geroell->weg ? -3 : .8f * float(geroell->leben)))) geroell = &d;
        }
        if (d.art == FU_MAUS && !d.weg && dx > -1 && dx < 4 && o.x - s.lava > 4 && (!maus || laenge(d.o - o) < laenge(maus->o - o))) maus = &d;
    }
    if (p.z == SZ::Luft) {  // weiter nach rechts, bei der breiten noch einmal springen
        e.weg = {1, 0};
        e.hoch = p.vy > 0;
        if (spalte && p.vy < -1 && p.luft < 2 && p.y < 1.6f && spalte->o.x + spalte->halb - o.x > .6f) e.hoch = s.uhr % 2;
        return true;
    }
    float z = o.z;
    if (maus && (!spalte || maus->o.x < spalte->o.x)) {
        const V2 d = maus->o - o;
        if (d.x > -.5f) return e.weg = norm(d), e.renn = false, true;
    }
    if (geroell && (!spalte || geroell->o.x < spalte->o.x)) {
        const float dx = geroell->o.x - o.x;
        z = geroell->o.z;
        if (!geroell->weg && dx < 1.75f && std::fabs(z - o.z) < 1.5f) {
            e.weg = {.2f, 0};
            if (wach) e.angriff = (s.uhr + i * 7) % 16 < 4;
            return true;
        }
        e.weg = norm(V2{std::fabs(z - o.z) > 1.2f && dx < 2.2f ? .1f : 1.f, std::clamp((z - o.z) * .8f, -1.f, 1.f)});
    } else
        e.weg = {1, std::clamp((bahn - o.z) * .25f, -.45f, .45f)};
    for (auto& q : s.stein)  // einen Bogen um die Kreise
        if (const V2 d = q.o - o; wach && q.t < FU_FAELLT && laenge(d) < 2.4f && d.x > -1) e.weg = norm(V2{.6f, d.z > 0 ? -1.f : 1.f});
    if (!spalte) return true;
    const float kante = spalte->o.x - spalte->halb - o.x;
    if (spalte->halb > FU_SPALT) {  // breit: auf den nächsten Dampfschlot, und oben dann nach rechts
        const float x = spalte->o.x - spalte->halb - FU_VOR;
        float bz = 0, nah = 1e9f;
        for (float q : {-4.6f, 0.f, 4.6f})
            if (std::fabs(q - bahn) < nah) nah = std::fabs(q - bahn), bz = q;
        const V2 d = V2{x, bz} - o;
        if (d.x < 3.5f && d.x > -2.6f) e.weg = laenge(d) > .5f ? norm(d) : d * .5f;
        return true;
    }
    if (kante < 3 && !wach && kante > .8f) e.weg = e.weg * .5f;
    if (kante < .55f) e.hoch = s.uhr % 2;
    return true;
}
}  // namespace sim
