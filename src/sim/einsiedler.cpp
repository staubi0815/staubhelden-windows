// 5-5 Der Einsiedler: ein Riesenkrebs, der sich in fremden Häusern versteckt. Solange das Haus heil ist, prallt alles ab, und jedes knackt anders:
// Teekanne: Der Moorkrake hilft. Wer sich auf seinen Arm stellt, wird aufs Dach geworfen, und sie bekommt einen Riss.
// Truhe: Nach der Rutschpartie sitzt er zu und schwindlig da. Dann hängen zwei Schlösser vorn dran, die haut man ab.
// Schiff: Nach dem Wirbel steckt sein Anker im Sand. Wer ihn packt und wegrennt, reißt ihm eine Planke heraus. Dazu noch einmal der Krake
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int ARM_RUHE[STUFEN] = {100, 120, 140, 160}, ARM_LIEGT = 7 * TAKT, ARM_KOMMT = 50, FLUG = 46;
constexpr int ZU[STUFEN] = {330, 290, 260, 240};         // so lange sitzt er zu da
constexpr int ANKER_FLUG = 28, STECKT[STUFEN] = {420, 380, 340, 310};
constexpr float ARMLANG = 1.05f, LEINE = .5f;              // Held bis Anker, so viel gibt die Kette nach
}  // namespace
void Welt::einsiedlerStarten() {
    krebs = Einsiedler{};
    krebs.haus = boss.phase;
    krebs.armUhr = 2 * TAKT;
}
bool Welt::esFliegt(int i) const { return boss.art == BA::Einsiedler && krebs.flug[size_t(i)] > 0; }
V2 Welt::esHausOrt(int k) const {  // dort steht Haus k, solange er noch nicht darin wohnt
    const V2 h = feldHalb();
    return feldMitte() + V2{(k == 1 ? -1.f : 1.f) * (h.x - 4), 1.2f - h.z};
}
V2 Welt::esSchlossOrt(int k) const {  // links und rechts vorn an der Truhe
    const auto& g = ge[size_t(boss.teil[0])];
    return g.pos + g.blick * .75f + V2{g.blick.z, -g.blick.x} * (k ? .72f : -.72f);
}
bool Welt::esSitzt() const { return boss.z == BZ::Luecke && krebs.zu; }
// Vor jeder Runde und nach dem Aufrappeln: so viele Schlösser, wie noch fehlen
void Welt::esBereit() {
    int rest = 0;
    const auto& r = zielHier()->was[size_t(boss.phase)];
    for (int k = 0; k < ZIEL_STUECKE; k++) rest += r[k] == ZS::Schloss && !(boss.panzer.fertig >> k & 1);
    for (int k = 0; k < 2; k++) krebs.schloss[size_t(k)] = k < rest ? 3 + spielerzahl() + hart() : 0;
}
void Welt::esWeg() {
    if (boss.art != BA::Einsiedler) return;
    auto& s = krebs;
    for (int& t : s.schlossTeil)
        if (t >= 0) ge[size_t(t)].lebt = false, t = -1;
    if (s.ankerTeil >= 0) ge[size_t(s.ankerTeil)].lebt = false, s.ankerTeil = -1;
    s.anker = s.zug = s.wirbelt = 0, s.zieht.fill(false), s.zu = false;
    if (s.arm == 1 || s.arm == 2) s.arm = 4, s.armT = 0;
}
// Ein Schlag auf Schloss oder Anker. Wahr: Es war so etwas
bool Welt::esHieb(int i, int held, V2 richtung) {
    if (boss.art != BA::Einsiedler) return false;
    auto& s = krebs;
    if (i == boss.teil[0] && held >= 0 && esSitzt())  // ein Pfeil aus der Nähe fliegt über das Schloss hinweg: Gemeint war es trotzdem
        for (int t : s.schlossTeil)
            if (const V2 p = sp[size_t(held)].pos; t >= 0 && laenge(p - ge[size_t(t)].pos) < 1.9f && punkt(p - ge[size_t(i)].pos, ge[size_t(i)].blick) > .6f) i = t;
    auto& g = ge[size_t(i)];
    if (i == s.ankerTeil) {  // wer dagegenhaut, packt ihn
        if (held < 0 || s.zieht[size_t(held)] || sp[size_t(held)].z == SZ::Blase) return true;
        if (laenge(sp[size_t(held)].pos - s.ankerOrt) > 2.6f) {  // aus der Ferne geht das nicht
            if (g.blitz <= 0) zielPrallt(s.ankerOrt, held, richtung, true);
            return g.blitz = 5, true;
        }
        s.zieht[size_t(held)] = true, boss.panzer.seit = 0, boss.panzer.prall.fill(0);
        melde(EA::EsPackt, s.ankerOrt, float(held));
        return true;
    }
    for (int k = 0; k < 2; k++) {
        if (s.schlossTeil[size_t(k)] != i) continue;
        if (g.blitz > 0) return true;
        g.blitz = 9, ge[size_t(boss.teil[0])].blitz = 9;
        boss.panzer.seit = 0, boss.panzer.prall.fill(0);
        if (held >= 0) sterneDazu(held, 3);
        const V2 o = g.pos;
        melde(EA::EsSchloss, o, float(held), El::Kein, richtung);
        if (--s.schloss[size_t(k)] > 0) return true;
        g.lebt = false, s.schlossTeil[size_t(k)] = -1;
        melde(EA::EsSchlossAb, o, float(k), El::Kein, richtung);
        boss.dauer = std::max(boss.dauer, boss.t + 110);
        panzerAb(ZS::Schloss, o, held);
        return true;
    }
    return false;
}
// Der Anker: 0 an Bord, 1 fliegt in die Mitte, 2 steckt im Sand oder hängt an den Helden
void Welt::esAnker() {
    auto& s = krebs;
    auto& b = boss;
    if (!s.anker) return;
    auto& g = ge[size_t(b.teil[0])];
    if (b.z != BZ::Luecke || aufgabe() != ZS::Anker) return esWeg();
    s.ankerT++;
    const V2 zu = s.ankerOrt - g.pos;
    if (laenge(zu) > .3f) g.blick = norm(zu);
    if (s.anker == 1) {
        const float f = std::min(1.f, float(s.ankerT) / float(ANKER_FLUG));
        s.ankerOrt = s.ankerVon + (s.ankerZiel - s.ankerVon) * f;
        if (s.ankerT < ANKER_FLUG) return;
        s.anker = 2, s.ankerT = 0, s.kette = laenge(s.ankerZiel - g.pos) + LEINE;
        if ((s.ankerTeil = teil(s.ankerOrt, .5f)) >= 0) ge[size_t(s.ankerTeil)].z = GZ::Pause, ge[size_t(s.ankerTeil)].dauer = 1 << 20;
        melde(EA::EsAnker, s.ankerOrt);
        return;
    }
    V2 soll{};
    int mit = 0, stramm = 0, wer = -1;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (!s.zieht[size_t(i)]) continue;
        if (!p.aktiv || p.z == SZ::Blase || p.z == SZ::Getroffen || laenge(p.pos - s.ankerOrt) > 2.8f) {  // losgelassen
            s.zieht[size_t(i)] = false;
            continue;
        }
        const V2 d = p.pos - g.pos;
        const float l = laenge(d);
        const V2 r = l > .1f ? d * (1 / l) : V2{0, 1};
        if (l > s.kette + ARMLANG + .015f) p.pos = g.pos + r * std::max(s.kette + ARMLANG, l - .16f), stramm++, wer = i;  // weiter geht es nicht: Jetzt zerrt es an ihm
        soll = soll + g.pos + r * std::clamp(laenge(p.pos - g.pos) - ARMLANG, g.dick + .6f, s.kette), mit++;
    }
    if (mit) s.ankerOrt = s.ankerOrt + (soll * (1 / float(mit)) - s.ankerOrt) * .35f;
    if (s.ankerTeil >= 0) ge[size_t(s.ankerTeil)].pos = s.ankerOrt, ge[size_t(s.ankerTeil)].schub = {}, ge[size_t(s.ankerTeil)].dick = mit ? .05f : .5f;  // wer ihn hält, wird nicht weggeschoben
    s.zug = stramm ? s.zug + 1 + stramm : std::max(0, s.zug - 1);
    if (stramm) {
        b.panzer.seit = 0, b.dauer = std::max(b.dauer, b.t + 30);
        if (s.zug % 24 < 1 + stramm) melde(EA::EsZerrt, g.pos, float(stramm), El::Kein, g.blick);
    }
    if (s.zug < 90 + 30 * (spielerzahl() - 1)) return;
    const V2 o = g.pos, r = g.blick;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (s.zieht[size_t(i)]) sp[size_t(i)].schub = r * 5.f, gutschrift(i, 4);
    esWeg();
    s.risse++;
    melde(EA::EsPlanke, o, float(wer), El::Kein, r);
    b.dauer = b.t + 70;
    panzerAb(ZS::Anker, o, wer);
}
// Läuft immer mit: der Arm des Kraken, wer gerade fliegt, Schlösser, Anker und der Umzug
void Welt::einsiedlerTakt() {
    auto& b = boss;
    auto& s = krebs;
    auto& g = ge[size_t(b.teil[0])];
    const int st = int(stufe);
    s.gerumst = std::max(0, s.gerumst - 1);
    if (b.z != BZ::Angriff && b.z != BZ::Luecke) s.zu = false;
    if (b.z != BZ::Angriff) s.wirbelt = 0;
    if (b.z == BZ::Wandel) {  // nackt ins nächste Haus
        s.arm = 0, s.armUhr = TAKT;
        if (b.t == 1) s.von = g.pos, melde(EA::EsHausWeg, g.pos, float(s.haus));
        const V2 hin = esHausOrt(b.phase) + V2{0, 1.6f};
        const float f = std::clamp(float(b.t - 45) / 60.f, 0.f, 1.f), weich = f * f * (3 - 2 * f);
        g.pos = s.von + (hin - s.von) * weich;
        if (f > 0 && f < 1) g.blick = norm(hin - s.von + V2{0, .01f});
        if (b.t == 112) s.haus = b.phase, s.risse = 0, melde(EA::EsHausNeu, g.pos, float(s.haus));
        if (b.t == 125) g.blick = {0, 1};
    }
    for (int k = 0; k < 2; k++) {  // die Schlösser hängen nur vorn, solange er zu ist
        int& t = s.schlossTeil[size_t(k)];
        const bool da = esSitzt() && aufgabe() == ZS::Schloss && s.schloss[size_t(k)] > 0;
        if (da && t < 0) {
            if ((t = teil(esSchlossOrt(k), .5f)) >= 0) ge[size_t(t)].z = GZ::Pause, ge[size_t(t)].dauer = 1 << 20;
        } else if (!da && t >= 0)
            ge[size_t(t)].lebt = false, t = -1;
        if (t >= 0) ge[size_t(t)].pos = esSchlossOrt(k), ge[size_t(t)].schub = {};
    }
    const auto vorher = b.z;
    esAnker();
    if (b.z != vorher) return;
    const bool darf = aufgabe() == ZS::Dach;
    if (b.z == BZ::Befreit || b.z == BZ::Auftritt) s.arm = 0;
    // Der Arm: 0 fort, 1 kommt, 2 liegt, 3 schleudert, 4 zieht sich zurück
    s.armT++;
    if (s.arm == 0 && darf && --s.armUhr <= 0) {
        const V2 h = feldHalb();
        V2 o = feldMitte() + V2{zufall.f(-.5f, .5f) * h.x, 3.4f - h.z};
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
            for (int i = 0; i < MAX_SPIELER; i++)
                if (s.steht[size_t(i)]) {
                    auto& p = sp[i];
                    s.flug[size_t(i)] = 1, s.ab[size_t(i)] = p.pos;
                    p.z = SZ::Luft, p.t = 0, p.luft = 2, p.schlag = false, p.rennt = false, p.schub = {}, p.ladung = 0;
                    melde(EA::EsWurf, p.pos, float(i));
                }
            s.arm = 3, s.armT = 0, b.panzer.seit = 0;
        } else if (s.armT > ARM_LIEGT || !darf)
            s.arm = 4, s.armT = 0;
    }
    if ((s.arm == 3 || s.arm == 4) && s.armT > 40) s.arm = 0, s.armUhr = ARM_RUHE[st];
    bool gelandet = false;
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
        p.pos = g.pos + V2{weg.x * kosinus(float(i) - 1.5f) - weg.z * sinus(float(i) - 1.5f), weg.x * sinus(float(i) - 1.5f) + weg.z * kosinus(float(i) - 1.5f)} * (g.dick + 1.7f);
        imFeld(p.pos, .5f);
        p.y = 2.2f, p.vy = 2, p.luft = 2, p.schutz = 45;
        gutschrift(i, 8), teamPunkte += 1;
        s.gerumst = 24;
        melde(EA::EsDach, g.pos, float(i), El::Kein, {float(zielFertig() + !gelandet), float(zielStuecke())});
        if (gelandet || !darf) continue;
        gelandet = true, s.risse++;  // wer zusammen fliegt, macht zusammen einen Riss
        panzerAb(ZS::Dach, g.pos, i);
        if (b.z != vorher) return;
    }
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
        const int klein = std::max(ansagezeit(w.br.klein), 26), male = st > 0 && aufgabe() != ZS::Schloss ? 2 : 1;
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
        const int fahrten = 2 + (st > 1 && aufgabe() != ZS::Schloss), klein = std::max(ansagezeit(w.br.klein), 28), rutscht = 34, je = klein + rutscht + 14, erste = b.ansage - klein;
        const int hier = b.t - erste, v = hier > 0 ? (hier - 1) / je : -1, t = hier > 0 ? (hier - 1) % je + 1 : 0;
        s.zu = true;
        if (b.t == 1) melde(EA::EsZu, g.pos), g.blick = zu(b.ziel);
        if (v < 0) return false;
        if (v >= fahrten) {
            b.schritt = -1;
            if (aufgabe() == ZS::Schloss) {  // rundherum schwindlig: Er dreht sich nach vorn, damit man die Schlösser sieht, und bleibt zu sitzen
                g.blick = norm(V2{(feldMitte().x - g.pos.x) * .04f, 1});
                return bossZustand(BZ::Luecke, ZU[st] + (spielerzahl() == 1 ? 60 : 0)), true;
            }
            s.zu = false;
            return true;
        }
        if (t == 1) {
            const V2 r = zu(bossZiel());
            g.blick = r, g.von = g.pos, g.nach = rand(g.pos, r, g.dick + .7f);
            if (const V2 d = g.nach - g.von; laenge(d) > 13) g.nach = g.von + norm(d) * 13;
            if (aufgabe() == ZS::Schloss) g.nach.z = std::min(g.nach.z, feldMitte().z + feldHalb().z - 4);  // vorn muss noch jemand stehen können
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
        if (b.t == 1) s.salven = 1 + (st > 0 && aufgabe() != ZS::Anker);  // was angesagt ist, kommt auch
        const int salven = s.salven, klein = std::max(ansagezeit(w.br.klein), 30), je = b.ansage + 20;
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
        const int lang = (aufgabe() == ZS::Anker ? 124 : 150) - 12 * st;
        if (b.t == 1) {
            const float a = arctan2(g.blick.x, g.blick.z), dreh = (zufall.n() % 2 ? 1.f : -1.f) * (st > 1 ? 9.4f : 7.6f);
            s.winkel = a + 1.2f, s.dreht = dreh, s.weit = g.dick + 3.9f;
            gefahr(GF::Zeiger, g.pos, {s.winkel, s.winkel + dreh}, s.weit, .5f, b.ansage, lang, schaden, nr);
            melde(EA::EsKette, g.pos);
        }
        s.wirbelt = b.t;
        if (b.t == b.ansage) melde(EA::EsWirbel, g.pos);
        if (b.t < b.ansage + lang + 6) return false;
        s.wirbelt = 0, b.schritt = -1;
        if (aufgabe() == ZS::Anker) {  // hui, er lässt zu lang: Der Anker fliegt in den Sand
            const float a = s.winkel + s.dreht, weit = s.weit - 1.2f;
            const V2 mitte = feldMitte() - g.pos;
            s.ankerVon = s.ankerOrt = g.pos + V2{sinus(a), kosinus(a)} * weit;
            s.ankerZiel = g.pos + (laenge(mitte) > 2 ? norm(mitte) : V2{mitte.x < 0 ? -1.f : 1.f, 0}) * weit;  // zur freien Seite, damit man ziehen kann
            s.anker = 1, s.ankerT = s.zug = 0, s.zieht.fill(false);
            melde(EA::EsLos, s.ankerVon, 0, El::Kein, s.ankerZiel);
            return bossZustand(BZ::Luecke, ANKER_FLUG + STECKT[st] + (spielerzahl() == 1 ? 60 : 0)), true;
        }
        return true;
    }
    return true;
}
// Computer: Der Nächste läuft zum Arm, auf Zuruf ein zweiter. Schlösser und Anker holen sich die, die gerade nichts anderes vor sich haben. Vor dem Anker wird gehüpft
bool Welt::einsiedlerComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    if (boss.art != BA::Einsiedler || !bossKampf() || p.z == SZ::Blase || wellenPause > 0 || boss.z == BZ::Befreit) return false;
    if (esFliegt(i)) return e = Eingabe{}, true;
    const auto& s = krebs;
    const auto& g = ge[size_t(boss.teil[0])];
    const uint32_t h = uint32_t(takt / 60) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const float wurf = float((h >> 7) % 1000) / 1000;
    if (s.zieht[size_t(i)]) {  // festhalten und weg
        e = Eingabe{};
        if (wurf < .5f + .5f * koennen) e.weg = norm(p.pos - g.pos + V2{.01f, 0}), e.eilig = true;
        return true;
    }
    for (auto& f : gf)
        if (f.lebt && f.form == GF::Zeiger && f.t > f.ansage - 6 && wurf < .3f + .65f * koennen) {
            const V2 d = p.pos - f.pos;
            const float l = laenge(d), a = arctan2(d.x, d.z), jetzt = f.winkel(f.t), bald = f.winkel(f.t + 13);
            if (l > f.r + .4f) continue;
            const float offen = std::remainder(a - jetzt, 6.2832f), streift = bald - jetzt;
            if (offen * streift > 0 && std::fabs(offen) < std::fabs(streift) + .45f / std::max(1.f, l)) return e = Eingabe{}, e.hoch = true, true;
        }
    if (wurf > .3f + .7f * koennen || zielLaesst(i)) return false;
    auto hin = [&](V2 o, float nah) {
        e = Eingabe{};
        const V2 d = o - p.pos;
        if (laenge(d) > nah) e.weg = norm(d), e.eilig = true;
        else e.ziel = norm(d + V2{0, -.01f}), e.angriff = takt % 16 < 5;
        return true;
    };
    if (s.anker == 2 && !gegnerBei(p.pos, 2.2f, true)) return hin(s.ankerOrt, 1.2f);
    if (s.schlossTeil[0] >= 0 || s.schlossTeil[1] >= 0) {
        const int k = s.schlossTeil[size_t(i % 2)] >= 0 ? i % 2 : 1 - i % 2;
        return hin(esSchlossOrt(k), 1.4f);
    }
    if (s.arm != 1 && s.arm != 2) return false;
    int davor = 0;
    for (int k = 0; k < MAX_SPIELER; k++) davor += k != i && sp[k].aktiv && sp[k].z != SZ::Blase && laenge(sp[k].pos - s.armOrt) + (k < i ? 0.f : .01f) < laenge(p.pos - s.armOrt);
    if (davor > (wurf < koennen * .6f ? 1 : 0) || laenge(p.pos - s.armOrt) > 18) return false;
    const V2 d = s.armOrt - p.pos;
    e = Eingabe{};
    if (laenge(d) > .6f) e.weg = norm(d), e.eilig = true;
    return true;
}
}  // namespace sim
