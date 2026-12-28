// 9-5 „Der Steinriese": Opa Granit im Sitzen, seine Hände, der Weg den Arm hinauf und das Minispiel „Dorf in Not". Regeln in src/sim/granit.cpp und src/sim/dorfnot.cpp. Nur für view.cpp, vor hoehle.h
static const Color GTBLAU{140, 236, 255, 255}, GTMOOS{156, 226, 150, 255}, GTSTEIN{186, 172, 224, 255}, GTSTAUB{190, 150, 240, 255}, GTROT{255, 132, 112, 255}, GTHELL{255, 244, 206, 255};
static constexpr float GTSITZT = -2.2f;  // so tief sitzt er im Boden
struct GtHand {
    V2 p;
    float y = 0;
    int form = 0;  // 0 Faust, 1 flach
    float dreh = 0;
};
static std::array<GtHand, 2> gtHand{};
static std::array<float, 2> gtPfropf{1, 1};
static std::array<V2, DN_HAEUSER> gtHausAlt{};  // von hier hebt er das Haus zurück
static float gtNick = 0, gtLacht = 0, gtSieht = 0, gtSchlaf = 0;
static int grPlatz(const Welt& w) {
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].boss == BA::Granit) return int(k);
    return -1;
}
static bool grKaempft(const Welt& w) { return bossDa(w) && w.boss.art == BA::Granit && w.kampf >= 0; }  // unterwegs gibt es keinen Platz, dann schläft er schon
static int dnPlatz(const Welt& w) { return spielPlatz(w, SA::Dorfnot); }
static bool grDa(const Welt& w) { return w.plan.hoehle && (grPlatz(w) >= 0 || dnPlatz(w) >= 0); }
static bool dnInnen(const Welt& w) { return w.spiel.art == SA::Dorfnot && w.kampf >= 0; }
static float dnHoch(const Welt& w, V2 rel) { return -(w.dorfnot.kipp.x * rel.x + w.dorfnot.kipp.z * rel.z) * .15f; }
static float grDeck(const Welt& w, int i) {
    const auto& p = w.sp[size_t(i)];
    const size_t n = size_t(i);
    if (dnInnen(w)) return dnHoch(w, p.pos - w.feldMitte()) + w.hopsBogen(i);
    if (!grKaempft(w)) return 0;
    const auto& z = w.granit;
    if (z.auf[n] > 0) return .35f + z.auf[n] * (GR_HOCH - .35f);
    if (w.hopser.fliegt[n]) return w.hopsBogen(i) + z.fiel[n] * (1 - float(w.hopser.fliegt[n]) / float(std::max(1, w.hopser.dauer[n])));
    return 0;
}
static const char* grPose(const Welt& w, int i) {
    const size_t n = size_t(i);
    if (dnInnen(w)) return w.dorfnot.fertig || w.hopser.fliegt[n] ? "Cheer" : nullptr;
    if (!grKaempft(w)) return nullptr;
    const auto& z = w.granit;
    if (z.fiel[n] > 0) return "Cheer";  // Juhu, hinunter!
    if (z.kitzelt[n]) return "Cheer";
    if (z.auf[n] <= 0) return nullptr;
    return z.stolpert[n] ? "Hit_A" : z.haut[n] ? "2H_Melee_Attack_Chop" : nullptr;
}
static void gtArm(V2 a, float ya, V2 b, float yb, float dick = 1) {
    const V2 d = b - a;
    const float l = laenge(d), hoch = yb - ya;
    auto& s = stelle(T_GT_ARM, a, ya, atan2f(d.x, d.z), 1, -atan2f(hoch, l));
    s.form[0] = s.form[1] = dick, s.form[2] = sqrtf(l * l + hoch * hoch);
}
static V2 gtRumpf(V2 m, V2 hb) { return m + V2{0, -(hb.z + 2.4f)}; }
struct GtHaltung {
    float nick = 0, dreh = 0, lacht = 0, atem = 0, pfropfL = 1, pfropfR = 1;
    int auge = PS_OFFEN;
    bool mund = false;
};
static void gtSitzt(V2 p, float y, float dreh, float gr, const GtHaltung& h) {  // Rumpf und Kopf. nick: nach vorn
    const V2 v = vorn(dreh), q{v.z, -v.x};
    stelle(T_GT_RUMPF, p, y, dreh, gr).form[1] = 1 + .014f * h.atem;
    const float zuckt = .05f * h.lacht, ky = y + gr * (4.35f + .07f * h.atem + zuckt), kg = gr * .95f;
    const V2 k = p + v * (.2f * gr);
    for (int was : {int(T_GT_KOPF), int(h.auge == PS_ZU ? T_PS_AUGEZU : h.auge == PS_BLINZELT ? T_PS_AUGEBLINZELT : T_PS_AUGEAUF), int(h.mund ? T_PS_MUNDAUF : T_PS_MUNDZU)}) stelle(was, k, ky, dreh + h.dreh, kg, h.nick).form[3] = .5f * zuckt;
    for (int s = 0; s < 2; s++)
        if (const float da = s ? h.pfropfR : h.pfropfL; da > .02f) {
            const V2 o = k + q * ((s ? 4.f : -4.f) * gr) + v * (.35f * gr);
            stelle(T_GT_PFROPF, o, ky + 2.85f * gr, dreh + (s ? .3f : -.3f), 1.25f * da * gr);
            if (s) stelle(T_GT_TRIANGEL, o + q * (.5f * gr) + v * .15f, ky + 1.75f * gr, dreh, .62f * gr).form[3] = .25f * sinf(float(ringWelt ? ringWelt->takt : 0) * .3f);
        }
}
static void grBild(const Welt& w) {  // während des Kampfes
    const auto& z = w.granit;
    const auto& b = w.boss;
    const V2 m = w.feldMitte(), hb = w.feldHalb();
    const float T = w.takt;
    const bool frei = b.z == BZ::Befreit, haa = z.niest > 0;
    GtHaltung h;
    h.atem = sinf(T * .05f), h.nick = gtNick, h.dreh = gtSieht, h.lacht = gtLacht * sinf(T * .9f), h.pfropfL = gtPfropf[0], h.pfropfR = gtPfropf[1];
    h.auge = gtSchlaf > .6f ? PS_ZU : gtSchlaf > .2f ? PS_BLINZELT : gtLacht > .4f || haa ? PS_ZU : PS_OFFEN;
    h.mund = haa || gtLacht > .4f || (frei && gtSchlaf < .5f);
    const V2 p = gtRumpf(m, hb);
    gtSitzt(p, GTSITZT, 0, 1, h);
    if (gtSchlaf > .8f) psBuchstaben(p + V2{2.f, 2}, 7.8f, 1.3f, T, .8f, 3);
    for (int k = 0; k < 2; k++) {
        const auto& q = gtHand[size_t(k)];
        const V2 s = m + V2{(k ? 1.f : -1.f) * 4.2f, -(hb.z + 1.6f)};
        const bool steckt = z.z == GR_STECKT && z.hand == k;
        const float zittert = steckt && z.fest < 60 ? .09f * sinf(T * 1.6f) : 0, kichert = steckt ? .05f * gtLacht * sinf(T * 1.1f) : 0;
        if (q.form == 1 && z.wischtT > 0) {  // Der Unterarm liegt quer im Weg, vorn die flache Hand
            const V2 e{q.p.x, z.wo.z - z.breit + .4f}, v{q.p.x, z.wo.z + z.breit - 1.5f};
            const float ruck = z.wischtT < z.wischtAb ? .12f * sinf(T * .9f) : 0;
            gtArm(s, GR_HOCH - .15f, e + V2{ruck, 0}, 1.4f), gtArm(e + V2{ruck, 0}, 1.3f, v + V2{ruck, 0}, 1.2f, .92f);
            stelle(T_GT_FLACH, v + V2{ruck, .5f}, q.y, q.dreh, 1.05f);
            continue;
        }
        if (q.form == 1) {
            gtArm(s, GR_HOCH - .15f, q.p + V2{0, -1.1f}, 1.7f + q.y, .9f), stelle(T_GT_FLACH, q.p, q.y, q.dreh, 1.25f);
            continue;
        }
        const V2 hin = norm(s - q.p);
        if (steckt)
            gtArm(s, GR_HOCH + .1f, w.grGelenk() - hin * .7f, .42f + kichert);
        else
            gtArm(s, GR_HOCH - .15f, q.p + hin * 1.1f, q.y + 1.9f);
        auto& f = stelle(T_GT_FAUST, q.p + V2{zittert, 0}, q.y + kichert, .1f * (k ? -1.f : 1.f), 1);
        f.form[3] = zittert * .6f + kichert;
    }
    for (int k = 0; k < GR_MOOSE; k++) {
        const int platt = z.platt[size_t(k)];
        const V2 o = w.grMoos(k);
        const float wippt = 1 + .04f * sinf(T * .06f + float(k) * 2);
        if (platt) stelle(T_GT_MOOSPLATT, o, 0, 0, 1);
        if (!platt || platt < 40) stelle(T_GT_MOOS, o, 0, float(k) * 1.1f, platt ? 1 - float(platt) / 40 : 1).form[1] = wippt;
        if (const SigTon s = zielTon(w, o); s.s > 0 && !platt) sigAn(lagen.back(), {s.c, .6f * s.s});
    }
    if (z.z == GR_STECKT) {
        const V2 d = w.grGelenk() - w.grSchulter();
        for (float u : z.kiesel) {
            const float weg = (1.05f - u) * laenge(d);
            stelle(T_GT_KIESEL, w.grAufArm(u), .35f + std::clamp(u, 0.f, 1.f) * (GR_HOCH - .35f) + .56f + .12f * fabsf(sinf(weg * 1.4f)), atan2f(d.x, d.z), 1.08f, .5f * sinf(weg * 1.8f));
            float rest = 1e9f;  // Takte, bis er den Nächsten trifft. So lange blinkt er rot, immer schneller
            for (int i = 0; i < MAX_SPIELER; i++)
                if (const float a = z.auf[size_t(i)]; w.sp[size_t(i)].aktiv && a > 0 && a < 1 && a < u) rest = std::min(rest, (u - a) * laenge(d) / 10.6f * TAKT);
            if (rest < 100) sigAn(lagen.back(), sigKnalltTon(rest));
        }
    }
    if (frei && b.t > 50) {  // die Triangel liegt im Moos und klingt ganz leise
        const V2 o = b.von + V2{0, hb.z * .1f};
        const float u = std::min(1.f, float(b.t - 50) / 40);
        stelle(T_GT_TRIANGEL, o, .62f + 5.5f * (1 - u) + .1f * sinf(T * .06f), T * .02f, 1.15f), leuchte(o, 6, 1.2f * u);
    }
    for (auto& f : w.gf)
        if (f.lebt && f.brocken && f.t < f.ansage + 6) {  // was er herunterniest
            const float rest = std::max(0.f, float(f.ansage - f.t));
            if (rest < 26) stelle(T_GB_BROCKEN, f.pos, .35f + rest * .42f, f.nr * 1.3f + T * .1f, 1.1f, T * .09f);
        }
}
static void grWartet(const Welt& w) {  // Vorher schaut er verschlafen herum, danach schläft er
    const int k = grPlatz(w);
    if (k < 0 || dnInnen(w) || grKaempft(w)) return;
    const auto& f = w.plan.kampf[size_t(k)].f;
    const V2 m = f.mitte(), hb = f.halb(), p = gtRumpf(m, hb);
    if (!imBlick(p, 50)) return;
    const float T = w.takt;
    const bool vorbei = w.kampfZahl > k;
    GtHaltung h;
    h.atem = sinf(T * .04f), h.dreh = vorbei ? 0 : .25f * sinf(T * .012f);
    h.auge = vorbei ? PS_ZU : fmodf(T, 260) < 16 ? PS_ZU : fmodf(T, 260) < 60 ? PS_BLINZELT : PS_OFFEN;
    h.pfropfL = h.pfropfR = vorbei ? 0 : 1;
    gtSitzt(p, GTSITZT, 0, 1, h), leuchte(p + V2{-5, 6}, 8, .8f), leuchte(p + V2{5, 6}, 8, .8f);
    if (vorbei) psBuchstaben(p + V2{2.f, 2}, 7.8f, 1.3f, T, .8f, 3);
    for (int s : {-1, 1}) {
        const V2 o = m + V2{float(s) * hb.x * .62f, -(hb.z - 1.7f)}, a = m + V2{float(s) * 4.2f, -(hb.z + 1.6f)};
        gtArm(a, GR_HOCH - .15f, o + norm(a - o) * 1.1f, 1.9f), stelle(T_GT_FAUST, o, 0, -.1f * float(s), 1);
    }
    for (int q = 0; q < GR_MOOSE; q++) stelle(T_GT_MOOS, m + V2{(float(q) - 1) * hb.x * .56f, hb.z * (q == 1 ? .02f : .42f)}, 0, float(q) * 1.1f, 1);
}
// ---------- Dorf in Not ----------
static int dnHausTeil(int a) { return std::array{int(T_GT_HAUS1), int(T_GT_HAUS2), int(T_GT_HAUS3), int(T_GT_HAUS2), int(T_GT_HAUS1)}[size_t(a % 5)]; }
static void dnBild(const Welt& w) {
    const int k = dnPlatz(w);
    if (k < 0) return;
    const auto& f = w.plan.kampf[size_t(k)].f;
    const V2 m = f.mitte();
    if (!imBlick(m, 52)) return;
    const float T = w.takt;
    if (!dnInnen(w)) {  // Von hier geht es hinauf auf seinen Kopf
        stelle(T_GT_PLATTE, m, .14f, 0, 1);
        for (int a = 0; a < DN_HAEUSER; a++) {
            const float q = float(a) * 6.2832f / DN_HAEUSER + .3f;
            stelle(dnHausTeil(a), m + V2{sinf(q) * DN_RX * .45f, cosf(q) * DN_RZ * .45f}, .05f, .3f * sinf(float(a) * 2), .42f);
        }
        return;
    }
    const auto& s = w.dorfnot;
    const float rx = s.kipp.z * .15f, rz = -s.kipp.x * .15f;  // Neigung um die beiden Achsen
    const auto gekippt = [&](Lage& l) { l.kipp = rx, l.form[3] = rz; };
    for (int n = 0; n < 26; n++) {  // Wolken in der Nacht, weit unter ihnen
        const float tief = 12.f + float(n * 29 % 9), x = fmodf(float(n) * 9.7f + T * .012f, 74.f) - 37.f, z = -20.f + float(n * 17 % 36);
        stelle(T_DF_WOLKE, m + V2{x, z}, -tief, 0, 1.6f + .3f * float(n % 5), 0, {120, 124, 196, 255}, .5f);
    }
    stelle(T_GT_PLATTE, m, 0, 0, 1, rx).form[3] = rz;
    const float kg = 2.25f;  // darunter sein Gesicht: Es schaut nach oben
    const V2 kopf = m + V2{-10.8f * s.kipp.x * .15f, -10.8f * s.kipp.z * .15f + 2.8f};
    const bool niest = s.niest && s.z != DN_RUHE, zu = s.fertig > 40 || niest;
    for (int was : {int(T_GT_KOPF), int(zu ? T_PS_AUGEZU : T_PS_AUGEAUF), int(niest ? T_PS_MUNDAUF : T_PS_MUNDZU)}) gekippt(stelle(was, kopf, -13.3f, 0, kg));
    leuchte(m + V2{-6, 7}, 9, .8f), leuchte(m + V2{6, 7}, 9, .8f), leuchte(m, 11, .7f);
    if (s.fertig > 40) psBuchstaben(m + V2{8.f, 5.4f}, -1.f, 1.2f, T, .9f, 3);
    for (int a = 0; a < DN_HAEUSER; a++) {
        const auto& h = s.haus[size_t(a)];
        const float dreh = .35f * sinf(float(a) * 2);
        if (!h.weg) {
            const float eilt = std::min(1.f, laenge(h.v) * .5f);
            auto& l = stelle(dnHausTeil(a), m + h.pos, dnHoch(w, h.pos) + .55f * h.hoch + .04f * eilt * fabsf(sinf(T * .7f + float(a))), dreh, .42f, rx);
            l.form[3] = rz + .05f * eilt * sinf(T * .6f + float(a));
            continue;
        }
        const V2 alt = gtHausAlt[size_t(a)], hand = alt + h.nach * 2.7f;
        const float t = float(130 - h.weg);
        if (h.weg > 30) {  // Es kippt über den Rand, und seine Hand fängt es weich auf
            const float u = std::min(1.f, t / 34), hebt = std::clamp((t - 46) / 50, 0.f, 1.f), y = -4.6f + 5.4f * stGlatt(hebt);
            stelle(T_PS_HAND, m + hand, y - .6f, h.nach.x < -.5f ? PI : 0, .82f).luft = true;
            stelle(dnHausTeil(a), m + alt + h.nach * (2.7f * u), u < 1 ? dnHoch(w, alt) - 4.6f * u * u : y, dreh, .42f, .5f * h.nach.z * sinf(u * PI)).form[3] = -.5f * h.nach.x * sinf(u * PI);
        } else {
            const float u = 1 - float(h.weg) / 30, r = 1 - u;
            stelle(T_PS_HAND, m + hand, .2f - 5 * u * u, h.nach.x < -.5f ? PI : 0, .82f).luft = true;
            stelle(dnHausTeil(a), m + hand * r + h.pos * u, .8f * r + dnHoch(w, h.pos) * u + 2.4f * sinf(PI * u), dreh, .42f);
        }
    }
}
static void grSzene(const Welt& w) {
    if (!grDa(w)) return;
    grWartet(w), dnBild(w);
}
static void grBoden(const Welt& w) {
    if (!grDa(w)) return;
    const float T = w.takt, puls = .5f + .5f * sinf(T * .16f);
    if (dnInnen(w)) {
        const auto& s = w.dorfnot;
        const V2 m = w.feldMitte();
        if (s.fertig) return;
        for (int a = 0; a < DN_HAEUSER; a++) {  // dieses Haus steht schon gefährlich am Rand
            const auto& h = s.haus[size_t(a)];
            if (h.weg) continue;
            const float r = sqrtf(h.pos.x * h.pos.x / (DN_RX * DN_RX) + h.pos.z * h.pos.z / (DN_RZ * DN_RZ));
            kreis(m + h.pos, .1f + dnHoch(w, h.pos), DN_R + .22f, r > .7f ? GTROT : Color{70, 110, 84, 255}, r > .7f ? .14f : .04f, r > .7f ? .1f + .16f * puls : .16f);
        }
        if (s.z == DN_RUHE) return;
        const V2 hin = s.dort * -1.f, q{hin.z, -hin.x};  // Pfeile hinauf: Hierhin
        const float lang = hin.x != 0 ? DN_RX : DN_RZ;
        for (int n = 0; n < 4; n++) {
            const float u = (float(n) + fmodf(T * .03f, 1.f)) / 4, wo = lang * (.18f + .68f * u), a = sinf(PI * u);
            for (float v : {-1.f, 1.f}) {
                const V2 o = hin * wo;
                const float g = lang * .1f;
                viereck(m + o + hin * g, m + o + hin * (g * .1f), m + o - hin * (g * .9f) + q * (v * 1.5f), m + o + q * (v * 1.5f), .14f + dnHoch(w, o), mitA(GTMOOS, .95f * a));
            }
        }
        return;
    }
    if (!grKaempft(w) || !w.bossKampf()) return;
    const auto& z = w.granit;
    const auto& b = w.boss;
    if (b.z == BZ::Angriff && b.angriff == 0 && z.schwebt > 0) {
        const bool moos = w.grMoosBei(z.schatten, 2.1f) >= 0;
        const Color c = z.lockt >= 0 ? SPF[z.lockt] : WHITE;
        kreis(z.schatten, .05f, (1.75f + .4f) * (.6f + .4f * z.schwebt), {34, 24, 52, 255}, .05f, .42f * z.schwebt);
        kreis(z.schatten, .07f, 1.75f + .5f, z.gesperrt ? GTROT : moos ? GTMOOS : c, .14f, 0);
    }
    if (z.z == GR_STECKT) {
        const bool kitzelt = z.wurm || std::any_of(z.kitzelt.begin(), z.kitzelt.end(), [](int k) { return k > 0; });
        if (kitzelt) kreis(w.grDaumen(), .32f, 1.05f + .1f * puls, GTMOOS, .13f, .14f);
        const V2 o = w.grGelenk(), d = norm(w.grSchulter() - o), q{d.z, -d.x};
        const float hell = std::any_of(z.auf.begin(), z.auf.end(), [](float u) { return u > 0; }) ? .45f : 1.f;
        for (int n = 0; n < 3; n++) {  // Pfeile vor dem Handgelenk: hier hinauf
            const float u = fmodf(T * .025f + float(n) / 3, 1.f);
            const V2 a = o - d * (2.1f - 1.9f * u);
            for (float v : {-1.f, 1.f}) viereck(a + d * .55f, a + d * .1f, a - d * .4f + q * (v * .7f), a + d * .05f + q * (v * .7f), .36f, mitA(SIG_GELB, hell * sinf(PI * u)));
        }
    }
}
static void grTakt(const Welt& w) {
    if (!grDa(w)) return;
    const float T = w.takt;
    if (w.takt < 3) gtNick = gtLacht = gtSieht = gtSchlaf = 0, gtPfropf = {1, 1}, gtHand = {};
    if (dnInnen(w)) {
        const auto& s = w.dorfnot;
        for (int a = 0; a < DN_HAEUSER; a++) {
            const auto& h = s.haus[size_t(a)];
            if (h.weg == 0 || h.weg > 60) gtHausAlt[size_t(a)] = h.pos;
            if (!h.weg && laenge(h.v) > .7f && w.takt % 4 == a % 4) plus(FA::Staub, w.feldMitte() + h.pos - norm(h.v) * .8f, .15f + dnHoch(w, h.pos), .4f, 20, {150, 200, 140, 255}, {-h.v.x * .01f, .02f, -h.v.z * .01f});
        }
        if (w.takt % 9 == 0) {  // Sterne ringsum
            const float a = zf() * 6.28f;
            plus(FA::Stern, w.feldMitte() + V2{sinf(a) * 19, cosf(a) * 13 - 3}, -5 + 4 * zf(), .2f + .2f * zf(), 90, GTHELL, {0, 0, 0});
        }
        if (s.fertig && w.takt % 5 == 0) plus(FA::Stern, w.feldMitte() + V2{(zf() - .5f) * 16, (zf() - .5f) * 9}, 1 + 2 * zf(), .4f, 40, w.takt % 2 ? GOLDGELB : GTMOOS, {0, .03f, 0});
        return;
    }
    if (!grKaempft(w)) return;
    const auto& z = w.granit;
    const auto& b = w.boss;
    const V2 m = w.feldMitte(), hb = w.feldHalb();
    const bool frei = b.z == BZ::Befreit;
    const bool kitzelt = z.wurm || std::any_of(z.kitzelt.begin(), z.kitzelt.end(), [](int k) { return k > 0; });
    gtLacht += ((kitzelt && z.z == GR_STECKT ? 1.f : 0.f) - gtLacht) * .12f;
    gtSchlaf += std::clamp((frei && b.t > 130 ? 1.f : 0.f) - gtSchlaf, -.05f, .012f);
    const float holt = z.niest > 0 ? float(z.niest) / 46 : 0, los = z.niest >= 46 ? 1.f : 0.f;
    gtNick += ((los > 0 ? .34f : -.32f * holt) + (frei ? .1f * gtSchlaf : 0) - gtNick) * (los > 0 ? .4f : .12f);
    const V2 hin = z.z == GR_STECKT || z.schwebt > 0 ? w.ge[size_t(b.teil[0])].pos : b.ziel >= 0 ? w.sp[size_t(b.ziel)].pos : m;
    gtSieht += (std::clamp((hin.x - m.x) * .035f, -.4f, .4f) * (frei ? 0.f : 1.f) - gtSieht) * .06f;
    const float rest = frei ? 0 : .35f + .65f * float(b.leben) / float(std::max(1, b.maxLeben));
    for (int k = 0; k < 2; k++) gtPfropf[size_t(k)] += (rest * (z.z == GR_STECKT && z.hand == k && std::any_of(z.haut.begin(), z.haut.end(), [](int q) { return q > 10; }) ? .82f : 1.f) - gtPfropf[size_t(k)]) * .25f;
    for (int k = 0; k < 2; k++) {  // wo jede Hand gerade hingehört
        auto& h = gtHand[size_t(k)];
        GtHand soll{w.grRuht(k), 0, 0, 0};
        float eilig = .13f;
        const float s = k ? 1.f : -1.f;
        if (z.wischtT > 0 && (z.seite > 0) == (k == 0)) {
            const float u = std::clamp(float(z.wischtT - z.wischtAb) / float(std::max(1, z.wischtLang)), 0.f, 1.f);
            soll = {{z.wo.x + z.seite * 2 * (hb.x + 1) * u, z.wo.z}, 0, 1, z.seite > 0 ? 0.f : PI}, eilig = z.wischtT < z.wischtAb ? .22f : 1.f;
        } else if (z.klatschtT > 0) {
            const float zu = float(z.klatschtAb - z.klatschtT), weit = zu > 7 ? GR_KLATSCHT + .3f * (1 - std::min(1.f, zu / 40)) : zu > 0 ? .5f + (GR_KLATSCHT - .5f) * zu / 7 : z.klatschtT - z.klatschtAb < 16 ? .5f : 3.f;
            soll = {z.wo + V2{s * weit, 0}, 0, 1, k ? PI : 0.f}, eilig = zu > 9 ? .2f : 1.f;
            if (zu <= 9 && zu > -16 && laenge(h.p - soll.p) > 6) eilig = .5f;
        } else if (k == z.hand && z.schwebt > 0) {
            float faellt = 99;
            for (auto& f : w.gf)
                if (f.lebt && z.gesperrt && f.form == GF::Kreis && !f.brocken && laenge(f.pos - z.schatten) < .1f) faellt = float(f.ansage - f.t);
            const float hoch = 5.6f + .2f * sinf(T * .12f) + (z.gesperrt ? .9f : 0);
            soll = {z.schatten, hoch * z.schwebt * (faellt < 8 ? powf(std::max(0.f, faellt) / 8, 1.6f) : 1.f), 0, 0}, eilig = faellt < 8 ? 1.f : .3f;
        } else if (k == z.hand && z.z == GR_STECKT)
            soll = {w.ge[size_t(b.teil[0])].pos, -.32f, 0, 0}, eilig = .6f;
        else if (k == z.hand && b.z == BZ::Angriff && b.angriff == 0)
            soll = {w.ge[size_t(b.teil[0])].pos, 0, 0, 0}, eilig = .5f;
        h.p = h.p + (soll.p - h.p) * (laenge(h.p) < .01f ? 1.f : eilig), h.y += (soll.y - h.y) * std::max(eilig, .2f), h.form = soll.form, h.dreh = soll.dreh;
        if (h.form == 1 && z.wischtT > z.wischtAb && w.takt % 2 == 0) plus(FA::Staub, V2{h.p.x, z.wo.z + (zf() * 2 - 1) * z.breit}, .2f, .7f, 24, zf() < .5f ? GTSTEIN : GTMOOS, {-z.seite * .03f, .05f, 0}, zf() * 360);
    }
    if (z.z == GR_STECKT) {
        if (kitzelt && w.takt % 7 == 0) plus(FA::Funke, w.grDaumen() + V2{(zf() - .5f), 0}, .8f + .5f * zf(), .34f, 24, GTHELL, {(zf() - .5f) * .05f, .06f, 0});
        if (w.takt % 70 == 0 && kitzelt) sagtEinmal(w.takt / 70 % 2 ? "Hihihi!" : "Hahaha!", gtRumpf(m, hb) + V2{w.takt / 70 % 2 ? 6.5f : -6.5f, 3}, GTHELL);
        if (z.wurm) plus(FA::Funke, w.grDaumen() + V2{.5f * sinf(T * .3f), .3f * cosf(T * .3f)}, 1.1f + .2f * sinf(T * .5f), .4f, 16, {220, 255, 140, 255});
        if (z.fest < 60 && w.takt % 4 == 0) plus(FA::Staub, w.ge[size_t(b.teil[0])].pos + V2{(zf() - .5f) * 3, (zf() - .5f) * 3}, .2f, .5f, 22, GTMOOS, {0, .06f, 0});
    }
    if (z.niest > 0 && z.niest < 46 && w.takt % 3 == 0) plus(FA::Funke, gtRumpf(m, hb) + V2{(zf() - .5f) * 7, 5 + 3 * zf()}, 5 + 3 * zf(), .35f, 20, GTSTAUB, {0, 0, -.12f});
    if (z.niest >= 46)
        for (int k = 0; k < 3; k++) plus(FA::Staub, gtRumpf(m, hb) + V2{(zf() - .5f) * 3, 3}, 6, .9f, 30, GTSTAUB, {(zf() - .5f) * .3f, .02f, .25f + .15f * zf()});
    if (frei && w.takt % 8 == 0) plus(FA::Stern, b.von + V2{(zf() - .5f) * 4, (zf() - .5f) * 3}, 1 + zf() * 2, .35f, 40, GOLDGELB, {0, .03f, 0});
}
static void grKamera(const Welt& w, V2& ziel, float& weit) {
    if (!grDa(w)) return;
    if (dnInnen(w)) return void((ziel = w.feldMitte() + V2{0, 2.4f}, weit = std::max(weit, 34.f)));
    if (!grKaempft(w)) return;
    const V2 m = w.feldMitte();  // Er und alle Helden sollen immer ganz zu sehen sein
    ziel = {m.x + std::clamp(ziel.x - m.x, -2.5f, 2.5f), m.z - 3.6f}, weit = std::max(weit, 42.5f);
}
static void grZeichen(const Welt& w) {
    if (!grDa(w) || w.wahlZeit || w.gewonnen) return;
    if (dnInnen(w)) {
        const auto& s = w.dorfnot;
        if (w.wellenPause > 0 || (bannerZeit > 0 && bannerOben) || s.fertig) return;
        const int soll = w.dnSoll();
        DrawRectangleRounded({36, 8, 228, 104}, .25f, 8, {40, 30, 62, 200});
        viewText(TextFormat("Runde %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
        viewText(TextFormat("Gehalten: %d von %d", std::min(s.geschafft, soll), soll), 150, 48, 22, WHITE, 1);
        kuStand(float(s.geschafft) / float(std::max(1, soll)), GOLDGELB, 150, 82, 200);
        if (s.z == DN_RUHE) return;
        const V2 o = w.feldMitte() - V2{s.dort.x * DN_RX * .8f, s.dort.z * DN_RZ * .95f};
        const Vector2 m = bildOrt({o.x, 1.4f + dnHoch(w, o - w.feldMitte()), o.z}, kam);
        freiText(w, "Hierhin!", {m.x, m.y - 96}, 44, GTMOOS);
        return;
    }
    if (!grKaempft(w) || !w.bossKampf() || w.boss.z == BZ::Befreit) return;
    const auto& z = w.granit;
    const float lang = std::max(3.f, laenge(w.grSchulter() - w.grGelenk()));
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        const size_t n = size_t(i);
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase) continue;
        const Vector2 m = bildOrt({p.pos.x, 2.7f + grDeck(w, i), p.pos.z}, kam), o{std::clamp(m.x, 110.f, 1170.f), std::clamp(m.y - 14, 190.f, 560.f)};
        const bool quer = viewArt[i] == 2;
        const float hops = 4 * sinf(w.takt * .25f);
        if (z.auf[n] >= 1) {
            tastenRing(o, 0, quer, "auf den Staub hauen!", w.takt, false, 1);
            continue;
        }
        if (z.auf[n] > 0) {
            float nah = 9;
            for (float k : z.kiesel)
                if (const float weit = (k - z.auf[n]) * lang; weit > 0) nah = std::min(nah, weit);
            if (z.stolpert[n]) continue;
            if (nah > 4.2f && p.z != SZ::Luft) viewText("Hinauf!", o.x, o.y + hops, 30, GTBLAU, 1);
            continue;
        }
        if (z.z == GR_STECKT) {
            const bool wer = z.wurm || std::any_of(z.kitzelt.begin(), z.kitzelt.end(), [](int k) { return k > 0; });
            if (z.kitzelt[n]) tastenRing(o, float(z.rest) / float(std::max(1, z.restLang)), quer, "kitzeln, nicht loslassen!", w.takt, false, 0);
            else if (laenge(p.pos - w.grDaumen()) < GR_KITZELT && !wer) tastenRing(o, 0, quer, "Daumen kitzeln: halten!", w.takt, false, 0);
            else if (laenge(p.pos - w.grGelenk()) < 3.4f && z.restLang - z.rest > 5 * TAKT) viewText("Hier hinauf!", o.x, o.y + hops, 30, GTBLAU, 1);
            continue;
        }
        if (z.schwebt > 0 && z.lockt == i) {
            const bool moos = w.grMoosBei(z.schatten, 2.1f) >= 0;
            if (z.gesperrt || moos || w.eigenRatlos() > 25 * TAKT) viewText(z.gesperrt ? "Jetzt weg da!" : moos ? "Gut! Hier warten …" : "Dich meint er! Aufs Moos!", o.x, o.y + (z.gesperrt ? 0 : hops), z.gesperrt ? 36 : 30, z.gesperrt ? GTROT : moos ? GTMOOS : GOLDGELB, 1);
        }
    }
}
static bool dnZeile(const Welt& w) {
    if (w.spiel.art != SA::Dorfnot) return false;
    const auto& s = w.dorfnot;
    viewText(s.fertig            ? "Alles steht! Gute Nacht, Opa Granit!"
             : w.wellenPause > 0 ? "Dorf in Not!"
             : s.niest && s.z != DN_RUHE ? "Haaa … tschi! Schnell dagegen!"
             : w.spiel.runde == 1 ? "Lauft dorthin, wo es hochgeht!"
             : w.spiel.runde == 2 ? "Jetzt auch nach vorn und hinten!"
                                  : "Gleich muss er niesen!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool grDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {  // im Bilderbuch
    if (wer != "granit" || (tut != "steht" && tut != "jubelt" && tut != "wippt")) return false;
    GtHaltung h;
    h.atem = sinf(zeit * 2), h.dreh = .2f * sinf(zeit * .7f), h.mund = tut != "steht";
    h.auge = fmodf(zeit, 4.f) < .3f ? PS_ZU : PS_OFFEN;
    return gtSitzt(p, 0, dreh, .62f, h), true;
}
static bool grEreignis(const Welt& w, const Ereignis& e) {
    if (!grDa(w)) return false;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    const auto brockt = [&](Color c, int n, float weit) { ringsum(FA::Staub, o, .3f, n, .8f, 28, c, weit, .05f); };
    switch (e.art) {
        case EA::GrDroht: sagtEinmal("Bimmel, bimmel … WEG!", gtRumpf(w.feldMitte(), w.feldHalb()) + V2{0, 4}, GTHELL); return true;
        case EA::GrSperrt: plus(FA::Ring, o, .1f, 3, 18, GTROT); return true;
        case EA::GrSaust: wackel = std::max(wackel, e.wert >= 0 ? .3f : .55f), plus(FA::Ring, o, .1f, 5, 22, e.wert >= 0 ? GTMOOS : WHITE), brockt(e.wert >= 0 ? GTMOOS : GTSTEIN, 16, .12f); return true;
        case EA::GrDaneben: sagtEinmal("RUMMS!", o, GTSTEIN); return true;
        case EA::GrSteckt: ringsum(FA::Stern, o, .8f, 12, .4f, 30, GOLDGELB, .11f, .07f), sagtEinmal("Hmpf?", gtRumpf(w.feldMitte(), w.feldHalb()) + V2{0, 4}, GTHELL); return true;
        case EA::GrKichert: ringsum(FA::Funke, o, .8f, 8, .34f, 24, GTHELL, .07f, .06f); return true;
        case EA::GrHoch: plus(FA::Ring, o, .4f, 1.6f, 18, GTBLAU); return true;
        case EA::GrMoos: case EA::GrHaa: case EA::GrHolt: case EA::GrWischt: return true;
        case EA::GrOben: ringsum(FA::Stern, o, GR_HOCH + 1, 8, .36f, 28, GOLDGELB, .08f, .06f); return true;
        case EA::GrHaut:
            ringsum(FA::Staub, o + V2{0, -.5f}, GR_HOCH + 1.6f, 8, .6f, 26, GTSTAUB, .09f, .05f), plus(FA::Ring, o + V2{0, -.4f}, GR_HOCH + 1.4f, 1.3f, 12, WHITE), wackel = std::max(wackel, .08f);
            return true;
        case EA::GrKiesel: return true;
        case EA::GrDrueber: ringsum(FA::Stern, o, grDeck(w, i) + w.sp[size_t(i)].y + .3f, 5, .28f, 20, GOLDGELB, .06f, .05f); return true;
        case EA::GrStolpert: ringsum(FA::Staub, o, grDeck(w, i) + .3f, 8, .45f, 22, GTSTEIN, .07f, .05f), sagtEinmal("Hoppla!", o, SPF[i]); return true;
        case EA::GrLocker: sagtEinmal("Gleich ist sie frei!", o, GTROT); return true;
        case EA::GrHebt: brockt(GTMOOS, 12, .09f), wackel = std::max(wackel, .2f); return true;
        case EA::GrRutscht: sagtEinmal("Huiii!", o, SPF[i]); return true;
        case EA::GrHilft: melden(e.wert > 0 ? "Ein Glühwürmchen kitzelt den Daumen!" : "Ein Glühwürmchen legt Moos unter die Faust!", {220, 255, 140, 255}, 130), ringsum(FA::Funke, o, 1, 14, .4f, 40, {220, 255, 140, 255}, .09f, .06f); return true;
        case EA::GrWischtLos: sagtEinmal("Wuuusch!", V2{w.feldMitte().x, o.z}, WHITE), wackel = std::max(wackel, .15f); return true;
        case EA::GrKlatscht: wackel = std::max(wackel, .4f), plus(FA::Ring, o, .8f, 6, 20, WHITE), ringsum(FA::Funke, o, 1.6f, 14, .5f, 24, GTHELL, .16f, .06f), sagtEinmal("KLATSCH!", o, WHITE); return true;
        case EA::GrTschi: sagtEinmal("HATSCHI!", gtRumpf(w.feldMitte(), w.feldHalb()) + V2{0, 5}, WHITE), wackel = std::max(wackel, .6f); return true;
        case EA::DnRunde: case EA::DnSagt: case EA::DnSchiebt: return true;
        case EA::DnKippt: wackel = std::max(wackel, e.wert > 0 ? .4f : .12f), sagtEinmal(e.wert > 0 ? "HATSCHI!" : w.spiel.runde == 2 ? "Kratz, kratz …" : "Uaaah …", w.feldMitte() + V2{0, 7.4f}, GTHELL); return true;
        case EA::DnHaelt: ringsum(FA::Stern, o, 1, 14, .4f, 34, GOLDGELB, .16f, .07f); return true;
        case EA::DnWeiter: return true;
        case EA::DnFaellt: sagtEinmal("Hoppla! Ich fang es!", o, GTROT), ringsum(FA::Staub, o, .2f, 8, .5f, 24, GTMOOS, .06f, .04f); return true;
        case EA::DnStellt: ringsum(FA::Staub, o, .2f, 10, .45f, 24, GTMOOS, .07f, .04f), sagtEinmal("So!", o, GTHELL); return true;
        case EA::DnFertig: ringsum(FA::Stern, o, 1.5f, 20, .5f, 50, GOLDGELB, .16f, .1f); return true;
        default: return false;
    }
}
static bool grFrei(const LevelPlan& p, float x, float y) {  // hinter dem Platz sitzt er
    for (auto& q : p.kampf)
        if (const V2 m = q.f.mitte(), h = q.f.halb(); (q.boss == BA::Granit && fabsf(x - m.x) < 11.5f && y < m.z - h.z + .8f && y > m.z - h.z - 8) || (q.spiel == SA::Dorfnot && fabsf(x - m.x) < 12 && fabsf(y - m.z) < 7.6f)) return false;
    return true;
}
