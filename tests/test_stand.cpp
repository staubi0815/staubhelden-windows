// Prüft den Spielstand: hin und zurück, Beschädigung, Stromausfall beim Schreiben
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
#include "../src/stand/stand.h"
using namespace stand;
namespace fs = std::filesystem;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER Zeile %d: %s\n", __LINE__, #b)))
static std::string lies(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static void schreibe(const fs::path& p, const std::string& t) { std::ofstream(p, std::ios::binary) << t; }
static const char* const ALT_ =
    R"({"fassung":1,"zaehler":7,"stufe":1,"musik":true,"zuletzt":"2-5","level":{"2-5":{"geschafft":true,"ziele":[true,false,false],"stufe":1}},"platz":[{"held":0,"wahl":[0,-1,-1],"engel":false},{"held":1,"wahl":[2,0,1],"engel":true},{"held":2,"wahl":[-1,-1,-1],"engel":false},{"held":2,"wahl":[-1,-1,-1],"engel":false}]}
)";
int main() {
    char vorlage[] = "/tmp/standXXXXXX";
    fs::path o = mkdtemp(vorlage);
    const std::string ordner = o.string() + "/";
    const fs::path a = o / "spielstand-a.txt", b = o / "spielstand-b.txt";
    {  // leer anfangen
        Ablage q(ordner);
        auto s = q.lade();
        PRUEFE(s.level.empty() && s.stufe == 1 && s.musik && s.zaehler == 0 && q.hinweis.empty());
    }
    {  // hin und zurück, Ziele sammeln sich über mehrere Versuche
        Ablage q(ordner);
        auto s = q.lade();
        s.merke("1-1", {true, false, true}, 0);
        s.merke("1-1", {true, true, false}, 2);
        s.merke("1-1", {true, false, false}, 1);
        s.platz[2] = {1, {-1, 2, 0}, true};
        s.musik = false, s.zuletzt = "1-1", s.stufe = 2;
        PRUEFE(q.sichere(s));
        auto n = Ablage(ordner).lade();
        PRUEFE(n.level == s.level && n.platz == s.platz && !n.musik && n.zuletzt == "1-1" && n.stufe == 2);
        PRUEFE(n.level["1-1"].geschafft && n.level["1-1"].stufe == 2 && n.noten() == 1);
        PRUEFE((n.level["1-1"].ziele == std::array<bool, 3>{true, true, true}));
    }
    {  // Was die Helden gelernt haben, folgt aus den geschafften Leveln
        Stand s;
        PRUEFE(s.gelernt() == 0);
        s.merke("1-2", {true, true, true}, 0);
        PRUEFE(s.gelernt() == 0);
        s.merke("1-3", {true, false, false}, 0), s.merke("1-3", {true, true, false}, 2);
        PRUEFE(s.gelernt() == 1);
        for (const char* n : sim::LERN_NACH) s.merke(n, {true, false, false}, 1);
        PRUEFE(s.gelernt() == sim::LERNEN && ausText(alsText(s))->gelernt() == sim::LERNEN);
    }
    {  // Erfolge: schwerer geschafft zählt auch leichter, bessere Sterne darunter bleiben
        Stand s;
        const auto auf = [&](const char* n) { return std::array<int, 4>{s.level[n].auf(0), s.level[n].auf(1), s.level[n].auf(2), s.level[n].auf(3)}; };
        s.merke("1-1", {true, false, false}, 0);
        PRUEFE((auf("1-1") == std::array<int, 4>{1, 0, 0, 0}));
        s.merke("1-1", {true, true, true}, 0), s.merke("1-1", {true, false, false}, 2);
        PRUEFE((auf("1-1") == std::array<int, 4>{7, 1, 1, 0}));  // drei Sterne auf Leicht bleiben, Schwer hat einen
        s.merke("1-2", {true, true, true}, 2);
        PRUEFE((auf("1-2") == std::array<int, 4>{7, 7, 7, 0}));
        s.merke("1-3", {true, true, false}, 3), s.merke("1-3", {true, false, true}, 1);
        PRUEFE((auf("1-3") == std::array<int, 4>{7, 7, 3, 3}));
        s.arenaMerke(2, 12), s.arenaMerke(0, 7), s.sterneMerke("x", 3, 1), s.sterneMerke("x", 1, 3);
        PRUEFE(s.wertAuf("arena", 0) == 12 && s.wertAuf("arena", 2) == 12 && s.wertAuf("arena", 3) == 0 && s.arena(0) == 7);
        PRUEFE(s.wertAuf("x_s", 0) == 3 && s.wertAuf("x_s", 2) == 1 && s.wertAuf("x_s", 3) == 1);
        const auto n = ausText(alsText(s));
        PRUEFE(n && n->level == s.level);
        // Ein Stand bis 0.63 kennt nur die schwerste Stufe und die Sterne aus allen zusammen
        s = {};
        s.merke("1-1", {true, true, true}, 2), s.merke("1-2", {true, true, false}, 1), s.merke("1-3", {true, false, true}, 0);
        std::string t = alsText(s);
        t = t.substr(t.find('\n') + 1);
        for (size_t i; (i = t.find("\"je\"")) != std::string::npos;) t.erase(i, t.find(']', i) + 1 - i), t.erase(t.find(',', i), 1);
        uint64_t h = 1469598103934665603ull;
        for (unsigned char c : t) h = (h ^ c) * 1099511628211ull;
        char z[20];
        snprintf(z, sizeof z, "%016llx", (unsigned long long)h);
        const auto alt = ausText("lichtental " + std::string(z) + "\n" + t);
        PRUEFE(alt && alt->level.size() == 3);
        if (alt) s = *alt;
        PRUEFE((auf("1-1") == std::array<int, 4>{7, 7, 1, 0}));  // geschafft zählt für Schwer, die Sterne sicher nur bis Mittel
        PRUEFE((auf("1-2") == std::array<int, 4>{3, 3, 0, 0}) && (auf("1-3") == std::array<int, 4>{5, 0, 0, 0}));
        s.merke("1-1", {true, true, false}, 2);
        PRUEFE((auf("1-1") == std::array<int, 4>{7, 7, 3, 0}));
    }
    {  // Besondere Kostüme: 30 Level je Stufe, 75 Sterne aus Minispielen, 31 Wellen
        Stand s;
        const auto alle = [&](int stufe, int bis) {
            for (int k = 0; k < bis; k++) s.merke(std::to_string(k / 5 + 1) + "-" + std::to_string(k % 5 + 1), {true, false, false}, stufe);
        };
        alle(1, 29);
        PRUEFE(!s.kleidFrei(5) && s.kleidWeg(5).hat == 29 && s.kleidWeg(6).hat == 29 && s.kleidWeg(7).hat == 0);
        for (auto* n : {"7-1", "8-1", "9-1"}) s.merke(n, {true, true, true}, 3);
        PRUEFE(!s.kleidFrei(5) && !s.kleidFrei(8) && s.kleidFrei(4));  // spätere Welten füllen die Lücke nicht
        alle(1, 30);
        PRUEFE(s.kleidFrei(5) && s.kleidFrei(6) && !s.kleidFrei(7) && !s.kleidFrei(8));
        alle(3, 30);
        PRUEFE(s.kleidFrei(7) && s.kleidFrei(8) && !s.kleidFrei(9) && !s.kleidFrei(10));
        for (int k = 0; k < 24; k++) s.sterneMerke("spiel" + std::to_string(k) + "_2", k % 4, 3);
        s.sterneMerke("alt", 0, 3), s.sterneMerke("spiel1_2", 0, 3);  // ohne _2 zählt es nicht, dasselbe Spiel nur einmal
        PRUEFE(s.kleidWeg(9).hat == 72 && !s.kleidFrei(9));
        s.sterneMerke("neu_2", 0, 3), s.arenaMerke(0, 30);
        PRUEFE(s.kleidFrei(9) && !s.kleidFrei(10));
        s.arenaMerke(2, 33);
        PRUEFE(s.kleidFrei(10) && s.kleider() == 9);  // nur die Notenblätter fehlen
        s.platz[1].kleid[2] = 10;
        const auto n = ausText(alsText(s));
        PRUEFE(n && n->platz[1].kleid[2] == 10 && n->kleidFrei(8));
        Stand t;
        t.allesOffen("1-1");
        PRUEFE(t.kleider() == KLEIDER);
    }
    {  // Arena: die meisten Wellen zählen, je Stufe
        Ablage q(ordner);
        auto s = q.lade();
        auto vorher = s;
        PRUEFE(s.arena(1) == 0 && s.arenaMerke(1, 10) && !s.arenaMerke(1, 5) && !s.arenaMerke(1, 10) && s.arenaMerke(1, 25) && s.arenaMerke(3, 99));
        PRUEFE(q.sichere(s));
        auto n = Ablage(ordner).lade();
        PRUEFE(n.arena(0) == 0 && n.arena(1) == 25 && n.arena(2) == 0 && n.arena(3) == 99);
        PRUEFE(n.arenaWeiter(1) == 0 && n.arenaHalt(1, 32) && !n.arenaHalt(1, 32) && n.arenaWeiter(1) == 32 && n.arenaWeiter(2) == 0 && n.arenaHalt(1, 0) && n.arenaWeiter(1) == 0);
        n.arenaPfad(1, 3, {12, 7, 10}), n.arenaPfad(1, 0, {12, 12, 12});  // die drei Wege je Held und Stufe
        PRUEFE((n.arenaPfad(1, 3) == std::array{12, 7, 10}) && (n.arenaPfad(1, 0) == std::array{12, 12, 12}) && (n.arenaPfad(2, 3) == std::array{0, 0, 0}) && (n.arenaPfad(1, 4) == std::array{0, 0, 0}));
        PRUEFE(n.arenaHalt(0, 64) && n.arenaWeiter(0) == 64 && n.arenaHalt(0, 79) && n.arenaWeiter(0) == 79);  // die Hüpfburg schenkt Versuche dazu
        n.arenaPfad(1, Stand::wegNummer(1, 0), {3, 0, 0}), n.arenaPfad(1, Stand::wegNummer(1, 1), {0, 2, 1});  // zweimal Pimm: Jeder behält seine Wege
        PRUEFE((n.arenaPfad(1, Stand::wegNummer(1, 0)) == std::array{3, 0, 0}) && (n.arenaPfad(1, Stand::wegNummer(1, 1)) == std::array{0, 2, 1}));
        PRUEFE(!Stand::neueKarte(23, 22) && !Stand::neueKarte(21, 20) && Stand::neueKarte(23, 33) && Stand::neueKarte(3, 13));  // ein Versuch weniger ist keine neue Karte
        PRUEFE(q.sichere(vorher));
    }
    {  // Optionen: hin und zurück, Unsinn wird begrenzt, Zurücksetzen lässt sie stehen, alte Stände haben die üblichen
        stand::Stand s;
        PRUEFE(s.wunsch.musik == 10 && s.wunsch.wackeln == 2 && s.wunsch.hilfen == 0);
        s.wunsch = {3, 0, 1, 1, true, false};
        auto n = ausText(alsText(s));
        PRUEFE(n && n->wunsch == s.wunsch);
        s.wunsch.musik = 99, s.wunsch.wackeln = -4;
        n = ausText(alsText(s));
        PRUEFE(n && n->wunsch.musik == 10 && n->wunsch.wackeln == 0);
        const fs::path o = fs::path(ordner) / "konto-eins";
        fs::create_directories(o);
        Ablage q(o.string() + "/");
        s.wunsch = {4, 5, 0, 0, true, true}, s.merke("1-1", {true, true, true}, 1);
        PRUEFE(q.sichere(s) && q.neuAnfangen(s) && s.level.empty() && s.wunsch.klang == 5);
        PRUEFE(Ablage(o.string() + "/").lade().wunsch == s.wunsch && fs::exists(o / "spielstand-alt.txt"));
        fs::remove_all(o);
    }
    {  // abwechselnd: immer bleibt der vorige Stand heil liegen
        Ablage q(ordner);
        auto s = q.lade();
        s.merke("1-2", {true, false, false}, 1);
        PRUEFE(q.sichere(s));
        PRUEFE(fs::exists(a) && fs::exists(b));
        int neu = s.zaehler;
        // Strom weg mitten im Schreiben: jede abgeschnittene Länge fällt auf den vorigen Stand zurück
        fs::path jung = ausText(lies(a))->zaehler == neu ? a : b;
        std::string ganz = lies(jung);
        for (size_t l = 0; l < ganz.size(); l += 7) {
            schreibe(jung, ganz.substr(0, l));
            Ablage r(ordner);
            auto n = r.lade();
            PRUEFE(n.zaehler == neu - 1 && n.level.count("1-1") && !n.level.count("1-2"));
            PRUEFE(!r.hinweis.empty());
        }
        for (size_t l = 3; l < ganz.size(); l += 11) {  // ein gekipptes Zeichen
            auto k = ganz;
            k[l] ^= 1;
            schreibe(jung, k);
            PRUEFE(Ablage(ordner).lade().zaehler == neu - 1);
        }
        schreibe(jung, ganz.substr(0, 40));  // danach wird wieder normal gespeichert, der heile bleibt dabei liegen
        Ablage r(ordner);
        auto n = r.lade();
        fs::path heil = jung == a ? b : a;
        auto vorher = lies(heil);
        n.merke("1-3", {true, false, false}, 0);
        PRUEFE(r.sichere(n));
        PRUEFE(lies(heil) == vorher);
        PRUEFE(Ablage(ordner).lade().level.count("1-3") == 1);
    }
    {  // zwei kaputte Dateien: neuer Anfang, die alten bleiben als Kopie liegen
        schreibe(a, "Quatsch"), schreibe(b, "");
        Ablage q(ordner);
        auto s = q.lade();
        PRUEFE(s.level.empty() && !q.hinweis.empty());
        PRUEFE(q.sichere(s));
        PRUEFE(lies(o / "spielstand-a.txt.alt") == "Quatsch");
    }
    {  // unsinnige Werte werden begrenzt, Fremdes abgelehnt
        Stand s;
        s.stufe = 9, s.platz[0].held = 7, s.platz[1].wahl[0] = 12;
        auto n = ausText(alsText(s));
        PRUEFE(n && n->stufe == 3 && n->platz[0].held == 4 && n->platz[1].wahl[0] == 2);
        PRUEFE(!ausText("") && !ausText("lichtental \n{}") && !ausText("{\"fassung\": 1}\n"));
    }
    {  // Tamo kommt nach dem alten Baumriesen dazu
        Stand s;
        PRUEFE(s.frei(0) && s.frei(1) && s.frei(2) && !s.frei(3));
        s.merke("2-5", {false, true, false}, 1);
        PRUEFE(!s.frei(3));
        s.merke("2-5", {true, false, false}, 0);
        s.platz[2].held = 3, s.platz[2].wahl = {0, 1, 2, 1};
        auto n = ausText(alsText(s));
        PRUEFE(n && n->frei(3) && n->platz[2].held == 3 && n->platz[2].wahl[3] == 1);
    }
    {  // ein Spielstand aus 0.12 mit nur drei Helden wird gelesen, für Tamo ist noch nichts gewählt
        schreibe(a, std::string("lichtental 651e362d61c9b72e\n") + ALT_), schreibe(b, "");
        fs::remove(b);
        Ablage q(ordner);
        auto s = q.lade();
        PRUEFE(q.hinweis.empty() && s.zaehler == 7 && s.frei(3));
        PRUEFE(s.alleWaffen && s.waffen(0) == 3 && s.waffe(1) == 0);  // wer schon wählen durfte, behält alle Waffen
        PRUEFE(s.gesehen == 0 && s.platz[0].kleid == (std::array<int, 5>{}));  // Kostüme gibt es erst seit 0.14
        PRUEFE((s.platz[1].wahl == std::array<int, 5>{2, 0, 1, -1, -1}) && s.platz[1].held == 1 && s.platz[1].engel);
        PRUEFE(q.sichere(s) && Ablage(ordner).lade().platz[1].wahl[2] == 1);
    }
    {  // Kostüme: Wiese, Flüsterwald, sechs Notenblätter, irgendein Level auf Hardcore
        Stand s;
        PRUEFE(s.kleidFrei(0) && s.kleider() == 0 && !s.kleidFrei(11) && !s.kleidFrei(-1));
        s.merke("1-5", {false, true, false}, 3);  // nicht geschafft: zählt nicht
        PRUEFE(s.kleider() == 0);
        s.merke("1-5", {true, false, false}, 0);
        PRUEFE(s.kleidFrei(1) && s.kleider() == 1);
        s.merke("2-5", {true, false, false}, 2);
        PRUEFE(s.kleidFrei(2) && !s.kleidFrei(3) && !s.kleidFrei(4));
        s.merke("1-1", {true, false, false}, 3);
        PRUEFE(s.kleidFrei(4) && s.kleider() == 3);
        PRUEFE(s.noten() == 1);  // das Blatt aus 1-5, auch wenn der Versuch nicht geschafft war
        for (const char* n : {"1-1", "1-2", "1-3", "1-4", "2-1"})
            s.merke(n, {true, false, true}, 1), s.merke(n, {true, true, false}, 1);
        PRUEFE(s.kleidFrei(3) && s.noten() == 6);
        s.merke("2-2", {true, true, true}, 1);
        PRUEFE(s.kleidFrei(3) && s.kleider() == 4 && s.noten() == 7);
        s.platz[1].kleid = {1, 0, 4, 2}, s.gesehen = 3;
        auto n = ausText(alsText(s));
        PRUEFE(n && n->platz == s.platz && n->gesehen == 3 && n->kleider() == 4);
        s.platz[1].kleid = {99, -3, 4, 2}, s.gesehen = 77;
        n = ausText(alsText(s));
        PRUEFE(n && (n->platz[1].kleid == std::array<int, 5>{KLEIDER, 0, 4, 2, 0}) && n->gesehen == KLEIDER);
    }
    {  // Bestzeiten der Minispiele: nur schneller zählt, je Stufe getrennt, bleiben beim Speichern
        Stand s;
        PRUEFE(s.rekord("scheibe", 1, 3000) && !s.rekord("scheibe", 1, 3000) && !s.rekord("scheibe", 1, 3500));
        PRUEFE(!s.rekord("scheibe", 1, 0) && s.rekord("scheibe", 1, 2900) && s.rekord("scheibe", 3, 9000) && s.rekord("tennis", 0, 100));
        auto n = ausText(alsText(s));
        PRUEFE(n && n->best == s.best && n->best.at("scheibe") == (std::array<int, 4>{0, 2900, 0, 9000}));
    }
    {  // Testspielstand: alles offen, was es schon hatte, bleibt
        Stand s;
        s.merke("7-1", {true, false, true}, 2);
        for (auto n : {"1-1", "2-5", "4-5", "6-5", "7-1", "7-3", "S-1", ""}) s.allesOffen(n);
        PRUEFE(s.geschafft("1-1") && s.geschafft("7-3") && !s.geschafft("S-1") && s.level.size() == 6);
        PRUEFE(s.frei(3) && s.frei(4) && s.tor[0] && s.diamanten == 2000 && s.plaetze() == 2 && !s.torPruefen());
        PRUEFE(s.level["7-1"].stufe == 2 && !s.level["7-1"].ziele[1] && s.level["6-5"].ziele[2]);
        PRUEFE(s.kaufe(0) && s.anlegen(0, 0) == 1);
        const int rest = s.diamanten;
        s.allesOffen("7-5");
        PRUEFE(s.diamanten == rest && rest < 2000);  // die Kasse füllt sich nicht von selbst nach
        const auto n = ausText(alsText(s));
        PRUEFE(n && n->tor == s.tor && n->diamanten == rest);
    }
    {  // Neu anfangen: alles leer, der alte Stand liegt daneben
        Ablage q(ordner);
        Stand s;
        s.zaehler = 500, s.musik = false, s.stufe = 2;
        s.merke("1-1", {true, true, false}, 1);
        PRUEFE(q.sichere(s) && q.neuAnfangen(s));
        PRUEFE(s.level.empty() && !s.musik && s.stufe == 2);
        auto n = Ablage(ordner).lade();
        PRUEFE(n.level.empty() && n.zaehler == s.zaehler);
        std::ifstream f(ordner + "spielstand-alt.txt");
        auto a = ausText({std::istreambuf_iterator<char>(f), {}});
        PRUEFE(a && a->geschafft("1-1"));
        PRUEFE(q.neuAnfangen(s));  // noch einmal: Der gute alte Stand bleibt aufgehoben
        PRUEFE(s.platz[0].held == 0 && s.platz[1].held == 1 && s.platz[2].held == 2);
        std::ifstream g(ordner + "spielstand-alt.txt");
        auto b = ausText({std::istreambuf_iterator<char>(g), {}});
        PRUEFE(b && b->geschafft("1-1"));
    }
    {  // Ordner fehlt oder ist gesperrt: meldet es, statt abzustürzen
        Ablage q(ordner + "gibt/es/nicht/");
        auto s = q.lade();
        s.merke("1-1", {true, false, false}, 0);
        PRUEFE(!q.sichere(s) && s.zaehler == 0 && s.level.count("1-1"));
    }
    {  // Rüstkammer: eine Waffe, nach Welt 1 zwei, nach Welt 2 alle. Tamo und Klapper kommen mit allen dreien
        Stand s;
        PRUEFE(s.waffen(0) == 1 && s.waffen(2) == 1 && s.waffen(3) == 3 && s.waffen(4) == 3 && s.waffe(0) == -1);
        s.merke("1-1", {true, false, false}, 1);
        PRUEFE(s.waffen(0) == 1 && s.waffe(0) == 0);
        s.platz[0].wahl[0] = 2;
        PRUEFE(s.waffe(0) == 0);  // hängt noch nicht am Ständer
        s.merke("1-5", {true, false, false}, 1);
        PRUEFE(s.waffen(1) == 2 && s.waffe(0) == 1);
        s.merke("2-5", {true, false, false}, 1);
        PRUEFE(s.waffen(1) == 3 && s.waffe(0) == 2);
        // Rucksack: zwei Sorten, die dritte schiebt die ältere hinaus
        PRUEFE((s.platz[0].mit == std::array<int, 2>{0, -1}));
        PRUEFE(s.packe(0, 3) && (s.platz[0].mit == std::array<int, 2>{0, 3}) && s.platz[0].item == 3);
        PRUEFE(s.packe(0, 5) && (s.platz[0].mit == std::array<int, 2>{3, 5}));
        PRUEFE(!s.packe(0, 3) && (s.platz[0].mit == std::array<int, 2>{5, -1}) && s.platz[0].item == 5);
        const auto n = ausText(alsText(s));
        PRUEFE(n && n->platz == s.platz && !n->alleWaffen && n->waffen(0) == 3);
        Stand neu;
        neu.merke("1-1", {true, false, false}, 1), neu.platz[1].wahl[0] = 0;
        const auto m = ausText(alsText(neu));
        PRUEFE(m && !m->alleWaffen && m->waffen(0) == 1);  // wer mit der Rüstkammer anfängt, spielt alles frei
    }
    fs::remove_all(o);
    printf("Spielstand: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
