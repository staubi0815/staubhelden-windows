// Tamo, der Totem-Hexer: Er erschafft Totems, die mitkämpfen. Von selbst schlagen sie langsam und schwach, trommelt er,
// sofort und kräftig, und haut ein Freund darauf, am stärksten.
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
static int mal(float a) { return std::max(1, int(std::lround(a))); }

float Welt::pfahlRadius(int i) const { return w.k.pfahl_radius * (1 + .1f * sp[i].vb[int(Vb::Abwehr)]); }
int Welt::pfahlArt(int i) const { return sp[i].gelernt ? sp[i].wahl : -1; }

// Vor den Helden, höchstens zwei. Das dritte ersetzt das älteste, so zieht Tamo mit ihnen um. Das Riesentotem zählt extra
void Welt::setzePfahl(int i, float weit, bool riese) {
    auto& p = sp[i];
    int frei = -1, alt = -1, n = 0;
    for (int k = 0; k < MAX_PFAEHLE; k++) {
        if (!pf[k].lebt) {
            if (frei < 0) frei = k;
            continue;
        }
        if (pf[k].besitzer != i || (pf[k].riese > 0) != riese) continue;
        n++;
        if (alt < 0 || pf[k].t > pf[alt].t) alt = k;
    }
    int k = n >= (riese ? 1 : PFAEHLE_JE) ? alt : frei;
    if (k < 0) return;
    V2 o = p.pos + p.blick * weit;
    imFeld(o, .5f);
    pf[k] = Pfahl{true, o, 0, i, 12, 0, riese ? int(w.k.totem_zeit) : 0, 0};
    melde(EA::PfahlSteht, o, float(i), El::Kein, {riese ? 1.f : 0.f, 0});
}
int Welt::totemNah(int i) const {  // das nächste, das gerade antworten kann. Steht nur ein müdes da, dann das
    int k = -1;
    float best = 1e9f;
    for (int n = 0; n < MAX_PFAEHLE; n++) {
        const auto& q = pf[n];
        const float l = laenge(q.pos - sp[i].pos);
        if (!q.lebt || q.besitzer != i || l > w.k.pfahl_weit) continue;
        if (const float wert = l + (q.ruhe > 0 ? 100 : 0); wert < best) best = wert, k = n;
    }
    return k;
}

// Alles, was ein Held im Umkreis (oder im Kegel vor sich) trifft, trifft auch die Pfähle
void Welt::pfaehleTreffen(V2 m, float r, int von, V2 blick, float kegel) {
    for (int k = 0; k < MAX_PFAEHLE; k++) {
        if (!pf[k].lebt || pf[k].ruhe > 0) continue;
        V2 d = pf[k].pos - m;
        if (laenge(d) > r + .4f || (kegel > -1 && laenge(d) > .5f && punkt(norm(d), blick) <= kegel)) continue;
        schlagPfahl(k, von);
    }
}

