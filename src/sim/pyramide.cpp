// 7-4 „Die Pyramide". Bauplan in docs/LEVEL-7-4.md
// Wickelmumie: Von vorn halten ihre Binden viel aus. Hinter ihr schleift ein loses Bandende. Wer Y hält und zieht, lässt sie sich drehen wie einen Kreisel:
// Sie haut ihre Freunde um, danach ist sie ausgewickelt, ihr ist schwindlig, und jeder Treffer zählt doppelt
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float KREISEL_TEMPO = 9, BAND_WEIT = 8, BAND_BREIT = .5f, UMARMT = 7.4f, ZIEH_R = 1.35f, KREISEL_R = 1.5f;
constexpr int UMARMT_DAUER = 40, STOLPERT[STUFEN] = {110, 90, 74, 62}, KREISELT = 84, SCHWINDLIG[STUFEN] = {260, 215, 180, 150}, MUMIE_RUHE[STUFEN] = {120, 95, 75, 58};

// ---------- Wickelmumie ----------
// zahl: 0 schlurft, 1 wirft ein Band, 2 rennt mit offenen Armen los, 3 liegt über dem eigenen Band, 4 dreht sich, 5 ausgewickelt und schwindlig
V2 mumieEnde(const Gegner& g) { return g.pos - g.blick * 1.55f; }
bool mumieZiehbar(const Gegner& g) {
    return g.lebt && g.art == Art::Mumie && g.zahl < 4 && !g.flach && (g.z == GZ::Laeuft || g.z == GZ::Pause || g.z == GZ::Ansage || g.z == GZ::Betaeubt);
}
void Welt::mumie(int i, int ziel, float weit) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    if (g.zahl == 5) melde(EA::MumieWickelt, g.pos, float(i)), g.frist = 0;  // hat sich wieder eingewickelt
    g.zahl = 0, g.rutscht = false;
    const V2 dort = sp[size_t(ziel)].pos, d = norm((level && kampf < 0 ? wegZu(g.pos, dort) : dort) - g.pos);
    if (g.rad <= 0) g.blick = norm(g.blick + d * .06f);  // langsam: Wer flink ist, kommt allein nach hinten. Zieht jemand am Band, geht gar nichts mehr
    const bool vorn = punkt(g.blick, d) > .9f;
    if (++g.frist > MUMIE_RUHE[int(stufe)] + i * 23 % 40 && vorn && g.rad <= 0 && darfAngreifen() && gerade(g.pos, dort)) {
        if (weit < a.reichweite) {  // auch ganz nah, sonst wäre neben ihr der sicherste Platz
            g.frist = 0, g.z = GZ::Ansage, g.t = 0, g.zahl = 2, g.dauer = std::max(40, ansagezeit(a.ansage));
            g.blick = d, g.von = g.pos, g.nach = g.pos + d * (UMARMT * UMARMT_DAUER * DT), g.radTraf = 0;
            if (auto* f = gefahr(GF::Bahn, g.von, g.nach, 0, .8f, g.dauer, UMARMT_DAUER, 0, i)) f->zeigt = true;
            return void(melde(EA::MumieArme, g.pos, float(i)));
        }
        if (weit < BAND_WEIT && sp[size_t(ziel)].fest <= 0) {
            g.frist = 0, g.z = GZ::Ansage, g.t = 0, g.zahl = 1, g.dauer = std::max(44, ansagezeit(a.ansage));
            g.blick = d, g.von = g.pos, g.nach = g.pos + d * BAND_WEIT;
            if (auto* f = gefahr(GF::Bahn, g.von, g.nach, 0, BAND_BREIT, g.dauer, 5, 0, i)) f->haelt = true;
            return void(melde(EA::MumieHolt, g.pos, float(i), El::Kein, g.nach));
        }
    }
    if (weit > 1.3f) g.pos = g.pos + d * (lauftempo(g) * (g.rad > 0 ? .3f : 1.f) * DT);
}
void Welt::mumieSagtAn(int i) {
    auto& g = ge[size_t(i)];
    const auto& a = w.gegner[size_t(g.art)];
    if (g.zahl == 1) {
        if (g.t == g.dauer) melde(EA::MumieBand, g.pos, float(i), El::Kein, g.nach);
        if (g.t >= g.dauer + 5) g.z = GZ::Pause, g.t = 0, g.dauer = a.pause;
        return;
    }
    if (g.t < g.dauer) return;
    if (g.t == g.dauer) melde(EA::MumieRennt, g.pos, float(i));
    const V2 vor = g.pos + g.blick * (UMARMT * DT);
    const bool wand = !begehbar(vor, .5f);
    if (!wand) g.pos = vor;
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& p = sp[size_t(k)];
        if (!p.aktiv || p.z == SZ::Blase || (g.radTraf >> k & 1) || p.y > .9f || laenge(p.pos - g.pos) > 1.05f) continue;
        g.radTraf |= 1 << k;
        schadeSpieler(k, a.schaden, g.pos, i);
        if (g.z != GZ::Ansage) return;  // am Schild abgeprallt
    }
    if (wand || g.t >= g.dauer + UMARMT_DAUER) g.z = GZ::Pause, g.t = 0, g.dauer = STOLPERT[int(stufe)], g.zahl = 3, melde(EA::MumieStolpert, g.pos, float(i));
}
bool Welt::mumieHeld(int i, const Eingabe& e) {  // Y halten: am Bandende ziehen
    auto& p = sp[size_t(i)];
    p.zieht = -1;
    if (p.z != SZ::Frei || !(e.sprung || e.hilf) || p.last >= 0 || p.y > .3f || p.kraft == Kr::Riese || blaseBei(i) >= 0) return false;
    float nah = ZIEH_R;
    for (int k = 0; k < MAX_GEGNER; k++)
        if (mumieZiehbar(ge[size_t(k)]))
            if (const float l = laenge(mumieEnde(ge[size_t(k)]) - p.pos); l < nah) nah = l, p.zieht = k;
    if (p.zieht < 0) return false;
    const auto& g = ge[size_t(p.zieht)];
    p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1;
    p.blick = norm(g.pos - p.pos);
    p.pos = p.pos + (mumieEnde(g) - g.blick * .35f - p.pos) * .12f;  // bleibt am Band hängen
    p.stemmt = 2;
    return true;
}
bool Welt::kreiselZiel(int i, V2& hin, float kos) const {
    const auto& g = ge[size_t(i)];
    const V2 vorn = hin;
    float nah = 7;
    for (int k = 0; k < MAX_GEGNER; k++)
        if (const auto& o = ge[size_t(k)]; k != i && o.lebt && !steht(o.art) && int(o.art) < ARTEN && !dahin(o) && o.z != GZ::Entsteht && o.z != GZ::Betaeubt)
            if (const V2 d = o.pos - g.pos; laenge(d) < nah && punkt(norm(d), vorn) > kos) nah = laenge(d), hin = norm(d);
    return nah < 7;
}
void Welt::mumienTakt() {
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = ge[size_t(i)];
        if (!g.lebt || g.art != Art::Mumie) continue;
        if (g.zahl == 4) {  // Kreisel
            if (g.z != GZ::Pause) {
                g.zahl = 0;
                continue;
            }
            const V2 vor = g.pos + g.von * DT;
            if (begehbar(vor, .55f)) g.pos = vor;
            else g.von = g.von * -.8f;
            V2 hin = norm(g.von);  // sucht sich den Nächsten, der noch steht
            if (kreiselZiel(i, hin, .1f)) g.von = norm(g.von + hin * .9f) * laenge(g.von);
            g.von = g.von * .987f, g.blick = dreht(g.blick, .5f);
            for (int k = 0; k < MAX_GEGNER; k++) {
                auto& o = ge[size_t(k)];
                if (k == i || !o.lebt || steht(o.art) || int(o.art) >= ARTEN || dahin(o) || o.flach || o.gekickt || o.z == GZ::Entsteht || o.blitz > 0 || (o.art == Art::Mumie && o.zahl >= 4) || abstand(o, g.pos) > KREISEL_R) continue;
                schadeGegner(k, 3, norm(o.pos - g.pos), 10, g.geschubst, Ha::Knall);
                if (o.lebt && !schwer(o.art)) betaeube(k, 80);
            }
            if (g.t < g.dauer) continue;
            betaeube(i, SCHWINDLIG[int(stufe)]);
            g.z = GZ::Betaeubt, g.zahl = 5, g.von = {};
            melde(EA::MumieFrei, g.pos, float(i));
            continue;
        }
        if (g.zahl == 5 && g.z != GZ::Betaeubt && g.z != GZ::Laeuft) g.zahl = 0;
        int zieht = 0, wer = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (const auto& p = sp[size_t(k)]; p.aktiv && p.z == SZ::Frei && p.zieht == i && p.stemmt > 0) zieht++, wer = k;
        if (!zieht || !mumieZiehbar(g)) {
            g.rad = mumieZiehbar(g) ? std::max(0.f, g.rad - .012f) : 0;
            continue;
        }
        if (g.rad <= 0) melde(EA::MumieZieht, mumieEnde(g), float(wer));
        g.rad += zieht > 1 ? .042f : .024f;
        if (g.rad < 1) continue;
        for (auto& f : gf)
            if (f.von == i) f.lebt = false;
        g.rad = 0, g.zahl = 4, g.z = GZ::Pause, g.t = 0, g.dauer = KREISELT, g.rutscht = false, g.schub = {}, g.geschubst = wer;
        V2 fort = g.blick;  // vom Ziehenden weg, mitten in ihre Freunde
        kreiselZiel(i, fort, .2f);
        g.von = fort * KREISEL_TEMPO;
        for (auto& p : sp)
            if (p.zieht == i) p.zieht = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (sp[size_t(k)].aktiv && laenge(sp[size_t(k)].pos - mumieEnde(g)) < 2) gutschrift(k, 5);
        melde(EA::MumieDreht, g.pos, float(i));
    }
}
float mumieHaelt(const Gegner& g, V2 richtung) {  // so viel von einem Treffer kommt durch die Binden
    if (g.zahl == 5) return 2;
    if (g.zahl == 3) return 1;
    return punkt(norm(richtung), g.blick) < -.15f ? .22f : .5f;
}
// Einer lenkt sie ab, ein anderer läuft außen herum nach hinten und zieht
bool Welt::mumieComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    if (kampf < 0 || spiel.art != SA::Keins || p.z == SZ::Blase || p.z == SZ::Luft || p.fest > 0 || p.last >= 0) return false;
    if ((takt / 120 * 37 + i * 61) % 100 >= int(35 + 60 * koennen)) return false;
    for (int k = 0; k < MAX_GEGNER; k++) {
        const auto& g = ge[size_t(k)];
        if (!mumieZiehbar(g) || laenge(g.pos - p.pos) > 11) continue;
        int bester = -1, vorn = -1;
        float nah = 1e9f, davor = 1e9f;
        for (int s = 0; s < MAX_SPIELER; s++)
            if (const auto& q = sp[size_t(s)]; q.aktiv && q.z != SZ::Blase)
                if (const float l = laenge(q.pos - g.pos); l < davor) davor = l, vorn = s;
        for (int s = 0; s < MAX_SPIELER; s++) {
            const auto& q = sp[size_t(s)];
            if (!q.aktiv || q.z == SZ::Blase || q.fest > 0) continue;
            const float l = laenge(mumieEnde(g) - q.pos) + (s == vorn && g.zahl != 3 && spielerzahl() > 1 ? 4.f : 0.f) + (q.computer ? 0.f : 1.5f);
            if (l < nah) nah = l, bester = s;
        }
        if (bester != i) continue;
        const V2 hin = mumieEnde(g) - p.pos;
        if (laenge(hin) < 1.f) return e.hilf = true, true;
        const V2 ab = p.pos - g.pos;
        if (punkt(norm(ab), g.blick) > -.3f && laenge(ab) < 4) {  // außen herum
            const V2 quer{ab.z, -ab.x};
            const V2 t = norm(punkt(quer, hin) >= 0 ? quer : quer * -1.f);
            e.weg = norm(t + norm(ab) * (laenge(ab) < 2.2f ? .7f : 0.f));
        } else
            e.weg = norm(hin);
        if (laenge(hin) > 5) e.renn = true;
        return true;
    }
    return false;
}
// ---------- Freundeswurf ----------
// Ein Graben, zu breit zum Springen. Am Handabdruck hebt Y einen Freund hoch, Loslassen wirft ihn hinüber. Drüben dreht er die Kurbel, und die Brücke kommt
constexpr int WURF_AB = 16;  // kürzer hält ihn niemand, damit man auch beim Antippen sieht, was passiert
bool Welt::wurfDrueben(int k, V2 p) const {
    const auto& q = plan.zwei[size_t(k)];
    const V2 d = norm(q.ort - q.griff[0]);
    return punkt(p - q.ort, d) > 0 && laenge(p - q.ort) < 16;
}
int Welt::wurfTraegt(int i) const {
    for (auto& z : zwei)
        if (z.traeger == i) return z.last;
    return -1;
}
int Welt::wurfGetragen(int i) const {
    for (auto& z : zwei)
        if (z.last == i) return z.traeger;
    return -1;
}
float Welt::wurfHoch(int i) const {  // so hoch hängt er gerade über dem Boden
    for (auto& z : zwei)
        if (z.last == i) return WURF_HOCH * std::min(1.f, float(z.hebt) / 9);
    if ((plan.zwei.empty() && plan.gabel.empty() && plan.blatt.empty()) || (spiel.art != SA::Keins && !bsLaeuft() && !zpLaeuft()) || !hopser.fliegt[size_t(i)] || hopser.weg[size_t(i)]) return 0;
    const float u = float(hopser.fliegt[size_t(i)]) / float(std::max(1, hopser.dauer[size_t(i)]));
    return hopsBogen(i) + (std::none_of(plan.zwei.begin(), plan.zwei.end(), [](auto& z) { return z.art == 2; }) || spiel.art != SA::Keins ? 0 : WURF_HOCH * (1 - u));
}
int Welt::wurfFreund(int k, int i) const {  // wen könnte er jetzt hochheben
    int b = -1;
    float nah = 2.2f;
    for (int s = 0; s < MAX_SPIELER; s++) {
        const auto& q = sp[size_t(s)];
        if (s == i || !q.aktiv || q.z != SZ::Frei || q.y > .4f || q.last >= 0 || q.sinkt || q.graebt || hopser.fliegt[size_t(s)] || zwei[size_t(k)].last == s || wurfDrueben(k, q.pos)) continue;
        if (const float l = laenge(q.pos - sp[size_t(i)].pos); l < nah) nah = l, b = s;
    }
    return b;
}
void Welt::wurfWirft(int k) {
    auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    const int i = z.traeger, wen = z.last;
    z.traeger = z.last = -1, z.letzt = i, z.hebt = 0;
    const V2 d = norm(q.ort - q.griff[0]);
    hopsen(wen, q.ort * 2.f - q.griff[0] + V2{-d.z, d.x} * (.5f * float(wen % 2)), WURF_LUFT);
    sp[size_t(wen)].blick = sp[size_t(i)].blick = d;
    gutschrift(i, 3), gutschrift(wen, 3);
    melde(EA::WurfFliegt, sp[size_t(i)].pos, float(wen), El::Kein, {float(i), 0});
}
bool Welt::wurfHeld(int i, const Eingabe& e, bool neuY, bool neuH) {
    auto& p = sp[size_t(i)];
    for (int k = 0; k < int(zwei.size()) && k < int(plan.zwei.size()); k++) {
        auto& z = zwei[size_t(k)];
        const auto& q = plan.zwei[size_t(k)];
        if (q.art != 2) continue;
        const V2 d = norm(q.ort - q.griff[0]);
        if (z.last == i) {  // wird getragen. Mit B springt er wieder herunter
            const auto& o = sp[size_t(z.traeger)];
            p.pos = p.pos + (o.pos - p.pos) * std::min(1.f, float(z.hebt) / 9), p.blick = d, p.z = SZ::Frei, p.y = p.vy = 0, p.t = 0, p.laeuft = p.rennt = p.halten = false, p.ladung = 0, p.schub = p.gleit = {};
            if (!neuH) return true;
            z.last = z.traeger = -1, z.hebt = 0;
            hopsen(i, q.griff[0] - d * 1.8f, 22);
            return melde(EA::WurfAb, p.pos, float(i)), true;
        }
        if (z.traeger == i) {
            p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.blick = d, p.rettet = p.oeffnet = -1;
            const bool haelt = e.sprung || e.hilf;
            if (++z.hebt < WURF_AB || (haelt && z.hebt < WURF_HAELT)) return true;
            return wurfWirft(k), true;
        }
        if (z.offen || kampf >= 0 || !neuY || p.z != SZ::Frei || p.y > .3f || p.last >= 0 || z.traeger >= 0 || blaseBei(i) >= 0 || laenge(p.pos - q.griff[0]) > 1.6f) continue;
        const int wen = wurfFreund(k, i);
        if (wen < 0) continue;
        z.traeger = i, z.last = wen, z.hebt = 0;
        melde(EA::WurfHebt, p.pos, float(i), El::Kein, {float(wen), 0});
        return true;
    }
    return false;
}
void Welt::wurfTakt(int k) {
    auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    if (z.traeger >= 0) {  // einer von beiden ist nicht mehr da
        const auto &a = sp[size_t(z.traeger)], &b = sp[size_t(z.last)];
        if (!a.aktiv || !b.aktiv || a.z != SZ::Frei || b.z == SZ::Blase) z.traeger = z.last = -1, z.hebt = 0;
    }
    const bool vorher = z.wer[1] >= 0;
    z.wer = {z.traeger, -1};
    bool drueben = false, hier = false;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = sp[size_t(i)];
        if (!p.aktiv || p.z == SZ::Blase || hopser.fliegt[size_t(i)]) continue;
        const bool da = wurfDrueben(k, p.pos);
        drueben |= da, hier |= laenge(p.pos - q.griff[0]) < 2 || (q.art == 4 && laenge(p.pos - q.wippe()) < 2.5f);
        if (da && p.stemmt > 0 && laenge(p.pos - q.griff[1]) < 1.6f) z.wer[1] = i;
    }
    if ((hier || drueben) && z.wer[1] < 0) z.geduld++;  // auch wenn drüben einer die Kurbel nicht findet
    const bool hilft = z.geduld > 60 * TAKT && z.wer[1] < 0;  // ein Glühwürmchen dreht die Kurbel
    if (hilft && !z.wurm) z.wurm = true, melde(EA::ZweiWurm, q.griff[1]);
    if (z.wer[1] >= 0 && !vorher) melde(EA::KurbelDreht, q.griff[1], float(z.wer[1]));
    if (z.wer[1] >= 0 || hilft) z.auf += 1.f / 75;
    if (z.auf < 1) return;
    z.auf = 1, z.offen = true, z.t = 0, z.traeger = z.last = -1;
    teamPunkte += 2;
    for (int i : {z.letzt, z.wer[1]})
        if (i >= 0) gutschrift(i, 6);
    melde(EA::ZweiOffen, q.ort, float(k), El::Kein, {float(q.art), 0});
}
// Steht der Mensch am Handabdruck, kommt der Computerfreund und lässt sich heben. Drückt der Mensch nicht, hebt er selbst
bool Welt::wurfComputer(int i, int k, Eingabe& e) const {
    const auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    const auto& p = sp[size_t(i)];
    const V2 d = norm(q.ort - q.griff[0]), quer{-d.z, d.x};
    auto lauf = [&](V2 hin, float reicht) {
        const V2 l = hin - p.pos;
        if (laenge(l) > reicht) e.weg = norm(l) * std::min(1.f, .35f + laenge(l));
        return laenge(l) <= reicht;
    };
    e = Eingabe{};
    if (z.last == i) return true;
    if (z.traeger == i) return e.hilf = z.hebt < 42, true;
    if (wurfDrueben(k, p.pos)) {
        if (lauf(q.griff[1], .7f)) e.hilf = true;
        return true;
    }
    bool drueben = z.traeger >= 0;
    int mensch = -1, a = -1, b = -1;
    float nm = 3.4f;
    for (int s = 0; s < MAX_SPIELER; s++) {
        const auto& o = sp[size_t(s)];
        if (!o.aktiv || o.z == SZ::Blase) continue;
        drueben |= wurfDrueben(k, o.pos) || hopser.fliegt[size_t(s)];
        if (const float l = laenge(o.pos - q.griff[0]); !o.computer && l < nm) nm = l, mensch = s;
        if (o.computer) (a < 0 ? a : b < 0 ? b : s) = s;  // die ersten zwei kümmern sich
    }
    const V2 warte = q.griff[0] - d * 3.4f + quer * (float(i) * 1.3f - 2.f);
    if (drueben) return lauf(warte, .6f), true;
    const int letzt = k > 0 ? zwei[size_t(k - 1)].letzt : -1;  // es wird abgewechselt
    if (mensch >= 0) {
        const auto& m = sp[size_t(mensch)];
        if (a != i) return lauf(warte, .6f), true;
        if (m.laeuft || takt - m.regt < (letzt == mensch ? 60 : 130)) return lauf(m.pos - d * 1.1f + quer * .5f, .5f), true;  // lässt sich gern heben
        if (lauf(q.griff[0], 1.2f) && wurfFreund(k, i) == mensch) e.hilf = takt % 6 < 3;  // er wartet wohl darauf, dass ihn jemand hebt
        return true;
    }
    const bool andere = std::any_of(sp.begin(), sp.end(), [&](auto& o) { return o.aktiv && o.z != SZ::Blase && !o.computer && laenge(o.pos - q.griff[0]) < 14; });
    if (!andere && b < 0 && i == a) return lauf(q.griff[0], .7f), true;  // ganz allein: Er wartet am Handabdruck, bis das Glühwürmchen kommt
    if (andere || b < 0 || (i != a && i != b)) return lauf(warte, .6f), true;  // der Mensch entscheidet, wer fliegt
    if (i == (letzt == a ? b : a)) {
        if (lauf(q.griff[0], .7f) && wurfFreund(k, i) >= 0) e.hilf = takt % 6 < 3;
    } else
        lauf(q.griff[0] - d * 1.2f + quer * .4f, .35f);
    return true;
}
}  // namespace sim
