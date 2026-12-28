// So kommen die Gegner: eine Welle oder ein Kampfplatz ist eine Liste von Schüben, im Abenteuer wie im Wellenmodus dieselbe. Plan: docs/ANSTURM.md
// Ein Schub kommt nach seiner Zeit, bei leerem Platz sofort. Alle laufen vom Rand herein, der letzte Schub ist der stärkste.
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int VORBOTE = 45, LEER = 40, DICHT = 10, SPERRE_WEG = 40;  // so lange staubt es vorher am Rand. So lange bleibt der Platz leer. So dicht laufen sie hintereinander
// So viel mehr oder weniger Zeit liegt zwischen den Schüben: im Abenteuer, im Wellenmodus
constexpr float RUHIG[2][STUFEN] = {{.95f, .65f, .4f, .16f}, {1.3f, 1.f, .85f, .7f}};
constexpr V2 RAUS[SEITEN] = {{1, 0}, {-1, 0}, {0, -1}, {0, 1}};      // rechts, links, hinten, vorn
constexpr float STURMFLUT = 1.45f;  // Hardcore in Welt 1 bis 6: Seit sie nacheinander hereinlaufen, müssen es mehr sein. Später hat jedes Level seine eigene Härte
struct Akt {
    float teil;       // Anteil an allen Kleinen
    float nach;       // Sekunden nach dem vorigen Schub
    int wo;           // 0 Hauptseite, 1 andere Seite, 2 von beiden
    bool gross;       // hier kommt ein Großer
};
const std::vector<Akt> DREHBUCH[] = {
    {{.32f, 0, 0, false}, {.18f, 5, 0, false}, {0, 5, 1, true}, {.5f, 10, 0, false}},                       // Schar, kleine Schar, ein Großer, starker Schluss
    {{.1f, 0, 0, false}, {.12f, 3, 0, false}, {.12f, 3, 1, true}, {.22f, 5, 0, false}, {.44f, 9, 2, false}},  // tröpfeln, dann ein Schwall
    {{.26f, 0, 0, false}, {.26f, 7, 1, true}, {.48f, 10, 2, false}},                                          // erst die eine Seite, dann die andere, dann beide
    {{0, 0, 0, true}, {.22f, 4, 0, false}, {.3f, 6, 1, false}, {.48f, 9, 0, false}}};                         // Große zuerst, Kleine hinterher
// Wer aus dem Boden, aus dem Nebel oder von der Decke kommt, taucht weiter auf seine Art auf
bool eigen(Art a) { return a == Art::Buddler || a == Art::Loewe || a == Art::Schnecke || a == Art::Nebelgeist || a == Art::Spinne; }
}  // namespace
V2 Welt::raus(int seite) const { return RAUS[seite & 3]; }

