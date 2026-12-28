// 8-4 „Das große Quaken". Bauplan in docs/LEVEL-8-4.md
// Quak-Echo: Die Frösche quaken eine Folge vor, dabei leuchtet jedes Mal ein Stein. Danach drückt der, dessen Stein dran ist, Y. Zeit und Takt sind egal
// Zungenkröte: Ihre Zunge erwischt, wer zuerst in der Bahn steht. Ist das ein Gegner, verschluckt sie ihn, ist kugelrund und lässt sich davonkegeln
// Blattsumo: Kröten vom Riesenblatt schubsen. Es neigt sich dorthin, wo mehr Gewicht steht, und alles rutscht
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int TON_LANG[STUFEN] = {40, 36, 30, 26}, ECHO_LANG[STUFEN] = {2, 3, 4, 5}, ECHO_RUNDEN = 3, ECHO_GEDULD = 40 * TAKT, ECHO_NOCHMAL = 11 * TAKT, ECHO_WACH = 25 * TAKT;  // wer so lange nichts drückt und zweimal nicht geantwortet hat, zählt auf dem Stein nicht mit
constexpr int ZUNGE_RUHE[STUFEN] = {150, 120, 95, 75}, RUND_LANG[STUFEN] = {380, 330, 280, 240};
constexpr float ZUNGE_WEIT = 6.4f, ZUNGE_BREIT = .55f, KEGELT_WEIT = 9, KEGELT_TEMPO = 9.5f;
constexpr int BS_RUHE[STUFEN] = {130, 105, 85, 68}, BS_DUCKT[STUFEN] = {52, 44, 37, 31}, BS_FERTIG = 200, BS_FLIEGT = 15, STEHT = 5 * TAKT;
constexpr float BS_MEHR[STUFEN] = {.8f, 1, 1.25f, 1.5f}, BS_SPRUNG = 3.1f, BS_STOSS[STUFEN] = {9, 12, 14.5f, 17}, BS_RUTSCHT[STUFEN] = {.8f, 1.2f, 1.5f, 1.8f};
float bsBreit(const Gegner& g) { return .45f + g.dick; }  // Bauch voran: So breit ist die Bahn, und nur so breit trifft sie
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
}  // namespace

