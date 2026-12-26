// Zweite Welt, Ende: das Burgtor mit dem Anklopfer, der Baumriese mit seinen Wanderwurzeln
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
// ---------- Burgtor ----------
void Welt::torHeil() {
    if (!amTor()) return;
    torVoll = int(
        std::lround((w.tor.halt[std::max(0, spielerzahl() - 1)] + w.tor.brett * gesammelt) * w.tor.stufe[int(stufe)] *
                    std::min(3.f, 1 + .5f * pech)));  // nach jedem Fehlversuch hält es mehr aus
    torHalt = torVoll;
    torPause = torKaputt = 0;
}
bool Welt::torGlanz() const {
    bool glanz = false;
    for (auto& p : sp) glanz |= p.aktiv && p.kraft == Kr::Stern;
    return glanz && amTor();
}
void Welt::torTakt() {
    if (torPause > 0) torPause--;
}
void Welt::torSchaden(int n) {
    if (torKaputt || (boss.art != BA::Keiner && boss.z == BZ::Befreit)) return;
    V2 t = plan.kampf[kampf].tor;
    if (torGlanz()) return melde(EA::TorTreffer, t, 0);  // Sternenglanz schützt auch das Tor
    torHalt = std::max(0, torHalt - n);
    melde(EA::TorTreffer, t, float(n));
    if (torHalt == 0) torKaputt = 1, melde(EA::TorBricht, t);
}
// Kobolde und Krieger wollen das Tor einschlagen. Wer getroffen wird, kämpft eine Weile mit den Helden.
bool Welt::torLaeufer(int i, float tempo, float weit) {
    auto& g = ge[i];
    if (g.art != Art::Kobold && g.art != Art::Krieger) return false;
    if (g.dieb != 3) {
        if (g.frist > 0) {
            g.frist--;
            return false;
        }
        if (weit < 2.4f && g.leben < g.maxLeben) return false;
        g.dieb = 3, g.frist = 0;
    }
    V2 z = plan.kampf[kampf].tor + V2{1.2f + .9f * (i % 2), (i % 5 - 2) * .9f}, d = z - g.pos;
    if (laenge(d) > .7f && g.pos.x > z.x + .1f) {
        g.blick = norm(g.blick + norm(d) * .3f);
        g.pos = g.pos + norm(d) * (tempo * 1.35f * DT);
        g.frist = 0;
        return true;
    }
    g.blick = norm(g.blick + V2{-1, 0} * .3f);
    if (++g.frist >= w.tor.takt) g.frist = 0, torSchaden(g.art == Art::Krieger ? 2 : 1);
    return true;
}

