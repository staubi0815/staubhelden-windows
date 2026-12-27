// Drei Wege in der Arena: Nach jeder geschafften Welle wird jeder in Angriff, Spezial oder Schutz stärker, zwölf Stufen je Weg. Plan: docs/WEGE.md
// Was eine Stufe tut, steht in ksSchaden, sterneDazu und schadeSpieler. Hier steht, was jede dritte Stufe dazu bringt
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int ECHO = 75, WIND = 330;
constexpr float ARM_TEMPO = 13.5f;  // wie in klapper.cpp
//                                    Angriff, Spezial, Schutz: was der Computer nimmt, wenn er wählen darf
constexpr float GERN[HELDEN][PFADE] = {{1, .6f, 1}, {1, 1, .5f}, {1.2f, .9f, .4f}, {.8f, 1.2f, .6f}, {1, .9f, .7f}};
}  // namespace

int Welt::pfadRat(int i) const {
    const auto& p = sp[size_t(i)];
    int b = -1;
    float best = 1e9f;
    for (int v = 0; v < PFADE; v++)
        if (const float n = float(p.pfad[size_t(v)] + 1) / GERN[int(p.held)][v]; p.pfad[size_t(v)] < PFAD_STUFEN && n < best) best = n, b = v;
    return b;
}
void Welt::pfadPlus(int i, int weg) {
    auto& p = sp[size_t(i)];
    if (weg < 0 || weg >= PFADE || p.pfad[size_t(weg)] >= PFAD_STUFEN) return;
    p.pfad[size_t(weg)]++;
    if (weg == int(Pf::Schutz) && p.pfad[size_t(weg)] % 2 == 0) p.maxLeben += 2, p.leben += 2;
    if (weg == int(Pf::Schutz) && p.pfad[size_t(weg)] == 3) p.huelle = true;
}
void Welt::pfadVerteilen(int i, int punkte) {
    while (punkte-- > 0) pfadPlus(i, pfadRat(i));
}
void Welt::pfadSetzen(int i, const std::array<int, PFADE>& neu) {
    auto& p = sp[size_t(i)];
    const int weg = p.pfad[size_t(Pf::Schutz)] / 2 * 2;
    p.maxLeben -= weg, p.pfad = {}, p.huelle = false;
    for (int v = 0; v < PFADE; v++)
        for (int n = 0; n < neu[size_t(v)]; n++) pfadPlus(i, v);
    p.leben = p.maxLeben;
}