// ---------- Quak-Echo ----------
int Welt::echoSoll(int k) const { return std::min(8, ECHO_LANG[int(stufe)] + (quak[size_t(k)].runde > 0) + (quak[size_t(k)].runde > 1 && stufe > Stufe::Mittel) + (k > 0)); }
void Welt::echoWuerfeln(int k) {
    auto& q = quak[size_t(k)];
    const int kennt = q.runde > 0 ? q.lang : 0;  // dieselbe Folge wie eben, sie wird nur länger
    q.lang = std::max(kennt, echoSoll(k));
    for (int n = kennt; n < q.lang; n++) {
        int s = int(zufall.n() % 2);
        if (n > 1 && q.folge[size_t(n - 1)] == q.folge[size_t(n - 2)]) s = 1 - q.folge[size_t(n - 1)];  // nie dreimal derselbe
        if (n == q.lang - 1 && std::all_of(q.folge.begin(), q.folge.begin() + n, [&](int8_t f) { return f == q.folge[0]; })) s = 1 - q.folge[0];  // jeder kommt dran
        q.folge[size_t(n)] = int8_t(s);
    }
}
bool Welt::echoErsatz(int i) const {  // stehen zwei andere bereit, die wach sind? Sonst behält auch ein Eingeschlafener seinen Stein, und der Frosch hilft
    int n = 0;
    for (int k = 0; k < MAX_SPIELER; k++) n += k != i && da(sp[size_t(k)]) && (sp[size_t(k)].computer || takt - sp[size_t(k)].regt < ECHO_WACH);
    return n > 1;
}
void Welt::echoTakt(int k) {
    auto& z = zwei[size_t(k)];
    auto& q = quak[size_t(k)];
    const auto& pl = plan.zwei[size_t(k)];
    q.t++;
    for (int& h : q.hell) h = std::max(0, h - 1);
    for (int g = 0; g < 2; g++) {
        z.wer[size_t(g)] = -1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (const auto& p = sp[size_t(i)]; da(p) && laenge(p.pos - pl.griff[g]) < ECHO_R && i != z.wer[0] && (p.computer || takt - p.regt < ECHO_WACH || q.stumm[size_t(g)] < 2 || !echoErsatz(i))) {
                z.wer[size_t(g)] = i;
                break;
            }
    }
    const int n = (z.wer[0] >= 0) + (z.wer[1] >= 0);
    if (n == 1 && ++z.geduld > ECHO_GEDULD && !z.wurm) z.wurm = true, melde(EA::EchoHilft, pl.griff[z.wer[0] >= 0 ? 1 : 0]);  // ein Frosch hüpft auf den freien Stein
    const bool bereit = n == 2 || (n && z.wurm);
    if (!bereit) {
        if (q.z != EZ_WARTET) q.z = EZ_WARTET, q.t = 0, q.an = 0;
        q.t = std::min(q.t, 0);
        return;
    }
    if (q.z == EZ_WARTET) {
        if (q.t < 26) return;
        if (!q.lang) echoWuerfeln(k), melde(EA::EchoBeginnt, pl.ort, float(k));
        q.z = EZ_VOR, q.t = 0, q.an = 0;
        return;
    }
    const int je = TON_LANG[int(stufe)];
    if (q.z == EZ_VOR) {
        const int m = (q.t - 12) / je;
        if (q.t >= 12 && (q.t - 12) % je == 0 && m < q.lang) {
            const int s = q.folge[size_t(m)];
            q.hell[size_t(s)] = stufe > Stufe::Mittel ? je / 2 : je - 8;
            melde(EA::EchoVor, pl.griff[s], float(s), El::Kein, {float(m), float(q.lang)});
        }
        if (q.t >= 12 + q.lang * je) q.z = EZ_NACH, q.t = 0, q.an = 0, melde(EA::EchoIhr, pl.ort, float(k));
        return;
    }
    if (q.z == EZ_PAUSE) {
        if (q.t > 60) q.z = EZ_VOR, q.t = 0, q.an = 0;
        return;
    }
    const int dran = q.folge[size_t(q.an)];
    if (z.wer[size_t(dran)] < 0 && q.t > 34) echoDrueckt(k, dran, -1);  // der Frosch quakt mit
    else if (q.t > ECHO_NOCHMAL) q.stumm[size_t(dran)]++, q.z = EZ_VOR, q.t = 0, q.an = 0;  // keiner traut sich: noch einmal vorquaken
}
void Welt::echoDrueckt(int k, int s, int held) {
    auto& q = quak[size_t(k)];
    auto& z = zwei[size_t(k)];
    const auto& pl = plan.zwei[size_t(k)];
    if (q.z != EZ_NACH) {
        if (held >= 0 && q.z == EZ_VOR) melde(EA::EchoHoer, pl.griff[s], float(held));
        return;
    }
    q.hell[size_t(s)] = 22, q.t = 0, q.stumm[size_t(s)] = 0;
    if (q.folge[size_t(q.an)] != s) {
        q.z = EZ_PAUSE, q.fehler++;
        return melde(EA::EchoNein, pl.griff[s], float(held), El::Kein, {float(s), float(q.an)});
    }
    if (held >= 0) gutschrift(held, 1);
    melde(EA::EchoJa, pl.griff[s], float(held), El::Kein, {float(s), float(q.an)});
    if (++q.an < q.lang) return;
    q.runde++;
    if (q.runde < ECHO_RUNDEN) {
        q.z = EZ_PAUSE;
        echoWuerfeln(k);
        return melde(EA::EchoRunde, pl.ort, float(q.runde));
    }
    z.auf = 1, z.offen = true, z.t = 0;
    teamPunkte += 2;
    for (int g : z.wer)
        if (g >= 0) gutschrift(g, 8);
    melde(EA::ZweiOffen, pl.ort, float(k), El::Kein, {float(pl.art), 0});
}
bool Welt::echoHeld(int i, bool neuY) {  // Y auf dem Stein. Falsch: Er steht gar nicht darauf
    if (!neuY || kampf >= 0 || !da(sp[size_t(i)]) || blaseBei(i) >= 0) return false;
    for (size_t k = 0; k < zwei.size(); k++)
        for (int s = 0; s < 2 && plan.zwei[k].art == 5 && !zwei[k].offen; s++)
            if (zwei[k].wer[size_t(s)] >= 0 && laenge(sp[size_t(i)].pos - plan.zwei[k].griff[s]) < ECHO_R) return echoDrueckt(int(k), s, i), true;
    return false;
}
bool Welt::echoTon(int i, int k, int s) const {  // drückt der Computer jetzt
    const auto& q = quak[size_t(k)];
    return q.z == EZ_NACH && q.folge[size_t(q.an)] == s && q.t > 20 + i * 3 && !sp[size_t(i)].vorher.sprung;
}

