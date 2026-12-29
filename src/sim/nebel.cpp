// 8-2 „Im Nebel". Bauplan in docs/LEVEL-8-2.md
// Irrlichter: drei Gassen, drei Sprüche, genau einer stimmt. Wer falsch abbiegt, den dreht der Nebel zurück an die Gabelung.
// Knotenschlange: Ihr Leib folgt genau der Spur des Kopfes. Kreuzt der Kopf den Leib, sitzt sie fest, und nur dann ist er richtig weich.
// Laterne im Nebel: Nebelgeister sind nur im Lichtkegel zu fassen. Einer leuchtet, die anderen hauen
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float PII = 3.14159265f, GASSE_ENDE = 4.5f, KN_DREH[STUFEN] = {3.f, 2.9f, 3.f, 3.1f}, KN_FLINK = 4.75f, BISS = 3.2f;
constexpr int KN_RUHE[STUFEN] = {230, 160, 120, 90}, KN_FEST[STUFEN] = {330, 270, 225, 185}, KN_JAGT = 420, ZUCKT = 10;
constexpr float NB_WEIT[STUFEN] = {9.5f, 8.8f, 8.2f, 7.6f}, NB_HALB[STUFEN] = {.66f, .56f, .5f, .44f}, NB_NAH = 1.7f, SPUKT = 1.9f;
constexpr int NB_BLITZ[STUFEN] = {200, 270, 330, 390}, NB_STARR = 120, NB_FERTIG = 200;
constexpr float NB_MEHR[STUFEN] = {.8f, 1.2f, 1.5f, 1.9f};
constexpr float NB_LAHM[STUFEN] = {.25f, .4f, .5f, .6f};  // so schnell sind sie im Licht noch
}  // namespace
// ---------- Irrlichter ----------
bool Irr::stimmt(int k, int weg) const {  // sagt Licht k die Wahrheit, wenn es in der Gasse weg weitergeht?
    const int w = wen[size_t(k)];
    switch (art[size_t(k)]) {
        case 0: return weg == k;
        case 1: return weg != k;
        case 2: return weg == w;
        case 3: return weg != w;
        default: return !stimmt(w, weg);  // „X flunkert". Davon gibt es höchstens einen, sonst drehte es sich im Kreis
    }
}
int Irr::loesung() const {  // die Gasse, bei der genau eins die Wahrheit sagt. -1: keine oder mehrere
    int l = -1;
    for (int a = 0; a < 3; a++)
        if (stimmt(0, a) + stimmt(1, a) + stimmt(2, a) == 1) {
            if (l >= 0) return -1;
            l = a;
        }
    return l;
}
void Welt::irrWuerfeln(size_t k) {
    auto& s = irr[k];
    const int soll = int(zufall.n() % 3), klug = stufe >= Stufe::Schwer;
    for (int n = 0; n < 5000; n++) {
        const int fl = klug ? int(zufall.n() % 3) : -1;
        for (int i = 0; i < 3; i++) s.art[size_t(i)] = i == fl ? 4 : int(zufall.n() % 4), s.wen[size_t(i)] = (i + 1 + int(zufall.n() % 2)) % 3;
        if (s.loesung() == soll) break;
    }
    s.richtig = s.loesung(), s.aus = {};
    for (auto& q : plan.weg)  // der Führungspfeil zeigt danach durch die richtige Gasse
        if (q.x >= plan.gabel[k].a && q.x <= plan.gabel[k].b) q.z = plan.gabel[k].z[size_t(s.richtig)];
}
int Welt::irrGasse(size_t k, V2 p) const {
    const auto& g = plan.gabel[k];
    for (int l = 0; l < 3; l++)
        if (p.x > g.a && p.x < g.b && std::fabs(p.z - g.z[size_t(l)]) < GASSE_HALB + .3f) return l;
    return -1;
}
int Welt::irrVor() const {  // vor welcher ungelösten Gabelung steht gerade jemand
    if (kampf >= 0) return -1;
    for (size_t k = 0; k < irr.size(); k++)
        for (auto& p : sp)
            if (p.aktiv && !irr[k].geloest && p.pos.x > plan.gabel[k].a - 11 && p.pos.x < plan.gabel[k].b) return int(k);
    return -1;
}
void Welt::irrTakt() {
    for (size_t k = 0; k < irr.size() && kampf < 0; k++) {
        auto& s = irr[k];
        const auto& g = plan.gabel[k];
        if (s.geloest) s.geloest++;
        s.t++;
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!p.aktiv) continue;
            if (!s.nah && p.pos.x > g.a - 9) s.nah = true, s.t = 0, melde(EA::IrrNah, {g.a, g.z[1]}, float(k));
            if (hopser.fliegt[size_t(i)]) continue;
            const int l = irrGasse(k, p.pos);
            if (l < 0 || s.geloest) continue;  // danach lichtet sich der Nebel, alle drei sind frei
            if (l == s.richtig) {
                if (p.pos.x < g.b - GASSE_ENDE || p.z == SZ::Blase) continue;
                s.geloest = 1, s.wer = i;
                s.aus = {};
                teamPunkte += 2, gutschrift(i, 6);
                if (!s.versuch) diaLegen(p.pos, Dia::Gruen);
                melde(EA::IrrRichtig, {g.b - 1, g.z[size_t(l)]}, float(l), El::Kein, {float(i), float(s.versuch)});
                continue;
            }
            if (s.aus[size_t(l)] && p.pos.x < g.a + 2.4f && p.pos.x > g.a + .3f) {  // hier leuchtet nichts mehr, der Nebel schiebt ihn hinaus
                p.pos.x = std::max(g.a + .3f, p.pos.x - .15f);
                continue;
            }
            if (p.pos.x < g.b - GASSE_ENDE || p.z == SZ::Blase) continue;
            for (int j = 0; j < MAX_SPIELER; j++) {  // alle miteinander zurück: Wer noch unterwegs ist, soll nicht nach den neuen Sprüchen beurteilt werden
                auto& q = sp[size_t(j)];
                const int m = irrGasse(k, q.pos);
                if (!q.aktiv || q.z == SZ::Blase || hopser.fliegt[size_t(j)] || m < 0 || (m != l && stufe < Stufe::Schwer)) continue;
                const V2 von = q.pos;
                auftauchen(j, V2{g.a - 3.5f, g.z[1] + (float(j) - 1.5f) * 1.2f}, false);
                melde(EA::IrrFalsch, von, float(m), El::Kein, {float(j), float(k)});
            }
            s.versuch += mitgemacht(), s.seit = takt;
            if (stufe >= Stufe::Schwer) irrWuerfeln(k), s.t = 0;
            else s.aus[size_t(l)] = true;
        }
    }
}
// Computerfreunde: Mit einem Menschen dabei nehmen sie seine Gasse. Allein raten sie, die Guten lesen die Sprüche
bool Welt::irrWeg(int i, V2 nach, Eingabe& e) const {
    if (kampf >= 0) return false;
    const auto& p = sp[size_t(i)];
    for (size_t k = 0; k < irr.size(); k++) {
        const auto& g = plan.gabel[k];
        const auto& s = irr[k];
        const bool zurueck = nach.x < p.pos.x;
        if (hopser.fliegt[size_t(i)]) return true;
        if (zurueck ? p.pos.x < g.a || nach.x > g.b : p.pos.x > g.b || nach.x < g.a + .5f) continue;
        const int hier = irrGasse(k, p.pos), dort = irrGasse(k, nach);
        int l = s.richtig;
        if (!s.geloest) {
            const uint32_t h = (uint32_t(takt / 900 + s.versuch * 7 + int(k) * 31) * 2654435761u) >> 16;
            l = dort >= 0 ? dort : hier >= 0 ? hier : h % 100 < 60 ? s.richtig : int(h / 100 % 3);
            while (s.aus[size_t(l)]) l = (l + 1) % 3;
            if (dort < 0 && !zurueck)  // steht ein anderer schon in einer Gasse, geht es ihm nach
                for (int o = 0; o < MAX_SPIELER; o++)
                    if (o != i && sp[size_t(o)].aktiv && (!sp[size_t(o)].computer || o < i))
                        if (const int q = irrGasse(k, sp[size_t(o)].pos); q >= 0 && !s.aus[size_t(q)] && !hopser.fliegt[size_t(o)]) l = q;
        }
        if (s.geloest) l = hier >= 0 ? hier : dort >= 0 ? dort : l;
        const float z = g.z[size_t(l)];
        if (hier >= 0 && hier != l) return e.weg = {-1, 0}, true;
        const float tor = zurueck ? g.b + 1.2f : g.a - 1.2f;
        if (hier < 0 && std::fabs(p.pos.z - z) > .7f) return e.weg = norm(V2{tor, z} - p.pos), true;
        if (dort == l && std::fabs(nach.x - p.pos.x) < 1.5f) return false;
        e.weg = norm(V2{zurueck ? -2.f : 2.f, std::clamp(z - p.pos.z, -1.f, 1.f)});
        return true;
    }
    return false;
}
// ---------- Knotenschlange ----------
// zahl: 0 jagt, 1 beißt zu, 2 verknotet
bool knotenFest(const Gegner& g) { return g.lebt && g.art == Art::Knoten && g.zahl == 2 && (g.z == GZ::Pause || g.z == GZ::Betaeubt); }
float knotenHaelt(const Gegner& g) { return knotenFest(g) ? 2.1f : .3f; }
KnLeib* Welt::knLeib(int g) {
    for (auto& l : leib)
        if (l.wer == g) return &l;
    return nullptr;
}
const KnLeib* Welt::knLeib(int g) const { return const_cast<Welt*>(this)->knLeib(g); }
void Welt::knoten(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    auto* l = knLeib(i);
    if (!l) return;
    if (g.zahl == 2) {
        l->ruht = 100, l->frei = false, l->wut = std::min(l->wut + 1, 3), g.frist = 0;
        melde(EA::KnLos, g.pos, float(i));
    }
    g.zahl = 0;
    const bool gilt = g.jagt >= 0 && sp[size_t(g.jagt)].aktiv && sp[size_t(g.jagt)].z != SZ::Blase && !versteckt(g.jagt);
    if (!gilt || ++l->jagt > KN_JAGT) {
        if (g.jagt != ziel) melde(EA::KnJagt, g.pos, float(ziel), El::Kein, {float(i), 0});
        g.jagt = ziel, l->jagt = 0;
    }
    const V2 dort = sp[size_t(g.jagt)].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    weit = laenge(dort - g.pos);
    const float dreh = arctan2(g.blick.x * d.z - g.blick.z * d.x, punkt(g.blick, d)), darf = KN_DREH[int(stufe)] * (1 + .06f * float(l->wut)) * DT;
    g.blick = norm(dreht(g.blick, std::clamp(dreh, -darf, darf)));
    if (++g.frist > KN_RUHE[int(stufe)] && weit < w.gegner[size_t(g.art)].reichweite && punkt(g.blick, d) > .88f && darfAngreifen()) {
        g.frist = 0, g.z = GZ::Ansage, g.t = 0, g.zahl = 1, g.dauer = std::max(34, ansagezeit(w.gegner[size_t(g.art)].ansage)), g.blick = d, g.von = g.pos;
        gefahr(GF::Bahn, g.pos + d * .5f, g.pos + d * (BISS + .7f), 0, .6f, g.dauer, 4, w.gegner[size_t(g.art)].schaden, i);
        return void(melde(EA::KnZischt, g.pos, float(i)));
    }
    if (weit > .9f) g.pos = g.pos + g.blick * (std::min(KN_FLINK, std::max(3.7f, lauftempo(g)) * (1 + .06f * float(l->wut))) * DT);
}
void Welt::knotenSagtAn(int i) {
    auto& g = ge[size_t(i)];
    if (g.t < g.dauer) return;
    if (g.t == g.dauer) melde(EA::KnBeisst, g.pos, float(i));
    g.pos = g.pos + g.blick * (BISS / float(ZUCKT));
    imFeld(g.pos, .5f);
    if (g.t >= g.dauer + ZUCKT) g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[size_t(g.art)].pause, g.zahl = 0;
}
void Welt::knotenTakt() {
    for (auto& l : leib)
        if (l.wer >= 0 && (!ge[size_t(l.wer)].lebt || ge[size_t(l.wer)].art != Art::Knoten)) l = KnLeib{};
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = ge[size_t(i)];
        if (!g.lebt || g.art != Art::Knoten) continue;
        auto* l = knLeib(i);
        if (!l) {  // schlängelt sich vom Rand herein
            for (auto& q : leib)
                if (q.wer < 0) {
                    l = &q;
                    break;
                }
            if (!l) continue;
            const V2 raus = norm(g.pos - feldMitte() + V2{.01f, 0});
            *l = KnLeib{}, l->wer = i, g.blick = raus * -1.f;
            for (size_t k = 0; k < l->spur.size(); k++) l->spur[k] = g.pos + raus * (float(k) * KN_SCHRITT);
        }
        for (int n = 0; n < 6 && laenge(g.pos - l->spur[0]) >= KN_SCHRITT; n++) {
            for (size_t k = l->spur.size() - 1; k > 0; k--) l->spur[k] = l->spur[k - 1];
            l->spur[0] = l->spur[1] + norm(g.pos - l->spur[1]) * KN_SCHRITT;
        }
        l->ruht = std::max(0, l->ruht - 1);
        bool quer = false;  // liegt der Kopf auf dem eigenen Leib?
        for (size_t k = KN_HALS; k < l->spur.size(); k++) quer |= laenge(l->spur[k] - g.pos) < .72f;
        if (!quer) l->frei = true;
        if (quer && l->frei && !l->ruht && g.zahl != 2 && g.eis <= 0 && (g.z == GZ::Laeuft || (g.z == GZ::Ansage && g.t > g.dauer))) {
            for (auto& f : gf)
                if (f.lebt && f.von == i) f.lebt = false;
            g.z = GZ::Pause, g.t = 0, g.dauer = KN_FEST[int(stufe)], g.zahl = 2, g.schub = {}, l->knoten = g.pos, l->mal++;
            if (g.jagt >= 0) gutschrift(g.jagt, 6);
            melde(EA::KnKnoten, g.pos, float(g.jagt), El::Kein, {float(i), 0});
        }
        if (knotenFest(g)) g.schub = {}, g.pos = l->knoten;
        else if (g.zahl == 2 && g.z != GZ::Laeuft) g.zahl = 0;
        for (int s = 0; s < MAX_SPIELER; s++) {  // der Leib ist im Weg, drüberspringen geht
            auto& p = sp[size_t(s)];
            if (!p.aktiv || p.z == SZ::Blase || p.y > .4f || p.z == SZ::Luft || p.z == SZ::Rolle || g.z == GZ::Entsteht) continue;
            const V2 da = p.pos;
            for (size_t k = 3; k < l->spur.size(); k++) {
                const V2 d = p.pos - l->spur[k];
                if (const float q = laenge(d); q < KN_DICK) p.pos = p.pos + (q > .02f ? norm(d) : V2{0, 1}) * std::min(.1f, KN_DICK - q);
            }
            if (const V2 weg = p.pos - da; laenge(weg) > .15f) p.pos = da + norm(weg) * .15f;  // wer mitten in den Schlingen landet, wird hinausgeschoben, nicht hinausgeworfen
            imFeld(p.pos, .5f);
        }
    }
}
// Wen sie jagt, der läuft um ihren Leib herum. Ein Freund, der im Weg steht, springt beiseite
bool Welt::knotenComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (kampf < 0 || p.z == SZ::Blase || p.fest > 0) return false;
    for (auto& l : leib) {
        if (l.wer < 0) continue;
        const auto& g = ge[size_t(l.wer)];
        if (g.jagt != i || knotenFest(g) || g.z == GZ::Entsteht || g.eis > 0 || laenge(g.pos - p.pos) > 11) continue;
        if ((takt / 150 * 37 + i * 61) % 100 >= int(45 + 50 * koennen)) continue;
        V2 m{};
        for (size_t k = 4; k < 28; k++) m = m + l.spur[k] * (1.f / 24);
        const V2 r = p.pos - m, ab = laenge(r) > .1f ? norm(r) : V2{0, 1};
        V2 t{ab.z, -ab.x};
        if (punkt(t, p.pos - g.pos) < 0) t = t * -1.f;
        e = Eingabe{}, e.weg = norm(t + ab * std::clamp((1.9f - laenge(r)) * .7f, -.9f, .9f));
        if (V2 q = p.pos + e.weg * 1.2f; !begehbar(q, .5f)) imFeld(q, 1.2f), e.weg = norm(q - p.pos + t * .4f);
        return true;
    }
    return false;
}
void Welt::knotenHopp(int i, Eingabe& e) const {  // liegt ihr Leib vor den Füßen, hüpft er hinüber
    const auto& p = sp[size_t(i)];
    if (p.z != SZ::Frei || laenge(e.weg) < .3f) return;
    for (auto& l : leib)
        for (size_t k = 3; l.wer >= 0 && k < l.spur.size(); k += 2)
            if (const V2 d = l.spur[k] - p.pos; laenge(d) < KN_DICK + .45f && punkt(norm(d), norm(e.weg)) > .5f) return void(e.hoch = !p.vorher.hoch);
}
// ---------- Laterne im Nebel ----------
bool Welt::nbLaeuft() const { return spiel.art == SA::Laterne && kampf >= 0; }
float Welt::nbWeit() const { return NB_WEIT[int(stufe)]; }
float Welt::nbHalb() const { return NB_HALB[int(stufe)]; }
int Welt::nbMunter() const {  // so viele tun gerade etwas
    int n = 0;
    for (auto& p : sp) n += p.aktiv && p.z != SZ::Blase && takt - p.regt < 8 * TAKT;
    return n;
}
bool Welt::nbTraeumt() const { return nb.wer >= 0 && takt - sp[size_t(nb.wer)].regt > 5 * TAKT; }
float Welt::nbGlut() const { return nbMunter() < 2 ? 5.2f : 2.8f; }  // steht sie am Boden, leuchtet sie rundherum. Hilft keiner mit, reicht das zum Hauen
bool Welt::nbHell(V2 q, float dick) const {
    if (nb.wer < 0) return laenge(q - nb.ort) < nbGlut() + dick;
    const auto& p = sp[size_t(nb.wer)];
    const V2 d = q - p.pos;
    const float l = laenge(d);
    if (l < NB_NAH + dick) return true;
    return l < nbWeit() + dick && arccos(std::clamp(punkt(norm(d), p.blick), -1.f, 1.f)) < nbHalb() + dick / l;
}
int Welt::nbBereit() const { return NB_BLITZ[int(stufe)]; }
void Welt::nbStarten() {
    const int fort = nb.gesehen;
    nb = Nebellampe{};
    nb.gesehen = fort;
    nb.ort = feldMitte() + V2{0, 1};
    hopser.fliegt.fill(0);
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++)  // jeder an seinem Platz rund um die Laterne, nicht alle auf einem Haufen
        if (sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase) {
            const float a = (float(nr++) - float(spielerzahl() - 1) / 2) * 1.5708f;
            if (const V2 hin = nb.ort + V2{sinus(a), kosinus(a)} * 2.6f; laenge(sp[size_t(i)].pos - hin) > 1) auftauchen(i, hin, false);
        }
    spiel.runde = std::min(haltepunkt, 2) + 1;
    nbRunde();
}
void Welt::nbRunde() {
    auto& s = nb;
    const int n = spielerzahl();
    s.t = s.da = 0, s.neu = 90, s.muhme = -1, s.stand = 0;
    s.soll = int(std::lround(float(spiel.runde == 1 ? 2 + 2 * n : spiel.runde == 2 ? 3 + 3 * n : 2 * n) * NB_MEHR[int(stufe)]));
    melde(EA::NbRunde, feldMitte(), float(spiel.runde));
}
int Welt::nbGeist(V2 o, bool gross) {
    const int k = erzeuge(Art::Nebelgeist, o);
    if (k < 0) return -1;
    auto& g = ge[size_t(k)];
    if (gross) g.gross = true, g.mal = 2.f, g.dick = .7f, g.leben = g.maxLeben = int(std::lround(float(g.maxLeben) * (2.2f + 1.5f * float(spielerzahl()))));
    melde(EA::NbKommt, g.pos, gross ? 1.f : 0.f);
    return k;
}
V2 Welt::nbDunkel(int nr) {  // am Rand, wo gerade kein Licht hinfällt
    const V2 o = feldMitte();
    V2 q{};
    for (int n = 0; n < 12; n++) {
        const float w = nr >= 0 && !n ? float(nr % 2) * PII + zufall.f(-.5f, .5f) : zufall.f(0, 2 * PII);
        q = o + V2{kosinus(w) * 11.5f, sinus(w) * 7.4f};
        bool gut = !nbHell(q, .8f);
        for (auto& p : sp) gut &= !p.aktiv || laenge(p.pos - q) > 4.5f;
        if (gut) break;
    }
    return q;
}
void Welt::nebelgeist(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    if (nb.wer >= 0 && nb.wer != ziel && laenge(sp[size_t(nb.wer)].pos - g.pos) < weit + 2.5f) ziel = nb.wer, weit = laenge(sp[size_t(nb.wer)].pos - g.pos);  // das Licht stört sie
    const bool hell = nebelFest(g);
    const V2 d = norm(sp[size_t(ziel)].pos - g.pos), quer{d.z, -d.x};
    g.blick = norm(g.blick + d * .12f);
    const float reich = a.reichweite + g.dick;
    if (weit < reich) {
        if (++g.frist > 24 && darfAngreifen()) g.frist = 0, g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(36, ansagezeit(a.ansage)), melde(EA::NbHolt, g.pos, float(i));
        return;
    }
    V2 geht = d + quer * (hell ? 0.f : .7f * sinus(float(g.t) * .035f + float(i)));
    if (!hell && nb.wer >= 0 && stufe > Stufe::Leicht) {  // sie schleichen um den Lichtkegel herum und kommen von der Seite
        const V2 b = sp[size_t(nb.wer)].blick, l = g.pos - sp[size_t(nb.wer)].pos;
        if (laenge(l) < nbWeit() + 3 && laenge(l) > 2.5f && arccos(std::clamp(punkt(norm(l), b), -1.f, 1.f)) < nbHalb() + .35f) geht = d * .35f + V2{-b.z, b.x} * (punkt({-b.z, b.x}, l) >= 0 ? 1.f : -1.f);
    }
    g.pos = g.pos + norm(geht) * (lauftempo(g) * (hell ? NB_LAHM[int(stufe)] : g.gross ? .8f : 1.f) * DT);
}
void Welt::nebelSagtAn(int i) {
    auto& g = ge[size_t(i)];
    if (g.t < g.dauer) return;
    int traf = 0;
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& p = sp[size_t(k)];
        if (!p.aktiv || p.z == SZ::Blase || laenge(p.pos - g.pos) >= SPUKT + g.dick || p.y >= 1.2f) continue;
        const int vor = p.leben;
        schadeSpieler(k, w.gegner[size_t(g.art)].schaden, g.pos, i);
        traf += p.leben < vor || p.z == SZ::Blase;
    }
    melde(EA::NbBuh, g.pos, float(i), El::Kein, {float(traf), 0});
    if (g.z == GZ::Betaeubt) return;  // am Schild abgeprallt
    g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[size_t(g.art)].pause;
    g.schub = g.blick * -9.f;
}
bool Welt::nbSpiel() {
    auto& s = nb;
    const int st = int(stufe), n = spielerzahl(), r = spiel.runde;
    s.t++;
    s.blitz = std::max(0, s.blitz - 1), s.leuchtet = std::max(0, s.leuchtet - 1);
    if (s.wer >= 0) {
        auto& p = sp[size_t(s.wer)];
        s.ort = p.pos;
        if (!p.aktiv || p.z == SZ::Blase) melde(EA::NbAb, s.ort, float(s.wer)), s.wer = -1, imFeld(s.ort, 1.5f);
    }
    if (s.fertig) return ++s.fertig < NB_FERTIG;
    int da = 0;
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = ge[size_t(i)];
        if (!g.lebt || g.art != Art::Nebelgeist) continue;
        da++;
        if (nbHell(g.pos, g.dick)) {
            if (g.zahl == NEBEL_FEST - 1) melde(EA::NbDa, g.pos, float(i));
            g.zahl = std::min(g.zahl + 1, 30);
        } else if (g.z != GZ::Betaeubt)
            g.zahl = std::max(0, std::min(g.zahl, 16) - 1);
        if (!g.gross) continue;
        s.muhme = i;
        const int stand = std::min(2, 3 - (3 * g.leben + g.maxLeben - 1) / g.maxLeben);  // nach jedem Drittel huscht sie weg
        if (stand > s.stand) {
            s.stand = stand;
            const V2 alt = g.pos;
            g.pos = nbDunkel(-1), g.zahl = 0, g.z = GZ::Laeuft, g.t = 0, g.frist = -60, g.schub = {}, g.eis = g.netz = 0;
            for (auto& f : gf)
                if (f.lebt && f.von == i) f.lebt = false;
            melde(EA::NbHusch, alt, float(i), El::Kein, g.pos);
        }
    }
    if (!s.begonnen) {  // erst nimmt jemand die Laterne
        if (s.wer < 0 && s.t < 8 * TAKT) return true;
        s.begonnen = true, s.neu = 60;
    }
    if (r == 3 && s.muhme < 0) s.muhme = nbGeist(nbDunkel(-1), true), s.neu = 260;
    const bool muhme = s.muhme >= 0 && ge[size_t(s.muhme)].lebt && ge[size_t(s.muhme)].gross;  // erst danach fragen, sonst wäre die Runde schon gewonnen
    const int zugleich = r == 3 ? 1 + (n + st) / 2 : 1 + n + st;
    if (s.da < s.soll && da < zugleich + (r == 3) && --s.neu <= 0 && (r < 3 || muhme)) {
        nbGeist(nbDunkel(r == 2 ? s.da : -1), false), s.da++;
        if (r == 2 && s.da < s.soll && da + 1 < zugleich) nbGeist(nbDunkel(s.da), false), s.da++;
        s.neu = (r == 1 ? 80 : r == 2 ? 110 : 190) * (6 - st) / 6;
    }
    if (r < 3 ? s.da < s.soll || da : muhme || da || s.t < 10) return true;
    for (auto& p : sp)
        if (p.aktiv && p.z != SZ::Blase) p.leben = std::min(p.maxLeben, p.leben + 2);
    if (letzteRunde(3)) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) gutschrift(i, 6);
        teamPunkte += 2 * anteil(Art::Knochling);
        s.fertig = 1;
        return melde(EA::NbFertig, feldMitte()), true;
    }
    haltepunkt = spiel.runde++;
    nbRunde();
    return true;
}
// Wer leuchtet, hat keine Hand frei: A blitzt, Y stellt sie ab, ZL bleibt stehen und dreht sich nur
bool Welt::nbHeld(int i, Eingabe& e, bool neuA, bool neuS, bool neuY) {
    auto& s = nb;
    auto& p = sp[size_t(i)];
    if (!nbLaeuft() || p.z == SZ::Blase) return false;
    if (s.wer != i) {
        const bool frei = s.wer < 0 || sp[size_t(s.wer)].computer || nbTraeumt();
        if (const float d = laenge(p.pos - s.ort); neuY && !s.fertig && p.z == SZ::Frei && p.last < 0 && blaseBei(i) < 0 && (frei ? d > NB_NIMMT && d < NB_NIMMT + 1.8f : d < NB_NIMMT))
            return melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(frei ? WK_NAEHER : WK_LATERNE), 0}), true;
        if (!neuY || !frei || s.fertig || p.z != SZ::Frei || p.last >= 0 || p.fest > 0 || laenge(p.pos - s.ort) > NB_NIMMT || blaseBei(i) >= 0) return false;
        s.wer = i, s.ort = p.pos, p.ladung = 0, s.hatT = 0;
        gutschrift(i, 2);
        melde(EA::NbHat, p.pos, float(i));
        return true;
    }
    s.hatT++;
    if (neuY && s.hatT > 15 && blaseBei(i) < 0) {
        s.wer = -1, s.ort = p.pos + p.blick * .8f;
        imFeld(s.ort, 1.5f);
        melde(EA::NbAb, s.ort, float(i));
        return true;
    }
    if (e.abwehr && laenge(e.weg) > .2f) p.blick = drehe(p.blick, e.weg, .22f, .16f), e.weg = {};
    if (!neuA && !neuS) return true;
    if (s.blitz) return melde(EA::NbLeer, p.pos, float(i)), true;
    s.blitz = nbBereit(), s.leuchtet = 26;
    int traf = 0;
    for (int k = 0; k < MAX_GEGNER; k++) {
        auto& g = ge[size_t(k)];
        if (!g.lebt || g.art != Art::Nebelgeist || g.z == GZ::Entsteht || !nbHell(g.pos, g.dick)) continue;
        g.zahl = 30, traf++;
        betaeube(k, g.gross ? NB_STARR / 2 : NB_STARR);
    }
    gutschrift(i, traf);
    melde(EA::NbBlitz, p.pos, float(i), El::Kein, {float(traf), 0});
    return true;
}
bool Welt::nbComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = nb;
    const auto& p = sp[size_t(i)];
    if (!nbLaeuft() || p.z == SZ::Blase || p.fest > 0 || wellenPause > 0) return false;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - p.pos;
        if (laenge(d) > reicht) e.weg = norm(d) * std::min(1.f, .3f + laenge(d) * .5f);
        return laenge(d) <= reicht;
    };
    if (s.fertig) return e = Eingabe{}, true;
    const uint32_t h = (uint32_t(takt / 70 * 31 + i * 977) * 2654435761u) >> 16;
    const bool wach = int(h % 100) < 40 + int(60 * koennen);
    const bool allein = nbMunter() < 2;
    if (s.wer < 0 || (s.wer != i && nbTraeumt())) {
        if (allein && s.wer < 0) return false;  // allein haut er rund um die Laterne
        bool ich = true;
        for (int k = 0; k < MAX_SPIELER; k++) {
            const auto& q = sp[size_t(k)];
            if (k == i || !q.aktiv || q.z == SZ::Blase || takt - q.regt > 5 * TAKT) continue;
            if (!q.computer) ich &= s.t > 240;
            else ich &= laenge(p.pos - s.ort) + (i < k ? 0.f : .01f) <= laenge(q.pos - s.ort);
        }
        if (!ich) return false;
        e = Eingabe{};
        if (lauf(s.ort, NB_NIMMT - .5f)) e.sprung = !p.vorher.sprung;
        return true;
    }
    if (s.wer == i) {
        const Gegner* g = nullptr;
        float nah = 1e9f;
        int im = 0;
        for (auto& q : ge) {
            if (!q.lebt || q.art != Art::Nebelgeist || q.z == GZ::Entsteht) continue;
            im += nebelFest(q) && q.z != GZ::Betaeubt && nbHell(q.pos, q.dick);
            float l = laenge(q.pos - p.pos) * .6f;
            for (int k = 0; k < MAX_SPIELER; k++)
                if (k != i && sp[size_t(k)].aktiv) l = std::min(l, laenge(q.pos - sp[size_t(k)].pos));
            if (nebelFest(q)) l -= 1.5f;  // nicht dauernd hin und her
            if (l < nah) nah = l, g = &q;
        }
        e = Eingabe{};
        if (rettbar(i) >= 0) return e.sprung = p.rettet >= 0 || takt % 8 < 4, true;  // mit der Laterne in der Hand befreien
        if (allein && s.hatT > 40) return e.sprung = !p.vorher.sprung, true;
        if (!g) return lauf(feldMitte(), 2.5f), true;
        const V2 d = g->pos - p.pos;
        const float l = laenge(d);
        e.ziel = drehe(p.blick, dreht(norm(d), (float(h % 200) / 100 - 1) * (1.1f - koennen) * .5f), .5f, .12f);  // er schwenkt die Laterne in Ruhe, statt zwischen zwei Geistern hin und her zu springen
        if (l > nbWeit() - 2.5f) e.weg = norm(d);
        else if (l < 3) e.weg = norm(norm(d) * -1.f + norm(feldMitte() - p.pos) * .6f) * .8f;
        if (!s.blitz && wach && (im > 1 || (im && l < 3.2f))) e.angriff = !p.vorher.angriff;
        return true;
    }
    for (auto& g : ge)
        if (g.lebt && g.art == Art::Nebelgeist && nebelFest(g) && laenge(g.pos - p.pos) < 12) return false;  // draufhauen kann er schon
    const auto& t = sp[size_t(s.wer)];
    const V2 b = t.blick, quer{b.z, -b.x};
    e = Eingabe{};
    V2 hin = t.pos + b * (i / 2 ? .9f : 2.4f) + quer * ((i % 2 ? 1.f : -1.f) * (i / 2 ? 2.4f : 1.5f));  // jeder an seiner Ecke des Lichts
    imFeld(hin, 1);
    return lauf(hin, .7f), true;
}
}  // namespace sim
