// Springen: B, in der Luft noch einmal. Hinunter geht es schneller als hinauf, und wer rennt, behält sein Tempo: So fühlt es sich direkt an. A in der Luft ist der Sprungschlag. Was über den Boden läuft, geht unten durch
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
void Welt::springen(int i) {
    auto& p = sp[i];
    const bool doppelt = p.z == SZ::Luft && p.kante <= 0;  // gerade erst von der Kante gelaufen: noch der erste Sprung
    p.kante = 0;
    const float hoch = std::sqrt(1 + ksWert(i, KS::Feder));
    p.vy = doppelt ? std::max(p.vy, w.k.luft_doppelt * hoch) : w.k.luft_ab * hoch;  // der Dampf trägt weiter als der zweite Sprung
    p.luft = doppelt ? p.luft + 1 : 1;
    p.hMerken = 0, p.schlag = false;
    if (!doppelt) p.puff = p.gesaust = p.gehagelt = false, p.dampf = 0, p.huepf = p.schwebt = p.traegt = 0, p.nochSaus = mehrSpurts(i);
    p.saust = p.hagel = 0, p.sturz = 0;
    if (!doppelt) p.eilt = p.rennt, p.z = SZ::Luft, p.t = p.ladung = 0, p.voll = p.rennt = false;
    melde(EA::Sprung, p.pos, float(i), El::Kein, {doppelt ? 1.f : 0.f, 0});
}
// Luftsprint: R in der Luft, einmal je Sprung. Er saust waagerecht los und fällt erst danach weiter
void Welt::luftsprint(int i, V2 weg) {
    auto& p = sp[i];
    p.rolle = laenge(weg) > 0 ? norm(weg) : p.blick;
    if (!p.halten) p.blick = p.rolle;
    p.nochSaus -= p.gesaust;
    p.gesaust = true, p.saust = LUFT_SAUST, p.kante = p.yMerken = 0;  // der Druck ist verbraucht, sonst rollt er beim Landen gleich noch einmal
    p.schutz = std::max(p.schutz, LUFT_SAUST);
    melde(EA::Luftsprint, p.pos, float(i), El::Kein, p.rolle);
}
void Welt::inDerLuft(int i, const Eingabe& e, bool neuA, bool neuH) {
    auto& p = sp[i];
    if (p.kante > 0) p.kante--;
    if (plan.wolke && windBei(p.pos, .15f) >= 0) neuH = false;  // hier heißt B: tragen lassen
    if (p.dampf > 0) neuH = false;  // oben auf der Wolke tut B nichts, damit man nicht aus Versehen früher fällt
    if (neuH && plan.pilze && p.vy < 0 && p.y < 2.6f && pilzBei(p.pos, .4f) >= 0)  // gleich landet er auf einem Leuchtpilz: Das B ist für den gemeint
        p.hMerken = 16;
    else if (neuH && p.luft < maxSpruenge(i) && !p.schlag && (p.y - unter(p.pos, p.y) > .35f || p.vy > 0 || p.kante > 0))
        springen(i);
    else if (neuH)  // kurz vor dem Boden ist der nächste Sprung gemeint
        p.hMerken = 8;
    if (p.taucht) p.vy = std::min(p.vy, -21.f), p.schutz = std::max(p.schutz, 3);
    const float ueber = p.y - unter(p.pos, p.y);
    if (neuA && !p.schlag && p.hagel <= 0 && ueber > .25f) {
        p.saust = 0;
        if (p.held == Held::Schuetze && !p.gehagelt && ueber > .5f)  // erst der Pfeilregen, beim zweiten A der Stampfer
            p.gehagelt = true, p.hagel = HAGEL;
        else {
            p.schlag = true, p.vy = -4;
            if (p.held == Held::Ritter && ueber > .6f) p.sturz = ueber, p.schwebt = STURZ_HAELT;
        }
    }
    if (p.hagel > 0) {  // Finn steht in der Luft und schießt drei Pfeile im Fächer hinunter
        if (const int n = p.hagel == HAGEL - 3 ? 0 : p.hagel == HAGEL - 8 ? 1 : p.hagel == HAGEL - 13 ? 2 : -1; n >= 0) {
            const V2 quer{p.blick.z, -p.blick.x};
            const float seit[3] = {0, -.22f, .22f};
            schiesse(GA::Pfeil, p.pos + p.blick * .5f, norm(p.blick + quer * seit[n]) * 15.f, 40, int(w.held[int(p.held)].schaden * w.k.hagel_schaden + .5f), i, 1);
            for (auto& s : gs)
                if (s.lebt && s.besitzer == i && s.ttl == 40 && s.hoch <= 0) s.hoch = p.y;
            melde(EA::Hagel, p.pos, float(i), El::Kein, {float(n), 0});
        }
        if (neuA && p.hagel < HAGEL) p.schwebt = 1;  // noch einmal A: danach gleich der Stampfer
        p.vy = 0;
        if (--p.hagel) return;
        if (p.schwebt) p.schlag = true, p.vy = -4;
    }
    if (p.sturz > 0) {  // Runa hält kurz an, dann stürzt sie schräg nach vorn
        if (p.schwebt > 0) return void((p.schwebt--, p.vy = 0));
        p.schub = p.blick * STURZ_VOR, p.vy = std::min(p.vy, -STURZ_TIEF), p.schutz = std::max(p.schutz, 3);
    }
    if (p.schlag && p.held == Held::Klapper && p.vy < 0 && huepfkopf(i)) return;
    if (p.held == Held::Magier && e.hoch && !p.schlag && p.saust <= 0 && p.vy < -SCHWEB_SINKT && p.schwebt < SCHWEBEN && ueber > .3f) p.schwebt++, p.vy = -SCHWEB_SINKT + w.k.luft_schwer * w.k.luft_fall * DT;
    if (p.saust > 0) {
        p.schub = p.rolle * (--p.saust ? LUFT_TEMPO : 5.f), p.vy = 0;
        if (!p.schlag) return;
        p.saust = 0;
    }
    if (p.dampf > 0) {  // die Dampfwolke: erst hinauf, dann drei Sekunden oben. Mit A stürzt er sich vorher hinunter
        if (p.schlag) p.dampf = 0;
        else if (p.vy <= 0) {
            if (p.dampf == SCHLOT_TRAEGT) melde(EA::SchlotOben, p.pos, float(i));
            p.dampf--, p.vy = 0;
            return;
        }
    }
    const float zieht = p.schlag ? 62 : p.vy > 0 && !e.hoch && p.luft < 2 && !p.puff ? w.k.luft_schwer / w.k.luft_kurz
                        : p.vy < 0 && e.hoch && ksStufe(i, KS::Wolken) > 1        ? w.k.luft_schwer * .6f  // mit dem Wolkenstein sinkt er langsamer, solange B gedrückt bleibt
                        : p.vy < 0                                                ? w.k.luft_schwer * w.k.luft_fall
                                                                                  : w.k.luft_schwer;
    if (!windTraegt(i, e.hoch)) p.vy -= zieht * DT;
    if (fliegtSacht(i, e.hoch)) p.vy = std::max(p.vy, -FLUEGEL_SINKT);
    p.y += p.vy * DT;
    const float boden = unter(p.pos, p.y - std::min(0.f, p.vy) * DT);
    if (p.y > boden || p.vy > 0) return;
    p.eilt = false;
    melde(EA::Landet, p.pos, float(i), El::Kein, {-p.vy, 0});
    p.y = boden, p.vy = 0;
    p.z = SZ::Frei, p.t = 0;
    if (p.schlag) sprungschlag(i);
    p.luft = 0;
    if (p.taucht) {  // die Druckwelle beim Eintauchen. Auf einem Podest bleibt es dabei
        p.taucht = p.schlag = false;
        melde(EA::KnGraebt, p.pos, float(i), El::Kein, {2, w.k.luft_radius});
        grabStoss(i, w.k.luft_radius, w.k.grab_welle, 5);
        if (kannGraben(i) && boden < .05f) eingraben(i, p.rolle);
        else p.grabPause = int(w.k.grab_pause * (1 - .15f * float(ksStufe(i, KS::Wind))));
    }
    p.schlag = p.puff = p.gesaust = p.gehagelt = false, p.sturz = 0, p.hagel = p.huepf = p.schwebt = p.traegt = 0;
}
// Mit dem Hammer aus dem Doppelsprung: die große Druckwelle
bool Welt::hammerWelle(int i) const { return sp[i].sturz > 0 && sp[i].luft >= 2 && ist(i, Held::Ritter, HAMMER); }
float Welt::sturzRadius(int i) const {
    return (w.k.luft_radius + w.k.sturz_radius * std::min(3.f, sp[i].sturz)) * (hammerWelle(i) ? w.k.hammer_welle : ist(i, Held::Ritter, WAECHTER) ? w.k.speer_eng : 1.f);
}
// Kleine fliegen im Bogen davon, große taumeln. Danach hat jeder eine Weile Ruhe davor
void Welt::hochwerfen(int g, V2 von) {
    auto& q = ge[g];
    if (!q.lebt || q.art == Art::Teil || steht(q.art) || q.wurfRuhe > 0 || q.hops > 0 || q.riese || fliegt(q) || dahin(q) || q.netz > 0 || q.sand > 0) return;
    const bool gross = schwer(q.art) || riesig(q.art) || q.gross;
    betaeube(g, gross ? 80 : HOPS_DAUER + 40);
    if (q.z != GZ::Betaeubt) return;  // ihn wirft gerade nichts um
    q.wurfRuhe = int(w.k.hammer_ruhe);
    for (auto& f : gf)
        if (f.von == g) f.lebt = false;
    if (!gross) q.hops = HOPS_DAUER, q.eis = 0, q.schub = norm(laenge(q.pos - von) > .05f ? q.pos - von : q.blick * -1.f) * w.k.hammer_wurf;
}
// Klapper kommt mit A von oben auf einen Gegner und federt wieder hoch. Mit jedem A nimmt er den nächsten
bool Welt::huepfkopf(int i) {
    auto& p = sp[i];
    if (p.huepf >= HUEPF_MAX || p.y > 1.7f) return false;
    int wen = -1;
    float nah = .75f;
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[g].lebt && ge[g].z != GZ::Entsteht && !ge[g].flach && !unten(ge[g]) && !dahin(ge[g]))
            if (const float d = abstand(ge[g], p.pos); d < nah) nah = d, wen = g;
    if (wen < 0) return false;
    p.huepf++;
    schadeGegner(wen, int(w.k.huepf_schaden), ge[wen].pos - p.pos, 3, i, Ha::Nah);
    p.vy = w.k.huepf_hoch, p.schlag = false, p.gesaust = false, p.luft = 1, p.schutz = std::max(p.schutz, 14);
    melde(EA::Huepfkopf, p.pos, float(i), El::Kein, {float(p.huepf), p.y});
    return true;
}
// Kleiner Stampfer beim Landen. Runas Sturzhieb ist die große Fassung: Je höher sie war, desto weiter und kräftiger. Die Farbe kommt von der Waffe
void Welt::sprungschlag(int i) {
    auto& p = sp[i];
    const float r = (p.sturz > 0 ? sturzRadius(i) : w.k.luft_radius) * (p.puff ? 1.5f : 1.f);  // aus der Höhe eines Dampfschlots wirkt er weiter
    const bool welle = hammerWelle(i), speer = p.sturz > 0 && ist(i, Held::Ritter, WAECHTER);
    melde(EA::Sprungschlag, p.pos, r, elementVon(p));
    int naechster = -1;  // den trifft der Speer besonders hart
    if (speer)
        for (int g = 0; g < MAX_GEGNER; g++)
            if (ge[g].lebt && ge[g].z != GZ::Entsteht && !steht(ge[g].art) && abstand(ge[g], p.pos) < (naechster < 0 ? r : abstand(ge[naechster], p.pos))) naechster = g;
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[g].lebt && unten(ge[g]) && abstand(ge[g], p.pos) < r + .4f) buddlerRaus(g, 140);  // aus dem Sand gestampft
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[g].lebt && abstand(ge[g], p.pos) < r) {
            schadeGegner(g, int((w.k.luft_schlag + w.k.sturz_schaden * std::min(3.f, p.sturz)) * (g == naechster ? w.k.speer_hart : 1.f)), ge[g].pos - p.pos, p.sturz > 0 ? 8 : 6, i, Ha::Nah, elementVon(p));
            if (p.sturz > 1.5f && ge[g].art != Art::Teil) betaeube(g, int(w.k.sturz_betaeubt)), ge[g].haltVon = i;
            if (welle) hochwerfen(g, p.pos);
        }
    if (p.sturz > 0) melde(EA::Sturzhieb, p.pos, r, elementVon(p), {p.sturz, welle ? 1.f : speer ? 2.f : 0.f});
    pfaehleTreffen(p.pos, r, i);
    p.abwehrPause = std::max(p.abwehrPause, 6);
    p.sprungPause = std::max(p.sprungPause, 8);
    p.komboZeit = 0;
}
// ---------- Podeste ----------
float Welt::unter(V2 p, float y) const {
    float h = 0;
    for (auto& d : dinge)
        if (d.art == DA::Podest && y >= PODEST_H[d.nr] - .12f && laenge(p - d.pos) < PODEST_R + .1f)
            h = std::max(h, PODEST_H[d.nr]);
    return h;
}
void Welt::podestTakt() {  // wer oben steht, holt die Belohnung für alle
    for (auto& d : dinge) {
        if (d.art != DA::Podest || d.fertig || d.fund == Fund::Nichts || kampf >= 0) continue;
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase || p.y < PODEST_H[d.nr] - .05f || laenge(p.pos - d.pos) > 1.1f) continue;
            d.fertig = true, d.t = 0;
            for (int k = 0; k < MAX_SPIELER; k++)
                if (sp[k].aktiv && sp[k].z != SZ::Blase) {
                    if (d.fund == Fund::Herz)
                        heile(k, 4, -1);
                    else
                        sp[k].energie = std::min(100, sp[k].energie + 50);
                }
            gutschrift(i, 6);
            melde(EA::Podest, d.pos, float(i), El::Kein, {float(int(d.fund)), PODEST_H[d.nr]});
            break;
        }
    }
}
}  // namespace sim
