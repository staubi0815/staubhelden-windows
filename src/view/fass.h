// Knallfass (rot, mit Lunte) und Funkenfass (blau, es blitzt) bei Bossen. Regeln: src/sim/knallfass.cpp. Wird nur von view.cpp eingebunden
static const Color FASSBLAU{64, 132, 255, 255}, BLITZHELL{196, 236, 255, 255};
constexpr float FASS_GROSS = 1.3f;
// Farbe und Zittern: liegt es bereit, atmet es gelb. Brennt die Lunte, blinkt es rot und bläht sich auf
static void fassFarbe(const Welt& w, int ding, Lage& l) {
    const Knallfass* f = nullptr;
    if (!w.fassDing(ding, &f)) return;
    const float T = float(w.takt);
    SigTon s{FASSBLAU, f->funke ? .62f : 0.f};
    if (f->brennt) {
        s = sigKnalltTon(float(f->brennt));
        const float g = sigKnalltGross(float(f->brennt));
        l.form[0] *= g, l.form[1] *= g, l.form[2] *= g;
    } else if (f->z == FZ_LIEGT) {
        const float a = sigAtem(T);
        s = f->funke ? SigTon{{(unsigned char)(64 + 191 * a), (unsigned char)(132 + 74 * a), (unsigned char)(255 - 207 * a), 255}, .7f} : sigNutzenTon(T);
        l.form[3] += .14f * sigWackel(T), l.ort[1] += .07f * a;
    }
    sigAn(l, s);
}
static bool fassLiegt(const Welt& w, const Ding& d) {  // für bruchDing: die beiden sehen anders aus als Krüge
    if (d.nr < int(BR::Knallfass)) return false;
    fassFarbe(w, int(&d - w.dinge.data()), stelle(T_JU_KNALL, d.pos, 0, .4f, FASS_GROSS));
    return true;
}
static void fassBild(const Welt& w) {  // was hereinrollt und was gleich knallt
    for (auto& f : w.faesser) {
        if (f.z != FZ_ROLLT && f.z != FZ_BRENNT) continue;
        const V2 o = w.dinge[size_t(f.ding)].pos, d = f.nach - f.von;
        const float weit = laenge(o - f.von), rest = laenge(f.nach - o), steht = f.z == FZ_ROLLT ? std::clamp(1 - rest / 1.2f, 0.f, 1.f) : 1;
        const float quer = atan2f(d.x, d.z);
        auto& l = stelle(T_JU_KNALL, o, (.45f + .16f * fabsf(sinf(weit * 1.9f))) * (1 - steht), quer, FASS_GROSS, steht < 1 ? weit * 1.7f * (1 - steht) : 0);
        fassFarbe(w, f.ding, l);
    }
}
static void fassTaktBild(const Welt& w) {
    for (auto& f : w.faesser) {
        if (!f.z) continue;
        V2 o = w.dinge[size_t(f.ding)].pos;
        float hoch = 1.3f;
        for (auto& p : w.sp)
            if (p.aktiv && p.last == f.ding) o = p.pos, hoch = 3.1f;
        for (auto& l : w.lf)
            if (l.lebt && l.ding == f.ding) o = l.wo(), hoch = l.hoehe() + 1;
        if (f.brennt) sigKnalltFunken(o, hoch, w.takt);
        if (f.funke && (w.takt + f.ding * 5) % 9 == 0) {  // kleine Blitze springen heraus
            const float a = zf() * 6.28f, b = a + 1.2f * (zf() - .5f), y = hoch - .7f;
            const V2 p = o + V2{sinf(a), cosf(a)} * .35f, q = o + V2{sinf(b), cosf(b)} * 1.05f;
            plus(FA::Kette, p, y, .09f, 9, BLITZHELL, {q.x, y + .7f * zf(), q.z}, zf() * 99);
        }
        if (f.z == FZ_ROLLT && w.takt % 6 == 0) plus(FA::Staub, o, .15f, .4f, 20, {214, 196, 190, 255}, {0, .015f, 0});
    }
}
static bool fassEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    switch (e.art) {
        case EA::FassRollt:
        case EA::FassTickt: return true;
        case EA::FassDa: ringsum(FA::Staub, o, .1f, 7, .4f, 22, {214, 196, 190, 255}, .05f, .03f); return true;
        case EA::FassZuendet:
            plus(FA::Funke, o, e.wert < 0 ? 1.3f : 3.f, 1.6f, 14, SIG_ROT);
            if (e.wert < 0) sagtEinmal("Weg da!", o, SIG_ROT);
            return true;
        case EA::FassFort: ringsum(FA::Staub, o, .4f, 9, .5f, 24, WHITE, .06f, .03f); return true;
        case EA::FassKnall: {
            const bool funke = e.wert > .5f;
            wackel = std::max(wackel, .4f);
            plus(FA::Funke, o, .8f, 4, 14, funke ? BLITZHELL : Color{255, 220, 150, 255}), plus(FA::Ring, o, .2f, 2.8f, 18, funke ? FASSBLAU : Color{255, 190, 120, 255});
            if (funke)
                for (int k = 0; k < 6; k++) plus(FA::Kette, o, .6f, .13f, 14, k % 2 ? FASSBLAU : BLITZHELL, {o.x + 2.2f * sinf(float(k) * 1.05f), .5f + 1.4f * zf(), o.z + 2.2f * cosf(float(k) * 1.05f)}, zf() * 99);
            else ringsum(FA::Staub, o, .5f, 14, 1.1f, 34, {70, 62, 76, 255}, .1f, .05f), ringsum(FA::Funke, o, .6f, 10, .5f, 26, {255, 150, 60, 255}, .12f, .1f);
            sagtEinmal(funke ? "Bzzt!" : "Bumm!", o, funke ? BLITZHELL : Color{255, 190, 120, 255});
            return true;
        }
        default: (void)w; return false;
    }
}
