#include "stand.h"
#include "../sim/sim.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <json.hpp>
namespace stand {
using json = nlohmann::json;
constexpr int FASSUNG = 1;
static const std::string KOPF = "lichtental ";

int Level::auf(int schwer) const {
    int n = 0;
    for (size_t s = size_t(std::clamp(schwer, 0, 3)); s < je.size(); s++) n |= je[s];
    return n;
}
int Stand::wertAuf(const std::string& eintrag, int schwer) const {
    int n = 0;
    for (int s = std::clamp(schwer, 0, 3); s < 4; s++) n = std::max(n, wert(eintrag, s));
    return n;
}
int Stand::noten() const {
    return int(std::count_if(level.begin(), level.end(), [](auto& l) { return l.second.ziele[1]; }));
}
bool Stand::geschafft(const std::string& nummer) const {
    auto l = level.find(nummer);
    return l != level.end() && l->second.geschafft;
}
void Stand::allesOffen(const std::string& nummer) {
    if (nummer.size() != 3 || ((nummer[0] < '1' || nummer[0] > '9') && nummer[0] != 'W')) return;
    auto& l = level[nummer];
    alleKleider = true;
    l.geschafft = true, l.je[0] |= 1;
    if (nummer[0] < '7') l.ziele = {true, true, true}, l.je[0] = 7;
    if (!tor[0]) tor = {true, true, true}, diamanten = std::max(diamanten, 2000);
}
int Stand::gelernt() const { return int(std::count_if(std::begin(sim::LERN_NACH), std::end(sim::LERN_NACH), [&](const char* n) { return geschafft(n); })); }
bool Stand::goldDa(int teil) const { return geschafft("W-" + std::to_string(teil + 1)); }
int Stand::goldTraegt(int held) const {
    int n = 0;
    for (int t = 0; t < GOLDTEILE; t++) n |= int(goldDa(t) && !(goldAus[size_t(held)] >> t & 1)) << t;
    return n;
}
bool Stand::frei(int held) const { return held < 3 || (held == 3 ? geschafft("2-5") : geschafft("4-5")); }
int Stand::waffen(int held) const { return alleWaffen || held >= 3 || geschafft("2-5") ? 3 : geschafft("1-5") ? 2 : 1; }  // Tamo und Klapper kommen erst später dazu
int Stand::waffe(int p) const {
    const auto& q = platz[size_t(p)];
    const int g = q.wahl[size_t(q.held)];
    return g < 0 ? (geschafft("1-1") ? 0 : -1) : std::min(g, waffen(q.held) - 1);
}
bool Stand::packe(int p, int item) {
    auto& m = platz[size_t(p)].mit;
    for (int& q : m)
        if (q == item) {
            q = -1;
            if (m[0] < 0) std::swap(m[0], m[1]);
            if (m[0] >= 0) platz[size_t(p)].item = m[0];  // in der Hand liegt nur, was dabei ist
            return false;
        }
    if (m[0] < 0) m[0] = item;
    else if (m[1] < 0) m[1] = item;
    else m[0] = m[1], m[1] = item;
    platz[size_t(p)].item = item;
    return true;
}
Tor Stand::torStand(int nr) const {
    Tor t;
    const int welt[3] = {7, 8, 9}, ab[3] = {1, 7, 8};  // Welt 8 und 9 schauen auf alle Sterne, aber auf Schwer nur auf die Welt davor
    for (int a = 1; a < welt[nr]; a++)
        for (int b = 1; b <= 5; b++) {
            const std::string n = std::to_string(a) + "-" + std::to_string(b);
            const auto l = level.find(n);
            const int s = l == level.end() ? 0 : l->second.ziele[0] + l->second.ziele[1] + l->second.ziele[2];
            t.sterne += s, t.schwer += a >= ab[nr] && l != level.end() && l->second.stufe >= 2;
            if (s < 3 && t.fehlt.empty()) t.fehlt = n;
        }
    t.offen = tor[size_t(nr)] || t.sterne >= TOR_STERNE[nr] || t.schwer >= TOR_LEVEL[nr] || geschafft(std::to_string(welt[nr]) + "-1");  // wer schon drüben war, bleibt es
    return t;
}
bool Stand::torPruefen() {
    bool neu = false;
    for (int n = 0; n < TORE_DA; n++)
        if (!tor[size_t(n)] && torStand(n).offen) tor[size_t(n)] = neu = true;
    return neu;
}
int Stand::plaetze() const { return !tor[0] ? 0 : 1 + geschafft("7-3") + geschafft("7-5"); }
int Stand::preis(int stein) const { return steine[size_t(stein)] >= STEIN_STUFEN ? 0 : STEIN_PREIS[steine[size_t(stein)]]; }
bool Stand::kaufe(int stein) {
    const int p = preis(stein);
    if (!tor[0] || !p || p > diamanten) return false;
    diamanten -= p, steine[size_t(stein)]++;
    return true;
}
bool Stand::stecke(int held, int platz, int stein) {
    auto& t = traegt[size_t(held)];
    if (platz < 0 || platz >= plaetze() || stein >= STEINE || (stein >= 0 && !steine[size_t(stein)])) return false;
    if (stein >= 0)
        for (int& q : t)
            if (q == stein) q = t[size_t(platz)];
    t[size_t(platz)] = stein;
    return true;
}
int Stand::anlegen(int held, int stein) {
    const int n = plaetze();
    if (stein < 0 || stein >= STEINE || !steine[size_t(stein)] || !n) return 0;
    auto& t = traegt[size_t(held)];
    if (auto da = std::find(t.begin(), t.end(), stein); da != t.end()) {  // die anderen rücken auf
        std::rotate(da, da + 1, t.end()), t.back() = -1;
        return 2;
    }
    if (auto frei = std::find(t.begin(), t.begin() + n, -1); frei != t.begin() + n) return *frei = stein, 1;
    std::rotate(t.begin(), t.begin() + 1, t.begin() + n), t[size_t(n - 1)] = stein;
    return 1;
}
std::array<int, STEINE> Stand::stufen(int held) const {
    std::array<int, STEINE> n{};
    for (int k = 0; k < plaetze(); k++)
        if (const int s = traegt[size_t(held)][size_t(k)]; s >= 0) n[size_t(s)] = steine[size_t(s)];
    return n;
}
Stand::Weg Stand::kleidWeg(int k) const {
    if (k == 1) return {geschafft("1-5"), 1};
    if (k == 2) return {geschafft("2-5"), 1};
    if (k == 3) return {noten(), NOTEN_FUER_STERNE};
    if (k == 4) return {std::any_of(level.begin(), level.end(), [](auto& l) { return l.second.stufe == 3 && l.first[0] != 'W'; }), 1};
    if (k >= 5 && k <= 8)  // die Geschichte bis zum Drachen, spätere Welten zählen nicht: So bleibt das Ziel, wo es ist
        return {int(std::count_if(level.begin(), level.end(), [&](auto& l) { return l.first[0] >= '1' && l.first[0] <= '6' && (l.second.auf(k - 5) & 1); })), KLEID_LEVEL};
    if (k == 9) {
        int n = 0;
        for (auto& [name, v] : best)
            if (name.ends_with("_2_s")) n += std::min(3, wertAuf(name, 0));  // je Spiel das beste Ergebnis. Die alten Sterne ohne _2 zählen nicht mehr
        return {n, KLEID_STERNE};
    }
    if (k == 10) return {wertAuf("arena", 0), KLEID_WELLEN};
    return {k == 0, 1};
}
bool Stand::kleidFrei(int k) const {
    const Weg w = kleidWeg(k);
    return w.hat >= w.soll || (alleKleider && k > 0 && k <= KLEIDER);
}
int Stand::kleider() const {
    int n = 0;
    for (int k = 1; k <= KLEIDER; k++) n += kleidFrei(k);
    return n;
}
void Stand::merke(const std::string& nummer, const std::array<bool, 3>& ziele, int schwer) {
    auto& l = level[nummer];
    for (int i = 0; i < 3; i++) l.ziele[i] = l.ziele[i] || ziele[i], l.je[size_t(std::clamp(schwer, 0, 3))] |= ziele[i] << i;
    if (ziele[0]) l.geschafft = true, l.stufe = std::max(l.stufe, schwer);
}
bool Stand::rekord(const std::string& spiel, int schwer, int takte) {
    int& b = best[spiel][size_t(std::clamp(schwer, 0, 3))];
    if (takte <= 0 || (b && b <= takte)) return false;
    b = takte;
    return true;
}
static bool groesser(std::map<std::string, std::array<int, 4>>& best, const std::string& name, int schwer, int wert) {
    int& b = best[name][size_t(std::clamp(schwer, 0, 3))];
    if (wert <= b) return false;
    b = wert;
    return true;
}
bool Stand::punkte(const std::string& spiel, int schwer, int wert) { return groesser(best, spiel + "_p", schwer, wert); }
bool Stand::sterneMerke(const std::string& spiel, int schwer, int n) { return groesser(best, spiel + "_s", schwer, n); }
int Stand::wert(const std::string& eintrag, int schwer) const {
    const auto i = best.find(eintrag);
    return i == best.end() ? 0 : std::max(0, i->second[size_t(std::clamp(schwer, 0, 3))]);
}
int Stand::arena(int schwer) const {
    const auto i = best.find("arena");
    return i == best.end() ? 0 : std::max(0, i->second[size_t(std::clamp(schwer, 0, 3))]);
}
int Stand::arenaWeiter(int schwer) const {
    const auto i = best.find("arena_weiter");
    const int n = i == best.end() ? 0 : i->second[size_t(std::clamp(schwer, 0, 3))];
    return n >= 10 ? n : 0;
}
bool Stand::arenaHalt(int schwer, int wert) {
    if (wert == arenaWeiter(schwer)) return false;
    best["arena_weiter"][size_t(std::clamp(schwer, 0, 3))] = wert;
    return true;
}
std::array<int, 3> Stand::arenaPfad(int schwer, int held) const {
    const int n = wert("arena_weg" + std::to_string(held), schwer);  // je Weg 0 bis 12
    return {n % 13, n / 13 % 13, std::min(n / 169, 12)};
}
void Stand::arenaPfad(int schwer, int held, const std::array<int, 3>& stufen) {
    best["arena_weg" + std::to_string(held)][size_t(std::clamp(schwer, 0, 3))] = stufen[0] + 13 * stufen[1] + 169 * stufen[2];
}
bool Stand::arenaMerke(int schwer, int wellen) {  // hier zählt das Größere
    if (wellen <= arena(schwer)) return false;
    best["arena"][size_t(std::clamp(schwer, 0, 3))] = wellen;
    return true;
}
static std::string summe(const std::string& t) {  // FNV-1a
    uint64_t h = 1469598103934665603ull;
    for (unsigned char c : t) h = (h ^ c) * 1099511628211ull;
    char z[20];
    snprintf(z, sizeof z, "%016llx", (unsigned long long)h);
    return z;
}
std::string alsText(const Stand& s) {
    json j{{"fassung", FASSUNG},   {"zaehler", s.zaehler}, {"stufe", s.stufe},        {"musik", s.musik},
           {"zuletzt", s.zuletzt}, {"gesehen", s.gesehen}, {"waffen", s.alleWaffen}, {"gold_aus", s.goldAus}, {"level", json::object()}, {"platz", json::array()}};
    for (auto& [n, l] : s.level) j["level"][n] = {{"geschafft", l.geschafft}, {"ziele", l.ziele}, {"stufe", l.stufe}, {"je", l.je}};
    for (auto& p : s.platz)
        j["platz"].push_back({{"held", p.held}, {"wahl", p.wahl}, {"engel", p.engel}, {"kleid", p.kleid}, {"tasche", p.tasche}, {"item", p.item}, {"mit", p.mit}});
    j["best"] = s.best;
    j["steine"] = {{"tor", s.tor}, {"diamanten", s.diamanten}, {"stufe", s.steine}, {"traegt", s.traegt}, {"gesehen", s.ladenGesehen}};
    const auto& u = s.wunsch;
    j["wunsch"] = {{"musik", u.musik}, {"klang", u.klang}, {"wackeln", u.wackeln}, {"ruettel", u.ruettel}, {"zeichen", u.zeichen}, {"hilfen", u.hilfen}, {"tafeln", u.hilfen < 2}, {"zahlen", u.zahlen}, {"aufnahme", u.aufnahme}};
    std::string t = j.dump(1) + "\n";
    return KOPF + summe(t) + "\n" + t;
}
std::optional<Stand> ausText(const std::string& t) {
    size_t n = t.find('\n');
    if (n == std::string::npos || t.compare(0, KOPF.size(), KOPF)) return {};
    std::string rest = t.substr(n + 1);
    if (t.substr(KOPF.size(), n - KOPF.size()) != summe(rest)) return {};
    try {
        auto j = json::parse(rest);
        if (j.at("fassung") != FASSUNG) return {};
        Stand s;
        s.zaehler = j.at("zaehler");
        s.stufe = std::clamp(j.at("stufe").get<int>(), 0, 3);
        s.musik = j.at("musik");
        s.zuletzt = j.at("zuletzt");
        s.gesehen = std::clamp(j.value("gesehen", 0), 0, KLEIDER);  // gibt es seit 0.14
        for (auto& [k, v] : j.at("level").items())
{
            auto& l = s.level[k] = {v.at("geschafft"), v.at("ziele"), std::clamp(v.at("stufe").get<int>(), -1, 3), {}};
            if (auto je = v.find("je"); je != v.end()) {
                for (size_t n = 0; n < je->size() && n < l.je.size(); n++) l.je[n] = je->at(n).get<int>() & 7;
                continue;
            }
            // Bis 0.63 stand nur da, wie schwer es höchstens war, die Sterne kamen aus allen Stufen zusammen. Sie zählen darum höchstens für Mittel
            if (l.geschafft) l.je[size_t(std::max(0, l.stufe))] |= 1;
            for (int i = 0; i < 3; i++) l.je[size_t(std::clamp(l.stufe, 0, 1))] |= l.ziele[size_t(i)] << i;
        }
        if (auto b = j.find("best"); b != j.end())  // seit 0.34
            for (auto& [k, v] : b->items())
                for (size_t n = 0; n < v.size() && n < 4; n++) s.best[k][n] = std::max(0, v[n].get<int>());
        if (auto o = j.find("wunsch"); o != j.end()) {  // seit 0.36.3
            auto& u = s.wunsch;
            u.musik = std::clamp(o->value("musik", 10), 0, 10), u.klang = std::clamp(o->value("klang", 10), 0, 10);
            u.wackeln = std::clamp(o->value("wackeln", 2), 0, 2), u.ruettel = std::clamp(o->value("ruettel", 2), 0, 2);
            u.zeichen = o->value("zeichen", false), u.hilfen = std::clamp(o->value("hilfen", o->value("tafeln", true) ? 0 : 2), 0, 2), u.zahlen = std::clamp(o->value("zahlen", 1), 0, 2), u.aufnahme = o->value("aufnahme", true);
        }
        if (auto o = j.find("steine"); o != j.end()) {  // seit 0.51
            const auto t = o->value("tor", std::vector<bool>{});
            for (size_t n = 0; n < t.size() && n < s.tor.size(); n++) s.tor[n] = t[n];
            s.diamanten = std::clamp(o->value("diamanten", 0), 0, 9999), s.ladenGesehen = o->value("gesehen", false);
            const auto k = o->value("stufe", std::vector<int>{});
            for (size_t n = 0; n < k.size() && n < s.steine.size(); n++) s.steine[n] = std::clamp(k[n], 0, STEIN_STUFEN);
            const auto h = o->value("traegt", std::vector<std::vector<int>>{});
            for (size_t a = 0; a < h.size() && a < s.traegt.size(); a++)
                for (size_t n = 0; n < h[a].size() && n < PLAETZE; n++) s.traegt[a][n] = h[a][n] < STEINE && h[a][n] >= 0 && s.steine[size_t(h[a][n])] ? h[a][n] : -1;
        }
        for (size_t i = 0; i < 4; i++) {
            auto& v = j.at("platz").at(i);
            auto& p = s.platz[i];
            p.held = std::clamp(v.at("held").get<int>(), 0, 4);
            auto& wahl = v.at("wahl");  // bis 0.12 waren es nur drei Helden
            for (size_t n = 0; n < wahl.size() && n < p.wahl.size(); n++) p.wahl[n] = wahl[n];
            for (int& w : p.wahl) w = std::clamp(w, -1, 2);
            p.engel = v.at("engel");
            if (auto k = v.find("kleid"); k != v.end())  // seit 0.14
                for (size_t n = 0; n < k->size() && n < p.kleid.size(); n++) p.kleid[n] = k->at(n);
            for (int& k : p.kleid) k = std::clamp(k, 0, KLEIDER);
            if (auto k = v.find("tasche"); k != v.end())  // seit 0.33
                for (size_t n = 0; n < k->size() && n < p.tasche.size(); n++) p.tasche[n] = std::clamp(k->at(n).get<int>(), 0, 9);
            p.item = std::clamp(v.value("item", 0), 0, TASCHE - 1);
            p.mit = {p.item, -1};
            if (auto k = v.find("mit"); k != v.end())  // seit 0.69
                for (size_t n = 0; n < k->size() && n < MIT; n++) p.mit[n] = std::clamp(k->at(n).get<int>(), -1, TASCHE - 1);
            else  // vorher war alles dabei: das Gewählte und das Erste, von dem noch etwas da ist
                for (int n = 0; n < TASCHE && p.mit[1] < 0; n++)
                    if (n != p.item && p.tasche[size_t(n)]) p.mit[1] = n;
            if (p.mit[0] == p.mit[1]) p.mit[1] = -1;
        }
        if (auto g = j.find("gold_aus"); g != j.end())  // seit 0.71
            for (size_t n = 0; n < g->size() && n < s.goldAus.size(); n++) s.goldAus[n] = g->at(n).get<int>() & 31;
        s.alleWaffen = j.value("waffen", std::any_of(s.platz.begin(), s.platz.end(), [](auto& p) { return std::any_of(p.wahl.begin(), p.wahl.end(), [](int g) { return g >= 0; }); }));
        return s;
    } catch (const std::exception&) {
        return {};
    }
}
static std::optional<std::string> lies(const std::string& d) {
    FILE* f = fopen(d.c_str(), "rb");
    if (!f) return {};
    std::string t;
    char z[1024];
    for (size_t n; (n = fread(z, 1, sizeof z, f)) > 0 && t.size() < 1 << 20;) t.append(z, n);
    fclose(f);
    return t;
}
Stand Ablage::lade() {
    std::optional<Stand> s[2];
    hinweis.clear();
    for (int i = 0; i < 2; i++)
        if (auto t = lies(datei(i))) {
            s[i] = ausText(*t);
            if (s[i]) continue;
            // Unlesbares nie einfach überschreiben: Vielleicht stammt es aus einer neueren Fassung
            hinweis += "Spielstand unlesbar: " + datei(i) + "\n";
            if (FILE* f = fopen((datei(i) + ".alt").c_str(), "wb")) {
                fwrite(t->data(), 1, t->size(), f);
                fclose(f);
            }
        }
    int neu = !s[0] || (s[1] && s[1]->zaehler > s[0]->zaehler) ? 1 : 0;
    naechste = 1 - neu;
    if (!s[neu]) return naechste = 0, Stand{};
    return *s[neu];
}
bool Ablage::sichere(Stand& s) {
    Stand neu = s;
    neu.zaehler++;
    std::string t = alsText(neu), d = datei(naechste);
    FILE* f = fopen(d.c_str(), "wb");
    if (!f) return false;
    bool gut = fwrite(t.data(), 1, t.size(), f) == t.size();
    gut = fclose(f) == 0 && gut;
    if (!gut || lies(d) != t) return false;  // die andere Datei bleibt unberührt, beim nächsten Mal neuer Versuch
    s = neu;
    naechste = 1 - naechste;
    return true;
}
bool Ablage::neuAnfangen(Stand& s) {
    if (!s.level.empty() || !s.best.empty()) {  // ein leerer Stand darf den aufgehobenen nicht verdrängen
        const std::string t = alsText(s), d = ordner + "spielstand-alt.txt";
        FILE* f = fopen(d.c_str(), "wb");
        if (!f) return false;
        const bool gut = fwrite(t.data(), 1, t.size(), f) == t.size();
        if (fclose(f) != 0 || !gut || lies(d) != t) return false;
    }
    Stand neu;
    neu.zaehler = s.zaehler, neu.stufe = s.stufe, neu.musik = s.musik, neu.wunsch = s.wunsch;
    for (int i = 0; i < 4; i++) neu.platz[size_t(i)].held = i % 3;  // nicht alle als Runa
    if (!sichere(neu)) return false;
    s = neu;
    return true;
}
}  // namespace stand
