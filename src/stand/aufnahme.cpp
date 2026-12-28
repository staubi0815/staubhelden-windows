#include "aufnahme.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <exception>
#include <sstream>
using namespace sim;
namespace aufnahme {
// Aufbau der Datei: ein paar Zeilen Text bis „daten", danach Bytes:
//   0nnnnnnn        so viele Takte mit den gleichen Eingaben, 0: Zahl folgt
//   100iibwz        Spieler ii hat neue Knöpfe (b), Stick (w), rechten Stick (z)
//   ab 0xA0         alles andere, siehe unten
enum { SUMME = 0xA0, COMPUTER, ENGEL, HELFER, VORHER, TAUSCH, PAUSE, SMILEY, ENDE };
static const char* const KOPF = "staubhelden-aufnahme 1";
static uint32_t knoepfe(const Eingabe& e) {
    uint32_t n = uint32_t(e.kreuz + 1) << 12;
    int k = 0;
    for (bool b : {e.angriff, e.abwehr, e.spezial, e.sprung, e.fix, e.naechster, e.renn, e.hilf, e.hoch, e.ok, e.item, e.stick}) n |= uint32_t(b) << k++;
    return n;
}
static void knoepfe(Eingabe& e, uint32_t n) {
    int k = 0;
    for (bool* b : {&e.angriff, &e.abwehr, &e.spezial, &e.sprung, &e.fix, &e.naechster, &e.renn, &e.hilf, &e.hoch, &e.ok, &e.item, &e.stick}) *b = n >> k++ & 1;
    e.kreuz = int(n >> 12 & 7) - 1;
}
static int stufe(float x) { return int(std::lround(std::clamp(x == x ? x : 0.f, -1.f, 1.f) * 127)); }
static bool selb(V2 a, V2 b) { return a.x == b.x && a.z == b.z; }
static bool selb(const Eingabe& a, const Eingabe& b) { return knoepfe(a) == knoepfe(b) && selb(a.weg, b.weg) && selb(a.ziel, b.ziel); }
void glatt(Eingabe& e, const Eingabe& davor) {
    const auto achse = [](float& x, float alt) {
        int n = stufe(x);
        const int war = stufe(alt);
        if (std::abs(n) <= 3) n = 0;
        else if (std::abs(n - war) == 1 && std::abs(n) < 127) n = war;
        x = float(n) / 127;
    };
    achse(e.weg.x, davor.weg.x), achse(e.weg.z, davor.weg.z), achse(e.ziel.x, davor.ziel.x), achse(e.ziel.z, davor.ziel.z);
}
std::string uhrzeit() {
    const time_t t = time(nullptr);
    char z[40] = "unbekannt";
    if (const tm* q = localtime(&t)) strftime(z, sizeof z, "%Y-%m-%d %H:%M", q);
    return z;
}
void aufstellen(Welt& w, const Werte& werte, const LevelPlan& plan, const Start& s) {
    std::array<int, 4> h;
    for (size_t i = 0; i < 4; i++) h[i] = s.wer[i].held;
    w.starteLevel(werte, plan, Stufe(s.stufe), h, s.saat);
    if (s.arena) {
        w.arenaAb(s.arenaPlatz);
        if (s.arenaPlatz > 0 || s.arenaLeben) w.leben = s.arenaLeben;  // 0 heißt beim Weiterspielen wirklich: keiner mehr übrig
    }
    for (int i = 0; i < 4; i++) {
        const auto& m = s.wer[size_t(i)];
        auto& p = w.sp[size_t(i)];
        p.computer = m.computer;
        if (m.held < 0) continue;
        p.engel = m.engel, p.gold = m.gold, p.waffen = m.waffen;
        if (m.waffe >= 0) p.gelernt = true, p.wahl = m.waffe;
        if (s.arena && m.pfad[0] + m.pfad[1] + m.pfad[2] > 0 && m.pfad[0] + m.pfad[1] + m.pfad[2] == w.pfadWelle - w.zyklus) w.pfadSetzen(i, m.pfad);  // beim Weiterspielen gilt, was dieser Held sich ausgesucht hat
    }
    w.lerne(s.lernt);  // auch die Computerfreunde
    w.taschen = s.taschen, w.neuland = s.neuland;
    w.lohn = s.lohn, w.pfeife = s.lohn && plan.nummer != "W-6";  // Nimbus kann sich nicht selbst helfen
    for (size_t i = 0; i < 4 && s.taschen; i++)
        if (s.wer[i].held >= 0) w.sp[i].tasche = s.wer[i].tasche, w.sp[i].item = s.wer[i].item, w.sp[i].mit = s.wer[i].mit;
    w.edel = s.edel;
    for (int i = 0; i < 4 && s.edel; i++)
        if (s.wer[size_t(i)].held >= 0) w.steineTragen(i, s.wer[size_t(i)].steine);
    if (s.platz >= 0) w.nurSpielen(s.platz, true);
}
std::string spielVon(const LevelPlan& plan, int platz) {
    if (platz < 0 || platz >= int(plan.kampf.size())) return "";
    const auto& k = plan.kampf[size_t(platz)];
    return k.spiel != SA::Keins ? spielName(k.spiel) : k.boss != BA::Keiner ? BOSS_NAMEN[size_t(k.boss) - 1] : "";
}
// ---------- Dateien ----------
static std::string lies(const std::string& p) {
    std::string t;
    if (FILE* f = fopen(p.c_str(), "rb")) {
        char z[4096];
        for (size_t n; (n = fread(z, 1, sizeof z, f)) > 0;) t.append(z, n);
        fclose(f);
    }
    return t;
}
static int nummer(const char* name) { return name[0] == 'a' && strstr(name, ".auf") ? atoi(name + 1) : 0; }  // a00012-4-1.auf
static int platzMachen(const std::string& ordner) {  // die ältesten weg, zurück kommt die nächste Nummer
    std::vector<std::pair<int, std::string>> da;
    if (DIR* d = opendir(ordner.c_str())) {
        while (const dirent* e = readdir(d))
            if (const int n = nummer(e->d_name)) da.push_back({n, e->d_name});
        closedir(d);
    }
    std::sort(da.begin(), da.end());
    const int naechste = da.empty() ? 1 : da.back().first + 1;
    for (size_t n = 0; n + DATEIEN <= da.size(); n++) remove((ordner + da[n].second).c_str());
    return naechste;
}
static std::string liste(const auto& a) {
    std::string t;
    for (auto n : a) t += " " + std::to_string(n);
    return t;
}
// ---------- Schreiben ----------
void Schreiber::zahl(uint32_t n) {
    for (; n > 127; n >>= 7) byte(int(n & 127) | 128);
    byte(int(n));
}
void Schreiber::vier(uint32_t n) {
    for (int k = 0; k < 4; k++) byte(int(n >> (8 * k) & 255));
}
void Schreiber::warten() {
    if (!gleich) return;
    if (gleich < 128) byte(int(gleich));
    else byte(0), zahl(gleich);
    gleich = 0;
}
void Schreiber::eingabe(const Eingabe& e, const Eingabe* davor) {
    if (!davor || knoepfe(e) != knoepfe(*davor)) byte(int(knoepfe(e) & 255)), byte(int(knoepfe(e) >> 8));
    if (!davor || !selb(e.weg, davor->weg)) byte(stufe(e.weg.x)), byte(stufe(e.weg.z));
    if (!davor || !selb(e.ziel, davor->ziel)) byte(stufe(e.ziel.x)), byte(stufe(e.ziel.z));
}
void Schreiber::merke(const Welt& w) {
    computer = engel = 0, helfer = w.helfer, versuche = w.versuche;
    for (size_t i = 0; i < 4; i++) computer |= w.sp[i].computer << i, engel |= w.sp[i].engel << i, vorher[i] = w.sp[i].vorher;
}
void Schreiber::beginne(const std::string& ordner, const Start& s, const Welt& w) {
    if (an) ende(E_ABBRUCH, w);
    *this = {};
    char z[160];
    snprintf(z, sizeof z, "a%05d-%s.auf", platzMachen(ordner), s.level.c_str());
    pfad = ordner + z;
    puffer.reserve(1 << 16);
    puffer += std::string(KOPF) + "\nfassung " + s.fassung + "\nzeit " + s.zeit + "\nlevel " + s.level;
    snprintf(z, sizeof z, "\nstufe %d\nplatz %d\nsaat %u\nlernt %d\narena %d %d %d\nmit %d %d %d %d\nfreund %g\n", s.stufe, s.platz, unsigned(s.saat), s.lernt, s.arena, s.arenaPlatz, s.arenaLeben, s.taschen, s.neuland, s.edel, s.lohn,
             double(s.freund));
    puffer += z;
    for (size_t i = 0; i < 4; i++)
        if (const auto& m = s.wer[i]; m.held >= 0)
            puffer += "held " + std::to_string(i) + liste(std::array{m.held, int(m.computer), int(m.engel), m.gold, m.waffen, m.waffe, m.item}) + liste(m.pfad) + liste(m.tasche) + liste(m.mit) + liste(m.steine) + "\ngeraet " + std::to_string(i) + " " + std::to_string(m.geraet) + "\n";
    puffer += "daten\n";
    an = true;
    byte(SUMME), vier(pruefsumme(w));
    for (int k = 0; k < 16; k++) byte(0);
    merke(w), sichere();
}
void Schreiber::vor(const Welt& w, const std::array<Eingabe, 4>& in) {
    if (!an) return;
    // Was zwischen zwei Takten von außen kam, fällt am Unterschied auf: Schlafende, Schutzengel, Hilfe, Tasten nach einer Pause
    int c = 0, g = 0;
    for (size_t i = 0; i < 4; i++) c |= w.sp[i].computer << i, g |= w.sp[i].engel << i;
    if (c != computer) warten(), byte(COMPUTER), byte(c);
    if (g != engel) warten(), byte(ENGEL), byte(g);
    if (w.helfer != helfer) warten(), byte(HELFER), byte(w.helfer);
    for (size_t i = 0; i < 4; i++)
        if (w.sp[i].aktiv && !selb(w.sp[i].vorher, vorher[i])) warten(), byte(VORHER), byte(int(i)), eingabe(w.sp[i].vorher, nullptr);
    for (size_t i = 0; i < 4; i++) {
        if (c >> i & 1 || !w.sp[i].aktiv || selb(in[i], letzte[i])) continue;  // was der Computer drückt, rechnet er beim Nachspielen selbst aus
        warten();
        byte(0x80 | int(i) << 3 | (knoepfe(in[i]) != knoepfe(letzte[i])) << 2 | !selb(in[i].weg, letzte[i].weg) << 1 | !selb(in[i].ziel, letzte[i].ziel));
        eingabe(in[i], &letzte[i]);
        letzte[i] = in[i];
    }
}
void Schreiber::nach(const Welt& w) {
    if (!an) return;
    gleich++, takte++;
    if (takte % SUMME_ALLE == 0) {
        warten(), byte(SUMME), vier(pruefsumme(w));
        for (auto& p : w.sp)
            for (float x : {p.pos.x, p.pos.z}) {
                const int n = p.aktiv ? int(std::clamp(x * 32, -32000.f, 32000.f)) : 0;
                byte(n), byte(n >> 8);
            }
    }
    const bool neustart = w.versuche != versuche;
    merke(w);
    // Auf die Karte nur, wenn es keiner merkt: zwischen zwei Kämpfen oder wenn ohnehin alles von vorn beginnt
    if (neustart || (w.kampf < 0 && takte - zuletzt >= SCHREIBEN_ALLE)) sichere();
    if (groesse() > GROESSTE) ende(E_ZU_LANG, w);
}
void Schreiber::tausche(int spieler, int waffe) {
    if (an) warten(), byte(TAUSCH), byte(spieler), byte(waffe);
}
void Schreiber::steht(Steht warum, double jetzt) {
    if (!an || warum == grund) return;
    if (grund != S_LAEUFT) warten(), byte(PAUSE), byte(grund), zahl(uint32_t(std::clamp((jetzt - seit) * 10, 0., 1e8)));
    if (warum != S_LAEUFT) sichere();
    grund = warum, seit = jetzt;
}
void Schreiber::smiley(int platz, const std::array<int, 4>& wahl) {
    if (!an) return;
    warten(), byte(SMILEY), byte(platz);
    for (int n : wahl) byte(n);
}
void Schreiber::ende(Ende wie, const Welt& w) {
    if (!an) return;
    warten(), byte(ENDE), byte(wie), vier(pruefsumme(w)), sichere();
    an = false;
    if (takte < 10 * TAKT) remove(pfad.c_str());  // gleich wieder hinaus: lohnt nicht
}
void Schreiber::sichere() {
    warten();
    if (FILE* f = fopen(pfad.c_str(), "ab")) {
        if (fwrite(puffer.data(), 1, puffer.size(), f) != puffer.size()) an = false;  // Karte voll: ohne weiter
        if (fclose(f)) an = false;
    } else
        an = false;
    geschrieben += puffer.size(), puffer.clear(), zuletzt = takte;
}
bool gefragt(const std::string& ordner, const std::string& fassung, const std::string& spiel) {
    const std::string t = lies(ordner + "gefragt.txt");
    return t.rfind(fassung + "\n", 0) == 0 && t.find("\n" + spiel + "\n") != std::string::npos;
}
void merkeGefragt(const std::string& ordner, const std::string& fassung, const std::string& spiel) {
    std::string t = lies(ordner + "gefragt.txt");
    if (t.rfind(fassung + "\n", 0) != 0) t = fassung + "\n";
    t += spiel + "\n";
    if (FILE* f = fopen((ordner + "gefragt.txt").c_str(), "wb")) fwrite(t.data(), 1, t.size(), f), fclose(f);
}
// ---------- Nachspielen ----------
struct Leser {
    const std::string& t;
    size_t o = 0;
    bool da(size_t n = 1) const { return o + n <= t.size(); }
    int byte() { return da() ? uint8_t(t[o++]) : 0; }
    float achse() { return float(int8_t(byte())) / 127; }
    uint32_t vier() {
        uint32_t n = 0;
        for (int k = 0; k < 4; k++) n |= uint32_t(byte()) << (8 * k);
        return n;
    }
    uint32_t zahl() {
        uint32_t n = 0;
        for (int k = 0; k < 35 && da(); k += 7) {
            const int b = byte();
            n |= uint32_t(b & 127) << k;
            if (b < 128) break;
        }
        return n;
    }
    void eingabe(Eingabe& e, bool b, bool w, bool z) {
        if (b) {
            const int n = byte();
            knoepfe(e, uint32_t(n | byte() << 8));
        }
        if (w) e.weg.x = achse(), e.weg.z = achse();
        if (z) e.ziel.x = achse(), e.ziel.z = achse();
    }
};
static bool kopf(Leser& l, Start& s) {
    size_t zeile = 0;
    while (l.o < l.t.size()) {
        const size_t bis = l.t.find('\n', l.o);
        if (bis == std::string::npos) return false;
        std::istringstream z(l.t.substr(l.o, bis - l.o));
        l.o = bis + 1;
        std::string was;
        z >> was;
        if (!zeile++ && z.str() != KOPF) return false;
        if (was == "daten") return true;
        if (was == "fassung") z >> s.fassung;
        if (was == "zeit") std::getline(z >> std::ws, s.zeit);
        if (was == "geraet")
            if (size_t i = 9; z >> i && i < 4) z >> s.wer[i].geraet;
        if (was == "level") z >> s.level;
        if (was == "stufe") z >> s.stufe;
        if (was == "platz") z >> s.platz;
        if (was == "saat") z >> s.saat;
        if (was == "lernt") z >> s.lernt;
        if (was == "arena") z >> s.arena >> s.arenaPlatz >> s.arenaLeben;
        if (was == "mit") z >> s.taschen >> s.neuland >> s.edel >> s.lohn;  // lohn erst seit 0.80, fehlt er, bleibt er aus
        if (was == "freund") z >> s.freund;
        if (was == "held") {
            size_t i = 9;
            z >> i;
            if (i > 3) return false;
            auto& m = s.wer[i];
            z >> m.held >> m.computer >> m.engel >> m.gold >> m.waffen >> m.waffe >> m.item;
            for (auto& n : m.pfad) z >> n;
            for (auto& n : m.tasche) z >> n;
            for (auto& n : m.mit) z >> n;
            for (auto& n : m.steine) z >> n;
            if (!z || m.held < 0 || m.held >= HELDEN) return false;
        }
    }
    return false;
}
static const char* const HELD[HELDEN] = {"Runa", "Pimm", "Finn", "Tamo", "Klapper"};
static const char* const GERAET[7] = {"", "halber Controller", "zwei Hälften", "großer Controller", "in der Hand", "Tastatur", "Gamepad"};
static const char* const LAUNE[4] = {"nichts gewählt", "lacht", "geht so", "traurig"};
static const char* const STUFEN_[4] = {"Leicht", "Mittel", "Schwer", "Hardcore"};
static const char* const ENDE_[4] = {"geschafft", "verloren", "abgebrochen", "zu lang geworden"};
static std::string jahre(const std::string& alter, size_t i, int held) {  // „Runa=6,Pimm=10": steht dieser Spieler dabei?
    std::stringstream s(alter);
    for (std::string t; std::getline(s, t, ',');) {
        while (!t.empty() && t[0] == ' ') t.erase(0, 1);
        const size_t g = t.find('=');
        if (g != std::string::npos && (t.substr(0, g) == HELD[held] || t.substr(0, g) == std::to_string(i + 1))) return ", " + t.substr(g + 1) + " Jahre";
    }
    return "";
}
static std::string wer(const Start& s, size_t i, const std::string& alter) {
    const auto& m = s.wer[i];
    std::string t = std::string(HELD[m.held]) + " (";
    if (m.computer) return t + "Computer)";
    t += std::string("Spieler ") + std::to_string(i + 1) + jahre(alter, i, m.held);
    if (m.geraet > 0 && m.geraet < 7) t += std::string(", ") + GERAET[m.geraet];
    return t + ")";
}
static std::string wo(const Start& s, const LevelPlan& p) {
    return (s.arena ? "Arena" : s.platz >= 0 ? "Minispiel " + spielVon(p, s.platz) : "Level " + s.level) + ", " + STUFEN_[std::clamp(s.stufe, 0, 3)];
}
std::string uebersicht(const std::string& ordner_, const Karte& level, const std::string& alter) {
    const std::string ordner = ordner_.empty() || ordner_.back() == '/' ? ordner_ : ordner_ + "/";
    std::vector<std::string> da;
    if (DIR* d = opendir(ordner.c_str())) {
        while (const dirent* e = readdir(d))
            if (nummer(e->d_name)) da.push_back(e->d_name);
        closedir(d);
    }
    std::sort(da.begin(), da.end(), [](auto& a, auto& b) { return nummer(a.c_str()) < nummer(b.c_str()); });
    std::string r;
    for (auto& n : da) {
        const std::string t = lies(ordner + n);
        Leser l{t};
        Start s;
        if (!kopf(l, s)) {
            r += n + ": beschädigt\n";
            continue;
        }
        LevelPlan p;
        try {
            p = level(s.level);
        } catch (const std::exception&) {
        }
        int takte = 0, ende = -1;
        std::string smileys;
        while (l.da() && ende < 0) {  // nur überfliegen
            const int b = l.byte();
            if (b < 128) takte += b ? b : int(l.zahl());
            else if (b < SUMME) l.o += size_t((b >> 2 & 1) + (b >> 1 & 1) + (b & 1)) * 2;
            else if (b == SUMME) l.o += 20;
            else if (b == VORHER) l.o += 7;
            else if (b == TAUSCH) l.o += 2;
            else if (b == PAUSE) l.o++, l.zahl();
            else if (b == SMILEY) {
                const int k = l.byte();
                smileys += "\n    " + spielVon(p, k) + ":";
                for (size_t i = 0; i < 4; i++)
                    if (const int w = l.byte(); w && s.wer[i].held >= 0) smileys += std::string(" ") + HELD[s.wer[i].held] + jahre(alter, i, s.wer[i].held) + " " + LAUNE[std::min(3, w)] + ";";
            } else if (b == ENDE)
                ende = l.byte();
            else
                l.o++;
        }
        char z[200];
        snprintf(z, sizeof z, "%s  %s  %s, %d:%02d min, %s, Fassung %s\n   ", n.c_str(), s.zeit.c_str(), wo(s, p).c_str(), takte / 3600, takte / 60 % 60, ende >= 0 && ende < 4 ? ENDE_[ende] : "mittendrin zu Ende", s.fassung.c_str());
        r += z;
        for (size_t i = 0; i < 4; i++)
            if (s.wer[i].held >= 0) r += " " + wer(s, i, alter);
        r += smileys + "\n";
    }
    return r.empty() ? "Keine Aufnahmen in " + ordner + "\n" : r;
}
// ---------- Auswertung je Kampfplatz ----------
constexpr int TASTEN = 7;
static const char* const TASTE[TASTEN] = {"A", "B", "X", "Y", "R", "Abwehr", "Item"};
static bool gedrueckt(const Eingabe& e, int k) {
    const bool b[TASTEN] = {e.angriff, e.hoch, e.spezial, e.sprung || e.hilf, e.renn, e.abwehr, e.item || e.stick};
    return b[k];
}
static void loslassen(Eingabe& e, int k) {
    if (k == 0) e.angriff = e.ok = false;
    if (k == 1) e.hoch = false;
    if (k == 2) e.spezial = false;
    if (k == 3) e.sprung = e.hilf = false;
    if (k == 4) e.renn = false;
    if (k == 5) e.abwehr = false;
    if (k == 6) e.item = e.stick = false;
}
// Tut dieser Druck etwas? Denselben Augenblick mit und ohne ihn weiterrechnen
static bool wirkt(const Welt& w, const std::array<Eingabe, 4>& in, size_t i, int k) {
    Welt a = w, b = w;
    auto ea = in, eb = in;
    loslassen(eb[i], k);
    for (int t = 0; t < 24; t++) {
        if (t == 8) loslassen(ea[i], k);  // nicht länger halten, als ein kurzer Tipp dauert
        a.tick(ea), b.tick(eb);
        if (a.ereignisse.size() != b.ereignisse.size() || pruefsumme(a) != pruefsumme(b)) return true;
    }
    return false;
}
struct JeSpieler {
    std::array<int, TASTEN> druck{}, leer{}, haemmert{};
    int blasen = 0, still = 0, stillMax = 0, irrt = 0, takte = 0;
};
struct Platz {
    int takte = 0, versuche = 0, betreten = 0;
    std::array<JeSpieler, 4> sp;
    std::array<int, 4> smiley{-1, -1, -1, -1};
};
static std::string sekunden(int t) { return std::to_string((t + TAKT / 2) / TAKT) + " s"; }
Ergebnis spiele(const std::string& inhalt, const Werte& werte, const Karte& level, const JeTakt& jeTakt, bool wirkung, const std::string& alter) {
    Ergebnis r;
    Leser l{inhalt};
    auto& s = r.start;
    if (!kopf(l, s) || s.level.empty()) return r.bericht = "Das ist keine Aufnahme, oder sie ist beschädigt.\n", r;
    LevelPlan plan;
    try {
        plan = level(s.level);
    } catch (const std::exception&) {
        return r.bericht = "Das Level " + s.level + " gibt es hier nicht.\n", r;
    }
    if (s.platz >= 0) plan.laenger(s.platz, s.stufe);
    Welt w;
    aufstellen(w, werte, plan, s);
    r.lesbar = true;
    std::array<Eingabe, 4> hand{};
    std::vector<Platz> pl(plan.kampf.size() + 1);  // der letzte: unterwegs
    struct Spur {
        std::array<int, TASTEN> leerAm{}, leerZahl{};
        int still = 0;
        std::vector<V2> weg;  // je halbe Sekunde ein Ort
        std::vector<int> punkte;
    };
    std::array<Spur, 4> spur;
    std::array<Eingabe, 4> davor{};
    std::string meldung;
    int kampfWar = -2, ende = -1;
    std::array<int, 6> stand{};  // Zehntelsekunden je Grund
    std::array<int, 6> oft{};
    const auto name = [&](int k) {
        const std::string n = spielVon(plan, k);
        return k < 0 ? std::string("Unterwegs") : "Kampfplatz " + std::to_string(k + 1) + (n.empty() ? "" : " (" + n + ")");
    };
    const auto takt = [&] {
        std::array<Eingabe, 4> in{};
        for (int i = 0; i < 4; i++) in[size_t(i)] = w.sp[size_t(i)].computer ? computerspieler(w, i, s.freund) : hand[size_t(i)];
        const int hier = w.kampf < 0 || w.kampf >= int(plan.kampf.size()) ? -1 : w.kampf;
        auto& p = hier < 0 ? pl.back() : pl[size_t(hier)];
        if (hier != kampfWar) p.betreten++, kampfWar = hier, spur = {};
        p.takte++;
        for (size_t i = 0; i < 4; i++) {
            if (!w.sp[i].aktiv || w.sp[i].computer) continue;
            auto& q = p.sp[i];
            auto& u = spur[i];
            q.takte++;
            bool tut = laenge(in[i].weg) > .3f;
            for (int k = 0; k < TASTEN; k++) {
                const bool nun = gedrueckt(in[i], k);
                tut |= nun;
                if (!nun || gedrueckt(davor[i], k)) continue;
                q.druck[size_t(k)]++;
                if (!wirkung || w.sp[i].z != SZ::Frei) continue;  // mitten im Schlag schon wieder zu drücken ist keine Ratlosigkeit
                if (wirkt(w, in, i, k)) {
                    u.leerZahl[size_t(k)] = 0;
                    continue;
                }
                q.leer[size_t(k)]++;
                auto& n = u.leerZahl[size_t(k)];
                n = !n || r.takte - u.leerAm[size_t(k)] > TAKT * 3 / 2 ? 1 : n + 1;
                if (n == 1) u.leerAm[size_t(k)] = r.takte;
                if (n == 3) q.haemmert[size_t(k)]++, n = 0;  // dreimal vergeblich in anderthalb Sekunden
            }
            u.still = tut ? 0 : u.still + 1;
            if (u.still == 3 * TAKT) q.still += 3 * TAKT;
            if (u.still > 3 * TAKT) q.still++;
            q.stillMax = std::max(q.stillMax, u.still >= 3 * TAKT ? u.still : 0);
            if (r.takte % 30 == 0) {  // viel gelaufen, nichts erreicht und nirgends hingekommen
                u.weg.push_back(w.sp[i].pos), u.punkte.push_back(w.sp[i].punkte);
                if (const size_t n = u.weg.size(); n > 20) {
                    float weit = 0;
                    for (size_t k = n - 20; k < n; k++) weit += laenge(u.weg[k] - u.weg[k - 1]);
                    if (weit > 18 && laenge(u.weg[n - 1] - u.weg[n - 21]) < 4 && u.punkte[n - 1] == u.punkte[n - 21]) q.irrt += 30;
                }
            }
        }
        davor = in;
        const int versuche = w.versuche;
        w.tick(in);
        r.takte++, p.versuche += w.versuche != versuche;
        for (auto& e : w.ereignisse)
            if (e.art == EA::Blase && e.wert >= 0 && e.wert < 4) p.sp[size_t(e.wert)].blasen++;
        if (jeTakt) jeTakt(w, r.takte);
    };
    char z[400];
    bool erste = true;
    while (l.da() && ende < 0) {
        const int b = l.byte();
        if (b < 128) {
            for (uint32_t n = b ? uint32_t(b) : l.zahl(); n > 0; n--) takt();
        } else if (b < SUMME) {
            if (!l.da(size_t((b >> 2 & 1) + (b >> 1 & 1) + (b & 1)) * 2)) break;
            l.eingabe(hand[size_t(b >> 3 & 3)], b & 4, b & 2, b & 1);
        } else if (b == SUMME) {
            if (!l.da(20)) break;
            const uint32_t soll = l.vier();
            std::array<V2, 4> ort;
            for (auto& o : ort)
                for (float* x : {&o.x, &o.z}) {
                    const int n = l.byte();
                    *x = float(int16_t(n | l.byte() << 8)) / 32;
                }
            r.summen++;
            if (soll != pruefsumme(w) && r.gleich) {
                r.gleich = false, r.abweichung = r.takte;
                snprintf(z, sizeof z, "WEICHT AB, irgendwo vor Takt %d (%s)%s\n", r.takte, sekunden(r.takte).c_str(), erste ? ": schon beim Aufbau. Andere Fassung, andere Levels oder Werte?" : "");
                meldung += z;
                for (size_t i = 0; i < 4 && !erste; i++)
                    if (w.sp[i].aktiv) snprintf(z, sizeof z, "  Spieler %d damals %.1f/%.1f, jetzt %.1f/%.1f\n", int(i) + 1, double(ort[i].x), double(ort[i].z), double(w.sp[i].pos.x), double(w.sp[i].pos.z)), meldung += z;
            }
            erste = false;
        } else if (b == COMPUTER || b == ENGEL) {
            const int n = l.byte();
            for (size_t i = 0; i < 4; i++) (b == COMPUTER ? w.sp[i].computer : w.sp[i].engel) = n >> i & 1;
        } else if (b == HELFER)
            w.helfer = l.byte();
        else if (b == VORHER) {
            const size_t i = size_t(l.byte() & 3);
            l.eingabe(w.sp[i].vorher, true, true, true);
        } else if (b == TAUSCH) {
            const int i = l.byte() & 3;
            w.tausche(i, l.byte());
        } else if (b == PAUSE) {
            const size_t g = size_t(std::min(5, l.byte()));
            stand[g] += int(l.zahl()), oft[g]++;
        } else if (b == SMILEY) {
            const int k = l.byte();
            for (size_t i = 0; i < 4; i++) {
                const int n = l.byte();
                if (k < int(plan.kampf.size())) pl[size_t(k)].smiley[i] = n;
            }
        } else if (b == ENDE) {
            ende = l.byte();
            if (l.vier() != pruefsumme(w) && r.gleich) r.gleich = false, r.abweichung = r.takte, meldung += "WEICHT AB, in den letzten Sekunden\n";
        } else {
            meldung += "Unbekannte Stelle in der Datei, ab da nicht mehr gelesen\n";
            break;
        }
    }
    r.schluss = pruefsumme(w);
    r.bericht = "Aufnahme vom " + s.zeit + ", Fassung " + s.fassung + ": " + wo(s, plan) + ", " + sekunden(r.takte) + ", " + (ende >= 0 && ende < 4 ? ENDE_[ende] : "mittendrin zu Ende (Konsole ausgemacht?)") + "\n ";
    for (size_t i = 0; i < 4; i++)
        if (s.wer[i].held >= 0) r.bericht += " " + wer(s, i, alter);
    r.bericht += "\n";
    r.bericht += r.gleich ? "Stimmt überein, " + std::to_string(r.summen) + " Prüfsummen.\n" : meldung + "  Ab dort sind die Zahlen unten nicht mehr verlässlich.\n";
    if (r.gleich) r.bericht += meldung;
    static const char* const GRUND[6] = {"", "Pause", "Tafel", "Tastenbild", "Frage nach Hilfe", "Smileys"};
    for (size_t g = 1; g < 6; g++)
        if (oft[g]) snprintf(z, sizeof z, "%s %dx, zusammen %d s. ", GRUND[g], oft[g], stand[g] / 10), r.bericht += z;
    r.bericht += "\n";
    for (size_t k = 0; k < pl.size(); k++) {
        const auto& p = pl[k];
        if (!p.takte || (k + 1 == pl.size() && p.takte < TAKT)) continue;
        r.bericht += "\n" + name(k + 1 == pl.size() ? -1 : int(k)) + ": " + sekunden(p.takte) + (k + 1 == pl.size() ? "" : ", " + std::to_string(p.versuche + 1) + (p.versuche ? " Versuche" : " Versuch")) + "\n";
        for (size_t i = 0; i < 4; i++) {
            const auto& q = p.sp[i];
            if (!w.sp[i].aktiv) continue;
            r.bericht += std::string("  ") + HELD[s.wer[i].held] + jahre(alter, i, s.wer[i].held) + ": ";
            if (!q.takte) {
                r.bericht += "Computer, " + std::to_string(q.blasen) + " Blasen\n";
                continue;
            }
            r.bericht += std::to_string(q.blasen) + " Blasen, gedrückt";
            if (q.druck == std::array<int, TASTEN>{}) r.bericht += " nichts";
            for (size_t n = 0; n < TASTEN; n++)
                if (q.druck[n]) r.bericht += std::string(" ") + TASTE[n] + " " + std::to_string(q.druck[n]) + (q.leer[n] ? " (" + std::to_string(q.leer[n]) + " ohne Wirkung)" : "");
            for (size_t n = 0; n < TASTEN; n++)
                if (q.haemmert[n]) r.bericht += std::string(", HÄMMERT ") + TASTE[n] + " " + std::to_string(q.haemmert[n]) + "x";
            if (q.still) r.bericht += ", ohne Eingabe " + sekunden(q.still) + " (am Stück " + sekunden(q.stillMax) + ")";
            if (q.irrt >= 3 * TAKT) r.bericht += ", irrt umher " + sekunden(q.irrt);
            if (p.smiley[i] >= 0) r.bericht += std::string(", Smiley: ") + LAUNE[std::min(3, p.smiley[i])];
            r.bericht += "\n";
        }
    }
    return r;
}
}  // namespace aufnahme
