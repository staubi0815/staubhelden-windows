// Krüge, Kisten, Fässer und Sträucher zum Kaputthauen. Wird nur von view.cpp eingebunden.
static bool bruchDing(const Welt& w, const Ding& d) {
    if (d.art != DA::Bruch) return false;
    if (d.fertig || !imBlick(d.pos, 36) || fassLiegt(w, d)) return true;
    static const float GROSS[6] = {1.12f, 1.05f, 1.08f, 1.12f, 1.2f, 1.1f};
    const bool schnee = d.pos.x > bPlan.schneeAb;
    const float z = d.pos.x * 1.7f + d.pos.z * 2.3f;  // jeder steht ein bisschen anders
    const bool eckig = d.nr == int(BR::Kiste);
    auto& l = stelle(d.nr == int(BR::Melone) ? T_ST_MELONE : d.nr == int(BR::Sandball) ? T_OA_BALL : T_KRUG + d.nr + (schnee ? 4 : 0), d.pos, 0, eckig ? .35f * sinf(z) : .6f * sinf(z),
                     GROSS[d.nr] * (1 + .08f * sinf(z * 3)));
    if (const auto ton = nutzenTon(w, int(&d - w.dinge.data())); ton.s > 0) sigAn(l, ton), l.kipp = .1f * sigWackel(float(w.takt));  // wird gerade gebraucht
    else if (const SigTon s = d.nr == int(BR::Melone) ? zielTon(w, d.pos) : SigTon{}; s.s > 0) sigAn(l, s), l.form[3] = .12f * sigWackel(float(w.takt));
    if (d.nr == int(BR::Strauch)) {  // raschelt, wenn jemand vorbeiläuft
        float nah = 9;
        for (auto& p : w.sp)
            if (p.aktiv && p.laeuft) nah = std::min(nah, laenge(p.pos - d.pos));
        l.form[3] = (nah < 1.5f ? .09f : .02f) * sinf(w.takt * (nah < 1.5f ? .5f : .05f) + z);
    }
    return true;
}
static bool podestDing(const Welt& w, const Ding& d) {
    if (d.art != DA::Podest) return false;
    if (!imBlick(d.pos, 36)) return true;
    const bool schnee = d.pos.x > bPlan.schneeAb;
    stelle((bPlan.wueste ? T_WU_PODEST1 : bPlan.glut ? T_GL_PODEST1 : schnee ? T_PODEST1_SCHNEE : T_PODEST1) + d.nr - 1, d.pos, 0, 0, 1);
    if (d.fund == Fund::Nichts) return true;
    const float weg = d.fertig ? std::max(0.f, 1 - d.t / 20.f) : 1, y = PODEST_H[d.nr];
    if (weg <= 0) return true;
    const float hoch = y + .35f + .08f * sinf(w.takt * .07f) + (d.fertig ? d.t * .06f : 0);
    if (d.fund == Fund::Herz)
        stelle(T_HERZCHEN, d.pos, hoch + .15f, .5f * sinf(w.takt * .05f), 1.7f * weg);
    else
        stelle(T_STERNGROSS, d.pos, hoch + .65f, .6f * sinf(w.takt * .05f), 1.15f * weg, 0, {255, 190, 40, 255}, .35f);
    if (!d.fertig && w.takt % 34 == 0)
        plus(FA::Stern, d.pos + V2{zf() - .5f, zf() - .5f}, hoch + .3f, .3f, 40, WHITE, {0, .025f, 0});
    return true;
}
static void scherbenBild() {
    for (auto& s : scherben)
        stelle(s.was, s.pos, s.y, s.dreh, s.gross * std::min(1.f, (56 - s.t) / 14.f), s.y > .08f ? s.t * .25f : 0);
}
static void bruchTaktBild(const Welt&) {
    for (auto& s : scherben) {
        s.t++, s.pos = s.pos + s.v * DT, s.y += s.vy * DT, s.vy -= 17 * DT;
        if (s.y < .05f) s.y = .05f, s.vy = s.vy < -2 ? s.vy * -.4f : 0, s.v = s.v * .55f;
        s.dreh += laenge(s.v) * .06f;
    }
    std::erase_if(scherben, [](auto& s) { return s.t >= 56; });
}
static bool bruchEreignis(const Welt& w, const Ereignis& e) {
    if (e.art == EA::Sternchen) {
        plus(FA::Funke, e.pos, 1.f, 2.6f, 18, {255, 232, 130, 255});
        ringsum(FA::Stern, e.pos, .9f, 7, .4f, 30, WHITE, .06f, .09f);
        return true;
    }
    if (e.art == EA::Podest) {
        const Color f = int(e.nach.x) == int(Fund::Herz) ? Color{255, 130, 150, 255} : Color{255, 232, 130, 255};
        plus(FA::Ring, e.pos, e.nach.z + .1f, 2.6f, 24, f);
        for (auto& p : w.sp)  // jeder bekommt etwas davon ab
            if (p.aktiv && p.z != SZ::Blase)
                plus(FA::Funke, p.pos, p.y + .9f, 2.2f, 18, f), ringsum(FA::Stern, p.pos, p.y + .8f, 6, .4f, 30, WHITE, .06f, .09f);
        return true;
    }
    if (e.art != EA::Bruch) return false;
    const int nr = std::clamp(int(e.wert), 0, 4), was = nr == 0 ? T_SCHERBE : nr == 3 ? T_BLATT : T_LATTE;
    static const Color STAUB[5] = {{240, 206, 176, 255}, {232, 210, 170, 255}, {232, 210, 170, 255}, {190, 226, 140, 255}, {246, 212, 146, 255}};
    for (int i = 0, n = nr == 4 ? 0 : nr == 3 ? 12 : 8; i < n && scherben.size() < 90; i++) {
        const float a = i * 6.283f / n + zf(), v = 1.6f + zf() * 2.6f;
        scherben.push_back({was, 0, e.pos + V2{sinf(a), cosf(a)} * .22f, V2{sinf(a), cosf(a)} * v, .3f + zf() * .5f,
                            (nr == 3 ? 2.2f : 3.2f) + zf() * 2.6f, zf() * 6.28f, .8f + zf() * .6f});
    }
    plus(FA::Funke, e.pos, .5f, 2.2f, 9, WHITE);
    ringsum(FA::Staub, e.pos, .3f, nr == 4 ? 16 : 6, .9f, 26, STAUB[nr], nr == 4 ? .09f : .05f, .02f);
    if (int(e.nach.x) != int(Fund::Nichts)) ringsum(FA::Stern, e.pos, .7f, 6, .36f, 32, WHITE, .05f, .1f);
    return true;
}