std::vector<Art> Welt::schar(int n, float mal) {
    std::vector<Art> r;
    float f = w.mehrAnzahl[size_t(mitspieler() - 1)] * w.stufe[int(stufe)].anzahl * arenaAnzahl() * mal;
    if (regel() == Rg::Riesen) f = std::sqrt(f);  // wenige, dafür groß
    if (hart() && amTor()) f *= .7f;  // Tor und Helden zugleich schützen ist schon schwer genug
    const auto& s = wellen()[size_t(n)];
    for (int a = 0; a < ARTEN; a++) {
        int m = s[size_t(a)] ? std::max(1, int(std::lround(s[size_t(a)] * f))) : 0;
        if (Art(a) == Art::Trommelmaus) m = std::min(m, 2);  // mehr hört man nicht heraus
        if (Art(a) == Art::Loewe) m = std::min(m, 3);        // jeder braucht Platz für seinen Trichter
        if (Art(a) == Art::Kroko || Art(a) == Art::Kroete || Art(a) == Art::Schwarm || Art(a) == Art::Schnecke || Art(a) == Art::Maulwurf || Art(a) == Art::Igel || Art(a) == Art::Spinne || Art(a) == Art::Kugelblitz) m = std::min(m, 4);
        if (Art(a) == Art::Hagelritter) m = std::min(m, 3);  // sonst fliegt zu viel zugleich
        if (Art(a) == Art::Papierdrache) m = std::min(m, (mitspieler() + 1) / 2);  // für jede Schnur braucht es zwei
        if (Art(a) == Art::Knoten) m = std::min(m, 3);  // jede ist 13 m lang
        if (Art(a) == Art::Mumie) m = std::min(m, 4);   // sonst sieht man die Bänder nicht mehr auseinander
        r.insert(r.end(), size_t(m), Art(a));
    }
    for (size_t i = r.size(); i > 1; i--) std::swap(r[i - 1], r[zufall.n() % i]);
    return r;
}
// Köpfe zählen am meisten, ein Zäher zählt etwas mehr
float Welt::schubKraft(const Schub& s) const {
    float r = 0;
    for (Art a : s.wer) r += 1 + float(w.gegner[size_t(a)].leben) / 14;
    for (Art a : s.grosse) r += 1.5f + float(w.gegner[size_t(a)].leben) / 9;
    return r;
}
// Hier geht der Weg weiter: am Rand des Platzes liegt draußen noch Boden
void Welt::lueckenSuchen() {
    luecken.clear();
    if (!level || kampf < 0) return;
    const auto& f = plan.kampf[size_t(kampf)].f;
    const V2 m = f.mitte(), h = f.halb();
    for (int s = 0; s < SEITEN; s++) {
        const V2 n = RAUS[s], q{std::fabs(n.z), std::fabs(n.x)};
        const float hin = s < 2 ? h.x : h.z, lang = s < 2 ? h.z : h.x;
        Luecke l{s, 0, -1};
        for (float t = -lang + .25f; t < lang; t += .5f) {
            const V2 o = m + n * (hin + 1.1f) + q * t;
            const bool frei = std::any_of(plan.boden.begin(), plan.boden.end(), [&](auto& b) { return b.drin(o); });
            if (frei) l.von = l.bis < l.von ? t - .25f : l.von, l.bis = t + .25f;
            if ((!frei || t + .5f >= lang) && l.bis > l.von) {
                if (l.bis - l.von > 1.2f) luecken.push_back(l);
                l.von = 0, l.bis = -1;
            }
        }
    }
    sperreVorn = lueckeVorn();
}
V2 Welt::lueckeOrt(const Luecke& l, float weit) const {
    const auto& f = plan.kampf[size_t(kampf >= 0 ? kampf : std::clamp(kampfZahl - 1, 0, int(plan.kampf.size()) - 1))].f;
    const V2 n = RAUS[l.seite], h = f.halb();
    return f.mitte() + n * ((l.seite < 2 ? h.x : h.z) + weit) + V2{std::fabs(n.z), std::fabs(n.x)} * ((l.von + l.bis) * .5f);
}
// Dort geht es nach dem Kampf weiter
int Welt::lueckeVorn() const {
    if (luecken.empty() || kampf < 0) return -1;
    const auto& f = plan.kampf[size_t(kampf)].f;
    int nr = int(plan.weg.size()) - 1;
    while (nr > 0 && !f.drin(plan.weg[size_t(nr)])) nr--;
    const V2 hin = nr + 1 < int(plan.weg.size()) && f.drin(plan.weg[size_t(nr)]) ? plan.weg[size_t(nr + 1)] : plan.ziel;
    int b = 0;
    for (size_t k = 1; k < luecken.size(); k++)
        if (laenge(lueckeOrt(luecken[k], 0) - hin) < laenge(lueckeOrt(luecken[size_t(b)], 0) - hin)) b = int(k);
    return b;
}
// Reicht nasser Sand bis an den hinteren Rand des Platzes, liegt dahinter das Meer
bool Welt::vomMeer() const {
    if (!level || kampf < 0) return false;
    const auto& f = plan.kampf[size_t(kampf)].f;
    return std::any_of(plan.watt.begin(), plan.watt.end(), [&](auto& q) { return q.a.z < f.a.z + .5f && q.a.x < f.mitte().x && q.b.x > f.mitte().x; });
}
// Woher eine Schar kommt: am liebsten über die Sperre, sonst über den Zaun. Mauern und Wasser meiden sie
int Welt::seiteWaehlen(int nicht) {
    if (amTor()) return 0;  // links steht das Tor
    std::array<int, SEITEN> los{};
    if (!level || plan.arena) los = {4, 3, 3, 0};
    else {
        const int vorn = lueckeVorn();
        for (size_t k = 0; k < luecken.size(); k++) los[size_t(luecken[k].seite)] += int(k) == vorn ? 5 : 3;
        const V2 m = feldMitte();
        const bool wiese = plan.hoehle || plan.wueste || (!plan.ohneWiese() && !plan.burg && !plan.strand && !plan.wolke && m.x < plan.burgAb && m.x < plan.strandAb && m.x < plan.tischAb);
        // An den Gleisen entlang kommen mehr von hinten: So räumen die Loren mit auf
        if (wiese) los[2] += std::any_of(plan.gleis.begin(), plan.gleis.end(), [&](auto& g) { return std::fabs(g.a.x - m.x) < feldHalb().x; }) ? 7 : 3;
        else if (luecken.empty()) los = {4, 3, 3, 0};
        if (vomMeer()) los[2] += 6;  // am Strand steigen sie aus dem Wasser
        if (los[0] + los[1] + los[2] > 0) los[3] = 0;  // vorn stünden sie hinter den Spielerfeldern: nur, wenn es keine andere Seite gibt
    }
    if (nicht >= 0) los[size_t(nicht)] = 0;
    int alle = 0;
    for (int n : los) alle += n;
    if (!alle) return nicht >= 0 ? nicht : 0;
    int k = int(zufall.n() % uint32_t(alle));
    for (int s = 0; s < SEITEN; s++)
        if ((k -= los[size_t(s)]) < 0) return s;
    return 0;
}