void Welt::schlagPfahl(int k, int von) {
    auto& q = pf[k];
    const int b = q.besitzer, art = pfahlArt(b);
    const bool selbst = von < 0, freund = von >= 0 && von != b;
    const float r = totemRadius(q) * (freund ? 1.15f : 1.f),
                st = (1 + w.k.besser_kraft * sp[b].vb[int(Vb::Laden)]) * (hart() ? w.k.hart_pfahl : 1.f) *
                     (selbst && !q.riese ? w.k.pfahl_halb : freund ? w.k.pfahl_freund : 1.f);
    // Von selbst geschlagen: Der nächste Trommelschlag darf gleich kommen
    q.ruhe = selbst ? std::max(q.ruhe, 10) : int(w.k.pfahl_ruhe * (hart() ? w.k.hart_ruhe : 1.f)), q.schlag = 14;
    if (selbst || !q.riese) q.still = 0;  // das Riesentotem heilt in seinem eigenen Takt weiter
    melde(EA::PfahlWelle, q.pos, r, El::Kein, {float(art), float(von)});
    const float schaden = art == DONNER   ? w.k.donner_schaden
                          : art == WIRBEL ? w.k.wirbel_schaden
                          : art == MUT    ? w.k.mut_schaden
                                          : w.k.pfahl_schaden;
    int traf = 0;
    ksQuelle = q.riese && selbst ? Quelle::X : Quelle::A;  // das Riesentotem trommelt von selbst, alles andere weckt A
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& o = ge[g];
        if (!o.lebt || o.z == GZ::Entsteht || o.flach || abstand(o, q.pos) > r + .3f) continue;
        const V2 d = o.pos - q.pos;
        const int vorher = o.art == Art::Teil ? boss.leben : o.leben;
        const bool zieht = art == WIRBEL && o.art != Art::Teil && !steht(o.art);
        // Der Schub klingt nach etwa einem Achtel ab, so landet jeder kurz vor dem Pfahl
        const float sog = std::max(0.f, laenge(d) - .9f - o.dick) / .119f;
        if (zieht && kugelt(o.art))  // den schießt schon ein Treffer weg, also gleich zum Pfahl hin
            schadeGegner(g, mal(schaden * st), d * -1.f, sog, still(b), Ha::Zauber);
        else {
            schadeGegner(g, mal(schaden * st), d,
                         art == WIRBEL   ? 0.f
                         : art == DONNER ? 3.f
                                         : 5.f,
                         still(b), art == DONNER ? Ha::Knall : Ha::Zauber);
            if (zieht && o.lebt && !o.flach) o.schub = o.schub + norm(d) * (schwer(o.art) ? -.4f * sog : -sog);
        }
        traf += !steht(o.art) && (!o.lebt || (o.art == Art::Teil ? boss.leben : o.leben) < vorher);
        if (art == DONNER && !selbst && o.lebt && o.donnerRuhe <= 0) {  // danach steht er eine Weile fest auf den Beinen
            betaeube(g, int(w.k.donner_betaeubt * (schwer(o.art) ? .6f : 1.f)));
            o.haltVon = b, o.donnerRuhe = int(w.k.donner_ruhe);
        }
    }
    ksQuelle = Quelle::Raten;
    if (q.riese && selbst) {  // heilt alle, die bei ihm stehen, Tamo selbst nur bei jeder zweiten Welle: Er ist für die anderen da
        q.welle++;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && laenge(sp[i].pos - q.pos) < r + .5f && (i != b || q.welle % 2 == 0))
                heile(i, int(w.k.totem_heilt), b);
    }
    if (art == MUT || q.riese)
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && (art == MUT || i != b) && sp[i].z != SZ::Blase && laenge(sp[i].pos - q.pos) < r + .8f) {
                if (sp[i].mut <= 0) melde(EA::Mut, sp[i].pos, float(i));
                sp[i].mut = int(w.k.mut_dauer * (1 + w.k.besser_abwehr * sp[b].vb[int(Vb::Abwehr)]));
                if (i != b && traf) gutschrift(b, 1);
            }
    if (!traf) return;
    sp[b].pfahl++;
    if (von >= 0 && von != b) {  // zwei Helden, eine Welle: das ist Zusammenspiel
        gutschrift(von, 2), gutschrift(b, 2);
        sterneDazu(von, 4);
        sterneDazu(b, 4);
    }
}

