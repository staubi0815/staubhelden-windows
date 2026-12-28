// Boss mit Ziel: Panzer aus Stücken, K.O. am Boden, Aufrappeln. Aufbau und wie man einen Boss einträgt: docs/BOSSBAUSTEIN.md
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
// ---------- Je Boss eine Zeile ----------
// Abenteuer: Ohne Aufgabe tut ihm nichts weh
static const ZielPlan PLAENE[] = {
    {BA::Schuettelbaum, {{ZS::Apfel, ZS::Apfel, ZS::Apfel}, {ZS::Baum}}, {{1}, {1}}, Art::Knochling},
    {BA::Knochenritter, {{ZS::Leuchter, ZS::Leuchter}, {ZS::Kopf, ZS::Kopf, ZS::Kopf}, {ZS::Leuchter, ZS::Kopf, ZS::Leuchter}}, {{0, 2}, {3, 2}, {0, 2, 3}}, Art::Knochling},
    {BA::Kanonengolems, {{ZS::Kugel, ZS::Kugel, ZS::Kugel}, {ZS::Turm, ZS::Turm, ZS::Turm}}, {{1}, {1}}, Art::Knochling},
    {BA::Einsiedler, {{ZS::Dach, ZS::Dach}, {ZS::Schloss, ZS::Schloss}, {ZS::Anker, ZS::Dach, ZS::Anker}}, {{0, 1}, {1}, {4}}, Art::Knochling},
    {BA::Drache, {{ZS::Knallfass, ZS::Knallfass}, {ZS::Funkenfass, ZS::Funkenfass}, {ZS::Knallfass, ZS::Funkenfass, ZS::Knallfass}}, {{0, 2}, {5}, {0, 2, 4, 1}}, Art::Knochling},
    {BA::Baumriese, {{ZS::Ast, ZS::Ast}, {ZS::Wurzel}, {ZS::Ast, ZS::Wurzel, ZS::Ast}}, {{2}, {2, 3}, {2, 3}}, Art::Kobold},
    {BA::Staubkoenig, {{ZS::Kristall, ZS::Kristall, ZS::Kristall}, {ZS::Faust, ZS::Faust}}, {{1, 0, 2}, {4, 5}}, Art::Knochling},
    {BA::Rasselina, {{ZS::Rassel}, {ZS::Rassel, ZS::Rassel}, {ZS::Rassel, ZS::Rassel}}, {{2}, {1, 2}, {1, 2}}, Art::Skorpion},  // siehe rkZieht
    {BA::Schleimkoenig, {{ZS::Pilz, ZS::Pilz, ZS::Pilz}, {ZS::Krone, ZS::Krone}, {ZS::Krone, ZS::Pilz, ZS::Pilz}}, {{0, 1, 2}, {0, 3}, {0, 1}}, Art::Schleim},
    {BA::Anklopfer, {{ZS::Seil}, {ZS::Falle}}, {{1, 2}, {1, 2}}, Art::Knochling},
    {BA::Wichtelturm, {{ZS::Schneekugel, ZS::Schneekugel}, {ZS::Schneekugel, ZS::Schneekugel}}, {{0, 1}, {2, 3, 0}}, Art::Wicht},
    {BA::Brummelyeti, {{ZS::Feuer, ZS::Feuer}, {ZS::Feuer, ZS::Feuer}, {ZS::Zapfen, ZS::Feuer, ZS::Zapfen}}, {{1, 2}, {1, 2}, {1, 2, 3}}, Art::Wicht},
    {BA::DreiWinde, {{ZS::Windsack, ZS::Kissen, ZS::Band}, {ZS::Windsack, ZS::Kissen, ZS::Band}, {ZS::Windsack, ZS::Kissen, ZS::Band}}, {{0}, {0}, {0}}, Art::Knochling},  // siehe wiWahl
};
// Arena: nur die großen Bosse, Welle 10, 20 und 31. Je Runde ein oder zwei Stücke, danach langes K.O. und normaler Kampf. Leere Zeile: in dieser Runde kein Panzer.
// Wer hier fehlt, kämpft in der Arena ganz ohne Panzer, auch wenn er oben steht
static std::vector<ZielPlan> ARENA = {
    {BA::Hammerhans, {{ZS::Helm}, {ZS::Helm}}, {{1, 0}, {0, 1, 2}}, Art::Knochling},
    {BA::Klunkerkoenig, {{ZS::Torte}, {ZS::Klunker, ZS::Klunker}, {ZS::Torte, ZS::Klunker}}, {{6, 0}, {6, 0, 3}, {6, 7, 3}}, Art::Knochling},
    {BA::Schleimkoenig, {{ZS::Pilz}, {ZS::Pilz}}, {{0, 1, 2}, {0, 1, 2}}, Art::Schleim},
};
// Mit diesem Angriff kommt die Gelegenheit zur Aufgabe. -1: Sie hängt an keinem
static int angriffFuer(ZS a) {
    switch (a) {
        case ZS::Apfel: return 0;
        case ZS::Baum: return 2;
        case ZS::Ast: return 1;
        case ZS::Wurzel: return 0;
        case ZS::Faust: return 3;
        case ZS::Krone: return KRONE_LOS;
        case ZS::Feuer:
        case ZS::Seil:
        case ZS::Falle: return 0;
        case ZS::Funkenfass: return 5;
        case ZS::Leuchter: return 4;
        case ZS::Kugel: return 0;
        case ZS::Turm: return 2;
        case ZS::Schloss: return 2;
        case ZS::Anker: return 5;
        default: return -1;
    }
}
// So lange dauert die Lücke höchstens, wenn dieser Angriff dazwischenkommt (Grundwert der Ansage, danach Takte)
constexpr int GELEGENHEIT = 6 * TAKT;

