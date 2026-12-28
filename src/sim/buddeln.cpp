// 9-1 „Buddelschacht": von der Seite gesehen. Alle graben sich nach unten. Hängen gleiche Farben zusammen, verschwinden sie auf einen Schlag, und was darüber lag,
// wackelt kurz und fällt. Wer darunter steht, ist einen Moment platt. Am Ende jedes Abschnitts liegt eine Platte: Hat das Team genug Edelsteine, bricht sie, sobald zwei zugleich darauf stampfen.
// Felder: x nach rechts, Reihen nach unten. Der Held steht mit den Füßen auf y, sein Körper ist fast eine Reihe hoch
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int REIHEN[STUFEN] = {11, 13, 15, 17}, BRAUCHT[STUFEN] = {6, 8, 10, 12}, GRAEBT = 14, WACKELT = 48, SCHRITT = 7, PLATT[STUFEN] = {50, 65, 80, 95}, STAMPFT[STUFEN] = {110, 75, 60, 45}, HOLT = 130, STEIN_HAELT = 3, EINSAM = 900, VORAB = 17;
constexpr float LAEUFT = 3.7f, FAELLT = 26, SPRUNG = 9.4f, HALB = .24f, MAX_FALL = 11, KOPF = .82f;
}  // namespace
bool Welt::buLaeuft() const { return spiel.art == SA::Buddeln && kampf >= 0 && !gewonnen; }
int Welt::buFeld(int x, int y) const {  // was dort ist. Außen ist alles fest
    const auto& s = buddel;
    if (x < 0 || x >= BU_W) return BU_WAND;
    if (y < 0) return BU_LUFT;
    if (y >= int(s.reihen.size())) return BU_WAND;
    return s.reihen[size_t(y)][size_t(x)].art;
}
bool Welt::buFest(int x, int y) const { return buFeld(x, y) != BU_LUFT; }
V2 Welt::buOrt(float x) const { return feldMitte() + V2{(x - float(BU_W) / 2) * BU_Z, 0}; }
float Welt::buHoch(float y) const { return BU_OBEN - (y - buddel.kam) * BU_Z; }
void Welt::buStarten() {
    const int fort = buddel.gesehen;
    buddel = Buddel{};
    buddel.gesehen = fort;
    hopser.fliegt.fill(0);
    spiel.runde = std::min(haltepunkt, 2) + 1;
    auto& s = buddel;
    s.reihen.resize(3);
    buAbschnitt();
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) s.wer[size_t(i)].x = float(BU_W) / 2 + (float(nr++) - float(spielerzahl() - 1) / 2) * 2, s.wer[size_t(i)].y = 1;
    s.kam = -1;
}
void Welt::buAbschnitt() {  // der nächste Abschnitt, unten mit einer Platte zu
    auto& s = buddel;
    const int st = int(stufe), r = spiel.runde, hoch = REIHEN[st] + 2 * (spielerzahl() - 1);  // zu viert ist mehr zu tun
    const size_t ab = s.reihen.size();
    for (int y = 0; y < hoch; y++) {
        BuReihe q{};
        for (int x = 0; x < BU_W; x++) {
            auto& f = q[size_t(x)];
            const int links = x ? q[size_t(x - 1)].art : 0, ueber = y ? s.reihen.back()[size_t(x)].art : 0;
            f.art = uint8_t(1 + zufall.n() % 4u);
            if (const float z = zufall.f(0, 1); z < .2f && links >= 1 && links <= 4) f.art = uint8_t(links);
            else if (z < .32f && ueber >= 1 && ueber <= 4) f.art = uint8_t(ueber);
            if (y > 1 && zufall.f(0, 1) < .02f + .012f * float(r) + .008f * float(st)) f.art = BU_STEIN;
        }
        if (y)  // in jeder Reihe steckt ein Edelstein, nie im grauen Stein
            for (int n = 0; n < 40; n++)
                if (auto& f = q[size_t(zufall.n() % BU_W)]; f.art != BU_STEIN) {
                    f.gem = true;
                    break;
                }
        s.reihen.push_back(q);
    }
    BuReihe p{};
    for (auto& f : p) f.art = BU_PLATTE;
    s.reihen.push_back(p);
    s.platte = int(s.reihen.size()) - 1;
    s.einsam = 0;
    s.hier = 0, s.brauch = std::min(hoch - 3, BRAUCHT[st] + 2 * (spielerzahl() - 1) + (r > 1));
    melde(EA::BuRunde, feldMitte(), float(r), El::Kein, {float(ab), 0});
}
// Alles, was mit diesem Feld zusammenhängt und dieselbe Farbe hat
std::vector<std::array<int, 2>> Welt::buGruppe(int x, int y) const {
    std::vector<std::array<int, 2>> g{{x, y}};
    const int a = buFeld(x, y);
    if (a < 1 || a > 4) return g;
    for (size_t n = 0; n < g.size(); n++)
        for (auto [dx, dy] : {std::array{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
            const std::array q{g[n][0] + dx, g[n][1] + dy};
            if (buFeld(q[0], q[1]) == a && std::find(g.begin(), g.end(), q) == g.end()) g.push_back(q);
        }
    return g;
}
void Welt::buWeg(int x, int y, int held) {  // dieses Feld und seine Gruppe verschwinden
    auto& s = buddel;
    const auto g = buGruppe(x, y);
    int funde = 0;
    for (auto& q : g) {
        auto& f = s.reihen[size_t(q[1])][size_t(q[0])];
        if (f.gem) funde++, melde(EA::BuFund, buOrt(float(q[0]) + .5f), float(held), El::Kein, {buHoch(float(q[1]) + .5f), 0});
        melde(EA::BuWeg, buOrt(float(q[0]) + .5f), float(f.art), El::Kein, {buHoch(float(q[1]) + .5f), float(g.size())});
        f = {};
    }
    s.funde += funde, s.hier += funde, teamPunkte += funde;
    if (held >= 0) gutschrift(held, 1 + funde * 2);
}
void Welt::buFaellt() {  // ein Schritt: Was keinen Halt hat, wackelt, dann fällt es
    auto& s = buddel;
    const int unten = int(s.reihen.size()), oben = std::max(0, s.platte > 0 ? s.platte - 32 : int(s.kam) - 6);  // auch was weit oben hängt, rutscht nach
    struct Teil {
        std::vector<std::array<int, 2>> felder;
        bool halt = false, faellt = false;
    };
    std::vector<Teil> teile;
    std::vector<int> nr(size_t(unten * BU_W), -1);
    for (int y = unten - 1; y >= oben; y--)
        for (int x = 0; x < BU_W; x++) {
            const int a = buFeld(x, y);
            if (a == BU_LUFT || a >= BU_PLATTE || nr[size_t(y * BU_W + x)] >= 0) continue;
            Teil t;
            t.felder = buGruppe(x, y);
            for (auto& q : t.felder) nr[size_t(q[1] * BU_W + q[0])] = int(teile.size()), t.faellt |= s.reihen[size_t(q[1])][size_t(q[0])].wackelt >= WACKELT;
            teile.push_back(std::move(t));
        }
    for (bool neu = true; neu;) {  // Halt gibt der Boden oder alles, was selbst Halt hat
        neu = false;
        for (size_t k = 0; k < teile.size(); k++) {
            if (teile[k].halt) continue;
            for (auto& q : teile[k].felder) {
                const int u = buFeld(q[0], q[1] + 1);
                if (u == BU_LUFT) continue;
                const int o = u >= BU_PLATTE ? -1 : nr[size_t((q[1] + 1) * BU_W + q[0])];
                if (o == int(k) || (o >= 0 && !teile[size_t(o)].halt)) continue;
                teile[k].halt = neu = true;
                break;
            }
        }
    }
    std::vector<std::array<int, 2>> gelandet;
    for (auto& t : teile) {
        if (t.halt && t.faellt) gelandet.push_back(t.felder[0]);
        for (auto& q : t.felder) {
            auto& f = s.reihen[size_t(q[1])][size_t(q[0])];
            f.faellt = false;
            if (t.halt) f.wackelt = 0;
            else f.wackelt = uint8_t(std::max<int>(t.faellt ? WACKELT : 0, std::min(WACKELT, f.wackelt + SCHRITT)));
        }
        if (!t.halt && !t.faellt && s.reihen[size_t(t.felder[0][1])][size_t(t.felder[0][0])].wackelt == SCHRITT) melde(EA::BuWackelt, buOrt(float(t.felder[0][0]) + .5f), 0, El::Kein, {buHoch(float(t.felder[0][1])), 0});
    }
    for (int y = unten - 2; y >= oben; y--)
        for (int x = 0; x < BU_W; x++) {
            auto& f = s.reihen[size_t(y)][size_t(x)];
            if (f.art == BU_LUFT || f.wackelt < WACKELT || nr[size_t(y * BU_W + x)] < 0 || !teile[size_t(nr[size_t(y * BU_W + x)])].faellt) continue;
            auto& u = s.reihen[size_t(y + 1)][size_t(x)];
            if (u.art != BU_LUFT) continue;
            u = f, u.faellt = true, f = {};
            for (int i = 0; i < MAX_SPIELER; i++) {
                auto& b = s.wer[size_t(i)];
                if (!sp[size_t(i)].aktiv || std::fabs(b.x - (float(x) + .5f)) > .5f + HALB * .6f || int(std::floor(b.y - .05f)) != y + 1) continue;
                if (!b.platt) {
                    b.platt = PLATT[int(stufe)], b.graebt = 0, b.vy = 0;
                    melde(EA::BuPlatt, buOrt(b.x), float(i), El::Kein, {buHoch(b.y), 0});
                }
                buWeg(x, y + 1, -1);  // auf seinem Kopf zerbröselt es
                break;
            }
        }
    for (auto& q : gelandet) {
        if (!buFest(q[0], q[1])) continue;
        const auto g = buGruppe(q[0], q[1]);
        melde(EA::BuRums, buOrt(float(q[0]) + .5f), float(g.size()), El::Kein, {buHoch(float(q[1]) + 1), 0});
        if (g.size() >= 4 && buFeld(q[0], q[1]) <= 4) buWeg(q[0], q[1], -1), s.kette++;  // Kettenreaktion
    }
}
bool Welt::buHeld(int i, const Eingabe& e, bool neuA, bool neuB) {
    auto& s = buddel;
    auto& b = s.wer[size_t(i)];
    auto& p = sp[size_t(i)];
    p.z = SZ::Frei, p.t = 0, p.schub = p.gleit = {}, p.vy = 0, p.laeuft = p.rennt = p.voll = p.halten = false, p.ladung = 0, p.schutz = 2, p.luft = 0;
    auto stellen = [&] {
        p.pos = buOrt(b.x), p.y = buHoch(b.y);
        return true;
    };
    b.stampft = std::max(0, b.stampft - 1), b.leer = std::max(0, b.leer - 1);
    b.hopp = neuB ? VORAB : std::max(0, b.hopp - 1), b.nochmal = neuA ? VORAB : std::max(0, b.nochmal - 1);  // kurz zu früh gedrückt gilt trotzdem
    if (b.platt) return b.platt--, stellen();
    const int reihe = int(std::floor(b.y - .05f));
    auto steht = [&](float y) { return buFest(int(std::floor(b.x - HALB)), int(std::floor(y + .02f))) || buFest(int(std::floor(b.x + HALB)), int(std::floor(y + .02f))); };
    const bool unten = b.vy >= 0 && steht(b.y) && b.y - std::floor(b.y + .02f) < .05f;
    if (std::fabs(e.weg.x) > .45f || std::fabs(e.weg.z) > .45f) b.richt = std::fabs(e.weg.x) >= std::fabs(e.weg.z) ? (e.weg.x > 0 ? 1 : 0) : e.weg.z > 0 ? 2 : 3;
    p.blick = b.richt == 0 ? norm({-1, .25f}) : b.richt == 1 ? norm({1, .25f}) : V2{0, 1};
    if (s.fertig || wellenPause > 0) return stellen();
    if (b.graebt) {
        if (--b.graebt) return stellen();
        if (const int a = buFeld(b.zx, b.zy); a == BU_PLATTE) {
            b.stampft = STAMPFT[int(stufe)];
            int zugleich = 0;
            if (s.hier < s.brauch) return melde(EA::BuStampft, p.pos, float(i), El::Kein, {p.y, 0}), stellen();  // erst die Edelsteine
            for (int k = 0; k < MAX_SPIELER; k++) zugleich += sp[size_t(k)].aktiv && s.wer[size_t(k)].stampft > 0;
            melde(EA::BuStampft, p.pos, float(i), El::Kein, {p.y, float(zugleich)});
            if (!s.einsam) s.einsam = 1;
            if (zugleich >= std::min(2, spielerzahl()) || s.einsam > EINSAM) {  // kommt lange keiner dazu, gibt sie auch so nach
                for (int x = 0; x < BU_W; x++) s.reihen[size_t(s.platte)][size_t(x)] = {};
                for (int k = 0; k < MAX_SPIELER; k++)
                    if (sp[size_t(k)].aktiv && s.wer[size_t(k)].stampft > 0) gutschrift(k, 6);
                for (auto& q : s.wer) q.stampft = 0;
                melde(EA::BuBricht, feldMitte(), float(spiel.runde), El::Kein, {buHoch(float(s.platte)), 0});
                s.offen = true;
            }
        } else if (a == BU_STEIN && ++s.reihen[size_t(b.zy)][size_t(b.zx)].kaputt < STEIN_HAELT)
            melde(EA::BuKlonk, buOrt(float(b.zx) + .5f), float(i), El::Kein, {buHoch(float(b.zy) + .5f), 0});
        else if (a >= 1 && a <= BU_STEIN)
            buWeg(b.zx, b.zy, i);
        return stellen();
    }
    if ((b.nochmal > 0 || (e.angriff && takt % 4 == 0)) && b.vy >= 0) {
        b.zx = int(std::floor(b.x)) + (b.richt == 0 ? -1 : b.richt == 1 ? 1 : 0), b.zy = reihe + (b.richt == 2 ? 1 : b.richt == 3 ? -1 : 0);
        if (b.richt == 2 && !buFest(b.zx, b.zy)) b.zx += b.x - std::floor(b.x) > .5f ? 1 : -1;  // steht auf der Kante
        const int a = buFeld(b.zx, b.zy);
        if (a != BU_LUFT && a != BU_WAND && b.zy >= 0) {
            b.graebt = GRAEBT, b.nochmal = b.leer = 0, melde(EA::BuGraebt, p.pos, float(i), El::Kein, {p.y, float(b.richt)});
            return stellen();
        }
    }
    if (neuA && !b.leer) b.leer = GRAEBT, melde(EA::BuLuft, p.pos, float(i), El::Kein, {p.y, float(b.richt)});  // da ist nichts: Er schwingt trotzdem, und trifft er gleich etwas, gräbt er
    if (b.hopp > 0 && unten) b.hopp = 0, b.vy = -SPRUNG / BU_Z, melde(EA::BuHopp, p.pos, float(i), El::Kein, {p.y, 0});
    // Seitwärts: fest ist, was auf Höhe des Körpers liegt
    if (const float vx = std::fabs(e.weg.x) > .25f ? e.weg.x * LAEUFT / BU_Z * DT : 0; vx != 0) {
        const float x = b.x + vx, rand = x + (vx > 0 ? HALB : -HALB);
        const int c = int(std::floor(rand));
        if (!buFest(c, reihe) && !buFest(c, int(std::floor(b.y - KOPF)))) b.x = x;
        else b.x = vx > 0 ? float(c) - HALB - .001f : float(c + 1) + HALB + .001f;
        p.laeuft = true;
    } else if (unten && !steht(b.y + .01f))
        b.x += (std::floor(b.x) + .5f - b.x) * .1f;
    if (unten && b.vy >= 0) {
        b.vy = 0, b.y = std::floor(b.y + .02f);
        return stellen();
    }
    b.vy = std::min(MAX_FALL / BU_Z, b.vy + FAELLT / BU_Z * DT);
    const float y = b.y + b.vy * DT;
    if (b.vy < 0) {
        const int kopf = int(std::floor(y - KOPF));
        if (buFest(int(std::floor(b.x - HALB)), kopf) || buFest(int(std::floor(b.x + HALB)), kopf)) b.vy = 0;
        else b.y = y;
    } else if (std::floor(y + .0001f) > std::floor(b.y - .0001f) && steht(std::floor(y + .0001f))) {
        b.y = std::floor(y + .0001f), b.vy = 0;
        melde(EA::BuLandet, p.pos, float(i), El::Kein, {p.y, 0});
    } else
        b.y = y;
    return stellen();
}
bool Welt::buSpiel() {
    auto& s = buddel;
    s.t++;
    if (s.fertig) return ++s.fertig < BU_FERTIG;
    if (s.einsam) s.einsam++;
    if (s.schluss) s.seit++;
    if (takt % SCHRITT == 0) buFaellt();
    float hoch = 1e9f, tief = -1e9f, summe = 0;
    int oben = -1, unten = -1, n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[size_t(i)].aktiv) continue;
        const float y = s.wer[size_t(i)].y;
        if (y < hoch) hoch = y, oben = i;
        if (y > tief) tief = y, unten = i;
        summe += y, n++;
    }
    if (!n) return true;
    const float soll = std::clamp(summe / float(n) - 3.6f, tief - 6.6f, std::max(tief - 6.6f, hoch - 1.6f));
    s.kam += (soll - s.kam) * .06f;
    // Wer oben aus dem Bild gerät, wird nachgeholt
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& b = s.wer[size_t(i)];
        b.fort = sp[size_t(i)].aktiv && i == oben && ((b.y < s.kam + .6f && tief - hoch > 5) || (s.seit > 480 && tief - hoch > .5f)) ? b.fort + 1 : 0;
        if (b.fort < HOLT) continue;
        const auto& u = s.wer[size_t(unten)];
        b = {}, b.x = u.x, b.y = u.y;
        melde(EA::BuHolt, buOrt(b.x), float(i), El::Kein, {buHoch(b.y), 0});
    }
    if (s.schluss) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv && s.wer[size_t(i)].y < float(s.reihen.size()) - 1.1f) return true;
        s.fertig = 1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) gutschrift(i, 8);
        return melde(EA::BuFertig, feldMitte(), float(s.funde)), true;
    }
    if (!s.offen) return true;
    s.offen = false;
    for (auto& p : sp)
        if (p.aktiv) p.leben = std::min(p.maxLeben, p.leben + 2);
    if (spiel.runde >= 3 && letzteRunde(3)) {  // unten ist die Schatzkammer
        s.schluss = true, s.platte = -1;
        s.reihen.resize(s.reihen.size() + 4);
        BuReihe q{};
        for (auto& f : q) f.art = BU_WAND;
        s.reihen.push_back(q);
        return true;
    }
    haltepunkt = std::min(2, spiel.runde), spiel.runde++;
    buAbschnitt();
    return true;
}
bool Welt::buComputer(int i, float k, Eingabe& e) const {
    if (!buLaeuft()) return false;
    const auto& s = buddel;
    const auto& b = s.wer[size_t(i)];
    e = Eingabe{};
    if (s.fertig || b.platt || b.graebt || wellenPause > 0) return true;
    const uint32_t h = (uint32_t(takt / 24 * 31 + i * 977) * 2654435761u) >> 16;
    if (int(h % 100) >= 35 + int(62 * k)) return true;  // schaut gerade
    const int x = int(std::floor(b.x)), y = int(std::floor(b.y - .05f));
    auto droht = [&](int q) {  // hängt darüber etwas Loses?
        for (int o = y; o >= std::max(0, y - 6); o--) {
            if (!buFest(q, o)) continue;
            return s.reihen[size_t(o)][size_t(std::clamp(q, 0, BU_W - 1))].wackelt > 0;
        }
        return false;
    };
    auto graben = [&](int wohin) { e.weg = wohin == 0 ? V2{-1, 0} : wohin == 1 ? V2{1, 0} : V2{0, 1}, e.angriff = b.richt == wohin && takt % 6 < 3; };  // erst hinschauen, dann graben
    const float mitte = float(x) + .5f;
    if (droht(x)) {  // zur Seite
        const int seite = !buFest(x + 1, y) && !droht(x + 1) ? 1 : !buFest(x - 1, y) && !droht(x - 1) ? 0 : x < BU_W / 2 ? 1 : 0;
        if (buFest(x + (seite ? 1 : -1), y)) graben(seite);
        else e.weg = {seite ? 1.f : -1.f, 0};
        return true;
    }
    auto seitwaerts = [&](int seite) {
        const int neben = x + (seite ? 1 : -1);
        if (neben < 0 || neben >= BU_W) return;
        if (buFest(neben, y)) graben(seite);
        else e.weg = {seite ? 1.f : -1.f, 0};
    };
    if ((takt / 240 + i) % 6 == 5) return seitwaerts(int(h >> 8) % 2), true;  // sieht sich einmal woanders um, so bleibt niemand stecken
    const bool mittig = std::fabs(b.x - mitte) <= .2f;
    auto senkrecht = [&](int wohin) { mittig || b.vy != 0 ? graben(wohin) : void(e.weg = {b.x < mitte ? .5f : -.5f, 0}); };
    if (!s.schluss && s.hier < s.brauch) {  // der nächste Edelstein, um den sich noch keiner kümmert
        int gx = -1, gy = 0;
        float nah = 1e9f;
        for (int q = std::max(0, y - 2); q < std::min(s.platte, y + 9); q++)  // höher kommt er im Sprung nicht
            for (int o = 0; o < BU_W; o++) {
                if (!s.reihen[size_t(q)][size_t(o)].gem) continue;
                float l = float(std::abs(o - x)) + (q >= y ? float(q - y) : 3.f * float(y - q));
                for (int m = 0; m < MAX_SPIELER; m++)
                    if (const auto& f = s.wer[size_t(m)]; m != i && sp[size_t(m)].aktiv && std::fabs(f.x - float(o)) + std::fabs(f.y - float(q)) < l) l += 5;
                if (l < nah) nah = l, gx = o, gy = q;
            }
        if (gx >= 0) {
            if (gy > y) return buFeld(x, y + 1) == BU_PLATTE ? seitwaerts(gx > x) : senkrecht(2), true;
            if (gx != x) return seitwaerts(gx > x), true;
            senkrecht(3);
            if (mittig || b.vy != 0) e.weg = {0, -1}, e.hoch = !buFest(x, y - 1) && takt % 40 < 3;
            return true;
        }
        for (int q = 1; q < BU_W; q++)  // keiner in Sicht: Dann steckt er weiter oben. Den nächsten Stapel unten anknabbern
            for (int d : {q, -q})
                if (x + d >= 0 && x + d < BU_W && buFest(x + d, y)) return seitwaerts(d > 0), true;
    }
    if (buFeld(x, y + 1) == BU_PLATTE) {  // stampfen
        e.weg = {0, 1}, e.angriff = b.stampft < 12 && takt % 6 < 3;
        return true;
    }
    if (!s.schluss || (buFest(x, y + 1) && buFeld(x, y + 1) != BU_WAND)) senkrecht(2);
    return true;
}
}  // namespace sim
