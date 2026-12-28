// W-5 „Das Auge des Sturms“: Husch, Pusta und Wirbel. Schläft einer ein, weckt ihn der nächste, darum müssen alle drei zugleich müde sein.
// Der Rahmen (K.O., Runden) ist der Bossbaustein in ziel.cpp, je Wind ein Stück. Bauplan: docs/LEVEL-W-5.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float HUSCH_TEMPO = 19, SACK_FAENGT = 1.35f, SACK_GREIFT = 1.5f, PUSTA_WEIT = 9.5f, WIRBEL_TEMPO = 6.4f, BAND_LANG = 3.1f, BAND_GREIFT = 1.45f, SCHWEBT = 3.2f;
constexpr int MUEDE[STUFEN] = {24 * TAKT, 18 * TAKT, 14 * TAKT, 11 * TAKT}, WACHHAU = 36, WIRBELT = 330, BAND_NOETIG = 66, RUTSCHT_AB = 150, KISSEN_NEU = 5 * TAKT, SALVEN = 2;
static const ZielPlan EINZELN[WINDE] = {
    {BA::DreiWinde, {{ZS::Windsack}}, {{0}}, Art::Knochling},
    {BA::DreiWinde, {{ZS::Kissen}}, {{1}}, Art::Knochling},
    {BA::DreiWinde, {{ZS::Band}}, {{2}}, Art::Knochling},
};
static ZS stueck(int wind) { return wind == WI_HUSCH ? ZS::Windsack : wind == WI_PUSTA ? ZS::Kissen : ZS::Band; }

const ZielPlan* Welt::wiPlan() const {
    if (const auto* k = kampf >= 0 ? &plan.kampf[size_t(kampf)] : nullptr; k && k->winde.size() == 1) return &EINZELN[size_t(k->winde[0])];
    return zielPlan(BA::DreiWinde);
}
// ---------- Aufbau ----------
void Welt::windeStarten() {
    winde = Winde{};
    auto& s = winde;
    const auto& wer = plan.kampf[size_t(kampf)].winde;
    if (wer.size() == 1) s.wer = {wer[0], -1, -1}, s.zahl = 1;
    for (int k = 1; k < s.zahl; k++) boss.teil[size_t(k)] = teil(wiHeim(k), bossWerte().dick);
    ge[size_t(boss.teil[0])].pos = wiHeim(0);
    const V2 m = feldMitte(), h = feldHalb();
    if (wiKoerper(WI_HUSCH) >= 0) s.sack = {{{{m.x - h.x * .58f, m.z - h.z * .18f}}, {{m.x + h.x * .58f, m.z - h.z * .18f}}, {{m.x, m.z + h.z * .55f}}}};
    if (wiKoerper(WI_PUSTA) >= 0)
        for (int k = 0; k < WINDE; k++) s.kissen[size_t(k)].z = 1, s.kissen[size_t(k)].t = 25 - 12 * k, s.kissen[size_t(k)].o = wiKissenOrt(k);
}
V2 Welt::wiHeim(int k) const {
    const float a = float(k) * 2.0944f + float(takt) * .0045f, f = winde.zahl == 1 ? .22f : .4f;
    return feldMitte() + V2{sinus(a) * feldHalb().x * f, kosinus(a) * feldHalb().z * f - .6f};
}
V2 Welt::wiKissenOrt(int k) const {
    constexpr V2 O[2][WI_KISSEN] = {{{-.34f, -.62f}, {.34f, -.62f}, {.55f, .5f}}, {{-.72f, -.6f}, {-.72f, .6f}, {.02f, -.72f}, {.02f, .72f}}};
    const int w = boss.art == BA::Nimbus;
    return feldMitte() + V2{O[w][k].x * feldHalb().x, O[w][k].z * feldHalb().z};
}
int Welt::wiKoerper(int wind) const {
    for (int k = 0; k < winde.zahl; k++)
        if (winde.wer[size_t(k)] == wind) return k;
    return -1;
}
int Welt::wiStueck(int k) const {  // welches Stück des Panzers gehört zu diesem Körper
    const auto& r = wiPlan()->was[std::clamp(boss.phase, 0, ZIEL_RUNDEN - 1)];
    for (int n = 0; n < ZIEL_STUECKE; n++)
        if (r[n] == stueck(winde.wer[size_t(k)])) return n;
    return 0;
}
bool Welt::wiMuede(int k) const { return k >= 0 && k < winde.zahl && (boss.panzer.fertig >> wiStueck(k) & 1); }
int Welt::wiAn() const { return boss.art == BA::DreiWinde && boss.z == BZ::Angriff ? boss.angriff : -1; }  // welcher Angriff läuft, -1 keiner
bool Welt::wiSaugt() const { return wiAn() == WI_PUSTA && boss.t > 18 && boss.t < boss.ansage; }
bool Welt::wiDreht() const { return wiAn() == WI_WIRBEL && boss.t > boss.ansage; }
int Welt::wiLang() const { return MUEDE[int(stufe)] * (boss.phase > 1 ? 4 : 5) / 5; }
int Welt::wiHalten() const {  // so viele braucht es am Band
    int n = 0;
    for (auto& p : sp) n += p.aktiv && p.z != SZ::Blase;
    return std::clamp(n, 1, 2);
}
int Welt::wiTraegt(int i) const {  // ein Federkissen, bei Nimbus eine Regenwolke
    if (boss.art != BA::DreiWinde && !niDa(NI_MAUL)) return -1;
    for (int k = 0; k < WI_KISSEN; k++)
        if (winde.kissen[size_t(k)].z == 3 && winde.kissen[size_t(k)].wer == i) return k;
    return -1;
}
int Welt::wiHaelt(int i) const {  // welchen Sack er aufhält. WI_SAECKE: das Band
    if (boss.art != BA::DreiWinde) return -1;
    for (int k = 0; k < WI_SAECKE; k++)
        if (winde.sack[size_t(k)].wer == i) return k;
    return winde.haelt[size_t(i)] > 0 ? WI_SAECKE : -1;
}
ZS Welt::wiAufgabe() const {  // wer gerade angreift, sagt, worum es geht
    if (const int a = wiAn(); a >= 0 && a < WINDE)
        if (const int k = wiKoerper(a); k >= 0 && !wiMuede(k)) return stueck(a);
    return ZS::Keine;
}
void Welt::wiBereit() {
    auto& s = winde;
    s.muede = {}, s.haelt = {}, s.zug = 0, s.letzt = -1;
    for (auto& q : s.sack) q.wer = -1;
}
static void bahnenWeg(std::array<Gefahr, MAX_GEFAHREN>& gf, int von) {
    for (auto& f : gf)
        if (f.lebt && f.von == von) f.lebt = false;
}

