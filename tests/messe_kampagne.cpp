// Das ganze Abenteuer am Stück, von 1-1 bis W-6, mit einem echten Spielstand: Was man findet, lernt, kauft und anzieht, kommt mit ins nächste Level.
// Findet, was kein einzelnes Level zeigt: ein Tor, das nicht aufgeht, eine Kasse, die nie reicht, eine Stufe, die mittendrin kippt.
// Aufruf: messe_kampagne [Menschen 1 bis 4] [Stufe 0 bis 3] [Können] [Saat]. Die Computerfreunde kommen dazu wie im Spiel
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include "../extern/json.hpp"
#include "../src/sim/sim.h"
#include "../src/stand/aufnahme.h"
#include "../src/stand/stand.h"
using namespace sim;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
constexpr int EDEL_LEVELSTERN = 10, LANG = 25 * 60 * TAKT, MAL = 12;  // wie main.cpp. So lange höchstens je Versuch, so viele Versuche in den Wolken
constexpr int WUNSCH[] = {0, 1, 3, 2, 4, 5, 6, 7};                    // in dieser Reihenfolge kaufen sie Kraftsteine
int main(int c, char** v) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    const int menschen = c > 1 ? std::clamp(atoi(v[1]), 1, 4) : 2, stufe = c > 2 ? atoi(v[2]) : 1, saat = c > 4 ? atoi(v[4]) : 1;
    const float kann = c > 3 ? float(atof(v[3])) : .6f;
    const Werte werte = Werte::lade(lies("data/werte.json"));
    const auto karte = nlohmann::json::parse(lies("data/karte.json"));
    stand::Stand st;
    st.stufe = stufe;
    int fehler = 0, zusammen = 0, zahl = 0;
    printf("Kampagne: %d Menschen, Stufe %d, Können %.2f, Saat %d\n", menschen, stufe, double(kann), saat);
    for (auto& station : karte.at("stationen")) {
        const std::string nummer = station.at("nummer");
        const auto plan = LevelPlan::lade(lies("data/level-" + nummer + ".json"), nummer);
        if (nummer == "7-1" || nummer == "8-1" || nummer == "9-1") {
            st.torPruefen();
            const int nr = nummer[0] - '7';
            const auto t = st.torStand(nr);
            printf("  Sterntor vor %s: %d von %d Sternen, %d auf Schwer, %s\n", nummer.c_str(), t.sterne, stand::TOR_STERNE[nr], t.schwer, t.offen ? "offen" : "ZU");
            if (!t.offen) fehler++, st.tor[size_t(nr)] = true;  // merken und trotzdem weiter
        }
        if (nummer == "W-6")
            for (int t = 0; t < stand::GOLDTEILE; t++)
                if (!st.goldDa(t)) printf("  FEHLT goldenes Teil %d\n", t + 1), fehler++;
        int versuche = 0, neustarts = 0, blasen = 0, takte = 0;
        bool gut = false;
        const int dia = st.diamanten;
        int weit = 0;
        while (!gut && versuche < (plan.wolke ? MAL : 3)) {
            versuche++;
            aufnahme::Start s;
            s.level = nummer, s.stufe = plan.wolke ? 3 : stufe, s.saat = uint32_t(saat * 1000 + versuche * 77 + zahl) | 1;
            s.lernt = st.gelernt(), s.neuland = !st.geschafft(nummer), s.edel = st.torStand(0).offen, s.lohn = st.geschafft("W-6");
            const int soll = std::max(menschen, nummer == "W-6" ? 4 : plan.wolke ? 3 : nummer >= "7-1" ? 2 : 0);
            for (int i = 0; i < soll; i++) {
                auto& m = s.wer[size_t(i)];
                m.held = i == 1 && st.frei(4) ? 4 : i, m.computer = i >= menschen;
                if (!st.frei(m.held)) m.held = i;  // zu viert ist Tamo in Welt 1 noch der alte Bekannte aus der Vorführung
                m.gold = st.goldTraegt(m.held), m.waffe = nummer == "1-1" ? -1 : i % 3;
                if (!m.computer) {
                    m.waffen = st.waffen(m.held), m.waffe = std::min(m.waffe, m.waffen - 1);
                    auto& t = st.platz[size_t(i)];
                    if (nummer == "1-1") t.tasche[0] = std::max(t.tasche[0], 1);
                    m.tasche = t.tasche, m.item = t.item;
                    for (size_t n = 0; n < t.mit.size(); n++) m.mit[n] = t.mit[n] < 0 ? -2 : t.mit[n];
                }
                if (s.edel) m.steine = st.stufen(m.held);
            }
            Welt x;
            aufnahme::aufstellen(x, werte, plan, s);
            x.computerTaschen = true;
            for (auto& q : x.sp) q.computer = q.aktiv;  // sonst wartet der eine Computerspieler auf den anderen, den er für einen Menschen hält
            for (int t = 0; t < LANG && !x.gewonnen && !x.verloren; t++, takte++) {
                std::array<Eingabe, 4> e;
                for (int i = 0; i < soll; i++) e[size_t(i)] = computerspieler(x, i, i >= menschen ? .7f : kann);
                x.tick(e);
                for (auto& q : x.ereignisse) blasen += q.art == EA::Blase, neustarts += q.art == EA::Neustart;
            }
            for (int i = 0; i < menschen; i++) {
                auto& t = st.platz[size_t(i)];
                t.tasche = x.sp[size_t(i)].tasche, t.item = std::min(x.sp[size_t(i)].item, ITEMS - 1);
                for (size_t n = 0; n < t.mit.size(); n++) t.mit[n] = std::max(x.sp[size_t(i)].mit[n], -1);
            }
            if (x.edel) st.diamanten += x.diaKasse();
            weit = std::max(weit, plan.wolke ? x.wolkeWeit() : 0);
            if (!x.gewonnen && !x.verloren) printf("  HÄNGT in %s, Versuch %d: Kampf %d, %d geschafft, Boss %d Zustand %d, Spiel %d Runde %d, Orte %.0f %.0f %.0f %.0f\n", nummer.c_str(), versuche, x.kampf, x.kampfZahl, int(x.boss.art), int(x.boss.z), int(x.spiel.art), x.spiel.runde, x.sp[0].pos.x, x.sp[1].pos.x, x.sp[2].pos.x, x.sp[3].pos.x);
            if (!(gut = x.gewonnen)) continue;
            auto sterne = [&] {
                const auto l = st.level.find(nummer);
                return l == st.level.end() ? 0 : int(std::count(l->second.ziele.begin(), l->second.ziele.end(), true));
            };
            const int hatte = sterne();
            st.merke(nummer, x.ziele(), int(x.stufe));
            if (x.edel) st.diamanten += x.diaKasse() * (x.stufe == Stufe::Hardcore ? 2 : x.stufe == Stufe::Schwer ? 1 : 0) / 2 + (sterne() - hatte) * EDEL_LEVELSTERN;
        }
        zahl++, zusammen += takte;
        const auto l = st.level.find(nummer);
        const auto z = l == st.level.end() ? std::array<bool, 3>{} : l->second.ziele;
        printf("%s %-28s %s %2d Versuche %5.1f Min. %2d Neustarts %3d Blasen  Sterne %d%d%d  Diamanten +%d = %d%s\n", nummer.c_str(), plan.name.c_str(), gut ? "ok  " : "NEIN", versuche, takte / 60. / TAKT, neustarts, blasen, z[0], z[1], z[2],
               st.diamanten - dia, st.diamanten, plan.wolke && !gut ? (" weit " + std::to_string(weit) + " %").c_str() : "");
        if (!gut) fehler++, st.merke(nummer, {true, false, false}, stufe);  // merken und trotzdem weiter
        st.torPruefen();
        for (int stein : WUNSCH)  // im Laden: erst einen ganz ausbauen, dann den nächsten
            while (st.preis(stein) && st.preis(stein) <= st.diamanten && st.kaufe(stein)) printf("  kauft Stein %d, Stufe %d\n", stein, st.steine[size_t(stein)]);
        for (int h = 0; h < HELDEN; h++)
            for (int stein : WUNSCH)
                if (st.steine[size_t(stein)] && std::find(st.traegt[size_t(h)].begin(), st.traegt[size_t(h)].end(), stein) == st.traegt[size_t(h)].end() &&
                    std::find(st.traegt[size_t(h)].begin(), st.traegt[size_t(h)].begin() + st.plaetze(), -1) != st.traegt[size_t(h)].begin() + st.plaetze())
                    st.anlegen(h, stein);
    }
    printf("Kampagne: %d Level, %.1f Stunden, %d Auffälligkeiten, %d Diamanten übrig\n", zahl, zusammen / 3600. / TAKT, fehler, st.diamanten);
    return 0;
}
