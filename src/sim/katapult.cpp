// Katapult mit Steinen zum Hintragen, Rammwagen und Turm auf Rädern in 2-4, dazu das Seil am Burgtor
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
constexpr float WURF_R = 1.5f;  // so weit wirkt ein Stein aus der Hand
constexpr int STEIN_FLUG = 46, WURF_FLUG = 24;
constexpr float KAT_ZIELT = 12;  // so schnell wandert der Zielkreis, m/s
constexpr int STEIN_WARTET = 300;               // im Kampf gibt der Haufen nur ab und zu einen her
bool Welt::katapultHier(const Ding& d) const {  // steht dieses Gerät auf dem laufenden Kampfplatz?
    return kampf >= 0 && plan.kampf[kampf].f.drin(d.pos) && !torKaputt;
}
// Wohin der Stein gerade fliegen würde. Der Stick schiebt den Kreis frei über den ganzen Platz, auch hinter das Katapult bis ans Tor
V2 Welt::katapultZiel(const Ding& d) const { return laenge(d.ziel) > 0 ? d.ziel : d.pos + V2{9, 0}; }
int Welt::rammwagen() const {
    int n = 0;
    for (auto& g : ge) n += g.lebt && g.art == Art::Wagen;
    return n;
}
void Welt::steinLos(V2 von, V2 nach, int dauer, float r, int wer) {
    for (auto& s : steine)
        if (s.t < 0) {
            s = Stein{0, dauer, wer, von, nach, r};
            return;
        }
}
// Wahr: Der Held ist am Katapult beschäftigt, sonst nichts
bool Welt::katapultHeld(int i, Eingabe& e, bool& neuA, bool& neuB, bool& neuS) {
    auto& p = sp[i];
    if (kampf < 0 || p.z == SZ::Blase || p.kraft == Kr::Riese) {
        p.stein = false, p.schuetze = -1;
        return false;
    }
    if (p.schuetze >= 0) {
        auto& d = dinge[p.schuetze];
        const bool weg =
            p.z != SZ::Frei || !katapultHier(d) || wellenPause > 0 || d.wer != i || laenge(d.pos - p.pos) > KAT_R + .9f;
        if (weg || (!e.sprung && !e.angriff)) {
            const bool schuss = !weg && d.spannt >= SPANN_KURZ;
            if (schuss) {
                const V2 z = katapultZiel(d);
                steinLos(d.pos, z, STEIN_FLUG, katapultR(d), i);
                if (d.hilfT > 0) gutschrift(d.hilft, 4);
                d.nr = 0, d.t = 0, d.hilfT = 0, d.hilft = -1;
                melde(EA::KatapultSchuss, d.pos, float(i), El::Kein, z);
            }
            else if (!weg && p.tippt) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_YLANG), 0});
            if (d.wer == i) d.wer = -1;
            d.spannt = 0;
            p.schuetze = -1;
            return !weg;
        }
        d.spannt++;
        const auto& f = plan.kampf[kampf].f;
        auto rein = [&](V2 z) { return V2{std::clamp(z.x, f.a.x + 1.5f, f.b.x - 1.5f), std::clamp(z.z, f.a.z + 1, f.b.z - 1)}; };
        V2 z = rein(katapultZiel(d) + e.weg * (KAT_ZIELT * DT));
        if (const V2 v = z - d.pos; laenge(v) < SPANN_NAH) {  // um das Katapult herum
            const V2 q{-v.z, v.x};
            z = rein(d.pos + norm(laenge(v) > .01f ? v + q * (punkt(q, e.weg) >= 0 ? .04f : -.04f) : V2{1, 0}) * SPANN_NAH);
        }
        d.ziel = z;
        p.blick = norm(katapultZiel(d) - d.pos);
        p.schub = {}, p.laeuft = p.rennt = false, p.ladung = 0;
        return true;
    }
    if (p.stein) {
        if (laesstLos(p)) {  // vor Schreck fallen gelassen
            p.stein = false;
            return false;
        }
        e.renn = e.spezial = e.abwehr = neuB = neuS = false;  // beide Hände voll
        if (neuA) {                                           // zur Not wirft man ihn eben
            if (spiel.art == SA::Bruecke && (brueckeWurf(i) || zielFuer(p.pos, p.blick, 6.f, .3f) < 0)) {
                if (p.stein) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_BACH), 0});
                neuA = e.angriff = false;  // ohne Ziel und ohne Frosch vor der Nase behält er ihn lieber
                return false;
            }
            if (spiel.art == SA::Krake) {  // vom ganzen Platz aus. Ein Freund in der Klemme geht vor
                int fest = -1;
                for (int k = 0; k < MAX_SPIELER; k++)
                    if (k != i && sp[k].aktiv && sp[k].fest > 0 && laenge(sp[k].pos - p.pos) < 2.6f) fest = k;
                if (fest >= 0)
                    losreissen(fest, i);
                else
                    krakeWurf(i);
                neuA = e.angriff = false;
                return false;
            }
            p.stein = false;
            const int z = zielFuer(p.pos, p.blick, 6.f, .3f);
            const V2 nach = z >= 0 ? ge[z].pos : p.pos + p.blick * 4.5f;
            steinLos(p.pos, nach, WURF_FLUG, WURF_R, i);
            melde(EA::SteinWurf, p.pos, float(i));
        }
        neuA = e.angriff = false;
        return false;
    }
    if (!e.sprung || p.z != SZ::Frei || wellenPause > 0) return false;
    for (auto& d : dinge) {  // da zielt schon jemand: mit anpacken, dann fliegt ein Riesenstein
        if (d.art != DA::Katapult || !d.nr || d.wer < 0 || d.wer == i || !katapultHier(d) || laenge(d.pos - p.pos) > KAT_R || (d.hilfT > 0 && d.hilft != i)) continue;
        if (d.hilfT <= 0) melde(EA::KatapultSpannt, d.pos, float(i), El::Kein, {1, 0});
        d.hilft = i, d.hilfT = 3;
        p.blick = norm(d.pos - p.pos), p.schub = {}, p.laeuft = p.rennt = false, p.ladung = 0;
        return true;
    }
    for (size_t k = 0; k < dinge.size(); k++) {  // geladen und frei: spannen. Wer Y nach dem Laden hält, zielt gleich
        auto& d = dinge[k];
        if (d.art != DA::Katapult || !d.nr || d.wer >= 0 || !katapultHier(d) || laenge(d.pos - p.pos) > KAT_R) continue;
        d.wer = i, d.spannt = 0, p.schuetze = int(k), p.tippt = p.yFrisch >= 29;
        melde(EA::KatapultSpannt, d.pos, float(i));
        return true;
    }
    return false;
}
// Y an einem Steinhaufen oder am leeren Katapult
bool Welt::steinTun(int i, int k) {
    auto& d = dinge[k];
    auto& p = sp[i];
    if (d.art == DA::Steine) {
        d.nr--, d.t = 0;
        p.stein = true;
        melde(EA::SteinDa, d.pos, float(i));
        return true;
    }
    if (d.art == DA::Katapult) {
        d.nr = 1;
        p.stein = false;
        gutschrift(i, 3);
        melde(EA::SteinLiegt, d.pos, float(i));
        return true;
    }
    return false;
}
void Welt::katapultTakt() {
    for (auto& d : dinge) {
        if (d.art != DA::Katapult && d.art != DA::Steine && d.art != DA::Seil) continue;
        d.t++;
        if (d.hilfT > 0) d.hilfT--;
        if (d.art == DA::Steine && katapultHier(d)) {       // beim Spiel liegen immer genug da
            const bool spielt = spiel.art >= SA::Katapult;  // Pfeffer und Brückensteine genauso
            const int voll = spielt ? 3 : 1;
            if (d.nr < voll && d.t > (spielt ? 20 : STEIN_WARTET)) d.nr++, d.t = 0;
        }
        if (d.art == DA::Katapult && d.wer >= 0 && (!sp[d.wer].aktiv || &dinge[std::max(0, sp[d.wer].schuetze)] != &d))
            d.wer = -1, d.spannt = 0;
        if (d.art == DA::Seil && d.prall > 0 && !(d.nr && boss.z == BZ::Angriff && boss.angriff == 0)) d.prall--;  // rennt er schon, hält das Stolperseil
    }
    for (auto& s : steine) {
        if (s.t < 0 || ++s.t < s.dauer) continue;
        s.t = -1;
        if (s.r <= STEIN_PLATZ) {  // für die Brücke
            brueckeStein(s);
            continue;
        }
        if (s.r < 0) {  // Pfeffer für den Kraken
            krakeHappen(s.wer, s.r > -1.5f);
            continue;
        }
        int voll = 0;
        const bool gross = s.r > 2, riesig = s.r > 3;
        for (int g = 0; g < MAX_GEGNER; g++) {
            auto& q = ge[g];
            if (!q.lebt || q.z == GZ::Entsteht || abstand(q, s.nach) > s.r) continue;
            if (q.art == Art::Wagen) {
                wagenStein(g, gross, s.wer), voll++;
                if (riesig && q.lebt && q.art == Art::Wagen) wagenBricht(g, s.wer);  // gleich zwei Stockwerke
            }
            else if (q.art == Art::Teil) {
                if (boss.luft || bossSchild() || boss.z == BZ::Auftritt || boss.z == BZ::Wandel || boss.z == BZ::Zieht ||
                    boss.z == BZ::Befreit)
                    continue;
                q.blitz = 12, voll++;
                bossTreffer(std::max(1, boss.maxLeben * (riesig ? 6 : gross ? 3 : 1) / 100));
                if (boss.z != BZ::Wandel && boss.z != BZ::Zieht) gross ? bossAufgabe(riesig ? .5f : .34f) : bossWanken(.1f);
            } else if (!steht(q.art) || q.art == Art::Ball)
                schadeGegner(g, riesig ? 14 : gross ? 9 : 5, q.pos - s.nach, 11, still(s.wer), Ha::Knall), voll++;
        }
        if (s.wer >= 0 && voll) gutschrift(s.wer, 4 * voll);
        // Steht da nichts mehr, weil gerade eben ein anderer getroffen hat, war es trotzdem kein Fehlwurf
        if (voll) steinTraf = s.nach, steinWann = takt;
        else if (takt >= steinWann && takt - steinWann < 60 && laenge(s.nach - steinTraf) < s.r + 1) voll = 1;
        melde(EA::SteinTrifft, s.nach, float(voll), El::Kein, {s.r, float(s.wer)});
    }
}