// ---------- Zungenkröte ----------
// zahl: 0 hopst, 1 bläht die Backen, 2 kugelrund, 3 kegelt davon, 4 Zunge schnurrt zurück. Auf dem Riesenblatt: 5 duckt sich, 6 springt
V2 kroeteMaul(const Gegner& g) { return g.pos + g.blick * (.5f * g.mal); }
bool kroeteRund(const Gegner& g) { return g.lebt && g.art == Art::Kroete && (g.zahl == 2 || g.zahl == 3); }
void Welt::kroete(int i, int ziel, float weit) {
    if (bsLaeuft()) return bsKroete(i, ziel, weit);
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    g.zahl = 0;
    const V2 dort = sp[size_t(ziel)].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = norm(g.blick + d * .08f);
    if (++g.frist > ZUNGE_RUHE[int(stufe)] + i * 29 % 40 && weit < ZUNGE_WEIT - .4f && weit > 1.2f && punkt(g.blick, d) > .93f && darfAngreifen() && gerade(g.pos, dort)) {
        g.frist = 0, g.z = GZ::Ansage, g.t = 0, g.zahl = 1, g.dauer = std::max(44, ansagezeit(a.ansage)), g.jagt = ziel;
        g.blick = d, g.von = g.pos, g.nach = g.pos + d * ZUNGE_WEIT;
        if (auto* f = gefahr(GF::Bahn, g.von, g.nach, 0, ZUNGE_BREIT, g.dauer, 4, 0, i)) f->zeigt = true;
        return void(melde(EA::KroeteBlaeht, kroeteMaul(g), float(i)));
    }
    if (weit < 2.4f) return;
    // Sie hüpft in Sätzen: ein Hopser, dann sitzt sie kurz
    const float u = float((takt + i * 17) % 46) / 46;
    if (u < .5f) g.pos = g.pos + (g.blick * .5f + d * .5f) * (lauftempo(g) * 2 * DT);
}
void Welt::kroeteSagtAn(int i) {
    auto& g = ge[size_t(i)];
    if (g.zahl >= 5) return bsSprung(i);
    if (g.zahl == 3) return kroeteRollt(i);
    if (g.t < g.dauer) return;
    // Zack! Wer steht am nächsten in der Bahn?
    const V2 d = g.blick;
    const auto& a = w.gegner[size_t(g.art)];
    float nah = ZUNGE_WEIT;
    int held = -1, fang = -1;
    auto liegt = [&](V2 q, float dick) {
        const V2 l = q - g.von;
        const float s = punkt(l, d);
        return s > .3f && s < nah && std::fabs(l.x * d.z - l.z * d.x) < ZUNGE_BREIT + dick;
    };
    for (int k = 0; k < MAX_SPIELER; k++)
        if (const auto& p = sp[size_t(k)]; da(p) && p.y < .8f && !p.graebt && liegt(p.pos, .25f)) nah = punkt(p.pos - g.von, d), held = k;
    for (int k = 0; k < MAX_GEGNER; k++) {
        const auto& o = ge[size_t(k)];
        if (k == i || !o.lebt || o.art == Art::Kroete || steht(o.art) || int(o.art) >= ARTEN || schwer(o.art) || dahin(o) || fliegt(o) || o.gross || o.riese || o.flach || o.gekickt || o.z == GZ::Entsteht) continue;
        if (liegt(o.pos, o.dick * .5f)) nah = punkt(o.pos - g.von, d), fang = k, held = -1;
    }
    const V2 spitze = g.von + d * nah;
    melde(EA::KroeteZunge, kroeteMaul(g), float(i), El::Kein, spitze);
    g.z = GZ::Pause, g.t = 0, g.dauer = 46, g.zahl = 4, g.nach = spitze;
    if (fang >= 0) {
        melde(EA::KroeteSchluckt, ge[size_t(fang)].pos, float(i), El::Kein, {float(int(ge[size_t(fang)].art)), 0});
        const int wer = g.jagt >= 0 && g.jagt < MAX_SPIELER && sp[size_t(g.jagt)].aktiv ? g.jagt : -1;
        geschafft(fang, wer);
        if (wer >= 0) gutschrift(wer, 4);
        g.zahl = 2, g.dauer = RUND_LANG[int(stufe)];
        return;
    }
    if (held < 0) return;
    auto& p = sp[size_t(held)];
    const int vor = p.leben;
    schadeSpieler(held, a.schaden, g.pos, i);
    if (p.z != SZ::Blase && p.leben < vor) p.schub = d * -std::min(16.f, 4 + nah * 2.2f), melde(EA::KroeteZieht, p.pos, float(held), El::Kein, {float(i), 0});
}
// Kugelrund: Der nächste Schlag schießt sie davon, durch ihre Freunde hindurch. Danach rülpst sie und ist ganz benommen
bool Welt::kroeteTreffer(int i, int held, V2 richtung, Ha art) {
    auto& g = ge[size_t(i)];
    if (bsLaeuft()) return false;
    if (!kroeteRund(g)) return false;
    if (g.zahl == 3 || art == Ha::Neben) return true;
    if (laenge(richtung) < .05f) richtung = held >= 0 ? g.pos - sp[size_t(held)].pos : g.blick * -1.f;
    g.zahl = 3, g.z = GZ::Ansage, g.t = 0, g.dauer = 90, g.geschubst = held, g.schub = {}, g.blitz = 8;
    g.von = g.pos, g.nach = g.pos + norm(richtung) * KEGELT_WEIT;
    if (held >= 0) gutschrift(held, 6), sterneDazu(held, 6);
    melde(EA::KroeteKegelt, g.pos, float(held), El::Kein, {float(i), 0});
    return true;
}
void Welt::kroeteRollt(int i) {
    auto& g = ge[size_t(i)];
    const V2 d = norm(g.nach - g.von), vor = g.pos + d * (KEGELT_TEMPO * DT);
    const bool wand = !begehbar(vor, .5f);
    if (!wand) g.pos = vor;
    for (int k = 0; k < MAX_GEGNER; k++) {
        auto& o = ge[size_t(k)];
        if (k == i || !o.lebt || steht(o.art) || int(o.art) >= ARTEN || dahin(o) || o.flach || o.gekickt || o.z == GZ::Entsteht || o.blitz > 0 || abstand(o, g.pos) > .95f) continue;
        schadeGegner(k, 9, norm(o.pos - g.pos) + d * .6f, 9, g.geschubst, Ha::Knall);
        if (o.lebt && !schwer(o.art)) betaeube(k, 70);
    }
    if (!wand && laenge(g.pos - g.von) < KEGELT_WEIT && g.t < g.dauer) return;
    const int held = g.geschubst;
    g.zahl = 0, g.z = GZ::Pause, g.t = 0, g.dauer = 30, g.frist = 0;
    melde(EA::KroeteRuelpst, g.pos, float(i));
    betaeube(i, 110);
    schadeGegner(i, std::max(6, g.maxLeben * 6 / 10), d, 2, held, Ha::Knall);
}

