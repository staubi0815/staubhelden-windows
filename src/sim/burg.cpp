// 5-5 „Sandburg": Die Flut kommt in Wellen. Alle schaufeln Sand, bauen einen Wall aus sieben Stücken und stemmen sich im richtigen Moment
// dagegen. Vor jeder Welle ist zu sehen, wo es stark kommt. Bricht ein Stück, spült es ein Krebskind fort, das man zurückträgt. Weh tut nichts
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int FERTIG = 220, PAUSE = 100, SCHAUFELT = 9, SCHAUFELN = 3, KLOPFEN = 3;
constexpr int BAUZEIT[STUFEN] = {21 * TAKT, 17 * TAKT, 15 * TAKT, 13 * TAKT};
}  // namespace
bool Welt::wlLaeuft() const { return spiel.art == SA::Sandburg && kampf >= 0 && !gewonnen; }
V2 Welt::wlOrt(int k) const { return feldMitte() + V2{(float(k) - float(WL_ZAHL - 1) * .5f) * WL_JE, WL_Z}; }
int Welt::wlWallBei(V2 p) const {
    int b = -1;
    float nah = 1.75f;
    if (wlLaeuft())
        for (int k = 0; k < WL_ZAHL; k++)
            if (const V2 d = p - wlOrt(k); std::fabs(d.x) < nah && d.z < 2.1f) nah = std::fabs(d.x), b = k;
    return b;
}
int Welt::wlSandBei(V2 p) const {
    if (wlLaeuft())
        for (int k = 0; k < 3; k++)
            if (laenge(p - feldMitte() - WL_SAND[k]) < 1.9f) return k;
    return -1;
}
int Welt::wlHalt(int k) const {  // so viel hält dieses Stück gerade aus
    const auto& q = burg.wall[size_t(k)];
    return q.h + q.fest + std::min(2, q.stemmt);
}
void Welt::wlRand(V2& p, float r) const {  // vor dem Wall ist nur noch Meer
    for (auto& k : plan.kampf)
        if (k.spiel == SA::Sandburg && k.f.drin(p, -1)) p.z = std::max(p.z, k.f.mitte().z + WL_Z + .55f + r);
}
void Welt::wlStarten() {
    burg = Sandburg{};
    auto& s = burg;
    for (size_t k = 0; k < s.kind.size(); k++) {
        const float w = float(k) * 6.283f / float(s.kind.size());
        s.kind[k].heim = s.kind[k].o = WL_NEST + V2{sinus(w) * 1.05f, kosinus(w) * .8f};
    }
    spiel.runde = std::min(haltepunkt, WL_RUNDEN - 1) + 1;
    for (auto& q : s.wall) q.h = spiel.runde > 1 ? 1 : 0;
    wlWelle();
}
// Wo und wie stark die nächste Welle kommt
void Welt::wlWelle() {
    auto& s = burg;
    const int n = spielerzahl(), st = int(stufe), r = spiel.runde;
    const float mal = (1 + .28f * float(r - 1) + .12f * float(s.welle)) * (.8f + .13f * float(st)) * (1 - .18f * float(std::min(s.versuch, 3)));
    int soll = std::max(2, int(std::lround((.6f + 3.6f * float(n) - .15f * float(n * n)) * mal)));
    const int hoch = std::min(r + 1 + (n > 1) + (st > 1), 5);
    soll = std::min(soll, WL_ZAHL * hoch);
    for (auto& q : s.wall) q.kraft = 0, q.bricht = 0, q.klopft = 0, q.stemmt = 0;
    for (int v = 0; v < 400 && soll > 0; v++) {
        auto& q = s.wall[size_t(zufall.n() % WL_ZAHL)];
        if (q.kraft >= hoch || (q.kraft == 0 && zufall.n() % 3 && v < 60)) continue;  // lieber wenige starke als überall ein bisschen
        q.kraft++, soll--;
    }
    if (std::all_of(s.wall.begin(), s.wall.end(), [](auto& q) { return !q.kraft; })) s.wall[3].kraft = 1;
    s.frist = int(float(BAUZEIT[st]) * (r == 1 && s.welle == 0 ? 1.25f : 1.f) * (helfer ? 1.3f : 1.f) * (1 + .15f * float(std::min(s.versuch, 3))));
    s.zeit = s.frist, s.flut = 0;
    melde(EA::WlKommt, feldMitte(), float(s.welle), El::Kein, {float(r), 0});
}
bool Welt::wlHeld(int i, Eingabe& e, bool neuA) {
    auto& s = burg;
    auto& p = sp[i];
    const size_t n = size_t(i);
    s.ruht[n] = std::max(0, s.ruht[n] - 1);
    s.haelt[n] = false;
    if (s.fertig || wellenPause > 0 || p.z == SZ::Blase) return true;
    if (!s.frist && s.flut && s.flut <= WL_DA && s.kindVon(i) < 0 && wlWallBei(p.pos) >= 0) {  // die Welle kommt: A halten heißt gegenstemmen
        s.haelt[n] = e.angriff;
        if (s.haelt[n]) p.blick = {0, -1};
        if (!s.eimer[n]) return true;  // mit vollem Eimer kann man dabei noch bauen
    }
    if (s.kindVon(i) < 0 && !s.eimer[n])
        for (auto& q : s.kind)
            if (q.z == 1 && q.t > 20 && laenge(p.pos - feldMitte() - q.o) < 1.2f) {
                q.z = 2, q.wer = i, q.t = 0;
                melde(EA::WlNimmt, p.pos, float(i));
                break;
            }
    if (neuA && s.eimer[n] && !s.ruht[n] && wlWallBei(p.pos) < 0)
        for (auto& q : s.kind)
            if (q.z == 1 && laenge(p.pos - feldMitte() - q.o) < 1.6f) return melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_ERSTLEEREN), 0}), true;
    if (!neuA || s.ruht[n]) return true;
    if (s.kindVon(i) >= 0) return melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_NEST), 0}), true;  // beide Hände voll
    if (const int k = wlSandBei(p.pos); k >= 0 && !s.eimer[n]) {
        s.ruht[n] = SCHAUFELT;
        if (const V2 d = feldMitte() + WL_SAND[k] - p.pos; laenge(d) > .1f) p.blick = norm(d);
        melde(EA::WlSchaufelt, feldMitte() + WL_SAND[k], float(i), El::Kein, {float(s.schaufel[n] + 1), 0});
        if (++s.schaufel[n] >= SCHAUFELN) s.schaufel[n] = 0, s.eimer[n] = 1, melde(EA::WlVoll, p.pos, float(i));
        return true;
    }
    const int k = wlWallBei(p.pos);
    if (k < 0) {
        const bool kind = !s.eimer[n] && std::any_of(s.kind.begin(), s.kind.end(), [&](auto& q) { return q.z == 1 && laenge(p.pos - feldMitte() - q.o) < 3.5f; });
        return melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(s.eimer[n] ? WK_WALL : kind ? WK_KIND : WK_SAND), 0}), true;
    }
    auto& q = s.wall[size_t(k)];
    p.blick = {0, -1}, s.ruht[n] = 8;
    if (s.eimer[n]) {
        if (q.h >= WL_HOCH) return melde(EA::WlReicht, wlOrt(k), float(i)), true;
        q.h++, s.eimer[n] = 0, q.neu = takt;
        gutschrift(i, 2);
        melde(EA::WlBaut, wlOrt(k), float(i), El::Kein, {float(q.h), float(k)});
        return true;
    }
    if (!q.h || q.fest) return melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(q.fest ? WK_FEST : WK_SAND), 0}), true;
    melde(EA::WlKlopft, wlOrt(k), float(i), El::Kein, {float(++q.klopft), float(k)});
    if (q.klopft >= KLOPFEN) q.klopft = 0, q.fest = 1, gutschrift(i, 1), melde(EA::WlFest, wlOrt(k), float(i));
    return true;
}
bool Welt::wlSpiel() {
    auto& s = burg;
    const V2 m = feldMitte();
    if (s.fertig) return ++s.fertig < FERTIG;
    // Krebskinder
    for (auto& q : s.kind) {
        q.t++;
        if (q.z == 2) {
            const auto& p = sp[size_t(q.wer)];
            q.o = p.pos - m;
            if (!p.aktiv || p.z == SZ::Blase) {
                q.z = 1, q.t = 0, q.v = {};
                continue;
            }
            if (laenge(q.o - WL_NEST) < 2.1f) {
                q.z = 0, q.t = 0, q.o = q.heim, gutschrift(q.wer, 4), teamPunkte += 1;
                melde(EA::WlDaheim, m + q.heim, float(q.wer)), q.wer = -1;
            }
        } else if (q.z == 1) {
            q.o = q.o + q.v * DT, q.v = q.v * .955f;
            const V2 h = feldHalb();
            q.o.x = std::clamp(q.o.x, 1.2f - h.x, h.x - 1.2f), q.o.z = std::clamp(q.o.z, WL_Z + 1.6f, h.z - 1.2f);
        }
    }
    if (s.pause > 0) {
        if (--s.pause == 0) wlWelle();
        return true;
    }
    s.uhr++;
    if (s.frist > 0) {
        if (--s.frist == 5 * TAKT) melde(EA::WlGleich, m);
        for (auto& q : s.wall) q.stemmt = 0;
        if (s.frist) return true;
        melde(EA::WlRollt, m);
    }
    s.flut++;
    if (s.flut <= WL_DA) {
        for (auto& q : s.wall) q.stemmt = 0;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].z != SZ::Blase)
                if (const int k = wlWallBei(sp[i].pos); k >= 0 && s.haelt[size_t(i)]) s.wall[size_t(k)].stemmt++;
    }
    if (s.flut == WL_DA) {  // jetzt zählt es
        int bruch = 0;
        for (int k = 0; k < WL_ZAHL; k++) {
            auto& q = s.wall[size_t(k)];
            if (!q.kraft) continue;
            if (q.kraft <= wlHalt(k)) {
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (sp[i].aktiv && q.kraft > q.h + q.fest && s.haelt[size_t(i)] && wlWallBei(sp[i].pos) == k) gutschrift(i, 4);
                melde(EA::WlHaelt, wlOrt(k), float(q.kraft), El::Kein, {q.kraft > q.h + q.fest ? 1.f : 0.f, float(k)});
                q.h = std::max(0, q.h - (q.kraft + 1) / 2);  // je stärker, desto mehr Sand ist weg
                continue;
            }
            bruch++, q.bricht = 1, q.h = 0;
            melde(EA::WlBricht, wlOrt(k), float(k));
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && wlWallBei(sp[i].pos) == k) sp[i].schub = {zufall.f(-1, 1), 8}, sp[i].rennt = false, melde(EA::WlPurzelt, sp[i].pos, float(i));
            for (auto& c : s.kind)
                if (c.z == 0) {
                    c.z = 1, c.t = 0;
                    float w = zufall.f(-.6f, .6f);
                    w += zufall.n() % 2 ? 1.57f : -1.57f;
                    c.v = V2{sinus(w) * 9, .8f + 3 * zufall.f(-1, 1)};
                    melde(EA::WlSpuelt, m + c.o, float(k));
                    break;
                }
        }
        s.gebrochen += bruch, s.jetzt = bruch;
        melde(EA::WlDa, m, float(bruch));
    }
    if (s.flut < WL_DA + 70) return true;
    for (auto& q : s.wall) q.fest = 0;
    const int fort = int(std::count_if(s.kind.begin(), s.kind.end(), [](auto& q) { return q.z != 0; }));
    if (fort >= WL_FORT || keinerDa()) {  // zu viele fort: alle krabbeln heim, dieselbe Flut noch einmal
        for (auto& q : s.kind) q.z = 0, q.wer = -1, q.o = q.heim, q.t = 0;
        s.versuch += mitgemacht(), s.flut = 0, s.pause = PAUSE;
        melde(EA::WlNochmal, m, float(s.versuch));
        return true;
    }
    if (s.welle == 0) {
        s.welle = 1;
        wlWelle();
        return true;
    }
    s.welle = 0, s.versuch = 0, s.flut = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) gutschrift(i, 6);
    if (letzteRunde(WL_RUNDEN)) {
        s.fertig = 1, s.eimer.fill(0);
        for (auto& q : s.kind) q.z = 0, q.wer = -1, q.o = q.heim;
        for (auto& q : s.wall) q.h = WL_HOCH, q.kraft = 0;
        melde(EA::WlFertig, m, float(s.gebrochen));
        return true;
    }
    haltepunkt = spiel.runde++, s.pause = PAUSE;
    melde(EA::WlGeschafft, m, float(spiel.runde - 1));
    return true;
}
// Computer: Kind heimtragen, bei der Welle stemmen, sonst dorthin bauen, wo am meisten fehlt. Zwei nehmen nicht dieselbe Stelle
bool Welt::wlComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = burg;
    const auto& p = sp[i];
    if (!wlLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig) return true;
    const V2 m = feldMitte(), ich = p.pos - m;
    const uint32_t h = (uint32_t(s.uhr / 45) * 2654435761u + uint32_t(i + 5) * 40503u) >> 16;
    const bool wach = float(h % 100) < 50 + 55 * koennen;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - ich;
        if (laenge(d) <= reicht) return true;
        e.weg = norm(d) * (wach ? 1.f : .45f);
        return false;
    };
    const bool drueck = wach && (takt + i * 3) % 12 < 3;
    if (s.kindVon(i) >= 0) return lauf(WL_NEST, .6f), true;
    auto fehlt = [&](int k) {
        const auto& q = s.wall[size_t(k)];
        int f = q.kraft - q.h - q.fest;
        for (int o = 0; o < MAX_SPIELER; o++)  // was ein anderer gerade bringt
            if (o != i && sp[o].aktiv && s.eimer[size_t(o)] && wlWallBei(sp[o].pos) == k) f--;
        return f;
    };
    auto stelle = [&](bool stemmen) {
        int gut = -1;
        float note = -1e9f;
        for (int k = 0; k < WL_ZAHL; k++) {
            int f = fehlt(k);
            if (stemmen) {
                for (int o = 0; o < MAX_SPIELER; o++)
                    if (o != i && sp[o].aktiv && sp[o].z != SZ::Blase && wlWallBei(sp[o].pos) == k) f--;
                if (f > 2) f = 0;  // das hält nicht mehr
            } else if (s.wall[size_t(k)].h >= WL_HOCH)
                f = 0;
            if (f <= 0) continue;
            const float n = 5.f - .35f * laenge(wlOrt(k) - p.pos) + (stemmen ? -float(f) : float(f)) + float((h + uint32_t(k) * 7 + uint32_t(i) * 3) % 5) * .5f * (1 - koennen);
            if (n > note) note = n, gut = k;
        }
        return gut;
    };
    if (s.flut || s.frist < 80) {
        if (s.flut > WL_DA) return true;
        if (const int k = stelle(true); k >= 0) lauf(wlOrt(k) - m + V2{0, 1.1f}, .5f);
        e.angriff = s.flut > 0 && wlWallBei(p.pos) >= 0;  // gedrückt halten: gegenstemmen
        return true;
    }
    for (auto& q : s.kind)
        if (q.z == 1 && !s.eimer[size_t(i)]) {
            bool naeher = false;
            for (int o = 0; o < MAX_SPIELER; o++) naeher |= o != i && sp[o].aktiv && sp[o].z != SZ::Blase && s.kindVon(o) < 0 && !s.eimer[size_t(o)] && laenge(sp[o].pos - m - q.o) < laenge(ich - q.o);
            if (!naeher) return lauf(q.o, .3f), true;
        }
    if (s.eimer[size_t(i)]) {
        int k = stelle(false);
        for (int v = 0; k < 0 && v < WL_ZAHL; v++)
            if (const int o = (v + i * 2) % WL_ZAHL; s.wall[size_t(o)].h < WL_HOCH) k = o;
        if (k < 0) return true;
        if (lauf(wlOrt(k) - m + V2{0, 1.2f}, .6f)) e.angriff = drueck;
        return true;
    }
    if (s.frist < 3 * TAKT)  // für einen Eimer reicht es nicht mehr: festklopfen
        for (int k = 0; k < WL_ZAHL; k++)
            if (const auto& q = s.wall[size_t(k)]; q.h && !q.fest && q.kraft == q.h + 1 && k % std::max(1, spielerzahl()) == i % std::max(1, spielerzahl())) {
                if (lauf(wlOrt(k) - m + V2{0, 1.2f}, .6f)) e.angriff = drueck;
                return true;
            }
    int sand = 0;
    for (int k = 1; k < 3; k++)
        if (laenge(WL_SAND[k] - ich) < laenge(WL_SAND[sand] - ich)) sand = k;
    if (lauf(WL_SAND[sand], 1.6f)) e.angriff = drueck;
    return true;
}
}  // namespace sim
