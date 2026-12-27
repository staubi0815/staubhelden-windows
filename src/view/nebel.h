// 8-2 „Im Nebel": Irrlichter, Knotenschlange, Laterne im Nebel, das Haus mit den Füßen. Wird nur von view.cpp eingebunden
static const char* const IRRNAME[3] = {"Blinzel", "Flirr", "Funzel"};
static const Color IRRFARBE[3] = {{126, 196, 255, 255}, {140, 236, 140, 255}, {255, 156, 208, 255}}, IRRDUNKEL[3] = {{40, 104, 190, 255}, {36, 132, 62, 255}, {196, 56, 124, 255}};
static const Color NBWEISS{226, 236, 246, 255}, KNGRUEN{120, 226, 208, 255}, NBLICHT{255, 232, 140, 255};
static std::array<std::array<float, 3>, 6> nbDicht{};  // so dicht ist eine Gasse gerade zugeweht
static std::array<float, 6> nbFrei{};                  // so weit hat sich der Nebel hinter einer gelösten Gabelung gelichtet
static std::array<float, MAX_GEGNER> nbSieht{};        // so gut ist ein Nebelgeist gerade zu sehen
static std::array<int, MAX_SPIELER> nbAllein{};
static float w_haus = 0;  // Uhr für die Zehen des Hauses
static std::string irrSpruch(const Irr& s, int k) {
    const char* x = IRRNAME[s.wen[size_t(k)]];
    switch (s.art[size_t(k)]) {
        case 0: return "Hier bei mir geht es weiter!";
        case 1: return "Bei mir geht es nicht weiter!";
        case 2: return std::string("Bei ") + x + " geht es weiter!";
        case 3: return std::string("Bei ") + x + " geht es nicht weiter!";
        default: return std::string(x) + " flunkert!";
    }
}
static void irrLage(int k, V2 p, float y, float dreh, float gr, float T, float froh = 0) {
    static const int W[3] = {T_NB_BLAU, T_NB_GRUEN, T_NB_ROSA};
    auto& l = stelle(W[k], p, y + .1f * sinf(T * .07f + k * 2) + .25f * froh * fabsf(sinf(T * .16f + k)), dreh + .2f * sinf(T * .04f + k), gr, 0, WHITE, .12f + .08f * sinf(T * .11f + k * 3));
    l.form[1] = 1 + .06f * sinf(T * .13f + k), l.form[3] = .1f * sinf(T * .09f + k * 1.7f), l.luft = true;
}
static V2 irrOrt(const Gabel& g, int k) { return {g.a - .4f, g.z[size_t(k)] - 1.1f}; }
static void irrBild(const Welt& w) {
    const float T = w.takt;
    for (size_t n = 0; n < w.irr.size() && n < w.plan.gabel.size(); n++) {
        const auto& g = w.plan.gabel[n];
        const auto& s = w.irr[n];
        if (!imBlick({(g.a + g.b) / 2, g.z[1]}, 46)) continue;
        const float auf = s.geloest ? stGlatt(std::min(1.f, float(s.geloest) / 100)) : 0;
        for (int k = 0; k < 3; k++) {
            const V2 da = irrOrt(g, k), dort{g.b + 2.2f, g.z[size_t(s.richtig)] + (float(k) - 1) * 1.7f - 1.8f}, o = da + (dort - da) * auf;
            const bool zu = !s.geloest && s.aus[size_t(k)];
            irrLage(k, o, (zu ? 1.1f : 1.75f) + 1.6f * sinf(PI * auf), 0, zu ? .8f : 1.05f, T, s.geloest ? 1.f : 0);
            leuchte(o + V2{0, .8f}, 4.6f, zu ? .4f : .8f);
        }
    }
}
// ---------- Knotenschlange ----------
static void knLeibBild(const KnLeib& l, float T, float da, Toenung t, bool fest) {
    constexpr int N = KN_PUNKTE;
    for (int k = 2; k < N - 1; k += 2) {
        const V2 a = l.spur[size_t(k - 1)], b = l.spur[size_t(std::min(k + 1, N - 1))], d = laenge(a - b) > .02f ? norm(a - b) : V2{0, 1};
        const float u = float(k) / N, r = (1.02f - .5f * u * u) * da, welle = fest ? .03f * sinf(T * .9f + k) : .1f * sinf(T * .16f - k * .5f);
        stelle(k % 8 == 4 ? T_KN_RING : T_KN_GLIED, l.spur[size_t(k)] + V2{d.z, -d.x} * welle, .4f * r, atan2f(d.x, d.z), 1.08f * r, 0, t.c, t.s);
    }
    const V2 e = l.spur[N - 1], d = norm(l.spur[N - 3] - e + V2{.001f, 0});
    stelle(T_KN_SCHWANZ, e, .3f, atan2f(d.x, d.z) + .35f * sinf(T * .2f), .95f * da, 0, t.c, t.s);
}
static void knTier(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    const auto* l = w.knLeib(i);
    const float T = w.takt + i * 9, da = g.z == GZ::Entsteht ? std::min(1.f, .3f + g.t / 45.f) : 1;
    const bool fest = knotenFest(g);
    const Toenung t = toenung(g);
    if (l) knLeibBild(*l, T, da, t, fest);
    V2 p = g.pos;
    float y = .62f, dreh = atan2f(g.blick.x, g.blick.z), kipp = 0;
    int auge = g.jagt >= 0 && !fest ? T_KN_BOESE : T_KN_WACH;
    bool maul = false;
    if (fest) {
        const float rest = float(g.dauer - g.t) / float(std::max(1, g.dauer)), zieht = rest < .25f ? 1.f : .35f;
        auto& q = stelle(T_KN_KNOTEN, g.pos, .06f * zieht * fabsf(sinf(T * .5f)), .12f * sinf(T * .3f), 1.05f, 0, t.c, t.s);
        q.form[0] = 1 + .05f * zieht * sinf(T * .7f), q.form[2] = 1 - .05f * zieht * sinf(T * .7f);
        y = 1.18f + .06f * sinf(T * .2f), dreh += .3f * sinf(T * .13f), kipp = .12f * sinf(T * .17f), auge = rest < .25f ? T_KN_BOESE : T_KN_WIRR;
    } else if (g.z == GZ::Ansage) {
        const float u = std::min(1.f, float(g.t) / std::max(1, g.dauer));
        maul = true, y = .62f + .3f * u, kipp = -.35f * u;
        if (g.t < g.dauer) p = p + g.blick * (-.45f * stGlatt(u));
        else kipp = .15f, y = .6f;
    } else if (g.z == GZ::Laeuft)
        y += .07f * sinf(T * .16f), dreh += .12f * sinf(T * .16f);
    if (g.z == GZ::Betaeubt && !fest) auge = T_KN_WIRR;
    const float gr = 1.12f * da * (g.blitz > 0 ? 1 + .1f * sinf(g.blitz * .39f) : 1);
    stelle(T_KN_KOPF, p, y, dreh, gr, kipp, t.c, t.s), stelle(auge, p, y, dreh, gr, kipp, t.c, t.s);
    if (maul) stelle(T_KN_MAUL, p, y, dreh, gr, kipp, t.c, t.s);
    else if (!fest && w.takt / 9 % 7 < 2) stelle(T_KN_ZUNGE, p + vorn(dreh) * (.86f * gr), y - .1f, dreh, gr, kipp);
}
// ---------- Nebelgeister ----------
static void nbTier(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    const float T = w.takt + i * 13, gr = (g.gross ? 1.75f : 1.12f) * (g.z == GZ::Entsteht ? std::min(1.f, g.t / 40.f) : 1), da = nbSieht[size_t(i)];
    const float dreh = atan2f(g.blick.x, g.blick.z), y = .12f + .1f * sinf(T * .07f);
    const Toenung t = toenung(g);
    if (da < .3f) {  // im Dunkeln blinzeln nur die Augen
        if (w.takt / 5 % 23 && gr > .3f) stelle(T_NB_G_AUGEN, g.pos, y, dreh, gr, 0, NBLICHT, .5f).luft = true;
        return;
    }
    const bool buh = g.z == GZ::Ansage, starr = g.z == GZ::Betaeubt;
    const float u = buh ? std::min(1.f, float(g.t) / std::max(1, g.dauer)) : 0;
    auto teil = [&](int was) {
        auto& l = stelle(was, g.pos, y + .3f * u, dreh, gr, .1f * u + (starr ? 0 : .05f * sinf(T * .09f)), t.c, t.s);
        l.form[0] = 1 + .12f * u + .03f * sinf(T * .13f), l.form[1] = 1 + .22f * u - .03f * sinf(T * .13f), l.form[3] = starr ? .05f * sinf(T * .9f) : .07f * sinf(T * .06f);
        l.durch = da < .75f ? .5f : 0, l.luft = da < .75f;
    };
    teil(g.gross ? T_NB_MUHME : T_NB_GEIST), teil(buh ? T_NB_G_BUH : starr ? T_NB_G_SCHRECK : T_NB_G_WACH);
}
static bool nbTierBild(const Welt& w, int i) {
    if (w.ge[size_t(i)].art == Art::Knoten) return knTier(w, i), true;
    if (w.ge[size_t(i)].art == Art::Nebelgeist) return nbTier(w, i), true;
    return false;
}
// ---------- Laterne ----------
static void laterneLage(V2 p, float y, float dreh, float gr, float quer) {  // y: wo der Henkel hängt
    stelle(T_NB_LATERNE, p, y, dreh, gr).form[3] = quer;
    auto& l = stelle(T_NB_GLUT, p, y, dreh, gr, 0, NBLICHT, .75f);
    l.form[3] = quer, l.luft = true;
}
static void laterneBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Laterne);
    if (platz < 0) return;
    const float T = w.takt;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, 46)) return;
    const bool an = w.nbLaeuft();
    const V2 o = an ? w.nb.ort : m + V2{0, 1};
    if (!an || w.nb.wer < 0) {
        stelle(T_MO_STUMPF, o, 0, .4f, .8f), laterneLage(o, 1.32f, .2f, 1.35f, .03f * sinf(T * .05f));
        leuchte(o, an ? w.nbGlut() + 1.6f : 5, .95f);
        return;
    }
    const auto& p = w.sp[size_t(w.nb.wer)];
    laterneLage(p.pos, 3.f + .05f * sinf(T * .15f), atan2f(p.blick.x, p.blick.z), 1.35f, .12f * sinf(T * .12f) * (p.laeuft ? 1.6f : .4f));
    const float stark = w.nb.leuchtet ? 1.4f : .95f;
    leuchte(p.pos, 3.4f, .9f);
    for (int k = 0; k < 3; k++) leuchte(p.pos + p.blick * (w.nbWeit() * (.34f + .27f * k)), 2.6f + 1.f * k, stark - .1f * k);
}
static void hausLage(V2 p, float y, float dreh, float gr, float schnauft, bool wach) {
    auto teil = [&](int was) { stelle(was, p, y, dreh, gr).form[1] = 1 + .035f * schnauft; };
    teil(T_HB_LEIB), teil(wach ? T_HB_WACH : T_HB_ZU);
    const V2 v = vorn(dreh), q{v.z, -v.x};
    for (float s : {-1.f, 1.f}) stelle(T_HB_FUSS, p + (q * (s * 1.25f) + v * 1.5f) * gr, 0, dreh + s * .3f, gr * 1.15f, wach ? 0 : -.12f * std::max(0.f, sinf(w_haus * .7f + s)));
}
static void nbBild(const Welt& w) {
    if (!w.plan.nebel) return;
    w_haus = w.takt * .03f;
    irrBild(w), laterneBild(w);
    const V2 h = w.plan.ziel + V2{5.8f, -6.2f};  // das schlafende Haus am Ende
    if (w.plan.nummer == "8-2" && imBlick(h, 40)) hausLage(h, 0, -.35f, 1.15f, sinf(w.takt * .035f), false), leuchte(h + V2{0, 3}, 6, .5f);
}
// Schwaden: große weiche Flecken, langsam unterwegs. Laufen in derselben Zeichenrunde wie die Funken
static void nbDunst(float T, float dicht) {
    constexpr float Z = 8;
    const int mx = int(floorf(kam.target.x / Z)), mz = int(floorf(kam.target.z / Z));
    for (int a = -2; a <= 2; a++)
        for (int b = -1; b <= 1; b++) {
            const float h = sinf(float((mx + a) * 37 + (mz + b) * 91)) * 43.7f, u = h - floorf(h);
            const V2 o{(float(mx + a) + .5f) * Z + 3.5f * sinf(T * .006f + u * 9), (float(mz + b) + .5f) * Z + 2 * cosf(T * .005f + u * 7)};
            steht({o.x, .9f + u, o.z}, 6.2f + 2.2f * u, 0, zuv(6), mitA(NBWEISS, dicht * (.8f + .3f * sinf(T * .01f + u * 20))));
        }
}
static void nbSchwaden(const Welt& w) {
    if (!w.plan.nebel) return;
    const float T = w.takt;
    const bool licht = w.nbLaeuft();
    nbDunst(T, licht ? .2f : w.kampfZahl >= int(w.plan.kampf.size()) ? .3f : .48f);
    for (size_t n = 0; n < w.irr.size() && n < w.plan.gabel.size() && n < nbDicht.size(); n++) {
        const auto& g = w.plan.gabel[n];
        if (!imBlick({(g.a + g.b) / 2, g.z[1]}, 40)) continue;
        for (int k = 0; k < 3; k++) {
            auto wand = [&](float x, float dicht) {
                for (int s = 0; s < 5 && dicht > .02f; s++) {
                    const float v = sinf(T * .02f + s * 2.1f + k);
                    steht({x + .5f * v + (s % 2) * .7f, .5f + .55f * float(s % 3), g.z[size_t(k)] + (float(s) - 2) * 1.05f}, 2.1f + .25f * v, 0, zuv(6), mitA(WHITE, .8f * dicht));
                }
            };
            wand(g.a + 1.6f, nbDicht[n][size_t(k)]);
            wand(g.b - 3, 1 - nbFrei[n]), wand(g.b - 6.5f, .7f * (1 - nbFrei[n]));  // wohin die Gasse führt, verrät der Nebel nicht
        }
    }
    if (!licht && spielPlatz(w, SA::Laterne) < 0) return;
    const V2 o = w.nb.ort;
    if (licht && w.nb.wer >= 0) {
        const auto& p = w.sp[size_t(w.nb.wer)];
        steht({p.pos.x, 2.5f, p.pos.z}, 1.7f + (w.nb.leuchtet ? 1.6f : .1f * sinf(T * .2f)), 0, zuv(6), mitA(NBLICHT, .55f));
    } else if (licht)
        steht({o.x, .85f, o.z}, 1.9f + .1f * sinf(T * .1f), 0, zuv(6), mitA(NBLICHT, .5f));
}
static void nbFaecher(V2 o, V2 blick, float halb, float innen, float weit, Color c, float a0, float a1, float y) {  // Lichtkegel auf dem Boden
    constexpr int S = 10;
    const float mitte = atan2f(blick.x, blick.z);
    for (int s = 0; s < S; s++) {
        const float w0 = mitte - halb + 2 * halb * s / S, w1 = mitte - halb + 2 * halb * (s + 1) / S;
        const V2 q[4] = {o + vorn(w0) * innen, o + vorn(w0) * weit, o + vorn(w1) * weit, o + vorn(w1) * innen};
        for (int e = 0; e < 4; e++) rlColor4ub(c.r, c.g, c.b, (unsigned char)(255 * (e == 0 || e == 3 ? a0 : a1))), rlTexCoord2f(6.5f / 8, .5f), rlVertex3f(q[e].x, y, q[e].z);
    }
}
static void nbBoden(const Welt& w) {
    if (!w.plan.nebel) return;
    const float T = w.takt;
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Knoten || g.z == GZ::Entsteht) continue;
        if (knotenFest(g)) kreis(g.pos, .06f, 1.7f + .08f * sinf(T * .2f), GOLDGELB, .14f, .2f + .1f * sinf(T * .2f));
        else if (g.jagt >= 0 && w.sp[size_t(g.jagt)].aktiv) kreis(w.sp[size_t(g.jagt)].pos, .055f, 1.05f + .07f * sinf(T * .25f), KNGRUEN, .12f, .12f);
    }
    if (!w.nbLaeuft()) return;
    const auto& s = w.nb;
    if (s.wer < 0) return kreis(s.ort, .05f, w.nbGlut(), NBLICHT, .12f, .16f), kreis(s.ort, .06f, 1 + .07f * sinf(T * .15f), GOLDGELB, .12f, .2f);
    const auto& p = w.sp[size_t(s.wer)];
    const float hell = s.leuchtet ? .55f * float(s.leuchtet) / 26 : 0;
    nbFaecher(p.pos, p.blick, w.nbHalb(), .7f, w.nbWeit(), NBLICHT, .42f + hell, .12f + hell * .6f, .05f);
    nbFaecher(p.pos, p.blick, w.nbHalb() * .6f, .7f, w.nbWeit() * .94f, WHITE, .22f + hell, 0, .055f);
    kreis(p.pos, .05f, 1.7f, NBLICHT, .1f, .2f);
}
static void nbTakt(const Welt& w) {
    if (!w.plan.nebel) return;
    if (w.takt < 3) nbDicht = {}, nbFrei = {}, nbSieht = {}, nbAllein = {};
    for (size_t n = 0; n < w.irr.size() && n < nbDicht.size(); n++) {
        for (int k = 0; k < 3; k++) nbDicht[n][size_t(k)] = std::clamp(nbDicht[n][size_t(k)] + (w.irr[n].aus[size_t(k)] ? .04f : -.03f), 0.f, 1.f);
        nbFrei[n] = w.takt < 8 && w.irr[n].geloest ? 1.f : std::clamp(nbFrei[n] + (w.irr[n].geloest ? .02f : -1.f), 0.f, 1.f);
    }
    if (w.nbLaeuft()) dunkel += std::clamp((w.nb.fertig ? w.plan.nacht : .92f) - dunkel, -.02f, .014f);
    for (int i = 0; i < MAX_GEGNER; i++) {
        const auto& g = w.ge[size_t(i)];
        auto& s = nbSieht[size_t(i)];
        if (!g.lebt) {
            s = 0;
            continue;
        }
        if (g.art == Art::Nebelgeist) s += std::clamp((nebelFest(g) ? 1.f : float(g.zahl) / NEBEL_FEST * .5f) - s, -.06f, .16f);
        if (g.art == Art::Knoten && knotenFest(g) && w.takt % 12 == 0) plus(FA::Stern, g.pos + V2{.9f * sinf(w.takt * .1f), .9f * cosf(w.takt * .1f)}, 2.2f, .4f, 26, WHITE, {0, .015f, 0}, zf() * 360);
        if (g.art == Art::Knoten && g.z == GZ::Laeuft && w.takt % 6 == 0 && imBlick(g.pos, 24)) plus(FA::Staub, g.pos, .1f, .5f, 24, {150, 176, 120, 255}, {0, .02f, 0}, zf() * 360);
        if (g.art == Art::Nebelgeist && s > .5f && w.takt % 7 == 0) plus(FA::Staub, g.pos + V2{(zf() - .5f) * .8f, .2f}, .2f, .5f, 34, NBWEISS, {(zf() - .5f) * .02f, .02f, 0}, zf() * 360);
    }
    for (size_t n = 0; n < w.irr.size(); n++)
        if (w.takt % 5 == 0 && imBlick({w.plan.gabel[n].a, w.plan.gabel[n].z[1]}, 26) && !w.irr[n].geloest) {
            const int k = w.takt / 5 % 3;
            plus(FA::Funke, irrOrt(w.plan.gabel[n], k) + V2{(zf() - .5f) * .7f, .1f}, 1.3f + zf(), .4f, 40, IRRFARBE[k], {0, .02f, 0});
        }
    if (const V2 h = w.plan.ziel + V2{5.8f, -6.2f}; w.plan.nummer == "8-2" && w.takt % 105 == 60 && imBlick(h, 26)) sagtEinmal(w.takt / 105 % 2 ? "Schnaaarch …" : "Püüüh …", h + V2{-1.6f, 3}, NBWEISS);
}
static void nbKamera(const Welt& w, V2& ziel, float& weit) {
    if (w.nbLaeuft()) ziel = w.feldMitte() + V2{0, .7f}, weit = std::max(weit, 31.f);
    if (const int n = w.irrVor(); n >= 0 && !w.irr[size_t(n)].geloest) {  // alle drei Gassen und ihre Lichter auf einen Blick
        const auto& g = w.plan.gabel[size_t(n)];
        float vorn = -1e9f;
        for (auto& p : w.sp)
            if (p.aktiv) vorn = std::max(vorn, p.pos.x);
        const float u = stGlatt(std::clamp((vorn - g.a + 10) / 4, 0.f, 1.f)) * (1 - stGlatt(std::clamp((vorn - g.a - 6) / 5, 0.f, 1.f)));
        ziel = ziel + (V2{std::max(ziel.x, g.a - 1.5f), g.z[1] + 1.2f} - ziel) * u, weit = std::max(weit, 27 + 7 * u);
    }
}
// ---------- Zeichen und Tasten ----------
static Vector2 nbUeber(const Welt& w, int i, float hoch = 2.7f) {
    const auto& p = w.sp[size_t(i)];
    const Vector2 m = bildOrt({p.pos.x, hoch, p.pos.z}, kam);
    return {std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 20, 190.f, 560.f)};
}
static void irrBlasen(const Welt& w) {  // jedes Licht sagt seinen Satz, darüber sein Name in seiner Farbe
    const int n = w.irrVor();
    if (n < 0) return;
    const auto& g = w.plan.gabel[size_t(n)];
    const auto& s = w.irr[size_t(n)];
    bool vorne = false;  // tief in der Gasse stören die Blasen nur
    for (auto& p : w.sp) vorne |= p.aktiv && p.pos.x < g.a + 7 && p.pos.x > g.a - 11;
    if (!vorne || !s.nah) return;
    bool schild = false;  // am Schild steht dasselbe schon an dieser Stelle
    for (auto& d : w.dinge)
        for (auto& p : w.sp) schild |= d.art == DA::Schild && p.aktiv && laenge(p.pos - d.pos) < 5.5f;
    if (!schild) viewText("Genau eins sagt die Wahrheit!", 640, 66, 34, GOLDGELB, 1);
    if (s.versuch && w.takt - s.seit < 200) viewText(w.stufe >= Stufe::Schwer ? "Falsch! Hört ihnen noch einmal zu" : "Falsch! Hier geht es nicht weiter", 640, 104, 27, {255, 176, 150, 255}, 1);
    float unten = 0;
    for (int k = 0; k < 3; k++) {
        const V2 o = irrOrt(g, k);
        const float da = std::clamp((float(s.t) - 12 - k * 26) / 16, 0.f, 1.f);
        if (da <= 0) continue;
        const bool zu = s.aus[size_t(k)];
        const std::string t = irrSpruch(s, k);
        const float b = std::max(MeasureTextEx(schrift, t.c_str(), 28, 0).x, MeasureTextEx(schrift, IRRNAME[k], 26, 0).x) + 44, h = 74;
        Vector2 m = bildOrt({o.x, 2.4f, o.z}, kam);
        m.x = std::clamp(m.x + 46, 20.f, 1260 - b), m.y = std::clamp(m.y - h * .5f, std::max(140.f, unten + 8), 560.f - (2 - k) * (h + 8));
        unten = m.y + h;
        const float al = da * (zu ? .5f : 1);
        DrawTriangle({m.x + 6, m.y + 24}, {m.x - 26, m.y + 42}, {m.x + 6, m.y + 52}, mitA(IRRDUNKEL[k], al));
        DrawRectangleRounded({m.x - 4, m.y - 4, b + 8, h + 8}, .4f, 8, mitA(IRRDUNKEL[k], al));
        DrawRectangleRounded({m.x, m.y, b, h}, .4f, 8, mitA({255, 250, 236, 255}, al));
        DrawTextEx(schrift, IRRNAME[k], {m.x + 20, m.y + 6}, 26, 0, mitA(IRRDUNKEL[k], al));
        DrawTextEx(schrift, t.c_str(), {m.x + 20, m.y + 35}, 28, 0, mitA({72, 46, 40, 255}, al));
        if (zu) DrawLineEx({m.x + 14, m.y + h - 14}, {m.x + b - 14, m.y + 14}, 5, mitA({220, 80, 70, 255}, .8f));
    }
}
static void nbAuge(float x, float y, float T) {  // über dem, den sie jagt
    const float zu = fmodf(T, 150) < 8 ? .15f : 1;
    DrawEllipse(int(x), int(y), 25, 17 * zu + 3, {24, 70, 72, 255}), DrawEllipse(int(x), int(y), 21, 14 * zu + 1, {255, 246, 190, 255});
    if (zu > .5f) DrawEllipse(int(x + 5 * sinf(T * .07f)), int(y), 5, 12, {24, 70, 72, 255});
}
static void nbTasten(const Welt& w) {
    const float T = w.takt;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.z == SZ::Blase) continue;
        const bool mensch = !p.computer && viewArt[i], quer = viewArt[i] == 2;
        const Vector2 o = nbUeber(w, i);
        const Gegner* jagt = nullptr;
        const Gegner* fest = nullptr;
        for (auto& g : w.ge) {
            if (!g.lebt || g.art != Art::Knoten || g.z == GZ::Entsteht) continue;
            if (knotenFest(g)) {
                if (laenge(g.pos - p.pos) < 5) fest = &g;
            } else if (g.jagt == i)
                jagt = &g;
        }
        if (jagt) nbAuge(o.x, o.y - 44, T);
        if (!mensch || p.z != SZ::Frei) continue;
        if (jagt) viewText("Lauf im Kreis!", o.x, o.y - 100 + 3 * sinf(T * .2f), 28, KNGRUEN, 1);
        else if (fest) viewText("Verknotet! Hau auf den Kopf!", o.x, o.y + 4 * sinf(T * .2f), 28, GOLDGELB, 1);
        if (!w.nbLaeuft() || w.wellenPause > 0 || w.nb.fertig) continue;
        const auto& s = w.nb;
        if (s.wer != i) {
            const bool frei = s.wer < 0 || w.sp[size_t(s.wer)].computer || w.nbTraeumt();
            if (frei && laenge(p.pos - s.ort) <= NB_NIMMT) tastenRing(o, 0, quer, s.wer < 0 ? "Laterne nehmen" : "Gib her!", w.takt, false, 0);
            continue;
        }
        int im = 0;
        for (auto& g : w.ge) im += g.lebt && g.art == Art::Nebelgeist && nebelFest(g) && g.z != GZ::Betaeubt;
        const Vector2 u = nbUeber(w, i, 3.4f);
        if (nbAllein[size_t(i)] > 60 && w.nbMunter() < 2) viewText("Stell sie mit Y ab und hau im Licht!", u.x, u.y, 28, GOLDGELB, 1);
        else if (!s.blitz && im > 0) tastenRing(u, 0, quer, "Blitz!", w.takt, false, 1);
        else if (s.blitz) DrawRing(u, 15, 22, 0, 360, 30, {40, 30, 62, 200}), DrawRing(u, 15, 22, -90, -90 + 360 * (1 - float(s.blitz) / float(std::max(1, w.nbBereit()))), 30, NBLICHT);
    }
}
static void nbZeichen(const Welt& w) {
    if (!w.plan.nebel || w.wahlZeit || w.gewonnen) return;
    for (int i = 0; i < MAX_SPIELER; i++) nbAllein[size_t(i)] = w.nbTraegt() == i ? nbAllein[size_t(i)] + 1 : 0;
    if (w.kampf < 0) irrBlasen(w);
    nbTasten(w);
    if (w.wellenPause > 0 || (bannerZeit > 0 && bannerOben) || !w.nbLaeuft() || w.nb.fertig) return;
    const auto& s = w.nb;
    int da = 0;
    for (auto& g : w.ge) da += g.lebt && g.art == Art::Nebelgeist && !g.gross;
    viewText(TextFormat("Runde %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
    if (s.muhme >= 0 && w.ge[size_t(s.muhme)].lebt && w.ge[size_t(s.muhme)].gross) {
        const auto& g = w.ge[size_t(s.muhme)];
        viewText("Nebelmuhme", 150, 48, 24, WHITE, 1), kuStand(std::clamp(float(g.leben) / float(std::max(1, g.maxLeben)), 0.f, 1.f), {206, 170, 255, 255}, 150, 82, 200);
    } else if (s.muhme >= 0) {
        viewText(TextFormat("Noch %d Kleine", da), 150, 48, 24, WHITE, 1);
    } else {
        const int weg = std::max(0, s.da - da);
        viewText(TextFormat("Geister %d von %d", std::min(weg, s.soll), s.soll), 150, 48, 24, WHITE, 1), kuStand(std::clamp(float(weg) / float(std::max(1, s.soll)), 0.f, 1.f), NBLICHT, 150, 82, 200);
    }
}
static bool nbZeile(const Welt& w) {
    if (w.spiel.art != SA::Laterne) return false;
    const auto& s = w.nb;
    const bool viele = w.spielerzahl() > 1, muhme = s.muhme >= 0 && w.ge[size_t(s.muhme)].lebt && w.ge[size_t(s.muhme)].gross;
    viewText(s.fertig              ? "Der Nebel wird ganz hell!"
             : w.wellenPause > 0   ? "Laterne im Nebel"
             : s.wer < 0           ? (viele ? "Einer nimmt die Laterne!" : "Nimm die Laterne!")
             : w.spiel.runde == 1  ? (viele ? "Nur im Licht könnt ihr sie treffen!" : "Nur im Licht kannst du sie treffen!")
             : w.spiel.runde == 2  ? "Sie kommen von zwei Seiten!"
             : s.muhme >= 0 && !muhme ? "Fast geschafft! Noch die Kleinen!"
             : s.stand             ? "Husch! Wo ist sie jetzt?"
             : viele               ? "Die Nebelmuhme! Leuchtet sie an!"
                                   : "Die Nebelmuhme! Leuchte sie an!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool nbDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    for (int k = 0; k < 3; k++)
        if (wer == std::array{"blinzel", "flirr", "funzel"}[size_t(k)]) return irrLage(k, p, 1.1f, dreh, .95f, zeit * 60, tut == "wippt" || tut == "jubelt" ? .5f : 0), true;
    if (wer == "haus") return w_haus = zeit * 1.8f, hausLage(p, 0, dreh, 1, sinf(zeit * 2.1f), tut != "steht" && tut != "schlaeft"), true;
    if (wer == "nebelgeist") return stelle(T_NB_GEIST, p, .12f + .1f * sinf(zeit * 3), dreh, 1), stelle(T_NB_G_WACH, p, .12f + .1f * sinf(zeit * 3), dreh, 1), true;
    if (wer == "muhme") return stelle(T_NB_MUHME, p, .1f, dreh, 1.7f), stelle(T_NB_G_WACH, p, .1f, dreh, 1.7f), true;
    return false;
}
static bool nbEreignis(const Welt& w, const Ereignis& e) {
    if (!w.plan.nebel) return false;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto puff = [&](V2 q, int n, float gr) { ringsum(FA::Staub, q, .6f, n, gr, 40, NBWEISS, .07f, .03f); };
    switch (e.art) {
        case EA::IrrNah: return true;
        case EA::IrrFalsch: puff(o, 14, 1.1f), plus(FA::Ring, o, .1f, 2.4f, 26, NBWEISS), sagtEinmal("Hihihi! Falsch!", o, IRRFARBE[std::min(i, 2)]); return true;
        case EA::IrrRichtig: {
            for (int k = 0; k < 3; k++) ringsum(FA::Funke, o + V2{0, (float(k) - 1) * 1.6f}, 1.2f, 10, .5f, 44, IRRFARBE[k], .09f, .1f);
            ringsum(FA::Stern, o, 1.2f, 10, .5f, 40, GOLDGELB, .1f, .1f), melden(e.nach.z > 0 ? "Hier geht es weiter!" : "Richtig, beim ersten Mal!", GOLDGELB, 120);
            return true;
        }
        case EA::KnJagt: sagtEinmal("Dich krieg ich!", w.ge[size_t(std::clamp(int(e.nach.x), 0, MAX_GEGNER - 1))].pos, KNGRUEN); return true;
        case EA::KnZischt: sagtEinmal("Zsssss!", o, KNGRUEN); return true;
        case EA::KnBeisst: ringsum(FA::Staub, o, .2f, 6, .5f, 20, NBWEISS, .06f, .03f); return true;
        case EA::KnKnoten:
            ringsum(FA::Stern, o, 1.2f, 12, .5f, 40, GOLDGELB, .1f, .08f), plus(FA::Ring, o, .1f, 2.6f, 22, GOLDGELB), sagtEinmal("Verknotet!", o, GOLDGELB), wackel = std::max(wackel, .15f);
            return true;
        case EA::KnLos: ringsum(FA::Staub, o, .3f, 10, .6f, 26, {150, 176, 120, 255}, .09f, .05f), sagtEinmal("Plopp! Entknotet!", o, {255, 200, 150, 255}); return true;
        case EA::NbRunde:
            if (e.wert > 1.5f) melden(e.wert < 2.5f ? "Zweite Runde: von zwei Seiten!" : w.rundeNr() < w.teile() ? "Die Nebelmuhme kommt!" : "Letzte Runde: die Nebelmuhme!", GOLDGELB, 110);
            return true;
        case EA::NbKommt:
            if (e.wert > .5f) sagtEinmal("Huuuh, huuuh …", o, {206, 170, 255, 255});
            return true;
        case EA::NbDa: plus(FA::Ring, o, .1f, 1.4f, 14, NBLICHT), puff(o, 5, .5f); return true;
        case EA::NbHat: ringsum(FA::Funke, o, 2.6f, 10, .45f, 30, NBLICHT, .07f, .05f), sagtEinmal("Ich leuchte!", o, SPF[i]); return true;
        case EA::NbAb: plus(FA::Ring, o, .1f, 1.5f, 16, NBLICHT); return true;
        case EA::NbBlitz: {
            const auto& p = w.sp[size_t(i)];
            for (int k = 1; k < 5; k++) plus(FA::Funke, o + p.blick * (w.nbWeit() * .22f * k), 1.1f, 1.6f + .5f * k, 16, {255, 250, 210, 255});
            sagtEinmal(e.nach.x > .5f ? "BLITZ!" : "Daneben!", o + p.blick * 2.f, NBLICHT), wackel = std::max(wackel, .08f);
            return true;
        }
        case EA::NbLeer: plus(FA::Funke, o + w.sp[size_t(i)].blick * .6f, 2.4f, .5f, 9, {200, 200, 190, 255}); return true;
        case EA::NbHolt: sagtEinmal("Huuu …", o, NBWEISS); return true;
        case EA::NbBuh: plus(FA::Ring, o, .1f, 2.6f, 18, {206, 190, 255, 255}), puff(o, 10, .8f), sagtEinmal("BUH!", o, {206, 190, 255, 255}); return true;
        case EA::NbHusch: puff(o, 16, 1.2f), sagtEinmal("Husch!", o, {206, 170, 255, 255}); return true;
        case EA::NbFertig:
            for (int k = -2; k < 3; k++) ringsum(FA::Funke, o + V2{k * 4.f, 1}, 1.2f, 10, .6f, 50, NBLICHT, .08f, .13f);
            melden("Alle erwischt! Der Nebel lacht mit.", GOLDGELB, 140);
            return true;
        default: return false;
    }
}
