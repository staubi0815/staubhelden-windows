// 8-2 „Im Nebel": Irrlichter, Knotenschlange und Laterne. Aufruf: test_nebel [messen [Runden [Stufe]]]
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
namespace sim {
struct Pruefer {
    static int neu(Welt& x, Art a, V2 o) { return x.erzeuge(a, o); }
    static void hau(Welt& x, int i, int schaden, V2 d, int held) { x.schadeGegner(i, schaden, d, 0, held, Ha::Nah); }
    static void betaeube(Welt& x, int i, int d) { x.betaeube(i, d); }
};
}  // namespace sim
using E4 = std::array<Eingabe, 4>;
static Werte werte;
static LevelPlan plan;
static int anzahl = 0, fehler = 0;
#define PRUEFE(b, ...)                                                      \
    do {                                                                    \
        anzahl++;                                                           \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""); \
    } while (0)
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static LevelPlan lade(const std::string& n) { return LevelPlan::lade(lies("data/level-" + n + ".json"), n); }
static Welt neu(int n, Stufe st = Stufe::Mittel, uint32_t saat = 7) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = int((uint32_t(i) + saat) % HELDEN);
    x.starteLevel(werte, plan, st, h, saat);
    for (auto& p : x.sp) p.gelernt = p.aktiv, p.wahl = int(saat % 3);
    return x;
}
static int zaehl(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
static int wegBei(V2 o) {
    int b = 0;
    for (size_t k = 0; k < plan.weg.size(); k++)
        if (laenge(plan.weg[k] - o) < laenge(plan.weg[size_t(b)] - o)) b = int(k);
    return b;
}
static int plaetzeVor(float x) {
    int n = 0;
    for (auto& k : plan.kampf) n += k.f.mitte().x < x;
    return n;
}
static void stelle(Welt& x, V2 o) {
    x.wegNr = wegBei(o), x.kampfZahl = plaetzeVor(o.x);
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) x.sp[size_t(i)].pos = x.sicher[size_t(i)] = o + V2{0, float(i) * .9f - 1.f};
}
static void irrlichter() {
    int art[5] = {}, wo[3] = {}, meta = 0;
    for (int saat = 1; saat <= 300; saat++)
        for (auto st : {Stufe::Leicht, Stufe::Mittel, Stufe::Schwer, Stufe::Hardcore}) {
            Welt x = neu(2, st, uint32_t(saat));
            for (auto& s : x.irr) {
                int wahr = 0, flunkert = 0;
                for (int k = 0; k < 3; k++) wahr += s.stimmt(k, s.richtig), art[s.art[size_t(k)]]++, flunkert += s.art[size_t(k)] == 4, wo[s.richtig]++;
                meta += flunkert;
                if (s.loesung() != s.richtig || wahr != 1) PRUEFE(false, "Saat %d: kein eindeutiges Rätsel", saat);
                if (flunkert != (st >= Stufe::Schwer)) PRUEFE(false, "Saat %d Stufe %d: %d mal flunkert", saat, int(st), flunkert);
            }
        }
    anzahl += 3600;
    PRUEFE(art[0] && art[1] && art[2] && art[3] && meta == 1800, "alle Sprüche kommen vor");
    for (int k = 0; k < 3; k++) PRUEFE(wo[k] > 3000 && wo[k] < 4200, "Gasse %d stimmt %d mal", k, wo[k]);
    for (auto st : {Stufe::Leicht, Stufe::Schwer}) {
        Welt x = neu(2, st, 11);
        const auto& g = plan.gabel[0];
        stelle(x, {g.a - 4, 2});
        const int r = x.irr[0].richtig, f = (r + 1) % 3;
        PRUEFE(x.irrVor() == 0, "die Sprüche stehen da");
        auto geh = [&](int l, int takte) {  // Spieler 0 läuft durch Gasse l
            int falsch = 0, richtig = 0;
            x.sp[0].pos = {g.a + 1, g.z[size_t(l)]};
            for (int t = 0; t < takte; t++) {
                E4 e;
                e[0].weg = {1, 0};
                x.tick(e);
                falsch += zaehl(x, EA::IrrFalsch), richtig += zaehl(x, EA::IrrRichtig);
                if (falsch || richtig) break;
            }
            return richtig * 10 + falsch;
        };
        {  // Laufen zwei hintereinander in die falsche Gasse, kommen beide zurück, und es zählt einmal
            Welt y = x;
            y.sp[0].pos = {g.a + 9, g.z[size_t(f)]}, y.sp[1].pos = {g.a + 6, g.z[size_t(f)]};
            int falsch = 0, richtig = 0;
            for (int t = 0; t < 240; t++) {
                E4 e;
                e[0].weg = e[1].weg = {y.irr[0].versuch ? 0.f : 1.f, 0};
                y.tick(e), falsch += zaehl(y, EA::IrrFalsch), richtig += zaehl(y, EA::IrrRichtig);
            }
            PRUEFE(falsch == 2 && !richtig && y.irr[0].versuch == 1 && y.sp[1].pos.x < g.a, "beide gehen zusammen zurück (%d, %d)", falsch, richtig);
        }
        PRUEFE(geh(f, 400) == 1, "die falsche Gasse dreht einen zurück");
        const int herzen = x.sp[0].leben;
        for (int t = 0; t < 120; t++) x.tick(E4{});
        PRUEFE(x.sp[0].pos.x < g.a - 2 && x.sp[0].leben == herzen, "steht wieder vor der Gabelung (%.1f)", x.sp[0].pos.x);
        if (st == Stufe::Leicht) {
            PRUEFE(x.irr[0].aus[size_t(f)] && geh(f, 200) == 0 && x.sp[0].pos.x < g.a + .5f, "die Gasse ist jetzt zu");
        } else PRUEFE(!x.irr[0].aus[size_t(f)] && x.irr[0].loesung() == x.irr[0].richtig, "neue Sprüche");
        PRUEFE(geh(x.irr[0].richtig, 400) == 10 && x.irr[0].geloest, "die richtige führt weiter");
        for (auto& q : x.plan.weg)
            if (q.x > g.a && q.x < g.b) PRUEFE(std::fabs(q.z - g.z[size_t(x.irr[0].richtig)]) < .1f, "der Pfeil zeigt durch die richtige Gasse");
        x.sp[1].pos = {g.a + 3, g.z[size_t((x.irr[0].richtig + 1) % 3)]};
        for (int t = 0; t < 700 && x.sp[1].pos.x < g.b + 1; t++) {
            E4 e;
            e[1].weg = {1, 0};
            x.tick(e);
        }
        PRUEFE(x.sp[1].pos.x > g.b, "wer in der falschen Gasse nachkommt, landet vorn (%.1f)", x.sp[1].pos.x);
    }
    int durch = 0;  // Computerfreunde allein und mit einem Menschen
    for (uint32_t saat = 1; saat <= 12; saat++)
        for (int k = 0; k < 3; k++) {
            Welt x = neu(int(2 + saat % 3), Stufe(saat % 4), saat);
            const auto& g = plan.gabel[size_t(k)];
            stelle(x, {g.a - 5, 2});
            const bool mensch = saat % 2;
            for (int i = mensch; i < 4; i++) x.sp[size_t(i)].computer = x.sp[size_t(i)].aktiv;
            const int vorher = durch;
            for (int t = 0; t < 60 * 60; t++) {
                E4 e;
                for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, .7f);
                if (mensch) {
                    const int l = x.irr[size_t(k)].richtig;
                    const V2 q = x.sp[0].pos, hin = q.x < g.a - .8f && std::fabs(q.z - g.z[size_t(l)]) > .6f ? V2{g.a - 1.5f, g.z[size_t(l)]} : V2{g.b + 7, g.z[size_t(l)]};
                    e[0] = Eingabe{};
                    if (laenge(hin - q) > .5f) e[0].weg = norm(hin - q);
                }
                x.tick(e);
                bool alle = true;
                for (auto& p : x.sp) alle &= !p.aktiv || p.pos.x > g.b;
                if (alle) {
                    durch++;
                    break;
                }
            }
            if (durch == vorher) {
                printf("  Gabelung %d, Saat %u, Mensch %d, Stufe %d, gelöst %d richtig %d:", k, saat, mensch, int(x.stufe), x.irr[size_t(k)].geloest, x.irr[size_t(k)].richtig);
                for (auto& p : x.sp)
                    if (p.aktiv) printf(" %.1f/%.1f z%d", p.pos.x - g.a, p.pos.z, int(p.z));
                puts("");
            }
        }
    PRUEFE(durch == 36, "%d von 36 Gruppen kommen durch die Gabelungen", durch);
}
static Welt kampf(int n, Stufe st, uint32_t saat, size_t platz) {
    Welt x = neu(n, st, saat);
    const V2 m = plan.kampf[platz].f.mitte();
    stelle(x, m);
    x.kampfZahl = x.kampf = int(platz), x.wellenPause = 0;
    x.warteschlange.clear();
    return x;
}
static void schlange() {
    for (int st = 0; st < STUFEN; st++) {  // wer im Kreis läuft, verknotet sie
        int fest = 0, sek = 0;
        for (uint32_t saat = 1; saat <= 6; saat++) {
            Welt x = kampf(2, Stufe(st), saat, 1);
            const V2 m = plan.kampf[1].f.mitte();
            for (auto& g : x.ge) g.lebt = false;
            const int k = Pruefer::neu(x, Art::Knoten, m + V2{9, 0});
            x.sp[1].aktiv = false;
            for (int t = 0; t < 60 * 30; t++) {
                E4 e;
                const V2 r = x.sp[0].pos - m;
                e[0].weg = norm(V2{r.z, -r.x} * (1 / std::max(.3f, laenge(r))) + r * (laenge(r) > 1.9f ? -.5f : .5f));
                x.knotenHopp(0, e[0]);
                x.sp[0].leben = x.sp[0].maxLeben;
                x.warteschlange.clear();
                x.tick(e);
                if (zaehl(x, EA::KnKnoten)) {
                    fest++, sek += t / 60;
                    const int vor = x.ge[size_t(k)].leben;
                    Pruefer::hau(x, k, 4, {1, 0}, 0);
                    PRUEFE(vor - x.ge[size_t(k)].leben >= 6, "verknotet zählt ein Schlag doppelt (%d)", vor - x.ge[size_t(k)].leben);
                    const V2 dort = x.ge[size_t(k)].pos;
                    for (int q = 0; q < 100; q++) x.tick(E4{});
                    PRUEFE(!x.ge[size_t(k)].lebt || laenge(x.ge[size_t(k)].pos - dort) < .1f, "sie sitzt fest");
                    bool los = false;
                    for (int q = 0; q < 400 && !los; q++) x.tick(E4{}), los = zaehl(x, EA::KnLos);
                    PRUEFE(los || !x.ge[size_t(k)].lebt, "sie windet sich wieder heraus");
                    break;
                }
            }
        }
        printf("Schlange Stufe %d: %d von 6 verknotet, im Schnitt nach %.1f s\n", st, fest, float(sek) / std::max(1, fest));
        PRUEFE(fest == 6, "Stufe %d: nur %d von 6 verknotet", st, fest);
    }
    Welt x = kampf(1, Stufe::Mittel, 3, 1);
    const V2 m = plan.kampf[1].f.mitte();
    for (auto& g : x.ge) g.lebt = false;
    const int k = Pruefer::neu(x, Art::Knoten, m + V2{5, 0});
    for (int t = 0; t < 50; t++) x.tick(E4{});
    const int vor = x.ge[size_t(k)].leben;
    Pruefer::hau(x, k, 4, {1, 0}, 0);
    PRUEFE(vor - x.ge[size_t(k)].leben <= 2, "sonst ist sie hart (%d)", vor - x.ge[size_t(k)].leben);
    PRUEFE(x.leib[0].wer == k, "sie hat einen Leib");
    auto* l = &x.leib[0];  // Leib quer legen, dagegenlaufen, dann springen
    for (size_t n = 0; n < l->spur.size(); n++) l->spur[n] = m + V2{0, float(n) * .3f - 6};
    auto lauf = [&](bool springt) {
        Welt y = x;
        y.ge[size_t(k)].z = GZ::Schlaeft, y.ge[size_t(k)].pos = m + V2{0, -6};
        y.sp[0].pos = m + V2{-3, 0};
        for (int t = 0; t < 80; t++) {
            E4 e;
            e[0].weg = {1, 0}, e[0].hoch = springt && y.sp[0].pos.x > m.x - 1.6f;
            y.ge[size_t(k)].z = GZ::Schlaeft;
            y.tick(e);
        }
        return y.sp[0].pos.x - m.x;
    };
    PRUEFE(lauf(false) < 0, "der Leib versperrt den Weg (%.1f)", lauf(false));
    PRUEFE(lauf(true) > .8f, "drüberspringen geht (%.1f)", lauf(true));
}
static void laterne() {
    size_t platz = 0;
    while (plan.kampf[platz].spiel != SA::Laterne) platz++;
    Welt x = kampf(2, Stufe::Mittel, 5, platz);
    x.spiel = {}, x.spiel.art = SA::Laterne, x.spiel.t = 1, x.haltepunkt = 0;
    x.nb = Nebellampe{}, x.nb.ort = x.feldMitte(), x.nb.soll = 50, x.nb.da = 50, x.nb.begonnen = true, x.spiel.runde = 1;
    for (auto& g : x.ge) g.lebt = false;
    const V2 m = x.feldMitte();
    x.sp[0].pos = m, x.sp[1].pos = m + V2{0, 6};
    E4 e;
    e[0].hilf = true;
    x.tick(e), x.tick(E4{});
    PRUEFE(x.nb.wer == 0, "Y nimmt die Laterne");
    x.sp[0].blick = {1, 0};
    const int a = Pruefer::neu(x, Art::Nebelgeist, m + V2{5, 0}), b = Pruefer::neu(x, Art::Nebelgeist, m + V2{-6, 0});
    for (int t = 0; t < 70; t++) x.sp[0].blick = {1, 0}, x.ge[size_t(a)].pos = m + V2{5, 0}, x.ge[size_t(b)].pos = m + V2{-6, 0}, x.tick(E4{});
    PRUEFE(nebelFest(x.ge[size_t(a)]) && !nebelFest(x.ge[size_t(b)]), "nur der im Licht ist zu fassen");
    const int la = x.ge[size_t(a)].leben, lb = x.ge[size_t(b)].leben;
    Pruefer::hau(x, a, 3, {1, 0}, 1), Pruefer::hau(x, b, 3, {1, 0}, 1);
    PRUEFE(x.ge[size_t(a)].leben < la && x.ge[size_t(b)].leben == lb, "im Dunkeln haut man nur Luft");
    x.ge[size_t(a)].pos = m + V2{5, 0}, x.ge[size_t(a)].leben = 7;
    e = {}, e[0].angriff = true;
    x.tick(e);
    PRUEFE(zaehl(x, EA::NbBlitz) == 1 && x.ge[size_t(a)].z == GZ::Betaeubt && x.ge[size_t(b)].z != GZ::Betaeubt, "der Blitz macht nur den im Licht starr");
    x.tick(E4{}), x.tick(e);
    PRUEFE(zaehl(x, EA::NbLeer) == 1, "der zweite Blitz braucht eine Pause");
    for (int t = 0; t < 20; t++) x.tick(E4{});
    e = {}, e[0].hilf = true;
    x.tick(e);
    PRUEFE(x.nb.wer < 0, "Y stellt sie wieder ab");
    // Mit der Laterne in der Hand einen Freund befreien
    e = {}, e[0].hilf = true;
    x.tick(E4{}), x.sp[0].pos = x.nb.ort, x.tick(e), x.tick(E4{});
    PRUEFE(x.nb.wer == 0, "und nimmt sie wieder auf");
    for (auto& g : x.ge) g.lebt = false;
    x.sp[1].z = SZ::Blase, x.sp[1].t = 0, x.sp[1].leben = 0;
    for (int t = 0; t < 600 && x.sp[1].z == SZ::Blase; t++) x.sp[1].pos = x.sp[0].pos + V2{1, 0}, e = {}, e[0].hilf = t > 2, x.tick(e);
    PRUEFE(x.sp[1].z != SZ::Blase && x.nb.wer == 0, "wer leuchtet, kann trotzdem befreien");
    // Neustart in der letzten Runde: Die Muhme muss kommen, geschenkt wird nichts
    for (int warte : {60, 600}) {
        Welt y = kampf(2, Stufe::Mittel, 5, platz);
        for (auto& g : y.ge) g.lebt = false;
        y.spiel = {}, y.spiel.art = SA::Laterne, y.spiel.t = 1, y.nb = Nebellampe{}, y.nb.ort = y.feldMitte(), y.spiel.runde = 3;
        y.sp[0].pos = y.feldMitte(), y.sp[1].pos = y.feldMitte() + V2{0, 6};
        int fertig = 0, muhme = 0;
        for (int t = 0; t < warte + 60; t++) {
            e = {}, e[0].hilf = t == warte;
            y.tick(e);
            fertig += zaehl(y, EA::NbFertig);
            for (auto& q : y.ereignisse) muhme += q.art == EA::NbKommt && q.wert > .5f;
        }
        PRUEFE(!fertig && muhme == 1, "nach dem Neustart kommt die Muhme (fertig %d, Muhme %d)", fertig, muhme);
    }
}
static void messen(int runden, int nur) {
    size_t platz = 0;
    while (plan.kampf[platz].spiel != SA::Laterne) platz++;
    for (int st = 0; st < STUFEN; st++)
        for (int n = 1; n <= 4 && (nur < 0 || st == nur); n++)
            for (float k : {.35f, .7f, 1.f}) {
                int gut = 0, sek = 0, buh = 0, neust = 0;
                for (int r = 0; r < runden; r++) {
                    Welt x = neu(n, Stufe(st), uint32_t(r * 13 + 5));
                    stelle(x, plan.kampf[platz].f.a + V2{-3, 9});
                    for (auto& p : x.sp) p.computer = p.aktiv;
                    int t = 0;
                    for (; t < 60 * 60 * 6; t++) {
                        E4 e;
                        for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, k);
                        x.tick(e);
                        buh += zaehl(x, EA::NbBuh), neust += zaehl(x, EA::Neustart);
                        if (zaehl(x, EA::NbFertig)) {
                            gut++;
                            break;
                        }
                    }
                    sek += t / 60;
                }
                printf("Laterne Stufe %d, %d Spieler, Können %.2f: %d/%d, %d s, %.1f Buh, %.1f neue Versuche\n", st, n, k, gut, runden, sek / runden, float(buh) / runden, float(neust) / runden);
                if (n > 1 && k > .5f && st < 3) PRUEFE(gut == runden, "die Laterne ist zu schaffen");
            }
}
int main(int n, char** a) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("8-2");
    if (n > 1 && !strcmp(a[1], "messen")) messen(n > 2 ? atoi(a[2]) : 6, n > 3 ? atoi(a[3]) : -1);
    else irrlichter(), schlange(), laterne(), messen(2, -1);
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
