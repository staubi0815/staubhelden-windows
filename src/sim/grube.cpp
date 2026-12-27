// 9-3 „Die Grube". Bauplan in docs/LEVEL-9-3.md
// Loren: Klingelt das Gleis, runter da. Sie rollen Helden und Gegner platt. An einer Weiche schickt der Hebel (Y) sie auf den anderen Ast
// Fracht (Aufgabe für zwei): Einer fährt in der Lore, die anderen halten vor ihr die Weichen fest. Losgelassen springen sie zurück, dann plumpst die Lore ins Heu
// Karrenmaulwurf: schiebt einen Haufen Steine vor sich her und sieht nichts. Von vorn prallt alles ab. Rennt er vorbei, kippt die Karre um
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
namespace {
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
constexpr int LR_RUHE[STUFEN] = {250, 205, 175, 155}, LR_WARNT[STUFEN] = {105, 88, 76, 68}, HEBEL_KLACK = 20;
constexpr float LR_TEMPO[STUFEN] = {8.f, 10.f, 11.5f, 13.f}, LR_R = 1.05f, LR_SCHADEN = 9;
constexpr float FR_TEMPO[STUFEN] = {2.6f, 3.f, 3.3f, 3.6f}, FR_EIN = 1.7f, FR_HALT = 1.5f, FR_AST = 3.6f;
constexpr int FR_HEU = 70, FR_ZURUECK = 80, FR_GEDULD = 70 * TAKT, FR_DANEBEN = 5;
constexpr int MW_RUHE[STUFEN] = {150, 115, 90, 72}, MW_SITZT[STUFEN] = {210, 175, 150, 130};
constexpr float MW_WEIT = 10, MW_TEMPO = 9.5f, MW_BREIT = .8f;
}  // namespace