// ---------- Läuft immer mit ----------
void Welt::windeTakt() {
    auto& b = boss;
    auto& s = winde;
    if (b.z == BZ::Befreit) return;
    const bool kampfDa = panzerDa();
    for (int k = 0; k < s.zahl; k++) {  // wer schläft, wacht irgendwann wieder auf
        const int bit = 1 << (kampfDa ? wiStueck(k) : 0);
        auto& m = s.muede[size_t(k)];
        if (!kampfDa) {
            m = 0;
            continue;
        }
        if (!(b.panzer.fertig & bit)) {
            m = 0;
            continue;
        }
        auto& g = ge[size_t(b.teil[size_t(k)])];
        if (m <= 0) {
            m = wiLang(), melde(EA::WiMuede, g.pos, float(s.wer[size_t(k)]));
        } else if (--m == 0) {
            b.panzer.fertig &= ~bit;
            melde(EA::WiWach, g.pos, float(s.wer[size_t(k)]));
        } else if (m == 3 * TAKT)
            melde(EA::WiGleich, g.pos, float(s.wer[size_t(k)]));
    }
    const int an = wiAn() >= 0 && wiAn() < WINDE ? b.krone : -1;
    if (b.z != BZ::Wanken)
        for (int k = 0; k < s.zahl; k++) {  // wer nicht dran ist, schwebt seine Runde
            if (k == an || wiMuede(k)) continue;
            auto& g = ge[size_t(b.teil[size_t(k)])];
            const V2 d = wiHeim(k) - g.pos;
            if (laenge(d) > .1f) g.pos = g.pos + norm(d) * std::min(laenge(d), SCHWEBT * DT);
            if (b.ziel >= 0) g.blick = norm(g.blick + norm(sp[size_t(b.ziel)].pos - g.pos) * .06f);
        }
    // Außen zieht ab der zweiten Runde der Wind im Kreis, in der Mitte ist es still
    if (kampfDa && s.zahl == WINDE && b.phase)
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!p.aktiv || p.z == SZ::Blase || wiHaelt(i) >= 0 || !wiAussen(p.pos)) continue;
            const V2 d = p.pos - feldMitte();
            p.pos = p.pos + norm(V2{d.z * 1.3f, -d.x / 1.3f}) * ((b.phase > 1 ? 1.7f : 1.2f) * (erwacht(i) ? VOLL_STEHT : 1.f) * DT);
            imFeld(p.pos, .5f);
        }
    for (int k = 0; k < WI_SAECKE; k++) {
        auto& q = s.sack[size_t(k)];
        if (q.wer >= 0 && (!sp[size_t(q.wer)].aktiv || sp[size_t(q.wer)].z != SZ::Frei || sp[size_t(q.wer)].stemmt <= 0)) q.wer = -1;
        q.auf = std::clamp(q.auf + (q.wer >= 0 ? .09f : -.07f), 0.f, 1.f);
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        s.ruhe[size_t(i)] = std::max(0, s.ruhe[size_t(i)] - 1);
        if (s.haelt[size_t(i)] && (!wiDreht() || !sp[size_t(i)].aktiv || sp[size_t(i)].z != SZ::Frei || sp[size_t(i)].stemmt <= 0)) s.haelt[size_t(i)] = 0;
    }
    if (const int k = wiKoerper(WI_WIRBEL); k >= 0) {  // sein Band schleift hinterher
        const V2 o = ge[size_t(b.teil[size_t(k)])].pos, d = s.band - o;
        const float soll = wiDreht() ? BAND_LANG : 1.2f, l = laenge(d);
        if (l > soll) s.band = o + d * (soll / l);
        imFeld(s.band, .4f);
    }
    kissenTakt();
}
bool Welt::wiAussen(V2 p) const {
    const V2 d = p - feldMitte(), h = feldHalb();
    return (d.x * d.x) / (h.x * h.x) + (d.z * d.z) / (h.z * h.z) > .56f;
}
void Welt::kissenTakt() {
    auto& s = winde;
    const bool ni = niDa(NI_MAUL);
    const int pk = ni ? 0 : wiKoerper(WI_PUSTA);
    if (pk < 0) return;
    const bool offen = ni ? niSaugt() : wiSaugt();
    for (int n = 0; n < (ni ? WI_KISSEN : WINDE); n++) {
        auto& q = s.kissen[size_t(n)];
        q.t++;
        if (q.z == 0 && q.t >= KISSEN_NEU) q.z = 1, q.t = 0, q.o = wiKissenOrt(n), melde(EA::WiKissen, q.o);
        else if (q.z == 1 && q.t >= 50) q.z = 2, q.t = 0;
        else if (q.z == 3) {
            const auto& p = sp[size_t(q.wer)];
            q.o = p.pos;
            if (!p.aktiv || p.z == SZ::Blase) q.z = 2, q.t = 0, q.wer = -1;
        } else if (q.z == 4) {
            const auto& g = ge[size_t(boss.teil[size_t(pk)])];
            const V2 zu = g.pos - q.o;
            if (offen && laenge(zu) < 4.5f && punkt(zu, q.v) > 0) q.v = norm(q.v + norm(zu) * 1.1f) * laenge(q.v);  // sie zieht ja alles zu sich heran
            const float f = float(q.t) / float(q.dauer);
            q.o = q.o + q.v * DT, q.h = 1.5f * (1 - f) + 3.2f * f * (1 - f);
            if (laenge(g.pos - q.o) < 1.f + g.dick && boss.z != BZ::Wanken) {
                const int wer = q.wer;
                const V2 o = q.o, r = norm(q.v);
                q = {};
                if (ni && offen) {
                    melde(EA::NiSchluck, g.pos, float(wer));
                    gutschrift(wer, 8);
                    panzerAb(ZS::Schluck, g.pos, wer);
                    if (!panzerDa()) return;
                } else if (!ni && offen && !wiMuede(pk)) {
                    melde(EA::WiHatschi, g.pos, float(wer));
                    bahnenWeg(gf, boss.teil[size_t(pk)]);
                    gutschrift(wer, 8);
                    if (panzerAb(ZS::Kissen, g.pos, wer) && panzerDa()) bossZustand(BZ::Luecke, 50);
                } else
                    zielPrallt(o, wer, r, true);
            } else if (q.t >= q.dauer)
                q.z = 2, q.t = 0, q.wer = -1, q.h = 0, imFeld(q.o, .6f), melde(EA::WiPuff, q.o);
        }
    }
}
void Welt::wiWirft(int i) {
    auto& q = winde.kissen[size_t(wiTraegt(i))];
    auto& p = sp[size_t(i)];
    const V2 d = p.ziel - p.pos;
    if (laenge(d) > .3f) p.blick = norm(d);
    q.z = 4, q.t = 0, q.dauer = 12 + int(laenge(d) * 2.6f), q.o = p.pos, q.v = d * (1 / (float(q.dauer) * DT)), q.h = 1.5f;
    melde(EA::WiWirft, p.pos, float(i));
}

