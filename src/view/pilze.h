// 9-2 „Der Pilzgarten": Leuchtpilze, Riesenpilz, Tropfsteinschnecke und Glühkinder. Regeln in src/sim/pilze.cpp und src/sim/gluehkinder.cpp. Nur für view.cpp, vor hoehle.h
static const Color PGFARBE[4] = {{96, 236, 240, 255}, {255, 150, 206, 255}, {255, 206, 110, 255}, {186, 162, 255, 255}}, PGSCHLEIM{196, 240, 226, 255}, PGMOOS{140, 214, 134, 255}, PGWEISS{222, 214, 255, 255};
static std::array<float, 64> pgHub{}, pgZug{};  // je Pilz: so tief ist der Hut gerade gedrückt, und wie schnell er federt
static std::array<float, 8> pgSteg{};
static float pgBlende = 0;
static bool pgDrin = false;
static float pgHell = 0;  // Onkel Schirm leuchtet: 0 schläft, 1 wach
constexpr float PG_DECK = .52f, PG_RIESE = 1.0f, SN_STEHT = 1.12f;
static bool gkInnen(const Welt& w) { return pgDrin && w.plan.pilze && spielPlatz(w, SA::Gluehkinder) >= 0; }
static bool vonVorn(const Welt& w) { return buInnen(w) || gkInnen(w); }
static bool gkKamera(const Welt& w) {
    if (!gkInnen(w)) return false;
    const V2 m = w.plan.kampf[size_t(spielPlatz(w, SA::Gluehkinder))].f.mitte();
    const float s = wackel * .06f * viewWackeln;
    kMitte = m, kWeit = 27;
    kam.up = {0, 1, 0}, kam.target = {m.x + sinf(wackel * 40) * s, 5.0f + cosf(wackel * 33) * s, m.z}, kam.position = {m.x, 6.2f, m.z + 26.4f};
    return true;
}
static const char* gkPose(const Welt& w, int i) {
    if (!gkInnen(w)) return nullptr;
    return w.stube.fertig ? "Cheer" : w.stube.platt[size_t(i)] ? "Sit_Floor_Idle" : nullptr;
}
static float pgDeck(const Welt& w, int i) {  // die Hüte ragen etwas aus dem Boden
    if (!w.plan.pilze || vonVorn(w)) return 0;
    const V2 p = w.sp[size_t(i)].pos;
    auto rand = [&](V2 m, float r) { return stGlatt(std::clamp((r + .3f - laenge(p - m)) / .5f, 0.f, 1.f)); };
    for (size_t k = 0; k < w.plan.blatt.size(); k++)
        if (const auto& b = w.plan.blatt[k]; b.pilz)
            if (const float d = rand(b.pos, b.r); d > 0) return PG_DECK * d;
    for (auto& q : w.plan.zwei)
        if (q.art == 6)
            if (const float d = rand(q.griff[0], RP_R); d > 0) return PG_RIESE * d;
    return 0;
}
static void pgPilze(const Welt& w) {
    for (size_t k = 0; k < w.plan.blatt.size() && k < pgHub.size(); k++) {
        const auto& b = w.plan.blatt[k];
        if (!b.pilz || !imBlick(b.pos, 34)) continue;
        const float h = pgHub[k], g = b.r * 1.06f;
        stelle(T_PG_STIEL, b.pos, -.12f, float(k) * 1.3f, g * .95f);
        auto& l = stelle(T_PG_HUT1 + int(k % 4), b.pos, .05f - .12f * h, float(k) * 1.7f, g, 0, PGFARBE[k % 4], .1f + .05f * sinf(w.takt * .05f + k));
        l.form[1] = .92f - .42f * h, l.form[0] = l.form[2] = 1 + .13f * h;
        leuchte(b.pos, 3.3f, .5f + .25f * std::fabs(h));
    }
}
static float pgPresst(int t) {  // so weit drückt die Landung den Riesenhut ein
    const int f = t % RP_TAKT;
    return f < 9 ? 1 - float(f) / 9 : f < 26 ? -.35f * sinf(float(f - 9) / 17 * PI) : f > RP_TAKT - 4 ? float(f - RP_TAKT + 4) / 4 : 0;
}
static void pgRiese(const Welt& w) {
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size() && k < pgSteg.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (q.art != 6 || !imBlick(q.ort, 42)) continue;
        bool drauf = false;
        for (auto& p : w.sp) drauf |= p.aktiv && laenge(p.pos - q.griff[0]) < RP_R;
        const float h = z.offen ? .5f * sinf(std::min(z.t, 40) * .5f) * std::max(0.f, 1 - z.t / 40.f) : drauf ? pgPresst(z.t) : .12f * pgPresst(z.t);
        stelle(T_PG_RIESENSTIEL, q.griff[0], -.75f - .12f * h, 0, 1);
        auto& l = stelle(T_PG_RIESENHUT, q.griff[0], .32f - .22f * h, .3f, .97f);
        l.form[1] = 1 - .35f * h, l.form[0] = l.form[2] = 1 + .06f * h;
        leuchte(q.griff[0], 5, .6f);
        for (auto& f : w.plan.boden) {  // danach wachsen Pilze über die Schlucht, falls jemand zurück will
            if (f.nachZwei != int(k) || pgSteg[k] < .01f) continue;
            const int n = std::max(2, int((f.b.x - f.a.x) / 1.9f + .5f));
            const float lang = (f.b.x - f.a.x) / float(n);
            for (int s = 0; s < n * 2; s++) {
                const float u = stGlatt(std::clamp(pgSteg[k] * float(n + 3) / 3 - float(s / 2) / 3, 0.f, 1.f));
                if (u <= 0) continue;
                const V2 o{f.a.x + (float(s / 2) + .5f + (s % 2 ? .18f : -.18f)) * lang, f.mitte().z + (s % 2 ? .95f : -.95f)};
                stelle(T_PG_STEG, o, -.24f - 1.5f * (1 - u), float(s) * 1.1f, 1.32f * (.4f + .6f * u));
            }
        }
    }
}
static void pgSchnecke(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    if (g.z == GZ::Entsteht || g.zahl == 0) return;  // oben an der Decke, man sieht nur den Schatten
    const float T = w.takt + i * 13, dreh = atan2f(g.blick.x, g.blick.z), mal = 1.12f;
    const Toenung t = toenung(g);
    float y = SN_STEHT, streckt = 1;
    if (g.zahl == 1) {
        const int noch = g.dauer - g.frist;
        if (noch > 13) return;
        y = SN_STEHT + 11.f * float(noch) / 13, streckt = 1.12f;
    }
    if (g.zahl == 2 && g.frist < 14) streckt = 1 - .28f * sinf(g.frist / 14.f * PI);
    if (g.zahl == 3) {
        const float u = std::clamp(float(g.frist) / 50, 0.f, 1.f);
        y = SN_STEHT + (u < .3f ? .12f * sinf(T * 1.4f) : 12 * (u - .3f) * (u - .3f) / .49f), streckt = u < .3f ? 1.1f : 1.2f;
    }
    const float bald = g.zahl == 2 ? std::clamp((float(g.frist) - 120) / 60, 0.f, 1.f) : 0, zappelt = g.zahl == 2 ? .1f + .1f * bald : 0;
    auto& h = stelle(T_PG_SN_HAUS, g.pos, y, dreh, mal, .05f * zappelt * sinf(T * .3f), t.c, t.s);
    h.form[1] = streckt, h.form[3] = .4f * zappelt * sinf(T * .5f);
    const float kipp = zappelt * sinf(T * .37f), quer = zappelt * 1.6f * sinf(T * .29f);
    for (int was : {int(T_PG_SN_LEIB), int(g.zahl == 2 && !bald ? T_PG_SN_WIRR : T_PG_SN_WACH)}) {
        auto& l = stelle(was, g.pos, y + .02f, dreh, mal, kipp, t.c, t.s);
        l.form[1] = streckt * (1 + .06f * sinf(T * .4f) * (g.zahl == 2)), l.form[3] = quer;
    }
}
static bool pgTierBild(const Welt& w, int i) { return w.ge[size_t(i)].art == Art::Schnecke ? pgSchnecke(w, i), true : false; }
// ---------- Glühkinder ----------
static void gkFigur(int was, V2 p, float y, float dreh, float gr, float kipp, float quer, float glanz) {
    stelle(was, p, y, dreh, gr, kipp, {255, 236, 170, 255}, glanz).form[3] = quer;
}
static Vector3 gkSchlaf(int k, int viele) {  // hier sitzen die Kinder später: auf Onkel Schirms Hut
    const bool eng = viele > 13;  // bis zu 23 Kinder: drei Reihen
    const int r0 = eng ? 9 : 7, r1 = r0 + (eng ? 8 : 6), reihe = k < r0 ? 0 : k < r1 ? 1 : 2, ab = reihe == 0 ? 0 : reihe == 1 ? r0 : r1;
    const int n = std::max(1, std::min(viele, reihe == 0 ? r0 : reihe == 1 ? r1 : 23) - ab);
    const float u = n < 2 ? 0 : std::min(1.f, float(k - ab) / float(n - 1)) * 2 - 1, breit = reihe == 0 ? 2.75f : reihe == 1 ? (eng ? 2.2f : 1.7f) : 1.4f;
    return {11.5f + u * breit, 6.3f + .65f * float(reihe) - (reihe ? .55f : 1.0f) * u * u, 1.0f - .6f * float(reihe)};
}
static void gkBild(const Welt& w) {
    const auto& s = w.stube;
    const float T = w.takt;
    const V2 m = w.plan.kampf[size_t(spielPlatz(w, SA::Gluehkinder))].f.mitte();
    for (int y = 0; y < 11; y++)  // Höhlenwand
        for (int x = -1; x < 2; x += 2) stelle(T_BU_HINTEN, m + V2{x * 10.f, -4.5f}, -1 + y * 1.5f, 0, 1).form[0] = (x + y) % 2 ? 1.f : -1.f;
    static constexpr float KUL[7][4] = {{-6.6f, -3.6f, 1.5f, 0}, {-2.6f, -4.2f, 1.9f, 1}, {1.7f, -3.8f, 1.35f, 0}, {5.4f, -4.3f, 1.8f, 1}, {-9.2f, -4.4f, 1.2f, 1}, {8.0f, -3.5f, 1.0f, 0}, {-.4f, -3.0f, .8f, 1}};
    for (auto& k : KUL) stelle(k[3] > 0 ? T_PG_GROSS2 : T_PG_GROSS1, m + V2{k[0], k[1]}, -.1f, k[0], k[2], 0, {70, 60, 120, 255}, .3f);
    for (int k = 0; k < 19; k++) stelle(T_BU_RAND, m + V2{(k - 9) * 1.62f, .1f}, -1.0f, 0, 1.05f).form[3] = float((k * 5) % 16) * .39f;
    for (int k = 0; k < 13; k++) stelle(T_PG_MOOS, m + V2{(k - 6) * 1.75f, .2f + .25f * float(k % 2)}, -.13f, float(k), 1.1f + .1f * (k % 3));
    stelle(T_PG_KINDERHAUS, m + V2{-12.9f, -.6f}, 0, 0, 1);
    const float wach = s.fertig ? std::min(1.f, s.fertig / 30.f) : 0;
    const float atmet = 1 + .012f * sinf(T * .045f);
    for (int was : {int(T_PG_SCHIRM), int(wach > .5f ? T_PG_SCH_AUF : T_PG_SCH_ZU)}) stelle(was, m + V2{11.5f, -1.3f}, 0, -.25f, 1.25f, 0, {255, 240, 170, 255}, .3f * pgHell).form[1] = atmet;
    stelle(T_PG_BETT, m + V2{GK_BETT - .5f, 1.3f}, 0, 0, .95f);
    for (size_t k = 0; k < s.kind.size(); k++) {
        const auto& q = s.kind[k];
        if (q.z == GK_WARTET) continue;
        const float gr = q.dick ? 1.35f : 1.12f, glanz = .16f + .05f * sinf(T * .1f + k);
        const V2 o = m + V2{q.x, .5f};
        if (q.z == GK_FLIEGT) {
            const float u = float(q.t) / float(std::max(1, q.dauer)), dr = q.hops ? 6.28f * stGlatt(std::clamp((u - .15f) / .6f, 0.f, 1.f)) * (q.nach > q.von ? -1.f : 1.f) : .25f * sinf(T * .2f);  // ein Purzelbaum in der Luft
            // gedreht wird um die Mitte, nicht um die Füße
            const float mi = .5f * gr;
            gkFigur(q.dick ? T_PG_DICK : T_PG_KINDFLIEGT, o + V2{mi * sinf(dr), 0}, q.y + .15f + mi * (1 - cosf(dr)), .15f * sinf(T * .1f + k), gr, 0, dr, glanz);
        } else if (q.z == GK_MOOS) {
            const float u = float(q.t) / 46;
            stelle(q.dick ? T_PG_DICK : T_PG_KIND, o, .22f, u > .6f ? -PI / 2 : .3f * sinf(T * .5f), gr, 0, {255, 236, 170, 255}, glanz).form[1] = 1 - .3f * std::max(0.f, 1 - u * 4);
        } else {  // erst ins Bett, dann als Lichtlein auf den Hut
            const Vector3 ziel = gkSchlaf(int(k), int(s.kind.size()));
            const float u = stGlatt(std::clamp(float(q.t - 34) / 34, 0.f, 1.f)), bogen = 2.2f * sinf(PI * u);
            const V2 p = m + V2{GK_BETT - .5f + (ziel.x - GK_BETT + .5f) * u, 1.4f + (ziel.z - 1.4f) * u};
            const float klein = gr * (1 - .28f * u);
            stelle(q.dick ? T_PG_DICK : T_PG_KINDSCHLAF, p, .5f + (ziel.y - .5f) * u + bogen + .02f * sinf(T * .06f + k), .1f * sinf(k * 2.f), klein, 0, {255, 240, 170, 255}, .2f + .25f * u).form[1] = 1 + .03f * sinf(T * .07f + k);
        }
    }
    for (int i = 0; i < MAX_SPIELER; i++) {  // die Hüte
        if (!w.sp[size_t(i)].aktiv) continue;
        const float f = float(s.freut[size_t(i)]) / 16, x = s.x[size_t(i)];
        if (s.platt[size_t(i)]) {
            stelle(T_PG_HUTPLATT, m + V2{x, .1f}, 1.25f, 0, 1.05f, 0, SPF[i], .5f).form[3] = .12f * sinf(T * .4f);
            continue;
        }
        auto& l = stelle(T_PG_TRAGHUT, m + V2{x, .1f}, GK_HUT - .1f - .3f * sinf(f * PI) * (f > 0), 0, 1.12f, 0, SPF[i], .45f);
        l.form[1] = 1 - .3f * sinf(f * PI), l.form[3] = -.09f * float(s.richtung[size_t(i)]);
    }
}
static void gkAussen(const Welt& w) {  // davor und danach steht Onkel Schirm am Rand des Platzes
    const int k = spielPlatz(w, SA::Gluehkinder);
    if (k < 0 || !imBlick(w.plan.kampf[size_t(k)].f.mitte(), 40)) return;
    const V2 m = w.plan.kampf[size_t(k)].f.mitte();
    const bool wach = w.kampfZahl > k;
    const float T = w.takt;
    for (int was : {int(T_PG_SCHIRM), int(wach ? T_PG_SCH_AUF : T_PG_SCH_ZU)}) stelle(was, m + V2{8, -10.2f}, 0, -.2f, 1, 0, {255, 240, 170, 255}, wach ? .28f : 0).form[1] = 1 + .012f * sinf(T * .045f);
    if (wach) leuchte(m + V2{8, -7}, 11, 1);
    for (int q = 0; q < 5; q++) {
        const V2 o = m + V2{wach ? 3.6f + q * 2.2f : -7 + q * 3.1f, wach ? -7.6f + .3f * (q % 2) : -4.4f - 1.1f * (q % 2)};
        stelle(q == 4 ? T_PG_DICK : T_PG_KIND, o, .22f * std::fabs(sinf(T * .09f + q * 1.4f)), .3f * sinf(T * .03f + q), 1.05f, 0, {255, 236, 170, 255}, .14f);
        if (q % 2 == 0) leuchte(o, 2.4f, .4f);
    }
}
static void pgGleis(V2 p) {
    stelle(T_LOCH, p + V2{-17.6f, 0}, .02f, 0, 2.3f, 0, {150, 140, 190, 255});  // hier verschwinden sie
    for (int k = -8; k < 14; k++) stelle(T_LR_GLEIS, p + V2{k * 2.f, 0}, .2f, 0, 1);
}
static void pgBild(const Welt& w) {
    if (!w.plan.pilze) return;
    if (gkInnen(w)) return gkBild(w);
    pgPilze(w), pgRiese(w), gkAussen(w);
    if (spielPlatz(w, SA::Gluehkinder) >= 0 && imBlick(w.plan.ziel, 44)) pgGleis(w.plan.ziel + V2{0, -4.6f});  // sie führen in die Grube, Level 9-3
}
static void pgBoden(const Welt& w) {
    if (!w.plan.pilze || vonVorn(w)) return;
    const float T = w.takt;
    for (size_t k = 0; k < w.plan.blatt.size() && k < pgHub.size(); k++)
        if (const auto& b = w.plan.blatt[k]; b.pilz && imBlick(b.pos, 30)) kreis(b.pos, .03f, b.r * 1.25f + .05f * sinf(T * .06f + k), PGFARBE[k % 4], .1f, .1f);
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++) {  // ein Ring läuft auf den Riesenpilz zu: Ist er da, wird gelandet
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (q.art != 6 || z.offen || !imBlick(q.ort, 36)) continue;
        const int f = z.t % RP_TAKT, fen = w.riesenFenster();
        const bool gleich = f >= RP_TAKT - fen || f <= fen;
        const float u = 1 - float(f) / RP_TAKT;
        kreis(q.griff[0], .05f, 3.25f, gleich ? MOGRUEN : GOLDGELB, .16f, gleich ? .3f : .08f);
        kreis(q.griff[0], .06f, 3.25f + 2.2f * u, gleich ? MOGRUEN : GOLDGELB, .1f, 0);
    }
    for (int i = 0; i < MAX_GEGNER; i++) {
        const auto& g = w.ge[size_t(i)];
        if (!g.lebt || g.art != Art::Schnecke || !imBlick(g.pos, 34)) continue;
        const float neu = g.z == GZ::Entsteht ? std::min(1.f, g.t / 40.f) : 1, voll = g.zahl == 1 ? std::min(1.f, float(g.frist) / std::max(1, g.dauer)) : 0;
        const Color s{34, 20, 58, 255};
        if (g.zahl == 0) kreis(g.pos, .045f, .85f * neu + .05f * sinf(T * .1f + i), s, .16f, .42f * neu);
        if (g.zahl == 1) kreis(g.pos, .05f, .85f + (SN_R - .85f) * voll, s, .2f, .5f + .25f * voll);
        if (g.zahl == 2) kreis(g.pos, .045f, .9f, s, .1f, .3f), kreis(g.pos, .06f, 1.25f + .08f * sinf(T * .2f), GOLDGELB, .07f, .06f);
    }
}
static void pgTakt(const Welt& w) {
    if (!w.plan.pilze) return void(pgDrin = false);
    if (w.takt < 3) pgHub = {}, pgZug = {}, pgBlende = 0, pgDrin = false, pgHell = 0, pgSteg = {};
    for (size_t k = 0; k < w.plan.blatt.size() && k < pgHub.size(); k++) {
        pgZug[k] = (pgZug[k] - pgHub[k] * .22f) * .86f, pgHub[k] = std::clamp(pgHub[k] + pgZug[k], -.7f, 1.1f);
        if (const auto& b = w.plan.blatt[k]; b.pilz && (w.takt + int(k) * 7) % 26 == 0 && imBlick(b.pos, 24)) plus(FA::Funke, b.pos + V2{(zf() - .5f) * 1.6f, (zf() - .5f) * 1.2f}, .5f, .22f, 60, PGFARBE[k % 4], {0, .014f, 0});  // Sporen steigen auf
    }
    for (size_t k = 0; k < w.zwei.size() && k < pgSteg.size(); k++)
        if (w.plan.zwei[k].art == 6) {
            pgSteg[k] = w.takt < 8 ? float(w.zwei[k].offen) : std::clamp(pgSteg[k] + (w.zwei[k].offen ? .009f : -.05f), 0.f, 1.f);
            if (w.zwei[k].wurm && !w.zwei[k].offen && w.takt % 4 == 0) plus(FA::Funke, w.plan.zwei[k].griff[0] + V2{1.3f * sinf(w.takt * .1f), .9f * cosf(w.takt * .1f)}, 1.6f + w.riesenHoch(int(k)), .55f, 20, {220, 255, 140, 255});
        }
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Schnecke || !imBlick(g.pos, 26)) continue;
        if (g.zahl < 2 && (w.takt + int(g.pos.x * 7)) % 17 == 0) plus(FA::Funke, g.pos + V2{(zf() - .5f) * .7f, (zf() - .5f) * .5f}, 4.2f, .3f, 22, PGSCHLEIM, {0, -.19f, 0});  // Tropf
        if (g.zahl == 2 && w.takt % 12 == 0) plus(FA::Stern, g.pos + V2{(zf() - .5f) * 1.2f, 0}, 2.2f, .26f, 24, GOLDGELB, {0, .02f, 0});
    }
    const int platz = spielPlatz(w, SA::Gluehkinder);
    if (platz < 0) return void(pgDrin = false);
    const bool soll = w.gkLaeuft();
    pgBlende = std::clamp(pgBlende + (soll != pgDrin ? .09f : -.04f), 0.f, 1.f);
    if (soll != pgDrin && (pgBlende >= 1 || w.takt < 3)) pgDrin = soll, kSprung = true;
    if (!gkInnen(w)) return;
    const auto& s = w.stube;
    const float hell = s.fertig ? 1 : .55f * float(s.imBett) / float(std::max<size_t>(1, s.kind.size()));
    pgHell += (hell - pgHell) * .04f;
    dunkel += std::clamp(.14f - .14f * pgHell - dunkel, -.05f, .05f);
    for (auto& q : s.kind)
        if (q.z == GK_FLIEGT && w.takt % 4 == 0) plus(FA::Funke, w.feldMitte() + V2{q.x + (zf() - .5f) * .4f, .4f}, q.y + .3f, .26f, 26, {255, 226, 130, 255}, {0, -.01f, 0});
}
static void gkZeichen(const Welt& w) {
    const auto& s = w.stube;
    if (w.wellenPause > 0 || (bannerZeit > 0 && bannerOben) || s.fertig) return;
    const V2 m = w.feldMitte();
    for (auto& q : s.kind) {  // ein Schatten am Boden zeigt, wo es landet
        if (q.z != GK_FLIEGT || q.hops >= 3) continue;
        const float u = std::clamp(float(q.t) / float(std::max(1, q.dauer)), 0.f, 1.f);
        const Vector2 o = bildOrt({m.x + q.nach, .12f, m.z + .8f}, kam);
        const float r = (q.dick ? 52.f : 34.f) * (.45f + .55f * u);
        DrawEllipse(int(o.x), int(o.y), r + 4, r * .3f + 3, {40, 30, 62, 190}), DrawEllipse(int(o.x), int(o.y), r, r * .3f, mitA(q.dick ? Color{255, 130, 160, 255} : GOLDGELB, .45f + .5f * u));
        if (q.dick && w.spielerzahl() > 1 && !s.wurm) viewText("Zu zweit!", o.x, o.y - 236 + 5 * sinf(w.takt * .15f), 28, {255, 170, 190, 255}, 1);
    }
    DrawRectangleRounded({36, 8, 228, 104}, .25f, 8, {40, 30, 62, 200});
    viewText(TextFormat("Runde %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
    viewText(TextFormat("Im Bett: %d von %d", s.imBett, int(s.kind.size())), 150, 48, 24, WHITE, 1);
    kuStand(std::clamp(float(s.imBett) / float(std::max<size_t>(1, s.kind.size())), 0.f, 1.f), GOLDGELB, 150, 82, 200);
}
static void pgZeichen(const Welt& w) {
    if (!w.plan.pilze) return;
    if (pgBlende > .01f) DrawRectangle(0, 0, 1280, 720, {22, 14, 40, (unsigned char)(255 * std::min(1.f, pgBlende))});
    if (w.wahlZeit || w.gewonnen) return;
    if (gkInnen(w)) return gkZeichen(w);
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase || w.nass[size_t(i)]) continue;
        const Vector2 b = bildOrt({p.pos.x, 2.9f, p.pos.z}, kam);
        const Vector2 o{std::clamp(b.x, 90.f, 1190.f), std::clamp(b.y - 20, 190.f, 560.f)};
        if (w.kampf < 0 && !w.hopser.fliegt[size_t(i)]) {
            for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++) {
                const auto& q = w.plan.zwei[k];
                const auto& z = w.zwei[k];
                if (q.art != 6 || z.offen || laenge(p.pos - q.griff[0]) > 6) continue;
                if (w.riesenPilz(p.pos) != int(k)) {
                    viewText(w.spielerzahl() > 1 ? "Alle auf den Riesenpilz!" : "Auf den Riesenpilz!", o.x, o.y + 4 * sinf(w.takt * .1f), 28, GOLDGELB, 1);
                    continue;
                }
                const int f = z.t % RP_TAKT, fen = w.riesenFenster();
                const bool jetzt = f >= RP_TAKT - fen || f <= fen;
                tastenRing({o.x, std::clamp(b.y - 20 - 14 * w.riesenHoch(int(k)), 170.f, 560.f)}, jetzt ? 1.f : 0.f, viewArt[i] == 2, jetzt ? "jetzt!" : "beim Landen!", w.takt, false, 2);
            }
            continue;
        }
        for (auto& g : w.ge) {
            if (!g.lebt || g.art != Art::Schnecke || laenge(g.pos - p.pos) > (g.zahl == 1 ? SN_R + .4f : 1.4f)) continue;
            if (g.zahl == 1) viewText("Weg da!", o.x, o.y + 6 * sinf(w.takt * .4f), 32, {255, 150, 130, 255}, 1);
            else if (g.zahl == 0) viewText("Tropf, tropf …", o.x, o.y, 26, PGSCHLEIM, 1);
            else continue;
            break;
        }
    }
}
static bool gkZeile(const Welt& w) {
    if (w.spiel.art != SA::Gluehkinder) return false;
    const auto& s = w.stube;
    const bool viele = w.spielerzahl() > 1;
    bool dick = false;
    for (auto& q : s.kind) dick |= q.dick && q.z == GK_FLIEGT;
    viewText(s.fertig                                  ? "Alle im Bett!"
             : w.wellenPause > 0                       ? "Glühkinder"
             : dick                                    ? (viele && !s.wurm ? "Dickerchen! Zwei Hüte nebeneinander!" : "Dickerchen! Fang es auf!")
             : w.spiel.runde == 1                      ? (viele ? "Fangt sie mit dem Pilzhut!" : "Fang sie mit dem Pilzhut!")
             : w.spiel.runde == 2                      ? "Jetzt kommen mehr auf einmal!"
             : w.rundeNr() < w.teile()                 ? "Noch mehr Kinder!"
                                                       : "Letzte Runde!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool pgDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    const bool froh = tut == "jubelt" || tut == "wippt";
    const float y = tut == "jubelt" ? .22f * fabsf(sinf(zeit * 5)) : froh ? .05f * fabsf(sinf(zeit * 4)) : 0;
    if (wer == "morchel") return stelle(T_PG_MORCHEL, p, y, dreh + .05f * sinf(zeit * 1.3f), 1.02f, 0).form[3] = froh ? .05f * sinf(zeit * 4) : 0, true;
    if (wer == "gluehkind" || wer == "dickerchen") return stelle(wer == "dickerchen" ? T_PG_DICK : tut == "schläft" ? T_PG_KINDSCHLAF : T_PG_KIND, p, y * 1.4f, dreh + .1f * sinf(zeit * 2), 1.15f, 0, {255, 236, 170, 255}, .16f).form[3] = froh ? .08f * sinf(zeit * 5) : 0, true;
    if (wer == "gleis") return pgGleis(p), true;
    if (wer == "schirm" || wer == "schirmwach") {
        for (int was : {int(T_PG_SCHIRM), int(wer == "schirm" ? T_PG_SCH_ZU : T_PG_SCH_AUF)}) stelle(was, p, 0, dreh, .8f, 0, {255, 240, 170, 255}, wer == "schirm" ? 0 : .25f).form[1] = 1 + .015f * sinf(zeit * 2);
        return true;
    }
    return false;
}
static bool pgEreignis(const Welt& w, const Ereignis& e) {
    if (!w.plan.pilze) return false;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    const float y = e.nach.x;
    const V2 vor = o + V2{0, .7f};
    switch (e.art) {
        case EA::PilzHuepf: {
            const int k = std::clamp(int(e.nach.z), 0, int(pgHub.size()) - 1);
            const bool boing = e.nach.x > .5f;
            pgZug[size_t(k)] = boing ? .5f : .34f;
            ringsum(FA::Funke, o, .5f, boing ? 14 : 7, boing ? .42f : .32f, 30, PGFARBE[k % 4], boing ? .1f : .06f, boing ? .1f : .06f);
            if (boing) plus(FA::Ring, o, .3f, 3.f, 24, PGFARBE[k % 4]), sagtEinmal("Boing!", o, PGFARBE[k % 4]);
            return true;
        }
        case EA::RiesenDruck: return true;  // Zeichen in antwort.h
        case EA::RiesenLandet: ringsum(FA::Staub, o, 1.0f, 8, .45f, 20, {255, 220, 200, 255}, .08f, .02f); return true;
        case EA::RiesenAllein:
            if (e.nach.x > 1.5f) sagtEinmal("Fast! Beide zugleich!", o, GOLDGELB);
            return true;
        case EA::RiesenFliegt:
            ringsum(FA::Stern, o, 1.2f, 16, .6f, 46, GOLDGELB, .13f, .12f), ringsum(FA::Funke, o, 1, 14, .5f, 40, PGFARBE[1], .09f, .16f), plus(FA::Ring, o, 1, 6, 30, WHITE);
            sagtEinmal("Huiiiii!", o + V2{1.5f, 0}, WHITE), wackel = std::max(wackel, .25f);
            return true;
        case EA::ZweiWurm: melden("Ein Glühwürmchen hüpft für euch mit!", {220, 255, 140, 255}, 130), ringsum(FA::Funke, o, 1, 12, .4f, 40, {220, 255, 140, 255}, .06f, .05f); return true;
        case EA::ZweiOffen: return true;
        case EA::SchneckeLos: return true;
        case EA::SchneckeFaellt:
            ringsum(FA::Staub, o, .2f, 13, .7f, 28, PGWEISS, .11f, .03f), plus(FA::Ring, o, .08f, SN_R * 2, 20, WHITE), sagtEinmal("Rums!", o, PGWEISS), wackel = std::max(wackel, .16f);
            return true;
        case EA::SchneckePlatt: sagtEinmal("Autsch, meine Leute!", o, GOLDGELB), ringsum(FA::Stern, o, .9f, 6, .4f, 28, GOLDGELB, .07f, .06f); return true;
        case EA::SchneckeHoch: ringsum(FA::Staub, o, .2f, 8, .5f, 24, PGWEISS, .06f, .05f), sagtEinmal("Plopp!", o, PGSCHLEIM); return true;
        case EA::GkRunde:
            if (e.wert > 1.5f) melden(e.wert < 2.5f ? "Noch mehr Kinder!" : w.rundeNr() < w.teile() ? "Noch mehr! Und Dickerchen" : "Die letzten! Und Dickerchen", GOLDGELB, 110);
            return true;
        case EA::GkRaus: plus(FA::Stern, vor, y + .5f, .5f, 24, GOLDGELB); return true;
        case EA::GkHops:
            for (int k = 0; k < 7; k++) plus(FA::Stern, vor, y + .4f, .34f, 28, k % 2 ? GOLDGELB : SPF[i], {sinf(k * .9f - 2.7f) * .08f, .05f + .03f * zf(), 0});
            sagtEinmal("Hops!", {o.x, y + 1.3f}, SPF[i]);
            return true;
        case EA::GkMoos:
            for (int k = -2; k < 3; k++) plus(FA::Staub, vor + V2{k * .3f, 0}, .3f, .5f, 26, PGMOOS, {k * .035f, .035f, 0});
            sagtEinmal("Plumps ins Moos!", {o.x, 1.7f}, PGMOOS);
            return true;
        case EA::GkBett:
            for (int k = 0; k < 9; k++) plus(FA::Funke, vor + V2{0, .8f}, y + .6f, .4f, 38, k % 2 ? GOLDGELB : WHITE, {sinf(k * .7f) * .07f, .04f + cosf(k * .7f) * .05f, 0});
            sagtEinmal("Gute Nacht!", {o.x - .6f, y + 1.8f}, WHITE);
            return true;
        case EA::GkZuDick:
            for (int k = 0; k < 6; k++) plus(FA::Stern, vor, y + .3f, .36f, 36, {255, 150, 170, 255}, {sinf(k * 1.05f) * .06f, .05f, 0});
            sagtEinmal("Uff, zu schwer!", {o.x, y + 1.3f}, {255, 170, 190, 255}), wackel = std::max(wackel, .12f);
            return true;
        case EA::GkHilft: melden("Ein Glühwürmchen hält mit fest!", {220, 255, 140, 255}, 130); return true;
        case EA::GkFertig:
            for (int k = -4; k < 5; k++) plus(FA::Stern, vor + V2{k * 2.6f, 0}, 2.5f + zf() * 5, .7f, 70, k % 2 ? GOLDGELB : WHITE, {0, .04f, 0});
            melden("Onkel Schirm wacht auf!", GOLDGELB, 130);
            return true;
        default: return false;
    }
}
// ---------- Kulisse: Pilze statt Kristalldrusen ----------
static const char* pgStatt(const char* n, uint32_t art) {  // hoehleKulisse fragt hier, was im Pilzgarten wächst
    const std::string q = n;
    if (q == "hl_zapfen") return art % 2 ? "pg_gross1" : "pg_gross2";
    if (q == "hl_fels") return art % 3 == 0 ? "hl_fels" : art % 3 == 1 ? "pg_gross2" : "pg_klein1";
    if (q.rfind("hl_druse", 0) == 0) return art % 4 == 0 ? n : art % 2 ? "pg_klein1" : "pg_klein2";
    if (q == "hl_zapfen2") return art % 2 ? "pg_klein2" : "pg_klein1";
    if (q == "hl_pilz") return art % 2 ? "pg_klein1" : "pg_klein2";
    return n;
}