// ---------- Loren ----------
float GleisPlan::lang(bool ab) const { return ab && weiche ? laenge(w - a) + laenge(c - w) : weiche ? laenge(w - a) + laenge(b - w) : laenge(b - a); }
V2 GleisPlan::ort(float s, bool ab) const {
    if (!weiche) return a + norm(b - a) * s;
    const float l = laenge(w - a);
    return s <= l ? a + norm(w - a) * s : w + norm((ab ? c : b) - w) * (s - l);
}
V2 GleisPlan::mitte() const { return weiche ? w : (a + b) * .5f; }
bool Welt::gleisDran(int k) const {  // rollt hier gerade etwas? Vor und nach einem Kampf ist es still
    if (gewonnen || wahlZeit || boss.art != BA::Keiner || spiel.art != SA::Keins || (kampf >= 0 && wellenPause > 0)) return false;
    const V2 m = plan.gleis[size_t(k)].mitte();
    if (kampf >= 0) return platz().drin(m, -1);
    if (std::any_of(plan.kampf.begin(), plan.kampf.end(), [&](auto& q) { return q.f.drin(m, -1); })) return false;
    return std::any_of(sp.begin(), sp.end(), [&](auto& p) { return p.aktiv && std::fabs(p.pos.x - m.x) < 15; });
}
void Welt::gleisZeigt(int k) {  // die Bahn am Boden, bis die Lore durch ist
    auto& g = gleis[size_t(k)];
    const auto& q = plan.gleis[size_t(k)];
    for (auto& f : gf)
        if (f.lebt && f.lore == k + 1) f.lebt = false;
    const int st = int(stufe), noch = g.s >= 0 ? 0 : LR_WARNT[st] - g.t;
    const float schon = std::max(0.f, g.s);  // so weit ist sie schon
    const auto strich = [&](V2 von, V2 nach, float ab) {
        if (auto* f = gefahr(GF::Bahn, von, nach, 0, LR_R, std::max(1, noch + int((ab - schon) / LR_TEMPO[st] * TAKT)), int(laenge(nach - von) / LR_TEMPO[st] * TAKT) + 6, 0, -1)) f->zeigt = true, f->lore = k + 1;
    };
    if (!q.weiche) return strich(q.a, q.b, 0);
    strich(q.ort(schon, false), q.w, schon), strich(q.w, g.ab ? q.c : q.b, laenge(q.w - q.a));
}
void Welt::gleisTakt() {
    const int st = int(stufe);
    for (size_t k = 0; k < gleis.size(); k++) {
        auto& g = gleis[k];
        const auto& q = plan.gleis[k];
        if (g.klack) g.klack--;
        if (g.s < 0 && !gleisDran(int(k))) {
            if (g.z)
                for (auto& f : gf)
                    if (f.lebt && f.lore == int(k) + 1) f.lebt = false;
            g.z = 0, g.t = LR_RUHE[st] / 2 + int(k) * 40 % 80;
            continue;
        }
        g.t++;
        if (!g.z) {
            if (g.t < LR_RUHE[st]) continue;
            g.z = 1, g.t = 0;
            gleisZeigt(int(k));
            melde(EA::LoreKlingelt, q.a, float(k), El::Kein, {float(LR_WARNT[st]), 0});
            continue;
        }
        if (g.s < 0) {
            if (g.t < LR_WARNT[st]) continue;
            g.s = 0, g.traf = 0, g.fest = g.ab, g.lauf = ++loreLauf;
            melde(EA::LoreRollt, q.a, float(k));
        }
        if (!q.weiche || g.s < laenge(q.w - q.a)) g.fest = g.ab;  // bis zur Weiche lässt sie sich noch umlenken
        g.s += LR_TEMPO[st] * DT;
        if (g.s >= q.lang(g.fest)) {
            melde(EA::LoreWeg, q.ort(q.lang(g.fest), g.fest), float(k));
            g.s = -1, g.z = 0, g.t = 0;
            continue;
        }
        const V2 o = q.ort(g.s, g.fest), v = norm(q.ort(g.s + .1f, g.fest) - o), quer{v.z, -v.x};
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!da(p) || (g.traf >> i & 1) || p.y > .9f || p.graebt || hopser.fliegt[size_t(i)] || laenge(p.pos - o) > LR_R + .2f) continue;
            g.traf |= 1 << i;
            const int vorher = p.leben;
            schadeSpieler(i, 1, o, -1);
            if (p.leben < vorher && p.z != SZ::Blase) p.schub = quer * (punkt(p.pos - o, quer) >= 0 ? 9.f : -9.f), melde(EA::LorePlatt, p.pos, float(i));
        }
        for (int e = 0; e < MAX_GEGNER; e++) {
            auto& x = ge[size_t(e)];
            if (!x.lebt || steht(x.art) || int(x.art) >= ARTEN || x.z == GZ::Entsteht || dahin(x) || fliegt(x) || x.rammt == g.lauf || laenge(x.pos - o) > LR_R + x.dick + .2f) continue;
            x.rammt = g.lauf;
            const V2 raus = quer * (punkt(x.pos - o, quer) >= 0 ? 1.f : -1.f);
            melde(EA::LorePlatt, x.pos, -1);
            if (x.art == Art::Maulwurf) x.zahl = 3, x.z = GZ::Pause, x.t = 0, x.dauer = MW_SITZT[st];  // die Karre ist hin
            schadeGegner(e, int(LR_SCHADEN), raus, 6, g.hat, Ha::Knall);
            if (x.lebt && !schwer(x.art)) betaeube(e, 80);
        }
    }
}
int Welt::hebelBei(V2 p, float r) const {
    for (size_t k = 0; k < gleis.size(); k++)
        if (plan.gleis[k].weiche && laenge(plan.gleis[k].hebel - p) < r) return int(k);
    return -1;
}
bool Welt::hebelHeld(int i, bool neuY) {  // Y: Weiche umlegen
    const auto& p = sp[size_t(i)];
    if (!neuY || gleis.empty() || p.z != SZ::Frei || p.y > .3f || blaseBei(i) >= 0) return false;
    const int k = hebelBei(p.pos, HEBEL_R);
    if (k < 0 || gleis[size_t(k)].klack) return k >= 0;
    auto& g = gleis[size_t(k)];
    g.ab = !g.ab, g.klack = HEBEL_KLACK, g.hat = i;
    if (g.z == 1 && g.s < laenge(plan.gleis[size_t(k)].w - plan.gleis[size_t(k)].a)) gleisZeigt(k);
    melde(EA::WeicheKlackt, plan.gleis[size_t(k)].hebel, float(i), El::Kein, {g.ab ? 1.f : 0.f, float(k)});
    return true;
}