// ---------- Die Helden ----------
bool Welt::kissenNimmt(int i) {
    for (auto& q : winde.kissen)
        if (q.z == 2 && laenge(q.o - sp[size_t(i)].pos) < 1.35f) {
            q.z = 3, q.wer = i, q.t = 0;
            melde(EA::WiNimmt, q.o, float(i));
            return true;
        }
    return false;
}
// Y halten: den Windsack aufhalten oder das Band festhalten. Y tippen: ein Kissen aufheben. Wahr: Mehr passiert nicht
bool Welt::wiHeld(int i, const Eingabe& e, bool neuY) {
    auto& p = sp[size_t(i)];
    auto& s = winde;
    const bool drueckt = e.hilf || e.sprung;
    auto los = [&] {
        for (auto& q : s.sack)
            if (q.wer == i) q.wer = -1;
        s.haelt[size_t(i)] = 0;
        return false;
    };
    if (p.z != SZ::Frei || !drueckt || !panzerDa() || wiTraegt(i) >= 0) return los();
    if (neuY && blaseBei(i) >= 0) return los();  // einen Freund wecken geht vor
    const int hat = wiHaelt(i);
    if (hat < 0 && neuY && kissenNimmt(i)) return true;
    auto fest = [&](V2 schau) {
        p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1, p.stemmt = 2, p.blick = norm(schau - p.pos + V2{0, .01f});
        return true;
    };
    if (wiDreht() && s.ruhe[size_t(i)] <= 0) {
        const int k = wiKoerper(WI_WIRBEL);
        if (hat == WI_SAECKE || laenge(s.band - p.pos) < BAND_GREIFT) {
            if (hat != WI_SAECKE) melde(EA::WiBand, s.band, float(i)), gutschrift(i, 3);
            if (++s.haelt[size_t(i)] > RUTSCHT_AB && wiAmBand() < wiHalten()) {  // allein rutscht es ihm durch die Hände
                s.haelt[size_t(i)] = 0, s.ruhe[size_t(i)] = TAKT;
                melde(EA::WiRutscht, p.pos, float(i));
                return false;
            }
            const V2 o = ge[size_t(boss.teil[size_t(k)])].pos;
            int platz = 0;
            for (int j = 0; j < i; j++) platz += s.haelt[size_t(j)] > 0;
            const V2 r = norm(s.band - o), dort = s.band + r * (.25f + .8f * float(platz));
            const V2 d = dort - p.pos;
            p.pos = p.pos + d * .3f, imFeld(p.pos, .5f);
            p.schutz = std::max(p.schutz, 3);
            return fest(o);
        }
    }
    int nah = hat >= 0 && hat < WI_SAECKE ? hat : -1;
    if (nah < 0 && wiKoerper(WI_HUSCH) >= 0)
        for (int k = 0; k < WI_SAECKE; k++)
            if (s.sack[size_t(k)].wer < 0 && laenge(s.sack[size_t(k)].ort - p.pos) < SACK_GREIFT) nah = k;
    if (nah < 0) return los();
    if (hat < 0) melde(EA::WiSack, s.sack[size_t(nah)].ort, float(i));
    s.sack[size_t(nah)].wer = i;
    const int h = wiKoerper(WI_HUSCH);
    return fest(ge[size_t(boss.teil[size_t(h)])].pos);
}
int Welt::wiAmBand() const { return int(std::count_if(winde.haelt.begin(), winde.haelt.end(), [](int n) { return n > 0; })); }
bool Welt::wiHieb(int i, int held, V2 richtung) {  // Wer schläft, wird mit jedem Schlag wieder müder
    for (int k = 0; k < winde.zahl; k++) {
        if (boss.teil[size_t(k)] != i || !wiMuede(k)) continue;
        auto& g = ge[size_t(i)];
        if (g.blitz > 0) return true;
        g.blitz = 8, boss.panzer.prall.fill(0);
        auto& m = winde.muede[size_t(k)];
        if (m <= 0) m = wiLang(), melde(EA::WiMuede, g.pos, float(winde.wer[size_t(k)]));  // eben erst eingeschlafen
        m = std::min(wiLang(), m + WACHHAU);
        if (held >= 0) sterneDazu(held, 2);
        melde(EA::WiKnufft, g.pos, float(held), El::Kein, richtung);
        return true;
    }
    return false;
}

