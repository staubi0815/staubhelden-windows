// 4-2 „Vier Lichter": Vier Kristalle leuchten nacheinander auf, jeder mit eigener Farbe, eigenem Zeichen und eigenem Ton.
// Dann hauen die Helden sie in derselben Reihenfolge an (A). Vier Runden mit derselben Folge, jedes Mal kommt hinten etwas
// dazu: So wächst mit, was man sich schon gemerkt hat. Ein Fehler tut nicht weh: Es wird noch einmal vorgespielt, und danach
// glimmt der nächste richtige schon vor. Die vier Töne sind d e f g, zum Dank spielen sie den Anfang der „Ode an die Freude"
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int SCHRITT[STUFEN] = {52, 42, 34, 28}, ZEIT[STUFEN] = {15 * TAKT, 11 * TAKT, 8 * TAKT, 6 * TAKT}, LANG[KR_RUNDEN][STUFEN] = {{2, 3, 4, 5}, {3, 4, 5, 7}, {4, 5, 7, 9}, {5, 6, 8, 10}};
constexpr int HILFT[STUFEN] = {1, 2, 3, 99}, PATZER = 3, ZUGLEICH = 75, RUHT = 14, EBEN = 34;  // ZUGLEICH: so lange wartet der erste auf den zweiten, nach zwei Versuchen länger: dann schafft es auch einer allein
constexpr float KR_NAH = 2.5f;
static const int LIED[8] = {1, 1, 2, 3, 3, 2, 1, 0};
V2 krOrtAuf(const Flaeche& f, int k) { return f.mitte() + V2{(k == 0 || k == 3 ? 8.4f : 3.4f) * (k < 2 ? -1.f : 1.f), k == 0 || k == 3 ? 2.6f : -3.6f}; }
V2 Welt::krOrt(int k) const { return kampf < 0 ? V2{} : krOrtAuf(plan.kampf[size_t(kampf)].f, k); }
bool Welt::krLaeuft() const { return spiel.art == SA::Kristalle && kampf >= 0 && !gewonnen; }
int Welt::krZeit() const { return ZEIT[int(stufe)] * (spielerzahl() == 1 ? 3 : 2) / 2; }
bool Welt::krHilft() const { return kristalle.fehler >= HILFT[int(stufe)] || (helfer && !hart()); }
void Welt::krFolge() {
    auto& q = kristalle;
    const int st = int(stufe), r = std::clamp(spiel.runde, 1, KR_RUNDEN) - 1;
    // Reicht die Zeit im Minispiel noch, wächst die letzte Runde weiter. Ganz am Ende beginnt eine neue Folge
    if (size_t(LANG[r][st] + q.mehr) > KR_LAENGSTE) q.folge.clear(), q.mehr = 0;
    const size_t lang = size_t(LANG[r][st] + q.mehr);
    while (q.folge.size() < lang) {
        const size_t k = q.folge.size();
        // Zu mehreren kommen später zwei zugleich, erst nah beieinander, dann weit
        if (spielerzahl() > 1 && (int(k) == LANG[2][st] - 1 || int(k) == LANG[3][st] - 1)) {
            q.folge.push_back(int(k) == LANG[2][st] - 1 ? 2 | 4 : 1 | 8);
            continue;
        }
        uint8_t a;
        do a = uint8_t(1 << zufall.n() % 4);
        while (k && a == q.folge[k - 1]);
        q.folge.push_back(a);
    }
    q.fehler = 0;
}
void Welt::krZeigen(int ruhe_) {
    auto& q = kristalle;
    q.z = KL::Zeigt, q.t = -ruhe_, q.schritt = 0, q.hat = 0;
}
void Welt::krStarten() {
    kristalle = Kristalle{};
    kristalle.da = true, kristalle.saat = zufall.n();
    spiel.runde = std::min(haltepunkt, KR_RUNDEN - 1) + 1;
    krFolge(), krZeigen(haltepunkt ? 80 : 150);  // erst, wenn die Überschrift weg ist
}
// Steht er an einem Kristall, gilt A ihm, auch mitten in der Rolle gedrückt. Weiter weg schlägt er ganz gewöhnlich in die Luft
bool Welt::krHeld(int i, bool neuA) {
    auto& p = sp[i];
    int& m = kristalle.merkt[size_t(i)];
    m = neuA ? 24 : std::max(0, m - 1);
    bool nah = false;
    for (int n = 0; n < 4; n++) nah |= laenge(p.pos - krOrt(n)) < KR_NAH;
    if (!nah) return false;
    p.merken = p.bMerken = p.xMerken = 0;
    if (m && p.z == SZ::Frei) m = 0, krSchlag(i);
    return true;
}
void Welt::krSchlag(int i) {
    auto& q = kristalle;
    int k = -1;
    float nah = KR_NAH;
    for (int n = 0; n < 4; n++)
        if (const float d = laenge(sp[i].pos - krOrt(n)); d < nah) nah = d, k = n;
    if (k < 0) return;
    sp[i].blick = norm(krOrt(k) - sp[i].pos);
    if (q.z != KL::Spielt || q.ruht[size_t(k)] > 0) return melde(EA::KrKlonk, krOrt(k), float(k), El::Kein, {float(i), q.z == KL::Zeigt || q.z == KL::Falsch ? 1.f : 0.f});  // 1: noch zuschauen
    const int soll = q.folge[size_t(q.schritt)];
    q.ruht[size_t(k)] = RUHT, q.wer = i;
    if (!(soll >> k & 1)) {
        if (q.eben[size_t(k)] > 0) return melde(EA::KrKlonk, krOrt(k), float(k));  // doppelt gedrückt oder zwei Freunde kurz nacheinander: kein Fehler
        q.z = KL::Falsch, q.t = 0, q.fehler++, q.patzer++;
        melde(EA::KrFalsch, krOrt(k), float(k), El::Kein, {float(i), 0});
        return;
    }
    q.leuchtet[size_t(k)] = 26, q.eben[size_t(k)] = EBEN, q.t = 0;
    if (q.hat >> k & 1) return;
    q.hat |= uint8_t(1 << k);
    gutschrift(i, 3);
    melde(EA::KrTon, krOrt(k), float(k), El::Kein, {1, float(q.schritt)});
    if (q.hat != soll) return;
    q.hat = 0;
    if (++q.schritt < int(q.folge.size())) return;
    q.z = KL::Richtig;
    melde(EA::KrRichtig, feldMitte(), float(spiel.runde));
}
bool Welt::krSpiel() {
    auto& q = kristalle;
    for (int& k : q.leuchtet) k = std::max(0, k - 1);
    for (int& k : q.ruht) k = std::max(0, k - 1);
    for (int& k : q.eben) k = std::max(0, k - 1);
    if (q.z == KL::Spielt)
        for (int k = 0; k < 4; k++)
            if (q.hat >> k & 1) q.leuchtet[size_t(k)] = std::max(q.leuchtet[size_t(k)], 14);  // wartet auf den zweiten
    q.t++;
    const int st = int(stufe);
    bool davorLang = false;  // die letzte Runde war schon dran
    switch (q.z) {
        case KL::Zeigt: {
            const int s = SCHRITT[st] * (22 - std::clamp(int(q.folge.size()) - 3, 0, 6)) / 22 + 5 * std::min(3, q.fehler);  // was man schon kennt, geht flotter
            if (q.t < 0 || q.t % s) return true;
            if (q.schritt == int(q.folge.size())) {
                q.z = KL::Spielt, q.t = 0, q.schritt = 0;
                melde(EA::KrDran, feldMitte());
                return true;
            }
            const int m = q.folge[size_t(q.schritt++)];
            for (int k = 0; k < 4; k++)
                if (m >> k & 1) q.leuchtet[size_t(k)] = s * 3 / 4, melde(EA::KrTon, krOrt(k), float(k), El::Kein, {0, float(q.schritt)});
            return true;
        }
        case KL::Spielt: {
            int wach = 0;  // spielt nur einer mit, reicht die Zeit gleich, um beide nacheinander anzuhauen
            for (int i = 0; i < MAX_SPIELER; i++) wach += spieltMit(i);
            if (q.hat && q.t > ZUGLEICH + 60 * (wach < 2 ? 5 : std::clamp(q.spaet - 1, 0, 5))) q.hat = 0, q.t = 0, q.spaet++, melde(EA::KrKlonk, feldMitte(), 0, El::Kein, {-1, 2});  // der zweite kam zu spät, noch einmal beide
            if (krZeit() && q.t > krZeit()) {  // zu lange überlegt: Er spielt es noch einmal vor, das zählt nicht als Fehler
                krZeigen(30);
                melde(EA::KrNochmal, feldMitte());
            }
            return true;
        }
        case KL::Falsch:
            if (q.t < 60) return true;
            if (hart() && q.patzer >= PATZER) {
                neuerVersuch();
                return true;
            }
            krZeigen(20);
            return true;
        case KL::Richtig:
            if (q.t < 80) return true;
            davorLang = spiel.runde >= KR_RUNDEN;
            if (!letzteRunde(KR_RUNDEN)) {
                q.mehr += davorLang;
                haltepunkt = spiel.runde++;
                krFolge(), krZeigen(30);
                melde(EA::SpielRunde, feldMitte(), float(spiel.runde));
                return true;
            }
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) gutschrift(i, 10);
            q.z = KL::Lied, q.t = 0;
            return true;
        case KL::Lied:  // alle acht Töne zum Dank
            if (q.t % 20 == 1 && q.t / 20 < 8) {
                const int k = LIED[q.t / 20];
                q.leuchtet[size_t(k)] = 18, melde(EA::KrTon, krOrt(k), float(k), El::Kein, {2, float(q.t / 20)});
            }
            return q.t < 8 * 20 + 70;
    }
    return true;
}
// Computerfreunde merken sich alles, lassen aber Menschen den Vortritt: Erst wenn sechs Sekunden nichts geschieht, hilft einer
bool Welt::krComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& q = kristalle;
    if (spiel.art != SA::Kristalle || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (q.z != KL::Spielt) return true;
    bool mensch = false;
    for (auto& s : sp) mensch |= s.aktiv && !s.computer;
    const int ganz = q.folge[size_t(q.schritt)], soll = ganz & ~q.hat;
    const bool zwei = ganz & (ganz - 1);
    // Zwei zugleich: Der Freund stellt sich schon an den, der vom Menschen weiter weg ist, und haut mit ihm
    const bool wartet = mensch && q.t < (krZeit() ? std::min(6 * TAKT, krZeit() / 2) : 6 * TAKT) && !(q.hat && soll);
    if (wartet && !zwei) return true;
    // Wer geht wohin? Die Verteilung mit dem kürzesten Weg für beide zusammen, sonst tauschen zwei Freunde ewig die Plätze
    int ziel[2] = {-1, -1}, wer[2] = {-1, -1}, wie = 0, nah = -1;
    if (wartet) {
        float weit = 1e9f;
        for (int k = 0; k < 4; k++)
            for (auto& s : sp)
                if (ganz >> k & 1 && s.aktiv && !s.computer && laenge(s.pos - krOrt(k)) < weit) weit = laenge(s.pos - krOrt(k)), nah = k;
    }
    for (int k = 0; k < 4; k++)
        if (soll >> k & 1 && k != nah) ziel[wie++] = k;
    float kurz = 1e9f;
    auto weg = [&](int n, int k) { return laenge(sp[n].pos - krOrt(k)); };
    auto kann = [&](int n) { return sp[n].aktiv && sp[n].computer; };
    for (int a = 0; a < MAX_SPIELER && wie; a++)
        for (int b = -1; b < MAX_SPIELER && kann(a); b++) {
            if (wie == 2 && b >= 0 ? b == a || !kann(b) : b >= 0) continue;
            const float w = weg(a, ziel[0]) + (b >= 0 ? weg(b, ziel[1]) : wie == 2 ? 99.f : 0.f);
            if (w < kurz) kurz = w, wer[0] = a, wer[1] = b;
        }
    int hin = wer[0] == i ? ziel[0] : wer[1] == i ? ziel[1] : -1;
    if (hin < 0) return true;
    const uint32_t h = (uint32_t(q.schritt + 9 * spiel.runde + 31 * q.patzer) * 2654435761u ^ q.saat) * 2246822519u;
    if (float(h >> 8 & 1023) / 1023 > .93f + .07f * koennen && !zwei) hin = (hin + 1) % 4;  // selten verhört, aber nie bei zweien: sonst tauschen sie ewig
    const V2 d = krOrt(hin) - p.pos;
    if (laenge(d) > 1.7f) {
        e.weg = norm(d);
        const V2 quer{-e.weg.z, e.weg.x};
        auto umgehen = [&](V2 ort, float breit) {  // Freund oder Sockel im Weg: im Bogen herum
            const V2 a = ort - p.pos;
            const float vorn = punkt(a, e.weg), seite = punkt(a, quer);
            if (vorn > 0 && vorn < 2.2f && std::fabs(seite) < breit) e.weg = norm(e.weg + quer * (seite > 0 ? -1.1f : 1.1f));
        };
        for (int n = 0; n < MAX_SPIELER; n++)
            if (n != i && sp[n].aktiv) umgehen(sp[n].pos, 1.1f);
        for (int k = 0; k < 4; k++)
            if (k != hin) umgehen(krOrt(k), 1.4f);
    } else if (!wartet)
        e.angriff = takt % 16 < 4;
    return true;
}
}  // namespace sim
