// 4-5 Der Knochenritter: Vorn ist die Rüstung dick, hinten offen. Steckt sein Schwert fest, ist er für alle verwundbar. In der zweiten Hälfte
// hüpft sein Kopf davon und ruft dem Körper zu, wohin er soll. Wer den Kopf trifft, bringt den Körper ins Stolpern
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float VORN[STUFEN] = {.55f, .4f, .35f, .3f}, DREHT[STUFEN] = {.009f, .013f, .016f, .02f};
constexpr float WURF_TEMPO = 10.5f, HUPF = 22;
V2 RiWurf::ort(int t) const {
    const int hier = t - start;
    if (hier <= 0) return ab;
    if (hier < hin) return ab + (aus - ab) * (float(hier) / float(hin));
    if (hier < hin + halt) return aus;
    return aus + (ab - aus) * std::min(1.f, float(hier - hin - halt) / float(hin));
}
void Welt::ritterStarten() {
    ritter = Ritter{};
    leuchterStarten();
    if (haltepunkt) ritterKopfAb();
}
void Welt::ritterKopfAb() {
    auto& r = ritter;
    const auto& g = ge[boss.teil[0]];
    boss.teil[1] = teil(g.pos, 0);
    r.ab = true, r.kopf = r.von = g.pos, r.huepft = 0;
    r.nach = g.pos + norm(feldMitte() + V2{2, 1.5f} - g.pos) * 2.6f;
    imFeld(r.nach, .7f);
    melde(EA::RiKopfAb, g.pos);
}
// Läuft immer mit: der hüpfende Kopf
void Welt::ritterTakt() {
    auto& b = boss;
    auto& r = ritter;
    const auto& g = ge[b.teil[0]];
    if (zielFest() && b.phase && !r.ab && (b.z == BZ::Laeuft || b.z == BZ::Angriff)) ritterKopfAb();
    leuchterTakt();
    if (r.sitzt > 0 && (--r.sitzt, b.z != BZ::Luecke)) r.sitzt = 0;
    if (b.z == BZ::Wandel) r.nackt = false;
    if (b.z != BZ::Angriff) {
        r.wache = false;
        for (auto& q : r.wurf) q.da = false;
        for (auto& f : gf)  // hört der Wirbel vorzeitig auf, geht sein Kreis mit
            if (f.zeigt && f.von == b.teil[0]) f.lebt = false;
    }
    if (r.ruhe > 0) r.ruhe--;
    if (!r.ab || b.teil[1] < 0) return;
    if (b.z == BZ::Befreit) {  // hüpft zurück auf seine Schultern
        const float f = std::clamp(float(b.t - 24) / 40.f, 0.f, 1.f);
        if (b.t <= 24) r.von = r.kopf;
        r.kopf = r.von + (b.von - r.von) * f, r.hoch = 2.1f * f + 4 * f * (1 - f);
        return;
    }
    if (r.huepft >= 0) {
        const float f = float(++r.huepft) / HUPF;
        r.kopf = r.von + (r.nach - r.von) * f, r.hoch = 4.4f * f * (1 - f);
        if (f >= 1) r.huepft = -1, r.hoch = 0, r.t = 20 + int(zufall.n() % 16);
    } else {
        r.kopf = r.kopf + r.v * DT, r.v = r.v * .965f;
        if (laenge(r.v) < .7f && b.z != BZ::Wanken && --r.t <= 0) {  // weg vom nächsten Helden, aber in der Nähe des Körpers
            int nah = -1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && sp[i].z != SZ::Blase && (nah < 0 || laenge(sp[i].pos - r.kopf) < laenge(sp[nah].pos - r.kopf))) nah = i;
            const float dreh = zufall.f(0, 6.283f), weit = 3.6f + .9f * float(spielerzahl());
            V2 will = V2{sinus(dreh), kosinus(dreh)} * .8f;
            if (nah >= 0 && laenge(sp[nah].pos - r.kopf) < 4.5f) will = will + norm(r.kopf - sp[nah].pos) * 1.4f;
            if (laenge(r.kopf - g.pos) > weit) will = will + norm(g.pos - r.kopf) * 1.2f;
            r.von = r.kopf, r.nach = r.kopf + norm(will) * 1.9f, r.huepft = 0;
            imFeld(r.nach, .7f);
        }
    }
    const V2 vorher = r.kopf;
    imFeld(r.kopf, .6f);
    if (r.kopf.x != vorher.x) r.v.x *= -.8f;
    if (r.kopf.z != vorher.z) r.v.z *= -.8f;
    if (const V2 d = r.kopf - g.pos; b.z != BZ::Wandel && r.huepft < 0 && laenge(d) < 1.1f + g.dick)
        r.kopf = g.pos + (laenge(d) > .02f ? norm(d) : V2{1, 0}) * (1.1f + g.dick), imFeld(r.kopf, .6f);
    ge[b.teil[1]].pos = r.kopf;
}
// Mit Ziel zählt jeder Treffer auf den Kopf: Der Körper klappt kurz zusammen
bool Welt::ritterKopfHieb(int i, int held, V2 richtung, Ha) {
    auto& r = ritter;
    if (boss.art != BA::Knochenritter || !r.ab || i != boss.teil[1]) return false;
    if (r.ruhe > 0) return true;
    const bool dran = aufgabe() == ZS::Kopf;
    r.ruhe = dran ? 150 : 26, r.huepft = -1, r.hoch = 0, r.t = 30;  // danach verschnauft er, sonst wäre es im Nu vorbei
    r.v = norm(richtung) * 9.f;
    ge[size_t(i)].blitz = 9;
    if (held >= 0) sterneDazu(held, 3);
    melde(EA::RiKopf, r.kopf, float(held));
    if (!dran) return true;
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    for (auto& q : r.wurf) q.da = false;
    bossZustand(BZ::Luecke, 80), r.sitzt = 80;
    melde(EA::RiStolpert, ge[size_t(boss.teil[0])].pos, float(held));
    panzerAb(ZS::Kopf, r.kopf, held);
    return true;
}
// Ein Treffer auf den Körper oder den Kopf. Wahr: schon erledigt, kostet kein Leben
bool Welt::ritterTreffer(int i, int held, V2 richtung, Ha art, float& f) {
    auto& b = boss;
    if (b.art != BA::Knochenritter) return false;
    auto& r = ritter;
    auto& g = ge[i];
    if (r.ab && i == b.teil[1] && hatZiel() && b.z == BZ::Wanken) return false;  // er liegt: Auch auf den Kopf zählt jeder Schlag
    if (r.ab && i == b.teil[1]) {  // kullert davon wie ein Ball
        if (r.ruhe) return true;
        r.ruhe = art == Ha::Neben ? 70 : 26, r.huepft = -1, r.hoch = 0, r.t = 30;
        r.v = norm(richtung) * 9.f;
        gutschrift(held, 3);
        melde(EA::RiKopf, r.kopf, float(held));
        if (b.z != BZ::Angriff || b.angriff != 3) {
            bossWanken(.14f);
            return true;
        }
        for (auto& q : gf)
            if (q.von >= 0) q.lebt = false;
        b.wanken = 0, b.folge = -1, b.lohn = true;
        melde(EA::RiStolpert, ge[b.teil[0]].pos, float(held));
        melde(EA::BossWankt, ge[b.teil[0]].pos);
        bossZustand(BZ::Wanken, w.br.wanken);
        return true;
    }
    if (b.z == BZ::Wanken) return false;
    const bool hinten = punkt(norm(richtung), g.blick) > .25f;
    const float teilt = .55f + .45f * float(spielerzahl());
    if (r.wache && !hinten && art != Ha::Neben) {  // am Schild kommt nichts vorbei
        if (g.blitz <= 0) melde(EA::RiKling, g.pos + g.blick * .9f, float(held), El::Kein, {1, 0}), r.prall++;
        g.blitz = 6;
        return true;
    }
    if (hinten) {
        if (art != Ha::Neben) bossWanken((r.wache ? .24f : .08f) / teilt);
        return false;
    }
    if (b.phase) return false;  // die Rüstung ist aufgesprungen
    f *= VORN[int(stufe)];
    if (art != Ha::Neben) {
        if (g.blitz <= 0) melde(EA::RiKling, g.pos + g.blick * .7f, float(held));
        bossWanken(.03f / teilt);
    }
    return false;
}
// Stehen mehrere da, regnet es Kerzen: Auf Mittel und schwerer reicht es nicht, wenn einer ausweicht
void Welt::ritterKerzen(int ansage) {
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase) gefahr(GF::Kreis, sp[size_t(i)].pos, sp[size_t(i)].pos, 1.8f + .1f * float(stufe), 0, ansage, 1, bossWerte().schaden, boss.teil[0]);
}
// 0 Kurz, kurz, lang, 1 Schildwache, 2 Wiederkomm-Schwert, 3 Blindwirbel (erst wenn der Kopf ab ist), 4 Angeben (nur mit Ziel, leuchter.cpp)
bool Welt::knochenritter() {
    auto& b = boss;
    auto& r = ritter;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe), klein = std::max(ansagezeit(w.br.klein), 26);
    auto& g = ge[nr];
    if (b.angriff == 4) return leuchterPose();
    if (zielFest() && b.angriff > 1 && (b.t == 24 || (b.t == 72 && zielGruppe() > 1)) && stufe != Stufe::Leicht && zielGruppe() > 0) ritterKerzen(std::max(klein, 40));
    auto anvisiert = [&](int wer) { return wer >= 0 ? sp[wer].pos : feldMitte(); };
    if (b.angriff == 0) {
        const bool lang = b.schritt == 2;
        const int je = !b.schritt ? b.ansage : lang ? klein + 14 + (st > 1 ? 22 : 0) : klein;  // auf Schwer lässt er sich beim letzten Zeit
        if (b.t == 1) {
            if (b.ziel < 0 || !sp[b.ziel].aktiv || sp[b.ziel].z == SZ::Blase) bossZiel();
            const V2 d = anvisiert(b.ziel) - g.pos;
            g.blick = norm(d);
            g.von = g.pos, g.nach = g.pos + g.blick * std::clamp(laenge(d) - 2.f - g.dick, 0.f, lang ? 1.2f : 2.4f);
            if (aufgabe() == ZS::Leuchter)  // mit Ziel zieht es ihn dabei ins Licht
                if (const int k = leuchterNah(g.pos); k >= 0) {
                    const V2 zum = r.leuchter[size_t(k)].ort - g.pos;
                    g.nach = g.pos + norm(zum) * std::min(laenge(zum), b.schritt ? lang ? 1.2f : 2.6f : 6.5f);
                }
            imFeld(g.nach, .5f + g.dick);
            if (lang) {
                V2 bis = rand(g.nach, g.blick, .3f);
                if (laenge(bis - g.nach) > 8.5f) bis = g.nach + g.blick * 8.5f;
                if (laenge(bis - g.nach) < 2.4f) bis = g.nach + g.blick * 2.4f;
                gefahr(GF::Bahn, g.nach + g.blick * .4f, bis, 1, .85f, je, 1, schaden + 1, nr);
                if (zielFest())  // im Abenteuer bekommt jeder seine eigene Bahn
                    for (int i = 0; i < MAX_SPIELER; i++) {
                        const V2 zu = norm(sp[i].pos - g.nach);
                        if (i == b.ziel || !sp[i].aktiv || sp[i].z == SZ::Blase || punkt(zu, g.blick) > .85f) continue;
                        gefahr(GF::Bahn, g.nach + zu * .4f, g.nach + zu * std::min(8.5f, laenge(rand(g.nach, zu, .3f) - g.nach)), 1, .85f, je, 1, schaden + 1, nr);
                    }
            } else
                gefahr(GF::Faecher, g.nach, g.blick, 3.1f + g.dick, .35f, je, 1, schaden, nr);
            if (zielFest() && !lang)  // der Saal bebt: Auf alle anderen fallen Kerzen
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (i != b.ziel && sp[i].aktiv && sp[i].z != SZ::Blase) gefahr(GF::Kreis, sp[i].pos, sp[i].pos, 1.8f + .1f * float(st), 0, je, 1, schaden, nr);
        }
        g.pos = g.von + (g.nach - g.von) * std::min(1.f, float(b.t) / (float(je) * .6f));
        if (b.t == je) melde(EA::RiHieb, g.pos, float(b.schritt), El::Kein, g.blick);
        if (b.t < je + 9) return false;
        if (++b.schritt < 3) {
            b.t = 0;
            return false;
        }
        b.lohn = false;
        if (zielFest()) return bossZustand(BZ::Luecke, spielerzahl() == 1 ? 110 : 80), true;  // am Panzer nützt das nur, wenn ein Leuchter über ihm hängt
        r.luecke = true, bossZustand(BZ::Wanken, w.br.luecke[st] * 6 / 5);  // das Schwert steckt im Boden
        return true;
    }
    if (b.angriff == 1) {
        if (b.t == 1) r.wache = true, r.prall = r.steht = r.seit = 0, melde(EA::RiWache, g.pos);
        if (!b.schritt) {
            int nah = -1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && sp[i].z != SZ::Blase && !versteckt(i) && (nah < 0 || laenge(sp[i].pos - g.pos) < laenge(sp[nah].pos - g.pos))) nah = i;
            const V2 d = anvisiert(nah) - g.pos;
            const float ist = arctan2(g.blick.x, g.blick.z), ab = std::remainder(arctan2(d.x, d.z) - ist, 6.2832f);
            const float dreh = DREHT[st] * (g.frost > 0 ? .5f : 1.f), neu = ist + std::clamp(ab, -dreh, dreh);
            g.blick = {sinus(neu), kosinus(neu)};
            if (laenge(d) > 1.6f + g.dick) g.pos = g.pos + g.blick * (.8f * DT);
            imFeld(g.pos, .5f + g.dick);
            r.steht = laenge(d) < 2.6f + g.dick && std::fabs(ab) < .6f ? r.steht + 1 : 0;
            if (b.t > 40 && (r.prall >= 5 || r.steht > 80)) {  // wer vorn steht, bekommt den Schild
                b.schritt = 1, r.seit = b.t;
                gefahr(GF::Faecher, g.pos, g.blick, 2.7f + g.dick, .4f, klein, 1, schaden, nr);
            }
        } else if (b.t == r.seit + klein) {
            melde(EA::RiStoss, g.pos, 0, El::Kein, g.blick);
            for (auto& p : sp)
                if (const V2 d = p.pos - g.pos; p.aktiv && p.z != SZ::Blase && p.z != SZ::Schild && laenge(d) < 2.9f + g.dick && punkt(norm(d), g.blick) > .4f)
                    p.schub = p.schub + g.blick * 9.f;
        } else if (b.t > r.seit + klein + 24)
            b.schritt = 0, r.prall = r.steht = 0;
        if (b.t < 250 + 20 * st || b.schritt) return false;
        r.wache = false, b.schritt = -1;
        return true;
    }
    if (b.angriff == 2) {
        const int viele = (b.phase || (zielFest() && spielerzahl() > 1)) && st > 0 && !r.nackt ? 2 : 1;  // später fliegt auch der Schild
        if (b.t == 1) {
            V2 erst;
            r.ende = 0;
            for (int k = 0; k < viele; k++) {
                V2 d = norm(anvisiert(k ? bossZiel() : b.ziel) - g.pos);
                if (laenge(d) < .5f) d = {0, 1};
                if (k && punkt(d, erst) > .8f) {  // nicht beide in dieselbe Richtung
                    const float s = zufall.n() % 2 ? .75f : -.75f;
                    d = {erst.x * kosinus(s) - erst.z * sinus(s), erst.x * sinus(s) + erst.z * kosinus(s)};
                }
                V2 bis = rand(g.pos, d, .7f);
                if (laenge(bis - g.pos) < 3.5f) d = norm(feldMitte() - g.pos), bis = rand(g.pos, d, .7f);
                if (laenge(bis - g.pos) > 10.5f) bis = g.pos + d * 10.5f;
                if (!k) erst = g.blick = d;
                auto& q = r.wurf[size_t(k)];
                q.da = true, q.ab = g.pos + d * (.5f + g.dick), q.aus = bis;
                q.start = b.ansage + k * 26, q.halt = 28;
                q.hin = std::max(8, int(laenge(q.aus - q.ab) / (WURF_TEMPO * DT)));
                gefahr(GF::Bahn, q.ab, q.aus, 1, .7f, q.start, q.hin, schaden, nr);
                gefahr(GF::Kreis, q.aus, q.aus, 1.25f, 0, q.start + q.hin, q.halt, schaden, nr);
                gefahr(GF::Bahn, q.aus, q.ab, 1, .7f, q.start + q.hin + q.halt, q.hin, schaden, nr);
                r.ende = std::max(r.ende, q.start + 2 * q.hin + q.halt);
            }
        }
        for (int k = 0; k < viele; k++) {
            auto& q = r.wurf[size_t(k)];
            if (b.t == q.start) melde(EA::RiWirft, g.pos, float(k));
            if (b.t == q.start + q.hin + q.halt) melde(EA::RiZurueck, q.aus, float(k));
            if (q.da && b.t >= q.start + 2 * q.hin + q.halt) q.da = false, melde(EA::RiFaengt, g.pos, float(k));
        }
        if (b.t < r.ende + 6) return false;
        b.schritt = -1;
        return true;
    }
    // Blindwirbel: Der Körper dreht sich dorthin, wohin der Kopf ruft
    const int nun = b.t - b.ansage;
    const float weit = 1.35f + g.dick;
    if (b.t == 1) {
        r.getroffen = 0, r.lauf = {};
        if (auto* f = gefahr(GF::Kreis, g.pos, g.pos, weit + .3f, 0, b.ansage, 300 + 40 * st, 0, nr)) f->zeigt = true;
        melde(EA::RiWirbelt, g.pos);
    }
    if (nun <= 0) return false;
    if (nun % 95 == 1) bossZiel(), melde(EA::RiRuft, r.kopf, float(zufall.n() % 4));
    if (b.ziel >= 0) r.lauf = r.lauf + (norm(sp[b.ziel].pos - g.pos) * (2.1f + .35f * float(st)) - r.lauf) * .04f;
    g.pos = g.pos + r.lauf * (DT * (g.frost > 0 ? .6f : 1.f));
    imFeld(g.pos, .5f + g.dick);
    for (auto& f : gf)
        if (f.lebt && f.zeigt && f.von == nr) f.pos = f.nach = g.pos;
    if (nun % 40 == 0) r.getroffen = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || p.z == SZ::Blase || (r.getroffen >> i & 1) || laenge(p.pos - g.pos) > weit + .25f) continue;
        r.getroffen |= 1 << i;
        const V2 weg = norm(p.pos - g.pos);
        if (p.z == SZ::Schild && punkt(p.blick, weg) < -.1f) {  // vom Schild prallt er ab
            p.geblockt++, r.lauf = weg * -5.f;
            gutschrift(i, 3);
            melde(EA::Block, p.pos + p.blick * .7f);
            bossWanken(.2f);
            if (b.z != BZ::Angriff) return true;
            continue;
        }
        schadeSpieler(i, schaden, g.pos, -1);
        if (p.z != SZ::Rolle) p.schub = p.schub + weg * 7.f;
    }
    if (nun < 300 + 40 * st && (!zielFest() || aufgabe() == ZS::Kopf)) return false;  // ist der Kopf schon getroffen, hört er gleich auf
    b.lohn = false;
    if (zielFest()) return bossZustand(BZ::Luecke, 60), r.sitzt = 60, true;
    r.luecke = true, bossZustand(BZ::Wanken, w.br.luecke[st]);  // ganz schwindlig
    return true;
}
// Beim Wirbel läuft der Nächste zum Kopf. Steht er hinter dem Schild, gehen alle außen herum
bool Welt::ritterComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    if (boss.art != BA::Knochenritter || !bossKampf() || p.z == SZ::Blase || p.z == SZ::Schild || wellenPause > 0 || boss.z == BZ::Befreit) return false;
    const auto& r = ritter;
    const auto& g = ge[boss.teil[0]];
    const uint32_t h = uint32_t(takt / 50) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    if (float((h >> 7) % 1000) / 1000 > .3f + .7f * koennen) return false;
    const bool nahkampf = p.held == Held::Ritter || p.held == Held::Schnitzer;
    auto herum = [&](V2 dort) {  // nicht durch den Körper hindurch
        const V2 zu = norm(dort - p.pos), d = g.pos - p.pos;
        const float vorn = punkt(d, zu), quer = d.x * zu.z - d.z * zu.x;
        if (vorn > 0 && vorn < 5 && std::fabs(quer) < 2.4f + g.dick) return norm(zu + V2{-zu.z, zu.x} * (quer > 0 ? 1.1f : -1.1f));
        return zu;
    };
    if (leuchterComputer(i, e)) return true;
    if (r.ab && ((boss.z == BZ::Angriff && boss.angriff == 3) || aufgabe() == ZS::Kopf)) {
        if (aufgabe() == ZS::Kopf && (r.ruhe > 0 || zielLaesst(i))) return false;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != i && sp[k].aktiv && sp[k].z != SZ::Blase && laenge(sp[k].pos - r.kopf) < laenge(p.pos - r.kopf)) return false;
        const V2 d = r.kopf - p.pos;
        e.weg = laenge(d) > (nahkampf ? 1.5f : 4.f) ? herum(r.kopf) : norm(d) * .2f;
        if (laenge(d) < (nahkampf ? 1.9f : 5.f)) e.ziel = norm(d), e.angriff = takt % 10 < 5;
        return true;
    }
    if (boss.z == BZ::Wanken || zielFest() || (!r.wache && (boss.phase || boss.ziel == i))) return false;
    const V2 d = p.pos - g.pos;
    if (punkt(norm(d), g.blick) < -.45f) return false;  // steht schon hinter ihm
    const float soll = (nahkampf ? 2.1f : 4.f) + g.dick, l = laenge(d);
    const V2 quer{d.z, -d.x};
    e.weg = norm(norm(quer) * (punkt(quer, g.blick) > 0 ? -1.f : 1.f) + norm(d) * std::clamp(soll - l, -1.f, 1.f));
    return true;
}
}  // namespace sim