// ---------- Angriffe: 0 Husch rennt, 1 Pusta pustet, 2 Wirbel dreht sich, 3 Windhosen ----------
int Welt::wiWahl() {
    auto& b = boss;
    auto& s = winde;
    std::vector<int> wach;
    for (int n = 1; n <= s.zahl; n++)
        if (const int k = (s.letzt + n + s.zahl) % s.zahl; !wiMuede(k)) wach.push_back(k);
    if (wach.empty()) return 3;
    b.krone = wach[0];
    if (s.zahl == WINDE && b.zahl % 4 == 3) return 3;
    s.letzt = b.krone;
    return s.wer[size_t(b.krone)];
}
static Gefahr* seine(std::array<Gefahr, MAX_GEFAHREN>& gf, int nr) {
    for (auto& f : gf)
        if (f.lebt && f.nr == nr) return &f;
    return nullptr;
}
bool Welt::windeAngriff() {
    auto& b = boss;
    auto& s = winde;
    const int schaden = bossWerte().schaden;
    if (b.angriff == 3) {  // Windhosen, eine Salve nach der anderen, in den Wolken ab der zweiten Runde eine mehr
        const int jede = 66, salven = SALVEN + (hart() && b.phase > 0);
        if (b.t == 1) melde(EA::WiHose, feldMitte());
        if (b.t % jede == 2 && b.t / jede < salven)
            for (int i = 0; i < MAX_SPIELER; i++) {
                if (!sp[size_t(i)].aktiv || sp[size_t(i)].z == SZ::Blase) continue;
                V2 q = sp[size_t(i)].pos;
                if (b.t / jede) q = q + V2{zufall.f(-1.2f, 1.2f), zufall.f(-1.2f, 1.2f)};
                imFeld(q, .6f);
                if (auto* f = gefahr(GF::Kreis, q, q, 1.3f, 0, b.ansage, 8, schaden, -1)) f->hose = true;
            }
        return b.t > b.ansage + salven * jede;
    }
    auto& g = ge[size_t(b.vorn())];
    const int nr = b.vorn();
    if (b.angriff == WI_HUSCH) {
        const int rast = b.ansage * 7 / 10;
        if (b.t == 1) {
            b.ansage = std::max(b.ansage, b.schritt ? 48 : 66);
            for (int n = 0; n < MAX_SPIELER && spielerzahl() > 1 && b.ziel >= 0 && wiHaelt(b.ziel) >= 0; n++) bossZiel();  // zu mehreren nie auf den, der den Sack hält
            const V2 r = b.ziel >= 0 ? norm(sp[size_t(b.ziel)].pos - g.pos + V2{0, .01f}) : V2{0, 1};
            b.von = g.pos, b.nach = rand(g.pos, r, .7f);
            const float l = std::max(2.f, laenge(b.nach - b.von));
            s.dauer = std::max(8, int(l / HUSCH_TEMPO * TAKT));
            if (auto* f = gefahr(GF::Bahn, b.von, b.nach, 0, .85f, b.ansage, s.dauer, schaden + 1, nr)) s.bahn = f->nr;
            melde(EA::WiAnlauf, g.pos, float(b.ziel));
        }
        auto* f = seine(gf, s.bahn);
        if (b.t <= rast && b.ziel >= 0 && f) {  // zielt mit, dann rastet die Bahn ein
            const V2 r = norm(sp[size_t(b.ziel)].pos - g.pos + V2{0, .01f});
            b.nach = rand(g.pos, r, .7f);
            f->nach = b.nach, s.dauer = f->dauer = std::max(8, int(laenge(b.nach - b.von) / HUSCH_TEMPO * TAKT));
        }
        g.blick = norm(b.nach - b.von + V2{0, .01f});
        if (b.t < b.ansage) return false;
        if (b.t == b.ansage) melde(EA::WiSaust, g.pos, 0, El::Kein, b.nach);
        g.pos = b.von + (b.nach - b.von) * std::min(1.f, float(b.t - b.ansage) / float(s.dauer));
        for (auto& q : s.sack) {
            const V2 e = norm(b.nach - b.von), d = q.ort - b.von;
            const float laengs = punkt(d, e);
            if (q.auf < .6f || q.wer < 0 || laengs < .4f || laengs > laenge(b.nach - b.von) + .5f || std::fabs(d.x * e.z - d.z * e.x) > SACK_FAENGT) continue;
            sp[size_t(q.wer)].schutz = std::max(sp[size_t(q.wer)].schutz, 4);  // der Sack fängt ihn vor ihm ab
            if (laenge(g.pos - q.ort) > .9f && punkt(q.ort - g.pos, e) > 0) continue;
            const int wer = q.wer;
            g.pos = q.ort, q.wer = -1;
            bahnenWeg(gf, nr);
            melde(EA::WiFaengt, q.ort, float(wer), El::Kein, e);
            gutschrift(wer, 8);
            if (b.ziel >= 0 && b.ziel != wer) gutschrift(b.ziel, 4);
            if (panzerAb(ZS::Windsack, q.ort, wer) && b.z == BZ::Angriff) bossZustand(BZ::Luecke, 40);
            return false;
        }
        if (b.t < b.ansage + s.dauer + 14) return false;
        if (b.phase > 1 && !b.schritt) {  // zum Schluss rennt er gleich noch einmal
            b.schritt = 1, b.t = 0, b.ansage = b.ansage * 3 / 4, bossZiel();
            return false;
        }
        return true;
    }
    if (b.angriff == WI_PUSTA) {
        if (b.t == 1) {
            b.ansage = std::max(b.ansage * 3 / 2, 105);  // so lange steht ihr Mund offen
            if (auto* f = gefahr(GF::Faecher, g.pos, g.blick, PUSTA_WEIT, kosinus(.56f), b.ansage, 34, schaden + 1, nr)) s.bahn = f->nr;
            melde(EA::WiSaugt, g.pos, float(b.ansage));
        }
        auto* f = seine(gf, s.bahn);
        if (b.t <= b.ansage * 6 / 10 && b.ziel >= 0) g.blick = norm(g.blick + norm(sp[size_t(b.ziel)].pos - g.pos) * .11f);
        if (f) f->nach = g.blick, f->pos = g.pos;
        if (b.t < b.ansage)
            for (auto& p : sp) {
                const V2 d = g.pos - p.pos;
                if (!p.aktiv || p.z != SZ::Frei || laenge(d) > PUSTA_WEIT + 1 || laenge(d) < 2.2f + g.dick) continue;
                p.pos = p.pos + norm(d) * (1.35f * DT);
            }
        if (b.t == b.ansage) melde(EA::WiPustet, g.pos, 0, El::Kein, g.blick);
        return b.t > b.ansage + 50;
    }
    // Wirbel: eine Bahn nach der anderen.
    auto bahn = [&](V2 von, int ansage) {
        const int z = bossZiel();
        V2 r = z >= 0 ? norm(sp[size_t(z)].pos - von + V2{.01f, 0}) : V2{0, 1};
        V2 bis = rand(von, r, .6f + g.dick);
        if (laenge(bis - von) < 4) bis = rand(von, norm(feldMitte() - von + V2{.01f, 0}), .6f + g.dick);
        s.dauer = std::max(12, int(laenge(bis - von) / (WIRBEL_TEMPO * (1 + .12f * float(b.phase))) * TAKT));
        if (auto* f = gefahr(GF::Bahn, von, bis, 0, .75f + g.dick * .6f, ansage, s.dauer, schaden, nr)) f->lang = 1.1f;
        b.von = von, b.nach = bis, s.ab = b.t + ansage;
    };
    if (b.t == 1) melde(EA::WiDreht, g.pos), s.zug = 0, bahn(g.pos, b.ansage), s.gehalten = false;
    if (b.t <= b.ansage) return false;
    const int halten = wiAmBand();
    if (halten) {  // jemand hängt am Band: Er kommt kaum noch vom Fleck
        if (!s.gehalten) s.gehalten = true, bahnenWeg(gf, nr);
        const V2 weg = norm(g.pos - s.band);
        g.pos = g.pos + V2{weg.x + .5f * weg.z, weg.z - .5f * weg.x} * ((halten >= wiHalten() ? .5f : 1.5f) * DT);
        imFeld(g.pos, .6f + g.dick);
        s.zug += halten >= wiHalten() ? 1 : 0;
        if (s.zug < BAND_NOETIG) return false;
        int wer = 0;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (s.haelt[size_t(i)] > 0) wer = i, gutschrift(i, 6);
        s.haelt = {}, s.gehalten = false;
        melde(EA::WiAuf, g.pos, float(wer));
        if (panzerAb(ZS::Band, g.pos, wer) && b.z == BZ::Angriff) bossZustand(BZ::Luecke, 40);
        return false;
    }
    if (s.gehalten) s.gehalten = false, bahn(g.pos, std::max(24, ansagezeit(w.br.klein) * 2 / 3));  // losgelassen
    s.zug = std::max(0, s.zug - (b.t % 3 == 0));
    if (b.t <= s.ab) return false;
    g.pos = b.von + (b.nach - b.von) * std::min(1.f, float(b.t - s.ab) / float(s.dauer));
    if (b.t < s.ab + s.dauer) return false;
    if (b.t > b.ansage + WIRBELT) return true;
    melde(EA::WiPrallt, g.pos);
    bahn(g.pos, std::max(20, ansagezeit(w.br.klein) * 2 / 3));
    return false;
}

