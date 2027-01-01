// Level: Plan laden und prüfen, unterwegs sein, Truhen, Klangplatten, Zusammenbleiben
#include "sim.h"
#include <algorithm>
#include <cmath>
#include <json.hpp>
#include <stdexcept>
namespace sim {
using json = nlohmann::json;

// ---------- Laden ----------
static V2 ort(const json& j) { return {j.at(0), j.at(1)}; }
static Flaeche flaeche(const json& j) {
    Flaeche f{{j.at("x").at(0), j.at("z").at(0)}, {j.at("x").at(1), j.at("z").at(1)}};
    const std::string nach = j.value("nach", "");
    f.nachPlatten = nach == "platten", f.nass = j.value("nass", false), f.wal = j.value("wal", 0);
    if (nach.starts_with("zwei")) f.nachZwei = std::stoi(nach.substr(4));
    if (nach.starts_with("kampf")) f.nachKampf = std::stoi(nach.substr(5));
    if (f.b.x - f.a.x < 3 || f.b.z - f.a.z < 3) throw std::runtime_error("Fläche schmaler als 3 m: " + j.dump());
    return f;
}
static Seite seite(const json& j) {
    Seite s;
    for (auto& t : j.at("text")) s.text.push_back(t);
    if (s.text.empty() || s.text.size() > 4) throw std::runtime_error("Buchseite braucht 1 bis 4 Zeilen");
    for (int i = 0; i < 6; i++) s.kamera[i] = j.at("kamera").at(i);
    s.nacht = j.value("nacht", 0.f);
    s.grau = j.value("grau", 0.f);
    s.staub = j.value("staub", false);
    s.licht = j.value("licht", false);
    s.klang = j.value("klang", "");
    for (auto& f : j.value("figuren", json::array()))
        s.figuren.push_back({f.at("wer"), f.at("tut"), ort(f.at("ort")), f.value("dreh", 0.f)});
    return s;
}
// Alle Flächen müssen von der ersten aus erreichbar sein, sonst bliebe die Gruppe stecken. Arena: von der ersten oder von einem Kampfplatz aus, denn dorthin führt ein Portal
static bool verbunden(const std::vector<Flaeche>& b, const std::vector<Kampfplatz>& inseln = {}, const std::vector<Treibsand>& sand = {}) {
    std::vector<char> da(b.size());
    da[0] = 1;
    for (size_t i = 0; i < b.size(); i++)
        for (auto& k : inseln) da[i] |= b[i].drin(k.f.mitte());
    for (bool neu = true; neu;) {
        neu = false;
        for (size_t i = 0; i < b.size(); i++)
            for (size_t k = 0; k < b.size(); k++)
                if (da[i] && !da[k] && std::min(b[i].b.x, b[k].b.x) - std::max(b[i].a.x, b[k].a.x) >= 1.5f &&
                    std::min(b[i].b.z, b[k].b.z) - std::max(b[i].a.z, b[k].a.z) >= 1.5f)
                    da[k] = 1, neu = true;
        for (auto& s : sand)  // durch den Treibsand geht es auch auf eine Insel
            if (s.partner >= 0)
                for (size_t i = 0; i < b.size(); i++)
                    for (size_t k = 0; k < b.size(); k++)
                        if (da[i] && !da[k] && b[i].drin(s.pos) && b[k].drin(sand[size_t(s.partner)].pos)) da[k] = 1, neu = true;
    }
    return std::all_of(da.begin(), da.end(), [](char c) { return c != 0; });
}
LevelPlan LevelPlan::lade(const std::string& text, const std::string& datei) {
    try {
        auto j = json::parse(text);
        LevelPlan p;
        p.nummer = j.at("nummer"), p.name = j.at("name");
        p.start = ort(j.at("start")), p.ziel = ort(j.at("ziel"));
        for (auto& f : j.at("boden")) p.boden.push_back(flaeche(f));
        if (p.boden.empty()) throw std::runtime_error("kein Boden");
        auto frei = [&](V2 q) {
            return std::any_of(p.boden.begin(), p.boden.end(), [&](auto& f) { return f.drin(q, .4f); });
        };
        if ((p.dorf = j.value("dorf", false))) {
            p.kammer = ort(j.at("kammer")), p.ball = ort(j.at("ball"));
            if (j.contains("puppen"))
                for (auto& o : j.at("puppen")) p.puppen.push_back(ort(o));
            if (j.contains("laden")) p.laden = ort(j.at("laden")), p.ladenDa = true;
            for (auto& x : j.at("leute")) {
                Nachbar n{x.at("wer"), x.at("ab"), ort(x.at("ort")), x.value("dreh", 0.f), x.value("dick", .6f), {}};
                for (auto& s : x.at("sagt")) n.sagt.push_back(s);
                n.tipp = x.value("tipp", ""), n.kleid = x.value("kleid", 0);
                if (n.sagt.empty()) throw std::runtime_error("Nachbar ohne Worte: " + n.wer);
                p.leute.push_back(n);
            }
            for (auto& x : j.at("haeuser"))
                p.haeuser.push_back({x.at("was"), ort(x.at("ort")), x.value("dreh", 0.f), x.value("groesse", 1.f)});
            if (!frei(p.ball)) throw std::runtime_error("Ball liegt nicht auf begehbarem Boden");
            p.uhr = true, p.uhrOrt = ort(j.at("uhr"));
            for (auto& q : j.at("weg")) p.weg.push_back(ort(q));
            return p;
        }
        auto schar = [&](const json& x) {
            Schar a{};
            int alle = 0;
            for (int i = 0; i < ARTEN; i++) alle += a[i] = x.value(GEGNER_NAMEN[i], 0);
            if (alle <= 0) throw std::runtime_error("leere Welle: " + x.dump());
            return a;
        };
        for (auto& k : j.at("kampf")) {
            Kampfplatz q;
            q.f = flaeche(k);
            if (std::string b = k.value("boss", ""); !b.empty()) {
                int n = int(std::find(BOSS_NAMEN, BOSS_NAMEN + BOSSE, b) - BOSS_NAMEN);
                if (n == BOSSE) throw std::runtime_error("unbekannter Boss: " + b);
                q.boss = BA(n + 1);
                q.wellen.push_back({});
                q.winde = k.value("winde", q.winde);
                q.nimbus = std::clamp(k.value("nimbus", 0), 0, NI_TEILE - 1);
                if (q.winde.empty() || std::any_of(q.winde.begin(), q.winde.end(), [](int n) { return n < 0 || n >= WINDE; })) throw std::runtime_error("winde: 0 bis 2");
            }
            if (!frei(q.f.a + V2{1, 1}) || !frei(q.f.b - V2{1, 1}))
                throw std::runtime_error("Kampfplatz liegt nicht auf begehbarem Boden");
            for (auto& x : k.value("wellen", json::array())) {
                if (!j.value("arena", false)) {
                    q.wellen.push_back(schar(x)), q.luft.push_back(x.value("luft", 0));
                    continue;
                }
                ArenaWelle a;  // jede Welle darf einen Boss, eine Regel oder das Tor haben
                a.tor = x.value("tor", false);
                if (std::string b = x.value("boss", ""); !b.empty()) {
                    const int n = int(std::find(BOSS_NAMEN, BOSS_NAMEN + BOSSE, b) - BOSS_NAMEN);
                    if (n == BOSSE) throw std::runtime_error("unbekannter Boss: " + b);
                    a.boss = BA(n + 1);
                }
                static const char* const RN[REGELN] = {"", "winzig", "nacht", "eis", "riesen", "eilig", "sterne"};
                const std::string r = x.value("regel", "");
                const int n = int(std::find(RN, RN + REGELN, r) - RN);
                if (n == REGELN) throw std::runtime_error("unbekannte Regel: " + r);
                a.regel = Rg(n);
                if (std::string b = x.value("danach", ""); !b.empty()) {
                    const int m = int(std::find(BOSS_NAMEN, BOSS_NAMEN + BOSSE, b) - BOSS_NAMEN);
                    if (m == BOSSE || a.boss == BA::Keiner) throw std::runtime_error("danach: unbekannter Boss oder keiner davor: " + b);
                    a.danach = BA(m + 1);
                }
                a.wucht = x.value("wucht", 1.f);
                if (x.contains("gross")) a.grosse = schar(x.at("gross"));
                if (a.boss == BA::Keiner)
                    q.wellen.push_back(schar(x));
                else {
                    q.wellen.push_back({});
                    for (int i = 0; i < ARTEN; i++) q.wellen.back()[size_t(i)] = x.value(GEGNER_NAMEN[i], 0);
                }
                q.arena.push_back(a);
            }
            q.stark = k.value("stark", 1.f), q.titel = k.value("titel", ""), q.lied = k.value("lied", "");
            if (std::string n = k.value("neu", ""); !n.empty()) {
                q.neu = int(std::find(GEGNER_NAMEN, GEGNER_NAMEN + ARTEN, n) - GEGNER_NAMEN);
                if (q.neu == ARTEN || std::none_of(q.wellen.begin(), q.wellen.end(), [&](auto& a) { return a[q.neu]; }))
                    throw std::runtime_error("neu: dieser Gegner kommt hier nicht vor: " + n);
            }
            if (k.contains("kraft")) {
                auto& x = k.at("kraft");
                const std::string was = x.at("was");
                q.kraft = was == "riese"   ? Kr::Riese
                          : was == "stern" ? Kr::Stern
                          : was == "zeit"  ? Kr::Zeit
                                           : Kr::Keine;
                q.kraftOrt = ort(x.at("ort")), q.kraftWelle = x.value("welle", 1) - 1;
                if (q.kraft == Kr::Keine) throw std::runtime_error("unbekannte Kraft: " + was);
                if (!q.f.drin(q.kraftOrt, 1) || (q.boss == BA::Keiner && q.kraftWelle >= int(q.wellen.size())))
                    throw std::runtime_error("Kraft: Ort auf dem Kampfplatz, Welle muss es geben");
            }
            if (k.contains("parade")) {
                auto& x = k.at("parade");
                q.parade = int(x.at("welle")) - 1, q.kraftOrt = ort(x.at("ort")), q.kraftWelle = -1;
                for (auto& b : x.at("berge")) q.berge.push_back(ort(b));
                if (q.boss != BA::Keiner || q.kraft != Kr::Keine || q.parade < 0 || q.parade >= int(q.wellen.size()) ||
                    q.berge.size() < 4 || !q.f.drin(q.kraftOrt, 1) ||
                    std::any_of(q.berge.begin(), q.berge.end(), [&](V2 b) { return !q.f.drin(b, 1.5f); }))
                    throw std::runtime_error("Parade: Welle muss es geben, mindestens 4 Berge auf dem Platz");
            }
            q.zwillinge = k.value("zwillinge", false);
            if ((q.fahnen = k.value("fahnen", 0)) > 0) {
                q.lager = ort(k.at("lager")), q.heim = ort(k.at("heim")), q.raub = k.value("raub", false);
                if (q.fahnen > MAX_SPIELER || !q.f.drin(q.lager, 2.5f) || !q.f.drin(q.heim, 2.5f) ||
                    laenge(q.lager - q.heim) < 8)
                    throw std::runtime_error("Fahnen: höchstens 4, Lager und Mast 2,5 m vom Rand und 8 m auseinander");
            }
            if (k.contains("tor")) {
                q.mitTor = true, q.tor = ort(k.at("tor"));
                if (std::fabs(q.tor.x - q.f.a.x) > .1f || q.tor.z < q.f.a.z + 3 || q.tor.z > q.f.b.z - 3 ||
                    q.f.b.x - q.f.a.x < 20)
                    throw std::runtime_error("Tor: am linken Rand, 3 m von den Ecken, Platz mindestens 20 m lang");
                if (std::none_of(p.dinge.begin(), p.dinge.end(), [](auto& d) { return d.art == DA::Burgtor; })) {
                    Ding d;
                    d.art = DA::Burgtor, d.pos = q.tor;
                    p.dinge.push_back(d);
                }
            }
            if (std::string n = k.value("spiel", ""); !n.empty()) {
                for (int m = 1; m < SPIELE; m++)
                    if (n == spielName(SA(m))) q.spiel = SA(m);
                if (q.spiel == SA::Keins || !q.wellen.empty()) throw std::runtime_error("unbekanntes Spiel: " + n);
                if (q.jux = k.value("jux", 0); (q.spiel == SA::Jux) != (q.jux >= JU_KRUEGE && q.jux <= JU_HUEPFEN)) throw std::runtime_error("jux: 1 Krüge, 2 Torten, 3 Hüpfburg");
                q.wellen.push_back({});
            }
            if (q.boss == BA::Anklopfer && !q.mitTor) throw std::runtime_error("Der Anklopfer braucht ein Tor");
            if (q.wellen.empty()) throw std::runtime_error("Kampfplatz ohne Wellen");
            p.kampf.push_back(q);
        }
        for (auto& q : j.at("weg")) p.weg.push_back(ort(q));
        const std::vector<std::string> dn = {
            "haufen",   "truhe", "goldtruhe",    "klangkiste", "saft",    "schild",     "platte",   "tor",
            "laterne",  "keks",  "baum",         "busch",      "glocke",  "schlaefer",  "blume",    "wimpel",
            "bewohner", "brett", "wurzel",       "wurfbaum",   "brunnen", "bande",      "katapult", "steine",
            "seil",     "krake", "schneehaufen", "eisfels",    "muetze",  "gloeckchen", "flocke",
            "feuerschale", "bruch", "-", "-", "piekser", "maul", "luft", "oase"};
        int platten = 0, haufen = 0;
        std::vector<int> laternen(p.kampf.size());
        p.nacht = j.value("nacht", 0.f);
        p.musik = j.value("musik", "weg");
        p.uhr = j.value("uhr", false);
        p.karren = j.value("karren", false);
        const std::string sam = j.value("sammeln", "haufen");
        p.sammeln = sam == "laternen"       ? DA::Laterne
                    : sam == "baeume"       ? DA::Baum
                    : sam == "blumen"       ? DA::Blume
                    : sam == "wimpel"       ? DA::Wimpel
                    : sam == "bewohner"     ? DA::Bewohner
                    : sam == "bretter"      ? DA::Brett
                    : sam == "wurzeln"      ? DA::Wurzel
                    : sam == "schneehaufen" ? DA::Schneehaufen
                    : sam == "gloeckchen"   ? DA::Gloeckchen
                    : sam == "muetzen"      ? DA::Muetze
                    : sam == "flocken"      ? DA::Flocke
                                            : DA::Haufen;
        p.mindestens = j.value("mindestens", 0);
        if (j.value("wald", false)) p.waldAb = -1e9f;
        if (j.value("schnee", false)) p.schneeAb = -1e9f;
        p.arena = j.value("arena", false);
        for (auto& q : j.value("portale", json::array())) {
            p.portale.push_back(ort(q));
            if (!frei(p.portale.back())) throw std::runtime_error("liegt nicht auf begehbarem Boden: Portal " + q.dump());
        }
        p.wueste = j.value("wueste", false);
        for (auto& x : j.value("treibsand", json::array())) {  // vier Zahlen: zwei verbundene Felder. Zwei Zahlen: eines allein
            const int hier = int(p.treibsand.size()), n = int(x.size()) / 2;
            for (int k = 0; k < n; k++) {
                p.treibsand.push_back({{x.at(size_t(2 * k)), x.at(size_t(2 * k + 1))}, n > 1 ? hier + 1 - k : -1});
                if (!frei(p.treibsand.back().pos)) throw std::runtime_error("liegt nicht auf begehbarem Boden: Treibsand " + x.dump());
            }
        }
        for (auto& x : j.value("zwei", json::array())) {
            ZweiPlan z;
            const std::string was = x.value("was", "tor");
            z.art = was == "platten" ? 1 : was == "wurf" ? 2 : was == "korb" ? 3 : was == "wippe" ? 4 : was == "echo" ? 5 : was == "riesenpilz" ? 6 : was == "fracht" ? 7 : was == "decke" ? 8 : was == "waage" ? 9 : was == "kette" ? 10 : was == "kanone" ? 11 : was == "zugbruecke" ? 12 : was == "flug" ? 13 : 0;
            z.griff[0] = ort(x.at("griffe").at(0)), z.griff[1] = ort(x.at("griffe").at(1)), z.ort = ort(x.at("ort"));
            if ((z.art != 12 && !frei(z.griff[0])) || (z.art < 11 && !frei(z.griff[1])) || laenge(z.griff[0] - z.griff[1]) < 2.6f) throw std::runtime_error("zwei: Griffe liegen falsch " + x.dump());
            if (const V2 l = z.ort * 2.f - z.griff[0]; (z.art == 2 || z.art == 4) && (!frei(l) || laenge(l - z.griff[1]) > 7 || laenge(l - z.griff[0]) > 13)) throw std::runtime_error("wurf: Der Freund landet nicht auf dem Boden " + x.dump());
            if (z.art == 3 && (!frei(z.ort) || laenge(z.griff[0] - z.ort) < KORB_R + 1.5f || laenge(z.griff[1] - z.ort) < KORB_R + 1.5f || laenge(z.griff[0] - z.griff[1]) > 13)) throw std::runtime_error("korb: Die Flöten liegen zu nah oder zu weit weg " + x.dump());
            if (z.art == 5 && laenge(z.griff[0] - z.griff[1]) > 7) throw std::runtime_error("echo: Die Steine liegen zu weit auseinander " + x.dump());
            if (z.art == 6 && laenge(z.griff[0] - z.griff[1]) > 16) throw std::runtime_error("riesenpilz: Die Schlucht ist zu breit " + x.dump());
            if (z.art == 8 && (std::fabs(z.griff[0].x - z.griff[1].x) > .01f || z.griff[1].z - z.griff[0].z < 4 || z.griff[1].z - z.griff[0].z > 7 || !frei(z.griff[0] + V2{DK_LANG + .5f, -.4f}) || !frei(z.griff[1] + V2{DK_LANG + .5f, .4f}) || z.ort.x < z.griff[0].x + DK_LANG + 1))
                throw std::runtime_error("decke: Zipfel übereinander, 4 bis 7 m auseinander, und 11 m gerade Strecke bis vor den Atem " + x.dump());
            if (z.art == 9 && (std::fabs(z.griff[0].z - z.griff[1].z) > .01f || z.griff[1].x - z.griff[0].x < 7 || z.griff[1].x - z.griff[0].x > 10)) throw std::runtime_error("waage: links und rechts nebeneinander, 7 bis 10 m auseinander " + x.dump());
            if (z.art == 7)
                for (float s = 0; s < 27; s += 1)
                    for (float q : {-2.6f, 0.f, 2.8f})
                        if (z.griff[1].x - z.griff[0].x < 25 || z.griff[1].x - z.griff[0].x > 27 || std::fabs(z.griff[1].z - z.griff[0].z) > .01f || (s < z.griff[1].x - z.griff[0].x && !frei(z.griff[0] + V2{s, q}))) throw std::runtime_error("fracht: Das Gleis braucht 26 m gerade Strecke mit Platz daneben " + x.dump());
            if (z.art == 4 && !frei(z.wippe())) throw std::runtime_error("wippe: Das hohe Ende liegt neben dem Boden " + x.dump());
            if (z.art == 10) {
                z.dritte = ort(x.at("griffe").at(2)), z.tor = ort(x.at("tor"));
                for (V2 q : {z.griff[0], z.griff[1], z.dritte})
                    if (const float l = laenge(q - z.tor); !frei(q) || !frei(z.tor) || l < KE_WEIT * 3 + .3f || l > KE_WEIT * 3.7f) throw std::runtime_error("kette: von der Wolke zum Tor 10,5 bis 12,5 m, sonst reichen zwei oder drei reichen nicht " + x.dump());
            }
            if (z.art == 11)
                for (V2 q : {V2{-2.1f, 0}, V2{-.5f, -2.1f}, V2{-.5f, 2.1f}, V2{-6, -3}, V2{-6, 3}})
                    if (!frei(z.griff[0] + q)) throw std::runtime_error("kanone: Rundherum fehlt Platz " + x.dump());
            if (z.art == 13) {  // was unterwegs kommt: [so weit nach dem Abflug, was, z, wie groß oder wie viele]
                if (std::fabs(z.griff[1].x - z.griff[0].x - VZ_WEG) > .01f || std::fabs(z.griff[1].z - z.griff[0].z) > .01f || !frei(z.griff[1]) || !frei(z.griff[0] - V2{2, 0})) throw std::runtime_error("flug: Start und Landung liegen 52 m auseinander, auf festem Boden " + x.dump());
                FlugPlan f;
                f.lang = x.at("lang"), f.drache = x.value("drache", 0.f);
                for (auto& d : x.at("kommt")) {
                    const std::string wer = d.at(1);
                    const float s = d.at(0), quer = d.size() > 2 ? d.at(2).get<float>() : 0.f, r = d.size() > 3 ? d.at(3).get<float>() : 1.3f;
                    if (wer == "tor") {  // eine Wand aus Wolken mit einer Lücke bei z, r breit
                        for (float w = -6.6f; w <= 6.7f; w += 1.65f)
                            if (std::fabs(w - quer) > r / 2 + .75f) f.dinge.push_back({s + .35f * sinus(w * 2.1f), w, 1.12f, VD_WOLKE});
                    } else if (wer == "stern")
                        for (int n = 0; n < int(r); n++) f.dinge.push_back({s + 1.5f * float(n), quer, .5f, VD_STERN});
                    else if (wer == "wolke" || wer == "schwarm" || wer == "boe")
                        f.dinge.push_back({s, quer, r, wer == "wolke" ? VD_WOLKE : wer == "boe" ? VD_BOE : VD_SCHWARM});
                    else throw std::runtime_error("flug: unbekannt " + wer);
                    if (s < 26 || s > f.lang - 20) throw std::runtime_error("flug: Beim Starten und Landen ist der Himmel frei " + d.dump());
                }
                std::stable_sort(f.dinge.begin(), f.dinge.end(), [](auto& a, auto& b) { return a.s < b.s; });
                z.flug = int(p.flug.size()), p.flug.push_back(f);
            }
            p.zwei.push_back(z);
        }
        p.moor = j.value("moor", false);
        for (auto& x : j.value("blatt", json::array())) {  // x, z und bei Bedarf der Radius. "b" dahinter: mit Blüte
            Blatt b;
            b.pos = ort(x);
            for (size_t k = 2; k < x.size(); k++)
                if (x[k].is_number()) b.r = x[k];
                else if (const std::string q = x[k]; q[0] == 'l') b.licht = std::stoi(q.substr(1)), b.r = x.size() < 4 ? 1.15f : b.r;  // "l0": Stein der Lichtbrücke 0
                else if (q == "p") b.pilz = p.pilze = true;
                else if (q == "w") b.wind = true;  // Aufwind
                else b.bluete = true;
            if (b.bluete && x.size() < 4) b.r = 1.8f;
            p.blatt.push_back(b);
        }
        for (auto& x : j.value("schaf", json::array())) {  // a, b und wie weit es in seiner Runde voraus ist
            Blatt b;
            b.schaf = b.bluete = p.schafe = true, b.r = 1.7f;
            b.a = b.pos = ort(x.at(0)), b.b = ort(x.at(1)), b.vor = x.at(2);
            p.blatt.push_back(b);
        }
        for (auto& x : j.value("herde", json::array())) p.herde.push_back({ort(x.at(0)), ort(x.at(1))});
        p.teichNetz(), p.brueckenNetz();
        p.wolke = j.value("wolke", false);
        for (auto& x : j.value("boe", json::array())) {  // von x, bis x, Richtung und bei Bedarf der Versatz im Takt
            LevelPlan::Boe b{x.at(0), x.at(1), x.at(2)};
            if (x.size() > 3) b.ab = x.at(3);
            if (b.b <= b.a || !p.wolke) throw std::runtime_error("boe: von links nach rechts, und nur in den Wolken " + x.dump());
            p.boe.push_back(b);
        }
        for (auto& x : j.value("blitz", json::array())) {  // x, z, wann (0 immer, 1 und 2 im Wechsel) und bei Bedarf der Radius
            Blitzfeld b{ort(x)};
            if (x.size() > 2) b.wann = x.at(2);
            if (x.size() > 3) b.r = x.at(3);
            if (b.wann < 0 || b.wann > 2) throw std::runtime_error("blitz: wann ist 0, 1 oder 2 " + x.dump());
            p.blitz.push_back(b);
        }
        for (auto& x : j.value("ableiter", json::array())) {
            p.ableiter.push_back(ort(x));
            if (!frei(p.ableiter.back())) throw std::runtime_error("liegt nicht auf begehbarem Boden: Ableiter " + x.dump());
        }
        for (auto& x : j.value("tuerme", json::array())) {  // x, z, so viele Treffer hält er. "u" dahinter: zum Üben, tut nicht weh. Steht hinter dem Rand
            Hagelturm t{ort(x)};
            if (x.size() > 2) t.haelt = x.at(2);
            t.uebt = x.size() > 3;
            p.tuerme.push_back(t);
        }
        for (auto& z : p.zwei)
            for (V2 g : z.griff)
                if (z.art == 12 && std::none_of(p.tuerme.begin(), p.tuerme.end(), [&](auto& t) { return laenge(t.pos - g) < .5f; })) throw std::runtime_error("zugbruecke: Am Griff steht kein Turm");
        p.hoehle = j.value("hoehle", false);
        for (auto& x : j.value("klang", json::array())) {  // x, z und die Brücke
            p.klang.push_back({ort(x), x.size() > 2 ? int(x[2]) : -1});
            if (!frei(p.klang.back().pos) || p.uferBei(p.klang.back().pos) < 0 || p.klang.back().bruecke >= p.bruecken) throw std::runtime_error("Der Klingkristall steht falsch " + x.dump());
        }
        for (int k = 0; k < p.bruecken; k++) {
            const auto& s = p.steg9[size_t(k)];
            if (s.hier < 0 || s.dort < 0 || s.hier == s.dort) throw std::runtime_error("Die Lichtbrücke verbindet keine zwei Ufer: " + std::to_string(k));
            for (int u : {s.hier, s.dort})
                if (std::none_of(p.klang.begin(), p.klang.end(), [&](auto& q) { return q.bruecke == k && p.uferBei(q.pos) == u; })) throw std::runtime_error("An jedem Ufer der Lichtbrücke braucht es einen Kristall: " + std::to_string(k));
        }
        p.nebel = j.value("nebel", false);
        for (auto& x : j.value("gleis", json::array())) {
            GleisPlan q;
            q.a = ort(x.at("a")), q.b = ort(x.at("b"));
            if (x.contains("w")) {
                q.weiche = true, q.w = ort(x.at("w")), q.c = ort(x.at("c")), q.hebel = ort(x.at("hebel"));
                if (!frei(q.hebel) || laenge(q.hebel - q.w) > 6) throw std::runtime_error("gleis: Der Hebel steht falsch " + x.dump());
            }
            if (!frei(q.mitte())) throw std::runtime_error("gleis: Es liegt nicht auf dem Weg " + x.dump());
            p.gleis.push_back(q);
        }
        for (auto& x : j.value("stapf", json::array())) {
            Flaeche f;
            f.a = {x.at("x").at(0), x.at("z").at(0)}, f.b = {x.at("x").at(1), x.at("z").at(1)};
            if (f.b.x - f.a.x < 20 || f.b.z - f.a.z < 9) throw std::runtime_error("stapf: Hier haben Riesenfüße keinen Platz " + x.dump());
            p.stapf.push_back(f);
        }
        for (auto& x : j.value("gabel", json::array())) {
            Gabel g;
            g.a = x.at("x").at(0), g.b = x.at("x").at(1);
            for (size_t k = 0; k < 3; k++) {
                g.z[k] = x.at("z").at(k);
                for (float u = g.a - 1; u <= g.b + 1; u += 1)
                    for (float q : {-GASSE_HALB + .6f, GASSE_HALB - .6f})
                        if (!frei({u, g.z[k] + q})) throw std::runtime_error("gabel: Die Gasse hat eine Lücke " + x.dump());
            }
            if (g.b - g.a < 14) throw std::runtime_error("gabel: Die Gassen sind zu kurz " + x.dump());
            p.gabel.push_back(g);
        }
        for (size_t k = 0; k < p.blatt.size(); k++)
            if ((p.uferBei(p.blatt[k].pos) >= 0 && !p.blatt[k].pilz && !p.blatt[k].wind) || !frei(p.blatt[k].pos) || (p.wolke ? p.netz[p.blatt.size()][k] : p.netz[k][p.blatt.size()]) == 255) throw std::runtime_error("Das Blatt liegt nicht im Wasser oder zu weit weg: " + std::to_string(k));
        if (p.moor && (p.uferBei(p.ziel) < 0 || p.netz[p.blatt.size()][p.blatt.size() + size_t(p.uferBei(p.ziel))] == 255)) throw std::runtime_error("Über die Blätter kommt man nicht bis zum Ziel");
        for (int u = 0; u < p.ufer && p.wolke; u++)  // auch von jeder Geheiminsel führt ein Weg zurück
            if (p.netz[p.blatt.size() + size_t(u)][p.blatt.size() + size_t(p.uferBei(p.ziel))] == 255) throw std::runtime_error("Von Ufer " + std::to_string(u) + " kommt man nicht mehr weg");
        for (auto& f : p.boden)
            if (f.nachZwei >= int(p.zwei.size())) throw std::runtime_error("nach zwei: den gibt es nicht");
        p.sturm = j.value("sturm", false);
        if (j.contains("haerte"))
            for (size_t i = 0; i < STUFEN; i++) p.haerte[i] = j["haerte"].at(i);
        for (auto& x : j.value("seil", json::array())) {
            Seilstrecke z;
            z.f = flaeche(x), z.laeufer = x.value("laeufer", false);
            for (auto& q : x.at("pfosten")) z.pfosten.push_back(ort(q));
            float vor = z.f.a.x;
            for (V2 q : z.pfosten) {
                if (!frei(q) || q.x - vor < 11 || q.x - vor > 14) throw std::runtime_error("seil: Pfosten stehen 11 bis 14 m auseinander " + x.dump());
                vor = q.x;
            }
            if (z.pfosten.empty() || z.f.b.x - vor < 11 || z.f.b.x - vor > 14) throw std::runtime_error("seil: Das Ende liegt 11 bis 14 m hinter dem letzten Pfosten");
            p.seil.push_back(z);
        }
        if (!verbunden(p.boden, p.arena ? p.kampf : std::vector<Kampfplatz>{}, p.treibsand)) throw std::runtime_error("nicht alle Flächen hängen zusammen");
        if (p.arena && p.portale.size() + 1 != p.kampf.size()) throw std::runtime_error("Arena: zwischen je zwei Karten ein Portal");
        if (p.arena) p.waldAb = j.value("wald_ab", 1e9f), p.schneeAb = j.value("schnee_ab", 1e9f), p.burgAb = j.value("burg_ab", 1e9f);
        for (auto& f : j.value("eis", json::array())) p.eis.push_back(flaeche(f));
        p.strand = j.value("strand", false), p.glut = j.value("glut", false), p.grau = j.value("grau", false);
        for (auto& x : j.value("schlote", json::array())) {
            p.schlote.push_back(ort(x));
            if (!frei(p.schlote.back())) throw std::runtime_error("liegt nicht auf begehbarem Boden: Schlot " + x.dump());
        }
        for (auto [n, wo] : {std::pair{"meer", &p.meer}, {"watt", &p.watt}, {"steg", &p.steg}})
            for (auto& f : j.value(n, json::array())) wo->push_back(flaeche(f));
        p.rund = j.value("rund", false), p.tief = j.value("tief", p.rund ? 9.f : 0.f), p.burg = j.value("burg", false), p.pyramide = j.value("pyramide", false), p.gruft = j.value("gruft", false);
        for (auto& x : j.value("gedeck", json::array()))
            p.gedeck.push_back({x.at("was"), ort(x.at("ort")), x.value("dreh", 0.f), x.value("groesse", 1.f)});
        if (const auto t = j.value("tisch", json::array()); t.size() == 2) p.tischAb = t[0], p.tischBis = t[1];
        p.soll = j.value("soll", 0);
        if ((p.sammeln == DA::Schneehaufen) != (p.soll > 0)) throw std::runtime_error("schneehaufen: soll fehlt");
        if (p.karren) p.sammeln = DA::Schild;  // gezählt werden die Kuchen am Ziel
        bool tor = false, zu = std::any_of(p.boden.begin(), p.boden.end(), [](auto& f) { return f.nachPlatten; });
        for (auto& x : j.at("dinge")) {
            Ding d;
            std::string was = x.at("was");
            size_t a = std::find(dn.begin(), dn.end(), was) - dn.begin();
            if (a == dn.size()) throw std::runtime_error("unbekanntes Ding: " + was);
            d.art = DA(a);
            d.pos = ort(x.at("ort"));
            d.dreh = x.value("dreh", 0.f);
            d.text = x.value("text", "");
            d.herz = x.value("inhalt", "") == "herz";
            platten += d.art == DA::Platte, haufen += d.art == DA::Haufen || d.art == DA::Baum, tor |= d.art == DA::Tor;
            if (d.art == DA::Laterne) {
                for (size_t k = 0; k < p.kampf.size(); k++)
                    if (p.kampf[k].f.drin(d.pos)) d.platz = int(k);
                if (d.platz >= 0) {  // das Loch liegt zur Mitte hin
                    d.nr = laternen[d.platz]++;
                    d.loch = d.pos + norm(p.kampf[d.platz].f.mitte() - d.pos) * 2.6f;
                }
            }
            if (d.art == DA::Luft) {
                static const char* const LN[] = {"truhe", "goldtruhe", "saft", "palme", "karren"};
                const std::string als = x.value("als", "truhe");
                d.nr = int(std::find(LN, LN + 5, als) - LN);
                if (d.nr == 5) throw std::runtime_error("unbekanntes Trugbild: " + als);
            }
            d.gefangen = x.value("gefangen", false);
            if (d.art == DA::Seil && x.contains("bis")) d.nr = 1, d.loch = ort(x.at("bis"));  // ein Stolperseil
            d.pendelt = d.art == DA::Glocke && x.contains("bis");
            if (d.pendelt) d.loch = ort(x.at("bis"));
            if (d.art == DA::Busch || d.art == DA::Schlaefer || d.art == DA::Oase) d.schar = schar(x.at("schar"));
            if (d.art == DA::Piekser || d.art == DA::Maul) {
                d.nr = x.value("versatz", 0);
                const V2 halb = d.art == DA::Piekser ? ort(x.value("halb", json::array({1.3, 1.3}))) : V2{x.value("lang", 12.f), 0};
                if (halb.x < 1 || d.nr < 0) throw std::runtime_error("Falle: halb, lang oder versatz stimmt nicht");
                d.loch = halb;
            }
            if (d.art == DA::Schild && d.text.empty()) throw std::runtime_error("Schild ohne Text");
            if (d.art != DA::Schild && d.art != DA::Tor && d.art != DA::Wurfbaum && d.art != DA::Krake && d.art != DA::Maul && !d.gefangen &&
                !frei(d.pos))
                throw std::runtime_error("liegt nicht auf begehbarem Boden: " + x.dump());
            p.dinge.push_back(d);
        }
        for (auto& x : j.value("podeste", json::array())) {  // [x, z, 1 niedrig oder 2 hoch, "stern" oder "herz"]
            Ding d;
            d.art = DA::Podest, d.nr = std::clamp(int(x.at(2)), 1, 3), d.fund = Fund::Nichts;
            d.pos = {x.at(0), x.at(1)};
            if (x.size() > 3) d.fund = x.at(3) == "herz" ? Fund::Herz : Fund::Stern;
            if (!frei(d.pos)) throw std::runtime_error("liegt nicht auf begehbarem Boden: Podest " + x.dump());
            for (auto& k : p.kampf)
                if (k.f.drin(d.pos, -PODEST_R)) throw std::runtime_error("Podest steht auf einem Kampfplatz " + x.dump());
            p.dinge.push_back(d);
        }
        if (const json q = j.value("kaputt", json::object()); q.is_object())
            for (auto& [n, orte] : q.items()) {
                const size_t a = std::find(BRUCH_NAMEN, BRUCH_NAMEN + 4, n) - BRUCH_NAMEN;
                if (a == 4) throw std::runtime_error("geht nicht kaputt: " + n);
                for (auto& x : orte) {
                    Ding d;
                    d.art = DA::Bruch, d.nr = int(a);
                    d.pos = {x.at(0), x.at(1)};
                    if (x.size() > 2) d.fund = x.at(2) == "herz" ? Fund::Herz : Fund::Stern;
                    if (!frei(d.pos)) throw std::runtime_error("liegt nicht auf begehbarem Boden: " + n + " " + x.dump());
                    p.dinge.push_back(d);
                }
            }
        const auto oasen = std::count_if(p.dinge.begin(), p.dinge.end(), [](auto& d) { return d.art == DA::Oase; });
        if (zu && !(tor && (platten == MAX_SPIELER || oasen > 1)))
            throw std::runtime_error("nach platten: 4 Platten oder mehrere Oasen, und ein Tor nötig");
        for (auto& k : p.kampf) {
            int baeume = 0, brunnen = 0, wurf = 0, steine = 0;
            for (auto& d : p.dinge) {
                baeume += d.art == DA::Wurfbaum && d.pos.x > k.f.a.x && d.pos.x < k.f.b.x && d.pos.z < k.f.a.z &&
                          d.pos.z > k.f.a.z - 5;
                brunnen += d.art == DA::Brunnen && k.f.drin(d.pos, 2);
                wurf += d.art == DA::Katapult && k.f.drin(d.pos, 1);
                steine += d.art == DA::Steine && k.f.drin(d.pos, .5f);
            }
            if (k.spiel == SA::Talfahrt && (!p.karren || std::fabs(k.f.b.x - k.f.a.x - 3 * FAHRT_RUNDE - 44) > 1))
                throw std::runtime_error("die Talfahrt braucht einen Karren und genau 332 m");
            if (k.spiel == SA::Schlitten &&
                (std::fabs(k.f.b.x - k.f.a.x - SCHL_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - SCHL_BREIT) > .1f))
                throw std::runtime_error("die Schlittenfahrt braucht 310 mal 14 m");
            if (k.spiel == SA::Licht && (std::fabs(k.f.b.x - k.f.a.x - LI_LANG) > .1f || k.f.b.z - k.f.a.z < 12))
                throw std::runtime_error("das Licht braucht 130 m Weg, mindestens 12 m breit");
            if (k.spiel == SA::Kugel && (std::fabs(k.f.b.x - k.f.a.x - SK_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - SK_BREIT) > .1f))
                throw std::runtime_error("die Steinkugel braucht 220 mal 16 m");
            if (k.spiel == SA::Kristalle && (k.f.b.x - k.f.a.x < 22 || k.f.b.z - k.f.a.z < 16))
                throw std::runtime_error("die vier Lichter brauchen 22 mal 16 m");
            if (k.spiel == SA::Orgel && (std::fabs(k.f.b.x - k.f.a.x - OG_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - OG_QUER) > .1f))
                throw std::runtime_error("die Riesenorgel braucht 40 mal 21 m");
            if (k.spiel == SA::Armbrust && (std::fabs(k.f.b.x - k.f.a.x - AB_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - AB_QUER) > .1f))
                throw std::runtime_error("die Riesenarmbrust braucht 36 mal 22 m");
            if (k.spiel == SA::Geschwader && (std::fabs(k.f.b.x - k.f.a.x - 2 * GW_BREIT) > .1f || std::fabs(k.f.b.z - k.f.a.z - 5.2f) > .1f))
                throw std::runtime_error("das Staubgeschwader braucht einen Wehrgang von 22 mal 5,2 m");
            if ((k.spiel == SA::Loecher || k.spiel == SA::Mauer) && (k.f.b.x - k.f.a.x < 17.9f || k.f.b.z - k.f.a.z < 16.9f))
                throw std::runtime_error("Kobolde im Loch und Mauerball brauchen 18 mal 17 m");
            if (k.spiel == SA::Planken && (std::fabs(k.f.b.x - k.f.a.x - PL_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - PL_QUER) > .1f))
                throw std::runtime_error("das Plankenhüpfen braucht 89 mal 16 m");
            if (k.spiel == SA::Floss && (std::fabs(k.f.b.x - k.f.a.x - FL_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - FL_QUER) > .1f))
                throw std::runtime_error("die Floßfahrt braucht 252 mal 17 m");
            if (k.spiel == SA::Strandgut && (std::fabs(k.f.b.x - k.f.a.x - SG_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - SG_QUER) > .1f))
                throw std::runtime_error("Strandgut bergen braucht 28 mal 19 m");
            if (k.spiel == SA::Tauchen && (std::fabs(k.f.b.x - k.f.a.x - TA_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - TA_QUER) > .1f))
                throw std::runtime_error("das Schatztauchen braucht 30 mal 20 m");
            if (k.spiel == SA::Spiegel && (std::fabs(k.f.b.x - k.f.a.x - SP_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - SP_QUER) > .1f))
                throw std::runtime_error("das Spiegeldrehen braucht 28 mal 19 m");
            if (k.spiel == SA::Feuer && (std::fabs(k.f.b.x - k.f.a.x - LF_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - LF_QUER) > .1f))
                throw std::runtime_error("das Leuchtfeuer braucht 40 mal 24 m");
            if (k.spiel == SA::Schiff && (std::fabs(k.f.b.x - k.f.a.x - SF_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - SF_QUER) > .1f))
                throw std::runtime_error("die Schiffsfahrt braucht 44 mal 26 m");
            if (k.spiel == SA::Sandburg && (std::fabs(k.f.b.x - k.f.a.x - WL_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - WL_QUER) > .1f))
                throw std::runtime_error("die Sandburg braucht 28 mal 18 m");
            if (k.spiel == SA::Flucht && (std::fabs(k.f.b.x - k.f.a.x - FU_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - FU_QUER) > .1f))
                throw std::runtime_error("die Flucht braucht 150 mal 14 m");
            if (k.spiel == SA::Loren && (std::fabs(k.f.b.x - k.f.a.x - LR_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - LR_QUER) > .1f))
                throw std::runtime_error("die Lorenfahrt braucht 44 mal 20 m");
            if (k.spiel == SA::Kegeln && (std::fabs(k.f.b.x - k.f.a.x - KE_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - KE_QUER) > .1f))
                throw std::runtime_error("das Mumienkegeln braucht 27 mal 14 m");
            if (k.spiel == SA::Froschmaul && (std::fabs(k.f.b.x - k.f.a.x - FM_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - FM_QUER) > .1f))
                throw std::runtime_error("das Froschmaul braucht 26 mal 16 m");
            if (k.boss == BA::Granit && (std::fabs(k.f.b.x - k.f.a.x - GR_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - GR_QUER) > .1f))
                throw std::runtime_error("Opa Granit braucht 26 mal 12 m");
            if (k.boss == BA::Grossmaul && (std::fabs(k.f.b.x - k.f.a.x - GM_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - GM_QUER) > .1f))
                throw std::runtime_error("König Großmaul braucht 26 mal 17 m");
            if (k.spiel == SA::Zaehne && (std::fabs(k.f.b.x - k.f.a.x - ZP_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - ZP_QUER) > .1f))
                throw std::runtime_error("das Zähneputzen braucht 22 mal 13 m");
            if (k.spiel == SA::Sumo && (std::fabs(k.f.b.x - k.f.a.x - BS_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - BS_QUER) > .1f))
                throw std::runtime_error("das Blattsumo braucht 26 mal 18 m");
            if (k.spiel == SA::Laterne && (std::fabs(k.f.b.x - k.f.a.x - NB_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - NB_QUER) > .1f))
                throw std::runtime_error("die Laterne im Nebel braucht 26 mal 18 m");
            if (k.spiel == SA::Sphinx && (k.f.b.x - k.f.a.x < 26 || k.f.b.z - k.f.a.z < 17)) throw std::runtime_error("das Gedächtnis der Sphinx braucht 26 mal 17 m");
            if (k.spiel == SA::Huetchen && (std::fabs(k.f.b.x - k.f.a.x - HU_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - HU_QUER) > .1f))
                throw std::runtime_error("das Hütchenspiel braucht 26 mal 17 m");
            if (k.spiel == SA::Gluehkinder && (std::fabs(k.f.b.x - k.f.a.x - GK_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - GK_QUER) > .1f)) throw std::runtime_error("die Glühkinder brauchen 26 mal 14 m");
            if (k.spiel == SA::Dorfnot && (std::fabs(k.f.b.x - k.f.a.x - DN_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - DN_QUER) > .1f)) throw std::runtime_error("Dorf in Not braucht 24 mal 15 m");
            if (k.spiel == SA::Zugabe && (k.f.b.x - k.f.a.x < 18 || k.f.b.z - k.f.a.z < 12)) throw std::runtime_error("die Zugabe braucht 18 mal 12 m");
            if (k.spiel == SA::Pst && (std::fabs(k.f.b.x - k.f.a.x - PS_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - PS_QUER) > .1f)) throw std::runtime_error("Pst braucht 28 mal 14 m");
            if (k.spiel == SA::Buddeln && (std::fabs(k.f.b.x - k.f.a.x - BU_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - BU_QUER) > .1f))
                throw std::runtime_error("der Buddelschacht braucht 26 mal 14 m");
            if (k.spiel == SA::Teppich && (std::fabs(k.f.b.x - k.f.a.x - TP_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - TP_QUER) > .1f))
                throw std::runtime_error("der fliegende Teppich braucht 40 mal 16 m");
            if (k.spiel == SA::Eimer && (std::fabs(k.f.b.x - k.f.a.x - EI_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - EI_QUER) > .1f))
                throw std::runtime_error("die Eimerkette braucht 38 mal 18 m");
            if (k.spiel == SA::Frost && (std::fabs(k.f.b.x - k.f.a.x - FR_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - FR_QUER) > .1f))
                throw std::runtime_error("Kalte Füße braucht 36 mal 24 m");
            if (k.spiel == SA::Feuerwerk && (std::fabs(k.f.b.x - k.f.a.x - FW_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - FW_QUER) > .1f))
                throw std::runtime_error("das Feuerwerk braucht 36 mal 24 m");
            if (k.spiel == SA::Zugleich && (std::fabs(k.f.b.x - k.f.a.x - ZG_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - ZG_QUER) > .1f))
                throw std::runtime_error("Alles auf einmal braucht 34 mal 20 m");
            if (k.spiel == SA::Drachenflug && (std::fabs(k.f.b.x - k.f.a.x - DF_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - DF_QUER) > .1f))
                throw std::runtime_error("der Drachenflug braucht 36 mal 22 m");
            if (k.boss == BA::Drache && (std::fabs(k.f.b.x - k.f.a.x - 30) > .1f || std::fabs(k.f.b.z - k.f.a.z - 20) > .1f))
                throw std::runtime_error("der Drache braucht 30 mal 20 m");
            if (k.boss == BA::Staubkoenig && (std::fabs(k.f.b.x - k.f.a.x - 30) > .1f || std::fabs(k.f.b.z - k.f.a.z - 20) > .1f))
                throw std::runtime_error("der Staubkönig braucht 30 mal 20 m");
            if (k.spiel == SA::Garten && (std::fabs(k.f.b.x - k.f.a.x - GA_X * GA_MASS) > .1f || std::fabs(k.f.b.z - k.f.a.z - GA_Z * GA_MASS) > .1f))
                throw std::runtime_error("der Heckengarten braucht 30 mal 18 m");
            if (k.spiel == SA::Suppe && (std::fabs(k.f.b.x - k.f.a.x - SU_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - SU_QUER) > .1f))
                throw std::runtime_error("die Suppenküche braucht 24 mal 16 m");
            if (k.spiel == SA::Teller && (std::fabs(k.f.b.x - k.f.a.x - TE_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - TE_QUER) > .1f))
                throw std::runtime_error("Teller fangen braucht 20 mal 13 m");
            if (k.spiel == SA::Ponyjagd && (std::fabs(k.f.b.x - k.f.a.x - PJ_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - PJ_QUER) > .1f))
                throw std::runtime_error("die Ponyjagd braucht 84 mal 17 m");
            if (k.spiel == SA::Hof && (std::fabs(k.f.b.x - k.f.a.x - HOF_LANG) > .1f || std::fabs(k.f.b.z - k.f.a.z - HOF_QUER) > .1f))
                throw std::runtime_error("unser Hof braucht 36 mal 24 m");
            if (k.spiel == SA::Rollen && (std::fabs(k.f.b.x - k.f.a.x - RO_LANG) > .1f || k.f.b.z - k.f.a.z < 12))
                throw std::runtime_error("die große Kugel braucht 136 m Weg, mindestens 12 m breit");
            if (k.spiel == SA::Schlacht && (std::fabs(k.f.b.x - k.f.a.x - SB_LANG) > .1f || k.f.b.z - k.f.a.z < 16))
                throw std::runtime_error("die Schneeballschlacht braucht 96 m Weg, mindestens 16 m breit");
            if (k.spiel == SA::Glocken && (k.f.b.x - k.f.a.x < 16 || k.f.b.z - k.f.a.z < 11))
                throw std::runtime_error("das Glockenspiel braucht 16 mal 11 m");
            if (k.spiel == SA::Busch && std::fabs(k.f.b.x - k.f.a.x - 3 * BUSCH_RUNDE - 12) > .1f)
                throw std::runtime_error("das Gebüsch braucht genau 96 m");
            if (k.spiel == SA::Bruecke) {
                bool da[3] = {};
                for (auto& d : p.dinge)
                    for (int r = 0; r < 3; r++)
                        da[r] |= d.art == DA::Steine && k.f.drin(d.pos, 1) && d.pos.x > k.f.a.x + r * BR_RUNDE &&
                                 d.pos.x < k.f.a.x + r * BR_RUNDE + BR_BACH - 2;
                if (std::fabs(k.f.b.x - k.f.a.x - 3 * BR_RUNDE - 6) > .1f || !da[0] || !da[1] || !da[2])
                    throw std::runtime_error("die Brücke braucht genau 96 m und Steine vor jedem Bach");
            }
            if (k.spiel == SA::Ritt && (k.f.b.x - k.f.a.x != 32 || k.f.b.z - k.f.a.z != 18))
                throw std::runtime_error("der Schleimritt braucht einen Platz von 32 mal 18 m");
            if (k.spiel == SA::Krake && (!steine || std::none_of(p.dinge.begin(), p.dinge.end(), [&](auto& d) {
                    return d.art == DA::Krake && d.pos.x > k.f.a.x + 5 && d.pos.x < k.f.b.x - 5 &&
                           std::fabs(d.pos.z - k.f.a.z) < 1;
                })))
                throw std::runtime_error("der Krake sitzt am oberen Rand seines Platzes und braucht Pfeffer (steine)");
            if (k.spiel == SA::Katapult && (!wurf || !steine || !k.mitTor))
                throw std::runtime_error("Katapult braucht ein Tor, Katapulte und Steine auf dem Platz");
            if ((k.spiel == SA::Tennis && baeume != 3) || (k.spiel == SA::Billard && brunnen < 2))
                throw std::runtime_error("Tennis braucht 3 Wurfbäume am oberen Rand, Billard mindestens 2 Brunnen");
        }
        for (int n : laternen)
            if (n == 1) throw std::runtime_error("Kampfplatz braucht keine oder mindestens 2 Laternen");
        int blumen = 0;
        for (auto& d : p.dinge) blumen += d.art == DA::Bewohner;
        if (blumen < p.mindestens) throw std::runtime_error("mehr Bewohner verlangt als da sind");
        if (haufen > MAX_GEGNER - 24) throw std::runtime_error("zu viele Staubhaufen");
        for (V2 q : p.weg)
            if (!frei(q)) throw std::runtime_error("Wegpunkt liegt nicht auf begehbarem Boden");
        if (!frei(p.start) || !frei(p.ziel) || p.weg.empty()) throw std::runtime_error("Start, Ziel oder Weg ungültig");
        if (p.karren)  // er hält in der Mitte jedes Kampfplatzes, dort beginnt der Kampf
            for (auto& k : p.kampf)
                for (V2 da : {k.spiel == SA::Talfahrt ? V2{k.f.a.x + 6, k.f.mitte().z} : k.f.mitte(),
                              k.spiel == SA::Talfahrt ? V2{k.f.b.x - 4, k.f.mitte().z} : k.f.mitte()})
                    if (std::none_of(p.weg.begin(), p.weg.end(), [&](V2 q) { return laenge(q - da) < 1; }))
                        throw std::runtime_error("mit Karren muss der Weg durch die Mitte jedes Kampfplatzes führen");
        for (int i = 0; i < 3; i++) p.ziele[i] = j.at("ziele").at(i);
        for (auto& s : j.at("buch").at("vor")) p.vor.push_back(seite(s));
        for (auto& s : j.at("buch").at("nach")) p.nach.push_back(seite(s));
        return p;
    } catch (const std::exception& e) {
        throw std::runtime_error(datei + ": " + e.what());
    }
}

Karte Karte::lade(const std::string& text, const std::string& datei) {
    try {
        auto j = json::parse(text);
        Karte k;
        k.name = j.at("name");
        for (auto& f : j.at("boden")) k.plan.boden.push_back(flaeche(f));
        if (k.plan.boden.empty() || !verbunden(k.plan.boden))
            throw std::runtime_error("nicht alle Flächen hängen zusammen");
        for (auto& q : j.at("weg")) k.plan.weg.push_back(ort(q));
        k.plan.uhr = true;
        k.plan.waldAb = j.value("wald_ab", 1e9f);
        k.plan.schneeAb = j.value("schnee_ab", 1e9f);
        k.plan.burgAb = j.value("burg_ab", 1e9f), k.plan.strandAb = j.value("strand_ab", 1e9f), k.plan.glutAb = j.value("glut_ab", 1e9f), k.plan.wuesteAb = j.value("wueste_ab", 1e9f), k.plan.hoehleAb = j.value("hoehle_ab", 1e9f), k.plan.moorAb = j.value("moor_ab", 1e9f), k.plan.wolkeAb = j.value("wolke_ab", 1e9f);
        for (auto& x : j.value("haeuser", json::array()))
            k.plan.haeuser.push_back({x.at("was"), ort(x.at("ort")), x.value("dreh", 0.f), x.value("groesse", 1.f)});
        k.plan.uhrOrt = ort(j.at("uhr"));
        for (auto& s : j.at("stationen")) {
            k.stationen.push_back({s.at("nummer"), s.at("name"), ort(s.at("ort")), s.value("welt", "")});
            if (k.stationen.back().welt.empty())
                k.stationen.back().welt = k.stationen.size() > 1 ? k.stationen[k.stationen.size() - 2].welt : k.name;
            if (std::none_of(k.plan.weg.begin(), k.plan.weg.end(),
                             [&](V2 q) { return laenge(q - k.stationen.back().ort) < .01f; }))
                throw std::runtime_error("Station " + k.stationen.back().nummer + " liegt nicht auf dem Weg");
        }
        if (k.stationen.empty() || k.plan.weg.size() < 2) throw std::runtime_error("Weg oder Stationen fehlen");
        k.plan.start = k.plan.weg[0], k.plan.ziel = k.plan.weg.back();
        return k;
    } catch (const std::exception& e) {
        throw std::runtime_error(datei + ": " + e.what());
    }
}

// ---------- Wo man gehen darf ----------
// Geht es gleich auf demselben Platz weiter? Dann bleiben die Ranken zu, bis der nächste Teil anfängt
bool Welt::bleibt() const {
    if (kampf >= 0 || kampfZahl < 1 || kampfZahl >= int(plan.kampf.size())) return false;
    return laenge(plan.kampf[kampfZahl - 1].f.mitte() - plan.kampf[kampfZahl].f.mitte()) < .1f;
}
bool Welt::begehbar(V2 p, float r) const {
    if (!level) return Flaeche{{-FELD_X, -FELD_Z}, {FELD_X, FELD_Z}}.drin(p, r);
    if (kampf >= 0) return platz().drin(p, r);
    if (bleibt()) return plan.kampf[kampfZahl].f.drin(p, r);
    for (auto& f : plan.boden)
        if (flaecheOffen(f) && f.drin(p, r)) return true;
    return false;
}
bool Welt::gerade(V2 a, V2 b, bool ohneNass) const {  // freie Bahn?
    int n = int(laenge(b - a) / .5f) + 1;
    for (int k = 1; k < n; k++) {
        const V2 q = a + (b - a) * (float(k) / n);
        if (!begehbar(q, .45f)) return false;
        if (ohneNass && std::none_of(plan.boden.begin(), plan.boden.end(), [&](auto& f) { return !f.nass && flaecheOffen(f) && f.drin(q, .3f); })) return false;
    }
    return true;
}
// Nächstes Zwischenziel um Ecken herum: von Fläche zu Fläche, jeweils durch die Stelle, an der sie sich überlappen
V2 Welt::trocken(V2 von, V2 nach, bool& geht, bool ohneNass) const {
    geht = true;
    if (gerade(von, nach, ohneNass)) return nach;
    const auto& F = plan.boden;
    const int n = std::min(64, int(F.size()));
    int davor[64], reihe[64], a = 0, b = 0, ende = -1;  // rückwärts vom Ziel, damit der erste Treffer der Start ist
    float best = 1e9f;
    for (int i = 0; i < n; i++) davor[i] = -2;
    auto da = [&](int i) { return flaecheOffen(F[i]) && !(ohneNass && F[i].nass); };
    for (int i = 0; i < n; i++)
        if (da(i) && F[i].drin(nach, .3f)) {
            if (F[i].drin(von, .3f)) return nach;  // beide auf derselben Fläche, nur einer dicht am Rand: Sonst wäre die nächste Stelle der eigene Standort, und er zappelt
            davor[i] = -1, reihe[b++] = i;
        }
    auto tor = [&](int i, int k) {  // nächster Punkt der gemeinsamen Fläche
        V2 lo{std::max(F[i].a.x, F[k].a.x), std::max(F[i].a.z, F[k].a.z)},
            hi{std::min(F[i].b.x, F[k].b.x), std::min(F[i].b.z, F[k].b.z)};
        return V2{std::clamp(von.x, lo.x + .7f, hi.x - .7f), std::clamp(von.z, lo.z + .7f, hi.z - .7f)};
    };
    V2 q = nach;
    while (a < b && ende < 0) {
        const int i = reihe[a++];
        for (int k = 0; k < n; k++) {
            if (davor[k] != -2 || !da(k)) continue;
            if (std::min(F[i].b.x, F[k].b.x) - std::max(F[i].a.x, F[k].a.x) < 1.5f ||
                std::min(F[i].b.z, F[k].b.z) - std::max(F[i].a.z, F[k].a.z) < 1.5f)
                continue;
            davor[k] = i, reihe[b++] = k;
            if (!F[k].drin(von, .3f)) continue;
            V2 t = tor(i, k);
            if (laenge(t - von) < best) best = laenge(t - von), q = t, ende = k;
        }
    }
    geht = ende >= 0 || std::any_of(F.begin(), F.end(), [&](auto& f) { return flaecheOffen(f) && !(ohneNass && f.nass) && f.drin(von, 0) && f.drin(nach, 0); });  // beide ganz am Rand derselben Fläche
    return q;
}
bool Welt::fremd(V2 von, V2 nach) const {  // von hier kommt man nicht zu Fuß dorthin
    bool geht;
    trocken(von, nach, geht);
    return !geht;
}
V2 Welt::wegZu(V2 von, V2 nach) const {
    bool geht, hin;
    // Zwischen den Inseln ist Wasser oder nur Luft. Führt eine Brücke hinüber, dann über sie, auch wenn man daneben steht
    if (kampf < 0 && std::any_of(plan.boden.begin(), plan.boden.end(), [](auto& f) { return f.nass; }))
        if (const V2 t = trocken(von, nach, geht, true); geht) return t;
    const V2 q = trocken(von, nach, geht);
    if (geht) return q;
    for (auto& s : plan.treibsand)  // auf manche Insel führt nur der Treibsand
        if (s.partner >= 0 && begehbar(s.pos) && begehbar(plan.treibsand[size_t(s.partner)].pos)) {
            const V2 z = trocken(von, s.pos, hin);
            if (!hin) continue;
            trocken(plan.treibsand[size_t(s.partner)].pos, nach, hin);
            if (hin) return z;
        }
    return q;
}
void Welt::imFeld(V2& p, float r) const {
    auto hinein = [&](const Flaeche& f) {
        return V2{std::clamp(p.x, f.a.x + r, f.b.x - r), std::clamp(p.z, f.a.z + r, f.b.z - r)};
    };
    if (!level || kampf >= 0 || bleibt()) {
        p = hinein(kampf >= 0 ? platz()
                   : level    ? plan.kampf[kampfZahl].f
                              : Flaeche{{-FELD_X, -FELD_Z}, {FELD_X, FELD_Z}});
        return;
    }
    if (begehbar(p, r)) return;
    V2 best = p;
    float nah = 1e9f;
    for (auto& f : plan.boden) {
        if (!flaecheOffen(f)) continue;
        V2 q = hinein(f);
        float d = laenge(q - p);
        if (d < nah) nah = d, best = q;
    }
    p = best;
}

// Alle können so viel. Wer etwas gelernt hat, ist stärker, darum wachsen die Gegner mit: auf Leicht gar nicht, auf Mittel ein wenig, auf
// Hardcore am meisten. In Arena und Minispielen kann keiner etwas davon, dort bleibt alles, wie es ist
void Welt::lerne(int n) {
    for (auto& p : sp) p.lernt = std::clamp(n, 0, LERNEN);
    const float h = 1 + w.k.lern_haerte * float(int(stufe) * std::clamp(n, 0, LERNEN)) / 3;
    auto& s = w.stufe[size_t(stufe)];
    s.schaden *= h / lernHart, s.anzahl *= (1 + (h - 1) * .7f) / (1 + (lernHart - 1) * .7f);
    lernHart = h;
}
// ---------- Ablauf ----------
void Welt::starteLevel(const Werte& werte, const LevelPlan& p, Stufe s, const std::array<int, MAX_SPIELER>& helden,
                       uint32_t saat) {
    starte(werte, s, helden, saat);
    level = true;
    plan = p;
    if (const float h = plan.haerte[size_t(s)]; h != 1) w.stufe[size_t(s)].schaden *= h, w.stufe[size_t(s)].anzahl *= 1 + (h - 1) * .7f;
    leben = 3 - int(s);
    if (plan.arena)  // hier gibt es keine Richtungswahl, die Waffe wechselt man mit dem Steuerkreuz
        for (auto& q : sp) q.gelernt = q.aktiv;
    dinge = p.dinge;
    for (auto& q : lf) q.lebt = false;
    fallUhr = fallTreffer = 0;
    for (auto& q : sp) q.last = -1;
    brueckeBauen();
    lichtBauen();
    rollBauen();
    schlachtBauen();
    planken = {}, floss = {}, strandgut = {}, tauchen = {}, spiegel = {}, feuer = {}, schiff = {}, flucht = {}, loren = {}, eimer = {}, frost = {}, hopser = {}, feuerwerk = {}, zg = {}, flug = {}, drache = {}, faesser = {}, koenig = {}, teppich = {}, huetchen = {};
    schlote.clear();
    for (V2 q : plan.schlote) schlote.push_back({q, int(schlote.size() * 80) % SCHLOT_TAKT});  // versetzt
    if (std::any_of(plan.kampf.begin(), plan.kampf.end(), [](auto& k) { return k.spiel == SA::Planken; })) plBauen();
    ball = {};
    ball.pos = p.ball;
    warteschlange.clear(), schuebe.clear();
    ereignisse.clear();
    wellenPause = 0;
    for (int i = 0; i < MAX_SPIELER; i++) sp[i].pos = plan.start + V2{-3.f + i * 2.f, 0}, sp[i].blick = {0, 1}, sp[i].regt = takt, sp[i].sinkt = sp[i].sinkTief = sp[i].sandRuhe = 0;
    for (auto& d : dinge)
        if (d.art == DA::Haufen || d.art == DA::Baum) {
            d.wer = erzeuge(d.art == DA::Baum ? Art::Baum : Art::Haufen, d.pos);
            ge[d.wer].pos = d.pos;
            if (d.art == DA::Baum) d.nr = 99;
        }
    for (auto& d : dinge)
        if (d.art == DA::Schlaefer) {
            d.fertig = true;
            float f = (1 + w.mehrAnzahl[std::max(0, spielerzahl() - 1)] * w.stufe[int(stufe)].anzahl) * .5f;
            int n = 0;
            for (int a = 0; a < ARTEN; a++)
                for (int m = d.schar[a] ? std::max(1, int(std::lround(d.schar[a] * f))) : 0; m-- > 0; n++)
                    // für die Wellen bleiben immer genug Plätze frei
                    if (std::count_if(ge.begin(), ge.end(), [](auto& q) { return q.lebt; }) >= MAX_GEGNER - 18)
                        break;
                    else if (int g =
                                 erzeuge(Art(a), d.pos + V2{sinus(n * 2.4f), kosinus(n * 2.4f)} * (n ? 1.3f : 0.f));
                             g >= 0)
                        ge[g].z = GZ::Schlaeft, ge[g].blick = {sinus(g * 1.9f) * .8f, 1};
        }
    for (auto& d : dinge) zuSammeln += d.art == plan.sammeln && d.platz < 0;
    if (plan.sammeln == DA::Schneehaufen)
        zuSammeln = std::min(plan.soll, plan.soll / 2 + 2 * std::max(0, spielerzahl() - 1));
    for (auto& d : dinge)
        if (d.art == DA::Schneehaufen) d.t = 999;
    if (plan.karren) {
        zuSammeln = KUCHEN;
        karren.da = true;
        karren.pos = plan.start + V2{0, -2.4f};
        imFeld(karren.pos, 1);
    }
    zwei.assign(plan.zwei.size(), {}), quak.assign(plan.zwei.size(), {}), sumo = {}, sturm = {};
    blatt.assign(plan.blatt.size(), {}), klang.assign(plan.klang.size(), {}), brueckeT.assign(size_t(plan.bruecken), 0), brueckeNass.assign(size_t(plan.bruecken), 0), nass = nassKante = {}, frosch = {}, nb = {}, leib = {}, knarz = {}, stapf = {}, gross = {}, zaehne = {}, buddel = {}, stube = {}, gleis.assign(plan.gleis.size(), {}), fracht = {}, berta = {}, granit = {}, loreLauf = 0, herde.assign(plan.herde.size(), {}), decke = {}, waage = {}, kette = {}, ableiterRuhe.assign(plan.ableiter.size(), 0), pst = {}, dorfnot = {}, schafUhr = 0, schafMit.fill(-1);
    for (size_t k = 0; k < blatt.size(); k++)
        if (plan.blatt[k].licht >= 0) blatt[k].weg = 9999;  // Lichtsteine sind erst da, wenn ihr Kristall klingt
    irr.assign(plan.gabel.size(), {});
    for (size_t k = 0; k < irr.size(); k++) irrWuerfeln(k);
    tuerme.assign(plan.tuerme.size(), {}), kanone = {}, winde = {}, nimbus = {}, turmDran = turmLetzt = -1, turmUhr = 60, zug = {}, schnur = {1, 1, 1, 1};
    for (size_t t = 0; t < tuerme.size(); t++) tuerme[t].heil = plan.tuerme[t].haelt;
    for (int i = 0; i < MAX_SPIELER; i++) sicher[size_t(i)] = sp[size_t(i)].pos;
    for (auto& q : sp) q.stemmt = 0;
    oasenStarten();
    ereignisse.clear();
}

// So heißen sie in den Leveldateien und im Spielstand
const char* spielName(SA a) {
    static const char* N[SPIELE] = {"",          "tennis", "billard", "katapult", "talfahrt", "ritt",     "krake",   "busch",
                                    "bruecke",   "schlitten", "licht", "rollen",   "schlacht", "glocken", "fussball", "wuermchen", "scheibe", "kugel", "kristalle", "orgel", "hof", "armbrust", "geschwader", "loecher", "mauer", "suppe", "teller", "ponyjagd", "garten", "planken", "floss", "strandgut", "tauchen", "spiegel", "feuer", "schiff", "sandburg", "flucht", "loren", "eimer", "frost", "feuerwerk", "zugleich", "drachenflug", "jux", "teppich", "huetchen", "kegeln", "sphinx", "froschmaul", "laterne", "sumo", "zaehne", "buddeln", "gluehkinder", "pst", "dorfnot", "zugabe"};
    return N[int(a)];
}
void LevelPlan::laenger(int platz, int stufe) {
    if (platz < 0 || platz >= int(kampf.size())) return;
    auto& k = kampf[size_t(platz)];
    if (k.mehr) return;  // „Noch einmal": ist schon länger
    k.mehr = wertRegel(k.spiel).mehr[size_t(std::clamp(stufe, 0, 3))];
    const float je = k.spiel == SA::Talfahrt ? FAHRT_RUNDE : k.spiel == SA::Schlitten ? SCHL_RUNDE : k.spiel == SA::Busch ? BUSCH_RUNDE : k.spiel == SA::Kugel ? SK_RUNDE : k.spiel == SA::Floss ? FL_RUNDE
                     : k.spiel == SA::Flucht ? FU_RUNDE : k.spiel == SA::Planken ? PL_RUNDE : k.spiel == SA::Rollen ? RO_RUNDE : k.spiel == SA::Licht ? LI_RUNDE : k.spiel == SA::Schlacht ? SB_RUNDE : 0;
    if (je <= 0 || !k.mehr) return;  // die anderen spielen auf der Stelle
    // Kurz vor dem Ende des Platzes wird ein Stück eingesetzt, alles rechts davon rückt weiter
    const float ab = k.f.b.x - 8, um = je * float(k.mehr);
    auto x = [&](float& q) { if (q > ab && q < 1e8f) q += um; };
    auto v = [&](V2& q) { x(q.x); };
    auto f = [&](Flaeche& q) { x(q.a.x), x(q.b.x); };
    v(ziel), v(uhrOrt), v(kammer), v(ball), v(laden);
    for (float* q : {&waldAb, &schneeAb, &burgAb, &strandAb, &glutAb, &wuesteAb, &moorAb, &hoehleAb, &wolkeAb, &tischAb, &tischBis}) x(*q);
    for (auto* l : {&boden, &eis, &meer, &watt, &steg})
        for (auto& q : *l) f(q);
    for (auto* l : {&weg, &schlote, &portale})
        for (auto& q : *l) v(q);
    for (auto& q : kampf) {
        f(q.f), v(q.lager), v(q.heim), v(q.tor), v(q.kraftOrt);
        for (auto& b : q.berge) v(b);
    }
    for (auto& d : dinge) v(d.pos), v(d.loch);
    for (auto& q : treibsand) v(q.pos);
    for (auto& q : blatt) v(q.pos), v(q.a), v(q.b);
    for (auto& q : herde) v(q.a), v(q.b);
    for (auto& q : gabel) x(q.a), x(q.b);
    for (auto& q : zwei) v(q.griff[0]), v(q.griff[1]), v(q.ort);
    for (auto& q : seil) {
        f(q.f);
        for (auto& p : q.pfosten) v(p);
    }
    for (auto& q : leute) v(q.pos);
    for (auto* l : {&haeuser, &gedeck})
        for (auto& q : *l) v(q.pos);
}
int LevelPlan::wegBis(int platz) const {
    int ab = 0;  // derselbe Raum kann zweimal drankommen, deshalb der Reihe nach
    for (int j = 0; j <= platz && j < int(kampf.size()); j++) {
        int q = ab;
        while (q < int(weg.size()) && !kampf[size_t(j)].f.drin(weg[size_t(q)])) q++;
        if (q < int(weg.size()) || j == platz) ab = q;
    }
    return ab;
}
void Welt::nurSpielen(int platz, bool werten) {
    if (platz < 0 || platz >= int(plan.kampf.size())) return;
    if (werten) wertungStarten(plan.kampf[size_t(platz)].spiel);
    const auto& f = plan.kampf[size_t(platz)].f;
    nurPlatz = kampfZahl = platz, torOffen = true;
    wegNr = plan.wegBis(platz);
    V2 o = wegNr > 0 ? plan.weg[size_t(wegNr - 1)] : plan.start;  // letzter Wegpunkt davor
    // gleich drinnen am Rand, von dem man kommt
    o = {std::clamp(o.x, f.a.x + 3, f.b.x - 3), std::clamp(o.z, f.a.z + std::min(3.f, f.halb().z - .5f), f.b.z - std::min(3.f, f.halb().z - .5f))};
    if (karren.da) {
        karren.pos = {f.a.x + 6, f.mitte().z}, karren.nr = wegNr;
        for (auto& d : dinge)  // der Weg dorthin ist längst frei
            if (d.art == DA::Haufen || d.art == DA::Busch) d.fertig = true, d.t = 99;
    }
    // Im Halbkreis nebeneinander, vorn ist die Kamera: So findet jeder gleich seine Figur
    const int n = std::max(1, spielerzahl());
    for (int i = 0, nr = 0; i < MAX_SPIELER; i++) {
        const float q = float(nr) - float(n - 1) * .5f;
        sp[i].pos = o + V2{float(nr) * 1.6f, (n > 1 ? .5f : -.8f) - .3f * q * q};
        if (sp[i].aktiv) nr++;
        imFeld(sp[i].pos, .5f);
    }
}

int Welt::platten() const { return std::clamp(spielerzahl(), 1, MAX_SPIELER); }

bool Welt::gilt(const Ding& d) const {
    return d.art != DA::Laterne || d.platz < 0 || d.nr < std::max(LATERNEN_MIN, spielerzahl() + 1);
}
int Welt::dunkel() const {
    int n = 0;
    if (kampf >= 0)
        for (auto& d : dinge) n += d.art == DA::Laterne && d.platz == kampf && !d.fertig && gilt(d);
    return n;
}
const Ding* Welt::offenesLoch() {
    int n = int(zufall.n() % uint32_t(std::max(1, dunkel())));
    for (auto& d : dinge)
        if (d.art == DA::Laterne && d.platz == kampf && !d.fertig && gilt(d) && n-- == 0) return &d;
    return nullptr;
}

int Welt::dingBei(int i) const {
    if (!level) return -1;
    int b = -1;
    float nah = 2.1f;
    for (size_t k = 0; k < dinge.size(); k++) {
        auto& d = dinge[k];
        if (d.art == DA::Steine || d.art == DA::Katapult) {
            const bool geht = d.art == DA::Steine ? d.nr > 0 && !sp[i].stein : !d.nr && sp[i].stein;
            const float l = laenge(d.pos - sp[i].pos);
            if (geht && katapultHier(d) && wellenPause <= 0 && l < (d.art == DA::Steine ? 2.6f : KAT_R) && (b < 0 || l < nah)) nah = std::min(nah, l), b = int(k);
            continue;
        }
        if (d.art == DA::Feuerschale) {
            if (schaleFrei(d) && laenge(d.pos - sp[i].pos) < nah) nah = laenge(d.pos - sp[i].pos), b = int(k);
            continue;
        }
        if (d.art == DA::Seil) {
            if (seilFrei(d) && std::min(laenge(d.pos - sp[i].pos), d.nr ? laenge(d.loch - sp[i].pos) : 99.f) < nah) return int(k);
            continue;
        }
        if (d.art == DA::Laterne && spiel.art == SA::Wuermchen) continue;  // die füllen nur die Glühwürmchen
        bool lampe = d.art == DA::Laterne,
             truhe = d.art == DA::Truhe || d.art == DA::Goldtruhe || d.art == DA::Klangkiste;
        if (d.art == DA::Burgtor && amTor() && torHalt < torVoll && torPause <= 0 && torKaputt == 0 &&
            wellenPause <= 0 && sp[i].pos.x < d.pos.x + 2.2f && std::fabs(sp[i].pos.z - d.pos.z) < 2.6f)
            return int(k);
        if (d.fertig || !(kampf < 0 ? truhe || (lampe && d.platz < 0) : lampe && d.platz == kampf && gilt(d))) continue;
        if (lampe && (laenge(d.pos - sp[i].pos) > 1.8f || (kampf >= 0 && wellenPause > 0))) continue;
        if (laenge(d.pos - sp[i].pos) < nah) nah = laenge(d.pos - sp[i].pos), b = int(k);
    }
    return b;
}

// Eine Laterne geht an. Im Kampf blendet ihr Licht alles in der Nähe, und das Loch daneben fällt zu.
void Welt::zuende(int k) {
    auto& d = dinge[k];
    d.fertig = true;
    d.auf = 1;
    d.t = 0;
    melde(EA::Laterne, d.pos, d.platz >= 0 ? LICHT_WEIT : 0.f);
    if (d.platz < 0) {
        gesammelt += plan.sammeln == DA::Laterne;
        return;
    }
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[g].lebt && !steht(ge[g].art) && abstand(ge[g], d.pos) < LICHT_WEIT) {
            betaeube(g, 100);
            ge[g].schub = ge[g].schub + norm(ge[g].pos - d.pos) * (schwer(ge[g].art) ? 3.f : 8.f);
        }
    for (int i = 0; i < MAX_SPIELER; i++)  // das Licht tut gut: ein Herz für jeden in der Nähe
        if (sp[i].aktiv && laenge(sp[i].pos - d.pos) < LICHT_WEIT) heile(i, 2, -1);
    if (dunkel()) return;
    // Alle Löcher zu: Wer noch unten ist, bleibt unten. Die Teampunkte dafür gibt es trotzdem.
    for (Art a : warteschlange) teamPunkte += anteil(a);
    warteschlange.clear();
    melde(EA::AlleHell, feldMitte());
}

