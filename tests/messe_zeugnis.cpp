// Zeugnis: Ist ein Minispiel oder Boss für ein Kind spielbar? Gemessen wird nur an den Regeln, siehe docs/TESTUMGEBUNG.md, Teil 1.
// Aufruf: messe_zeugnis <Level|alle|Name des Spiels> [Spieler, 0: allein (oder zu zweit) und zu viert] [Stufe 0 bis 3, sonst Mittel]
// Umgebung: GENAU=1 schreibt alle Zahlen dazu, FAEDEN=n rechnet n Spiele gleichzeitig.
// Held 0 ist der Mensch, die anderen sind Computerfreunde. Die Welt lässt sich kopieren: Derselbe Augenblick wird mit und ohne Tastendruck weitergerechnet.
// Baut auch gegen ältere Fassungen, deshalb die vielen „requires"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;

// ---------- Grenzwerte ----------
constexpr int AUGENBLICKE = 60;        // je Spiel über den Verlauf verteilt, darunter schwanken die Anteile um mehr als 10 %
constexpr int PASSEND = 30;            // so viele Augenblicke je Taste, in denen auch der Computerspieler drückt
constexpr int TIPP = 8;                // so lange drückt ein Kind kurz, 0,13 s
constexpr int FENSTER = 45;            // was später als 0,75 s kommt, verbindet niemand mehr mit seinem Druck
constexpr float PROMPT = 4, TRAEGE = 12;  // Takte bis zur Antwort: bis 4 fühlt sich sofort an, über 12 (0,2 s) zäh
constexpr float STUMM_ROT = .25f, STUMM_GELB = .1f;  // jeder vierte Druck ohne Antwort: „geht nicht". Jeder zehnte fällt auf
constexpr float NEBEN_STUMM = .6f;     // A steht nicht auf der Tafel, wird aber trotzdem gedrückt: erst wenn es meistens stumm ist
constexpr float R_BREMST = .93f;       // so viel weniger Weg mit R als ohne. Darunter ist es kein Rauschen mehr
constexpr float R_SCHNELLER = 1.04f;   // verspricht die Tafel „schneller", muss man es wenigstens messen können
constexpr float SCHIEF_ROT = 40, SCHIEF_GELB = 22;  // Grad neben der Richtung, mittlerer Wert. 45 Grad sind schon die Nachbarrichtung
constexpr float RUTSCHT = 1.2f;        // Meter nach dem Loslassen, mehr als zwei Schritte
constexpr float UNFAIR_ROT = .4f, UNFAIR_GELB = .2f;  // Anteil der Treffer, denen eine Sekunde vorher keine einfache Antwort mehr entkommt
constexpr int UNFAIR_AB = 5;           // so viele Treffer braucht es für ein Urteil
constexpr float ZAPPEL_ROT = .15f, ZAPPEL_GELB = .07f;  // Anteil der Sekunden, in denen eine Figur mindestens viermal umkehrt
constexpr float ZAPPEL_WEIT = .04f;    // Umkehren zählt erst nach 4 cm, kleiner sieht man es nicht
constexpr float EGAL = .05f;           // so wenig Unterschied macht der Mensch: Dann ist es egal, ob er mitspielt
constexpr int PAARE = 8;                // so viele Durchläufe mit und ohne ihn, einzelne schwanken um 20 %
constexpr float GESPERRT = .4f;        // so oft wirkt gar keine Eingabe: Man schaut nur zu
constexpr int LANG = 5 * 60 * TAKT;    // länger dauert kein Durchlauf

static Werte w;
static bool genau = false;
static int spur = 0;  // SPUR=1 bis 6: zeigt für A, B, X, Y, R, ZL jeden stummen Augenblick, zum Nachstellen
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

// ---------- Was die Tafel verspricht ----------
enum { TA, TB, TX, TY, TR, TZL, TASTEN };
static const char* const TN[TASTEN] = {"A", "B", "X", "Y", "R", "ZL"};
static std::map<int, std::set<std::string>> tafel;  // Spiel, Bosse ab 100 -> Tasten
static void liesTafel() {  // gelesen wird der Text im Bild: So weiß die Prüfung, was den Kindern gesagt wird
    const std::string t = lies("src/view/tafel.h");
    std::map<std::string, std::vector<std::set<std::string>>> liste;
    for (size_t a = 0; (a = t.find("static const Anleitung ", a)) != std::string::npos;) {
        a += 23;
        const size_t e = t.find_first_of("[ =", a), auf = t.find('{', a);
        if (t[e] != '[') continue;  // „tafelVon(" und die eine ohne Liste
        std::vector<std::set<std::string>> l;
        int tief = 0;
        bool text = false;
        std::string wort;
        for (size_t p = auf; p < t.size(); p++) {
            const char c = t[p];
            if (text) {
                if (c == '\\') p++;
                else if (c == '"') {
                    text = false;
                    if (tief == 4 && !l.empty() && wort.size() < 4) l.back().insert(wort);
                } else wort += c;
            } else if (c == '"') text = true, wort.clear();
            else if (c == '/' && t[p + 1] == '/') p = t.find('\n', p);
            else if (c == '{' && ++tief == 2) l.emplace_back();
            else if (c == '}' && --tief == 0) break;
        }
        liste[t.substr(a, e - a)] = l;
    }
    auto fuege = [&](int nr, const std::set<std::string>& s) { tafel[nr].insert(s.begin(), s.end()); };
    for (size_t k = 0; k < liste["SPIEL"].size(); k++) fuege(int(k) + 1, liste["SPIEL"][k]);
    for (size_t k = 0; k < liste["BOSS"].size(); k++) fuege(int(k) + 101, liste["BOSS"][k]);
    for (size_t a = 0; (a = t.find("nr == int(SA::", a)) != std::string::npos;) {  // eigene Tafeln: „if (nr == int(SA::X)) return &NAME[allein]"
        a += 14;
        const std::string wer = t.substr(a, t.find(')', a) - a);
        const size_t r = t.find("return &", a);
        if (r == std::string::npos || r - a > 40) continue;
        const std::string name = t.substr(r + 8, t.find_first_of("[;", r) - r - 8);
        if (name == "ALLEIN") continue;
        for (int k = 1; k < SPIELE; k++) {
            std::string g = spielName(SA(k)), h = wer;
            for (char& c : h) c = char(tolower(c));
            if (g == h)
                for (auto& s : liste[name]) fuege(k, s);
        }
    }
}

// ---------- Ein Kampfplatz ----------
struct Platz {
    LevelPlan plan;
    int k = 0;
    SA spiel() const { return plan.kampf[size_t(k)].spiel; }
    BA boss() const { return plan.kampf[size_t(k)].boss; }
    int nr() const { return spiel() != SA::Keins ? int(spiel()) : 100 + int(boss()); }
    std::string name() const { return spiel() != SA::Keins ? spielName(spiel()) : BOSS_NAMEN[int(boss()) - 1]; }
    bool aufTafel(const char* t) const { const auto i = tafel.find(nr()); return i != tafel.end() && i->second.count(t); }
};
static void starte(Welt& x, const Platz& j, int n, Stufe st, uint32_t saat, bool werten = false) {
    x = Welt{};
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = (int(saat) + i) % HELDEN;
    x.starteLevel(w, j.plan, st, h, saat * 97 + 5);
    [&](auto& y) { if constexpr (requires { y.lerne(1); }) if (j.boss() != BA::Keiner) y.lerne(lernZahl(decltype(y.plan.nummer)(j.plan.nummer))); }(x);
    for (int i = 0; i < 4; i++) x.sp[size_t(i)].computer = x.sp[size_t(i)].aktiv && i > 0, x.sp[size_t(i)].gelernt = x.sp[size_t(i)].aktiv;
    x.nurSpielen(j.k, werten);
}
static bool vorbei(const Welt& x, const Platz& j) { return x.gewonnen || x.verloren || x.kampfZahl > j.k; }
static bool mitten(const Welt& x, const Platz& j) { return x.kampf == j.k && !x.wahlZeit && !vorbei(x, j); }

