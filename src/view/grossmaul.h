// 8-5: König Großmaul mit klappbarem Maul, Balken, Schwanz und Rolle, dazu das Zähneputzen in seinem Maul. Regeln in src/sim/grossmaul.cpp und zaehne.cpp, Bauplan docs/LEVEL-8-5.md. Teil von view.cpp
static const Color GMGRUEN{98, 192, 132, 255}, GMTEICH{54, 116, 112, 255}, GMWASSER{190, 234, 255, 255}, GMROSA{255, 170, 190, 255}, GMSTAUB{176, 150, 118, 255}, GMZAHN{255, 250, 232, 255};
constexpr float GM_HOCH = .95f, GM_VOR = -.6f;                  // hier sitzt sein Kiefergelenk, gemessen von der Mitte
static float gmAuf = 0, gmBlende = 0;                           // so weit steht sein Maul offen. 1: alles dunkel
static bool gmDrin = false;
static int gmKaut = -999, gmPlopp = -999;
struct GmRum { V2 pos; int was = 0, t = -1; };
static std::array<GmRum, 12> gmRum{};                           // was er ausgehickst hat, liegt noch kurz herum
static bool gmInnen(const Welt& w) { return gmDrin && w.plan.moor && spielPlatz(w, SA::Zaehne) >= 0; }
static int gmPlatz(const Welt& w) {
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].boss == BA::Grossmaul) return int(k);
    return -1;
}
struct GmHaltung {
    float dreh = 0, auf = 0, tief = 0, atem = 0, kipp = 0, roll = 0, pocht = 0;
    int auge = 0;                                               // 0 wach, 1 böse, 2 zu, 3 autsch, 4 müde
    Toenung t = {WHITE, 0};
};
static void gmLage(V2 p, const GmHaltung& h, float gr = 1) {
    static const int AUGE[] = {T_GM_WACH, T_GM_BOESE, T_GM_ZU, T_GM_WEH, T_GM_MUEDE};
    const V2 v = vorn(h.dreh), q{v.z, -v.x};
    const float y = -3.f * h.tief * gr;
    auto teil = [&](int was, V2 o, float hoch, float kipp, float roll = 0) -> Lage& {
        auto& l = stelle(was, o, y + hoch * gr, h.dreh, gr, kipp, h.t.c, h.t.s);
        l.form[3] = roll;
        return l;
    };
    teil(T_GM_LEIB, p, 0, 0).form[1] = 1 + .035f * h.atem;
    for (int s : {-1, 1}) stelle(T_GM_PRANKE, p + (q * (1.95f * float(s)) + v * .55f) * gr, y + .12f * gr, h.dreh + .35f * float(s), gr, 0, h.t.c, h.t.s);
    const V2 g = p + v * (GM_VOR * gr);
    const float hoch = GM_HOCH + .05f * h.atem;
    teil(T_GM_UNTER, g, hoch, h.kipp + .1f * h.auf, h.roll);
    const float oben = h.kipp - .78f * h.auf;
    teil(T_GM_OBER, g, hoch, oben, h.roll), teil(AUGE[h.auge], g, hoch, oben, h.roll);
    if (h.auf > .15f) {
        const V2 o = g + (v * 2.0f + q * .52f) * gr;
        stelle(T_GM_ZAHN, o, y + (hoch - .12f) * gr, h.dreh, gr * (1 + .14f * h.pocht), 0, h.pocht > 0 ? GOLDGELB : WHITE, .3f * h.pocht);
        if (h.pocht > 0) leuchte(o, 4.2f, .8f + .4f * h.pocht);
    }
}
// ---------- Der König im Kampf ----------
static void gmBild(const Welt& w) {
    if (gmInnen(w)) return;
    const auto& b = w.boss;
    const auto& z = w.gross;
    const auto& g = w.ge[size_t(b.teil[0])];
    const float T = w.takt;
    GmHaltung h;
    h.dreh = atan2f(g.blick.x, g.blick.z), h.atem = sinf(T * .05f), h.auf = gmAuf, h.tief = z.tief, h.t = toenung(g);
    if (b.z == BZ::Befreit) h.dreh = -PI / 2, h.auge = 2, h.t = {WHITE, 0};
    else if (z.maul == GM_KLEMMT) h.auge = 3, h.pocht = .5f + .5f * sinf(T * .3f), h.roll = .025f * sinf(T * .8f) * (z.holz < 70 ? 2.4f : 1.f);
    else if (b.z == BZ::Angriff) h.auge = 1;
    else if (b.z == BZ::Auftritt) h.auge = b.t < 40 ? 2 : 4;
    else h.auge = w.takt % 170 < 8 ? 2 : 4;
    if (b.z == BZ::Angriff && b.angriff == 0 && z.maul == GM_AUF) h.kipp = -.04f * sinf(T * .4f);
    if (z.biss > 0 && z.biss < 14) h.kipp = .12f * (1 - float(z.biss) / 14);
    if (const int k = w.takt - gmKaut; k < 46) h.auf = .16f * fabsf(sinf(float(k) * .35f)), h.auge = 2;
    if (z.hicks > 0) h.kipp -= .1f * expf(-float((b.t - 1) % 40) * .15f);
    if (z.maul == GM_GURGELT) h.auf = .22f + .05f * sinf(T * .9f), h.kipp = -.06f, h.auge = 2;
    const V2 p = b.z == BZ::Befreit ? b.von : g.pos;
    if (z.tief < .98f && !(b.luft && z.tief > .9f)) gmLage(p, h);
    if (z.maul == GM_KLEMMT) {  // der Balken steht zwischen den Kiefern und biegt sich langsam
        const float rest = float(z.holz) / float(std::max(1, z.holzLang)), zittert = rest < .3f ? .05f * sinf(T * 1.7f) : .012f * sinf(T * .7f);
        auto& l = stelle(T_GM_BALKEN, w.gmMund() + V2{zittert, 0}, 1.72f, h.dreh, 1.12f);
        l.form[3] = PI / 2 + .1f * (1 - rest);
        if (z.klemmt < 0) plus(FA::Funke, w.gmMund(), 1.2f + 1.4f * zf(), .35f, 16, {220, 255, 140, 255});
    }
    for (size_t k = 0; k < z.balken.size() && b.z != BZ::Befreit; k++) {
        const auto& q = z.balken[k];
        if (q.neu > 60) continue;
        const float u = 1 - float(q.neu) / 60;
        if (q.wer >= 0) {
            const auto& s = w.sp[size_t(q.wer)];
            stelle(T_GM_BALKEN, s.pos, 2.05f + s.y + .04f * sinf(T * .3f), atan2f(s.blick.x, s.blick.z), 1);
        } else
            stelle(T_GM_BALKEN, q.pos + V2{0, 2.6f * (1 - u)}, .17f - .7f * (1 - u), .4f + .5f * float(k), 1);
    }
    for (auto& f : w.gf) {
        if (!f.lebt) continue;
        if (f.stamm) {  // rollt als Baumstamm quer über den Platz
            const float rest = float(f.ansage - f.t), u = std::clamp(-rest / float(std::max(1, f.dauer)), 0.f, 1.f), weg = (f.nach.x - f.pos.x) * u, da = std::clamp(1 - rest / 26, 0.f, 1.f);
            const float R = .82f, y = R - 1.9f * (1 - da) + .06f * fabsf(sinf(T * .4f)), lang = f.breit - .95f;
            const V2 o = f.pos + V2{weg + (f.nach.x > f.pos.x ? 1.2f : -1.2f), 0};
            for (int was : {T_GM_STAMM, T_GM_ROLLKOPF}) {
                auto& l = stelle(was, was == T_GM_STAMM ? o + V2{0, -.5f} : o + V2{0, -.5f + lang * .74f}, y, 0, R / .9f);
                if (was == T_GM_STAMM) l.form[2] = lang / R * .9f;
                l.form[3] = -weg / R;
            }
            auto& s = stelle(T_GM_SCHWANZ, o + V2{0, -.4f - lang * .84f}, y, PI, .62f);
            s.form[3] = weg / R, s.form[2] = .55f;
        } else if (f.hicks && f.t <= f.ansage) {
            const float u = float(f.t) / float(std::max(1, f.ansage));
            const V2 o = f.nach + (f.pos - f.nach) * u;
            stelle(std::array{T_GM_STIEFEL, T_GM_WANNE, T_GM_WECKER}[f.nr % 3], o, 1.2f * (1 - u) + 5.5f * sinf(PI * u), T * .15f + float(f.nr), 1.15f, T * .13f);
        } else if (f.strahl && f.t >= f.ansage) {
            const float a = f.winkel(f.t), lang = std::max(1.f, zeigerEnde(w, f, vorn(a)) - 2.f);
            auto& l = stelle(T_GM_STRAHL, f.pos + vorn(a) * 2.f, .85f + .05f * sinf(T * 1.1f), a, 1.05f + .06f * sinf(T * .9f));
            l.form[2] = lang, l.form[3] = T * .4f;
        }
    }
    for (auto& r : gmRum)
        if (r.t >= 0) stelle(std::array{T_GM_STIEFEL, T_GM_WANNE, T_GM_WECKER}[r.was], r.pos, .5f * fabsf(sinf(float(r.t) * .24f)) * expf(-float(r.t) * .06f) - .05f * float(std::max(0, r.t - 46)), float(r.was) * 2.1f, 1.15f, r.was ? 0 : 1.3f * std::min(1.f, float(r.t) / 10));
    if (z.fegtT > 0) {  // der Schwanz steigt am Rand hoch und fegt dann einmal quer über die Hälfte
        const V2 m = w.feldMitte(), hb = w.feldHalb();
        const float t = float(z.fegtT), ab = float(z.fegtAb), hebt = stGlatt(std::min(1.f, t / 22)), fegt = std::clamp((t - ab + 9) / 18, 0.f, 1.f), weg = std::clamp((t - ab - 12) / 18, 0.f, 1.f);
        const float seite = z.platz == 0 ? 1.f : -1.f, x = m.x + seite * hb.x * (.86f - 1.72f * stGlatt(fegt));
        const float liegt = stGlatt(std::clamp((t - ab + 14) / 7, 0.f, 1.f));
        auto& l = stelle(T_GM_SCHWANZ, {x, m.z + z.fegt * (hb.z + .7f)}, -2.6f * (1 - hebt) - 2.4f * weg + .5f, z.fegt > 0 ? PI : 0, 1.15f, -1.3f * (1 - liegt) + .1f * sinf(T * .3f) * (1 - liegt));
        l.form[2] = (hb.z + .4f) / 6.4f, l.form[3] = .12f * sinf(T * .25f) * (1 - liegt);
    }
}
// ---------- Im Maul ----------
static void zpBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Zaehne);
    if (platz < 0 || !gmInnen(w)) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    const V2 hb = w.plan.kampf[size_t(platz)].f.halb();
    const auto& s = w.zaehne;
    const float T = w.takt;
    const bool an = w.zpLaeuft(), tuba = w.zpTubaRunde(), froh = s.fertig > 0 || w.kampfZahl > platz + (an ? 1 : 0);
    stelle(T_GM_MAUL, m, 0, 0, 1).luft = true;
    const float laut = tuba && s.offen && !s.fertig ? 1.f : 0.f;
    stelle(T_GM_ZAPF, m + V2{hb.x - .9f, 0}, 4.3f, PI / 2, 1.25f, .12f * sinf(T * .07f) + .3f * laut * sinf(T * 1.1f));
    // Seine Augen schauen oben über den Rand herein
    stelle(froh || (tuba && !s.offen) ? T_GM_ZU : s.welle ? T_GM_BOESE : T_GM_WACH, m + V2{hb.x + .9f, 0}, 3.1f + .06f * sinf(T * .05f), -.9f, 2.5f);
    const auto zahnOrt = [&](int k) { return m + V2{(float(k % 5) - 2) * 3.7f - .6f, (k < 5 ? -1.f : 1.f) * (hb.z - .55f)}; };
    for (int k = 0; k < ZP_ZAEHNE; k++) {
        const V2 o = zahnOrt(k) + V2{0, k < 5 ? -.35f : .35f};
        const float f = s.schmutz[size_t(k)];
        bool putzt = false;
        for (int i = 0; i < MAX_SPIELER; i++) putzt |= an && s.putzt[size_t(i)] == k;
        stelle(T_GM_BACKZAHN, o, .02f, k < 5 ? 0 : PI, 1.12f).form[3] = putzt ? .03f * sinf(T * .9f) : 0;
        if (an && f > 0) {
            auto& l = stelle(T_GM_DRECK, o, .02f, k < 5 ? 0 : PI, 1.12f * (.72f + .3f * f));
            l.form[1] = .55f + .47f * f;
        }
    }
    if (an)
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = w.sp[size_t(i)];
            if (!p.aktiv || s.putzt[size_t(i)] < 0) continue;
            const float hin = sinf(T * .7f + float(i));
            stelle(T_GM_BUERSTE, p.pos + p.blick * .55f + V2{.22f * hin, 0}, .95f, atan2f(p.blick.x, p.blick.z) + .35f * hin, 1.05f, -.25f, SPF[i], .35f);
        }
    // Die Tuba steckt hinten fest
    if (an || froh) {
        const V2 o = m + V2{hb.x - 1.8f, 0};
        float y = -.95f + 1.1f * (an ? s.zug : 0), kipp = -.15f, dreh = -PI / 2, gr = 1.5f;
        V2 p = o;
        if (an && s.fertig) {  // Plopp! Sie fliegt in hohem Bogen auf die Zunge
            const float u = std::min(1.f, float(s.fertig) / 52);
            p = o + V2{-7.f, 0} * u, y = 3.4f * sinf(PI * u) - .25f * (1 - u), kipp = u < 1 ? -.15f - 6.28f * u : .02f * sinf(T * .1f), dreh = -PI / 2 + 2.f * u, gr = 1.5f;
            if (u >= 1) y = .1f * fabsf(sinf(T * .12f)), leuchte(p, 5, 1.1f);
        } else if (!an)
            p = o + V2{-7.f, 0}, y = 0, kipp = 0, dreh = .4f;
        else if (tuba)
            kipp += .05f * sinf(T * .6f) * (s.offen ? 2.f : .3f), leuchte(o, 3.4f, .7f);
        stelle(T_GM_TUBA, p, y, dreh, gr, kipp);
    }
    if (const float x = w.zpWelle(); an && s.welle && x < 1e8f) {
        const float da = std::clamp((m.x + hb.x + 1 - x) / 2.4f, .2f, 1.f), weg = std::clamp((x - (m.x - hb.x)) / 2.f, .15f, 1.f);
        stelle(T_GM_WELLE, {x, m.z}, 0, 0, 1).form[1] = .95f * da * weg;
    }
    {  // der Putzvogel sitzt am Rand und zeigt auf den nächsten staubigen Zahn
        int k = -1;
        for (int q = 0; q < ZP_ZAEHNE && an && k < 0; q++)
            if (const int n = (q + 2) % ZP_ZAEHNE; s.schmutz[size_t(n)] > 0) k = n;
        static V2 sitzt{};
        const V2 soll = k >= 0 ? zahnOrt(k) + V2{1.7f, k < 5 ? -1.1f : 1.0f} : m + V2{hb.x - 5.4f, -hb.z - .5f}, d = soll - sitzt;
        if (laenge(sitzt - m) > 30) sitzt = soll;
        const float l = laenge(d);
        sitzt = sitzt + d * std::min(1.f, .14f / std::max(.14f, l));
        const V2 schaut = l > .3f ? d : k >= 0 ? zahnOrt(k) - sitzt : V2{-1, 1};
        stelle(T_GM_VOGEL, sitzt, .55f + (l > .3f ? .5f * std::min(1.f, l) : .1f * fabsf(sinf(T * .12f))), atan2f(schaut.x, schaut.z), 1.25f, k >= 0 && l <= .3f ? .2f * std::max(0.f, sinf(T * .14f)) : 0);
    }
}
static void gmWartet(const Welt& w) {  // ein Hügel mit Bäumchen, der atmet
    const int k = gmPlatz(w);
    if (k < 0 || w.kampfZahl > k || bossDa(w)) return;
    const auto& f = w.plan.kampf[size_t(k)].f;
    const V2 p = f.mitte() + V2{f.halb().x - 1.4f, 0};
    if (!imBlick(p, 44)) return;
    GmHaltung h;
    h.dreh = -PI / 2, h.atem = 1.6f * sinf(w.takt * .035f), h.auge = 2, h.tief = .06f + .02f * sinf(w.takt * .035f);
    gmLage(p, h);
}
static void gmSzene(const Welt& w) {
    if (!w.plan.moor) return;
    gmWartet(w), zpBild(w);
}
static bool zpTierBild(const Welt& w, int i) {  // Zuckerschleime haben Streusel auf dem Kopf
    const auto& g = w.ge[size_t(i)];
    if (g.art == Art::Schleim && w.zpLaeuft()) stelle(T_GM_DRECK, g.pos, .28f + .05f * sinf(w.takt * .2f + float(i)), float(i), .52f, 0, GMROSA, .35f);
    return false;
}
static void gmBoden(const Welt& w) {
    if (!w.plan.moor) return;
    const float T = w.takt;
    if (const int k = gmPlatz(w); k >= 0 && !gmInnen(w)) {  // drei Teiche: Hier taucht er auf
        const auto& f = w.plan.kampf[size_t(k)].f;
        const V2 m = f.mitte(), hb = f.halb();
        const V2 ort[3] = {m + V2{hb.x - 1.4f, 0}, m + V2{0, -(hb.z - 1.4f)}, m + V2{-(hb.x - 1.4f), 0}};
        for (int q = 0; q < 3; q++) {
            if (!imBlick(ort[q], 34)) continue;
            kreis(ort[q], .028f, 3.15f, GMTEICH, .5f, .8f), kreis(ort[q], .032f, 2.5f + .12f * sinf(T * .05f + q), {96, 172, 160, 255}, .08f, .1f);
            if (bossDa(w) && w.gross.taucht > 0 && w.gross.naechster == q)
                for (int n = 0; n < 2; n++) kreis(ort[q], .04f, 1.2f + 2.f * fmodf(T * .03f + .5f * n, 1.f), GMWASSER, .12f, 0);
        }
    }
    if (bossDa(w) && w.boss.art == BA::Grossmaul && w.bossKampf()) {
        const auto& z = w.gross;
        for (auto& q : z.balken)
            if (q.wer < 0 && q.neu < 20) kreis(q.pos, .06f, 1.3f + .1f * sinf(T * .14f), GOLDGELB, .13f, .14f);
        if (z.maul == GM_AUF || z.maul == GM_KLEMMT) kreis(w.gmMund() + w.ge[size_t(w.boss.teil[0])].blick * .5f, .06f, 1.05f + .08f * sinf(T * .25f), z.maul == GM_AUF ? GOLDGELB : z.klemmt >= 0 ? SPF[z.klemmt] : MOGRUEN, .15f, .16f);
    }
    if (!w.zpLaeuft() || !gmInnen(w) || w.zaehne.fertig || w.wellenPause > 0) return;
    const auto& s = w.zaehne;
    if (w.zpTubaRunde()) {
        if (!s.welle) kreis(w.zpTuba() + V2{-1.6f, 0}, .07f, ZP_ZIEHT - .5f, s.offen ? MOGRUEN : Color{255, 120, 104, 255}, .12f, s.offen ? .22f : .1f);
    } else
        for (int k = 0; k < ZP_ZAEHNE; k++)
            if (s.schmutz[size_t(k)] > 0) kreis(w.zpZahn(k) + V2{0, k < 5 ? 1.05f : -1.05f}, .07f, .8f + .06f * sinf(T * .14f + k), GOLDGELB, .12f, .12f);
}
static void gmTakt(const Welt& w) {
    if (!w.plan.moor) return void(gmDrin = false);
    const bool da = bossDa(w) && w.boss.art == BA::Grossmaul;
    const int maul = spielPlatz(w, SA::Zaehne);
    if (w.takt < 3) gmAuf = gmBlende = 0, gmKaut = gmPlopp = -999, gmRum.fill({}), gmDrin = false;
    // Hinein ins Maul: kurz dunkel, dann ist man drin
    if (maul >= 0) {
        float x = 0;
        int n = 0;
        for (auto& p : w.sp)
            if (p.aktiv) x += p.pos.x, n++;
        x /= float(std::max(1, n));
        const float rand = w.plan.kampf[size_t(maul)].f.a.x - (gmPlatz(w) >= 0 ? 8.f : 99.f);
        const bool soll = w.zpLaeuft() || (gmPlatz(w) < w.kampfZahl + (da && w.boss.z == BZ::Befreit) && x > rand - (gmDrin ? 2.f : 0.f));
        gmBlende = std::clamp(gmBlende + (soll != gmDrin ? .09f : -.04f), 0.f, 1.f);
        if (soll != gmDrin && (gmBlende >= 1 || w.takt < 3)) gmDrin = soll, kSprung = true;
        if (gmDrin) dunkel += std::clamp(.1f - dunkel, -.05f, .05f);
    }
    for (auto& r : gmRum)
        if (r.t >= 0 && ++r.t > 70) r.t = -1;
    if (da) {
        const auto& z = w.gross;
        const auto& g = w.ge[size_t(w.boss.teil[0])];
        const float soll = z.maul == GM_AUF || z.maul == GM_KLEMMT ? 1.f : 0.f;
        gmAuf += std::clamp(soll - gmAuf, z.biss ? -.34f : -.12f, .085f);
        for (auto& f : w.gf) {
            if (!f.lebt) continue;
            if (f.hicks && f.t == f.ansage)
                for (auto& r : gmRum)
                    if (r.t < 0) {
                        r = {f.pos, int(f.nr % 3), 0};
                        break;
                    }
            if (f.stamm && f.wirkt() && w.takt % 2 == 0) {
                const float x = f.pos.x + (f.nach.x - f.pos.x) * float(f.t - f.ansage) / float(std::max(1, f.dauer));
                plus(FA::Staub, {x, f.pos.z + (zf() * 2 - 1) * f.breit}, .2f, .7f, 24, zf() < .5f ? MOWASSER : GMGRUEN, {0, .05f, 0}, zf() * 360), wackel = std::max(wackel, .12f);
            }
            if (f.strahl && f.t >= f.ansage) {
                const float a = f.winkel(f.t), l = zeigerEnde(w, f, vorn(a));
                plus(FA::Funke, f.pos + vorn(a) * (l * (.3f + .7f * zf())), .3f, .5f, 22, GMWASSER, {(zf() - .5f) * .08f, .1f, (zf() - .5f) * .08f});
            }
        }
        if (z.maul == GM_GURGELT && w.takt % 4 == 0) plus(FA::Funke, w.gmMund() - g.blick * .6f, 1.3f, .4f, 26, GMWASSER, {(zf() - .5f) * .06f, .1f, (zf() - .5f) * .06f});
        if (z.taucht > 0 && w.takt % 3 == 0) plus(FA::Funke, g.pos + V2{(zf() - .5f) * 4, (zf() - .5f) * 4}, .1f, .55f, 26, GMWASSER, {0, .07f, 0});
        if (z.fegtT > 0 && z.fegtT > z.fegtAb - 9 && z.fegtT < z.fegtAb + 9) {
            const V2 m = w.feldMitte(), hb = w.feldHalb();
            const float x = m.x + (z.platz == 0 ? 1.f : -1.f) * hb.x * (.86f - 1.72f * stGlatt(float(z.fegtT - z.fegtAb + 9) / 18));
            for (int k = 0; k < 3; k++) plus(FA::Staub, {x, m.z + z.fegt * hb.z * zf()}, .2f, .8f, 26, zf() < .5f ? MOWASSER : GMGRUEN, {(zf() - .5f) * .1f, .06f, 0}, zf() * 360);
        }
        if (z.maul == GM_KLEMMT && w.takt % 6 == 0) plus(FA::Funke, w.gmMund() - g.blick * 1.2f, 1.2f, .4f, 24, GOLDGELB, {(zf() - .5f) * .05f, .06f, (zf() - .5f) * .05f});
        if (w.boss.z == BZ::Befreit && w.takt % 150 == 60 && !gmInnen(w)) worte.push_back({w.takt / 150 % 2 ? "Aaaah!" : "Bitte einmal putzen!", w.boss.von + V2{-2.4f, -1.2f}, 0, GMGRUEN});
    } else
        gmAuf = 0;
    if (const int k = gmPlatz(w); k >= 0 && w.kampfZahl <= k && !da) {
        const auto& f = w.plan.kampf[size_t(k)].f;
        const V2 p = f.mitte() + V2{f.halb().x - 2.6f, -.8f};
        if (w.takt % 140 == 50 && imBlick(p, 24)) sagtEinmal(w.takt / 140 % 2 ? "Schnaaarch …" : "Auaaa … zzz …", p, GMGRUEN);
    }
    if (!w.zpLaeuft()) return;
    const auto& s = w.zaehne;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv) continue;
        if (s.putzt[size_t(i)] >= 0 && w.takt % 4 == i) plus(FA::Funke, w.zpZahn(s.putzt[size_t(i)]) + V2{(zf() - .5f) * 1.2f, 0}, .7f + .5f * zf(), .3f + .2f * zf(), 26, zf() < .5f ? WHITE : GMWASSER, {(zf() - .5f) * .05f, .05f, (zf() - .5f) * .05f});
        if (s.zieht[size_t(i)] && s.offen && w.takt % 6 == i) plus(FA::Funke, w.zpTuba() + V2{-1, 0}, .8f, .4f, 20, GOLDGELB, {-.06f, .06f, (zf() - .5f) * .08f});
    }
    const V2 m = w.feldMitte(), hb = w.feldHalb();
    if (s.welle && w.takt % 2 == 0) {
        const float x = w.zpWelle();
        if (x > 1e8f) plus(FA::Funke, m + V2{hb.x - .6f, (zf() - .5f) * 7}, .3f, .5f, 26, GMWASSER, {-.05f, .1f, 0});
        else plus(FA::Funke, {x - .5f, m.z + (zf() - .5f) * hb.z * 2}, .9f, .5f, 24, WHITE, {-.05f, .06f, 0});
    }
    if (w.takt % 90 == 20 && !s.fertig)
        for (int k = 0; k < ZP_ZAEHNE; k++)
            if (s.schmutz[size_t(k)] <= 0 && (k * 7 + w.takt / 90) % 3 == 0) plus(FA::Stern, w.zpZahn(k), 1.5f, .5f, 26, WHITE, {0, .02f, 0});
}
static void gmKamera(const Welt& w, V2& ziel, float& weit) {
    if (!w.plan.moor) return;
    if (w.zpLaeuft()) ziel = w.feldMitte() + V2{.6f, .9f}, weit = std::max(weit, 31.f);
    else if (bossDa(w) && w.boss.art == BA::Grossmaul && w.bossKampf()) weit = std::max(weit, 29.f);
}
// ---------- Tasten und Texte ----------
static void gmZeichen(const Welt& w) {
    if (!w.plan.moor) return;
    const float T = w.takt;
    if (!w.wahlZeit && !w.gewonnen && bossDa(w) && w.boss.art == BA::Grossmaul && w.bossKampf()) {
        const auto& z = w.gross;
        const V2 mund = w.gmMund();
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = w.sp[size_t(i)];
            if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
            const Vector2 m = bildOrt({p.pos.x, 2.9f, p.pos.z}, kam), o{std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y, 190.f, 560.f)};
            const bool quer = viewArt[i] == 2;
            if (z.maul == GM_KLEMMT && z.klemmt == i) tastenRing(o, float(z.holz) / float(std::max(1, z.holzLang)), quer, z.holz < 70 ? "Gleich bricht er!" : "festhalten!", w.takt, false, 0);
            else if (w.gmTraegt(i) >= 0) {
                if (z.maul == GM_AUF && laenge(p.pos - mund) < GM_GREIFT + .4f) tastenRing(o, 0, quer, "Balken hinein!", w.takt, false, 0);
                else viewText(z.maul == GM_AUF ? "Schnell zum Maul!" : "Warte, bis er das Maul aufreißt!", o.x, o.y - 6, 26, z.maul == GM_AUF ? GOLDGELB : WHITE, 1);
            } else if (z.maul != GM_KLEMMT && w.gmBalkenBei(i) >= 0)
                tastenRing(o, 0, quer, "Balken nehmen", w.takt, false, 0);
        }
    }
    if (w.zpLaeuft() && gmInnen(w) && !w.wahlZeit && !w.gewonnen && w.wellenPause <= 0 && !(bannerZeit > 0 && bannerOben) && !w.zaehne.fertig) {
        const auto& s = w.zaehne;
        const bool tuba = w.zpTubaRunde();
        viewText(TextFormat("Runde %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
        const int staubig = w.zpStaubig();
        viewText(tuba ? "Die Tuba" : TextFormat("Blank: %d von %d", ZP_ZAEHNE - staubig, ZP_ZAEHNE), 150, 48, 24, WHITE, 1);
        kuStand(tuba ? s.zug : float(ZP_ZAEHNE - staubig) / float(ZP_ZAEHNE), tuba ? GOLDGELB : GMWASSER, 150, 82, 200);
        const float x = w.zpWelle();
        std::vector<Vector2> belegt;  // stehen zwei nebeneinander, rückt der zweite Hinweis nach oben
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = w.sp[size_t(i)];
            if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
            const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
            Vector2 o{std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y, 190.f, 560.f)};
            const bool quer = viewArt[i] == 2;
            for (auto& b : belegt)
                if (std::fabs(b.x - o.x) < 210 && std::fabs(b.y - o.y) < 64) o.y = b.y - 64 < 130 ? b.y + 74 : b.y - 64;
            if (s.welle && x < 1e8f && p.pos.x < x && p.pos.x > x - 6) {
                tastenRing(o, 0, quer, "über die Welle!", w.takt, false, 2), belegt.push_back(o);
                continue;
            }
            if (tuba) {
                if (s.welle || laenge(p.pos - w.zpTuba()) > ZP_ZIEHT) continue;
                if (!s.offen && !s.zieht[size_t(i)]) continue;  // „warten" steht schon oben
                belegt.push_back(o);
                if (w.zpGleichZu() && s.zieht[size_t(i)]) viewText("Gleich loslassen …", o.x, o.y, 30, GOLDGELB, 1);
                else if (s.offen) tastenRing(o, s.zug, quer, "zieht!", w.takt, false, 0);
                else viewText("Loslassen!", o.x, o.y, 34, {255, 120, 104, 255}, 1);
                continue;
            }
            int k = -1;
            float nah = ZP_GREIFT;
            for (int q = 0; q < ZP_ZAEHNE; q++)
                if (const float l = laenge(p.pos - w.zpZahn(q)); s.schmutz[size_t(q)] > 0 && l < nah) nah = l, k = q;
            if (k >= 0) belegt.push_back(o), tastenRing(o, s.putzt[size_t(i)] >= 0 ? 1 - s.schmutz[size_t(k)] : 0, quer, s.putzt[size_t(i)] >= 0 ? "schrubb, schrubb!" : "putzen: halten!", w.takt, false, 0);
        }
    }
    if (gmBlende > .01f) DrawRectangle(0, 0, 1280, 720, {40, 14, 34, (unsigned char)(255 * std::min(1.f, gmBlende))});
}
static bool zpZeile(const Welt& w) {
    if (w.spiel.art != SA::Zaehne) return false;
    const auto& s = w.zaehne;
    const bool viele = w.spielerzahl() > 1;
    viewText(s.fertig                         ? "Plopp! Die Tuba ist frei!"
             : w.wellenPause > 0              ? "Zähneputzen"
             : s.welle && w.zpWelle() > 1e8f  ? "Er spült gleich! Eine Welle kommt!"
             : s.welle                        ? "Springt mit B über die Welle!"
             : w.zpGleichZu()                 ? "Gleich macht er zu …"
             : w.zpTubaRunde()                ? (s.offen ? (viele ? "Aaaaaa! Zieht alle mit Y!" : "Aaaaaa! Zieh mit Y!") : "Mmmh! Maul zu: loslassen und warten!")
             : w.spiel.runde == 1             ? (viele ? "Putzt jeden Zahn blank!" : "Putz jeden Zahn blank!")
                                              : "Zuckerschleime! Haut sie weg, sonst kleben sie die Zähne zu!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool gmDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer != "grossmaul") return false;
    GmHaltung h;
    h.dreh = dreh, h.atem = sinf(zeit * 2);
    if (tut == "wippt" || tut == "jubelt") h.auge = 2, h.auf = .18f + .14f * sinf(zeit * 3), h.roll = .04f * sinf(zeit * 2.4f);
    else if (tut == "schlaeft" || tut == "liegt") h.auge = 2;
    else h.auge = fmodf(zeit, 3.4f) < .3f ? 2 : 4;
    return gmLage(p, h, .92f), true;
}
static bool gmEreignis(const Welt& w, const Ereignis& e) {
    if (!w.plan.moor) return false;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto platsch = [&](V2 q, int n, float gr) { ringsum(FA::Funke, q, .3f, n, gr, 34, GMWASSER, .09f, .13f), plus(FA::Ring, q, .06f, 3.f, 24, MOWASSER); };
    switch (e.art) {
        case EA::GmBlubbert: sagtEinmal("Blubb!", o, MOWASSER), platsch(o, 8, .4f); return true;
        case EA::GmTaucht: platsch(o, 20, .7f), wackel = std::max(wackel, .25f); return true;
        case EA::GmNimmt: ringsum(FA::Stern, o, 1.8f, 5, .35f, 22, SPF[i], .06f, .05f); return true;
        case EA::GmLegt: plus(FA::Staub, o, .2f, .7f, 20, MORINDE, {0, .03f, 0}); return true;
        case EA::GmBalkenDa: sagtEinmal("Ein neuer Balken!", o, GOLDGELB), platsch(o, 8, .4f); return true;
        case EA::GmAuf: sagtEinmal("Haaaaa …", o + V2{0, -.6f}, GMGRUEN); return true;
        case EA::GmFrueh: return true;  // das rote X sagt es
        case EA::GmKlemmt:
            ringsum(FA::Stern, o, 1.4f, 14, .6f, 40, GOLDGELB, .1f, .08f), wackel = std::max(wackel, .4f);
            sagtEinmal(e.wert < 0 ? "Klemmt!" : "Knack! Es klemmt!", o, GOLDGELB);
            return true;
        case EA::GmKnackt: sagtEinmal("Knirsch …", o, {255, 176, 120, 255}), ringsum(FA::Staub, o, 1.6f, 6, .4f, 22, MORINDE, .05f, .05f); return true;
        case EA::GmSchnapp: sagtEinmal(e.wert > .5f ? "Knacks! Zu!" : "Klapp!", o, WHITE), ringsum(FA::Staub, o, .8f, 12, .7f, 28, MORINDE, .11f, .06f), wackel = std::max(wackel, .4f); return true;
        case EA::GmHilft: melden("Ein Glühwürmchen bringt einen Ast!", {220, 255, 140, 255}, 130); return true;
        case EA::GmHaps: sagtEinmal("Haps!", o, WHITE), wackel = std::max(wackel, .3f), plus(FA::Ring, o, .4f, 2.2f, 16, WHITE); return true;
        case EA::GmKaut: gmKaut = w.takt, sagtEinmal("Mampf, mampf … bäh!", o, SPF[i]); return true;
        case EA::GmRollt: melden("Er rollt! Springt drüber!", GMGRUEN, 80); return true;
        case EA::GmRumpelt: wackel = std::max(wackel, .3f), platsch(o, 16, .6f); return true;
        case EA::GmHebt: sagtEinmal("Wusch …", o, GMGRUEN); return true;
        case EA::GmFegt: wackel = std::max(wackel, .3f); return true;
        case EA::GmHicks: sagtEinmal("Hicks!", o, GOLDGELB), ringsum(FA::Funke, o, 1.6f, 8, .4f, 26, GMWASSER, .07f, .1f); return true;
        case EA::GmGurgelt: sagtEinmal("Gurgel, gurgel …", o, GMWASSER); return true;
        case EA::GmSpritzt: sagtEinmal("Pffffft!", o, GMWASSER); return true;
        case EA::ZpRunde: if (e.wert > 1.5f) melden(e.nach.x > .5f ? "Dahinten steckt etwas Goldenes!" : "Zuckerschleime! Noch einmal putzen!", GOLDGELB, 110); return true;
        case EA::ZpPutzt: return true;
        case EA::ZpBlank: ringsum(FA::Stern, o, 1.f, 9, .5f, 36, WHITE, .07f, .08f), sagtEinmal("Blitzblank!", o, GMZAHN); return true;
        case EA::ZpKlebt: ringsum(FA::Staub, o, 1.f, 9, .6f, 26, GMROSA, .06f, .05f), sagtEinmal("Pappt!", o, GMROSA); return true;
        case EA::ZpSpuelt: sagtEinmal("Gurgel, gurgel …", o + V2{-1.5f, 0}, GMWASSER); return true;
        case EA::ZpNass: sagtEinmal("Platsch!", o, GMWASSER), ringsum(FA::Funke, o, .6f, 10, .5f, 30, GMWASSER, .08f, .1f); return true;
        case EA::ZpAaa: sagtEinmal("Aaaaaa!", o + V2{0, -1.8f}, MOGRUEN); return true;
        case EA::ZpMmm: sagtEinmal("Mmmmh!", o + V2{0, -1.8f}, {255, 150, 130, 255}); return true;
        case EA::ZpZieht: sagtEinmal("Hau ruck!", o, GOLDGELB), ringsum(FA::Staub, o, .4f, 8, .5f, 24, GMSTAUB, .06f, .06f), wackel = std::max(wackel, .1f); return true;
        case EA::ZpKneift: sagtEinmal("Huch!", w.sp[size_t(i)].pos, SPF[i]), plus(FA::Ring, o, .4f, 2.4f, 18, {255, 150, 130, 255}), wackel = std::max(wackel, .18f); return true;
        case EA::ZpPlopp:
            gmPlopp = w.takt;
            for (int k = 0; k < 3; k++) ringsum(FA::Stern, o + V2{-1.4f * k, 0}, 1.4f, 12, .6f, 54, k % 2 ? WHITE : GOLDGELB, .09f, .13f);
            ringsum(FA::Staub, o, .6f, 26, 1.1f, 60, GMSTAUB, .13f, .08f), melden("PLOPP!", GOLDGELB, 130), wackel = std::max(wackel, .6f);
            return true;
        default: return false;
    }
}
