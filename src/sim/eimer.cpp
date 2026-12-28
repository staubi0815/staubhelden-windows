// 6-2 Eimerkette: Links läuft der Hahn, rechts trennt ein Glutstrom die Grubenmäuse vom Rest. Volle Eimer sind zu schwer zum Springen,
// über den Graben kommen sie nur geworfen. Wasser macht aus Lava Stein, und wer genug gießt, baut eine Brücke.
// Orte: x vom linken Rand des Platzes, z von seiner Mitte
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int PAUSE = 170, BLASE_ALLE[STUFEN] = {1000, 720, 560, 420}, BLASE_REIFT[STUFEN] = {260, 210, 180, 150};
constexpr int HAELT[STUFEN] = {0, 46, 32, 22};  // so viele Sekunden bleibt der Stein liegen, 0: für immer
constexpr float WURF_WEIT = 11, FANG = 1.7f, GUSS = 1.55f, GUSS_WEIT = 3.4f;
}  // namespace
int eiGraeben(int runde) { return runde > 2 ? 2 : 1; }
float eiBreit(int runde) { return runde > 1 ? 7 : 5; }
bool Welt::eiLaeuft() const { return spiel.art == SA::Eimer && kampf >= 0 && !gewonnen; }
int Welt::eiTraegt(int i) const {
    if (spiel.art == SA::Eimer)
        for (size_t k = 0; k < eimer.e.size(); k++)
            if (eimer.e[k].z == 1 && eimer.e[k].wer == i) return int(k);
    return -1;
}
void Welt::eiRand(V2& p, float r) const {
    for (auto& k : plan.kampf)
        if (const V2 m = V2{k.f.a.x, k.f.mitte().z} + EI_QUELLE, d = p - m; k.spiel == SA::Eimer && laenge(d) < EI_QUELLE_R + r) p = m + (laenge(d) > .01f ? norm(d) : V2{1, 0}) * (EI_QUELLE_R + r);
    if (eiLaeuft() && eimer.fertig < 2) return;
    for (auto& k : plan.kampf) {
        if (k.spiel != SA::Eimer || !k.f.drin(p, -1)) continue;
        const bool danach = eimer.fertig || kampfZahl > int(&k - plan.kampf.data());
        const float x = p.x - k.f.a.x, z = p.z - k.f.mitte().z;
        if (!danach) {
            if (x > EI_G1 - r) p.x = k.f.a.x + EI_G1 - r;
            continue;
        }
        for (auto [a, b] : {std::pair{EI_G1, EI_G1 + EI_GRABEN}, {EI_G2, EI_G2 + EI_GRABEN}, {EI_STROM, EI_STROM + eiBreit(3)}}) {
            if (x < a - r || x > b + r || std::fabs(z) < EI_STEG - r) continue;
            if (std::fabs(z) < EI_STEG + .3f) p.z = k.f.mitte().z + std::clamp(z, -EI_STEG + r, EI_STEG - r);
            else p.x += std::clamp((x < (a + b) / 2 ? a - r : b + r) - x, -.4f, .4f);
        }
    }
}
void Welt::eiRunde() {
    auto& s = eimer;
    s.kr.anlegen(EI_LANG, EI_QUER);
    s.kr.flaeche(EI_G1, EI_G1 + EI_GRABEN, 99, 0);
    if (eiGraeben(spiel.runde) > 1) s.kr.flaeche(EI_G2, EI_G2 + EI_GRABEN, 99, 0);
    s.kr.flaeche(EI_STROM, EI_STROM + eiBreit(spiel.runde), 99, 0);
    s.blase = {}, s.steht = 0, s.uhr = 0, s.vorn = {EI_STROM - .6f, 0};
}
void Welt::eiStarten() {
    eimer = Eimerkette{}, hopser = Hopser{};
    spiel.runde = std::min(haltepunkt, EI_RUNDEN - 1) + 1;
    eimer.maeuse = spiel.runde - 1;
    eiRunde();
    eimer.e.resize(size_t(std::max(2, spielerzahl() + 1)));
    for (size_t k = 0; k < eimer.e.size(); k++) eimer.e[k].o = eiHeim(int(k));
    melde(EA::EiLos, lavaOrt({EI_STROM, 0}), float(spiel.runde));
}
V2 Welt::eiHeim(int k) const { return {6, -5 + 1.5f * float(k)}; }
float Welt::eiBlaseReif() const { return std::min(1.f, float(eimer.blase.t) / float(BLASE_REIFT[int(stufe)])); }
void Welt::eiZurueck(int k) {  // in die Lava gefallen: ein neuer steht am Hahn
    auto& q = eimer.e[size_t(k)];
    melde(EA::EiWeg, lavaOrt(q.o));
    q = EiEimer{}, q.o = eiHeim(k);
}
void Welt::eiWirft(int i) {
    auto& s = eimer;
    auto& p = sp[size_t(i)];
    auto& q = s.e[size_t(eiTraegt(i))];
    const V2 o = lavaO(i);
    if (!q.voll && laenge(o - EI_QUELLE) < EI_NAH + 1.5f) return melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_FUELLEN), 0});  // noch leer: erst volllaufen lassen
    int wen = -1;
    float best = 1e9f;
    for (int k = 0; k < MAX_SPIELER; k++) {
        const V2 d = lavaO(k) - o;
        const float l = laenge(d);
        if (k == i || !sp[size_t(k)].aktiv || sp[size_t(k)].z == SZ::Blase || eiTraegt(k) >= 0 || hopser.fliegt[size_t(k)] || l > WURF_WEIT || l < 1.2f) continue;
        const float w = punkt(norm(d), p.blick);
        if (w < .55f) continue;
        if (l * (1.8f - w) < best) best = l * (1.8f - w), wen = k;
    }
    V2 nach = o + p.blick * 5.f;
    bool weich = false;
    if (wen >= 0)
        nach = lavaO(wen);
    else
        for (int g = 0; g < eiGraeben(spiel.runde); g++) {  // sonst in den Aschehaufen hinter dem Graben
            const V2 a = eiAsche(g);
            if (laenge(a - o) < WURF_WEIT && a.x > o.x && punkt(norm(a - o), p.blick) > .4f) nach = a + V2{0, .5f * float(eiTraegt(i) % 3 - 1)}, weich = true;
        }
    if (wen < 0 && !weich)  // nie von selbst über den Strom, dort käme keiner mehr an ihn heran
        nach.x = std::clamp(nach.x, 1.f, std::max(EI_STROM - 1, o.x)), nach.z = std::clamp(nach.z, -EI_QUER / 2 + 1, EI_QUER / 2 - 1);
    q.z = 2, q.t = 0, q.wer = i, q.zu = wen, q.von = o, q.nach = nach, q.weich = weich;
    melde(EA::EiWirft, p.pos, float(i), El::Kein, lavaOrt(nach));
}
V2 Welt::eiAsche(int graben) const { return {(graben ? EI_G2 : EI_G1) + EI_GRABEN + 2.2f, graben ? 3.f : -3.f}; }
// Vor den Füßen Lava im Glutstrom? Dann dorthin
bool Welt::eiGussOrt(int i, V2& wo) const {
    const V2 o = lavaO(i), b = sp[size_t(i)].blick;
    if (const auto& bl = eimer.blase; bl.t > 0 && laenge(bl.o - o) < 3.4f && punkt(norm(bl.o - o), b) > .3f) return wo = bl.o, true;
    const auto& kr = eimer.kr;
    const float vorn = o.x > EI_STROM - 1.7f ? -2.f : .4f;  // dicht am Strom wird immer gegossen, egal wohin man schaut
    float best = 1e9f;
    for (int k = 0; k < kr.nx * kr.nz; k++) {  // die nächste Lava nach vorn, am liebsten geradeaus
        const V2 q = kr.ort(k), d = q - o;
        if (kr.halt[size_t(k)] || q.x < EI_STROM || q.x > EI_STROM + eiBreit(spiel.runde) || std::fabs(d.x) > GUSS_WEIT || std::fabs(d.z) > GUSS_WEIT) continue;
        const float l = laenge(d), v = punkt(norm(d), b);
        if (l < GUSS_WEIT && v > vorn && l * (2.4f - 1.8f * v) < best) best = l * (2.4f - 1.8f * v), wo = q + norm(d) * 1.1f;
    }
    wo.x = std::min(wo.x, EI_STROM + eiBreit(spiel.runde) - .5f);
    return best < 1e8f;
}
// A: gießen, werfen oder aufheben. Y: aufheben oder abstellen
void Welt::eiHeld(int i, bool neuA, bool neuY) {
    auto& s = eimer;
    auto& p = sp[size_t(i)];
    if (s.fertig || p.z == SZ::Blase || !(neuA || neuY)) return;
    if (neuA && !neuY && (s.steht || wellenPause > 0) && eiTraegt(i) >= 0) return;
    const V2 o = lavaO(i);
    if (const int k = eiTraegt(i); k >= 0) {
        auto& q = s.e[size_t(k)];
        if (neuY) {
            const V2 da = o + p.blick * .7f;
            q.z = 0, q.t = 0, q.o = s.kr.fest(da) ? da : o;
            return void(melde(EA::EiSteht, lavaOrt(q.o), float(i)));
        }
        V2 wo;
        if (!q.voll || !eiGussOrt(i, wo)) return eiWirft(i);
        q.voll = false, q.t = 0;
        const int sek = HAELT[int(stufe)];
        const float mehr = (spiel.runde == 1 ? 1.5f : 1.f) * (1 + .25f * float(4 - spielerzahl())) * (helfer ? 1.4f : 1.f) * (1 + float(std::max(0, s.uhr - KR_ZAEH)) / float(KR_ZAEH));
        const uint16_t haelt = sek ? uint16_t(std::min(60000.f, float(sek * TAKT) * mehr)) : KR_FEST;
        if (s.blase.t > 0 && laenge(s.blase.o - wo) < 1.9f) {  // die Blase wird zu Fels
            s.kr.scheibe(s.blase.o, 1.5f, KR_FEST);
            melde(EA::EiBlaseFest, lavaOrt(s.blase.o), float(i));
            s.blase = {}, gutschrift(i, 4), teamPunkte++;
        }
        const int n = s.kr.scheibe(wo, GUSS, haelt);
        gutschrift(i, 3), s.guss++;
        return void(melde(EA::EiGiesst, lavaOrt(wo), float(i), El::Kein, {float(n), wo.x < s.vorn.x - 1.2f || laenge(wo - s.vorn) > 5 ? 1.f : 0.f}));
    }
    int was = -1;
    float nah = 1.75f;
    for (size_t k = 0; k < s.e.size(); k++)
        if (s.e[k].z == 0 && laenge(s.e[k].o - o) - (s.e[k].voll ? .3f : 0) < nah) nah = laenge(s.e[k].o - o) - (s.e[k].voll ? .3f : 0), was = int(k);
    if (was < 0) return void(melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_EIMER), 0}));
    s.e[size_t(was)].z = 1, s.e[size_t(was)].wer = i, s.e[size_t(was)].t = 0;
    melde(EA::EiNimmt, p.pos, float(i));
}
bool Welt::eiBruecke() const {  // führt Stein von Ufer zu Ufer?
    const auto& kr = eimer.kr;
    const int ab = int(EI_STROM / KR_M) - 1, bis = int((EI_STROM + eiBreit(spiel.runde)) / KR_M);
    std::vector<char> da(kr.halt.size());
    std::vector<int> r;
    for (int z = 1; z < kr.nz - 1; z++) r.push_back(z * kr.nx + ab), da[size_t(r.back())] = 1;
    for (size_t n = 0; n < r.size(); n++) {
        const int k = r[n], x = k % kr.nx;
        if (x >= bis) return true;
        for (int q : {k + 1, k - 1, k + kr.nx, k - kr.nx})
            if (q >= 0 && q < kr.nx * kr.nz && q % kr.nx >= ab && !da[size_t(q)] && kr.halt[size_t(q)]) da[size_t(q)] = 1, r.push_back(q);
    }
    return false;
}
// So weit rechts kommt man trockenen Fußes, dort gießen die Computerfreunde weiter. Dazu die Wege hin und zurück, immer eine Zelle vom Rand weg
static void eiWege(Eimerkette& s) {
    const auto& kr = s.kr;
    const int ab = int(EI_STROM / KR_M) - 3, n = kr.nx * kr.nz;
    const auto sicher = [&](int k) {
        const int x = k % kr.nx, z = k / kr.nx;
        if (x < ab || z < 3 || z > kr.nz - 4) return false;
        for (int q : {k, k + 1, k - 1, k + kr.nx, k - kr.nx})
            if (kr.halt[size_t(q)] < 100) return false;
        return true;
    };
    const auto flute = [&](std::vector<uint16_t>& feld, std::vector<int> r) {
        feld.assign(size_t(n), 0);
        for (int k : r) feld[size_t(k)] = 1;
        for (size_t m = 0; m < r.size(); m++)
            for (int e : {1, -1, kr.nx, -kr.nx})
                if (const int q = r[m] + e; q >= 0 && q < n && !feld[size_t(q)] && sicher(q)) feld[size_t(q)] = uint16_t(feld[size_t(r[m])] + 1), r.push_back(q);
        return r;
    };
    std::vector<int> ufer;
    for (int z = 3; z < kr.nz - 3; z++) ufer.push_back(z * kr.nx + ab);
    float wert = -1e9f;
    int best = kr.nz / 2 * kr.nx + ab;
    for (int k : flute(s.heim, ufer))
        if (const V2 o = kr.ort(k); o.x - .12f * std::fabs(o.z) > wert) wert = o.x - .12f * std::fabs(o.z), best = k;
    s.vorn = kr.ort(best);
    flute(s.hin, {best});
}
void Welt::eiFlug() {  // Eimer füllen sich, fliegen, landen. Das läuft auch weiter, wenn die Brücke schon steht
    auto& s = eimer;
    bool drueben = false;  // ein Held am anderen Ufer
    for (int i = 0; i < MAX_SPIELER; i++) drueben |= sp[size_t(i)].aktiv && lavaO(i).x > EI_STROM + eiBreit(spiel.runde) - 1;
    for (size_t k = 0; k < s.e.size(); k++) {
        auto& q = s.e[k];
        q.t++;
        if (q.z == 1) {
            auto& p = sp[size_t(q.wer)];
            q.o = lavaO(q.wer);
            if (!p.aktiv || p.z == SZ::Blase) q.z = 0, q.t = 0;
            if (!q.voll && laenge(q.o - EI_QUELLE) < EI_NAH) {
                if (++q.fuellt >= (s.maeuse ? 22 : 30)) q.voll = true, q.fuellt = 0, melde(EA::EiVoll, p.pos, float(q.wer));
            } else
                q.fuellt = 0;
        } else if (q.z == 0) {
            if (!s.kr.fest(q.o) || (!drueben && q.o.x > EI_STROM + eiBreit(spiel.runde) - .3f && !s.steht && !s.fertig)) eiZurueck(int(k));
        } else {
            if (q.zu >= 0 && sp[size_t(q.zu)].aktiv && !hopser.fliegt[size_t(q.zu)]) q.nach = lavaO(q.zu);  // er fliegt ihm nach
            q.o = q.von + (q.nach - q.von) * (float(q.t) / EI_FLUG);
            if (q.t < EI_FLUG) continue;
            q.t = 0, q.o = q.nach;
            const int z = q.zu;
            if (z >= 0 && sp[size_t(z)].aktiv && sp[size_t(z)].z != SZ::Blase && eiTraegt(z) < 0 && !hopser.fliegt[size_t(z)] && laenge(lavaO(z) - q.o) < FANG) {
                q.z = 1;
                const int von = q.wer;
                q.wer = z;
                if (q.voll) gutschrift(von, 2), gutschrift(z, 1), s.kette++;
                melde(EA::EiFaengt, sp[size_t(z)].pos, float(z), El::Kein, {q.voll ? 1.f : 0.f, float(von)});
                continue;
            }
            q.z = 0;
            if (!s.kr.fest(q.o)) {
                eiZurueck(int(k));
                continue;
            }
            melde(q.weich || !q.voll ? EA::EiLandet : EA::EiPlatsch, lavaOrt(q.o), float(q.wer));
            if (!q.weich) q.voll = false;
        }
    }
}
bool Welt::eiSpiel() {
    auto& s = eimer;
    const int st = int(stufe);
    eiFlug();
    if (s.fertig) return ++s.fertig < EI_FERTIG;
    s.uhr++;
    if (s.steht) {  // die Maus rennt herüber
        if (++s.steht < PAUSE) return true;
        spiel.runde++;
        eiRunde();
        for (size_t k = 0; k < s.e.size(); k++)
            if (s.e[k].z != 1 && s.e[k].o.x > EI_STROM - 1) eiZurueck(int(k));
            else if (s.e[k].z != 1 && !s.kr.fest(s.e[k].o)) s.e[k].o = s.kr.naechster(s.e[k].o, EI_STROM - 1);  // hier ist jetzt ein neuer Graben
        for (int i = 0; i < MAX_SPIELER; i++) {
            if (!sp[size_t(i)].aktiv || hopser.fliegt[size_t(i)]) continue;
            if (const V2 o = lavaO(i); o.x > EI_STROM - .3f) auftauchen(i, lavaOrt({EI_STROM - 2.5f, -3 + 2.f * float(i)}), false);
            else if (!s.kr.fest(o) || !s.kr.fest(o - sp[size_t(i)].blick * .3f)) auftauchen(i, lavaOrt(s.kr.naechster(o, EI_STROM - 1)), true);
        }
        melde(EA::EiRunde, lavaOrt({EI_STROM, 0}), float(spiel.runde));
        return true;
    }
    s.kr.takt();
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (!p.aktiv || p.z == SZ::Blase || hopser.fliegt[size_t(i)] || p.y > .05f || p.z == SZ::Luft || p.z == SZ::Rolle) continue;
        const V2 o = lavaO(i);
        if (s.kr.fest(o) || s.kr.fest(o - p.blick * .3f)) continue;
        if (const int k = eiTraegt(i); k >= 0) eiZurueck(k);
        melde(EA::KrHeiss, p.pos, float(i));
        auftauchen(i, lavaOrt(s.kr.naechster(o, o.x + .3f)), true);
    }
    // Lavablasen fressen Löcher in die Brücke
    auto& b = s.blase;
    if (b.t > 0) {
        if (++b.t > BLASE_REIFT[st]) {
            melde(EA::EiBlasePlatzt, lavaOrt(b.o));
            s.kr.scheibe(b.o, 1.5f, 0);
            b = {};
        }
    } else if (spiel.runde > 1 && ++b.warte > BLASE_ALLE[st] * ((helfer ? 4 : 3) + (spielerzahl() == 1 ? 2 : 0)) / 3) {
        std::vector<int> da;
        for (int k = 0; k < s.kr.nx * s.kr.nz; k++)
            if (const V2 o = s.kr.ort(k); o.x > EI_STROM + 1 && o.x < EI_STROM + eiBreit(spiel.runde) - 1 && std::fabs(o.z) < EI_QUER / 2 - 2 && s.kr.halt[size_t(k)] && s.kr.halt[size_t(k)] != KR_FEST) da.push_back(k);
        b.warte = 0;
        if (!da.empty()) b.t = 1, b.o = s.kr.ort(da[zufall.n() % da.size()]), melde(EA::EiBlase, lavaOrt(b.o));
    }
    if (s.uhr % 10 == 1) eiWege(s);
    if (!eiBruecke()) return true;
    s.steht = 1, s.maeuse++, s.blase = {};
    s.weg = s.vorn.z;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) gutschrift(i, 6);
    teamPunkte += 2 * anteil(Art::Knochling);
    for (auto& h : s.kr.halt)  // jetzt hält sie
        if (h) h = KR_FEST;
    s.kr.stand++;
    if (!letzteRunde(EI_RUNDEN)) {
        haltepunkt = spiel.runde;
        melde(EA::EiBruecke, lavaOrt({EI_STROM + eiBreit(spiel.runde) / 2, s.weg}), float(s.maeuse));
        return true;
    }
    s.fertig = 1;
    s.kr.flaeche(EI_G1, EI_STROM + eiBreit(3), EI_STEG + .3f, KR_FEST);  // hier geht es weiter
    for (int i = 0; i < MAX_SPIELER; i++)  // wer weiter außen auf der Brücke steht, kommt auf den breiten Steg
        if (sp[size_t(i)].aktiv && !hopser.fliegt[size_t(i)] && lavaO(i).x > EI_STROM && lavaO(i).x < EI_STROM + eiBreit(3) && std::fabs(lavaO(i).z) > EI_STEG - .4f)
            auftauchen(i, lavaOrt({lavaO(i).x, std::clamp(lavaO(i).z, -EI_STEG + 1, EI_STEG - 1)}), false);
    melde(EA::EiFertig, lavaOrt({EI_STROM + 3.5f, 0}), float(s.maeuse));
    return true;
}
// Holt Wasser, wirft über den Graben, gießt vorn weiter und bringt leere Eimer zurück
bool Welt::eiComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = eimer;
    const auto& p = sp[size_t(i)];
    if (!eiLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (hopser.fliegt[size_t(i)]) return true;
    const V2 o = lavaO(i);
    if (s.fertig || s.steht) return e.weg = o.x > EI_STROM - 1 && !s.fertig ? V2{-1, 0} : V2{}, true;
    const uint32_t h = (uint32_t(s.uhr / 30) * 2654435761u + uint32_t(i + 5) * 40503u) >> 16;
    if (float(h % 100) > 45 + 60 * koennen) return true;  // träumt kurz
    const bool tipp = !p.vorher.angriff;
    const int graeben = eiGraeben(spiel.runde);
    auto graben = [&](float von, float nach) {  // der nächste Graben auf dem Weg dorthin, -1: keiner
        int best = -1;
        for (int g = 0; g < graeben; g++) {
            const float x = (g ? EI_G2 : EI_G1) + EI_GRABEN / 2;
            if ((von < x) != (nach < x) && (best < 0 || std::fabs(x - von) < std::fabs((best ? EI_G2 : EI_G1) + EI_GRABEN / 2 - von))) best = g;
        }
        return best;
    };
    auto hin = [&](V2 z) {  // hinlaufen, mit freien Händen oder leerem Eimer auch hüpfen
        const V2 d = z - o;
        e.weg = laenge(d) > .3f ? norm(d) : d;
        if (o.x > EI_STROM - 1.6f && std::max(o.x, z.x) > EI_STROM && p.z != SZ::Luft) {  // am Strom und auf der Brücke von Zelle zu Zelle
            const auto& feld = z.x > EI_STROM - 1.5f ? s.hin : s.heim;
            const int k0 = s.kr.zelle(o);
            int k = -1;
            uint16_t w = 65535;
            if (k0 >= 0 && !feld.empty())
                for (int dz = -1; dz <= 1; dz++)
                    for (int dx = -1; dx <= 1; dx++)
                        if (const int q = k0 + dz * s.kr.nx + dx; q >= 0 && q < int(feld.size()) && feld[size_t(q)] && feld[size_t(q)] < w) w = feld[size_t(q)], k = q;
            if (k >= 0 && w > 1) e.weg = norm(s.kr.ort(k) - o);
            if (z.x > EI_STROM - 1.5f || o.x > EI_STROM) return;
        }
        const int g = graben(o.x, z.x);
        if (p.z == SZ::Luft) return void((e.weg = {d.x > 0 ? 1.f : -1.f, 0}, e.hoch = p.vy > 0));
        if (g < 0) return;
        const float x = g ? EI_G2 : EI_G1, kante = d.x > 0 ? x - o.x : o.x - x - EI_GRABEN;
        if (kante < 2) e.weg = {d.x > 0 ? 1.f : -1.f, 0};
        if (kante < .55f) e.hoch = !p.vorher.hoch;
    };
    if (const int k = eiTraegt(i); k >= 0) {
        const auto& q = s.e[size_t(k)];
        if (!q.voll) return hin(EI_QUELLE + V2{2.05f * kosinus(.55f * float(i)), 2.05f * sinus(.55f * float(i))}), true;
        const V2 ziel = s.blase.t > 0 && s.blase.o.x < s.vorn.x + 2 ? s.blase.o : s.vorn;
        const int g = graben(o.x, ziel.x);
        if (g >= 0) {  // davor stehen bleiben und werfen
            const V2 vor{(g ? EI_G2 : EI_G1) - 1.3f, spielerzahl() > 1 ? 1.5f * (float(i) - 1.5f) : std::clamp(o.z, -3.f, 3.f)};  // jeder an seinem Platz
            if (laenge(vor - o) > .7f) return hin(vor), true;
            const V2 d = norm(eiAsche(g) - o);
            e.weg = d * .25f;
            if (punkt(p.blick, d) > .8f) e.angriff = tipp;
            return true;
        }
        const V2 d = ziel - o;
        if (s.blase.t > 0 && laenge(d) < 2.6f) {
            e.weg = norm(d) * .25f;
            if (punkt(p.blick, norm(d)) > .8f) e.angriff = tipp;
            return true;
        }
        for (int j = 0; j < MAX_SPIELER; j++)  // gießt vorn schon ein Computerfreund, wartet er dahinter
            if (j != i && sp[size_t(j)].aktiv && sp[size_t(j)].computer && laenge(s.vorn - o) < 2.6f)
                if (const int m = eiTraegt(j); m >= 0 && s.e[size_t(m)].voll && laenge(s.vorn - lavaO(j)) + (j < i ? -.01f : .01f) < laenge(s.vorn - o)) return true;
        if (laenge(s.vorn - o) > .45f) return hin(s.vorn), true;
        e.weg = {.25f, 0};
        if (p.blick.x > .9f) e.angriff = tipp;
        return true;
    }
    int was = -1;  // der Eimer, für den er am nächsten dran ist
    float best = 1e9f;
    for (size_t k = 0; k < s.e.size(); k++) {
        const auto& q = s.e[k];
        if (q.z == 2 && q.zu == i) return true;  // gleich fängt er
        if (q.z || q.o.x > EI_STROM + eiBreit(spiel.runde)) continue;
        const float meins = laenge(q.o - o);
        bool andere = false;
        for (int j = 0; j < MAX_SPIELER; j++)
            andere |= j != i && sp[size_t(j)].aktiv && sp[size_t(j)].computer && eiTraegt(j) < 0 && !hopser.fliegt[size_t(j)] && (laenge(lavaO(j) - q.o) < meins - .01f || (laenge(lavaO(j) - q.o) < meins + .01f && j < i));
        if (const float w = meins + (q.voll ? 0 : 8) + (andere ? 30 : 0); w < best) best = w, was = int(k);
    }
    if (was >= 0 && best < 30) {
        const auto& q = s.e[size_t(was)];
        hin(q.o);
        if (laenge(q.o - o) < 1.4f && p.z != SZ::Luft) e.angriff = tipp, e.hoch = false;
        return true;
    }
    hin({(i % 2 && graeben > 1 ? EI_G2 : EI_G1) + EI_GRABEN + 1.6f, -1.5f + float(i)});  // sonst drüben zum Fangen
    return true;
}
}  // namespace sim
