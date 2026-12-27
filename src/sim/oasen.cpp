// 7-2 „Drei Oasen": Trugbilder (Dinge, Oasen und Knochlinge ohne Schatten) und der Ameisenlöwe. Bauplan in docs/LEVEL-7-2.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float LUFT_NAH = 1.9f, OASE_NAH = 2.6f;
// Ameisenlöwe
constexpr float SOG_R = 5, SOG_ZUG = 2.6f, SCHNAPP_R = 1.15f, KLUMPEN_R = 1.15f, KLUMPEN_WEIT = 9.5f, LOCH_FREI = 5, HELD_FREI = 4;
constexpr int SOG_WARNT = 34, SOG_DAUER = 130, KLUMPEN_ZIELT = 52, GRABEN = 34, BAELLE = 6;
constexpr int LIEGT[STUFEN] = {290, 240, 200, 170}, WARTET[STUFEN] = {130, 105, 85, 65};

// ---------- Trugbilder ----------
void Welt::trugPlatzt(int i) {
    auto& g = ge[size_t(i)];
    if (!g.lebt) return;
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    g.lebt = false;
    melde(EA::LuftWeg, g.pos, -1);
}
// So viele Trugbilder laufen in dieser Welle mit. Sie kommen nach und nach und zählen nicht als Gegner
void Welt::trugStarten() {
    trugOffen = 0;
    if (!level || kampf < 0) return;
    const auto& k = plan.kampf[size_t(kampf)];
    const int n = welle < int(k.luft.size()) ? k.luft[size_t(welle)] : 0;
    trugOffen = n ? std::max(1, int(std::lround(float(n) * (.6f + .4f * float(mitspieler()))))) : 0;
}
void Welt::trugTakt() {
    if (!trugOffen || takt % 40) return;
    const V2 h = feldHalb();
    const float a = zufall.f(0, 6.283f);
    if (const int g = erzeuge(Art::Knochling, feldMitte() + V2{kosinus(a) * h.x * .85f, sinus(a) * h.z * .8f}); g >= 0) {
        auto& q = ge[size_t(g)];
        q.trug = q.matt = true, q.quelle = -1, q.leben = q.maxLeben = 1;
        trugOffen--;
    }
}
void Welt::trugAlle() {
    trugOffen = 0;
    for (int i = 0; i < MAX_GEGNER; i++)
        if (nurLuft(ge[size_t(i)])) trugPlatzt(i);
}
bool Welt::oasenDa() const {
    return std::any_of(dinge.begin(), dinge.end(), [](auto& d) { return d.art == DA::Oase; });
}
void Welt::oasenStarten() {  // welche echt ist, entscheidet jedes Mal das Los
    std::vector<size_t> o;
    for (size_t k = 0; k < dinge.size(); k++)
        if (dinge[k].art == DA::Oase) o.push_back(k), dinge[k].nr = 0;
    if (!o.empty()) dinge[o[zufall.n() % o.size()]].nr = 1;
}
void Welt::oasenTakt() {
    if (gewonnen || wahlZeit) return;
    for (size_t n = 0; n < dinge.size(); n++) {
        auto& d = dinge[n];
        if ((d.art != DA::Luft && d.art != DA::Oase) || d.fertig) continue;
        const float r = d.art == DA::Oase ? OASE_NAH : LUFT_NAH;
        if (std::none_of(sp.begin(), sp.end(), [&](auto& p) { return p.aktiv && p.z != SZ::Blase && laenge(p.pos - d.pos) < r; })) continue;
        if (d.art == DA::Oase && kampf >= 0) continue;
        d.fertig = true, d.t = 0;
        if (d.art == DA::Luft) {
            melde(EA::LuftWeg, d.pos, float(d.nr));
            continue;
        }
        if (d.nr) {  // echt: alle trinken, und der Weg geht auf
            melde(EA::OaseEcht, d.pos);
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv) {
                    if (sp[size_t(i)].z == SZ::Blase) befreie(i, -1);
                    heile(i, 99, -1);
                }
            torOffen = true;
            for (auto& t : dinge)
                if (t.art == DA::Tor) t.fertig = true, melde(EA::Tor, t.pos);
            for (auto& t : dinge)  // die falschen braucht jetzt keiner mehr
                if (t.art == DA::Oase && !t.fertig) t.fertig = true, t.t = 0, melde(EA::LuftWeg, t.pos, 9);
            return;
        }
        melde(EA::OaseLuft, d.pos);
        const float f = w.mehrAnzahl[size_t(std::max(0, spielerzahl() - 1))] * w.stufe[size_t(stufe)].anzahl;
        for (int a = 0, m = 0; a < ARTEN; a++)
            for (int z = d.schar[size_t(a)] ? std::max(1, int(std::lround(float(d.schar[size_t(a)]) * f))) : 0; z-- > 0; m++)
                erzeuge(Art(a), d.pos + V2{sinus(float(m) * 2.1f), kosinus(float(m) * 2.1f)} * (.8f + float(m) * .2f));
    }
}

