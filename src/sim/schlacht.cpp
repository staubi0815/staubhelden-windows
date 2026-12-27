// „Zwei Wege": Eine Schlucht teilt die Gruppe. Schneeballschlacht hinüber: Was hier im Weg ist, treffen nur die Freunde
// drüben. Drei Abschnitte, jeder endet an zwei Toren. Wer dreimal getroffen wird, ist ein Schneemann, bis ihn ein
// Freund befreit
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int RUHE = 21, RUHE_GROSS = 30, FERTIG = 190, DREHT = 55, SCHICHTEN = 3, AUF = 40;
constexpr float FLUG = .42f;  // so weit fliegt ein Ball je Takt
constexpr float NAH_BURG = 1.15f, GRUPPE = 15;
static V2 drueben(V2 p, float mitte) { return {p.x, 2 * mitte - p.z}; }

void Welt::schlachtBauen() {
    schlacht = Schlacht{};
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Schlacht)
            schlacht.platz = int(k), schlacht.ab = plan.kampf[k].f.a.x + SB_AB,
            schlacht.mitte = plan.kampf[k].f.mitte().z;
}
void Welt::schlachtStarten() {
    const Schlacht alt = schlacht;
    schlachtBauen();
    auto& l = schlacht;
    l.nr = std::min(haltepunkt, teile() - 1);
    spiel.runde = 0;  // auch nach einem Neustart erst aufteilen
    l.patzer = pech || haltepunkt ? alt.patzer : 0;
    for (int k = 0; k < l.nr; k++) l.tor[size_t(k)] = {AUF, AUF};
    if (pech || haltepunkt)
        for (int i = 0, n = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) sp[i].pos = {l.ab + l.nr * SB_RUNDE + 1.5f - n / 2, l.mitte + (n % 2 ? -4.6f : 4.6f)}, n++;
}
// Ein neuer Abschnitt: Burgen und Zielscheiben
void Welt::schlachtAbschnitt() {
    auto& l = schlacht;
    const int st = int(stufe), n = spielerzahl();
    const int burgen[STUFEN][3] = {{1, 2, 2}, {2, 2, 3}, {2, 3, 3}, {3, 3, 3}}, ringe[STUFEN] = {4, 5, 5, 6};
    const float x[3] = {13, 19.5f, 8}, z[3] = {6.4f, 5.4f, 7};
    const float a = l.ab + l.nr * SB_RUNDE;
    l.burg.clear();
    for (int s = 0; s < 2; s++) {
        const float seite = s ? 1.f : -1.f;
        for (int k = 0; k < burgen[st][teilArt(l.nr)]; k++) {
            Schneeburg b;
            b.pos = {a + x[(k + l.nr) % 3] + (s ? 1.2f : 0), l.mitte + seite * z[(k + l.nr) % 3]};
            b.seite = s, b.wichte = 1 + (st > 0) + (n > 2) + (st > 1 && k == 0 && (n > 1 || hart())),
            b.t = -k * 45 - s * 25;
            l.burg.push_back(b);
        }
        auto& c = l.scheibe[s] = Scheibe{};
        c.pos = {l.torX(l.nr) - 1.8f, l.mitte + seite * 3.7f};
        c.soll = ringe[st] - (teilArt(l.nr) != 1);
    }
    for (auto& s : l.wurf) s.lebt = false;
    l.frist = 0;
}
V2 Welt::schlachtOrt(SB art, int nr) const {
    const auto& l = schlacht;
    return art == SB::Burg      ? l.burg[size_t(nr)].pos
           : art == SB::Scheibe ? l.scheibe[size_t(nr)].pos
           : art == SB::Freund  ? sp[size_t(nr)].pos
           : art == SB::Flocke  ? dinge[size_t(nr)].pos
                                : V2{};
}
// Was ein Ball hier trifft, der gerade an o vorbeikommt: Freunde im Schneemann, Wichte und Scheibe drüben, Flocken
int Welt::schlachtStreift(V2 o, int seite, int wer, bool gross, SB& art) const {
    const auto& l = schlacht;
    const float hilft[STUFEN] = {.45f, .2f, .05f, 0}, mehr = hilft[int(stufe)] + (hart() ? 0 : std::min(pech, 4) * .1f) + (gross ? .5f : 0) + (wer == 4 ? .5f : 0);
    int best = -1;
    float nah = 1e9f;
    art = SB::Nichts;
    auto da = [&](SB a, int nr, float r) {
        if (const float d = laenge(schlachtOrt(a, nr) - o) - r - mehr; d < 0 && d < nah) nah = d, best = nr, art = a;
    };
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != wer && sp[k].aktiv && l.mann[k] > 0) da(SB::Freund, k, .9f);
    if (spiel.art == SA::Schlacht && spiel.runde && !l.fertig) {
        const int s = 1 - seite;
        if (!l.tor[l.nr][s]) da(SB::Scheibe, s, .85f);
        for (size_t k = 0; k < l.burg.size(); k++)
            if (auto& b = l.burg[k]; b.seite == s && b.wichte > 0) da(SB::Burg, int(k), 1.05f);
    }
    for (size_t k = 0; k < dinge.size(); k++)
        if (dinge[k].art == DA::Flocke && !dinge[k].fertig) da(SB::Flocke, int(k), .6f);
    return best;
}
// Ein Ball fliegt geradeaus, wohin man schaut. Was trifft er, wenn sich nichts bewegt, und wo landet er?
int Welt::schlachtBahn(V2 von, V2 blick, int wer, bool gross, SB& art, V2& nach) const {
    for (float l = .8f; l < SB_WEIT; l += .2f)
        if (const int nr = schlachtStreift(nach = von + blick * l, schlachtSeite(von), wer, gross, art); nr >= 0) return nr;
    nach = von + blick * SB_WEIT;
    return -1;
}
void Welt::schlachtWurf(int wer, bool gross) {
    auto& l = schlacht;
    const bool ober = wer == 4;
    if (!ober) l.ruhe[wer] = gross ? RUHE_GROSS : RUHE, l.warf[wer] = 16;
    const V2 von = ober ? l.ober : sp[wer].pos, blick = ober ? l.oberBlick : sp[wer].blick;
    for (auto& w : l.wurf)
        if (!w.lebt) {
            w = Schneewurf{true, gross, von, von + blick * SB_WEIT, 0, int(SB_WEIT / FLUG), wer, SB::Nichts, -1};
            break;
        }
    melde(EA::SbWurf, von, float(wer), El::Kein, {gross ? 1.f : 0.f, 0});
}
void Welt::schlachtFrei(int i, int wer) {
    auto& l = schlacht;
    l.mann[i] = l.schicht[i] = 0;
    sp[i].schutz = std::max(sp[i].schutz, 90);
    if (wer >= 0 && wer < MAX_SPIELER) gutschrift(wer, 10), sp[wer].befreit++;
    melde(EA::SbFrei, sp[i].pos, float(i), El::Kein, {float(wer), 0});
}
bool Welt::schlachtHeld(int i, Eingabe& e, bool neuA) {
    auto& p = sp[i];
    auto& l = schlacht;
    if (l.warf[i] > 0) l.warf[i]--;
    if (l.mann[i] > 0) {  // Schneemann: A strampelt, ein Schneeball von einem Freund geht viel schneller
        if (p.z == SZ::Blase) return l.mann[i] = 0, false;
        p.z = SZ::Frei, p.schub = p.gleit = {}, p.ladung = 0, p.laeuft = p.rennt = p.halten = false;
        p.schutz = std::max(p.schutz, 2);
        l.ladung[i] = 0;
        if (neuA) l.mann[i] = std::max(1, l.mann[i] - (spielerzahl() > 1 ? 34 : 46));
        if (--l.mann[i] <= 0) schlachtFrei(i, -1);
        return true;
    }
    if (l.schicht[i] && ++l.schmilzt[i] > 420) l.schicht[i]--, l.schmilzt[i] = 0;
    if (l.ruhe[i] > 0) l.ruhe[i]--;
    if (p.z != SZ::Frei || l.fertig) return l.ladung[i] = l.will[i] = 0, false;
    if (neuA && l.ruhe[i] > 6) l.will[i] = 1;  // schnell getippt: Der nächste Ball fliegt, sobald er kann
    // A halten zielt: Er bleibt stehen und dreht sich langsam mit dem Stick. Loslassen wirft, lange gehalten eine große Kugel
    if (e.angriff && (l.ladung[i] || l.ruhe[i] <= 0 || (neuA && l.ruhe[i] <= 6))) {
        l.will[i] = 0;
        if (++l.ladung[i] == SB_GROSS) melde(EA::SbVoll, p.pos, float(i));
    } else {
        if (l.will[i] && l.ruhe[i] <= 0) l.will[i] = 0, l.ladung[i] = 1;
        if (l.ladung[i]) {
            const bool gross = l.ladung[i] >= SB_GROSS;
            schlachtWurf(i, gross);
            if (l.spiegel == i) l.spWarf = 7, l.spGross = gross;
        }
        l.ladung[i] = 0;
    }
    if (l.ladung[i] > 5) {
        if (laenge(e.weg) > .2f) {
            const float soll = std::atan2(e.weg.x, e.weg.z), ist = std::atan2(p.blick.x, p.blick.z), d = std::remainder(soll - ist, 6.2832f);
            const float neu = ist + std::clamp(d * .14f, -.07f, .07f);
            p.blick = {std::sin(neu), std::cos(neu)};
        }
        e.weg = {}, e.renn = false;
    }
    return false;
}
// Was passiert, wenn ein Ball der Helden dieses Ziel erreicht
void Welt::schlachtTrifft(const Schneewurf& s, SB art, int nr) {
    auto& l = schlacht;
    const int wer =
        s.wer < MAX_SPIELER ? s.wer : l.spiegel;  // was der Oberwicht trifft, zählt für den, der es vormacht
    auto lohn = [&](int n) {
        if (wer >= 0) gutschrift(wer, n);
    };
    if (art == SB::Freund) {
        if (l.mann[nr] > 0) schlachtFrei(nr, s.wer);
    } else if (art == SB::Flocke) {
        auto& d = dinge[size_t(nr)];
        if (d.fertig) return;
        d.fertig = true, d.t = 0, d.wer = wer, d.nr = gesammelt;
        gesammelt += plan.sammeln == d.art;
        lohn(5);
        melde(EA::SbFlocke, d.pos, float(gesammelt));
    } else if (art == SB::Burg) {
        auto& b = l.burg[size_t(nr)];
        if (b.wichte <= 0) return;
        if (!b.oben && !s.gross) return b.wackelt = 14, melde(EA::SbPaff, b.pos, 1);
        for (int k = s.gross ? 2 : 1; k > 0 && b.wichte > 0; k--)
            b.wichte--, besiegt++, teamPunkte += anteil(Art::Wicht);
        b.oben = false, b.t = -20, b.wackelt = 20;
        lohn(s.gross ? 8 : 6);
        melde(EA::SbWicht, b.pos, float(b.wichte), El::Kein, s.von);
        if (b.wichte <= 0) melde(EA::Staub, b.pos, 1);
    } else if (art == SB::Scheibe) {
        auto& c = l.scheibe[size_t(nr)];
        if (l.tor[l.nr][nr] || c.dreht > 0 || c.an > 0 || spiel.runde == 0) return;
        if (c.zu || (!c.offen && !s.gross)) return melde(EA::SbPaff, c.pos, 2);
        lohn(6);
        c.dreht = DREHT;
        if (teilArt(l.nr) < 2) {
            c.treffer++;
            melde(EA::SbScheibe, c.pos, float(c.treffer), El::Kein, {float(nr), 0});
        } else if (auto& o = l.scheibe[size_t(1 - nr)]; o.an > 0) {  // beide leuchten: ein Ring ist geschafft
            o.an = 0, o.dreht = DREHT;
            c.treffer = ++o.treffer;
            melde(EA::SbZusammen, {c.pos.x, l.mitte}, float(c.treffer));
        } else {
            const int an[STUFEN] = {420, 270, 210, 160};
            c.an = an[int(stufe)] + (hart() ? 0 : std::min(pech, 4) * 40), l.frist = c.an;
            melde(EA::SbLeuchtet, c.pos, float(nr));
        }
        for (int k = 0; k < 2; k++)
            if (!l.tor[l.nr][k] && l.scheibe[k].treffer >= l.scheibe[k].soll) {
                l.tor[l.nr][k] = 1;
                melde(EA::SbTor, {l.torX(l.nr), l.mitte + (k ? 5.f : -5.f)}, float(k));
            }
    }
}
void Welt::schlachtLandet(Schneewurf& s) {
    auto& l = schlacht;
    s.lebt = false;
    if (s.wer < 0) {  // von einem Wicht
        bool traf = false;
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[i];
            if (!p.aktiv || l.mann[i] > 0 || p.z == SZ::Blase || laenge(p.pos - s.nach) > SB_TRIFFT) continue;
            if (p.z == SZ::Rolle || p.schutz > 0) continue;
            if (p.z == SZ::Schild) {
                p.geblockt++, gutschrift(i, 2), traf = true;
                melde(EA::SbPaff, p.pos, 3);
                continue;
            }
            traf = true, l.schmilzt[i] = 0;
            p.schutz = 45, p.schub = norm(s.nach - s.von) * 3.f;
            melde(EA::SbSchicht, p.pos, float(i), El::Kein, {float(++l.schicht[i]), 0});
            if (l.schicht[i] < SCHICHTEN) continue;
            l.mann[i] = SB_MANN, l.ladung[i] = 0, p.schub = {}, p.verloren++;
            melde(EA::SbMann, p.pos, float(i));
        }
        if (!traf) melde(EA::SbPaff, s.nach, 0);
        return;
    }
    bool traf = false;
    if (s.art != SB::Nichts && laenge(schlachtOrt(s.art, s.nr) - s.nach) < 2.6f)
        schlachtTrifft(s, s.art, s.nr), traf = true;
    if (s.gross) {  // spritzt weit: trifft alles ringsum
        for (size_t k = 0; k < l.burg.size(); k++)
            if (!(s.art == SB::Burg && s.nr == int(k)) && laenge(l.burg[k].pos - s.nach) < SB_SPRENGT)
                schlachtTrifft(s, SB::Burg, int(k)), traf = true;
        for (int k = 0; k < 2; k++)
            if (!(s.art == SB::Scheibe && s.nr == k) && laenge(l.scheibe[k].pos - s.nach) < SB_SPRENGT)
                schlachtTrifft(s, SB::Scheibe, k), traf = true;
        for (size_t k = 0; k < dinge.size(); k++)
            if (dinge[k].art == DA::Flocke && !(s.art == SB::Flocke && s.nr == int(k)) &&
                laenge(dinge[k].pos - s.nach) < SB_SPRENGT)
                schlachtTrifft(s, SB::Flocke, int(k)), traf = true;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != s.wer && l.mann[k] > 0 && laenge(sp[k].pos - s.nach) < SB_SPRENGT)
                schlachtTrifft(s, SB::Freund, k), traf = true;
    }
    if (!traf) melde(EA::SbPaff, s.nach, 0);
}
void Welt::schlachtBurgen() {
    auto& l = schlacht;
    const int st = int(stufe), n = spielerzahl();
    const int unten[STUFEN] = {120, 80, 66, 54}, oben[STUFEN] = {170, 125, 108, 94}, flug[STUFEN] = {84, 58, 48, 40};
    for (auto& b : l.burg) {
        if (b.wackelt > 0) b.wackelt--;
        if (b.wichte <= 0) continue;
        b.t++;
        if (!b.oben) {
            if (b.t > unten[st] + (n < 2 ? 30 : 0)) b.oben = true, b.t = 0, b.warf = 0;
            continue;
        }
        const int je[STUFEN] = {99, 99, n < 2 ? 50 : 34, 24};  // Ab Schwer werfen sie mehrmals, bevor sie sich ducken
        if (b.t >= 44 && (b.t - 44) % je[st] == 0 &&
            b.t < oben[st] -
                      8) {  // Er zielt auf den, der auf seiner Seite ist. Den können nur die Freunde drüben schützen
            int wen = -1;
            float nah = 14;
            for (int i = 0; i < MAX_SPIELER; i++) {
                if (!sp[i].aktiv || l.mann[i] > 0 || sp[i].z == SZ::Blase || sp[i].schutz > 0) continue;
                int schon = 0;
                for (auto& w : l.wurf) schon += w.lebt && w.wer < 0 && w.nr == i;
                if (schon > (st > 1)) continue;
                const float d = laenge(sp[i].pos - b.pos) + (l.seite[i] == b.seite ? 0.f : 6.f);
                if (d < nah) nah = d, wen = i;
            }
            if (wen >= 0)
                for (auto& w : l.wurf)
                    if (!w.lebt) {
                        V2 hin = sp[wen].pos;  // ab Mittel zielen sie dorthin, wo er gleich ist
                        if (sp[wen].laeuft && st) hin = hin + (sp[wen].pos - stand[wen]) * (6.f * (1 + st));
                        imFeld(hin, .5f);
                        w = Schneewurf{true, false, b.pos, hin, 0, ansagezeit(flug[st]), -1, SB::Nichts, wen};
                        b.warf = 16;
                        melde(EA::Schneeball, b.pos, 1, El::Kein, w.nach);
                        break;
                    }
        }
        if (b.warf > 0) b.warf--;
        if (b.t > oben[st]) b.oben = false, b.t = 0;
    }
}
void Welt::schlachtScheiben() {
    auto& l = schlacht;
    const int st = int(stufe);
    const int zu[STUFEN] = {50, 80, 95, 105}, auf[STUFEN] = {170, 125, 100, 80};
    const int offen = auf[st] + (hart() ? 0 : std::min(pech, 4) * 15), T = zu[st] + offen;
    for (int s = 0; s < 2; s++) {
        auto& c = l.scheibe[s];
        const int t = spiel.t + s * T / 3;
        bool bewacht = false;  // solange auf dieser Seite noch Wichte sind, halten sie die Scheibe zu
        for (auto& b : l.burg) bewacht |= b.seite == s && b.wichte > 0;
        c.zu = bewacht;
        c.offen = c.dreht <= 0 && !bewacht && t % T < offen;
        if (c.dreht > 0) c.dreht--;
        if (l.nr == 1) {  // die beiden am zweiten Tor fahren hin und her
            const float w = .5f - .5f * std::cos(spiel.t * (.012f + .003f * st) + s * 1.3f);
            c.pos.z = l.mitte + (s ? 1.f : -1.f) * (3.4f + 3.4f * w);
        }
        if (c.an > 0 && --c.an == 0) melde(EA::SbPaff, c.pos, 4);
    }
}
// Wer auf welcher Seite ist. Steigt jemand ein oder aus, bleibt keine Seite leer: Notfalls macht dort der Oberwicht
// alles nach
void Welt::schlachtGruppe() {
    auto& l = schlacht;
    int zahl[2] = {};
    for (int i = 0; i < MAX_SPIELER; i++)
        if (!sp[i].aktiv)
            l.seite[i] = -1, l.mann[i] = l.schicht[i] = l.ladung[i] = 0;
        else if (l.seite[i] >= 0)
            l.seite[i] = schlachtSeite(sp[i].pos),  // Pimm springt vielleicht hinüber
                zahl[l.seite[i]]++;
    float hinten = 1e9f, vorn = -1e9f;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (l.seite[i] >= 0) hinten = std::min(hinten, sp[i].pos.x), vorn = std::max(vorn, sp[i].pos.x);
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || l.seite[i] >= 0) continue;
        const int s = zahl[1] <= zahl[0];  // der Erste geht nach Süden, vorn im Bild
        zahl[s]++, l.seite[i] = s;
        const float x = spiel.runde == 0 ? l.ab + l.nr * SB_RUNDE + 2.5f : hinten + .8f;
        const V2 nach{x - (zahl[s] - 1) * 1.6f, l.mitte + (s ? 4.6f : -4.6f)}, alt = p.pos;
        p.pos = nach, p.schub = p.gleit = {}, p.schutz = std::max(p.schutz, 60);
        melde(EA::Geholt, alt, float(i), El::Kein, p.pos);
    }
    // Niemand läuft so weit voraus, dass die anderen aus dem Bild fallen
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || spiel.runde == 0) continue;
        p.pos.x = std::clamp(p.pos.x, std::min(vorn - GRUPPE, stand[i].x), std::max(hinten + GRUPPE, stand[i].x));
        const bool weit = vorn - p.pos.x > GRUPPE - .5f && !p.laeuft && l.mann[i] <= 0;
        l.fern[i] = weit ? l.fern[i] + 1 : 0;
        if (l.fern[i] < 150) continue;
        l.fern[i] = 0;
        const V2 alt = p.pos;
        p.pos = {vorn - 4, l.mitte + (l.seite[i] ? 4.6f : -4.6f)}, p.schutz = 60;
        schlachtRand(p.pos, .45f);
        melde(EA::Geholt, alt, float(i), El::Kein, p.pos);
    }
}
void Welt::schlachtSpiegel() {
    auto& l = schlacht;
    int zahl[2] = {}, wem = -1;
    for (int i = MAX_SPIELER - 1; i >= 0; i--)
        if (l.seite[i] >= 0) {
            const auto& e = sp[i].vorher;
            // Wer zehn Sekunden nichts drückt, zählt nicht mit. Dann hilft der Oberwicht
            l.ruht[i] = laenge(e.weg) > .3f || e.angriff || l.mann[i] > 0 ? 0 : l.ruht[i] + 1;
            if (l.ruht[i] < 10 * TAKT) zahl[l.seite[i]]++, wem = i;
        }
    if ((zahl[0] && zahl[1]) || wem < 0) {
        l.spiegel = -1;
        return;
    }
    auto& p = sp[wem];
    const V2 soll = drueben(p.pos, l.mitte);
    if (l.spiegel < 0) l.ober = soll, l.spWarf = 0;
    l.spiegel = wem;
    const V2 d = soll - l.ober;
    l.ober = l.ober + d * (laenge(d) > 6 ? 1.f : .16f);
    schlachtRand(l.ober, .45f), imFeld(l.ober, .45f);
    l.oberBlick = {p.blick.x, -p.blick.z};
    if (l.spWarf > 0 && --l.spWarf == 0) schlachtWurf(4, l.spGross);
    // Ist sein Held ein Schneemann, lacht er kurz. Dann hilft er
    l.spHilft = l.mann[wem] > 0 ? l.spHilft + 1 : 0;
    if (l.spHilft == 170) {
        for (auto& w : l.wurf)
            if (!w.lebt) {
                w = Schneewurf{true, false, l.ober, p.pos, 0, 24, 4, SB::Freund, wem};
                break;
            }
        melde(EA::SbWurf, l.ober, 4);
    }
}
// Schlucht, Burgen und geschlossene Tore
void Welt::schlachtRand(V2& p, float r) const {
    const auto& l = schlacht;
    if (l.platz < 0 || p.x < l.ab - 6 || p.x > l.ab + float(teileVon(l.platz)) * SB_RUNDE + 6) return;
    const V2 o{std::clamp(p.x, l.ab + SB_TIEF, l.ab + float(teileVon(l.platz)) * SB_RUNDE - SB_TIEF), l.mitte};
    if (const V2 d = p - o; laenge(d) < SB_TIEF + r) p = o + (laenge(d) > .02f ? norm(d) : V2{0, 1}) * (SB_TIEF + r);
    if (spiel.art != SA::Schlacht) return;
    for (auto& b : l.burg)
        if (const V2 d = p - b.pos; b.wichte > 0 && laenge(d) < NAH_BURG + r)
            p = b.pos + (laenge(d) > .02f ? norm(d) : V2{-1, 0}) * (NAH_BURG + r);
    const int s = p.z > l.mitte;
    if (l.nr < teile() && !l.fertig) {
        if (!l.tor[l.nr][s])
            p.x = std::min(p.x, l.torX(l.nr) - .8f - r);
        else if (!l.tor[l.nr][1 - s])
            p.x = std::min(p.x, l.torX(l.nr) + 4);
    }
}
bool Welt::schlachtSpiel() {
    auto& l = schlacht;
    auto& s = spiel;
    schlachtGruppe();
    schlachtSpiegel();
    for (auto& t : l.tor)
        for (int& k : t) k = k ? std::min(k + 1, AUF) : 0;
    if (s.runde == 0) {
        if (s.t == 2) melde(EA::SbTeilt, feldMitte());
        if (s.t < 50) return true;
        s.runde = l.nr + 1;
        schlachtAbschnitt();
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
        return true;
    }
    for (auto& w : l.wurf)
        if (w.lebt) {
            w.t++;
            if (const V2 o = w.von + (w.nach - w.von) * (float(w.t) / w.dauer); w.wer >= 0 && w.art == SB::Nichts && w.t > 1)
                if (w.nr = schlachtStreift(o, schlachtSeite(w.von), w.wer, w.gross, w.art); w.nr >= 0) w.nach = o, w.dauer = w.t;
            if (w.t >= w.dauer) schlachtLandet(w);
        }
    if (l.fertig > 0) return ++l.fertig < FERTIG;
    schlachtScheiben();
    schlachtBurgen();
    if (l.tor[l.nr][0] && l.tor[l.nr][1]) {
        for (auto& b : l.burg)
            if (b.wichte > 0) melde(EA::Staub, b.pos, 1);  // den Übrigen wird es zu kalt
        l.burg.clear();
        for (auto& w : l.wurf) w.lebt = false;
        for (int i = 0; i < MAX_SPIELER; i++) {
            if (!sp[i].aktiv) continue;
            gutschrift(i, 10);
            if (l.mann[i] > 0) schlachtFrei(i, -1);
        }
        if (++l.nr == teile()) {
            l.nr--, l.fertig = 1;
            int rest = 0;
            for (auto& d : dinge)  // was noch schwebt, wartet am Ende der Schlucht: So muss niemand zurück
                if (d.art == DA::Flocke && !d.fertig)
                    d.pos = {l.torX(l.nr) + 3.5f + 1.7f * (rest / 4), l.mitte - 2.7f + 1.8f * (rest % 4)}, rest++;
            melde(EA::SbGeschafft, {l.torX(l.nr), l.mitte});
            return true;
        }
        haltepunkt = l.nr, s.runde = l.nr + 1, s.t = 0;
        schlachtAbschnitt();
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
        return true;
    }
    // Sind alle Schneemänner, hilft niemand mehr
    bool alle = true;
    for (int i = 0; i < MAX_SPIELER; i++) alle &= !sp[i].aktiv || l.mann[i] > 0;
    l.alle = alle ? l.alle + 1 : 0;
    if (l.alle == 45) {
        melde(EA::SbAlle, feldMitte());
        const int puffer[STUFEN] = {99, 1, 0, 0};
        if (++l.patzer > puffer[int(stufe)] + (hart() ? 0 : pech + (spielerzahl() < 2 ? int(stufe) : 0)))
            return l.alle = 0, neuerVersuch(), true;
        if (spielerzahl() > 1)
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) schlachtFrei(i, -1);
    }
    return true;
}
// Wahr: Der Computer hat etwas zu tun
bool Welt::schlachtComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& l = schlacht;
    if (spiel.art != SA::Schlacht || p.z == SZ::Blase || wellenPause > 0 || l.fertig) return false;
    e = Eingabe{};
    if (spiel.runde == 0) return true;
    if (l.mann[i] > 0) return e.angriff = takt % (koennen > .6f ? 12 : 26) < 4, true;
    const uint32_t h = uint32_t(takt / 40) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const bool wach = float((h >> 7) % 1000) / 1000 < .45f + .55f * koennen;
    for (auto& w : l.wurf) {  // weg vom Landeplatz
        if (!w.lebt || w.wer >= 0 || laenge(w.nach - p.pos) > SB_TRIFFT + .5f || w.t < 14 + 24 * (1 - koennen) || !wach)
            continue;
        const V2 d = p.pos - w.nach;
        const float hin = std::fabs(d.x) > .1f ? (d.x > 0 ? 1.f : -1.f) : i % 2 ? 1.f : -1.f;
        e.weg = norm(V2{hin, d.z * .4f});
        if (w.dauer - w.t < 12 && koennen > .6f) e.sprung = !p.vorher.sprung;
        return true;
    }
    const int s = l.seite[i];
    if (s < 0) return true;
    // Was lohnt sich? Freunde zuerst, dann was offen ist, dann das Nächste
    SB art = SB::Nichts;
    int nr = -1;
    float wert = -1e9f;
    auto da = [&](SB a, int k, float plus, float weit) {
        const V2 d = schlachtOrt(a, k) - p.pos;
        if (const float q = punkt(norm(d), p.blick) * .6f - laenge(d) * .09f + plus; laenge(d) < weit && q > wert) wert = q, nr = k, art = a;
    };
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != i && sp[k].aktiv && l.mann[k] > 0) da(SB::Freund, k, 2.2f, SB_WEIT);
    if (const auto& c = l.scheibe[size_t(1 - s)]; !l.tor[l.nr][1 - s] && !c.an && !c.zu) da(SB::Scheibe, 1 - s, c.offen ? .9f : -.5f, 18);
    for (size_t k = 0; k < l.burg.size(); k++)
        if (auto& b = l.burg[k]; b.seite != s && b.wichte > 0) da(SB::Burg, int(k), b.oben ? .5f : -.7f, 24);
    for (size_t k = 0; k < dinge.size(); k++)
        if (dinge[k].art == DA::Flocke && !dinge[k].fertig) da(SB::Flocke, int(k), .1f, SB_WEIT);
    // Erst die Wichte drüben, dann die Scheibe am Tor
    const float seite = s ? 1.f : -1.f;
    V2 stelle{l.torX(l.nr) - 4.2f - (i / 2) * 1.8f, l.mitte + seite * 3.6f};
    int burg = -1;
    for (size_t k = 0; k < l.burg.size(); k++)
        if (auto& b = l.burg[k];
            (b.seite != s || l.spiegel == i) && b.wichte > 0 && (burg < 0 || b.pos.x < l.burg[size_t(burg)].pos.x))
            burg = int(k);
    if (burg >= 0) stelle.x = std::min(stelle.x, l.burg[size_t(burg)].pos.x - .8f - (i / 2) * 1.6f);
    if (art != SB::Freund && std::fabs(p.pos.x - stelle.x) > 4 && (art != SB::Burg || !l.burg[size_t(nr)].oben))
        nr = -1;
    if (nr >= 0 && burg >= 0 && l.burg[size_t(burg)].seite != s && art == SB::Scheibe)
        art = SB::Burg, nr = burg;  // noch halten Wichte das Brett davor
    // Wirft er, wirft auch der Oberwicht. Lohnt es sich für den, zielt er spiegelverkehrt
    int sp4 = -1;
    SB fuer = SB::Nichts;
    if (l.spiegel == i && std::fabs(p.pos.x - stelle.x) < 6 && (nr < 0 || (h >> 11) % 2 || l.ladung[i])) {
        if (const auto& hier = l.scheibe[size_t(s)]; !l.tor[l.nr][s] && hier.offen && !hier.an) sp4 = s, fuer = SB::Scheibe;
        for (size_t k = 0; k < l.burg.size(); k++)
            if (auto& b = l.burg[k]; b.seite == s && b.wichte > 0 && b.oben && std::fabs(b.pos.x - p.pos.x) < 7) sp4 = int(k), fuer = SB::Burg;
    }
    if (sp4 >= 0) nr = sp4, art = fuer;
    if (nr < 0) {
        V2 d = stelle - p.pos;
        if (laenge(d) > .6f) e.weg = norm(d);
        for (auto& b : l.burg)  // um die Burg herum, an der Schlucht entlang
            if (b.wichte > 0 && laenge(b.pos - p.pos) < 2.6f && b.pos.x > p.pos.x - .5f) e.weg = norm(V2{.7f, -seite});
        return true;
    }
    if (!wach) return true;
    const V2 ort = schlachtOrt(art, nr), d = (sp4 >= 0 ? drueben(ort, l.mitte) : ort) - p.pos;
    if (laenge(d) > SB_WEIT - 2.5f)
        e.weg = norm(V2{d.x, 0});
    else
        e.weg = norm(d) * .3f;
    const bool offen = art == SB::Scheibe ? l.scheibe[size_t(nr)].offen
                       : art == SB::Burg  ? l.burg[size_t(nr)].oben
                                          : true;
    SB was;
    V2 wo;
    const int trifft = sp4 >= 0 ? schlachtBahn(l.ober, l.oberBlick, 4, false, was, wo) : schlachtBahn(p.pos, p.blick, i, false, was, wo);
    const bool passt = was == art && trifft == nr;
    if (l.ladung[i])  // zielt, bis es passt, und macht eine angefangene große Kugel fertig
        e.angriff = l.ladung[i] < 60 && (!passt || (koennen > .6f && !offen && l.ladung[i] <= SB_GROSS));
    else if (offen || koennen > .6f)
        e.angriff = l.ruhe[i] <= 0 && !p.vorher.angriff && float((h >> 3) % 100) / 100 < .5f + .5f * koennen;
    return true;
}
}  // namespace sim
