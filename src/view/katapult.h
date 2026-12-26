// Katapult mit Steinen, Rammwagen, Turm auf Rädern und das Seil am Burgtor. Wird nur von view.cpp eingebunden.
static const Color STEINWEISS{226, 226, 240, 255}, HEUGELB{250, 222, 120, 255}, HOLZ{190, 134, 84, 255};
static void tastenRing(Vector2 m, float voll, bool quer, const char* text, int takt, bool laeuft, int welche);
static float wagenFahrt[MAX_GEGNER] = {};
static bool schiesst(const Welt& w) {
    for (auto& p : w.sp)
        if (p.aktiv && p.schuetze >= 0) return true;
    return false;
}
static bool imKreis(const Welt& w, V2 z) {  // läge dort gerade jemand, der getroffen würde?
    for (auto& g : w.ge)
        if (g.lebt && g.z != GZ::Entsteht && g.art != Art::Ball && laenge(g.pos - z) - g.dick < 2.3f) return true;
    return false;
}
static void katapultBild(const Welt& w, const Ding& d) {
    const bool spannt = d.wer >= 0 && d.spannt > 0;
    V2 blick{1, 0};
    if (spannt) blick = norm(w.katapultZiel(d) - d.pos);
    Rumpf r;
    r.p = d.pos, r.dreh = atan2f(blick.x, blick.z);
    // Der Arm schnellt hoch, prallt ans Polster und sinkt langsam zurück
    float kipp = .13f, ruck = 0;
    if (d.t < 6)
        kipp = .13f + 1.4f * d.t / 6.f;
    else if (d.t < 80)
        kipp = 1.53f - .16f * expf(-(d.t - 6) * .16f) * fabsf(sinf((d.t - 6) * .5f)) -
               1.4f * std::clamp((d.t - 40) / 40.f, 0.f, 1.f);
    if (d.nr) kipp = std::min(kipp, .13f);
    if (d.t < 24) ruck = .1f * expf(-d.t * .16f) * cosf(d.t * .7f);
    if (spannt) kipp = .13f - .17f * std::min(1.f, d.spannt / 14.f) + .012f * sinf(w.takt * 1.3f);
    r.kipp = -ruck;
    r.an(T_KATAPULT, 0, 0, 0);
    const auto o = r.punkt(0, .64f, .05f);
    Rumpf arm = r;
    arm.p = {o.x, o.z}, arm.y = o.y, arm.kipp = kipp;
    arm.an(T_KATAPULT_ARM, 0, 0, 0);
    if (d.nr) arm.an(T_WURFSTEIN, 0, .3f, -1.75f);
}
static bool katapultDing(const Welt& w, const Ding& d) {
    if (d.art == DA::Katapult) {
        katapultBild(w, d);
        return true;
    }
    if (d.art == DA::Steine) {  // wippt, wenn ein Stein bereitliegt
        const float f = d.nr > 0 ? expf(-std::min(d.t, 200) * .12f) * cosf(d.t * .5f) : 0;
        auto& l = stelle(w.krakeDing() ? T_SAECKE : T_STEINE, d.pos, 0, .3f, d.nr > 0 ? 1.f : .86f, 0,
                         d.nr > 0 ? WHITE : Color{110, 100, 140, 255}, d.nr > 0 ? 0.f : .35f);
        l.form[1] = 1 + .12f * f;
        return true;
    }
    if (d.art != DA::Seil) return false;
    const bool frei = w.seilFrei(d);
    const float zug = d.prall > 0 && d.t < 40 ? sinf(PI * d.t / 40.f) : d.auf * .8f;
    stelle(T_SEILPFOSTEN, d.pos, 0, .5f, 1.1f);
    const V2 q = d.pos + V2{sinf(.5f), cosf(.5f)} * .88f;
    auto& l = stelle(T_SEIL, q, 2.62f - .45f * zug, 0, 1.1f, .06f * sinf(w.takt * .05f), GOLDGELB,
                     frei ? .3f + .25f * sinf(w.takt * .25f) : 0);
    l.form[3] = (frei ? .22f : .07f) * sinf(w.takt * (frei ? .2f : .04f));
    return true;
}
static void wagenBild(const Welt& w, int i) {
    auto& g = w.ge[i];
    const float T = w.takt, blitz = g.blitz > 0 ? .7f * std::min(1.f, g.blitz / 10.f) : 0;
    const bool turm = g.dick > 0, taumelt = g.z == GZ::Betaeubt;
    // Vor dem Schlag rollt er ein Stück zurück, dann kracht er vor
    const float f = float(g.frist) / std::max(1, w.w.tor.takt * 5 / 4);
    const float stoss = f > .55f           ? -.9f * sinf((f - .55f) / .45f * PI * .5f)
                        : f > 0 && f < .1f ? .3f * (1 - f / .1f)
                                           : 0;
    Rumpf r;
    r.p = g.pos + g.blick * stoss, r.dreh = atan2f(g.blick.x, g.blick.z);
    r.ton = blitz > 0  ? WHITE
            : f > .75f ? Color{255, 90, 70, 255}
                       : WHITE,
    r.ts = blitz > 0  ? blitz
           : f > .75f ? .3f
                      : 0;
    r.s = g.z == GZ::Entsteht ? std::min(1.f, .3f + g.t / 40.f) : 1;
    r.y = .04f * fabsf(sinf(wagenFahrt[i] * 3.1f));
    r.roll = (taumelt ? .11f * sinf(T * .5f) * (1 - g.t / 110.f) : .025f * sinf(wagenFahrt[i] * 2.3f));
    if (!turm) {
        r.s *= 1.08f;
        r.an(T_RAMMWAGEN, 0, 0, 0);
        return;
    }
    r.an(T_TURM_WAGEN, 0, 0, 0);
    for (int k = 0; k < g.zahl; k++)  // oben schwankt es mehr als unten
        r.an(T_TURM_STOCK, .04f * k * sinf(T * .06f + k), .69f + 1.25f * k, 0, k % 2 ? .05f : -.04f);
    r.an(T_TURM_DACH, .04f * g.zahl * sinf(T * .06f + g.zahl), .69f + 1.25f * g.zahl, 0);
}
static Vector3 steinOrt(const Stein& s) {
    const float f = float(s.t) / s.dauer, weit = laenge(s.nach - s.von);
    const bool gross = s.r > 2;
    const V2 p = s.von + (s.nach - s.von) * f;
    return {p.x, (gross ? 2.5f : 1.9f) * (1 - f) + (gross ? 2.4f + .14f * weit : .9f) * 4 * f * (1 - f) + .2f * f, p.z};
}
static void steinBild(const Welt& w) {
    for (auto& s : w.steine)
        if (s.t >= 0) {
            const auto o = steinOrt(s);
            stelle(w.krakeDing() ? T_PFEFFER : T_WURFSTEIN, {o.x, o.z}, o.y, s.t * .1f, s.r > 2 ? 1.25f : 1.f, s.t * .16f);
        }
    for (auto& p : w.sp)  // wer trägt, hält ihn über dem Kopf
        if (p.aktiv && p.stein)
            stelle(
                w.krakeDing() ? T_PFEFFER : T_WURFSTEIN, p.pos,
                (p.held == Held::Magier ? 2.6f : 2.1f) * p.gross + (p.laeuft ? .07f * fabsf(sinf(w.takt * .22f)) : 0),
                atan2f(p.blick.x, p.blick.z), 1.05f);
}
static void katapultSpur(const Welt& w) {
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = w.ge[i];
        static V2 war[MAX_GEGNER];
        if (g.lebt && g.art == Art::Wagen) {
            const float v = laenge(g.pos - war[i]);
            if (v < 1) wagenFahrt[i] += v;
            if (v > .005f && v < 1 && (w.takt + i * 7) % 16 == 0)
                plus(FA::Staub, g.pos - g.blick * (1.2f + g.dick), .15f, .8f, 26, {214, 196, 170, 255}, {0, .008f, 0},
                     zf() * 360);
        }
        war[i] = g.pos;
    }
    for (auto& s : w.steine)
        if (s.t >= 0 && s.t % 3 == 0) {
            const auto o = steinOrt(s);
            plus(FA::Staub, {o.x, o.z}, o.y, .5f, 18, {240, 236, 250, 255}, {}, zf() * 360);
        }
    if (!seilTipp && bossDa(w))  // erst zeigen, wenn es das erste Mal zählt
        for (auto& d : w.dinge)
            if (d.art == DA::Seil && w.seilFrei(d)) {
                seilTipp = true;
                if (!viewRat) melden("Er nimmt Anlauf! Schnell, zieht am Seil!", GOLDGELB, 260);
            }
}
static void katapultBoden(const Welt& w) {
    for (auto& s : w.steine)  // Schatten wird schärfer, der Kreis zeigt den Einschlag
        if (s.t >= 0) {
            const float f = float(s.t) / s.dauer;
            const V2 p = s.von + (s.nach - s.von) * f;
            if (s.r < 0) continue;
            kreis(p, .05f, .75f - .3f * 4 * f * (1 - f), {40, 30, 62, 130}, .3f, .5f);
            kreis(s.nach, .055f, s.r, mitA(s.wer >= 0 ? SPF[s.wer] : WHITE, .9f), .12f, .2f);
        }
    for (auto& d : w.dinge) {
        if (d.art != DA::Katapult || d.wer < 0 || d.spannt <= 0 || !w.katapultHier(d)) continue;
        const V2 z = w.katapultZiel(d), v = z - d.pos;
        const bool gut = imKreis(w, z);
        const Color c = gut ? GOLDGELB : SPF[d.wer];
        const float weit = laenge(v), lauf = fmodf(w.takt * .03f, 1.f);
        for (float s = 2 + lauf * .9f; s < weit - 2.3f; s += .9f)
            kreis(d.pos + v * (s / weit), .06f, .13f, mitA(c, .85f), .06f, 1);
        kreis(z, .058f, 2.3f, c, gut ? .2f : .14f, gut ? .34f : .2f);
        kreis(z, .06f, .3f, WHITE, .1f, .7f);
    }
}
static void hinPfeil(V2 p, float hoch, Color c, float takt) {  // hüpfender Pfeil über einem Gerät
    Vector2 m = bildOrt({p.x, hoch, p.z}, kam);
    const float x = std::clamp(m.x, 40.f, 1240.f), y = std::clamp(m.y, 130.f, 590.f) + 7 * sinf(takt * .14f);
    auto pf = [&](float g, Color f) {
        DrawRectangleRounded({x - 7 - g, y - 26 - g, 14 + 2 * g, 22 + 2 * g}, .3f, 4, f);
        DrawTriangle({x - 19 - g * 1.8f, y - 6 - g}, {x, y + 16 + g * 1.6f}, {x + 19 + g * 1.8f, y - 6 - g}, f);
    };
    pf(4, {52, 42, 92, 245}), pf(0, c);
}
static void katapultZeichen(const Welt& w) {
    if (w.kampf < 0 || w.wahlZeit || w.gewonnen || w.wellenPause > 0) return;
    const bool spiel = w.spiel.art == SA::Katapult;
    bool traegt = false, geladen = false, fern = false;
    for (auto& g : w.ge)
        fern |= g.lebt && g.art == Art::Wagen && g.pos.x > w.plan.kampf[w.kampf].f.a.x + 8.5f;  // noch zu treffen
    for (auto& p : w.sp) traegt |= p.aktiv && p.stein;
    for (auto& d : w.dinge) geladen |= d.art == DA::Katapult && d.nr && w.katapultHier(d);
    for (size_t k = 0; k < w.dinge.size(); k++) {
        auto& d = w.dinge[k];
        if (d.art == DA::Seil && w.seilFrei(d)) {
            bool nah = false;
            for (int i = 0; i < 4; i++) nah |= w.sp[i].aktiv && viewArt[i] && w.dingBei(i) == int(k);
            if (!nah) hinPfeil(d.pos, 3.5f, GOLDGELB, w.takt * 1.8f);
            continue;
        }
        if ((d.art != DA::Katapult && d.art != DA::Steine) || !w.katapultHier(d)) continue;
        int wer = -1;  // steht jemand davor, zeigt der Ring die Taste
        bool nah = false;
        for (int i = 0; i < 4; i++) {
            auto& p = w.sp[i];
            if (!p.aktiv || !viewArt[i]) continue;
            nah |= w.dingBei(i) == int(k);
            if (d.art == DA::Katapult && d.nr && d.wer < 0 && !p.stein && p.z == SZ::Frei &&
                laenge(d.pos - p.pos) < 2.3f)
                wer = i;
        }
        if (wer >= 0) {
            Vector2 m = bildOrt({d.pos.x, 2.6f, d.pos.z}, kam);
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 16, 130.f, 560.f)}, 0, viewArt[wer] == 2,
                       "halten und zielen!", w.takt, false, false);
        } else if (d.wer >= 0) {  // golden heißt: jetzt!
            if (viewArt[d.wer] && imKreis(w, w.katapultZiel(d))) {
                Vector2 m = bildOrt({d.pos.x, 2.6f, d.pos.z}, kam);
                viewText("Loslassen!", std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 30, 110.f, 560.f), 30, GOLDGELB,
                         1);
            }
        } else if (nah)
            continue;
        else if (d.art == DA::Katapult ? (d.nr ? spiel && fern : traegt) : spiel && !traegt && !geladen && d.nr > 0)
            hinPfeil(d.pos, d.art == DA::Steine ? 1.9f : 2.5f,
                     d.nr && d.art == DA::Katapult ? Color{150, 236, 130, 255} : GOLDGELB, w.takt);
    }
}
static void katapultZeile(const Welt& w) {
    const int noch = w.spiel.wurf + w.rammwagen();
    if (!noch && w.spiel.runde < 3)
        return viewText(w.spiel.runde ? "Gleich kommen die nächsten!" : "Gleich kommen die Rammwagen!", 640, 8, 30,
                        WHITE, 1);
    viewText(noch ? TextFormat("Haltet die Rammwagen auf!  Noch %d", noch) : "Der Hof ist frei!", 640, 8, 30, WHITE, 1);
}
static bool katapultEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::SpielRunde:
            if (w.spiel.art != SA::Katapult) return false;
            if (e.wert > 1)
                melden(e.wert < 3 ? "Die nächsten sind schneller!" : "Ein Turm auf Rädern! Er braucht drei Treffer",
                       GOLDGELB, 200);
            return true;
        case EA::SteinDa:
            ringsum(FA::Staub, o, .5f, 6, .5f, 18, STEINWEISS, .06f, .02f);
            if (!steinTipp)
                steinTipp = true,
                melden("Bringt den Stein zum Katapult! Mit A könnt ihr ihn auch werfen", STEINWEISS, 240);
            return true;
        case EA::SteinLiegt:
            plus(FA::Ring, o, .07f, 2.2f, 18, {150, 236, 130, 255});
            sagt("Geladen!", o, {150, 236, 130, 255});
            return true;
        case EA::SteinWurf:
            ringsum(FA::Staub, o, 1.6f, 4, .4f, 14, STEINWEISS, .05f, .02f);
            return true;
        case EA::KatapultSpannt:
            return true;
        case EA::KatapultSchuss:
            wackel = std::max(wackel, .4f);
            plus(FA::Funke, o + V2{.4f, 0}, 2.4f, 2.4f, 10, WHITE);
            ringsum(FA::Staub, o, .3f, 12, .8f, 26, {224, 208, 186, 255}, .1f, .02f);
            return true;
        case EA::SteinTrifft: {
            const bool gross = e.nach.x > 2;
            const int n = int(e.wert);
            wackel = std::max(wackel, gross ? .75f : .3f);
            plus(FA::Ring, o, .07f, e.nach.x * 1.7f, 22, n ? GOLDGELB : STEINWEISS);
            plus(FA::Funke, o, .8f, gross ? 4.f : 2.f, 11, WHITE);
            ringsum(FA::Staub, o, .3f, gross ? 14 : 6, gross ? 1.1f : .6f, 32, {214, 200, 186, 255}, .11f, .04f);
            ringsum(FA::Funke, o, .4f, gross ? 9 : 4, .3f, 26, {170, 168, 190, 255}, .1f, .12f);
            if (gross)
                sagt(n > 2    ? "Unglaublich!"
                     : n == 2 ? "Doppeltreffer!"
                     : n      ? "Volltreffer!"
                              : "Daneben!",
                     o + V2{0, -.8f}, n ? GOLDGELB : STEINWEISS);
            return true;
        }
        case EA::WagenRammt:
            wackel = std::max(wackel, .5f);
            plus(FA::Ring, o - V2{1.4f, 0}, .8f, 2.f, 16, {255, 150, 110, 255});
            ringsum(FA::Staub, o - V2{1.6f, 0}, .9f, 8, .6f, 22, {224, 208, 186, 255}, .08f, .03f);
            sagt("Schnell, haut drauf!", o + V2{.6f, 0}, {255, 170, 130, 255});
            return true;
        case EA::WagenBricht: {
            const float h = e.wert > 0 ? 1.2f + 1.25f * e.wert : .8f;
            plus(FA::Staub, o, h, 3.4f, 36, {206, 176, 246, 255}, {0, .01f, 0}, zf() * 60);
            ringsum(FA::Staub, o, h, 12, 1.2f, 36, {224, 204, 255, 255}, .11f, .03f);
            ringsum(FA::Funke, o, h, 12, .34f, 34, HOLZ, .12f, .15f);
            ringsum(FA::Stern, o, h, 5, .4f, 36, WHITE, .07f, .1f);
            if (e.wert > 0)
                sagt(e.wert > 1 ? "Noch zwei!" : "Noch einer!", o + V2{0, .8f}, GOLDGELB);
            else if (w.takt % 3 == 0)
                sagt("Nichts wie weg!", o + V2{0, 1.4f}, {186, 236, 140, 255});
            return true;
        }
        case EA::SeilZug:
            plus(FA::Ring, o, 1.6f, 2.f, 20, GOLDGELB);
            sagt("Tor auf!", o, GOLDGELB);
            return true;
        case EA::InsHeu:
            wackel = std::max(wackel, 1.f);
            plus(FA::Funke, o, 1.6f, 4.f, 14, WHITE);
            ringsum(FA::Funke, o, 1.4f, 20, .5f, 46, HEUGELB, .13f, .15f);
            ringsum(FA::Staub, o, 1.f, 12, 1.1f, 36, HEUGELB, .1f, .04f);
            sagt("Rums! Ins Heu!", o + V2{1, 0}, HEUGELB);
            return true;
        case EA::AusHeu:
            ringsum(FA::Funke, o, 1.8f, 12, .4f, 36, HEUGELB, .1f, .12f);
            sagt("Ha... ha... hatschi!", o + V2{1.4f, 0}, WHITE);
            return true;
        default:
            return false;
    }
}
