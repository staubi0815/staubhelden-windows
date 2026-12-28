// Tauziehen mit dem alten Baumriesen beim Wechsel zur zweiten Hälfte: einmal Y packt das Wurzelseil, danach zieht A, wenn er schnauft.
// Y bleibt nicht gedrückt: Y und A liegen unter demselben Daumen
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
// je Schwierigkeit: so viel holt er je Runde, so lange schnauft er, so nah beieinander zählt als gemeinsam
static constexpr float HOLT[STUFEN] = {.03f, .05f, .065f, .09f};
static constexpr int SCHNAUFT[STUFEN] = {100, 78, 58, 46}, GEMEINSAM[STUFEN] = {45, 28, 20, 18};
static constexpr int NACH = 5;  // so oft lohnt es sich, weiter zu ziehen. Beim Tauziehen drückt jeder schnell hintereinander
static constexpr int KULANZ = 14;  // kurz zu spät ist noch kein Fehler
bool Welt::tauLaeuft() const { return bossKampf() && boss.z == BZ::Zieht && tau.z != TZ::Aus; }
V2 Welt::tauPlatz(int k) const {
    const auto& g = ge[boss.vorn()];
    return g.pos + V2{k % 2 ? .62f : -.62f, g.dick + 3.1f + k * 1.15f + tau.zug * 1.5f};
}
int Welt::tauFrei(int i) const {  // nächster freier Griff in Reichweite
    int best = -1;
    float nah = 1.9f;
    for (int k = 0; k < MAX_SPIELER; k++) {
        bool belegt = false;
        for (int q = 0; q < MAX_SPIELER; q++) belegt |= q != i && tau.platz[q] == k;
        if (const float l = laenge(tauPlatz(k) - sp[i].pos); !belegt && l < nah) nah = l, best = k;
    }
    return best;
}
// So viele ziehen mit. Wer in einer Blase steckt oder seit drei Runden nur zuschaut, zählt nicht
int Welt::tauAlle() const {
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        n += sp[i].aktiv && sp[i].z != SZ::Blase && (tau.platz[i] >= 0 || tau.runde - tau.zuletzt[i] < 3);
    return std::max(1, n);
}
void Welt::tauStarten() {
    tau = Tau{};
    tau.z = TZ::Da, tau.dauer = 130;
    bossZustand(BZ::Zieht);
    melde(EA::TauDa, ge[boss.vorn()].pos);
}
void Welt::tauRuck(int i) {
    auto& p = sp[i];
    if (tau.z == TZ::Schnauft) {
        const int alle = tauAlle();
        if (tau.ruck[i]) {
            if (tau.nach[i] >= NACH) return;
            tau.nach[i]++, tau.zugT[i] = tau.t, tau.zug += .022f / float(alle);
            return melde(EA::TauRuck, p.pos, float(i), El::Kein, {1, 0});
        }
        tau.ruck[i] = tau.zugT[i] = std::max(1, tau.t);
        tau.zug += .17f / alle;
        melde(EA::TauRuck, p.pos, float(i));
        int zogen = 0, erster = 1 << 20;
        for (int q = 0; q < MAX_SPIELER; q++)
            if (tau.ruck[q]) zogen++, erster = std::min(erster, tau.ruck[q]);
        // Allein zählt, wer schnell ist. Zu mehreren, wer im selben Augenblick zieht
        if (zogen >= alle && !tau.gemeinsam && tau.t - (alle > 1 ? erster : 0) <= GEMEINSAM[int(stufe)]) {
            tau.gemeinsam = true;
            tau.zug += .11f;
            for (int q = 0; q < MAX_SPIELER; q++)
                if (tau.ruck[q]) gutschrift(q, 3);
            melde(EA::TauGemeinsam, tauPlatz(1), float(alle));
        }
        return;
    }
    if (tau.z != TZ::Stemmt || tau.t < KULANZ) return;
    if (tau.frueh[i]) return;  // je Runde nur einmal
    tau.frueh[i] = true;
    tau.zug -= .04f / tauAlle();
    if (stufe < Stufe::Schwer) return melde(EA::TauRutscht, p.pos, float(i), El::Kein, {1, 0});  // nur zu früh, er hält sich fest
    tau.platz[i] = -1;  // zieht gegen seine ganze Kraft und rutscht aus
    tau.rutscht[i] = 48, tau.wieder[i] = true;
    p.schub = {p.pos.x < tauPlatz(0).x + .62f ? -3.f : 3.f, 2.f};
    melde(EA::TauRutscht, p.pos, float(i));
}
bool Welt::tauHeld(int i, const Eingabe& e, bool neuA) {
    auto& p = sp[i];
    if (!tauLaeuft() || p.z != SZ::Frei || p.fest > 0) {
        tau.platz[i] = -1, tau.wieder[i] = false;
        return false;
    }
    if (tau.rutscht[i] > 0) {
        tau.rutscht[i]--;
        p.pos = p.pos + p.schub * DT, p.schub = p.schub * .9f;
        imFeld(p.pos, .5f);
        p.laeuft = p.rennt = false, p.ladung = 0;
        return true;
    }
    if (tau.platz[i] < 0) {
        if (!e.sprung && !tau.wieder[i]) return false;  // wer ausgerutscht ist, packt von selbst wieder an
        const int k = tauFrei(i);
        tau.wieder[i] = false;
        if (k < 0) return false;
        tau.platz[i] = k;
        melde(EA::TauPackt, p.pos, float(i));
    }
    const V2 d = tauPlatz(tau.platz[i]) - p.pos;
    const float l = laenge(d);
    p.pos = l < .09f ? p.pos + d : p.pos + d * (.09f / l);
    p.blick = norm(ge[boss.vorn()].pos - p.pos);
    p.schub = {}, p.laeuft = p.rennt = false, p.ladung = 0, p.stein = false;
    if (neuA) tauRuck(i);
    return true;
}
void Welt::tauSpiel() {
    auto& t = tau;
    const int s = int(stufe), alle = tauAlle();
    const V2 riese = ge[boss.vorn()].pos;
    t.t++;
    int haelt = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv || sp[i].z != SZ::Frei) t.platz[i] = -1;
        if (t.platz[i] >= 0) haelt++, t.zuletzt[i] = t.runde;
    }
    if (takt % 30 == 0)  // sein Gefolge staunt nur: Wer am Seil hängt, kann weder weichen noch zuschlagen
        for (int g = 0; g < MAX_GEGNER; g++)
            if (ge[size_t(g)].lebt && int(ge[size_t(g)].art) < ARTEN) betaeube(g, 60);
    auto weiter = [&](TZ z, int dauer) { t.z = z, t.t = 0, t.dauer = dauer; };
    auto stemmt = [&] {
        t.runde++;
        t.frueh.fill(false);
        weiter(TZ::Stemmt, 80 + int(zufall.f(0, stufe == Stufe::Leicht ? 40 : 80)));
        melde(EA::TauStemmt, riese, float(t.runde));
    };
    switch (t.z) {
        case TZ::Aus:
            break;
        case TZ::Da:  // das Seil liegt da. Los geht es, sobald alle anpacken, spätestens nach einer Weile
            if (t.t >= t.dauer && (haelt == alle || t.t > 420)) stemmt();
            break;
        case TZ::Stemmt: {
            const float fehlt = 1 - float(haelt) / alle, muede = t.runde > 9 ? 1 + (t.runde - 9) * .5f : 1;
            t.zug -= HOLT[s] * (1 + (alle == 2 ? .5f : 1.4f) * fehlt) * muede / t.dauer;
            if (t.t < t.dauer) break;
            t.ruck.fill(0), t.nach.fill(0), t.gemeinsam = false;
            weiter(TZ::Schnauft, SCHNAUFT[s]);
            melde(EA::TauSchnauft, riese);
            break;
        }
        case TZ::Schnauft:
            if (t.t >= t.dauer) stemmt();
            break;
    }
    t.zug = std::clamp(t.zug, -1.f, 1.f);
    t.zeigt += (t.zug - t.zeigt) * .12f;
    if (t.zug < 1 && t.zug > -1) return;
    const bool sieg = t.zug >= 1;
    t.z = TZ::Aus;
    wurzelnWeg();
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (t.platz[i] >= 0) {
            if (sieg) gutschrift(i, 15);
            sp[i].schub = {0, sieg ? 3.f : 9.f};
        }
        t.platz[i] = -1;
    }
    melde(sieg ? EA::TauGewonnen : EA::TauVerloren, riese);
    if (sieg) {  // er plumpst um: lange Zeit zum Draufhauen
        bossKo();
    } else {  // das Seil ist weg: Die Aufgabe kommt noch einmal, aber ohne Tauziehen
        boss.panzer.fertig = 0, boss.panzer.seit = boss.panzer.ohne = 0, boss.zahl = 0;
        bossZustand(BZ::Laeuft, 50);
    }
}
bool Welt::tauComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    if (!tauLaeuft() || p.z != SZ::Frei || p.fest > 0) return false;
    e = Eingabe{};
    int k = tau.platz[i];
    if (k < 0) {
        int vor = 0;  // reihum: der wievielte Held bin ich
        for (int q = 0; q < i; q++) vor += sp[q].aktiv;
        k = vor;
        for (int q = 0; q < MAX_SPIELER; q++)
            if (q != i && tau.platz[q] == k) k = tauFrei(i) >= 0 ? tauFrei(i) : k;
        const V2 d = tauPlatz(k) - p.pos;
        if (laenge(d) > .8f) {
            e.weg = norm(d);
            return true;
        }
    }
    e.sprung = true;
    const int wuerfel = (tau.runde * 37 + i * 53 + tau.runde * i * 11) % 100;  // jeder ist mal schneller, mal langsamer
    if (tau.z == TZ::Schnauft && !tau.ruck[i]) {
        const int reagiert = 10 + int((1 - koennen) * (18 + wuerfel * .55f));
        e.angriff = tau.t > reagiert && takt % 6 < 3;
    }
    if (tau.z == TZ::Stemmt && wuerfel < (1 - koennen) * 26 && tau.t > 30 && tau.t < 34) e.angriff = true;
    return true;
}
}  // namespace sim
