// Welt 6, Glutberg: Dampfschlote, Magmurmel und Glutkäfer, die Flucht vor der Lava und die Lorenfahrt.
// Regeln in src/sim/glut.cpp, flucht.cpp und loren.cpp. Nur für view.cpp. Der Boden selbst: F_GLUT in view.cpp
static float fuFront = -20, lrWeite = 0, lrMeter = 0, lrVorher = 0, lrLoch = -99, lrLochLang = 0, lrTorAlt = -99;
static std::vector<V2> fuMaus;  // wo die Mäuse gerade laufen, eine Stelle je Ding
static const Color LAVA{255, 150, 60, 255}, LAVAHELL{255, 222, 120, 255}, DAMPF{255, 250, 244, 255}, ASCHE{206, 188, 190, 255}, STEINBLAU{140, 236, 250, 255};
static void goKoerper(int nr, V2 o, float dreh, const GoHaltung& h);  // schiff.h
#include "kruste.h"
#include "freunde.h"
#include "drache.h"
#include "koenig.h"
static int fuPlatz(const Welt& w) { return spielPlatz(w, SA::Flucht); }
static int lrPlatz(const Welt& w) { return spielPlatz(w, SA::Loren); }
static bool lrFaehrt(const Welt& w) { return w.lrLaeuft() && w.spiel.t > 0 && w.loren.fertig < LR_LAND; }
static float hopsHoch(const Gegner& g) {  // vom Dampfschlot hochgepufft
    const float u = g.hops > 0 ? 1 - float(g.hops) / HOPS_DAUER : 0;
    return 9.5f * u * (1 - u);
}
static void glLava(const Welt* w, float* flut, float* zeit) {
    flut[0] = -1e4f, flut[1] = 1e4f;
    if (!w) return;
    if (const int platz = fuPlatz(*w); platz >= 0) {
        const float a = w->plan.kampf[size_t(platz)].f.a.x;
        if (w->fuLaeuft()) flut[0] = a + fuFront, flut[1] = a - 30;
        else if (w->kampfZahl > platz) flut[0] = a + FU_AB + float(w->plan.kampf[size_t(platz)].teile()) * FU_RUNDE - 1, flut[1] = a - 30;
    }
    if (lrFaehrt(*w)) flut[2] = -9, zeit[1] = lrWeite;
}
static float lrFlug(const Welt& w, int i) {  // der große Satz über das Loch im Gerüst
    const float u = lrLochLang > 0 ? (w.lrSpalte(i) - lrLoch) / lrLochLang : 0;
    return u > 0 && u < 1 ? 9.6f * u * (1 - u) : 0;
}
static float glDeck(const Welt& w, int i) {
    if (w.dfLaeuft()) return dfDeck(w, i);
    if (fdLaeuft(w)) return fdDeck(w, i);
    if (w.eiLaeuft() || w.frLaeuft()) return w.hopsBogen(i);
    if (!lrFaehrt(w) || w.loren.ein) return 0;
    const auto& l = w.loren.lore[size_t(i)];
    if (l.raus && l.mit < 0) return 0;
    return .46f + lrFlug(w, l.raus ? l.mit : i);
}
static const char* glPose(const Welt& w, int i) {
    if (const char* q = stkPose(w, i)) return q;
    if (w.dfLaeuft()) return drPose(w, i);
    if (fdLaeuft(w)) return fdPose(w, i);
    if (w.eiLaeuft() || w.frLaeuft()) return w.hopser.fliegt[size_t(i)] ? "Jump_Idle" : (w.eiLaeuft() ? w.eimer.fertig : w.frost.fertig) ? "Cheer" : nullptr;
    if (w.fuLaeuft()) return w.flucht.fliegt[size_t(i)] ? "Jump_Idle" : w.flucht.fertig ? "Cheer" : nullptr;
    if (!lrFaehrt(w)) return nullptr;
    const auto& l = w.loren.lore[size_t(i)];
    return w.loren.ein ? "Jump_Idle" : l.raus || l.hoch > .05f || l.wackelt || lrFlug(w, i) > 0 ? "Cheer" : nullptr;
}
static void glTier(const Welt& w, int i) {
    const auto& g = w.ge[i];
    const float dreh = atan2f(g.blick.x, g.blick.z), T = w.takt, t = schritt[4 + i] * .7f + i;
    const auto ton = toenung(g);
    const bool laeuft = rennt(g) && g.eis <= 0, wirr = g.z == GZ::Betaeubt;
    const float an = g.z == GZ::Ansage ? std::min(1.f, float(g.t) / g.dauer) : 0, hops = hopsHoch(g);
    const float da = (entsteht(g) ? std::min(1.f, .25f + g.t / 45.f) : 1) * (g.blitz > 0 ? 1 + .13f * sinf(g.blitz * .39f) : 1);
    if (g.art == Art::Murmel) {
        static const float GR[4] = {0, .8f, 1.16f, 1.6f};
        const int gr = std::clamp(g.stapel, 1, 3);
        float y = 0, hoch = 1 + .04f * sinf(T * .13f + i);
        if (laeuft) y = .5f * fabsf(sinf(g.t * .14f + i)), hoch = .86f + .3f * fabsf(sinf(g.t * .14f + i));
        if (g.z == GZ::Ansage) {  // duckt sich, dann springt sie auf den Kreis
            const int flug = std::min(18, g.dauer - 6);
            const float u = float(g.t - g.dauer + flug) / float(flug);
            if (u > 0) y = 6.4f * u * (1 - u), hoch = 1.18f - .3f * u;
            else hoch = 1 - .34f * an + .03f * sinf(T * 1.4f);
        }
        if (g.z == GZ::Pause) hoch = .74f + .06f * sinf(g.t * .3f) * std::max(0.f, 1 - g.t / 30.f);
        auto& l = stelle(T_GL_MURMEL, g.pos, y + hops, dreh, GR[gr] * da, 0, ton.c, ton.s);
        l.form[1] = hoch, l.form[0] = l.form[2] = 1 + (1 - hoch) * .55f;
        if (wirr) l.form[3] = .18f * sinf(g.t * .2f);
        return;
    }
    const bool heiss = gluehend(g), bald = !heiss && g.eis <= 0 && g.zahl >= KAEFER_KALT - KAEFER_WARNT && w.takt / 5 % 2;
    auto& l = stelle(heiss || bald ? T_GL_KAEFER_HEISS : T_GL_KAEFER, g.pos, (laeuft ? .05f * fabsf(sinf(t * 2)) : 0) + hops, dreh, 1.08f * da, g.z == GZ::Ansage ? -.35f * an : 0, ton.c, ton.s);
    if (heiss) l.form[0] = l.form[1] = l.form[2] = 1 + .04f * sinf(T * .3f);
    if (laeuft) l.form[3] = .07f * sinf(t * 2);
    if (wirr) l.form[3] = .2f * sinf(g.t * .17f), l.form[1] = .85f;  // ausgekühlt und müde
    if (g.z == GZ::Pause) l.form[1] = .8f + .05f * sinf(g.t * .2f);
}
static void fuBild(const Welt& w) {
    const auto& s = w.flucht;
    const float T = w.takt;
    for (size_t k = 0; k < s.dinge.size(); k++) {
        const auto& d = s.dinge[k];
        const V2 o = w.fuOrt(d.o);
        if (d.art == FU_GEROELL && !d.weg && imBlick(o, 36)) {
            const float ganz = d.voll ? float(d.leben) / float(d.voll) : 1, ruck = d.leben < d.voll && d.t < 12 ? .05f * sinf(float(d.t) * 1.6f) : 0;
            auto& l = stelle(T_GL_GEROELL1 + int(k % 2), o + V2{ruck, 0}, 0, 0, 1.06f);
            l.form[1] = .6f + .4f * ganz, l.form[3] = ruck;
        }
        if (d.art != FU_MAUS || k >= fuMaus.size()) continue;
        const V2 p = d.weg ? fuMaus[k] : o;
        if (!imBlick(p, 34)) continue;
        if (d.weg) {
            const bool froh = s.fertig || s.pause;
            stelle(T_GL_MAUS, p, (froh ? .4f : .16f) * fabsf(sinf(T * .3f + float(k))), froh ? .3f * sinf(T * .1f + float(k)) : PI / 2, 1.15f);
        } else {
            stelle(T_GL_MAUS, p, 0, .25f * sinf(float(k) * 2.1f), 1.25f).form[3] = .06f * sinf(T * 1.2f + float(k));  // zittert
        }
    }
    for (auto& q : s.stein) {
        const V2 o = w.fuOrt(q.o);
        const float bis = float(FU_FAELLT - q.t);
        if (bis > 0 && bis < 34) stelle(T_GL_BROCKEN, o, .4f + bis * .42f, float(q.t) * .1f, 1.15f, float(q.t) * .12f);
        if (bis <= 0) stelle(T_GL_BROCKEN, o, .3f, q.o.x, 1.15f * std::max(0.f, 1 + (bis + 10) / 30 < 1 ? 1 + (bis + 10) / 30 : 1.f));
    }
    for (float z : {-6.4f, 6.4f}) stelle(T_GL_LATERNE, w.fuOrt({FU_AB + float(w.spiel.runde) * FU_RUNDE, z}), 0, z > 0 ? 2.4f : .7f, 1.5f);  // bis hierher
}
static void lrSchienen(V2 m, float y, float von, float bis, const std::vector<std::pair<float, float>>& loch, float z) {  // von, bis, loch: ganze Meter der Strecke, m.x: wo Meter 0 liegt
    float x = von;
    auto stueck = [&](float bis2) {
        while (x < bis2 - .5f) {
            const float sechs = 6 * ceilf(x / 6 - .01f);
            if (fabsf(x - sechs) < .1f && x + 6 <= bis2 + .1f) {
                stelle(T_LR_LANG, m + V2{x + 3, z}, y, 0, 1), x += 6;
                continue;
            }
            const float ende = fabsf(x - sechs) < .1f ? bis2 : std::min(sechs, bis2), ab = std::min(x, ende - 2);
            stelle(T_LR_GLEIS, m + V2{ab + 1, z}, y, 0, 1), x = std::min(x + 2, ende);
        }
    };
    for (auto [a, b] : loch) {
        if (b < von || a > bis) continue;
        if (a > x) stueck(a), stelle(T_LR_ENDE, m + V2{a - .1f, z}, y, 0, 1);
        x = std::max(x, b);
        if (b < bis) stelle(T_LR_ENDE, m + V2{b + .1f, z}, y, PI, 1);
    }
    stueck(bis);
}
static void lrBild(const Welt& w) {
    const int platz = lrPlatz(w);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    const V2 m = f.mitte();
    const float T = w.takt;
    if (!lrFaehrt(w)) {  // davor stehen die Loren bereit, danach drüben
        if (!imBlick(m, 40)) return;
        const bool drueben = w.kampfZahl > platz || w.spiel.art == SA::Loren;
        for (int g = 0; g < LR_GLEISE; g++) {
            lrSchienen({f.a.x, m.z}, .13f, LR_UFER - 2, LR_LANG - LR_UFER + 2, {}, Welt::lrGleis(g));
            stelle(T_LR_LORE, {drueben ? f.b.x - LR_UFER + .8f : f.a.x + LR_UFER - .8f, m.z + Welt::lrGleis(g)}, .13f, 0, 1.12f);
        }
        return;
    }
    const auto& s = w.loren;
    const float ab = floorf(lrMeter) - 25, bis = floorf(lrMeter) + 27;
    const V2 null{m.x - lrMeter, m.z};
    for (int g = 0; g < LR_GLEISE; g++) {
        std::vector<std::pair<float, float>> loch;
        for (auto& d : s.dinge)
            if (d.art == LR_LUECKE && d.gleis == g)
                if (const float a = roundf(d.x - s.fahrt + lrMeter - 1); a < bis) loch.push_back({a, a + 2});
        if (lrLochLang > 0 && lrLoch < 27) loch.push_back({roundf(lrLoch + lrMeter), roundf(lrLoch + lrLochLang + lrMeter)});
        std::sort(loch.begin(), loch.end());
        lrSchienen(null, 0, ab, bis, loch, Welt::lrGleis(g));
    }
    for (int k = int(floorf(lrMeter / 5)) - 5; k < int(lrMeter / 5) + 7; k++) {  // der Berg zieht vorbei
        const uint32_t h = (uint32_t((k + 120) % 120) * 2654435761u) >> 12;
        const float x = float(k) * 5 + float(h % 30) * .1f, gr = 1 + .1f * float(h / 32 % 5);
        stelle(h % 5 == 4 ? T_GL_FELS : T_GL_TURMFELS, null + V2{x, -9.2f - float(h / 7 % 6)}, -LR_TIEF, float(h % 7), gr * 1.15f);
        if (h % 3 == 0) stelle(T_GL_TURMFELS, null + V2{x + 2, -16.5f}, -LR_TIEF, float(h % 5), gr * 1.5f);
        if (h % 2 == 0) stelle(h % 4 ? T_GL_FELS : T_GL_STEIN, null + V2{x, 9.2f + float(h / 11 % 3)}, -LR_TIEF - .2f, float(h % 7), .85f);
    }
    auto tor = [&](float x) {
        if (fabsf(x) < 26) stelle(T_LR_TOR, m + V2{x, 0}, -.2f, 0, 1.05f);
    };
    tor(lrTorAlt);
    if (!s.fertig && !s.pause) tor(s.bis - s.fahrt + 3);
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const auto& l = s.lore[size_t(i)];
        if (l.raus) continue;
        const float flug = lrFlug(w, i), u = flug > 0 ? (w.lrSpalte(i) - lrLoch) / lrLochLang : 0;
        auto& q = stelle(T_LR_LORE, m + V2{w.lrSpalte(i), l.z}, l.hoch + flug + (l.wackelt ? .06f * fabsf(sinf(T * .7f)) : .015f * fabsf(sinf(T * .5f + i))), 0, 1.12f, 0, {70, 50, 70, 255}, .14f * float(std::min(l.stoesse, 3)));
        q.form[3] = l.wackelt ? .12f * sinf(float(l.wackelt) * .6f) : flug > 0 ? .28f * (1 - 2 * u) : std::clamp(l.vy * .03f, -.2f, .2f);
    }
    for (auto& d : s.dinge) {
        const float x = d.x - s.fahrt;
        if (d.weg || x > 25 || x < -23) continue;
        const V2 o = m + V2{x, Welt::lrGleis(d.gleis)};
        if (d.art == LR_FELS) stelle(T_LR_FELS, o, .02f, d.x, 1.05f);
        if (d.art == LR_BALKEN) stelle(T_LR_BALKEN, o + V2{0, LR_GLEIS / 2}, 0, 0, 1);
        if (d.art == LR_STEIN) stelle(T_LR_STEIN, o, .95f + .1f * sinf(T * .09f + d.x), T * .05f + d.x, 1.1f, .12f, WHITE, .12f + .12f * sinf(T * .13f + d.x));
    }
    for (auto& b : s.maus) {
        if (!b.z) continue;
        const V2 p = m + b.o;
        const bool weg = b.z == 3;  // verscheucht: Sie trudelt mit wilden Flügeln davon
        const float y = (b.z == 2 ? 2.35f : 2.1f) + (weg ? float(b.t) * .1f : 0) + .14f * sinf(T * .3f), dreh = -.55f + (weg ? float(b.t) * .55f : 0), schlag = .75f * sinf(T * (weg ? 1.7f : .75f)), gr = weg ? std::max(.4f, 1.5f - float(b.t) * .015f) : 1.5f;
        stelle(T_LR_FLEDER, p, y, dreh, gr);
        for (float v : {-1.f, 1.f}) {
            auto& l = stelle(T_LR_FLUEGEL, p + V2{cosf(dreh) * .26f * v * gr, -sinf(dreh) * .26f * v * gr}, y + .06f, dreh, gr);
            l.form[0] = v, l.form[3] = schlag * v;
        }
    }
}
static void glBild(const Welt& w) {
    stkBild(w);
    if (!w.plan.glut || lrFaehrt(w)) {
        if (w.plan.glut) lrBild(w);
        return;
    }
    for (auto& s : w.schlote) {
        if (!imBlick(s.pos, 36)) continue;
        const float voll = s.speit() ? 1.f : s.warnt();
        auto& l = stelle(T_GL_SCHLOT, s.pos, 0, s.pos.x, 1, 0, voll > 0 ? LAVAHELL : Color{90, 74, 96, 255}, voll > 0 ? .45f * voll : .3f);
        l.form[0] = l.form[2] = 1 + .05f * voll * sinf(w.takt * .9f), l.form[1] = 1 + .5f * voll;
    }
    if (w.fuLaeuft()) fuBild(w);
    lrBild(w), eiBild(w), frBild(w), fwBild(w), zgBild(w), dfBild(w);
}
static void glBoden(const Welt& w) {
    stkBoden(w);
    if (!w.plan.glut || lrFaehrt(w)) return;
    const float T = w.takt;
    for (auto& s : w.schlote)
        if ((s.warnt() > 0 || s.speit()) && imBlick(s.pos, 32)) kreis(s.pos, .14f, SCHLOT_R + .25f, DAMPF, .1f, .1f), kreis(s.pos, .15f, (SCHLOT_R + .25f) * (s.speit() ? 1.f : s.warnt()), LAVAHELL, .1f, s.speit() ? .7f : .45f);
    for (int i = 0; i < 4; i++)  // die Dampfwolke: ihr Ring wird kleiner, je näher das Ende ist, und blinkt zum Schluss
        if (const auto& p = w.sp[size_t(i)]; p.aktiv && p.dampf > 0 && p.vy <= 0 && (p.dampf > 45 || p.dampf / 6 % 2))
            kreis(p.pos, p.y - .05f, .55f + .85f * float(p.dampf) / SCHLOT_TRAEGT, SPF[i], .14f, .2f);
    for (auto& g : w.ge)
        if (g.lebt && imBlick(g.pos, 30) && (g.art == Art::Murmel || gluehend(g))) kreis(g.pos, .035f, .75f + .22f * float(g.art == Art::Murmel ? g.stapel : 2), mitA(LAVA, .75f), .05f, .3f);
    lvBoden(w), fwBoden(w), zgBoden(w), drBoden(w);
    if (!w.fuLaeuft()) return;
    const auto& s = w.flucht;
    for (auto& q : s.stein)
        if (q.t < FU_FAELLT) kreis(w.fuOrt(q.o), .05f, 1.25f, ROT, .12f, .16f), kreis(w.fuOrt(q.o), .06f, 1.25f * float(q.t) / FU_FAELLT, ROT, .06f, .4f);
    for (auto& d : s.dinge)
        if (d.art == FU_MAUS && !d.weg && imBlick(w.fuOrt(d.o), 30)) kreis(w.fuOrt(d.o), .04f, .85f + .08f * sinf(T * .15f), GOLDGELB, .1f, .15f);
    const float ziel = FU_AB + float(w.spiel.runde) * FU_RUNDE;
    if (!s.fertig)
        for (int k = 0; k < 7; k++) {  // Ziellinie aus hellen und dunklen Feldern
            const V2 o = w.fuOrt({ziel - .5f, -7 + 2.f * float(k)});
            viereck(o, o + V2{1, 0}, o + V2{1, 2}, o + V2{0, 2}, .04f, mitA(k % 2 ? WHITE : GOLDGELB, .55f));
        }
    if (s.pause || s.fertig || s.uhr > 260) return;
    for (int k = 0; k < 3; k++) {  // dorthin
        const V2 o = w.fuOrt({s.lava + 14 + 2.2f * float(k), 0});
        const Color c = mitA(GOLDGELB, .35f + .55f * (int(T / 8) % 3 == k));
        for (float q : {-1.f, 1.f}) viereck(o + V2{.9f, 0}, o + V2{.2f, 0}, o + V2{-.7f, q * 1.3f}, o + V2{0, q * 1.3f}, .06f, c);
    }
}
static void glTakt(const Welt& w) {
    stkTakt(w);
    if (!w.plan.glut) return;
    lvTakt(w), fwTakt(w), zgTakt(w), drTakt(w);
    for (size_t k = 0; k < w.schlote.size(); k++) {
        const auto& s = w.schlote[k];
        if (lrFaehrt(w) || !imBlick(s.pos, 28)) continue;
        if (s.speit())  // die Säule: dicht und hoch, man sieht sie von weitem
            for (int n = 0; n < 2; n++) plus(FA::Staub, s.pos + V2{(zf() - .5f) * 1.1f, (zf() - .5f) * 1.1f}, .3f + .5f * zf(), .75f + .45f * zf(), 26 + 10 * zf(), mitA(n ? DAMPF : WHITE, .85f), {(zf() - .5f) * .01f, .1f + .05f * zf(), 0}, zf() * 360);
        else if ((w.takt + int(k) * 17) % (s.warnt() > 0 ? 4 : 22) == 0) plus(FA::Staub, s.pos + V2{(zf() - .5f) * .8f, (zf() - .5f) * .8f}, .25f, .4f + .35f * zf(), 44, mitA(DAMPF, .7f), {(zf() - .5f) * .015f, .035f + .02f * zf(), 0}, zf() * 360);
    }
    for (int i = 0; i < 4; i++)  // unter den Füßen quillt die Wolke, die ihn trägt
        if (const auto& p = w.sp[size_t(i)]; p.aktiv && p.dampf > 0 && p.vy <= 0 && w.takt % 3 == 0)
            for (int n = 0; n < 2; n++) plus(FA::Staub, p.pos + V2{(zf() - .5f) * 1.2f, (zf() - .5f) * 1.2f}, p.y - .25f, .6f + .35f * zf(), 16, mitA(WHITE, .9f), {0, -.012f, 0}, zf() * 360);
    for (auto& g : w.ge)
        if (g.lebt && imBlick(g.pos) && (gluehend(g) || (g.art == Art::Murmel && g.stapel > 1)) && w.takt % 7 == 0) plus(FA::Funke, g.pos + V2{zf() - .5f, zf() - .5f}, .7f, .28f, 26, LAVAHELL, {(zf() - .5f) * .03f, .05f, 0});
    if (w.fuLaeuft()) {
        const auto& s = w.flucht;
        fuFront += w.spiel.t < 3 ? s.lava - fuFront : (s.lava - fuFront) * .08f;
        if (fuMaus.size() != s.dinge.size() || w.spiel.t < 3) {
            fuMaus.clear();
            for (auto& d : s.dinge) fuMaus.push_back(w.fuOrt(d.o));
        }
        std::array<int, 4> reihe{};
        for (size_t k = 0; k < s.dinge.size(); k++) {
            const auto& d = s.dinge[k];
            if (d.art != FU_MAUS) continue;
            if (!d.weg || d.wer < 0) {
                fuMaus[k] = w.fuOrt(d.o);
                continue;
            }
            const int r = reihe[size_t(d.wer)]++;
            fuMaus[k] = fuMaus[k] + (w.sp[size_t(d.wer)].pos + V2{-1 - .5f * float(r), r % 2 ? .55f : -.55f} - fuMaus[k]) * .13f;
        }
        const V2 vorn = w.fuOrt({fuFront, 0});
        if (imBlick(vorn, 24) && !s.fertig)
            for (int k = 0; k < 2; k++) {
                const V2 o = vorn + V2{-zf() * 1.2f, (zf() - .5f) * 16};
                if (zf() < .55f) plus(FA::Funke, o, .1f, .3f + .3f * zf(), 34, k ? LAVA : LAVAHELL, {.02f + .03f * zf(), .07f + .06f * zf(), 0});
                else if (w.takt % 3 == 0) plus(FA::Staub, o, .3f, .7f + .5f * zf(), 46, mitA({150, 124, 136, 255}, .55f), {.005f, .05f, 0}, zf() * 360);
            }
    }
    const float war = lrVorher;
    lrVorher = w.loren.fahrt;
    if (!lrFaehrt(w)) return void((lrLochLang = 0, lrTorAlt = -99));
    const auto& s = w.loren;
    const float d = s.fahrt >= war && s.fahrt - war < 2 ? s.fahrt - war : w.lrTempo() * DT;
    lrWeite = fmodf(lrWeite + d, 40 * PI), lrMeter = fmodf(lrMeter + d, 600), lrLoch -= d, lrTorAlt -= d;
    if (lrLoch + lrLochLang < -26) lrLochLang = 0;
    const V2 m = w.feldMitte();
    for (int i = 0; i < 4; i++) {
        const auto& l = s.lore[size_t(i)];
        if (!w.sp[size_t(i)].aktiv || l.raus || s.ein) continue;
        const V2 o = m + V2{w.lrSpalte(i), l.z};
        if (l.hoch < .05f && lrFlug(w, i) <= 0 && (w.takt + i * 3) % 6 == 0) plus(FA::Funke, o + V2{-.5f, zf() < .5f ? -.55f : .55f}, .1f, .26f, 14, LAVAHELL, {-.08f, .04f, 0});
        if (l.stoesse > 1 && (w.takt + i) % 6 == 0) plus(FA::Staub, o + V2{-.4f, 0}, .9f, .45f, 34, mitA({120, 104, 120, 255}, .7f), {-.05f, .05f, 0}, zf() * 360);
    }
    if (w.spiel.eile > .2f && w.takt % 2 == 0) plus(FA::Funke, m + V2{24, zf() * 18 - 9}, .4f + 3 * zf(), .5f, 34, {255, 250, 235, 190}, {-1.1f - .5f * w.spiel.eile, 0, 0});  // Fahrtwind
    if (w.takt % 4 == 0) plus(FA::Funke, m + V2{zf() * 44 - 22, zf() * 26 - 13}, -LR_TIEF + .2f, .3f, 60, LAVAHELL, {-.06f, .05f + .03f * zf(), 0});
}
static void glKamera(const Welt& w, V2& ziel, float& weit) {
    if (w.fuLaeuft()) {
        float l = 1e9f, r = -1e9f;
        for (auto& p : w.sp)
            if (p.aktiv) l = std::min(l, p.pos.x), r = std::max(r, p.pos.x);
        ziel = {(l + r) * .5f + (w.flucht.fertig ? 1.f : 3.4f), w.feldMitte().z + .2f}, weit = 35 + std::max(0.f, r - l - 9) * .75f;
    }
    if (lrFaehrt(w)) ziel = w.feldMitte() + V2{1.5f, .2f}, weit = 40 + 3 * w.spiel.eile;
    lvKamera(w, ziel, weit), fdKamera(w, ziel, weit), drKamera(w, ziel, weit), stkKamera(w, ziel, weit);
}
static void glZeichen(const Welt& w) {
    if (w.wellenPause > 0 || w.wahlZeit) return;
    lvZeichen(w, !(bannerZeit > 0 && bannerOben)), fdZeichen(w, !(bannerZeit > 0 && bannerOben)), drZeichen(w, !(bannerZeit > 0 && bannerOben)), stkZeichen(w);
    if (bannerZeit > 0 && bannerOben) return;
    if (w.fuLaeuft() && !w.flucht.fertig) {
        const auto& s = w.flucht;
        viewText(TextFormat("Strecke %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
        viewText(TextFormat("Mäuse %d", s.maeuse), 150, 48, 24, WHITE, 1);
        float vorn = 0;
        for (int i = 0; i < 4; i++)
            if (w.sp[size_t(i)].aktiv) vorn = std::max(vorn, w.fuO(i).x);
        kuStand(std::clamp((vorn - FU_AB) / FU_RUNDE - float(w.spiel.runde - 1), 0.f, 1.f), GOLDGELB, 150, 82, 200);
    }
    if (lrFaehrt(w) && !w.loren.fertig && !w.loren.ein) {
        const auto& s = w.loren;
        viewText(TextFormat("Strecke %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
        viewText(TextFormat("Edelsteine %d von %d", std::min(s.steine, s.soll), s.soll), 150, 48, 24, s.steine >= s.soll ? STEINBLAU : WHITE, 1);
        kuStand(std::min(1.f, float(s.steine) / float(std::max(1, s.soll))), STEINBLAU, 150, 82, 200);
    }
}
static bool glZeile(const Welt& w) {
    const bool viele = w.spielerzahl() > 1;
    if (w.spiel.art == SA::Flucht) {
        const auto& s = w.flucht;
        bool vorGeroell = false, vorSpalte = false;
        for (int i = 0; i < 4; i++)
            for (auto& d : s.dinge)
                if (w.sp[size_t(i)].aktiv && !d.weg) {
                    const float dx = d.o.x - d.halb - w.fuO(i).x;
                    vorGeroell |= d.art == FU_GEROELL && dx > 0 && dx < 3, vorSpalte |= d.art == FU_SPALTE && d.halb > FU_SPALT && dx > 0 && dx < 6;
                }
        viewText(s.fertig                  ? "Alle entkommen!"
                 : w.wellenPause > 0       ? "Lauf!"
                 : s.pause                 ? "Verschnauft kurz, gleich geht es weiter!"
                 : vorSpalte               ? viele ? "Zu breit! Stellt euch auf den Dampf!" : "Zu breit! Stell dich auf den Dampf!"
                 : vorGeroell              ? viele ? "Haut das Geröll mit A weg!" : "Hau das Geröll mit A weg!"
                                           : viele ? "Rennt! B springt über die Spalten" : "Renn! B springt über die Spalten",
                 640, 8, 30, WHITE, 1);
        return true;
    }
    if (w.spiel.art != SA::Loren) return lvZeile(w) || fdZeile(w) || drZeile(w);
    const auto& s = w.loren;
    const bool maus = std::any_of(s.maus.begin(), s.maus.end(), [](auto& f) { return f.z == 1 || f.z == 2; });
    viewText(s.fertig            ? "Juhuuu!"
             : w.wellenPause > 0 ? "Lorenfahrt"
             : s.pause           ? "Festhalten, großer Sprung!"
             : maus              ? viele ? "Haut die Fledermaus mit A weg, sie klaut!" : "Hau die Fledermaus mit A weg, sie klaut!"
             : s.extra && s.steine < s.soll ? "Das Tor ist noch zu: mehr Edelsteine!"
             : w.spiel.runde < 2 ? "Hoch und runter: Gleis wechseln, B: hüpfen, A: Fels weghauen"
                                 : "Balken? Ausweichen! Lücke? Hüpfen!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool glDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (stkDorf(wer, tut, p, dreh, zeit)) return true;
    if (wer == "lore") {  // liegt schief im Aschehaufen
        stelle(T_LR_LORE, p, .12f, dreh, 1.12f).form[3] = tut == "liegt" ? .3f : 0;
        return true;
    }
    if (wer == "glutgeist") {
        stelle(tut == "schlaeft" ? T_FR_SCHLAF : tut == "friert" ? T_FR_STARR : T_FR_GEIST, p, tut == "schlaeft" ? 0 : .1f + .12f * fabsf(sinf(zeit * 3 + p.x)), dreh, 1.2f).form[1] = 1 + .05f * sinf(zeit * 4 + p.x);
        return true;
    }
    if (wer == "drachenaugen") {  // blinzelt aus dem Dunkeln
        stelle(T_DR_AUGEN, p, .06f * sinf(zeit * 1.4f), dreh, 1).form[1] = fmodf(zeit, 3.2f) < .14f ? .8f : 1;
        return true;
    }
    if (wer == "maeusehaus") return stelle(tut == "dunkel" ? T_FW_HAUS_AUS : T_FW_HAUS, p, 0, dreh, 1), true;
    if (wer == "eimer") {
        stelle(tut == "voll" ? T_EI_VOLL : T_EI_EIMER, p, 0, dreh, 1.1f);
        return true;
    }
    if (wer == "drache" || wer == "drachekrank") {
        const bool krank = wer == "drachekrank", niest = krank && fmodf(zeit, 4.f) > 3.4f;
        DrHaltung h;
        h.wurzel = p, h.wdreh = dreh, h.kopf = drLok(p, dreh, 0, 3), h.dreh = dreh + .1f * sinf(zeit * .8f), h.atmet = 1 + .03f * sinf(zeit * 2.4f), h.y = .9f + .1f * sinf(zeit * 2.4f), h.gesund = !krank, h.auge = krank ? niest : 2;
        h.nase = krank ? 1.3f + .1f * sinf(zeit * 4) + .4f * niest : 1, h.kipp = niest ? .3f : 0, h.hebt = tut == "fliegt" ? .1f + .7f * sinf(zeit * 9) : krank ? -.4f : -.1f, h.wy = tut == "fliegt" ? 1.2f + .3f * sinf(zeit * 2) : 0, h.y += h.wy;
        drKoerper(h, zeit * 60, true);
        return true;
    }
    if (wer == "geige") {
        stelle(T_DF_GEIGE, p, .5f + .12f * sinf(zeit * 2), dreh + .4f * sinf(zeit * .9f), 1.5f).form[3] = .1f * sinf(zeit * 1.7f);
        return true;
    }
    if (wer == "staubschloss") return stelle(T_DF_SCHLOSS, p, .1f * sinf(zeit * .8f), dreh, 1), true;
    if (wer == "staubfluse") return stelle(T_DF_FLUSE, p, .1f * fabsf(sinf(zeit * 4 + p.x)), dreh, 1.2f), true;
    if (wer != "grubenmaus") return false;
    const float huepf = tut == "jubelt" ? fabsf(sinf(zeit * 6 + p.x)) * .3f : 0;
    auto& l = stelle(T_GL_MAUS, p, huepf, dreh, 1.3f);
    l.form[1] = 1 + .02f * sinf(zeit * 2.6f + p.x), l.form[3] = tut == "zittert" ? .05f * sinf(zeit * 40) : 0;
    return true;
}
static void glBrocken(V2 o, float y, int n, int was, float gr) {
    for (int k = 0; k < n && scherben.size() < 90; k++) {
        const float a = zf() * 6.28f, v = 1.6f + zf() * 2.8f;
        scherben.push_back({was, 0, o + V2{sinf(a), cosf(a)} * .3f, V2{sinf(a), cosf(a)} * v, y + zf() * .5f, 3.4f + zf() * 3, zf() * 6.28f, gr * (.7f + zf() * .6f)});
    }
}
static bool glEreignis(const Welt& w, const Ereignis& e) {
    if (stkEreignis(w, e)) return true;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    const float hoch = lrFaehrt(w) && e.wert >= 0 && !w.loren.ein ? .5f : 0;
    switch (e.art) {
        case EA::SchlotBlubbert:
            return true;
        case EA::SchlotPufft:
            for (int k = 0; k < 16; k++) plus(FA::Staub, o + V2{(zf() - .5f) * 1.3f, (zf() - .5f) * 1.3f}, .3f + zf(), .7f + .6f * zf(), 34 + 16 * zf(), DAMPF, {(zf() - .5f) * .05f, .09f + .12f * zf(), (zf() - .5f) * .03f}, zf() * 360);
            plus(FA::Ring, o, .1f, 1.9f, 20, DAMPF);
            return true;
        case EA::SchlotHebt:
            if (e.wert >= 0) sagtEinmal("Huiii!", o, DAMPF);
            return true;
        case EA::SchlotOben:
            ringsum(FA::Stern, o, w.sp[size_t(i)].y + .4f, 8, .55f, 26, WHITE, .08f, .05f);
            sagtEinmal("Oben! Jetzt nach vorn!", o, WHITE);
            return true;
        case EA::MurmelTeilt:
            ringsum(FA::Funke, o, .7f, 12, .5f, 28, LAVA, .1f, .11f), ringsum(FA::Staub, o, .4f, 7, .7f, 28, ASCHE, .06f, .03f), plus(FA::Ring, o, .1f, 1.7f, 18, LAVAHELL);
            sagtEinmal("Plopp!", o, LAVAHELL);
            return true;
        case EA::MurmelKlebt:
            plus(FA::Ring, o, .1f, 1.5f, 24, LAVA), ringsum(FA::Funke, o, .6f, 8, .4f, 24, LAVAHELL, -.05f, .05f), sagtEinmal("Wieder zusammen!", o, LAVA);
            return true;
        case EA::KaeferGlueht:
            ringsum(FA::Funke, o, .8f, 9, .4f, 24, LAVAHELL, .06f, .08f), sagtEinmal("Heiß! Abstand!", o, LAVA);
            return true;
        case EA::KaeferKalt:
            for (int k = 0; k < 6; k++) plus(FA::Staub, o + V2{zf() - .5f, zf() - .5f}, .9f, .5f, 34, DAMPF, {0, .05f, 0}, zf() * 360);
            sagtEinmal("Jetzt drauf!", o, GOLDGELB);
            return true;
        case EA::KaeferHeiss:
            plus(FA::Ring, o, .6f, 1.f, 14, LAVA), sagtEinmal("Autsch, heiß!", o, LAVA);
            return true;
        case EA::KaeferWelle:
            plus(FA::Ring, o, .1f, e.wert, 20, LAVAHELL), plus(FA::Ring, o, .3f, e.wert * .8f, 16, LAVA), ringsum(FA::Funke, o, .4f, 16, .5f, 24, LAVA, .1f, .04f);
            wackel = std::max(wackel, .15f);
            return true;
        case EA::FuLos:
            wackel = std::max(wackel, .6f), melden("Der Berg läuft über!", LAVA, 90);
            return true;
        case EA::FuHaut:
            ringsum(FA::Staub, o, .8f, 6, .6f, 22, ASCHE, .06f, .05f), plus(FA::Funke, o, .9f, 1.6f, 9, WHITE), wackel = std::max(wackel, .1f);
            return true;
        case EA::FuBricht:
            glBrocken(o, .6f, 7, T_GL_BROCKEN, .5f), ringsum(FA::Staub, o, .5f, 12, 1.f, 34, ASCHE, .08f, .05f), wackel = std::max(wackel, .2f);
            return true;
        case EA::FuMaus:
            ringsum(FA::Stern, o, 1.f, 6, .4f, 30, GOLDGELB, .06f, .08f), sagtEinmal("Komm mit!", o, GOLDGELB);
            return true;
        case EA::FuFaellt:
        case EA::FuHeiss:
            ringsum(FA::Funke, o, .3f, 14, .5f, 30, LAVA, .09f, .14f), plus(FA::Ring, o, .1f, 1.6f, 18, LAVAHELL);
            sagtEinmal(e.art == EA::FuHeiss ? "Heißer Po!" : "Hoppla!", o, LAVA), wackel = std::max(wackel, .15f);
            return true;
        case EA::FuStein:
            return true;
        case EA::FuTrifft:
            if (e.wert >= 0) return sagtEinmal("Rums!", o, WHITE), true;
            glBrocken(o, .3f, 4, T_GL_BROCKEN, .35f), ringsum(FA::Staub, o, .2f, 9, .8f, 28, ASCHE, .08f, .03f), wackel = std::max(wackel, .15f);
            return true;
        case EA::FuKnapp:
            melden("Schneller! Sie ist gleich da!", LAVA, 60);
            return true;
        case EA::FuRunde:
            melden(int(e.wert) < w.teile() ? "Geschafft! Kurz durchatmen" : "Letzte Strecke!", GOLDGELB, 100);
            return true;
        case EA::FuNochmal:
            melden("Zu oft heiße Füße! Noch einmal, etwas ruhiger", LAVA, 120), wackel = std::max(wackel, .3f);
            return true;
        case EA::FuFertig:
            for (int k = 0; k < 4; k++) ringsum(FA::Stern, o + V2{2, -4.f + 2.6f * k}, 1.5f, 6, .45f, 40, GOLDGELB, .08f, .1f);
            melden(e.wert >= float(3 * w.teile()) ? "Und keine Maus ist zurückgeblieben!" : "Der Lava davongelaufen!", GOLDGELB, 130);
            return true;
        case EA::LrWechselt:
            plus(FA::Funke, o, .2f, .5f, 10, LAVAHELL);
            return true;
        case EA::LrHuepft:
            if (e.nach.x > 0) plus(FA::Ring, o, w.loren.lore[size_t(std::clamp(int(e.wert), 0, 3))].hoch + .3f, 1.5f, 16, WHITE);
            ringsum(FA::Funke, o, .1f, 6, .3f, 16, LAVAHELL, .06f, .05f);
            return true;
        case EA::LrLandet:
            ringsum(FA::Funke, o, .1f, 9, .35f, 18, LAVAHELL, .09f, .06f), wackel = std::max(wackel, .06f);
            return true;
        case EA::LrSchlag:
            plus(FA::Ring, o + V2{1.6f, 0}, 1.f, .9f, 10, WHITE);
            for (int k = 0; k < 11; k++) {  // der Wisch: ein heller Bogen hoch über der Lore, dorthin, wo die Fledermäuse sind
                const float a = -1.5f + .3f * float(k);
                plus(FA::Funke, o + V2{.9f + 1.1f * cosf(a), 1.3f * sinf(a)}, 1.9f + .5f * cosf(a), .55f, 8 + k, WHITE, {.04f * cosf(a), .02f, .04f * sinf(a)});
            }
            return true;
        case EA::LrBricht:
            glBrocken(o, .6f, 6, int(e.nach.x) == LR_BALKEN ? T_LATTE : T_GL_BROCKEN, int(e.nach.x) == LR_BALKEN ? .9f : .4f), ringsum(FA::Staub, o, .7f, 9, .8f, 24, ASCHE, .08f, .05f), wackel = std::max(wackel, .12f);
            return true;
        case EA::LrStein:
            ringsum(FA::Stern, o, 1.f + hoch, 4, .32f, 22, STEINBLAU, .06f, .07f);
            if (int(e.nach.x) == int(e.nach.z)) melden("Genug Edelsteine, das Tor geht auf!", STEINBLAU, 110);
            return true;
        case EA::LrRumst:
            wackel = std::max(wackel, .35f), ringsum(FA::Stern, o, 1.2f, 6, .4f, 26, WHITE, .07f, .06f), ringsum(FA::Funke, o, .3f, 10, .4f, 22, LAVA, .09f, .08f);
            if (int(e.nach.z) != LR_LUECKE) glBrocken(o + V2{.8f, 0}, .7f, 8, int(e.nach.z) == LR_BALKEN ? T_LATTE : T_GL_BROCKEN, int(e.nach.z) == LR_BALKEN ? .9f : .45f);
            return true;
        case EA::LrZerfaellt:
            glBrocken(o, .5f, 10, T_LATTE, 1.1f), wackel = std::max(wackel, .4f);
            melden(w.spielerzahl() > 1 ? TextFormat("%s springt bei einem Freund auf!", HN[int(w.sp[size_t(i)].held)]) : "Die Mäuse bringen eine neue Lore!", GOLDGELB, 100);
            return true;
        case EA::LrNeu:
            ringsum(FA::Stern, o, .8f, 9, .45f, 32, GOLDGELB, .08f, .08f), sagtEinmal("Neue Lore!", o, GOLDGELB);
            return true;
        case EA::LrFledermaus:
            melden("Eine Fledermaus! Sie will Edelsteine", {214, 170, 240, 255}, 80);
            return true;
        case EA::LrKlaut:
            ringsum(FA::Stern, o, 1.6f, 5, .35f, 26, STEINBLAU, .07f, .08f), melden(e.nach.x > 1 ? "Geklaut! Zwei Edelsteine weg" : e.nach.x > 0 ? "Geklaut! Ein Edelstein weg" : "Glück gehabt! Nichts geklaut", {214, 170, 240, 255}, 80);
            return true;
        case EA::LrMausWeg:
            plus(FA::Funke, o, 1.9f, 2.f, 10, WHITE), ringsum(FA::Staub, o, 1.9f, 8, .6f, 24, {206, 170, 226, 255}, .07f, .03f);
            ringsum(FA::Stern, o, 2.2f, 7, .45f, 26, GOLDGELB, .09f, .08f), sagtEinmal("Husch!", o, {214, 170, 240, 255});
            return true;
        case EA::LrSchleife:
            tuWisch = 1, melden(e.wert > .5f ? e.wert > 1.5f ? TextFormat("Das Tor ist zu! Noch %d Edelsteine", int(e.wert)) : "Das Tor ist zu! Noch ein Edelstein" : "Fährt noch jemand mit? Wechselt mal das Gleis!", STEINBLAU, 130);
            return true;
        case EA::LrRunde:
            if (e.wert > 1.5f) melden(e.wert < 2.5f ? "Weiter! Jetzt kommen Fledermäuse" : "Letzte Strecke!", GOLDGELB, 100);
            return true;
        case EA::LrNochmal:
            tuWisch = 1, melden(e.nach.x > 0 ? "Zu wenig Steine für das Tor. Noch einmal!" : "Keine Lore ist mehr ganz. Noch einmal!", LAVA, 110);
            return true;
        case EA::LrSprung:
        case EA::LrFertig:
            lrTorAlt = 3, lrLoch = 4, lrLochLang = std::max(6.f, roundf(w.lrTempo() * (e.art == EA::LrFertig ? 1.15f : .95f)));
            for (int k = 0; k < 4; k++) ringsum(FA::Stern, w.feldMitte() + V2{-1, -4.f + 2.6f * k}, 1.8f, 6, .45f, 40, GOLDGELB, .08f, .1f);
            melden(e.art == EA::LrFertig ? "Das Tor ist offen! Letzter Sprung!" : "Das Tor ist offen!", GOLDGELB, 110);
            return true;
        default:
            return lvEreignis(w, e) || fdEreignis(w, e) || drEreignis(w, e);
    }
}
