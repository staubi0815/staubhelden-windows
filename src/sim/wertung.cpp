// Minispiele aus dem Menü: Was zählt? Bei manchen die schnellste Zeit, bei manchen läuft eine feste Zeit, bei Fahrten zählt, was man unterwegs einsammelt.
// Im Abenteuer ist das alles aus, dort geht es nur ums Schaffen.
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
#include "sterne.h"
namespace {
constexpr int KRISTALL_LEBT = 9 * TAKT, GROSS_LEBT = 6 * TAKT;
constexpr WertRegel zeit(int a = 0, int b = 0, int c = 0, int d = 0) { return {WA::Zeit, {}, WK::Keine, {a, b, c, d}}; }  // so viele Runden mehr als im Abenteuer, je Stufe
constexpr WertRegel strecke(int a = 0, int b = 0, int c = 0, int d = 0, WK k = WK::Keine) { return {WA::Strecke, {}, k, {a, b, c, d}}; }
constexpr WertRegel frist(int a, int b, int c, int d, WK k = WK::Keine) { return {WA::Frist, {a, b, c, d}, k, {}}; }
}  // namespace
WertRegel wertRegel(SA a) {
    switch (a) {
        case SA::Tennis: case SA::Billard: case SA::Scheibe: case SA::Strandgut: case SA::Tauchen: return frist(90, 120, 150, 180, WK::Feld);
        case SA::Wuermchen: case SA::Geschwader: case SA::Teller: case SA::Garten: case SA::Feuer: case SA::Kristalle: case SA::Kegeln: case SA::Froschmaul: return frist(90, 120, 150, 180);
        case SA::Fussball: return frist(120, 150, 180, 210);
        case SA::Loecher: return frist(75, 90, 120, 150);
        case SA::Suppe: return frist(120, 150, 180, 210);
        case SA::Huetchen: return frist(120, 120, 150, 180);
        // Schneller heißt sonst kürzer: Darum kommen auf den höheren Stufen Abschnitte dazu
        case SA::Talfahrt: return strecke(2, 4, 6, 9);
        case SA::Schlitten: return strecke(2, 4, 6, 8);
        case SA::Busch: return strecke(1, 1, 2, 2, WK::Weg);
        case SA::Kugel: return strecke(0, 1, 2, 3);
        case SA::Floss: return strecke(0, 1, 2, 2, WK::Weg);
        case SA::Flucht: return strecke(0, 1, 2, 2, WK::Weg);
        case SA::Loren: return strecke(0, 1, 2, 2);
        case SA::Teppich: return strecke(0, 1, 2, 3);
        case SA::Schiff: case SA::Sandburg: return strecke(0, 0, 1, 1);
        case SA::Lanze: return strecke(1, 2, 3, 4);
        case SA::Glocken: case SA::Armbrust: case SA::Feuerwerk: return strecke(0, 1, 1, 2);
        case SA::Orgel: return strecke(0, 1, 2, 3);
        case SA::Zugabe: return strecke();
        case SA::Hof: return strecke();
        case SA::Drachenflug: return strecke(0, 0, 0, 0, WK::Feld);
        case SA::Planken: return zeit(2, 4, 5, 6);
        case SA::Eimer: case SA::Schlacht: return zeit(0, 1, 2, 3);
        case SA::Rollen: case SA::Licht: return zeit(0, 1, 2, 2);
        case SA::Spiegel: return zeit(1, 2, 3, 4);
        case SA::Katapult: return zeit(0, 0, 1, 2);
        case SA::Krake: return zeit(0, 1, 2, 2);
        case SA::Sphinx: return zeit(0, 1, 1, 2);
        case SA::Laterne: return zeit(0, 0, 1, 2);
        case SA::Sumo: case SA::Zaehne: return zeit(0, 1, 1, 2);
        case SA::Buddeln: return zeit(0, 1, 2, 3);
        case SA::Gluehkinder: return zeit(0, 1, 2, 3);
        case SA::Pst: case SA::Dorfnot: return zeit(0, 1, 1, 2);
        default: return zeit();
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
        case EA::KuchenFang: return a == SA::Talfahrt ? 2 : 0;  // der Rums davor hat mehr gekostet
        case EA::SchlTorJa: return 1 + int(e.wert > 0);
        case EA::GsTon: return x > 3 ? 0 : x > 1 ? 2 : 1;  // 4: Den Ton haben die Wichte gespielt
        case EA::SkNote: return 2;
        case EA::SkPlatt: case EA::SkKegel: return 1;
        case EA::OgTon: return x < 0 || x > 2 ? 0 : 1 + int(x > 0);
        case EA::EuleGlaubt: return 3;
        case EA::HofGeschafft: return int(x);  // was nach der Runde noch auf dem Tisch steht
        case EA::AbTrifft: case EA::AbHeim: return 1;
        case EA::AbSchloss: return 3;
        case EA::LzRing: return 1;
        case EA::LzTrifft: return x > 1 ? 4 : x > 0 ? 2 : 0;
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
        case EA::KeTrifft: return x > 0 ? 3 : 1;  // eine Dicke zählt mehr
        case EA::KeAlle: return 3;
        case EA::FmHapps: return x == 1 ? 3 : 1;
        case EA::FmPlumps: return 5;
        case EA::TpKristall: return 1;
        case EA::TpRing: return 3;
        case EA::TpGeierWeg: return 2;
        case EA::BuschNascht: return int(e.wert) >= HP_TORTE ? 4 : 2;
        case EA::FwFaengt: return 1;
        case EA::FwGold: return 3;
        case EA::DfFluse: return e.wert >= 0;
        case EA::DfDrueber: return 1;
        default: return 0;
    }
}
// Was danebengeht, kostet etwas, sonst hieße drei Sterne nur „durchgekommen". Bei Zeitspielen kommen Sekunden dazu, sonst gehen Kristalle verloren
int wertFehler(SA a, const Ereignis& e) {
    const float x = e.nach.x;
    switch (e.art) {
        case EA::Blase: return 3;  // jemand ist umgefallen
        case EA::Schmerz: return a == SA::Tennis || a == SA::Billard ? 1 : 0;
        case EA::WagenRammt: return 3;
        case EA::SteinTrifft: return a == SA::Katapult && x > 2 && e.wert < 1 ? 2 : 0;  // daneben
        case EA::KarrenRumst: return 6;
        case EA::RittUmgeworfen: return 3;
        case EA::KrakeHaelt: return 3;
        case EA::BuschErwischt: return 3;
        case EA::PsErwischt: return 2;
        case EA::BrueckePlatsch: return 3;
        case EA::BrueckeFlut: return 5;
        case EA::SchlRumst: return 2;
        case EA::SchlTorNein: return 1;
        case EA::SchlKugel: return 3;
        case EA::LichtAus: return 5;
        case EA::LichtFaellt: return 2;
        case EA::RollRumst: return 2;
        case EA::RollWeg: return 5;
        case EA::SbMann: return 3;
        case EA::SbAlle: return 5;
        case EA::GsKlonk: return 1;
        case EA::GsVerpasst: return 2;
        case EA::FussTor: return e.wert < 1;  // ein Gegentor
        case EA::WuKlau: return 1;
        case EA::DsBums: return 2;
        case EA::SkFaellt: return 2;
        case EA::SkRums: return e.wert >= 1 ? 3 : e.wert > 0 ? 0 : 1;
        case EA::SkAlle: return 4;
        case EA::KrFalsch: return 3;
        case EA::OgKlaut: return 2;
        case EA::AbRammt: return 3;
        case EA::AbFort: return 2;
        case EA::GwHatschi: return x > 0 ? 3 : 0;
        case EA::GwDurch: return 10;
        case EA::LoHuhn: return 3;
        case EA::MbFaellt: return 3;
        case EA::MbNochmal: return 5;
        case EA::SuFalsch: return 2;
        case EA::SuUeber: return 5;
        case EA::SuMausFort: return 1;
        case EA::TeScherben: return 2;
        case EA::LzPlumps: return 3;
        case EA::LzRumpelt: return 2;
        case EA::GaErwischt: return 4;
        case EA::PlPlatsch: return 3;
        case EA::FlRumst: return 4;
        case EA::SgKrabbeHat: case EA::SgSpuelt: return 1;
        case EA::TaSchlapp: return 4;
        case EA::LfDunkel: return 3;
        case EA::SfRumst: return 3;
        case EA::SfLeck: return 1;
        case EA::WlBricht: return 2;
        case EA::FuHeiss: return 2;
        case EA::FuTrifft: return e.wert >= 0;
        case EA::LrRumst: return 3;
        case EA::LrKlaut: return int(x);
        case EA::LrZerfaellt: return 2;
        case EA::EiWeg: return 2;
        case EA::FrSchmilzt: return 3;
        case EA::FrWarm: return 2;
        case EA::FwDaneben: return 1;
        case EA::FwHaus: return 3;
        case EA::ZgAutsch: return 3;
        case EA::DfFaellt: return 2;
        case EA::HuFalsch: return 1;
        case EA::TpRumst: case EA::TpKlaut: return 3;
        case EA::KeDrueckt: return 2;
        case EA::FmDaneben: return int(x);
        case EA::FmRutscht: return 1;
        case EA::NbBuh: return int(x);
        case EA::TeichPlumps: return a == SA::Sumo;
        case EA::ZpKlebt: case EA::ZpNass: return 1;
        case EA::ZpKneift: return 2;
        case EA::BuPlatt: return 2;
        case EA::GkMoos: return 2;
        case EA::DnFaellt: return 3;
        case EA::SxFast: return 5;  // geraten statt geschaut
        case EA::SxVerdreht: return 1;
        default: return 0;
    }
}
// Wer eine Strecke noch einmal anfangen muss, bekommt für dieselben Kristalle nicht doppelt
static bool nochmal(EA a) {
    return a == EA::Neustart || a == EA::GsNochmal || a == EA::LzFast || a == EA::SfNochmal || a == EA::LrNochmal || a == EA::WlNochmal ||
           a == EA::FuNochmal || a == EA::TpNochmal || a == EA::FlNochmal || a == EA::FwDunkel;
}
bool Welt::frist() const { return wertung.an && wertung.regel.art == WA::Frist; }
bool Welt::letzteRunde(int n) {
    if (spiel.runde < n) return false;
    if (!frist()) {
        if (!wertung.an || wertung.zugabe <= 0) return true;
        wertung.zugabe--, wertung.dran++, wertung.runde = n - 1;
    }
    spiel.runde = n - 1;  // solange die Zeit läuft oder noch Runden dazukommen, geht es mit der letzten weiter
    return false;
}
void Welt::wertungStarten(SA a) {
    wertung = Wertung{};
    wertung.an = true, wertung.art = a, wertung.regel = wertRegel(a);
    wertung.rest = wertung.regel.dauer[size_t(stufe)] * TAKT;
    wertung.kommt = 5 * TAKT;
    for (auto& k : plan.kampf)
        if (k.spiel == a) wertung.zugabe = k.mehr;
}
bool Welt::amZiel() const {
    switch (spiel.art) {
        case SA::Planken: return planken.fertig;
        case SA::Eimer: return eimer.fertig;
        case SA::Schlacht: return schlacht.fertig > 0;
        case SA::Rollen: return roll.fertig > 0;
        case SA::Licht: return licht.fertig > 0;
        case SA::Spiegel: return spiegel.fertig;
        case SA::Sphinx: return sphinx.fertig;
        case SA::Laterne: return nb.fertig;
        case SA::Sumo: return sumo.fertig;
        case SA::Zaehne: return zaehne.fertig;
        case SA::Buddeln: return buddel.fertig;
        case SA::Gluehkinder: return stube.fertig;
        case SA::Pst: return pst.fertig;
        case SA::Dorfnot: return dorfnot.fertig;
        case SA::Bruecke: return bruecke.fertig > 0;
        case SA::Mauer: return mauerball.fertig;
        case SA::Frost: return frost.fertig;
        case SA::Zugleich: return zg.fertig;
        default: return false;
    }
}
int Welt::sterne() const { return sterneFuer(wertung.art, int(stufe), spielerzahl(), wert()); }
int sollZeit(SA a, int st, int spieler) { return SOLL[size_t(a)][size_t(std::clamp(st, 0, 3))][size_t(std::clamp(spieler, 1, 4) - 1)]; }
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
            if (std::none_of(busch.happen.begin(), busch.happen.end(), [&](auto& q) { return laenge(q.pos - p) < 1.5f; })) lege(p);
        }
    else if (s.art == SA::Floss)
        for (float x = FL_AB + 8; x < 2 * f.halb().x - 14; x += 5.5f) {
            const V2 o{x, zufall.f(-4.6f, 4.6f)};
            if (std::none_of(floss.dinge.begin(), floss.dinge.end(), [&](auto& q) { return laenge(q.o - o) < 2.6f; })) lege(flOrt(o));
        }
    else if (s.art == SA::Flucht)
        for (float x = FU_AB + 4; x < 2 * f.halb().x - 8; x += 3.2f) {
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
        s.punkte += n, s.geholt += n;
        melde(EA::WertPunkt, p, float(n), El::Kein, {kristall, wer});
    };
    const bool zeit = s.regel.art == WA::Zeit;
    auto patzer = [&](int n, V2 p) {
        if (!zeit) n = std::min(n, s.punkte), s.punkte -= n;
        s.fehler++, s.strafe += n;
        melde(EA::WertFehler, p, float(n));
    };
    for (size_t i = 0, viele = ereignisse.size(); i < viele && s.los; i++) {
        const Ereignis e = ereignisse[i];
        if (nochmal(e.art)) {
            if (s.regel.art == WA::Strecke) s.geholt -= s.punkte - s.sicher, s.punkte = s.sicher, s.gelegt = false;
            patzer(5, feldMitte());
            s.sicher = s.punkte;
            continue;
        }
        if (const int n = wertFehler(s.art, e); n > 0) patzer(n, e.pos);
        if (zeit) continue;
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
    if (!gewonnen) return;
    s.aus = true, s.k.clear();
    if (s.regel.art != WA::Strecke) return;
    // Am Ziel: Wer gut durchkam, ist früher da, und was heil angekommen ist, zählt auch
    const int soll = sollZeit(s.art, int(stufe), spielerzahl());
    s.bonus = std::clamp((soll - spielTakte / TAKT) / 2, 0, 20);
    if (s.art == SA::Talfahrt) s.dazu = 4 * karren.kuchen;
    s.punkte += s.bonus + s.dazu;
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
