// „Die große Kugel": Alle rollen zusammen eine Schneekugel. Im frischen Schnee wächst sie, kleine Gegner bleiben daran
// kleben. Nur eine große Kugel bricht durch die Mauern der Wichte. Und die Sonne scheint
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float JE_FELD = .0052f, KONTAKT = .45f, SCHLUCKT_AB = .8f, FELS = 1.1f, GRUPPE = 11, KAPUTT = .5f,
                PLATZ = 1.05f;
constexpr int SCHNEIT = 26 * TAKT, WEG_ENDE = 130, FERTIG = 170;
float Welt::rollMauer(int nr) const { return plan.kampf[roll.platz].f.a.x + (nr + 1) * RO_RUNDE; }
int Welt::rollZelle(V2 p) const {
    const V2 a = feldMitte() - feldHalb();
    const int x = int(std::floor(p.x - a.x)), z = int(std::floor(p.z - a.z));
    return x < 0 || z < 0 || x >= roll.gx || z >= roll.gz ? -1 : z * roll.gx + x;
}
float Welt::rollTempo() const {
    const float t[4] = {3.6f, 3.9f, 4.15f, 4.35f};
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) n += roll.schiebt >> i & 1;
    return n ? (t[n - 1] - (roll.r - RO_KLEIN) * .25f) * (spiel.eilt & roll.schiebt ? 1.25f : 1.f) : 0;
}
void Welt::rollBauen() {
    roll = Rollkugel{};
    for (size_t k = 0; k < plan.kampf.size(); k++)
        if (plan.kampf[k].spiel == SA::Rollen)
            roll.platz = int(k), roll.pos = {plan.kampf[k].f.a.x + RO_AB, plan.kampf[k].f.mitte().z};
}
// Eine neue Kugel, ringsum liegt frischer Schnee
void Welt::rollNeu(V2 wo, float r) {
    auto& k = roll;
    k.da = true, k.pos = wo, k.v = {}, k.r = r, k.schiebt = 0, k.weg = 0, k.prall = 0;
    k.klebt.fill(0);
    k.gx = int(std::ceil(feldHalb().x * 2)), k.gz = int(std::ceil(feldHalb().z * 2));
    k.schnee.assign(size_t(k.gx * k.gz), 0);
    melde(EA::RollNeu, wo, r);
}
void Welt::rollStarten() {
    auto& k = roll;
    const int fort = k.patzer, gef = haltepunkt ? k.gefangen : 0;
    const int platz = kampf;
    k = Rollkugel{};
    spiel.runde = 0;  // nach einem Neustart beginnt auch die Frist neu
    k.platz = platz, k.patzer = pech || haltepunkt ? fort : 0, k.gefangen = gef;
    k.nr = std::min(haltepunkt, teile() - 1);
    rollNeu({feldMitte().x - feldHalb().x + k.nr * RO_RUNDE + RO_AB, feldMitte().z},
            k.nr ? rollSoll(k.nr - 1) - .05f : RO_KLEIN);
    k.gegnerPause = 200;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && (k.nr || pech || sp[i].pos.x > k.pos.x - 1))
            sp[i].pos = k.pos + V2{-k.r - 1.4f, (i - 1.5f) * 1.2f};
}
// Durch die Kugel und die Mauer geht niemand hindurch
void Welt::rollRand(V2& p, float r) const {
    if (roll.da && !roll.weg && kampf >= 0) {
        const V2 d = p - roll.pos;
        if (const float R = roll.r + r; laenge(d) < R) p = roll.pos + (laenge(d) > .02f ? norm(d) : V2{-1, 0}) * R;
    }
    if (spiel.art == SA::Rollen && roll.nr < teile()) p.x = std::min(p.x, rollMauer(roll.nr) - .5f - r);
    if (roll.da) imFeld(p, r);
}
void Welt::rollGruppe() {
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv) continue;
        const float x = roll.pos.x;
        p.pos.x = std::clamp(p.pos.x, std::min(x - GRUPPE, stand[i].x), std::max(x + GRUPPE, stand[i].x));
        const bool weit = std::fabs(p.pos.x - x) > GRUPPE + 1.5f;
        roll.fern[i] = weit && !p.laeuft ? roll.fern[i] + 1 : 0;
        if (roll.fern[i] > 150) roll.fern[i] = 0, holen(i, roll.pos + V2{-roll.r - 1.5f, 0});
    }
}
// Steckt er in der Kugel, dreht er sich mit. A strampelt ihn frei
bool Welt::rollHeld(int i, const Eingabe& e, bool neuA, bool& neuR, bool& neuY) {
    auto& p = sp[i];
    if (spiel.art == SA::Rollen) {  // R beim Schieben: Alle legen sich ins Zeug, statt wegzurollen
        const bool dran = roll.schiebt >> i & 1, eilt = dran && (e.renn || e.sprung) && blaseBei(i) < 0;
        if (eilt && !(spiel.eilt >> i & 1)) melde(EA::Eile, p.pos, float(i));
        spiel.eilt = uint8_t(eilt ? spiel.eilt | 1 << i : spiel.eilt & ~(1 << i));
        if (eilt) neuR = neuY = false;
    }
    auto& k = roll.klebt[i];
    if (k <= 0) return false;
    if (p.z == SZ::Blase) return k = 0, false;
    p.z = SZ::Frei, p.schub = p.gleit = {}, p.ladung = 0, p.laeuft = p.rennt = p.halten = false;
    p.schutz = std::max(p.schutz, 2);
    p.pos = roll.pos;
    imFeld(p.pos, .5f);
    if (neuA) k = std::max(1, k - 14);
    if (--k > 0) return true;
    const V2 r = laenge(roll.v) > .5f ? norm(roll.v) * -1.f : V2{-1, 0};
    p.pos = roll.pos + r * (roll.r + .6f);
    p.schub = r * 5.f, p.schutz = 60;
    imFeld(p.pos, .5f);
    melde(EA::RollRaus, p.pos, float(i));
    return true;
}
void Welt::rollSchluckt(int n) {
    auto& g = ge[n];
    auto& k = roll;
    melde(EA::RollHappen, g.pos, float(int(g.art)), El::Kein, {float(g.stapel), 0});
    k.gefangen += g.stapel;
    const float cap = spiel.art == SA::Rollen ? rollSoll(k.nr) + .3f : RO_MAX;
    k.r = std::min(std::max(k.r, cap), k.r + .035f * g.stapel);
    int wer = -1;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (k.schiebt >> i & 1) gutschrift(i, 4), wer = i;
    for (int m = 1; m < g.stapel; m++) teamPunkte += g.matt ? 0 : anteil(g.art), besiegt++;
    geschafft(n, wer);
}
// Schieben, Rollen, Wachsen, Anstoßen. Gilt auf dem Weg und beim Wichtelturm
void Welt::rollPhysik() {
    auto& k = roll;
    if (kampf < 0 || gewonnen) return k.klebt.fill(0), void(k.da = false);
    if (k.weg || k.r <= 0 || (spiel.art == SA::Rollen && (spiel.runde == 0 || wellenPause > 0))) return;
    if (k.prall > 0) k.prall--;
    if (k.klein > 0) k.klein--;
    const int vorher = k.schiebt;
    k.schiebt = 0;
    V2 hin;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        const bool haut = p.z == SZ::Angriff;  // auch Draufhauen bringt sie voran
        if (!p.aktiv || (p.z != SZ::Frei && !haut) || k.klebt[i] > 0 || p.fest > 0) continue;
        const V2 d = k.pos - p.pos, will = haut && laenge(p.vorher.weg) < .3f ? p.blick : p.vorher.weg;
        if (laenge(d) > k.r + KONTAKT + .3f || laenge(will) < .3f || punkt(norm(will), norm(d)) < .3f) continue;
        k.schiebt |= 1 << i;
        hin = hin + norm(will) * .7f + norm(d) * .3f;
    }
    if (k.schiebt && laenge(hin) > .1f) {
        k.v = k.v + (norm(hin) * rollTempo() - k.v) * .075f;
        if (!vorher && laenge(k.v) < 1) melde(EA::RollSchiebt, k.pos, k.r);
    } else
        k.v = k.v * .972f;
    if (laenge(k.v) < .05f) k.v = {};
    k.pos = k.pos + k.v * DT;
    const float tempo = laenge(k.v);
    // Rand des Platzes und Felsen
    const V2 m = feldMitte(), h = feldHalb();
    const float R = k.r * .85f;
    const float A = k.r + PLATZ;  // am Rand bleibt immer so viel Platz, dass jemand hinter sie passt
    if (std::fabs(k.pos.z - m.z) > h.z - A) k.pos.z = m.z + (k.pos.z > m.z ? 1.f : -1.f) * (h.z - A), k.v.z *= -.25f;
    if (std::fabs(k.pos.x - m.x) > h.x - A && !(k.fertig && k.pos.x > m.x))
        k.pos.x = m.x + (k.pos.x > m.x ? 1.f : -1.f) * (h.x - A), k.v.x *= -.25f;
    for (auto& d : dinge) {
        if (d.art != DA::Eisfels) continue;
        const V2 q = k.pos - d.pos;
        if (laenge(q) >= k.r + FELS) continue;
        const V2 n = laenge(q) > .02f ? norm(q) : V2{-1, 0};
        k.pos = d.pos + n * (k.r + FELS);
        if (const float vor = -punkt(k.v, n); vor > 0) {
            k.v = k.v + n * (vor * 1.5f);
            if (vor > 2.4f && k.prall <= 0) {
                k.prall = 50, k.r = std::max(RO_KLEIN * .8f, k.r - .07f);
                melde(EA::RollRumst, k.pos - n * k.r);
            }
        }
    }
    k.pos.z = std::clamp(k.pos.z, m.z - h.z + A, m.z + h.z - A);  // kein Fels drückt sie über den Rand
    // Frischer Schnee bleibt daran hängen
    const float cap = spiel.art == SA::Rollen ? rollSoll(k.nr) + .3f : 1.7f;
    if (tempo > .4f)
        for (float x = -R; x <= R; x += .5f)
            for (float z = -R; z <= R; z += .5f) {
                if (x * x + z * z > R * R) continue;
                const int c = rollZelle(k.pos + V2{x, z});
                if (c < 0) continue;
                if (k.schnee[c] <= takt && k.r < cap)
                    k.r = std::min(cap, k.r + JE_FELD * (spiel.art == SA::Rollen ? 1.f : 2.f));
                k.schnee[c] = takt + SCHNEIT;
            }
    // Wer ihr im Weg steht
    for (int n = 0; n < MAX_GEGNER; n++) {
        auto& g = ge[n];
        if (!g.lebt || steht(g.art) || g.art >= Art::Teil || dahin(g) || g.z == GZ::Entsteht || fliegt(g)) continue;
        const V2 d = g.pos - k.pos;
        if (laenge(d) > k.r + .5f) continue;
        const V2 r = laenge(d) > .02f ? norm(d) : V2{1, 0};
        if (g.rutscht && !g.eigen && k.r < 1.5f) {  // eine Robbe schlägt ein Stück ab
            g.rutscht = false, g.z = GZ::Betaeubt, g.t = 0, g.dauer = 120;
            k.r = std::max(KAPUTT + .05f, k.r - .12f), k.v = k.v - r * 2.5f;
            melde(EA::RollRumst, g.pos);
            continue;
        }
        if (punkt(k.v, r) > SCHLUCKT_AB || (g.rutscht && k.r >= 1.5f)) {
            if (!schwer(g.art) || k.r >= 1.9f) {
                rollSchluckt(n);
                continue;
            }
            k.v = k.v * -.3f;
            schadeGegner(n, 6, r, 9, -1, Ha::Knall);
            melde(EA::RollRumst, g.pos);
        }
        g.pos = k.pos + r * (k.r + .5f);
        imFeld(g.pos, .5f);
    }
    for (int i = 0; i < MAX_SPIELER && tempo > 2.4f; i++) {
        auto& p = sp[i];
        const V2 d = p.pos - k.pos;
        if (!p.aktiv || k.klebt[i] > 0 || p.z == SZ::Blase || p.z == SZ::Rolle || p.schutz > 0 ||
            (k.schiebt >> i & 1) || laenge(d) > k.r + KONTAKT + .1f || punkt(norm(d), norm(k.v)) < .75f)
            continue;
        k.klebt[i] = RO_KLEBT, p.stein = false;
        melde(EA::RollHeld, p.pos, float(i));
    }
}
void Welt::rollGegner() {
    auto& k = roll;
    const int st = int(stufe), n = spielerzahl();
    const int alle[STUFEN][3] = {{8, 10, 14}, {10, 14, 20}, {13, 18, 26}, {18, 26, 36}};
    // Allein schiebt und haut nur einer, und nach jedem Fehlversuch kommen dort weniger
    const int mild = n < 2 && !hart() ? 1 + std::min(pech, 2) : 0;
    const int soll = (alle[st][teilArt(k.nr)] * (2 + n) + 2) / 4 * (6 - mild) / 6,
              zugleich = n < 2 ? 3 + (teilArt(k.nr) > 1 && st > 1) - std::min(mild, 2)
                               : 2 + (st > 1) + teilArt(k.nr) + (n - 1) * (st > 1 ? 2 : 1);
    if (k.gegner >= soll || gegnerzahl() >= zugleich || --k.gegnerPause > 0) return;
    const int pause[STUFEN] = {130, 100, 80, 60};
    k.gegnerPause = n < 2 ? pause[st] * 3 / 2 : pause[st] / (n > 2 ? 2 : 1);
    const float mauer = rollMauer(k.nr);
    V2 wo{std::min(k.pos.x + k.r + zufall.f(6, 10), mauer - 2), feldMitte().z + zufall.f(-5.5f, 5.5f)};
    if (mauer - k.pos.x < 9) wo.x = k.pos.x - k.r - zufall.f(5, 9);  // vor der Mauer kommen sie von hinten
    wo.x = std::max(wo.x, plan.kampf[k.platz].f.a.x + 1);
    const uint32_t z = zufall.n() % 12;
    const Art a = teilArt(k.nr) == 0   ? (z < 9 ? Art::Knochling : Art::Wicht)
                  : teilArt(k.nr) == 1 ? (z < 5   ? Art::Knochling
                                 : z < 9 ? Art::Wicht
                                         : Art::Robbe)
                  : z < 4     ? Art::Knochling
                  : z < 8     ? Art::Wicht
                  : z < 10    ? Art::Robbe
                  : st > 0    ? Art::Krieger
                              : Art::Kobold;
    if (const int g = erzeuge(a, wo); g >= 0) {
        k.gegner++;
        if (a == Art::Wicht) ge[g].stapel = 1 + int(zufall.n() % uint32_t(1 + teilArt(k.nr)));
    }
}
bool Welt::rollSpiel() {
    auto& k = roll;
    auto& s = spiel;
    const int st = int(stufe), n = spielerzahl();
    if (s.runde == 0) {
        if (s.t < 30) return true;
        s.runde = k.nr + 1;
        const int frist[STUFEN] = {0, 50, 42, 38};
        k.frist = st ? (frist[st] + (n < 2 && !hart() ? 12 : 0) + (hart() ? 0 : std::min(pech, 4) * 8)) * TAKT : 0;
        k.zeit = 0;
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
        return true;
    }
    rollGruppe();
    if (k.fertig > 0) {  // die letzte Mauer ist weg, die Kugel rollt allein weiter
        k.v = {std::min(9.f, k.v.x + .12f), k.v.z * .96f};
        return ++k.fertig < FERTIG;
    }
    if (k.weg > 0) {
        if (++k.weg < WEG_ENDE) return true;
        const int puffer[STUFEN] = {99, 1, 0, 0};
        if (++k.patzer > puffer[st] + (hart() ? 0 : pech)) return neuerVersuch(), true;
        rollNeu({rollMauer(k.nr) - RO_RUNDE + RO_AB, feldMitte().z}, k.nr ? rollSoll(k.nr - 1) - .05f : RO_KLEIN);
        k.zeit = 0;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].pos.x > k.pos.x - 1) holen(i, k.pos + V2{-k.r - 1.6f, 0});
        return true;
    }
    rollGegner();
    // Die Sonne: erst kitzelt sie nur, nach Ablauf der Zeit schmilzt die Kugel
    k.zeit++;
    if (k.frist && k.zeit == k.frist - 10 * TAKT) melde(EA::RollSonne, k.pos);
    if (k.frist && k.zeit > k.frist) k.r -= .16f * DT * (1 + .4f * st);
    if (k.r < KAPUTT) {
        k.weg = 1, k.schiebt = 0;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (k.klebt[i] > 0) k.klebt[i] = 1;
        melde(EA::RollWeg, k.pos, float(k.patzer));
        return true;
    }
    static_assert(RO_SOLL[2] < RO_MAX);
    const float mauer = rollMauer(k.nr);
    // Von der Mauer fliegen Schneebälle
    const int takte[STUFEN] = {300, 200, 140, 95};
    if (mauer - k.pos.x < 24 && --k.wurf <= 0) {
        k.wurf = takte[st] * (n < 2 ? 3 : 2) / 2 - (n - 1) * 14 + int(zufall.n() % 40);
        int wen = -1;
        for (int t = int(zufall.n() % 4), c = 0; c < 4 && wen < 0; c++)
            if (auto& p = sp[(t + c) % 4]; p.aktiv && p.z != SZ::Blase && !k.klebt[(t + c) % 4]) wen = (t + c) % 4;
        if (wen >= 0) {
            const V2 ab{mauer, feldMitte().z + zufall.f(-4, 4)}, auf = sp[wen].pos;
            if (auto* f = gefahr(GF::Kreis, auf, ab, 1.15f, 0, ansagezeit(75), 1, 1, -1)) f->schnee = true;
            melde(EA::Schneeball, ab, 1, El::Kein, auf);
        }
    }
    for (auto& f : gf)  // Schneebälle auf die Kugel machen sie nur größer
        if (f.lebt && f.schnee && f.t == f.ansage - 1 && laenge(f.pos - k.pos) < k.r + .4f) {
            f.lebt = false;
            k.r = std::min(rollSoll(k.nr) + .3f, k.r + .04f);
            melde(EA::RollDanke, k.pos);
        }
    static constexpr int NOCHMAL = 70;
    if (rollPasst() && k.klein >= 0) melde(EA::RollPasst, k.pos, k.r), k.klein = -1;
    if (k.pos.x + k.r < mauer - .5f) return true;
    if (rollPasst() && k.v.x > .5f) {
        melde(EA::RollBricht, {mauer, k.pos.z}, float(k.nr));
        for (int g = 0; g < MAX_GEGNER; g++)
            if (ge[g].lebt && !steht(ge[g].art) && ge[g].z != GZ::Schlaeft && laenge(ge[g].pos - k.pos) < 9)
                rollSchluckt(g);
        for (int i = 0; i < MAX_SPIELER; i++) {
            if (!sp[i].aktiv) continue;
            gutschrift(i, 10);
            if (sp[i].z == SZ::Blase) befreie(i, -1);
            sp[i].leben = std::min(sp[i].maxLeben, sp[i].leben + 2);
        }
        k.nr++, k.gegner = 0, k.gegnerPause = 120, k.wurf = 200, k.klein = 0, k.zeit = 0;
        k.v = k.v * .8f;
        if (k.nr == teile()) {
            k.fertig = 1, k.v.x = std::max(k.v.x, 4.f);
            for (auto& f : gf) f.lebt = false;
            return true;
        }
        haltepunkt = k.nr, s.runde = k.nr + 1;
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
        return true;
    }
    k.pos.x = mauer - .5f - k.r;
    if (k.v.x > .6f) {
        k.v.x = -std::max(rollPasst() ? 2.2f : 6.5f, k.v.x * .7f);         // zu klein: weit zurück in den Schnee
        if (!rollPasst()) k.v.z = k.pos.z > feldMitte().z ? -3.5f : 3.5f;  // und schräg, dort liegt noch frischer Schnee
        if (!rollPasst() && k.klein <= 0) k.klein = NOCHMAL, melde(EA::RollKlein, {mauer, k.pos.z}, rollSoll(k.nr) - k.r);
    }
    return true;
}
// Wahr: Der Computer hat etwas zu tun. Er stellt sich hinter die Kugel und schiebt dorthin, wo noch Schnee liegt
bool Welt::rollComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& k = roll;
    if (!k.da || p.z == SZ::Blase || kampf < 0 || wellenPause > 0) return false;
    if (k.klebt[i] > 0) return e = Eingabe{}, e.angriff = takt % (koennen > .6f ? 10 : 24) < 4, true;
    if (k.weg) return false;
    const bool turmKampf = bossKampf();
    if (turmKampf) {
        int erster = -1;  // zwei rollen, die anderen hauen
        for (int n = 0, da = 0; n < MAX_SPIELER; n++)
            if (sp[n].aktiv && sp[n].z != SZ::Blase && (!zielFest() || sp[n].computer) && da++ < 1) erster = n;
        if (boss.z == BZ::Auftritt || boss.z == BZ::Wandel || boss.z == BZ::Befreit || boss.z == BZ::Wanken ||
            turm.laeuft)
            return false;
        if (i != erster || (spielerzahl() < 2 && boss.t % 1200 > 700) || (zielFest() && zielLaesst(i))) return false;
    } else if (spiel.runde == 0 || k.fertig)
        return false;
    int nah = 0;
    for (auto& g : ge)
        nah += g.lebt && !steht(g.art) && g.art < Art::Teil && g.z != GZ::Entsteht && abstand(g, p.pos) < 2.6f;
    const uint32_t w = uint32_t(takt / 45) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    if (nah && !turmKampf && (w >> 5) % 3 == 0) return false;
    if (float((w >> 7) % 1000) / 1000 > .45f + .55f * koennen) return true;  // träumt
    // Wohin? Schiebt ein Mensch, dann mit ihm
    V2 D;
    for (int n = 0; n < MAX_SPIELER; n++)
        if ((k.schiebt >> n & 1) && !sp[n].computer) D = norm(sp[n].vorher.weg);
    if (p.computer && !turmKampf && laenge(D) < .1f && takt / (2 * TAKT) % 3 &&
        std::any_of(sp.begin(), sp.end(), [](auto& q) { return q.aktiv && !q.computer && q.z != SZ::Blase; }))
        return true;  // schiebt kein Mensch, hilft er nur ab und zu nach: Sie sollen sie selbst rollen
    const V2 m = feldMitte();
    if (laenge(D) < .1f && turmKampf && k.r >= turmKugel()) {
        const auto &a = ge[boss.teil[0]], &b = ge[std::max(0, boss.teil[1])];
        D = norm((boss.teil[1] >= 0 && laenge(b.pos - k.pos) < laenge(a.pos - k.pos) ? b.pos : a.pos) - k.pos);
    } else if (laenge(D) < .1f && rollPasst()) {
        D = norm(V2{rollMauer(k.nr) + 3, std::clamp(k.pos.z, m.z - 2.5f, m.z + 2.5f)} - k.pos);
        for (auto& d : dinge) {  // um den Fels herum, dort, wo mehr Platz ist
            const V2 o = d.pos - k.pos;
            if (d.art != DA::Eisfels || o.x < -.5f || o.x > k.r + 5) continue;
            const float seite = d.pos.z < m.z ? 1.f : -1.f, frei = k.r + FELS + .3f + o.z * seite;
            if (frei > 0) D = norm(V2{std::max(.15f, (o.x - k.r - FELS) * .4f), seite * std::min(2.f, frei + .3f)});
        }
    } else if (laenge(D) < .1f) {
        float best = -1e9f;
        const float ende = turmKampf ? m.x + feldHalb().x - .8f - k.r : rollMauer(k.nr) - 1 - k.r, start = turmKampf ? m.x - feldHalb().x + .8f : rollMauer(k.nr) - RO_RUNDE + 2;
        for (int a = 0; a < 16; a++) {
            const V2 r{sinus(a * .3927f), kosinus(a * .3927f)};
            float wert = (turmKampf ? 0 : r.x * 1.2f) + punkt(r, k.v) * .9f;
            for (float l = k.r; l < k.r + 6; l += 1)
                for (float q = -.6f; q <= .6f; q += .6f) {
                    const V2 o = k.pos + r * l + V2{r.z, -r.x} * (q * k.r);
                    const int c = rollZelle(o);
                    if (c < 0 || o.x > ende + k.r || o.x < start || std::fabs(o.z - m.z) > feldHalb().z - .8f)
                        wert -= 1.2f;
                    else
                        wert += k.schnee[c] <= takt ? .8f : 0;
                }
            for (auto& d : dinge)
                if (d.art == DA::Eisfels && laenge(d.pos - k.pos) < k.r + 6 && punkt(norm(d.pos - k.pos), r) > .8f)
                    wert -= 8;
            for (int n : boss.teil)
                if (turmKampf && n >= 0 && laenge(ge[size_t(n)].pos - k.pos) < k.r + 5 && punkt(norm(ge[size_t(n)].pos - k.pos), r) > .8f) wert -= 8;
            if (wert > best) best = wert, D = r;
        }
    }
    int nr = 0, mit = 0;  // wer untätig herumsteht, braucht keinen Platz
    for (int n = 0; n < MAX_SPIELER; n++)
        if (sp[n].aktiv && (sp[n].computer || (k.schiebt >> n & 1) || n == i)) mit++, nr += n < i;
    float fach = (nr - (mit - 1) * .5f) * (turmKampf ? std::min(.55f, .8f / k.r) : std::min(.6f, .95f / k.r));  // nebeneinander
    if (mit > 1 && D.z > .35f && spiel.art == SA::Rollen && std::fabs(fach) < .75f) fach = nr % 2 ? .75f : -.75f;  // rollt sie zur Kamera, verdeckt sie, wer dahinter steht: lieber daneben
    const V2 quer{D.z, -D.x}, platz = k.pos - (D * kosinus(fach) + quer * sinus(fach)) * (k.r + KONTAKT + .05f);
    const V2 d = k.pos - p.pos;
    const float l = laenge(d);
    e = Eingabe{}, e.eilig = turmKampf;  // an der Kugel geht es hin und her, das ist kein Zittern
    if (l < k.r + 1.1f && punkt(norm(d), D) > (k.schiebt >> i & 1 ? turmKampf ? .6f : .5f : turmKampf ? .72f : .6f)) {  // wer schon schiebt, läuft nicht gleich wieder los. Zum Turm hin muss er genauer dahinter stehen
        e.weg = norm(D + quer * std::clamp(punkt(platz - p.pos, quer) * .5f, -.4f, .4f));
        return true;
    }
    V2 hin = platz - p.pos;
    if (laenge(hin) < .25f) return e.weg = D, true;
    const V2 n = norm(hin), v = norm(d);
    const float vor = punkt(d, n), R = k.r + .65f;
    if (vor > 0 && vor < laenge(hin) && std::fabs(d.x * n.z - d.z * n.x) < R) {  // außen herum, knapp an ihr vorbei
        const V2 s{v.z, -v.x};
        const float sn = std::min(1.f, R / l), cs = std::sqrt(1 - sn * sn);
        hin = v * (l < R ? -.2f : cs) + s * (punkt(s, hin) >= 0 ? sn : -sn);
    }
    e.weg = norm(hin);
    return true;
}
}  // namespace sim
