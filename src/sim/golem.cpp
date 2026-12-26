// 5-4 Die Kanonengolems: drei Würfel mit einer Kanone als Nase und einer gemeinsamen Lebensleiste. Vorn ist das Rohr dick, von der Seite und
// von hinten sind sie weich. Ihre Kugeln bleiben mit brennender Zündschnur liegen, und jeder Schlag schickt sie zurück: Der Getroffene fällt um.
// In der zweiten Hälfte stapeln sie sich zum Turm. Der schießt rundum in Ringen, bis er so wackelt, dass alle drei herunterpurzeln
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float VORN[STUFEN] = {.5f, .4f, .34f, .3f}, KUGEL_TEMPO = 11, HEIM_TEMPO = 15, ABSTAND = 2.5f;
constexpr int BRENNT[STUFEN] = {int(4.6f * TAKT), int(3.6f * TAKT), int(3 * TAKT), int(2.6f * TAKT)}, LIEGT[STUFEN] = {230, 190, 165, 150};
constexpr float ZURUECK[STUFEN] = {.06f, .045f, .04f, .035f};  // so viel vom ganzen Leben kostet eine zurückgeschickte Kugel
constexpr int RINGE[STUFEN] = {2, 3, 4, 5};
void Welt::golemStarten() {
    golem = Golems{};
    const V2 m = feldMitte();
    for (int k = 1; k < 3; k++) boss.teil[size_t(k)] = teil(m + V2{k == 1 ? -3.4f : 3.4f, -feldHalb().z * .3f + 1.4f}, bossWerte().dick);
}
bool Welt::golemWach(int k) const { return boss.teil[size_t(k)] >= 0 && !golem.liegt[size_t(k)]; }
void Welt::golemKugel(int k, V2 bis) {  // Golem k schießt, die Kugel rollt bis dorthin und bleibt liegen
    for (auto& q : golem.kugel) {
        if (q.z) continue;
        const V2 ab = ge[size_t(boss.teil[size_t(k)])].pos;
        q = GoKugel{};
        q.z = 1, q.von = ab, q.nach = bis, q.o = ab, q.golem = k, q.brennt = BRENNT[int(stufe)] + int(zufall.n() % 40);
        return;
    }
}
void Welt::golemFaellt(int k, int held) {
    auto& s = golem;
    s.liegt[size_t(k)] = LIEGT[int(stufe)], s.hoch[size_t(k)] = 0, s.springt[size_t(k)] = 0;
    for (auto& f : gf)
        if (f.lebt && f.von == boss.teil[size_t(k)]) f.lebt = false;
    melde(EA::GoFaellt, ge[size_t(boss.teil[size_t(k)])].pos, float(held), El::Kein, {float(k), 0});
}
// Der Turm kippt: alle drei liegen, die große Lücke
void Welt::golemKippt(int held) {
    auto& b = boss;
    auto& s = golem;
    const V2 m = ge[size_t(b.teil[0])].pos;
    s.turm = 0, s.wackel = 0;
    const float dreh = zufall.f(0, 6.283f);
    for (int k = 0; k < 3; k++) {
        auto& g = ge[size_t(b.teil[size_t(k)])];
        g.pos = m + V2{std::sin(dreh + float(k) * 2.094f), std::cos(dreh + float(k) * 2.094f)} * 2.3f;
        imFeld(g.pos, .5f + g.dick);
        s.hoch[size_t(k)] = 0;
    }
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    melde(EA::GoKippt, m, float(held)), melde(EA::BossWankt, m);
    b.wanken = 0, b.folge = -1, b.lohn = true;
    bossZustand(BZ::Wanken, w.br.wanken);
    for (int& l : s.liegt) l = w.br.wanken;
}
// Läuft immer mit: Kugeln, wer liegt, und die zwei, die gerade nicht an der Reihe sind
void Welt::golemTakt() {
    auto& b = boss;
    auto& s = golem;
    const int st = int(stufe);
    if (b.z == BZ::Befreit) {
        s.kugel = {}, s.liegt = {}, s.turm = 0, s.hoch = {};
        return;
    }
    if (b.z == BZ::Wandel) {
        s.kugel = {}, s.liegt = {};
        if (b.t == 90) melde(EA::GoWuetend, feldMitte());
    }
    if (b.z != BZ::Angriff && s.turm) s.turm = 0;
    for (size_t k = 0; k < 3; k++) {
        if (s.liegt[k] && --s.liegt[k] == 0) melde(EA::GoAuf, ge[size_t(b.teil[k])].pos, float(k));
        if (s.liegt[k]) ge[size_t(b.teil[k])].z = GZ::Betaeubt;
        if (!s.turm && b.z != BZ::Angriff) s.hoch[k] = std::max(0.f, s.hoch[k] - 7 * DT);
    }
    if (b.z == BZ::Laeuft && b.t == 1)  // reihum tritt einer vor
        for (int v = 0; v < 3; v++)
            if (b.krone = (b.krone + 1) % 3; golemWach(b.krone)) break;
    // Die anderen wackeln auf ihren Platz im Dreieck
    if (b.z == BZ::Laeuft || b.z == BZ::Luecke)
        for (int k = 0; k < 3; k++) {
            if (!golemWach(k) || (k == b.krone && b.z == BZ::Laeuft)) continue;
            auto& g = ge[size_t(b.teil[size_t(k)])];
            const float dreh = float(k) * 2.094f + float(takt) * .0022f;
            const V2 d = feldMitte() + V2{std::sin(dreh) * feldHalb().x * .42f, std::cos(dreh) * feldHalb().z * .42f} - g.pos;
            if (laenge(d) > .3f) g.pos = g.pos + norm(d) * (bossWerte().tempo * .8f * w.stufe[st].tempo * (g.frost > 0 ? .5f : 1.f) * DT);
            int nah = -1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && sp[i].z != SZ::Blase && !versteckt(i) && (nah < 0 || laenge(sp[i].pos - g.pos) < laenge(sp[nah].pos - g.pos))) nah = i;
            if (nah >= 0) g.blick = norm(g.blick + norm(sp[nah].pos - g.pos) * .05f);
        }
    if (!s.turm && b.z != BZ::Auftritt)
        for (int k = 0; k < 3; k++)
            for (int l = k + 1; l < 3; l++) {
                auto &x = ge[size_t(b.teil[size_t(k)])], &y = ge[size_t(b.teil[size_t(l)])];
                const V2 d = y.pos - x.pos;
                if (const float weit = laenge(d); weit < ABSTAND && s.hoch[size_t(k)] < .5f && s.hoch[size_t(l)] < .5f) {
                    const V2 n = weit > .01f ? norm(d) : V2{1, 0};
                    x.pos = x.pos - n * ((ABSTAND - weit) * .12f), y.pos = y.pos + n * ((ABSTAND - weit) * .12f);
                    imFeld(x.pos, .5f + x.dick), imFeld(y.pos, .5f + y.dick);
                }
            }
    // Kugeln
    const int knall = std::max(ansagezeit(w.br.klein), 30);
    for (auto& q : s.kugel) {
        if (!q.z) continue;
        q.t++;
        if (q.z == 3) {  // fliegt zurück
            const auto& g = ge[size_t(b.teil[size_t(q.golem)])];
            const V2 d = g.pos - q.o;
            q.o = q.o + norm(d) * std::min(laenge(d), HEIM_TEMPO * DT);
            if (laenge(d) > .9f + g.dick) continue;
            const int held = q.held, k = q.golem;
            q = GoKugel{};
            gutschrift(held, 8), teamPunkte += 1;
            melde(EA::GoTrifft, g.pos, float(held), El::Kein, {float(k), 0});
            const int kostet = std::max(1, int(float(b.maxLeben) * ZURUECK[st]));
            if (s.turm) {
                s.wackel += .45f;
                if (s.wackel >= 1) golemKippt(held);
            } else
                golemFaellt(k, held);
            const auto davor = b.z;
            bossTreffer(kostet);
            if (b.z != davor && (b.z == BZ::Wandel || b.z == BZ::Befreit)) return;
            continue;
        }
        if (q.z == 1) {
            const float weit = laenge(q.nach - q.von), f = weit > .1f ? std::min(1.f, float(q.t) * KUGEL_TEMPO * DT / weit) : 1.f;
            q.o = q.von + (q.nach - q.von) * f;
            if (f >= 1) q.z = 2, q.t = 0, melde(EA::GoBleibt, q.o);
            continue;
        }
        if (q.t == q.brennt - knall) gefahr(GF::Kreis, q.o, q.o, 1.5f, 0, knall, 1, 1, -1);
        if (q.t >= q.brennt) {
            melde(EA::GoKnall, q.o);
            q = GoKugel{};
            continue;
        }
        int wer = -1;
        V2 hin;
        for (int i = 0; i < MAX_SPIELER && wer < 0; i++) {
            const auto& p = sp[i];
            const V2 d = q.o - p.pos;
            if (!p.aktiv || p.z == SZ::Blase || laenge(d) > (p.held == Held::Ritter || p.held == Held::Schnitzer ? 2.3f : 2.f)) continue;
            const bool haut = (p.z == SZ::Angriff || p.z == SZ::Stampf) && p.t < 16 && (laenge(d) < .9f || punkt(norm(d), p.blick) > -.1f);
            if (haut) wer = i, hin = p.blick;
        }
        for (auto& f : gs)  // ein Pfeil oder Zauber genügt auch
            if (wer < 0 && f.lebt && laenge(f.pos - q.o) < .95f) wer = f.besitzer, hin = norm(f.v), f.lebt = f.durch > 0;
        if (wer < 0) continue;
        int wen = -1;
        float gut = -1e9f;
        for (int k = 0; k < 3; k++) {  // der in Schlagrichtung, sonst der Nächste. Wer schon liegt, zuletzt
            const V2 d = ge[size_t(b.teil[size_t(k)])].pos - q.o;
            const float note = punkt(norm(d), hin) * 6 - laenge(d) * .35f - (s.liegt[size_t(k)] ? 8.f : 0.f);
            if (note > gut) gut = note, wen = k;
        }
        for (auto& f : gf)
            if (f.lebt && f.von < 0 && f.form == GF::Kreis && laenge(f.pos - q.o) < .1f) f.lebt = false;
        q.z = 3, q.t = 0, q.held = wer, q.golem = wen;
        gutschrift(wer, 3);
        melde(EA::GoZurueck, q.o, float(wer));
    }
}
// Ein Treffer auf einen der drei. Wahr: kostet kein Leben
bool Welt::golemTreffer(int i, int held, V2 richtung, Ha art, float& f) {
    if (boss.art != BA::Kanonengolems) return false;
    auto& s = golem;
    auto& g = ge[size_t(i)];
    if (boss.z == BZ::Wanken) return false;
    if (s.turm) {
        if (art == Ha::Neben || s.turm < 2) return false;
        const float teilt = .5f + .5f * float(spielerzahl());
        s.wackel += .055f / teilt;
        if (s.wackel < 1) return false;
        golemKippt(held);
        return false;
    }
    for (size_t k = 0; k < 3; k++)
        if (boss.teil[k] == i && s.liegt[k]) return false;
    if (punkt(norm(richtung), g.blick) < -.55f) {
        f *= VORN[int(stufe)];
        if (art != Ha::Neben && g.blitz <= 0) melde(EA::GoKling, g.pos + g.blick * (.7f + g.dick), float(held));
    }
    return false;
}
// 0 Kreuzfeuer, 1 Hopser, 2 Der Turm (erst in der zweiten Hälfte)
bool Welt::kanonengolems() {
    auto& b = boss;
    auto& s = golem;
    const int schaden = bossWerte().schaden, st = int(stufe), klein = std::max(ansagezeit(w.br.klein), 28);
    auto wohin = [&](V2 von, int wer) {  // Bahn und Ruheort: ein Stück hinter dem Ziel
        V2 d = (wer >= 0 ? sp[wer].pos : feldMitte()) - von;
        if (laenge(d) < .6f) d = {0, 1};
        const V2 r = norm(d), ende = rand(von, r, 1.6f);
        const float weit = std::clamp(laenge(d) + 1.6f, 4.f, 11.f);
        return laenge(ende - von) < weit ? ende : von + r * weit;
    };
    if (b.angriff == 0) {
        const int je = klein * (b.phase ? 4 : 6) / 10, salven = b.phase && st > 0 ? 2 : 1;
        int noch = 0;
        for (int v = 0; v < salven; v++)
            for (int k = 0; k < 3; k++) {
                const int nr = (b.krone + k) % 3, ab = 1 + k * je + v * (b.ansage + 3 * je), schuss = ab + b.ansage * (v ? 8 : 10) / 10;
                auto& g = ge[size_t(b.teil[size_t(nr)])];
                if (b.t <= schuss + 26) noch++;
                if (!golemWach(nr)) continue;
                if (b.t == ab) {
                    const int wer = bossZiel();
                    s.ziel[size_t(nr)] = wohin(g.pos, wer), g.blick = norm(s.ziel[size_t(nr)] - g.pos), s.laedt[size_t(nr)] = schuss - ab;
                    const int flug = std::max(6, int(laenge(s.ziel[size_t(nr)] - g.pos) / (KUGEL_TEMPO * DT)));
                    gefahr(GF::Bahn, g.pos + g.blick * (.6f + g.dick), s.ziel[size_t(nr)], 1, .62f, schuss - ab, flug, schaden, b.teil[size_t(nr)]);
                    melde(EA::GoZielt, g.pos, float(nr));
                }
                if (b.t > ab && b.t < schuss) s.laedt[size_t(nr)] = schuss - b.t;
                if (b.t == schuss) {
                    s.laedt[size_t(nr)] = 0, s.stoss[size_t(nr)] = takt;
                    golemKugel(nr, s.ziel[size_t(nr)]);
                    melde(EA::GoSchuss, g.pos + g.blick * (1.f + g.dick), float(nr), El::Kein, g.blick);
                }
            }
        if (noch) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 1) {  // alle drei hüpfen gegeneinander versetzt, jeder zu einem anderen
        const int flug = 30, je = 16, ansage = std::max(b.ansage, flug + 8), spruenge = st > 0 ? 2 : 1, takte = ansage + 2 * je + 26;
        const int v = (b.t - 1) / takte, t = (b.t - 1) % takte + 1;
        if (v >= spruenge) {
            for (float& h : s.hoch) h = 0;
            b.schritt = -1;
            return true;
        }
        for (int k = 0; k < 3; k++) {
            const int nr = (b.krone + k) % 3, hier = t - k * je;
            auto& g = ge[size_t(b.teil[size_t(nr)])];
            if (!golemWach(nr)) continue;
            if (hier == 1) {
                const int wer = bossZiel();
                const V2 d = (wer >= 0 ? sp[wer].pos : feldMitte()) - g.pos;
                g.von = g.pos, g.nach = g.pos + norm(d) * std::min(laenge(d), 5.5f);
                imFeld(g.nach, .6f + g.dick);
                for (int l = 0; l < k; l++)  // nicht aufeinander
                    if (const V2 o = ge[size_t(b.teil[size_t((b.krone + l) % 3)])].nach, q = g.nach - o; laenge(q) < ABSTAND) g.nach = o + (laenge(q) > .1f ? norm(q) : V2{float(k) - 1.5f, .3f}) * ABSTAND, imFeld(g.nach, .6f + g.dick);
                g.blick = norm(d);
                s.springt[size_t(nr)] = 1;
                gefahr(GF::Kreis, g.nach, g.nach, 1.35f + g.dick, 0, ansage, 1, schaden, b.teil[size_t(nr)]);
            }
            if (!s.springt[size_t(nr)]) continue;
            const float f = std::clamp(float(hier - ansage + flug) / float(flug), 0.f, 1.f);
            g.pos = g.von + (g.nach - g.von) * f, s.hoch[size_t(nr)] = 11 * f * (1 - f);
            if (hier == ansage) s.springt[size_t(nr)] = 0, s.hoch[size_t(nr)] = 0, melde(EA::GoRumst, g.pos, float(nr));
        }
        return false;
    }
    // Der Turm: Sie springen aufeinander, dann kommen Ringe zum Drüberhüpfen, dazwischen eine Kugel zum Zurückschlagen
    auto& unten = ge[size_t(b.teil[0])];
    const int stapeln = 70, je = std::max(b.ansage + 34, 84), ringe = RINGE[st];
    if (b.t == 1) {
        s.turm = 1, s.wackel = 0, s.liegt = {};
        const V2 m = feldMitte();
        for (int k = 0; k < 3; k++) {
            auto& g = ge[size_t(b.teil[size_t(k)])];
            g.z = GZ::Pause, g.von = g.pos, g.nach = k ? unten.nach : unten.pos + (m - unten.pos) * .6f;
        }
        melde(EA::GoTurm, unten.nach);
    }
    if (b.t <= stapeln) {
        for (int k = 0; k < 3; k++) {
            auto& g = ge[size_t(b.teil[size_t(k)])];
            const float f = std::clamp(float(b.t - k * 16) / 34.f, 0.f, 1.f);
            g.pos = g.von + (g.nach - g.von) * f, g.blick = {0, 1};
            s.hoch[size_t(k)] = GO_HOCH * float(k) * f + 9 * f * (1 - f);
        }
        if (b.t == stapeln) s.turm = 2, s.dreh = 0;
        return false;
    }
    const int t = b.t - stapeln, v = (t - 1) / je, hier = (t - 1) % je + 1;
    s.dreh += .02f + .006f * float(st);
    for (int k = 0; k < 3; k++) {
        auto& g = ge[size_t(b.teil[size_t(k)])];
        const float a = s.dreh * (k == 1 ? -1.f : 1.f) + float(k) * 2.1f;
        g.pos = g.nach, g.blick = {std::sin(a), std::cos(a)}, s.hoch[size_t(k)] = GO_HOCH * float(k);
    }
    s.wackel = std::max(0.f, s.wackel - .0004f);
    if (v >= ringe) {
        for (int k = 0; k < 3; k++) ge[size_t(b.teil[size_t(k)])].pos = ge[size_t(b.teil[size_t(k)])].pos + V2{float(k - 1) * .4f, .1f * float(k)};
        s.turm = 0, b.schritt = -1;
        return true;
    }
    if (hier == 1) gefahr(GF::Ring, unten.pos, unten.pos, 6.5f + .4f * float(st), 1.1f, b.ansage, 46 - 3 * st, schaden, b.teil[0]);
    if (hier == b.ansage) melde(EA::GoRing, unten.pos, 6.5f), s.stoss = {takt, takt, takt};
    if (hier == b.ansage + 20) {
        const int oben = 2, wer = bossZiel();
        s.ziel[oben] = wohin(unten.pos, wer);
        golemKugel(oben, s.ziel[oben]);  // die kullert nur, weh tut sie erst beim Knall
        melde(EA::GoSchuss, unten.pos, float(oben), El::Kein, norm(s.ziel[oben] - unten.pos));
    }
    return false;
}
// Liegt eine Kugel in der Nähe, schlägt der Nächste sie zurück. Beim Turm hüpfen alle über die Ringe
bool Welt::golemComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    if (boss.art != BA::Kanonengolems || !bossKampf() || p.z == SZ::Blase || wellenPause > 0 || boss.z == BZ::Befreit) return false;
    const auto& s = golem;
    const uint32_t h = uint32_t(takt / 45) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const float wurf = float((h >> 7) % 1000) / 1000;
    for (auto& f : gf)
        if (f.lebt && f.form == GF::Ring && f.wirkt() && wurf < .35f + .6f * koennen)
            if (const float d = laenge(p.pos - f.pos) - f.ring(); d > .5f && d < 1.45f) return e.hoch = true, true;
    if (wurf > .25f + .7f * koennen) return false;
    const GoKugel* hin = nullptr;
    for (auto& q : s.kugel) {
        if (q.z != 2 || q.brennt - q.t < 40) continue;
        const float d = laenge(q.o - p.pos);
        bool naeher = false;
        for (int k = 0; k < MAX_SPIELER; k++) naeher |= k != i && sp[k].aktiv && sp[k].z != SZ::Blase && laenge(sp[k].pos - q.o) + (k < i ? 0.f : .01f) < d;
        if (!naeher && d < 8 && (!hin || d < laenge(hin->o - p.pos))) hin = &q;
    }
    if (!hin) return false;
    const V2 d = hin->o - p.pos;
    if (laenge(d) > 1.6f) return e.weg = norm(d), true;
    e.weg = norm(d) * .2f, e.ziel = norm(d), e.angriff = (takt + i * 3) % 14 < 5;
    return true;
}
}  // namespace sim
