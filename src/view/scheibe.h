// S-1 „Die Drehscheibe": die Walze der großen Spieluhr als Bühne, ruhende Lichter, rollende Fässer. Nur für view.cpp
static const Color DS_HELL{255, 226, 120, 255};
static float dsBalken = 0, dsBlitz = 0;
static void dsBild(const Welt& w) {
    if (!w.plan.rund || w.plan.kampf.empty()) return;
    const auto& s = w.scheibe;
    const V2 m = w.plan.kampf[0].f.mitte();
    stelle(T_SCHEIBE_RAND, m, 0, 0, 1);
    stelle(T_SCHEIBE_AUSSEN, m, 0, s.winkel[0], 1, 0, DS_HELL, .3f * dsBlitz);
    stelle(T_SCHEIBE_INNEN, m, 0, s.winkel[1], 1, 0, DS_HELL, .3f * dsBlitz);
    leuchte(m + V2{0, -9}, 9, .7f);
    if (!w.dsLaeuft()) return;
    for (int k = 0; k < s.lichter; k++) leuchte(s.licht[size_t(k)], 4.2f, s.besetzt[size_t(k)] >= 0 ? 1.1f : .7f);
    for (auto& f : s.fass) {
        if (!f.z) continue;
        const float weit = laenge(f.pos - m), dreh = atan2f(f.r.x, f.r.z);
        const float y = f.z == 1    ? .72f + 2.5f * std::max(0.f, 1 - f.t / 14.f)          // plumpst auf den Rand
                        : weit > 9.3f ? .72f - (f.weg > 3 ? 1.6f * (weit - 9.3f) : 0)      // kippt drüben hinunter
                                      : .53f;
        stelle(T_ROLLFASS, f.pos + (f.z == 1 ? f.r * (.07f * sinf(f.t * .5f)) : V2{}), y, dreh, 1, f.weg / .53f);
    }
}
static void dsBoden(const Welt& w) {
    if (!w.dsLaeuft() || w.scheibe.fertig) return;
    const auto& s = w.scheibe;
    const float T = w.takt;
    if (s.pause <= 0)
        for (int k = 0; k < s.lichter; k++) {
            const int wer = s.besetzt[size_t(k)];
            const V2 o = s.licht[size_t(k)];
            const Color c = wer >= 0 ? Color{255, 255, 255, 255} : DS_HELL;
            flach(zei(6), o, .06f, 2.5f + .1f * sinf(T * .1f + k), 0, mitA(DS_HELL, wer >= 0 ? .95f : .6f));
            kreis(o, .07f, DS_LICHT + (wer >= 0 ? .05f : .07f * sinf(T * .12f + k)), c, .14f, wer >= 0 ? .4f : .16f);
            if (wer >= 0)  // der Balken als Ring, der nach außen wächst
                kreis(o, .075f, std::max(.2f, DS_LICHT * s.voll), DS_HELL, .12f, .45f);
        }
    for (auto& f : s.fass)
        if (f.z == 1)  // hier rollt es gleich entlang
            for (int k = 0; k < 9; k++) {
                const float l = 1.6f + k * 1.9f + fmodf(f.t * .06f, 1.f) * 1.9f;
                const V2 o = f.pos + f.r * l;
                if (laenge(o - w.feldMitte()) < DS_RADIUS - .3f)
                    kreis(o, .065f, .34f - .02f * k, {255, 110, 80, (unsigned char)(230 - 18 * k)}, .1f, .5f);
            }
        else if (f.z == 2)
            kreis(f.pos, .05f, .6f, {40, 30, 62, 110}, .3f, .7f);
}
static void dsTakt(const Welt& w) {
    if (w.takt < 2) dsBalken = dsBlitz = 0;
    if (!w.dsLaeuft()) return;
    const auto& s = w.scheibe;
    dsBalken += ((s.pause > 0 && !s.fertig ? 0 : s.voll) - dsBalken) * .25f;
    dsBlitz *= .93f;
    if (s.pause <= 0 && !s.fertig)
        for (int k = 0; k < s.lichter; k++)
            if ((w.takt + k * 3) % (s.besetzt[size_t(k)] >= 0 ? 4 : 10) == 0)
                plus(FA::Funke, s.licht[size_t(k)] + V2{zf() * 2 - 1, zf() * 2 - 1}, .15f, .4f, 34, DS_HELL, {0, .035f, 0});
    if (s.fertig && w.takt % 4 == 0)
        plus(FA::Funke, w.feldMitte() + V2{zf() * 14 - 7, zf() * 14 - 7}, .3f + 2 * zf(), .5f, 50, DS_HELL, {0, .035f, 0});
}
static void dsZeichen(const Welt& w) {
    if (!w.dsLaeuft() || w.wellenPause > 0 || (bannerZeit > 0 && bannerOben)) return;
    const auto& s = w.scheibe;
    const float X = 480, Y = 66, B = 320, H = 24;
    DrawRectangleRounded({X - 6, Y - 6, B + 12, H + 12}, 1, 8, {40, 30, 62, 225});
    DrawRectangleRounded({X, Y, B, H}, 1, 8, {92, 76, 122, 255});
    if (dsBalken > .04f) DrawRectangleRounded({X, Y, std::max(H, B * std::min(1.f, dsBalken)), H}, 1, 8, DS_HELL);
    const int n = w.dsToene(), hat = s.fertig ? n : s.ton;  // je Ton eine Note
    for (int i = 0; i < n; i++)
        DrawTexturePro(tWelt, wfeld(1), {X - 14 - (n - i) * 36.f, Y - 8, 40, 40}, {}, 0, i < hat ? WHITE : Color{96, 88, 132, 230});
    if (const int z = w.dsZeit(); z > 0 && !s.fertig && z - s.uhr < 15 * TAKT) {
        const bool rot = s.uhr / 15 % 2;
        DrawCircleV({X + B + 44, Y + 12}, 27, {40, 30, 62, 235});
        viewText(TextFormat("%d", (z - s.uhr + TAKT - 1) / TAKT), X + B + 44, Y - 7, 36, rot ? Color{255, 130, 90, 255} : WHITE, 1);
    }
}
static void dsZeile(const Welt& w) {
    const auto& s = w.scheibe;
    const int drin = int(std::count_if(s.besetzt.begin(), s.besetzt.end(), [](int i) { return i >= 0; })), frei = s.lichter - drin;
    viewText(s.fertig                                  ? "Hört ihr? Die Spieluhr singt wieder!"
             : w.spiel.runde == 3 && s.wechsel < 70    ? "Achtung, gleich andersherum!"
             : s.pause <= 0 && drin > 0 && frei > 1    ? TextFormat("Noch %d Lichter sind frei!", frei)
             : s.pause <= 0 && drin > 0 && frei == 1   ? "Noch ein Licht ist frei!"
             : s.pause <= 0 && drin > 0                ? "Super! Drinbleiben!"
             : s.lichter == 1                          ? "Lauf ins Licht und bleib darin!"
                                                       : "Jeder in ein Licht und darin bleiben!",
             640, 8, 30, WHITE, 1);
}
static bool dsEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::DsLicht:
            for (int k = 0; k < w.scheibe.lichter; k++) ringsum(FA::Funke, w.scheibe.licht[size_t(k)], .3f, 8, .4f, 26, DS_HELL, .05f, .05f);
            break;
        case EA::DsTon:
            dsBlitz = 1;
            for (int k = 0; k < w.scheibe.lichter; k++) {
                plus(FA::Ring, w.scheibe.licht[size_t(k)], .1f, 3.2f, 26, DS_HELL);
                ringsum(FA::Stern, w.scheibe.licht[size_t(k)], .8f, 6, .4f, 34, WHITE, .07f, .08f);
            }
            break;
        case EA::DsRunde:
            snprintf(banner, 64, "Runde %d!", w.frist() ? w.rundeNr() : int(e.wert));
            snprintf(banner2, 64, "%s", e.wert < 2.5f ? "Innen und außen drehen sich gegeneinander" : "Jetzt wechselt sie auch noch die Richtung");
            bannerZeit = 110, bannerOben = true;
            break;
        case EA::DsWechsel:
            sagt("Andersherum!", w.feldMitte(), {255, 206, 170, 255});
            break;
        case EA::DsFass:
            break;
        case EA::DsBums:
            ringsum(FA::Stern, o, 1.1f, 5, .4f, 26, WHITE, .07f, .07f);
            sagt("Bums!", o, {255, 206, 170, 255});
            wackel = std::max(wackel, .3f);
            break;
        case EA::DsKrach:
            ringsum(FA::Staub, o, .5f, 7, .8f, 28, {232, 190, 136, 255}, .06f, .04f);
            ringsum(FA::Stern, o, .8f, 6, .35f, 26, {255, 226, 160, 255}, .09f, .08f);
            break;
        case EA::DsKnapp:
            sagt("Schnell!", w.feldMitte(), {255, 170, 60, 255});
            break;
        case EA::DsNochmal:
            snprintf(banner, 64, "Die Feder ist abgelaufen!");
            snprintf(banner2, 64, "Aufgezogen! Gleich noch einmal, etwas ruhiger");
            bannerZeit = 110, bannerOben = true;
            break;
        case EA::DsFertig:
            dsBlitz = 1;
            for (int k = 0; k < 3; k++) plus(FA::Ring, o, .3f, 5.f + 4 * k, 34 + 10.f * k, DS_HELL);
            break;
        default:
            return false;
    }
    return true;
}
