#include "sim.h"
#include <json.hpp>
#include <stdexcept>
namespace sim {
Werte Werte::lade(const std::string& text) {
    try {
        auto j = nlohmann::json::parse(text);
        Werte w;
        const char* hn[HELDEN] = {"ritter", "magier", "schuetze", "schnitzer", "klapper"};
        for (int i = 0; i < ARTEN; i++) {
            auto& g = j.at("gegner").at(GEGNER_NAMEN[i]);
            w.gegner[i] = {g.at("leben"), g.at("schaden"), g.at("ansage"),
                           g.at("pause"), g.at("tempo"),   g.at("reichweite")};
            if (w.gegner[i].leben <= 0) throw std::runtime_error("Leben muss größer als 0 sein");
            w.auf.gegner[i] = j.at("aufstieg").at("punkte").at(GEGNER_NAMEN[i]);
        }
        for (int i = 0; i < BOSSE; i++) {
            auto& b = j.at("bosse").at(BOSS_NAMEN[i]);
            w.boss[i] = {b.at("name"), b.at("leben"), b.at("schaden"), b.at("punkte"), b.at("tempo"), b.at("dick")};
            if (b.contains("wucht"))
                for (size_t s = 0; s < STUFEN; s++) w.boss[i].wucht[s] = b["wucht"].at(s);
            w.boss[i].gruppe = b.value("gruppe", 1.f);
            w.boss[i].zaeh = b.value("zaeh", 1.f), w.boss[i].zaehGruppe = b.value("zaehGruppe", 0.f), w.boss[i].eile = b.value("eile", 0.f);
            w.boss[i].lebenZiel = b.value("leben_ziel", 0);
            if (w.boss[i].leben <= 0) throw std::runtime_error("Leben muss größer als 0 sein");
        }
        auto& br = j.at("bosse").at("regeln");
        w.br.klein = br.at("klein"), w.br.gross = br.at("gross"), w.br.ganz = br.at("ganz");
        w.br.wanken = br.at("wanken"), w.br.wankRuhe = br.at("wank_ruhe");
        w.br.wankSchaden = br.at("wank_schaden"), w.br.wankBetaeubt = br.at("wank_betaeubt"),
        w.br.wankEis = br.at("wank_eis"), w.br.magierAllein = br.at("magier_allein");
        for (int i = 0; i < STUFEN; i++)
            w.br.luecke[i] = br.at("luecke").at(i), w.br.pause[i] = br.at("pause").at(i),
            w.br.stufe[i] = br.at("stufe").at(i);
        for (int i = 0; i < 4; i++)
            w.br.mehrLeben[i] = br.at("leben").at(i), w.br.mehrLeicht[i] = br.at("leben_leicht").at(i);
        auto& to = j.at("tor");
        for (int i = 0; i < 4; i++) w.tor.halt[i] = to.at("halt").at(i);
        for (int i = 0; i < STUFEN; i++) w.tor.stufe[i] = to.at("stufe").at(i);
        w.tor.brett = to.at("brett"), w.tor.repariert = to.at("repariert");
        w.tor.pause = to.at("pause"), w.tor.takt = to.at("takt");
        const char* sn[STUFEN] = {"leicht", "mittel", "schwer", "hardcore"};
        for (int i = 0; i < HELDEN; i++) {
            auto& h = j.at("helden").at(hn[i]);
            w.held[i] = {h.at("leben"), h.at("schaden"),    h.at("takt"),           h.at("spezial_schaden"),
                         h.at("tempo"), h.at("reichweite"), h.at("spezial_radius"), h.at("ruestung")};
            if (w.held[i].leben <= 0) throw std::runtime_error("Leben muss größer als 0 sein");
        }
        for (int i = 0; i < STUFEN; i++) {
            auto& s = j.at("schwierigkeit").at(sn[i]);
            w.stufe[i] = {s.at("schaden"), s.at("leben"),     s.at("ansage"), s.at("anzahl"),
                          s.at("tempo"),   s.at("angreifer"), {1, 1, 1, 1}};
            if (s.contains("arena")) {
                auto& a = s.at("arena");
                w.stufe[i].anzahlAb = a.at("anzahl").at(0), w.stufe[i].anzahlBis = a.at("anzahl").at(1);
                w.stufe[i].wuchtAb = a.at("wucht").at(0), w.stufe[i].wuchtBis = a.at("wucht").at(1), w.stufe[i].wuchtTeam = a.at("team");
                w.stufe[i].arenaAngreifer = a.value("angreifer", 0), w.stufe[i].arenaAnsage = a.value("ansage", 1.f);
            }
            if (s.contains("team"))
                for (int n = 0; n < 4; n++) w.stufe[i].team[n] = s.at("team").at(n);
        }
        const char* wn[3] = {"schwert", "hammer", "speer"};
        for (int i = 0; i < 3; i++) {
            auto& x = j.at("waffen").at(wn[i]);
            w.waffe[i] = {x.at("schaden"),  x.at("letzter"),    x.at("takt"),  x.at("wirk"), x.at("folge"),
                          x.at("betaeubt"), x.at("reichweite"), x.at("kegel"), x.at("stoss")};
        }
        auto& k = j.at("kampf");
#define X(n) w.k.n = k.at(#n);
        KAMPF_LISTE(X)
#undef X
        auto& au = j.at("aufstieg");
        w.auf.erste = au.at("erste"), w.auf.mehr = au.at("mehr"), w.auf.herz = au.at("herz");
        for (int i = 0; i < HELDEN; i++) w.auf.held[i] = au.at("eigene").at(hn[i]);
        for (int i = 0; i < 4; i++) {
            w.mehrAnzahl[i] = j.at("spielerzahl").at("anzahl").at(i);
            w.mehrLeben[i] = j.at("spielerzahl").at("leben").at(i);
        }
        for (auto& x : j.at("wellen")) {
            Schar a{};
            for (int i = 0; i < ARTEN; i++) a[i] = x.value(GEGNER_NAMEN[i], 0);
            w.wellen.push_back(a);
        }
        if (w.wellen.empty()) throw std::runtime_error("keine Wellen angegeben");
        return w;
    } catch (const std::exception& e) {
        throw std::runtime_error(std::string("werte.json: ") + e.what());
    }
}
}  // namespace sim
