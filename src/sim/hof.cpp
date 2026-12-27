// 4-3 „Unser Hof": Türme bauen und die Torte beschützen. Vor jeder der vier Wellen bringt ein Karren Turmkisten. Mit Y aufheben, auf
// einen runden Bauplatz stellen, schon steht der Turm: Die Armbrust schießt, der Leimtopf macht langsam, die Trommel stößt zurück.
// Dieselbe Kiste noch einmal macht ihn größer. Haut ein Held auf einen Turm, arbeitet er sofort und kräftiger. Die Gegner wollen nur
// Torte: Wer ein Stück hat, läuft damit denselben Weg zurück. Wer ihn fängt, bekommt es wieder
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int STUECKE[STUFEN] = {10, 8, 7, 6}, BAUZEIT[STUFEN] = {35 * TAKT, 28 * TAKT, 24 * TAKT, 20 * TAKT};
constexpr float EILIG[STUFEN] = {.85f, 1.1f, 1.25f, 1.4f};
constexpr float ZAHL[STUFEN] = {.7f, 1, 1.25f, 1.5f}, MEHR[4] = {.75f, 1.05f, 1.85f, 2.5f};
constexpr float SCHUSS_WEIT = 7.6f, TROMMEL_STOSS = 4.6f, NAH = 2.1f;
constexpr int LAUTE = 75, WARTET = 45;  // vor dem Los läutet die Glocke. So lange hört ein Turm nicht auf den nächsten Schlag
static const V2 WEG[HOF_WEGE][5] = {{{33, -7.4f}, {20.5f, -7.4f}, {13, -3.4f}, {8.4f, 0}, {5.6f, 0}},
                                    {{33, 0}, {20.5f, 0}, {13, 0}, {8.4f, 0}, {5.6f, 0}},
                                    {{33, 7.4f}, {20.5f, 7.4f}, {13, 3.4f}, {8.4f, 0}, {5.6f, 0}}};
