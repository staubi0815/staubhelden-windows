// Klapper, der Knochling: Sein Arm fliegt und kommt zurück, sein Kopf geht kegeln, und als Knochenhaufen lockt er alle an.
// Plan und Begründung: docs/KLAPPER.md
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
static int mal(float a) { return std::max(1, int(std::lround(a))); }
constexpr float KEGEL_TEMPO = 9.2f, ARM_TEMPO = 13.5f, ARM_HEIM = 16;
constexpr int BUH = 26;

int Welt::armeFrei(int i) const {
    int n = ARME;
    for (auto& s : gs) n -= s.lebt && s.art == GA::Arm && s.besitzer == i && !s.extra;
    return std::max(0, n);
}
void Welt::armWerfen(int i, bool voll) {
    auto& p = sp[i];
    const auto& h = w.held[int(p.held)];
    const bool werfer = ist(i, Held::Klapper, WERFER), schelm = ist(i, Held::Klapper, SCHELM);
    const float st = ladKraft(i), weit = (voll ? werfer ? w.k.arm_weit_voll : h.reichweite * 1.25f : h.reichweite) * (1 + ksWert(i, KS::Weit));
    const float tempo = ARM_TEMPO * (1 + ksWert(i, KS::Weit));  // weiter heißt auch schneller, sonst fehlt ihm der Arm länger
    const int dauer = int(weit / (tempo * DT));
    auto los = [&](V2 richtung) {
        schiesse(GA::Arm, p.pos + p.blick * .5f, richtung * tempo, dauer, voll ? mal(h.schaden * w.k.arm_kraft * st) : h.schaden, i, 99, El::Kein, voll);
        for (auto& s : gs)
            if (s.lebt && s.art == GA::Arm && s.besitzer == i && s.ttl == dauer) s.greift = voll && schelm;
    };
    if (voll && werfer) {  // beide Arme, leicht gespreizt
        const float c = kosinus(.2f), q = sinus(.2f);
        los({p.blick.x * c - p.blick.z * q, p.blick.x * q + p.blick.z * c}), los({p.blick.x * c + p.blick.z * q, -p.blick.x * q + p.blick.z * c});
    } else
        los(p.blick);
    melde(EA::KnWirft, p.pos, float(i), El::Kein, {voll ? 1.f : 0.f, 0});
}
// Ein Takt für einen fliegenden Arm. Falsch: Er ist wieder da
bool Welt::armFliegt(Geschoss& s) {
    const auto& p = sp[s.besitzer];
    if (!p.aktiv || p.z == SZ::Blase) return false;
    if (!s.heim) {
        const V2 q = s.pos + s.v * DT;
        if (--s.ttl > 0 && begehbar(q, -1)) {
            s.pos = q;
            return true;
        }
        s.heim = true, s.getroffen = 0, s.ttl = 150;
        melde(EA::KnWende, s.pos, float(s.besitzer));
        return true;
    }
    const V2 d = p.pos - s.pos;
    if (--s.ttl <= 0 || laenge(d) < .75f) {
        melde(EA::KnFaengt, p.pos, float(s.besitzer));
        return false;
    }
    s.v = norm(d) * ARM_HEIM * (1 + ksWert(s.besitzer, KS::Weit));
    s.pos = s.pos + s.v * DT;
    return true;
}
// Der Schelm holt sich den Ersten, den er erwischt
void Welt::armGreift(Geschoss& s, int g) {
    if (!s.greift || s.heim) return;
    s.heim = true, s.greift = false, s.ttl = 150, s.getroffen = ~0ull;
    if (!ge[g].lebt || schwer(ge[g].art) || steht(ge[g].art)) return;
    const V2 d = sp[s.besitzer].pos - ge[g].pos;
    ge[g].schub = norm(d) * std::min(26.f, laenge(d) * 6.2f);
    betaeube(g, 60), ge[g].haltVon = s.besitzer;
    melde(EA::KnHolt, ge[g].pos, float(s.besitzer));
}
void Welt::kegelStarten(int i, V2 weg, bool kurz) {
    auto& p = sp[i];
    if (p.fest > 0) losreissen(i, -1);  // der Kopf ist einfach weg
    p.z = SZ::Kegeln, p.t = 0, p.voll = false;
    p.kegel = kurz ? int(w.k.kegel_kurz) : int(w.k.kegel_dauer * (ist(i, Held::Klapper, KEGLER) ? 1.35f : 1.f));
    p.ziel = p.pos;  // hier wartet der Körper
    p.rolle = laenge(weg) > 0 ? norm(weg) : p.blick;
    p.gestossen = 0, p.umgeworfen = 0;
    melde(EA::KnKegelt, p.pos, float(i), El::Kein, {kurz ? 1.f : 0.f, 0});
}
void Welt::kegeln(int i, const Eingabe& e, bool schluss) {
    auto& p = sp[i];
    const auto& h = w.held[int(p.held)];
    p.schutz = std::max(p.schutz, 2);
    const bool kurz = p.kegel <= int(w.k.kegel_kurz);
    if (laenge(e.weg) > 0 && !kurz) p.rolle = norm(p.rolle + norm(e.weg) * .13f);
    const V2 s = p.rolle * (KEGEL_TEMPO * DT);
    if (!begehbar(p.pos + V2{s.x, 0} * 4, .3f)) p.rolle.x *= -1;
    if (!begehbar(p.pos + V2{0, s.z} * 4, .3f)) p.rolle.z *= -1;
    p.blick = p.rolle, p.schub = {};
    p.pos = p.pos + p.rolle * (KEGEL_TEMPO * DT);
    if (p.t % 36 == 0) p.gestossen = 0;
    const float st = ladKraft(i);
    if (kurz) ksQuelle = Quelle::A, ksVoll = true;  // der kurze kommt aus dem aufgeladenen Angriff, der lange ist die Spezialattacke
    for (int g = 0; g < MAX_GEGNER; g++) {
        if (!ge[g].lebt || ge[g].z == GZ::Entsteht || ge[g].flach || (p.gestossen >> g & 1) || abstand(ge[g], p.pos) > (kann(i, Kann::Weiter) ? 1.3f : .95f)) continue;
        p.gestossen |= 1ull << g;
        const V2 d = norm(ge[g].pos - p.pos);
        p.umgeworfen += !schwer(ge[g].art);  // der Boss zählt nicht immer wieder neu
        melde(EA::KnKegel, ge[g].pos, float(i), El::Kein, {float(p.umgeworfen), 0});
        schadeGegner(g, mal(h.spezialSchaden * st), d + p.rolle, 9, still(i), Ha::Nah);
        if (ge[g].lebt && !schwer(ge[g].art)) betaeube(g, 45), ge[g].haltVon = i;
        if (schwer(ge[g].art)) p.rolle = norm(p.rolle - d * (2 * std::max(0.f, punkt(p.rolle, d))));  // prallt ab
    }
    ksQuelle = Quelle::Raten, ksVoll = false;
    pfaehleTreffen(p.pos, .8f, i);
    if (p.t < p.kegel && !(schluss && p.t > 30)) return;
    p.bMerken = p.xMerken = 0;  // der Druck war fürs Aufhören
    p.z = SZ::Frei, p.t = 0, p.schutz = std::max(p.schutz, kurz ? 8 : 36), p.sprungPause = std::max(p.sprungPause, 8);
    melde(EA::KnZusammen, p.pos, float(i), El::Kein, p.ziel);
}
// Graben: R lässt ihn in der Erde verschwinden, woanders springt er heraus. Danach muss er verschnaufen, so lange ist R die normale Rolle
bool Welt::darfGraben(int i) const { return sp[i].grabPause == 0 && kannGraben(i) && unter(sp[i].pos, sp[i].y) < .05f; }
bool Welt::kannGraben(int i) const {  // die Pause gilt nur am Boden, kopfüber aus dem Doppelsprung geht es immer
    const auto& p = sp[i];
    return p.held == Held::Klapper && p.last < 0 && !p.stein && p.fest <= 0 && p.kraft != Kr::Riese && (spiel.art == SA::Keins || (spiel.art == SA::Jux && jux.art == JU_KRUEGE));
}
void Welt::eingraben(int i, V2 weg) {
    auto& p = sp[i];
    p.z = SZ::Rolle, p.t = 0, p.graebt = 1, p.y = p.vy = 0, p.luft = 0;
    p.rolle = laenge(weg) > 0 ? norm(weg) : p.blick;
    p.ladung = 0, p.voll = p.schlag = p.rennt = false;
    p.schutz = std::max(p.schutz, 3);
    melde(EA::KnGraebt, p.pos, float(i), El::Kein, {0, 0});
}
void Welt::graben(int i, const Eingabe& e) {
    auto& p = sp[i];
    p.graebt++;
    p.schutz = std::max(p.schutz, 3);
    p.schub = {};
    if (laenge(e.weg) > .2f) p.rolle = norm(p.rolle + norm(e.weg) * .3f);
    if (!p.halten) p.blick = p.rolle;
    if (p.graebt > 5) p.pos = p.pos + p.rolle * (w.k.grab_tempo * DT);  // erst eintauchen, dann los
    const bool will = p.merken > 0 || p.xMerken > 0 || p.yMerken > 0 || p.bMerken > 0 || p.hMerken > 0;  // jede andere Taste holt ihn sofort heraus und gilt dann
    if (p.graebt < int(w.k.grab_lang) && (will ? p.graebt < 8 : e.renn || p.graebt < int(w.k.grab_kurz))) return;
    p.graebt = 0, p.grabPause = int(w.k.grab_pause * (1 - .15f * float(ksStufe(i, KS::Wind))));
    melde(EA::KnGraebt, p.pos, float(i), El::Kein, {3, w.k.grab_radius});
    grabStoss(i, w.k.grab_radius, w.k.grab_schaden, 7);
    p.z = SZ::Frei, p.t = 0;  // der Satz aus der Erde ist nur im Bild, so geht jeder Druck gleich
    p.schutz = std::max(p.schutz, 16);
}
void Welt::grabStoss(int i, float r, float schaden, float wucht) {
    const V2 m = sp[i].pos;
    for (int g = 0; g < MAX_GEGNER; g++) {
        if (!ge[g].lebt || ge[g].z == GZ::Entsteht) continue;
        if (unten(ge[g]) && abstand(ge[g], m) < r + .4f) buddlerRaus(g, 140);  // unter der Erde trifft man sich
        if (abstand(ge[g], m) < r) schadeGegner(g, mal(schaden), ge[g].pos - m, wucht, i, Ha::Nah);
    }
    pfaehleTreffen(m, r, i);
}
float Welt::lockt(int i) const {  // so weit lockt der Knochenhaufen, 0: gar nicht
    if (sp[i].z != SZ::Haufen || sp[i].voll) return 0;
    return w.k.haufen_lockt * (ist(i, Held::Klapper, SCHELM) ? 1.5f : 1.f);
}
void Welt::haufen(int i, bool halten) {
    auto& p = sp[i];
    p.schutz = std::max(p.schutz, 2);
    if (p.voll) {  // setzt sich nach dem Umfallen selbst wieder zusammen
        if (p.t < 100) return;
        p.leben = std::max(p.leben, std::max(2, p.maxLeben / 3));
        p.voll = false, p.z = SZ::Frei, p.schutz = 70;
        melde(EA::KnSpringt, p.pos, float(i), El::Kein, {2, 0});
        return;
    }
    if (p.t % 24 == 12) melde(EA::KnKlappert, p.pos, float(i));
    if ((halten || p.t < 14) && p.t < int(w.k.haufen_dauer)) return;
    const bool schelm = ist(i, Held::Klapper, SCHELM);
    const float r = w.k.haufen_radius * (schelm ? 1.35f : 1.f);
    int n = 0;
    for (int g = 0; g < MAX_GEGNER; g++) {
        if (!ge[g].lebt || ge[g].z == GZ::Entsteht || abstand(ge[g], p.pos) > r) continue;
        n += !steht(ge[g].art);
        schadeGegner(g, int(w.k.haufen_schaden), ge[g].pos - p.pos, 9, i, Ha::Nah);
        if (schelm && ge[g].lebt) betaeube(g, int(w.k.buh_betaeubt)), ge[g].haltVon = i;
    }
    pfaehleTreffen(p.pos, r, i);
    if (n) gutschrift(i, 2 * std::min(n, 4));
    p.z = SZ::Frei, p.t = 0, p.schutz = std::max(p.schutz, 14), p.abwehrPause = abwehrZeit(i);
    melde(EA::KnSpringt, p.pos, r, El::Kein, {schelm ? 1.f : 0.f, float(i)});
}
// Einmal je Kampfplatz, auf Schwer einmal je Level, auf Hardcore nie: Statt in der Blase landet er auf einem Haufen und steht wieder auf
bool Welt::klapperFaellt(int i) {
    auto& p = sp[i];
    if (p.held != Held::Klapper || hart() || p.wiederAuf == kampfZahl + 1 || (stufe == Stufe::Schwer && level && p.wiederAuf) || (kampf < 0 && level)) return false;
    p.wiederAuf = kampfZahl + 1;
    p.leben = 1, p.z = SZ::Haufen, p.t = p.ladung = 0, p.voll = true, p.schutz = 2, p.schub = {};
    lastFaellt(i);
    melde(EA::KnFaellt, p.pos, float(i));
    return true;
}
}  // namespace sim
