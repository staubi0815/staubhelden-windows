// 4-2 „Die Riesenorgel": Acht Bahnen laufen auf acht große Tasten zu, von links tief bis rechts hoch. Verstaubte Knochlinge
// hüpfen sie im Takt herunter. Kommt einer am goldenen Gitter an und steht dort jemand auf der Taste, pustet die Pfeife
// ihn mit ihrem Ton in die Luft: Aus allen Tönen wird ein Lied. Ein Dicker sitzt auf zwei Gittern und braucht zwei Helden
// zugleich. Wer durchkommt, klaut ein Notenblatt. Lied: „Ode an die Freude" (Beethoven, 1824, gemeinfrei), eigener Satz.
// Was für so viele Helden zu weit auseinanderliegt, spielt die Orgel selbst. Der Stick gilt vom Bild aus: hoch heißt +x
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int VOR = 5, RUHE = 100, FINALE = 9 * TAKT;  // Schläge, bis der erste ankommt. Pause zwischen den Teilen
constexpr float LAEUFT = 4.9f;                         // so schnell ist ein gedachter Held
constexpr float SCHLAG[STUFEN] = {40, 34, 30, 26}, KOMMT[STUFEN] = {7, 6, 5, 4.5f};
constexpr int FENSTER[STUFEN] = {44, 26, 17, 13}, LUFT[STUFEN] = {40, 20, 9, 3}, BLATT[STUFEN] = {12, 8, 6, 4};
struct Ton {
    float schlag;
    int ton;
};
// 0 bis 7 sind g a h c d e f g. Die Melodie braucht e f g, c d und einmal das tiefe g
static const Ton VERS[] = {{0, 5}, {1, 5}, {2, 6}, {3, 7}, {4, 7}, {5, 6}, {6, 5}, {7, 4}, {8, 3}, {9, 3}, {10, 4}, {11, 5}};
static const Ton OFFEN[] = {{12, 5}, {13.5f, 4}, {14, 4}}, ZU[] = {{12, 4}, {13.5f, 3}, {14, 3}};
static const Ton MITTE[] = {{0, 4}, {1, 4}, {2, 5}, {3, 3}, {4, 4},  {5, 5},  {5.5f, 6}, {6, 5},
                            {7, 3}, {8, 4}, {9, 5}, {9.5f, 6}, {10, 5}, {11, 4}, {12, 3}, {13, 4}, {14, 0}};
