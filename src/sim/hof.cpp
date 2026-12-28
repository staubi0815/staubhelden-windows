// 4-3 „Unser Hof": Türme bauen und die Torte beschützen. Vor jeder der vier Wellen bringt ein Karren Turmkisten. Mit Y aufheben, auf
// einen runden Bauplatz stellen, schon steht der Turm und schießt von selbst: Bogen (einer nach dem anderen), Mörser (langsam, knallt mitten
// ins Gedränge), Eis (macht langsam) und Feuer (kurz, aber alle ringsum). Dieselbe Kiste noch einmal macht ihn größer. Steht alles, haut
// jemand auf die Glocke, und es geht los. Die Gegner wollen nur Torte: Wer ein Stück hat, rennt damit quer durch die Mitte davon. Wer ihn fängt,
// bekommt es wieder. (Wunsch vom 28.12.2026: Türme schießen allein, klassische Geschütze, mehr Plätze, mehr Gegner, ein Los-Knopf)
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int STUECKE[STUFEN] = {12, 10, 8, 7}, BAUZEIT[STUFEN] = {120 * TAKT, 100 * TAKT, 80 * TAKT, 60 * TAKT};
constexpr float EILIG[STUFEN] = {.85f, 1.1f, 1.25f, 1.4f};
constexpr float ZAHL[STUFEN] = {.8f, 1.6f, 2.2f, 2.6f}, MEHR[4] = {.75f, 1.6f, 2.3f, 2.8f};
constexpr float NAH = 2.1f, GLOCKE_NAH = 2.2f, MOERSER_AB = 2.4f;  // näher heran schießt der Mörser nicht
constexpr int LAUTE = 75, STEHT = 15 * TAKT, NOCHMAL = 5 * TAKT;  // vor dem Los läutet die Glocke. Steht alles, geht es nach STEHT auch ohne sie los. NOCHMAL: Stehen noch Kisten da, zählt erst der zweite Schlag
constexpr int LAEDT[4] = {42, 165, 95, 13};                       // Takte zwischen zwei Schüssen je Turm
constexpr float TURMKRAFT[4][2] = {{.17f, .29f}, {.36f, .56f}, {.06f, .1f}, {.036f, .063f}};  // Schaden, 1 ist ein ganzer Knochling. klein, groß
constexpr float WUCHT[STUFEN] = {1, .54f, .46f, .34f};  // auf den höheren Stufen brauchen sie mehr Treffer. Da zählt, wo ihr baut
// Oben und unten schlängelt es sich, durch die Mitte geht es geradeaus. In jeder Schlinge liegen Bauplätze, die mehrere Stücke Weg erreichen
constexpr int ECKEN[HOF_WEGE] = {10, 2, 10};
static const V2 WEG[HOF_WEGE][10] = {{{43, -9}, {35, -9}, {35, -3}, {27, -3}, {27, -9}, {17, -9}, {17, -3}, {9, -3}, {9, 0}, {5.6f, 0}},
                                     {{43, 0}, {5.6f, 0}},
                                     {{43, 9}, {35, 9}, {35, 3}, {27, 3}, {27, 9}, {17, 9}, {17, 3}, {9, 3}, {9, 0}, {5.6f, 0}}};
static const V2 PLATZ[HOF_PLAETZE] = {{22, -2.8f}, {22, 2.8f}, {24.4f, -6.1f}, {24.4f, 6.1f}, {19.6f, -6.1f}, {19.6f, 6.1f}, {13.6f, -6}, {13.6f, 6},
                                      {29.6f, -6}, {29.6f, 6}, {32.4f, -6}, {32.4f, 6}, {38, -2.9f}, {38, 2.9f}, {40.6f, -5.8f}, {40.6f, 5.8f}};
