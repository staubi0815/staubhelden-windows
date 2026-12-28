// 8-3: Knarz, das schlafwandelnde Haus. Seine Riesenfüße, sein Körper mit vier Beinen, die Stube und der Wecker Rappel. Regeln in src/sim/haus.cpp, Bauplan docs/LEVEL-8-3.md. Teil von view.cpp
static const Color KZLILA{206, 170, 236, 255}, KZTRAUM{170, 200, 255, 255}, KZMATSCH{150, 140, 104, 255}, KZHOLZ{214, 176, 130, 255};
constexpr float KZ_GR = 1.3f, KZ_HOCH = 2.35f;          // so groß ist er, so hoch schwebt der Bauch über dem Boden
static float kzTief = 0, kzAus = 0, kzMaul = 0;         // 1: sitzt, die Balken mit den Kordeln sind draußen, die Tür steht offen
static float kzBlende = 0;                              // 1: alles dunkel
static bool kzInnen = false;                            // so stand es im letzten Takt
static int kzRappelt = -999, kzPlumpst = -999, kzPlatt[MAX_SPIELER] = {-999, -999, -999, -999};
static bool hsInnen(const Welt& w) { return bossDa(w) && w.boss.art == BA::Knarz && w.knarz.innen; }
static void kzBein(Vector3 a, Vector3 b, float r, Toenung t = {WHITE, 0}) {  // ein Stück Ringelsocke von a nach b
    const Vector3 d{b.x - a.x, b.y - a.y, b.z - a.z};
    const float l = std::max(.05f, sqrtf(d.x * d.x + d.y * d.y + d.z * d.z));
    stelle(T_HB_SOCKE, {a.x, a.z}, a.y, atan2f(d.x, d.z), r, acosf(std::clamp(d.y / l, -1.f, 1.f)), t.c, t.s).form[1] = l / r;
}
struct KzHaltung {
    float dreh = 0, hoch = KZ_HOCH, kipp = 0, roll = 0, atem = 0, maul = 0, aus = 0, zug = 0;
    bool wach = false, tuer = false;
    std::array<V2, 4> fuss{};
    std::array<float, 4> y{}, muede{};
    int schlaf = 0;                                     // je Fuß ein Bit
    Toenung t = {WHITE, 0}, gelb = {WHITE, 0};          // gelb: der steckende Fuß
    int dran = -1;
};
static V2 kzPlatz(V2 p, int k) { return p + V2{k % 2 ? 1.9f : -1.9f, k < 2 ? 1.5f : -.9f}; }
static void kzLage(V2 p, const KzHaltung& h) {
    const float G = KZ_GR;
    const V2 v = vorn(h.dreh), q{v.z, -v.x};
    auto teil = [&](int was) {
        auto& l = stelle(was, p, h.hoch, h.dreh, G, h.kipp, h.t.c, h.t.s);
        l.form[1] = 1 + .035f * h.atem, l.form[3] = h.roll;
    };
    teil(T_HB_LEIB), teil(h.wach ? T_HB_WACH : T_HB_ZU);
    if (h.maul > .05f) {
        auto& l = stelle(T_HB_GAEHN, p, h.hoch + .4f * G * (1 - h.maul), h.dreh, G, h.kipp, h.t.c, h.t.s);
        l.form[1] = h.maul, l.form[3] = h.roll;
    }
    for (int k = 0; k < 4; k++) {
        const bool schlaeft = h.schlaf & (1 << k);
        const float s = k % 2 ? 1.f : -1.f, z = k < 2 ? .75f : -.7f;
        const V2 huefte = p + q * (s * 1.05f * G) + v * (z * G), f = h.fuss[size_t(k)];
        const Vector3 a{huefte.x, h.hoch + .25f, huefte.z}, c{f.x, h.y[size_t(k)] + .3f, f.z};
        const V2 m = (huefte + f) * .5f + q * (s * (.45f + .5f * std::max(0.f, 1 - h.hoch / KZ_HOCH))) + v * .25f;
        const Vector3 b{m.x, std::max(.35f, (a.y + c.y) * .5f + .35f), m.z};
        const Toenung t = k == h.dran && h.gelb.s > 0 ? h.gelb : schlaeft ? Toenung{KZTRAUM, .4f} : h.muede[size_t(k)] > 0 ? Toenung{KZTRAUM, .4f * h.muede[size_t(k)]} : Toenung{WHITE, 0};
        kzBein(a, b, 1.05f, t), kzBein(b, c, .95f, t);
        stelle(T_HB_KNIE, {b.x, b.z}, b.y, h.dreh, 1.f, 0, t.c, t.s);
        stelle(T_HB_FUSS, f, h.y[size_t(k)], h.dreh + s * .3f, G * 1.25f, 0, t.c, t.s).form[3] = schlaeft ? s * .22f : 0;
    }
    if (h.aus > .02f)
        for (int s = 0; s < 2; s++) {
            const float si = s ? 1.f : -1.f, dach = h.hoch + 2.4f * G, x = 4.1f * h.aus;
            stelle(T_HB_AUSLEGER, p + V2{0, 1.3f}, dach, s ? 0 : PI, 1).form[0] = x;
            const float griff = 1.55f - .5f * h.zug + .04f * sinf(w_haus * 3 + float(s)), oben = dach - .1f;
            const V2 o = p + V2{si * x, 1.3f};
            auto& l = stelle(T_HB_SCHNUR, o, oben, 0, 1);
            l.form[1] = std::max(.1f, oben - griff);
            stelle(T_HB_QUASTE, o, griff, w_haus + float(s), 1.35f, 0, GOLDGELB, .1f + .08f * sinf(w_haus * 4)).form[3] = .12f * sinf(w_haus * 2 + float(s) * 2);
        }
}
static float kzRest(const Welt& w, V2 o) {  // so viele Takte, bis es an dieser Stelle rumst
    float r = 99;
    for (auto& f : w.gf)
        if (f.lebt && f.form == GF::Kreis && f.t <= f.ansage && laenge(f.pos - o) < .1f) r = std::min(r, float(f.ansage - f.t));
    return r;
}
// ---------- Riesenfüße ----------
static void stapfBild(const Welt& w) {
    if (w.plan.stapf.empty()) return;
    for (auto& f : w.plan.stapf)  // überall seine Spuren, auch schon davor
        for (int k = 0; k < 16; k++) {
            const V2 o{f.a.x - 14 + k * 3.3f, f.mitte().z - 1.f + (k % 2 ? 1.9f : -1.9f) + .5f * sinf(k * 1.7f + f.a.x)};
            if (o.x < f.b.x + 3 && imBlick(o, 34) && w.begehbar(o, .9f)) stelle(T_HB_SPUR, o, .028f, -PI / 2 + .2f * sinf(float(k) * 2.3f), 1.2f, 0, {96, 112, 92, 255}, .55f);
        }
    for (auto& s : w.stapf.tritt) {
        if (s.t < 0) continue;
        const float rest = float(s.ansage - s.t), seit = float(s.t - s.ansage);
        const float y = rest > 0 ? 17 * std::pow(std::min(1.f, rest / 15), 1.4f) : seit < 24 ? -.12f * expf(-seit * .25f) : 17 * std::pow((seit - 24) / 14, 1.6f);
        if (y > 16.5f) continue;
        const float dreh = s.richtung < 0 ? -PI / 2 : PI / 2, G = 2.35f;
        const V2 hinten = vorn(dreh) * -.35f;
        auto& l = stelle(T_HB_FUSS, s.ort + hinten, y, dreh, G);
        if (rest <= 0 && seit < 8) l.form[1] = .7f + .04f * seit, l.form[0] = l.form[2] = 1.12f - .015f * seit;
        const Vector3 a{s.ort.x + hinten.x, y + .7f, s.ort.z}, b{a.x + 1.6f * float(s.richtung), y + 17, s.ort.z + (s.links ? 1.2f : -1.2f)};
        kzBein(a, b, 2.2f);
    }
}
static void stapfBoden(const Welt& w) {  // der Schatten wächst
    for (auto& s : w.stapf.tritt) {
        if (s.t < 0 || s.t > s.ansage + 26) continue;
        const float u = std::min(1.f, float(s.t) / float(s.ansage));
        kreis(s.ort, .045f, .5f + 1.35f * u, {24, 18, 40, 255}, .5f, .2f + .4f * u);
    }
}
// ---------- Rappel ----------
static void rpLage(V2 p, float y, float dreh, float gr, int auge, float hau, float kipp = 0, float roll = 0, float stauch = 0, Toenung t = {WHITE, 0}) {  // auge: 0 wach, 1 wirr, 2 froh
    auto teil = [&](int was) {
        auto& l = stelle(was, p, y, dreh, gr, kipp, t.c, t.s);
        l.form[1] = 1 - stauch, l.form[0] = l.form[2] = 1 + .5f * stauch, l.form[3] = roll;
    };
    teil(T_RP_LEIB), teil(auge == 0 ? T_RP_WACH : auge == 1 ? T_RP_WIRR : T_RP_FROH);
    const V2 v = vorn(dreh);  // der Hammer sitzt oben zwischen den Glocken
    const float h = 2.15f * gr * (1 - stauch);
    auto& l = stelle(T_RP_HAMMER, p + v * (h * sinf(kipp)), y + h * cosf(kipp), dreh, gr, kipp, t.c, t.s);
    l.form[3] = roll + hau;
}
static void stubeBild(const Welt& w) {
    const auto& b = w.boss;
    const auto& z = w.knarz;
    const V2 m = w.feldMitte();
    const float T = w.takt, G = .92f;
    stelle(T_HB_STUBE, m, 0, 0, 1).luft = true;
    for (int s : {-1, 1})  // zwei Sessel stehen hinten unter den Fenstern
        stelle(T_HB_SESSEL, m + V2{s * 3.f + .4f, -6.5f}, 0, -s * .3f, .9f).form[3] = .05f * z.kipp;
    for (auto& f : w.gf) {
        if (!f.lebt) continue;
        if (f.sessel) {
            const float u = std::clamp(float(f.t - f.ansage) / float(std::max(1, f.dauer)), 0.f, 1.f), ruck = f.t < f.ansage ? .1f * sinf(T * .9f) : 0;
            const V2 o = f.pos + (f.nach - f.pos) * u;
            stelle(T_HB_SESSEL, o + V2{ruck, 0}, .05f * fabsf(sinf(T * .5f)), atan2f(f.nach.x - f.pos.x, 0) + .25f * sinf(T * .12f + f.pos.z), 1.05f).form[3] = f.wirkt() ? .1f * sinf(T * .4f) : 0;
        } else if (f.form == GF::Zeiger) {
            const float a = f.winkel(f.t), auf = std::min(1.f, float(f.t) / float(f.ansage)), ende = zeigerEnde(w, f, vorn(a)) - .3f;
            const float l = std::max(1.f, (ende - 1) * auf);
            stelle(T_RP_ZEIGER, f.pos, .06f + .05f * fabsf(sinf(T * .4f)), a, 1).form[2] = l;
            stelle(T_RP_SPITZE, f.pos + vorn(a) * l, .06f, a, 1);
        }
    }
    if (b.z == BZ::Befreit) return rpLage(b.von.x == 0 ? m : w.ge[size_t(b.teil[0])].pos, 0, 0, G, 2, 0, 0, .05f * sinf(T * .05f));
    const auto& g = w.ge[size_t(b.teil[0])];
    const Toenung t = zielHaut(w, toenung(g));
    const float dreh = atan2f(g.blick.x, g.blick.z), rappelt = std::max(0.f, 1 - float(w.takt - kzRappelt) / 40);
    const float hau = (.35f + .3f * rappelt) * sinf(T * 1.4f) * (rappelt > 0 || (b.z == BZ::Laeuft && w.takt % 60 < 14) ? 1.f : 0.f);
    if (z.ruecken) return rpLage(g.pos, .62f, dreh, G, 1, .4f * sinf(T * .9f), -1.35f, .16f * sinf(T * .5f), 0, t);  // strampelt
    if (b.z == BZ::Wanken) return rpLage(g.pos, 0, dreh, G, 1, 0, .1f * sinf(T * .1f), .16f * sinf(T * .13f), 0, t);
    if (b.luft) {
        float rest = kzRest(w, b.nach), ganz = std::max(1.f, rest + float((b.t - 1) % 1000));
        for (auto& f : w.gf)
            if (f.lebt && f.form == GF::Kreis && laenge(f.pos - b.nach) < .1f) ganz = float(f.ansage);
        const float u = std::clamp(1 - rest / ganz, 0.f, 1.f);
        return rpLage(g.pos, 2.6f * sinf(PI * u), dreh, G, 0, .3f * sinf(T), .25f * cosf(PI * u), 0, -.12f, t);
    }
    const float seit = float(w.takt - kzPlumpst), stauch = .3f * expf(-seit * .22f) * cosf(seit * .5f);
    const float hopst = b.z == BZ::Laeuft ? .16f * fabsf(sinf(T * .22f)) : 0;
    rpLage(g.pos, hopst, dreh, G, 0, hau, 0, b.z == BZ::Laeuft ? .1f * sinf(T * .22f) : .05f * rappelt * sinf(T * 1.8f), stauch, t);
}
// ---------- Knarz ----------
static void kzBild(const Welt& w) {
    const auto& b = w.boss;
    const auto& z = w.knarz;
    const float T = w.takt;
    if (z.innen) return stubeBild(w);
    KzHaltung h;
    h.atem = sinf(T * .06f);
    if (b.z == BZ::Befreit) {  // sitzt im Moos und schläft endlich
        h.hoch = 0, h.dreh = -.3f, h.atem = sinf(T * .035f);
        const V2 v = vorn(h.dreh), q{v.z, -v.x};
        for (int k = 0; k < 4; k++) h.fuss[size_t(k)] = b.von + q * ((k % 2 ? 1.f : -1.f) * (k < 2 ? 1.3f : 2.9f)) + v * (k < 2 ? 2.7f : 1.1f);
        kzLage(b.von, h);
        return rpLage(b.von + V2{3.9f, 1.9f}, 0, -.4f, .8f, 2, 0, 0, .04f * sinf(T * .05f));
    }
    const auto& g = w.ge[size_t(b.teil[0])];
    h.t = zielHaut(w, toenung(g)), h.t.s = std::min(h.t.s, .38f);
    if (const auto& u = z.fuss[size_t(z.dran)]; u.z == KZF_STECKT) {
        const SigTon s = zielTon(w, u.ort);
        h.dran = z.dran, h.gelb = {s.c, s.s};
        if (b.teil[1] >= 0 && w.ge[size_t(b.teil[1])].blitz > 0) h.gelb = {WHITE, .8f};
    }
    h.hoch = KZ_HOCH * (1 - kzTief) + .06f * h.atem, h.aus = kzAus, h.zug = z.zug, h.maul = kzMaul;
    const bool steht = b.z != BZ::Wanken;
    for (int k = 0; k < 4; k++) {
        const auto& u = z.fuss[size_t(k)];
        auto& y = h.y[size_t(k)];
        h.fuss[size_t(k)] = u.ort, h.muede[size_t(k)] = u.z == KZF_STECKT || u.z == KZF_DA ? u.muede : 0;
        if (u.z == KZF_HEBT) {
            const float rest = kzRest(w, u.nach);
            y = rest < 7 ? 3.f * rest / 7 : std::min(3.f, float(u.t) * .22f);
            h.kipp = .05f * (k < 2 ? -1.f : 1.f), h.roll = .07f * (k % 2 ? 1.f : -1.f);
        } else if (u.z == KZF_STECKT)
            y = -.16f + .05f * fabsf(sinf(T * .5f)) * float(u.t % 60 > 34), h.roll = .03f * sinf(T * .3f);
        else if (u.z == KZF_SCHLAEFT)
            h.schlaf |= 1 << k;
        else if (b.z == BZ::Laeuft)
            y = .4f * std::max(0.f, sinf(bSchritt * 1.3f + float(k == 0 || k == 3 ? 0 : PI)));
        else if (b.z == BZ::Angriff && b.angriff == 2)
            y = 1.1f * std::max(0.f, sinf(T * .19f + float(k == 0 || k == 3 ? 0 : PI)));
    }
    if (b.z == BZ::Laeuft) h.roll = .035f * sinf(bSchritt * 1.3f);
    if (b.z == BZ::Angriff && b.angriff == 1) h.roll = .11f * sinf(T * .9f);
    if (b.z == BZ::Angriff && b.angriff == 2) h.roll = .07f * sinf(T * .19f), h.hoch += .15f * fabsf(cosf(T * .19f));
    if (b.z == BZ::Zieht) h.roll = .05f * sinf(T * .1f) + .07f * float((z.hielt[1] >= 0) - (z.hielt[0] >= 0)), h.hoch -= z.zug * KZ_HOCH * .85f;
    if (b.z == BZ::Wandel) h.kipp = .22f * stGlatt(std::min(1.f, float(b.t) / 60));
    if (!steht) {  // sitzt, die Beine von sich gestreckt
        for (int k = 0; k < 4; k++) h.fuss[size_t(k)] = h.fuss[size_t(k)] + V2{(k % 2 ? .9f : -.9f), k < 2 ? 1.2f : .2f} * kzTief;
        const int rest = b.dauer - b.t;
        h.atem *= 1.6f;
        if (rest < 34) h.roll = .08f * sinf(T * 1.3f);  // der Wecker rappelt
    }
    h.wach = b.z == BZ::Wanken && b.dauer - b.t < 20;
    kzLage(g.pos, h);
}
static void kzWartet(const Welt& w) {  // schon von weitem zu sehen: Knarz steht da und schnarcht
    for (int i = 0; i < int(w.plan.kampf.size()); i++) {
        const auto& k = w.plan.kampf[size_t(i)];
        const V2 p = k.f.mitte() + V2{0, -k.f.halb().z * .3f};
        if (k.boss != BA::Knarz || i < w.kampfZahl || bossDa(w) || !imBlick(p, 44)) continue;
        KzHaltung h;
        h.atem = sinf(w.takt * .05f), h.hoch += .12f * h.atem, h.roll = .045f * sinf(w.takt * .03f);
        for (int f = 0; f < 4; f++) h.fuss[size_t(f)] = kzPlatz(p, f);
        kzLage(p, h);
    }
}
static void hsBild(const Welt& w) {
    if (w.plan.stapf.empty()) return;
    w_haus = w.takt * .03f;
    if (hsInnen(w)) return;
    stapfBild(w), kzWartet(w);
}
static void hsBoden(const Welt& w) {
    if (w.plan.stapf.empty()) return;
    stapfBoden(w);
    if (!bossDa(w) || w.boss.art != BA::Knarz || !w.bossKampf() || w.knarz.innen) return;
    const float T = w.takt;
    const auto& z = w.knarz;
    if (const auto& u = z.fuss[size_t(z.dran)]; u.z == KZF_STECKT) {
        kreis(u.ort, .05f, 1.75f, KZMATSCH, .3f, .5f);
    }
    if (w.kzWackelt())
        for (int s = 0; s < 2; s++) {
            if (const int wer = z.hielt[size_t(s)]; wer >= 0) kreis(w.kzKordel(s), .06f, 1.15f + .07f * sinf(T * .15f), SPF[wer], .14f, .4f);  // frei: gelb, zielBoden
        }
}
static void hsTakt(const Welt& w) {
    if (w.plan.stapf.empty()) return void(kzInnen = false);
    if (w.takt < 3) kzTief = kzAus = kzMaul = kzBlende = 0, kzRappelt = kzPlumpst = -999, kzInnen = false, std::fill(std::begin(kzPlatt), std::end(kzPlatt), -999);
    const bool da = bossDa(w) && w.boss.art == BA::Knarz;
    const auto& b = w.boss;
    const auto& z = w.knarz;
    auto zu = [](float& x, float soll, float tempo) { x += std::clamp(soll - x, -tempo, tempo); };
    zu(kzTief, da && b.z == BZ::Wanken && b.dauer - b.t > 12 ? 1.f : 0.f, b.z == BZ::Wanken ? .09f : .06f);
    zu(kzAus, da && b.z == BZ::Zieht ? 1.f : 0.f, .05f);
    zu(kzMaul, da && !z.innen && (b.z == BZ::Wanken || b.z == BZ::Wandel) ? 1.f : 0.f, .05f);
    // Hinein und hinaus: kurz dunkel, dann ist man da
    const bool gleich = da && ((b.z == BZ::Wandel && !z.innen && b.t > 72) || (b.z == BZ::Befreit && z.innen && b.t > 62));
    zu(kzBlende, gleich ? 1.f : 0.f, gleich ? .06f : .035f);
    const bool innen = da && z.innen;
    if (innen != kzInnen) kSprung = true, kzBlende = 1, kzInnen = innen;
    if (innen || kzBlende > .01f) dunkel += std::clamp((innen ? .12f : w.plan.nacht) - dunkel, -.05f, .05f);
    if (!da) {
        for (auto& k : w.plan.kampf)
            if (const V2 p = k.f.mitte() + V2{1.5f, -k.f.halb().z * .3f}; k.boss == BA::Knarz && w.kampfZahl < int(w.plan.kampf.size()) && w.takt % 110 == 40 && imBlick(p, 26)) sagtEinmal(w.takt / 110 % 2 ? "Schnaaarch …" : "Püüüh …", p, NBWEISS);
        return;
    }
    const V2 o = w.ge[size_t(b.teil[0])].pos;
    if (b.z == BZ::Befreit && !z.innen && w.takt % 90 == 0) worte.push_back({"Zzz…", b.von + V2{1.4f, -.6f}, 0, KZTRAUM});
    if (b.z == BZ::Befreit || innen) {
        if (innen && w.takt - kzRappelt < 30 && w.takt % 4 == 0) plus(FA::Ring, o, 2.f, 1.2f, 12, GOLDGELB);
        if (innen && std::fabs(z.kipp) > .5f && w.takt % 5 == 0) plus(FA::Staub, w.feldMitte() + V2{(zf() - .5f) * 17, (zf() - .5f) * 11}, .1f, .4f, 26, KZHOLZ, {z.kipp * .09f, .01f, 0}, zf() * 360);
        return;
    }
    for (int k = 0; k < 4; k++)
        if (z.fuss[size_t(k)].z == KZF_SCHLAEFT && (w.takt + k * 23) % 92 == 0 && b.z != BZ::Wanken) worte.push_back({"Zzz…", z.fuss[size_t(k)].ort, 0, KZTRAUM});
    if (b.z == BZ::Laeuft && w.takt % 130 == 70) worte.push_back({w.takt / 130 % 2 ? "Schnaaarch …" : "Püüüh …", o + V2{1.6f, -1.4f}, 0, NBWEISS});
    if (b.z == BZ::Angriff && b.angriff == 1 && w.takt % 3 == 0) plus(FA::Staub, o + V2{(zf() - .5f) * 4, 0}, 5.5f, .5f, 34, {178, 122, 176, 255}, {(zf() - .5f) * .1f, -.08f, .03f}, zf() * 360);
}
static void hsKamera(const Welt& w, V2& ziel, float& weit) {
    if (!w.plan.stapf.empty() && bossDa(w) && w.boss.art == BA::Knarz && w.knarz.innen) ziel = w.feldMitte() + V2{0, -.4f}, weit = 31;
    else if (w.kzWackelt()) weit = std::max(weit, 31.f);
}
static float hsSchief(const Welt& w) { return !w.plan.stapf.empty() && w.knarz.innen && bossDa(w) ? w.knarz.kipp * .11f : 0; }
// ---------- Tasten und Texte ----------
static void hsZeichen(const Welt& w) {
    if (w.plan.stapf.empty()) return;
    if (!w.wahlZeit && !w.gewonnen && bossDa(w) && w.boss.art == BA::Knarz && w.bossKampf() && !w.knarz.innen) {
        const auto& z = w.knarz;
        if (const auto& u = z.fuss[size_t(z.dran)]; u.z == KZF_STECKT) {
            const Vector2 m = bildOrt({u.ort.x, 1.9f, u.ort.z}, kam);
            if (w.eigenRatlos() > 25 * TAKT) viewText("Hau drauf!", m.x, m.y - 40 + 3 * sinf(w.takt * .2f), 30, GOLDGELB, 1);
            kuStand(std::clamp(u.muede, 0.f, 1.f), KZTRAUM, m.x, m.y, 120);
        }
        for (const auto& u : z.fuss)  // wieder frei, aber schon müde: Was ihr geschafft habt, bleibt
            if (u.z == KZF_DA && u.muede > .05f) {
                const Vector2 m = bildOrt({u.ort.x, 1.9f, u.ort.z}, kam);
                kuStand(std::min(1.f, u.muede), KZTRAUM, m.x, m.y, 80);
            }
        if (w.kzWackelt())
            for (int s = 0; s < 2; s++) {
                const V2 k = w.kzKordel(s);
                const Vector2 m = bildOrt({k.x, 3.1f, k.z}, kam);
                const int wer = z.hielt[size_t(s)], drueben = z.hielt[size_t(1 - s)];
                if (wer < 0 && drueben >= 0 && w.eigenRatlos() > 12 * TAKT) viewText("Hier fehlt jemand!", m.x, m.y - 30 + 4 * sinf(w.takt * .2f), 30, GOLDGELB, 1);
                for (int i = 0; i < MAX_SPIELER; i++) {
                    const auto& p = w.sp[size_t(i)];
                    if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei || laenge(p.pos - k) > KZ_GREIFT || (wer >= 0 && wer != i)) continue;
                    const Vector2 o{std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y + 24, 190.f, 560.f)};
                    tastenRing(o, z.zug, viewArt[i] == 2, wer == i ? (drueben >= 0 || z.wurm ? "festhalten!" : "Allein geht es nicht!") : "ziehen: halten!", w.takt, false, 0);
                }
            }
    }
    if (kzBlende > .01f) DrawRectangle(0, 0, 1280, 720, {22, 16, 34, (unsigned char)(255 * std::min(1.f, kzBlende))});
}
static void hsFigur(const Welt& w, int i, Auftrag& a) {  // platt wie ein Pfannkuchen, dann ploppt er wieder auf
    const float t = float(w.takt - kzPlatt[i]);
    if (t < 0 || t > 44) return;
    const float k = t < 26 ? 1.f : std::max(0.f, 1 - (t - 26) / 6) - (t > 32 ? .25f * expf(-(t - 32) * .25f) * cosf((t - 32) * .8f) : 0);
    a.form[1] = 1 - .86f * k, a.form[0] = a.form[2] = 1 + .5f * k;
}
static bool hsDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    const float T = zeit * 60;
    if (wer == "rappel") {
        const bool froh = tut == "jubelt" || tut == "steht", liegt = tut == "liegt";
        return rpLage(p, liegt ? .55f : tut == "jubelt" ? .2f * fabsf(sinf(zeit * 6)) : 0, dreh, .85f, liegt ? 1 : froh ? 2 : 0, froh || liegt ? 0 : .5f * sinf(T * 1.1f), liegt ? -1.35f : 0, froh ? .04f * sinf(zeit * 3) : .07f * sinf(T * .9f)), true;
    }
    if (wer != "knarz") return false;
    w_haus = zeit * 1.8f;
    KzHaltung h;
    h.dreh = dreh, h.atem = sinf(zeit * 2.1f);
    const V2 v = vorn(dreh), q{v.z, -v.x};
    const bool sitzt = tut == "schlaeft" || tut == "liegt";
    if (sitzt) h.hoch = 0;
    for (int k = 0; k < 4; k++) {
        const float s = k % 2 ? 1.f : -1.f;
        h.fuss[size_t(k)] = sitzt ? p + q * (s * (k < 2 ? 1.3f : 2.9f)) + v * (k < 2 ? 2.7f : 1.1f) : p + q * (s * 1.9f) + v * (k < 2 ? 1.5f : -.9f);
        if (!sitzt) h.y[size_t(k)] = .7f * std::max(0.f, sinf(zeit * 3 + float(k == 0 || k == 3 ? 0 : PI)));
    }
    if (!sitzt) h.roll = .06f * sinf(zeit * 3);
    return kzLage(p, h), true;
}
static bool hsEreignis(const Welt& w, const Ereignis& e) {
    if (w.plan.stapf.empty()) return false;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto matsch = [&](V2 q, int n, float gr, float weg) { ringsum(FA::Staub, q, .2f, n, gr, 30, KZMATSCH, weg, .06f), ringsum(FA::Funke, q, .2f, n / 2, .3f, 26, {150, 200, 214, 255}, weg * 1.2f, .11f); };
    switch (e.art) {
        case EA::StapfKommt: melden("Achtung, Knarz läuft über euch hinweg!", KZLILA, 130); return true;
        case EA::StapfTritt: matsch(o, 14, .9f, .11f), plus(FA::Ring, o, .1f, 3, 16, WHITE), sagtEinmal(e.wert < .5f ? "Tapp!" : "Tapp, tapp!", o, KZLILA), wackel = std::max(wackel, .28f); return true;
        case EA::StapfPlatt:
            if (e.wert >= 0) kzPlatt[i] = w.takt, sagtEinmal("Platt!", o, SPF[i]);
            else ringsum(FA::Stern, o, .5f, 6, .4f, 28, GOLDGELB, .08f, .06f);
            return true;
        case EA::StapfGaehnt: melden("Uuuaaah …", KZLILA, 70); return true;
        case EA::KzHebt: return true;
        case EA::KzStampft: matsch(o, 14, .9f, .11f), plus(FA::Ring, o, .1f, 2.8f, 16, WHITE), wackel = std::max(wackel, .32f); return true;
        case EA::KzSteckt: sagtEinmal("Steckt fest!", o, GOLDGELB); return true;
        case EA::KzMuede: ringsum(FA::Funke, o, .8f, 6, .4f, 26, KZTRAUM, .05f, .06f); return true;
        case EA::KzSchlaeft:
            ringsum(FA::Stern, o, .8f, 12, .5f, 44, KZTRAUM, .08f, .09f);
            sagtEinmal(e.nach.x < e.nach.z ? "Eingeschlafen!" : "Knarz wackelt!", o, KZTRAUM);
            return true;
        case EA::KzLos: sagtEinmal("Plopp!", o, KZMATSCH), matsch(o, 10, .7f, .08f); return true;
        case EA::KzWackelt: return true;  // das Schild oben und das Häkchen sagen es schon
        case EA::KzFasst: plus(FA::Ring, o, 1.2f, 1.4f, 16, SPF[i]); return true;
        case EA::KzBeide: sagtEinmal("Hau ruck!", o, GOLDGELB), ringsum(FA::Stern, o, 3.4f, 8, .4f, 30, GOLDGELB, .07f, .05f); return true;
        case EA::KzZieht: sagtEinmal("Knaaarz …", o, KZHOLZ), wackel = std::max(wackel, .08f); return true;
        case EA::KzHilft: melden("Funzel zieht mit!", IRRFARBE[2], 120), ringsum(FA::Funke, o, 1.4f, 14, .5f, 40, IRRFARBE[2], .07f, .06f); return true;
        case EA::KzWach: melden("Ein Fuß ist wieder aufgewacht!", {255, 176, 150, 255}, 110); return true;
        case EA::KzSitzt:
            for (int k = 0; k < 2; k++) ringsum(FA::Staub, o, .2f, 18, 1.2f, 40, KZMATSCH, .12f + .05f * k, .05f);
            sagtEinmal("Uff! Knarz sitzt!", o, GOLDGELB), wackel = std::max(wackel, .5f);
            return true;
        case EA::KzWecker: melden("Rrrring!", GOLDGELB, 50), ringsum(FA::Stern, o, 3, 10, .4f, 24, GOLDGELB, .1f, .04f); return true;
        case EA::KzSchuettelt: sagtEinmal("Klapper, klapper!", o, KZLILA), wackel = std::max(wackel, .15f); return true;
        case EA::KzGeht: sagtEinmal("Schnaaarch …", o, NBWEISS); return true;
        case EA::KzTapp: wackel = std::max(wackel, .16f); return true;
        case EA::KzHinein: melden("Ihr seid in seiner Stube!", GOLDGELB, 120), kzRappelt = w.takt; return true;
        case EA::KzHuepft: plus(FA::Staub, o, .1f, .9f, 20, KZHOLZ, {0, .02f, 0}), sagtEinmal("Boing!", o, {140, 220, 230, 255}); return true;
        case EA::KzPlumps: kzPlumpst = w.takt, plus(FA::Ring, o, .1f, 2.4f, 16, WHITE), ringsum(FA::Staub, o, .1f, 10, .6f, 24, KZHOLZ, .09f, .03f), wackel = std::max(wackel, .2f); return true;
        case EA::KzRuecken: sagtEinmal("Hilfe, umgekippt!", o, GOLDGELB), ringsum(FA::Stern, o, .8f, 8, .4f, 34, GOLDGELB, .06f, .08f); return true;
        case EA::KzHoch: kzRappelt = w.takt, sagtEinmal("Rrring!", o, {140, 220, 230, 255}); return true;
        case EA::KzZeiger: return true;  // das rote Schild oben sagt schon alles
        case EA::KzTick: sagtEinmal(e.wert < .5f ? "Tick!" : "Tack!", o, WHITE); return true;
        case EA::KzKippt: melden(e.wert > 0 ? "Alles rutscht nach rechts!" : "Alles rutscht nach links!", KZLILA, 90); return true;
        case EA::KzSessel: sagtEinmal("Rumpel!", o, KZHOLZ), wackel = std::max(wackel, .14f); return true;
        case EA::KzRuht: ringsum(FA::Staub, o, .2f, 20, 1.2f, 44, KZMATSCH, .12f, .04f), wackel = std::max(wackel, .3f); return true;
        default: return false;
    }
}