void Welt::oeffne(int k) {
    auto& d = dinge[k];
    if (d.art == DA::Laterne) return zuende(k);
    if (d.art == DA::Feuerschale) return schaleAn(k);
    if (d.art == DA::Steine || d.art == DA::Katapult) {
        d.auf = 0;
        if (d.wer >= 0) steinTun(d.wer, k);
        d.wer = -1;
        return;
    }
    if (d.art == DA::Seil) {
        constexpr int SPANNT[STUFEN] = {14, 9, 7, 5};  // so viele Sekunden bleibt das Stolperseil stramm
        d.auf = 0, d.prall = d.nr ? SPANNT[int(stufe)] * TAKT : 600, d.t = 0, d.hilft = d.wer;
        if (d.nr) return gutschrift(d.wer, 8), melde(EA::SeilZug, d.pos, float(d.wer), El::Kein, {1, 0});
        boss.offen = true;
        gutschrift(d.wer, 8);
        melde(EA::SeilZug, d.pos, float(d.wer));
        return;
    }
    if (d.art == DA::Burgtor) {
        d.auf = 0;
        int um = std::min(w.tor.repariert, torVoll - torHalt);
        torHalt += um, torPause = w.tor.pause;
        gutschrift(d.wer, 6);
        melde(EA::TorHeil, d.pos, float(um));
        return;
    }
    d.fertig = true;
    d.auf = 1;
    if (d.art == DA::Klangkiste) {
        note = true;
        melde(EA::Klang, d.pos);
        return;
    }
    melde(EA::Truhe, d.pos);
    if (d.art == DA::Goldtruhe) itemFuerAlle();
    diaLegen(d.pos + V2{0, .6f}, d.art == DA::Goldtruhe ? Dia::Rot : Dia::Gruen);
    int n = 0, alle = spielerzahl();
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        float a = (n++ - (alle - 1) * .5f) * .75f;  // im Bogen nach vorn
        V2 z = d.pos + V2{sinus(a), kosinus(a)} * 2.6f;
        imFeld(z, .5f);
        for (auto& s : stuecke)
            if (!s.lebt) {
                s = Stueck{true, d.herz, d.pos, z, d.pos, 0, i};
                break;
            }
    }
}

