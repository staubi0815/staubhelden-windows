// 5-3 „Leuchtfeuer": Oben auf dem Leuchtturm steht die Lampe, um sie herum läuft ein Kranz mit Griffen. Wer daran steht und zur Seite läuft,
// schiebt ihn und dreht den Strahl, zwei schieben schneller, gegeneinander geht nichts. Im Strahl zerfallen Staubschiffe, und Fischerboote
// fahren nur, solange sie Licht haben: Sie wollen heim. Die Lampe frisst Glühmuscheln, die am Rand der Plattform wachsen. Kommt ein
// Staubschiff an, pustet es die Linse voll Staub, dann hilft nur Wischen mit A. Weh tut hier nichts. Orte von der Lampe aus
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
namespace {
constexpr int FERTIG = 200, PAUSE = 130, LICHT_BRAUCHT[STUFEN] = {34, 40, 45, 50}, DARF[STUFEN] = {0, 5, 4, 3}, WISCHEN = 5;
constexpr int KOMMT[STUFEN] = {int(5.4f * TAKT), int(4.4f * TAKT), int(4.f * TAKT), int(3.6f * TAKT)};
constexpr float TEMPO[STUFEN] = {.95f, 1.1f, 1.22f, 1.35f}, GLUT[STUFEN] = {46, 38, 32, 27}, KAI = LF_TURM + 1.1f, BOOT = 2.1f, ZWEI_PI = 6.2831853f, INSEL = .66f;
float diff(float a, float b) {  // kürzester Weg von b nach a
    float d = std::fmod(a - b, ZWEI_PI);
    return d > ZWEI_PI / 2 ? d - ZWEI_PI : d < -ZWEI_PI / 2 ? d + ZWEI_PI : d;
}
float winkelVon(V2 o) { return arctan2(o.z, o.x); }
}  // namespace
bool Welt::lfLaeuft() const { return spiel.art == SA::Feuer && kampf >= 0 && !gewonnen; }
V2 Welt::lfOrt(V2 o) const { return feldMitte() + o; }
int Welt::lfDarf() const { return DARF[int(stufe)] ? DARF[int(stufe)] + std::min(feuer.versuch, 4) + (helfer ? 1 : 0) + (spielerzahl() == 1) : 0; }
bool Welt::lfImLicht(V2 o, float plus) const {  // je näher an der Lampe, desto breiter gilt der Winkel, damit der Strahl überall gleich dick wirkt
    if (feuer.staub > 0 || feuer.glut <= 0) return false;
    return std::fabs(diff(winkelVon(o), feuer.winkel)) < LF_BREIT + .55f / std::max(3.f, laenge(o)) + plus;
}
void Welt::lfRand(V2& p, float r) const {  // die Plattform ist rund, in der Mitte steht die Lampe
    for (auto& k : plan.kampf) {
        if (k.spiel != SA::Feuer || !k.f.drin(p)) continue;
        const V2 m = k.f.mitte(), d = p - m;
        const float l = laenge(d);
        if (l > LF_TURM - r) {
            if (!lfLaeuft() && d.x < -2) {  // der Steg von links. Wer daneben ankommt, rutscht an der Kante entlang hinein
                const float z = std::clamp(p.z, m.z - 1.7f + r, m.z + 1.7f - r), ab = z - p.z;
                if (std::fabs(ab) > .12f && p.x < k.f.a.x + .6f) p.x = k.f.a.x, p.z += ab > 0 ? .12f : -.12f;
                else p.z = z;
            } else p = m + d * ((LF_TURM - r) / l);
        }
        if (l < 1.25f + r) p = m + (l > .01f ? norm(d) : V2{0, 1}) * (1.25f + r);
    }
}
void Welt::lfStarten() {
    feuer = Feuer{};
    spiel.runde = std::min(haltepunkt, LF_RUNDEN - 1) + 1;
    feuer.winkel = -ZWEI_PI / 4;
    lfRunde();
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) sp[i].pos = lfOrt(V2{kosinus(i * 1.6f + .8f), sinus(i * 1.6f + .8f)} * (LF_KRANZ + 1.2f)), sp[i].y = sp[i].vy = 0, sp[i].schub = {};
}
void Welt::lfRunde() {
    auto& s = feuer;
    s.schiff = {}, s.muschel = {}, s.traegt.fill(0), s.wischt.fill(0);
    s.glut = 1, s.dreht = 0, s.staub = s.daheim = s.gepustet = s.uhr = 0;
    s.soll = std::max(2, 2 + spiel.runde / 2 + (spielerzahl() > 2) - std::min(1, s.versuch / 2));
    s.kommt = 2 * TAKT, s.bootIn = TAKT, s.muschelIn = 3 * TAKT;
}
// Wahr: A hat hier schon gewirkt
bool Welt::lfHeld(int i, const Eingabe& e, bool neuA) {
    auto& s = feuer;
    auto& p = sp[i];
    const size_t n = size_t(i);
    const int schob = std::exchange(s.schiebt[n], 0);
    s.wischt[n] = std::max(0, s.wischt[n] - 1);
    if (s.fertig || s.pause || wellenPause > 0 || p.z == SZ::Blase) return false;
    const V2 ich = p.pos - feldMitte();
    const float l = laenge(ich);
    if (l > 1.4f && l < LF_KRANZ + 1.35f && p.z == SZ::Frei && !s.traegt[n]) {  // am Kranz: Wie sehr läuft er rundherum?
        const V2 rum{-ich.z / l, ich.x / l};
        const float quer = punkt(e.weg, rum);
        if (std::fabs(quer) > .45f || quer * float(schob) > .15f) s.schiebt[n] = quer > 0 ? 1 : -1;
        if (s.schiebt[n]) p.pos = p.pos + ich * ((LF_KRANZ - l) / l * .16f);  // die Hände bleiben am Griff
    }
    if (neuA && l < LF_KRANZ + 1.4f && !s.wischt[n] && s.staub > 0) {
        s.wischt[n] = 14, s.staub--, gutschrift(i, 1);
        p.blick = norm(V2{} - ich);
        melde(s.staub ? EA::LfWischt : EA::LfBlank, lfOrt({0, 0}), float(i), El::Kein, {float(s.staub), 0});
        return true;
    }
    return s.staub > 0 && l < LF_KRANZ + 1.4f;
}
bool Welt::lfSpiel() {
    auto& s = feuer;
    const V2 m = feldMitte();
    const int st = int(stufe), n = spielerzahl();
    if (s.fertig || s.pause > 0) {  // die letzten Staubschiffe zerfallen noch
        s.traegt.fill(0);
        for (auto& q : s.schiff)
            if (q.z > 1 && ++q.t > (q.z == 3 ? 90 : 45)) q.z = 0;
    }
    if (s.fertig) {
        s.winkel += .012f, s.glut = 1;
        return ++s.fertig < FERTIG;
    }
    if (s.pause > 0) {
        s.winkel += .012f;
        if (--s.pause == 0) lfRunde(), melde(EA::LfRunde, m, float(spiel.runde));
        return true;
    }
    s.uhr++;
    // Der Kranz: jeder schiebt mit, und alle, die am Griff bleiben, gehen mit herum
    int kraft = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) kraft += s.schiebt[size_t(i)];
    const float will = (kraft > 0 ? 1.f : kraft < 0 ? -1.f : 0.f) * (.55f + .28f * float(std::min(3, std::abs(kraft))));
    s.dreht += (will - s.dreht) * (kraft ? .09f : .16f);
    s.winkel = std::fmod(s.winkel + s.dreht * DT, ZWEI_PI);
    // Glut
    const bool vor = s.glut > .25f;
    s.glut = std::max(0.f, s.glut - DT / GLUT[st] * (1 - .12f * float(std::min(s.versuch, 3))));
    if (vor && s.glut <= .25f) melde(EA::LfDunkel, m);
    if (--s.muschelIn <= 0) {
        s.muschelIn = int(zufall.f(3.2f, 4.6f) * TAKT);
        for (auto& q : s.muschel)
            if (!q.da) {
                const float a = zufall.f(0, ZWEI_PI);
                q = LfMuschel{}, q.da = true, q.o = V2{kosinus(a), sinus(a)} * (LF_TURM - .9f);
                melde(EA::LfMuschelDa, lfOrt(q.o));
                break;
            }
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        const size_t k = size_t(i);
        if (!sp[i].aktiv || sp[i].z == SZ::Blase) continue;
        const V2 ich = sp[i].pos - m;
        if (!s.traegt[k]) {
            for (auto& q : s.muschel)
                if (q.da && laenge(q.o - ich) < 1.15f) {
                    q.da = false, s.traegt[k] = 1;
                    melde(EA::LfNimmt, sp[i].pos, float(i));
                    break;
                }
        } else if (laenge(ich) < 2.5f) {
            s.traegt[k] = 0, s.glut = std::min(1.f, s.glut + .55f), gutschrift(i, 3), teamPunkte += 1;
            melde(EA::LfFutter, m, float(i));
        }
    }
    for (auto& q : s.muschel) q.t += q.da;
    // Schiffe
    auto neu = [&](bool boot) {
        for (auto& q : s.schiff)
            if (!q.z) {
                q = LfSchiff{}, q.z = 1, q.boot = boot;
                float a = 0;
                for (int v = 0; v < 8; v++) {  // nicht dort, wo schon eines fährt
                    a = zufall.f(ZWEI_PI / 2 + INSEL, ZWEI_PI * 1.5f - INSEL);  // links liegt die Sandinsel
                    if (std::none_of(s.schiff.begin(), s.schiff.end(), [&](auto& x) { return x.z == 1 && &x != &q && std::fabs(diff(winkelVon(x.o), a)) < .55f; })) break;
                }
                q.o = V2{kosinus(a) * LF_WEIT, sinus(a) * LF_WEIT * (sinus(a) > 0 ? .53f : .62f)};  // das Bild ist breiter als hoch, und unten stehen die Spielerfelder
                melde(boot ? EA::LfBoot : EA::LfSchiff, lfOrt(q.o));
                return;
            }
    };
    int boote = 0, schiffe = 0;
    for (auto& q : s.schiff) boote += q.z == 1 && q.boot, schiffe += q.z == 1 && !q.boot;
    if (--s.bootIn <= 0 && boote < (n > 2 ? 2 : 1) && s.daheim + boote < s.soll) neu(true), s.bootIn = 4 * TAKT;
    if (--s.kommt <= 0) {
        s.kommt = int(float(KOMMT[st]) * zufall.f(.8f, 1.2f) * (1.3f - .12f * float(spiel.runde) - .03f * float(n)) * (1 + .15f * float(std::min(s.versuch, 4))));
        if (schiffe < 1 + spiel.runde + (st > 1)) neu(false);
    }
    for (auto& q : s.schiff) {
        if (!q.z) continue;
        q.t++;
        if (q.z >= 2) {
            if (q.t > (q.z == 3 ? 90 : 45)) q = LfSchiff{};
            continue;
        }
        const bool hell = lfImLicht(q.o, q.boot ? .1f : 0);
        const V2 hin = V2{} - norm(q.o);
        q.licht = hell ? q.licht + 1 : std::max(0, q.licht - (q.boot ? 3 : 1));
        if (q.boot) {
            if (hell) q.o = q.o + hin * (BOOT * std::min(1.f, float(q.licht) / 20) * DT);
        } else
            q.o = q.o + hin * (TEMPO[st] * (hell ? .35f : 1.f) * DT);
        if (!q.boot && q.licht > LICHT_BRAUCHT[st]) {
            q.z = 2, q.t = 0, teamPunkte += 1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && s.schiebt[size_t(i)]) gutschrift(i, 2);
            melde(EA::LfTrifft, lfOrt(q.o));
        } else if (laenge(q.o) < KAI) {
            q.t = 0;
            if (q.boot) {
                q.z = 3, s.daheim++, s.alle++, teamPunkte += 4;
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (sp[i].aktiv) gutschrift(i, 3);
                melde(EA::LfDaheim, lfOrt(q.o), float(std::max(0, s.soll - s.daheim)));
            } else {
                q.z = 4, s.staub = WISCHEN + n / 2, s.gepustet++;
                melde(EA::LfPustet, lfOrt(q.o), float(s.gepustet));
                if (const int d = lfDarf(); d && s.gepustet >= d) {
                    s.versuch += mitgemacht(), lfRunde();
                    melde(EA::LfNochmal, m, float(s.versuch));
                    return true;
                }
            }
        }
    }
    if (s.daheim < s.soll) return true;
    s.versuch = 0, s.staub = 0;
    for (auto& q : s.schiff)
        if (q.z == 1) q.z = 2, q.t = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) gutschrift(i, 6);
    if (letzteRunde(LF_RUNDEN)) {
        s.fertig = 1;
        melde(EA::LfFertig, m, float(s.alle));
        return true;
    }
    haltepunkt = spiel.runde++, s.pause = PAUSE;
    melde(EA::LfGeschafft, m, float(spiel.runde - 1));
    return true;
}
// Alle einigen sich auf dasselbe Ziel: das nächste Staubschiff, sonst das Boot. Einer holt Muscheln, sobald die Lampe hungrig wird
bool Welt::lfComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = feuer;
    const auto& p = sp[i];
    if (!lfLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause) return true;
    const V2 ich = p.pos - feldMitte();
    const float l = std::max(.1f, laenge(ich));
    const uint32_t h = (uint32_t(s.uhr / 40) * 2654435761u + uint32_t(i + 7) * 40503u) >> 16;
    const bool wach = float(h % 100) < 45 + 60 * koennen;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - ich;
        if (laenge(d) <= reicht) return true;
        e.weg = norm(d) * (wach ? 1.f : .5f);
        if (laenge(ich) < 3 && punkt(e.weg, norm(V2{} - ich)) > .5f && laenge(hin) > 2) e.weg = norm(e.weg + V2{-ich.z, ich.x} * (.9f / l));  // um die Lampe herum
        return false;
    };
    if (s.traegt[size_t(i)]) return lauf({}, 1.f), true;
    if (s.staub > 0) {
        if (lauf({}, LF_KRANZ + .8f)) e.angriff = (takt + i * 7) % int(30 - 12 * koennen) < 3;
        return true;
    }
    int nr = 0, viele = 0;  // der Letzte in der Reihe ist der Sammler
    for (int k = 0; k < MAX_SPIELER; k++)
        if (sp[k].aktiv) viele++, nr += k < i;
    const bool sammelt = viele > 1 ? nr == viele - 1 && s.glut < .8f : s.glut < .3f + .1f * koennen;
    if (sammelt) {
        float nah = 1e9f;
        V2 wo;
        for (auto& q : s.muschel)
            if (q.da)
                if (const float d = laenge(q.o - ich); d < nah) nah = d, wo = q.o;
        if (nah < 1e8f) return lauf(wo, .5f), true;
        if (viele > 1) return lauf(norm(ich) * (LF_TURM - 1.4f), .5f), true;
    }
    float ziel = s.winkel, dringend = -1e9f;
    for (auto& q : s.schiff) {
        if (q.z != 1) continue;
        const float weit = laenge(q.o), quer = std::fabs(diff(winkelVon(q.o), s.winkel));
        const float d = q.boot ? 6 - quer * 1.2f : (weit < 6 + 7 * koennen ? 22 - weit : 9 - weit * .3f) - quer * 1.5f + (q.licht > 4 ? 4 : 0);
        if (d > dringend) dringend = d, ziel = winkelVon(q.o);
    }
    if (l > LF_KRANZ + 1.1f) return lauf(norm(ich) * LF_KRANZ, .3f), true;
    const float d = diff(ziel, s.winkel + s.dreht * .22f);
    if (std::fabs(d) < .05f) return true;
    if (!wach && std::fabs(d) < .3f) return true;
    const V2 rum = V2{-ich.z / l, ich.x / l} * (d > 0 ? 1.f : -1.f);
    e.weg = norm(rum + norm(ich) * ((LF_KRANZ - l) * .5f));
    if (std::fabs(d) < .2f) e.weg = e.weg * .6f;
    return true;
}
}  // namespace sim
