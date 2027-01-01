// 5-3 „Leuchtfeuer": Oben auf dem Leuchtturm steht die Lampe, um sie herum läuft ein Kranz mit Griffen. Wer drehen will, nimmt
// mit Y einen Platz, drückt den Stick dorthin, wo der Strahl hin soll, und geht mit dem Kranz herum. Mehrere drücken zusammen oder
// gegeneinander, das Bild zeigt bei jedem einen Pfeil. Im Strahl zerfallen Staubschiffe, und
// Fischerboote fahren nur, solange sie Licht haben: Sie wollen heim. Die Lampe frisst Glühmuscheln, die am Rand der Plattform wachsen, die
// holen die anderen. Kommt ein Staubschiff an, pustet es die Linse voll Staub, dann hilft nur Wischen mit A. Weh tut hier nichts. Orte von
// der Lampe aus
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
    s.glut = 1, s.dreht = 0, s.zug = {}, s.staub = s.daheim = s.gepustet = s.uhr = 0;
    s.soll = std::max(2, 2 + spiel.runde / 2 + (spielerzahl() > 2) - std::min(1, s.versuch / 2));
    s.kommt = 2 * TAKT, s.bootIn = TAKT, s.muschelIn = 3 * TAKT;
}
// Wahr: A hat hier schon gewirkt
bool Welt::lfHeld(int i, Eingabe& e, bool neuA, bool neuY, bool neuB) {
    auto& s = feuer;
    auto& p = sp[i];
    const size_t n = size_t(i);
    bool& hier = s.sitzt[n];
    s.wischt[n] = std::max(0, s.wischt[n] - 1);
    auto steht = [&] { hier = false, s.zug[n] = {}; };
    if (s.fertig || s.pause || wellenPause > 0 || p.z == SZ::Blase) return steht(), false;
    const V2 ich = p.pos - feldMitte();
    const float l = laenge(ich);
    const bool amKranz = l > 1.4f && l < LF_KRANZ + 1.35f && p.z == SZ::Frei;
    if (hier) {
        if (neuY || neuB || p.z != SZ::Frei || l > LF_KRANZ + 1.7f) return steht(), e.weg = {}, false;  // aufstehen, oder er ist längst woanders
        s.zug[n] = e.weg, e.weg = {}, p.schub = {};
    } else if (amKranz && !s.traegt[n] && blaseBei(i) < 0 && (neuY || (neuA && !s.staub)) && !(p.computer && s.sitzen())) {
        if (!p.computer)  // Computerfreunde stehen auf, damit sie nie gegen einen Menschen drücken
            for (int k = 0; k < MAX_SPIELER; k++)
                if (sp[k].computer) s.sitzt[size_t(k)] = false, s.zug[size_t(k)] = {};
        hier = true, s.zug[n] = {}, e.weg = {}, p.schub = {};
        melde(EA::LfPosten, p.pos, float(i));
        return true;
    }
    if (neuA && l < LF_KRANZ + 1.4f && !s.wischt[n] && s.staub > 0) {
        s.wischt[n] = 14, s.staub--, gutschrift(i, 1);
        p.blick = norm(V2{} - ich);
        melde(s.staub ? EA::LfWischt : EA::LfBlank, lfOrt({0, 0}), float(i), El::Kein, {float(s.staub), 0});
        return true;
    }
    return hier || (s.staub > 0 && l < LF_KRANZ + 1.4f);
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
    // Der Kranz: Das Licht dreht dorthin, wohin alle zusammen drücken, und wer sitzt, geht mit herum
    V2 summe;
    int drueckt = 0;
    s.gegen = false;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const size_t k = size_t(i);
        if (!sp[i].aktiv) s.sitzt[k] = false, s.zug[k] = {};
        if (!s.sitzt[k] || laenge(s.zug[k]) <= .4f) continue;
        const V2 hin = norm(s.zug[k]);
        for (int j = 0; j < i; j++)
            if (const auto& z = s.zug[size_t(j)]; s.sitzt[size_t(j)] && laenge(z) > .4f && punkt(norm(z), hin) < -.4f) s.gegen = true;
        summe = summe + hin, drueckt++;
    }
    s.leer = s.sitzen() ? 0 : s.leer + 1;
    float will = 0;
    if (const float stark = laenge(summe); stark > .35f) {  // einig geht es schnell, zu zweit noch etwas schneller
        const float hoechst = LF_DREH * std::min(1.f, stark / float(drueckt)) * (1 + .15f * float(drueckt - 1));
        will = std::clamp(diff(winkelVon(summe), s.winkel) * 5, -hoechst, hoechst);
    }
    s.dreht += (will - s.dreht) * (std::fabs(will) > std::fabs(s.dreht) ? .12f : .3f);
    s.winkel = std::fmod(s.winkel + s.dreht * DT, ZWEI_PI);
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!s.sitzt[size_t(i)]) continue;
        auto& p = sp[i];
        const V2 ich = p.pos - m;
        const float l = std::max(.1f, laenge(ich)), a = winkelVon(ich) + s.dreht * DT, r = l + std::clamp(LF_KRANZ - l, -.12f, .12f);  // die Hände bleiben am Griff
        p.pos = m + V2{kosinus(a), sinus(a)} * r;
        p.blick = norm(m - p.pos);
    }
    // Glut. Je mehr mitspielen, desto hungriger die Lampe, damit es für alle zu tun gibt
    const bool vor = s.glut > .25f;
    s.glut = std::max(0.f, s.glut - DT / GLUT[st] * (1 + .15f * float(n - 1)) * (1 - .12f * float(std::min(s.versuch, 3))));
    if (vor && s.glut <= .25f) melde(EA::LfDunkel, m);
    if (s.glut < .3f && std::none_of(s.muschel.begin(), s.muschel.end(), [](auto& q) { return q.da; }))  // wer Licht braucht, wartet nicht lange auf eine Muschel
        s.muschelIn = std::min(s.muschelIn, TAKT / 2);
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
                if (s.sitzt[size_t(i)]) gutschrift(i, 2);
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
    const bool sitzt = s.sitzt[size_t(i)], einerSitzt = s.sitzen() > 0;
    if (s.staub > 0) {
        if (sitzt || lauf({}, LF_KRANZ + .8f)) e.angriff = (takt + i * 7) % int(30 - 12 * koennen) < 3;
        return true;
    }
    int nr = 0, viele = 0;  // der Letzte in der Reihe ist der Sammler
    for (int k = 0; k < MAX_SPIELER; k++)
        if (sp[k].aktiv) viele++, nr += k < i;
    const bool sammelt = viele > 1 ? (nr == viele - 1 && s.glut < .8f) || s.glut < .2f : s.glut < .3f + .1f * koennen;  // in der Not holt jeder
    float nah = 1e9f;
    V2 wo;
    for (auto& q : s.muschel)
        if (q.da)
            if (const float d = laenge(q.o - ich); d < nah) nah = d, wo = q.o;
    auto steh = [&] {  // warten, wo die Muscheln wachsen
        if (nah < 1e8f && s.glut < .9f) lauf(wo, .5f);
        else lauf(norm(ich) * (LF_TURM - 1.4f), .5f);
        return true;
    };
    if (sammelt) {
        if (nah < 1e8f) {
            if (sitzt) e.hoch = (takt + i * 7) % 10 < 3;  // erst aufstehen
            else lauf(wo, .5f);
            return true;
        }
        if (viele > 1 && !sitzt && einerSitzt) return steh();
    }
    if (!sitzt) {  // an den Kranz geht, wenn keiner dreht, der erste Computerfreund, der nicht gerade sammelt
        if (einerSitzt) return steh();
        int erster = -1, reihe = 0;
        for (int k = 0; k < MAX_SPIELER && erster < 0; k++)
            if (sp[k].aktiv) {
                if ((sp[k].computer || !p.computer) && sp[k].z != SZ::Blase && !s.traegt[size_t(k)] && !(viele > 1 && reihe == viele - 1 && s.glut < .8f && nah < 1e8f)) erster = k;
                reihe++;
            }
        if (erster >= 0 && erster != i && s.leer < 3 * TAKT) return steh();  // rührt sich der nicht, geht ein anderer
        if (laenge(ich) > LF_KRANZ + 1.1f || laenge(ich) < 1.6f) lauf(norm(ich) * LF_KRANZ, .3f);
        else e.hilf = (takt + i * 7) % 10 < 3;
        return true;
    }
    float ziel = s.winkel, dringend = -1e9f;
    for (auto& q : s.schiff) {
        if (q.z != 1) continue;
        const float weit = laenge(q.o), quer = std::fabs(diff(winkelVon(q.o), s.winkel));
        const float d = q.boot ? 6 - quer * 1.2f : (weit < 6 + 7 * koennen ? 22 - weit : 9 - weit * .3f) - quer * 1.5f + (q.licht > 4 ? 4 : 0);
        if (d > dringend) dringend = d, ziel = winkelVon(q.o);
    }
    if (!wach && std::fabs(diff(ziel, s.winkel)) < .3f) return true;
    e.weg = {kosinus(ziel), sinus(ziel)};
    return true;
}
}  // namespace sim