void Welt::holen(int i, V2 nach) {
    auto& p = sp[i];
    V2 alt = p.pos;
    if (!plan.zwei.empty() || !plan.gabel.empty() || !plan.stapf.empty() || !plan.blatt.empty()) hopser.fliegt[size_t(i)] = 0;  // sonst fliegt er vom neuen Ort zurück
    p.pos = nach + V2{(i - 1.5f) * .8f, .6f};
    imFeld(p.pos, .5f);
    if (!plan.blatt.empty()) {  // nicht ins Wasser: dorthin, wo der andere zuletzt sicher stand
        int wer = i;
        float nah = 1e9f;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != i && sp[size_t(k)].aktiv && laenge(sp[size_t(k)].pos - nach) < nah) nah = laenge(sp[size_t(k)].pos - nach), wer = k;
        if (imTeich(p.pos) && blattBei(p.pos) < 0) p.pos = nah < 3 ? sicher[size_t(wer)] : sicher[size_t(i)];
        nass[size_t(i)] = nassKante[size_t(i)] = 0, sicher[size_t(i)] = p.pos;
    }
    p.schub = {};
    p.schiebt = 0;
    p.schutz = std::max(p.schutz, 60);
    melde(EA::Geholt, alt, float(i), El::Kein, p.pos);
    // Niemand wird nachgezogen: Er verschwindet und taucht blinkend wieder auf. Nur ein kleiner Schritt, etwa wenn ein
    // Kampf beginnt, passiert einfach so, sonst bräche mitten drin der Schlag ab
    if (laenge(p.pos - alt) > HOL_SCHRITT && p.z != SZ::Blase) {
        const V2 ziel = p.pos;
        p.pos = alt;
        auftauchen(i, ziel, false);
    }
}

