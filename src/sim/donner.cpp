// W-2 „Das Donnerorchester". Bauplan in docs/LEVEL-W-2.md
// Blitzfeld: drei Schläge zählen, beim vierten kracht es. Alle Felder hängen am selben Takt, den die Regeln vorgeben, nicht das Lied.
// Kugelblitz: Hauen tut ihm nichts, es schubst ihn nur. An einem Ableiter entlädt er sich, dann ist er ein Fünkchen und zerfällt.
// Blitzkette (Aufgabe für drei): in einer Reihe stehen und Y halten, wenn es kracht. Dreimal, dann liegt die Notenbrücke
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float BLITZ_SICHT = 24, KB_WEIT = 2.9f, KB_SPRUNG = 4.6f, KB_BREIT = .55f, KB_KETTE = 3.6f, AB_R = 1.05f, AB_ZIEHT = 2.6f;
constexpr int KB_RUHE[STUFEN] = {130, 105, 85, 70}, KB_FUNKE[STUFEN] = {420, 360, 300, 260}, KB_SAUST = 9, KB_FLIEGT = 40, AB_GLUEHT = 200;
constexpr int KE_HAELT = 24;  // so lange vor dem Schlag halten Computerfreunde Y
}  // namespace
// ---------- Der Takt ----------
int Welt::donnerIn() const { return DO_LANG - DO_SCHLAG - takt % DO_LANG + (takt % DO_LANG > DO_LANG - DO_SCHLAG ? DO_LANG : 0); }  // so viele Takte noch bis zum Krachen
bool Welt::blitztNoch(const Blitzfeld& b, int durchgang) const { return !b.wann || durchgang % 2 == b.wann - 1; }
void Welt::donnerTakt() {
    if (plan.blitz.empty() && plan.ableiter.empty()) return;
    for (int& r : ableiterRuhe) r = std::max(0, r - 1);
    const int t = takt % DO_LANG, durchgang = takt / DO_LANG;
    bool nah = false;
    auto sicht = [&](V2 p) { return std::any_of(sp.begin(), sp.end(), [&](auto& q) { return q.aktiv && laenge(q.pos - p) < BLITZ_SICHT; }); };
    for (auto& b : plan.blitz) {
        if (t && t != DO_LANG - DO_SCHLAG && t % DO_SCHLAG) break;
        if (!sicht(b.pos)) continue;
        nah = true;
        if (!blitztNoch(b, durchgang)) continue;
        if (t == 0) {
            if (auto* f = gefahr(GF::Kreis, b.pos, b.pos, b.r, 0, DO_LANG - DO_SCHLAG, 3, 3, -1)) f->blitz = true;
        } else if (t == DO_LANG - DO_SCHLAG) {
            melde(EA::BlitzSchlag, b.pos, b.r);
            for (int g = 0; g < MAX_GEGNER; g++)  // wen er trifft, dem ist es gleich, wer er ist
                if (ge[size_t(g)].lebt && int(ge[size_t(g)].art) < ARTEN && ge[size_t(g)].art != Art::Kugelblitz && ge[size_t(g)].z != GZ::Entsteht && laenge(ge[size_t(g)].pos - b.pos) < b.r + .2f)
                    schadeGegner(g, 14, ge[size_t(g)].pos - b.pos, 6, -1, Ha::Neben);
        }
    }
    if (t % DO_SCHLAG == 0 && (nah || keDran() >= 0)) melde(EA::DonnerTick, ersterHeld(), float(t / DO_SCHLAG + 1));  // 1, 2, 3 zählen, 4 kracht
}
V2 Welt::ersterHeld() const {
    for (auto& p : sp)
        if (p.aktiv) return p.pos;
    return {};
}
// ---------- Kugelblitz. zahl: 0 schwebt heran, 1 knistert und saust, 2 fliegt nach einem Hieb davon, 3 ist nur noch ein Fünkchen ----------
void Welt::kugelblitz(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    const int st = int(stufe);
    g.frist++;
    if (g.zahl == 3) {  // hüpft erschöpft herum und lädt sich langsam wieder auf
        if (g.frist >= KB_FUNKE[st]) g.zahl = 0, g.frist = 0, melde(EA::KbLaedt, g.pos, float(i));
        return;
    }
    if (g.zahl == 2) {
        g.pos = g.pos + g.nach * DT, g.nach = g.nach * .945f;
        if (V2 q = g.pos; kampf >= 0) {  // am Rand prallt er ab, sonst hauen ihn alle ewig in dieselbe Ecke
            imFeld(q, 1.1f);
            if (std::fabs(q.x - g.pos.x) > .001f) g.nach.x = q.x > g.pos.x ? std::max(6.f, std::fabs(g.nach.x)) : -std::max(6.f, std::fabs(g.nach.x));
            if (std::fabs(q.z - g.pos.z) > .001f) g.nach.z = q.z > g.pos.z ? std::max(6.f, std::fabs(g.nach.z)) : -std::max(6.f, std::fabs(g.nach.z));
            g.pos = q;
        }
        for (size_t k = 0; k < plan.ableiter.size(); k++) {
            const V2 d = plan.ableiter[k] - g.pos;
            if (ableiterRuhe[k] || laenge(d) > AB_ZIEHT) continue;
            g.nach = g.nach + norm(d) * (36 * DT);  // das Eisen zieht ihn an
            if (laenge(d) > AB_R) continue;
            ableiterRuhe[k] = AB_GLUEHT, g.zahl = 3, g.frist = 0;
            if (g.geschubst >= 0) gutschrift(g.geschubst, 5);
            melde(EA::KbEntlaedt, plan.ableiter[k], float(i));
            return;
        }
        if (g.frist >= KB_FLIEGT) g.zahl = 0, g.frist = 0;
        return;
    }
    auto saust = [&](V2 wohin, int ansage) {
        const V2 d = wohin - g.pos;
        g.zahl = 1, g.frist = 0, g.dauer = ansage, g.von = g.pos, g.blick = norm(d);
        g.nach = g.pos + norm(d) * std::min(KB_SPRUNG, laenge(d) + 1.2f);
        if (kampf >= 0) imFeld(g.nach, .5f);
        gefahr(GF::Bahn, g.pos, g.nach, 1, KB_BREIT, ansage, KB_SAUST, a.schaden, i);
        melde(EA::KbKnistert, g.pos, float(i), El::Kein, {float(ansage), float(g.praller)});
    };
    if (g.zahl == 1) {
        if (g.frist < g.dauer) return;
        const float u = std::min(1.f, float(g.frist - g.dauer) / KB_SAUST);
        g.pos = g.von + (g.nach - g.von) * u;
        if (u < 1) return;
        g.zahl = 0, g.frist = 0;
        if (g.praller >= 2) return void(g.praller = 0);
        int zu = -1;  // springt gleich weiter, wenn noch einer nahe steht
        float best = KB_KETTE;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != g.jagt && sp[size_t(k)].aktiv && sp[size_t(k)].z != SZ::Blase && laenge(sp[size_t(k)].pos - g.pos) < best) best = laenge(sp[size_t(k)].pos - g.pos), zu = k;
        if (zu < 0) return void(g.praller = 0);
        g.praller++, g.jagt = zu;
        saust(sp[size_t(zu)].pos, std::max(26, ansagezeit(a.ansage) * 2 / 3));
        return;
    }
    const V2 d = sp[size_t(ziel)].pos - g.pos;
    if (weit > 1.8f) g.pos = g.pos + norm(d) * std::min(laenge(d), lauftempo(g) * DT);
    g.blick = norm(d);
    if (g.frist < KB_RUHE[st] + i * 29 % 40 || weit > KB_WEIT || !darfAngreifen()) return;
    g.jagt = ziel, g.praller = 0;
    saust(sp[size_t(ziel)].pos, ansagezeit(a.ansage));
}
// Wahr: der Hieb tat ihm nichts, er flog nur davon
bool Welt::kugelblitzTreffer(int i, V2 richtung, float stoss, int held, Ha art) {
    auto& g = ge[size_t(i)];
    if (g.zahl == 3) return false;
    if (g.z == GZ::Entsteht || art == Ha::Neben || g.blitz > 0) return true;
    if (laenge(richtung) < .01f) richtung = held >= 0 ? g.pos - sp[size_t(held)].pos : V2{1, 0};
    const float v = art == Ha::Knall ? 13.f : art == Ha::Nah ? 9.f + std::min(4.f, stoss * .3f) : 6.5f;
    for (auto& f : gf)
        if (f.lebt && f.von == i) f.lebt = false;
    if (plan.ableiter.empty()) return g.zahl = 3, g.frist = 0, true;  // hier steht kein Ableiter: Ein Schlag genügt
    g.nach = norm(richtung) * v, g.zahl = 2, g.frist = 0, g.blitz = 10, g.geschubst = held, g.praller = 0;
    melde(EA::KbFliegt, g.pos, float(i), El::Kein, g.nach);
    return true;
}
int Welt::ableiterBei(V2 p, float r) const {  // der nächste, der noch nicht glüht
    int b = -1;
    for (size_t k = 0; k < plan.ableiter.size(); k++)
        if (!ableiterRuhe[k] && laenge(plan.ableiter[k] - p) < r) r = laenge(plan.ableiter[k] - p), b = int(k);
    return b;
}
// ---------- Blitzkette: Aufgabe für drei (Art 10) ----------
int Welt::keDran() const {
    if (kampf >= 0) return -1;
    for (size_t k = 0; k < zwei.size(); k++) {
        const auto& q = plan.zwei[k];
        if (q.art != 10 || zwei[k].offen) continue;
        for (auto& p : sp)
            if (p.aktiv && p.z != SZ::Blase && p.pos.x > std::min({q.griff[0].x, q.griff[1].x, q.dritte.x}) - 7 && p.pos.x < q.ort.x + 2) return int(k);
    }
    return -1;
}
V2 Welt::keWolke(int k) const {
    const auto& q = plan.zwei[size_t(k)];
    return kette.lampen % 3 == 0 ? q.griff[0] : kette.lampen % 3 == 1 ? q.griff[1] : q.dritte;
}
bool Welt::ketteHeld(int i, const Eingabe& e) {  // wer Y hält, steht fest und reicht den anderen die Hand. Einen Freund wecken geht vor
    auto& s = kette;
    const int k = keDran();
    const auto& q = sp[size_t(i)];
    const bool y = k >= 0 && (e.hilf || e.sprung) && q.z == SZ::Frei && blaseBei(i) < 0 && dingBei(i) < 0 && laenge(q.pos - plan.zwei[size_t(k)].ort) < KE_WEIT * 6;
    s.haelt[size_t(i)] = y;
    return y;
}
void Welt::ketteTakt(int k) {
    auto& z = zwei[size_t(k)];
    auto& s = kette;
    if (keDran() != k) {
        s.haelt = {}, s.drin = 0, s.zu = false;
        return;
    }
    for (int i = 0; i < MAX_SPIELER; i++) s.haelt[size_t(i)] = s.haelt[size_t(i)] && sp[size_t(i)].aktiv && sp[size_t(i)].z == SZ::Frei;
    const V2 a = keWolke(k), b = plan.zwei[size_t(k)].tor;
    const float weit = spielerzahl() < 3 ? KE_WEIT * 1.45f : KE_WEIT;  // zu zweit nur im Testmodus
    s.drin = 0;
    for (bool neu = true; neu;) {  // von der Wolke aus: Wer hängt daran?
        neu = false;
        for (int i = 0; i < MAX_SPIELER; i++) {
            if (!s.haelt[size_t(i)] || s.drin >> i & 1) continue;
            bool an = laenge(sp[size_t(i)].pos - a) < weit;
            for (int o = 0; o < MAX_SPIELER; o++) an |= (s.drin >> o & 1) && laenge(sp[size_t(i)].pos - sp[size_t(o)].pos) < weit;
            if (an) s.drin |= 1 << i, neu = true;
        }
    }
    s.zu = false;
    for (int i = 0; i < MAX_SPIELER; i++) s.zu |= (s.drin >> i & 1) && laenge(sp[size_t(i)].pos - b) < weit;
    if (takt % DO_LANG != DO_LANG - DO_SCHLAG) return;
    if (!s.zu) {
        bool wen = false;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (s.haelt[size_t(i)]) wen = true, schadeSpieler(i, 2, a, -1), sp[size_t(i)].schub = norm(sp[size_t(i)].pos - a) * 4.f;
        melde(EA::KetteReisst, a, wen ? 1.f : 0.f);
        return;
    }
    s.lampen++;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (s.drin >> i & 1) gutschrift(i, 4);
    melde(EA::KetteGut, b, float(s.lampen), El::Kein, a);
    if (s.lampen < KE_LAMPEN) return;
    z.offen = true, z.t = 0, z.auf = 1, teamPunkte += 3;
    melde(EA::ZweiOffen, plan.zwei[size_t(k)].ort, float(k), El::Kein, {10, 0});
}
bool Welt::ketteComputer(int i, int k, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    e = Eingabe{};
    const V2 a = keWolke(k), b = plan.zwei[size_t(k)].tor;
    auto platz = [&](int n) { return a + (b - a) * (float(n + 1) / 4); };
    std::array<int, 3> wem{-1, -1, -1};
    float best = 1e9f;  // die Verteilung mit den kürzesten Wegen. Menschen bleiben, wo sie stehen
    auto kostet = [&](int n, int g) {
        if (n < 0) return 400.f;
        const auto& o = sp[size_t(n)];
        const float d = laenge(o.pos - platz(g));
        return o.computer ? d * d : d < 2.6f ? d * d - 1000 : 1e6f;
    };
    auto da = [&](int n) { return n < 0 || (sp[size_t(n)].aktiv && sp[size_t(n)].z != SZ::Blase); };
    for (int x = -1; x < MAX_SPIELER; x++)
        for (int y = -1; y < MAX_SPIELER; y++)
            for (int z = -1; z < MAX_SPIELER; z++) {
                if (!da(x) || !da(y) || !da(z) || (x >= 0 && (x == y || x == z)) || (y >= 0 && y == z)) continue;
                if (const float k = kostet(x, 0) + kostet(y, 1) + kostet(z, 2); k < best) best = k, wem = {x, y, z};
            }
    bool stehen = true;  // Y erst, wenn wirklich alle da sind, sonst tut es nur weh
    for (int g = 0; g < 3; g++) stehen &= wem[size_t(g)] >= 0 && laenge(sp[size_t(wem[size_t(g)])].pos - platz(g)) < 1.f;
    for (int g = 0; g < 3; g++) {
        if (wem[size_t(g)] != i) continue;
        const V2 d = platz(g) - p.pos;
        const float zf = float((uint32_t(takt / DO_LANG) * 7919u + uint32_t(i) * 104729u) % 100) / 100;
        if (laenge(d) > .15f) e.weg = norm(d) * std::min(1.f, .15f + laenge(d));  // genau hinstellen, sonst fehlt am Ende eine Handbreit
        else e.hilf = stehen && donnerIn() < KE_HAELT + 20 && zf < .55f + koennen * .45f;  // manchmal verpasst er den Takt
        return true;
    }
    const V2 d = platz(1) + V2{0, 3.6f} - p.pos;  // der Vierte schaut zu
    if (laenge(d) > 1) e.weg = norm(d);
    return true;
}
}  // namespace sim
