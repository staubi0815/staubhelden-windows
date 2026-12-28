// 6-5: der Staubkönig in seinen drei Phasen, der Spiegelsaal und der graue Schleier. Regeln in src/sim/staubkoenig.cpp. Wird von glut.h eingebunden
static const Color STKSTAUB{190, 172, 198, 255}, STKLILA{164, 142, 196, 255};
static const Color STK_BUNT[STK_STEINE] = {{120, 214, 110, 255}, {255, 150, 70, 255}, {110, 200, 255, 255}, {255, 214, 84, 255}, {90, 220, 200, 255}, {255, 110, 120, 255}};
static float stkLiegt = 0;  // so weit ist er im K.O. schon vornübergekippt
static float stkGrau = 0, stkWelt = 0, stkY = .2f, stkHandY = 6, stkFroh = 0;
static int stkLernt[4][2] = {};
static bool stkDa(const Welt& w) { return w.kampf >= 0 && bossDa(w) && w.boss.art == BA::Staubkoenig; }
static bool stkRiesig(const Welt& w) { return stkDa(w) && w.koenig.riesig; }
static bool stkEng(const Welt& w) { return w.plan.grau && stkWelt > .3f; }  // die Wände sind fort, ringsum liegt Lichtental
static bool stkZwilling(const Welt& w) { return w.kampf >= 0 && w.plan.kampf[size_t(w.kampf)].zwillinge; }
static int stkPlatz(const Welt& w) {
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].boss == BA::Staubkoenig) return int(k);
    return -1;
}
static V2 stkRand(V2 m, V2 h, int k, int n, float weg) {  // Punkte rings um den Platz, k von n
    const float um = 4 * (h.x + h.z), s = fmodf(float(k) / float(n) * um, um);
    if (s < 2 * h.x) return m + V2{s - h.x, -h.z - weg};
    if (s < 2 * h.x + 2 * h.z) return m + V2{h.x + weg, s - 2 * h.x - h.z};
    if (s < 4 * h.x + 2 * h.z) return m + V2{h.x - (s - 2 * h.x - 2 * h.z), h.z + weg};
    return m + V2{-h.x - weg, h.z - (s - 4 * h.x - 2 * h.z)};
}
static void stkSpiegelBild(const Welt& w) {  // aus ihnen steigen die Zwillinge
    for (auto& k : w.plan.kampf) {
        if (!k.zwillinge || !imBlick(k.f.mitte(), 40)) continue;
        for (int q = 0; q < 6; q++) stelle(T_STK_SPIEGEL, {k.f.a.x + 3.2f + (k.f.b.x - k.f.a.x - 6.4f) * float(q) / 5, k.f.a.z + .35f}, 0, .06f * sinf(float(q) * 3), .92f);
    }
}
// Lichtental, so klein wie Spielzeug: Die Helden sind mitgewachsen
static void stkSpielzeug(const Welt& w, V2 m, V2 h) {
    if (stkWelt < .02f) return;
    const float T = w.takt;
    for (int k = 0; k < 74; k++) {
        const float reihe = 1.1f + 1.9f * float(k * 7 % 5) + .5f * sinf(float(k) * 2.3f), da = std::clamp(stkWelt * 1.8f - float(k * 13 % 40) / 50, 0.f, 1.f), auf_ = da * (1 + .25f * sinf(da * PI));
        const V2 o = stkRand(m, h, k, 74, reihe);
        if (da <= 0 || !imBlick(o, 27) || (fabsf(o.x - m.x) < 6.5f && o.z < m.z - h.z)) continue;
        const int was = k * 11 % 13;
        const float dreh = float(k) * 1.7f;
        if (was < 6) stelle(was < 4 ? T_SP_TANNE : T_SP_BAUM, o, 0, dreh, (was < 4 ? .62f : .36f) * auf_);
        else if (was < 11) stelle(was % 3 == 0 ? T_SP_HAUS1 : was % 3 == 1 ? T_SP_HAUS2 : T_SP_HAUS3, o, 0, .5f * sinf(dreh), .3f * auf_);
        else if (was == 11) stelle(T_DF_SCHLOSS, o, .2f, -.2f, .24f * auf_);
        else stelle(T_DF_WOLKE, o, 1.1f + .1f * sinf(T * .03f + float(k)), dreh, .45f * auf_);
    }
}
static void stkHaende(const Welt& w, V2 o, float y, float dreh, float zieht, bool hustet, Color c, float ts) {
    const float T = w.takt;
    for (int v : {-1, 1}) {
        const V2 q = drLok(o, dreh, float(v) * (1.75f + .5f * zieht), .5f + .7f * zieht);
        if (hustet && v > 0) stelle(T_STK_HAND, drLok(o, dreh, .1f, 1.25f), y + 2.1f, dreh + PI, .62f, -PI / 2, c, ts);
        else stelle(T_STK_HAND, q, y + 1.25f + .12f * sinf(T * .07f + float(v)) + .3f * zieht, dreh, .75f, -1.1f * zieht, c, ts).form[0] = float(v) < 0 ? -1.f : 1.f;
    }
}
static void stkErinnerung(const Welt& w) {  // alte Bekannte, ganz aus Staub
    const auto& s = w.koenig;
    if (s.wer < 0) return;
    const auto& q = s.geist;
    const float T = w.takt, auf_ = std::min(1.f, float(q.t) / 34), f = auf_ * (1 + .15f * sinf(auf_ * PI));
    if (s.wer == 0) {
        const float hupf = 4 * q.sprung * (1 - q.sprung), platt = hupf > .02f ? 1.f + .12f * hupf : .92f + .05f * sinf(T * .2f);
        weich(T_SK, q.o, 2.6f * hupf, atan2f(q.nach.x - q.von.x, q.nach.z - q.von.z), 1.25f * f, platt, 0, STKSTAUB, .8f);
        stelle(T_KRONE, q.o, 2.6f * hupf + 2.1f * platt * f, .2f, 1.35f * f);
    } else if (s.wer == 1) {
        for (int k = 0; k < 3; k++) stelle(k == 0 ? T_GO_0 : k == 1 ? T_GO_1 : T_GO_2, w.feldMitte() + V2{-w.feldHalb().x - .3f, -1.4f + 5.2f * float(k)}, 0, PI / 2, 1.1f * f, 0, STKSTAUB, .72f), stelle(T_GO_ROHR, w.feldMitte() + V2{-w.feldHalb().x - .3f, -1.4f + 5.2f * float(k)}, 0, PI / 2, 1.1f * f, 0, STKSTAUB, .5f);
    } else {
        stelle(T_BR_WACH, q.o, 0, .15f * sinf(T * .04f), .78f * f, 0, STKSTAUB, .7f), stelle(T_BR_KRONE, q.o, 3.6f * f, .1f * sinf(T * .05f), .78f * f, 0, STKSTAUB, .7f);
    }
    for (auto& f2 : w.gf)  // die Kugeln der Golems
        if (s.wer == 1 && f2.lebt && f2.form == GF::Bahn && f2.wirkt()) {
            const float u = float(f2.t - f2.ansage) / float(std::max(1, f2.dauer));
            stelle(T_DF_FLUSE, f2.pos + (f2.nach - f2.pos) * u, .1f + .15f * fabsf(sinf(u * 20)), PI / 2, 2.1f, 12 * u, {120, 104, 140, 255}, .5f);
        }
}
static void stkKristalle(const Welt& w) {  // drei Staubkristalle nähren seinen Mantel
    const auto& s = w.koenig;
    const float T = w.takt;
    for (size_t k = 0; k < s.kristall.size(); k++) {
        if (s.kristall[k] < 0) continue;
        const auto& g = w.ge[size_t(s.kristall[k])];
        const float voll = float(s.herz[k]) / float(std::max(1, w.astHerzen())), ruck = g.blitz > 0 ? .12f * sinf(float(g.blitz) * 1.6f) : .05f * sigWackel(T);
        const SigTon t = g.blitz > 6 ? SigTon{WHITE, .8f} : zielTon(w, g.pos);
        for (int q = 0; q < 3; q++) {  // eine Gruppe aus drei Spitzen, je Schlag bricht etwas ab
            const float a = 2.1f * float(q) + float(k), gr = (q ? .62f : 1.f) * (.72f + .28f * voll);
            if (q == 2 && voll < .34f) continue;
            auto& l = stelle(T_STAUBKRISTALL, g.pos + V2{sinf(a), cosf(a)} * (q ? .72f : 0.f), 1.05f * gr, a, 2.5f * gr, ruck + (q ? .3f : 0.f), {176, 104, 236, 255}, .35f);
            l.form[1] = q ? 1.4f : 2.f;
            if (!q || g.blitz > 6) sigAn(l, t);  // die große Spitze leuchtet, die kleinen bleiben lila
        }
    }
}
static void stkSteine(const Welt& w) {  // die sechs Klangsteine, für jede Welt einer
    static const int WAS[STK_STEINE] = {T_STK_FLOETE, T_TROMMEL, T_GLOCKENSPIEL, T_RI_TROMPETE, T_ES_AKKORDEON, T_DF_GEIGE};
    static const float GR[STK_STEINE] = {.8f, 1.05f, 1.f, 1.f, .85f, .72f}, HOCH[STK_STEINE] = {.0f, .1f, -.1f, .75f, .05f, .0f};
    const auto& s = w.koenig;
    const float T = w.takt;
    for (int k = 0; k < STK_STEINE; k++) {
        const float da = std::clamp(float(s.sturm - 20 - 9 * k) / 26, 0.f, 1.f), f = da * (1 + .3f * sinf(da * PI)), voll = s.stein[size_t(k)];
        if (da <= 0) continue;
        const V2 o = w.stkStein(k);
        const bool klingt = voll >= 1, spielt = std::any_of(s.spielt.begin(), s.spielt.end(), [&](int q) { return q == k; });
        const float huepf = klingt ? .22f * fabsf(sinf(T * .12f + float(k))) : spielt ? .12f * fabsf(sinf(T * .3f)) : 0;
        stelle(T_KLANGPLATTE, o, -.05f, 0, 1.25f * f, 0, STK_BUNT[k], klingt ? .75f : .2f + .5f * voll);
        auto& l = stelle(WAS[k], o, .3f + HOCH[k] + huepf, .25f * sinf(T * .03f + float(k)) + (klingt ? .2f * sinf(T * .12f) : 0), GR[k] * f * 1.15f, 0, klingt || spielt ? WHITE : STKSTAUB, klingt ? .06f : spielt ? .1f : .45f);
        if (spielt || klingt) l.form[1] = 1 + .08f * sinf(T * .4f);
        stelle(T_KLANGSTEIN, o, 2.7f + .12f * sinf(T * .06f + float(k)), T * .03f, .75f * f, 0, STK_BUNT[k], klingt ? .55f : .3f);
        if (klingt) leuchte(o, 4.2f, .5f);
    }
}
static void stkBild(const Welt& w) {
    if (!w.plan.grau) return;
    stkSpiegelBild(w);
    const int platz = stkPlatz(w);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    const V2 m = f.mitte(), h = f.halb();
    if (!imBlick(m, 46)) return;
    const float T = w.takt;
    if (!stkDa(w)) {
        if (w.kampfZahl > platz) stelle(T_STK_JUNGE_FROH, m, .35f * fabsf(sinf(T * .1f)), .3f * sinf(T * .05f), 1.35f);
        else {  // er wartet und hält sich die Ohren zu
            const V2 o = m + V2{0, -h.z * .3f};
            stelle(T_STK_MANTEL_ZU, o, .3f + .12f * sinf(T * .04f), .05f * sinf(T * .02f), 1);
            for (int v : {-1, 1}) stelle(T_STK_HAND, o + V2{float(v) * .95f, .1f}, 2.95f + .12f * sinf(T * .04f), float(v) * -PI / 2, .7f, -PI / 2);
        }
        return;
    }
    const auto& b = w.boss;
    const auto& s = w.koenig;
    const auto& g = w.ge[size_t(b.teil[0])];
    stkSpielzeug(w, m, h);
    if (b.z == BZ::Befreit) return void(stelle(T_STK_JUNGE_FROH, m, .5f * fabsf(sinf(T * .13f)), .3f * sinf(T * .07f), 1.35f));
    const bool ko = b.z == BZ::Wanken, fest = w.panzerDa(), hell = toenung(g).s > .1f && !fest;  // sein Mantel ist das Einzige, was im Grauen lila bleibt
    const SigTon zt = ko ? sigOffenTon(T) : sigPanzerTon(zielPrallt);
    const Color c = hell ? toenung(g).c : ko || fest ? zt.c : Color{126, 44, 226, 255};
    const float ts = hell ? toenung(g).s * .5f : ko || fest ? zt.s : s.riesig ? .1f : .36f, blick = atan2f(g.blick.x, g.blick.z);
    if (b.z == BZ::Zieht) {
        stkSteine(w);
        const bool froh = s.fertig > 0;
        const float da = std::min(1.f, float(s.sturm) / 30), zittert = froh ? 0 : .03f * sinf(T * .8f);
        stelle(froh ? T_STK_JUNGE_FROH : T_STK_JUNGE, m + V2{zittert, 0}, froh ? .5f * fabsf(sinf(T * .13f)) : 0, s.stille || froh ? 0 : .3f * sinf(T * .02f), 1.35f * da);
        return;
    }
    stkKristalle(w);
    if (s.riesig) {
        const V2 o = g.pos - V2{0, .5f};
        const float holt = b.z == BZ::Angriff && b.angriff == 5 && s.lichter ? std::min(1.f, float(b.t) / float(s.bis)) : 0, waechst = b.z == BZ::Wandel ? std::min(1.f, float(b.t - 90) / 60) : 1;
        auto& l = stelle(T_STK_RIESE, o, -1.2f + stkY - 5 * (1 - waechst), .06f * sinf(T * .025f) + blick * .25f, .92f * (.4f + .6f * waechst), stkLiegt * 1.05f - .1f * holt, c, ts);
        l.form[1] = 1 + .02f * sinf(T * .05f) + .1f * holt, l.form[0] = 1 + .05f * holt;
        const auto& hd = s.hand;
        for (int v : {-1, 1}) {  // die eine sucht, die andere liegt am Rand
            const bool sucht = hd.z && (hd.links ? v < 0 : v > 0);
            const V2 q = sucht ? hd.o : m + V2{float(v) * 6.2f, -h.z + .6f + .2f * sinf(T * .04f + float(v))};
            const float zuckt = sucht && hd.z == 2 ? .12f * sinf(T * .9f) : 0;
            stelle(T_STK_HAND, q + V2{zuckt, -.5f}, sucht ? stkHandY : .55f + .1f * sinf(T * .05f), float(v) * -.12f, sucht ? 2.5f : 2.1f, sucht && hd.z < 3 ? -.12f : 0, c, ts).form[0] = v < 0 ? 1.f : -1.f;
            if (!sucht || hd.z != 4) continue;
            const float wach = s.wach, hupf = .1f * fabsf(sinf(T * (.08f + .3f * wach)));  // der Klangstein steckt oben darin
            stelle(T_KLANGPLATTE, q, 1.95f, 0, .75f, 0, SIG_GELB, .5f);
            auto& st = stelle(T_KLANGSTEIN, q, 2.75f + hupf, T * (.02f + .1f * wach), 1.15f, .1f * sigWackel(T));
            sigAn(st, zielTon(w, hd.o)), leuchte(q, 3.5f + 2 * wach, .4f + .5f * wach);
        }
        return stkErinnerung(w);
    }
    // Phase 1: Der Leisemacher schwebt
    const bool angriff = b.z == BZ::Angriff, sog = angriff && b.angriff == 0, hustet = (b.z == BZ::Luecke || (sog && b.t > b.ansage + STK_SOG)) && (b.schritt < 0 || sog), sitzt = b.z == BZ::Wanken;
    const float zieht = sog ? b.t < b.ansage ? float(b.t) / float(b.ansage) : s.sog : 0;
    float dreh = blick, kipp = hustet ? .2f * fabsf(sinf(T * .22f)) : sitzt ? .1f * sinf(T * .12f) : 0;
    if (b.z == BZ::Wandel) dreh += .02f * float(b.t * b.t) * .2f;
    if (angriff && b.angriff == 2 && w.boss.luft) return;  // steckt im Boden
    const float gr = b.z == BZ::Wandel ? std::max(.05f, 1 - std::max(0.f, float(b.t - 60) / 30)) : b.z == BZ::Auftritt ? std::min(1.f, .3f + float(b.t) / 40) : 1;
    auto& l = stelle(hustet || sitzt ? T_STK_MANTEL_ZU : T_STK_MANTEL, g.pos, stkY, dreh, gr, kipp, c, ts);
    l.form[0] = l.form[2] = 1 + .3f * zieht + .02f * sinf(T * .06f), l.form[1] = 1 - .08f * zieht + (hustet ? .05f * sinf(T * .45f) : 0);
    bool klatscht = false;
    for (auto& k : s.klatsch) {
        if (k.t < 0) continue;
        klatscht = true;
        const V2 e = k.quer ? V2{0, 1} : V2{1, 0};
        const float t = float(k.t), an = float(k.ansage), rein = std::min(1.f, t / 14), zu = std::clamp((t - an + 7) / 7, 0.f, 1.f), weg = std::clamp((t - an - 12) / 14, 0.f, 1.f);
        const float ab = (3.7f + .35f * std::clamp((t - an * .4f) / (an * .5f), 0.f, 1.f) + .05f * sinf(T * 1.1f)) * (1 - zu * zu) + .3f * zu * zu + 1.2f * weg;
        for (int v : {-1, 1}) stelle(T_STK_HAND, k.o + e * (float(v) * ab), .75f + .3f * (1 - zu), atan2f(-float(v) * e.x, -float(v) * e.z), 1.7f * rein * (1 - weg), -PI / 2, {255, 120, 110, 255}, .25f * (1 - zu));
    }
    if (!klatscht && gr >= 1) stkHaende(w, g.pos, stkY, dreh, zieht, hustet, c, ts);
}
// Ein Ring mit goldener Lücke. Liegt wie die anderen Gefahren auf dem Boden
static bool stkRing(const Gefahr& f, int takt) {
    if (f.form != GF::Ring || f.luecke <= 0) return false;
    const float wo = atan2f(f.nach.x, f.nach.z), a = std::min(1.f, float(f.t) / 8), puls = .5f + .5f * sinf(float(takt) * .25f);
    auto bei = [&](float w, float r) { return f.pos + V2{sinf(w), cosf(w)} * r; };
    auto bogen = [&](float von, float bis, float innen, float aussen, float y, Color c) {
        const int n = std::max(2, int((bis - von) * 9));
        for (int k = 0; k < n; k++) {
            const float p = von + (bis - von) * float(k) / float(n), q = von + (bis - von) * float(k + 1) / float(n);
            viereck(bei(p, innen), bei(p, aussen), bei(q, aussen), bei(q, innen), y, c);
        }
    };
    const float r = f.wirkt() ? f.ring() : 1.2f + 1.2f * float(f.t) / float(f.ansage);
    bogen(wo - f.luecke, wo + f.luecke, r + .3f, std::max(r + .4f, 16.f), .05f, mitA(GOLDGELB, a * (.13f + .08f * puls)));  // hier geht es durch
    if (!f.wirkt()) return bogen(wo + f.luecke, wo + 2 * PI - f.luecke, r - .25f, r + .25f, .056f, mitA(ROT, a * .8f)), true;
    bogen(wo + f.luecke, wo + 2 * PI - f.luecke, r - .5f, r + .5f, .054f, ROT);
    bogen(wo + f.luecke, wo + 2 * PI - f.luecke, r - .1f, r + .12f, .058f, ROTHELL);
    bogen(wo - f.luecke, wo + f.luecke, r - .16f, r + .16f, .06f, GOLDGELB);
    for (float v : {-1.f, 1.f}) bogen(wo + v * f.luecke - .12f / r, wo + v * f.luecke + .12f / r, r - .6f, r + .6f, .062f, WHITE);
    return true;
}
static void stkLichter(const Welt& w) {  // Staubdecke: alles wird rot, nur im goldenen Licht nicht
    if (!stkDa(w) || !w.koenig.lichter || w.boss.z != BZ::Angriff) return;
    const int bis = w.koenig.bis;
    if (w.boss.t > bis) return;
    const V2 m = w.feldMitte(), h = w.feldHalb();
    const float u = float(w.boss.t) / float(bis), puls = .5f + .5f * sinf(float(w.takt) * .2f);
    viereck(m - h, m + V2{h.x, -h.z}, m + h, m + V2{-h.x, h.z}, .06f, mitA(ROT, .12f + .4f * u * u + (u > .8f ? .12f * puls : 0)));
    for (int k = 0; k < w.koenig.lichter; k++) kreis(w.koenig.licht[size_t(k)], .075f, STK_LICHT + .14f, WHITE, .14f, 1), kreis(w.koenig.licht[size_t(k)], .085f, STK_LICHT, ColorLerp({255, 214, 84, 255}, {255, 240, 150, 255}, puls), .1f, 1);
}
static void stkBoden(const Welt& w) {
    if (!stkDa(w)) return;
    const auto& b = w.boss;
    const auto& s = w.koenig;
    const float T = w.takt, puls = .5f + .5f * sinf(T * .2f);
    if (b.z == BZ::Befreit) return;
    const V2 o = w.ge[size_t(b.teil[0])].pos;
    if (s.sog > 0 || (b.z == BZ::Angriff && b.angriff == 0 && b.t < b.ansage)) {  // Strudel
        const float voll = std::max(s.sog, .3f);
        for (int k = 0; k < 4; k++) {
            const float r = 7 * (1 - fmodf(T * .012f + float(k) * .25f, 1.f));
            kreis(o, .045f, r, mitA(STKLILA, voll * .7f), .1f, 0);
        }
    }
    if (b.luft && b.angriff == 2) kreis(o, .05f, 1.35f + .15f * puls, {40, 30, 62, 190}, .5f, .6f);
    if (s.hand.z == 1 || s.hand.z == 2) kreis(s.hand.o, .05f, 1.9f + .1f * puls, {40, 30, 62, 170}, .5f, .5f);
    if (b.z != BZ::Zieht) return;
    if (!s.stille)
        for (int k = 0; k < STK_STEINE; k++) {
            const V2 q = w.stkStein(k);
            const float v = s.stein[size_t(k)];
            if (s.sturm < 40 + 9 * k) continue;
            if (v < 1) kreis(q, .06f, STK_STEIN + .08f * puls, GOLDGELB, .12f, .1f);
            if (v > 0 && v < 1) kreis(q, .07f, STK_STEIN * v, STK_BUNT[k], .08f, .5f);
        }
    if (s.stille >= STK_STILLE && !s.fertig) {
        kreis(o, .06f, STK_NAH + .1f * puls, GOLDGELB, .14f, .14f), kreis(o, .07f, STK_NAH * s.umarmt, {255, 150, 170, 255}, .08f, .4f);
        for (float r = 6 - fmodf(T * .03f, 1.6f); r > STK_NAH; r -= 1.6f)  // Pfeile: alle zu ihm
            for (int k = 0; k < 6; k++) {
                const V2 e{sinf(float(k) * PI / 3), cosf(float(k) * PI / 3)}, q{-e.z, e.x}, p = o + e * r;
                for (float v : {-1.f, 1.f}) viereck(p, p + e * .35f, p + e * .75f + q * (v * .5f), p + e * .4f + q * (v * .5f), .065f, mitA(GOLDGELB, .7f));
            }
    }
}
static void stkTakt(const Welt& w) {
    if (!w.plan.grau) return void((stkGrau = stkWelt = stkFroh = 0));
    const float T = w.takt, soll = (1 - w.stkFarbe()) * .95f;
    stkGrau += (soll - stkGrau) * (w.takt < 3 ? 1.f : .03f);
    stkWelt += ((stkRiesig(w) && (w.boss.z != BZ::Wandel || w.boss.t > 110) ? 1.f : 0.f) - stkWelt) * .035f;
    const int platz = stkPlatz(w);
    if (platz >= 0 && w.kampfZahl > platz && w.kampf < 0 && w.takt % 9 == 0) plus(FA::Stern, w.plan.kampf[size_t(platz)].f.mitte() + V2{(zf() - .5f) * 6, (zf() - .5f) * 4}, .5f + 2 * zf(), .35f, 50, STK_BUNT[w.takt / 9 % 6], {0, .04f, 0});
    if (!stkDa(w)) return void(stkY = .25f);
    const auto& b = w.boss;
    const auto& s = w.koenig;
    if (b.z == BZ::Befreit) {
        if (w.takt % 4 == 0) plus(FA::Stern, w.feldMitte() + V2{(zf() - .5f) * 16, (zf() - .5f) * 10}, .5f + 3 * zf(), .4f, 60, STK_BUNT[w.takt / 4 % 6], {0, .04f, 0});
        return;
    }
    const auto& g = w.ge[size_t(b.teil[0])];
    float y = .28f + .14f * sinf(T * .055f);
    const bool an = b.z == BZ::Angriff;
    if (b.z == BZ::Wanken) y = s.riesig ? -.7f : -.05f;
    if (b.z == BZ::Luecke && !s.riesig) y = .1f + .06f * fabsf(sinf(T * .22f));
    if (an && b.angriff == 2 && !b.luft && b.t < 24) y = -.2f * float(b.t);
    if (an && b.angriff == 2 && stkY < -2 && !b.luft && b.t > 40) stkY = 2.2f;
    if (b.z == BZ::Wandel && !s.riesig) y = .3f + .02f * float(b.t);
    stkY += (y - stkY) * .2f;
    if (b.luft) stkY = -4;
    const auto& h = s.hand;
    const float hy = h.z == 1 ? 4.6f : h.z == 2 ? h.t > std::max(26, b.ansage * 3 / 4) - 8 ? .5f : 4.9f : h.z >= 3 ? .42f : 6.f;
    stkHandY += (hy - stkHandY) * (h.z == 2 || h.z == 3 ? .4f : .12f);
    if (s.sog > .1f && w.takt % 2 == 0) {
        const float a = zf() * 6.28f, r = 4 + 6 * zf();
        plus(FA::Staub, g.pos + V2{sinf(a), cosf(a)} * r, .2f + zf(), .5f, 32, mitA(STKSTAUB, .8f), {-sinf(a + .5f) * r / 32, .01f, -cosf(a + .5f) * r / 32}, zf() * 360);
    }
    if (b.z == BZ::Wandel) {
        const float a = zf() * 6.28f, r = 6 + 8 * zf();
        for (int k = 0; k < 2; k++) plus(FA::Staub, g.pos + V2{sinf(a + float(k)), cosf(a + float(k))} * r, .3f + 2 * zf(), .8f + .8f * zf(), 34, STKSTAUB, {-sinf(a + float(k)) * r / 34, .03f, -cosf(a + float(k)) * r / 34}, zf() * 360);
        if (b.t > 84 && b.t < 100) ringsum(FA::Staub, g.pos, 1.5f, 8, 2.4f, 50, STKSTAUB, .22f, .08f), wackel = std::max(wackel, .4f);
    }
    if (s.riesig && stkWelt > .12f && stkWelt < .42f)  // eine Staubwolke deckt zu, wie sich die Welt verwandelt
        for (int k = 0; k < 7; k++) plus(FA::Staub, w.feldMitte() + V2{(zf() - .5f) * 32, (zf() - .5f) * 22}, .4f + 2 * zf(), 2.6f, 46, STKSTAUB, {0, .03f, 0}, zf() * 360);
    if (s.riesig && w.takt % 12 == 0) plus(FA::Staub, g.pos + V2{(zf() - .5f) * 8, 0}, 1 + 3 * zf(), .8f, 50, mitA(STKSTAUB, .7f), {(zf() - .5f) * .03f, .02f, .02f}, zf() * 360);
    if (s.wer >= 0 && w.takt % 4 == 0) plus(FA::Staub, s.geist.o + V2{(zf() - .5f) * 2.4f, (zf() - .5f)}, .3f + zf(), .6f, 34, mitA(STKSTAUB, .8f), {0, .03f, 0}, zf() * 360);
    stkLiegt += ((b.z == BZ::Wanken ? 1.f : 0.f) - stkLiegt) * (b.z == BZ::Wanken ? .16f : .1f);
    if (h.z == 4 && std::any_of(s.spielt.begin(), s.spielt.end(), [](int q) { return q >= 0; }) && w.takt % 8 == 0) notenflug(h.o, 2.6f, 1, SIG_GELB);
    if (w.panzerDa() && w.takt % 4 == 0)  // Staub zieht von den Kristallen zu ihm
        for (int k : s.kristall)
            if (k >= 0) {
                const V2 o = w.ge[size_t(k)].pos, d = g.pos - o;
                plus(FA::Staub, o, 1.1f, .55f, 40, {186, 120, 240, 230}, {d.x / 40, .02f, d.z / 40}, zf() * 360);
            }
    if (b.z == BZ::Luecke && !s.riesig && b.schritt < 0 && w.takt % 16 == 0) plus(FA::Staub, g.pos + g.blick * 1.2f, 2.3f, .7f, 26, STKSTAUB, {g.blick.x * .07f, .02f, g.blick.z * .07f}, zf() * 360);
    if (b.z != BZ::Zieht) return;
    const V2 m = w.feldMitte();
    if (!s.stille && !s.fertig)  // der Sturm kreist um ihn
        for (int k = 0; k < 2; k++) {
            const float a = zf() * 6.28f, r = 2.6f + 1.4f * zf(), v = .16f;
            plus(FA::Staub, m + V2{sinf(a), cosf(a)} * r, .2f + 3.2f * zf(), .6f + .5f * zf(), 26, mitA(STKSTAUB, .75f), {cosf(a) * v, .02f, -sinf(a) * v}, zf() * 360);
        }
    for (int k = 0; k < STK_STEINE; k++) {
        const bool spielt = std::any_of(s.spielt.begin(), s.spielt.end(), [&](int q) { return q == k; });
        if ((spielt && w.takt % 7 == 0) || (s.stein[size_t(k)] >= 1 && !s.stille && w.takt % 26 == k * 4)) notenflug(w.stkStein(k), 1.8f, 1, STK_BUNT[k]);
    }
    if (std::any_of(s.drueckt.begin(), s.drueckt.end(), [](bool d) { return d; }) && w.takt % 6 == 0) plus(FA::Stern, m + V2{(zf() - .5f) * 2, 0}, 1.4f + zf(), .3f, 40, {255, 150, 170, 255}, {0, .04f, 0});
    if (s.fertig && w.takt % 3 == 0) plus(FA::Stern, m + V2{(zf() - .5f) * 18, (zf() - .5f) * 12}, 3 * zf(), .4f, 50, STK_BUNT[w.takt / 3 % 6], {0, .05f, 0});
}
static void stkKamera(const Welt& w, V2& ziel, float& weit) {
    if (!stkDa(w) || w.kampf < 0) return;
    if (w.koenig.riesig) {  // nach oben schauen, aber niemanden unten verlieren
        float tief = ziel.z;
        for (auto& p : w.sp)
            if (p.aktiv) tief = std::max(tief, p.pos.z);
        ziel.z -= std::clamp(6.5f - (tief - ziel.z), 0.f, 2.8f), weit += 5;
    }
    if (w.boss.z == BZ::Zieht) {
        const float nah = w.koenig.stille ? std::min(1.f, float(w.koenig.stille) / 100) : 0;
        ziel = w.feldMitte() + V2{0, .3f - .2f * nah}, weit = 37 - 12 * nah;
    }
}
static const char* stkPose(const Welt& w, int i) {
    if (!stkDa(w)) return nullptr;
    const auto& s = w.koenig;
    if (w.boss.z == BZ::Befreit || s.fertig) return "Cheer";
    return s.drueckt[size_t(i)] ? "Sit_Floor_Idle" : nullptr;
}
static void stkZeichen(const Welt& w) {
    if (!stkDa(w)) return;
    const auto& s = w.koenig;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase) continue;
        if (s.hand.z == 4 && w.aufgabe() == ZS::Faust) {
            if (laenge(p.pos - s.hand.o) < STK_FAUST) drHilfe(w, i, p.pos, 3.2f, "spielen!", 0, s.wach);
        } else if (w.boss.z == BZ::Zieht && s.stille >= STK_STILLE && !s.fertig) drHilfe(w, i, p.pos, 3.2f, laenge(p.pos - w.feldMitte()) < STK_NAH ? "drücken!" : "zu ihm!", 0, s.drueckt[size_t(i)] ? s.umarmt : 0);
        else if (w.boss.z == BZ::Zieht && !s.stille && s.sturm > 90) {
            int nah = -1;
            for (int k = 0; k < STK_STEINE; k++)
                if (s.stein[size_t(k)] < 1 && laenge(p.pos - w.stkStein(k)) < STK_STEIN) nah = k;
            if (nah >= 0) drHilfe(w, i, p.pos, 3.2f, "spielen!", 0, s.stein[size_t(nah)]);
        } else if (s.lichter && w.boss.z == BZ::Angriff && !w.stkHell(p.pos) && stkLernt[i][0] < 3)
            sagtEinmal("Ins Licht!", p.pos, GOLDGELB);
    }
}
static void stkLeiste(const Welt& w) {  // Phase 3 hat keine Lebensleiste
    const auto& s = w.koenig;
    const bool viele = w.spielerzahl() > 1;
    if (s.stille && s.stille < STK_STILLE) return;  // ganz still
    viewText(s.fertig   ? "Das ganze Orchester spielt!"
             : s.stille ? viele ? "Drückt ihn ganz fest!" : "Drück ihn ganz fest!"
                        : viele ? "Spielt die Klangsteine an!" : "Spiel die Klangsteine an!",
             640, 4, 34, {255, 238, 170, 255}, 1);
    if (s.stille) return kuStand(s.fertig ? 1.f : s.umarmt, {255, 150, 170, 255}, 640, 56, 420);
    for (int k = 0; k < STK_STEINE; k++) {
        const Vector2 o{515 + 50.f * float(k), 64};
        const float v = s.stein[size_t(k)];
        DrawCircleV(o, 19, {40, 30, 62, 235});
        DrawCircleV(o, 15, v >= 1 ? STK_BUNT[k] : Color{96, 84, 116, 255});
        if (v > 0 && v < 1) DrawCircleSector(o, 15, -90, -90 + 360 * v, 24, STK_BUNT[k]);
        if (v >= 1) DrawTexturePro(tZeichen, zei(3), {o.x - 11, o.y - 11, 22, 22}, {}, 0, WHITE);
    }
}
static bool stkEreignis(const Welt& w, const Ereignis& e) {
    static const char* const DAZU[STK_STEINE] = {"Die Flöte singt!", "Die Trommel wirbelt!", "Das Glockenspiel klingelt!", "Die Trompete schmettert!", "Das Akkordeon schnauft mit!", "Die Geige jubelt!"};
    static const char* const ALTE[3] = {"Der Schleimkönig? Aus Staub!", "Die Golems? Aus Staub!", "Der Baumriese? Aus Staub!"};
    const int k = int(e.wert);
    switch (e.art) {
        case EA::StkSog: sagtEinmal("Weg von ihm!", e.pos, WHITE); return true;
        case EA::StkHustet: sagtEinmal("Hust! Hust!", e.pos, WHITE), ringsum(FA::Staub, e.pos, 2, 10, .9f, 34, STKSTAUB, .1f, .04f); return true;
        case EA::StkHaende: return true;
        case EA::StkKlatscht: ringsum(FA::Staub, e.pos, .9f, 12, .8f, 26, WHITE, .13f, .03f), plus(FA::Ring, e.pos, .8f, 2.2f, 14, WHITE), wackel = std::max(wackel, .18f); return true;
        case EA::StkSinkt: ringsum(FA::Staub, e.pos, .3f, 12, 1.1f, 34, STKLILA, .1f, .03f); return true;
        case EA::StkTaucht: ringsum(FA::Staub, e.pos, .4f, 16, 1.2f, 34, STKLILA, .16f, .08f), wackel = std::max(wackel, .3f); return true;
        case EA::StkZielt: return true;
        case EA::StkPatscht: ringsum(FA::Staub, e.pos, .3f, 18, 1.5f, 38, STKSTAUB, .2f, .05f), wackel = std::max(wackel, .45f); return true;
        case EA::StkWaechst: ringsum(FA::Staub, e.pos, 1, 22, 2.4f, 60, STKSTAUB, .25f, .1f), wackel = .6f; return true;
        case EA::StkHieb: ringsum(FA::Funke, e.pos, 1, 7, .34f, 22, {214, 160, 255, 255}, .1f, .08f), wackel = std::max(wackel, .15f); return true;
        case EA::StkSplittert: ringsum(FA::Funke, e.pos, .9f, 18, .6f, 40, {214, 160, 255, 255}, .16f, .13f), ringsum(FA::Stern, e.pos, 1, 8, .4f, 36, WHITE, .09f, .1f), wackel = std::max(wackel, .4f); return true;
        case EA::StkFaust: ringsum(FA::Staub, e.pos, .8f, 18, 1.5f, 40, STKSTAUB, .2f, .06f), ringsum(FA::Stern, e.pos, 2, 12, .5f, 44, SIG_GELB, .12f, .1f), wackel = std::max(wackel, .5f); return true;
        case EA::StkErinnert: sagtEinmal(ALTE[std::clamp(k, 0, 2)], e.pos, STKSTAUB), ringsum(FA::Staub, e.pos, .4f, 14, 1.4f, 40, STKSTAUB, .1f, .08f); return true;
        case EA::StkPlumpst: ringsum(FA::Staub, e.pos, .2f, 14, 1.1f, 32, STKSTAUB, .17f, .04f), wackel = std::max(wackel, .3f); return true;
        case EA::StkLaedt: return true;
        case EA::StkSchuss: wackel = std::max(wackel, .25f); return true;
        case EA::StkLuft: if (viewHilfen == 1) melden(w.spielerzahl() > 1 ? "Alle ins goldene Licht!" : "Schnell ins goldene Licht!", GOLDGELB, 110); return true;
        case EA::StkDecke:
            for (int q = 0; q < 26; q++) plus(FA::Staub, e.pos + V2{(zf() * 2 - 1) * w.feldHalb().x, (zf() * 2 - 1) * w.feldHalb().z}, .4f + 2 * zf(), 2 + zf(), 50, STKSTAUB, {0, .01f, .04f}, zf() * 360);
            for (int i = 0; i < 4; i++) stkLernt[i][0] += w.sp[size_t(i)].aktiv && w.stkHell(w.sp[size_t(i)].pos);
            return true;
        case EA::StkSturm:
            ringsum(FA::Staub, e.pos, 1.5f, 24, 2.6f, 70, STKSTAUB, .3f, .1f), wackel = .7f;
            if (std::any_of(w.ereignisse.begin(), w.ereignisse.end(), [](auto& q) { return q.art == EA::Neustart; })) return true;  // „Noch einmal!" bleibt stehen
            snprintf(banner, sizeof banner, "Da sitzt ja ein kleiner Junge!"), snprintf(banner2, sizeof banner2, w.spielerzahl() > 1 ? "Er war ganz allein. Spielt ihm etwas vor!" : "Er war ganz allein. Spiel ihm etwas vor!"), bannerZeit = 200; return true;
        case EA::StkSpielt: return true;
        case EA::StkKlingt: melden(DAZU[std::clamp(k, 0, STK_STEINE - 1)], STK_BUNT[std::clamp(k, 0, STK_STEINE - 1)], 100), ringsum(FA::Stern, e.pos, 1.4f, 16, .5f, 50, STK_BUNT[std::clamp(k, 0, STK_STEINE - 1)], .13f, .06f), plus(FA::Ring, e.pos, .3f, 7, 40, STK_BUNT[std::clamp(k, 0, STK_STEINE - 1)]); return true;
        case EA::StkStille: return true;
        case EA::StkRing: return true;
        case EA::StkUmarmt: return true;
        case EA::StkGeschafft: ringsum(FA::Stern, e.pos, 1.4f, 26, .7f, 70, {255, 150, 170, 255}, .2f, .1f), plus(FA::Ring, e.pos, .3f, 14, 60, GOLDGELB); return true;
        default: return false;
    }
}
// Im Bilderbuch und im Dorf: der König im Mantel, der Junge und die Spieluhr
static bool stkDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "staubkoenig") {  // hält sich die Ohren zu
        const float y = .25f + .1f * sinf(zeit * 2);
        stelle(T_STK_MANTEL_ZU, p, y, dreh + .05f * sinf(zeit), 1);
        for (int v : {-1, 1}) stelle(T_STK_HAND, drLok(p, dreh, float(v) * .95f, .1f), y + 2.65f, dreh - float(v) * PI / 2, .7f, -PI / 2);
        return true;
    }
    if (wer == "flaum" || wer == "flaumtraurig") {
        const bool froh = wer == "flaum";
        auto& l = stelle(froh ? T_STK_JUNGE_FROH : T_STK_JUNGE, p + V2{tut == "zittert" ? .02f * sinf(zeit * 30) : 0, 0}, tut == "jubelt" ? .3f * fabsf(sinf(zeit * 5.5f)) : 0, dreh, 1.15f);
        l.form[1] = 1 + .02f * sinf(zeit * 2.4f), l.form[3] = tut == "winkt" ? .1f * sinf(zeit * 5) : 0;
        return true;
    }
    if (wer == "floete") return stelle(T_STK_FLOETE, p, .5f + .1f * sinf(zeit * 2), dreh, 1.3f), true;
    if (wer != "spieluhr") return false;
    stelle(T_STK_UHR, p, 0, dreh, 1.2f);
    if (tut == "klingt" && fmodf(zeit, .5f) < .02f) plus(FA::Stern, p + V2{(zf() - .5f) * 1.2f, .2f}, 1.6f, .3f, 60, STK_BUNT[int(zeit * 2) % 6], {(zf() - .5f) * .02f, .02f, 0});
    return true;
}
