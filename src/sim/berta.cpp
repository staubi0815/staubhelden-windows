// 9-3: Bohrmaschine Berta, gefahren von Bohrmeister Brummel, der seine Brille verlegt hat. Bauplan in docs/LEVEL-9-3.md
// Berta fährt dem Klang nach. Einer haut an eine Glocke vor der Felswand (A), dann bohrt sie sich dort fest, und alle hauen hinten auf den Kessel
// Klingelt niemand, fährt sie dem nach, den Brummel gerade hört. Eine angebohrte Glocke ist eine Weile verbogen
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
namespace {
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
constexpr int BT_ZIELT[STUFEN] = {56, 46, 38, 33}, BT_FEST[STUFEN] = {52, 44, 38, 34}, BT_STECKT[STUFEN] = {330, 280, 240, 210}, BT_VERBOGEN[STUFEN] = {600, 780, 900, 1000};
constexpr float BT_BLECH[STUFEN] = {.45f, .36f, .3f, .26f}, BT_TEMPO[STUFEN] = {10.f, 12.5f, 14.f, 15.5f}, BT_DICK = 1.55f, BT_BREIT = 1.35f, BT_NAH = 3.1f, BT_LOCH = 2.1f, BT_LAEUTEN = 2.3f, BT_RUND = 3.7f;
constexpr int BT_GEDULD = 40 * TAKT, BT_KLANG = 420, BT_GRAEBT = 66;
}  // namespace

