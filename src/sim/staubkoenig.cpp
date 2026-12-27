// 6-5 Der Staubkönig: Er kann Lärm nicht leiden, dabei war er nur allein. Drei Phasen (docs/LEVEL-6-5.md):
// Erst schwebt er als Leisemacher durch seinen Saal, dann wächst er zum Staubriesen, und die Helden wachsen mit.
// Zuletzt sitzt im Auge des Sturms ein kleiner Junge. Den haut niemand: Sechs Klangsteine holen Musik und Farbe zurück
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
namespace {
constexpr float ZIEHT[STUFEN] = {1.4f, 1.9f, 2.3f, 2.7f}, WECKT[STUFEN] = {1.1f, .9f, .8f, .7f};
constexpr float LUECKE[STUFEN] = {.62f, .52f, .44f, .38f};
constexpr int RING_ALLE[STUFEN] = {190, 160, 140, 122}, STECKT[STUFEN] = {480, 420, 370, 330};
}  // namespace
V2 Welt::stkStein(int k) const {
    const float a = (float(k) + .5f) * 1.04720f;
    return feldMitte() + V2{sinus(a) * 10.f, kosinus(a) * 7.f + .4f};
}
int Welt::stkKlingen() const {
    int n = 0;
    for (float v : koenig.stein) n += v >= 1;
    return n;
}
// 0 grau und still, 1 bunt. Danach richten sich Bild und Musik
float Welt::stkFarbe() const {
    if (!plan.grau) return 1;
    if (koenig.frei || gewonnen) return 1;
    return boss.art == BA::Staubkoenig && koenig.sturm ? .12f + .88f * float(stkKlingen()) / STK_STEINE : koenig.riesig ? .45f : .12f;
}
void Welt::koenigStarten() {
    const int schon = koenig.lang;
    const auto klang = koenig.stein;
    koenig = Staubkoenig{}, koenig.lang = schon;
    if (haltepunkt == 1) stkWaechst();
    if (haltepunkt < 2) return;
    stkSturm();
    if (hart()) return;
    for (size_t k = 0; k < klang.size(); k++)  // was schon klingt, klingt weiter
        if (klang[k] >= 1) koenig.stein[k] = 1;
    if (stkKlingen() == STK_STEINE) koenig.stille = 1;
}
void Welt::stkWaechst() {
    auto& g = ge[size_t(boss.teil[0])];
    koenig.riesig = true;
    g.pos = feldMitte() + V2{0, 1.3f - feldHalb().z}, g.blick = {0, 1}, g.dick = 2.2f;
    melde(EA::StkWaechst, g.pos);
}
// Läuft immer mit
void Welt::koenigTakt() {
    auto& b = boss;
    auto& s = koenig;
    auto& g = ge[size_t(b.teil[0])];
    s.lang++;
    if (b.z == BZ::Wandel && b.t == 90) stkWaechst();
    if (b.z != BZ::Angriff) {
        s.sog = 0, s.lichter = 0;
        if (s.hand.z < 4) s.hand.z = 0;  // mitten im Angriff ins Wanken gekommen: Hand und Bekannter zerfallen
        if (std::exchange(s.wer, -1) >= 0)
            for (auto& f : gf)
                if (f.von < 0) f.lebt = false;
    }
    for (auto& h : s.klatsch)
        if (h.t >= 0 && ++h.t > h.ansage + 26) h.t = -1;
    stkZiel();
    if (s.riesig && b.z != BZ::Zieht) g.pos = feldMitte() + V2{0, 1.3f - feldHalb().z}, g.blick = norm(g.blick + V2{0, .3f});
    if (b.z == BZ::Zieht) stkSturmTakt();
}
// ---------- Seine Aufgaben: Runde 1 drei Staubkristalle zerschlagen, Runde 2 den Klangstein in der steckenden Faust wecken ----------
void Welt::stkBereit() {  // so viele Kristalle, wie noch Stücke fehlen, jedes Mal woanders
    auto& s = koenig;
    for (int& k : s.kristall)
        if (k >= 0) ge[size_t(std::exchange(k, -1))].lebt = false;
    s.steckt = 0, s.wach = 0;
    if (boss.phase == 1 && !s.riesig && boss.z != BZ::Rappelt) stkWaechst();
    if (boss.phase) return;
    const V2 m = feldMitte(), h = feldHalb();
    const V2 wo[3] = {{-h.x * .6f, h.z * .34f}, {h.x * .6f, h.z * .34f}, {0, -h.z * .6f}};
    for (int k = 0; k < zielStuecke() - zielFertig(); k++) {
        const int g = s.kristall[size_t(k)] = teil(m + wo[(k + boss.panzer.ko) % 3], .25f);
        if (g >= 0) ge[size_t(g)].z = GZ::Pause, s.herz[size_t(k)] = astHerzen();
    }
}
bool Welt::stkRest(int i) const {
    if (klStein(i)) return meister.herz[size_t(i == meister.stein[1])] * 2 <= astHerzen();
    for (size_t k = 0; k < koenig.kristall.size(); k++)
        if (koenig.kristall[k] == i) return koenig.herz[k] * 2 <= astHerzen();
    return false;
}
bool Welt::stkHieb(int i, int held, V2 richtung) {  // jeder Schlag zählt gleich, egal wie stark
    if (!zielTeil(i)) return false;
    auto& s = koenig;
    auto& g = ge[size_t(i)];
    const size_t k = size_t(std::find(s.kristall.begin(), s.kristall.end(), i) - s.kristall.begin());
    if (g.blitz > 0) return true;
    g.blitz = 9, boss.panzer.seit = 0, boss.panzer.prall.fill(0);
    if (held >= 0) sterneDazu(held, 3);
    s.herz[k] -= ksVoll ? 2 : 1;
    melde(EA::StkHieb, g.pos, float(held), El::Kein, richtung);
    if (s.herz[k] > 0) return true;
    s.kristall[k] = -1, g.lebt = false;
    melde(EA::StkSplittert, g.pos, float(held));
    panzerAb(ZS::Kristall, g.pos, held);
    return true;
}
void Welt::stkZiel() {
    auto& b = boss;
    auto& s = koenig;
    const ZS a = aufgabe();
    int da = 0, nah = -1;
    for (size_t k = 0; k < s.kristall.size(); k++)
        if (s.kristall[k] >= 0) da++, nah = nah < 0 || laenge(ge[size_t(s.kristall[k])].pos - b.panzer.hilfeOrt) < laenge(ge[size_t(s.kristall[size_t(nah)])].pos - b.panzer.hilfeOrt) ? int(k) : nah;
    if (nah >= 0 && b.z != BZ::Auftritt && (a != ZS::Kristall || da > zielStuecke() - zielFertig()))  // ein Freund oder ein Riese hat ein Stück gebrochen
        melde(EA::StkSplittert, ge[size_t(s.kristall[size_t(nah)])].pos, -1), ge[size_t(std::exchange(s.kristall[size_t(nah)], -1))].lebt = false;
    if (s.hand.z != 4) return void(s.weckt.fill(false));
    const int n = int(std::count(s.weckt.begin(), s.weckt.end(), true));
    int wer = -1;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (s.weckt[size_t(i)]) wer = i;
    s.weckt.fill(false);
    if (n) b.panzer.seit = 0;
    else s.steckt--;
    s.wach = std::max(0.f, s.wach + (n ? float(n) * WECKT[int(stufe)] / float(90 + 30 * zielGruppe()) : -.0006f));
    const bool fertig = a == ZS::Faust && s.wach >= 1;
    if (a == ZS::Faust && !fertig && zielFertig() == s.schon && (s.steckt > 0 || b.z == BZ::Angriff)) return;  // solange er noch etwas anderes tut, bleibt sie stecken
    if (b.teil[1] >= 0) ge[size_t(std::exchange(b.teil[1], -1))].lebt = false;
    s.hand.z = 0, s.wach = 0;
    const auto erschrickt = [&] {  // vergisst, was er gerade vorhatte. So kommt die nächste Faust bald
        if (b.z != BZ::Angriff || b.angriff < 4 || !panzerDa()) return;
        for (auto& f : gf)
            if (f.von < 0) f.lebt = false;
        s.wer = -1, s.lichter = 0, b.schritt = -1;
        bossZustand(BZ::Luecke, 30);
    };
    if (!fertig) return a == ZS::Faust && zielFertig() != s.schon ? erschrickt() : void();
    for (int i = 0; i < MAX_SPIELER; i++)
        if (i != wer && s.spielt[size_t(i)] >= 0) gutschrift(i, 5);
    melde(EA::StkFaust, s.hand.o, float(wer), El::Kein, {s.hand.links ? 1.f : 0.f, 0});
    panzerAb(ZS::Faust, s.hand.o, wer);
    erschrickt();
}
void Welt::koenigTreffer(int, float& f) {
    if (boss.art == BA::Staubkoenig && helfer && !hart()) f *= 1.3f;
}
// 0 Sog, 1 Klatschhände, 2 Mantelsprung. Als Riese: 3 Patscher, 4 Erinnerung, 5 Staubdecke
bool Welt::koenigAngriff() {
    auto& b = boss;
    auto& s = koenig;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe), klein = std::max(26, b.ansage * 3 / 4);
    auto& g = ge[size_t(nr)];
    const V2 m = feldMitte(), h = feldHalb();
    if (b.angriff == 0) {  // zieht alle an sich, Staubkugeln rollen mit. Danach muss er husten
        const int bis = b.ansage + STK_SOG, t = b.t - b.ansage, je = 46 - 5 * st - 3 * spielerzahl();
        if (b.t == 1) gefahr(GF::Kreis, g.pos, g.pos, 2.9f, 0, bis, 1, schaden, nr);
        if (t == 0) melde(EA::StkSog, g.pos);
        s.sog = t > 0 && b.t < bis ? std::min(1.f, float(t) / 30) : 0;
        if (s.sog > 0)
            for (auto& p : sp)
                if (p.aktiv && p.z != SZ::Blase && p.z != SZ::Schild && p.z != SZ::Haufen)
                    if (const V2 d = g.pos - p.pos; laenge(d) > 1.4f) p.pos = p.pos + norm(d) * (ZIEHT[st] * s.sog * DT);
        if (t >= 0 && t < STK_SOG - 50 && t % je == 0) {
            const int wer = bossZiel();
            const float a = wer >= 0 && t / je % 2 == 0 ? arctan2(sp[size_t(wer)].pos.x - g.pos.x, sp[size_t(wer)].pos.z - g.pos.z) : zufall.f(0, 6.283f);
            const V2 e{sinus(a), kosinus(a)}, ab = rand(g.pos, e, .4f);
            if (laenge(ab - g.pos) > 4) gefahr(GF::Bahn, ab, g.pos + e * 1.2f, 1, .8f, std::max(30, klein * 2 / 3), int(laenge(ab - g.pos) * 4.6f), schaden, nr);
        }
        if (b.t == bis) melde(EA::StkHustet, g.pos);
        if (b.t < bis + 16) return false;
        s.sog = 0, b.schritt = -1;
        return true;
    }
    if (b.angriff == 1) {  // zwei Hände klatschen zusammen, wer dazwischen steht, wird gezwickt
        const int male = 2 + (st > 0) + (st > 2), je = klein + 26, wen = spielerzahl() > 2 && st > 1 ? 2 : 1;
        for (int k = 0; k < male; k++) {
            if (b.t != 1 + k * je) continue;
            for (int q = 0; q < wen; q++) {
                const int z = bossZiel();
                if (z < 0) break;
                auto& l = s.klatsch[size_t((k * wen + q) % int(s.klatsch.size()))];
                l.quer = (k + q) % 2, l.t = 0, l.ansage = klein, l.o = sp[size_t(z)].pos;
                l.o.x = std::clamp(l.o.x, m.x - h.x + 1.5f, m.x + h.x - 1.5f), l.o.z = std::clamp(l.o.z, m.z - h.z + 1.5f, m.z + h.z - 1.5f);
                const V2 e = l.quer ? V2{0, 1} : V2{1, 0};
                gefahr(GF::Bahn, l.o - e * 3.4f, l.o + e * 3.4f, 1, 1.2f, klein, 1, schaden, nr);
                melde(EA::StkHaende, l.o, float(l.quer));
            }
        }
        for (int k = 0; k < male; k++)
            if (b.t == 1 + k * je + klein)
                for (auto& l : s.klatsch)
                    if (l.t >= l.ansage - 1 && l.t <= l.ansage + 1) melde(EA::StkKlatscht, l.o, float(l.quer));
        if (b.t < male * je) return false;
        b.schritt = st ? 0 : -1;
        return true;
    }
    if (b.angriff == 2) {  // versinkt im Boden, sein Schatten sucht jemanden
        const int male = 1 + (st > 0) + (st > 2), sucht = 44, je = 24 + sucht + klein + 34;
        const int k = std::min((b.t - 1) / je, male - 1), t = b.t - 1 - k * je;
        if (t == 0) melde(EA::StkSinkt, g.pos), bossZiel();
        b.luft = t >= 18 && t < 24 + sucht + klein;
        g.z = b.luft ? GZ::Entsteht : GZ::Pause;
        if (t >= 24 && t < 24 + sucht && b.ziel >= 0) {
            const V2 d = sp[size_t(b.ziel)].pos - g.pos;
            g.pos = g.pos + norm(d) * std::min(laenge(d), 9.f * DT), imFeld(g.pos, 1.2f);
        }
        if (t == 24 + sucht) gefahr(GF::Kreis, g.pos, g.pos, 2.5f, 0, klein, 1, schaden, nr);
        if (t == 24 + sucht + klein) {
            melde(EA::StkTaucht, g.pos);
            gefahr(GF::Ring, g.pos, g.pos, 7.5f + .5f * float(st), 1.8f, 1, 62 - 4 * st, schaden, nr);
        }
        if (b.t < male * je) return false;
        b.luft = false, g.z = GZ::Pause, b.schritt = -1;
        return true;
    }
    if (b.angriff == 3) {  // die Hand sucht jemanden, bleibt stehen und klatscht hin. Die letzte bleibt liegen
        const int male = 1 + (st > 1), sucht = 46, je = sucht + klein + 30;
        const int k = std::min((b.t - 1) / je, male - 1), t = b.t - 1 - k * je;
        if (t == 0) bossZiel(), s.hand.links = !s.hand.links, s.hand.z = 1, s.hand.t = 0, s.hand.o = b.ziel >= 0 ? g.pos + (sp[size_t(b.ziel)].pos - g.pos) * .5f : m;
        s.hand.t++;
        if (t < sucht && b.ziel >= 0) {
            const V2 d = sp[size_t(b.ziel)].pos - s.hand.o;
            s.hand.o = s.hand.o + norm(d) * std::min(laenge(d), 10.f * DT), imFeld(s.hand.o, 1.4f);
            s.hand.o.z = std::max(s.hand.o.z, m.z - h.z + 5.2f);
        }
        if (t == sucht) gefahr(GF::Kreis, s.hand.o, s.hand.o, 2.5f, 0, klein, 1, schaden, nr), melde(EA::StkZielt, s.hand.o), s.hand.z = 2, s.hand.t = 0;
        if (t == sucht + klein) {
            melde(EA::StkPatscht, s.hand.o, 2.5f), s.hand.z = 3, s.hand.t = 0;
            gefahr(GF::Ring, s.hand.o, s.hand.o, 8.f + .6f * float(st), 1.8f, 1, 66 - 4 * st, schaden, nr);
        }
        if (b.t < male * je) return false;
        b.teil[1] = teil(s.hand.o, 1.f), s.hand.z = 4, s.hand.t = 0, s.steckt = STECKT[st], s.schon = zielFertig(), s.wach = 0;
        if (b.teil[1] >= 0) ge[size_t(b.teil[1])].z = GZ::Pause;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 4) {  // aus Staub steigt ein alter Bekannter auf und macht, was er damals machte
        if (b.t == 1) s.wer = s.erinnert++ % 3, s.mal = 0, s.geist.t = 0, stkErinnert();
        s.geist.t++;
        const bool fertig = s.wer == 0 ? stkHuepft(klein) : s.wer == 1 ? stkSchiesst(klein) : stkDreht();
        if (!fertig) return false;
        if (st > 1 && s.mal == 0 && b.phase) {  // ab Schwer gleich noch einer
            s.mal = 1, s.wer = s.erinnert++ % 3, s.geist.t = 0, stkErinnert();
            return false;
        }
        s.wer = -1, b.schritt = -1;
        return true;
    }
    // Staubdecke: Nur im Licht ist es sicher, jeder Kreis fasst alle
    if (b.t == 1) {
        const int viele = spielerzahl() > 2 ? 2 : 1;
        float weit = 0;
        s.lichter = 0;
        for (int k = 0; k < viele; k++) {
            float best = 1e9f;
            V2 wahl = m;
            for (int v = 0; v < 40; v++) {
                const V2 q = m + V2{zufall.f(-h.x + 3, h.x - 3), zufall.f(-h.z + 6.5f, h.z - 3)};
                float fern = 0, nah = 1e9f;  // der weiteste und der kürzeste Weg eines Helden ins Licht
                for (auto& p : sp) {
                    if (!p.aktiv || p.z == SZ::Blase) continue;
                    const float d = laenge(q - p.pos);
                    nah = std::min(nah, d), fern = std::max(fern, k ? std::min(d, laenge(s.licht[0] - p.pos)) : d);
                }
                const float wert = std::max(fern, 9.f) + (nah < 4 ? 6.f : 0.f) + (k && laenge(q - s.licht[0]) < 7 ? 8.f : 0.f);
                if (wert < best) best = wert, wahl = q, weit = fern;
            }
            s.licht[size_t(k)] = wahl, s.lichter = k + 1;
        }
        s.bis = std::max(150, b.ansage * 2) + int(std::max(0.f, weit - STK_LICHT - 6) * 12);  // jeder muss es schaffen können
        melde(EA::StkLuft, g.pos);
    }
    if (b.t == s.bis) {
        melde(EA::StkDecke, m);
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase && !stkHell(sp[size_t(i)].pos)) schadeSpieler(i, schaden, g.pos, -1);
    }
    if (b.t < s.bis + 40) return false;
    s.lichter = 0, b.schritt = -1;
    return true;
}
bool Welt::stkHell(V2 p) const {
    for (int k = 0; k < koenig.lichter; k++)
        if (laenge(p - koenig.licht[size_t(k)]) < STK_LICHT) return true;
    return false;
}
void Welt::stkErinnert() {
    auto& s = koenig;
    const V2 m = feldMitte(), h = feldHalb();
    s.geist.o = s.wer == 0 ? m + V2{zufall.n() % 2 ? h.x - 3 : 3 - h.x, 0} : s.wer == 1 ? m + V2{.9f - h.x, 0} : m + V2{0, 3 - h.z};
    s.geist.von = s.geist.nach = s.geist.o, s.geist.sprung = 0;
    melde(EA::StkErinnert, s.geist.o, float(s.wer));
}
bool Welt::stkHuepft(int klein) {  // 1-5: der Schleimkönig hüpft jemandem hinterher
    auto& q = koenig.geist;
    const int st = int(stufe), male = 3 + (st > 1), je = klein + 30, t = q.t - 40;
    if (t < 0) return false;
    const int k = std::min(t / je, male - 1), u = t - k * je;
    if (u == 0) {
        const int z = bossZiel();
        const V2 d = z >= 0 ? sp[size_t(z)].pos - q.o : V2{1, 0};
        q.von = q.o, q.nach = q.o + norm(d) * std::min(laenge(d), 8.f), imFeld(q.nach, 1.5f);
        gefahr(GF::Kreis, q.nach, q.nach, 2.2f, 0, klein, 1, bossWerte().schaden, -1);
        q.lang = klein;
    }
    q.sprung = std::min(1.f, float(u) / float(klein));
    q.o = q.von + (q.nach - q.von) * q.sprung;
    if (u == klein) {
        melde(EA::StkPlumpst, q.o, 2.2f);
        gefahr(GF::Ring, q.o, q.o, 5.f + .5f * float(st), 1.4f, 1, 42 - 3 * st, bossWerte().schaden, -1);
    }
    return t >= male * je;
}
bool Welt::stkSchiesst(int klein) {  // 5-4: die Golems schießen quer über den Platz, zwei Bahnen bleiben frei
    auto& q = koenig.geist;
    const int st = int(stufe), male = 2 + (st > 0), je = klein + 74 - 6 * st, t = q.t - 40;
    if (t < 0) return false;
    const V2 m = feldMitte(), h = feldHalb();
    if (t % je == 0 && t / je < male) {
        const int frei = int(zufall.n() % 4);
        q.frei = frei;
        for (int k = 0; k < STK_BAHNEN; k++) {
            if (k == frei || k == frei + 1) continue;
            const float z = m.z - h.z + 6.f + 2.7f * float(k);
            gefahr(GF::Bahn, {m.x - h.x + 1.6f, z}, {m.x + h.x - .4f, z}, 1, 1.05f, klein, 74 - 6 * st, bossWerte().schaden, -1);
        }
        melde(EA::StkLaedt, q.o, float(frei));
    }
    if (t >= 0 && t % je == klein && t / je < male) melde(EA::StkSchuss, q.o, float(q.frei));
    return t >= male * je + 10;
}
bool Welt::stkDreht() {  // 2-5: die Wurzel des Baumriesen streicht wie ein Uhrzeiger herum, in der Mitte ein goldenes Loch
    auto& q = koenig.geist;
    const int st = int(stufe), zeiger = st > 1 || spielerzahl() > 2 ? 2 : 1, runde = 330 - 25 * st, ab = runde * 45 / 100, t = q.t - 40;
    if (t < 0) return false;
    if (t == 0) q.von = {zufall.n() % 2 ? 1.5f : -1.5f, 0};
    for (int k = 0; k < zeiger; k++)
        if (t == k * ab)
            if (auto* f = gefahr(GF::Zeiger, q.o, {q.von.x, -q.von.x}, 19, .5f, boss.ansage, runde, bossWerte().schaden, -1)) f->loch = zufall.f(6.f, 10.5f);
    if (t <= (zeiger - 1) * ab + boss.ansage) return false;
    for (auto& f : gf)
        if (f.lebt && f.form == GF::Zeiger) return false;
    return true;
}
// ---------- Phase 3: Das Auge des Sturms ----------
void Welt::stkSturm() {
    auto& s = koenig;
    auto& g = ge[size_t(boss.teil[0])];
    s.riesig = false, s.sturm = 1, s.ring = 0, s.stille = 0, s.umarmt = 0, s.fertig = 0, s.wer = -1, s.lichter = 0, s.sog = 0;
    s.stein.fill(0), s.spielt.fill(-1), s.drueckt.fill(false);
    for (auto& h : s.klatsch) h.t = -1;
    s.hand.z = 0, boss.panzer.offen = true;
    if (boss.teil[1] >= 0) ge[size_t(boss.teil[1])].lebt = false, boss.teil[1] = -1;
    boss.leben = 1, boss.wanken = 0, boss.folge = -1, boss.phase = haltepunkt = 2;
    ruhe();
    for (int i = 0; i < MAX_SPIELER; i++)  // zum Finale sind alle wieder da
        if (sp[size_t(i)].aktiv && sp[size_t(i)].z == SZ::Blase) befreie(i, -1);
        else if (sp[size_t(i)].aktiv) heile(i, sp[size_t(i)].maxLeben / 2, -1);
    g.pos = feldMitte(), g.blick = {0, 1}, g.dick = .1f;
    bossZustand(BZ::Zieht);
    melde(EA::StkSturm, g.pos);
}
bool Welt::koenigHeld(int i, const Eingabe& e) {  // Y halten: spielen oder drücken
    if (boss.art != BA::Staubkoenig) return false;
    auto& s = koenig;
    auto& p = sp[size_t(i)];
    if (s.hand.z == 4 && aufgabe() == ZS::Faust) {  // Y halten: den Klangstein in der Faust wecken
        const int vorher = s.spielt[size_t(i)];
        const V2 d = s.hand.o - p.pos;
        s.spielt[size_t(i)] = -1;
        if (p.z != SZ::Frei || !(e.sprung || e.hilf) || p.y > .1f || p.last >= 0 || blaseBei(i) >= 0 || laenge(d) > STK_FAUST) return false;
        if (vorher < 0) melde(EA::StkSpielt, s.hand.o, s.hand.links ? 2.f : 4.f);
        s.spielt[size_t(i)] = s.hand.links ? 2 : 4, s.weckt[size_t(i)] = true;
        p.laeuft = p.rennt = false, p.schub = p.gleit = {}, p.ladung = 0, p.blick = norm(d);
        return true;
    }
    if (boss.z != BZ::Zieht) return void(s.spielt[size_t(i)] = -1), false;
    const int vorher = s.spielt[size_t(i)];
    const bool kann = p.z == SZ::Frei && e.sprung && p.y < .1f && !s.fertig;
    s.spielt[size_t(i)] = -1, s.drueckt[size_t(i)] = false;
    if (!kann) return false;
    V2 zu;
    if (s.stille >= STK_STILLE) {
        if (laenge(p.pos - feldMitte()) > STK_NAH) return false;
        s.drueckt[size_t(i)] = true, zu = feldMitte();
    } else {
        if (s.sturm < 90 || s.stille) return false;
        int k = -1;
        for (int q = 0; q < STK_STEINE; q++)
            if (s.stein[size_t(q)] < 1 && laenge(p.pos - stkStein(q)) < STK_STEIN) k = q;
        if (k < 0) return false;
        s.spielt[size_t(i)] = k, zu = stkStein(k);
        if (vorher != k) melde(EA::StkSpielt, stkStein(k), float(k));
    }
    p.laeuft = p.rennt = false, p.schub = p.gleit = {}, p.ladung = 0;
    p.blick = norm(zu - p.pos);
    return true;
}
void Welt::stkSturmTakt() {
    auto& s = koenig;
    auto& g = ge[size_t(boss.teil[0])];
    const int st = int(stufe), n = std::max(1, spielerzahl());
    g.pos = feldMitte();
    s.sturm++;
    if (s.fertig) {
        if (++s.fertig < STK_FERTIG) return;
        s.frei = true;
        return bossTreffer(boss.leben);
    }
    if (s.stille) {
        if (s.stille < STK_STILLE) {
            if (++s.stille == STK_STILLE) melde(EA::StkUmarmt, feldMitte());
            return;
        }
        int alle = 0, da = 0;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase) alle++, da += s.drueckt[size_t(i)];
        if (da) s.umarmt += float(da) / float(std::max(1, alle)) * (da == alle ? 1.f : .75f) / 150;
        if (s.umarmt < 1) return;
        s.fertig = 1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (s.drueckt[size_t(i)]) gutschrift(i, 8);
        return melde(EA::StkGeschafft, feldMitte());
    }
    const int klingen = stkKlingen();
    const float schnell = 1.f / float(90 + 55 * (n - 1));
    for (int i = 0; i < MAX_SPIELER; i++) {
        const int k = s.spielt[size_t(i)];
        if (k < 0 || s.stein[size_t(k)] >= 1) continue;
        if ((s.stein[size_t(k)] += schnell) < 1) continue;
        s.stein[size_t(k)] = 1, s.ring = -40;
        gutschrift(i, 5);
        melde(EA::StkKlingt, stkStein(k), float(k));
        for (auto& f : gf) f.lebt = false;
        if (stkKlingen() == STK_STEINE) {
            s.stille = 1;
            for (auto& q : s.spielt) q = -1;
            return melde(EA::StkStille, feldMitte());
        }
    }
    if (s.sturm < 110) return;
    if (++s.ring < RING_ALLE[st] - 7 * klingen) return;
    s.ring = 0;
    const float tempo = 3.7f + .55f * float(st) + .22f * float(klingen);
    const float dreht = zufall.f(1.1f, 2.6f);
    s.richtung += zufall.n() % 2 ? dreht : -dreht;
    if (auto* f = gefahr(GF::Ring, feldMitte(), {sinus(s.richtung), kosinus(s.richtung)}, 17, 1.2f, 40, int(17 / tempo * TAKT), bossWerte().schaden, -1)) f->luecke = LUECKE[st];
    melde(EA::StkRing, feldMitte(), s.richtung);
}
bool Welt::koenigComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& s = koenig;
    if (boss.art != BA::Staubkoenig || !bossKampf() || p.z == SZ::Blase || wellenPause > 0) return false;
    auto hin = [&](V2 z) { e = Eingabe{}, e.weg = laenge(z - p.pos) > .3f ? norm(z - p.pos) : V2{}; };
    if (boss.z == BZ::Zieht) {
        e = Eingabe{};
        for (int k = 0; k < MAX_SPIELER; k++)  // erst den Freunden helfen
            if (k != i && sp[size_t(k)].aktiv && sp[size_t(k)].z == SZ::Blase && laenge(sp[size_t(k)].pos - p.pos) < 7) return false;
        if (s.fertig || (s.stille && s.stille < STK_STILLE)) return true;
        if (s.stille) {
            const V2 o = feldMitte() + V2{1.1f * (float(i) - 1.5f), 1.4f};
            if (laenge(p.pos - feldMitte()) > STK_NAH - .3f) hin(o);
            else e.sprung = true;
            return true;
        }
        int k = -1;
        float best = 1e9f;
        for (int q = 0; q < STK_STEINE; q++) {
            if (s.stein[size_t(q)] >= 1) continue;
            float d = laenge(stkStein(q) - p.pos);
            for (int x = 0; x < i; x++) d += sp[size_t(x)].aktiv && laenge(sp[size_t(x)].pos - stkStein(q)) < 2.5f ? 9.f : 0.f;
            if (d < best) best = d, k = q;
        }
        if (k < 0) return true;
        const V2 o = stkStein(k) + norm(stkStein(k) - feldMitte()) * -1.2f;
        if (laenge(p.pos - stkStein(k)) > STK_STEIN - .3f) hin(o);
        else e.sprung = true;
        return true;
    }
    if (boss.z != BZ::Angriff) return false;
    const uint32_t h = (uint32_t(boss.zahl) * 2654435761u + uint32_t(i + 3) * 40503u) >> 16;
    if (float(h % 100) > 40 + 58 * koennen) return false;
    if (s.lichter && float(boss.t) > (1 - koennen) * 60) {
        int k = s.lichter > 1 && laenge(s.licht[1] - p.pos) < laenge(s.licht[0] - p.pos);
        if (laenge(s.licht[size_t(k)] - p.pos) < STK_LICHT - .8f) return e = Eingabe{}, true;
        hin(s.licht[size_t(k)]), e.renn = laenge(s.licht[size_t(k)] - p.pos) > 4;
        return true;
    }
    if (boss.angriff == 0 && s.sog > 0) {
        const V2 d = p.pos - ge[size_t(boss.teil[0])].pos;
        if (laenge(d) < 6.f) return hin(p.pos + norm(d) * 3), true;
    }
    return false;
}
}  // namespace sim