// ---------- Eingebaute Spieler ----------
enum class Art0 { Gut, Schussel, Nichts, Wild, Rammbock };  // Schussel: läuft zwischendurch irgendwohin, damit auch etwas passiert. Rammbock: sucht den Zusammenstoß
static V2 naechstesHindernis(const Welt& x);  // vom Fahrzeug aus, {0, 0}: keins
struct Mensch {
    Art0 art = Art0::Gut;
    uint32_t s = 7;
    Eingabe alt;
    int irrt = 0;
    V2 irr;
    int z(int n) { return s = s * 1664525u + 1013904223u, int((s >> 10) % uint32_t(n)); }
    V2 richtung() { const float a = float(z(628)) * .01f; return {sinf(a), cosf(a)}; }
    Eingabe druecke(Welt& x, int i) {
        Eingabe e;
        auto spielt = [&](float k) {  // Computerfreunde warten manchmal auf die Menschen. Dieser hier ist einer
            const bool war = std::exchange(x.sp[size_t(i)].computer, true);
            const Eingabe q = computerspieler(x, i, k);
            return x.sp[size_t(i)].computer = war, q;
        };
        if (art == Art0::Gut) e = spielt(.75f);
        if (art == Art0::Schussel) {
            e = spielt(.5f);
            if (irrt > 0) irrt--, e.weg = irr, e.hoch = false;
            else if (z(150) == 0) irrt = 20 + z(60), irr = z(4) ? richtung() : V2{};
        }
        if (art == Art0::Rammbock) {
            e = spielt(.5f), e.hoch = e.sprung = e.angriff = false;
            if (const V2 h = naechstesHindernis(x); h.x > 0) e.weg = {0, h.z > .25f ? 1.f : h.z < -.25f ? -1.f : 0.f};
        }
        if (art == Art0::Wild) {
            e = alt;
            if (x.takt % 25 == i) e.weg = z(5) ? richtung() : V2{};
            e.angriff = z(12) < 5, e.hoch = z(12) < 3, e.sprung = e.hilf = z(12) < 4, e.spezial = z(12) < 2, e.renn = z(12) < 3, e.abwehr = z(12) < 2;
            alt = e;
        }
        if (x.wahlZeit) e.ok = x.takt % 20 < 3;
        return e;
    }
};
static void freunde(const Welt& x, int n, E4& e) {
    for (int i = 1; i < n; i++) {
        e[size_t(i)] = computerspieler(x, i, .7f);
        if (x.wahlZeit) e[size_t(i)].ok = x.takt % 20 < 3;
    }
}
static void setze(Eingabe& e, int taste, bool an) {  // Belegung des großen Controllers, wie in main.cpp
    if (taste == TA) e.angriff = an;
    if (taste == TB) e.hoch = an;
    if (taste == TX) e.spezial = an;
    if (taste == TY) e.hilf = an;
    if (taste == TR) e.renn = an;
    if (taste == TZL) e.abwehr = an;
}
static Eingabe nurStick(const Eingabe& e) {
    Eingabe r;
    r.weg = e.weg, r.ok = e.ok;
    return r;
}

// ---------- Was der Spieler sieht ----------
// So gerechnet, dass ein Unterschied über 1 zu sehen ist: 4 cm, 8 Grad, ein anderer Zustand
template <class W> static void lage(const W& x, int i, std::vector<float>& s) {
    const size_t n = size_t(i);
    auto& p = x.sp[n];
    s.clear();
    auto weg = [&](float a) { s.push_back(a / .04f); };
    auto ja = [&](int a) { s.push_back(float(a) * 10); };
    weg(p.pos.x), weg(p.pos.z), weg(p.y), s.push_back(p.blick.x / .14f), s.push_back(p.blick.z / .14f);
    ja(int(p.z)), ja(p.last), ja(p.stein), ja(p.ladung > 5), ja(p.hilfe > 0), ja(p.rettet), ja(p.oeffnet), ja(p.schuetze), ja(p.zieht), ja(p.stemmt > 0), ja(p.item), ja(p.voll);
    for (auto& d : x.dinge)  // Ring, der sich beim Halten füllt
        if (laenge(d.pos - p.pos) < 3) ja(d.t > 0 && d.t < 90 ? d.t / 4 : 0), ja(d.spannt > 0), ja(d.hilfT / 4), s.push_back(d.auf / .08f);
    switch (x.spiel.art) {
        case SA::Tennis:
            if constexpr (requires { x.spiel.gemerkt; }) ja(x.spiel.gemerkt >> i & 1), ja(x.spiel.verzogen[n] > 0);
            break;
        case SA::Talfahrt: weg(x.karren.pos.z), weg(x.fahrtHoehe()), weg(x.fahrt.lehnt[n]), ja(x.fahrt.bereit == i); break;
        case SA::Ritt: ja(x.ritt.reiter[n].ladung > 3), ja(x.ritt.reiter[n].h.t >= 0); break;
        case SA::Schlitten: {
            auto& r = x.schlitten.r[n];
            weg(r.pos.x - x.schlitten.x), weg(r.pos.z), weg(x.sp[n].y), ja(r.flug);
            if constexpr (requires { r.rast; }) ja(r.rast);
            break;
        }
        case SA::Schlacht: ja(x.schlacht.ladung[n] > 0); break;
        case SA::Fussball:
            if constexpr (requires { x.fuss.holt; }) ja(x.fuss.holt >> i & 1);
            break;
        case SA::Kugel: {
            auto& r = x.steinkugel.reiter[n];
            weg(r.o.x), weg(r.o.z), weg(x.sp[size_t(i)].y);
            break;
        }
        case SA::Ponyjagd: {
            auto& r = x.jagd.r[n];
            weg(r.z), weg(r.hoch()), ja(r.hieb >= 0);
            break;
        }
        case SA::Armbrust: weg(x.schanze.ziel[n].x), weg(x.schanze.ziel[n].z), ja(x.schanze.laed[n] > 0); break;
        case SA::Tauchen: weg(x.tauchen.v[n].x * .3f), weg(x.tauchen.v[n].z * .3f); break;
        case SA::Feuerwerk: weg(x.feuerwerk.ziel[n].x), weg(x.feuerwerk.ziel[n].z), s.push_back(x.feuerwerk.vorrat[n] / .3f); break;
        case SA::Loren: {
            auto& l = x.loren.lore[n];
            weg(l.z), weg(l.hoch), ja(l.gleis), ja(l.schlag);
            break;
        }
        case SA::Teppich: weg(x.teppich.y), weg(x.teppich.neig * 2); break;
        case SA::Kegeln: ja(x.bahn.laed[n] > 0); break;
        case SA::Froschmaul: weg(x.frosch.z[n].lang), s.push_back(x.frosch.z[n].d.x / .1f); break;
        case SA::Buddeln: {
            auto& b = x.buddel.wer[n];
            weg(b.x * 1.5f), weg(b.y * 1.5f), ja(b.richt), ja(b.graebt > 0), ja(b.stampft > 0);
            break;
        }
        case SA::Gluehkinder: weg(x.stube.x[n]), ja(x.stube.richtung[n]); if constexpr (requires { x.stube.hopp; }) ja(x.stube.hopp[n] > 0); break;
        case SA::Drachenflug: ja(x.flug.haelt[n]); break;
        case SA::Zaehne: ja(x.zaehne.putzt[n]), ja(x.zaehne.zieht[n]); break;
        case SA::Jux: ja(x.jux.laedt[n] > 0); break;
        default: break;
    }
    if (x.bossKampf()) ja(x.koenig.spielt[n]), ja(x.koenig.drueckt[n]), ja(x.drache.haelt[n]);
}
// Hier wartet A und man sieht, warum: Die neue Kugel kommt gerade, die Zunge ist noch draußen, die Schaufel steckt im Sand
template <class W> static bool beschaeftigt(const W& x) {
    if (x.sp[0].merken > 0 || x.hopser.fliegt[0]) return true;  // der Druck davor ist noch vorgemerkt, oder er hüpft gerade hinüber
    if (x.bossKampf() && (x.boss.z == BZ::Auftritt || x.boss.z == BZ::Wandel || x.boss.z == BZ::Klau || x.boss.z == BZ::Befreit || x.tau.platz[0] >= 0)) return true;  // Zwischenszene. Am Seil sagt das Spiel einmal „Zu früh“, danach schweigt es mit Absicht
    if (x.wellenPause > 0 || x.krake.pause > 0 || x.licht.pause > 0 || x.glocken.pause > 0 || x.geschwader.pause > 0 || x.garten.pause > 0 || x.mauerball.pause > 0 || x.suppe.pause > 0 || x.teller.pause > 0 || x.strandgut.pause > 0 || x.tauchen.pause > 0 || x.feuer.pause > 0 || x.schiff.pause > 0 || x.burg.pause > 0 || x.teppich.pause > 0 || x.loren.pause > 0 || x.frost.pause > 0 || x.orgel.pause > 0 || x.schanze.pause > 0 || x.frosch.pause > 0 || x.frosch.fertig || x.bahn.pause > 0) return true;  // zwischen zwei Runden
    switch (x.spiel.art) {
        case SA::Kegeln: return x.bahn.ruht[0] > 0 || x.bahn.laed[0] > 0 || x.bahn.fertig;  // am Ende wird gejubelt
        case SA::Froschmaul: return x.frosch.z[0].z || x.frosch.z[0].ruht;
        case SA::Buddeln: return x.buddel.wer[0].graebt || x.buddel.wer[0].platt || x.buddel.wer[0].vy != 0;
        case SA::Ponyjagd: return x.jagd.z == 0 || x.jagd.z == 3 || x.jagd.r[0].hieb >= 0 || x.jagd.r[0].raus > 0;
        case SA::Armbrust: return x.schanze.ruht[0] > 0;
        case SA::Sandburg: return x.burg.ruht[0] > 0;
        case SA::Geschwader: return x.geschwader.ruht[0] > 0 || x.geschwader.niest[0] > 0;
        case SA::Feuerwerk: return x.feuerwerk.steht || x.feuerwerk.dunkel;
        case SA::Eimer: return x.eimer.steht;
        case SA::Tauchen: return x.tauchen.stoss[0] > 0;
        case SA::Strandgut: return x.strandgut.seit[0] <= 10;  // gerade erst gehoben oder abgelegt
        case SA::Talfahrt: return x.fahrt.hops >= 0 || x.fahrt.aus;
        case SA::Schlitten: return x.sp[0].z == SZ::Luft || x.schlitten.r[0].wackelt >= 40 || x.schlitten.aus;
        case SA::Schiff: return x.schiff.klopft[0] > x.takt - 15 || x.schiff.kuehlt[0] || x.schiff.kuehlt[1];
        default: return false;
    }
}
static bool anders(const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size()) return true;
    for (size_t k = 0; k < a.size(); k++)
        if (std::fabs(a[k] - b[k]) > 1) return true;
    return false;
}
static bool gleichesEreignis(const Ereignis& a, const Ereignis& b) { return a.art == b.art && std::fabs(a.wert - b.wert) < .01f && laenge(a.pos - b.pos) < .3f; }
static const Ereignis* fehlt(const std::vector<Ereignis>& a, const std::vector<Ereignis>& b, V2 p) {  // steht in a, aber nicht in b, und so nah, dass er es bemerkt
    for (auto& e : a)
        if (laenge(e.pos - p) < 9 && std::none_of(b.begin(), b.end(), [&](auto& q) { return gleichesEreignis(e, q); })) return &e;
    return nullptr;
}

