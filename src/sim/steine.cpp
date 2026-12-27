// Diamanten und Kraftsteine: Diamanten springen aus Gegnern, Krügen und Truhen und fliegen zum nächsten Helden, alles geht in eine gemeinsame Kasse.
// Kraftsteine steckt sich ein Held im Dorf in seine Plätze. Sie machen stärker, was er schon kann, und ruhen in Minispielen. Plan: docs/EDELSTEINE.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int DIA_HUEPFT = 22, DIA_LIEGT = 34, DIA_WARTET = 110, DIA_GEGNER = 4, DIA_KRUG = 5;  // Takte. Jeder vierte Gegner, jeder fünfte Krug
constexpr int BLAU_LEVEL = 15, BLAU_ARENA = 40, GRUEN_ARENA = 6, KRUG_LEVEL = 6;  // mehr Blaue gibt es in einem Durchgang nicht, sonst lohnt es sich, Gegner zu sammeln statt zu spielen
constexpr float DIA_NAH = 3.2f, BUND_WEIT = 3.5f, BUND_MEHR = 1.25f;
const char* const KS_NAMEN[KRAFTSTEINE] = {"Herzstein", "Kraftstein", "Weitstein", "Funkenstein", "Blitzstein", "Federstein", "Wolkenstein", "Windstein"};
const float KS_WERT[KRAFTSTEINE][KS_STUFEN + 1] = {{0, 1, 2, 3}, {0, .10f, .18f, .25f}, {0, .12f, .22f, .30f}, {0, .15f, .28f, .40f}, {0, .15f, .28f, .40f}, {0, .10f, .20f, .30f}, {0, 1, 1, 2}, {0, 1, 2, 2}};
static bool verbindet(KS k) { return k != KS::Herz && k != KS::Wolken && k != KS::Wind; }

// ---------- Kraftsteine ----------
void Welt::steineTragen(int i, const std::array<int, KRAFTSTEINE>& stufen) {
    auto& p = sp[size_t(i)];
    const int vorher = p.ks[size_t(KS::Herz)];
    for (size_t k = 0; k < stufen.size(); k++) p.ks[k] = std::clamp(stufen[k], 0, KS_STUFEN);
    const int um = 2 * (p.ks[size_t(KS::Herz)] - vorher);  // halbe Herzen
    if (!p.aktiv || !um) return;
    p.maxLeben += um, p.leben = std::clamp(p.leben + um, 1, p.maxLeben);
}
int Welt::ksStufe(int i, KS k) const { return i < 0 || spiel.art != SA::Keins ? 0 : sp[size_t(i)].ks[size_t(k)]; }
// Zwei Freunde mit dem gleichen Stein nah beieinander: Er wirkt bei beiden stärker
int Welt::ksBund(int i, KS k) const {
    if (!verbindet(k) || ksStufe(i, k) <= 0 || !sp[size_t(i)].aktiv || sp[size_t(i)].z == SZ::Blase) return -1;
    for (int n = 0; n < MAX_SPIELER; n++)
        if (n != i && sp[size_t(n)].aktiv && sp[size_t(n)].z != SZ::Blase && ksStufe(n, k) > 0 && laenge(sp[size_t(n)].pos - sp[size_t(i)].pos) < BUND_WEIT) return n;
    return -1;
}
float Welt::ksWert(int i, KS k) const {
    const int s = ksStufe(i, k);
    const float weg = k == KS::Weit && kann(i, Kann::Groesser) ? .25f : 0;
    return (s ? KS_WERT[size_t(k)][size_t(s)] * (ksBund(i, k) >= 0 ? BUND_MEHR : 1.f) : 0.f) + weg;
}
int Welt::ksRest(float genau, float& rest) {  // Schaden und Sterne sind ganze Zahlen: Was beim Runden übrig bleibt, zählt beim nächsten Mal mit
    genau += rest;
    const int ganz = int(genau + 1e-4f);
    rest = std::max(0.f, genau - float(ganz));
    return ganz;
}
// Der Kraftstein gilt für A, der Funkenstein für X. Bomben, Netze, Feuer am Gegner und alles aus der Umgebung bekommen nichts dazu
int Welt::ksSchaden(int von, int schaden, Ha art) {
    const int i = wer(von);
    if (i < 0 || i >= MAX_SPIELER || schaden <= 0) return schaden;
    const Quelle q = ksQuelle != Quelle::Raten ? ksQuelle : von >= 0 ? Quelle::A : art == Ha::Neben || art == Ha::Knall || sp[size_t(i)].kraft != Kr::Keine ? Quelle::Sonst : Quelle::X;
    const auto& f = sp[size_t(i)].pfad;
    ksGross = q == Quelle::X || (q == Quelle::A && ksVoll);
    if (q == Quelle::Sonst) {  // Bomben, Netze, Kopfstöße: vom besseren Weg die Hälfte
        const float mehr = w.k.pfad_schaden * .5f * float(std::max(f[0], f[1]));
        return mehr > 0 ? ksRest(float(schaden) * (1 + mehr), sp[size_t(i)].ksUebrig[1]) : schaden;
    }
    const float mehr = ksWert(i, q == Quelle::A ? KS::Kraft : KS::Funken) + w.k.pfad_schaden * float(f[q == Quelle::A ? 0 : 1]);
    return mehr > 0 ? ksRest(float(schaden) * (1 + mehr), sp[size_t(i)].ksUebrig[q == Quelle::A ? 0 : 1]) : schaden;
}
void Welt::sterneDazu(int i, int n) {
    auto& p = sp[size_t(i)];
    if (const float mehr = ksWert(i, KS::Blitz) + w.k.pfad_stern * float(p.pfad[size_t(Pf::Spezial)]); mehr > 0) n = ksRest(float(n) * (1 + mehr), p.ksUebrig[2]);
    p.energie = std::min(100, p.energie + n);
}
int Welt::maxSpruenge(int i) const { return 2 + int(KS_WERT[size_t(KS::Wolken)][size_t(ksStufe(i, KS::Wolken))]); }
int Welt::mehrSpurts(int i) const { return int(KS_WERT[size_t(KS::Wind)][size_t(ksStufe(i, KS::Wind))]); }
void Welt::spurtPause(int i) {  // mit dem Windstein geht es gleich noch einmal, erst danach muss er verschnaufen
    auto& p = sp[size_t(i)];
    if (p.spurt < mehrSpurts(i))
        p.spurt++, p.spurtZeit = 50, p.sprungPause = p.held == Held::Magier ? 14 : 4;
    else
        p.spurt = p.spurtZeit = 0, p.sprungPause = int(w.k.sprung_pause * (ksStufe(i, KS::Wind) == KS_STUFEN ? .6f : 1.f));
}

