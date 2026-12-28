// W-6 „Nimbus, der Himmelswal“: drei Hausmittel gegen Schluckauf. Luft anhalten (auf dem Rücken), trinken (vor dem Maul), erschrecken (im Bauch der Urstaub).
// Der Rahmen (K.O., Runden) ist der Bossbaustein in ziel.cpp. Bauplan: docs/LEVEL-W-6.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float SEIL_GREIFT = 1.5f, SOG = 1.5f, FOLGT = 2.3f, WELLE_WEIT = 15;
constexpr int HOLT = 168, SAUGT = 150, TAUSCH = 9 * TAKT, REIHEN = 4;
static const ZielPlan TEILE[NI_TEILE + MAX_SPIELER - 1] = {
    {BA::Nimbus, {{ZS::Luft, ZS::Luft}, {ZS::Luft, ZS::Luft}}, {{NI_WELLE}, {NI_WELLE}}, Art::Knochling},
    {BA::Nimbus, {{ZS::Schluck, ZS::Schluck, ZS::Schluck}, {ZS::Schluck, ZS::Schluck, ZS::Schluck, ZS::Schluck}}, {{NI_REGEN}, {NI_REGEN}}, Art::Knochling},
    // Im Bauch: je Held ein Schatten
    {BA::Nimbus, {{ZS::Schatten}, {ZS::Schatten}}, {{NI_REGEN}, {NI_REGEN}}, Art::Knochling},
    {BA::Nimbus, {{ZS::Schatten, ZS::Schatten}, {ZS::Schatten, ZS::Schatten}}, {{NI_REGEN}, {NI_REGEN}}, Art::Knochling},
    {BA::Nimbus, {{ZS::Schatten, ZS::Schatten, ZS::Schatten}, {ZS::Schatten, ZS::Schatten, ZS::Schatten}}, {{NI_REGEN}, {NI_REGEN}}, Art::Knochling},
    {BA::Nimbus, {{ZS::Schatten, ZS::Schatten, ZS::Schatten, ZS::Schatten}, {ZS::Schatten, ZS::Schatten, ZS::Schatten, ZS::Schatten}}, {{NI_REGEN}, {NI_REGEN}}, Art::Knochling},
};
const ZielPlan* Welt::niPlan() const { return &TEILE[nimbus.teil < NI_BAUCH ? nimbus.teil : NI_BAUCH + std::clamp(spielerzahl(), 1, MAX_SPIELER) - 1]; }