// ---------- Derselbe Augenblick, mit und ohne ----------
struct Basis {
    Welt start;
    int n = 1;
    std::vector<E4> ein;  // die Freunde drücken in beiden Fassungen dasselbe
    std::vector<std::vector<float>> lage;
    std::vector<std::vector<Ereignis>> er;
    std::vector<V2> pos;
};
static void rechne(Basis& b, Welt& y, const Eingabe& ohne, int takte) {
    y = b.start;
    b.ein.resize(size_t(takte)), b.lage.resize(size_t(takte)), b.er.resize(size_t(takte)), b.pos.resize(size_t(takte));
    for (size_t t = 0; t < size_t(takte); t++) {
        b.ein[t] = {};
        b.ein[t][0] = ohne;
        freunde(y, b.n, b.ein[t]);
        y.tick(b.ein[t]);
        lage(y, 0, b.lage[t]), b.er[t] = y.ereignisse, b.pos[t] = y.sp[0].pos;
    }
}
// Takte bis zur ersten Antwort, 0: keine. e: So sieht die Eingabe in Takt t aus
template <class F> static int antwort(const Basis& b, Welt& y, F eingabe) {
    y = b.start;
    std::vector<float> s;
    for (size_t t = 0; t < b.ein.size(); t++) {
        E4 e = b.ein[t];
        e[0] = eingabe(int(t), e[0]);
        y.tick(e);
        lage(y, 0, s);
        if (anders(s, b.lage[t]) || fehlt(y.ereignisse, b.er[t], y.sp[0].pos) || fehlt(b.er[t], y.ereignisse, y.sp[0].pos)) return int(t) + 1;
    }
    return 0;
}
struct Taste {
    int mal = 0, stumm = 0;
    std::vector<int> nach;
    void merke(int t) {
        mal++;
        if (t) nach.push_back(t);
        else stumm++;
    }
    float anteil() const { return mal ? float(stumm) / float(mal) : 0; }
    float mitte() {
        if (nach.empty()) return 0;
        std::nth_element(nach.begin(), nach.begin() + long(nach.size() / 2), nach.end());
        return float(nach[nach.size() / 2]);
    }
};
static float mittel(std::vector<float>& v) {
    if (v.empty()) return 0;
    std::nth_element(v.begin(), v.begin() + long(v.size() / 2), v.end());
    return v[v.size() / 2];
}
static float grad(V2 a, V2 b) { return std::acos(std::clamp(punkt(norm(a), norm(b)), -1.f, 1.f)) * 57.3f; }

// Was gerade vorankommt: das Fahrzeug, die Kugel oder er selbst
template <class W> static V2 fahrzeug(const W& x) {
    switch (x.spiel.art) {
        case SA::Talfahrt: return x.karren.pos;
        case SA::Schlitten: return x.schlitten.r[0].pos;
        case SA::Rollen: return x.roll.pos;
        case SA::Kugel: return {x.steinkugel.weg, 0};
        case SA::Busch: return x.busch.pos;
        case SA::Ponyjagd: return {x.jagd.fahrt, 0};
        case SA::Floss: return x.floss.o;
        case SA::Schiff: return {x.schiff.fahrt, 0};
        case SA::Loren: return {x.loren.fahrt, 0};
        case SA::Teppich: return {x.teppich.fahrt, 0};
        case SA::Buddeln: return {x.buddel.wer[0].x, x.buddel.wer[0].y};
        case SA::Gluehkinder: return {x.stube.x[0], 0};
        default: return x.sp[0].pos;
    }
}
static bool faehrt(SA a) { return a == SA::Talfahrt || a == SA::Schlitten || a == SA::Rollen || a == SA::Busch || a == SA::Ponyjagd || a == SA::Loren || a == SA::Teppich || a == SA::Ritt; }  // fahren, reiten, schieben: R heißt dort „schneller"
static int vorlauf(SA a) { return a == SA::Schiff ? 300 : a == SA::Floss ? 180 : 60; }  // so lange vorher muss man es noch vermeiden können. Das Floß ist träge, auf dem Schiff muss man erst zum Steuer laufen, dafür sieht man beide Male weit voraus
static V2 imBild(SA a, V2 r) { return a == SA::Kugel || a == SA::Orgel ? V2{-r.z, r.x} : r; }  // dort schaut die Kamera von hinten: hoch ist vorwärts
static bool gemeinsam(SA a) { return a == SA::Talfahrt || a == SA::Rollen || a == SA::Busch || a == SA::Floss || a == SA::Schiff || a == SA::Teppich; }

template <class W> static float hoehe(const W& x) {  // auch die des Fahrzeugs
    switch (x.spiel.art) {
        case SA::Talfahrt: return x.fahrtHoehe();
        case SA::Schlitten: return x.sp[0].y;
        case SA::Ponyjagd: return x.jagd.r[0].hoch();
        case SA::Loren: return x.loren.lore[0].hoch;
        case SA::Buddeln: return std::fabs(x.buddel.wer[0].vy) * .2f;
        default: return x.sp[0].y;
    }
}

// Neue Würfe von Held 0, die geradeaus fliegen sollen. Zutaten und Eimer fliegen mit Absicht von selbst zum Ziel, der Ball zielt mit aufs Tor, beim Kegeln zeigt ein Pfeil die Bahn
template <class W> static bool wurf(const W& vor, const W& x, V2& d) {
    if (x.spiel.art == SA::Schlacht)
        for (size_t k = 0; k < x.schlacht.wurf.size(); k++)
            if (auto &q = x.schlacht.wurf[k], &v = vor.schlacht.wurf[k]; q.lebt && q.wer == 0 && (!v.lebt || q.t < v.t)) return d = q.nach - q.von, true;
    if (x.spiel.art == SA::Jux && x.jux.torte.size() > vor.jux.torte.size() && x.jux.torte.back().wer == 0) return d = x.jux.torte.back().v, laenge(d) > .5f;
    return false;
}

