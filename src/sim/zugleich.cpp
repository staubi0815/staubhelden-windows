// 6-3 „Alles auf einmal“: Vor dem Drachentor stehen vier alte Freunde, und jeder braucht etwas anderes, bevor er seine Superkraft einsetzen kann.
// Der Schleimkönig will hüpfen, dem Brummelyeti ist heiß, der Golem braucht Glut, und dem Knochenritter ist schon wieder der Kopf weggerollt.
// Ab der zweiten Runde niest dahinter der Drache. Orte: x vom linken Rand des Platzes, z von seiner Mitte
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int NIEST[STUFEN] = {1250, 980, 820, 700}, MUEDE[STUFEN] = {2500, 1800, 1450, 1150};
constexpr int EIS_HAELT[STUFEN] = {1000, 840, 720, 620}, GLUT_HAELT[STUFEN] = {150, 120, 105, 95};  // so lange trägt man es
constexpr float KOPF[STUFEN] = {2.7f, 3.1f, 3.5f, 3.8f}, NAH = 2.7f, WURF = 9;
constexpr int TAT = 210, ZAEH = 200 * TAKT;
bool Welt::zgLaeuft() const { return spiel.art == SA::Zugleich && kampf >= 0; }
int Welt::zgTraegt(int i) const {
    if (zgLaeuft())
        for (size_t k = 0; k < zg.dinge.size(); k++)
            if (zg.dinge[k].z == 1 && zg.dinge[k].wer == i) return int(k);
    return -1;
}
bool Welt::zgWill(int f) const {  // braucht dieser Freund gerade noch etwas?
    const auto& q = zg.freund[size_t(f)];
    return q.da && !q.bereit && !zg.tat;
}
int Welt::zgSoll(int f) const {
    const int n = spielerzahl(), st = int(stufe);
    if (f == ZG_SCHLEIM) return std::max(6, std::array{12, 16, 20, 24}[size_t(n - 1)] + std::array{-4, 0, 3, 6}[size_t(st)] - 4 * (zg.uhr / ZAEH));
    const int viel = f == ZG_RITTER ? 1 + (n > 1) + (n > 3) + (st > 1) : 1 + n + (st > 0) + (st > 2);
    return std::max(1, viel - (spiel.runde == 3 && f != ZG_RITTER) - zg.uhr / ZAEH);
}
void Welt::zgRunde() {
    auto& s = zg;
    s.uhr = s.tat = s.niest = 0;
    for (int f = 0; f < 4; f++) {
        s.freund[size_t(f)] = ZgFreund{};
        s.freund[size_t(f)].da = spiel.runde == 3 || (spiel.runde == 1) == (f == ZG_SCHLEIM || f == ZG_YETI);
    }
    std::erase_if(s.dinge, [](auto& d) { return d.z != 1; });
    for (auto& d : s.dinge) d.weg = true;
    s.auf.fill(0);
    if (s.freund[ZG_RITTER].da) zgKopfAb();
}
void Welt::zgStarten() {
    zg = Zugleich{}, hopser = Hopser{};
    spiel.runde = std::min(haltepunkt, ZG_RUNDEN - 1) + 1;
    zg.tor = spiel.runde - 1;
    zgRunde();
    melde(EA::ZgLos, lavaOrt({ZG_LANG / 2, 0}), float(spiel.runde));
}
void Welt::zgKopfAb() {  // weg rollt er
    ZgDing d;
    d.art = ZG_KOPF, d.o = ZG_ORT[ZG_RITTER] + V2{0, -2.2f}, d.v = V2{zufall.f(-.6f, 1), -1} * 4.f, d.t = 0;
    zg.dinge.push_back(d);
    melde(EA::ZgKopfAb, lavaOrt(d.o));
}
void Welt::zgGibt(int f, int wer) {
    auto& s = zg;
    auto& q = s.freund[size_t(f)];
    q.freut = 40;
    if (wer >= 0) gutschrift(wer, f == ZG_SCHLEIM ? 1 : 3);
    melde(EA::ZgGibt, lavaOrt(ZG_ORT[size_t(f)]), float(wer), El::Kein, {float(f), float(q.hat)});
    if (q.hat < zgSoll(f)) {
        if (f == ZG_RITTER) q.kopf = 80;  // gleich fällt er wieder ab
        return;
    }
    q.hat = zgSoll(f), q.bereit = 1;
    melde(EA::ZgBereit, lavaOrt(ZG_ORT[size_t(f)]), float(f));
}
void Welt::zgWirft(int i, int k) {
    auto& s = zg;
    auto& d = s.dinge[size_t(k)];
    const auto& p = sp[size_t(i)];
    const V2 o = lavaO(i);
    d.zu = -1, d.fuer = -1;
    float best = 1e9f;
    V2 nach = o + p.blick * 6.f;
    auto passt = [&](V2 wo, float extra) {
        const V2 r = wo - o;
        const float l = laenge(r), w = punkt(norm(r), p.blick);
        if (l > WURF || l < .8f || w < .55f || l * (1.8f - w) + extra >= best) return false;
        return best = l * (1.8f - w) + extra, nach = wo, true;
    };
    if (zgWill(d.art) && passt(ZG_ORT[size_t(d.art)], -4)) d.fuer = d.art;
    for (int j = 0; j < MAX_SPIELER; j++)
        if (j != i && sp[size_t(j)].aktiv && sp[size_t(j)].z != SZ::Blase && zgTraegt(j) < 0 && !hopser.fliegt[size_t(j)] && !s.auf[size_t(j)] && passt(lavaO(j), 0)) d.zu = j, d.fuer = -1;
    if (d.zu < 0 && d.fuer < 0)  // vor ihm steht ein Freund, der etwas anderes braucht
        for (int f = 0; f < 4; f++)
            if (const V2 r = ZG_ORT[size_t(f)] - o; f != d.art && s.freund[size_t(f)].da && laenge(r) < 6 && punkt(norm(r), p.blick) > .8f) {
                melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_MAGNICHT), 0});
                break;
            }
    nach.x = std::clamp(nach.x, 1.f, ZG_TOR - 2), nach.z = std::clamp(nach.z, -ZG_QUER / 2 + 1, ZG_QUER / 2 - 1);
    d.z = 2, d.t = 0, d.wer = i, d.von = o, d.nach = nach;
    melde(EA::ZgWirft, p.pos, float(i), El::Kein, {float(d.art), 0});
}
// Y und A heben auf, A wirft, Y legt ab. B hüpft auf den Schleimkönig und dort weiter
void Welt::zgHeld(int i, const Eingabe& e, bool neuA, bool neuY, bool neuH) {
    auto& s = zg;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    const V2 o = lavaO(i);
    if (s.auf[n]) {  // auf dem Schleimkönig: B im Takt
        p.z = SZ::Frei, p.y = p.vy = 0, p.laeuft = p.rennt = false, p.schub = {};
        const V2 mitte = ZG_ORT[ZG_SCHLEIM] + V2{.55f * sinus(1.6f * float(i)), .55f * kosinus(1.6f * float(i))};
        p.pos = p.pos + (lavaOrt(mitte) - p.pos) * .3f;
        if (neuH || neuA) {
            if (!s.druck[n] || s.auf[n] > ZG_HUPF - 13) melde(EA::ZgDruckt, p.pos, float(i), El::Kein, {s.auf[n] > ZG_HUPF - 13 ? 1.f : 0.f, 0});  // man sieht sofort, dass es zählt
            s.druck[n] = s.auf[n];
        }
        if (laenge(e.weg) > .6f) p.blick = norm(e.weg), s.will[n]++;
        else s.will[n] = 0;
        if (s.will[n] > 14 || !zgWill(ZG_SCHLEIM)) {
            const V2 r = laenge(e.weg) > .3f ? norm(e.weg) : V2{-1, 0};
            s.auf[n] = s.will[n] = 0;
            return hopsen(i, lavaOrt(ZG_ORT[ZG_SCHLEIM] + r * 3.f), 34);
        }
        if (++s.auf[n] <= ZG_HUPF) return;
        s.auf[n] = 1;
        const bool gut = s.druck[n] > ZG_HUPF - 13;
        melde(EA::ZgHuepft, p.pos, float(i), El::Kein, {s.druck[n] ? gut ? 2.f : 1.f : 0.f, 0});
        if (s.druck[n]) s.freund[ZG_SCHLEIM].hat += gut ? 2 : 1, zgGibt(ZG_SCHLEIM, i);
        s.druck[n] = 0;
        return;
    }
    const int k = zgTraegt(i);
    if (k < 0 && (neuH || neuA) && zgWill(ZG_SCHLEIM) && laenge(ZG_ORT[ZG_SCHLEIM] - o) < 3.1f) {
        s.auf[n] = 1, s.druck[n] = s.will[n] = 0, p.y = 0, p.z = SZ::Frei;
        return void(melde(EA::ZgAuf, p.pos, float(i)));
    }
    if (!(neuA || neuY) || wellenPause > 0) return;
    if (k >= 0) {
        if (neuA && !s.tat) return zgWirft(i, k);
        auto& d = s.dinge[size_t(k)];
        d.z = 0, d.t = 0, d.o = o + p.blick * .8f;
        return void(melde(EA::ZgLegt, p.pos, float(i)));
    }
    if (s.tat) return;
    int was = -1;
    float nah = 2.3f;
    for (size_t q = 0; q < s.dinge.size(); q++)
        if (s.dinge[q].z == 0 && laenge(s.dinge[q].o - o) < nah && s.autsch[n] == 0) nah = laenge(s.dinge[q].o - o), was = int(q);
    if (was < 0 && laenge(ZG_EIS - o) < NAH && s.freund[ZG_YETI].da) {
        ZgDing d;
        d.art = ZG_YETI, s.dinge.push_back(d), was = int(s.dinge.size()) - 1;
    }
    if (was < 0) return void(melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(s.freund[ZG_GOLEM].da && laenge(ZG_ORT[ZG_GOLEM] - o) < NAH + 1 ? WK_BROCKEN : WK_NICHTS), neuA ? 1.f : 0.f}));
    auto& d = s.dinge[size_t(was)];
    d.z = 1, d.wer = i, d.t = 0;
    melde(EA::ZgNimmt, p.pos, float(i), El::Kein, {float(d.art), 0});
}
bool Welt::zgSchutz(int i) const {  // hinter einem Stein oder neben einem Freund bläst einen das Niesen nicht um
    const V2 o = lavaO(i);
    if (zg.auf[size_t(i)]) return true;
    for (V2 m : ZG_STEIN)
        if (const V2 d = m - o; d.x > -.4f && d.x < 3.2f && std::fabs(d.z) < 1.5f) return true;
    for (int f = 0; f < 4; f++)
        if (laenge(ZG_ORT[size_t(f)] - o) < 3.1f) return true;
    return false;
}
bool Welt::zgSpiel() {
    auto& s = zg;
    const int st = int(stufe);
    if (s.fertig) return ++s.fertig < ZG_FERTIG;
    s.uhr++;
    for (int i = 0; i < MAX_SPIELER; i++) s.autsch[size_t(i)] = std::max(0, s.autsch[size_t(i)] - 1);
    if (s.tat) {  // alle Superkräfte zugleich
        if (++s.tat == 120) s.tor++, melde(EA::ZgKnall, lavaOrt({ZG_TOR, 0}), float(s.tor));
        if (s.tat < TAT) return true;
        if (spiel.runde == ZG_RUNDEN) {
            s.fertig = 1;
            melde(EA::ZgFertig, lavaOrt({ZG_TOR, 0}));
            return true;
        }
        haltepunkt = spiel.runde++;
        zgRunde();
        melde(EA::ZgRunde, lavaOrt({ZG_LANG / 2, 0}), float(spiel.runde));
        return true;
    }
    // Glutbrocken kullern aus dem Schlot
    if (zgWill(ZG_GOLEM)) {
        const int da = int(std::count_if(s.dinge.begin(), s.dinge.end(), [](auto& d) { return d.art == ZG_GOLEM; }));
        if (da < 1 + spielerzahl() && ++s.spuckt > 110) {
            ZgDing d;
            const float w = zufall.f(-.7f, 1.4f);
            d.art = ZG_GOLEM, d.z = 2, d.von = ZG_SCHLOT, d.nach = ZG_SCHLOT + V2{kosinus(w), sinus(w)} * zufall.f(2.4f, 3.6f), d.o = d.von;
            s.dinge.push_back(d), s.spuckt = 0;
            melde(EA::ZgSpuckt, lavaOrt(ZG_SCHLOT));
        }
    }
    for (size_t k = 0; k < s.dinge.size(); k++) {
        auto& d = s.dinge[k];
        d.t++;
        if (d.z == 1) {
            const auto& p = sp[size_t(d.wer)];
            d.o = lavaO(d.wer);
            if (!p.aktiv || p.z == SZ::Blase) {
                d.z = 0, d.t = 0;
                continue;
            }
            if (zgWill(d.art) && laenge(ZG_ORT[size_t(d.art)] - d.o) < NAH) {  // hingetragen
                d.weg = true;
                s.freund[size_t(d.art)].hat++;
                zgGibt(d.art, d.wer);
                continue;
            }
            if (d.art == ZG_YETI && ++d.alt > EIS_HAELT[st]) d.weg = true, melde(EA::ZgSchmilzt, p.pos, float(d.wer));
            if (d.art == ZG_GOLEM && d.t > GLUT_HAELT[st]) {
                d.z = 0, d.t = 0, d.o = d.o + p.blick * 1.1f, s.autsch[size_t(d.wer)] = 45;
                d.o.x = std::clamp(d.o.x, 1.f, ZG_TOR - 2), d.o.z = std::clamp(d.o.z, -ZG_QUER / 2 + 1, ZG_QUER / 2 - 1);
                melde(EA::ZgAutsch, p.pos, float(d.wer));
            }
        } else if (d.z == 2) {
            if (d.zu >= 0 && sp[size_t(d.zu)].aktiv) d.nach = lavaO(d.zu);
            d.o = d.von + (d.nach - d.von) * (float(d.t) / ZG_FLUG);
            if (d.t < ZG_FLUG) continue;
            d.t = 0, d.o = d.nach, d.z = 0;
            if (d.fuer >= 0 && zgWill(d.fuer)) {
                d.weg = true;
                s.freund[size_t(d.fuer)].hat++;
                zgGibt(d.fuer, d.wer);
            } else if (d.zu >= 0 && zgTraegt(d.zu) < 0 && sp[size_t(d.zu)].z != SZ::Blase && !hopser.fliegt[size_t(d.zu)] && !s.auf[size_t(d.zu)]) {
                const int von = d.wer;
                d.z = 1, d.wer = d.zu;
                gutschrift(von, 1), gutschrift(d.zu, 1);
                melde(EA::ZgFaengt, sp[size_t(d.zu)].pos, float(d.zu), El::Kein, {float(d.art), float(von)});
            } else
                melde(EA::ZgLandet, lavaOrt(d.o), float(d.art));
        } else if (d.art == ZG_KOPF) {  // er kullert vor allen davon, die ihm zu nahe kommen
            V2 weg{};
            int bei = -1;
            for (int i = 0; i < MAX_SPIELER; i++) {
                if (!sp[size_t(i)].aktiv || sp[size_t(i)].z == SZ::Blase || hopser.fliegt[size_t(i)] || s.auf[size_t(i)]) continue;
                const V2 r = d.o - lavaO(i);
                const float l = laenge(r);
                if (l < 5) weg = weg + norm(r) * (5 - l);
                if (l < 1 && d.t > 40 && zgTraegt(i) < 0) bei = i;
            }
            if (bei >= 0) {
                d.z = 1, d.wer = bei, d.t = 0;
                melde(EA::ZgNimmt, sp[size_t(bei)].pos, float(bei), El::Kein, {float(d.art), 0});
                continue;
            }
            const V2 zur = V2{13, 0} - d.o;
            const bool pause = (s.uhr / 45) % 5 == 4;  // schaut sich um
            const float tempo = pause ? .3f : laenge(weg) > .1f ? KOPF[st] * std::max(.5f, 1 - float(s.uhr) / float(2 * ZAEH)) : 1.2f;
            const V2 will = norm((laenge(weg) > .1f ? norm(weg) : V2{}) + zur * .09f + V2{sinus(float(s.uhr) * .03f), kosinus(float(s.uhr) * .023f)} * .35f) * tempo;
            d.v = d.v + (will - d.v) * .07f;
            d.o = d.o + d.v * DT;
            if (d.o.x < 1.5f || d.o.x > ZG_TOR - 3) d.v.x = -d.v.x;
            if (std::fabs(d.o.z) > ZG_QUER / 2 - 1.2f) d.v.z = -d.v.z;
            d.o.x = std::clamp(d.o.x, 1.5f, ZG_TOR - 3), d.o.z = std::clamp(d.o.z, -ZG_QUER / 2 + 1.2f, ZG_QUER / 2 - 1.2f);
            d.o = zgFrei(d.o, .5f);
        } else if ((d.art == ZG_GOLEM && d.t > 900) || (d.art == ZG_YETI && (d.alt += 1) > EIS_HAELT[st]))  // ausgekühlt oder geschmolzen
            d.weg = true, melde(EA::ZgSchmilzt, lavaOrt(d.o), -1);
    }
    std::erase_if(s.dinge, [](auto& d) { return d.weg; });
    // Der Knochenritter verliert ihn wieder, und in der letzten Runde wird jeder nach einer Weile müde
    bool alle = true;
    for (int f = 0; f < 4; f++) {
        auto& q = s.freund[size_t(f)];
        if (q.freut > 0) q.freut--;
        if (q.kopf > 0 && --q.kopf == 0) zgKopfAb();
        if (!q.da) continue;
        if (!q.bereit && q.hat >= zgSoll(f)) {  // nach langer Zeit wird weniger verlangt
            q.bereit = 1, q.kopf = 0;
            if (f == ZG_RITTER) std::erase_if(s.dinge, [](auto& d) { return d.art == ZG_KOPF; });
            melde(EA::ZgBereit, lavaOrt(ZG_ORT[size_t(f)]), float(f));
        }
        if (q.bereit && spiel.runde == ZG_RUNDEN && ++q.bereit > MUEDE[st] * (spielerzahl() == 1 ? 3 : 2) / 2 * (1 + s.uhr / ZAEH) * (helfer ? 3 : 2) / 2) {
            q.bereit = 0, q.hat = std::max(0, std::min(q.hat, zgSoll(f)) - (f == ZG_SCHLEIM ? 5 : 1));
            if (f == ZG_RITTER) zgKopfAb();
            melde(EA::ZgMuede, lavaOrt(ZG_ORT[size_t(f)]), float(f));
        }
        alle &= q.bereit > 0;
    }
    // Hinter dem Tor niest der Drache
    if (spiel.runde > 1 && ++s.niest > NIEST[st]) {
        const int t = s.niest - NIEST[st];
        if (t == 1) melde(EA::ZgHa, lavaOrt({ZG_TOR, 0}));
        if (t == ZG_HOLT) {
            melde(EA::ZgHatschi, lavaOrt({ZG_TOR, 0}));
            for (int i = 0; i < MAX_SPIELER; i++) {
                auto& p = sp[size_t(i)];
                if (!p.aktiv || p.z == SZ::Blase || hopser.fliegt[size_t(i)] || zgSchutz(i)) continue;
                if (const int k = zgTraegt(i); k >= 0) {
                    auto& d = s.dinge[size_t(k)];
                    d.z = 0, d.t = 0, d.weg = d.art == ZG_YETI;
                }
                melde(EA::ZgPurzelt, p.pos, float(i));
                const V2 o = lavaO(i);
                auftauchen(i, lavaOrt(zgFrei({std::max(1.f, o.x - 7), o.z}, .6f)), false);
            }
        }
        if (t > ZG_HOLT + 40) s.niest = 0;
    }
    if (!alle) return true;
    s.tat = 1, s.niest = 0;
    s.dinge.clear();  // jetzt braucht es niemand mehr
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) {
            gutschrift(i, 6);
            if (s.auf[size_t(i)]) s.auf[size_t(i)] = 0, hopsen(i, lavaOrt(ZG_ORT[ZG_SCHLEIM] + V2{-2.6f, -1.2f + .8f * float(i)}), 34);
        }
    teamPunkte += 2 * anteil(Art::Knochling);
    melde(EA::ZgTat, lavaOrt({ZG_TOR, 0}), float(spiel.runde));
    return true;
}
V2 Welt::zgFrei(V2 o, float r) const {  // nicht in Freunden, Steinen, Eis oder Schlot
    auto raus = [&](V2 m, float dick) {
        if (const V2 d = o - m; laenge(d) < dick + r) o = m + (laenge(d) > .01f ? norm(d) : V2{-1, 0}) * (dick + r);
    };
    for (int f = 0; f < 4; f++) raus(ZG_ORT[size_t(f)], f == ZG_SCHLEIM ? 1.7f : 1.2f);
    for (V2 m : ZG_STEIN) raus(m, .95f);
    raus(ZG_EIS, 1.2f), raus(ZG_SCHLOT, 1.3f);
    return o;
}
void Welt::zgRand(V2& p, float r) const {
    for (auto& k : plan.kampf) {
        if (k.spiel != SA::Zugleich || !k.f.drin(p, 1)) continue;
        const V2 null{k.f.a.x, k.f.mitte().z};
        bool auf = false;
        for (int i = 0; i < MAX_SPIELER; i++) auf |= &sp[size_t(i)].pos == &p && zgLaeuft() && (zg.auf[size_t(i)] || hopser.fliegt[size_t(i)]);
        if (auf) continue;
        p = zgFrei(p - null, r) + null;
        const bool offen = zg.fertig || kampfZahl > int(&k - plan.kampf.data());
        if (const float x = p.x - null.x; !offen && x > ZG_TOR - 1.3f - r) p.x = null.x + ZG_TOR - 1.3f - r;
        else if (const float l = x - (ZG_TOR - 1.3f - r), re = ZG_TOR + 1.5f + r - x, innen = std::fabs(p.z - null.z) - (2.8f - r); offen && l > 0 && re > 0 && innen > 0) {
            if (innen < std::min(l, re)) p.z -= std::copysign(innen, p.z - null.z);  // durch den Torbogen, an den Pfeilern vorbei
            else p.x += l < re ? -l : re;
        }
    }
}
// Jeder nimmt sich den Freund, um den sich noch keiner kümmert
int Welt::zgRolle(int i) const {
    const auto& s = zg;
    std::array<int, 4> belegt{};
    int meins = -1;
    for (int j = 0; j <= i; j++) {
        if (!sp[size_t(j)].aktiv) continue;
        int best = -1;
        float w = 1e9f;
        const int k = zgTraegt(j);
        for (int f = 0; f < 4; f++) {
            if (!zgWill(f)) continue;
            float c = float(belegt[size_t(f)]) * (f == ZG_RITTER ? 14.f : 5.f) + .6f * float((f + j) % 4) + (f == ZG_RITTER && s.freund[ZG_RITTER].kopf ? 4.f : 0.f);
            if (k >= 0 && s.dinge[size_t(k)].art == f) c = -50;
            if (s.auf[size_t(j)] && f == ZG_SCHLEIM) c -= 4;
            if (c < w) w = c, best = f;
        }
        if (best >= 0) belegt[size_t(best)]++;
        meins = best;
    }
    return meins;
}
bool Welt::zgComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = zg;
    const auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    if (!zgLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (hopser.fliegt[n] || s.fertig || s.tat) return true;
    const V2 o = lavaO(i);
    const uint32_t h = (uint32_t(s.uhr / 30) * 2654435761u + uint32_t(i + 5) * 40503u) >> 16;
    const bool tipp = !p.vorher.angriff;
    auto hin = [&](V2 z) {  // um Freunde und Steine herum
        V2 d = z - o, r = norm(d);
        const float l = laenge(d);
        auto um = [&](V2 m, float dick) {
            const V2 q = m - o;
            const float vor = punkt(q, r), quer = q.x * r.z - q.z * r.x;
            if (vor > 0 && vor < std::min(l, dick + 2.2f) && std::fabs(quer) < dick + .6f && laenge(z - m) > dick) r = norm(r + V2{-r.z, r.x} * (quer > 0 ? 1.1f : -1.1f));
        };
        for (int f = 0; f < 4; f++) um(ZG_ORT[size_t(f)], 1.7f);
        for (V2 m : ZG_STEIN) um(m, 1);
        um(ZG_EIS, 1.2f), um(ZG_SCHLOT, 1.3f);
        e.weg = l > .3f ? r : d;
    };
    if (const int t = s.niest - NIEST[int(stufe)]; t > 20 + int(150 * (1 - koennen)) && t < ZG_HOLT && !s.auf[n]) {  // in Deckung
        if (zgSchutz(i)) return true;
        V2 wo = ZG_STEIN[0] - V2{1.5f, 0};
        for (V2 m : ZG_STEIN)
            if (laenge(m - V2{1.5f, 0} - o) < laenge(wo - o)) wo = m - V2{1.5f, 0};
        for (V2 m : ZG_ORT)
            if (laenge(m - o) - 2.4f < laenge(wo - o)) wo = m;
        return hin(wo), true;
    }
    if (float(h % 100) > 45 + 60 * koennen && !s.auf[n]) return true;  // träumt kurz
    const int f = zgRolle(i), k = zgTraegt(i);
    if (k >= 0) {
        const auto& d = s.dinge[size_t(k)];
        if (!zgWill(d.art)) return e.sprung = !p.vorher.sprung, true;
        const V2 ziel = ZG_ORT[size_t(d.art)], r = ziel - o;
        hin(ziel);
        if (d.art == ZG_GOLEM && (d.t > GLUT_HAELT[int(stufe)] - 30 || laenge(r) < WURF - .5f) && punkt(p.blick, norm(r)) > .7f) e.angriff = tipp;
        return true;
    }
    if (f < 0) return true;
    if (f == ZG_SCHLEIM) {
        if (s.auf[n]) return e.hoch = !p.vorher.hoch && !s.druck[n] && s.auf[n] > (h % 10 < 3 + 6 * koennen ? ZG_HUPF - 10 : 8), true;
        hin(ZG_ORT[ZG_SCHLEIM]);
        if (laenge(ZG_ORT[ZG_SCHLEIM] - o) < 2.9f) e.hoch = !p.vorher.hoch;
        return true;
    }
    if (s.auf[n]) return e.weg = {-1, 0}, true;
    if (f == ZG_YETI) {
        hin(ZG_EIS);
        if (laenge(ZG_EIS - o) < NAH - .3f) e.angriff = tipp;
        return true;
    }
    float best = 1e9f;
    V2 wo = f == ZG_GOLEM ? ZG_SCHLOT + V2{kosinus(.7f * float(i) - .7f), sinus(.7f * float(i) - .7f)} * 5.f : ZG_ORT[ZG_RITTER] + V2{2, -3};
    for (auto& d : s.dinge) {
        if (d.art != f || d.z || laenge(d.o - o) > best) continue;
        bool vergeben = false;  // steht ein Mensch näher daran, gehört es ihm
        for (int j = 0; j < MAX_SPIELER; j++) vergeben |= sp[size_t(j)].aktiv && !sp[size_t(j)].computer && spieltMit(j) && zgTraegt(j) < 0 && laenge(d.o - lavaO(j)) < std::min(3.5f, laenge(d.o - o));
        if (vergeben) continue;
        best = laenge(d.o - o), wo = d.o + (f == ZG_RITTER ? d.v * .25f : V2{});
    }
    hin(wo);
    if (best < 1.6f) e.angriff = tipp;
    return true;
}
}  // namespace sim