// ---------- Was gerade zu sehen und anzuvisieren ist ----------
std::vector<ZielOrt> Welt::wiOrte() const {
    std::vector<ZielOrt> o;
    if (!panzerDa()) return o;
    const auto& s = winde;
    const int an = wiAn(), pk = wiKoerper(WI_PUSTA);
    bool traegt = false;
    for (int i = 0; i < MAX_SPIELER; i++) traegt |= wiTraegt(i) >= 0;
    if (an == WI_HUSCH) {
        for (auto& q : s.sack) o.push_back({q.ort, 2.7f, 1.1f, q.wer < 0});
    } else if (an == WI_WIRBEL) {
        if (wiAmBand() < wiHalten()) o.push_back({s.band, 1.4f, .9f, true});
    } else if (pk >= 0 && !wiMuede(pk)) {
        if (an == WI_PUSTA && traegt) o.push_back({ge[size_t(boss.teil[size_t(pk)])].pos, 3.4f, 1.5f, wiSaugt()});
        else if (!traegt)
            for (auto& q : s.kissen)
                if (q.z == 2) o.push_back({q.o, 1.3f, .8f, true});
    }
    if (o.empty())
        for (int k = 0; k < s.zahl; k++)
            if (wiMuede(k)) o.push_back({ge[size_t(boss.teil[size_t(k)])].pos, 2.4f, 1.3f, true});  // wach halten geht immer
    if (o.empty() && an < 0 && wiKoerper(WI_HUSCH) >= 0)
        for (auto& q : s.sack) o.push_back({q.ort, 2.7f, 1.1f, q.wer < 0});  // schon einmal hingehen
    return o;
}
void Welt::wiPunkte(std::vector<V2>& v) const {  // L nimmt zuerst den offenen Mund, dann die Müden
    if (!panzerDa()) return;
    if (const int k = wiKoerper(WI_PUSTA); k >= 0 && !wiMuede(k)) {
        bool traegt = wiSaugt();
        for (int i = 0; i < MAX_SPIELER; i++) traegt |= wiTraegt(i) >= 0;
        if (traegt) v.push_back(ge[size_t(boss.teil[size_t(k)])].pos);
    }
    for (int k = 0; k < winde.zahl; k++)
        if (wiMuede(k)) v.push_back(ge[size_t(boss.teil[size_t(k)])].pos);
}

