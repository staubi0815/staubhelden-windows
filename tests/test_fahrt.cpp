// „Ohne Bremse!" in 1-4: lenken, hüpfen, Kuchen fangen, umkippen und weiterfahren
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b)                                                            \
    do {                                                                     \
        anzahl++;                                                            \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d  %s\n", __LINE__, #b); \
    } while (0)
using E4 = std::array<Eingabe, 4>;
static Werte w;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool gab(const Welt& x, EA a) {
    return std::any_of(x.ereignisse.begin(), x.ereignisse.end(), [&](auto& e) { return e.art == a; });
}
static LevelPlan p;
static int nr = -1;
static Welt oben(std::array<int, 4> h, Stufe st, uint32_t saat) {  // der Karren steht am Hang
    Welt x;
    x.starteLevel(w, p, st, h, saat);
    x.kampfZahl = nr, x.wegNr = x.karren.nr = int(p.weg.size()) - 5;
    x.karren.pos = {p.kampf[nr].f.a.x + 5, p.kampf[nr].f.mitte().z};
    for (int i = 0; i < 4; i++) x.sp[i].pos = x.karren.pos + V2{-2.f + i, 2};
    for (int t = 0; t < 600 && x.kampf != nr; t++) x.tick({});
    PRUEFE(x.kampf == nr && x.spiel.art == SA::Talfahrt);
    return x;
}
struct Lauf {
    int takte = 0, neu = 0, rums = 0, sterne = 0, kuchen = 0, gefangen = 0;
    bool unten = false;
};
static Lauf fahre(Welt x, float koennen, int hoechstens = 60 * 240) {
    Lauf l;
    for (; l.takte < hoechstens && !x.verloren; l.takte++) {
        E4 e{};
        for (int i = 0; i < 4; i++)
            if (x.sp[i].aktiv && koennen >= 0) e[i] = computerspieler(x, i, koennen);
        x.tick(e);
        l.neu += gab(x, EA::Neustart), l.rums += gab(x, EA::KarrenRumst), l.sterne += gab(x, EA::SternDa);
        l.gefangen += gab(x, EA::KuchenFang);
        l.kuchen = x.karren.kuchen;
        PRUEFE(std::isfinite(x.karren.pos.x + x.karren.pos.z) && x.karren.kuchen >= 0 && x.karren.kuchen <= KUCHEN);
        for (int i = 0; i < 4 && x.kampf == nr; i++)
            if (x.sp[i].aktiv) PRUEFE(x.begehbar(x.sp[i].pos, .3f));
        if (x.kampf != nr) {
            l.unten = true;
            PRUEFE(std::fabs(x.karren.pos.x - (p.kampf[nr].f.b.x - 4)) < 1.5f);
            break;
        }
    }
    return l;
}
static Welt nurStaemme(int helden, Stufe st, uint32_t saat) {
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < helden; i++) h[i] = i;
    auto x = oben(h, st, saat);
    std::erase_if(x.fahrt.strecke, [](auto& q) { return q.art != FD::Stamm; });
    return x;
}
// Gibt es einen Weg ohne Rums? Lenken wie im Spiel, vor jedem Stamm ein Sprung. Alle erreichbaren Lagen zugleich
static bool schaffbar(const Welt& x, float* wo) {
    const auto& f = p.kampf[nr].f;
    const float m = f.mitte().z, x0 = f.a.x + 6, rampe = x0 + 3 * FAHRT_RUNDE + 3;
    constexpr int NZ = 121, NQ = 29;
    std::vector<char> da(NZ * NQ), neu;
    auto zelle = [&](float z, float q) {
        const int a = int(std::lround((z - f.a.z) / (f.b.z - f.a.z) * (NZ - 1)));
        return std::clamp(a, 0, NZ - 1) * NQ + std::clamp(int(std::lround(q * 2)) + NQ / 2, 0, NQ - 1);
    };
    da[zelle(m, 0)] = 1;
    for (float X = x0; X < rampe - 14;) {
        const int r = std::min(2, int((X - x0) / FAHRT_RUNDE));
        const float v = x.fahrtTempo(r), zug = r == 2 ? (x.stufe == Stufe::Leicht ? 1.f : 1.7f) : 0;
        bool luft = false;
        std::vector<V2> fels;
        for (auto& h : x.fahrt.strecke)
            if (h.art == FD::Fels && std::fabs(h.pos.x - X) < 5) fels.push_back(h.pos);
        for (auto& h : x.fahrt.strecke) luft |= h.art == FD::Stamm && std::fabs(h.pos.x - X) < v * float(x.fahrtHops()) / 120;
        neu.assign(da.size(), 0);
        for (int c = 0; c < int(da.size()); c++)
            if (da[c])
                for (float lenk : {-1.f, 0.f, 1.f}) {
                    float z = f.a.z + (f.b.z - f.a.z) * (c / NQ) / (NZ - 1), q = (c % NQ - NQ / 2) * .5f;
                    bool gut = true;
                    for (int t = 0; t < 6 && gut; t++) {
                        q += (lenk * 6.8f + zug - q) * (luft ? .05f : .11f), z += q / 60;
                        if (z < f.a.z + 1.9f || z > f.b.z - 1.9f) z = std::clamp(z, f.a.z + 1.9f, f.b.z - 1.9f), q = 0;
                        for (V2 h : fels) gut &= std::fabs(h.x - X - v * t / 60) > 2.f || std::fabs(h.z - z) > 1.75f;
                    }
                    if (gut) neu[zelle(z, q)] = 1;
                }
        da.swap(neu);
        X += v * .1f, *wo = X - x0;
        if (std::none_of(da.begin(), da.end(), [](char c) { return c; })) return false;
    }
    return true;
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    p = LevelPlan::lade(lies("data/level-1-4.json"), "1-4");
    for (int i = 0; i < int(p.kampf.size()); i++)
        if (p.kampf[i].spiel == SA::Talfahrt) nr = i;
    PRUEFE(nr >= 0);
    puts(
        "Fahrt je Stufe und Können, 1 bis 4 Helden: unten von 12 / Neustarts / Rumse / gefangen / Kuchen am Ende / "
        "Sekunden");
    for (int st = 0; st < STUFEN; st++)
        for (float k : {.2f, .6f, 1.f}) {
            printf("  %d  %.1f |", st, k);
            for (int n = 1; n <= 4; n++) {
                Lauf g;
                int unten = 0;
                for (uint32_t s = 1; s <= 12; s++) {
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[i] = i;
                    const Lauf l = fahre(oben(h, Stufe(st), s), k);
                    unten += l.unten, g.neu += l.neu, g.rums += l.rums, g.kuchen += l.kuchen, g.gefangen += l.gefangen;
                    g.takte += l.takte;
                }
                printf("  %2d/%4.1f/%4.1f/%4.1f/%3.1f/%3.0f", unten, g.neu / 12.f, g.rums / 12.f, g.gefangen / 12.f,
                       g.kuchen / 12.f, g.takte / 720.f);
                if (st < 3) PRUEFE(unten == 12);
            }
            puts("");
        }
    puts("Wer gar nichts tut, kommt nicht heil unten an, auch auf Leicht nicht");
    for (int st = 0; st < 2; st++)
        for (uint32_t s = 1; s <= 5; s++) {
            const Lauf l = fahre(oben({0, -1, -1, -1}, Stufe(st), s), -1);
            PRUEFE(l.neu > 0);
        }
    puts("Kurz nach einem Rums: Der nächste Felsen splittert und schubst, über den Stamm holpert der Karren, beides tut nicht noch einmal weh");
    for (FD art : {FD::Fels, FD::Stamm}) {
        auto x = oben({0, -1, -1, -1}, Stufe::Mittel, 3);
        while (x.spiel.runde == 0 || x.fahrt.tempo < 3) x.tick({});
        x.fahrt.strecke.clear();
        x.fahrt.strecke.push_back({art, x.karren.pos + V2{4, art == FD::Fels ? .5f : 0.f}});
        const int kuchen = x.karren.kuchen;
        bool splittert = false, rumst = false;
        float hoch = 0, quer = 0;
        for (int t = 0; t < 70; t++) {
            x.fahrt.wackelt = std::max(x.fahrt.wackelt, 5);
            x.tick({});
            splittert |= gab(x, EA::Splittern), rumst |= gab(x, EA::KarrenRumst);
            hoch = std::max(hoch, x.fahrtHoehe()), quer = std::min(quer, x.fahrt.quer);
        }
        PRUEFE(!rumst && x.karren.kuchen == kuchen && x.fahrt.patzer == 0);
        PRUEFE(art == FD::Fels ? splittert && quer < -1 : hoch > .5f);
    }
    puts("Lenken: Lehnen sich zwei in verschiedene Richtungen, fährt der Karren geradeaus");
    {
        auto x = oben({0, 1, -1, -1}, Stufe::Mittel, 3);
        for (int t = 0; t < 180; t++) {
            x.fahrt.strecke.clear();
            E4 e{};
            e[0].weg = {0, 1}, e[1].weg = {0, -1};
            x.tick(e);
        }
        const float mitte = x.karren.pos.z;
        PRUEFE(std::fabs(mitte - p.kampf[nr].f.mitte().z) < .3f);
        for (int t = 0; t < 40; t++) {
            E4 e{};
            e[0].weg = e[1].weg = {0, 1};
            x.tick(e);
        }
        PRUEFE(x.karren.pos.z > mitte + 1.5f);
    }
    puts("Vier fahren, nur einer lenkt: Das reicht genauso weit wie allein, auch wenn ein Rad fehlt");
    {
        float weg[2] = {};
        for (int k = 0; k < 2; k++) {
            auto x = oben({0, k ? 1 : -1, k ? 2 : -1, k ? 3 : -1}, Stufe::Mittel, 3);
            x.haltepunkt = 2, x.fahrt.strecke.clear();
            while (x.spiel.t < 2) x.tick({});
            for (int t = 0; t < 90; t++) {
                E4 e{};
                e[0].weg = {0, -1};
                x.tick(e);
            }
            weg[k] = p.kampf[nr].f.mitte().z - x.karren.pos.z;
        }
        printf("  allein %.2f m, zu viert %.2f m\n", weg[0], weg[1]);
        PRUEFE(weg[0] > 2.4f && std::fabs(weg[0] - weg[1]) < .1f);
    }
    puts("Hüpfen: sofort beim Drücken. Wer drückt, sobald der Ring da ist oder etwas später, kommt immer hinüber");
    for (int st = 0; st < STUFEN; st++) {
        const int bis[STUFEN] = {26, 18, 14, 14};
        for (int warte = 0; warte <= bis[st]; warte += 2) {
            auto x = nurStaemme(1 + warte % 4, Stufe(st), 5 + warte);
            int da = 0, rums = 0, sprung = 0, spaet = 0;
            for (int t = 0; t < 60 * 90 && x.kampf == nr && !x.fahrt.aus; t++) {
                da = x.fahrtStamm() && x.fahrt.hops < 0 ? da + 1 : 0;
                E4 e{};
                e[0].angriff = da == warte + 1;
                x.tick(e);
                rums += gab(x, EA::KarrenRumst), sprung += gab(x, EA::KarrenHuepft), spaet += e[0].angriff && !gab(x, EA::KarrenHuepft);
            }
            if (rums || spaet) printf("  Stufe %d, %d Takte nach dem Ring: %d Rumse, %d-mal nicht sofort\n", st, warte, rums, spaet);
            PRUEFE(rums == 0 && sprung >= 3 && spaet == 0);
        }
        auto x = nurStaemme(1, Stufe(st), 9);
        while (x.fahrt.tempo < 4) x.tick({});
        x.fahrt.strecke.clear(), x.fahrt.strecke.push_back({FD::Stamm, x.karren.pos + V2{x.fahrt.tempo * 1.1f, 0}});
        E4 e{};  // viel zu früh: Er springt trotzdem gleich, nicht erst kurz vor dem Stamm
        e[0].hoch = true, x.tick(e);
        PRUEFE(gab(x, EA::KarrenHuepft) && x.fahrt.hops >= 0);
    }
    puts("Doppelsprung: Wer zu früh springt und in der Luft noch einmal drückt, kommt hinüber. Nur einmal je Sprung, und oben springt nichts im Bild");
    for (int st = 0; st < STUFEN; st++)
        for (int zweit : {0, 9, 14, 24, 34}) {  // 0: ohne zweiten Druck
            auto x = nurStaemme(1, Stufe(st), 9);
            while (x.fahrt.tempo < x.fahrtTempo(0) - .2f) x.tick({});
            const float weit = x.fahrt.tempo * float(x.fahrtHops()) / 60 * 1.05f;
            x.fahrt.strecke.clear(), x.fahrt.strecke.push_back({FD::Stamm, x.karren.pos + V2{weit, 0}});
            int rums = 0, sprung = 0;
            float sprungweit = 0, vor = 0;
            for (int t = 0; t < 110; t++) {
                E4 e{};
                e[0].hoch = t == 0 || (zweit && t == zweit) || (zweit && t == zweit + 8);  // der dritte Druck merkt sich höchstens den nächsten Sprung
                x.tick(e);
                rums += gab(x, EA::KarrenRumst), sprung += gab(x, EA::KarrenHuepft) && t < zweit + 14;
                sprungweit = std::max(sprungweit, std::fabs(x.fahrtHoehe() - vor)), vor = x.fahrtHoehe();
            }
            if (rums != !zweit || sprung > 2) printf("  Stufe %d, zweiter Druck nach %d Takten: %d Rumse, %d Sprünge\n", st, zweit, rums, sprung);
            PRUEFE(rums == !zweit && (!zweit || sprung == 2) && sprungweit < .3f);
        }
    puts("Das Rad fällt ab, unterwegs steckt Oma einen Kuchen an, und der bleibt bis zum Schluss dran");
    {
        auto x = nurStaemme(1, Stufe::Leicht, 9);
        int neu = 0, ab = 0;
        for (int t = 0; t < 60 * 120 && x.kampf == nr; t++) {
            x.fahrt.strecke.clear();
            E4 e{};
            e[0].weg = {0, x.karren.rad == 1 ? -.15f : x.karren.rad ? -.07f : 0.f};
            x.tick(e), neu += gab(x, EA::KarrenKuchenrad), ab += x.karren.rad == 1;
            PRUEFE(!x.karren.rad || x.spiel.runde == x.teile() || x.fahrt.aus || x.kampf != nr);
        }
        for (int t = 0; t < 120; t++) x.tick({});
        PRUEFE(neu == 1 && ab > 120 && x.karren.rad == 2 && x.kampf != nr);
    }
    puts("Beim großen Sprung am Ende jubelt B");
    {
        auto x = nurStaemme(1, Stufe::Leicht, 9);
        x.haltepunkt = 2, x.fahrt.strecke.clear();
        int juhu = 0;
        for (int t = 0; t < 60 * 60 && x.kampf == nr && !(x.fahrt.aus && x.fahrt.hops < 0); t++) {
            x.fahrt.strecke.clear();
            E4 e{};
            e[0].hoch = x.fahrt.flug && t % 6 < 3, e[0].weg = {0, -.15f};
            x.tick(e), juhu += gab(x, EA::KarrenJubelt);
        }
        printf("  %d-mal\n", juhu);
        PRUEFE(juhu >= 3 && juhu <= 8);
    }
    puts("Jede Strecke ist ohne Rums zu schaffen, vor der Rampe liegt nichts");
    for (int st = 0; st < STUFEN; st++) {
        int geht = 0;
        for (uint32_t s = 1; s <= 80; s++) {
            auto x = oben({0, -1, -1, -1}, Stufe(st), s * 7);
            float wo = 0;
            const bool g = schaffbar(x, &wo);
            geht += g;
            if (!g) {
                printf("  Stufe %d Saat %u: hängt bei %.0f m\n", st, s, wo);
                for (auto& h : x.fahrt.strecke)
                    if (const float d = h.pos.x - p.kampf[nr].f.a.x - 6 - wo; h.art < FD::Schleim && std::fabs(d) < 22)
                        printf("    %s %.1f %.1f\n", h.art == FD::Fels ? "Fels" : "Stamm", d,
                               h.pos.z - p.kampf[nr].f.mitte().z);
            }
            for (auto& h : x.fahrt.strecke)
                PRUEFE(h.pos.x < p.kampf[nr].f.a.x + 6 + 3 * FAHRT_RUNDE + 3 - 15 || h.art == FD::Stern);
        }
        printf("  Stufe %d: %d von 80\n", st, geht);
        PRUEFE(geht == 80);
    }
    puts("Kuchen kurz vor der Rampe landet in der Mitte, dort fährt der Karren ohnehin");
    for (float x0 : {74.f, 78.f, 82.f}) {
        auto x = oben({0, -1, -1, -1}, Stufe::Mittel, 11);
        x.fahrt.strecke.clear();
        x.haltepunkt = 2, x.spiel.runde = 0;
        x.karren.pos.x = p.kampf[nr].f.a.x + 6 + 2 * FAHRT_RUNDE + x0 - 8;
        x.fahrt.strecke.push_back({FD::Stamm, {x.karren.pos.x + 8, x.karren.pos.z}});
        for (int t = 0; t < 60 * 30 && x.kampf == nr; t++) {
            E4 e{};
            e[0].weg = {0, x.karren.rad == 2 && t % 2 ? 0 : -.25f};  // hält dagegen
            x.tick(e);
        }
        printf("  ab %.0f m: %d Kuchen\n", x0, x.karren.kuchen);
        PRUEFE(x.kampf != nr && x.karren.kuchen == KUCHEN);
    }
    printf("Fahrt: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler != 0;
}
