// „Die Drehscheibe": Auf der runden Bühne der großen Spieluhr stehen die Lichter still, aber der Boden dreht sich unter
// den Füßen weg. Stehen alle Helden zugleich in ihren Lichtern, füllt sich der Balken und ein Ton erklingt. Fässer rollen
// quer herüber: darüberspringen oder zerhauen. Runde 2: Innen und außen drehen sich gegeneinander. Runde 3: Sie
// wechseln die Richtung. Weh tut hier nichts, ein Fass kostet nur Schwung im Balken
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int TOENE[3] = {3, 3, 4}, FERTIG = 170, ANSAGE = 75, PAUSE = 45;
constexpr float DREHT[STUFEN] = {.15f, .24f, .34f, .46f}, DAUER[STUFEN] = {2.2f, 3.f, 3.8f, 4.6f},
                ROLLT[STUFEN] = {5.2f, 6.2f, 7.2f, 8.4f}, STOSS[STUFEN] = {0, .1f, .18f, .34f};
// Ein langsames Fass bleibt länger unter den Füßen: Damit es auf Leicht nicht am schwersten ist, trifft es dort knapper
constexpr float NAH[STUFEN] = {.58f, .68f, .74f, .8f}, HOCH[STUFEN] = {.2f, .26f, .32f, .38f};
constexpr int KOMMT[STUFEN] = {430, 270, 190, 135}, ZEIT[STUFEN] = {0, 60, 45, 32};
int Welt::dsZeit() const { return frist() ? 0 : ZEIT[int(stufe)] * TAKT * (4 + scheibe.versuch + (helfer ? 1 : 0)) / 4; }
int Welt::dsToene() const { return TOENE[std::clamp(spiel.runde, 1, 3) - 1]; }
bool Welt::dsLaeuft() const { return spiel.art == SA::Scheibe && kampf >= 0 && !gewonnen; }
V2 Welt::dsTraegt(V2 p) const {  // so schnell trägt einen der Boden hier davon
    if (!dsLaeuft()) return {};
    const V2 o = p - feldMitte();
    const float w_ = scheibe.v[laenge(o) < DS_INNEN];
    return {o.z * w_, -o.x * w_};
}
void Welt::dsRand(V2& p, float r) const {
    if (!plan.rund || plan.kampf.empty() || plan.kampf[0].spiel != SA::Scheibe) return;
    const V2 m = plan.kampf[0].f.mitte(), o = p - m;
    if (const float l = laenge(o); l > DS_RADIUS - r) p = m + o * ((DS_RADIUS - r) / l);
}
void Welt::dsLichter() {
    auto& s = scheibe;
    s.lichter = spielerzahl(), s.voll = 0, s.besetzt.fill(-1);
    for (int k = 0; k < s.lichter; k++)
        for (int n = 0; n < 40; n++) {
            const float a = zufall.f(0, 6.283f), weit = zufall.f(1.6f, DS_RADIUS - 1.7f);
            s.licht[size_t(k)] = feldMitte() + V2{sinus(a), kosinus(a)} * weit;
            bool frei = true;
            for (int q = 0; q < k; q++) frei &= laenge(s.licht[size_t(k)] - s.licht[size_t(q)]) > 3.9f - n * .05f;
            if (spielerzahl() == 1)  // allein soll es wenigstens ein Stück Weg sein
                for (auto& p : sp) frei &= !p.aktiv || laenge(p.pos - s.licht[size_t(k)]) > 5 - n * .1f;
            if (frei) break;
        }
    melde(EA::DsLicht, feldMitte());
}
void Welt::dsStarten() {
    scheibe = Drehscheibe{};
    spiel.runde = 1, spiel.t = 0;
    scheibe.kommt = 6 * TAKT;
    dsLichter();
}
// Runde 1: alles eine Richtung, 2: gegeneinander, 3: gegeneinander und wechselnd
void Welt::dsDreht() {
    auto& s = scheibe;
    const float b = DREHT[int(stufe)] * std::max(.7f, 1 - .08f * s.versuch) * (spielerzahl() == 1 ? 1.15f : 1.f);
    if (spiel.runde == 3 && !s.fertig) {
        if (--s.wechsel == 70) melde(EA::DsWechsel, feldMitte());
        if (s.wechsel <= 0) s.wechsel = 8 * TAKT, s.richtung = -s.richtung;
    }
    const float r = s.richtung, aus = s.fertig ? 0 : 1;
    const float will[2] = {b * r * aus * (spiel.runde > 1 ? 1.1f : 1.f), b * r * aus * (spiel.runde > 1 ? -1.7f : 1.f)};
    for (int k = 0; k < 2; k++) {
        s.v[k] += (will[k] - s.v[k]) * .035f;
        s.winkel[k] = std::fmod(s.winkel[k] + s.v[k] * DT, 6.2831853f);
    }
    for (auto& p : sp) {
        if (!p.aktiv || p.z == SZ::Luft || p.y > .05f) continue;  // wer springt, wird nicht mitgenommen
        const float w_ = s.v[laenge(p.pos - feldMitte()) < DS_INNEN] * DT;
        p.pos = p.pos + dsTraegt(p.pos) * DT;
        p.blick = norm(V2{p.blick.x + p.blick.z * w_, p.blick.z - p.blick.x * w_});
        dsRand(p.pos, .45f);
    }
}
void Welt::dsKaputt(Rollfass& f, int wer) {
    if (f.z != 2) return;
    f.z = 0;
    if (wer >= 0) gutschrift(wer, 4);
    melde(EA::DsKrach, f.pos, float(wer));
}
void Welt::dsFaesser() {
    auto& s = scheibe;
    const int st = int(stufe);
    if (--s.kommt <= 0 && !s.fertig) {
        for (auto& f : s.fass) {
            if (f.z) continue;
            // rollt dicht an einem Licht vorbei, sonst stört es niemanden
            const size_t welches = size_t(zufall.n() % uint32_t(std::max(1, s.lichter)));
            const V2 ziel = s.licht[welches] + V2{zufall.f(-1, 1), zufall.f(-1, 1)};
            const float a = zufall.f(0, 6.283f);
            f = Rollfass{};
            f.z = 1;
            f.r = {sinus(a), kosinus(a)};
            const V2 o = ziel - feldMitte();  // von dort, wo die Bahn den Rand schneidet
            const float b = punkt(o, f.r), rand = DS_RADIUS + .8f;
            f.pos = ziel - f.r * (b + std::sqrt(std::max(0.f, b * b - punkt(o, o) + rand * rand)));
            melde(EA::DsFass, f.pos);
            break;
        }
        s.kommt = int(KOMMT[st] * zufall.f(.8f, 1.2f)) * 8 / (7 + spielerzahl());
    }
    for (auto& f : s.fass) {
        if (!f.z) continue;
        f.t++;
        if (f.z == 1) {
            if (f.t >= ANSAGE) f.z = 2, f.t = 0;
            continue;
        }
        const float v = ROLLT[st] * DT;
        f.pos = f.pos + f.r * v, f.weg += v;
        if (laenge(f.pos - feldMitte()) > DS_RADIUS + 1.2f && f.weg > 3) {
            f.z = 0;
            continue;
        }
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase) continue;
            const V2 d = f.pos - p.pos;
            const float l = laenge(d);
            const bool haut = (p.z == SZ::Angriff || p.z == SZ::Spezial || p.z == SZ::Stoss) && p.t < 16;
            if ((haut && l < 2.3f && (p.z == SZ::Spezial || punkt(norm(d), p.blick) > .2f)) || kegelt(p, l)) {
                dsKaputt(f, i);
                break;
            }
            if (l > NAH[st] || p.y > HOCH[st] || p.schutz > 0 || p.z == SZ::Rolle) continue;
            if (p.z == SZ::Schild || p.z == SZ::Kuppel) {  // am Schild zerplatzt es
                dsKaputt(f, i);
                break;
            }
            const V2 quer{f.r.z, -f.r.x};
            p.schub = f.r * 7.f + quer * (punkt(d, quer) > 0 ? -5.f : 5.f);
            p.schutz = 55, p.rennt = false, p.ladung = 0;
            s.voll = std::max(0.f, s.voll - STOSS[st]);
            melde(EA::DsBums, p.pos, float(i));
        }
        for (auto& g : gs)
            if (g.lebt && g.art != GA::Feind && f.z == 2 && laenge(g.pos - f.pos) < 1.f) g.lebt = false, dsKaputt(f, g.besitzer);
    }
    for (size_t n = 0, viele = ereignisse.size(); n < viele; n++)
        if (const Ereignis e = ereignisse[n]; e.art == EA::Sprungschlag)
            for (auto& f : s.fass)
                if (laenge(f.pos - e.pos) < e.wert + .5f) dsKaputt(f, -1);
}
bool Welt::dsSpiel() {
    auto& s = scheibe;
    dsDreht();
    if (s.fertig) return ++s.fertig < FERTIG;
    dsFaesser();
    if (s.pause > 0) {
        if (--s.pause == 0) dsLichter();
        return true;
    }
    s.uhr++;
    // Jeder Held zählt für ein Licht, das nächste freie
    int voll = 0;
    s.besetzt.fill(-1);
    for (int k = 0; k < s.lichter; k++) {
        float nah = DS_LICHT;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].z != SZ::Blase && std::find(s.besetzt.begin(), s.besetzt.end(), i) == s.besetzt.end())
                if (const float l = laenge(sp[i].pos - s.licht[size_t(k)]); l < nah) nah = l, s.besetzt[size_t(k)] = i;
        voll += s.besetzt[size_t(k)] >= 0;
    }
    const float teil = float(voll) / std::max(1, s.lichter);
    s.voll += voll ? teil * teil / (DAUER[int(stufe)] * TAKT) : stufe == Stufe::Leicht ? 0.f : -.06f * DT;
    s.voll = std::max(0.f, s.voll);
    if (s.voll >= 1) {
        s.ton++, s.toeneAlle++;
        for (int i : s.besetzt)
            if (i >= 0) gutschrift(i, 5);
        teamPunkte += anteil(Art::Knochling);
        melde(EA::DsTon, feldMitte(), float(s.toeneAlle), El::Kein, {float(s.lichter), 0});
        s.pause = PAUSE;
        if (s.ton < dsToene()) return true;
        s.ton = 0, s.uhr = 0;
        if (letzteRunde(3)) {
            s.fertig = 1, s.voll = 1;
            for (auto& f : s.fass) dsKaputt(f, -1), f.z = 0;
            melde(EA::DsFertig, feldMitte());
            return true;
        }
        spiel.runde++, s.wechsel = 7 * TAKT, s.pause = 100;
        melde(EA::DsRunde, feldMitte(), float(spiel.runde));
        return true;
    }
    if (const int z = dsZeit(); z > 0) {
        if (s.uhr == z - 10 * TAKT) melde(EA::DsKnapp, feldMitte());
        if (s.uhr >= z) {  // die Feder ist abgelaufen: aufziehen, die Runde beginnt noch einmal, etwas ruhiger
            s.uhr = 0, s.versuch += mitgemacht(), s.toeneAlle -= s.ton, s.ton = 0, s.pause = 100, s.voll = 0;
            melde(EA::DsNochmal, feldMitte(), float(s.versuch));
        }
    }
    return true;
}
// Sucht sich ein Licht, das kein anderer schneller erreicht, läuft gegen die Drehung an und springt über Fässer
bool Welt::dsComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& s = scheibe;
    if (spiel.art != SA::Scheibe || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig) return true;
    int meins = -1;
    std::array<bool, MAX_SPIELER> weg{}, vergeben{};
    for (int n = 0; n < s.lichter; n++) {  // immer das kürzeste Paar aus Held und Licht zuerst
        float nah = 1e9f;
        int wer = -1, wo = -1;
        for (int h = 0; h < MAX_SPIELER; h++)
            for (int k = 0; k < s.lichter; k++)
                if (sp[h].aktiv && sp[h].z != SZ::Blase && !weg[size_t(h)] && !vergeben[size_t(k)])
                    if (const float l = laenge(sp[h].pos - s.licht[size_t(k)]) - (s.besetzt[size_t(k)] == h ? 1.f : 0.f); l < nah)
                        nah = l, wer = h, wo = k;
        if (wer < 0) break;
        weg[size_t(wer)] = vergeben[size_t(wo)] = true;
        if (wer == i) meins = wo;
    }
    const uint32_t wuerfel = (uint32_t(takt / 40) * 2654435761u ^ uint32_t(i + 1) * 40503u) % 100;
    const bool wach = wuerfel < uint32_t(35 + 60 * koennen);
    if (meins >= 0) {
        const V2 d = s.licht[size_t(meins)] - p.pos;
        const V2 lauf = (laenge(d) > (p.laeuft ? .15f : .5f) ? norm(d) * std::min(1.f, laenge(d) * .9f) : V2{}) - dsTraegt(p.pos) * (.12f + .1f * koennen);
        e.weg = laenge(lauf) > 1 ? norm(lauf) : lauf;
    }
    e.hoch = p.z == SZ::Luft && p.vy > 0;  // festhalten springt höher
    for (auto& f : s.fass) {
        if (f.z != 2 || !wach || p.z != SZ::Frei) continue;
        const V2 d = p.pos - f.pos;
        const float vorn = punkt(d, f.r), quer = std::fabs(d.x * f.r.z - d.z * f.r.x);
        if (quer > 1.2f || vorn < 0 || vorn > ROLLT[int(stufe)] * .27f) continue;
        e.hoch = true;
    }
    return true;
}
}  // namespace sim