// ---------- Blattsumo ----------
bool Welt::bsLaeuft() const { return spiel.art == SA::Sumo && kampf >= 0; }
float Welt::bsMasse(const Gegner& g) const { return g.stapel == 3 ? 5.f : g.gross ? 1.9f : 1.f; }  // stapel 3: Oma Unk
void Welt::bsStarten() {
    const int fort = sumo.gesehen;
    sumo = Sumoblatt{};
    sumo.gesehen = fort;
    hopser.fliegt.fill(0), nass.fill(0), nassKante.fill(0);
    spiel.runde = std::min(haltepunkt, 2) + 1;
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++)  // alle stehen auf dem Blatt
        if (auto& p = sp[size_t(i)]; p.aktiv) {
            const float a = float(n++) * 1.5708f;
            if (laenge(p.pos - feldMitte()) > BS_R - 2) auftauchen(i, feldMitte() + V2{sinus(a), kosinus(a)} * 2.2f, false);
        }
    bsRunde();
}
void Welt::bsRunde() {
    auto& s = sumo;
    const int n = spielerzahl(), r = spiel.runde;
    s.t = s.da = 0, s.neu = 80, s.oma = -1;
    s.soll = int(std::lround(float(r == 1 ? 1 + 2 * n : r == 2 ? 2 + 2 * n : n) * BS_MEHR[int(stufe)]));
    melde(EA::BsRunde, feldMitte(), float(r));
}
int Welt::bsNeu(int groesse) {  // hüpft aus dem Wasser aufs Blatt, möglichst weit weg von allen
    V2 best = feldMitte();
    float gut = -1;
    for (int n = 0; n < 8; n++) {
        const float a = zufall.f(0, 6.283f);
        const V2 q = feldMitte() + V2{sinus(a), kosinus(a)} * (groesse == 3 ? 1.5f : BS_R - 2.2f);
        float l = 9;
        for (auto& p : sp)
            if (da(p)) l = std::min(l, laenge(p.pos - q));
        if (l > gut) gut = l, best = q;
    }
    const int k = erzeuge(Art::Kroete, best);
    if (k < 0) return -1;
    auto& g = ge[size_t(k)];
    g.stapel = groesse, g.gross = groesse > 1, g.mal = groesse == 3 ? 2.5f : groesse == 2 ? 1.5f : 1.f, g.dick = groesse == 3 ? 1.25f : groesse == 2 ? .7f : .45f;
    g.frist = -int(zufall.n() % 40);
    melde(EA::BsKommt, g.pos, float(groesse));
    return k;
}
// Nichts tut weh: Jeder Treffer schubst nur. Falsch: gar kein Sumo
bool Welt::bsTreffer(int i, int schaden, V2 richtung, int held, Ha art) {
    if (!bsLaeuft()) return false;
    auto& g = ge[size_t(i)];
    if (g.blitz > 0 || g.z == GZ::Entsteht) return true;
    float kraft = std::clamp(5 + float(schaden) * .8f, 6.f, 19.f) * (art == Ha::Neben ? .5f : 1.f) / bsMasse(g);
    if (stufe != Stufe::Leicht && held >= 0 && sumo.steht[size_t(held)] > STEHT) kraft *= .45f;  // nur stehen und hauen genügt ab Mittel nicht, man muss hinter sie laufen
    if (laenge(richtung) < .05f) richtung = held >= 0 ? g.pos - sp[size_t(held)].pos : g.blick * -1.f;
    if (const V2 aus = g.pos - feldMitte(); laenge(aus) > BS_R - 1.7f && punkt(norm(richtung), norm(aus)) > -.1f) richtung = norm(richtung) + norm(aus) * .8f;  // am Rand rutscht sie hinein, nicht daran entlang
    g.schub = g.schub + norm(richtung) * kraft, g.blitz = 8;
    if (held >= 0) g.geschubst = held, sterneDazu(held, 2);
    if (g.z == GZ::Ansage && g.zahl == 5 && bsMasse(g) < 4) {  // aus dem Tritt gebracht
        g.z = GZ::Pause, g.t = 0, g.dauer = 26, g.zahl = 0;
        for (auto& f : gf)
            if (f.lebt && f.von == i) f.lebt = false;
    }
    melde(EA::BsSchubst, g.pos, float(held), El::Kein, {kraft, float(g.stapel)});
    return true;
}
void Welt::bsKroete(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    g.zahl = 0;
    const bool oma = g.stapel == 3;
    const V2 d = norm(sp[size_t(ziel)].pos - g.pos), m = feldMitte() - g.pos;
    g.blick = norm(g.blick + d * .09f);
    const float reich = BS_SPRUNG * (oma ? 1.2f : 1.f) + g.dick;
    if (++g.frist > BS_RUHE[int(stufe)] * (oma ? 2 : 1) && weit < reich && !nass[size_t(ziel)] && !hopser.fliegt[size_t(ziel)] && punkt(g.blick, d) > .9f && darfAngreifen()) {
        g.frist = 0, g.z = GZ::Ansage, g.t = 0, g.zahl = 5, g.dauer = BS_DUCKT[int(stufe)] + (oma ? 14 : 0), g.radTraf = 0;
        g.blick = d, g.von = g.pos, g.nach = g.pos + d * (BS_SPRUNG * (oma ? 1.1f : 1.f));
        if (sumo.steht[size_t(ziel)] > STEHT)  // wer gar nicht läuft, an dem springt sie nicht von selbst vorbei ins Wasser
            if (const V2 l = g.nach - feldMitte(); laenge(l) > BS_R - 1.2f) g.nach = feldMitte() + norm(l) * (BS_R - 1.2f);
        if (auto* f = gefahr(GF::Bahn, g.von, g.nach + d * (g.dick * .6f), 0, bsBreit(g), g.dauer, BS_FLIEGT, 0, i)) f->zeigt = true;
        return void(melde(EA::BsDuckt, g.pos, float(i)));
    }
    const float tempo = lauftempo(g) * (oma ? .45f : 1.f);
    if (oma || laenge(m) > BS_R - 1.6f) {  // sie weiß, wo der Rand ist, und Oma mag die Mitte
        if (laenge(m) > .4f) g.pos = g.pos + norm(m) * (tempo * DT);
    } else if (weit > 1.6f + g.dick)
        g.pos = g.pos + d * (tempo * DT);
}
void Welt::bsSprung(int i) {  // Bauch voran
    auto& g = ge[size_t(i)];
    if (g.t < g.dauer) return;
    if (g.t == g.dauer) g.zahl = 6, melde(EA::BsHuepft, g.pos, float(i));
    const V2 d = norm(g.nach - g.von);
    g.pos = g.pos + d * (laenge(g.nach - g.von) / float(BS_FLIEGT));
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& p = sp[size_t(k)];
        if (!da(p) || (g.radTraf >> k & 1) || p.y > .9f || nass[size_t(k)] || hopser.fliegt[size_t(k)] || p.schutz > 0 || laenge(p.pos - g.pos) > bsBreit(g)) continue;
        g.radTraf |= 1 << k;
        const bool schild = p.z == SZ::Schild || p.z == SZ::Haufen || p.graebt;
        if (schild) g.schub = d * -7.f, p.geblockt++, gutschrift(k, 3);
        else p.schub = d * (BS_STOSS[int(stufe)] * (bsMasse(g) > 1.5f ? 1.25f : 1.f)), p.ladung = 0;
        melde(EA::BsRums, p.pos, float(k), El::Kein, {schild ? 1.f : 0.f, 0});
    }
    if (g.t < g.dauer + BS_FLIEGT) return;
    g.z = GZ::Pause, g.t = 0, g.zahl = 0, g.dauer = 34 + 12 * (g.stapel > 1);
    melde(EA::BsLandet, g.pos, float(i), El::Kein, {float(g.stapel), 0});
}
bool Welt::bsSpiel() {
    auto& s = sumo;
    const V2 o = feldMitte();
    const int st = int(stufe), n = spielerzahl(), r = spiel.runde, munter = std::max(1, nbMunter());
    s.t++;
    for (int i = 0; i < MAX_SPIELER; i++) s.steht[size_t(i)] = laenge(sp[size_t(i)].vorher.weg) > .2f ? 0 : s.steht[size_t(i)] + 1;
    // Neigung: Wer nur herumsteht, wiegt fast nichts, sonst kämen die anderen nie gegen ihn an
    V2 zug{};
    const float traegt = BS_R * 1.35f * float(munter);
    for (int i = 0; i < MAX_SPIELER; i++)
        if (const auto& p = sp[size_t(i)]; da(p) && p.y < .1f && !nass[size_t(i)] && !hopser.fliegt[size_t(i)]) zug = zug + (p.pos - o) * (takt - p.regt < 8 * TAKT ? 1.f : .15f);
    for (auto& g : ge)
        if (g.lebt && g.art == Art::Kroete && g.z != GZ::Entsteht) zug = zug + (g.pos - o) * (g.stapel == 3 ? .3f * float(munter) : g.gross ? .45f : .2f);
    V2 soll = zug * (1 / traegt);
    if (laenge(soll) > 1) soll = norm(soll);
    if (s.fertig) soll = {};
    s.kipp = s.kipp + (soll - s.kipp) * .045f;
    const float k = laenge(s.kipp);
    if (k > BS_STEIL && !s.steil) melde(EA::BsKippt, o + norm(s.kipp) * BS_R, k);
    s.steil = k > BS_STEIL * (s.steil ? .8f : 1.f);
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        const size_t q = size_t(i);
        if (!p.aktiv || p.z == SZ::Luft || nass[q] || hopser.fliegt[q]) continue;
        if (k > .12f && p.z != SZ::Schild) p.pos = p.pos + s.kipp * (BS_RUTSCHT[st] * DT);
        if (laenge(p.pos - o) < BS_R + .15f) continue;
        if (p.z == SZ::Blase) {  // eine Blase bleibt am Rand hängen
            p.pos = o + norm(p.pos - o) * (BS_R + .1f);
            continue;
        }
        nass[q] = 1, p.z = SZ::Frei, p.graebt = 0, p.schub = {}, p.schutz = std::max(p.schutz, 3), s.plumps += !s.fertig;
        const float a = float(i) * 1.57f;
        sicher[q] = o + V2{sinus(a), kosinus(a)} * 1.8f;
        melde(EA::TeichPlumps, p.pos, float(i));
    }
    if (s.fertig) return ++s.fertig < BS_FERTIG;  // erst hier: Auch nach dem Sieg geht niemand über das Wasser
    int lebt = 0;
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = ge[size_t(i)];
        if (!g.lebt || g.art != Art::Kroete) continue;
        lebt++;
        if (g.z == GZ::Entsteht) continue;
        const bool oma = g.stapel == 3;
        if (g.zahl != 6 && k > (oma ? BS_STEIL : .12f)) g.pos = g.pos + s.kipp * ((oma ? 4.6f : 1.9f) * DT);
        if (oma && s.steil && takt % 50 == 0) melde(EA::BsRutscht, g.pos, float(i));
        if (g.zahl == 6 || laenge(g.pos - o) < BS_R + .1f) continue;
        const int wer = g.geschubst >= 0 && g.geschubst < MAX_SPIELER && sp[size_t(g.geschubst)].aktiv ? g.geschubst : -1;
        if (st > 0 && wer >= 0 && s.steht[size_t(wer)] > STEHT) {  // von jemandem, der nie läuft: Sie fängt sich gerade noch am Rand
            g.pos = o + norm(g.pos - o) * (BS_R - .1f), g.schub = {};
            continue;
        }
        melde(EA::BsPlatsch, g.pos, float(wer), El::Kein, {float(g.stapel), 0});
        geschafft(i, wer), lebt--;
    }
    if (r == 3 && s.oma < 0 && s.t > 50) s.oma = 1, bsNeu(3), lebt++;
    if (s.da < s.soll && lebt < 1 + n + st / 2 + (r == 3) && --s.neu <= 0) {
        bsNeu(r == 2 && s.da % 2 ? 2 : 1), s.da++, lebt++;
        s.neu = (r == 3 ? 200 : 70) * (6 - st) / 6;
    }
    if (s.da < s.soll || lebt || s.t < 60) return true;
    for (auto& p : sp)
        if (da(p)) p.leben = std::min(p.maxLeben, p.leben + 2);
    if (letzteRunde(3)) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) gutschrift(i, 6);
        teamPunkte += 2 * anteil(Art::Knochling);
        s.fertig = 1;
        return melde(EA::BsFertig, o), true;
    }
    haltepunkt = spiel.runde++;
    bsRunde();
    return true;
}
bool Welt::bsComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = sumo;
    const auto& p = sp[size_t(i)];
    if (!bsLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || nass[size_t(i)] || hopser.fliegt[size_t(i)]) return true;
    const V2 o = feldMitte(), hier = p.pos - o;
    const uint32_t h = (uint32_t(takt / 60 * 31 + i * 977) * 2654435761u) >> 16;
    const bool wach = int(h % 100) < 15 + int(82 * koennen);
    const Gegner *g = nullptr, *oma = nullptr;
    float nah = 1e9f;
    for (auto& q : ge) {
        if (!q.lebt || q.art != Art::Kroete || q.z == GZ::Entsteht) continue;
        if (q.stapel == 3) {
            oma = &q;
            continue;
        }
        // Springt sie gerade auf ihn los, geht er zur Seite
        if (q.z == GZ::Ansage && q.zahl == 5 && wach && q.t > q.dauer / 3) {
            const V2 d = norm(q.nach - q.von), l = p.pos - q.von;
            const float s1 = punkt(l, d), seit = l.x * d.z - l.z * d.x;
            if (s1 > -.3f && s1 < BS_SPRUNG + 1.2f && std::fabs(seit) < 1.f + q.dick) {
                V2 weg = V2{d.z, -d.x} * (seit >= 0 ? 1.f : -1.f);
                if (laenge(hier + weg * 1.2f) > BS_R - .7f) weg = weg * -1.f;
                return e.weg = weg, true;
            }
        }
        float l = laenge(q.pos - p.pos) - .35f * laenge(q.pos - o);  // am Rand geht es am schnellsten
        for (int k = 0; k < MAX_SPIELER; k++)  // da ist schon jemand dran: lieber zu einer anderen
            if (k != i && da(sp[size_t(k)]) && laenge(q.pos - sp[size_t(k)].pos) + (k < i ? 0.f : .3f) < laenge(q.pos - p.pos)) l += 2;
        if (l < nah) nah = l, g = &q;
    }
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - p.pos;
        if (laenge(d) > reicht) e.weg = norm(d) * std::min(1.f, .25f + laenge(d) * .6f);
        return laenge(d) <= reicht;
    };
    if (oma && (!g || (h >> 7) % 100 < 65)) {  // alle auf eine Seite: dorthin, wo der Mensch steht, sonst wohin es schon kippt
        V2 seite = laenge(s.kipp) > .22f ? norm(s.kipp) : laenge(oma->pos - o) > .7f ? norm(oma->pos - o) : V2{1, 0};
        const float w8 = std::round(arctan2(seite.x, seite.z) / .7854f) * .7854f;  // eine von acht Seiten, sonst laufen sie ihr im Kreis nach
        seite = {sinus(w8), kosinus(w8)};
        for (int k = 0; k < MAX_SPIELER; k++)
            if (const auto& q = sp[size_t(k)]; k != i && da(q) && !q.computer && takt - q.regt < 8 * TAKT && laenge(q.pos - o) > 2.5f) seite = norm(q.pos - o);
        const V2 quer{seite.z, -seite.x};
        const V2 hin = o + seite * (BS_R - 1.5f) + quer * ((float(i) - 1.5f) * 1.1f);
        const V2 d = oma->pos - p.pos;
        if (laenge(d) < 1.4f + oma->dick && punkt(norm(d), seite) > .3f) return e.weg = norm(d) * .3f, e.angriff = takt % 14 < 5, true;
        if (oma->z == GZ::Ansage && oma->zahl == 5 && wach && laenge(d) < 4.5f && punkt(norm(d) * -1.f, oma->blick) > .85f) return e.weg = quer * (i % 2 ? 1.f : -1.f), true;
        return lauf(hin, .35f), true;
    }
    if (!g) return lauf(o, 2), true;
    // Von innen nach außen hauen
    const V2 aus = laenge(g->pos - o) > .5f ? norm(g->pos - o) : norm(g->pos - p.pos), d = g->pos - p.pos;
    const bool fern = p.held == Held::Magier || p.held == Held::Schuetze;
    const float reich = fern ? 5.f : 1.25f + g->dick;
    const bool gut = laenge(d) < reich && punkt(norm(d), aus) > (fern ? .45f + .3f * koennen : .25f);  // aus der Ferne quer geschossen, liefe sie nur zurück
    if (laenge(hier) > BS_R - (gut ? .8f : .8f + .7f * koennen)) return e.weg = norm(hier) * -1.f, true;
    if (gut) {
        e.ziel = norm(d);
        if (!fern) e.weg = norm(d) * .25f;
        if (wach) e.angriff = takt % 14 < 5;
        return true;
    }
    V2 hin = g->pos - aus * (fern ? 3.f : .8f + g->dick);
    if (punkt(norm(d), aus) < -.2f && laenge(d) < 2) {  // außen herum
        const V2 q{aus.z, -aus.x};
        hin = p.pos - aus * .8f + q * (punkt(q, p.pos - g->pos) >= 0 ? 1.2f : -1.2f);
    }
    return lauf(hin, .2f), true;
}
}  // namespace sim