// Die Gruppe bleibt in einem Bild. Wer weiter will, zieht nach kurzem Drücken alle nach, die gerade stillstehen.
void Welt::zusammen() {
    if (vzFliegt()) return;  // auf den Gänsen bleibt sowieso jeder im Bild
    if (zusammenPause > 0) zusammenPause--;
    for (int& r : holRuhe) r = std::max(0, r - 1);
    const Ding* wen = fehlender();
    const V2 dort = wen                ? wen->pos
                    : plan.weg.empty() ? plan.ziel
                                       : plan.weg[std::min(wegNr, int(plan.weg.size()) - 1)];  // hier geht es weiter
    // Wer am Ziel auf die anderen wartet, wird nicht weggezogen
    auto amZiel = [&](int k) {
        return !wen && !karren.da && kampfZahl >= int(plan.kampf.size()) && laenge(sp[k].pos - plan.ziel) < 2.2f;
    };
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || p.sinkt || fort(i)) continue;  // unter dem Sand hält ihn keiner fest, und wer gerade weg ist, taucht schon wieder auf
        V2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != i && sp[k].aktiv)
                lo = {std::min(lo.x, sp[k].pos.x), std::min(lo.z, sp[k].pos.z)},
                hi = {std::max(hi.x, sp[k].pos.x), std::max(hi.z, sp[k].pos.z)};
        const bool allein = lo.x > hi.x;
        if (allein && !karren.da) return;
        V2 s = stand[i];  // wer schon zu weit weg ist, darf stehen bleiben, aber nicht noch weiter
        V2 q = p.pos;
        if (!allein)
            q = {std::clamp(p.pos.x, std::min(hi.x - WEITE_X, s.x), std::max(lo.x + WEITE_X, s.x)),
                 std::clamp(p.pos.z, std::min(hi.z - weiteZ(), s.z), std::max(lo.z + weiteZ(), s.z))};
        if (karren.da) {
            V2 k = karren.pos;
            q = {std::clamp(q.x, std::min(k.x - KARREN_X, s.x), std::max(k.x + KARREN_X, s.x)),
                 std::clamp(q.z, std::min(k.z - KARREN_Z, s.z), std::max(k.z + KARREN_Z, s.z))};
        }
        if (laenge(q - p.pos) < 1e-4f) {
            if (!plan.pilze || !imTeich(p.pos)) p.schiebt = std::max(0, p.schiebt - 1);  // wer auf einem Pilz im See auf die anderen wartet, hüpft und drückt nur ab und zu
            continue;
        }
        p.pos = begehbar(q, .45f) ? q : stand[i];  // an Ecken stehen bleiben, statt auf einen anderen Weg zu rutschen
        p.schiebt += 2;
        if (p.schiebt > 40 && zusammenPause == 0) zusammenPause = 240, melde(EA::Zusammen, p.pos, float(i));
        if (p.schiebt < 150) continue;
        // Abgehängt vom Karren: wird selbst dorthin geholt, statt die anderen zu sich zu ziehen. Sonst stünde er für
        // immer allein.
        if (karren.da && (std::fabs(p.pos.x - karren.pos.x) > KARREN_X + .3f ||
                          std::fabs(p.pos.z - karren.pos.z) > KARREN_Z + .3f || karren.allein > 20 * TAKT)) {
            p.schiebt = 0;
            holen(i, karren.pos + V2{0, 2});
            continue;
        }
        auto fern = [&](int k) {
            return k != i && sp[k].aktiv &&
                   (std::fabs(sp[k].pos.x - p.pos.x) > WEITE_X * .5f ||
                    std::fabs(sp[k].pos.z - p.pos.z) > weiteZ() * .5f);
        };
        auto trennt = [&](int k) {  // hierher geholt, wäre er zu weit vom Dritten weg
            for (int m = 0; m < MAX_SPIELER; m++)
                if (m != i && m != k && sp[m].aktiv && std::fabs(sp[m].pos.x - p.pos.x) > WEITE_X && std::fabs(sp[m].pos.x - p.pos.x) > std::fabs(sp[m].pos.x - sp[k].pos.x)) return true;
            return false;
        };
        bool zieht = false;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (fern(k)) {
                if (amZiel(k) || trennt(k) || (sp[k].laeuft && (!sp[k].computer || p.computer)))  // Computer kommen Menschen nach
                    zieht = true;
                else if (holRuhe[k] == 0)  // höchstens alle drei Sekunden, sonst reißen zwei an einem
                    holen(k, p.pos), holRuhe[k] = 180;
            }
        if (!zieht) p.schiebt = 0;
        if (p.schiebt < 360) continue;
        // Beide Seiten ziehen: Es kommt nach, wer auf dem Weg weiter hinten ist
        p.schiebt = 0;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (fern(k)) {
                if (laenge(sp[k].pos - dort) < laenge(p.pos - dort)) {
                    holen(i, sp[k].pos);
                    break;
                }
                holen(k, p.pos);
            }
    }
}

