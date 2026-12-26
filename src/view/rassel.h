// 7-5: Königin Rasselina, ihre Kinder und die Schlangenkörbe. Regeln in src/sim/rassel.cpp, Bauplan docs/LEVEL-7-5.md. Teil von view.cpp
static const Color RKROT{222, 122, 184, 255}, RKHELL{255, 196, 224, 255}, RKSTAUB{132, 112, 116, 255}, RKWOLKE{198, 178, 190, 255}, KGGRUEN{150, 226, 140, 255};
constexpr float RK_GR = 1.4f;
static float rkHin = 0, rkZuckt = 0;                    // Schwanz: 0 über dem Rücken, 1 bei der Stelle im Boden. rkZuckt: So kräftig rasselt sie gerade
static int rkStich = -999, rkSchnitt = -999;            // wann sie zuletzt zustach und zuschnitt
static std::array<float, 8> kgTanz{};                   // je Korb: so aufrecht wiegt sich die Schlange
static Vector3 rkBogen(Vector3 a, Vector3 b, Vector3 c, float u) {
    const float p = (1 - u) * (1 - u), q = 2 * u * (1 - u), r = u * u;
    return {a.x * p + b.x * q + c.x * r, a.y * p + b.y * q + c.y * r, a.z * p + b.z * q + c.z * r};
}
struct RkHaltung {
    float dreh = 0, y = 0, kipp = 0, roll = 0, hoch = 1, schritt = 0;
    int auge = 1;                                       // 0 zu, 1 wach, 2 müde, 3 schwindlig
    float schere[2] = {0, 0}, offen[2] = {1, 1};        // -1 weit ausgeholt, 1 nach innen geschnappt. offen: links, rechts
    float hin = 0, zuckt = 0, staub = 1;
    V2 ort;
    int kinder = 0;                                     // je Kind ein Bit: sitzt auf dem Rücken
    bool schlaeft = false;
    Toenung t = {WHITE, 0};
};
static void rkKind(V2 p, float y, float dreh, float gr, bool wach, float roll = 0, Toenung t = {WHITE, 0}) {
    stelle(T_RK_KIND, p, y, dreh, gr, 0, t.c, t.s).form[3] = roll;
    stelle(wach ? T_RK_KWACH : T_RK_KZU, p, y, dreh, gr).form[3] = roll;
}
static void rkLage(V2 p, const RkHaltung& h, float T) {
    const float G = RK_GR;
    const V2 vor = vorn(h.dreh), quer{vor.z, -vor.x};
    auto an = [&](float x, float z) { return p + quer * (x * G) + vor * (z * G); };
    for (int s : {-1, 1})
        for (int k = 0; k < 4; k++) {  // acht Beine, sie laufen im Wechsel
            const float w = h.schritt + float(k) * 1.6f + (s > 0 ? PI : 0), hub = std::max(0.f, sinf(w)) * .16f;
            auto& l = stelle(T_RK_BEIN, an(s * .82f, .62f - .42f * float(k)), h.y + (.62f + hub) * G * h.hoch, h.dreh + (s > 0 ? 0 : PI) + s * (.5f - .34f * float(k)) * -1.f + .2f * cosf(w) * (h.schritt > 0), G, 0, h.t.c, h.t.s);
            l.form[1] = h.schlaeft ? .6f : 1;
        }
    auto teil = [&](int was) {
        auto& l = stelle(was, p, h.y, h.dreh, G, h.kipp, h.t.c, h.t.s);
        l.form[1] = h.hoch, l.form[3] = h.roll;
    };
    static const int AUGE[4] = {T_RK_ZU, T_RK_WACH, T_RK_MUEDE, T_RK_WIRR};
    teil(T_RK_LEIB), teil(AUGE[h.auge]);
    stelle(T_RK_KRONE, an(-.12f - 1.5f * h.roll, .22f + 1.6f * h.kipp), h.y + (1.56f * h.hoch + .02f * sinf(T * .1f)) * G, h.dreh, G * 1.15f, h.kipp - .1f, h.t.c, h.t.s).form[3] = .22f + h.roll;
    for (int s : {-1, 1}) {
        const size_t n = size_t(s > 0);
        const float zu = h.schere[n];
        auto& l = stelle(h.offen[n] > .5f ? T_RK_SCHERE_AUF : T_RK_SCHERE_ZU, an(s * .95f, .78f), h.y + (.72f + .35f * std::max(0.f, -zu) + .05f * sinf(T * .08f + s)) * G * h.hoch, h.dreh + s * (.42f - .85f * zu), G * 1.08f, h.schlaeft ? .12f : -.16f - .2f * std::max(0.f, -zu), h.t.c, h.t.s);
        l.form[3] = h.roll;
    }
    // Schwanz: im Bogen über den Rücken zur Rassel. Beim Stich saust sie zum Boden
    const float z = h.zuckt * sinf(T * 1.35f), w = .16f * sinf(T * .045f);
    const V2 wurzel = an(0, -1.75f), hoch = an(w * .4f, -3.1f), ruht = an(w + .26f * z, h.schlaeft ? -3.2f : -1.55f);
    const Vector3 a{wurzel.x, h.y + .85f * G, wurzel.z}, b1{hoch.x, h.y + (h.schlaeft ? 1.5f : 3.5f) * G, hoch.z}, c1{ruht.x, h.y + (h.schlaeft ? .62f : 3.55f) * G + .12f * fabsf(z), ruht.z};
    const float u = h.hin;
    const V2 mitte = p + (h.ort - p) * .35f, zit = quer * (.12f * z);
    const Vector3 b2{mitte.x, 6.1f, mitte.z}, c2{h.ort.x + zit.x, .5f, h.ort.z + zit.z};
    auto misch = [&](Vector3 q, Vector3 r) { return Vector3{q.x + (r.x - q.x) * u, q.y + (r.y - q.y) * u, q.z + (r.z - q.z) * u}; };
    const Vector3 b = misch(b1, b2), c = misch(c1, c2);
    constexpr int GLIED = 11;
    for (int k = 0; k < GLIED; k++) {
        const Vector3 q = rkBogen(a, b, c, float(k) / float(GLIED));
        stelle(T_RK_GLIED, {q.x, q.z}, q.y, h.dreh, G * (1.12f - .055f * float(k)), 0, h.t.c, h.t.s);
    }
    const Vector3 v = rkBogen(a, b, c, .93f);  // Richtung des letzten Stücks
    const V2 r{c.x - v.x, c.z - v.z};
    const float flach = laenge(r), steigt = atan2f(flach, c.y - v.y);
    const float stS = .62f * h.staub;
    auto& l = stelle(T_RK_RASSEL, {c.x, c.z}, c.y, atan2f(r.x, r.z), G * 1.12f * (1 + .1f * h.zuckt), steigt, h.staub > 0 ? RKSTAUB : GOLDGELB, h.staub > 0 ? stS : .12f + .08f * sinf(T * .1f));
    l.form[3] = .3f * z;
    for (int k = 0; k < RK_KINDER; k++) {  // sechs Kinder auf dem Rücken, zwei Reihen
        if (!(h.kinder & (1 << k))) continue;
        const float x = (float(k % 3) - 1) * .5f, zz = -.12f - .5f * float(k / 3);
        const float hopp = h.schlaeft ? 0 : .12f * fabsf(sinf(T * .11f + float(k) * 1.9f));
        rkKind(an(x - 1.2f * h.roll, zz + h.kipp), h.y + (1.42f - .14f * float(k / 3) - .1f * fabsf(x)) * G * h.hoch + hopp, h.dreh + x * .7f + .25f * sinf(T * .05f + float(k)), .92f, !h.schlaeft, .08f * sinf(T * .09f + float(k)));
    }
}
static int rkSitzen(const Welt& w) {
    int b = 0;
    for (int k = 0; k < RK_KINDER; k++) b |= (w.rassel.kind[size_t(k)].z == RK_HUCKE) << k;
    return b;
}
static V2 rkNest(const Kampfplatz& k) { return {k.f.mitte().x + k.f.halb().x * .62f, k.f.a.z + 2.f}; }
static void rkBild(const Welt& w) {
    const auto& b = w.boss;
    const auto& r = w.rassel;
    const float T = w.takt;
    RkHaltung h;
    h.kinder = rkSitzen(w), h.hin = rkHin, h.ort = r.ort, h.zuckt = rkZuckt;
    h.staub = std::max(.25f, 1 - .2f * float(r.geschafft));
    if (b.z == BZ::Befreit) {  // sie schläft, und alle Kinder schlafen auf ihr
        h.dreh = .45f, h.y = -.3f, h.hoch = .92f + .035f * sinf(T * .04f), h.auge = 0, h.schlaeft = true, h.staub = 0, h.kinder = 63, h.hin = 0, h.zuckt = 0;
        h.offen[0] = h.offen[1] = 0;
        return rkLage(b.von, h, T);
    }
    const auto& g = w.ge[size_t(b.teil[0])];
    h.t = toenung(g), h.t.s = std::min(h.t.s, .38f), h.dreh = atan2f(g.blick.x, g.blick.z);
    if (b.z == BZ::Wanken) {
        h.auge = 3, h.roll = .13f * sinf(T * .12f), h.y = -.22f, h.hoch = .94f, h.offen[0] = h.offen[1] = 0;
        return rkLage(g.pos, h, T);
    }
    if (b.z == BZ::Angriff && b.angriff == 1 && b.luft) {  // eingerollt. Die Krone dreht sich darüber
        const float gr = 2.f;
        stelle(T_WU_RAD, g.pos, .72f * gr, h.dreh, gr, fmodf(T * .24f, 2 * PI), Color{226, 96, 164, 255}, .55f);
        stelle(T_RK_KRONE, g.pos, 1.62f * gr + .1f * fabsf(sinf(T * .3f)), T * .2f, RK_GR * 1.15f).form[3] = .2f;
        return;
    }
    h.auge = b.z == BZ::Angriff || b.z == BZ::Wandel ? 1 : 2;
    h.schritt = b.z == BZ::Laeuft ? std::max(.01f, bSchritt * 1.8f) : 0;
    h.hoch = 1 + .02f * sinf(T * .07f);
    if (b.z == BZ::Angriff) {
        if (b.angriff == 1) h.kipp = .2f * stGlatt(float(b.t) / float(std::max(1, b.ansage))), h.y = .1f * fabsf(sinf(T * .5f));  // duckt sich zum Rollen
        if (b.angriff == 2) {
            const float seit = float(w.takt - rkSchnitt);
            for (int s : {-1, 1}) {
                const size_t n = size_t(s > 0);
                const bool dran = r.schnitt == 0 || r.schnitt == -s;
                h.schere[n] = !dran ? 0 : seit < 14 ? 1.15f * std::min(1.f, seit / 3) : -1;
                h.offen[n] = dran && seit < 14 ? 0 : 1;
            }
            h.kipp = seit < 14 ? .14f : -.08f;
        }
        if (b.angriff == 3) {  // tanzt zu ihrem eigenen Takt
            const float seit = float(w.takt - r.schlag);
            h.y = seit < 16 ? .35f * sinf(PI * seit / 16) : 0, h.roll = .07f * sinf(T * .16f), h.schere[0] = h.schere[1] = -.6f;
        }
        if (b.angriff == 4) h.y = .12f * fabsf(sinf(T * .3f));
        if (b.angriff == 0 && r.steckt > 0) h.kipp = -.06f + .05f * sinf(T * .5f), h.schritt = T * .35f, h.y = 0;  // zieht mit allen Beinen
    }
    rkLage(g.pos, h, T);
}
// Kinder unterwegs. Auch, wenn die Königin gerade rollt
static void rkKinderBild(const Welt& w) {
    if (!bossDa(w) || w.boss.art != BA::Rasselina || w.boss.z == BZ::Befreit) return;
    const float T = w.takt;
    for (auto& k : w.rassel.kind) {
        if (k.z == RK_HUCKE) continue;
        const float dreh = atan2f(k.v.x, k.v.z);
        if (k.z == RK_KICHERT) rkKind(k.pos, .18f * fabsf(sinf(T * .35f)), .4f, 1.35f, false, .2f * sinf(T * .5f));
        else if (k.z == RK_KUGEL) stelle(T_RK_KUGEL, k.pos, .48f + k.y, dreh, 1.35f, fmodf(float(k.t) * .16f, 2 * PI));
        else rkKind(k.pos, k.y, dreh, 1.2f, true, .2f * sinf(T * .4f));
    }
}
static void rkWartet(const Welt& w) {  // Vor dem Kampf: Sie wiegt die Kinder, aber keines schläft. Nest und Mobile bleiben bis zum Schluss
    for (int i = 0; i < int(w.plan.kampf.size()); i++) {
        const auto& k = w.plan.kampf[size_t(i)];
        if (k.boss != BA::Rasselina) continue;
        const V2 n = rkNest(k);
        const float T = w.takt;
        if (imBlick(n, 36)) {
            stelle(T_RK_NEST, n, 0, 0, 1);
            const bool ruhe = i < w.kampfZahl || (bossDa(w) && w.boss.z == BZ::Befreit);
            for (int q = 0; q < 6; q++) rkKind(n + V2{(float(q % 3) - 1) * .95f, float(q / 3) * .75f - .35f}, .42f + (ruhe ? 0 : .22f * fabsf(sinf(T * .1f + float(q) * 1.7f))), .3f * (float(q % 3) - 1), .95f, !ruhe, .06f * sinf(T * .08f + float(q)));  // die anderen sechs
            stelle(T_RK_MOBILE, n + V2{0, .1f}, 4.5f, .012f * T, .9f).form[3] = .04f * sinf(T * .05f);
        }
        const V2 p = k.f.mitte() + V2{0, -k.f.halb().z * .3f};
        if (i < w.kampfZahl || bossDa(w) || !imBlick(p, 40)) continue;
        RkHaltung h;
        h.kinder = 63, h.auge = 2, h.roll = .06f * sinf(T * .05f), h.zuckt = rkZuckt, h.ort = p;
        rkLage(p, h, T);
    }
}
// ---------- Schlangenkorb ----------
static void kgSchlange(V2 korb, float gr, Vector3 kopf, Vector3 bogen, float dreh, float kipp, int auge, float hoch, float roll) {
    const Vector3 a{korb.x, .85f * gr, korb.z};
    constexpr int N = 13;
    for (int k = 0; k <= N; k++) {
        const Vector3 q = rkBogen(a, bogen, kopf, float(k) / float(N));
        stelle(T_KG_GLIED, {q.x, q.z}, q.y, dreh, gr * (1.12f - .014f * float(k)));
    }
    auto& l = stelle(T_KG_KOPF, {kopf.x, kopf.z}, kopf.y, dreh, gr * 1.12f, kipp);
    l.form[1] = hoch, l.form[3] = roll;
    auto& m = stelle(auge == 0 ? T_KG_ZU : auge == 1 ? T_KG_WACH : T_KG_WIRR, {kopf.x, kopf.z}, kopf.y, dreh, gr * 1.12f, kipp);
    m.form[1] = hoch, m.form[3] = roll;
}
static void kgBild(const Welt& w) {
    const float T = w.takt, G = 1.4f;
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (q.art != 3 || !imBlick(q.ort, 36)) continue;
        const V2 o = q.ort + V2{0, -2.7f};  // steht hinten an der Wand, die Schlange reicht über den ganzen Gang
        stelle(T_KG_KORB, o, 0, 0, G);
        for (int g = 0; g < 2; g++) {
            const int wer = z.wer[size_t(g)];
            const bool wurm = !g && z.wurm && !z.offen;
            stelle(T_KG_KISSEN, q.griff[g], 0, .3f, 1.15f);
            if (wer >= 0) {  // in der Hand
                const auto& p = w.sp[size_t(wer)];
                stelle(T_KG_FLOETE, p.pos + p.blick * .52f, p.y + 1.02f * p.gross + .03f * sinf(T * .4f), atan2f(p.blick.x, p.blick.z), 1.25f, .5f + .06f * sinf(T * .15f));
            } else
                stelle(T_KG_FLOETE, q.griff[g], wurm ? 1.1f + .1f * sinf(T * .12f) : .42f + .03f * sinf(T * .06f), wurm ? 1.5f : T * .015f, 1.35f, wurm ? .3f : 0, GOLDGELB, wurm ? .25f : .12f + .1f * sinf(T * .1f));
        }
        if (z.offen) {  // schläft, das Kinn auf dem Rand
            stelle(T_KG_DECKEL, o + V2{1.75f, .5f}, .34f, .5f, G, 1.15f);
            const float a = .04f * sinf(T * .04f);
            kgSchlange(o, G, {o.x - .2f, 1.62f + a, o.z + 1.0f}, {o.x + .3f, 2.4f + a, o.z + .3f}, .1f, .25f, 0, 1, .12f);
            continue;
        }
        stelle(T_KG_DECKEL, o + V2{1.75f, .5f}, .34f, .5f, G, 1.15f);
        const float u = kgTanz[k % kgTanz.size()];
        float wen = 0;  // im Weg schaut sie den an, der am nächsten steht
        float nah = 9;
        for (auto& p : w.sp)
            if (p.aktiv)
                if (const float l = laenge(p.pos - q.ort); l < nah) nah = l, wen = std::clamp(atan2f(p.pos.x - q.ort.x, std::max(.2f, p.pos.z - q.ort.z + 1.2f)), -1.35f, 1.35f);
        const float wiegt = sinf(T * .085f);
        Vector3 kopf{q.ort.x + (.75f * wiegt * u), 1.75f + 3.f * u + .08f * sinf(T * .06f), q.ort.z + .9f - 2.9f * u}, bogen{o.x - .5f * wiegt * u, 4.3f - .9f * u, o.z + .9f * (1 - u)};
        float hoch = 1, kipp = .12f * (1 - u);
        if (z.schnapp > 0) {  // Boing! Sie federt vor wie ein Schachtelteufel
            const float s = 1 - float(z.schnapp) / 34, f = expf(-s * 3) * cosf(s * 16);
            if (z.wen >= 0) {
                const V2 d = w.sp[size_t(z.wen)].pos - q.ort;
                kopf.x += std::clamp(d.x, -2.4f, 2.4f) * .55f * fabsf(f);
            }
            kopf.y += .9f * f, hoch = 1 + .35f * f;
        }
        kgSchlange(o, G, kopf, bogen, wen * (1 - u) + .35f * wiegt * u, kipp, u > .6f ? 0 : 1, hoch, .2f * wiegt * u);
    }
}
static void rkBoden(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (q.art != 3 || z.offen || !imBlick(q.ort, 34)) continue;
        for (int g = 0; g < 2; g++) {
            const int i = z.wer[size_t(g)];
            kreis(q.griff[g], .06f, 1.1f + .06f * sinf(T * .12f), i >= 0 ? SPF[i] : GOLDGELB, .12f, i >= 0 ? .4f : .1f);
        }
        const bool frei = z.auf > .5f;  // hier passt sie auf. Grün: Weg frei
        const V2 a{q.ort.x - KORB_R, q.ort.z - 3.2f}, b{q.ort.x + KORB_R, q.ort.z + 3.4f};
        viereck(a, {b.x, a.z}, b, {a.x, b.z}, .05f, mitA(frei ? KGGRUEN : Color{255, 120, 110, 255}, frei ? .22f + .06f * sinf(T * .15f) : .2f));
    }
    if (!bossDa(w) || w.boss.art != BA::Rasselina || !w.bossKampf()) return;
    const auto& r = w.rassel;
    if (w.rkSteckt()) {
        kreis(r.ort, .06f, 1.9f + .08f * sinf(T * .2f), GOLDGELB, .14f, .16f + .06f * sinf(T * .2f));
        if (r.opfer >= 0) kreis(w.sp[size_t(r.opfer)].pos, .07f, .95f + .07f * sinf(T * .3f), {255, 96, 110, 255}, .14f, .16f);  // den schaut sie an
    }
    for (auto& k : r.kind)
        if (k.z == RK_KUGEL) kreis(k.pos, .06f, .62f, {255, 120, 150, 255}, .12f, .22f);
}
static void rkTaktBild(const Welt& w) {
    if (w.takt < 2 || w.takt < rkStich || w.takt < rkSchnitt) rkHin = rkZuckt = 0, rkStich = rkSchnitt = -999, kgTanz = {};  // neues Level
    for (size_t k = 0; k < w.zwei.size() && k < kgTanz.size(); k++) kgTanz[k] += ((w.zwei[k].auf > .5f ? 1.f : w.zwei[k].auf) - kgTanz[k]) * .14f;
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        if (q.art != 3 || !imBlick(q.ort, 26)) continue;
        if (w.zwei[k].wurm && !w.zwei[k].offen && w.takt % 4 == 0) plus(FA::Funke, q.griff[0] + V2{.4f * sinf(w.takt * .1f), .1f}, 1.4f + .2f * cosf(w.takt * .13f), .6f, 20, {220, 255, 140, 255});
        if (w.zwei[k].offen && w.takt % 100 == 0) worte.push_back({"Zzz…", q.ort + V2{.4f, -1.4f}, 0, KGGRUEN});
    }
    const bool kampf = bossDa(w) && w.boss.art == BA::Rasselina && w.boss.z != BZ::Befreit;
    const auto& r = w.rassel;
    bool gleich = kampf && w.boss.z == BZ::Angriff && !w.boss.angriff && (r.steckt > 0 || w.takt - rkStich < 14);
    if (kampf && w.boss.z == BZ::Angriff && !w.boss.angriff)
        for (auto& f : w.gf) gleich |= f.lebt && f.form == GF::Kreis && laenge(f.pos - r.ort) < .1f && f.t < f.ansage && f.ansage - f.t < 6;
    rkHin = std::clamp(rkHin + (gleich ? .2f : -.07f), 0.f, 1.f);
    float soll = 0;
    if (kampf) {
        if (w.boss.angriff == 3 && w.boss.z == BZ::Angriff) soll = w.takt - r.schlag < 14 ? 1.3f : .2f;
        if (r.steckt > 0) soll = r.ruettel > 0 ? .5f + .8f * r.ruettel : .15f;
    } else if (w.plan.gruft && w.boss.z != BZ::Befreit)
        soll = w.takt % 120 < 40 && w.takt % 20 < 12 ? .8f : 0;
    rkZuckt += (soll - rkZuckt) * .3f;
    if (r.ruettel > 0 && kampf && w.takt % 5 == 0) plus(FA::Staub, r.ort + V2{zf() - .5f, zf() - .5f}, .5f, .5f + .5f * r.ruettel, 30, RKWOLKE, {(zf() - .5f) * .06f, .05f, (zf() - .5f) * .06f}, zf() * 360);
    if (kampf && w.boss.luft && w.takt % 2 == 0) plus(FA::Staub, w.ge[size_t(w.boss.teil[0])].pos, .2f, .8f, 28, STEINSAND, {(zf() - .5f) * .05f, .03f, (zf() - .5f) * .05f}, zf() * 360);
    if (bossDa(w) && w.boss.art == BA::Rasselina && w.boss.z == BZ::Befreit && w.boss.t > 60 && w.takt % 80 == 0) worte.push_back({"Zzz…", w.boss.von + V2{1.f, 0}, 0, RKHELL});
}
static void rkTasten(const Welt& w) {
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
        const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 20, 190.f, 560.f)};
        const bool quer = viewArt[i] == 2;
        if (w.kampf < 0) {
            for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++)
                if (const auto& q = w.plan.zwei[k]; q.art == 3 && !w.zwei[k].offen)
                    for (V2 g : q.griff)
                        if (laenge(p.pos - g) < 1.6f) tastenRing(o, 0, quer, "flöten: halten!", w.takt, false, 0);
            continue;
        }
        if (!w.bossKampf() || w.boss.art != BA::Rasselina || !w.rkSteckt()) continue;
        if (i == w.rassel.opfer) viewText("Sie schaut dich an!", o.x, o.y + 4 * sinf(float(w.takt) * .15f), 28, {255, 150, 150, 255}, 1);
        else if (laenge(p.pos - w.rassel.ort) < RK_GREIFT) tastenRing(o, w.rassel.ruettel, quer, "rütteln: halten!", w.takt, false, 0);
    }
}
static bool rkDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer != "rasselina") return false;
    RkHaltung h;
    const float T = zeit * 60;
    h.dreh = dreh, h.kinder = 63, h.ort = p;
    if (tut == "liegt" || tut == "schlaeft") h.y = -.3f, h.hoch = .92f + .035f * sinf(T * .04f), h.auge = 0, h.schlaeft = true, h.staub = 0, h.offen[0] = h.offen[1] = 0;
    else h.auge = 2, h.staub = 0, h.roll = .06f * sinf(T * .05f), h.zuckt = fmodf(zeit, 2) < .7f ? .8f : 0;
    return rkLage(p, h, T), true;
}
static bool rkEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    static const Color NOTE[8] = {{255, 214, 90, 255}, {255, 150, 170, 255}, {150, 226, 140, 255}, {140, 200, 255, 255}, {255, 180, 110, 255}, {206, 176, 246, 255}, {120, 220, 214, 255}, {255, 236, 190, 255}};
    switch (e.art) {
        case EA::KorbFloete: plus(FA::Ring, o, 1.2f, .9f, 26, NOTE[int(e.nach.x) & 7]), plus(FA::Stern, o, 1.6f, .45f, 40, NOTE[int(e.nach.x) & 7], {.02f * sinf(e.nach.x), .05f, -.03f}); return true;
        case EA::KorbBoing: ringsum(FA::Stern, o, 1.2f, 8, .4f, 28, KGGRUEN, .09f, .06f), sagtEinmal("Boing!", o, KGGRUEN), wackel = std::max(wackel, .18f); return true;
        case EA::KorbVorbei: ringsum(FA::Stern, o, 1, 7, .36f, 30, SPF[i], .06f, .08f), sagtEinmal("Vorbei!", o, SPF[i]); return true;
        case EA::RkSticht: rkStich = w.takt, ringsum(FA::Staub, o, .2f, 14, .8f, 28, STEINSAND, .1f, .05f), wackel = std::max(wackel, .3f); return true;
        case EA::RkSteckt: sagtEinmal("Steckt fest!", o, GOLDGELB), ringsum(FA::Stern, o, .8f, 6, .4f, 30, GOLDGELB, .05f, .08f); return true;
        case EA::RkLos: sagtEinmal("Plopp!", o, RKHELL), ringsum(FA::Staub, o, .2f, 10, .7f, 28, STEINSAND, .08f, .06f); return true;
        case EA::RkPackt: plus(FA::Ring, o, .4f, 1.8f, 16, SPF[i]); return true;
        case EA::RkMerkt: sagtEinmal("Hey! Finger weg!", w.ge[size_t(w.boss.teil[0])].pos, {255, 150, 150, 255}); return true;
        case EA::RkRuettelt: ringsum(FA::Staub, o, .8f, 8, .7f, 34, RKWOLKE, .08f, .07f); return true;
        case EA::RkStaub:
            for (int k = 0; k < 3; k++) ringsum(FA::Staub, o, .6f + .5f * k, 14, 1.5f, 60, RKWOLKE, .09f + .03f * k, .06f);
            ringsum(FA::Stern, o, 1, 12, .5f, 44, GOLDGELB, .1f, .1f), sagtEinmal("Rassel, rassel!", o, GOLDGELB), wackel = std::max(wackel, .45f);
            return true;
        case EA::RkHilft: melden("Zischel zieht mit!", KGGRUEN, 110), ringsum(FA::Funke, o, 1, 12, .5f, 36, KGGRUEN, .07f, .06f); return true;
        case EA::RkRollt: ringsum(FA::Staub, o, .2f, 16, 1, 32, STEINSAND, .12f, .05f), sagtEinmal("Und los!", o, RKHELL); return true;
        case EA::RkPrallt:
            if (e.wert > .5f) return plus(FA::Ring, o, .3f, 1.1f, 12, RKHELL), true;
            ringsum(FA::Staub, o, .3f, 14, .9f, 30, STEINSAND, .11f, .05f), plus(FA::Ring, o, .1f, 3, 16, WHITE), wackel = std::max(wackel, .4f);
            return true;
        case EA::RkSchere: rkSchnitt = w.takt, plus(FA::Ring, o, .8f, 1.8f, 12, WHITE), sagtEinmal("Schnapp!", o, RKHELL), wackel = std::max(wackel, .15f); return true;
        case EA::RkTakt: sagtEinmal(int(e.wert) % 2 ? "Tschk!" : "Tschaka!", o, GOLDGELB), plus(FA::Ring, o, 3.6f, 1.6f, 16, GOLDGELB), wackel = std::max(wackel, .2f); return true;
        case EA::RkKind: sagtEinmal(int(e.wert) ? "Hui!" : "Mama, wir auch!", o, RKHELL); return true;
        case EA::RkKindAutsch: sagtEinmal("Ups!", o, RKHELL), ringsum(FA::Stern, o, .6f, 6, .32f, 24, RKHELL, .07f, .05f); return true;
        case EA::RkKichert: sagtEinmal("Hihihi!", o, RKHELL), ringsum(FA::Stern, o, .8f, 8, .36f, 32, SPF[i], .06f, .08f); return true;
        case EA::ZweiOffen:
            if (e.nach.x < 2.5f) return false;
            melden("Zischel ist eingeschlafen. Alle vorbei!", KGGRUEN, 130), ringsum(FA::Stern, o, 1, 14, .5f, 44, KGGRUEN, .09f, .09f);
            return true;
        case EA::ZweiWurm:
            if (!w.plan.gruft) return false;
            melden("Ein Glühwürmchen flötet für euch!", {220, 255, 140, 255}, 130), ringsum(FA::Funke, o, 1, 12, .4f, 40, {220, 255, 140, 255}, .06f, .05f);
            return true;
        default: return false;
    }
}
