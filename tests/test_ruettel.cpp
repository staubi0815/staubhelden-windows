// Vibration: der Richtige spürt es, Computerspieler nie, es klingt aus, und im Gewusel brummt es nicht dauernd.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include "../src/ton/ruettel.h"
using namespace sim;
static int geprueft = 0, falsch = 0;
#define OK(b, ...) (geprueft++, (b) ? 0 : (falsch++, printf("FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts("")))
static float stark(int i) {
    const auto k = ruettel::werte()[size_t(i)];
    return std::max(k.tief, k.hoch);
}
int main() {
    std::ifstream f("data/werte.json");
    const Werte werte = Werte::lade({std::istreambuf_iterator<char>(f), {}});
    Welt w;
    w.starte(werte, Stufe::Mittel, {0, 1, 2, 0}, 3);
    w.sp[3].computer = true;
    for (int i = 0; i < 4; i++) w.sp[i].pos = {i * 5.f - 7.5f, 0};
    auto mit = [&](EA a, V2 pos, float wert = 0, V2 nach = {}) {
        ruettel::still(), w.ereignisse.clear();
        w.ereignisse.push_back({});
        auto& e = w.ereignisse.back();
        e.art = a, e.pos = pos, e.wert = wert, e.nach = nach;
        ruettel::takt(w), w.ereignisse.clear();
    };
    mit(EA::Voll, w.sp[1].pos, 1);
    OK(stark(1) > .2f && !stark(0) && !stark(2), "Aufgeladen trifft nur Spieler 2");
    mit(EA::PerfekterBlock, w.sp[2].pos + V2{.7f, 0});
    OK(stark(2) > .4f && !stark(1), "Block beim Nächsten");
    mit(EA::BossFrei, {0, 0});
    OK(stark(0) > .4f && stark(1) > .4f && stark(2) > .4f, "Boss bei allen");
    OK(!stark(3), "Computerspieler vibriert nicht");
    for (int i = 0; i < 50; i++) ruettel::takt(w);
    OK(!stark(0), "klingt aus");
    mit(EA::Voll, w.sp[3].pos, 3);
    OK(!stark(3), "auch gezielt nicht beim Computer");
    mit(EA::PerfekterBlock, w.sp[3].pos);
    OK(!stark(0) && !stark(1) && !stark(2) && !stark(3), "Block des Computers spürt niemand sonst");
    mit(EA::Befreit, w.sp[0].pos, 0, {-1, 0});
    OK(stark(0) > .4f && !stark(1), "ohne Retter");
    mit(EA::Treffer, w.sp[0].pos, 5);
    OK(!stark(0), "gewöhnliche Treffer bleiben still");
    // Getroffen
    ruettel::still(), ruettel::takt(w), OK(!stark(0), "am Anfang Ruhe");
    w.sp[0].leben -= 1, ruettel::takt(w), OK(stark(0) > .4f && !stark(1), "Schaden spürt nur der Getroffene");
    // Der stärkere gewinnt, nichts summiert sich
    ruettel::still(), ruettel::stoss(0, .5f, 0, 20), ruettel::stoss(0, .2f, 0, 60);
    OK(std::fabs(stark(0) - .5f) < .01f, "schwacher ersetzt starken nicht");
    ruettel::stoss(0, 9, 9, 5), OK(stark(0) <= 1, "nie über 1");
    ruettel::stoss(-1, 1, 1, 5), ruettel::stoss(4, 1, 1, 5);
    // Echter Kampf: drei Menschen, die der Computer spielt
    int an = 0, takte = 0;
    float hoechst = 0;
    for (uint64_t saat : {1, 2, 3}) {
        Welt k;
        k.starte(werte, Stufe::Mittel, {0, 1, 2, 3}, saat);
        ruettel::still();
        for (int t = 0; t < 60 * 90; t++) {
            std::array<Eingabe, 4> in;
            for (int i = 0; i < 4; i++) in[i] = computerspieler(k, i, .55f);
            k.tick(in), ruettel::takt(k);
            for (int i = 0; i < 4; i++) an += stark(i) > .05f, takte++, hoechst = std::max(hoechst, stark(i));
        }
    }
    const float anteil = 100.f * float(an) / float(takte);
    OK(anteil > .5f && anteil < 20, "im Kampf vibriert es %.1f %% der Zeit", anteil);
    OK(hoechst <= .5f, "stärkster Stoß %.2f", hoechst);
    printf("Vibration: %d Prüfungen, %d Fehler. Im Kampf %.1f %% der Zeit, höchstens %.2f\n", geprueft, falsch, anteil, hoechst);
    return falsch > 0;
}
