// Ab Level 31 geht es nur zu zweit. Hier steht, was dazu gehört:
// Zweier: zwei Griffe, zwei Helden. Ein schweres Tor, das beide mit Y heben, oder zwei Sonnenplatten, auf denen beide stehen.
// Schnarchwind (7-3): Rüdiger schläft unter der Wüste. Erst zieht es („Chrrr"), dann bläst es („Püüüh"). Am Seil hält einer sich am Pfosten fest,
// dann hängen alle sicher. Hält keiner, bläst es alle bis zum letzten Pfosten zurück. Dazu Steppenläufer, die mit dem Wind rollen
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
namespace {
constexpr float GRIFF_R[6] = {1.5f, 1.25f, 1.6f, 1.5f, 1.6f, ECHO_R}, ZWEI_WEIT = 13, HAELT_R = 1.6f, LAEUFER = 8.5f, LAEUFER_R = .85f;
constexpr int GEDULD = 60 * TAKT, RUHE[STUFEN] = {118, 95, 84, 74}, ZIEHT = 55, PUSTET[STUFEN] = {90, 98, 108, 118};
float griffR(int art) { return art < int(std::size(GRIFF_R)) ? GRIFF_R[art] : 0; }  // spätere Arten haben ihre eigenen Griffe
bool oben(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
}  // namespace
// ---------- Zweier ----------
bool Welt::flaecheOffen(const Flaeche& f) const {
    return kampfZahl >= f.nachKampf && (torOffen || !f.nachPlatten) && (f.nachZwei < 0 || f.nachZwei >= int(zwei.size()) || zwei[size_t(f.nachZwei)].offen);
}
int Welt::zweiBei(V2 p, int& griff) const {  // an welchem Zweier und an welchem Griff steht jemand hier
    for (size_t k = 0; k < plan.zwei.size() && k < zwei.size(); k++)
        for (int g = 0; g < 2 && !zwei[k].offen; g++)
            if (laenge(plan.zwei[k].griff[g] - p) < griffR(plan.zwei[k].art)) return griff = g, int(k);
    return -1;
}
bool Welt::zweiHeld(int i, const Eingabe& e) {  // Y halten: Er stemmt und steht fest
    auto& p = sp[size_t(i)];
    int g = 0;
    if (zwei.empty() || kampf >= 0 || p.z != SZ::Frei || !(e.sprung || e.hilf) || p.last >= 0) return false;
    const int k = zweiBei(p.pos, g);
    if (k < 0 || plan.zwei[size_t(k)].art == 1 || plan.zwei[size_t(k)].art == 5 || ((plan.zwei[size_t(k)].art == 2 || plan.zwei[size_t(k)].art == 4) && !g) || blaseBei(i) >= 0) return false;
    p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1;
    const auto& q = plan.zwei[size_t(k)];
    p.blick = q.art == 3 ? norm(q.ort - p.pos) : V2{1, 0}, p.stemmt = 2;
    return true;
}
void Welt::zweiTakt() {
    for (auto& p : sp) p.stemmt = std::max(0, p.stemmt - 1);
    if (kampf >= 0 || gewonnen || wahlZeit) return;
    for (size_t k = 0; k < zwei.size(); k++) {
        auto& z = zwei[k];
        const auto& q = plan.zwei[k];
        z.t++;
        if (z.offen) continue;
        if (q.art == 2) {
            wurfTakt(int(k));
            continue;
        }
        if (q.art == 4) {
            wippeTakt(int(k));
            continue;
        }
        if (q.art == 3) {
            korbTakt(int(k));
            continue;
        }
        if (q.art == 6) {
            riesenTakt(int(k));
            continue;
        }
        if (q.art == 8) {
            deckeTakt(int(k));
            continue;
        }
        if (q.art == 9) {
            waageTakt(int(k));
            continue;
        }
        if (q.art == 10) {
            ketteTakt(int(k));
            continue;
        }
        if (q.art == 11) {
            kanoneTakt(int(k));
            continue;
        }
        if (q.art == 13) {
            vzTakt(int(k));
            continue;
        }
        if (q.art == 12) {
            zugbrueckeTakt(int(k));
            continue;
        }
        if (q.art == 7) {
            frachtTakt(int(k));
            continue;
        }
        if (q.art == 5) {
            echoTakt(int(k));
            continue;
        }
        const int vorher = (z.wer[0] >= 0) + (z.wer[1] >= 0);
        for (int g = 0; g < 2; g++) {
            z.wer[size_t(g)] = -1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (const auto& p = sp[size_t(i)]; oben(p) && p.y < .3f && laenge(p.pos - q.griff[g]) < griffR(q.art) && (q.art || p.stemmt > 0) && i != z.wer[0]) {
                    z.wer[size_t(g)] = i;
                    break;
                }
        }
        const int da = (z.wer[0] >= 0) + (z.wer[1] >= 0);
        if (da == 1) z.geduld++;
        const bool hilft = da == 1 && z.geduld > GEDULD;  // ein Glühwürmchen fasst mit an
        if (hilft && !z.wurm) z.wurm = true, melde(EA::ZweiWurm, q.griff[z.wer[0] >= 0 ? 1 : 0]);
        if (da > vorher) melde(EA::ZweiFasst, q.griff[z.wer[1] >= 0 ? 1 : 0], float(k), El::Kein, {float(da), float(q.art)});
        if (da == 2 || hilft)
            z.auf += 1.f / 80;
        else  // allein hebt es sich nur ein Stück
            z.auf += std::clamp((da ? .22f : 0.f) - z.auf, -.02f, .012f);
        if (z.auf < 1) continue;
        z.auf = 1, z.offen = true, z.t = 0;
        teamPunkte += 2;
        for (int g : z.wer)
            if (g >= 0) gutschrift(g, 8);
        melde(EA::ZweiOffen, q.ort, float(k), El::Kein, {float(q.art), 0});
    }
}
// Der Mensch bestimmt: Wo er steht, geht der Computerfreund zum anderen Griff
bool Welt::einerInBlase() const {
    return std::any_of(sp.begin(), sp.end(), [](auto& q) { return q.aktiv && q.z == SZ::Blase; });
}
bool Welt::zweiComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (kampf >= 0 || p.z == SZ::Blase || einerInBlase()) return false;  // erst befreien
    if (vzComputer(i, koennen, e)) return true;
    for (size_t k = 0; k < zwei.size(); k++) {
        const auto& q = plan.zwei[k];
        if (!zwei[k].offen && q.art == 7 && p.pos.x > q.griff[0].x - 8 && p.pos.x < q.ort.x) return frachtComputer(i, int(k), e);
        if (!zwei[k].offen && q.art == 8 && p.pos.x > q.griff[0].x - 9 && p.pos.x < q.ort.x) return deckeComputer(i, int(k), e);
        if (!zwei[k].offen && q.art == 9 && p.pos.x > q.griff[0].x - 7 && p.pos.x < q.ort.x) return waageComputer(i, int(k), koennen, e);
        if (q.art == 10 && keDran() == int(k)) return ketteComputer(i, int(k), koennen, e);
        if (q.art == 11 && hkDran() == int(k)) return kanoneComputer(i, int(k), koennen, e);
        if (q.art == 12 && !zwei[k].offen && p.pos.x > q.griff[0].x - 13 && p.pos.x < q.ort.x) return zugbrueckeComputer(i, int(k), e);
        if (q.art >= 7) continue;
        if (zwei[k].offen || std::fabs(q.ort.x - p.pos.x) > ZWEI_WEIT || (!gerade(p.pos, q.griff[0]) && !(q.art >= 2 && gerade(p.pos, q.griff[1])))) continue;
        if (q.art == 6 && p.pos.x > q.ort.x) continue;  // schon drüben
        if (q.art == 2) return wurfComputer(i, int(k), e);
        if (q.art == 3) return korbComputer(i, int(k), e);
        if (q.art == 4) return wippeComputer(i, int(k), e);
        if (q.art == 6) return riesenComputer(i, int(k), koennen, e);
        std::array<int, 2> wem{-1, -1};
        for (int runde = 0; runde < 2; runde++)  // erst die Menschen, dann die Computer der Reihe nach
            for (int s = 0; s < MAX_SPIELER; s++) {
                const auto& o = sp[size_t(s)];
                if (!oben(o) || o.computer != (runde == 1) || wem[0] == s || wem[1] == s) continue;
                const float a = laenge(o.pos - q.griff[0]), b = laenge(o.pos - q.griff[1]);
                if (!runde && std::min(a, b) > 3.2f) continue;
                int g = a <= b ? 0 : 1;
                if (wem[size_t(g)] >= 0) g = 1 - g;
                if (wem[size_t(g)] < 0) wem[size_t(g)] = s;
            }
        for (int g = 0; g < 2; g++)
            if (wem[size_t(g)] == i) {
                const V2 d = q.griff[g] - p.pos;
                e = Eingabe{};
                if (laenge(d) > .5f) e.weg = norm(d) * std::min(1.f, laenge(d));
                if (laenge(d) < .9f && !q.art) e.weg = {}, e.hilf = true;
                if (laenge(d) < ECHO_R && q.art == 5) e.sprung = echoTon(i, int(k), g);
                return true;
            }
        e = Eingabe{};  // die anderen warten daneben
        const V2 d = q.ort + V2{-5, float(i) - 1.5f} - p.pos;
        if (laenge(d) > 1.2f) e.weg = norm(d);
        return true;
    }
    return false;
}
// ---------- Schnarchwind ----------
int Welt::seilBei(V2 p) const {
    for (size_t k = 0; k < plan.seil.size(); k++)
        if (plan.seil[k].f.drin(p)) return int(k);
    return -1;
}
int Welt::pfostenBei(int k, V2 p, float r) const {
    const auto& s = plan.seil[size_t(k)];
    int b = -1;
    for (size_t n = 0; n < s.pfosten.size(); n++)
        if (const float l = laenge(s.pfosten[n] - p); l < r) r = l, b = int(n);
    return b;
}
// Wo jemand festen Stand hat: -1 am windstillen Anfang, 0 und mehr am Pfosten, Zahl der Pfosten am Ende. -9: nirgends
int Welt::seilStand(int k, int i) const {
    const auto& p = sp[size_t(i)];
    const auto& s = plan.seil[size_t(k)];
    if (!oben(p)) return -9;
    if (p.pos.x <= s.f.a.x && p.pos.x > s.f.a.x - 9) return -1;
    if (p.pos.x >= s.f.b.x) return int(s.pfosten.size());
    return sturm.haelt[size_t(i)] >= 0 && s.f.drin(p.pos) ? sturm.haelt[size_t(i)] : -9;
}
int Welt::seilAnker(int i) const {  // wer hält diesen Helden gerade am Seil
    const int k = seilBei(sp[size_t(i)].pos);
    if (k >= 0 && sturm.wurm) return i;  // das Glühwürmchen hält
    int wer = -1;
    float nah = SEIL_LANG;
    for (int s = 0; k >= 0 && s < MAX_SPIELER; s++)
        if (s != i && seilStand(k, s) > -9)
            if (const float l = std::fabs(std::min(sp[size_t(s)].pos.x, plan.seil[size_t(k)].f.b.x) - sp[size_t(i)].pos.x); l < nah) nah = l, wer = s;  // wer drüben ist, zieht vom Ende aus
    return wer;
}
float Welt::sturmTempo(int i) const { return plan.sturm && seilBei(sp[size_t(i)].pos) >= 0 ? .75f : 1.f; }
bool Welt::sturmHeld(int i, const Eingabe& e) {  // am Pfosten Y halten
    auto& p = sp[size_t(i)];
    auto& h = sturm.haelt[size_t(i)];
    const int alt = std::exchange(h, -1), k = plan.sturm && kampf < 0 ? seilBei(p.pos) : -1;
    if (k < 0 || p.z != SZ::Frei || p.last >= 0 || !(e.sprung || e.hilf) || blaseBei(i) >= 0) return false;
    const int n = pfostenBei(k, p.pos, HAELT_R);
    if (n < 0) return false;
    h = n;
    if (alt < 0) melde(EA::SturmHaelt, plan.seil[size_t(k)].pfosten[size_t(n)], float(i));
    const V2 d = plan.seil[size_t(k)].pfosten[size_t(n)] + V2{-.62f, .12f + .3f * float(i % 2)} - p.pos;
    p.pos = p.pos + d * .25f;
    p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1, p.blick = {1, 0};
    return true;
}
bool Welt::sturmDa() const {  // Beim Wurm schläft er nicht mehr, und wo gespielt wird, ist Windpause
    return plan.sturm && !gewonnen && !wahlZeit && spiel.art == SA::Keins && boss.art == BA::Keiner && !sturm.vorbei && (kampf < 0 || wellenPause <= 0);
}
void Welt::sturmTakt() {
    auto& s = sturm;
    for (auto& f : s.flattert) f = std::max(0, f - 1);
    if (!plan.sturm) return;
    if (boss.art == BA::Ruediger) s.vorbei = true;
    if (!sturmDa()) {
        s.z = SW::Ruhe, s.t = 0, s.kraft = 0;
        for (auto& l : s.lauf) l.lebt = false;
        return;
    }
    float vorn = -1e9f;
    for (int i = 0; i < MAX_SPIELER && kampf < 0; i++)
        if (oben(sp[size_t(i)]) && seilBei(sp[size_t(i)].pos) >= 0) vorn = std::max(vorn, sp[size_t(i)].pos.x);
    if (vorn < 0)
        s.geduld = 0, s.wurm = false, s.weit = -1e9f;
    else if (vorn > s.weit + 2)
        s.weit = vorn, s.geduld = 0;
    else if (++s.geduld > GEDULD && !s.wurm)
        s.wurm = true, melde(EA::ZweiWurm, {vorn, feldMitte().z});
    const int st = int(stufe);
    s.t++;
    if (s.z == SW::Ruhe && s.t >= RUHE[st]) {
        s.z = SW::Zieht, s.t = 0, melde(EA::SturmZieht, feldMitte());
        for (int i = 0; i < MAX_SPIELER; i++) s.bis[size_t(i)] = 1e9f;
    } else if (s.z == SW::Zieht && s.t >= ZIEHT) {
        s.z = SW::Pustet, s.t = 0, melde(EA::SturmPustet, feldMitte(), float(PUSTET[st]));
        for (int i = 0; i < MAX_SPIELER; i++)  // weiter zurück als bis zum letzten Pfosten geht es nie
            if (const int k = seilBei(sp[size_t(i)].pos); k >= 0) {
                float x = plan.seil[size_t(k)].f.a.x - .6f;
                for (V2 q : plan.seil[size_t(k)].pfosten)
                    if (q.x - .4f < sp[size_t(i)].pos.x) x = std::max(x, q.x - .6f);
                s.bis[size_t(i)] = x;
            }
    } else if (s.z == SW::Pustet && s.t >= PUSTET[st])
        s.z = SW::Ruhe, s.t = 0, melde(EA::SturmAus, feldMitte());
    const float lang = s.z == SW::Zieht ? float(ZIEHT) : float(PUSTET[st]);
    s.kraft = s.z == SW::Ruhe ? 0.f : std::min({1.f, float(s.t) / 14, (lang - float(s.t)) / 14});
    const float vor = s.z == SW::Zieht ? s.kraft : -s.kraft;
    if (s.kraft > 0)
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!oben(p) || p.sinkt || s.haelt[size_t(i)] >= 0 || p.rettet >= 0 || p.stemmt) continue;
            const int k = kampf < 0 ? seilBei(p.pos) : -1;
            float v = 0;
            if (k < 0) {
                if (p.z == SZ::Schild || p.z == SZ::Haufen || p.graebt || seilNah(p.pos)) continue;
                v = vor > 0 ? 1.1f : 3.1f;
            } else if (vor > 0)
                v = 1.6f;
            else if (seilAnker(i) >= 0)
                v = 1.1f, s.flattert[size_t(i)] = 12;
            else {
                v = 11, s.flattert[size_t(i)] = 12;
                if (s.t == 6) melde(EA::SturmWeg, p.pos, float(i));
            }
            V2 o = p.pos + V2{vor * v * DT, 0};
            if (k >= 0 && vor < 0) o.x = std::max(o.x, std::min(s.bis[size_t(i)], p.pos.x));
            if (begehbar(o, .45f)) p.pos = o;
        }
    if (kampf >= 0 && s.z == SW::Pustet)  // kleine Gegner purzeln. Am Rand wird ihnen schwindlig
        for (int k = 0; k < MAX_GEGNER; k++) {
            auto& g = ge[size_t(k)];
            if (!g.lebt || steht(g.art) || schwer(g.art) || int(g.art) >= ARTEN || g.z == GZ::Entsteht || g.z == GZ::Schlaeft || g.sand > 0 || g.riese || g.rutscht || g.art == Art::Loewe || dahin(g) || g.flach) continue;
            const float rand = plan.kampf[size_t(kampf)].f.a.x + .8f;
            if (g.pos.x > rand)
                g.pos.x = std::max(rand, g.pos.x - 5.2f * s.kraft * DT);
            else if (g.z != GZ::Betaeubt)
                betaeube(k, 80), melde(EA::SturmBumm, g.pos, float(k));
        }
    laeuferTakt();
}
bool Welt::seilNah(V2 p) const {  // gleich vor und hinter dem Seil ist es windstill
    for (auto& q : plan.seil)
        if (p.x > q.f.a.x - 9 && p.x < q.f.b.x + 9 && !q.f.drin(p)) return true;
    return false;
}
// Steppenläufer: struppige Kugeln, die der Wind vor sich her rollt
void Welt::laeuferTakt() {
    auto& s = sturm;
    float vorn = -1e9f, hinten = 1e9f;
    int einer = -1;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (oben(sp[size_t(i)])) {
            vorn = std::max(vorn, sp[size_t(i)].pos.x), hinten = std::min(hinten, sp[size_t(i)].pos.x);
            if (einer < 0 || int(zufall.n() % 3) == 0) einer = i;
        }
    if (einer < 0) return;
    const V2 o = sp[size_t(einer)].pos;
    const int k = kampf < 0 ? seilBei(o) : -1;
    const bool darf = k < 0 ? !seilNah(o) && (kampf >= 0 || !gegnerBei(o, 8, false)) : plan.seil[size_t(k)].laeufer;
    if (s.z == SW::Pustet && darf && s.t % (kampf >= 0 ? 46 : 38) == 12)
        for (auto& l : s.lauf)
            if (!l.lebt) {
                l = Laeufer{};
                l.pos = {vorn + 17, o.z + zufall.f(-2.2f, 2.2f)};
                if (kampf >= 0) l.pos.x = plan.kampf[size_t(kampf)].f.b.x - .5f;
                while (l.pos.x > vorn + 4 && !begehbar(l.pos, .3f)) l.pos.x -= 1;
                l.lebt = begehbar(l.pos, .3f) && l.pos.x > vorn + 5;
                if (l.lebt) melde(EA::LaeuferLos, l.pos);
                break;
            }
    for (auto& l : s.lauf) {
        if (!l.lebt) continue;
        l.t++;
        l.pos.x -= LAEUFER * (.75f + .25f * w.stufe[int(stufe)].tempo) * DT;
        l.y = std::fabs(sinus(float(l.t) * .11f)) * .35f;
        auto weg = [&](int wer) { l.lebt = false, melde(EA::LaeuferWeg, l.pos, float(wer)); };
        if (l.pos.x < hinten - 16 || !begehbar(l.pos, .1f)) {
            weg(-1);
            continue;
        }
        for (int i = 0; i < MAX_SPIELER && l.lebt; i++) {
            auto& p = sp[size_t(i)];
            if (!oben(p) || (l.traf >> i & 1) || laenge(p.pos - l.pos) > LAEUFER_R + (p.z == SZ::Angriff ? .75f : 0.f)) continue;
            if (p.z == SZ::Angriff && punkt(p.blick, l.pos - p.pos) > 0) {
                weg(i), gutschrift(i, 1);
                break;
            }
            if (laenge(p.pos - l.pos) > LAEUFER_R || p.y > .75f || s.haelt[size_t(i)] >= 0) continue;
            l.traf |= 1 << i;
            schadeSpieler(i, 1, l.pos, -1);
        }
        for (int g = 0; g < MAX_GEGNER && l.lebt; g++) {
            auto& q = ge[size_t(g)];
            if (!q.lebt || steht(q.art) || schwer(q.art) || int(q.art) >= ARTEN || q.z == GZ::Entsteht || q.z == GZ::Betaeubt || dahin(q) || abstand(q, l.pos) > .8f) continue;
            betaeube(g, 70), schadeGegner(g, 2, {-1, 0}, 6, -1, Ha::Knall);
        }
    }
}
// Raupe: Einer hält, die anderen laufen zum nächsten Pfosten. Ist jemand weiter vorn fest, lässt der Letzte los und überholt
bool Welt::sturmComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (!plan.sturm || sturm.vorbei || p.z == SZ::Blase) return false;  // Rüdiger ist wach: Es weht nichts mehr
    if (p.z == SZ::Frei)
        for (auto& l : sturm.lauf)
            if (l.lebt && !(l.traf >> i & 1) && std::fabs(l.pos.z - p.pos.z) < 1.1f && l.pos.x > p.pos.x && l.pos.x - p.pos.x < 2.5f && float((l.t / 90 * 37 + i * 61 + int(l.pos.z * 10)) % 100) < 35 + 65 * k && sturm.haelt[size_t(i)] < 0)
                return e = Eingabe{}, e.hoch = true, true;
    if (kampf >= 0 || einerInBlase()) return false;  // wer in der Blase steckt, geht vor, egal wie weit weg
    int s = -1;
    for (size_t n = 0; n < plan.seil.size(); n++)
        if (p.pos.x > plan.seil[n].f.a.x - 4 && p.pos.x < plan.seil[n].f.b.x + 9) s = int(n);
    if (s < 0) return false;
    const auto& q = plan.seil[size_t(s)];
    const int ende = int(q.pfosten.size()), mein = seilStand(s, i);
    auto ort = [&](int n) { return n < 0 ? V2{q.f.a.x - 1.2f, p.pos.z} : n >= ende ? V2{q.f.b.x + 2.5f, q.f.mitte().z + float(i) - 1.5f} : q.pfosten[size_t(n)] + V2{-.6f, .1f}; };
    int vorn = -9;
    bool vorrang = false, einer = false, fehlt = false;  // vorrang: der andere hält hier, also darf ich los
    for (int o = 0; o < MAX_SPIELER; o++) {
        if (o == i || !sp[size_t(o)].aktiv) continue;
        einer = true, fehlt |= oben(sp[size_t(o)]) && sp[size_t(o)].pos.x < q.f.b.x && sp[size_t(o)].pos.x > q.f.a.x - 9;
        const int st = seilStand(s, o);
        if (st < -1) continue;
        const bool vor = !sp[size_t(o)].computer || p.computer == false || o < i;
        if (st > vorn) vorn = st, vorrang = vor;
        else if (st == vorn) vorrang |= vor;
    }
    e = Eingabe{};
    auto geh = [&](int n) {
        const V2 d = ort(n) - p.pos;
        if (n >= 0 && n < ende && laenge(d) < 1.1f) return e.hilf = true, true;
        if (laenge(d) > .3f) e.weg = norm(d);
        return true;
    };
    if (sturm.wurm && mein < ende) return geh(ende);  // das Glühwürmchen hält alle, also los
    if (!einer) return mein < ende && geh((mein > -9 ? mein : -1) + 1);
    if (mein >= ende) return fehlt && !sturm.wurm ? geh(ende) : false;  // drüben: warten, bis alle da sind
    if (mein > -9) {
        if (vorn > mein || (vorn == mein && vorrang)) return geh(vorn + 1);
        return geh(mein);  // ich halte
    }
    if (vorn > -9) return geh(vorn + 1);
    int b = -1;  // keiner hält: zum nächsten Pfosten
    for (int n = 0; n < ende; n++)
        if (std::fabs(q.pfosten[size_t(n)].x - p.pos.x) < std::fabs(ort(b).x - p.pos.x)) b = n;
    return geh(b);
}
}  // namespace sim