// ---------- Diamanten ----------
void Welt::diaLegen(V2 o, Dia a, int n) {
    if (!edel) return;
    for (; n > 0; n--) {
        auto frei = std::find_if(dia.begin(), dia.end(), [](auto& d) { return !d.lebt; });
        const float winkel = float(diaNr++) * 2.4f;
        if (frei == dia.end()) {  // kein Platz mehr: gleich in die Kasse, verloren geht nie einer
            beute += DIA_WERT[size_t(a)], diaZahl[size_t(a)]++;
            continue;
        }
        *frei = Diamant{true, a, o, o + V2{std::sin(winkel), std::cos(winkel)} * (.8f + .25f * float(int(a))), o, 0, -1, 0};
        imFeld(frei->nach, .5f);
        melde(EA::DiaDa, o, float(int(a)), El::Kein, frei->nach);
    }
}
void Welt::diaGegner(int i) {  // jeder vierte lässt einen Blauen fallen, die Großen einen Grünen
    const auto& g = ge[size_t(i)];
    if (!edel || g.matt || g.trug) return;
    // 30 Wellen haben viel mehr Große als ein Level. Ohne Grenze kaufte ein einziger Lauf den halben Laden leer
    if ((g.gross || riesig(g.art)) && (!plan.arena || diaGruen < GRUEN_ARENA)) return diaGruen++, diaLegen(g.pos, Dia::Gruen);
    if (++diaBesiegt % DIA_GEGNER == 0 && diaBlau < (plan.arena ? BLAU_ARENA : BLAU_LEVEL)) diaBlau++, diaLegen(g.pos, Dia::Blau);
}
void Welt::diaKrug(V2 o) {
    if (edel && ++diaKruege % DIA_KRUG == 0 && diaKruege <= DIA_KRUG * KRUG_LEVEL) diaLegen(o, Dia::Blau);
}
void Welt::diaTakt() {
    for (auto& d : dia) {
        if (!d.lebt) continue;
        d.t++;
        if (d.t <= DIA_HUEPFT) {
            d.pos = d.von + (d.nach - d.von) * (float(d.t) / float(DIA_HUEPFT));
            continue;
        }
        if (d.wer >= 0 && (!sp[size_t(d.wer)].aktiv || sp[size_t(d.wer)].z == SZ::Blase)) d.wer = -1;
        if (d.wer < 0) {
            if (d.t < DIA_LIEGT) continue;
            float nah = d.t > DIA_WARTET ? 1e9f : DIA_NAH;  // nach einer Weile kommt er von selbst
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase)
                    if (const float l = laenge(sp[size_t(i)].pos - d.pos); l < nah) nah = l, d.wer = i;
            d.fliegt = 0;
            continue;
        }
        const V2 hin = sp[size_t(d.wer)].pos - d.pos;
        const float l = laenge(hin), schritt = (4 + .5f * float(++d.fliegt)) * DT;
        if (l > .35f + schritt) {
            d.pos = d.pos + hin * (schritt / l);
            continue;
        }
        d.lebt = false, beute += DIA_WERT[size_t(d.art)], diaZahl[size_t(d.art)]++;
        melde(EA::DiaGeholt, sp[size_t(d.wer)].pos, float(d.wer), El::Kein, {float(int(d.art)), float(beute)});
    }
}
int Welt::diaKasse() const {  // auch was am Schluss noch liegt
    int n = beute;
    for (auto& d : dia)
        if (d.lebt) n += DIA_WERT[size_t(d.art)];
    return n;
}
}  // namespace sim