// ---------- Fracht: Aufgabe für zwei ----------
float Welt::frWeicheBei(int j) const { return FR_WEICHE[size_t(j)]; }
V2 Welt::frHebel(int k, int j) const { return plan.zwei[size_t(k)].griff[0] + V2{FR_WEICHE[size_t(j)] - .8f, 2.2f}; }
V2 Welt::frOrt(int k) const {
    const V2 a = plan.zwei[size_t(k)].griff[0];
    if (fracht.z != FR_FALSCH && fracht.z != FR_LIEGT) return a + V2{fracht.s, 0};
    return a + V2{FR_WEICHE[size_t(fracht.weiche)], 0} + norm(V2{1, -1}) * fracht.ast;
}
int Welt::frHaelt(int k, int j) const {  // wer hält diese Weiche
    for (int i = 0; i < MAX_SPIELER; i++)
        if (const auto& p = sp[size_t(i)]; da(p) && p.stemmt > 0 && i != fracht.wer && laenge(p.pos - frHebel(k, j)) < FR_HALT) return i;
    return -1;
}
int Welt::frachtHier() const {  // die Aufgabe, an der gerade gearbeitet wird
    if (kampf >= 0) return -1;
    for (size_t k = 0; k < zwei.size(); k++)
        if (plan.zwei[k].art == 7 && !zwei[k].offen) return int(k);
    return -1;
}
void Welt::frRaus(V2 wohin) {
    auto& f = fracht;
    const int i = std::exchange(f.wer, -1);
    if (i >= 0 && da(sp[size_t(i)])) sp[size_t(i)].pos = wohin, hopsen(i, wohin + V2{0, 1.9f}, 26);
}
bool Welt::frachtHeld(int i, const Eingabe& e, bool neuY, bool neuB) {
    const int k = frachtHier();
    if (k < 0) return false;
    auto& p = sp[size_t(i)];
    auto& f = fracht;
    if (f.wer == i) {  // sitzt in der Lore
        p.z = SZ::Frei, p.y = p.vy = 0, p.luft = p.ladung = 0, p.schub = p.gleit = {}, p.schlag = p.rennt = p.laeuft = false, p.pos = frOrt(k), p.blick = {1, 0};
        if (neuB && f.z == FR_STEHT) frRaus(frOrt(k)), melde(EA::FrachtRaus, p.pos, float(i));
        return true;
    }
    if (p.z != SZ::Frei || p.y > .3f || p.last >= 0 || blaseBei(i) >= 0) return false;
    if (neuY && f.z == FR_STEHT && f.wer < 0 && laenge(p.pos - frOrt(k)) < FR_EIN) {
        f.wer = i, f.t = 0, p.pos = frOrt(k);
        return melde(EA::FrachtRein, p.pos, float(i)), true;
    }
    if (!(e.sprung || e.hilf)) return false;
    for (int j = 0; j < FR_WEICHEN; j++) {
        const V2 h = frHebel(k, j);
        if (laenge(p.pos - h) > FR_HALT) continue;
        if (p.stemmt <= 0) melde(EA::FrachtFasst, h, float(i), El::Kein, {float(j), 0});
        p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1;
        p.pos = p.pos + (h + V2{-.1f, .55f} - p.pos) * .2f, p.blick = {0, -1}, p.stemmt = 2;
        return true;
    }
    return false;
}
void Welt::frachtTakt(int k) {
    auto& f = fracht;
    auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    const float lang = q.griff[1].x - q.griff[0].x;
    f.t++;
    bool hier = false;
    for (auto& p : sp) hier |= da(p) && std::fabs(p.pos.x - q.ort.x) < lang + 8;
    if (hier) z.geduld++;
    if (!z.wurm && (z.geduld > FR_GEDULD || f.daneben >= FR_DANEBEN)) z.wurm = true, melde(EA::ZweiWurm, frHebel(k, 1));
    if (f.wer >= 0 && !da(sp[size_t(f.wer)])) f.wer = -1;
    if (f.z == FR_STEHT) {
        if (f.wer < 0) return void(f.t = 0);
        if (f.t < 40) return;  // erst hinsetzen
        f.z = FR_ROLLT, f.t = 0, f.weiche = 0;
        return melde(EA::FrachtLos, frOrt(k), float(f.wer));
    }
    const V2 o = frOrt(k);
    for (int i = 0; i < MAX_SPIELER; i++)  // wer davor steht, wird sanft beiseitegeschoben
        if (auto& p = sp[size_t(i)]; da(p) && i != f.wer && p.stemmt <= 0 && !hopser.fliegt[size_t(i)] && p.y < .6f && laenge(p.pos - o) < 1.15f) {
            V2 n = p.pos + V2{0, p.pos.z >= o.z ? .09f : -.09f};
            if (begehbar(n, .45f)) p.pos = n;
        }
    if (f.z == FR_ROLLT) {
        if (f.wer < 0) return f.z = FR_HEIM, f.t = 0, void();
        f.s += FR_TEMPO[int(stufe)] * DT;
        if (f.weiche < FR_WEICHEN && f.s >= FR_WEICHE[size_t(f.weiche)]) {
            const int h = frHaelt(k, f.weiche);
            if (h < 0 && !z.wurm) {
                f.z = FR_FALSCH, f.t = 0, f.ast = 0;
                return melde(EA::FrachtFalsch, o, float(f.wer), El::Kein, {float(f.weiche), 0});
            }
            if (h >= 0) gutschrift(h, 3);
            melde(EA::FrachtRichtig, frHebel(k, f.weiche), float(h), El::Kein, {float(f.weiche), 0});
            f.weiche++;
        }
        if (f.s < lang) return;
        z.offen = true, z.t = 0, z.auf = 1, teamPunkte += 2;
        gutschrift(f.wer, 8);
        melde(EA::FrachtRums, q.griff[1], float(f.wer));
        frRaus(q.griff[1]);
        f.z = FR_DA, f.t = 0;
        return melde(EA::ZweiOffen, q.ort, float(k), El::Kein, {7, 0});
    }
    if (f.z == FR_FALSCH) {
        f.ast += FR_TEMPO[int(stufe)] * 1.2f * DT;
        if (f.ast < FR_AST) return;
        f.ast = FR_AST, f.z = FR_LIEGT, f.t = 0, f.daneben++;
        melde(EA::FrachtHeu, frOrt(k), float(f.wer));
        return;
    }
    if (f.z == FR_LIEGT) {
        if (f.t == 24) frRaus(q.griff[0] + V2{FR_WEICHE[size_t(f.weiche)] + 1, 0});
        if (f.t < FR_HEU) return;
        f.s = FR_WEICHE[size_t(f.weiche)], f.ast = 0, f.z = FR_HEIM, f.t = 0, f.von = f.s;
        return;
    }
    if (f.z == FR_HEIM) {
        if (f.t == 1) f.von = f.s;
        f.s = f.von * std::max(0.f, 1 - float(f.t) / FR_ZURUECK);
        if (f.t >= FR_ZURUECK) f.z = FR_STEHT, f.t = 0, f.s = 0, f.weiche = 0, melde(EA::FrachtSteht, q.griff[0]);
    }
}
// Der Mensch sucht sich aus, was er macht. Steht er am Hebel, steigt ein Computerfreund ein
bool Welt::frachtComputer(int i, int k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& f = fracht;
    e = Eingabe{};
    if (f.wer == i) return true;
    int faehrt = f.wer;
    if (faehrt < 0 && (f.z == FR_STEHT || f.z == FR_HEIM)) {
        bool mensch = false, amHebel = false, nahe = false;
        int erster = -1;
        for (int s = 0; s < MAX_SPIELER; s++) {
            const auto& o = sp[size_t(s)];
            if (!da(o)) continue;
            if (o.computer) {
                if (erster < 0) erster = s;
                continue;
            }
            mensch = true;
            nahe |= laenge(o.pos - frOrt(k)) < 2.4f;
            for (int j = 0; j < FR_WEICHEN; j++) amHebel |= laenge(o.pos - frHebel(k, j)) < 2;
        }
        const int wartet = zwei[size_t(k)].geduld;
        if (!mensch || (!nahe && (amHebel || wartet > 14 * TAKT)) || wartet > 25 * TAKT) faehrt = erster;
    }
    if (faehrt == i) {
        const V2 d = frOrt(k) + V2{-.2f, .9f} - p.pos;
        if (f.z == FR_STEHT && laenge(p.pos - frOrt(k)) < FR_EIN - .2f) return e.sprung = !p.vorher.sprung, true;
        if (laenge(d) > .3f) e.weg = norm(d);
        return true;
    }
    int dran = 0;  // der wievielte freie Computer ist er
    for (int s = 0; s < i; s++) dran += da(sp[size_t(s)]) && sp[size_t(s)].computer && s != faehrt;
    int j = f.z == FR_ROLLT ? f.weiche : 0, frei = 0, letzter = -1;
    for (; j < FR_WEICHEN; j++) {
        const V2 h = frHebel(k, j);
        bool belegt = false;
        for (int s = 0; s < MAX_SPIELER; s++) belegt |= s != f.wer && da(sp[size_t(s)]) && !sp[size_t(s)].computer && laenge(sp[size_t(s)].pos - h) < FR_HALT;
        if (belegt) continue;
        letzter = j;
        if (frei++ == dran) break;
    }
    if (letzter < 0) letzter = FR_WEICHEN - 1;
    const V2 d = frHebel(k, letzter) + V2{-.1f, .5f} - p.pos;
    if (laenge(d) < FR_HALT - .6f) return e.hilf = true, true;
    e.weg = norm(d);
    return true;
}