// ---------- 2-4 Der große Anklopfer ----------
// 0 Anlauf aufs Tor, 1 Stampfer, 2 Rundschwung: links, rechts, Atem holen, ganz herum. Ab der Hälfte mit Baumstamm:
// doppelt breit und zweimal hintereinander
bool Welt::anklopfer() {
    auto& b = boss;
    int nr = b.teil[0], schaden = bossWerte().schaden;
    auto& g = ge[nr];
    if (b.angriff == 1) {
        float r = g.dick + 3.f;
        if (b.t == 1) gefahr(GF::Kreis, g.pos, g.pos, r, 0, b.ansage, 1, schaden, nr);
        if (b.t == b.ansage) melde(EA::BossWirkt, g.pos, r);
        if (b.t < b.ansage + 10) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 2) {
        const float r = g.dick + 3.3f;
        const int wie[3] = {b.ansage, std::max(b.ansage * 7 / 10, 30), std::max(b.ansage * 5 / 4, 44)};
        const int je = wie[b.schritt];
        if (b.t == 1) {
            if (b.schritt == 0) {
                if (b.ziel >= 0) g.blick = norm(sp[b.ziel].pos - g.pos);
                b.von = g.blick;
            }
            const float dreh = b.schritt == 0 ? .75f : -.75f;  // die zwei Hälften überlappen vorn
            const V2 v = b.von;
            const V2 hin{v.x * std::cos(dreh) + v.z * std::sin(dreh), v.z * std::cos(dreh) - v.x * std::sin(dreh)};
            if (b.schritt < 2)
                gefahr(GF::Faecher, g.pos, hin, r, .36f, je, 1, schaden, nr), g.blick = hin;
            else
                gefahr(GF::Kreis, g.pos, g.pos, r, 0, je, 1, schaden, nr), g.blick = v;
        }
        if (b.t == je) melde(EA::BossWirkt, g.pos, r);
        if (b.t < je + (b.schritt == 1 ? 24 : 6)) return false;
        if (++b.schritt < (stufe == Stufe::Leicht ? 2 : 3)) {
            b.t = 0;
            return false;
        }
        b.schritt = -1;  // der Hammer steckt fest
        return true;
    }
    const V2 tor = plan.kampf[kampf].tor;
    const int lauf = b.schritt % 2;  // 0: geht zum Anlauf zurück, 1: scharrt und rennt
    if (!lauf) {
        if (b.t == 1)
            b.von = g.pos, b.nach = {std::max(g.pos.x, tor.x + 15), std::clamp(g.pos.z, tor.z - 4, tor.z + 4)};
        V2 d = b.nach - g.pos;
        if (laenge(d) > .1f) {
            g.pos = g.pos + norm(d) * std::min(laenge(d), 5.5f * DT);
            g.blick = norm(d);
            return false;
        }
        b.schritt++, b.t = 0, b.treffer = 0;
        b.von = g.pos, b.nach = tor + V2{1.3f + g.dick, 0};
        g.blick = norm(b.nach - b.von);
        b.dauer = int(laenge(b.nach - b.von) / ((b.phase ? 7.f : 6.2f) * DT));
        gefahr(GF::Bahn, b.von, b.nach, 1, (b.phase ? 1.6f : .8f) + g.dick, b.ansage, b.dauer, schaden, nr);
        if (b.schritt == 1 && (spielerzahl() > 3 || (stufe >= Stufe::Schwer && spielerzahl() > 1)) && gegnerzahl() < 6)
            for (float z : {-2.f, 2.f})
                if (int k = erzeuge(Art::Knochling, g.pos + V2{.5f, z}); k >= 0) ge[k].matt = true;
        return false;
    }
    if (b.treffer >= bremsen()) {  // gebremst: er kippt um wie ein Käfer
        for (auto& f : gf)
            if (f.von == nr) f.lebt = false;
        melde(EA::BossPrallt, g.pos, 1.5f);
        bossZustand(BZ::Wanken, w.br.luecke[int(stufe)] * 6 / 5);
        return true;
    }
    if (b.luft) {  // war im Heu und kommt wieder heraus
        const int raus = 150;
        const V2 davor = tor + V2{3.4f + g.dick, 0};
        g.pos = b.t < raus ? tor + V2{-5, 0}
                           : tor + V2{-1.5f, 0} + (davor - tor - V2{-1.5f, 0}) * std::min(1.f, (b.t - raus) / 40.f);
        g.blick = {1, 0};
        if (b.t == raus) melde(EA::AusHeu, tor);
        if (b.t < raus + 40) return false;
        b.offen = b.luft = false;
        bossTreffer(std::max(1, b.maxLeben * 7 / 100));
        if (b.z != BZ::Angriff) return true;  // das war die Hälfte
        b.wanken = 0, b.folge = -1;
        bossZustand(BZ::Wanken, w.br.wanken);
        b.lohn = true;
        return true;
    }
    if (b.t <= b.ansage) return false;
    float f = std::min(1.f, float(b.t - b.ansage) / b.dauer);
    g.pos = b.von + (b.nach - b.von) * f;
    if (f < 1) return false;
    if (b.offen) {  // das Tor ist auf: er rast ins Leere
        for (auto& q : gf)
            if (q.von == nr) q.lebt = false;
        b.luft = true, b.heu = true, b.t = 0;
        g.z = GZ::Entsteht;
        melde(EA::InsHeu, tor);
        return false;
    }
    melde(EA::BossWirkt, g.pos, 2.f);
    torSchaden(b.phase ? 6 : 5);
    if (b.phase && b.schritt < 3) {
        b.schritt++, b.t = 0;
        return false;
    }
    b.schritt = -1;  // reibt sich den Helm
    return true;
}

