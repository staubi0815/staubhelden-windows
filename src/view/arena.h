// Die Arena: vier Meister mit ihren Waffen, der Klunkerkönig, besondere Wellen, Banner. Wird nur von view.cpp eingebunden. Plan: docs/ARENA.md
static Figur figM[5];
static const float M_GROSS[5] = {1.5f, 1.65f, 1.3f, 1.6f, 1.95f};
static Bild bMeister;
static float mDreh = 0, mSchritt = 0, mHoch = 0, eisDa = 0;
static Vector3 mHand{}, mRicht{0, 1, 0};  // Griff der Waffe und wohin sie zeigt
static Vector3 mKopf{}, mOben{0, 1, 0};               // Mitte des Kopfes und wo sein Scheitel hinzeigt
static Vector3 helmO{}, helmV{};                      // der abgeflogene Helm von Hammerhans
static float helmT = 999;
constexpr int M_KOPF = 12;                            // Knochen des Kopfes, bei allen Meistern gleich
static bool meisterDa(const Welt& w) { return bossDa(w) && istMeister(w.boss.art); }
static void meisterLaden() {
    static const char* const N[5] = {"meister_kette", "meister_hammer", "meister_bumerang", "meister_gold", "meister_koenig"};
    for (int i = 0; i < 5; i++)
        if (!figM[i].vao) figM[i] = ladeFigur(N[i]);
}
static float meisterHoehe(const Welt& w) { return 2.35f * M_GROSS[int(w.boss.art) - int(BA::Kettenkarl)]; }
static float schwungBild(float t, float an) {  // Überkopf: ausholen, Schlag genau bei an, steckt
    const Punkt P[5] = {{0, 2}, {an * .55f, 14}, {an - 5, 15}, {an, 20.5f}, {an + 8, 23}};
    return kurve(P, 5, t);
}
static void meisterFigur(const Welt& w) {
    if (!meisterDa(w)) {
        bMeister.anim = -1;
        return;
    }
    const auto &b = w.boss;
    const auto& m = w.meister;
    const auto& g = w.ge[b.teil[0]];
    const int wer = int(b.art) - int(BA::Kettenkarl);
    if (!figM[wer].vao) meisterLaden();
    auto& f = figM[wer];
    auto A = [&](const char* n) { return f.finde(n); };
    const V2 o = bossOrt(w);
    const float t = b.t, T = w.takt, an = std::max(1, b.ansage);
    const V2 zurKugel = m.kugel - o;
    float will = atan2f(g.blick.x, g.blick.z), folgt = .25f, y = 0;
    const char* anim = "Idle";
    float bild = T * .4f, blend = .2f;
    bool schleife = true;
    int spurVon = 0;  // 1: Schwung mit dem Hammer, 2: Wirbel mit dem Schwert
    auto hau = [&](float je) {
        anim = "2H_Melee_Attack_Chop", bild = schwungBild(t, je), schleife = false;
        if (t > je - 5 && t < je + 9) spurVon = 1;
    };
    switch (b.z) {
        case BZ::Auftritt:
        case BZ::Wandel:
            will = 0;
            anim = "Cheer", bild = t * .5f;
            y = b.z == BZ::Wandel ? .5f * fabsf(sinf(t * .16f)) : 0;
            break;
        case BZ::Laeuft:
            anim = b.art == BA::BumerangBert ? "Running_A" : "Walking_A", bild = mSchritt;
            break;
        case BZ::Wanken:
            if (b.lohn || !m.los) {  // sitzt da und sieht Sterne
                if (b.lohn || m.waffe != 1)
                    anim = "Sit_Floor_Idle", bild = t * .5f, blend = .14f, will = std::clamp(will, -1.f, 1.f);
                else  // der Hammer steckt im Boden
                    anim = "2H_Melee_Attack_Chop", bild = 23 + .8f * sinf(t * .5f), schleife = false;
            } else  // zerrt an der Kette
                anim = "2H_Melee_Idle", bild = 4 + 3 * sinf(t * .4f), schleife = false, will = atan2f(zurKugel.x, zurKugel.z);
            break;
        case BZ::Befreit:
            will = 0;
            if (t < 50)
                anim = "Sit_Floor_Idle", bild = t * .5f, blend = .12f;
            else
                anim = "Cheer", bild = T * .55f, y = .35f * fabsf(sinf(T * .11f));
            break;
        case BZ::Angriff:
            if (b.art == BA::Klunkerkoenig && b.angriff == 6) {  // hoch in die Luft, Hammer voran herunter
                const float je = b.schritt ? std::max(w.ansagezeit(w.w.br.klein), 46) : an;
                if (t < je - 40) anim = "2H_Melee_Idle", bild = t * .5f;
                else hau(je);
            } else if (b.art == BA::Klunkerkoenig && b.angriff == 7) {  // reckt die Arme zum Himmel, die Sterne kommen
                anim = "Spellcast_Raise", bild = std::min(18.f, 4 + t * .6f) + .8f * sinf(t * .3f), schleife = false;
            } else if (m.waffe == 0) {
                const bool wurf = b.angriff == 1;
                if (wurf) {
                    const float je = b.schritt ? std::max(w.ansagezeit(w.w.br.klein), 34) + 10.f : an;
                    if (t < je - 5)
                        anim = "Spellcast_Raise", bild = std::min(18.f, 5 + t * .6f), schleife = false;
                    else
                        anim = "Throw", bild = std::min(21.f, 16 + (t - je + 5) * .4f), schleife = false, blend = .5f;
                } else {  // dreht sich mit der Kugel, die Arme immer zu ihr hin
                    anim = "2H_Melee_Attack_Spinning", bild = 0, schleife = false;
                    will = atan2f(zurKugel.x, zurKugel.z) - .615f, folgt = std::min(1.f, .2f + t * .03f);
                }
            } else if (m.waffe == 1) {
                const bool klopf = b.art == BA::Hammerhans && b.angriff == 1;
                const float klein = float(std::max(w.ansagezeit(w.w.br.klein), klopf ? 30 : 38));
                hau(b.schritt ? klein : an);
                if (b.angriff == (b.art == BA::Hammerhans ? 0 : 2)) {
                    const float flug = std::min(26.f, an - 4), v = (t - an + flug) / flug;
                    if (v > 0 && v < 1) y = 2.2f * sinf(v * PI);
                }
            } else if (m.waffe == 2) {
                if (t < an + 14 || (b.phase && t > an + 24 && t < an + 54)) {
                    const float q = t < an + 14 ? t - an : t - an - 40;
                    const Punkt P[4] = {{-an, 1}, {-8, 14}, {0, 18}, {14, 24}};
                    anim = "Throw", bild = kurve(P, 4, q), schleife = false;
                } else
                    anim = "Idle";
            } else {
                if (t <= an) {
                    anim = "1H_Melee_Attack_Slice_Diagonal", bild = std::min(8.f, t * .4f), schleife = false;
                    if (b.schritt && t < 10) anim = "2H_Melee_Attack_Spinning", bild = t * 1.1f;
                } else
                    anim = "2H_Melee_Attack_Spinning", bild = (t - an) * 1.3f, schleife = true, blend = .6f, spurVon = 2;
            }
            break;
        default:
            break;
    }
    mDreh += remainderf(will - mDreh, 2 * PI) * std::min(1.f, folgt);
    mHoch += (y - mHoch) * .7f;
    if (m.sprung > .02f) mHoch = m.sprung;
    const V2 blick{sinf(mDreh), cosf(mDreh)};
    float gr = M_GROSS[wer];
    if (g.blitz > 0 && b.z != BZ::Befreit) gr *= 1 + .07f * sinf(g.blitz * .39f);
    const int nr = A(anim);
    pose(f, bMeister, nr, bild, schleife, blend);
    Rumpf r;
    bossTon(w, r);
    auto& a = ein(f, bMeister, o, mHoch, blick, gr, r.ton, r.ts, 1);
    if (b.z == BZ::Wanken) a.form[1] = 1 + .02f * sinf(t * .2f);
    if (spurVon == 1 && m.waffe == 1)
        spur(f, nr, o, blick, gr, std::max(0.f, t - 6), t, .8f, {255, 214, 110, 255}, [&](float x) {
            const bool klopf = b.art == BA::Hammerhans && b.angriff == 1;
            return schwungBild(x, b.schritt ? float(std::max(w.ansagezeit(w.w.br.klein), klopf ? 30 : 38)) : an);
        });
    if (spurVon == 2)
        spur(f, nr, o, blick, gr, std::max(0.f, t - an - 5), t - an, .8f, {255, 240, 190, 255},
             [&](float x) { return fmodf(x * 1.3f, float(f.a[nr].n - 1)); });
    // Wo die Hand gerade ist
    auto welt = [&](Vector3 p, int knochen) {
        const float* q = &bMeister.jetzt[knochen * 12];
        const float x = q[0] * p.x + q[1] * p.y + q[2] * p.z + q[3], h = q[4] * p.x + q[5] * p.y + q[6] * p.z + q[7],
                    z = q[8] * p.x + q[9] * p.y + q[10] * p.z + q[11];
        return Vector3{(blick.z * x + blick.x * z) * gr + o.x, h * gr + mHoch, (-blick.x * x + blick.z * z) * gr + o.z};
    };
    const Vector3 k0 = welt(f.k0, f.hand), k1 = welt(f.k1, f.hand), d = Vector3Subtract(k1, k0);
    mHand = Vector3Subtract(k0, Vector3Scale(d, .35f / .65f)), mRicht = Vector3Normalize(d);
    mKopf = welt({0, 1.86f, 0}, M_KOPF), mOben = Vector3Normalize(Vector3Subtract(welt({0, 2.86f, 0}, M_KOPF), mKopf));
}
static Lage& inHand(int was, float gr, Color ton = WHITE, float ts = 0) {
    return stelle(was, {mHand.x, mHand.z}, mHand.y, atan2f(mRicht.x, mRicht.z), gr,
                  acosf(std::clamp(mRicht.y, -1.f, 1.f)), ton, ts);
}
static void helmBild(const Welt& w) {  // Hammerhans: Solange der Helm sitzt, prallt alles ab
    if (w.boss.art != BA::Hammerhans) return;
    const float gr = M_GROSS[1] * 1.02f;
    if (helmT < 90) {  // davongeflogen, hüpft noch einmal und verschwindet
        const float t = helmT, y = std::max(.3f, helmO.y + helmV.y * t - .0075f * t * t), klein = std::min(1.f, (90 - t) / 14);
        stelle(T_M_HELM, {helmO.x + helmV.x * t, helmO.z + helmV.z * t}, y, t * .12f, gr * klein, t * .21f);
    }
    const auto z = w.boss.z;
    if (!w.panzerDa() && z != BZ::Auftritt && z != BZ::Wandel) return;
    const V2 blick{sinf(mDreh), cosf(mDreh)}, x{blick.z, -blick.x}, o{mOben.x, mOben.z};
    const SigTon s = zielPrallt > 0 ? sigPanzerTon(zielPrallt) : SigTon{};
    stelle(T_M_HELM, {mKopf.x, mKopf.z}, mKopf.y, mDreh, gr, asinf(std::clamp(punkt(o, blick), -1.f, 1.f)), s.c, s.s).form[3] = -asinf(std::clamp(punkt(o, x), -1.f, 1.f));
}
static void meisterBild(const Welt& w) {
    const auto& b = w.boss;
    const auto& m = w.meister;
    const float gr = M_GROSS[int(b.art) - int(BA::Kettenkarl)];
    if (figM[0].vao == 0) return;
    helmBild(w);
    if (b.z == BZ::Befreit && b.t > 40) return;  // zum Jubeln legt er sie weg
    if (m.waffe == 1) inHand(T_M_HAMMER, gr * .92f);
    if (m.waffe == 3) inHand(T_M_SCHWERT, gr * .95f);
    if (m.waffe == 2 && m.fliegen() < (b.phase ? 2 : 1) && (b.z != BZ::Angriff || b.t < b.ansage || !m.fliegen())) {
        auto& l = inHand(T_M_BUMERANG, 1.15f);
        l.kipp -= PI / 2;
    }
    if (m.waffe == 0) {
        inHand(T_M_GRIFF, gr * .85f);
        const float R = .62f;
        const Vector3 k{m.kugel.x, R + m.hoch, m.kugel.z},
            h = Vector3Add(mHand, Vector3Scale(mRicht, .32f * gr));
        const float weit = Vector3Distance(h, k), schlaff = std::clamp(2.2f - weit * .4f, 0.f, 1.2f);
        const Vector3 mitte{(h.x + k.x) / 2, std::max(.1f, (h.y + k.y) / 2 - schlaff), (h.z + k.z) / 2};
        const int n = std::max(4, int((weit + schlaff * .5f) / .3f));
        Vector3 vor = h;
        for (int i = 1; i <= n; i++) {
            const float v = (i - .5f) / n;
            Vector3 q = Vector3Lerp(Vector3Lerp(h, mitte, v), Vector3Lerp(mitte, k, v), v);
            q.y = std::max(.09f, q.y);
            const Vector3 d = Vector3Normalize(Vector3Subtract(q, vor));
            stelle(i % 2 ? T_M_GLIED : T_M_GLIED2, {q.x, q.z}, q.y, atan2f(d.x, d.z), 1.25f,
                   acosf(std::clamp(d.y, -1.f, 1.f)));
            vor = q;
        }
        const float roll = m.los && b.z == BZ::Angriff ? w.takt * .25f : 0;
        stelle(T_M_KUGEL, m.kugel, k.y, mDreh * .3f + roll, 1.15f, m.hoch > .2f ? .3f : 0);
    }
    for (const auto& f : m.flug)
        if (f.lebt && f.t >= 0) {
            stelle(T_M_BUMERANG, f.pos, 1.05f, w.takt * .55f, 1.75f, .12f, {130, 220, 255, 255}, f.eigen ? .45f : 0);
        }
}
// Die Torten für den Klunkerkönig: Das Publikum wirft sie herein
static void klTorten(const Welt& w) {
    if (w.boss.art != BA::Klunkerkoenig) return;
    const float T = float(w.takt);
    for (size_t k = 0; k < w.meister.stein.size(); k++) {  // die Edelsteine am Mantel, je Schlag kleiner
        const int nr = w.meister.stein[k];
        if (nr < 0) continue;
        const auto& g = w.ge[size_t(nr)];
        const float voll = float(w.meister.herz[k]) / float(std::max(1, w.astHerzen())), ruck = g.blitz > 0 ? .22f * sinf(float(g.blitz) * 1.6f) : 0;
        auto& l = stelle(T_M_KLUNKER, g.pos, 1.75f + mHoch + .06f * sinf(T * .1f + float(k)), T * .03f, 1.25f + .55f * voll, ruck);
        l.form[3] = .1f * sigWackel(T);
        sigAn(l, g.blitz > 6 ? SigTon{WHITE, .8f} : zielTon(w, g.pos)), leuchte(g.pos, 2.6f, .4f);
    }
    for (const auto& t : w.meister.torte) {
        if (t.z == 1) {
            const float u = std::min(1.f, float(t.t) / KL_FLUG);
            stelle(T_JU_TORTE, t.v + (t.o - t.v) * u, .3f + 18 * u * (1 - u) + 1.5f * (1 - u), T * .15f, 1.5f, .3f * sinf(T * .2f));
        } else if (t.z == 2)
            sigAn(stelle(T_JU_TORTE, t.o, .42f + .12f * sinf(T * .1f), T * .04f, 1.5f), zielTon(w, t.o)), leuchte(t.o, 3.5f, .6f);
        else if (t.z == 3 && t.wer >= 0)
            stelle(T_JU_TORTE, w.sp[size_t(t.wer)].pos, w.sp[size_t(t.wer)].y + 2.15f + .05f * sinf(T * .2f), T * .05f, 1.45f);
        else if (t.z == 4)
            stelle(T_JU_TORTE, t.o, t.h, T * .2f, 1.6f, .5f * sinf(float(t.t) * .2f));
    }
    if (w.boss.z == BZ::Wanken && w.boss.lohn && w.meister.ruhe > 0 && w.boss.t < 170) {  // Sahne mitten im Gesicht
        const V2 o = bossOrt(w), r{sinf(mDreh), cosf(mDreh)};
        stelle(T_JU_SAHNE, o + r * .95f, 1.72f + mHoch, mDreh, 2.1f);
    }
}
static void sternschnuppen(const Welt& w) {
    for (const auto& f : w.gf)
        if (f.lebt && f.stern && f.t < f.ansage) {
            const float rest = float(f.ansage - f.t) / f.ansage;
            const V2 p = f.pos + V2{rest * 5, -rest * 3};
            stelle(T_STERNGROSS, p, .4f + rest * 13, w.takt * .2f + f.nr, 1.1f, w.takt * .11f, WHITE, .3f);
        }
}
// ---------- Boden, Takt, Ereignisse ----------
static bool kettenZeiger(const Gefahr& f) { return f.form == GF::Zeiger && f.loch <= 0; }
static void ketteBoden(const Welt& w, const Gefahr& f) {  // die Bahn der fegenden Kette: hier hilft nur springen
    const float a = f.winkel(f.t), v = std::min(1.f, float(f.t) / f.ansage), in = std::min(1.f, f.t / 8.f);
    const float richtung = f.nach.z > f.nach.x ? 1.f : -1.f;
    auto e = [&](float w0) { return V2{sinf(w0), cosf(w0)}; };
    const V2 r = e(a), q{r.z, -r.x};
    const float ende = zeigerEnde(w, f, r), b = f.breit + .1f;
    auto streifen = [&](float bis, float breit, float y, Color c) {
        viereck(f.pos + r * .8f + q * breit, f.pos + r * .8f - q * breit, f.pos + r * bis - q * breit, f.pos + r * bis + q * breit, y, c);
    };
    streifen(ende, b, .052f, mitA(ROT, in * (.4f + .35f * v)));
    if (!f.wirkt()) streifen(.8f + (ende - .8f) * v, b, .054f, mitA(ROT, .5f * in));
    for (int k = 0; k < 7; k++) {  // der helle Schein zeigt, wohin sie wandert
        const V2 x = e(a + richtung * (.04f + .07f * k)), y = e(a + richtung * (.04f + .07f * (k + 1)));
        viereck(f.pos + x * .8f, f.pos + x * zeigerEnde(w, f, x), f.pos + y * zeigerEnde(w, f, y), f.pos + y * .8f, .051f,
                mitA(ROTHELL, in * (.42f - .055f * k)));
    }
}
static void arenaBoden(const Welt& w) {
    if (!w.level || !w.plan.arena) return;
    for (size_t nr : {w.plan.kampf.size() - 3, w.plan.kampf.size() - 1}) {  // die goldene Arena und die Schatzkammer: Ringe und ein großer Stern im Boden
        if (nr >= w.plan.kampf.size() || !imBlick(w.plan.kampf[nr].f.mitte(), 30)) continue;
        const V2 m = w.plan.kampf[nr].f.mitte();
        const Color GO{255, 206, 92, 255}, HELL{255, 238, 170, 255};
        kreis(m, .022f, 8.6f, mitA(GO, .9f), .42f, .16f), kreis(m, .024f, 7.7f, mitA(HELL, .8f), .1f, 0), kreis(m, .024f, 3.4f, mitA(GO, .9f), .24f, .2f);
        for (int k = 0; k < 8; k++) {
            const float a = k * PI / 4, b = PI / 8;
            const V2 aus = m + V2{sinf(a), cosf(a)} * (k % 2 ? 5.6f : 7.4f);
            viereck(m + V2{sinf(a - b), cosf(a - b)} * 2.6f, aus, aus, m + V2{sinf(a + b), cosf(a + b)} * 2.6f, .021f, mitA(k % 2 ? HELL : GO, .5f));
        }
    }
    if (const V2* q = w.portal()) {  // hierher: der Kreis füllt sich, wenn jemand wartet
        const float puls = .5f + .5f * sinf(w.takt * .08f);
        kreis(*q, .3f, 1.9f, {214, 190, 255, (unsigned char)(150 + 90 * puls)}, .1f, .16f + .1f * puls);
        if (w.portalZeit > 0) kreis(*q, .31f, 1.9f * std::min(1.f, float(w.portalZeit) / float(PORTAL_WARTET)), {170, 230, 255, 200}, .06f, .4f);
    }
    for (auto& g : w.ge)
        if (g.lebt && g.gross) kreis(g.pos, .05f, .95f * g.mal, {255, 206, 92, 190}, .14f, .2f);
    if (eisDa > .02f) {  // Eisfläche mit hellen Kratzern
        const V2 m = w.kampf >= 0 ? w.feldMitte() : V2{}, h = w.kampf >= 0 ? w.feldHalb() : V2{};
        viereck(m + V2{-h.x, -h.z}, m + V2{h.x, -h.z}, m + V2{h.x, h.z}, m + V2{-h.x, h.z}, .03f,
                {190, 232, 255, (unsigned char)(150 * eisDa)});
        for (int i = 0; i < 26; i++) {
            const float x = fmodf(i * 7.31f, 2) - 1, z = fmodf(i * 3.17f, 2) - 1;
            const V2 q = m + V2{x * h.x * .94f, z * h.z * .92f}, r{sinf(.9f + (i % 3) * .25f), cosf(.9f + (i % 3) * .25f)};
            const float l = .5f + (i % 4) * .35f;
            viereck(q, q + V2{.05f, .05f}, q + r * l + V2{.05f, .05f}, q + r * l, .034f, {255, 255, 255, (unsigned char)(130 * eisDa)});
        }
    }
    if (!meisterDa(w) || w.boss.z == BZ::Befreit) return;
    const auto& b = w.boss;
    const auto& m = w.meister;
    if (b.art == BA::Klunkerkoenig) {
        if (m.sprung > .3f) kreis(bossOrt(w), .05f, 1.9f - .15f * m.sprung, {40, 30, 62, 140}, .5f, .55f);
        if (!m.panzer)
            for (const auto& t : m.torte)
                if (t.z == 1 || t.z == 2) sigBaldBoden(t.o, 1.05f);
    }
    if (m.waffe == 0) {
        kreis(m.kugel, .05f, .7f, {40, 30, 62, 110}, .5f, .5f);  // Schatten der Kugel
        if (b.z == BZ::Angriff && b.angriff == 0 && b.t > b.ansage) kreis(m.kugel, .058f, .95f, ROTHELL, .12f, .1f);
    }
    if (b.z == BZ::Wanken && !b.lohn && m.waffe != 3) kreis(bossOrt(w), .05f, 1.7f + .12f * sinf(w.takt * .15f), GOLDGELB, .12f, .12f);
    for (const auto& f : m.flug)
        if (f.lebt && f.t >= 0) kreis(f.pos, .058f, .75f, {40, 30, 62, 120}, .5f, .5f);
}
static float portalBlitz = 0, portalAuf = 0;  // heller Schein beim Durchgehen, so weit ist das Licht im Ring schon gewachsen
static void portalBild(const Welt& w) {
    if (!w.level || !w.plan.arena) return;
    const V2* offen = w.portal();
    for (auto& q : w.plan.portale) {
        if (!imBlick(q, 14)) continue;
        const V2 o = q + V2{0, -.75f};
        const bool an = offen == &q;
        stelle(T_PORTAL, o, 0, 0, 1.08f);
        if (!an) continue;
        auto& l = stelle(T_PORTAL_LICHT, o, 1.86f, 0, 1.08f * portalAuf * (1 + .03f * sinf(w.takt * .09f)), 0, {190, 170, 255, 255}, .45f);
        l.form[3] = -w.takt * .035f;
        leuchte(q, 6.5f, .9f * portalAuf);
    }
}
static void starkBild(const Welt& w) {  // eine Krone schwebt über jedem Starken
    if (!w.level || !w.plan.arena) return;
    for (auto& g : w.ge)
        if (g.lebt && g.gross && g.z != GZ::Entsteht) stelle(T_STARKKRONE, g.pos, (g.art >= Art::Lunte && g.art <= Art::Schatz ? grossKopf(g) * g.mal + .3f : (g.art == Art::Krieger ? 2.75f : 1.95f) * g.mal * .8f + .55f) + .08f * sinf(w.takt * .1f), w.takt * .03f, 1.1f, 0, GOLDGELB, .25f);
}
static int bumerangTipp = 0, klTipp = 0;
static void arenaTaktBild(const Welt& w) {
    const Rg r = w.level && w.plan.arena ? w.regel() : Rg::Keine;
    eisDa += ((r == Rg::Eis ? 1 : 0) - eisDa) * .04f;
    portalBlitz = std::max(0.f, portalBlitz - .028f);
    helmT = std::min(999.f, helmT + 1);
    if (w.level && w.boss.art == BA::Hammerhans)
        for (auto& q : w.ereignisse)
            if (q.art == EA::PanzerAb) helmT = 0, helmO = mKopf, helmV = {-.07f * sinf(mDreh) + .05f, .3f, -.07f * cosf(mDreh)};
    portalAuf = w.portal() ? std::min(1.f, portalAuf + .03f) : 0;
    if (!w.level || !w.plan.arena) return;
    if (const V2* q = w.portal(); q && w.takt % 7 == 0) {
        const float a = zf() * 6.283f;
        plus(FA::Funke, *q + V2{sinf(a) * 1.7f, cosf(a) * 1.7f}, .1f, .34f, 60, zf() < .5f ? Color{190, 160, 255, 255} : Color{160, 230, 255, 255}, {0, .035f, 0});
    }
    if (r == Rg::Nacht) dunkel += std::clamp(.82f - dunkel, 0.f, .016f);
    for (const auto& f : w.gf)
        if (f.lebt && f.stern && f.t < f.ansage && w.takt % 2 == 0) {
            const float rest = float(f.ansage - f.t) / f.ansage;
            plus(FA::Funke, f.pos + V2{rest * 5, -rest * 3}, .5f + rest * 13, .8f, 20, {255, 226, 130, 255}, {.01f, .02f, 0});
        }
    if (!meisterDa(w)) return;
    const auto& b = w.boss;
    const auto& m = w.meister;
    const V2 o = bossOrt(w);
    if (b.z == BZ::Laeuft) mSchritt += b.art == BA::BumerangBert ? .55f : .62f;
    if (m.waffe == 0 && m.los && b.z == BZ::Angriff && w.takt % 2 == 0)
        plus(FA::Staub, m.kugel, .3f + m.hoch, .7f, 16, {255, 250, 232, 255}, {0, .01f, 0}, zf() * 360);
    if (b.z == BZ::Angriff && m.waffe == 3 && b.t > b.ansage)
        plus(FA::Staub, o, .2f, .9f, 22, {255, 240, 200, 255}, {zf() * .06f - .03f, .02f, zf() * .06f - .03f}, zf() * 360);
    for (const auto& f : m.flug)
        if (f.lebt && f.t >= 0)
            plus(FA::Funke, f.pos, 1.05f, .5f, 14, f.eigen ? Color{130, 220, 255, 255} : Color{255, 170, 90, 255});
    if (b.z == BZ::Befreit && b.t < 420 && b.t % 7 == 0) {  // Konfetti
        static const Color K[4] = {{255, 120, 130, 255}, {255, 220, 110, 255}, {130, 214, 255, 255}, {160, 236, 160, 255}};
        plus(FA::Funke, o + V2{zf() * 5 - 2.5f, zf() * 2 - 1}, 4.2f, .5f, 80, K[b.t / 7 % 4], {zf() * .03f - .015f, .03f, 0});
    }
}
static void arenaLicht(const Welt& w) {  // Nachtwelle: jeder trägt ein bisschen Licht mit sich
    if (!w.level || !w.plan.arena || dunkel < .05f) return;
    for (const auto& p : w.sp)
        if (p.aktiv) leuchte(p.pos, 5.2f, .95f);
    if (w.kampf >= 0)
        for (int s : {-1, 1}) leuchte(w.feldMitte() + V2{s * w.feldHalb().x * .8f, -w.feldHalb().z}, 5, .7f);
}
static void arenaKopf(const Welt& w) {
    if (w.portal()) return viewText("Ab durchs Portal!", 640, 8, 30, WHITE, 1);
    const int nr = std::max(1, w.arenaWelle() + (w.kampf < 0));
    if (w.kampf < 0 && w.kampfZahl < int(w.plan.kampf.size()) && w.plan.kampf[size_t(w.kampfZahl)].spiel == SA::Jux) return viewText("Spaß-Level!", 640, 8, 30, WHITE, 1);
    const char* v = w.stufe == Stufe::Hardcore || !w.leben ? "letzter Versuch" : TextFormat("noch %d %s", w.leben, w.leben == 1 ? "Versuch" : "Versuche");
    const std::string t = nr > w.arenaWellen() ? TextFormat("Welle %d   (%s)", nr, v) : TextFormat("Welle %d von %d   (%s)", nr, w.arenaWellen(), v);
    viewText(t.c_str(), 640, 8, 30, WHITE, 1);
}
static void arenaZeichen(const Welt& w) {
    if (portalBlitz > 0) DrawRectangle(0, 0, 1280, 720, {236, 226, 255, (unsigned char)(255 * std::min(1.f, portalBlitz))});
    if (const V2* q = w.portal(); q && !w.wahlZeit) {
        const Vector2 m = bildOrt({q->x, 4.6f, q->z - .75f}, kam);
        int drin = 0;
        for (auto& p : w.sp) drin += p.aktiv && laenge(p.pos - *q) < 1.9f;
        if (m.x > 1230) viewText("Zum Portal  >", 1262, 330, 40, {226, 206, 255, 255}, 2);  // es liegt noch rechts außerhalb
        else if (w.spielerzahl() > 1 && drin) viewText(TextFormat("%d von %d sind da", drin, w.spielerzahl()), m.x, std::max(56.f, m.y - 20), 36, {226, 206, 255, 255}, 1);
        else viewText(w.spielerzahl() > 1 ? "Alle ins Portal!" : "Ins Portal!", m.x, std::max(56.f, m.y - 20), 36, {226, 206, 255, 255}, 1);
    }
    if (w.boss.art == BA::Klunkerkoenig && !w.wahlZeit && bossDa(w))
        for (const auto& t : w.meister.torte) {
            if (t.z == 2 && klTipp < 6 && w.zielFest() && w.boss.panzer.seit > 25 * TAKT) {
                const Vector2 m = bildOrt({t.o.x, 1.9f, t.o.z}, kam);
                viewText("Torte holen!", m.x, m.y - 16, 30, {255, 206, 222, 255}, 1);
            }
            if (t.z == 3 && t.wer >= 0 && !w.sp[size_t(t.wer)].computer) {
                const V2 o = w.sp[size_t(t.wer)].pos;
                const Vector2 m = bildOrt({o.x, 3.7f, o.z}, kam);
                DrawCircleV({m.x - 44, m.y}, 21, WHITE), DrawCircleV({m.x - 44, m.y}, 18, {88, 170, 96, 255});
                viewText("A", m.x - 44, m.y - 17, 32, WHITE, 1), viewText("Wirf!", m.x - 16, m.y - 18, 34, WHITE);
            }
        }
    if (!meisterDa(w) || w.wahlZeit || w.boss.z != BZ::Angriff) return;
    for (const auto& f : w.meister.flug)  // auf dem Heimweg darf man ihn schlagen
        if (f.lebt && !f.eigen && f.t > 0 && bumerangTipp < 4 &&
            f.t * BUMERANG_TEMPO * DT > laenge(f.aus - f.ab)) {
            const Vector2 m = bildOrt({f.pos.x, 2.2f, f.pos.z}, kam);
            DrawCircleV(m, 21, WHITE), DrawCircleV(m, 18, {88, 170, 96, 255});
            viewText("A", m.x, m.y - 17, 32, WHITE, 1);
        }
}
static const char* regelName(Rg r) {
    static const char* const N[REGELN] = {"", "Winzlinge!", "Es wird Nacht!", "Spiegelglattes Eis!", "Riesenklapperer!", "Alle haben es eilig!", "Sternschnuppen!"};
    return N[int(r)];
}
static const char* regelRat(Rg r) {
    static const char* const N[REGELN] = {"", "Ganz viele, ganz klein", "Nur ihr leuchtet. Bleibt zusammen!", "Ihr rutscht! Früher bremsen", "Wenige, aber groß und langsam", "Bleibt in Bewegung!",
                                          "Lockt die Bande in die roten Kreise!"};
    return N[int(r)];
}
static void arenaWelleBanner(const Welt& w) {
    const auto* x = w.arenaDa();
    if (!x || x->boss != BA::Keiner) return;  // die Bosse stellen sich selbst vor
    const int nr = w.arenaWelle();
    bannerOben = false, bannerZeit = 150;
    if (x->regel != Rg::Keine) {
        snprintf(banner, 64, "%s", regelName(x->regel)), snprintf(banner2, 64, "%s", regelRat(x->regel));
        bannerZeit = 200;
    } else if (w.welle == 0) {
        snprintf(banner, 64, "%s", w.plan.kampf[size_t(w.kampf)].titel.c_str()), snprintf(banner2, 64, w.zyklus ? "Alles beginnt von vorn, aber stärker!" : "Karte %d von %d", w.echteKarten(w.kampf + 1), w.echteKarten(int(w.plan.kampf.size())));
        bannerZeit = 180;
    } else {
        snprintf(banner, 64, "Welle %d", nr);
        snprintf(banner2, 64, "%s", x->tor ? "Haltet das Tor!" : "");
    }
}
static bool arenaEreignis(const Welt& w, const Ereignis& e) {
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    const Color ERDE{176, 144, 122, 255}, WEISS{255, 250, 232, 255};
    switch (e.art) {
        case EA::KetteSaust:
            if (e.wert == 2) ringsum(FA::Staub, e.pos, 1.5f, 8, .8f, 20, WEISS, .1f, .02f);
            return true;
        case EA::Portal:
            portalBlitz = 1.15f, kSprung = true;
            ringsum(FA::Stern, e.nach, .4f, 16, .5f, 46, {214, 190, 255, 255}, .13f, .07f), plus(FA::Ring, e.nach, .3f, 6, 34, {190, 230, 255, 255});
            return true;
        case EA::Nachschub:
            melden(e.wert < e.nach.x ? "Da kommen noch mehr!" : "Die Letzten dieser Welle!", GOLDGELB, 130);
            return true;
        case EA::Starker: {
            const Art a = Art(int(e.wert));
            melden(starkRat(a), GOLDGELB, 170);
            wackel = std::max(wackel, .5f);
            ringsum(FA::Staub, e.pos, .3f, 14, 1.4f, 34, WEISS, .13f, .03f), plus(FA::Ring, e.pos, .2f, 7, 30, GOLDGELB);
            return true;
        }
        case EA::MeisterWaffe: {
            static const char* const N[4] = {"Kette!", "Hammer!", "Bumerang!", "Schwert!"};
            sagt(N[std::clamp(int(e.wert), 0, 3)], e.pos, GOLDGELB);
            plus(FA::Funke, e.pos, 2, 4, 20, {255, 240, 190, 255});
            ringsum(FA::Stern, e.pos, 2, 6, .5f, 30, WHITE, .08f, .06f);
            return true;
        }
        case EA::MeisterStuermt:
            ringsum(FA::Staub, e.pos, .2f, 9, 1.f, 24, WEISS, .1f, .02f);
            return true;
        case EA::ErdRiss:
            wackel = std::max(wackel, .8f);
            for (int k = 0; k < 6; k++) {
                const float a = e.wert + k * 1.0472f;
                const V2 r{sinf(a), cosf(a)};
                for (int s = 0; s < 6; s++) {
                    plus(FA::Staub, e.pos + r * (1.4f + s * 1.5f), .3f, 1.3f, 26.f + s * 3, ERDE, {0, .05f, 0}, zf() * 360);
                    if (s % 2) fliegt(T_FELS, {e.pos.x + r.x * (1.4f + s * 1.5f), .2f, e.pos.z + r.z * (1.4f + s * 1.5f)}, {zf() * .06f - .03f, .16f + .06f * zf(), zf() * .06f - .03f}, .3f);
                }
            }
            return true;
        case EA::BumerangWirft:
            plus(FA::Ring, e.pos, 1.2f, 1.6f, 14, {255, 200, 140, 255});
            return true;
        case EA::BumerangFang:
            return true;
        case EA::BumerangZurueck:
            bumerangTipp++;
            wackel = std::max(wackel, .3f);
            ringsum(FA::Stern, e.pos, 1.1f, 7, .5f, 26, WHITE, .1f, .06f);
            sagt("Zurück zu dir!", e.pos, {150, 226, 255, 255});
            return true;
        case EA::KlGlanz:
            klTipp++;
            wackel = std::max(wackel, .4f);
            ringsum(FA::Stern, e.pos, 1.6f, 16, .6f, 40, SIG_GRAU, .14f, .07f), plus(FA::Ring, e.pos, .3f, 8, 30, SIG_GRAU);
            return true;
        case EA::KlMatt:
            wackel = std::max(wackel, .6f);
            sagt("Mitten ins Gesicht!", e.pos, {255, 206, 222, 255}), ringsum(FA::Staub, e.pos, 2.4f, 18, 1.3f, 36, WEISS, .15f, .07f);
            return true;
        case EA::KlHieb: ringsum(FA::Funke, e.pos, 1.8f, 7, .34f, 22, {190, 236, 255, 255}, .1f, .08f), wackel = std::max(wackel, .15f); return true;
        case EA::KlSplittert: ringsum(FA::Funke, e.pos, 1.8f, 20, .55f, 40, {150, 222, 255, 255}, .16f, .13f), ringsum(FA::Stern, e.pos, 1.8f, 9, .42f, 38, WHITE, .09f, .1f), wackel = std::max(wackel, .4f); return true;
        case EA::KlTorte: return true;
        case EA::KlLiegt:
            ringsum(FA::Staub, e.pos, .2f, 6, .6f, 22, WEISS, .07f, .03f);
            return true;
        case EA::KlNimmt:
            plus(FA::Ring, e.pos, .1f, 2.2f, 16, {255, 190, 210, 255});
            return true;
        case EA::KlWirft: return true;
        case EA::KlPlatsch:
            ringsum(FA::Staub, e.pos, e.nach.x > 0 ? 2.2f : .4f, 12, 1, 30, WEISS, .12f, .06f);
            if (e.nach.x <= 0) sagt("Platsch!", e.pos, WHITE);
            return true;
        case EA::KlSprung:
            ringsum(FA::Staub, e.pos, .2f, 12, 1.1f, 28, WEISS, .12f, .04f);
            return true;
        case EA::KlLandet:
            wackel = std::max(wackel, 1.f);
            ringsum(FA::Staub, e.pos, .3f, 20, 1.6f, 40, ERDE, .19f, .05f), plus(FA::Ring, e.pos, .2f, 9, 34, GOLDGELB);
            return true;
        case EA::KlRegen:
            sagt("Es regnet Sterne!", e.pos, GOLDGELB), ringsum(FA::Stern, e.pos, 3.4f, 12, .6f, 50, GOLDGELB, .06f, .16f);
            return true;
        case EA::BumerangBonk:
            wackel = std::max(wackel, .7f);
            ringsum(FA::Stern, e.pos, 3, 12, .7f, 40, WHITE, .12f, .08f);
            sagt("Bonk!", e.pos, GOLDGELB);
            return true;
        default:
            break;
    }
    return wildeEreignis(w, e) || grosseEreignis(w, e);
}
// Riesen und Winzlinge: alles am Gegner wächst oder schrumpft mit
static void gegnerMal(const Gegner& g, size_t ab) {
    if (g.mal == 1) return;
    for (size_t i = ab; i < lagen.size(); i++) {
        auto& l = lagen[i];
        l.ort[0] = g.pos.x + (l.ort[0] - g.pos.x) * g.mal, l.ort[1] *= g.mal, l.ort[2] = g.pos.z + (l.ort[2] - g.pos.z) * g.mal;
        l.skal *= g.mal;
    }
}