// Trommelschlag: Steht kein Totem in der Nähe und kommt ein Gegner, baut er eins. Sonst schlägt sein nächstes Totem zu, auch von
// weitem. Voll aufgeladen antworten alle seine Totems, egal wie weit weg
void Welt::trommeln(int i) {
    auto& p = sp[i];
    const auto& h = w.held[int(p.held)];
    const float st = p.voll ? 1 + w.k.besser_kraft * p.vb[int(Vb::Laden)] : 1.f;
    const float r = (p.voll ? w.k.trommel_radius : h.reichweite) * (1 + ksWert(i, KS::Weit));
    melde(EA::Trommelschlag, p.pos, r, El::Kein, {p.voll ? 1.f : 0.f, 0});
    int k = totemNah(i);
    if (k < 0 && p.abwehrPause == 0) {
        float nah = w.k.pfahl_weit;
        for (auto& g : ge)
            if (g.lebt && g.z != GZ::Schlaeft && !steht(g.art)) nah = std::min(nah, abstand(g, p.pos));
        if (nah < w.k.pfahl_weit) {
            setzePfahl(i, std::clamp(nah - .5f, 1.2f, 3.5f));
            p.abwehrPause = abwehrZeit(i);
        }
    }
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[g].lebt && ge[g].z != GZ::Entsteht && abstand(ge[g], p.pos) < r + .3f)
            schadeGegner(g, mal((p.voll ? w.k.trommel_schaden : h.schaden) * st), ge[g].pos - p.pos, p.voll ? 8.f : 4.f,
                         i, Ha::Nah);
    for (int n = 0; n < MAX_PFAEHLE; n++)
        if (pf[n].lebt && pf[n].besitzer == i && pf[n].ruhe <= 0 && (p.voll || n == k)) {
            melde(EA::PfahlRuf, p.pos, float(i), El::Kein, pf[n].pos);
            schlagPfahl(n, i);
        }
    pfaehleTreffen(p.pos, r, i);
    if (!p.voll) return;  // der Bär unten im Totem wacht auf und stürmt geradeaus los. Totems auf seinem Weg weckt er noch einmal
    schiesse(GA::Zauber, p.pos + p.blick * .5f, p.blick * BAER_TEMPO, int(w.k.baer_weit / BAER_TEMPO * 60), mal(w.k.baer_schaden * st), i, 99, El::Kein, true);
    for (auto& s : gs)
        if (s.lebt && s.besitzer == i && s.durch == 99 && s.art == GA::Zauber) s.baer = true;
}

// X: Ein Riesentotem wächst aus dem Boden. Es schlägt von selbst, heilt alle darin und macht sie stark
void Welt::riesentotem(int i) {
    auto& p = sp[i];
    if (p.t < TOTEM_WIRK) p.schutz = std::max(p.schutz, 2);
    if (p.t == TOTEM_WIRK) setzePfahl(i, 2.f, true);
    if (p.t >= TOTEM_ENDE) p.z = SZ::Frei;
}

void Welt::pfaehleTakt() {
    for (int k = 0; k < MAX_PFAEHLE; k++) {
        auto& q = pf[k];
        if (!q.lebt) continue;
        if (q.ruhe > 0) q.ruhe--;
        if (q.schlag > 0) q.schlag--;
        if (++q.t > PFAHL_STEHT || !sp[q.besitzer].aktiv || (q.riese && --q.riese == 0)) {
            q.lebt = false;
            continue;
        }
        const float warten = (q.riese ? w.k.totem_takt : w.k.pfahl_selbst) * (hart() ? w.k.hart_ruhe : 1.f);
        if (++q.still < int(warten) || (q.ruhe > 0 && !q.riese)) continue;
        bool da = q.riese;  // sonst nur, wenn jemand Waches in der Nähe ist
        for (auto& g : ge)
            da |= g.lebt && g.z != GZ::Entsteht && g.z != GZ::Schlaeft && !g.flach && !steht(g.art) && abstand(g, q.pos) < totemRadius(q);
        if (da) schlagPfahl(k, -1);
    }
    for (auto& s : gs) {  // Schüsse der Helden wecken sie im Vorbeiflug und fliegen weiter
        if (!s.lebt || s.art == GA::Feind || s.besitzer < 0) continue;
        for (int k = 0; k < MAX_PFAEHLE; k++)
            if (pf[k].lebt && pf[k].ruhe <= 0 && laenge(pf[k].pos - s.pos) < .75f) schlagPfahl(k, s.besitzer);
    }
    for (auto& p : sp)
        if (p.mut > 0) p.mut--;
    for (auto& g : ge)
        if (g.donnerRuhe > 0) g.donnerRuhe--;
}
}  // namespace sim
