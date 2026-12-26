// Schellenberg: Schneehaufen, Eisfels, Rutschrobbe, Schneewichte, Flocken. Wird nur von view.cpp eingebunden.
static const Color SCHNEEWEISS{240, 248, 255, 255}, EISBLAU{150, 214, 250, 255};
static bool schneeHier() { return kMitte.x > bPlan.schneeAb - 14; }
// Zwei Beine, die aus dem Haufen strampeln
static void beineBild(const Welt& w, const Gegner& g, V2 o, float y) {
    static const Color HAUT[ARTEN] = {{236, 230, 214, 255}, {220, 210, 196, 255}, {150, 110, 190, 255},
                                      {130, 210, 120, 255}, {134, 178, 96, 255},  {176, 130, 96, 255},
                                      {190, 180, 206, 255}, {120, 170, 220, 255}, {240, 220, 200, 255},
                                      {236, 110, 110, 255}, {150, 134, 182, 255}, {232, 80, 84, 255},  {150, 154, 186, 255}};
    const float da = std::min(1.f, g.steckt / 14.f), gr = g.art == Art::Krieger ? 2.f : 1.65f;
    for (int s : {-1, 1}) {
        const float a = .45f * sinf(w.takt * .55f + (s > 0 ? PI : 0)) * da;
        auto& l = stelle(T_BEIN, o + V2{s * .2f * gr, 0}, y - .8f * (1 - da) - .12f, .3f * s, gr, a,
                         HAUT[std::min(int(g.art), ARTEN - 1)], .3f);
        l.form[3] = -.22f * s;
    }
}
static bool schneeDing(const Welt& w, const Ding& d) {
    if (d.art == DA::Eisfels) {
        stelle(T_EISFELS, d.pos, 0, d.pos.x * 1.3f, 1.12f);
        return true;
    }
    if (d.art != DA::Schneehaufen) return false;
    const float ruck = d.t < 40 ? .16f * expf(-d.t * .11f) * cosf(d.t * .5f) : 0;
    auto& l = stelle(T_SCHNEEHAUFEN, d.pos, 0, d.pos.x * 2.1f + d.pos.z, 1.08f);
    l.form[1] = 1 - ruck, l.form[0] = l.form[2] = 1 + .5f * ruck;
    return true;
}
static void robbeBild(const Welt& w, int i, float da, Toenung ton) {
    auto& g = w.ge[i];
    const float T = w.takt, an = g.z == GZ::Ansage ? std::min(1.f, float(g.t) / g.dauer) : 0;
    const V2 v = g.rutscht ? g.von : g.blick;
    auto& l = stelle(T_ROBBE, g.pos, 0, atan2f(v.x, v.z), 1.3f * da, 0, ton.c, ton.s);
    if (g.rutscht) {  // Bauch auf dem Eis, Nase voraus
        l.form[2] = 1.14f, l.form[1] = .88f;
        l.kipp = -.1f, l.form[3] = .1f * sinf(T * .5f);
    } else if (an > 0) {  // klatscht dreimal mit den Flossen und duckt sich
        const float k = fabsf(sinf(an * PI * 3));
        l.kipp = an < .8f ? -.34f * k : .14f, l.ort[1] = .1f * k;
        l.form[2] = an > .8f ? .84f : 1;
    } else if (g.z == GZ::Betaeubt) {  // liegt auf dem Rücken und zappelt
        l.form[3] = g.dauer > 100 ? 2.7f + .2f * sinf(T * .3f) : .2f * sinf(T * .2f);
        if (g.dauer > 100) l.ort[1] = .85f;
    } else if (g.z == GZ::Laeuft)
        l.form[3] = .13f * sinf(T * .22f + i), l.ort[1] = .09f * fabsf(sinf(T * .22f + i)), l.kipp = -.06f;
}
static void wichtBild(const Welt& w, int i, float da, Toenung ton) {
    auto& g = w.ge[i];
    const float T = w.takt, dreh = atan2f(g.blick.x, g.blick.z),
                an = g.z == GZ::Ansage ? std::min(1.f, float(g.t) / g.dauer) : 0,
                lauf = g.z == GZ::Laeuft && g.eis <= 0 ? 1.f : 0.f;
    const bool wirr = g.z == GZ::Betaeubt;
    float x = 0;
    for (int n = 0; n < std::max(1, g.stapel); n++) {
        const float t = T * .2f + i + n * .7f;
        x += n ? .07f * sinf(T * .09f + n + i) * (1 + lauf) : 0;  // der Turm schwankt
        const float sackt = g.blitz > 0 && g.stapel > 0 ? .9f * std::min(1.f, g.blitz / 12.f) : 0;
        auto& l = stelle(T_WICHT_ROT + (i + n) % 3, g.pos + V2{x, 0}, n * .82f + sackt + .1f * lauf * fabsf(sinf(t)),
                         dreh + .2f * sinf(t * .4f) * n, 1.12f * da, 0, ton.c, n ? 0 : ton.s);
        l.form[3] = .12f * lauf * sinf(t);
        if (an > 0 && n == g.stapel - 1) {
            l.kipp = an < .8f ? -.4f * an : .4f;
            const V2 e{sinf(dreh), cosf(dreh)}, q{e.z, -e.x};  // der oberste hält den Schneeball hoch
            stelle(T_SCHNEEBALL, g.pos + V2{x, 0} + q * .32f - e * (.4f * an), n * .82f + 1.f + .3f * an, 0,
                   1.f + .3f * an);
        }
        if (wirr) l.kipp = 1.35f, l.ort[1] = .22f + (laenge(g.schub) > 3 ? .35f : 0), l.ort[3] = dreh + g.t * .22f;
    }
}
static void schneeGegner(const Welt& w, int i) {
    auto& g = w.ge[i];
    const float da = g.z == GZ::Entsteht ? std::min(1.f, .25f + g.t / 45.f) : 1;
    if (g.art == Art::Robbe)
        robbeBild(w, i, da, toenung(g));
    else
        wichtBild(w, i, da, toenung(g));
}
static void schneeBild(const Welt& w) {
    for (auto& g : w.ge)
        if (g.lebt && g.steckt > 0 && imBlick(g.pos)) beineBild(w, g, g.pos, 1.02f);
    for (auto& f : w.gf)
        if (f.lebt && f.schnee && f.form == GF::Kreis) {
            const float t = std::min(1.f, float(f.t) / std::max(1, f.ansage));
            stelle(T_SCHNEEBALL, f.nach + (f.pos - f.nach) * t, 1.1f * (1 - t) + 9 * t * (1 - t) + .1f, f.t * .3f,
                   1.35f, f.t * .4f);
        }
}
static void schneeBoden(const Welt& w) {
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Robbe || !imBlick(g.pos)) continue;
        if (g.z == GZ::Ansage && !g.eigen) {  // hier saust sie gleich entlang
            const V2 e = norm(g.blick), q{e.z, -e.x};
            const float v = std::min(1.f, float(g.t) / g.dauer), l = 9.f * std::min(1.f, v * 1.6f);
            for (int k = 0; k < 9; k++) {
                const float a = l * k / 9, b = l * (k + .82f) / 9, breit = .9f;
                viereck(g.pos + e * a + q * breit, g.pos + e * a - q * breit, g.pos + e * b - q * breit,
                        g.pos + e * b + q * breit, .05f,
                        {255, 90, 70, (unsigned char)((60 + 120 * v) * (1 - k / 12.f))});
            }
        }
        if (g.rutscht) kreis(g.pos, .05f, .95f, g.eigen ? EIGEN : Color{255, 90, 70, 230}, .12f, .2f);
    }
}
static V2 flockenWind;                    // so weit hat der Sturm sie schon getragen, siehe licht.h
static void flockenBild(const Welt* w) {  // es schneit leise, Flocken hängen an der Welt und nicht am Bild
    if (!schneeHier()) return;
    static float t = 0;
    t += w ? 1.f : .5f;
    const auto rest = [](float a, float m) { return a - m * floorf(a / m); };
    for (int k = 0; k < 64; k++) {
        const float a = rest(k * 7.31f, 1.f) + k, b = rest(k * 3.77f, 1.f), g = .07f + .07f * b;
        const float x = rest(a * 11.3f + t * (.012f + .012f * b) + flockenWind.x * (.7f + .6f * b) - kMitte.x, 46) -
                        23 + kMitte.x,
                    z = rest(a * 5.9f + t * .006f + flockenWind.z * (.7f + .6f * b) - kMitte.z, 30) - 16 + kMitte.z,
                    y = 9 - rest(t * (.03f + .03f * b) + a, 9);
        if (x < bPlan.schneeAb) continue;
        steht({x + .25f * sinf(t * .03f + k), y, z}, g, 0, zuv(6), {255, 255, 255, 235});
    }
}
static void schneeSpur(const Welt& w) {
    if (w.plan.eis.empty()) return;
    for (int i = 0; i < 4; i++) {  // Eisspäne hinter den Füßen
        auto& p = w.sp[i];
        if (p.aktiv && p.z == SZ::Frei && w.takt % 5 == i && w.aufEis(p.pos) && laenge(p.gleit) > 2.5f)
            plus(FA::Funke, p.pos, .12f, .2f, 18, SCHNEEWEISS, {-p.gleit.x * .004f, .03f, -p.gleit.z * .004f});
    }
    for (auto& g : w.ge)
        if (g.lebt && g.rutscht && w.takt % 3 == 0)
            plus(FA::Staub, g.pos - norm(g.von) * .9f, .15f, .7f, 24, SCHNEEWEISS, {0, .02f, 0}, zf() * 360);
}
static bool schneeEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const Color GELB{255, 226, 120, 255}, ROSA{255, 170, 190, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    auto stiebt = [&](V2 p, int n, float gr, float hoch) {
        ringsum(FA::Staub, p, .5f, n, gr, 34, SCHNEEWEISS, .1f, hoch);
        ringsum(FA::Funke, p, .8f, n / 2 + 2, .3f, 30, SCHNEEWEISS, .11f, hoch + .08f);
    };
    switch (e.art) {
        case EA::RobbeAnsage:
            sagt("Klatsch!", o, ROSA);
            return true;
        case EA::RobbeLos:
            plus(FA::Ring, o, .07f, 1.6f, 16, SCHNEEWEISS);
            stiebt(o, 6, .7f, .03f);
            return true;
        case EA::RobbePrallt:
            stiebt(o, 7, .8f, .04f);
            wackel = std::max(wackel, .12f);
            return true;
        case EA::RobbeBumm:
            plus(FA::Funke, o, .8f, 2.6f, 12, WHITE);
            ringsum(FA::Stern, o, 1.1f, 7, .42f, 44, WHITE, .07f, .07f);
            stiebt(o, 9, .9f, .05f);
            sagt("Boing!", o, GELB);
            wackel = std::max(wackel, .35f);
            return true;
        case EA::WichtHoch:
            sagt(e.wert > 2 ? "Hopp, ganz oben!" : "Hopp!", o, WHITE);
            plus(FA::Ring, o, .07f, 1.3f, 14, SCHNEEWEISS);
            return true;
        case EA::WichtPurzelt:
            stiebt(o, 10, .8f, .06f);
            sagt(e.wert > 0 ? "Einer raus!" : "Alle purzeln!", o, GELB);
            if (e.wert <= 0) wackel = std::max(wackel, .3f);
            return true;
        case EA::Schneeball:
            return true;
        case EA::Plumps:
            stiebt(o, 16, 1.3f, .09f);
            plus(FA::Ring, o, .1f, 2.6f, 22, GELB);
            ringsum(FA::Stern, o, 1.4f, 8, .45f, 40, WHITE, .09f, .11f);
            sagt(w.gesammelt < w.zuSammeln || e.wert < 0 ? "Plumps!" : "Kopfüber hinein!", o, GELB);
            return true;
        case EA::Rempler:
            plus(FA::Funke, o, .7f, 1.4f, 9, WHITE);
            stiebt(o, 4, .5f, .03f);
            return true;
        default:
            return false;
    }
}
// Im Bilderbuch und im Dorf: der Wichtelturm, eine Robbe, ein Schneehaufen
static bool lichtDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);   // licht.h
static bool rollenDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);  // rollen.h
static bool schlachtDorf(const std::string& wer, V2 p, float dreh);                                    // schlacht.h
static bool yetiDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);    // yeti.h
static bool ritterDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);  // ritter.h
static bool schneeDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (yetiDorf(wer, tut, p, dreh, zeit) || ritterDorf(wer, tut, p, dreh, zeit)) return true;
    if (lichtDorf(wer, tut, p, dreh, zeit) || rollenDorf(wer, tut, p, dreh, zeit) || schlachtDorf(wer, p, dreh))
        return true;
    if (wer == "schneehaufen" || wer == "schneemann") {
        stelle(wer == "schneemann" ? T_SCHNEEMANN : T_SCHNEEHAUFEN, p, 0, dreh, 1.08f);
        return true;
    }
    if (wer == "robbe") {
        auto& l = stelle(T_ROBBE_FREI, p, 0, dreh, 1.3f);
        l.kipp = -.12f * fabsf(sinf(zeit * 2.4f)), l.form[3] = .06f * sinf(zeit * 1.2f);
        return true;
    }
    if (wer != "wichtturm" && wer != "wicht") return false;
    if (tut == "liegt") {  // auf dem Rücken, die Füße strampeln
        auto& l = stelle(T_WICHT_FREI + int(fabsf(p.x * 3)) % 3, p, .34f, dreh, 1.12f, -1.2f);
        l.form[3] = .16f * sinf(zeit * 7 + p.x);
        return true;
    }
    const float oben = tut == "oben" ? 1.96f : 0;
    const bool kalt = tut == "zittert";
    float x = 0;
    for (int n = 0; n < (wer == "wicht" ? 1 : 3); n++) {
        x += kalt ? .015f * sinf(zeit * 40 + n) : n ? .07f * sinf(zeit * 1.9f + n * 1.4f) : 0;
        stelle(T_WICHT_FREI + n, p + V2{x, 0}, oben + n * .82f + (kalt ? 0 : .04f * fabsf(sinf(zeit * 3 + n))),
               dreh + .16f * sinf(zeit * 1.3f + n * 2), 1.12f);
    }
    return true;
}