static V2 rel(const Flaeche& f, V2 o) { return {f.a.x + o.x, f.mitte().z + o.z}; }
V2 hofTorteOrt(const Flaeche& f) { return rel(f, {4, 0}); }
V2 hofGlockeOrt(const Flaeche& f) { return rel(f, {6.4f, -7.2f}); }
float hofWeit(HT a, int stufe) {  // so weit reicht der Turm
    constexpr float W[4] = {8, 10.5f, 6.8f, 4.6f};
    return W[int(a)] + (stufe > 1 ? .8f : 0.f);
}
float hofKnall(int stufe) { return stufe > 1 ? 2.6f : 2.1f; }
V2 hofPlatzOrt(const Flaeche& f, int k) { return rel(f, PLATZ[k]); }
V2 hofKisteOrt(const Flaeche& f, int k) { return rel(f, k < 4 ? V2{2.4f + 1.9f * float(k), 6.4f} : k < 8 ? V2{2.4f + 1.9f * float(k - 4), 8.1f} : V2{2.4f + 1.9f * float(k - 8), 9.8f}); }
float hofWegLang(int weg) {
    float l = 0;
    for (int k = 0; k < ECKEN[weg] - 1; k++) l += laenge(WEG[weg][k + 1] - WEG[weg][k]);
    return l;
}
V2 hofWegOrt(const Flaeche& f, int weg, float s) {  // s Meter ab dem Tor
    for (int k = 0; k < ECKEN[weg] - 1; k++) {
        const V2 d = WEG[weg][k + 1] - WEG[weg][k];
        const float l = laenge(d);
        if (s <= l || k == ECKEN[weg] - 2) return rel(f, WEG[weg][k] + norm(d) * std::clamp(s, 0.f, l));
        s -= l;
    }
    return {};
}
float hofWegBei(const Flaeche& f, int weg, V2 p) {  // so weit ist jemand an dieser Stelle auf dem Weg
    float best = 1e9f, wo = 0, davor = 0;
    for (int k = 0; k < ECKEN[weg] - 1; k++) {
        const V2 a = rel(f, WEG[weg][k]), d = rel(f, WEG[weg][k + 1]) - a;
        const float l = laenge(d), t = std::clamp(punkt(p - a, norm(d)), 0.f, l);
        if (const float q = laenge(p - (a + norm(d) * t)); q < best) best = q, wo = davor + t;
        davor += l;
    }
    return wo;
}
bool Welt::hofLaeuft() const { return spiel.art == SA::Hof && kampf >= 0 && !gewonnen; }
int Welt::hofTraegt(int i) const {
    if (hofLaeuft())
        for (size_t k = 0; k < hof.kiste.size(); k++)
            if (hof.kiste[k].wer == i) return int(k);
    return -1;
}
int Welt::hofBauzeit() const {
    const int rest = std::max(0, BAUZEIT[int(stufe)] - hof.t);
    return hof.los ? 0 : hof.kiste.empty() ? std::min(rest, std::max(0, STEHT - hof.bereit)) : rest;
}
float Welt::hofBauRest() const { return float(hofBauzeit()) / float(hof.kiste.empty() ? STEHT : BAUZEIT[int(stufe)]); }
int Welt::hofKisteBei(int i) const {  // welche er jetzt aufheben könnte
    int b = -1;
    float nah = 1.8f;
    if (hofLaeuft() && !hof.fertig && hofTraegt(i) < 0)
        for (size_t k = 0; k < hof.kiste.size(); k++)
            if (const float d = laenge(hof.kiste[k].pos - sp[i].pos); hof.kiste[k].wer < 0 && d < nah) nah = d, b = int(k);
    return b;
}
// 0 leer: bauen, 1 dieselbe Art: größer, 2 andere Art: tauschen, -1 geht nicht
int Welt::hofPasst(int platz, HT art) const {
    const auto& t = hof.turm[size_t(platz)];
    return !t.stufe ? 0 : t.stufe > 1 ? -1 : t.art == art ? 1 : 2;
}
int Welt::hofPlatzBei(V2 p) const {
    int b = -1;
    float nah = NAH + .3f;
    for (int k = 0; k < HOF_PLAETZE; k++)
        if (const float d = laenge(hofPlatzOrt(plan.kampf[size_t(kampf)].f, k) - p); d < nah) nah = d, b = k;
    return b;
}
void Welt::hofRunde() {  // Karren, Wege und Gästeliste für diese Runde
    auto& h = hof;
    const int r = spiel.runde - 1, n = spielerzahl(), st = int(stufe);
    constexpr HT B = HT::Bogen, M = HT::Moerser, E = HT::Eis, F = HT::Feuer;  // von jeder Art gerade viele: So geht am Ende alles auf
    static const HT BRINGT[4][8] = {{B, F, E, B, M, F, B, E}, {M, B, F, E, B, M, F, M}, {E, M, B, F, E, B, M, F}, {F, M, B, E, M, F, B, E}};
    h.vorher = h.turm, h.kisteVorher = h.kiste;
    for (int k = 0; k < std::min(8, 4 + n); k++) {
        HofKiste q;
        q.art = BRINGT[r][k];
        for (int o = 0; o < 12; o++) {  // der erste Stellplatz, an dem noch nichts steht
            q.pos = hofKisteOrt(plan.kampf[size_t(kampf)].f, o);
            if (std::none_of(h.kiste.begin(), h.kiste.end(), [&](auto& a) { return laenge(a.pos - q.pos) < 1; })) break;
        }
        h.kiste.push_back(q);
    }
    h.wege = r == 0 ? (h.saat & 1 ? 1 : 4) : r == 1 ? 5 : r == 2 ? (h.saat & 1 ? 3 : 6) : 7;
    h.t = h.los = h.nochmal = 0, h.gast.clear();
    std::vector<int> offen;
    for (int k = 0; k < HOF_WEGE; k++)
        if (h.wege >> k & 1) offen.push_back(k);
    const float viel[4] = {28, 50, 68, 80};
    const int wie = std::max(3, int(std::lround(viel[r] * ZAHL[st] * MEHR[n - 1] * (hart() ? 1.f : std::max(.6f, 1 - .12f * pech)))));
    // Sie kommen in Trupps zu viert, in jeder Runde auf mehr Wegen zugleich
    const int pause = (140 - 25 * st - 9 * n) * (r > 1 ? 5 : 4) / 4;
    for (int k = 0; k < wie; k++) {
        HofGast g;
        const int trupp = k / 4, zugleich = std::min(r + 1, int(offen.size()));
        g.wann = trupp / zugleich * pause + trupp % zugleich * 40 + k % 4 * 22;
        g.weg = offen[size_t(trupp) % offen.size()];
        g.art = r > 0 && k % 4 == 3 ? Art::Kobold : r > 1 && k % 5 == 2 ? Art::Topfling : Art::Knochling;
        h.gast.push_back(g);
    }
    if (r == 3) {
        HofGast g;  // der Dicke mitten im Gedränge
        g.wann = h.gast[size_t(wie / 2)].wann, g.weg = offen[offen.size() / 2], g.art = Art::Krieger;
        h.gast.push_back(g);
    }
    melde(EA::HofKarren, hofKisteOrt(plan.kampf[size_t(kampf)].f, 1), float(spiel.runde));
}
void Welt::hofStarten() {
    const Hof alt = hof;
    hof = Hof{};
    auto& h = hof;
    h.da = true, h.saat = zufall.n();
    if (haltepunkt && alt.da) h.turm = alt.vorher, h.kiste = alt.kisteVorher;  // die Türme von vorhin stehen noch
    for (auto& t : h.turm) t.laed = 60;
    for (auto& k : h.kiste) k.wer = -1;
    h.voll = h.torte = STUECKE[int(stufe)] + (hart() ? 0 : 2 * std::min(3, pech)) + (spielerzahl() == 1 ? 1 : 0);
    spiel.runde = std::min(haltepunkt, HOF_RUNDEN - 1) + 1;
    hofRunde();
    melde(EA::SpielRunde, feldMitte(), float(spiel.runde));
}
// Wahr: Er hat gerade etwas mit einer Kiste gemacht oder trägt eine
bool Welt::hofHeld(int i, bool neuA, bool neuY) {
    auto& h = hof;
    auto& p = sp[i];
    const int k = hofTraegt(i);
    if (k < 0) {
        const int b = (neuY || p.hebT > 0) && p.z == SZ::Frei && blaseBei(i) < 0 ? hofKisteBei(i) : -1;
        if (b < 0) return neuY && hofGlocke(i);
        p.hebT = p.yMerken = 0;
        h.kiste[size_t(b)].wer = i, h.kiste[size_t(b)].t = 0;
        p.ladung = p.kombo = p.merken = 0, p.voll = false;
        p.blick = norm(h.kiste[size_t(b)].pos - p.pos);
        melde(EA::HofNimmt, h.kiste[size_t(b)].pos, float(i));
        return true;
    }
    auto& q = h.kiste[size_t(k)];
    q.t++;
    const bool faellt = laesstLos(p) || p.kraft == Kr::Riese;
    q.pos = p.pos + p.blick * .8f;
    imFeld(q.pos, .6f);
    if (faellt) {
        q.wer = -1;
        melde(EA::HofLegt, q.pos, float(i));
        return false;
    }
    if (!(neuA || neuY) || q.t < 10) return true;
    const int platz = hofPlatzBei(p.pos + p.blick * .5f);
    if (platz < 0) {
        if (neuY) q.wer = -1, melde(EA::HofLegt, q.pos, float(i));
        else melde(EA::HofKlonk, p.pos, -1, El::Kein, {float(i), 0});  // A gilt nur am Bauplatz
        return true;
    }
    auto& t = h.turm[size_t(platz)];
    const V2 o = hofPlatzOrt(plan.kampf[size_t(kampf)].f, platz);
    const int wie = hofPasst(platz, q.art);
    if (wie < 0) {
        melde(EA::HofVoll, o, float(i));
        return true;
    }
    const HT war = t.art;
    t = HofTurm{};
    t.art = q.art, t.stufe = wie == 1 ? 2 : 1, t.laed = 30;
    gutschrift(i, 6);
    melde(EA::HofBaut, o, float(platz), El::Kein, {float(int(t.art)), float(t.stufe)});
    if (wie == 2)
        q.art = war, q.t = 0;  // getauscht: den alten hat er jetzt in der Hand
    else
        h.kiste.erase(h.kiste.begin() + k);
    return true;
}
// Der Turm schießt von selbst, sobald jemand in Reichweite ist
bool Welt::hofWirkt(int platz) {
    auto& h = hof;
    auto& t = h.turm[size_t(platz)];
    const auto& f = plan.kampf[size_t(kampf)].f;
    const V2 o = hofPlatzOrt(f, platz);
    const float mass = float(w.gegner[int(Art::Knochling)].leben) * w.stufe[int(stufe)].leben, weit = hofWeit(t.art, t.stufe);  // mit mehr Helden halten die Gegner mehr aus, die Türme bleiben gleich stark
    const int schaden = std::max(1, int(std::lround(mass * WUCHT[int(stufe)] * TURMKRAFT[int(t.art)][t.stufe > 1])));
    auto gilt = [&](const Gegner& q) { return q.lebt && q.z != GZ::Entsteht && !dahin(q) && q.dieb >= 5 && laenge(q.pos - o) < weit + q.dick; };
    if (t.art == HT::Feuer) {
        int zahl = 0;
        for (int g = 0; g < MAX_GEGNER; g++)
            if (gilt(ge[g])) {
                if (!zahl++) t.blick = norm(ge[g].pos - o);
                schadeGegner(g, schaden, {}, 0, -1, Ha::Neben);
            }
        if (zahl) melde(EA::HofFeuer, o, float(platz), El::Kein, t.blick);
        return zahl;
    }
    int b = -1;
    float vorn = -1e9f;
    for (int g = 0; g < MAX_GEGNER; g++) {
        const auto& q = ge[g];
        if (!gilt(q) || (t.art == HT::Moerser && laenge(q.pos - o) < MOERSER_AB)) continue;
        float s = q.dieb == 6 ? 100 - hofWegBei(f, q.jagt, q.pos) : hofWegBei(f, q.jagt, q.pos);  // der vorderste zuerst, Diebe vor allen anderen
        if (t.art == HT::Eis && q.frost > 30) s -= 200;                                           // lieber einen, der noch nicht friert
        if (s > vorn) vorn = s, b = g;
    }
    if (b < 0) return false;
    HofBolzen k;
    k.art = t.art, k.von = o, k.ziel = b, k.nach = ge[b].pos, k.schaden = schaden, k.r = t.art == HT::Bogen ? 0 : t.art == HT::Eis ? 1.7f : hofKnall(t.stufe);
    if (t.art == HT::Moerser) {  // zielt dorthin, wo er gleich ist. Die Kugel braucht eine Weile
        const auto& q = ge[b];
        const float v = std::min(3.1f, lauftempo(q)) * EILIG[int(stufe)] * k.flug() * DT;
        k.nach = hofWegOrt(f, q.jagt, hofWegBei(f, q.jagt, q.pos) + (q.dieb == 6 ? -v : v));
    }
    h.bolzen.push_back(k);
    t.blick = norm(k.nach - o);
    melde(EA::HofSchuss, o, float(platz), El::Kein, t.blick);
    return true;
}
void Welt::hofTrifft(HofBolzen& b) {
    if (b.art == HT::Bogen) return ge[b.ziel].lebt && !dahin(ge[b.ziel]) ? schadeGegner(b.ziel, b.schaden, b.nach - b.von, 3, -1, Ha::Neben) : void();
    melde(b.art == HT::Eis ? EA::HofPlatsch : EA::HofBumm, b.nach, b.r);
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& q = ge[g];
        if (!q.lebt || q.z == GZ::Entsteht || dahin(q) || q.dieb < 5 || abstand(q, b.nach) > b.r) continue;
        if (b.art == HT::Eis) q.frost = std::max(q.frost, schwer(q.art) ? 70 : 120);
        schadeGegner(g, b.schaden, q.pos - b.nach, b.art == HT::Eis ? 0.f : 4.f, -1, Ha::Neben);
    }
}
// Die Glocke am Hof: Wer fertig gebaut hat, haut darauf, und sie kommen
bool Welt::hofGlocke(int i) {
    auto& h = hof;
    if (h.los || h.fertig || h.laeutet || laenge(hofGlockeOrt(plan.kampf[size_t(kampf)].f) - sp[size_t(i)].pos) > GLOCKE_NAH) return false;
    if (!h.kiste.empty() && !h.nochmal) {
        h.nochmal = NOCHMAL;
        melde(EA::HofNoch, hofGlockeOrt(plan.kampf[size_t(kampf)].f), float(i));
        return true;
    }
    h.laeutet = 1;
    melde(EA::HofLaeutet, hofGlockeOrt(plan.kampf[size_t(kampf)].f), float(i));
    return true;
}
// Läuft den Weg entlang zur Torte und mit einem Stück zurück. Falsch: gehört nicht dazu
bool Welt::hofGast(int i, float weit) {
    auto& g = ge[i];
    if (g.dieb < 5 || !hofLaeuft()) return false;
    auto& h = hof;
    const auto& f = plan.kampf[size_t(kampf)].f;
    const float s = hofWegBei(f, g.jagt, g.pos), lang = hofWegLang(g.jagt);
    const auto& a = w.gegner[int(g.art)];
    if (g.dieb == 5 && stufe > Stufe::Leicht && i % 3 == 0 && weit < a.reichweite && g.frist <= 0 && darfAngreifen()) return g.frist = 240, false;  // der beißt auch mal
    if (g.frist > 0) g.frist--;
    if (g.dieb == 5 && s > lang - .5f) {
        const int will = g.art == Art::Krieger ? 2 : 1, nimmt = std::min(will, h.torte);
        h.torte -= nimmt, g.zahl = nimmt, g.dieb = 6, g.jagt = 1, g.frist = 0;  // zurück quer durch die Mitte. Ist nichts mehr da, zieht er leer ab, sonst stehen sie im Weg
        if (nimmt) melde(EA::HofKlaut, g.pos, float(h.torte), El::Kein, {float(nimmt), 0});
        return true;
    }
    if (g.dieb == 6 && s < .8f) {
        h.fort += g.zahl;
        if (g.zahl) melde(EA::HofFort, g.pos, float(g.zahl));
        g.lebt = false;
        return true;
    }
    const V2 d = norm(hofWegOrt(f, g.jagt, s + (g.dieb == 6 ? -1.1f : 1.1f)) - g.pos);
    g.blick = norm(g.blick + d * .25f);
    g.pos = g.pos + d * (std::min(3.1f, lauftempo(g)) * EILIG[int(stufe)] * (g.dieb == 6 && stufe < Stufe::Schwer ? .85f : 1.f) * DT);
    return true;
}
void Welt::hofFang(Gegner& g) {  // das Stück fliegt zurück auf die Platte
    if (g.dieb == 6 && g.zahl && spiel.art == SA::Hof) hof.torte += g.zahl, melde(EA::HofHeim, g.pos, float(g.zahl), El::Kein, kampf >= 0 ? hofTorteOrt(plan.kampf[size_t(kampf)].f) : g.pos);
    if (g.dieb >= 5) g.dieb = 0;
}
bool Welt::hofSpiel() {
    auto& h = hof;
    auto& s = spiel;
    const auto& f = plan.kampf[size_t(kampf)].f;
    h.t++;
    h.nochmal = std::max(0, h.nochmal - 1);
    if (helfer && !h.engel) h.engel = true, h.voll += 2, h.torte += 2;  // der Schutzengel bringt zwei Stücke mit
    if (h.fertig) return h.bolzen.clear(), ++h.fertig < HOF_FERTIG;
    for (size_t k = 0; k < h.bolzen.size(); k++) {
        auto& b = h.bolzen[k];
        b.t++;
        if (b.art != HT::Moerser && ge[b.ziel].lebt && !dahin(ge[b.ziel])) b.nach = ge[b.ziel].pos;
        if (b.t == b.flug()) hofTrifft(b);
    }
    h.bolzen.erase(std::remove_if(h.bolzen.begin(), h.bolzen.end(), [](auto& b) { return b.t >= b.flug(); }), h.bolzen.end());
    if (!h.los) {  // bauen, bis jemand läutet. Steht alles und keiner tut es, geht es nach einer Weile auch so los
        h.bereit = h.kiste.empty() ? h.bereit + 1 : 0;
        const int rest = h.laeutet ? LAUTE + 1 - h.laeutet++ : hofBauzeit();
        if (rest <= LAUTE && rest % 25 == 0 && rest) melde(EA::HofGlocke, feldMitte(), float(rest / 25));
        if (rest > 0) return true;
        h.los = 1, h.t = h.laeutet = h.bereit = 0;
        melde(EA::HofLos, feldMitte(), float(s.runde));
    }
    int da = 0, traegt = 0;
    for (auto& g : ge) da += g.lebt && g.dieb >= 5, traegt += g.lebt && g.dieb == 6 ? g.zahl : 0;
    bool offen = false;
    for (auto& q : h.gast) {
        if (q.da) continue;
        offen = true;
        if (h.t < q.wann || da > 40) continue;
        const int g = erzeuge(q.art, hofWegOrt(f, q.weg, .9f) + V2{0, float((q.wann / 7) % 3 - 1) * .7f});
        if (g < 0) continue;
        q.da = true, da++;
        ge[g].dieb = 5, ge[g].jagt = q.weg, ge[g].blick = {-1, 0};
        if (q.art == Art::Krieger) ge[g].leben = ge[g].maxLeben = ge[g].maxLeben * 5 / 2, melde(EA::HofDicker, ge[g].pos);
    }
    for (int k = 0; k < HOF_PLAETZE; k++) {
        auto& t = h.turm[size_t(k)];
        if (!t.stufe || --t.laed > 0) continue;
        t.laed = hofWirkt(k) ? LAEDT[int(t.art)] * (t.stufe > 1 ? 9 : 10) / 10 : 6;
    }
    if (h.torte + traegt <= 0) {
        if (stufe == Stufe::Leicht && std::any_of(h.turm.begin(), h.turm.end(), [](auto& t) { return t.stufe > 0; }))
            h.torte = 1;  // auf Leicht findet sich immer noch ein Stück, sobald ein Turm steht
        else {
            melde(EA::HofLeer, hofTorteOrt(f));
            neuerVersuch();
            return true;
        }
    }
    if (offen || da) return true;
    melde(EA::HofGeschafft, feldMitte(), float(s.runde), El::Kein, {float(h.torte), float(h.voll)});
    if (s.runde == HOF_RUNDEN) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, 10);
        h.fertig = 1;
        return true;
    }
    haltepunkt = s.runde++;
    h.torte = std::min(h.voll, h.torte + 2);  // der Hofmusiker schiebt zwei frische Stücke nach
    hofRunde();
    melde(EA::SpielRunde, feldMitte(), float(s.runde));
    return true;
}
// Freunde tragen Kisten an den Weg, der dran ist, und läuten, wenn alles steht. Alles andere ist gewöhnlicher Kampf
bool Welt::hofComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    if (!hofLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    const auto& h = hof;
    const auto& f = plan.kampf[size_t(kampf)].f;
    if (h.fertig) return e = Eingabe{}, true;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - p.pos;
        if (laenge(d) <= reicht) return e.weg = d * .05f, true;
        e.weg = norm(d);
        for (int n = 0; n < HOF_PLAETZE; n++) {  // um fertige Türme herum
            const V2 a = hofPlatzOrt(f, n) - p.pos, quer{-e.weg.z, e.weg.x};
            const float vorn = punkt(a, e.weg), seite = punkt(a, quer);
            if (h.turm[size_t(n)].stufe && laenge(a + p.pos - hin) > .5f && vorn > 0 && vorn < 2.4f && std::fabs(seite) < 1.5f)
                e.weg = norm(e.weg + quer * (seite > 0 ? -1.2f : 1.2f));
        }
        return false;
    };
    if (const int k = hofTraegt(i); k >= 0) {
        e = Eingabe{};
        int platz = -1;
        float best = 1e9f;
        for (int n = 0; n < HOF_PLAETZE; n++) {
            const int wie = hofPasst(n, h.kiste[size_t(k)].art);
            if (wie < 0) continue;
            float wert = laenge(hofPlatzOrt(f, n) - p.pos) * .3f + (wie == 1 ? 0.f : wie == 0 ? 4.f : 40.f) + (n > 11 ? 5.f : n > 7 ? 2.f : 0.f);
            for (int s = 0; s < i; s++)
                if (const int o = hofTraegt(s); o >= 0 && laenge(sp[s].pos - hofPlatzOrt(f, n)) < 5) wert += 6;
            if (wert < best) best = wert, platz = n;
        }
        if (platz < 0) return e.sprung = takt % 20 < 3, true;
        if (lauf(hofPlatzOrt(f, platz), 1.75f)) e.sprung = takt % 20 < 3;
        return true;
    }
    int hin = -1;  // nimmt die nächste Kiste, zu der keiner näher ist. Ein Mensch hat nur die ersten acht Sekunden Vorrang
    float nah = 1e9f;
    for (size_t k = 0; k < h.kiste.size(); k++) {
        if (h.kiste[k].wer >= 0) continue;
        const float d = laenge(h.kiste[k].pos - p.pos);
        bool frei = true;
        for (int s = 0; s < MAX_SPIELER; s++)
            frei &= s == i || !sp[s].aktiv || (!sp[s].computer && h.t > 8 * TAKT) || sp[s].z == SZ::Blase || hofTraegt(s) >= 0 || laenge(h.kiste[k].pos - sp[s].pos) > d + (s < i ? 0.f : .01f);
        if (frei && d < nah) nah = d, hin = int(k);
    }
    if (hin >= 0 && (!h.los || nah < 5)) {
        e = Eingabe{};
        if (lauf(h.kiste[size_t(hin)].pos, 1.3f)) e.sprung = takt % 20 < 3;
        return true;
    }
    if (h.los) return false;
    e = Eingabe{};
    bool mensch = false, erster = true;  // mit Menschen läutet er erst, wenn die es eine Weile nicht tun
    for (int s = 0; s < MAX_SPIELER; s++) mensch |= sp[s].aktiv && !sp[s].computer, erster &= s >= i || !sp[s].aktiv || !sp[s].computer || sp[s].z == SZ::Blase;
    if (erster && !h.laeutet && h.bereit > (mensch ? 8 * TAKT : TAKT) && lauf(hofGlockeOrt(f), 1.6f)) e.sprung = takt % 20 < 3;
    return true;
}
}  // namespace sim