// ---------- Aufbau ----------
void Welt::nimbusStarten() {
    nimbus = Nimbus{};
    auto& s = nimbus;
    s.teil = plan.kampf[size_t(kampf)].nimbus;
    winde = Winde{}, winde.zahl = 0;
    const V2 m = feldMitte(), h = feldHalb();
    s.seil = {{{m.x - h.x * .58f, m.z - h.z * .52f}, {m.x + h.x * .58f, m.z - h.z * .52f}, {m.x - h.x * .58f, m.z + h.z * .52f}, {m.x + h.x * .58f, m.z + h.z * .52f}}};
    auto& g = ge[size_t(boss.teil[0])];
    g.pos = s.teil == NI_RUECKEN ? m : s.teil == NI_MAUL ? V2{m.x + h.x - 1.3f, m.z} : V2{m.x, m.z - h.z * .3f};
    g.blick = s.teil == NI_MAUL ? V2{-1, 0} : V2{0, 1};
    if (s.teil == NI_MAUL)
        for (int k = 0; k < WI_KISSEN; k++) winde.kissen[size_t(k)].z = 1, winde.kissen[size_t(k)].t = 25 - 9 * k, winde.kissen[size_t(k)].o = wiKissenOrt(k);
}
bool Welt::niDa(int teil) const { return boss.art == BA::Nimbus && nimbus.teil == teil; }
int Welt::niAn() const { return boss.art == BA::Nimbus && boss.z == BZ::Angriff ? boss.angriff : -1; }
bool Welt::niHolt() const { return niDa(NI_RUECKEN) && niAn() == NI_HOLT && boss.t <= boss.ansage; }                     // jetzt an die Seile
bool Welt::niSaugt() const { return niDa(NI_MAUL) && niAn() == NI_HOLT && boss.t > 18 && boss.t < boss.ansage; }  // das Maul steht offen
int Welt::niStehen() const {
    int n = 0;
    for (auto& p : sp) n += p.aktiv && p.z != SZ::Blase && p.z != SZ::Haufen;
    return n;
}
int Welt::niFest() const {
    int n = 0;
    for (int w : nimbus.wer) n += w >= 0;
    return n;
}
void Welt::niBereit() {  // vor jeder Runde
    auto& s = nimbus;
    s.wer = {-1, -1, -1, -1}, s.uhr = 100, s.dran = -1, s.tausch = 0, s.dreh = 0;
    for (auto& q : s.schatten)
        if (q.ge >= 0) ge[size_t(q.ge)].lebt = false, q.ge = -1;
    if (s.teil != NI_BAUCH) return;
    const int fehlen = zielStuecke() - zielFertig();  // nach einem K.O. kommt die Aufgabe kürzer
    int n = 0;
    for (int i = 0; i < MAX_SPIELER && n < fehlen; i++) {
        if (!sp[size_t(i)].aktiv) continue;
        auto& q = s.schatten[size_t(n)];
        const float a = float(n) * 1.5708f + .8f;
        q = {}, q.wem = i, q.leben = niHerzen();
        q.ge = teil(feldMitte() + V2{sinus(a) * feldHalb().x * .5f, kosinus(a) * feldHalb().z * .45f}, .4f);
        n++;
    }
    melde(EA::NiSchatten, feldMitte());
}
int Welt::niHerzen() const { return astHerzen() + (hart() ? 5 : 2); }
static void ausWeg(std::array<Gefahr, MAX_GEFAHREN>& gf, int von) {
    for (auto& f : gf)
        if (f.lebt && f.von == von) f.lebt = false;
}

