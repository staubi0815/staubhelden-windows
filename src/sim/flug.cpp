// 6-4 „Drachenflug“: Alle stehen auf dem Rücken des Drachen. Staubflusen kitzeln ihn, und niesen darf er nicht: herunterklopfen! Dazwischen hickst er
// (eine Welle läuft über den Rücken, springen), legt sich in die Kurve (dagegen laufen) und taucht ab (Y an einer Zacke halten).
// Ganz am Schluss ist es umgekehrt: Eine Staubwand versperrt den Weg, und er soll niesen. Orte: ab der Mitte des Platzes, x zum Kopf hin
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int LANG = 34 * TAKT, RUHE[STUFEN] = {230, 185, 155, 130}, KOMMT[STUFEN] = {150, 118, 100, 86}, WELLE[STUFEN] = {112, 92, 80, 70};
constexpr int KURVE_AN = 55, KURVE = 140, STURZ_AN = 85, STURZ = 120, WOLKE = 60;
constexpr float KITZELT[STUFEN] = {.7f, 1.f, 1.2f, 1.4f}, SCHIEBT[STUFEN] = {1.8f, 2.4f, 2.9f, 3.3f};
}  // namespace
bool Welt::dfLaeuft() const { return spiel.art == SA::Drachenflug && kampf >= 0 && !gewonnen; }
V2 Welt::dfO(int i) const { return sp[size_t(i)].pos - feldMitte(); }
float Welt::dfBreit(float x) {  // halbe Breite des Rückens: Schultern breit, hinten schmal
    return x > 3 ? 2.9f - .22f * (x - 3) : x < -3 ? 2.9f - .24f * (-3 - x) : 2.9f;
}
int Welt::dfHicks() const { return std::max(1, WELLE[int(stufe)]); }
float Welt::dfWelle() const {  // hier ist die Welle gerade, von vorn nach hinten. 99: keine
    const auto& s = flug;
    if (s.art != DF_HICKS || s.t < DF_HOLT) return 99;
    return DF_VORN + 1 - (DF_VORN + 2 + DF_HINTEN) * float(s.t - DF_HOLT) / float(dfHicks());
}
void Welt::dfRand(V2& p, float r) const {
    for (auto& k : plan.kampf) {
        if (k.spiel != SA::Drachenflug || !k.f.drin(p, -.2f)) continue;
        const V2 m = k.f.mitte();
        if (!dfLaeuft() || flug.fertig >= DF_ENDE) {  // davor und danach liegt er oben quer auf dem Platz
            if (const float z = m.z - DF_LIEGT + r; std::fabs(p.x - m.x) < 12 && p.z < z) p.z = z;
            continue;
        }
        for (int i = 0; i < MAX_SPIELER; i++)
            if (&sp[size_t(i)].pos == &p && (hopser.fliegt[size_t(i)] || flug.wolke[size_t(i)] || flug.uhr < 2)) return;
        V2 o = p - m;
        for (float x : DF_ZACKE)
            if (const V2 d = o - V2{x, 0}; laenge(d) < .4f + r) o = V2{x, 0} + (laenge(d) > .01f ? norm(d) : V2{0, 1}) * (.4f + r);
        o.x = std::clamp(o.x, -DF_HINTEN + r * .5f, DF_VORN - r * .5f);
        const float b = dfBreit(o.x) - r * .5f;
        o.z = std::clamp(o.z, -b, b);
        p = m + o;
    }
}
void Welt::dfStarten() {
    flug = Drachenflug{}, hopser = Hopser{};
    spiel.runde = std::min(haltepunkt, DF_RUNDEN - 1) + 1;
    flug.warte = RUHE[int(stufe)];
}
void Welt::dfFaellt(int i, bool kostet) {  // auf eine kleine Wolke, die bringt ihn zurück
    auto& s = flug;
    if (hopser.fliegt[size_t(i)] || s.wolke[size_t(i)]) return;
    const V2 o = dfO(i);
    s.haelt[size_t(i)] = false, s.rutscht[size_t(i)] = 0, s.gefallen++;
    s.wolke[size_t(i)] = 1;
    if (kostet && stufe >= Stufe::Mittel && !s.wand) s.weg = std::max(0.f, s.weg - std::array{.06f, .045f, .035f, .03f}[size_t(spielerzahl() - 1)]);  // der Drache wartet auf ihn
    melde(EA::DfFaellt, sp[size_t(i)].pos, float(i));
    hopsen(i, feldMitte() + V2{std::clamp(o.x - 2, -9.f, 6.f), o.z < 0 || (o.z == 0 && i % 2) ? -6.4f : 6.4f}, 44);
}
bool Welt::dfBeiZacke(int i) const {
    for (float x : DF_ZACKE)
        if (laenge(dfO(i) - V2{x, 0}) < 1.8f) return true;
    return false;
}
void Welt::dfSchlag(int i, float weit) {  // klopft Flusen herunter. Vorn am Hals kitzelt es, wenn es soll
    auto& s = flug;
    const V2 o = dfO(i) + sp[size_t(i)].blick * .5f;
    if (s.wand && !s.niest) {
        if (o.x < DF_KITZEL || s.kitzelt[size_t(i)] > 0) return;
        const int n = spielerzahl();
        s.kitzelt[size_t(i)] = 7, s.still = 0;
        s.kitzel = std::min(1.f, s.kitzel + std::array{.034f, .021f, .0155f, .0125f}[size_t(n - 1)] * std::array{1.3f, 1.f, .92f, .85f}[size_t(stufe)]);
        gutschrift(i, 1);
        return void(melde(EA::DfKitzelt, sp[size_t(i)].pos, float(i), El::Kein, {s.kitzel, 0}));
    }
    for (auto& f : s.flusen) {
        if (f.weg || f.t < DF_SETZT || laenge(f.o - o) > weit) continue;
        f.zuckt = 10;
        if (--f.leben > 0) {
            melde(EA::DfKlopft, feldMitte() + f.o, float(i));
            continue;
        }
        f.weg = true, s.fort++;
        gutschrift(i, 3);
        melde(EA::DfFluse, feldMitte() + f.o, float(i));
    }
}
bool Welt::dfHeld(int i, const Eingabe& e, bool neuA, bool neuX) {  // wahr: er tut sonst nichts
    auto& s = flug;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    if (s.uhr < 2) {  // gleich geht es los: ruhig stehen, nicht in der Luft hängen
        p.laeuft = p.rennt = false, p.y = p.vy = 0, p.schub = {}, p.ladung = 0;
        if (p.z != SZ::Blase) p.z = SZ::Frei;
        return true;
    }
    if (s.wolke[n]) {  // die Wolke trägt ihn wieder heran
        p.z = SZ::Frei, p.y = p.vy = 0, p.laeuft = p.rennt = false, p.schub = {}, p.ladung = 0;
        if (++s.wolke[n] < WOLKE) return true;
        s.wolke[n] = 0;
        const V2 o = dfO(i);
        hopsen(i, feldMitte() + V2{std::clamp(o.x, -4.f, 4.f), o.z > 0 ? 1.2f : -1.2f}, 40);
        melde(EA::DfZurueck, p.pos, float(i));
        return true;
    }
    const bool nun = p.z == SZ::Frei && e.sprung && !s.fertig && dfBeiZacke(i);
    if (nun && !s.haelt[n]) melde(EA::DfPackt, p.pos, float(i));
    s.haelt[n] = nun;
    if (nun) {
        p.laeuft = p.rennt = false, p.schub = p.gleit = {}, p.ladung = 0, p.blick = {1, 0};
        return true;
    }
    if (neuA) dfSchlag(i, 1.9f);
    if (neuX && !s.x[n] && p.z == SZ::Frei) {  // X: Rundumschlag, danach kurz verschnaufen
        s.x[n] = 100;
        melde(EA::DfWirbelt, p.pos, float(i));
        dfSchlag(i, 3.3f);
    }
    return false;
}
void Welt::dfNiest(bool gewollt) {  // Hatschi!
    auto& s = flug;
    s.kitzel = 0, s.flusen.clear(), s.art = 0, s.t = 0, s.warte = RUHE[int(stufe)];
    melde(EA::DfHatschi, feldMitte() + V2{DF_VORN + 3, 0}, gewollt ? 1.f : 0.f);
    if (gewollt) return;
    s.zurueck = 50, s.versuch += mitgemacht(), s.weg = std::max(0.f, s.weg - .12f);
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv && !s.haelt[size_t(i)]) dfFaellt(i, false);
}
bool Welt::dfSpiel() {
    auto& s = flug;
    const int st = int(stufe), n = spielerzahl();
    const float leicht = 1 / (1 + .2f * float(s.versuch)) * (helfer ? .75f : 1.f);
    s.uhr++;
    for (int i = 0; i < MAX_SPIELER; i++) s.x[size_t(i)] = std::max(0, s.x[size_t(i)] - 1), s.kitzelt[size_t(i)] = std::max(0, s.kitzelt[size_t(i)] - 1);
    s.zurueck = std::max(0, s.zurueck - 1);
    if (s.uhr == 1) {  // alle aufsteigen
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!p.aktiv) continue;
            if (p.z == SZ::Blase) befreie(i, -1);
            hopsen(i, feldMitte() + V2{-2.6f + 1.9f * float(i), i % 2 ? 1.3f : -1.3f}, 46);
        }
        melde(EA::DfLos, feldMitte(), float(spiel.runde));
        return true;
    }
    if (s.fertig) {
        if (++s.fertig == DF_ENDE)  // gelandet: absteigen
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv) s.wolke[size_t(i)] = 0, s.haelt[size_t(i)] = false, hopsen(i, feldMitte() + V2{9.f + .8f * float(i % 2), -1.f + 1.7f * float(i)}, 46);
        return s.fertig < DF_ENDE + 60;
    }
    // Flusen: segeln heran, setzen sich und kitzeln
    for (auto& f : s.flusen) {
        f.t++, f.zuckt = std::max(0, f.zuckt - 1);
        if (f.t == DF_SETZT) melde(EA::DfSetzt, feldMitte() + f.o);
        if (s.art == DF_KURVE && s.t > KURVE_AN && f.t > DF_SETZT) {
            f.o.z += float(s.seite) * SCHIEBT[st] * .55f * DT;
            if (std::fabs(f.o.z) > dfBreit(f.o.x) + .2f) f.weg = true, melde(EA::DfFluse, feldMitte() + f.o, -1);
        }
    }
    std::erase_if(s.flusen, [](auto& f) { return f.weg; });
    if (!s.wand) {
        float sitzt = 0;
        for (auto& f : s.flusen) sitzt += f.t > DF_SETZT ? f.gr : 0;
        s.kitzel = std::clamp(s.kitzel + (sitzt > 0 ? .00024f * sitzt * KITZELT[st] * leicht : -.0014f), 0.f, 1.f);
        if (++s.kommt > int(float(KOMMT[st]) / (.55f + .45f * float(n)) / leicht) && s.flusen.size() < 10 && s.weg < .95f && !s.niest) {
            s.kommt = 0;
            DfFluse f;
            const float x = zufall.f(-6, 6), b = dfBreit(x) - .8f;
            f.gr = zufall.n() % 4 == 0 && st ? 1.5f : 1, f.leben = f.gr > 1 ? 4 : 2, f.o = {x, zufall.f(-b, b)};
            for (float z : DF_ZACKE)
                if (const V2 d = f.o - V2{z, 0}; laenge(d) < 1) f.o = V2{z, 0} + V2{d.x < 0 ? -.8f : .8f, f.o.z < 0 ? -.9f : .9f};
            s.flusen.push_back(f);
        }
    }
    // Zu viel gekitzelt: Ha… ha… hatschi! Wer sich an einer Zacke festhält, bleibt oben
    if (s.niest) {
        s.art = 0;
        if (++s.niest < DF_NIEST) return true;
        s.niest = 0;
        const bool gewollt = s.wand > 0;
        dfNiest(gewollt);
        if (gewollt) {
            s.fertig = 1, s.wand = 0;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv) gutschrift(i, 8);
            teamPunkte += 3 * anteil(Art::Knochling);
            melde(EA::DfFertig, feldMitte() + V2{DF_VORN, 0});
        }
        return true;
    }
    if (s.kitzel >= 1) {
        s.niest = 1, s.haelt.fill(false);
        melde(EA::DfHa, feldMitte() + V2{DF_VORN + 3, 0}, s.wand ? 1.f : 0.f);
        return true;
    }
    if (s.wand) {  // jetzt soll er niesen
        s.wand++;
        if (++s.still > TAKT) s.kitzel = std::max(0.f, s.kitzel - .0009f);  // erst nach einer Pause wird es wieder weniger
        return true;
    }
    s.weg += (s.zurueck ? 0.f : 1.f) / LANG;
    // Hicks, Kurve, Sturzflug
    if (!s.art && s.weg < .93f && --s.warte <= 0) {
        const int kann = spiel.runde;
        s.art = s.nr < kann ? kann - s.nr : 1 + int(zufall.n() % uint32_t(kann));  // zuerst das Neue
        if (s.art == s.zuletzt && kann > 1 && s.nr >= kann) s.art = s.art % kann + 1;
        s.zuletzt = s.art, s.nr++, s.t = 0, s.trifft.fill(false);
        s.seite = zufall.n() % 2 ? 1 : -1;
        melde(EA::DfAnsage, feldMitte() + V2{DF_VORN + 2, 0}, float(s.art), El::Kein, {float(s.seite), 0});
    }
    if (s.art) {
        s.t++;
        const auto da = [&](int i) { return sp[size_t(i)].aktiv && !s.wolke[size_t(i)] && !hopser.fliegt[size_t(i)]; };
        if (s.art == DF_HICKS) {
            if (s.t == DF_HOLT) melde(EA::DfHicks, feldMitte() + V2{DF_VORN, 0});
            const float x = dfWelle();
            for (int i = 0; i < MAX_SPIELER; i++)
                if (da(i) && !s.trifft[size_t(i)] && std::fabs(dfO(i).x - x) < .45f) {
                    if (sp[size_t(i)].y > .3f) {
                        s.trifft[size_t(i)] = true, gutschrift(i, 2);
                        melde(EA::DfDrueber, sp[size_t(i)].pos, float(i));
                    } else if (!s.haelt[size_t(i)])
                        s.trifft[size_t(i)] = true, dfFaellt(i);
                }
            if (s.t > DF_HOLT + dfHicks()) s.art = 0;
        } else if (s.art == DF_KURVE) {
            if (s.t == KURVE_AN) melde(EA::DfKurve, feldMitte(), float(s.seite));
            if (s.t > KURVE_AN)
                for (int i = 0; i < MAX_SPIELER; i++) {
                    if (!da(i) || s.haelt[size_t(i)]) continue;
                    auto& p = sp[size_t(i)];
                    p.pos.z += float(s.seite) * SCHIEBT[st] * DT;
                    const V2 o = dfO(i);
                    int& r = s.rutscht[size_t(i)];
                    r = o.z * float(s.seite) > dfBreit(o.x) - .3f ? r + 1 : 0;
                    if (r > 26 + 10 * (st == 0)) dfFaellt(i);
                }
            if (s.t > KURVE_AN + KURVE) s.art = 0, s.rutscht.fill(0);
        } else {
            if (s.t == STURZ_AN) melde(EA::DfSturz, feldMitte());
            if (s.t > STURZ_AN)
                for (int i = 0; i < MAX_SPIELER; i++) {
                    if (!da(i) || s.haelt[size_t(i)]) continue;
                    sp[size_t(i)].pos.x -= 5.6f * DT;
                    if (dfO(i).x < .5f - DF_HINTEN) dfFaellt(i);
                }
            if (s.t > STURZ_AN + STURZ) s.art = 0;
        }
        if (!s.art) s.warte = int(float(RUHE[st]) / leicht);
    }
    if (s.weg < 1 || s.art) return true;
    if (spiel.runde == DF_RUNDEN) {
        s.wand = 1, s.kitzel = 0;
        for (auto& f : s.flusen) melde(EA::DfFluse, feldMitte() + f.o, -1);
        s.flusen.clear();
        melde(EA::DfWand, feldMitte() + V2{DF_VORN + 4, 0});
        return true;
    }
    haltepunkt = spiel.runde++;
    s.weg = 0, s.nr = s.zuletzt = 0, s.warte = RUHE[st], s.kitzel *= .4f;
    melde(EA::DfRunde, feldMitte(), float(spiel.runde));
    return true;
}
bool Welt::dfComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = flug;
    const auto& p = sp[size_t(i)];
    if (!dfLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.uhr < 2 || s.wolke[size_t(i)] || hopser.fliegt[size_t(i)] || s.fertig) return true;
    const V2 o = dfO(i);
    const uint32_t h = (uint32_t(s.uhr / 40) * 2654435761u + uint32_t(i + 5) * 40503u) >> 16, hh = (uint32_t(s.nr + 7 * spiel.runde) * 2654435761u + uint32_t(i + 9) * 40503u) >> 16;
    const bool merkt = float(hh % 100) < 42 + 56 * koennen, tipp = !p.vorher.angriff;
    auto hin = [&](V2 z) {  // an den Zacken vorbei
        const V2 d = z - o;
        V2 r = norm(d);
        for (float x : DF_ZACKE) {
            const V2 q = V2{x, 0} - o;
            const float vor = punkt(q, r), quer = q.x * r.z - q.z * r.x;
            if (vor > 0 && vor < std::min(laenge(d), 1.8f) && std::fabs(quer) < .85f) r = norm(r + V2{-r.z, r.x} * (quer > 0 ? 1.2f : -1.2f));
        }
        e.weg = laenge(d) > .3f ? r : d;
    };
    if (s.art == DF_HICKS && merkt) {
        const float ab = o.x - dfWelle(), je = (DF_VORN + 2 + DF_HINTEN) / float(dfHicks());
        if (s.t >= DF_HOLT && ab < 0 && -ab < je * (13 + 5 * (1 - koennen) * float(h % 3))) return e.hoch = !p.vorher.hoch, true;
    }
    if ((s.art == DF_STURZ && merkt && s.t > 15 + int(45 * (1 - koennen))) || (s.niest && !s.wand && merkt && koennen > .4f)) {
        float best = DF_ZACKE[0];
        for (float x : DF_ZACKE)
            if (std::fabs(x - o.x) < std::fabs(best - o.x)) best = x;
        if (laenge(o - V2{best, 0}) < 1.6f) e.sprung = true;
        else hin({best, o.z < 0 ? -1.2f : 1.2f});
        return true;
    }
    if (s.art == DF_KURVE && s.t > KURVE_AN && merkt) {  // dagegenlaufen und dort bleiben, nicht zwischendurch zur Fluse
        const float tief = o.z * float(s.seite) + 1.6f;  // weich, damit er dort ruhig gegen den Wind steht
        e.weg = {0, -float(s.seite) * std::clamp(tief, 0.f, 1.f)};
        return true;
    }
    if (float(h % 100) > 50 + 55 * koennen) return true;  // träumt kurz
    if (s.wand) {
        hin({DF_KITZEL + 1.4f, (float(i) - 1.5f) * .8f});
        if (o.x > DF_KITZEL + .3f) e.angriff = tipp && s.uhr % 8 == 0;
        return true;
    }
    float best = 1e9f;
    V2 wo;
    for (size_t k = 0; k < s.flusen.size(); k++) {
        const auto& f = s.flusen[k];
        if (f.t < DF_SETZT - 20) continue;
        float c = laenge(f.o - o);
        for (int j = 0; j < i; j++)
            if (sp[size_t(j)].aktiv && laenge(dfO(j) - f.o) < 2.2f) c += 5;
        if (c < best) best = c, wo = f.o;
    }
    if (best > 1e8f) return hin({(float(i) - 1.5f) * 2.8f, i % 2 ? 1.2f : -1.2f}), true;
    if (laenge(wo - o) > 1.1f) hin(wo);
    if (laenge(wo - o) < 1.6f) e.angriff = tipp && s.uhr % (koennen > .5f ? 12 : 20) == 0, e.ziel = norm(wo - o);
    return true;
}
}  // namespace sim
