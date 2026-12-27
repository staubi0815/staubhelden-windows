// Bosse mit eigenem Ablauf: Rüdiger, Knarz, Großmaul, Berta und Opa Granit. Hier steht nur, was gerade zu sehen und anzuvisieren ist,
// damit sie dieselben Zeichen zeigen wie die Bosse mit Ziel: Gelb, Grün mit Sternen, Grau-Blau. Am Kampf selbst ändert das nichts
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
bool Welt::eigenerBoss() const { return boss.art == BA::Ruediger || boss.art == BA::Knarz || boss.art == BA::Grossmaul || boss.art == BA::Berta || boss.art == BA::Granit; }
bool Welt::eigenPanzer() const {  // Schläge zählen gerade kaum
    if (!eigenerBoss() || (boss.art == BA::Knarz && knarz.innen) || (boss.z == BZ::Luecke && boss.puste)) return false;
    return boss.z == BZ::Laeuft || boss.z == BZ::Angriff || boss.z == BZ::Luecke || boss.z == BZ::Zieht;
}
bool Welt::eigenOffen(ZielOrt& o) const {  // hierhin hauen
    if (!eigenerBoss() || boss.teil[0] < 0) return false;
    const auto& g = ge[size_t(boss.teil[0])];
    if (boss.art == BA::Knarz && knarz.innen && knarz.ruecken) return o = {g.pos, 2.4f, 1.4f}, true;
    if (boss.z == BZ::Luecke && boss.puste && !boss.luft) return o = {g.pos, 2.4f + g.dick, g.dick + 1.2f}, true;  // außer Puste
    if (boss.z != BZ::Wanken) return false;
    switch (boss.art) {
        case BA::Knarz: return o = {g.pos + V2{0, knarz.innen ? 0.f : .6f}, knarz.innen ? 2.4f : 5.f, knarz.innen ? 1.4f : 2.7f}, true;
        case BA::Grossmaul: return o = {gmMund() + g.blick * .5f, 3.2f, 1.4f}, true;
        case BA::Berta: return btSteckt() ? (o = {g.pos - btWand(berta.steckt) * 1.9f, 3.f, 1.6f}, true) : false;
        case BA::Granit: return o = {grSchulter(), GR_HOCH + 2.f, 1.3f}, true;
        default: return o = {g.pos, 2.4f, g.dick + 1.3f}, true;
    }
}
int Welt::eigenStuecke() const { return !eigenPanzer() ? 0 : boss.art == BA::Ruediger ? ruSoll() : boss.art == BA::Knarz ? kzSoll() : 1; }
int Welt::eigenFertig() const { return boss.art == BA::Ruediger ? ruediger.satt : boss.art == BA::Knarz ? std::min(kzSoll(), kzSchlafen()) : 0; }
int Welt::eigenRatlos() const {  // so lange kommt schon niemand weiter
    switch (boss.art) {
        case BA::Ruediger: return ruediger.geduld;
        case BA::Knarz: return knarz.innen ? 0 : knarz.ratlos;
        case BA::Grossmaul: return gross.geduld;
        case BA::Berta: return berta.geduld;
        case BA::Granit: return granit.geduld;
        default: return 0;
    }
}
// Womit sich jetzt etwas tun lässt. jetzt = false: Das kommt gleich dran
std::vector<ZielOrt> Welt::eigenOrte() const {
    std::vector<ZielOrt> o;
    if (!eigenerBoss() || !bossKampf() || boss.teil[0] < 0) return o;
    const auto& g = ge[size_t(boss.teil[0])];
    const bool kampf = eigenPanzer(), an = boss.z == BZ::Angriff;
    switch (boss.art) {
        case BA::Ruediger: {
            if (!kampf) break;
            const bool offen = ruOffen(), traegt = std::any_of(sp.begin(), sp.end(), [&](auto& p) { return p.aktiv && p.last >= 0 && dinge[size_t(p.last)].art == DA::Bruch && dinge[size_t(p.last)].nr == int(BR::Melone); });
            if (offen) o.push_back({g.pos, 3.4f, g.dick + .9f});
            else if (boss.z == BZ::Laeuft && ruediger.ruhe <= 0) o.push_back({g.pos, 1.8f, 1.7f});  // er lauscht: Hüpft jemand?
            std::vector<std::pair<float, V2>> m;
            for (int n : ruediger.melone)
                if (n >= 0 && !dinge[size_t(n)].fertig) m.push_back({laenge(dinge[size_t(n)].pos - g.pos), dinge[size_t(n)].pos});
            std::stable_sort(m.begin(), m.end(), [](auto& a, auto& b) { return a.first < b.first; });
            for (size_t k = 0; k < m.size(); k++) o.push_back({m[k].second, 1.2f, .75f, offen && !traegt && k < 2});
            break;
        }
        case BA::Knarz:
            if (!kampf || knarz.innen) break;
            if (const auto& u = knarz.fuss[size_t(knarz.dran)]; u.z == KZF_STECKT) o.push_back({u.ort, 1.9f, 1.5f});
            for (int s = 0; s < 2 && kzWackelt(); s++)
                if (knarz.hielt[size_t(s)] < 0) o.push_back({kzKordel(s), 2.6f, 1.f});
            break;
        case BA::Grossmaul: {
            if (!kampf) break;
            const bool auf = gross.maul == GM_AUF, traegt = std::any_of(gross.balken.begin(), gross.balken.end(), [](auto& q) { return q.wer >= 0; });
            if (auf) o.push_back({gmMund() + g.blick * .5f, 3.f, 1.15f});
            for (auto& q : gross.balken)
                if (q.wer < 0 && q.neu < 20) o.push_back({q.pos, 1.2f, 1.1f, !traegt});
            break;
        }
        case BA::Berta: {
            if (!kampf || btSteckt()) break;
            const bool hoert = berta.klang >= 0 || berta.zielK >= 0;
            std::vector<std::pair<float, V2>> m;
            for (int k = 0; k < BT_GLOCKEN; k++)
                if (!berta.glocke[size_t(k)].verbogen && berta.klang != k && berta.zielK != k) m.push_back({-laenge(btGlocke(k) - g.pos), btGlocke(k) - btWand(k) * .5f});
            std::stable_sort(m.begin(), m.end(), [](auto& a, auto& b) { return a.first < b.first; });
            for (size_t k = 0; k < m.size(); k++) o.push_back({m[k].second, 2.8f, 1.2f, !hoert && k < 3});  // die weit weg zuerst, da hat man Zeit zum Weglaufen
            break;
        }
        case BA::Granit:
            if (granit.z == GR_STECKT && boss.z == BZ::Wanken) {
                const bool kitzelt = granit.wurm || std::any_of(granit.kitzelt.begin(), granit.kitzelt.end(), [](int k) { return k > 0; });
                if (!kitzelt) o.push_back({grDaumen(), 1.4f, 1.f});
                if (std::none_of(granit.auf.begin(), granit.auf.end(), [](float u) { return u > 0; })) o.push_back({grGelenk(), 1.4f, 1.1f});
            } else if (kampf)
                for (int k = 0; k < GR_MOOSE; k++)
                    if (!granit.platt[size_t(k)]) o.push_back({grMoos(k), 1.2f, 2.f, an && boss.angriff == 0 && granit.schwebt > 0 && !granit.gesperrt});
            break;
        default: break;
    }
    return o;
}
// Was davon ein Ziel zum Werfen und Schießen ist. Seile, Balken und Moos sind keins
void Welt::eigenZiele(std::vector<V2>& v) const {
    if (ZielOrt o; eigenOffen(o)) return v.push_back(o.ort);
    if (boss.art == BA::Ruediger && ruOffen()) v.push_back(ge[size_t(boss.teil[0])].pos);
    if (boss.art == BA::Knarz && !knarz.innen && knarz.fuss[size_t(knarz.dran)].z == KZF_STECKT) v.push_back(knarz.fuss[size_t(knarz.dran)].ort);
    if (boss.art == BA::Berta)
        for (auto& o : eigenOrte())
            if (o.jetzt) v.push_back(o.ort);
}
void Welt::eigenKling(int i, int held, Ha art, V2 richtung) {  // klingt wie jeder andere Panzer, ein bisschen kommt hier aber durch
    if (i != boss.teil[0] || held < 0 || art == Ha::Neben || !eigenPanzer() || ge[size_t(i)].blitz > 0) return;
    melde(EA::PanzerKling, ge[size_t(i)].pos, float(held), El::Kein, richtung);
}
}  // namespace sim
