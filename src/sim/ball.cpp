// Bälle: der Goldapfel, den man dem Schüttelbaum zurückschlägt, Apfel-Tennis und Schleimbillard
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
static bool rollt(BS s) { return s != BS::Apfel && s != BS::Riesig; }
int Welt::ballLegen(BS s, V2 pos) {
    int i = erzeuge(Art::Ball, pos);
    if (i < 0) return i;
    ge[i].sorte = s;
    if (rollt(s)) imFeld(ge[i].pos, BALL_R[int(s)]);
    return i;
}
int Welt::baelle(BS s) const {
    int n = 0;
    for (auto& g : ge) n += g.lebt && g.art == Art::Ball && g.sorte == s;
    return n;
}
// Wohin ein Schlag den Ball schickt. Liegt ein Ziel ungefähr in dieser Richtung, fliegt er genau dorthin
V2 Welt::ballRichtung(int i, V2 r) const {
    const auto& g = ge[i];
    const float genau[STUFEN] = {.7f, .86f, .93f, .97f};
    const float gold[STUFEN] = {-2, .2f, .6f, .86f};  // auf Leicht fliegt der Goldapfel immer zum Baum, egal, von wo man haut
    float best = g.sorte == BS::Gold ? gold[int(stufe)] : genau[int(stufe)] - (hart() ? 0 : std::min(.3f, spiel.dauer / 60.f * .003f));
    V2 weg = norm(r);
    auto ziel = [&](V2 p) {
        const V2 d = norm(p - g.pos);
        if (const float c = punkt(d, r); c > best) best = c, weg = d;
    };
    r = weg;
    if (g.sorte == BS::Gold)
        for (int k : boss.teil) {
            if (k >= 0 && ge[k].lebt) ziel(ge[k].pos);
        }
    else
        for (auto& d : dinge)
            if (d.art == DA::Brunnen && begehbar(d.pos)) ziel(d.pos);
    return weg;
}
void Welt::ballGetroffen(int i, V2 richtung, float stoss, int held, Ha art) {
    auto& g = ge[i];
    if (art == Ha::Neben || g.blitz > 0) return;
    if (!rollt(g.sorte)) return apfelZurueck(i, held);
    if (laenge(richtung) < .01f) richtung = held >= 0 ? g.pos - sp[held].pos : g.blick * -1.f;
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    g.schub = ballRichtung(i, richtung) * (std::min(17.f, 11.f + stoss * .6f) * (g.sorte == BS::Dick ? .5f : 1.f));
    g.blick = norm(g.schub);
    g.z = GZ::Pause, g.t = 0, g.blitz = 8, g.haltVon = held;
    g.eis = g.netz = g.brand = g.kaelte = 0;
    if (held >= 0) sterneDazu(held, 3);
    melde(EA::BallSchuss, g.pos, float(held), El::Kein, {float(int(g.sorte)), 0});
    if (g.sorte == BS::Dick && --g.leben <= 0) dickPlatzt(i);
}
void Welt::dickPlatzt(int i) {  // der dicke Schleim zerspringt in lauter kleine
    const V2 p = ge[i].pos;
    const int held = ge[i].haltVon, n = 2 + spielerzahl();
    ge[i].lebt = false;
    melde(EA::BallPlatzt, p, float(held));
    for (int k = 0; k < n; k++) {
        const float a = k * 6.283f / n + .4f;
        const V2 r{sinus(a), kosinus(a)};
        if (int b = ballLegen(BS::Schleim, p + r * .7f); b >= 0)
            ge[b].schub = r * 6.f, ge[b].haltVon = held, ge[b].blitz = 6;
    }
}
void Welt::einlochen(int i, int k) {
    auto& d = dinge[k];
    const int held = ge[i].haltVon;
    ge[i].lebt = false;
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    d.nr++, d.t = 0;
    spiel.kette = takt - spiel.letzter < 90 ? spiel.kette + 1 : 1;
    spiel.letzter = takt;
    gutschrift(held, 4 * spiel.kette);
    teamPunkte += anteil(Art::Schleim);
    melde(EA::Eingelocht, d.pos, float(held), El::Kein, {float(spiel.kette), 0});
}
void Welt::ballTakt(int i) {
    auto& g = ge[i];
    g.t++;
    if (g.blitz > 0) g.blitz--;
    if (!rollt(g.sorte)) return apfelTakt(i);
    const float r = BALL_R[int(g.sorte)];
    // Ist er in einem Brunnen? Der dicke passt nicht hinein und zerspringt am Rand
    auto brunnen = [&] {
        if (g.sorte == BS::Gold) return false;
        for (size_t k = 0; k < dinge.size(); k++) {
            if (dinge[k].art != DA::Brunnen) continue;
            const float d = laenge(dinge[k].pos - g.pos);
            if (g.sorte == BS::Dick && d < DING_R + r) return dickPlatzt(i), true;
            if (g.sorte == BS::Schleim &&
                d < (stufe == Stufe::Leicht || (spiel.dauer > 90 * TAKT && !hart()) ? 1.5f : 1.3f))
                return einlochen(i, int(k)), true;
        }
        return false;
    };
    const float spaet = stufe == Stufe::Leicht ? 75.f : 150.f;  // ab Mittel hilft es später und schwächer
    if (g.sorte == BS::Schleim && spiel.dauer > spaet * TAKT && !hart() && laenge(g.schub) > 1) {
        float nah = 1e9f;  // wer schon lange spielt, dem biegen die Kugeln zum nächsten Brunnen ab
        V2 hin;
        for (auto& d : dinge)
            if (d.art == DA::Brunnen && begehbar(d.pos) && laenge(d.pos - g.pos) < nah)
                nah = laenge(d.pos - g.pos), hin = norm(d.pos - g.pos);
        const float v = laenge(g.schub), zug = std::min(stufe == Stufe::Leicht ? .2f : .05f, (spiel.dauer / 60.f - spaet) * .003f);
        if (nah < 1e8f) g.schub = norm(norm(g.schub) + hin * zug) * v;
    }
    if (g.z == GZ::Ansage) {  // ein Schleim, den lange keiner angestupst hat, hüpft selbst los
        const int flug = 22;
        if (g.t > g.dauer - flug) g.pos = g.von + (g.nach - g.von) * std::min(1.f, float(g.t - g.dauer + flug) / flug);
        if (g.t < g.dauer) return;
        g.z = GZ::Pause, g.t = 0;
        brunnen();
        return;
    }
    float tempo = laenge(g.schub);
    if (tempo < .8f && kampf >= 0) {  // am Rand käme niemand dahinter: sie kullern langsam zurück
        V2 innen = g.pos;
        imFeld(innen, BALL_RAND);
        if (laenge(innen - g.pos) > .05f) g.pos = g.pos + norm(innen - g.pos) * (2.2f * DT);
    }
    if (tempo < .3f) {
        g.schub = {};
        if (g.sorte == BS::Gold) {
            if (g.t > 480) g.lebt = false, lege(g.pos);  // keiner wollte ihn: dann ist er eben ein Imbiss
            return;
        }
        const int wartet[STUFEN] = {420, 270, 200, 130};
        if (g.t < wartet[int(stufe)] + i * 29 % 80) return;
        int z = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (sp[k].aktiv && sp[k].z != SZ::Blase && (z < 0 || laenge(sp[k].pos - g.pos) < laenge(sp[z].pos - g.pos)))
                z = k;
        int huepft = 0;  // nie alle zugleich
        for (auto& o : ge) huepft += o.lebt && o.art == Art::Ball && o.z == GZ::Ansage;
        if (z < 0 || huepft > spielerzahl() / 2) return;
        const V2 d = sp[z].pos - g.pos;
        g.blick = norm(d);
        g.von = g.pos, g.nach = g.pos + norm(d) * std::min(g.sorte == BS::Dick ? 2.4f : 3.4f, laenge(d));
        imFeld(g.nach, r);
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(44, ansagezeit(w.br.klein * 5 / 4));
        if (auto* f = gefahr(GF::Kreis, g.nach, g.nach, r + .6f, 0, g.dauer, 1, 1, i)) f->nass = true;
        return;
    }
    g.t = 0;
    g.pos = g.pos + g.schub * DT;
    g.schub = g.schub * (g.sorte == BS::Dick ? .97f : .981f);
    if (brunnen()) return;
    bool prallt = false;
    V2 q = g.pos;
    imFeld(q, r);
    if (std::fabs(q.x - g.pos.x) > 1e-4f) g.schub.x *= -.85f, prallt = true;
    if (std::fabs(q.z - g.pos.z) > 1e-4f) g.schub.z *= -.85f, prallt = true;
    g.pos = q;
    auto ab = [&](V2 m, float weit, float federt) {  // an etwas Rundem abprallen
        const V2 d = g.pos - m;
        const float l = laenge(d);
        if (l >= weit) return false;
        const V2 n = l > 1e-3f ? norm(d) : V2{0, 1};
        g.pos = m + n * weit;
        const float v = punkt(g.schub, n);
        if (v < 0) g.schub = g.schub - n * (v * (1 + federt));
        return v < -.5f;
    };
    for (auto& d : dinge) {
        if (d.art == DA::Bande && ab(d.pos, DING_R * .8f + r, 1.15f)) {
            prallt = true, d.t = 0;
            if (laenge(g.schub) > 17) g.schub = norm(g.schub) * 17.f;
        }
        if (d.art == DA::Baum && ab(d.pos, .6f + r, .7f)) prallt = true;
    }
    if (prallt && tempo > 2) melde(EA::BallPrallt, g.pos, tempo);
    tempo = laenge(g.schub);
    for (int k = 0; k < MAX_GEGNER && g.lebt; k++) {
        auto& o = ge[k];
        if (k == i || !o.lebt || o.z == GZ::Entsteht || o.flach || fliegt(o) || (steht(o.art) && o.art != Art::Ball))
            continue;
        if (o.art == Art::Ball) {  // Kugel an Kugel: der Stoß geht weiter
            if (!rollt(o.sorte) || o.z == GZ::Ansage) continue;
            const float weit = r + BALL_R[int(o.sorte)];
            const V2 d = o.pos - g.pos;
            const float l = laenge(d);
            if (l >= weit) continue;
            const V2 n = l > 1e-3f ? norm(d) : V2{1, 0};
            g.pos = g.pos - n * ((weit - l) * .5f), o.pos = o.pos + n * ((weit - l) * .5f);
            const float v = punkt(g.schub - o.schub, n);
            if (v <= 0) continue;
            const bool schwerer = o.sorte == BS::Dick && g.sorte != BS::Dick;
            o.schub = o.schub + n * (v * (schwerer ? .4f : .95f)),
            g.schub = g.schub - n * (v * (schwerer ? 1.3f : .9f));
            if (g.haltVon >= 0) o.haltVon = g.haltVon;
            if (v > 1.5f) melde(EA::BallKlackt, (g.pos + o.pos) * .5f, v);
            continue;
        }
        if (tempo < 3 || abstand(o, g.pos) > r + .55f || o.blitz > 0) continue;
        if (o.art != Art::Teil) {
            schadeGegner(k, 3, g.schub, 9, still(g.haltVon), Ha::Knall);
            if (ge[k].lebt) betaeube(k, 70);
            continue;
        }
        if (boss.luft || boss.z == BZ::Auftritt || boss.z == BZ::Wandel || boss.z == BZ::Zieht ||
            boss.z == BZ::Befreit || (zielFest() && aufgabe() != ZS::Apfel)) {
            ab(o.pos, r + .55f + o.dick, .6f);
            continue;
        }
        if (g.sorte == BS::Gold) goldTrifft(i, k);
    }
}
// Volltreffer mit dem Goldapfel
void Welt::goldTrifft(int i, int k) {
    const int held = ge[i].haltVon;
    ge[i].lebt = false;
    ge[k].blitz = 14;
    melde(EA::GoldTrifft, ge[i].pos, float(held));
    gutschrift(held, 10);
    panzerAb(ZS::Apfel, ge[k].pos, held);
}
// Eine Aufgabe ist geschafft: der Balken füllt sich. Kippt er dadurch um, tun Treffer solange mehr weh
void Welt::bossAufgabe(float um) {
    if (!bossKampf()) return;
    boss.lohn = true;
    bossWanken(um);
    if (boss.z != BZ::Wanken) boss.lohn = false;
}