// Aus einer Schar werden Schübe nach einem Drehbuch, nie zweimal hintereinander nach demselben
void Welt::schuebeAus(std::vector<Art> wer, std::vector<Art> grosse, int nr, bool erste) {
    buch = buch < 0 ? int(zufall.n() % 4) : (buch + 1 + int(zufall.n() % 3)) % 4;
    const int haupt = erste && lueckeVorn() >= 0 ? luecken[size_t(lueckeVorn())].seite : seiteWaehlen(-1), andere = seiteWaehlen(haupt);
    const bool zwei = arenaDa() ? arenaWelle() > 2 : nr > 0;  // am Anfang nur von einer Seite
    const int neu = kampf >= 0 ? plan.kampf[size_t(kampf)].neu : -1;
    if (neu >= 0) std::stable_partition(wer.begin(), wer.end(), [&](Art a) { return int(a) == neu; });  // wer neu ist, kommt zuerst, solange sein Name noch dasteht
    if (grosse.empty() && wer.size() > 7) {  // sonst ist der Zäheste aus der Schar der Große
        const auto z = std::max_element(wer.begin(), wer.end(), [&](Art a, Art b) { return w.gegner[size_t(a)].leben < w.gegner[size_t(b)].leben; });
        if (int(*z) != neu && w.gegner[size_t(*z)].leben >= 16) grosse.push_back(*z), wer.erase(z);
    }
    const bool stark = arenaDa() && !starke.empty();
    const float ruhig = RUHIG[arenaDa() != nullptr][int(stufe)] / (arenaDa() ? 1.f : 1 + .12f * float(mitspieler() - 1));  // zu mehreren ist ein Platz schneller leer
    std::vector<Schub> neue;
    if (wer.size() < 5 && !stark) {  // eine Handvoll kommt auf einmal
        neue.push_back({0, haupt, -1, nr, wer, {}});
        neue[0].wer.insert(neue[0].wer.end(), grosse.begin(), grosse.end());
    } else {
        std::vector<Akt> akte = DREHBUCH[buch];
        if (wer.size() < 10 && !stark) akte = {{.4f, 0, 0, false}, {.6f, 7, 1, true}};
        const size_t alle = wer.size();
        size_t bis = 0, gross = 0, stellen = 0;
        for (auto& a : akte) stellen += a.gross;
        float summe = 0;
        for (size_t k = 0; k < akte.size(); k++) {
            const auto& a = akte[k];
            summe += a.teil;
            const size_t ende = k + 1 == akte.size() ? alle : std::min(alle, size_t(std::lround(summe * float(alle))));
            Schub s{int(a.nach * TAKT * ruhig), a.wo == 1 && zwei ? andere : haupt, a.wo == 2 && zwei ? andere : -1, nr, {wer.begin() + long(bis), wer.begin() + long(ende)}, {}};
            bis = ende;
            if (a.gross && gross < grosse.size()) {
                if (stark) s.grosse.push_back(grosse[gross++]);
                else s.wer.push_back(grosse[gross++]);
            }
            if (k + 1 == akte.size())
                for (; gross < grosse.size(); gross++) (stark ? s.grosse : s.wer).push_back(grosse[gross]);
            if (!s.wer.empty() || !s.grosse.empty()) neue.push_back(s);
        }
    }
    if (arenaDa())  // im Wellenmodus kommt jeder Schub von woanders, ab Welle 3 oft von zwei Seiten zugleich
        for (size_t k = 1; k < neue.size(); k++) {
            neue[k].seite = seiteWaehlen(neue[k - 1].seite);
            neue[k].seite2 = zwei && neue[k].wer.size() > 3 && (k % 2 || k + 1 == neue.size()) ? seiteWaehlen(neue[k].seite) : -1;
        }
    else if (nr > 0)  // im Abenteuer ab der zweiten Schar nie zweimal nacheinander von derselben Seite
        for (size_t k = 0; k < neue.size(); k++)
            if (const int vor = k ? neue[k - 1].seite : schuebe.empty() ? -1 : schuebe.back().seite; neue[k].seite == vor && neue[k].seite2 < 0) neue[k].seite = seiteWaehlen(vor);
    if (!schuebe.empty()) neue[0].nach = int(8 * TAKT * ruhig);
    schuebe.insert(schuebe.end(), neue.begin(), neue.end());
}
void Welt::schuebePlanen() {
    schuebe.clear(), warteschlange.clear();
    schub = schubUhr = schubLeer = schubWarnt = 0;
    const bool arena = arenaDa(), allein = arena || !level;
    int bis = allein ? welle + 1 : int(wellen().size());
    if (!allein && plan.kampf[size_t(kampf)].parade > welle) bis = std::min(bis, plan.kampf[size_t(kampf)].parade);
    for (int n = welle; n < bis; n++) {
        std::vector<Art> wer = schar(n, hart() && !allein && plan.nummer < "7" ? STURMFLUT : 1);
        for (int k = arena ? arenaWelle() < 3 ? 5 : arenaWelle() < 10 ? 8 : 6 : 0; k > 0; k--) {  // im Wellenmodus ist jede Welle so lang wie sechs bis neun Scharen. Ab 11 sind die Scharen selbst schon groß
            const auto mehr = schar(n, .8f);
            wer.insert(wer.end(), mehr.begin(), mehr.end());
        }
        if (arena && arenaWelle() > 9) {  // wer so weit ist, räumt dichte Scharen schnell weg, zu mehreren erst recht
            const auto mehr = schar(n, .3f + .25f * float(mitspieler() - 1) + .15f * float(int(stufe)));
            wer.insert(wer.end(), mehr.begin(), mehr.end());
        }
        for (size_t mal = !arena || wer.size() < 14 ? 1 : wer.size() < 24 ? 2 : 3; mal > 1; mal--) {  // mehrere Drehbücher hintereinander: länger statt nur dichter. Die Großen kommen im letzten
            const std::vector<Art> vorn(wer.begin(), wer.begin() + long(wer.size() * 4 / (4 * mal + 1)));
            wer.erase(wer.begin(), wer.begin() + long(vorn.size()));
            std::vector<Art> grosse;
            grosse.swap(starke), schuebeAus(vorn, {}, n, false), grosse.swap(starke);
        }
        schuebeAus(wer, starke, n, n == welle && !arena);
    }
    starke.clear();
    schlussStark();
}
// Der letzte Schub ist immer der stärkste: Reicht es nicht, wechseln ein paar aus dem stärksten anderen hinüber
void Welt::schlussStark() {
    while (schuebe.size() > 1) {
        auto& ende = schuebe.back();
        size_t k = 0;
        for (size_t i = 1; i + 1 < schuebe.size(); i++)
            if (schubKraft(schuebe[i]) > schubKraft(schuebe[k])) k = i;
        if (schubKraft(schuebe[k]) < schubKraft(ende)) return;
        auto& s = schuebe[k];
        if (!s.wer.empty()) ende.wer.push_back(s.wer.back()), s.wer.pop_back();
        else ende.grosse.push_back(s.grosse.back()), s.grosse.pop_back();
        if (s.wer.empty() && s.grosse.empty()) {
            const int nach = s.nach;
            schuebe.erase(schuebe.begin() + long(k));
            if (!k) schuebe[0].nach = nach;
        }
    }
}
bool Welt::kommtNoch() const { return !warteschlange.empty() || !starke.empty() || schub < int(schuebe.size()); }
std::vector<Art> Welt::kommenNoch() const {
    std::vector<Art> r(warteschlange.rbegin(), warteschlange.rend());
    r.insert(r.end(), starke.begin(), starke.end());
    for (size_t k = size_t(schub); k < schuebe.size(); k++)
        for (auto* l : {&schuebe[k].wer, &schuebe[k].grosse}) r.insert(r.end(), l->begin(), l->end());
    return r;
}
int Welt::schubGrenze() const {  // so viele passen zugleich auf den Platz
    const int n = mitspieler();
    if (boss.art != BA::Keiner) return 3 + 2 * n;
    return std::array{6, 9, 11, 13}[size_t(stufe)] + std::array{2, 3, 3, 3}[size_t(stufe)] * n;
}
// Außen erscheinen, hereinlaufen. Bis er drinnen ist, trifft ihn nichts, und er tut nichts
int Welt::laeuftHerein(Art a, int seite, V2 ort, bool gross) {
    const V2 m = feldMitte(), h = feldHalb();
    if (eigen(a)) {  // taucht drinnen auf, aber nie vor den Füßen eines Helden
        V2 o = m;
        float best = -1;
        for (int k = 0; k < 10; k++) {
            const V2 q = m + V2{zufall.f(-.85f, .85f) * h.x, zufall.f(-.8f, .8f) * h.z};
            float nah = 1e9f;
            for (auto& p : sp)
                if (p.aktiv) nah = std::min(nah, laenge(p.pos - q));
            if (nah = std::min(nah, 5.f + zufall.f(0, 3)); nah > best) best = nah, o = q;
        }
        return erzeuge(a, o);
    }
    const V2 n = RAUS[seite], q{std::fabs(n.z), std::fabs(n.x)};
    const float hin = seite < 2 ? h.x : h.z, lang = seite < 2 ? h.z : h.x, breit = gross ? 1.f : schubBreit;
    float von = -lang + 1.2f, bis = lang - 1.2f, best = -1, t = 0;
    for (auto& l : luecken)
        if (l.seite == seite) {
            if (const float s = punkt(ort - m, q); s >= l.von && s <= l.bis) von = l.von + .6f, bis = std::max(von, l.bis - .6f);
        }
    for (int k = 0; k < 8; k++) {  // wer im Weg steht, wird nicht umgerannt
        const float s = std::clamp(punkt(ort - m, q) + zufall.f(-breit, breit) * (1 + .4f * float(k)), von, bis);
        const V2 innen = m + n * (hin - 1.4f) + q * s;
        float nah = 2;
        for (auto& p : sp)
            if (p.aktiv) nah = std::min(nah, laenge(p.pos - innen));
        if (nah > best) best = nah, t = s;
        if (nah >= 2) break;
    }
    const int i = erzeuge(a, m + n * hin + q * t);
    if (i < 0) return i;
    auto lauf = [&](int k, float neben) {
        auto& g = ge[size_t(k)];
        const float s = std::clamp(t + neben, von - .4f, bis + .4f), aus = zufall.f(2.8f, 3.6f);
        g.von = m + n * (hin + aus) + q * s, g.nach = m + n * (hin - 1.4f) + q * s;
        g.pos = g.von, g.blick = n * -1.f, g.t = 60;  // t: längst fertig gewachsen
        g.dauer = int((aus + 1.4f) / (std::max(3.4f, lauftempo(g) * 1.4f) * DT)), g.kommt = 1;
    };
    lauf(i, 0);
    if (ge[size_t(i)].paar >= 0) lauf(ge[size_t(i)].paar, 1.1f);
    return i;
}
bool Welt::laeuftEin(int i) {
    auto& g = ge[size_t(i)];
    if (!g.kommt) return false;
    g.t++;
    const float u = std::min(1.f, float(++g.kommt) / float(g.dauer));
    g.pos = g.von + (g.nach - g.von) * u, g.schub = {};
    if (u >= 1) g.kommt = 0, g.z = GZ::Laeuft, g.t = 0, g.dauer = 1, g.von = g.nach = {}, melde(EA::Drin, g.pos, float(i));
    return true;
}
void Welt::schubTakt() {
    const bool chef = boss.art != BA::Keiner;
    if (chef && (boss.z == BZ::Auftritt || boss.z == BZ::Wandel || boss.z == BZ::Befreit)) return;
    const int da = gegnerzahl();
    schubUhr++;
    if (!warteschlange.empty() || !starke.empty()) {
        if (takt % DICHT || da >= schubGrenze()) return;
        const int s = schubSeite[1] >= 0 && ++schubNr % 2 ? 1 : 0;
        if (!starke.empty()) {  // der Große stapft voran
            const int g = laeuftHerein(starke.back(), schubSeite[size_t(s)], schubOrt[size_t(s)], true);
            if (g < 0) return;
            auto& q = ge[size_t(g)];
            const bool golem = riesig(q.art);  // die sind schon groß
            q.gross = true, q.mal *= golem ? 1.f : 1.5f, q.dick = golem ? 0 : .32f, q.leben = q.maxLeben = golem ? q.maxLeben : q.maxLeben * 5 / 2;
            melde(EA::Starker, q.pos, float(int(q.art)));
            starke.pop_back();
        } else if (laeuftHerein(warteschlange.back(), schubSeite[size_t(s)], schubOrt[size_t(s)]) >= 0) warteschlange.pop_back();
        return;
    }
    if (schub >= int(schuebe.size())) return;
    const auto& s = schuebe[size_t(schub)];
    if (!schubWarnt) {
        schubLeer = da > (chef ? 2 : 0) ? 0 : schubLeer + 1;
        if (schubUhr < s.nach && schubLeer < LEER) return;
        schubWarnt = VORBOTE;
        schubSeite = {s.seite, s.seite2};
        for (size_t k = 0; k < 2; k++)
            if (const int sei = schubSeite[k]; sei >= 0) {
                const V2 m = feldMitte(), h = feldHalb(), n = RAUS[sei], q{std::fabs(n.z), std::fabs(n.x)};
                float t = zufall.f(-.6f, .6f) * (sei < 2 ? h.z : h.x);
                std::vector<Luecke> dort;
                for (auto& l : luecken)
                    if (l.seite == sei) dort.push_back(l);
                if (!dort.empty() && (dort.size() > 1 || sei < 2 || zufall.n() % 3)) {
                    const auto& l = dort[zufall.n() % dort.size()];
                    t = (l.von + l.bis) * .5f;
                    if (const float frei = (l.bis - l.von) * .5f - 2; frei > 0) t += zufall.f(-1, 1) * frei;  // nicht immer dieselbe Stelle
                    if (sei < 2) t = std::max(l.von, std::min(t, h.z * .45f));  // weiter vorn verdecken sie die Spielerfelder
                }
                schubOrt[k] = m + n * (sei < 2 ? h.x : h.z) + q * t;
                melde(EA::SchubWarnt, schubOrt[k], schub + 1 == int(schuebe.size()) && schuebe.size() > 1 ? 1.f : 0.f, El::Kein, {float(sei), float(k)});
            }
        return;
    }
    if (--schubWarnt) return;
    if (s.welle > welle) scharWeiter(s.welle);
    warteschlange.assign(s.wer.rbegin(), s.wer.rend()), starke = s.grosse;
    schubBreit = std::clamp(1.4f + .32f * float(s.wer.size()), 2.f, 8.f);  // viele kommen auf breiter Front
    if (++schub == int(schuebe.size()) && schub > 1 && arenaDa() && !s.wer.empty())  // Luft holen vor dem letzten Schub
        for (auto& p : sp)
            if (p.aktiv && p.z != SZ::Blase) p.leben = std::min(p.maxLeben, p.leben + (stufe == Stufe::Leicht ? 1 : 2));
    schubUhr = schubLeer = 0;
}
// Abenteuer: ohne Pause geht es in die nächste Schar. Wer jetzt verliert, fängt hier wieder an
void Welt::scharWeiter(int n) {
    welle = n;
    for (auto& p : sp) {
        p.goldWeg = false;
        if (p.aktiv && p.z != SZ::Blase) p.leben = helfer ? p.maxLeben : std::min(p.maxLeben, p.leben + 2);
    }
    const auto& k = plan.kampf[size_t(kampf)];
    torHalt = std::min(torVoll, torHalt + w.tor.repariert);
    if (k.kraft != Kr::Keine && k.kraftWelle == n) kugelLegen(k.kraft, k.kraftOrt, false);
    trugStarten();
    if (const int a = k.neu; a >= 0 && wellen()[size_t(n)][size_t(a)] && std::none_of(wellen().begin(), wellen().begin() + n, [&](auto& s) { return s[size_t(a)] > 0; })) melde(EA::NeuDa, {}, float(a));
}
// ---------- Sperren: Im Abenteuer geht der Weg zu, solange gekämpft wird ----------
bool Welt::sperrt() const {
    return level && !plan.arena && kampf >= 0 && !gewonnen && !amTor() && plan.kampf[size_t(kampf)].spiel == SA::Keins && plan.kampf[size_t(kampf)].boss == BA::Keiner;
}
void Welt::sperrTakt() {
    if (sperrt()) {
        if (!sperre && !luecken.empty()) melde(EA::SperreZu, lueckeOrt(luecken[size_t(std::max(0, lueckeVorn()))], .9f));
        sperre = std::min(SPERRE_ZU, sperre + 1), sperreAuf = 0;
        return;
    }
    if (sperre == 0) return;
    if (!sperreAuf++ && !luecken.empty()) melde(EA::SperreAuf, lueckeOrt(luecken[size_t(std::clamp(sperreVorn, 0, int(luecken.size()) - 1))], .9f));
    if (sperreAuf > SPERRE_WEG) sperre = sperreAuf = 0;
}
int Welt::countdown() const { return arenaDa() && spiel.art == SA::Keins && plan.kampf[size_t(kampf)].spiel == SA::Keins && wellenPause > 0 ? (wellenPause + TAKT - 1) / TAKT : 0; }
}  // namespace sim
