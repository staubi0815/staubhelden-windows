// Spielregeln. Kennt weder Bild noch Ton noch Konsole. Gleiche Eingaben ergeben gleiche Ergebnisse.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "gleich.h"

namespace sim {
constexpr int MAX_SPIELER = 4, MAX_GEGNER = 64, MAX_GESCHOSSE = 96, MAX_ZONEN = 12, MAX_FALLEN = 12, MAX_WUERFE = 16,
              MAX_GEFAHREN = 48, TAKT = 60;
constexpr float FELD_X = 15.5f, FELD_Z = 9.0f;

struct V2 {
    float x = 0, z = 0;
};
inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.z + b.z}; }
inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.z - b.z}; }
inline V2 operator*(V2 a, float s) { return {a.x * s, a.z * s}; }
float laenge(V2 a);
V2 norm(V2 a);
V2 drehe(V2 blick, V2 hin, float anteil, float hoechstens);  // ein Stück zu „hin“ drehen, auch wenn es genau hinten liegt

struct Zufall {  // eigener Generator, damit jedes Gerät dieselbe Folge haben
    uint32_t s = 1;
    uint32_t n() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    float f(float a, float b) { return a + (b - a) * float(n() % 10000) / 10000.f; }
};

enum class Held : uint8_t { Ritter, Magier, Schuetze, Schnitzer, Klapper };
constexpr int HELDEN = 5;
// Haufen: Staub, der im Weg liegt. Baum: verstaubter Apfelbaum, wirft. Teil: Körper eines Bosses, seine Leiste steht in
// Boss. Wurzel: wandert unter der Erde, drei Treffer lösen sie
enum class Art : uint8_t {
    Knochling,
    Krieger,
    Zauberer,
    Schleim,
    Kobold,
    Topfling,
    Trommelmaus,
    Flatterling,
    Pustepilz,
    Socke,  // kommt immer zu zweit
    Robbe,  // saust auf dem Bauch geradeaus und prallt ab
    Wicht,  // Schneewicht, steht mit anderen übereinander
    Guckguck,  // Rüstung, erstarrt kurz, wenn der Held hinsieht, den sie jagt
    Krabbe,    // Schnappkrabbe, hält einen Helden fest
    Buddler,   // wühlt sich unter dem Sand heran
    Murmel,    // Magmurmel, zerplatzt in immer kleinere
    Kaefer,    // Glutkäfer, glüht auf und kühlt ab
    Lunte,     // Bombenträger, rennt heran. Getroffen fliegt er davon und knallt bei seinen Freunden
    Kipp,      // Kippstein, hüpft heran und fällt um. Dann muss man ihm auf den Rücken springen
    Golem,     // langsam und stark, nach jedem Angriff aus der Puste
    Troll,     // seine Keule bleibt stecken. In Ruhe gelassen nascht er sich gesund
    Magus,     // großer Magier, springt durch die Luft und stellt Trugbilder auf
    Schuetz,   // großer Bogenschütze, sein Pfeil trifft auch die eigenen Leute
    Hexe,      // stellt einen Kessel auf, aus dem Schleime hüpfen
    Kessel,    // steht nur da und kocht
    Schatz,    // Schatzkobold, rennt mit der Beute davon
    Skorpion,  // Rollskorpion, sticht. Von Weitem rollt er als Rad im Bogen heran
    Loewe,     // Ameisenlöwe, sitzt in seinem Trichter. Nur Geworfenes holt ihn heraus
    Mumie,     // Wickelmumie, von vorn dick eingepackt. Am losen Bandende zieht man sie zum Kreisel
    Kroko,     // Stammkrokodil, rollt quer heran. Nach dem Schnapper hält ihm einer das Maul zu
    Knoten,    // Knotenschlange, ihr Leib versperrt den Weg. Kreuzt ihr Kopf ihn, ist sie verknotet
    Nebelgeist,  // nur im Licht zu fassen
    Kroete,      // Zungenkröte. Verschluckt sie einen Freund, ist sie kugelrund
    Schwarm,     // Fledermausschwarm. Kein Hieb trifft ihn, erst der Klang eines Kristalls holt ihn herunter
    Schnecke,    // Tropfsteinschnecke: klebt an der Decke, fällt Haus voran und steckt dann kopfüber fest
    Maulwurf,    // Karrenmaulwurf: schiebt eine Schubkarre voll Steine, rennt geradeaus und kippt um
    Igel,        // Kristalligel: schießt seine Stacheln ab, danach ist er nackt
    Spinne,      // Ballonspinne: schwebt am Faden, sinkt herab und wickelt ein. Aus der Luft oder mit einem Schuss plumpst sie auf den Rücken
    Kugelblitz,  // schwebt, springt einen Helden an und gleich zum Nächsten. Hiebe schubsen ihn nur, am Ableiter entlädt er sich
    Hagelritter,  // Panzer aus Eis. Nur ein zurückgeschlagenes Hagelkorn knackt ihn, danach friert er wieder zu
    Papierdrache,  // schwebt zu hoch. Einer hält seine Schnur fest, dann hängt er unten
    Haufen,
    Baum,
    Berg,  // Staubberg der Riesenparade, nur ein Riese stampft ihn platt
    Ball,  // Goldapfel, Tennisapfel oder kugelrunder Schleim: Schläge schießen ihn weg
    Wagen,  // Rammwagen vor dem Tor, mit mehreren Stockwerken ein Turm
    Teil,
    Wurzel
};
constexpr int ARTEN = 41;                      // davon sind so viele echte Gegner mit eigenen Werten
using Schar = std::array<int, ARTEN>;          // Zahl je Gegnerart
extern const char* const GEGNER_NAMEN[ARTEN];  // so heißen sie in den Daten
inline bool steht(Art a) { return a >= Art::Haufen && a <= Art::Wagen; }    // Ziel für Schläge, aber kein Gegner
inline bool schwer(Art a) { return a == Art::Krieger || a == Art::Kipp || a == Art::Golem || a == Art::Troll || a == Art::Magus || a == Art::Kessel || a == Art::Kroko || a == Art::Knoten || a == Art::Hagelritter || a >= Art::Teil; }  // lässt sich kaum schieben und unterbrechen
inline bool riesig(Art a) { return a >= Art::Golem && a <= Art::Schatz; }  // von Haus aus groß oder besonders
inline bool kugelt(Art a) { return a == Art::Pustepilz || a == Art::Lunte; }  // ein Schlag schießt ihn davon
enum class Stufe : uint8_t { Leicht, Mittel, Schwer, Hardcore };
constexpr int STUFEN = 4;
enum class El : uint8_t { Kein, Feuer, Eis, Licht, Bombe };
enum class Ha : uint8_t { Nah, Pfeil, Zauber, Knall, Neben };  // womit getroffen wurde. Neben: Folgeschaden ohne Kombi
// Fester Baum: jeder Held hat drei Richtungen, gewählt beim ersten Aufstieg.
enum { KLINGE, HAMMER, WAECHTER };
enum { FEUER, EIS, LICHT };
enum { SCHARF, NETZ, BOMBE };
enum { DONNER, HERZ, KRAFT };  // Tamos Totems, er hat immer alle drei dabei
enum { WERFER, SCHELM, KEGLER };
// Kombis: ein Held bereitet vor, ein anderer löst aus
enum class Ko : uint8_t { Splittern, Dampf, Volltreffer, Feuerball, Funkenflug };

struct HeldWerte {
    int leben, schaden, takt, spezialSchaden;
    float tempo, reichweite, spezialRadius, ruestung;  // ruestung: Anteil des Schadens, der abprallt
};
struct WaffeWerte {
    int schaden, letzter, takt, wirk, folge, betaeubt;
    float reichweite, kegel, stoss;
};
// Alle übrigen Kampfwerte, in werte.json unter „kampf"
#define KAMPF_LISTE(X)                                                                                                 \
    X(laden)                                                                                                           \
    X(laden_hammer)                                                                                                    \
    X(laden_tempo)                                                                                                     \
    X(kraft_radius)                                                                                                    \
    X(kraft_schaden)                                                                                                   \
    X(klinge_radius)                                                                                                   \
    X(klinge_schaden)                                                                                                  \
    X(beben_radius)                                                                                                    \
    X(beben_schaden)                                                                                                   \
    X(beben_betaeubt)                                                                                                  \
    X(stich_weite)                                                                                                     \
    X(stich_schaden)                                                                                                   \
    X(schild_tempo)                                                                                                    \
    X(schild_fenster)                                                                                                  \
    X(schild_haelt) X(schild_aus) X(schild_knall) X(schild_weit) X(serie_mehr) X(muerbe_mehr)                          \
    X(schild_betaeubt)                                                                                                 \
    X(schild_schutz)                                                                                                   \
    X(waechter_schutz) X(stoss_pause) X(stoss_betaeubt) X(stoss_schaden) X(rennen) X(sprung_pause) X(orb_kraft) X(kugel_radius) X(licht_schaden) X(licht_kugel) X(faecher_kraft) X(faecher_winkel) X(roll_schaden) X(roll_weit) X(roll_betaeubt) \
        X(feuer_brand) X(feuer_radius) X(feuer_schaden) X(eis_langsam) X(eis_treffer) X(eis_dauer) X(eis_radius)       \
            X(eis_schaden) X(licht_treffer) X(licht_radius) X(licht_heilt) X(kuppel_radius) X(kuppel_dauer)            \
                X(arm_weit_voll) X(arm_kraft) X(kegel_dauer) X(kegel_kurz) X(haufen_lockt) X(haufen_dauer) X(haufen_radius) X(haufen_schaden) X(haufen_pause) X(buh_betaeubt) X(luft_ab) X(luft_doppelt) X(luft_schwer) X(luft_fall) X(luft_kurz) X(luft_schlag) X(luft_radius) X(sturz_schaden) X(sturz_radius) X(sturz_betaeubt) X(hammer_welle) X(hammer_wurf) X(hammer_ruhe) X(speer_eng) X(speer_hart) X(hagel_schaden) X(huepf_schaden) X(huepf_hoch) X(grab_tempo) X(grab_kurz) X(grab_lang) X(grab_pause) X(grab_schaden) X(grab_radius) X(grab_welle) X(lauf_runa) X(lauf_pimm) X(lauf_finn) X(lauf_tamo) X(lauf_klapper) X(lauf_spur) X(pfad_schaden) X(pfad_schutz) X(pfad_stern) X(pfad_gegner) X(huelle_zeit) X(bruch_herz) X(bruch_not) X(bruch_stern) X(bruch_kraft) X(bruch_item) X(last_krug) X(last_kiste) X(last_fass) X(last_radius) X(last_weit) X(last_betaeubt) X(last_tempo) X(item_herzen) X(item_wolke) X(item_zeit) X(item_pause) X(item_pause_hart) X(stink_takt) X(helfer_zeit) X(helfer_schaden) X(helfer_pause) X(trank_zeit) X(kuppel_pause) X(kuppel_haelt) X(wolken_wucht) X(kuppel_licht) X(kreis_dauer) X(pfeil_kraft) X(scharf_kraft)          \
                    X(markiert_dauer) X(markiert_mehr) X(wurf_weite) X(wurf_pause) X(bombe_radius) X(bombe_schaden)    \
                        X(meister_radius) X(meister_schaden) X(meister_pause) X(netz_radius) X(netz_dauer)             \
                            X(netz_schaden) X(netz_pause) X(kombi_splittern) X(kombi_dampf) X(kombi_volltreffer)       \
                                X(kombi_feuerball) X(kombi_funkenflug) X(kombi_pause) X(retten) X(retten_weite)        \
                                    X(retten_magier) X(retten_licht) X(lern_kraft) X(lern_haerte) \
                                        X(saft_radius) X(saft_heilt) \
    X(pfahl_radius) X(pfahl_ruhe) X(pfahl_pause) X(donner_schaden) X(donner_betaeubt) X(donner_ruhe)  \
    X(pfahl_selbst) X(pfahl_halb) X(pfahl_freund) X(pfahl_weit) X(totem_zeit) X(totem_takt) X(totem_gross) X(totem_heilt) X(hart_pfahl) X(hart_ruhe)                                                                                        \
        X(riese_zeit) X(riese_gross) X(riese_tempo) X(riese_radius) X(riese_schaden) X(riese_tritt) X(riese_wankt)     \
        X(stern_zeit) X(stern_tempo) X(stern_schaden) X(stern_leihen) X(stern_wankt)                                   \
        X(herz_schaden) X(herz_vorrat) X(herz_nach) X(donner_gross) X(mut_schaden) X(mut_gross) X(mut_dauer) X(mut_kraft) X(mut_tempo) X(trommel_radius) X(trommel_schaden)
struct KampfWerte {
#define X(n) float n = 0;
    KAMPF_LISTE(X)
#undef X
};
struct GegnerWerte {
    int leben, schaden, ansage, pause;
    float tempo, reichweite;
};
// Drei Wege, nach jeder geschafften Welle der Arena ein Punkt. Jede dritte Stufe bringt etwas, das man sieht. Plan: docs/WEGE.md
enum class Pf : uint8_t { Angriff, Spezial, Schutz };
constexpr int PFADE = 3, PFAD_STUFEN = 12, KANN = 12;
enum class Kann : uint8_t { Groesser, Dritter, Glut, Meister, Weiter, Rueckenwind, Echo, Geschenkt, Huelle, Dornen, Freund, Goldherz };  // je Weg vier, in dieser Reihenfolge
// Im Abenteuer lernt jeder Held nach diesen Leveln etwas davon dazu und behält es, docs/LERNEN.md
constexpr int LERNEN = 6;
constexpr const char* LERN_NACH[LERNEN] = {"1-3", "2-3", "3-3", "4-3", "5-3", "6-3"};
inline int lernZahl(const std::string& nummer) {  // so viel hat man gelernt, wenn man in diesem Level ankommt
    int n = 0;
    for (const char* l : LERN_NACH) n += nummer[0] == 'W' || (nummer < "A" && l < nummer);  // Arena „A", Menüspiele „S": nichts. Wolken: alles
    return n;
}
constexpr Kann LERNT[HELDEN][LERNEN] = {{Kann::Dritter, Kann::Dornen, Kann::Groesser, Kann::Rueckenwind, Kann::Meister, Kann::Freund},
                                        {Kann::Dritter, Kann::Weiter, Kann::Glut, Kann::Echo, Kann::Freund, Kann::Geschenkt},
                                        {Kann::Dritter, Kann::Rueckenwind, Kann::Groesser, Kann::Geschenkt, Kann::Glut, Kann::Meister},
                                        {Kann::Weiter, Kann::Dritter, Kann::Huelle, Kann::Echo, Kann::Dornen, Kann::Goldherz},
                                        {Kann::Dritter, Kann::Dornen, Kann::Weiter, Kann::Huelle, Kann::Echo, Kann::Goldherz}};
struct AufstiegWerte {
    int erste, mehr, herz;  // Punkte bis zum ersten Herz, Zuwachs je Herz, halbe Herzen je Mal
    Schar gegner;                       // Punkte je Gegnerart
    std::array<int, HELDEN> held;       // eigene Punkte je Heldenart in Prozent, damit alle ähnlich viele sammeln
};
struct StufeWerte {
    float schaden, leben, ansage, anzahl, tempo;
    int angreifer;
    std::array<float, 4> team;  // Schaden mal je Spielerzahl. Freunde befreien einander, das gleicht Hardcore hier aus
    // Arena, von Welle 1 bis Welle 30 gleichmäßig: so viele kommen, so hart hauen sie, und um so viel mehr je weiterem Spieler
    float anzahlAb = 1, anzahlBis = 1, wuchtAb = 1, wuchtBis = 1, wuchtTeam = 0;
    int arenaAngreifer = 0;  // 0: so viele wie im Abenteuer
    float arenaAnsage = 1;   // mal der Ansagezeit
};
// ---------- Superkräfte ----------
enum class Kr : uint8_t { Keine, Riese, Stern, Zeit };
constexpr int KRAEFTE = 3;
struct Kugel {  // schwebt am Kampfplatz, wer hineinläuft, hat die Kraft
    bool lebt = false, alle = false;  // alle: Riesenparade, eine Kugel für die ganze Gruppe
    Kr art = Kr::Keine;
    V2 pos;
    int t = 0;
};
constexpr int KRAFT_BALD = 120;  // so lange vorher blinkt es
// Riesenparade: Kugel holen, Staubberge platt stampfen, zum Schluss den Riesenknochling
constexpr int PARADE_RUNDEN = 2;
enum class PZ : uint8_t { Aus, Kugel, Berge, Pause, Riese };
struct Parade {
    PZ z = PZ::Aus;
    int t = 0, runde = 0, riese = -1;
};
constexpr int STAMPF_WIRK = 11, STAMPF_ENDE = 24, STAMPF_ZUSAMMEN = 26;
// ---------- Bälle ----------
enum class BS : uint8_t { Gold, Apfel, Riesig, Schleim, Dick };  // Apfel und Riesig fliegen, die anderen rollen
constexpr float BALL_R[5] = {.45f, .45f, .95f, .55f, 1.05f}, DING_R = 1.2f;
constexpr float BALL_RAND = 2.1f;  // so nah am Rand bleibt keine Kugel liegen
enum class SA : uint8_t { Keins, Tennis, Billard, Katapult, Talfahrt, Ritt, Krake, Busch, Bruecke, Schlitten, Licht, Rollen, Schlacht, Glocken, Fussball, Wuermchen, Scheibe, Kugel, Kristalle, Orgel, Hof, Armbrust, Geschwader, Loecher, Mauer, Suppe, Teller, Ponyjagd, Garten, Planken, Floss, Strandgut, Tauchen, Spiegel, Feuer, Schiff, Sandburg, Flucht, Loren, Eimer, Frost, Feuerwerk, Zugleich, Drachenflug, Jux, Teppich, Huetchen, Kegeln, Sphinx, Froschmaul, Laterne, Sumo, Zaehne, Buddeln, Gluehkinder, Pst, Dorfnot, Zugabe };  // eigenes Spiel auf einem Kampfplatz
constexpr int SPIELE = 58;       // samt Keins
const char* spielName(SA a);
struct Spiel {
    SA art = SA::Keins;
    int t = 0, runde = 0;            // t: Takte seit der letzten Runde oder dem letzten Ball
    int dauer = 0;                   // wer lange braucht, bekommt mehr Zielhilfe
    int kette = 0, letzter = -999;   // Kugeln kurz hintereinander im Brunnen
    int wen = -1, wurf = 0, schlaege = 0;  // wer zuletzt an der Reihe war, wie lange der Riesenapfel schon fliegt
    float eile = 0;                        // gemeinsame Fahrt: So viele der Menschen halten R, 1 = alle
    uint8_t eilt = 0;                      // je Held ein Bit
    std::array<int, 4> verzogen{};         // Apfel-Tennis: viel zu früh geschlagen, so lange klappt kein Schlag
    uint8_t gemerkt = 0;                   // etwas zu früh gedrückt: Der Schlag kommt im richtigen Augenblick
};
constexpr float FAHRT_RUNDE = 96;  // so lang ist einer der drei Abschnitte
constexpr float FAHRT_RAMPE = 7.44f, FAHRT_KANTE = 2.1f;  // Länge und Höhe der Sprungrampe am Ende
enum class FD : uint8_t { Fels, Stamm, Schleim, Stern, Kuchen };
struct Hindernis {
    FD art;
    V2 pos;
    bool weg = false;
    int t = 0;  // Kuchen: unter 0 noch in der Luft. Stamm: unter 0 schon darübergeholpert
    V2 von;
};
struct Fahrt {  // Karren ohne Bremse
    float tempo = 0, quer = 0, schwung = 0;
    int hops = -1, ruhe = 0;     // hops: Takte in der Luft
    int bereit = -1, merkt = 0;  // wer kurz vor dem Landen schon wieder gedrückt hat, und wie lange das noch gilt
    bool zwei = false;           // zum zweiten Mal in der Luft abgestoßen, wie zu Fuß
    float ab = 0;                // aus dieser Höhe
    std::array<int, 4> jubelt{};
    bool flug = false, aus = false;  // großer Sprung am Ende, danach rollt er aus
    int wackelt = 0, umgekippt = 0, patzer = 0, sterne = 0, seit = 999;  // seit: Takte seit dem letzten Rums
    std::array<float, 4> lehnt{};
    std::vector<Hindernis> strecke;
};
// Wanderndes Gebüsch: drei Abschnitte, eine Eule passt auf
constexpr float BUSCH_AB = 6, BUSCH_RUNDE = 28;
// je Abschnitt zwei Eulen
constexpr float BUSCH_STILL = .95f;  // langsamer fällt niemandem auf
enum class EU : uint8_t { Weg, Ansage, Schaut };
constexpr int BUSCH_HATSCHI = 60;  // so lange kitzelt es am Ende in allen Nasen
enum HappenArt { HP_KEKS, HP_APFEL, HP_KUCHEN, HP_TORTE };
struct Leckerei {  // geklaute Leckerei am Weg
    V2 pos;
    int art = HP_KEKS;
    bool weg = false;
};
struct Schlaefer {  // Nachtwächter, der neben seiner Torte eingeschlafen ist
    V2 pos;
    int murmelt = 0;
};
constexpr float BG_R = 1.55f;  // so nah streift der Busch eine Glocke
struct BuschGlocke {  // hängt am Stock (a = b) oder läuft mit einem Glockenkäfer von a nach b
    V2 a, b;
    int ruht = 0;  // klingt noch aus, so lange ist sie harmlos
    bool laeuft() const { return a.x != b.x || a.z != b.z; }
};
struct Busch {
    V2 pos, v;
    float weg = 0;
    int blaetter = 0, voll = 0, patzer = 0;
    int erwischt = 0, fertig = 0, gesehen = 0;
    EU eule = EU::Weg;
    int t = 0, dauer = 0, wo = 0;            // wo: welche Eule gerade aufpasst
    bool finte = false, getaeuscht = false;  // dreht sich nur halb um
    std::array<V2, 4> schiebt{};
    std::array<int, 4> dabei{};  // hat gerade eben noch geschoben
    std::array<int, 4> ruft{};  // so lange hört man sein Tier noch
    bool gerufen = false;       // beim letzten Blick hat schon einer miaut
    int satt = 0;               // so viele Leckereien
    std::vector<Leckerei> happen;
    std::vector<Schlaefer> waechter;
    std::vector<BuschGlocke> glocken;
    int geklingelt = 0;
    V2 glocke(const BuschGlocke& g, int takt) const;
};
// Schleimritt: alles hüpft über den Teich
constexpr int RITT_INSELN = 7;
constexpr V2 RITT_INSEL[RITT_INSELN] = {{0, .3f}, {-10.5f, -4.4f}, {-11, 4.2f}, {10.6f, -4.4f}, {11, 4.2f}, {-4, -5.4f}, {4.2f, 5.4f}};
constexpr float RITT_BUMS = 3.4f;  // so weit reicht die Welle, wenn der Hauptmann landet
struct Hops {
    int t = -1, dauer = 1;  // t < 0: sitzt
    V2 von, nach;
    float hoehe(float h) const { return t < 0 ? 0 : h * 4 * (float(t) / dauer) * (1 - float(t) / dauer); }
};
struct Reiter {
    Hops h;
    int ladung = 0, ruhe = 0, wackelt = 0, federt = 0;
    bool gross = false, purzelt = false;  // purzelt: umgeworfen, diese Landung fängt niemanden
};
struct RittKobold {
    V2 pos, blick{0, 1};
    Hops h;
    int spruenge = 0, rast = 0, angst = 0, gefangen = 0;  // rast: ganz außer Puste, jetzt fangen!
};
struct RittChef {
    bool da = false;
    V2 pos, blick{-1, 0}, ziel;
    Hops h;
    int t = 0, zaehlt = 0, rast = 0, leben = 0, voll = 1, blitz = 0;
};
struct Ritt {
    std::array<Reiter, 4> reiter;
    std::vector<RittKobold> kobold;
    RittChef chef;
    int soll = 0, geholt = 0, offen = 0, frist = 0, zeit = 0, ende = 0, patzer = 0;
    bool geschafft = false;
};
// Moorkrake: am Arm ziehen, Pfeffer ins Maul
constexpr float MOOR_X = 6.6f, MOOR_Z = 4.4f, PFEFFER_WEIT = 12.5f;  // Tümpel, von hier wirft der Computer
enum class AZ : uint8_t { Weg, Ansage, Liegt, Zurueck, Greift, Haelt };
struct KrakeArm {
    AZ z = AZ::Weg;
    int t = 0, dauer = 1, wen = -1, zerrt = 0, zieht = 0;  // zieht: wer gerade zieht, als Bits
    V2 fuss, spitze;
    float zug = 0;  // 0 … 1: gleich gibt er nach
};
struct Krake {
    V2 ort;
    int maul = 0, maulZeit = 1, happen = 0, soll = 1;  // maul: so lange steht es noch offen
    int niest = 0, kitzel = 0, mampft = 0, spuckt = 0, pause = 0, zug = 0, wen = -1;
    bool frei = false;
    std::array<KrakeArm, 3> arm;
};
// Brückenbauer: drei Bäche, je zwei Steine nebeneinander, im letzten fehlt vorn noch ein Fels
constexpr float BR_RUNDE = 30, BR_BACH = 13, BR_SPALTE = 2.4f, BR_BREIT = 1.9f, BR_FELS = 3.2f;
constexpr int BR_SPALTEN[3] = {3, 4, 4};
constexpr float STEIN_PLATZ = -3, STEIN_FREUND = -4;  // so fliegt ein Stein auf die Brücke oder zu einem Freund
struct Bach {
    float a = 0, b = 0;  // Ufer links und rechts
    int spalten = 0;
    std::array<int8_t, 8> liegt{};  // 1 ein Stein, 2 eine breite Platte
    bool fels = false, fertig = false;
};
struct Bruecke {
    bool da = false;
    float mitte = 0;
    std::array<Bach, 3> bach;
    int nr = 0, frist = 0, zeit = 1, flut = 0, warte = 0, fertig = 0, froschPause = 0;
    V2 fels;
    float tempo = 0, rollt = 0;
    int schiebt = 0;  // wer gerade schiebt, als Bits
};
// Schlittenfahrt: jeder auf seinem eigenen, hinter allen rollt eine riesige Schneekugel her
constexpr float SCHL_AB = 10, SCHL_RUNDE = 90, SCHL_LANG = SCHL_AB + 3 * SCHL_RUNDE + 30, SCHL_BREIT = 14;
constexpr float SCHL_FLUG = 13.2f;  // so schnell geht es von der Schanze nach oben
enum class SD : uint8_t { Fels, Stamm, Robbe, Stern, Schanze };
struct SchlDing {
    SD art;
    V2 pos;
    float v = 0;  // Robbe: quer über die Bahn
    bool weg = false;
};
struct SchlTor {  // zwei Fahnen, dazwischen hindurch
    float x = 0, z = 0, halb = 2;
    int wer = 0;      // wer hindurch ist, als Bits
    int stand = 0;    // 0 kommt noch, 1 geschafft, 2 alle zusammen, 3 verpasst
    int t = 0;
};
struct Rodler {
    V2 pos, v;
    int wackelt = 0, kugel = 0, schutz = 0;  // kugel: so lange klebt er noch in der Schneekugel
    float klebt = 0;                         // Winkel, unter dem er darin steckt
    float schwung = 1;                       // Vorrat für R, 0 … 1
    bool rast = false, leer = false;         // leer: erst loslassen, dann geht es wieder
    bool flug = false;                       // im großen Satz von der Schanze oder aus der Kugel
};
struct Schlitten {
    float x = 0, tempo = 0, abstand = 13, mehr = 0, dreht = 0;  // abstand: vom Feld der Rodler bis zur Vorderkante der Kugel. mehr: so weit fällt sie gleich noch zurück
    std::array<Rodler, 4> r;
    std::vector<SchlTor> tore;
    std::vector<SchlDing> strecke;
    int sterne = 0, zusammen = 0, patzer = 0, alle = 0, aus = 0, geplatzt = 0;  // alle: alle stecken in der Kugel
    float kugelR(int runde) const { return 2.7f + .4f * float(std::min(runde, 4)); }
    float kugelX(int runde) const { return x - abstand - kugelR(runde); }  // Mitte
};
// Trag das Licht: drei Abschnitte, am Ende jedes eine große Feuerschale vor einer Eiswand
constexpr float LI_RUNDE = 42, LI_FEUER = 38, LI_WAND = 42, LI_LANG = 3 * LI_RUNDE + 4, LI_STOSS = 3, LI_TAUT = 2.1f, LI_PUST = 5.5f;
constexpr int LI_FLUG = 26, LI_JE = 4;  // je Abschnitt so viele Schalen, die letzte ist groß
enum class LZ : uint8_t { Schale, Hand, Fliegt, Boden };  // wo Funkel gerade ist
enum class WZ : uint8_t { Ruhe, Ansage, Weht };
struct Licht {
    bool da = false;
    int platz = -1;  // welcher Kampfplatz, -1: in diesem Level gibt es das nicht
    float mitte = 0;
    LZ z = LZ::Schale;
    int t = 0, wer = -1;
    float kraft = 1;  // 0 … 1, bei 0 geht er aus
    V2 ort, von;
    int nr = 0, letzte = 0, funken = 0, boten = 0;  // Abschnitt, letzte brennende Schale, so oft darf er noch ausgehen, war schon aus
    WZ wz = WZ::Ruhe;
    int wt = 0, dauer = 0, pause = 0, boeen = 0;
    V2 wind{0, 1};  // dorthin weht es
    int schutz = 0;  // wer ihn gerade abhält, siehe lichtSchutz
    bool haende = false;
    int ruht = 0;  // so lange tut der Träger schon nichts
    int ruhe = 0, gegner = 0, gegnerPause = 0, taut = 0, aus = 0, fertig = 0;
    bool pusten = false;  // zuletzt fachen alle das Dorffeuer an
    float glut = 0;
    std::array<int, 4> fern{}, pust{};
    bool gross(int k) const { return k && k % LI_JE == 0; }
};
// Die große Kugel: gemeinsam eine Schneekugel rollen. Sie wächst im frischen Schnee, Gegner bleiben daran kleben. Drei
// Mauern der Wichte bricht sie nur, wenn sie groß genug ist. Beim Wichtelturm rollt sie noch einmal
constexpr float RO_RUNDE = 42, RO_AB = 9, RO_LANG = 3 * RO_RUNDE + 10, RO_KLEIN = .7f, RO_MAX = 3.f, RO_SOLL[3] = {1.35f, 2.f, 2.65f};
constexpr int RO_KLEBT = 90;  // so lange steckt ein Held darin, den sie erwischt
struct Rollkugel {
    bool da = false;  // rollt gerade irgendwo
    int platz = -1;   // welcher Kampfplatz der Weg ist, -1: in diesem Level gibt es das nicht
    V2 pos, v;
    float r = RO_KLEIN;
    int nr = 0;       // so viele Mauern sind schon weg
    int schiebt = 0;  // wer gerade schiebt, als Bits
    std::array<int, 4> klebt{}, fern{};
    int gx = 0, gz = 0;
    std::vector<int> schnee;  // je Quadratmeter: ab diesem Takt liegt hier wieder frischer Schnee
    int prall = 0, klein = 0, gegner = 0, gegnerPause = 0, wurf = 0, gefangen = 0;
    int zeit = 0, frist = 0;  // frist 0: die Sonne hat alle Zeit der Welt
    int patzer = 0, weg = 0, fertig = 0;  // weg: gerade geschmolzen
};
// Zwei Wege: Eine Schlucht teilt die Gruppe, und mit Schneebällen helfen sich beide Seiten hinüber. Was auf der eigenen Seite im
// Weg ist, erreichen nur die Freunde drüben: Zielscheiben an den Toren und Wichte hinter Schneeburgen
constexpr float SB_AB = 9, SB_RUNDE = 26, SB_LANG = 2 * SB_AB + 3 * SB_RUNDE, SB_TIEF = 2.4f, SB_WEIT = 15, SB_TRIFFT = 1.15f, SB_SPRENGT = 2.3f;
constexpr int SB_GROSS = 34, SB_MANN = 480;  // so lange hält man A für die große Kugel, so lange ist man höchstens Schneemann
enum class SB : uint8_t { Nichts, Burg, Scheibe, Freund, Flocke };  // was ein Schneeball treffen kann
struct Schneeburg {
    V2 pos;
    int seite = 0, wichte = 0;  // Seite: 0 Norden, 1 Süden
    bool oben = false;
    int t = 0, wackelt = 0, warf = 0;
};
struct Scheibe {
    V2 pos;
    int treffer = 0, soll = 3, dreht = 0, an = 0;  // dreht: gerade getroffen. an: so lange leuchtet sie noch (letztes Tor)
    bool offen = false, zu = false;                // zu: Die Wichte dieser Seite halten noch ein Brett davor
};
struct Schneewurf {
    bool lebt = false, gross = false;
    V2 von, nach;
    int t = 0, dauer = 1, wer = -1;  // wer: 0 bis 3 Helden, 4 der Oberwicht, -1 ein Wicht
    SB art = SB::Nichts;
    int nr = -1;
};
struct Schlacht {
    int platz = -1, nr = 0;
    float ab = 0, mitte = 0;  // hier beginnt der erste Abschnitt, hier verläuft die Schlucht
    std::array<int, 4> seite{-1, -1, -1, -1}, schicht{}, schmilzt{}, mann{}, ladung{}, will{}, ruhe{}, warf{}, fern{}, ruht{};
    std::vector<Schneeburg> burg;
    std::array<Scheibe, 2> scheibe;             // je Seite, immer die am nächsten Tor
    std::array<std::array<int, 2>, 8> tor{};    // seit so vielen Takten offen, 0: zu
    std::array<Schneewurf, 40> wurf;
    int spiegel = -1, spWarf = 0, spGross = 0, spHilft = 0;  // spiegel: Diesem Helden macht der Oberwicht drüben alles nach
    V2 ober, oberBlick{0, 1};
    int patzer = 0, alle = 0, fertig = 0, frist = 0;
    float torX(int k) const { return ab + (k + 1) * SB_RUNDE - 1; }
};
// Wichtelturm: zwei Türme in der zweiten Hälfte, die Polonaise ist eine Schlange aus Wichten
constexpr int WT_GLIEDER = 9;
constexpr float WT_ABSTAND = .95f;
struct Wichtelturm {
    struct Zug {
        std::vector<V2> spur;  // hier lief der Vorderste entlang
        V2 vor{1, 0};
        int glieder = 0, getroffen = 0;  // wen sie gerade erst umgerannt haben, als Bits
        V2 glied(int k) const {
            const size_t w = size_t(k * WT_ABSTAND / .1f);
            return spur.empty() ? V2{} : spur[spur.size() - 1 - std::min(w, spur.size() - 1)];
        }
    };
    std::array<Zug, 2> zug;
    bool laeuft = false;            // gerade Polonaise
    std::array<V2, 2> kippt{};      // dorthin fällt der Turm, sonst 0
    std::array<int, 2> liegt{};     // so lange liegt er noch
    int neu = 0;                    // bis zur nächsten Schneekugel
};
// Glockenspiel: acht Platten in zwei Reihen, unten c d e f, oben g a h c
constexpr int GS_TOENE = 8;
constexpr float GS_WEIT = 2.7f, GS_R = 1.1f, GS_GLOCKE = 2.6f, GS_TIEFER = 2.6f;  // Abstand und Radius der Platten, Glocke ab dem Rand
struct Klangnote {
    int wann = 0;
    int8_t ton = 0, wer = -1;  // wer: gedachter Held, -1: das spielen die Wichte
    int8_t z = 0;              // 0 kommt noch, 1 getroffen, 2 genau, 3 verpasst, 4 von Wichten gespielt
    bool stimme = false;       // gehört zur zweiten Stimme
};
struct Glocken {
    V2 mitte;
    int t = 0, pause = 0, vor = 98, fenster = 18, lang = 32;  // t: Takte seit dem ersten Schlag, vorher negativ
    float schlag = 32;                                        // Takte je Schlag
    std::vector<Klangnote> note;
    int eis = 3, soll = 0, getroffen = 0, kette = 0, versuch = 0, fertig = 0;  // eis: so viele Schichten sind noch da
    int gelang = 2;                                                            // letzte Strophe: 0 noch einmal, 1 gut, 2 dazu eine Schicht weg
    std::array<int, 4> schlug{};
    std::array<int, GS_TOENE> klingt{};
};
// W-6 „Die Zugabe", chor.cpp
constexpr int CH_LANG = 32;  // Schläge je Teil
constexpr float CH_WEIT = 3.4f, CH_R = 1.15f;
struct ChorNote {
    int wann = 0;
    int8_t ton = 0, wer = 0, z = 0;  // wer: der wievielte Held. z: 0 kommt noch, 1 getroffen, 2 genau, 3 still geblieben
};
struct Chor {
    bool da = false;
    int t = 0, pause = 0, vor = 88, fenster = 14, soll = 0, getroffen = 0, kette = 0, fertig = 0;
    float schlag = 33;
    std::vector<ChorNote> note;
    std::array<int, 4> schlug{}, klingt{};
};
// Fußball gegen die Knochlinge
constexpr int FB_MAX = 8, FB_SOLL = 3;
constexpr float FB_TOR = 2.6f, FB_LINIE = 1.6f, FB_R = .42f;  // halbe Torbreite, Torlinie ab dem Rand, Ball
struct Kicker {
    V2 pos, v, platz, blick{-1, 0};
    int purzel = 0, holt = 0;  // purzel unter 0: gerade aufgestanden. holt: gleich schießt er
    bool huete = false;
};
struct Fussball {
    std::array<Kicker, FB_MAX> k;
    int n = 0;
    V2 ort, v;
    float y = 0, vy = 0;
    int wer = -1, ruhe = 0, feuer = 0, still = 0;  // wer: Held, ab 10 ein Knochling. ruhe: gerade erst getreten
    int pause = 0, jubel = 0, tore = 0, gegen = 0, fertig = 0, versuch = 0, letzter = -1;  // jubel unter 0: sie
    V2 fleck;        // hier war der Ball zuletzt, bevor er weiterkam
    int klemmt = 0;  // so lange kommt er schon nicht mehr davon weg
    uint8_t holt = 0;  // je Held ein Bit: hat am Ball A gedrückt, der Schuss kommt beim Loslassen
};
// Glühwürmchen fangen
constexpr int WU_MAX = 40, WU_FALTER = 6, WU_SCHWEIF = 6;
struct Wurm {
    V2 pos, v;
    float ph = 0;
    int wer = -1, nr = 0, t = 0, ruhe = 0;  // wer: -1 frei, Held, 10 + Laterne, 20 + Falter. nr: Platz im Schweif
    bool da = false;
};
struct Falter {
    V2 pos, blick{0, 1}, weg;
    int z = 0, t = 0, zielt = 0;  // z: 0 weg, 1 kommt, 2 flieht mit Beute, 3 hat einen Klaps bekommen
};
struct Wuermchen {
    std::array<Wurm, WU_MAX> w;
    std::array<Falter, WU_FALTER> f;
    std::array<int, 4> lampe{}, voll{};
    int n = 0, uhr = 0, kommt = 0, versuch = 0, fertig = 0, wind = 0;  // wind: gleich pustet er die Laternen aus
};
constexpr float DS_RADIUS = 8.8f, DS_INNEN = 4.4f, DS_LICHT = 1.45f;  // Drehscheibe, innerer Ring, Lichtkreis
struct Rollfass {
    V2 pos, r{1, 0};
    int z = 0, t = 0;  // z: 0 weg, 1 kommt gleich, 2 rollt
    float weg = 0;
};
struct Drehscheibe {
    std::array<float, 2> winkel{}, v{};  // außen, innen
    std::array<V2, 4> licht;
    std::array<int, 4> besetzt{-1, -1, -1, -1};  // wer steht darin
    std::array<Rollfass, 6> fass;
    int lichter = 0, ton = 0, toeneAlle = 0;  // toeneAlle: über alle Runden
    int pause = 0, uhr = 0, kommt = 0, wechsel = 0, versuch = 0, fertig = 0;
    float voll = 0, richtung = 1;
};
// S-2 Staubgeschwader. Orte von der Mitte des Wehrgangs aus: z < 0 ist draußen über dem Tal
constexpr float GW_BREIT = 11, GW_AB = -14.5f, GW_WALL = -2.9f, GW_HEU = -1.55f, GW_VORN = -.6f;  // Seite, Start oben, Mauerkante, Heuballen, so weit vor dürfen die Helden
constexpr int GW_HEUBALLEN = 3, GW_HEUVOLL = 6, GW_LAEDT = 45, GW_FORMEN = 6;  // LAEDT: so lange A halten für den dicken Schuss
struct GwFlieger {
    V2 o, platz;               // platz: in der Formation, von deren Mitte aus
    int art = 0;               // 0 klein, 1 dick, 2 Anführer
    int gruppe = 0;            // zwei Schwärme: -1 links, 1 rechts. Anführer: in welchem Ring, Schlange: der wievielte
    int z = 1, t = 0, leben = 1, wer = -1, seit = -999, wirft = 0;  // z: 0 weg, 1 fliegt, 2 getroffen. wirft: gleich fällt Staub
};
struct GwBolzen {
    V2 o;
    float quer = 0;
    int wer = 0;
    bool lebt = true, voll = false;  // voll: aufgeladen, fliegt durch die Kleinen hindurch
};
struct Geschwader {
    std::vector<GwFlieger> flieger;
    std::vector<GwBolzen> bolzen;
    std::vector<V2> staub;     // fällt nach unten
    std::array<int, GW_HEUBALLEN> heu{GW_HEUVOLL, GW_HEUVOLL, GW_HEUVOLL};
    std::array<int, 4> ruht{}, niest{}, steht{}, drauf{}, laedt{}, will{};  // laedt: so lange hält er A. will: gedrückt, aber die Armbrust ist noch nicht gespannt. steht: so lange läuft er schon nicht. drauf: Pause, bis wieder einer auf ihn zielt
    V2 mitte;                  // der Formation
    float richtung = 1, dreht = 0, gold = 0, goldAb = 1, kommt = 0, sinkt = 0;  // sinkt: so viel tiefer will sie noch
    int welle = 1, form = 0;   // die wievielte, und wie sie fliegt: 0 Reihen, 1 Pfeil, 2 Anführer, 3 zwei Schwärme, 4 Schlangen, 5 Anführer mit Leibwache
    int t = 0, alle = 0, wirft = 0, pause = 0, fertig = 0, versuch = 0, dreier = 0, goldKommt = 0;
    bool goldDa = false, nah = false;
};
// S-3 Kobolde im Loch: neun Löcher im großen Käse
constexpr int LOECHER = 9;
constexpr float LO_ABSTAND = 4.5f, LO_R = 1.05f, LO_RADIUS = 8.8f;
struct Loch {
    int z = 0, t = 0, dauer = 0, art = 0, leben = 1;  // z: 0 leer, 1 rührt sich, 2 schaut heraus, 3 getroffen, 4 taucht ab. art: 0 Kobold, 1 Huhn, 2 Dicker
    std::array<int, 4> hieb{-999, -999, -999, -999};  // wann welcher Held zuletzt getroffen hat
};
struct Loecher {
    std::array<Loch, LOECHER> loch;
    int hat = 0, soll = 0, uhr = 0, kommt = 0, pause = 0, fertig = 0, versuch = 0, ruhe = 0, letzt = -1;
};
// S-5 Nachts im Heckengarten: Felder von 2 m, Orte der Geister von der Mitte aus
constexpr int GA_X = 15, GA_Z = 9, GA_ZELLEN = GA_X * GA_Z;
constexpr float GA_MASS = 2;
struct GaGeist {
    int art = 0, von = 0, nach = 0, z = 0, t = 0, fest = 0;  // art: 0 Renner, 1 Schlauer, 2 Trödler, 3 Hasenfuß. z: 0 in der Laube, 1 unterwegs, 2 schwindlig, 3 fliegt heim. fest: so lange macht ihn nichts schwindlig
    V2 o, blick{0, 1};
};
struct Garten {
    bool da = false;
    int karte = 0;
    std::array<int8_t, GA_ZELLEN> note{};
    std::array<int, GA_ZELLEN> glocke{};  // so lange ruht die Glocke auf diesem Feld noch
    std::vector<GaGeist> geist;
    int rest = 0, soll = 0, hat = 0, strophe = 0, strophen = 1;
    int uhr = 0, angst = 0, ruhe = 0, erwischt = 0, pause = 0, fertig = 0;  // angst: so lange fürchten sich die Geister
};
// S-4 Mauerball. Orte von der Mitte des Hofs aus, die Mauer steht bei z < 0
constexpr float MB_BREIT = 8.6f, MB_OBEN = -8.2f, MB_UNTEN = 7.6f, MB_LINIE = .6f, MB_R = .46f, MB_SX = .76f, MB_SZ = .46f;  // SX, SZ: halber Stein
struct MbStein {
    V2 o;
    int art = 0, leben = 1, t = 99;  // art: 0 Staubstein, 1 harter, 2 mit Kugel darin
};
struct MbKugel {
    V2 o, v;
    bool lebt = false;
    int feuer = 0, wer = -1, frei = 0;  // feuer: so viele Steine durchschlägt sie noch
    float rollt = 0;
};
struct Mauerball {
    std::vector<MbStein> stein;
    std::array<MbKugel, 4> kugel;
    std::array<int, 4> hieb{};
    int vorrat = 0, neu = 0, wen = -1, pause = 0, fertig = 0, versuch = 0, kette = 0, uhr = 0, alle = 0;
};
// 4-4 Suppe kochen. Orte von der Mitte der Küche aus, dort steht der Kessel
constexpr float SU_LANG = 24, SU_QUER = 16, SU_KESSEL = 1.75f;
constexpr int SU_RUNDEN = 4, SU_ARTEN = 6;  // Möhre, Pilz, Käse, Fisch, Zwiebel, Kürbis (schwer)
struct SuZutat {
    int art = 0, z = 0, t = 0, dauer = 1, wer = -1;  // z: 0 liegt, 1 fliegt, 2 landet im Kessel. wer: hat sie geworfen
    bool beute = false;                              // einer Maus abgenommen
    V2 o, von, nach;
    float hoch() const { return z ? 1.f + 4 * (1 + .12f * laenge(nach - von)) * float(t) / float(dauer) * (1 - float(t) / float(dauer)) : 0; }
};
struct SuMaus {
    int z = 0, t = 0, hat = -1;  // z: 0 nicht da, 1 läuft zum Kessel, 2 klettert, 3 läuft mit Beute heim, 4 erwischt und froh
    V2 o, blick{0, 1}, heim;
};
struct Suppe {
    std::vector<int> soll;   // was hineinmuss
    std::vector<int> drin;   // je Zutat: 1 schon im Kessel
    std::vector<SuZutat> zutat;
    std::array<int, 4> traegt{-1, -1, -1, -1}, seit{}, hieb{};
    std::array<int, SU_ARTEN> platz{0, 1, 2, 3, 4, 5}, vorher{0, 1, 2, 3, 4, 5};  // hier steht das Regal, dort stand es
    std::array<SuMaus, 2> maus;
    int faehrt = 0, kommt = 0;    // die Regale rollen gerade, bis sie es wieder tun
    float kocht = 0, ruehrt = 0;  // 1: kocht über. ruehrt: Schwung des Löffels
    int hiebe = 0, uhr = 0, pause = 0, fertig = 0, versuch = 0, mausKommt = 0;
    bool alles = false;      // jetzt nur noch umrühren
};
// 4-4 Teller fangen. Orte von der Mitte der Tafel aus, der Küchenmeister steht hinten
constexpr float TE_LANG = 20, TE_QUER = 13;
constexpr int TE_VOLL = 3;
struct TeWurf {
    int art = 0, t = 0, dauer = 1;  // art: 0 Teller, 1 Riesenteller, 2 heiße Kartoffel, 3 Torte
    V2 von, nach;
    float r = 1.3f;
    float hoch() const { const float u = float(t) / float(dauer); return 5.f * (1 - u) + 16 * u * (1 - u); }
};
struct Teller {
    std::vector<TeWurf> wurf;
    std::array<int, 4> traegt{}, seit{}, heiss{}, steht{};  // steht: so lange rührt er sich schon nicht
    V2 stapel{0, 2.6f}, torte;                             // torte: hier ist sie gelandet
    int hat = 0, soll = 0, geworfen = 0, scherben = 0, darf = 0, kommt = 0, holtAus = 0, pause = 0, fertig = 0, versuch = 0, t = 0, letzt = 0;
};
// 4-5 Ponyjagd. Der Ritter flieht, die Helden hinterher. Sie reiten um die Platzmitte, die Bahn läuft unter ihnen durch. Orte: x zählt auf der Bahn, z ab der Platzmitte
constexpr float PJ_LANG = 84, PJ_QUER = 17, PJ_RAND = PJ_LANG / 2 - 4, PJ_OBEN = -2.6f, PJ_UNTEN = 5.6f, PJ_HUERDE = 1.7f, PJ_SPUR = 1.25f;
constexpr float PJ_VORN = 2.6f, PJ_FERN = 13, PJ_NAH = 4.4f, PJ_REICHT = 3.6f, PJ_BAHN = 12;  // so weit reitet man vor und zurück, so weit reißt er aus, näher kommt man nicht, so weit reicht ein Hieb, so oft wiederholt sich die Kulisse
constexpr float flacher(float h) { return h < 2.2f ? h : 2.2f + (h - 2.2f) * .35f; }  // der Doppelsprung auf Karren und Pony bleibt im Bild
constexpr float PJ_SCHANZE = 1.9f, PJ_BREIT = 1.75f, PJ_KANTE = 1.05f, PJ_SATZ = 1.7f;  // Sprungschanze: halbe Länge, halbe Breite, Höhe, so viel kräftiger wirft sie
constexpr int PJ_RUNDEN = 4, PJ_HOPS = 36, PJ_PLUMPS = 64, PJ_HIEB = 24, PJ_FERTIG = 230, PJ_REIHE = 5;  // so viele Möhren stehen hintereinander
constexpr float pjFlug(float ab, float satz, float u) { return flacher(std::max(0.f, ab + 6.8f * u * (satz - u))); }  // Höhe im Sprung, u in Sprunglängen
constexpr float pjVersatz(int i) { return i % 2 ? -.95f : .95f; }  // zwei reiten vorn, zwei hinten, so verdeckt keiner den anderen
struct PjDing {
    int art = 0;  // 0 Möhre, 1 Hürde, 2 Fass, 3 Schanze
    V2 pos;
    float v = 0;  // das Fass rollt
    bool weg = false;
    int t = 0, wer = -1;
    int reihe = 0;         // gehört zu dieser Möhrenreihe
    float y = 0;           // hängt in der Luft
    bool zurueck = false;  // Fass: fliegt zu ihm zurück
};
struct PjReiter {
    float x = 0, z = 0, v = 0, vx = 0;  // x: vor oder hinter seinem Platz in der Gruppe
    int hops = -1, wackelt = 0, raus = 0, hieb = -1;  // Takte im Sprung, nach dem Anstoßen, seit dem Plumps, seit A
    int merkt = 0, friss = 0;
    int voll = 0, reihe = 0, inReihe = 0;  // Vollgalopp: so viele Takte noch. So viele aus dieser Möhrenreihe hat es schon
    float auf = 0, satz = 1;               // so hoch steht es gerade auf der Schanze, so kräftig ist der Sprung
    bool drueber = false;  // in diesem Sprung über eine Hürde
    bool zwei = false;  // Doppelsprung, aus der Höhe ab
    float ab = 0;
    int dauer() const { return int(PJ_HOPS * (satz + std::sqrt(satz * satz + 4 * ab / 6.8f)) / 2); }
    float hoch() const { return hops < 0 ? auf : pjFlug(ab, satz, float(hops) / PJ_HOPS); }
};
struct Ponyjagd {
    std::array<PjReiter, 4> r;
    std::vector<PjDing> dinge;
    float x = 0, fahrt = 0, tempo = 0;  // Ort auf dem Platz, Weg auf der Bahn
    float fern = 0;                     // so weit ist er ihnen voraus, 0: Jetzt kommt man an ihn heran
    float zug = 0;                      // so viel holen sie gleich noch auf, nicht in einem Ruck
    float ritter = 0, hin = 0;          // seine Bahn, dorthin will er
    std::array<float, 4> ab{-1e6f, 1e6f, 1e6f, 1e6f};  // einmal um die Burg: Ab hier läuft die Landschaft jeder Runde
    int reihen = 0;
    float naechst = 0, halt = 0;        // bis hierher liegt schon etwas, dort bleiben sie am Ende stehen
    float spur = 0;                     // hierhin wirft er
    int wirft = -1, wurfIn = 0;         // Takte seit der Ansage
    int treffer = 0, autsch = 0, dran = 0, nr = 0;
    int z = 0, t = 0, fertig = 0;  // z: 0 bereit, 1 Jagd, 2 er reißt aus, 3 er liegt, 4 zum Ausgang
    float kulisse() const { return fahrt - PJ_RAND - x; }  // so weit ist die Bahn unter ihnen durchgelaufen
    int land(float d) const {  // 0 Turnierplatz, 1 Wiese, 2 Dorf
        int k = 0;
        for (int j = 0; j < 4; j++)
            if (ab[size_t(j)] <= d) k = j;
        return k % 3;
    }
};
// 5-1 Plankenhüpfen. x vom linken Rand des Platzes, z von seiner Mitte
constexpr float PL_RUNDE = 28, PL_UFER = 4.6f, PL_LANG = 3 * PL_RUNDE + 5, PL_QUER = 16;
struct PlPlanke {
    int runde = 0, reihe = 0;
    V2 o, halb;
    float mitte = 0, v = 0, last = 0, kippt = 0;  // last: 1 geht unter. v: so schnell treibt sie quer
    bool treibt = false, sinkt = false, weg = false;  // weg: unter Wasser
    float rollt = 0;  // Walzen: So schnell tragen sie nach hinten
    int muschel = 0;                              // 1 liegt da, 2 eingesammelt
};
struct Planken {
    std::vector<PlPlanke> p;
    std::array<int, 4> faellt{}, nass{}, letzte{-1, -1, -1, -1}, nachP{-1, -1, -1, -1}, still{}, oben{};  // faellt: Takte im Wasser. nass: so oft schon. oben: Takte seit dem Landen
    std::array<int, 4> ueber{};  // so lange steht er schon über der Kante
    std::array<bool, 4> knapp{};  // mit den Fersen gelandet: zieht sich gerade hinauf
    std::array<V2, 4> von{}, nach{};
    std::array<bool, 4> huepft{}, steht{true, true, true, true};  // huepft: seit dem letzten Platscher gesprungen. steht: auf letzte, -1 ist Sand
    int hat = 0, alle = 0, t = 0, uhr = 0, versuch = 0, fertig = 0;
};
// 5-1 Floßfahrt. Orte wie oben, die Krabben von der Mitte des Floßes aus
constexpr float FL_RUNDE = 74, FL_AB = 5.5f, FL_LANG = 3 * FL_RUNDE + 30, FL_QUER = 17, FL_HX = 3.5f, FL_HZ = 2.4f;
constexpr int FL_KRABBEN = 4;
struct FlDing {
    int art = 0;  // 0 Fels, 1 Glocke, 2 Strudel, 3 Glocke am Ballon, die holt nur ein Sprung
    V2 o;
    bool weg = false;
    int t = 0, gruppe = 0;  // Felsen einer Gruppe gehen zusammen unter
    bool sucht = false;     // dieser Fels kommt dorthin, wo das Floß treibt, wenn niemand mitmacht
};
struct FlKrabbe {
    int z = 0, t = 0;  // z: 0 fort, 1 klettert, 2 sitzt und schaut auf die Glocken, 3 plumpst
    bool klaut = false;  // hat eine Glocke dabei
    V2 o;
};
struct Floss {
    V2 o;
    float tempo = 0, quer = 0, neigt = 0, hoch = 0, endeAb = 0;  // neigt: -1 bis 1, dorthin lenken sie
    std::vector<FlDing> dinge;
    std::vector<V2> spur;  // wer so fährt, bekommt jede Glocke und stößt nirgends an
    std::array<FlKrabbe, FL_KRABBEN> krabbe{};
    int krabbeIn = 0, rumst = 0, stoesse = 0, sinkt = 0, versuch = 0, glocken = 0, t = 0, fertig = 0;
    int alle = 0, hatte = 0, gab = 0, gab0 = 0;  // Glocken insgesamt. hatte, gab: am Anfang dieser Strecke gesammelt und schon vorbei
};
// 5-2 Strandgut bergen. Orte von der Mitte des Platzes aus, oben liegt das Meer, unten steht Fietes Karren
constexpr float SG_LANG = 28, SG_QUER = 19;
constexpr int SG_RUNDEN = 3, SG_SCHWER = 3, SG_ARTEN = 6;  // ab SG_SCHWER: Anker, Steuerrad, Truhe tragen sich zu zweit
constexpr V2 SG_KARREN{0, 6.2f};
struct SgStueck {
    int art = 0, z = 0, t = 0, dauer = 1, wer = -1;  // z: 0 noch im Meer, 1 wird angespült, 2 liegt, 3 getragen, 4 fliegt, 5 im Karren, 6 die Welle holt es
    V2 o, von, nach;
};
struct SgKrabbe {
    int z = 0, t = 0, hat = -1;  // z: 0 fort, 1 sucht, 2 zieht ein Stück zum Wasser, 3 purzelt davon
    V2 o, blick{0, 1};
};
struct Strandgut {
    std::vector<SgStueck> st;
    std::array<int, 4> traegt{-1, -1, -1, -1}, seit{};
    std::array<SgKrabbe, 2> krabbe;
    int hat = 0, wellen = 0, uhr = 0, pause = 0, fertig = 0, versuch = 0, kommt = 0;  // wellen: so viele sind in dieser Runde schon gelaufen
};
// 5-2 Schatztauchen. Orte von der Mitte aus, dort hängt der Korb
constexpr float TA_LANG = 30, TA_QUER = 20;
constexpr int TA_RUNDEN = 3, TA_LOECHER = 4, TA_MUSCHELN = 9, TA_QUALLEN = 5, TA_GROSS = 3, TA_BLASE_LANG = 620, TA_HOCH = 120;
constexpr float TA_UFER = 3.6f;  // so breit ist der Sand links und rechts, dazwischen ist das Wasser tief
constexpr V2 TA_LOCH[TA_LOECHER] = {{-9.5f, 4.2f}, {9.2f, 5.4f}, {-6.2f, -6.2f}, {7.4f, -5.2f}};  // hier steigen Blasen auf
struct TaMuschel {
    V2 o;
    int art = 0, t = 0, neu = 0;  // art: 0 Perle, 1 Kelch, 2 Münzen, 3 Truhe
    bool leer = false;
};
struct TaBlase {
    V2 o, v;
    int t = 0, stups = 0, wer = -1, nach = -1;  // wer: hat sie gestupst, nach: zu diesem Freund
};
struct TaQualle {
    bool da = false;
    V2 o, heim;
    float phase = 0;
};
struct TaLiegt {
    V2 o;
    int art;
};
struct Tauchen {
    std::array<float, 4> luft{1, 1, 1, 1};
    std::array<V2, 4> v{};
    std::array<int, 4> traegt{-1, -1, -1, -1}, seit{}, schlapp{}, stoss{}, stupst{}, kitzel{}, merkt{};  // schlapp: Takte in der Blase ohne Luft. merkt: B kam zu früh
    std::array<TaMuschel, TA_MUSCHELN> muschel;
    std::array<int, TA_LOECHER> loch{};  // so lange dauert es bis zur nächsten Blase
    std::array<TaQualle, TA_QUALLEN> qualle;
    std::vector<TaBlase> blasen;
    std::vector<TaLiegt> liegt;
    int hat = 0, soll = 3, alle = 0, schlaff = 0, t = 0, uhr = 0, pause = 0, fertig = 0, versuch = 0;
};
// 5-3 Spiegel drehen. Orte von der Mitte aus. Richtungen in Achteln, 0 nach rechts, 2 nach unten, 6 nach oben
constexpr float SP_LANG = 28, SP_QUER = 19, SP_SCHIENE = 3;  // Schiene: so weit rückt der Spiegel je Schub
constexpr int SP_RUNDEN = 3, SP_MOTTEN = 4;
struct SpSpiegel {
    V2 o;
    int dir = 0, soll = 0, doppelt = 0, schiene = -1, sollS = 0, blind = 0;  // doppelt: ein zweiter Strahl im rechten Winkel. schiene: Raste 0 bis 2, -1 steht fest
    int t = 99, schub = 0, wer = -1;  // t: Takte seit dem letzten Dreh
};
struct SpStrahl {
    V2 a, b;
    int bei = -1;  // endet an diesem Spiegel, -1 im Freien, -2 am Fels, 100 + n: am Glas n
};
struct SpMotte {
    int z = 0, t = 0, ziel = -1;  // z: 0 fort, 1 fliegt, 2 sitzt auf dem Spiegel, 3 zerfällt
    V2 o, blick{0, 1};
};
struct Spiegel {
    V2 lampe;
    std::vector<SpSpiegel> sp;
    std::vector<V2> glas, fels;
    std::vector<SpStrahl> strahl;
    std::array<SpMotte, SP_MOTTEN> motte;
    std::array<int, 4> ruhe{};
    int hell = 0, uhr = 0, pause = 0, fertig = 0, kommt = 0, tipp = -1, dreht = 0;  // hell: so lange leuchten schon alle Gläser
};
// 5-3 Leuchtfeuer. Die Helden stehen rund um die Lampe oben auf dem Turm, ringsum liegt das Meer
constexpr float LF_LANG = 40, LF_QUER = 24, LF_TURM = 5.6f, LF_KRANZ = 3.1f, LF_WEIT = 18.5f, LF_BREIT = .17f, LF_DREH = 1.3f;  // Kranz: hier steht, wer die Lampe dreht. LF_DREH: so schnell kommt sie herum, im Bogenmaß je Sekunde
constexpr int LF_RUNDEN = 3, LF_SCHIFFE = 8, LF_MUSCHELN = 3;
struct LfSchiff {
    int z = 0, t = 0, licht = 0;  // z: 0 fort, 1 fährt, 2 zerfällt, 3 ist daheim, 4 pustet
    bool boot = false;
    V2 o;
};
struct LfMuschel {
    bool da = false;
    V2 o;
    int t = 0;
};
struct Feuer {
    float winkel = 0, dreht = 0, glut = 1;
    std::array<LfSchiff, LF_SCHIFFE> schiff;
    std::array<LfMuschel, LF_MUSCHELN> muschel;
    std::array<int, 4> traegt{}, wischt{};
    std::array<V2, 4> zug{};      // dorthin drückt jeder, der am Kranz sitzt. Das Bild malt es als Pfeil
    std::array<bool, 4> sitzt{};  // wer am Griff ist. Alle dürfen, Computerfreunde nur, solange kein Mensch sitzt
    bool gegen = false;           // zwei drücken gegeneinander
    int leer = 0;                 // so lange sitzt schon keiner
    int sitzen() const { return sitzt[0] + sitzt[1] + sitzt[2] + sitzt[3]; }
    int staub = 0, daheim = 0, soll = 2, gepustet = 0, kommt = 0, bootIn = 0, muschelIn = 0, uhr = 0, pause = 0, fertig = 0, versuch = 0, alle = 0;
};
// 5-4 Schiffsfahrt. Das Schiff steht in der Platzmitte, der Bug zeigt nach rechts, die Bucht zieht vorbei
constexpr float SF_LANG = 44, SF_QUER = 26, SF_HX = 7.2f, SF_HZ = 2.7f, SF_FREI = 3.2f, SF_STRECKE = 58, SF_UFER = 3.6f;
constexpr int SF_RUNDEN = 3, SF_VOLL = 3, SF_LAND = 110;  // Land: dann steigen alle aus
constexpr int SF_FELS = 0, SF_TURM = 1, SF_FASS = 2, SF_FESTUNG = 3;
constexpr V2 SF_PLATZ[4] = {{-5.7f, 0}, {2.2f, -1.9f}, {-1.6f, 1.9f}, {5.3f, 0}}, SF_MAST{.3f, 0};  // Steuerrad, Kanone nach oben, nach unten, Kugelkiste
struct SfDing {
    int art = 0, leben = 1, voll = 1, t = 0, laedt = 90, ruckt = 0, fort = 0;
    V2 o;  // in der Bucht: x vom Start der Strecke, z von ihrer Mitte
    bool weg = false;
};
struct SfLeck {
    V2 o;
    int schlaege = 0;
};
struct SfKugel {
    V2 o, v;  // v: so fliegt sie, je nach Stellung des Rohrs
    int wer = -1, t = 0;
};
struct SfSchuss {
    V2 ziel, von;
    int t = 0, dauer = 1;
};
struct Schiffsfahrt {
    float fahrt = 0, z = 0, vz = 0, wasser = 0;
    std::vector<SfDing> dinge;
    std::vector<SfLeck> leck;
    std::vector<SfKugel> kugel;
    std::vector<SfSchuss> schuss;
    std::array<int, 4> traegt{}, ruht{}, lenkt{}, klopft{-99, -99, -99, -99};
    std::array<int, 2> laed{2, 2}, kuehlt{};
    std::array<int, 4> posten{-1, -1, -1, -1};  // wer sitzt wo: 0 Steuerrad, 1 und 2 Kanonen, -1 keiner
    std::array<float, 2> rohr{};                // so weit ist die Kanone gedreht, im Bogenmaß, nach rechts positiv
    int brems = 0, stoesse = 0, schaetze = 0, festung = 0, voll = 0, versuch = 0, uhr = 0, pause = 0, fertig = 0;
};
// 5-5 Sandburg: oben das Meer, davor der Wall aus sieben Stücken, dahinter das Nest der Krebskinder. Orte von der Platzmitte aus
constexpr float WL_LANG = 28, WL_QUER = 18, WL_JE = 3.4f, WL_Z = -3.4f;
constexpr int WL_ZAHL = 7, WL_HOCH = 3, WL_RUNDEN = 3, WL_DA = 150, WL_FORT = 4;  // DA: Takt, in dem die Welle den Wall trifft
constexpr V2 WL_SAND[3] = {{-9.6f, 4.8f}, {9.6f, 4.8f}, {0, 6.9f}}, WL_NEST{0, 2.6f};
struct WlStueck {
    int h = 0, kraft = 0, fest = 0, klopft = 0, stemmt = 0, bricht = 0, neu = -99;  // kraft: so stark kommt die nächste Welle hier an
};
struct WlKind {
    V2 o, heim, v;
    int z = 0, t = 0, wer = -1;  // z: 0 daheim, 1 fortgespült, 2 wird getragen
};
struct Sandburg {
    std::array<WlStueck, WL_ZAHL> wall;
    std::array<WlKind, 6> kind;
    std::array<int, 4> eimer{}, schaufel{}, ruht{};
    std::array<bool, 4> haelt{};  // stemmt sich gegen den Wall: nur solange A gedrückt ist
    int frist = 0, zeit = 1, flut = 0, welle = 0, versuch = 0, gebrochen = 0, jetzt = 0, uhr = 0, pause = 0, fertig = 0;
    int kindVon(int i) const {
        for (int k = 0; k < 6; k++)
            if (kind[size_t(k)].z == 2 && kind[size_t(k)].wer == i) return k;
        return -1;
    }
};
// Welt 6: ein Dampfschlot. Er geht von selbst im festen Takt los: ruhen, blubbern, speien. Wer in die Säule gerät, wird hochgepufft
// und bleibt drei Sekunden oben. Die Schlote sind gegeneinander versetzt, es speien nie alle zugleich
constexpr float SCHLOT_R = 1.2f;
constexpr int SCHLOT_WARNT = 45, SCHLOT_SPEIT = 75, SCHLOT_TAKT = 240, SCHLOT_EILT = 180, SCHLOT_TRAEGT = 3 * TAKT;
struct Schlot {
    V2 pos;
    int t = 0;           // wo er in seinem Takt gerade ist
    bool eilig = false;  // auf der Flucht ist der Takt kürzer
    int periode() const { return eilig ? SCHLOT_EILT : SCHLOT_TAKT; }
    bool speit() const { return t >= periode() - SCHLOT_SPEIT; }
    float warnt() const {  // über 0: es blubbert, bei 1 geht es los
        const int ab = periode() - SCHLOT_SPEIT - SCHLOT_WARNT;
        return t >= ab && !speit() ? float(t - ab + 1) / SCHLOT_WARNT : 0.f;
    }
};
// 6-1 Lauf! Orte: x vom linken Rand des Platzes, z von seiner Mitte. Die Lava kommt von links
constexpr float FU_LANG = 150, FU_QUER = 14, FU_AB = 9, FU_RUNDE = 44, FU_BREIT = 4.8f, FU_SPALT = 2.1f, FU_VOR = 1.4f, FU_BROCKEN = 3.5f;
constexpr int FU_RUNDEN = 3, FU_FERTIG = 230;
enum { FU_SPALTE, FU_GEROELL, FU_MAUS };
struct FuDing {
    int art = 0;
    V2 o;               // Mitte
    float halb = 0;     // Spalte: halbe Breite
    int leben = 0, voll = 0, t = 0, wer = -1;
    bool weg = false;
};
struct FuStein {  // Steinschlag: t zählt bis zum Aufprall
    V2 o;
    int t = 0;
};
constexpr int FU_FAELLT = 75;
struct Flaeche;
std::vector<Flaeche> frInseln(int runde);
// 6-3 Feuerwerk: Funken rollen herunter, Raketen platzen davor. Unten stehen sechs Häuser und drei Golems
constexpr float FW_LANG = 36, FW_QUER = 24, FW_HAUS = 5.2f;  // Letzteres: die Reihe unten, z von der Mitte
constexpr int FW_HAEUSER = 6, FW_RUNDEN = 3, FW_FERTIG = 300, FW_VORRAT = 3, FW_KNALL = 54;  // so lange leuchtet eine Kugel
struct FwFunke {
    V2 o, v;
    int art = 0, leben = 1, haus = 0, t = 0;  // art: 0 Funke, 1 zerfällt in drei, 2 Riesenfunke
    float teilt = 99;
};
struct FwKnall {
    V2 o;
    float r = 0;
    int t = 0, wer = -1, nr = 0, kette = 0;
    bool gold = false, traf = false;  // traf: einen Riesenfunken
    float weit() const;
};
struct FwRakete {
    V2 von, nach;
    int t = 0, dauer = 1, wer = 0;
    bool gold = false;
};
struct Feuerwerk {
    std::vector<FwFunke> funken;
    std::vector<FwKnall> knalle;
    std::vector<FwRakete> raketen;
    std::array<bool, FW_HAEUSER> licht{};
    std::array<V2, 4> ziel{}, tempo{};
    std::array<float, 4> vorrat{};
    std::array<uint8_t, 4> vor{};  // A kam knapp zu früh
    std::array<int, 3> schoss{-99, -99, -99};
    int topf = 0, uhr = 0, lang = 0, warte = 0, kommt = 0, riesen = 0, ganz = 1, steht = 0, dunkel = 0, fertig = 0, versuch = 0, nr = 0, gefangen = 0, kette = 0, freunde = 0;
};
float fwPlatz(int k), fwHaus(int k), fwGolem(int k);
V2 fwFreund(int k);
int fwDauer(V2 von, V2 nach);
// 6-3 Alles auf einmal: vier Freunde vor dem Drachentor
constexpr float ZG_LANG = 34, ZG_QUER = 20, ZG_TOR = 32;
constexpr int ZG_SCHLEIM = 0, ZG_YETI = 1, ZG_GOLEM = 2, ZG_RITTER = 3, ZG_KOPF = 3;  // die Dinge heißen wie der Freund, der sie braucht
constexpr std::array<V2, 4> ZG_ORT{V2{23.5f, 5.4f}, V2{13, -5.8f}, V2{24.5f, -5.6f}, V2{11.5f, 5.8f}};
constexpr std::array<V2, 3> ZG_STEIN{V2{8, 0}, V2{17.5f, -.8f}, V2{25, .4f}};  // dahinter ist man vor dem Niesen sicher
constexpr V2 ZG_EIS{29, 7.4f}, ZG_SCHLOT{4, -6.4f};
constexpr int ZG_RUNDEN = 3, ZG_FERTIG = 240, ZG_HUPF = 42, ZG_FLUG = 32, ZG_HOLT = 150;  // ein Hüpfer, ein Wurf, das „Ha… ha…“
struct ZgFreund {
    bool da = false;
    int hat = 0, bereit = 0, freut = 0, kopf = 0;  // bereit: seit so vielen Takten
};
struct ZgDing {
    int art = 0, z = 0, wer = -1, t = 0, alt = 0, zu = -1, fuer = -1;  // z: 0 liegt, 1 getragen, 2 fliegt
    V2 o, v, von, nach;
    bool weg = false;
};
struct Zugleich {
    std::array<ZgFreund, 4> freund{};
    std::vector<ZgDing> dinge;
    std::array<int, 4> auf{}, druck{}, will{}, autsch{};  // auf: so lange dauert der Hüpfer auf dem Schleimkönig schon, 0: nicht oben
    int uhr = 0, tat = 0, niest = 0, spuckt = 60, tor = 0, fertig = 0;
};
// Spaß-Level der Arena, siehe jux.cpp
enum { JU_KRUEGE = 1, JU_TORTEN, JU_HUEPFEN };
constexpr int JU_DAUER = 50 * TAKT;
struct JuKrug {
    V2 o;
    int art = 0, ge = -1, t = 0, nr = 0, zuend = 0, von = -1;  // art: 0 Krug, 1 goldene Vase, 2 Knallkrug, 3 rennt mit einem Stapel vorbei
    float h = 0, fall = 0;
    V2 v, blick;
    bool weg = false;
};
struct JuTorte {
    V2 o, v;
    float h = 0, vh = 0;
    int wer = -1, t = 0;  // wer: -1 von einem Kobold, 9 abgeprallt
    bool gross = false, weg = false;
};
struct JuWicht {
    V2 o, nach, blick{0, 1}, v;
    int art = 0, z = 0, t = 0, nr = 0, creme = 0, deckel = 0, ruck = 0;  // art: 0 Kobold, 1 Flitzer, 2 mit Topfdeckel, 3 goldener. z: 0 läuft, 1 Sahne im Gesicht, 2 sitzt, 3 wirft zurück
};
struct JuBallon {
    V2 o;
    float h = 0, soll = 2;
    int art = 0, nr = 0, t = 0, zuend = 0, von = -1;  // art: 0 bunt, 1 golden, 2 Konfetti
    bool weg = false;
};
struct Jux {
    int art = 0, t = 0, uhr = 0, fertig = 0, punkte = 0, kette = 0, ketteT = 0, beste = 0;
    int finale = 0, hp = 0, maxHp = 0, muster = 0, soll = 0, pause = 0, ruck = 0, riesenGe = -1;
    V2 riese;
    float riesigH = 0, riesigV = 0, pendel = 0, pendelV = 0;
    std::vector<JuKrug> krug;
    std::vector<JuTorte> torte;
    std::vector<JuWicht> wicht;
    std::vector<JuBallon> ballon;
    std::array<int, 4> von{}, takt{}, sahne{}, warte{}, laedt{}, wurf{}, druck{}, tritt{}, steht{}, stufe{};
};
// 6-4 Drachenflug: auf dem Rücken des Drachen, Orte ab der Mitte des Platzes
constexpr float DF_LANG = 36, DF_QUER = 22, DF_VORN = 7.6f, DF_HINTEN = 8.6f, DF_LIEGT = 4.2f, DF_KITZEL = 3.4f;
constexpr std::array<float, 4> DF_ZACKE{-5.4f, -1.8f, 1.8f, 5.4f};
constexpr int DF_RUNDEN = 3, DF_ENDE = 330, DF_SETZT = 50, DF_NIEST = 80, DF_HOLT = 70, DF_HICKS = 1, DF_KURVE = 2, DF_STURZ = 3;
struct DfFluse {
    V2 o;
    int t = 0, leben = 2, zuckt = 0;
    float gr = 1;
    bool weg = false;
};
struct Drachenflug {
    std::vector<DfFluse> flusen;
    std::array<int, 4> wolke{}, rutscht{}, x{}, kitzelt{};  // wolke: so lange sitzt er schon auf der kleinen Wolke
    std::array<bool, 4> haelt{}, trifft{};
    float weg = 0, kitzel = 0;                                       // Strecke dieser Runde, Kitzelbalken
    int uhr = 0, art = 0, t = 0, nr = 0, zuletzt = 0, warte = 0, seite = 1, kommt = 0;  // art: was gerade läuft
    int niest = 0, zurueck = 0, wand = 0, fertig = 0, versuch = 0, fort = 0, gefallen = 0, still = 0;  // still: so lange kitzelt schon keiner
    std::array<V2, 4> taucht{};  // wer herunterfällt, taucht dort wieder auf
};
std::vector<Flaeche> fuSpalten(const Flaeche& feld);  // hier ist immer eine Spalte, von Rand zu Rand
struct Flucht {
    std::vector<FuDing> dinge;
    std::vector<FuStein> stein;
    std::array<int, 4> fliegt{}, heiss{}, dauer{};  // fliegt: Takte im Bogen, dauer: so viele werden es
    std::array<V2, 4> von{}, nach{};
    float lava = -4;
    int warte = 0, versuch = 0, patzer = 0, maeuse = 0, uhr = 0, pause = 0, fertig = 0, kommt = 0;
};
// 7-1 Fliegender Teppich, von der Seite: x ist die Strecke in Metern, y die Höhe über dem Sand. Er selbst steht bei TP_X, die Wüste zieht vorbei
constexpr float TP_LANG = 40, TP_QUER = 16, TP_X = -5.5f, TP_HALB = 2.5f, TP_UNTEN = 1.1f, TP_OBEN = 10;
constexpr int TP_RUNDEN = 3, TP_LAND = 200, TP_FERTIG = 270, TP_HAENGT = 170;
enum { TP_KRISTALL, TP_RING, TP_NADEL, TP_ZAPFEN, TP_WOLKE };  // Nadel: Fels von unten bis y. Zapfen: hängt herab bis y. Wolke: schwebt um y auf und ab
struct TpDing {
    int art = 0, t = 0;  // t: Takte, seit es weg ist
    float x = 0, y = 0;
    bool weg = false, vorbei = false;
};
struct TpGeier {
    int z = 0, t = 0;  // 0 fort, 1 kommt, 2 pickt nach Kristallen, 3 fliegt davon
    float x = 0, y = 0;  // vom Teppich aus
};
struct Teppich {
    float fahrt = 0, bis = 0, y = TP_UNTEN, vy = 0, neig = 0, vneig = 0;  // neig: Steigung, vorn höher ist über 0
    std::vector<TpDing> dinge;
    std::vector<V2> pfad;  // hier hindurch geht es immer. x, z = Höhe
    std::array<TpGeier, 2> geier;
    std::array<int, 4> haengt{}, druck{-99, -99, -99, -99}, schlag{-99, -99, -99, -99};  // haengt: so lange hängt er noch an der Franse
    std::array<V2, 4> von;
    int faden = 0, voll = 0, kristalle = 0, sicher = 0, ringe = 0, wackelt = 0, ein = 0, versuch = 0, uhr = 0, pause = 0, fertig = 0, kommt = 0, gerumst = 0;
};
// 6-1 Lorenfahrt. Die Loren stehen, der Berg zieht vorbei. x der Dinge: Meter ab dem Anfang der Strecke
constexpr float LR_LANG = 44, LR_QUER = 20, LR_UFER = 8, LR_GLEIS = 3;
constexpr int LR_RUNDEN = 3, LR_GLEISE = 4, LR_HALT = 3, LR_FERTIG = 260, LR_LAND = 190;
enum { LR_LUECKE, LR_FELS, LR_BALKEN, LR_STEIN };
struct LrDing {
    int art = 0, gleis = 0, t = 0;  // Balken: liegt über gleis und gleis + 1. t: Takte, seit es weg ist
    float x = 0;
    bool weg = false;
};
struct LrFledermaus {
    int z = 0, t = 0, wen = -1;  // z: 0 fort, 1 kommt, 2 flattert über der Lore, 3 fliegt davon
    V2 o;
};
struct LrLore {
    int hau = 0;        // so lange gilt ein Schlag noch
    bool holt = false;  // zu früh gedrückt, er schlägt gleich
    int gleis = 0, hops = 0, stoesse = 0, wackelt = 0, schlag = -99, raus = 0, mit = -1, haelt = 0;  // raus: ohne Lore, mit: fährt bei diesem Freund mit
    int zog = 0, seit = 0, gut = 0;  // Stick gehalten, in welche Richtung und wie lange. gut: Takte ohne Rums
    float z = 0, hoch = 0, vy = 0;
    bool zwei = false;  // in diesem Sprung schon doppelt
    V2 von;  // von hier ist er eingestiegen
};
struct Lorenfahrt {
    float fahrt = 0, bis = 0;
    std::vector<LrDing> dinge;
    std::array<LrLore, 4> lore;
    std::array<LrFledermaus, 2> maus;
    int steine = 0, soll = 0, extra = 0, ein = 0, versuch = 0, uhr = 0, pause = 0, fertig = 0, kommt = 0, kaputt = 0;
};
// 6-2 Raster über der Lava: 0 ist Lava, KR_FEST Stein für immer, dazwischen Stein, der noch so viele Takte hält
constexpr float KR_M = .5f;
constexpr uint16_t KR_FEST = 65535;
struct Kruste {
    int nx = 0, nz = 0, stand = 0;  // stand zählt bei jeder Änderung hoch, daran merkt es das Bild
    std::vector<uint16_t> halt;
    void anlegen(float lang, float quer);
    int zelle(V2 o) const;          // o: x vom linken Rand, z von der Mitte. -1: außerhalb
    V2 ort(int k) const;
    bool fest(V2 o) const;
    void flaeche(float ab, float bis, float halb, uint16_t wie);
    int scheibe(V2 o, float r, uint16_t wie);
    void takt();
    V2 naechster(V2 o, float hoechstens) const;  // sicherer Fleck, x höchstens so weit rechts
};
struct Hopser {  // im hohen Bogen geworfen, oder kurz weg und gleich blinkend wieder da
    std::array<int, 4> fliegt{}, dauer{};
    std::array<V2, 4> von{}, nach{};
    std::array<uint8_t, 4> weg{};  // 0 fliegt sichtbar, 1 verschwindet, 2 versinkt erst: im Wasser, in der Glut, im Abgrund
};
constexpr float HOL_SCHRITT = 2.5f;  // bis so weit wird ein Held beim Heranholen einfach hingesetzt
constexpr int WEG_SINKT = 12, WEG_DAUER = 42, WEG_BLINKT = 70;  // so lange sieht man ihn versinken, dann ist er weg, danach blinkt er. Niemand wird übers Bild gezogen
struct Fort {  // seit so vielen Takten, wo er wieder auftaucht, und ob man ihn erst versinken sieht
    int t = 0;
    V2 nach;
    bool sinkt = false;
    explicit operator bool() const { return t > 0; }
};
// Eimerkette: Hahn links, dahinter ein oder zwei Gräben, dann der Glutstrom
constexpr float EI_LANG = 38, EI_QUER = 18, EI_G1 = 11, EI_G2 = 18, EI_GRABEN = 2, EI_STROM = 25, EI_STEG = 2.8f;
constexpr V2 EI_QUELLE{2.8f, -5.4f};  // hier läuft der Hahn, im Umkreis füllen sich die Eimer
constexpr int EI_FLUG = 34;  // so lange fliegt ein Eimer
constexpr float EI_NAH = 2.7f, EI_QUELLE_R = 1.35f;
constexpr int EI_RUNDEN = 3, EI_FERTIG = 230;
struct EiEimer {
    int z = 0, wer = -1, t = 0, zu = -1, fuellt = 0;  // z: 0 steht, 1 getragen, 2 fliegt. zu: der fängt
    bool voll = false, weich = false;
    V2 o, von, nach;
};
struct EiBlase {
    V2 o;
    int t = 0, warte = 0;
};
struct Eimerkette {
    Kruste kr;
    std::vector<EiEimer> e;
    EiBlase blase;
    V2 vorn;            // so weit reicht die Brücke
    std::vector<uint16_t> hin, heim;  // Schritte über sicheren Stein bis dorthin und zurück ans Ufer, für die Computerfreunde
    float weg = 0;      // hier rennt die Maus herüber
    int uhr = 0, steht = 0, fertig = 0, maeuse = 0, guss = 0, kette = 0;
};
int eiGraeben(int runde);
float eiBreit(int runde);
// Kalte Füße: Flächen umranden
constexpr int KR_ZAEH = 180 * 60;  // dauert eine Runde länger, wird es in beiden Spielen nach und nach leichter
constexpr float FR_LANG = 36, FR_QUER = 24, FR_RAND = 3;  // der Rand ist breit genug, dass das Spiel dort beginnt
constexpr int FR_RUNDEN = 3, FR_FERTIG = 260;
struct FrGeist {
    V2 o, v;
    int z = 0, t = 0, satt = 0, biss = 0;  // z: 0 flitzt, 1 erstarrt, 2 gefangen und schläft
};
constexpr int FR_PUSTET = 170;  // so lange holt er danach Luft
struct Frost {
    Kruste kr;
    std::vector<uint8_t> spur;  // 1 + Held
    std::vector<int> seit;      // wann die Spur gelegt wurde
    std::vector<FrGeist> geist;
    std::array<int, 4> zellen{}, warm{}, puste{}, wegT{}, wegN{}, vor{};  // vor: so lange gilt ein zu früher Druck noch
    std::array<bool, 4> drauf{};
    std::array<std::vector<V2>, 4> weg;  // dorthin wollen die Computerfreunde
    int uhr = 0, pause = 0, fertig = 0, ganz = 0, stein = 0, soll = 60, lang = 0;  // lang: so lange dauert die Runde schon
    int prozent() const { return ganz ? 100 * stein / ganz : 0; }
};
// 4-1 Steinkugel: die Helden stehen oben, o ist ihr Platz von der Mitte aus
constexpr float SK_LANG = 220, SK_BREIT = 22, SK_AB = 10, SK_RUNDE = 60, SK_SAEULE = 1.1f;
constexpr int SK_KRUMM = 185;  // so lange rollt sie nach dem letzten Tor noch durch die Kegel, dann zerbröselt sie
constexpr int SK_HOLT = 40;  // so viele Takte vorher zeigt sich, wo er oben wieder auftaucht
constexpr float SK_TEIL = .82f, SK_REIHE = 1.75f, SK_SEITE = .35f;  // so breit ist, was in der Kugel steckt, Abstand in der Reihe, so weit wandert es beim Schwenken mit
enum class SkArt : uint8_t { Teil, Saeule, Topfling, Note, Kegel };
struct SkDing {
    SkArt art;
    V2 pos;
    bool weg = false, nah = false, rennt = false, traf = false, gezaehlt = false;  // traf: jemand ist darüber gestolpert. rennt: beim Teil das erste seiner Reihe
    bool steckt = false;  // Teil: Die Kugel hat die Wache überrollt, die es trug
    int t = 0, wer = 0;  // t: Takte, seit es weg ist. wer: diese Helden sind schon hinübergesprungen
};
struct SkReiter {
    V2 o, u;
    int faellt = 0, schutz = 0, kippt = 0, weg = 0;  // faellt: so lange noch weg. weg: so lange schon. kippt: so lange rudert er schon ganz unten an der Kante
};
struct Steinkugel {
    bool da = false, platzt = false;
    V2 pos, v;
    float r = 4, weg = 0, neigt = 0;  // neigt: In der Kurve zieht es alle nach außen, -1 … 1
    std::array<SkReiter, 4> reiter;
    std::vector<SkDing> dinge;
    int alle = 0, fertig = 0, patzer = 0, noten = 0, platt = 0, kegel = 0, zusammen = 0, hier = 0;  // hier: so oft fielen alle an dieser Stelle
    float bogen = 0;  // Beginn ihrer Schlangenlinie
    float fiel = -999;                                                                         // dort zuletzt
};
// 4-2 Vier Lichter
enum class KL : uint8_t { Zeigt, Spielt, Falsch, Richtig, Lied };
constexpr int KR_RUNDEN = 4;
constexpr size_t KR_LAENGSTE = 13;
struct Kristalle {
    bool da = false;
    KL z = KL::Zeigt;
    int t = 0, schritt = 0, fehler = 0, patzer = 0, wer = -1;  // fehler: in dieser Runde, patzer: zusammen
    uint8_t hat = 0;                                           // bei zweien zugleich: diese klingen schon
    std::vector<uint8_t> folge;                                // je Schritt ein Bit für jeden Kristall
    std::array<int, 4> leuchtet{}, ruht{}, eben{}, merkt{};  // eben: gerade richtig angeschlagen. merkt: A mitten in der Rolle, je Held
    int spaet = 0;                                           // so oft kam der zweite schon zu spät
    int mehr = 0;                                            // im Minispiel mit Zeit: so viel länger als die letzte Runde
    uint32_t saat = 0;
};
// 4-2 Riesenorgel: acht Tasten quer zum Weg, davor die Gitter, dahinter die Bahnen. Maße in x ab dem linken Rand des Platzes
constexpr int OG_TOENE = 8, OG_FERTIG = 210;
constexpr float OG_LANG = 40, OG_QUER = 21, OG_BREIT = 2.3f, OG_VORN = 3.4f, OG_HINTEN = 8.2f, OG_GITTER = 9.5f, OG_LAUF = 21;
struct OgNote {
    float wann = 0;                               // Takt, in dem er am Gitter ankommt
    int8_t ton = 0, von = 0, wer = -1, wer2 = -1;  // von: aus dieser Bahn kommt er. wer: für den wievielten Helden, -1: die Orgel spielt selbst
    int8_t z = 0, stimme = 0;                     // z: 0 kommt, 1 weggepustet, 2 durchgekommen, 3 von selbst gespielt
    bool breit = false, genau = false;            // breit: sitzt auf zwei Gittern
    int t = 0;                                    // Takte seither
};
struct Orgel {
    bool da = false, engel = false, lob = false;  // engel: Schutzengel hat schon geholfen. lob: Der Teil davor ist geschafft
    float schlag = 30, kommt = 6;  // Takte je Schlag, so viele Schläge ist einer unterwegs
    int t = 0, pause = 0, fenster = 26, blatt = 8, voll = 8, soll = 0, getroffen = 0, kette = 0, zusammen = 0, finale = 0, fertig = 0, wieder = 0;  // wieder: so oft kam dieser Teil schon noch einmal
    uint32_t saat = 0;  // wo sich Computerfreunde verlaufen
    std::vector<OgNote> note;
    std::array<int, OG_TOENE> klingt{}, reihen{}, neu{};  // reihen: so viele tanzen am Schluss noch auf diesem Gitter
    std::array<int, 4> auf{-1, -1, -1, -1}, seit{};       // auf dieser Taste steht der Held, so lange schon
};
// 4-3 „Unser Hof": Türme an drei Wegen, links die Torte
enum class HT : uint8_t { Bogen, Moerser, Eis, Feuer };
constexpr int HOF_WEGE = 3, HOF_PLAETZE = 16, HOF_RUNDEN = 4, HOF_FERTIG = 200;
constexpr float HOF_LANG = 44, HOF_QUER = 26;
struct HofKiste {
    HT art = HT::Bogen;
    V2 pos;
    int wer = -1, t = 0;  // wer sie trägt, wie lange schon
};
struct HofTurm {
    int stufe = 0;  // 0: hier steht noch nichts
    HT art = HT::Bogen;
    int laed = 0;  // Takte bis zum nächsten Schuss
    V2 blick{1, 0};
};
struct HofBolzen {
    HT art = HT::Bogen;
    int t = 0, ziel = 0, schaden = 1;
    float r = 0;  // so weit knallt oder friert es ringsum
    V2 von, nach;
    int flug() const { return art == HT::Moerser ? 46 : art == HT::Eis ? 16 : 11; }
};
struct HofGast {
    int wann = 0, weg = 0;
    Art art = Art::Knochling;
    bool da = false;
};
struct Hof {
    bool da = false, engel = false;
    int t = 0, los = 0, bereit = 0, laeutet = 0, nochmal = 0, torte = 8, voll = 8, fort = 0, wege = 0, fertig = 0;  // wege: auf welchen sie kommen, als Bits. laeutet: jemand hat die Glocke gehauen. nochmal: bei Kisten zählt erst der zweite Schlag
    uint32_t saat = 0;
    std::array<HofTurm, HOF_PLAETZE> turm, vorher;  // vorher: so stand es zu Beginn der Runde
    std::vector<HofKiste> kiste, kisteVorher;
    std::vector<HofBolzen> bolzen;
    std::vector<HofGast> gast;
};
struct Yeti {
    float masse = 1, weg = 0;  // so viel Schnee klebt an ihm, so weit ist er schon gerollt
    V2 v{0, 1};
    bool rollt = false;
    int gerade = 0, prall = 0, getroffen = 0, sicher = -1;  // gerade: so lange lenkt er nicht
    struct Wolke {  // zieht hinter einem Helden her. Schwebt sie über dem Yeti, fällt ihr Eiszapfen auf ihn. Unter 0: noch keine da
        int t = -30, wer = -1, bricht = 0;
        V2 pos;
        bool da() const { return t > 0; }
    };
    std::array<Wolke, 2> wolke{};
};
// 4-5 Der Knochenritter
struct RiWurf {  // Schwert oder Schild fliegt hin, dreht sich dort und kommt auf demselben Weg zurück
    bool da = false;
    V2 ab, aus;
    int start = 0, hin = 1, halt = 0;
    V2 ort(int t) const;
    bool fliegt(int t) const { return da && t > start; }
};
// Kronleuchter an einem Seil, leuchter.cpp
enum { LZ_HAENGT, LZ_FAELLT, LZ_LIEGT, LZ_STEIGT };
struct Leuchter {
    V2 ort, haken;                 // darunter kracht es, hier ist das Seil festgemacht
    int z = LZ_HAENGT, t = 0;
    int seil = -1, riss = 0;       // Körper zum Draufhauen, angeschnitten für so viele Takte
    int wer = -1;
    bool trifft = false;
};
struct Ritter {
    bool wache = false, ab = false;            // hinter dem Schild, Kopf ist unterwegs
    V2 kopf, v, von, nach;                     // wo er liegt, wie er rollt, sein Hüpfer
    float hoch = 0;
    int huepft = -1, t = 0, ruhe = 0;
    int prall = 0, steht = 0, seit = 0;        // Schildwache: so oft geklingelt, so lange steht jemand davor
    std::array<RiWurf, 2> wurf;
    int ende = 0, getroffen = 0;
    bool luecke = false;                       // er wankt nicht, nur das Schwert steckt oder ihm ist schwindlig
    V2 lauf;                                   // beim Wirbeln
    std::array<Leuchter, 3> leuchter;          // nur im Abenteuer
    int geht = 0, schreck = 0, sitzt = 0;      // Angeben: so lange schreitet er. Schaut nach oben, sitzt benommen da
    bool nackt = false;                        // sein Schild ist in dieser Runde weg
};
// Fässer zum Werfen, knallfass.cpp
enum { FZ_FORT, FZ_ROLLT, FZ_LIEGT, FZ_HAND, FZ_BRENNT };
struct Knallfass {
    int ding = -1, z = FZ_FORT, t = 0, brennt = 0;  // brennt: so lange noch bis zum Knall
    bool funke = false;
    V2 von, nach;
};
struct FassTreffer {
    bool da = false;
    int wer = -1;
    bool funke = false;
    V2 ort;
};
// 5-4 Die Kanonengolems
constexpr int GO_EILIG = 60;      // so lange vor dem Knall blinkt sie rot
constexpr float GO_HOCH = 1.75f;  // so hoch ist ein Würfel, im Turm stehen sie aufeinander
struct GoKugel {
    int z = 0, t = 0, golem = 0, held = -1, brennt = 0;  // z: 1 rollt, 2 liegt und zischt, 3 fliegt zurück
    V2 o, von, nach;
};
struct Golems {
    std::array<GoKugel, 8> kugel;
    std::array<int, 3> liegt{}, laedt{}, springt{}, stoss{-99, -99, -99};  // umgefallen, zielt noch so lange, in der Luft, Takt des letzten Schusses
    std::array<float, 3> hoch{};
    std::array<V2, 3> ziel;
    std::array<int, 3> raus{-99, -99, -99};  // Takt, als er aus dem Turm flog
    V2 fuss;                      // hier steht der Turm
    int turm = 0;                 // 1 stapeln sich, 2 steht
    float wackel = 0, dreh = 0;   // wackel: gerade getroffen, 1 bis 0
};
// 5-5 Der Einsiedler
struct Einsiedler {
    int haus = 0;                                        // 0 Teekanne, 1 Truhe, 2 Schiff
    int arm = 0, armT = 0, armUhr = 0;                   // Arm des Moorkraken: 0 fort, 1 kommt, 2 liegt, 3 schleudert, 4 geht wieder
    V2 armOrt, von, quer{1, 0};
    std::array<int, 4> flug{}, steht{};                  // so lange fliegt dieser Held schon, so lange steht er auf dem Arm
    std::array<V2, 4> ab;
    int gerumst = 0, wirbelt = 0, risse = 0;             // so oft hat es am Haus schon gekracht
    float winkel = 0, dreht = 0, weit = 0;               // Anker beim Wirbel
    int salven = 1;                                      // so oft schießt er in dieser Breitseite
    bool zu = false;                                     // Deckel zu
    std::array<int, 2> schloss{}, schlossTeil{-1, -1};   // so viele Schläge hält es noch aus, Körper zum Draufhauen
    int anker = 0, ankerT = 0, ankerTeil = -1, zug = 0;  // 0 an Bord, 1 fliegt, 2 steckt. zug: so fest wird schon gezerrt
    V2 ankerOrt, ankerVon, ankerZiel;
    float kette = 0;
    std::array<bool, 4> zieht{};                         // dieser Held hält ihn
};
// 6-4 Der Drache
constexpr float DR_RAGT = 3.2f, DR_SCHATTEN = 5, DR_TUCH = 2.7f;  // so weit reicht der Kopf auf den Platz, so lang ist der Schatten eines Felsens
constexpr int DR_FAELLT = 64, DR_WIND = 200, DR_FLUG = 62, DR_SINKT = 52, DR_TROET = 110, DR_PAUSE = 8;
struct DrFels {
    V2 o;
    int z = 0, t = 0, halt = 1;  // z: 0 fort, 1 fällt, 2 liegt
};
struct Drache {
    int seite = 0, neu = 0;  // 0 oben, 1 rechts, 2 links
    float quer = 0, wind = 0, zieht = 0;  // wo der Kopf am Rand entlang steht, wie stark es bläst, wie weit das Taschentuch schon ist
    int liegt = 0, tuch = 0, troet = 0, lang = 0, sinkt = DR_SINKT;   // so lange liegt der Kopf am Boden
    V2 weht{0, 1}, feger, fegt{1, 0};     // Mitte des Niesens, Schwanzstreifen
    bool geputzt = false;
    std::array<bool, 4> haelt{};
    std::array<DrFels, 4> fels{};
    int fassUhr = 0, russ = -999;         // bis das nächste Fass kommt, Takt des letzten Treffers
    float hoch = 0;                       // so hoch schwebt er
};
// 6-5 Der Staubkönig
constexpr float STK_LICHT = 2.5f, STK_STEIN = 2.f, STK_NAH = 3.f, STK_FAUST = 2.9f;
constexpr int STK_STEINE = 6, STK_SOG = 170, STK_STILLE = 130, STK_FERTIG = 150, STK_BAHNEN = 5;
struct Staubkoenig {
    float sog = 0, umarmt = 0, richtung = 0;
    int lang = 0, sturm = 0, ring = 0, stille = 0, fertig = 0;  // sturm: so lange läuft Phase 3 schon. stille: nach dem letzten Klangstein
    bool riesig = false, frei = false;
    struct Klatsch {
        V2 o;
        bool quer = false;
        int t = -1, ansage = 1;
    };
    std::array<Klatsch, 4> klatsch{};
    struct Hand {
        V2 o;
        int z = 0, t = 0;  // 0 weg, 1 sucht, 2 zielt, 3 aufgeschlagen, 4 bleibt liegen
        bool links = false;
    } hand;
    int wer = -1, erinnert = 0, mal = 0;  // Erinnerung: 0 Schleimkönig, 1 Golems, 2 Baumriese
    struct Geist {
        V2 o, von, nach;
        int t = 0, frei = 0, lang = 1;
        float sprung = 0;
    } geist;
    int lichter = 0, bis = 150;  // bis: dann fällt die Staubdecke
    std::array<V2, 2> licht{};
    std::array<float, STK_STEINE> stein{};  // so weit ist er angespielt, 1 = klingt
    std::array<int, 4> spielt{-1, -1, -1, -1};
    std::array<bool, 4> drueckt{};
    std::array<int, 3> kristall{-1, -1, -1}, herz{};  // Staubkristalle, die seinen Mantel nähren: Körper und Herzen
    int steckt = 0, schon = 0;                        // Riese: so lange steckt die Faust noch im Boden. schon: Stücke, die da fertig waren
    float wach = 0;                                   // so weit ist der Klangstein darin geweckt
    std::array<bool, 4> weckt{};
};
// ---------- Bosse ----------
enum class BA : uint8_t { Keiner, Schuettelbaum, Schleimkoenig, Anklopfer, Baumriese, Wichtelturm, Brummelyeti, Knochenritter, Kanonengolems, Einsiedler, Drache, Staubkoenig,
                          Kettenkarl, Hammerhans, BumerangBert, Goldritter, Klunkerkoenig, Ruediger, Rasselina, Knarz, Grossmaul, Berta, Granit, DreiWinde, Nimbus };  // ab hier: Meister der Arena, siehe meister.cpp
constexpr int BOSSE = 24;
extern const char* const BOSS_NAMEN[BOSSE];  // so heißen sie in den Daten
inline bool istMeister(BA a) { return a >= BA::Kettenkarl && a <= BA::Klunkerkoenig; }
// Boss mit Ziel: erst die Aufgabe, dann liegt er K.O. Regeln in ziel.cpp, Texte und Bilder in view/ziel.h, Anleitung in docs/BOSSBAUSTEIN.md
enum class ZS : uint8_t { Keine, Apfel, Baum, Ast, Wurzel, Knallfass, Funkenfass, Kristall, Faust, Rassel, Helm, Torte, Klunker, Pilz, Krone, Seil, Falle, Schneekugel, Feuer, Zapfen, Leuchter, Kopf, Kugel, Turm, Dach, Schloss, Anker, Windsack, Kissen, Band, Luft, Schluck, Schatten };  // Aufgaben. Neue hier anhängen
constexpr int ZIELARTEN = 33, ZIEL_RUNDEN = 3, ZIEL_STUECKE = 4;
enum class ZM : uint8_t { Aus, Leicht, Voll };  // Aus: direkter Kampf (Arena). Leicht: kurze Aufgabe, danach verwundbar (große Bosse der Arena). Voll: Abenteuer
struct ZielPlan {
    BA art;
    ZS was[ZIEL_RUNDEN][ZIEL_STUECKE];     // je Runde die Panzerstücke der Reihe nach. Leere Zeile: So viele Runden hat er nicht
    std::vector<int> fuellt[ZIEL_RUNDEN];  // diese Angriffe kommen je Runde zwischen den Aufgaben
    Art schar;                             // wer dazwischen vom Rand hereinläuft
};
const ZielPlan* zielPlan(BA a, ZM art = ZM::Voll);  // nullptr: Dieser Boss kämpft wie früher
void zielTestPlan(const ZielPlan& p);               // nur für Tests: noch ein Eintrag für die Arena
struct ZielOrt {                 // ein Ding, um das es gerade geht
    V2 ort;
    float hoch = 1.6f, gross = 1;  // so hoch hüpft der Pfeil, Radius des goldenen Rings
    bool jetzt = true;             // gerade lässt sich damit etwas tun. Sonst: nur schon einmal gezeigt
    int herz = 0, voll = 0;        // eigene Herzen, 0 heißt keine
};
struct Panzer {
    int fertig = 0;              // je erledigtem Stück ein Bit
    int ko = 0;                  // so oft lag er in dieser Runde schon
    int seit = 0, ohne = 0;      // Takte ohne Fortschritt, Takte ohne Gelegenheit
    int hilfe = 0;               // ein Freund ist unterwegs, zählt herunter
    int schar = 0;               // bis die nächsten hereinlaufen
    bool neu = false;            // nach dem Aufrappeln beginnt eine neue Runde
    bool kraft = false;          // ein Kraftschlag hat in dieser Runde schon ein Stück gebrochen
    V2 hilfeOrt;
    std::array<int, 4> nein{};   // so lange bekommt dieser Held kein rotes X mehr
    std::array<int, 4> prall{};  // so oft ist er hintereinander abgeprallt
    std::array<int, 2> ast{};    // Baumriese: Herzen des linken und rechten Asts, 0 heißt abgehauen
    int schlaegt = 0;            // Baumriese: mit diesen Ästen holt er gerade aus, je ein Bit
    bool tau = false;            // Baumriese: das Tauziehen war schon
    bool offen = false;          // Arena: Der Panzer ist in dieser Runde weg, jeder Schlag zählt
};
// Arena: Diese Regel gilt nur für eine Welle
enum class Rg : uint8_t { Keine, Winzig, Nacht, Eis, Riesen, Eilig, Sterne };
constexpr int REGELN = 7;
struct BossWerte {
    std::string name;
    int leben, schaden, punkte;
    float tempo, dick;  // dick: Radius des Körpers über das übliche Maß hinaus
    std::array<float, STUFEN> wucht{1, 1, 1, 1};  // Boss mit Ziel: Schaden im ganzen Kampf mal so viel, je Stufe
    float gruppe = 1;                             // so stark wächst der Schaden mit jedem weiteren Helden, mal so viel wie sonst
    float zaeh = 1;                               // Boss mit Ziel: im Abenteuer so viel mal mehr Leben als in der Arena
    float zaehGruppe = 0;                            // und je weiterem Helden noch um so viel mehr
    float eile = 0;                               // auf Schwer und Hardcore je weiterem Helden: kürzere Pausen und mehr Gefolge
    int lebenZiel = 0;                            // so viel Leben hat er im Abenteuer, wenn es in der Arena anders ist. 0: überall gleich
};
struct BossRegeln {                            // gelten für alle, Zeiten in Ticks, Gruppen nach Schwierigkeit
    int klein, gross, ganz;                    // Ansage je Größe des Angriffs, mal Stufenfaktor
    std::array<int, STUFEN> luecke, pause;     // nach großem Angriff, zwischen den Angriffen
    std::array<float, 4> mehrLeben, mehrLeicht;  // je Spielerzahl, auf Leicht eigene
    std::array<float, STUFEN> stufe;           // Leben mal so viel je Schwierigkeit
    int wanken, wankRuhe;                      // so lange sitzt er wehrlos, so lange füllt sich danach nichts
    float wankSchaden, wankBetaeubt, wankEis;  // was den Balken füllt
    float magierAllein;                        // Leben des Bosses, wenn Pimm allein kämpft
};
struct TorWerte {                       // Burgtor, das die Helden verteidigen
    std::array<int, 4> halt;            // so viel hält es aus, je Spielerzahl
    std::array<float, STUFEN> stufe;    // mal Schwierigkeit
    int brett, repariert, pause, takt;  // je gefundenem Brett, je Reparatur, Ruhe danach, Ticks zwischen zwei Schlägen
};
struct Werte {
    std::array<HeldWerte, HELDEN> held;
    std::array<WaffeWerte, 3> waffe;
    KampfWerte k;
    std::array<GegnerWerte, ARTEN> gegner;
    std::array<StufeWerte, STUFEN> stufe;
    AufstiegWerte auf;
    std::array<BossWerte, BOSSE> boss;
    BossRegeln br;
    TorWerte tor;
    std::array<float, 4> mehrAnzahl, mehrLeben;
    std::vector<Schar> wellen;
    static Werte lade(const std::string& jsonText);  // wirft std::runtime_error mit lesbarer Meldung
};

// ---------- Levelplan, siehe data/level-*.json ----------
struct Flaeche {  // begehbares Rechteck
    V2 a, b;
    bool nachPlatten = false;
    bool nass = false;  // Wasser: nur auf den Seerosen geht es hinüber
    int wal = 0;        // W-6: 1 Nimbus' Haut, 2 sein Bauch. Nur für das Bild
    int ufer = -1;      // welches Stück festes Land, siehe teichNetz
    int nachZwei = -1;  // erst, wenn dieser Zweier offen ist
    int nachKampf = 0;  // erst, wenn so viele Kampfplätze geschafft sind
    bool drin(V2 p, float r = 0) const { return p.x >= a.x + r && p.x <= b.x - r && p.z >= a.z + r && p.z <= b.z - r; }
    V2 mitte() const { return (a + b) * .5f; }
    V2 halb() const { return (b - a) * .5f; }
};
// 4-3 „Die Riesenarmbrust": Maße ab dem linken Rand des Platzes, quer ab der Mitte
constexpr float AB_LANG = 36, AB_QUER = 22, AB_HELD = 3.4f, AB_MAUER = 6, AB_WEIT = 29, AB_TURM = 4;
constexpr int AB_TEILE = 3, AB_FERTIG = 190;
enum class AM : uint8_t { Knochling, Kobold, Fass };
struct AbMann {
    int wann = 0, z = 0, t = 0, stockt = 0, klopfer = 0;  // klopfer: kurze Treffer auf den Schild. z: 0 kommt noch, 1 läuft, 2 umgeworfen, 3 klopft, 4 rennt mit dem Stein weg, 5 fort
    V2 o, wurf;
    AM art = AM::Knochling;
    bool schild = false;
    float v = 0, saat = 0;
};
struct AbBolzen {
    V2 pos, d;
    int wer = 0, t = 0, zahl = 0;
    bool voll = false, lebt = true;
};
struct AbTurm {
    bool da = false;
    float x = 0;
    int etagen = 0, ruck = 0, faellt = 0, gerammt = 0;
    std::array<int, 4> schloss{}, wer{};  // so lange bleibt es noch offen, wer es getroffen hat
};
struct Schanze {
    bool da = false, engel = false;
    int t = 0, pause = 0, stein = 8, voll = 8, fertig = 0, gefallen = 0, best = 0;
    std::array<V2, 4> ziel{};  // das Fadenkreuz jedes Helden, von der Ecke des Platzes aus wie AbMann::o. x = 0: noch keins
    std::array<float, 4> tempo{};
    std::array<int, 4> laed{}, ruht{};
    std::array<bool, 4> will{};
    std::vector<AbMann> mann;
    std::vector<AbBolzen> bolzen;
    AbTurm turm;
};
V2 hofTorteOrt(const Flaeche& f);
V2 hofPlatzOrt(const Flaeche& f, int k);
V2 hofGlockeOrt(const Flaeche& f);
float hofWeit(HT a, int stufe), hofKnall(int stufe);
V2 hofKisteOrt(const Flaeche& f, int k);
float hofWegLang(int weg);
V2 hofWegOrt(const Flaeche& f, int weg, float s);
float hofWegBei(const Flaeche& f, int weg, V2 p);
V2 krOrtAuf(const Flaeche& f, int k);  // hier steht der Kristall auf diesem Platz
// Zwei Eulen je Abschnitt, jede passt nach links und rechts gleich weit auf
inline V2 eulenOrt(const Flaeche& f, int k) { return {f.a.x + BUSCH_AB + 9 + k * (BUSCH_RUNDE / 2), f.a.z - 1.2f}; }
// ---------- Ansturm (ansturm.cpp) ----------
constexpr int SEITEN = 4, SPERRE_ZU = 26;  // rechts, links, hinten, vorn. Ticks, bis eine Sperre steht
constexpr int COUNTDOWN = 5 * TAKT;        // Wellenmodus: vor jeder Welle
struct Schub {
    int nach = 0, seite = 0, seite2 = -1, welle = 0;  // Ticks nach dem vorigen Schub, woher, zu welcher Schar im Level er gehört
    std::vector<Art> wer, grosse;                     // grosse: Starke der Arena
};
struct Luecke {  // hier geht der Weg am Rand eines Platzes weiter. von, bis: ab der Mitte dieser Seite
    int seite = 0;
    float von = 0, bis = 0;
};
struct ArenaWelle {  // was an dieser Welle besonders ist
    BA boss = BA::Keiner;
    float wucht = 1;         // so hart hauen in dieser Welle alle, zum Ausgleich
    BA danach = BA::Keiner;  // stürmt herein, sobald der erste besiegt ist
    Rg regel = Rg::Keine;
    bool tor = false;
    std::array<int, ARTEN> grosse{};  // einzelne Starke: anderthalbmal so groß, viel zäher, lassen sicher etwas fallen
};
// 7-2 Hütchenspiel. Orte von der Platzmitte aus, die Krüge stehen hinten, davor warten alle hinter der Linie
constexpr float HU_LANG = 26, HU_QUER = 17, HU_REIHE = -2.4f, HU_LINIE = .9f;
constexpr int HU_DECKEL = 130;  // so lange liegen die Datteln offen da
enum { HU_ZEIGT, HU_MISCHT, HU_WAEHLT, HU_HOCH };
struct HuKrug {
    int platz = 0, von = 0, dattel = -1;  // dattel: wem sie gehört, -1 eine Maus
    float bogen = 0;                      // so weit schwenkt er beim Tauschen nach vorn aus
};
struct Huetchen {
    std::vector<HuKrug> k;
    int phase = 0, t = 0, zug = 0, zuege = 0, dauer = 1, rest = 0, voll = 1, sicher = 0, versuch = 0, datteln = 0, fertig = 0;
    uint32_t los = 0;  // entscheidet, welcher Computerfreund gut aufgepasst hat
    std::array<int, 4> wahl{-1, -1, -1, -1}, gut{}, steht{}, vor{};  // vor: so lange gilt ein zu früher Druck noch. gut: 1 richtig, -1 falsch
};
struct Treibsand {  // Welt 7: zieht zur Mitte, unten geht es zum Partnerfeld. -1: kommt hier wieder heraus
    V2 pos;
    int partner = -1;
};
constexpr float SAND_R = 2.1f;
constexpr int SAND_WEG = 20, SAND_DAUER = 52;  // so lange verschwindet er, so lange dauert die ganze Rutsche
struct Kampfplatz {
    Flaeche f;
    std::vector<ArenaWelle> arena;  // nur in der Arena, je Welle eine
    float stark = 1;                // Arena: so viel zäher sind hier alle
    std::string titel, lied;  // Arena: Name und Musik dieser Runde
    int jux = 0;              // Arena: welches Spaß-Level das ist
    std::vector<Schar> wellen;  // beim Boss eine leere
    std::vector<int> luft;      // je Welle: so viele Knochlinge sind nur Trugbilder
    BA boss = BA::Keiner;
    std::vector<int> winde{0, 1, 2};  // W-5: welche der drei Winde hier sind, siehe winde.cpp
    int nimbus = 0;  // W-6: 0 auf dem Rücken, 1 vor dem Maul, 2 im Bauch
    int fahnen = 0;     // so viele stehen im Lager der Kobolde. Sind alle daheim, ist der Platz geschafft
    bool zwillinge = false;  // aus den Spiegeln steigen Helden aus Staub
    bool raub = false;  // Kobolde holen sie sich auch vom Mast zurück
    V2 lager, heim;
    bool mitTor = false;  // die Gegner wollen das Tor am linken Rand einschlagen
    V2 tor;
    Kr kraft = Kr::Keine;  // diese Kugel erscheint mit Welle kraftWelle, beim Boss in der zweiten Hälfte
    int kraftWelle = 0;
    V2 kraftOrt;
    SA spiel = SA::Keins;      // hier wird nicht gekämpft, sondern gespielt
    int mehr = 0;              // Minispiel aus dem Menü: so viele Abschnitte oder Runden gibt es zusätzlich zu den dreien
    int teile() const { return 3 + mehr; }
    int parade = -1;           // diese Welle ist die Riesenparade
    std::vector<V2> berge;     // dort stehen dann Staubberge, zu zweit weniger als zu viert
    int neu = -1;  // diese Gegnerart taucht hier zum ersten Mal auf und wird kurz erklärt
};
// Welt 8, moor.cpp
enum class Gold : uint8_t { Schuhe, Handschuhe, Ruestung, Helm, Waffe };  // Lohn der fünf Wolken, in ihrer Reihenfolge
constexpr int GOLDTEILE = 5;
constexpr float GOLD_SCHNELLER = 1.04f, GOLD_WECKT = 1.2f, GOLD_STARK = .05f;
constexpr int GOLD_HERZ = 1;          // die Rüstung: ein halbes Herz mehr
// Alle fünf zusammen: Die goldene Rüstung erwacht. Das gilt dann statt der kleinen Hilfen
constexpr int GOLD_ALLE = (1 << GOLDTEILE) - 1, VOLL_HERZ = 6;  // drei Herzen
constexpr float VOLL_SCHNELLER = 1.1f, VOLL_WECKT = 2, VOLL_STARK = .2f, VOLL_PRALLT = .25f, VOLL_STEHT = .3f;  // steht: so viel schieben Treffer, Wind und Eis noch
constexpr int FEDERN = 5;            // wolke.cpp: so viele Fehler verzeiht eine Wolke
constexpr float WIND_HOCH = 3.4f;   // so hoch trägt der Aufwind
struct Blatt {  // Seerose. Mit Blüte sinkt sie nie
    V2 pos;
    float r = 1.35f;
    bool bluete = false;
    int licht = -1;  // Welt 9: Stein dieser Lichtbrücke, nur bei Licht da
    bool pilz = false;  // 9-2: Leuchtpilz, federt jeden hoch
    bool wind = false;  // Wolken: Aufwind, hier gibt es keinen Boden
    bool schaf = false;  // 9-4: Traumschäfchen, schwimmt zwischen a und b hin und her. vor: Anteil der Runde, den es voraus ist
    V2 a, b;
    float vor = 0;
};
// 9-1 Buddelschacht
constexpr int BU_W = 14, BU_FERTIG = 130;
constexpr float BU_Z = 1.5f, BU_OBEN = 11.2f, BU_LANG = 26, BU_QUER = 14;  // so groß ist ein Feld, so hoch steht die oberste sichtbare Reihe
enum { BU_LUFT, BU_STEIN = 5, BU_PLATTE, BU_WAND };                       // 1 bis 4 sind die Farben
struct BuFeld {
    uint8_t art = 0, wackelt = 0, kaputt = 0;
    bool gem = false, faellt = false;  // faellt: rutschte im letzten Schritt eine Reihe tiefer
};
using BuReihe = std::array<BuFeld, BU_W>;
struct Buddler {
    float x = 0, y = 0, vy = 0;
    int richt = 2, graebt = 0, platt = 0, stampft = 0, fort = 0, zx = 0, zy = 0;  // richt: links, rechts, unten, oben
    int hopp = 0, nochmal = 0;  // B und A kamen etwas zu früh
    int leer = 0;               // so lange schwingt er noch ins Leere
};
struct Buddel {
    std::vector<BuReihe> reihen;
    std::array<Buddler, 4> wer{};
    float kam = 0;  // diese Reihe ist oben im Bild
    int t = 0, platte = -1, funde = 0, kette = 0, fertig = 0, gesehen = 0;
    int seit = 0, einsam = 0;   // so lange ist der Schatz schon offen, so lange stampft schon einer allein
    int hier = 0, brauch = 0;  // Edelsteine in diesem Abschnitt, und wie viele die Platte will
    bool offen = false, schluss = false;
};
// 9-2, pilze.cpp und gluehkinder.cpp
constexpr float RP_R = 2.7f, RP_HOCH = 2.4f, SN_R = 1.35f;
constexpr int RP_TAKT = 78;  // von Landung zu Landung
constexpr float GK_LANG = 26, GK_QUER = 14, GK_HALB = 10.6f, GK_HUT = 1.75f, GK_BETT = 11.2f;  // der Platz von der Seite, x von der Mitte aus. So hoch hält man den Hut, dort sitzt Onkel Schirm
constexpr int GK_FERTIG = 150;
enum { GK_WARTET, GK_FLIEGT, GK_MOOS, GK_BETT_ };
struct Gluehkind {
    int z = GK_WARTET, t = 0, dauer = 1, hops = 0;  // hops: so oft wurde es schon gefangen
    float x = 0, y = 0, von = 0, nach = 0, vonY = 0, nachY = 0, hoch = 1;
    bool dick = false;
};
struct Kinderstube {
    std::vector<Gluehkind> kind;
    std::array<float, 4> x{};
    std::array<int, 4> platt{}, freut{}, richtung{}, steht{}, hopp{};  // hopp: ein kleiner Hüpfer, nur aus Freude
    int t = 0, imBett = 0, neu = 0, fertig = 0, gesehen = 0;
    int moos = 0, umsonst = 0;  // so oft landete in dieser Runde eins im Moos, so oft war Dickerchen für einen allein zu schwer
    bool wurm = false;          // ein Glühwürmchen hält bei Dickerchen mit
};
struct Klingkristall {
    V2 pos;
    int bruecke = -1;  // -1: klingt nur
};
struct KlangLage {
    int wer = -1, ton = 0;  // sein Ziel in der Gegnerliste, so lange schwingt er noch
};
struct Lichtsteg {
    int von = -1, bis = -1, hier = -1, dort = -1;  // erster und letzter Stein, die Ufer davor und dahinter
    float lang = 0;
};
constexpr float KLANG_WEIT = 9;  // so weit hört ihn ein Schwarm
struct BlattLage {
    int last = 0, weg = 0;  // so lange steht schon jemand darauf, so lange ist es noch unter Wasser
};
constexpr int BLATT_TRAEGT[STUFEN] = {165, 130, 108, 90}, BLATT_WEG = 84;
constexpr float WIPPE_LANG = 3.4f;
// 8-1 Froschmaul
constexpr float FM_LANG = 26, FM_QUER = 16, FM_WEIT = 10;
struct FmFliege {
    int z = 0, art = 0, t = 0, dreht = 0, nr = 0;  // z: 0 fliegt, 1 hängt an einer Zunge, 2 weg. art: 1 golden, 2 dicker Brummer
    V2 pos, v, heim;
};
struct FmZunge {
    int z = 0, t = 0, ruht = 0, hat = -1;  // z: 1 raus, 2 zurück, 3 klebt am Brummer
    float lang = 0;
    V2 d{0, -1};
};
struct Froschmaul {
    std::vector<FmFliege> f;
    std::array<FmZunge, 4> z;
    int t = 0, satt = 0, gesamt = 0, neu = 0, nr = 0, pause = 0, fertig = 0;
    std::array<int, 4> merkt{}, blind{};  // merkt: A kam etwas zu früh. blind: so lange zielt er schon nicht mehr
    int rutscht = 0;  // so oft ist die Zunge am Brummer abgerutscht, weil keiner half. Dann wird er müde
};
// 8-2, nebel.cpp
constexpr float GASSE_HALB = 2.25f, NB_NIMMT = 2.6f;  // NB_NIMMT: so nah an der Laterne wirkt Y
struct Gabel {  // drei Gassen von a bis b, z ist ihre Mitte
    float a = 0, b = 0;
    std::array<float, 3> z{};
};
struct Irr {
    std::array<int, 3> art{}, wen{};  // Spruch: 0 bei mir, 1 bei mir nicht, 2 bei X, 3 bei X nicht, 4 X flunkert
    std::array<bool, 3> aus{};        // hier geht es nicht mehr hinein
    int richtig = 0, versuch = 0, geloest = 0, t = 0, seit = -999, wer = -1;
    bool nah = false;
    bool stimmt(int k, int weg) const;
    int loesung() const;
};
constexpr float KN_SCHRITT = .3f, KN_DICK = .82f;
constexpr int KN_PUNKTE = 44, KN_HALS = 11;  // so viele Punkte hinter dem Kopf zählen noch zum Hals
struct KnLeib {
    int wer = -1, ruht = 0, jagt = 0, wut = 0, mal = 0;
    bool frei = false;
    V2 knoten;
    std::array<V2, KN_PUNKTE> spur{};  // die Spur des Kopfes, dort liegt der Leib
};
constexpr float NB_LANG = 26, NB_QUER = 18;
constexpr int NEBEL_FEST = 7;  // so lange muss Licht auf einen Nebelgeist fallen
struct Nebellampe {
    V2 ort;
    int wer = -1, t = 0, hatT = 0, blitz = 0, leuchtet = 0, soll = 0, da = 0, neu = 0, muhme = -1, stand = 0, fertig = 0, gesehen = 0;
    bool begonnen = false;
};
// 9-3, grube.cpp und berta.cpp
constexpr float HEBEL_R = 1.5f;
struct GleisPlan {
    V2 a, b, c, w, hebel;  // Loren rollen von a nach b. Mit Weiche bei w: umgelegt nach c. hebel: dort steht der Hebel
    bool weiche = false;
    float lang(bool ab) const;
    V2 ort(float s, bool ab) const, mitte() const;
};
struct Gleis {
    int z = 0, t = 0, klack = 0, traf = 0, hat = -1, lauf = 0;  // z 1: es klingelt oder rollt. hat: wer den Hebel zuletzt umgelegt hat
    float s = -1;                                               // so weit ist die Lore, -1: keine da
    bool ab = false, fest = false;                              // Weiche umgelegt. fest: so fährt diese Lore
};
constexpr int FR_WEICHEN = 3;
constexpr std::array<float, FR_WEICHEN> FR_WEICHE{7.8f, 14.3f, 20.8f};  // so weit hinter dem Start liegen die Weichen
enum { FR_STEHT, FR_ROLLT, FR_FALSCH, FR_LIEGT, FR_HEIM, FR_DA };
struct Fracht {
    int z = FR_STEHT, t = 0, wer = -1, weiche = 0, daneben = 0;  // weiche: die nächste, die kommt
    float s = 0, ast = 0, von = 0;
};
constexpr int BT_GLOCKEN = 4;
struct BtGlocke {
    int wer = -1, ton = 0, verbogen = 0;  // wer: ihr Körper in der Gegnerliste
};
struct Berta {
    std::array<BtGlocke, BT_GLOCKEN> glocke;
    int klang = -1, klangT = 0, ruft = -1, zielK = -1;  // welche Glocke sie hört, wer geläutet hat, wohin sie gerade fährt
    int steckt = -1, male = 0, geduld = 0, seit = 0;    // steckt: an dieser Glocke im Fels
    int fahrten = 0, schritt = 0, brummt = 0, traf = 0;
    bool faehrt = false;
    float tief = 0;                                     // 1: ganz unter der Erde
};
// 9-4, schaefchen.cpp und pst.cpp
constexpr int HERDE_N = 5;
constexpr float HERDE_LUECKE = 1.5f, DK_LANG = 11, DK_SPANNT = 2.2f;
struct HerdePlan {
    V2 a, b;  // im Kampf hüpfen die Schäfchen von a nach b
};
struct Herde {
    int t = 0;
    float s = -1;  // so weit ist das erste, -1: keine da
};
// W-1, wolke.cpp: drei Wolken an einem Balken. kipp: -1 ganz links unten, 1 ganz rechts unten
constexpr float WA_R = 1.35f, WA_GERADE = .3f;
constexpr int WA_SCHWUNG = 3;
// W-2, donner.cpp: drei Schläge zählen, beim vierten kracht es
constexpr int DO_SCHLAG = 30, DO_LANG = 4 * DO_SCHLAG;
struct Blitzfeld {
    V2 pos;
    float r = 1.7f;
    int wann = 0;  // 0 jedes Mal, 1 und 2 im Wechsel
};
constexpr float KE_WEIT = 3.4f;  // so weit reicht eine Hand
constexpr int KE_LAMPEN = 3;
struct Kette {
    std::array<bool, MAX_SPIELER> haelt{};
    int drin = 0, lampen = 0;  // drin: wer von der Wolke aus angeschlossen ist, als Bits
    bool zu = false;           // bis zum Tor geschlossen
};
// W-3, hagel.cpp: Was die Burg wirft, werfen wir zurück
struct Hagelturm {
    V2 pos;
    int haelt = 2;      // so viele Treffer
    bool uebt = false;  // der alte am Anfang: wirft langsam und schubst nur
};
struct TurmLage {
    int heil = 2, bebt = 0;
    V2 wo;  // hierhin zielt er
};
enum { HK_LADEN, HK_ZIELEN, HK_FEUERN };
constexpr int HT_SAGT = 58, HT_FEST = 14;  // so lange zielt ein Turm. HT_FEST: so lange vor dem Wurf wandert die Linie nicht mehr
constexpr int HK_TREFFER = 3, HK_FLUG = 26, HR_OFFEN = 420, HR_GLITZERT = 120;
constexpr float HK_LUKEN = 4.2f, HK_GENAU = .2f, HK_NAH = 1.25f;  // so weit liegen die Luken auseinander, und so genau muss es sein (1 = eine Luke weiter)
struct HagelKorn {
    bool lebt = false;
    V2 pos;
    int t = 0;
};
struct Hagelkanone {
    int t = 0, treffer = 0, auf = -1, aufT = 0, ruhe = 0, letzt = -1;  // auf: diese Luke ist offen
    int schuss = -1, wer = -1, half = -1, wurf = 0, wen = 0;            // schuss: so lange fliegt das Korn schon
    float zeigt = 0, hoch = 0, nach = 0;                                // zeigt: -1 obere Luke, 1 untere. hoch: 1, solange einer das Rohr hält
    bool geladen = false;
    std::array<bool, MAX_SPIELER> traegt{}, haelt{}, druck{};
    std::array<HagelKorn, 6> korn{};
};
// W-4, vogelzug.cpp: Vorn fliegen macht müde. Alles von der Mitte des Schwarms aus, die Welt zieht vorbei
constexpr float VZ_WEG = 52, VZ_TEMPO = 7, VZ_FERN = 15.5f, VZ_SAMMELT = 3.6f, VZ_HINTEN = 7.6f, VZ_VORN = 6, VZ_QUER = 5.4f;  // WEG: so weit liegen Start und Landung auseinander. FERN: so weit ist das Gewitter höchstens weg
constexpr float VZ_WARN = .34f, VZ_DICK = .42f, VZ_BAHN = 1.25f, VZ_HALB = 40;  // DICK: kleiner als die Gans aussieht. HALB: so weit vor dem Ziel wartet der lange Drache
constexpr int VZ_AB = 80, VZ_ROLLE = 20, VZ_BOE_SAGT = 80, VZ_BOE = 130, VZ_SCHLEIFEN = 3, VZ_ZIELT = 74, VZ_FEGT = 40, VZ_WECKT = 480, VZ_MEINT = 44;
enum { VD_WOLKE, VD_SCHWARM, VD_BOE, VD_STERN };
struct FlugDing {
    float s = 0, z = 0, r = 1.2f;  // so weit nach dem Abflug. r: Halbmesser, beim Schwarm wie viele
    int art = VD_WOLKE;
};
struct FlugPlan {
    float lang = 240, drache = 0;  // drache: ab hier kommt der lange Drache, 0 nie
    std::vector<FlugDing> dinge;
};
struct VzFeind {
    bool lebt = false, papier = false;  // papier: ein Papierflieger, sonst eine Staubfledermaus
    V2 o, v;
    int t = 0;
};
// W-5: die drei Winde, siehe winde.cpp
enum { WI_HUSCH, WI_PUSTA, WI_WIRBEL, WINDE };
constexpr int WI_SAECKE = 3, WI_KISSEN = 4;  // die vierte Regenwolke gibt es nur bei Nimbus
struct WiSack {
    V2 ort;
    int wer = -1;   // hält ihn auf
    float auf = 0;  // so weit ist er offen
};
struct WiKissen {
    int z = 0, t = 0, wer = -1, dauer = 1;  // z: 0 weg, 1 schwebt herunter, 2 liegt, 3 in der Hand, 4 fliegt
    V2 o, v;
    float h = 0;
};
struct Winde {
    int zahl = WINDE;
    std::array<int, WINDE> wer{0, 1, 2}, muede{};  // wer in boss.teil steckt, und wie lange er noch schläft
    std::array<WiSack, WI_SAECKE> sack{};
    std::array<WiKissen, WI_KISSEN> kissen{};
    V2 band;                                       // Ende von Wirbels Band
    std::array<int, MAX_SPIELER> haelt{}, ruhe{};  // so lange hält er das Band schon. Ruhe: es ist ihm gerade durchgerutscht
    int zug = 0, letzt = -1, bahn = 0, dauer = 1, ab = 0;
    bool gehalten = false;
};
// W-6 Nimbus, der Himmelswal: auf dem Rücken, vor dem Maul, im Bauch
enum { NI_RUECKEN, NI_MAUL, NI_BAUCH, NI_TEILE };
enum { NI_HOLT, NI_WELLE, NI_REGEN, NI_REIHEN };  // Angriffe. Holt: der große Hicks oder tief Luft holen, die Gelegenheit zur Aufgabe
constexpr int NI_SEILE = 4;
struct NiSchatten {
    int ge = -1, wem = 0, leben = 0, z = 0, t = 0, dauer = 0, ruhe = 0;  // ge: sein Körper, -1 zerplatzt. wem: So sieht er aus, und der trifft ihn nicht. z 1: holt aus
};
struct Nimbus {
    int teil = 0, bahn = 0, frei = 0;
    std::array<V2, NI_SEILE> seil{};
    std::array<int, NI_SEILE> wer{-1, -1, -1, -1};  // wer sich dort festhält
    std::array<NiSchatten, MAX_SPIELER> schatten{};
    int uhr = 0, dran = -1, tausch = 0, dreh = 0;
};
struct VzSchuss {
    bool lebt = false, heim = false;  // heim: Klappers Arm kommt zurück
    V2 o, v;
    int wer = 0, t = 0, traf = 0;
    float r = .3f;
};
enum { VK_FEHLT, VK_KOMMT, VK_SCHWEBT, VK_HAENGT, VK_ZIELT, VK_FEGT, VK_WEG };
struct VzDrache {
    int z = VK_FEHLT, t = 0, leben = 0, schleifen = VZ_SCHLEIFEN, haelt = -1, wurf = 0, wen = -1, frei = 0;  // frei: so lange hält ihn schon keiner
    V2 o{15, 0}, ende{9, 0};
    float bahn = 0;
};
struct Vogelzug {
    int k = -1, t = 0, bereit = 0, vorn = -1, vornT = 0;  // k: dieser Flug läuft gerade
    float s = 0, zog = 0, tempo = 1, sturm = VZ_FERN;     // zog: so weit ist die Welt schon vorbeigezogen, auch wenn der Drache den Landeplatz versperrt
    int boe = 0, blitz = 0;
    size_t naechst = 0;
    std::array<V2, MAX_SPIELER> o{}, v{}, roll{};
    std::array<float, MAX_SPIELER> puste{1, 1, 1, 1};
    std::array<bool, MAX_SPIELER> matt{};
    std::array<int, MAX_SPIELER> schatten{}, rolle{}, rollRuhe{}, rollMerk{}, schussRuhe{}, weckt{}, wer{};  // schatten: so lange zählt er noch als geschützt
    std::array<VzFeind, 12> feind{};
    std::array<VzSchuss, 16> schuss{};
    std::vector<uint8_t> weg;  // eingesammelte Sterne
    VzDrache drache;
};
struct Waage {
    std::array<int, 3> wer{-1, -1, -1};
    float kipp = 0, seite = 1, stoss = 0;
    int laeuft = 0, schwung = 0, ruhe = 0, t = 0, wartet = 0;
    bool bereit = false;  // seit dem letzten Schwung ist jemand richtig gesprungen
    std::array<bool, MAX_SPIELER> oben{}, druck{}, war{};
    bool gerade() const { return kipp < WA_GERADE && kipp > -WA_GERADE; }
};
struct Decke {
    std::array<float, 2> s{}, zieht{};  // so weit ist jeder Zipfel
    std::array<int, 2> wer{-1, -1};
    int sagt = 0;
};
constexpr float PS_LANG = 28, PS_QUER = 14, PS_START = -11, PS_ZIEL = 10.4f;
constexpr std::array<float, 2> PS_KISSEN{-3.9f, 3.2f};
constexpr int PS_FERTIG = 170;
enum { PS_SCHNARCHT, PS_GLEICH, PS_STILL };
struct Pst {
    int t = 0, z = PS_SCHNARCHT, zt = 0, dauer = 200, fertig = 0;
    int da = 0, geholt = 0, erwischt = 0;       // so viele Sachen liegen schon in seiner Hand, so viele sind unterwegs oder da
    std::array<int, 4> traegt{-1, -1, -1, -1};  // die wievielte Sache
    std::array<V2, 4> v{};
    std::array<int, 4> ruht{};                  // so lange hat er sich nicht bewegt
    std::array<int, 4> weg{};                   // wird gerade zurückgepustet oder hüpft zum Start
    std::array<bool, 4> heim{}, rutscht{}, faul{};  // faul: hat den Controller weggelegt, für ihn muss in dieser Runde keiner etwas holen
    std::array<float, 4> von{}, nach{}, will{};
    bool grosse = false;                        // der Riesenteddy
    float teddy = PS_START, teddyV = 0, teddyVon = 0, teddyNach = 0;
    int teddyT = 0;
};
// Ab Level 31, sturm.cpp: Aufgaben, die nur zwei schaffen
struct ZweiPlan {
    int art = 0;  // 0 schweres Tor, beide halten Y. 1 Sonnenplatten, beide stehen darauf. 2 Freundeswurf: griff[0] Handabdruck vor dem Graben, griff[1] Kurbel dahinter, ort Mitte der Brücke. 3 Schlangenkorb: griffe Flöten davor und dahinter, ort der Korb
    V2 griff[2], ort;
    // 13 Vogelzug: griff[0] Startplatz, griff[1] Landeplatz 52 m dahinter, flug: was unterwegs kommt
    int flug = -1;
    // 12 Zugbrücke: griffe die beiden Tortürme, ort Mitte der Brücke
    // 11 Hagelkanone: griff[0] die Kanone, griff[1] die mittlere Luke, ort Mitte der Mauer, die als Brücke herunterfällt
    // 10 Blitzkette: griffe und dritte die drei Plätze der Gewitterwolke, tor die Lampen, ort Mitte der Notenbrücke
    V2 dritte, tor;
    // 9 Wolkenwaage: griffe die linke und die rechte Wolke, dazwischen die mittlere, ort Mitte der Wolkenbrücke dahinter
    // 8 Decke: griffe die beiden Zipfel, ort der eisige Atem dahinter
    // 7 Fracht: griff[0] hier steht die Lore, griff[1] vor dem Felsen, ort der Fels
    // 6 Riesenpilz: griff[0] seine Mitte vor der Schlucht, griff[1] wo sie landen, ort Mitte der Schlucht
    // 5 Quak-Echo: griffe die beiden Steine, ort das Schilftor
    // 4 Blattwippe: griff[0] tiefes Ende vor dem Schilf, griff[1] Seil dahinter, ort Mitte der Brücke. Das hohe Ende liegt hinter dem tiefen
    V2 wippe() const { return griff[0] - norm(ort - griff[0]) * WIPPE_LANG; }
};
struct Zweier {
    bool offen = false, wurm = false;  // wurm: ein Glühwürmchen hilft, weil einer zu lange allein ist
    float auf = 0;
    std::array<int, 2> wer{-1, -1};
    int geduld = 0, t = 0;
    int traeger = -1, last = -1, hebt = 0, letzt = -1;  // Freundeswurf: wer hebt wen, wie lange schon, wer hat zuletzt geworfen
    // Schlangenkorb: auf welcher Seite jeder ist, wie lange er unbemerkt an der Schlange steht, wo er eben war. auf: so sehr tanzt sie. schnapp: springt gerade heraus
    std::array<int, 4> seite{-1, -1, -1, -1}, rein{};
    std::array<float, 4> eben{};
    int schnapp = 0, wen = -1;
};
// 8-4, quaken.cpp
constexpr float ECHO_R = 1.05f, BS_LANG = 26, BS_QUER = 18, BS_R = 7.6f, BS_STEIL = .34f;  // ab BS_STEIL rutscht auch Oma Unk
enum { EZ_WARTET, EZ_VOR, EZ_NACH, EZ_PAUSE };
struct Quaktor {
    int z = EZ_WARTET, t = 0, runde = 0, an = 0, lang = 0, fehler = 0;
    std::array<int8_t, 8> folge{};
    std::array<int, 2> hell{};    // so lange leuchtet der Stein noch
    std::array<int, 2> stumm{};   // so oft kam von hier keine Antwort
};
struct Sumoblatt {
    V2 kipp;  // Neigung, Länge höchstens 1
    int t = 0, soll = 0, da = 0, neu = 0, oma = -1, fertig = 0, plumps = 0, gesehen = 0;
    std::array<int, 4> steht{};  // so lange läuft er schon nicht mehr
    bool steil = false;
};
constexpr float KORB_R = 2.6f;  // so weit reicht die Schlange, längs im Gang
constexpr int WURF_HAELT = 150, WURF_LUFT = 46;  // so lange darf man jemanden halten, so lange fliegt er
constexpr float WURF_HOCH = 1.5f;
// 7-4 Mumienkegeln. Orte von der Platzmitte aus, links stehen die Helden hinter der Linie, rechts die Mumien
constexpr float KE_LANG = 27, KE_QUER = 14, KE_LINIE = -7.4f, KE_ENDE = 12.6f, KE_R = .5f, KE_MUMIE = .55f, KE_DICKE = .95f;
enum { KM_STEHT, KM_DREHT, KM_WEG, KM_DRUECKT };
struct KeMumie {
    V2 pos, v, heim;
    int z = KM_STEHT, t = 0, wackelt = 0, voll = 0, wen = -1, wer = -1, reihe = 0;
    bool dick = false, da = true;
    float dreh = 0;
};
struct KeKugel {
    bool lebt = false;
    V2 pos, v;
    int wer = 0, t = 0, zahl = 0;
    float rollt = 0;
};
struct Kegeln {
    std::vector<KeMumie> m;
    std::array<KeKugel, 10> k;
    std::array<int, 4> laed{}, ruht{}, warf{};  // warf: wann er zuletzt gekegelt hat
    std::array<uint8_t, 4> vor{};  // A kam knapp zu früh
    int t = 0, welle = 0, pause = 0, fertig = 0, um = 0, wurf = 0, beste = 0;
};
// 7-4 Gedächtnis der Sphinx. Orte von der Platzmitte aus: Sphinx hinten, davor die Platte, die ihre Tafel aufhält, vorn die Drehsäulen
constexpr float SX_PLATTE_Z = -3.2f, SX_SAEULE_Z = 4.4f, SX_PLATTE_R = 1.3f, SX_NAH = 1.7f;
constexpr int SX_GEDULD = 45 * 60;  // so lange kommt nichts voran, dann dreht der Computerfreund auch selbst
constexpr int SX_ZEICHEN = 5;  // Sonne, Mond, Stern, Auge, Welle
enum { SX_KOMMT, SX_RAET, SX_ANTWORT };
struct SxDieb {  // kleine Mumie, die Säulen verdreht
    bool lebt = false;
    V2 pos;
    int saeule = 0, t = 0, dreht = 0, weg = 0;
};
struct Sphinx {
    std::vector<int> soll, ist;
    std::vector<int> ruck;  // so lange dreht sich diese Säule noch
    std::array<SxDieb, 3> dieb;
    int phase = SX_KOMMT, t = 0, tafel = 0, offen = 0, richtig = 0, versuch = 0, diebIn = 0, fertig = 0, wer = -1, leer = 0;  // tafel: Takt ihrer Uhr, offen: 0 bis 30, wer: steht auf der Platte
    int ungeduld = 0, beste = 0;  // so lange stimmt schon nicht mehr als zuvor
};
struct Seilstrecke {
    Flaeche f;
    std::vector<V2> pfosten;
    bool laeufer = false;
};
constexpr float SEIL_LANG = 17;  // so weit reicht das Seil
enum class SW : uint8_t { Ruhe, Zieht, Pustet };
struct Laeufer {  // Steppenläufer
    bool lebt = false;
    V2 pos;
    float y = 0;
    int t = 0, traf = 0;
};
struct Ruediger {  // 7-3, ruediger.cpp
    std::array<int, 6> melone{-1, -1, -1, -1, -1, -1};     // Nummern in dinge
    std::array<int, 4> letzt{}, zaehlt{};                  // letzter Hüpfer und wie viele hintereinander
    std::array<bool, 4> luft{};
    int hoerer = -1, ruhe = 0, satt = 0, kaut = 0;         // hoerer: wem er zuschaut
    float saugt = 0;
    int lauf = 0, laufT = 0, laufLang = 1, schwanzT = 0, schwanzLang = 1;
    int geduld = 0, trudiT = 0;                            // so lange kam keine Melone. Dann springt Trudi ein: hoerer 4 heißt, sie hüpft. trudiT: sie wirft gerade
    V2 schwanz, schwanzZu{0, 1}, trudi;
};
// 7-5 Königin Rasselina, rassel.cpp: Sticht sie nach dem einen, packt der andere die Rassel
enum { RK_HUCKE, RK_HUEPFT, RK_KUGEL, RK_KICHERT, RK_HEIM };
struct Skorpionkind {
    int z = RK_HUCKE, t = 0;
    V2 pos, v, von, nach;
    float y = 0;
};
constexpr int RK_KINDER = 6;
constexpr float RK_GREIFT = 1.9f;  // so nah muss man an der Rassel sein
struct Rasselina {
    V2 ort;                                                // hier steckt die Rassel
    int steckt = 0, lang = 1, opfer = -1, war = -1;                  // so lange noch, so lange insgesamt, wen sie anschaut
    float ruettel = 0;
    std::array<bool, 4> packt{}, hielt{}, merkt{};                  // merkt: der Angeschaute hat es gerade selbst versucht
    int geduld = 0, geschafft = 0, fest = 0, schon = 0;    // fest: so lange steckt sie schon, schon: zielFertig() dabei
    bool hilft = false;                                    // die Schlange zieht mit
    std::array<V2, 7> bahn{};                              // Rolle: Ecken
    std::array<int, 7> bahnLang{};
    int ecken = 0, ecke = 0, rollT = 0, schnitt = 0;
    std::array<Skorpionkind, RK_KINDER> kind;
};
// 8-3, haus.cpp
struct Tritt {  // ein Riesenfuß: erst der Schatten, dann steht er kurz
    V2 ort;
    int t = -1, ansage = 1, richtung = -1;
    bool links = false;
};
struct Stapf {
    int zone = -1, richtung = -1, wartet = 0, n = 0;
    float x = 0, mitte = 0;
    std::array<Tritt, 5> tritt;
};
enum { KZF_DA, KZF_HEBT, KZF_STECKT, KZF_SCHLAEFT };
constexpr float KZ_STUBE_X = 9, KZ_STUBE_Z = 5.6f, KZ_GREIFT = 1.7f, PI_KZ = 3.14159f;  // so nah muss man an der Kordel sein
struct KzFuss {
    V2 ort;
    int z = KZF_DA, t = 0;
    float muede = 0;
    V2 von, nach;
};
struct Knarz {
    std::array<KzFuss, 4> fuss;
    int dran = 0, steckt = 0, lang = 1;           // welcher Fuß stampft, so lange steckt er noch
    std::array<int, 2> zieht{-1, -1}, hielt{-1, -1};  // wer an welcher Kordel zieht
    float zug = 0;
    int geduld = 0, sass = 0, wege = 1, seit = 0, ratlos = 0;  // ratlos: so lange schläft schon kein Fuß mehr ein
    bool wurm = false;
    bool innen = false, ruecken = false;          // in der Stube, der Wecker liegt auf dem Rücken
    float kipp = 0, seite = 1;                    // so schief ist die Stube, 1 = alles rutscht nach rechts
};
// 9-5, dorfnot.cpp
constexpr float DN_LANG = 24, DN_QUER = 15, DN_RX = 10.4f, DN_RZ = 6.2f, DN_R = 1.05f;
constexpr int DN_HAEUSER = 5, DN_FERTIG = 170;
enum { DN_RUHE, DN_SAGT, DN_KIPPT };
struct DnHaus {
    V2 pos, v, nach;     // von der Platzmitte aus
    int weg = 0;         // gefallen: so lange dauert es, bis es wieder steht
    float hoch = 0;      // macht gerade einen Satz
};
struct Dorfnot {
    std::array<DnHaus, DN_HAEUSER> haus{};
    V2 kipp, dort, neigt;  // kipp: Neigung. dort: Auf dieser Seite geht es hinunter. neigt: nur, was er selbst tut
    int z = DN_RUHE, t = 0, dauer = 110, takt = 0, geschafft = 0, versuche = 0, gefallen = 0, fertig = 0;
    bool fiel = false, niest = false;
    int gegen = 0;  // so lange stemmen sie sich bei diesem Wackeln schon dagegen
};
// 9-5, granit.cpp
enum { GR_FREI, GR_STECKT };
constexpr float GR_LANG = 26, GR_QUER = 12, GR_KITZELT = 1.9f, GR_HOCH = 3.3f, GR_KLATSCHT = 5;
constexpr int GR_MOOSE = 3;
struct Granit {
    int z = GR_FREI, hand = 0, lockt = -1;                            // hand: 0 links, 1 rechts. lockt: ihn meint die Faust
    std::array<int, GR_MOOSE> platt{};                                // so lange ist dieses Moos noch platt
    V2 schatten, wo;
    bool gesperrt = false, ohr = false, wurm = false;                 // wurm: Ein Glühwürmchen kitzelt. gesperrt: Der Schatten steht, gleich kracht es
    float schwebt = 0, seite = 1, breit = 1;
    int fest = 0, rest = 0, restLang = 1, zieht = 0, gekitzelt = 0;   // fest: So lange hält es noch ohne Kitzeln
    std::array<float, 4> auf{}, fiel{};                               // auf: 0 unten, 1 oben am Ohr
    std::array<int, 4> kitzelt{}, stolpert{}, haut{};
    std::vector<float> kiesel;                                        // wo auf dem Arm, 1 oben
    int kieselT = 0, geduld = 0, male = 0, seit = 0, daneben = 0;  // daneben: so oft hintereinander ging die Faust auf Stein
    int wischtT = 0, wischtAb = 1, wischtLang = 1, klatschtT = 0, klatschtAb = 1, niest = 0;
};
// 8-5, grossmaul.cpp und zaehne.cpp
enum { GM_ZU, GM_AUF, GM_KLEMMT, GM_GURGELT };
constexpr float GM_LANG = 26, GM_QUER = 17, GM_GREIFT = 2.5f, GM_NIMMT = 1.6f, ZP_LANG = 22, ZP_QUER = 13, ZP_GREIFT = 1.9f, ZP_ZIEHT = 3.4f;
constexpr int ZP_ZAEHNE = 10;
struct GmBalken {
    V2 pos;
    int wer = -1, neu = 0;  // wer ihn trägt. neu: so lange dauert es, bis der nächste angeschwemmt wird
};
struct Grossmaul {
    int maul = GM_ZU, klemmt = -1, lose = 0, holz = 0, holzLang = 1;  // klemmt: wer den Balken hält, -1 das Glühwürmchen
    bool hielt = false;
    std::array<GmBalken, 2> balken;
    int platz = 0, naechster = 0, taucht = 0;                         // 0 rechts, 1 hinten, 2 links
    float tief = 0;                                                   // 1: ganz unter Wasser
    int geduld = 0, male = 0, seit = 0, biss = 0, hicks = 0;          // seit: Angriffe ohne offenes Maul
    float seite = 1, fegt = 1, schwenkt = 1;
    int fegtT = 0, fegtAb = 1;
    V2 zielt;
};
struct Zahnputz {
    std::array<bool, 4> nass{};  // von dieser Welle schon erwischt
    std::array<float, ZP_ZAEHNE> schmutz{};                           // 1 ganz staubig, 0 blank. 0 bis 4 oben, 5 bis 9 unten
    std::array<int, 4> putzt{-1, -1, -1, -1};
    std::array<bool, 4> zieht{};
    int t = 0, soll = 0, da = 0, neu = 0, welle = 0, takt = 0, lang = 1, fertig = 0, gesehen = 0;
    float zug = 0;                                                    // 1: die Tuba ist heraus
    bool offen = false;                                               // er macht „Aaaa"
};
struct Sturm {
    SW z = SW::Ruhe;
    int t = 0;
    float kraft = 0;
    bool vorbei = false;  // Rüdiger ist wach
    std::array<int, 4> haelt{-1, -1, -1, -1}, flattert{};
    int geduld = 0;       // so lange kommt am Seil keiner weiter. Dann hält ein Glühwürmchen das Seil
    bool wurm = false;
    float weit = -1e9f;
    std::array<float, 4> bis{};
    std::array<Laeufer, 5> lauf;
};
enum class DA : uint8_t {
    Haufen,
    Truhe,
    Goldtruhe,
    Klangkiste,
    Saft,
    Schild,
    Platte,
    Tor,
    Laterne,
    Keks,
    Baum,
    Busch,
    Glocke,
    Schlaefer,
    Blume,
    Wimpel,
    Bewohner,
    Brett,
    Wurzel,  // hier wandert eine los, sobald jemand in die Nähe kommt
    Wurfbaum,  // steht am Rand und wirft beim Apfel-Tennis. nr: so viel Staub sitzt noch darin
    Brunnen,   // da hinein gehören die kugelrunden Schleime. nr: so viele planschen schon
    Bande,     // Federpilz, an dem alles abprallt
    Katapult,  // nr: 1 = geladen. wer: schießt gerade. spannt, ziel: wohin
    Steine,    // Steinhaufen, nr: so viele liegen da
    Seil,      // hängt am Burgtor. prall: so lange ruht es noch
    Krake,     // sitzt in seinem Tümpel. fertig: ohne Staub, winkt
    Schneehaufen,  // da hinein gehören die Gegner. t: Takte seit dem letzten, nr: so viele schon
    Eisfels,       // steht im Weg, Robben holen sich daran eine Beule
    Muetze,        // hat ein Wicht verloren
    Gloeckchen,    // eingefroren, bis Funkel in der Nähe ist. auf: so weit ist es getaut
    Flocke,        // schwebt über der Schlucht, ein Schneeball holt sie. Danach liegt sie am Rand
    Feuerschale,   // beim Brummelyeti. nr: so lange ist sie noch aus, 0: brennt
    Bruch,         // Krug, Kiste, Fass oder Strauch zum Kaputthauen. nr: Sorte (BR), wer: Platz in der Gegnerliste oder -1
    Podest,        // Baumstumpf oder Steintrommel zum Hinaufspringen. nr: 1 niedrig, 2 hoch. fund: liegt oben, für alle
    Burgtor,
    Piekser,  // Platte mit Stacheln, die im Takt herausschnellen. loch: halbe Größe, nr: Versatz im Takt
    Maul,     // steinernes Maul in der Wand, spuckt Steine. dreh: wohin, loch.x: so weit rollen sie, prall: in dieser Runde zerbrochen
    Luft,     // Trugbild ohne Schatten, verpufft in der Nähe. nr: 0 Truhe, 1 Goldtruhe, 2 Saft, 3 Palme, 4 Karren
    Oase      // nr: 1 die echte, jedes Mal eine andere. schar: springt aus einer falschen heraus
};
enum class FP : uint8_t { Ruht, Warnt, Trifft };  // Fallen
constexpr float PODEST_H[4] = {0, .95f, 1.75f, 2.9f}, PODEST_R = 1.25f;  // Höhe und Radius der Trittfläche
enum class BR : uint8_t { Krug, Kiste, Fass, Strauch, Sandball, Melone, Knallfass, Funkenfass };  // Sandball: nur vom Ameisenlöwen. Melone: nur bei Rüdiger. Knallfass, Funkenfass: nur bei Bossen, knallfass.cpp
extern const char* const BRUCH_NAMEN[4];
enum class Fund : uint8_t { Nichts, Herz, Stern, Wuerfeln, Item };  // was darin liegt
// Rucksack, rucksack.cpp
enum class It : uint8_t { Herztrank, Heilwolke, Nebelkugel, Stinkbombe, Helfertier, Schutztrank };
constexpr int ITEMS = 6, ITEM_VOLL[ITEMS] = {3, 2, 2, 2, 1, 1};  // mehr passen nicht hinein
extern const char* const ITEM_NAMEN[ITEMS];
constexpr int WALPFEIFE = ITEMS;  // der Platz hinter den sechs: eine für alle zusammen, Welt::pfeife zählt sie. Regeln in lohn.cpp
constexpr float FLUEGEL_SINKT = 2.6f;  // Wolkenflügel: so langsam sinkt, wer B hält
constexpr int HELFER_HOPS = 20;
struct Helfertier {  // kleiner goldener Schleim, niemand kann ihm etwas tun
    int t = 0, hops = 0, pause = 0;
    V2 pos, von, nach, blick{0, 1};
};
constexpr float KAT_R = 3.f, STEIN_R = 2.3f, RIESEN_R = 3.4f;  // so weit vom Katapult kann man es bedienen, so weit wirkt ein Stein und einer zu zweit
struct Ding {
    Fund fund = Fund::Wuerfeln;  // Bruch: fester Inhalt, sonst entscheidet das Glück
    DA art = DA::Haufen;
    V2 pos;
    float dreh = 0;
    std::string text;
    bool herz = false;       // Inhalt der Truhe: Herz für jeden, sonst voller Stern für jeden
    bool fertig = false;     // Haufen weg, Truhe offen, Saft getrunken, Tor auf, Laterne brennt
    int t = 0;               // Ticks, seit es fertig ist. Baum: bis zum nächsten Apfel
    float auf = 0;           // Truhe: 0 … 1, solange jemand Y hält
    int wer = -1;            // Truhe: wer öffnet gerade. Platte: wer steht darauf. Haufen: Platz in der Gegnerliste
    int platz = -1, nr = 0;  // Laterne auf einem Kampfplatz: welcher, und die wievielte dort. Baum: Ticks seit dem Wurf
    V2 loch;        // dort klettern Knochlinge aus der Erde, solange die Laterne aus ist. Glocke: Ende des Pendels
    Schar schar{};  // Busch: wer darin lauert. Schläfer: wer dort schläft
    bool pendelt = false;  // Glocke
    bool gefangen = false;  // Bewohner: hängt in einem Arm des Kraken
    int prall = 0;         // Baum: ab diesem Takt kann ein Kreisel wieder dagegenkrachen
    int spannt = 0;        // Katapult: so lange wird schon gezielt
    V2 ziel;               // dorthin fliegt der nächste Stein. Bleibt nach dem Schuss, wie es war
    int hilft = -1, hilfT = 0;  // Katapult: Dieser Freund zieht mit, dann fliegt ein Riesenstein. Seil: wer es zuletzt zog
};
constexpr int WURF_TIPP = 9;       // kürzer gedrückt fliegt es einfach ein Stück nach vorn
constexpr float WURF_KURZ = 3;    // und zwar so weit
struct Last {  // geworfener Krug, Kiste oder Fass
    bool lebt = false;
    int ding = 0, wer = 0, t = 0, dauer = 1;
    V2 von, nach;
    float y0 = 0;  // so hoch stand der Werfer
    bool punkt = false;  // auf einen wunden Punkt, der darf auch neben dem Platz liegen
    bool flach() const { return laenge(nach - von) < 3.4f; }  // weite Würfe gehen im Bogen über die Vorderen hinweg
    float f() const { return float(t) / float(dauer); }
    V2 wo() const { return von + (nach - von) * f(); }
    float hoehe() const { return (1.75f + y0) * (1 - f()) + 4 * (flach() ? .45f : .3f + .22f * laenge(nach - von)) * f() * (1 - f()) + .15f * f(); }
};
constexpr float SPANN_NAH = 2.2f;             // so nah am Katapult selbst kann man nicht zielen
constexpr int SPANN_KURZ = 12;                // wer Y nur antippt, schießt noch nicht
struct Stein {                                // fliegt gerade
    int t = -1, dauer = 1, wer = -1;
    V2 von, nach;
    float r = 0;
    int an = -1;  // Umriss oder Freund, zu dem er fliegt
};
struct Seite {  // Bilderbuch
    std::vector<std::string> text;
    std::array<float, 6> kamera{};  // Standort und Blickpunkt
    float nacht = 0, grau = 0;
    bool staub = false, licht = false;  // licht: alle Laternen brennen
    std::string klang;
    struct Figur {
        std::string wer, tut;
        V2 pos;
        float dreh = 0;
    };
    std::vector<Figur> figuren;
};
struct Nachbar {  // wohnt im Dorf, sobald das Level ab geschafft ist
    std::string wer, ab;
    V2 pos;
    float dreh = 0, r = .6f;  // r: so dick, dass man nicht hindurchläuft
    std::vector<std::string> sagt;
    std::string tipp;  // nur, solange das Kostüm kleid noch fehlt
    int kleid = 0;
};
struct Haus {
    std::string was;
    V2 pos;
    float dreh = 0, groesse = 1;
};
constexpr int PUPPEN = 4;  // Übungspuppen im Dorf
struct LevelPlan {
    std::string nummer, name;
    V2 start, ziel;
    std::vector<Flaeche> boden;
    std::vector<Kampfplatz> kampf;
    std::vector<V2> weg;
    int wegBis(int platz) const;  // Nummer des ersten Wegpunkts auf diesem Platz, alle Plätze davor der Reihe nach durchlaufen
    std::vector<Ding> dinge;
    std::array<std::string, 3> ziele;
    std::vector<Seite> vor, nach;
    float nacht = 0;   // so dunkel ist es, 0 = Tag
    std::string musik;  // Lied aus data/musik.json
    bool uhr = false;  // die Spieluhr steht am Anfang des Weges
    V2 uhrOrt{0, -4.8f};
    float waldAb = 1e9f;      // rechts davon stehen Tannen auf Moos
    float schneeAb = 1e9f;    // rechts davon liegt Schnee
    float burgAb = 1e9f;      // nur Levelkarte: Flächen rechts davon gehören zur Burg
    std::vector<Flaeche> eis;  // hier rutscht alles
    bool strand = false;              // Welt 5: Sand statt Wiese
    float strandAb = 1e9f;            // nur Levelkarte: rechts davon liegen Strand und Meer
    float glutAb = 1e9f;              // nur Levelkarte: hier beginnt der Glutberg
    bool grau = false;                // im Staubschloss: alles grau und still, bis die Klangsteine klingen
    bool glut = false;                // Welt 6: aus Sand wird Fels, aus Wasser Lava
    std::vector<V2> schlote;          // Dampfschlote
    bool wueste = false;              // Welt 7: Dünen statt Meer
    float wuesteAb = 1e9f;            // nur Levelkarte: hier beginnt die Wüste
    std::vector<Treibsand> treibsand;
    std::vector<ZweiPlan> zwei;
    bool moor = false;                 // Welt 8: Moos und Sumpfwasser
    float moorAb = 1e9f;               // nur Levelkarte: hier beginnt das Moor
    float hoehleAb = 1e9f;             // nur Levelkarte: hier beginnt die Funkelhöhle
    float wolkeAb = 1e9f;              // nur Levelkarte: ab hier geht es über den Wolken weiter
    std::vector<Gabel> gabel;          // 8-2: Irrlichter vor drei Gassen
    bool nebel = false;                // Schwaden über dem Boden
    std::vector<GleisPlan> gleis;      // 9-3: hier rollen Loren
    std::vector<HerdePlan> herde;      // 9-4: hier hüpfen Schäfchen durch den Kampf
    bool schafe = false;               // es schwimmen Schäfchen im See
    std::vector<Flaeche> stapf;        // 8-3: hier läuft das Haus über alle hinweg
    bool zuZweit() const { return sturm || !zwei.empty() || !gabel.empty() || !stapf.empty() || !gleis.empty() || hoehle; }  // ab Level 31 ist nie einer allein
    std::vector<Blatt> blatt;
    int ufer = 0;                            // so viele Stücke Land, die nur das Wasser trennt
    std::vector<std::vector<uint8_t>> netz;  // so viele Sprünge von hier nach dort. Erst alle Blätter, dann alle Ufer
    void teichNetz(), brueckenNetz();
    int uferBei(V2 p) const;
    bool hoehle = false;               // Welt 9
    std::vector<Klingkristall> klang;
    std::vector<Lichtsteg> steg9;
    int bruecken = 0;
    bool pilze = false;                // es gibt Leuchtpilze
    bool wolke = false;                // W-1 bis W-6: Himmel statt Wasser, Aufwind, Federn, nur eine Stufe
    struct Boe {
        float a = 0, b = 0, dahin = 1;  // von a bis b weht es nach oben (-1) oder unten (1)
        int alle = 270, lang = 105, ab = 0;
    };
    std::vector<Boe> boe;
    std::vector<Blitzfeld> blitz;
    std::vector<V2> ableiter;
    std::vector<Hagelturm> tuerme;
    std::vector<FlugPlan> flug;
    std::vector<Seilstrecke> seil;
    bool sturm = false;                // 7-3: Rüdiger schnarcht
    std::array<float, STUFEN> haerte{1, 1, 1, 1};  // je Level und Stufe: Schaden mal so viel, dazu ein paar Gegner mehr
    std::vector<Flaeche> meer, watt, steg;  // Wasser fürs Bild, nasser Sand mit Flutwelle, Holz über dem Sand
    int soll = 0;             // so viele Gegner gehören in die Schneehaufen
    int mindestens = 0;       // so viele Bewohner müssen am Ziel dabei sein
    bool karren = false;      // Omas Karren rollt den Weg entlang, das dritte Ziel sind ihre Kuchen
    DA sammeln = DA::Haufen;  // was für das dritte Ziel zählt
    bool arena = false;       // die Wellen zählen durch, jeder fünfte Kampf ist ein Boss
    std::vector<V2> portale;  // Arena: hinter jeder Karte eines, dahinter geht es auf der nächsten weiter
    bool rund = false;        // die Drehscheibe statt der Wiese
    float tief = 0;           // so weit liegt das Land unter dem Spielplatz, 0: die gewohnte Wiese
    bool ohneWiese() const { return tief > 0; }
    float tischAb = 1e9f, tischBis = 1e9f;  // 4-4: Von hier bis dort sind die Helden winzig und laufen auf der langen Tafel
    bool aufTisch(float x) const { return x >= tischAb && x <= tischBis; }
    bool burg = false;        // drinnen in der Staubburg: Steinboden und Mauern
    bool pyramide = false;    // dazu: heller Sandstein und kühles Licht
    bool gruft = false;       // dazu: tief unten, dunkler und lila
    bool dorf = false;        // hier wird nicht gekämpft
    std::vector<Nachbar> leute;
    std::vector<Haus> haeuser;  // Kulisse
    std::vector<Haus> gedeck;   // riesige Becher und Kerzen auf der Tafel, da geht es nicht durch
    V2 kammer, ball;            // Zelt mit der Rüstkammer, Anstoßpunkt
    std::vector<V2> puppen;     // Übungspuppen davor, höchstens PUPPEN
    V2 laden;                   // hier steht Fips mit den Kraftsteinen, sobald das Sterntor offen ist
    bool ladenDa = false;
    static LevelPlan lade(const std::string& jsonText, const std::string& datei);  // wirft std::runtime_error
    void laenger(int platz, int stufe);  // Minispiel aus dem Menü: Auf den höheren Stufen gibt es mehr davon, siehe wertRegel(). Vor dem Bauen der Bühne aufrufen
};
struct Karte {  // Levelauswahl: ein kleines Stück Land mit einem Weg durch alle Stationen
    struct Station {
        std::string nummer, name;
        V2 ort;
        std::string welt;  // Überschrift, solange die Gruppe hier steht
    };
    std::string name;
    LevelPlan plan;  // nur Boden, Weg und Spieluhr
    std::vector<Station> stationen;
    static Karte lade(const std::string& jsonText, const std::string& datei);  // wirft std::runtime_error
};
constexpr float WEITE_X = 26, WEITE_Z = 15;    // so weit darf sich die Gruppe unterwegs verteilen
constexpr float WEITE_Z_SAND = 21;             // mit Treibsand: einer ist auf der Insel, einer steht noch unten am Weg
constexpr float KARREN_X = 14, KARREN_Z = 11;  // so weit darf man sich von Omas Karren entfernen
constexpr int OEFFNEN = 30, STUECK_WARTET = 300, LATERNEN_MIN = 2;
constexpr float LICHT_WEIT = 4.6f;  // so weit blendet eine Laterne beim Angehen

struct Eingabe {
    V2 weg;
    bool angriff = false, abwehr = false, spezial = false, sprung = false;  // A, B, X, Y
    bool fix = false, naechster = false;                                    // anvisieren, nächstes Ziel
    bool renn = false;  // R: rollt und rennt wie Y am halben Controller, hilft und öffnet aber nicht
    bool hilf = false;  // Y am großen Controller: hilft und öffnet nur, rollt und rennt nie
    bool hoch = false;  // B: springen, in der Luft noch einmal
    V2 ziel;                                                                // rechter Stick: dorthin schauen
    int kreuz = -1;   // Steuerkreuz: 0 oben, 1 rechts, 2 unten, 3 links
    bool ok = false;  // bestätigen bei der Auswahl
    bool taucht = false;  // nur Computerfreunde: will hinein in den Treibsand, weil es drüben weitergeht
    bool eilig = false;   // nur Computerfreunde: weicht aus oder muss zu einer Aufgabe, da hält ihn der Zitterschutz nicht auf
    bool item = false, stick = false;  // ZR: Item benutzen. Halber Controller: Stick kurz eindrücken benutzt, lange wählt
};  // Zustand „gehalten"

enum class SZ : uint8_t { Frei, Angriff, Schild, Spezial, Rolle, Getroffen, Blase, Stoss, Wurf, Kuppel, Setzen, Stampf, Luft, Haufen, Kegeln };  // Haufen und Kegeln: Klapper
// Diamanten und Kraftsteine, steine.cpp
enum class Dia : uint8_t { Blau, Gruen, Rot };
constexpr int DIA_WERT[3] = {1, 10, 20};
struct Diamant {
    bool lebt = false;
    Dia art = Dia::Blau;
    V2 von, nach, pos;
    int t = 0, wer = -1, fliegt = 0;
};
enum class KS : uint8_t { Herz, Kraft, Weit, Funken, Blitz, Feder, Wolken, Wind };
constexpr int KRAFTSTEINE = 8, KS_STUFEN = 3;
extern const char* const KS_NAMEN[KRAFTSTEINE];
extern const float KS_WERT[KRAFTSTEINE][KS_STUFEN + 1];
struct Spieler {
    float y = 0, vy = 0;                // Höhe über dem Boden
    int spuelt = 0, flutNr = 0;                     // so lange trägt ihn die Flutwelle noch
    int hMerken = 0, luft = 0, kante = 0;  // luft: so oft ist er schon abgesprungen. kante: Takte seit dem Boden
    bool schlag = false;                // Sprungschlag: saust herunter
    int regt = 0;                       // Takt der letzten Eingabe
    V2 ruhigWeg, ruhigZiel;             // Computerfreunde im Minispiel: ihr geglätteter Stick
    V2 richtung;                        // Computerfreunde im Kampf: dorthin liefen sie zuletzt
    int gekehrt = 0, willKehren = 0, schritte = 0, gewichen = -99, weicht = 0;  // da sind sie zuletzt umgekehrt, so lange wollen sie es schon wieder, so weit liefen sie seitdem. Zuletzt ausgewichen und wie lange am Stück
    bool puff = false;                  // ein Dampfschlot hat ihn hochgepufft
    int dampf = 0;                      // so lange trägt ihn die Dampfwolke noch oben
    int sinkTief = 0, sinkt = 0, sinkAus = -1, sandRuhe = 0;  // Treibsand: so tief schon, seit wann unterwegs, wo heraus, so lange trägt er ihn danach
    int fixHalten = 0, fixWeg = 0;      // so lange ist L schon gedrückt, so lange ist das Ziel gerade nicht zu treffen
    std::array<int, KRAFTSTEINE> ks{};  // Stufe je Kraftstein, 0: trägt er nicht
    std::array<float, 3> ksUebrig{};    // was beim Runden übrig blieb: A, X, Sterne
    int spurt = 0, spurtZeit = 0, nochSaus = 0;  // Windstein: so oft schon hintereinander, so lange noch, und so oft in der Luft
    int saust = 0;                      // Luftsprint: so viele Takte noch
    bool gesaust = false;               // nur einmal je Sprung
    // Jeder kann in der Luft etwas anderes. sturz: Runas Sturzhieb, von so hoch. hagel: Finns Pfeilregen, Takte noch.
    // huepf: Klappers Hüpfkopf, so oft schon. schwebt: Pimm, Takte schon
    float sturz = 0;
    int hagel = 0, huepf = 0, schwebt = 0;
    int traegt = 0;                     // Wolken: der letzte Aufwind in diesem Sprung, seine Nummer plus eins
    bool gehagelt = false;
    int kraftlauf = 0;                  // Kraft-Sprint: so viele Takte schon, 0: keiner
    int graebt = 0, grabPause = 0;      // Klapper unter der Erde: so viele Takte schon, und so lange geht es danach nicht
    bool taucht = false;                // kopfüber aus der Luft hinein
    bool aktiv = false, computer = false, engel = false;  // engel: halber Schaden, Blasen platzen von selbst
    Held held = Held::Ritter;
    V2 pos, blick{0, 1}, schub;
    V2 gleit;  // so schnell ist er gerade, auf Eis folgt das dem Stick nur langsam
    int leben = 0, maxLeben = 0, t = 0, schutz = 0, kombo = 0, komboZeit = 0, energie = 0;
    float schildWeg = 0;                                  // Runas Schild: so viel hat er schon geschluckt
    int schildRuhe = 0, schildAus = 0;                    // so lange kein Treffer, bis er heilt. Zerplatzt: so lange ist er fort
    bool schildKnallt = false;
    int serie = 0, serieZeit = 0;                         // Finn: Pfeile, die nacheinander trafen
    int ladung = 0, sprungPause = 0, abwehrPause = 0, merken = 0;  // merken: früh gedrückter Folgeschlag
    int xMerken = 0, yMerken = 0, bMerken = 0;  // X, Rolle und Abwehr, die gedrückt wurden, bevor es ging
    int anvisiert = -1;                                            // Gegner, dem Blick und Angriffe folgen
    bool wund = false;                                             // genauer: der wunde Punkt des Bosses dort, wo wundOrt ist. Schließt er sich, bleibt der Boss
    V2 wundOrt;
    bool wunder() const { return wund && anvisiert >= 0; }
    int zielt = 0;                                                 // hält A mit etwas in der Hand: so viele Takte schon. -1: abgebrochen, bis er loslässt
    bool itemZielt = false;                                        // zielt gerade mit der Stinkbombe
    bool eilt = false;  // aus dem Rennen abgesprungen: Das Tempo bleibt in der Luft
    bool voll = false, rennt = false, halten = false;  // voll: aufgeladener Schlag. halten: Blick folgt nicht dem Weg
    V2 ziel;                                           // wohin die Spezialattacke geht
    V2 rolle;                                          // Richtung von Rolle und Ansturm
    int wahl = 0;                                      // Richtung im Baum, gilt erst mit „gelernt"
    bool gelernt = false;
    int mut = 0;             // so lange schlägt er noch stärker zu, geweckt von Tamos Kraft-Totem
    float mutMal = 1;        // und so viel stärker
    int herzVorrat = 0, herzUhr = 0;  // Tamo: so viele halbe Herzen haben seine kleinen Herz-Totems noch, füllt sich langsam auf
    Kr kraft = Kr::Keine;    // Superkraft, noch so lange
    int kraftZeit = 0, kraftVoll = 1;
    std::array<int, ITEMS> tasche{};  // so viele von jedem Item
    std::array<int, 2> mit{-1, -1};   // diese beiden Sorten hat er dabei, -2: der Platz ist noch frei. {-1, -1}: alles, ohne Rüstkammer
    bool traegtItem(int k) const { return (mit[0] == -1 && mit[1] == -1) || mit[0] == k || mit[1] == k; }
    int waffen = 3;           // so viele hängen für ihn in der Rüstkammer
    bool getauscht = false;   // in der Pause ging es in diesem Level schon einmal
    int item = 0, itemPause = 0, stickTakte = 0, trank = 0;  // trank: so lange schützt der Schutztrank noch
    bool geliehen = false;   // Sternenglanz von einem Freund, lässt sich nicht weitergeben
    float gross = 1;         // so groß ist er gerade
    int stampfte = -999;     // Takt des letzten Stampfers
    int hopps = 0;           // ein Riese neben ihm hat gestampft, er fliegt kurz hoch
    int fest = 0;            // Wurzeln halten ihn, eigene Schläge oder ein Freund lösen ihn
    int kegel = 0, umgeworfen = 0, wiederAuf = 0;  // Klapper: so lange rollt der Kopf, so viele fielen um, wo er sich schon selbst geholfen hat
    int wut = 0, licht = 0;  // Wächterin: gehaltene Schläge. Licht: Treffer bis zur Heilung
    uint64_t gestossen = 0;
    float rettung = 0;                        // in der Blase: 0 … 1, bis sie platzt
    int blasen = 0;                           // so oft steckte er in diesem Kampf schon in einer
    int hilfe = 0, retter = -1, rettet = -1;  // hilfe: gerade hält jemand Y. rettet: wen dieser Held befreit
    int oeffnet = -1;                         // Truhe, die dieser Held gerade öffnet
    bool tippt = false;                       // hat Y erst am geladenen Katapult gedrückt, nicht schon beim Laden
    bool stein = false;                       // trägt einen Stein fürs Katapult
    int stemmt = 0;                           // hält gerade einen Griff vom Zweier
    int zieht = -1;                           // am Bandende dieser Mumie
    int hebT = 0;  // so lange gilt ein kurzer Tipp auf Y noch fürs Aufheben
    int last = -1, lastT = 0;                 // Krug, Kiste oder Fass über dem Kopf: Nummer in dinge, Takte seit dem Aufheben
    int schuetze = -1;                        // zielt an diesem Katapult
    int schiebt = 0;                          // Ticks am Rand der Gruppe
    int yFrisch = 0;                          // Y kurz vorher gedrückt: zählt noch, wenn der Schlag gerade ausläuft
    int lernt = 0;                            // so viel aus LERNT kann er schon. In der Arena nichts, da zählen die Wege
    std::array<int, PFADE> pfad{};            // Arena: so weit auf jedem Weg
    int schlagNr = 0, xNr = 0;                // so viele gewöhnliche Schläge und Spezialattacken schon, für jeden dritten und jede zweite
    int echo = 0, wind = 0;                   // Takte, bis die Spezialattacke nachklingt, und so lange läuft er schneller
    V2 echoOrt;
    int echoArt = 0;                          // Tamo: welches Totem da nachklingt
    bool huelle = false, goldWeg = false, funkeWeg = false;  // Seifenhülle ist da. Goldherz in dieser Welle schon verbraucht, Goldfunke in diesem Kampf
    int gold = 0;                             // goldene Rüstung aus den Wolken: je Teil ein Bit, siehe Gold
    int goldHerz = 0;                         // so viel davon steckt schon in maxLeben
    int huelleZeit = 0, freundZeit = 0;
    int zeiger = 0;
    bool gewaehlt = false;
    // Eigene Punkte und wofür es sie gab, nur für Auszeichnungen
    int haute = 0;  // so viel Schaden hat er in diesem Level ausgeteilt
    int koTakt = 0; // letzter einfacher Schlag auf einen liegenden Boss
    int knapp = 0;  // so oft hintereinander schlug er knapp vor einem Gegner ins Leere
    int punkte = 0, besiegt = 0, geblockt = 0, befreit = 0, geheilt = 0, kombis = 0, fallen = 0, verloren = 0, pfahl = 0;
    SZ z = SZ::Frei;
    bool laeuft = false;
    Eingabe vorher;
};
inline bool laesstLos(const Spieler& p) {  // Getragenes fällt: Umgefallen, getroffen, Klapper in Einzelteilen
    return p.z == SZ::Blase || p.z == SZ::Getroffen || p.z == SZ::Kegeln || (p.z == SZ::Haufen && p.voll);
}
inline bool kegelt(const Spieler& p, float l) { return p.z == SZ::Kegeln && l < 1.4f; }  // Klappers Kopf rollt dagegen
enum class GZ : uint8_t { Entsteht, Laeuft, Ansage, Pause, Betaeubt, Schlaeft };
struct Gegner {
    bool lebt = false;
    bool puste = false; // stand eben hinter seinem Schild und ist jetzt außer Atem
    bool matt = false;  // Nachzügler aus einem offenen Loch: gibt keine Punkte
    Art art = Art::Knochling;
    V2 pos, blick{0, 1}, schub;
    int leben = 0, maxLeben = 0, t = 0, blitz = 0, frost = 0, dauer = 1;
    int stinkt = 0;  // steckt in einer Stinkwolke
    int muerbe = 0;  // von Pimm eingefroren: nimmt noch so lange mehr Schaden, von allen
    int brand = 0, eis = 0, kaelte = 0, netz = 0, markiert = 0,
        kombiPause = 0;                             // kaelte: Eistreffer bis zum Einfrieren
    bool glut = false;  // brennt vom Weg des Angriffs in der Arena: Die Kombi daraus gehört den Freunden
    int brandVon = -1, haltVon = -1, markVon = -1;  // haltVon: wer eingefroren oder gefangen hat
    GZ z = GZ::Entsteht;
    float dick = 0;  // Boss: so viel größer als ein gewöhnlicher Körper
    V2 von, nach;    // Sprung eines Schleims
    // dieb: 1 will einen Kuchen oder eine Fahne, 2 trägt sie, 3 will das Tor einschlagen, 4 nimmt Reißaus. frist: dann ist der Kuchen
    // verputzt. Am Tor: Ticks seit dem letzten Schlag, abgelenkt bis zum nächsten Versuch
    int dieb = 0, frist = 0;
    int jagt = -1, quelle = -1, knoten = -1;  // Wurzel: wem sie folgt, aus welchem Ding, an welchem Uhrzeiger
    int munter = 0;                           // so lange treibt ihn noch eine Trommel an
    int zahl = 0;                             // Topfling: so viele Schläge hat der Deckel schon gehalten
    bool bange = false, gekickt = false;      // Trommelmaus ist allein. Pustepilz rollt und schadet nur der Bande
    BS sorte = BS::Gold;                      // Ball
    int donnerRuhe = 0;                       // so lange betäubt ihn kein Donnerpfahl mehr
    int platt = 0;                            // ein Riese ist daraufgetreten
    bool riese = false;                       // der Riesenknochling: nur Stampfer zählen
    bool flach = false;                       // Socke liegt am Boden, bis die andere ihr aufhilft
    int hilfe = 0, paar = -1;                 // so weit ist sie damit, wer die andere ist
    int trefferTakt = -999, hakenRuhe = 0;    // Kobold: letzter Treffer, ab wann er wieder einen Haken schlägt
    int lauert = 0;                           // Zauberer: so lange sucht er schon Deckung
    bool rutscht = false, eigen = false;      // Robbe saust. eigen: ein Held hat sie umgelenkt, jetzt trifft sie die Bande
    int prallte = -99;                        // Takt des letzten Abprallens
    int praller = 0;                          // so oft ist sie schon abgeprallt
    int starr = 0;                            // Guckguck: jemand sieht hin, so lange rührt sie sich noch nicht
    int stapel = 1;                           // Schneewichte: so viele stehen übereinander
    int steckt = 0;                           // kopfüber im Schneehaufen, danach ist er Staub
    float mal = 1;                            // Arena: so viel größer oder kleiner als sonst
    bool gross = false;                       // Arena: ein einzelner Starker
    bool trug = false;                        // Trugbild des großen Magiers, quelle ist der echte. Sonst: Trugbild der Wüste
    int gleich = 0, gleichVon = -1;           // purzelt noch ein Stück und zerfällt dann
    int geschubst = -1;                       // wer ihn zuletzt angestoßen hat
    int spuelt = 0, flutNr = 0;                           // so lange trägt ihn die Flutwelle noch
    int kommt = 0;                            // läuft gerade vom Rand herein, von → nach in dauer Ticks. Solange trifft ihn nichts
    int hops = 0;                             // so lange fliegt er noch, vom Dampfschlot oder vom Hammer hochgeworfen
    int wurfRuhe = 0;                         // so lange wirft ihn keine Druckwelle mehr hoch, sonst käme er nie auf die Beine
    int sand = 0, sandRuhe = 0;               // steckt bis zum Hals im Treibsand, danach hält der ihn eine Weile nicht
    float rad = 0;                            // Mumie: so weit ist sie aufgezogen, 0 bis 1. Rollskorpion: so weit ist er im Bogen, zahl: 1 sticht, 2 Stachel steckt, 3 Rad, 4 auf dem Rücken
    int radTraf = 0;
    int rammt = 0;                            // von dieser Lore wurde er schon überrollt
    int traum = 0;                            // schläft, weil ihn ein Schäfchen angehüpft hat
    bool frosch = false;                      // Schleim, der ein Staubfrosch ist: schwimmt, will zu den Steinträgern
};
constexpr float KAEFER_WELLE = 2.1f, MURMEL_R[4] = {0, .75f, 1.f, 1.35f};
constexpr int KAEFER_KALT = 210, KAEFER_WARNT = 45, KAEFER_HEISS = 230, HOPS_DAUER = 46;
inline bool gluehend(const Gegner& g) { return g.art == Art::Kaefer && g.eis <= 0 && g.zahl >= KAEFER_KALT; }
inline bool stachelSteckt(const Gegner& g) { return g.art == Art::Skorpion && ((g.z == GZ::Pause && g.zahl == 2) || (g.z == GZ::Betaeubt && g.zahl == 4)); }
V2 radOrt(const Gegner& g, float s);  // dort ist das Rad nach s Metern
float radLang(const Gegner& g);
float tpWolke(const TpDing& d, int uhr);  // so hoch schwebt sie gerade
constexpr float LUNTE_R = 2.7f, GOLEM_STAMPF = 2.4f;
constexpr int KIPP_HOPS = 40, KIPP_LUFT = 22;  // ein Hüpfer, davon so lange in der Luft
inline bool kippLiegt(const Gegner& g) { return g.art == Art::Kipp && g.z == GZ::Pause && g.dauer > 60; }
inline bool schnauft(const Gegner& g) { return g.art == Art::Golem && (g.z == GZ::Pause || g.z == GZ::Betaeubt); }
constexpr float TROLL_HAUT = 1.7f, TROLL_RUND = 2.8f, MAGUS_KREIS = 1.35f, STRICH_WEIT = 26, STRICH_BREIT = .5f, HEXE_KLECKS = 1.4f;
constexpr int KESSEL_KOCHT[STUFEN] = {340, 280, 240, 210};
constexpr int STRICH_FEST = 26, SCHATZ_BLEIBT = 1000;
inline bool nascht(const Gegner& g) { return g.art == Art::Troll && g.z == GZ::Pause && g.zahl == 2; }
inline bool trollOffen(const Gegner& g) { return g.art == Art::Troll && !nascht(g) && (g.z == GZ::Pause || g.z == GZ::Betaeubt); }  // die Keule steckt
constexpr int FLUT_WARNT = 100, FLUT_LAEUFT = 96;
constexpr float TROMMEL_WEIT = 7.5f, PUFF = 2.3f;
constexpr int TROMMEL_TAKT = 48, DECKEL_HAELT = 5;
constexpr int SOCKE_HILFT[STUFEN] = {190, 140, 110, 80};  // so lange dauert es, der anderen aufzuhelfen
constexpr float GUCK_WEIT = 11;
inline bool hatDeckel(Art a) { return a == Art::Topfling || a == Art::Guckguck; }  // von vorn prallt alles ab
inline bool ungedeckt(const Gegner& g) {  // Topfling oder Guckguck ohne Deckung: benommen, gefroren, im Netz oder nach seinem Stoß
    return g.z == GZ::Betaeubt || g.eis > 0 || g.netz > 0 || (g.z == GZ::Pause && g.dauer > 30);
}
inline bool fliegt(const Gegner& g) {
    return g.art == Art::Flatterling && g.eis <= 0 && g.netz <= 0 && (g.z == GZ::Laeuft || g.z == GZ::Ansage);
}
inline bool entsteht(const Gegner& g) { return g.z == GZ::Entsteht && !g.kommt; }  // taucht gerade an Ort und Stelle auf
inline bool rennt(const Gegner& g) { return g.z == GZ::Laeuft || g.kommt; }
inline bool loeweSitzt(const Gegner& g) { return g.art == Art::Loewe && g.zahl >= 1 && g.zahl <= 3; }  // im Trichter, gepanzert
V2 dreht(V2 a, float w);
V2 mumieEnde(const Gegner& g);         // hier schleift ihr loses Band
bool mumieZiehbar(const Gegner& g);
float mumieHaelt(const Gegner& g, V2 richtung);
V2 krokoMaul(const Gegner& g);
bool kroeteRund(const Gegner& g);  // hat sich verschluckt, der nächste Schlag kegelt sie davon
V2 kroeteMaul(const Gegner& g);
bool karreVorn(const Gegner& g);  // die Schubkarre ist noch im Weg
bool igelStachlig(const Gegner& g);  // jetzt piekst er nur
inline bool igelNacktIst(const Gegner& g) { return g.art == Art::Igel && g.zahl == 3 && g.z == GZ::Pause; }
inline bool karreHin(const Gegner& g) { return g.art == Art::Maulwurf && g.zahl == 3 && g.z == GZ::Pause; }  // umgekippt, er bleibt sitzen
inline bool wehrlos(const Gegner& g) { return karreHin(g) || igelNacktIst(g); }  // ein Treffer kürzt das nicht ab
bool spinneOben(const Gegner& g);   // zu hoch für einen Schlag vom Boden
float spinneHoch(const Gegner& g);  // so hoch hängt sie gerade
bool schneckeOben(const Gegner& g);  // hängt an der Decke oder ist auf dem Weg
bool krokoFest(const Gegner& g);  // Maul zu: Jetzt kann es einer zuhalten
float krokoHaelt(const Gegner& g);
bool knotenFest(const Gegner& g);
float knotenHaelt(const Gegner& g);
constexpr int PD_ZIELT = 52, PD_SAUST = 26;
constexpr float PD_OBEN = 2.7f;
inline bool drachenHaengt(const Gegner& g) { return g.art == Art::Papierdrache && g.zahl == 3; }
float drachenHoch(const Gegner& g);
inline bool imPanzer(const Gegner& g) { return g.art == Art::Hagelritter && g.hilfe <= 0; }
inline bool nebelFest(const Gegner& g) { return g.zahl >= NEBEL_FEST; }
inline bool nurLuft(const Gegner& g) { return g.lebt && g.trug && g.art != Art::Magus; }                // Trugbild der Wüste
inline bool unten(const Gegner& g) {  // Buddler oder Ameisenlöwe ist unter dem Sand
    if (g.art == Art::Loewe) return (g.zahl == 0 || g.zahl == 5) && g.z == GZ::Laeuft;
    return g.art == Art::Buddler && g.eis <= 0 && g.netz <= 0 && (g.z == GZ::Laeuft || g.z == GZ::Ansage);
}
inline bool dahin(const Gegner& g) { return g.steckt > 0 || g.gleich > 0 || unten(g) || (g.art == Art::Nebelgeist && !nebelFest(g)) || (g.art == Art::Schwarm && g.starr <= 0) || (g.art == Art::Schnecke && g.zahl != 2); }  // den trifft nichts (mehr)
constexpr float ROBBE_TEMPO = 9.5f;
inline float abstand(const Gegner& g, V2 p) { return laenge(g.pos - p) - g.dick; }  // bis zur Haut
enum class GA : uint8_t { Pfeil, Zauber, Feind, Arm };
constexpr int ARME = 2;
constexpr float TOTEM_ROLLT = 10;
struct Geschoss {
    bool lebt = false;
    GA art = GA::Pfeil;
    V2 pos, v;
    int ttl = 0, schaden = 0, besitzer = 0, durch = 0;
    bool magisch = false, voll = false;  // voll: aufgeladen
    float hoch = 0;                      // fürs Bild: Finns Pfeilregen kommt von oben
    bool rollt = false;                  // Tamos rollendes Totem, wirft alle um
    bool klinge = false;                 // Runas Schwertwelle, geht durch alle hindurch
    bool extra = false;  // Klapper: ein geliehener Arm vom dritten Schlag, der eigene bleibt dran
    bool gold = false;                   // dicke Zauberkugel, jeder Schlag schickt sie zurück
    bool korn = false;                   // W-3: Hagelkorn, jeder Schlag dreht es um
    int kornNach = -1;                   // dann fliegt es zu diesem Gegner, ab 100 zu diesem Turm
    El el = El::Kein;
    uint64_t getroffen = 0;
    bool heim = false, greift = false;  // Knochenarm: auf dem Rückweg, holt jemanden heran
};
enum class ZA : uint8_t { Zauberkreis, Pfeilregen, Feuer, Frost, Kuppel, Heilwolke, Nebel, Stink };  // Kuppel wandert mit dem Magier
struct Zone {
    bool lebt = false;
    ZA art = ZA::Zauberkreis;
    V2 pos;
    float r = 0;
    int t = 0, ttl = 0, besitzer = 0, schaden = 0;
    El el = El::Kein;
};
struct Falle {  // liegendes Netz
    bool lebt = false;
    V2 pos;
    int t = 0, besitzer = 0;
};
struct Pfahl {  // Totem von Tamo. ruhe: bis es wieder antwortet. schlag: fürs Bild, gerade getroffen. riese: so lange steht es noch. still: Takte seit der letzten Welle
    bool lebt = false;
    V2 pos;
    int t = 0, besitzer = 0, ruhe = 0, schlag = 0, riese = 0, still = 0, welle = 0;
    int sorte = DONNER;  // bleibt, was es ist, auch wenn Tamo inzwischen ein anderes gewählt hat
};
constexpr int PFAEHLE_JE = 2, MAX_PFAEHLE = (PFAEHLE_JE + 1) * MAX_SPIELER, PFAHL_STEHT = 60 * 40;
struct Wurf {  // fliegende Bombe oder Netz
    bool lebt = false, netz = false, klein = false;
    V2 von, nach;
    int t = 0, dauer = 30, besitzer = 0;
    bool stinkt = false;  // Stinkbombe aus dem Rucksack
};

// Gefahr am Boden: Regel, Bild und Computerspieler benutzen dieselbe Form. Voll gefüllt heißt Treffer.
enum class GF : uint8_t { Kreis, Ring, Bahn, Faecher, Zeiger };
constexpr float LOCH = 1.5f;  // halbe Breite der Lücke im Uhrzeiger
struct Gefahr {
    bool lebt = false;
    GF form = GF::Kreis;
    V2 pos, nach;            // Bahn: Ende. Fächer: Richtung. Zeiger: Winkel am Anfang und am Ende
    float r = 1, breit = 0;  // Bahn: halbe Breite. Fächer: Kosinus des halben Winkels. Ring: Radius zu Beginn
    int t = 0, ansage = 60, dauer = 1, schaden = 1;  // dauer: so lange wirkt sie nach der Ansage
    int von = -1, getroffen = 0;  // Gegner, dem ein guter Block schadet. Wen sie schon traf, als Bits
    bool apfel = false;           // trifft auch Gegner und bleibt manchmal als Imbiss liegen
    bool gold = false;            // dieser Apfel bleibt als Goldapfel liegen
    bool ball = false;            // hier lässt sich ein Apfel zurückschlagen
    bool freund = false;          // trifft nur Gegner: ein weggeschossener Pustepilz
    bool nass = false;            // ein Schleim landet hier
    bool schnee = false;          // ein Schneeball, fliegt von nach hierher
    bool zapfen = false;          // ein Eiszapfen fällt herunter
    bool tinte = false;           // ein Klecks vom Kraken, fliegt von nach hierher
    bool hagel = false;           // W-3: ein Hagelkorn aus der Burg, fliegt von nach hierher und bleibt liegen
    bool blitz = false;           // W-2: Blitzfeld, füllt sich in drei Schlägen
    bool haelt = false;           // Wurzeln: tut nicht weh, hält aber fest
    bool zeigt = false;           // nur die Fläche am Boden, den Schaden macht etwas anderes
    bool hose = false;            // W-5: eine Windhose wirbelt herauf
    bool stern = false;           // Arena: eine Sternschnuppe fällt vom Himmel
    bool hand = false;            // 9-5: Opa Granits flache Hand wischt vorbei, ebenso
    bool sessel = false;          // 8-3: ein Sessel rutscht vorbei, drüberspringen geht
    bool stamm = false;           // 8-5: König Großmaul rollt wie ein Baumstamm, ebenso
    int lore = 0;                 // 9-3: zeigt den Weg der Lore auf diesem Gleis, von 1 an gezählt
    bool stachel = false;         // 9-4: Ring aus Kristallstacheln, trifft auch Gegner
    uint64_t gepiekst = 0;        // jeden nur einmal, als Bits
    bool brocken = false;         // 9-3: ein Brocken fällt von der Decke
    bool hicks = false;           // 8-5: etwas Verschlucktes fliegt aus seinem Maul
    bool strahl = false;          // 8-5: Zeiger, aber aus Wasser
    float lang = 0;               // Bahn mit Läufer: halbe Länge in Laufrichtung, 0 = so lang wie breit
    float luecke = 0;             // Ring: halber Winkel der Lücke, ihre Mitte zeigt nach nach
    float loch = 0;               // Zeiger: so weit außen ist die Lücke
    bool wechselt = false;        // Zeiger: geht zwischendurch ein Stück zurück
    uint32_t nr = 0;
    float winkel(int wann) const;
    bool wirkt() const { return t >= ansage; }
    float ring() const { return breit + (r - breit) * (t < ansage ? 0.f : float(t - ansage) / dauer); }
    bool drin(V2 p, float rand = 0) const;  // liegt der Punkt in der Form? Ring: die ganze überstrichene Fläche
    bool trifft(V2 p) const;                // genau jetzt
};

enum class BZ : uint8_t { Auftritt, Laeuft, Angriff, Luecke, Wanken, Wandel, Zieht, Klau, Befreit, Rappelt };  // Rappelt: steht nach dem K.O. wieder auf
struct Boss {
    BA art = BA::Keiner;
    BZ z = BZ::Auftritt;
    int t = 0, dauer = 0;  // Ticks im Zustand
    int leben = 0, maxLeben = 1, phase = 0;
    int leute = 0;                                         // für so viele weitere Helden ist sein Leben gerechnet
    float wanken = 0;
    int wankRuhe = 0;
    int angriff = -1, zahl = 0, ziel = -1, schritt = 0;    // zahl: Angriffe in dieser Phase
    int ansage = 0;                                        // Länge der laufenden Ansage
    std::vector<int> beutel;                               // daraus zieht er, bis er leer ist
    int zuletzt = -1, folge = -1;                          // voriger Angriff, zweiter Teil einer Kette
    bool doppelt = false;                                  // der vorige kam schon zweimal
    bool kette = false;                                    // danach ist die Lücke länger
    std::array<int, 8> gezeigt{};                          // wie oft jeder Angriff schon kam
    std::array<int, 4> teil{-1, -1, -1, -1};               // Körper in der Gegnerliste. Der letzte: sein Kopf, solange er K.O. am Boden liegt
    Panzer panzer;                                         // nur bei Bossen mit Ziel
    V2 von, nach;                                          // Bewegung im Angriff
    bool luft = false;                                     // gerade nicht zu treffen
    bool schild = false, puste = false;                    // Schild: siehe bossSchild. puste: Danach ist er außer Atem, Treffer tun mehr weh
    int krone = 0;                                         // Schleimkönig: welcher Körper sie trägt
    bool lohn = false;                                     // wankt, weil eine Aufgabe gelang: Treffer tun mehr weh
    int baum = -1;                                         // Schüttelbaum: in diesen Baum kracht er gleich
    bool offen = false, heu = false;                       // Anklopfer: das Tor ist aufgezogen, er war im Heu
    int treffer = 0;                                       // Anklopfer: so oft schon gebremst in diesem Anlauf
    int vorn() const { return std::max(0, teil[krone]); }  // Körper, der gerade handelt
};
// Die Meister der Arena und ihre Waffen
constexpr int BUMERANGS = 2, KL_TORTEN = 3, KL_FLUG = 55;
constexpr float BUMERANG_TEMPO = 8.5f;
struct Meister {
    int waffe = 0;             // welche er in der Hand hat: 0 Kugel an der Kette, 1 Hammer, 2 Bumerang, 3 Schwert
    V2 kugel;                  // Kugel an der Kette
    float hoch = 0;            // so hoch schwebt sie
    bool los = false;          // liegt nicht bei ihm: kreist, fliegt oder steckt fest
    float dreh = 0, weit = 0;  // beim Kreisen
    int getroffen = 0;
    struct Flug {
        bool lebt = false, eigen = false;  // eigen: ein Held hat ihn zurückgeschlagen
        V2 pos, ab, aus, quer;             // Dreieck: ab, dann aus, dann quer, dann heim
        int t = 0, wer = -1;
    } flug[BUMERANGS];
    int fliegen() const { return flug[0].lebt + flug[1].lebt; }
    int uhr = 0;  // Hammerhans: bis das nächste Knallfass kommt
    std::array<int, 2> stein{-1, -1}, herz{};  // Klunkerkönig: die Edelsteine am Mantel und wie viele Schläge sie noch aushalten
    int steine = 0;
    // Der Klunkerkönig: Unter seinem goldenen Glanz tut ihm nichts weh, bis ihn eine Torte trifft
    bool panzer = false;
    int seit = 0, ruhe = 0, stand = 0;  // seit: so lange glänzt er. ruhe: so lange klebt noch Sahne. stand: Hälfte, zu der schon Verstärkung kam
    float sprung = 0;                   // so hoch ist er gerade in der Luft
    struct Torte {
        int z = 0, t = 0, wer = -1, dauer = 55;  // z: 1 kommt vom Publikum geflogen, 2 liegt da, 3 in der Hand, 4 fliegt auf ihn zu
        V2 o, v;
        float h = 0;
    } torte[KL_TORTEN];
};
// Kronenklau beim Schleimkönig: Wo ist die Krone gerade?
enum class KZ : uint8_t { Sitzt, Liegt, Kopf, Fliegt };
constexpr int KRONE_LOS = 4;  // Boss mit Ziel: Als Angriff mit dieser Nummer kullert sie los
struct Krone {
    KZ z = KZ::Sitzt;
    int t = 0, wer = -1, ruhe = 0;  // ruhe: so lange kullert sie nicht noch einmal
    int zeit = 0, satz = 0, bonk = 0;  // Jagd: Rest, Takt im Hüpfer (unter 0: prallt ab), so oft schon geknallt
    V2 ort, von, vor;
};
// Tauziehen mit dem Baumriesen. zug: -1 er gewinnt, 1 die Helden
enum class TZ : uint8_t { Aus, Da, Stemmt, Schnauft };
struct Tau {
    TZ z = TZ::Aus;
    int t = 0, dauer = 0, runde = 0;
    float zug = 0, zeigt = 0;
    bool gemeinsam = false;
    std::array<int, MAX_SPIELER> platz{-1, -1, -1, -1}, rutscht{}, ruck{};  // ruck: Takt im Schnaufen
    std::array<bool, MAX_SPIELER> frueh{}, wieder{};  // zu früh gezogen, und wer nach dem Ausrutschen von selbst wieder anpackt
    std::array<int, MAX_SPIELER> nach{}, zugT{};  // so oft hat er in diesem Schnaufen nachgezogen, zuletzt wann
    std::array<int, MAX_SPIELER> zuletzt{};  // in dieser Runde hatte jemand das Seil zuletzt in der Hand
};
enum class KH : uint8_t { Faehrt, Allein, Staub, Gegner, Kampf, Ziel };  // warum der Karren steht
constexpr int KUCHEN = 5, HUEPFER = 36;                                  // so viele Takte braucht ein Schleim je Hüpfer
struct Karren {  // Oma Hild zieht ihn den Weg entlang, solange Helden dabei sind und nichts im Weg liegt
    bool da = false;
    V2 pos, blick{1, 0};
    float tempo = 0, strecke = 0;
    int rad = 0;  // 1: ein Rad ist ab, 2: Oma hat dafür einen Kuchen angesteckt, der bleibt dran
    int nr = 0, kuchen = KUCHEN, pause = 0;  // nächster Wegpunkt. pause: bis zum nächsten Diebstahl
    KH halt = KH::Allein;
    int allein = 0, vorher = KUCHEN;  // so lange wartet er schon, so viele Kuchen gab es vor dem Kampf
};

enum class FZ : uint8_t { Lager, Held, Liegt, Kobold, Daheim };
struct Fahne {
    FZ z = FZ::Lager;
    int wer = -1, t = 0;  // wer sie trägt
    V2 pos;
    float nah = 1e9f;  // so nah kam der Träger dem Mast schon
    int steht = 0;     // so lange geht es nicht voran. Ab FAHNE_STEHT darf ein Freund sie übernehmen
};
constexpr int FAHNE_STEHT = 300;
constexpr float GLOCKE_R = 1.f, GLOCKE_WEIT = 11;
constexpr int PENDEL = 260;             // Takte für einmal hin und her
V2 glockeOrt(const Ding& d, int takt);  // wo sie gerade hängt

struct Happen {  // liegt am Boden und heilt: Apfel für einen, Herzsaft für alle in der Nähe
    bool lebt = false, saft = false;
    V2 pos;
    int t = 0;
    Fund fund = Fund::Nichts;  // aus einem Krug: Herz, Stern oder Item statt Apfel
    It item = It::Herztrank;
};

struct Stueck {  // springt aus der Truhe, je Held eines in seiner Farbe
    bool lebt = false, herz = false;
    V2 von, nach, pos;
    int t = 0, fuer = 0;
};

// Warum es nicht klappte, die Worte dazu stehen in src/view/antwort.h
enum Wink { WK_LUECKE, WK_FELS, WK_FELSHOCH, WK_BALKEN, WK_SPALTE, WK_LAVA, WK_STEINSCHLAG, WK_ZUSCHAUEN, WK_VERGEBEN, WK_KRUG, WK_LUFT,
            WK_EIMER, WK_TOPF, WK_NICHTS, WK_MAGNICHT, WK_SCHWER, WK_PLATZ, WK_SAND, WK_FEST, WK_ERSTLEEREN,
            WK_LENKEN, WK_KUGEL, WK_SAEULE, WK_WALL, WK_HALTEN,
            WK_FRUEH, WK_SCHWEIF, WK_FUNKEL, WK_YLANG, WK_BACH, WK_STEIN,
            WK_PST, WK_PSTB, WK_DAGEGEN, WK_OBEN, WK_HAENDE, WK_NAEHER, WK_KIND, WK_BROCKEN, WK_NEST, WK_FUELLEN, WK_SATT, WK_MAULZU, WK_LATERNE, WINKE };
enum class EA : uint16_t {
    Treffer,
    Staub,
    Schwung,
    Wirbel,
    Block,
    PerfekterBlock,
    Schmerz,
    Blase,
    Befreit,  // wert = Spieler, nach.x = Retter oder -1
    Heilung,
    Schuss,
    Zauber,
    Entsteht,
    Welle,
    Sieg,
    Neustart,
    Teleport,
    Wucht,      // dritter Schlag des Ritters
    Bereit,     // Spezialattacke aufgeladen, wert = Spieler
    Leer,       // Spezialattacke gedrückt, aber nicht aufgeladen, wert = Spieler
    Wechsel,    // wert = Spieler
    LichtHeil,  // der Lichtstab heilt. wert: wen, nach.x: wer
    Explosion,  // wert = Radius
    Gefroren,
    Splittern,
    Brand,
    Falle,
    Stoss,   // Schildstoß
    Welle2,  // Ring eines aufgeladenen Schlags, wert = Radius
    Rolle,
    Aufstieg,  // wert = neue Teamstufe
    Auswahl,   // Auswahl beginnt
    Gewaehlt,  // wert = Spieler
    Kombi,     // wert = Ko
    Voll,      // Schlag ist aufgeladen, wert = Spieler
    Kuppel,    // wert = Radius
    Netz,
    Anvisiert,
    Haufen,      // Staubhaufen weggefegt
    Sprung,      // wert = Spieler, nach.x = 1: Doppelsprung
    Landet,      // wert = Spieler, nach.x = Tempo
    Sprungschlag,  // Aufprall, wert = Umkreis
    Luftsprint,    // wert = Spieler, nach = Richtung
    Sturzhieb,     // Runa kommt auf. wert = Umkreis, nach.x = Höhe
    Hagel,         // Finn schießt aus der Luft. wert = Spieler, nach.x = wievielter Pfeil
    Huepfkopf,     // Klapper federt ab. wert = Spieler, nach.x = zum wievielten Mal
    Kraftschlag,   // aufgeladener Angriff geht los. wert = Spieler, nach = Blick
    Bruch,       // Krug, Kiste … zerbricht. wert = BR, nach.x = Fund
    Item,        // aus dem Rucksack benutzt. wert = Spieler, nach.x = It
    ItemDa,      // in den Rucksack gelegt, ebenso
    ItemWahl,    // ein anderes ausgesucht, ebenso
    ItemNein,    // geht gerade nicht, wert = Spieler
    Stinkt,      // Stinkbombe geplatzt, wert = Umkreis
    HelferStupst,  // wert = Spieler
    HelferWeg,   // wert = Spieler
    Podest,      // oben angekommen und die Belohnung geholt. wert = Spieler, nach.x = Fund
    Sternchen,   // Stern aus einem Krug aufgehoben, wert = Spieler
    Platz,       // Kampfplatz beginnt, wert = Nummer
    PlatzFrei,   // geschafft, der Staub fliegt davon, wert = Nummer
    Truhe,       // geht auf
    Stueck,      // aufgehoben, wert = Spieler
    Klang,       // Klangkiste geht auf
    Saft,        // wert = Radius
    Platte,      // betreten, wert = Nummer der Platte
    Tor,         // geht auf
    WiederDa,  // aufgetaucht, wert = Held
    Geholt,      // wert = Spieler, nach = Landeplatz
    Laterne,     // angezündet, wert = Umkreis des Lichtblitzes, am Weg 0
    Wind,        // pustet alle Laternen des Platzes aus
    AlleHell,    // die letzte Laterne des Platzes brennt
    Keks,        // wert = Umkreis
    Zusammen,    // jemand will weiter, als die Gruppe reicht
    BossDa,      // Auftritt, wert = BA
    BossAnsage,  // wert = Nummer des Angriffs
    BossWirkt,   // schlägt zu, wert = Umkreis
    BossWankt,
    BossWandel,
    BossFrei,    // der Staub ist weg, wert = BA
    BossPrallt,  // stößt an, wert = Umkreis
    Einschlag,   // Apfel oder Ähnliches landet, wert = Umkreis
    Abprall,     // Treffer ohne Wirkung
    BaumFrei,    // Apfelbaum entstaubt
    Imbiss,      // Apfel gegessen, wert = Spieler
    Platsch,     // Schleim landet, wert = Umkreis
    Busch,       // etwas springt heraus
    Geklaut,     // Kuchen weg, nach = Dieb
    KuchenHeim,  // fliegt zurück, nach = Karren
    KuchenWeg,   // aufgegessen
    Halt,        // der Karren bleibt stehen, wert = KH
    Krone,       // springt von pos nach nach
    Glocke,      // wert = so viele wachen auf
    Wach,        // ein Schläfer schreckt hoch
    Gefunden,    // Blume, Wimpel oder Bewohner, wert = DA
    Fehlt,       // am Ziel, aber es fehlen noch Bewohner, wert = wie viele
    FahneHoch,   // ein Held hat sie
    FahneFaellt,
    FahneRaub,  // ein Kobold hat sie
    FahneWeg,   // wieder im Lager
    FahneHeim,
    TorTreffer,  // wert = Schaden
    TorHeil,     // repariert, wert = um wie viel
    TorBricht,
    WurzelWeg,     // gelöst, wert = 1: Knoten am Uhrzeiger
    WurzelBricht,  // schießt aus der Erde
    Fest,          // wert = Spieler
    Los,           // wieder frei, wert = Spieler, nach.x = Freund oder -1
    Trommel,       // wert = Umkreis
    Kick,          // Pustepilz fliegt los, wert = Spieler
    Puff,          // wert = Umkreis
    SockeFaellt,
    SockeHoch,
    Trommelschlag,  // wert = Umkreis, nach.x = 0 leicht, 1 aufgeladen
    PfahlSteht,     // wert = Spieler
    PfahlWelle,     // wert = Umkreis, nach.x = Richtung des Besitzers oder -1, nach.z = wer es geweckt hat, -1 = von selbst
    Mut,            // wert = Spieler
    BallTritt,      // wert = Spieler, nach.x = Pässe am Stück
    BallTippt,      // springt auf, wert = Wucht
    KugelDa,        // Superkraft erscheint, wert = Kr
    Kraft,          // wert = Spieler, nach.x = Kr, nach.z = 1: geliehen
    KraftBald,      // gleich vorbei, wert = Spieler
    KraftAus,       // wert = Spieler
    Stampf,         // wert = Umkreis
    Erdbeben,       // zwei Riesen stampfen zugleich, wert = Umkreis
    Platt,          // ein Gegner unter dem Fuß
    Fliegt,         // vom Sternenglanz weggeschleudert, nach = Richtung
    BergTreffer,
    BergPlatt,
    RieseDa,        // der Riesenknochling steht auf
    SpielRunde,     // wert = Runde
    BallSchuss,     // wert = Spieler, nach.x = Sorte, nach.z = Schläge am Stück
    BallPrallt,     // an Zaun oder Federpilz, wert = Tempo
    BallKlackt,     // Kugel an Kugel, wert = Tempo
    BallPlatzt,     // der dicke Schleim zerspringt
    Eingelocht,     // wert = Spieler, nach.x = so viele kurz hintereinander
    ApfelWurf,      // wert = 1: Riesenapfel
    BaumTreffer,    // Apfel zurück im Wurfbaum, wert = so viele fehlen noch
    GoldDa,         // ein Goldapfel bleibt liegen
    GoldTrifft,     // wert = Spieler
    BaumKracht,     // der Schüttelbaum ist in einen Baum gekreiselt
    Knoten,         // zwei Wurzeln haben sich verheddert
    SteinDa,        // aufgehoben, wert = Spieler
    SteinLiegt,     // im Katapult, wert = Spieler
    SteinWurf,      // aus der Hand geworfen
    KatapultSpannt, // wert = Spieler
    KatapultSchuss, // wert = Spieler, nach = Ziel
    SteinTrifft,    // wert = so viele getroffen, nach.x = Radius, nach.z = Spieler
    WagenRammt,     // wert = Stockwerke
    WagenBricht,    // wert = Stockwerke, die noch stehen, nach.x = Spieler
    SeilZug,        // das Tor schwingt auf, wert = Spieler
    InsHeu,         // der Anklopfer ist durchs offene Tor gerast
    AusHeu,         // er kommt mit Heu auf dem Kopf zurück
    KarrenHuepft,   // wert = Spieler, -1: der große Sprung. nach.x = 1: Doppelsprung
    KarrenLandet,   // wert = 1: nach dem großen Sprung
    KarrenRumst,    // wert = Kuchen vorher
    KarrenKratzt,
    KarrenKippt,
    KarrenPlatsch,  // Schleim gerammt
    SternDa,        // wert = so viele schon
    KuchenFang,
    GoldKugel,       // ein Zauberer wirft die goldene Kugel
    GoldZurueck,     // zurückgeschlagen. wert = Spieler
    Haken,           // Kobold springt weg
    RittHops,        // wert = Spieler, -1: Kobold, -2: Hauptmann. nach.x > 0: großer Hüpfer
    RittLandet,      // nach.x > 0: großer Hüpfer
    RittFang,        // Kobold erwischt, die Fahne ist da
    RittFeder,       // auf einem Freund gelandet
    RittSchreck,     // Kobold sieht jemanden kommen
    RittMuede,       // außer Puste. wert = 1: der Hauptmann
    RittAnsage,      // hier will der Hauptmann landen
    RittBums,        // und hier ist er gelandet
    RittChef,        // Landung auf ihm. wert = Rest, -1: er federt nur
    RittUmgeworfen,
    RittGeschafft,
    RittAus,         // Zeit um
    KrakeDa,         // taucht auf
    KrakeHolt,       // ein Arm holt aus. wert = 1: er will greifen
    KrakeKlatscht,   // Arm liegt da, nach = Fuß
    KrakeZieht,
    KrakeHaelt,      // wert = Spieler
    KrakeMaul,       // „Aua!" Maul auf
    KrakeSchnapp,    // Maul wieder zu
    KrakeHappen,     // wert = so viele fehlen noch
    KrakeZu,         // Sack an die Backe geworfen
    KrakeKitzel,
    KrakeSpuckt,
    KrakeLuft,       // „Haaa …"
    KrakeNiest,      // „… tschi!" wert = Runde
    KrakeFrei,       // ein Bewohner ist frei
    EuleDreht,       // wert = so viele Takte noch
    EuleFinte,
    EuleSchaut,
    EuleWeg,
    BuschErwischt,   // wert = Blätter übrig, nach = wer es gesehen hat
    BuschNascht,     // wert = Art der Leckerei
    WaechterStutzt,  // seine Torte ist weg
    BuschRuft,       // „Miau!" wert = Held
    EuleGlaubt,      // alle haben gerufen, sie dreht sich lachend weg
    BuschNiest,      // am Ziel fliegt das Laub davon
    BuschFertig,     // wert = so oft erwischt
    BrueckeLiegt,    // wert = so viele fehlen noch, nach = Held und 2 bei breiter Platte
    BrueckeFang,
    BrueckePlatsch,
    BrueckeFertig,   // wert = welcher Bach
    BrueckeRollt,
    BrueckeBald,
    BrueckeFlut,
    FroschDa,
    FroschWeg,
    TauDa,           // der Baumriese wirft das Wurzelseil hin
    TauPackt,        // wert = Spieler
    TauStemmt,       // er zieht, festhalten. wert = Runde
    TauSchnauft,     // jetzt ziehen
    TauRuck,         // wert = Spieler, nach.x = 1: nachgezogen
    TauGemeinsam,    // alle zugleich
    TauRutscht,      // im falschen Moment gezogen
    TauGewonnen,
    TauVerloren,
    KroneKullert,    // fällt dem König vom Kopf
    KroneHat,        // wert = Spieler
    KroneWurf,       // wert = Spieler
    KroneWeg,        // wert = Spieler, er wurde erwischt
    KroneBonk,       // die beiden sind zusammengestoßen. wert = fehlen noch, nach = Spieler oder -1
    RobbeAnsage,     // klatscht mit den Flossen
    RobbeLos,
    RobbePrallt,
    RobbeBumm,       // hat sich den Kopf gestoßen
    WichtPurzelt,    // wert = so viele stehen noch
    WichtHoch,       // klettert auf einen anderen
    Schneeball,      // nach = Ziel
    Plumps,          // Gegner im Schneehaufen. wert = Spieler
    Rempler,         // zwei Gegner stoßen auf dem Eis zusammen
    SbTeilt,         // die Gruppe geht auseinander
    SbWurf,          // wert = wer wirft, nach.x = 1: große Kugel
    SbVoll,          // die Kugel ist groß genug, wert = Spieler
    SbPaff,          // daneben oder an die Burg
    SbWicht,         // Wicht purzelt aus seiner Burg. wert = so viele sind noch darin
    SbScheibe,       // wert = so oft getroffen, nach.x = Seite
    SbLeuchtet,      // letztes Tor: Eine Scheibe leuchtet, die andere fehlt noch
    SbZusammen,      // beide zugleich
    SbTor,           // wert = Seite
    SbSchicht,       // wert = Spieler, nach.x = so viel Schnee klebt an ihm
    SbMann,          // wert = Spieler, er ist jetzt ein Schneemann
    SbFrei,          // wert = Spieler, nach.x = wer ihm geholfen hat oder -1
    SbAlle,          // alle sind Schneemänner
    SbFlocke,        // wert = wie viele schon
    SbGeschafft,
    GsTakt,          // ein Schlag des Liedes, wert = der wievielte, die ersten vier zählen ein. nach.x = Strophe
    GsTon,           // wert = Platte, nach.x = 1 getroffen, 2 genau, 4 Wichte. nach.z = Kette
    GsKlonk,         // daneben gehauen
    GsVerpasst,      // wert = Platte
    GsSchmilzt,      // Strophe geschafft, wert = Schichten übrig, nach.x = Anteil
    GsNochmal,       // wert = Anteil
    FussAnstoss,     // wert = Tore, nach.x = Gegentore
    FussTritt,       // wert = Held oder 10 + Knochling, nach = Kraft, Feuer
    FussHolt,        // ein Knochling holt aus
    FussPurzelt,     // wert = Knochling
    FussGehalten,    // der Hüter war da
    FussTor,         // wert 1: für uns, nach = Stand
    FussNochmal,     // wert = Versuch
    WuFang,          // wert = Held, nach.x = so lang ist der Schweif
    WuLampe,         // wert = so viele sind drin, nach = so viele braucht sie, Nummer
    WuFalter,        // einer kommt
    WuKlau,          // wert = Held
    WuKlaps,         // Falter getroffen
    WuKnapp,         // noch zehn Sekunden
    WuNochmal,       // wert = Versuch
    WuFertig,
    PfahlRuf,
    Gehoben,     // Krug, Kiste oder Fass. wert = Spieler, nach.x = BR
    Geworfen,
    Abgestellt,
    LastKracht,  // wert = Umkreis, nach.x = BR
    PiekserKlickt, PiekserHoch,
    Gepiekst,  // wert = Held, -1 ein Gegner
    MaulKnurrt, SteinRollt, SteinBricht,
    GuckStarr,  // erwischt: sie tut, als wäre nichts
    GuckLos,
    DsLicht,
    DsTon,
    DsRunde,
    DsWechsel,
    DsFass,
    DsBums,
    DsKrach,
    DsKnapp,
    DsNochmal,
    DsFertig,
    Winzig,        // 4-4: Ein Held betritt die Tafel und schrumpft. wert = Held, nach.x: 1 der Erste
    SuNimmt,       // Suppe kochen. wert = Held, nach.x: Zutat
    SuWirft, SuFaengt, SuLegt,
    SuPlatsch,     // richtig. wert = Held, nach.x: Zutat, nach.z: so viele fehlen noch
    SuFalsch, SuRuehrt, SuUeber, SuMausKommt, SuMausHat, SuMausFort,
    SuGerettet,    // wert = Held
    SuAlles, SuGekocht, SuRegale, SuRunde, SuKnapp, SuNochmal, SuFertig,
    TeWirft,       // Teller fangen. nach.x: Art
    TeFaengt,      // wert = Held, nach.x: Art, nach.z: so viele trägt er
    TeStapelt,     // wert = Held, nach.x: so hoch ist der Stapel
    TeScherben, TeHeiss, TeVoll, TeLacht, TeRunde, TeNochmal, TeTorte, TeFertig,
    PjHuepft, PjLandet,  // Ponyjagd. wert = Held
    PjLos,         // wert = Runde
    PjHieb,        // wert = Held
    PjMoehre,      // wert = Held, nach.x: so nah sind sie, 0 bis 1
    PjDran,        // sie haben ihn eingeholt
    PjZielt, PjWirft,
    PjRumpelt, PjPlumps,
    PjTrifft,      // wert = Held, nach.x: so viele Hiebe fehlen noch
    PjKracht,      // ein Stück Rüstung fliegt weg. wert = Runde
    PjEntwischt, PjVoll, PjDurch, PjSchanze, PjZurueck, PjBumm, PjFertig,
    GwSchuss,      // Staubgeschwader. wert = Held
    GwTrifft,      // wert = Held, nach.x: 0 klein, 1 dick, 2 Anführer
    GwPlatzt,      // ein Dicker zerplatzt, nach.x: 1 zusammen geschafft
    GwWirft, GwHatschi, GwHeu,
    GwDurch,       // sie sind an der Mauer
    GwNah, GwGold, GwGoldKommt, GwRunde, GwFertig,
    LoRaus,        // Kobolde im Loch. wert = Loch, nach.x: Art
    LoTreffer,     // wert = Held, nach.x: Art, nach.z: 1 zusammen
    LoHalb, LoHuhn, LoAetsch, LoRunde, LoKnapp, LoNochmal, LoFertig, LoLeer,
    MbSchlag,      // Mauerball. wert = Held, nach.x: 1 mit A
    MbPrallt, MbStein, MbHart, MbKugelFrei, MbFaellt, MbNeu, MbNochmal, MbRunde, MbFertig,
    GaNote,        // Heckengarten. wert = Held, nach.x: die wievielte, nach.z: so viele fehlen noch
    GaGlocke,      // wert = Held
    GaGlockeNeu, GaMutig, GaKommt,
    GaWirr,        // wert = Held, nach.x: welcher Geist
    GaPuff,
    GaErwischt,    // wert = Held
    GaStrophe, GaGeschafft, GaRunde, GaFertig,
    SkFaellt,      // Steinkugel. wert = Held
    SkZurueck,
    SkAlle,        // zu viele heruntergefallen
    SkBalken,      // gleich kommt eine Reihe, die in der Kugel steckt
    SkBumm,        // über etwas gestolpert, das in der Kugel steckt. wert = Held
    SkWache,       // die Kugel überrollt eine Reihe Wachen. wert = wie viele
    SkAlleDrueber,
    SkRums,        // wert 0: Wand, 1: Säule
    SkPlatt,
    SkNote,        // wert = die wievielte
    SkZiel,
    SkKegel,       // wert = der wievielte, nach = Richtung
    SkPlatzt,
    KrTon,           // Vier Lichter. wert = Kristall, nach.x: 0 vorgespielt, 1 angeschlagen, 2 zum Dank. nach.z = Schritt
    KrKlonk,
    KrFalsch,
    KrRichtig,       // wert = Runde
    KrDran,          // jetzt sind die Helden dran
    KrNochmal,
    OgTritt,         // Riesenorgel: eine Taste geht hinunter. wert = Taste
    OgTakt,          // wert = Schlag, vorher negativ. nach.x = Teil
    OgTon,           // wert = Taste, nach.x: -1 von selbst, 0 getroffen, 1 genau, 2 ein Dicker, 3 am Schluss
    OgKlaut,         // wert = Taste, nach.x = so viele Blätter noch
    OgTeil,          // wert = der wievielte Teil. nach.x: so viel hat geklappt, nach.z: 1 er kommt noch einmal
    OgFinale,
    OgFertig,
    HofKarren,       // neue Kisten. wert = Runde
    HofNimmt,        // wert = Spieler
    HofLegt,
    HofBaut,         // wert = Platz, nach = Art und Stufe
    HofVoll,         // passt hier nicht
    HofGlocke,       // gleich geht es los, wert = 3, 2, 1
    HofLos,
    HofSchuss,       // wert = Platz, nach = Richtung
    HofPlatsch,      // Eis trifft, wert = Umkreis
    HofBumm,         // Mörserkugel knallt, wert = Umkreis
    HofFeuer,        // wert = Platz, nach = Richtung
    HofNoch,         // an der Glocke stehen noch Kisten herum, wert = Spieler
    HofLaeutet,      // jetzt geht es los, wert = Spieler
    HofKlonk,
    HofDicker,
    HofKlaut,        // wert = noch da, nach.x = so viele nimmt er
    HofHeim,         // Stück gerettet, fliegt nach „nach"
    HofFort,         // damit entwischt
    HofLeer,
    HofGeschafft,    // wert = Runde, nach = Stücke und wie viele es sein könnten
    AbSchuss,        // wert = Spieler, nach = Richtung, doppelt so lang bei voller Kraft
    AbVoll,          // fertig gespannt
    AbTrifft,        // wert = Spieler, nach = der wievielte dieses Bolzens, 1: hatte einen Schild
    AbKlonk,         // nach.x = 1: Turm, 2: Schild
    AbFass,
    AbStreich,       // nach.x = so viele auf einmal
    AbStein,         // geklaut, wert = noch da
    AbHeim,          // Stein zurück
    AbFort,
    AbTurm,          // der Rollturm kommt
    AbSchloss,       // wert = welches, nach = so viele sind noch zu, Spieler
    AbZu,            // wieder zugeschnappt
    AbEtage,         // wert = Stockwerke übrig, nach.x = 1: gemeinsam
    AbRammt,
    AbLeer,
    AbTeil,          // wert = Abschnitt, nach = Steine und wie viele es sein könnten
    WuWind,          // die zweite Runde beginnt
    RiHieb,          // Knochenritter. wert = 0 kurz, 1 kurz, 2 lang, nach = Richtung
    RiWache,
    RiKling,         // vorn auf die Rüstung, wert = Held, nach.x: 1 auf den Schild
    RiStoss, RiWirft, RiZurueck, RiFaengt,
    RiKopfAb,
    RiSeil, RiSeilAb,          // Kronleuchter: Seil angeschnitten, durch. wert = Held
    RiLeuchter,                // er kracht herunter. wert = 1: auf den Ritter
    RiPose,
    RiKopf,          // wert = Held
    RiStolpert,      // wert = Held
    RiRuft,          // wert = Spruch 0 bis 3
    RiWirbelt,
    GoZielt, GoSchuss,         // Kanonengolems. wert = welcher, nach = Richtung
    GoBleibt, GoKnall,         // die Kugel liegt und zischt, dann platzt sie
    GoZurueck, GoTrifft,       // wert = Held, nach.x = welcher
    GoFaellt, GoAuf, GoRumst, GoTurm, GoRing, GoKippt, GoWuetend,
    EsTee, EsHolt, EsSchnapp, EsZu, EsRutscht, EsPrallt, EsKlappe, EsSalve, EsKette, EsWirbel,  // Einsiedler. Tee: nach = wohin
    EsArm, EsWurf, EsDach, EsHausWeg, EsHausNeu,  // Wurf, Dach: wert = Held, nach.x = so viele Risse schon
    EsSchloss, EsSchlossAb,                       // Schlag aufs Schloss, es fliegt davon. wert = Held, welches
    EsLos, EsAnker, EsPackt, EsZerrt, EsPlanke,   // der Anker reißt sich los, steckt, wird gepackt, zerrt, reißt eine Planke heraus
    YetiRollt,       // wert = Schnee 0 bis 1
    YetiSchmilzt,    // in ein Feuer gerollt
    YetiFeuer,       // eine Schale brennt wieder
    YetiAus,
    YetiBrummt,      // wert = Reichweite, nach = Richtung
    YetiPatscht,     // wert = 2: mit beiden Händen
    YetiStampft,     // Lawine kündigt sich an, wert = Welle
    YetiLawine,
    YetiZapfen,      // ein großer Zapfen kracht ihm auf den Kopf, wert = wer ihn hergeführt hat
    RollSchiebt,     // rumpelt los
    RollHappen,      // ein Gegner klebt dran. wert = Art
    RollKlein,       // zu klein für die Mauer
    RollBricht,      // Mauer weg, wert = welche
    RollRumst,       // hat ein Stück verloren
    RollHeld,        // wert = Spieler, er steckt darin
    RollRaus,
    RollPasst,       // jetzt ist sie groß genug
    RollSonne,       // gleich schmilzt sie
    RollWeg,         // zerfallen
    RollDanke,       // ein Schneeball ist auf ihr gelandet
    RollNeu,
    RollTurm,        // in den Wichtelturm gerollt, wert = Radius
    TurmKippt,       // liegt da, nach = Ende
    TurmTanz,        // Polonaise geht los
    TurmTeilt,
    SchlTorJa,       // wert = 1: alle zusammen. nach.x = wie viele
    SchlTorNein,
    SchlHuepft,      // wert = Spieler, nach.x = 1: von der Schanze
    SchlLandet,
    SchlRumst,       // wert = Spieler
    SchlRobbe,                 // eine Robbe umgefahren
    SchlRast,                  // hält R und saust los
    SchlKugel,       // wert = Spieler, er klebt in der Schneekugel
    SchlRaus,        // wert = Spieler
    SchlBald,        // die Kugel ist gleich da
    SchlAlle,        // alle stecken darin
    SchlPlatzt,
    LichtHat,        // wert = Spieler, nach.x = 1: gefangen
    LichtWurf,
    LichtFaellt,
    LichtStoss,      // wert = Umkreis
    LichtSchwach,
    LichtAus,        // wert = so viele Funken noch
    SchaleAn,        // wert = 1: große Schale
    WindKommt,       // wert = Ansage, nach = Richtung
    WindWeht,        // wert = Dauer
    WindAus,
    EisWeg,          // die Eiswand ist geschmolzen
    LichtPust,       // wert = Spieler
    LichtFertig,     // wert = so oft ausgegangen
    Gloeckchen,      // aufgetaut, wert = wie viele schon
    KetteSaust,      // wert: Schwung, 2 = fliegt los
    MeisterWaffe,    // der Goldritter wechselt sie, wert = welche
    MeisterStuermt,
    ErdRiss,         // wert = Winkel der ersten Spalte
    BumerangWirft,
    BumerangFang,
    BumerangZurueck, // wert = Spieler
    BumerangBonk,    // trifft Bert selbst, wert = Spieler
    KnWirft, KnWende, KnFaengt, KnHolt,             // Klapper: sein Arm. wert = Held, nach.x: voll
    KnKegelt, KnKegel, KnZusammen,                  // der Kopf rollt los, wirft um (nach.x = wie viele), der Körper kommt nach
    KraftLauf, Pfad, Zahl,  // Kraft-Sprint. wert = Spieler, nach.x: 0 los, 1 Knochen hoch, 2 fertig. nach.z: Dauer oder Umkreis
    KnGraebt,                                      // unter die Erde. wert = Spieler, nach.x: 0 ab, 1 kopfüber los, 2 Druckwelle beim Eintauchen, 3 springt heraus. nach.z = Umkreis
    KnKlappert, KnSpringt, KnFaellt,                // Haufen. nach.x: 0 springt auf, 1 Buh, 2 selbst zusammengesetzt
    RiesePlumpst,  // sitzt auf dem Po, wert = 1: endgültig
    // Muschelbucht
    FlutWarnt,       // das Wasser zieht sich zurück
    FlutKommt,
    FlutTrifft,      // wert = Held oder -1 für einen Gegner
    FlutGehuepft,    // wert = Held
    KrabbeHebt,
    KrabbeSchnappt,  // ins Leere
    KrabbePackt,     // wert = Held
    BuddlerWarnt,
    BuddlerHoch,     // wert = 1, wenn ihn jemand herausgeholt hat
    BuddlerBums,     // Kopf am Holz gestoßen
    PlPlatsch,       // wert = Held. nach.x: 1 die Freunde holen ihn hinüber
               // wert = Held, wieder da
    PlMuschel,       // wert = Held, nach = wie viele von wie vielen
    PlSinkt, PlAuf, PlKnarrt,
    PlRunde, PlKnapp, PlNochmal, PlFertig,
    FlRumst,         // wert = wie oft schon
    FlGlocke,        // wert = wie viele
    FlStrudel,
    FlKrabbe, FlKrabbeWeg,  // wert = Held
    FlKrabbeKlaut,  // wert = 1: sie hat eine erwischt
    FlSinkt, FlNochmal, FlRunde, FlWelle, FlLandet,
    SgNimmt, SgWirft, SgLegt, SgFaengt,    // wert = Held, nach.x = Art
    SgDrin,                                // dazu nach.y = so viele fehlen noch
    SgSpuelt, SgAnspuelt,                  // die Welle holt ein Stück, bringt eines
    SgKrabbe, SgKrabbeHat, SgKrabbeWeg,    // wert = Held
    SgRunde, SgKnapp, SgNochmal, SgFertig,
    TaStoss, TaStupst, TaBlase, TaAtmet, TaGerettet,  // wert = Held, nach.x = Freund oder -1
    TaKnapp, TaSchlapp, TaAuf, TaSchnapp, TaNimmt, TaFaellt, TaKitzelt,
    TaDrin,                                // nach = Art, so viele fehlen noch
    TaRunde, TaEile, TaNochmal, TaGeschafft, TaFertig,
    SpDreht, SpSchiebt, SpPutzt,           // wert = Held, nach.x = Spiegel
    SpMotte, SpSetzt, SpMotteWeg,          // Weg: wert = Held oder -1: der Strahl hat sie erwischt
    SpGlas, SpRunde, SpGeschafft, SpFertig,
    LfSchiff, LfBoot, LfTrifft, LfDaheim,  // Daheim: wert = so viele fehlen noch
    LfPustet, LfWischt, LfBlank, LfMuschelDa, LfNimmt, LfFutter, LfDunkel, LfPosten,
    LfRunde, LfGeschafft, LfNochmal, LfFertig,
    WlKommt, WlSchaufelt, WlVoll, WlBaut, WlReicht, WlKlopft, WlFest,  // Sandburg. wert = Held, nach.x = wie hoch oder wie oft, nach.z = Stück
    WlGleich, WlRollt, WlHaelt, WlBricht, WlPurzelt, WlSpuelt, WlDa, WlNimmt, WlDaheim, WlNochmal, WlGeschafft, WlFertig,
    SfNimmt, SfLaedt, SfLeer, SfSchuss,    // wert = Held, nach.x = Kanone
    SfTrifft, SfTurmWeg, SfFestungWeg,     // Trifft: nach = Art, so viel hält es noch aus
    SfZielt, SfEinschlag, SfPurzelt, SfLeck, SfFlickt, SfDicht,
    SfRumst, SfSchatz, SfFestung, SfKnapp, SfVoll, SfNochmal, SfRunde, SfGeschafft, SfFertig,
    SandZieht, SandSinkt, SandRaus, SandSteckt,  // wert = Held, Steckt: Gegner
    HuDeckel, HuTausch, HuWahl, HuWaehlt, HuHoch, HuRichtig, HuFalsch, HuVoll, HuNochmal, HuRunde, HuFertig, DiaDa, DiaGeholt,  // Hütchenspiel, wert = Held oder Zahl
    ZweiFasst, ZweiWurm, ZweiOffen,              // wert = welcher, nach.x = so viele oder die Art
    SturmZieht, SturmPustet, SturmAus, SturmHaelt, SturmWeg, SturmBumm, LaeuferLos, LaeuferWeg,  // wert = Held, Bumm: Gegner
    RuTapp, RuGraebt, RuSpringt, RuWelle, RuKern, RuSaugt, RuPfui, RuPustet, RuSchwanz, RuPatsch, RuSchaut, RuGelangweilt, RuHapps, RuBaeh, RuSatt, RuMelone, RuTrudi,  // wert = Held, Graebt und Kern: nach = wohin
    KorbFloete, KorbBoing, KorbVorbei,           // wert = Held, Boing: nach.x = wie oft schon
    RkSticht, RkSteckt, RkLos, RkPackt, RkMerkt, RkRuettelt, RkStaub, RkHilft, RkRollt, RkPrallt, RkSchere, RkTakt, RkKind, RkKindAutsch, RkKichert,  // wert = Held, Sticht: der wievielte
    LuftWeg, OaseLuft, OaseEcht,                 // wert = Sorte des Trugbilds, -1 ein Gegner, 9 eine Oase
    LoeweGraebt, SogAnsage, SogZieht, Schnapp, KlumpenWurf, KlumpenDa, LoeweKlonk, LoeweRaus,  // wert = Gegner, Klonk und Schnapp: Held
    MumieHolt, MumieBand, MumieArme, MumieRennt, MumieStolpert, MumieZieht, MumieDreht, MumieFrei, MumieWickelt, WurfHebt, WurfFliegt, WurfAb, KurbelDreht, KeRollt, KeTrifft, KeWackelt, KeAlle, KeWelle, KeDrueckt, KeRunde, KeFertig, SxTafel, SxZu, SxDreht, SxFast, SxRichtig, SxDieb, SxVerdreht, SxDiebWeg, SxFertig,  // wert = Gegner, Zieht: Held
    TeichPlumps, BlattWackelt, BlattTaucht, BlattHoch, WippeFliegt, WippeLeer,  // wert = Held oder Blatt
    KrokoStamm, KrokoRollt, KrokoSteht, KrokoAuf, KrokoSchnapp, KrokoZu, KrokoHaelt, KrokoLos, KrokoFrueh,  // wert = Gegner, Hält, Los und Früh: Held
    FmRunde, FmSchnappt, FmHapps, FmDaneben, FmKlebt, FmPlumps, FmRutscht, FmSatt, FmFertig,  // wert = Held, Happs: nach.x = Art
    IrrNah, IrrFalsch, IrrRichtig,  // wert = Gabelung, sonst Gasse, nach.x = Held. Richtig: nach.y = so oft falsch
    KnJagt, KnZischt, KnBeisst, KnKnoten, KnLos,  // wert = Gegner, Jagt und Knoten: Held, nach.x = Gegner
    NbRunde, NbKommt, NbDa, NbHat, NbAb, NbBlitz, NbLeer, NbHolt, NbBuh, NbHusch, NbFertig,  // wert = Held oder Geist, Blitz: nach.x = so viele, Husch: nach = wohin
    StapfKommt, StapfTritt, StapfPlatt, StapfGaehnt,  // wert: Tritt 0 links 1 rechts, Platt: -1 ein Gegner, sonst Held
    KzHebt, KzStampft, KzSteckt, KzMuede, KzSchlaeft, KzLos, KzWackelt, KzFasst, KzBeide, KzZieht, KzHilft, KzWach, KzSitzt, KzWecker, KzSchuettelt, KzGeht, KzTapp,  // wert = Fuß, Fasst: Held, Schläft: nach = so viele von wie vielen
    KzHinein, KzHuepft, KzPlumps, KzRuecken, KzHoch, KzZeiger, KzTick, KzKippt, KzSessel, KzRuht,  // wert = der wievielte, Kippt: Richtung
    GmBlubbert, GmTaucht, GmNimmt, GmLegt, GmBalkenDa, GmAuf, GmFrueh, GmKlemmt, GmKnackt, GmSchnapp, GmHilft, GmHaps, GmKaut, GmRollt, GmRumpelt, GmHebt, GmFegt, GmHicks, GmGurgelt, GmSpritzt,  // wert = Held. Schnapp: 1 = der Balken ist durch
    ZpRunde, ZpPutzt, ZpBlank, ZpKlebt, ZpSpuelt, ZpNass, ZpAaa, ZpMmm, ZpZieht, ZpKneift, ZpPlopp,  // Zähneputzen. wert = Held, Blank: nach.x = Zahn, Klebt: wert = Zahn
    EchoBeginnt, EchoVor, EchoIhr, EchoJa, EchoNein, EchoHoer, EchoRunde, EchoHilft,  // Ort = Stein. Vor: wert = Stein, nach = der wievielte von wie vielen. Ja und Nein: wert = Held oder -1, nach = Stein, der wievielte
    KroeteBlaeht, KroeteZunge, KroeteSchluckt, KroeteZieht, KroeteKegelt, KroeteRuelpst,  // wert = Kröte, Zunge: nach = Spitze. Zieht und Kegelt: wert = Held, nach.x = Kröte
    Klingt, KlangFlackert, KlangAus,  // Ort = Kristall oder Brückenkopf, wert = der wievielte. Klingt: nach = Held oder -1, so viele Schwärme fielen
    SchwarmPackt, SchwarmZaust, SchwarmLos, SchwarmFaellt, SchwarmHoch,  // wert = Gegner. Packt und Zaust: wert = Held
    BuRunde, BuGraebt, BuWeg, BuFund, BuKlonk, BuWackelt, BuRums, BuPlatt, BuStampft, BuBricht, BuHopp, BuLandet, BuHolt, BuFertig,  // Buddelschacht. nach.x = Höhe. Weg: wert = Farbe, nach.z = wie viele. Stampft: nach.z = wie viele zugleich, 0 = noch zu wenige Edelsteine
    PilzHuepf,  // wert = Held, nach = {1 mit B, welcher Pilz}
    WaageLos, WaageHopp, WaageFalsch, WaageSchwung, WaageKippt,  // Los: wert = Seite, sonst Held. Schwung: nach.x = der wievielte
    DonnerTick, BlitzSchlag,  // Tick: wert = der wievielte Schlag, 1 bis 4. Schlag: wert = Radius
    KbKnistert, KbFliegt, KbEntlaedt, KbLaedt,  // wert = Gegner. Knistert: nach = Ansage, der wievielte Sprung. Entlaedt: pos = Ableiter
    HagelSagt, HagelWirft, HagelZurueck, HagelPlatzt, TurmRiss, TurmFaellt,  // Sagt: wert = Turm, nach.x = wen. Wirft: wert = Turm, -1 ein Ritter. Zurueck, Riss, Faellt: wert = Held
    RitterHebt, RitterKlonk, RitterKnackt, RitterZu,  // wert = Gegner, bei Klonk der Held. Knackt: nach.x = Held
    KornLiegt, KornNimmt, KornLaedt, KanoneKlack, KanoneBumm, KanoneTrifft, KanoneDaneben, LukeAuf, LukeZu,  // wert = Held. Klack: nach.x 1 leer, 2 keiner zielt. Trifft: wert = der wievielte, nach.x = Held. Luke: wert = welche
    VzAlleDa, VzAb, VzDa, VzVorn, VzMatt, VzRolle, VzNein, VzBums, VzSchuss, VzTrifft, VzStern,  // Vogelzug. wert = Held. Vorn: nach.x 1 gut abgelöst, nach.z wen. Nein: nach.x 1 keine Puste, 2 zu weit weg. Trifft: nach.x 1 Papierflieger
    VzBoeSagt, VzBoe, VzNah, VzBlitz, VzBefreit, VzDraKommt, VzDraFasst, VzDraLos, VzDraTrifft, VzSchleife, VzDraZielt, VzDraFegt, VzDraWirft, VzDraMeint, VzDraWeg,  // Fasst: nach.x 1 abgelöst. Schleife: wert = so viele noch, nach.x = Held
    WiMuede, WiWach, WiGleich, WiKnufft, WiSack, WiAnlauf, WiSaust, WiFaengt, WiSaugt, WiPustet, WiKissen, WiNimmt, WiWirft, WiPuff, WiHatschi, WiDreht, WiPrallt, WiBand, WiRutscht, WiAuf, WiHose,  // Die drei Winde. Muede, Wach, Gleich: wert = welcher. Sonst wert = Held
    NiHolt, NiFest, NiHicks, NiSteckt, NiFliegt, NiKlein, NiRegen, NiReihen, NiSaugt, NiPrustet, NiSchluck, NiSchatten, NiHoltAus, NiTrifft, NiZerplatzt, NiFlackert, NiTausch,  // Nimbus. Fest, Fliegt, Schluck: wert = Held. Schatten: wert = wen er nachmacht
    ChTakt, ChTon, ChKlonk, ChStill, ChTeil, ChFertig,  // Zugabe. Takt: wert = Schlag, nach.x = Teil. Ton: wert = Halbton, nach.x = Platz, nach.z = genau. Klonk: wert = Held, nach.x = 1 zu früh, 2 zu spät
    WalKommt, WalWirkt,  // Walpfeife. Kommt: wert = Held
    KarrenKuchenrad,  // Oma steckt einen Kuchen statt des Rades an
    KarrenJubelt,  // B beim großen Sprung am Ende. wert = Held
    GoldPrallt, GoldFunke,  // die erwachte Rüstung: Ein Treffer prallt ab. Statt in der Blase steht er gleich wieder. wert = Held
    PdZielt, PdSaust, PdZuHoch, PdFasst, PdLos, PdTraf,  // Papierdrache. wert = Held, bei Zielt und Saust der Gegner. Fasst: nach.x 1 abgelöst. Los: nach.x 1 abgerutscht
    KetteGut, KetteReisst,  // Gut: wert = Lampen, nach = Wolke. Reisst: wert 1 = es hat jemanden erwischt
    SpinneSinkt, SpinnePlumpst, SpinneSteigt, SpinneZuHoch,  // wert = Gegner, SpinneZuHoch: Held
    WindTraegt, FederWeg, FederDa,  // Wolken. wert = Held, nach.x = welcher Aufwind. FederWeg: nach.x = so viele noch, FederDa: wert = so viele
    RiesenDruck, RiesenLandet, RiesenAllein, RiesenFliegt,  // Druck: wert = Held, nach.x 1 zur rechten Zeit. Landet: wert = wie viele. Allein: wert = wer. Fliegt: nach = wohin
    SchneckeLos, SchneckeFaellt, SchneckePlatt, SchneckeHoch,  // wert = Gegner
    LoreKlingelt, LoreRollt, LoreWeg, LorePlatt, WeicheKlackt,  // wert = Gleis. Platt: wert = Held oder -1. Klackt: wert = Held, nach = {umgelegt, Gleis}
    FrachtRein, FrachtRaus, FrachtFasst, FrachtLos, FrachtRichtig, FrachtFalsch, FrachtHeu, FrachtRums, FrachtSteht,  // wert = Held, nach.x = Weiche
    KarreScharrt, KarreLos, KarreKippt, KarreHoch, KarreKlonk,  // wert = Gegner, Klonk: Held
    BtKlingt, BtDumpf, BtGanz, BtRuckelt, BtFrei, BtHilft, BtSteckt, BtRums, BtTrifft, BtHorcht, BtHoert, BtZielt, BtLos, BtRattert, BtDreht, BtSchicht, BtTaucht, BtBebt, BtHoch,  // Klingt: wert = Held, nach = {Glocke, 1 sie hört es}
    SchafLos, HerdeKlingelt, HerdeLos, TraumSchlaeft, TraumWach,  // wert = Schäfchen, Herde oder Gegner
    IgelRollt, IgelSchiesst, IgelKahl, IgelPieks, IgelWieder,     // wert = Gegner, Pieks: Held
    DeckeFasst, DeckeLos, DeckeSpannt,                            // wert = Held, nach.x = Zipfel
    GrDroht, GrSperrt, GrSaust, GrDaneben, GrSteckt, GrKichert, GrHoch, GrOben, GrHaut, GrKiesel, GrDrueber, GrStolpert, GrLocker, GrHebt, GrRutscht, GrMoos, GrHilft,  // 9-5, granit.cpp. Sperrt, Saust: wert = Moos oder -1. Steckt: wert = wer ihn gelockt hat
    DnRunde, DnSagt, DnKippt, DnHaelt, DnWeiter, DnFaellt, DnStellt, DnSchiebt, DnFertig,  // Dorf in Not. Sagt, Kippt: nach = dort geht es hinunter, wert = er niest
    GrWischt, GrWischtLos, GrHolt, GrKlatscht, GrHaa, GrTschi,
    PsRunde, PsGleich, PsStill, PsSchnarcht, PsErwischt, PsBringt, PsTeddy, PsFertig,  // Erwischt: wert = Held oder -1, nach.x = Kissen. Bringt: nach = {wie viele, welche}
    GkRunde, GkRaus, GkHops, GkMoos, GkBett, GkZuDick, GkHilft, GkFertig,  // Glühkinder. wert = Held oder Kind, nach = {Höhe, Kind}
    BsRunde, BsKommt, BsSchubst, BsDuckt, BsHuepft, BsLandet, BsRums, BsKippt, BsRutscht, BsPlatsch, BsFertig,  // Blattsumo. Schubst und Platsch: wert = Held, Rums: nach.x = am Schild
    StichAnsage, StichSitzt, StichSteckt, RadAnsage, RadRollt, RadKippt, RadSteht, RadKlonk,  // wert = Gegner, Klonk: Held
    TpLos, TpSchwung, TpSchlag, TpKristall, TpRing, TpRumst, TpHaengt, TpHoch, TpStreift, TpGeier, TpGeierWeg, TpKlaut,  // wert = Held oder Zahl, Rumst: nach.x = Fäden
    TpRunde, TpNochmal, TpSprung, TpFertig,
    SchlotBlubbert, SchlotPufft, SchlotHebt, SchlotOben, SfPosten,  // Hebt: wert = Held oder -1 für einen Gegner
    MurmelTeilt, MurmelKlebt,              // wert = neue Größe
    KaeferGlueht, KaeferKalt, KaeferHeiss, // Heiss: wert = Held, der sich die Finger verbrannt hat
    KaeferWelle,
    FuLos, FuHaut, FuBricht, FuMaus, FuFaellt, FuHeiss, FuStein, FuTrifft,  // wert = Held, Maus: nach.x = so viele
    FuKnapp, FuRunde, FuNochmal, FuFertig,
    LrWechselt, LrHuepft, LrLandet, LrSchlag, LrBricht, LrStein, LrRumst,  // wert = Held, Stein: nach = wie viele von wie vielen
    LrZerfaellt, LrNeu, LrFledermaus, LrKlaut, LrMausWeg, LrSchleife, LrRunde, LrNochmal, LrSprung, LrFertig,
    KrHeiss, KrLandet,                     // wert = Held
    EiLos, EiNimmt, EiSteht, EiVoll, EiWirft, EiFaengt, EiLandet, EiPlatsch, EiWeg, EiGiesst, EiSchwer,  // wert = Held, Wirft: nach = Ziel, Fängt: nach = voll, von wem
    EiBlase, EiBlasePlatzt, EiBlaseFest, EiBruecke, EiRunde, EiFertig,
    FrLos, FrKuehlt, FrFang, FrSchmilzt, FrWarm, FrPustet, FrStarr, FrKnabbert, FrKalt, FrRunde, FrFertig,
    FwLos, FwNiest, FwRiese, FwSchuss, FwLeer, FwKnall, FwGoldLos, FwGold, FwTeilt, FwTrifft, FwFaengt, FwHaus, FwDaneben, FwLicht, FwTopf, FwDunkel, FwNochmal, FwRunde, FwFreund, FwFertig,  // Knall und Fängt: nach.z = Kette
    ZgLos, ZgNimmt, ZgLegt, ZgWirft, ZgFaengt, ZgLandet, ZgSpuckt, ZgSchmilzt, ZgAutsch, ZgAuf, ZgHuepft, ZgGibt, ZgBereit, ZgMuede, ZgKopfAb, ZgHa, ZgHatschi, ZgPurzelt, ZgTat, ZgKnall, ZgRunde, ZgFertig,
    DrFelsFaellt, DrFelsLiegt, DrFelsKnackt, DrFelsWeg, DrHa, DrHatschi, DrPlumps, DrRichtet, DrWind, DrKlopft, DrFegt, DrHebt, DrFliegt, DrLandet, DrHicks, DrTuch, DrPackt, DrZieht, DrTroet,
    DfLos, DfAnsage, DfHicks, DfDrueber, DfKurve, DfSturz, DfPackt, DfSetzt, DfKlopft, DfFluse, DfWirbelt, DfFaellt, DfZurueck, DfHa, DfHatschi, DfWand, DfKitzelt, DfRunde, DfFertig,
    WertLos, WertPunkt, WertFehler, WertKnapp, WertEnde,  // wert: so viele Punkte, nach.x: ein Staubkristall, nach.z: wer
    StkWaechst, StkSog, StkHustet, StkHaende, StkKlatscht, StkSinkt, StkTaucht, StkZielt, StkPatscht, StkErinnert, StkPlumpst, StkHieb, StkSplittert, StkFaust, StkLaedt, StkSchuss, StkLuft, StkDecke, StkSturm, StkSpielt, StkKlingt, StkStille, StkRing, StkUmarmt, StkGeschafft, Starker, Portal, LunteZischt, KippHopst, KippFaellt, KippTritt, KippBricht, KippKlonk, KippHoch, GolemTritt, GolemHebt, GolemFels, GolemStampft, TrollHaut, TrollNascht, TrollSatt, TrollKeks, MagusWeg, MagusDa, MagusZaubert, MagusWirkt, MagusKonfetti, TrugPlatzt, SchuetzSpannt, SchuetzSchuss, SchuetzOha, SchuetzRegen, HexeStellt, HexeWirft, KesselDa, KesselBrodelt, KesselSpuckt, KesselUm, SchatzGraebt, SchatzPuste, SchatzVerliert, SchatzWeg, SchatzGefangen,  // Starker: ein großer Gegner stapft herein. Portal: nach = dort kommen alle an. Gibt: nach = Freund, wie viel er hat. Kühlt oben: Kühlt: nach = Zellen, wie viele Spuren
    JuPunkt, JuStern, JuLos, JuRiese, JuPlumps, JuRieseTreffer, JuFertig, JuMuster, JuBricht, JuLandet, JuWirft, JuSahne, JuHeldSahne, JuMampf, JuBauch, JuPling, JuPlatsch, JuBums, JuTritt, JuHopst, JuFedert, JuPeng, JuVersuch, KlGlanz, KlMatt, KlTorte, KlLiegt, KlNimmt, KlWirft, KlPlatsch, KlSprung, KlLandet, KlRegen, KlHieb, KlSplittert,  // Punkt: wert = Held, nach = Punkte, Höhe,
    KeAuf,     // Kegeln: Nach der Umarmung steht eine gefallene Mumie wieder auf
    BuLuft,    // Buddeln: Schlag ins Leere. nach.x: Höhe, nach.z: Richtung
    ZgDruckt,  // Alle zugleich, auf dem Schleimkönig: A oder B gedrückt, er holt Schwung. nach.x: 1 im Takt
    WinkNein,  // Minispiel: Diese Taste ging hier nicht oder etwas ging schief. wert: Held, nach.x: Wink, warum
    SchubWarnt,  // Ansturm: Staub am Rand. wert: 1 der letzte, nach.x: Seite, nach.z: 1 zweite Stelle
    NeuDa, Drin, Countdown, SperreZu, SperreAuf,  // Countdown: wert 5 bis 1, 0 los
    SchildAuf, SchildKling, SchildWeg, BossPuste, Eile,  // Eile: hält R und treibt an, wert = Held.
    // Schild vor der großen Attacke. Auf und Weg: wert = Größe, Kling: nach = von dort kam der Schlag, wert = Held
    // Boss mit Ziel. PanzerAb: ein Stück ist erledigt, wert = Held oder -1, nach.x = Aufgabe mal 10 + erledigte Stücke, nach.z = alle Stücke. PanzerKling: nach = von dort kam der Schlag
    PanzerAb, PanzerKling, ZielNein, ZielHilfe, BossKo, BossRappelt, AstHieb, AstAb, FassRollt, FassDa, FassZuendet, FassTickt, FassKnall, FassFort, FassTrifft, DrSchwebt, SchildPlatzt, SchildHeil, SerieVoll,  // ZielNein: wert = Held, nach.x = Aufgabe. Ast: wert = links 0, rechts 1
};
// Zeitpunkte in Ticks, gemeinsam für Regeln und Darstellung
constexpr int WIRK_FERN = 6, WIRK_KRAFT = 9, STOSS_ENDE = 13, WURF_ENDE = 16, KUPPEL_ENDE = 16, NETZE_JE = 3,
              ANSTURM = 13, SETZ_WIRK = 8, SETZ_ENDE = 18, TOTEM_WIRK = 12, TOTEM_ENDE = 30;
constexpr int PORTAL_WARTET = 480;  // danach kommen die anderen nach
constexpr int ENGEL_WARTEN =
    900;                    // so lange darf ein Held mit Schutzengel die anderen befreien, dann beginnt der Platz neu
constexpr int ENGEL = 300;  // nach fünf Sekunden platzt die Blase eines Helden mit Schutzengel
constexpr int ZIEL_WARTET = 480;  // so lange wartet das Ziel auf Nachzügler
constexpr int FIX_HALTEN = 14;             // ab so vielen Takten gilt L als gehalten statt getippt
constexpr float ZAUBER_TEMPO = 12.5f;       // Zauberkugeln fliegen geradeaus, dafür etwas schneller
constexpr int LUFT_SAUST = 11;             // Takte
constexpr float LUFT_TEMPO = 17;
constexpr int STURZ_HAELT = 6;             // so lange steht Runa in der Luft, bevor sie stürzt
constexpr float STURZ_VOR = 14, STURZ_TIEF = 21;
constexpr int HAGEL = 20;                  // Takte in der Luft, drei Pfeile
constexpr int SCHWEBEN = 45;
constexpr float SCHWEB_SINKT = 1.5f;
constexpr int HUEPF_MAX = 6;
constexpr int MERKT = 24;  // so lange gilt ein Tastendruck, der gerade nicht geht
constexpr int WIRBEL_AB = 6, WIRBEL_BIS = 42, WIRBEL_ENDE = 47, SPEZIAL_WIRK = 11;
inline float koerper(const Gegner& g) {  // so nah kommt ein Held heran
    return (g.art == Art::Golem ? 1.45f : g.art == Art::Troll ? 1.35f : g.art == Art::Kessel ? 1.1f : g.art == Art::Kipp ? (g.z == GZ::Pause && g.dauer > 60 ? 1.35f : .95f) : g.art == Art::Murmel ? .5f + .2f * float(g.stapel) : g.art == Art::Wagen ? 1.55f : g.art == Art::Ball ? BALL_R[int(g.sorte)] + .42f : g.art == Art::Berg ? 1.5f : g.art == Art::Krieger ? 1.15f : g.art == Art::Haufen ? 1.05f : g.art == Art::Baum ? 1.f : .9f) + g.dick;
}
struct Ereignis {
    EA art;
    V2 pos;
    float wert = 0;
    El el = El::Kein;
    V2 nach;
};

// Was bei einem Minispiel aus dem Menü zählt
enum class WA : uint8_t { Zeit, Frist, Strecke };   // die schnellste Zeit, eine feste Zeit, alles auf dem Weg
enum class WK : uint8_t { Keine, Feld, Weg };       // Staubkristalle tauchen irgendwo auf oder liegen an der Strecke
struct WertRegel {
    WA art = WA::Zeit;
    std::array<int, 4> dauer{};  // Sekunden je Stufe. Ab Mittel je weiterem Helden 15 % mehr
    WK kristall = WK::Keine;
    std::array<int, 4> mehr{};   // so viele Abschnitte oder Runden kommen je Stufe dazu
};
struct Staubkristall {
    V2 pos;
    bool gross = false, weg = false;  // gross: golden, zählt fünf
    int t = 0, lebt = 0;              // lebt: so lange liegt er da, 0 immer
};
struct Wertung {
    bool an = false, aus = false, gelegt = false, los = false;
    SA art = SA::Keins;
    WertRegel regel;
    int punkte = 0, sicher = 0, runde = 0, rest = 0, kommt = 0, nr = 0;  // sicher: Stand am Anfang der Runde, rest: Takte bis zum Ende
    int zugabe = 0, dran = 0;  // Spiele auf der Stelle: So oft kommt die letzte Runde noch einmal, so oft kam sie schon
    int fehler = 0, strafe = 0, geholt = 0;  // so oft ging etwas daneben, was das gekostet hat (Kristalle, bei Zeitspielen Sekunden), was ohne die Fehler da wäre
    int bonus = 0, dazu = 0;                 // am Ziel: für die Zeit, für das, was heil angekommen ist
    std::vector<Staubkristall> k;
};
WertRegel wertRegel(SA a);
int wertPunkte(SA a, const Ereignis& e);
int wertFehler(SA a, const Ereignis& e);                             // so viel kostet das: Kristalle, bei Zeitspielen Sekunden
int sollZeit(SA a, int stufe, int spieler);                          // Strecke: Wer schneller ist, bekommt Kristalle dazu. In Sekunden, 0: zählt hier nicht
int sternGrenze(SA a, int stufe, int spieler, int stern);            // ab wann es den zweiten und dritten Stern gibt
int sterneFuer(SA a, int stufe, int spieler, int wert);
struct Ball {  // im Dorf zum gemeinsamen Spielen
    V2 pos, v;
    float y = 0, vy = 0;  // Höhe
    int wer = -1, ruhe = 0, paesse = 0, best = 0, still = 0;  // ruhe: gerade erst getreten
};
enum class DorfOrt { Nichts, Kammer, Uhr, Nachbar, Laden };
V2 wandert(V2 von, V2 nach, int t, int dauer, bool sinkt);
struct Welt {
    Werte w;
    Stufe stufe = Stufe::Mittel;
    Zufall zufall;
    std::array<Spieler, MAX_SPIELER> sp;
    std::array<Gegner, MAX_GEGNER> ge;
    std::array<Geschoss, MAX_GESCHOSSE> gs;
    std::array<Zone, MAX_ZONEN> zo;
    std::array<Falle, MAX_FALLEN> fa;
    std::array<Wurf, MAX_WUERFE> wu;
    std::array<Pfahl, MAX_PFAEHLE> pf;
    std::array<Last, 8> lf;
    std::array<Gefahr, MAX_GEFAHREN> gf;
    std::array<Happen, 12> ha;
    Kugel kugel;
    Parade parade;
    Spiel spiel;
    Fahrt fahrt;
    Ritt ritt;
    Krake krake;
    Busch busch;
    Bruecke bruecke;
    Schlitten schlitten;
    Licht licht;
    Rollkugel roll;
    Schlacht schlacht;
    Glocken glocken;
    Fussball fuss;
    Wuermchen wuerm;
    Drehscheibe scheibe;
    Geschwader geschwader;
    Loecher loecher;
    Suppe suppe;
    Teller teller;
    Ponyjagd jagd;
    std::array<bool, 4> winzig{};  // schon auf der langen Tafel angekommen
    Mauerball mauerball;
    Garten garten;
    Steinkugel steinkugel;
    Kristalle kristalle;
    Orgel orgel;
    Hof hof;
    Schanze schanze;
    Yeti yeti;
    Ritter ritter;
    Golems golem;
    Einsiedler krebs;
    Drache drache;
    std::array<Knallfass, 4> faesser{};
    Staubkoenig koenig;
    Sandburg burg;
    std::vector<Schlot> schlote;
    Teppich teppich;
    Huetchen huetchen;
    Kegeln bahn;
    Froschmaul frosch;
    Sphinx sphinx;
    std::vector<Zweier> zwei;  // sturm.cpp
    Sturm sturm;
    Ruediger ruediger;
    Rasselina rassel;  // rassel.cpp
    Knarz knarz;       // haus.cpp
    std::vector<Gleis> gleis;  // grube.cpp
    Fracht fracht;
    int loreLauf = 0;
    bool gleisDran(int k) const, frachtComputer(int i, int k, Eingabe& e) const, maulwurfComputer(int i, float koennen, Eingabe& e) const;
    int hebelBei(V2 p, float r) const, frHaelt(int k, int j) const, frachtHier() const;
    float frWeicheBei(int j) const;
    V2 frHebel(int k, int j) const, frOrt(int k) const;
    std::vector<Herde> herde;  // schaefchen.cpp
    Decke decke;
    Waage waage;
    Kette kette;
    std::vector<int> ableiterRuhe;  // so lange glüht er noch und nimmt keinen an
    V2 waOrt(int k, int g) const { return plan.zwei[size_t(k)].griff[0] + (plan.zwei[size_t(k)].griff[1] - plan.zwei[size_t(k)].griff[0]) * (.5f * float(g)); }
    float waHoch(int g) const { return (g == 1 ? .12f * waage.stoss : (g ? -1.f : 1.f) * .42f * waage.kipp); }  // so hoch schwebt die Wolke gerade
    bool waageHeld(int i, const Eingabe& e);
    float boeBei(V2 p, float vor = 0) const;  // Seitenwind an dieser Stelle, -1 bis 1. vor: so viele Takte später
    bool waageComputer(int i, int k, float koennen, Eingabe& e) const;
    void waageTakt(int k);
    int schafUhr = 0;
    std::array<int, 4> schafMit{-1, -1, -1, -1};
    V2 schafEnde(int k, V2 bei) const, herdeOrt(int k, int nr) const, dkZipfel(int k, int g) const;
    bool schafWartet(int k) const, herdeHuepft(int k) const, herdeKommt(int k) const, deckeComputer(int i, int k, Eingabe& e) const;
    Pst pst;  // pst.cpp
    Chor chor;  // chor.cpp
    bool chorLaeuft() const, chorComputer(int i, float koennen, Eingabe& e) const;
    V2 chorOrt(int platz) const;
    int chorPlatz(int i) const;
    bool psLaeuft() const, psComputer(int i, float koennen, Eingabe& e) const;
    int psSoll() const;
    float psKissen(float x) const;
    V2 psTeddy() const;
    Berta berta;  // berta.cpp
    V2 btGlocke(int k) const, btWand(int k) const;
    int btGlockeNah(int i) const;  // diese Glocke meint er mit A
    bool btSteckt() const, btComputer(int i, float koennen, Eingabe& e) const;
    Stapf stapf;
    int stapfZone() const, kzSchlafen() const, kzSoll() const;
    V2 kzHeim(int k) const, kzKordel(int s) const;
    bool kzWackelt() const { return boss.art == BA::Knarz && boss.z == BZ::Zieht; }
    bool kzComputer(int i, float koennen, Eingabe& e) const;
    bool rkDarf(int i) const;  // an der Rassel rütteln: alle außer dem, den sie anschaut. Wer allein ist, darf auch so
    bool rkSteckt() const { return boss.art == BA::Rasselina && rassel.steckt > 0; }
    bool rkComputer(int i, float koennen, Eingabe& e) const, korbComputer(int i, int k, Eingabe& e) const;
    int ruSoll() const, ruRolle(int i) const;
    bool ruOffen() const, ruedigerComputer(int i, float koennen, Eingabe& e) const;
    bool flaecheOffen(const Flaeche& f) const, zweiComputer(int i, float koennen, Eingabe& e) const, sturmComputer(int i, float koennen, Eingabe& e) const;
    bool einerInBlase() const;
    int zweiBei(V2 p, int& griff) const, seilBei(V2 p) const, pfostenBei(int k, V2 p, float r) const, seilStand(int k, int i) const, seilAnker(int i) const;
    bool sturmDa() const, seilNah(V2 p) const;
    float sturmTempo(int i) const;
    float weiteZ() const { return plan.treibsand.empty() ? WEITE_Z : WEITE_Z_SAND; }
    int sandBei(V2 p, float r) const, sandAus(int k) const;  // Treibsand: welches Feld, und wo es herausgeht
    void sandComputer(int i, Eingabe& e) const;
    // moor.cpp. nass: so lange sitzt er schon im Froschmaul, sicher: hierhin wird er zurückgespuckt
    std::vector<BlattLage> blatt;
    std::array<int, 4> nass{}, nassKante{};
    std::array<V2, 4> sicher{};
    bool imTeich(V2 p) const, teichWeg(int i, V2 nach, Eingabe& e) const, wippeComputer(int i, int k, Eingabe& e) const, krokoComputer(int i, float koennen, Eingabe& e) const;
    int blattBei(V2 p, float rand = 0) const, blattTraegt() const, fmSoll() const;
    // hoehle.cpp
    std::vector<KlangLage> klang;
    std::vector<int> brueckeT, brueckeNass;  // so lange leuchtet sie noch, so oft plumpste hier schon jemand hinein
    Buddel buddel;  // buddeln.cpp
    // donner.cpp
    int donnerIn() const, keDran() const, ableiterBei(V2 p, float r) const;
    bool blitztNoch(const Blitzfeld& b, int durchgang) const, ketteHeld(int i, const Eingabe& e), ketteComputer(int i, int k, float koennen, Eingabe& e) const;
    V2 keWolke(int k) const, ersterHeld() const;
    void donnerTakt(), ketteTakt(int k);
    // hagel.cpp
    std::vector<TurmLage> tuerme;
    int turmDran = -1, turmT = 0, turmUhr = 60, turmLetzt = -1, turmZuletzt = 0;  // immer nur einer zielt. turmZuletzt: auf diesen Helden
    Hagelkanone kanone;
    int hkDran() const, turmBei(V2 o) const, turmWen(int t) const, kornZiel(V2 von, int held) const;
    int hkAuf() const { return 430 - 60 * kanone.treffer; }  // so lange bleibt eine Luke offen
    V2 hkPlatz(int k, int r) const, hkLuke(int k, float g) const;
    bool hkTrifft() const, kanoneHeld(int i, const Eingabe& e, bool neuY), kanoneComputer(int i, int k, float koennen, Eingabe& e) const, zugbrueckeComputer(int i, int k, Eingabe& e) const;
    void hagelTakt(), kanoneTakt(int k), zugbrueckeTakt(int k), hkKorn(V2 o);
    // vogelzug.cpp
    Vogelzug zug;
    std::array<float, MAX_SPIELER> schnur{1, 1, 1, 1};  // Papierdrache: so frisch sind die Hände noch
    bool vzFliegt() const { return zug.k >= 0; }
    const FlugPlan& vzPlan() const { return plan.flug[size_t(plan.zwei[size_t(zug.k)].flug)]; }
    V2 vzMitte() const, vzPlatz(int n) const;
    bool vzWach(int i) const, vzImSchatten(int i) const, vzBoe() const { return zug.boe > 0 && zug.boe <= VZ_BOE; }
    bool vzHeld(int i, const Eingabe& e, bool neuRolle, bool neuY), vzComputer(int i, float koennen, Eingabe& e) const;
    bool drachenHeld(int i, const Eingabe& e, bool neuY), drachenComputer(int i, float koennen, Eingabe& e) const;
    int schnurBei(V2 p, float r) const;  // welcher Papierdrache dort seine Schnur schleifen lässt
    void vzTakt(int k), vzLos(int k), schnurTakt();
    // winde.cpp
    Winde winde;
    const ZielPlan* wiPlan() const;
    int wiKoerper(int wind) const, wiTraegt(int i) const, wiHaelt(int i) const, wiAmBand() const, wiHalten() const, wiAn() const, wiLang() const;
    bool wiMuede(int k) const, wiSaugt() const, wiDreht() const, wiAussen(V2 p) const, wiComputer(int i, float koennen, Eingabe& e) const;
    bool wiHeld(int i, const Eingabe& e, bool neuY);
    bool kissenNimmt(int i);
    // nimbus.cpp
    Nimbus nimbus;
    const ZielPlan* niPlan() const;
    bool niDa(int teil) const, niHolt() const, niSaugt() const, niTrifft(int k, int held) const, niComputer(int i, float koennen, Eingabe& e) const;
    int niAn() const, niStehen() const, niFest() const, niHerzen() const, niSchattenVon(int g) const;
    bool niHeld(int i, const Eingabe& e, bool neuY);
    // wolke.cpp
    int federn = FEDERN, federRuhe = 0;
    bool erwacht(int i) const { return spiel.art == SA::Keins && !plan.arena && (sp[size_t(i)].gold & GOLD_ALLE) == GOLD_ALLE; }  // trägt er alle fünf?
    bool gold(int i, Gold t) const { return spiel.art == SA::Keins && !plan.arena && (sp[size_t(i)].gold >> int(t) & 1); }  // die eine Stelle, die fragt, ob ein goldenes Teil wirkt
    int wolkeWeit() const;  // so weit sind sie gekommen, in Prozent
    int windBei(V2 p, float rand = 0) const;
    bool windTraegt(int i, bool haelt), windComputer(int i, int dort, Eingabe& e) const;
    void federWeg(V2 wo, int wer), federDazu(V2 wo), wolkeTakt(), federnTakt();
    V2 uferPunkt(int u, V2 q, float rein) const;  // moor.cpp: der nächste Punkt an diesem Ufer
    // pilze.cpp
    int pilzBei(V2 p, float rand) const, riesenPilz(V2 p) const;
    float riesenHoch(int k) const;
    int riesenFenster() const;
    bool riesenComputer(int i, int k, float koennen, Eingabe& e) const;
    Kinderstube stube;  // gluehkinder.cpp
    bool gkLaeuft() const, gkComputer(int i, float koennen, Eingabe& e) const;
    int gkSoll() const;
    float gkFang() const;
    bool buLaeuft() const, buFest(int x, int y) const, buComputer(int i, float koennen, Eingabe& e) const;
    int buFeld(int x, int y) const;
    V2 buOrt(float x) const;
    float buHoch(float y) const;
    std::vector<std::array<int, 2>> buGruppe(int x, int y) const;
    int klangLang(int k) const, brueckeRest(int k) const, klangNah(V2 p, int bruecke, int ufer) const;
    bool klopfWeg(int i, int k, Eingabe& e) const, klangWer(int i, int k) const, brueckeWarten(int i, int k, Eingabe& e) const, klangComputer(int i, float koennen, Eingabe& e) const;
    // nebel.cpp
    std::vector<Irr> irr;
    std::array<KnLeib, 4> leib{};
    Nebellampe nb;
    // dorfnot.cpp
    Dorfnot dorfnot;
    bool dnLaeuft() const, dnComputer(int i, float koennen, Eingabe& e) const;
    int dnSoll() const;
    // granit.cpp
    Granit granit;
    bool amArm(int i) const { return boss.art == BA::Granit && (granit.auf[size_t(i)] > 0 || granit.fiel[size_t(i)] > 0); }  // dort und beim Herunterfliegen gilt der Rand des Platzes nicht
    V2 grMoos(int k) const, grRuht(int hand) const, grSchulter() const, grDaumen() const, grGelenk() const, grAufArm(float u) const;
    int grMoosBei(V2 p, float weit) const;
    bool grSteckt() const, grComputer(int i, float koennen, Eingabe& e) const;
    // grossmaul.cpp und zaehne.cpp
    Grossmaul gross;
    Zahnputz zaehne;
    V2 gmOrt(int platz) const, gmSchaut(int platz) const, gmMund() const, gmLiegt(int k) const;
    int gmTraegt(int i) const, gmBalkenBei(int i) const;
    bool gmGlaenzt() const, gmComputer(int i, float koennen, Eingabe& e) const, huepftWeg(int i, float k, Eingabe& e) const;
    bool zpLaeuft() const, zpTubaRunde() const, zpGleichZu() const, zpComputer(int i, float koennen, Eingabe& e) const;
    V2 zpZahn(int k) const, zpTuba() const;
    float zpWelle() const;
    int zpStaubig() const;
    // quaken.cpp
    std::vector<Quaktor> quak;  // so viele wie zwei
    Sumoblatt sumo;
    int echoSoll(int k) const;
    bool echoTon(int i, int k, int s) const, bsLaeuft() const, bsComputer(int i, float koennen, Eingabe& e) const;
    float bsMasse(const Gegner& g) const;
    int irrVor() const, irrGasse(size_t k, V2 p) const, nbBereit() const, nbMunter() const;
    bool irrWeg(int i, V2 nach, Eingabe& e) const, knotenComputer(int i, float koennen, Eingabe& e) const, nbComputer(int i, float koennen, Eingabe& e) const;
    void knotenHopp(int i, Eingabe& e) const;
    const KnLeib* knLeib(int g) const;
    bool nbLaeuft() const, nbTraeumt() const, nbHell(V2 q, float dick = 0) const;
    float nbWeit() const, nbHalb() const, nbGlut() const;
    int nbTraegt() const { return nbLaeuft() ? nb.wer : -1; }
    bool fmLaeuft() const, fmComputer(int i, float koennen, Eingabe& e) const;  // froschmaul.cpp
    V2 fmSitz(int i) const, fmSpitze(int i) const;
    int trugOffen = 0;                              // so viele Trugbilder kommen in dieser Welle noch
    bool kreiselZiel(int i, V2& hin, float kos) const;
    bool mumieComputer(int i, float koennen, Eingabe& e) const;
    bool oasenDa() const, loeweComputer(int i, float koennen, Eingabe& e) const;  // oasen.cpp
    Flucht flucht;
    Eimerkette eimer;
    Frost frost;
    Hopser hopser;
    Feuerwerk feuerwerk;
    Zugleich zg;
    Drachenflug flug;
    Jux jux;
    Lorenfahrt loren;
    Meister meister;
    Wichtelturm turm;
    Tau tau;
    Krone krone;
    std::array<Stein, 8> steine;
    Wertung wertung;       // nur bei Minispielen aus dem Menü
    bool frist() const;    // es läuft eine feste Zeit
    int rundeNr() const { return spiel.runde + wertung.dran; }
    bool zpAnTuba(V2 p) const { return laenge(p - zpTuba()) < ZP_ZIEHT || laenge(p - zpTuba() + V2{1.6f, 0}) < ZP_ZIEHT - .3f; }  // der ganze gelbe Kreis gilt
    bool mitMensch() const {  // spielt ein Mensch gerade wirklich mit? Dann lassen ihm die Computerfreunde etwas übrig
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv && !sp[size_t(i)].computer && sp[size_t(i)].z != SZ::Blase && spieltMit(i)) return true;
        return false;
    }
    bool amZiel() const;                                  // Spiel auf Zeit: Alles ist geschafft, es wird nur noch gejubelt
    int wert() const { return wertung.regel.art == WA::Zeit ? spielTakte + wertung.strafe * TAKT : wertung.punkte; }  // danach gibt es Sterne
    bool letzteRunde(int n);
    int teile() const { return kampf >= 0 ? plan.kampf[size_t(kampf)].teile() : 3; }  // so viele Abschnitte hat das Minispiel, im Abenteuer immer drei
    int teileVon(int platz) const { return platz >= 0 ? plan.kampf[size_t(platz)].teile() : 3; }
    int teilArt(int nr) const { return nr >= teile() - 1 ? 2 : std::min(nr, 1); }  // Abschnitt nr ab 0: 0 zum Kennenlernen, 1 mittendrin, 2 der letzte und schwerste
    float rollSoll(int nr) const { return RO_SOLL[0] + (RO_SOLL[2] - RO_SOLL[0]) * float(std::min(nr, teileVon(roll.platz) - 1)) / float(teileVon(roll.platz) - 1); }
    bool rollPasst() const { return roll.nr < teileVon(roll.platz) && roll.r >= rollSoll(roll.nr) - .001f; }
    int lichtSchalen() const { return teileVon(licht.platz) * LI_JE; }
    void wertungStarten(SA a), kristallLegen(V2 p, bool gross, int lebt), kristallWeg(float ab), kristallFeld(), wertungTakt();
    bool wertungUhr();
    int sterne() const;    // 1 bis 3, wie gut es gerade läuft
    int nurPlatz = -1, spielTakte = 0;  // Minispiel aus dem Menü: nur dieser Kampfplatz, und wie lange er schon dauert
    bool neuland = false;  // zum ersten Mal hier: Wer es schafft, bekommt ein Item
    bool computerTaschen = false;  // nur für Messungen: Sonst benutzen Computerfreunde nichts
    bool edel = false;     // Diamanten an? Erst hinter dem Sterntor
    std::array<Diamant, 24> dia;
    std::array<int, 3> diaZahl{};  // so viele von jeder Farbe eingesammelt
    int beute = 0, diaNr = 0, diaBesiegt = 0, diaBlau = 0, diaGruen = 0, diaKruege = 0;
    void steineTragen(int i, const std::array<int, KRAFTSTEINE>& stufen);
    int ksStufe(int i, KS k) const, ksBund(int i, KS k) const;  // Bund: der Freund, der den gleichen trägt und nah ist, oder -1
    float ksWert(int i, KS k) const;
    // Wege der Arena, wege.cpp
    int pfadWelle = 0;       // für diese Welle gab es den Punkt schon
    bool ksGross = false;    // und verdient eine große Zahl
    bool ksVoll = false;     // der Treffer kommt aus einer aufgeladenen Attacke
    int wahlSperre() const { return plan.arena ? 70 : 30; }  // Takte. Wer noch auf die Gegner einhämmert, soll nicht aus Versehen wählen
    bool kann(int i, Kann k) const { return i >= 0 && i < MAX_SPIELER && spiel.art == SA::Keins && (sp[size_t(i)].pfad[size_t(k) / 4] >= (int(k) % 4 + 1) * 3 || gelernt(i, k)); }
    bool gelernt(int i, Kann k) const {
        const auto& p = sp[size_t(i)];
        for (int n = 0; n < p.lernt; n++)
            if (LERNT[int(p.held)][n] == k) return true;
        return false;
    }
    float lernHart = 1;  // so viel härter sind die Gegner dafür schon
    void lerne(int n);
    float ladKraft(int i) const { return 1 + w.k.lern_kraft * float(sp[size_t(i)].lernt); }  // mit jedem Gelernten wird Aufgeladenes etwas stärker
    void schmerzTest(int i, int schaden, V2 von, int angreifer) { schadeSpieler(i, schaden, von, angreifer); }  // nur für Tests
    int pfadRat(int i) const;  // diesen Weg nähme der Computer als Nächstes, -1: alles voll
    void pfadPlus(int i, int weg), pfadVerteilen(int i, int punkte), pfadSetzen(int i, const std::array<int, PFADE>& p);
    float xRadius(int i) const { return w.held[int(sp[size_t(i)].held)].spezialRadius * (kann(i, Kann::Weiter) ? 1.25f : 1.f); }
    float pfadGegner() const { return arenaDa() ? 1 + w.k.pfad_gegner * arenaWeg() : 1; }  // so viel mehr halten die Gegner aus
    static int ksRest(float genau, float& rest);
    enum class Quelle : uint8_t { Raten, A, X, Sonst } ksQuelle = Quelle::Raten;  // woher der Treffer kommt, wo man es ihm nicht ansieht
    int ksSchaden(int von, int schaden, Ha art), maxSpruenge(int i) const, mehrSpurts(int i) const, diaKasse() const;
    void sterneDazu(int i, int n), spurtPause(int i), diaLegen(V2 o, Dia a, int n = 1), diaGegner(int i), diaKrug(V2 o), diaTakt();
    bool lohn = false;  // Nimbus ist befreit: Wolkenflügel für alle, und eine Walpfeife je Level. lohn.cpp
    int pfeife = 0;
    struct {
        int t = 0;
        V2 ort;
    } wal;  // Nimbus zieht gerade über den Himmel
    bool fliegtSacht(int i, bool haelt) const;
    bool taschen = false;  // Rucksack an? Messungen und Prüfungen laufen ohne
    std::array<Helfertier, MAX_SPIELER> helfertier;
    int nachschub = 0;     // so viele schwache Gegner kommen noch, damit die Kraft Spaß macht
    int kraftWer = -1;     // wer zuletzt eine Kugel hatte
    bool kugelKam = false;  // auf diesem Platz in diesem Versuch
    Boss boss;
    Karren karren;
    Ball ball;
    int haltepunkt = 0;  // Phase, in der ein Bosskampf nach einem Neustart weitergeht
    uint32_t gefahrNr = 0;
    std::vector<Ereignis> ereignisse;  // nur aus dem letzten Takt
    int takt = 0, welle = 0, wellenPause = 0, versuche = 0, besiegt = 0;
    std::vector<Art> warteschlange;
    bool verloren = false;                        // nur Hardcore: alle sind gefallen, das Level beginnt von vorn
    bool gewonnen = false, dauerbetrieb = false;  // dauerbetrieb: Messung, Gegner kommen immer nach
    int zielGegner = 0;
    int teamStufe = 1, offen = 0;  // teamStufe: so oft war die Herzleiste voll, plus eins. offen: noch nicht ausgesuchte Wege (Arena)
    float teamPunkte = 0;
    int wahlZeit = 0;  // läuft, solange sich alle etwas aussuchen, sonst 0
    // Level: laufen, Truhen, Kampfplätze. Ohne Plan ist es die Arena mit den Wellen aus werte.json.
    bool level = false;
    LevelPlan plan;
    std::vector<Ding> dinge;
    std::array<Stueck, 8> stuecke;
    int kampf = -1, kampfZahl = 0;  // laufender Kampfplatz oder -1, schon geschaffte
    int wegNr = 0, ohneWeiter = 0;  // nächster Wegpunkt, Ticks ohne Fortschritt
    int pech = 0;                   // Neustarts auf diesem Kampfplatz
    bool helfer = false;            // Glühwürmchen: weniger Schaden, längere Ansagen, jede Welle mit vollen Herzen
    int gesammelt = 0, zuSammeln = 0, imPlatz = 0, plattenZeit = 0, plattenGeduld = 0, zusammenPause = 0;
    std::array<V2, MAX_SPIELER> stand;  // wo jeder zu Beginn des Takts stand
    std::array<Fahne, 4> fahnen;
    int raubPause = 0, fehltPause = 0, fahnenZeit = 0;
    std::array<int, MAX_SPIELER> holRuhe{}, fahneRuhe{};  // gerade erst geholt, gerade eine Fahne abgegeben
    int zielZeit = 0;  // so lange steht schon jemand im Ziel und wartet auf die anderen
    bool torOffen = false, note = false;
    int torHalt = 0, torVoll = 0, torPause = 0, torKaputt = 0;  // Burgtor: Haltbarkeit, bis zur nächsten Reparatur
    int atem = 0;  // kurze Ruhe, wenn der nächste Kampf auf demselben Platz stattfindet

    void starte(const Werte& werte, Stufe s, const std::array<int, MAX_SPIELER>& helden, uint32_t saat);  // -1 = frei
    void starteLevel(const Werte& werte, const LevelPlan& p, Stufe s, const std::array<int, MAX_SPIELER>& helden,
                     uint32_t saat);
    const std::vector<Schar>& wellen() const { return kampf >= 0 ? plan.kampf[kampf].wellen : w.wellen; }
    Flaeche platz() const {  // hier wird gekämpft. In Knarz' Stube ist es enger
        if (kampf < 0) return {{-FELD_X, -FELD_Z}, {FELD_X, FELD_Z}};
        const auto& f = plan.kampf[size_t(kampf)].f;
        return knarz.innen ? Flaeche{f.mitte() - V2{KZ_STUBE_X, KZ_STUBE_Z}, f.mitte() + V2{KZ_STUBE_X, KZ_STUBE_Z}} : f;
    }
    struct Schummel {  // Testmodus, siehe main.cpp. Bleibt sonst immer aus
        bool heil = false, stark = false, items = false, sterne = false;
        int treffer = 0, blasen = 0;  // gezählt wird immer, auch wenn es nicht wehtut
    } schummel;
    V2 feldMitte() const { return kampf >= 0 ? plan.kampf[kampf].f.mitte() : V2{}; }
    V2 feldHalb() const { return platz().halb(); }
    bool begehbar(V2 p, float r = 0) const;
    Planken planken;
    Floss floss;
    Strandgut strandgut;
    Tauchen tauchen;
    Spiegel spiegel;
    Feuer feuer;
    Schiffsfahrt schiff;
    // Muschelbucht
    int flutUhr = 0, flutTraf = 0;  // flutTraf: diese Helden hat die letzte Welle mitgenommen
    int flutRunde() const;
    bool flutDa() const, imWatt(V2 p, float rand = 0) const, aufSteg(V2 p, float rand = 0) const;
    FP flutPhase(float* wie = nullptr) const;
    float flutFront(const Flaeche& f, float wie) const;  // so weit ist die Welle auf dieser Fläche schon
    void flutComputer(int i, float k, Eingabe& e) const;
    bool plLaeuft() const;                          // Plankenhüpfen
    V2 plOrt(V2 o) const, plO(int i) const, plNach(int i) const;  // plNach: dort taucht er gleich wieder auf. Vom Platz in die Welt, Ort eines Helden auf dem Platz
    int plAuf(V2 o, float rand = 0) const;
    bool plComputer(int i, float koennen, Eingabe& e) const;
    bool flLaeuft() const;                          // Floßfahrt
    bool vomMeer() const;  // hinter diesem Kampfplatz liegt das Meer
    int flNoch() const;  // so viele Rumser hält das Floß noch aus
    V2 flOrt(V2 o) const;
    float flTempo() const, flStick() const;
    V2 flWeg(float sek) const;  // dort ist es gleich
    float flSpur(float x) const;  // der Weg zu allen Glocken
    bool flMensch() const, flFels(V2 o) const;
    bool flComputer(int i, float koennen, Eingabe& e) const;
    const FlDing* flBallon(int i) const;
    bool sgLaeuft() const;                          // Strandgut
    V2 sgOrt(V2 o) const;
    int sgBei(int i) const;                         // dieses Stück könnte er jetzt nehmen, sonst -1
    bool sgHilft(int i) const;
    float sgTempo(int i) const;
    int sgWellen() const;                           // so viele Wellen hat man Zeit, 0: beliebig viele
    bool sgComputer(int i, float koennen, Eingabe& e) const;
    bool taLaeuft() const;                          // Schatztauchen
    V2 taOrt(V2 o) const, taStrom() const;
    bool taOffen(const TaMuschel& m) const, taHilft(int i) const;
    float taKlappe(const TaMuschel& m) const;
    int taZeit() const;
    bool taComputer(int i, float koennen, Eingabe& e) const;
    bool spLaeuft() const;                          // Spiegel drehen
    V2 spOrt(V2 o) const, spPlatz(const SpSpiegel& s) const;
    std::vector<SpStrahl> spRechne(const std::vector<SpSpiegel>& sp) const;  // so läuft das Licht
    bool spAlle(const std::vector<SpStrahl>& s) const;
    int spBei(int i) const;
    bool spComputer(int i, float koennen, Eingabe& e) const;
    bool lfLaeuft() const;                          // Leuchtfeuer
    V2 lfOrt(V2 o) const;
    bool lfImLicht(V2 o, float plus = 0) const;
    int lfDarf() const;                             // so oft darf ein Staubschiff pusten, 0: beliebig oft
    bool lfComputer(int i, float koennen, Eingabe& e) const;
    bool wlLaeuft() const;                          // Sandburg
    V2 wlOrt(int k) const;
    int wlWallBei(V2 p) const, wlSandBei(V2 p) const, wlHalt(int k) const;
    bool wlComputer(int i, float koennen, Eingabe& e) const;
    V2 esSchlossOrt(int k) const;
    bool esSitzt() const;                          // die Truhe ist zu, die Schlösser sind dran
    bool esFliegt(int i) const;                     // Einsiedler: der Krake hat diesen Helden geworfen
    V2 esHausOrt(int k) const;
    bool einsiedlerComputer(int i, float koennen, Eingabe& e) const;
    bool fassDing(int ding, const Knallfass** wo = nullptr) const, fassComputer(int i, float k, V2 ziel, bool darf, bool funke, Eingabe& e) const;  // knallfass.cpp
    int fassTraegt(bool funke) const, fassZahl(bool funke) const;
    bool drFliegt() const;
    V2 drNase() const;
    V2 drVor() const, drQuer() const, drWurzel() const, drTuchOrt() const;  // Drache: Blickrichtung, am Rand entlang, wo der Hals hereinkommt
    float drTief() const, drBreit() const;
    V2 stkStein(int k) const;  // Staubkönig: Orte der Klangsteine, wie viele klingen, wie bunt die Welt schon ist
    int stkKlingen() const;
    float stkFarbe() const;
    bool stkHell(V2 p) const, koenigComputer(int i, float koennen, Eingabe& e) const;
    bool drSchatten(int k, V2 p) const, drSchutz(V2 p) const, dracheComputer(int i, float koennen, Eingabe& e) const;
    void drRand(V2& p, float r) const, dfRand(V2& p, float r) const;
    bool dfLaeuft() const, dfBeiZacke(int i) const, dfComputer(int i, float koennen, Eingabe& e) const;
    V2 dfO(int i) const;
    static float dfBreit(float x);
    int dfHicks() const;
    float dfWelle() const;
    bool fuLaeuft() const;                          // Lauf vor der Lava
    V2 fuOrt(V2 o) const, fuO(int i) const;
    bool fuComputer(int i, float koennen, Eingabe& e) const;
    V2 lavaOrt(V2 o) const, lavaO(int i) const;         // Eimerkette und Kalte Füße
    float hopsBogen(int i) const;
    Fort fort(int i) const;  // gerade nicht zu sehen: Er taucht gleich woanders wieder auf
    bool eiLaeuft() const, frLaeuft() const;
    int eiTraegt(int i) const, frWarm(int i) const;  // Eimer oder -1, so kalt sind die Schuhe noch in Prozent
    V2 eiAsche(int graben) const, eiHeim(int k) const;
    bool fwLaeuft() const, zgLaeuft() const, juLaeuft() const;
    int juStern(int n) const, juSterne() const;
    int klTraegt(int i) const;  // welche Torte dieser Held in der Hand hat, sonst -1
    bool klComputer(int i, float koennen, Eingabe& e) const;
    bool juMund() const, juComputer(int i, float koennen, Eingabe& e) const;
    int fwGolemVon(int i) const, fwTopfVoll() const, zgTraegt(int i) const, zgSoll(int f) const, zgRolle(int i) const;
    float fwWeit() const;
    void fwRand(V2& p, float r) const, zgRand(V2& p, float r) const;  // schieben aus Häusern, Freunden und Torpfeilern
    V2 fwPosten(int i) const, zgFrei(V2 o, float r) const;
    bool zgWill(int f) const, zgSchutz(int i) const;
    bool fwComputer(int i, float koennen, Eingabe& e) const, zgComputer(int i, float koennen, Eingabe& e) const;
    float eiBlaseReif() const;                       // 1: gleich platzt sie
    bool eiGussOrt(int i, V2& wo) const;
    bool eiComputer(int i, float koennen, Eingabe& e) const, frComputer(int i, float koennen, Eingabe& e) const;
    float keKugelR() const;
    bool keLaeuft() const, keComputer(int i, float koennen, Eingabe& e) const;  // Mumienkegeln
    int keSteht() const;
    bool sxLaeuft() const, sxTafelOffen() const, sxComputer(int i, float koennen, Eingabe& e) const;  // Gedächtnis der Sphinx
    V2 sxPlatte() const, sxSaeule(int k) const;
    int sxBei(V2 p) const;
    bool wurfComputer(int i, int k, Eingabe& e) const;  // Freundeswurf
    bool wurfFliegt(int i) const { return (plan.pyramide || plan.moor) && hopser.fliegt[size_t(i)]; }
    int wurfTraegt(int i) const, wurfGetragen(int i) const, wurfFreund(int k, int i) const;
    float wurfHoch(int i) const;
    bool wurfDrueben(int k, V2 p) const;
    bool huLaeuft() const, huDabei(int i) const, huComputer(int i, float koennen, Eingabe& e) const;  // Hütchenspiel
    V2 huPlatz(int platz) const, huOrt(int k) const;
    int huWach() const;
    bool tpLaeuft() const;                          // Fliegender Teppich
    float tpTempo() const, tpSitz(int i) const;     // Sitz: so weit vorn auf dem Teppich, von seiner Mitte aus
    V2 tpOrt(float x) const;                        // Meter der Strecke, von der Platzmitte aus gesehen
    bool tpComputer(int i, float koennen, Eingabe& e) const;
    bool lrLaeuft() const;                          // Lorenfahrt
    V2 lrOrt(V2 o) const;                           // von der Platzmitte aus
    float lrSpalte(int i) const, lrTempo() const;   // Spalte: so weit vorn steht seine Lore
    static float lrGleis(int k) { return (float(k) - 1.5f) * LR_GLEIS; }
    bool lrComputer(int i, float koennen, Eingabe& e) const;
    bool sfLaeuft() const;                          // Schiffsfahrt
    V2 sfOrt(V2 o) const, sfDort(const SfDing& d) const;  // sfDort: von der Platzmitte aus
    int sfPlatz(int i) const, sfLeckBei(int i) const;
    float sfKurs() const;
    bool sfComputer(int i, float koennen, Eingabe& e) const;
    int fallUhr = 0, fallTreffer = 0;  // Takt der Fallen, so viele Gegner sind schon hineingetappt
    int fallRunde(const Ding& d) const, fallZeit(const Ding& d) const;
    FP fallPhase(const Ding& d, float* wie = nullptr) const;  // wie: 0 … 1 in dieser Phase
    bool imPiekser(const Ding& d, V2 p, float rand) const;
    V2 steinWeg(const Ding& d) const;
    bool steinRollt(const Ding& d, V2& wo) const;
    void fallenComputer(int i, float k, Eingabe& e) const;
    bool imDorf() const { return level && plan.dorf; }
    struct Puppe {
        int ge = -1, ruhe = 999;  // Platz in ge, Takte seit dem letzten Treffer
        float schlag = 0;         // so viel machte der letzte Schlag, nie zusammengezählt
    };
    std::array<Puppe, PUPPEN> puppen;  // im Dorf
    std::pair<DorfOrt, int> dorfOrt(int i) const;  // was dieser Held mit Y benutzen kann, dazu die Nummer des Nachbarn
    void imFeld(V2& p, float r) const;  // nächster erlaubter Punkt
    float unter(V2 p, float y) const;  // so hoch ist der Boden unter jemandem, der auf der Höhe y ist
    int dingBei(int i) const;           // Truhe in Reichweite, sonst -1
    int platten() const;                // so viele Klangplatten gelten für diese Gruppe
    bool gilt(const Ding& d) const;     // Laterne: zu zweit gibt es weniger als zu viert
    void nurSpielen(int platz, bool werten = false);  // nach starteLevel: gleich zu diesem Kampfplatz, danach ist Schluss
    bool bleibt() const;  // der nächste Kampf ist auf demselben Platz
    bool amTor() const {
        return kampf >= 0 && plan.kampf[kampf].mitTor && (plan.kampf[kampf].arena.empty() || plan.kampf[kampf].arena[size_t(welle)].tor);
    }
    const ArenaWelle* arenaDa() const {  // nur, solange in der Arena gekämpft wird
        return kampf >= 0 && !plan.kampf[kampf].arena.empty() ? &plan.kampf[kampf].arena[size_t(welle)] : nullptr;
    }
    // Jede Runde sind alle etwas stärker. anteil: wie viel davon zählt. Hardcore ist schon hart genug
    float arenaStark(float anteil) const {
        return arenaDa() ? 1 + (plan.kampf[kampf].stark - 1 + 1.6f * zyklus) * anteil * (hart() ? .4f : 1.f) : 1;
    }
    float arenaWeg() const { return arenaDa() ? float(arenaWelle() - 1) / 29.f : 0.f; }  // 0 bei Welle 1, 1 bei Welle 30, danach weiter
    float arenaAnzahl() const {
        const auto& s = w.stufe[size_t(stufe)];
        return arenaDa() ? s.anzahlAb + (s.anzahlBis - s.anzahlAb) * std::min(1.6f, arenaWeg()) : 1;
    }
    float arenaWucht() const {
        const auto& s = w.stufe[size_t(stufe)];
        return arenaDa() ? arenaDa()->wucht * (s.wuchtAb + (s.wuchtBis - s.wuchtAb) * arenaWeg()) * (1 + s.wuchtTeam * float(mitspieler() - 1) * std::min(1.f, .3f + arenaWeg())) : 1;
    }
    Rg regel() const { return arenaDa() ? arenaDa()->regel : Rg::Keine; }
    BA bossHier() const { return kampf < 0 ? BA::Keiner : arenaDa() ? (zweiter ? arenaDa()->danach : arenaDa()->boss) : plan.kampf[kampf].boss; }
    int echteKarten(int bis) const;  // so viele der ersten Plätze haben Wellen, Spaß-Level zählen nicht
    int arenaWellen() const;         // so viele Wellen hat eine Runde durch alle Karten
    int arenaGeschafft() const { return arenaWelle() - (arenaDa() ? 1 : 0); }
    int arenaWelle() const;  // Nummer der laufenden Welle, zwischen den Plätzen der geschafften
    void arenaAb(int platz);  // nach starteLevel: gleich zu diesem Platz, mit den Aufstiegen, die man bis dahin hätte
    void arenaTakt();
    void arenaWeiter();              // nach dem großen Endboss: noch einmal von vorn, alle sind stärker, die Helden behalten alles
    const V2* portal() const {       // das offene Portal, sonst nichts
        return plan.arena && kampf < 0 && kampfZahl > passiert && kampfZahl <= int(plan.portale.size()) && !gewonnen ? &plan.portale[size_t(kampfZahl - 1)] : nullptr;
    }
    void portalTakt();
    void lunte(int i, int ziel, float weit), kippstein(int i, int ziel, float weit), golem1(int i, int ziel, float weit);
    void kippFaellt(int i), kippBricht(int i, int held);
    bool kippLiegtDa(int i), wildeSagtAn(int i);
    void troll(int i, int ziel, float weit), magus(int i, int ziel, float weit), magusSpringt(int i), trugWeg(int i), schuetz1(int i, int ziel, float weit), hexe1(int i, int ziel, float weit), kesselTakt(int i), schatz1(int i, float weit), starkFort(int i, int held);
    bool schuetzZielt(int i), hexeZaubert(int i), starkTakt(int i), starkSagtAn(int i), starkGetroffen(int i, int held, Ha art);
    int trugbilder(int i) const, kesselVon(int i) const;
    V2 fluchtweg(const Gegner& g) const;
    int trugPruef(int i) const { return trugbilder(i); }  // nur für Tests
    int kesselPruef(int i) const { return kesselVon(i); }
    void schlagPruef(int g, int schaden, V2 r) { schadeGegner(g, schaden, r, 6, 0, Ha::Nah); }  // nur für Tests
    void knallPruef(V2 o) { knall(o, 2, 3, El::Bombe, 5, 0); }
    std::vector<Art> starke;         // Arena: diese Starken kommen in der Welle noch
    int zyklus = 0, leben = 0;       // Arena: so oft schon alle Wellen geschafft. leben: so viele Versuche sind noch übrig
    bool zweiter = false;            // der zweite Boss der Welle ist dran
    void keinerKommt() { warteschlange.clear(), starke.clear(), schuebe.clear(), schub = schubWarnt = 0; }
    std::vector<Art> kommenNoch() const;  // alle, die noch draußen warten, der nächste zuerst
    std::vector<Schub> schuebe;      // so kommen die Gegner dieser Welle oder dieses Platzes, schub: der nächste davon
    int schub = 0, schubUhr = 0, schubLeer = 0, schubWarnt = 0, schubNr = 0, buch = -1;
    float schubBreit = 2;
    std::array<int, 2> schubSeite{0, -1};
    std::array<V2, 2> schubOrt{};    // dort kommen sie herein
    bool bossWartet = false;         // Arena: Er kommt erst nach dem Countdown
    std::vector<Luecke> luecken;     // Abenteuer: hier steht im Kampf eine Sperre
    int sperre = 0, sperreAuf = 0, sperreVorn = -1;  // 0 offen bis SPERRE_ZU. sperreAuf: so lange räumt sie sich schon weg. sperreVorn: dort geht es weiter
    int portalZeit = 0, passiert = 0;  // so lange steht schon jemand im Portal, durch so viele sind sie schon gegangen
    bool torGlanz() const;  // Sternenglanz schützt auch das Tor
    int bremsen() const { return 3 + 2 * spielerzahl(); }  // so viele Treffer werfen den Anklopfer um
    V2 rand(V2 von, V2 richtung, float r) const;           // wo man in dieser Richtung am Platzrand ankommt
    int fahnenZahl() const;  // auf diesem Kampfplatz, zu zweit sind es weniger als zu viert
    int daheim() const;
    bool darfKraftlauf(int i) const;         // voll geladen und frei: R macht jetzt den Kraft-Sprint
    int traegt(int i) const;                 // Fahne, die dieser Held trägt, sonst -1
    V2 fahnenplatz(int i, bool heim) const;  // Mast im Lager oder daheim
    int dunkel() const;                      // Laternen, die auf diesem Kampfplatz noch aus sind
    std::array<bool, 3> ziele() const { return {gewonnen, note, zuSammeln > 0 && gesammelt >= zuSammeln}; }
    void tick(const std::array<Eingabe, MAX_SPIELER>& ein);
    int spielerzahl() const;
    int mitspieler() const;            // ohne die, die ihren Controller weggelegt haben: für sie kommen keine Gegner mit
    bool keinerDa() const;    // nur Menschen, und keiner drückt etwas: dann spielt sich ein Minispiel nicht von selbst zu Ende
    bool gelenkt() const;     // ein Mensch oder ein Computerfreund ist dabei. Fährt der Karren ganz allein, kommt er nicht heil unten an
    bool spieltMit(int i) const { return sp[size_t(i)].aktiv && (sp[size_t(i)].computer || takt - sp[size_t(i)].regt < 20 * TAKT); }
    int begleiter() const;       // so viele Computerfreunde begleiten in der Arena einen Menschen
    int begleitet(int i) const;  // Arena: Computerfreund neben einem Menschen, der mitspielt. Zurück kommt dessen Nummer, sonst -1
    bool mitgemacht() const;  // jemand hat gerade eben noch mitgespielt. Nur dann wird es nach einem Fehlversuch leichter
    bool dabei(int i) const { return sp[size_t(i)].aktiv && (sp[size_t(i)].computer || takt - sp[size_t(i)].regt < 40 * TAKT); }
    int gegnerzahl() const;
    bool kommtNoch() const;            // in dieser Welle oder auf diesem Platz sind noch nicht alle da
    int schubGrenze() const;           // so viele sind höchstens zugleich auf dem Platz
    float schubKraft(const Schub& s) const;
    int countdown() const;             // Arena: 5 bis 1 vor einer Welle, sonst 0
    bool sperrt() const;               // Abenteuer: der Weg ist zu, solange gekämpft wird
    V2 raus(int seite) const, lueckeOrt(const Luecke& l, float weit) const;
    int erzeuge(Art a, V2 pos, bool einzeln = false);  // eine Socke bringt die andere gleich mit
    float teamZiel() const { return float(w.auf.erste + (teamStufe - 1) * w.auf.mehr); }
    float anteil(Art a) const {  // Teampunkte eines Gegners
        return w.auf.gegner[int(a)] / (w.mehrAnzahl[std::max(0, spielerzahl() - 1)] * w.stufe[int(stufe)].anzahl);
    }
    int punkte(int i) const { return sp[i].punkte * w.auf.held[int(sp[i].held)] / 100; }
    int ladezeit(int i) const;    // Ticks bis zum aufgeladenen Schlag
    float wolkenWucht() const;     // in den Wolken viele Gegner, aber Treffer, die man auch mal wegsteckt
    int abwehrZeit(int i) const;  // Wartezeit von Kuppel, Bombe oder Netz
    float schutzRadius(int i) const;
    float schildHaelt(int i) const;  // so viel schluckt Runas Schild auf dieser Stufe
    float wurfRadius(int i) const;
    float sturzRadius(int i) const;
    bool hammerWelle(int i) const;
    void hochwerfen(int g, V2 von);
    V2 wurfZiel(int i) const;     // wo Bombe oder Netz gerade landen würden
    float pfahlRadius(int i) const;
    int pfahlArt(int i) const { return sp[size_t(i)].wahl; }  // das baut Tamo als Nächstes
    void staerken(int i, int dauer, float mal);
    void schlagPfahl(int k, int von);  // löst die Welle aus. von -1: das Totem schlägt von selbst, schwächer
    int lastBei(int i) const;          // was er gerade hochheben kann, -1 = nichts
    V2 lastZiel(int i) const;         // hier landet es, wenn er jetzt loslässt
    V2 zielOrt(int i) const;          // wo sein anvisiertes Ziel ist: der Gegner oder der wunde Punkt des Bosses
    bool zielpunkt(int nr, V2& ort) const;  // alle gerade offenen wunden Punkte des Bosses, nr = 0, 1, … Zum Anvisieren und Werfen
    float wurfWeite(int i) const;     // so weit reicht der Ring mit dem, was er gerade in der Hand hat
    bool trifftDort(V2 o, float r) const;   // steht dort etwas, das man treffen kann?
    bool ringAn(int i) const { return sp[i].zielt > WURF_TIPP && sp[i].z == SZ::Frei; }  // sein Zielring ist zu sehen
    bool ringComputer(int i, float koennen, V2 wohin, Eingabe& e) const;  // Computerfreund schiebt seinen Ring dorthin und lässt los
    int armeFrei(int i) const;         // Klapper: so viele Arme hat er noch am Körper
    float lockt(int i) const;          // so weit lockt sein Knochenhaufen, 0 = gar nicht
    int totemNah(int i) const;         // sein Totem, das ein Trommelschlag erreicht, -1 = keins
    float totemRadius(const Pfahl& q) const { return pfahlRadius(q.besitzer) * (q.riese ? w.k.totem_gross * (kann(q.besitzer, Kann::Weiter) ? 1.25f : 1.f) : 1.f); }
    float rettzeit(int i) const;  // Ticks, bis dieser Held allein eine Blase öffnet
    float zielEile() const;       // 1: wie immer, größer: der Boss drängt eine Gruppe
    float blaseDick(int i) const;  // Schwer und Hardcore: Mit jedem Mal im selben Kampf wird sie dicker, 1: wie immer
    int rettbar(int i) const { return sp[i].z == SZ::Blase ? -1 : blaseBei(i); }  // Blase in Reichweite, sonst -1
    bool ruhig() const { return gegnerzahl() == 0; }
    // Die Waffe nimmt man aus der Rüstkammer mit, im Level steht sie fest. Tamo wechselt seine Totems jederzeit, im Dorf probiert jeder alles aus,
    // und in der Arena darf man nach jedem Boss umrüsten
    bool waffenRuhe() const { return imDorf() || (ruhig() && (!level || (plan.arena && kampf < 0))); }  // hier darf jeder so oft tauschen, wie er will
    bool waffeFrei(int i) const {
        const auto& p = sp[size_t(i)];
        return p.held == Held::Schnitzer ? p.z != SZ::Blase : p.z == SZ::Frei && waffenRuhe();
    }
    bool tausche(int i, int wahl);  // aus der Pause heraus, einmal je Level
    bool beimKarren(V2 p) const {  // kommt man dort hin, ohne sich zu weit zu entfernen? Ohne Karren immer
        V2 d = p - karren.pos;
        return !karren.da || (std::max(d.x, -d.x) < KARREN_X && std::max(d.z, -d.z) < KARREN_Z);
    }
    bool gerade(V2 a, V2 b, bool ohneNass = false) const;
    V2 trocken(V2 von, V2 nach, bool& geht, bool ohneNass = false) const;  // ohneNass: auch nicht durchs Wasser zwischen den Inseln  // wie wegZu, aber nie durch den Treibsand
    V2 wegZu(V2 von, V2 nach) const;  // dorthin, notfalls das nächste Zwischenziel um die Ecke
    bool fremd(V2 von, V2 nach) const;  // von hier kommt man nicht zu Fuß dorthin
    const Ding* fehlender() const;    // am Ende des Wegs: der nächste Bewohner, der noch fehlt
    bool gegnerBei(V2 p, float weit, bool sichtbar = false) const;  // steht da jemand, der kämpfen will?
    bool bossKampf() const { return boss.art != BA::Keiner && boss.z != BZ::Befreit; }
    const BossWerte& bossWerte() const { return w.boss[int(boss.art) - 1]; }
    int ansagezeit(int grund) const;  // mit Schwierigkeit und Glühwürmchen
    bool ist(int i, Held h, int richtung) const { return sp[i].held == h && sp[i].gelernt && sp[i].wahl == richtung; }
    float lauftempo(const Gegner& g) const;  // mit Schwierigkeit, Frost und Trommel
    bool hatPaar(int i) const;               // Socke: gibt es die andere noch?

    bool darfKugel(int i) const;  // Computer lassen den Menschen den Vortritt
    int berge() const;            // Staubberge, die noch stehen
    int baelle(BS s) const;
    V2 ballRichtung(int i, V2 r) const;  // dorthin rollt er, wenn man ihn in Richtung r schlägt
    bool spieltMit(const Ding& d) const;
    bool katapultHier(const Ding& d) const;  // steht auf dem laufenden Kampfplatz
    V2 katapultZiel(const Ding& d) const;    // dorthin flöge der Stein jetzt
    int rammwagen() const;
    float katapultR(const Ding& d) const { return d.hilfT > 0 ? RIESEN_R : STEIN_R; }
    float fahrtHoehe() const;
    bool fahrtStamm() const;
    int fahrtDauer() const;  // so lange dauert der laufende Sprung
    int fahrtHops() const { return stufe == Stufe::Leicht ? 56 : 44; }  // Takte in der Luft. Auf Leicht ein großer Satz
    int apfelHaengt() const { constexpr int H[STUFEN] = {40, 26, 18, 12}; return H[int(stufe)]; }  // so lange hängt der Tennisapfel vor dem Helden
    float fahrtTempo(int runde) const;
    V2 fahrtSitz(int i) const;
    Eingabe fahrtComputer(int i, float koennen) const;
    V2 rittInsel(int k) const;
    V2 rittZiel(int i) const;
    Eingabe rittComputer(int i, float koennen) const;
    const Ding* krakeDing() const;
    bool imMoor(V2 p, float rand) const;
    V2 armPunkt(const KrakeArm& a, V2 p, float ab) const;
    int armBei(V2 p) const;  // Arm, an dem man hier ziehen kann
    bool krakeComputer(int i, float koennen, Eingabe& e) const;
    Eingabe buschComputer(int i, float koennen) const;
    int kroneSprung() const;  // so lange kündigt sich ein Hüpfer an
    int kroneRast() const;
    int kroneTraegt() const;  // wer sie auf dem Kopf hat, sonst -1
    int kroneFreund(int i) const;
    bool kroneComputer(int i, float koennen, Eingabe& e) const;
    bool tauLaeuft() const;
    void wankTest() { boss.wankRuhe = 0, boss.wanken = 0, bossZustand(BZ::Laeuft), bossWanken(1); }  // nur für Tests
    bool hatTasche(int i) const { return taschen && sp[i].aktiv && (!sp[i].computer || computerTaschen); }
    bool taschenGehen(int i) const;  // jetzt darf dieser Held in den Rucksack greifen
    bool versteckt(int i) const;     // steht im Nebel, Gegner sehen ihn nicht
    bool itemGeben(int i, It it);
    int itemLos(int i);
    void itemFuerAlle();  // jeder bekommt eines
    void bossTest() {  // nur für Tests und Prüfbilder: zur nächsten Runde
        if (hatZiel()) bossKo();
        bossTreffer(boss.leben);
    }
    void pjTest(int runde) { spiel.runde = runde, haltepunkt = runde - 1; }  // nur für Tests und Prüfbilder
    void golemPruef(V2 o) { golem.kugel = {}, golemKugel(0, ge[size_t(boss.teil[0])].pos + o); }  // nur für Tests: Golem 0 legt eine Kugel dorthin
    void wuestePruef(int was, int i = 0) { was == 0 ? skorpionKippt(i) : was == 1 ? tpRumst(0, 3) : tpStrecke(); }  // nur für Tests
    void glutPruef(int was, int i = 0) { was == 0 ? murmelTeilt(i, {1, 0}) : was == 1 ? lrRumst(i) : lrStrecke(); }  // nur für Tests
    void eilen();                           // R macht Karren, Loren, Teppich und Ponys schneller
    float eilig() const { return 1 + .35f * spiel.eile; }
    bool bossSchild() const, starkSchild(const Gegner& g) const;  // gerade prallt alles ab
    // Boss mit Ziel, ziel.cpp
    const ZielPlan* zielHier() const { return boss.art == BA::Keiner ? nullptr : boss.art == BA::DreiWinde ? wiPlan() : boss.art == BA::Nimbus ? niPlan() : zielPlan(boss.art, plan.arena ? ZM::Leicht : ZM::Voll); }
    bool hatZiel() const { return zielHier(); }
    ZM zielArt() const { return !hatZiel() ? ZM::Aus : plan.arena ? ZM::Leicht : ZM::Voll; }
    bool zielFest() const { return hatZiel() && !boss.panzer.offen; }  // gerade gilt: erst die Aufgabe, dann das K.O.
    int bossRunden() const, zielStuecke() const, zielFertig() const, koZeit() const;
    int astHerzen() const { return 5 + spielerzahl() / 2 + (stufe >= Stufe::Schwer) - (stufe == Stufe::Leicht); }  // Baumriese: so viele Schläge hält ein Ast
    ZS aufgabe() const;                    // was gerade zu tun ist. Keine: Er liegt, rappelt sich auf oder hat gar kein Ziel
    bool panzerDa() const;                 // Schläge prallen ab
    bool zielTeil(int i) const;            // dieser Körper gehört zur Aufgabe und lässt sich hauen
    // Bosse mit eigenem Ablauf zeigen dieselben Zeichen, eigen.cpp
    bool eigenerBoss() const, eigenPanzer() const, eigenOffen(ZielOrt& o) const;
    int eigenStuecke() const, eigenFertig() const, eigenRatlos() const;
    std::vector<ZielOrt> eigenOrte() const;
    void eigenZiele(std::vector<V2>& v) const, eigenKling(int i, int held, Ha art, V2 richtung);
    bool klStein(int i) const;  // Edelstein am Mantel des Klunkerkönigs
    bool stkHieb(int i, int held, V2 richtung), stkRest(int i) const;        // Staubkristalle. Rest: hat nur noch die halben Herzen
    void stkBereit(), stkZiel();
    std::vector<ZielOrt> zielOrte() const; // die Dinge der Aufgabe: Pfeil, Leuchten, Computerfreunde
    bool zielComputer(int i, float koennen, Eingabe& e) const, zielLaesst(int i) const;  // Laesst: Computerfreunde lassen dem Menschen den Vortritt
    void zielNeu() { zielRunde(); }                                          // ebenso: die Runde von vorn
    void bossKoTest() { bossKo(); }
    void windeTest(int k) { panzerAb(k == 0 ? ZS::Windsack : k == 1 ? ZS::Kissen : ZS::Band, ge[size_t(boss.teil[size_t(k)])].pos, 0); }  // nur für Tests: dieser Wind schläft ein
    void imFeldTest(V2& p) { imFeld(p, .5f); }
    void schlagTest(int i, int schaden) { schadeGegner(i, schaden, {0, -1}, 0, 0, Ha::Neben); }
    void kickTest(int i, V2 richtung) { kick(i, richtung, 0, 0); }
    void zielTest() { panzerAb(aufgabe(), ge[size_t(boss.vorn())].pos, -1); }  // nur für Tests und Prüfbilder: ein Stück weiter
    void bossTest(int angriff) { bossZiel(), bossAnsage(angriff, w.br.gross); }  // nur für Tests und Prüfbilder
    V2 tauPlatz(int k) const;
    int tauFrei(int i) const;
    int tauAlle() const;
    bool tauComputer(int i, float koennen, Eingabe& e) const;
    V2 brueckePlatz(int k) const;
    int brueckeFrei(V2 p) const;  // Umriss, der als nächster dran ist
    bool brueckeSteht(int nr) const;
    int brueckeWurfziel(int i, int& an) const;
    bool brueckeComputer(int i, float koennen, Eingabe& e) const;
    V2 lichtSchale(int k) const;
    float lichtWand(int nr) const;
    int lichtTraegt() const;
    int lichtFreund(int i) const;
    V2 lichtPlatz() const;
    int lichtSchutz() const;
    bool lichtComputer(int i, float koennen, Eingabe& e) const;
    void lichtTest(float kraft) { licht.kraft = kraft; }  // nur für Tests und Prüfbilder
    float rollMauer(int nr) const;
    int rollZelle(V2 p) const;  // Feld im Schnee, -1: außerhalb
    float rollTempo() const;
    bool rollComputer(int i, float koennen, Eingabe& e) const;
    void rollTest(float r, V2 v = {}) { roll.r = r, roll.v = v; }  // nur für Tests und Prüfbilder
    int schlachtSeite(V2 p) const { return p.z > schlacht.mitte; }
    int schlachtStreift(V2 o, int seite, int wer, bool gross, SB& art) const;
    int schlachtBahn(V2 von, V2 blick, int wer, bool gross, SB& art, V2& nach) const;
    V2 schlachtOrt(SB art, int nr) const;
    bool schlachtComputer(int i, float koennen, Eingabe& e) const;
    V2 glockenOrt(int k) const;  // Platte
    V2 fussTor(bool ihres) const;
    float fussMuede() const;
    int wuSoll() const;               // so viele Glühwürmchen braucht eine Laterne
    int wuZeit() const;               // in Takten, 0: keine Eile
    int wuSchweif(int wer) const;     // so viele folgen ihm
    bool wuComputer(int i, float koennen, Eingabe& e) const;
    float skTeil(int i, float ab = .05f, int* welches = nullptr) const;  // Sekunden bis zum nächsten Teil, das ihn träfe, -1: keines. Näher als ab zählt nicht
    float skDreht(const SkDing& d) const;  // Winkel eines Lochs, 0: ganz oben
    V2 skTeilOrt(const SkDing& d) const;   // von oben gesehen, von der Mitte der Kugel aus
    V2 skSteht(int i) const;
    int skNoetig() const;
    float skRuhe() const;         // so weit ist es oben flach
    static float skGross(int n);  // Radius für so viele Spieler
    float skTief(int i) const;    // so weit unten steht er: 0 oben, 1 an der Kante
    float skWild(float x) const;  // 0 am Anfang, 1 ganz am Ende: So viel schneller und wilder rollt sie dort
    float skKante() const;            // Steinkugel: ganz unten, hier fällt man bald
    float skHoehe(V2 o) const;
    bool skComputer(int i, float koennen, Eingabe& e) const;
    V2 krOrt(int k) const;            // Vier Lichter
    bool krLaeuft() const;
    bool krHilft() const;             // der nächste richtige glimmt vor
    int krZeit() const;               // so lange wartet er auf den nächsten Ton, 0: ohne Ende
    bool krComputer(int i, float koennen, Eingabe& e) const;
    float ogTaste(int k) const;       // Riesenorgel: Mitte dieser Taste
    int ogAuf(V2 p) const;
    bool ogLaeuft() const;
    V2 ogOrt(const OgNote& k, float& hoch) const;
    bool ogComputer(int i, float koennen, Eingabe& e) const;
    bool hofLaeuft() const;           // Unser Hof
    int hofTraegt(int i) const;       // welche Kiste er trägt
    int hofKisteBei(int i) const;
    int hofPlatzBei(V2 p) const;
    int hofPasst(int platz, HT art) const;
    float hofBauRest() const;         // davon noch übrig, 1 bis 0
    int hofBauzeit() const;           // Takte, bis die Welle spätestens kommt
    bool hofComputer(int i, float koennen, Eingabe& e) const;
    bool abLaeuft() const;            // Die Riesenarmbrust
    int abSpann() const;              // so viele Takte bis zur vollen Kraft
    V2 abPlatz(int i) const;          // hier steht der Held
    V2 abOrt(V2 o) const;             // vom Platz in die Welt
    int abSchloesser() const;
    V2 abSchloss(int k) const;        // auf dem Platz
    float abDreh(int i) const;        // dorthin zeigt seine Armbrust
    bool abComputer(int i, float koennen, Eingabe& e) const;
    bool suLaeuft() const;            // Suppe kochen
    V2 suRegal(int art) const;        // hier steht die Zutat gerade
    int suRegalBei(int i) const;      // welche er jetzt nehmen könnte, sonst -1
    int suBodenBei(int i) const;
    int suFehlt(int art) const;       // so oft muss sie noch hinein
    bool suTrifft(int i) const;       // würde A das Getragene jetzt in den Kessel werfen?
    int suHiebe() const;              // so viel wird am Ende gerührt
    int suZeit() const;
    bool suHilft(int i) const;        // jemand fasst beim Kürbis mit an
    float suTempo(int i) const;
    bool suComputer(int i, float koennen, Eingabe& e) const;
    bool teLaeuft() const;            // Teller fangen
    V2 teStapel() const;
    int teWach() const;               // so viele spielen gerade wirklich mit
    bool teComputer(int i, float koennen, Eingabe& e) const;
    bool ritterComputer(int i, float koennen, Eingabe& e) const, leuchterComputer(int i, Eingabe& e) const;
    int leuchterNah(V2 p) const, ritterWahl() const;
    int leuchterUeber(V2 p) const;    // dieser Leuchter hängt über der Stelle, sonst -1
    bool leuchterReif(int k) const;   // der Ritter steht gerade darunter
    bool golemWach(int k) const, golemComputer(int i, float koennen, Eingabe& e) const;
    bool pjLaeuft() const;            // Ponyjagd
    int pjReiter() const;
    int pjSoll() const;               // so viele Hiebe, dann fliegt ein Stück Rüstung weg
    V2 pjRitter() const;              // wo er gerade reitet, auf dem Platz
    V2 pjOrt(const PjDing& d) const { return feldMitte() + V2{jagd.x + d.pos.x - jagd.fahrt, d.pos.z}; }
    bool pjReicht(int i) const;       // haut er jetzt zu, trifft er
    int pjAnsage() const;             // so viele Takte ist die Bahn rot, bevor das Fass kommt
    bool pjRot(float z) const { return jagd.wirft >= 0 && std::fabs(z - jagd.spur) < PJ_SPUR; }
    Eingabe pjComputer(int i, float koennen) const;
    bool gwLaeuft() const;            // Staubgeschwader
    V2 gwHeu(int k) const;            // vom Wehrgang aus
    bool gwComputer(int i, float koennen, Eingabe& e) const;
    bool loLaeuft() const;            // Kobolde im Loch
    V2 loOrt(int k) const;
    int loZeit() const;
    void loHieb(int k, int wer);      // wer haut auf Loch k
    bool loComputer(int i, float koennen, Eingabe& e) const;
    bool mbLaeuft() const;            // Mauerball
    bool gaLaeuft() const;            // Nachts im Heckengarten
    char gaFeld(int x, int z) const;  // # Hecke, . Weg, G Laube, B Glocke
    V2 gaOrt(int k) const;            // Mitte des Feldes z * GA_X + x
    int gaZelle(V2 p) const;
    int gaDarf() const;               // so oft darf man allein erwischt werden, 0: egal
    bool gaSieht(V2 a, V2 b) const;   // keine Hecke dazwischen
    void gaWeite(int hin, std::array<int, GA_ZELLEN>& weit, bool geist) const;
    void gaRand(V2& p, float r) const;
    void gaRunde(bool weiter);
    bool gaComputer(int i, float koennen, Eingabe& e) const;
    int mbSteine() const;             // die noch stehen
    bool mbComputer(int i, float koennen, Eingabe& e) const;
    int dsZeit() const;               // Drehscheibe: Frist der Runde in Takten, 0: keine Eile
    int dsToene() const;              // so viele Töne hat diese Runde
    bool dsLaeuft() const;
    V2 dsTraegt(V2 p) const;          // so schnell nimmt der Boden hier mit
    bool dsComputer(int i, float koennen, Eingabe& e) const;
    bool fussComputer(int i, float koennen, Eingabe& e) const;
    V2 grosseGlocke() const { return feldMitte() + V2{0, GS_GLOCKE - feldHalb().z}; }  // die große Glocke im Eis
    float glockenQuote() const;
    bool glockenComputer(int i, float koennen, Eingabe& e) const;
    bool schaleFrei(const Ding& d) const;
    bool yetiComputer(int i, float koennen, Eingabe& e) const;
    bool meisterComputer(int i, float koennen, Eingabe& e) const;
    int turmHoch() const;  // Wichte, die noch übereinander stehen
    V2 buschSitz(int i) const;
    V2 buschEule(int nr) const;
    int buschLuft() const;
    bool zeitlupe() const;  // alle Gegner laufen mit einem Viertel Tempo
    void buschTest() { buschErwischt(buschEule(busch.wo)); }  // nur für Prüfbilder
    bool aufEis(V2 p) const;
    float schlTempo(int runde) const;
    float schlSitz(int i) const;  // so weit vor oder hinter der Mitte fährt er von selbst
    Eingabe schlComputer(int i, float koennen) const;
    float schlStamm(int i) const;
    void schlTest(float um) { schlitten.abstand = um, schlitten.mehr = 0; }  // nur für Tests und Prüfbilder
    bool seilFrei(const Ding& d) const;      // jetzt ziehen!
    int fallensteller() const;               // Anklopfer: Dieser Held hat das Stolperseil gespannt, sonst -1
    float turmKugel() const { return !zielFest() || !boss.phase ? 0 : std::array{.95f, 1.1f, 1.2f, 1.25f}[size_t(stufe)]; }  // so groß muss die Schneekugel sein, damit er umfällt

private:
    // Superkräfte, kraft.cpp
    void kraftTakt();
    void kraftGeben(int i, Kr k, int zeit, bool geliehen);
    void kraftWeg(int i);
    void kugelLegen(Kr k, V2 wo, bool alle);
    void stampf(int i);
    void trampeln(int i);
    void sternBeruehrt(int i);
    void paradeStarten();
    void bergeStellen();
    bool paradeAblauf();  // wahr: die Welle läuft noch
    void riesenKnochling(int i, int ziel);
    // Bälle, ball.cpp
    int ballLegen(BS s, V2 pos);
    void ballTakt(int i);
    void ballGetroffen(int i, V2 richtung, float stoss, int held, Ha art);
    void dickPlatzt(int i);
    void einlochen(int i, int k);
    void goldTrifft(int i, int k);
    void bossAufgabe(float um);
    void spielStarten(SA a);
    void spielEnde();
    bool spielAblauf();  // wahr: es läuft noch
    bool billard();
    bool tennis();
    void apfelWurf(int i);
    void apfelTakt(int i);
    void apfelZurueck(int i, int held);
    void tennisHeld(int i, Eingabe& e, bool& neuA, bool& losA);
    void dingeFest(V2& p, float r, V2 will, float y = -1) const;  // y: Höhe eines Helden, Gegner haben keine
    void podestTakt();
    void itemWaehlen(int i, int um, bool selbst = false);
    void taschenTasten(int i, const Eingabe& e, const Eingabe& v);
    bool itemBenutzen(int i);
    void stinkwolke(V2 wo, int von);
    void helfertierTakt(), walTakt();
    bool walPfeifen(int i);
    int itemZahl(int i, int k) const { return k == WALPFEIFE ? pfeife : sp[size_t(i)].tasche[size_t(k)]; }
    void wurzelnKnoten();
    // Katapult, katapult.cpp
    void steinLos(V2 von, V2 nach, int dauer, float r, int wer);
    bool katapultHeld(int i, Eingabe& e, bool& neuA, bool& neuB, bool& neuS);
    bool steinTun(int i, int k);
    V2 steinTraf;           // hier traf zuletzt ein Stein
    int steinWann = -999;
    void fahrtStarten();
    void fahrtHeld(int i, const Eingabe& e, bool huepft);
    void fahrtRumst();
    bool talfahrt();
    bool deckung(int i, int ziel, float weit);
    bool goldZurueck(Geschoss& s);
    void rittStarten();
    void rittHeld(int i, const Eingabe& e);
    void rittLandet(int i);
    int rittFlucht(V2 von, float hoechstens);
    void koboldRitt(RittKobold& k);
    void chefRitt();
    bool rittSpiel();
    V2 rittRand(V2 p, float rand) const;
    void krakeStarten();
    void buschStarten();
    void buschHeld(int i, const Eingabe& e, bool neuA);
    void buschErwischt(V2 wer);
    void krakeGibtFrei(Ding& d);
    bool krakeHeld(int i, const Eingabe& e);
    void krakeWurf(int i);
    void krakeHappen(int wer, bool rein);
    void krakeTinte();
    void armLos(int nr, bool greift);
    void armTakt(int nr);
    bool krakeSpiel();
    bool buschSpiel();
    void moorRand(V2& p, float r) const;
    void bachRand(V2& p, float r) const;
    void kroneTakt();
    void kroneJagd();
    void kroneFaellt(V2 wo);
    void kroneHeim(), kroneLos();
    void koenigSpuckt(), koenigEins();
    void bossSitzt(int dauer);  // nach einem Angriff, der ihn sonst umwirft: Mit Ziel verschnauft er nur kurz
    void kroneWurf(int i);
    // schnee.cpp
    void schneeTakt(int i);
    void plumps(int i, int k);
    void robbe(int i, int ziel);
    void robbeRutscht(int i);
    bool wicht(int i, int ziel, float weit);
    bool wichtGetroffen(int i, V2 richtung, float stoss, int held, Ha art, int schaden);
    void lichtBauen();
    void lichtStarten();
    void lichtRand(V2& p, float r) const;
    void lichtGruppe();
    void lichtAus();
    void lichtFaellt();
    void lichtStoss(int i);
    void lichtPust(int i);
    void lichtHeld(int i, Eingabe& e, bool neuA, bool neuS);
    void lichtWind();
    void lichtGegner();
    bool lichtSpiel();
    // rollen.cpp
    void rollBauen();
    void rollNeu(V2 wo, float r);
    void rollStarten();
    bool rollHeld(int i, const Eingabe& e, bool neuA, bool& neuR, bool& neuY);
    void rollPhysik();
    void rollSchluckt(int g);
    void rollRand(V2& p, float r) const;
    void rollGruppe();
    void rollGegner();
    bool rollSpiel();
    // schlacht.cpp
    void schlachtBauen();
    void schlachtStarten();
    void schlachtAbschnitt();
    bool schlachtHeld(int i, Eingabe& e, bool neuA);
    void schlachtWurf(int wer, bool gross);
    void schlachtFrei(int i, int wer);
    void schlachtTrifft(const Schneewurf& s, SB art, int nr);
    void schlachtLandet(Schneewurf& s);
    void schlachtBurgen();
    void schlachtScheiben();
    void schlachtGruppe();
    void schlachtSpiegel();
    void schlachtRand(V2& p, float r) const;
    bool schlachtSpiel();
    // wuermchen.cpp
    void wuStarten();
    void wuNeu(bool rand);
    void wuFang(int i, Wurm& q);
    void wuFrei(int wer);
    void wuKlaps(int k, int wer);
    void wuHelden();
    void wuSchwarm();
    void wuFalter();
    bool wuSpiel();
    // steinkugel.cpp
    void skStarten();
    void skHeld(int i, const Eingabe& e, bool huepft);
    void skFaellt(int i);
    bool skSpiel();
    // kristalle.cpp
    void krStarten();
    void krFolge();
    void krZeigen(int ruhe_);
    void krSchlag(int i);
    bool krHeld(int i, bool neuA);
    bool krSpiel();
    // orgel.cpp
    void ogStarten();
    void ogTeil();
    void ogTrifft(OgNote& k, int i, int zweiter);
    void ogEingabe(int i, Eingabe& e) const;
    bool ogSpiel();
    // hof.cpp
    void hofStarten();
    void hofRunde();
    bool hofHeld(int i, bool neuA, bool neuY);
    bool hofGlocke(int i), hofWirkt(int platz);
    void hofTrifft(HofBolzen& b);
    bool hofGast(int i, float weit);
    void hofFang(Gegner& g);
    bool hofSpiel();
    // armbrust.cpp
    void abStarten();
    void abTeil();
    void abHeld(int i, Eingabe& e);
    void abFaellt(AbMann& m, int wer, V2 d);
    int abKnall(V2 o, float weit, int wer);
    bool abTurmTrifft(AbBolzen& b);
    bool abSpiel();
    // suppe.cpp
    void suStarten();
    void suRunde();
    bool suHeld(int i, bool neuA, bool neuY, bool winkt);
    int suFreund(int i) const;  // dieser Freund steht in Blickrichtung und hat die Hände frei, sonst -1
    void suHinein(int art, int wer, V2 von, bool beute = false);
    void suSpuckt(int art);
    bool suSpiel();
    void suRand(V2& p, float r) const;
    // teller.cpp
    void teStarten();
    void teRunde();
    void teWirft();
    void teLandet(TeWurf& q);
    bool teSpiel();
    void teRand(V2& p, float r) const;
    // ponyjagd.cpp
    void pjStarten();
    void pjLegen();
    void pjHeld(int i, const Eingabe& e, bool neuA, bool neuB);
    void pjDinge(float vorher);
    void pjTrifft(int i);
    bool pjSpiel();
    // geschwader.cpp
    void gwStarten();
    void gwRunde();
    V2 gwPlatz(const GwFlieger& f) const;  // von der Mitte der Formation aus
    bool gwTrifft(GwBolzen& b);
    void gwWeg(GwFlieger& f, int wer);
    void gwHeld(int i, Eingabe& e);
    bool gwSpiel();
    // loecher.cpp
    void loStarten();
    void loRunde();
    void loRand(V2& p, float r) const;
    bool loSpiel();
    // mauerball.cpp
    void mbStarten();
    // garten.cpp
    void gaStarten();
    void gaNoten();
    void gaHeim(GaGeist& g, int wer);
    void gaWirr(GaGeist& g, int wer);
    bool gaErwischt(int i);
    int gaZiel(const GaGeist& g);
    void gaGeist(GaGeist& g);
    bool gaSpiel();
    void mbRunde();
    void mbNeu();
    void mbStein(MbStein& s, MbKugel& k);
    void mbKugelTakt(MbKugel& k);
    void mbRand(V2& p, float r) const;
    bool mbSpiel();
    // scheibe.cpp
    void dsStarten();
    void dsLichter();
    void dsDreht();
    void dsFaesser();
    void dsKaputt(Rollfass& f, int wer);
    void dsRand(V2& p, float r) const;
    bool dsSpiel();
    // fussball.cpp
    void fussStarten();
    void fussAnstoss();
    void fussTritt(V2 r, float kraft, float hoch, int wer, bool feuer);
    void fussPurzelt(int i, V2 r, int dauer);
    void fussHelden();
    void fussHeld(int i, Eingabe& e, bool& neuA, bool& losA);
    void fussKicker();
    bool fussBall();
    bool fussSpiel();
    // glocken.cpp
    void glockenStarten();
    void glockenStrophe();
    void glockenSchlag(int i);
    void glockenTon(Klangnote& k, int wer, bool genau);
    bool glockenSpiel();
    // ritter.cpp
    void ritterStarten();
    void ritterKopfAb();
    void ritterTakt();
    bool ritterTreffer(int i, int held, V2 richtung, Ha art, float& f);
    bool knochenritter();
    void leuchterStarten(), leuchterWeg(), leuchterTakt();
    bool leuchterHieb(int i, int held, V2 richtung), leuchterZug(int i), leuchterPose(), ritterKopfHieb(int i, int held, V2 richtung, Ha art);
    // golem.cpp
    void einsiedlerStarten(), einsiedlerTakt(), esBereit(), esWeg(), esAnker();
    bool einsiedler(), esHieb(int i, int held, V2 richtung);
    void dracheStarten(), dracheTakt(), dracheTreffer(int i, float& f), drFelsen(bool sofort), drTuch(), drTuchTakt();
    void drFaesser();
    bool dracheAngriff(), drTuchHeld(int i, const Eingabe& e);
    void koenigStarten(), koenigTakt(), koenigTreffer(int i, float& f), stkWaechst(), stkErinnert(), stkSturm(), stkSturmTakt();
    bool koenigAngriff(), koenigHeld(int i, const Eingabe& e), stkHuepft(int klein), stkSchiesst(int klein), stkDreht();
    void dfStarten(), dfFaellt(int i, bool kostet = true), dfSchlag(int i, float weit), dfNiest(bool gewollt);
    bool dfSpiel(), dfHeld(int i, const Eingabe& e, bool neuA, bool neuX);
    void golemStarten(), golemTakt(), golemKugel(int k, V2 bis), golemFaellt(int k, int held), golemKo();
    int golemStock(int k) const;
    bool kanonengolems();
    // yeti.cpp
    void yetiStarten();
    void yetiTakt();
    void yetiPustet();
    void yetiWolken();
    bool yetiRege(int i) const;
    void yetiJagt();
    void schaleAn(int k);
    bool yetiRollt();
    bool brummelyeti();
    void meisterStarten();
    void meisterTakt();
    bool meisterAngriff();
    bool kettenkarl(int a);
    bool hammerhans(int a);
    bool bumerangBert(int a);
    bool schwertsturm();
    void bumerangWirft(int k, int wen, float seite, int ansage);
    // turm.cpp
    bool wichtelturm();
    void turmTeilen();
    void turmTakt();
    bool turmZug(int nr);
    V2 turmPlatz() const;
    void turmLohn(V2 wo, int wer);
    void schlStarten();
    void schlHeld(int i, const Eingabe& e, bool huepft);
    void schlRaus(int i, float vor);
    void schlSatz(int i, float hoch);
    bool schlSpiel();
    void tauStarten();
    void tauRuck(int i);
    bool tauHeld(int i, const Eingabe& e, bool neuA);
    void tauSpiel();
    void brueckeBauen();
    void brueckeStarten();
    void brueckeLiegt(int k, int wer);
    bool brueckeHeld(int i, const Eingabe& e);
    bool brueckeWurf(int i);
    void brueckeStein(const Stein& s);
    bool brueckeSpiel();
    void katapultTakt();
    bool katapultSpiel();
    int wagenLos(int stock, float z, float schnell);
    void wagenTakt(int i);
    void wagenStein(int i, bool gross, int wer);
    void wagenBricht(int i, int wer);
    void wagenGetroffen(int i, int schaden, int held, Ha art);
    void puppenTakt();
    void dorfTakt();
    void melde(EA a, V2 p, float w = 0, El el = El::Kein, V2 nach = {}) { ereignisse.push_back({a, p, w, el, nach}); }
    void spieler(int i, const Eingabe& e);
    void angriffStarten(int i, V2 weg), knappDaneben(int i, bool traf, float weit);
    float ruhigerSchlag(int i, int schaden);
    void koerperTrennen();
    void gegner(int i);
    void schadeGegner(int g, int schaden, V2 richtung, float stoss, int vonSpieler, Ha art, El el = El::Kein);
    float kombi(int g, int von, Ha art, El el);
    void kombiMelden(int g, Ko k, int vorbereitet, int von);
    void betaeube(int g, int dauer);
    void einfrieren(int g, int von);
    void element(int g, El el, int von);
    void knall(V2 pos, float r, int schaden, El el, float stoss, int von);
    void heile(int i, int um, int von);
    void gutschrift(int i, int punkte) {
        if (i >= 0) sp[i].punkte += punkte;
    }
    void anvisieren(int i, const Eingabe& e, bool neuF, bool neuN);
    void kraftschlag(int i);
    void stoss(int i);
    void sprung(int i, V2 weg);
    void befreie(int i, int retter);
    int blaseBei(int i) const;
    void werfen(int i);
    void netzWirft(V2 pos, int von);
    void wuerfeUndFallen();
    void aufstieg();
    void auswahlStarten(), dritterSchlag(int i), meisterschlag(int i), nachSpezial(int i, V2 ort), wegeTakt(), dornen(int i, int angreifer);
    void auswahl(const std::array<Eingabe, MAX_SPIELER>& ein);
    void ruhe();
    void schadeSpieler(int i, int schaden, V2 von, int angreifer);
    void schiesse(GA a, V2 pos, V2 v, int ttl, int schaden, int besitzer, int durch, El el = El::Kein,
                  bool voll = false);
    int zielFuer(V2 pos, V2 blick, float weit, float kegel, bool haufen = true) const;
    void welleStarten(int n), schuebePlanen(), schuebeAus(std::vector<Art> wer, std::vector<Art> grosse, int nr, bool erste), schlussStark(), schubTakt(), scharWeiter(int n), lueckenSuchen(), sperrTakt();
    std::vector<Art> schar(int n, float mal);  // so viele von jeder Art, gemischt
    int laeuftHerein(Art a, int seite, V2 ort, bool gross = false), seiteWaehlen(int nicht), lueckeVorn() const;
    bool laeuftEin(int i);
    void geschosseUndZonen();
    void ablauf();
    void unterwegs();
    void zusammen();
    void holen(int i, V2 nach);
    void dingeTakt();
    void oeffne(int d);
    void zuende(int d);
    const Ding* offenesLoch();
    // Klapper
    void armWerfen(int i, bool voll);
    bool armFliegt(Geschoss& s);
    void armGreift(Geschoss& s, int g);
    void kegelStarten(int i, V2 weg, bool kurz);
    bool darfGraben(int i) const;
    bool kannGraben(int i) const;
    void schildTraegt(int i, float schaden);
    void schildTakt(int i);
    void kraftlaufStarten(int i, V2 weg), kraftlaufen(int i, const Eingabe& e);
    void eingraben(int i, V2 weg);
    void graben(int i, const Eingabe& e);
    void grabStoss(int i, float r, float schaden, float wucht);
    void kegeln(int i, const Eingabe& e, bool schluss);
    void haufen(int i, bool halten);
    bool klapperFaellt(int i);
    // Tamos Pfähle
    void setzePfahl(int i, float weit = 1.5f, bool riese = false);
    void pfaehleTreffen(V2 m, float r, int von, V2 blick = {}, float kegel = -2);
    void trommeln(int i);
    void riesentotem(int i);
    void pfaehleTakt();
    // boss.cpp
    Gefahr* gefahr(GF form, V2 pos, V2 nach, float r, float breit, int ansage, int dauer, int schaden, int von);
    void gefahrenTakt();
    void baeumeTakt();
    void lege(V2 pos, bool saft = false, Fund fund = Fund::Nichts, It item = It::Herztrank);
    void springen(int i);
    void luftsprint(int i, V2 weg);
    bool huepfkopf(int i);
    void inDerLuft(int i, const Eingabe& e, bool neuA, bool neuH);
    void sprungschlag(int i);
    void hebeAuf(int i, int k);
    void lastFaellt(int i);
    void lastHeld(int i, Eingabe& e, bool& neuA, bool neuY, bool weicht);
    bool zielen(int i, Eingabe& e, bool neu, bool haelt, bool weicht);
    void ringSchieben(int i, Eingabe& e, float weit), itemZielen(int i, Eingabe& e, bool weicht);
    V2 wurfZieht(V2 o) const;
    bool ersterZiel(int i, float weit);
    void lastTakt();
    // fallen.cpp
    void steinBricht(Ding& d, V2 wo, int wer), fallenTakt();
    void bruchTakt();
    void bruchTreffer(int d, int von);
    void bossStarten(BA a);
    void bossTakt();
    void bossZustand(BZ z, int dauer = 0);
    void bossTreffer(int schaden);
    void bossWanken(float um);
    void bossAnsage(int angriff, int grund);
    int kennenlernen() const;  // so oft kommt jeder Bossangriff anfangs extra langsam
    void bossWeg();
    int bossZieht(bool nah);  // nächster Angriff
    int teil(V2 pos, float dick);
    int bossZiel();
    int zugleich() const { return std::max(1, spielerzahl() - 1); }  // so viele Helden trifft ein Angriff zugleich
    bool panzerAb(ZS was, V2 ort, int wer), panzerHaelt(int i, int held, Ha art, V2 richtung), zielVorKo();
    void zielPrallt(V2 ort, int held, V2 richtung, bool ding), bossKo(), bossRappelt(), zielTakt(), zielRunde(), zielBereit(), scharRein();
    int zielAngriff();
    float zielWucht() const, zielLeben() const, zielLeben(int gruppe) const;
    int zielGruppe() const;
    bool schuettelbaum();
    bool schleimkoenig();
    void koenigTeilen();
    bool koenigHuepft(int nr, int t, V2 ziel, float weit, int ansage);
    // Schleime und Karren
    void schleim(int i, int ziel, float weit);
    void karrenTakt();
    void bueschelTakt();
    void kuchenZurueck(Gegner& g);
    // Flüsterwald
    void waldTakt();
    void weck(int i);
    void fahnenTakt();
    bool kobold(int i, float tempo);
    // Staubbande
    bool gesehen(const Gegner& g, int wer) const;
    bool darfAngreifen() const;
    void geschafft(int g, int held);
    bool bandeLaeuft(int i, int ziel, float weit);
    bool bandeSagtAn(int i);
    bool bandeGetroffen(int i, V2 richtung, float stoss, int held, Ha art, int schaden);
    void kick(int i, V2 richtung, float stoss, int held);
    void puff(int i);
    bool sockeFaellt(int i, int held);
    // Muschelbucht
    void flutTakt();
    void plBauen(), plStarten(), plPlatsch(int i);
    bool plSpiel(), plHeld(int i), plKante(int i);
    void flStarten(), flStrecke(), flRumst(FlDing& d), flKrabben(), flRand(V2& p, float r) const;
    bool flSpiel();
    void sgStarten(), sgRunde(), sgAblegen(int i, bool wirft), sgRand(V2& p, float r) const;
    bool sgSpiel(), sgHeld(int i, bool neuA, bool neuY, bool winkt);
    void taStarten(), taRunde(), taFaellt(int i), taAtmet(int i, float wie, int freund), taHeld(int i, const Eingabe& e, bool neuA, bool neuStoss);
    bool taSpiel();
    void spStarten(), spRunde(), spRand(V2& p, float r) const;
    bool spSpiel(), spHeld(int i, bool neuY, bool winkt);
    void lfStarten(), lfRunde(), lfRand(V2& p, float r) const;
    bool lfSpiel(), lfHeld(int i, Eingabe& e, bool neuA, bool neuY, bool neuB);
    void wlStarten(), wlWelle(), wlRand(V2& p, float r) const;
    bool wlSpiel(), wlHeld(int i, Eingabe& e, bool neuA);
    void sfStarten(), sfStrecke(), sfLeck(V2 o), sfRand(V2& p, float r) const;
    bool sfSpiel(), sfHeld(int i, Eingabe& e, bool neuA, bool neuY, bool neuB);
    void sfFeuer(int i, int post);
    // Glutberg
    void schlotTakt(), schlotPufft(Schlot& s, bool hoerbar);
    void murmel(int i, int ziel, float weit), murmelTeilt(int i, V2 richtung);
    void kaefer(int i, int ziel, float weit), kaeferKalt(int i, int benommen);
    void fuStarten(), fuStrecke(), fuHeiss(int i, bool spalte), fuSchlag(int i), fuRand(V2& p, float r) const;
    bool fuSpiel(), fuHeld(int i);
    void hopsen(int i, V2 nach, int dauer);     // im Bogen, nur wenn ihn wirklich etwas wirft
    void auftauchen(int i, V2 nach, bool sinkt);  // sonst: weg und blinkend wieder da
    bool hopsHeld(int i);
    void eiStarten(), eiRunde(), eiZurueck(int k), eiWirft(int i), eiHeld(int i, bool neuA, bool neuY), eiRand(V2& p, float r) const;
    bool eiSpiel(), eiBruecke() const;
    void eiFlug();
    void frStarten(), frRunde(), frSpurWeg(int i), frHeiss(int i, EA warum), frSchliessen(int i, bool aufStein), frPusten(int i, bool neu), frGeister(), frPlan(int i), frRand(V2& p, float r) const;
    bool frSpiel();
    void fwStarten(), fwWelle(), fwSalve(), fwKnallt(V2 o, float r, int wer, int kette, bool gold), fwHeld(int i, const Eingabe& e, bool neuA, bool neuX);
    void juStarten(), juPunkte(int wer, int n, V2 o, float hoch), juRieseTreffer(int wer, int n), juMuster(), juKrugWeg(JuKrug& q), juBricht(JuKrug& q, int wer), juKruege();
    void juHeld(int i, const Eingabe& e, bool neuA), juWirft(int i, bool gross), juSahne(JuWicht& q, int wer, V2 r), juTorten(), juPeng(size_t k, int wer), juBallons();
    bool juSpiel(), juEnde(), juTreffer(int g, int wer), juHuepft(int i, const Eingabe& e, bool neuH, bool neuA);
    int juArt(int nr);
    void klTakt(), klWirft(int i);  // klunker.cpp
    void klSteine(), meisterMatt(int dauer), hhHelm();
    bool klHieb(int i, int held, V2 richtung);
    bool klunker(int a);
    bool fwSpiel(), zgSpiel();
    void zgStarten(), zgRunde(), zgKopfAb(), zgGibt(int f, int wer), zgWirft(int i, int k), zgHeld(int i, const Eingabe& e, bool neuA, bool neuY, bool neuH);
    void huStarten(), huRunde(), huZug();
    void keStarten(), keWelle(), keTrifft(int m, V2 v, int wer), sxStarten(), sxRunde(), sxAntwort(int i);
    bool keSpiel(), keHeld(int i, const Eingabe& e, bool neu, bool los), sxSpiel(), sxHeld(int i, bool neuA, bool neuY);
    void wurfTakt(int k), wurfWirft(int k);
    bool wurfHeld(int i, const Eingabe& e, bool neuY, bool neuH);
    bool huSpiel(), huHeld(int i, bool neu);
    friend struct Pruefer;  // nur für Tests
    void trugStarten(), trugTakt(), trugAlle(), trugPlatzt(int i), oasenStarten(), oasenTakt();
    void loewe(int i, int ziel, float weit), loeweSagtAn(int i), loeweRaus(int i, int von), loeweWirft(V2 nach);
    bool loewePlatz(int i, V2& o), loeweGetroffen(int i, int held, Ha art);
    void fassWeg(), fassFort(Knallfass& f), fassRein(V2 von, V2 nach, bool funke), fassKnall(Knallfass& f, V2 o, int wer, bool weh);  // knallfass.cpp
    bool fassPlatz(V2 ziel, V2& o);
    FassTreffer fassTakt(V2 ziel, float r);
    void ruedigerStarten(), ruMelonen(), ruedigerTakt(), ruedigerTreffer(int i, float& f);  // ruediger.cpp
    V2 ruMelonenOrt(int k) const;
    bool ruFrisst(int ding, int wer, V2 o), ruedigerAngriff();
    void ruSchluckt(int wer);
    void rkStarten(), rkTakt(), rkKinder(), rkGeschuettelt(), rkFest(), rkKinderLos(), korbTakt(int k);  // rassel.cpp
    int rkZieht(), rkOpfer();
    bool rkAngriff(), rkHeld(int i, const Eingabe& e, bool neuY);
    void mumie(int i, int ziel, float weit), mumieSagtAn(int i), mumienTakt();  // pyramide.cpp
    void teichTakt(), wippeTakt(int k), kroko(int i, int ziel, float weit), krokoSagtAn(int i), krokoTakt();  // moor.cpp
    bool teichHeld(int i), krokoHeld(int i, const Eingabe& e, bool neuY);
    void gmStarten(), gmLegt(int i, bool faellt), gmKlemmt(int i), gmSchnapp(bool bricht), gmTakt(), gmLauert(), gmDreht(V2 zu, float wie), gmTreffer(float& f);  // grossmaul.cpp
    bool gmHeld(int i, const Eingabe& e, bool neuY), gmAngriff(), zpHeld(int i, const Eingabe& e), zpSpiel();
    void zpStarten(), zpRunde(), zpSchleim(int i);  // zaehne.cpp
    void klangTakt(), klingt(int k, int held), schwarm(int i, int ziel, float weit);  // hoehle.cpp
    bool klangTreffer(int i, int held);
    void pilzTakt(), riesenTakt(int k), schnecke(int i, int ziel, float weit);  // pilze.cpp
    bool riesenHeld(int i, const Eingabe& e, bool neuH);
    void gkStarten(), gkRunde(), gkWirft(Gluehkind& k, float nach, bool bett);  // gluehkinder.cpp
    bool gkHeld(int i, const Eingabe& e, bool neu), gkSpiel();
    void buStarten(), buAbschnitt(), buWeg(int x, int y, int held), buFaellt();  // buddeln.cpp
    bool buHeld(int i, const Eingabe& e, bool neuA, bool neuB), buSpiel();
    bool echoErsatz(int i) const;
    void echoWuerfeln(int k), echoTakt(int k), echoDrueckt(int k, int s, int held);  // quaken.cpp
    bool echoHeld(int i, bool neuY), kroeteTreffer(int i, int held, V2 richtung, Ha art), bsTreffer(int i, int schaden, V2 richtung, int held, Ha art), bsSpiel();
    void kroete(int i, int ziel, float weit), kroeteSagtAn(int i), kroeteRollt(int i), bsStarten(), bsRunde(), bsKroete(int i, int ziel, float weit), bsSprung(int i);
    int bsNeu(int groesse);
    void fmStarten(), fmRunde(), fmFliege(int art);  // froschmaul.cpp
    void gleisTakt(), gleisZeigt(int k), frachtTakt(int k), frRaus(V2 wohin), maulwurf(int i, int ziel, float weit), maulwurfSagtAn(int i), karreKippt(int i);  // grube.cpp
    bool hebelHeld(int i, bool neuY), frachtHeld(int i, const Eingabe& e, bool neuY, bool neuB), maulwurfTreffer(int i, int held, V2 richtung, Ha art);
    void schafTakt(), herdeTakt(), einschlaefern(int e, int dauer), traumTreffer(int i, float& f), stachelTakt(), deckeTakt(int k);  // schaefchen.cpp
    void igel(int i, int ziel, float weit), igelSagtAn(int i), igelRollt(int i), igelNackt(int i);
    void spinne(int i, int ziel, float weit), spinnePlumpst(int i, int held);  // wolke.cpp
    bool spinneTreffer(int i, int held, Ha art);
    void kugelblitz(int i, int ziel, float weit);  // donner.cpp
    void hagelritter(int i, int ziel, float weit), ritterKnackt(int i, int held), turmTrifft(int t, int held);  // hagel.cpp
    void kornTakt(Geschoss& s), kornZurueck(Geschoss& s, int held), kornWerfen(V2 von, V2 nach, int schaden, float mal = 1);
    bool ritterTrifft(int i, int held, Ha art);
    void papierdrache(int i, int ziel, float weit), drachenLos(int i, bool platsch), vzSchiesst(int i), vzDrache(), vzSchuesse(), vzFeindeTakt(), vzDa(), vzStoss(int i, V2 von, int schaden);  // vogelzug.cpp
    bool drachenTrifft(int i, int held, Ha art);
    void windeStarten(), windeTakt(), kissenTakt(), wiWirft(int i), wiBereit(), wiPunkte(std::vector<V2>& v) const;  // winde.cpp
    void nimbusStarten(), nimbusTakt(), niBereit(), schattenTakt(), schattenHolt(int k), niPunkte(std::vector<V2>& v) const;  // nimbus.cpp
    bool nimbusAngriff(), niHieb(int g, int held, V2 richtung);
    int niWahl(), niZiel(const NiSchatten& q) const;
    std::vector<ZielOrt> niOrte() const;
    bool windeAngriff(), wiHieb(int i, int held, V2 richtung);
    int wiWahl(), wiStueck(int k) const;
    V2 wiHeim(int k) const, wiKissenOrt(int k) const;
    ZS wiAufgabe() const;
    std::vector<ZielOrt> wiOrte() const;
    bool kugelblitzTreffer(int i, V2 richtung, float stoss, int held, Ha art);
    bool igelTreffer(int i, int held, Ha art), deckeHeld(int i, const Eingabe& e);
    void psStarten(), psRunde(), psErwischt(int i, float x);  // pst.cpp
    void chorStarten(), chorTeil(), chorSchlag(int i), chorEingabe(int i, Eingabe& e) const;  // chor.cpp
    bool chorSpiel();
    bool psHeld(int i, const Eingabe& e), psSpiel();
    void dnStarten(), dnRunde();  // dorfnot.cpp
    bool dnSpiel();
    void grStarten(), grTakt(), grLoslassen(), grSteckenBleiben(int moos), grTreffer(float& f);  // granit.cpp
    bool grAngriff(), grHeld(int i, const Eingabe& e, bool neuA, bool neuH);
    void btStarten(), btTakt(), btKlingt(int k, int held), btTreffer(float& f), btBohrtFest(int k), btFaehrt(int schaden);  // berta.cpp
    bool btAngriff(), btGlockeTreffer(int i, int held);
    void stapfTakt(), kzStarten(), kzTakt(), kzHinein(), kzZiehen(), kzFussFrei(), kzTreffer(int i, int schaden, float& f);  // haus.cpp
    bool kzAngriff(), kzHeld(int i, const Eingabe& e);
    void irrWuerfeln(size_t k), irrTakt(), knoten(int i, int ziel, float weit), knotenSagtAn(int i), knotenTakt();  // nebel.cpp
    KnLeib* knLeib(int g);
    void nbStarten(), nbRunde(), nebelgeist(int i, int ziel, float weit), nebelSagtAn(int i);
    int nbGeist(V2 o, bool gross);
    V2 nbDunkel(int nr);
    bool nbSpiel(), nbHeld(int i, Eingabe& e, bool neuA, bool neuS, bool neuY);
    bool fmHeld(int i, const Eingabe& e, bool neuA), fmSpiel();
    bool mumieHeld(int i, const Eingabe& e);
    bool zweiHeld(int i, const Eingabe& e), sturmHeld(int i, const Eingabe& e);  // sturm.cpp
    void zweiTakt(), sturmTakt(), laeuferTakt();
    void sandTakt(), sandFaengt(int i, int k), skorpion(int i, int ziel, float weit), skorpionKippt(int i), skorpionSagtAn(int i);  // wueste.cpp
    bool sandHeld(int i), skorpionGetroffen(int i, float stoss, int held, Ha art);
    void tpStarten(), tpStrecke(), tpMehr(float ab, float bis), tpRumst(float wo, float vy);
    bool tpSpiel(), tpHeld(int i, bool neuA, bool neuB);
    void lrStarten(), lrStrecke(), lrMehr(float ab, float bis, bool nurSteine), lrRumst(int i, int art = LR_FELS), lrRand(V2& p, float r) const;
    bool lrSpiel(), lrHeld(int i, const Eingabe& e, bool neuA, bool neuH);
    void krabbe(int i, int ziel, float weit), krabbeSchnappt(int i), krabbeLos(int i, int held), buddler(int i, int ziel, float weit), buddlerRaus(int i, int benommen);
    bool krabbeHaelt(int i);
    // Burgtor und Baumriese
    void neuerVersuch();
    bool hart() const { return stufe == Stufe::Hardcore; }
    void torHeil();
    void torTakt();
    void torSchaden(int n);
    bool torLaeufer(int i, float tempo, float weit);
    bool anklopfer();
    bool baumriese();
    void wurzel(int i);
    int wurzelLos(V2 pos, int jagt, int quelle);
    void wurzelnWeg();
    void losreissen(int i, int freund);
};

// Von diesem Spieler, füllt aber keine Sterne: Spezialattacken, Fallen, Folgeschäden
inline int still(int i) { return i < 0 ? -1 : -2 - i; }
float punkt(V2 a, V2 b);
uint32_t pruefsumme(const Welt& w, uint32_t h = 2166136261u);  // Orte, Leben und Zufall bis aufs letzte Bit: läuft es anderswo genauso?
constexpr float DT = 1.f / TAKT;
inline int wer(int von) { return von <= -2 ? -2 - von : von; }
constexpr int RICHTUNGEN = 3;
inline El elementVon(const Spieler& p) { return p.held == Held::Magier && p.gelernt ? El(p.wahl + 1) : El::Kein; }
// Computerspieler für Tests, Messung und als Mitspieler. koennen: 0 schwach … 1 stark
Eingabe computerspieler(const Welt& w, int i, float koennen);
Eingabe dorfspieler(const Welt& w, int i);  // Computer im Dorf: bleibt bei den anderen und spielt den Ball zurück
// Auszeichnung am Ende, jeder bekommt eine andere: 0 Beschützer, 1 Retter, 2 Heiler, 3 Staubwirbel, 4 Kombis,
// 5 Bomben und Netze, 6 Unverwüstlich, 7 Teamheld
std::array<int, MAX_SPIELER> auszeichnungen(const Welt& w);
}  // namespace sim
