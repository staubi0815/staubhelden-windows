// Aufheben und werfen: was über dem Kopf ist, was fliegt, wo es landet. Wird nur von view.cpp eingebunden.
static std::array<int, 4> hebZahl{}, wurfZahl{};  // so oft schon getan: Danach braucht es kein Tastenbild mehr
static int lastModell(const Welt& w, const Ding& d) {
    (void)w;
    if (d.nr == int(BR::Sandball)) return T_OA_BALL;
    if (d.nr == int(BR::Melone)) return T_ST_MELONE;
    if (d.nr >= int(BR::Knallfass)) return T_JU_KNALL;
    return T_KRUG + d.nr + (d.pos.x > bPlan.schneeAb ? 4 : 0);
}
static void lastBild(const Welt& w) {
    static const float GROSS[8] = {1.12f, 1.05f, 1.08f, 1, 1.2f, 1.1f, FASS_GROSS, FASS_GROSS};
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.last < 0) continue;
        const auto& d = w.dinge[size_t(p.last)];
        const float u = std::min(1.f, p.lastT / 5.f), auf = u * u * (3 - 2 * u);  // schwingt vom Boden über den Kopf
        const float kopf = (p.held == Held::Magier ? 2.35f : 1.85f) * p.gross;
        const V2 o = d.pos * (1 - auf) + (p.pos + p.blick * .12f) * auf;
        auto& l = stelle(lastModell(w, d), o, p.y + kopf * auf + .5f * sinf(PI * u) + (p.laeuft ? .07f * fabsf(sinf(w.takt * .22f)) : 0),
                         atan2f(p.blick.x, p.blick.z), GROSS[d.nr]);
        l.form[3] = p.laeuft ? .07f * sinf(w.takt * .22f) : 0;
        fassFarbe(w, p.last, l);
    }
    for (auto& f : w.lf) {
        if (!f.lebt) continue;
        const auto& d = w.dinge[size_t(f.ding)];
        fassFarbe(w, f.ding, stelle(lastModell(w, d), f.wo(), f.hoehe(), atan2f(f.nach.x - f.von.x, f.nach.z - f.von.z), GROSS[d.nr], f.t * .26f));
        if (f.t % 2 == 0) plus(FA::Staub, f.wo(), f.hoehe() + .3f, .35f, 14, {240, 226, 200, 255}, {0, .01f, 0});
    }
}
static void lastBoden(const Welt& w) {  // wer trägt, sieht vorher, wo es hinfliegt
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.computer || p.last < 0 || p.lastT < 8 || p.z == SZ::Blase) continue;
        const V2 z = w.lastZiel(i);
        const float puls = 1 + .06f * sinf(w.takt * .2f);
        kreis(z, .05f, w.w.k.last_radius * puls, mitA(SPF[i], .85f), .1f, .14f);
        for (int n = 1; n < 6; n++) kreis(p.pos + (z - p.pos) * (n / 6.f), .05f, .11f, mitA(SPF[i], .7f), .1f, .7f);
    }
    for (auto& f : w.lf)
        if (f.lebt) kreis(f.nach, .05f, w.w.k.last_radius * (.4f + .6f * f.f()), mitA(SPF[f.wer], .85f), .1f, .1f);
}
static void lastZeichen(const Welt& w) {
    if (w.wahlZeit || (w.spiel.art != SA::Keins && w.kampf >= 0)) return;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
        auto ring = [&](V2 o, float hoch, const char* text, int welche) {
            const Vector2 m = bildOrt({o.x, hoch, o.z}, kam);
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 26, 190.f, 560.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, welche);
        };
        if (p.last >= 0) {
            if (wurfZahl[i] < 3 && p.lastT > 12) ring(p.pos, 3.7f, "werfen!", 1);
        } else if (hebZahl[i] < 3 && w.rettbar(i) < 0 && w.dingBei(i) < 0)
            if (const int k = w.lastBei(i); k >= 0) ring(w.dinge[size_t(k)].pos, 1.7f, "aufheben", 0);
    }
}
static bool lastEreignis(const Welt& w, const Ereignis& e) {
    const int i = std::clamp(int(e.wert), 0, 3);
    if (e.art == EA::Gehoben || e.art == EA::Abgestellt) {
        hebZahl[i] += e.art == EA::Gehoben;
        plus(FA::Ring, e.pos, .07f, 1.1f, 12, SPF[i]);
        ringsum(FA::Staub, e.pos, .12f, 6, .45f, 18, {240, 226, 200, 255}, .04f, .015f);
        return true;
    }
    if (e.art == EA::Geworfen) {
        wurfZahl[i]++;
        plus(FA::Ring, e.pos, .3f, 1.2f, 10, WHITE);
        return true;
    }
    if (e.art != EA::LastKracht) return false;
    wackel = std::max(wackel, int(e.nach.x) == int(BR::Fass) ? .5f : .3f);
    plus(FA::Ring, e.pos, .07f, w.w.k.last_radius * 1.2f, 16, {255, 226, 150, 255});
    plus(FA::Funke, e.pos, .5f, w.w.k.last_radius * 2, 9, WHITE);
    return true;
}
