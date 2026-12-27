// Bombenträger, Kippstein und Golem. Regeln: src/sim/wilde.cpp. Wird nur von view.cpp eingebunden
static void wildeTier(const Welt& w, int i) {
    const auto& g = w.ge[i];
    const float dreh = atan2f(g.blick.x, g.blick.z), T = float(w.takt);
    const auto ton = toenung(g);
    const bool laeuft = g.z == GZ::Laeuft && g.eis <= 0, wirr = g.z == GZ::Betaeubt;
    const float an = g.z == GZ::Ansage ? std::min(1.f, float(g.t) / float(g.dauer)) : 0, hops = hopsHoch(g);
    const float da = (g.z == GZ::Entsteht ? std::min(1.f, .25f + g.t / 45.f) : 1) * (g.blitz > 0 ? 1 + .1f * sinf(g.blitz * .39f) : 1);
    const V2 vor = g.blick, quer{vor.z, -vor.x};
    if (g.art == Art::Lunte) {
        const float t = schritt[4 + i] * 1.1f + i, S = 1.12f * da;
        float y = laeuft ? .12f * fabsf(sinf(t * 1.6f)) : 0, d = dreh, kipp = laeuft ? .16f : 0, roll = laeuft ? .1f * sinf(t * 1.6f) : 0;
        if (g.gekickt) {  // überschlägt sich, die Bombe hält er fest
            const float f = std::min(1.f, g.t / 40.f);
            y = .9f * fabsf(sinf(g.t * .15f)) * (1 - f) + .02f, d = dreh + g.t * .45f * (1.2f - f);
        } else if (g.z == GZ::Ansage)
            y = .05f * fabsf(sinf(T * .5f)), roll = .06f * sinf(T * .9f);
        else if (wirr)
            roll = .16f * sinf(g.t * .2f);
        auto& l = stelle(T_WL_TRAEGER, g.pos, y + hops, d, S, kipp, ton.c, ton.s);
        l.form[3] = roll;
        const float voll = g.gekickt || g.z == GZ::Ansage ? an : 0, bebt = 1 + .22f * voll + .06f * voll * sinf(T * 1.1f);
        const SigTon knallt = voll > 0 ? sigKnalltTon(float(g.dauer - g.t)) : SigTon{};
        const bool rot = knallt.s > .5f;  // blinkt immer schneller
        auto& b = stelle(T_WL_BOMBE, g.pos + vor * (.18f * kipp * S), (1.4f + .04f * sinf(t * 3.2f)) * S + y + hops, d, S * bebt, kipp, rot ? knallt.c : ton.c, rot ? knallt.s : ton.s);
        b.form[3] = roll * 1.4f;
        return;
    }
    if (g.art == Art::Kipp) {
        const float S = da;
        if (kippLiegt(g)) {  // liegt auf dem Gesicht, die Zielscheibe zeigt nach oben. Zum Schluss wackelt er sich hoch
            const V2 fuss = g.pos - vor * 1.35f;
            const float auf = std::clamp(float(g.t - g.dauer + 26) / 26.f, 0.f, 1.f), bebt = g.dauer - g.t < 70 && auf <= 0 ? .035f * sinf(T * .9f) : 0;
            auto& l = stelle(T_WL_KIPP, fuss, .3f * (1 - auf) + .16f * std::max(0.f, 1 - g.t / 9.f) * fabsf(sinf(g.t * .9f)), dreh, S, (PI / 2 + bebt) * (1 - auf * auf), ton.c, ton.s);
            if (g.blitz > 0) l.form[2] = 1 - .3f * g.blitz / 12.f;  // unter den Füßen eingedrückt
            return;
        }
        const int t = g.t % KIPP_HOPS;
        float y = 0, hoch = 1, kipp = 0;
        if (laeuft && t < KIPP_LUFT) {
            const float u = float(t) / KIPP_LUFT;
            y = 2.6f * u * (1 - u), kipp = .16f * sinf(u * 2 * PI), hoch = 1.05f;
        } else if (laeuft)
            hoch = 1 - .1f * sinf(PI * float(t - KIPP_LUFT) / float(KIPP_HOPS - KIPP_LUFT));
        if (g.z == GZ::Ansage) {  // lehnt sich weit zurück, wackelt und fällt dann nach vorn
            const int fall = 11, rest = g.dauer - g.t;
            kipp = rest > fall ? -.34f * std::min(1.f, an * 1.8f) + .04f * sinf(T * .6f) * an : -.34f + (.34f + PI / 2) * powf(1 - float(rest) / fall, 2);
        }
        auto& l = stelle(T_WL_KIPP, g.pos, y + hops, dreh, S, kipp, ton.c, ton.s);
        l.form[1] = hoch, l.form[0] = l.form[2] = 1 + (1 - hoch) * .5f;
        if (wirr) l.form[3] = .12f * sinf(g.t * .17f);
        return;
    }
    // Golem
    const bool offen = schnauft(g);
    const float t = g.t * .0924f, S = 1.08f * da, atmet = offen ? .5f + .5f * sinf(g.t * .16f) : 0;
    const float y = laeuft ? .1f * fabsf(sinf(t)) : 0, neigt = offen ? .3f + .05f * atmet : g.z == GZ::Ansage && g.zahl == 0 ? -.14f * an : 0, roll = laeuft ? .09f * sinf(t) : wirr ? .1f * sinf(g.t * .15f) : 0;
    auto& l = stelle(T_WL_GOLEM, g.pos, y + hops, dreh, S, neigt, ton.c, ton.s);
    l.form[3] = roll, l.form[1] = offen ? .93f + .06f * atmet : 1;
    if (offen) {  // der Kern leuchtet: jetzt draufhauen
        auto& k = stelle(T_WL_KERN, g.pos, y + hops, dreh, S, neigt, {150, 255, 250, 255}, .35f + .3f * atmet);
        k.form[1] = l.form[1];
        leuchte(g.pos + vor * .8f, 2.6f, .5f);
    }
    const float schulter = 1.95f * cosf(neigt) * l.form[1], rueck = 1.95f * sinf(neigt);
    for (int s : {-1, 1}) {
        float arm = laeuft ? .55f * sinf(t) * float(s) : offen ? -.25f - .15f * atmet : 0;
        if (g.z == GZ::Ansage) arm = g.t > g.dauer - 6 ? -.9f : -2.75f * std::min(1.f, an * 1.7f);  // hoch, dann herunter
        auto& a = stelle(T_WL_ARM, g.pos + quer * (float(s) * 1.05f * S) + vor * (rueck * S), schulter * S + y + hops, dreh, S, arm, ton.c, ton.s);
        a.form[3] = roll + (offen ? .12f * float(s) : 0);
    }
    if (g.z == GZ::Ansage && g.zahl == 1) {  // hebt einen Felsen auf und wirft ihn im Bogen
        const int flug = std::min(34, g.dauer - 20);
        const float u = std::clamp(float(g.t - g.dauer + flug) / float(flug), 0.f, 1.f), hebt = std::min(1.f, float(g.t) / float(std::max(1, g.dauer - flug - 6)));
        const V2 ab = g.pos + vor * .3f, o = ab + (g.nach - ab) * u;
        stelle(T_WL_FELS, o, u > 0 ? (2.9f * (1 - u)) + 9.f * u * (1 - u) : .3f + 2.6f * hebt, dreh + 5 * u, 1.25f * (u > 0 ? 1.f : .4f + .6f * hebt), 6 * u);
    }
}
static void wildeBoden(const Welt& w) {
    for (auto& g : w.ge) {
        if (!g.lebt || !imBlick(g.pos)) continue;
        if (kippLiegt(g) && g.dauer - g.t > 26) {  // hier hinauf
            const float puls = .5f + .5f * sinf(w.takt * .14f);
            kreis(g.pos, .05f, (1.5f + .12f * puls) * g.mal, {150, 240, 130, 220}, .12f, .16f);
        }
        if (g.art == Art::Lunte && g.z == GZ::Laeuft && w.takt % 3 == 0)
            plus(FA::Funke, g.pos + g.blick * .1f + V2{.3f, 0}, 3.05f, .34f, 12, w.takt % 2 ? Color{255, 220, 120, 255} : Color{255, 140, 70, 255}, {zf() * .04f - .02f, .03f, 0});
    }
}
static int kippTipp = 0, golemTipp = 0;
static void wildeZeichen(const Welt& w) {
    if (w.wahlZeit) return;
    for (auto& g : w.ge) {
        if (!g.lebt || !imBlick(g.pos)) continue;
        if (kippLiegt(g) && kippTipp < 6 && g.dauer - g.t > 40) {
            const Vector2 m = bildOrt({g.pos.x, 1.7f + .2f * fabsf(sinf(w.takt * .1f)), g.pos.z}, kam);
            DrawCircleV(m, 21, WHITE), DrawCircleV(m, 18, {230, 150, 60, 255});
            viewText("B", m.x, m.y - 17, 32, WHITE, 1);
        }
    }
}
static bool wildeEreignis(const Welt& w, const Ereignis& e) {
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    const Color STEIN{206, 202, 220, 255}, WEISS{255, 250, 232, 255};
    switch (e.art) {
        case EA::LunteZischt:
            return true;
        case EA::KippHopst:
            ringsum(FA::Staub, e.pos, .12f, 5, .55f, 16, STEIN, .05f, .01f);
            return true;
        case EA::KippFaellt:
            wackel = std::max(wackel, .55f);
            ringsum(FA::Staub, e.pos, .2f, 13, 1.3f, 28, STEIN, .11f, .025f);
            plus(FA::Ring, e.pos, .1f, 3.4f * e.wert, 16, WEISS);
            sagt("Rums!", e.pos, WEISS);
            return true;
        case EA::KippTritt:
            kippTipp++;
            wackel = std::max(wackel, .4f);
            ringsum(FA::Stern, e.pos, .8f, 9, .5f, 28, WHITE, .1f, .09f), plus(FA::Ring, e.pos, .5f, 2.4f, 14, GOLDGELB);
            sagt("Hopp!", e.pos, GOLDGELB);
            return true;
        case EA::KippBricht:
            for (int k = 0; k < 9; k++) {
                const float a = k * .698f;
                fliegt(T_FELS, {e.pos.x + sinf(a) * .5f, .5f, e.pos.z + cosf(a) * .5f}, {sinf(a) * .09f, .14f + .06f * zf(), cosf(a) * .09f}, .42f * e.wert);
            }
            sagt("Zerbrochen!", e.pos, GOLDGELB);
            return true;
        case EA::KippKlonk:
            plus(FA::Funke, e.pos, 1.5f, 1.1f, 9, WHITE), ringsum(FA::Funke, e.pos, 1.5f, 5, .25f, 14, {255, 236, 170, 255}, .09f, .05f);
            sagt("Klonk!", e.pos, STEIN);
            return true;
        case EA::KippHoch:
            ringsum(FA::Staub, e.pos, .2f, 6, .7f, 20, STEIN, .06f, .02f);
            return true;
        case EA::GolemTritt:
            wackel = std::max(wackel, .14f), ringsum(FA::Staub, e.pos, .1f, 4, .6f, 18, STEIN, .05f, .01f);
            return true;
        case EA::GolemHebt:
            ringsum(FA::Staub, e.pos, .1f, 6, .8f, 24, {176, 150, 130, 255}, .05f, .05f);
            return true;
        case EA::GolemStampft:
        case EA::GolemFels:
            wackel = std::max(wackel, .8f);
            ringsum(FA::Staub, e.pos, .2f, 15, 1.4f, 30, STEIN, .055f * e.wert, .03f), plus(FA::Ring, e.pos, .1f, e.wert * 1.2f, 18, WEISS);
            for (int k = 0; k < 6; k++) fliegt(T_FELS, {e.pos.x, .3f, e.pos.z}, {zf() * .14f - .07f, .14f + .07f * zf(), zf() * .14f - .07f}, .3f);
            if (golemTipp++ < 4) sagt("Jetzt schnauft er: Draufhauen!", e.pos, {150, 240, 236, 255});
            return true;
        default:
            return false;
    }
}
