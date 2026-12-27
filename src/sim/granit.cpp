// 9-5 „Der Steinriese". Bauplan in docs/LEVEL-9-5.md
// Opa Granit haut nach dem Klingeln in seinem Ohr. Einer lockt seine Faust ins weiche Moos und kitzelt den Daumen (Y halten), die anderen laufen den Arm hinauf und hauen oben auf den Staubpfropf im Ohr
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int FOLGT[STUFEN] = {150, 125, 105, 90}, HAELT[STUFEN] = {40, 32, 26, 22}, OHNE = 190, LANG[STUFEN] = {640, 560, 480, 420}, KIESEL[STUFEN] = {150, 112, 90, 72}, PLATT = 420, GEDULD = 45 * TAKT, DANEBEN[STUFEN] = {1, 2, 3, 4}, HAUT = 16;
constexpr float STEIN[STUFEN] = {.42f, .3f, .24f, .2f}, KIESELHOCH = .35f, FAUST = 1.75f, LAEUFT = 4.4f, ROLLT = 6.2f;
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
}  // namespace

V2 Welt::grMoos(int k) const { return feldMitte() + V2{(float(k) - 1) * feldHalb().x * .56f, feldHalb().z * (k == 1 ? .02f : .42f)}; }
V2 Welt::grRuht(int hand) const { return feldMitte() + V2{(hand ? 1.f : -1.f) * feldHalb().x * .62f, -(feldHalb().z - 1.7f)}; }
V2 Welt::grSchulter() const { return feldMitte() + V2{(granit.hand ? 1.f : -1.f) * 4.2f, -(feldHalb().z + 1.5f)}; }
V2 Welt::grDaumen() const { return boss.teil[0] >= 0 ? ge[size_t(boss.teil[0])].pos + V2{0, FAUST + .7f} : feldMitte(); }
V2 Welt::grGelenk() const {  // hier geht es hinauf
    const V2 f = boss.teil[0] >= 0 ? ge[size_t(boss.teil[0])].pos : feldMitte();
    return f + norm(grSchulter() - f) * (FAUST + .3f);
}
V2 Welt::grAufArm(float u) const { return grGelenk() + (grSchulter() - grGelenk()) * std::clamp(u, 0.f, 1.f); }
bool Welt::grSteckt() const { return boss.art == BA::Granit && granit.z == GR_STECKT; }
int Welt::grMoosBei(V2 p, float weit) const {
    for (int k = 0; k < GR_MOOSE; k++)
        if (!granit.platt[size_t(k)] && laenge(grMoos(k) - p) < weit) return k;
    return -1;
}
void Welt::grStarten() {
    granit = {};
    auto& g = ge[size_t(boss.teil[0])];
    g.pos = grRuht(0), g.blick = {0, 1}, g.dick = FAUST - .3f;
}
void Welt::grLoslassen() {  // Er zieht die Faust heraus, und alle rutschen lachend herunter. Das tut nicht weh
    auto& z = granit;
    for (int k = 0; k < MAX_SPIELER; k++) {
        if (z.auf[size_t(k)] <= 0) continue;
        auto& p = sp[size_t(k)];
        z.fiel[size_t(k)] = z.auf[size_t(k)] * GR_HOCH, z.auf[size_t(k)] = 0;
        if (!da(p)) continue;
        if (p.z == SZ::Luft) z.fiel[size_t(k)] += p.y, p.z = SZ::Frei, p.y = p.vy = 0;
        V2 hin = feldMitte() + V2{(float(k) - 1.5f) * 2.2f, feldHalb().z * .1f};
        imFeld(hin, .8f);
        hopsen(k, hin, 44);
        melde(EA::GrRutscht, p.pos, float(k));
    }
    if (z.z == GR_STECKT) melde(EA::GrHebt, ge[size_t(boss.teil[0])].pos);
    z.wurm = false, z.z = GR_FREI, z.kiesel.clear(), z.zieht = 40, z.gekitzelt = 0;
}
void Welt::grSteckenBleiben(int moos) {
    auto& z = granit;
    if (moos >= 0) z.platt[size_t(moos)] = PLATT;
    z.z = GR_STECKT, z.fest = OHNE, z.rest = z.restLang = LANG[int(stufe)], z.geduld = z.daneben = 0, z.seit = 0, z.male++, z.kieselT = KIESEL[int(stufe)] / 2, z.gekitzelt = 0;
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    boss.wanken = 0, boss.folge = -1;
    bossZustand(BZ::Wanken, z.rest + 40);
    boss.lohn = true;
    teamPunkte++;
    if (z.lockt >= 0) gutschrift(z.lockt, 12);
    melde(EA::GrSteckt, ge[size_t(boss.teil[0])].pos, float(z.lockt), El::Kein, {float(z.male), float(moos)});
}
bool Welt::grHeld(int i, const Eingabe& e, bool neuA, bool neuH) {
    if (boss.art != BA::Granit) return false;
    auto& z = granit;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    if (z.auf[n] > 0) {
        const float lang = std::max(3.f, laenge(grSchulter() - grGelenk())), quer = (float(i) - 1.5f) * .42f;
        const bool luft = p.z == SZ::Luft;  // springen geht hier wie überall: sofort, kurz, lang, doppelt
        if (!luft) p.z = SZ::Frei, p.t = 0, p.y = p.vy = 0;
        p.ladung = 0, p.schub = p.gleit = {}, p.voll = false;
        if (p.hMerken > 0) p.hMerken--;
        p.schutz = std::max(p.schutz, 2);
        const bool oben = z.auf[n] >= 1;
        float um = 0;
        if (z.stolpert[n])
            z.stolpert[n]--, um = -1.1f * LAEUFT / lang * DT;
        else {
            const V2 hin = norm(grSchulter() - grGelenk());
            const float v = punkt(e.weg, hin);
            if (v > .25f || e.weg.z < -.4f) um = LAEUFT / lang * DT;
            else if (v < -.4f && !oben) um = -LAEUFT / lang * DT;
            else if (v < -.4f && oben && e.weg.z > .8f) um = -LAEUFT / lang * DT;
        }
        if (luft) inDerLuft(i, e, false, neuH && !z.stolpert[n]);
        else if ((neuH || p.hMerken > 0) && !z.stolpert[n]) springen(i);
        z.auf[n] = std::min(1.f, z.auf[n] + um);
        if (z.auf[n] >= 1 && !oben) melde(EA::GrOben, grSchulter(), float(i));
        if (z.auf[n] <= 0) {  // wieder unten
            z.auf[n] = 0, imFeld(p.pos, .6f);
            return true;
        }
        const V2 a = norm(grSchulter() - grGelenk()), q{a.z, -a.x};
        const V2 soll = grAufArm(z.auf[n]) + q * (z.auf[n] >= 1 ? quer * 1.7f : quer), hin = soll - p.pos;
        p.pos = laenge(hin) > .25f ? p.pos + hin * std::max(.25f, .25f / laenge(hin)) : soll;
        p.laeuft = um != 0, p.rennt = false, p.blick = z.auf[n] >= 1 ? V2{0, -1} : um < 0 && !z.stolpert[n] ? a * -1.f : a;
        if (z.haut[n]) z.haut[n]--;
        if (neuA && z.auf[n] < 1) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_OBEN), 0});
        if (z.auf[n] >= 1 && p.z != SZ::Luft && (neuA || (e.angriff && z.haut[n] == 0)) && z.haut[n] <= 3) {  // auf den Staubpfropf
            z.haut[n] = HAUT, z.ohr = true;
            schadeGegner(boss.teil[0], 11, {0, -1}, 0, i, Ha::Nah);
            z.ohr = false;
            melde(EA::GrHaut, grSchulter(), float(i));
        }
        return true;
    }
    if (z.z != GR_STECKT || p.z != SZ::Frei || p.y > .3f || hopser.fliegt[n]) return false;
    if ((e.sprung || e.hilf) && blaseBei(i) < 0 && laenge(p.pos - grDaumen()) < GR_KITZELT) {
        if (!z.kitzelt[n]) melde(EA::GrKichert, grDaumen(), float(i));
        z.kitzelt[n] = 6, z.gekitzelt++;
        p.rennt = p.laeuft = false, p.ladung = 0, p.stemmt = 2;
        V2 hin = grDaumen() + V2{(float(i) - 1.5f) * .5f, .3f};
        p.pos = p.pos + (hin - p.pos) * .15f, p.blick = {0, -1};
        return true;
    }
    const V2 d = grSchulter() - grGelenk();
    if (z.rest > 50 && laenge(p.pos - grGelenk()) < 1.35f && (punkt(e.weg, norm(d)) > .4f || e.weg.z < -.6f)) {
        z.auf[n] = .01f, z.stolpert[n] = z.haut[n] = 0;
        p.rennt = false, p.ladung = 0;
        melde(EA::GrHoch, p.pos, float(i));
        return true;
    }
    return false;
}
void Welt::grTakt() {  // läuft immer mit
    auto& b = boss;
    auto& z = granit;
    auto& g = ge[size_t(b.teil[0])];
    for (auto& m : z.platt)
        if (m && !--m) melde(EA::GrMoos, grMoos(int(&m - z.platt.data())));
    for (auto& k : z.kitzelt)
        if (k) k--;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (!hopser.fliegt[size_t(k)]) z.fiel[size_t(k)] = 0;
    if (b.z != BZ::Angriff) z.wischtT = z.klatschtT = 0, z.schwebt = 0, z.gesperrt = false;
    if (b.z == BZ::Befreit) {
        if (z.z != GR_FREI) grLoslassen();
        z.zieht = z.niest = 0;
        if (kampf >= 0) g.pos = g.pos + (grRuht(z.hand) - g.pos) * .06f;  // danach gehört der Platz vielleicht schon einem anderen
        return;
    }
    if (!b.luft)
        for (int k = 0; k < MAX_SPIELER; k++) {  // wer unter der Faust steht, wird sanft hinausgeschoben
            auto& p = sp[size_t(k)];
            const V2 d = p.pos - g.pos;
            if (!da(p) || z.auf[size_t(k)] > 0 || hopser.fliegt[size_t(k)] || p.z == SZ::Luft || laenge(d) > FAUST) continue;
            p.pos = p.pos + (laenge(d) > .1f ? norm(d) : V2{0, 1}) * .22f, imFeld(p.pos, .5f);
        }
    if (z.z == GR_STECKT) {
        if (b.z != BZ::Wanken) return grLoslassen();  // die zweite Hälfte beginnt
        const bool kitzelt = std::any_of(z.kitzelt.begin(), z.kitzelt.end(), [](int k) { return k > 0; });
        const bool klettert = std::any_of(z.auf.begin(), z.auf.end(), [](float u) { return u > 0; });
        if (!kitzelt && !z.wurm && klettert && nbMunter() < 2) z.wurm = true, melde(EA::GrHilft, grDaumen(), 1);  // Er ist allein: Ein Glühwürmchen kitzelt
        z.rest--;
        if (!kitzelt && !z.wurm) z.fest--;
        else z.fest = std::min(OHNE, z.fest + 1);
        const bool wer = std::any_of(z.auf.begin(), z.auf.end(), [](float u) { return u > 0 && u < 1; });
        if (wer && --z.kieselT <= 0) z.kieselT = KIESEL[int(stufe)] + int(zufall.n() % 24), z.kiesel.push_back(1.05f), melde(EA::GrKiesel, grSchulter());
        const float lang = std::max(3.f, laenge(grSchulter() - grGelenk()));
        for (auto& k : z.kiesel) {
            const float vor = k;
            k -= ROLLT / lang * DT;
            for (int i = 0; i < MAX_SPIELER; i++) {
                const size_t n = size_t(i);
                if (z.auf[n] <= 0 || z.auf[n] >= 1 || z.stolpert[n] || z.auf[n] > vor || z.auf[n] < k) continue;
                if (sp[n].y > KIESELHOCH)
                    melde(EA::GrDrueber, sp[n].pos, float(i));
                else
                    z.stolpert[n] = 30, melde(EA::GrStolpert, sp[n].pos, float(i));
            }
        }
        std::erase_if(z.kiesel, [](float k) { return k < 0; });
        if (z.fest == 60 && !kitzelt) melde(EA::GrLocker, g.pos);
        if (z.fest <= 0 || z.rest <= 0) grLoslassen(), b.t = b.dauer;
        return;
    }
    z.geduld++;
    if (z.zieht) z.zieht--;
    if (b.z == BZ::Laeuft || b.z == BZ::Luecke) g.pos = g.pos + (grRuht(z.hand) - g.pos) * .08f;  // die Hand liegt wieder am Rand
}
void Welt::grTreffer(float& f) {  // Stein. Nur oben am Ohr geht es richtig
    if (boss.art == BA::Granit) f *= granit.ohr ? 1.f : STEIN[int(stufe)];
}
// 0 Faust, 1 Wischer, 2 Klatscher, 3 Hatschi
bool Welt::grAngriff() {
    auto& b = boss;
    auto& z = granit;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe), klein = std::max(ansagezeit(w.br.klein), 34), n = spielerzahl();
    auto& g = ge[size_t(nr)];
    const V2 m = feldMitte(), h = feldHalb();
    if (b.angriff == 0) {
        const int male = 1 + (b.phase && st > 0), faellt = FOLGT[st] + HAELT[st], je = faellt + 64, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) return b.luft = false, b.schritt = -1, true;
        if (t == 1) {
            if (mal || b.ziel < 0) bossZiel();
            z.lockt = b.ziel, z.gesperrt = false;
            const V2 o = b.ziel >= 0 ? sp[size_t(b.ziel)].pos : m;
            z.hand = o.x > m.x;
            z.schatten = grRuht(z.hand);
            melde(EA::GrDroht, o, float(b.ziel));
        }
        if (t < faellt) {
            b.luft = true, g.z = GZ::Entsteht;
            z.schwebt = std::min(1.f, float(t) / 30.f);
            if (t < FOLGT[st]) {
                if (z.lockt >= 0 && !da(sp[size_t(z.lockt)])) bossZiel(), z.lockt = b.ziel;
                if (z.lockt >= 0) {
                    const V2 d = sp[size_t(z.lockt)].pos - z.schatten;
                    const float weit = laenge(d), geht = (6.4f + float(st) * .5f) * DT;
                    z.schatten = weit > geht ? z.schatten + d * (geht / weit) : sp[size_t(z.lockt)].pos;
                }
                imFeld(z.schatten, 1.2f);
            }
            g.pos = z.schatten;
            if (t == FOLGT[st]) {  // Jetzt steht fest, wohin
                z.gesperrt = true;
                if ((z.geduld > GEDULD || z.daneben >= DANEBEN[st]) && grMoosBei(z.schatten, 2.1f) < 0) {  // das Glühwürmchen legt Moos darunter
                    int k = 0;
                    for (int q = 1; q < GR_MOOSE; q++)
                        if (laenge(grMoos(q) - z.schatten) < laenge(grMoos(k) - z.schatten)) k = q;
                    z.platt[size_t(k)] = 0, z.schatten = g.pos = grMoos(k);
                    melde(EA::GrHilft, z.schatten);
                }
                gefahr(GF::Kreis, z.schatten, z.schatten, FAUST + .25f, 0, HAELT[st], 1, schaden, -1);
                melde(EA::GrSperrt, z.schatten, float(grMoosBei(z.schatten, 2.1f)));
            }
            return false;
        }
        if (t == faellt) {
            b.luft = false, g.z = GZ::Pause, z.schwebt = 0, z.gesperrt = false;
            const int k = grMoosBei(z.schatten, 2.1f);
            melde(EA::GrSaust, g.pos, float(k));
            if (k >= 0) return grSteckenBleiben(k), false;
            z.daneben++, melde(EA::GrDaneben, g.pos, float(z.lockt));
        }
        return false;  // auf Stein bleibt sie nur kurz liegen
    }
    if (b.angriff == 1) {  // die flache Hand wischt quer über den Platz: drüberspringen
        const int male = 1 + (b.phase && st > 0), wischt = 100 - 8 * st, je = klein + 30 + wischt + 20, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) return z.wischtT = 0, b.schritt = -1, true;
        if (t == 1) z.seite = mal ? -z.seite : zufall.n() % 2 ? 1.f : -1.f;
        if (t == 14) {
            const float halb = st < 2 ? h.z * .6f : h.z, zz = st < 2 ? m.z + (h.z - halb) * (zufall.n() % 2 ? 1.f : -1.f) : m.z;
            z.wo = {m.x - z.seite * (h.x + 1), zz}, z.breit = halb;
            if (auto* f = gefahr(GF::Bahn, z.wo, {m.x + z.seite * (h.x + 1), zz}, 0, halb, klein + 10, wischt, schaden, -1)) f->sessel = f->hand = true, f->lang = .8f;
            z.wischtAb = klein + 10, z.wischtLang = wischt;
            melde(EA::GrWischt, z.wo, z.seite, El::Kein, {halb, 0});
        }
        z.wischtT = t < 14 ? 0 : t - 13;
        if (z.wischtT == z.wischtAb) melde(EA::GrWischtLos, z.wo, z.seite);
        return false;
    }
    if (b.angriff == 2) {  // beide Hände klatschen über einem Helden zusammen
        const int male = 1 + (st > 0) + (b.phase > 0), ab = klein + 22, je = ab + 44, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) return z.klatschtT = 0, b.schritt = -1, true;
        if (t == 1) {
            if (mal || b.ziel < 0) bossZiel();
            z.wo = b.ziel >= 0 ? sp[size_t(b.ziel)].pos : m;
            imFeld(z.wo, 1.6f);
            gefahr(GF::Bahn, z.wo - V2{GR_KLATSCHT, 0}, z.wo + V2{GR_KLATSCHT, 0}, 0, 1.35f, ab, 1, schaden, -1);
            z.klatschtAb = ab;
            melde(EA::GrHolt, z.wo);
        }
        z.klatschtT = t;
        if (t == ab) {
            melde(EA::GrKlatscht, z.wo);
            if (b.phase && st > 0) gefahr(GF::Ring, z.wo, z.wo, 7, 1.4f, 20, 62 - 4 * st, schaden, -1);  // der Knall läuft als Ring weiter
        }
        return false;
    }
    if (b.angriff == 3) {  // Haaa … tschi! Von der Decke fallen Brocken
        const int male = 2 + (st > 1), hol = 46, je = klein + 40, t0 = b.t - hol;
        if (b.t == 1) melde(EA::GrHaa, m);
        z.niest = b.t <= hol ? b.t : hol;
        if (t0 < 1) return false;
        const int mal = (t0 - 1) / je, t = (t0 - 1) % je + 1;
        if (mal >= male) return z.niest = 0, true;
        if (t == 1) {
            if (!mal) melde(EA::GrTschi, m);
            const auto wirf = [&](V2 q, int spaeter) {
                imFeld(q, .8f);
                if (auto* f = gefahr(GF::Kreis, q, q, 1.25f, 0, klein + 12 + spaeter, 1, schaden, -1)) f->brocken = true;
            };
            for (int i = 0; i < MAX_SPIELER; i++)
                if (da(sp[size_t(i)])) wirf(sp[size_t(i)].pos, 0);
            for (int k = 0; k < 3 + st + n / 2; k++) {
                const V2 q = m + V2{zufall.f(-1, 1) * (h.x - 1), zufall.f(-1, 1) * (h.z - 1)};  // einzeln: Die Reihenfolge in einem Aufruf legt C++ nicht fest
                wirf(q, int(zufall.n() % 16));
            }
        }
        if (mal) z.niest = 0;
        return false;
    }
    return true;
}
bool Welt::grComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& z = granit;
    if (boss.art != BA::Granit || !bossKampf() || !da(p) || (p.z == SZ::Luft && z.auf[size_t(i)] <= 0) || wellenPause > 0 || hopser.fliegt[size_t(i)] || boss.z == BZ::Befreit) return false;
    const int wurf = int((uint32_t(takt / 80) * 73856093u ^ uint32_t(i + 1) * 83492791u) >> 9) % 100;
    if (z.auf[size_t(i)] > 0) {  // auf dem Arm: hinauf, über die Kiesel hüpfen, oben hauen
        const float u = z.auf[size_t(i)], lang = std::max(3.f, laenge(grSchulter() - grGelenk()));
        e = Eingabe{};
        if (u >= 1 && p.z != SZ::Luft) return e.angriff = takt % (k > .6f ? 18 : 26) < 3, true;
        e.weg = norm(grSchulter() - grGelenk());
        if (p.z == SZ::Luft) return e.hoch = p.vy > 0, true;  // gehalten springt er hoch
        for (float s : z.kiesel)
            if (const float weit = (s - u) * lang; weit > 0 && weit < 1.5f && weit > .5f && wurf < int(45 + 55 * k)) e.hoch = !p.vorher.hoch;
        return true;
    }
    if (huepftWeg(i, k, e)) return true;
    if (einerInBlase()) {  // Einer befreit, die anderen machen weiter
        if (nbMunter() < 2 || (z.z != GR_STECKT && z.lockt != i)) return false;
        int retter = -1;
        float nah = 1e9f;
        for (int s = 0; s < MAX_SPIELER; s++)
            for (auto& q : sp)
                if (q.aktiv && q.z == SZ::Blase && sp[size_t(s)].computer && da(sp[size_t(s)]) && z.auf[size_t(s)] <= 0 && z.lockt != s)
                    if (const float l = laenge(q.pos - sp[size_t(s)].pos); l < nah) nah = l, retter = s;
        if (retter == i || retter < 0) return false;
    }
    if (z.z == GR_STECKT) {
        int mensch = 0, wer = -1;  // Kitzelt schon ein Mensch, laufen alle Computer hinauf. Sonst kitzelt der nächste
        float nah = 1e9f;
        for (int s = 0; s < MAX_SPIELER; s++) {
            const auto& o = sp[size_t(s)];
            if (!da(o) || z.auf[size_t(s)] > 0) continue;
            if (!o.computer) {
                mensch += z.kitzelt[size_t(s)] > 0;
                continue;
            }
            const float l = laenge(o.pos - grDaumen()) - (z.kitzelt[size_t(s)] ? 4.f : 0);
            if (l < nah) nah = l, wer = s;
        }
        if (wurf >= int(55 + 45 * k)) return false;
        e = Eingabe{};
        const bool unten = wer == i && !mensch && nbMunter() > 1;  // steht der andere nur herum, klettert er selbst, und das Glühwürmchen kitzelt
        if (unten) {
            const V2 d = grDaumen() - p.pos;
            if (laenge(d) < GR_KITZELT - .5f) return e.hilf = e.sprung = true, true;
            return e.weg = norm(d), e.renn = laenge(d) > 5, true;
        }
        if (z.rest < 130) return false;  // lohnt nicht mehr
        const V2 v = grGelenk(), d = v - p.pos, f = ge[size_t(boss.teil[0])].pos;
        if (laenge(d) < 1.25f) return e.weg = norm(grSchulter() - v), true;
        // außen um die Faust herum, nicht mitten hindurch
        const float seit = p.pos.x < f.x ? -1.f : 1.f;
        const V2 um = p.pos.z > f.z - .4f && std::fabs(p.pos.x - f.x) < FAUST + 1.1f ? V2{f.x + seit * (FAUST + 1.4f), f.z - .8f} : v;
        return e.weg = norm(um - p.pos), e.renn = laenge(d) > 5, true;
    }
    if (boss.z == BZ::Angriff && boss.angriff == 0 && z.schwebt > 0 && z.lockt == i && !z.gesperrt && wurf < int(30 + 65 * k)) {  // ihn meint er: aufs Moos
        int nahe = -1;
        for (int m = 0; m < GR_MOOSE; m++)
            if (!z.platt[size_t(m)] && (nahe < 0 || laenge(grMoos(m) - p.pos) < laenge(grMoos(nahe) - p.pos))) nahe = m;
        if (nahe < 0) return false;
        const V2 d = grMoos(nahe) - p.pos;
        e = Eingabe{};
        if (laenge(d) > .5f) e.weg = norm(d), e.renn = laenge(d) > 4;
        return true;
    }
    return false;
}
}  // namespace sim