const ZielPlan* zielPlan(BA a, ZM art) {
    if (art == ZM::Voll) {
        for (auto& p : PLAENE)
            if (p.art == a) return &p;
    } else if (art == ZM::Leicht)
        for (auto& p : ARENA)
            if (p.art == a) return &p;
    return nullptr;
}
void zielTestPlan(const ZielPlan& p) { ARENA.push_back(p); }
int Welt::bossRunden() const {
    if (const auto* p = zielHier(); p && zielArt() == ZM::Voll) {
        int n = 0;
        for (auto& r : p->was) n += r[0] != ZS::Keine;
        return n;
    }
    return boss.art == BA::Einsiedler || boss.art == BA::Klunkerkoenig ? 3 : 2;  // die ziehen zweimal um
}
int Welt::zielStuecke() const {
    const auto* p = zielHier();
    int n = 0;
    if (p)
        for (ZS a : p->was[std::clamp(boss.phase, 0, ZIEL_RUNDEN - 1)]) n += a != ZS::Keine;
    return n;
}
int Welt::zielFertig() const {
    int n = 0;
    for (int k = 0; k < ZIEL_STUECKE; k++) n += boss.panzer.fertig >> k & 1;
    return n;
}
bool Welt::panzerDa() const { return zielFest() && (boss.z == BZ::Laeuft || boss.z == BZ::Angriff || boss.z == BZ::Luecke || boss.z == BZ::Klau); }
ZS Welt::aufgabe() const {
    if (!panzerDa()) return ZS::Keine;
    if (boss.art == BA::DreiWinde)
        if (const ZS z = wiAufgabe(); z != ZS::Keine) return z;
    const auto& r = zielHier()->was[std::clamp(boss.phase, 0, ZIEL_RUNDEN - 1)];
    for (int k = 0; k < ZIEL_STUECKE; k++)
        if (r[k] != ZS::Keine && !(boss.panzer.fertig >> k & 1)) return r[k];
    return ZS::Keine;
}
int Welt::koZeit() const {
    constexpr int T[STUFEN] = {480, 390, 330, 270};
    return T[int(stufe)] * (spielerzahl() == 1 ? 5 : 4) / 4 * (zielArt() == ZM::Leicht ? 3 : 2) / 2;  // allein ist man nicht so schnell da
}

