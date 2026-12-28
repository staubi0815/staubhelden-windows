// Der Lohn für das Finale: Wer Nimbus geholfen hat, hat für immer Wolkenflügel und die Walpfeife. Bauplan in docs/WOLKEN.md
// Wolkenflügel: Jeder Held gleitet mit gehaltenem B, überall außer in Minispielen und in der Arena (luft.cpp fragt fliegtSacht).
// Walpfeife: einmal je Level für alle zusammen. Nimbus zieht über alle hinweg: Gegner zerfallen, Gefahren verwehen, alle sind wieder heil.
// Einen Boss besiegt er nicht, der hat ja eine Aufgabe für die Helden. Sein Gefolge und seine Angriffe sind aber weg
#include <algorithm>
#include "sim.h"
namespace sim {
constexpr int WAL_WIRKT = 80, WAL_LANG = 200;
constexpr float WAL_WEIT = 26;
bool Welt::fliegtSacht(int i, bool haelt) const {
    const auto& p = sp[size_t(i)];
    return lohn && haelt && p.vy < 0 && !p.schlag && !p.taucht && p.sturz <= 0 && p.hagel <= 0 && spiel.art == SA::Keins && !imDorf();
}
bool Welt::walPfeifen(int i) {
    if (pfeife <= 0 || wal.t || gewonnen || verloren) return false;
    bool lohnt = !ruhig() || bossKampf();
    for (auto& p : sp) lohnt |= p.aktiv && (p.z == SZ::Blase || p.leben < p.maxLeben);
    if (!lohnt) return false;
    pfeife--, wal.t = 1, wal.ort = sp[size_t(i)].pos;
    for (int g = 0; g < MAX_GEGNER; g++)  // alle schauen nach oben
        if (ge[size_t(g)].lebt && !steht(ge[size_t(g)].art) && ge[size_t(g)].art != Art::Teil && ge[size_t(g)].z != GZ::Schlaeft && ge[size_t(g)].z != GZ::Entsteht) betaeube(g, WAL_WIRKT + 10);
    melde(EA::WalKommt, wal.ort, float(i));
    return true;
}
void Welt::walTakt() {
    if (!wal.t) return;
    for (auto& p : sp)  // solange er kommt, passiert keinem etwas
        if (p.aktiv && wal.t < WAL_WIRKT + 60) p.schutz = std::max(p.schutz, 3);
    if (++wal.t > WAL_LANG) wal.t = 0;
    if (wal.t != WAL_WIRKT) return;
    for (auto& f : gf)
        if (f.lebt && !f.freund) f.lebt = false;
    for (auto& s : gs)
        if (s.lebt && s.art == GA::Feind) s.lebt = false;
    for (auto& g : ge)
        if (g.lebt && !steht(g.art) && g.art != Art::Teil && g.z != GZ::Schlaeft && laenge(g.pos - wal.ort) < WAL_WEIT) melde(EA::Staub, g.pos, 1), kuchenZurueck(g), g.lebt = false, besiegt++;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (!p.aktiv) continue;
        if (p.z == SZ::Blase) befreie(i, -1);
        heile(i, p.maxLeben, -1);
    }
    melde(EA::WalWirkt, wal.ort);
}
}  // namespace sim