// ---------- Wanderwurzeln ----------
int Welt::wurzelLos(V2 pos, int jagt, int quelle) {
    int i = erzeuge(Art::Wurzel, pos);
    if (i >= 0) ge[i].jagt = jagt, ge[i].quelle = quelle;
    return i;
}
void Welt::wurzelnWeg() {
    for (auto& g : ge)
        if (g.lebt && g.art == Art::Wurzel) g.lebt = false;
}
// Der Hügel läuft einem Helden nach, bleibt stehen und bricht auf. Der Knoten sitzt an einem Uhrzeiger.
void Welt::wurzel(int i) {
    auto& g = ge[i];
    if (g.knoten >= 0) {
        auto& f = gf[g.knoten];
        if (!f.lebt || f.form != GF::Zeiger) {
            g.lebt = false;
            return;
        }
        float a = f.winkel(f.t), wo = f.loch > 6 ? f.loch - 2.6f : f.loch + 2.6f;
        g.pos = f.pos + V2{std::sin(a), std::cos(a)} * wo;
        g.z = f.t > 20 ? GZ::Pause : GZ::Entsteht;
        return;
    }
    if (g.eis > 0) {
        g.eis--, g.t--;
        return;
    }
    auto weiter = [&](GZ z, int dauer) { g.z = z, g.t = 0, g.dauer = std::max(1, dauer); };
    switch (g.z) {
        case GZ::Entsteht:
            if (g.t > 30) weiter(GZ::Laeuft, 1);
            break;
        case GZ::Laeuft: {
            if (g.jagt < 0 || !sp[g.jagt].aktiv || sp[g.jagt].z == SZ::Blase) {
                g.jagt = -1;
                for (int k = 0; k < MAX_SPIELER; k++)
                    if (sp[k].aktiv && sp[k].z != SZ::Blase &&
                        (g.jagt < 0 || laenge(sp[k].pos - g.pos) < laenge(sp[g.jagt].pos - g.pos)))
                        g.jagt = k;
                if (g.jagt < 0) break;
            }
            V2 d = sp[g.jagt].pos - g.pos;
            if (g.quelle >= 0 && laenge(d) > 15) {  // am Weg abgehängt. Beim Baumriesen reicht sie überall hin
                g.lebt = false;
                break;
            }
            g.blick = norm(g.blick + norm(d) * .09f);
            g.pos = g.pos + g.blick * (3.2f * w.stufe[int(stufe)].tempo * (g.frost > 0 ? .5f : 1.f) * DT);
            imFeld(g.pos, .5f);
            if (laenge(d) > .9f && g.t < 240) break;
            weiter(GZ::Ansage, std::max(36, ansagezeit(w.br.klein)));
            gefahr(GF::Kreis, g.pos, g.pos, 1.5f, 0, g.dauer, 1, 1, i);
            break;
        }
        case GZ::Ansage:
            if (g.t == g.dauer - 1) melde(EA::WurzelBricht, g.pos);
            if (g.t >= g.dauer) weiter(GZ::Pause, 60);
            break;
        case GZ::Betaeubt:
            if (g.t > g.dauer) weiter(GZ::Laeuft, 1);
            break;
        default:  // steckt fest und zieht sich zurück
            if (g.t > g.dauer) g.lebt = false;
    }
}
// Kreuzen sich zwei Wurzeln, verheddern sie sich. Wer sie geschickt lockt, bringt den Baumriesen ins Wanken
void Welt::wurzelnKnoten() {
    for (int i = 0; i < MAX_GEGNER; i++)
        for (int k = i + 1; k < MAX_GEGNER; k++) {
            auto &x = ge[i], &y = ge[k];
            if (!x.lebt || !y.lebt || x.art != Art::Wurzel || y.art != Art::Wurzel || x.knoten >= 0 || y.knoten >= 0 ||
                x.z != GZ::Laeuft || y.z != GZ::Laeuft || laenge(x.pos - y.pos) > 1.6f)
                continue;
            x.lebt = y.lebt = false;
            melde(EA::Knoten, (x.pos + y.pos) * .5f);
            return bossAufgabe(.5f);
        }
}
void Welt::losreissen(int i, int freund) {
    sp[i].fest = 0;
    if (freund >= 0) gutschrift(freund, 5);
    melde(EA::Los, sp[i].pos, float(i), El::Kein, {float(freund), 0});
}

