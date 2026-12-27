// 9-2 „Glühkinder": von der Seite gesehen. Links oben hüpfen sie aus dem Fenster, rechts wohnt Onkel Schirm. Jeder Held hält einen umgedrehten Pilzhut hoch und läuft nur nach
// links und rechts. Nach drei Hopsern landet ein Glühkind im Bett. Fällt es daneben, landet es weich im Moos und klettert zurück ins Fenster. Orte: x von der Platzmitte aus, y ist die Höhe
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float LAEUFT = 6.6f, FANG[STUFEN] = {1.5f, 1.3f, 1.15f, 1.0f}, FENSTER_X = -10.9f, FENSTER_Y = 8.6f, DICK_NAH = 1.7f;
constexpr int VIELE[STUFEN] = {5, 7, 9, 12}, ZUGLEICH[STUFEN] = {1, 2, 2, 3}, ABSTAND[STUFEN] = {135, 100, 84, 66}, MOOS = 46, PLATT = 70, HOPSER = 3, UMSONST = 4, HOPP = 22;
constexpr float ZEIT[STUFEN] = {1.12f, 1.f, .94f, .88f};
}  // namespace
bool Welt::gkLaeuft() const { return spiel.art == SA::Gluehkinder && kampf >= 0 && !gewonnen; }
float Welt::gkFang() const { return FANG[int(stufe)]; }
int Welt::gkSoll() const {  // so viele müssen in dieser Runde ins Bett
    const int n = (spielerzahl() < 2 ? VIELE[int(stufe)] * 3 / 5 : VIELE[int(stufe)]) + 2 * (spielerzahl() - 1) + 2 * (std::min(spiel.runde, 4) - 1);
    return spiel.runde == 3 ? n - 1 : n;  // dafür kommt zuletzt Dickerchen
}
void Welt::gkStarten() {
    const int fort = stube.gesehen;
    stube = Kinderstube{};
    stube.gesehen = fort;
    hopser.fliegt.fill(0);
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) stube.x[size_t(i)] = (float(nr++) - float(spielerzahl() - 1) / 2) * 3.6f;
    spiel.runde = std::min(haltepunkt, 2) + 1;
    gkRunde();
}
void Welt::gkRunde() {
    auto& s = stube;
    s.kind.clear(), s.imBett = s.moos = s.umsonst = 0, s.neu = 40, s.wurm = false;
    s.kind.resize(size_t(gkSoll()));
    if (spiel.runde == 3) s.kind.push_back({}), s.kind.back().dick = true;
    melde(EA::GkRunde, feldMitte(), float(spiel.runde), El::Kein, {float(s.kind.size()), 0});
}
void Welt::gkWirft(Gluehkind& k, float nach, bool bett) {
    k.z = GK_FLIEGT, k.t = 0, k.von = k.x, k.vonY = k.y, k.nach = nach, k.nachY = bett ? 2.6f : GK_HUT;
    const float weit = std::fabs(k.nach - k.von);
    k.hoch = k.hops ? 4.6f + zufall.f(0, 1.3f) - (k.dick ? 1.2f : 0.f) : .9f;
    k.dauer = int((k.hops ? 104 + k.hoch * 6 : 92 + weit * 4) * ZEIT[int(stufe)] * (k.dick ? 1.25f : 1.f));
}
bool Welt::gkSpiel() {
    auto& s = stube;
    s.t++;
    if (s.fertig) return ++s.fertig < GK_FERTIG;
    for (int i = 0; i < MAX_SPIELER; i++) s.platt[size_t(i)] = std::max(0, s.platt[size_t(i)] - 1), s.freut[size_t(i)] = std::max(0, s.freut[size_t(i)] - 1);
    const V2 m = feldMitte();
    int luft = 0, warten = 0, dick = -1;
    for (size_t k = 0; k < s.kind.size(); k++) {
        auto& q = s.kind[k];
        q.t++;
        if (q.z == GK_WARTET) {
            if (q.dick) dick = int(k);
            else warten++;
        }
        if (q.z == GK_MOOS) {
            luft++;
            if (q.t >= MOOS) q.z = GK_WARTET, q.t = q.hops = 0;
            continue;
        }
        if (q.z != GK_FLIEGT) continue;
        luft++;
        const float u = std::min(1.f, float(q.t) / float(q.dauer));
        q.x = q.von + (q.nach - q.von) * u, q.y = q.vonY + (q.nachY - q.vonY) * u + q.hoch * 4 * u * (1 - u);
        if (q.t < q.dauer) continue;
        const V2 o = m + V2{q.x, 0};
        if (q.hops >= HOPSER) {
            q.z = GK_BETT_, q.t = 0, s.imBett++;
            melde(EA::GkBett, o, float(s.imBett), El::Kein, {q.y, float(k)});
            continue;
        }
        int wer = -1, zwei = -1;
        float nah = gkFang() + (q.dick ? .5f : 0.f);
        const float weit = nah;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv && !s.platt[size_t(i)])
                if (const float l = std::fabs(s.x[size_t(i)] - q.x); l < nah) nah = l, wer = i;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (i != wer && sp[size_t(i)].aktiv && !s.platt[size_t(i)] && std::fabs(s.x[size_t(i)] - q.x) < std::max(weit, DICK_NAH)) zwei = i;
        if (wer >= 0 && q.dick && zwei < 0 && spielerzahl() > 1 && !s.wurm) {  // zu schwer für einen: Der Hut klappt um
            s.platt[size_t(wer)] = PLATT;
            melde(EA::GkZuDick, o, float(wer), El::Kein, {q.y, float(k)});
            wer = -1;
        }
        if (wer < 0) {
            q.z = GK_MOOS, q.t = 0, q.y = .35f, s.moos++;
            if (q.dick && !s.wurm && spielerzahl() > 1 && ++s.umsonst >= UMSONST) s.wurm = true, melde(EA::GkHilft, o);
            melde(EA::GkMoos, o, float(k), El::Kein, {q.y, float(k)});
            continue;
        }
        q.hops++, q.y = GK_HUT;
        s.freut[size_t(wer)] = 16, gutschrift(wer, 1);
        if (q.dick && zwei >= 0) s.freut[size_t(zwei)] = 16, gutschrift(zwei, 1);
        melde(EA::GkHops, o, float(wer), El::Kein, {q.y, float(k)});
        if (q.hops >= HOPSER && !nbMunter()) q.hops = HOPSER - 1;  // hilft gar keiner mit, hüpft es weiter, bis wieder jemand da ist
        if (q.hops >= HOPSER) gkWirft(q, GK_BETT, true);
        else gkWirft(q, q.hops == 1 ? zufall.f(-2.2f, 1.6f) : zufall.f(3.6f, 7.2f), false);
    }
    // Der Nächste hüpft aus dem Fenster
    if (s.neu) s.neu--;
    const int platz = spielerzahl() < 2 ? 1 : std::min(ZUGLEICH[int(stufe)] + (spielerzahl() - 1) + (spiel.runde > 1), 6);  // allein kommt eins nach dem anderen
    const int weniger = std::max(1, platz - s.moos / 6);  // purzeln viele daneben, kommen sie langsamer nach
    const bool nurDick = !warten && dick >= 0;
    if (!s.neu && (warten || nurDick) && luft < (nurDick ? 1 : weniger))
        for (size_t k = 0; k < s.kind.size(); k++) {
            auto& q = s.kind[k];
            if (q.z != GK_WARTET || q.dick != nurDick) continue;
            q.x = FENSTER_X, q.y = FENSTER_Y, q.hops = 0;
            gkWirft(q, zufall.f(-7.6f, -4.4f), false);
            s.neu = ABSTAND[int(stufe)];
            melde(EA::GkRaus, m + V2{q.x, 0}, float(k), El::Kein, {q.y, float(q.dick)});
            break;
        }
    if (s.imBett < int(s.kind.size())) return true;
    for (auto& p : sp)
        if (p.aktiv) p.leben = std::min(p.maxLeben, p.leben + 2);
    if (spiel.runde >= 3 && letzteRunde(3)) {
        s.fertig = 1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) gutschrift(i, 8);
        return melde(EA::GkFertig, m, 0), true;
    }
    haltepunkt = std::min(2, spiel.runde), spiel.runde++;
    gkRunde();
    return true;
}
bool Welt::gkHeld(int i, const Eingabe& e, bool neu) {
    auto& p = sp[size_t(i)];
    auto& s = stube;
    const size_t n = size_t(i);
    p.z = SZ::Frei, p.t = 0, p.schub = p.gleit = {}, p.vy = p.y = 0, p.laeuft = p.rennt = p.voll = p.halten = false, p.ladung = 0, p.schutz = 2, p.luft = 0;
    s.richtung[n] = 0;
    if (!s.fertig && !s.platt[n] && wellenPause <= 0 && std::fabs(e.weg.x) > .2f) {
        s.x[n] = std::clamp(s.x[n] + e.weg.x * LAEUFT * DT, -GK_HALB, GK_HALB);
        s.richtung[n] = e.weg.x > 0 ? 1 : -1, p.laeuft = true;
    }
    p.pos = feldMitte() + V2{s.x[n], 0};
    s.steht[n] = s.richtung[n] ? 0 : s.steht[n] + 1;
    if (s.richtung[n]) p.blick = norm({float(s.richtung[n]), .25f});
    else if (s.steht[n] > 20 || s.t < 2) p.blick = {0, 1};  // erst wer wirklich stehen bleibt, schaut nach vorn
    if (neu && !s.platt[n] && !s.hopp[n] && wellenPause <= 0) s.hopp[n] = HOPP, melde(EA::BuHopp, p.pos, float(i));
    if (s.hopp[n]) s.hopp[n]--, p.y = .45f * sinus(3.1416f * float(s.hopp[n]) / HOPP);
    return true;
}
bool Welt::gkComputer(int i, float koennen, Eingabe& e) const {
    if (!gkLaeuft()) return false;
    const auto& s = stube;
    const size_t n = size_t(i);
    e = Eingabe{};
    if (s.fertig || s.platt[n] || wellenPause > 0) return true;
    // Wer zuerst landet, wird zuerst verteilt. Jeder bekommt den, der am nächsten steht. Dickerchen braucht zwei
    std::vector<int> dran;
    for (size_t k = 0; k < s.kind.size(); k++)
        if (s.kind[k].z == GK_FLIEGT && s.kind[k].hops < HOPSER) dran.push_back(int(k));
    auto rest = [&](int k) { return s.kind[size_t(k)].dauer - s.kind[size_t(k)].t; };
    std::sort(dran.begin(), dran.end(), [&](int a, int b) { return rest(a) != rest(b) ? rest(a) < rest(b) : a < b; });
    std::array<bool, 4> weg{};
    int meins = -1, wieVielter = 0;
    for (int k : dran)
        for (int z = 0; z < (s.kind[size_t(k)].dick ? 2 : 1); z++) {
            int wer = -1;
            float nah = 1e9f;
            for (int o = 0; o < MAX_SPIELER; o++)
                if (sp[size_t(o)].aktiv && !weg[size_t(o)] && !s.platt[size_t(o)])
                    if (const float d = s.kind[size_t(k)].nach - s.x[size_t(o)], l = std::fabs(d); l < nah && (o == i || sp[size_t(o)].computer || l < FANG[int(stufe)] || (l < 4.5f && s.richtung[size_t(o)] * d > 0))) nah = l, wer = o;  // auf einen Menschen zählt er nur, wenn der schon da ist oder hinläuft
            if (wer < 0) break;
            weg[size_t(wer)] = true;
            if (wer == i) meins = k, wieVielter = z;
        }
    float hin;
    if (meins >= 0) {
        const auto& q = s.kind[size_t(meins)];
        const uint32_t h = (uint32_t(meins * 131 + q.hops * 57 + i * 977 + s.t / 600) * 2654435761u) >> 16;
        hin = q.nach + (float(h % 100) / 50 - 1) * (1.05f - koennen) * 2.1f;  // schätzt sich manchmal daneben
        if (q.dick) hin = q.nach + (wieVielter ? .8f : -.8f);
        else if (float(q.t) / float(q.dauer) > .72f) hin += (q.nach - hin) * koennen;  // kurz vorher sieht er es genauer
    } else {  // sonst dorthin, wo gleich jemand gebraucht wird
        int nr = 0, alle = 0;
        for (int o = 0; o < MAX_SPIELER; o++)
            if (sp[size_t(o)].aktiv) nr += o < i, alle++;
        hin = alle == 1 ? -6.f : -6.f + 11.5f * float(nr) / float(alle - 1);
    }
    if (const float d = hin - s.x[n]; std::fabs(d) > .18f) e.weg = {std::clamp(d * 1.6f, -1.f, 1.f), 0};
    return true;
}
}  // namespace sim