void Welt::unterwegs() {
    zusammen();
    if (plan.dorf) return;
    if (portal()) portalTakt();
    for (int i = 0; i < MAX_SPIELER; i++)
        if (auto& q = winzig[size_t(i)]; sp[i].aktiv && !q && plan.aufTisch(sp[i].pos.x)) {
            const bool erster = std::none_of(winzig.begin(), winzig.end(), [](bool a) { return a; });
            q = true, melde(EA::Winzig, sp[i].pos, float(i), El::Kein, {erster ? 1.f : 0.f, 0});
        }
    // Nächster Wegpunkt: zeigt den Weg, führt die Computerspieler
    ohneWeiter++;
    if (karren.da) {  // mit Karren zählt nur, wie weit der schon ist
        if (karren.nr != wegNr || karren.halt == KH::Faehrt) ohneWeiter = 0;
        wegNr = karren.nr;
    }
    // Nach einem langen Minispiel sind alle schon viel weiter, als hier gezählt wurde: Sonst zeigt der Pfeil zurück
    if (!karren.da && kampf < 0)
        for (auto& p : sp)
            for (int k = std::min(kampfZahl < int(plan.kampf.size()) ? plan.wegBis(kampfZahl) : int(plan.weg.size()), int(plan.weg.size()) - 1); p.aktiv && p.z != SZ::Blase && k > wegNr; k--) {
                const V2 a = plan.weg[size_t(k - 1)], v = plan.weg[size_t(k)] - a;
                const float f = std::clamp(punkt(p.pos - a, v) / std::max(.01f, punkt(v, v)), 0.f, 1.f);
                if (laenge(a + v * f - p.pos) < 2.5f) wegNr = k, ohneWeiter = 0;
            }
    for (auto& p : sp)
        if (!karren.da && p.aktiv && wegNr < int(plan.weg.size())) {
            bool da = laenge(plan.weg[wegNr] - p.pos) < 3;
            if (!da && wegNr + 1 < int(plan.weg.size()))
                da = laenge(plan.weg[wegNr + 1] - p.pos) < laenge(plan.weg[wegNr + 1] - plan.weg[wegNr]) - 1.5f;
            if (da) wegNr++, ohneWeiter = 0;
        }
    if (atem > 0) {
        atem--;
        return;
    }
    // Kampfplatz: beginnt, wenn alle da sind. Nachzügler werden nach kurzer Zeit geholt.
    if (kampfZahl < int(plan.kampf.size())) {
        auto& f = plan.kampf[kampfZahl].f;
        int drin = 0, erster = -1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && f.drin(sp[i].pos, .3f) && std::fabs(sp[i].pos.x - f.mitte().x) < (f.b.x - f.a.x) / 2 - 2) drin++, erster = erster < 0 ? i : erster;
        imPlatz = drin ? imPlatz + 1 : 0;
        // Wer mehr als den halben Platz hinter sich hat, löst den Kampf sofort aus. So läuft niemand daran vorbei.
        int hin = 0, weg = int(plan.weg.size()) - 1;
        while (hin < weg && !f.drin(plan.weg[hin + 1])) hin++;
        while (weg > hin && !f.drin(plan.weg[weg - 1])) weg--;
        bool durch = false;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && f.drin(sp[i].pos) &&
                laenge(sp[i].pos - plan.weg[weg]) < .6f * laenge(sp[i].pos - plan.weg[hin]))
                durch = true, erster = i;
        if (bleibt()) durch = true, erster = 0;
        while (erster >= 0 && !sp[erster].aktiv) erster++;
        if (karren.da) {
            durch = laenge(karren.pos -
                           (plan.kampf[kampfZahl].spiel == SA::Talfahrt ? V2{f.a.x + 6, f.mitte().z} : f.mitte())) < 1;
            drin = 0;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && (erster < 0 || laenge(sp[i].pos - karren.pos) < laenge(sp[erster].pos - karren.pos)))
                    erster = i;
        }
        if (durch || (drin && (drin == spielerzahl() || imPlatz > 150))) {
            for (auto& g : ge)                        // wer unterwegs noch hinterherläuft, zerfällt
                if (g.lebt && g.z == GZ::Schlaeft) {  // Schläfer am Weg schlafen weiter
                    if (f.drin(g.pos)) weck(int(&g - ge.data()));
                } else if (g.lebt && !steht(g.art) && !f.drin(g.pos)) {
                    kuchenZurueck(g);
                    melde(EA::Staub, g.pos, 1);
                    g.lebt = false;
                }
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && !f.drin(sp[i].pos, 1)) holen(i, karren.da ? karren.pos + V2{0, 2} : sp[erster].pos);
            for (auto& q : pf) q.lebt &= f.drin(q.pos);  // Pfähle vom Weg wecken sonst noch, was dort schläft
            kampf = kampfZahl;
            karren.vorher = karren.kuchen;
            imPlatz = 0;
            for (int i = 0; i < MAX_SPIELER; i++)  // auch wer gerade weg ist, taucht auf dem Platz wieder auf
                if (sp[i].aktiv) imFeld(sp[i].pos, .5f), imFeld(hopser.nach[size_t(i)], .5f), sp[i].schiebt = 0;
            melde(EA::Platz, f.mitte(), float(kampf));
            fahnen = {}, fahnenZeit = 0;
            torHeil();
            welleStarten(0);
            if (!countdown()) wellenPause = 80;
            return;
        }
    } else {  // Ziel: erst wenn alle da sind. Wer noch eine Truhe öffnet, hat kurz Zeit dafür.
        bool einer = false, alle = true;
        for (auto& p : sp)
            if (p.aktiv) {
                float d = laenge(p.pos - plan.ziel);
                einer |= d < (karren.da ? 10.f : 2.2f);  // auf dem Ziel steht der Karren
                alle &= d < (karren.da ? 12.f : 4.5f);
            }
        zielZeit = einer ? zielZeit + 1 : 0;
        if (karren.da && karren.halt != KH::Ziel) return;
        if (fehltPause > 0) fehltPause--;
        if (gesammelt < plan.mindestens) {
            if (einer && fehltPause == 0)
                fehltPause = 420, melde(EA::Fehlt, plan.ziel, float(plan.mindestens - gesammelt));
            return;
        }
        if (einer && (alle || zielZeit > ZIEL_WARTET)) {
            for (int k = 0; k < MAX_SPIELER; k++)
                if (sp[k].aktiv && laenge(sp[k].pos - plan.ziel) > 6) holen(k, plan.ziel);
            gewonnen = true;
            if (neuland) itemFuerAlle();
            if (karren.da) {
                for (auto& g : ge)
                    if (g.lebt && !steht(g.art)) kuchenZurueck(g), g.lebt = false;
                gesammelt = karren.kuchen;
            }
            melde(EA::Sieg, plan.ziel);
            return;
        }
    }
    // Klangplatten: alle zugleich. Wer lange probiert, braucht eine weniger.
    if (torOffen) return;
    int nr = 0, unten = 0;
    for (auto& d : dinge) {
        if (d.art != DA::Platte || nr >= platten()) continue;
        int war = d.wer;
        d.wer = -1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && laenge(sp[i].pos - d.pos) < 1.15f) d.wer = i;
        if (d.wer >= 0 && war < 0) melde(EA::Platte, d.pos, float(nr));
        unten += d.wer >= 0;
        nr++;
    }
    if (unten) plattenGeduld++;
    int noetig = std::max(1, platten() - plattenGeduld / (40 * TAKT));
    plattenZeit = nr && unten >= noetig ? plattenZeit + 1 : 0;
    if (plattenZeit > 30) {
        torOffen = true;
        for (auto& d : dinge)
            if (d.art == DA::Tor || d.art == DA::Platte) {
                d.fertig = true;
                if (d.art == DA::Tor) melde(EA::Tor, d.pos);
            }
    }
}

