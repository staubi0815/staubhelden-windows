// 6-1 „Lorenfahrt": Jeder hat seine eigene Lore auf vier Gleisen. Hoch und runter: ein Gleis weiter, B hüpft über Lücken, A schlägt Felsen
// und Fledermäuse weg. Balken über zwei Gleisen helfen nur Ausweichen. Zu oft angeeckt, dann zerfällt die Lore, und der Held springt bei
// einem Freund hinten auf, bis die Mäuse eine neue bringen. Alle zusammen brauchen genug Edelsteine fürs Tor, sonst kommt eine Schleife.
// Die Loren stehen in der Platzmitte, der Berg zieht vorbei: Ort eines Dings = x minus gefahrene Meter
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float TEMPO[STUFEN] = {6, 8, 9.6f, 11}, LANG[LR_RUNDEN] = {150, 185, 215}, HUEPFT = 7.2f, FAELLT = 22, REICHT = 5.2f;
constexpr int SOLL[STUFEN] = {6, 12, 16, 19}, EIN = 40, PAUSE = 130, NEU = 8 * TAKT, IMMUN = 45;
constexpr int FLEDER[STUFEN] = {9 * TAKT, 6 * TAKT, 4 * TAKT, 3 * TAKT}, KLAUT = 110;
}  // namespace
bool Welt::lrLaeuft() const { return spiel.art == SA::Loren && kampf >= 0 && !gewonnen; }
V2 Welt::lrOrt(V2 o) const { return feldMitte() + o; }
float Welt::lrSpalte(int i) const {
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    return -7.5f + (float(nr) - float(spielerzahl() - 1) / 2) * 3;
}
float Welt::lrTempo() const { return TEMPO[int(stufe)] * (1 + .09f * float(spiel.runde - 1)) * (1 - .06f * float(std::min(loren.versuch, 4))) * (helfer ? .9f : 1.f) * eilig(); }
void Welt::lrRand(V2& p, float r) const {
    for (auto& k : plan.kampf) {
        if (k.spiel != SA::Loren || (lrLaeuft() && loren.fertig < LR_LAND) || !k.f.drin(p, -1)) continue;
        if (const float x = p.x - k.f.a.x; x > LR_UFER - r && x < LR_LANG - LR_UFER + r) p.x = k.f.a.x + (x < LR_LANG / 2 ? LR_UFER - r : LR_LANG - LR_UFER + r);
    }
}
// Reihe um Reihe. Ein Gleis bleibt immer frei, und wo etwas glitzert, lohnt sich der Weg
void Welt::lrMehr(float ab, float bis, bool nurSteine) {
    auto& s = loren;
    const int r = spiel.runde, st = int(stufe);
    auto lege = [&](int art, int gleis, float x) {
        LrDing d;
        d.art = art, d.gleis = gleis, d.x = x;
        s.dinge.push_back(d);
    };
    const float je = nurSteine ? 4.5f : lrTempo() * (1.5f - .1f * float(st) - .07f * float(r));
    int letzte = -1, frei = int(zufall.n() % LR_GLEISE);
    for (float x = ab; x < bis; x += je * zufall.f(.92f, 1.1f)) {
        std::array<char, LR_GLEISE> zu{};
        if (!nurSteine) {
            int was = int(zufall.n() % (r > 1 ? 4 : 3));
            if (was == letzte) was = (was + 1) % (r > 1 ? 4 : 3);
            letzte = was;
            frei = std::clamp(frei + int(zufall.n() % 3) - 1, 0, LR_GLEISE - 1);  // der freie Weg wandert höchstens ein Gleis weiter
            if (was == 2) {  // Balken
                int g = int(zufall.n() % (LR_GLEISE - 1));
                if (frei == g || frei == g + 1) g = frei >= 2 ? 0 : 2;
                lege(LR_BALKEN, g, x), zu[size_t(g)] = zu[size_t(g + 1)] = 1;
                for (int k = 0; k < LR_GLEISE; k++)
                    if (!zu[size_t(k)] && k != frei && r > 1) lege(LR_FELS, k, x), zu[size_t(k)] = 1;
            } else {
                int zahl = 1 + (r > 1) + (r > 2 || st > 1);
                for (int v = int(zufall.n() % LR_GLEISE), k = 0; k < LR_GLEISE && zahl > 0; k++, v = (v + 1) % LR_GLEISE)
                    if (v != frei) lege(was == 0 || (was == 3 && zahl % 2) ? LR_LUECKE : LR_FELS, v, x), zu[size_t(v)] = 1, zahl--;
            }
        }
        if (nurSteine || zufall.n() % 10 < 7) {
            int g = nurSteine ? int(zufall.n() % LR_GLEISE) : frei;
            const auto belegt = [&](int q) {  // wer nur dasitzt, soll nicht von selbst hindurchfahren
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (sp[i].aktiv && !s.lore[size_t(i)].raus && s.lore[size_t(i)].gleis == q) return true;
                return false;
            };
            for (int v = 0; nurSteine && v < LR_GLEISE && belegt(g); v++) g = (g + 1) % LR_GLEISE;
            for (int k = 0; k < 3; k++) lege(LR_STEIN, g, x - 1.4f + 1.4f * float(k));
        }
    }
}
void Welt::lrStrecke() {
    auto& s = loren;
    s.fahrt = 0, s.bis = LANG[size_t(spiel.runde - 1)], s.steine = s.extra = s.kaputt = 0, s.kommt = 5 * TAKT;
    s.soll = int(std::lround(float(SOLL[int(stufe)] + spiel.runde - 1) * (stufe >= Stufe::Mittel ? .7f + .3f * float(spielerzahl()) : .85f + .15f * float(spielerzahl())) * (1 - .1f * float(std::min(s.versuch, 4)))));
    s.dinge.clear(), s.maus.fill({});
    lrMehr(24, s.bis - 6, false);
    const auto da = std::count_if(s.dinge.begin(), s.dinge.end(), [](auto& d) { return d.art == LR_STEIN; });
    s.soll = std::min(s.soll, int(da) * 3 / 4);  // ein paar dürfen liegen bleiben
    const int n = spielerzahl();
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        auto& l = s.lore[size_t(i)];
        const V2 von = l.von;
        const int alt = l.gleis;
        l = LrLore{}, l.von = von;
        l.gleis = spiel.t > 2 ? alt : n == 1 ? 1 : n == 2 ? 1 + nr : nr;
        l.z = lrGleis(l.gleis), nr++;
    }
}
void Welt::lrStarten() {
    loren = Lorenfahrt{};
    spiel.runde = std::min(haltepunkt, LR_RUNDEN - 1) + 1;
    for (int i = 0; i < MAX_SPIELER; i++) loren.lore[size_t(i)].von = sp[i].pos;
    lrStrecke();
    loren.ein = 1;
}
void Welt::lrRumst(int i, int art) {
    auto& s = loren;
    auto& l = s.lore[size_t(i)];
    if (l.wackelt > 0 || l.raus) return;
    l.wackelt = IMMUN, l.gut = 0, l.stoesse++;
    if (s.steine != s.soll || stufe >= Stufe::Mittel) s.steine = std::max(0, s.steine - (stufe >= Stufe::Mittel && spielerzahl() > 1 ? 2 : 1));  // auf Leicht bleibt das offene Tor offen
    melde(EA::LrRumst, sp[i].pos, float(i), El::Kein, {float(l.stoesse), float(art)});
    melde(EA::WinkNein, sp[i].pos, float(i), El::Kein, {float(art == LR_LUECKE ? WK_LUECKE : art == LR_BALKEN ? WK_BALKEN : l.hoch > .2f ? WK_FELSHOCH : WK_FELS), 0});
    if (l.stoesse < LR_HALT + (stufe == Stufe::Leicht) + (spielerzahl() == 1) + std::min(s.versuch, 2)) return;
    l.raus = 1, l.mit = -1, l.hoch = l.vy = 0, s.kaputt++;
    melde(EA::LrZerfaellt, sp[i].pos, float(i));
}
// Wahr: Er sitzt in seiner Lore, alles andere ruht
bool Welt::lrHeld(int i, const Eingabe& e, bool neuA, bool neuH) {
    auto& s = loren;
    auto& p = sp[i];
    auto& l = s.lore[size_t(i)];
    if (s.fertig >= LR_LAND) return false;
    p.z = SZ::Frei, p.t = 0, p.schub = {}, p.blick = {1, 0}, p.vy = 0, p.laeuft = p.rennt = p.voll = p.halten = false, p.ladung = 0, p.schutz = 2;
    const V2 sitz = lrOrt({lrSpalte(i), l.z});
    if (s.ein) {  // alle hüpfen hinein
        const float u = std::clamp((float(s.ein) - 4 * i) / 28, 0.f, 1.f);
        p.pos = l.von + (sitz - l.von) * u, p.y = 6 * u * (1 - u);
        return true;
    }
    p.y = l.hoch, p.pos = sitz;
    if (s.fertig) return true;
    if (l.raus) {
        if (l.mit >= 0) p.pos = lrOrt({lrSpalte(l.mit) - 1.05f, s.lore[size_t(l.mit)].z}), p.y = s.lore[size_t(l.mit)].hoch + .35f;
        else p.y = 1.4f + .15f * sinus(float(s.uhr) * .08f);
    } else {
        const int will = e.weg.z > .5f ? 1 : e.weg.z < -.5f ? -1 : 0;
        if (will && (will != l.zog || ++l.seit > 20)) {
            l.seit = 0;
            if (const int g = std::clamp(l.gleis + will, 0, LR_GLEISE - 1); g != l.gleis) l.gleis = g, melde(EA::LrWechselt, p.pos, float(i), El::Kein, {float(will), 0});
        }
        l.zog = will;
        if (neuH && l.hoch > .02f && !l.zwei && (l.vy > 0 || l.hoch > .35f)) {  // in der Luft noch einmal
            l.zwei = true, l.vy = std::max(l.vy, HUEPFT * .93f), l.hops = 0;
            melde(EA::LrHuepft, p.pos, float(i), El::Kein, {1, 0});
        } else
            l.hops = neuH ? 18 : std::max(0, l.hops - 1);
        if (l.hops && l.hoch <= .02f && l.wackelt < IMMUN - 15) l.hops = 0, l.zwei = false, l.vy = HUEPFT, l.hoch = .02f, melde(EA::LrHuepft, p.pos, float(i));
    }
    l.hau = std::max(0, l.hau - 1), l.holt |= neuA;
    if (l.holt && takt - l.schlag >= 18) l.holt = false, l.hau = 18, l.schlag = takt, melde(EA::LrSchlag, p.pos, float(i));
    if (!l.hau) return true;  // der Schlag gilt noch kurz, der Fels kommt ja näher
    const float x = lrSpalte(l.raus && l.mit >= 0 ? l.mit : i), z = l.raus && l.mit >= 0 ? s.lore[size_t(l.mit)].z : l.z;
    for (auto& f : s.maus)
        if ((f.z == 1 || f.z == 2) && laenge(f.o - V2{x, z}) < 3.8f) {
            f.z = 3, f.t = 0, l.hau = 0, gutschrift(i, 4), teamPunkte++;
            return melde(EA::LrMausWeg, lrOrt(f.o), float(i)), true;
        }
    LrDing* was = nullptr;
    for (auto& d : s.dinge)
        if (const float dx = d.x - s.fahrt - x; d.art == LR_FELS && !d.weg && dx > -.3f && dx < REICHT && std::fabs(lrGleis(d.gleis) - z) < 1.1f && (!was || d.x < was->x)) was = &d;
    if (!was) return true;
    was->weg = true, was->t = 0, l.hau = 0, gutschrift(i, 2);
    melde(EA::LrBricht, lrOrt({was->x - s.fahrt, lrGleis(was->gleis)}), float(i));
    return true;
}
bool Welt::lrSpiel() {
    auto& s = loren;
    const int st = int(stufe), n = spielerzahl();
    const V2 m = feldMitte();
    const auto rollen = [&] {
        for (int i = 0; i < MAX_SPIELER; i++) {
            if (!sp[i].aktiv) continue;
            auto& l = s.lore[size_t(i)];
            const float hin = lrGleis(l.gleis);
            l.z += std::clamp(hin - l.z, -.27f, .27f);
            if (l.hoch > 0) {
                l.vy -= FAELLT * DT, l.hoch += l.vy * DT;
                if (l.hoch <= 0) l.hoch = l.vy = 0, melde(EA::LrLandet, sp[i].pos, float(i));
            }
            l.wackelt = std::max(0, l.wackelt - 1);
            if (++l.gut > 12 * TAKT && l.stoesse > 0 && !l.raus) l.gut = 0, l.stoesse--;
        }
    };
    if (s.fertig) {
        s.fahrt += lrTempo() * 1.25f * DT;
        if (s.fertig < LR_LAND) rollen();
        if (++s.fertig == LR_LAND) {
            int nr = 0;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) sp[i].pos = {m.x + LR_LANG / 2 - 3.5f, m.z - 1.8f + 1.2f * float(nr++)}, sp[i].y = sp[i].vy = 0, sp[i].blick = {1, 0};
        }
        return s.fertig < LR_FERTIG;
    }
    if (s.ein) {
        if (++s.ein > EIN + 12) s.ein = 0, melde(EA::LrRunde, m, float(spiel.runde));
        return true;
    }
    const float v = lrTempo();
    s.fahrt += v * DT, s.uhr++;
    std::erase_if(s.dinge, [&](auto& d) { return d.x - s.fahrt < -24; });
    for (auto& d : s.dinge) d.t++;
    rollen();
    if (s.pause > 0) {
        if (--s.pause == 0) lrStrecke(), melde(EA::LrRunde, m, float(spiel.runde));
        return true;
    }
    int ganz = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        auto& l = s.lore[size_t(i)];
        const float x = lrSpalte(i);
        if (l.raus) {
            l.raus++;
            if (l.mit >= 0 && s.lore[size_t(l.mit)].raus) l.mit = -1;
            if (l.mit < 0) {
                float nah = 1e9f;
                for (int k = 0; k < MAX_SPIELER; k++)
                    if (k != i && sp[k].aktiv && !s.lore[size_t(k)].raus)
                        if (const float d = std::fabs(s.lore[size_t(k)].z - l.z) + .1f * std::fabs(lrSpalte(k) - x); d < nah) nah = d, l.mit = k;
            }
            if (l.raus > (l.mit >= 0 ? NEU : 100)) {  // die Mäuse bringen eine neue
                if (l.mit >= 0) l.gleis = s.lore[size_t(l.mit)].gleis, l.z = s.lore[size_t(l.mit)].z;
                l.raus = 0, l.mit = -1, l.stoesse = 0, l.wackelt = 90, l.gut = 0;
                melde(EA::LrNeu, lrOrt({x, l.z}), float(i));
            }
            continue;
        }
        ganz++;
        for (auto& d : s.dinge) {
            const float dx = d.x - s.fahrt - x;
            if (d.weg || std::fabs(dx) > .85f) continue;
            const float dz = d.art == LR_BALKEN ? std::fabs(lrGleis(d.gleis) + LR_GLEIS / 2 - l.z) - LR_GLEIS / 2 : std::fabs(lrGleis(d.gleis) - l.z);
            if (dz > 1) continue;
            if (d.art == LR_STEIN) {
                if (l.hoch > 1.3f) continue;
                d.weg = true, d.t = 0, s.steine++, gutschrift(i, 1);
                melde(EA::LrStein, lrOrt({x, l.z}), float(i), El::Kein, {float(s.steine), float(s.soll)});
            } else if (d.art == LR_LUECKE) {
                if (l.hoch < .22f && std::fabs(dx) < .5f) lrRumst(i, LR_LUECKE);
            } else {  // Felsen und Balken sind zu hoch zum Hüpfen. Sie zerspringen immer, auch wenn er noch vom letzten Mal wackelt
                d.weg = true, d.t = 0;
                if (l.wackelt) melde(EA::LrBricht, lrOrt({x, l.z}), -1, El::Kein, {float(d.art), 0});
                else lrRumst(i, d.art);
            }
            if (l.raus) break;
        }
    }
    // Fledermäuse schnappen nach den Steinen
    if (spiel.runde > 1 && --s.kommt <= 0) {
        s.kommt = int(float(FLEDER[st]) * zufall.f(.8f, 1.3f)) * 5 / (4 + n);
        for (auto& f : s.maus)
            if (!f.z && s.steine > 1 && s.bis - s.fahrt > 20) {
                std::vector<int> wo;
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (sp[i].aktiv && !s.lore[size_t(i)].raus) wo.push_back(i);
                if (wo.empty()) break;
                f = {1, 0, wo[zufall.n() % wo.size()], {17, zufall.f(-7, 7)}};
                melde(EA::LrFledermaus, lrOrt(f.o));
                break;
            }
    }
    for (auto& f : s.maus) {
        if (!f.z) continue;
        f.t++;
        const V2 zu = f.wen >= 0 ? V2{lrSpalte(f.wen) + .9f, s.lore[size_t(f.wen)].z} : f.o;
        if (f.z == 1) {
            const V2 d = zu - f.o;
            f.o = f.o + norm(d) * std::min(laenge(d), 8.5f * DT);
            if (laenge(d) < .5f) f.z = 2, f.t = 0;
        } else if (f.z == 2) {
            f.o = f.o + (zu - f.o) * .12f;
            if (s.lore[size_t(f.wen)].raus) f.z = 3, f.t = 0;
            else if (f.t >= KLAUT) {
                const int rest = std::max(s.steine >= s.soll ? s.soll : 0, s.steine - 2), weg = std::max(0, s.steine - rest);  // was fürs Tor reicht, bleibt
                s.steine -= weg, f.z = 3, f.t = 0;
                melde(EA::LrKlaut, lrOrt(f.o), float(f.wen), El::Kein, {float(weg), 0});
            }
        } else if (f.t > 60)
            f = {};
        else
            f.o = f.o + V2{.16f, f.o.z > 0 ? .1f : -.1f};
    }
    if (!ganz && stufe > Stufe::Leicht) {  // keine einzige Lore ist mehr ganz
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && s.lore[size_t(i)].raus < 50) return true;
        s.versuch += mitgemacht();
        lrStrecke();
        return melde(EA::LrNochmal, m, float(s.versuch)), true;
    }
    if (s.fahrt < s.bis) return true;
    if (s.steine < s.soll && s.extra > 0 && stufe >= Stufe::Mittel) {  // einmal durch die Steinkammer reicht
        s.versuch += mitgemacht();
        lrStrecke();
        return melde(EA::LrNochmal, m, float(s.versuch), El::Kein, {1, 0}), true;
    }
    if (s.steine < s.soll || keinerDa()) {  // das Tor bleibt zu: eine Runde durch die Steinkammer
        s.extra++;
        lrMehr(s.bis + 18, s.bis + 48, true);
        s.bis += 58;
        return melde(EA::LrSchleife, m, float(std::max(0, s.soll - s.steine))), true;
    }
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) gutschrift(i, 6);
    teamPunkte += 2 * anteil(Art::Knochling);
    s.versuch = 0, s.maus.fill({});
    for (auto& l : s.lore) l.raus = 0, l.mit = -1, l.wackelt = 0;
    if (letzteRunde(LR_RUNDEN)) {
        s.fertig = 1, s.dinge.clear();
        return melde(EA::LrFertig, m, float(s.steine)), true;
    }
    haltepunkt = spiel.runde++, s.pause = PAUSE, s.dinge.clear();
    return melde(EA::LrSprung, m, float(spiel.runde)), true;
}
// Schaut ein paar Meter voraus und wägt die vier Gleise ab
bool Welt::lrComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = loren;
    if (!lrLaeuft()) return false;
    e = Eingabe{};
    const auto& l = s.lore[size_t(i)];
    if (s.fertig || s.ein || s.pause) return true;
    const uint32_t h = (uint32_t(s.uhr / 35) * 2654435761u + uint32_t(i + 3) * 40503u) >> 16;
    const bool wach = float(h % 100) < 50 + 52 * koennen, faehrt = l.raus && l.mit >= 0;
    const float x = lrSpalte(faehrt ? l.mit : i), z = faehrt ? s.lore[size_t(l.mit)].z : l.z, v = lrTempo(), weit = v * (1.1f + .5f * koennen);
    for (auto& f : s.maus)
        if (wach && f.z && f.z < 3 && laenge(f.o - V2{x, z}) < 3.4f) e.angriff = (s.uhr + i * 5) % 20 < 3;
    std::array<float, LR_GLEISE> wert{};
    for (int g = 0; g < LR_GLEISE; g++) wert[size_t(g)] = 1.4f * float(std::abs(g - l.gleis));
    for (auto& d : s.dinge) {
        const float dx = d.x - s.fahrt - x;
        if (d.weg || dx < -.8f || dx > weit) continue;
        const float nah = 1.3f - dx / weit;
        if (d.art == LR_STEIN) wert[size_t(d.gleis)] -= 1.3f;
        if (d.art == LR_LUECKE) wert[size_t(d.gleis)] += 3 * nah;
        if (d.art == LR_FELS) wert[size_t(d.gleis)] += 4 * nah;
        if (d.art == LR_BALKEN) wert[size_t(d.gleis)] += 22 * nah, wert[size_t(d.gleis + 1)] += 22 * nah;
        if (std::fabs(lrGleis(d.gleis) - z) > 1.1f) continue;
        if (d.art == LR_FELS && wach && dx < 4.6f) e.angriff = e.angriff || (s.uhr + i * 5) % 20 < 3;
        if (d.art == LR_LUECKE && wach && dx > .2f && dx < v * .22f + .7f && !l.raus && l.hoch <= .02f) e.hoch = s.uhr % 2;
    }
    if (l.raus || !wach) return true;
    int best = l.gleis;
    for (int g = 0; g < LR_GLEISE; g++)
        if (wert[size_t(g)] < wert[size_t(best)] - .3f) best = g;
    for (int g = l.gleis; g != best;) {  // nicht quer durch einen Balken hindurch
        g += best > l.gleis ? 1 : -1;
        for (auto& d : s.dinge)
            if (const float dx = d.x - s.fahrt - x; d.art != LR_STEIN && !d.weg && dx > -1 && dx < v * .35f && (d.gleis == g || (d.art == LR_BALKEN && d.gleis + 1 == g))) return true;
    }
    if (best != l.gleis && s.uhr % 2 == 0) e.weg = {0, best > l.gleis ? 1.f : -1.f};
    return true;
}
}  // namespace sim
