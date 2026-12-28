// 5-2 „Schatztauchen": Mit einer Glaskugel auf dem Kopf am Meeresgrund. Alles schwebt und gleitet nach, B ist ein kräftiger Schwimmstoß.
// Die Luft ist knapp: Aus Löchern im Sand steigen dicke Blasen, wer eine berührt, atmet auf. Mit A stupst man sie weiter, am liebsten zu
// dem Freund mit der wenigsten Luft. Wer nah beieinander schwimmt, teilt sich die Luft. Ohne Luft sitzt man in einer Blase fest, ein Freund
// oder eine Luftblase holt einen sofort zurück, sonst taucht man nach einer Weile am Korb wieder auf. Schätze liegen in Muscheln, die auf- und zugehen. Weh tut hier nichts.
// Alle Orte von der Mitte des Platzes aus, dort hängt der Korb
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float LUFT[STUFEN] = {27, 17, 13, 10.5f}, SCHWIMMT = 4.6f, STOSS = 7.f, ZAEH = .945f, NAH = 2.3f;
constexpr int ZEIT[STUFEN] = {0, 62, 48, 38}, FERTIG = 190, PAUSE = 130, HOLT = 210, STROM = 9 * TAKT;
constexpr int AUF = 170, ZU = 330, WACKELT = 40;  // so lange steht eine Muschel offen, bleibt zu, kündigt sich an
constexpr float KORB = 1.7f, RAND_X = TA_LANG / 2 - .7f, RAND_Z = TA_QUER / 2 - .7f;
constexpr V2 PLATZ[TA_MUSCHELN] = {{-12.4f, -.8f}, {-10.2f, -7}, {-2.2f, -7.4f}, {3.6f, -6.4f}, {12.2f, -7.2f}, {12.8f, .6f}, {5.4f, 7}, {-4.6f, 7.2f}, {-13, 7.2f}};
}  // namespace
bool Welt::taLaeuft() const { return spiel.art == SA::Tauchen && kampf >= 0 && !gewonnen; }
V2 Welt::taOrt(V2 o) const { return feldMitte() + o; }
V2 Welt::taStrom() const {  // zieht erst in die eine, dann in die andere Richtung, dazwischen ist es kurz still
    if (!taLaeuft() || spiel.runde < 2) return {};
    const float u = float(tauchen.t % STROM) / STROM;
    return V2{(tauchen.t / STROM) % 2 ? -1.f : 1.f, 0} * ((spiel.runde > 2 ? .7f : 1.15f) * std::clamp(std::min(u, 1 - u) * 6, 0.f, 1.f));
}
bool Welt::taOffen(const TaMuschel& m) const { return !m.leer && m.t >= ZU && m.t < ZU + AUF; }
float Welt::taKlappe(const TaMuschel& m) const {  // so weit steht sie offen, vorher wackelt sie nur
    if (m.leer) return .12f;
    if (m.t < ZU) return m.t > ZU - WACKELT ? .06f + .05f * sinus(float(m.t) * .8f) : 0;
    return std::clamp(std::min(float(m.t - ZU) / 10, float(ZU + AUF - m.t) / 14), 0.f, 1.f);
}
bool Welt::taHilft(int i) const {  // schwimmt jemand mit freien Händen nebenher?
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != i && sp[k].aktiv && !tauchen.schlapp[size_t(k)] && tauchen.traegt[size_t(k)] < 0 && laenge(sp[k].pos - sp[i].pos) < 2.2f) return true;
    return false;
}
int Welt::taZeit() const { return frist() ? 0 : int(float(ZEIT[int(stufe)] * TAKT) * (1 + .3f * float(std::min(tauchen.versuch, 5)) + (helfer ? .3f : 0))); }
void Welt::taStarten() {
    tauchen = Tauchen{};
    spiel.runde = std::min(haltepunkt, TA_RUNDEN - 1) + 1;
    taRunde();
    for (int i = 0; i < MAX_SPIELER; i++)  // platsch! Alle sind unten, rund um den Korb
        if (sp[i].aktiv) sp[i].pos = taOrt(V2{kosinus(i * 1.6f + .8f), sinus(i * 1.6f + .8f)} * (KORB + 1.3f)), sp[i].y = sp[i].vy = 0, sp[i].schub = {};
}
void Welt::taRunde() {
    auto& s = tauchen;
    const int n = spielerzahl(), r = spiel.runde;
    s.blasen.clear(), s.traegt.fill(-1), s.schlapp.fill(0), s.luft.fill(1), s.v.fill({}), s.hat = s.uhr = 0;
    s.soll = std::max(3, 3 + 2 * n + (r > 1) - std::min(3, s.versuch));
    for (int k = 0; k < TA_MUSCHELN; k++) {
        auto& m = s.muschel[size_t(k)];
        m = TaMuschel{};
        m.o = PLATZ[k], m.art = int(zufall.n() % 3), m.t = int(zufall.n() % uint32_t(ZU + AUF));
    }
    for (int k = 0; k < r - 1; k++) s.muschel[size_t((k * 5 + r + 1) % TA_MUSCHELN)].art = TA_GROSS;  // schwer: zu zweit
    for (int k = 0; k < TA_LOECHER; k++) s.loch[size_t(k)] = 60 + k * 70;
    for (int k = 0; k < TA_QUALLEN; k++) {
        auto& q = s.qualle[size_t(k)];
        q = TaQualle{};
        q.da = r == 3 && k < 2 + int(stufe);
        q.heim = V2{-10.5f + k * 5.2f, k % 2 ? 2.6f : -2.8f}, q.phase = k * 1.7f, q.o = q.heim;
    }
}
void Welt::taFaellt(int i) {  // der Schatz sinkt zu Boden und kann wieder genommen werden
    auto& s = tauchen;
    const size_t n = size_t(i);
    if (s.traegt[n] < 0) return;
    if (s.liegt.size() < 12) s.liegt.push_back({sp[i].pos - feldMitte(), s.traegt[n]});
    s.traegt[n] = -1, s.seit[n] = 0;
    melde(EA::TaFaellt, sp[i].pos, float(i));
}
void Welt::taAtmet(int i, float wie, int freund) {
    auto& s = tauchen;
    const size_t n = size_t(i);
    const bool war = s.schlapp[n] > 0;
    s.luft[n] = std::min(1.f, war ? std::max(wie, .7f) : s.luft[n] + wie), s.schlapp[n] = 0;  // nach der Rettung reicht es in Ruhe bis zur nächsten Blase
    if (freund >= 0) gutschrift(freund, war ? 8 : 3);
    melde(war ? EA::TaGerettet : EA::TaAtmet, sp[i].pos, float(i), El::Kein, {float(freund), 0});
}
// Schwimmen. Laufen, Schlagen und Springen gibt es hier unten nicht
void Welt::taHeld(int i, const Eingabe& e, bool neuA, bool neuStoss) {
    auto& s = tauchen;
    auto& p = sp[i];
    const size_t n = size_t(i);
    auto& v = s.v[n];
    p.z = SZ::Frei, p.y = p.vy = 0, p.luft = 0, p.t = 0, p.ladung = 0, p.rennt = p.voll = p.schlag = false, p.schub = {};
    if (hopsHeld(i)) return;  // taucht gerade am Korb wieder auf
    s.seit[n]++, s.stoss[n] = std::max(0, s.stoss[n] - 1), s.stupst[n] = std::max(0, s.stupst[n] - 1);
    if (s.fertig || s.pause || wellenPause > 0) {
        v = v * .92f, p.pos = p.pos + v * DT, p.laeuft = false;
        imFeld(p.pos, .6f);
        return;
    }
    if (s.schlapp[n]) {  // er wartet, wo er ist: Man zieht niemanden durchs Bild
        s.schlapp[n]++;
        v = v * .9f;
        p.pos = p.pos + v * DT, p.laeuft = false;
        imFeld(p.pos, .6f);
        if (s.schlapp[n] > HOLT) v = {}, taAtmet(i, .6f, -1), auftauchen(i, taOrt(V2{kosinus(i * 1.6f + .8f), sinus(i * 1.6f + .8f)} * (KORB + .9f)), false);
        return;
    }
    const int last = s.traegt[n];
    const float zieht = last < 0 ? 1 : last != TA_GROSS ? .84f : taHilft(i) ? .8f : .38f;
    p.laeuft = laenge(e.weg) > .1f;
    if (p.laeuft) p.blick = norm(e.weg);
    v = v * ZAEH + e.weg * (SCHWIMMT * zieht * (1 - ZAEH) * 1.02f);
    s.merkt[n] = neuStoss ? 18 : std::max(0, s.merkt[n] - 1);  // etwas zu früh gedrückt zählt auch
    if (s.merkt[n] && !s.stoss[n]) {
        s.merkt[n] = 0, s.stoss[n] = 46, v = v + p.blick * (STOSS * zieht), s.luft[n] = std::max(.02f, s.luft[n] - .015f);
        melde(EA::TaStoss, p.pos, float(i));
    }
    p.pos = p.pos + (v + taStrom()) * DT;
    const V2 m = feldMitte();
    p.pos = {std::clamp(p.pos.x, m.x - RAND_X, m.x + RAND_X), std::clamp(p.pos.z, m.z - RAND_Z, m.z + RAND_Z)};
    if (neuA && !s.stupst[n]) {  // Blase weiterstupsen
        int b = -1;
        float nah = 2.4f;
        for (size_t k = 0; k < s.blasen.size(); k++)
            if (const float d = laenge(taOrt(s.blasen[k].o) - p.pos); d < nah) nah = d, b = int(k);
        s.stupst[n] = 18;
        if (b >= 0) {
            int wer = -1;
            float wenig = .85f;
            for (int k = 0; k < MAX_SPIELER; k++)
                if (k != i && sp[k].aktiv && s.luft[size_t(k)] < wenig && laenge(sp[k].pos - p.pos) < 13) wenig = s.luft[size_t(k)], wer = k;
            auto& q = s.blasen[size_t(b)];
            q.wer = i, q.nach = wer, q.v = (wer >= 0 ? norm(sp[wer].pos - taOrt(q.o)) : p.blick) * 7.5f, q.t = std::min(q.t, 120), q.stups = 50;
            melde(EA::TaStupst, taOrt(q.o), float(i), El::Kein, {float(wer), 0});
        } else  // keine Blase da: nur mit den Armen gerudert
            melde(EA::TaStupst, p.pos + p.blick * .8f, float(i), El::Kein, {-2, 0});
    }
}
bool Welt::taSpiel() {
    auto& s = tauchen;
    const int st = int(stufe);
    const V2 m = feldMitte();
    if (s.fertig) {
        if (++s.fertig == TA_HOCH)  // der Korb zieht alle hoch, drüben steigen sie aus
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) sp[i].pos = taOrt({TA_LANG / 2 - 1.4f, 1 + (i - 1.5f) * 1.3f}), s.v[size_t(i)] = {};
        return s.fertig < FERTIG;
    }
    if (s.pause > 0) {
        if (--s.pause == 0) s.liegt.clear(), taRunde(), melde(EA::TaRunde, m, float(spiel.runde));
        return true;
    }
    s.t++, s.uhr++;
    // Luft: jeder verbraucht, wer nah beieinander ist, teilt
    std::array<bool, 4> nah{};
    for (int i = 0; i < MAX_SPIELER; i++)
        for (int k = i + 1; k < MAX_SPIELER; k++) {
            const size_t a = size_t(i), b = size_t(k);
            if (!sp[i].aktiv || !sp[k].aktiv || laenge(sp[i].pos - sp[k].pos) > NAH) continue;
            if (s.schlapp[a] && s.schlapp[b]) continue;
            if (s.schlapp[a] || s.schlapp[b]) {  // ein Freund mit Luft holt den anderen aus der Blase
                const int wer = s.schlapp[a] ? k : i, wen = s.schlapp[a] ? i : k;
                if (s.luft[size_t(wer)] > .35f && s.schlapp[size_t(wen)] > 30) {
                    const float gibt = s.luft[size_t(wer)] * .5f;
                    s.luft[size_t(wer)] -= gibt, taAtmet(wen, gibt, wer);
                }
                continue;
            }
            const float d = (s.luft[b] - s.luft[a]) * .012f;
            s.luft[a] += d, s.luft[b] -= d, nah[a] = nah[b] = true;
        }
    for (int i = 0; i < MAX_SPIELER; i++) {
        const size_t n = size_t(i);
        if (!sp[i].aktiv || s.schlapp[n]) continue;
        const float vor = s.luft[n];
        s.luft[n] -= DT / LUFT[st] * (nah[n] ? .65f : 1.f) * (1 - .1f * float(std::min(s.versuch, 3)));
        if (vor > .28f && s.luft[n] <= .28f) melde(EA::TaKnapp, sp[i].pos, float(i));
        if (s.luft[n] > 0) continue;
        s.luft[n] = 0, s.schlapp[n] = 1, s.schlaff++;
        taFaellt(i);
        melde(EA::TaSchlapp, sp[i].pos, float(i));
    }
    // Blasen
    for (int k = 0; k < TA_LOECHER; k++)
        if (--s.loch[size_t(k)] <= 0) {
            s.loch[size_t(k)] = int(float(TA_LOECHER * TAKT) / ((st ? .11f : .2f) + 1.85f * float(spielerzahl()) / LUFT[st]) * zufall.f(.85f, 1.2f) * (1 - .12f * float(std::min(s.versuch, 3))));
            TaBlase q;
            q.o = TA_LOCH[k], q.v = V2{zufall.f(-.5f, .5f), zufall.f(-.5f, .5f)};
            s.blasen.push_back(q);
            melde(EA::TaBlase, taOrt(q.o));
        }
    for (size_t k = 0; k < s.blasen.size(); k++) {
        auto& q = s.blasen[k];
        q.t++;
        if (q.stups > 0) {
            q.stups--;
            if (q.nach >= 0) q.v = q.v * .9f + norm(sp[q.nach].pos - taOrt(q.o)) * .75f;
        } else
            q.v = q.v * .985f, q.nach = -1;
        q.o = q.o + (q.v + taStrom() * .8f) * DT;
        q.o = {std::clamp(q.o.x, -RAND_X, RAND_X), std::clamp(q.o.z, -RAND_Z, RAND_Z)};
        bool weg = q.t > TA_BLASE_LANG;
        for (int i = 0; i < MAX_SPIELER && !weg && q.t > 24; i++) {
            const size_t n = size_t(i);
            if (!sp[i].aktiv || (i == q.wer && q.stups > 20) || laenge(taOrt(q.o) - sp[i].pos) > (s.schlapp[n] ? 1.7f : 1.15f)) continue;
            if (!s.schlapp[n] && s.luft[n] > .82f) continue;  // wer genug hat, lässt sie für die anderen
            taAtmet(i, .8f, q.wer == i ? -1 : q.wer), weg = true;
        }
        if (weg) s.blasen.erase(s.blasen.begin() + long(k)), k--;
    }
    // Muscheln
    for (size_t k = 0; k < s.muschel.size(); k++) {
        auto& q = s.muschel[k];
        if (q.leer) {
            if (--q.neu <= 0) q.leer = false, q.t = 0, q.art = int(zufall.n() % 3);
            continue;
        }
        if (++q.t >= ZU + AUF) {
            q.t = 0;
            for (int i = 0; i < MAX_SPIELER; i++)  // schnapp! Weh tut es nicht, aber es schubst
                if (sp[i].aktiv && !s.schlapp[size_t(i)] && laenge(taOrt(q.o) - sp[i].pos) < 1.1f) s.v[size_t(i)] = norm(sp[i].pos - taOrt(q.o)) * 6, melde(EA::TaSchnapp, taOrt(q.o), float(i));
        }
        if (q.t == ZU) melde(EA::TaAuf, taOrt(q.o), float(k));
        if (!taOffen(q) || q.t > ZU + AUF - 14) continue;
        for (int i = 0; i < MAX_SPIELER; i++) {
            const size_t n = size_t(i);
            if (!sp[i].aktiv || s.schlapp[n] || s.traegt[n] >= 0 || s.seit[n] < 20 || laenge(taOrt(q.o) - sp[i].pos) > 1.35f) continue;
            s.traegt[n] = q.art, s.seit[n] = 0, q.leer = true, q.neu = 8 * TAKT;
            melde(EA::TaNimmt, taOrt(q.o), float(i), El::Kein, {float(q.art), 0});
            break;
        }
    }
    for (size_t k = 0; k < s.liegt.size(); k++)
        for (int i = 0; i < MAX_SPIELER; i++) {
            const size_t n = size_t(i);
            if (!sp[i].aktiv || s.schlapp[n] || s.traegt[n] >= 0 || s.seit[n] < 45 || laenge(taOrt(s.liegt[k].o) - sp[i].pos) > 1.2f) continue;
            s.traegt[n] = s.liegt[k].art, s.seit[n] = 0;
            melde(EA::TaNimmt, sp[i].pos, float(i), El::Kein, {float(s.liegt[k].art), 0});
            s.liegt.erase(s.liegt.begin() + long(k)), k--;
            break;
        }
    // Quallen: treiben in Achten, kitzeln und leuchten
    for (auto& q : s.qualle) {
        if (!q.da) continue;
        const float a = float(s.t) * DT * (.42f + .08f * float(st)) + q.phase;
        q.o = q.heim + V2{3.1f * sinus(a), 2.6f * sinus(2 * a)};
        for (int i = 0; i < MAX_SPIELER; i++) {
            const size_t n = size_t(i);
            if (!sp[i].aktiv || s.schlapp[n] || s.kitzel[n] > 0 || laenge(taOrt(q.o) - sp[i].pos) > 1.15f) continue;
            s.kitzel[n] = 100, s.v[n] = norm(sp[i].pos - taOrt(q.o)) * 6;
            taFaellt(i);
            melde(EA::TaKitzelt, sp[i].pos, float(i));
        }
    }
    for (auto& k : s.kitzel) k = std::max(0, k - 1);
    // Abgeben am Korb
    for (int i = 0; i < MAX_SPIELER; i++) {
        const size_t n = size_t(i);
        if (!sp[i].aktiv || s.traegt[n] < 0 || laenge(sp[i].pos - m) > KORB + .5f) continue;
        const int wert = s.traegt[n] == TA_GROSS ? 2 : 1;
        if (s.traegt[n] == TA_GROSS)  // beide haben getragen
            for (int k = 0; k < MAX_SPIELER; k++)
                if (k != i && sp[k].aktiv && laenge(sp[k].pos - sp[i].pos) < 2.6f) gutschrift(k, 4);
        s.hat += wert, s.alle += wert, gutschrift(i, 3 * wert), teamPunkte += 2 * wert;
        melde(EA::TaDrin, m, float(i), El::Kein, {float(s.traegt[n]), float(std::max(0, s.soll - s.hat))});
        s.traegt[n] = -1, s.seit[n] = 0;
        s.luft[n] = std::min(1.f, s.luft[n] + .15f);
    }
    if (s.hat >= s.soll) {
        s.versuch = 0;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, 6), taFaellt(i), s.schlapp[size_t(i)] = 0;
        if (letzteRunde(TA_RUNDEN)) {
            s.fertig = 1;
            melde(EA::TaFertig, m, float(s.alle));
            return true;
        }
        haltepunkt = spiel.runde++, s.pause = PAUSE;
        melde(EA::TaGeschafft, m, float(spiel.runde - 1));
        return true;
    }
    if (const int z = taZeit(); z > 0) {
        if (s.uhr == z - 12 * TAKT) melde(EA::TaEile, m);
        if (s.uhr >= z) {
            s.versuch += mitgemacht(), s.liegt.clear(), taRunde();
            melde(EA::TaNochmal, m, float(s.versuch));
        }
    }
    return true;
}
// Wer wenig Luft hat, sucht eine Blase. Wer viel hat, hilft: erst dem Freund in der Blase, dann beim Tragen. Sonst zur nächsten Muschel
bool Welt::taComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = tauchen;
    const auto& p = sp[i];
    const size_t n = size_t(i);
    if (!taLaeuft() || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause || s.schlapp[n]) return true;
    const V2 ich = p.pos - feldMitte();
    const uint32_t h = (uint32_t(s.t / 40) * 2654435761u + uint32_t(i + 5) * 40503u) >> 16;
    const bool wach = float(h % 100) < 50 + 55 * koennen;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - ich - s.v[n] * .18f;
        const float l = laenge(d);
        if (l > reicht) e.weg = norm(d) * (wach ? 1.f : .55f);
        for (auto& q : s.qualle)
            if (q.da && laenge(q.o - ich) < 2.6f) e.weg = norm(e.weg + norm(ich - q.o) * (1.4f * koennen + .2f));
        if (l > 5 && wach && !s.stoss[n] && s.luft[n] > .3f && koennen > .4f) e.hoch = s.t % 2;
        return l <= reicht;
    };
    auto frei = [&](int k) { return sp[k].aktiv && !s.schlapp[size_t(k)]; };
    auto naechster = [&](V2 o, auto darf) {
        int b = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (frei(k) && darf(k) && (b < 0 || laenge(sp[k].pos - taOrt(o)) < laenge(sp[b].pos - taOrt(o)))) b = k;
        return b == i;
    };
    if (s.luft[n] < .3f + .15f * koennen) {
        float nah = 1e9f;
        V2 wo;
        for (auto& q : s.blasen)
            if (const float d = laenge(q.o + q.v * .5f - ich); d < nah) nah = d, wo = q.o + q.v * .4f;
        for (int k = 0; k < TA_LOECHER; k++)
            if (const float d = laenge(TA_LOCH[k] - ich) + float(s.loch[size_t(k)]) / TAKT * 3.5f; d < nah) nah = d, wo = TA_LOCH[k];
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != i && frei(k) && s.luft[size_t(k)] > .75f && laenge(sp[k].pos - p.pos) < nah * .7f) nah = laenge(sp[k].pos - p.pos), wo = sp[k].pos - feldMitte();
        return lauf(wo, .3f), true;
    }
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != i && sp[k].aktiv && s.schlapp[size_t(k)] && s.luft[n] > .5f && s.traegt[n] < 0 && naechster(sp[k].pos - feldMitte(), [&](int q) { return s.luft[size_t(q)] > .5f && s.traegt[size_t(q)] < 0; }))
            return lauf(sp[k].pos - feldMitte(), 1.2f), true;
    if (s.traegt[n] >= 0) return lauf({}, .4f), true;
    for (auto& q : s.blasen)  // eine Blase für einen Freund mit wenig Luft
        if (q.stups == 0 && q.t > 24 && laenge(q.o - ich) < 2.2f && s.luft[n] > .6f)
            for (int k = 0; k < MAX_SPIELER; k++)
                if (k != i && sp[k].aktiv && s.luft[size_t(k)] < .4f && wach) return e.angriff = s.t % 2, true;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != i && frei(k) && s.traegt[size_t(k)] == TA_GROSS && naechster(sp[k].pos - feldMitte(), [&](int q) { return s.traegt[size_t(q)] < 0; })) return lauf(sp[k].pos - feldMitte(), 1.3f), true;
    // Reihum verteilen: Wer einer Muschel am nächsten ist, bekommt sie
    std::array<bool, TA_MUSCHELN> weg{};
    std::array<bool, 4> hat{};
    for (int runde = 0; runde < MAX_SPIELER; runde++) {
        float gut = 1e9f;
        int wer = -1, was = -1;
        for (int k = 0; k < MAX_SPIELER; k++) {
            if (!frei(k) || s.traegt[size_t(k)] >= 0 || hat[size_t(k)]) continue;
            for (int q = 0; q < TA_MUSCHELN; q++) {
                const auto& mu = s.muschel[size_t(q)];
                if (mu.leer || weg[size_t(q)]) continue;
                const float weit = laenge(taOrt(mu.o) - sp[k].pos), braucht = weit / 3.8f * TAKT;
                const float bis = mu.t >= ZU ? (mu.t + braucht < ZU + AUF - 20 ? 0 : float(ZU + AUF - mu.t + ZU)) : float(ZU - mu.t);
                if (const float a = std::max(braucht, bis) + weit * 4; a < gut) gut = a, wer = k, was = q;
            }
        }
        if (wer < 0) break;
        if (wer == i) {
            const auto& mu = s.muschel[size_t(was)];
            return lauf(mu.o, taOffen(mu) ? .3f : 1.9f), true;
        }
        hat[size_t(wer)] = true, weg[size_t(was)] = true;
    }
    return lauf(V2{kosinus(i * 1.6f), sinus(i * 1.6f)} * 3, .6f), true;
}
}  // namespace sim