// ---------- Karrenmaulwurf. zahl: 0 schiebt, 1 scharrt mit den Füßen, 2 rennt, 3 sitzt neben der umgekippten Karre ----------
bool karreVorn(const Gegner& g) { return g.lebt && g.art == Art::Maulwurf && g.zahl != 3; }
void Welt::maulwurf(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    if (g.zahl == 3) melde(EA::KarreHoch, g.pos, float(i));
    g.zahl = 0;
    const V2 dort = sp[size_t(ziel)].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = norm(g.blick + d * .05f);  // die Karre dreht sich schwer
    if (++g.frist > MW_RUHE[int(stufe)] + i * 31 % 45 && weit < MW_WEIT - 1 && punkt(g.blick, d) > .95f && darfAngreifen()) {
        g.frist = 0, g.zahl = 1, g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(46, ansagezeit(a.ansage)), g.blick = d;
        g.von = g.pos, g.nach = g.pos + d * MW_WEIT, g.radTraf = 0;
        if (auto* f = gefahr(GF::Bahn, g.von, g.nach, 0, MW_BREIT, g.dauer, int(MW_WEIT / MW_TEMPO * TAKT), 0, i)) f->zeigt = true;
        return melde(EA::KarreScharrt, g.pos, float(i));
    }
    if (weit > 4.5f) g.pos = g.pos + g.blick * (lauftempo(g) * DT);
    else if (weit < 2.6f) g.pos = g.pos - g.blick * (lauftempo(g) * .6f * DT);
}
void Welt::karreKippt(int i) {
    auto& g = ge[size_t(i)];
    for (auto& f : gf)
        if (f.lebt && f.von == i) f.lebt = false;
    g.zahl = 3, g.z = GZ::Pause, g.t = 0, g.dauer = MW_SITZT[int(stufe)], g.frist = 0;
    melde(EA::KarreKippt, g.pos, float(i));
}
void Welt::maulwurfSagtAn(int i) {
    auto& g = ge[size_t(i)];
    if (g.zahl == 1) {
        if (g.t < g.dauer) return;
        g.zahl = 2, g.t = 0;
        return melde(EA::KarreLos, g.pos, float(i));
    }
    const V2 d = g.blick, vor = g.pos + d * (MW_TEMPO * DT);
    if (!begehbar(vor, .6f) || laenge(vor - g.von) > MW_WEIT) return karreKippt(i);
    g.pos = vor;
    const V2 bug = g.pos + d * .7f, quer{d.z, -d.x};
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& p = sp[size_t(k)];
        if (!da(p) || (g.radTraf >> k & 1) || p.y > .8f || p.graebt || laenge(p.pos - bug) > MW_BREIT + .25f) continue;
        g.radTraf |= 1 << k;
        const int vorher = p.leben;
        schadeSpieler(k, w.gegner[size_t(g.art)].schaden, g.pos, i);
        if (p.leben < vorher && p.z != SZ::Blase) p.schub = (d + quer * (punkt(p.pos - g.pos, quer) >= 0 ? .8f : -.8f)) * 8.f;
        else if (p.leben == vorher && p.z == SZ::Schild) return karreKippt(i);  // rums, gegen Runas Schild
    }
    for (int k = 0; k < MAX_GEGNER; k++) {
        auto& o = ge[size_t(k)];
        if (k == i || !o.lebt || steht(o.art) || int(o.art) >= ARTEN || o.z == GZ::Entsteht || o.z == GZ::Betaeubt || dahin(o) || fliegt(o) || o.art == Art::Maulwurf || laenge(o.pos - bug) > MW_BREIT + o.dick + .2f) continue;
        schadeGegner(k, 4, quer * (punkt(o.pos - g.pos, quer) >= 0 ? 1.f : -1.f), 6, -1, Ha::Knall);
        if (o.lebt && !schwer(o.art)) betaeube(k, 70);
    }
}
bool Welt::maulwurfTreffer(int i, int held, V2 richtung, Ha art) {  // wahr: prallt an der Karre ab
    auto& g = ge[size_t(i)];
    if (!karreVorn(g) || g.z == GZ::Betaeubt || g.eis > 0) return false;
    if (art == Ha::Knall) return karreKippt(i), false;
    if (art == Ha::Neben) return false;
    if (laenge(richtung) < .05f && held >= 0) richtung = g.pos - sp[size_t(held)].pos;
    if (punkt(norm(richtung), g.blick) > -.25f) return false;
    if (g.blitz <= 0) g.blitz = 6, melde(EA::KarreKlonk, g.pos + g.blick * .7f, float(held));
    return true;
}
bool Welt::maulwurfComputer(int i, float koennen, Eingabe& e) const {  // hintenherum, solange die Karre im Weg ist
    const auto& p = sp[size_t(i)];
    if (kampf < 0 || spiel.art != SA::Keins || p.z != SZ::Frei || p.fest > 0 || p.last >= 0) return false;
    int b = -1;
    float nah = 5.5f;
    for (int k = 0; k < MAX_GEGNER; k++)
        if (const auto& g = ge[size_t(k)]; g.lebt && !steht(g.art) && int(g.art) < ARTEN && g.z != GZ::Entsteht && !dahin(g) && laenge(g.pos - p.pos) < nah) nah = laenge(g.pos - p.pos), b = k;
    if (b < 0 || !karreVorn(ge[size_t(b)]) || ge[size_t(b)].zahl == 2 || (takt / 110 * 37 + i * 61) % 100 >= int(35 + 60 * koennen)) return false;
    const auto& g = ge[size_t(b)];
    const V2 ab = p.pos - g.pos;
    if (punkt(norm(ab), g.blick) < -.1f) return false;  // steht schon hinter ihm
    const V2 quer{g.blick.z, -g.blick.x};
    const float seite = punkt(ab, quer) >= 0 ? 1.f : -1.f;
    e = Eingabe{};
    e.weg = norm(g.pos + quer * (seite * 1.9f) - g.blick * 1.2f - p.pos);
    return true;
}
}  // namespace sim
