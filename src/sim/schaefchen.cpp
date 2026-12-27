// 9-4 „Pst!". Bauplan in docs/LEVEL-9-4.md
// Traumschäfchen: Im See ein Blatt aus moor.cpp, das zwischen zwei Ufern hin und her schwimmt. Im Kampf hüpft eine Herde quer durch, und wen sie anhüpft, der schläft ein
// Kristalligel: Von außen piekst er nur. Er rollt sich zusammen und schießt alle Stacheln rundum ab, danach ist er nackt und schämt sich
// Decke (Aufgabe für zwei): Zwei halten mit Y je einen Zipfel und ziehen sie gemeinsam hoch. Läuft einer voraus, spannt sie sich
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
constexpr float SCHAF_TEMPO = 3.2f, HERDE_TEMPO = 6.2f, HERDE_R = .95f;
constexpr int SCHAF_WARTET = 100, HERDE_RUHE[STUFEN] = {330, 360, 390, 420}, HERDE_WARNT = 90, SCHLAEFT = 230;
constexpr int IG_RUHE[STUFEN] = {140, 110, 88, 70}, IG_NACKT[STUFEN] = {270, 220, 185, 155}, IG_FLIEGT = 34;
constexpr float IG_NAH = 2.4f, IG_WEIT = 4.6f;
constexpr float DK_TEMPO = 2.5f, DK_RUTSCHT = .8f, DK_HALT = 1.6f;
constexpr int DK_GEDULD = 60 * TAKT;
}  // namespace
// ---------- Schäfchen im See ----------
V2 Welt::schafEnde(int k, V2 bei) const {  // das Ende seiner Strecke, das diesem Ort näher ist
    const auto& q = plan.blatt[size_t(k)];
    return laenge(q.a - bei) <= laenge(q.b - bei) ? q.a : q.b;
}
bool Welt::schafWartet(int k) const {  // steht am Ufer und bleibt noch einen Augenblick
    const auto& q = plan.blatt[size_t(k)];
    const int hin = int(laenge(q.b - q.a) / SCHAF_TEMPO * TAKT), t = (schafUhr + int(q.vor * float(2 * (hin + SCHAF_WARTET)))) % (hin + SCHAF_WARTET);
    return t < SCHAF_WARTET - 24;
}
void Welt::schafTakt() {
    if (!plan.schafe || gewonnen || wahlZeit || kampf >= 0) return;
    schafUhr++;
    for (size_t k = 0; k < plan.blatt.size(); k++) {
        auto& q = plan.blatt[k];
        if (!q.schaf) continue;
        const int hin = int(laenge(q.b - q.a) / SCHAF_TEMPO * TAKT), rund = 2 * (hin + SCHAF_WARTET), t = (schafUhr + int(q.vor * float(rund))) % rund, halb = t % (rund / 2);
        const float s = std::clamp(float(halb - SCHAF_WARTET) / float(hin), 0.f, 1.f), u = s * s * (3 - 2 * s);
        const V2 alt = q.pos, neu = t < rund / 2 ? q.a + (q.b - q.a) * u : q.b + (q.a - q.b) * u;
        q.pos = neu;
        if (halb == SCHAF_WARTET) melde(EA::SchafLos, neu, float(k));
        for (int i = 0; i < MAX_SPIELER; i++) {  // wer darauf steht, reist mit, auch wenn er dabei hüpft
            auto& p = sp[size_t(i)];
            auto& mit = schafMit[size_t(i)];
            if (!p.aktiv || nass[size_t(i)] || hopser.fliegt[size_t(i)]) {
                mit = -1;
                continue;
            }
            const bool luft = p.z == SZ::Luft || p.y > .1f;
            if (!luft) {
                if (laenge(p.pos - alt) < q.r + .15f && imTeich(p.pos)) mit = int(k);
                else if (mit == int(k)) mit = -1;
            }
            if (mit != int(k)) continue;
            const V2 dort = p.pos + (neu - alt);
            if (luft && !imTeich(dort)) continue;
            p.pos = dort;
        }
    }
}
// ---------- Schäfchenherde im Kampf ----------
bool Welt::herdeHuepft(int k) const { return herde[size_t(k)].s >= 0; }
bool Welt::herdeKommt(int k) const { return herdeHuepft(k) || herde[size_t(k)].t > HERDE_RUHE[int(stufe)] - HERDE_WARNT; }
V2 Welt::herdeOrt(int k, int nr) const {  // nr: das wievielte Schäfchen
    const auto& q = plan.herde[size_t(k)];
    return q.a + norm(q.b - q.a) * (herde[size_t(k)].s - float(nr) * HERDE_LUECKE);
}
void Welt::herdeTakt() {
    for (auto& g : ge)
        if (g.traum > 0) g.traum = g.lebt && g.z == GZ::Betaeubt ? g.traum - 1 : 0;
    for (size_t k = 0; k < herde.size(); k++) {
        auto& h = herde[k];
        const auto& q = plan.herde[k];
        const float lang = laenge(q.b - q.a);
        const bool hier = kampf >= 0 && wellenPause <= 0 && !gewonnen && spiel.art == SA::Keins && boss.art == BA::Keiner && platz().drin((q.a + q.b) * .5f, -1);
        if (h.s < 0) {
            if (!hier) {
                h.t = HERDE_RUHE[int(stufe)] / 2;
                continue;
            }
            if (++h.t == HERDE_RUHE[int(stufe)] - HERDE_WARNT) melde(EA::HerdeKlingelt, q.a, float(k), El::Kein, q.b);
            if (h.t < HERDE_RUHE[int(stufe)]) continue;
            h.s = 0, h.t = 0;
            melde(EA::HerdeLos, q.a, float(k));
        }
        h.s += HERDE_TEMPO * DT;
        if (h.s > lang + float(HERDE_N) * HERDE_LUECKE) {
            h.s = -1, h.t = 0;
            continue;
        }
        for (int nr = 0; nr < HERDE_N; nr++) {
            if (const float s = h.s - float(nr) * HERDE_LUECKE; s < 0 || s > lang) continue;
            const V2 o = herdeOrt(int(k), nr);
            for (int e = 0; e < MAX_GEGNER; e++) {
                auto& g = ge[size_t(e)];
                if (!g.lebt || steht(g.art) || int(g.art) >= ARTEN || g.z == GZ::Entsteht || dahin(g) || g.traum > 0 || wehrlos(g) || laenge(g.pos - o) > HERDE_R + g.dick) continue;
                einschlaefern(e, SCHLAEFT);
            }
        }
    }
}
void Welt::einschlaefern(int e, int dauer) {
    auto& g = ge[size_t(e)];
    if (g.art == Art::Igel && g.zahl == 1) g.zahl = 0;  // mitten im Zittern schläft er weg, sonst haut ihn keiner aus der Kugel
    betaeube(e, dauer);
    if (g.z != GZ::Betaeubt) return;
    for (auto& f : gf)
        if (f.lebt && f.von == e) f.lebt = false;
    g.traum = dauer;
    if (g.art == Art::Igel) g.zahl = 0;
    melde(EA::TraumSchlaeft, g.pos, float(e));
}
void Welt::traumTreffer(int i, float& f) {  // der erste Schlag zählt doppelt und weckt ihn
    auto& g = ge[size_t(i)];
    if (g.traum <= 0) return;
    f *= 2, g.traum = 0;
    if (g.z == GZ::Betaeubt) g.t = std::max(g.t, g.dauer - 26);
    melde(EA::TraumWach, g.pos, float(i));
}
// ---------- Kristalligel. zahl: 0 stachlig, 1 zittert, 3 nackt ----------
bool igelStachlig(const Gegner& g) { return g.lebt && g.art == Art::Igel && g.zahl != 3 && g.traum <= 0; }
void Welt::igelRollt(int i) {
    auto& g = ge[size_t(i)];
    g.zahl = 1, g.frist = 0, g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(44, ansagezeit(w.gegner[size_t(g.art)].ansage));
    if (auto* f = gefahr(GF::Ring, g.pos, g.pos, IG_WEIT, .7f, g.dauer + 1, IG_FLIEGT, w.gegner[size_t(g.art)].schaden, i)) f->stachel = true;
    melde(EA::IgelRollt, g.pos, float(i));
}
void Welt::igel(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    if (g.zahl == 3) melde(EA::IgelWieder, g.pos, float(i));
    g.zahl = 0;
    const V2 dort = sp[size_t(ziel)].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = norm(g.blick + d * .12f);
    if (++g.frist > IG_RUHE[int(stufe)] + i * 29 % 40 && weit < IG_WEIT - .8f && darfAngreifen()) return igelRollt(i);
    if (weit > IG_NAH) g.pos = g.pos + g.blick * (lauftempo(g) * DT);
}
void Welt::igelSagtAn(int i) {
    auto& g = ge[size_t(i)];
    if (g.t < g.dauer) return;
    for (auto& f : gf)
        if (f.lebt && f.von == i) f.von = -1;  // sie fliegen, auch wenn ihm jetzt etwas zustößt
    igelNackt(i);
    melde(EA::IgelSchiesst, g.pos, float(i));
}
void Welt::igelNackt(int i) {
    auto& g = ge[size_t(i)];
    g.zahl = 3, g.frist = 0, g.z = GZ::Pause, g.t = 0, g.dauer = IG_NACKT[int(stufe)];
}
bool Welt::igelTreffer(int i, int held, Ha art) {  // wahr: piekst nur, und er schießt gleich
    auto& g = ge[size_t(i)];
    if (!igelStachlig(g) || g.z == GZ::Betaeubt || g.eis > 0 || art == Ha::Neben) return false;
    if (art == Ha::Knall) {  // da fliegen alle Stacheln davon
        for (auto& f : gf)
            if (f.lebt && f.von == i) f.lebt = false;
        igelNackt(i), melde(EA::IgelKahl, g.pos, float(i));
        return false;
    }
    if (g.blitz <= 0) g.blitz = 6, melde(EA::IgelPieks, g.pos, float(held));
    if (g.z == GZ::Laeuft || g.z == GZ::Pause) igelRollt(i);
    return true;
}
void Welt::stachelTakt() {  // seine Stacheln treffen auch seine Freunde
    for (auto& f : gf) {
        if (!f.lebt || !f.stachel || !f.wirkt()) continue;
        for (int e = 0; e < MAX_GEGNER; e++) {
            auto& g = ge[size_t(e)];
            if (!g.lebt || steht(g.art) || int(g.art) >= ARTEN || g.art == Art::Igel || g.z == GZ::Entsteht || dahin(g) || (f.gepiekst >> e & 1) || std::fabs(laenge(g.pos - f.pos) - f.ring()) > .5f) continue;
            f.gepiekst |= uint64_t(1) << e;
            schadeGegner(e, 5, g.pos - f.pos, 5, -1, Ha::Knall);
        }
    }
}
// ---------- Decke: Aufgabe für zwei (Art 8) ----------
V2 Welt::dkZipfel(int k, int g) const { return plan.zwei[size_t(k)].griff[g] + V2{decke.s[size_t(g)], 0}; }
bool Welt::deckeHeld(int i, const Eingabe& e) {
    auto& p = sp[size_t(i)];
    if (zwei.empty() || kampf >= 0 || p.z != SZ::Frei || !(e.sprung || e.hilf) || p.last >= 0 || p.y > .3f || blaseBei(i) >= 0) return false;
    for (size_t k = 0; k < zwei.size(); k++) {
        if (plan.zwei[k].art != 8 || zwei[k].offen) continue;
        for (int g = 0; g < 2; g++) {
            const int hat = decke.wer[size_t(g)];
            if ((hat >= 0 && hat != i) || decke.wer[size_t(1 - g)] == i || laenge(dkZipfel(int(k), g) - p.pos) > DK_HALT) continue;
            if (hat < 0) decke.wer[size_t(g)] = i, melde(EA::DeckeFasst, dkZipfel(int(k), g), float(i), El::Kein, {float(g), 0});
            decke.zieht[size_t(g)] = std::clamp(e.weg.x, -.5f, 1.f);
            p.rennt = false, p.laeuft = std::fabs(e.weg.x) > .2f, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1, p.blick = {1, 0}, p.stemmt = 2;
            return true;
        }
    }
    return false;
}
void Welt::deckeTakt(int k) {
    auto& z = zwei[size_t(k)];
    auto& d = decke;
    const auto& q = plan.zwei[size_t(k)];
    if (d.sagt) d.sagt--;
    for (int g = 0; g < 2; g++) {
        const int i = d.wer[size_t(g)];
        if (i >= 0 && (!da(sp[size_t(i)]) || sp[size_t(i)].stemmt <= 0)) d.wer[size_t(g)] = -1, melde(EA::DeckeLos, dkZipfel(k, g), float(i), El::Kein, {float(g), 0});
    }
    const int haelt = (d.wer[0] >= 0) + (d.wer[1] >= 0);
    if (haelt == 1) z.geduld++;
    if (!z.wurm && haelt == 1 && z.geduld > DK_GEDULD) z.wurm = true, melde(EA::ZweiWurm, dkZipfel(k, d.wer[0] >= 0 ? 1 : 0));
    const std::array<float, 2> alt = d.s;
    for (size_t g = 0; g < 2; g++) {
        const size_t o = 1 - g;
        const int i = d.wer[g];
        if (i < 0 && z.wurm && d.wer[o] >= 0) d.s[g] += std::clamp(alt[o] - alt[g], -DK_TEMPO * DT, DK_TEMPO * DT);  // das Glühwürmchen zieht mit
        else if (i < 0) d.s[g] = std::max(0.f, d.s[g] - DK_RUTSCHT * DT);
        else {
            float neu = std::clamp(d.s[g] + d.zieht[g] * DK_TEMPO * DT, 0.f, DK_LANG);
            if (neu > alt[g] && neu > alt[o] + DK_SPANNT) {  // straff: erst muss der andere nach
                neu = std::max(alt[g] - DK_RUTSCHT * DT, std::min(neu, alt[o] + DK_SPANNT));
                if (!d.sagt) d.sagt = 100, melde(EA::DeckeSpannt, dkZipfel(k, int(g)), float(i), El::Kein, {float(g), 0});
            }
            d.s[g] = neu;
            auto& p = sp[size_t(i)];
            const V2 hin = dkZipfel(k, int(g)) + V2{.35f, g ? .35f : -.35f};
            p.pos = p.pos + (hin - p.pos) * .25f;
        }
    }
    if (d.s[0] < DK_LANG - .05f || d.s[1] < DK_LANG - .05f) return;
    z.offen = true, z.t = 0, z.auf = 1, teamPunkte += 2;
    for (int& i : d.wer)
        if (i >= 0) gutschrift(i, 8), i = -1;
    melde(EA::ZweiOffen, q.ort, float(k), El::Kein, {8, 0});
}
// Der Mensch nimmt einen Zipfel, der Computerfreund den anderen, und er geht so schnell wie der Mensch
bool Welt::deckeComputer(int i, int k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    std::array<int, 2> wem{-1, -1};
    e = Eingabe{};
    for (size_t g = 0; g < 2; g++)  // ein Mensch, der hält, behält seinen
        if (const int s = decke.wer[g]; s >= 0 && !sp[size_t(s)].computer) wem[g] = s;
    for (int runde = 0; runde < 2; runde++)
        for (int s = 0; s < MAX_SPIELER; s++) {
            const auto& o = sp[size_t(s)];
            if (!da(o) || !dabei(s) || o.computer != (runde == 1) || wem[0] == s || wem[1] == s) continue;
            const float a = laenge(o.pos - dkZipfel(k, 0)), b = laenge(o.pos - dkZipfel(k, 1));
            if (!runde && (std::min(a, b) > 2.6f || takt - o.regt > 5 * TAKT)) continue;  // wer nur danebensteht, belegt keinen
            int g = decke.wer[0] == s ? 0 : decke.wer[1] == s ? 1 : a <= b ? 0 : 1;
            if (wem[size_t(g)] >= 0) g = 1 - g;
            if (wem[size_t(g)] < 0) wem[size_t(g)] = s;
        }
    for (int g = 0; g < 2; g++) {
        if (wem[size_t(g)] != i) continue;
        const V2 d = dkZipfel(k, g) - p.pos;
        if (laenge(d) > DK_HALT - .5f) return e.weg = norm(d), true;
        e.hilf = true;
        const int o = wem[size_t(1 - g)];
        const float vor = decke.s[size_t(g)] - decke.s[size_t(1 - g)];
        if (o >= 0 && !sp[size_t(o)].computer) e.weg = {std::clamp(-vor * 2 + (decke.wer[size_t(1 - g)] >= 0 ? std::max(0.f, decke.zieht[size_t(1 - g)]) : -.0f), 0.f, 1.f), 0};
        else e.weg = {decke.wer[size_t(1 - g)] >= 0 || zwei[size_t(k)].wurm ? (vor > 1 ? .3f : 1.f) : 0.f, 0};
        return true;
    }
    const V2 d = (dkZipfel(k, 0) + dkZipfel(k, 1)) * .5f + V2{-4.5f, float(i) - 1.5f} - p.pos;  // die anderen gehen hinterher
    if (laenge(d) > 1.2f) e.weg = norm(d);
    return true;
}
}  // namespace sim
