// 1-2 „Glühwürmchen fangen": Schwarm, Schweife, Nachtfalter und die Füllung der Laternen. Nur für view.cpp
static float wuGefuellt[4] = {}, wuFlug[WU_FALTER] = {};
static int wuGeklappt[4] = {};
static const Color WU_HELL{255, 236, 120, 255};
static bool wuLaeuft(const Welt& w) { return w.spiel.art == SA::Wuermchen && !w.gewonnen && w.kampf >= 0; }
static float wuHoehe(const Welt& w, const Wurm& q) {
    const float s = .14f * sinf(w.takt * .09f + q.ph * 3);
    if (q.wer < 0) return 1.f + 2 * s;
    if (q.wer >= 20) return 1.7f + s;
    if (q.wer >= 10) return 1.f + 1.1f * sinf(PI * std::min(1.f, q.t / 16.f)) + .5f * std::min(1.f, q.t / 16.f);
    return .85f + s;
}
static void wuBild(const Welt& w) {
    if (!wuLaeuft(w)) return;
    const auto& l = w.wuerm;
    const float T = w.takt;
    for (auto& q : l.w) {
        if (!q.da) continue;
        const float da = std::min(1.f, q.t / 20.f + (q.wer >= 0 ? 1 : 0));
        const V2 r = q.wer < 0 ? q.v : V2{sinf(T * .05f + q.ph), cosf(T * .05f + q.ph)};
        auto& a = stelle(T_WUERMCHEN, q.pos, wuHoehe(w, q), atan2f(r.x, r.z), 1.25f * da, .12f * sinf(T * .1f + q.ph),
                         WU_HELL, .35f + .15f * sinf(T * .13f + q.ph * 5));
        a.form[0] = 1 + .16f * sinf(T * 1.1f + q.ph);  // die Flügel schwirren
    }
    for (int k = 0; k < WU_FALTER; k++) {
        const auto& f = l.f[size_t(k)];
        if (!f.z) continue;
        const float dreh = atan2f(f.blick.x, f.blick.z), zittert = f.zielt > 0 ? sinf(T * 1.2f) : 0;
        const bool bums = f.z == 3;
        const float will = bums ? .35f : f.zielt > 0 ? 1.9f + .4f * std::min(1.f, f.zielt / 30.f) : 1.6f;
        wuFlug[k] += (will - wuFlug[k]) * .14f;
        flatterlingLage(f.pos + V2{zittert * .06f, 0}, wuFlug[k] + .1f * sinf(T * .1f + k), dreh + (bums ? f.t * .35f : 0),
                        bums ? -.3f : (.55f + (f.zielt > 0 ? .3f : 0)) * sinf(T * (f.zielt > 0 ? .95f : .5f) + k),
                        bums ? 0 : f.zielt > 0 ? -.3f : .1f,
                        f.zielt > 0 ? Toenung{{255, 110, 80, 255}, .32f} : Toenung{{120, 96, 220, 255}, .4f},
                        bums ? 1.25f * std::max(0.f, 1 - f.t / 40.f) : 1.25f);
    }
    // Die Schweife leuchten: je länger, desto weiter
    for (int i = 0; i < 4; i++)
        if (const int n = w.sp[i].aktiv ? w.wuSchweif(i) : 0)
            leuchte(w.sp[i].pos - w.sp[i].blick * .8f, 3.6f + .7f * n, .35f + .08f * n);
}
static void wuBoden(const Welt& w) {
    if (!wuLaeuft(w)) return;
    const auto& l = w.wuerm;
    for (int k = 0; k < l.n; k++) {  // Kreis um jede Laterne, die noch Würmchen braucht
        const auto& d = w.dinge[size_t(l.lampe[size_t(k)])];
        if (!d.fertig) kreis(d.pos, .24f, 2.3f + .08f * sinf(w.takt * .1f + k), WU_HELL, .1f, .06f + .16f * wuGefuellt[k]);
    }
    for (auto& f : l.f)
        if (f.z == 1 || f.z == 2)
            kreis(f.pos, .235f, f.zielt > 0 ? .8f : .5f, f.zielt > 0 ? Color{255, 110, 80, 255} : Color{40, 30, 62, 120}, .1f, .3f);
}
static void wuTakt(const Welt& w) {
    if (w.takt < 2) std::fill_n(wuGeklappt, 4, 0);
    if (!wuLaeuft(w)) return;
    const auto& l = w.wuerm;
    for (int k = 0; k < l.n; k++)
        wuGefuellt[k] += (float(l.voll[size_t(k)]) / w.wuSoll() - wuGefuellt[k]) * .15f;
    for (size_t k = 0; k < l.w.size(); k++)
        if (const auto& q = l.w[k]; q.da && (w.takt + int(k) * 3) % 9 == 0)
            plus(FA::Funke, q.pos, wuHoehe(w, q), q.wer >= 0 ? .5f : .62f, 16, WU_HELL, {0, .004f, 0});
    if (l.fertig && w.takt % 5 == 0)
        plus(FA::Funke, w.feldMitte() + V2{zf() * 22 - 11, zf() * 12 - 6}, .5f + 2 * zf(), .5f, 50, WU_HELL, {0, .03f, 0});
}
static void wuZeichen(const Welt& w) {
    if (!wuLaeuft(w) || w.wahlZeit || w.wellenPause > 0) return;
    const auto& l = w.wuerm;
    for (int k = 0; k < l.n; k++) {  // über jeder Laterne ein Ring, der sich füllt
        const auto& d = w.dinge[size_t(l.lampe[size_t(k)])];
        if (d.fertig) continue;
        const Vector2 m = bildOrt({d.pos.x + .3f, 3.1f, d.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 50.f, 1230.f), std::clamp(m.y - 14, 130.f, 590.f)};
        DrawCircleV(o, 32, {40, 30, 62, 235});
        DrawRing(o, 25, 32, -90, 270, 40, {100, 92, 128, 255});
        DrawRing(o, 25, 32, -90, -90 + 360 * std::min(1.f, wuGefuellt[k]), 40, WU_HELL);
        viewText(TextFormat("%d", std::max(0, w.wuSoll() - l.voll[size_t(k)])), o.x, o.y - 19, 36, WHITE, 1);
    }
    if (l.fertig || l.wind || (bannerZeit > 0 && bannerOben)) return;
    if (const int z = w.wuZeit(); z > 0) {  // die Nacht wird kürzer: ein Balken wie eine Kerze
        const float f = std::clamp(1 - float(l.uhr) / z, 0.f, 1.f), X = 540, Y = 104, B = 200;
        const bool knapp = z - l.uhr < 10 * TAKT;
        DrawRectangleRounded({X - 6, Y - 6, B + 12, 24}, 1, 8, {40, 30, 62, 215});
        DrawRectangleRounded({X, Y, B, 12}, 1, 8, {92, 76, 122, 255});
        if (f > .05f) DrawRectangleRounded({X, Y, B * f, 12}, 1, 8, knapp && w.takt / 8 % 2 ? Color{255, 110, 80, 255} : WU_HELL);
    }
    for (int i = 0; i < 4; i++) {  // zeigt anfangs, wann man zuschnappen kann
        const auto& p = w.sp[i];
        if (!p.aktiv || !viewArt[i] || p.z != SZ::Frei || wuGeklappt[i] >= 3 || w.wuSchweif(i) >= WU_SCHWEIF) continue;
        bool nah = false;
        for (auto& q : l.w) nah |= q.da && q.wer < 0 && laenge(q.pos - p.pos) < 2.1f;
        if (!nah) continue;
        const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
        tastenRing({std::clamp(m.x, 80.f, 1200.f), std::clamp(m.y - 26, 170.f, 560.f)}, 0, viewArt[i] == 2, "fangen",
                   int(w.takt), false, 1);
    }
}
static void wuZeile(const Welt& w) {
    const auto& l = w.wuerm;
    int lang = 0;
    bool klau = false;
    for (int i = 0; i < 4; i++) lang = std::max(lang, w.sp[i].aktiv ? w.wuSchweif(i) : 0);
    for (auto& f : l.f) klau |= f.zielt > 0 || f.z == 2;
    viewText(l.fertig         ? "So schön hell! Danke, ihr Glühwürmchen!"
             : l.wind         ? "Oh nein, der Staubwind!"
             : klau           ? "Ein Nachtfalter! Gebt ihm einen Klaps!"
             : lang >= 3      ? "Bringt den Schweif zu einer Laterne!"
             : w.spiel.runde > 1 ? "Noch einmal alle Laternen!"
                              : "Fangt Glühwürmchen ein und bringt sie zu den Laternen!",
             640, 8, 30, WHITE, 1);
}
static bool wuEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::WuFang:
            ringsum(FA::Funke, o, 1, 5, .4f, 22, WU_HELL, .06f, .05f);
            if (const int i = int(e.wert); i >= 0 && i < 4) wuGeklappt[i]++;
            if (int(e.nach.x) == WU_SCHWEIF) sagt("Voller Schweif!", o, WU_HELL);
            break;
        case EA::WuLampe:
            plus(FA::Ring, o, 1.6f, 1.6f, 16, WU_HELL);
            ringsum(FA::Funke, o, 1.6f, 4, .4f, 24, WU_HELL, .05f, .06f);
            break;
        case EA::WuFalter:
            break;
        case EA::WuKlau:
            plus(FA::Staub, o, .9f, 1.2f, 24, {170, 140, 210, 255});
            plus(FA::Ring, o, .9f, 2.2f, 20, {255, 96, 80, 255});
            sagt("Geklaut! Hau den Falter!", o, {255, 150, 130, 255}), wackel = std::max(wackel, .15f);
            break;
        case EA::WuKlaps:
            ringsum(FA::Staub, o, 1.5f, 6, .9f, 28, {170, 140, 210, 255}, .06f, .03f);
            ringsum(FA::Stern, o, 1.6f, 5, .4f, 26, WHITE, .07f, .07f);
            break;
        case EA::WuKnapp:
            sagt("Schnell!", w.feldMitte(), {255, 170, 60, 255});
            break;
        case EA::WuNochmal:
            sagt("Ein paar sind weggeflogen. Weiter!", o, {255, 206, 170, 255});
            break;
        case EA::WuWind:
            sagt("Huiii!", o, {214, 180, 255, 255});
            wackel = std::max(wackel, .4f);
            break;
        case EA::WuFertig:
            for (int k = 0; k < 3; k++) plus(FA::Ring, o, .3f, 5.f + 4 * k, 34 + 10.f * k, WU_HELL);
            break;
        default:
            return false;
    }
    return true;
}