// ---------- Schaden, Sturz, Patzer von Held 0 ----------
// Je Zahl: über 0 heißt, es ist gerade passiert
template <class W> static std::array<int, 5> leid(const W& x) {
    std::array<int, 5> r{x.sp[0].z == SZ::Getroffen, x.sp[0].z == SZ::Blase, 0, 0, 0};
    auto s = [&](int a, int b = 0) { r[2] = a, r[3] = b; };
    switch (x.spiel.art) {
        case SA::Talfahrt: s(x.fahrt.wackelt, x.fahrt.umgekippt); break;
        case SA::Schlitten: s(x.schlitten.r[0].wackelt, x.schlitten.r[0].kugel); break;
        case SA::Ritt: s(x.ritt.reiter[0].purzelt); break;
        case SA::Krake: for (auto& a : x.krake.arm) if (a.z == AZ::Haelt && a.wen == 0) s(1); break;
        case SA::Busch: s(x.busch.erwischt); break;
        case SA::Rollen: s(x.roll.klebt[0], x.roll.prall); break;
        case SA::Schlacht: s(x.schlacht.mann[0]); break;
        case SA::Kugel: s(x.steinkugel.reiter[0].faellt); break;
        case SA::Ponyjagd: s(x.jagd.r[0].wackelt, x.jagd.r[0].raus); break;
        case SA::Planken: s(x.planken.faellt[0]); break;
        case SA::Floss: s(x.floss.rumst); break;
        case SA::Tauchen: s(x.tauchen.schlapp[0], x.tauchen.kitzel[0]); break;
        case SA::Schiff: s(x.schiff.brems); break;
        case SA::Flucht: s(x.flucht.heiss[0]); break;
        case SA::Eimer: case SA::Frost: s(x.hopser.fliegt[0]); break;
        case SA::Loren: s(x.loren.lore[0].wackelt, x.loren.lore[0].raus); break;
        case SA::Teppich: s(x.teppich.wackelt, x.teppich.haengt[0]); break;
        case SA::Zugleich: s(x.zg.autsch[0]); break;
        case SA::Drachenflug: s(x.flug.wolke[0]); break;
        case SA::Geschwader: s(x.geschwader.niest[0]); break;
        case SA::Buddeln: s(x.buddel.wer[0].platt); break;
        case SA::Gluehkinder: s(x.stube.platt[0]); break;
        case SA::Pst: s(x.pst.weg[0]); break;
        case SA::Zaehne: s(x.zaehne.nass[0]); break;
        case SA::Sumo: s(x.nass[0]); break;
        case SA::Teller: s(x.teller.heiss[0]); break;
        default: break;
    }
    return r;
}

// ---------- Hindernisse ----------
struct Hindernis0 {
    int id;
    const char* was;
    V2 d;  // vom Fahrzeug aus
};
// Nur was das Fahrzeug von Held 0 gerade wirklich mitten berührt, deutlich enger als die Regeln
// nimm: dieses Hindernis verschwindet, um zu sehen, ob es überhaupt etwas ausgemacht hat
template <class W> static void beruehrt(W& x, std::vector<Hindernis0>& r, bool voraus = false, int nimm = -1) {
    r.clear();
    auto da = [&](auto& h, int art, float wo, const char* was, V2 d, float bx, float bz) {
        if (nimm >= 0) {
            if constexpr (!std::is_const_v<std::remove_reference_t<decltype(h)>>) if (int(wo * 50) * 10 + art == nimm) h.weg = true;
            return;
        }
        if (h.weg) return;
        if (voraus ? d.x > .5f && d.x < 14 : std::fabs(d.x) < bx && std::fabs(d.z) < bz) r.push_back({int(wo * 50) * 10 + art, was, d});
    };
    switch (x.spiel.art) {
        case SA::Talfahrt:
            if (!x.fahrt.aus && !x.fahrt.flug)
                for (auto& h : x.fahrt.strecke) {
                    if (h.art == FD::Fels) da(h, 0, h.pos.x + h.pos.z * 7, "Felsen", h.pos - x.karren.pos, .5f, 1);
                    if (h.art == FD::Stamm && (nimm >= 0 || x.fahrtHoehe() < .15f)) da(h, 1, h.pos.x, "Baumstamm", {h.pos.x - x.karren.pos.x, 0}, .3f, 1);
                }
            break;
        case SA::Schlitten:
            if (auto& q = x.schlitten.r[0]; !q.kugel && !x.schlitten.aus)
                for (size_t k = 0; k < x.schlitten.strecke.size(); k++) {
                    auto& h = x.schlitten.strecke[k];
                    if (h.art == SD::Fels && (nimm >= 0 || x.sp[0].y < .6f)) da(h, 0, float(k), "Felsen", h.pos - q.pos, .5f, .8f);
                    if (h.art == SD::Stamm && (nimm >= 0 || x.sp[0].y < .1f)) da(h, 1, float(k), "Baumstamm", {h.pos.x - q.pos.x, 0}, .3f, 1);
                    if (h.art == SD::Robbe && (nimm >= 0 || x.sp[0].y < .2f)) da(h, 2, float(k), "Robbe", h.pos - q.pos, .5f, .6f);
                }
            break;
        case SA::Ponyjagd:
            if (auto& q = x.jagd.r[0]; !q.raus && (nimm >= 0 || q.hoch() < .1f))
                for (auto& h : x.jagd.dinge)
                    if (h.art == 1) da(h, 1, h.pos.x + h.pos.z * 7, "Hürde", {h.pos.x - x.jagd.fahrt - pjVersatz(0) - q.x, h.pos.z - q.z}, .3f, PJ_HUERDE - .4f);
            break;
        case SA::Floss:
            for (auto& h : x.floss.dinge)
                if (h.art == 0) da(h, 0, float(&h - x.floss.dinge.data()), "Felsen", h.o - x.floss.o, FL_HX - .8f, FL_HZ - .4f);
            break;
        case SA::Schiff:
            for (auto& h : x.schiff.dinge)
                if (h.art == SF_FELS || h.art == SF_FASS) da(h, h.art, h.o.x + h.o.z * 7, h.art ? "Fass" : "Felsen", x.sfDort(h), SF_HX - 1, SF_HZ - .6f);
            break;
        case SA::Loren:
            if (auto& l = x.loren.lore[0]; !l.raus && l.wackelt <= 45 && !x.loren.ein && !x.loren.fertig)
                for (auto& h : x.loren.dinge) {
                    const V2 d{h.x - x.loren.fahrt - x.lrSpalte(0), x.lrGleis(h.gleis) - l.z};
                    if (h.art == LR_FELS) da(h, 0, h.x + float(h.gleis) * 7, "Felsen", d, .3f, .5f);
                    if (h.art == LR_LUECKE && (nimm >= 0 || l.hoch < .1f)) da(h, 1, h.x + float(h.gleis) * 7, "Lücke im Gleis", d, .2f, .5f);
                    if (h.art == LR_BALKEN) da(h, 2, h.x + float(h.gleis) * 7, "Balken", {d.x, d.z + LR_GLEIS / 2}, .3f, LR_GLEIS / 2);
                }
            break;
        case SA::Teppich:
            if (!x.teppich.ein && !x.teppich.fertig)
                for (auto& h : x.teppich.dinge) {
                    if (h.art == TP_NADEL && x.teppich.y < h.y - .5f) da(h, 0, h.x, "Felsnadel", {h.x - x.teppich.fahrt - TP_X, 0}, .3f, 1);
                    if (h.art == TP_ZAPFEN && x.teppich.y + .6f > h.y) da(h, 1, h.x, "Felszapfen", {h.x - x.teppich.fahrt - TP_X, 0}, .3f, 1);
                }
            break;
        case SA::Flucht:
            if (!x.flucht.fliegt[0] && x.sp[0].y < .3f)
                for (auto& h : x.flucht.dinge)
                    if (h.art == FU_GEROELL && !h.weg) da(h, 0, h.o.x + h.o.z * 7, "Geröll", x.fuOrt(h.o) - x.sp[0].pos, .4f, 1);
            break;
        default: break;
    }
}
static V2 naechstesHindernis(const Welt& x) {
    static thread_local std::vector<Hindernis0> h;
    beruehrt(x, h, true);
    V2 d;
    for (auto& q : h)
        if (d.x <= 0 || q.d.x < d.x) d = q.d;
    return d;
}