// ---------- Läuft immer mit ----------
void Welt::nimbusTakt() {
    auto& b = boss;
    auto& s = nimbus;
    if (b.z == BZ::Befreit) return;
    for (auto& w : s.wer)
        if (w >= 0 && (!niHolt() || !sp[size_t(w)].aktiv || sp[size_t(w)].z != SZ::Frei || sp[size_t(w)].stemmt <= 0)) w = -1;
    if (s.teil == NI_MAUL) kissenTakt();
    if (s.teil == NI_BAUCH) schattenTakt();
}
// Der Schatten sieht aus wie wem, und genau der trifft ihn nicht. Steht sonst keiner mehr, darf er doch
bool Welt::niTrifft(int k, int held) const { return nimbus.schatten[size_t(k)].wem != held || niStehen() < 2; }
int Welt::niSchattenVon(int g) const {
    if (niDa(NI_BAUCH))
        for (int k = 0; k < MAX_SPIELER; k++)
            if (nimbus.schatten[size_t(k)].ge == g) return k;
    return -1;
}
void Welt::schattenTakt() {
    auto& s = nimbus;
    if (!panzerDa()) return;
    if (boss.phase && spielerzahl() > 1) {  // zweite Runde: Alle paar Sekunden tauschen die Schatten ihr Aussehen
        if (++s.tausch == TAUSCH - 70) melde(EA::NiFlackert, feldMitte());
        if (s.tausch >= TAUSCH) {
            s.tausch = 0;
            std::array<int, MAX_SPIELER> neu{};
            for (int k = 0; k < MAX_SPIELER; k++) {
                int i = s.schatten[size_t(k)].wem;
                do i = (i + 1) % MAX_SPIELER;
                while (!sp[size_t(i)].aktiv);
                neu[size_t(k)] = i;
            }
            for (int k = 0; k < MAX_SPIELER; k++)
                if (s.schatten[size_t(k)].ge >= 0) s.schatten[size_t(k)].wem = neu[size_t(k)], melde(EA::NiTausch, ge[size_t(s.schatten[size_t(k)].ge)].pos, float(neu[size_t(k)]));
        }
    }
    bool einer = false;
    for (auto& q : s.schatten) einer |= q.ge >= 0 && q.z;
    if (!einer && --s.uhr <= 0) {  // immer nur einer holt aus
        for (int n = 1; n <= MAX_SPIELER; n++) {
            const int k = (s.dran + n + MAX_SPIELER) % MAX_SPIELER;
            if (s.schatten[size_t(k)].ge < 0) continue;
            s.dran = k, s.uhr = std::max(24, ansagezeit(w.br.klein) * (boss.phase ? 2 : 3) / 3);
            schattenHolt(k);
            break;
        }
    }
    for (auto& q : s.schatten) {
        if (q.ge < 0) continue;
        auto& g = ge[size_t(q.ge)];
        const int z = niZiel(q);
        if (z < 0) continue;
        const auto& p = sp[size_t(z)];
        const V2 d = p.pos - g.pos;
        q.ruhe = std::max(0, q.ruhe - 1);
        if (q.z) {
            if (++q.t > q.dauer) q.z = 0, q.t = 0;
            continue;
        }
        g.blick = norm(g.blick + norm(d + V2{0, .01f}) * .14f);
        const float nah = sp[size_t(q.wem)].held == Held::Ritter ? 1.9f : 4.2f;
        if (q.ruhe <= 0 && std::fabs(laenge(d) - nah) > .4f) g.pos = g.pos + norm(d) * ((laenge(d) > nah ? FOLGT : -FOLGT * .5f) * DT);
        for (auto& o : s.schatten)  // sie laufen nicht ineinander
            if (o.ge >= 0 && o.ge != q.ge)
                if (const V2 r = g.pos - ge[size_t(o.ge)].pos; laenge(r) < 1.5f) g.pos = g.pos + norm(r + V2{.01f, 0}) * (1.2f * DT);
        imFeld(g.pos, .7f);
    }
}
int Welt::niZiel(const NiSchatten& q) const {  // er jagt den, den er nachmacht. Liegt der in der Blase, den Nächsten
    if (sp[size_t(q.wem)].aktiv && sp[size_t(q.wem)].z != SZ::Blase) return q.wem;
    int z = -1;
    const V2 o = ge[size_t(q.ge)].pos;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase && (z < 0 || laenge(sp[size_t(i)].pos - o) < laenge(sp[size_t(z)].pos - o))) z = i;
    return z;
}
void Welt::schattenHolt(int k) {  // jeder in der Art seines Helden
    auto& q = nimbus.schatten[size_t(k)];
    auto& g = ge[size_t(q.ge)];
    const int z = niZiel(q);
    if (z < 0) return;
    const int schaden = bossWerte().schaden, an = std::max(34, ansagezeit(w.br.klein));
    const V2 o = sp[size_t(z)].pos, d = norm(o - g.pos + V2{0, .01f});
    g.blick = d, q.z = 1, q.t = 0, q.dauer = an + 26;
    switch (sp[size_t(q.wem)].held) {
        case Held::Ritter: gefahr(GF::Faecher, g.pos, d, 3.f, kosinus(1.f), an, 8, schaden + 1, q.ge); break;
        case Held::Magier: gefahr(GF::Kreis, o, o, 1.7f, 0, an + 8, 8, schaden + 1, q.ge); break;
        case Held::Schuetze: gefahr(GF::Bahn, g.pos, rand(g.pos, d, .3f), 0, .55f, an, 12, schaden, q.ge); break;
        case Held::Schnitzer: gefahr(GF::Ring, g.pos, g.pos, 5.5f, .6f, an, 42, schaden, q.ge); break;
        case Held::Klapper:
            for (float seite : {-1.f, 1.f}) {
                V2 r = o + V2{-d.z, d.x} * (seite * 1.15f);
                imFeld(r, .4f);
                gefahr(GF::Kreis, r, r, 1.15f, 0, an + (seite > 0 ? 14 : 0), 8, schaden, q.ge);
            }
            break;
    }
    melde(EA::NiHoltAus, g.pos, float(q.wem));
}
// Ein Schlag trifft einen Schatten. Wahr: Mehr passiert nicht
bool Welt::niHieb(int g, int held, V2 richtung) {
    const int k = niSchattenVon(g);
    if (k < 0) return false;
    auto& q = nimbus.schatten[size_t(k)];
    auto& t = ge[size_t(g)];
    if (t.blitz > 0) return true;
    if (held >= 0 && !niTrifft(k, held)) {  // der eigene: Der Schlag geht durch ihn hindurch
        t.blitz = 6;
        zielPrallt(t.pos, held, richtung, true);
        return true;
    }
    t.blitz = 9, boss.panzer.seit = 0, boss.panzer.prall.fill(0);
    if (held >= 0) sterneDazu(held, 3);
    q.leben -= ksVoll ? 2 : 1, q.ruhe = 14;
    t.pos = t.pos + norm(richtung) * .35f, imFeld(t.pos, .7f);
    melde(EA::NiTrifft, t.pos, float(q.wem), El::Kein, richtung);
    if (q.leben > 0) return true;
    const V2 o = t.pos;
    ausWeg(gf, g);
    t.lebt = false, q.ge = -1;
    melde(EA::NiZerplatzt, o, float(q.wem), El::Kein, richtung);
    panzerAb(ZS::Schatten, o, std::max(0, held));
    return true;
}

