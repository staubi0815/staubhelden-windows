// Minispiele aus dem Menü: Was zählt? Bei manchen die schnellste Zeit, bei manchen läuft eine feste Zeit, bei Fahrten zählt, was man unterwegs einsammelt.
// Im Abenteuer ist das alles aus, dort geht es nur ums Schaffen.
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
#include "sterne.h"
namespace {
constexpr int KRISTALL_LEBT = 9 * TAKT, GROSS_LEBT = 6 * TAKT;
constexpr WertRegel ZEIT{WA::Zeit, {}, WK::Keine};
constexpr WertRegel strecke(WK k = WK::Keine) { return {WA::Strecke, {}, k}; }
constexpr WertRegel frist(int a, int b, int c, int d, WK k = WK::Keine) { return {WA::Frist, {a, b, c, d}, k}; }
}  // namespace
WertRegel wertRegel(SA a) {
    switch (a) {
        case SA::Tennis: return frist(90, 120, 120, 150, WK::Feld);
        case SA::Billard: return frist(90, 120, 120, 150, WK::Feld);
        case SA::Fussball: return frist(120, 120, 180, 180);
        case SA::Wuermchen: return frist(90, 120, 120, 150);
        case SA::Scheibe: return frist(90, 120, 120, 150, WK::Feld);
        case SA::Kristalle: return frist(90, 120, 150, 150);
        case SA::Geschwader: return frist(90, 120, 120, 150);
        case SA::Loecher: return frist(75, 90, 90, 120);
        case SA::Suppe: return frist(120, 150, 150, 180);
        case SA::Teller: return frist(90, 120, 120, 150);
        case SA::Huetchen: return frist(120, 120, 150, 150);
        case SA::Garten: return frist(90, 120, 120, 150);
        case SA::Strandgut: return frist(90, 120, 120, 150, WK::Feld);
        case SA::Tauchen: return frist(90, 120, 120, 150, WK::Feld);
        case SA::Feuer: return frist(90, 120, 120, 150);
        case SA::Busch: case SA::Floss: case SA::Flucht: return strecke(WK::Weg);
        case SA::Drachenflug: return strecke(WK::Feld);
        case SA::Talfahrt: case SA::Schlitten: case SA::Glocken: case SA::Kugel: case SA::Orgel: case SA::Hof: case SA::Armbrust: case SA::Lanze:
        case SA::Schiff: case SA::Sandburg: case SA::Loren: case SA::Feuerwerk: case SA::Teppich: return strecke();
        default: return ZEIT;
    }
}
int wertPunkte(SA a, const Ereignis& e) {
    const float x = e.nach.x;
    switch (e.art) {
        case EA::BaumTreffer: return 3;
        case EA::Eingelocht: return 2 + int(x > 1) + int(x > 3);  // mehrere kurz hintereinander zählen mehr
        case EA::FussTor: return e.wert > 0;
        case EA::WuLampe: return 1;
        case EA::DsTon: return 5;
        case EA::KrTon: return x == 1;
        case EA::KrRichtig: return 3;
        case EA::GwTrifft: return 1;
        case EA::GwPlatzt: return 3;
        case EA::GwGold: return 5;
        case EA::LoTreffer: return x == 2 ? 3 : 1;
        case EA::SuPlatsch: return 1;
        case EA::SuGekocht: return 3;
        case EA::TeStapelt: return e.nach.z > 0 ? 1 : 3;
        case EA::TeFertig: return 5;
        case EA::GaNote: return 1;
        case EA::GaWirr: return 2;
        case EA::SgDrin: return x >= SG_SCHWER ? 3 : 1;
        case EA::TaDrin: return x == TA_GROSS ? 4 : 2;
        case EA::LfTrifft: return 1;
        case EA::LfDaheim: return 3;
        case EA::SternDa: return a == SA::Talfahrt || a == SA::Schlitten;
        case EA::KarrenPlatsch: return 1;
        case EA::KuchenFang: return a == SA::Talfahrt ? 2 : 0;
        case EA::SchlTorJa: return 1 + int(e.wert > 0);
        case EA::GsTon: return x > 1 ? 2 : 1;
        case EA::SkNote: return 2;
        case EA::SkPlatt: case EA::SkKegel: return 1;
        case EA::OgTon: return x < 0 || x > 2 ? 0 : 1 + int(x > 0);
        case EA::HofHeim: return int(e.wert);
        case EA::HofGeschafft: return int(x);  // was nach der Runde noch auf dem Tisch steht
        case EA::AbTrifft: case EA::AbHeim: return 1;
        case EA::AbSchloss: return 3;
        case EA::LzRing: return 1;
        case EA::LzTrifft: return x > 1 ? 4 : 2;
        case EA::LzKracht: return x > 0 ? 3 : 0;
        case EA::FlGlocke: return 2;
        case EA::FlKrabbeWeg: return 1;
        case EA::SfTrifft: return 1;
        case EA::SfSchatz: return 3;
        case EA::SfTurmWeg: case EA::SfFestungWeg: return 5;
        case EA::WlHaelt: return 1;
        case EA::WlDaheim: return 2;
        case EA::FuMaus: return 2;
        case EA::FuBricht: return 1;
        case EA::LrStein: return 1;
        case EA::LrMausWeg: return 2;
        case EA::HuRichtig: return 2;
        case EA::HuVoll: return 3;
        case EA::TpKristall: return 1;
        case EA::TpRing: return 3;
        case EA::TpGeierWeg: return 2;
        case EA::FwFaengt: return 1;
        case EA::FwGold: return 3;
        case EA::DfFluse: return e.wert >= 0;
        case EA::DfDrueber: return 1;
        default: return 0;
    }
}
// Wer eine Strecke noch einmal anfangen muss, bekommt für dieselben Kristalle nicht doppelt
static bool nochmal(EA a) {
    return a == EA::Neustart || a == EA::GsNochmal || a == EA::LzFast || a == EA::SfNochmal || a == EA::LrNochmal || a == EA::LrSchleife || a == EA::WlNochmal ||
           a == EA::FuNochmal || a == EA::TpNochmal || a == EA::FlNochmal || a == EA::FwDunkel;
}
bool Welt::frist() const { return wertung.an && wertung.regel.art == WA::Frist; }
bool Welt::letzteRunde(int n) {
    if (spiel.runde < n) return false;
    if (!frist()) return true;
    spiel.runde = n - 1;  // solange die Zeit läuft, kommt die letzte Runde immer wieder
    return false;
}
void Welt::wertungStarten(SA a) {
    wertung = Wertung{};
    wertung.an = true, wertung.art = a, wertung.regel = wertRegel(a);
    wertung.rest = wertung.regel.dauer[size_t(stufe)] * TAKT;
    wertung.kommt = 5 * TAKT;
}
int Welt::sterne() const { return sterneFuer(wertung.art, int(stufe), spielerzahl(), wertung.regel.art == WA::Zeit ? spielTakte : wertung.punkte); }
int sternGrenze(SA a, int st, int spieler, int stern) {
    return stern < 2 ? 0 : STERNE[size_t(a)][size_t(std::clamp(st, 0, 3))][size_t(std::clamp(spieler, 1, 4) - 1)][size_t(stern - 2)];
}
int sterneFuer(SA a, int st, int spieler, int wert) {
    const bool zeit = wertRegel(a).art == WA::Zeit;
    int n = 1;
    for (int k = 2; k <= 3; k++) {
        const int g = sternGrenze(a, st, spieler, k);
        if (g > 0 && (zeit ? wert <= g : wert >= g)) n = k;
    }
    return n;
}
void Welt::kristallLegen(V2 p, bool gross, int lebt) {
    Staubkristall k;
    k.pos = p, k.gross = gross, k.lebt = lebt;
    wertung.k.push_back(k);
}
// Entlang der Strecke, immer ein Stück neben dem bequemen Weg
void Welt::kristallWeg(float ab) {
    auto& s = wertung;
    s.k.clear();
    const auto& f = plan.kampf[size_t(kampf)].f;
    const float m = f.mitte().z;
    int nr = 0;
    auto lege = [&](V2 p) { if (p.x > ab) kristallLegen(p, ++nr % 7 == 0, 0); };
    if (s.art == SA::Busch)
        for (float x = f.a.x + BUSCH_AB + 3; x < f.b.x - 5; x += 3.4f) {
            const V2 p{x, m + zufall.f(-1, 1) * std::min(3.f, f.halb().z - 1.2f)};
            if (std::none_of(busch.zweige.begin(), busch.zweige.end(), [&](auto& q) { return laenge(q.pos - p) < 1.5f; })) lege(p);
        }
    else if (s.art == SA::Floss)
        for (float x = FL_AB + 8; x < FL_LANG - 14; x += 5.5f) {
            const V2 o{x, zufall.f(-4.6f, 4.6f)};
            if (std::none_of(floss.dinge.begin(), floss.dinge.end(), [&](auto& q) { return laenge(q.o - o) < 2.6f; })) lege(flOrt(o));
        }
    else if (s.art == SA::Flucht)
        for (float x = FU_AB + 4; x < FU_LANG - 8; x += 3.2f) {
            const V2 o{x, zufall.f(-5.4f, 5.4f)};
            if (std::none_of(flucht.dinge.begin(), flucht.dinge.end(), [&](auto& q) { return std::fabs(q.o.x - x) < q.halb + 1.4f; })) lege(fuOrt(o));
        }
}
void Welt::kristallFeld() {
    auto& s = wertung;
    if (--s.kommt > 0 || int(s.k.size()) > spielerzahl()) return;
    s.kommt = int(zufall.f(2.2f, 3.8f) * TAKT * (4.f / float(3 + spielerzahl())));
    for (int n = 0; n < 30; n++) {
        const V2 h = feldHalb(), p = feldMitte() + V2{zufall.f(-1, 1) * (h.x - 1.3f), zufall.f(-1, 1) * (h.z - 1.3f)};
        V2 q = p;
        imFeld(q, .7f), dfRand(q, .7f), dsRand(q, 1.2f);
        bool frei = laenge(q - p) < .02f && begehbar(p, .6f);
        for (auto& r : sp) frei &= !r.aktiv || laenge(r.pos - p) > 2.6f - n * .05f;
        if (!frei) continue;
        const bool gross = ++s.nr % 6 == 0;
        kristallLegen(p, gross, gross ? GROSS_LEBT : KRISTALL_LEBT);
        break;
    }
}
void Welt::wertungTakt() {
    auto& s = wertung;
    if (!s.an || s.aus) return;
    const bool laeuft = spiel.art == s.art && kampf >= 0;
    auto zaehle = [&](int n, V2 p, float kristall, float wer) {
        s.punkte += n;
        melde(EA::WertPunkt, p, float(n), El::Kein, {kristall, wer});
    };
    for (size_t i = 0, viele = ereignisse.size(); i < viele; i++) {
        const Ereignis e = ereignisse[i];
        if (s.regel.art == WA::Zeit) break;
        if (s.regel.art == WA::Strecke && nochmal(e.art)) {
            s.punkte = s.sicher, s.gelegt = false;
            continue;
        }
        if (const int n = wertPunkte(s.art, e); n > 0) zaehle(n, e.pos, 0, -1);
    }
    if (laeuft) {
        if (!s.los && wellenPause <= 0) s.los = true, melde(EA::WertLos, feldMitte());
        if (spiel.runde > s.runde) s.runde = spiel.runde, s.sicher = s.punkte;
        if (s.regel.kristall == WK::Weg && !s.gelegt) {
            s.gelegt = true;
            kristallWeg(s.art == SA::Busch ? busch.pos.x + 2 : s.art == SA::Floss ? flOrt(floss.o).x + 4 : fuOrt({flucht.lava + 11, 0}).x);
        }
        if (s.regel.kristall == WK::Feld && wellenPause <= 0) kristallFeld();
    }
    if (!laeuft) s.k.clear();
    for (auto& k : s.k) {
        k.t++;
        if (s.art == SA::Scheibe) {  // liegt auf der Scheibe und dreht sich mit
            const V2 m = feldMitte();
            const float weit = laenge(k.pos - m);
            k.pos = m + norm(k.pos + dsTraegt(k.pos) * DT - m) * weit;
        }
        if (k.lebt && k.t > k.lebt) k.weg = true;
        auto nimm = [&](int wer) { k.weg = true, gutschrift(wer, 1), zaehle(k.gross ? 5 : 1, k.pos, 1, float(wer)); };
        if (s.art == SA::Busch) {
            if (laenge(busch.pos - k.pos) < 1.7f) nimm(0);
        } else if (s.art == SA::Floss) {
            if (const V2 d = k.pos - flOrt(floss.o); std::fabs(d.x) < 3 && std::fabs(d.z) < 2.6f) nimm(0);
        } else
            for (int i = 0; i < MAX_SPIELER && !k.weg; i++)
                if (sp[i].aktiv && sp[i].z != SZ::Blase && k.t > 12 && laenge(sp[i].pos - k.pos) < 1.15f) nimm(i);
    }
    std::erase_if(s.k, [](auto& k) { return k.weg; });
    if (gewonnen) s.aus = true, s.k.clear();
}
// true: Die Zeit ist um
bool Welt::wertungUhr() {
    auto& s = wertung;
    if (!frist()) return false;
    s.rest--;
    if (s.rest == 10 * TAKT) melde(EA::WertKnapp, feldMitte());
    if (s.rest > 0) return false;
    melde(EA::WertEnde, feldMitte(), float(s.punkte));
    return true;
}
}  // namespace sim
