// Welt 7, Flimmerwüste: Treibsand, Rollskorpion, die Karawane und der Fliegende Teppich.
// Regeln in src/sim/wueste.cpp und teppich.cpp. Nur für view.cpp. Der Boden selbst: F_STRAND in view.cpp (flut.w unter 0)
static float tpWeite = 0, tpMeter = 0, tpVorher = 0, tpFahne = 0;
static bool tpWar = false;
static const Color KRLILA{190, 140, 255, 255};
static const Color WSSAND{246, 212, 146, 255}, SANDHELL{255, 236, 190, 255}, SKLILA{190, 150, 236, 255}, OASE{120, 220, 214, 255};
static void oaBild(const Welt& w), oaBoden(const Welt& w), oaTakt(const Welt& w), oaKamera(const Welt& w, V2& ziel, float& weit, float& steil), huZeichen(const Welt& w), loeweTier(const Welt& w, int i);  // oasen.h
static bool oaEreignis(const Welt& w, const Ereignis& e), huZeile(const Welt& w), oaDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static const char* oaPose(const Welt& w, int i);
static void stBild(const Welt& w), stBoden(const Welt& w), stTakt(const Welt& w), stZeichen(const Welt& w);  // sturm.h
static void pyBild(const Welt& w), pyBoden(const Welt& w), pyTakt(const Welt& w), pyZeichen(const Welt& w), pyKamera(const Welt& w, V2& ziel, float& weit, float& steil), mumieTier(const Welt& w, int i);  // pyramide.h
static bool pyEreignis(const Welt& w, const Ereignis& e), pyZeile(const Welt& w), pyDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static const char* pyPose(const Welt& w, int i);
static bool stEreignis(const Welt& w, const Ereignis& e), stDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static void ringFuer(int i, Vector2 m, float voll, bool quer, const char* text, int takt, bool laeuft, int welche);
static int tpTief = -999;  // da schleifte er zuletzt durch den Sand
static bool tpFliegt(const Welt& w) { return w.tpLaeuft() && w.spiel.t > 0 && w.teppich.fertig < TP_LAND; }
static float wsTief(const Gegner& g) { return g.sand > 0 ? .36f * kopf(g) * std::min(1.f, float(g.sand) / 14.f) : -anHopp(g); }  // beim Hereinlaufen hüpfen sie über den Rand
static float wsDeck(const Welt& w, int i) {
    if (tpFliegt(w)) return w.teppich.ein ? 0 : .08f;
    const auto& p = w.sp[size_t(i)];
    if (p.sinkt) {
        const float u = float(p.sinkt) / SAND_WEG;
        return u < 1 ? -.35f - 2.f * u * u : -9.f;
    }
    return w.plan.pyramide ? w.wurfHoch(i) : p.y < .1f ? -.35f * std::min(1.f, float(p.sinkTief) / 46) : 0;
}
static const char* wsPose(const Welt& w, int i) {
    if (w.plan.pyramide) return pyPose(w, i);
    if (!tpFliegt(w)) return w.sp[size_t(i)].sinkt ? "Cheer" : oaPose(w, i);
    const auto& s = w.teppich;
    const int seit = w.takt - s.druck[size_t(i)];
    return s.haengt[size_t(i)] || s.ein ? "Jump_Idle" : s.fertig || s.wackelt || seit < 16 ? "Cheer" : "Sit_Floor_Idle";
}
static void wsFlut(const Welt* w, float* flut, float* zeit) {  // Dünen statt Meer. Im Flug ist alles Düne und zieht vorbei
    flut[0] = -99, flut[1] = 0, flut[2] = 0, flut[3] = -1, zeit[1] = zeit[2] = 0;
    if (w && tpFliegt(*w)) flut[2] = -9, zeit[1] = tpWeite;
}
// ---------- Rollskorpion ----------
static void skorpionLage(V2 p, float y, float dreh, float gr, float kippSchwanz, float lang, float kipp = 0, Toenung t = {WHITE, 0}, float quer = 0, float hoch = 1) {
    const V2 e{sinf(dreh), cosf(dreh)};
    auto& l = stelle(T_WU_SKORPION, p, y, dreh, gr, kipp, t.c, t.s);
    l.form[3] = quer, l.form[1] = hoch;
    if (kipp > 1) return;  // liegt auf dem Rücken, der Schwanz ist darunter
    stelle(T_WU_SCHWANZ, p - e * (.72f * gr), y + .38f * gr * hoch, dreh, gr, kippSchwanz, t.c, t.s).form[1] = lang;
}
static void skorpionSticht(const Gegner& g, float gr, float& kipp, float& lang) {  // so weit muss er sich strecken, damit die Spitze im Kreis landet
    const float weit = std::max(.4f, laenge(g.nach - g.pos)) / gr + .72f, d = std::max(1.2f, std::hypot(weit, .4f));
    lang = std::sqrt(std::max(.3f, d * d - .52f)) / 1.12f;
    kipp = atan2f(weit, -.4f) - atan2f(.72f, 1.12f * lang);
}
static void wsTier(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    if (g.art == Art::Loewe) return loeweTier(w, i);
    if (g.art == Art::Mumie) return mumieTier(w, i);
    const float dreh = atan2f(g.blick.x, g.blick.z), T = w.takt, t = schritt[4 + i] * .9f + i;
    const auto ton = toenung(g);
    const float da = 1.12f * (entsteht(g) ? std::min(1.f, .25f + g.t / 45.f) : 1) * (g.blitz > 0 ? 1 + .13f * sinf(g.blitz * .39f) : 1), an = std::min(1.f, float(g.t) / std::max(1, g.dauer));
    if (g.z == GZ::Ansage && g.zahl == 3 && g.eis <= 0) {
        if (g.rutscht) return void(stelle(T_WU_RAD, g.pos, .8f * da, dreh, da, fmodf(g.rad / .72f, 2 * PI), ton.c, ton.s));
        if (an < .3f) return skorpionLage(g.pos, .1f + an, dreh, da, 1.2f * an / .3f, 1.1f, -.9f * an / .3f, ton);
        const float u = (an - .3f) / .7f;  // dreht auf der Stelle durch, bevor er losschießt
        auto& l = stelle(T_WU_RAD, g.pos - g.blick * (.25f * u), .8f * da + .05f * fabsf(sinf(T * .9f)), dreh, da, -7.f * u * u, ton.c, ton.s);
        l.form[3] = .1f * sinf(T * 1.3f) * u;
        return;
    }
    if (g.zahl == 4 && g.z == GZ::Betaeubt) return skorpionLage(g.pos, .82f * da, dreh, da, 0, 1, PI, ton, .16f * sinf(T * .32f + i), 1 + .05f * sinf(T * .6f));
    float kipp = .1f * sinf(T * .07f + i), lang = 1 + .04f * sinf(T * .1f + i), quer = 0, y = 0, hoch = 1;
    if (rennt(g) && g.eis <= 0) quer = .07f * sinf(t * 2), y = .05f * fabsf(sinf(t * 2));
    if (g.z == GZ::Ansage && g.zahl == 1) {  // holt weit nach hinten aus, dann schnellt der Schwanz vor
        float vor, weit;
        skorpionSticht(g, da, vor, weit);
        const float u = std::clamp((float(g.t) - float(g.dauer) + 7) / 6, 0.f, 1.f), aus = std::min(1.f, an * 1.8f);
        kipp = (-.55f * aus + .05f * sinf(T * 1.1f) * aus) * (1 - u) + vor * u, lang = (1 + .3f * aus) * (1 - u) + weit * u, hoch = 1 - .14f * aus * (1 - u);
    }
    if (g.z == GZ::Pause && (g.zahl == 2 || g.t < 10)) {  // steckt fest und zerrt
        float vor, weit;
        skorpionSticht(g, da, vor, weit);
        const float los = std::clamp(float(g.t - (g.zahl == 2 ? g.dauer - 12 : 2)) / 9, 0.f, 1.f), zerrt = g.zahl == 2 ? sinf(T * .5f) : 0;
        kipp = vor * (1 - los) + .03f * zerrt, lang = weit * (1 - los) + los, quer = .1f * zerrt, hoch = 1 + .05f * sinf(T * .9f);
    }
    if (g.z == GZ::Betaeubt) quer = .16f * sinf(g.t * .19f), kipp = .3f;
    skorpionLage(g.pos, y, dreh, da, kipp, lang, 0, ton, quer, hoch);
}
static void radSpur(const Welt& w, const Gegner& g) {  // die gebogene Bahn füllt sich, bevor er losrollt
    const float lang = radLang(g), an = g.rutscht ? 1.f : std::min(1.f, float(g.t) / std::max(1, g.dauer));
    V2 vor = radOrt(g, g.rad), q{};
    for (float s = g.rad + .5f; s <= lang + .01f; s += .5f) {
        const V2 o = radOrt(g, s), r = norm(o - vor), n{r.z * .62f, -r.x * .62f};
        if (s < g.rad + .6f) q = n;
        const bool voll = s / lang <= an;
        viereck(vor + q, vor - q, o - n, o + n, .05f, mitA(voll ? ROT : GOLDGELB, voll ? .5f : .28f));
        vor = o, q = n;
    }
    const V2 r = norm(radOrt(g, lang) - radOrt(g, lang - .3f)), n{r.z, -r.x};  // Pfeilspitze
    viereck(vor + n * 1.1f, vor - n * 1.1f, vor + r * 1.1f, vor + r * 1.1f, .055f, mitA(an > .98f ? ROT : GOLDGELB, .55f));
    (void)w;
}
// ---------- Die Karawane ----------
static void kamelLage(V2 p, float y, float dreh, float zeit, bool froh = false) {
    auto& l = stelle(T_WU_KAMEL, p, y + (froh ? .22f * fabsf(sinf(zeit * 5)) : 0), dreh, 1.25f);
    l.form[1] = 1 + .02f * sinf(zeit * 2.2f), l.form[3] = froh ? .05f * sinf(zeit * 5) : 0;
}
static void mausLage(V2 p, float dreh, float zeit, bool froh) {
    stelle(T_WU_MAUS, p, froh ? .3f * fabsf(sinf(zeit * 6 + p.x)) : 0, dreh, 1.3f).form[1] = 1 + .02f * sinf(zeit * 2.6f + p.x);
}
static void teppichLage(V2 m, float y, float neig, float T, float gr, float welle, Color ton = WHITE, float ts = 0) {  // zehn Bahnen quer zu x
    for (int k = 0; k < 10; k++) {
        const float x = (float(k) - 4.5f) * .5f, ph = T * .16f - x * 1.35f, a = welle * (.35f + .13f * fabsf(x));
        auto& l = stelle(k % 2 ? T_WU_BAHN1 : T_WU_BAHN2, m + V2{x * gr, 0}, y + (x * neig + a * sinf(ph)) * gr, 0, gr, 0, ton, ts);
        l.form[3] = atanf(neig - 1.35f * a * cosf(ph)), l.form[0] = 1.04f;
    }
    for (float v : {1.f, -1.f}) {
        const float x = 2.5f * v, a = welle * .68f, ph = T * .16f - x * 1.35f;
        stelle(T_WU_SAUM, m + V2{x * gr, 0}, y + (x * neig + a * sinf(ph)) * gr, v > 0 ? 0 : PI, gr, 0, ton, ts).form[3] = v * atanf(neig) + .25f * sinf(T * .23f + v);
    }
}
static int tpPlatz(const Welt& w) { return spielPlatz(w, SA::Teppich); }
static void karawane(const Welt& w) {
    const float zeit = float(w.takt) / 60;
    const int platz = tpPlatz(w);
    if (platz >= 0) {
        const auto& f = w.plan.kampf[size_t(platz)].f;
        const bool da = w.kampfZahl > platz || w.spiel.art == SA::Teppich;
        const V2 o = da ? V2{f.b.x - 4, f.a.z - .6f} : f.mitte() + V2{TP_X, 0};
        if (imBlick(o, 36)) teppichLage(o, da ? .5f : TP_UNTEN + .1f * sinf(zeit * 1.6f), 0, w.takt, 1, .12f);
        if (!da && imBlick(o, 36)) kamelLage({o.x - 4.6f, f.a.z + 1.4f}, 0, .5f, zeit), mausLage({o.x - 6.6f, f.a.z + 1.2f}, .3f, zeit, false), mausLage({o.x + 4.4f, f.a.z + 1.f}, -.4f, zeit, true);
    }
    if (const V2 z = w.plan.ziel; platz >= 0 && imBlick(z, 40)) {  // die Oase
        stelle(T_WU_TEICH, z + V2{-6, -11.4f}, 0, 0, 1.15f), stelle(T_WU_ZELT, z + V2{1.6f, -10.6f}, 0, .5f, 1.25f), stelle(T_WU_PALME, z + V2{-9.6f, -12.4f}, 0, .4f, 1.3f), stelle(T_WU_PALME, z + V2{-2.6f, -13.2f}, 0, 2.6f, 1.2f);
        kamelLage(z + V2{-10.4f, -9.6f}, 0, .9f, zeit, w.gewonnen);
        for (int k = 0; k < 3; k++) mausLage(z + V2{(k - 1) * 1.7f + (k ? 1.6f : .4f), -7.4f - .5f * float(k % 2)}, -.3f * float(k), zeit, w.gewonnen || k == 1);
    }
}
// ---------- Fliegender Teppich ----------
static void tpBild(const Welt& w) {
    const auto& s = w.teppich;
    const V2 m = w.feldMitte();
    const float T = w.takt;
    // Kulisse in drei Tiefen: je weiter weg, desto langsamer
    auto reihe = [&](float z, float je, float mit, auto tu) {
        const float weg = tpMeter * mit;
        for (int k = int(floorf(weg / je)) - int(34 / je) - 2; k < int(weg / je) + int(46 / je) + 2; k++) tu(V2{m.x + float(k) * je - weg, m.z + z}, (uint32_t((k + 4000) % 997) * 2654435761u) >> 12);
    };
    reihe(-31, 17, .22f, [&](V2 o, uint32_t h) { stelle(T_WU_DUENE3, o + V2{float(h % 5), 0}, -.6f, h % 2 ? 0 : PI, 2.3f + .16f * float(h % 5), 0, {255, 206, 170, 255}, .3f); });
    reihe(-22, 13, .5f, [&](V2 o, uint32_t h) {
        stelle(T_WU_DUENE3, o, -.4f, h % 2 ? 0 : PI, 1.05f + .1f * float(h % 4), 0, {255, 214, 180, 255}, .14f);
        if (h % 3 == 0) stelle(T_WU_FELS3, o + V2{5, 6.5f}, -1.7f, float(h % 7), 1.3f, 0, {255, 214, 180, 255}, .14f);
    });
    reihe(-9.5f, 7, 1, [&](V2 o, uint32_t h) {
        const V2 p = o + V2{float(h % 4), -float(h / 5 % 4)};
        const int was = int(h / 3 % 8);
        stelle(was < 2 ? T_WU_KAKTUS1 : was < 3 ? T_WU_KAKTUS3 : was < 5 ? T_WU_DUENE2 : was < 6 ? T_WU_FELS1 : was < 7 ? T_WU_WAGEN : T_WU_PALME, p, 0, was < 5 && was > 2 ? 0 : float(h % 7), 1.25f);
    });
    reihe(6.5f, 9, 1, [&](V2 o, uint32_t h) { stelle(h % 3 ? h % 2 ? T_WU_KAKTUS2 : T_WU_GRAS : T_WU_FELS2, o + V2{float(h % 5), .6f * float(h % 3)}, 0, float(h % 7), 1.2f); });
    for (auto& d : s.dinge) {
        const float x = d.x - s.fahrt;
        if (x > 27 || x < -26) continue;
        const V2 o = m + V2{x, 0};
        if (d.art == TP_NADEL) stelle(T_WU_NADEL, o, d.y, d.x, 1);
        if (d.art == TP_ZAPFEN) stelle(T_WU_ZAPFEN, o, d.y, d.x, 1);
        if (d.art == TP_WOLKE) {
            const float y = tpWolke(d, s.uhr);
            const bool grollt = (w.takt + int(d.x) * 7) % 50 < 12;
            auto& l = stelle(T_WU_WOLKE, o, y, .15f * sinf(T * .05f + d.x), 1.3f, 0, GOLDGELB, grollt ? .3f : 0);
            l.form[0] = 1 + .05f * sinf(T * .11f), l.form[1] = 1 - .05f * sinf(T * .11f);
            if (grollt) stelle(T_WU_BLITZ, o + V2{.2f, .3f}, y - .6f, 0, 1.2f, 0, GOLDGELB, .5f);
        }
        const float weg = d.weg ? std::max(0.f, 1 - float(d.t) / 14) : 1;
        if (weg <= 0) continue;
        if (d.art == TP_KRISTALL) stelle(T_STAUBKRISTALL, o, d.y + .12f * sinf(T * .1f + d.x), T * .05f + d.x, 1.35f * weg, 0, WHITE, .1f);
        if (d.art == TP_RING) stelle(T_WU_RING, o, d.y, .72f, d.weg ? 1 + .05f * float(d.t) : 1, 0, WHITE, d.weg ? .6f : .08f + .08f * sinf(T * .15f)).durch = 1 - weg;
    }
    const float bei = TP_X, matt = s.voll ? .16f * float(s.voll - s.faden) / float(s.voll) : 0;
    teppichLage(m + V2{bei, 0}, s.y - .04f + (s.wackelt > 40 ? .1f * sinf(T * 1.2f) : 0), s.neig, T, 1, s.wackelt > 40 ? .2f : .1f, s.wackelt && w.takt / 4 % 2 ? WHITE : Color{120, 100, 110, 255}, s.wackelt && w.takt / 4 % 2 ? .4f : matt);
    for (auto& g : s.geier) {
        if (!g.z) continue;
        const V2 o = m + V2{TP_X + g.x, 0};
        const float y = s.y + g.y + .1f * sinf(T * .2f), dreh = g.z == 3 ? .5f * PI - .5f : -.5f * PI + .55f, schlag = (g.z == 2 ? .25f : .6f) * sinf(T * .42f), gr = 1.15f, pickt = g.z == 2 ? .35f * fabsf(sinf(T * .3f)) : 0;
        stelle(T_WU_GEIER, o, y, dreh, gr, pickt);
        for (float v : {-1.f, 1.f}) {
            auto& l = stelle(T_WU_FLUEGEL, o + V2{cosf(dreh) * .28f * v * gr, -sinf(dreh) * .28f * v * gr}, y + .22f, dreh, gr);
            l.form[0] = v, l.form[3] = schlag * v;
        }
    }
}
static void wsBild(const Welt& w) {
    if (w.plan.pyramide) return pyBild(w);
    if (!w.plan.wueste) return;
    if (tpFliegt(w)) return tpBild(w);
    for (auto& s : w.plan.treibsand)
        if (imBlick(s.pos, 36)) stelle(T_WU_SAND, s.pos, 0, float(w.takt) * .022f + s.pos.x, 1);
    for (auto& g : w.ge)
        if (g.lebt && g.sand > 0 && imBlick(g.pos, 36)) stelle(T_WU_SANDRING, g.pos, .02f, float(w.takt) * .02f, (schwer(g.art) ? 1.35f : 1) + .05f * sinf(float(w.takt) * .4f));
    karawane(w), oaBild(w), stBild(w);
}
static void wsBoden(const Welt& w) {
    if (w.plan.pyramide) return pyBoden(w);
    if (!w.plan.wueste) return;
    const float T = w.takt;
    if (tpFliegt(w)) return kreis(w.feldMitte() + V2{TP_X, 0}, .04f, 1.7f, mitA({120, 70, 50, 255}, .4f), .01f, .8f);
    for (auto& g : w.ge)
        if (g.lebt && g.art == Art::Skorpion && g.z == GZ::Ansage && g.zahl == 3 && imBlick(g.pos, 34)) radSpur(w, g);
    oaBoden(w), stBoden(w);
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv) continue;
        if (p.sinkTief > 0) kreis(p.pos, .24f, .5f + .6f * float(p.sinkTief) / 46, SPF[i], .1f, .2f);
        if (p.sinkt > SAND_WEG / 2) kreis(w.plan.treibsand[size_t(p.sinkAus)].pos, .24f, .7f + .5f * fabsf(sinf(T * .25f)), SPF[i], .14f, .3f);  // hier kommt er gleich heraus
    }
}
static void wsTakt(const Welt& w) {
    if (w.plan.pyramide) return pyTakt(w);
    if (!w.plan.wueste) return;
    if (!tpFliegt(w)) {
        for (size_t k = 0; k < w.plan.treibsand.size(); k++) {
            const V2 o = w.plan.treibsand[k].pos;
            if ((w.takt + int(k) * 5) % 11 || !imBlick(o, 26)) continue;
            const float a = zf() * 6.28f;  // Körner kreiseln zur Mitte
            const V2 r{sinf(a), cosf(a)};
            plus(FA::Staub, o + r * 1.7f, .14f, .3f, 44, mitA(SANDHELL, .8f), {-r.x * .028f - r.z * .014f, .002f, -r.z * .028f + r.x * .014f}, zf() * 360);
        }
        for (auto& p : w.sp)
            if (p.aktiv && p.sinkt > SAND_WEG && w.takt % 3 == 0) plus(FA::Staub, w.plan.treibsand[size_t(p.sinkAus)].pos + V2{zf() - .5f, zf() - .5f}, .1f, .5f, 24, WSSAND, {(zf() - .5f) * .05f, .06f + .05f * zf(), 0}, zf() * 360);
        for (auto& g : w.ge) {
            if (!g.lebt || !imBlick(g.pos, 28)) continue;
            if (g.sand > 0 && w.takt % 10 == 0) plus(FA::Staub, g.pos + V2{zf() - .5f, zf() - .5f} * 1.6f, .15f, .35f, 26, SANDHELL, {0, .03f, 0}, zf() * 360);
            if (g.art == Art::Skorpion && g.rutscht && w.takt % 2 == 0) plus(FA::Staub, g.pos - g.blick * .7f, .15f, .55f + .3f * zf(), 32, WSSAND, {g.blick.x * -.03f + (zf() - .5f) * .03f, .03f + .03f * zf(), g.blick.z * -.03f}, zf() * 360);
        }
        tpVorher = 0;
        return stTakt(w), oaTakt(w);
    }
    const auto& s = w.teppich;
    const float d = s.fahrt >= tpVorher && s.fahrt - tpVorher < 2 ? s.fahrt - tpVorher : w.tpTempo() * DT;
    tpVorher = s.fahrt;
    if (s.ein) return;
    tpWeite = fmodf(tpWeite + d, 40 * PI), tpMeter += d;
    const V2 m = w.feldMitte() + V2{TP_X, 0};
    if (w.takt % 5 == 0) plus(FA::Funke, m + V2{-TP_HALB - .3f, (zf() - .5f) * 1.4f}, s.y - TP_HALB * s.neig, .3f, 34, zf() < .5f ? GOLDGELB : SKLILA, {-.1f, (zf() - .5f) * .03f, 0});  // Zauberstaub von der Franse
    if (w.spiel.eile > .2f && w.takt % 2 == 0) plus(FA::Funke, m + V2{22, 2 - 4 * zf()}, .5f + zf() * 9, .34f, 30, {255, 255, 255, 200}, {-1.f - .5f * w.spiel.eile, 0, 0});  // Fahrtwind
    if (w.takt % 7 == 0) plus(FA::Staub, m + V2{20 * zf() - 4, 3 - 6 * zf()}, .2f + zf() * 7, .22f, 40, mitA(SANDHELL, .6f), {-.16f, 0, 0}, zf() * 360);
    if (s.y < TP_UNTEN + 1.6f && w.takt % 2 == 0) plus(FA::Staub, m + V2{(zf() - .5f) * 4, (zf() - .5f)}, .2f, .5f, 30, WSSAND, {-.09f, .03f, 0}, zf() * 360);
}
static void wsKamera(const Welt& w, V2& ziel, float& weit, float& steil, float& hoch) {
    oaKamera(w, ziel, weit, steil);
    if (w.plan.pyramide) pyKamera(w, ziel, weit, steil);
    const bool fliegt = tpFliegt(w);
    if (fliegt) ziel = w.feldMitte() + V2{TP_X + 7.9f, 0}, weit = 16 + 1.4f * w.spiel.eile, steil = -3.2f, hoch = 5.1f + .7f * std::max(0.f, w.teppich.y - 5.2f);  // hoch oben steigt sie mit, sonst sitzen alle hinter der Anzeige
    if (fliegt != tpWar) tpWar = fliegt, tuWisch = w.spiel.art == SA::Teppich || fliegt ? 1.f : tuWisch, kMitte = ziel, kWeit = weit, kSteil = steil, kHoch = hoch;  // hinter der Blende umsetzen
}
static void wsZeichen(const Welt& w) {
    if (w.plan.pyramide) return pyZeichen(w);
    huZeichen(w), stZeichen(w);
    if (!tpFliegt(w) || w.wellenPause > 0 || w.wahlZeit || (bannerZeit > 0 && bannerOben) || w.teppich.fertig || w.teppich.ein) return;
    const auto& s = w.teppich;
    viewText(TextFormat("Strecke %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
    viewText(TextFormat("Kristalle %d", s.kristalle), 150, 48, 24, WHITE, 1);
    kuStand(std::clamp(s.fahrt / std::max(1.f, s.bis), 0.f, 1.f), GOLDGELB, 150, 82, 200);
    for (int i = 0; i < 4; i++) {  // zu tief oder an der Franse: Hier hilft nur B, also zeigt es das B zum Drücken und kein rotes X
        const auto& p = w.sp[size_t(i)];
        if (!antwortMensch(w, i) || s.pause) continue;
        const bool haengt = s.haengt[size_t(i)] > 0;
        if (!haengt && (w.takt < tpTief || w.takt - tpTief > 80)) continue;
        const Vector2 q = bildOrt({p.pos.x, p.y + 3.2f, p.pos.z}, kam);
        ringFuer(i, {std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y, 150.f, 600.f)}, 0, viewArt[i] == 2, haengt ? "Hochklettern!" : "Schwung holen!", int(w.takt), false, 2);
    }
    viewText("Fäden", 1036, 18, 24, WHITE, 1);
    for (int k = 0; k < s.voll; k++) {  // je Leben ein bunter Faden
        const float x = 1064 - float(s.voll - 1 - k) * 22, z = sinf(float(w.takt) * .1f + k) * 2;
        const Color c = k < s.faden ? k % 2 ? GOLDGELB : Color{240, 92, 104, 255} : Color{70, 60, 90, 200};
        DrawRectangleRounded({x - 8, 48, 16, 40}, .6f, 4, {40, 30, 62, 200});
        DrawLineEx({x, 52}, {x + z, 68}, 7, c), DrawLineEx({x + z, 67}, {x - z, 84}, 7, c);
    }
}
static bool wsZeile(const Welt& w) {
    if (w.spiel.art != SA::Teppich) return pyZeile(w) || huZeile(w);
    const auto& s = w.teppich;
    const bool viele = w.spielerzahl() > 1, geier = std::any_of(s.geier.begin(), s.geier.end(), [](auto& g) { return g.z == 1 || g.z == 2; });
    const bool haengt = std::any_of(s.haengt.begin(), s.haengt.end(), [](int h) { return h > 0; });
    bool mensch = false;  // wer selbst hängt, muss erst hinauf. Der Geier kann warten
    for (size_t i = 0; i < 4; i++) mensch |= s.haengt[i] > 0 && w.sp[i].aktiv && !w.sp[i].computer;
    viewText(s.fertig            ? "Da unten ist die Oase!"
             : w.wellenPause > 0 ? "Fliegender Teppich"
             : s.pause           ? s.faden <= 0 ? "Die Mäuse nähen ihn schnell wieder zusammen" : "Weiter so!"
             : geier && !mensch  ? viele ? "Ein Geier! Verscheucht ihn mit A!" : "Ein Geier! Verscheuch ihn mit A!"
             : haengt            ? "Festhalten! B drücken und wieder hochklettern"
             : viele             ? "B gibt Schwung, vorn hebt sich die Nase. Sprecht euch ab!"
                                 : "B gibt Schwung nach oben. Nicht zu oft!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool wsDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "kamel") return kamelLage(p, 0, dreh, zeit, tut == "jubelt"), true;
    if (wer == "kamelsteckt") {  // bis zum Bauch im Treibsand
        stelle(T_WU_SAND, p, 0, zeit * 1.2f, .95f), stelle(T_WU_SANDRING, p, .1f, zeit * .6f, 1.7f);
        kamelLage(p, -1.25f + .05f * sinf(zeit * 3), dreh, zeit);
        return true;
    }
    if (wer == "skorpion") return skorpionLage(p, 0, dreh, 1.2f, .15f * sinf(zeit * 2), 1), true;
    if (wer == "teppich") return teppichLage(p, tut == "fliegt" ? 1.2f + .15f * sinf(zeit * 2) : .1f, 0, zeit * 60, 1, .1f), true;
    if (wer == "wuestenmaus") {
        mausLage(p, dreh, zeit, tut == "jubelt");
        if (tut == "zittert") lagen.back().form[3] = .05f * sinf(zeit * 40);
        return true;
    }
    return stDorf(wer, tut, p, dreh, zeit) || pyDorf(wer, tut, p, dreh, zeit) || oaDorf(wer, tut, p, dreh, zeit);
}
static bool wsEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    const float y = e.nach.z;
    switch (e.art) {
        case EA::SandZieht:
            ringsum(FA::Staub, o, .1f, 5, .45f, 24, SANDHELL, -.03f, .02f);
            return true;
        case EA::SandSinkt:
            ringsum(FA::Staub, o, .15f, 12, .7f, 32, WSSAND, .05f, .06f), plus(FA::Ring, o, .25f, 2.f, 22, SPF[i]);
            sagtEinmal("Blubb!", o, SANDHELL);
            return true;
        case EA::SandRaus:
            for (int k = 0; k < 20; k++) plus(FA::Staub, o + V2{(zf() - .5f) * 1.1f, (zf() - .5f) * 1.1f}, .2f + 1.4f * zf(), .6f + .5f * zf(), 34 + 16 * zf(), k % 3 ? WSSAND : SANDHELL, {(zf() - .5f) * .07f, .1f + .13f * zf(), (zf() - .5f) * .05f}, zf() * 360);
            plus(FA::Ring, o, .2f, 2.6f, 22, SPF[i]), sagtEinmal("Huiii!", o, SANDHELL), wackel = std::max(wackel, .1f);
            return true;
        case EA::SandSteckt:
            ringsum(FA::Staub, o, .3f, 14, .8f, 34, WSSAND, .08f, .07f), plus(FA::Ring, o, .2f, 2.2f, 20, SANDHELL), sagtEinmal("Steckt fest! Drauf!", o, GOLDGELB);
            return true;
        case EA::StichAnsage:
            return true;
        case EA::StichSitzt:
            ringsum(FA::Stern, o, .8f, 5, .35f, 22, WHITE, .06f, .06f), ringsum(FA::Staub, o, .2f, 6, .5f, 22, WSSAND, .05f, .03f);
            return true;
        case EA::StichSteckt:
            ringsum(FA::Staub, o, .2f, 9, .6f, 26, WSSAND, .07f, .05f), plus(FA::Ring, o, .1f, 1.2f, 16, GOLDGELB), sagtEinmal("Der Stachel klemmt!", o, GOLDGELB), wackel = std::max(wackel, .06f);
            return true;
        case EA::RadAnsage:
            sagtEinmal("Er rollt sich ein!", o, Color{240, 226, 255, 255});
            return true;
        case EA::RadRollt:
            ringsum(FA::Staub, o, .2f, 10, .8f, 30, WSSAND, .08f, .04f), wackel = std::max(wackel, .08f);
            return true;
        case EA::RadKippt:
            ringsum(FA::Stern, o, 1.f, 9, .42f, 30, GOLDGELB, .07f, .09f), plus(FA::Funke, o, .8f, 2.f, 10, WHITE), sagtEinmal("Umgekippt!", o, GOLDGELB), wackel = std::max(wackel, .14f);
            return true;
        case EA::RadSteht:
            ringsum(FA::Staub, o, .2f, 7, .6f, 26, WSSAND, .05f, .03f);
            return true;
        case EA::RadKlonk:
            plus(FA::Funke, o, .9f, 1.5f, 9, WHITE), sagtEinmal("Klonk!", o, WHITE);
            return true;
        case EA::TpLos:
        case EA::TpHoch:
            return true;
        case EA::TpSchwung: {
            const auto& p = w.sp[size_t(i)];
            if (e.nach.x > .5f) return plus(FA::Funke, p.pos, p.y + 1.2f, .5f, 10, SPF[i]), true;
            for (int k = 0; k < 4; k++) plus(FA::Staub, p.pos + V2{(zf() - .5f) * .9f, (zf() - .5f) * .8f}, p.y - .2f, .42f, 22, SANDHELL, {-.06f, -.06f - .04f * zf(), 0}, zf() * 360);
            plus(FA::Ring, p.pos, p.y - .1f, .9f, 14, SPF[i]);
            return true;
        }
        case EA::TpSchlag:
            plus(FA::Ring, o + V2{.5f, 0}, w.sp[size_t(i)].y + .9f, 1.4f, 10, SPF[i]);
            return true;
        case EA::TpKristall:
            ringsum(FA::Stern, o, y, 4, .3f, 22, KRLILA, .05f, .06f);
            return true;
        case EA::TpRing:
            ringsum(FA::Stern, o, y, 12, .42f, 32, GOLDGELB, .09f, .07f), plus(FA::Funke, o, y, 2.6f, 14, GOLDGELB), sagtEinmal(e.wert > .5f ? "Ein neuer Faden!" : "Hindurch!", o, GOLDGELB);
            return true;
        case EA::TpRumst:
            wackel = std::max(wackel, .35f), ringsum(FA::Stern, o, w.teppich.y + .6f, 7, .4f, 26, WHITE, .07f, .06f), ringsum(FA::Funke, o, w.teppich.y, 9, .35f, 26, {240, 92, 104, 255}, .06f, .05f), sagtEinmal("Rums!", o, {255, 170, 150, 255});
            return true;
        case EA::TpHaengt:
            melden(TextFormat("%s hängt an der Franse!", HN[int(w.sp[size_t(i)].held)]), SPF[i], 80);
            return true;
        case EA::TpStreift:
            for (int k = 0; k < 8 + 8 * (e.wert > .5f); k++) plus(FA::Staub, o + V2{(zf() - .5f) * 4, (zf() - .5f)}, .2f, .7f, 34, WSSAND, {-.05f, .05f + .05f * zf(), 0}, zf() * 360);
            wackel = std::max(wackel, e.wert > .5f ? .25f : .08f), tpTief = int(w.takt);
            if (e.wert > .5f) melden("Der Sand zupft einen Faden heraus!", {255, 170, 150, 255}, 80);
            return true;
        case EA::TpGeier:
            melden("Ein Geier! Er will Kristalle", GOLDGELB, 80);
            return true;
        case EA::TpGeierWeg:
            ringsum(FA::Staub, o, y, 8, .5f, 26, {150, 130, 170, 255}, .07f, .04f), plus(FA::Funke, o, y, 1.8f, 10, WHITE);
            return true;
        case EA::TpKlaut:
            ringsum(FA::Stern, o, y, 5, .35f, 26, KRLILA, .07f, .08f), melden("Geklaut! Drei Kristalle weg", Color{255, 150, 140, 255}, 80);
            return true;
        case EA::TpRunde:
            if (e.wert > 1.5f) melden(e.wert < 2.5f ? "Zweite Strecke: durch das Felsentor!" : "Letzte Strecke: Vorsicht, Gewitterwolken!", GOLDGELB, 110);
            return true;
        case EA::TpNochmal:
            melden(e.nach.x > .5f ? "Nicht einschlafen! B hält den Teppich oben" : e.wert < 2.5f ? "Zerfranst! Noch einmal, mit mehr Fäden" : "Zerfranst! Gleich noch einmal", {255, 170, 150, 255}, 120);
            return true;
        case EA::TpSprung:
        case EA::TpFertig:
            for (int k = 0; k < 4; k++) ringsum(FA::Stern, w.feldMitte() + V2{TP_X + 1.5f * float(k), 0}, w.teppich.y + 1.2f, 6, .45f, 40, GOLDGELB, .08f, .1f);
            if (e.art == EA::TpFertig) melden("Da ist die Oase!", OASE, 130);
            return true;
        default:
            return (w.plan.pyramide && pyEreignis(w, e)) || stEreignis(w, e) || oaEreignis(w, e);
    }
}
// ---------- Kulisse ----------
template <class S, class G>
static void wuesteKulisse(const LevelPlan& p, V2 a, V2 b, Zufall& z, S setz, G geh) {
    auto verdeckt = [&](float x, float y, float hoch) {
        for (float d = 0; d < hoch; d += .8f)
            if (geh(x, y - d, d < 1 ? 1.2f : .3f)) return true;
        return false;
    };
    auto oase = [&](float x, float y) { return p.wuesteAb > 1e8f && fabsf(x - p.ziel.x + 4) < 9 && y < p.ziel.z - 6; };
    for (int i = 0, n = int((b.x - a.x) * (b.z - a.z) * .06f); i < n; i++) {
        const float x = z.f(a.x + 1, b.x - 1), y = z.f(a.z + 1, b.z - 1), w = z.f(0, 6), s = z.f(.85f, 1.25f);
        const uint32_t art = z.n() % 24;
        if (x > p.moorAb - 2 || x < (p.wuesteAb < 1e8f ? p.wuesteAb + 3 : -1e9f) || !geh(x, y, 13) || geh(x, y, 1.2f) || oase(x, y)) continue;
        if (art < 5) {
            if (!geh(x, y, art < 2 ? 5.f : 3.6f) && !verdeckt(x, y, 4)) setz(art < 2 ? "wu_duene1" : "wu_duene2", x, y, z.f(-.25f, .25f), s, 0.f);
        } else if (art < 8) {
            if (!verdeckt(x, y, 3.6f)) setz("wu_kaktus1", x, y, w, s, 0.f);
        } else if (art < 11) {
            if (!verdeckt(x, y, 1.6f)) setz(art < 10 ? "wu_kaktus2" : "wu_kaktus3", x, y, w, s, 0.f);
        } else if (art < 13) {
            if (!geh(x, y, 2.2f) && !verdeckt(x, y, 3.4f)) setz("wu_fels1", x, y, w, s, 0.f);
        } else if (art < 14) {
            if (!geh(x, y, 3.2f) && !verdeckt(x, y, 7)) setz("wu_fels3", x, y, w, s, 0.f);
        } else if (art < 16) {
            if (!verdeckt(x, y, 1.4f)) setz("wu_fels2", x, y, w, s, 0.f);
        } else if (art < 17) {
            if (!geh(x, y, 1.8f) && !verdeckt(x, y, 2.6f)) setz("wu_wagen", x, y, z.f(-.6f, .6f), s, 0.f);
        } else if (art < 18) {
            if (!verdeckt(x, y, 5)) setz("wu_palme", x, y, w, s, 0.f);
        } else
            setz("wu_gras", x, y, w, s * 1.1f, 0.f);
    }
    for (auto& f : p.boden) {  // Rand der Wege: Gras und Steine
        if ((p.wuesteAb < 1e8f && f.a.x < p.wuesteAb) || f.a.x > p.moorAb - 2) continue;
        for (int s = 0; s < 4; s++) {
            const bool quer = s < 2;
            for (float t = (quer ? f.a.x : f.a.z) + .5f; t < (quer ? f.b.x : f.b.z); t += 1.7f) {
                const float o = t + z.f(-.4f, .4f), x = quer ? o : s == 2 ? f.a.x - .9f : f.b.x + .9f, y = !quer ? o : s == 0 ? f.a.z - .9f : f.b.z + .9f, w = z.f(0, 6), g = z.f(.7f, 1.f);
                const uint32_t art = z.n() % 8;
                if (geh(x, y, .55f)) continue;
                setz(art < 4 || s == 1 ? "wu_gras" : art < 6 ? "wu_fels2" : "wu_kaktus2", x, y, w, art < 4 || s == 1 ? g : g * .7f, 0.f);
            }
        }
    }
}