V2 Welt::btGlocke(int k) const {
    const V2 m = feldMitte(), h = feldHalb();
    return k == 0 ? m + V2{-h.x * .48f, 1.3f - h.z} : k == 1 ? m + V2{h.x * .48f, 1.3f - h.z} : k == 2 ? m + V2{1.3f - h.x, h.z * .3f} : m + V2{h.x - 1.3f, h.z * .3f};
}
V2 Welt::btWand(int k) const { return k < 2 ? V2{0, -1} : k == 2 ? V2{-1, 0} : V2{1, 0}; }  // dorthin liegt der Fels
bool Welt::btSteckt() const { return boss.art == BA::Berta && berta.steckt >= 0; }
int Welt::btGlockeNah(int i) const {
    if (boss.art != BA::Berta || !bossKampf() || btSteckt() || boss.z == BZ::Befreit || berta.klang >= 0 || berta.zielK >= 0) return -1;
    for (int k = 0; k < BT_GLOCKEN; k++)
        if (!berta.glocke[size_t(k)].verbogen && laenge(btGlocke(k) - sp[size_t(i)].pos) < BT_LAEUTEN) return k;
    return -1;
}
void Welt::btStarten() {
    for (int k = 0; k < BT_GLOCKEN; k++)  // die Glocken vom letzten Versuch
        for (auto& o : ge)
            if (o.lebt && o.art == Art::Haufen && laenge(o.pos - btGlocke(k)) < .3f) o.lebt = false;
    berta = {};
    auto& g = ge[size_t(boss.teil[0])];
    g.pos = feldMitte() + V2{0, -1}, g.blick = {0, 1}, g.dick = BT_DICK;
    for (auto& q : berta.glocke) q.wer = -1;
}
bool Welt::btGlockeTreffer(int i, int held) {  // ein Hieb auf den Haufen i. Wahr: Es war eine Glocke
    if (boss.art != BA::Berta) return false;
    for (int k = 0; k < BT_GLOCKEN; k++)
        if (berta.glocke[size_t(k)].wer == i) return btKlingt(k, held), true;
    return false;
}
void Welt::btKlingt(int k, int held) {
    auto& z = berta;
    auto& q = z.glocke[size_t(k)];
    if (q.ton > 0 || k == z.steckt) return;  // steckt sie hier, war der Hieb für sie
    q.ton = 26;
    const V2 o = btGlocke(k);
    if (q.verbogen > 0) return melde(EA::BtDumpf, o, float(held), El::Kein, {float(k), 0});
    if (btSteckt() || boss.z == BZ::Befreit) return melde(EA::BtKlingt, o, float(held), El::Kein, {float(k), 0});
    z.klang = k, z.klangT = BT_KLANG, z.ruft = held;
    melde(EA::BtKlingt, o, float(held), El::Kein, {float(k), 1});
}
void Welt::btTakt() {  // läuft immer mit
    auto& b = boss;
    auto& z = berta;
    auto& g = ge[size_t(b.teil[0])];
    for (int k = 0; k < BT_GLOCKEN; k++) {
        auto& q = z.glocke[size_t(k)];
        const V2 o = btGlocke(k);
        if (q.ton) q.ton--;
        if (q.verbogen > 0 && !--q.verbogen) melde(EA::BtGanz, o, float(k));
        if (b.z == BZ::Befreit) {
            if (q.wer >= 0) ge[size_t(q.wer)].lebt = false, q.wer = -1;
            continue;
        }
        if (q.wer < 0 || !ge[size_t(q.wer)].lebt || ge[size_t(q.wer)].art != Art::Haufen || laenge(ge[size_t(q.wer)].pos - o) > .3f)
            if (q.wer = erzeuge(Art::Haufen, o); q.wer >= 0) ge[size_t(q.wer)].pos = o, ge[size_t(q.wer)].dick = .1f, ge[size_t(q.wer)].z = GZ::Laeuft;
    }
    const bool wartet = b.z == BZ::Wandel || b.z == BZ::Auftritt;  // läutet es solange, merkt sie es sich und fährt danach los
    if (!wartet && z.klangT > 0 && !--z.klangT) z.klang = z.ruft = -1;
    if (b.z != BZ::Angriff) z.faehrt = false, z.zielK = -1;
    if (b.z == BZ::Befreit) return void(z.steckt = -1);
    if (z.steckt >= 0) {
        if (b.z == BZ::Wanken) {
            z.geduld = 0;
            if (b.t == b.dauer - 40) melde(EA::BtRuckelt, g.pos);
            return;
        }
        const int k = std::exchange(z.steckt, -1);  // ruckelt sich wieder heraus
        z.klang = -1, z.klangT = 0;
        g.pos = g.pos - btWand(k) * 1.4f;
        imFeld(g.pos, .5f + BT_DICK);
        melde(EA::BtFrei, g.pos, float(k));
        return;
    }
    if (b.z != BZ::Angriff) z.tief = std::max(0.f, z.tief - .06f);
    if (b.z == BZ::Laeuft || b.z == BZ::Angriff || b.z == BZ::Luecke) z.geduld++;
    if (z.geduld > BT_GEDULD && z.klang < 0 && b.z == BZ::Laeuft) {  // ein Glühwürmchen klingelt
        int best = -1;
        for (int k = 0; k < BT_GLOCKEN; k++)
            if (!z.glocke[size_t(k)].verbogen && (best < 0 || laenge(btGlocke(k) - g.pos) > laenge(btGlocke(best) - g.pos))) best = k;
        if (best >= 0) z.geduld = BT_GEDULD / 2, melde(EA::BtHilft, btGlocke(best)), btKlingt(best, -1);
    }
}
void Welt::btTreffer(float& f) {  // vorn und an den Seiten ist sie aus Blech
    if (boss.art == BA::Berta) f *= btSteckt() ? 1.15f : BT_BLECH[int(stufe)];
}
void Welt::btBohrtFest(int k) {
    auto& z = berta;
    auto& g = ge[size_t(boss.teil[0])];
    z.steckt = k, z.male++, z.klang = z.zielK = -1, z.klangT = 0, z.tief = 0;
    z.glocke[size_t(k)].verbogen = BT_STECKT[int(stufe)] + BT_VERBOGEN[int(stufe)] * (boss.phase ? 3 : 2) / 3;
    g.pos = btGlocke(k) - btWand(k) * 1.5f, g.blick = btWand(k);
    for (int i = 0; i < MAX_SPIELER; i++)  // niemand bleibt unter ihr, sie schubst alle beiseite
        if (auto& p = sp[size_t(i)]; da(p) && laenge(p.pos - g.pos) < BT_DICK + .5f) p.schub = (btWand(k) * -.8f + V2{btWand(k).z, btWand(k).x} * (float(i) - 1.5f) * .6f) * 11.f;
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    boss.wanken = 0, boss.folge = -1;
    bossZustand(BZ::Wanken, BT_STECKT[int(stufe)]);
    boss.lohn = true;
    if (z.ruft >= 0) gutschrift(z.ruft, 12);
    z.ruft = -1;
    teamPunkte++;
    melde(EA::BtSteckt, btGlocke(k), float(k), El::Kein, {float(z.male), 0});
}
void Welt::btFaehrt(int schaden) {  // eine Bohrfahrt weit, am Ende steckt sie oder prallt ab
    auto& z = berta;
    auto& g = ge[size_t(boss.teil[0])];
    const V2 d = g.blick, vor = g.pos + d * (BT_TEMPO[int(stufe)] * DT), quer{d.z, -d.x};
    V2 innen = vor;
    imFeld(innen, .5f + BT_DICK * .8f);
    // Die Glocken hängen dicht an der Wand. Fährt sie zu einer, rutscht sie das letzte Stück daran entlang
    const bool entlang = z.zielK >= 0 && !z.glocke[size_t(z.zielK)].verbogen && laenge(btGlocke(z.zielK) - innen) >= BT_NAH && punkt(btGlocke(z.zielK) - innen, d) > 0;
    if (laenge(innen - vor) > .01f && !entlang) {
        g.pos = innen, z.faehrt = false;
        for (int k = 0; k < BT_GLOCKEN; k++)
            if (!z.glocke[size_t(k)].verbogen && laenge(btGlocke(k) - g.pos) < BT_NAH && (k == z.zielK || punkt(d, btWand(k)) > .25f)) return btBohrtFest(k);
        z.brummt = 1, z.zielK = -1;
        return melde(EA::BtRums, g.pos + d * BT_DICK);
    }
    g.pos = innen;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        const V2 l = p.pos - g.pos;
        if (!da(p) || (z.traf >> i & 1) || p.y > 1.5f || p.graebt || punkt(l, d) < -.4f || punkt(l, d) > BT_DICK + 1 || std::fabs(punkt(l, quer)) > BT_BREIT + .2f) continue;
        z.traf |= 1 << i;
        const int vorher = p.leben;
        schadeSpieler(i, schaden + 1, g.pos, boss.teil[0]);
        if (p.leben < vorher && p.z != SZ::Blase) p.schub = quer * (punkt(l, quer) >= 0 ? 11.f : -11.f);
        if (p.leben < vorher) melde(EA::BtTrifft, p.pos, float(i), El::Kein, {i == z.ruft ? 1.f : 0.f, 0});
    }
    for (int k = 0; k < MAX_GEGNER; k++) {
        auto& o = ge[size_t(k)];
        if (!o.lebt || steht(o.art) || int(o.art) >= ARTEN || o.z == GZ::Entsteht || dahin(o) || laenge(o.pos - g.pos - d * .8f) > BT_BREIT + .5f) continue;
        if (o.art == Art::Maulwurf && karreVorn(o)) karreKippt(k);
        schadeGegner(k, 9, quer * (punkt(o.pos - g.pos, quer) >= 0 ? 1.f : -1.f), 6, -1, Ha::Neben);
    }
}
// 0 Bohrfahrt, 1 Steinschlag, 2 Kreisel, 3 Schichtglocke, 4 Tunnel
bool Welt::btAngriff() {
    auto& b = boss;
    auto& z = berta;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe), klein = std::max(ansagezeit(w.br.klein), 36), n = spielerzahl();
    auto& g = ge[size_t(nr)];
    const V2 m = feldMitte(), h = feldHalb();
    const auto held = [&](int i) { return i >= 0 && da(sp[size_t(i)]) ? sp[size_t(i)].pos : m; };
    if (b.angriff == 0) {  // schritt: Takt in dieser Fahrt. Sie dreht sich zum Klang, hält still, und dann los
        if (b.t == 1) z.fahrten = 0, z.schritt = 0, z.zielK = -1, z.brummt = 0;
        z.schritt++;
        const int zielt = BT_ZIELT[st], los = zielt + std::max(BT_FEST[st], b.ansage * 2 / 3);
        if (z.brummt) {  // „Autsch!" kurz benommen
            if (++z.brummt < 46) return false;
            z.brummt = 0;
            if (z.klang < 0 && ++z.fahrten >= 1 + (b.phase && st > 0)) return b.schritt = -1, true;
            z.schritt = 1, z.zielK = -1, bossZiel();
        }
        if (z.schritt == 1) z.faehrt = false, z.traf = 0, melde(EA::BtHorcht, g.pos);
        if (z.schritt < zielt) {
            if (z.klang >= 0 && z.zielK != z.klang) z.zielK = z.klang, z.schritt = std::min(z.schritt, zielt / 2), melde(EA::BtHoert, g.pos, float(z.klang));
            const V2 hin = z.zielK >= 0 ? btGlocke(z.zielK) : held(b.ziel), d = norm(hin - g.pos);
            g.blick = norm(g.blick + d * (z.schritt > zielt - 12 ? .5f : .14f));
            return false;
        }
        if (z.schritt == zielt) {
            const V2 hin = z.zielK >= 0 ? btGlocke(z.zielK) : held(b.ziel);
            if (laenge(hin - g.pos) > .2f) g.blick = norm(hin - g.pos);
            z.klang = -1, z.klangT = 0;
            V2 ende = g.pos;
            for (int k = 0; k < 60; k++) {
                V2 q = ende + g.blick * .5f, innen = q;
                imFeld(innen, .5f + BT_DICK * .8f);
                if (z.zielK >= 0 ? laenge(btGlocke(z.zielK) - innen) < BT_NAH - .5f : laenge(innen - q) > .01f) break;
                ende = innen;
            }
            if (auto* f = gefahr(GF::Bahn, g.pos, ende + g.blick * (BT_DICK + .3f), 0, BT_BREIT, los - zielt, int(laenge(ende - g.pos) / BT_TEMPO[st] * TAKT) + 4, 0, nr)) f->zeigt = true;
            melde(EA::BtZielt, g.pos, z.zielK >= 0 ? 1.f : 0.f);
        }
        if (z.schritt < los) return false;
        if (z.schritt == los) z.faehrt = true, melde(EA::BtLos, g.pos);
        if (z.faehrt) btFaehrt(schaden);
        return false;
    }
    if (b.angriff == 1) {  // der Bohrer rattert an der Decke, Brocken fallen
        const int male = 2 + (b.phase > 0) + (st > 1), je = klein + 26, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) return true;
        if (t == 1) {
            melde(EA::BtRattert, g.pos, float(mal));
            const auto wirf = [&](V2 q, int spaeter) {
                imFeld(q, .8f);
                if (auto* f = gefahr(GF::Kreis, q, q, 1.25f, 0, klein + 8 + spaeter, 1, schaden, -1)) f->brocken = true;
            };
            for (int i = 0; i < MAX_SPIELER; i++)
                if (da(sp[size_t(i)])) wirf(sp[size_t(i)].pos, 0);
            for (int k = 0; k < 2 + st + n / 2; k++) {
                const V2 q = m + V2{zufall.f(-1, 1) * (h.x - 1), zufall.f(-1, 1) * (h.z - 1)};  // einzeln: Die Reihenfolge in einem Aufruf legt C++ nicht fest
                wirf(q, int(zufall.n() % 16));
            }
        }
        return false;
    }
    if (b.angriff == 2) {  // dreht sich auf der Stelle: weg da
        const int erst = std::max(b.ansage, 48), male = 1 + (b.phase && st > 1), je = erst + 34, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) return true;
        if (t == 1) gefahr(GF::Kreis, g.pos, g.pos, BT_RUND, 0, erst, 1, schaden, nr), melde(EA::BtDreht, g.pos, 0);
        if (t == erst) melde(EA::BtDreht, g.pos, 1);
        if (t > erst - 14) g.blick = norm(V2{sinus(float(b.t) * .45f), kosinus(float(b.t) * .45f)});
        return false;
    }
    if (b.angriff == 3) {  // Schichtglocke: zwei Karrenmaulwürfe kommen zur Arbeit
        if (b.t == 1) melde(EA::BtSchicht, g.pos);
        if (b.t == 50) {
            int da2 = 0;
            for (auto& o : ge) da2 += o.lebt && o.art == Art::Maulwurf;
            for (int k = 0; k < 2 && da2 + k < 2 + (n > 2); k++)
                if (const int e = erzeuge(Art::Maulwurf, m + V2{(k ? 1.f : -1.f) * (h.x - 1.5f), h.z - 1.5f}); e >= 0) ge[size_t(e)].matt = true, ge[size_t(e)].blick = {k ? -1.f : 1.f, 0};
        }
        return b.t > 90;
    }
    if (b.angriff == 4) {  // unten durch: Ein Hügel wandert zum Klang, dann bricht sie heraus
        const int male = 2 + (st > 1), hoch = std::max(klein, 42), je = BT_GRAEBT + hoch + 40, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) return b.luft = false, z.tief = 0, b.schritt = -1, true;
        if (t == 1 && mal) bossZiel();
        if (t == 1) melde(EA::BtTaucht, g.pos);
        if (t <= BT_GRAEBT) {
            z.tief = std::min(1.f, z.tief + .05f);
            b.luft = z.tief > .5f, g.z = b.luft ? GZ::Entsteht : GZ::Pause;
            const V2 hin = z.klang >= 0 ? btGlocke(z.klang) - btWand(z.klang) * 1.6f : held(b.ziel), d = hin - g.pos;
            if (t > 14 && laenge(d) > .2f) g.pos = g.pos + norm(d) * std::min(laenge(d), (z.klang >= 0 ? 11.f : 5.2f) * DT), g.blick = norm(d);
            imFeld(g.pos, .5f + BT_DICK * .8f);
            if (t == BT_GRAEBT && z.klang >= 0 && laenge(hin - g.pos) > .3f) return b.t--, false;  // erst ganz bis zur Glocke
            if (t == BT_GRAEBT) {
                z.zielK = z.klang, z.klang = -1, z.klangT = 0;
                gefahr(GF::Kreis, g.pos, g.pos, BT_LOCH, 0, hoch, 1, schaden, nr);
                melde(EA::BtBebt, g.pos);
            }
            return false;
        }
        if (t == BT_GRAEBT + hoch) {
            b.luft = false, g.z = GZ::Pause;
            melde(EA::BtHoch, g.pos);
            if (z.zielK >= 0 && !z.glocke[size_t(z.zielK)].verbogen && laenge(btGlocke(z.zielK) - g.pos) < BT_NAH) return btBohrtFest(z.zielK), false;
            z.zielK = -1;
        }
        if (t > BT_GRAEBT + hoch) z.tief = std::max(0.f, z.tief - .09f);
        return false;
    }
    return true;
}
// Einer klingelt und läuft weg, die anderen kümmern sich um Berta. Steht ein Mensch an einer Glocke, darf der
bool Welt::btComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& z = berta;
    if (boss.art != BA::Berta || !bossKampf() || !da(p) || p.z != SZ::Frei || wellenPause > 0 || boss.z == BZ::Befreit || boss.z == BZ::Wandel || boss.z == BZ::Auftritt || einerInBlase()) return false;
    const auto& g = ge[size_t(boss.teil[0])];
    if (btSteckt()) {  // von hinten an den Kessel
        const V2 d = btWand(z.steckt);
        const bool fern = p.held == Held::Magier || p.held == Held::Schuetze;
        const V2 l = p.pos - g.pos;
        if (punkt(l, d) < 0) return false;
        const V2 quer{d.z, -d.x};
        return e = Eingabe{}, e.weg = norm(quer * ((punkt(l, quer) >= 0 ? 1.f : -1.f) * (BT_DICK + 1)) - d * (fern ? 4.f : 1.8f) - l), true;
    }
    for (auto& f : gf)
        if (f.lebt && f.drin(p.pos, .3f)) return false;
    if (z.klang >= 0 || z.zielK >= 0) {  // sie kommt: nicht vor der Glocke stehen bleiben
        const V2 o = btGlocke(z.klang >= 0 ? z.klang : z.zielK), l = p.pos - g.pos, d = norm(o - g.pos), quer{d.z, -d.x};
        const float s = punkt(l, d), q = punkt(l, quer);
        if (s < 0 || std::fabs(q) > 2.4f) return false;
        V2 hin = quer * (q >= 0 ? 1.f : -1.f);
        if (!begehbar(p.pos + hin * 1.6f, .5f)) hin = hin * -1.f;
        return e = Eingabe{}, e.weg = hin, true;
    }
    if (boss.z == BZ::Angriff && boss.angriff == 0 && z.schritt >= BT_ZIELT[int(stufe)]) return false;
    int wer = -1, best = -1;
    float nah = 1e9f;
    for (int s = 0; s < MAX_SPIELER; s++) {
        const auto& o = sp[size_t(s)];
        if (!da(o)) continue;
        for (int q = 0; q < BT_GLOCKEN; q++) {
            if (z.glocke[size_t(q)].verbogen) continue;
            const float l = laenge(btGlocke(q) - o.pos);
            if (!o.computer && l < 3) return false;
            if (o.computer && laenge(btGlocke(q) - g.pos) > 4.5f && l < nah) nah = l, wer = s, best = q;
        }
    }
    const int wurf = int((uint32_t(takt / 100) * 73856093u ^ uint32_t(i + 1) * 83492791u) >> 9) % 100;
    if (wer != i || wurf >= int(35 + 60 * k)) return false;
    const V2 o = btGlocke(best), w2 = btWand(best), seite{w2.z, w2.x};
    const V2 hin = o - w2 * .9f + seite * (punkt(p.pos - o, seite) >= 0 ? .7f : -.7f), d = o - p.pos;
    e = Eingabe{};
    if (laenge(d) > 1.45f) return e.weg = norm(hin - p.pos), true;
    e.weg = norm(d) * .3f, e.angriff = takt % 14 < 4;
    return true;
}
}  // namespace sim
