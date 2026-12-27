// Flüsterwald: Glocken und Schläfer, Sammeln im Vorbeigehen, Dorfbewohner, Fahnen
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
V2 glockeOrt(const Ding& d, int takt) {
    float f = d.pendelt ? .5f - .5f * std::cos((takt + d.pos.x * 40) * 6.2832f / PENDEL) : 0;
    return d.pos + (d.loch - d.pos) * f;
}
void Welt::weck(int i) {
    auto& g = ge[i];
    if (!g.lebt || g.z != GZ::Schlaeft) return;
    if (kampf >= 0 && !plan.kampf[size_t(kampf)].f.drin(g.pos)) return;  // neben dem Kampfplatz schläft er weiter, auch wenn die Glocke läutet
    g.z = GZ::Pause, g.t = 0, g.dauer = 34;  // reibt sich erst die Augen
    melde(EA::Wach, g.pos);
}
const Ding* Welt::fehlender() const {
    if (!level || kampf >= 0 || kampfZahl < int(plan.kampf.size()) || gesammelt >= plan.mindestens) return nullptr;
    const Ding* wen = nullptr;
    float nah = 1e9f;
    for (auto& d : dinge)
        if (d.art == DA::Bewohner && !d.fertig && !d.gefangen)
            for (auto& p : sp)
                if (p.aktiv && laenge(p.pos - d.pos) < nah) nah = laenge(p.pos - d.pos), wen = &d;
    return wen;
}
void Welt::waldTakt() {
    if (gewonnen) return;
    bool mensch = false;
    for (auto& p : sp) mensch |= p.aktiv && !p.computer;
    for (size_t n = 0; n < dinge.size(); n++) {
        auto& d = dinge[n];
        if (d.art == DA::Glocke && kampf < 0) {
            if (d.nr > 0) {
                d.nr--;
                continue;
            }
            V2 o = glockeOrt(d, takt);
            bool an = false;
            for (auto& p : sp)  // ein Computer verdirbt den Menschen das Schleichen nicht
                an |= p.aktiv && p.z != SZ::Blase && laenge(p.pos - o) < GLOCKE_R && (!p.computer || !mensch);
            if (!an) continue;
            d.nr = 150;
            int n = 0;
            for (int g = 0; g < MAX_GEGNER; g++)
                if (ge[g].lebt && ge[g].z == GZ::Schlaeft && laenge(ge[g].pos - o) < GLOCKE_WEIT) weck(g), n++;
            melde(EA::Glocke, o, float(n));
        } else if (d.art == DA::Gloeckchen && !d.fertig && kampf < 0 && kampfZahl > licht.platz) {
            d.wer = -1;  // brennt das Dorffeuer, haben alle warme Hände. So geht keines verloren
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && sp[i].z != SZ::Blase && laenge(sp[i].pos - d.pos) < LI_TAUT) d.wer = i;
            d.auf = std::max(0.f, d.auf + (d.wer >= 0 ? 1.f / 50 : -.004f));
            if (d.auf < 1) continue;
            d.fertig = true, d.t = 0;
            gesammelt += plan.sammeln == d.art;
            gutschrift(d.wer, 5);
            melde(EA::Gloeckchen, d.pos, float(gesammelt));
        } else if ((d.art == DA::Blume || d.art == DA::Wimpel || d.art == DA::Bewohner || d.art == DA::Brett ||
                    d.art == DA::Muetze || (d.art == DA::Flocke && kampfZahl > schlacht.platz)) &&
                   !d.fertig && !d.gefangen && (kampf < 0 || d.art == DA::Muetze)) {
            for (int i = 0; i < MAX_SPIELER && !d.fertig; i++)
                if (sp[i].aktiv && sp[i].z != SZ::Blase && laenge(sp[i].pos - d.pos) < 1.35f) {
                    d.fertig = true, d.t = 0, d.wer = i;
                    d.nr = gesammelt;
                    gesammelt += plan.sammeln == d.art;
                    melde(EA::Gefunden, d.pos, float(int(d.art)));
                }
        } else if (d.art == DA::Wurzel && !d.fertig && kampf < 0) {
            if (d.nr > 0) d.nr--;
            for (auto& g : ge)
                if (g.lebt && g.quelle == int(n)) d.nr = 100;
            int wen = -1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && sp[i].z != SZ::Blase && laenge(sp[i].pos - d.pos) < 7 &&
                    (wen < 0 || laenge(sp[i].pos - d.pos) < laenge(sp[wen].pos - d.pos)))
                    wen = i;
            if (d.nr <= 0 && wen >= 0) wurzelLos(d.pos, wen, int(n));
        } else if (d.art == DA::Bewohner && d.fertig) {  // läuft dem nächsten Helden nach, einer hinter dem anderen
            int h = -1;
            float nah = 1e9f;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && sp[i].z != SZ::Blase && laenge(sp[i].pos - d.pos) < nah)
                    nah = laenge(sp[i].pos - d.pos), h = i;
            d.auf = 0;
            if (h < 0) continue;
            V2 weg = sp[h].pos - d.pos;
            for (auto& o : dinge)  // sie stehen nicht ineinander
                if (&o != &d && o.art == DA::Bewohner && o.fertig && laenge(o.pos - d.pos) < 1.1f)
                    d.pos = d.pos + (laenge(o.pos - d.pos) > .01f ? norm(d.pos - o.pos) : V2{1, .3f}) * .02f;
            float halt = 1.9f + .55f * float(d.nr);
            if (nah > 17 && kampf < 0)
                d.pos = sp[h].pos - norm(weg) * 2;  // abgehängt: holt mit einem Satz auf
            else if (nah > halt) {
                float v = std::min(6.2f, 2.5f + (nah - halt) * 2);
                d.pos = d.pos + norm(weg) * (v * DT), d.auf = 1;
            }
            d.dreh = std::atan2(weg.x, weg.z) * 57.29578f;
            imFeld(d.pos, .45f);
        }
    }
    if (fahnenZahl()) fahnenTakt();
}

