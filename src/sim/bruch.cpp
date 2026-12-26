// Zum Kaputthauen: Krüge, Kisten, Fässer und Sträucher. Meist ist nichts darin, manchmal ein Stern, selten ein Herz
#include <algorithm>
#include "sim.h"
namespace sim {
const char* const BRUCH_NAMEN[4] = {"krug", "kiste", "fass", "strauch"};
constexpr float BRUCH_NAH = 15, BRUCH_WEG = 19;
constexpr int BRUCH_PLATZ = 24;  // so viele Plätze in der Gegnerliste bleiben für die Wellen frei
// Treffbar sind nur die in der Nähe, sonst wäre die Gegnerliste voll
void Welt::bruchTakt() {
    if (takt % 6) return;
    int voll = int(std::count_if(ge.begin(), ge.end(), [](auto& g) { return g.lebt; }));
    for (size_t k = 0; k < dinge.size(); k++) {
        auto& d = dinge[k];
        if (d.art != DA::Bruch || d.fertig || d.nr == int(BR::Sandball)) continue;  // Sandbälle gehen nur geworfen kaputt, sonst zerhaut sie jeder aus Versehen
        float nah = 1e9f;
        bool riese = false;
        for (auto& p : sp)
            if (p.aktiv) {
                const float l = laenge(p.pos - d.pos);
                nah = std::min(nah, l);
                riese |= p.kraft == Kr::Riese && l < 2;
            }
        if (riese) {  // ein Riese tritt einfach darauf
            bruchTreffer(int(k), -1);
            continue;
        }
        if (d.wer < 0 && nah < BRUCH_NAH && voll < MAX_GEGNER - BRUCH_PLATZ) {
            if (d.wer = erzeuge(Art::Haufen, d.pos); d.wer < 0) continue;
            ge[d.wer].pos = d.pos, ge[d.wer].dick = d.nr == int(BR::Krug) ? -.35f : -.2f;
            voll++;
        } else if (d.wer >= 0 && nah > BRUCH_WEG)
            ge[d.wer].lebt = false, d.wer = -1, voll--;
    }
}
void Welt::bruchTreffer(int k, int von) {
    auto& d = dinge[k];
    d.fertig = true, d.t = 0;
    if (d.wer >= 0) ge[d.wer].lebt = false;
    d.wer = -1;
    if (von >= 0) sp[von].energie = std::min(100, sp[von].energie + 2);
    if (d.fund == Fund::Wuerfeln) {
        static const float JE_STUFE[STUFEN] = {1.4f, 1, .8f, .5f};
        bool not_ = false;  // wer nur noch wenig Herzen hat, findet eher eines
        for (auto& p : sp) not_ |= p.aktiv && p.z != SZ::Blase && p.leben * 3 <= p.maxLeben;
        const float herz = (not_ ? w.k.bruch_not : w.k.bruch_herz) * JE_STUFE[int(stufe)], z = zufall.f(0, 1);
        d.fund = z < herz ? Fund::Herz : z < herz + w.k.bruch_stern ? Fund::Stern
                 : taschen && z > 1 - w.k.bruch_item  ? Fund::Item
                                                      : Fund::Nichts;
    }
    int item = 0;
    if (d.fund == Fund::Item) {  // passend für den, der zuschlug, sonst für irgendeinen
        for (int n = 0, i = std::max(0, von); n < MAX_SPIELER; n++, i = (i + 1) % MAX_SPIELER)
            if (item = hatTasche(i) ? itemLos(i) : -1; item >= 0) break;
        if (item < 0) d.fund = Fund::Nichts;
    }
    if (d.fund != Fund::Nichts) lege(d.pos, false, d.fund, It(std::max(0, item)));
    melde(EA::Bruch, d.pos, float(d.nr), El::Kein, {float(d.fund), 0});
}
}  // namespace sim