// ---------- Je Aufgabe: worum es geht ----------
std::vector<ZielOrt> Welt::zielOrte() const {
    if (eigenerBoss()) return eigenOrte();
    if (boss.art == BA::DreiWinde) return wiOrte();
    if (boss.art == BA::Nimbus) return niOrte();
    std::vector<ZielOrt> o;
    switch (aufgabe()) {
        case ZS::Apfel:
            for (auto& f : gf)
                if (f.lebt && f.gold && f.t < f.ansage) o.push_back({f.pos, 1.2f, .8f, false});
            for (auto& g : ge)
                if (g.lebt && g.art == Art::Ball && g.sorte == BS::Gold) o.push_back({g.pos, 1.7f, .9f, true});
            break;
        case ZS::Baum:
            for (auto& d : dinge)
                if (d.art == DA::Baum && begehbar(d.pos, 1) && takt >= d.prall) o.push_back({d.pos, 4.4f, 1.5f, boss.z == BZ::Angriff && boss.angriff == 2});
            break;
        case ZS::Ast:
            for (int k : {0, 1})
                if (const int t = boss.teil[size_t(k + 1)]; t >= 0 && ge[size_t(t)].lebt)
                    o.push_back({ge[size_t(t)].pos, 2.1f, 1.3f, true, boss.panzer.ast[size_t(k)], astHerzen()});
            break;
        case ZS::Wurzel:
            for (auto& g : ge)
                if (g.lebt && g.art == Art::Wurzel && g.knoten < 0) o.push_back({g.pos, 1.7f, .9f, g.z == GZ::Laeuft || g.z == GZ::Ansage});
            if (std::count_if(o.begin(), o.end(), [](auto& q) { return q.jetzt; }) < 2)  // eine allein verknotet sich nicht
                for (auto& q : o) q.jetzt = false;
            break;
        case ZS::Kristall:
            for (size_t k = 0; k < koenig.kristall.size(); k++)
                if (const int t = koenig.kristall[k]; t >= 0) o.push_back({ge[size_t(t)].pos, 2.6f, 1.f, true, koenig.herz[k], astHerzen()});
            break;
        case ZS::Faust:
            if (koenig.hand.z == 4) o.push_back({koenig.hand.o, 2.8f, 2.1f, true});
            break;
        case ZS::Rassel:
            if (rkSteckt()) o.push_back({rassel.ort, 2.6f, 1.7f, true});
            break;
        case ZS::Helm:  // wer eines trägt, sieht zuerst, wohin damit
            if (fassTraegt(false) >= 0) o.push_back({ge[size_t(boss.teil[0])].pos, 2.f, 3.4f, true});
            for (auto& f : faesser)
                if (f.z == FZ_LIEGT || f.z == FZ_ROLLT) o.push_back({f.z == FZ_LIEGT ? dinge[size_t(f.ding)].pos : f.nach, 1.4f, .85f, f.z == FZ_LIEGT});
            break;
        case ZS::Torte:
            for (int i = 0; i < MAX_SPIELER && o.empty(); i++)
                if (klTraegt(i) >= 0) o.push_back({ge[size_t(boss.teil[0])].pos, 2.4f, 3.8f, true});
            for (auto& t : meister.torte)
                if (t.z == 1 || t.z == 2) o.push_back({t.o, 1.2f, .6f, t.z == 2});
            break;
        case ZS::Klunker:
            for (size_t k = 0; k < meister.stein.size(); k++)
                if (const int t = meister.stein[k]; t >= 0) o.push_back({ge[size_t(t)].pos, 1.6f, 1.05f, true, meister.herz[k], astHerzen()});
            break;
        case ZS::Pilz:
            for (auto& g : ge)
                if (g.lebt && g.art == Art::Pustepilz && !g.gekickt && g.z != GZ::Entsteht) o.push_back({g.pos, 1.7f, .9f, true});
            break;
        case ZS::Krone:
            if (krone.z != KZ::Sitzt) o.push_back({krone.ort, krone.z == KZ::Liegt ? 1.4f : 3.2f, 1.1f, true});
            break;
        case ZS::Seil:
        case ZS::Falle:
            for (auto& d : dinge)
                if (d.art == DA::Seil && begehbar(d.pos, 1) && bool(d.nr) == (aufgabe() == ZS::Falle)) {
                    o.push_back({d.pos, d.nr ? 1.7f : 3.4f, 1.1f, seilFrei(d)});
                    if (d.nr) o.push_back({d.loch, 1.7f, 1.1f, seilFrei(d)});
                }
            break;
        case ZS::Schneekugel:
            if (roll.da && !roll.weg) o.push_back({roll.pos, 2 * roll.r + .5f, roll.r + .5f, true});
            break;
        case ZS::Feuer: {  // Brennt eines, muss er hineinrollen. Brennt keines, macht erst jemand eines an
            const bool brennt = std::any_of(dinge.begin(), dinge.end(), [](auto& d) { return d.art == DA::Feuerschale && !d.nr; });
            const V2 bei = boss.ziel >= 0 ? sp[size_t(boss.ziel)].pos : feldMitte();
            for (auto& d : dinge)
                if (d.art == DA::Feuerschale && begehbar(d.pos, 1) && (brennt ? !d.nr : schaleFrei(d))) o.push_back({d.pos, 2.6f, 1.6f, !brennt || (boss.z == BZ::Angriff && boss.angriff == 0)});
            std::stable_sort(o.begin(), o.end(), [&](auto& a, auto& b) { return laenge(a.ort - bei) < laenge(b.ort - bei); });
            for (size_t k = 2; k < o.size(); k++) o[k].jetzt = false;  // nur die beiden nächsten rufen
            break;
        }
        case ZS::Zapfen:
            for (auto& q : yeti.wolke)
                if (q.da()) o.push_back({q.pos, 4.6f, 1.2f, !q.bricht});
            break;
        case ZS::Knallfass:
        case ZS::Funkenfass: {  // wer eines trägt, sieht zuerst, wohin damit
            const bool funke = aufgabe() == ZS::Funkenfass;
            if (boss.art == BA::Drache && fassTraegt(funke) >= 0) o.push_back({drNase(), funke ? 3.6f : 2.4f, 1.7f, !funke || drFliegt()});
            for (auto& f : faesser)
                if (f.z == FZ_LIEGT && f.funke == funke) o.push_back({dinge[size_t(f.ding)].pos, 1.4f, .85f, true});
            break;
        }
        case ZS::Leuchter:  // das Seil leuchtet, sobald er darunter steht
            for (int k = 0; k < int(ritter.leuchter.size()); k++)
                if (ritter.leuchter[size_t(k)].z == LZ_HAENGT) o.push_back({ritter.leuchter[size_t(k)].haken, 2.6f, 1.1f, leuchterReif(k)});
            break;
        case ZS::Kopf:
            if (ritter.ab) o.push_back({ritter.kopf, 2.f, 1.f, ritter.ruhe <= 0});
            break;
        case ZS::Kugel:
        case ZS::Turm:  // liegende Kugeln. Kurz vor dem Knall ist es keine Einladung mehr, zurückschlagen geht trotzdem
            for (auto& q : golem.kugel)
                if (q.z == 1 || q.z == 2) o.push_back({q.z == 1 ? q.nach : q.o, 1.4f, .9f, q.z == 2 && q.brennt - q.t > GO_EILIG});
            break;
        case ZS::Dach:
            if (krebs.arm == 1 || krebs.arm == 2) o.push_back({krebs.armOrt, 1.5f, 1.5f, krebs.arm == 2});
            break;
        case ZS::Schloss:
            for (int k : {0, 1})
                if (krebs.schloss[size_t(k)] > 0 && esSitzt()) o.push_back({esSchlossOrt(k), 1.4f, .7f, true});
            break;
        case ZS::Anker:
            if (krebs.anker) o.push_back({krebs.anker == 1 ? krebs.ankerZiel : krebs.ankerOrt, 1.2f, 1.f, krebs.anker == 2});
            break;
        case ZS::Windsack:
        case ZS::Kissen:
        case ZS::Band:  // siehe wiOrte
        case ZS::Luft:
        case ZS::Schluck:
        case ZS::Schatten:  // siehe niOrte
        case ZS::Keine: break;
    }
    return o;
}
// Dieser Körper gehört zur Aufgabe: Schläge darauf prallen nicht ab
bool Welt::zielTeil(int i) const {
    if (aufgabe() == ZS::Kristall) return std::find(koenig.kristall.begin(), koenig.kristall.end(), i) != koenig.kristall.end();
    if (klStein(i)) return true;
    if (boss.art == BA::Nimbus) return niSchattenVon(i) >= 0;
    if (boss.art == BA::DreiWinde) {
        for (int k = 0; k < winde.zahl; k++)
            if (boss.teil[size_t(k)] == i) return wiMuede(k);
        return false;
    }
    const ZS a = aufgabe();
    if (a == ZS::Leuchter)
        for (int k = 0; k < int(ritter.leuchter.size()); k++)
            if (ritter.leuchter[size_t(k)].seil == i) return leuchterReif(k);
    if (boss.art == BA::Einsiedler) return i == krebs.ankerTeil || i == krebs.schlossTeil[0] || i == krebs.schlossTeil[1];
    if (a == ZS::Kopf) return boss.art == BA::Knochenritter && ritter.ab && i == boss.teil[1];
    return a == ZS::Ast && (i == boss.teil[1] || i == boss.teil[2]);
}
// Vor jeder Runde und nach jedem Aufrappeln: alles hinstellen, was die Aufgabe braucht
void Welt::zielBereit() {
    auto& p = boss.panzer;
    if (boss.art == BA::DreiWinde) wiBereit();
    if (boss.art == BA::Nimbus) niBereit();
    if (boss.art == BA::Einsiedler) esBereit();
    if (boss.art == BA::Baumriese) {  // so viele Äste, wie noch abzuhauen sind. Der rechte bleibt bis zuletzt
        int rest = 0;
        const auto& r = zielHier()->was[size_t(boss.phase)];
        for (int k = 0; k < ZIEL_STUECKE; k++) rest += r[k] == ZS::Ast && !(p.fertig >> k & 1);
        p.ast = {rest > 1 ? astHerzen() : 0, rest > 0 ? astHerzen() : 0};
    }
    if (boss.art == BA::Staubkoenig) stkBereit();
}
// Alle Stücke sind weg. Wahr: Vor dem K.O. kommt noch etwas anderes
bool Welt::zielVorKo() {
    auto& p = boss.panzer;
    if (boss.art == BA::Baumriese && boss.phase == 1 && !p.tau) {  // aus dem Wurzelknoten wird das Seil, an dem sie ihn umziehen
        p.tau = true;
        for (auto& f : gf)
            if (f.von >= 0) f.lebt = false;
        wurzelnWeg();
        tauStarten();
        return true;
    }
    return boss.art == BA::Anklopfer && boss.luft;  // erst muss er aus dem Heu heraus
}

