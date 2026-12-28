// 4-4 „Suppe kochen": In der Mitte steht der große Kessel, über ihm zeigen Bilder, was hineinmuss. Mit Y vom Regal nehmen, hintragen
// oder mit A werfen, auch einem Freund zu. Falsches spuckt der Kessel wieder aus. Der Kürbis ist schwer: Fasst einer mit an, geht es
// flott. Ab der zweiten Suppe kocht der Kessel über, wenn niemand rührt (A am Kessel), und eine Küchenmaus stibitzt Zutaten. In der
// dritten rollen die Regale auf andere Plätze, in der vierten kommt beides zusammen. Ist alles drin, rühren alle zusammen um. Weh tut hier nichts
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float KOCHT[STUFEN] = {.00055f, .0009f, .0012f, .0015f}, MAUS_TEMPO[STUFEN] = {2.6f, 3.3f, 3.8f, 4.3f};
constexpr float JE_ZUTAT[STUFEN] = {0, 9.5f, 7, 5.2f};  // Sekunden Frist je Zutat für einen allein, auf Leicht keine
constexpr int MAUSZEIT[STUFEN] = {16 * TAKT, 11 * TAKT, 9 * TAKT, 7 * TAKT}, FERTIG = 190, PAUSE = 130, ROLLT = 70, ROLLZEIT = 9 * TAKT, KUERBIS = SU_ARTEN - 1;
constexpr float NAH = 2.1f, WURF_WEIT = 7.5f;
static const V2 PLATZ[SU_ARTEN] = {{-10.2f, 3.6f}, {-10.2f, -2.6f}, {-5.2f, -6.4f}, {5.2f, -6.4f}, {10.2f, -2.6f}, {10.2f, 3.6f}};
static const V2 MAUSLOCH[2] = {{-10.8f, 7}, {10.8f, 7}};
bool Welt::suLaeuft() const { return spiel.art == SA::Suppe && kampf >= 0 && !gewonnen; }
V2 Welt::suRegal(int art) const {
    const auto& s = suppe;
    const V2 a = PLATZ[s.vorher[size_t(art)]], b = PLATZ[s.platz[size_t(art)]];
    if (s.faehrt <= 0) return feldMitte() + b;
    const float u = 1 - float(s.faehrt) / ROLLT, w3 = u * u * (3 - 2 * u);
    const V2 d = b - a, quer = laenge(d) > .1f ? norm(V2{-d.z, d.x}) : V2{};  // zwei fahren aneinander vorbei
    return feldMitte() + a + d * w3 + quer * (sinus(u * 3.14159265f) * 1.1f);
}
int Welt::suFehlt(int art) const {
    int n = 0;
    for (size_t k = 0; k < suppe.soll.size(); k++) n += suppe.soll[k] == art && !suppe.drin[k];
    return n;
}
int Welt::suHiebe() const { return 5 + 4 * spielerzahl() + 2 * spiel.runde; }
int Welt::suZeit() const {
    if (frist()) return 0;
    const auto& s = suppe;
    const float je = JE_ZUTAT[int(stufe)] / (.55f + .45f * float(spielerzahl()));
    return int((12 + je * float(s.soll.size())) * TAKT * (1 + .3f * float(std::min(s.versuch, 5)) + (helfer ? .3f : 0))) * (JE_ZUTAT[int(stufe)] > 0);
}
int Welt::suRegalBei(int i) const {
    if (!suLaeuft() || suppe.alles || suppe.fertig || suppe.pause || suppe.traegt[size_t(i)] >= 0) return -1;
    int b = -1;
    float nah = NAH;
    for (int k = 0; k < SU_ARTEN; k++)
        if (const float d = laenge(suRegal(k) - sp[i].pos) - .5f; d < nah) nah = d, b = k;
    return b;
}
int Welt::suBodenBei(int i) const {
    if (!suLaeuft() || suppe.fertig || suppe.traegt[size_t(i)] >= 0) return -1;
    int b = -1;
    float nah = NAH;
    bool gut = false;  // was noch hineinmuss, geht vor. Sonst greift man vor dem Regal immer wieder das Falsche vom Boden
    for (size_t k = 0; k < suppe.zutat.size(); k++) {
        const float d = laenge(feldMitte() + suppe.zutat[k].o - sp[i].pos);
        const bool passt = suFehlt(suppe.zutat[k].art) > 0;
        if (suppe.zutat[k].z == 0 && d < NAH && (passt > gut || (passt == gut && d < nah))) nah = d, b = int(k), gut = passt;
    }
    if (b >= 0 && !gut)
        if (const int r = suRegalBei(i); r >= 0 && suFehlt(r) > 0) return -1;
    return b;
}
bool Welt::suHilft(int i) const {
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != i && sp[k].aktiv && sp[k].z != SZ::Blase && suppe.traegt[size_t(k)] < 0 && laenge(sp[k].pos - sp[i].pos) < 1.9f) return true;
    return false;
}
float Welt::suTempo(int i) const {
    if (teLaeuft()) return 1 - .09f * float(teller.traegt[size_t(i)]);
    if (!suLaeuft() || suppe.traegt[size_t(i)] < 0) return 1;
    return suppe.traegt[size_t(i)] == KUERBIS && !suHilft(i) ? .5f : .88f;
}
void Welt::suRand(V2& p, float r) const {
    for (auto& g : plan.gedeck) {  // das riesige Gedeck auf der Tafel
        const V2 d = p - g.pos;
        const float breit = 1.55f * g.groesse + r;
        if (const float l = laenge(d); l < breit) p = g.pos + (l > .01f ? norm(d) : V2{0, 1}) * breit;
    }
    for (size_t k = 0; k < plan.kampf.size(); k++) {
        if (plan.kampf[k].spiel != SA::Suppe || !plan.kampf[k].f.drin(p)) continue;
        auto rund = [&](V2 o, float breit) {
            const V2 d = p - o;
            if (const float l = laenge(d); l < breit + r) p = o + (l > .01f ? norm(d) : V2{0, 1}) * (breit + r);
        };
        const V2 m = plan.kampf[k].f.mitte();
        rund(m, SU_KESSEL);
        for (int a = 0; a < SU_ARTEN; a++) rund(kampf == int(k) ? suRegal(a) : m + PLATZ[suppe.platz[size_t(a)]], .8f);
    }
}
void Welt::suStarten() {
    suppe = Suppe{};
    spiel.runde = std::min(haltepunkt, SU_RUNDEN - 1) + 1;
    suRunde();
}
void Welt::suRunde() {
    auto& s = suppe;
    const int n = spielerzahl(), r = spiel.runde;
    s.zutat.clear(), s.traegt.fill(-1), s.maus = {};
    s.kocht = 0, s.hiebe = s.uhr = 0, s.alles = false, s.mausKommt = MAUSZEIT[int(stufe)] / 2, s.kommt = ROLLZEIT;
    const int viele = std::max(2, (r + 1) / 2 + 3 + (n - 1) * 3 / 2 - std::min(2, s.versuch));
    s.soll.clear();
    int letzt = -1;
    for (int k = 0; k < viele; k++) {  // nie zweimal dasselbe hintereinander, Kürbis nur in der letzten Suppe
        int a;
        do a = int(zufall.n() % uint32_t(KUERBIS));
        while (a == letzt || std::count(s.soll.begin(), s.soll.end(), a) > 2);
        s.soll.push_back(letzt = a);
    }
    if (r == SU_RUNDEN) s.soll[size_t(viele / 2)] = KUERBIS;
    s.drin.assign(s.soll.size(), 0);
}
// Landet im Kessel: gebraucht oder nicht?
void Welt::suHinein(int art, int wer, V2 von, bool beute) {
    auto& s = suppe;
    for (size_t k = 0; k < s.soll.size(); k++) {
        if (s.soll[k] != art || s.drin[k]) continue;
        s.drin[k] = 1;
        const int fehlt = int(std::count(s.drin.begin(), s.drin.end(), 0));
        if (wer >= 0) gutschrift(wer, art == KUERBIS ? 5 : 3);
        teamPunkte += 2;
        melde(EA::SuPlatsch, von, float(wer), El::Kein, {float(art), float(fehlt)});
        if (!fehlt) {  // alles drin: jetzt rühren alle
            s.alles = true, s.kocht = 0, s.hiebe = 0;
            s.traegt.fill(-1), s.zutat.clear();
            for (auto& m : s.maus)
                if (m.z == 1 || m.z == 2) m.z = 3, m.t = 0;
            melde(EA::SuAlles, feldMitte());
        }
        return;
    }
    suSpuckt(art);
    if (beute) return;  // schon wieder ersetzt, das ist kein Fehler
    melde(EA::SuFalsch, feldMitte(), float(wer), El::Kein, {float(art), 0});
}
void Welt::suSpuckt(int art) {  // im Bogen zurück auf den Boden, dorthin, wo Platz ist
    SuZutat q;
    const float a = zufall.f(.15f, .85f) * 3.14159265f;  // nach vorn, dort sieht man sie gut
    q.art = art, q.z = 1, q.dauer = 40, q.nach = V2{kosinus(a) * 4.6f, sinus(a) * 4.2f}, q.o = q.von;
    suppe.zutat.push_back(q);
}
int Welt::suFreund(int i) const {
    int wer = -1;
    float best = 11;
    for (int k = 0; k < MAX_SPIELER; k++) {
        if (k == i || !sp[k].aktiv || sp[k].z == SZ::Blase || suppe.traegt[size_t(k)] >= 0) continue;
        const V2 d = sp[k].pos - sp[i].pos;
        if (const float l = laenge(d); l > 1.2f && l < best && punkt(norm(d), sp[i].blick) > .8f) best = l, wer = k;
    }
    return wer;
}
// Eine gebrauchte Zutat fliegt aus der Nähe von selbst in den Kessel, egal wohin er schaut, außer ein Freund steht vor ihm
bool Welt::suTrifft(int i) const {
    const int art = suppe.traegt[size_t(i)];
    if (art < 0) return false;
    const V2 zum = feldMitte() - sp[i].pos;
    const float weit = laenge(zum);
    if (weit < SU_KESSEL + 1.6f) return true;
    if (art == KUERBIS || weit >= WURF_WEIT) return false;
    return punkt(norm(zum), sp[i].blick) > .75f || (suFehlt(art) > 0 && suFreund(i) < 0);
}
// Wahr: Er trägt etwas oder hat gerade etwas genommen, dann gilt A nicht mehr als Schlag
bool Welt::suHeld(int i, bool neuA, bool neuY, bool winkt) {
    auto& s = suppe;
    auto& p = sp[i];
    const size_t n = size_t(i);
    const V2 m = feldMitte();
    s.seit[n]++;
    if (s.traegt[n] < 0) {
        if (!(neuY || p.hebT > 0) || p.z != SZ::Frei || blaseBei(i) >= 0 || s.alles) return false;
        const int b = suBodenBei(i), r = suRegalBei(i);
        if (b < 0 && r < 0) {
            bool fast = false;
            for (int k = 0; k < SU_ARTEN; k++) fast |= laenge(suRegal(k) - p.pos) - .5f < NAH + 1.4f;
            if (fast && winkt && !s.fertig && !s.pause) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_NAEHER), 0});
            return false;
        }
        const V2 wo = b >= 0 ? m + s.zutat[size_t(b)].o : suRegal(r);
        s.traegt[n] = b >= 0 ? s.zutat[size_t(b)].art : r, s.seit[n] = 0;
        if (b >= 0) s.zutat.erase(s.zutat.begin() + b);
        p.hebT = p.yMerken = p.ladung = p.kombo = p.merken = 0, p.voll = false;
        if (laenge(wo - p.pos) > .1f) p.blick = norm(wo - p.pos);
        melde(EA::SuNimmt, wo, float(i), El::Kein, {float(s.traegt[n]), 0});
        return true;
    }
    const int art = s.traegt[n];
    if (laesstLos(p)) {  // vor Schreck fallen gelassen
        SuZutat q;
        q.art = art, q.o = p.pos - m, s.zutat.push_back(q), s.traegt[n] = -1;
        return false;
    }
    if (!(neuA || neuY) || s.seit[n] < 10) return true;
    const V2 zum = m - p.pos;
    const float weit = laenge(zum);
    SuZutat q;
    q.art = art, q.wer = i, q.von = q.o = p.pos - m;
    const bool hinein = weit < SU_KESSEL + 1.6f || (neuA && suTrifft(i));
    const int freund = suFreund(i);
    s.traegt[n] = -1, s.seit[n] = 0;
    if (hinein) {
        q.z = 2, q.nach = {}, q.dauer = 14 + int(weit * 3);
        p.blick = norm(zum), s.zutat.push_back(q);
        melde(EA::SuWirft, p.pos, float(i), El::Kein, {float(art), 1});
        return true;
    }
    if (neuY || art == KUERBIS) {
        q.o = q.o + p.blick * .8f;
        V2 o = m + q.o;
        imFeld(o, .5f), suRand(o, .4f), q.o = o - m, s.zutat.push_back(q);
        melde(EA::SuLegt, o, float(i), El::Kein, {float(art), 0});
        return true;
    }
    // Geworfen: am liebsten zu einem Freund in Blickrichtung, der die Hände frei hat
    V2 nach = freund < 0 ? p.pos + p.blick * 4.5f : sp[freund].pos;
    imFeld(nach, .5f), suRand(nach, .4f);
    q.z = 1, q.nach = nach - m, q.dauer = 16 + int(laenge(nach - p.pos) * 3), s.zutat.push_back(q);
    melde(EA::SuWirft, p.pos, float(i), El::Kein, {float(art), 0});
    return true;
}
bool Welt::suSpiel() {
    auto& s = suppe;
    const int st = int(stufe), n = spielerzahl();
    const V2 m = feldMitte();
    s.ruehrt = std::max(0.f, s.ruehrt - .012f);
    for (auto& h : s.hieb) h = std::max(0, h - 1);
    if (s.faehrt > 0) s.faehrt--;
    if (s.fertig) return ++s.fertig < FERTIG;
    if (s.pause > 0) {
        if (--s.pause == 0) suRunde(), melde(EA::SuRunde, m, float(spiel.runde));
        return true;
    }
    // Was fliegt, landet: im Kessel, in freien Händen oder auf dem Boden
    for (size_t k = 0; k < s.zutat.size() && !s.alles; k++) {
        auto& q = s.zutat[k];
        q.t++;
        if (!q.z) continue;
        const float u = float(q.t) / float(q.dauer);
        q.o = q.von + (q.nach - q.von) * std::min(1.f, u);
        if (q.t < q.dauer) continue;
        const SuZutat da = q;
        if (da.z == 2) {
            s.zutat.erase(s.zutat.begin() + int(k)), k--;
            suHinein(da.art, da.wer, m, da.beute);
            continue;
        }
        int wer = -1;
        for (int i = 0; i < MAX_SPIELER && da.wer >= 0; i++)
            if (sp[i].aktiv && i != da.wer && sp[i].z != SZ::Blase && s.traegt[size_t(i)] < 0 && laenge(sp[i].pos - m - da.o) < 1.7f) wer = i;
        if (wer < 0) {
            q.z = 0, q.t = 0, q.wer = -1;
            melde(EA::SuLegt, m + da.o, -1, El::Kein, {float(da.art), 0});
            continue;
        }
        s.zutat.erase(s.zutat.begin() + int(k)), k--;
        s.traegt[size_t(wer)] = da.art, s.seit[size_t(wer)] = 0;
        gutschrift(da.wer, 1), gutschrift(wer, 1);
        melde(EA::SuFaengt, sp[wer].pos, float(wer), El::Kein, {float(da.art), 0});
    }
    std::erase_if(s.zutat, [](auto& q) { return q.z == 0 && q.t > 14 * TAKT; });  // vergessene räumen sich weg
    // Rühren und Mäuse verscheuchen
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || p.z != SZ::Angriff || p.t > 12 || s.hieb[size_t(i)] || s.traegt[size_t(i)] >= 0) continue;
        bool traf = false;
        for (auto& q : s.maus)
            if (q.z >= 1 && q.z <= 3 && laenge(m + q.o - p.pos) < 2.3f) {
                if (q.hat >= 0 && !s.alles) {  // die Beute fliegt von selbst zurück in den Kessel
                    SuZutat z;
                    z.art = q.hat, z.z = 2, z.wer = i, z.von = z.o = q.o, z.dauer = 34, z.beute = true, s.zutat.push_back(z);
                }
                q.hat = -1, q.z = 4, q.t = 0, traf = true;
                gutschrift(i, 3);
                melde(EA::SuGerettet, m + q.o, float(i));
            }
        if (!traf && laenge(m - p.pos) < SU_KESSEL + 1.7f) {
            s.kocht = std::max(0.f, s.kocht - .3f), s.ruehrt = std::min(1.f, s.ruehrt + .35f), traf = true;
            if (s.alles) s.hiebe++;
            melde(EA::SuRuehrt, m, float(i), El::Kein, {s.alles ? float(s.hiebe) : 0.f, 0});
        }
        if (traf) s.hieb[size_t(i)] = 15;
    }
    for (auto& q : s.maus) {
        if (!q.z) continue;
        q.t++;
        const V2 nach = q.z == 1 ? norm(q.o) * (SU_KESSEL + .5f) : q.heim, d = nach - q.o;
        const float weg = MAUS_TEMPO[st] * (q.z == 4 ? 1.7f : 1.f) * DT;
        if (q.z == 2) {
            if (q.t < 55) continue;
            for (size_t k = s.soll.size(); k-- > 0 && q.hat < 0;)
                if (s.drin[k]) q.hat = s.soll[k], s.drin[k] = 0;
            q.z = 3, q.t = 0;
            if (q.hat >= 0) melde(EA::SuMausHat, m + q.o, float(q.hat));
        } else if (laenge(d) < weg + .05f) {
            if (q.z == 1)
                q.z = 2, q.t = 0;
            else {
                if (q.hat >= 0) melde(EA::SuMausFort, m + q.o, float(q.hat));
                q = SuMaus{};
            }
        } else
            q.blick = norm(d), q.o = q.o + q.blick * weg;
    }
    if (s.alles) {
        if (s.hiebe < suHiebe()) return true;
        melde(EA::SuGekocht, m, float(spiel.runde));
        s.versuch = 0;
        if (letzteRunde(SU_RUNDEN)) {
            s.fertig = 1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) gutschrift(i, 10);
            melde(EA::SuFertig, m);
            return true;
        }
        haltepunkt = spiel.runde++, s.pause = PAUSE;
        return true;
    }
    s.uhr++;
    const int drin = int(std::count(s.drin.begin(), s.drin.end(), 1));
    if (spiel.runde > 1 && drin) s.kocht += KOCHT[st];
    if (s.kocht >= 1) {  // kocht über und spuckt das Letzte wieder aus
        s.kocht = 0;
        if (stufe != Stufe::Leicht)
            for (size_t k = s.soll.size(); k-- > 0;)
                if (s.drin[k]) {
                    s.drin[k] = 0, suSpuckt(s.soll[k]);
                    break;
                }
        for (auto& p : sp)
            if (p.aktiv && laenge(p.pos - m) < SU_KESSEL + 2) p.schub = norm(p.pos - m) * 9;
        melde(EA::SuUeber, m);
    }
    if (spiel.runde % 2 == 0 && drin && --s.mausKommt <= 0) {
        s.mausKommt = int(float(MAUSZEIT[st]) * zufall.f(.8f, 1.2f));
        for (int k = 0; k < (n > 2 ? 2 : 1); k++)
            if (auto& q = s.maus[size_t(k)]; !q.z) {
                q = SuMaus{}, q.z = 1, q.o = q.heim = MAUSLOCH[zufall.n() % 2];
                melde(EA::SuMausKommt, m + q.o);
                break;
            }
    }
    if (spiel.runde > 2 && --s.kommt <= 0) {  // zwei Nachbarn tauschen
        s.kommt = ROLLZEIT, s.faehrt = ROLLT, s.vorher = s.platz;
        const int ab = int(zufall.n() % 2);
        for (int k = ab; k + 1 < SU_ARTEN; k += 2) {
            const auto a = std::find(s.platz.begin(), s.platz.end(), k), b = std::find(s.platz.begin(), s.platz.end(), k + 1);
            std::swap(*a, *b);
        }
        melde(EA::SuRegale, m);
    }
    if (const int z = suZeit(); z > 0) {
        if (s.uhr == z - 10 * TAKT) melde(EA::SuKnapp, m);
        if (s.uhr >= z) {
            s.versuch += mitgemacht(), spiel.t = 0, suRunde();
            melde(EA::SuNochmal, m, float(s.versuch));
        }
    }
    return true;
}
// Jeder holt die nächste Zutat, die noch keiner bringt. Kocht es fast über, geht der Nächste rühren, und Mäuse werden gefangen
bool Welt::suComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& s = suppe;
    if (!suLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause) return true;
    const V2 m = feldMitte(), ich = p.pos - m;
    const bool tippt = (takt + i * 5) % int(26 - 12 * koennen) < 3;
    auto lauf = [&](V2 hin, float reicht) {  // um Kessel und Regale herum
        const V2 d = hin - ich;
        if (laenge(d) <= reicht) return e.weg = norm(d) * .15f, true;
        e.weg = norm(d);
        auto herum = [&](V2 o, float r) {
            const V2 a = o - ich, quer{-e.weg.z, e.weg.x};
            const float vorn = punkt(a, e.weg), seite = punkt(a, quer);
            if (vorn > 0 && vorn < r + 1.6f && vorn < laenge(d) && std::fabs(seite) < r + .3f && laenge(o - hin) > .5f) e.weg = norm(e.weg + quer * (seite > 0 ? -1.3f : 1.3f));
        };
        herum({}, SU_KESSEL + .6f);
        for (int a = 0; a < SU_ARTEN; a++) herum(suRegal(a) - m, 1.2f);
        return false;
    };
    auto naechster = [&](V2 o) {  // wer die Hände frei hat und am nächsten steht
        int b = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (sp[k].aktiv && sp[k].z != SZ::Blase && s.traegt[size_t(k)] < 0 && (b < 0 || laenge(sp[k].pos - m - o) < laenge(sp[b].pos - m - o))) b = k;
        return b == i;
    };
    if (s.traegt[size_t(i)] >= 0) {
        const bool gut = suFehlt(s.traegt[size_t(i)]) > 0;
        if (!gut) return e.sprung = tippt, true;  // braucht keiner mehr: hinlegen
        if (lauf({}, s.traegt[size_t(i)] == KUERBIS ? SU_KESSEL + 1.4f : SU_KESSEL + 1.4f + 2.5f * koennen)) e.weg = norm(V2{} - ich) * .3f, e.angriff = tippt;
        return true;
    }
    for (auto& q : s.maus)
        if (q.z >= 1 && q.z <= 3 && (q.hat >= 0 || q.z == 2) && naechster(q.o)) {
            if (lauf(q.o + q.blick * .6f, 1.7f)) e.angriff = tippt;
            return true;
        }
    if (s.alles || (s.kocht > .55f && naechster({}))) {
        if (lauf(s.alles ? V2{kosinus(float(i) * 1.7f + .6f), sinus(float(i) * 1.7f + .6f)} * (SU_KESSEL + .9f) : V2{}, s.alles ? .5f : SU_KESSEL + 1.2f)) e.weg = norm(V2{} - ich) * .2f, e.angriff = tippt;
        return true;
    }
    for (int k = 0; k < MAX_SPIELER; k++)  // beim Kürbis mit anfassen
        if (k != i && sp[k].aktiv && s.traegt[size_t(k)] == KUERBIS && naechster(sp[k].pos - m)) return lauf(sp[k].pos - m, 1.2f), true;
    std::array<int, SU_ARTEN> will{};
    for (int a = 0; a < SU_ARTEN; a++) will[size_t(a)] = suFehlt(a);
    for (int k = 0; k < MAX_SPIELER; k++)
        if (const int a = s.traegt[size_t(k)]; a >= 0) will[size_t(a)]--;
    for (auto& q : s.zutat)
        if (q.z == 2) will[size_t(q.art)]--;
    // Reihum: Wer am nächsten dran ist, wählt zuerst
    std::array<bool, 4> vergeben{};
    for (int runde = 0; runde < MAX_SPIELER; runde++) {
        float nah = 1e9f;
        int wer = -1, art = -1;
        V2 wo;
        for (int k = 0; k < MAX_SPIELER; k++) {
            if (!sp[k].aktiv || sp[k].z == SZ::Blase || s.traegt[size_t(k)] >= 0 || vergeben[size_t(k)]) continue;
            for (auto& q : s.zutat)
                if (q.z == 0 && will[size_t(q.art)] > 0)
                    if (const float d = laenge(sp[k].pos - m - q.o); d < nah) nah = d, wer = k, art = q.art, wo = q.o;
            for (int a = 0; a < SU_ARTEN; a++)
                if (will[size_t(a)] > 0)
                    if (const float d = laenge(sp[k].pos - suRegal(a)); d < nah) nah = d, wer = k, art = a, wo = suRegal(a) - m;
        }
        if (wer < 0) break;
        if (wer == i) {
            if (lauf(wo, 1.6f)) e.sprung = tippt;
            return true;
        }
        vergeben[size_t(wer)] = true, will[size_t(art)]--;
    }
    if (lauf(V2{kosinus(float(i) * 1.7f + .6f), sinus(float(i) * 1.7f + .6f)} * 4, .6f)) e.weg = {};
    return true;
}
}  // namespace sim