// ---------- Fahnenklau ----------
int Welt::fahnenZahl() const { return kampf < 0 ? 0 : std::min(plan.kampf[kampf].fahnen, 1 + spielerzahl()); }
int Welt::daheim() const {
    int n = 0;
    for (int i = 0; i < fahnenZahl(); i++) n += fahnen[i].z == FZ::Daheim;
    return n;
}
int Welt::traegt(int i) const {
    for (int k = 0; k < fahnenZahl(); k++)
        if (fahnen[k].z == FZ::Held && fahnen[k].wer == i) return k;
    return -1;
}
V2 Welt::fahnenplatz(int i, bool heim) const {
    const auto& k = plan.kampf[kampf];
    return (heim ? k.heim : k.lager) + V2{0, (i - (fahnenZahl() - 1) * .5f) * 1.5f};
}
void Welt::fahnenTakt() {
    const auto& platz = plan.kampf[kampf];
    if (raubPause > 0) raubPause--;
    fahnenZeit++;
    for (int& r : fahneRuhe) r = std::max(0, r - 1);
    for (int i = 0; i < fahnenZahl(); i++) {
        auto& f = fahnen[i];
        f.t++;
        auto setze = [&](FZ z, int wer, EA e) { f.z = z, f.wer = wer, f.t = 0, melde(e, f.pos, float(i)); };
        if (f.z == FZ::Lager) f.pos = fahnenplatz(i, false);
        if (f.z == FZ::Daheim) f.pos = fahnenplatz(i, true);
        if ((f.z == FZ::Lager || f.z == FZ::Liegt) && wellenPause <= 0 && f.t > 20)
            for (int k = 0; k < MAX_SPIELER; k++) {
                auto& p = sp[k];
                if (!p.aktiv || laesstLos(p) || traegt(k) >= 0 || fahneRuhe[k] > 0 ||
                    laenge(p.pos - f.pos) > 1.2f)
                    continue;
                f.nah = 1e9f, f.steht = 0;
                setze(FZ::Held, k, EA::FahneHoch);
                break;
            }
        if (f.z == FZ::Held) {
            auto& p = sp[f.wer];
            f.pos = p.pos;
            if (!p.aktiv || laesstLos(p)) {
                f.pos = p.pos + norm(p.pos - platz.lager) * -1.f;
                imFeld(f.pos, .6f);
                setze(FZ::Liegt, -1, EA::FahneFaellt);
            } else if (laenge(p.pos - platz.heim) < 2.4f) {
                gutschrift(f.wer, 6);
                setze(FZ::Daheim, -1, EA::FahneHeim);
                raubPause = std::max(raubPause, 420);
            } else {  // kommt der Träger nicht voran, nimmt ihm ein Freund die Fahne im Vorbeigehen ab
                const float d = laenge(p.pos - platz.heim);
                f.steht = d < f.nah - .5f ? 0 : f.steht + 1, f.nah = f.steht ? f.nah : d;
                for (int k = 0; k < MAX_SPIELER && f.steht > FAHNE_STEHT; k++) {
                    auto& q = sp[k];
                    if (k == f.wer || !q.aktiv || q.z == SZ::Blase || q.z == SZ::Getroffen || traegt(k) >= 0 ||
                        fahneRuhe[k] > 0 || laenge(q.pos - p.pos) > 1.5f)
                        continue;
                    fahneRuhe[f.wer] = 480;
                    f.nah = 1e9f, f.steht = 0;
                    setze(FZ::Held, k, EA::FahneHoch);
                }
            }
        } else if (f.z == FZ::Kobold) {
            auto& g = ge[f.wer];
            if (!g.lebt || g.art != Art::Kobold || g.dieb != 2)
                setze(FZ::Liegt, -1, EA::FahneFaellt);
            else {
                f.pos = g.pos;
                if (laenge(g.pos - platz.lager) < 1.6f) g.dieb = 0, setze(FZ::Lager, -1, EA::FahneWeg);
            }
        }
    }
    for (auto& g : ge)  // wer keine Fahne mehr im Sinn hat, kämpft wieder
        if (g.lebt && g.dieb == 1) g.dieb = 0;
    for (int i = 0; i < fahnenZahl(); i++) {  // liegt eine herum, holt sie der nächste Kobold. Später auch vom Mast
        auto& f = fahnen[i];
        bool raub = f.z == FZ::Daheim && platz.raub && raubPause == 0 && daheim() < fahnenZahl();
        for (auto& o : fahnen) raub &= o.z != FZ::Kobold;
        if (!raub && (f.z != FZ::Liegt || f.t < 200)) continue;
        int k = -1;
        for (int g = 0; g < MAX_GEGNER; g++)
            if (ge[g].lebt && ge[g].art == Art::Kobold && !ge[g].dieb && ge[g].z != GZ::Entsteht &&
                (k < 0 || laenge(ge[g].pos - f.pos) < laenge(ge[k].pos - f.pos)))
                k = g;
        if (k < 0) continue;
        ge[k].dieb = 1, ge[k].nach = f.pos;
        if (laenge(ge[k].pos - f.pos) < 1.1f && ge[k].z == GZ::Laeuft && ge[k].eis <= 0) {
            ge[k].dieb = 2;
            f.z = FZ::Kobold, f.wer = k, f.t = 0;
            melde(EA::FahneRaub, f.pos, float(i));
        } else if (raub)
            break;  // immer nur einer auf einmal
    }
}
// Mit Fahne im Sinn läuft ein Kobold dorthin oder zurück ins Lager, statt zu kämpfen
bool Welt::kobold(int i, float tempo) {
    auto& g = ge[i];
    if (!g.dieb || !fahnenZahl()) return false;
    V2 d = norm((g.dieb == 2 ? plan.kampf[kampf].lager : g.nach) - g.pos);
    g.blick = norm(g.blick + d * .3f);
    g.pos = g.pos + d * (tempo * (g.dieb == 2 ? .72f : 1.f) * DT);
    return true;
}
}  // namespace sim
