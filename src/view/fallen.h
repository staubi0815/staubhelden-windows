// Piekser und Steinmäuler aus 4-1. Wird nur von view.cpp eingebunden.
static bool fallenDing(const Welt& w, const Ding& d) {
    if (d.art != DA::Piekser && d.art != DA::Maul) return false;
    float wie = 0;
    const FP z = w.fallPhase(d, &wie);
    const float T = w.takt;
    if (d.art == DA::Piekser) {
        const float ruck = z == FP::Warnt ? .035f * sinf(T * 1.3f) * (.4f + wie) : 0;
        auto& p = stelle(T_PIEKSER, d.pos + V2{ruck, 0}, 0, 0, 1, 0, {255, 120, 90, 255}, z == FP::Warnt ? .12f + .3f * wie * (.5f + .5f * sinf(T * .5f)) : 0);
        p.form[0] = d.loch.x / 1.3f, p.form[2] = d.loch.z / 1.3f;
        // In Ruhe schauen nur die Spitzen heraus: So sieht jeder, was das ist. Beim Warnen kommen sie ein Stück höher
        // und zittern, dann schnellen sie hoch und sinken langsam zurück
        const float hoch = z == FP::Warnt ? .22f * std::min(1.f, wie * 4) : z == FP::Trifft ? (wie < .1f ? wie * 11 : wie < .62f ? 1.f : 1 - (wie - .62f) / .38f) : 0;
        auto& s = stelle(T_STACHELN, d.pos + V2{ruck, 0}, -.85f + .84f * std::min(hoch, 1.f), 0, 1);
        s.form[0] = d.loch.x / 1.3f, s.form[2] = d.loch.z / 1.3f;
        return true;
    }
    const float dr = d.dreh * DEG2RAD;
    const float beben = z == FP::Warnt ? .04f * sinf(T * 1.7f) * wie : 0;
    stelle(T_MAUL, d.pos + V2{beben, 0}, 0, dr, 1 + (z == FP::Warnt ? .05f * wie : 0), 0, {255, 150, 70, 255}, z == FP::Warnt ? .1f + .25f * wie : 0);
    if (V2 wo; w.steinRollt(d, wo)) {
        stelle(T_ROLLSTEIN, wo, .84f, dr, 1, laenge(wo - d.pos) / .84f);
        if (w.takt % 4 == 0) plus(FA::Staub, wo - w.steinWeg(d) * .8f, .15f, .6f, 20, {214, 206, 222, 255}, {0, .012f, 0}, zf() * 360);
    }
    return true;
}
static void fallenBoden(const Welt& w) {
    if (!w.plan.burg) return;
    for (auto& d : w.dinge) {
        if ((d.art != DA::Piekser && d.art != DA::Maul) || fabsf(d.pos.x - kMitte.x) > 24) continue;
        float wie = 0;
        const FP z = w.fallPhase(d, &wie);
        if (z == FP::Ruht) continue;
        const float puls = .55f + .45f * sinf(w.takt * .45f);
        if (d.art == DA::Piekser) {
            const V2 h = d.loch + V2{.16f, .16f}, o = d.pos;
            const Color rot{255, 84, 64, (unsigned char)(z == FP::Warnt ? 90 + 150 * wie * puls : 200)};
            auto rand = [&](V2 a, V2 c) { viereck(o + a, o + V2{c.x, a.z}, o + c, o + V2{a.x, c.z}, .05f, rot); };
            rand({-h.x, -h.z}, {h.x, -h.z + .16f}), rand({-h.x, h.z - .16f}, {h.x, h.z}), rand({-h.x, -h.z}, {-h.x + .16f, h.z}), rand({h.x - .16f, -h.z}, {h.x, h.z});
            continue;
        }
        const V2 weg = w.steinWeg(d), quer{weg.z, -weg.x};
        V2 wo = d.pos;
        const bool rollt = w.steinRollt(d, wo);
        if (z == FP::Trifft && !rollt) continue;
        const float ab = laenge(wo - d.pos);
        for (float l = .6f; l < d.loch.x; l += 1.25f) {  // Pfeile die Bahn entlang, sie laufen vor dem Stein her
            if (l < ab) continue;
            const float lauf = .5f + .5f * sinf(l * .9f - w.takt * .25f);
            const V2 m = d.pos + weg * l;
            const Color c{255, 110, 70, (unsigned char)((z == FP::Warnt ? std::min(1.f, wie * 3) : 1.f) * (70 + 130 * lauf))};
            for (float s : {-1.f, 1.f}) viereck(m + weg * .5f, m + weg * .1f, m + quer * (s * .75f) - weg * .4f, m + quer * (s * .75f), .05f, c);
        }
    }
}
static bool fallenEreignis(const Welt& w, const Ereignis& e) {
    if (e.art == EA::PiekserHoch) return ringsum(FA::Staub, e.pos, .1f, 6, .5f, 16, {230, 220, 210, 255}, .05f, .01f), true;
    if (e.art == EA::Gepiekst) {
        plus(FA::Funke, e.pos, .9f, 1.4f, 9, {255, 236, 160, 255});
        plus(FA::Ring, e.pos, .3f, 1.1f, 12, {255, 200, 120, 255});
        return true;
    }
    if (e.art == EA::SteinRollt) return wackel = std::max(wackel, fabsf(e.pos.x - kMitte.x) < 14 ? .12f : 0.f), true;
    if (e.art != EA::SteinBricht) return e.art == EA::PiekserKlickt || e.art == EA::MaulKnurrt;
    wackel = std::max(wackel, .25f);
    plus(FA::Ring, e.pos, .1f, 1.8f, 16, {255, 226, 150, 255});
    ringsum(FA::Staub, e.pos, .4f, 10, .8f, 26, {214, 206, 222, 255}, .07f, .03f);
    for (int k = 0; k < 7; k++)
        plus(FA::Staub, e.pos, .6f, .35f, 34, {150, 146, 168, 255}, {(zf() - .5f) * .16f, .07f + .05f * zf(), (zf() - .5f) * .16f}, zf() * 360);
    return true;
}
