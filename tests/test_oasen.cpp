// 7-2 „Drei Oasen": Trugbilder, Ameisenlöwe, die echte Oase, das Hütchenspiel und die Computerspieler darin.
// Aufruf: test_oasen [Runden]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
namespace sim {
struct Pruefer {  // darf an die inneren Regeln
    static void spieler(Welt& x, int i, int schaden, V2 von, int wer) { x.schadeSpieler(i, schaden, von, wer); }
    static void gegner(Welt& x, int i, int schaden, Ha art) { x.schadeGegner(i, schaden, {1, 0}, 8, 0, art); }
    static void starr(Welt& x, int i) { x.betaeube(i, 200), x.einfrieren(i, 0); }
    static void bricht(Welt& x, int d) { x.bruchTreffer(d, -1); }
};
}  // namespace sim
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""), 0))
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static Werte werte;
static LevelPlan plan;
using E4 = std::array<Eingabe, 4>;
static const E4 NIX{};
constexpr int LOEWEN = 0, LUFT = 1, BASAR = 2;  // Kampfplätze
static int war(const Welt& x, EA a) {
    return int(std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; }));
}
static Welt neu(int wo, int n, Stufe st, uint32_t saat = 5, bool freunde = false, int held = 0) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = (held + i) % HELDEN;
    x.starteLevel(werte, plan, st, h, saat);
    for (int i = 0; i < n; i++) x.sp[size_t(i)].computer = freunde;
    if (wo >= 0) x.nurSpielen(wo);
    for (int t = 0; wo >= 0 && t < 10 * TAKT && (x.kampf < 0 || x.wellenPause > 0); t++) x.tick(NIX);
    return x;
}
static void leer(Welt& x) {
    for (auto& g : x.ge) g.lebt = false;
    x.warteschlange.clear();
}
static int loeweIn(Welt& x, V2 o, bool sitzt = true) {
    leer(x);
    const int k = x.erzeuge(Art::Loewe, o);
    auto& g = x.ge[size_t(k)];
    g.pos = g.von = o, g.z = GZ::Laeuft, g.t = 0, g.frist = 9999;
    if (sitzt) g.zahl = 1;
    return k;
}
static void trugbilder() {
    {  // Dinge und Knochlinge aus Luft: verpuffen, tun nie weh, zählen nicht und geben keine Punkte
        Welt x = neu(-1, 1, Stufe::Mittel);
        size_t k = 0;
        while (x.dinge[k].art != DA::Luft) k++;
        x.sp[0].pos = x.dinge[k].pos + V2{2.4f, 0};
        x.tick(NIX);
        PRUEFE(!x.dinge[k].fertig, "verpufft zu früh");
        x.sp[0].pos = x.dinge[k].pos + V2{1.7f, 0};
        x.tick(NIX);
        PRUEFE(x.dinge[k].fertig && war(x, EA::LuftWeg) == 1, "verpufft nicht");
    }
    for (int st = 0; st < STUFEN; st++) {
        Welt x = neu(LUFT, 2, Stufe(st));
        int luft = 0, weh = 0, weg = 0;
        for (int t = 0; t < 40 * TAKT && x.trugOffen; t++) {
            x.tick(NIX);
            for (auto& p : x.sp) p.leben = p.maxLeben;
        }
        for (int t = 0; t < 60; t++) {  // erst müssen auch die letzten ganz aus dem Boden sein
            x.tick(NIX);
            for (auto& p : x.sp) p.leben = p.maxLeben;
        }
        for (auto& g : x.ge) luft += nurLuft(g);
        PRUEFE(luft >= 2, "Stufe %d: nur %d Trugbilder", st, luft);
        for (auto& g : x.ge)
            if (g.lebt && !nurLuft(g) && !steht(g.art)) g.lebt = false;
        const int zahl = x.gegnerzahl();
        PRUEFE(!zahl, "Trugbilder zählen mit: %d", zahl);
        // Eines schlägt zu: Es tut nicht weh und ist weg
        for (int i = 0; i < MAX_GEGNER; i++)
            if (nurLuft(x.ge[size_t(i)])) {
                const int vor = x.sp[0].leben, punkte = x.teamPunkte;
                x.sp[0].schutz = 0;
                if (weg % 2) Pruefer::spieler(x, 0, 2, x.ge[size_t(i)].pos, i);
                else Pruefer::gegner(x, i, 1, Ha::Nah);
                weh += vor - x.sp[0].leben + (x.teamPunkte - punkte), weg += !x.ge[size_t(i)].lebt;
            }
        PRUEFE(!weh && weg == luft, "Stufe %d: weh %d, weg %d von %d", st, weh, weg, luft);
    }
    {  // Ist die Welle geschafft, verschwinden die übrigen von selbst
        Welt x = neu(LUFT, 1, Stufe::Mittel);
        for (int t = 0; t < 8 * TAKT; t++) x.tick(NIX), x.sp[0].leben = x.sp[0].maxLeben;
        leer(x);
        const int g = x.erzeuge(Art::Knochling, x.feldMitte());
        x.ge[size_t(g)].trug = true;
        for (int t = 0; t < 5; t++) x.tick(NIX);
        PRUEFE(!x.ge[size_t(g)].lebt && x.welle == 1, "Welle %d, Trugbild lebt %d", x.welle, x.ge[size_t(g)].lebt);
    }
}
static void oasen() {
    std::set<int> echte;
    for (uint32_t saat = 1; saat < 30; saat++) {  // jedes Mal genau eine echte, und nicht immer dieselbe
        Welt x = neu(-1, 1 + int(saat) % 4, Stufe::Mittel, saat);
        int zahl = 0, falsch = -1, echt = -1;
        for (size_t k = 0; k < x.dinge.size(); k++)
            if (x.dinge[k].art == DA::Oase) (x.dinge[k].nr ? echt : falsch) = int(k), zahl += x.dinge[k].nr;
        PRUEFE(zahl == 1 && falsch >= 0, "%d echte Oasen", zahl);
        echte.insert(echt);
        x.kampfZahl = 1;
        for (auto& p : x.sp) p.pos = x.dinge[size_t(falsch)].pos + V2{0, 1};
        x.tick(NIX);
        PRUEFE(!x.torOffen && war(x, EA::OaseLuft) == 1 && x.gegnerzahl() > 0, "falsche Oase: Tor %d, Gegner %d", x.torOffen, x.gegnerzahl());
        x.sp[0].leben = 1;
        for (auto& p : x.sp) p.pos = x.dinge[size_t(echt)].pos + V2{0, 1};
        x.tick(NIX);
        PRUEFE(x.torOffen && war(x, EA::OaseEcht) == 1 && war(x, EA::Tor) == 1 && x.sp[0].leben == x.sp[0].maxLeben, "echte Oase: Tor %d, Herzen %d", x.torOffen, x.sp[0].leben);
        for (auto& d : x.dinge) PRUEFE(d.art != DA::Oase || d.fertig, "eine Oase flimmert noch");
    }
    PRUEFE(echte.size() == 3, "nur %d verschiedene", int(echte.size()));
}
static void loewe() {
    const V2 mitte{51, 1.5f};
    for (int st = 0; st < STUFEN; st++) {
        Welt x = neu(LOEWEN, 1, Stufe(st));
        int k = loeweIn(x, mitte);
        auto& g = x.ge[size_t(k)];
        const int voll = g.leben;
        x.sp[0].pos = mitte + V2{12, 0};
        for (Ha a : {Ha::Nah, Ha::Pfeil, Ha::Zauber}) g.blitz = 0, Pruefer::gegner(x, k, 9, a);
        Pruefer::starr(x, k);
        PRUEFE(g.leben == voll && loeweSitzt(g) && g.eis <= 0, "im Trichter: Leben %d von %d", g.leben, voll);
        Pruefer::gegner(x, k, 4, Ha::Knall);
        PRUEFE(g.zahl == 4 && g.z == GZ::Betaeubt && g.leben == voll - 8, "geworfen: zahl %d Leben %d von %d", g.zahl, g.leben, voll);
        const V2 vorher = g.pos;
        int unterwegs = 0, t = 0;
        for (; t < 12 * TAKT && !(g.zahl == 1 && unterwegs); t++) x.tick(NIX), unterwegs += unten(g), x.sp[0].leben = 9;
        PRUEFE(g.zahl == 1 && unterwegs > 20 && laenge(g.pos - vorher) > .5f && x.plan.kampf[0].f.drin(g.pos, -1), "gräbt sich nicht ein: zahl %d nach %d, unten %d", g.zahl, t, unterwegs);
    }
    for (int held = 0; held < HELDEN; held++)
        for (int wie = 0; wie < 3; wie++) {  // Sog: Wer steht, wird gezwickt und hinausgespuckt. Wer rennt oder springt, kommt davon
            Welt x = neu(LOEWEN, 1, Stufe::Mittel, 5, false, held);
            const int k = loeweIn(x, mitte);
            auto& g = x.ge[size_t(k)];
            x.sp[0].pos = mitte + V2{3, 0}, x.sp[0].leben = x.sp[0].maxLeben, x.sp[0].schutz = 0;
            g.z = GZ::Ansage, g.zahl = 3, g.t = 0, g.dauer = 164;
            int schnapp = 0;
            float weit = 0;
            for (int t = 0; t < 230; t++) {
                E4 e{};
                if (wie && t > 30) e[0].weg = {1, 0}, e[0].renn = wie == 1 && t % 40 < 30, e[0].hoch = wie == 2 && t % 50 < 3;
                x.tick(e), schnapp += war(x, EA::Schnapp), weit = std::max(weit, laenge(x.sp[0].pos - g.pos));
            }
            PRUEFE(schnapp == (wie ? 0 : 1) && weit > 4 && (wie ? x.sp[0].leben == x.sp[0].maxLeben : x.sp[0].leben < x.sp[0].maxLeben && x.sp[0].leben >= x.sp[0].maxLeben - 2), "Held %d Art %d: Schnapp %d, weit %.1f, Leben %d von %d", held, wie, schnapp, weit, x.sp[0].leben, x.sp[0].maxLeben);
        }
    for (int held = 0; held < HELDEN; held++) {  // Klumpen fliegt, bleibt liegen, wird aufgehoben und zurückgeworfen
        Welt x = neu(LOEWEN, 1, Stufe::Mittel, 5, false, held);
        const int k = loeweIn(x, mitte);
        auto& g = x.ge[size_t(k)];
        x.sp[0].pos = mitte + V2{6, 0}, g.frist = 1, g.praller = 5;
        int wurf = 0, raus = 0, da = 0;
        for (int t = 0; t < 200 && !da; t++) x.tick(NIX), wurf += war(x, EA::KlumpenWurf), da += war(x, EA::KlumpenDa);
        PRUEFE(wurf == 1 && da == 1 && x.dinge.back().art == DA::Bruch && x.dinge.back().nr == int(BR::Sandball), "Klumpen: Wurf %d, da %d", wurf, da);
        for (int t = 0; t < 400 && !raus; t++) {
            E4 e{};
            const V2 b = x.dinge.back().pos - x.sp[0].pos, l = g.pos - x.sp[0].pos;
            g.frist = 9999;
            if (x.sp[0].last < 0) e[0].weg = laenge(b) > 1 ? norm(b) : V2{}, e[0].sprung = laenge(b) <= 1 && t % 10 < 3;
            else e[0].weg = laenge(l) > 5 ? norm(l) : V2{}, e[0].fix = x.sp[0].anvisiert < 0 && t % 2, e[0].angriff = x.sp[0].anvisiert >= 0 && laenge(l) <= 5 && t % 20 < 3;
            x.tick(e), raus += war(x, EA::LoeweRaus);
        }
        PRUEFE(raus == 1 && g.zahl == 4, "Held %d wirft ihn nicht heraus", held);
    }
    {  // Es liegen nie mehr als sechs Bälle, und die Liste wächst nicht ewig
        Welt x = neu(LOEWEN, 1, Stufe::Schwer);
        const int k = loeweIn(x, mitte);
        const size_t vor = x.dinge.size();
        for (int t = 0; t < 90 * TAKT; t++) {
            x.ge[size_t(k)].praller = 5, x.sp[0].leben = x.sp[0].maxLeben;
            x.tick(NIX);
            if (t % 700 == 0)
                for (size_t d = vor; d < x.dinge.size(); d++)
                    if (!x.dinge[d].fertig) Pruefer::bricht(x, int(d));
        }
        PRUEFE(x.dinge.size() <= vor + 7, "%d Bälle", int(x.dinge.size() - vor));
    }
}
static void huetchen() {
    for (int n = 1; n <= 4; n++) {
        Welt x = neu(BASAR, n, Stufe::Mittel);
        PRUEFE(x.huLaeuft() && x.spiel.runde == 1, "startet nicht");
        for (int r = 1; r <= 3; r++) {
            const auto anfang = x.huetchen.k;
            int voll = 0, tausch = 0;
            for (auto& q : anfang) voll += q.dattel >= 0;
            PRUEFE(voll == n && int(anfang.size()) == n + 2 + (r > 2), "Runde %d: %d Datteln in %d Krügen", r, voll, int(anfang.size()));
            float sprung = 0;
            for (int t = 0; t < 40 * TAKT && x.huetchen.phase != HU_WAEHLT; t++) {
                std::vector<V2> vor;
                for (size_t k = 0; k < x.huetchen.k.size(); k++) vor.push_back(x.huOrt(int(k)));
                x.tick(NIX), tausch += war(x, EA::HuTausch);
                for (size_t k = 0; k < vor.size() && k < x.huetchen.k.size(); k++) sprung = std::max(sprung, laenge(x.huOrt(int(k)) - vor[k]));
                for (int i = 0; i < n; i++) PRUEFE(x.sp[size_t(i)].pos.z > x.feldMitte().z + HU_REIHE, "Held %d steht zwischen den Krügen", i);
            }
            std::set<int> plaetze;
            for (auto& q : x.huetchen.k) plaetze.insert(q.platz);
            PRUEFE(plaetze.size() == x.huetchen.k.size() && tausch == x.huetchen.zuege && sprung < .6f, "Runde %d: Plätze %d, Züge %d, größter Schritt %.2f", r, int(plaetze.size()), tausch, sprung);
            int richtig = 0, runde = 0;
            for (int t = 0; t < 20 * TAKT && !runde; t++) {
                E4 e{};
                for (int i = 0; i < n; i++)
                    for (int k = 0; k < int(x.huetchen.k.size()); k++)
                        if (x.huetchen.phase == HU_WAEHLT && x.huetchen.k[size_t(k)].dattel == i) {
                            const V2 d = x.huOrt(k) + V2{0, 1.05f} - x.sp[size_t(i)].pos;
                            if (laenge(d) > .4f) e[size_t(i)].weg = norm(d);
                            else e[size_t(i)].angriff = t % 10 < 3;
                        }
                x.tick(e), richtig += war(x, EA::HuRichtig), runde += war(x, EA::HuRunde) + war(x, EA::HuFertig);
            }
            PRUEFE(richtig == n && runde == 1, "%d Helden, Runde %d: richtig %d, weiter %d", n, r, richtig, runde);
        }
        for (int t = 0; t < 6 * TAKT; t++) x.tick(NIX);
        PRUEFE(!x.huLaeuft(), "hört nicht auf");
    }
    {  // Falsch gewählt oder gar nicht: langsamer, noch einmal. Hängen bleibt es nie
        Welt x = neu(BASAR, 1, Stufe::Mittel);
        const int schnell = x.huetchen.dauer;
        int noch = 0;
        for (int t = 0; t < 60 * TAKT && !noch; t++) {
            E4 e{};
            e[0].weg = {t % 60 < 5 ? .5f : 0.f, 0}, x.tick(e), noch += war(x, EA::HuNochmal);  // schaut zu, wählt aber nicht
        }
        PRUEFE(noch == 1 && x.huetchen.dauer > schnell && x.spiel.runde == 1, "noch %d, Zug %d statt %d", noch, x.huetchen.dauer, schnell);
        for (int t = 0; t < 300 * TAKT && x.huLaeuft(); t++) x.tick(NIX);
        PRUEFE(x.huLaeuft() && x.spiel.runde == 1, "wer nichts tut, gewinnt");
    }
}
static void huDruck() {  // Im Laufen gedrückt zählt gleich danach. Weit weg oder beim Mischen heißt es nein
    Welt x = neu(BASAR, 1, Stufe::Mittel);
    int nein = 0;
    for (int t = 0; t < 40 * TAKT && x.huetchen.phase != HU_WAEHLT; t++) {
        E4 e{};
        e[0].sprung = t == 60, x.tick(e);
        for (auto& q : x.ereignisse) nein += q.art == EA::WinkNein && int(q.nach.x) == WK_ZUSCHAUEN;
    }
    PRUEFE(nein == 1, "beim Zeigen gedrückt: %d-mal nein", nein);
    for (float weit : {2.4f, 5.f}) {
        x.huetchen.wahl.fill(-1), x.huetchen.rest = 999;
        const V2 k = x.huOrt(0);
        x.sp[0].pos = k + V2{0, weit};
        int fern = 0;
        for (int t = 0; t < 30; t++) {
            E4 e{};
            e[0].sprung = t == 0, e[0].weg = {0, x.sp[0].pos.z > k.z + 1.1f ? -1.f : 0.f}, x.tick(e);
            for (auto& q : x.ereignisse) fern += q.art == EA::WinkNein && int(q.nach.x) == WK_KRUG;
        }
        PRUEFE(weit < 3 ? x.huetchen.wahl[0] == 0 && !fern : x.huetchen.wahl[0] < 0 && fern == 1, "%.1f m weg gedrückt: Wahl %d, nein %d", weit, x.huetchen.wahl[0], fern);
    }
}
static void computer(int runden) {
    {  // Sechs Bälle sind im ersten Kampf liegen geblieben. Im nächsten wirft der Löwe trotzdem neue
        Welt x = neu(LUFT, 1, Stufe::Mittel);
        for (int k = 0; k < 6; k++) {
            Ding d;
            d.art = DA::Bruch, d.nr = int(BR::Sandball), d.fund = Fund::Nichts, d.pos = {47 + float(k), 1};
            x.dinge.push_back(d);
        }
        const V2 m = x.feldMitte();
        const int l = loeweIn(x, m);
        x.ge[size_t(l)].frist = 5, x.sp[0].pos = m + V2{7, 0};
        int da = 0;
        for (int t = 0; t < 10 * TAKT && !da; t++) {
            x.tick(NIX), x.sp[0].leben = x.sp[0].maxLeben;
            for (auto& d : x.dinge) da += d.art == DA::Bruch && d.nr == int(BR::Sandball) && !d.fertig && laenge(d.pos - m) < 14;
        }
        PRUEFE(da == 1, "kein neuer Ball im zweiten Kampf");
    }
    // Einer hat den fernen Löwen anvisiert und steigt aus. Der Computer darf nicht daran hängen bleiben, sonst wirft er nie
    for (int held = 0; held < HELDEN; held++) {
        Welt x = neu(LOEWEN, 1, Stufe::Leicht, 7, false, held);
        const int nah = loeweIn(x, {51, 1.5f}), fern = x.erzeuge(Art::Loewe, {41, 1.5f});
        auto& f = x.ge[size_t(fern)];
        f.pos = f.von = V2{41, 1.5f}, f.z = GZ::Laeuft, f.zahl = 1, f.frist = 99999;
        auto& p = x.sp[0];
        p.pos = {54.5f, 1.5f}, p.anvisiert = fern;
        x.tick(NIX);
        PRUEFE(p.anvisiert == fern, "das Ziel hält schon beim Menschen nicht");
        p.computer = true;
        int raus = 0;
        for (int t = 0; t < 60 * TAKT && !raus; t++) {
            E4 e;
            e[0] = computerspieler(x, 0, .6f);
            x.tick(e), raus = war(x, EA::LoeweRaus), p.leben = p.maxLeben;
        }
        PRUEFE(raus && p.anvisiert < 0, "Held %d: Löwe %d kommt nicht heraus, anvisiert %d", held, nah, p.anvisiert);
    }
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {
            int gut = 0, dauer = 0, noch = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(BASAR, n, Stufe(st), uint32_t(100 + r * 7 + n), true, r);
                int t = 0;
                for (; t < 300 * TAKT && x.huLaeuft(); t++) {
                    E4 e{};
                    for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .75f);
                    x.tick(e), noch += war(x, EA::HuNochmal);
                }
                gut += !x.huLaeuft(), dauer += t;
            }
            printf("  Hütchen Stufe %d, %d Spieler: %d von %d, %3d s, noch einmal %.1f\n", st, n, gut, runden, dauer / runden / TAKT, float(noch) / float(runden));
            PRUEFE(gut == runden, "Hütchen Stufe %d mit %d: nur %d von %d", st, n, gut, runden);
        }
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4; n++) {  // die Löwen: Computerfreunde holen sie heraus
            int gut = 0, dauer = 0, raus = 0, schnapp = 0, neustart = 0;
            for (int r = 0; r < runden; r++) {
                Welt x = neu(LOEWEN, n, Stufe(st), uint32_t(50 + r * 11 + n), true, r);
                int t = 0;
                for (; t < 300 * TAKT && !x.gewonnen; t++) {
                    E4 e{};
                    for (int i = 0; i < n; i++) e[size_t(i)] = computerspieler(x, i, .75f);
                    x.tick(e), raus += war(x, EA::LoeweRaus), schnapp += war(x, EA::Schnapp), neustart += war(x, EA::Neustart);
                }
                gut += x.gewonnen, dauer += t;
            }
            printf("  Löwen Stufe %d, %d Spieler: %d von %d, %3d s, heraus %.1f, Schnapp %.1f, Neustart %.1f\n", st, n, gut, runden, dauer / runden / TAKT, float(raus) / float(runden), float(schnapp) / float(runden), float(neustart) / float(runden));
            PRUEFE(gut >= (st == 3 ? 0 : runden - 1), "Löwen Stufe %d mit %d: nur %d von %d", st, n, gut, runden);
        }
}
int main(int argc, char** argv) {
    const int runden = argc > 1 ? std::atoi(argv[1]) : 3;
    werte = Werte::lade(lies("data/werte.json"));
    plan = LevelPlan::lade(lies("data/level-7-2.json"), "7-2");
    plan.haerte.fill(1);  // hier geht es um die Regeln, nicht um die Zahlen
    trugbilder(), oasen(), loewe(), huetchen(), huDruck(), computer(runden);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
