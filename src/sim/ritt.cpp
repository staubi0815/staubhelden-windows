// „Schleimritt": Die Helden reiten auf Schleimen über den Teich und jagen Kobolden die Fahnen ab. Am Ende hüpft der
// Hauptmann selbst
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
constexpr int HOPS_KLEIN = 21, HOPS_GROSS = 38, HOPS_FLUCHT = 40, VOLL = 36, RITT_MERKT = 18;
constexpr float WEIT_KLEIN = 2.9f, WEIT_MIN = 3.2f, WEIT_MAX = 8.2f;
V2 Welt::rittInsel(int k) const { return feldMitte() + RITT_INSEL[k]; }
static V2 bogen(V2 a, V2 b, int t, int dauer) { return a + (b - a) * std::min(1.f, float(t) / dauer); }
void Welt::rittStarten() {
    ritt = Ritt{};
    spiel.runde = 0;      // der Haltepunkt führt gleich in die richtige Runde
    for (auto& g : ge) {  // wer bis hierher hinterherlief, kann nicht schwimmen
        if (!g.lebt || (!plan.kampf[kampf].f.drin(g.pos) && (g.z == GZ::Schlaeft || steht(g.art)))) continue;
        kuchenZurueck(g);
        melde(EA::Staub, g.pos, 1);
        g.lebt = false;
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        if (laenge(sp[i].pos - feldMitte()) > laenge(feldHalb())) sp[i].pos = feldMitte();
        if (sp[i].z == SZ::Blase) befreie(i, -1);
    }
}
V2 Welt::rittRand(V2 p, float rand) const {
    const auto& f = plan.kampf[kampf].f;
    return {std::clamp(p.x, f.a.x + rand, f.b.x - rand), std::clamp(p.z, f.a.z + rand, f.b.z - rand)};
}
// So weit trägt der große Hüpfer gerade
V2 Welt::rittZiel(int i) const {
    const float v = std::min(1.f, float(ritt.reiter[i].ladung) / VOLL);
    return rittRand(sp[i].pos + sp[i].blick * (WEIT_MIN + (WEIT_MAX - WEIT_MIN) * v), 1);
}
static void los(Hops& h, V2 von, V2 nach, int dauer) { h.t = 0, h.dauer = dauer, h.von = von, h.nach = nach; }
// Stick: kleine Hüpfer. A halten und loslassen: ein großer
void Welt::rittHeld(int i, const Eingabe& e) {
    auto& p = sp[i];
    auto& r = ritt.reiter[i];
    p.z = SZ::Frei;
    p.schub = {}, p.ladung = 0, p.laeuft = p.rennt = p.stein = false, p.y = p.vy = 0;
    if (r.h.t >= 0) {
        p.pos = bogen(r.h.von, r.h.nach, ++r.h.t, r.h.dauer);
        // Schon in der Luft gilt der Stick, und A holt Schwung: Nach der Landung geht es gleich los
        if (!r.purzelt && !ritt.ende && spiel.runde > 0 && (!r.gross || r.h.dauer - r.h.t < RITT_MERKT)) {
            if (laenge(e.weg) > .3f && !r.gross) p.blick = norm(p.blick + norm(e.weg) * .45f);
            if (e.angriff && r.ladung < VOLL && ++r.ladung == VOLL) melde(EA::Voll, p.pos, float(i));
        }
        if (r.h.t >= r.h.dauer) r.h.t = -1, rittLandet(i);
        return;
    }
    if (laenge(e.weg) > .3f) p.blick = norm(p.blick + norm(e.weg) * .45f);
    if (r.wackelt > 0) {
        r.wackelt--, r.ladung = 0;
        return;
    }
    if (r.ruhe > 0) r.ruhe--;
    if (spiel.runde == 0 || ritt.ende || (spiel.runde == 3 && ritt.geschafft)) return;
    if (e.angriff) {
        if (++r.ladung == VOLL) melde(EA::Voll, p.pos, float(i));
        if (r.ladung < VOLL + 60) return;  // wer A einfach festhält, springt irgendwann von selbst
    }
    if (r.ladung > 0) {
        r.gross = true;
        los(r.h, p.pos, rittZiel(i), HOPS_GROSS);
        r.ladung = 0;
        melde(EA::RittHops, p.pos, float(i), El::Kein, {1, 0});
        return;
    }
    if (laenge(e.weg) < .3f || r.ruhe > 0) return;
    p.blick = norm(e.weg);
    r.gross = false;
    const bool eilt = e.renn || e.sprung;  // R: flachere, schnellere Hüpfer
    los(r.h, p.pos, rittRand(p.pos + e.weg * WEIT_KLEIN, 1), eilt ? HOPS_KLEIN * 7 / 10 : HOPS_KLEIN);
    melde(EA::RittHops, p.pos, float(i));
    if (eilt && !(spiel.eilt >> i & 1)) melde(EA::Eile, p.pos, float(i));
    spiel.eilt = uint8_t(eilt ? spiel.eilt | 1 << i : spiel.eilt & ~(1 << i));
}
void Welt::rittLandet(int i) {
    auto& p = sp[i];
    auto& r = ritt.reiter[i];
    const float weit = r.gross ? 2.3f : 1.35f;
    r.ruhe = r.gross ? 9 : 4;
    if (r.purzelt) {  // unsanft gelandet: erst einmal sammeln
        r.purzelt = false, r.federt = 0;
        melde(EA::RittLandet, p.pos, float(i));
        return;
    }
    for (auto& k : ritt.kobold) {
        if (k.h.t >= 0 || k.gefangen || laenge(k.pos - p.pos) > weit) continue;
        k.gefangen = 1;
        ritt.geholt++;
        gutschrift(i, 12);
        melde(EA::RittFang, k.pos, float(i));
    }
    auto& c = ritt.chef;
    if (c.da && c.h.t < 0 && c.leben > 0 && laenge(c.pos - p.pos) < weit + 1.1f) {
        V2 weg = p.pos - c.pos;
        weg = laenge(weg) > .1f ? norm(weg) : p.blick * -1.f;
        const bool trifft = c.rast > 0;
        if (trifft) {  // plumps, die Luft geht raus
            c.leben--, c.rast = 0, c.zaehlt = 0, c.blitz = 16;
            gutschrift(i, 15);
        }
        melde(EA::RittChef, c.pos, trifft ? float(c.leben) : -1.f);
        r.gross = false;
        los(r.h, p.pos, rittRand(c.pos + weg * 4.2f, 1), HOPS_KLEIN + 5);
        return;
    }
    for (int k = 0; k < MAX_SPIELER; k++)  // Boing! Auf einem Freund gelandet
        if (k != i && sp[k].aktiv && ritt.reiter[k].h.t < 0 && laenge(sp[k].pos - p.pos) < 1.3f) {
            if (++r.federt > 2) break;  // nicht ewig hin und her
            r.gross = true;
            V2 hin = rittRand(p.pos + p.blick * 9.f, 1);
            if (laenge(hin - p.pos) < 4) {  // vor dem Ufer federt er zur Mitte
                const V2 m = feldMitte() - p.pos;
                p.blick = laenge(m) > .5f ? norm(m) : V2{1, 0}, hin = rittRand(p.pos + p.blick * 9.f, 1);
            }
            los(r.h, p.pos, hin, HOPS_GROSS + 4);
            melde(EA::RittFeder, p.pos, float(i));
            return;
        }
    r.federt = 0;
    melde(EA::RittLandet, p.pos, float(i), El::Kein, {r.gross ? 1.f : 0.f, 0});
}
// Die Insel, die am weitesten von allen Reitern weg ist
int Welt::rittFlucht(V2 von, float hoechstens) {
    float best = -1e9f;
    int hin = -1;
    for (int k = 0; k < RITT_INSELN; k++) {
        const V2 o = rittInsel(k);
        const float weit = laenge(o - von);
        if (weit < 2.5f || weit > hoechstens) continue;
        float wert = zufall.f(0, 2.5f);
        float nah = 99;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv)
                nah = std::min(nah, laenge((ritt.reiter[i].h.t >= 0 ? ritt.reiter[i].h.nach : sp[i].pos) - o));
        for (auto& q : ritt.kobold)
            if (!q.gefangen && laenge((q.h.t >= 0 ? q.h.nach : q.pos) - o) < 1.8f) wert -= 6;
        wert += std::min(nah, 12.f);
        if (wert > best) best = wert, hin = k;
    }
    return hin;
}
void Welt::koboldRitt(RittKobold& k) {
    const int st = int(stufe);
    if (k.gefangen) {
        k.gefangen++;
        return;
    }
    if (k.h.t >= 0) {
        k.pos = bogen(k.h.von, k.h.nach, ++k.h.t, k.h.dauer);
        if (k.h.t < k.h.dauer) return;
        k.h.t = -1;
        const int puste[STUFEN] = {1, 2, 3, 4}, muede[STUFEN] = {230, 150, 110, 80};
        if (++k.spruenge >= puste[st] - (spielerzahl() == 1 && st == 1 ? 1 : 0)) {
            k.spruenge = 0, k.rast = muede[st] * (helfer ? 3 : 2) / 2;
            melde(EA::RittMuede, k.pos);
        }
        return;
    }
    if (k.rast > 0) {
        k.rast--;
        return;
    }
    float nah = 99;
    V2 wo{};
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        const V2 q = ritt.reiter[i].h.t >= 0 ? ritt.reiter[i].h.nach : sp[i].pos;
        if (const float d = laenge(q - k.pos); d < nah) nah = d, wo = q;
    }
    if (nah < 90) k.blick = norm(k.blick + norm(wo - k.pos) * .15f);
    const int schreck[STUFEN] = {30, 18, 13, 9};
    if (nah < 5.2f || k.angst > 0) {
        if (k.angst == 0) melde(EA::RittSchreck, k.pos);
        if (++k.angst < schreck[st]) return;
        k.angst = 0;
        if (const int hin = rittFlucht(k.pos, 15); hin >= 0) {
            const float a = zufall.f(0, 6.283f);
            k.blick = norm(rittInsel(hin) - k.pos);
            los(k.h, k.pos, rittInsel(hin) + V2{kosinus(a), sinus(a)} * .7f, HOPS_FLUCHT);
            melde(EA::RittHops, k.pos, -1);
        }
    }
}
// Der Hauptmann: ein paar gewaltige Hüpfer, dann muss er verschnaufen. Nur dann zählt eine Landung auf ihm
void Welt::chefRitt() {
    auto& c = ritt.chef;
    const int st = int(stufe);
    if (c.blitz > 0) c.blitz--;
    if (c.leben <= 0) {
        c.t++;
        return;
    }
    if (c.h.t >= 0) {
        c.pos = bogen(c.h.von, c.h.nach, ++c.h.t, c.h.dauer);
        if (c.h.t < c.h.dauer) return;
        c.h.t = -1, c.t = 0;
        melde(EA::RittBums, c.pos, RITT_BUMS);
        const int benommen[STUFEN] = {24, 45, 65, 85};
        for (int i = 0; i < MAX_SPIELER; i++)  // wer gerade selbst in der Luft ist, dem macht die Welle nichts
            if (sp[i].aktiv && ritt.reiter[i].h.t < 0 && laenge(sp[i].pos - c.pos) < RITT_BUMS) {
                V2 weg = sp[i].pos - c.pos;
                weg = laenge(weg) > .1f ? norm(weg) : V2{0, 1};
                ritt.reiter[i].wackelt = benommen[st];
                ritt.reiter[i].gross = false, ritt.reiter[i].purzelt = true;
                V2 hin = rittRand(c.pos + weg * 5.f, 1);
                if (laenge(hin - c.pos) < 3.6f)  // am Ufer ist kein Platz: zur Mitte hin
                    hin = rittRand(c.pos + norm(feldMitte() - c.pos) * 5.f, 1);
                los(ritt.reiter[i].h, sp[i].pos, hin, HOPS_KLEIN);
                ritt.patzer++;
                melde(EA::RittUmgeworfen, sp[i].pos, float(i));
            }
        const int huepfer[STUFEN] = {1, 2, 3, 3}, rast[STUFEN] = {260, 170, 125, 95};
        if (++c.zaehlt >= huepfer[st])
            c.zaehlt = 0, c.rast = rast[st] * (helfer ? 3 : 2) / 2, melde(EA::RittMuede, c.pos, 1);
        return;
    }
    if (c.rast > 0) {
        c.rast--;
        return;
    }
    const int ansage[STUFEN] = {60, 46, 36, 28};
    if (c.t == 0) {  // Ziel suchen: ab Mittel hüpft er auch auf die Helden zu
        int hin = rittFlucht(c.pos, 17);
        c.ziel = hin >= 0 ? rittInsel(hin) : feldMitte();
        if (st > 0 && zufall.n() % 3 < uint32_t(st)) {
            int wer = -1;
            float nah = 1e9f;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && laenge(sp[i].pos - c.pos) < nah) nah = laenge(sp[i].pos - c.pos), wer = i;
            if (wer >= 0) c.ziel = rittRand(sp[wer].pos, 2.4f);
        }
        if (laenge(c.ziel - c.pos) > .5f) c.blick = norm(c.ziel - c.pos);
        melde(EA::RittAnsage, c.ziel, RITT_BUMS);
    }
    if (++c.t < ansage[st]) return;
    los(c.h, c.pos, c.ziel, 52);
    melde(EA::RittHops, c.pos, -2);
}
bool Welt::rittSpiel() {
    auto& s = spiel;
    auto& r = ritt;
    const int st = int(stufe), n = spielerzahl();
    if (r.ende > 0) {  // die Zeit ist um
        if (++r.ende > 100) neuerVersuch();
        return true;
    }
    if (s.runde == 0 || r.geschafft) {
        for (auto& k : r.kobold) k.gefangen += k.gefangen > 0;  // die letzten Purzelbäume zu Ende bringen
        if (r.chef.da) r.chef.t++, r.chef.blitz = std::max(0, r.chef.blitz - 1);
        if (s.runde == 3 && s.t == 60)  // zum Schluss ein letzter Satz ans andere Ufer
            for (int i = 0, n = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) {
                    const V2 hin{plan.kampf[kampf].f.b.x - 1.4f, feldMitte().z + (n++ - 1.5f) * 1.6f};
                    sp[i].blick = {1, 0};
                    r.reiter[i] = Reiter{};
                    r.reiter[i].gross = true;
                    los(r.reiter[i].h, sp[i].pos, hin, 55);
                    melde(EA::RittHops, sp[i].pos, float(i), El::Kein, {2, 0});
                }
        if (s.runde && s.t < (s.runde == 3 ? 125 : 95)) return true;
        if (s.runde == 3) return false;
        s.runde = s.runde ? s.runde + 1 : haltepunkt + 1;
        haltepunkt = s.runde - 1, s.t = 0;
        r.geschafft = false, r.geholt = 0;
        r.kobold.clear();
        const int zahl[2][4] = {{2, 3, 5, 6}, {3, 5, 7, 8}};
        r.soll = s.runde < 3 ? zahl[s.runde - 1][n - 1] : 0;
        const int sek[STUFEN] = {0, 60, 40, 32};
        r.zeit = r.frist = sek[st] ? (sek[st] + 12 * pech + (n == 1 && st < 3 ? 20 : 0)) * 60 : 0;
        if (helfer) r.zeit = r.frist = r.frist * 3 / 2;
        r.offen = r.soll;
        if (s.runde == 3) {
            const int leben[STUFEN] = {2, 3, 4, 5};
            r.chef = RittChef{};
            r.chef.da = true;
            r.chef.leben = r.chef.voll = leben[st] + n / 2;
            r.chef.h.von = r.chef.pos = {plan.kampf[kampf].f.b.x - 2, feldMitte().z};
            r.chef.ziel = feldMitte() + V2{5, 0};
            los(r.chef.h, r.chef.pos, r.chef.ziel, 60);
            melde(EA::RittAnsage, r.chef.ziel, RITT_BUMS);
        }
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
        return true;
    }
    // Nach und nach kommen sie von den Rändern dazu
    int da = 0;
    for (auto& k : r.kobold) da += !k.gefangen;
    if (r.offen > 0 && da < 1 + n && s.t % 40 == 10) {
        if (const int hin = rittFlucht(feldMitte() + V2{0, 1}, 99); hin >= 0) {
            r.offen--;
            RittKobold k;
            const auto& f = plan.kampf[kampf].f;
            k.pos = {rittInsel(hin).x, f.a.z};
            los(k.h, k.pos, rittInsel(hin), HOPS_FLUCHT);
            k.spruenge = -1;
            r.kobold.push_back(k);
        }
    }
    for (auto& k : r.kobold) koboldRitt(k);
    if (r.chef.da) chefRitt();
    if (s.runde < 3 ? r.geholt >= r.soll : r.chef.leben <= 0) {
        r.geschafft = true, s.t = 0;
        melde(EA::RittGeschafft, feldMitte(), float(s.runde));
        return true;
    }
    if (r.frist > 0 && --r.frist == 0) r.ende = 1, melde(EA::RittAus, feldMitte(), float(s.runde));
    return true;
}
Eingabe Welt::rittComputer(int i, float koennen) const {
    Eingabe e;
    const auto& r = ritt.reiter[i];
    const V2 p = sp[i].pos;
    if (r.h.t >= 0 || r.wackelt > 0) return e;
    const uint32_t h = uint32_t(takt / 40) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const float w1 = float((h >> 7) % 1000) / 1000;
    if (w1 > .4f + .6f * koennen && !r.ladung) {  // träumt oder hüpft irgendwohin
        const float a = float(h % 628) / 100;
        if (w1 > .8f) e.weg = {kosinus(a), sinus(a)};
        return e;
    }
    const auto& c = ritt.chef;
    V2 ziel = feldMitte();
    float best = 1e9f;
    bool reif = false;
    for (auto& k : ritt.kobold) {
        if (k.gefangen) continue;
        float wert = laenge(k.pos - p) - (k.rast > 40 ? 9 : 0);
        for (int q = 0; q < MAX_SPIELER; q++)  // jeder nimmt einen anderen
            if (q != i && sp[q].aktiv && laenge(sp[q].pos - k.pos) < laenge(p - k.pos) - .5f) wert += 5;
        if (wert < best) best = wert, ziel = k.h.t >= 0 ? k.h.nach : k.pos, reif = k.rast > 25;
    }
    if (c.da && c.leben > 0) {
        ziel = c.pos, reif = c.rast > 25;
        if (c.h.t >= 0 && laenge(c.h.nach - p) < 4 && koennen > .3f) {  // weg da
            e.weg = norm(p - c.h.nach);
            if (laenge(p - c.h.nach) < .2f) e.weg = {1, 0};
            return e;
        }
        if (!reif && laenge(ziel - p) < 6) return e;
    }
    const V2 d = ziel - p;
    const float weit = laenge(d);
    if (weit < .4f) return e;
    e.weg = norm(d);
    if (r.ladung > 0 || (reif && weit > 2.6f && weit < 8.5f)) {
        const float soll =
            std::clamp((weit - WEIT_MIN) / (WEIT_MAX - WEIT_MIN), 0.f, 1.f) * VOLL * (.75f + .25f * koennen);
        e.angriff = r.ladung == 0 || (float(r.ladung) < soll && r.ladung < 60);
    } else if (weit < WEIT_KLEIN)
        e.weg = e.weg * std::max(.35f, weit / WEIT_KLEIN);
    return e;
}
}  // namespace sim
