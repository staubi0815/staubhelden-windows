// 9-3 „Die Grube": Loren, Weichen, Fracht, Karrenmaulwürfe und Bohrmaschine Berta. Regeln in src/sim/grube.cpp und src/sim/berta.cpp. Nur für view.cpp, vor hoehle.h
static const Color GBGELB{255, 214, 110, 255}, GBROT{255, 132, 112, 255}, GBGRUEN{170, 244, 150, 255}, GBSTEIN{164, 150, 202, 255}, GBERDE{150, 126, 170, 255};
constexpr float GB_GLEIS = .16f, GB_LORE = 1.36f, GB_BERTA = 1.12f;
static float gbDreht = 0, gbFels = 0;                      // so weit hat sich der Bohrer gedreht. So lange ist der Felsen schon weg
static std::array<float, BT_GLOCKEN> gbNeigt{};            // 1: verbogen
static bool gbDa(const Welt& w) { return !w.plan.gleis.empty(); }
static float gbLaengs(V2 d) { return atan2f(-d.z, d.x); }  // Drehung für Teile, die entlang x gebaut sind
static int gbPlatz(const Welt& w) {
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].boss == BA::Berta) return int(k);
    return -1;
}
static float gbDeck(const Welt& w, int i) { return gbDa(w) && w.fracht.wer == i ? .62f + GB_GLEIS : 0; }
static const char* gbPose(const Welt& w, int i) {
    if (!gbDa(w)) return nullptr;
    if (w.fracht.wer == i) return w.fracht.z == FR_ROLLT ? "Cheer" : "Sit_Chair_Idle";
    return nullptr;
}
static void gbSchienen(V2 a, V2 b) {
    const V2 d = norm(b - a);
    const float lang = laenge(b - a), dreh = gbLaengs(d);
    const int n = std::max(1, int(lang / 2 + .5f));
    for (int k = 0; k < n; k++)
        if (const V2 o = a + d * ((float(k) + .5f) * lang / float(n)); imBlick(o, 24)) stelle(T_LR_GLEIS, o, GB_GLEIS, dreh, 1).form[0] = lang / float(n) / 2;
}
static Lage& gbLore(V2 p, float y, V2 d, float voll, float schaukelt) {
    const float dreh = gbLaengs(d);
    if (voll > 0) stelle(T_GB_FUHRE, p, y + GB_GLEIS, dreh, GB_LORE, 0).form[3] = schaukelt;
    auto& l = stelle(T_LR_LORE, p, y + GB_GLEIS, dreh, GB_LORE);
    l.form[3] = schaukelt;
    return l;
}
static void gbHebel(V2 p, float neigt, Color c) {
    stelle(T_GB_HEBELFUSS, p, 0, 0, 1.15f);
    stelle(T_GB_HEBELGRIFF, p, .42f, 0, 1.25f, 0, c, .25f).form[3] = neigt;
}
static void gbWeiche(V2 p, V2 d, Color c, float klack) { stelle(T_GB_PFEIL, p, GB_GLEIS + .12f + .3f * klack, gbLaengs(d), 1.35f, 0, c, .55f); }
static float gbHinten(const Welt& w, const GleisPlan& q) {  // die hintere Kante des Bodens an diesem Gleis
    float z = 0;
    for (auto& f : w.plan.boden)
        if (q.a.x > f.a.x && q.a.x < f.b.x) z = std::min(z, f.a.z);
    return z;
}
static void gbGleise(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.gleis.size() && k < w.plan.gleis.size(); k++) {
        const auto& q = w.plan.gleis[k];
        const auto& g = w.gleis[k];
        if (!imBlick(q.mitte(), 44)) continue;
        gbSchienen(q.a, q.weiche ? q.w : q.b);
        if (q.weiche) {
            gbSchienen(q.w, q.b), gbSchienen(q.w, q.c);
            const float klack = float(g.klack) / 20;
            gbWeiche(q.w, norm((g.ab ? q.c : q.b) - q.w), g.ab ? GBGRUEN : GBGELB, klack);
            gbHebel(q.hebel, (g.ab ? -.55f : .55f) * (1 - 2 * klack * (klack > .5f)), g.ab ? GBGRUEN : WHITE);
        }
        const V2 schild{q.a.x + 2.2f, gbHinten(w, q) + .7f};  // hier klingelt es
        stelle(T_GB_SCHILD, schild, g.z ? .06f * fabsf(sinf(T * .5f)) : 0, 0, 1.2f, 0, g.z ? GOLDGELB : WHITE, g.z ? .3f + .3f * sinf(T * .4f) : 0).form[3] = g.z ? .1f * sinf(T * .7f) : 0;
        if (g.z) leuchte(schild, 4, 1);
        const auto ende = [&](V2 o, V2 innen) {  // hinten ein Stollen, vorn ein Loch im Boden
            const V2 d = norm(innen - o);
            if (d.z > .3f) stelle(T_GB_TOR, o + d * .4f, 0, atan2f(d.x, d.z), 1.25f);
            else stelle(T_LOCH, o + d * .6f, .03f, 0, 1.5f, 0, {150, 140, 190, 255});
        };
        ende(q.a, q.weiche ? q.w : q.b), ende(q.b, q.weiche ? q.w : q.a);
        if (q.weiche) ende(q.c, q.w);
        if (g.s >= 0) {
            const float lang = q.lang(g.fest), vor = std::min(g.s + .4f, lang), zur = std::max(0.f, vor - .8f);
            const V2 o = q.ort(g.s, g.fest), d = norm(q.ort(vor, g.fest) - q.ort(zur, g.fest));
            const float rand = std::min(g.s, lang - g.s), tief = std::clamp(1 - rand / 1.6f, 0.f, 1.f);
            gbLore(o, -1.5f * tief + .03f * fabsf(sinf(T * .7f)), d, 1, .05f * sinf(T * .45f)), leuchte(o, 4.5f, .9f);
        }
    }
}
static void gbFracht(const Welt& w) {
    const float T = w.takt;
    const auto& f = w.fracht;
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (q.art != 7 || !imBlick(q.griff[0] + V2{13, 0}, 48)) continue;
        gbSchienen(q.griff[0] + V2{-1, 0}, q.griff[1] + V2{1, 0});
        const V2 ast = norm(V2{1, -1});
        for (int j = 0; j < FR_WEICHEN; j++) {
            const V2 o = q.griff[0] + V2{w.frWeicheBei(j), 0};
            const bool haelt = z.offen || z.wurm || w.frHaelt(int(k), j) >= 0;
            gbSchienen(o + ast * .5f, o + ast * 3.9f);
            stelle(T_GB_HEU, o + ast * 4.6f, 0, float(j) * 2.1f, f.z == FR_LIEGT && f.weiche == j ? 1.3f + .1f * sinf(T * .5f) * std::max(0.f, 1 - f.t / 20.f) : 1.25f);
            gbWeiche(o, haelt ? V2{1, 0} : ast, haelt ? GBGRUEN : GBROT, 0);
            gbHebel(w.frHebel(int(k), j), haelt ? -.6f : .5f, haelt ? GBGRUEN : WHITE);
        }
        const V2 o = z.offen ? q.griff[1] : w.frOrt(int(k));
        const bool ab = !z.offen && (f.z == FR_FALSCH || f.z == FR_LIEGT);
        const float rollt = !z.offen && (f.z == FR_ROLLT || f.z == FR_FALSCH || f.z == FR_HEIM) ? 1.f : 0.f;
        gbLore(o, .02f * rollt * fabsf(sinf(T * .6f)), ab ? ast : V2{1, 0}, 0, ab && f.z == FR_LIEGT ? .22f : .03f * rollt * sinf(T * .4f)), leuchte(o, 4.5f, .8f);
        if (!z.offen) {
            const float zittert = f.z == FR_ROLLT && f.s > 21 ? .03f * sinf(T * 1.1f) : 0;
            stelle(T_GB_FELS, q.ort + V2{zittert, 0}, 0, 0, 1.25f);
        } else if (gbFels < 70)  // Rums! Er fliegt in Stücken davon
            for (int s = 0; s < 11; s++) {
                const float w2 = s * 2.4f, u = gbFels / 34, weit = (1.2f + .28f * (s % 4)) * std::min(u, 1.4f) * 1.8f, hoch = std::max(-.1f, .8f + (3.2f + .5f * (s % 3)) * u - 4.6f * u * u);
                stelle(T_GB_TRUEMMER, q.ort + V2{fabsf(cosf(w2)) * weit * 1.2f, sinf(w2) * weit}, hoch, w2 + u * 3, (1.1f - .1f * (s % 3)) * std::clamp((70 - gbFels) / 24, 0.f, 1.f), u * 4);
            }
    }
}
// ---------- Karrenmaulwurf ----------
static void gbMaulwurf(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    const float T = w.takt + i * 17, dreh = atan2f(g.blick.x, g.blick.z), mal = 1.18f, neu = g.z == GZ::Entsteht ? std::min(1.f, g.t / 34.f) : 1;
    const Toenung t = toenung(g);
    const V2 v = g.blick, quer{v.z, -v.x};
    const float y = -1.6f * (1 - neu);
    float kipp = 0, wippt = 0, roll = 0;
    if (g.zahl == 0) wippt = .05f * fabsf(sinf(T * .16f)), roll = .05f * sinf(T * .16f);
    if (g.zahl == 1) kipp = -.12f, roll = .04f * sinf(T * 1.1f), wippt = .05f * fabsf(sinf(T * .6f));
    if (g.zahl == 2) kipp = .3f, wippt = .09f * fabsf(sinf(T * .7f));
    if (g.z == GZ::Betaeubt) roll = .08f * sinf(T * .2f);
    const bool sitzt = g.zahl == 3;
    auto teil = [&](int was, V2 o, float hoch, float k, float r) { stelle(was, o, hoch, dreh, mal, k, t.c, t.s).form[3] = r; };
    if (sitzt) {  // auf dem Hosenboden, die Karre liegt daneben und die Steine kullern
        const float u = std::min(1.f, g.t / 12.f), auf = g.dauer - g.t < 40 ? .06f * sinf(T * .8f) : 0;
        teil(T_GB_MW_LEIB, g.pos, -.08f + .5f * sinf(u * PI) * (u < 1), -.3f, auf + .06f * sinf(T * .12f)), teil(T_GB_MW_WIRR, g.pos, -.08f + .5f * sinf(u * PI) * (u < 1), -.3f, auf + .06f * sinf(T * .12f));
        stelle(T_GB_KARRELEER, g.pos + v * .35f + quer * (.55f * u), .55f * u, dreh + .3f * u, mal, 0, t.c, t.s).form[3] = -1.75f * u;
        for (int s = 0; s < 4; s++) stelle(T_GB_TRUEMMER, g.pos + v * (1.3f + .35f * s * u) + quer * (.9f * u + .4f * sinf(s * 2.f)), .22f, s * 1.3f, .5f);
        return;
    }
    teil(T_GB_MW_LEIB, g.pos, y + wippt, kipp, roll), teil(g.z == GZ::Betaeubt ? T_GB_MW_WIRR : T_GB_MW_ZU, g.pos, y + wippt, kipp, roll);
    teil(T_GB_KARRE, g.pos, y + .5f * wippt, g.zahl == 1 ? .05f * sinf(T * .9f) : 0, roll * .6f);
}
static bool gbTierBild(const Welt& w, int i) { return w.ge[size_t(i)].art == Art::Maulwurf ? gbMaulwurf(w, i), true : false; }
// ---------- Berta ----------
struct GbHaltung {
    float dreh = 0, tief = 0, kipp = 0, roll = 0, bebt = 0, gluht = 0, brummel = 0;
    int auge = T_GB_BT_WACH;
    bool brille = false;
    Toenung t = {WHITE, 0};
};
static void gbBerta(V2 p, const GbHaltung& h, float gr, float T) {
    const V2 v = vorn(h.dreh), q{v.z, -v.x};
    const float y = -3.9f * h.tief * gr + h.bebt * sinf(T * 1.3f);
    if (h.tief > .97f) return;
    for (int was : {int(T_GB_BT_LEIB), h.auge}) stelle(was, p, y, h.dreh, gr, h.kipp, h.t.c, h.t.s).form[3] = h.roll;
    stelle(T_GB_BT_KLAPPE, p, y, h.dreh, gr, h.kipp, h.gluht > 0 ? Color{255, 190, 90, 255} : h.t.c, h.gluht > 0 ? .25f + .3f * h.gluht : h.t.s).form[3] = h.roll;
    const float ks = sinf(h.kipp), kc = cosf(h.kipp);  // alles kippt um den Boden
    auto vor = [&](float hoch, float weit) { return p + v * ((weit * kc + hoch * ks) * gr); };
    auto auf = [&](float hoch, float weit) { return y + (hoch * kc - weit * ks) * gr; };
    stelle(T_GB_BOHRER, vor(1.42f, .42f), auf(1.42f, .42f), h.dreh, gr, h.kipp, h.t.c, h.t.s).form[3] = gbDreht;
    stelle(h.brille ? T_GB_BRUMMELBRILLE : T_GB_BRUMMEL, vor(2.1f, -.55f) - q * (.1f * gr), auf(2.1f, -.55f) + .05f * fabsf(sinf(T * .1f)), h.dreh + h.brummel, .98f * gr, 0, h.t.c, h.t.s);
}
static void gbGlocken(const Welt& w, V2 m, V2 halb) {  // ohne laufenden Kampf stehen sie genauso da
    const float T = w.takt;
    const bool kampf = w.boss.art == BA::Berta && bossDa(w);
    for (int k = 0; k < BT_GLOCKEN; k++) {
        const V2 o = kampf ? w.btGlocke(k) : k == 0 ? m + V2{-halb.x * .48f, 1.3f - halb.z} : k == 1 ? m + V2{halb.x * .48f, 1.3f - halb.z} : k == 2 ? m + V2{1.3f - halb.x, halb.z * .3f} : m + V2{halb.x - 1.3f, halb.z * .3f};
        const float dreh = k < 2 ? 0 : k == 2 ? PI / 2 : -PI / 2, krumm = gbNeigt[size_t(k)];
        const auto& q = w.berta.glocke[size_t(k)];
        const float ton = kampf ? float(q.ton) / 26 : 0;
        stelle(T_GB_RAHMEN, o, 0, dreh, 1.05f).form[3] = .16f * krumm;
        const float hell = kampf && !q.verbogen ? .12f + .08f * sinf(T * .1f + k) + .4f * ton : 0;
        stelle(krumm > .5f ? T_GB_GLOCKEPLATT : T_GB_GLOCKE, o, 2.2f - .12f * krumm, dreh, 1.12f, .5f * ton * sinf(T * .6f), krumm > .5f ? WHITE : GOLDGELB, krumm > .5f ? 0 : hell).form[3] = .3f * krumm;
        leuchte(o, 3.4f, krumm > .5f ? .25f : .7f + ton);
    }
}
static void gbBoss(const Welt& w) {
    const int k = gbPlatz(w);
    if (k < 0 || !imBlick(w.plan.kampf[size_t(k)].f.mitte(), 48)) return;
    const V2 m = w.plan.kampf[size_t(k)].f.mitte(), halb = w.plan.kampf[size_t(k)].f.halb();
    gbGlocken(w, m, halb);
    const float T = w.takt;
    GbHaltung h;
    if (!(w.boss.art == BA::Berta && bossDa(w))) {  // vorher tuckert sie vor sich hin, danach schläft sie am Rand
        const bool vorbei = w.kampfZahl > k;
        h.bebt = vorbei ? 0 : .02f, h.auge = vorbei ? T_GB_BT_ZU : T_GB_BT_WACH, h.brille = vorbei, h.brummel = vorbei ? 0 : .5f * sinf(T * .03f), h.dreh = vorbei ? .5f : 0;
        const V2 o = vorbei ? V2{m.x + 6, m.z - halb.z + 3} : m + V2{0, -1};
        return gbBerta(o, h, GB_BERTA, T), leuchte(o + V2{0, 2}, 5, .8f);
    }
    const auto& b = w.boss;
    const auto& z = w.berta;
    const auto& g = w.ge[size_t(b.teil[0])];
    h.dreh = atan2f(g.blick.x, g.blick.z), h.tief = z.tief, h.t = toenung(g), h.bebt = .02f;
    if (b.z == BZ::Befreit) h.auge = T_GB_BT_ZU, h.bebt = 0, h.brille = true, h.t = {WHITE, 0}, h.dreh = .4f;
    else if (w.btSteckt()) {
        const int noch = b.dauer - b.t;
        h.auge = T_GB_BT_WIRR, h.gluht = .5f + .5f * sinf(T * .25f), h.bebt = noch < 40 ? .1f : .03f, h.roll = (noch < 40 ? .06f : .02f) * sinf(T * .9f), h.kipp = .06f, h.brummel = .3f * sinf(T * .5f);
    } else if (z.brummt) h.auge = T_GB_BT_WIRR, h.kipp = -.12f * std::max(0.f, 1 - z.brummt / 20.f), h.roll = .05f * sinf(T * .4f);
    else if (z.faehrt) h.auge = T_GB_BT_BOESE, h.bebt = .06f, h.kipp = .03f;
    else if (b.z == BZ::Angriff) {
        h.auge = T_GB_BT_BOESE;
        if (b.angriff == 0 && z.schritt < 60) h.brummel = .8f * sinf(T * .12f), h.auge = T_GB_BT_WACH;  // Brummel horcht
        if (b.angriff == 1) h.kipp = -.42f, h.bebt = .06f;                                         // der Bohrer zeigt zur Decke
    } else h.brummel = .5f * sinf(T * .03f);
    if (z.tief > .05f) stelle(T_GB_HUEGEL, g.pos, -.25f + .06f * sinf(T * .7f), T * .02f, 1.5f * std::min(1.f, z.tief * 1.4f));
    gbBerta(g.pos, h, GB_BERTA, T), leuchte(g.pos + g.blick * 2, 6, 1);
}
static void gbBrocken(const Welt& w) {
    for (const auto& f : w.gf)
        if (f.lebt && f.brocken && f.t <= f.ansage) {
            const float rest = float(f.ansage - f.t) / float(std::max(1, f.ansage));
            stelle(T_GB_BROCKEN, f.pos, .5f + 15 * rest * rest + (rest > .5f ? 30 * (rest - .5f) : 0), f.nr * 1.7f, 1.1f, f.t * .09f);
        }
}
static void gbBild(const Welt& w) {
    if (!gbDa(w)) return;
    gbGleise(w), gbFracht(w), gbBoss(w), gbBrocken(w);
}
static void gbBoden(const Welt& w) {
    if (!gbDa(w)) return;
    const float T = w.takt;
    for (size_t k = 0; k < w.gleis.size(); k++) {  // es klingelt: das ganze Gleis blinkt
        const auto& q = w.plan.gleis[k];
        const auto& g = w.gleis[k];
        if (!imBlick(q.mitte(), 40)) continue;
        if (q.weiche && w.gleisDran(int(k))) kreis(q.hebel, .05f, HEBEL_R * .75f + .06f * sinf(T * .1f), g.ab ? GBGRUEN : GBGELB, .08f, .08f);
    }
    if (const int k = w.frachtHier(); k >= 0 && imBlick(w.plan.zwei[size_t(k)].griff[0] + V2{13, 0}, 48)) {
        const auto& f = w.fracht;
        if (f.z == FR_STEHT && f.wer < 0) kreis(w.frOrt(k), .05f, 1.5f + .08f * sinf(T * .1f), GOLDGELB, .1f, .1f);
        for (int j = 0; j < FR_WEICHEN; j++) {
            const bool haelt = w.frHaelt(k, j) >= 0, dran = f.z == FR_ROLLT && f.weiche == j;
            kreis(w.frHebel(k, j), .05f, 1.0f + (dran ? .14f * sinf(T * .3f) : 0), haelt ? GBGRUEN : dran ? GBROT : GBGELB, dran ? .16f : .08f, haelt ? .22f : dran ? .2f : .06f);
        }
    }
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Maulwurf || g.z == GZ::Entsteht || !imBlick(g.pos, 30)) continue;
        if (g.zahl == 3) kreis(g.pos, .05f, 1.25f + .08f * sinf(T * .2f), GOLDGELB, .08f, .08f);
    }
    if (w.boss.art != BA::Berta || !bossDa(w) || w.boss.z == BZ::Befreit) return;
    const auto& z = w.berta;
    const auto& g = w.ge[size_t(w.boss.teil[0])];
    for (int k = 0; k < BT_GLOCKEN; k++) {
        const V2 o = w.btGlocke(k);
        const bool hoert = z.klang == k || z.zielK == k;
        if (z.glocke[size_t(k)].verbogen || w.btSteckt()) continue;
        kreis(o - w.btWand(k) * .5f, .05f, hoert ? 1.7f + .2f * sinf(T * .3f) : 1.35f + .06f * sinf(T * .08f + k), hoert ? GBROT : GOLDGELB, hoert ? .16f : .08f, hoert ? .18f : .07f);
        if (hoert && z.tief < .1f) {  // gestrichelt: Sie hat genau diese Glocke gehört
            const V2 d = norm(o - g.pos), q{d.z, -d.x};
            const float lang = laenge(o - g.pos);
            for (float s = 2.2f + fmodf(T * .06f, 1.2f); s < lang - 1; s += 1.2f) viereck(g.pos + d * s + q * .12f, g.pos + d * s - q * .12f, g.pos + d * (s + .6f) - q * .12f, g.pos + d * (s + .6f) + q * .12f, .045f, mitA(GBGELB, .6f));
        }
    }
    if (w.btSteckt()) kreis(g.pos - w.btWand(z.steckt) * 2.1f, .05f, 1.5f + .1f * sinf(T * .25f), GOLDGELB, .14f, .16f);
}
static void gbTakt(const Welt& w) {
    if (!gbDa(w)) return;
    if (w.takt < 3) gbDreht = gbFels = 0, gbNeigt = {};
    for (size_t k = 0; k < w.zwei.size(); k++)
        if (w.plan.zwei[k].art == 7) {
            gbFels = w.zwei[k].offen ? (w.takt < 8 ? 99 : std::min(99.f, gbFels + 1)) : 0;
            if (w.zwei[k].wurm && !w.zwei[k].offen && w.takt % 5 == 0)
                for (int j = 0; j < FR_WEICHEN; j++) plus(FA::Funke, w.frHebel(int(k), j) + V2{.4f * sinf(w.takt * .1f + j), 0}, 1.9f, .4f, 20, {220, 255, 140, 255});
        }
    for (size_t k = 0; k < w.gleis.size(); k++) {
        const auto& g = w.gleis[k];
        const auto& q = w.plan.gleis[k];
        if (g.s < 0 || !imBlick(q.mitte(), 40)) continue;
        if (w.takt % 3 == 0) plus(FA::Funke, q.ort(g.s, g.fest) + V2{(zf() - .5f) * 1.6f, (zf() - .5f)}, .25f, .3f, 18, GBGELB, {(zf() - .5f) * .06f, .05f, 0});
        wackel = std::max(wackel, .03f);
    }
    if (w.fracht.z == FR_ROLLT && w.takt % 5 == 0)
        if (const int k = w.frachtHier(); k >= 0) plus(FA::Funke, w.frOrt(k) + V2{-.8f, (zf() - .5f)}, .25f, .26f, 18, GBGELB, {-.05f, .04f, 0});
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Maulwurf || !imBlick(g.pos, 26)) continue;
        if (g.zahl == 1 && w.takt % 4 == 0) plus(FA::Staub, g.pos - g.blick * .5f, .15f, .5f, 20, GBERDE, {-g.blick.x * .09f, .05f, -g.blick.z * .09f});
        if (g.zahl == 2 && w.takt % 3 == 0) plus(FA::Staub, g.pos - g.blick * .4f, .15f, .6f, 24, GBERDE, {0, .03f, 0});
        if (g.zahl == 3 && w.takt % 12 == 0) plus(FA::Stern, g.pos + V2{(zf() - .5f), 0}, 1.8f, .26f, 24, GOLDGELB, {0, .02f, 0});
    }
    if (w.boss.art != BA::Berta || !bossDa(w)) {
        if (const int k = gbPlatz(w); k >= 0 && w.kampfZahl <= k) gbDreht += .02f, gbNeigt = {};
        return;
    }
    const auto& z = w.berta;
    const auto& b = w.boss;
    const auto& g = w.ge[size_t(b.teil[0])];
    for (int k = 0; k < BT_GLOCKEN; k++) gbNeigt[size_t(k)] += ((z.glocke[size_t(k)].verbogen ? 1.f : 0.f) - gbNeigt[size_t(k)]) * .2f;
    const bool an = b.z == BZ::Angriff;
    gbDreht += b.z == BZ::Befreit ? 0 : w.btSteckt() ? .05f * (w.takt % 40 < 12) : z.faehrt || z.tief > .1f || (an && b.angriff == 1) ? .55f : an && z.schritt > 40 ? .3f : .06f;
    if (gbDreht > 2 * PI) gbDreht -= 2 * PI;
    const V2 hinten = g.pos - g.blick * 1.3f + V2{g.blick.z, -g.blick.x} * .7f;
    if (b.z != BZ::Befreit && z.tief < .3f && w.takt % (z.faehrt ? 4 : w.btSteckt() ? 7 : 16) == 0) plus(FA::Staub, hinten, 3.5f, .7f, 46, w.btSteckt() ? WHITE : Color{206, 198, 226, 255}, {(zf() - .5f) * .02f, .05f, 0});  // sie dampft
    if (z.faehrt && w.takt % 2 == 0) plus(FA::Staub, g.pos - g.blick * 1.2f + V2{(zf() - .5f) * 2, (zf() - .5f) * 2}, .2f, .8f, 26, GBERDE, {0, .03f, 0});
    if (z.faehrt) wackel = std::max(wackel, .07f);
    if (z.tief > .5f && w.takt % 3 == 0) plus(FA::Staub, g.pos + V2{(zf() - .5f) * 2.4f, (zf() - .5f) * 2}, .3f, .6f, 24, GBERDE, {(zf() - .5f) * .06f, .07f, 0}), wackel = std::max(wackel, .05f);
    if (w.btSteckt() && w.takt % 6 == 0) plus(FA::Funke, w.btGlocke(z.steckt) + V2{(zf() - .5f) * 1.6f, .4f}, .9f + zf(), .36f, 24, GBGELB, {(zf() - .5f) * .1f, .06f, .03f});
}
static void gbKamera(const Welt& w, V2& ziel, float& weit) {
    if (!gbDa(w)) return;
    if (const int k = w.frachtHier(); k >= 0 && w.fracht.wer >= 0 && laenge(ziel - w.frOrt(k)) < 30) weit = std::max(weit, 29.f), ziel.x += 1.5f;  // die nächste Weiche gehört ins Bild
}
static void gbZeichen(const Welt& w) {
    if (!gbDa(w)) return;
    const int fk = w.frachtHier();
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase) continue;
        const bool faehrt = w.fracht.wer == i;
        const Vector2 m = bildOrt({p.pos.x, faehrt ? 3.6f : 2.8f, p.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 110.f, 1170.f), std::clamp(m.y - 20, 190.f, 560.f)};
        const float hops = 4 * sinf(w.takt * .3f);
        const bool quer = viewArt[i] == 2;
        bool gesagt = false;
        for (size_t k = 0; k < w.gleis.size() && !gesagt; k++) {  // das Wichtigste zuerst: runter vom Gleis
            const auto& g = w.gleis[k];
            const auto& q = w.plan.gleis[k];
            if (!g.z) continue;
            const bool ab = g.s >= 0 ? g.fest : g.ab;
            for (float s = std::max(0.f, g.s); s < q.lang(ab) && !gesagt; s += .8f)
                if (laenge(q.ort(s, ab) - p.pos) < 1.5f) viewText("Runter vom Gleis!", o.x, o.y + 1.5f * hops, 32, GBROT, 1), gesagt = true;
        }
        if (gesagt || p.last >= 0 ) continue;
        if (faehrt) {
            const int j = w.fracht.weiche;
            if (w.fracht.z == FR_ROLLT && j < FR_WEICHEN) viewText(w.frHaelt(fk, j) >= 0 ? "Die Weiche steht richtig!" : "Haltet die nächste Weiche!", o.x, o.y + hops, 28, w.frHaelt(fk, j) >= 0 ? GBGRUEN : GOLDGELB, 1);
            else if (w.fracht.z == FR_ROLLT) viewText("Festhalten!", o.x, o.y + hops, 30, GOLDGELB, 1);
            continue;
        }
        if (fk >= 0) {
            const auto& f = w.fracht;
            int nah = -1;
            for (int j = 0; j < FR_WEICHEN; j++)
                if (laenge(p.pos - w.frHebel(fk, j)) < 1.7f) nah = j;
            if (nah >= 0) {
                const bool haelt = w.frHaelt(fk, nah) == i;
                if (!haelt) tastenRing(o, 0, quer, "festhalten!", w.takt, false, 0);
                else if (f.z == FR_ROLLT && f.weiche > nah) viewText(nah + 1 < FR_WEICHEN ? "Geschafft! Zur nächsten!" : "Geschafft!", o.x, o.y + hops, 28, GBGRUEN, 1);
                else viewText("Nicht loslassen!", o.x, o.y, 28, GBGRUEN, 1);
                continue;
            }
            if (f.z == FR_STEHT && f.wer < 0 && laenge(p.pos - w.frOrt(fk)) < 2) {
                tastenRing(o, 0, quer, "einsteigen!", w.takt, false, 0);
                continue;
            }
            if (f.z == FR_ROLLT && f.weiche < FR_WEICHEN && w.frHaelt(fk, f.weiche) < 0 && fabsf(p.pos.x - w.plan.zwei[size_t(fk)].griff[0].x - 12) < 20) {
                viewText("Zur roten Weiche!", o.x, o.y + hops, 28, GBROT, 1);
                continue;
            }
        }
        if (const int k = w.hebelBei(p.pos, HEBEL_R); k >= 0 && w.gleisDran(k)) {
            tastenRing(o, 0, quer, "Weiche umlegen", w.takt, false, 0);
            continue;
        }
        if (w.boss.art == BA::Berta && w.bossKampf() && w.wellenPause <= 0 && w.boss.z != BZ::Befreit) {
            const auto& z = w.berta;
            const int ziel = z.klang >= 0 ? z.klang : z.zielK;
            if (w.btSteckt()) continue;
            if (ziel >= 0 && laenge(w.btGlocke(ziel) - p.pos) < 3.2f) {
                viewText("Sie kommt! Lauf weg!", o.x, o.y + 1.5f * hops, 32, GBROT, 1);
                continue;
            }
            for (int k = 0; k < BT_GLOCKEN; k++)
                if (laenge(w.btGlocke(k) - p.pos) < 2.3f) {
                    if (z.glocke[size_t(k)].verbogen) viewText("Verbogen! Nimm eine andere", o.x, o.y, 26, GBERDE, 1);
                    else if (ziel < 0) tastenRing(o, 0, quer, "läuten!", w.takt, false, 1);
                    break;
                }
            continue;
        }
        for (auto& g : w.ge)
            if (g.lebt && g.art == Art::Maulwurf && (g.zahl == 1 || g.zahl == 2) && punkt(p.pos - g.pos, g.blick) > 0 && punkt(p.pos - g.pos, g.blick) < 9 && fabsf(punkt(p.pos - g.pos, {g.blick.z, -g.blick.x})) < 1.1f) {
                viewText("Zur Seite!", o.x, o.y + 1.5f * hops, 32, GBROT, 1);
                break;
            }
    }
}
static bool gbDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    const bool froh = tut == "jubelt" || tut == "wippt", bibbert = tut == "zittert";
    const float y = froh ? .1f * fabsf(sinf(zeit * 4)) : 0, roll = bibbert ? .05f * sinf(zeit * 22) : froh ? .05f * sinf(zeit * 4) : 0;
    if (wer == "maulwurf") {
        for (int was : {int(T_GB_MW_LEIB), int(T_GB_MW_ZU)}) stelle(was, p, y, dreh, 1.3f).form[3] = roll;
        return true;
    }
    if (wer == "brummel") return stelle(T_GB_BRUMMELBRILLE, p, y, dreh, 1.5f).form[3] = roll, true;
    if (wer == "berta") {
        GbHaltung h;
        h.dreh = dreh, h.auge = tut == "schlaeft" ? T_GB_BT_ZU : T_GB_BT_WACH, h.brille = tut == "schlaeft", h.bebt = tut == "schlaeft" ? 0 : .02f, h.brummel = tut == "schlaeft" ? 0 : .4f * sinf(zeit * 1.2f);
        gbDreht = tut == "schlaeft" ? 0 : zeit * 1.5f;
        return gbBerta(p, h, 1, zeit * 60), true;
    }
    return false;
}
static bool gbEreignis(const Welt& w, const Ereignis& e) {
    if (!gbDa(w)) return false;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    switch (e.art) {
        case EA::LoreKlingelt: {
            const auto& q = w.plan.gleis[size_t(std::max(0, int(e.wert)))];
            sagtEinmal("Klingeling!", q.mitte(), GOLDGELB), ringsum(FA::Funke, q.mitte(), .4f, 8, .3f, 26, GOLDGELB, .06f, .05f);
            return true;
        }
        case EA::LoreRollt: case EA::LoreWeg: return true;
        case EA::LorePlatt:
            ringsum(FA::Stern, o, .7f, 8, .4f, 28, GOLDGELB, .09f, .06f), sagtEinmal("Platsch, platt!", o, e.wert >= 0 ? SPF[i] : WHITE), wackel = std::max(wackel, .14f);
            return true;
        case EA::WeicheKlackt: ringsum(FA::Funke, o, .5f, 8, .32f, 24, e.nach.x > .5f ? GBGRUEN : GBGELB, .07f, .05f), sagtEinmal("Klack!", o, e.nach.x > .5f ? GBGRUEN : GBGELB); return true;
        case EA::FrachtRein: ringsum(FA::Staub, o, .4f, 6, .4f, 18, WHITE, .05f, .03f); return true;
        case EA::FrachtRaus: case EA::FrachtFasst: case EA::FrachtSteht: return true;
        case EA::FrachtLos: sagtEinmal("Abfahrt! Weichen festhalten!", o, SPF[i]), ringsum(FA::Staub, o, .2f, 8, .5f, 24, GBERDE, .07f, .02f); return true;
        case EA::FrachtRichtig: ringsum(FA::Stern, o, 1, 8, .34f, 28, GBGRUEN, .07f, .06f), plus(FA::Ring, o, .1f, 2.4f, 24, GBGRUEN); return true;
        case EA::FrachtFalsch: sagtEinmal("Falsches Gleis!", o, GBROT); return true;
        case EA::FrachtHeu:
            for (int k = 0; k < 14; k++) plus(FA::Staub, o, .8f, .4f + .2f * zf(), 34, {248, 214, 118, 255}, {sinf(k * .45f) * .1f, .06f + .05f * zf(), cosf(k * .45f) * .1f});
            sagtEinmal("Plumps, ins Heu!", o, GBGELB), wackel = std::max(wackel, .1f);
            return true;
        case EA::FrachtRums:
            ringsum(FA::Staub, o + V2{1.5f, 0}, .8f, 18, 1.0f, 40, GBSTEIN, .14f, .06f), ringsum(FA::Stern, o + V2{1.5f, 0}, 1.2f, 14, .5f, 44, GOLDGELB, .13f, .1f), plus(FA::Ring, o, .2f, 8, 30, WHITE);
            sagtEinmal("RUMMS!", o, WHITE), wackel = std::max(wackel, .4f);
            return true;
        case EA::ZweiWurm: melden("Ein Glühwürmchen hält alle Weichen fest!", {220, 255, 140, 255}, 130), ringsum(FA::Funke, o, 1, 12, .4f, 40, {220, 255, 140, 255}, .06f, .05f); return true;
        case EA::ZweiOffen: melden("Der Weg ist frei!", GOLDGELB, 120); return true;
        case EA::KarreScharrt: sagtEinmal("Hüh!", o, GBROT); return true;
        case EA::KarreLos: ringsum(FA::Staub, o, .1f, 8, .6f, 26, GBERDE, .08f, .02f); return true;
        case EA::KarreKippt: ringsum(FA::Staub, o, .2f, 12, .7f, 30, GBSTEIN, .09f, .04f), ringsum(FA::Stern, o, .9f, 6, .34f, 28, GOLDGELB, .06f, .06f), sagtEinmal("Holterdiepolter!", o, GOLDGELB), wackel = std::max(wackel, .08f); return true;
        case EA::KarreHoch: ringsum(FA::Staub, o, .2f, 6, .4f, 20, GBERDE, .05f, .04f); return true;
        case EA::KarreKlonk: ringsum(FA::Funke, o, .8f, 5, .3f, 16, WHITE, .07f, .03f), sagtEinmal("Klonk!", o, GBSTEIN); return true;
        case EA::BtKlingt:
            plus(FA::Ring, o, .2f, 7, 30, GOLDGELB), plus(FA::Ring, o, .22f, 3.5f, 20, WHITE), ringsum(FA::Stern, o, 1.6f, 8, .36f, 28, GOLDGELB, .07f, .06f);
            sagtEinmal("Ding dong!", o, GOLDGELB);
            return true;
        case EA::BtDumpf: sagtEinmal("Plonk!", o, GBERDE), ringsum(FA::Staub, o, 1.2f, 5, .3f, 18, GBERDE, .05f, .03f); return true;
        case EA::BtGanz: ringsum(FA::Stern, o, 1.6f, 8, .34f, 30, GOLDGELB, .06f, .06f), sagtEinmal("Wieder heil!", o, GOLDGELB); return true;
        case EA::BtHilft: melden("Ein Glühwürmchen läutet für euch!", {220, 255, 140, 255}, 120); return true;
        case EA::BtHorcht: return true;
        case EA::BtHoert: sagtEinmal("Da klingelt was!", o, WHITE); return true;
        case EA::BtZielt: return true;
        case EA::BtLos: ringsum(FA::Staub, o, .2f, 12, .9f, 30, GBERDE, .1f, .03f), sagtEinmal("Volle Fahrt!", o, GBROT); return true;
        case EA::BtTrifft: ringsum(FA::Stern, o, .8f, 8, .42f, 28, GBROT, .09f, .07f), wackel = std::max(wackel, .2f); return true;
        case EA::BtRums: ringsum(FA::Staub, o, .8f, 14, .9f, 34, GBSTEIN, .11f, .05f), sagtEinmal("Rums! Nur Fels.", o, GBSTEIN), wackel = std::max(wackel, .25f); return true;
        case EA::BtSteckt:
            ringsum(FA::Staub, o, .8f, 18, 1.f, 40, GBSTEIN, .13f, .07f), ringsum(FA::Stern, o, 1.4f, 14, .5f, 44, GOLDGELB, .12f, .1f), plus(FA::Ring, o, .2f, 7, 30, GOLDGELB);
            sagtEinmal("Steckt fest!", o, GOLDGELB), wackel = std::max(wackel, .4f);
            return true;
        case EA::BtRuckelt: sagtEinmal("Rüttel, rüttel …", o, GBROT); return true;
        case EA::BtFrei: ringsum(FA::Staub, o, .4f, 12, .8f, 30, GBSTEIN, .1f, .04f), sagtEinmal("Plopp!", o, WHITE); return true;
        case EA::BtRattert: ringsum(FA::Funke, o, 3.6f, 9, .4f, 26, GBGELB, .09f, .05f), wackel = std::max(wackel, .16f); return true;
        case EA::BtDreht:
            if (e.wert > .5f) ringsum(FA::Staub, o, .3f, 18, .9f, 30, GBERDE, .16f, .03f), plus(FA::Ring, o, .1f, 7, 20, WHITE), wackel = std::max(wackel, .2f);
            return true;
        case EA::BtSchicht: melden("Ding dong! Schichtwechsel!", GOLDGELB, 110); return true;
        case EA::BtTaucht: ringsum(FA::Staub, o, .2f, 16, 1.f, 34, GBERDE, .11f, .06f), sagtEinmal("Buddel, buddel …", o, GBERDE); return true;
        case EA::BtBebt: ringsum(FA::Staub, o, .3f, 10, .7f, 26, GBERDE, .08f, .05f), wackel = std::max(wackel, .2f); return true;
        case EA::BtHoch: ringsum(FA::Staub, o, .4f, 18, 1.1f, 36, GBSTEIN, .15f, .09f), sagtEinmal("Da bin ich!", o, GBROT), wackel = std::max(wackel, .35f); return true;
        default: return false;
    }
}
// ---------- Kulisse: Erzhaufen, Stützbalken und Werkzeug statt Drusen und Pilzen ----------
static const char* gbStatt(const char* n, uint32_t art) {
    const std::string q = n;
    if (q == "hl_zapfen") return art % 3 == 0 ? "gb_stuetze" : n;
    if (q == "hl_fels") return art % 3 == 0 ? n : "gb_erz1";
    if (q.rfind("hl_druse", 0) == 0) return art % 3 == 0 ? n : art % 3 == 1 ? "gb_kiste" : "gb_erz1";
    if (q == "hl_zapfen2") return art % 2 ? "gb_werkzeug" : n;
    if (q == "hl_pilz") return art % 3 == 0 ? "gb_werkzeug" : art % 3 == 1 ? "gb_kiste" : n;
    return n;
}
static bool gbFrei(const LevelPlan& p, float x, float y) {  // auf den Gleisen steht nichts herum
    const V2 o{x, y};
    auto nah = [&](V2 a, V2 b, float r) {
        const V2 d = b - a;
        const float u = std::clamp(punkt(o - a, d) / std::max(.01f, punkt(d, d)), 0.f, 1.f);
        return laenge(a + d * u - o) < r;
    };
    for (auto& q : p.gleis)
        if (nah(q.a, q.weiche ? q.w : q.b, 2.6f) || (q.weiche && (nah(q.w, q.b, 2.6f) || nah(q.w, q.c, 2.6f) || laenge(q.hebel - o) < 1.8f))) return false;
    for (auto& q : p.zwei)
        if (q.art == 7 && (nah(q.griff[0] + V2{-2, -2}, q.griff[1] + V2{0, -2}, 4.6f) || laenge(q.ort - o) < 4)) return false;
    return true;
}
