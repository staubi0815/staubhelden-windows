// Prüfung: Kann eine Gruppe festsitzen, wenn einer oder mehrere gar nichts tun? Aufruf: test_haenger <Teil> [Level]
//   platz   jeder Kampfplatz einzeln, verschieden viele Untätige
//   weg     das ganze Level von vorn, einer spielt, die anderen stehen herum
//   blase   einer tut nichts und steckt spätestens 3 s nach jeder Rettung wieder in der Blase
//   alle    niemand tut etwas, 6 Minuten je Platz: darf nicht abstürzen, soll neu beginnen
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
static Werte w;
static LevelPlan plan;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static const char* SN[] = {"Kampf",    "Tennis", "Billard",   "Katapult", "Talfahrt", "Ritt",     "Krake",
                           "Busch",    "Bruecke", "Schlitten", "Licht",    "Rollen",   "Schlacht", "Glocken",
                           "Fussball", "Wuermchen", "Scheibe", "Kugel",
                           "Kristalle", "Orgel", "Hof", "Armbrust", "Geschwader", "Loecher", "Mauer", "Suppe", "Teller", "Ponyjagd", "Garten", "Planken", "Floss", "Strandgut", "Tauchen", "Spiegel", "Feuer", "Schiff", "Sandburg", "Flucht", "Loren", "Eimer", "Frost", "Feuerwerk", "Zugleich", "Drachenflug", "Jux", "Teppich", "Huetchen", "Kegeln", "Sphinx", "Froschmaul", "Laterne", "Sumo", "Zaehne", "Buddeln", "Gluehkinder", "Pst", "Dorf in Not"};
