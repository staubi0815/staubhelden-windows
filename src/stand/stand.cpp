#include "stand.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <json.hpp>
namespace stand {
using json = nlohmann::json;
constexpr int FASSUNG = 1;
static const std::string KOPF = "lichtental ";

int Stand::noten() const {
    return int(std::count_if(level.begin(), level.end(), [](auto& l) { return l.second.ziele[1]; }));
}
bool Stand::geschafft(const std::string& nummer) const {
    auto l = level.find(nummer);
    return l != level.end() && l->second.geschafft;
}
bool Stand::frei(int held) const { return held < 3 || (held == 3 ? geschafft("2-5") : geschafft("4-5")); }
bool Stand::kleidFrei(int k) const {
    if (k == 1) return geschafft("1-5");
    if (k == 2) return geschafft("2-5");
    if (k == 3) return noten() >= NOTEN_FUER_STERNE;
    if (k == 4) return std::any_of(level.begin(), level.end(), [](auto& l) { return l.second.stufe == 3; });
    return k == 0;
}
int Stand::kleider() const {
    int n = 0;
    for (int k = 1; k <= KLEIDER; k++) n += kleidFrei(k);
    return n;
}
void Stand::merke(const std::string& nummer, const std::array<bool, 3>& ziele, int schwer) {
    auto& l = level[nummer];
    for (int i = 0; i < 3; i++) l.ziele[i] = l.ziele[i] || ziele[i];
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
    return n >= 10 && n % 10 <= 3 ? n : 0;
}
bool Stand::arenaHalt(int schwer, int wert) {
    if (wert == arenaWeiter(schwer)) return false;
    best["arena_weiter"][size_t(std::clamp(schwer, 0, 3))] = wert;
    return true;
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
           {"zuletzt", s.zuletzt}, {"gesehen", s.gesehen}, {"level", json::object()}, {"platz", json::array()}};
    for (auto& [n, l] : s.level) j["level"][n] = {{"geschafft", l.geschafft}, {"ziele", l.ziele}, {"stufe", l.stufe}};
    for (auto& p : s.platz)
        j["platz"].push_back({{"held", p.held}, {"wahl", p.wahl}, {"engel", p.engel}, {"kleid", p.kleid}, {"tasche", p.tasche}, {"item", p.item}});
    j["best"] = s.best;
    const auto& u = s.wunsch;
    j["wunsch"] = {{"musik", u.musik}, {"klang", u.klang}, {"wackeln", u.wackeln}, {"ruettel", u.ruettel}, {"zeichen", u.zeichen}, {"tafeln", u.tafeln}};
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
            s.level[k] = {v.at("geschafft"), v.at("ziele"), std::clamp(v.at("stufe").get<int>(), -1, 3)};
        if (auto b = j.find("best"); b != j.end())  // seit 0.34
            for (auto& [k, v] : b->items())
                for (size_t n = 0; n < v.size() && n < 4; n++) s.best[k][n] = std::max(0, v[n].get<int>());
        if (auto o = j.find("wunsch"); o != j.end()) {  // seit 0.36.3
            auto& u = s.wunsch;
            u.musik = std::clamp(o->value("musik", 10), 0, 10), u.klang = std::clamp(o->value("klang", 10), 0, 10);
            u.wackeln = std::clamp(o->value("wackeln", 2), 0, 2), u.ruettel = std::clamp(o->value("ruettel", 2), 0, 2);
            u.zeichen = o->value("zeichen", false), u.tafeln = o->value("tafeln", true);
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
        }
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