// ---------- Messen ----------
struct Grund {
    int schwere;  // 2 rot, 1 gelb, 0 nur für genau
    float wie;    // was schwerer wiegt, steht vorn
    std::string text;
};
struct Zeugnis {
    std::string kopf, mehr;
    std::vector<Grund> g;
    int ampel() const { int a = 0; for (auto& q : g) a = std::max(a, q.schwere); return a; }
};
static std::string f(const char* form, auto... a) {
    char b[400];
    snprintf(b, sizeof b, form, a...);
    return b;
}
struct Messer {
    const Platz& j;
    int n;
    Stufe st;
    Zeugnis z;
    Welt x, y, s, alt;  // einmal angelegt, das Kopieren geht dann schnell
    Mensch mensch;
    void sag(int schwere, float wie, std::string t) { z.g.push_back({schwere, wie, std::move(t)}); }
    void notiz(const std::string& t) { z.mehr += "      " + t + "\n"; }
    bool tick(E4* aus = nullptr) {  // einen Takt weiter, falsch: vorbei
        E4 e{};
        e[0] = mensch.druecke(x, 0);
        freunde(x, n, e);
        if (aus) *aus = e;
        x.tick(e);
        return !vorbei(x, j);
    }
    void anfang(Art0 a, uint32_t saat, bool werten = false) { starte(x, j, n, st, saat, werten), mensch = Mensch{a, saat * 7919 + 3, {}, 0, {}}; }

    std::string wo(const Welt& q) const {
        auto& p = q.sp[0];
        const V2 m = q.feldMitte();
        return f("%s %d Sp. Takt %d Runde %d Held %d bei %.1f %.1f Zustand %d Schlagpause %d", j.name().c_str(), n, q.takt, q.spiel.runde, int(p.held), p.pos.x - m.x, p.pos.z - m.z, int(p.z), p.komboZeit);
    }

    // 1 und 2: Tasten, Stick, R
    std::array<Taste, TASTEN> ueberall, passend;
    Taste stick;
    int geprueft = 0, gesperrt = 0, schiefN = 0, verkehrt = 0;
    std::vector<float> schief, rutscht, wurfSchief;
    std::vector<std::pair<V2, V2>> lief;  // Stick und was daraus wurde
    double mitR = 0, ohneR = 0;
    int rN = 0, rLangsamer = 0;
    int dauer = 0;
    bool geschafft = false;
    void augenblick() {
        // Erst alles loslassen, bis er frei dasteht
        s = x;
        E4 e;
        for (int t = 0;; t++) {
            if (t > 40 || !mitten(s, j)) return;
            if (t >= 3 && s.sp[0].z == SZ::Frei && hoehe(s) < .05f) break;
            e = {}, e[0] = nurStick(mensch.druecke(s, 0));
            freunde(s, n, e), s.tick(e);
        }
        Basis b;
        b.start = s, b.n = n;
        const Eingabe lauf = nurStick(e[0]);
        rechne(b, y, lauf, FENSTER);
        int t[TASTEN];
        bool etwas = false;
        for (int k = 0; k < TASTEN; k++) t[k] = antwort(b, y, [&](int q, Eingabe a) { return setze(a, k, q < TIPP), a; }), etwas |= t[k] > 0 && t[k] <= 15;
        // Stick aus dem Stand in acht Richtungen
        rechne(b, y, Eingabe{}, FENSTER);
        for (int r = geprueft % 2; r < 8; r += 2) {
            const float w8 = float(r) * .7853982f;
            const V2 ri{cosf(w8), sinf(w8)};
            const int los = antwort(b, y, [&](int q, Eingabe a) { return a.weg = q < 24 ? ri : V2{}, a; });
            etwas |= los > 0 && los <= 15;
            stick.merke(los);
            if (!los || !s.begehbar(s.sp[0].pos + ri * 1.8f, .3f)) continue;
            y = s;
            V2 da{};
            for (int q = 0; q < FENSTER; q++) {
                E4 a = b.ein[size_t(q)];
                if (q < 24) a[0].weg = ri;  // im Bild
                y.tick(a);
                if (q == 23) da = y.sp[0].pos - b.pos[23];
            }
            if (laenge(da) < .4f) continue;
            if (j.spiel() == SA::Pst && (y.pst.weg[0] || y.pst.teddyT)) continue;  // erwischt: Er wird zurückgepustet
            lief.push_back({imBild(j.spiel(), ri), da});
            rutscht.push_back(laenge(y.sp[0].pos - b.pos[FENSTER - 1] - da));
        }
        geprueft++;
        if (!etwas) return void(gesperrt++);  // Pause, Sturz, Vorspann: Da darf alles still sein
        for (int k = 0; k < TASTEN; k++)
            if ((t[k] && t[k] <= 4) || !beschaeftigt(s)) ueberall[size_t(k)].merke(t[k]);
        if (spur && !t[spur - 1] && !beschaeftigt(s)) printf("  überall stumm: %s\n", wo(s).c_str());
        // Fliegt der Wurf dorthin, wohin er schaut? Kurz in eine Richtung laufen, dann A
        for (int r = 0; r < 3; r++) {
            const V2 ri = mensch.richtung();
            y = s;
            alt = s;
            for (int q = 0; q < 75; q++) {
                E4 a{};
                freunde(y, n, a);
                a[0].weg = q < 22 ? ri : V2{}, a[0].angriff = q >= 24 && q < 32;
                V2 d;
                y.tick(a);
                if (q >= 24 && wurf(alt, y, d)) {
                    wurfSchief.push_back(grad(d, ri));
                    break;
                }
                alt = y;
            }
        }
    }
    void passt(const Eingabe& e) {  // der Computerspieler drückt gerade: Jetzt muss diese Taste etwas tun
        const Eingabe& v = x.sp[0].vorher;
        const bool neu[TASTEN] = {e.angriff && !v.angriff, (e.hoch && !v.hoch) || (e.sprung && !v.sprung && !j.aufTafel("Y") && !j.aufTafel("R")), e.spezial && !v.spezial, (e.hilf || e.sprung) && !(v.hilf || v.sprung), false, e.abwehr && !v.abwehr};
        if (x.sp[0].z != SZ::Frei || hoehe(x) > .05f || beschaeftigt(x)) return;  // mitten im Schlag, Sturz oder Sprung darf sie warten
        for (int k = 0; k < TASTEN; k++) {
            if (!neu[k] || passend[size_t(k)].mal >= PASSEND || !j.aufTafel(TN[k]) || (k == TY && !e.hilf && (e.eilig || j.aufTafel("R")))) continue;  // eilig: Er rollt nur zur Seite
            Eingabe ohne = nurStick(e);
            Basis b;
            b.start = x, b.n = n;
            rechne(b, y, ohne, FENSTER);
            const int t = antwort(b, y, [&](int q, Eingabe a) { return setze(a, k, q < 2 * TIPP), a; });
            passend[size_t(k)].merke(t);
            if (spur == k + 1 && !t) printf("  dran und stumm: %s\n", wo(x).c_str());
        }
    }
    void eile() {  // mit R und ohne, beide Male spielt der Computerspieler weiter
        double l[2]{};
        for (int r = 0; r < 2; r++) {
            y = x;
            for (int t = 0; t < 90 && mitten(y, j); t++) {
                E4 e{};
                e[0] = mensch.druecke(y, 0), e[0].renn = r, e[0].sprung = false;
                freunde(y, n, e);
                const V2 v = fahrzeug(y);
                y.tick(e);
                if (const float d = laenge(fahrzeug(y) - v); d < .6f) l[r] += d;
            }
        }
        if (l[0] < 1.5) return;
        ohneR += l[0], mitR += l[1], rN++, rLangsamer += l[1] < l[0] * .8;
    }

