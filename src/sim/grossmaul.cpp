// 8-5 „König Großmaul". Bauplan in docs/LEVEL-8-5.md
// Er ist die letzte Insel im Moor und hat Zahnweh. Reißt er das Maul auf, klemmt einer den Balken hinein (Y), und die anderen hauen auf den wehen Zahn
// Er liegt am Rand des Platzes, taucht ab und kommt woanders wieder hoch: rechts, hinten, links
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int SPERRT[STUFEN] = {165, 135, 112, 95}, HOLZ[STUFEN] = {340, 285, 245, 215}, NEU = 260, TAUCHT = 90, LOSE = 26, GM_GEDULD = 45 * TAKT;
constexpr float LEDER[STUFEN] = {.42f, .33f, .28f, .25f}, HAPS_LANG = 7.5f, HAPS_HALB = 1.45f, MUND = 2.6f, DICK = 1.9f, SCHWENKT = .62f;
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
}  // namespace

V2 Welt::gmOrt(int platz) const {
    const V2 h = feldHalb();
    return feldMitte() + (platz == 0 ? V2{h.x - 1.4f, 0} : platz == 1 ? V2{0, -(h.z - 1.4f)} : V2{-(h.x - 1.4f), 0});
}
V2 Welt::gmSchaut(int platz) const { return platz == 0 ? V2{-1, 0} : platz == 1 ? V2{0, 1} : V2{1, 0}; }
V2 Welt::gmMund() const { return boss.teil[0] >= 0 ? ge[size_t(boss.teil[0])].pos + ge[size_t(boss.teil[0])].blick * MUND : feldMitte(); }
V2 Welt::gmLiegt(int k) const { return feldMitte() + V2{feldHalb().x * (k ? .42f : -.42f), feldHalb().z * .5f}; }
int Welt::gmTraegt(int i) const {  // welchen Balken er gerade trägt
    if (boss.art != BA::Grossmaul) return -1;
    for (size_t k = 0; k < gross.balken.size(); k++)
        if (gross.balken[k].wer == i) return int(k);
    return -1;
}
int Welt::gmBalkenBei(int i) const {
    int b = -1;
    float nah = GM_NIMMT;
    if (boss.art != BA::Grossmaul || boss.z == BZ::Befreit || gmTraegt(i) >= 0) return -1;
    for (size_t k = 0; k < gross.balken.size(); k++)
        if (const auto& q = gross.balken[k]; q.wer < 0 && !q.neu && laenge(q.pos - sp[size_t(i)].pos) < nah) nah = laenge(q.pos - sp[size_t(i)].pos), b = int(k);
    return b;
}
bool Welt::gmGlaenzt() const {  // im Maul blitzt der wehe Zahn: draufhauen
    return boss.art == BA::Grossmaul && gross.maul == GM_KLEMMT;
}
void Welt::gmStarten() {
    auto& z = gross;
    z = {};
    z.platz = z.naechster = haltepunkt ? 1 : 0;
    auto& g = ge[size_t(boss.teil[0])];
    g.pos = gmOrt(z.platz), g.blick = gmSchaut(z.platz), g.dick = DICK;
    for (int k = 0; k < 2; k++) z.balken[size_t(k)].pos = gmLiegt(k);
}
void Welt::gmLegt(int i, bool faellt) {
    const int k = gmTraegt(i);
    if (k < 0) return;
    auto& q = gross.balken[size_t(k)];
    const auto& p = sp[size_t(i)];
    q.wer = -1, q.pos = p.pos + p.blick * .8f;
    imFeld(q.pos, .8f);
    melde(EA::GmLegt, q.pos, float(i), El::Kein, {faellt ? 1.f : 0.f, 0});
}
void Welt::gmKlemmt(int i) {  // i -1: Das Glühwürmchen bringt einen Ast. Wer ganz allein ist, dem hält es ihn auch fest. Zu zweit haut nur einer, dafür hält das Holz länger
    auto& z = gross;
    if (const int k = i >= 0 ? gmTraegt(i) : -1; k >= 0) z.balken[size_t(k)].wer = -1, z.balken[size_t(k)].neu = NEU, z.balken[size_t(k)].pos = gmLiegt(k);
    for (int k = 0; k < MAX_SPIELER; k++) gmLegt(k, true);  // wer noch einen trägt, lässt ihn fallen: jetzt braucht er die Hände zum Hauen
    z.maul = GM_KLEMMT, z.klemmt = spielerzahl() > 1 ? i : -1, z.lose = 0, z.hielt = true, z.holz = z.holzLang = HOLZ[int(stufe)] * (spielerzahl() == 2 ? 13 : 10) / 10, z.geduld = 0, z.male++, z.seit = 0;
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    boss.wanken = 0, boss.folge = -1;
    bossZustand(BZ::Wanken, z.holz + 40);
    boss.lohn = true;
    if (i >= 0) gutschrift(i, 12);
    teamPunkte++;
    melde(EA::GmKlemmt, gmMund(), float(i), El::Kein, {float(z.male), 0});
}
void Welt::gmSchnapp(bool bricht) {  // Das Maul fällt zu, alle davor kullern weg. Das tut nicht weh
    auto& z = gross;
    const V2 m = gmMund(), b = ge[size_t(boss.teil[0])].blick;
    z.maul = GM_ZU, z.klemmt = -1, z.biss = 1;
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& p = sp[size_t(k)];
        if (!da(p) || p.z == SZ::Luft || hopser.fliegt[size_t(k)] || laenge(p.pos - m) > 2.2f) continue;
        const V2 q{b.z, -b.x};
        V2 hin = m + b * 3.6f + q * ((float(k) - 1.5f) * 1.3f);
        imFeld(hin, .7f);
        hopsen(k, hin, 30);
    }
    melde(EA::GmSchnapp, m, bricht ? 1.f : 0.f);
}
bool Welt::gmHeld(int i, const Eingabe& e, bool neuY) {
    if (boss.art != BA::Grossmaul) return false;
    auto& z = gross;
    auto& p = sp[size_t(i)];
    if (z.klemmt == i && z.maul == GM_KLEMMT) {
        if (p.z != SZ::Frei || !(e.sprung || e.hilf)) return false;
        const auto& g = ge[size_t(boss.teil[0])];
        z.hielt = true;
        p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1;
        p.pos = p.pos + (gmMund() + g.blick * .7f - p.pos) * .2f, p.blick = g.blick * -1.f, p.stemmt = 2;
        return true;
    }
    if (!neuY || p.z != SZ::Frei || p.y > .3f) return false;
    if (blaseBei(i) >= 0) return gmLegt(i, false), false;  // erst der Freund, dafür legt er den Balken hin
    if (gmTraegt(i) < 0) {
        const int k = gmBalkenBei(i);
        if (k < 0) return false;
        z.balken[size_t(k)].wer = i;
        p.ladung = p.kombo = p.merken = 0, p.voll = p.rennt = false;
        return melde(EA::GmNimmt, p.pos, float(i)), true;
    }
    if (laenge(p.pos - gmMund()) < GM_GREIFT + (z.maul == GM_AUF ? .4f : 0) && z.tief < .3f) {
        if (z.maul == GM_AUF) return gmKlemmt(i), true;
        return melde(EA::GmFrueh, gmMund(), float(i)), true;  // „Erst wenn er Haaa macht!"
    }
    return gmLegt(i, false), true;
}
void Welt::gmTakt() {  // läuft immer mit
    auto& b = boss;
    auto& z = gross;
    auto& g = ge[size_t(b.teil[0])];
    if (z.biss && ++z.biss > 40) z.biss = 0;
    if (z.taucht > 0) {
        const int halb = TAUCHT / 2;
        if (--z.taucht == halb) {
            z.platz = z.naechster;
            g.pos = gmOrt(z.platz), g.blick = gmSchaut(z.platz);
            if (b.z == BZ::Befreit) b.von = g.pos;
            melde(EA::GmBlubbert, g.pos);
        }
        z.tief = z.taucht > halb ? 1 - float(z.taucht - halb) / float(halb) : float(z.taucht) / float(halb);
        if (z.taucht == 24)  // wer dort steht, wird beiseitegeschoben
            for (int k = 0; k < MAX_SPIELER; k++)
                if (auto& p = sp[size_t(k)]; da(p) && !hopser.fliegt[size_t(k)] && laenge(p.pos - g.pos) < DICK + 1.2f) {
                    V2 hin = g.pos + g.blick * (DICK + 2.6f) + V2{g.blick.z, -g.blick.x} * ((float(k) - 1.5f) * 1.2f);
                    imFeld(hin, .7f);
                    hopsen(k, hin, 26);
                }
        g.z = z.tief > .35f || b.luft ? GZ::Entsteht : GZ::Pause;
        if (!z.taucht) melde(EA::GmTaucht, g.pos);
    }
    for (size_t k = 0; k < z.balken.size(); k++) {
        auto& q = z.balken[k];
        if (q.neu && !--q.neu) melde(EA::GmBalkenDa, q.pos, float(k));
        if (q.wer < 0) continue;
        const auto& p = sp[size_t(q.wer)];
        if (!p.aktiv || laesstLos(p) || p.graebt || b.z == BZ::Befreit) gmLegt(q.wer, true);
        else q.pos = p.pos;
    }
    if (b.z == BZ::Befreit) {  // „Aaaaah." Er legt sich nach rechts und macht das Maul ganz weit auf
        z.maul = GM_AUF, z.klemmt = -1, z.fegtT = 0, z.hicks = 0;
        if (b.t == 40 && z.platz != 0) z.naechster = 0, z.taucht = TAUCHT;
        return;
    }
    if (z.maul == GM_KLEMMT) {
        if (b.z != BZ::Wanken) return z.maul = GM_ZU, z.klemmt = -1, void();
        z.holz--;
        z.lose = z.klemmt < 0 || z.hielt ? 0 : z.lose + 1;
        z.hielt = false;
        if (z.holz == 60) melde(EA::GmKnackt, gmMund(), float(z.klemmt));
        if (z.holz <= 0 || z.lose > LOSE || (z.klemmt >= 0 && !da(sp[size_t(z.klemmt)]))) gmSchnapp(z.holz <= 0), b.t = b.dauer, z.naechster = (z.platz + 1 + int(zufall.n() % 2)) % 3;
        return;
    }
    if (b.z != BZ::Angriff) z.maul = GM_ZU, z.fegtT = 0, z.hicks = 0;  // mitten im Angriff unterbrochen
    z.geduld++;
}
void Welt::gmLauert() {  // liegt da, nur die Augen und der Kopf gehen mit
    auto& b = boss;
    auto& z = gross;
    auto& g = ge[size_t(b.teil[0])];
    if (b.t == 1 && z.naechster != z.platz && !z.taucht) z.taucht = TAUCHT, melde(EA::GmBlubbert, g.pos, 1);
    if (z.taucht) b.t = std::min(b.t, std::max(2, b.dauer - 12));
    if (b.ziel < 0 || z.taucht) return;
    gmDreht(sp[size_t(b.ziel)].pos, .06f);
}
void Welt::gmDreht(V2 zu, float wie) {
    auto& g = ge[size_t(boss.teil[0])];
    const V2 v = gmSchaut(gross.platz), d = norm(zu - g.pos);
    const float a = std::clamp(arctan2(v.x * d.z - v.z * d.x, punkt(v, d)), -SCHWENKT, SCHWENKT), c = kosinus(a), s = sinus(a);
    g.blick = norm(g.blick + (V2{v.x * c - v.z * s, v.x * s + v.z * c} - g.blick) * wie);
}
void Welt::gmTreffer(float& f) {  // Leder. Erst mit dem Balken im Maul kommt man an den Zahn
    if (boss.art == BA::Grossmaul && gross.maul != GM_KLEMMT) f *= LEDER[int(stufe)];
}
// 0 Haaaps, 1 Rolle, 2 Schwanzfeger, 3 Hicks, 4 Gurgeln
bool Welt::gmAngriff() {
    auto& b = boss;
    auto& z = gross;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe), klein = std::max(ansagezeit(w.br.klein), 34), n = spielerzahl();
    auto& g = ge[size_t(nr)];
    const V2 m = feldMitte(), h = feldHalb();
    auto ort = [&](int wer) { return wer >= 0 ? sp[size_t(wer)].pos : m; };
    if (b.angriff == 0) {
        const int male = 1 + (b.phase && st > 0), je = SPERRT[st] + 56, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) return b.schritt = -1, true;
        if (t == 1) {
            if (mal) bossZiel();
            z.zielt = ort(b.ziel);
            melde(EA::GmAuf, g.pos, float(mal));
        }
        if (t <= 14) gmDreht(z.zielt, .3f);
        if (t == 14) {
            z.maul = GM_AUF;
            const V2 a = gmMund();
            if (auto* f = gefahr(GF::Bahn, a - g.blick * .6f, a + g.blick * HAPS_LANG, 0, HAPS_HALB, SPERRT[st] - 14, 1, 0, nr)) f->zeigt = true;
        }
        if (z.maul == GM_AUF && z.geduld > GM_GEDULD && t == SPERRT[st] * 2 / 3) return melde(EA::GmHilft, gmMund()), gmKlemmt(-1), false;
        if (t == SPERRT[st]) {
            z.maul = GM_ZU, z.biss = 1;
            const V2 a = gmMund();
            melde(EA::GmHaps, a);
            for (int k = 0; k < MAX_SPIELER; k++) {
                auto& p = sp[size_t(k)];
                if (!da(p) || p.schutz > 0 || hopser.fliegt[size_t(k)]) continue;
                const V2 d = p.pos - a;
                const float s = punkt(d, g.blick), q = d.x * g.blick.z - d.z * g.blick.x;
                if (s < -1 || s > HAPS_LANG || std::fabs(q) > HAPS_HALB || p.y > 1.6f) continue;
                const int vorher = p.leben;
                schadeSpieler(k, schaden + 1, g.pos, nr);
                if (p.leben >= vorher || p.z == SZ::Blase || p.z == SZ::Haufen) continue;  // Klapper setzt sich an Ort und Stelle wieder zusammen
                V2 hin = m + V2{(float(k) - 1.5f) * 2, 1.5f};  // gekaut und ausgespuckt
                imFeld(hin, .7f);
                melde(EA::GmKaut, p.pos, float(k));
                hopsen(k, hin, 50);
            }
        }
        return false;
    }
    if (b.angriff == 1) {  // wie ein Baumstamm quer über den Platz
        const int male = 1 + (b.phase && st > 0), rollt = 104 - 8 * st, je = klein + 30 + rollt + 24, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) {
            b.luft = false;
            z.naechster = z.platz = z.seite > 0 ? 0 : 2, z.taucht = TAUCHT / 2 + 1;  // kommt dort hoch, wo er hingerollt ist
            return b.schritt = -1, true;
        }
        b.luft = true, g.z = GZ::Entsteht;
        z.tief = std::min(1.f, z.tief + .035f);
        if (b.t == 1) z.seite = z.platz == 2 ? 1.f : z.platz == 0 ? -1.f : zufall.n() % 2 ? 1.f : -1.f, melde(EA::GmBlubbert, g.pos, 1);
        else if (t == 1) z.seite = -z.seite;
        if (t == 24) {
            const float halb = st < 2 ? h.z * .6f : h.z, zz = st < 2 ? m.z + (h.z - halb) * (zufall.n() % 2 ? 1.f : -1.f) : m.z;
            if (auto* f = gefahr(GF::Bahn, {m.x - z.seite * (h.x + 1), zz}, {m.x + z.seite * (h.x + 1), zz}, 0, halb, klein + 6, rollt, schaden, -1)) f->sessel = f->stamm = true, f->lang = .8f;
            melde(EA::GmRollt, {m.x - z.seite * h.x, zz}, z.seite, El::Kein, {halb, 0});
        }
        if (t == 24 + klein + 6) melde(EA::GmRumpelt, {m.x - z.seite * h.x, m.z}, z.seite);
        return false;
    }
    if (b.angriff == 2) {  // der Schwanz kommt aus dem Wasser und fegt eine Hälfte leer
        const int male = 1 + (st > 0) + (b.phase > 0), erst = std::max(b.ansage, 46), je = erst + 34, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) return b.schritt = -1, true;
        if (t == 1) {
            if (!mal) {  // dort, wo die meisten stehen
                int oben = 0, unten = 0;
                for (auto& p : sp)
                    if (da(p)) (p.pos.z < m.z ? oben : unten)++;
                z.fegt = oben > unten ? -1.f : oben < unten ? 1.f : zufall.n() % 2 ? 1.f : -1.f;
            } else
                z.fegt = -z.fegt;
            const float halb = h.z / 2 - .3f, zz = m.z + z.fegt * h.z / 2;
            gefahr(GF::Bahn, {m.x - h.x, zz}, {m.x + h.x, zz}, 0, halb, erst, 1, schaden, -1);
            z.fegtT = 0, z.fegtAb = erst;
            melde(EA::GmHebt, {m.x, zz}, z.fegt);
        }
        z.fegtT = t;
        if (t == erst) melde(EA::GmFegt, {m.x, m.z + z.fegt * h.z / 2}, z.fegt);
        if (b.t == male * je) z.fegtT = 0;
        return false;
    }
    if (b.angriff == 3) {  // Schluckauf: Was er alles verschluckt hat
        const int male = 3 + (st > 1), je = klein + 34, mal = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (mal >= male) return true;
        if (t == 1) {
            z.hicks = 1;
            melde(EA::GmHicks, gmMund(), float(mal));
            const auto wirf = [&](V2 q, int spaeter) {
                imFeld(q, .8f);
                if (auto* f = gefahr(GF::Kreis, q, gmMund(), 1.2f, 0, klein + 10 + spaeter, 1, schaden, -1)) f->hicks = true;
            };
            for (int i = 0; i < MAX_SPIELER; i++)
                if (da(sp[size_t(i)])) wirf(sp[size_t(i)].pos, 0);
            for (int k = 0; k < 2 + st + n / 2; k++) {
                const V2 q = m + V2{zufall.f(-1, 1) * (h.x - 1), zufall.f(-1, 1) * (h.z - 1)};  // einzeln: Die Reihenfolge in einem Aufruf legt C++ nicht fest
                wirf(q, int(zufall.n() % 14));
            }
        }
        return false;
    }
    if (b.angriff == 4) {  // der Strahl schwenkt hin und wieder zurück
        const int lang = std::max(110, 180 - 22 * st), ab = std::max(b.ansage, 50), zurueck = ab + lang + 26;
        const V2 v = gmSchaut(z.platz);
        const float a = arctan2(v.x, v.z), weit = 1.3f;
        if (b.t == 1) {
            z.maul = GM_GURGELT, z.schwenkt = zufall.n() % 2 ? 1.f : -1.f;
            if (auto* f = gefahr(GF::Zeiger, g.pos, {a - weit * z.schwenkt, a + weit * z.schwenkt}, 24, .5f, ab, lang, schaden, nr)) f->strahl = true, f->loch = -9;
            melde(EA::GmGurgelt, g.pos);
        }
        if (b.t == ab + lang)
            if (auto* f = gefahr(GF::Zeiger, g.pos, {a + weit * z.schwenkt, a - weit * z.schwenkt}, 24, .5f, 26, lang * 4 / 5, schaden, nr)) f->strahl = true, f->loch = -9;
        if (b.t == ab || b.t == zurueck) melde(EA::GmSpritzt, gmMund(), b.t == ab ? 0.f : 1.f);
        const bool zwei = b.t >= ab + lang;
        const float u = std::clamp(zwei ? float(b.t - zurueck) / float(lang * 4 / 5) : float(b.t - ab) / float(lang), 0.f, 1.f), wo = a + (zwei ? 1 - 2 * u : 2 * u - 1) * weit * z.schwenkt;
        gmDreht(g.pos + V2{sinus(wo), kosinus(wo)}, .2f);
        if (b.t < zurueck + lang * 4 / 5 + 8) return false;
        z.maul = GM_ZU;
        return b.schritt = -1, true;
    }
    return true;
}
bool Welt::huepftWeg(int i, float k, Eingabe& e) const {  // Computerfreund: über Zeiger, Sessel und den rollenden König
    const auto& p = sp[size_t(i)];
    for (auto& f : gf) {
        if (!f.lebt || (f.getroffen >> i & 1) || float(((f.nr * 2654435761u + uint32_t(i) * 40503u) >> 16) % 100) >= 25 + 70 * k) continue;
        const V2 d = p.pos - f.pos;
        if (f.form == GF::Zeiger && f.t > f.ansage - 6 && laenge(d) > 1.3f) {
            const float dreh = (f.nach.z - f.nach.x) / float(f.dauer), hier = arctan2(d.x, d.z);
            float weg = std::remainder(hier - f.winkel(f.t), 6.2832f);
            if (dreh < 0) weg = -weg;
            const float bald = weg / std::fabs(dreh);
            if (weg > 0 && bald < 13 && bald > 3) return e = Eingabe{}, e.hoch = true, true;
        }
        if (f.sessel && f.wirkt() && std::fabs(d.z) < f.breit + .5f) {
            const float sagt = (f.nach.x - f.pos.x) * float(f.t - f.ansage) / float(f.dauer), vor = (p.pos.x - f.pos.x - sagt) * (f.nach.x > f.pos.x ? 1.f : -1.f);
            if (vor > .5f && vor < 4.2f) return e = Eingabe{}, e.hoch = true, true;
        }
    }
    return false;
}
bool Welt::gmComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& z = gross;
    if (boss.art != BA::Grossmaul || !bossKampf() || !da(p) || p.z == SZ::Luft || wellenPause > 0 || hopser.fliegt[size_t(i)] || boss.z == BZ::Befreit) return false;
    if (z.klemmt == i && z.maul == GM_KLEMMT) return e = Eingabe{}, e.hilf = true, true;
    if (huepftWeg(i, k, e)) return true;
    if (einerInBlase()) return false;
    const int wurf = int((uint32_t(takt / 70) * 73856093u ^ uint32_t(i + 1) * 83492791u) >> 9) % 100;
    const V2 mund = gmMund(), blick = ge[size_t(boss.teil[0])].blick;
    bool mensch = false;  // steht ein Mensch mit einem Balken bereit, darf er
    int wer = -1;         // sonst der Computer, der schon trägt, oder der nächste
    float nah = 1e9f;
    for (int s = 0; s < MAX_SPIELER; s++) {
        const auto& o = sp[size_t(s)];
        if (!da(o)) continue;
        const int b = gmTraegt(s);
        if (!o.computer) {
            mensch |= b >= 0 && laenge(o.pos - mund) < 5;
            continue;
        }
        for (auto& q : z.balken)
            if (q.wer == s || (q.wer < 0 && !q.neu)) {
                const float l = q.wer == s ? -1 : laenge(q.pos - o.pos);
                if (l < nah) nah = l, wer = s;
            }
    }
    if (const int b = gmTraegt(i); b >= 0) {
        e = Eingabe{};
        const bool auf = z.maul == GM_AUF && !mensch;
        const V2 q{blick.z, -blick.x}, hin = auf ? mund + blick * .6f : mund + blick * 1.6f + q * (i % 2 ? 2.7f : -2.7f);  // wartet neben der Bahn
        const V2 d = hin - p.pos;
        if (auf && laenge(p.pos - mund) < GM_GREIFT - .2f) return e.sprung = wurf < int(35 + 65 * k) && !p.vorher.sprung, true;
        if (laenge(d) > .4f) e.weg = norm(d);
        return true;
    }
    if (wer == i && !mensch && z.maul != GM_KLEMMT && wurf < int(45 + 55 * k)) {
        const GmBalken* b = nullptr;
        for (auto& q : z.balken)
            if (q.wer < 0 && !q.neu && (!b || laenge(q.pos - p.pos) < laenge(b->pos - p.pos))) b = &q;
        if (!b) return false;
        for (auto& f : gf)  // erst aus der Gefahr
            if (f.lebt && !f.sessel && f.drin(p.pos, .3f)) return false;
        e = Eingabe{};
        const V2 d = b->pos - p.pos;
        if (laenge(d) < GM_NIMMT - .3f) return e.sprung = !p.vorher.sprung, true;
        return e.weg = norm(d), true;
    }
    if (z.maul != GM_KLEMMT || wurf >= int(50 + 50 * k)) return false;
    const auto& g = ge[size_t(boss.teil[0])];  // ran an den Zahn, neben den, der hält
    const bool fern = p.held == Held::Magier || p.held == Held::Schuetze;
    const V2 q{blick.z, -blick.x}, hin = g.pos + blick * (fern ? 5.5f : DICK + .5f) + q * (fern ? (i % 2 ? 2.4f : -2.4f) : (i % 2 ? 1.5f : -1.5f));
    const V2 d = hin - p.pos;
    e = Eingabe{};
    if (laenge(d) > .7f) return e.weg = norm(d), e.renn = laenge(d) > 5, true;
    (fern ? e.ziel : e.weg) = norm(g.pos - p.pos) * (fern ? 1.f : .3f);  // wer schießt, bleibt stehen
    e.angriff = fern && p.z == SZ::Angriff && p.ladung > 0 ? !p.voll : takt % 12 < 4, e.spezial = p.energie >= 100 && takt % 50 < 3;  // Kugeln und Pfeile voll aufgeladen
    return true;
}
}  // namespace sim