// ---------- Rammwagen und Turm ----------
int Welt::wagenLos(int stock, float z, float schnell) {
    const auto& f = plan.kampf[kampf].f;
    const int i = erzeuge(Art::Wagen, {f.b.x - 1, z});
    if (i < 0) return i;
    auto& g = ge[i];
    g.zahl = stock, g.frist = 0;
    g.von = {schnell, 0};
    g.dick = stock > 1 ? .5f : 0;
    g.maxLeben = g.leben =
        std::max(4, int(std::lround(16 * w.stufe[int(stufe)].leben * w.mehrLeben[std::max(0, spielerzahl() - 1)] *
                                    (stock > 1 ? 1.6f : 1.f))));
    g.blick = {-1, 0};
    melde(EA::Entsteht, g.pos);
    return i;
}
void Welt::wagenTakt(int i) {
    auto& g = ge[i];
    g.t++;
    for (int* z : {&g.blitz, &g.netz, &g.markiert})
        if (*z > 0) --*z;
    if (g.z == GZ::Betaeubt) {
        if (g.t > g.dauer) g.z = GZ::Laeuft, g.t = 0;
        return;
    }
    if (g.z != GZ::Laeuft && g.t < 40) return;
    g.z = GZ::Laeuft;
    if (!amTor()) return;
    const V2 tor = plan.kampf[kampf].tor + V2{2.f + g.dick, 0};
    // Erst in der eigenen Bahn, kurz vor dem Tor zur Mitte. Mehrere stellen sich nebeneinander
    const V2 hin =
        g.pos.x > tor.x + 5 ? V2{g.pos.x - 3, g.pos.z} : V2{tor.x, tor.z + std::clamp(g.pos.z - tor.z, -1.6f, 1.6f)};
    const V2 d = hin - g.pos;
    for (auto& o : ge)  // hinter dem Vordermann warten
        if (&o != &g && o.lebt && o.art == Art::Wagen && o.pos.x < g.pos.x - .3f &&
            laenge(o.pos - g.pos) < 2.3f + g.dick + o.dick && std::fabs(o.pos.z - g.pos.z) < 1.3f)
            return;
    if (laenge(d) > .15f) {
        g.blick = norm(g.blick + norm(d) * .08f);
        g.pos = g.pos + norm(d) * (g.von.x * DT);
        g.frist = 0;
        return;
    }
    g.blick = norm(g.blick + V2{-1, 0} * .1f);
    if (++g.frist < w.tor.takt * 5 / 4) return;
    g.frist = 0;
    melde(EA::WagenRammt, g.pos, float(g.zahl));
    torSchaden(g.dick > 0 ? 5 : 3);
}
void Welt::wagenStein(int i, bool gross, int wer) {
    auto& g = ge[i];
    if (gross) return wagenBricht(i, wer);
    g.leben -= g.maxLeben / 2 + 1;
    g.blitz = 10;
    if (g.leben <= 0) wagenBricht(i, wer);
}
// Ein Stockwerk weniger. Beim letzten zerfällt der Wagen. Die Kobolde purzeln heraus und nehmen Reißaus
void Welt::wagenBricht(int i, int wer) {
    auto& g = ge[i];
    g.zahl--, g.leben = g.maxLeben, g.blitz = 14;
    melde(EA::WagenBricht, g.pos, float(g.zahl), El::Kein, {float(wer), g.dick});
    if (wer >= 0) gutschrift(wer, 6);
    const V2 p = g.pos;
    const bool turm = g.dick > 0;
    if (g.zahl > 0)
        g.z = GZ::Betaeubt, g.t = 0, g.dauer = 100;
    else
        g.lebt = false;
    if (stufe == Stufe::Leicht && !turm) return;
    for (int k = 0; k < (turm ? 2 : 1); k++)
        if (gegnerzahl() < 3 + 2 * spielerzahl())
            if (int n = erzeuge(Art::Kobold, p + V2{.9f, (k ? 1.1f : -1.1f)}); n >= 0) {
                ge[n].matt = true, ge[n].dieb = 4;  // kein Tor mehr einrennen, nur noch weg hier
                ge[n].frist = 0;
            }
}
void Welt::wagenGetroffen(int i, int schaden, int held, Ha art) {
    auto& g = ge[i];
    if (g.z == GZ::Entsteht || (g.blitz > 0 && art != Ha::Neben)) return;
    g.leben -= schaden;
    if (art != Ha::Neben) g.blitz = 5;
    melde(EA::Treffer, g.pos, float(schaden));
    if (held >= 0 && art != Ha::Neben) sterneDazu(held, 2);
    if (g.leben <= 0) wagenBricht(i, held);
}
// Runde 1: einzelne Wagen. Runde 2: schneller und mit Begleitung. Runde 3: der Turm auf Rädern
bool Welt::katapultSpiel() {
    auto& s = spiel;  // wurf: so viele Wagen kommen noch, schlaege: Takte bis zum nächsten
    const int n = spielerzahl() - 1, da = rammwagen();
    if (s.runde == 0 || (s.wurf <= 0 && da == 0)) {
        if (s.runde == 3 && (gegnerzahl() > 0 || letzteRunde(3))) return gegnerzahl() > 0;
        if (s.runde > 0 && (s.t < 60 || gegnerzahl() > 1 + n)) return true;  // erst etwas aufräumen
        const int zahl[3][4] = {{4, 5, 6, 7}, {5, 6, 9, 11}, {3, 4, 6, 7}};
        haltepunkt = s.runde;
        s.wurf = std::max(2, zahl[s.runde][n] - (stufe == Stufe::Leicht));
        s.schlaege = 90, s.kette = 0;
        s.runde++, s.t = 0;
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
        return true;
    }
    if (da) s.t = 0;
    if (s.schlaege > 0) s.schlaege -= da || s.schlaege < 90 ? 1 : 3;  // ist keiner mehr da, kommt der nächste eher
    if (s.wurf <= 0 || s.schlaege > 0 || da >= 2 + (n + 1) / 2) return true;
    const int pause[3][4] = {{290, 230, 170, 140}, {240, 190, 130, 105}, {330, 260, 180, 150}};
    const float mal = w.stufe[int(stufe)].tempo;
    const bool turm = s.runde == 3 && s.kette == 0;
    const float eilig[4] = {.9f, 1.f, 1.1f, 1.18f};
    s.wen = turm ? 1 : (s.wen + 1 + int(zufall.n() % 2)) % 3;
    const float z = plan.kampf[kampf].tor.z + (s.wen - 1) * 5.2f;
    const int i = wagenLos(turm ? 3 : 1, z,
                           (turm           ? 1.05f
                            : s.runde == 2 ? 1.75f
                                           : 1.45f) *
                               (.55f + .45f * mal) * eilig[n]);
    if (i < 0) return true;
    s.schlaege = int(pause[s.runde - 1][n] / mal);
    s.wurf--, s.kette = 1;
    if ((s.runde == 2 || (stufe >= Stufe::Schwer && !turm)) && gegnerzahl() < 2 + 2 * n)
        if (int k = erzeuge(Art::Kobold, ge[i].pos + V2{0, 1.6f}); k >= 0) ge[k].matt = true;
    return true;
}

// ---------- Seil am Burgtor ----------
// Zieht jemand daran, während der Anklopfer Anlauf nimmt, schwingt das Tor auf und er rast ins Leere
// Dazu ein Stolperseil quer über seine Bahn: gespannt fällt er darüber
bool Welt::seilFrei(const Ding& d) const {
    if (d.nr) return d.prall <= 0 && aufgabe() == ZS::Falle;
    if (zielFest() && aufgabe() != ZS::Seil) return false;
    return d.prall <= 0 && boss.art == BA::Anklopfer && boss.z == BZ::Angriff && boss.angriff == 0 && !boss.offen && !boss.luft &&
           (zielFest() || (boss.schritt % 2 == 1 && boss.t > boss.ansage / 3));  // mit Ziel schon, während er zurückgeht
}
int Welt::fallensteller() const {
    if (aufgabe() == ZS::Falle)
        for (auto& d : dinge)
            if (d.art == DA::Seil && d.nr && d.prall > 0) return std::max(0, d.hilft);
    return -1;
}
}  // namespace sim