// ---------- Die Helden ----------
// Y halten: am Seil festhalten. Y tippen: eine Regenwolke aufheben. Wahr: Mehr passiert nicht
bool Welt::niHeld(int i, const Eingabe& e, bool neuY) {
    auto& p = sp[size_t(i)];
    auto& s = nimbus;
    auto los = [&] {
        for (auto& w : s.wer)
            if (w == i) w = -1;
        return false;
    };
    if (p.z != SZ::Frei || !(e.hilf || e.sprung) || !panzerDa() || wiTraegt(i) >= 0) return los();
    if (neuY && !niHolt() && blaseBei(i) >= 0) return los();  // sonst geht wecken vor. Vor dem großen Hicks nicht, da hilft nur festhalten
    if (s.teil == NI_MAUL) return neuY && kissenNimmt(i);
    if (!niHolt()) return los();
    int k = -1;
    for (int n = 0; n < NI_SEILE; n++)
        if (s.wer[size_t(n)] == i || (k < 0 && s.wer[size_t(n)] < 0 && laenge(s.seil[size_t(n)] - p.pos) < SEIL_GREIFT)) k = n;
    if (k < 0) return los();
    if (s.wer[size_t(k)] != i) {
        los(), s.wer[size_t(k)] = i;
        melde(EA::NiFest, s.seil[size_t(k)], float(i));
        gutschrift(i, 2);
    }
    p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1, p.stemmt = 2, p.blick = norm(ge[size_t(boss.teil[0])].pos - p.pos + V2{0, .01f});
    return true;
}

