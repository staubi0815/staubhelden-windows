// Schleime, Omas Karren und was in Büschen lauert
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
// Hüpft heran, springt dann auf den Platz, an dem ein Held gerade steht. Als Dieb will er nur den Kuchen.
void Welt::schleim(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(Art::Schleim)];
    auto& k = karren;
    if (k.da && k.kuchen > 0 && !g.dieb && k.pause <= 0 && !g.matt && laenge(g.pos - k.pos) < 16) {
        const int pause[STUFEN] = {420, 300, 200, 150};
        g.dieb = 1;
        k.pause = pause[int(stufe)] / (spielerzahl() > 2 ? 2 : 1);
    }
    if (g.dieb == 1 && k.kuchen <= 0) g.dieb = 0;
    if (g.frosch) {  // wer einen Stein trägt, ist am lustigsten
        float nah = 13;
        for (int p = 0; p < MAX_SPIELER; p++)
            if (sp[p].aktiv && sp[p].stein && sp[p].z != SZ::Blase && laenge(sp[p].pos - g.pos) < nah)
                nah = weit = laenge(sp[p].pos - g.pos), ziel = p;
    }
    V2 nach = sp[ziel].pos;
    float tempo = lauftempo(g);
    if (g.dieb == 1) {
        nach = k.pos;
        if (laenge(k.pos - g.pos) < 1.9f) {
            g.dieb = 2;
            const int frist[STUFEN] = {11, 9, 7, 6};
            g.frist = frist[int(stufe)] * TAKT;
            k.kuchen--;
            melde(EA::Geklaut, k.pos, 0, El::Kein, g.pos);
            return;
        }
    } else if (g.dieb == 2) {  // weg von den Helden, am Rand zur Seite, und dabei mampfen
        if (--g.frist <= 0) {
            g.dieb = 0;
            melde(EA::KuchenWeg, g.pos);
            return;
        }
        V2 fort = norm(g.pos - sp[ziel].pos), best = fort;
        float gut = -9;
        for (int n = 0; n < 12; n++) {
            V2 r{std::sin(n * .5236f), std::cos(n * .5236f)};
            float platz = 0;
            while (platz < 4 && begehbar(g.pos + r * (platz + .8f), .5f)) platz += .8f;
            float wert = punkt(r, fort) * 1.2f + platz * .5f + punkt(r, g.blick) * .4f;
            if (wert > gut) gut = wert, best = r;
        }
        nach = g.pos + best * 4;
        tempo *= weit < 5 ? 1.25f : .7f;  // außer Reichweite wird er gemütlich
    } else if (weit < a.reichweite) {
        if (darfAngreifen()) {
            g.z = GZ::Ansage;
            g.t = 0;
            g.dauer = std::max(26, ansagezeit(a.ansage));
            g.von = g.pos, g.nach = sp[ziel].pos;
            g.blick = norm(g.nach - g.pos);
            if (auto* f = gefahr(GF::Kreis, g.nach, g.nach, 1.1f, 0, g.dauer, 1, a.schaden, i)) f->nass = true;
            return;
        }
        tempo *= .3f;
    }
    V2 d = norm((level && kampf < 0 && begehbar(nach, .4f) ? wegZu(g.pos, nach) : nach) - g.pos);
    g.blick = norm(g.blick + d * .2f);
    if (g.t % HUEPFER > HUEPFER / 3) g.pos = g.pos + d * (tempo * 1.5f * DT);  // steht kurz, hüpft dann weiter
}

void Welt::kuchenZurueck(Gegner& g) {
    hofFang(g);
    if (g.dieb == 2 && g.art == Art::Schleim) karren.kuchen++, melde(EA::KuchenHeim, g.pos, 0, El::Kein, karren.pos);
    g.dieb = 0;
}

void Welt::karrenTakt() {
    auto& k = karren;
    if (!k.da || gewonnen || spiel.art == SA::Talfahrt) return;
    if (k.pause > 0) k.pause--;
    auto raus = [&](V2& p, float r) {
        V2 d = p - k.pos;
        float l = laenge(d);
        if (l < r) p = p + (l > 1e-3f ? norm(d) : V2{0, 1}) * std::min(r - l, .12f), imFeld(p, .5f);
    };
    int dabei = 0, schieben = 0;
    for (auto& p : sp) {
        if (!p.aktiv || p.z == SZ::Blase) continue;
        raus(p.pos, 1.35f);
        // auf dem letzten Stück genügt es, am Ziel zu warten
        dabei += laenge(p.pos - k.pos) < 7 || (k.nr + 1 >= int(plan.weg.size()) && laenge(p.pos - plan.ziel) < 8);
        schieben += laenge(p.pos - k.pos) < 2.6f;
    }
    for (auto& g : ge)
        if (g.lebt && !steht(g.art) && g.art != Art::Teil) raus(g.pos, 1.4f);
    const auto& weg = plan.weg;
    V2 vorn = k.nr < int(weg.size()) ? norm(weg[k.nr] - k.pos) : k.blick;
    bool staub = false;
    for (auto& d : dinge)
        staub |= d.art == DA::Haufen && !d.fertig && laenge(d.pos - k.pos) < 2.9f && punkt(d.pos - k.pos, vorn) > .3f;
    KH neu = k.nr >= int(weg.size()) ? KH::Ziel
             : kampf >= 0            ? KH::Kampf
             : gegnerBei(k.pos, 10)  ? KH::Gegner
             : staub                 ? KH::Staub
             : !dabei                ? KH::Allein
                                     : KH::Faehrt;
    if (neu != k.halt && neu != KH::Faehrt) melde(EA::Halt, k.pos, float(int(neu)));
    k.halt = neu;
    k.allein = neu == KH::Allein ? k.allein + 1 : 0;
    float soll = neu == KH::Faehrt ? 2.2f + .35f * schieben : 0;  // wer nah dran ist, schiebt mit
    k.tempo += std::clamp(soll - k.tempo, -.15f, .05f);
    if (k.tempo <= 0 || k.nr >= int(weg.size())) return;
    float s = k.tempo * DT;
    k.strecke += s;
    k.pos = k.pos + vorn * std::min(s, laenge(weg[k.nr] - k.pos));
    k.blick = norm(k.blick + vorn * .05f);
    if (laenge(weg[k.nr] - k.pos) < .05f) k.nr++;
}

// Ein Busch, der wackelt: Kommt jemand näher, springt etwas heraus.
void Welt::bueschelTakt() {
    if (kampf >= 0 || gewonnen) return;
    for (auto& d : dinge) {
        if (d.art != DA::Busch || d.fertig) continue;
        bool nah = karren.da && laenge(karren.pos - d.pos) < 6;
        for (auto& p : sp) nah |= p.aktiv && p.z != SZ::Blase && laenge(p.pos - d.pos) < 5;
        if (!nah) continue;
        d.fertig = true;
        melde(EA::Busch, d.pos);
        float f = w.mehrAnzahl[std::max(0, spielerzahl() - 1)] * w.stufe[int(stufe)].anzahl;
        for (int a = 0, n = 0; a < ARTEN; a++)
            for (int m = d.schar[a] ? std::max(1, int(std::lround(d.schar[a] * f))) : 0; m-- > 0; n++)
                erzeuge(Art(a), d.pos + V2{std::sin(n * 2.1f), std::cos(n * 2.1f)} * (.6f + n * .2f));
    }
}
}  // namespace sim
