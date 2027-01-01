// Härtetest für die Level. Aufruf: zufall [Runden] [Level]   ohne zweite Angabe alle nacheinander
// 1. Wilde Spieler: vier Minuten zufälliges Laufen, Drücken und Trödeln. Danach muss das Level noch zu schaffen sein.
// 2. Sammler: ein Spieler sucht alles ab. Alle drei Ziele und beide Truhen müssen erreichbar sein.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <queue>
#include <sstream>
#include <thread>
#include "../src/sim/sim.h"
using namespace sim;
static Werte w;
static LevelPlan plan;
static std::vector<std::vector<char>> vorher;  // je Kampfplatz: wohin man kommt, ohne ihn zu durchqueren
static std::atomic<int> fehler{0};
static std::mutex aus;
static std::map<std::string, int> arten;
static void melde(const char* was, int runde, const Welt& x) {
    std::lock_guard<std::mutex> s(aus);
    fehler++;
    if (arten[was]++ > 3) return;
    printf("FEHLER Runde %d, Takt %d: %s (Kampf %d, geschafft %d, Weg %d)", runde, x.takt, was, x.kampf, x.kampfZahl,
           x.wegNr);
    for (auto& p : x.sp)
        if (p.aktiv) printf("  %.1f/%.1f %s", p.pos.x, p.pos.z, p.z == SZ::Blase ? "Blase" : "");
    puts("");
}
constexpr int RB = 1400, RH = 260;  // Raster von einem halben Meter
static int raster(V2 p) {
    return std::clamp(int((p.z + 38) * 2 + .5f), 0, RH - 1) * RB + std::clamp(int((p.x + 12) * 2 + .5f), 0, RB - 1);
}
static V2 mitte(int k) { return V2{(k % RB) * .5f - 12, (k / RB) * .5f - 38}; }
static void fluten() {
    vorher.clear();
    for (auto& k : plan.kampf) {
        std::vector<char> da(RB * RH, 0);
        std::queue<int> q;
        q.push(raster(plan.start));
        da[q.front()] = 1;
        if (!plan.portale.empty())  // hinter jedem Portal geht es auf einer eigenen Insel weiter
            for (auto& j : plan.kampf) {
                if (&j == &k) break;
                q.push(raster(j.f.mitte())), da[q.back()] = 1;
            }
        while (!q.empty()) {
            int a = q.front();
            q.pop();
            for (auto& s : plan.treibsand)  // unter dem Sand hindurch
                if (s.partner >= 0 && laenge(s.pos - mitte(a)) < .6f)
                    if (const V2 o = plan.treibsand[size_t(s.partner)].pos; !da[raster(o)] && !k.f.drin(o, 1)) da[raster(o)] = 1, q.push(raster(o));
            for (int d : {1, -1, RB, -RB}) {
                int m = a + d;
                if (m < 0 || m >= RB * RH || da[m] || std::abs(m % RB - a % RB) > 1) continue;
                V2 o = mitte(m);
                bool frei = std::any_of(plan.boden.begin(), plan.boden.end(), [&](auto& f) { return f.drin(o, -.3f); });
                if (!frei || k.f.drin(o, 1)) continue;
                da[m] = 1;
                q.push(m);
            }
        }
        vorher.push_back(da);
    }
}
// Was immer stimmen muss, egal was die Spieler anstellen
static const char* pruefe(const Welt& x, const Welt& vor) {
    for (int i = 0; i < 4; i++) {
        auto& p = x.sp[i];
        if (!p.aktiv) continue;
        if (!std::isfinite(p.pos.x + p.pos.z + p.blick.x + p.blick.z + p.schub.x + p.rettung)) return "Zahl kaputt";
        if (x.amArm(i)) {  // Granits Arm führt über den Rand hinaus. Dort muss er wirklich auf dem Arm sein
            if (x.granit.auf[size_t(i)] > 0 && laenge(p.pos - x.grAufArm(x.granit.auf[size_t(i)])) > 2.2f) return "Held schwebt neben Granits Arm";
        } else if (!x.begehbar(p.pos, -.02f) && x.wurfHoch(i) <= 0 && !x.fort(i)) return "Held steht nicht auf dem Weg";  // wer weg ist, wandert unsichtbar zum Ort, an dem er auftaucht
        if (p.leben < 0 || p.leben > p.maxLeben) return "Leben falsch";
        if (p.leben == 0 && p.z != SZ::Blase) return "ohne Leben, aber keine Blase";
        if (p.energie < 0 || p.energie > 100) return "Energie falsch";
        if (std::fabs(laenge(p.blick) - 1) > .02f) return "Blickrichtung falsch";
        if (!x.wahlZeit &&
            laenge(p.pos - vor.sp[i].pos) > 1.2f) {  // Sprünge nur, wenn das Spiel jemanden holt oder teleportiert
            bool ok = x.roll.klebt[i] > 0 || vor.roll.klebt[i] > 0;  // steckt in der Schneekugel
            ok |= x.fort(i) || vor.fort(i);                          // nicht zu sehen: Er taucht gleich woanders blinkend auf
            ok |= x.bruecke.flut > 0;                                // die Flut spült ihn ans Ufer zurück
            // die anderen ziehen ihn an einem Hindernis vorbei
            ok |= (p.schiebt > 0 || vor.sp[i].schiebt > 0) && laenge(p.pos - vor.sp[i].pos) < 2.8f;
            ok |= x.taLaeuft() && x.tauchen.fertig == TA_HOCH;  // alle steigen wieder aus dem Wasser
            ok |= x.spiel.art == SA::Talfahrt && (x.spiel.t <= 3 || vor.fahrt.umgekippt);  // steigt ein oder sitzt nach dem Umkippen wieder auf
            ok |= (p.saust > 0 || vor.sp[i].saust > 0) && laenge(p.pos - vor.sp[i].pos) < 1.7f;  // Luftsprint an einer Kante, die ihn dazu noch hinausschiebt
            ok |= x.schiff.fertig >= SF_LAND && vor.schiff.fertig < SF_LAND;    // alle gehen von Bord
            ok |= x.loren.fertig >= LR_LAND && vor.loren.fertig < LR_LAND;
            ok |= (x.teppich.fertig >= TP_LAND && vor.teppich.fertig < TP_LAND) || x.tpLaeuft();  // sitzt auf dem Teppich, hängt an der Franse oder steigt ab
            ok |= x.gkLaeuft() || vor.gkLaeuft();
            ok |= x.buLaeuft() || vor.buLaeuft();  // von der Seite gesehen gelten andere Orte
            ok |= x.fmLaeuft() && x.spiel.t <= 3;  // steigt auf seinen Frosch
            ok |= x.pjLaeuft() && x.spiel.t <= 3;  // steigt auf sein Pferd
            ok |= p.sinkt || vor.sp[i].sinkt;                                                // unter dem Treibsand unterwegs
            ok |= x.fracht.wer == i || vor.fracht.wer == i;  // steigt in die Lore oder heraus
            ok |= x.wurfHoch(i) > 0 || vor.wurfHoch(i) > 0;  // wird hochgehoben und geworfen
            ok |= x.esFliegt(i) || vor.esFliegt(i);  // der Moorkrake wirft ihn aufs Dach
            for (auto& e : x.ereignisse)  // wer beim Ende noch über dem Wasser hüpft, landet am Ufer
                ok |= e.art == EA::PlatzFrei && x.plan.kampf[size_t(std::max(0, int(e.wert)))].spiel == SA::Planken;
            for (auto& e : x.ereignisse)
                ok |= e.art == EA::KzHinein || e.art == EA::KzRuht || e.art == EA::Portal || e.art == EA::FuNochmal || e.art == EA::Geholt || e.art == EA::Teleport || e.art == EA::Neustart || e.art == EA::Platz || e.art == EA::GaRunde || e.art == EA::GaErwischt || e.art == EA::FlNochmal ||
                      e.art == EA::SchlKugel || e.art == EA::SchlRaus;
            ok |= x.spiel.art == SA::Hof && x.spiel.t == 0;  // steht einer auf einem Bauplatz, schiebt ihn der Start daneben
            if (!ok) {
                printf("  Held %d von %.1f/%.1f nach %.1f/%.1f, Zustand %d vorher %d, schiebt %.2f, Höhe %.1f\n", i, vor.sp[i].pos.x,
                       vor.sp[i].pos.z, p.pos.x, p.pos.z, int(p.z), int(vor.sp[i].z), float(p.schiebt), p.y);
                printf("  Spiel %d, Takt darin %d\n", int(x.spiel.art), x.spiel.t);
                for (int k = 0; k < 4; k++) printf("  %d: %.2f/%.2f z%d y%.2f saust%d schub %.1f/%.1f last%d\n", k, vor.sp[k].pos.x, vor.sp[k].pos.z, int(vor.sp[k].z), vor.sp[k].y, vor.sp[k].saust, vor.sp[k].schub.x, vor.sp[k].schub.z, vor.sp[k].last);
                for (auto& e : x.ereignisse) printf(" %d", int(e.art));
                puts("");
                return "Held springt ohne Grund";
            }
        }
        if (x.kampf < 0 && vor.kampf < 0 && x.plan.blatt.empty() && x.plan.treibsand.empty() && !x.hopser.fliegt[size_t(i)] && !vor.hopser.fliegt[size_t(i)] && x.fremd(vor.sp[i].pos, p.pos)) {
            bool bei = false;  // zu den anderen geholt
            for (int k = 0; k < 4; k++) bei |= k != i && x.sp[k].aktiv && laenge(x.sp[k].pos - p.pos) < 4;
            if (!bei) return "In einen fremden Gang geraten";
        }
        if (x.kampf < 0 && !x.hopser.fliegt[size_t(i)] && x.kampfZahl < int(x.plan.kampf.size()) && !x.plan.kampf[x.kampfZahl].f.drin(p.pos, -2.5f) &&
            !vorher[x.kampfZahl][raster(p.pos)])
            return "Kampfplatz übersprungen";
        for (int k = 0; k < i; k++)
            // Nach einem Kampf in zwei Ecken des Platzes dürfen sie noch weiter weg stehen, nur nicht noch weiter gehen
            if (x.sp[k].aktiv && x.kampf < 0 && vor.kampf < 0 && !x.gewonnen && !x.fort(i) && !x.fort(k) &&  // wer weg ist, ist gerade erst unterwegs
                ((std::fabs(x.sp[k].pos.x - p.pos.x) > WEITE_X + 3 &&
                  std::fabs(x.sp[k].pos.x - p.pos.x) > std::fabs(vor.sp[k].pos.x - vor.sp[i].pos.x) + .02f) ||
                 (std::fabs(x.sp[k].pos.z - p.pos.z) > x.weiteZ() + 3 &&
                  std::fabs(x.sp[k].pos.z - p.pos.z) > std::fabs(vor.sp[k].pos.z - vor.sp[i].pos.z) + .02f)))
                return "Gruppe zu weit auseinander";
        if (x.kampf >= 0 && !x.amArm(i) && !x.fort(i) && !x.plan.kampf[x.kampf].f.drin(p.pos, -.3f)) return "Held außerhalb des Kampfplatzes";
    }
    for (auto& g : x.ge) {
        if (!g.lebt) continue;
        if (!std::isfinite(g.pos.x + g.pos.z)) return "Gegner: Zahl kaputt";
        if (g.art == Art::Teil && (!x.bossKampf() || x.boss.leben <= 0 || x.boss.leben > x.boss.maxLeben))
            return "Boss: Leben falsch";
        if (g.leben <= 0 || g.leben > g.maxLeben) return "Gegner: Leben falsch";
        if (!steht(g.art) && !g.kommt && g.z != GZ::Schlaeft && x.kampf >= 0 &&
            !(g.art == Art::Teil && x.boss.heu && x.boss.luft) && !x.plan.kampf[x.kampf].f.drin(g.pos, -1.6f))
            return printf("  Gegner %d bei %.1f/%.1f, Zustand %d seit %d, Schub %.1f/%.1f\n", int(g.art), double(g.pos.x), double(g.pos.z), int(g.z), g.t, double(g.schub.x), double(g.schub.z)), "Gegner außerhalb";
        bool lauert = std::any_of(x.dinge.begin(), x.dinge.end(),
                                  [](auto& d) { return (d.art == DA::Busch || d.art == DA::Schlaefer || d.art == DA::Oase) && d.fertig; });
        if (!steht(g.art) && g.art != Art::Wurzel && x.kampf < 0 && !lauert) return "Gegner ohne Kampf";
    }
    if (x.gesammelt > x.zuSammeln || x.gesammelt < vor.gesammelt || x.kampfZahl < vor.kampfZahl || x.wegNr < vor.wegNr)
        return "Fortschritt läuft rückwärts";
    if (x.karren.da) {
        int traegt = 0;
        for (auto& g : x.ge) traegt += g.lebt && g.dieb == 2;
        if (x.karren.kuchen < 0 || x.karren.kuchen + traegt > KUCHEN) return "Kuchen falsch gezählt";
        if (x.karren.nr < vor.karren.nr ||
            (laenge(x.karren.pos - vor.karren.pos) > (x.spiel.art == SA::Talfahrt ? .4f : .1f) &&
             x.versuche == vor.versuche))
            return "Karren springt";
        if (x.kampf < 0 && !x.begehbar(x.karren.pos, .3f)) return "Karren neben dem Weg";
    }
    for (int i = 0; i < 4; i++) {
        const int l = x.sp[i].last;
        if (l < 0) continue;
        if (l >= int(x.dinge.size()) || x.dinge[l].art != DA::Bruch || !x.dinge[l].fertig) return "Trägt etwas Falsches";
        for (int j = 0; j < i; j++)
            if (x.sp[j].last == l) return "Zwei tragen dasselbe";
        if (x.sp[i].z == SZ::Blase) return "Trägt etwas in der Blase";
    }
    int an = 0;
    for (size_t k = 0; k < x.dinge.size(); k++) {
        if (k >= vor.dinge.size() || (x.dinge[k].art == DA::Bruch && (x.dinge[k].nr == int(BR::Sandball) || x.dinge[k].nr == int(BR::Melone) || x.dinge[k].nr >= int(BR::Knallfass)))) continue;  // Sandbälle kommen immer neu, Melonen wachsen nach, Fässer rollen herein
        auto &d = x.dinge[k], &v = vor.dinge[k];
        if (d.auf < 0 || d.auf > 1.2f) return "Balken falsch";
        bool trug = false;  // heil wieder abgestellt
        for (int i = 0; i < 4; i++) trug |= vor.sp[i].last == int(k) && x.sp[i].last < 0;
        if (v.fertig && !d.fertig && !trug && (d.art != DA::Laterne || d.platz < 0)) return "Erledigtes ist wieder offen";
        an += d.art == DA::Laterne && d.platz >= 0 && d.platz < x.kampfZahl && !d.fertig && x.gilt(d);
    }
    if (an && x.spielerzahl() == vor.spielerzahl()) return "Platz geschafft, aber Laterne aus";
    if (vor.note && !x.note) return "Notenblatt verloren";
    for (auto& p : x.sp)
        for (int k = 0; k < ITEMS; k++)
            if (p.tasche[k] < 0 || p.tasche[k] > ITEM_VOLL[k] || (p.computer && !x.taschen && p.tasche[k])) return "Rucksack falsch gezählt";
    if (std::count_if(x.ereignisse.begin(), x.ereignisse.end(), [](auto& q) { return q.art != EA::Zahl; }) > 160) return "zu viele Ereignisse in einem Takt";
    return nullptr;
}
struct Zahlen {
    std::atomic<int> runden{0}, blasen{0}, neustarts{0}, truhen{0}, noten{0}, geholt{0}, takte{0}, alles{0}, kuchen{0};
    std::atomic<int> laengste{0};
};
static Zahlen za;
static void wild(int r) {
    Welt x;
    uint32_t s = 7919u * (r + 1);
    auto z = [&](int n) { return s = s * 1664525u + 1013904223u, int((s >> 10) % n); };
    int n = 1 + r % 4;
    if (n < 3 && plan.wolke) n = 3;
    if (n < 2 && plan.zuZweit()) n = 2;  // ab Level 31 ist im Spiel immer ein Computerfreund dabei
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[i] = z(HELDEN);
    x.starteLevel(w, plan, plan.wolke ? Stufe::Hardcore : Stufe(r / 4 % STUFEN), h, s);
    if (r % 3)  // sonst meint das Spiel, es wären nur Menschen da
        for (int i = 1; i < n; i++) x.sp[i].computer = z(2);
    x.taschen = r / 4 % 2;  // jede zweite Runde mit Rucksack
    if (r % 2 && !plan.arena)  // und jede zweite mit dem, was die Helden bis hier gelernt haben
        x.lerne(lernZahl(plan.nummer));
    int art[4] = {}, rest[4] = {};
    V2 weg[4];
    Welt vor = x;
    const int WILD = TAKT * (60 + z(180)), ENDE = WILD + TAKT * 60 * (plan.arena ? 90 : plan.zuZweit() ? 35 : 20);  // die großen Level ab 31 brauchen zu zweit auf Schwer schon mal 17 Minuten
    while (!x.gewonnen && !x.verloren && x.takt < ENDE) {
        std::array<Eingabe, 4> e;
        for (int i = 0; i < n; i++) {
            if (x.takt > WILD) {
                x.sp[i].computer = true;
                e[i] = computerspieler(x, i, .6f);
                continue;
            }
            if (--rest[i] <= 0) {
                art[i] = z(10), rest[i] = 20 + z(260);
                float a = z(628) * .01f;
                weg[i] = V2{sinf(a), cosf(a)} * (z(4) ? 1.f : .5f);
            }
            auto& q = e[i];
            if (art[i] < 4) q = computerspieler(x, i, .1f * z(10));  // meist halbwegs vernünftig, damit es vorwärtsgeht
            if (art[i] >= 4 && art[i] < 9) q.weg = weg[i];
            if (art[i] == 5 || art[i] == 8)
                q.angriff = z(3) == 0, q.sprung = z(6) == 0, q.abwehr = z(9) == 0, q.spezial = z(11) == 0,
                q.hoch = z(5) == 0, q.hilf = z(8) == 0;
            if (art[i] == 6) q.sprung = true;                       // rennen
            if (art[i] == 7) q.angriff = true, q.fix = z(30) == 0;  // aufladen und halten
            if (art[i] == 8) q.kreuz = z(5) - 1, q.naechster = z(7) == 0, q.ok = z(4) == 0;
            // art 9: steht nur herum
            if (x.taschen && z(90) == 0) x.itemGeben(i, It(z(ITEMS)));
            if (z(120) == 0) q.kreuz = 1 + 2 * z(2);
            q.item = z(80) == 0, q.stick = !q.item && x.takt / 40 % 7 == i;
        }
        if (std::getenv("SPUR") && x.takt > ENDE - 240 && x.takt % 30 == 0)
            for (int i = 0; i < n; i++) fprintf(stderr, "  r%d %d: Held %d %.1f %.1f will %.2f %.2f A%d Y%d R%d wegNr %d ziel %d zieht %d\n", r, x.takt, i, double(x.sp[i].pos.x), double(x.sp[i].pos.z), double(e[i].weg.x), double(e[i].weg.z), e[i].angriff, e[i].hilf || e[i].sprung, e[i].renn, x.wegNr, int(x.sp[i].z), x.sp[i].zieht);
        vor = x;
        x.tick(e);
        if (auto f = pruefe(x, vor)) return melde(f, r, x);
        for (auto& q : x.ereignisse) {
            za.blasen += q.art == EA::Blase;
            za.neustarts += q.art == EA::Neustart;
            za.truhen += q.art == EA::Truhe;
            za.geholt += q.art == EA::Geholt;
        }
    }
    za.noten += x.note;
    za.takte += x.takt / TAKT;
    int nach = x.takt - WILD;
    for (int alt = za.laengste; nach > alt && !za.laengste.compare_exchange_weak(alt, nach);) {
    }
    if (!x.gewonnen && !x.verloren && x.stufe == Stufe::Schwer && x.versuche >= 6 && plan.zuZweit() && x.kampf >= 0 && plan.kampf[size_t(x.kampf)].boss != BA::Keiner) {
        printf("  Runde %d: am Boss auf Schwer %d-mal verloren, das ist kein Hänger\n", r, x.versuche);
        return;
    }
    if (!x.gewonnen && !x.verloren) {
        melde("Level lässt sich nicht mehr beenden", r, x);
        std::lock_guard<std::mutex> s(aus);
        for (auto& g : x.ge)
            if (g.lebt && !steht(g.art)) printf("    Art %d bei %.1f/%.1f Zustand %d zahl %d Leben %d Frist %d\n", int(g.art), g.pos.x, g.pos.z, int(g.z), g.zahl, g.leben, g.frist);
        for (auto& d : x.dinge)
            if (d.art == DA::Bruch && !d.fertig && x.kampf >= 0 && x.plan.kampf[size_t(x.kampf)].f.drin(d.pos)) printf("    liegt da: %d bei %.1f/%.1f\n", d.nr, d.pos.x, d.pos.z);
        for (auto& p : x.sp)
            if (p.aktiv) printf("    Held %d z %d last %d fest %d stein %d kraft %d\n", int(p.held), int(p.z), p.last, p.fest, p.stein, int(p.kraft));
    }
}
// Kürzester Weg auf einem Raster von einem halben Meter
static bool frei(const Welt& x, V2 p, bool trocken = false) {  // begehbar, und kein Orgelgehäuse oder riesiges Gedeck im Weg
    if (x.kampf < 0)  // eine zugewehte Gasse bei den Irrlichtern
        for (size_t g = 0; g < x.irr.size(); g++)
            if (const int l = x.irrGasse(g, p); l >= 0 && !x.irr[g].geloest && x.irr[g].aus[size_t(l)]) return false;
    for (auto& k : x.plan.kampf)
        if (k.spiel == SA::Orgel && std::fabs(p.x - k.f.a.x - 33.5f) < 1.7f && std::fabs(p.z - k.f.mitte().z) > 1.2f) return false;
    for (auto& k : x.plan.kampf) {  // Flucht und Loren kann man nur spielen, nicht hindurchlaufen
        if (k.spiel == SA::Flucht && k.f.drin(p, 0) && p.x > k.f.a.x + FU_AB + .4f && p.x < k.f.a.x + FU_AB + FU_RUNDEN * FU_RUNDE + .6f) return false;
        if (k.spiel == SA::Eimer && k.f.drin(p, 0) && std::fabs(p.z - k.f.mitte().z) > EI_STEG - .5f)
            for (auto [a, b] : {std::pair{EI_G1, EI_G1 + EI_GRABEN}, {EI_G2, EI_G2 + EI_GRABEN}, {EI_STROM, EI_STROM + eiBreit(3)}})
                if (p.x > k.f.a.x + a - .5f && p.x < k.f.a.x + b + .5f) return false;
        if (k.spiel == SA::Loren && k.f.drin(p, 0) && p.x > k.f.a.x + LR_UFER - .8f && p.x < k.f.b.x - LR_UFER + .8f) return false;
    }
    if (trocken && x.imTeich(p)) return false;
    V2 q = p;
    x.fwRand(q, .5f), x.zgRand(q, .5f), x.drRand(q, .5f), x.dfRand(q, .5f);
    if (laenge(q - p) > .01f) return false;
    for (auto& g : x.plan.gedeck)
        if (laenge(p - g.pos) < 1.55f * g.groesse + .5f) return false;
    return x.begehbar(p, .3f);
}
static V2 richtung(const Welt& x, V2 von, V2 nach, bool herum = true) {  // herum: nicht gegen die Trommelpodeste laufen
    static thread_local std::vector<int> her;
    const int B = RB, H = RH;
    auto nr = raster;
    auto ort = mitte;
    her.assign(B * H, -1);
    std::queue<int> q;
    int a = nr(nach), z = nr(von);
    her[a] = a;
    q.push(a);
    while (!q.empty() && her[z] < 0) {
        int k = q.front();
        q.pop();
        for (int d : {1, -1, B, -B, B + 1, B - 1, -B + 1, -B - 1}) {
            int m = k + d;
            if (m < 0 || m >= B * H || her[m] >= 0 || std::abs(m % B - k % B) > 1) continue;
            if (!frei(x, ort(m), herum) && m != z) continue;
            if (herum && m != z && std::any_of(x.dinge.begin(), x.dinge.end(), [&](auto& d) { return d.art == DA::Podest && laenge(d.pos - ort(m)) < 1.6f; })) continue;
            her[m] = k;
            q.push(m);
        }
        for (auto& s : x.plan.treibsand)  // durch den Treibsand auf eine Insel
            if (const int m = nr(s.pos); s.partner >= 0 && nr(x.plan.treibsand[size_t(s.partner)].pos) == k && her[m] < 0) her[m] = k, q.push(m);
    }
    if (her[z] < 0) return herum ? richtung(x, von, nach, false) : V2{};
    int k = z;
    for (int i = 0; i < 3 && k != a; i++) {
        if (laenge(ort(her[k]) - ort(k)) > 2) return laenge(ort(k) - von) < .6f ? V2{} : norm(ort(k) - von);  // hier hineinsinken
        k = her[k];
    }
    return norm((k == a ? nach : ort(k)) - von);
}
// So viele Rasterschritte ist jeder Punkt entfernt, -1 = nicht erreichbar
static std::vector<int> schritte(const Welt& x, V2 von) {
    std::vector<int> weit(RB * RH, -1);
    std::queue<int> q;
    q.push(raster(von));
    weit[q.front()] = 0;
    while (!q.empty()) {
        int k = q.front();
        q.pop();
        for (int d : {1, -1, RB, -RB}) {
            int m = k + d;
            if (m < 0 || m >= RB * RH || weit[m] >= 0 || std::abs(m % RB - k % RB) > 1) continue;
            if (!frei(x, mitte(m))) continue;
            if (std::any_of(x.dinge.begin(), x.dinge.end(), [&](auto& d) {  // um Felsen herum
                    return (d.art == DA::Eisfels || d.art == DA::Schneehaufen || d.art == DA::Podest) &&
                           laenge(d.pos - mitte(m)) < 1.6f;
                }))
                continue;
            weit[m] = weit[k] + 1;
            q.push(m);
        }
        for (auto& s : x.plan.treibsand)
            if (raster(s.pos) == k && s.partner >= 0)
                if (const int m = raster(x.plan.treibsand[size_t(s.partner)].pos); weit[m] < 0) weit[m] = weit[k] + 12, q.push(m);
    }
    return weit;
}
static void sammler(int r) {
    Welt x;
    int n = 1 + r % 4;
    if (n < 3 && plan.wolke) n = 3;
    if (n < 2 && plan.zuZweit()) n = 2;  // ab Level 31 ist im Spiel immer ein Computerfreund dabei
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[i] = (r / 4 + i) % HELDEN;
    x.starteLevel(w, plan, Stufe(r / 12 % 3), h, 31u * r + 5);
    x.lerne(lernZahl(plan.nummer));
    for (int i = 1; i < n; i++) x.sp[i].computer = true;
    int truhen = 0, gibAuf = 0, letztes = -1, ziel = -1, naechst = 1 << 30;
    while (!x.gewonnen && x.takt < TAKT * 60 * (plan.arena ? 90 : 20)) {
        if (plan.wolke) x.federn = std::max(x.federn, 3);  // hier zählt, ob alles zu finden ist, nicht wie gut er kämpft
        if (std::getenv("SPUR") && x.takt % 3600 == 0) fprintf(stderr, "  %s r%d Minute %d: Ziel %d, Kampf %d/%d, Held %.1f %.1f, %ld s\n", plan.nummer.c_str(), r, x.takt / 3600, ziel, x.kampf, x.kampfZahl, double(x.sp[0].pos.x), double(x.sp[0].pos.z), long(std::clock() / CLOCKS_PER_SEC));
        std::array<Eingabe, 4> e;
        bool wurf = false;  // an der Schlucht wirft er mit
        for (size_t k = 0; k < x.zwei.size(); k++) wurf |= ziel < 0 && (plan.zwei[k].art == 2 || plan.zwei[k].art == 4) && !x.zwei[k].offen && laenge(x.sp[0].pos - plan.zwei[k].griff[0]) < 9;
        bool riese = false;  // auf dem Riesenpilz hüpft er mit den anderen im Takt
        for (size_t k = 0; k < x.zwei.size(); k++) riese |= plan.zwei[k].art == 6 && !x.zwei[k].offen && laenge(x.sp[0].pos - plan.zwei[k].griff[0]) < 12 && (ziel < 0 || x.dinge[size_t(ziel)].pos.x > plan.zwei[k].ort.x);
        for (size_t k = 0; k < x.zwei.size(); k++)  // auf der Wolkenwaage und in der Blitzkette ist er der Dritte
            riese |= plan.zwei[k].art >= 9 && !x.zwei[k].offen && x.sp[0].pos.x > plan.zwei[k].griff[0].x - 7 && x.sp[0].pos.x < plan.zwei[k].ort.x && (ziel < 0 || x.dinge[size_t(ziel)].pos.x > plan.zwei[k].ort.x);
        wurf |= riese;
        x.sp[0].computer = x.kampf >= 0 || wurf;  // im Kampf und im Minispiel ist er ein Freund wie die anderen, sonst warten sie auf den Menschen
        for (int i = 0; i < n; i++) e[i] = computerspieler(x, i, .8f);
        auto& p = x.sp[0];
        if (x.kampf < 0 && !riese && !x.wahlZeit && p.z != SZ::Blase && !x.gegnerBei(p.pos, 7)) {
            if (ziel < 0 || x.dinge[ziel].fertig || x.takt % 60 == 0) {  // das nächste Ding, zu Fuß gemessen
                ziel = -1;
                auto weit = schritte(x, p.pos);
                int kurz = 1 << 30;
                for (size_t k = 0; k < x.dinge.size(); k++) {
                    auto& d = x.dinge[k];
                    if (d.fertig ||
                        (!(d.art == DA::Laterne && d.platz < 0) && d.art != DA::Haufen && d.art != DA::Baum &&
                         d.art != DA::Muetze && d.art != DA::Flocke && d.art != DA::Truhe && d.art != DA::Goldtruhe &&
                         d.art != DA::Klangkiste && d.art != DA::Blume && d.art != DA::Wimpel &&
                         d.art != DA::Bewohner && d.art != DA::Brett && d.art != DA::Wurzel &&
                         !(d.art == DA::Gloeckchen && x.kampfZahl > x.licht.platz)))
                        continue;
                    if (!x.beimKarren(d.pos)) continue;  // mitnehmen, wenn der Karren vorbeikommt
                    int a = weit[raster(d.pos)];
                    if (a >= 0 && a < kurz) kurz = a, ziel = int(k);
                }
                if (ziel != letztes) naechst = 1 << 30;
                if (ziel >= 0 && kurz < naechst) naechst = kurz, gibAuf = 0;  // er kommt voran, auch wenn der Weg lang ist
            }
            float nah = ziel >= 0 ? laenge(x.dinge[ziel].pos - p.pos) : 0;
            if (ziel >= 0) {
                auto& d = x.dinge[ziel];
                Eingabe q;
                gibAuf = ziel == letztes ? gibAuf + 1 : 0, letztes = ziel;
                if (gibAuf > TAKT * 60) return melde(("kommt nicht an: Ding " + std::to_string(ziel)).c_str(), r, x);
                const bool holen = d.art == DA::Blume || d.art == DA::Wimpel || d.art == DA::Bewohner ||
                                   d.art == DA::Muetze || d.art == DA::Flocke || d.art == DA::Brett ||
                                   d.art == DA::Wurzel || d.art == DA::Gloeckchen;
                bool truhe = d.art != DA::Haufen && d.art != DA::Baum;
                if (nah > 1.5f || holen)
                    q.weg = gibAuf % (TAKT * 8) > TAKT * 6 ? norm(d.pos - p.pos) : richtung(x, p.pos, d.pos);  // hängt er fest, geradewegs hin
                else if (truhe)
                    q.sprung = gibAuf % 200 > 3;  // zwischendurch loslassen, falls er beim ersten Druck gerade noch zuschlug
                else
                    q.weg = norm(d.pos - p.pos) * .4f, q.angriff = x.takt % 20 < 4;
                if (!truhe && !holen && (h[0] == 1 || h[0] == 2) && nah < 6 && x.gerade(p.pos, d.pos))
                    q.weg = norm(d.pos - p.pos) * (nah > 3 ? .5f : .3f), q.angriff = x.takt % 20 < 4;
                if (Eingabe t; x.teichWeg(0, d.pos, t)) q = t;  // von Blatt zu Blatt hinüber
                for (auto& b : x.dinge)  // ein Krug steht im Weg: zerschlagen, wie es jeder tun würde
                    if (b.art == DA::Bruch && b.wer >= 0 && !b.fertig && laenge(b.pos - p.pos) < 1.5f &&
                        laenge(q.weg) > .3f && punkt(norm(q.weg), norm(b.pos - p.pos)) > .5f)
                        q.weg = norm(b.pos - p.pos) * .4f, q.angriff = x.takt % 12 < 4;
                e[0] = q;
            }
            if (ziel >= 0 && x.karren.da)  // solange einer sucht, schieben die anderen den Karren nicht davon
                for (int i = 1; i < n; i++)
                    if (!x.gegnerBei(x.sp[i].pos, 7) && laenge(x.sp[i].pos - x.karren.pos) < 4) e[i] = Eingabe{};
        }
        Welt vor = x;
        x.tick(e);
        if (auto f = pruefe(x, vor)) return melde(f, r, x);
        if (plan.arena && x.verloren) return void(za.alles++);  // allein darf man hier auch verlieren
        for (auto& q : x.ereignisse) truhen += q.art == EA::Truhe;
        for (auto& q : x.ereignisse)
            if (q.art == EA::IrrFalsch) gibAuf = 0;  // er rät nur, auf Schwer wird jedes Mal neu gewürfelt: daneben ist nicht festgehangen
    }
    auto z = x.ziele();
    if (!z[0] && x.stufe == Stufe::Schwer && x.versuche >= 6 && plan.zuZweit() && x.kampf >= 0 && plan.kampf[size_t(x.kampf)].boss != BA::Keiner) {
        printf("  Runde %d: am Boss auf Schwer %d-mal verloren, das ist kein Hänger\n", r, x.versuche);  // zwei Computerspieler ab Level 31: es darf schwer sein
        return;
    }
    if (!z[0]) {
        printf("  Stufe %d, %d Versuche an diesem Platz, Welle %d\n", int(x.stufe), x.versuche, x.welle);
        for (int i = 0; i < 4; i++) printf("  Held %d: aktiv %d Zustand %d t %d fest %d Leben %d last %d hoch %.1f\n", i, x.sp[i].aktiv, int(x.sp[i].z), x.sp[i].t, x.sp[i].fest, x.sp[i].leben, x.sp[i].last, x.sp[i].y);
        for (auto& g : x.ge)
            if (g.lebt && !steht(g.art))
                printf("  übrig: Art %d zahl %d t %d/%d Leben %d wahl %d Pause %d bei %.1f/%.1f Zustand %d dieb %d\n", int(g.art), g.zahl, g.t, g.dauer, int(g.leben), x.wahlZeit, x.wellenPause, g.pos.x, g.pos.z, int(g.z),
                       g.dieb);
        if (x.karren.da)
            printf("  Karren %.1f/%.1f steht wegen %d\n", x.karren.pos.x, x.karren.pos.z, int(x.karren.halt));
        return melde("Sammler kommt nicht ins Ziel", r, x);
    }
    if (plan.arena) return void(za.alles++);  // die Arena hat keine Ziele
    if (!z[1]) return melde("Klangkiste nicht bekommen", r, x);
    za.kuchen += x.karren.da ? x.karren.kuchen : 0;
    if (plan.sammeln == DA::Schneehaufen) za.kuchen += x.gesammelt;  // braucht Geschick, hier nur gezählt
    if (!z[2] && !x.karren.da && plan.sammeln != DA::Schneehaufen) {
        std::string offen = "drittes Ziel nicht erreichbar, offen:";
        for (size_t k = 0; k < x.dinge.size(); k++)
            if (x.dinge[k].art == plan.sammeln && !x.dinge[k].fertig) offen += " " + std::to_string(k);
        return melde(offen.c_str(), r, x);
    }
    if (truhen < 2) return melde("nicht alle Truhen geöffnet", r, x);
    za.alles++;
}
static std::string lies(const char* n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static void lauf(const std::string& nr, int runden) {
    for (auto* q : {&za.runden, &za.blasen, &za.neustarts, &za.truhen, &za.noten, &za.geholt, &za.takte, &za.alles,
                    &za.laengste, &za.kuchen})
        *q = 0;
    const int sammel = nr[0] == 'S' ? 0 : std::max(36, runden / 5);  // in den Menüspielen gibt es keine Truhen
    std::atomic<int> zahl{0};
    auto arbeit = [&] {
        for (int r; (r = zahl++) < runden + sammel;) {
            if (const char* nur = std::getenv("NUR"); nur && std::atoi(nur) != r - runden) continue;  // nur diese Sammlerrunde
            r < runden ? wild(r) : sammler(r - runden);
            if (std::getenv("SPUR")) fprintf(stderr, "%s Runde %d fertig nach %ld s Rechenzeit\n", nr.c_str(), r, long(std::clock() / CLOCKS_PER_SEC));
        }
    };
    std::thread t(arbeit);
    arbeit();
    t.join();
    printf(
        "%s: %d wilde Runden, %.0f Spielstunden, %d Blasen, %d Neustarts, %d Truhen, %d-mal Klangkiste, %d-mal "
        "geholt, "
        "längster Rest %.1f min\n",
        nr.c_str(), runden, za.takte / 3600., int(za.blasen), int(za.neustarts), int(za.truhen), int(za.noten),
        int(za.geholt), za.laengste / 3600.);
    printf("Sammler: %d von %d haben alle drei Ziele und beide Truhen. %d Fehler\n", int(za.alles), sammel,
           int(fehler));
    if (plan.sammeln == DA::Schneehaufen) printf("In Schneehaufen: %.1f\n", double(za.kuchen) / sammel);
    if (plan.karren) printf("Kuchen im Ziel: %.1f von %d\n", double(za.kuchen) / sammel, KUCHEN);
}
int main(int c, char** v) {
    int runden = c > 1 ? std::max(1, std::atoi(v[1])) : 100;
    w = Werte::lade(lies("data/werte.json"));
    for (std::string n :
         {"1-1", "1-2", "1-3", "1-4", "1-5", "2-1", "2-2", "2-3", "2-4", "2-5", "3-1", "3-2", "3-3", "3-4", "3-5", "4-1", "4-2", "4-3", "4-4", "4-5", "5-1", "5-2", "5-3", "5-4", "5-5", "6-1", "6-2", "6-3", "6-4", "6-5", "7-1", "7-2", "7-3", "7-4", "7-5", "8-1", "8-2", "8-3", "8-4", "8-5", "9-1", "9-2", "9-3", "9-4", "9-5", "W-1", "W-2", "W-3", "S-1", "S-2", "S-3", "S-4", "S-5", "A"}) {
        if (c > 2 && n != v[2]) continue;
        plan = LevelPlan::lade(lies(("data/level-" + n + ".json").c_str()), "level-" + n + ".json");
        fluten();
        lauf(n, runden);
    }
    for (auto& [was, n] : arten) printf("  %d-mal: %s\n", n, was.c_str());
    return fehler ? 1 : 0;
}