// ---------- 2-5 Der alte Baumriese ----------
// 0 Wanderwurzeln, 1 Astklatsche, 2 Umarmung, 3 Waldkarussell. Er selbst rührt sich nicht vom Fleck
bool Welt::baumriese() {
    auto& b = boss;
    const int nr = b.teil[0], schaden = bossWerte().schaden, alle = spielerzahl();
    auto& g = ge[nr];
    if (b.angriff == 0) {
        if (b.t == 1)
            for (int k = 0; k < std::max(1, zugleich()); k++)
                wurzelLos(g.pos + V2{(k - (std::max(2, zugleich()) - 1) * .5f) * 3.4f, g.dick + 1.4f},
                          k ? bossZiel() : b.ziel, -1);
        if (b.t == 50 && zugleich() < 2)  // immer mindestens zwei, sonst lässt sich nichts verknoten
            wurzelLos(g.pos + V2{1.7f, g.dick + 1.4f}, bossZiel(), -1);
        wurzelnKnoten();
        if (b.t < 60) return false;
        bool noch = false;
        for (auto& x : ge) noch |= x.lebt && x.art == Art::Wurzel;
        return !noch || b.t > (stufe >= Stufe::Schwer ? 150 : 330);
    }
    if (b.angriff == 1) {  // der Arm zielt auf einen Helden, klatscht hin und bleibt liegen
        const int arme = alle > 2 ? 2 : 1;
        if (b.t == 1)
            for (int k = 0; k < arme; k++) {
                int z = k ? bossZiel() : b.ziel;
                V2 d = z >= 0 ? sp[z].pos - g.pos : V2{0, 6};
                if (d.z < .3f) d.z = .3f;
                float weit = std::max(laenge(d), g.dick + 2.6f);
                V2 hand = g.pos + norm(d) * weit;
                imFeld(hand, .8f);
                (k ? b.nach : b.von) = hand;
                V2 ende = hand + norm(d) * 1.2f;
                imFeld(ende, .2f);
                gefahr(GF::Bahn, g.pos + norm(d) * (g.dick * .5f), ende, 1, 1.25f, b.ansage, 1, schaden + 1, nr);
            }
        if (b.t == b.ansage)
            for (int k = 0; k < arme; k++) {
                V2 hand = k ? b.nach : b.von;
                b.teil[k + 1] = teil(hand, .3f);
                if (b.teil[k + 1] >= 0) ge[b.teil[k + 1]].z = GZ::Pause;
                melde(EA::BossWirkt, hand, 2.f);
            }
        if (b.t < b.ansage + 8) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 2) {
        if (b.t == 1)
            for (int k = 0; k < (alle > 2 ? 2 : 1); k++) {
                int z = k ? bossZiel() : b.ziel;
                if (z < 0 || (k && z == b.schritt)) break;
                b.schritt = z;
                if (auto* f = gefahr(GF::Kreis, sp[z].pos, sp[z].pos, 1.9f, 0, b.ansage, 1, 0, -1)) f->haelt = true;
            }
        if (b.t < b.ansage + 30) return false;
        b.schritt = 0;
        return true;
    }
    // Waldkarussell: von einer Seite zur anderen, zu mehreren kommt ein zweiter Zeiger hinterher
    const int zeiger = alle > 2 ? 2 : 1, takte[STUFEN] = {480, 400, 430, 390};
    const int runde = takte[int(stufe)], ab = runde * 45 / 100;
    if (b.t == 1) b.von = {b.zahl % 2 ? -1.5f : 1.5f, 0};
    for (int k = 0; k < zeiger; k++) {
        if (b.t != 1 + k * ab) continue;
        auto* f = gefahr(GF::Zeiger, g.pos, {b.von.x, -b.von.x}, 18, .5f, b.ansage, runde, schaden, nr);
        if (!f) continue;
        f->loch = zufall.f(5.2f, 8.4f);
        f->wechselt = stufe >= Stufe::Schwer && !k;
        if (int n = erzeuge(Art::Wurzel, g.pos + V2{0, 3}); n >= 0) ge[n].knoten = int(f - gf.data());
    }
    bool noch = b.t <= 1 + (zeiger - 1) * ab;
    for (auto& f : gf) noch |= f.lebt && f.form == GF::Zeiger;
    if (noch) return false;
    bossZustand(BZ::Wanken, w.br.luecke[int(stufe)]);  // außer Puste
    return true;
}
}  // namespace sim