static std::string name(int k) {
    auto& q = plan.kampf[k];
    std::string s = q.boss != BA::Keiner ? "Boss " + std::to_string(int(q.boss)) : SN[int(q.spiel)];
    if (q.boss == BA::Keiner && q.spiel == SA::Keins) {
        if (q.fahnen) s += " Fahnen";
        if (q.mitTor) s += " Tor";
        for (auto& d : plan.dinge)
            if (d.art == DA::Laterne && d.platz == k) {
                s += " Laternen";
                break;
            }
    }
    return s;
}
// wie main.cpp --platz: kurz vor diesem Kampfplatz anfangen
static void stelle(Welt& x, int k, Stufe st, int n, uint32_t saat) {
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[i] = (i + saat) % HELDEN;
    x.starteLevel(w, plan, st, h, 1000 + saat * 31);
    for (auto& p : x.sp) p.gelernt = p.aktiv, p.wahl = saat % 3;
    x.lerne(lernZahl(x.plan.nummer));
    x.wegNr = plan.wegBis(k);
    const V2 o = x.wegNr > 0 ? plan.weg[size_t(x.wegNr - 1)] : plan.start;
    x.kampfZahl = k;
    for (size_t q = 0; q < x.zwei.size(); q++) x.zwei[q].offen |= plan.wolke && plan.zwei[q].ort.x < o.x + 8;  // die Brücke aus Klaviertasten liegt schon
    if (x.karren.da) x.karren.pos = o, x.karren.nr = x.wegNr;
    for (int i = 0; i < n; i++) x.sp[i].pos = o + V2{0, i * .8f - 1.2f}, x.imFeld(x.sp[i].pos, .5f), x.sicher[size_t(i)] = x.stand[size_t(i)] = x.sp[i].pos;
}
// Der Computerspieler wartet unterwegs auf Nachzügler. Ein Mensch läuft los, deshalb sieht er hier die Untätigen neben sich
static Eingabe vorwaerts(const Welt& x, int i, float k, int faulAb, int faulBis) {
    static Welt c;
    if (x.kampf >= 0 && x.spiel.art == SA::Kristalle) {  // dort warten Computerfreunde auf Menschen, dieser hier soll aber einer sein
        c = x;
        for (int q = 0; q < 4; q++) c.sp[q].computer = q < faulAb || q >= faulBis;
        c.kristalle.t = std::max(c.kristalle.t, 6 * TAKT);
        return computerspieler(c, i, k);
    }
    if (x.kampf >= 0) return computerspieler(x, i, k);
    c = x;
    for (int q = 0; q < 4; q++) {
        c.sp[q].computer = true;
        if (q >= faulAb && q < faulBis && q != i && x.sp[q].z != SZ::Blase) c.sp[q].pos = x.sp[i].pos;  // zu wem in der Blase muss er wirklich hin
    }
    if (plan.moor && plan.uferBei(x.sp[i].pos) < 0)  // auf den Seerosen stünden sie sonst alle mit auf seinem Blatt, und es wäre voll
        for (int q = faulAb; q < faulBis; q++) c.sp[q].aktiv = c.sp[q].aktiv && q == i;
    for (size_t k = 0; k < x.zwei.size(); k++)  // eine Aufgabe für zwei: auf die Untätigen kann er nicht zählen, er fängt allein an und wartet auf das Glühwürmchen
        if (!x.zwei[k].offen && (std::fabs(plan.zwei[k].ort.x - x.sp[i].pos.x) < 16 || (plan.zwei[k].art >= 7 && x.sp[i].pos.x > plan.zwei[k].griff[0].x - 8 && x.sp[i].pos.x < plan.zwei[k].ort.x)))
            for (int q = faulAb; q < faulBis; q++) c.sp[q].aktiv = c.sp[q].aktiv && q == i;
    for (auto& q : plan.seil)  // am Seil genauso
        if (x.sp[i].pos.x > q.f.a.x - 5 && x.sp[i].pos.x < q.f.b.x + 9)
            for (int f = faulAb; f < faulBis; f++) c.sp[f].aktiv = c.sp[f].aktiv && f == i;
    return computerspieler(c, i, k);
}
static bool heil(const Welt& x) {
    for (auto& p : x.sp)
        if (const int nr = int(&p - x.sp.data()); p.aktiv && !x.fort(nr) && x.wurfHoch(nr) <= 0 && !(x.amArm(nr) && (x.granit.fiel[size_t(nr)] > 0 || laenge(p.pos - x.grAufArm(x.granit.auf[size_t(nr)])) < 2.2f)) && (!std::isfinite(p.pos.x + p.pos.z) || !x.begehbar(p.pos, -.05f))) return false;
    return true;
}
int main(int c, char** v) {
    w = Werte::lade(lies("data/werte.json"));
    const std::string teil = c > 1 ? v[1] : "platz", nur = c > 2 ? v[2] : "";
    const int runden = c > 3 ? atoi(v[3]) : 2;
    int schlimm = 0;
    for (std::string nr :
         {"1-1", "1-2", "1-3", "1-4", "1-5", "2-1", "2-2", "2-3", "2-4", "2-5", "3-1", "3-2", "3-3", "3-4", "3-5", "4-1", "4-2", "4-3", "4-4", "4-5", "5-1", "5-2", "5-3", "5-4", "5-5", "6-1", "6-2", "6-3", "6-4", "6-5", "7-1", "7-2", "7-3", "7-4", "7-5", "8-1", "8-2", "8-3", "8-4", "8-5", "9-1", "9-2", "9-3", "9-4", "9-5", "W-1", "W-2", "W-3", "A"}) {
        if (!nur.empty() && nur.find(nr) == std::string::npos) continue;
        plan = LevelPlan::lade(lies("data/level-" + nr + ".json"), nr);
        plan.haerte.fill(1);  // hier geht es ums Feststecken, wie schwer es ist, misst balance
        if (teil == "pfeil") {  // nach jedem Kampf zeigt der Wegweiser nach vorn, auch wenn der Platz viele Wegpunkte lang ist
            for (int k = 0; k < int(plan.kampf.size()); k++) {
                Welt x;
                stelle(x, k, Stufe::Mittel, 2, 3);
                if (x.karren.da) continue;
                int letzter = -1;
                for (int q = x.wegNr; q < (k + 1 < int(plan.kampf.size()) ? plan.wegBis(k + 1) : int(plan.weg.size())); q++)
                    if (plan.kampf[size_t(k)].f.drin(plan.weg[size_t(q)])) letzter = q;
                if (letzter < 0 || letzter + 1 >= int(plan.weg.size())) continue;
                const int war = x.wegNr;
                x.kampfZahl = k + 1, x.atem = 0;
                for (int i = 0; i < 2; i++) x.sp[size_t(i)].pos = plan.weg[size_t(letzter)] + V2{0, float(i)}, x.imFeld(x.sp[size_t(i)].pos, .5f);
                x.tick({});
                const bool gut = x.wegNr > letzter;
                printf("%s K%d %-16s Weg %d -> %d, soll über %d%s\n", nr.c_str(), k + 1, name(k).c_str(), war, x.wegNr, letzter, gut ? "" : "  ZURÜCK");
                schlimm += !gut;
            }
            continue;
        }
        if (teil == "weg") {
            for (int n = plan.wolke ? 3 : 2; n <= 4; n++)
                for (int wer = 0; wer < 2; wer++) {  // der Erste oder der Letzte spielt
                    const int spielt = wer ? n - 1 : 0;
                    Welt x;
                    std::array<int, 4> h{-1, -1, -1, -1};
                    for (int i = 0; i < n; i++) h[i] = (i + wer) % HELDEN;
                    x.starteLevel(w, plan, Stufe::Leicht, h, 77 + n);
                    std::map<int, int> dauer;
                    int geholt = 0, neu = 0;
                    while (!x.gewonnen && x.takt < 60 * 60 * (nr == "A" ? 90 : 25)) {
                        std::array<Eingabe, 4> e;
                        const bool wach = plan.wolke && x.takt > 45 * TAKT;  // über den Wolken braucht es drei: Nach 45 Sekunden geben die Untätigen in der Pause an den Computer ab
                        for (int i = 0; i < n && wach; i++) x.sp[i].computer = i != spielt;
                        for (int i = 0; i < n; i++)
                            if (i == spielt || wach) e[i] = vorwaerts(x, i, .6f, 0, wach ? 0 : 4);
                        if (x.wahlZeit)  // die Auswahl trifft jeder, sonst nur Warten
                            for (int i = 0; i < n; i++) e[i].ok = x.takt % 20 < 3;
                        x.tick(e);
                        if (getenv("SPUR") && x.spiel.art == SA::Bruecke && x.kampf >= 0 && x.takt % 900 == 0) {
                            auto& b = x.bruecke;
                            printf("  %4ds nr%d frist%4d fels%.1f a%.1f b%.1f liegt", x.takt / 60, b.nr, b.frist / 60, b.fels.x,
                                   b.bach[b.nr].a, b.bach[b.nr].b);
                            for (int q : b.bach[b.nr].liegt) printf("%d", q);
                            for (auto& p : x.sp)
                                if (p.aktiv) printf(" (%.1f %.1f z%d s%d)", p.pos.x, p.pos.z, int(p.z), p.stein);
                            puts("");
                        }
                        dauer[x.kampf < 0 ? -1 - x.kampfZahl : x.kampf]++;
                        for (auto& q : x.ereignisse) geholt += q.art == EA::Geholt, neu += q.art == EA::Neustart;
                        if (plan.wolke && x.verloren) {  // alle Federn weg: noch einmal von vorn, wie im Spiel
                            const int t = x.takt;
                            neu += 100, x.starteLevel(w, plan, Stufe::Leicht, h, 77 + n + neu), x.takt = t;
                        }
                        if (x.pech >= 2) x.helfer = true;
                        if (!heil(x)) {
                            printf("  KAPUTT %s Takt %d\n", nr.c_str(), x.takt);
                            break;
                        }
                    }
                    printf("%s n%d spielt %d: %s %.1f min, %d Neustarts, %d geholt |", nr.c_str(), n, spielt,
                           x.gewonnen ? "fertig" : "HÄNGT", x.takt / 3600., neu, geholt);
                    for (auto& [k, d] : dauer)
                        if (k >= 0) printf(" K%d %.1f", k + 1, d / 3600.);
                    if (!x.gewonnen) {
                        schlimm++;
                        printf("  bei Kampf %d geschafft %d Weg %d", x.kampf + 1, x.kampfZahl, x.wegNr);
                        for (auto& p : x.sp)
                            if (p.aktiv) printf(" (%.1f %.1f z%d)", p.pos.x, p.pos.z, int(p.z));
                        for (auto& g : x.ge)
                            if (g.lebt) printf(" Gegner %d (%.1f %.1f z%d zahl%d leben%d)", int(g.art), g.pos.x, g.pos.z, int(g.z), int(g.zahl), g.leben);
                    }
                    puts("");
                }
            continue;
        }
        for (int k = 0; k < int(plan.kampf.size()); k++) {
            printf("%s K%d %-16s", nr.c_str(), k + 1, name(k).c_str());
            if (teil == "alle") {
                for (int n = 1; n <= 4; n += 3)
                    for (int s = 0; s < 2; s++) {
                        Welt x;
                        stelle(x, k, s ? Stufe::Schwer : Stufe::Leicht, n, 3 + n);
                        for (auto& p : x.sp) x.imFeld(p.pos = plan.kampf[k].f.mitte() + V2{0, float(&p - &x.sp[0])}, .5f);
                        if (x.karren.da) x.karren.pos = plan.kampf[k].f.mitte();
                        int neu = 0, erst = 0, blase = 0;
                        bool ok = true;
                        for (int t = 0; t < 60 * 360 && ok && !x.gewonnen; t++) {
                            x.tick({});
                            ok = heil(x);
                            for (auto& q : x.ereignisse)
                                neu += q.art == EA::Neustart, blase += q.art == EA::Blase,
                                    erst = erst || q.art != EA::Neustart ? erst : t;
                        }
                        printf(" | n%d %s %s Kampf %d fertig %d Neu %d(%ds) Bl %d", n, s ? "sch" : "lei",
                               ok ? "ok" : "KAPUTT", x.kampf + 1, x.kampfZahl - k, neu, erst / 60, blase);
                        schlimm += !ok;
                    }
                puts("");
                continue;
            }
            for (int n = plan.wolke ? 3 : teil == "blase" || plan.zuZweit() ? 2 : 1; n <= 4; n++)
                for (int faul = n == 1 ? 0 : teil == "blase" ? 1 : 0; faul < (teil == "blase" ? 2 : n); faul++) {
                    double sek = 0, lang = 0;
                    int fertig = 0, neu = 0;
                    std::string wo;
                    for (int r = 0; r < runden; r++) {
                        Welt x;
                        stelle(x, k, Stufe::Mittel, n, 7 * r + 1);
                        for (int i = 0; i < n; i++) x.sp[i].computer = !faul && r % 2;  // auch lauter Menschen. Mit Untätigen ist der Muntere ein Mensch: Spielt keiner mit, wird es mit Absicht nie leichter
                        int seit = 0;
                        while (x.kampfZahl <= k && !x.gewonnen && x.takt < 60 * 900) {  // einer spielt, drei schauen zu: das dauert
                            if (getenv("SPUR") && x.takt % 1500 == 0) {
                                printf("\n  %d/%d r%d %4ds boss z%d phase%d leben%d zahl%d tuch%d zieht%.2f |", n - faul, n, r, x.takt / 60, int(x.boss.z), x.boss.phase, x.boss.leben, x.boss.zahl, x.drache.tuch, double(x.drache.zieht));
                                for (auto& p : x.sp)
                                    if (p.aktiv) printf(" (%.1f %.1f z%d L%d)", double(p.pos.x), double(p.pos.z), int(p.z), p.leben);
                            }
                            std::array<Eingabe, 4> e;
                            const int ab = plan.wolke && x.takt > 45 * TAKT ? 0 : faul;  // über den Wolken geben die Untätigen dann in der Pause an den Computer ab
                            for (int i = 0; i < faul && !ab; i++) x.sp[i].computer = true;
                            for (int i = ab; i < n; i++) e[i] = vorwaerts(x, i, .55f, 0, ab);
                            if (x.wahlZeit)
                                for (int i = 0; i < n; i++) e[i].ok = x.takt % 20 < 3;
                            if (teil == "blase" && x.kampf >= 0 && x.wellenPause <= 0 && x.takt % 180 == 0)
                                if (auto& p = x.sp[0]; p.z == SZ::Frei) p.z = SZ::Blase, p.leben = 0, p.rettung = 0, p.t = 0;
                            x.tick(e);
                            if (plan.wolke && x.verloren) {  // alle Federn weg: Im Spiel geht es am Anfang weiter, hier wieder vor dem Kampf
                                const int t = x.takt, m = x.versuche;
                                stelle(x, k, Stufe::Mittel, n, 7 * r + 2 + m), x.takt = t, x.versuche = m + 1;
                            }
                            if (x.pech >= 2) x.helfer = true;
                            seit += x.kampf == k;
                            if (!heil(x)) {
                                printf(" KAPUTT(%d) ", x.takt);
                                break;
                            }
                        }
                        if (getenv("SPUR") && !(x.kampfZahl > k || x.gewonnen)) {
                            printf("\n   Runde %d: Kampf %d Weg %d Pause %d Boss %d/%d Gegner:", r, x.kampf + 1, x.wegNr, x.wellenPause,
                                   int(x.boss.z), x.boss.leben);
                            for (auto& g : x.ge)
                                if (g.lebt) printf(" %d(%.1f %.1f z%d)", int(g.art), g.pos.x, g.pos.z, int(g.z));
                            printf(" Helden:");
                            for (auto& p : x.sp)
                                if (p.aktiv) printf(" (%.1f %.1f z%d)", p.pos.x, p.pos.z, int(p.z));
                        }
                        fertig += x.kampfZahl > k || x.gewonnen, neu += x.versuche, sek += seit / 60.;
                        lang = std::max(lang, seit / 60.);
                    }
                    printf(" | %d/%d %s%3.0fs/%d", n - faul, n, fertig < runden ? "HÄNGT " : "", sek / runden, neu);
                    // Rüdiger, Rasselina, Knarz oder Großmaul allein, während die anderen nur herumstehen: Das dauert, geht aber voran. Im Spiel übernimmt dann der Computer
                    schlimm += fertig < runden && !((plan.kampf[size_t(k)].boss == BA::Ruediger || plan.kampf[size_t(k)].boss == BA::Rasselina || plan.kampf[size_t(k)].boss == BA::Berta || plan.kampf[size_t(k)].boss == BA::Knarz || plan.kampf[size_t(k)].boss == BA::Grossmaul) && n - faul == 1) &&
                                 !(plan.kampf[size_t(k)].boss == BA::Grossmaul && teil == "blase");  // einer hält den Balken, einer haut: Liegt der dritte alle drei Sekunden am Boden, kommt keiner mehr dazu
                }
            puts("");
            fflush(stdout);
        }
    }
    printf("%d Auffälligkeiten\n", schlimm);
    return schlimm != 0;
}