static const V2 PLATZ[HOF_PLAETZE] = {{17.2f, -2.8f}, {17.2f, 2.8f}, {25, -3.7f}, {25, 3.7f}, {11.4f, -6.6f}, {11.4f, 6.6f}};
static V2 rel(const Flaeche& f, V2 o) { return {f.a.x + o.x, f.mitte().z + o.z}; }
V2 hofTorteOrt(const Flaeche& f) { return rel(f, {4, 0}); }
V2 hofPlatzOrt(const Flaeche& f, int k) { return rel(f, PLATZ[k]); }
V2 hofKisteOrt(const Flaeche& f, int k) { return rel(f, k < 4 ? V2{2.4f + 1.9f * float(k), 6.7f} : V2{2.4f + 1.9f * float(k - 4), 8.6f}); }
float hofWegLang(int weg) {
    float l = 0;
    for (int k = 0; k < 4; k++) l += laenge(WEG[weg][k + 1] - WEG[weg][k]);
    return l;
}
V2 hofWegOrt(const Flaeche& f, int weg, float s) {  // s Meter ab dem Tor
    for (int k = 0; k < 4; k++) {
        const V2 d = WEG[weg][k + 1] - WEG[weg][k];
        const float l = laenge(d);
        if (s <= l || k == 3) return rel(f, WEG[weg][k] + norm(d) * std::clamp(s, 0.f, l));
        s -= l;
    }
    return {};
}
float hofWegBei(const Flaeche& f, int weg, V2 p) {  // so weit ist jemand an dieser Stelle auf dem Weg
    float best = 1e9f, wo = 0, davor = 0;
    for (int k = 0; k < 4; k++) {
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
int Welt::hofBauzeit() const { return hof.los ? 0 : std::max(0, BAUZEIT[int(stufe)] - hof.t); }
float Welt::hofBauRest() const { return float(hofBauzeit()) / float(BAUZEIT[int(stufe)]); }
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
    static const HT BRINGT[4][3] = {{HT::Armbrust, HT::Armbrust, HT::Leim}, {HT::Leim, HT::Armbrust, HT::Trommel}, {HT::Trommel, HT::Armbrust, HT::Leim}, {HT::Leim, HT::Trommel, HT::Trommel}};
    h.vorher = h.turm, h.kisteVorher = h.kiste;
    for (int k = 0; k < (n > 2 ? 3 : 2); k++) {  // von jeder Art gerade viele: So geht am Ende alles auf
        HofKiste q;
        q.art = BRINGT[r][k];
        for (int o = 0; o < 9; o++) {  // der erste Stellplatz, an dem noch nichts steht
            q.pos = hofKisteOrt(plan.kampf[size_t(kampf)].f, o);
            if (std::none_of(h.kiste.begin(), h.kiste.end(), [&](auto& a) { return laenge(a.pos - q.pos) < 1; })) break;
        }
        h.kiste.push_back(q);
    }
    h.wege = r == 0 ? 2 : r == 1 ? (h.saat & 1 ? 3 : 6) : n == 1 ? 5 : 7;
    h.t = h.los = 0, h.gast.clear();
    std::vector<int> offen;
    for (int k = 0; k < HOF_WEGE; k++)
        if (h.wege >> k & 1) offen.push_back(k);
    const float viel[4] = {12, 20, 28, 26};
    const int wie = std::max(3, int(std::lround(viel[r] * ZAHL[st] * MEHR[n - 1] * (hart() ? 1.f : std::max(.6f, 1 - .12f * pech)))));
    // Sie kommen in Trupps zu viert, in jeder Runde auf mehr Wegen zugleich
    const int pause = (210 - 20 * st - 6 * n) * (r > 1 ? 5 : 4) / 4;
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
    for (auto& t : h.turm) t.laed = 60, t.ruht = 0;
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
        if (b < 0) return false;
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
bool Welt::hofWirkt(int platz, int wer) {  // der Turm arbeitet einmal. wer: der Held, der draufgehauen hat
    auto& h = hof;
    auto& t = h.turm[size_t(platz)];
    const auto& f = plan.kampf[size_t(kampf)].f;
    const V2 o = hofPlatzOrt(f, platz);
    const bool stark = wer >= 0;
    const float mass = float(w.gegner[int(Art::Knochling)].leben) * w.stufe[int(stufe)].leben;  // mit mehr Helden halten die Gegner mehr aus, die Türme bleiben gleich stark
    if (t.art == HT::Armbrust) {
        int zahl = 0;
        const int soll = stark ? 2 : 1;
        uint64_t schon = 0;
        for (int m = 0; m < soll; m++) {
            int b = -1;
            float vorn = -1;
            for (int g = 0; g < MAX_GEGNER; g++) {
                const auto& q = ge[g];
                if (!q.lebt || q.z == GZ::Entsteht || dahin(q) || q.dieb < 5 || schon >> g & 1 || laenge(q.pos - o) > SCHUSS_WEIT) continue;
                const float s = q.dieb == 6 ? 100 - hofWegBei(f, q.jagt, q.pos) : hofWegBei(f, q.jagt, q.pos);
                if (s > vorn) vorn = s, b = g;
            }
            if (b < 0) break;
            schon |= 1ull << b, zahl++;
            HofBolzen s;
            s.von = o, s.ziel = b, s.nach = ge[b].pos, s.wer = wer, s.schaden = std::max(1, int(std::lround(mass * (t.stufe > 1 ? .52f : .34f) * (stark ? 1.5f : 1.f))));
            h.bolzen.push_back(s);
            t.blick = norm(ge[b].pos - o);
        }
        if (!zahl) return false;
        melde(EA::HofSchuss, o, float(platz), El::Kein, t.blick);
        return true;
    }
    const float weit = (t.art == HT::Leim ? LEIM_BREIT + 1 : TROMMEL_STOSS) + (t.stufe > 1 ? .8f : 0) + (stark ? .5f : 0);
    int zahl = 0;
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& q = ge[g];
        if (!q.lebt || q.z == GZ::Entsteht || dahin(q) || q.dieb < 5 || (t.art == HT::Leim && !hofLeimReicht(platz, q.jagt)) || laenge(q.pos - (t.art == HT::Leim ? hofLeimOrt(platz, q.jagt) : o)) > weit) continue;
        zahl++;
        if (t.art == HT::Trommel) {  // den Weg zurück. Wer Torte trägt, fliegt aus dem Tritt
            const float s = hofWegBei(f, q.jagt, q.pos), schwer_ = schwer(q.art) ? .5f : 1.f;
            const V2 zurueck = q.dieb == 6 ? q.pos - o : hofWegOrt(f, q.jagt, s - 2) - q.pos;
            q.schub = norm(laenge(zurueck) > .01f ? zurueck : V2{1, 0}) * ((stark ? 19.f : 13.f) + (t.stufe > 1 ? 3 : 0)) * schwer_;
            if (stark || q.dieb == 6) betaeube(g, int(50 * schwer_));
            if (stark) schadeGegner(g, std::max(1, int(std::lround(mass * .2f))), q.schub, 0, wer, Ha::Neben);  // sonst wirft er ihn ewig zurück
        } else if (stark && q.donnerRuhe <= 0)
            betaeube(g, schwer(q.art) ? 45 : 90), q.donnerRuhe = 260;  // klebt fest, danach eine Weile nicht mehr
    }
    if (zahl && wer >= 0) gutschrift(wer, 2);
    if (zahl || stark) melde(t.art == HT::Trommel ? EA::HofBumm : EA::HofPlatsch, o, float(platz), El::Kein, {weit, stark ? 1.f : 0.f});
    return zahl > 0 || stark;
}
// Der Leim läuft auf die nächste Stelle des Weges
V2 Welt::hofLeimOrt(int platz, int weg) const {
    const auto& f = plan.kampf[size_t(kampf)].f;
    return hofWegOrt(f, weg, hofWegBei(f, weg, hofPlatzOrt(f, platz)));
}
bool Welt::hofLeimReicht(int platz, int weg) const { return laenge(hofLeimOrt(platz, weg) - hofPlatzOrt(plan.kampf[size_t(kampf)].f, platz)) < 4.6f; }
float Welt::hofLeim(const Gegner& g) const {  // so langsam wird er hier
    float mal = 1;
    if (hofLaeuft() && g.dieb >= 5)
        for (int k = 0; k < HOF_PLAETZE; k++)
            if (const auto& t = hof.turm[size_t(k)]; t.stufe && t.art == HT::Leim && hofLeimReicht(k, g.jagt) && laenge(hofLeimOrt(k, g.jagt) - g.pos) < LEIM_BREIT + (t.stufe > 1 ? .8f : 0))
                mal = std::min(mal, t.stufe > 1 ? .4f : .55f);
    return mal;
}
void Welt::hofSchlag(int i) {  // A neben einem Turm
    for (int k = 0; k < HOF_PLAETZE; k++) {
        auto& t = hof.turm[size_t(k)];
        if (!t.stufe || t.ruht > 0 || laenge(hofPlatzOrt(plan.kampf[size_t(kampf)].f, k) - sp[i].pos) > NAH) continue;
        t.ruht = WARTET, t.hau = 20;
        if (!hofWirkt(k, i)) melde(EA::HofKlonk, hofPlatzOrt(plan.kampf[size_t(kampf)].f, k), float(k));
        return;
    }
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
        h.torte -= nimmt, g.zahl = nimmt, g.dieb = 6;  // nichts mehr da: Er zieht leer wieder ab, sonst stehen sie im Weg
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
    g.pos = g.pos + d * (std::min(3.1f, lauftempo(g)) * EILIG[int(stufe)] * (g.dieb == 6 ? .85f : 1.f) * hofLeim(g) * DT);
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
    for (auto& t : h.turm) t.hau = std::max(0, t.hau - 1), t.ruht = std::max(0, t.ruht - 1);
    if (helfer && !h.engel) h.engel = true, h.voll += 2, h.torte += 2;  // der Schutzengel bringt zwei Stücke mit
    if (h.fertig) return h.bolzen.clear(), ++h.fertig < HOF_FERTIG;
    for (auto& b : h.bolzen) {
        b.t++;
        const bool da = ge[b.ziel].lebt && !dahin(ge[b.ziel]);
        if (da) b.nach = ge[b.ziel].pos;
        if (b.t < HofBolzen::FLUG || !da) continue;
        schadeGegner(b.ziel, b.schaden, b.nach - b.von, 3, b.wer, Ha::Neben);
    }
    h.bolzen.erase(std::remove_if(h.bolzen.begin(), h.bolzen.end(), [](auto& b) { return b.t >= HofBolzen::FLUG; }), h.bolzen.end());
    if (!h.los) {  // bauen: Alles steht oder die Zeit ist um
        const bool alles = h.kiste.empty();
        h.bereit = alles ? h.bereit + 1 : 0;
        const int rest = std::min(alles ? std::max(0, LAUTE + 40 - h.bereit) : 1 << 20, hofBauzeit());
        if (rest <= LAUTE && rest % 25 == 0 && rest) melde(EA::HofGlocke, feldMitte(), float(rest / 25));
        if (rest > 0) return true;
        h.los = 1, h.t = 0;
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
        if (!t.stufe || t.art == HT::Leim || --t.laed > 0) continue;
        t.laed = hofWirkt(k, -1) ? (t.art == HT::Armbrust ? 72 : 170) * (t.stufe > 1 ? 7 : 10) / 10 : 8;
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
// Freunde tragen Kisten an den Weg, der dran ist, und hauen Türme. Alles andere ist gewöhnlicher Kampf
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
            float wert = laenge(hofPlatzOrt(f, n) - p.pos) * .3f + (wie == 1 ? 0.f : wie == 0 ? 4.f : 40.f) + (n > 3 ? 3.f : 0.f);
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
    if (!h.los) return e = Eingabe{}, true;
    if (gegnerBei(p.pos, 3, true)) return false;
    for (int k = 0; k < HOF_PLAETZE; k++) {  // steht er an einem Turm, haut er drauf, sobald jemand kommt
        const auto& t = h.turm[size_t(k)];
        const V2 o = hofPlatzOrt(f, k);
        if (!t.stufe || laenge(o - p.pos) > 7 || (i + k) % 2 || !gegnerBei(o, t.art == HT::Armbrust ? 7.f : 4.f, true)) continue;
        e = Eingabe{};
        if (lauf(o, 1.9f)) e.angriff = !t.ruht && takt % int(14 - 6 * koennen) < 3;
        return true;
    }
    return false;
}
}  // namespace sim
