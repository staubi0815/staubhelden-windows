// 3-3 Der Wichtelturm: neun Wichte übereinander. Sie werfen im Schachbrett, kippen um wie ein Baum und tanzen
// Polonaise. Die Schneekugel vom Weg rollt auch hier und wirft sie am besten um
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float TANZ = 6.f, KIPP_LANG = 8.5f, KIPP_BREIT = .95f, SCHACH = 4.2f;
constexpr int TANZ_ZEIT = 280;
// So viele Wichte stehen noch übereinander: Bei jedem Treffer springen welche befreit davon
int Welt::turmHoch() const {
    const float v = float(boss.leben) / std::max(1, boss.maxLeben);
    return boss.phase ? 3 + int(std::ceil(std::clamp(v * 2, 0.f, 1.f) * 2))
                      : 5 + int(std::ceil(std::clamp(v * 2 - 1, 0.f, 1.f) * 4));
}
void Welt::turmTeilen() {
    auto& b = boss;
    auto& g = ge[b.teil[0]];
    const V2 m = g.pos;
    g.dick = .35f;
    b.teil[1] = teil(m + V2{2, 0}, g.dick);
    b.krone = 0;
    if (b.teil[1] < 0) return;
    ge[b.teil[1]].z = g.z, ge[b.teil[1]].dauer = g.dauer;
    g.pos = m - V2{2, 0};
    imFeld(g.pos, .5f + g.dick), imFeld(ge[b.teil[1]].pos, .5f + g.dick);
    melde(EA::TurmTeilt, m);
}
// Umgeworfen, weil jemand mitgedacht hat
void Welt::turmLohn(V2 wo, int wer) {
    turm.laeuft = false, turm.kippt.fill({});
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    if (zielFest()) {  // ein Stück ist weg, der Angriff vorbei
        panzerAb(ZS::Schneekugel, wo, wer);
        if (boss.z != BZ::Wanken) bossSitzt(60);
        return;
    }
    gutschrift(wer, 10);
    boss.wanken = 0, boss.folge = -1, boss.lohn = true;
    melde(EA::BossWankt, wo);
    bossZustand(BZ::Wanken, 230);
}
// Abenteuer: Die Kugel liegt nah bei den Helden, damit sie sie gleich sehen, aber nie dicht am Turm oder an einem Fels
V2 Welt::turmPlatz() const {
    V2 m;
    int n = 0;
    for (auto& p : sp)
        if (p.aktiv && p.z != SZ::Blase) m = m + p.pos, n++;
    m = n ? m * (1.f / float(n)) : feldMitte();
    V2 best = feldMitte();
    float gut = -1e6f;
    for (int k = 0; k < 24; k++) {
        const float w = float(k % 12) * .5236f;
        V2 o = m + V2{sinus(w), kosinus(w) * .75f} * (k < 12 ? 4.2f : 6.f);
        imFeld(o, 1.8f);
        float nah = 99;
        for (int t : boss.teil)
            if (t >= 0) nah = std::min(nah, laenge(ge[size_t(t)].pos - o));
        for (auto& d : dinge)
            if (d.art == DA::Eisfels) nah = std::min(nah, laenge(d.pos - o) * 1.3f);
        const float wert = std::min(nah, 4.5f) * 3 - laenge(o - m) * .5f - std::max(0.f, o.z - m.z) * .4f;  // weiter unten verdeckt sie die Leiste
        if (wert > gut) gut = wert, best = o;
    }
    return best;
}
// Läuft immer mit: Kugel gegen Turm, neue Kugel, liegende Türme
void Welt::turmTakt() {
    auto& b = boss;
    auto& k = roll;
    auto& t = turm;
    if (b.z != BZ::Angriff) t.laeuft = false;
    if (b.z != BZ::Angriff && b.z != BZ::Wanken && b.z != BZ::Luecke) t.kippt.fill({});
    if (b.z == BZ::Befreit) return k.klebt.fill(0), void(k.da = false);
    if (k.weg) {
        if (++k.weg < 60 || --t.neu > 0) return;
        V2 best = feldMitte();
        float weit = -1;
        for (float x : {-.6f, .6f})
            for (float z : {-.45f, .45f}) {
                const V2 o = feldMitte() + V2{feldHalb().x * x, feldHalb().z * z};
                float nah = 99;
                for (int n : b.teil)
                    if (n >= 0) nah = std::min(nah, laenge(ge[n].pos - o));
                for (auto& d : dinge)
                    if (d.art == DA::Eisfels) nah = std::min(nah, laenge(d.pos - o) * 2);
                if (nah > weit) weit = nah, best = o;
            }
        rollNeu(zielFest() ? turmPlatz() : best, RO_KLEIN);
        for (int i = 0; i < MAX_SPIELER; i++) rollRand(sp[i].pos, .5f);
        return;
    }
    if (!k.da || b.luft || b.z == BZ::Auftritt || b.z == BZ::Wandel) return;
    for (int n = 0; n < 2; n++) {
        const int nr = b.teil[n];
        if (nr < 0) continue;
        auto& g = ge[nr];
        const V2 d = g.pos - k.pos;
        if (laenge(d) > k.r + .55f + g.dick) continue;
        const V2 r = laenge(d) > .02f ? norm(d) : V2{1, 0};
        const float v = punkt(k.v, r);
        const bool steht = zielFest() && b.z != BZ::Wanken;
        if (v >= 1.5f && steht && k.r < turmKugel()) {  // zu klein: Sie prallt ab, zurück in den Schnee
            k.pos = g.pos - r * (k.r + .6f + g.dick);
            imFeld(k.pos, k.r);
            k.v = r * -6.5f + V2{r.z, -r.x} * (g.pos.z > feldMitte().z == r.x > 0 ? 2.5f : -2.5f);
            melde(EA::RollKlein, k.pos, turmKugel() - k.r);
            melde(EA::PanzerKling, g.pos, -1, El::Kein, r);
            return;
        }
        if (v < 1.5f || (steht && aufgabe() != ZS::Schneekugel)) {
            k.pos = g.pos - r * (k.r + .55f + g.dick);
            imFeld(k.pos, k.r);
            continue;
        }
        int wer = -1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (k.schiebt >> i & 1) wer = i, gutschrift(i, 6);
        const float um = .07f + .09f * (k.r - RO_KLEIN);
        const V2 wo = k.pos;
        melde(EA::RollTurm, wo, k.r);
        k.weg = 1, k.v = {}, t.neu = 110;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (k.klebt[i] > 0) k.klebt[i] = 1;
        if (steht) return turmLohn(wo, wer);
        const BZ vorher = b.z;
        const int phase = b.phase;
        bossTreffer(std::max(2, int(b.maxLeben * um)));
        if (b.phase == phase && b.z != BZ::Befreit && vorher != BZ::Wanken && k.r > RO_KLEIN + .1f) turmLohn(wo, wer);
        return;
    }
}
// Einer führt an, alle anderen laufen in seiner Spur. Wahr: Sie sind irgendwo dagegengelaufen
bool Welt::turmZug(int nr) {
    auto& z = turm.zug[nr];
    auto& g = ge[boss.teil[nr]];
    V2 dort = feldMitte();
    float nah = 1e9f;
    for (int i = 0; i < MAX_SPIELER; i++)  // jeder Zug nimmt sich einen anderen vor
        if (sp[i].aktiv && sp[i].z != SZ::Blase)
            if (const float l = laenge(sp[i].pos - g.pos) + ((i + nr) % 2 ? 3.f : 0.f); l < nah)
                nah = l, dort = sp[i].pos;
    const V2 will = norm(dort - g.pos), quer{z.vor.z, -z.vor.x};
    const float dreh[STUFEN] = {.018f, .026f, .031f, .036f},
                d = punkt(will, quer) >= 0 ? dreh[int(stufe)] : -dreh[int(stufe)];
    if (punkt(will, z.vor) < .985f) z.vor = norm(z.vor + quer * d);
    const float v = TANZ * w.stufe[int(stufe)].tempo * std::min(1.f, float(boss.t - boss.ansage) / 40);
    const V2 vor = g.pos + z.vor * (v * DT);
    V2 im = vor;
    imFeld(im, .6f + g.dick);
    if (im.x != vor.x) z.vor.x *= -1;
    if (im.z != vor.z) z.vor.z *= -1;
    g.pos = im, g.blick = z.vor;
    while (z.spur.empty() || laenge(g.pos - z.spur.back()) >= .1f)
        z.spur.push_back(z.spur.empty() ? g.pos : z.spur.back() + norm(g.pos - z.spur.back()) * .1f);
    if (z.spur.size() > 400) z.spur.erase(z.spur.begin(), z.spur.begin() + 200);
    if (boss.t % 50 == 0) z.getroffen = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        for (int k = 0; k < z.glieder && !(z.getroffen >> i & 1); k++)
            if (sp[i].aktiv && laenge(sp[i].pos - z.glied(k)) < .85f) {
                z.getroffen |= 1 << i;
                schadeSpieler(i, bossWerte().schaden, z.glied(k), -1);
            }
    for (auto& o : dinge)
        if ((o.art == DA::Eisfels || o.art == DA::Schneehaufen) && laenge(o.pos - g.pos) < 1.75f + g.dick) return true;
    return false;
}
// 0 Schachbrett, 1 Baum fällt, 2 Polonaise, 3 (zu zweit) Hin und Her
bool Welt::wichtelturm() {
    auto& b = boss;
    auto& t = turm;
    const int schaden = bossWerte().schaden;
    const bool zwei = b.teil[1] >= 0;
    auto anvisiert = [&](int wer) { return wer >= 0 ? sp[wer].pos : feldMitte(); };
    if (b.angriff == 0) {  // Schneebälle auf jedes zweite Feld, dann auf die anderen. Die Lücken wandern
        const int je = b.ansage * 9 / 10, wie = b.phase && stufe > Stufe::Leicht ? 3 : 2;
        const V2 m = feldMitte(), h = feldHalb();
        for (int n = 0; n < wie; n++) {
            if (b.t != 1 + n * je) continue;
            if (n == 0) b.nach = {zufall.f(-1, 1), float(zufall.n() % 2)};
            const int nx = int(h.x * 2 / SCHACH), nz = int(h.z * 2 / SCHACH);
            for (int x = 0; x < nx; x++)
                for (int z = 0; z < nz; z++) {
                    if ((x + z + n + int(b.nach.z)) % 2) continue;
                    const V2 o = m + V2{(x - (nx - 1) * .5f) * SCHACH + b.nach.x, (z - (nz - 1) * .5f) * SCHACH};
                    const int wer = b.teil[zwei ? (x + z) / 2 % 2 : 0];
                    if (auto* f =
                            gefahr(GF::Kreis, o, ge[wer].pos, 1.75f, 0, b.ansage + (x + z) % 4 * 2, 1, schaden, -1))
                        f->schnee = true;
                }
            melde(EA::Schneeball, ge[b.teil[0]].pos, 0, El::Kein, m);
        }
        return b.t > b.ansage + (wie - 1) * je + 24;
    }
    if (b.angriff == 1) {  // „Baum fällt!" Danach liegen alle da
        if (b.t == 1)
            for (int n = 0; n < (zwei ? 2 : 1); n++) {
                auto& g = ge[b.teil[n]];
                const int wer = n && spielerzahl() > 1 ? bossZiel() : b.ziel;
                g.blick = norm(anvisiert(wer) - g.pos);
                const float lang = std::min(KIPP_LANG * (zwei ? .75f : 1.f), laenge(rand(g.pos, g.blick, .3f) - g.pos));
                t.kippt[n] = g.pos + g.blick * std::max(3.f, lang);
                gefahr(GF::Bahn, g.pos, t.kippt[n], 1, KIPP_BREIT, b.ansage + n * 14, 1, schaden + 1, b.teil[n]);
            }
        if (b.t == b.ansage) melde(EA::TurmKippt, ge[b.teil[0]].pos, 1, El::Kein, t.kippt[0]);
        if (zwei && b.t == b.ansage + 14) melde(EA::TurmKippt, ge[b.teil[1]].pos, 1, El::Kein, t.kippt[1]);
        if (b.t < b.ansage + (zwei ? 20 : 8)) return false;
        b.lohn = false;
        bossSitzt(w.br.luecke[int(stufe)] * 5 / 4);
        return true;
    }
    if (b.angriff == 2) {
        if (b.t == 1)
            for (int n = 0; n < 2; n++) {
                auto& z = t.zug[n];
                z = {};
                z.glieder = n && !zwei ? 0 : turmHoch();
                if (z.glieder) z.vor = norm(anvisiert(b.ziel) - ge[b.teil[n]].pos);
            }
        if (b.t < b.ansage) return false;
        if (b.t == b.ansage) t.laeuft = true, melde(EA::TurmTanz, ge[b.teil[0]].pos);
        for (int n = 0; n < (zwei ? 2 : 1); n++)
            if (turmZug(n)) return turmLohn(ge[b.teil[n]].pos, b.ziel), true;
        if (b.t < b.ansage + TANZ_ZEIT + int(stufe) * 40) return false;
        t.laeuft = false;
        b.lohn = false;
        bossSitzt(w.br.luecke[int(stufe)]);  // ganz außer Puste
        return true;
    }
    // Hin und Her: beide nehmen einen Helden in die Mitte und werfen sich eine große Kugel zu
    if (!zwei) return true;
    auto &x = ge[b.teil[0]], &y = ge[b.teil[1]];
    if (b.schritt < 2) {
        b.schritt = 2;
        const V2 m = anvisiert(b.ziel), c = feldMitte(), h = feldHalb();
        const bool links = x.pos.x <= y.pos.x;
        const float z = std::clamp(m.z, c.z - h.z + 2, c.z + h.z - 2), weit = h.x - 5;
        x.von = x.pos, y.von = y.pos;
        x.nach = {c.x + (links ? -weit : weit), z}, y.nach = {c.x + (links ? weit : -weit), z};
        x.blick = norm(y.nach - x.nach), y.blick = x.blick * -1.f;
    }
    if (b.schritt == 2) {
        const float f = std::min(1.f, b.t / 60.f);
        x.pos = x.von + (x.nach - x.von) * f, y.pos = y.von + (y.nach - y.von) * f;
        if (b.t < 66) return false;
        b.schritt = 3, b.t = 0;
        return false;
    }
    const int wuerfe = stufe == Stufe::Leicht ? 2 : 3, flug = 62 - 6 * int(stufe);
    if (b.t == 1) {
        auto &a = b.schritt % 2 ? x : y, &c = b.schritt % 2 ? y : x;
        const int ansage = b.schritt == 3 ? b.ansage : std::max(ansagezeit(w.br.klein), 30);
        // zielt neu, damit niemand einfach danebenstehen kann
        const V2 hin = a.pos + norm(c.pos - a.pos) * (laenge(c.pos - a.pos) - .8f);
        b.dauer = ansage + flug;
        gefahr(GF::Bahn, a.pos + a.blick * .8f, hin, 1, 1.25f, ansage, flug, schaden + 1, -1);
        melde(EA::Schneeball, a.pos, 2, El::Kein, hin);
    }
    if (b.t > b.dauer - 24 && b.schritt - 3 < wuerfe - 1 && b.ziel >= 0) {  // sie rutschen dem Helden nach
        const float z =
            std::clamp(sp[b.ziel].pos.z, feldMitte().z - feldHalb().z + 2, feldMitte().z + feldHalb().z - 2);
        for (auto* g : {&x, &y}) g->pos.z += std::clamp(z - g->pos.z, -.08f, .08f);
    }
    if (b.t < b.dauer + 6) return false;
    b.t = 0;
    if (++b.schritt < 3 + wuerfe) return false;
    b.schritt = -1;
    return true;
}
}  // namespace sim
