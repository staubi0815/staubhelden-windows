// Wie Gegner kommen (docs/ANSTURM.md): Schübe vom Rand, Obergrenze, Sperren im Abenteuer, Countdown im Wellenmodus
// Aufruf: test_ansturm [Level]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, geprueft = 0;
static std::map<std::string, int> wie;
static Werte w;
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static void pruefe(bool gut, const char* was, const std::string& wo) {  // je Art höchstens drei Zeilen
    geprueft++;
    if (gut) return;
    fehler++;
    if (wie[was]++ < 3) printf("  FEHLER %s: %s\n", was, wo.c_str());
}
static bool eigen(Art a) { return a == Art::Buddler || a == Art::Loewe || a == Art::Schnecke || a == Art::Nebelgeist || a == Art::Spinne; }
static bool kind(const Gegner& g) {  // entsteht mitten im Kampf aus einem anderen
    return steht(g.art) || g.art >= Art::Teil || g.matt || g.trug || g.art == Art::Murmel || g.art == Art::Wicht || g.art == Art::Kessel || g.art == Art::Schleim || g.art == Art::Kroete || g.art == Art::Magus;
}
struct Wacht {  // schaut nach jedem Takt hin
    std::array<int, MAX_GEGNER> aussen{};
    std::array<bool, MAX_GEGNER> da{}, kam{};
    int leer = 0, zahl = 0, kampfT = 0, geplant = -1;
    size_t plan = 0;
    void vor(const Welt& x) {
        zahl = x.gegnerzahl();
        for (int i = 0; i < MAX_GEGNER; i++) da[size_t(i)] = x.ge[size_t(i)].lebt;
    }
    void nach(const Welt& x, const std::string& wo) {
        if (x.kampf < 0) return void((leer = kampfT = 0, geplant = -1, aussen.fill(0)));
        kampfT++;
        const auto f = x.platz();
        const bool chef = x.boss.art != BA::Keiner, anders = x.dunkel() || x.fahnenZahl();
        if (!x.schuebe.empty() && (geplant != x.versuche * 100 + x.welle || plan != x.schuebe.size()) && !x.schub) {  // der letzte ist der stärkste
            geplant = x.versuche * 100 + x.welle, plan = x.schuebe.size();
            for (size_t k = 0; k + 1 < x.schuebe.size(); k++) pruefe(x.schubKraft(x.schuebe[k]) < x.schubKraft(x.schuebe.back()), "der letzte Schub ist nicht der stärkste", wo);
        }
        for (int i = 0; i < MAX_GEGNER; i++) {
            const auto& g = x.ge[size_t(i)];
            if (!g.lebt || steht(g.art) || g.z == GZ::Schlaeft || x.parade.z != PZ::Aus) {
                kam[size_t(i)] = false, aussen[size_t(i)] = 0;
                continue;
            }
            const bool neu = g.kommt == 1 || (!da[size_t(i)] && !g.kommt);
            float nah = 99;
            for (auto& p : x.sp)
                if (p.aktiv) nah = std::min(nah, laenge(p.pos - g.pos));
            const std::string wer = wo + " " + (int(g.art) < ARTEN ? GEGNER_NAMEN[int(g.art)] : "Ding");
            if (neu && !anders && !(kind(g) && !g.kommt)) {
                if (!eigen(g.art)) pruefe(!f.drin(g.pos, 1), "erscheint mitten im Platz", wer);
                pruefe(nah >= (eigen(g.art) ? 2.5f : 3.f), "erscheint vor den Füßen", wer + " " + std::to_string(nah));
                if (g.art != Art::Socke) pruefe(std::min(zahl, x.gegnerzahl() - 1) <= x.schubGrenze() || g.matt, "Obergrenze", wer + " " + std::to_string(zahl) + " von " + std::to_string(x.schubGrenze()));
            }
            kam[size_t(i)] = kam[size_t(i)] || g.kommt;  // wer draußen am Weg schlief, zählt nicht
            if (!kam[size_t(i)]) continue;
            const bool drin = f.drin(g.pos, -.05f);
            aussen[size_t(i)] = drin ? 0 : aussen[size_t(i)] + !x.zeitlupe();
            if (int(g.art) < ARTEN) pruefe(drin || g.kommt || g.steckt, "steht draußen", wer);  // im Schneehaufen am Rand darf er stecken
            pruefe(aussen[size_t(i)] < 150, "bleibt draußen hängen", wer);
        }
        leer = !x.gegnerzahl() && x.kommtNoch() && x.wellenPause <= 0 && !anders && !chef && x.torKaputt <= 0 && !x.wahlZeit ? leer + 1 : 0;
        pruefe(leer <= 120, "leerer Platz wartet zu lange", wo + " Schub " + std::to_string(x.schub));
        for (auto& p : x.sp)
            if (p.aktiv && x.sperrt()) pruefe(f.drin(p.pos, -.05f), "Held läuft durch die Sperre", wo);
        if (x.sperrt() && kampfT > 60) pruefe(x.luecken.empty() || x.sperre == SPERRE_ZU, "Sperre steht nicht", wo);
    }
};
static Welt bauen(const LevelPlan& p, int st, int n, uint32_t saat) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = (i + int(saat)) % 5;
    x.starteLevel(w, p, Stufe(st), h, saat * 31 + 7);
    for (auto& q : x.sp) q.computer = q.gelernt = q.aktiv;
    x.schummel.heil = true;
    return x;
}
static void takt(Welt& x, float kann = .9f) {
    std::array<Eingabe, 4> e;
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) e[size_t(i)] = computerspieler(x, i, kann);
    x.tick(e);
}
static void abenteuer(const std::string& nr, const LevelPlan& p) {
    for (int k = 0; k < int(p.kampf.size()); k++) {
        const auto& q = p.kampf[size_t(k)];
        if (q.spiel != SA::Keins || q.boss != BA::Keiner) continue;
        for (int st = 0; st < STUFEN; st++) {
            const int n = st % 2 ? 4 : 2;
            const std::string wo = nr + " Platz " + std::to_string(k) + " Stufe " + std::to_string(st);
            Welt x = bauen(p, st, n, uint32_t(3 + k + st));
            x.nurSpielen(k), x.nurPlatz = -1;  // danach geht es weiter
            x.torOffen = true;
            Wacht wacht;
            int t = 0, weit = 0, neu = 0, anfang = 0;
            bool fremd = false;  // Laternen und Fahnen kommen weiter Schar für Schar
            for (; t < 8 * 60 * TAKT && x.kampfZahl <= k && !x.gewonnen; t++) {
                wacht.vor(x);
                takt(x);
                wacht.nach(x, wo);
                weit = std::max(weit, x.welle);
                for (auto& e : x.ereignisse) anfang += e.art == EA::Welle;
                fremd |= x.fahnenZahl() || x.dunkel();
                if (x.kampf < 0) continue;
                if (!q.mitTor && p.wolke == 0) pruefe(!x.luecken.empty(), "kein Weg vom Platz", wo);
                if (st == 1 && x.schub > 2 && !neu++) {  // einmal verlieren: es geht bei derselben Schar weiter, und die Sperre bleibt zu
                    const int hier = x.welle, vor = x.versuche;
                    x.schummel.heil = false;
                    for (int s = 0; s < 600 && x.versuche == vor; s++) {
                        for (auto& h : x.sp)
                            if (h.aktiv && h.z != SZ::Blase) h.leben = 0, h.z = SZ::Blase, h.t = 0;
                        x.tick({});
                    }
                    pruefe(x.versuche == vor + 1 && x.welle == hier && !x.schuebe.empty(), "nach der Niederlage falsch", wo);
                    x.schummel.heil = true, wacht = Wacht{};
                }
            }
            pruefe(x.kampfZahl == k + 1 && x.kampf < 0, "Platz wird nicht fertig", wo + " Schub " + std::to_string(x.schub) + "/" + std::to_string(x.schuebe.size()) + " Gegner " + std::to_string(x.gegnerzahl()));
            pruefe(weit == int(q.wellen.size()) - 1, "eine Schar fehlt", wo);
            if (q.parade < 0 && !fremd) pruefe(anfang == 1, "eine Schar kommt zweimal", wo + " " + std::to_string(anfang));
            for (t = 0; t < 60; t++) x.tick({});
            pruefe(!x.sperrt() && !x.sperre, "Sperre bleibt zu", wo);
            if (x.gewonnen || k + 1 < int(p.kampf.size()) ? laenge(p.kampf[size_t(std::min(k + 1, int(p.kampf.size()) - 1))].f.mitte() - q.f.mitte()) < .1f : false) continue;  // es geht am selben Ort weiter
            if (x.luecken.empty() || x.sperreVorn < 0) continue;
            const V2 hin = [&] { const auto& l = x.luecken[size_t(x.sperreVorn)]; const V2 r = x.raus(l.seite), h = q.f.halb(); return q.f.mitte() + r * ((l.seite < 2 ? h.x : h.z) + 1.1f) + V2{std::fabs(r.z), std::fabs(r.x)} * ((l.von + l.bis) * .5f); }();
            bool zu = false;  // dort wartet noch etwas anderes (Klangplatten, Zweier)
            for (auto& b : p.boden) zu |= b.drin(hin) && !x.flaecheOffen(b);
            pruefe(zu || x.begehbar(hin), "nach dem Kampf kein Weg nach vorn", wo);
        }
    }
}
static void arena(const LevelPlan& p) {
    for (int st = 0; st < STUFEN; st++)
        for (int k = 0; k < int(p.kampf.size()); k++) {
            if (p.kampf[size_t(k)].spiel != SA::Keins || k == 9) continue;
            const std::string wo = "Arena Karte " + std::to_string(k) + " Stufe " + std::to_string(st);
            Welt x = bauen(p, st, st % 2 ? 4 : 2, uint32_t(5 + k));
            x.arenaAb(k), x.leben = 9;
            Wacht wacht;
            int letzter = -1, seit = 0, zahlen = 0, bosse = 0;
            std::map<int, int> je;
            for (int t = 0; t < 25 * 60 * TAKT && x.kampfZahl == k; t++) {
                wacht.vor(x);
                const int nr = x.kampf >= 0 ? x.arenaWelle() : 0;
                if (x.countdown()) {
                    pruefe(!x.gegnerzahl() && x.boss.art == BA::Keiner, "beim Countdown ist schon jemand da", wo);
                    std::array<Eingabe, 4> e{};  // alle können laufen
                    e[0].weg = {x.takt / 40 % 2 ? -1.f : 1.f, 0};  // nicht jeden Takt umkehren, auf Eis käme er sonst nie vom Fleck
                    e[0].eilig = true;  // hier läuft er hin und her, das würde ein Computerfreund sonst bremsen
                    const V2 vor = x.sp[0].pos;
                    x.tick(e);
                    zahlen += laenge(x.sp[0].pos - vor) > .01f;
                } else takt(x, .95f);
                wacht.nach(x, wo + " Welle " + std::to_string(nr));
                seit++;
                for (auto& e : x.ereignisse) {
                    if (e.art == EA::BossDa) bosse++;
                    if (e.art != EA::Countdown) continue;
                    const int z = int(e.wert);
                    if (z == 5) je[x.arenaWelle()]++, zahlen = 0;
                    else {
                        pruefe(letzter == z + 1 && std::abs(seit - TAKT) <= 1, "Countdown zählt falsch", wo + " " + std::to_string(letzter) + " " + std::to_string(z) + " nach " + std::to_string(seit));
                        if (!z) pruefe(zahlen > 100, "beim Countdown kann man nicht laufen", wo + " " + std::to_string(zahlen));
                    }
                    letzter = z, seit = 0;
                }
                pruefe(!x.sperrt() && !x.sperre, "Sperre in der Arena", wo);
            }
            pruefe(x.kampfZahl == k + 1, "Karte wird nicht fertig", wo + " Welle " + std::to_string(x.arenaWelle()) + " Schub " + std::to_string(x.schub) + "/" + std::to_string(x.schuebe.size()) + " Gegner " + std::to_string(x.gegnerzahl()));
            pruefe(int(je.size()) == 5, "Welle ohne Countdown", wo + " " + std::to_string(je.size()));
            for (auto& [nr, m] : je) pruefe(m == 1 + (x.versuche ? m - 1 : 0), "Countdown doppelt", wo);
            pruefe(bosse >= 1, "Boss fehlt", wo);
        }
}
static void freunde(const LevelPlan& p) {  // neben drei Computerfreunden bleibt der Mensch der Held, und sie helfen ihm auf
    int haut = 0, alle = 0, gross = 0, grosse = 0;
    for (int k : {0, 3, 6}) {
        Welt x = bauen(p, 1, 4, uint32_t(k + 3));
        x.sp[0].computer = false;
        x.arenaAb(k);
        for (int t = 0; t < 200 * TAKT && x.kampfZahl == k; t++) {
            const auto vor = x.ge;
            const int besiegt = x.sp[0].besiegt;
            std::array<Eingabe, 4> e;
            for (int i = 0; i < 4; i++) e[size_t(i)] = computerspieler(x, i, i ? .55f : .85f);
            x.tick(e);
            int weg = 0;
            for (size_t g = 0; g < vor.size(); g++) weg += vor[g].lebt && !x.ge[g].lebt && (vor[g].gross || riesig(vor[g].art));
            if (weg) grosse++, gross += x.sp[0].besiegt > besiegt;
            if (t == 20 * TAKT) x.sp[0].z = SZ::Blase, x.sp[0].leben = 0, x.sp[0].t = 0, x.sp[0].rettung = 0;
            if (t > 32 * TAKT && t < 33 * TAKT) pruefe(x.sp[0].z != SZ::Blase, "Freunde helfen nicht auf", "Platz " + std::to_string(k));
        }
        for (auto& q : x.sp) alle += q.haute;
        haut += x.sp[0].haute;
        x.sp[0].regt = x.takt;
        pruefe(!x.arenaDa() || x.begleiter() == 3, "drei Begleiter", std::to_string(x.begleiter()));
        x.sp[0].computer = true;
        pruefe(!x.begleiter() && x.begleitet(1) < 0, "reine Computerrunde bleibt, wie sie war", "");
    }
    printf("  Mensch mit drei Freunden: %d %% vom Schaden, %d von %d Großen\n", 100 * haut / std::max(1, alle), gross, grosse);
    pruefe(haut * 100 > alle * 28 && gross * 2 >= grosse, "Freunde nehmen dem Menschen alles weg", std::to_string(100 * haut / std::max(1, alle)));
}
int main(int c, char** v) {
    w = Werte::lade(lies("data/werte.json"));
    std::vector<std::string> alle;
    for (auto& d : std::filesystem::directory_iterator("data"))
        if (const std::string n = d.path().stem().string(); n.rfind("level-", 0) == 0) alle.push_back(n.substr(6));
    std::sort(alle.begin(), alle.end());
    for (auto& n : alle) {
        if (c > 1 && n != v[1]) continue;
        const LevelPlan p = LevelPlan::lade(lies("data/level-" + n + ".json"), "level-" + n + ".json");
        p.arena ? arena(p), freunde(p) : abenteuer(n, p);
    }
    for (auto& [was, m] : wie) printf("  %d mal: %s\n", m, was.c_str());
    printf("%d Prüfungen, %d Fehler\n", geprueft, fehler);
    return fehler > 0;
}
