// Die Wolken (W-1 bis W-6). Bauplan in docs/WOLKEN.md und docs/LEVEL-W-1.md
// Aufwind: ein Blatt aus moor.cpp ohne Boden. Wer darin B hält, steigt und schwebt oben. Mit gehaltenem B gleitet er danach weiter, loslassen heißt fallen.
// Federn: fünf für alle zusammen. Jeder Absturz und jede Blase kostet eine, sind alle weg, geht es von vorn los
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float WIND_STEIGT = 6.2f, GLEITET = 2.1f;
constexpr int FEDER_RUHE = 30;  // fallen zwei im selben Augenblick, kostet das nur eine
}  // namespace
int Welt::windBei(V2 p, float rand) const {
    if (!plan.wolke) return -1;
    for (size_t k = 0; k < plan.blatt.size(); k++)
        if (plan.blatt[k].wind && laenge(plan.blatt[k].pos - p) < plan.blatt[k].r + rand) return int(k);
    return -1;
}
// Trägt ihn der Wind? Setzt vy, die Höhe rechnet inDerLuft. Falsch: Er fällt wie sonst
bool Welt::windTraegt(int i, bool haelt) {
    auto& p = sp[size_t(i)];
    if (!plan.wolke || !haelt || p.schlag || p.taucht || p.sturz > 0 || p.hagel > 0) return false;
    const int k = windBei(p.pos, .15f);
    if (k >= 0) {
        if (p.traegt != k + 1) melde(EA::WindTraegt, plan.blatt[size_t(k)].pos, float(i), El::Kein, {float(k), 0});
        p.traegt = k + 1, p.luft = std::max(p.luft, 1);
        const float will = std::clamp((WIND_HOCH - p.y) * 5, -2.f, WIND_STEIGT);
        p.vy += std::clamp(will - p.vy, -1.2f, 1.4f);
        p.gesaust = false, p.nochSaus = mehrSpurts(i);  // oben darf er wieder einmal sausen
        return true;
    }
    if (!p.traegt || p.vy > 0) return false;
    p.vy = std::max(p.vy - w.k.luft_schwer * DT, -GLEITET);
    return true;
}
void Welt::federWeg(V2 wo, int wer) {
    if (!plan.wolke || gewonnen || verloren || federRuhe > 0) return;
    federRuhe = FEDER_RUHE, federn--;
    melde(EA::FederWeg, wo, float(wer), El::Kein, {float(std::max(0, federn)), 0});
    if (federn <= 0) verloren = true, melde(EA::Neustart, {});
}
int Welt::wolkeWeit() const {
    const float lang = plan.ziel.x - plan.start.x;
    float weit = 0;
    for (auto& p : sp)
        if (p.aktiv) weit = std::max(weit, p.pos.x - plan.start.x);
    return gewonnen ? 100 : lang > 1 ? std::clamp(int(100 * weit / lang), 0, 99) : 0;
}
void Welt::federDazu(V2 wo) {
    if (!plan.wolke || federn >= FEDERN) return;
    federn++, melde(EA::FederDa, wo, float(federn));
}
// Seitenwind: kommt immer im gleichen Takt, erst rascheln Blätter vorbei, dann schiebt er. In der Luft kräftig, am Boden kaum
float Welt::boeBei(V2 p, float vor) const {
    for (auto& b : plan.boe) {
        if (p.x < b.a || p.x > b.b) continue;
        const float t = std::fmod(float(takt + b.ab) + vor, float(b.alle)) - float(b.alle - b.lang);
        return t < 0 ? 0 : b.dahin * std::min({1.f, t / 18, (float(b.lang) - t) / 18});
    }
    return 0;
}
void Welt::wolkeTakt() {
    if (!plan.wolke) return;
    if (!plan.boe.empty() && kampf < 0)
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!p.aktiv || nass[size_t(i)] || hopser.fliegt[size_t(i)] || p.z == SZ::Blase) continue;
            const float v = boeBei(p.pos);
            if (v == 0) continue;
            const V2 q = p.pos + V2{0, v * (p.y > .3f ? 2.3f : .5f) * (erwacht(i) ? VOLL_STEHT : 1.f) * DT};
            if (p.y > .3f || plan.uferBei(q) >= 0) p.pos = q;  // im Stehen weht er keinen hinunter
        }
}
void Welt::federnTakt() {  // nach den Gefahren, damit auch deren Blasen zählen
    if (!plan.wolke) return;
    federRuhe = std::max(0, federRuhe - 1);
    for (size_t n = 0; n < ereignisse.size(); n++) {  // melde() hängt hinten an, darum mit Nummer
        const auto e = ereignisse[n];
        if (e.art == EA::TeichPlumps || e.art == EA::Blase) federWeg(e.pos, int(e.wert));
    }
}
// ---------- Ballonspinne. zahl: 0 schwebt oben und zielt, 1 sinkt herab, 2 liegt auf dem Rücken, 3 steigt wieder, 4 sitzt unten ----------
namespace {
constexpr float SP_OBEN = 3.4f, SP_R = 1.45f;
constexpr int SP_RUHE[STUFEN] = {190, 140, 70, 60}, SP_SINKT[STUFEN] = {105, 90, 74, 62}, SP_LIEGT[STUFEN] = {230, 200, 170, 145}, SP_STEIGT = 60, SP_SITZT = 70;
}  // namespace
float spinneHoch(const Gegner& g) {
    const float u = std::clamp(float(g.frist) / float(std::max(1, g.zahl == 3 ? SP_STEIGT : g.dauer)), 0.f, 1.f);
    return g.zahl == 0 ? SP_OBEN : g.zahl == 1 ? SP_OBEN * (1 - u * u) : g.zahl == 3 ? SP_OBEN * u * (2 - u) : 0;
}
bool spinneOben(const Gegner& g) { return g.lebt && g.art == Art::Spinne && g.zahl != 2 && spinneHoch(g) > 1.3f; }
void Welt::spinne(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    const int st = int(stufe);
    g.frist++;
    auto steigt = [&] { g.zahl = 3, g.frist = 0, melde(EA::SpinneSteigt, g.pos, float(i)); };
    if (g.zahl == 2) {
        if (g.frist >= SP_LIEGT[st]) steigt();
        return;
    }
    if (g.zahl == 3) {
        if (g.frist >= SP_STEIGT) g.zahl = 0, g.frist = 0;
        return;
    }
    if ((g.zahl == 4 || (g.zahl == 1 && spinneHoch(g) < 1.5f)) && windBei(g.pos, .2f) >= 0) return steigt();  // der Wind pustet sie einfach wieder hoch
    if (g.zahl == 4) {
        if (g.frist >= SP_SITZT) steigt();
        return;
    }
    if (g.zahl == 1) {
        if (g.frist >= g.dauer) g.zahl = 4, g.frist = 0;
        return;
    }
    const V2 d = sp[size_t(ziel)].pos - g.pos;
    if (weit > .25f) g.pos = g.pos + norm(d) * std::min(laenge(d), lauftempo(g) * DT), g.blick = norm(d);
    bool haengt = false;  // nie zwei Eingewickelte zugleich
    for (auto& p : sp) haengt |= p.aktiv && p.fest > 0;
    for (auto& o : ge) haengt |= o.lebt && &o != &g && o.art == Art::Spinne && o.zahl == 1;
    if (haengt || g.frist < SP_RUHE[st] + i * 31 % 50 || (weit > .9f && g.frist < SP_RUHE[st] * 3) || !darfAngreifen()) return;
    g.zahl = 1, g.frist = 0, g.dauer = std::max(SP_SINKT[st], ansagezeit(a.ansage));
    if (auto* f = gefahr(GF::Kreis, g.pos, g.pos, SP_R, 0, g.dauer, 2, a.schaden, i)) f->haelt = true;
    melde(EA::SpinneSinkt, g.pos, float(i), El::Kein, {float(g.dauer), 0});
}
void Welt::spinnePlumpst(int i, int held) {
    auto& g = ge[size_t(i)];
    for (auto& f : gf)
        if (f.lebt && f.von == i) f.lebt = false;
    g.zahl = 2, g.frist = 0;
    if (held >= 0) gutschrift(held, 3);
    melde(EA::SpinnePlumpst, g.pos, float(i));
}
// Wahr: ging ins Leere. Oben trifft nur, wer selbst in der Luft ist (auch der Stampfer, der erst unten ankommt), schießt oder zaubert, dann reißt der Faden
bool Welt::spinneTreffer(int i, int held, Ha art) {
    auto& g = ge[size_t(i)];
    if (g.zahl == 2 || g.z == GZ::Entsteht) return false;
    if (art == Ha::Neben) return spinneOben(g);
    const bool hin = !spinneOben(g) || art != Ha::Nah || (held >= 0 && (sp[size_t(held)].y > .55f || sp[size_t(held)].schlag));
    if (!hin) {
        if (g.blitz <= 0) g.blitz = 6, melde(EA::SpinneZuHoch, g.pos, float(held));
        return true;
    }
    spinnePlumpst(i, held);
    return false;
}
// ---------- Wolkenwaage: Aufgabe für drei (Art 9) ----------
// Stehen alle drei auf ihrer Wolke, kippt der Balken, mal nach links, mal nach rechts. Wer unten ist, springt, dann kommt er wieder hoch.
// Ist der Balken gerade, gibt die Mitte mit Y Schwung. Dreimal, und die Wolkenbrücke ist da. Kippt er ganz, geht es von vorn los, ohne Feder
namespace {
constexpr float WA_TEMPO = .40f, WA_MEHR = .07f, WA_HOPP = .62f;
constexpr int WA_RUHE = 34;
}  // namespace
bool Welt::waageHeld(int i, const Eingabe& e) {  // in der Mitte gehört Y dem Schwung
    auto& s = waage;
    const bool y = e.sprung || e.hilf;
    const bool neu = y && !s.war[size_t(i)];
    s.war[size_t(i)] = y;
    if (s.wer[1] != i || !s.laeuft || sp[size_t(i)].z != SZ::Frei || blaseBei(i) >= 0) return false;  // einen Freund wecken geht vor
    s.druck[size_t(i)] |= neu;
    return y;
}
void Welt::waageTakt(int k) {
    auto& z = zwei[size_t(k)];
    auto& s = waage;
    s.t++, s.ruhe = std::max(0, s.ruhe - 1), s.stoss *= .93f;
    int da = 0;
    for (int g = 0; g < 3; g++) {
        const int alt = s.wer[size_t(g)];
        int neu = -1;
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = sp[size_t(i)];
            if (!p.aktiv || p.z == SZ::Blase || p.z == SZ::Haufen || nass[size_t(i)] || laenge(p.pos - waOrt(k, g)) > WA_R + (i == alt ? .35f : 0)) continue;
            if (neu < 0 || i == alt) neu = i;
        }
        if (neu >= 0 && alt < 0) melde(EA::ZweiFasst, waOrt(k, g), float(k), El::Kein, {float(da + 1), 9});
        s.wer[size_t(g)] = neu, da += neu >= 0;
    }
    if (da == 2 && spielerzahl() < 3) da = 3;  // nur im Testmodus: Zu zweit hält ein Glühwürmchen den freien Platz
    if (da < 3) {
        s.kipp *= .97f, s.laeuft = 0;
        if (++s.wartet > 4 * TAKT) s.schwung = 0;
        s.druck = {};
        return;
    }
    s.wartet = 0;
    if (!s.laeuft++) s.seite = zufall.n() % 2 ? 1.f : -1.f, s.ruhe = WA_RUHE, melde(EA::WaageLos, waOrt(k, 1), s.seite);
    if (s.laeuft > 50) s.kipp += s.seite * (WA_TEMPO + WA_MEHR * float(s.schwung)) * DT;
    for (int g = 0; g < 3; g += 2) {
        const int i = s.wer[size_t(g)];
        const float unten = (g ? 1.f : -1.f) * s.kipp;
        if (i < 0) {  // das Glühwürmchen
            if (unten > .62f) s.kipp -= (g ? 1.f : -1.f) * WA_HOPP, s.seite = g ? -1.f : 1.f, s.bereit = true;
            continue;
        }
        const bool hoch = sp[size_t(i)].z == SZ::Luft && sp[size_t(i)].y > .12f, ab = hoch && !s.oben[size_t(i)];
        s.oben[size_t(i)] = hoch;
        if (!ab || s.laeuft < 50) continue;
        const bool gut = unten > .12f;
        s.kipp = std::clamp(s.kipp - (g ? 1.f : -1.f) * (gut ? WA_HOPP : .3f), -1.2f, 1.2f);
        if (gut) s.seite = g ? -1.f : 1.f, s.bereit = true;
        melde(gut ? EA::WaageHopp : EA::WaageFalsch, waOrt(k, g), float(i));
    }
    const int m = s.wer[1];
    const bool drueckt = m >= 0 ? s.druck[size_t(m)] : s.gerade() && s.bereit && s.laeuft > 90;
    s.druck = {};
    if (drueckt && !s.ruhe && s.laeuft > 50) {
        s.ruhe = WA_RUHE;
        if (s.gerade() && s.bereit) s.schwung++, s.stoss = 1, s.bereit = false, melde(EA::WaageSchwung, waOrt(k, 1), float(m), El::Kein, {float(s.schwung), 0});
        else melde(EA::WaageFalsch, waOrt(k, 1), float(m));
    }
    if (std::fabs(s.kipp) >= 1) {
        melde(EA::WaageKippt, waOrt(k, s.kipp > 0 ? 2 : 0), s.kipp > 0 ? 1.f : -1.f);
        for (int i : s.wer)
            if (i >= 0) sp[size_t(i)].schub = V2{s.kipp > 0 ? 5.f : -5.f, 3.f};
        s.kipp = 0, s.schwung = 0, s.laeuft = 0, s.bereit = false;
        return;
    }
    if (s.schwung < WA_SCHWUNG) return;
    z.offen = true, z.t = 0, z.auf = 1, teamPunkte += 3;
    for (int i : s.wer)
        if (i >= 0) gutschrift(i, 10);
    s.laeuft = 0, s.wer = {-1, -1, -1}, s.druck = {};  // sonst gehört Y weiter der Waage
    melde(EA::ZweiOffen, plan.zwei[size_t(k)].ort, float(k), El::Kein, {9, 0});
}
// Menschen stehen, wo sie wollen, die Computerfreunde nehmen, was frei bleibt, die Mitte zuletzt
bool Welt::waageComputer(int i, int k, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& s = waage;
    e = Eingabe{};
    std::array<int, 3> wem{-1, -1, -1};
    for (int g = 0; g < 3; g++)
        if (const int j = s.wer[size_t(g)]; j >= 0 && !sp[size_t(j)].computer) wem[size_t(g)] = j;  // Menschen zuerst, die anderen räumen ihren Platz
    for (int runde = 0; runde < 2; runde++) {
        for (int g = 0; g < 3 && runde; g++)  // wer schon steht, bleibt stehen, sonst rennen sie sich beim Tauschen um
            if (const int j = s.wer[size_t(g)]; wem[size_t(g)] < 0 && j >= 0 && !std::count(wem.begin(), wem.end(), j)) wem[size_t(g)] = j;
        for (int n = 0; n < MAX_SPIELER; n++) {
            const auto& o = sp[size_t(n)];
            if (!o.aktiv || o.z == SZ::Blase || o.computer != (runde == 1) || std::count(wem.begin(), wem.end(), n)) continue;
            int best = -1;
            float nah = runde ? 1e9f : 3;
            for (int g : {0, 2, 1})
                if (const float d = laenge(o.pos - waOrt(k, g)) + (runde && g == 1 ? 50.f : 0.f); wem[size_t(g)] < 0 && d < nah) nah = d, best = g;
            if (best >= 0) wem[size_t(best)] = n;
        }
    }
    for (int g = 0; g < 3; g++) {
        if (wem[size_t(g)] != i) continue;
        const V2 d = waOrt(k, g) - p.pos;
        if (laenge(d) > .5f) e.weg = norm(d) * std::min(1.f, .3f + laenge(d));
        if (laenge(d) > WA_R || !s.laeuft) return true;
        const float zf = float((uint32_t(takt / 40) * 7919u + uint32_t(i) * 104729u) % 100) / 100;  // mal früher, mal später
        const float unten = (g ? 1.f : -1.f) * s.kipp;
        if (g != 1) e.hoch = p.z == SZ::Frei && unten > .5f + .45f * (zf - .5f) * (1.3f - koennen) && takt % 8 < 3;
        else e.hilf = s.gerade() && s.bereit && !s.ruhe && zf < .3f + koennen * .6f && takt % 12 < 3;
        return true;
    }
    const V2 d = waOrt(k, 1) + V2{0, 4.2f} - p.pos;  // der Vierte schaut zu
    if (laenge(d) > 1) e.weg = norm(d);
    return true;
}
// Computerfreund im Wind: hochsteigen, dann mit B zum nächsten Halt und dort loslassen
bool Welt::windComputer(int i, int dort, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const int n = int(plan.blatt.size()), in = windBei(p.pos, .1f), hier = in >= 0 ? in : p.traegt - 1;
    if (hier < 0) return false;
    auto weit = [&](int a, int b) { return int(plan.netz[size_t(a)][size_t(b)]); };
    int zum = -1;
    float nah = 1e9f;
    V2 z{};
    for (int k = 0; k < n + plan.ufer; k++) {
        if (k == hier || weit(hier, k) != 1 || weit(k, dort) >= weit(hier, dort)) continue;
        const V2 q = k < n ? plan.blatt[size_t(k)].pos : uferPunkt(k - n, p.pos, .7f);
        if (const float l = laenge(q - p.pos); l < nah) nah = l, zum = k, z = q;
    }
    if (zum < 0) {  // hier gibt es nichts weiter: Mitte halten
        e.weg = (plan.blatt[size_t(hier)].pos - p.pos) * .5f, e.hoch = true;
        return true;
    }
    e.hoch = true;
    if (in >= 0 && p.y < WIND_HOCH - .5f) {
        const V2 d = plan.blatt[size_t(in)].pos - p.pos;
        e.weg = laenge(d) > .3f ? norm(d) * .5f : V2{};
        return true;
    }
    bool weht = false;  // Weht es gleich quer, wartet er oben in der Mitte, bis die Böe vorbei ist
    for (int v = 0; v <= 75 && in >= 0; v += 15) weht |= std::fabs(boeBei(p.pos, float(v))) > .2f;
    if (weht) {
        e.weg = (plan.blatt[size_t(in)].pos - p.pos) * .8f;
        return true;
    }
    const V2 d = z - p.pos;
    const bool drueber = zum < n ? !plan.blatt[size_t(zum)].wind && laenge(d) < plan.blatt[size_t(zum)].r - .35f : plan.uferBei(p.pos) == zum - n && laenge(d) < .5f;
    e.weg = laenge(d) > .15f ? norm(d) * std::min(1.f, .3f + laenge(d)) : V2{};
    if (drueber) e.hoch = false;
    return true;
}
}  // namespace sim