    // 3: Treffer
    struct Merk { Welt w; int t = 0; };
    std::vector<Merk> ring;
    int treffer = 0, unfair = 0, knapp = 0;  // knapp: 0,4 s vorher ging es nicht mehr, 1 s vorher schon
    std::map<int, std::pair<int, std::string>> ohneFolge;
    int ohneFolgeMal = 0, stoesse = 0;
    std::map<int, int> warum;
    bool entkommt(int zurueck, int jetzt, const std::vector<E4>& ein) {
        const Merk* m = nullptr;
        for (auto& q : ring)
            if (q.t <= jetzt - zurueck && q.t >= 0 && (!m || q.t > m->t)) m = &q;
        if (!m) return true;  // zu früh im Spiel, kein Urteil
        const int bis = jetzt + 10;
        for (int a = 0; a < 20; a++) {
            y = m->w;
            const Eingabe mit = ein[size_t(m->t)][0];
            bool weh = false;
            auto l = leid(y);
            for (int t = m->t; t < bis && !weh; t++) {
                E4 e{};
                if (t < jetzt) e = ein[size_t(t)];
                else freunde(y, n, e);
                Eingabe h;
                const float w8 = float(a % 8) * .7853982f;
                if (a < 8 || (a >= 12 && a < 16)) h.weg = a < 8 ? V2{cosf(w8), sinf(w8)} : V2{a == 12 ? 1.f : a == 13 ? -1.f : 0.f, a == 14 ? 1.f : a == 15 ? -1.f : 0.f};
                if (a >= 12 && a < 16) h.renn = true;
                if (a >= 9 && a < 12) h.weg = mit.weg, h.hoch = t >= jetzt - (a - 8) * 8 && t < jetzt - (a - 8) * 8 + 6;  // springen, 8, 16 oder 24 Takte vorher
                if (a >= 16 && a < 18) h.weg = mit.weg, h.angriff = t % 16 < 4 + (a - 16) * 8;
                if (a == 18) h.abwehr = true;
                if (a == 18 && j.spiel() == SA::Schiff) {  // zum Steuer laufen, mit Y drannehmen und um den Felsen herum
                    const V2 hin = y.sfOrt(SF_PLATZ[0]) - y.sp[0].pos;
                    const float kurs = y.sfKurs() - y.schiff.z;
                    h = {}, h.weg = laenge(hin) > .5f ? norm(hin) : V2{0, std::fabs(kurs) < .1f ? 0.f : kurs > 0 ? 1.f : -1.f};
                    h.hilf = y.schiff.posten[0] != 0 && laenge(hin) <= .5f && t % 10 < 3;
                }
                if (a == 19) h = computerspieler(y, 0, 1);  // und wer richtig gut spielt
                e[0] = h;
                const int leben = y.sp[0].leben;
                y.tick(e);
                const auto neu = leid(y);
                for (size_t k = 0; k < neu.size(); k++) weh |= l[k] <= 0 && neu[k] > 0 && t > jetzt - 90;  // früher wäre es ein anderes Hindernis
                weh |= y.sp[0].leben < leben;
                l = neu;
            }
            if (!weh) return true;
        }
        return false;
    }
    bool machtEtwas(int id, int kontakt, int bis, const std::vector<E4>& ein) {
        const Merk* m = nullptr;
        for (auto& q : ring)
            if (q.t <= kontakt - 30 && q.t >= 0 && (!m || q.t > m->t)) m = &q;
        if (!m) return true;
        y = m->w, alt = m->w;
        std::vector<Hindernis0> h;
        beruehrt(alt, h, false, id);
        std::vector<float> a, b;
        auto l = leid(y);
        for (int t = m->t; t <= bis; t++) {
            y.tick(ein[size_t(t)]), alt.tick(ein[size_t(t)]);
            const auto neu = leid(y);
            for (size_t k = 0; k < neu.size(); k++)
                if (neu[k] > l[k] && t >= kontakt - 6) return true;  // es rumst doch, nur war es das Hindernis daneben
            l = neu;
            lage(y, 0, a), lage(alt, 0, b);
            if (anders(a, b) || fehlt(y.ereignisse, alt.ereignisse, y.sp[0].pos) || fehlt(alt.ereignisse, y.ereignisse, y.sp[0].pos)) return true;
        }
        return false;
    }
    void pechvogel(Art0 a, uint32_t saat) {
        anfang(a, saat);
        std::vector<E4> ein;
        ein.reserve(size_t(LANG));
        ring.resize(size_t(vorlauf(j.spiel()) / 6 + 4));
        for (auto& r : ring) r.t = -1;
        struct Kontakt { int id, t; const char* was; };
        std::vector<Kontakt> kontakt;
        std::set<int> fertig;
        std::vector<Hindernis0> h;
        auto l = leid(x);
        for (int t = 0; t < LANG; t++) {
            if (t % 6 == 0) ring[size_t(t / 6) % ring.size()].w = x, ring[size_t(t / 6) % ring.size()].t = t;
            const int leben = x.sp[0].leben;
            E4 e;
            const bool weiter = tick(&e);
            ein.push_back(e);
            const auto neu = leid(x);
            bool weh = x.sp[0].leben < leben;
            int art = weh ? 4 : -1;
            for (size_t k = 0; k < neu.size(); k++)
                if (l[k] <= 0 && neu[k] > 0) weh = true, art = int(k);
            l = neu;
            if (weh && a == Art0::Schussel && mitten(x, j) && t > vorlauf(j.spiel()) + 10 && treffer < 25) {
                treffer++, warum[art]++;
                if (!entkommt(vorlauf(j.spiel()), t + 1, ein)) unfair++;
                else if (!entkommt(24, t + 1, ein)) knapp++;
            }
            // Zusammenstoß: Derselbe Weg noch einmal, aber ohne das Hindernis. Kommt dasselbe heraus, ist er einfach hindurchgefahren
            beruehrt(x, h);
            for (auto& q : h)
                if (fertig.insert(q.id).second) kontakt.push_back({q.id, t, q.was});
            if (!kontakt.empty() && t >= kontakt[0].t + 20) {
                const Kontakt k = kontakt[0];
                kontakt.erase(kontakt.begin());
                stoesse++;
                if (!machtEtwas(k.id, k.t, t, ein)) {
                    ohneFolgeMal++, ohneFolge[k.was[3]].first++, ohneFolge[k.was[3]].second = k.was;
                    if (genau) printf("  ohne Folge: %s, Durchlauf %d/%u, Takt %d\n", k.was, int(a), saat, k.t);
                }
            }
            if (!weiter) break;
        }
    }

    // 5: Zappeln
    std::array<int, 4> sekunden{}, zappelt{}, blickZappelt{};
    int obenauf = 0, obenaufZappelt = 0;  // jemand steckt in der Schneekugel oder fährt mit
    struct Bewegt { V2 pos, d, blick; float weg = 0; int um = 0, dreh = 0, t = 0; bool mit = false; };
    std::array<Bewegt, 4> bew{};
    void zappeln() {
        for (int i = 0; i < n; i++) {
            auto& p = x.sp[size_t(i)];
            auto& b = bew[size_t(i)];
            const bool mit = (x.spiel.art == SA::Rollen && x.roll.klebt[size_t(i)] > 0) || x.wurfTraegt(i) >= 0;
            const V2 ort = mit && x.spiel.art == SA::Rollen ? p.pos - x.roll.pos : p.pos, d = ort - b.pos;
            if (mit != b.mit || laenge(d) > 1) b = {ort, {}, p.blick, 0, 0, 0, 0, mit};
            if (laenge(d) > .012f) {
                if (laenge(b.d) > 0 && punkt(norm(d), norm(b.d)) < -.5f) b.um += b.weg > ZAPPEL_WEIT, b.weg = 0;
                b.weg += laenge(d);
                b.d = d;
            }
            if (punkt(p.blick, b.blick) < 0) b.dreh++, b.blick = p.blick;
            b.pos = ort;
            if (++b.t < TAKT) continue;
            if (p.z != SZ::Blase) {
                if (i > 0) sekunden[size_t(i)]++, zappelt[size_t(i)] += b.um >= 4, blickZappelt[size_t(i)] += b.dreh >= 4;
                if (mit) obenauf++, obenaufZappelt += b.um >= 4 || b.dreh >= 4;
            }
            b.um = b.dreh = b.t = 0, b.blick = p.blick;
        }
    }

    void tasten() {
        anfang(Art0::Gut, 1);
        while (x.takt < LANG && tick())
            if (mitten(x, j)) zappeln(), dauer++;
        geschafft = x.gewonnen || x.kampfZahl > j.k;
        for (uint32_t saat = 2; saat < 6 && geprueft < AUGENBLICKE; saat++) {
            anfang(Art0::Gut, saat);
            const int alle = std::clamp(dauer / AUGENBLICKE, 20, 150);
            int naechster = alle, rNaechster = 30;
            while (x.takt < LANG) {
                if (mitten(x, j)) {
                    if (geprueft < AUGENBLICKE && --naechster <= 0) naechster = alle / 2 + mensch.z(alle), augenblick();
                    if (rN < AUGENBLICKE && --rNaechster <= 0) rNaechster = 60 + mensch.z(60), eile();
                    Mensch m = mensch;
                    passt(m.druecke(x, 0));
                    if (saat < 4) zappeln();
                }
                if (!tick()) break;
            }
        }
    }

