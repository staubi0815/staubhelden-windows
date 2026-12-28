// W-6 Nimbus, der Himmelswal: sein Rücken, sein Kopf, sein Bauch, die Regenwolken und die Schatten. Regeln in src/sim/nimbus.cpp, aufgerufen aus wolken.h
static const Color NIWASSER{120, 200, 252, 255}, NISCHATTEN{52, 36, 88, 255}, NIURSTAUB{150, 118, 206, 255};
static std::array<Bild, MAX_SPIELER> niPose;
static std::array<float, MAX_SPIELER> niLauf{};
static std::array<V2, MAX_SPIELER> niVorher{};
static std::array<int, 4> niKann{};  // so oft hat ihm schon ein Ring die Taste gezeigt
static float niBebt = 0;  //: gerade gehickst
static bool niDa(const Welt& w) { return bossDa(w) && w.boss.art == BA::Nimbus; }
static const Kampfplatz* niPlatz(const LevelPlan& p, int teil) {
    for (auto& k : p.kampf)
        if (k.boss == BA::Nimbus && k.nimbus == teil) return &k;
    return nullptr;
}
static bool niImBauch(const Welt& w, float x) {
    for (auto& f : w.plan.boden)
        if (f.wal == 2 && x > f.a.x - 1 && x < f.b.x + 1) return true;
    return false;
}
struct NiGesicht {
    float y = 0, kipp = 0, hoch = 1, roll = 0;
    int auge = 0;  // 0 offen, 1 wirr, 2 froh, 3 müde
    float maul = 0;
    Color ton = WHITE;
    float ts = 0;
};
static void niKopf(V2 o, float dreh, const NiGesicht& h, float gr = 1) {
    auto setz = [&](int was, float hoch = 1) {
        auto& l = stelle(was, o, h.y, dreh, gr, h.kipp, h.ton, h.ts);
        l.form[1] = h.hoch * hoch, l.form[3] = h.roll;
    };
    setz(T_NI_KOPF), setz(T_NI_AUGE + h.auge);
    if (h.maul > 0) setz(T_NI_MAUL_AUF);
    else setz(T_NI_MAUL_ZU);
}
static void niRegenBild(const Welt& w) {
    const float T = w.takt;
    for (auto& q : w.winde.kissen) {
        if (!q.z) continue;
        const float u = q.z == 1 ? 1 - std::clamp(float(q.t) / 50, 0.f, 1.f) : 0;
        const SigTon ton = q.z == 2 ? zielTon(w, q.o) : SigTon{};
        auto& l = stelle(T_NI_REGEN, q.o + V2{.5f * sinf(u * 7), q.z == 3 ? .05f : 0}, q.z == 3 ? 1.95f + .05f * sinf(T * .2f) : q.z == 4 ? q.h : .28f + .1f * sinf(T * .07f + q.o.x) + 6 * u, q.z == 4 ? T * .3f : .3f * sinf(T * .04f + q.o.z), 1.25f, q.z == 4 ? T * .2f : 0, ton.c, ton.s);
        l.form[1] = q.z == 2 ? 1 + .07f * sinf(T * .1f) : 1;
    }
}
static void niSchattenBild(const Welt& w, int k) {  // sieht aus wie sein Held, nur ganz dunkel und mit dessen Rand
    const auto& q = w.nimbus.schatten[size_t(k)];
    if (q.ge < 0) return;
    const auto& g = w.ge[size_t(q.ge)];
    const auto& p = w.sp[size_t(q.wem)];
    auto& f = figurVon(int(p.held));
    static std::array<Figur*, MAX_SPIELER> war{};
    auto& b = niPose[size_t(k)];
    if (war[size_t(k)] != &f) b.anim = -1, war[size_t(k)] = &f;
    const float weg = laenge(g.pos - niVorher[size_t(k)]), T = w.takt;
    niVorher[size_t(k)] = g.pos;
    niLauf[size_t(k)] += .42f + std::min(.5f, weg * 7);
    const bool fern = p.held == Held::Magier || p.held == Held::Schnitzer || p.held == Held::Klapper;
    if (q.z) {  // holt weit aus, dann schlägt er zu
        const float f1 = float(q.t) / float(std::max(1, q.dauer - 26));
        pose(f, b, f.finde(fern ? "Spellcast_Raise" : p.held == Held::Schuetze ? "1H_Ranged_Shoot" : "1H_Melee_Attack_Chop"), f1 < 1 ? 9 * f1 : 9 + (f1 - 1) * 26, false, .2f);
    } else
        pose(f, b, f.finde(q.ruhe ? "Hit_A" : weg > .01f ? "Running_A" : "Idle"), q.ruhe ? float(14 - q.ruhe) : niLauf[size_t(k)] * 1.1f, !q.ruhe, .15f);
    const bool flackert = w.nimbus.tausch > 9 * TAKT - 70 && w.takt / 5 % 2;  // gleich sieht er anders aus
    const float a = g.blitz > 5 ? .5f : flackert ? .45f : .8f;
    auto& l = ein(f, b, g.pos, .06f + .05f * sinf(T * .1f + k), g.blick, .98f, g.blitz > 5 || flackert ? WHITE : NISCHATTEN, a);
    l.wer = q.wem + 1;
}
static void niTeilBild(const Welt& w, int teil, V2 m, V2 h, bool an) {  // an: Hier wird gerade gekämpft
    const float T = w.takt;
    const auto& b = w.boss;
    const auto& s = w.nimbus;
    const float t = b.t, f = std::clamp(t / float(std::max(1, b.ansage)), 0.f, 1.f);
    const bool frei = w.kampfZahl > int(niPlatz(w.plan, teil) - w.plan.kampf.data()) || (an && b.z == BZ::Befreit);
    const auto* g = an ? &w.ge[size_t(b.teil[0])] : nullptr;
    const bool ko = an && (b.z == BZ::Wanken || b.z == BZ::Rappelt), panzer = an && w.panzerDa();
    const float liegt = !ko ? 0 : b.z == BZ::Rappelt ? 1 - std::min(1.f, t / 30) : std::min(1.f, t / 18);
    auto haut = [&](NiGesicht& n) {
        if (panzer) { const SigTon q = sigPanzerTon(zielPrallt); n.ton = q.c, n.ts = q.s * .42f; }
        if (ko) n.ton = sigOffenTon(T).c, n.ts = b.z == BZ::Wanken ? sigOffenTon(T).s : 0;
        if (an && b.z == BZ::Wandel) n.ton = SIG_ROT, n.ts = .12f + .1f * sinf(T * .4f);
        if (g && g->blitz > 0) n.ton = WHITE, n.ts = .35f * float(g->blitz) / 8;
    };
    if (teil == NI_RUECKEN) {
        for (float v : {-1.f, 1.f}) stelle(T_NI_FLOSSE, m + V2{v * h.x * .5f, h.z + 1.3f}, -.9f, 0, 1.15f, .16f * sinf(T * .035f + v)).form[3] = .1f * v;
        stelle(T_NI_SCHWANZ, m + V2{-h.x - .4f, -h.z - 2.6f}, -.7f, .5f, 1.55f, .2f * sinf(T * .03f));
        const bool holt = an && w.niAn() == NI_HOLT && t < b.ansage;
        const float eng = holt ? 1 - .12f * f + .03f * sinf(T * .8f) * f : 1 + .1f * niBebt;
        stelle(T_NI_BLAS, m, 0, 0, eng);
        if (frei) return;
        NiGesicht n;
        n.y = -.55f + (an ? .28f * float(w.zielFertig()) : 0) + (holt ? .35f * f : 0) + .05f * sinf(T * .06f) + .5f * niBebt;
        n.hoch = 1 + .03f * sinf(T * .09f), n.roll = holt ? .07f * sinf(T * .9f) * f : .04f * sinf(T * .05f);
        n.y += .45f * liegt, n.kipp = .5f * liegt * sinf(T * .05f), n.roll += .3f * liegt;
        haut(n);
        auto& l = stelle(T_NI_PFROPF, m, n.y, .5f * sinf(T * .02f), 1.12f, n.kipp, n.ton, n.ts);
        l.form[1] = n.hoch, l.form[3] = n.roll;
        return;
    }
    if (teil == NI_MAUL) {
        const V2 o = g ? g->pos : V2{m.x + h.x - 1.3f, m.z};
        NiGesicht n;
        n.y = -.15f + .1f * sinf(T * .03f), n.hoch = 1 + .015f * sinf(T * .06f), n.auge = w.takt % 190 < 9 ? 2 : 0;
        float dreh = -PI / 2 + .5f + (g && !frei ? .5f * (atan2f(g->blick.x, g->blick.z) + PI / 2) : 0);
        if (frei) n.maul = 1, n.auge = 2;
        else if (an) {
            if (w.niSaugt()) n.maul = 1, n.auge = 0, n.hoch = 1 + .07f * f + .01f * sinf(T * .7f), n.kipp = -.07f * f, n.roll = .012f * sinf(T * .9f) * f;
            else if (w.niAn() == NI_HOLT) n.maul = t >= b.ansage && t < b.ansage + 40, n.auge = 2, n.kipp = .1f * expf(-(t - b.ansage) * .05f), n.hoch = 1 - .06f * expf(-(t - b.ansage) * .05f);
            else if (w.niAn() == NI_REIHEN || w.niAn() == NI_WELLE) n.maul = t > b.ansage - 14 && w.takt / 12 % 3, n.auge = 0;
            if (ko) n.auge = 1, n.y -= .9f * liegt, n.kipp = .1f * liegt, n.maul = w.takt / 30 % 2 && b.z == BZ::Wanken;
        }
        haut(n);
        if (w.niSaugt() && panzer) n.ts = 0;
        niKopf(o, dreh, n, 1.12f);
        if (an && b.z != BZ::Befreit) niRegenBild(w);
        return;
    }
    for (int k = -3; k <= 3; k++) stelle(T_NI_RIPPE, m + V2{float(k) * 4.4f, -h.z - 1.7f}, -.1f, 0, 1.2f, .03f * sinf(T * .03f + k * .4f)).form[1] = 1.12f + .03f * sinf(T * .03f);
    if (frei && !(an && t < 60)) return;
    NiGesicht n;
    const float weg = frei ? std::max(0.f, 1 - t / 60) : 1;  // vor Schreck zerstiebt er
    n.y = .08f + .1f * fabsf(sinf(T * .045f)), n.hoch = 1 + .06f * sinf(T * .09f), n.roll = .05f * sinf(T * .05f);
    n.kipp = -1.05f * liegt, n.y += .5f * liegt;
    haut(n);
    const V2 o = g ? g->pos : V2{m.x, m.z - h.z * .3f};
    auto& l = stelle(T_NI_URSTAUB, o, n.y, g ? atan2f(g->blick.x, g->blick.z) : 0, .92f * weg, n.kipp, n.ton, n.ts);
    l.form[1] = n.hoch, l.form[3] = n.roll;
    if (!an) return;
    if (panzer)
        for (int k = 0; k < MAX_SPIELER; k++) niSchattenBild(w, k);
}
static void niBild(const Welt& w) {
    const bool wal = niPlatz(w.plan, NI_RUECKEN) || niPlatz(w.plan, NI_MAUL) || niPlatz(w.plan, NI_BAUCH);
    if (!wal) return;
    const float T = w.takt;
    for (auto& f : w.plan.boden) {  // seine Haut liegt über dem Wolkenboden
        if (!f.wal || !imBlick(f.mitte(), 26 + f.halb().x)) continue;
        const int was = f.wal == 1 ? T_NI_HAUT : T_NI_BAUCH;
        auto& l = stelle(was, f.mitte(), .012f * float((&f - w.plan.boden.data()) % 3), 0, 1);  // wo zwei aneinanderstoßen, liegt eine etwas höher
        l.form[0] = (f.halb().x + .7f) / 14.f, l.form[2] = (f.halb().z + .7f) / 11.f;
        if (f.halb().x < 9) continue;
        auto& u = stelle(was, f.mitte() + V2{0, -1}, -1.5f, 0, 1, 0, f.wal == 1 ? Color{60, 92, 160, 255} : Color{92, 36, 78, 255}, .35f);  // so breit ist er darunter
        u.form[0] = (f.halb().x + (f.wal == 1 ? 4 : 20)) / 14.f, u.form[2] = (f.halb().z + (f.wal == 1 ? 4.5f : 17)) / 11.f;
    }
    for (int teil = 0; teil < NI_TEILE; teil++)
        if (const auto* k = niPlatz(w.plan, teil); k && imBlick(k->f.mitte(), 36)) niTeilBild(w, teil, k->f.mitte(), k->f.halb(), niDa(w) && w.nimbus.teil == teil);
    if (const auto& f = w.plan.boden.back(); f.wal == 1 && imBlick(w.plan.ziel, 30)) {  // am Ende: wieder oben, und die Fontäne glitzert
        const V2 o = w.plan.ziel + V2{-1.5f, -5};
        stelle(T_NI_BLAS, o, 0, 0, 1 + .02f * sinf(T * .06f));
        stelle(T_NI_SCHWANZ, {f.b.x - 1.6f, f.a.z - 1}, -.5f, -.4f, 1.6f, .3f * sinf(T * .05f));
    }
    if (!niDa(w)) return;
    const auto& s = w.nimbus;
    if (s.teil == NI_RUECKEN && w.boss.z != BZ::Befreit)
        for (int k = 0; k < NI_SEILE; k++) {
            const V2 o = s.seil[size_t(k)];
            sigAn(stelle(T_NI_TAU, o, 0, .4f * k, 1.25f), zielTon(w, o));
            if (const int i = s.wer[size_t(k)]; i >= 0) {
                const V2 h = w.sp[size_t(i)].pos;
                vzFaden(o, 1.2f, h + norm(o - h + V2{.01f, 0}) * .4f, .95f, 3.4f, {240, 200, 130, 255});
            }
        }
    for (auto& f : w.gf) {
        if (!f.lebt) continue;
        const float u = float(f.t - f.ansage) / float(std::max(1, f.dauer));
        if (f.form == GF::Bahn && f.lang > 1 && f.t > f.ansage - 24) {  // ein Boot oder ein Schwall Wasser
            const V2 r = norm(f.nach - f.pos), o = f.pos + (f.nach - f.pos) * std::max(0.f, u) - r * (std::max(0.f, -u) * 4);
            const float d = atan2f(r.x, r.z);
            if (s.teil == NI_MAUL) stelle(T_NI_BOOT, o, .1f + .12f * sinf(T * .3f + o.z), d, 1.25f, .1f * sinf(T * .23f + o.z)).form[3] = .12f * sinf(T * .31f + o.z);
            else stelle(T_NI_SCHWALL, o, -.05f, d, 1.f).form[1] = 1.15f + .15f * sinf(T * .4f + o.z);
        } else if (f.form == GF::Bahn && f.dauer == 12 && u >= 0 && u <= 1)
            stelle(T_AB_BOLZEN, f.pos + (f.nach - f.pos) * u, .9f, PI / 2 - atan2f(f.nach.z - f.pos.z, f.nach.x - f.pos.x), 1.6f, 0, NISCHATTEN, .8f);
    }
}
static void niBoden(const Welt& w) {
    if (!niDa(w) || w.boss.z == BZ::Befreit) return;
    const auto& b = w.boss;
    const auto& s = w.nimbus;
    const float T = w.takt;
    const auto& g = w.ge[size_t(b.teil[0])];
    if (w.panzerDa()) sigPanzerBoden(g.pos, g.dick + .75f);
    else if (b.z == BZ::Wanken) sigOffenBoden(g.pos, g.dick + 1.3f, T);
    if (w.niHolt()) {  // so lange noch, und so viele halten schon
        const float f = float(b.t) / float(std::max(1, b.ansage));
        vzRing(g.pos, .07f, 2.55f, .34f, 1 - f, f > .7f && w.takt / 6 % 2 ? WHITE : w.niFest() == w.niStehen() ? SIG_GRUEN : SIG_ROT, {40, 30, 62, 170});
        for (int k = 0; k < NI_SEILE; k++)
            if (const int i = s.wer[size_t(k)]; i >= 0) vzRing(s.seil[size_t(k)], .06f, .95f, .24f, 1, SPF[i], SPF[i]);
    }
    if (w.niSaugt())  // alles fliegt auf sein Maul zu
        for (int k = 0; k < 30; k++) {
            const float a = -PI / 2 + (fmodf(k * .618f, 1.f) - .5f) * 2.3f, r = 2.4f + 15 * (1 - fmodf(T * .02f + k * .37f, 1.f)), l = .6f + .05f * r;
            const V2 e{sinf(a), cosf(a)}, n{-e.z * .05f, e.x * .05f};
            viereck(g.pos + e * r - n, g.pos + e * r + n, g.pos + e * (r + l) + n * .2f, g.pos + e * (r + l) - n * .2f, .08f, mitA({92, 148, 220, 255}, .7f * std::min(1.f, (17.4f - r) * .3f)));
        }
    if (s.teil == NI_BAUCH && w.panzerDa())
        for (auto& q : s.schatten)
            if (q.ge >= 0) {  // seine Farbe am Boden: So sieht man, wem er gehört
                const V2 o = w.ge[size_t(q.ge)].pos;
                kreis(o, .045f, .78f, SPF[q.wem], .2f, .35f);
                vzRing(o, .06f, .98f, .13f, float(q.leben) / float(std::max(1, w.niHerzen())), WHITE, {40, 30, 62, 150});
            }
}
static void niTakt(const Welt& w) {
    if (w.takt < 3) niKann = {}, niDunkel = 0;
    niBebt *= .9f;
    if (const auto& f = w.plan.boden.back(); f.wal == 1 && w.takt % 3 == 0 && imBlick(w.plan.ziel, 30)) {
        const V2 o = w.plan.ziel + V2{-1.5f, -5};
        plus(w.takt % 2 ? FA::Stern : FA::Funke, o + V2{(zf() - .5f) * .8f, (zf() - .5f) * .6f}, .6f, .45f, 60, w.takt % 4 ? GOLDGELB : WHITE, {(zf() - .5f) * .07f, .15f + .06f * zf(), (zf() - .5f) * .05f});
    }
    const float soll = niImBauch(w, kMitte.x) ? .62f : 0;
    niDunkel += std::clamp(soll - niDunkel, -.012f, .012f);
    if (!niDa(w) || w.boss.z == BZ::Befreit) return;
    const auto& b = w.boss;
    const V2 o = w.ge[size_t(b.teil[0])].pos;
    if (w.niHolt() && w.takt % 4 == 0) plus(FA::Staub, o + V2{(zf() - .5f) * 2.4f, (zf() - .5f) * 2}, .5f, .4f, 26, WHITE, {0, .05f, 0});
    if (w.niHolt() && b.t * 2 > b.ansage) wackel = std::max(wackel, .05f + .08f * float(b.t) / float(b.ansage));
    if (w.nimbus.teil == NI_BAUCH && w.panzerDa() && w.takt % 9 == 0)
        for (auto& q : w.nimbus.schatten)
            if (q.ge >= 0) plus(FA::Staub, w.ge[size_t(q.ge)].pos + V2{(zf() - .5f) * .7f, (zf() - .5f) * .5f}, .3f + zf(), .3f, 26, NISCHATTEN, {0, .02f, 0});
}
static void niZeichen(const Welt& w) {
    if (!niDa(w) || !w.panzerDa()) return;
    const auto& s = w.nimbus;
    for (int i = 0; i < MAX_SPIELER; i++) {  // die Taste, bis er es ein paarmal gemacht hat
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
        auto ring = [&](V2 o, float hoch, const char* text, int welche, float voll = 0) {
            const Vector2 m = bildOrt({o.x, hoch, o.z}, kam);
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 26, 190.f, 560.f)}, voll, viewArt[i] == 2, text, w.takt, voll > 0, welche);
        };
        if (w.niHolt() && niKann[size_t(i)] < 6) {
            if (std::find(s.wer.begin(), s.wer.end(), i) != s.wer.end()) continue;
            for (int k = 0; k < NI_SEILE; k++)
                if (s.wer[size_t(k)] < 0 && laenge(s.seil[size_t(k)] - p.pos) < 2.6f) {
                    ring(s.seil[size_t(k)], 1.9f, "festhalten!", 0);
                    break;
                }
        } else if (s.teil == NI_MAUL && niKann[size_t(i)] < 6) {
            if (w.wiTraegt(i) >= 0) {
                if (w.niSaugt()) ring(p.pos, 3.4f, p.zielt > 0 ? "loslassen!" : "ins Maul!", 1);
            } else
                for (auto& q : w.winde.kissen)
                    if (q.z == 2 && laenge(q.o - p.pos) < 1.7f) {
                        ring(q.o, 1.6f, "aufheben", 0);
                        break;
                    }
        }
    }
}
static bool niEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const size_t n = size_t(std::clamp(int(e.wert), 0, 3));
    switch (e.art) {
        case EA::NiHolt: return true;
        case EA::NiFest: niKann[n]++, plus(FA::Ring, o, .5f, 2, 18, GOLDGELB), ringsum(FA::Funke, o, .8f, 6, .3f, 18, WHITE, .07f, .04f); return true;
        case EA::NiHicks:
        case EA::NiSteckt: {
            const bool gut = e.art == EA::NiSteckt;
            niBebt = 1, wackel = std::max(wackel, gut ? .5f : 1.f);
            if (gut) plus(FA::Ring, o, .07f, 6, 30, SIG_GRUEN), ringsum(FA::Stern, o, 1.6f, 16, .6f, 44, GOLDGELB, .15f, .1f), sagtEinmal("Mmmpf!", o, SIG_GRUEN);
            else {
                for (int k = 0; k < 3; k++) plus(FA::Ring, o, .07f, 6.f + 5 * k, 26 + 6.f * k, NIWASSER);
                for (int k = 0; k < 4; k++) ringsum(FA::Staub, o, .8f + k, 10, 1.1f, 46, k % 2 ? WHITE : NIWASSER, .07f + .03f * k, .16f + .05f * k);
                sagtEinmal("HICKS!", o, SIG_ROT);
                if (e.wert > 0 && e.wert < e.nach.x) sagtEinmal("Alle festhalten!", o + V2{0, 2}, GOLDGELB);
            }
            return true;
        }
        case EA::NiFliegt: ringsum(FA::Staub, o, .4f, 10, .7f, 30, WHITE, .12f, .1f); return true;
        case EA::NiKlein: niBebt = std::max(niBebt, .5f); return true;
        case EA::NiRegen:
            if (e.wert < .5f) ringsum(FA::Staub, o, 1.4f, 14, .7f, 40, NIWASSER, .04f, .22f);
            return true;
        case EA::NiReihen: return true;
        case EA::NiSaugt: sagtEinmal("Haaaa …", o + V2{-2, 0}, NIWASSER); return true;
        case EA::NiPrustet:
            wackel = std::max(wackel, .5f);
            for (int k = 0; k < 26; k++) {
                const float a = atan2f(e.nach.x, e.nach.z) + (float(k) - 12.5f) * .026f, v = .32f + .14f * zf();
                plus(k % 3 ? FA::Staub : FA::Funke, o + V2{sinf(a), cosf(a)} * 1.8f, 1.f + .8f * zf(), .75f, 44, k % 2 ? WHITE : NIWASSER, {sinf(a) * v, .004f, cosf(a) * v});
            }
            return true;
        case EA::NiSchluck: niKann[n]++, ringsum(FA::Staub, o + V2{-1.6f, 0}, 1.6f, 16, .6f, 36, NIWASSER, .12f, .08f), plus(FA::Ring, o + V2{-1.6f, 0}, 1.4f, 4, 24, GOLDGELB), sagtEinmal("Gluck!", o + V2{-2, 0}, NIWASSER), wackel = std::max(wackel, .25f); return true;
        case EA::NiSchatten: niVorher = {}; return true;
        case EA::NiHoltAus: return true;
        case EA::NiTrifft: ringsum(FA::Staub, o, 1.f, 8, .5f, 24, NIURSTAUB, .1f, .05f), ringsum(FA::Funke, o, 1.1f, 5, .35f, 18, WHITE, .11f, .06f), wackel = std::max(wackel, .14f); return true;
        case EA::NiZerplatzt: ringsum(FA::Staub, o, .6f, 20, 1.f, 50, NIURSTAUB, .15f, .06f), ringsum(FA::Stern, o, 1.2f, 10, .5f, 40, SPF[n], .13f, .1f), plus(FA::Ring, o, .5f, 4, 24, SPF[n]), wackel = std::max(wackel, .35f); return true;
        case EA::NiFlackert: sagtEinmal("Hihi! Tauschen!", o, NIURSTAUB); return true;
        case EA::NiTausch: ringsum(FA::Staub, o, .8f, 10, .6f, 26, SPF[n], .08f, .06f); return true;
        default: return false;
    }
}
static bool niDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {  // im Buch
    if (wer == "nimbus" || wer == "nimbusfroh") {
        const bool hickst = tut == "hickst" && fmodf(zeit, 2.4f) < .35f;
        auto& l = stelle(wer == "nimbus" ? T_NI_GANZ : T_NI_GANZ_M, p, .25f + .12f * sinf(zeit * 1.4f) + (hickst ? .45f : 0), dreh, 1.f, tut == "schlaeft" ? .05f : .05f * sinf(zeit * 1.1f));
        l.form[1] = hickst ? 1.12f : 1 + .02f * sinf(zeit * 2);
        return true;
    }
    if (wer == "urstaub") return stelle(T_NI_URSTAUB, p, .05f + .06f * fabsf(sinf(zeit * 2.4f)), dreh, .55f).form[1] = 1 + .05f * sinf(zeit * 4), true;
    if (wer == "regenwolke") return stelle(T_NI_REGEN, p, .9f + .12f * sinf(zeit * 2 + p.x), dreh, 1.f), true;
    return false;
}