// ---------- Computerfreunde ----------
bool Welt::wiComputer(int i, float koennen, Eingabe& e) const {
    if (boss.art != BA::DreiWinde || !panzerDa()) return false;
    const auto& p = sp[size_t(i)];
    if (p.z != SZ::Frei) return false;
    const auto& s = winde;
    const float zf = float((uint32_t(takt / 70) * 7919u + uint32_t(i) * 104729u) % 100) / 100;
    const int an = wiAn(), hat = wiHaelt(i), kissen = wiTraegt(i);
    if (hat < 0 && kissen < 0 && (zf > .4f + .65f * koennen || einerInBlase())) return false;
    auto frei = [&](int j) { return sp[size_t(j)].aktiv && sp[size_t(j)].computer && sp[size_t(j)].z == SZ::Frei; };
    auto der = [&](V2 o, int nicht, auto darf) {  // wer von den Computerfreunden ist am nächsten dran
        int wer = -1;
        for (int j = 0; j < MAX_SPIELER; j++)
            if (frei(j) && j != nicht && darf(j) && (wer < 0 || laenge(sp[size_t(j)].pos - o) < laenge(sp[size_t(wer)].pos - o))) wer = j;
        return wer;
    };
    auto geh = [&](V2 o) {
        e = Eingabe{};
        if (const V2 d = o - p.pos; laenge(d) > .25f) e.weg = norm(d) * std::min(1.f, laenge(d) + .2f);
        return true;
    };
    if (kissen >= 0) {
        const int k = wiKoerper(WI_PUSTA);
        if (k < 0 || wiMuede(k)) return false;
        const V2 o = ge[size_t(boss.teil[size_t(k)])].pos;
        if (an != WI_PUSTA) {  // in der Nähe warten, bis sie den Mund aufmacht
            if (p.zielt > 0) return e = Eingabe{}, e.angriff = e.renn = true, true;  // Zielen abbrechen
            const V2 d = p.pos - o;
            return geh(laenge(d) > 7 || laenge(d) < 3.5f ? o + norm(d + V2{0, .01f}) * 5.5f : p.pos);
        }
        if (laenge(o - p.pos) > 7.5f) return geh(o);
        if (boss.t < 10 && p.zielt <= 0) return true;
        return ringComputer(i, .55f + .45f * koennen, o, e);
    }
    const int ziel = boss.ziel;
    if (an == WI_HUSCH && !zielLaesst(i)) {
        const V2 h = ge[size_t(boss.vorn())].pos;
        int sack = -1, halter = -1;
        float best = 1e9f;
        for (int k = 0; k < WI_SAECKE; k++) {
            if (s.sack[size_t(k)].wer >= 0) {
                sack = k, halter = s.sack[size_t(k)].wer;
                break;
            }
            const V2 o = s.sack[size_t(k)].ort;
            const int j = der(o, spielerzahl() > 1 ? ziel : -1, [](int) { return true; });
            if (j < 0) continue;
            const float l = laenge(sp[size_t(j)].pos - o) + (ziel >= 0 ? .5f * laenge(sp[size_t(ziel)].pos - o) : 0.f);
            if (l < best) best = l, sack = k, halter = j;
        }
        if (sack < 0) return false;
        const V2 o = s.sack[size_t(sack)].ort;
        if (halter == i) {
            if (laenge(o - p.pos) > SACK_GREIFT * .75f) return geh(o);
            return e = Eingabe{}, e.hilf = true, true;
        }
        if (i == ziel && boss.t <= boss.ansage * 7 / 10) {  // hinter den Sack laufen, damit die Bahn hindurchführt
            V2 dort = o + norm(o - h) * 2.4f;
            imFeld(dort, .6f);
            return geh(dort);
        }
        return false;
    }
    if (an == WI_WIRBEL && boss.t > boss.ansage - 30 && !zielLaesst(i)) {
        if (hat == WI_SAECKE) return e = Eingabe{}, e.hilf = true, true;
        if (s.ruhe[size_t(i)] > 0 || wiAmBand() >= wiHalten()) return false;
        int vor = 0;  // die zwei Nächsten laufen hin
        for (int j = 0; j < MAX_SPIELER; j++) vor += j != i && frei(j) && s.ruhe[size_t(j)] <= 0 && laenge(sp[size_t(j)].pos - s.band) + (j < i ? 0.f : .01f) < laenge(p.pos - s.band);
        if (vor >= wiHalten()) return false;
        if (laenge(s.band - p.pos) < BAND_GREIFT * .85f) return e = Eingabe{}, e.hilf = true, true;
        const auto& g = ge[size_t(boss.vorn())];
        const V2 dort = wiAmBand() ? s.band : s.band + norm(boss.nach - g.pos + V2{.01f, 0}) * std::min(2.5f, laenge(s.band - p.pos) * .5f);
        geh(dort), e.eilig = true;
        return true;
    }
    // Ein Kissen auf Vorrat, solange Pusta wach ist
    if (const int k = wiKoerper(WI_PUSTA); k >= 0 && !wiMuede(k) && !zielLaesst(i)) {
        int voll = 0;  // zu viert dürfen es zwei sein
        for (int j = 0; j < MAX_SPIELER; j++) voll += wiTraegt(j) >= 0;
        if (voll >= std::max(1, spielerzahl() - 2)) return false;
        int bei = -1, wer = -1;
        float nah = 1e9f;
        for (int n = 0; n < WI_KISSEN; n++) {
            if (s.kissen[size_t(n)].z != 2) continue;
            const int j = der(s.kissen[size_t(n)].o, -1, [&](int q) { return wiHaelt(q) < 0; });
            if (j < 0) continue;
            if (const float l = laenge(sp[size_t(j)].pos - s.kissen[size_t(n)].o); l < nah) nah = l, bei = n, wer = j;
        }
        if (wer != i) return false;
        if (nah > 1.1f) return geh(s.kissen[size_t(bei)].o);
        return e = Eingabe{}, e.hilf = takt % 8 < 4, true;
    }
    return false;
}
}  // namespace sim
