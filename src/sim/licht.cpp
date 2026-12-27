// „Trag das Licht": Funkel, das letzte Flämmchen vom Dorffeuer, muss durch den Schneesturm. Einer trägt ihn, ein Freund
// stellt sich in den Wind, die anderen halten die Gegner fern. Unterwegs stecken Feuerschalen an, dort erholt er sich
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float NAH_SCHALE = 2.4f, NIMMT = 1.5f, FREUND_WEIT = 10, SCHALE_R = .75f, GRUPPE = 11;
constexpr int STOSS_RUHE = 32, AUS_ENDE = 130, SCHMILZT = 100, FERTIG = 200, KLEMMT = 25, TRAEGE = 300;
static float quer(V2 a, V2 b) { return std::fabs(a.x * b.z - a.z * b.x); }
V2 Welt::lichtSchale(int k) const {  // 0 am Anfang, dann je Abschnitt drei kleine und eine große
    const auto& f = plan.kampf[licht.platz].f;
    if (k == 0) return {f.a.x + 5, f.mitte().z - 2.5f};
    const int r = (k - 1) / LI_JE, n = (k - 1) % LI_JE;
    const float x[LI_JE] = {13, 21.5f, 30, LI_FEUER}, z = n == LI_JE - 1 ? 0 : (n + r) % 2 ? 3.4f : -3.4f;
    return {f.a.x + r * LI_RUNDE + x[n], f.mitte().z + z};
}
float Welt::lichtWand(int nr) const { return plan.kampf[licht.platz].f.a.x + nr * LI_RUNDE + LI_WAND; }
int Welt::lichtTraegt() const { return spiel.art == SA::Licht && licht.z == LZ::Hand ? licht.wer : -1; }
int Welt::lichtFreund(int i) const {  // wem könnte ich ihn zuwerfen
    int best = -1;
    float nah = FREUND_WEIT;
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& q = sp[k];
        if (k == i || !q.aktiv || q.z != SZ::Frei || q.fest > 0) continue;
        if (const float l = laenge(q.pos - sp[i].pos); l < nah) nah = l, best = k;
    }
    return best;
}
V2 Welt::lichtPlatz() const { return licht.ort - licht.wind * 1.7f; }  // hier steht ein Freund richtig
// Wer oder was hält den Wind ab? 1 ein Freund, 2 ein Fels, 3 die eigenen Hände, 4 eine brennende Schale ist nah
int Welt::lichtSchutz() const {
    const auto& l = licht;
    for (int k = 0; k <= l.letzte; k++)
        if (laenge(lichtSchale(k) - l.ort) < NAH_SCHALE) return 4;
    for (int k = 0; k < MAX_SPIELER; k++) {
        if (k == l.wer || !sp[k].aktiv || sp[k].z == SZ::Blase) continue;
        const V2 d = sp[k].pos - l.ort;
        const float vor = -(d.x * l.wind.x + d.z * l.wind.z);
        if (vor > .3f && vor < 3.f && quer(d, l.wind) < 1.15f) return 1;
    }
    for (auto& d : dinge) {
        if (d.art != DA::Eisfels) continue;
        const V2 o = d.pos - l.ort;
        const float vor = -(o.x * l.wind.x + o.z * l.wind.z);
        if (vor > .3f && vor < 4.2f && quer(o, l.wind) < 1.5f) return 2;
    }
    return l.haende ? 3 : 0;
}
void Welt::lichtBauen() {
    licht = Licht{};
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Licht)
            licht.platz = int(k), licht.mitte = plan.kampf[k].f.mitte().z, licht.ort = lichtSchale(0);
}
void Welt::lichtStarten() {
    auto& l = licht;
    const int fort = l.da ? l.boten : 0;
    l = Licht{};
    spiel.runde = 0;
    l.da = true, l.platz = kampf, l.mitte = feldMitte().z, l.boten = fort;
    l.nr = std::min(haltepunkt, teile() - 1);
    l.letzte = l.nr * LI_JE;
    l.ort = lichtSchale(l.letzte);
    const int funken[STUFEN] = {99, 6, 4, 2};
    l.funken = funken[int(stufe)] + (stufe == Stufe::Mittel ? std::min(pech, 4) * 2 : hart() ? 0 : std::min(pech, 4));
    l.pause = 200;
    l.gegnerPause = 240;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && (l.nr || pech || sp[i].pos.x > l.ort.x + 8))
            sp[i].pos = l.ort + V2{-1.f, 1.8f} + V2{-.6f, 1.f} * float(i);
}
// Schalen stehen im Weg, und vor der Eiswand geht es nicht weiter
void Welt::lichtRand(V2& p, float r) const {
    if (licht.platz < 0) return;
    for (int k = 0; k <= lichtSchalen(); k++) {
        const V2 d = p - lichtSchale(k);
        const float R = (licht.gross(k) ? 1.3f : SCHALE_R) + r;
        if (laenge(d) < R) p = lichtSchale(k) + (laenge(d) > .02f ? norm(d) : V2{0, 1}) * R;
    }
    if (spiel.art == SA::Licht && licht.nr < teile() - 1 && licht.taut < SCHMILZT) p.x = std::min(p.x, lichtWand(licht.nr) - r);
}
// Niemand läuft so weit voraus oder zurück, dass das Licht aus dem Bild verschwindet
void Welt::lichtGruppe() {
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || i == lichtTraegt()) continue;
        const float x = licht.ort.x;
        p.pos.x = std::clamp(p.pos.x, std::min(x - GRUPPE, stand[i].x), std::max(x + GRUPPE, stand[i].x));
        const bool weit = std::fabs(p.pos.x - x) > GRUPPE + 1.5f;
        licht.fern[i] = weit && !p.laeuft ? licht.fern[i] + 1 : 0;
        if (licht.fern[i] > 150 && licht.z == LZ::Hand) licht.fern[i] = 0, holen(i, licht.ort + V2{0, 2});
    }
}
void Welt::lichtAus() {
    auto& l = licht;
    melde(EA::LichtAus, l.ort, float(l.funken - 1));
    l.boten++;
    l.z = LZ::Schale, l.t = 0, l.wer = -1, l.haende = false;
    if (--l.funken < 0) l.aus = 1;
    l.ort = lichtSchale(l.letzte);
    l.kraft = 1;
}
void Welt::lichtFaellt() {
    auto& l = licht;
    const float weg[STUFEN] = {.12f, .22f, .32f, .42f};
    auto& p = sp[l.wer];
    l.kraft -= weg[int(stufe)];
    l.von = p.pos, l.ort = p.pos + p.blick * 1.3f, l.z = LZ::Boden, l.t = 0;
    imFeld(l.ort, 1), lichtRand(l.ort, .4f);
    melde(EA::LichtFaellt, l.ort, float(l.wer));
    l.wer = -1, l.haende = false;
}
// Funkel faucht: Ein Feuerkranz schubst alle weg, kostet ihn aber Kraft
void Welt::lichtStoss(int i) {
    auto& l = licht;
    if (l.ruhe > 0) return;
    if (l.kraft < .3f) return melde(EA::Leer, sp[i].pos, float(i));
    l.kraft -= .16f, l.ruhe = STOSS_RUHE;
    melde(EA::LichtStoss, sp[i].pos, LI_STOSS);
    for (int k = 0; k < MAX_GEGNER; k++)
        if (auto& g = ge[k]; g.lebt && !steht(g.art) && g.z != GZ::Entsteht && abstand(g, sp[i].pos) < LI_STOSS)
            schadeGegner(k, 5, g.pos - sp[i].pos, 10, still(i), Ha::Knall, El::Feuer);
}
// Am Dorffeuer: Jedes Pusten facht es ein Stück an
void Welt::lichtPust(int i) {
    auto& l = licht;
    if (l.t < 40 || laenge(sp[i].pos - l.ort) > LI_PUST) return;
    l.glut += 1.f / (6 + 7 * spielerzahl());
    l.pust[i] = 12;
    sp[i].blick = norm(l.ort - sp[i].pos);
    gutschrift(i, 1);
    melde(EA::LichtPust, sp[i].pos, float(i));
}
// Wer ihn trägt, hat beide Hände voll: A wirft ihn zu, X faucht, ZL hält die Hände davor
void Welt::lichtHeld(int i, Eingabe& e, bool neuA, bool neuS) {
    auto& p = sp[i];
    auto& l = licht;
    if (p.z != SZ::Frei) return;
    l.ruht = laenge(e.weg) < .2f && !e.abwehr && !e.angriff && !e.spezial ? l.ruht + 1 : 0;
    if (l.t < KLEMMT) neuA = false;  // wer eben noch gehauen hat, wirft ihn nicht gleich weiter
    const int f = lichtFreund(i);
    if (neuA && f >= 0) {
        p.blick = norm(sp[f].pos - p.pos);
        l.z = LZ::Fliegt, l.von = p.pos, l.ort = sp[f].pos, l.wer = f, l.t = 0, l.haende = false;
        gutschrift(i, 2);
        return melde(EA::LichtWurf, p.pos, float(i));
    }
    if (neuA || neuS) lichtStoss(i);
    l.haende = e.abwehr;
    if (l.haende) {
        e.weg = {};
        if (l.wz != WZ::Ruhe) p.blick = norm(p.blick + l.wind * .3f);  // dreht dem Wind den Rücken zu
    }
}
void Welt::lichtWind() {
    auto& l = licht;
    const int st = int(stufe), n = spielerzahl();
    const int pause[STUFEN] = {260, 190, 150, 110}, ansage[STUFEN] = {110, 84, 70, 56},
              dauer[STUFEN] = {120, 160, 190, 220};
    l.wt++;
    if (l.wz == WZ::Ruhe) {
        if (l.wt < l.pause) return;
        const float seite = l.nr == 0 ? 1.f : l.boeen % 2 ? -1.f : 1.f;
        l.wind = teilArt(l.nr) < 2 ? V2{0, seite} : norm(V2{-1, l.boeen % 3 == 2 ? .5f : l.boeen % 3 == 1 ? -.5f : 0});
        l.wz = WZ::Ansage, l.wt = 0, l.dauer = ansagezeit(ansage[st]);
        melde(EA::WindKommt, l.ort, float(l.dauer), El::Kein, l.wind);
    } else if (l.wz == WZ::Ansage) {
        if (l.wt < l.dauer) return;
        l.wz = WZ::Weht, l.wt = 0, l.dauer = dauer[st] + (teilArt(l.nr) == 2 ? 60 : 0);
        melde(EA::WindWeht, l.ort, float(l.dauer), El::Kein, l.wind);
    } else if (l.wt >= l.dauer) {
        l.wz = WZ::Ruhe, l.wt = 0, l.boeen++;
        l.pause = pause[st] * (teilArt(l.nr) == 2 ? 2 : 3) / 3 + (n < 2 ? 40 : 0) + int(zufall.n() % 40);
        melde(EA::WindAus, l.ort);
    }
}
void Welt::lichtGegner() {
    auto& l = licht;
    const int st = int(stufe), n = spielerzahl();
    const int alle[STUFEN][3] = {{0, 3, 4}, {3, 7, 8}, {5, 10, 12}, {8, 14, 16}};
    const int soll = (alle[st][teilArt(l.nr)] * (1 + n) + 1) / 3;
    const int zugleich = std::max(1, (st + 1 + teilArt(l.nr)) * (1 + n) / 5 + (st > 1));
    if (l.gegner >= soll || l.z == LZ::Schale || gegnerzahl() >= zugleich || --l.gegnerPause > 0) return;
    const int pause[STUFEN] = {200, 120, 90, 60};
    l.gegnerPause = pause[st] / (n > 2 ? 2 : 1);
    // sie kommen aus dem Dunkeln, mal von vorn, mal von hinten
    const float ab = zufall.f(6.5f, 9.5f), weit = zufall.n() % 4 ? ab : -ab, seite = zufall.n() % 2 ? 1.f : -1.f;
    V2 wo{l.ort.x + weit, feldMitte().z + seite * zufall.f(2, 5.4f)};
    wo.x = std::clamp(wo.x, plan.kampf[l.platz].f.a.x + 1, l.nr < teile() - 1 ? lichtWand(l.nr) - 1.5f : lichtWand(l.nr));
    const uint32_t z = zufall.n() % 10;
    const Art a = l.nr == 0 ? Art::Knochling : z < 6 ? Art::Wicht : z < 8 ? Art::Knochling : Art::Kobold;
    if (erzeuge(a, wo) >= 0) l.gegner++;
}
bool Welt::lichtSpiel() {
    auto& l = licht;
    auto& s = spiel;
    const int st = int(stufe), n = spielerzahl();
    l.t++;
    if (l.ruhe > 0) l.ruhe--;
    if (l.aus > 0) {  // kein Funke mehr übrig
        if (++l.aus > AUS_ENDE) neuerVersuch();
        return true;
    }
    if (s.runde == 0) {
        if (s.t < 30) return true;
        s.runde = l.nr + 1;
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
        return true;
    }
    lichtGruppe();
    if (l.fertig > 0) return ++l.fertig < FERTIG;
    if (l.pusten) {
        l.glut = std::max(0.f, l.glut - .025f * DT);
        for (int& x : l.pust) x = std::max(0, x - 1);
        if (l.glut < 1) return true;
        l.pusten = false, l.fertig = 1;
        melde(EA::LichtFertig, l.ort, float(l.boten));
        return true;
    }
    if (l.taut > 0) {  // die Eiswand schmilzt
        l.z = LZ::Schale;
        if (++l.taut < SCHMILZT) return true;
        if (l.taut == SCHMILZT) melde(EA::EisWeg, {lichtWand(l.nr), feldMitte().z});
        l.nr++, l.taut = 0, l.gegner = 0, l.gegnerPause = 150, l.boeen = 0, l.pause = 150, l.wt = 0;
        const int funken[STUFEN] = {99, 6, 4, 2};
        l.funken = std::max(l.funken, funken[st]);
        s.runde = l.nr + 1;
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
        return true;
    }
    if (l.z == LZ::Hand) {
        auto& p = sp[l.wer];
        l.ort = p.pos;
        if (!p.aktiv || laesstLos(p))
            lichtFaellt();
        else if (l.ruht > TRAEGE)  // er rührt sich nicht: Wer herankommt, nimmt ihm Funkel ab
            for (int i = 0; i < MAX_SPIELER; i++)
                if (auto& q = sp[i]; i != l.wer && q.aktiv && q.z == SZ::Frei && laenge(q.pos - l.ort) < NIMMT) {
                    l.wer = i, l.t = 0, l.ruht = 0, l.haende = false;
                    melde(EA::LichtHat, q.pos, float(i));
                    break;
                }
    } else if (l.z == LZ::Fliegt) {
        auto& p = sp[l.wer];
        l.ort = p.pos;
        if (l.t >= LI_FLUG) {
            if (p.aktiv && p.z != SZ::Blase && p.z != SZ::Getroffen) {
                l.z = LZ::Hand, l.t = 0, l.ruht = 0;
                gutschrift(l.wer, 2);
                melde(EA::LichtHat, p.pos, float(l.wer), El::Kein, {1, 0});
            } else
                lichtFaellt();
        }
    }
    if ((l.z == LZ::Schale && l.t > 40) || (l.z == LZ::Boden && l.t > 24)) {
        int wer = -1;
        float nah = NIMMT + (l.z == LZ::Boden ? 0 : l.gross(l.letzte) ? .9f : .35f);
        for (int i = 0; i < MAX_SPIELER; i++)
            if (auto& p = sp[i];
                p.aktiv && (p.z == SZ::Frei || p.z == SZ::Angriff) && p.fest <= 0 && laenge(p.pos - l.ort) < nah)
                nah = laenge(p.pos - l.ort), wer = i;
        if (wer >= 0) {
            l.z = LZ::Hand, l.wer = wer, l.t = 0, l.ruht = 0, l.ort = sp[wer].pos;
            if (sp[wer].z == SZ::Angriff) sp[wer].z = SZ::Frei, sp[wer].t = 0;
            sp[wer].ladung = 0;
            melde(EA::LichtHat, l.ort, float(wer));
        }
    }
    lichtWind();
    lichtGegner();
    if (l.z == LZ::Schale) return true;  // in der Schale kann ihm nichts passieren
    // Schalen anstecken
    int an = 0;  // die weiteste, an der er vorbeikommt. Was dazwischen liegt, fängt mit Feuer
    for (int k = l.letzte + 1; k <= (l.nr + 1) * LI_JE && l.z == LZ::Hand; k++)
        if (laenge(lichtSchale(k) - l.ort) < NAH_SCHALE + (l.gross(k) ? .9f : 0.f)) an = k;
    if (an) {
        l.letzte = an;
        gutschrift(l.wer, 8);
        const bool gross = l.gross(l.letzte);
        melde(EA::SchaleAn, lichtSchale(l.letzte), gross ? 1.f : 0.f);
        if (gross) {
            for (auto& g : ge)
                if (g.lebt && !steht(g.art) && g.z != GZ::Schlaeft) {
                    melde(EA::Staub, g.pos, 1), g.lebt = false;
                    teamPunkte += g.matt ? 0 : anteil(g.art), besiegt++;
                }
            for (auto& f : gf) f.lebt = false;
            for (auto& x : gs) x.lebt = x.lebt && x.art != GA::Feind;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && sp[i].z == SZ::Blase) befreie(i, -1);
            for (auto& p : sp)
                if (p.aktiv) p.leben = std::min(p.maxLeben, p.leben + 2);
            l.z = LZ::Schale, l.t = 0, l.wer = -1, l.ort = lichtSchale(l.letzte), l.kraft = 1, l.haende = false;
            l.wz = WZ::Ruhe, l.wt = 0;
            haltepunkt = std::min(teile() - 1, l.nr + 1);
            if (l.nr == teile() - 1)
                l.pusten = true, l.t = 0;
            else
                l.taut = 1;
            return true;
        }
    }
    // Wie es ihm geht
    const float brennt[STUFEN] = {.008f, .024f, .034f, .038f}, weht[STUFEN] = {.2f, .34f, .46f, .62f};
    l.schutz = lichtSchutz();
    float um = -brennt[st] * (l.z == LZ::Boden ? 4 : 1);
    if (l.wz == WZ::Weht &&
        (!l.schutz || l.schutz == 3))  // die eigenen Hände halten nur einen Teil ab, ein Freund alles
        um -= weht[st] * (l.schutz ? (n < 2 ? .15f : .38f) : n < 2 ? .85f : 1.f);
    if (l.schutz == 4) um = .9f;
    if (l.wz == WZ::Weht && l.schutz == 1 && takt % 30 == 0)
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != l.wer && sp[k].aktiv && sp[k].z != SZ::Blase && laenge(sp[k].pos - lichtPlatz()) < 1.5f) {
                gutschrift(k, 1);
                break;
            }
    const float vor = l.kraft;
    l.kraft = std::min(1.f, l.kraft + um * DT);
    if (vor > .3f && l.kraft <= .3f) melde(EA::LichtSchwach, l.ort);
    if (l.kraft <= 0) return lichtAus(), true;
    // Eingefrorene Glöckchen tauen in seiner Nähe auf
    for (auto& d : dinge) {
        if (d.art != DA::Gloeckchen || d.fertig) continue;
        if (l.z == LZ::Hand && laenge(d.pos - l.ort) < LI_TAUT) {
            d.wer = l.wer, d.auf += 1.f / 50;
            if (d.auf < 1) continue;
            d.fertig = true, d.t = 0, d.wer = -1;
            gesammelt += plan.sammeln == DA::Gloeckchen;
            gutschrift(l.wer, 5);
            melde(EA::Gloeckchen, d.pos, float(gesammelt));
        } else
            d.auf = std::max(0.f, d.auf - .004f), d.wer = -1;
    }
    return true;
}
// Wahr: Der Computer hat etwas zu tun
bool Welt::lichtComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& l = licht;
    if (spiel.art != SA::Licht || p.z == SZ::Blase || wellenPause > 0 || l.aus || spiel.runde == 0) return false;
    const uint32_t h = uint32_t(takt / 40) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const bool wach = float((h >> 7) % 1000) / 1000 < .4f + .6f * koennen;
    auto geh = [&](V2 o, float nah) {
        e = Eingabe{};
        V2 d = o - p.pos;
        if (laenge(d) < nah) return true;
        d = norm(d);
        for (int k = 0; k <= lichtSchalen(); k++) {  // um die Schalen herum
            const V2 q = lichtSchale(k) - p.pos;
            if (laenge(q) > 2.6f || laenge(lichtSchale(k) - o) < 1.f || punkt(d, norm(q)) < .55f) continue;
            const V2 s{q.z, -q.x};
            d = norm(norm(s) * (punkt(s, d) >= 0 ? 1.f : -1.f) + d * .3f);
        }
        e.weg = d;
        return true;
    };
    if (l.pusten) {
        geh(l.ort + V2{(i - 1.5f) * 1.6f, 2.6f}, .6f);
        e.angriff = laenge(p.pos - l.ort) < LI_PUST - 1 && takt % (koennen > .6f ? 14 : 24) < 6;
        return true;
    }
    if (l.fertig) return geh(l.ort + V2{(i - 1.5f) * 1.6f, 3.2f}, .5f);
    const int wer = lichtTraegt();
    const bool gefahr = l.wz == WZ::Weht || (l.wz == WZ::Ansage && l.wt > l.dauer - 26);
    if (wer == i) {
        int eng = 0;
        for (auto& g : ge) eng += g.lebt && !steht(g.art) && g.z != GZ::Entsteht && abstand(g, p.pos) < 2.5f;
        V2 hin = lichtSchale(std::min(l.letzte + 1, lichtSchalen()));
        if (l.kraft > .5f || l.schutz == 4)
            for (auto& d : dinge)
                if (d.art == DA::Gloeckchen && !d.fertig && laenge(d.pos - p.pos) < 7.5f &&
                    (l.nr == teile() - 1 || d.pos.x < lichtWand(l.nr)))
                    hin = d.pos;
        geh(hin, .9f);
        if (eng && l.kraft > .42f && l.ruhe <= 0 && wach) e.spezial = !p.vorher.spezial;
        const int f = lichtFreund(i);
        if (f >= 0 && eng > 1 && p.leben <= 2 && laenge(sp[f].pos - p.pos) > 3 && wach) e.angriff = !p.vorher.angriff;
        if (gefahr && wach && (!l.schutz || l.schutz == 3)) e.abwehr = true, e.weg = {};
        if (l.wz == WZ::Weht && l.schutz == 1) e.weg = e.weg * .8f;  // der Freund muss mitkommen
        return true;
    }
    if (wer < 0) {  // Er liegt da oder sitzt in der Schale: Wer am nächsten ist, holt ihn. Menschen zuerst
        if (l.z == LZ::Fliegt || l.taut) return false;
        bool naeher = false;
        for (int k = 0; k < MAX_SPIELER; k++) {
            if (k == i || !sp[k].aktiv || sp[k].z == SZ::Blase) continue;
            if (!sp[k].computer && l.t < 240 && l.z == LZ::Schale) naeher = true;
            naeher |= (sp[k].computer || sp[k].laeuft) &&
                      laenge(sp[k].pos - l.ort) + (k < i ? 0.f : .01f) < laenge(p.pos - l.ort);
        }
        if (!naeher) return geh(l.ort, .2f);
        return false;
    }
    int schirm = -1;  // wer sich in den Wind stellt
    for (int k = 0; k < MAX_SPIELER && schirm < 0; k++)
        if (k != wer && sp[k].aktiv && sp[k].computer && sp[k].z != SZ::Blase) schirm = k;
    if (schirm == i && l.wz != WZ::Ruhe && wach) return geh(lichtPlatz() + V2{l.wind.x ? .3f : 0, 0}, .22f);
    if (gegnerBei(p.pos, 7)) return false;
    return geh(l.ort + V2{-1.5f - i * .5f, (i % 2 ? 1.f : -1.f) * 2.4f}, 1.2f);
}
}  // namespace sim
