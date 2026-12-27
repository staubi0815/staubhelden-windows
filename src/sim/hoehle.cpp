// Welt 9 „Die Funkelhöhle". Bauplan in docs/LEVEL-9-1.md
// Klingkristalle: Jeder Treffer lässt sie klingen. Danach leuchtet ihre Farbe eine Weile, und solange trägt die Lichtbrücke. Unter ihr liegt der See aus moor.cpp,
// eine Brücke ist nichts anderes als eine Reihe Blätter, die nur bei Licht da sind.
// Fledermausschwarm: Jeder Hieb geht hindurch. Hört er einen Kristall, fallen alle hin, dann zählt jeder Treffer
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
constexpr int KLANG_LANG[STUFEN] = {540, 430, 370, 310}, NACHKLANG = 22, FLACKERT = 120;
constexpr float KLANG_NAH = 15, KLANG_WEG = 19;
constexpr int SCHWARM_RUHE[STUFEN] = {150, 115, 90, 70}, KLAMMERT[STUFEN] = {125, 160, 190, 215}, ZAUST[STUFEN] = {130, 110, 90, 70}, LIEGT[STUFEN] = {270, 225, 195, 165};
}  // namespace
// ---------- Klingkristalle ----------
// Die Brücke k reicht vom ersten bis zum letzten ihrer Steine, so wie sie im Level stehen
void LevelPlan::brueckenNetz() {
    bruecken = 0;
    for (auto& b : blatt) bruecken = std::max(bruecken, b.licht + 1);
    steg9.assign(size_t(bruecken), {});
    const size_t n = blatt.size();
    for (int k = 0; k < bruecken; k++) {
        auto& s = steg9[size_t(k)];
        for (size_t q = 0; q < n; q++) {
            if (blatt[q].licht != k) continue;
            if (s.von < 0) s.von = int(q);
            else s.lang += laenge(blatt[q].pos - blatt[size_t(s.bis)].pos);
            s.bis = int(q);
        }
        if (s.von < 0) continue;
        for (int u = 0; u < ufer; u++) {
            if (netz[size_t(s.von)][n + size_t(u)] == 1) s.hier = u;
            if (netz[size_t(s.bis)][n + size_t(u)] == 1) s.dort = u;
        }
    }
}
int Welt::klangLang(int k) const {  // plumpst dauernd jemand hinein, bleibt das Licht länger
    return KLANG_LANG[int(stufe)] + 60 * std::min(5, k >= 0 && size_t(k) < brueckeNass.size() ? brueckeNass[size_t(k)] : 0);
}
int Welt::brueckeRest(int k) const { return k >= 0 && size_t(k) < brueckeT.size() ? brueckeT[size_t(k)] : 0; }
void Welt::klangTakt() {
    if (plan.klang.empty()) return;
    for (size_t k = 0; k < klang.size(); k++) {
        auto& q = klang[k];
        const V2 o = plan.klang[k].pos;
        if (q.ton) q.ton--;
        if (q.wer >= 0 && (!ge[size_t(q.wer)].lebt || ge[size_t(q.wer)].art != Art::Haufen || laenge(ge[size_t(q.wer)].pos - o) > .5f)) q.wer = -1;
        if (takt % 6) continue;
        float nah = 1e9f;
        for (auto& p : sp)
            if (p.aktiv) nah = std::min(nah, laenge(p.pos - o));
        if (q.wer < 0 && nah < KLANG_NAH) {
            if (q.wer = erzeuge(Art::Haufen, o); q.wer >= 0) ge[size_t(q.wer)].pos = o, ge[size_t(q.wer)].dick = .1f, ge[size_t(q.wer)].z = GZ::Laeuft;
        } else if (q.wer >= 0 && nah > KLANG_WEG)
            ge[size_t(q.wer)].lebt = false, q.wer = -1;
    }
    for (size_t k = 0; k < brueckeT.size(); k++) {
        auto& t = brueckeT[k];
        if (t > 0 && --t == FLACKERT) melde(EA::KlangFlackert, plan.blatt[size_t(plan.steg9[k].von)].pos, float(k));
        else if (!t && blatt[size_t(plan.steg9[k].von)].weg <= 0) melde(EA::KlangAus, plan.blatt[size_t(plan.steg9[k].von)].pos, float(k));
    }
    for (size_t k = 0; k < blatt.size(); k++)
        if (const int l = plan.blatt[k].licht; l >= 0) blatt[k].weg = brueckeT[size_t(l)] > 0 ? 0 : 9999, blatt[k].last = 0;
    for (int i = 0; i < MAX_GEGNER; i++)
        if (auto& g = ge[size_t(i)]; g.lebt && g.art == Art::Schwarm && g.starr > 0 && !--g.starr) {
            g.frist = -40, g.zahl = 0;
            if (g.z != GZ::Entsteht) g.z = GZ::Laeuft, g.t = 0;
            melde(EA::SchwarmHoch, g.pos, float(i));
        }
}
bool Welt::klangTreffer(int i, int held) {  // ein Hieb auf den Haufen i. Wahr: Es war ein Kristall
    for (size_t k = 0; k < klang.size(); k++) {
        if (klang[k].wer != i) continue;
        if (!klang[k].ton) klingt(int(k), held);
        return true;
    }
    return false;
}
void Welt::klingt(int k, int held) {
    auto& q = klang[size_t(k)];
    const auto& p = plan.klang[size_t(k)];
    q.ton = NACHKLANG;
    if (p.bruecke >= 0) brueckeT[size_t(p.bruecke)] = klangLang(p.bruecke);
    int faellt = 0;
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = ge[size_t(i)];
        if (!g.lebt || g.art != Art::Schwarm || g.starr > 0 || g.z == GZ::Entsteht || laenge(g.pos - p.pos) > KLANG_WEIT) continue;
        g.starr = LIEGT[int(stufe)], g.zahl = 0, g.frist = 0, g.jagt = -1, g.z = GZ::Laeuft, g.t = 0;
        imFeld(g.pos, .6f);
        faellt++;
        melde(EA::SchwarmFaellt, g.pos, float(i));
    }
    if (faellt && held >= 0) gutschrift(held, 3 * faellt);
    melde(EA::Klingt, p.pos, float(k), El::Kein, {float(held), float(faellt)});
}
// ---------- Fledermausschwarm. zahl 1: umkreist den Helden jagt. frist: seit wann. starr: so lange liegt er noch ----------
void Welt::schwarm(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    const int st = int(stufe);
    if (g.starr > 0) return;
    if (plan.klang.empty()) return void(g.starr = 9999);  // hier gibt es keinen Kristall: Dann sitzen sie gleich am Boden
    g.frist++;
    if (g.zahl == 1) {
        auto& p = sp[size_t(std::clamp(g.jagt, 0, MAX_SPIELER - 1))];
        if (g.jagt < 0 || !da(p) || p.graebt || g.frist > KLAMMERT[st]) {
            g.von = norm(g.pos - feldMitte()) * -1.f;
            g.zahl = 0, g.frist = 0, g.jagt = -1;
            return void(melde(EA::SchwarmLos, g.pos, float(i)));
        }
        g.pos = g.pos + (p.pos - g.pos) * .2f;
        if (g.frist % ZAUST[st] == ZAUST[st] / 2) {
            schadeSpieler(g.jagt, a.schaden, g.pos, i);
            g.z = GZ::Laeuft;  // auch am Schild prallt er nicht ab, er fliegt nur weiter
            melde(EA::SchwarmZaust, p.pos, float(g.jagt));
        }
        return;
    }
    const V2 dort = sp[size_t(ziel)].pos, d = norm(dort - g.pos), quer{d.z, -d.x};
    g.blick = norm(g.blick + d * .12f);
    const float schwankt = std::sin(float(takt) * .06f + float(i) * 1.7f);
    if (g.frist < SCHWARM_RUHE[st]) {  // kreist in der Nähe und sucht sich einen aus
        const float r = weit - 4.2f;
        g.pos = g.pos + norm(quer * (i % 2 ? 1.f : -1.f) + d * std::clamp(r, -1.f, 1.f) + quer * (schwankt * .4f)) * (lauftempo(g) * DT);
        return;
    }
    g.pos = g.pos + norm(d + quer * (schwankt * .55f)) * (lauftempo(g) * 1.25f * DT);
    if (weit > .9f || !darfAngreifen()) return;
    g.zahl = 1, g.frist = 0, g.jagt = ziel;
    melde(EA::SchwarmPackt, g.pos, float(ziel));
}
// ---------- Computerfreunde ----------
int Welt::klangNah(V2 p, int bruecke, int ufer) const {  // der nächste Kristall dieser Brücke am selben Ufer. bruecke -2: irgendeiner
    int b = -1;
    float nah = 1e9f;
    for (size_t k = 0; k < plan.klang.size(); k++) {
        const auto& q = plan.klang[k];
        if ((bruecke != -2 && q.bruecke != bruecke) || (kampf >= 0 && !platz().drin(q.pos)) || (ufer >= 0 && plan.uferBei(q.pos) != ufer)) continue;
        if (const float l = laenge(q.pos - p); l < nah) nah = l, b = int(k);
    }
    return b;
}
bool Welt::klopfWeg(int i, int k, Eingabe& e) const {  // hin und anschlagen
    const auto& p = sp[size_t(i)];
    const V2 q = plan.klang[size_t(k)].pos, d = q - p.pos;
    const bool fern = p.held == Held::Magier || p.held == Held::Schuetze;
    e = Eingabe{};
    if (laenge(d) > (fern ? 3.f : 1.5f)) return e.weg = norm((level && kampf < 0 ? wegZu(p.pos, q) : q) - p.pos), e.renn = laenge(d) > 7, true;
    e.weg = norm(d) * .25f, e.ziel = norm(d), e.angriff = takt % 14 < 4;
    return true;
}
bool Welt::klangWer(int i, int k) const {  // Ist er der nächste Computer zu diesem Kristall?
    const V2 q = plan.klang[size_t(k)].pos;
    const float ich = laenge(sp[size_t(i)].pos - q);
    const int ufer = plan.uferBei(q);
    for (int s = 0; s < MAX_SPIELER; s++)
        if (const auto& o = sp[size_t(s)]; s != i && o.computer && da(o) && !nass[size_t(s)] && plan.uferBei(o.pos) == ufer && laenge(o.pos - q) + (s < i ? 0.f : .01f) < ich) return false;
    return true;
}
// Er will über die Brücke k. Reicht das Licht? Sonst klopft der Nächste, die anderen warten. Wahr: e steht fest
bool Welt::brueckeWarten(int i, int k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& s = plan.steg9[size_t(k)];
    const int u = plan.uferBei(p.pos);
    if (u < 0) return false;  // schon darauf
    const V2 ein = plan.blatt[size_t(s.hier == u ? s.von : s.bis)].pos;
    const float hin = std::max(0.f, laenge(ein - p.pos) - 1);
    const int q = klangNah(p.pos, k, u);
    auto dauert = [&](float weg) { return int((weg + s.lang) / 4.6f * float(TAKT)) + 25; };
    const int knapp = q < 0 ? 0 : std::max(0, dauert(laenge(ein - plan.klang[size_t(q)].pos)) - klangLang(k) + 40);  // vom Kristall aus reicht es nie ganz: Dann rennt er trotzdem los
    if (brueckeRest(k) > dauert(hin) - knapp) return e.renn = knapp > 0, false;
    const V2 fern = plan.blatt[size_t(s.hier == u ? s.bis : s.von)].pos;
    bool drueben = false;  // Ist schon ein Freund drüben, klopft der, und hier stellt man sich bereit
    for (int o = 0; o < MAX_SPIELER; o++) drueben |= o != i && da(sp[size_t(o)]) && !nass[size_t(o)] && plan.uferBei(sp[size_t(o)].pos) == (s.hier == u ? s.dort : s.hier) && laenge(sp[size_t(o)].pos - fern) < 12;
    if (q >= 0 && klangWer(i, q) && (!drueben || takt / 480 % 3 == 2)) return klopfWeg(i, q, e);
    e = Eingabe{};  // wartet am Ufer
    const V2 d = ein - p.pos;
    if (laenge(d) > 3) e.weg = norm(wegZu(p.pos, ein) - p.pos);
    return true;
}
// Auch wer nicht hinüberwill, hält das Licht an: Ein Freund ist noch drüben oder steht wartend davor
bool Welt::klangComputer(int i, float koennen, Eingabe& e) const {
    if (plan.klang.empty()) return false;
    const auto& p = sp[size_t(i)];
    if (!da(p) || nass[size_t(i)] || hopser.fliegt[size_t(i)] || p.z != SZ::Frei) return false;
    const uint32_t wurf = (uint32_t(takt / 40 * 131 + i * 977) * 2654435761u >> 16) % 100;
    if (kampf >= 0) {  // ein Schwarm: Der Nächste geht an den Kristall und klopft, sobald sie da sind
        const Gegner* g = nullptr;
        for (auto& q : ge)
            if (q.lebt && q.art == Art::Schwarm && q.starr <= 0 && q.z != GZ::Entsteht && (!g || laenge(q.pos - p.pos) < laenge(g->pos - p.pos))) g = &q;
        if (!g || wurf >= uint32_t(40 + 58 * koennen)) return false;
        const int k = klangNah(g->pos, -2, -1);
        if (k < 0) return false;
        const V2 q = plan.klang[size_t(k)].pos;
        const bool nah = laenge(g->pos - q) < KLANG_WEIT - 1;
        bool andere = false;
        for (auto& o : ge) andere |= o.lebt && !steht(o.art) && !dahin(o) && o.z != GZ::Entsteht;
        if (!klangWer(i, k) && !(g->zahl == 1 && g->jagt == i)) {
            if (andere) return false;
            const V2 d = q + V2{i % 2 ? 2.4f : -2.4f, 1.6f} - p.pos;  // nichts anderes zu tun: zum Kristall, dann kommen sie mit
            e = Eingabe{};
            if (laenge(d) > .6f) e.weg = norm(d);
            return true;
        }
        if (nah || laenge(p.pos - q) > 2.5f) return klopfWeg(i, k, e);
        return e = Eingabe{}, true;
    }
    if (blatt.empty()) return false;
    const int u = plan.uferBei(p.pos);
    if (u < 0) return false;
    for (int k = 0; k < plan.bruecken; k++) {
        const auto& s = plan.steg9[size_t(k)];
        if ((s.hier != u && s.dort != u) || brueckeRest(k) > FLACKERT + 30) continue;
        const int q = klangNah(p.pos, k, u);
        if (q < 0 || !klangWer(i, q) || laenge(plan.klang[size_t(q)].pos - p.pos) > 20) continue;
        const int drueben = s.hier == u ? s.dort : s.hier;
        const V2 nahEnde = plan.blatt[size_t(s.hier == u ? s.von : s.bis)].pos, fernEnde = plan.blatt[size_t(s.hier == u ? s.bis : s.von)].pos;
        bool braucht = false;
        for (int o = 0; o < MAX_SPIELER; o++) {
            const auto& f = sp[size_t(o)];
            if (o == i || !da(f) || nass[size_t(o)]) continue;
            const int v = plan.uferBei(f.pos);
            braucht |= v == drueben && drueben != u && laenge(f.pos - fernEnde) < 12 && size_t(wegNr) < plan.weg.size() && laenge(plan.weg[size_t(wegNr)] - f.pos) > laenge(plan.weg[size_t(wegNr)] - p.pos);  // er muss noch herüber
            braucht |= v < 0 && blattBei(f.pos, .3f) >= 0 && plan.blatt[size_t(blattBei(f.pos, .3f))].licht == k;  // er steht mitten darauf
            braucht |= !f.computer && v == u && !f.laeuft && laenge(f.pos - nahEnde) < 3.4f;  // ein Mensch wartet davor
        }
        if (braucht) return klopfWeg(i, q, e);
    }
    return false;
}
}  // namespace sim