// Jeder dritte gewöhnliche Schlag kann etwas
void Welt::dritterSchlag(int i) {
    auto& p = sp[size_t(i)];
    if (++p.schlagNr % 3 || !kann(i, Kann::Dritter)) return;
    const auto& h = w.held[int(p.held)];
    const auto dreh = [&](float a) { return V2{p.blick.x * std::cos(a) - p.blick.z * std::sin(a), p.blick.x * std::sin(a) + p.blick.z * std::cos(a)}; };
    melde(EA::Pfad, p.pos, float(i), elementVon(p), {float(Kann::Dritter), 2.7f});
    switch (p.held) {
        case Held::Ritter:  // eine Welle aus dem Schwert, durch alle hindurch
            schiesse(GA::Zauber, p.pos + p.blick * .9f, p.blick * 13.f, 30, std::max(1, w.waffe[size_t(p.wahl)].schaden), i, 99, El::Kein);
            for (auto& s : gs)
                if (s.lebt && s.besitzer == i && s.durch == 99 && s.art == GA::Zauber && s.ttl == 30) s.klinge = true;
            break;
        case Held::Magier:
        case Held::Schuetze: {  // links und rechts noch einer
            const bool m = p.held == Held::Magier;
            for (float a : {-.24f, .24f}) schiesse(m ? GA::Zauber : GA::Pfeil, p.pos + p.blick * .6f, dreh(a) * (m ? 12.f : 17.f), 46, h.schaden, i, 0, elementVon(p));
            break;
        }
        case Held::Schnitzer:  // der Boden bebt mit
            for (int g = 0; g < MAX_GEGNER; g++)
                if (ge[size_t(g)].lebt && ge[size_t(g)].z != GZ::Entsteht && abstand(ge[size_t(g)], p.pos) < 2.7f) {
                    schadeGegner(g, h.schaden, ge[size_t(g)].pos - p.pos, 7, i, Ha::Nah);
                    if (!schwer(ge[size_t(g)].art)) betaeube(g, 25);
                }
            break;
        case Held::Klapper: {  // der zweite Arm fliegt gleich mit
            const float tempo = ARM_TEMPO * (1 + ksWert(i, KS::Weit));
            const int dauer = int(h.reichweite / (ARM_TEMPO * DT));
            const auto drin = [&](auto& s) { return s.lebt && s.art == GA::Arm && s.besitzer == i; };
            std::array<bool, std::tuple_size_v<decltype(gs)>> alt{};
            for (size_t n = 0; n < gs.size(); n++) alt[n] = drin(gs[n]);
            schiesse(GA::Arm, p.pos + p.blick * .5f, dreh(.3f) * tempo, dauer, h.schaden, i, 99, El::Kein);
            for (size_t n = 0; n < gs.size(); n++)
                if (!alt[n] && drin(gs[n])) gs[n].extra = true;
            break;
        }
    }
}
// Zu jeder aufgeladenen Attacke kommt eine große Druckwelle
void Welt::meisterschlag(int i) {
    if (!kann(i, Kann::Meister)) return;
    auto& p = sp[size_t(i)];
    constexpr float R = 4.4f;
    melde(EA::Pfad, p.pos, float(i), elementVon(p), {float(Kann::Meister), R});
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[size_t(g)].lebt && ge[size_t(g)].z != GZ::Entsteht && abstand(ge[size_t(g)], p.pos) < R) schadeGegner(g, 4, ge[size_t(g)].pos - p.pos, 9, i, Ha::Nah);
    pfaehleTreffen(p.pos, R, i);
}
// Gleich nachdem jemand X gedrückt hat. ort: dort klingt sie nach
void Welt::nachSpezial(int i, V2 ort) {
    auto& p = sp[size_t(i)];
    if (++p.xNr % 2 == 0 && kann(i, Kann::Geschenkt)) p.energie = std::min(100, p.energie + 50), melde(EA::Pfad, p.pos, float(i), El::Kein, {float(Kann::Geschenkt), 0});
    if (kann(i, Kann::Rueckenwind)) {
        melde(EA::Pfad, p.pos, float(i), El::Kein, {float(Kann::Rueckenwind), 7});
        for (auto& q : sp)
            if (q.aktiv && q.z != SZ::Blase && laenge(q.pos - p.pos) < 7) q.wind = WIND, staerken(int(&q - sp.data()), WIND, w.k.mut_kraft);
    }
    if (kann(i, Kann::Echo)) p.echo = ECHO, p.echoOrt = ort, p.echoArt = pfahlArt(i);
}
void Welt::dornen(int i, int angreifer) {
    if (angreifer < 0 || !kann(i, Kann::Dornen) || !ge[size_t(angreifer)].lebt || abstand(ge[size_t(angreifer)], sp[size_t(i)].pos) > 2.6f) return;
    melde(EA::Pfad, ge[size_t(angreifer)].pos, float(i), El::Kein, {float(Kann::Dornen), 0});
    betaeube(angreifer, 60), ge[size_t(angreifer)].haltVon = i;
    schadeGegner(angreifer, 2, ge[size_t(angreifer)].pos - sp[size_t(i)].pos, 5, still(i), Ha::Neben);
}
void Welt::wegeTakt() {
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (!p.aktiv) continue;
        if (p.wind > 0) p.wind--;
        if (p.echo > 0 && --p.echo == 0 && kann(i, Kann::Echo)) {  // die Spezialattacke kommt noch einmal, etwas kleiner
            const bool fern = p.held == Held::Schuetze || (p.held == Held::Magier && elementVon(p) != El::Licht);
            const V2 m = fern ? p.echoOrt : p.pos;
            const float r = std::max(2.2f, xRadius(i) * .85f);
            melde(EA::Pfad, m, float(i), elementVon(p), {float(Kann::Echo), r});
            const bool tamo = p.held == Held::Schnitzer;  // seins klingt nach wie das Totem, das er gebaut hat
            ksQuelle = Quelle::X;
            for (int g = 0; g < MAX_GEGNER; g++)
                if (auto& o = ge[size_t(g)]; o.lebt && o.z != GZ::Entsteht && abstand(o, m) < r) {
                    schadeGegner(g, std::max(3, w.held[int(p.held)].spezialSchaden * 2), ge[size_t(g)].pos - m, 6, still(i), p.held == Held::Magier ? Ha::Zauber : Ha::Nah, elementVon(p));
                    if (tamo && p.echoArt == DONNER && o.lebt && !steht(o.art) && o.donnerRuhe <= 0)
                        betaeube(g, int(w.k.donner_betaeubt * (schwer(o.art) ? .6f : 1.f))), o.haltVon = i, o.donnerRuhe = int(w.k.donner_ruhe);
                }
            ksQuelle = Quelle::Raten;
            for (int k = 0; k < MAX_SPIELER; k++) {
                if (!sp[size_t(k)].aktiv || sp[size_t(k)].z == SZ::Blase || laenge(sp[size_t(k)].pos - m) >= r) continue;
                if (elementVon(p) == El::Licht || (tamo && p.echoArt == HERZ)) heile(k, 1, i);
                if (tamo && p.echoArt == KRAFT) staerken(k, int(w.k.mut_dauer), 1 + (w.k.mut_kraft - 1) * (k == i ? .5f : 1.f));
            }
        }
        if (kampf < 0) continue;
        if (kann(i, Kann::Huelle) && !p.huelle && p.z != SZ::Blase && ++p.huelleZeit >= int(w.k.huelle_zeit))
            p.huelle = true, p.huelleZeit = 0, melde(EA::Pfad, p.pos, float(i), El::Kein, {float(Kann::Huelle), 1});
        if (kann(i, Kann::Freund) && ++p.freundZeit >= int(w.k.huelle_zeit)) {  // auch der nächste Freund bekommt eine
            int b = -1;
            float nah = 9;
            for (int k = 0; k < MAX_SPIELER; k++)
                if (k != i && sp[size_t(k)].aktiv && !sp[size_t(k)].huelle && sp[size_t(k)].z != SZ::Blase && laenge(sp[size_t(k)].pos - p.pos) < nah) nah = laenge(sp[size_t(k)].pos - p.pos), b = k;
            if (b >= 0) p.freundZeit = 0, sp[size_t(b)].huelle = true, melde(EA::Pfad, sp[size_t(b)].pos, float(b), El::Kein, {float(Kann::Huelle), 1});
        }
    }
}
}  // namespace sim
