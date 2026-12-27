// Die gerade offenen wunden Punkte der Bosse, zum Anvisieren (L) und Werfen. Plan: docs/WERFEN.md
#include "sim.h"
namespace sim {
// Falsch: Einen mit dieser Nummer gibt es gerade nicht
bool Welt::zielpunkt(int nr, V2& ort) const {
    if (nr < 0 || !bossKampf() || boss.teil[0] < 0) return false;
    V2 v[4];
    int n = 0;
    const auto& g = ge[size_t(boss.vorn())];
    const V2 vorn = g.pos + g.blick * (.4f + g.dick), hinten = g.pos - g.blick * (.4f + g.dick);
    const bool weg = boss.z == BZ::Auftritt || boss.z == BZ::Wandel || boss.z == BZ::Befreit;
    if (weg) return false;
    switch (boss.art) {
        case BA::Rasselina:  // die Rassel steckt im Boden
            if (rkSteckt()) v[n++] = rassel.ort;
            break;
        case BA::Drache:  // am Boden ist die Nase weich
            if (drache.liegt) v[n++] = vorn;
            break;
        case BA::Granit:  // sein Ohr, solange die Faust im Moos steckt
            if (grSteckt()) v[n++] = grSchulter();
            break;
        case BA::Grossmaul:  // der Zahn, solange der Balken hält
            if (gross.maul == GM_KLEMMT) v[n++] = vorn;
            break;
        case BA::Knochenritter:
            if (ritter.ab && boss.teil[1] >= 0) v[n++] = ritter.kopf;
            if (ritter.wache || (boss.z == BZ::Luecke && ritter.luecke)) v[n++] = hinten;
            break;
        case BA::Kanonengolems:
            for (int k = 0; k < 3; k++)
                if (const int t = boss.teil[size_t(k)]; t >= 0 && golem.liegt[size_t(k)] && ge[size_t(t)].lebt) v[n++] = ge[size_t(t)].pos;
            break;
        case BA::Berta:
            if (btSteckt()) v[n++] = hinten;
            break;
        case BA::Ruediger:  // das offene Maul
            if (ruOffen()) v[n++] = g.pos;
            break;
        case BA::Klunkerkoenig:  // mitten ins Gesicht
            if (meister.panzer) v[n++] = g.pos;
            break;
        default: break;
    }
    if (!n && boss.z == BZ::Wanken) v[n++] = g.pos;
    if (nr >= n) return false;
    return ort = v[nr], true;
}
}  // namespace sim
