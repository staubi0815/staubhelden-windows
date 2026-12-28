// W-6 „Die Zugabe": Der Schluckauf ist weg, jetzt spielen alle zusammen das Lied der Spieluhr. Jeder steht auf seiner Platte und hat
// seine eigene Stimme. Schließt sich der Ring um ihn, drückt er A. Drei Teile: jeder allein, immer zwei, alle zusammen. Verlieren kann
// man hier nicht: Wer daneben liegt, dessen Stimme schweigt kurz. Lied: eigene Melodie, dieselbe wie im Refrain von „Nimbus"
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int RUHE = 100, FERTIG = 260, TEILE = 3;
struct Ton {
    int schlag, ton;  // Halbtöne über dem c
};
constexpr Ton LIED[] = {{0, 0}, {1, 4}, {2, 7}, {4, 12}, {7, 7}, {8, 9}, {9, 5}, {10, 9}, {12, 7}, {14, 4}, {16, 0}, {17, 4}, {18, 7}, {20, 12}, {22, 16}, {24, 14}, {25, 12}, {26, 9}, {28, 12}, {30, 7}};
constexpr int KLANG[2][4] = {{0, 4, 7, 12}, {5, 9, 12, 17}};  // C und F
int klangIm(int schlag) { return schlag / 4 % 8 == 2 || schlag / 4 % 8 == 6; }
}  // namespace
bool Welt::chorLaeuft() const { return spiel.art == SA::Zugabe && kampf >= 0 && !gewonnen; }
V2 Welt::chorOrt(int platz) const {  // ein flacher Bogen, die Äußeren etwas weiter vorn
    const float n = float(std::max(1, spielerzahl())), k = float(platz) - (n - 1) * .5f;
    return feldMitte() + V2{k * CH_WEIT, 1.2f + .35f * k * k};
}
int Welt::chorPlatz(int i) const {
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[size_t(k)].aktiv;
    return nr;
}
void Welt::chorTeil() {  // Noten für diesen Teil. Jeder hat zwischen zwei Tönen mindestens einen ganzen Schlag Zeit
    auto& c = chor;
    const int n = std::max(1, spielerzahl()), teil = spiel.runde;
    c.note.clear(), c.t = -int(4 * c.schlag) - 1;
    auto dazu = [&](int schlag, int ton, int wer) {
        for (auto& q : c.note)
            if (q.wer == wer && std::abs(q.wann - schlag * c.schlag) < c.schlag * .9f) return;
        ChorNote k;
        k.wann = int(std::lround(schlag * c.schlag)), k.ton = int8_t(ton), k.wer = int8_t(wer);
        c.note.push_back(k), c.soll++;
    };
    int nr = 0;
    for (auto& m : LIED) {
        const int zwei = m.schlag / 8;  // zwei Takte lang ist dieselbe Stimme dran
        const int* klang = KLANG[klangIm(m.schlag)];
        if (teil == 1)
            dazu(m.schlag, m.ton, zwei % n);
        else if (teil == 2) {
            const int a = n < 4 ? zwei % n : std::array{0, 2, 0, 1}[size_t(zwei)], b = n < 4 ? (zwei + 1) % n : std::array{1, 3, 2, 3}[size_t(zwei)];
            dazu(m.schlag, m.ton, a);
            if (n > 1 && m.schlag % 2 == 0) dazu(m.schlag, klang[(m.ton % 12 == klang[1] % 12) ? 0 : 1], b);
        } else if (m.schlag % 4 == 0)  // auf die Eins alle zusammen
            for (int k = 0; k < n; k++) dazu(m.schlag, k == nr % n ? m.ton : klang[(k + 1) % 4], k);
        else
            dazu(m.schlag, m.ton, ++nr % n);
    }
    std::stable_sort(c.note.begin(), c.note.end(), [](auto& a, auto& b) { return a.wann < b.wann; });
}
void Welt::chorStarten() {
    chor = Chor{};
    auto& c = chor;
    c.da = true, c.pause = 70;
    c.fenster = stufe == Stufe::Leicht ? 20 : stufe == Stufe::Mittel ? 16 : 14;
}
// A: Ist der Ring gerade zu, klingt die eigene Stimme
void Welt::chorSchlag(int i) {
    auto& c = chor;
    const int wer = chorPlatz(i);
    c.schlug[size_t(i)] = 14;
    ChorNote* n = nullptr;
    for (auto& k : c.note)
        if (k.wer == wer && !k.z && std::abs(c.t - k.wann) <= c.fenster && (!n || std::abs(c.t - k.wann) < std::abs(c.t - n->wann))) n = &k;
    if (!n) {  // 1 zu früh, 2 zu spät, 0 jemand anders ist dran
        int woran = 0;
        for (auto& k : c.note)
            if (k.wer == wer) {
                if (!k.z && k.wann > c.t && k.wann - c.t <= c.vor) woran = 1;
                if (k.z == 3 && c.t - k.wann < c.fenster + 25 && !woran) woran = 2;
            }
        return melde(EA::ChKlonk, sp[size_t(i)].pos, float(i), El::Kein, {float(woran), 0});
    }
    const bool genau = std::abs(c.t - n->wann) <= 6;
    n->z = genau ? 2 : 1, c.klingt[size_t(wer)] = 24, c.getroffen++, c.kette++;
    gutschrift(i, genau ? 3 : 2);
    melde(EA::ChTon, chorOrt(wer), float(n->ton), El::Kein, {float(wer), genau ? 1.f : 0.f});
}
bool Welt::chorSpiel() {
    auto& c = chor;
    for (int& k : c.schlug) k = std::max(0, k - 1);
    for (int& k : c.klingt) k = std::max(0, k - 1);
    if (c.fertig) return ++c.fertig < FERTIG;
    if (c.pause > 0) {
        if (--c.pause) return true;
        spiel.runde++, spiel.t = 0;
        chorTeil();
        melde(EA::SpielRunde, feldMitte(), float(spiel.runde));
    }
    c.t++;
    const int vorher = int(std::floor((c.t - 1) / c.schlag)), jetzt = int(std::floor(c.t / c.schlag));
    if (jetzt != vorher && jetzt < CH_LANG) melde(EA::ChTakt, feldMitte(), float(jetzt), El::Kein, {float(spiel.runde), 0});
    for (auto& k : c.note)
        if (!k.z && c.t > k.wann + c.fenster) k.z = 3, c.kette = 0, melde(EA::ChStill, chorOrt(k.wer), float(k.wer));
    if (c.t < CH_LANG * c.schlag + 40) return true;
    if (spiel.runde < TEILE) {
        c.pause = RUHE;
        melde(EA::ChTeil, feldMitte(), float(spiel.runde));
        return true;
    }
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) gutschrift(i, 10);
    c.fertig = 1;
    melde(EA::ChFertig, feldMitte(), c.soll ? float(c.getroffen) / float(c.soll) : 1.f);
    return true;
}
// Jeder läuft von selbst auf seine Platte und bleibt dort. Hüpfen darf er
void Welt::chorEingabe(int i, Eingabe& e) const {
    const V2 d = chorOrt(chorPlatz(i)) - sp[size_t(i)].pos;
    e.weg = laenge(d) > 1 ? norm(d) : laenge(d) > .12f ? d : V2{};
}
bool Welt::chorComputer(int i, float koennen, Eingabe& e) const {
    const auto& c = chor;
    if (!chorLaeuft() || wellenPause > 0) return false;
    e = Eingabe{};
    if (c.fertig || c.pause > 0) return true;
    const int wer = chorPlatz(i);
    for (size_t k = 0; k < c.note.size(); k++) {
        const auto& q = c.note[k];
        if (q.z || q.wer != wer) continue;
        const uint32_t h = (uint32_t(k) * 2654435761u ^ uint32_t(i + 1) * 40503u) * 2246822519u;
        const float a = float(h >> 8 & 1023) / 1023, b = float(h >> 18 & 1023) / 1023;
        if (a > .7f + .3f * koennen) continue;  // verträumt
        const int daneben = int((b - .5f) * 2 * (4 + 14 * (1 - koennen)));
        e.angriff = c.t >= q.wann + daneben && c.t < q.wann + daneben + 3 && !sp[size_t(i)].vorher.angriff;
        return true;
    }
    return true;
}
}  // namespace sim
