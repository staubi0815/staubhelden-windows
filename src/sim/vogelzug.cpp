// W-4 „Der große Vogelzug". Bauplan in docs/LEVEL-W-4.md
// Ein Gedanke: Keiner kann immer vorn sein. Wechselt euch ab!
// Vogelzug (Aufgabe für drei, Art 13): Jeder lenkt seine Gans. Vorn macht müde, im Windschatten dahinter erholt man sich. Ist der Erste außer Puste, wird der ganze Zug
// langsam und das Staubgewitter holt auf. Der Schwarm bleibt in der Mitte stehen, die Welt zieht vorbei. Nur Start und Landung bewegen sich wirklich
// Papierdrache: schwebt zu hoch. Einer hält seine Schnur mit Y, dann hängt er unten. Auch das macht müde. Der lange Drache im dritten Flug braucht beides
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float LENKT = 6.4f, ZIEHT = .62f, ROLLT = 11.5f, GEWITTER = 6.15f, LAHM = .42f;
constexpr float PUSTE_WEG = 1 / (8.f * TAKT), ERHOLT = 1.34f, BOE_SCHIEBT = 3.3f, ROLLE_KOSTET = .09f, HAELT_KOSTET = 1 / (4.4f * TAKT);
constexpr float FLEDER = 3.2f, PAPIER = 6.6f, KREIS_R = 1.5f;
constexpr int KV_LEBEN = 26;
// Papierdrache am Boden
constexpr int PD_RUHE[STUFEN] = {200, 160, 125, 110}, PD_HOCH = 56;
constexpr float PD_STREIFEN = .95f, PD_LANG = 9.5f, PD_GREIFT = 1.35f, SCHNUR_WEG = 1 / (4.f * TAKT), SCHNUR_DA = 1 / (6.f * TAKT);
bool wach(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
}  // namespace
bool Welt::vzWach(int i) const { return wach(sp[size_t(i)]); }
V2 Welt::vzMitte() const {  // am Anfang und am Ende ziehen die Gänse wirklich los, dazwischen steht der Schwarm
    const auto& q = plan.zwei[size_t(zug.k)];
    const float halb = VZ_WEG / 2, s = zug.s;
    return q.griff[0] + V2{std::min(s, halb) + std::max(0.f, s - (vzPlan().lang - halb)), 0};
}
V2 Welt::vzPlatz(int n) const { return {1.6f - 1.7f * float((n + 1) / 2), n ? (n % 2 ? -1.25f : 1.25f) * float((n + 1) / 2) : 0.f}; }  // die Pfeilform beim Losfliegen
bool Welt::vzImSchatten(int i) const {  // schräg hinter einer Gans, je weiter dahinter, desto breiter
    for (int j = 0; j < MAX_SPIELER; j++) {
        if (j == i || !vzWach(j)) continue;
        const V2 d = zug.o[size_t(j)] - zug.o[size_t(i)];
        if (d.x > .75f && d.x < 4.9f && std::fabs(d.z) < 1.2f + .12f * d.x) return true;
    }
    return false;
}
void Welt::vzStoss(int i, V2 von, int schaden) {
    auto& s = zug;
    const size_t n = size_t(i);
    V2 weg = s.o[n] - von;
    s.v[n] = norm(laenge(weg) > .01f ? weg : V2{-1, 0}) * 6.5f;
    if (schaden > 0) schadeSpieler(i, schaden, vzMitte() + von, -1);
    sp[n].schub = {};
}
void Welt::vzLos(int k) {
    zug = Vogelzug{}, zug.k = k;
    zug.weg.assign(vzPlan().dinge.size(), 0);
    int n = 0;
    for (int runde = 0; runde < 2; runde++)  // Menschen sitzen vorn auf, sie sollen es zuerst spüren
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!p.aktiv || p.computer != (runde == 1)) continue;
            if (laenge(p.pos - vzMitte()) > 8) p.pos = vzMitte() + vzPlatz(n);
            zug.wer[size_t(i)] = n++, zug.o[size_t(i)] = p.pos - vzMitte();
            p.z = p.z == SZ::Blase ? p.z : SZ::Frei, p.y = p.vy = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1, p.ladung = 0, p.voll = p.rennt = p.halten = false;
        }
    melde(EA::VzAb, plan.zwei[size_t(k)].griff[0]);
}
void Welt::vzDa() {
    const int k = zug.k;
    auto& z = zwei[size_t(k)];
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (!p.aktiv) continue;
        if (p.z == SZ::Blase) befreie(i, -1);
        p.pos = plan.zwei[size_t(k)].griff[1] + vzPlatz(zug.wer[size_t(i)]), p.schutz = std::max(p.schutz, 60), p.vorher.hoch = p.vorher.sprung = true;
        sicher[size_t(i)] = p.pos, nass[size_t(i)] = 0;
        gutschrift(i, 8);
    }
    z.offen = true, z.t = 0, z.auf = 1, teamPunkte += 3;
    zug.k = -1;
    while (size_t(wegNr) + 1 < plan.weg.size() && plan.weg[size_t(wegNr)].x < plan.zwei[size_t(k)].griff[1].x + 1.5f) wegNr++;  // der Pfeil zeigt weiter, nicht zurück in den Himmel
    melde(EA::VzDa, plan.zwei[size_t(k)].griff[1]);
    melde(EA::ZweiOffen, plan.zwei[size_t(k)].griff[1], float(k), El::Kein, {13, 0});
}
// ---------- Ein Held auf seiner Gans ----------
bool Welt::vzHeld(int i, const Eingabe& e, bool neuRolle, bool neuY) {
    auto& s = zug;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    const bool y = e.hilf || e.sprung;
    auto& o = s.o[n];
    auto& v = s.v[n];
    p.y = p.vy = 0, p.laeuft = p.rennt = p.voll = false, p.ladung = 0, p.schub = p.gleit = {}, p.blick = {1, 0}, p.rettet = p.oeffnet = -1, p.fest = 0;
    for (int* t : {&s.rolle[n], &s.rollRuhe[n], &s.rollMerk[n], &s.schussRuhe[n], &p.schutz}) *t = std::max(0, *t - 1);
    const bool landet = s.s > vzPlan().lang - 24, geht = s.t > VZ_AB && !landet;
    if (!geht) {  // Start und Landung machen die Gänse allein
        const V2 d = vzPlatz(s.wer[n]) - o;
        o = o + d * (landet ? .045f : .055f), v = {};
        if (p.z != SZ::Blase) p.z = SZ::Frei;
        p.pos = vzMitte() + o;
        return true;
    }
    if (p.z == SZ::Blase) {  // seine Gans trägt ihn mit. Ein Freund daneben, und die Blase platzt
        p.t++;  // schlafen alle, macht ablauf() alle wieder wach
        if (s.drache.haelt == i) s.drache.haelt = -1, s.drache.z = VK_SCHWEBT, s.drache.t = 0, melde(EA::VzDraLos, p.pos, float(i), El::Kein, {1, 0});
        int freund = -1;
        for (int j = 0; j < MAX_SPIELER; j++)
            if (j != i && vzWach(j) && laenge(s.o[size_t(j)] - o) < 1.75f) freund = j;
        p.rettung = freund >= 0 ? p.rettung + 1.f / 50 : std::max(0.f, p.rettung - .01f);
        const V2 d = V2{-3.4f, std::clamp(o.z, -3.6f, 3.6f)} - o;
        v = v + (d * 1.6f - v) * .08f, o = o + v * DT, p.pos = vzMitte() + o;
        if (freund < 0 && std::any_of(sp.begin(), sp.end(), wach)) s.weckt[n]++;  // schläft der ganze Zug, wacht keiner von allein auf
        if (p.rettung >= 1 || s.weckt[n] > VZ_WECKT) befreie(i, freund), s.weckt[n] = 0, s.puste[n] = std::max(.6f, s.puste[n]), s.matt[n] = false, melde(EA::VzBefreit, p.pos, float(i));
        return true;
    }
    p.z = SZ::Frei, s.weckt[n] = 0;
    V2 will = e.weg * LENKT;
    if (s.matt[n]) {  // außer Puste: nach vorn kommt sie nicht mehr, nach hinten in den Windschatten schon. Von selbst weicht sie nicht, sonst flöge der Zug allein ans Ziel
        const float vor = s.vorn >= 0 && s.vorn != i ? s.o[size_t(s.vorn)].x - 1.4f - o.x : -1.f;
        will = {vor > 0 ? will.x * .7f - .5f : std::min(will.x * 1.1f, 0.f), will.z * .7f};
    }
    if (vzBoe() && s.schatten[n] <= 0) will.x -= BOE_SCHIEBT;
    if (s.drache.haelt == i) will = will * .6f;
    if (s.rolle[n] > 0) v = s.roll[n] * ROLLT;
    else if (const V2 d = will - v; laenge(d) > ZIEHT) v = v + norm(d) * ZIEHT;
    else v = will;
    o = o + v * DT;
    if (o.x < -VZ_HINTEN || o.x > VZ_VORN) o.x = std::clamp(o.x, -VZ_HINTEN, VZ_VORN), v.x = 0;
    if (std::fabs(o.z) > VZ_QUER) o.z = std::clamp(o.z, -VZ_QUER, VZ_QUER), v.z = 0;
    p.pos = vzMitte() + o;
    // Y: die Schnur des langen Drachen
    auto& d = s.drache;
    if (d.haelt == i && !y) d.haelt = -1, d.z = VK_SCHWEBT, d.t = 0, melde(EA::VzDraLos, p.pos, float(i));
    if ((d.z == VK_SCHWEBT || d.z == VK_HAENGT) && d.haelt != i && y) {
        const bool nah = laenge(d.ende - o) < (d.haelt >= 0 ? 2.1f : 1.6f);
        if (nah && !s.matt[n] && s.puste[n] > .12f && (neuY || d.haelt < 0)) {
            const int alt = d.haelt;
            d.haelt = i, d.frei = 0;
            if (d.z != VK_HAENGT) d.z = VK_HAENGT, d.t = 0;
            if (alt >= 0) sterneDazu(i, 8), sterneDazu(alt, 8);
            melde(EA::VzDraFasst, p.pos, float(i), El::Kein, {alt >= 0 ? 1.f : 0.f, 0});
        } else if (neuY) melde(EA::VzNein, p.pos, float(i), El::Kein, {nah ? 1.f : 2.f, 0});
    } else if (neuY) neuRolle = true;
    if (neuRolle && d.haelt != i) s.rollMerk[n] = 14;
    if (s.rollMerk[n] > 0 && s.rolle[n] <= 0 && s.rollRuhe[n] <= 0) {
        s.rollMerk[n] = 0;
        if (s.matt[n] || s.puste[n] < ROLLE_KOSTET + .03f) melde(EA::VzNein, p.pos, float(i), El::Kein, {1, 0});
        else {
            s.rolle[n] = VZ_ROLLE, s.rollRuhe[n] = VZ_ROLLE + 14, s.puste[n] -= ROLLE_KOSTET, p.schutz = std::max(p.schutz, VZ_ROLLE + 4);
            s.roll[n] = laenge(e.weg) > .2f ? norm(e.weg) : V2{0, o.z > 0 ? -1.f : 1.f};
            melde(EA::VzRolle, p.pos, float(i), El::Kein, s.roll[n]);
        }
    }
    if ((e.angriff || e.spezial) && s.schussRuhe[n] <= 0 && d.haelt != i) vzSchiesst(i);
    return true;
}
void Welt::vzSchiesst(int i) {  // jeder auf seine Art
    auto& s = zug;
    static constexpr float TEMPO[5] = {9, 9.5f, 17, 8.5f, 13}, DICK[5] = {1.25f, .34f, .3f, .5f, .45f};
    static constexpr int RUHE[5] = {24, 26, 22, 30, 40};
    const auto h = size_t(sp[size_t(i)].held);
    s.schussRuhe[size_t(i)] = RUHE[h];
    for (auto& q : s.schuss) {
        if (q.lebt) continue;
        q = VzSchuss{}, q.lebt = true, q.wer = i, q.r = DICK[h], q.o = s.o[size_t(i)] + V2{.7f, 0}, q.v = {TEMPO[h], 0};
        melde(EA::VzSchuss, sp[size_t(i)].pos, float(i));
        return;
    }
}
// ---------- Was fliegt ----------
void Welt::vzSchuesse() {
    auto& s = zug;
    auto& d = s.drache;
    const bool haengt = d.z == VK_HAENGT;
    for (auto& q : s.schuss) {
        if (!q.lebt) continue;
        q.t++;
        const Held h = sp[size_t(q.wer)].held;
        if (h == Held::Magier) {  // sucht sich das nächste Ziel
            V2 zu{};
            float nah = 6.5f;
            for (auto& f : s.feind)
                if (f.lebt && f.o.x > q.o.x - .5f && laenge(f.o - q.o) < nah) nah = laenge(f.o - q.o), zu = f.o - q.o;
            if (haengt && nah > 6) zu = d.o - q.o;
            if (laenge(zu) > .1f) q.v = norm(norm(q.v) * 8.f + norm(zu)) * laenge(q.v);
        } else if (h == Held::Schnitzer) q.r = std::min(1.5f, .5f + .024f * float(q.t));
        else if (h == Held::Klapper) {
            if (!q.heim && q.t > 26) q.heim = true, q.traf = 0;
            if (q.heim) {
                const V2 z = s.o[size_t(q.wer)] - q.o;
                q.v = norm(z) * 13.f;
                if (laenge(z) < .6f) q.lebt = false;
            }
        }
        q.o = q.o + q.v * DT;
        if (q.o.x > 13 || std::fabs(q.o.z) > 8 || q.t > (h == Held::Ritter ? 28 : 110)) {
            q.lebt = false;
            continue;
        }
        for (size_t n = 0; n < s.feind.size() && q.lebt; n++) {
            auto& f = s.feind[n];
            if (!f.lebt || (q.traf >> n & 1) || laenge(f.o - q.o) > q.r + .55f) continue;
            q.traf |= 1 << n, f.lebt = false;
            if (h == Held::Magier) q.lebt = false;
            sterneDazu(q.wer, 4), gutschrift(q.wer, 2);
            melde(EA::VzTrifft, vzMitte() + f.o, float(q.wer), El::Kein, {f.papier ? 1.f : 0.f, 0});
        }
        if (!q.lebt || !(haengt || d.z == VK_SCHWEBT) || (q.traf >> 20 & 1) || laenge(d.o - q.o) > KREIS_R + q.r * .6f) continue;
        if (!haengt) continue;  // er schwebt zu hoch, der Schuss geht unter ihm durch
        q.traf |= 1 << 20;
        if (h == Held::Magier || h == Held::Schuetze) q.lebt = false;
        d.leben -= 2, sterneDazu(q.wer, 3), gutschrift(q.wer, 1);
        melde(EA::VzDraTrifft, vzMitte() + d.o, float(q.wer));
        if (d.leben > 0) continue;
        d.schleifen--, d.leben = KV_LEBEN + 3 * (spielerzahl() > 3), d.t = 0;
        gutschrift(q.wer, 5);
        if (d.haelt >= 0) gutschrift(d.haelt, 5);
        d.haelt = -1;
        melde(EA::VzSchleife, vzMitte() + d.o, float(d.schleifen), El::Kein, {float(q.wer), 0});
        d.z = d.schleifen > 0 ? VK_ZIELT : VK_WEG;
        if (d.z == VK_ZIELT) d.bahn = s.vorn >= 0 ? s.o[size_t(s.vorn)].z : 0, melde(EA::VzDraZielt, vzMitte() + V2{0, d.bahn});
        else teamPunkte += 3, melde(EA::VzDraWeg, vzMitte() + d.o);
    }
}
void Welt::vzFeindeTakt() {
    auto& s = zug;
    for (auto& f : s.feind) {
        if (!f.lebt) continue;
        f.t++;
        f.o = f.o + f.v * DT;
        if (!f.papier) f.o.z += kosinus(float(f.t) * .055f) * 1.5f * DT;
        if (f.o.x < -14 || f.t > 700 || std::fabs(f.o.z) > 9) {
            f.lebt = false;
            continue;
        }
        for (int i = 0; i < MAX_SPIELER; i++) {
            if (!vzWach(i) || laenge(s.o[size_t(i)] - f.o) > VZ_DICK + .4f || s.rolle[size_t(i)] > 0 || sp[size_t(i)].schutz > 0) continue;
            vzStoss(i, f.o, 2), f.lebt = false;
            melde(EA::VzBums, vzMitte() + f.o, float(i), El::Kein, {1, 0});
            break;
        }
    }
}
void Welt::vzDrache() {
    auto& s = zug;
    auto& d = s.drache;
    const auto& pl = vzPlan();
    if (pl.drache <= 0 || s.s < pl.drache || d.z == VK_WEG) {
        if (d.z == VK_WEG) d.t++, d.o = d.o + V2{1.2f, -1.5f} * DT;
        return;
    }
    if (d.z == VK_FEHLT) d.z = VK_KOMMT, d.t = 0, d.o = {17, 0}, d.ende = {12, 0}, d.leben = KV_LEBEN + 3 * (spielerzahl() > 3), melde(EA::VzDraKommt, vzMitte() + V2{8, 0});
    d.t++;
    const float T = float(s.t);
    V2 hin{8.2f, 3.1f * sinus(T * .014f)}, schlepp = d.o + V2{-8.2f, 1.9f * sinus(T * .019f + 1)};
    float zieht = .035f;
    if (d.haelt >= 0 && (!vzWach(d.haelt) || s.matt[size_t(d.haelt)])) {
        melde(EA::VzDraLos, vzMitte() + s.o[size_t(d.haelt)], float(d.haelt), El::Kein, {1, 0});
        d.haelt = -1, d.z = VK_SCHWEBT, d.t = 0;
    }
    if (d.z == VK_KOMMT && d.t > 90) d.z = VK_SCHWEBT, d.t = 0;
    if (d.z == VK_SCHWEBT) {
        d.frei++;
        const int alle = 128 - 16 * (VZ_SCHLEIFEN - d.schleifen);
        if (++d.wurf == alle) {  // jeder kommt einmal dran
            for (int n = 0; n < MAX_SPIELER; n++)
                if (d.wen = (d.wen + 1) % MAX_SPIELER; vzWach(d.wen)) break;
            melde(EA::VzDraMeint, vzMitte() + s.o[size_t(d.wen)], float(d.wen));
        }
        if (d.wurf >= alle + VZ_MEINT) {
            d.wurf = 0;
            for (auto& f : s.feind)
                if (!f.lebt) {
                    f = VzFeind{}, f.lebt = f.papier = true, f.o = d.o + V2{-1.2f, 0}, f.v = norm(s.o[size_t(std::max(0, d.wen))] - f.o) * PAPIER;
                    melde(EA::VzDraWirft, vzMitte() + f.o);
                    break;
                }
        }
        if (d.frei > 540) d.frei = 0, d.z = VK_ZIELT, d.t = 0, d.bahn = s.vorn >= 0 ? s.o[size_t(s.vorn)].z : 0, melde(EA::VzDraZielt, vzMitte() + V2{0, d.bahn});
    } else
        d.wurf = std::min(d.wurf, 40);
    if (d.z == VK_HAENGT) {
        const size_t h = size_t(d.haelt);
        hin = {std::clamp(s.o[h].x + 4.4f, 3.6f, 8.f), s.o[h].z * .75f + .5f * sinus(T * .16f)}, zieht = .07f, schlepp = s.o[h] + V2{.8f, 0};
        s.puste[h] -= HAELT_KOSTET;
    }
    if (d.z == VK_ZIELT) {
        hin = {10.2f, d.bahn}, zieht = .08f;
        if (d.t >= VZ_ZIELT) d.z = VK_FEGT, d.t = 0, melde(EA::VzDraFegt, vzMitte() + V2{0, d.bahn});
    }
    if (d.z == VK_FEGT) {  // einmal quer durch den Zug
        d.o = {10.2f - 24.f * float(d.t) / VZ_FEGT, d.bahn}, d.ende = d.o + V2{7, 0};
        for (int i = 0; i < MAX_SPIELER; i++)
            if (vzWach(i) && s.rolle[size_t(i)] <= 0 && sp[size_t(i)].schutz <= 0 && std::fabs(s.o[size_t(i)].z - d.bahn) < VZ_BAHN && std::fabs(s.o[size_t(i)].x - d.o.x) < 1.3f)
                vzStoss(i, {s.o[size_t(i)].x, d.bahn}, 3), melde(EA::VzBums, vzMitte() + s.o[size_t(i)], float(i), El::Kein, {2, 0});
        if (d.t >= VZ_FEGT) d.z = VK_KOMMT, d.t = 0, d.o = {17, -d.bahn * .5f}, d.ende = d.o + V2{-5, 0};
        return;
    }
    d.o = d.o + (hin - d.o) * zieht;
    schlepp.x = std::clamp(schlepp.x, -5.f, 14.f), schlepp.z = std::clamp(schlepp.z, -VZ_QUER + .4f, VZ_QUER - .4f);
    d.ende = d.ende + (schlepp - d.ende) * (d.z == VK_HAENGT ? .5f : .045f);
}
// ---------- Der Zug ----------
void Welt::vzTakt(int k) {
    auto& s = zug;
    if (s.k != k) {  // noch am Boden: Los geht es erst, wenn alle bei den Gänsen sind
        if (vzFliegt()) return;
        const V2 o = plan.zwei[size_t(k)].griff[0];
        bool alle = true, einer = false;
        for (auto& p : sp) {
            if (!p.aktiv) continue;
            const bool da = p.z != SZ::Blase && p.y < .1f && laenge(p.pos - o) < VZ_SAMMELT;
            alle &= da, einer |= da;
        }
        if (!einer) return;
        s.bereit = alle ? s.bereit + 1 : 0;
        if (s.bereit == 1) melde(EA::VzAlleDa, o);
        if (s.bereit > 55) vzLos(k);
        return;
    }
    const auto& pl = vzPlan();
    s.t++;
    const bool geht = s.t > VZ_AB && s.s < pl.lang - 24;
    for (int i = 0; i < MAX_SPIELER; i++)  // nie ineinander, sanft auseinander
        for (int j = i + 1; j < MAX_SPIELER && geht; j++) {
            if (!sp[size_t(i)].aktiv || !sp[size_t(j)].aktiv) continue;
            const V2 d = s.o[size_t(j)] - s.o[size_t(i)];
            const float l = laenge(d);
            if (l >= 1.25f || s.rolle[size_t(i)] || s.rolle[size_t(j)]) continue;
            const V2 r = (l > .01f ? d * (1 / l) : V2{0, 1}) * ((1.25f - l) * .12f);
            s.o[size_t(i)] = s.o[size_t(i)] - r, s.o[size_t(j)] = s.o[size_t(j)] + r;
        }
    // Wer ist vorn? Erst wer deutlich vor ihm fliegt, löst ihn ab
    int v = s.vorn >= 0 && vzWach(s.vorn) ? s.vorn : -1;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (vzWach(i) && (v < 0 || s.o[size_t(i)].x > s.o[size_t(v)].x + (v == s.vorn ? .45f : 0.f))) v = i;
    s.vornT++;
    if (v != s.vorn) {
        const int alt = s.vorn;
        const bool gut = geht && alt >= 0 && v >= 0 && !s.matt[size_t(alt)] && vzWach(alt) && s.puste[size_t(alt)] < .62f && s.puste[size_t(v)] > s.puste[size_t(alt)];
        if (gut) sterneDazu(v, 8), sterneDazu(alt, 8), gutschrift(v, 3), gutschrift(alt, 3);
        if (geht && v >= 0) melde(EA::VzVorn, sp[size_t(v)].pos, float(v), El::Kein, {gut ? 1.f : 0.f, float(alt)});
        s.vorn = v, s.vornT = 0;
    }
    // Puste
    const float viele = float(std::max(2, spielerzahl()));
    if (s.boe > 0 && --s.boe == VZ_BOE) melde(EA::VzBoe, vzMitte());
    for (int i = 0; i < MAX_SPIELER; i++) {
        const size_t n = size_t(i);
        s.schatten[n] = vzImSchatten(i) ? 12 : std::max(0, s.schatten[n] - 1);
        if (!vzWach(i) || !geht) continue;
        if (s.schatten[n] > 0) s.puste[n] += s.drache.haelt == i ? 0 : PUSTE_WEG * ERHOLT / (viele - 1);
        else s.puste[n] -= PUSTE_WEG * (vzBoe() ? 1.9f : 1.f) * (s.matt[n] ? -.12f : 1.f);  // nur im Windschatten erholt sie sich richtig
        s.puste[n] = std::clamp(s.puste[n], 0.f, 1.f);
        if (!s.matt[n] && s.puste[n] <= 0) s.matt[n] = true, melde(EA::VzMatt, sp[n].pos, float(i));
        else if (s.matt[n] && s.puste[n] > .3f) s.matt[n] = false;
    }
    // Vorwärts. Ist der Erste außer Puste, geht es allen langsam
    const float soll = s.vorn >= 0 && !s.matt[size_t(s.vorn)] ? 1.f : LAHM;
    s.tempo += (soll - s.tempo) * .05f;
    const float los = std::min(1.f, float(s.t) / 60), m = VZ_TEMPO * s.tempo * los * DT;
    const bool wartet = pl.drache > 0 && s.drache.z != VK_WEG && s.s >= pl.lang - VZ_HALB;  // der lange Drache versperrt den Landeplatz
    s.zog += m, s.s += wartet ? 0 : m;
    if (geht && s.t > 200) {
        const float vorher = s.sturm;
        s.sturm = std::clamp(s.sturm + (VZ_TEMPO * s.tempo - (s.sturm < 5 ? GEWITTER - .6f : GEWITTER)) * DT, -4.5f, VZ_FERN);  // es verschluckt den Zug, überholt ihn aber nie
        if (vorher >= 10.5f && s.sturm < 10.5f) melde(EA::VzNah, vzMitte() + V2{-9, 0});
        s.blitz = std::max(0, s.blitz - 1);
        bool traf = false;
        for (int i = 0; i < MAX_SPIELER && !s.blitz; i++)
            if (vzWach(i) && s.o[size_t(i)].x < 1.2f - s.sturm) {
                schadeSpieler(i, 3, sp[size_t(i)].pos - V2{2, 0}, -1), sp[size_t(i)].schub = {}, s.v[size_t(i)] = {5, 0}, traf = true;  // kein Schwung nach vorn: Sonst wechselt der Blitz sie ab
                melde(EA::VzBlitz, sp[size_t(i)].pos, float(i));
            }
        if (traf) s.blitz = 50, s.sturm += .9f;
    }
    // Was kommt
    for (; s.naechst < pl.dinge.size() && pl.dinge[s.naechst].s < s.s + 15; s.naechst++) {
        const auto& d = pl.dinge[s.naechst];
        if (d.art == VD_BOE) s.boe = VZ_BOE_SAGT + VZ_BOE, melde(EA::VzBoeSagt, vzMitte());
        if (d.art != VD_SCHWARM) continue;
        const int viel = int(d.r) + (spielerzahl() > 3);
        for (int n = 0; n < viel; n++)
            for (auto& f : s.feind)
                if (!f.lebt) {
                    f = VzFeind{}, f.lebt = true, f.o = {15 + 1.1f * float((n + 1) / 2), std::clamp(d.z + (n % 2 ? 1.25f : -1.25f) * float((n + 1) / 2), -5.f, 5.f)}, f.v = {-FLEDER - VZ_TEMPO * .45f, 0}, f.t = n * 9;
                    break;
                }
    }
    for (size_t n = 0; n < pl.dinge.size() && geht; n++) {
        const auto& d = pl.dinge[n];
        const V2 o{d.s - s.s, d.z};
        if (o.x < -10 || o.x > 9 || (d.art != VD_WOLKE && d.art != VD_STERN)) continue;
        for (int i = 0; i < MAX_SPIELER; i++) {
            if (!vzWach(i)) continue;
            const float l = laenge(s.o[size_t(i)] - o);
            if (d.art == VD_STERN && !s.weg[n] && l < 1.05f) s.weg[n] = 1, sterneDazu(i, 6), melde(EA::VzStern, vzMitte() + o, float(i));
            if (d.art == VD_WOLKE && l < d.r * .8f + VZ_DICK && s.rolle[size_t(i)] <= 0 && sp[size_t(i)].schutz <= 0) vzStoss(i, o, 3), melde(EA::VzBums, sp[size_t(i)].pos, float(i));
        }
    }
    vzDrache(), vzFeindeTakt(), vzSchuesse();
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) sp[size_t(i)].pos = vzMitte() + s.o[size_t(i)];
    if (s.s >= pl.lang) vzDa();
}
// ---------- Computerfreunde: Sie nehmen, was fehlt. Menschen gehen vor ----------
bool Welt::vzComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    e = Eingabe{};
    if (!vzFliegt()) {  // zu den Gänsen laufen und dort warten
        for (size_t k = 0; k < zwei.size(); k++) {
            const auto& q = plan.zwei[k];
            if (q.art != 13 || zwei[k].offen || p.pos.x < q.griff[0].x - 9 || p.pos.x > q.griff[0].x + 6) continue;
            const V2 d = q.griff[0] + V2{i % 2 ? .9f : -1.1f, 1.5f * float(i) - 2.2f} - p.pos;
            if (laenge(d) > (p.laeuft ? .4f : 1.2f)) e.weg = norm(d) * std::min(1.f, .3f + laenge(d));
            return true;
        }
        return false;
    }
    const auto& s = zug;
    const auto& pl = vzPlan();
    const auto& dr = s.drache;
    const size_t n = size_t(i);
    if (p.z == SZ::Blase || s.t <= VZ_AB || s.s > pl.lang - 24) return true;
    const V2 o = s.o[n];
    const float zf = float((uint32_t(takt / 45) * 7919u + uint32_t(i) * 104729u) % 100) / 100;
    const float sicht = zf > .18f + .8f * koennen ? 1.2f : 3.5f + 4 * koennen;  // träumt manchmal und sieht es spät
    // So schlecht ist es, bei x auf der Höhe z zu fliegen
    auto preis = [&](float x, float z) {
        float c = 0;
        for (auto& d : pl.dinge) {
            const float vor = d.s - s.s - x;
            if (d.art == VD_WOLKE && vor > -1.6f && vor < sicht && std::fabs(d.z - z) < d.r * .8f + .8f) c += 10 - vor;
        }
        for (auto& f : s.feind)
            if (const V2 q = f.o - V2{x, z}; f.lebt && q.x > -.5f && q.x < 3.2f && std::fabs(q.z) < 1.1f) c += 3;
        if ((dr.z == VK_ZIELT && dr.t > 14 + int(30 * (1 - koennen))) || dr.z == VK_FEGT) c += std::fabs(dr.bahn - z) < VZ_BAHN + .55f ? 9.f : 0.f;
        return c;
    };
    auto frei = [&](float x, float will) {  // die nächste gute Höhe
        float b = will, gut = 1e9f;
        for (float z = -VZ_QUER + .3f; z <= VZ_QUER; z += .4f)
            if (const float c = preis(x, z) + .5f * std::fabs(z - will) + .3f * std::fabs(z - o.z); c < gut) gut = c, b = z;
        return preis(x, will) < .1f ? will : b;
    };
    // Wer fliegt vorn, wer hält, wer schießt?
    const int v = s.vorn;
    int neu = -1, haelt = -1;
    auto kann = [&](int j) { return vzWach(j) && sp[size_t(j)].computer && !s.matt[size_t(j)] && j != dr.haelt; };
    if (v < 0 || s.matt[size_t(v)] || s.puste[size_t(v)] < VZ_WARN + .1f) {
        float best = v >= 0 && !s.matt[size_t(v)] ? s.puste[size_t(v)] + .14f : .3f;
        for (int j = 0; j < MAX_SPIELER; j++)
            if (j != v && kann(j) && s.puste[size_t(j)] > best) best = s.puste[size_t(j)], neu = j;
    }
    if (dr.z == VK_SCHWEBT || dr.z == VK_HAENGT) {
        const bool braucht = dr.haelt < 0 || s.puste[size_t(dr.haelt)] < .24f;
        float best = dr.haelt >= 0 ? .4f : .42f;
        bool mensch = false;  // ein Mensch ist schon bei der Schnur
        for (int j = 0; j < MAX_SPIELER; j++) mensch |= vzWach(j) && !sp[size_t(j)].computer && j != dr.haelt && s.puste[size_t(j)] > .3f && laenge(s.o[size_t(j)] - dr.ende) < 1.7f && dr.t < 100;
        for (int j = 0; j < MAX_SPIELER && braucht && !mensch; j++)
            if (j != v && j != neu && kann(j) && s.puste[size_t(j)] > best) best = s.puste[size_t(j)], haelt = j;
    }
    V2 ziel = o;
    if (dr.haelt == i) {
        e.hilf = s.puste[n] > .05f;
        ziel = {std::min(o.x, .5f), frei(o.x, std::clamp(v >= 0 ? s.o[size_t(v)].z : 0.f, o.z - 1.5f, o.z + 1.5f))};
    } else if (haelt == i) {
        ziel = dr.ende + V2{dr.haelt >= 0 ? -1.4f : 0.f, 0};
        if (laenge(dr.ende - o) < 1.45f) e.hilf = takt % 10 < 6 || dr.haelt < 0;
    } else if (neu == i || (v == i && neu < 0) || v < 0) {
        const float x = neu == i && v >= 0 ? std::min(VZ_VORN - .1f, std::max(2.6f, s.o[size_t(v)].x + 1.2f)) : std::min(std::max(o.x, 1.8f), 3.4f);
        ziel = {x, frei(x, 0)};
        if (dr.z == VK_HAENGT && std::fabs(dr.o.z) < 4) ziel.z = frei(x, dr.o.z);
    } else {
        int r = 0;  // der wievielte hinter dem Ersten
        for (int j = 0; j < i; j++) r += j != v && j != neu && j != dr.haelt && j != haelt && vzWach(j) && sp[size_t(j)].computer;
        const int hinter = neu >= 0 && neu != i && v == i ? neu : v;
        const V2 a = s.o[size_t(hinter)];
        const float x = std::max(-VZ_HINTEN + 1.5f, a.x - 2.2f - 1.5f * float(r / 2)), z = std::clamp(a.z + (r % 2 ? 1.f : -1.f) * (a.z > 0 ? 1.f : -1.f), -VZ_QUER + .3f, VZ_QUER - .3f);
        ziel = {x, preis(x, z) < .1f ? z : x < a.x - 1.8f && preis(x, a.z) < .1f ? a.z : frei(x, z)};
        if (ziel.z == a.z) ziel.x = a.x - 2.f - 1.5f * float(r);  // im Gänsemarsch
        for (int j = 0; j < MAX_SPIELER; j++)  // einen Freund aus der Blase holen
            if (r == 0 && sp[size_t(j)].aktiv && sp[size_t(j)].z == SZ::Blase && s.t % 600 > 60) ziel = s.o[size_t(j)] + V2{1.2f, 0}, ziel.z = frei(ziel.x, ziel.z);
    }
    const V2 d = ziel - o;
    if (laenge(d) > .16f) e.weg = norm(d) * std::min(1.f, laenge(d) * .9f + .05f);
    if (koennen < .7f && zf > .35f + .7f * koennen) e.weg = e.weg * .4f;  // träumt kurz
    for (auto& w0 : pl.dinge)  // zu knapp: mit einer Rolle hindurch
        if (const V2 q{w0.s - s.s - o.x, w0.z - o.z}; w0.art == VD_WOLKE && q.x > -.4f && q.x < 1.9f && std::fabs(q.z) < w0.r * .8f + VZ_DICK && zf < koennen - .15f && s.puste[n] > .25f) e.hoch = takt % 10 < 3;
    if (dr.z == VK_FEGT && std::fabs(dr.bahn - o.z) < VZ_BAHN && dr.o.x - o.x < 3 && dr.o.x > o.x - 1 && zf < koennen) e.hoch = takt % 6 < 3;
    for (auto& f : s.feind)
        if (const V2 q = f.o - o; f.lebt && q.x > 0 && q.x < (p.held == Held::Ritter ? 3.6f : 9.f) && std::fabs(q.z) < (p.held == Held::Magier ? 2.5f : p.held == Held::Ritter ? 1.4f : .8f) && zf < .3f + .65f * koennen) e.angriff = true;
    if (const V2 q = dr.o - o; dr.z == VK_HAENGT && dr.haelt != i && q.x > 0 && std::fabs(q.z) < (p.held == Held::Magier ? 4.f : 1.5f) && zf < .2f + .75f * koennen) e.angriff = true;
    return true;
}
// ---------- Papierdrache. zahl: 0 schwebt, 1 zielt, 2 saust, 3 hängt an der Schnur, 4 reißt sich los. nach: das Ende der Schnur. hilfe: wer hält, plus eins ----------
float drachenHoch(const Gegner& g) {
    const float u = std::clamp(float(g.frist) / float(g.zahl == 4 ? PD_HOCH : 24), 0.f, 1.f), glatt = u * u * (3 - 2 * u);
    return g.zahl == 3 ? PD_OBEN + (.35f - PD_OBEN) * glatt : g.zahl == 4 ? .35f + (PD_OBEN - .35f) * glatt : g.zahl == 2 ? .9f : g.zahl == 1 ? PD_OBEN + .4f * glatt : PD_OBEN;
}
int Welt::schnurBei(V2 p, float r) const {
    int b = -1;
    for (int g = 0; g < MAX_GEGNER; g++)
        if (const auto& q = ge[size_t(g)]; q.lebt && q.art == Art::Papierdrache && q.z != GZ::Entsteht && (q.zahl == 0 || q.zahl == 1 || q.zahl == 3))
            if (const float l = laenge(q.nach - p); l < r) r = l, b = g;
    return b;
}
void Welt::drachenLos(int i, bool rutscht) {
    auto& g = ge[size_t(i)];
    const int wer = g.hilfe - 1;
    g.hilfe = 0, g.zahl = 4, g.frist = 0;
    melde(EA::PdLos, g.nach, float(wer), El::Kein, {rutscht ? 1.f : 0.f, 0});
}
void Welt::papierdrache(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    const V2 dort = sp[size_t(ziel)].pos, d = dort - g.pos;
    if (laenge(g.nach) < .01f || laenge(g.nach - g.pos) > 9) g.nach = g.pos + V2{-1.6f, 1};
    g.frist++;
    if (g.zahl == 3) {
        const auto& p = sp[size_t(std::max(0, g.hilfe - 1))];
        if (g.hilfe <= 0 || !wach(p) || p.z != SZ::Frei) return drachenLos(i, false);
        const V2 hin = p.pos + norm(g.pos - p.pos) * 2.1f + V2{.35f * sinus(float(g.frist) * .2f), 0};
        g.pos = g.pos + (hin - g.pos) * .06f, g.nach = p.pos + norm(g.pos - p.pos) * .5f, g.blick = norm(p.pos - g.pos);
        imFeld(g.pos, .7f);
        return;
    }
    // Die Schnur schleift hinterher, immer erreichbar
    V2 schlepp = g.pos - g.blick * 2.3f;
    imFeld(schlepp, 1.1f);
    g.nach = g.nach + (schlepp - g.nach) * .07f;
    if (g.zahl == 4) {
        if (g.frist >= PD_HOCH) g.zahl = 0, g.frist = 0;
        return;
    }
    if (g.zahl == 1) {
        if (g.frist < g.dauer) return;
        g.zahl = 2, g.frist = 0, melde(EA::PdSaust, g.pos, float(i));
        return;
    }
    if (g.zahl == 2) {
        g.pos = g.von + g.blick * (PD_LANG * std::min(1.f, float(g.frist) / PD_SAUST));
        imFeld(g.pos, .7f);
        if (g.frist >= PD_SAUST + 14) g.zahl = 0, g.frist = 0;
        return;
    }
    g.blick = norm(g.blick + norm(d) * .05f);
    const V2 quer{d.z, -d.x};  // zieht seine Kreise um die Helden
    const V2 lauf = weit > 5.4f ? norm(d) : weit < 3.4f ? norm(d) * -1.f : norm(quer) * (i % 2 ? 1.f : -1.f);
    g.pos = g.pos + lauf * (lauftempo(g) * DT);
    imFeld(g.pos, .7f);
    if (g.frist < PD_RUHE[int(stufe)] + i * 31 % 50 || weit > 8 || !darfAngreifen()) return;
    g.zahl = 1, g.frist = 0, g.dauer = std::max(PD_ZIELT, ansagezeit(a.ansage)), g.blick = norm(d), g.von = g.pos;
    gefahr(GF::Bahn, g.pos, g.pos + g.blick * PD_LANG, 0, PD_STREIFEN, g.dauer + PD_SAUST / 3, PD_SAUST / 2, a.schaden, i);
    melde(EA::PdZielt, g.pos, float(i));
}
bool Welt::drachenTrifft(int i, int held, Ha art) {  // Wahr: ging ins Leere, er schwebt zu hoch
    auto& g = ge[size_t(i)];
    if (drachenHaengt(g)) {
        if (g.hilfe > 0 && g.blitz <= 0) melde(EA::PdTraf, g.pos, float(held)), gutschrift(g.hilfe - 1, 1);
        return false;
    }
    if (g.blitz <= 0 && art != Ha::Neben) g.blitz = 6, melde(EA::PdZuHoch, g.pos, float(held));
    return true;
}
bool Welt::drachenHeld(int i, const Eingabe& e, bool neuY) {  // Y halten: die Schnur festhalten
    auto& p = sp[size_t(i)];
    int g = -1;
    for (int n = 0; n < MAX_GEGNER; n++)
        if (const auto& q = ge[size_t(n)]; q.lebt && q.art == Art::Papierdrache && q.zahl == 3 && q.hilfe == i + 1) g = n;
    if (p.z != SZ::Frei || !(e.hilf || e.sprung)) {
        if (g >= 0) drachenLos(g, false);
        return false;
    }
    if (g < 0) {
        g = schnurBei(p.pos, PD_GREIFT + .3f);
        if (g < 0 || blaseBei(i) >= 0) return false;  // einen Freund wecken geht vor
        auto& q = ge[size_t(g)];
        if (schnur[size_t(i)] < .25f) {
            if (neuY) melde(EA::VzNein, p.pos, float(i), El::Kein, {1, 0});
            return true;
        }
        if (q.zahl == 3 && !neuY) return false;
        const int alt = q.hilfe - 1;
        if (alt >= 0) sterneDazu(i, 8), sterneDazu(alt, 8);
        else q.frist = 0;
        for (auto& f : gf)
            if (f.lebt && f.von == g) f.lebt = false;
        q.zahl = 3, q.hilfe = i + 1;
        gutschrift(i, 3);
        melde(EA::PdFasst, p.pos, float(i), El::Kein, {alt >= 0 ? 1.f : 0.f, 0});
    }
    p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1, p.stemmt = 2;
    p.blick = norm(ge[size_t(g)].pos - p.pos);
    if ((schnur[size_t(i)] -= SCHNUR_WEG + SCHNUR_DA) <= 0) schnur[size_t(i)] = 0, drachenLos(g, true);
    return true;
}
void Welt::schnurTakt() {
    for (auto& s : schnur) s = std::min(1.f, s + SCHNUR_DA);
}
// Einer geht zur Schnur, ein zweiter löst ihn ab, bevor sie durchrutscht. Alle anderen hauen zu
bool Welt::drachenComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (kampf < 0 || p.z != SZ::Frei || einerInBlase()) return false;
    const float zf = float((uint32_t(takt / 60) * 7919u + uint32_t(i) * 104729u) % 100) / 100;
    std::array<bool, MAX_SPIELER> weg{};  // hat schon eine Aufgabe
    auto stoert = [&](V2 o, float r) {  // erst die Kleinen, dann die Schnur
        for (auto& q : ge)
            if (q.lebt && q.art != Art::Papierdrache && q.z != GZ::Entsteht && q.z != GZ::Betaeubt && int(q.art) < ARTEN && laenge(q.pos - o) < r) return true;
        return false;
    };
    for (int g = 0; g < MAX_GEGNER; g++) {
        const auto& q = ge[size_t(g)];
        if (!q.lebt || q.art != Art::Papierdrache || q.z == GZ::Entsteht) continue;
        const int h = q.zahl == 3 ? q.hilfe - 1 : -1;
        if (h == i) {
            if (zf < koennen && stoert(p.pos, 1.7f)) return false;  // loslassen und sich wehren
            return e = Eingabe{}, e.hilf = true, true;
        }
        if (h >= 0) weg[size_t(h)] = true;
        if (h >= 0 && schnur[size_t(h)] > .3f) continue;
        int wer = -1;
        float nah = 1e9f;
        bool mensch = false;
        for (int j = 0; j < MAX_SPIELER; j++) {
            const auto& o = sp[size_t(j)];
            if (!wach(o) || weg[size_t(j)] || schnur[size_t(j)] < .5f) continue;
            const float l = laenge(o.pos - q.nach);
            if (!o.computer) mensch |= l < 2.2f && o.stemmt > 0;
            else if (l < nah) nah = l, wer = j;
        }
        if (wer < 0 || mensch) continue;
        weg[size_t(wer)] = true;
        if (wer != i || zf > .35f + .7f * koennen || stoert(p.pos, h < 0 ? 5.f : 2.5f)) continue;
        if (q.zahl == 2 || q.zahl == 4) {
            e = Eingabe{};
            if (const V2 d = q.nach - p.pos; laenge(d) > 1.5f) e.weg = norm(d);
            return true;
        }
        e = Eingabe{};
        const V2 d = q.nach - p.pos;
        if (laenge(d) > PD_GREIFT * .8f) e.weg = norm(d);
        else e.hilf = h < 0 || takt % 12 < 6;
        return true;
    }
    return false;
}
}  // namespace sim