static const int TERZ[OG_TOENE] = {-1, -1, -1, 5, 2, 3, 4, 5};         // die zweite Stimme zur Melodie
static const int BASS[4] = {0, 1, 0, 2}, BASSM[4] = {2, 0, 1, 2};  // ein tiefer Ton je Takt
float Welt::ogTaste(int k) const { return feldMitte().z + (k - (OG_TOENE - 1) * .5f) * OG_BREIT; }
int Welt::ogAuf(V2 p) const {  // auf dieser Taste steht man hier, -1: daneben
    const float x = p.x - plan.kampf[size_t(std::max(0, kampf))].f.a.x;
    if (x < OG_VORN || x > OG_HINTEN) return -1;
    const int k = int(std::floor((p.z - feldMitte().z) / OG_BREIT + OG_TOENE * .5f));
    return k < 0 || k >= OG_TOENE ? -1 : k;
}
bool Welt::ogLaeuft() const { return spiel.art == SA::Orgel && kampf >= 0 && !gewonnen; }
// Hier ist er gerade: Er hüpft einmal je Schlag. hoch: so weit ist er in der Luft, 0 bis 1
V2 Welt::ogOrt(const OgNote& k, float& hoch) const {
    const auto& o = orgel;
    const float rest = std::max(0.f, (k.wann - o.t) / o.schlag), ganz = std::ceil(rest), teil = ganz - rest;
    const float f = std::clamp(teil * 1.5f, 0.f, 1.f), s = f * f * (3 - 2 * f), b = std::max(0.f, ganz - s);
    hoch = rest > 0 ? sinus(f * 3.1416f) : 0;
    const float quer = std::clamp(4 - rest, 0.f, 1.f);  // drei Schläge vorher ist er auf seiner Bahn
    const float bahn = k.von + (k.ton - k.von) * quer * quer * (3 - 2 * quer) + (k.breit ? .5f : 0.f);
    return {plan.kampf[size_t(std::max(0, kampf))].f.a.x + OG_GITTER + b * (OG_LAUF / o.kommt),
            feldMitte().z + (bahn - (OG_TOENE - 1) * .5f) * OG_BREIT};
}
void Welt::ogTeil() {  // Noten für diesen Abschnitt, und für wen sie gedacht sind
    auto& o = orgel;
    const int n = spielerzahl(), st = int(stufe), teil = spiel.runde;
    o.note.clear();
    auto dazu = [&](float schlag, int ton, int stimme, bool breit = false) {
        OgNote k;
        k.wann = (schlag + VOR) * o.schlag, k.ton = k.von = int8_t(ton), k.stimme = int8_t(stimme), k.breit = breit;
        o.note.push_back(k);
    };
    for (int zeile = 0; zeile < 2; zeile++) {
        const float ab = zeile * 16.f;
        const bool mitte = teil == 3 && zeile == 0;
        // Zu zweit beginnt der letzte Takt ab dem zweiten Teil mit einem Dicken
        const float dick = n > 1 && teil > 1 && !mitte ? ab + 12 : -9;
        auto satz = [&](const Ton* a, size_t wie) {
            for (size_t k = 0; k < wie; k++) {
                const float wo = ab + a[k].schlag;
                if (wo == dick)
                    dazu(wo, a[k].ton == 5 ? 4 : 3, 0, true);
                else if (wo < dick - 1.6f || wo > dick + 1.6f)
                    dazu(wo, a[k].ton, 0);
            }
        };
        if (mitte)
            satz(MITTE, std::size(MITTE));
        else
            satz(VERS, std::size(VERS)), zeile || teil == 3 ? satz(ZU, std::size(ZU)) : satz(OFFEN, std::size(OFFEN));
        const size_t bis = o.note.size();
        for (size_t k = 0; k < bis; k++) {  // zweite Stimme auf jedem zweiten Schlag
            const float wo = o.note[k].wann / o.schlag - VOR;
            if (teil < 2 || n < 2 || o.note[k].breit || wo < ab || std::fmod(wo, 2.f) > .01f || TERZ[o.note[k].ton] < 0) continue;
            dazu(wo, TERZ[o.note[k].ton], 1);
        }
        for (int t = 0; t < 4; t++)  // Bass, damit auch links etwas los ist
            if (const float wo = ab + t * 4 + (n > 2 ? 0 : 2); n > 1 && std::fabs(wo - dick) > 1.6f)
                dazu(wo, (mitte ? BASSM : BASS)[t], 2);
    }
    std::stable_sort(o.note.begin(), o.note.end(), [](auto& a, auto& b) { return a.wann < b.wann; });
    // Wer schafft was? Reihum bekommt es, wer am nächsten steht. Passt es nicht, spielt die Orgel es selbst
    struct Dran {
        float ton, frei = -99;
        int viel = 0;
    };
    std::array<Dran, 4> g;
    for (int i = 0; i < n; i++) g[size_t(i)].ton = (i + .5f) * OG_TOENE / n - .5f;
    auto wer = [&](int ton, float wann, int ausser) {
        int best = -1, wenig = 9999;
        float wert = 1e9f;
        for (int i = 0; i < n; i++) wenig = std::min(wenig, g[size_t(i)].viel);
        for (int i = 0; i < n; i++) {
            const auto& q = g[size_t(i)];
            const float weit = std::max(0.f, std::fabs(q.ton - ton) * OG_BREIT - 1.f);  // der Rand der Taste genügt
            if (i == ausser || wann - q.frei < (weit > 0 ? weit / LAEUFT * TAKT + LUFT[st] + (n == 1 ? 9 : 0) : 0.f)) continue;
            if (const float w = weit + .4f * float(q.viel - wenig); w < wert) wert = w, best = i;
        }
        return best;
    };
    o.soll = o.getroffen = 0;
    int nummer = 0;
    for (auto& k : o.note) {
        const int a = wer(k.ton, k.wann, -1), b = k.breit && a >= 0 ? wer(k.ton + 1, k.wann, a) : -1;
        const bool doppelt = std::any_of(o.note.begin(), o.note.end(), [&](auto& q) { return &q < &k && q.wer >= 0 && q.ton == k.ton && k.wann - q.wann < 1; });
        if (a < 0 || (k.breit && b < 0) || doppelt) continue;
        k.wer = int8_t(a), g[size_t(a)] = {float(k.ton), k.wann, g[size_t(a)].viel + 1};
        if (b >= 0) k.wer2 = int8_t(b), g[size_t(b)] = {float(k.ton + 1), k.wann, g[size_t(b)].viel + 1};
        o.soll++;
        if (st > 0 && teil == 3 && !k.breit && ++nummer % 5 == 0) k.von = int8_t(k.ton + (k.ton > 3 ? -1 : 1));  // der wechselt die Bahn
    }
}
void Welt::ogStarten() {
    const Orgel alt = orgel;
    orgel = Orgel{};
    auto& o = orgel;
    const int st = int(stufe);
    const float ruhig = 1 + .07f * std::min(3, hart() ? 0 : pech);
    o.saat = zufall.n();
    o.da = true, o.schlag = std::round(SCHLAG[st] * ruhig), o.kommt = KOMMT[st];
    o.fenster = FENSTER[st] + (hart() ? 0 : 4 * std::min(3, pech));
    o.blatt = o.voll = BLATT[st] + (hart() ? 0 : 2 * std::min(3, pech)) + (spielerzahl() == 1 ? 2 : 0);
    o.pause = 50, o.zusammen = haltepunkt ? alt.zusammen : 0;
    const float x = plan.kampf[size_t(kampf)].f.a.x + (OG_VORN + OG_HINTEN) * .5f;
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        if (sp[i].z == SZ::Blase) befreie(i, -1);  // während der Orgel springt Y, da könnte ihm niemand helfen
        const float z = feldMitte().z + ((nr++ + .5f) / spielerzahl() - .5f) * OG_TOENE * OG_BREIT;
        if (std::fabs(sp[i].pos.x - x) > 7) sp[i].pos = {x, z};
        o.auf[size_t(i)] = -1, o.seit[size_t(i)] = 0;
    }
}
void Welt::ogTrifft(OgNote& k, int i, int zweiter) {
    auto& o = orgel;
    k.z = 1, k.t = 0, k.genau = o.seit[size_t(i)] < 16 && o.t - k.wann < 12;
    o.getroffen++, o.kette++;
    o.klingt[size_t(k.ton)] = 20;
    gutschrift(i, k.genau ? 3 : 2);
    if (zweiter >= 0) gutschrift(zweiter, 3), o.klingt[size_t(k.ton + 1)] = 20, o.zusammen++;
    float h;
    melde(EA::OgTon, ogOrt(k, h), float(k.ton), El::Kein, {k.breit ? 2.f : k.genau ? 1.f : 0.f, float(o.kette)});
}
bool Welt::ogSpiel() {
    auto& o = orgel;
    auto& s = spiel;
    for (int& k : o.klingt) k = std::max(0, k - 1);
    for (int i = 0; i < MAX_SPIELER; i++) {  // wer steht worauf und seit wann. Ein Hopser auf der Taste zählt mit
        const int k = sp[i].aktiv && sp[i].y < 2 ? ogAuf(sp[i].pos) : -1;
        auto &a = o.auf[size_t(i)], &seit = o.seit[size_t(i)];
        seit = k == a ? seit + 1 : 0;
        if (k >= 0 && k != a) melde(EA::OgTritt, sp[i].pos, float(k));
        a = k;
    }
    auto steht = [&](int ton, int ausser = -1) {
        int best = -1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (i != ausser && o.auf[size_t(i)] == ton && (best < 0 || o.seit[size_t(i)] < o.seit[size_t(best)])) best = i;
        return best;
    };
    if (helfer && !o.engel) o.engel = true, o.voll += 3, o.blatt += 3;  // der Schutzengel kommt erst nach dem Scheitern dazu
    if (o.fertig) return ++o.fertig < OG_FERTIG;
    if (o.finale) {  // auf jedem Gitter tanzt einer: Lauft über alle Tasten!
        o.finale++;
        int da = 0;
        for (int k = 0; k < OG_TOENE; k++) {
            auto& r = o.reihen[size_t(k)];
            auto& t = o.neu[size_t(k)];
            if (t < 60) t++;
            if (r && t >= 30 && o.finale > 80)
                if (const int i = steht(k); i >= 0) {
                    r--, t = 0, o.klingt[size_t(k)] = 20, o.kette++;
                    gutschrift(i, 2);
                    melde(EA::OgTon, {plan.kampf[size_t(kampf)].f.a.x + OG_GITTER, ogTaste(k)}, float(k), El::Kein, {3, float(o.kette)});
                }
            da += r;
        }
        if (da && o.finale < FINALE) return true;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, 10);
        o.fertig = 1;
        melde(EA::OgFertig, feldMitte(), float(da));
        return true;
    }
    if (o.pause > 0) {
        if (--o.pause) return true;
        s.runde = haltepunkt + 1, s.t = 0, o.t = 0;
        ogTeil();
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
    }
    const int vorher = int(o.t / o.schlag);
    o.t++;
    if (const int jetzt = int(o.t / o.schlag); jetzt != vorher || o.t == 1) melde(EA::OgTakt, feldMitte(), float(jetzt - VOR), El::Kein, {float(s.runde), 0});
    bool offen = false;
    for (auto& k : o.note) {
        if (k.z) {
            k.t++;
            continue;
        }
        offen = true;
        if (o.t < k.wann) continue;
        if (k.wer < 0) {  // spielt die Orgel selbst
            k.z = 3;
            melde(EA::OgTon, {plan.kampf[size_t(kampf)].f.a.x + OG_GITTER, ogTaste(k.ton)}, float(k.ton), El::Kein, {-1, 0});
            continue;
        }
        const int a = steht(k.ton), b = k.breit ? steht(k.ton + 1, a) : -1;
        if (a >= 0 && (!k.breit || b >= 0)) {
            ogTrifft(k, a, b);
            continue;
        }
        if (o.t < k.wann + (o.fenster + (helfer ? 10 : 0)) * (k.breit ? 1.5f : 1.f)) continue;
        k.z = 2, k.t = 0, o.kette = 0, o.blatt--;
        melde(EA::OgKlaut, {plan.kampf[size_t(kampf)].f.a.x + OG_GITTER, ogTaste(k.ton)}, float(k.ton), El::Kein, {float(o.blatt), 0});
        if (o.blatt > 0) continue;
        if (stufe == Stufe::Leicht)  // auf Leicht liegt immer noch eins da
            o.blatt = 1;
        else {
            neuerVersuch();
            return true;
        }
    }
    if (offen || o.t < o.note.back().wann + 50) return true;
    const float quote = o.soll ? float(o.getroffen) / o.soll : 1.f;
    // Auf Leicht geht das letzte Blatt nie verloren. Dafür kommt der Teil noch einmal, wenn kaum ein Ton saß. Spielt niemand, kommt er auf jeder Stufe noch einmal
    const bool nochmal = !gelenkt() || (stufe == Stufe::Leicht && quote < .34f && o.wieder < 2);
    melde(EA::OgTeil, feldMitte(), float(s.runde), El::Kein, {quote, nochmal ? 1.f : 0.f});
    if (nochmal) {
        o.wieder++, o.lob = false, o.pause = RUHE, o.blatt = o.voll;
        return true;
    }
    o.wieder = 0;
    if (letzteRunde(3)) {
        o.finale = 1, o.kette = 0;
        o.reihen.fill(spielerzahl() > 2 ? 3 : spielerzahl() > 1 ? 2 : 1), o.neu.fill(60);
        melde(EA::OgFinale, feldMitte());
        return true;
    }
    haltepunkt = s.runde, o.lob = true;
    o.pause = RUHE, o.blatt = std::min(o.voll, o.blatt + 2);
    return true;
}
// Vor dem ersten Ton und am Schluss gilt der Stick nicht: Da schwenkt die Kamera
void Welt::ogEingabe(int i, Eingabe& e) const {
    const auto& o = orgel;
    V2 weg{-e.weg.z, e.weg.x};
    if (spiel.t == 0) weg = {};
    if (o.fertig) {  // Verbeugung: alle kommen in die Mitte, dort bleiben sie auch im Bild, wenn die Kamera zurückschwenkt
        const V2 d = V2{plan.kampf[size_t(kampf)].f.a.x + 6.4f - (i % 2) * 1.4f, feldMitte().z + (i - 1.5f) * 1.7f} - sp[i].pos;
        weg = laenge(d) > 1 ? norm(d) : laenge(d) > .25f ? d : V2{};
    }
    const float x = sp[i].pos.x - plan.kampf[size_t(kampf)].f.a.x;  // auf den Tasten bleiben
    if (x > OG_HINTEN - .5f) weg.x = std::min(weg.x, (OG_HINTEN - .5f - x) * 2);
    if (x < OG_VORN + .5f) weg.x = std::max(weg.x, (OG_VORN + .5f - x) * 2);
    if (const float quer = sp[i].pos.z - feldMitte().z, rand = OG_TOENE * OG_BREIT / 2 - .3f; std::fabs(quer) > rand)
        weg.z = quer > 0 ? std::min(weg.z, (rand - quer) * 2) : std::max(weg.z, (-rand - quer) * 2);
    e.weg = weg;
}
// Jeder läuft zu der Taste, die für ihn gedacht ist. Hat er Zeit, hilft er dort, wo keiner steht
bool Welt::ogComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& o = orgel;
    if (spiel.art != SA::Orgel || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (o.fertig || o.pause > 0) return true;
    int nr = 0, hin = -1;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    auto frei = [&](int ton) {
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != i && o.auf[size_t(k)] == ton) return false;
        return true;
    };
    if (o.finale) {
        float nah = 99;
        for (int k = 0; k < OG_TOENE; k++)
            if (const float d = std::fabs(ogTaste(k) - p.pos.z); o.reihen[size_t(k)] && d < nah && frei(k)) nah = d, hin = k;
    } else
        for (size_t k = 0; k < o.note.size() && hin < 0; k++) {
            const auto& q = o.note[k];
            if (q.z || q.wer < 0) continue;
            const float bald = q.wann - o.t;
            if (bald > 6 * o.schlag) break;
            const bool mein = q.wer == nr || q.wer2 == nr;
            const uint32_t h = (uint32_t(k) * 2654435761u ^ uint32_t(i + 1) * 40503u ^ o.saat) * 2246822519u;
            if (mein && float(h >> 8 & 1023) / 1023 > .62f + .38f * koennen) continue;  // übersehen
            if (mein)
                hin = q.wer == nr ? q.ton : q.ton + 1;
            else if (bald < o.schlag * .5f && !q.breit && frei(q.ton) && std::fabs(ogTaste(q.ton) - p.pos.z) < OG_BREIT * 1.6f)
                hin = q.ton;
        }
    if (hin < 0) return true;
    V2 d{plan.kampf[size_t(kampf)].f.a.x + (OG_VORN + OG_HINTEN) * .5f + (nr % 2 ? .8f : -.8f) - p.pos.x, ogTaste(hin) - p.pos.z};
    if (std::fabs(d.z) > .4f) d.x *= .2f;
    if (laenge(d) < .35f) return true;
    const V2 b = laenge(d) > 1 ? norm(d) : d;
    e.weg = {b.z, -b.x};  // vom Bild aus, wie ein Mensch
    return true;
}
}  // namespace sim
