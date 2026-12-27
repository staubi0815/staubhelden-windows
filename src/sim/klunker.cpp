// Der Klunkerkönig, Welle 31: der große Endboss der Arena. Er führt alle Waffen der Meister, springt hoch und lässt Sterne regnen. Zu Beginn jedes
// Drittels prallt alles an ihm ab (ziel.cpp): Mal wirft das Publikum Torten herein, mitten ins Gesicht damit, mal zerschlägt man die Edelsteine an seinem Mantel. Plan: docs/ARENA.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int SPRUNG_FLUG = 42, SAHNE = 170;
int Welt::klTraegt(int i) const {
    if (boss.art != BA::Klunkerkoenig) return -1;
    for (int k = 0; k < KL_TORTEN; k++)
        if (meister.torte[k].z == 3 && meister.torte[k].wer == i) return k;
    return -1;
}
void Welt::klTakt() {
    auto& b = boss;
    auto& m = meister;
    auto& g = ge[size_t(b.teil[0])];
    const bool ernst = b.z != BZ::Auftritt && b.z != BZ::Wandel && b.z != BZ::Befreit;
    if (b.z != BZ::Angriff || b.angriff != 6) m.sprung *= .7f;
    if (m.ruhe > 0) m.ruhe--;
    if (b.z == BZ::Befreit || b.z == BZ::Wandel) {
        m.panzer = false, m.ruhe = 0;
        for (auto& t : m.torte) t = {};
        if (b.z == BZ::Befreit) return;
    }
    if (ernst && b.phase > m.stand) {  // jedes Drittel holt er sich einen Großen dazu
        m.stand = b.phase;
        if (stufe != Stufe::Leicht || spielerzahl() > 1) starke.push_back(b.phase == 1 ? Art::Troll : Art::Magus);
    }
    if (const bool dran = aufgabe() == ZS::Torte; dran != m.panzer)
        if (m.panzer = dran, m.seit = 0; dran) melde(EA::KlGlanz, g.pos);
    klSteine();
    if (m.panzer && ernst) {
        m.seit++;
        int da = 0;
        for (auto& t : m.torte) da += t.z > 0;
        if (da < std::min(KL_TORTEN, 1 + spielerzahl() / 2) && m.seit % 100 == 20)
            for (auto& t : m.torte)
                if (!t.z) {
                    const V2 mi = feldMitte(), h = feldHalb();
                    const float a = zufall.f(0, 6.283f);
                    V2 hin = g.pos + V2{sinus(a), kosinus(a)} * zufall.f(4.5f, 7);
                    imFeld(hin, 1.5f);
                    t = {}, t.z = 1, t.o = hin, t.v = V2{hin.x > mi.x ? mi.x + h.x + 2 : mi.x - h.x - 2, mi.z - h.z - 1};  // v: von dort kommt sie
                    melde(EA::KlTorte, hin, 0, El::Kein, t.v);
                    break;
                }
    }
    for (auto& t : m.torte) {
        if (!t.z) continue;
        t.t++;
        if (t.z == 1 && t.t >= KL_FLUG) t.z = 2, t.t = 0, melde(EA::KlLiegt, t.o);
        if (t.z == 2) {
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv && sp[size_t(i)].z == SZ::Frei && sp[size_t(i)].last < 0 && klTraegt(i) < 0 && laenge(sp[size_t(i)].pos - t.o) < 1.05f) {
                    t.z = 3, t.wer = i, t.t = 0, melde(EA::KlNimmt, t.o, float(i));
                    break;
                }
            if (t.t > 15 * TAKT && !m.panzer) t.z = 0;
        } else if (t.z == 3) {
            const auto& p = sp[size_t(t.wer)];
            t.o = p.pos;
            if (!p.aktiv || p.z == SZ::Blase) t.z = 2, t.wer = -1, t.t = 0;
        } else if (t.z == 4) {
            t.o = t.o + t.v * DT, t.h = 1.6f * (1 - float(t.t) / float(t.dauer)) + 3 * float(t.t) / float(t.dauer) * (1 - float(t.t) / float(t.dauer));
            const bool trifft = laenge(t.o - g.pos) < 1 + g.dick;
            if (!trifft && t.t < t.dauer) continue;
            melde(EA::KlPlatsch, t.o, float(t.wer), El::Kein, {trifft ? 1.f : 0.f, 0});
            const int wer = t.wer;
            t = {};
            if (!trifft) continue;
            gutschrift(wer, 6);
            if (!m.panzer || !ernst) continue;
            m.panzer = m.los = false, m.ruhe = SAHNE;
            for (auto& x : m.flug) x.lebt = false;
            for (auto& x : gf)
                if (x.von >= 0) x.lebt = false;
            melde(EA::KlMatt, g.pos, float(wer));
            if (panzerAb(ZS::Torte, g.pos, wer) && panzerDa()) bossZustand(BZ::Luecke, 50);  // wischt sich die Sahne aus den Augen
            return;
        }
    }
}
// Zwei Edelsteine an seinem Mantel, links und rechts. Sie gehen mit ihm mit
void Welt::klSteine() {
    auto& m = meister;
    const auto& g = ge[size_t(boss.teil[0])];
    const V2 seite{g.blick.z, -g.blick.x};
    int soll = 0, da = 0;
    if (aufgabe() == ZS::Klunker) soll = zielStuecke() - zielFertig();
    for (int& t : m.stein) da += t >= 0;
    if (soll && !m.steine)
        for (int k = 0; k < soll; k++, da++) m.stein[size_t(k)] = teil(g.pos, .3f), m.herz[size_t(k)] = astHerzen();
    m.steine = soll;
    for (size_t k = 0; k < m.stein.size(); k++) {
        int& t = m.stein[k];
        if (t < 0) continue;
        auto& q = ge[size_t(t)];
        q.z = GZ::Pause, q.pos = g.pos + seite * ((k ? -1.f : 1.f) * (g.dick + 1.15f)) - g.blick * .2f;
        if (da > soll) q.lebt = false, t = -1, da--, melde(EA::KlSplittert, q.pos, -1);  // ein Freund oder ein Riese hat ihn zerbrochen
    }
}
bool Welt::klStein(int i) const { return aufgabe() == ZS::Klunker && std::find(meister.stein.begin(), meister.stein.end(), i) != meister.stein.end(); }
bool Welt::klHieb(int i, int held, V2 richtung) {  // jeder Schlag zählt gleich
    if (!klStein(i)) return false;
    auto& m = meister;
    auto& g = ge[size_t(i)];
    const size_t k = size_t(std::find(m.stein.begin(), m.stein.end(), i) - m.stein.begin());
    if (g.blitz > 0) return true;
    g.blitz = 9, boss.panzer.seit = 0, boss.panzer.prall.fill(0);
    if (held >= 0) sterneDazu(held, 3);
    melde(EA::KlHieb, g.pos, float(held), El::Kein, richtung);
    if ((m.herz[k] -= ksVoll ? 2 : 1) > 0) return true;
    const V2 o = g.pos;
    m.stein[k] = -1, g.lebt = false, m.steine--;
    melde(EA::KlSplittert, o, float(held));
    panzerAb(ZS::Klunker, o, held);
    return true;
}
void Welt::klWirft(int i) {
    auto& t = meister.torte[klTraegt(i)];
    auto& p = sp[size_t(i)];
    const V2 d = p.ziel - p.pos;  // dorthin, wo der Zielring lag
    if (laenge(d) > .3f) p.blick = norm(d);
    t.z = 4, t.t = 0, t.dauer = 12 + int(laenge(d) * 2.6f), t.o = p.pos, t.v = d * (1 / (float(t.dauer) * DT)), t.h = 1.5f + p.y;
    melde(EA::KlWirft, p.pos, float(i));
}
// 6 Riesensprung mit Bodenwelle, je Drittel einmal mehr. 7 Sternenregen, danach ist er außer Puste
bool Welt::klunker(int a) {
    auto& b = boss;
    auto& m = meister;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe);
    auto& g = ge[size_t(nr)];
    if (a == 6) {
        const int je = b.schritt ? std::max(ansagezeit(w.br.klein), 46) : b.ansage, flug = std::min(SPRUNG_FLUG, je - 4);
        if (b.t == 1) {
            const int z = b.schritt ? bossZiel() : b.ziel;
            g.von = g.pos, g.nach = z >= 0 ? sp[size_t(z)].pos : feldMitte();
            imFeld(g.nach, 1 + g.dick), g.blick = norm(g.nach - g.pos + V2{0, .01f}), b.nach = g.nach;
            gefahr(GF::Kreis, g.nach, g.nach, 2.4f, 0, je, 1, schaden + 1, nr);
            gefahr(GF::Ring, g.nach, g.nach, 8, 1.6f, je + 1, 50, schaden, nr);
        }
        const float f = std::clamp(float(b.t - je + flug) / float(flug), 0.f, 1.f);
        if (b.t == je - flug + 1) melde(EA::KlSprung, g.pos);
        g.pos = g.von + (g.nach - g.von) * f, m.sprung = 5.2f * sinus(f * 3.1416f);
        if (b.t == je) m.sprung = 0, melde(EA::KlLandet, g.pos), melde(EA::BossWirkt, g.pos, 4);
        if (b.t < je + (b.schritt < b.phase ? 22 : 12)) return false;
        if (++b.schritt <= b.phase) {
            b.t = 0;
            return false;
        }
        meisterMatt(w.br.luecke[size_t(st)] * 6 / 5);
        return true;
    }
    const int lang = 130 + 40 * b.phase, jede = std::max(6, (stufe == Stufe::Leicht ? 22 : 17 - 2 * st) - 2 * spielerzahl());
    if (b.t == 1) melde(EA::KlRegen, g.pos);
    if (b.t < lang && b.t % jede == 2) {
        const V2 mi = feldMitte(), h = feldHalb();
        V2 q = mi + V2{zufall.f(-h.x, h.x), zufall.f(-h.z, h.z)};
        if (const int i = int(zufall.n() % MAX_SPIELER); sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase) q = sp[size_t(i)].pos + V2{zufall.f(-1.6f, 1.6f), zufall.f(-1.6f, 1.6f)};
        imFeld(q, .6f);
        if (auto* f = gefahr(GF::Kreis, q, q + V2{5, -3}, 1.3f, 0, b.ansage, 1, schaden, -1)) f->apfel = f->stern = true;
    }
    if (b.t < lang + b.ansage) return false;
    meisterMatt(w.br.luecke[size_t(st)] * 5 / 4);
    return true;
}
bool Welt::klComputer(int i, float koennen, Eingabe& e) const {
    if (boss.art != BA::Klunkerkoenig || !bossKampf() || boss.z == BZ::Befreit || wellenPause > 0) return false;
    const auto& p = sp[size_t(i)];
    if (p.z != SZ::Frei) return false;
    const V2 d = ge[size_t(boss.teil[0])].pos - p.pos;
    if (klTraegt(i) >= 0) {
        if (laenge(d) < 6.5f || p.zielt > 0) return ringComputer(i, .5f + .5f * koennen, ge[size_t(boss.teil[0])].pos, e);
        e.ziel = e.weg = norm(d);
        return true;
    }
    if (!meister.panzer || zielLaesst(i) || float((uint32_t(meister.seit / 200 + i * 7) * 2654435761u >> 16) % 100) > 35 + 65 * koennen) return false;
    for (auto& t : meister.torte) {
        if (t.z != 2) continue;
        bool naeher = false;
        for (int j = 0; j < MAX_SPIELER; j++) naeher |= j != i && sp[size_t(j)].aktiv && sp[size_t(j)].computer && sp[size_t(j)].z == SZ::Frei && klTraegt(j) < 0 && laenge(sp[size_t(j)].pos - t.o) < laenge(p.pos - t.o);
        if (naeher) continue;
        e.weg = norm(t.o - p.pos);
        return true;
    }
    return false;
}
}  // namespace sim