    // 4: Zählt es, ob er mitspielt?
    struct Lauf { bool gut; int t, wert, neu, sterne; };
    Lauf durch(Art0 a, uint32_t saat, bool alleGleich, bool werten) {
        anfang(a, saat, werten);
        std::array<Mensch, 4> m;
        for (uint32_t i = 0; i < 4; i++) m[i] = Mensch{a, saat * 7919 + 3 + i * 101, {}, 0, {}};
        if (alleGleich)
            for (auto& p : x.sp) p.computer = false;
        int neu = 0;
        while (x.takt < LANG && !vorbei(x, j) && neu < 4) {
            E4 e{};
            freunde(x, n, e);
            for (int i = 0; i < (alleGleich ? n : 1); i++) e[size_t(i)] = m[size_t(i)].druecke(x, i);
            x.tick(e);
            for (auto& q : x.ereignisse) neu += q.art == EA::Neustart;
        }
        return {x.gewonnen || x.kampfZahl > j.k, x.takt, werten ? x.wert() : 0, neu, werten && x.gewonnen ? x.sterne() : 0};
    }
    void mitspielen() {
        const bool boss = j.spiel() == SA::Keins, werten = !boss;
        int nichts = 0, nichtsT = 0;
        for (uint32_t q = 1; q < 5; q++)
            if (const Lauf l = durch(Art0::Nichts, q, true, false); l.gut) nichts++, nichtsT += l.t;
        if (nichts) sag(nichts > 1 ? 2 : 1, 6 + float(nichts), f("Nichtstun gewinnt %d von 4 Mal (%d s)", nichts, nichtsT / nichts / TAKT));
        int wild = 0, wildT = 0, wildS = 0;
        for (uint32_t q = 5; q < 9; q++)
            if (const Lauf l = durch(Art0::Wild, q, true, werten); l.gut) wild++, wildT += l.t, wildS += l.sterne;
        int gut = 0, gutT = 0, gutS = 0;
        for (uint32_t q = 5; q < 8; q++)
            if (const Lauf l = durch(Art0::Gut, q, false, werten); l.gut) gut++, gutT += l.t, gutS += l.sterne;
        const double wS = wild ? double(wildS) / wild : 0, gS = gut ? double(gutS) / gut : 0;
        notiz(f("nichts %d/4, wild %d/4 (%d s, %.1f Sterne), gut %d/3 (%d s, %.1f Sterne)", nichts, wild, wild ? wildT / wild / TAKT : 0, wS, gut, gut ? gutT / gut / TAKT : 0, gS));
        if (wild >= 3 && !boss && gut && wildT / wild < 1.35f * float(gutT) / float(gut) && wS > gS - .9) sag(  // schaffen darf es jedes Kind, drei Sterne soll es dafür nicht geben
            1, 4 + float(wild), f("blindes Hämmern ist fast so gut wie spielen: gewinnt %d von 4 Mal in %d s, gut gespielt %d s", wild, wildT / wild / TAKT, gut ? gutT / gut / TAKT : 0));
        if (!gut) sag(1, 7, "der gute Computerspieler schafft es in 3 Versuchen nie");
        if (n < 2) return;
        // Held 0 spielt gut oder tut nichts, die Freunde spielen immer gleich gut
        double t[2]{}, wert[2]{}, ok[2]{};
        for (uint32_t q = 11; q < 11 + PAARE; q++)
            for (int k = 0; k < 2; k++) {
                const Lauf l = durch(k ? Art0::Nichts : Art0::Gut, q, false, werten);
                t[k] += l.t, wert[k] += l.wert, ok[k] += l.gut;
            }
        const bool strecke = werten && wertRegel(j.spiel()).art != WA::Zeit;
        const double mehrZeit = t[0] > 0 ? t[1] / t[0] - 1 : 0, mehrWert = strecke && wert[1] > 0 ? wert[0] / wert[1] - 1 : strecke && wert[0] > 0 ? 1 : 0;
        notiz(f("Held 0 gut statt nichts: %.0f %% schneller, Punkte %+.0f %%, geschafft %.0f statt %.0f von %d", 100 * mehrZeit, 100 * mehrWert, ok[0], ok[1], PAARE));
        if (mehrZeit < EGAL && mehrWert < EGAL && ok[0] <= ok[1]) sag(1, 3, f("egal, ob man mitspielt: %+.0f %% Zeit%s", -100 * mehrZeit, strecke ? f(", %+.0f %% Punkte", 100 * mehrWert).c_str() : ""));
    }