// ---------- Eigene Spiele auf einem Kampfplatz ----------
bool Welt::spieltMit(const Ding& d) const {  // gehört dieser Baum oder Brunnen zum laufenden Spiel?
    if (kampf < 0) return false;
    const auto& f = plan.kampf[kampf].f;
    return d.pos.x > f.a.x && d.pos.x < f.b.x && d.pos.z > f.a.z - 5 && d.pos.z < f.b.z;
}
void Welt::spielStarten(SA a) {
    spiel = Spiel{};
    spiel.art = a;
    spiel.runde = haltepunkt;  // nach einem Neustart geht es in derselben Runde weiter
    for (int i = 0; i < MAX_SPIELER; i++)  // wer noch unsichtbar unterwegs ist, kommt jetzt an: Das Spiel stellt gleich alle selbst auf
        if (const size_t n = size_t(i); sp[i].aktiv && hopser.fliegt[n] && hopser.weg[n]) sp[i].pos = hopser.nach[n], hopser.fliegt[n] = 0, sp[i].schutz = WEG_BLINKT;
    warteschlange.clear();
    const int n = std::max(0, spielerzahl() - 1);
    const int staub[3][4] = {{4, 5, 7, 8}, {5, 8, 10, 12}, {6, 7, 9, 10}};
    int nr = 0;
    if (a == SA::Talfahrt) return fahrtStarten();
    if (a == SA::Ritt) return rittStarten();
    if (a == SA::Krake) return krakeStarten();
    if (a == SA::Busch) return buschStarten();
    if (a == SA::Bruecke) return brueckeStarten();
    if (a == SA::Schlitten) return schlStarten();
    if (a == SA::Licht) return lichtStarten();
    if (a == SA::Rollen) return rollStarten();
    if (a == SA::Schlacht) return schlachtStarten();
    if (a == SA::Glocken) return glockenStarten();
    if (a == SA::Fussball) return fussStarten();
    if (a == SA::Wuermchen) return wuStarten();
    if (a == SA::Scheibe) return dsStarten();
    if (a == SA::Geschwader) return gwStarten();
    if (a == SA::Loecher) return loStarten();
    if (a == SA::Mauer) return mbStarten();
    if (a == SA::Kugel) return skStarten();
    if (a == SA::Kristalle) return krStarten();
    if (a == SA::Orgel) return ogStarten();
    if (a == SA::Hof) return hofStarten();
    if (a == SA::Suppe) return suStarten();
    if (a == SA::Teller) return teStarten();
    if (a == SA::Ponyjagd) return pjStarten();
    if (a == SA::Garten) return gaStarten();
    if (a == SA::Planken) return plStarten();
    if (a == SA::Floss) return flStarten();
    if (a == SA::Strandgut) return sgStarten();
    if (a == SA::Tauchen) return taStarten();
    if (a == SA::Spiegel) return spStarten();
    if (a == SA::Feuer) return lfStarten();
    if (a == SA::Schiff) return sfStarten();
    if (a == SA::Sandburg) return wlStarten();
    if (a == SA::Flucht) return fuStarten();
    if (a == SA::Loren) return lrStarten();
    if (a == SA::Teppich) return tpStarten();
    if (a == SA::Huetchen) return huStarten();
    if (a == SA::Kegeln) return keStarten();
    if (a == SA::Sphinx) return sxStarten();
    if (a == SA::Froschmaul) return fmStarten();
    if (a == SA::Laterne) return nbStarten();
    if (a == SA::Sumo) return bsStarten();
    if (a == SA::Zaehne) return zpStarten();
    if (a == SA::Buddeln) return buStarten();
    if (a == SA::Gluehkinder) return gkStarten();
    if (a == SA::Pst) return psStarten();
    if (a == SA::Dorfnot) return dnStarten();
    if (a == SA::Zugabe) return chorStarten();
    if (a == SA::Eimer) return eiStarten();
    if (a == SA::Frost) return frStarten();
    if (a == SA::Feuerwerk) return fwStarten();
    if (a == SA::Zugleich) return zgStarten();
    if (a == SA::Drachenflug) return dfStarten();
    if (a == SA::Jux) return juStarten();
    if (a == SA::Armbrust) return abStarten();
    if (a == SA::Katapult) {  // in jedem liegt schon ein Stein
        for (auto& d : dinge)
            if (d.art == DA::Katapult)
                d.nr = 1;
            else if (d.art == DA::Steine)
                d.nr = 3;
        return;
    }
    for (auto& d : dinge) {
        if (!spieltMit(d)) continue;
        if (d.art == DA::Brunnen) d.nr = 0, d.t = 999;
        if (d.art != DA::Wurfbaum) continue;
        d.fertig = nr < haltepunkt, d.t = d.fertig ? 200 : 0;
        d.nr = staub[std::min(nr++, 2)][n];
    }
}
void Welt::spielEnde() {
    spiel = Spiel{};
    for (auto& g : ge) {
        if (!g.lebt || (g.art != Art::Ball && g.art != Art::Wagen && steht(g.art)) || g.z == GZ::Schlaeft) continue;
        if (g.art != Art::Ball) melde(EA::Staub, g.pos, 1);
        g.lebt = false;
    }
}
// Wer R hält, treibt an (quer die linke Taste). Sitzen alle im selben Gefährt, zählt jeder Mensch gleich viel
void Welt::eilen() {
    auto& s = spiel;
    const bool gibt = s.art == SA::Talfahrt || s.art == SA::Loren || s.art == SA::Teppich || s.art == SA::Ponyjagd || s.art == SA::Busch;
    int da = 0, drueckt = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = sp[size_t(i)];
        if (!gibt || !p.aktiv || p.computer) continue;
        const bool ja = p.vorher.renn || p.vorher.sprung;
        if (ja && !(s.eilt >> i & 1)) melde(EA::Eile, p.pos, float(i));
        else if (ja && s.dauer % 40 == i * 10 && (s.art == SA::Loren || s.art == SA::Teppich)) melde(EA::Eile, p.pos, float(i), El::Kein, {1, 0});  // der Wind pfeift weiter
        s.eilt = uint8_t(ja ? s.eilt | 1 << i : s.eilt & ~(1 << i));
        da++, drueckt += ja;
    }
    s.eile += ((da ? float(drueckt) / float(da) : 0) - s.eile) * .06f;
}
bool Welt::spielAblauf() {
    auto& s = spiel;
    if (s.art == SA::Keins) return false;
    s.t++, s.dauer++;
    const int n = spielerzahl();
    // Ab Schwer mischen sich ein paar Knochlinge ein
    if ((s.art < SA::Katapult || s.art == SA::Krake) && stufe >= Stufe::Schwer && s.runde && s.runde < 3 &&
        takt % 90 == 0 && gegnerzahl() < (hart() && n > 1 ? 1 + n : (n + 1) / 2)) {
        const float a = zufall.f(0, 6.283f);
        const V2 h = feldHalb();
        if (int g = erzeuge(Art::Knochling, feldMitte() + V2{kosinus(a) * h.x * .85f, sinus(a) * h.z * .8f});
            g >= 0)
            ge[g].matt = true;
    }
    eilen();
    if (s.art == SA::Tennis      ? tennis()
        : s.art == SA::Billard   ? billard()
        : s.art == SA::Katapult  ? katapultSpiel()
        : s.art == SA::Talfahrt  ? talfahrt()
        : s.art == SA::Krake     ? krakeSpiel()
        : s.art == SA::Busch     ? buschSpiel()
        : s.art == SA::Bruecke   ? brueckeSpiel()
        : s.art == SA::Schlitten ? schlSpiel()
        : s.art == SA::Licht     ? lichtSpiel()
        : s.art == SA::Rollen    ? rollSpiel()
        : s.art == SA::Schlacht  ? schlachtSpiel()
        : s.art == SA::Glocken   ? glockenSpiel()
        : s.art == SA::Fussball  ? fussSpiel()
        : s.art == SA::Wuermchen ? wuSpiel()
        : s.art == SA::Scheibe   ? dsSpiel()
        : s.art == SA::Geschwader ? gwSpiel()
        : s.art == SA::Loecher   ? loSpiel()
        : s.art == SA::Mauer     ? mbSpiel()
        : s.art == SA::Kugel     ? skSpiel()
        : s.art == SA::Kristalle ? krSpiel()
        : s.art == SA::Orgel     ? ogSpiel()
        : s.art == SA::Hof       ? hofSpiel()
        : s.art == SA::Suppe     ? suSpiel()
        : s.art == SA::Teller    ? teSpiel()
        : s.art == SA::Ponyjagd     ? pjSpiel()
        : s.art == SA::Garten    ? gaSpiel()
        : s.art == SA::Planken   ? plSpiel()
        : s.art == SA::Floss     ? flSpiel()
        : s.art == SA::Strandgut ? sgSpiel()
        : s.art == SA::Tauchen   ? taSpiel()
        : s.art == SA::Spiegel   ? spSpiel()
        : s.art == SA::Feuer     ? lfSpiel()
        : s.art == SA::Schiff    ? sfSpiel()
        : s.art == SA::Sandburg  ? wlSpiel()
        : s.art == SA::Flucht    ? fuSpiel()
        : s.art == SA::Loren     ? lrSpiel()
        : s.art == SA::Teppich   ? tpSpiel()
        : s.art == SA::Huetchen  ? huSpiel()
        : s.art == SA::Kegeln    ? keSpiel()
        : s.art == SA::Sphinx    ? sxSpiel()
        : s.art == SA::Froschmaul ? fmSpiel()
        : s.art == SA::Laterne   ? nbSpiel()
        : s.art == SA::Sumo      ? bsSpiel()
        : s.art == SA::Zaehne    ? zpSpiel()
        : s.art == SA::Buddeln   ? buSpiel()
        : s.art == SA::Gluehkinder ? gkSpiel()
        : s.art == SA::Pst       ? psSpiel()
        : s.art == SA::Dorfnot   ? dnSpiel()
        : s.art == SA::Zugabe    ? chorSpiel()
        : s.art == SA::Eimer     ? eiSpiel()
        : s.art == SA::Frost     ? frSpiel()
        : s.art == SA::Feuerwerk ? fwSpiel()
        : s.art == SA::Zugleich  ? zgSpiel()
        : s.art == SA::Drachenflug ? dfSpiel()
        : s.art == SA::Jux       ? juSpiel()
        : s.art == SA::Armbrust  ? abSpiel()
                                 : rittSpiel())
        if (!wertungUhr()) return true;
    if (frist()) {  // Zeit um: Es bleibt nichts Halbes übrig, was den Platz noch offen hält
        warteschlange.clear();
        for (auto& d : dinge)
            if (d.art == DA::Laterne && d.platz == kampf) d.fertig = true;
    }
    spielEnde();
    return true;  // erst im nächsten Takt endet der Platz, vorher ist ein Aufstieg dran
}
// Drei Runden: ein paar Kugeln, viele Kugeln, dann ein dicker, der in lauter kleine zerspringt
bool Welt::billard() {
    auto& s = spiel;
    if (baelle(BS::Schleim) + baelle(BS::Dick) > 0) {
        s.t = 0;
        return true;
    }
    if (s.t < (s.runde ? 80 : 20)) return true;
    if (s.runde == 3 && !frist()) return false;
    if (s.runde == 3) s.runde = 1;  // auf Zeit: viele Kugeln und der Dicke im Wechsel
    const int n = spielerzahl() - 1, zahl[2][4] = {{2, 3, 4, 4}, {4, 5, 6, 7}};
    const int wie = s.runde < 2 ? zahl[s.runde][n] : n > 1 ? 2 : 1;
    const float dreh = zufall.f(0, 6.283f);
    for (int k = 0; k < wie; k++) {
        const float a = dreh + k * 6.283f / wie, weit = wie < 2 ? 0.f : 2.2f + (k % 2) * 1.3f;
        const int b = ballLegen(s.runde < 2 ? BS::Schleim : BS::Dick,
                                feldMitte() + V2{sinus(a) * weit * 1.5f, kosinus(a) * weit});
        if (b < 0) continue;
        if (s.runde == 2) ge[b].leben = ge[b].maxLeben = 3;
        melde(EA::Entsteht, ge[b].pos);
        for (auto& p : sp)  // niemand steckt darin fest
            if (p.aktiv && laenge(p.pos - ge[b].pos) < 1.4f) p.schub = p.schub + norm(p.pos - ge[b].pos) * 7.f;
    }
    haltepunkt = s.runde++, s.t = 0;
    melde(EA::SpielRunde, feldMitte(), float(s.runde));
    return true;
}
// Erst wirft ein Baum einzeln, dann der zweite schnell hintereinander, zuletzt der große mit dem Riesenapfel
bool Welt::tennis() {
    auto& s = spiel;
    const int n = spielerzahl();
    int nr = 0, k = -1;
    for (size_t i = 0; i < dinge.size(); i++)
        if (dinge[i].art == DA::Wurfbaum && spieltMit(dinge[i])) {
            dinge[i].t++;
            if (nr++ == s.runde) k = int(i);
        }
    if (k < 0 && frist()) {  // auf Zeit: Der zweite und der dritte Baum verstauben wieder
        if (s.t > 110) haltepunkt = 1, spielStarten(SA::Tennis);
        return true;
    }
    if (k < 0) return s.t < 110;  // alle blühen
    if (s.t < 100) return true;
    if (s.t == 100) melde(EA::SpielRunde, dinge[k].pos, float(s.runde + 1));
    auto& d = dinge[k];
    int da = 0;
    for (auto& g : ge) da += g.lebt && g.art == Art::Ball && !rollt(g.sorte);
    const int zugleich[2][4] = {{1, 1, 2, 2}, {2, 2, 3, 4}}, pause[3] = {55, 26, 60};
    const int hoechstens = s.runde > 1 ? 1 : std::max(1, zugleich[s.runde][n - 1] - (stufe == Stufe::Leicht && n < 3));
    if (da < hoechstens && da < d.nr && d.t > pause[s.runde]) {
        s.schlaege = s.schlaege * 2 / 3;  // nach einem Fehler geht es wieder etwas ruhiger los
        if (int b = ballLegen(s.runde > 1 ? BS::Riesig : BS::Apfel, d.pos); b >= 0) ge[b].quelle = k, apfelWurf(b);
    }
    return true;
}
void Welt::apfelWurf(int i) {
    auto& g = ge[i];
    auto& d = dinge[g.quelle];
    for (int k = 1; k <= MAX_SPIELER; k++) {  // reihum, damit jeder drankommt
        const int z = (spiel.wen + k + MAX_SPIELER) % MAX_SPIELER;
        if (!sp[z].aktiv || sp[z].z == SZ::Blase) continue;
        spiel.wen = z;
        break;
    }
    if (spiel.wen < 0) {
        g.lebt = false;
        return;
    }
    d.t = 0;
    const bool riesig = g.sorte == BS::Riesig;
    g.von = g.pos = d.pos + V2{0, .6f};
    g.nach = sp[spiel.wen].pos + V2{zufall.f(-.5f, .5f), zufall.f(-.4f, .4f)};
    if (stufe != Stufe::Leicht && !riesig && spiel.wurf % 2) {  // jeder zweite landet daneben: hinlaufen
        const V2 m = feldMitte();
        float seite = g.nach.x < m.x ? 1.f : -1.f;
        for (int k = 0; k < MAX_SPIELER; k++)  // nicht dem Freund vor die Füße
            if (k != spiel.wen && sp[k].aktiv && laenge(sp[k].pos - g.nach - V2{seite * 2.6f, 0}) < 2) seite = -seite;
        g.nach.x += seite * zufall.f(2.2f, 2.8f);
    }
    imFeld(g.nach, .8f);
    g.blick = norm(g.nach - g.von);
    g.z = GZ::Ansage, g.t = 0, g.haltVon = -1, g.zahl = ++spiel.wurf;
    float mal = 1;
    if (riesig)
        for (int k = 0; k < spiel.schlaege; k++) mal *= .92f;
    g.dauer = std::max(46, int(ansagezeit(riesig ? 105 : 96) * mal));
    if (auto* f = gefahr(GF::Kreis, g.nach, g.nach, riesig ? 1.9f : 1.2f, 0, g.dauer, 1, 1, i))
        f->apfel = f->ball = true;
    melde(EA::ApfelWurf, g.pos, riesig ? 1.f : 0.f);
}
void Welt::apfelTakt(int i) {
    auto& g = ge[i];
    const V2 d = g.nach - g.von;
    const float weit = laenge(d);
    if (g.z == GZ::Ansage) {  // kurz vor dem Ziel hängt er einen Augenblick in der Luft
        const int H = apfelHaengt(), vor = g.dauer - H;
        const float bis = std::max(0.f, weit - 1.7f);
        g.pos =
            g.von + norm(d) * (g.t < vor ? bis * g.t / vor : bis + (weit - bis) * std::min(1.f, float(g.t - vor) / H));
        if (g.t > g.dauer + 1) g.lebt = false;
        return;
    }
    g.pos = g.von + d * std::min(1.f, float(g.t) / g.dauer);
    if (g.t < g.dauer) return;
    auto& b = dinge[g.quelle];
    b.nr--, b.t = 0;
    teamPunkte += anteil(Art::Knochling);
    melde(EA::BaumTreffer, b.pos, float(b.nr));
    if (b.nr > 0) {
        if (g.sorte == BS::Riesig)
            spiel.schlaege++, apfelWurf(i);  // er wirft ihn gleich wieder zurück, jedes Mal etwas schneller
        else
            g.lebt = false;
        return;
    }
    b.fertig = true;
    for (int k = 0; k < MAX_GEGNER; k++)
        if (ge[k].lebt && ge[k].art == Art::Ball) ge[k].lebt = false;
    for (auto& f : gf)
        if (f.ball) f.lebt = false;
    melde(EA::BaumFrei, b.pos);
    for (float x : {-1.2f, 1.2f}) {
        V2 p{b.pos.x + x, plan.kampf[kampf].f.a.z + 1.2f};
        lege(p);
    }
    haltepunkt = ++spiel.runde, spiel.t = 0, spiel.schlaege = 0;
}
// Ab Mittel zählt der Augenblick: Knapp zu früh gedrückt schlägt er von selbst zur rechten Zeit, viel zu früh verzieht er den
// Schlag und muss sich erst wieder sammeln. Wer nur hämmert, sammelt sich nie
constexpr int APFEL_VOR = 8, APFEL_MERKT = 18, VERZOGEN = 44;
void Welt::tennisHeld(int i, Eingabe& e, bool& neuA, bool& losA) {
    auto& ruhe = spiel.verzogen[size_t(i)];
    const uint8_t bit = uint8_t(1 << i);
    if (ruhe > 0) ruhe--;
    int rest = 9999;
    for (auto& g : ge)
        if (g.lebt && g.art == Art::Ball && g.z == GZ::Ansage && laenge(g.nach - sp[size_t(i)].pos) < 2.6f) rest = std::min(rest, g.dauer - g.t);
    if (stufe == Stufe::Leicht || rest == 9999 || sp[size_t(i)].z == SZ::Blase) return void(spiel.gemerkt &= uint8_t(~bit));
    const int jetzt = apfelHaengt() + APFEL_VOR;
    if (neuA && (ruhe > 0 || rest > jetzt + APFEL_MERKT)) {
        neuA = ruhe <= 0;  // der erste Schlag geht sichtbar ins Leere
        ruhe = VERZOGEN;
        melde(EA::WinkNein, sp[size_t(i)].pos, float(i), El::Kein, {float(WK_FRUEH), 0});
    } else if (neuA && rest > jetzt)
        spiel.gemerkt |= bit, neuA = false;
    if ((spiel.gemerkt & bit) && rest <= jetzt) spiel.gemerkt &= uint8_t(~bit), neuA = true;
    if (ruhe > 0 || (spiel.gemerkt & bit)) losA = e.angriff = false;
}
void Welt::apfelZurueck(int i, int held) {
    auto& g = ge[i];
    if (g.z != GZ::Ansage || g.t < 10) return;
    if (stufe != Stufe::Leicht && g.dauer - g.t > apfelHaengt() + APFEL_VOR) return;  // noch zu hoch
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    g.von = g.pos, g.nach = dinge[g.quelle].pos + V2{0, .4f};
    g.z = GZ::Laeuft, g.t = 0, g.blitz = 8, g.haltVon = held;
    g.dauer = std::max(12, int(laenge(g.nach - g.von) / 15 * TAKT));
    if (held >= 0) sterneDazu(held, 6);
    gutschrift(held, 4);
    melde(EA::BallSchuss, g.pos, float(held), El::Kein, {float(int(g.sorte)), float(spiel.schlaege)});
}
// Brunnen und Federpilze stehen fest im Weg. Wer dagegenläuft, gleitet daran vorbei
void Welt::dingeFest(V2& p, float r, V2 will, float y) const {
    moorRand(p, r);
    for (size_t k = 0; k < plan.kampf.size(); k++) {
        if (plan.kampf[k].spiel == SA::Kugel && kampf < 0 && kampfZahl <= int(k)) {  // die große Kugel wartet
            const auto& f = plan.kampf[k].f;
            const V2 d = p - V2{f.a.x + SK_AB, f.mitte().z};
            const float breit = (3.2f + .35f * spielerzahl()) * .72f + r;
            if (const float l = laenge(d); l < breit) p = p + (l > .01f ? norm(d) : V2{-1, 0}) * (breit - l);
        }
        if (plan.kampf[k].spiel == SA::Orgel) {  // das Gehäuse, in der Mitte ein Tor
            const auto& f = plan.kampf[k].f;
            const float quer = std::fabs(p.z - f.mitte().z), dx = p.x - (f.a.x + 33.5f);
            if (quer < 1.75f - r || std::fabs(dx) >= 1 + r) continue;
            if (quer < 1.75f)
                p.z = f.mitte().z + (p.z < f.mitte().z ? -1 : 1) * (1.75f - r);
            else {
                p.x = f.a.x + 33.5f + (dx < 0 ? -1 : 1) * (1 + r);
                if (kampf < 0 && will.x * dx < 0) p.z += p.z < f.mitte().z ? .06f : -.06f;  // wer dagegenläuft, rutscht zum Tor
            }
        }
        if (plan.kampf[k].spiel == SA::Hof && hof.da) {  // Torte und Türme
            auto rund = [&](V2 o, float breit) {
                const V2 d = p - o;
                if (const float l = laenge(d); l < breit + r) p = p + (l > .01f ? norm(d) : V2{-1, 0}) * (breit + r - l);
            };
            rund(hofTorteOrt(plan.kampf[k].f), 1.2f);
            for (int n = 0; n < HOF_PLAETZE; n++)
                if (hof.turm[size_t(n)].stufe) rund(hofPlatzOrt(plan.kampf[k].f, n), .75f);
        }
        if (plan.kampf[k].spiel == SA::Kristalle)  // die vier stehen auf Sockeln
            for (int n = 0; n < 4; n++) {
                const V2 d = p - krOrtAuf(plan.kampf[k].f, n);
                if (const float l = laenge(d), breit = .85f + r; l < breit) p = p + (l > .01f ? norm(d) : V2{-1, 0}) * (breit - l);
            }
        if (plan.kampf[k].spiel == SA::Glocken) {  // die große Glocke, davor das Eis
            const auto& f = plan.kampf[k].f;
            const bool eis = kampfZahl <= int(k) || kampf == int(k);
            const float breit = (eis ? 4.7f : 3.f) + r, quer = p.x - f.mitte().x,
                        unten = f.a.z + GS_GLOCKE + (eis ? 2.6f : .8f) + r;
            if (std::fabs(quer) >= breit || p.z >= unten) continue;
            if (unten - p.z < breit - std::fabs(quer))
                p.z = unten;
            else
                p.x = f.mitte().x + (quer < 0 ? -breit : breit);
        }
    }
    for (auto& d : dinge) {
        if (d.art != DA::Brunnen && d.art != DA::Bande && d.art != DA::Katapult && d.art != DA::Steine &&
            d.art != DA::Schneehaufen && d.art != DA::Eisfels && d.art != DA::Feuerschale && d.art != DA::Podest)
            continue;
        if (d.art == DA::Podest && y >= PODEST_H[d.nr] - .12f) continue;  // darüber oder darauf
        const V2 q = p - d.pos;
        const float l = laenge(q), weit = (d.art == DA::Bande || d.art == DA::Steine ? DING_R * .8f
                                           : d.art == DA::Feuerschale                ? .7f
                                           : d.art == DA::Podest                     ? PODEST_R - .05f
                                                                                     : DING_R) +
                                          r;
        if (l >= weit) continue;
        const V2 n = l > 1e-3f ? norm(q) : V2{0, 1}, quer{n.z, -n.x};
        const bool drin = l < weit - .4f;  // mitten im Podest gelandet oder an einem Felsen aus der Blase befreit
        p = d.pos + n * (y > 0 || drin ? std::min(weit, l + .14f) : weit);  // dann sanft hinaus
        if (d.art == DA::Podest && y >= 0) continue;  // wer hinaufspringen will, soll nicht zur Seite rutschen
        if (laenge(will) > .1f && punkt(will, n) < -.5f)
            p = p + quer * ((punkt(will, quer) >= 0 ? 1.f : -1.f) * 2.4f * DT);
    }
}
}  // namespace sim