// ---------- Ameisenlöwe ----------
// zahl: 0 gräbt sich ein, 1 sitzt im Trichter, 2 zielt mit einem Klumpen, 3 Sog, 4 liegt draußen auf dem Rücken, 5 verschwindet im Sand
void Welt::loeweWirft(V2 nach) {  // der Klumpen bleibt als Sandball liegen. Von selbst liegen nie mehr als sechs da
    int leer = -1, da = 0;
    for (size_t k = 0; k < dinge.size(); k++)
        if (dinge[k].art == DA::Bruch && dinge[k].nr == int(BR::Sandball)) {
            // Was noch auf einem früheren Kampfplatz liegt, holt keiner mehr. Es zählt nicht mit, sonst gäbe es hier nie wieder einen Ball
            const bool fern = kampf >= 0 && !plan.kampf[size_t(kampf)].f.drin(dinge[k].pos);
            const bool weg = (dinge[k].fertig || fern) && std::none_of(sp.begin(), sp.end(), [&](auto& p) { return p.last == int(k); }) &&
                             std::none_of(lf.begin(), lf.end(), [&](auto& f) { return f.lebt && f.ding == int(k); });
            if (weg && (fern || dinge[k].t > 40)) leer = int(k);
            da += !weg;
        }
    if (da >= BAELLE) return;
    if (leer < 0) leer = int(dinge.size()), dinge.push_back({});
    auto& d = dinge[size_t(leer)];
    d = Ding{};
    d.art = DA::Bruch, d.nr = int(BR::Sandball), d.fund = Fund::Nichts, d.pos = nach;
    imFeld(d.pos, .6f);
}
void Welt::loeweRaus(int i, int von) {  // verschluckt sich, hustet und plumpst heraus
    auto& g = ge[size_t(i)];
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    g.z = GZ::Betaeubt, g.t = 0, g.dauer = LIEGT[int(stufe)], g.zahl = 4, g.blitz = 8, g.schub = {};
    if (von >= 0) gutschrift(von, 4);
    melde(EA::LoeweRaus, g.pos, float(i));
}
bool Welt::loewePlatz(int i, V2& o) {  // ein neues Loch, nicht unter einem Helden und nicht neben einem anderen Trichter
    float best = -1;
    for (int n = 0; n < 12; n++) {
        const V2 h = feldHalb(), q = feldMitte() + V2{zufall.f(-1, 1) * (h.x - 2.6f), zufall.f(-1, 1) * (h.z - 2.6f)};
        float held = 99, loch = 99;
        for (auto& p : sp)
            if (p.aktiv) held = std::min(held, laenge(p.pos - q));
        for (int k = 0; k < MAX_GEGNER; k++)
            if (k != i && ge[size_t(k)].lebt && ge[size_t(k)].art == Art::Loewe) loch = std::min(loch, laenge(ge[size_t(k)].pos - q));
        const float gut = std::min(held / HELD_FREI, 1.f) + std::min(loch / LOCH_FREI, 1.f) - (held > 9 ? .3f : 0.f);  // auch nicht ganz weit weg
        if (gut > best) best = gut, o = q;
    }
    return best > 0;
}
void Welt::loewe(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    g.schub = {};
    if (loeweSitzt(g)) g.pos = g.von;  // schieben lässt er sich nicht
    if (g.zahl == 4) g.zahl = 5, g.t = 0, melde(EA::LoeweGraebt, g.pos, float(i));  // aufgewacht
    if (g.zahl == 5) {
        if (g.t < GRABEN) return;
        if (V2 o; kampf >= 0 && loewePlatz(i, o)) g.pos = o;
        g.zahl = 0, g.t = 0;
        melde(EA::LoeweGraebt, g.pos, float(i));
        return;
    }
    if (g.zahl == 0) {
        if (g.t >= GRABEN) g.zahl = 1, g.t = 0, g.von = g.pos, g.frist = WARTET[int(stufe)] / 2;
        return;
    }
    g.zahl = 1;
    const V2 dort = sp[size_t(ziel)].pos;
    if (laenge(dort - g.pos) > .1f) g.blick = norm(g.blick + norm(dort - g.pos) * .1f);
    if (--g.frist > 0 || !darfAngreifen()) return;
    // Ist jemand nah, zieht er meistens. Sonst wirft er. Ohne Ball in Reichweite wirft er immer, sonst käme keiner an ihn heran
    const bool ball = std::any_of(dinge.begin(), dinge.end(), [&](auto& d) { return d.art == DA::Bruch && !d.fertig && d.nr != int(BR::Strauch) && laenge(d.pos - g.pos) < 12; }) ||
                      std::any_of(sp.begin(), sp.end(), [](auto& p) { return p.aktiv && p.last >= 0; });
    g.z = GZ::Ansage, g.t = 0;
    if (weit < SOG_R - .4f && ball && g.praller < 2) {
        g.zahl = 3, g.praller++, g.dauer = SOG_WARNT + SOG_DAUER, g.eigen = false;
        return void(melde(EA::SogAnsage, g.pos, float(i)));
    }
    g.zahl = 2, g.praller = 0, g.dauer = std::max(KLUMPEN_ZIELT, ansagezeit(a.ansage));
    g.nach = weit > KLUMPEN_WEIT ? g.pos + norm(dort - g.pos) * KLUMPEN_WEIT : dort;
    imFeld(g.nach, .6f);
    gefahr(GF::Kreis, g.nach, g.nach, KLUMPEN_R, 0, g.dauer, 1, a.schaden, i);
    melde(EA::KlumpenWurf, g.pos, float(i), El::Kein, g.nach);
}
void Welt::loeweSagtAn(int i) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    g.schub = {}, g.pos = g.von;
    auto fertig = [&] { g.z = GZ::Pause, g.t = 0, g.dauer = a.pause, g.zahl = 1, g.frist = WARTET[int(stufe)]; };
    if (g.zahl == 2) {
        if (g.t >= g.dauer) loeweWirft(g.nach), melde(EA::KlumpenDa, g.nach), fertig();
        return;
    }
    if (g.zahl != 3) return fertig();
    if (g.t == SOG_WARNT) melde(EA::SogZieht, g.pos, float(i));
    if (g.t > SOG_WARNT)
        for (int k = 0; k < MAX_SPIELER; k++) {
            auto& p = sp[size_t(k)];
            if (!p.aktiv || p.sinkt || p.z == SZ::Blase || p.z == SZ::Luft || p.z == SZ::Rolle || p.kraft == Kr::Riese || p.y > .2f) continue;
            const V2 zu = g.pos - p.pos;
            const float l = laenge(zu);
            if (l > SOG_R) continue;
            if (l < SCHNAPP_R) {  // gezwickt und weit hinausgespuckt, nie festgehalten
                const V2 fort = l > .05f ? zu * (-1 / l) : V2{0, 1};
                schadeSpieler(k, a.schaden, g.pos, i);
                if (p.z != SZ::Blase) p.schub = fort * 26;
                melde(EA::Schnapp, g.pos, float(k), El::Kein, fort);
                return fertig();
            }
            const float zieht = SOG_ZUG * (.55f + .45f * (1 - l / SOG_R)) * (p.rennt || p.z == SZ::Schild ? .5f : 1.f);
            p.pos = p.pos + zu * (std::min(l, zieht * DT) / l);
        }
    if (g.t >= g.dauer) fertig();
}
// Wahr: abgeprallt oder schon erledigt. Im Trichter hilft nur etwas Geworfenes
bool Welt::loeweGetroffen(int i, int held, Ha art) {
    auto& g = ge[size_t(i)];
    if (!loeweSitzt(g)) return false;
    if (art == Ha::Knall) return loeweRaus(i, held), false;
    if (g.blitz <= 0 && art != Ha::Neben) g.blitz = 6, melde(EA::LoeweKlonk, g.pos, float(held));
    return true;
}
// Der Nächste holt einen Ball oder Krug und wirft ihn hinein, die anderen bleiben dem Trichter fern
bool Welt::loeweComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (kampf < 0 || spiel.art != SA::Keins) return false;
    int l = -1;
    float nah = 1e9f;
    for (int k = 0; k < MAX_GEGNER; k++)
        if (const auto& g = ge[size_t(k)]; g.lebt && g.art == Art::Loewe && loeweSitzt(g)) {
            const float d = laenge(g.pos - p.pos);
            if (g.zahl == 3 && d < SOG_R + .8f) {  // weg vom Sog
                e.weg = d > .1f ? norm(p.pos - g.pos) : V2{0, 1};
                if (!begehbar(p.pos + e.weg, .5f)) e.weg = {-e.weg.z, e.weg.x};
                e.renn = (takt / 50 * 37 + i * 61) % 100 < int(30 + 70 * koennen);
                return true;
            }
            if (d < nah) nah = d, l = k;
        }
    if (l < 0) return false;
    const auto& g = ge[size_t(l)];
    const V2 zu = g.pos - p.pos;
    if (p.last >= 0) {  // hinein damit
        if (p.zielt > 0) return ringComputer(i, .5f + .5f * koennen, g.pos, e);  // er sitzt ja still
        if (nah > wurfWeite(i) - .6f) return e.weg = norm(zu), true;
        if (nah < 2.8f) return e.weg = norm(zu) * -1.f, true;
        return p.lastT > 14 ? ringComputer(i, .5f + .5f * koennen, g.pos, e) : true;
    }
    int ball = -1;
    float weit = 1e9f;
    for (size_t k = 0; k < dinge.size(); k++) {
        const auto& d = dinge[k];
        if (d.art != DA::Bruch || d.fertig || d.nr == int(BR::Strauch) || !plan.kampf[size_t(kampf)].f.drin(d.pos, .4f)) continue;
        if (const float q = laenge(d.pos - p.pos); q < weit) weit = q, ball = int(k);
    }
    const bool andere = std::any_of(ge.begin(), ge.end(), [](auto& q) { return q.lebt && !steht(q.art) && int(q.art) < ARTEN && q.z != GZ::Entsteht && !loeweSitzt(q) && !dahin(q); });
    auto warte = [&] {  // mit Abstand, bis einer trifft
        if (andere) return false;
        e.weg = nah < 6.2f ? norm(zu) * -1.f : nah > 8.5f ? norm(zu) : V2{};
        if (laenge(e.weg) > .1f && !begehbar(p.pos + e.weg, .5f)) e.weg = {-e.weg.z, e.weg.x};
        return true;
    };
    if (ball < 0) return warte();
    for (int k = 0; k < MAX_SPIELER; k++) {  // einer reicht je Löwe
        const auto& q = sp[size_t(k)];
        if (k == i || !q.aktiv || q.z == SZ::Blase) continue;
        if (q.last >= 0 || (q.computer && (laenge(q.pos - dinge[size_t(ball)].pos) < weit - .01f))) return warte();
    }
    const V2 hin = dinge[size_t(ball)].pos - p.pos;
    if (weit > 1.1f) return e.weg = norm(hin), true;
    e.weg = norm(hin) * .2f, e.sprung = takt % 16 < 4;
    return true;
}
}  // namespace sim
