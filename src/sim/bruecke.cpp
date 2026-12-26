// „Die Brückenbauer": Drei Bäche versperren den Weg. Alle tragen Steine heran, bis die Brücke steht, und zuletzt rollt
// ein dicker Fels ins letzte Loch. Staubfrösche hüpfen Träger an, und irgendwann kommt die Flut
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
constexpr float WURF_PLATZ = 6.2f, WURF_FREUND = 11.f, LEGEN = 2.5f, FELS_R = 1.45f;
constexpr int FLUT_DA = 45, FLUT_ENDE = 130, BRUECKE_WARTET = 480;
// Die Bäche liegen von Anfang an fest, damit vorher und nachher niemand hindurchwatet
void Welt::brueckeBauen() {
    bruecke = Bruecke{};
    for (auto& k : plan.kampf)
        if (k.spiel == SA::Bruecke) {
            auto& b = bruecke;
            b.da = true, b.mitte = k.f.mitte().z;
            for (int r = 0; r < 3; r++) {
                auto& q = b.bach[r];
                q.spalten = BR_SPALTEN[r];
                q.fels = r == 2;
                q.a = k.f.a.x + r * BR_RUNDE + BR_BACH;
                q.b = q.a + q.spalten * BR_SPALTE + (q.fels ? BR_FELS : 0);
            }
            b.fels = {b.bach[2].a - 4.4f, b.mitte};
        }
}
void Welt::brueckeStarten() {
    auto& b = bruecke;
    spiel.runde = 0;
    b.nr = std::min(haltepunkt, 2);
    b.flut = b.fertig = b.warte = b.schiebt = 0;
    b.tempo = 0, b.rollt = 0;
    for (int r = 0; r < 3; r++) {
        auto& q = b.bach[r];
        q.liegt.fill(r < b.nr ? 1 : 0);
        q.fertig = r < b.nr;
    }
    b.fels = {b.bach[2].a - 4.4f, b.mitte};
    b.froschPause = 360;
    for (int i = 0; i < MAX_SPIELER; i++) {  // vor dem Bach anfangen, der gerade dran ist
        if (!sp[i].aktiv) continue;
        sp[i].stein = false;
        const float von = b.bach[b.nr].a - BR_BACH;
        if (sp[i].pos.x < von - (b.nr ? 0 : 3) || sp[i].pos.x > von + 9) sp[i].pos = {von + 3, b.mitte - 1.5f + i};
        bachRand(sp[i].pos, .45f);
    }
    for (auto& d : dinge)
        if (d.art == DA::Steine && katapultHier(d)) d.nr = 3;
}
V2 Welt::brueckePlatz(int k) const {  // Mitte des Umrisses Nummer k im laufenden Bach
    const auto& q = bruecke.bach[bruecke.nr];
    return {q.a + (float(k / 2) + .5f) * BR_SPALTE, bruecke.mitte + (k % 2 ? .5f : -.5f) * BR_BREIT};
}
// Welcher Umriss ist dran? Immer erst die vordere Reihe. Unterwegs: schon geworfen
int Welt::brueckeFrei(V2 p) const {
    const auto& b = bruecke;
    const auto& q = b.bach[b.nr];
    if (q.fertig) return -1;
    for (int s = 0; s < q.spalten; s++) {
        if (q.liegt[s * 2] && q.liegt[s * 2 + 1]) continue;
        int k = -1;
        for (int n = s * 2; n < s * 2 + 2; n++) {
            bool fliegt = false;
            for (auto& x : steine) fliegt |= x.t >= 0 && x.r == STEIN_PLATZ && (x.an == n || spielerzahl() < 2);
            if (!q.liegt[n] && !fliegt && (k < 0 || laenge(brueckePlatz(n) - p) < laenge(brueckePlatz(k) - p))) k = n;
        }
        return k;
    }
    return -1;
}
bool Welt::brueckeSteht(int nr) const {  // alle Steine liegen, nur der Fels fehlt vielleicht noch
    const auto& q = bruecke.bach[nr];
    for (int k = 0; k < q.spalten * 2; k++)
        if (!q.liegt[k]) return false;
    return true;
}
// Ins Wasser steigt niemand. Betreten darf man, was schon liegt
void Welt::bachRand(V2& p, float r) const {
    const auto& b = bruecke;
    if (!b.da) return;
    for (int n = 0; n < 3; n++) {
        const auto& q = b.bach[n];
        if (n == b.nr && q.fels && !q.fertig)  // der Fels steht im Weg
            if (const V2 d = p - b.fels; laenge(d) < FELS_R + r)
                p = b.fels + (laenge(d) > .02f ? norm(d) : V2{-1, 0}) * (FELS_R + r);
        if (p.x <= q.a - r || p.x >= q.b + r) continue;
        V2 best{q.a - r, p.z};
        float nah = p.x - best.x;
        auto pruefe = [&](V2 a, V2 c) {
            const V2 h{std::clamp(p.x, a.x, c.x), std::clamp(p.z, a.z, c.z)};
            if (const float d = laenge(h - p); d < nah) nah = d, best = h;
        };
        pruefe({q.b + r, p.z}, {q.b + r, p.z});
        for (int bahn = 0; bahn < 2; bahn++) {
            int s = 0;
            while (s < q.spalten && q.liegt[s * 2 + bahn]) s++;
            if (!s) continue;
            const bool beide = q.liegt[(s - 1) * 2 + !bahn];
            const float bis = q.fertig ? q.b + r : q.a + s * BR_SPALTE - .25f, m = b.mitte, w2 = BR_BREIT - .3f;
            pruefe({q.a - r, bahn ? (beide ? m - w2 : m + .25f) : m - w2},
                   {bis, bahn ? m + w2 : (beide ? m + w2 : m - .25f)});
        }
        p = best;
    }
}
void Welt::brueckeLiegt(int k, int wer) {
    auto& q = bruecke.bach[bruecke.nr];
    if (q.fertig || k < 0 || q.liegt[k]) return;
    q.liegt[k] = 1;
    const int o = k ^ 1;
    if (spielerzahl() < 2 && !q.liegt[o]) q.liegt[k] = q.liegt[o] = 2;  // allein deckt eine Platte die ganze Reihe
    gutschrift(wer, 8);
    int noch = 0;
    for (int n = 0; n < q.spalten * 2; n++) noch += !q.liegt[n];
    melde(EA::BrueckeLiegt, brueckePlatz(k), float(noch), El::Kein, {float(wer), float(q.liegt[k])});
}
// Y mit einem Stein in der Hand: hinlegen
bool Welt::brueckeHeld(int i, const Eingabe& e) {
    auto& p = sp[i];
    if (spiel.art != SA::Bruecke || kampf < 0 || wellenPause > 0 || bruecke.flut || !p.stein || !e.sprung) return false;
    if (p.z != SZ::Frei) return false;
    const int k = brueckeFrei(p.pos);
    if (k < 0 || laenge(brueckePlatz(k) - p.pos) > LEGEN) return false;
    p.stein = false;
    p.blick = norm(brueckePlatz(k) - p.pos);
    brueckeLiegt(k, i);
    return true;
}
// Wohin A den Stein gerade werfen würde: 1 auf den Umriss, 2 zu einem Freund, 0 nirgendwohin
int Welt::brueckeWurfziel(int i, int& an) const {
    const auto& p = sp[i];
    an = brueckeFrei(p.pos);
    if (an < 0) return 0;
    const V2 o = brueckePlatz(an);
    const float weit = laenge(o - p.pos);
    if (weit < WURF_PLATZ) return 1;
    int f = -1;
    float best = 1e9f;
    for (int k = 0; k < MAX_SPIELER; k++) {
        const auto& q = sp[k];
        if (k == i || !q.aktiv || q.stein || q.z != SZ::Frei || laenge(q.pos - p.pos) > WURF_FREUND) continue;
        if (laenge(q.pos - o) > weit - 2.f) continue;  // nur nach vorn
        bool schon = false;
        for (auto& s : steine) schon |= s.t >= 0 && s.r == STEIN_FREUND && s.an == k;
        if (!schon && laenge(q.pos - o) < best) best = laenge(q.pos - o), f = k;
    }
    an = f;
    return f >= 0 ? 2 : 0;
}
bool Welt::brueckeWurf(int i) {
    auto& p = sp[i];
    int an = -1;
    const int wie = bruecke.flut ? 0 : brueckeWurfziel(i, an);
    if (!wie) return false;
    const V2 hin = wie == 1 ? brueckePlatz(an) : sp[an].pos;
    p.stein = false;
    p.blick = norm(hin - p.pos);
    steinLos(p.pos, hin, 26 + int(laenge(hin - p.pos) * 1.4f), wie == 1 ? STEIN_PLATZ : STEIN_FREUND, i);
    for (auto& s : steine)
        if (s.t == 0 && s.wer == i) s.an = an;
    melde(EA::SteinWurf, p.pos, float(i));
    return true;
}
void Welt::brueckeStein(const Stein& s) {
    if (bruecke.flut) return;
    if (s.r == STEIN_PLATZ) return brueckeLiegt(s.an, s.wer);
    auto& q = sp[std::clamp(s.an, 0, MAX_SPIELER - 1)];
    if (q.aktiv && !q.stein && q.z != SZ::Blase && q.z != SZ::Getroffen && laenge(q.pos - s.nach) < 2.8f) {
        q.stein = true;
        gutschrift(s.wer, 4), gutschrift(s.an, 4);
        melde(EA::BrueckeFang, q.pos, float(s.an));
    } else
        melde(EA::BrueckePlatsch, s.nach, float(s.wer));
}
bool Welt::brueckeSpiel() {
    auto& s = spiel;
    auto& b = bruecke;
    const int st = int(stufe), n = spielerzahl();
    if (b.fertig > 0) return ++b.fertig < 150;
    if (b.flut > 0) {  // die Welle nimmt alles mit, was in diesem Bach liegt
        auto& q = b.bach[b.nr];
        if (++b.flut == FLUT_DA) q.liegt.fill(0);
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[i];
            if (!p.aktiv) continue;
            p.stein = false;
            if (b.flut > FLUT_DA - 12 && p.pos.x > q.a - 1.5f && p.pos.x < q.b + 1) {
                p.pos.x = std::max(q.a - 1.6f, p.pos.x - .3f);  // ans Ufer gespült
                p.schutz = std::max(p.schutz, 20);
            }
        }
        if (b.flut > FLUT_ENDE) b.flut = 0, neuerVersuch();
        return true;
    }
    if (s.runde == 0) {
        if (s.t < 30) return true;
        s.runde = b.nr + 1;
        const int zeit[STUFEN][3] = {{100, 130, 170}, {62, 84, 110}, {46, 60, 80}, {36, 44, 60}};
        b.zeit = b.frist = zeit[st][b.nr] * TAKT *
                           (n > 1    ? (st > 1 ? 26 : 21)
                            : st > 1 ? 16
                                     : 18) /
                           20 * (helfer ? 5 : 4) / 4;
        if (st < 3) b.frist = b.zeit = b.zeit * (5 + std::min(pech, 4)) / 5;  // jeder Fehlversuch gibt etwas mehr Zeit
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
        return true;
    }
    auto& q = b.bach[b.nr];
    if (q.fertig) {  // alle hinüber, dann geht es am nächsten Bach weiter
        bool alle = true;
        for (auto& p : sp) alle &= !p.aktiv || p.z == SZ::Blase || p.pos.x > q.b;
        if (++b.warte < 60 || (!alle && b.warte < BRUECKE_WARTET)) return true;
        for (int i = 0; i < MAX_SPIELER; i++)  // wer noch drüben steht, wird nachgeholt. Sonst fehlt er im Bild
            if (sp[i].aktiv && sp[i].pos.x < q.b) holen(i, {q.b + 3.f, b.mitte});
        b.nr++, b.warte = 0, s.runde = 0, s.t = 0, b.froschPause = 300;
        return true;
    }
    // Der Fels: Er rollt erst, wenn alles andere liegt. Je mehr schieben, desto schneller
    const bool steht = brueckeSteht(b.nr);
    b.schiebt = 0;
    if (q.fels && steht) {
        int zahl = 0;
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[i];
            if (!p.aktiv || p.z != SZ::Frei || !p.laeuft || p.blick.x < .4f) continue;
            const V2 d = b.fels - p.pos;
            if (d.x > .4f && d.x < FELS_R + 1.1f && std::fabs(d.z) < 1.7f) {
                zahl++, b.schiebt |= 1 << i, p.stein = false;
                p.pos.z +=
                    std::clamp(b.mitte + std::clamp(-d.z, -.9f, .9f) - p.pos.z, -.05f, .05f);  // rutscht nicht ab
            }
        }
        const float soll = zahl ? 1.f + 2.4f * float(zahl) / float(n) : 0;
        b.tempo += std::clamp(soll - b.tempo, -.05f, .03f);
        const float ds = std::max(0.f, b.tempo) * DT;
        b.fels.x += ds, b.rollt += ds / FELS_R;
        if (ds > 0 && takt % 24 == 0) melde(EA::BrueckeRollt, b.fels, float(zahl));
        if (b.fels.x > q.b - BR_FELS * .5f) b.fels.x = q.b - BR_FELS * .5f, q.fertig = true;
    } else if (steht)
        q.fertig = true;
    if (q.fertig) {
        b.tempo = 0;
        haltepunkt = b.nr + 1;
        for (auto& g : ge)
            if (g.lebt && g.frosch) g.lebt = false, melde(EA::FroschWeg, g.pos);
        for (auto& f : gf) f.lebt = false;
        for (auto& p : sp) p.stein = false;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].z == SZ::Blase) befreie(i, -1);
        melde(EA::BrueckeFertig, {(q.a + q.b) * .5f, b.mitte}, float(b.nr + 1));
        if (b.nr == 2) b.fertig = 1;
        return true;
    }
    // Frösche: springen aus dem Wasser und hüpfen den Trägern vor die Füße
    int frosch = 0;
    for (auto& g : ge) {
        if (!g.lebt || !g.frosch) continue;
        frosch++;
        const int satt[STUFEN] = {1, 2, 3, 4};  // nach ein paar Sprüngen hat er genug und taucht wieder ab
        if (g.z == GZ::Pause && g.t == 1) g.zahl++;
        if (g.zahl >= std::max(1, satt[st] - (n < 2)) && g.z != GZ::Ansage && (g.z != GZ::Pause || g.t > 40))
            g.lebt = false, melde(EA::FroschWeg, g.pos);
    }
    const int zugleich = b.nr + st < 1 ? 0 : n < 2 ? 1 : 1 + (st > 1 && b.nr) + (st > 2 && n > 3);
    if (frosch < zugleich && --b.froschPause <= 0) {
        const float seite = zufall.n() % 2 ? 1.f : -1.f;
        const V2 wo{q.a + zufall.f(1.2f, 4.5f), b.mitte + seite * zufall.f(4.4f, 5.6f)};
        if (const int g = erzeuge(Art::Schleim, wo); g >= 0) {
            ge[g].frosch = ge[g].matt = true;
            melde(EA::FroschDa, wo);
        }
        const int pause[STUFEN] = {540, 380, 290, 240};
        b.froschPause = pause[st] - (st < 2 ? (n - 1) * 25 : 0);
    }
    if (b.frist == 12 * TAKT) melde(EA::BrueckeBald, {q.a, b.mitte});
    if (--b.frist <= 0) {
        b.flut = 1;
        for (auto& g : ge)
            if (g.lebt && g.frosch) g.lebt = false, melde(EA::FroschWeg, g.pos);
        for (auto& f : gf) f.lebt = false;
        for (auto& x : steine) x.t = -1;
        melde(EA::BrueckeFlut, {(q.a + q.b) * .5f, b.mitte});
    }
    return true;
}
// Wahr: Der Computer hat etwas zu tun
bool Welt::brueckeComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& b = bruecke;
    const auto& q = b.bach[b.nr];
    if (p.z == SZ::Blase || b.flut) return false;
    e.angriff = e.abwehr = e.sprung = false;
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    const float spur = b.mitte + (spielerzahl() < 2 ? 0 : p.stein ? .8f : -.8f);
    auto geh = [&](V2 o, float nah = .3f) {  // am Ufer frei, über den Bach nur auf der Brücke
        const Bach* im = nullptr;
        for (auto& x : b.bach)
            if (std::min(p.pos.x, o.x) < x.b + .6f && std::max(p.pos.x, o.x) > x.a - .6f) im = &x;
        V2 hin = o;
        if (im) {
            const bool drauf = p.pos.x > im->a - .5f && p.pos.x < im->b + .5f;
            const float z = o.x > im->a && o.x < im->b ? o.z : spur;
            if (drauf)
                hin = {o.x > p.pos.x ? p.pos.x + 2 : p.pos.x - 2, z};
            else if (std::fabs(p.pos.z - z) > 1.f)
                hin = {o.x > p.pos.x ? im->a - 1.3f : im->b + 1.3f, z};
            else
                hin = {o.x, z};
        }
        if (laenge(hin - p.pos) > nah) e.weg = norm(hin - p.pos);
        return true;
    };
    if (b.fertig) return true;
    if (q.fertig) return geh({q.b + 3.f + nr * .8f, b.mitte - 1.5f + nr}, 1);
    const uint32_t h = uint32_t(takt / 50) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    if (float((h >> 7) % 1000) / 1000 > .55f + .45f * koennen) return true;  // träumt
    if (p.stein) {
        int an = -1;
        const int k = brueckeFrei(p.pos);
        if (k < 0) return geh({q.a - 2.5f - nr, b.mitte + 2.5f}, 1);
        if (laenge(brueckePlatz(k) - p.pos) < LEGEN - .2f) {
            e.sprung = true;
            return true;
        }
        if (brueckeWurfziel(i, an) && (h >> 3) % 100 < uint32_t(60 * koennen)) e.angriff = takt % 10 < 4;
        return geh(brueckePlatz(k), .1f);
    }
    if (q.fels && brueckeSteht(b.nr)) {
        const float z = b.mitte + (spielerzahl() < 2 ? 0 : float(nr) - (spielerzahl() - 1) * .5f) * .8f;
        if (b.fels.x - p.pos.x < 1.f || std::fabs(p.pos.z - z) > .9f) {
            if (b.fels.x - p.pos.x < 1.3f && std::fabs(p.pos.z - b.mitte) < 2.2f && b.fels.x < q.a - 1)
                return geh({p.pos.x - 1.5f, p.pos.z < b.mitte ? b.mitte - 3 : b.mitte + 3});
            return geh({b.fels.x - FELS_R - 1.2f, z});
        }
        e.weg = {1, (z - p.pos.z) * .3f};
        return true;
    }
    // Wie viele Steine fehlen noch, die keiner holt oder trägt?
    int fehlt = 0, unterwegs = 0;
    for (int k = 0; k < q.spalten * 2; k += spielerzahl() < 2 ? 2 : 1) fehlt += !q.liegt[k];
    for (auto& x : steine) unterwegs += x.t >= 0;
    const Ding* haufen = nullptr;
    for (auto& d : dinge)
        if (d.art == DA::Steine && katapultHier(d) && d.pos.x > q.a - BR_BACH && d.pos.x < q.a &&
            (!haufen || laenge(d.pos - p.pos) < laenge(haufen->pos - p.pos)))
            haufen = &d;
    for (int k = 0; k < MAX_SPIELER; k++)  // auf jemanden, der nur herumsteht, wartet keiner
        unterwegs += k != i && sp[k].aktiv && (sp[k].computer || sp[k].laeuft || sp[k].oeffnet >= 0) &&
                     (sp[k].stein || (haufen && k < i && sp[k].z != SZ::Blase));
    if (!haufen || unterwegs >= fehlt) return geh({q.a - 2.5f - nr * 1.2f, b.mitte - 3.f}, 1);
    const int g = dingBei(i);
    if (g >= 0 && dinge[g].art == DA::Steine) {
        e.sprung = p.oeffnet >= 0 || takt % 2;
        return true;
    }
    return geh(haufen->pos);
}
}  // namespace sim