// ---------- Angriffe ----------
int Welt::niWahl() {
    auto& b = boss;
    if (nimbus.teil == NI_BAUCH) return b.zahl % 2 ? NI_WELLE : NI_REGEN;
    if (b.zahl % 2) return NI_HOLT;  // jedes zweite Mal kommt die Gelegenheit
    constexpr int A[] = {NI_WELLE, NI_REGEN, NI_REIHEN};
    return A[(b.zahl / 2 + b.phase) % 3];
}
bool Welt::nimbusAngriff() {
    auto& b = boss;
    auto& s = nimbus;
    auto& g = ge[size_t(b.teil[0])];
    const int schaden = bossWerte().schaden, nr = b.teil[0];
    const V2 m = feldMitte(), h = feldHalb();
    switch (b.angriff) {
        case NI_WELLE: {  // kleine Hickse: Wellen vom Blasloch oder vom Maul. Drüberspringen
            const int jede = 62, zahl = 1 + b.phase, dauer = int(WELLE_WEIT / 7.5f * TAKT);
            if (b.t % jede == 1 && b.t / jede < zahl) {
                if (auto* f = gefahr(GF::Ring, g.pos, g.pos, s.teil == NI_MAUL ? WELLE_WEIT * 1.6f : WELLE_WEIT, g.dick, b.ansage, s.teil == NI_MAUL ? dauer * 8 / 5 : dauer, schaden, nr)) f->hicks = false;
                melde(EA::NiKlein, g.pos, float(b.ansage));
            }
            return b.t > b.ansage + zahl * jede + 30;
        }
        case NI_REGEN: {  // Fontäne, Hagel oder Staub: Kreise unter den Helden, danach ein paar daneben
            const int jede = 58, salven = s.teil == NI_BAUCH ? 1 + b.phase : 2 + b.phase;
            if (b.t == 1) melde(EA::NiRegen, g.pos, float(s.teil));
            if (b.t % jede == 2 && b.t / jede < salven)
                for (int i = 0; i < MAX_SPIELER; i++) {
                    if (!sp[size_t(i)].aktiv || sp[size_t(i)].z == SZ::Blase) continue;
                    V2 q = sp[size_t(i)].pos;
                    if (b.t / jede) q = q + V2{zufall.f(-1.4f, 1.4f), zufall.f(-1.4f, 1.4f)};
                    imFeld(q, .6f);
                    gefahr(GF::Kreis, q, q, 1.4f, 0, b.ansage, 8, schaden, -1);
                }
            return b.t > b.ansage + salven * jede;
        }
        case NI_REIHEN: {  // Wasserschwall über den Rücken oder Verschlucktes aus dem Maul: vier Reihen, eine bleibt frei
            const int jede = 130, zahl = 1 + b.phase;
            if (b.t % jede == 1 && b.t / jede < zahl) {
                const int frei = (s.frei + 1 + int(zufall.n() % (REIHEN - 1))) % REIHEN;  // nie zweimal dieselbe
                s.frei = frei;
                const bool rechts = s.teil == NI_MAUL || b.t / jede % 2;
                const float breit = h.z / REIHEN;
                for (int k = 0; k < REIHEN; k++) {
                    if (k == frei) continue;
                    const float z = m.z - h.z + breit * float(2 * k + 1);
                    const V2 von{rechts ? m.x + h.x : m.x - h.x, z}, bis{rechts ? m.x - h.x : m.x + h.x, z};
                    if (auto* f = gefahr(GF::Bahn, von, bis, 0, breit * .9f, b.ansage + 26, 78, schaden + 1, nr)) f->lang = 1.5f;
                }
                melde(EA::NiReihen, {m.x, m.z - h.z + breit * float(2 * frei + 1)}, float(s.teil), El::Kein, {rechts ? -1.f : 1.f, 0});
            }
            return b.t > (zahl - 1) * jede + b.ansage + 26 + 90;
        }
        default: break;
    }
    if (s.teil == NI_RUECKEN) {  // der große Hicks: Halten alle fest, bleibt er stecken
        if (b.t == 1) b.ansage = std::max(b.ansage, HOLT - 22 * b.phase), melde(EA::NiHolt, g.pos, float(b.ansage));
        if (b.t == b.ansage) {
            const int da = niStehen(), fest = niFest();
            const bool alle = da > 0 && fest == da && da >= std::min(2, spielerzahl());
            int wer = 0;
            for (int i = 0; i < MAX_SPIELER; i++) {
                auto& p = sp[size_t(i)];
                if (!p.aktiv || p.z == SZ::Blase) continue;
                if (std::find(s.wer.begin(), s.wer.end(), i) != s.wer.end()) {
                    p.schutz = std::max(p.schutz, 30), wer = i;
                    if (alle) gutschrift(i, 6);
                    continue;
                }
                schadeSpieler(i, schaden + 1, g.pos, -1);
                p.schub = p.schub + norm(p.pos - g.pos + V2{.01f, 0}) * (9.f * (erwacht(i) ? VOLL_STEHT : 1.f));
                melde(EA::NiFliegt, p.pos, float(i));
            }
            melde(alle ? EA::NiSteckt : EA::NiHicks, g.pos, float(fest), El::Kein, {float(da), 0});
            if (alle && panzerAb(ZS::Luft, g.pos, wer) && b.z != BZ::Angriff) return false;
        }
        return b.t > b.ansage + 45;
    }
    // Vor dem Maul: Er holt tief Luft und zieht alles an, dann prustet er
    if (b.t == 1) {
        b.ansage = std::max(b.ansage, SAUGT - 16 * b.phase);
        bossZiel();
        if (auto* f = gefahr(GF::Faecher, g.pos, {-1, 0}, 2 * h.x + 1, kosinus(.33f), b.ansage, 40, schaden + 1, nr)) s.bahn = f->nr;
        melde(EA::NiSaugt, g.pos, float(b.ansage));
    }
    if (b.t < b.ansage) {
        for (auto& f : gf)
            if (f.lebt && f.nr == s.bahn && b.ziel >= 0 && b.t <= b.ansage * 6 / 10) {
                const V2 r = norm(sp[size_t(b.ziel)].pos - g.pos + V2{-.01f, 0});
                g.blick = norm(g.blick + r * .09f);
                if (g.blick.x > -.62f) g.blick = norm(V2{-.62f, g.blick.z});
                f.nach = g.blick;
            }
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            const V2 d = g.pos - p.pos;
            if (!p.aktiv || p.z != SZ::Frei || laenge(d) < 2.6f + g.dick) continue;
            p.pos = p.pos + norm(d) * (SOG * (erwacht(i) ? VOLL_STEHT : 1.f) * DT);
        }
    }
    if (b.t == b.ansage) melde(EA::NiPrustet, g.pos, 0, El::Kein, g.blick);
    return b.t > b.ansage + 56;
}

