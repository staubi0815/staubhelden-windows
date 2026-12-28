// Flimmerwüste, die Regeln der ganzen Welt 7. Treibsand ist eine Tür: Er zieht sanft zur Mitte, und wer dort einsinkt, rutscht unten durch und
// schießt am Partnerfeld wieder heraus. Weh tut das nie. Gegner sinken nur bis zum Hals ein und sind leichte Beute.
// Dazu der Rollskorpion: Er sticht in einen Kreis, daneben steckt sein Stachel fest. Von Weitem rollt er als Rad in einem Bogen heran
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float ZIEHT = 1.35f, TIEF_R = .75f, STICH_WEIT = 3.2f, STICH_R = .95f, RAD_NAH = 4.5f, RAD_FERN = 10.5f, RAD_WINKEL = .7f, RAD_LANG = 1.6f, RAD_TEMPO = 8.2f;
constexpr int SINKT_NACH = 46, FESTGESTECKT[STUFEN] = {240, 200, 160, 130}, STECKT[STUFEN] = {150, 115, 92, 74}, RUECKEN[STUFEN] = {150, 125, 112, 100}, RAD_PAUSE = 150;
bool sinktEin(const Gegner& g) {
    return g.lebt && g.z != GZ::Entsteht && g.z != GZ::Schlaeft && int(g.art) < ARTEN && !g.riese && !g.flach && !g.gekickt && !fliegt(g) && !dahin(g) && !g.rutscht && !riesig(g.art) && g.art != Art::Kipp &&
           g.hops <= 0 && g.sand <= 0 && g.sandRuhe <= 0;
}
}  // namespace
// ---------- Treibsand ----------
int Welt::sandBei(V2 p, float r) const {
    for (size_t k = 0; k < plan.treibsand.size(); k++)
        if (laenge(plan.treibsand[k].pos - p) < r) return int(k);
    return -1;
}
int Welt::sandAus(int k) const {  // im Kampf bleibt er auf dem Platz, sonst käme er nicht wieder herein
    const int hin = plan.treibsand[size_t(k)].partner;
    return hin >= 0 && begehbar(plan.treibsand[size_t(hin)].pos, .3f) ? hin : k;
}
void Welt::sandTakt() {
    if (wahlZeit || gewonnen || plan.treibsand.empty()) return;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (p.sandRuhe > 0) p.sandRuhe--;
        if (!p.aktiv || p.sinkt) continue;
        const bool geht = p.z != SZ::Blase && p.z != SZ::Haufen && p.z != SZ::Luft && p.z != SZ::Rolle && p.kraft != Kr::Riese && p.y < .2f && p.sandRuhe <= 0 && p.rettet < 0 && p.oeffnet < 0;  // wer gerade hilft, steht fest
        const int k = geht ? sandBei(p.pos, SAND_R) : -1;
        if (k < 0) {
            p.sinkTief = std::max(0, p.sinkTief - 3);
            continue;
        }
        const V2 zu = plan.treibsand[size_t(k)].pos - p.pos;
        const float l = laenge(zu);
        if (!p.rennt && l > .05f) p.pos = p.pos + zu * (std::min(l, ZIEHT * DT) / l);
        if (l > TIEF_R) {
            p.sinkTief = std::max(0, p.sinkTief - 1);
            continue;
        }
        if (!p.sinkTief) melde(EA::SandZieht, p.pos, float(i));
        if (p.z == SZ::Angriff || ++p.sinkTief < SINKT_NACH) continue;  // wer zuschlägt, sinkt nicht tiefer
        p.sinkTief = 0, p.sinkt = 1, p.sinkAus = sandAus(k), p.schutz = std::max(p.schutz, 3);  // sonst trifft ihn noch im selben Takt etwas
        for (int o = 0; o < MAX_SPIELER; o++)  // sind die Freunde drüben schon zu weit weg, kommt er hier wieder heraus
            if (o != i && sp[size_t(o)].aktiv && !sp[size_t(o)].computer && kampf < 0)  // Computerfreunde tauchen hinterher
                if (const V2 d = sp[size_t(o)].pos - plan.treibsand[size_t(p.sinkAus)].pos; std::fabs(d.x) > WEITE_X - 1 || std::fabs(d.z) > weiteZ()) p.sinkAus = k;
        p.pos = plan.treibsand[size_t(k)].pos;
        melde(EA::SandSinkt, p.pos, float(i));
    }
    for (int i = 0; i < MAX_GEGNER; i++)
        if (sinktEin(ge[size_t(i)]))
            if (const int k = sandBei(ge[size_t(i)].pos, SAND_R * .55f); k >= 0) sandFaengt(i, k);
}
void Welt::sandFaengt(int i, int k) {  // bis zum Hals, und jeder Schlag zählt doppelt
    auto& g = ge[size_t(i)];
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    const int fest = FESTGESTECKT[int(stufe)];
    g.rutscht = false, g.schub = {}, g.zahl = g.art == Art::Skorpion ? 0 : g.zahl;
    g.pos = plan.treibsand[size_t(k)].pos + norm(g.pos - plan.treibsand[size_t(k)].pos) * std::min(.8f, laenge(g.pos - plan.treibsand[size_t(k)].pos));
    betaeube(i, fest);
    g.sand = fest;
    melde(EA::SandSteckt, g.pos, float(i));
}
// Wahr: Er ist gerade unter dem Sand unterwegs und tut sonst nichts
bool Welt::sandHeld(int i) {
    auto& p = sp[size_t(i)];
    if (!p.sinkt) return false;
    if (p.z == SZ::Blase) return p.sinkt = 0, false;
    p.z = SZ::Frei, p.y = p.vy = 0, p.t = 0, p.laeuft = p.rennt = p.voll = p.halten = false, p.ladung = 0, p.schub = p.gleit = {}, p.schutz = std::max(p.schutz, 3);
    const V2 hin = plan.treibsand[size_t(p.sinkAus)].pos;
    if (++p.sinkt < SAND_WEG) return true;
    if (p.sinkt < SAND_DAUER) return p.pos = hin, true;
    p.pos = hin, p.sinkt = 0, p.sandRuhe = 100;
    p.z = SZ::Luft, p.vy = 14, p.luft = 1, p.kante = 0, p.puff = true, p.schlag = p.gesaust = p.gehagelt = false, p.saust = p.hagel = p.huepf = p.schwebt = 0, p.sturz = 0;
    p.schutz = std::max(p.schutz, 25);
    melde(EA::SandRaus, p.pos, float(i));
    for (int k = 0; k < MAX_GEGNER; k++)  // wer darüber steht, purzelt beiseite
        if (auto& g = ge[size_t(k)]; g.lebt && !steht(g.art) && int(g.art) < ARTEN && g.z != GZ::Entsteht && g.z != GZ::Schlaeft && !dahin(g) && g.sand <= 0 && laenge(g.pos - hin) < 1.7f)
            betaeube(k, 60), g.schub = norm(g.pos - hin) * (schwer(g.art) ? 3.f : 8.f);
    return true;
}
// Computerfreunde gehen darum herum. Steckt ein Gegner darin, dürfen sie auch hinein
void Welt::sandComputer(int i, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (p.z == SZ::Blase || p.rettet >= 0 || p.y > .5f || e.taucht || laenge(e.weg) < .2f) return;
    for (auto& s : plan.treibsand) {
        const V2 zu = s.pos - p.pos;
        const float l = laenge(zu);
        if (l > SAND_R + .9f) continue;
        if (std::any_of(ge.begin(), ge.end(), [&](auto& g) { return g.lebt && g.sand > 0 && laenge(g.pos - s.pos) < SAND_R; })) continue;
        if (std::any_of(sp.begin(), sp.end(), [&](auto& q) { return q.aktiv && q.z == SZ::Blase && laenge(q.pos - s.pos) < SAND_R + .4f; })) continue;  // da muss jemand gerettet werden
        const V2 n = l > .05f ? zu * (1 / l) : V2{0, 1};
        if (l < SAND_R) {
            if (punkt(e.weg, n) > -.2f) e.weg = norm(n * -1.f + V2{n.z, -n.x} * (punkt(e.weg, {n.z, -n.x}) >= 0 ? .8f : -.8f));
        } else if (punkt(e.weg, n) > .45f) {
            const V2 quer{n.z, -n.x};
            float seite = punkt(e.weg, quer) >= 0 ? 1.f : -1.f;
            if (!begehbar(s.pos + quer * (seite * (SAND_R + .6f)), .4f)) seite = -seite;
            e.weg = norm(quer * seite - n * .1f);
        }
    }
}
// ---------- Rollskorpion ----------
V2 dreht(V2 a, float w) {
    const float c = kosinus(w), s = sinus(w);
    return {a.x * c - a.z * s, a.x * s + a.z * c};
}
// Das Rad läuft auf einem Kreisbogen, der durch sein Ziel geht. Regel, Spur am Boden und Computerfreunde rechnen alle hiermit
V2 radOrt(const Gegner& g, float s) {
    const V2 d = g.nach - g.von;
    const float l = std::max(1.f, laenge(d)), r = l / (2 * sinus(RAD_WINKEL)), seite = g.praller < 0 ? -1.f : 1.f;
    const V2 t = dreht(d * (1 / l), seite * RAD_WINKEL), n = dreht(t, -seite * 1.5707963f);
    return g.von + n * (r - r * kosinus(s / r)) + t * (r * sinus(s / r));
}
float radLang(const Gegner& g) {
    return std::max(1.f, laenge(g.nach - g.von)) * RAD_WINKEL / sinus(RAD_WINKEL) * RAD_LANG;
}
void Welt::skorpion(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    const V2 dort = sp[size_t(ziel)].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    g.blick = norm(g.blick + d * .14f), g.frist++, g.zahl = 0;
    if (weit < a.reichweite && darfAngreifen()) {
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(36, ansagezeit(a.ansage)), g.zahl = 1;
        g.von = g.pos, g.nach = weit > STICH_WEIT ? g.pos + d * STICH_WEIT : dort, g.blick = norm(dort - g.pos);
        gefahr(GF::Kreis, g.nach, g.nach, STICH_R, 0, g.dauer, 1, a.schaden, i);
        return void(melde(EA::StichAnsage, g.pos, float(i)));
    }
    if (g.frist > RAD_PAUSE + i * 17 % 60 && weit > RAD_NAH && weit < RAD_FERN && gerade(g.pos, dort) && darfAngreifen()) {
        g.von = g.pos, g.nach = dort;
        float frei[2]{};
        for (int k = 0; k < 2; k++) {  // auf der Seite, auf der mehr Platz ist
            g.praller = k ? 1 : -1;
            while (frei[k] < radLang(g) && begehbar(radOrt(g, frei[k]), .55f)) frei[k] += .5f;
        }
        g.praller = frei[1] > frei[0] || (frei[1] == frei[0] && zufall.n() % 2) ? 1 : -1;
        g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(52, ansagezeit(a.ansage) + 12), g.zahl = 3, g.frist = 0, g.rad = 0, g.radTraf = 0;
        g.blick = norm(radOrt(g, .3f) - g.von);
        return void(melde(EA::RadAnsage, g.pos, float(i)));
    }
    if (weit > 1.5f) {  // trippelt wie ein Krebs leicht schräg heran
        const V2 quer{d.z, -d.x};
        g.pos = g.pos + norm(d + quer * (.45f * sinus(float(g.t) * .05f + float(i)))) * (lauftempo(g) * DT);
    }
}
void Welt::skorpionKippt(int i) {  // liegt auf dem Rücken und strampelt
    auto& g = ge[size_t(i)];
    g.rutscht = false, g.z = GZ::Pause, g.t = 0;
    betaeube(i, RUECKEN[int(stufe)]);
    g.zahl = 4;
    melde(EA::RadKippt, g.pos, float(i));
}
void Welt::skorpionSagtAn(int i) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    if (g.zahl != 3) {  // Stich
        if (g.t < g.dauer) return;
        bool sitzt = false;
        for (auto& f : gf)
            if (f.lebt && f.von == i)
                for (int k = 0; k < MAX_SPIELER; k++) sitzt |= (f.getroffen >> k & 1) && (sp[size_t(k)].z == SZ::Getroffen || sp[size_t(k)].z == SZ::Blase);
        g.z = GZ::Pause, g.t = 0, g.dauer = sitzt ? a.pause : STECKT[int(stufe)], g.zahl = sitzt ? 0 : 2;
        return void(melde(sitzt ? EA::StichSitzt : EA::StichSteckt, g.nach, float(i)));
    }
    if (!g.rutscht) {
        if (g.t < g.dauer) return;
        g.rutscht = true;
        melde(EA::RadRollt, g.pos, float(i));
    }
    g.rad += RAD_TEMPO * std::min(1.3f, w.stufe[int(stufe)].tempo) * DT;
    const V2 vor = radOrt(g, g.rad);
    if (const int k = sandBei(vor, SAND_R * .6f); k >= 0 && g.sandRuhe <= 0) return sandFaengt(i, k);
    bool stein = !begehbar(vor, .5f);
    for (auto& d : dinge) stein |= (d.art == DA::Eisfels || d.art == DA::Brunnen || d.art == DA::Bande || d.art == DA::Podest) && laenge(d.pos - vor) < 1.5f && punkt(d.pos - g.pos, vor - g.pos) > 0;
    if (stein) return skorpionKippt(i);
    if (laenge(vor - g.pos) > .001f) g.blick = norm(vor - g.pos);
    g.pos = vor;
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& p = sp[size_t(k)];
        if (!p.aktiv || p.z == SZ::Blase || (g.radTraf >> k & 1) || p.y > .9f || laenge(p.pos - g.pos) > 1.f) continue;
        g.radTraf |= 1 << k;
        schadeSpieler(k, a.schaden, g.pos, i);
        if (g.z != GZ::Ansage) return skorpionKippt(i);  // am Schild abgeprallt
    }
    for (int k = 0; k < MAX_GEGNER; k++) {  // seine Freunde purzeln beiseite
        auto& o = ge[size_t(k)];
        if (k == i || !o.lebt || steht(o.art) || int(o.art) >= ARTEN || dahin(o) || o.flach || o.gekickt || o.z == GZ::Entsteht || o.blitz > 0 || o.sand > 0 || abstand(o, g.pos) > 1.1f) continue;
        schadeGegner(k, 2, norm(o.pos - g.pos) + g.blick * .5f, 8, -1, Ha::Knall);
        if (o.lebt && !schwer(o.art)) betaeube(k, 60);
    }
    if (g.rad >= radLang(g)) g.rutscht = false, g.z = GZ::Pause, g.t = 0, g.dauer = 46, g.zahl = 0, melde(EA::RadSteht, g.pos, float(i));
}
// Im Rollen prallt alles ab, nur ein kräftiger Schlag oder ein Knall wirft ihn um. Wahr: der Treffer ist damit erledigt
bool Welt::skorpionGetroffen(int i, float stoss, int held, Ha art) {
    auto& g = ge[size_t(i)];
    if (!g.rutscht || art == Ha::Neben) return false;
    if (stoss >= 9 || art == Ha::Knall || (held >= 0 && sp[size_t(held)].z == SZ::Angriff && sp[size_t(held)].voll)) {
        gutschrift(held, 4);
        skorpionKippt(i);
        return false;  // und den Schlag spürt er auch
    }
    if (g.blitz <= 0) melde(EA::RadKlonk, g.pos, float(held));
    g.blitz = 6;
    return true;
}
}  // namespace sim
