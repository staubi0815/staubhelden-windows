// W-3 „Die Hagelburg". Bauplan in docs/LEVEL-W-3.md
// Ein Gedanke: Was die Burg wirft, werfen wir zurück. Hagelkörner sind Geschosse mit korn, ein Schlag im richtigen Moment oder Runas Schild dreht sie um
// Hagelturm: steht hinter dem Rand, zielt sichtbar, wirft. Zwei Treffer, und er zerfällt. Hagelritter: Nur ein Korn knackt seinen Panzer
// Hagelkanone (Aufgabe für drei, Art 11): einer lädt, einer zielt, einer feuert. Zugbrücke (Art 12): fällt, wenn beide Tortürme weg sind
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
namespace {
constexpr float HT_WEIT = 15.5f, KORN_ZURUECK = 12.5f, KORN_DICK = .55f, HR_NAH = 2.2f, HR_FERN = 9.5f, HR_STAMPF = 2.1f;
constexpr int HT_PAUSE[STUFEN] = {190, 150, 120, 104};
constexpr float KORN_TEMPO[STUFEN] = {4.6f, 5.4f, 6.2f, 6.6f};
constexpr int HR_RUHE[STUFEN] = {190, 150, 115, 100}, HR_STAMPFT = 54, HR_KNACKT = 90;
constexpr int HK_RUHE = 70, HK_WURF = 150, HK_FAELLT = 66, HK_LIEGT = 900;
constexpr float HK_DREHT = 1.05f, HK_NIMMT = .95f, HK_KREIS = 1.5f;
bool wach(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
}  // namespace
// ---------- Das Hagelkorn ----------
// Wohin fliegt es zurück? Zu dem, den man anschaut: erst ein Ritter im Panzer, dann ein Turm (ab 100 gezählt). -1: geradeaus
int Welt::kornZiel(V2 von, int held) const {
    const auto& p = sp[size_t(held)];
    if (const int g = p.anvisiert; g >= 0 && ge[size_t(g)].lebt && imPanzer(ge[size_t(g)])) return g;
    int b = -1;
    float gut = .35f;
    auto pruefe = [&](V2 o, int nr, float mehr, float weit) {
        const V2 d = o - von;
        if (laenge(d) > weit || laenge(d) < .01f) return;
        if (const float w0 = punkt(norm(d), p.blick) + mehr - laenge(d) * .01f; w0 > gut) gut = w0, b = nr;
    };
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[size_t(g)].lebt && ge[size_t(g)].z != GZ::Entsteht && imPanzer(ge[size_t(g)])) pruefe(ge[size_t(g)].pos, g, .2f, 14);
    for (size_t t = 0; t < tuerme.size(); t++)
        if (tuerme[t].heil > 0) pruefe(plan.tuerme[t].pos, 100 + int(t), 0, 18);
    return b;
}
void Welt::kornZurueck(Geschoss& s, int held) {
    auto& p = sp[size_t(held)];
    s.art = GA::Zauber, s.besitzer = held, s.ttl = 130, s.getroffen = 0, s.kornNach = kornZiel(s.pos, held);
    const V2 hin = s.kornNach >= 100 ? plan.tuerme[size_t(s.kornNach - 100)].pos - s.pos : s.kornNach >= 0 ? ge[size_t(s.kornNach)].pos - s.pos : p.blick;
    s.v = norm(laenge(hin) > .01f ? hin : V2{1, 0}) * KORN_ZURUECK;
    sterneDazu(held, 8), gutschrift(held, 5);
    melde(EA::HagelZurueck, s.pos, float(held), El::Kein, s.pos + s.v * .5f);
}
void Welt::kornTakt(Geschoss& s) {
    s.pos = s.pos + s.v * DT;
    auto platzt = [&] { s.lebt = false, melde(EA::HagelPlatzt, s.pos, s.art == GA::Feind ? 0.f : 1.f); };
    if (--s.ttl <= 0) return platzt();
    if (s.art == GA::Feind) {
        for (auto& z : zo)
            if (z.lebt && z.art == ZA::Kuppel && laenge(z.pos - s.pos) < z.r) {  // Pimms Kuppel fängt es
                sp[size_t(z.besitzer)].geblockt++, gutschrift(z.besitzer, 3), melde(EA::Block, s.pos);
                return platzt();
            }
        if (goldZurueck(s)) return;
        for (auto& q : gs)  // Pfeil, Zauberkugel, Knochenarm oder rollendes Totem drehen es schon in der Luft um
            if (q.lebt && &q != &s && !q.korn && q.art != GA::Feind && q.besitzer >= 0 && laenge(q.pos - s.pos) < KORN_DICK + .35f) {
                if (q.art != GA::Arm && !q.rollt && !q.klinge) q.lebt = false;
                return kornZurueck(s, q.besitzer);
            }
        for (int k = 0; k < MAX_SPIELER; k++) {
            auto& p = sp[size_t(k)];
            if (!wach(p) || p.y > 1.1f || laenge(p.pos - s.pos) >= KORN_DICK + .3f) continue;
            for (int r = 0; r < MAX_SPIELER; r++) {  // Runas Schild, auch für den Freund daneben
                const auto& q = sp[size_t(r)];
                if (!q.aktiv || q.z != SZ::Schild || (r == k ? punkt(norm(s.v * -1.f), q.blick) <= -.35f : laenge(q.pos - p.pos) >= schutzRadius(r))) continue;
                sp[size_t(r)].geblockt++, melde(EA::Block, s.pos);
                return kornZurueck(s, r);
            }
            if (p.schutz > 0) continue;
            if (s.schaden > 0) schadeSpieler(k, s.schaden, s.pos - norm(s.v), -1);
            else p.schub = p.schub + norm(s.v) * 6.f, p.schutz = 30;  // der alte Turm am Anfang schubst nur
            return platzt();
        }
        return;
    }
    if (s.kornNach >= 0) {  // zieht sacht zu dem, den man meinte
        const bool turm = s.kornNach >= 100;
        const bool da = turm ? tuerme[size_t(s.kornNach - 100)].heil > 0 : ge[size_t(s.kornNach)].lebt;
        if (!da) s.kornNach = -1;
        else s.v = norm(norm(s.v) * 6.f + norm((turm ? plan.tuerme[size_t(s.kornNach - 100)].pos : ge[size_t(s.kornNach)].pos) - s.pos)) * KORN_ZURUECK;
    }
    for (size_t t = 0; t < tuerme.size(); t++)
        if (tuerme[t].heil > 0 && laenge(plan.tuerme[t].pos - s.pos) < 1.15f) {
            platzt();
            return turmTrifft(int(t), s.besitzer);
        }
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& q = ge[size_t(g)];
        if (!q.lebt || q.z == GZ::Entsteht || q.flach || dahin(q) || (s.getroffen >> g & 1) || abstand(q, s.pos) >= KORN_DICK + .45f) continue;
        s.getroffen |= 1ull << g;
        if (imPanzer(q)) {
            platzt();
            return ritterKnackt(g, s.besitzer);
        }
        schadeGegner(g, 6, s.v, 7, s.besitzer, Ha::Zauber);  // wer im Weg steht, bekommt auch etwas ab, es fliegt weiter
    }
}
void Welt::kornWerfen(V2 von, V2 nach, int schaden, float mal) {
    const V2 d = nach - von;
    schiesse(GA::Feind, von, norm(laenge(d) > .01f ? d : V2{-1, 0}) * (KORN_TEMPO[int(stufe)] * mal), 210, schaden, -1, 0);
    for (auto& s : gs)
        if (s.lebt && s.art == GA::Feind && !s.korn && s.ttl == 210 && s.besitzer == -1 && laenge(s.pos - von) < .01f) s.korn = true;
}
// ---------- Der Hagelturm: Immer nur einer zielt, sonst liest es keiner mehr ----------
int Welt::turmWen(int t) const {  // wen er meint: reihum, wer in Reichweite steht
    const V2 o = plan.tuerme[size_t(t)].pos;
    for (int n = 1; n <= MAX_SPIELER; n++) {
        const int i = (turmZuletzt + n) % MAX_SPIELER;
        const auto& p = sp[size_t(i)];
        if (wach(p) && !nass[size_t(i)] && !p.traegt && laenge(p.pos - o) < HT_WEIT) return i;
    }
    return -1;
}
void Welt::hagelTakt() {
    for (int i = 0; i < MAX_SPIELER; i++) {  // goldene Rüstung und goldener Helm: je ein halbes Herz mehr, erwacht sind es drei ganze
        auto& p = sp[size_t(i)];
        const int soll = !p.aktiv ? 0 : erwacht(i) ? VOLL_HERZ : GOLD_HERZ * (gold(i, Gold::Ruestung) + gold(i, Gold::Helm));
        if (!p.aktiv || p.z == SZ::Blase || soll == p.goldHerz) continue;
        p.maxLeben += soll - p.goldHerz, p.leben = std::clamp(p.leben + soll - p.goldHerz, 1, p.maxLeben), p.goldHerz = soll;
    }
    if (tuerme.empty()) return;
    for (auto& t : tuerme) t.bebt = std::max(0, t.bebt - 1);
    if (gewonnen || wahlZeit || (kampf >= 0 && wellenPause > 0)) return void(turmDran = -1);
    if (turmDran < 0) {
        if (--turmUhr > 0) return;
        for (size_t n = 1; n <= tuerme.size(); n++) {
            const int t = int((size_t(std::max(0, turmLetzt)) + n) % tuerme.size());
            if (tuerme[size_t(t)].heil <= 0) continue;
            if (kampf >= 0 && !plan.kampf[size_t(kampf)].f.drin({plan.tuerme[size_t(t)].pos.x, plan.kampf[size_t(kampf)].f.mitte().z})) continue;
            const int wen = turmWen(t);
            if (wen < 0) continue;
            turmDran = turmLetzt = t, turmZuletzt = wen, turmT = 0;
            tuerme[size_t(t)].wo = sp[size_t(wen)].pos;
            melde(EA::HagelSagt, plan.tuerme[size_t(t)].pos, float(t), El::Kein, {float(wen), 0});
            return;
        }
        return void(turmUhr = 10);
    }
    auto& t = tuerme[size_t(turmDran)];
    const auto& q = plan.tuerme[size_t(turmDran)];
    if (t.heil <= 0) return void(turmDran = -1);
    if (const auto& p = sp[size_t(turmZuletzt)]; ++turmT < HT_SAGT - HT_FEST && wach(p) && laenge(p.pos - q.pos) < HT_WEIT + 2) t.wo = p.pos;
    if (turmT < HT_SAGT) return;
    kornWerfen(q.pos, t.wo, q.uebt ? 0 : 2, q.uebt ? .75f : 1.f);
    melde(EA::HagelWirft, q.pos, float(turmDran));
    turmDran = -1, turmUhr = HT_PAUSE[int(stufe)];
}
void Welt::turmTrifft(int t, int held) {
    auto& q = tuerme[size_t(t)];
    q.heil--, q.bebt = 30;
    gutschrift(held, 6);
    if (q.heil > 0) return melde(EA::TurmRiss, plan.tuerme[size_t(t)].pos, float(held));
    if (turmDran == t) turmDran = -1, turmUhr = HT_PAUSE[int(stufe)];
    teamPunkte += 1;
    melde(EA::TurmFaellt, plan.tuerme[size_t(t)].pos, float(held));
}
int Welt::turmBei(V2 o) const {
    int b = -1;
    float nah = 3;
    for (size_t t = 0; t < plan.tuerme.size(); t++)
        if (const float l = laenge(plan.tuerme[t].pos - o); l < nah) nah = l, b = int(t);
    return b;
}
// ---------- Zugbrücke (Art 12): griffe sind die beiden Tortürme ----------
void Welt::zugbrueckeTakt(int k) {
    auto& z = zwei[size_t(k)];
    int weg = 0;
    for (V2 g : plan.zwei[size_t(k)].griff)
        if (const int t = turmBei(g); t < 0 || tuerme[size_t(t)].heil <= 0) weg++;
    z.auf = .5f * float(weg);
    if (weg < 2) return;
    z.offen = true, z.t = 0, z.auf = 1, teamPunkte += 2;
    melde(EA::ZweiOffen, plan.zwei[size_t(k)].ort, float(k), El::Kein, {12, 0});
}
bool Welt::zugbrueckeComputer(int i, int k, Eingabe& e) const {  // vor einen heilen Turm stellen, hinschauen, zuhauen. Den Schlag macht computerspieler()
    const auto& p = sp[size_t(i)];
    const auto& q = plan.zwei[size_t(k)];
    e = Eingabe{};
    int g = i % 2;
    if (const int t = turmBei(q.griff[g]); t < 0 || tuerme[size_t(t)].heil <= 0) g = 1 - g;
    const V2 platz{q.griff[g].x - 7.5f - 1.3f * float(i / 2), q.griff[g].z + (q.ort.z - q.griff[g].z) * .35f + .8f * float(i / 2)}, d = platz - p.pos;
    if (laenge(d) > (p.laeuft ? .4f : 1.4f)) e.weg = norm(d) * std::min(1.f, .3f + laenge(d));
    e.ziel = norm(q.griff[g] - p.pos);
    return true;
}
// ---------- Hagelritter. zahl: 0 stapft, 1 hebt ein Korn, 2 stampft. hilfe: so lange ist der Panzer noch weg ----------
void Welt::hagelritter(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    const int st = int(stufe);
    const V2 dort = sp[size_t(ziel)].pos, d = dort - g.pos;
    g.frist++;
    if (g.hilfe > 0) {  // im Unterhemd: bibbert und läuft weg
        if (--g.hilfe == 0) return void((g.zahl = 0, g.frist = 0, melde(EA::RitterZu, g.pos, float(i))));
        if (weit < 5) {
            V2 fort = norm(g.pos - dort), q = g.pos + fort * 1.2f;
            if (!begehbar(q, .6f)) {
                const V2 m = norm(feldMitte() - g.pos), quer{fort.z, -fort.x};
                fort = norm(quer * (punkt(quer, m) >= 0 ? 1.f : -1.f) + m * .4f);
            }
            g.blick = norm(g.blick + fort * .3f), g.pos = g.pos + g.blick * (lauftempo(g) * 1.35f * DT);
        }
        return;
    }
    if (g.zahl == 1) {
        if (g.frist < g.dauer - HT_FEST) g.nach = dort, g.blick = norm(g.blick + norm(d) * .2f);
        if (g.frist < g.dauer) return;
        kornWerfen(g.pos + norm(g.nach - g.pos) * .7f, g.nach, a.schaden);
        g.zahl = 0, g.frist = 0;
        melde(EA::HagelWirft, g.pos, -1);
        return;
    }
    if (g.zahl == 2) {
        if (g.frist >= g.dauer + 24) g.zahl = 0, g.frist = 30;
        return;
    }
    g.blick = norm(g.blick + norm(d) * .12f);
    if (weit > 6.4f) g.pos = g.pos + norm(d) * (lauftempo(g) * DT);
    if (weit < HR_NAH && g.frist > 40 && darfAngreifen()) {
        g.zahl = 2, g.frist = 0, g.dauer = std::max(HR_STAMPFT, ansagezeit(a.ansage));
        gefahr(GF::Kreis, g.pos, g.pos, HR_STAMPF, 0, g.dauer, 2, a.schaden, i);
    } else if (weit < HR_FERN && g.frist > HR_RUHE[st] + i * 37 % 60 && darfAngreifen()) {
        g.zahl = 1, g.frist = 0, g.dauer = std::max(56, ansagezeit(a.ansage)), g.nach = dort;
        melde(EA::RitterHebt, g.pos, float(i), El::Kein, {float(ziel), 0});
    }
}
void Welt::ritterKnackt(int i, int held) {
    auto& g = ge[size_t(i)];
    for (auto& f : gf)
        if (f.lebt && f.von == i) f.lebt = false;
    g.hilfe = HR_OFFEN, g.zahl = 0, g.frist = 0;
    betaeube(i, HR_KNACKT);
    gutschrift(held, 6);
    melde(EA::RitterKnackt, g.pos, float(i), El::Kein, {float(held), 0});
}
bool Welt::ritterTrifft(int i, int held, Ha art) {  // Wahr: prallt am Panzer ab
    auto& g = ge[size_t(i)];
    if (!imPanzer(g)) return false;
    if (g.blitz <= 0 && art != Ha::Neben) g.blitz = 6, melde(EA::RitterKlonk, g.pos, float(held));
    return true;
}
// ---------- Hagelkanone (Art 11) ----------
int Welt::hkDran() const {
    if (kampf >= 0) return -1;
    for (size_t k = 0; k < zwei.size(); k++)
        if (const auto& q = plan.zwei[k]; q.art == 11 && !zwei[k].offen)
            for (auto& p : sp)
                if (wach(p) && p.pos.x > q.griff[0].x - 10 && p.pos.x < q.ort.x) return int(k);
    return -1;
}
V2 Welt::hkPlatz(int k, int r) const { return plan.zwei[size_t(k)].griff[0] + (r == HK_LADEN ? V2{-2.1f, 0} : V2{-.5f, r == HK_ZIELEN ? -2.1f : 2.1f}); }
V2 Welt::hkLuke(int k, float g) const { return plan.zwei[size_t(k)].griff[1] + V2{0, g * HK_LUKEN}; }
bool Welt::hkTrifft() const { return kanone.auf >= 0 && std::fabs(kanone.zeigt - float(kanone.auf - 1)) < HK_GENAU; }
void Welt::hkKorn(V2 o) {
    for (auto& q : kanone.korn)
        if (!q.lebt) return void((q = {true, o, 0}, melde(EA::KornLiegt, o)));
}
bool Welt::kanoneHeld(int i, const Eingabe& e, bool neuY) {
    auto& s = kanone;
    auto& p = sp[size_t(i)];
    s.haelt[size_t(i)] = false;
    const int k = zwei.empty() ? -1 : hkDran();
    if (k < 0 || p.z != SZ::Frei || !(e.hilf || e.sprung) || blaseBei(i) >= 0 || dingBei(i) >= 0) return false;  // einen Freund wecken geht vor
    const bool zielt = laenge(p.pos - hkPlatz(k, HK_ZIELEN)) < HK_NAH, feuert = laenge(p.pos - hkPlatz(k, HK_FEUERN)) < HK_NAH;
    if (!zielt && !feuert) return false;
    if (zielt) {
        for (int o = 0; o < MAX_SPIELER; o++)
            if (o != i && s.haelt[size_t(o)]) return false;  // da dreht schon einer
        s.haelt[size_t(i)] = true;
        s.zeigt = std::clamp(s.zeigt + e.weg.z * HK_DREHT * DT, -1.15f, 1.15f);
    } else if (neuY)
        s.druck[size_t(i)] = true;
    p.blick = norm(hkLuke(k, s.zeigt) - plan.zwei[size_t(k)].griff[0]);
    p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1, p.schutz = std::max(0, p.schutz - 1);
    return true;
}
void Welt::kanoneTakt(int k) {
    auto& s = kanone;
    if (hkDran() != k) return void((s.haelt = {}, s.druck = {}));
    const V2 o = plan.zwei[size_t(k)].griff[0];
    if (!s.t++) hkKorn(o + V2{-5.5f, -2.6f}), hkKorn(o + V2{-5.5f, 2.8f});  // zwei liegen schon da
    int zieler = -1;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        s.haelt[size_t(i)] = s.haelt[size_t(i)] && wach(p) && p.z == SZ::Frei;
        if (s.haelt[size_t(i)]) zieler = i;
        if (!p.aktiv) continue;
        if (const V2 d = p.pos - o; laenge(d) < 1.2f && p.y < .8f) p.pos = o + norm(laenge(d) > .01f ? d : V2{-1, 0}) * 1.2f;  // mitten hindurch geht keiner
        auto& t = s.traegt[size_t(i)];
        if (t && laesstLos(p)) t = false, hkKorn(p.pos);
        if (!t && p.z == SZ::Frei && !s.haelt[size_t(i)])
            for (auto& q : s.korn)
                if (q.lebt && q.t > 20 && laenge(q.pos - p.pos) < HK_NIMMT) {
                    q.lebt = false, t = true, melde(EA::KornNimmt, p.pos, float(i));
                    break;
                }
        if (t && !s.geladen && s.schuss < 0 && laenge(p.pos - hkPlatz(k, HK_LADEN)) < 1.05f) t = false, s.geladen = true, gutschrift(i, 3), melde(EA::KornLaedt, o, float(i));
    }
    for (auto& q : s.korn)
        if (q.lebt && ++q.t > HK_LIEGT) q.lebt = false;
    s.hoch = std::clamp(s.hoch + (zieler >= 0 ? .07f : -.025f), 0.f, 1.f);  // hält keiner, sinkt das Rohr
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!std::exchange(s.druck[size_t(i)], false) || s.schuss >= 0) continue;
        if (!s.geladen || s.hoch < .9f) {
            melde(EA::KanoneKlack, o, float(i), El::Kein, {s.geladen ? 2.f : 1.f, 0});
            continue;
        }
        s.geladen = false, s.schuss = 0, s.nach = s.zeigt, s.wer = i, s.half = zieler;
        melde(EA::KanoneBumm, o, float(i), El::Kein, hkLuke(k, s.nach));
    }
    if (s.schuss >= 0 && ++s.schuss >= HK_FLUG) {
        s.schuss = -1;
        if (s.auf >= 0 && std::fabs(s.nach - float(s.auf - 1)) < HK_GENAU) {
            s.treffer++, s.letzt = s.auf, s.auf = -1, s.ruhe = 0;
            gutschrift(s.wer, 6);
            if (s.half >= 0) gutschrift(s.half, 6);
            melde(EA::KanoneTrifft, hkLuke(k, s.nach), float(s.treffer), El::Kein, {float(s.wer), 0});
            if (s.treffer >= HK_TREFFER) {
                auto& z = zwei[size_t(k)];
                z.offen = true, z.t = 0, z.auf = 1, teamPunkte += 3;
                for (auto& f : gf) f.lebt = f.lebt && !f.hagel;
                s.traegt = {}, s.haelt = {};
                melde(EA::ZweiOffen, plan.zwei[size_t(k)].ort, float(k), El::Kein, {11, 0});
                return;
            }
        } else
            melde(EA::KanoneDaneben, hkLuke(k, s.nach), float(s.wer));
    }
    for (auto& f : gf)  // was eingeschlagen ist, bleibt liegen: unsere Munition
        if (f.lebt && f.hagel && f.t == f.ansage - 1) hkKorn(f.pos);
    auto wirft = [&](int wen, V2 um) {
        V2 q = sp[size_t(wen)].pos + um;
        if (!begehbar(q, .5f)) q = sp[size_t(wen)].pos;
        if (auto* f = gefahr(GF::Kreis, q, q, HK_KREIS, 0, HK_FAELLT, 2, 2, -1)) f->hagel = true, f->nach = hkLuke(k, float(s.auf >= 0 ? s.auf - 1 : 0));
    };
    if (s.auf < 0) {
        if (++s.ruhe >= HK_RUHE) {
            do s.auf = zufall.n() % 3;
            while (s.auf == s.letzt);
            s.aufT = 0, melde(EA::LukeAuf, hkLuke(k, float(s.auf - 1)), float(s.auf));
        }
    } else if (++s.aufT >= hkAuf() && s.schuss < 0) {  // zu spät: Aus der Luke kommt ein ganzer Schwall
        for (int i = 0; i < MAX_SPIELER; i++)
            if (wach(sp[size_t(i)])) wirft(i, {});
        melde(EA::LukeZu, hkLuke(k, float(s.auf - 1)), float(s.auf));
        s.letzt = s.auf, s.auf = -1, s.ruhe = 0;
    }
    if (++s.wurf >= HK_WURF - 14 * s.treffer) {
        s.wurf = 0;
        for (int n = 0; n < MAX_SPIELER; n++) {
            s.wen = (s.wen + 1) % MAX_SPIELER;
            if (!wach(sp[size_t(s.wen)])) continue;
            wirft(s.wen, {});
            if (s.treffer) wirft(s.wen, {-2.8f, zufall.f(-1.5f, 1.5f)});
            break;
        }
    }
}
// Menschen gehen vor: Wer an einem Platz steht, dem gehört er. Die Computerfreunde nehmen der Reihe nach, was fehlt: zielen, laden, feuern
bool Welt::kanoneComputer(int i, int k, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& s = kanone;
    e = Eingabe{};
    std::array<int, 3> wem{-1, -1, -1};
    for (int n = 0; n < MAX_SPIELER; n++) {
        if (!wach(sp[size_t(n)]) || sp[size_t(n)].computer) continue;
        for (int r : {HK_ZIELEN, HK_FEUERN})
            if (wem[size_t(r)] < 0 && laenge(sp[size_t(n)].pos - hkPlatz(k, r)) < 1.9f) wem[size_t(r)] = n;
        if (s.traegt[size_t(n)] && wem[HK_LADEN] < 0) wem[HK_LADEN] = n;
    }
    int rolle = -1;
    for (int n = 0; n < MAX_SPIELER; n++) {
        if (!wach(sp[size_t(n)]) || !sp[size_t(n)].computer) continue;
        int r = HK_LADEN;  // sind alle Plätze vergeben, holt er auch Körner
        for (int q : {HK_ZIELEN, HK_LADEN, HK_FEUERN})
            if (wem[size_t(q)] < 0) {
                r = q, wem[size_t(q)] = n;
                break;
            }
        if (n == i) rolle = r;
    }
    if (rolle == HK_LADEN && wem[HK_FEUERN] < 0 && s.geladen) rolle = HK_FEUERN;  // zu wenige da: Der Lader feuert auch
    const float zf = float((uint32_t(takt / 70) * 7919u + uint32_t(i) * 104729u) % 100) / 100;
    auto geh = [&](V2 z, float genau) {
        const V2 o = plan.zwei[size_t(k)].griff[0];
        V2 d = z - p.pos;
        if (laenge(d) <= genau) return true;
        if (const V2 r = p.pos - o, zu = z - o; laenge(r) < 3.2f && laenge(r) > .1f && punkt(norm(r), norm(zu)) < .4f) {  // im Bogen hinten um die Kanone herum
            const V2 n = norm(r);
            d = V2{-n.z, n.x} * (zu.z < -.1f || (zu.z < .1f && r.z > 0) ? 1.f : -1.f) + n * (2.3f - laenge(r));
        }
        const V2 da = p.pos + norm(d) * .4f;
        for (auto& f : gf)  // da kommt gleich ein Korn herunter: davor warten
            if (f.lebt && f.hagel && f.drin(da, .6f) && !f.drin(p.pos, .36f)) return false;
        e.weg = norm(d) * std::min(1.f, .3f + laenge(z - p.pos));
        return false;
    };
    if (rolle == HK_LADEN) {
        const V2 hinten = hkPlatz(k, HK_LADEN);
        if (s.traegt[size_t(i)]) return geh(hinten + V2{s.geladen ? -1.4f : 0, 0}, s.geladen ? .8f : .3f), true;
        const HagelKorn* q = nullptr;
        for (auto& c : s.korn)
            if (c.lebt && (!q || laenge(c.pos - p.pos) < laenge(q->pos - p.pos))) q = &c;
        geh(q ? q->pos : hinten + V2{-2.4f, 0}, q ? .1f : 1.2f);
        return true;
    }
    if (!geh(hkPlatz(k, rolle), p.laeuft ? .35f : .8f)) return true;
    if (rolle == HK_ZIELEN) {
        e.hilf = true;
        const float um = s.auf < 0 ? 0 : float(s.auf - 1) + (zf - .5f) * (1.1f - koennen) * .9f - s.zeigt;
        if (std::fabs(um) > .05f) e.weg.z = std::copysign(std::clamp(std::fabs(um) * 4, .25f, .5f + .5f * koennen), um);
    } else
        e.hilf = s.geladen && s.hoch >= .95f && hkTrifft() && s.aufT > 20 && zf < .35f + .6f * koennen && takt % 14 < 3;
    return true;
}
}  // namespace sim
