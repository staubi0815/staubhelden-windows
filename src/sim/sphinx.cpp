// 7-4 Das Gedächtnis der Sphinx: Mirabella hat ihr Rätsel vergessen. Wer auf der Platte vor ihr steht, hält ihre Tafel offen. Die anderen drehen mit Y die Säulen.
// Ist alles eingestellt, drückt der auf der Platte Y. Sie sagt nie „falsch", nur, wie viele stimmen. Ab der zweiten Runde schleichen kleine Mumien heran und verdrehen die Säulen
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int SAEULEN[STUFEN][3] = {{2, 3, 3}, {3, 4, 4}, {3, 4, 5}, {4, 5, 5}};
constexpr int OFFEN[STUFEN] = {600, 260, 190, 140}, ZU[STUFEN] = {40, 110, 170, 230};  // so lange bleibt die Tafel auf, so lange gähnt Mirabella
constexpr int DIEB[STUFEN] = {560, 400, 300, 230}, DREHT = 20, STIBITZT = 95, BEDENKT = 80, FERTIG = 230;
constexpr float DIEB_TEMPO = 2.3f;

bool Welt::sxLaeuft() const { return spiel.art == SA::Sphinx && kampf >= 0; }
bool Welt::sxTafelOffen() const { return sphinx.wer >= 0 && sphinx.offen > 20 && sphinx.phase == SX_RAET; }
V2 Welt::sxPlatte() const { return feldMitte() + V2{0, SX_PLATTE_Z}; }
V2 Welt::sxSaeule(int k) const {
    const int n = int(sphinx.ist.size());
    const float u = float(k) - float(n - 1) / 2;
    return feldMitte() + V2{u * 4.1f, SX_SAEULE_Z - .28f * u * u};
}
int Welt::sxBei(V2 p) const {
    int b = -1;
    float nah = SX_NAH;
    for (int k = 0; k < int(sphinx.ist.size()); k++)
        if (const float l = laenge(sxSaeule(k) - p); l < nah) nah = l, b = k;
    return b;
}
void Welt::sxRunde() {
    auto& s = sphinx;
    const int n = SAEULEN[int(stufe)][std::clamp(spiel.runde, 1, 3) - 1];
    s.soll.assign(size_t(n), 0), s.ist.assign(size_t(n), 0), s.ruck.assign(size_t(n), 0);
    for (int k = 0; k < n; k++) {
        s.soll[size_t(k)] = int(zufall.n() % uint32_t(SX_ZEICHEN));
        s.ist[size_t(k)] = (s.soll[size_t(k)] + 1 + int(zufall.n() % uint32_t(SX_ZEICHEN - 1))) % SX_ZEICHEN;
    }
    s.dieb = {}, s.phase = SX_KOMMT, s.t = s.tafel = s.offen = s.versuch = s.leer = s.beste = 0, s.ungeduld = s.ungeduld > SX_GEDULD ? SX_GEDULD - 15 * TAKT : 0, s.wer = -1, s.diebIn = DIEB[int(stufe)];
}
void Welt::sxStarten() {
    sphinx = Sphinx{};
    spiel.runde = std::min(haltepunkt, 2) + 1;
    sxRunde();
}
void Welt::sxAntwort(int i) {
    auto& s = sphinx;
    s.richtig = 0;
    for (size_t k = 0; k < s.ist.size(); k++) s.richtig += s.ist[k] == s.soll[k];
    s.phase = SX_ANTWORT, s.t = 0;
    const bool alle = s.richtig == int(s.ist.size());
    if (alle) {
        teamPunkte += 2;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (sp[size_t(k)].aktiv) gutschrift(k, 4);
    } else
        s.versuch += mitgemacht();
    melde(alle ? EA::SxRichtig : EA::SxFast, sxPlatte(), float(s.richtig), El::Kein, {float(i), float(s.ist.size())});
}
bool Welt::sxHeld(int i, bool neuA, bool neuY) {  // wahr: Y ist verbraucht
    auto& s = sphinx;
    auto& p = sp[size_t(i)];
    if (s.phase != SX_RAET || p.z == SZ::Blase) return true;
    if (neuA)  // ein Schlag in die Nähe, und der kleine Dieb kugelt davon
        for (auto& d : s.dieb)
            if (d.lebt && !d.weg && laenge(d.pos - p.pos) < 2.3f) d.weg = 1, gutschrift(i, 2), melde(EA::SxDiebWeg, d.pos, float(i));
    if (!neuY || p.y > .6f) return true;
    if (const int k = sxBei(p.pos); k >= 0) {
        if (s.ruck[size_t(k)] > DREHT / 2) return true;
        s.ist[size_t(k)] = (s.ist[size_t(k)] + 1) % SX_ZEICHEN, s.ruck[size_t(k)] = DREHT;
        melde(EA::SxDreht, sxSaeule(k), float(i), El::Kein, {float(k), float(s.ist[size_t(k)])});
    } else if (laenge(p.pos - sxPlatte()) < SX_PLATTE_R + .2f)
        sxAntwort(i);
    else if (blaseBei(i) < 0)
        melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_SAEULE), 0});
    return true;
}
bool Welt::sxSpiel() {
    auto& s = sphinx;
    const int st = int(stufe);
    const V2 o = feldMitte();
    s.t++;
    for (int& r : s.ruck) r = std::max(0, r - 1);
    for (int i = 0; i < MAX_SPIELER; i++)  // die Säulen sind aus Stein
        if (auto& p = sp[size_t(i)]; p.aktiv)
            for (int k = 0; k < int(s.ist.size()); k++)
                if (const V2 d = p.pos - sxSaeule(k); laenge(d) < 1.05f) p.pos = p.pos + (laenge(d) > .05f ? norm(d) : V2{0, 1}) * std::min(.14f, 1.05f - laenge(d));
    if (s.fertig) return ++s.fertig < FERTIG;
    if (s.phase == SX_KOMMT) {
        if (s.t > 60) s.phase = SX_RAET, s.t = 0;
        return true;
    }
    for (auto& d : s.dieb) {
        if (!d.lebt) continue;
        d.t++;
        if (d.weg) {
            if (++d.weg > 45) d.lebt = false;
            d.pos.z += 7 * DT;
            continue;
        }
        const V2 hin = sxSaeule(d.saeule) + V2{0, 1.3f} - d.pos;
        if (laenge(hin) > .2f) {
            d.pos = d.pos + norm(hin) * (DIEB_TEMPO * DT), d.dreht = 0;
            continue;
        }
        if (++d.dreht < STIBITZT || s.phase != SX_RAET) continue;
        d.dreht = 0;
        const size_t k = size_t(d.saeule);
        s.ist[k] = (s.ist[k] + 1) % SX_ZEICHEN, s.ruck[k] = DREHT;
        melde(EA::SxVerdreht, sxSaeule(d.saeule), float(d.saeule));
        d.saeule = int(zufall.n() % uint32_t(s.ist.size()));
    }
    if (s.phase == SX_ANTWORT) {
        if (s.t < BEDENKT) return true;
        if (s.richtig < int(s.ist.size())) return s.phase = SX_RAET, s.t = 0, true;
        if (letzteRunde(3)) {
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv) gutschrift(i, 8);
            teamPunkte += 2 * anteil(Art::Knochling);
            s.fertig = 1, s.dieb = {};
            return melde(EA::SxFertig, o), true;
        }
        haltepunkt = spiel.runde++;
        return sxRunde(), true;
    }
    // Die Tafel: offen, solange jemand auf der Platte steht. Zwischendurch muss sie gähnen
    const int vorher = s.wer;
    s.wer = -1;
    for (int i = 0; i < MAX_SPIELER && s.wer < 0; i++)
        if (const auto& p = sp[size_t(i)]; p.aktiv && p.z != SZ::Blase && laenge(p.pos - sxPlatte()) < SX_PLATTE_R + .1f) s.wer = i;
    s.leer = s.wer < 0 ? s.leer + 1 : 0;
    const bool gaehnt = s.tafel % (OFFEN[st] + ZU[st]) >= OFFEN[st];
    if (s.wer >= 0) s.tafel++;
    else if (s.leer > 60 && !gaehnt) s.tafel = 0;  // wer kurz wegläuft, fängt nicht jedes Mal von vorn an, aber das Gähnen umgeht er nicht
    else if (gaehnt) s.tafel++;
    const bool auf = s.wer >= 0 && !gaehnt;
    if (auf && s.offen == 0) melde(EA::SxTafel, sxPlatte(), float(s.wer));
    if (!auf && s.offen == 30) melde(EA::SxZu, sxPlatte(), vorher >= 0 && s.wer >= 0 ? 1.f : 0.f);
    s.offen = std::clamp(s.offen + (auf ? 2 : -2), 0, 30);
    int stimmt = 0;
    for (size_t k = 0; k < s.ist.size(); k++) stimmt += s.ist[k] == s.soll[k];
    s.ungeduld = stimmt > s.beste && s.ungeduld <= SX_GEDULD ? 0 : s.ungeduld + 1, s.beste = std::max(s.beste, stimmt);
    // Diebe: erst ab der zweiten Runde
    if (spiel.runde > 1 && --s.diebIn <= 0) {
        s.diebIn = DIEB[st];
        const int hoechstens = spiel.runde > 2 && spielerzahl() > 2 ? 2 : 1;
        if (std::count_if(s.dieb.begin(), s.dieb.end(), [](auto& d) { return d.lebt; }) < hoechstens)
            for (auto& d : s.dieb)
                if (!d.lebt) {
                    d = SxDieb{true, o + V2{(zufall.f(0, 1) - .5f) * 16, 8.2f}, int(zufall.n() % uint32_t(s.ist.size())), 0, 0, 0};
                    melde(EA::SxDieb, d.pos, float(d.saeule));
                    break;
                }
    }
    return true;
}
// Einer geht auf die Platte: am liebsten der Computerfreund, wenn der Mensch bei den Säulen ist. Die anderen drehen, jeder seine Säulen
bool Welt::sxComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = sphinx;
    const auto& p = sp[size_t(i)];
    if (!sxLaeuft() || p.z == SZ::Blase || einerInBlase()) return false;
    e = Eingabe{};
    if (s.fertig || s.phase != SX_RAET || wellenPause > 0) return true;
    auto lauf = [&](V2 hin, float reicht) {
        V2 d = hin - p.pos;
        if (laenge(d) <= reicht) return true;
        for (int k = 0; k < int(s.ist.size()); k++)  // um die Säulen herum
            if (const V2 q = sxSaeule(k) - p.pos; laenge(q) < 1.5f && punkt(norm(q), norm(d)) > .5f) d = norm(d) + V2{-q.z, q.x} * (punkt({-q.z, q.x}, d) >= 0 ? .8f : -.8f);
        e.weg = norm(d) * std::min(1.f, .35f + laenge(d));
        return false;
    };
    for (auto& d : s.dieb)  // wer am nächsten ist, verscheucht ihn
        if (d.lebt && !d.weg) {
            int nah = -1;
            float l = 1e9f;
            for (int k = 0; k < MAX_SPIELER; k++)
                if (const auto& q = sp[size_t(k)]; q.aktiv && q.computer && q.z != SZ::Blase && k != s.wer && laenge(q.pos - d.pos) < l) l = laenge(q.pos - d.pos), nah = k;
            if (nah == i && l < 9) {
                if (lauf(d.pos, 1.7f)) e.angriff = takt % 16 < 3;
                return true;
            }
        }
    // Wer schaut? Ein Mensch, der schon dort steht, sonst der erste Computer
    int schaut = -1, meine = 0, helfer = 0;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (const auto& q = sp[size_t(k)]; q.aktiv && !q.computer && takt - q.regt < 10 * TAKT && laenge(q.pos - sxPlatte()) < 2) schaut = k;
    for (int k = 0; k < MAX_SPIELER && schaut < 0; k++)
        if (sp[size_t(k)].aktiv && sp[size_t(k)].computer) schaut = k;
    int munter = 0;  // wer schon lange nichts tut, zählt nicht mit
    for (int k = 0; k < MAX_SPIELER; k++) munter += sp[size_t(k)].aktiv && (sp[size_t(k)].computer || k == i || takt - sp[size_t(k)].regt < 10 * TAKT);
    const bool alleingelassen = munter < 2 || (munter < 3 && s.ungeduld > SX_GEDULD);  // kommt lange nichts voran, dreht der Computerfreund auch selbst
    if (alleingelassen) schaut = i;
    const uint32_t h = (uint32_t(takt / 240) * 7919u + uint32_t(i) * 104729u) * 2654435761u >> 20;
    const bool traeumt = float(h % 100) > 100 * (.62f + .38f * koennen);
    int stimmt = 0;
    for (size_t k = 0; k < s.ist.size(); k++) stimmt += s.ist[k] == s.soll[k];
    const bool alle = stimmt == int(s.ist.size());
    if (schaut == i && (!alleingelassen || alle || s.t < 200)) {
        if (lauf(sxPlatte(), .8f) && alle && !traeumt && std::none_of(s.ruck.begin(), s.ruck.end(), [](int r) { return r > 0; })) e.sprung = takt % 40 < 3;
        return true;
    }
    if (traeumt || (!sxTafelOffen() && !alleingelassen && takt / 200 % 3)) return true;  // ohne Tafel weiß er nicht weiter, manches hat er sich gemerkt
    for (int k = 0; k < MAX_SPIELER; k++)
        if (sp[size_t(k)].aktiv && k != schaut) meine = k == i ? helfer : meine, helfer++;
    int ziel = -1;
    for (int runde = 0; runde < 2 && ziel < 0; runde++)
        for (int k = 0; k < int(s.ist.size()); k++)
            if (s.ist[size_t(k)] != s.soll[size_t(k)] && (runde || k % std::max(1, helfer) == meine)) {
                ziel = k;
                break;
            }
    if (ziel < 0) return lauf(feldMitte() + V2{float(i) * 1.6f - 2.4f, 1.2f}, .8f), true;
    if (lauf(sxSaeule(ziel) + V2{0, -1.25f}, sxBei(p.pos) == ziel ? .75f : .3f) && !s.ruck[size_t(ziel)]) e.sprung = takt % 26 < 3;
    return true;
}
}  // namespace sim
