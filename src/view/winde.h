// W-5 „Das Auge des Sturms“: Husch, Pusta, Wirbel, Windsäcke, Federkissen, Band und Windhosen. Regeln in src/sim/winde.cpp, aufgerufen aus wolken.h
static const Color WIMINZE{170, 240, 224, 255}, WIROSA{255, 196, 224, 255}, WIGOLD{255, 226, 140, 255}, WISTROM{92, 148, 220, 255};  // Strom: am Boden, auf weißer Wolke zu sehen
static std::array<V2, WINDE> wiOrt;       // hier stehen sie, auch wenn der Kampf schon vorbei ist
static std::array<float, WINDE> wiDreher{};
static std::array<int, 4> wiKann{};       // so oft hat ihm schon ein Ring die Taste gezeigt
static const char* const WI_NAME[WINDE] = {"Husch", "Pusta", "Wirbel"};
static const char* wiName(const Welt& w) { return WI_NAME[size_t(w.winde.wer[0])]; }
static bool wiDa(const Welt& w) { return bossDa(w) && w.boss.art == BA::DreiWinde; }
struct WiHaltung {
    float y = 0, kipp = 0, roll = 0, hoch = 1, breit = 1, lang = 1, ts = 0;
    bool schlaeft = false, mund = false;
    Color ton = WHITE;
};
static void wiFigur(int wer, V2 o, float dreh, const WiHaltung& h, float gr = 1.12f) {
    if (wer == WI_HUSCH) gr *= 1.22f;  // der Kleinste ginge zwischen den Helden unter
    auto setz = [&](int was) {
        auto& l = stelle(was, o, h.y, dreh, gr, h.kipp, h.ton, h.ts);
        l.form[0] = h.breit, l.form[1] = h.hoch, l.form[2] = h.lang, l.form[3] = h.roll;
    };
    setz(T_WI_HUSCH + 2 * wer + h.schlaeft);
    if (wer == WI_PUSTA) setz(h.mund ? T_WI_MUND_AUF : T_WI_MUND_ZU);
}
static void wiSackBild(const Welt& w, const WiSack& q, int nr) {
    const float T = w.takt, a = q.auf;
    const int h = w.wiKoerper(WI_HUSCH);
    const V2 zu = h >= 0 && a > 0 ? norm(w.ge[size_t(w.boss.teil[size_t(h)])].pos - q.ort + V2{0, .01f}) : V2{0, 1};
    const SigTon t = zielTon(w, q.ort);
    sigAn(stelle(T_WI_MAST, q.ort + V2{.95f, -.35f}, 0, 0, 1), t);
    auto& l = stelle(T_WI_SACK, q.ort + V2{.6f, -.2f} * (1 - a), 2.f - .95f * a, atan2f(zu.x, zu.z), .92f + .1f * a, -1.32f * (1 - a) + .05f * sinf(T * .3f + nr) * a, t.c, t.s);
    l.form[0] = .7f + .35f * a, l.form[1] = (.45f + .6f * a) * (1 + .05f * sinf(T * .22f + nr)), l.form[2] = 1 + .06f * sinf(T * .17f + nr * 2);
    l.form[3] = .07f * sinf(T * .05f + nr) * (1 - a);
}
static void wiBild(const Welt& w) {
    const float T = w.takt;
    if (!wiDa(w)) {  // sie schweben schon auf ihrem Platz und finden keine Ruhe
        for (size_t k = size_t(std::max(0, w.kampfZahl)); k < w.plan.kampf.size(); k++) {
            const auto& q = w.plan.kampf[k];
            if (q.boss != BA::DreiWinde || !imBlick(q.f.mitte(), 34)) continue;
            for (int n : q.winde) {
                WiHaltung h;
                const float a = T * .02f + n * 2.1f;
                h.y = 1.1f + .2f * sinf(T * .07f + n), h.roll = .08f * sinf(T * .06f + n), h.schlaeft = w.takt / 40 % 5 == n;
                const V2 o = q.f.mitte() + V2{sinf(a), cosf(a)} * (q.winde.size() > 1 ? 3.6f : 1.2f);
                wiFigur(n, o, n == WI_WIRBEL ? T * .16f : a + PI / 2, h);
            }
        }
        return;
    }
    const auto& b = w.boss;
    const auto& s = w.winde;
    const float t = b.t;
    const int an = w.wiAn(), dran = an >= 0 && an < WINDE ? b.krone : -1;
    if (b.z != BZ::Befreit) {
        if (w.wiKoerper(WI_HUSCH) >= 0)
            for (int k = 0; k < WI_SAECKE; k++) wiSackBild(w, s.sack[size_t(k)], k);
        for (auto& q : s.kissen) {
            if (!q.z || w.wiKoerper(WI_PUSTA) < 0) continue;
            const float u = q.z == 1 ? 1 - std::clamp(float(q.t) / 50, 0.f, 1.f) : 0;
            const SigTon ton = q.z == 2 ? zielTon(w, q.o) : SigTon{};
            auto& l = stelle(T_WI_KISSEN, q.o + V2{.5f * sinf(u * 7), q.z == 3 ? .05f : 0}, q.z == 3 ? 1.95f + .04f * sinf(T * .2f) : q.z == 4 ? q.h : 6.5f * u, q.z == 4 ? T * .3f : u * 4 + .4f, 1.25f, q.z == 4 ? T * .24f : 0, ton.c, ton.s);
            l.form[1] = q.z == 2 ? 1 + .06f * sinf(T * .1f) : 1;
        }
    }
    for (int k = 0; k < s.zahl; k++) {
        const size_t n = size_t(k);
        const int wer = s.wer[n];
        const auto& g = w.ge[size_t(b.teil[n])];
        if (b.z != BZ::Befreit) wiOrt[n] = g.pos;
        V2 o = wiOrt[n];
        WiHaltung h;
        float dreh = atan2f(g.blick.x, g.blick.z);
        h.y = .34f + .13f * sinf(T * .09f + k * 2), h.hoch = 1 + .03f * sinf(T * .11f + k), h.roll = .05f * sinf(T * .05f + k);
        const bool muede = w.wiMuede(k) && w.panzerDa(), blinkt = (w.takt + k * 53) % 170 < 8;
        h.schlaeft = blinkt;
        if (wer == WI_WIRBEL && !muede && b.z != BZ::Wanken) {
            wiDreher[n] += w.wiDreht() ? (w.wiAmBand() ? .16f : .55f) : .07f;
            if (w.wiDreht() || b.z == BZ::Laeuft) dreh = wiDreher[n];
            if (w.wiDreht()) h.roll = .16f * sinf(T * .13f), h.y = .1f;
        }
        if (muede) {  // sitzt da und schläft fast. Kurz vor dem Aufwachen gehen die Augen immer wieder auf
            const bool gleich = s.muede[n] < 3 * TAKT;
            h.y = -.06f, h.hoch = .86f + .05f * sinf(T * .05f), h.breit = h.lang = 1.08f, h.schlaeft = !gleich || w.takt / 9 % 2, h.roll = gleich ? .1f * sinf(T * .7f) : .1f * sinf(T * .035f + k), dreh = .3f * sinf(float(k) * 2);
        } else if (k == dran && wer == WI_HUSCH) {
            const float f = std::clamp(t / float(std::max(1, b.ansage)), 0.f, 1.f);
            if (t < b.ansage) h.kipp = -.32f * f, h.lang = 1 - .16f * f, h.roll = .06f * sinf(T * .9f) * f, o = o - g.blick * (.35f * f);
            else h.kipp = .3f, h.lang = 1.45f, h.breit = .86f, h.y = .25f;
        } else if (k == dran && wer == WI_PUSTA) {
            const float f = std::clamp(t / float(std::max(1, b.ansage)), 0.f, 1.f), aus = t - b.ansage;
            h.mund = t > 8 && t < b.ansage + 40, h.kipp = t < b.ansage ? -.2f * f : .22f * expf(-aus * .05f);
            h.hoch = h.breit = h.lang = t < b.ansage ? 1 + .2f * f + .015f * sinf(T * .8f) * f : 1 + .2f * expf(-aus * .09f);
            h.schlaeft = t < b.ansage && f > .5f;
        }
        if (w.panzerDa() && !muede) {
            const SigTon q = sigPanzerTon(k == b.krone ? zielPrallt : 0);
            h.ton = q.c, h.ts = k == dran ? 0 : q.s * .55f;
            if (k == b.krone) h.roll += .09f * zielPrallt * sinf(zielPrallt * 18);
            if (k == dran && t < b.ansage && b.ansage - t < 16 && w.takt / 3 % 2) h.ton = SIG_ROT, h.ts = .3f;
        }
        if (muede) h.ton = SIG_GRUEN, h.ts = .16f + .1f * sigAtem(T);
        if (b.z == BZ::Wanken || b.z == BZ::Rappelt) {  // plumps, alle drei liegen
            const float f = b.z == BZ::Rappelt ? 1 - std::min(1.f, t / 30) : std::min(1.f, t / 18);
            h.kipp = -1.15f * f, h.y = .45f * f, h.schlaeft = b.z == BZ::Wanken, h.roll = .06f * sinf(T * .08f + k), h.hoch = 1 + .04f * sinf(T * .06f + k), dreh = .35f * float(k - 1), h.ton = sigOffenTon(T).c, h.ts = b.z == BZ::Wanken ? sigOffenTon(T).s : 0;
        }
        if (b.z == BZ::Auftritt) {  // wirbeln einer nach dem anderen herein
            const float f = std::clamp((t - float(k) * 16) / 34, 0.f, 1.f);
            h.y += 9 * (1 - f) * (1 - f), o = o + V2{sinf(f * 9 + k), cosf(f * 9 + k)} * (3.2f * (1 - f)), dreh += (1 - f) * 12;
        }
        if (b.z == BZ::Wandel) h.roll = .1f * sinf(T * .9f + k), h.ton = SIG_ROT, h.ts = .12f + .1f * sinf(T * .4f);
        if (b.z == BZ::Befreit) h = WiHaltung{}, h.schlaeft = true, h.hoch = .94f + .05f * sinf(T * .05f + k), h.roll = .08f * sinf(T * .03f + k), dreh = .3f * float(k - 1);  // endlich
        if (g.blitz > 0 && b.z != BZ::Befreit) h.ton = WHITE, h.ts = .35f * float(g.blitz) / 8, h.hoch *= 1 - .08f * sinf(float(g.blitz) * .39f);
        else if (g.frost > 0 && b.z != BZ::Befreit) h.ton = {130, 200, 255, 255}, h.ts = .3f;
        wiFigur(wer, o, dreh, h);
        leuchte(o, 2.8f, .3f);
        if (wer == WI_WIRBEL && b.z != BZ::Befreit) {  // sein langes Band
            const float yb = w.wiAmBand() ? 1.1f : .22f, ya = h.y + 1.2f;
            const V2 d = s.band - o;
            V2 v = o;
            float yv = ya;
            for (int q = 1; q <= 5; q++) {
                const float u = q / 5.f, lose = w.wiAmBand() ? .04f : .32f;
                const V2 z = o + d * u + V2{d.z, -d.x} * (lose * .3f * sinf(T * .3f + q * 1.4f) * (1 - u * .4f));
                const float yz = ya + (yb - ya) * u;
                vzFaden(v, yv, z, yz, 3.4f, q % 2 ? Color{255, 120, 160, 255} : Color{255, 246, 250, 255});
                v = z, yv = yz;
            }
            const SigTon ton = zielTon(w, s.band);
            stelle(T_VZ_SCHLEIFE, s.band, yb + .12f, T * .1f, 1.15f, -.5f, ton.s > 0 ? ton.c : Color{255, 120, 160, 255}, ton.s > 0 ? ton.s : .8f);
        }
    }
    for (auto& f : w.gf)
        if (f.lebt && f.hose && f.t > f.ansage - 12) {
            const float u = std::min(1.f, float(f.t - f.ansage + 12) / 14);
            for (int q = 0; q < 2; q++) stelle(T_WI_HOSE, f.pos, -.1f, T * .5f + q * 2, (.9f + .25f * q) * u, 0, WHITE, 0).form[1] = q ? .8f : 1.2f;
        }
}
static void wiBoden(const Welt& w) {
    if (!wiDa(w) || w.boss.z == BZ::Befreit) return;
    const auto& b = w.boss;
    const auto& s = w.winde;
    const float T = w.takt;
    const V2 m = w.feldMitte(), h = w.feldHalb();
    if (b.phase && s.zahl == WINDE && w.panzerDa())  // außen zieht der Wind im Kreis, in der Mitte ist es still
        for (int k = 0; k < 26; k++) {
            const float a = k * 2.399f + T * (b.phase > 1 ? .017f : .012f), r = .8f + .13f * float(k % 3), da = .5f * std::min(1.f, .4f + .6f * fabsf(sinf(T * .03f + k)));
            V2 v = m + V2{sinf(a) * h.x * r, cosf(a) * h.z * r};
            for (int q = 1; q <= 4; q++) {
                const V2 z = m + V2{sinf(a + q * .06f) * h.x * r, cosf(a + q * .06f) * h.z * r}, e = norm(z - v), n{-e.z * .05f, e.x * .05f};
                viereck(v - n, v + n, z + n, z - n, .06f, mitA(WISTROM, da * q / 4));
                v = z;
            }
        }
    for (int k = 0; k < s.zahl; k++) {
        const auto& g = w.ge[size_t(b.teil[size_t(k)])];
        const bool muede = w.wiMuede(k) && w.panzerDa();
        kreis(g.pos, .04f, .8f + g.dick * .5f, {40, 30, 70, 110}, .2f, .3f);
        if (muede) {  // so lange schläft er noch. Wer haut, füllt den Ring wieder
            const float v = float(s.muede[size_t(k)]) / float(w.wiLang());
            const bool gleich = s.muede[size_t(k)] < 3 * TAKT;
            vzRing(g.pos, .06f, g.dick + .8f, .32f, v, gleich && w.takt / 7 % 2 ? WHITE : SIG_GRUEN, {40, 30, 62, 170});
        } else if (w.panzerDa())
            sigPanzerBoden(g.pos, g.dick + .75f);
        else if (b.z == BZ::Wanken)
            sigOffenBoden(g.pos, g.dick + 1.2f, T);
    }
    if (w.wiAn() == WI_PUSTA && b.t < b.ansage) {  // alles fliegt auf ihren Mund zu
        const V2 o = w.ge[size_t(b.vorn())].pos;
        for (int k = 0; k < 22; k++) {
            const float a = k * 2.399f, r = 1.6f + 8 * (1 - fmodf(T * .022f + k * .37f, 1.f)), l = .5f + .06f * r;
            const V2 e{sinf(a), cosf(a)}, n{-e.z * .045f, e.x * .045f};
            viereck(o + e * r - n, o + e * r + n, o + e * (r + l) + n * .2f, o + e * (r + l) - n * .2f, .08f, mitA(WISTROM, .75f * std::min(1.f, (9.8f - r) * .5f)));
        }
    }
    if (w.wiDreht() && w.wiAmBand()) vzRing(s.band, .07f, .95f, .24f, float(s.zug) / 66, w.wiAmBand() >= w.wiHalten() ? SIG_GELB : SIG_GRAU, {40, 30, 62, 170});  // so weit ist er schon aufgedreht
}
static void wiTakt(const Welt& w) {
    if (w.takt < 3) wiKann = {}, wiDreher = {};
    if (w.takt % 2 == 0)  // die goldenen Waffen ziehen beim Zuschlagen eine Spur aus Funken
        for (int i = 0; i < MAX_SPIELER; i++)
            if (const auto& p = w.sp[size_t(i)]; p.aktiv && w.gold(i, Gold::Waffe) && (p.z == SZ::Angriff || p.z == SZ::Stoss || p.z == SZ::Spezial))
                plus(FA::Funke, p.pos + p.blick * (.7f + .5f * zf()) + V2{(zf() - .5f) * .9f, (zf() - .5f) * .9f}, 1.f + .5f * zf(), .28f, 20, zf() < .4f ? WHITE : GOLDGELB, {0, .012f, 0});
    if (!wiDa(w) || w.boss.z == BZ::Befreit) return;
    const auto& s = w.winde;
    for (int k = 0; k < s.zahl; k++)
        if (w.wiMuede(k) && w.panzerDa() && w.takt % 40 == k * 13) plus(FA::Funke, wiOrt[size_t(k)] + V2{.4f, 0}, 1.9f, .3f, 50, WHITE, {.006f, .02f, 0});
    if (w.wiAn() == WI_HUSCH && w.boss.t > w.boss.ansage) ringsum(FA::Staub, wiOrt[size_t(w.boss.krone)], .5f, 3, .4f, 22, WIMINZE, .05f, .02f);
    if (w.wiDreht() && w.takt % 3 == 0) ringsum(FA::Staub, wiOrt[size_t(w.boss.krone)], .2f, 2, .35f, 20, WIGOLD, .09f, .02f);
}
static void wiZeichen(const Welt& w) {
    if (!wiDa(w) || w.boss.z == BZ::Befreit) return;
    const auto& b = w.boss;
    const float T = w.takt;
    for (int k = 0; k < w.winde.zahl; k++) {
        const auto& g = w.ge[size_t(b.teil[size_t(k)])];
        if (b.z == BZ::Wanken && k != b.krone) sigOffenSterne(g.pos, 2.2f, 1.1f, T);
        if (w.wiMuede(k) && w.panzerDa())  // Zzz
            for (int q = 0; q < 3; q++) {
                const float u = fmodf(T * .009f + q * .33f, 1.f);
                const Vector2 m = bildOrt({g.pos.x + .5f + .5f * u + .12f * sinf(u * 9), 1.7f + 1.5f * u, g.pos.z}, kam);
                viewText("z", m.x, m.y, 22 + 18 * u, mitA(WHITE, std::min(1.f, 4 * (1 - u))), 1);
            }
    }
    for (int i = 0; i < MAX_SPIELER; i++) {  // die Taste, bis er es ein paarmal gemacht hat
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei || !w.panzerDa()) continue;
        auto ring = [&](V2 o, float hoch, const char* text, int welche, float voll = 0) {
            const Vector2 m = bildOrt({o.x, hoch, o.z}, kam);
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 26, 190.f, 560.f)}, voll, viewArt[i] == 2, text, w.takt, voll > 0, welche);
        };
        const auto& s = w.winde;
        const int hat = w.wiHaelt(i);
        if (hat == WI_SAECKE) {
            if (wiKann[size_t(i)] < 6 && w.wiAmBand() < w.wiHalten()) ring(p.pos, 3.4f, "Zu zweit festhalten!", 0, .01f);
        } else if (hat >= 0 || wiKann[size_t(i)] >= 6) {
        } else if (w.wiTraegt(i) >= 0) {
            if (w.wiSaugt()) ring(p.pos, 3.4f, p.zielt > 0 ? "loslassen!" : "in den Mund!", 1);
        } else if (w.wiAn() == WI_HUSCH) {
            for (auto& q : s.sack)
                if (q.wer < 0 && laenge(q.ort - p.pos) < 2.4f) ring(q.ort, 2.9f, "aufhalten!", 0);
        } else if (w.wiDreht()) {
            if (laenge(s.band - p.pos) < 2.4f) ring(s.band, 1.5f, "festhalten!", 0);
        } else
            for (auto& q : s.kissen)
                if (q.z == 2 && laenge(q.o - p.pos) < 1.7f) {
                    ring(q.o, 1.5f, "aufheben", 0);
                    break;
                }
    }
}
static bool wiEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const size_t n = size_t(std::clamp(int(e.wert), 0, 3));
    static const Color C[WINDE] = {WIMINZE, WIROSA, WIGOLD};
    const Color c = C[std::min(n, size_t(WINDE - 1))];
    switch (e.art) {
        case EA::WiMuede:
            ringsum(FA::Staub, o, .3f, 14, .8f, 34, c, .1f, .03f), plus(FA::Ring, o, .07f, 3, 22, SIG_GRUEN);
            if (w.winde.zahl == WINDE) sagtEinmal(w.zielFertig() == 1 ? "Gääähn! Haltet mich müde!" : "Gääähn!", o, c);
            return true;
        case EA::WiWach: ringsum(FA::Funke, o, 1.2f, 10, .4f, 24, WHITE, .12f, .06f), sagtEinmal("Hui! Wieder wach!", o, SIG_ROT); return true;
        case EA::WiGleich: return true;
        case EA::WiKnufft: ringsum(FA::Staub, o, 1.f, 5, .4f, 20, SIG_GRUEN, .07f, .03f); return true;
        case EA::WiSack: wiKann[n]++, ringsum(FA::Staub, o, 1.f, 6, .4f, 20, WHITE, .06f, .02f); return true;
        case EA::WiAnlauf: return true;
        case EA::WiSaust: ringsum(FA::Staub, o, .3f, 12, .8f, 26, WIMINZE, .14f, .03f), wackel = std::max(wackel, .1f); return true;
        case EA::WiFaengt: plus(FA::Ring, o, 1.f, 4, 24, GOLDGELB), ringsum(FA::Stern, o, 1.2f, 14, .55f, 40, GOLDGELB, .15f, .07f), wackel = std::max(wackel, .3f); return true;
        case EA::WiSaugt: return true;
        case EA::WiPustet:
            wackel = std::max(wackel, .22f);
            for (int k = 0; k < 16; k++) {
                const float a = atan2f(e.nach.x, e.nach.z) + (float(k) - 7.5f) * .07f;
                plus(FA::Staub, o + V2{sinf(a), cosf(a)} * 1.4f, .8f, .6f, 34, WHITE, {sinf(a) * .24f, .004f, cosf(a) * .24f});
            }
            return true;
        case EA::WiKissen: return true;
        case EA::WiNimmt: wiKann[n]++, ringsum(FA::Funke, o, .8f, 6, .3f, 18, WHITE, .07f, .04f); return true;
        case EA::WiWirft: return true;
        case EA::WiPuff: ringsum(FA::Staub, o, .3f, 7, .4f, 22, WHITE, .07f, .03f); return true;
        case EA::WiHatschi: ringsum(FA::Staub, o, 1.3f, 24, .7f, 60, WHITE, .17f, .05f), ringsum(FA::Stern, o, 1.5f, 10, .5f, 40, WIROSA, .13f, .08f), plus(FA::Ring, o, 1, 4.4f, 24, WIROSA), wackel = std::max(wackel, .3f); return true;
        case EA::WiDreht: return true;
        case EA::WiPrallt: ringsum(FA::Staub, o, .4f, 9, .6f, 24, WIGOLD, .11f, .03f), wackel = std::max(wackel, .12f); return true;
        case EA::WiBand: wiKann[n]++, plus(FA::Ring, o, .5f, 2, 18, GOLDGELB), sagtEinmal(w.wiAmBand() >= w.wiHalten() ? "Festhalten!" : "Noch einer!", o, GOLDGELB); return true;
        case EA::WiRutscht: ringsum(FA::Staub, o, .8f, 6, .4f, 20, WHITE, .07f, .03f), sagtEinmal("Abgerutscht!", o, SIG_GRAU); return true;
        case EA::WiAuf: plus(FA::Ring, o, 1, 4.4f, 24, GOLDGELB), ringsum(FA::Stern, o, 1.2f, 16, .55f, 40, {255, 130, 170, 255}, .16f, .07f), wackel = std::max(wackel, .26f); return true;
        case EA::WiHose: return true;
        default: return false;
    }
}
static bool wiDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {  // im Buch
    if (wer == "goldwaffen") return stelle(T_WI_WAFFEN, p, .35f + .05f * sinf(zeit * 2), dreh + .35f * sinf(zeit), 1.15f), leuchte(p, 3, .9f), true;
    const int k = wer == "husch" ? 0 : wer == "pusta" ? 1 : wer == "wirbel" ? 2 : -1;
    if (k < 0) return false;
    WiHaltung h;
    h.schlaeft = tut == "schlaeft" || fmodf(zeit + k * .9f, 3.1f) < .13f;
    h.y = tut == "schlaeft" ? 0 : .3f + .12f * sinf(zeit * 3 + k), h.hoch = 1 + .03f * sinf(zeit * (tut == "schlaeft" ? 1.6f : 3.4f) + k), h.roll = tut == "zittert" ? .06f * sinf(zeit * 26) : .06f * sinf(zeit * 1.4f + k);
    if (tut == "jubelt") h.y += .3f * fabsf(sinf(zeit * 4.4f + k));
    if (tut == "ruft") h.mund = fmodf(zeit, 1.6f) < .8f;
    wiFigur(k, p, k == 2 && tut == "dreht" ? zeit * 9 : dreh, h, 1.05f);
    return true;
}
