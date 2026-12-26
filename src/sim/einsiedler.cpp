// 5-5 Der Einsiedler: ein Riesenkrebs, der sich in fremden Häusern versteckt. Hinten klingt nur das Haus, vorn ist er weich, aber dort sind die
// Scheren. Teekanne, Truhe und Schiff greifen jede anders an. Der Moorkrake hilft: Wer auf seinem Arm steht, wird aufs Hausdach geworfen.
// Nach ein paar Würfen kippt der Krebs um. Bei zwei Dritteln und einem Drittel Leben zieht er um, haltepunkt merkt sich das Haus
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float HINTEN[STUFEN] = {.5f, .4f, .34f, .3f}, DACH[STUFEN] = {.045f, .035f, .03f, .026f};
constexpr int WUERFE[STUFEN] = {2, 3, 3, 4}, ARM_RUHE[STUFEN] = {5 * TAKT, 6 * TAKT, 7 * TAKT, 8 * TAKT}, ARM_LIEGT = 7 * TAKT, ARM_KOMMT = 50, FLUG = 46;
}  // namespace
void Welt::einsiedlerStarten() {
    krebs = Einsiedler{};
    krebs.haus = boss.phase;
    krebs.armUhr = 5 * TAKT;
}
bool Welt::esFliegt(int i) const { return boss.art == BA::Einsiedler && krebs.flug[size_t(i)] > 0; }
V2 Welt::esHausOrt(int k) const {  // dort steht Haus k, solange er noch nicht darin wohnt
    const V2 h = feldHalb();
    return feldMitte() + V2{(k == 1 ? -1.f : 1.f) * (h.x - 4), 1.2f - h.z};
}
void Welt::esKippt(int held) {
    auto& b = boss;
    const V2 o = ge[size_t(b.teil[0])].pos;
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    krebs.wuerfe = 0, krebs.zu = false, krebs.wirbelt = 0;
    melde(EA::EsKippt, o, float(held)), melde(EA::BossWankt, o);
    b.wanken = 0, b.folge = -1, b.lohn = true;
    bossZustand(BZ::Wanken, w.br.wanken);
}
// Läuft immer mit: der Arm des Kraken, wer gerade fliegt, und der Umzug
void Welt::einsiedlerTakt() {
    auto& b = boss;
    auto& s = krebs;
    auto& g = ge[size_t(b.teil[0])];
    const int st = int(stufe);
    s.gerumst = std::max(0, s.gerumst - 1);
    if (b.z != BZ::Angriff) s.zu = false, s.wirbelt = 0;
    if (b.z == BZ::Wandel) {  // nackt ins nächste Haus
        s.arm = 0, s.armUhr = 3 * TAKT, s.wuerfe = 0;
        if (b.t == 1) s.von = g.pos, melde(EA::EsHausWeg, g.pos, float(s.haus));
        const V2 hin = esHausOrt(b.phase) + V2{0, 1.6f};
        const float f = std::clamp(float(b.t - 45) / 60.f, 0.f, 1.f), weich = f * f * (3 - 2 * f);
        g.pos = s.von + (hin - s.von) * weich;
        if (f > 0 && f < 1) g.blick = norm(hin - s.von + V2{0, .01f});
        if (b.t == 112) s.haus = b.phase, melde(EA::EsHausNeu, g.pos, float(s.haus));
        if (b.t == 125) g.blick = {0, 1};
    }
    const bool darf = b.z == BZ::Laeuft || b.z == BZ::Angriff || b.z == BZ::Luecke;
    if (b.z == BZ::Befreit || b.z == BZ::Auftritt) s.arm = 0;
    // Der Arm: 0 fort, 1 kommt, 2 liegt, 3 schleudert, 4 zieht sich zurück
    s.armT++;
    if (s.arm == 0 && darf && --s.armUhr <= 0) {
        const V2 h = feldHalb();
        V2 o = feldMitte() + V2{zufall.f(-.5f, .5f) * h.x, 2.6f - h.z};
        if (laenge(o - g.pos) < 3.4f) o.x = feldMitte().x + (g.pos.x > feldMitte().x ? -.45f : .45f) * h.x;
        s.armOrt = o, s.arm = 1, s.armT = 0;
        melde(EA::EsArm, o);
    }
    if (s.arm == 1 && s.armT >= ARM_KOMMT) s.arm = 2, s.armT = 0, s.steht.fill(0);
    if (s.arm == 2) {
        bool los = false;
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = sp[i];
            const bool da = p.aktiv && p.z == SZ::Frei && p.y < .3f && laenge(p.pos - s.armOrt) < 1.5f;
            s.steht[size_t(i)] = da ? s.steht[size_t(i)] + 1 : 0;
            los |= s.steht[size_t(i)] > 22;
        }
        if (los && darf) {  // alle, die darauf stehen, fliegen zusammen
            int mit = 0;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (s.steht[size_t(i)]) {
                    auto& p = sp[i];
                    s.flug[size_t(i)] = 1, s.ab[size_t(i)] = p.pos, mit++;
                    p.z = SZ::Luft, p.t = 0, p.luft = 2, p.schlag = false, p.rennt = false, p.schub = {}, p.ladung = 0;
                    melde(EA::EsWurf, p.pos, float(i));
                }
            s.gemeinsam = mit, s.gelandet = 0;
            s.arm = 3, s.armT = 0;
        } else if (s.armT > ARM_LIEGT || !darf)
            s.arm = 4, s.armT = 0;
    }
    if ((s.arm == 3 || s.arm == 4) && s.armT > 40) s.arm = 0, s.armUhr = ARM_RUHE[st];
    for (int i = 0; i < MAX_SPIELER; i++) {
        int& t = s.flug[size_t(i)];
        if (!t) continue;
        auto& p = sp[i];
        if (!p.aktiv || p.z == SZ::Blase) {
            t = 0;
            continue;
        }
        const float f = float(++t) / float(FLUG);
        p.z = SZ::Luft, p.t = 0, p.schutz = std::max(p.schutz, 12), p.vy = 0;
        p.pos = s.ab[size_t(i)] + (g.pos - s.ab[size_t(i)]) * std::min(1.f, f);
        p.y = 2.4f * std::min(1.f, f) + 13 * f * (1 - f);
        if (laenge(g.pos - s.ab[size_t(i)]) > .1f) p.blick = norm(g.pos - s.ab[size_t(i)]);
        if (t < FLUG) continue;
        t = 0;
        // Rums aufs Dach, danach springt der Held zur freien Seite herunter
        V2 weg = norm(feldMitte() + V2{0, feldHalb().z * .4f} - g.pos + V2{.01f * float(i + 1), 0});
        p.pos = g.pos + V2{weg.x * std::cos(float(i) - 1.5f) - weg.z * std::sin(float(i) - 1.5f), weg.x * std::sin(float(i) - 1.5f) + weg.z * std::cos(float(i) - 1.5f)} * (g.dick + 1.7f);
        imFeld(p.pos, .5f);
        p.y = 2.2f, p.vy = 2, p.luft = 2, p.schutz = 45;
        const bool erster = s.gelandet++ == 0;
        gutschrift(i, 8), teamPunkte += 1;
        s.gerumst = 24;
        if (erster || s.gelandet == 2) s.wuerfe++;
        melde(EA::EsDach, g.pos, float(i), El::Kein, {float(s.wuerfe), float(WUERFE[st])});
        if (b.z == BZ::Wandel || b.z == BZ::Befreit || b.z == BZ::Wanken) continue;
        const auto davor = b.z;
        const bool kippt = s.wuerfe >= WUERFE[st];
        bossTreffer(std::max(1, int(float(b.maxLeben) * DACH[st] * (erster ? 1.f : .5f))));
        if (b.z == BZ::Wandel || b.z == BZ::Befreit) return;
        if (kippt && (b.z == davor || b.z != BZ::Wanken)) return esKippt(i);
    }
}
// Von hinten trifft man nur das Haus
void Welt::einsiedlerTreffer(int i, int held, V2 richtung, Ha art, float& f) {
    if (boss.art != BA::Einsiedler || boss.z == BZ::Wanken || boss.teil[0] != i) return;
    const auto& g = ge[size_t(i)];
    if (!krebs.zu && punkt(norm(richtung), g.blick) < .3f) return;
    f *= HINTEN[int(stufe)];
    if (art != Ha::Neben && g.blitz <= 0) melde(EA::EsKling, g.pos - g.blick * (.5f + g.dick), float(held), El::Kein, {float(krebs.haus), 0});
}
// 0 Heißer Tee, 1 Schere, 2 Rutschpartie, 3 Klappe, 4 Breitseite, 5 Wirbel
bool Welt::einsiedler() {
    auto& b = boss;
    auto& s = krebs;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe);
    auto& g = ge[size_t(nr)];
    auto zu = [&](int wer) {
        const V2 d = (wer >= 0 ? sp[wer].pos : feldMitte()) - g.pos;
        return laenge(d) > .3f ? norm(d) : V2{0, 1};
    };
    if (b.angriff == 0) {
        const int spritzer = 3 + st + (b.phase > 0), je = 15;
        for (int k = 0; k < spritzer; k++)
            if (b.t == 1 + k * je) {
                const int wer = bossZiel();
                V2 o = wer >= 0 ? sp[wer].pos : feldMitte();
                if (k % 3 == 2) o = o + V2{zufall.f(-2.4f, 2.4f), zufall.f(-2.4f, 2.4f)};
                imFeld(o, .8f);
                g.blick = zu(wer);
                gefahr(GF::Kreis, o, o, 1.45f, 0, b.ansage, 1, schaden, nr);
                melde(EA::EsTee, g.pos + g.blick * g.dick, float(k), El::Kein, o);
            }
        if (b.t < b.ansage + (spritzer - 1) * je + 8) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 1) {
        const int klein = std::max(ansagezeit(w.br.klein), 26), male = st > 0 ? 2 : 1;
        for (int k = 0; k < male; k++) {
            const int ab = 1 + k * (b.ansage + 16), lang = k ? klein : b.ansage;
            if (b.t == ab) {
                g.blick = zu(k ? bossZiel() : b.ziel);
                gefahr(GF::Faecher, g.pos, g.blick, g.dick + 3.3f, .42f, lang, 1, schaden, nr);
                melde(EA::EsHolt, g.pos, float(k));
            }
            if (b.t == ab + lang) melde(EA::EsSchnapp, g.pos + g.blick * (g.dick + 1.4f), float(k), El::Kein, g.blick);
        }
        if (b.t < b.ansage + (male - 1) * (klein + 16) + 14) return false;
        if (male < 2) b.schritt = -1;
        return true;
    }
    if (b.angriff == 2) {  // Deckel zu und los. Am Rand prallt er ab und zielt neu
        const int fahrten = 2 + (st > 1), klein = std::max(ansagezeit(w.br.klein), 28), rutscht = 34, je = klein + rutscht + 14, erste = b.ansage - klein;
        const int hier = b.t - erste, v = hier > 0 ? (hier - 1) / je : -1, t = hier > 0 ? (hier - 1) % je + 1 : 0;
        s.zu = true;
        if (b.t == 1) melde(EA::EsZu, g.pos), g.blick = zu(b.ziel);
        if (v < 0) return false;
        if (v >= fahrten) {
            s.zu = false, b.schritt = -1;
            return true;
        }
        if (t == 1) {
            const V2 r = zu(bossZiel());
            g.blick = r, g.von = g.pos, g.nach = rand(g.pos, r, g.dick + .7f);
            if (const V2 d = g.nach - g.von; laenge(d) > 13) g.nach = g.von + norm(d) * 13;
            gefahr(GF::Bahn, g.von, g.nach, 1, g.dick + .45f, klein, rutscht, schaden, nr);
        }
        if (t == klein) melde(EA::EsRutscht, g.pos, 0, El::Kein, g.nach);
        if (t >= klein && t <= klein + rutscht) g.pos = g.von + (g.nach - g.von) * std::min(1.f, float(t - klein) / float(rutscht));
        if (t == klein + rutscht) melde(EA::EsPrallt, g.pos, float(v));
        return false;
    }
    if (b.angriff == 3) {  // zwei Bodenringe
        const int ringe = 1 + (st > 0) + (st > 2), je = std::max(52, b.ansage * 3 / 4);
        for (int k = 0; k < ringe; k++) {
            if (b.t == 1 + k * je) gefahr(GF::Ring, g.pos, g.pos, 6.2f + .4f * float(st), g.dick + .8f, b.ansage, 42 - 2 * st, schaden, nr);
            if (b.t == k * je + b.ansage) melde(EA::EsKlappe, g.pos, float(k));
        }
        if (b.t < b.ansage + (ringe - 1) * je + 44) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 4) {  // nach beiden Seiten, danach auf Lücke versetzt
        const int salven = 1 + (st > 0), klein = std::max(ansagezeit(w.br.klein), 30), je = b.ansage + 20;
        for (int v = 0; v < salven; v++) {
            const int ab = 1 + v * je, lang = v ? klein : b.ansage;
            if (b.t == ab) {
                if (!v) g.blick = zu(b.ziel), s.quer = {-g.blick.z, g.blick.x};
                for (int k = -1; k <= 1; k++)
                    for (float seite : {-1.f, 1.f}) {
                        const V2 o = g.pos + V2{-s.quer.z, s.quer.x} * (2.5f * (float(k) + (v ? .5f : 0.f))) + s.quer * (seite * .8f), bis = rand(o, s.quer * seite, .3f);
                        const float weit = std::min(9.f, laenge(bis - o));
                        if (weit > 1) gefahr(GF::Bahn, o, o + s.quer * (seite * weit), 1, .68f, lang, 1, schaden, nr);
                    }
            }
            if (b.t == ab + lang) melde(EA::EsSalve, g.pos, float(v), El::Kein, s.quer);
        }
        if (b.t < (salven - 1) * je + (salven > 1 ? klein : b.ansage) + 20) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 5) {  // der Anker kreist an der Kette
        const int lang = 150 - 12 * st;
        if (b.t == 1) {
            const float a = std::atan2(g.blick.x, g.blick.z), dreh = (zufall.n() % 2 ? 1.f : -1.f) * (st > 1 ? 9.4f : 7.6f);
            s.winkel = a + 1.2f, s.dreht = dreh, s.weit = g.dick + 3.9f;
            gefahr(GF::Zeiger, g.pos, {s.winkel, s.winkel + dreh}, s.weit, .5f, b.ansage, lang, schaden, nr);
            melde(EA::EsKette, g.pos);
        }
        s.wirbelt = b.t;
        if (b.t == b.ansage) melde(EA::EsWirbel, g.pos);
        if (b.t < b.ansage + lang + 6) return false;
        s.wirbelt = 0, b.schritt = -1;
        return true;
    }
    return true;
}
// Computer: Der Nächste läuft zum Arm, auf Zuruf ein zweiter. Vor dem Anker wird gehüpft
bool Welt::einsiedlerComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    if (boss.art != BA::Einsiedler || !bossKampf() || p.z == SZ::Blase || wellenPause > 0 || boss.z == BZ::Befreit) return false;
    if (esFliegt(i)) return e = Eingabe{}, true;
    const auto& s = krebs;
    const uint32_t h = uint32_t(takt / 60) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const float wurf = float((h >> 7) % 1000) / 1000;
    for (auto& f : gf)
        if (f.lebt && f.form == GF::Zeiger && f.t > f.ansage - 6 && wurf < .3f + .65f * koennen) {
            const V2 d = p.pos - f.pos;
            const float l = laenge(d), a = std::atan2(d.x, d.z), jetzt = f.winkel(f.t), bald = f.winkel(f.t + 13);
            if (l > f.r + .4f) continue;
            const float offen = std::remainder(a - jetzt, 6.2832f), streift = bald - jetzt;
            if (offen * streift > 0 && std::fabs(offen) < std::fabs(streift) + .45f / std::max(1.f, l)) return e = Eingabe{}, e.hoch = true, true;
        }
    if (s.arm != 1 && s.arm != 2) return false;
    int davor = 0;
    for (int k = 0; k < MAX_SPIELER; k++) davor += k != i && sp[k].aktiv && sp[k].z != SZ::Blase && laenge(sp[k].pos - s.armOrt) + (k < i ? 0.f : .01f) < laenge(p.pos - s.armOrt);
    if (davor > (wurf < koennen * .6f ? 1 : 0) || wurf > .3f + .7f * koennen || laenge(p.pos - s.armOrt) > 14) return false;
    const V2 d = s.armOrt - p.pos;
    e = Eingabe{};
    if (laenge(d) > .6f) e.weg = norm(d);
    return true;
}
}  // namespace sim
