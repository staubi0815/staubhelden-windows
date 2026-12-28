// W-4 „Der große Vogelzug": Gänse, Windschatten, Puste, Staubgewitter, langer Drache, Papierdrache, Ganter Gustav und der goldene Helm.
// Regeln in src/sim/vogelzug.cpp, aufgerufen aus wolken.h. Nur für view.cpp
constexpr float VZ_SITZ = .5f, VZ_FLIEGT = 1.7f, VZ_GR = 1.12f;  // so hoch sitzt der Reiter, so hoch fliegt der Zug, so groß ist eine Gans
static const Color VZLUFT{214, 244, 255, 255}, VZSTAUB{150, 112, 206, 255};
static std::array<int, 4> vzJubelt{}, vzKann{};  // wann einer abgelöst wurde, wie oft er schon gut gewechselt hat
static int vzBlitzT = 0, vzSchleifT = 0, vzOhne = 0;  // vzOhne: so lange hat schon keiner die Schnur
static float vzSoll = 0;                              // so weit ist der Zug schon aufgestiegen
static float vzGlatt(float u) { return u = std::clamp(u, 0.f, 1.f), u * u * (3 - 2 * u); }
static float vzHoch(const Welt& w) {  // am Anfang hinauf, am Ende wieder hinunter
    if (!w.vzFliegt()) return 0;
    const auto& s = w.zug;
    return VZ_FLIEGT * vzGlatt(float(s.t) / VZ_AB) * vzGlatt((w.vzPlan().lang - s.s) / 14);
}
static float vzDeck(const Welt& w, int i) {
    const auto& s = w.zug;
    const size_t n = size_t(i);
    return vzHoch(w) + VZ_SITZ + .06f * sinf(w.takt * .12f + i * 1.7f) + (s.rolle[n] > 0 ? .8f * sinf(PI * float(s.rolle[n]) / VZ_ROLLE) : 0);
}
static const char* vzPose(const Welt& w, int i) { return !w.vzFliegt() ? nullptr : w.zug.drache.haelt == i ? "Spellcast_Raise" : w.takt - vzJubelt[size_t(i)] < 40 && vzJubelt[size_t(i)] ? "Cheer" : "Sit_Floor_Idle"; }
static void vzGans(V2 p, float y, float dreh, float gr, float schlag, float neigt, Color schal, float grau) {
    const Color g{150, 158, 190, 255};
    stelle(T_VZ_GANS, p, y, dreh, gr, 0, g, grau).form[3] = neigt;
    const V2 q{cosf(dreh), -sinf(dreh)};
    for (float s : {-1.f, 1.f}) {
        auto& l = stelle(T_VZ_FLUEGEL, p + q * (s * .34f * gr), y + (.1f - s * .3f * neigt) * gr, dreh, gr, 0, g, grau);
        l.form[0] = s, l.form[3] = neigt - s * schlag;
    }
    if (schal.a) stelle(T_VZ_SCHAL, p, y, dreh, gr, 0, schal, .8f).form[3] = neigt;
}
static void vzSteht(V2 p, float y, float dreh, float gr, float wackelt = 0) { stelle(T_VZ_STEHT, p, y, dreh, gr).form[3] = wackelt; }
static void vzFaden(V2 a, float ya, V2 b, float yb, float dick, Color c) {  // eine Schnur durch die Luft, in drei Stücken, sie hängt etwas durch
    V2 v = a;
    float y = ya;
    for (int k = 1; k <= 3; k++) {
        const float u = float(k) / 3;
        const V2 n = a + (b - a) * u;
        const float z = ya + (yb - ya) * u - .5f * sinf(u * PI), h = laenge(n - v), l = sqrtf(h * h + (z - y) * (z - y));
        auto& f = stelle(T_WO_FADEN, v, y, atan2f(n.x - v.x, n.z - v.z), 1, atan2f(h, z - y), c, .8f);
        f.form[0] = f.form[2] = dick, f.form[1] = l;
        v = n, y = z;
    }
}
static void vzDracheLage(V2 p, float y, float dreh, float gr, float kipp, float quer, SigTon t) {
    auto& l = stelle(T_VZ_DRACHE, p, y, dreh, gr, kipp);
    l.form[3] = quer, sigAn(l, t);
}
// ---------- Der Flug ----------
static void vzZugBild(const Welt& w) {
    const auto& s = w.zug;
    const float T = w.takt, y = vzHoch(w), h = y / VZ_FLIEGT;
    const V2 m = w.vzMitte();
    for (int k = 0; k < 9; k++) {  // weit unten zieht der übrige Zug mit
        const V2 o{-3.5f - 2.1f * float((k + 1) / 2) + 2.2f * sinf(T * .006f), 1.5f + (k % 2 ? -1.6f : 1.6f) * float((k + 1) / 2) + sinf(T * .008f + 1)};
        vzGans(m + o, -7.5f * h - 1, PI / 2, .62f, .5f * sinf(T * .13f + k), 0, BLANK, .42f);
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv) continue;
        const size_t n = size_t(i);
        const float roll = s.rolle[n] > 0 ? (s.roll[n].z > 0 ? 1.f : -1.f) * 2 * PI * (1 - float(s.rolle[n]) / VZ_ROLLE) : 0, muede = s.matt[n] ? 1.f : 0.f;
        vzGans(p.pos, y + vzDeck(w, i) - VZ_SITZ - y, PI / 2, VZ_GR, (muede > 0 ? .22f : .55f) * sinf(T * (muede > 0 ? .5f : .2f + .1f * s.tempo) + i * 1.3f) + .1f, roll + std::clamp(s.v[n].z * .05f, -.35f, .35f), SPF[i], .6f * muede);
    }
    const auto& pl = w.vzPlan();
    for (size_t n = 0; n < pl.dinge.size(); n++) {
        const auto& d = pl.dinge[n];
        const V2 o{d.s - s.s, d.z};
        if (o.x < -17 || o.x > 19 || (d.art == VD_STERN && n < s.weg.size() && s.weg[n])) continue;
        if (d.art == VD_WOLKE) {
            const float g = d.r * .98f;
            auto& l = stelle(T_DO_WOLKE, m + o, y - .1f, 0, g, -.8f, {104, 82, 168, 255}, .35f);
            l.form[1] = 1 + .05f * sinf(T * .1f + n);
            stelle(T_WO_WATTE2, m + o + V2{-.7f * g, .5f * g}, y - .5f, 0, g, 0, {112, 92, 176, 255}, .75f), stelle(T_WO_WATTE2, m + o + V2{.7f * g, .5f * g}, y - .5f, 2, g, 0, {112, 92, 176, 255}, .75f);
        } else if (d.art == VD_STERN)
            stelle(T_STERNGROSS, m + o, y + .3f + .12f * sinf(T * .1f + n), .5f * sinf(T * .05f), .85f, -.9f), leuchte(m + o, 2, .5f);
    }
    int nr = 0;
    for (auto& f : s.feind) {
        nr++;
        if (!f.lebt) continue;
        if (f.papier) {
            stelle(T_VZ_PAPIER, m + f.o, y + .3f, atan2f(f.v.x, f.v.z), 1.05f, 0, {255, 120, 104, 255}, .4f).form[3] = .3f * sinf(T * .2f);
            if (w.takt % 3 == 0) plus(FA::Funke, m + f.o, y + .3f, .3f, 18, {255, 214, 200, 255});
        } else
            gwKlein(m + f.o, y + .3f + .12f * sinf(T * .11f + nr), 1.25f, -.75f, .7f * sinf(T * .34f + nr), -.75f, WHITE, 0);
    }
    for (auto& q : s.schuss) {
        if (!q.lebt) continue;
        const V2 o = m + q.o;
        const float dreh = atan2f(q.v.x, q.v.z);
        switch (w.sp[size_t(q.wer)].held) {
            case Held::Schuetze: stelle(T_AB_BOLZEN, o, y + .4f, dreh, 1.3f, 0, SPF[q.wer], .3f); break;
            case Held::Klapper: stelle(T_KL_ARM, o, y + .5f, T * .5f, 1.5f); break;
            case Held::Magier: leuchte(o, 2.4f, .9f), plus(FA::Funke, o, y + .4f, .95f, 5, WHITE), plus(FA::Funke, o + V2{(zf() - .5f) * .3f, (zf() - .5f) * .3f}, y + .4f, .6f, 16, SPF[q.wer]); break;
            default: break;  // Hieb und Trommelwelle liegen in vzBoden
        }
    }
    if (s.sturm < VZ_FERN - .2f) {  // die Wand aus Staub, in der es blitzt
        const float x = 1.2f - s.sturm;
        for (int k = 0; k < 16; k++) {
            const float z = -9.f + 2.6f * float(k % 8) + (k > 7 ? 1.3f : 0.f), tief = k > 7 ? 1.9f : 0.f, hell = vzBlitzT > 0 && (k + vzBlitzT / 4) % 3 == 0 ? .3f : 0.f;
            stelle(k % 3 ? T_WO_WATTE1 : T_WO_WATTE2, m + V2{x - 1.3f - tief + .3f * sinf(T * .09f + k * 1.7f), z + .25f * sinf(T * .07f + k)}, y - .5f + .2f * sinf(T * .13f + k), k * 1.3f, 1.55f + .15f * sinf(T * .11f + k * 2), 0, hell > 0 ? Color{255, 246, 190, 255} : k > 7 ? Color{88, 62, 142, 255} : Color{128, 94, 188, 255}, .82f);
        }
        if (w.takt % 22 < 5 || vzBlitzT > 30)
            for (int k = 0; k < 2; k++) stelle(T_DO_BLITZ, m + V2{x - 1.f, -5.f + float((w.takt / 22 * 7 + k * 5) % 11)}, y + .4f, 0, 2.6f, -1.2f, {255, 246, 160, 255}, .7f);
    }
    const auto& d = s.drache;
    if (d.z == VK_FEHLT || (d.z == VK_WEG && d.t > 160)) return;
    const V2 o = m + d.o;
    const bool haengt = d.z == VK_HAENGT, weg = d.z == VK_WEG;
    const float yd = haengt ? y + .3f : d.z == VK_FEGT ? y + .2f : y + 1.3f + .2f * sinf(T * .07f) + (weg ? d.t * .05f : 0), quer = (haengt ? .22f * sinf(T * .5f) : .12f * sinf(T * .06f)) + (weg ? d.t * .12f : 0), gr = 1.65f * (weg ? std::max(.05f, 1 - d.t / 160.f) : 1.f);
    vzDracheLage(o, yd, quer, gr, -1.25f, 0, haengt ? sigOffenTon(T) : d.z == VK_ZIELT ? sigKnalltTon(float(VZ_ZIELT - d.t)) : d.z == VK_FEGT ? SigTon{SIG_ROT, .4f} : SigTon{});
    V2 v = o + V2{.1f, 1.6f};
    for (int k = 0; k < 8; k++) {  // der Schwanz: je Schleife, die noch da ist, eine große
        const V2 n = v + V2{.34f + .3f * sinf(T * .12f - k * .8f), .42f + .05f * k};
        vzFaden(v, yd - .1f, n, yd - .1f, 1.4f, {255, 236, 200, 255});
        if (k % 2 && k / 2 < d.schleifen) stelle(T_VZ_SCHLEIFE, n, yd, .5f * sinf(T * .1f + k), 1.35f + (vzSchleifT > 0 ? .3f * sinf(T * .6f) : 0), -1.3f, {255, 110, 170, 255}, .75f);
        v = n;
    }
    if (d.z == VK_SCHWEBT || haengt || d.z == VK_KOMMT) vzFaden(o + V2{-.2f, .4f}, yd - .2f, m + d.ende, y + .35f, 2.f, haengt ? SPF[std::max(0, d.haelt)] : Color{255, 240, 200, 255});
}
static void vzWarten(const Welt& w) {  // vor dem Abflug und nach der Landung stehen die Gänse da
    int viele = 0;
    for (auto& p : w.sp) viele += p.aktiv;
    for (size_t k = 0; k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        if (q.art != 13 || w.zug.k == int(k)) continue;
        const bool da = w.zwei[k].offen;
        const V2 o = q.griff[da ? 1 : 0];
        if (!imBlick(o, 26)) continue;
        for (int n = 0; n < viele; n++) {
            const float a = w.takt * .1f + n * 1.9f;
            if (da) vzSteht(o + V2{-2.6f + 1.7f * n, -3.4f - .5f * (n % 2)}, .14f * fabsf(sinf(a)), .4f - .25f * n, .85f, .06f * sinf(a));
            else {  // sie sitzen flach, damit man aufsteigen kann
                const V2 p = o + w.vzPlatz(n);
                vzGans(p, .32f + .02f * sinf(a), PI / 2, VZ_GR, .12f + .08f * sinf(a), 0, {255, 236, 190, 255}, 0);
            }
        }
        if (!da) stelle(T_VZ_GUSTAV, o + V2{-1.4f, -4.1f}, 0, .35f, 1.15f).form[3] = .05f * sinf(w.takt * .05f);
    }
}
static void vzBild(const Welt& w) {
    if (w.plan.flug.empty()) return;
    if (w.vzFliegt()) vzZugBild(w);
    vzWarten(w);
}
// ---------- Was unter den Gänsen liegt ----------
static void vzRing(V2 m, float y, float r, float breit, float voll, Color c, Color leer) {  // ein Ring, der sich leert
    constexpr int N = 32;
    for (int k = 0; k < N; k++) {
        const float a = PI - float(k) * 2 * PI / N, b = PI - float(k + 1) * 2 * PI / N;
        const V2 p{sinf(a), cosf(a)}, q{sinf(b), cosf(b)};
        viereck(m + p * r, m + p * (r + breit), m + q * (r + breit), m + q * r, y, float(k) < voll * N ? c : leer);
    }
}
static void vzPlatzBoden(const Welt& w) {
    for (size_t k = 0; k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        if (q.art != 13 || w.zwei[k].offen || w.zug.k == int(k) || w.kampf >= 0 || !imBlick(q.griff[0], 24)) continue;
        sigNutzenBoden(q.griff[0], VZ_SAMMELT, w.takt);
    }
}
static void vzBoden(const Welt& w) {
    if (w.plan.flug.empty()) return;
    vzPlatzBoden(w);
    for (auto& g : w.ge)
        if (g.lebt && g.art == Art::Papierdrache && g.z != GZ::Entsteht && imBlick(g.pos, 24)) {
            if (g.zahl == 3) sigOffenBoden(g.pos, 1.1f, w.takt);
            else {
                kreis(g.pos, .045f, .75f, {70, 40, 110, 120}, .06f, .3f);
                if (g.zahl != 2 && g.zahl != 4) sigNutzenBoden(g.nach, .62f, w.takt);
            }
            if (g.zahl == 3 && g.hilfe > 0) vzRing(w.sp[size_t(g.hilfe - 1)].pos, .06f, .8f, .2f, w.schnur[size_t(g.hilfe - 1)], w.schnur[size_t(g.hilfe - 1)] < .3f ? SIG_ROT : SPF[g.hilfe - 1], {40, 30, 62, 150});
        }
    if (!w.vzFliegt()) return;
    const auto& s = w.zug;
    const V2 m = w.vzMitte();
    const float T = w.takt, y = vzHoch(w) - .15f;
    if (y < .3f) return;
    const bool geht = s.t > VZ_AB && s.s < w.vzPlan().lang - 24;
    for (int i = 0; i < MAX_SPIELER && geht; i++) {  // der Windschatten: ein heller Fächer, in dem die Luft ruhig ist
        if (!w.vzWach(i)) continue;
        const V2 o = m + s.o[size_t(i)];
        const bool erster = s.vorn == i;
        for (int k = 0; k < 6; k++) {
            const float a = .9f + k * .66f, b = a + .7f, da = (erster ? .30f : .13f) * (1 - k / 7.f);
            viereck(o + V2{-a, -.8f - .12f * a}, o + V2{-a, .8f + .12f * a}, o + V2{-b, .8f + .12f * b}, o + V2{-b, -.8f - .12f * b}, y - .2f, mitA(VZLUFT, da));
        }
        if (erster)
            for (float z : {-1.f, 1.f})
                for (int k = 0; k < 3; k++) {
                    const float a = 1 + fmodf(T * .06f + k * 1.4f, 4.f), q = z * (.85f + .13f * a);
                    viereck(o + V2{-a, q - .05f}, o + V2{-a, q + .05f}, o + V2{-a - .7f, q + z * .1f + .05f}, o + V2{-a - .7f, q + z * .1f - .05f}, y - .15f, mitA(WHITE, .8f * std::min(1.f, 5 - a)));
                }
    }
    for (int i = 0; i < MAX_SPIELER; i++) {  // Puste: ein Ring in der Spielerfarbe, der sich leert
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.z == SZ::Blase) continue;
        const size_t n = size_t(i);
        const float voll = s.puste[n];
        const bool rot = s.matt[n] || voll < VZ_WARN;
        kreis(p.pos, y - .06f, 1.32f, {40, 30, 62, 120}, .1f, .2f);
        vzRing(p.pos, y, 1.02f, .26f, voll, rot && w.takt / (voll < .15f ? 6 : 12) % 2 ? SIG_ROT : SPF[i], {40, 30, 62, 170});
        if (s.schatten[n] > 0 && geht && voll < .98f) kreis(p.pos, y + .01f, 1.02f - .5f * fmodf(T * .02f + i * .2f, 1.f), mitA(VZLUFT, .7f), .07f, 0);  // hier tankt er
    }
    if (geht && s.vorn >= 0 && w.vzWach(s.vorn)) {  // nur der Erste hat den goldenen Pfeil. Wird er müde, leuchtet der Platz vor ihm
        const V2 o = m + s.o[size_t(s.vorn)];
        const float x = 1.75f + .08f * sinf(T * .15f);
        viereck(o + V2{x, -.42f}, o + V2{x + .62f, 0}, o + V2{x, .42f}, o + V2{x + .2f, 0}, y + .02f, GOLDGELB);
        if (s.puste[size_t(s.vorn)] < VZ_WARN + .1f) {
            const V2 h = m + V2{std::min(VZ_VORN, s.o[size_t(s.vorn)].x + 2.6f), s.o[size_t(s.vorn)].z};
            const float a = sigAtem(T);
            kreis(h, y - .02f, 1.f + .1f * a, SIG_SAUM, .34f, 0), kreis(h, y, .9f + .1f * a, SIG_GELB, .22f, .2f + .25f * a);
        }
    }
    const auto& pl = w.vzPlan();
    for (auto& d : pl.dinge)  // rot: Hier tut es weh. Genau so groß, wie es wirklich ist
        if (const V2 o{d.s - s.s, d.z}; d.art == VD_WOLKE && o.x > -15 && o.x < 18) kreis(m + o, y - .1f, d.r * .8f + .2f, mitA(SIG_ROT, .8f), .12f, .25f);
    for (auto& f : s.feind)
        if (f.lebt) kreis(m + f.o, y - .1f, .62f, mitA(SIG_ROT, .75f), .09f, .2f);
    for (auto& q : s.schuss) {
        if (!q.lebt) continue;
        const auto h = w.sp[size_t(q.wer)].held;
        if (h == Held::Ritter)  // ein breiter Bogen
            for (int k = 0; k < 8; k++) {
                const float a = -1.1f + k * .275f, b = a + .275f, g = 1.1f, da = 1 - fabsf(float(k) - 3.5f) / 5;
                const V2 c = m + q.o - V2{.8f, 0};
                viereck(c + V2{cosf(a), sinf(a)} * g, c + V2{cosf(a), sinf(a)} * (g + .55f * da), c + V2{cosf(b), sinf(b)} * (g + .55f * da), c + V2{cosf(b), sinf(b)} * g, y + .5f, mitA(k % 2 ? WHITE : SPF[q.wer], .9f - q.t / 40.f));
            }
        else if (h == Held::Schnitzer)
            for (int k = 0; k < 2; k++) kreis(m + q.o - V2{.35f * k, 0}, y + .4f, q.r * (1 - .25f * k), mitA(SPF[q.wer], .85f - .3f * k), .16f, .1f);
    }
    if (s.sturm < VZ_FERN - .2f) {  // hinter dieser Linie schlägt es ein
        const float x = 1.2f - s.sturm;
        for (int k = 0; k < 14; k++) {
            const float z = -9.f + 1.3f * k + fmodf(T * .02f, 1.3f);
            viereck(m + V2{x - .1f, z}, m + V2{x + .12f, z}, m + V2{x + .12f, z + .75f}, m + V2{x - .1f, z + .75f}, y - .1f, mitA(SIG_ROT, s.sturm < 10.5f ? .95f : .5f));
        }
    }
    const auto& d = s.drache;
    if (d.z == VK_ZIELT || d.z == VK_FEGT) {  // die Bahn füllt sich, bis er losfegt
        const float u = d.z == VK_FEGT ? 1.f : float(d.t) / VZ_ZIELT, b = VZ_BAHN;
        viereck(m + V2{-15, d.bahn - b}, m + V2{15, d.bahn - b}, m + V2{15, d.bahn + b}, m + V2{-15, d.bahn + b}, y - .12f, mitA(SIG_ROT, .28f));
        viereck(m + V2{15 - 30 * u, d.bahn - b}, m + V2{15, d.bahn - b}, m + V2{15, d.bahn + b}, m + V2{15 - 30 * u, d.bahn + b}, y - .1f, mitA(SIG_ROT, .4f));
        for (float z : {-b, b}) viereck(m + V2{-15, d.bahn + z - .07f}, m + V2{15, d.bahn + z - .07f}, m + V2{15, d.bahn + z + .07f}, m + V2{-15, d.bahn + z + .07f}, y - .08f, mitA(SIG_ROT, .9f));
    }
    if (d.z == VK_HAENGT) {
        vzRing(m + d.o, y + .1f, 1.95f, .26f, float(d.leben) / 29.f, SIG_GRUEN, {40, 30, 62, 170});
    } else if (d.z == VK_SCHWEBT) {
        const V2 o = m + d.ende;
        const float a = sigAtem(T);
        kreis(o, y - .02f, .82f + .08f * a, SIG_SAUM, .34f, 0), kreis(o, y, .72f + .08f * a, SIG_GELB, .2f, .25f + .3f * a);
    }
    if (d.z == VK_SCHWEBT && d.wen >= 0 && w.vzWach(d.wen) && d.wurf > VZ_MEINT + 1)  // den meint der nächste Papierflieger
        if (const int alle = 128 - 16 * (VZ_SCHLEIFEN - d.schleifen); d.wurf >= alle) kreis(m + s.o[size_t(d.wen)], y + .06f, 2.4f - 1.f * float(d.wurf - alle) / VZ_MEINT, SIG_ROT, .16f, 0);
}
static void vzTakt(const Welt& w) {
    if (w.plan.flug.empty()) return;
    if (w.takt < 3) vzJubelt = {}, vzKann = {}, vzBlitzT = vzSchleifT = vzOhne = 0;
    vzBlitzT = std::max(0, vzBlitzT - 1), vzSchleifT = std::max(0, vzSchleifT - 1);
    if (!w.vzFliegt()) return;
    const auto& s = w.zug;
    const V2 m = w.vzMitte();
    vzOhne = s.drache.z == VK_SCHWEBT ? vzOhne + 1 : s.drache.z == VK_HAENGT ? 0 : vzOhne;
    const bool boe = w.vzBoe(), sagt = s.boe > VZ_BOE;
    const int je = boe ? 1 : sagt ? 3 : 4;  // der Fahrtwind, bei Gegenwind dicht und schnell
    if (w.takt % je == 0 && !viewRuhig) {
        const float v = boe ? .62f : sagt ? .38f : .24f * s.tempo + .05f;
        plus(FA::Funke, m + V2{15, -8 + 16 * zf()}, .3f + 2.4f * zf(), boe ? .5f : .3f, boe ? 44 : 90, mitA(WHITE, boe ? .95f : .6f), {-v, 0, (zf() - .5f) * .02f});
        if (boe) plus(FA::Staub, m + V2{14, -8 + 16 * zf()}, .5f + 1.5f * zf(), 1.f, 46, mitA(VZLUFT, .5f), {-v * .9f, 0, 0});
    }
    for (int i = 0; i < MAX_SPIELER; i++)
        if (s.matt[size_t(i)] && w.vzWach(i) && w.takt % 9 == i) plus(FA::Funke, m + s.o[size_t(i)] + V2{.9f, (zf() - .5f) * .4f}, vzHoch(w) + .8f, .34f, 26, {120, 200, 255, 255}, {-.06f, .02f, .05f * (zf() - .5f)});  // Schweißtropfen
}
static void vzKamera(const Welt& w, V2& ziel, float& weit, float& steil) {
    if (!w.vzFliegt() || w.zug.s > w.vzPlan().lang - 12) return;
    ziel = w.vzMitte() + V2{.9f, -.4f}, weit = 37, steil = 1;
}
// ---------- Hinweise ----------
static void vzZeichen(const Welt& w) {
    if (w.plan.flug.empty()) return;
    const float T = w.takt;
    if (!w.vzFliegt()) {
        for (size_t k = 0; k < w.plan.zwei.size(); k++) {
            const auto& q = w.plan.zwei[k];
            if (q.art != 13 || w.zwei[k].offen || w.kampf >= 0 || !imBlick(q.griff[0], 13)) continue;
            int da = 0, viele = 0;
            for (auto& p : w.sp)
                if (p.aktiv) viele++, da += p.z != SZ::Blase && laenge(p.pos - q.griff[0]) < VZ_SAMMELT;
            const Vector2 b = bildOrt({q.griff[0].x, 3.f, q.griff[0].z}, kam);
            if (da) viewText(TextFormat("%d von %d", da, viele), b.x, std::max(140.f, b.y - 30), 38, da == viele ? SIG_GRUEN : WHITE, 1);
        }
        for (auto& g : w.ge)
            if (g.lebt && g.art == Art::Papierdrache && g.zahl == 3) sigOffenSterne(g.pos, 2.f, .8f, T);
    } else {
        const auto& s = w.zug;
        const V2 m = w.vzMitte();
        const float X = 440, B = 400, Y = 110, u = std::clamp(s.s / w.vzPlan().lang, 0.f, 1.f);  // so weit ist es noch
        DrawRectangleRounded({X - 5, Y - 5, B + 10, 16}, 1, 8, {40, 30, 62, 200}), DrawRectangleRounded({X, Y, B, 6}, 1, 6, {120, 108, 160, 255});
        if (u > .02f) DrawRectangleRounded({X, Y, B * u, 6}, 1, 6, GOLDGELB);
        DrawCircleV({X + B * u, Y + 3}, 11, {40, 30, 62, 235}), DrawCircleV({X + B * u, Y + 3}, 8, WHITE);
        if (s.drache.z == VK_HAENGT) sigOffenSterne(m + s.drache.o, vzHoch(w) + .8f, 1.3f, T);
        const auto& d = s.drache;
        for (int i = 0; i < MAX_SPIELER; i++) {  // die Taste nur für den, der wirklich an der Schnur ist
            const auto& p = w.sp[size_t(i)];
            if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase) continue;
            const Vector2 b = bildOrt({p.pos.x, vzHoch(w), p.pos.z}, kam);
            const Vector2 o{std::clamp(b.x, 120.f, 1160.f), std::clamp(b.y + 74, 200.f, 580.f)};
            if (d.haelt == i) tastenRing(o, s.puste[size_t(i)], viewArt[i] == 2, "festhalten!", w.takt, true, 0);
            else if (d.z == VK_SCHWEBT && laenge(s.o[size_t(i)] - d.ende) < 2) tastenRing(o, 0, viewArt[i] == 2, "Schnur halten!", w.takt, false, 0);
            else if (s.matt[size_t(i)] && s.vorn == i && !vzKann[size_t(i)] && s.vornT > 8 * TAKT) viewText("Nach hinten!", o.x, o.y - 16, 28, WHITE, 1);  // erst wenn er es länger nicht merkt
        }
        const bool mensch = s.vorn >= 0 && !w.sp[size_t(s.vorn)].computer;
        if (s.vorn >= 0 && s.puste[size_t(s.vorn)] < VZ_WARN && s.vornT > 25 * TAKT / 3 && (mensch || vzKann == std::array<int, 4>{})) {
            const V2 h = m + V2{std::min(VZ_VORN, s.o[size_t(s.vorn)].x + 2.6f), s.o[size_t(s.vorn)].z};
            const Vector2 b = bildOrt({h.x, vzHoch(w), h.z}, kam);
            if (s.matt[size_t(s.vorn)] && s.vornT > 12 * TAKT) viewText("Wer löst ab?", b.x, b.y - 70, 32, SIG_GELB, 1);
        }
        if (vzOhne > 25 * TAKT) viewText("Einer hält die Schnur mit Y fest!", 640, 590, 32, SIG_GELB, 1);
    }
}
// ---------- Papierdrache am Boden ----------
static bool vzTierBild(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    if (g.art != Art::Papierdrache) return false;
    const float T = w.takt + i * 37, neu = entsteht(g) ? std::min(1.f, g.t / 34.f) : 1, dreh = atan2f(g.blick.x, g.blick.z), h = drachenHoch(g) + 1.05f + 5 * (1 - neu) + .1f * sinf(T * .07f);
    Toenung t = toenung(g);
    SigTon f{t.c, t.s};
    if (f.s < .05f) f = g.zahl == 3 ? sigOffenTon(T) : g.zahl == 1 ? sigKnalltTon(float(g.dauer - g.frist)) : SigTon{};
    const float schaut = std::clamp(dreh, -.9f, .9f), saust = g.zahl == 2 ? 1.f : 0.f, zappelt = g.zahl == 3 ? .25f * sinf(T * .55f) : .1f * sinf(T * .06f);  // das Gesicht zeigt immer nach vorn, nur im Flug kippt er
    vzDracheLage(g.pos, h, saust > 0 ? dreh : schaut, 1.02f, saust > 0 ? 1.1f : -.25f, zappelt, f);
    V2 v = g.pos + V2{0, saust > 0 ? 0.f : .25f} - g.blick * (saust * 1.2f);
    float y = h - (saust > 0 ? 0.f : 1.25f);
    for (int k = 0; k < 3; k++) {  // der Schwanz mit seinen Schleifen
        const V2 n = v + V2{.2f * sinf(T * .13f - k), .05f} - g.blick * (.35f * saust + .12f);
        const float z = std::max(.15f, y - .3f * (1 - saust));
        vzFaden(v, y, n, z, 1.2f, {255, 236, 200, 255});
        stelle(T_VZ_SCHLEIFE, n, z, .6f * sinf(T * .1f + k), .62f, 0, k % 2 ? Color{120, 214, 140, 255} : Color{255, 130, 180, 255}, .75f);
        v = n, y = z;
    }
    if (g.zahl != 2 && !entsteht(g)) {
        const bool haelt = g.zahl == 3 && g.hilfe > 0;
        vzFaden(g.pos, h - .1f, g.nach, haelt ? 1.2f : .12f, 1.5f, haelt ? SPF[g.hilfe - 1] : Color{255, 246, 214, 255});
        if (!haelt) {  // der Griff am Ende: Daran hält man sich fest
            auto& l = stelle(T_WO_FADEN, g.nach - V2{.3f, 0}, .16f + .06f * fabsf(sigWackel(T)), 0, 1, 0, SIG_GELB, .5f + .4f * sigAtem(T));
            l.form[0] = l.form[2] = 4, l.form[1] = .6f, l.form[3] = -PI / 2;
        }
    }
    leuchte(g.pos, 2.6f, .35f);
    return true;
}
// ---------- Antworten ----------
static bool vzEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const size_t n = size_t(std::clamp(int(e.wert), 0, 3));
    const float y = vzHoch(w) + .6f;
    switch (e.art) {
        case EA::VzAlleDa: melden("Alle aufsitzen!", GOLDGELB, 90); return true;
        case EA::VzAb: ringsum(FA::Staub, o, .2f, 14, .9f, 36, WHITE, .12f, .03f), melden("Los geht der Flug!", GOLDGELB, 110); return true;
        case EA::VzDa: ringsum(FA::Stern, o, 1.4f, 16, .55f, 44, GOLDGELB, .14f, .1f), melden("Gelandet! Gut abgewechselt!", GOLDGELB, 150), jubelnAlle(w); return true;
        case EA::VzVorn:
            if (e.nach.x > .5f) {
                vzJubelt[size_t(std::clamp(int(e.nach.z), 0, 3))] = w.takt, vzKann[n]++;
                plus(FA::Ring, o, y, 2.6f, 24, GOLDGELB), ringsum(FA::Stern, o, y, 8, .45f, 30, GOLDGELB, .1f, .05f), sagtEinmal("Abgelöst!", o, GOLDGELB);
            } else plus(FA::Ring, o, y, 1.6f, 14, WHITE);
            return true;
        case EA::VzMatt: ringsum(FA::Staub, o, y, 8, .6f, 30, {170, 200, 240, 255}, .06f, .02f); return true;
        case EA::VzRolle: ringsum(FA::Funke, o, y, 7, .32f, 18, WHITE, .1f, .02f); return true;
        case EA::VzNein: plus(FA::Ring, o, y, 1.1f, 14, SIG_GRAU); return true;
        case EA::VzBums: plus(FA::Ring, o, y, 2.2f, 18, SIG_ROT), ringsum(FA::Staub, o, y, 9, .7f, 26, VZSTAUB, .12f, .03f), wackel = std::max(wackel, .14f); return true;
        case EA::VzSchuss: plus(FA::Funke, o + V2{.9f, 0}, y, .7f, 10, WHITE); return true;
        case EA::VzTrifft: ringsum(FA::Staub, o, y, 10, .7f, 28, e.nach.x > .5f ? WHITE : VZSTAUB, .1f, .04f), ringsum(FA::Stern, o, y, 4, .34f, 26, GOLDGELB, .08f, .05f); return true;
        case EA::VzStern: ringsum(FA::Stern, o, y, 6, .4f, 26, GOLDGELB, .09f, .05f); return true;
        case EA::VzBoeSagt: melden("Gegenwind! Hinter eine Gans!", VZLUFT, 100); return true;
        case EA::VzBoe: wackel = std::max(wackel, .1f); return true;
        case EA::VzNah: melden("Das Staubgewitter holt auf!", SIG_ROT, 110); return true;
        case EA::VzBlitz: vzBlitzT = 45, plus(FA::Ring, o, y, 3, 20, {255, 246, 160, 255}), ringsum(FA::Funke, o, y, 12, .5f, 24, {255, 246, 160, 255}, .14f, .06f), wackel = std::max(wackel, .26f); return true;
        case EA::VzBefreit: ringsum(FA::Funke, o, y, 12, .4f, 30, {150, 220, 255, 255}, .1f, .07f); return true;
        case EA::VzDraKommt: melden("Ein langer Drache versperrt den Weg!", {255, 140, 180, 255}, 140); return true;
        case EA::VzDraFasst: plus(FA::Ring, o, y, 2, 20, GOLDGELB), ringsum(FA::Stern, o, y, 7, .4f, 26, GOLDGELB, .09f, .05f), sagtEinmal(e.nach.x > .5f ? "Abgelöst!" : "Hab ihn!", o, GOLDGELB); return true;
        case EA::VzDraLos: ringsum(FA::Staub, o, y, 6, .5f, 20, WHITE, .07f, .03f); return true;
        case EA::VzDraTrifft: ringsum(FA::Funke, o, y, 6, .4f, 18, SIG_GRUEN, .1f, .05f); return true;
        case EA::VzSchleife:
            vzSchleifT = 50, ringsum(FA::Stern, o, y, 16, .6f, 44, {255, 130, 190, 255}, .15f, .08f), plus(FA::Ring, o, y, 4.4f, 26, {255, 130, 190, 255}), wackel = std::max(wackel, .24f);
            if (e.wert > .5f) melden(e.wert > 1.5f ? "Schleife ab! Noch zwei!" : "Schleife ab! Noch eine!", {255, 160, 200, 255}, 110);
            return true;
        case EA::VzDraZielt: case EA::VzDraFegt: wackel = std::max(wackel, e.art == EA::VzDraFegt ? .16f : 0.f); return true;
        case EA::VzDraWirft: ringsum(FA::Staub, o, y, 5, .4f, 18, WHITE, .06f, .02f); return true;
        case EA::VzDraMeint: return true;
        case EA::VzDraWeg: melden("Der Weg ist frei!", GOLDGELB, 140); return true;
        case EA::PdZielt: return true;
        case EA::PdSaust: ringsum(FA::Staub, o, .8f, 8, .5f, 20, WHITE, .1f, .03f); return true;
        case EA::PdZuHoch: sagtEinmal("Zu hoch!", o + V2{0, -1}, SIG_GRAU); return true;
        case EA::PdFasst: plus(FA::Ring, o, .6f, 2, 20, GOLDGELB), ringsum(FA::Stern, o, 1.4f, 7, .4f, 26, GOLDGELB, .09f, .05f), sagtEinmal(e.nach.x > .5f ? "Abgelöst!" : "Hab ihn! Draufhauen!", o, GOLDGELB); return true;
        case EA::PdLos: ringsum(FA::Staub, o, .4f, 6, .5f, 22, WHITE, .07f, .03f); if (e.nach.x > .5f) sagtEinmal("Abgerutscht!", o, SIG_GRAU); return true;
        case EA::PdTraf: return true;
        default: return false;
    }
}
static bool vzDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    const bool froh = tut == "jubelt" || tut == "ruft", liegt = tut == "liegt", zittert = tut == "zittert" || tut == "traurig";
    const float hops = froh ? .18f * fabsf(sinf(zeit * 4 + p.x)) : liegt ? -.3f : 0, wackelt = zittert ? .08f * sinf(zeit * 22) : .04f * sinf(zeit * 1.8f + p.x);
    if (wer == "gans") {
        auto& l = stelle(T_VZ_STEHT, p, hops, dreh, 1.05f);
        l.form[3] = wackelt, l.form[1] = liegt ? .82f : 1 + .02f * sinf(zeit * 2.2f + p.x);
        return true;
    }
    if (wer == "gustav") {
        auto& l = stelle(T_VZ_GUSTAV, p, liegt ? -.34f : hops, dreh, 1.35f, liegt ? .22f : 0);
        l.form[3] = wackelt, l.form[1] = (liegt ? .74f : 1) + .025f * sinf(zeit * (liegt ? 1.2f : 2));
        return true;
    }
    if (wer == "goldhelm") {
        stelle(T_VZ_HELM, p, .85f + .05f * sinf(zeit * 2), dreh + .4f * sinf(zeit), 1.25f), leuchte(p, 3, .9f);
        return true;
    }
    if (wer == "papierdrache") return vzDracheLage(p, 1.9f + .12f * sinf(zeit * 2), dreh, 1, -.2f, .12f * sinf(zeit * 1.5f), {}), true;
    return false;
}