// ---------- Was gerade zu sehen und anzuvisieren ist ----------
std::vector<ZielOrt> Welt::niOrte() const {
    std::vector<ZielOrt> o;
    if (!panzerDa()) return o;
    const auto& s = nimbus;
    if (s.teil == NI_RUECKEN) {
        for (int k = 0; k < NI_SEILE; k++)
            if (s.wer[size_t(k)] < 0) o.push_back({s.seil[size_t(k)], 2.2f, 1.1f, niHolt()});
    } else if (s.teil == NI_MAUL) {
        bool traegt = false;
        for (int i = 0; i < MAX_SPIELER; i++) traegt |= wiTraegt(i) >= 0;
        if (traegt && niSaugt()) o.push_back({ge[size_t(boss.teil[0])].pos, 4.2f, 2.f, true});
        for (auto& q : winde.kissen)
            if (q.z == 2) o.push_back({q.o, 1.5f, .9f, true});
    } else
        for (auto& q : s.schatten)
            if (q.ge >= 0) o.push_back({ge[size_t(q.ge)].pos, 2.3f, .8f, true, q.leben, niHerzen()});
    return o;
}
void Welt::niPunkte(std::vector<V2>& v) const {
    if (!panzerDa()) return;
    if (nimbus.teil == NI_MAUL) {
        bool traegt = niSaugt();
        for (int i = 0; i < MAX_SPIELER; i++) traegt |= wiTraegt(i) >= 0;
        if (traegt) v.push_back(ge[size_t(boss.teil[0])].pos);
    }
    if (nimbus.teil == NI_BAUCH)
        for (auto& q : nimbus.schatten)
            if (q.ge >= 0) v.push_back(ge[size_t(q.ge)].pos);
}