void Welt::dingeTakt() {
    for (size_t n = 0; n < dinge.size(); n++) {
        auto& d = dinge[n];
        if (d.fertig) {
            d.t++;
            continue;
        }
        if (d.art == DA::Schneehaufen) d.t = std::min(d.t + 1, 999);
        if (d.art == DA::Baum || d.art == DA::Schneehaufen || d.art == DA::Eisfels || d.art == DA::Gloeckchen ||
            d.art == DA::Podest)
            continue;
        if (d.auf > 0 && (d.wer < 0 || sp[d.wer].oeffnet != int(n))) d.auf = std::max(0.f, d.auf - .02f);
        if (d.art != DA::Saft && d.art != DA::Keks) continue;
        bool keks = d.art == DA::Keks, nimmt = false,
             noetig = false;  // bleibt stehen, solange niemand in der Nähe Hilfe braucht
        float r = w.k.saft_radius + .7f * (spielerzahl() - 1);
        for (auto& p : sp)
            if (p.aktiv && p.z != SZ::Blase)
                nimmt |= laenge(p.pos - d.pos) < 1.1f,
                    noetig |= laenge(p.pos - d.pos) < r && (keks ? p.energie < 100 : p.leben < p.maxLeben);
        if (!nimmt || !noetig) continue;
        d.fertig = true;
        melde(keks ? EA::Keks : EA::Saft, d.pos, r);
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && laenge(sp[i].pos - d.pos) < r) {
                if (keks)
                    sp[i].energie = 100;
                else
                    heile(i, int(w.k.saft_heilt), -1);
            }
    }
    for (auto& s : stuecke) {
        if (!s.lebt) continue;
        auto& p = sp[s.fuer];
        s.t++;
        if (s.t <= 40)
            s.pos = s.von + (s.nach - s.von) * (s.t / 40.f);
        else if (s.t > STUECK_WARTET)  // fliegt von selbst zum Besitzer
            s.pos = s.pos + norm(p.pos - s.pos) * std::min(12.f * DT, laenge(p.pos - s.pos));
        if (s.t > 40 && laenge(p.pos - s.pos) < 1.f) {
            s.lebt = false;
            if (s.herz)
                p.maxLeben += 2, p.leben = p.maxLeben;
            else
                p.energie = 100;
            melde(EA::Stueck, p.pos, float(s.fuer), El::Kein, {s.herz ? 1.f : 0.f, 0});
        }
    }
}
}  // namespace sim
