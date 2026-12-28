// Aufnahme und Nachspielen: ein gedachtes Spiel aufnehmen, nachspielen, am Ende muss es bis aufs letzte Bit dasselbe sein.
// test_aufnahme            die Prüfungen
// test_aufnahme <datei>    eine Aufnahme von der Konsole ohne Fenster nachspielen und auswerten, bei einem Ordner die Übersicht. ALTER="Runa=6,Pimm=10" schreibt das Alter dazu
// test_aufnahme zeit       Kosten je Takt und Größe je Stunde
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "../src/stand/aufnahme.h"
using namespace sim;
#include <utility>
static int fehler = 0;
#define PRUEFE(x) \
    if (!(x)) printf("FEHLER Zeile %d: %s\n", __LINE__, #x), fehler++
static std::string lies(const std::string& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static Werte werte;
static LevelPlan karte(const std::string& nr) { return LevelPlan::lade(lies("data/level-" + nr + ".json"), nr); }
struct Kind {  // drückt wie ein ungeduldiges Kind und zittert am Stick
    uint32_t s;
    Eingabe alt;
    int z(int n) { return s = s * 1664525u + 1013904223u, int((s >> 10) % uint32_t(n)); }
    Eingabe drueckt(const Welt& w, int i, int t) {
        Eingabe e = computerspieler(w, i, .5f);
        if (t / 300 % 3 == 1) e = alt;
        if (t / 300 % 3 == 1 && t % 5 == 0) e.angriff = z(12) < 5, e.hoch = z(12) < 3, e.hilf = z(12) < 4, e.spezial = z(12) < 2, e.renn = z(40) < 30, e.item = z(200) < 2, e.kreuz = z(60) ? -1 : z(4);
        if (t % 40 == 0 && t / 300 % 3 == 1) e.weg = {float(z(200) - 100) / 90, float(z(200) - 100) / 90};
        e.weg.x += float(z(100) - 50) * .0002f, e.weg.z += float(z(100) - 50) * .0002f, e.taucht = false;
        aufnahme::glatt(e, alt);
        return alt = e;
    }
};
static std::string ORDNER = "aufnahme-test/";
struct Gespielt {
    std::string datei;
    uint32_t schluss = 0;
    double takt = 0;
    size_t groesse = 0;
    int takte = 0;
};
// Spielt, wie es main tut: mit Pausen, einem schlafenden Mitspieler, Schutzengel und Hilfe mittendrin
static Gespielt spiele(aufnahme::Start s, int takte, uint32_t saat, bool auf = true) {
    LevelPlan p = karte(s.level);
    if (s.platz >= 0) p.laenger(s.platz, s.stufe);
    Welt w;
    aufnahme::aufstellen(w, werte, p, s);
    aufnahme::Schreiber a;
    if (auf) a.beginne(ORDNER, s, w);
    std::array<Kind, 4> k;
    for (size_t i = 0; i < 4; i++) k[i] = {saat * 31 + uint32_t(i), {}};
    Gespielt g;
    for (int t = 0; t < takte && !w.verloren && (!w.gewonnen || t % 60); t++) {
        if (t == 700) {  // Pause: danach gelten gehaltene Tasten nicht als neu gedrückt
            a.steht(aufnahme::S_PAUSE, 10), a.steht(aufnahme::S_LAEUFT, 14.2);
            for (auto& q : w.sp) q.vorher = {}, q.vorher.angriff = q.vorher.hoch = true;
            if (w.sp[1].aktiv && w.sp[1].gelernt) w.tausche(1, 1), a.tausche(1, 1);
        }
        if (t == 900) w.sp[0].engel = !w.sp[0].engel;
        if (t == 1000) w.helfer = true;
        if (t == 1100 || t == 1500) w.sp[1].computer = w.sp[1].aktiv && t == 1100;
        if (t == 1600) a.smiley(0, {1, 3, 0, 0});
        std::array<Eingabe, 4> in{};
        for (int i = 0; i < 4; i++)
            if (w.sp[size_t(i)].aktiv) in[size_t(i)] = w.sp[size_t(i)].computer ? computerspieler(w, i, aufnahme::FREUND_KANN) : k[size_t(i)].drueckt(w, i, t);
        const auto ab = std::chrono::steady_clock::now();
        a.vor(w, in);
        const auto mitte = std::chrono::steady_clock::now();
        w.tick(in);
        const auto bis = std::chrono::steady_clock::now();
        a.nach(w);
        g.takt += std::chrono::duration<double>(mitte - ab + (std::chrono::steady_clock::now() - bis)).count();
        g.takte++;
    }
    g.datei = a.datei(), g.schluss = pruefsumme(w), g.groesse = a.groesse();
    a.ende(w.gewonnen ? aufnahme::E_GESCHAFFT : w.verloren ? aufnahme::E_VERLOREN : aufnahme::E_ABBRUCH, w);
    return g;
}
static aufnahme::Start start(const char* level, int n, int stufe, uint32_t saat, int platz = -1) {
    aufnahme::Start s;
    s.fassung = "Probe", s.zeit = "2026-12-27 15:30", s.level = level, s.stufe = stufe, s.saat = saat, s.platz = platz, s.lernt = 3, s.edel = platz < 0 && std::string(level) > "7";
    s.taschen = platz < 0;
    for (int i = 0; i < n; i++) {
        auto& m = s.wer[size_t(i)];
        m.held = (int(saat) + i) % HELDEN, m.computer = i == 2, m.geraet = i == 2 ? 0 : 1 + i, m.waffe = i % 3, m.tasche = {2, 1, 1, 0, 0, 0}, m.mit = {0, 1}, m.gold = i, m.steine = {1, 0, 2, 0, 0, 1, 0, 0};
    }
    return s;
}
int main(int c, char** v) {
    werte = Werte::lade(lies("data/werte.json"));
    if (c > 1 && std::string(v[1]) != "zeit") {
        const std::string alter = getenv("ALTER") ? getenv("ALTER") : "";
        if (std::filesystem::is_directory(v[1])) return fputs(aufnahme::uebersicht(v[1], karte, alter).c_str(), stdout) < 0;
        const std::string t = lies(v[1]);
        // SPUR=1: Wer fegt wie viele weg, und wie lange stehen die Gegner in Reichweite, ohne auszuholen? Je Gegnerart: gelaufen, wartet nah am Helden, holt aus, steht still, betäubt
        const bool spur = getenv("SPUR");
        std::array<int, MAX_SPIELER> weg{}, davor{}, held{};
        std::array<std::array<long, 5>, ARTEN> macht{};
        std::array<V2, MAX_GEGNER> wo{};
        const auto r = aufnahme::spiele(t, werte, karte, [&](Welt& x, int) {
            if (!spur) return;
            for (size_t i = 0; i < MAX_SPIELER; i++) {
                const int n = x.sp[i].besiegt;
                weg[i] += std::max(0, n - davor[i]), davor[i] = n, held[i] = int(x.sp[i].held);
            }
            for (size_t n = 0; n < MAX_GEGNER; n++) {
                const auto& g = x.ge[n];
                const bool still = laenge(g.pos - std::exchange(wo[n], g.pos)) < .008f;
                if (!g.lebt || int(g.art) >= ARTEN || x.kampf < 0 || x.spiel.art != SA::Keins) continue;
                float weit = 1e9f;
                for (auto& p : x.sp)
                    if (p.aktiv && p.z != SZ::Blase) weit = std::min(weit, laenge(p.pos - g.pos));
                auto& m = macht[size_t(g.art)];
                if (g.z == GZ::Ansage) m[2]++;
                else if (g.z == GZ::Betaeubt) m[4]++;
                else if (still) m[3]++;
                else if (g.z == GZ::Laeuft || g.z == GZ::Pause) m[weit < werte.gegner[size_t(g.art)].reichweite + .3f]++;
            }
        }, true, alter);
        fputs(r.bericht.c_str(), stdout);
        if (spur) {
            for (size_t i = 0; i < MAX_SPIELER; i++) printf("Spieler %d, Held %d: %d weggefegt\n", int(i) + 1, held[i], weg[i]);
            for (size_t k = 0; k < ARTEN; k++)
                if (const auto& m = macht[k]; m[0] + m[1] + m[2] + m[3] + m[4]) printf("%-14s läuft %4.0f s  wartet %4.0f s  holt aus %4.0f s  steht %4.0f s  betäubt %4.0f s\n", GEGNER_NAMEN[k], double(m[0]) / 60, double(m[1]) / 60, double(m[2]) / 60, double(m[3]) / 60, double(m[4]) / 60);
        }
        return !r.lesbar || !r.gleich;
    }
    if (c > 1) ORDNER = "aufnahme-zeit/";  // beides darf zugleich laufen
    std::filesystem::remove_all(ORDNER), std::filesystem::create_directories(ORDNER);
    if (c > 1) {
        double summe = 0, bytes = 0, takte = 0;
        for (const char* l : {"1-1", "2-5", "4-1", "7-3"})
            for (int n : {2, 4}) {
                const auto g = spiele(start(l, n, 1, 5), 60 * TAKT * 4, 9);
                printf("%s zu %d: %.2f us je Takt, %.0f KB je Stunde\n", l, n, g.takt / g.takte * 1e6, double(g.groesse) / g.takte * 3600 * TAKT / 1024);
                summe += g.takt, bytes += double(g.groesse), takte += g.takte;
            }
        printf("im Schnitt %.2f us je Takt, %.0f KB je Stunde\n", summe / takte * 1e6, bytes / takte * 3600 * TAKT / 1024);
        std::filesystem::remove_all(ORDNER);
        return 0;
    }
    struct Fall { const char* level; int n, stufe, platz; };
    for (const Fall& f : {Fall{"1-1", 2, 1, -1}, {"1-3", 4, 0, 1}, {"3-3", 3, 1, 1}, {"4-1", 4, 1, 2}, {"7-1", 2, 2, -1}, {"W-1", 3, 3, -1}}) {
        const auto g = spiele(start(f.level, f.n, f.stufe, 7, f.platz), 60 * 75, 3);
        const auto r = aufnahme::spiele(lies(g.datei), werte, karte, {}, f.n == 2);
        if (!r.lesbar || !r.gleich || r.schluss != g.schluss || r.takte != g.takte) printf("FEHLER %s zu %d: %08x statt %08x, %d von %d Takten\n%s", f.level, f.n, r.schluss, g.schluss, r.takte, g.takte, r.bericht.c_str()), fehler++;
        else printf("%s zu %d stimmt: %d Takte, %d Prüfsummen, %d Byte\n", f.level, f.n, r.takte, r.summen, int(g.groesse));
        PRUEFE(r.bericht.find("Pause 1x, zusammen 4 s") != std::string::npos);
        if (f.platz < 0 && f.n == 2) puts(r.bericht.c_str());
    }
    {  // Eine einzige andere Eingabe muss auffallen, sonst taugt die Prüfsumme nichts
        const auto g = spiele(start("1-1", 2, 1, 7), 60 * 40, 3);
        std::string t = lies(g.datei);
        size_t o = t.find("daten\n") + 6;
        for (int takt = 0; o < t.size();) {
            const int b = uint8_t(t[o]);
            if ((b & 0xE2) == 0x82 && takt > 400) break;
            takt += b < 128 ? b : 0;
            o += b < 128 ? 1 : b == 0xA0 ? 21 : 1 + 2 * size_t((b >> 2 & 1) + (b >> 1 & 1) + (b & 1));
        }
        o += 1 + 2 * size_t(uint8_t(t[o]) >> 2 & 1);
        t[o] = char(t[o] ^ 0x60);  // Stick in eine andere Richtung
        PRUEFE(!aufnahme::spiele(t, werte, karte, {}, false).gleich);
        t = lies(g.datei);
        const auto halb = aufnahme::spiele(t.substr(0, t.size() / 2), werte, karte, {}, false);  // Konsole ausgeschaltet
        PRUEFE(halb.lesbar && halb.gleich && halb.takte > 300 && halb.takte < g.takte && halb.bericht.find("mittendrin") != std::string::npos);
        PRUEFE(!aufnahme::spiele("", werte, karte).lesbar);
        PRUEFE(!aufnahme::spiele(t.substr(0, 30), werte, karte).lesbar);
    }
    {  // Hämmern, Ratlosigkeit und Smileys stehen im Bericht
        auto s = start("4-1", 2, 1, 7, 2);
        LevelPlan p = karte("4-1");
        p.laenger(2, 1);
        Welt w;
        aufnahme::aufstellen(w, werte, p, s);
        aufnahme::Schreiber a;
        a.beginne(ORDNER, s, w);
        for (int t = 0; t < 1200; t++) {
            std::array<Eingabe, 4> in{};
            in[0].item = t > 300 && t < 700 && t % 20 < 5;  // Items gibt es im Minispiel nicht
            in[0].weg = {1, 0};
            a.vor(w, in), w.tick(in), a.nach(w);
        }
        a.smiley(2, {1, 3, 0, 0}), a.ende(aufnahme::E_ABBRUCH, w);
        const auto r = aufnahme::spiele(lies(a.datei()), werte, karte, {}, true, "Finn=6,2=10");
        PRUEFE(r.bericht.find("Finn, 6 Jahre: ") != std::string::npos && r.bericht.find("Tamo (Spieler 2, 10 Jahre, zwei Hälften)") != std::string::npos);
        const std::string u = aufnahme::uebersicht(ORDNER, karte, "Finn=6");
        PRUEFE(u.find("2026-12-27 15:30  Minispiel kugel, Mittel, 0:20 min, abgebrochen") != std::string::npos && u.find("kugel: Finn, 6 Jahre lacht; Tamo traurig;") != std::string::npos);
        puts(u.c_str());
        PRUEFE(r.gleich);
        PRUEFE(r.bericht.find("HÄMMERT Item") != std::string::npos);
        PRUEFE(r.bericht.find("Smiley: lacht") != std::string::npos && r.bericht.find("Smiley: traurig") != std::string::npos);
        PRUEFE(r.bericht.find("ohne Eingabe") != std::string::npos);
        puts(r.bericht.c_str());
    }
    {  // Höchstens 60 Dateien, die ältesten gehen
        for (int n = 0; n < 70; n++) std::ofstream(ORDNER + "a" + std::to_string(10000 + n) + "-1-1.auf") << "x";
        spiele(start("1-1", 1, 1, 7), 700, 3);
        size_t da = 0;
        for (auto& q : std::filesystem::directory_iterator(ORDNER)) da += q.path().extension() == ".auf";
        PRUEFE(da == size_t(aufnahme::DATEIEN));
        PRUEFE(std::filesystem::exists(ORDNER + "a10070-1-1.auf") && !std::filesystem::exists(ORDNER + "a10010-1-1.auf") && std::filesystem::exists(ORDNER + "a10011-1-1.auf"));
    }
    PRUEFE(!aufnahme::gefragt(ORDNER, "1", "tennis"));
    aufnahme::merkeGefragt(ORDNER, "1", "tennis"), aufnahme::merkeGefragt(ORDNER, "1", "billard");
    PRUEFE(aufnahme::gefragt(ORDNER, "1", "tennis") && aufnahme::gefragt(ORDNER, "1", "billard") && !aufnahme::gefragt(ORDNER, "2", "tennis") && !aufnahme::gefragt(ORDNER, "1", "ritt"));
    aufnahme::merkeGefragt(ORDNER, "2", "ritt");
    PRUEFE(aufnahme::gefragt(ORDNER, "2", "ritt") && !aufnahme::gefragt(ORDNER, "2", "tennis"));
    std::filesystem::remove_all(ORDNER);
    puts(fehler ? "Fehler" : "Aufnahme in Ordnung");
    return fehler != 0;
}