// ---------- Gemeinsamer Ablauf ----------
void Welt::zielRunde() {
    auto& p = boss.panzer;
    p.fertig = p.ko = p.seit = p.ohne = p.hilfe = 0, p.schar = 4 * TAKT;
    p.kraft = p.neu = false, p.offen = !zielStuecke();
    zielBereit();
}
bool Welt::panzerAb(ZS was, V2 ort, int wer) {
    auto& p = boss.panzer;
    if (!panzerDa() || was == ZS::Keine) return false;
    const auto& r = zielHier()->was[size_t(boss.phase)];
    int k = 0;
    while (k < ZIEL_STUECKE && (r[k] != was || p.fertig >> k & 1)) k++;
    if (k == ZIEL_STUECKE) return false;
    p.fertig |= 1 << k;
    p.seit = p.ohne = p.hilfe = 0, p.prall.fill(0);
    gutschrift(wer, 10);
    melde(EA::PanzerAb, ort, float(wer), El::Kein, {float(int(was) * 10 + zielFertig()), float(zielStuecke())});
    if (zielFertig() == zielStuecke() && !zielVorKo()) bossKo();
    return true;
}
// Ein Schlag trifft den Boss, und er liegt nicht. Wahr: Mehr passiert nicht
bool Welt::panzerHaelt(int i, int held, Ha art, V2 richtung) {
    if (!panzerDa()) return false;
    auto& g = ge[size_t(i)];
    auto& p = boss.panzer;
    if (art == Ha::Neben) return true;
    if (boss.art == BA::DreiWinde && wiHieb(i, held, richtung)) return true;
    if (boss.art == BA::Nimbus && niHieb(i, held, richtung)) return true;
    if (boss.art == BA::Staubkoenig && stkHieb(i, held, richtung)) return true;
    if (boss.art == BA::Klunkerkoenig && klHieb(i, held, richtung)) return true;
    if (leuchterHieb(i, held, richtung) || ritterKopfHieb(i, held, richtung, art) || esHieb(i, held, richtung)) return true;
    if (zielTeil(i)) {  // sein Ast steckt im Boden: Jeder Schlag zählt gleich, egal wie stark
        if (g.blitz > 0) return true;
        const int k = i == boss.teil[2];
        g.blitz = 9, p.seit = 0, p.prall.fill(0);
        if (held >= 0) sterneDazu(held, 3);
        p.ast[size_t(k)] -= ksVoll ? 2 : 1, g.leben = std::max(1, p.ast[size_t(k)]);
        melde(EA::AstHieb, g.pos, float(k), El::Kein, richtung);
        if (p.ast[size_t(k)] > 0) return true;
        const V2 o = g.pos;
        p.ast[size_t(k)] = 0, g.lebt = false, boss.teil[size_t(k + 1)] = -1;
        melde(EA::AstAb, o, float(k), El::Kein, richtung);
        panzerAb(ZS::Ast, o, held);
        return true;
    }
    // Ein Riese oder ein voll geladener Schlag bricht einmal je Runde ein Stück heraus, nie das letzte
    if (held >= 0 && !p.kraft && (ksVoll || sp[size_t(held)].kraft == Kr::Riese) && zielFertig() + 1 < zielStuecke() && aufgabe() != ZS::Ast && boss.art != BA::DreiWinde && boss.art != BA::Nimbus) {
        p.kraft = true, g.blitz = 8;
        return panzerAb(aufgabe(), g.pos, held);
    }
    if (g.blitz <= 0) zielPrallt(g.pos, held, richtung, false);
    g.blitz = 5;
    return true;
}
// Kling: tut ihm nicht weh. Erst wer fünfmal hintereinander abprallt, bekommt das rote X mit dem Grund
void Welt::zielPrallt(V2 ort, int held, V2 richtung, bool ding) {
    auto& p = boss.panzer;
    melde(EA::PanzerKling, ort, float(held), El::Kein, richtung);
    if (held < 0 || ++p.prall[size_t(held)] < 5 || p.nein[size_t(held)] > 0) return;
    p.nein[size_t(held)] = 3 * TAKT;
    melde(EA::ZielNein, sp[size_t(held)].pos, float(held), El::Kein, {float(int(aufgabe())), ding ? 1.f : 0.f});
}
void Welt::bossKo() {
    auto& b = boss;
    b.wanken = 0, b.folge = -1, b.luft = false;
    b.panzer.ko++, b.panzer.schlaegt = 0;
    if (const int n = zielGruppe(); zielArt() == ZM::Voll && n < b.leute) {  // jemand schaut nur noch zu: Dann hält er auch nur so viel aus, wie die anderen schaffen
        auto& mehr = stufe == Stufe::Leicht ? w.br.mehrLeicht : w.br.mehrLeben;
        const float f = float(mehr[size_t(n)]) * zielLeben(n) / (float(mehr[size_t(b.leute)]) * zielLeben(b.leute));
        b.maxLeben = std::max(9, int(float(b.maxLeben) * f)), b.leute = n;
        b.leben = std::max(b.maxLeben * (bossRunden() - 1 - b.phase) / bossRunden() + 1, int(float(b.leben) * f));
    }
    if (b.art == BA::Schleimkoenig) kroneHeim();
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    wurzelnWeg(), fassWeg(), leuchterWeg(), esWeg();
    for (int g = 0; g < MAX_GEGNER; g++) {
        if (ge[size_t(g)].lebt && ge[size_t(g)].art == Art::Ball && ge[size_t(g)].sorte == BS::Gold) ge[size_t(g)].lebt = false;
        if (ge[size_t(g)].lebt && int(ge[size_t(g)].art) < ARTEN) betaeube(g, koZeit() * 3 / 4);  // sein Gefolge fällt vor Schreck mit um
    }
    for (int k : {1, 2})
        if (b.art == BA::Baumriese && b.teil[size_t(k)] >= 0) ge[size_t(b.teil[size_t(k)])].lebt = false, b.teil[size_t(k)] = -1;
    if (b.art == BA::Baumriese) b.teil[3] = teil(ge[size_t(b.teil[0])].pos + V2{(b.phase + b.panzer.ko) % 2 ? 2.6f : -2.6f, 2.7f}, 1.1f);  // schräg nach vorn: Das Gesicht liegt vor den Helden
    if (b.art == BA::Staubkoenig && koenig.riesig) b.teil[3] = teil(ge[size_t(b.teil[0])].pos + V2{0, 3.6f}, 1.5f);  // vornüber, der Kopf liegt im Saal
    if (b.art == BA::Kanonengolems) golemKo();
    bossZustand(BZ::Wanken, koZeit());
    b.lohn = true;
    melde(EA::BossKo, ge[size_t(b.teil[3] >= 0 ? b.teil[3] : b.vorn())].pos, float(koZeit()));
}
constexpr int RAPPELT = 56, STOESST = 22;
void Welt::bossRappelt() {
    if (boss.teil[3] >= 0) ge[size_t(boss.teil[3])].lebt = false, boss.teil[3] = -1;
    bossZustand(BZ::Rappelt, RAPPELT);
    melde(EA::BossRappelt, ge[size_t(boss.vorn())].pos, 3 + ge[size_t(boss.vorn())].dick);
}
// Welcher Angriff kommt als nächster? Die Aufgabe, und dazwischen nur, was in die Zeit passt oder während schon etwas daliegt
int Welt::zielAngriff() {
    auto& b = boss;
    const ZS a = aufgabe();
    const int dran = angriffFuer(a);
    if (fallensteller() >= 0) return dran;
    if (b.art == BA::DreiWinde) return wiWahl();
    if (b.art == BA::Nimbus) return niWahl();
    const auto& f = zielHier()->fuellt[size_t(b.phase)];
    if (b.art == BA::Knochenritter) return ritterWahl();
    if (a == ZS::Funkenfass) return dran;  // die Fässer liegen schon da, nur er muss noch hinauf
    if (f.empty() || !b.zahl) return dran >= 0 ? dran : f.empty() ? 0 : f[0];
    const auto orte = zielOrte();
    const bool da = a != ZS::Anker && std::any_of(orte.begin(), orte.end(), [](auto& o) { return o.jetzt; });  // den Anker holt er ein, bevor er wieder losgeht
    auto lang = [&](int k) { return (b.art == BA::Schleimkoenig && k == KRONE_LOS) || (a == ZS::Feuer && k == dran) ? 0 : b.gezeigt[k] < kennenlernen() ? std::max(ansagezeit(w.br.gross), int(w.br.gross * w.stufe[0].ansage)) : ansagezeit(w.br.gross); };  // beim ersten Mal sagt er länger an
    int fuell = 0;
    for (int k : f) fuell = std::max(fuell, lang(k));
    if (dran >= 0 && !da && (a == ZS::Faust || b.zuletzt != dran || b.panzer.ohne + fuell + lang(dran) + (a == ZS::Anker && stufe <= Stufe::Mittel ? 272 : 205) > GELEGENHEIT)) return dran;
    std::vector<int> kann;
    for (int k : f)
        if ((b.art != BA::Baumriese || k != 3 || a == ZS::Wurzel) && (b.art != BA::Schleimkoenig || k != 1 || a == ZS::Pilz) && (b.art != BA::Brummelyeti || k != 3 || a == ZS::Zapfen)) kann.push_back(k);  // beim Karussell laufen Wurzeln mit, Äste hat er dann keine. Der Dreierhüpfer dauert bei der Krone zu lange, die Lawine beim Feuer
    return kann.empty() ? dran : kann[zufall.n() % kann.size()];
}
// Während der Panzer steht, läuft immer wieder eine kleine Schar von einer Seite herein
void Welt::scharRein() {
    if (arenaDa()) return;  // dort hat er sein eigenes Gefolge
    int da = 0;
    for (auto& g : ge) da += g.lebt && int(g.art) < ARTEN;
    if (da > int(float(spielerzahl() / 2) * zielEile()) || --boss.panzer.schar > 0) return;
    boss.panzer.schar = 9 * TAKT;
    const int n = std::min(9, int(float(spielerzahl() + std::max(0, int(stufe) - 1)) * zielEile() + .5f));
    const V2 m = feldMitte(), h = feldHalb();
    const float seite = zufall.n() % 2 ? 1.f : -1.f, z = zufall.f(-.2f, .6f) * h.z;
    for (int k = 0; k < n; k++)
        if (const int g = erzeuge(zielHier()->schar, {m.x + seite * (h.x - .6f - .9f * float(k / 3)), m.z + z + 1.3f * float(k % 3 - 1)}); g >= 0) ge[size_t(g)].matt = true;
}
// So hart haut ein Boss mit Ziel und sein Gefolge: wucht aus werte.json, für Gruppen mehr. Wer oft scheitert, hat es leichter, nur auf Hardcore nicht
float Welt::zielWucht() const {
    if (zielArt() != ZM::Voll) return 1;  // die Arena hat ihren eigenen Ausgleich
    constexpr std::array JE{0.f, .6f, .6f, .9f};
    return bossWerte().wucht[size_t(stufe)] * (1 + JE[size_t(stufe)] * bossWerte().gruppe * float(zielGruppe())) * (hart() ? 1 : std::max(.25f, 1 - .15f * float(pech)));
}
int Welt::zielGruppe() const {  // so viele spielen außer dem ersten wirklich mit
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) n += dabei(i);
    return std::max(0, n - 1);
}
float Welt::zielEile() const { return zielArt() == ZM::Voll && stufe >= Stufe::Schwer ? 1 + bossWerte().eile * float(zielGruppe()) : 1; }
float Welt::zielLeben() const { return zielLeben(zielGruppe()); }
float Welt::zielLeben(int gruppe) const {  // Gruppen räumen im K.O. zusammen ab, also hält er bei ihnen mehr aus
    constexpr std::array JE{0.f, .16f, .18f, .35f};
    const float eigen = bossWerte().lebenZiel ? float(bossWerte().lebenZiel) / float(bossWerte().leben) : 1;
    return zielArt() == ZM::Voll ? eigen * bossWerte().zaeh * (1 + (JE[size_t(stufe)] + bossWerte().zaehGruppe) * float(gruppe)) * (hart() ? 1 : std::max(.4f, 1 - .12f * float(pech))) : 1;
}
void Welt::zielTakt() {
    auto& b = boss;
    auto& p = b.panzer;
    if (b.teil[3] >= 0 && b.z != BZ::Wanken && b.z != BZ::Befreit) ge[size_t(b.teil[3])].lebt = false, b.teil[3] = -1;
    for (int& n : p.nein) n = std::max(0, n - 1);
    if (b.z == BZ::Rappelt) {
        const auto& g = ge[size_t(b.vorn())];
        if (b.t == STOESST) {  // ein Ruck, und alle rutschen ein Stück weg. Weh tut das nicht
            for (auto& q : sp)
                if (const V2 d = q.pos - g.pos; q.aktiv && q.z != SZ::Blase && laenge(d) < g.dick + 5) q.schub = (laenge(d) > .1f ? norm(d) : V2{0, 1}) * 9.f;
            melde(EA::BossWirkt, g.pos, g.dick + 2.6f);
        }
        if (b.t < b.dauer) return;
        if (p.neu) {  // die Runde ist geschafft: Er verwandelt sich
            zielRunde();
            melde(EA::BossWandel, g.pos);
            return bossZustand(BZ::Wandel, 180);
        }
        if (zielArt() == ZM::Leicht) {  // Arena: Bis zur nächsten Runde geht es ohne Panzer weiter
            p.offen = true, b.zahl = 0;
            return bossZustand(BZ::Laeuft, 20);
        }
        // Dieselbe Aufgabe noch einmal, nur kürzer
        const int n = zielStuecke(), rest = stufe >= Stufe::Schwer ? (n + 1) / 2 : std::max(1, n / 2);
        p.fertig = (1 << (n - rest)) - 1, p.seit = p.ohne = 0, b.zahl = 0;
        zielBereit();
        return bossZustand(BZ::Laeuft, 20);
    }
    if (!panzerDa()) return;
    p.seit++;
    const auto orte = zielOrte();
    p.ohne = std::any_of(orte.begin(), orte.end(), [](auto& o) { return o.jetzt; }) ? 0 : p.ohne + 1;
    scharRein();
    if (b.art == BA::Schleimkoenig) koenigSpuckt();
    if (b.art == BA::Baumriese && aufgabe() == ZS::Wurzel && (b.z == BZ::Laeuft || b.z == BZ::Luecke || b.z == BZ::Angriff)) wurzelnKnoten();  // auch zwischen seinen Angriffen
    if (b.art == BA::Baumriese && aufgabe() == ZS::Wurzel && p.ohne > 0 && p.ohne % 150 == 0) {  // es sollen immer zwei unterwegs sein
        int da = 0;
        for (auto& g : ge) da += g.lebt && g.art == Art::Wurzel && g.knoten < 0 && g.z == GZ::Laeuft;
        const V2 o = ge[size_t(b.vorn())].pos;
        for (int k = da; k < 2; k++) wurzelLos(o + V2{k ? 1.7f : -1.7f, ge[size_t(b.vorn())].dick + 1.4f}, k ? bossZiel() : b.ziel, -1);
    }
    if (fallensteller() >= 0) p.ohne = 0;  // die Falle steht, gleich rennt er hinein
    // Kommt lange niemand weiter, erledigt ein Freund aus der Welt einen Schritt
    if (stufe <= Stufe::Mittel && p.seit >= 45 * TAKT && !p.hilfe) {
        p.hilfe = 110, p.hilfeOrt = orte.empty() ? ge[size_t(b.vorn())].pos + V2{0, ge[size_t(b.vorn())].dick + 1.6f} : orte[0].ort;
        melde(EA::ZielHilfe, p.hilfeOrt);
    }
    if (p.hilfe > 0 && --p.hilfe == 0) {
        const ZS a = aufgabe();
        if (a == ZS::Ast)
            for (int k : {0, 1})
                if (p.ast[size_t(k)] > 0) {
                    if (int& t = b.teil[size_t(k + 1)]; t >= 0) ge[size_t(t)].lebt = false, t = -1;
                    p.ast[size_t(k)] = 0, melde(EA::AstAb, p.hilfeOrt, float(k), El::Kein, {0, 1});
                    break;
                }
        panzerAb(a, p.hilfeOrt, -1);
    }
}

