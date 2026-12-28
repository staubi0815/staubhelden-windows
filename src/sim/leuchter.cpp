// 4-5 Der Knochenritter mit Ziel: Drei Kronleuchter hängen im Saal, jeder an einem Seil an der Rückwand. Steht der Ritter darunter und jemand haut das Seil durch,
// kracht der Leuchter auf ihn. Er gibt gern an und stellt sich dafür von selbst ins Licht, locken geht schneller
#include <algorithm>
#include <utility>
#include "sim.h"
namespace sim {
constexpr float WEIT = 2.9f;                    // so nah an der Mitte trifft der Leuchter
constexpr int FAELLT = 26, LIEGT = 120, HOCH = 50;
int Welt::leuchterUeber(V2 p) const {
    const int k = leuchterNah(p);
    return k >= 0 && laenge(ritter.leuchter[size_t(k)].ort - p) < WEIT ? k : -1;
}
bool Welt::leuchterReif(int k) const { return ritter.leuchter[size_t(k)].z == LZ_HAENGT && laenge(ritter.leuchter[size_t(k)].ort - ge[size_t(boss.teil[0])].pos) < WEIT; }
int Welt::leuchterNah(V2 p) const {
    int k = -1;
    for (int i = 0; i < int(ritter.leuchter.size()); i++)
        if (const auto& q = ritter.leuchter[size_t(i)]; q.z == LZ_HAENGT && (k < 0 || laenge(q.ort - p) < laenge(ritter.leuchter[size_t(k)].ort - p))) k = i;
    return k;
}
// Kurz, kurz, lang endet meist unter einem Leuchter, danach gibt er an. Das Schwert wirft er nur, wenn er schon darunter steht
int Welt::ritterWahl() const {
    const int n = (boss.zahl + boss.panzer.ko) % 3;
    if (aufgabe() == ZS::Kopf) return std::array{3, 0, 2}[size_t(n)];
    const V2 hier = ge[size_t(boss.teil[0])].pos;
    const int nah = leuchterNah(hier);
    if (boss.panzer.ohne > 150 || n == 1 || (nah >= 0 && laenge(ritter.leuchter[size_t(nah)].ort - hier) > 7)) return 4;  // von weit weg reichen drei Schritte nicht bis ins Licht
    return n == 2 && leuchterUeber(ge[size_t(boss.teil[0])].pos) >= 0 ? 2 : 0;
}
void Welt::leuchterStarten() {
    const V2 m = feldMitte(), h = feldHalb();
    for (int k = 0; k < int(ritter.leuchter.size()); k++) {
        auto& q = ritter.leuchter[size_t(k)];
        q = Leuchter{};
        q.ort = {m.x + float(k - 1) * h.x * .56f, m.z - h.z + 4.6f};
        q.haken = {q.ort.x - 2.9f, m.z - h.z + .9f};  // neben dem Leuchter, sonst verdeckt er das Seil
    }
}
void Welt::leuchterWeg() {
    for (auto& q : ritter.leuchter)
        if (q.seil >= 0) ge[size_t(q.seil)].lebt = false, q.seil = -1;
}
// Ein Schlag aufs Seil. Wahr: Es war eines
bool Welt::leuchterHieb(int i, int held, V2 richtung) {
    if (boss.art != BA::Knochenritter) return false;
    for (int k = 0; k < int(ritter.leuchter.size()); k++) {
        auto& q = ritter.leuchter[size_t(k)];
        if (q.seil != i) continue;
        auto& g = ge[size_t(i)];
        if (g.blitz > 0 || q.z != LZ_HAENGT || (held >= 0 && zielLaesst(held))) return true;  // ein verirrter Schuss vom Computerfreund nimmt niemandem das Seil weg
        g.blitz = 9;
        boss.panzer.prall.fill(0);
        if (held >= 0) sterneDazu(held, 3);
        q.trifft = leuchterReif(k);
        // Steht niemand darunter, reißt es erst beim zweiten Schlag: So fällt er nicht aus Versehen
        const bool kommt = boss.z == BZ::Angriff && boss.angriff == 4 && laenge(ge[size_t(boss.teil[0])].nach - q.ort) < 1;  // er ist schon unterwegs: Dann hält es, bis er da ist
        if (!q.trifft && (!q.riss || kommt)) {
            q.riss = 6 * TAKT;
            melde(EA::RiSeil, q.haken, float(held), El::Kein, richtung);
            if (held >= 0) melde(EA::ZielNein, sp[size_t(held)].pos, float(held), El::Kein, {float(int(ZS::Leuchter)), 0});  // gleich beim ersten Schlag: hier steht er nicht
            return true;
        }
        melde(EA::RiSeilAb, q.haken, float(held), El::Kein, richtung);
        q.z = LZ_FAELLT, q.t = 0, q.wer = held;
        if (q.trifft) {  // er schaut nach oben und bleibt vor Schreck stehen
            boss.panzer.seit = 0;
            for (auto& f : gf)
                if (f.von >= 0) f.lebt = false;
            for (auto& r : ritter.wurf) r.da = false;
            bossZustand(BZ::Luecke, FAELLT + 60);
            ritter.schreck = FAELLT + 60;
        }
        return true;
    }
    return false;
}
// Y am Seil zieht daran, das zählt wie ein Schlag. Wahr: Er stand an einem
bool Welt::leuchterZug(int i) {
    if (boss.art != BA::Knochenritter || aufgabe() != ZS::Leuchter) return false;
    const auto& p = sp[size_t(i)];
    for (auto& q : ritter.leuchter)
        if (q.seil >= 0 && laenge(q.haken - p.pos) < 2.2f) return leuchterHieb(q.seil, i, norm(q.haken - p.pos));
    return false;
}
void Welt::leuchterTakt() {
    if (zielArt() != ZM::Voll) return;
    auto& r = ritter;
    if (r.schreck > 0 && (--r.schreck, boss.z != BZ::Luecke)) r.schreck = 0;
    const bool dran = aufgabe() == ZS::Leuchter;
    for (int k = 0; k < int(r.leuchter.size()); k++) {
        auto& q = r.leuchter[size_t(k)];
        q.t++, q.riss = std::max(0, q.riss - 1);
        if (q.z == LZ_FAELLT && q.t >= FAELLT) {
            q.z = LZ_LIEGT, q.t = 0;
            melde(EA::RiLeuchter, q.ort, q.trifft ? 1.f : 0.f);
            for (int g = 0; g < MAX_GEGNER; g++)  // wer sonst darunter steht, bekommt Sternchen
                if (ge[size_t(g)].lebt && int(ge[size_t(g)].art) < ARTEN && laenge(ge[size_t(g)].pos - q.ort) < WEIT) betaeube(g, 120);
            if (std::exchange(q.trifft, false)) {
                r.nackt = true;  // der Schild fliegt davon
                panzerAb(ZS::Leuchter, ge[size_t(boss.teil[0])].pos, q.wer);
            }
        } else if (q.z == LZ_LIEGT && q.t >= LIEGT)
            q.z = LZ_STEIGT, q.t = 0;
        else if (q.z == LZ_STEIGT && q.t >= HOCH)
            q.z = LZ_HAENGT, q.t = 0;
        // Ein Körper am Seil: Daran lässt sich hauen, anvisieren und werfen
        const bool da = dran && aufgabe() == ZS::Leuchter && q.z == LZ_HAENGT;
        if (da && q.seil < 0) {
            if ((q.seil = teil(q.haken, .35f)) >= 0) ge[size_t(q.seil)].z = GZ::Pause, ge[size_t(q.seil)].dauer = 1 << 20;
        } else if (!da && q.seil >= 0)
            ge[size_t(q.seil)].lebt = false, q.seil = -1;
        if (q.seil >= 0) ge[size_t(q.seil)].pos = q.haken, ge[size_t(q.seil)].schub = {};
    }
}
// 4 Angeben: Er schreitet unter den nächsten Leuchter, reckt das Schwert und stampft am Ende auf
bool Welt::leuchterPose() {
    auto& b = boss;
    auto& r = ritter;
    auto& g = ge[size_t(b.teil[0])];
    if (b.t == 1) {
        const int nah = leuchterNah(g.pos);
        const V2 hin = nah >= 0 ? r.leuchter[size_t(nah)].ort : feldMitte();
        g.von = g.pos, g.nach = hin + V2{0, .5f};
        r.geht = std::clamp(int(laenge(g.nach - g.von) / (6.5f * DT)), 24, 76);
        r.steht = r.geht + 130 + (spielerzahl() == 1 ? 40 : 0) - 10 * int(stufe);
        if (laenge(g.nach - g.von) > .5f) g.blick = norm(g.nach - g.von);
    }
    if (b.t <= r.geht) {
        g.pos = g.von + (g.nach - g.von) * (float(b.t) / float(r.geht));
        if (b.t == r.geht) {
            g.blick = {0, 1};
            melde(EA::RiPose, g.pos);
            gefahr(GF::Kreis, g.pos, g.pos, 2.1f + .3f * float(spielerzahl()) + g.dick, 0, r.steht - r.geht, 1, bossWerte().schaden, b.teil[0]);
        }
        return false;
    }
    if (leuchterUeber(g.pos) < 0) return b.schritt = -1, true;  // hier hängt nichts mehr
    if (b.t < r.steht) return false;
    melde(EA::RiHieb, g.pos, 2, El::Kein, g.blick);
    b.schritt = -1;
    return true;
}
// Wen er gerade jagt, der stellt sich so ans Seil, dass der Leuchter dazwischenhängt. Die anderen halten sich bereit
bool Welt::leuchterComputer(int i, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (aufgabe() != ZS::Leuchter || (i != boss.ziel && gegnerBei(p.pos, 3.5f, true))) return false;
    const auto& r = ritter;
    const V2 o = ge[size_t(boss.teil[0])].pos;
    const int k = leuchterNah(o);
    if (k < 0 || leuchterReif(k)) return false;  // draufhauen kann er schon, siehe zielTeil
    for (auto& f : gf)
        if (f.lebt && f.t < f.ansage + f.dauer && f.trifft(p.pos)) return false;
    const V2 hin = r.leuchter[size_t(k)].haken + V2{i % 2 ? 1.1f : -1.1f, .8f + .4f * float(i / 2)};
    if (laenge(hin - p.pos) > .5f) e.weg = norm(hin - p.pos);
    else e.weg = {};
    return true;
}
}  // namespace sim
