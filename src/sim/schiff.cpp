// 5-4 „Schiffsfahrt": Alle sind Mannschaft auf einem Schiff, das von selbst durch die Bucht fährt. Hinten das Steuerrad, in der Mitte je eine
// Kanone nach oben und nach unten, vorn die Kugelkiste. Die Plätze sind frei, jeder darf jederzeit wechseln. Felsen und Staubkanonen schlagen
// Lecks, das Wasser steigt, geflickt wird mit A. Am Ende jeder Strecke wartet eine Festung. Weh tut hier nichts.
// Das Schiff steht fest in der Platzmitte. Alles andere zieht vorbei: Orte der Dinge gelten in der Bucht, sfDort rechnet sie um
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int FERTIG = 230, PAUSE = 120, LADE = 26, FLICKT = 15, KLOPFT = 3;
constexpr float DREHT = 1.3f, ROHR_WEIT = .75f;  // so schnell und so weit dreht sich das Rohr
constexpr float TEMPO[STUFEN] = {2.3f, 2.7f, 3.1f, 3.5f}, LENKT = 2.7f, STEIGT[STUFEN] = {.018f, .027f, .034f, .042f}, SCHUSS = 15;
constexpr int ZIELT[STUFEN] = {int(2.1f * TAKT), int(1.7f * TAKT), int(1.4f * TAKT), int(1.15f * TAKT)};
constexpr int LAEDT[STUFEN] = {int(10.5f * TAKT), int(8 * TAKT), int(6.4f * TAKT), int(5.4f * TAKT)};
constexpr V2 AUSGUCK[4] = {{-2, -.6f}, {3.4f, .8f}, {-3, .9f}, {3.6f, -1}};
float dicke(int art) { return art == SF_FELS ? 1.1f : art == SF_TURM ? 1.15f : art == SF_FASS ? .7f : 2; }
}  // namespace
bool Welt::sfLaeuft() const { return spiel.art == SA::Schiff && kampf >= 0 && !gewonnen; }
V2 Welt::sfOrt(V2 o) const { return feldMitte() + o; }
V2 Welt::sfDort(const SfDing& d) const { return {d.o.x - schiff.fahrt, d.o.z - schiff.z}; }
int Welt::sfPlatz(int i) const {  // 0 Steuerrad, 1 und 2 Kanonen, 3 Kugelkiste
    if (!sfLaeuft() || schiff.fertig) return -1;
    int b = -1;
    float nah = 1.05f;
    for (int k = 0; k < 4; k++)
        if (const float d = laenge(sp[i].pos - sfOrt(SF_PLATZ[k])); d < nah) nah = d, b = k;
    return b;
}
int Welt::sfLeckBei(int i) const {
    int b = -1;
    float nah = 2.1f;
    if (sfLaeuft())
        for (size_t k = 0; k < schiff.leck.size(); k++)
            if (const float d = laenge(sp[i].pos - sfOrt(schiff.leck[k].o)); d < nah) nah = d, b = int(k);
    return b;
}
void Welt::sfRand(V2& p, float r) const {
    for (auto& k : plan.kampf) {
        if (k.spiel != SA::Schiff) continue;
        const float x = p.x - k.f.a.x;
        if (!sfLaeuft() || schiff.fertig >= SF_LAND) {
            if (k.f.drin(p, -1) && x > SF_UFER - r && x < SF_LANG - SF_UFER + r) p.x = k.f.a.x + (x < SF_LANG / 2 ? SF_UFER - r : SF_LANG - SF_UFER + r);
            continue;
        }
        const V2 m = k.f.mitte();  // an Deck: vorn wird es schmaler
        p.x = std::clamp(p.x, m.x - SF_HX + r, m.x + SF_HX - r);
        const float spitz = std::clamp((p.x - m.x - SF_HX + 3) / 3, 0.f, 1.f), hz = SF_HZ * (1 - .45f * spitz * spitz);
        p.z = std::clamp(p.z, m.z - hz + r, m.z + hz - r);
        if (const V2 d = p - (m + SF_MAST); laenge(d) < .4f + r) p = m + SF_MAST + (laenge(d) > .01f ? norm(d) : V2{0, 1}) * (.4f + r);
    }
}
void Welt::sfStarten() {
    schiff = Schiffsfahrt{};
    spiel.runde = std::min(haltepunkt, SF_RUNDEN - 1) + 1;
    sfStrecke();
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) sp[i].pos = sfOrt(AUSGUCK[nr++]), sp[i].y = sp[i].vy = 0, sp[i].schub = {};
}
void Welt::sfStrecke() {
    auto& s = schiff;
    const int st = int(stufe), r = spiel.runde, milder = std::min(s.versuch, 3);
    s.fahrt = 0, s.z = s.vz = 0, s.wasser = 0, s.voll = 0, s.festung = 0;
    s.dinge.clear(), s.leck.clear(), s.kugel.clear(), s.schuss.clear();
    s.traegt.fill(0), s.ruht.fill(0), s.laed = {2, 2}, s.rohr = {};
    float seite = zufall.n() % 2 ? 1.f : -1.f;
    // Runde 1: Felsen abwechselnd links und rechts. Der erste muss ganz vorbei sein, ehe der Bug am zweiten ist, und dazwischen braucht das
    // Schiff Platz zum Hinüberlenken, bei mehr Tempo mehr. Zu mehreren liegen auf jeder Seite zwei hintereinander, allein ist mehr Luft
    const bool allein = spielerzahl() == 1;
    const float je = r == 1 ? 2 * SF_HX + 1.6f * dicke(SF_FELS) + TEMPO[st] * (allein ? 2.1f : 1.5f) + float(milder) : 11.5f - .8f * float(st) + 1.6f * float(milder);
    int nr = 0;
    for (float x = 15; x < SF_STRECKE - 8; x += r == 1 ? je * zufall.f(1, 1.08f) + (allein ? 0.f : 6) : je * zufall.f(.9f, 1.12f), nr++) {
        auto lege = [&](int art, float dx, float z) {
            SfDing d;
            d.art = art, d.o = {x + dx, z}, d.leben = 1, d.t = int(zufall.n() % 60), d.laedt = 60 + int(zufall.n() % 90);
            s.dinge.push_back(d);
        };
        if (nr % 2 == 0 || r == 1) {
            const float z = r == 1 ? zufall.f(2.6f, 3.3f) : zufall.f(2.2f, 3.2f);
            lege(SF_FELS, 0, seite * z);
            if (r == 1 && !allein && x + 6 < SF_STRECKE - 8) lege(SF_FELS, 6, seite * z);
            if (zufall.n() % 2) lege(SF_FASS, 1, -seite * 2.4f);
        }
        if (nr % 2 || r > 1) lege(SF_TURM, je * .45f, (zufall.n() % 2 ? 1.f : -1.f) * 7.6f);
        if (nr % 3 == 2) lege(SF_FASS, je * .5f, seite * 1.5f);
        seite = -seite;
    }
}
void Welt::sfLeck(V2 o) {
    auto& s = schiff;
    const int n = spielerzahl();
    if (int(s.leck.size()) >= (n == 1 || s.uhr > 150 * TAKT ? 2 : 2 + n / 2)) return;
    o = {std::clamp(o.x, -5.2f, 4.6f), std::clamp(o.z, -1.7f, 1.7f)};
    for (int v = 0; v < 8; v++) {  // nicht auf einem Platz und nicht auf einem anderen Leck
        bool frei = laenge(o - SF_MAST) > 1.2f;
        for (V2 k : SF_PLATZ) frei &= laenge(o - k) > 1.3f;
        for (auto& k : s.leck) frei &= laenge(o - k.o) > 1.4f;
        if (frei) break;
        o = {zufall.f(-4.6f, 4.4f), zufall.f(-1.6f, 1.6f)};
    }
    SfLeck q;
    q.o = o;
    s.leck.push_back(q);
    melde(EA::SfLeck, sfOrt(o), float(s.leck.size()));
}
// Wahr: A hat hier schon gewirkt. Steuerrad und Kanonen nimmt man mit Y oder A ein und bleibt sitzen, bis man B oder Y drückt.
// Am Rad lenkt der Stick hoch und runter, an der Kanone dreht er das Rohr, A schießt
bool Welt::sfHeld(int i, Eingabe& e, bool neuA, bool neuY, bool neuB) {
    auto& s = schiff;
    auto& p = sp[i];
    const size_t n = size_t(i);
    int& post = s.posten[n];
    s.lenkt[n] = 0, s.ruht[n] = std::max(0, s.ruht[n] - 1);
    if (s.fertig || s.pause || s.voll || wellenPause > 0 || p.z == SZ::Blase) return post = -1, true;
    const int platz = sfPlatz(i);
    if ((platz == 1 || platz == 2) && s.traegt[n] && s.laed[size_t(platz - 1)] < SF_VOLL) {
        s.traegt[n] = 0, s.ruht[n] = 20, s.laed[size_t(platz - 1)]++, gutschrift(i, 1);
        melde(EA::SfLaedt, sfOrt(SF_PLATZ[platz]), float(i), El::Kein, {float(platz - 1), float(s.laed[size_t(platz - 1)])});
    }
    if (post >= 0 && (p.z != SZ::Frei || laenge(p.pos - sfOrt(SF_PLATZ[post])) > .6f)) post = -1;  // inzwischen woanders: Niemand wird an den Platz zurückgezogen
    if (post >= 0) {
        if (neuY || neuB) return post = -1, e.weg = {}, true;  // aufstehen
        p.pos = sfOrt(SF_PLATZ[post]), p.schub = {};
        if (post == 0) {
            if (std::fabs(e.weg.z) > .35f) s.lenkt[n] = e.weg.z > 0 ? 1 : -1;
            p.blick = {1, 0};
        } else {
            float& a = s.rohr[size_t(post - 1)];
            if (std::fabs(e.weg.x) > .25f) a = std::clamp(a + e.weg.x * DREHT * DT, -ROHR_WEIT, ROHR_WEIT);
            p.blick = {sinus(a), (post == 2 ? 1.f : -1.f) * kosinus(a)};
        }
        e.weg = {}, e.renn = false;
        if (neuA && post > 0) sfFeuer(i, post);
        return true;
    }
    if (platz >= 0 && platz < 3 && p.z == SZ::Frei && (neuY || (neuA && sfLeckBei(i) < 0)) && blaseBei(i) < 0 && dingBei(i) < 0) {
        int wer = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != i && sp[k].aktiv && s.posten[size_t(k)] == platz) wer = k;
        if (wer < 0 || (sp[wer].computer && !p.computer)) {  // ein Computerfreund macht sofort Platz
            if (wer >= 0) s.posten[size_t(wer)] = -1;
            post = platz, p.pos = sfOrt(SF_PLATZ[platz]), p.schub = {}, e.weg = {};
            melde(EA::SfPosten, p.pos, float(i), El::Kein, {float(platz), 0});
            return true;
        }
    }
    if (platz == 3 && !s.traegt[n] && !s.ruht[n]) s.traegt[n] = 1, s.ruht[n] = 20, melde(EA::SfNimmt, p.pos, float(i));
    if (!neuA) return true;
    if (const int k = sfLeckBei(i); k >= 0) {
        if (s.klopft[n] > takt - FLICKT) return true;
        s.klopft[n] = takt;
        auto& q = s.leck[size_t(k)];
        const V2 o = sfOrt(q.o);
        if (laenge(o - p.pos) > .1f) p.blick = norm(o - p.pos);
        if (++q.schlaege < KLOPFT) return melde(EA::SfFlickt, o, float(i), El::Kein, {float(q.schlaege), 0}), true;
        gutschrift(i, 3), teamPunkte += 1;
        s.leck.erase(s.leck.begin() + k);
        melde(EA::SfDicht, o, float(i), El::Kein, {float(s.leck.size()), 0});
        return true;
    }
    if (std::any_of(s.leck.begin(), s.leck.end(), [&](auto& q) { return laenge(p.pos - sfOrt(q.o)) < 3.6f; })) return melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_NAEHER), 1}), true;
    return melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(s.traegt[n] ? WK_KUGEL : WK_PLATZ), 0}), true;
}
void Welt::sfFeuer(int i, int post) {
    auto& s = schiff;
    const size_t k = size_t(post - 1);
    if (s.kuehlt[k]) return;
    if (!s.laed[k]) return s.kuehlt[k] = 14, melde(EA::SfLeer, sfOrt(SF_PLATZ[post]), float(i));
    s.laed[k]--, s.kuehlt[k] = LADE;
    const V2 d{sinus(s.rohr[k]), (k ? 1.f : -1.f) * kosinus(s.rohr[k])};
    SfKugel q;
    q.o = SF_PLATZ[post] + d, q.v = d * SCHUSS, q.wer = i;
    s.kugel.push_back(q);
    melde(EA::SfSchuss, sfOrt(q.o), float(i), El::Kein, {float(k), 0});
}
bool Welt::sfSpiel() {
    auto& s = schiff;
    const V2 m = feldMitte();
    const int st = int(stufe), n = spielerzahl();
    if (s.fertig || s.pause > 0) {  // die besiegte Festung zerfällt noch, die letzten Kugeln fliegen aus
        for (auto& d : s.dinge) d.fort += d.weg, d.ruckt = std::max(0, d.ruckt - 1);
        for (auto& q : s.kugel) q.o = q.o + q.v * DT, q.t++;
        std::erase_if(s.kugel, [](auto& q) { return q.t > 70; });
    }
    if (s.fertig) {
        if (++s.fertig == SF_LAND) {  // drüben an Land
            int nr = 0;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) sp[i].pos = {m.x + SF_LANG / 2 - 2, m.z - 1.5f + 1.2f * float(nr++)}, sp[i].y = sp[i].vy = 0, sp[i].schub = {}, sp[i].blick = {1, 0};
        }
        return s.fertig < FERTIG;
    }
    if (s.pause > 0) {
        s.fahrt += TEMPO[st] * DT, s.z *= .98f;
        if (--s.pause == 0) sfStrecke(), melde(EA::SfRunde, m, float(spiel.runde));
        return true;
    }
    if (s.voll > 0) {  // alle Mann pumpen, dann noch einmal
        if (++s.voll > 130) s.versuch += mitgemacht(), sfStrecke(), melde(EA::SfNochmal, m, float(s.versuch));
        return true;
    }
    s.uhr++;
    for (int& k : s.kuehlt) k = std::max(0, k - 1);
    const bool zaeh = s.uhr > 150 * TAKT;  // es zieht sich: Die Kanonen laden selbst nach, und drüben wird seltener geschossen
    if ((n == 1 || stufe == Stufe::Leicht || zaeh) && s.uhr % (5 * TAKT) == 0)
        for (int& k : s.laed) k = std::max(k, std::min(2, k + 1));
    // Kurs
    int will = 0;
    for (int k : s.lenkt) will += k;
    s.vz += ((will > 0 ? LENKT : will < 0 ? -LENKT : 0) - s.vz) * (will ? .06f : .1f);
    s.z += s.vz * DT;
    if (std::fabs(s.z) > SF_FREI) s.z = std::clamp(s.z, -SF_FREI, SF_FREI), s.vz = 0;
    s.brems = std::max(0, s.brems - 1);
    if (!s.festung) s.fahrt += TEMPO[st] * (s.brems ? .35f : 1.f) * DT;
    if (!s.festung && s.fahrt >= SF_STRECKE) {  // die Festung am Ende
        s.festung = 1;
        std::erase_if(s.dinge, [](auto& d) { return d.art != SF_FESTUNG; });
        for (int k = 0; k < 2; k++) {
            if (spiel.runde < 3 && k != spiel.runde - 1) continue;
            SfDing d;
            d.art = SF_FESTUNG, d.leben = d.voll = std::max(2, 2 + (n + 1) / 2 + (st > 1) - (spiel.runde == 3) - std::min(s.versuch, 1) - zaeh), d.o = {s.fahrt + 12, k ? 8.4f : -8.4f}, d.t = k * 60;
            s.dinge.push_back(d);
            melde(EA::SfFestung, sfOrt(sfDort(d)), float(k));
        }
    }
    if (s.festung) s.festung++;
    // Was vorbeizieht
    for (auto& d : s.dinge) {
        d.t++;
        if (d.weg) {
            d.fort++;
            continue;
        }
        if (d.art == SF_FESTUNG) {  // pendelt vor der Kanone hin und her
            const float mitte = SF_PLATZ[d.o.z > 0 ? 2 : 1].x, soll = s.fahrt + mitte + 6.2f * sinus(float(d.t) * (.016f + .003f * float(st)));
            d.o.x += std::clamp(soll - d.o.x, -.12f, .12f);
        }
        const V2 o = sfDort(d);
        if ((d.art == SF_TURM || d.art == SF_FESTUNG) && std::fabs(o.x) < 12) {
            if (--d.laedt <= 0) {
                d.laedt = int(float(LAEDT[st]) * zufall.f(.85f, 1.15f) * (d.art == SF_FESTUNG ? .8f : 1.f) * (n == 1 || zaeh ? 1.5f : 1.f) * (1 + .15f * float(std::min(s.versuch, 3))));
                SfSchuss q;
                int wen = -1;
                for (int v = 0; v < 6 && wen < 0; v++)
                    if (const int k = int(zufall.n() % MAX_SPIELER); sp[k].aktiv) wen = k;
                q.ziel = wen >= 0 ? sp[wen].pos - m : V2{};
                q.ziel = {std::clamp(q.ziel.x + zufall.f(-.7f, .7f), -6.f, 5.4f), std::clamp(q.ziel.z + zufall.f(-.5f, .5f), -2.f, 2.f)};
                q.von = o, q.dauer = ZIELT[st];
                s.schuss.push_back(q);
                melde(EA::SfZielt, sfOrt(q.ziel), 0, El::Kein, sfOrt(o));
            }
        }
        if (d.art != SF_FELS && d.art != SF_FASS) continue;
        const float quer = std::fabs(o.z) - SF_HZ - dicke(d.art), vorn = SF_HX + dicke(d.art) * .6f;
        if (quer > (d.art == SF_FASS ? .5f : -.15f) || o.x > vorn || o.x < -SF_HX) continue;
        d.weg = true;
        if (d.art == SF_FASS) {
            teamPunkte += 2, s.schaetze++;
            melde(EA::SfSchatz, sfOrt(o), float(s.schaetze));
            continue;
        }
        s.brems = 70, s.stoesse++, s.vz = (o.z > 0 ? -1.f : 1.f) * 3;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].y < .3f) sp[i].schub = {5, zufall.f(-2, 2)}, sp[i].rennt = false;
        melde(EA::SfRumst, sfOrt(o), float(s.stoesse));
        sfLeck({std::clamp(o.x, -4.f, 4.f), o.z > 0 ? 1.6f : -1.6f});
    }
    std::erase_if(s.dinge, [&](auto& d) { return d.fort > 60 || d.o.x < s.fahrt - 26; });
    // Eigene Kugeln
    for (auto& q : s.kugel) {
        q.o = q.o + q.v * DT, q.t++;
        for (auto& d : s.dinge) {
            if (d.weg || q.t > 900 || d.art == SF_FASS) continue;
            const V2 o = sfDort(d);
            if (std::fabs(q.o.x - o.x) > dicke(d.art) + .35f || std::fabs(q.o.z - o.z) > .9f) continue;
            q.t = 999;
            if (d.art == SF_FELS) {  // auch Felsen lassen sich wegschießen
                d.weg = true, melde(EA::SfTrifft, sfOrt(o), float(q.wer), El::Kein, {float(d.art), 0});
                break;
            }
            d.ruckt = 14, gutschrift(q.wer, 3), teamPunkte += 1;
            melde(EA::SfTrifft, sfOrt(o), float(q.wer), El::Kein, {float(d.art), float(d.leben - 1)});
            if (--d.leben > 0) break;
            d.weg = true;
            melde(d.art == SF_FESTUNG ? EA::SfFestungWeg : EA::SfTurmWeg, sfOrt(o), float(q.wer));
            break;
        }
    }
    for (auto& d : s.dinge) d.ruckt = std::max(0, d.ruckt - 1);
    std::erase_if(s.kugel, [](auto& q) { return q.t > 70; });
    // Kugeln der Gegner
    for (auto& q : s.schuss) {
        if (++q.t != q.dauer) continue;
        const V2 o = sfOrt(q.ziel);
        melde(EA::SfEinschlag, o);
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[i];
            if (!p.aktiv || laenge(p.pos - o) > 1.45f) continue;
            if (p.z == SZ::Schild) {
                p.geblockt++, melde(EA::Block, p.pos + p.blick * .7f);
                continue;
            }
            p.schub = p.schub + norm(p.pos - o + V2{.01f, 0}) * 7.f, p.rennt = false;
            if (s.traegt[size_t(i)]) s.traegt[size_t(i)] = 0;
            melde(EA::SfPurzelt, p.pos, float(i));
        }
        sfLeck(q.ziel);
    }
    std::erase_if(s.schuss, [](auto& q) { return q.t > q.dauer; });
    // Wasser
    const float vor = s.wasser, mehr = STEIGT[st] * (.75f + .1f * float(n)) * (1 - .15f * float(std::min(s.versuch, 3))) * (helfer ? .7f : 1.f);
    s.wasser = std::clamp(s.wasser + (s.leck.empty() ? -.05f : mehr * float(s.leck.size())) * DT, 0.f, stufe == Stufe::Leicht ? .85f : 1.f);
    if (vor < .7f && s.wasser >= .7f) melde(EA::SfKnapp, m);
    if (s.wasser >= 1) {
        s.voll = 1, s.schuss.clear();
        melde(EA::SfVoll, m);
        return true;
    }
    if (s.festung < 60 || std::any_of(s.dinge.begin(), s.dinge.end(), [](auto& d) { return d.art == SF_FESTUNG && !d.weg; })) return true;
    s.versuch = 0, s.schuss.clear(), s.leck.clear();
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) gutschrift(i, 6);
    if (letzteRunde(SF_RUNDEN)) {
        s.fertig = 1;
        melde(EA::SfFertig, m, float(s.schaetze));
        return true;
    }
    haltepunkt = spiel.runde++, s.pause = PAUSE;
    melde(EA::SfGeschafft, m, float(spiel.runde - 1));
    return true;
}
float Welt::sfKurs() const {  // so quer sollte das Schiff liegen: um den nächsten Felsen herum, sonst zum Fass
    const auto& s = schiff;
    const SfDing *fels = nullptr, *fass = nullptr;
    for (auto& d : s.dinge) {
        const float x = d.o.x - s.fahrt;
        if (d.weg || x < -SF_HX - .2f || x > 17) continue;
        if (d.art == SF_FELS && (!fels || d.o.x < fels->o.x)) fels = &d;
        if (d.art == SF_FASS && x > SF_HX && (!fass || d.o.x < fass->o.x)) fass = &d;
    }
    const float weit = SF_HZ + dicke(SF_FELS) + .35f;
    if (fels) return std::clamp(fels->o.z > 0 ? fels->o.z - weit : fels->o.z + weit, -SF_FREI, SF_FREI);
    return fass ? std::clamp(fass->o.z, -2.f, 2.f) : 0;
}
// Die Plätze werden nach Dringlichkeit verteilt, immer an den Nächsten: Leck, Steuer, Kanone mit Ziel, Kugeln holen
bool Welt::sfComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = schiff;
    const auto& p = sp[i];
    if (!sfLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause || s.voll) return true;
    const V2 ich = p.pos - feldMitte();
    const uint32_t h = (uint32_t(s.uhr / 40) * 2654435761u + uint32_t(i + 5) * 40503u) >> 16;
    const bool wach = float(h % 100) < 45 + 60 * koennen;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - ich;
        if (laenge(d) <= reicht) return true;
        e.weg = norm(d) * (wach ? 1.f : .5f);
        if (const V2 a = SF_MAST - ich, quer{-e.weg.z, e.weg.x}; punkt(a, e.weg) > 0 && laenge(a) < 1.9f && std::fabs(punkt(a, norm(quer))) < 1) e.weg = norm(norm(d) + norm(quer) * (punkt(a, quer) > 0 ? -1.2f : 1.2f));
        if (laenge(ich - SF_PLATZ[0]) < 1.4f && std::fabs(e.weg.z) > std::fabs(e.weg.x)) e.weg = {1, 0};  // erst weg vom Steuerrad
        for (auto& q : s.schuss)  // am Rand des Kreises warten, bis es eingeschlagen hat
            if (const V2 d = ich - q.ziel; laenge(d) < 2.2f && float(q.t) > float(q.dauer) * (.75f - .5f * koennen) && punkt(e.weg, d) < 0) e.weg = {};
        return false;
    };
    for (auto& q : s.schuss)  // aus dem Kreis
        if (const V2 d = ich - q.ziel; laenge(d) < 1.75f && float(q.t) > float(q.dauer) * (.75f - .5f * koennen)) {
            const V2 weg = laenge(d) > .2f ? norm(d) : V2{1, 0};
            e.weg = std::fabs(ich.z + weg.z) > SF_HZ - .6f ? V2{weg.x >= 0 ? 1.f : -1.f, 0} : weg;
            return true;
        }
    struct Dienst {
        int art, nr;
        V2 o;
    };
    std::vector<Dienst> dienst;
    const auto mensch = [&](int post) {  // dort sitzt schon ein Mensch
        for (int k = 0; k < MAX_SPIELER; k++)
            if (sp[k].aktiv && !sp[k].computer && s.posten[size_t(k)] == post) return true;
        return false;
    };
    for (size_t k = 0; k < s.leck.size(); k++) dienst.push_back({0, int(k), s.leck[k].o});
    const float kurs = sfKurs();
    const bool lenkt = std::any_of(s.lenkt.begin(), s.lenkt.end(), [](int k) { return k != 0; });  // wer gerade lenkt, lenkt genau zu Ende
    if (std::fabs(kurs - s.z) > (lenkt ? .12f : .35f) && !mensch(0)) dienst.insert(dienst.begin() + (s.leck.empty() || s.wasser < .5f ? 0 : 1), {1, 0, SF_PLATZ[0]});
    std::array<bool, 2> braucht{};
    for (auto& d : s.dinge)
        if (!d.weg && (d.art == SF_TURM || d.art == SF_FESTUNG) && std::fabs(d.o.x - s.fahrt) < 14) braucht[d.o.z > 0 ? 1 : 0] = true;
    for (int k = 0; k < 2; k++)
        if (braucht[size_t(k)] && s.laed[size_t(k)] && !mensch(k + 1)) dienst.push_back({2, k, SF_PLATZ[k + 1]});
    for (int k = 0; k < 2; k++)
        if (s.laed[size_t(k)] < (braucht[size_t(k)] ? SF_VOLL : 2)) dienst.push_back({3, k, SF_PLATZ[3]});
    std::array<int, 4> hat{-1, -1, -1, -1};
    for (size_t q = 0; q < dienst.size(); q++) {
        int wer = -1;
        float nah = 1e9f;
        for (int k = 0; k < MAX_SPIELER; k++) {
            if (!sp[k].aktiv || sp[k].z == SZ::Blase || hat[size_t(k)] >= 0) continue;
            const V2 r = sfOrt(dienst[q].o) - sp[k].pos;  // wer schon dorthin läuft, behält den Dienst
            const float d = laenge(r) - (laenge(r) > .1f ? 2.5f * punkt(sp[k].blick, norm(r)) : 2.5f) - (dienst[q].art == 3 && s.traegt[size_t(k)] ? 9 : 0);
            if (d < nah) nah = d, wer = k;
        }
        if (wer >= 0) hat[size_t(wer)] = int(q);
    }
    const int sitzt = s.posten[size_t(i)];
    const bool los = (takt + i * 7) % 12 < 3;  // einmal drücken
    const Dienst* q = hat[size_t(i)] < 0 ? nullptr : &dienst[size_t(hat[size_t(i)])];
    const int will = !q ? -1 : q->art == 1 ? 0 : q->art == 2 ? q->nr + 1 : -1;
    if (sitzt >= 0 && sitzt != will) return e.hoch = los, true;  // aufstehen, anderswo wird er gebraucht
    if (!q) return lauf(AUSGUCK[i], .5f), true;
    const bool tippt = (takt + i * 5) % int(30 - 12 * koennen) < 3;
    if (q->art == 0) {
        if (lauf(q->o, 1.1f)) e.angriff = tippt;
    } else if (will >= 0 && sitzt != will) {
        if (lauf(q->o, .8f)) e.angriff = los;  // Platz nehmen
    } else if (q->art == 1) {
        if (wach && std::fabs(kurs - s.z) > .1f) e.weg = {0, kurs > s.z ? 1.f : -1.f};
    } else if (q->art == 2) {
        const SfDing* ziel = nullptr;
        float a = 0;
        for (auto& d : s.dinge) {
            if (d.weg || (d.art != SF_TURM && d.art != SF_FESTUNG) || (d.o.z > 0) != (q->nr == 1)) continue;
            const V2 o = sfDort(d);
            const float quer = std::fabs(o.z) - std::fabs(q->o.z) - 1, x = o.x - (d.art == SF_FESTUNG ? 0 : TEMPO[int(stufe)] * quer / SCHUSS);
            const float w2 = arctan2(x - q->o.x, std::fabs(o.z) - std::fabs(q->o.z));
            if (std::fabs(w2) <= ROHR_WEIT && (!ziel || std::fabs(w2 - s.rohr[size_t(q->nr)]) < std::fabs(a - s.rohr[size_t(q->nr)]))) ziel = &d, a = w2;
        }
        if (!ziel) return true;
        const float ab = a - s.rohr[size_t(q->nr)];
        if (std::fabs(ab) > .04f) e.weg = {ab > 0 ? 1.f : -1.f, 0};
        if (std::fabs(ab) < .05f + .08f * (1 - koennen)) e.angriff = wach && takt % 8 < 3;
    } else if (s.traegt[size_t(i)])
        lauf(SF_PLATZ[q->nr + 1], .6f);
    else
        lauf(SF_PLATZ[3], .6f);
    return true;
}
}  // namespace sim