// ---------- Computerfreunde ----------
// Ein Mensch ist dabei: Dann bleibt ihm das nächste Ding, bis er eine Weile nichts daraus macht
bool Welt::zielLaesst(int i) const {
    if (!sp[size_t(i)].computer || boss.panzer.seit > (stufe == Stufe::Leicht ? 11 : 8) * TAKT) return false;
    for (auto& q : sp)
        if (q.aktiv && !q.computer && q.z != SZ::Blase && takt - q.regt < 5 * TAKT) return true;
    return false;
}
bool Welt::zielComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const ZS a = aufgabe();
    if (a == ZS::Keine || p.z == SZ::Blase || p.kraft != Kr::Keine || float((takt / 90 * 37 + i * 61) % 100) > 40 + 65 * k) return false;
    if (a == ZS::Pilz) {  // hinter den nächsten Pustepilz laufen und ihn zum König schießen
        if (zielLaesst(i)) return false;
        const Gegner* q = nullptr;
        for (auto& g : ge)
            if (g.lebt && g.art == Art::Pustepilz && !g.gekickt && g.z != GZ::Entsteht && (!q || laenge(g.pos - p.pos) < laenge(q->pos - p.pos))) q = &g;
        if (!q || (q->z == GZ::Ansage && q->dauer - q->t < 14)) return false;
        const bool nah = p.held == Held::Ritter || p.held == Held::Schnitzer;
        const float r = nah ? 1.4f : 2.4f;
        const V2 zu = norm(ge[size_t(boss.vorn())].pos - q->pos), b = q->pos - p.pos;
        V2 dort = q->pos - zu * r;
        imFeld(dort, .6f);
        if (punkt(norm(b), zu) > (stufe == Stufe::Leicht ? .75f : .88f) && laenge(b) < r + (nah ? .5f : 3.f)) {
            e.ziel = norm(b), e.weg = norm(b) * .2f;
            e.angriff = takt % 10 < 4 && float((uint32_t(takt / 24) * 7919u + uint32_t(i) * 104729u) % 100) < 20 + 60 * k;
            return true;
        }
        const V2 d = norm(dort - p.pos);
        V2 quer{b.z, -b.x};
        if (punkt(quer, d) < 0) quer = quer * -1;
        e.weg = laenge(b) < r + .8f && punkt(norm(b), d) > .2f ? norm(d + norm(quer) * 1.4f) : d;  // nicht durch ihn hindurch
        e.eilig = true;
        return true;
    }
    if (a == ZS::Falle) {  // zum nächsten Pflock und das Stolperseil spannen
        if (zielLaesst(i) || fallensteller() >= 0) return false;
        const int d = dingBei(i);
        if (d >= 0 && dinge[size_t(d)].art == DA::Seil) return e.sprung = p.oeffnet >= 0 || takt % 2, true;
        V2 hin;
        float nah = 1e9f;
        for (auto& q : zielOrte())
            if (laenge(q.ort - p.pos) < nah) nah = laenge(q.ort - p.pos), hin = q.ort;
        for (int s = 0; s < MAX_SPIELER; s++)  // einer genügt
            if (s != i && sp[size_t(s)].computer && sp[size_t(s)].z != SZ::Blase && sp[size_t(s)].aktiv && laenge(sp[size_t(s)].pos - hin) + (s < i ? 0.f : .01f) < nah) return false;
        if (nah < 1e8f) e.weg = norm(hin - p.pos);
        return nah < 1e8f;
    }
    if (a == ZS::Zapfen) {  // die Wolke hinter sich her über den Yeti führen
        if (zielLaesst(i)) return false;
        const auto& g = ge[size_t(boss.vorn())];
        for (auto& q : yeti.wolke) {
            if (!q.da() || q.wer != i || q.bricht) continue;
            const V2 zu = norm(g.pos - q.pos), b = g.pos - p.pos;
            V2 hin = g.pos + zu * (g.dick + 1.5f);
            imFeld(hin, .6f);
            const V2 d = norm(hin - p.pos);
            V2 quer{b.z, -b.x};
            if (punkt(quer, d) < 0) quer = quer * -1;
            if (laenge(hin - p.pos) > .4f) e.weg = laenge(b) < g.dick + 1.7f && punkt(norm(b), d) > .2f ? norm(d + norm(quer) * 1.6f) : d;
            return true;
        }
        return false;
    }
    if (a == ZS::Baum) {  // vor oder hinter einen Baum stellen, damit er dagegenkracht
        if (zielLaesst(i) || (i != boss.ziel && gegnerBei(p.pos, 3, true))) return false;
        const V2 o = ge[size_t(boss.vorn())].pos;
        V2 hin;
        float nah = 1e9f;
        for (auto& q : zielOrte()) {
            const V2 r = norm(q.ort - o);
            const V2 s = begehbar(q.ort + r * 1.7f, .5f) ? q.ort + r * 1.7f : q.ort - r * 1.7f;
            if (laenge(s - p.pos) < nah) nah = laenge(s - p.pos), hin = s;
        }
        if (nah > 1e8f) return false;
        if (nah > .5f) e.weg = norm(hin - p.pos) * std::min(1.f, nah);
        return true;
    }
    if (a == ZS::Wurzel) {  // die eigene Wurzel quer durch eine andere ziehen
        const Gegner *meine = nullptr, *andere = nullptr;
        for (auto& g : ge) {
            if (!g.lebt || g.art != Art::Wurzel || g.knoten >= 0 || g.z != GZ::Laeuft) continue;
            if (g.jagt == i && !meine) meine = &g;
            else if (!andere || laenge(g.pos - p.pos) < laenge(andere->pos - p.pos)) andere = &g;
        }
        if (!meine || !andere) return false;
        V2 hin = andere->pos + norm(andere->pos - meine->pos) * 2.5f;
        if (andere->jagt == i) {  // beide hinter mir her: im Bogen weglaufen, dann kommen sie zusammen
            const V2 weg = norm(p.pos - (meine->pos + andere->pos) * .5f), zur = feldMitte() + V2{0, 2} - p.pos;
            hin = p.pos + weg * 2 + V2{weg.z, -weg.x} * (punkt(V2{weg.z, -weg.x}, zur) > 0 ? 1.6f : -1.6f);
        }
        imFeld(hin, .6f);
        if (laenge(hin - p.pos) > .2f) e.weg = norm(hin - p.pos);
        return true;
    }
    if (a == ZS::Faust) {  // hinlaufen und den Klangstein wecken
        if (koenig.lichter || koenig.hand.z != 4 || (koenig.wach <= 0 && zielLaesst(i))) return false;
        const V2 d = koenig.hand.o - p.pos;
        if (laenge(d) > STK_FAUST - .4f) e.weg = norm(d);
        else e.weg = {}, e.sprung = true;
        return true;
    }
    if (a == ZS::Helm) return fassComputer(i, k, ge[size_t(boss.teil[0])].pos, true, false, e);
    return false;  // Äpfel: ballspiel, Äste: wie jeder Gegner
}
}  // namespace sim
