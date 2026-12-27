// 3-5 Der Brummelyeti: Er rollt sich zur Schneekugel und wird dabei immer dicker, der Schnee polstert ihn. Lockt man
// ihn in eine brennende Feuerschale, schmilzt alles weg. In der zweiten Hälfte muss jemand die Feuer wieder anzünden.
// Abenteuer: Erst zwei Feuer, dann liegt er. In der letzten Runde führt man auch Schneewolken über ihn, bis der Zapfen fällt
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int KALT = 12 * TAKT, QUALMT = 3 * TAKT;
constexpr float SCHALE_R = .75f;
void Welt::yetiStarten() {
    yeti = Yeti{};
    for (auto& d : dinge)
        if (d.art == DA::Feuerschale) d.nr = boss.phase ? KALT : 0, d.auf = 0, d.wer = -1;
}
bool Welt::schaleFrei(const Ding& d) const {  // kann man sie gerade anzünden?
    return d.art == DA::Feuerschale && d.nr > 0 && boss.art == BA::Brummelyeti && boss.z != BZ::Befreit &&
           (boss.phase ? d.nr <= KALT : d.nr <= KALT - QUALMT);
}
void Welt::schaleAn(int k) {
    auto& d = dinge[size_t(k)];
    if (d.wer >= 0) gutschrift(d.wer, 6);
    d.nr = 0, d.auf = 0, d.wer = -1;
    melde(EA::YetiFeuer, d.pos, 1);
}
// Läuft immer mit: Feuerschalen, Größe
void Welt::yetiTakt() {
    auto& b = boss;
    auto& y = yeti;
    auto& g = ge[b.teil[0]];
    y.masse = std::clamp(y.masse + .02f * DT, 0.f, 1.f);
    if (b.z == BZ::Befreit) y.masse = std::max(0.f, y.masse - .02f);
    if (hatZiel() && b.z == BZ::Wanken) y.masse = std::max(0.f, y.masse - .05f);  // im K.O. ist aller Schnee ab
    if (hatZiel() && b.z == BZ::Rappelt && !b.panzer.neu) y.masse = .5f * std::min(1.f, float(b.t) / std::max(1.f, float(b.dauer)));
    yetiWolken();
    if (b.z != BZ::Angriff) y.rollt = false;
    g.dick = .45f + .65f * y.masse;
    if (!y.rollt)  // beim Gehen macht er einen Bogen um das Feuer
        for (auto& d : dinge)
            if (const float l = laenge(g.pos - d.pos), r = .6f + g.dick + SCHALE_R; d.art == DA::Feuerschale && l < r)
                g.pos = d.pos + (l > .02f ? norm(g.pos - d.pos) : V2{0, 1}) * r, imFeld(g.pos, .5f + g.dick);
    for (size_t k = 0; k < dinge.size(); k++) {
        auto& d = dinge[k];
        if (d.art != DA::Feuerschale || !d.nr) continue;
        if (b.z == BZ::Befreit) {
            if (b.t == 60) schaleAn(int(k));
            continue;
        }
        // Zuerst gehen sie von allein wieder an. Später nur noch auf Leicht, und dann langsam
        if (!b.phase || (stufe == Stufe::Leicht && takt % 2) || d.nr > KALT)
            if (--d.nr == 0) schaleAn(int(k));
    }
}
// Letzte Runde: Über einem Helden hängt eine Schneewolke mit einem dicken Zapfen und zieht ihm nach. Er führt sie über den Yeti
void Welt::yetiWolken() {
    auto& y = yeti;
    if (aufgabe() != ZS::Zapfen) {
        y.wolke = {};
        return;
    }
    const auto& g = ge[size_t(boss.teil[0])];
    for (size_t k = 0; k < (spielerzahl() > 2 ? 2u : 1u); k++) {
        auto& q = y.wolke[k];
        auto geht = [&](int i) { return sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase && !zielLaesst(i) && !(y.wolke[k ^ 1].da() && y.wolke[k ^ 1].wer == i); };
        if (q.t < 0) {
            q.t++;
            continue;
        }
        if (!q.t || (!q.bricht && !(sp[size_t(q.wer)].aktiv && sp[size_t(q.wer)].z != SZ::Blase))) {  // reihum
            int neu = -1;
            for (bool rege : {true, false})  // wer nur dasteht, kommt zuletzt dran
                for (int j = 1; j <= MAX_SPIELER && neu < 0; j++)
                    if (const int i = (std::max(q.wer, 0) + j) % MAX_SPIELER; geht(i) && (!rege || yetiRege(i))) neu = i;
            if (neu < 0) {
                q.t = 0;
                continue;
            }
            q.wer = neu;
            if (!q.t) q.pos = sp[size_t(neu)].pos + norm(sp[size_t(neu)].pos - g.pos) * 2.f;
        }
        q.t++;
        if (q.bricht) {  // hängt genau über ihm
            q.pos = g.pos;
            if (--q.bricht) continue;
            const int wer = q.wer;
            q.t = -50, y.masse = .3f, y.rollt = false;
            for (auto& f : gf)
                if (f.von >= 0) f.lebt = false;
            melde(EA::YetiZapfen, g.pos, float(wer));
            if (panzerAb(ZS::Zapfen, g.pos, wer) && panzerDa()) boss.folge = -1, boss.schritt = -1, bossSitzt(45);
            continue;
        }
        const V2 d = sp[size_t(q.wer)].pos - q.pos;
        q.pos = q.pos + norm(d) * std::min(laenge(d), 3.2f * DT);
        if (laenge(q.pos - g.pos) < g.dick + .55f)
            q.bricht = 26;
        else if (q.t >= 9 * TAKT) {  // zu lange gewartet: Er fällt, wo die Wolke gerade steht
            if (auto* f = gefahr(GF::Kreis, q.pos, q.pos, 1.3f, 0, std::max(ansagezeit(w.br.gross), 36), 1, bossWerte().schaden, -1)) f->zapfen = true;
            q.t = -50;
        }
    }
}
void Welt::yetiPustet() {  // zu Beginn der zweiten Hälfte
    for (auto& d : dinge)
        if (d.art == DA::Feuerschale) {
            if (!d.nr) melde(EA::YetiAus, d.pos);
            d.nr = KALT;
        }
    yeti.masse = 1;
}
// Mit Ziel jagt er am liebsten jemanden, der gerade mitspielt: Wer nur dasteht, kann ihn nirgends hinlocken
bool Welt::yetiRege(int i) const { return sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase && (sp[size_t(i)].computer || takt - sp[size_t(i)].regt < 5 * TAKT); }
void Welt::yetiJagt() {
    if (!zielFest() || boss.ziel < 0 || yetiRege(boss.ziel)) return;
    for (int j = 1; j < MAX_SPIELER; j++)
        if (const int i = (boss.ziel + j) % MAX_SPIELER; yetiRege(i)) return void(boss.ziel = i);
}
// Eine Runde als Kugel. Wahr: fertig oder geschmolzen
bool Welt::yetiRollt() {
    auto& b = boss;
    auto& y = yeti;
    auto& g = ge[b.teil[0]];
    const int st = int(stufe);
    if (b.t <= b.ansage) {  // rollt sich ein und zielt noch ein wenig nach
        if (b.t == 1) yetiJagt();
        if (b.t == 1 || b.t < b.ansage * 2 / 3)
            if (b.ziel >= 0) y.v = norm(sp[b.ziel].pos - g.pos);
        if (laenge(y.v) < .5f) y.v = {0, 1};
        g.blick = y.v;
        if (b.t == b.ansage) y.rollt = true, y.gerade = 0, y.getroffen = 0, melde(EA::YetiRollt, g.pos, y.masse);
        return false;
    }
    const float tempo[STUFEN] = {5.2f, 6.4f, 7.2f, 8.f}, lenkt[STUFEN] = {.012f, .017f, .022f, .027f};
    const int nun = b.t - b.ansage;
    y.masse = std::min(1.f, y.masse + .22f * DT);
    if (y.gerade > 0) y.gerade--;
    if (nun % 100 == 0) bossZiel(), yetiJagt();
    if (b.ziel >= 0 && sp[b.ziel].aktiv && !y.gerade) {
        const V2 will = norm(sp[b.ziel].pos - g.pos), quer{y.v.z, -y.v.x};
        if (punkt(will, y.v) < .99f) y.v = norm(y.v + quer * (punkt(will, quer) >= 0 ? lenkt[st] : -lenkt[st]));
    }
    // Mit Ziel muss ihn jemand hinlocken: Steht niemand am Feuer, macht er einen Bogen darum
    auto gelockt = [&](const Ding& d) {
        if (!zielFest() || d.nr) return true;
        for (auto& p : sp)
            if (p.aktiv && p.z != SZ::Blase && laenge(p.pos - d.pos) < std::array{4.5f, 3.6f, 3.f, 2.6f}[size_t(st)]) return true;
        return false;
    };
    for (auto& d : dinge) {
        if (d.art != DA::Feuerschale || gelockt(d)) continue;
        const V2 hin = d.pos - g.pos, quer{y.v.z, -y.v.x};
        const float neben = punkt(hin, quer);
        if (punkt(hin, y.v) > 0 && laenge(hin) < 5.5f && std::fabs(neben) < 1.4f + g.dick + SCHALE_R) y.v = norm(y.v + quer * (neben >= 0 ? -.07f : .07f)), y.gerade = std::max(y.gerade, 6);
    }
    const float v = tempo[st] * std::min(1.f, nun / 30.f) * (g.frost > 0 ? .6f : 1.f);
    const V2 vor = g.pos + y.v * (v * DT);
    V2 im = vor;
    imFeld(im, .5f + g.dick);
    const bool rx = im.x != vor.x, rz = im.z != vor.z;
    if (rx) y.v.x *= -1;
    if (rz) y.v.z *= -1;
    if ((rx || rz) && nun > 5 && takt - y.prall > 12)
        y.prall = takt, y.gerade = 14, melde(EA::BossPrallt, g.pos, .8f + y.masse);
    g.pos = im, g.blick = y.v, y.weg += v * DT;
    if (nun % 45 == 0) y.getroffen = 0;
    const float r = .5f + g.dick;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || p.z == SZ::Blase || (y.getroffen >> i & 1) || laenge(p.pos - g.pos) > r + .35f) continue;
        y.getroffen |= 1 << i;
        const V2 weg = norm(p.pos - g.pos);
        if (p.z == SZ::Schild && punkt(p.blick, weg) < -.1f) {  // der Schild lenkt ihn dorthin, wohin er zeigt
            p.geblockt++;
            y.v = p.blick, y.gerade = 70, y.prall = takt;
            gutschrift(i, 5);
            melde(EA::PerfekterBlock, p.pos + p.blick * .7f);
            continue;
        }
        schadeSpieler(i, bossWerte().schaden + 1, g.pos, -1);
        if (p.z != SZ::Rolle) p.schub = p.schub + weg * 8.f;
    }
    for (auto& d : dinge) {
        if (d.art != DA::Feuerschale || laenge(d.pos - g.pos) > r + SCHALE_R) continue;
        const V2 n = norm(g.pos - d.pos);
        if (d.nr || !gelockt(d)) {
            if (punkt(y.v, n) < 0) y.v = norm(y.v - n * (2 * punkt(y.v, n))), y.gerade = 14;
            g.pos = d.pos + n * (r + SCHALE_R);
            if (takt - y.prall > 12) y.prall = takt, melde(EA::BossPrallt, g.pos, .6f);
            continue;
        }
        // Zisch! Der ganze Schnee ist weg
        d.nr = KALT + (b.phase ? QUALMT : 0), d.auf = 0;
        y.masse = 0, y.rollt = false;
        g.dick = .45f;
        for (auto& f : gf)
            if (f.von >= 0) f.lebt = false;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && laenge(sp[i].pos - d.pos) < 5) gutschrift(i, 8);
        b.wanken = 0, b.folge = -1, b.lohn = true;
        melde(EA::YetiSchmilzt, d.pos);
        if (zielFest()) {
            if (panzerAb(ZS::Feuer, d.pos, b.ziel) && !panzerDa()) return true;
            bossSitzt(45);
            return true;
        }
        melde(EA::BossWankt, g.pos);
        bossZustand(BZ::Wanken, 240);
        return true;
    }
    if (nun < 270 + st * 45) return false;
    y.rollt = false, b.lohn = false;
    bossSitzt(w.br.luecke[st]);  // ganz schwindlig
    return true;
}
// 0 Kugelrollen, 1 Brummen mit Eiszapfen, 2 Patschehände, 3 Lawine (erst in der zweiten Hälfte)
bool Welt::brummelyeti() {
    auto& b = boss;
    auto& y = yeti;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe);
    auto& g = ge[nr];
    auto anvisiert = [&](int wer) { return wer >= 0 ? sp[wer].pos : feldMitte(); };
    if (b.angriff == 0) return yetiRollt();
    if (b.angriff == 1) {  // BRUMMMM! Danach fällt von oben herunter, was er losgerüttelt hat
        const int wellen = zielFest() ? 1 : 1 + (st > 0) + b.phase, je = std::max(ansagezeit(w.br.klein), 30);
        if (b.t == 1) {
            g.blick = norm(anvisiert(b.ziel) - g.pos);
            gefahr(GF::Faecher, g.pos, g.blick, 6.5f + g.dick, .5f, b.ansage, 1, schaden, nr);
        }
        if (b.t == b.ansage) {
            melde(EA::YetiBrummt, g.pos, 6.5f + g.dick, El::Kein, g.blick);
            for (auto& p : sp) {
                const V2 d = p.pos - g.pos;
                if (p.aktiv && p.z != SZ::Blase && p.z != SZ::Schild && laenge(d) < 7.5f + g.dick &&
                    punkt(norm(d), g.blick) > .5f)
                    p.schub = p.schub + norm(d) * 10.f;
            }
        }
        const int nun = b.t - b.ansage - 12;
        if (nun >= 0 && nun % (je + 8) == 0 && nun / (je + 8) < wellen)
            for (int i = 0, da = 0; i < MAX_SPIELER; i++) {
                if (!sp[i].aktiv || sp[i].z == SZ::Blase || da++ >= std::max(1, zugleich() + 1)) continue;
                const float dreh = zufall.f(0, 6.28f);
                for (int k = 0; k < (spielerzahl() > 2 ? 2 : 3); k++) {
                    V2 q = sp[i].pos;
                    if (k) q = q + V2{sinus(dreh + k * 2.4f), kosinus(dreh + k * 2.4f)} * 2.5f;
                    imFeld(q, .6f);
                    if (auto* f = gefahr(GF::Kreis, q, q, 1.15f, 0, je + k * 6, 1, schaden, -1)) f->zapfen = true;
                }
            }
        if (b.t < b.ansage + 12 + wellen * (je + 8) + 14) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 2) {  // links, rechts, und dann mit beiden zugleich
        const int je = b.schritt ? std::max(ansagezeit(w.br.klein), 30) + (b.schritt == 2 ? 14 : 0) : b.ansage;
        if (b.t == 1) {
            if (b.schritt) bossZiel();
            g.blick = norm(anvisiert(b.ziel) - g.pos);
            const float vor = std::clamp(laenge(anvisiert(b.ziel) - g.pos) - 2.2f - g.dick, 0.f, 2.4f);
            g.von = g.pos, g.nach = g.pos + g.blick * vor;
            imFeld(g.nach, .5f + g.dick);
            const V2 quer{g.blick.z, -g.blick.x}, vorn = g.nach + g.blick * (1.5f + g.dick);
            const float r = 1.35f + .35f * y.masse;
            for (int s : {-1, 1})
                if (b.schritt == 2 || (b.schritt == 0) == (s < 0))
                    gefahr(GF::Kreis, vorn + quer * (s * (b.schritt == 2 ? 1.4f : .55f)), g.nach, r, 0, je, 1, schaden,
                           nr);
            if (b.schritt == 2) gefahr(GF::Ring, vorn, vorn, 5.f + g.dick, 1.6f, je + 1, 34, schaden, nr);
        }
        const float f = std::min(1.f, b.t / std::max(1.f, je * .6f));
        g.pos = g.von + (g.nach - g.von) * f;
        if (b.t == je) melde(EA::YetiPatscht, g.pos + g.blick * (1.5f + g.dick), float(b.schritt));
        if (b.t < je + (b.schritt == 2 ? 36 : 10)) return false;
        if ((b.schritt += zielFest() ? 2 : 1) < 3) {  // mit Ziel gleich mit beiden
            b.t = 0;
            return false;
        }
        b.lohn = false;
        bossSitzt(w.br.luecke[st] * 11 / 10);  // die Hände stecken im Schnee
        return true;
    }
    // Lawine: rollt in breiten Bahnen vom Berg herab. Wo keine Schneewolke wartet, bleibt es frei
    const V2 m = feldMitte(), h = feldHalb();
    const int bahnen = std::clamp(int(h.x * 2 / 3.6f), 3, 12), wellen = st && !zielFest() ? 3 : 2, frei = st < 2 ? 3 - (st > 0) : 2,
              ansage = ansagezeit(w.br.ganz), je = ansage + 34;
    if (b.t == 1) y.sicher = -1;
    const int nun = b.t - 1;
    if (nun % je == 0 && nun / je < wellen) {
        const float breit = h.x * 2 / bahnen;
        // Von der letzten freien Bahn aus ist die nächste immer zu erreichen
        const int alt = y.sicher < 0 ? std::clamp(int((anvisiert(b.ziel).x - m.x + h.x) / breit), 0, bahnen - 1)
                                     : y.sicher;
        const int her = zufall.n() % 2 ? 1 : -1;
        int neu = alt + her * (1 + int(zufall.n() % 2));
        if (neu < 0 || neu >= bahnen) neu = alt - (neu - alt);
        y.sicher = std::clamp(neu, 0, bahnen - 1);
        uint32_t offen = 1u << y.sicher;
        for (int k = 1; k < frei; k++) offen |= 1u << (y.sicher + k * bahnen / frei) % bahnen;
        for (int k = 0; k < bahnen; k++) {
            if (offen >> k & 1) continue;
            const float x = m.x - h.x + (k + .5f) * breit;
            if (auto* f = gefahr(GF::Bahn, {x, m.z - h.z}, {x, m.z + h.z}, 1, breit * .5f - .12f, ansage, 26,
                                 schaden + 1, -1))
                f->schnee = true;
        }
        melde(EA::YetiStampft, g.pos, float(nun / je));
    }
    if (nun % je == ansage && nun / je < wellen) {
        melde(EA::YetiLawine, m);
        y.masse = std::min(1.f, y.masse + .2f);
    }
    if (nun < je * wellen) return false;
    b.schritt = -1;
    return true;
}
// Wer gerollt wird, weicht zur Seite aus. Der Gejagte stellt sich hinter ein Feuer
bool Welt::yetiComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    if (boss.art != BA::Brummelyeti || p.z == SZ::Blase || wellenPause > 0 || boss.z == BZ::Befreit) return false;
    const auto& g = ge[boss.teil[0]];
    const uint32_t h = uint32_t(takt / 50) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const bool wach = float((h >> 7) % 1000) / 1000 < .3f + .7f * koennen;
    const bool kugel = boss.z == BZ::Angriff && boss.angriff == 0;
    if (kugel && wach) {
        const V2 d = p.pos - g.pos;
        const float vorn = punkt(d, yeti.v), quer = d.x * yeti.v.z - d.z * yeti.v.x, r = 1.6f + g.dick;
        if (boss.ziel == i && (!hatZiel() || (aufgabe() == ZS::Feuer && !zielLaesst(i)))) {
            const Ding* feuer = nullptr;
            for (auto& o : dinge)
                if (o.art == DA::Feuerschale && !o.nr &&
                    (!feuer || laenge(o.pos - p.pos) < laenge(feuer->pos - p.pos)))
                    feuer = &o;
            if (feuer) {
                const V2 dort = feuer->pos + norm(feuer->pos - g.pos) * 1.7f;
                if (laenge(dort - p.pos) > .4f) e.weg = norm(dort - p.pos), e.eilig = true;
                if (vorn > 0 && vorn < 2.4f && std::fabs(quer) < r) e.sprung = !p.vorher.sprung;
                return true;
            }
        }
        if (vorn > -.5f && vorn < 6 && std::fabs(quer) < r) {
            const float s = quer >= 0 ? 1.f : -1.f;
            e.weg = norm(V2{yeti.v.z, -yeti.v.x} * s + norm(feldMitte() - p.pos) * .35f), e.eilig = true;
            if (vorn < 2.2f && koennen > .4f) e.sprung = !p.vorher.sprung;
            return true;
        }
    }
    if (hatZiel() && (aufgabe() != ZS::Feuer || zielLaesst(i))) return false;
    int an = -1;
    for (size_t k = 0; k < dinge.size(); k++)
        if (schaleFrei(dinge[k]) && (an < 0 || laenge(dinge[k].pos - p.pos) < laenge(dinge[size_t(an)].pos - p.pos)))
            an = int(k);
    if (an < 0 || boss.z == BZ::Wanken) return false;
    int wer = -1;  // einer kümmert sich um das Feuer
    for (int k = 0; k < MAX_SPIELER; k++)
        if (sp[k].aktiv && sp[k].z != SZ::Blase && (!hatZiel() || sp[k].computer) &&
            (wer < 0 || laenge(sp[k].pos - dinge[size_t(an)].pos) < laenge(sp[wer].pos - dinge[size_t(an)].pos)))
            wer = k;
    int brennt = 0;
    for (auto& d : dinge) brennt += d.art == DA::Feuerschale && !d.nr;
    if (wer != i || brennt >= 2 || (h >> 17) % 100 > 30 + 60 * koennen) return false;
    if (dingBei(i) == an)
        e.sprung = p.oeffnet >= 0 || takt % 8 < 4;
    else
        e.weg = norm(dinge[size_t(an)].pos - p.pos);
    return true;
}
}  // namespace sim
