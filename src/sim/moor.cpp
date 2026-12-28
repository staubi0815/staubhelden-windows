// Welt 8 „Das Blubbermoor". Bauplan in docs/LEVEL-8-1.md
// Seerosen: Ein Blatt trägt eine Weile, wackelt, taucht unter und kommt gleich wieder hoch. Blätter mit Blüte sinken nie. Wer hineinplumpst, sitzt im Maul
// eines Frosches und wird zurückgespuckt. Weh tut das nie.
// Blattwippe: Einer steht auf dem tiefen Ende, der andere springt auf das hohe, und der Erste fliegt hinüber. Drüben zieht er ein großes Blatt heran.
// Stammkrokodil: Nach dem Schnapper hält einer mit Y das Maul zu, dann zählt jeder Schlag der anderen doppelt
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int KANTE = 7, FROSCHMAUL = 40, SPUCKT = 48, GEDRAENGE = 2;
constexpr float SPRUNG_BLATT = 2.3f, SPRUNG_UFER = 2.1f, SPRUNG_PILZ = 3.7f, SPRUNG_WIND = 5.6f;  // so breit darf die Lücke sein, von Rand zu Rand
constexpr float ROLL_LANG = 7.5f, ROLL_TEMPO = 7.2f, ROLL_HALB = 1.35f, SCHNAPP_WEIT = 2.7f, SCHNAPP_BREIT = .75f, HAELT_R = 1.45f;
constexpr int KROKO_RUHE[STUFEN] = {130, 105, 85, 66}, MAUL_ZU[STUFEN] = {230, 185, 150, 120}, MAX_HALTEN[STUFEN] = {330, 270, 220, 180};
}  // namespace
// ---------- Seerosen ----------
int LevelPlan::uferBei(V2 p) const {  // welches feste Land, -1: Wasser
    for (auto& f : boden)
        if (!f.nass && f.drin(p)) return f.ufer;
    return -1;
}
// Land, das zusammenhängt, bekommt eine Nummer. Danach steht fest, von wo aus man mit einem Sprung wohin kommt und wie viele Sprünge es überall hin sind
void LevelPlan::teichNetz() {
    ufer = 0;
    for (auto& f : boden) f.ufer = -1;
    for (auto& f : boden) {
        if (f.nass || f.ufer >= 0) continue;
        f.ufer = ufer++;
        for (bool neu = true; neu;) {
            neu = false;
            for (auto& a : boden)
                for (auto& b : boden)
                    if (a.ufer == f.ufer && !b.nass && b.ufer < 0 && std::min(a.b.x, b.b.x) - std::max(a.a.x, b.a.x) >= 1.5f && std::min(a.b.z, b.b.z) - std::max(a.a.z, b.a.z) >= 1.5f) b.ufer = f.ufer, neu = true;
        }
    }
    const int n = int(blatt.size()), alle = n + ufer;
    netz.assign(size_t(alle), std::vector<uint8_t>(size_t(alle), 255));
    for (int a = 0; a < alle; a++) netz[size_t(a)][size_t(a)] = 0;
    auto nah = [&](int a, int b) { netz[size_t(a)][size_t(b)] = netz[size_t(b)][size_t(a)] = 1; };
    const auto enden = [](const Blatt& q) { return q.schaf ? std::array<V2, 2>{q.a, q.b} : std::array<V2, 2>{q.pos, q.pos}; };
    const auto luecke = [&](const Blatt& q, const Blatt& o) {  // ein Schäfchen zählt an beiden Enden seiner Strecke
        float l = 1e9f;
        for (V2 x : enden(q))
            for (V2 y : enden(o)) l = std::min(l, laenge(x - y) - q.r - o.r);
        return l;
    };
    for (int a = 0; a < n; a++) {
        const auto& q = blatt[size_t(a)];
        for (int b = a + 1; b < n; b++)
            if (const float l = luecke(q, blatt[size_t(b)]); l <= SPRUNG_BLATT) nah(a, b);
            else if (l <= SPRUNG_WIND && (q.wind || blatt[size_t(b)].wind)) {  // vom Aufwind aus gleitet man weit
                if (q.wind) netz[size_t(a)][size_t(b)] = 1;
                if (blatt[size_t(b)].wind) netz[size_t(b)][size_t(a)] = 1;
            }
            else if (l <= SPRUNG_PILZ) {  // vom Pilz aus kommt man weiter als zum Pilz hin
                if (q.pilz) netz[size_t(a)][size_t(b)] = 1;
                if (blatt[size_t(b)].pilz) netz[size_t(b)][size_t(a)] = 1;
            }
        for (auto& f : boden) {
            if (f.nass) continue;
            float l = 1e9f;
            for (V2 x : enden(q)) l = std::min(l, laenge(V2{std::clamp(x.x, f.a.x, f.b.x), std::clamp(x.z, f.a.z, f.b.z)} - x) - q.r);
            if (l <= SPRUNG_UFER) nah(a, n + f.ufer);
            else if ((q.pilz && l <= SPRUNG_PILZ) || (q.wind && l <= SPRUNG_WIND)) netz[size_t(a)][size_t(n + f.ufer)] = 1;
        }
    }
    for (auto& z : zwei)  // die Gänse tragen alle hinüber
        if (z.art == 13) nah(n + std::max(0, uferBei(z.griff[0])), n + std::max(0, uferBei(z.griff[1])));
    for (int m = 0; m < alle; m++)  // kürzeste Wege zwischen allen
        for (int a = 0; a < alle; a++)
            for (int b = 0; b < alle; b++)
                if (const int l = netz[size_t(a)][size_t(m)] + netz[size_t(m)][size_t(b)]; l < netz[size_t(a)][size_t(b)]) netz[size_t(a)][size_t(b)] = uint8_t(l);
}
bool Welt::imTeich(V2 p) const {
    bool nass = false;
    for (auto& f : plan.boden)
        if (f.drin(p) && flaecheOffen(f)) {
            if (!f.nass) return false;
            nass = true;
        }
    return nass;
}
int Welt::blattBei(V2 p, float rand) const {  // welches Blatt hier gerade trägt
    for (size_t k = 0; k < plan.blatt.size() && k < blatt.size(); k++)
        if (blatt[k].weg <= 0 && !plan.blatt[k].wind && laenge(plan.blatt[k].pos - p) < plan.blatt[k].r + rand) return int(k);
    return -1;
}
int Welt::blattTraegt() const { return BLATT_TRAEGT[int(stufe)]; }
void Welt::teichTakt() {
    if (plan.blatt.empty() || gewonnen || wahlZeit || vzFliegt()) return;
    std::array<int, MAX_SPIELER> auf{-1, -1, -1, -1};
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        const size_t n = size_t(i);
        if (!p.aktiv || p.z == SZ::Blase || nass[n] || hopser.fliegt[n] || p.y > .1f || p.z == SZ::Luft) {
            nassKante[n] = p.aktiv && (p.y > .1f || p.z == SZ::Luft) ? -1 : 0;  // Die Schrecksekunde gibt es nur beim Hinunterlaufen, sonst hüpft man über das Wasser wie ein Stein
            continue;
        }
        if (kampf >= 0 || !imTeich(p.pos)) {
            nassKante[n] = 0, sicher[n] = p.pos;
            continue;
        }
        if ((auf[n] = blattBei(p.pos, nassKante[n] < 0 ? .45f : .15f)) >= 0) {  // knapp gelandet: Das Blatt schiebt sich darunter
            const V2 l = p.pos - plan.blatt[size_t(auf[n])].pos;
            if (const float r = plan.blatt[size_t(auf[n])].r; nassKante[n] < 0 && laenge(l) > r) p.pos = plan.blatt[size_t(auf[n])].pos + norm(l) * r;
            nassKante[n] = 0;
            if (const auto& b = plan.blatt[size_t(auf[n])]; b.bluete && !b.schaf) sicher[n] = b.pos + (p.pos - b.pos) * .5f;
            continue;
        }
        if ((p.z == SZ::Rolle && !p.graebt) || p.z == SZ::Kegeln || (nassKante[n] >= 0 && ++nassKante[n] < KANTE)) continue;  // wer rollt, flitscht über das Wasser
        nass[n] = 1, nassKante[n] = 0, p.graebt = 0, p.z = SZ::Frei, p.t = 0, p.schutz = std::max(p.schutz, 3);  // sonst trifft ihn noch im selben Takt etwas
        melde(EA::TeichPlumps, p.pos, float(i));
        for (size_t k = 0; k < plan.blatt.size(); k++)
            if (const int l = plan.blatt[k].licht; l >= 0 && laenge(plan.blatt[k].pos - p.pos) < plan.blatt[k].r + 1) {
                brueckeNass[size_t(l)]++;
                break;
            }
        if (p.schiebt > 0)  // Die anderen sind zu weit weg, darum kam er nicht hinüber. Wer stillsteht, kommt jetzt nach
            for (int k = 0; k < MAX_SPIELER; k++)
                if (const auto& q = sp[size_t(k)]; k != i && q.aktiv && !q.laeuft && holRuhe[size_t(k)] == 0 && std::fabs(q.pos.x - p.pos.x) > 13) holen(k, p.pos), holRuhe[size_t(k)] = 180;
    }
    for (size_t k = 0; k < blatt.size(); k++) {
        auto& b = blatt[k];
        if (b.weg > 0) {
            if (plan.blatt[k].licht < 0 && !--b.weg) melde(EA::BlattHoch, plan.blatt[k].pos, float(k));
            continue;
        }
        const bool wer = std::count(auf.begin(), auf.end(), int(k)) > 0;
        if (plan.blatt[k].licht >= 0 || plan.blatt[k].pilz || plan.blatt[k].wind) continue;  // hoehle.cpp, pilze.cpp
        if (plan.blatt[k].bluete) {
            b.last = wer ? std::min(b.last + 1, 20) : std::max(0, b.last - 1);
            continue;
        }
        if (!wer) {
            b.last = std::max(0, b.last - 3);
            continue;
        }
        if (++b.last == blattTraegt() / 3) melde(EA::BlattWackelt, plan.blatt[k].pos, float(k));
        if (b.last < blattTraegt()) continue;
        b.last = 0, b.weg = BLATT_WEG;
        melde(EA::BlattTaucht, plan.blatt[k].pos, float(k));
    }
}
bool Welt::teichHeld(int i) {  // sitzt im Froschmaul und tut sonst nichts
    auto& n = nass[size_t(i)];
    if (!n) return false;
    auto& p = sp[size_t(i)];
    p.z = SZ::Frei, p.y = p.vy = 0, p.t = 0, p.laeuft = p.rennt = p.voll = p.halten = false, p.ladung = 0, p.schub = p.gleit = {}, p.schutz = std::max(p.schutz, 3), p.rettet = p.oeffnet = -1;
    if (++n < FROSCHMAUL) return true;
    n = 0;
    hopsen(i, sicher[size_t(i)], SPUCKT);
    melde(EA::TeichSpuckt, p.pos, float(i), El::Kein, sicher[size_t(i)]);
    return true;
}
V2 Welt::uferPunkt(int u, V2 q, float rein) const {
    V2 best = q;
    float nah = 1e9f;
    for (auto& f : plan.boden) {
        if (f.nass || f.ufer != u || !flaecheOffen(f)) continue;
        const V2 r{std::clamp(q.x, f.a.x + rein, f.b.x - rein), std::clamp(q.z, f.a.z + rein, f.b.z - rein)};
        if (laenge(r - q) < nah) nah = laenge(r - q), best = r;
    }
    return best;
}
// Computerfreunde: von Blatt zu Blatt dorthin. Falsch: Bis dahin ist gar kein Wasser im Weg
bool Welt::teichWeg(int i, V2 nach, Eingabe& e) const {
    const int n = int(plan.blatt.size());
    if (!n || kampf >= 0) return false;
    const auto& p = sp[size_t(i)];
    if (nass[size_t(i)] || hopser.fliegt[size_t(i)]) return true;
    const bool landpilz = p.z == SZ::Luft && p.puff && plan.uferBei(p.pos) >= 0;  // an Land hochgeworfen: weiter wie zu Fuß, sonst landete er wieder auf demselben Pilz
    const bool luft = p.z == SZ::Luft && !landpilz;
    auto ort = [&](V2 q) {  // Blatt oder Ufer, sonst das nächste Blatt
        if (const int u = plan.uferBei(q); u >= 0) return n + u;
        int b = -1;
        float nah = 1e9f;
        for (int k = 0; k < n; k++)
            if (const float l = laenge(plan.blatt[size_t(k)].pos - q) - plan.blatt[size_t(k)].r; l < nah) nah = l, b = k;
        return b;
    };
    auto weit = [&](int a, int b) { return int(plan.netz[size_t(a)][size_t(b)]); };
    auto land = [&](int u, V2 q, float rein) { return uferPunkt(u, q, rein); };
    const int dort = ort(nach);
    V2 z{};
    if (luft && plan.wolke && (p.traegt || windBei(p.pos) >= 0) && windComputer(i, dort, e)) return true;
    if (luft) {  // zum nächsten Halt lenken
        float gut = 1e9f, fehlt = 0;
        const float g = w.k.luft_schwer, gf = g * w.k.luft_fall, hin = std::max(0.f, p.vy), her = std::min(0.f, p.vy);
        const float kommt = 4.6f * (hin / g + (her + std::sqrt(std::max(0.f, her * her + 2 * gf * (p.y + hin * hin / (2 * g))))) / gf);  // so weit trägt dieser Sprung noch
        const float gk = g / w.k.luft_kurz, knapp = 4.6f * (std::max(0.f, p.vy) / gk + std::sqrt(2 * (p.y + p.vy * p.vy / (2 * gk)) / gf));  // und so weit, wenn er die Taste jetzt loslässt
        const bool noch = p.luft < 2;
        for (int k = 0; k < n + plan.ufer; k++) {
            if (weit(k, dort) == 255 || (k < n && blatt[size_t(k)].weg > 12)) continue;
            const V2 q = k < n ? plan.blatt[size_t(k)].pos : land(k - n, p.pos, .6f);
            const float l = laenge(q - p.pos), kurz = l - (k < n ? plan.blatt[size_t(k)].r - .1f : .5f) - kommt;
            if (const float wert = l + (p.puff ? 9 : 4) * float(weit(k, dort)) + (kurz > (noch ? 2.2f : 0) ? 30.f : 0.f); l < (p.puff ? 8 : 5) && wert < gut) gut = wert, z = q, fehlt = kurz;
        }
        if (gut > 1e8f) return false;
        const V2 d = z - p.pos;
        const float l = laenge(d);
        e.weg = l > .12f ? norm(d) * std::min(1.f, .25f + l * .8f) : V2{};
        e.hoch = p.vy > 0 ? l > 1.5f || fehlt + kommt > knapp : p.vy < -2 && noch && (l > 1.9f || fehlt > 0);  // reicht es nicht, springt er in der Luft noch einmal
        return true;
    }
    const int hier = ort(p.pos);
    if (hier == dort || weit(hier, dort) == 255) return false;
    int zum = -1;
    float nah = 1e9f;
    for (int k = 0; k < n + plan.ufer; k++)
        if (weit(hier, k) == 1 && weit(k, dort) < weit(hier, dort)) {
            const V2 q = k < n ? plan.blatt[size_t(k)].pos : land(k - n, p.pos, .6f);
            if (const float l = laenge(q - p.pos) + (k < n && blatt[size_t(k)].weg > 0 ? 3.f : 0.f); l < nah) nah = l, zum = k, z = q;
        }
    if (zum < 0) return false;
    if (zum < n && plan.blatt[size_t(zum)].licht >= 0 && brueckeWarten(i, plan.blatt[size_t(zum)].licht, e)) return true;
    auto voll = [&](int k) {
        int m = 0;
        for (int s = 0; s < MAX_SPIELER; s++) m += s != i && sp[size_t(s)].aktiv && !nass[size_t(s)] && plan.uferBei(sp[size_t(s)].pos) < 0 && laenge(sp[size_t(s)].pos - plan.blatt[size_t(k)].pos) < plan.blatt[size_t(k)].r + .2f;
        return m >= GEDRAENGE + plan.blatt[size_t(k)].bluete;
    };
    const auto schaf = [&](int k) { return k < n && plan.blatt[size_t(k)].schaf; };
    if (schaf(zum)) z = schafEnde(zum, p.pos);
    // Auf ein Schäfchen steigt er nur, wenn es gerade am Ufer wartet, und herunter erst, wenn es drüben ist
    const auto liegt = [&](int k, V2 bei) { return laenge(schafEnde(k, bei) - plan.blatt[size_t(k)].pos) < .3f; };
    const bool bereit = (!schaf(zum) || (liegt(zum, p.pos) && schafWartet(zum))) && (!schaf(hier) || liegt(hier, zum >= n ? land(zum - n, schafEnde(hier, z), .6f) : z)) &&
                        (zum >= n || (blatt[size_t(zum)].weg <= 0 && blatt[size_t(zum)].last < blattTraegt() / 2 && !voll(zum)));
    if (hier >= n) {  // am Ufer erst zur richtigen Stelle, dann warten, bis das Blatt da ist
        const V2 rand = land(hier - n, z, .35f), d = rand - p.pos;
        if (laenge(d) > .45f && laenge(z - p.pos) > laenge(z - rand) + .35f) return e.weg = norm(wegZu(p.pos, rand) - p.pos), true;
        if (!bereit) return e.weg = {}, true;
    } else if (!bereit && blatt[size_t(hier)].last < blattTraegt() * 3 / 4) {
        const V2 d = plan.blatt[size_t(hier)].pos - p.pos;
        e.weg = laenge(d) > .35f ? norm(d) * .5f : V2{};
        return true;
    }
    e.weg = norm(z - p.pos);
    if (const V2 vor = p.pos + e.weg * .42f; imTeich(vor) && blattBei(vor) < 0) e.hoch = !p.vorher.hoch && !landpilz;
    return true;
}
// ---------- Blattwippe ----------
void Welt::wippeTakt(int k) {
    auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    const V2 hoch = q.wippe();
    z.schnapp = std::max(0, z.schnapp - 1);
    for (int i = 0; i < MAX_SPIELER && !z.schnapp && !z.offen; i++) {
        const auto& p = sp[size_t(i)];
        if (!p.aktiv || p.z != SZ::Luft || p.vy >= 0 || p.y > 1.05f || hopser.fliegt[size_t(i)] || laenge(p.pos - hoch) > 1.15f) continue;
        int wen = -1;
        float nah = 1.35f;
        for (int s = 0; s < MAX_SPIELER; s++)
            if (const auto& o = sp[size_t(s)]; s != i && o.aktiv && o.z == SZ::Frei && o.y < .4f && o.last < 0 && !hopser.fliegt[size_t(s)])
                if (const float l = laenge(o.pos - q.griff[0]); l < nah) nah = l, wen = s;
        z.schnapp = 50, z.wen = wen;
        if (wen < 0) {
            melde(EA::WippeLeer, hoch, float(i));
            break;
        }
        const V2 d = norm(q.ort - q.griff[0]);
        hopsen(wen, q.ort * 2.f - q.griff[0], 58);
        sp[size_t(wen)].blick = d, z.letzt = wen;
        gutschrift(i, 4), gutschrift(wen, 4);
        melde(EA::WippeFliegt, q.griff[0], float(wen), El::Kein, {float(i), 0});
    }
    wurfTakt(k);
}
// Der Mensch bestimmt: Steht er auf dem tiefen Ende, springt der Computerfreund. Sonst stellt der sich dort hin
bool Welt::wippeComputer(int i, int k, Eingabe& e) const {
    const auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    const auto& p = sp[size_t(i)];
    const V2 d = norm(q.ort - q.griff[0]), quer{-d.z, d.x}, hoch = q.wippe();
    e = Eingabe{};
    if (hopser.fliegt[size_t(i)]) return true;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 l = hin - p.pos;
        if (laenge(l) > reicht) e.weg = norm(l) * std::min(1.f, .35f + laenge(l));
        return laenge(l) <= reicht;
    };
    if (wurfDrueben(k, p.pos)) return lauf(q.griff[1], .7f) ? e.hilf = true, true : true;
    const V2 warte = hoch - d * 2.4f + quer * (float(i) * 1.3f - 2.f);
    int mensch = -1, a = -1, b = -1;
    float nm = 9;
    for (int s = 0; s < MAX_SPIELER; s++) {
        const auto& o = sp[size_t(s)];
        if (!o.aktiv || o.z == SZ::Blase) continue;
        if (wurfDrueben(k, o.pos) || hopser.fliegt[size_t(s)]) return lauf(warte, .6f), true;
        if (o.computer) (a < 0 ? a : b < 0 ? b : s) = s;
        else if (const float l = std::min(laenge(o.pos - q.griff[0]), laenge(o.pos - hoch)); l < nm) nm = l, mensch = s;
    }
    if (b >= 0 && nm > 2) mensch = -1;  // zu dritt warten sie nicht auf einen, der nur zuschaut
    const int zuletzt = k > 0 ? zwei[size_t(k - 1)].letzt : -1;  // es wird abgewechselt
    int fliegt = -1, springt = -1;
    if (mensch >= 0) {
        const bool tief = laenge(sp[size_t(mensch)].pos - q.griff[0]) < laenge(sp[size_t(mensch)].pos - hoch);
        fliegt = tief ? mensch : a, springt = tief ? a : mensch;
    } else
        fliegt = b >= 0 && zuletzt == a ? b : a, springt = fliegt == a ? b : a;
    if (i == fliegt) return lauf(q.griff[0], .3f), true;
    if (i != springt) return lauf(warte, .6f), true;
    if (p.z == SZ::Luft) return lauf(hoch, .2f), e.hoch = p.vy > 0, true;
    if (lauf(hoch, .5f) && fliegt >= 0 && laenge(sp[size_t(fliegt)].pos - q.griff[0]) < 1 && !z.schnapp) e.hoch = takt % 30 < 4;
    return true;
}
// ---------- Stammkrokodil ----------
// zahl: 0 kriecht, 1 rollt quer heran, 2 reißt das Maul auf, 3 Maul zu, 4 jemand hält es zu, 5 hat sich losgezappelt
V2 krokoMaul(const Gegner& g) { return g.pos + g.blick * 1.55f; }
bool krokoFest(const Gegner& g) { return g.lebt && g.art == Art::Kroko && g.z == GZ::Pause && (g.zahl == 3 || g.zahl == 4); }
void Welt::kroko(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    g.zahl = 0, g.rutscht = false;
    const V2 dort = sp[size_t(ziel)].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = norm(g.blick + d * .07f);
    const bool vorn = punkt(g.blick, d) > .93f;
    if (++g.frist > KROKO_RUHE[int(stufe)] + i * 23 % 40 && darfAngreifen() && gerade(g.pos, dort)) {
        if (weit < a.reichweite && vorn) {
            g.frist = 0, g.z = GZ::Ansage, g.t = 0, g.zahl = 2, g.dauer = std::max(42, ansagezeit(a.ansage));
            g.blick = d, g.von = g.pos, g.nach = g.pos + d * SCHNAPP_WEIT;
            gefahr(GF::Bahn, g.von + d * .5f, g.nach, 0, SCHNAPP_BREIT, g.dauer, 3, a.schaden, i);
            return void(melde(EA::KrokoAuf, krokoMaul(g), float(i)));
        }
        if (weit > 3.4f && weit < ROLL_LANG + 2) {
            g.frist = KROKO_RUHE[int(stufe)] / 2, g.z = GZ::Ansage, g.t = 0, g.zahl = 1, g.dauer = std::max(46, ansagezeit(a.ansage)), g.radTraf = 0;
            g.von = g.pos, g.nach = g.pos + d * ROLL_LANG;
            const V2 quer{d.z, -d.x};  // der Bauch zeigt nach vorn, so rollt ein Baumstamm
            g.blick = punkt(quer, g.blick) >= 0 ? quer : quer * -1.f;
            if (auto* f = gefahr(GF::Bahn, g.von, g.nach, 0, ROLL_HALB, g.dauer, int(ROLL_LANG / ROLL_TEMPO * TAKT), 0, i)) f->zeigt = true;
            return void(melde(EA::KrokoStamm, g.pos, float(i)));
        }
    }
    if (weit > 2.1f) g.pos = g.pos + (g.blick * .6f + d * .4f) * (lauftempo(g) * DT);
}
void Welt::krokoSagtAn(int i) {
    auto& g = ge[size_t(i)];
    if (g.t < g.dauer) return;
    if (g.zahl == 2) {
        if (g.t == g.dauer) melde(EA::KrokoSchnapp, krokoMaul(g), float(i));
        if (g.t < g.dauer + 4) return;  // so lange beißt es noch zu
        g.z = GZ::Pause, g.t = 0, g.dauer = MAUL_ZU[int(stufe)], g.zahl = 3;
        return void(melde(EA::KrokoZu, krokoMaul(g), float(i)));
    }
    if (g.t == g.dauer) g.rutscht = true, melde(EA::KrokoRollt, g.pos, float(i));
    const V2 d = norm(g.nach - g.von), vor = g.pos + d * (ROLL_TEMPO * DT);
    const bool wand = !begehbar(vor, .55f);
    if (!wand) g.pos = vor;
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& p = sp[size_t(k)];
        const V2 l = p.pos - g.pos;
        if (!p.aktiv || p.z == SZ::Blase || (g.radTraf >> k & 1) || p.y > .75f || std::fabs(punkt(l, d)) > .75f || std::fabs(punkt(l, g.blick)) > ROLL_HALB) continue;
        g.radTraf |= 1 << k;
        schadeSpieler(k, w.gegner[size_t(g.art)].schaden, p.pos - d, i);
        if (g.z != GZ::Ansage) return;  // am Schild abgeprallt
    }
    for (int k = 0; k < MAX_GEGNER; k++) {  // seine Freunde purzeln wie Kegel
        auto& o = ge[size_t(k)];
        if (k == i || !o.lebt || steht(o.art) || int(o.art) >= ARTEN || dahin(o) || o.flach || o.gekickt || o.z == GZ::Entsteht || o.blitz > 0 || abstand(o, g.pos) > 1.2f) continue;
        schadeGegner(k, 2, norm(o.pos - g.pos) + d * .5f, 8, -1, Ha::Knall);
        if (o.lebt && !schwer(o.art)) betaeube(k, 60);
    }
    if (wand || laenge(g.pos - g.von) >= ROLL_LANG) g.rutscht = false, g.z = GZ::Pause, g.t = 0, g.dauer = 40, g.zahl = 0, melde(EA::KrokoSteht, g.pos, float(i));
}
bool Welt::krokoHeld(int i, const Eingabe& e, bool neuY) {  // Y halten: das Maul zudrücken
    auto& p = sp[size_t(i)];
    if (p.z != SZ::Frei || !(e.sprung || e.hilf) || p.last >= 0 || p.y > .3f || p.kraft == Kr::Riese || blaseBei(i) >= 0) return false;
    float nah = HAELT_R;
    int wen = -1;
    for (int k = 0; k < MAX_GEGNER; k++) {
        const auto& g = ge[size_t(k)];
        if (!g.lebt || g.art != Art::Kroko) continue;
        const float l = laenge(krokoMaul(g) - p.pos);
        if (krokoFest(g) && l < HAELT_R && p.zieht == k) nah = 0, wen = k;  // wer eines hält, bleibt dabei
        if (krokoFest(g) && l < nah) nah = l, wen = k;
        if (neuY && g.z == GZ::Ansage && g.zahl == 2 && l < HAELT_R) melde(EA::KrokoFrueh, p.pos, float(i));
    }
    if (wen < 0) return false;
    const auto& g = ge[size_t(wen)];
    p.zieht = wen, p.stemmt = 2;
    p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1, p.blick = g.blick * -1.f, p.schutz = std::max(0, p.schutz - 1);
    p.pos = p.pos + (krokoMaul(g) + g.blick * .45f - p.pos) * .15f;
    return true;
}
void Welt::krokoTakt() {
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = ge[size_t(i)];
        if (!krokoFest(g)) continue;
        int wer = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (const auto& p = sp[size_t(k)]; p.aktiv && p.z == SZ::Frei && p.zieht == i && p.stemmt > 0) wer = k;
        if (g.zahl == 3) {
            if (wer < 0) continue;
            g.zahl = 4;  // frist läuft weiter: Loslassen und neu Zupacken hält es nicht ewig fest
            gutschrift(wer, 4);
            melde(EA::KrokoHaelt, krokoMaul(g), float(wer), El::Kein, {float(i), 0});
        }
        g.t = 0, g.schub = {};
        if (wer < 0) {  // losgelassen: Wer schnell ist, packt noch einmal zu
            g.zahl = 3, g.dauer = 50;
            continue;
        }
        if (++g.frist < MAX_HALTEN[int(stufe)]) continue;
        g.zahl = 5, g.frist = 0, g.dauer = 75;
        for (auto& p : sp)
            if (p.aktiv && p.zieht == i) p.zieht = -1, p.stemmt = 0, p.schub = g.blick * 9.f, p.schutz = std::max(p.schutz, 40);
        melde(EA::KrokoLos, krokoMaul(g), float(wer));
    }
}
float krokoHaelt(const Gegner& g) {  // so viel von einem Treffer kommt durch die Schuppen
    return g.z == GZ::Pause && g.zahl == 4 ? 2.2f : g.rutscht ? .25f : g.z == GZ::Pause && g.zahl == 3 ? .8f : g.zahl == 5 || g.z == GZ::Betaeubt ? 1.f : .45f;
}
// Der Nächste hält zu, die anderen hauen. Ein Mensch, der zuhält, wird nie abgelöst
bool Welt::krokoComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (kampf < 0 || spiel.art != SA::Keins || spielerzahl() < 2 || p.z != SZ::Frei || p.fest > 0 || p.last >= 0) return false;
    if (p.zieht < 0 && (takt / 120 * 37 + i * 61) % 100 >= int(40 + 55 * koennen)) return false;
    for (int k = 0; k < MAX_GEGNER; k++) {
        const auto& g = ge[size_t(k)];
        if (!krokoFest(g) || laenge(g.pos - p.pos) > 9) continue;
        int bester = -1;
        float nah = 1e9f;
        for (int s = 0; s < MAX_SPIELER; s++) {
            const auto& q = sp[size_t(s)];
            if (!q.aktiv || q.z == SZ::Blase || q.fest > 0) continue;
            const float l = laenge(krokoMaul(g) - q.pos) + (q.zieht == k ? -20.f : q.computer ? 0.f : 1.2f);
            if (l < nah) nah = l, bester = s;
        }
        if (bester != i) continue;
        const V2 hin = krokoMaul(g) + g.blick * .4f - p.pos;
        if (laenge(krokoMaul(g) - p.pos) < 1.2f) return e.hilf = true, true;
        e.weg = norm(hin);
        if (punkt(p.pos - g.pos, g.blick) < .5f && laenge(p.pos - g.pos) < 2.4f) {  // von hinten außen herum
            const V2 ab = norm(p.pos - g.pos), quer{ab.z, -ab.x};
            e.weg = norm((punkt(quer, hin) >= 0 ? quer : quer * -1.f) + ab * .4f);
        }
        return true;
    }
    return false;
}
}  // namespace sim
