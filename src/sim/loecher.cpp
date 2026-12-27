// S-3 „Kobolde im Loch": ein riesiger runder Käse mit neun Löchern. Kobolde schauen kurz heraus, wer schnell ist, haut ihnen den
// Staub herunter. Ab Runde 2 schaut manchmal ein Huhn heraus: nicht hauen, sonst gackert es, und alle tauchen ab. In Runde 3 kommt
// der Dicke dazu, zu zweit platzt sein Staub sofort, allein braucht es drei Hiebe. Weh tut hier nichts
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int RUEHRT[STUFEN] = {34, 26, 20, 15}, SCHAUT[STUFEN] = {190, 128, 96, 74}, KOMMT[STUFEN] = {74, 54, 44, 36};
constexpr int ZEIT[STUFEN] = {0, 42, 36, 31}, FERTIG = 170, PAUSE = 110, RUHE = 110, ZUSAMMEN = 60;
bool Welt::loLaeuft() const { return spiel.art == SA::Loecher && kampf >= 0 && !gewonnen; }
V2 Welt::loOrt(int k) const { return feldMitte() + V2{float(k % 3 - 1), float(k / 3 - 1)} * LO_ABSTAND; }
int Welt::loZeit() const { return frist() ? 0 : ZEIT[int(stufe)] * TAKT * (4 + std::min(loecher.versuch, 6) + (helfer ? 1 : 0)) / 4; }
void Welt::loRand(V2& p, float r) const {
    if (plan.kampf.empty() || plan.kampf[0].spiel != SA::Loecher) return;
    const V2 m = plan.kampf[0].f.mitte();
    for (int k = 0; k < LOECHER; k++) {  // niemand fällt hinein
        const V2 o = m + V2{float(k % 3 - 1), float(k / 3 - 1)} * LO_ABSTAND, d = p - o;
        if (const float l = laenge(d), weit = LO_R - .15f + r; l < weit) p = l > 1e-3f ? o + d * (weit / l) : o + V2{0, weit};
    }
    const V2 o = p - m;
    if (const float l = laenge(o); l > LO_RADIUS - r) p = m + o * ((LO_RADIUS - r) / l);
}
void Welt::loStarten() {
    loecher = Loecher{};
    spiel.runde = haltepunkt + 1;
    loRunde();
}
void Welt::loRunde() {
    auto& s = loecher;
    const int n = spielerzahl();
    for (auto& l : s.loch)
        if (l.z) l.z = 4, l.t = 0;
    s.hat = 0, s.uhr = 0, s.ruhe = 0, s.kommt = 40;
    s.soll = (spiel.runde == 1 ? 8 : 12) + (n - 1) * (spiel.runde == 1 ? 4 : 5);
}
void Welt::loHieb(int k, int wer) {
    auto& s = loecher;
    auto& l = s.loch[size_t(k)];
    if (l.z != 2 || wer < 0 || takt - l.hieb[size_t(wer)] < 18) return;
    l.hieb[size_t(wer)] = takt;
    if (l.art == 1) {  // Gack!
        l.z = 4, l.t = 0, s.ruhe = RUHE;
        if (stufe != Stufe::Leicht) s.hat = std::max(0, s.hat - 1);
        for (auto& q : s.loch)
            if (q.z == 1 || q.z == 2) q.z = 4, q.t = 0;
        melde(EA::LoHuhn, loOrt(k), float(wer));
        return;
    }
    int andere = 0;
    for (int i = 0; i < MAX_SPIELER; i++) andere += i != wer && takt - l.hieb[size_t(i)] < ZUSAMMEN;
    l.leben -= andere ? 3 : 1;
    if (l.leben > 0) {
        l.dauer = std::max(l.dauer, l.t + 70);  // er taumelt, da bleibt Zeit für den nächsten Hieb
        melde(EA::LoHalb, loOrt(k), float(wer), El::Kein, {float(l.leben), 0});
        return;
    }
    l.z = 3, l.t = 0, s.hat += l.art == 2 ? 2 : 1;
    gutschrift(wer, l.art == 2 ? 6 : 3);
    teamPunkte += l.art == 2 ? 4 : 2;
    melde(EA::LoTreffer, loOrt(k), float(wer), El::Kein, {float(l.art), l.art == 2 && andere ? 1.f : 0.f});
}
bool Welt::loSpiel() {
    auto& s = loecher;
    const int st = int(stufe), n = spielerzahl();
    for (int k = 0; k < LOECHER; k++) {
        auto& l = s.loch[size_t(k)];
        if (!l.z) continue;
        l.t++;
        if (l.z == 1 && l.t >= RUEHRT[st])
            l.z = 2, l.t = 0, melde(EA::LoRaus, loOrt(k), float(k), El::Kein, {float(l.art), 0});
        else if (l.z == 2 && l.t >= l.dauer) {
            l.z = 4, l.t = 0;
            if (l.art != 1) melde(EA::LoAetsch, loOrt(k), float(k));
        } else if ((l.z == 3 && l.t > 44) || (l.z == 4 && l.t > 16))
            l = Loch{};
    }
    if (s.fertig) return ++s.fertig < FERTIG;
    if (s.pause > 0) {
        if (--s.pause == 0) loRunde(), melde(EA::LoRunde, feldMitte(), float(spiel.runde));
        return true;
    }
    // Hiebe: was gerade ausholt und dicht genug dran ist. Pfeile und Zauber zählen auch
    for (int k = 0; k < LOECHER; k++) {
        const V2 o = loOrt(k);
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase) continue;
            const V2 d = o - p.pos;
            const float l = laenge(d);
            if ((p.z == SZ::Angriff || p.z == SZ::Spezial || p.z == SZ::Stoss) && p.t < 16 && l < 2.6f && (p.z == SZ::Spezial || l < 1.2f || punkt(norm(d), p.blick) > .45f)) loHieb(k, i);
            if (kegelt(p, l)) loHieb(k, i);
        }
        for (int i = 0; i < MAX_SPIELER; i++) {  // ausgeholt, und keiner war da
            const auto& p = sp[size_t(i)];
            if (!p.aktiv || p.z != SZ::Angriff || p.t != 15 || p.held == Held::Magier || p.held == Held::Schuetze || s.loch[size_t(k)].z) continue;
            const V2 d = o - p.pos;
            if (laenge(d) < 2 && punkt(norm(d), p.blick) > .6f && std::all_of(s.loch.begin(), s.loch.end(), [&](auto& l) { return takt - l.hieb[size_t(i)] > 20; })) melde(EA::LoLeer, o, float(i));
        }
        for (auto& g : gs)
            if (g.lebt && g.art != GA::Feind && s.loch[size_t(k)].z == 2 && laenge(g.pos - o) < .9f) loHieb(k, g.besitzer), g.lebt = false;
    }
    for (size_t q = 0, viele = ereignisse.size(); q < viele; q++)
        if (const Ereignis e = ereignisse[q]; e.art == EA::Sprungschlag)
            for (int k = 0; k < LOECHER; k++)
                if (laenge(loOrt(k) - e.pos) < e.wert + .6f)
                    for (int i = 0, wer = -1; i < MAX_SPIELER && wer < 0; i++)
                        if (sp[i].aktiv && laenge(sp[i].pos - e.pos) < .8f) wer = i, loHieb(k, i);
    if (s.hat >= s.soll) {
        s.hat = s.soll;
        for (auto& l : s.loch)
            if (l.z == 1 || l.z == 2) l.z = 4, l.t = 0;
        if (letzteRunde(3)) {
            s.fertig = 1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) gutschrift(i, 10);
            melde(EA::LoFertig, feldMitte());
            return true;
        }
        haltepunkt = spiel.runde++, s.pause = PAUSE;
        return true;
    }
    s.uhr++;
    if (const int z = loZeit(); z > 0) {
        if (s.uhr == z - 10 * TAKT) melde(EA::LoKnapp, feldMitte());
        if (s.uhr >= z) {
            s.versuch += mitgemacht(), spiel.t = 0, loRunde(), s.pause = 0, s.kommt = 100;
            melde(EA::LoNochmal, feldMitte(), float(s.versuch));
            return true;
        }
    }
    // Wer kommt als Nächstes heraus?
    if (s.ruhe > 0) return s.ruhe--, true;
    int draussen = 0, huehner = 0, dicke = 0;
    for (auto& l : s.loch)
        if (l.z == 1 || l.z == 2) draussen += l.art != 1, huehner += l.art == 1, dicke += l.art == 2;
    if (!draussen) s.kommt = std::min(s.kommt, 14);
    if (--s.kommt > 0 || draussen > n + (spiel.runde > 2)) return true;
    s.kommt = int(float(KOMMT[st]) * zufall.f(.7f, 1.3f) * (1 + .12f * float(std::min(s.versuch, 4)))) * 4 / (3 + n);
    std::array<int, LOECHER> frei;
    int m = 0;
    for (int k = 0; k < LOECHER; k++)
        if (!s.loch[size_t(k)].z && k != s.letzt) frei[size_t(m++)] = k;
    if (!m) return true;
    const int k = frei[zufall.n() % uint32_t(m)];
    Loch l;
    const uint32_t wurf = zufall.n() % 100;
    l.z = 1, l.art = spiel.runde > 1 && !huehner && wurf < 24 ? 1 : spiel.runde > 2 && !dicke && wurf > 70 ? 2 : 0;
    l.leben = l.art == 2 ? 3 : 1;
    l.dauer = int(float(SCHAUT[st]) * (l.art == 2 ? 1.9f : l.art == 1 ? 1.1f : 1.f) * (spiel.runde == 1 ? 1.15f : 1.f) * (1 + .15f * float(std::min(s.versuch, 4))) * (n == 1 ? 1.15f : 1.f));
    s.loch[size_t(k)] = l, s.letzt = k;
    return true;
}
// Immer das kürzeste Paar aus Held und Loch zuerst, zum Dicken gehen zwei. An den Löchern vorbei
bool Welt::loComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& s = loecher;
    if (!loLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause) return true;
    std::array<int, MAX_SPIELER> ziel{-1, -1, -1, -1};
    std::array<int, LOECHER> hin{};
    for (int n = 0; n < MAX_SPIELER; n++) {
        float nah = 1e9f;
        int wer = -1, wo = -1;
        for (int h = 0; h < MAX_SPIELER; h++)
            for (int k = 0; k < LOECHER; k++) {
                const auto& l = s.loch[size_t(k)];
                if (!sp[h].aktiv || sp[h].z == SZ::Blase || ziel[size_t(h)] >= 0 || (l.z != 1 && l.z != 2) || hin[size_t(k)] >= (l.art == 2 ? 2 : 1)) continue;
                if (l.art == 1 && l.z == 2) continue;
                if (const float d = laenge(sp[h].pos - loOrt(k)) + (l.z == 1 ? 1.f : 0.f); d < nah) nah = d, wer = h, wo = k;
            }
        if (wer < 0) break;
        ziel[size_t(wer)] = wo, hin[size_t(wo)]++;
    }
    const int z = ziel[size_t(i)];
    if (z < 0) return true;
    const auto& l = s.loch[size_t(z)];
    const V2 d = loOrt(z) - p.pos;
    const float weit = laenge(d);
    if (weit > 1.95f) {
        V2 lauf = norm(d);
        for (int k = 0; k < LOECHER; k++) {  // ein anderes Loch im Weg: seitlich daran vorbei
            const V2 o = loOrt(k) - p.pos;
            const float vorn = punkt(o, lauf), quer = lauf.x * o.z - lauf.z * o.x;
            if (k == z || vorn < 0 || vorn > 2.2f || std::fabs(quer) > LO_R + .5f) continue;
            const float seite = quer > 0 ? 1.f : -1.f;
            lauf = norm(lauf + V2{lauf.z, -lauf.x} * (seite * 1.1f));
        }
        e.weg = lauf;
    } else {
        e.weg = norm(d) * .3f;
        const int reagiert = int(6 + 22 * (1 - koennen)) + int((uint32_t(z * 7 + i) * 2654435761u >> 8) % 8);
        e.angriff = l.z == 2 && l.art != 1 && l.t > reagiert && takt % 12 < 6;
    }
    return true;
}
}  // namespace sim
