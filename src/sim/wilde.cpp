// Drei für die Arena: der Bombenträger rennt und lässt sich wegschießen, der Kippstein fällt um und zeigt den Rücken, der
// Golem ist langsam, stark und kommt nach jedem Angriff aus der Puste. Siehe docs/GEGNER.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
static V2 wendet(V2 von, V2 nach, float hoechstens) {
    float a = std::atan2(von.x, von.z), d = std::remainder(std::atan2(nach.x, nach.z) - a, 6.28319f);
    a += std::clamp(d, -hoechstens, hoechstens);
    return {std::sin(a), std::cos(a)};
}
// Die Zündschnur brennt: Er rennt in Schlangenlinien auf einen Helden zu. Ein Treffer schießt ihn davon wie einen Pustepilz
void Welt::lunte(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 dort = sp[ziel].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    if (g.frist++ % 50 == 0) melde(EA::LunteZischt, g.pos);
    if (weit < a.reichweite) {
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(46, ansagezeit(a.ansage));
        gefahr(GF::Kreis, g.pos, g.pos, LUNTE_R, 0, g.dauer, 1, a.schaden, i);
        return;
    }
    const V2 quer{d.z, -d.x};
    const V2 r = norm(d + quer * (.5f * std::sin(g.t * .08f + float(i))));
    g.blick = norm(g.blick + r * .2f);
    g.pos = g.pos + r * (lauftempo(g) * DT);
}
// Hüpft aufrecht heran. Im Stehen prallt alles ab, nur eine Bombe wirft ihn um
void Welt::kippstein(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 dort = sp[ziel].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = wendet(g.blick, d, .045f);
    const int t = g.t % KIPP_HOPS;
    if (t == 0 && g.t) melde(EA::KippHopst, g.pos);
    if (t == 0 && weit < a.reichweite && punkt(d, g.blick) > .9f && darfAngreifen()) {
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(48, ansagezeit(a.ansage));
        gefahr(GF::Bahn, g.pos + g.blick * .3f, g.pos + g.blick * (2.9f * g.mal), 1, .8f * g.mal, g.dauer, 1, a.schaden, i);
        return;
    }
    if (t < KIPP_LUFT && weit > 1.2f) g.pos = g.pos + g.blick * (lauftempo(g) * float(KIPP_HOPS) / float(KIPP_LUFT) * DT);
}
void Welt::kippFaellt(int i) {
    auto& g = ge[i];
    static constexpr int LIEGT[STUFEN] = {260, 210, 180, 150};
    g.z = GZ::Pause, g.t = 0, g.dauer = LIEGT[int(stufe)], g.schub = {};
    g.pos = g.pos + g.blick * (1.35f * g.mal);  // ab jetzt zählt die Mitte des liegenden Steins
    imFeld(g.pos, .5f);
    melde(EA::KippFaellt, g.pos, g.mal);
}
// Liegt er, springt man ihm auf den Rücken. Wahr: er ist zerbrochen
bool Welt::kippLiegtDa(int i) {
    auto& g = ge[i];
    if (g.t >= g.dauer) {  // steht wieder auf, dort wo sein Fuß war
        g.pos = g.pos - g.blick * (1.35f * g.mal), imFeld(g.pos, .5f);
        g.z = GZ::Laeuft, g.t = 0;
        melde(EA::KippHoch, g.pos);
        return false;
    }
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& p = sp[k];
        if (!p.aktiv || p.z != SZ::Luft || p.vy >= 0 || p.y > 1.2f || laenge(p.pos - g.pos) > 1.45f * g.mal) continue;
        p.vy = 7.f, p.luft = 1, p.schlag = false, p.schutz = std::max(p.schutz, 20);  // federt wieder hoch
        g.leben -= std::max(1, (g.maxLeben + 1) / (g.gross ? 4 : 2)), g.blitz = 12, g.t = std::min(g.t, g.dauer - 80);
        gutschrift(k, 6), melde(EA::KippTritt, g.pos, float(k));
        if (g.leben > 0) continue;
        kippBricht(i, k);
        return true;
    }
    return false;
}
void Welt::kippBricht(int i, int held) {
    auto& g = ge[i];
    geschafft(i, held);
    melde(EA::KippBricht, g.pos, g.mal), melde(EA::Staub, g.pos, 1.6f);
    if (g.gross) lege(g.pos + V2{-.6f, 0}, true), lege(g.pos + V2{.6f, 0}, false, Fund::Stern);
}
// Stampft aus der Nähe, wirft Felsen aus der Ferne. Danach steht er da und schnauft
void Welt::golem1(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 dort = sp[ziel].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = wendet(g.blick, d, .035f);
    g.frist++;
    const bool nah = weit < a.reichweite && punkt(d, g.blick) > .7f, fern = weit > 4.5f && weit < 11 && g.frist > 170;
    if ((nah || fern) && darfAngreifen()) {
        g.z = GZ::Ansage, g.t = 0, g.zahl = nah ? 0 : 1, g.frist = 0;
        g.dauer = std::max(nah ? 52 : 72, ansagezeit(nah ? a.ansage : a.ansage * 5 / 4));
        g.nach = nah ? g.pos + g.blick * 1.5f : dort;
        gefahr(GF::Kreis, g.nach, g.nach, nah ? GOLEM_STAMPF : 1.5f, 0, g.dauer, 1, a.schaden, i);
        if (!nah) melde(EA::GolemHebt, g.pos, float(g.dauer), El::Kein, g.nach);
        return;
    }
    if (g.t % 34 == 0) melde(EA::GolemTritt, g.pos);
    if (weit > 1.6f) g.pos = g.pos + g.blick * (lauftempo(g) * (.35f + 1.3f * std::fabs(std::sin(g.t * .0924f))) * DT);
}
// Während der Ansage. Wahr: erledigt
bool Welt::wildeSagtAn(int i) {
    auto& g = ge[i];
    if (g.art == Art::Kipp) {
        if (g.t >= g.dauer) kippFaellt(i);
        return true;
    }
    if (g.art != Art::Golem) return starkSagtAn(i);
    if (g.t < g.dauer) return true;
    melde(g.zahl ? EA::GolemFels : EA::GolemStampft, g.nach, g.zahl ? 1.5f : GOLEM_STAMPF);
    g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[int(g.art)].pause;
    return true;
}
}  // namespace sim
