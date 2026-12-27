// 8-1 Froschmaul: Jeder sitzt auf seinem Frosch. Der Stick zielt, A schnappt. Drei Runden: gemütliche Fliegen, dann Schwärme im Zickzack, zuletzt der dicke
// Brummer. An ihm bleibt die Zunge kleben, und erst mit einer zweiten Zunge plumpst er herunter
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float RAUS = 27, REIN = 24, TEMPO[STUFEN] = {.8f, 1.f, 1.2f, 1.42f}, TRIFFT[STUFEN] = {.8f, .66f, .58f, .5f}, HILFT[STUFEN] = {.3f, .21f, .15f, .1f}, BRUMMER_R = 1.05f, MEHR[STUFEN] = {1.2f, 1.6f, 2.f, 2.4f};
constexpr int MUEDE = 4, RUHT[STUFEN] = {10, 16, 22, 28}, KLEBT[STUFEN] = {230, 180, 145, 115}, FERTIG = 200, BLIND = 5 * TAKT;
}  // namespace
bool Welt::fmLaeuft() const { return spiel.art == SA::Froschmaul && kampf >= 0; }
V2 Welt::fmSitz(int i) const {  // nebeneinander am unteren Rand
    int nr = 0;
    for (int s = 0; s < i; s++) nr += sp[size_t(s)].aktiv;
    return feldMitte() + V2{(float(nr) - float(spielerzahl() - 1) / 2) * 5.f, 5.1f};
}
V2 Welt::fmSpitze(int i) const { return fmSitz(i) + frosch.z[size_t(i)].d * frosch.z[size_t(i)].lang; }
int Welt::fmSoll() const {
    const int n = spielerzahl();
    const float mehr = MEHR[int(stufe)] * (n < 3 ? .85f : 1);  // zu zweit klebt jeder Brummer beide fest
    return spiel.runde == 1 ? int(float(3 + 2 * n) * mehr) : spiel.runde == 2 ? int(float(4 + 3 * n) * mehr) : 2 + (n > 2) + int(stufe) * (n > 3 ? 2 : 1);
}
void Welt::fmStarten() {
    frosch = Froschmaul{};
    hopser.fliegt.fill(0), nass.fill(0), nassKante.fill(0);  // wer gerade im Wasser lag, sitzt jetzt auf seinem Frosch
    spiel.runde = std::min(haltepunkt, 2) + 1;
    for (auto& z : frosch.z) z.d = {0, -1};
    for (auto& p : sp) p.blick = {0, -1};  // alle schauen zu den Fliegen
    fmRunde();
}
void Welt::fmRunde() {
    auto& s = frosch;
    for (auto& f : s.f)  // was gerade an einer Zunge hängt, kommt noch an. Die Plätze bleiben, sonst stimmen die Nummern an den Zungen nicht mehr
        if (!f.z) f.z = 2;
    for (auto& z : s.z)
        if (z.z == 3) z.z = 2, z.hat = -1;
    s.t = 0, s.satt = 0, s.neu = 0, s.rutscht = 0;
    melde(EA::FmRunde, feldMitte(), float(spiel.runde), El::Kein, {float(fmSoll()), 0});
}
void Welt::fmFliege(int art) {
    auto& s = frosch;
    const V2 o = feldMitte();
    FmFliege f;
    f.art = art;
    const float seite = s.nr % 2 ? 1.f : -1.f;
    f.pos = o + V2{seite * (FM_LANG / 2 + 1), zufall.f(-5.8f, 1.2f)};
    f.heim = o + V2{zufall.f(-9.5f, 9.5f), art == 2 ? zufall.f(-4.6f, -1.4f) : zufall.f(-5.6f, 1.2f)};
    f.nr = s.nr++, f.dreht = 60;
    for (auto& alt : s.f)  // Plätze werden wieder benutzt, damit die Nummern stimmen
        if (alt.z == 2) return void(alt = f);
    s.f.push_back(f);
}
bool Welt::fmHeld(int i, const Eingabe& e, bool neuA) {
    if (!fmLaeuft()) return false;
    auto& p = sp[size_t(i)];
    auto& s = frosch;
    auto& z = s.z[size_t(i)];
    p.pos = fmSitz(i), p.z = SZ::Frei, p.y = p.vy = 0, p.t = 0, p.laeuft = p.rennt = p.halten = false, p.ladung = 0, p.schub = p.gleit = {}, p.last = -1, p.schutz = 3;
    s.blind[size_t(i)]++;
    if (laenge(e.weg) > .25f && z.z != 1) {
        s.blind[size_t(i)] = 0;
        // Der Winkel wird gedreht, immer obenherum: von rechts nach links geht es sofort los. Genau nach unten bleibt er, wie er ist
        const float a = std::atan2(p.blick.x, -p.blick.z), b = std::clamp(std::atan2(e.weg.x, -e.weg.z), -1.69f, 1.69f);
        if (std::fabs(e.weg.x) > .2f || e.weg.z < 0) {
            const float c = std::clamp(a, -1.69f, 1.69f) + std::clamp((b - a) * .3f, -.24f, .24f);
            p.blick = {std::sin(c), -std::cos(c)};
        }
    }
    auto& merkt = s.merkt[size_t(i)];  // A während die Zunge noch unterwegs ist: Sie schnappt, sobald sie frei ist
    if (neuA) merkt = MERKT;
    if (merkt <= 0) return true;
    merkt--;
    if (z.z || z.ruht || s.pause || s.fertig || wellenPause > 0) return true;
    V2 d = p.blick;
    float best = HILFT[int(stufe)];
    for (auto& f : s.f) {  // zielt ein kleines Stück mit
        if (f.z) continue;
        const float l = laenge(f.pos - p.pos);
        if (l > FM_WEIT + .4f) continue;
        const V2 q = norm(f.pos + f.v * (l / RAUS) - p.pos);
        if (const float w = std::acos(std::clamp(punkt(q, p.blick), -1.f, 1.f)); w < best) best = w, d = q;
    }
    merkt = 0;
    z = FmZunge{1, 0, 0, -1, 0, d};
    p.blick = d;
    melde(EA::FmSchnappt, p.pos, float(i), El::Kein, d);
    return true;
}
bool Welt::fmSpiel() {
    auto& s = frosch;
    const V2 o = feldMitte();
    const int st = int(stufe), r = spiel.runde, n = spielerzahl();
    s.t++;
    if (s.fertig) return ++s.fertig < FERTIG;
    // Fliegen
    int klein = 0, dick = 0;
    for (auto& f : s.f) klein += f.z == 0 && f.art < 2, dick += f.z == 0 && f.art == 2;
    if (!s.pause && --s.neu <= 0) {
        if (r == 3 && dick < 1 + (n > 3)) fmFliege(2), s.neu = 40;
        else if (klein < (r == 1 ? n + 2 : r == 2 ? n + 3 : n)) fmFliege(r > 1 && s.nr % 6 == 5 ? 1 : 0), s.neu = 14;
    }
    for (size_t k = 0; k < s.f.size(); k++) {
        auto& f = s.f[k];
        f.t++;
        if (f.z) continue;
        int kleben = 0, wer = 0;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (s.z[size_t(i)].z == 3 && s.z[size_t(i)].hat == int(k)) kleben++, wer = i;
        const float v = (f.art == 2 ? 1.7f : f.art == 1 ? 5.2f : r == 1 ? 2.1f : 3.9f) * TEMPO[st] * (kleben ? .9f : 1.f);
        if (--f.dreht <= 0 || laenge(f.heim - f.pos) < .4f) {  // sucht sich das nächste Ziel, in den Schwärmen im Zickzack
            f.dreht = int(zufall.f(50, 110));
            const float weit = r == 1 ? 4.5f : 7;
            f.heim = {std::clamp(f.pos.x + zufall.f(-weit, weit), o.x - 10.5f, o.x + 10.5f), std::clamp(f.pos.z + zufall.f(-3.4f, 3.4f), o.z - 6, o.z + (f.art == 2 ? -.8f : 1.6f))};
        }
        if (const V2 her = fmSitz(wer) * .5f + V2{o.x, o.z + 5.1f} * .5f + V2{0, -5.5f}; kleben && laenge(her - f.pos) > .5f) f.heim = her, f.dreht = 30;  // wer an ihm klebt, zieht ihn heran, damit die anderen ihn erreichen
        f.v = f.v + (norm(f.heim - f.pos) * v - f.v) * (r == 1 || f.art == 2 ? .05f : .11f);
        if (st > 0 && !kleben)  // wer gar nicht zielt, dem weichen sie ab Mittel aus
            for (int i = 0; i < MAX_SPIELER; i++) {
                if (!sp[size_t(i)].aktiv || s.blind[size_t(i)] < BLIND || s.z[size_t(i)].z != 1) continue;  // nur vor einer Zunge, die gerade kommt: sonst halten drei Untätige alle Fliegen fern
                const V2 d = f.pos - fmSitz(i), b = sp[size_t(i)].blick, quer{-b.z, b.x};
                if (const float q = punkt(d, quer), weg = (f.art == 2 ? 2.4f : 1.6f) - std::fabs(q); punkt(d, b) > 0 && weg > 0) f.pos = f.pos + quer * ((q < 0 ? -1.f : 1.f) * std::min(weg, 7 * DT));
            }
        f.pos = f.pos + f.v * DT;
    }
    // Zungen
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& z = s.z[size_t(i)];
        if (!sp[size_t(i)].aktiv) {
            z = FmZunge{};
            continue;
        }
        z.ruht = std::max(0, z.ruht - 1), z.t++;
        if (z.z == 1) {
            z.lang += RAUS * DT;
            const V2 spitze = fmSpitze(i);
            for (size_t k = 0; k < s.f.size() && z.z == 1; k++) {
                auto& f = s.f[k];
                if (f.z || laenge(f.pos - spitze) > (f.art == 2 ? BRUMMER_R : TRIFFT[st])) continue;
                z.hat = int(k), z.t = 0;
                if (f.art == 2) {
                    z.z = 3;
                    melde(EA::FmKlebt, f.pos, float(i));
                } else
                    z.z = 2, f.z = 1;
            }
            if (z.z == 1 && z.lang >= FM_WEIT) z.z = 2, z.t = 0, melde(EA::FmDaneben, spitze, float(i), El::Kein, {st > 0 ? 1.f : 0.f, 0});
        } else if (z.z == 2) {
            z.lang -= REIN * DT;
            if (z.hat >= 0) s.f[size_t(z.hat)].pos = fmSpitze(i);
            if (z.lang > .3f) continue;
            const bool leer = z.hat < 0;
            if (!leer) {
                auto& f = s.f[size_t(z.hat)];
                f.z = 2;
                if (r < 3) s.satt += f.art == 1 ? 3 : 1;
                s.gesamt++, gutschrift(i, f.art == 1 ? 4 : 2);
                melde(EA::FmHapps, fmSitz(i), float(i), El::Kein, {float(f.art), 0});
            }
            z.z = 0, z.lang = 0, z.hat = -1, z.ruht = leer ? RUHT[st] : 4;
        } else if (z.z == 3) {
            auto& f = s.f[size_t(z.hat)];
            z.d = norm(f.pos - fmSitz(i)), z.lang = laenge(f.pos - fmSitz(i)), sp[size_t(i)].blick = z.d;
            int zusammen = 0;
            for (auto& q : s.z) zusammen += q.z == 3 && q.hat == z.hat;
            if (zusammen >= std::min(2, n) || s.rutscht >= MUEDE) {  // hilft lange keiner, ist er so müde, dass eine Zunge reicht
                const int k = z.hat;
                f.z = 2, s.rutscht = std::max(0, s.rutscht - 2);
                for (int j = 0; j < MAX_SPIELER; j++)
                    if (auto& q = s.z[size_t(j)]; q.z == 3 && q.hat == k) q.z = 2, q.hat = -1, q.t = 0, gutschrift(j, 6);
                if (r == 3) s.satt++;
                s.gesamt++, teamPunkte++;
                melde(EA::FmPlumps, f.pos, float(i), El::Kein, {float(zusammen), 0});
            } else if (z.t > KLEBT[st])
                z.z = 2, z.hat = -1, z.t = 0, s.rutscht++, melde(EA::FmRutscht, f.pos, float(i));
        }
    }
    if (s.satt < fmSoll() && !s.pause) return true;
    if (!s.pause) return s.pause = 1, melde(EA::FmSatt, o, float(r)), true;
    if (++s.pause < 90) return true;
    s.pause = 0;
    if (letzteRunde(3)) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) gutschrift(i, 6);
        teamPunkte += 2 * anteil(Art::Knochling);
        s.fertig = 1;
        return melde(EA::FmFertig, o), true;
    }
    haltepunkt = spiel.runde++;
    fmRunde();
    return true;
}
bool Welt::fmComputer(int i, float koennen, Eingabe& e) const {
    if (!fmLaeuft()) return false;
    e = Eingabe{};
    const auto& s = frosch;
    const auto& z = s.z[size_t(i)];
    const V2 o = fmSitz(i);
    if (s.fertig || s.pause || wellenPause > 0 || z.z) return true;
    int ziel = -1;
    float gut = 1e9f;
    for (size_t k = 0; k < s.f.size(); k++) {
        const auto& f = s.f[k];
        const float l = laenge(f.pos - o);
        if (f.z || l > FM_WEIT + (f.art == 2 ? .6f : -.2f)) continue;
        bool klebt = false, andere = false;
        for (int j = 0; j < MAX_SPIELER; j++)
            if (j != i && sp[size_t(j)].aktiv) klebt |= s.z[size_t(j)].z == 3 && s.z[size_t(j)].hat == int(k), andere |= f.art < 2 && laenge(f.pos - fmSitz(j)) < l;  // jeder nimmt, was vor ihm fliegt
        const float wert = l - (klebt ? 30.f : f.art == 2 ? 6.f : 0.f) - (f.art == 1 ? 2.f : 0.f) + (andere ? 4.f : 0.f);
        if (wert < gut) gut = wert, ziel = int(k);
    }
    if (ziel < 0) return true;
    const auto& f = s.f[size_t(ziel)];
    const uint32_t h = (uint32_t(takt / 45 * 31 + i * 977 + ziel * 71) * 2654435761u) >> 16;
    const V2 dort = f.pos + f.v * (laenge(f.pos - o) / RAUS * koennen), d = norm(dreht(norm(dort - o), (float(h % 200) / 100 - 1) * (1.25f - koennen) * .38f));
    e.weg = d;
    if (punkt(sp[size_t(i)].blick, d) > .985f && !z.ruht && int(h % 100) < 45 + int(50 * koennen)) e.angriff = takt % int(26 - 16 * koennen) < 2;
    return true;
}
}  // namespace sim