    void urteil() {
        std::string tasten = "Tafel";
        for (int k = 0; k < TASTEN; k++)
            if (j.aufTafel(TN[k])) tasten += std::string(" ") + TN[k];
        notiz(f("%s. Dauer %d s%s, %d Augenblicke, davon %d gesperrt", tasten.c_str(), dauer / TAKT, geschafft ? "" : " (nicht geschafft)", geprueft, gesperrt));
        std::string neben;
        for (size_t k = 0; k < TASTEN; k++) {
            auto &u = ueberall[k], &p = passend[k];
            const bool dran = j.aufTafel(TN[k]);
            notiz(f("%-2s überall stumm %3.0f %% nach %2.0f Takten | im passenden Augenblick %d-mal, stumm %3.0f %% nach %2.0f", TN[k], 100 * u.anteil(), u.mitte(), p.mal, 100 * p.anteil(), p.mitte()));
            // Regel: Eine Taste auf der Tafel muss antworten, wenn sie dran ist. A drückt jedes Kind immer, B auch, wenn es zum Spiel gehört. Alles andere ist Nebensache
            if (dran && p.mal >= 5 && p.anteil() >= STUMM_GELB)
                sag(p.anteil() >= STUMM_ROT ? 2 : 1, 8 * p.anteil() + 2, f("%s bleibt in %.0f %% der Fälle stumm, obwohl es dran ist", TN[k], 100 * p.anteil()));
            else if ((k == TA || (k == TB && dran)) && u.mal >= 10 && u.anteil() >= (dran ? STUMM_GELB : NEBEN_STUMM))
                sag(dran && k == TA && u.anteil() >= STUMM_ROT ? 2 : 1, 5 * u.anteil() + 1, f("%s%s bleibt in %.0f %% der Augenblicke stumm", TN[k], dran ? "" : " (nicht auf der Tafel)", 100 * u.anteil()));
            else if (u.mal && u.anteil() > .5f) neben += std::string(neben.empty() ? "" : ", ") + TN[k];
            auto& q = dran && p.mal >= 5 ? p : u;
            if ((dran || k == TA) && q.nach.size() >= 5 && q.mitte() > PROMPT)
                sag(q.mitte() > TRAEGE ? (dran ? 2 : 1) : q.mitte() > 1.5f * PROMPT ? 1 : 0, q.mitte() / 6, f("%s antwortet erst nach %.0f Takten (%.2f s)", TN[k], q.mitte(), q.mitte() / TAKT));
        }
        if (!neben.empty()) notiz("nebenbei meistens stumm: " + neben);
        if (geprueft >= 10 && float(gesperrt) > GESPERRT * float(geprueft)) sag(1, 3 + 3 * float(gesperrt) / float(geprueft), f("in %d %% der Zeit wirkt keine einzige Eingabe", 100 * gesperrt / geprueft));
        // Fährt er auf einer Schiene (nur hoch und runter), zählt nur, ob es die richtige Seite ist
        float xx = 0, zz = 0, xz = 0;
        for (auto& [ri, da] : lief) xx += da.x * da.x, zz += da.z * da.z, xz += da.x * da.z;
        const float w0 = .5f * std::atan2(2 * xz, xx - zz), gross = .5f * (xx + zz + std::sqrt((xx - zz) * (xx - zz) + 4 * xz * xz)), klein = xx + zz - gross;
        const V2 achse{cosf(w0), sinf(w0)};
        const bool schiene = !lief.empty() && klein < .04f * gross;
        for (auto& [ri, da] : lief) {
            if (schiene && std::fabs(punkt(ri, achse)) < .5f) continue;
            const float g = schiene ? (punkt(da, achse) * punkt(ri, achse) > 0 ? 0.f : 180.f) : grad(da, ri);
            schiefN++, schief.push_back(g), verkehrt += g > 120;
        }
        if (schiene) notiz(f("bewegt sich nur auf einer Linie (%.1f, %.1f)", achse.x, achse.z));
        notiz(f("Stick stumm %.0f %% nach %.0f Takten, %.0f Grad daneben, verkehrt %d/%d, rutscht %.2f m", 100 * stick.anteil(), stick.mitte(), mittel(schief), verkehrt, schiefN, mittel(rutscht)));
        if (schiefN >= 12) {
            const float g = mittel(schief), r = mittel(rutscht);
            if (g > SCHIEF_GELB) sag(g > SCHIEF_ROT ? 2 : 1, g / 10, f("er läuft %.0f Grad neben der Stickrichtung", g));
            if (verkehrt * 5 > schiefN) sag(2, 6, f("der Stick lenkt verkehrt herum (%d von %d)", verkehrt, schiefN));
            if (r > RUTSCHT && j.spiel() != SA::Loren) sag(1, r, f("rutscht nach dem Loslassen %.1f m weiter", r));  // die Lore fährt das angefangene Gleis zu Ende
        }
        if (stick.nach.size() >= 10 && stick.mitte() > 1.5f * PROMPT) sag(stick.mitte() > TRAEGE ? 2 : 1, stick.mitte() / 6, f("der Stick wirkt erst nach %.0f Takten", stick.mitte()));
        if (wurfSchief.size() >= 8) {
            const float g = mittel(wurfSchief);
            const auto weit = std::count_if(wurfSchief.begin(), wurfSchief.end(), [](float q) { return q > 45; });
            notiz(f("Wurf %d-mal, %.0f Grad neben dem Blick, %d-mal über 45", int(wurfSchief.size()), g, int(weit)));
            const float a = float(weit) / float(wurfSchief.size());
            if (g > SCHIEF_GELB || a > STUMM_ROT) sag(g > SCHIEF_ROT || a > STUMM_ROT ? 2 : 1, 5 + 4 * a, f("der Wurf geht nicht dorthin, wohin er schaut: %.0f Grad daneben, %d von %d über 45", g, int(weit), int(wurfSchief.size())));
        }
        if (rN >= 8) {
            const double r = mitR / ohneR;
            notiz(f("R: %.2f-mal so schnell, %d Messungen, davon %d deutlich langsamer", r, rN, rLangsamer));
            if (r < R_BREMST) sag(r < .8 || j.aufTafel("R") || faehrt(j.spiel()) ? 2 : 1, float(8 - 4 * r), f("R bremst: nur %.2f-mal so schnell wie ohne", r));
            else if (j.aufTafel("R") && r < R_SCHNELLER) sag(1, 3, f("R soll schneller machen, bringt aber nur %.2f-mal", r));
        }
        std::string was;
        for (auto& [k, m] : warum) was += f(" %d:%d", k, m);
        notiz(f("%d Treffer (%s ), %d unvermeidbar, %d nur früh zu vermeiden. %d Berührungen, die nichts zerbrach, davon %d ohne Folge", treffer, was.c_str(), unfair, knapp, stoesse, ohneFolgeMal));
        if (treffer >= UNFAIR_AB && !(n > 1 && gemeinsam(j.spiel()))) {
            const float a = float(unfair) / float(treffer);
            if (a >= UNFAIR_GELB) sag(a >= UNFAIR_ROT ? 2 : 1, 4 + 4 * a, f("%d von %d Treffern waren %d s vorher nicht mehr zu vermeiden", unfair, treffer, vorlauf(j.spiel()) / TAKT));
        }
        for (auto& [k, q] : ohneFolge)
            sag(q.first > 1 ? 2 : 1, 7, f("%d-mal mitten durch %s, ohne dass etwas passiert", q.first, q.second.c_str()));
        int sek = 0, um = 0, dreh = 0;
        for (size_t i = 1; i < 4; i++) sek += sekunden[i], um += zappelt[i], dreh += blickZappelt[i];
        if (sek > 20) {
            const float a = float(um) / float(sek), b = float(dreh) / float(sek);
            notiz(f("Freunde zappeln in %.0f %% der Sekunden, drehen sich hin und her in %.0f %%", 100 * a, 100 * b));
            if (const float m = std::max(a, b); m >= ZAPPEL_GELB && j.spiel() != SA::Zaehne) sag(m >= ZAPPEL_ROT ? 2 : 1, 3 + 10 * m, f("Computerfreunde %s in %.0f %% der Sekunden", a >= b ? "zappeln hin und her" : "drehen sich hin und her", 100 * m));
        }
        if (obenauf >= 3) {
            notiz(f("getragen %d s, zappelt %d s", obenauf, obenaufZappelt));
            if (obenaufZappelt * 5 > obenauf) sag(2, 6, f("wer getragen wird, zappelt (%d von %d s)", obenaufZappelt, obenauf));
        }
        std::stable_sort(z.g.begin(), z.g.end(), [](auto& a, auto& b) { return a.schwere != b.schwere ? a.schwere > b.schwere : a.wie > b.wie; });
    }
    Zeugnis alles() {
        tasten();
        for (uint32_t q = 21; q < 25; q++) pechvogel(Art0::Schussel, q);
        if (faehrt(j.spiel()) || gemeinsam(j.spiel()))
            for (uint32_t q = 31; q < 35; q++) pechvogel(Art0::Rammbock, q);
        mitspielen();
        urteil();
        z.kopf = f("%-4s %-14s %d Sp.", j.plan.nummer.c_str(), j.name().c_str(), n);
        return z;
    }
};

int main(int c, char** v) {
    if (c < 2) return puts("Aufruf: messe_zeugnis <Level|alle|Spiel> [Spieler, 0 = wenige und vier] [Stufe 0 bis 3]"), 1;
    w = Werte::lade(lies("data/werte.json"));
    genau = getenv("GENAU"), spur = getenv("SPUR") ? atoi(getenv("SPUR")) : 0;
    liesTafel();
    const std::string nur = v[1];
    const int spieler = c > 2 ? atoi(v[2]) : 0;
    const Stufe st = Stufe(c > 3 ? atoi(v[3]) : 1);
    std::vector<Platz> plaetze;
    std::vector<std::string> d;
    for (auto& q : std::filesystem::directory_iterator("data"))
        if (q.path().filename().string().rfind("level-", 0) == 0) d.push_back(q.path().string());
    std::sort(d.begin(), d.end());
    for (auto& q : d) {
        const LevelPlan p = LevelPlan::lade(lies(q), q);
        if (p.arena) continue;  // dort gelten andere Regeln, eigene Prüfungen
        for (int k = 0; k < int(p.kampf.size()); k++) {
            const Platz j{p, k};
            if (j.spiel() == SA::Keins && j.boss() == BA::Keiner) continue;
            if (nur == "alle" || nur == p.nummer || nur == j.name()) plaetze.push_back(j);
        }
    }
    std::vector<std::pair<const Platz*, int>> auf;
    for (auto& p : plaetze) {
        const int wenig = p.plan.zuZweit() ? 2 : 1;
        if (spieler) auf.push_back({&p, std::max(spieler, wenig)});
        else auf.push_back({&p, wenig}), auf.push_back({&p, 4});
    }
    std::vector<Zeugnis> aus(auf.size());
    std::vector<char> da(auf.size());
    std::atomic<size_t> nr{0};
    std::mutex m;
    size_t gedruckt = 0;
    static const char* const AMPEL[3] = {"grün", "GELB", "ROT "};
    auto arbeit = [&] {
        for (size_t q; (q = nr++) < auf.size();) {
            auto messer = std::make_unique<Messer>(*auf[q].first, auf[q].second, st);
            Zeugnis z = messer->alles();
            std::lock_guard<std::mutex> l(m);
            aus[q] = std::move(z), da[q] = 1;
            for (; gedruckt < aus.size() && da[gedruckt]; gedruckt++) {
                auto& a = aus[gedruckt];
                std::string t = f("%s %s ", AMPEL[a.ampel()], a.kopf.c_str());
                int k = 0;
                for (auto& g : a.g)
                    if (g.schwere && k < 3) t += (k++ ? " · " : "") + g.text;
                puts(t.c_str());
                if (genau) {
                    for (auto& g : a.g) printf("      %d %s\n", g.schwere, g.text.c_str());
                    printf("%s", a.mehr.c_str());
                }
                fflush(stdout);
            }
        }
    };
    const int faeden = getenv("FAEDEN") ? std::max(1, atoi(getenv("FAEDEN"))) : 2;
    std::vector<std::thread> th;
    for (int k = 1; k < faeden; k++) th.emplace_back(arbeit);
    arbeit();
    for (auto& t : th) t.join();
    int zahl[3]{};
    for (auto& a : aus) zahl[a.ampel()]++;
    printf("Übersicht: %d rot, %d gelb, %d grün (grün heißt nur: nichts Auffälliges gemessen)\n", zahl[2], zahl[1], zahl[0]);
    for (auto& a : aus)
        if (a.ampel() == 2) printf("  rot: %s\n", a.kopf.c_str());
}