// ---------- Computerfreunde ----------
bool Welt::niComputer(int i, float koennen, Eingabe& e) const {
    if (boss.art != BA::Nimbus || !panzerDa()) return false;
    const auto& p = sp[size_t(i)];
    const auto& s = nimbus;
    if (p.z != SZ::Frei) return false;
    auto geh = [&](V2 o, float bis = .25f) {
        e = Eingabe{};
        if (const V2 d = o - p.pos; laenge(d) > bis) e.weg = norm(d) * std::min(1.f, laenge(d) + .2f);
        return true;
    };
    if (s.teil == NI_RUECKEN) {
        if (!niHolt()) return false;
        if (std::find(s.wer.begin(), s.wer.end(), i) != s.wer.end()) return e = Eingabe{}, e.hilf = true, true;
        const uint32_t h = (uint32_t(boss.zahl) * 7919u + uint32_t(i) * 104729u) * 2654435761u;
        if (boss.t < 14 + int((1 - koennen) * float(h >> 8 & 127))) return false;  // erst einmal begreifen
        // Jeder nimmt das Seil, das am besten zu allen passt: Reihum bekommt der Nächste seins
        std::array<bool, NI_SEILE> weg{};
        std::array<bool, MAX_SPIELER> hat{};
        for (int k = 0; k < NI_SEILE; k++)
            if (s.wer[size_t(k)] >= 0) weg[size_t(k)] = hat[size_t(s.wer[size_t(k)])] = true;
        for (int n = 0; n < NI_SEILE; n++) {
            int bi = -1, bk = -1;
            float best = 1e9f;
            for (int j = 0; j < MAX_SPIELER; j++) {
                const auto& q = sp[size_t(j)];
                if (!q.aktiv || q.z == SZ::Blase || hat[size_t(j)]) continue;
                for (int k = 0; k < NI_SEILE; k++)
                    if (const float l = laenge(q.pos - s.seil[size_t(k)]); !weg[size_t(k)] && l < best) best = l, bi = j, bk = k;
            }
            if (bi < 0) break;
            weg[size_t(bk)] = hat[size_t(bi)] = true;
            if (bi != i) continue;
            if (laenge(p.pos - s.seil[size_t(bk)]) < SEIL_GREIFT * .7f) return e = Eingabe{}, e.hilf = true, true;
            geh(s.seil[size_t(bk)]);
            return e.eilig = true, true;
        }
        return false;
    }
    if (s.teil == NI_MAUL) {
        const V2 o = ge[size_t(boss.teil[0])].pos;
        if (wiTraegt(i) >= 0) {
            if (!niSaugt()) {  // in Wurfweite warten, aber nicht genau davor
                if (p.zielt > 0) return e = Eingabe{}, e.angriff = e.renn = true, true;  // Zielen abbrechen
                return geh(o + V2{-5.4f, (float(i) - 1.5f) * 2.1f}, .5f);
            }
            if (laenge(o - p.pos) > 7.3f) return geh(o);
            return ringComputer(i, .55f + .45f * koennen, o, e);
        }
        if (einerInBlase()) return false;
        int bei = -1;
        float nah = 1e9f;
        for (int n = 0; n < WI_KISSEN; n++) {
            const auto& q = winde.kissen[size_t(n)];
            if (q.z != 2) continue;
            const float l = laenge(q.o - p.pos);
            bool vor = false;  // ein anderer Computerfreund ist näher dran
            for (int j = 0; j < MAX_SPIELER; j++) vor |= j != i && sp[size_t(j)].aktiv && sp[size_t(j)].computer && sp[size_t(j)].z == SZ::Frei && wiTraegt(j) < 0 && laenge(sp[size_t(j)].pos - q.o) + (j < i ? 0.f : .01f) < l;
            if (!vor && l < nah) nah = l, bei = n;
        }
        if (bei < 0) return false;
        if (nah > 1.1f) return geh(winde.kissen[size_t(bei)].o);
        return e = Eingabe{}, e.hilf = takt % 8 < 4, true;
    }
    // Im Bauch: den nächsten Schatten, der nicht der eigene ist
    if (einerInBlase()) return false;
    int k = -1;
    float nah = 1e9f;
    for (int n = 0; n < MAX_SPIELER; n++)
        if (s.schatten[size_t(n)].ge >= 0 && niTrifft(n, i))
            if (const float l = laenge(ge[size_t(s.schatten[size_t(n)].ge)].pos - p.pos); l < nah) nah = l, k = n;
    if (k < 0) return false;  // nur der eigene ist noch da: ausweichen, die anderen machen das
    const V2 o = ge[size_t(s.schatten[size_t(k)].ge)].pos;
    const float weit = p.held == Held::Magier || p.held == Held::Schuetze ? 5.5f : 1.5f;
    e = Eingabe{};
    const V2 d = o - p.pos;
    if (nah > weit) e.weg = norm(d);
    else e.weg = norm(d) * .12f;
    const float zf = float((uint32_t(takt / 40) * 7919u + uint32_t(i) * 104729u) % 100) / 100;
    e.angriff = nah < weit + .6f && takt % 12 < 5 && zf < .35f + .65f * koennen;
    return true;
}
}  // namespace sim
