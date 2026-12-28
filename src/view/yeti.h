// 3-5 Der Brummelyeti. Wird nur von view.cpp eingebunden.
struct YetiHaltung {
    float y = 0, kipp = 0, roll = 0, hoch = 1, arm[2] = {}, raus[2] = {.3f, .3f}, schritt = 0;
};
static YetiHaltung yetiH;
static float yetiWinkel = 0, yetiDreh = 0, yetiSchnee = 1;
static bool yetiDa(const Welt& w) { return bossDa(w) && w.boss.art == BA::Brummelyeti; }
static float yetiGross(float masse) { return 1.05f + .42f * masse; }
static void yetiFigur(const Rumpf& r, const YetiHaltung& h, bool froh, float schnee, Color ton, float ts) {
    const V2 vor{sinf(r.dreh), cosf(r.dreh)}, quer{vor.z, -vor.x};
    for (int s : {-1, 1}) {
        const float hub = std::max(0.f, sinf(h.schritt + (s > 0 ? PI : 0))) * .3f;
        stelle(T_YETI_FUSS, r.p + quer * (s * .46f * r.s) + vor * ((.05f + hub * .5f) * r.s),
               std::max(0.f, r.y + .3f * r.s * (1 - h.hoch)) + hub * r.s, r.dreh + s * .25f, r.s, 0, ton, ts);
    }
    auto& k = r.an(froh ? T_YETI_FROH : T_YETI_RUMPF, 0, 0, 0);
    k.form[1] = h.hoch;
    if (schnee > .03f) {
        auto& q = r.an(T_YETI_SCHNEE, 0, 0, 0);
        const float g = .82f + .2f * schnee;
        q.form[0] = q.form[2] = g, q.form[1] = h.hoch * (.9f + .11f * schnee);
    }
    for (int s = 0; s < 2; s++) {
        const float v = s ? 1.f : -1.f;
        r.an(T_YETI_ARM, v * .84f, 1.86f * h.hoch, .08f, 0, h.arm[s], v * h.raus[s]);
    }
}
static YetiHaltung yetiSoll(const Welt& w) {
    auto& b = w.boss;
    const float T = w.takt, t = b.t, an = std::max(1, b.ansage);
    YetiHaltung h;
    h.hoch = 1 + .02f * sinf(T * .06f);
    h.raus[0] = h.raus[1] = .3f + .04f * sinf(T * .06f);
    switch (b.z) {
        case BZ::Auftritt:  // stapft aus dem Schnee hoch und brummt
            h.y = t < 40 ? -2.6f * (1 - t / 40) * (1 - t / 40) : 0;
            if (t > 40) {
                const float f = std::min(1.f, (t - 40) / 14);
                h.arm[0] = h.arm[1] = -2.6f * f, h.raus[0] = h.raus[1] = .5f, h.roll = .05f * sinf(t * .9f);
                if (t > 95) h.arm[0] = h.arm[1] = -.2f;
            }
            break;
        case BZ::Laeuft:
            h.schritt = T * .16f, h.roll = .11f * sinf(T * .16f), h.y = .1f * fabsf(cosf(T * .16f));
            h.arm[0] = .45f * sinf(T * .16f), h.arm[1] = -.45f * sinf(T * .16f);
            break;
        case BZ::Angriff:
            if (b.angriff == 0) {  // macht sich klein, dann ist er eine Kugel
                h.hoch = 1 - .4f * std::min(1.f, t / (an * .45f)), h.kipp = .35f * std::min(1.f, t / (an * .45f));
                h.arm[0] = h.arm[1] = -1.2f;
            } else if (b.angriff == 1) {
                if (t < an) {  // holt tief Luft
                    const float f = std::min(1.f, t / (an * .8f));
                    h.kipp = -.3f * f, h.hoch = 1 + .14f * f, h.arm[0] = h.arm[1] = -.5f * f;
                    h.raus[0] = h.raus[1] = .3f + .9f * f;
                } else {
                    const float f = std::max(0.f, 1 - (t - an) / 60);
                    h.kipp = .3f * f, h.roll = .06f * f * sinf(t * 1.4f), h.hoch = 1 - .08f * f;
                    h.arm[0] = h.arm[1] = .5f * f, h.raus[0] = h.raus[1] = .3f + .8f * f;
                }
            } else if (b.angriff == 2) {
                const float je =
                    b.schritt ? std::max(30, w.ansagezeit(w.w.br.klein)) + (b.schritt == 2 ? 14.f : 0.f) : an;
                const float f = std::min(1.f, t / (je * .7f)), zu = std::clamp((t - je + 7) / 7, 0.f, 1.f);
                for (int s = 0; s < 2; s++)
                    if (b.schritt == 2 || (b.schritt == 0) == (s == 0))
                        h.arm[s] = -2.9f * f + 1.75f * zu, h.raus[s] = .1f;
                h.kipp = -.14f * f + .42f * zu, h.y = b.schritt == 2 ? .7f * sinf(std::min(1.f, t / je) * PI) : 0;
                h.schritt = t < je * .6f ? t * .25f : 0;
            } else {  // stampft, bis der Schnee kommt
                const float s = fabsf(sinf(t * .13f));
                h.y = .55f * s, h.arm[0] = h.arm[1] = -2.5f + .5f * s, h.raus[0] = h.raus[1] = .45f;
                h.hoch = 1 - .12f * (1 - s), h.schritt = t * .13f;
            }
            break;
        case BZ::Rappelt:
        case BZ::Wanken: {
            if (w.zielFest()) {  // K.O.: plumpst auf den Rücken, die Füße zappeln. Danach strampelt er sich hoch
                const float f = b.z == BZ::Wanken ? std::min(1.f, t / 16) : 1 - std::clamp((t - 14) / 16, 0.f, 1.f);
                h.kipp = -1.2f * f * f, h.y = .3f * f + (b.z == BZ::Wanken && t > 16 ? .4f * expf(-(t - 16) * .12f) * fabsf(sinf((t - 16) * .22f)) : 0);
                h.roll = b.z == BZ::Wanken ? .05f * sinf(T * .07f) : .14f * sinf(t * .9f) * f;
                h.raus[0] = h.raus[1] = .3f + 1.1f * f, h.arm[0] = -.3f * f + .12f * sinf(T * .11f), h.arm[1] = -.3f * f - .12f * sinf(T * .11f);
                h.schritt = T * (b.z == BZ::Wanken ? .12f : .5f) * std::min(1.f, f * 9);
                break;
            }
            const float f = std::min({1.f, t / 14, std::max(0.f, (b.dauer - t) / 20)});
            h.y = -.42f * f, h.hoch = 1 - .1f * f, h.roll = .17f * f * sinf(T * .09f),
            h.kipp = .12f * f * cosf(T * .09f);
            h.arm[0] = -.5f * f, h.arm[1] = -.4f * f;
            if (b.angriff == 2 && !b.lohn) h.arm[0] = h.arm[1] = -1.15f * f, h.kipp = .3f * f;  // Hände stecken fest
            break;
        }
        case BZ::Wandel:
            if (t < 90)
                h.roll = .12f * sinf(t * 1.1f) * std::min(1.f, t / 60), h.kipp = -.25f * std::min(1.f, t / 80);
            else
                h.kipp = .35f * std::max(0.f, 1 - (t - 90) / 50),
                h.arm[0] = h.arm[1] = -2.4f * std::min(1.f, (t - 90) / 20);
            break;
        case BZ::Befreit:
            if (t < 50)
                h.roll = .14f * sinf(t * 1.2f);
            else
                h.y = .4f * fabsf(sinf(T * .12f)), h.arm[0] = -2.7f, h.arm[1] = -2.7f, h.roll = .1f * sinf(T * .12f),
                h.raus[0] = h.raus[1] = .4f;
            break;
        default:
            break;
    }
    return h;
}
static bool yetiKugel(const Welt& w) {
    return w.boss.z == BZ::Angriff && w.boss.angriff == 0 && w.boss.t > w.boss.ansage * .45f;
}
static void yetiTaktBild(const Welt& w) {
    if (!yetiDa(w)) {
        yetiH = YetiHaltung{}, yetiSchnee = 1, yetiWinkel = 0;
        return;
    }
    const auto h = yetiSoll(w);
    auto zu = [](float& a, float b, float f) { a += (b - a) * f; };
    const float f = w.boss.z == BZ::Angriff ? .4f : .25f;
    zu(yetiH.y, h.y, .5f), zu(yetiH.kipp, h.kipp, f), zu(yetiH.roll, h.roll, .5f), zu(yetiH.hoch, h.hoch, f);
    for (int s = 0; s < 2; s++) zu(yetiH.arm[s], h.arm[s], f), zu(yetiH.raus[s], h.raus[s], f);
    yetiH.schritt = h.schritt;
    zu(yetiSchnee, w.yeti.masse, .15f);
    const V2 r = w.boss.z == BZ::Befreit ? V2{0, 1} : w.ge[w.boss.teil[0]].blick;
    float will = atan2f(r.x, r.z);
    if (!yetiKugel(w)) will = std::clamp(will, -1.25f, 1.25f);  // das Gesicht bleibt zu sehen
    yetiDreh += remainderf(will - yetiDreh, 2 * PI) * .16f;
    const V2 o = bossOrt(w);
    if (yetiKugel(w)) {
        const float R = .5f + w.ge[w.boss.teil[0]].dick;
        yetiWinkel += w.yeti.rollt ? .11f / R * 1.1f : .02f + .25f * w.boss.t / std::max(1, w.boss.ansage);
        if (w.takt % (w.yeti.rollt ? 2 : 4) == 0)
            plus(FA::Staub, o - w.yeti.v * R + V2{zf() - .5f, zf() - .5f} * R, .2f, .6f + .3f * R, 26, SCHNEEWEISS,
                 {-w.yeti.v.x * .03f, .03f, -w.yeti.v.z * .03f}, zf() * 360);
    } else
        yetiWinkel = 0;
    for (auto& f2 : w.gf)
        if (f2.lebt && f2.schnee && f2.form == GF::Bahn && f2.t >= f2.ansage) {  // die Lawine stiebt
            const float v = std::min(1.f, float(f2.t - f2.ansage) / f2.dauer);
            const V2 p = f2.pos + (f2.nach - f2.pos) * v;
            for (int k = 0; k < 2; k++)
                plus(FA::Staub, p + V2{(zf() * 2 - 1) * f2.breit, -zf()}, .4f + zf(), 1.3f, 30, SCHNEEWEISS,
                     {0, .03f, .03f});
        }
    if (w.boss.z == BZ::Befreit && w.boss.t < 60 && w.boss.t % 3 == 0) {
        const float a = zf() * 2 * PI;
        fliegt(T_SCHNEEBROCKEN, {o.x, 1 + 1.4f * zf(), o.z}, {.12f * sinf(a), .14f, .1f * cosf(a)}, 1.1f);
        plus(FA::Staub, o, 1 + 2 * zf(), 1.4f, 40, w.boss.t % 2 ? SCHNEEWEISS : Color{206, 176, 246, 255},
             {.05f * sinf(a), .04f, .05f * cosf(a)});
    }
}
static void yetiBild(const Welt& w) {
    auto& b = w.boss;
    Rumpf r;
    bossTon(w, r);
    r.p = bossOrt(w), r.dreh = yetiDreh;
    if (yetiKugel(w)) {
        const float R = .5f + w.ge[b.teil[0]].dick, auf = std::min(1.f, (b.t - b.ansage * .45f) / 12);
        const float zittert = w.yeti.rollt ? 0 : .05f * sinf(b.t * 1.3f);
        stelle(T_YETI_KUGEL, r.p + V2{zittert, 0}, R * (.98f + .02f * auf), yetiDreh, R * (.8f + .2f * auf), yetiWinkel,
               r.ton, r.ts);
        return;
    }
    const bool frei = b.z == BZ::Befreit && b.t > 50;
    r.s = b.z == BZ::Befreit ? .72f + (yetiGross(yetiSchnee) - .72f) * std::max(0.f, 1 - b.t / 60.f)
                             : yetiGross(yetiSchnee);
    r.y = yetiH.y * r.s, r.kipp = yetiH.kipp, r.roll = yetiH.roll;
    yetiFigur(r, yetiH, frei, b.z == BZ::Befreit ? std::max(0.f, 1 - b.t / 50.f) : yetiSchnee, r.ton, r.ts);
}
static void yetiWartet(V2 p, float zeit) {  // schläft als Schneehügel und brummt im Takt
    const float a = 1 + .03f * sinf(zeit * 1.6f);
    auto& l = stelle(T_YETI_KUGEL, p, 1.3f, .1f, 1.5f, .15f);
    l.form[1] = a, l.form[3] = .03f * sinf(zeit * 1.6f);
}
static bool yetiDing(const Welt& w, const Ding& d) {
    const float T = w.takt;
    if (d.art == DA::Laterne && w.plan.schneeAb < 0 && d.platz < 0 &&
        glockenPlatz(w) >= 0) {  // hier sind es Feuerkörbe
        stelle(T_FEUERSCHALE, d.pos, 0, d.pos.x, 1.1f);
        if (d.fertig) {
            flammeBild(d.pos, .8f, 1.15f * std::min(1.f, d.t / 20.f), T + d.pos.x * 9);
            leuchte(d.pos + V2{0, .4f}, 6, .8f + .04f * sinf(T * .13f + d.pos.x));
        }
        return true;
    }
    if (d.art != DA::Feuerschale) return false;
    if (!imBlick(d.pos, 30)) return true;
    const SigTon gelb = zielTon(w, d.pos);
    sigAn(stelle(T_FEUERSCHALE, d.pos, 0, d.pos.x * 1.7f, 1.45f + (gelb.s > 0 ? .07f * sigAtem(T) : 0)), gelb);
    const bool brennt = d.nr == 0;
    if (brennt) {
        for (int q = 0; q < 3; q++)
            flammeBild(d.pos + V2{q ? (q - 1.5f) * .5f : 0, q ? .1f : 0}, 1.1f, q ? .95f : 1.5f,
                       T + d.pos.x * 7 + q * 31, q ? 1.1f : 1.35f);
        leuchte(d.pos + V2{0, .5f}, 7, .85f + .05f * sinf(T * .13f + d.pos.x));
    } else if (d.auf > 0)
        flammeBild(d.pos, 1.1f, .3f + .7f * d.auf, T);
    return true;
}
// Die Schneewolke der letzten Runde. Der Zapfen darunter ist gelb, solange man ihn noch über den Yeti führen kann, und blinkt rot, bevor er fällt
static void yetiWolke(const Welt& w) {
    if (!yetiDa(w)) return;
    const float T = float(w.takt);
    for (auto& q : w.yeti.wolke) {
        if (!q.da()) continue;
        const float da = std::min(1.f, float(q.t) / 20), g = w.spielerzahl() > 2 ? 1.2f : 1.05f, weg = q.bricht ? std::clamp((12 - float(q.bricht)) / 12, 0.f, 1.f) : 0, wo = 5.f + .12f * sinf(T * .07f);
        for (int k = 0; k < 5; k++) {
            const float a = float(k) * 1.26f + .4f;
            auto& l = stelle(T_ROLLKUGEL, q.pos + V2{.78f * g * sinf(a), .42f * g * cosf(a)}, wo + .16f * float(k % 2), a, (.62f + .1f * float(k % 2)) * g * da, .3f * sinf(T * .03f + float(k)));
            l.form[1] = .8f;
        }
        const bool gleich = q.bricht || q.t > 8 * TAKT;
        auto& z = stelle(T_ZAPFEN, q.pos, (wo - 2.7f * g) * (1 - weg * weg) + 1.2f * weg, 0, 1.75f * g * da, gleich ? .1f * sinf(T * 1.3f) : .05f * sinf(T * .09f));
        SigTon gelb = zielTon(w, q.pos);
        gelb.s *= .55f;  // das Eis soll man noch erkennen
        sigAn(z, gleich ? sigKnalltTon(q.bricht ? float(q.bricht) : float(9 * TAKT - q.t)) : gelb);
    }
}
static void yetiGefahren(const Welt& w) {  // Eiszapfen und Lawine
    yetiWolke(w);
    for (auto& f : w.gf) {
        if (!f.lebt) continue;
        if (f.zapfen && f.t <= f.ansage) {
            const float t = std::min(1.f, float(f.t) / std::max(1, f.ansage));
            stelle(T_ZAPFEN, f.pos, 11 * (1 - t * t) + .02f, f.nr * 1.3f, 1.15f, t < .4f ? .06f * sinf(f.t * 1.2f) : 0);
        }
        if (!f.schnee || f.form != GF::Bahn) continue;
        const float v = f.t < f.ansage ? 0 : std::min(1.f, float(f.t - f.ansage) / f.dauer),
                    da = std::min(1.f, f.t / 20.f), bebt = f.t < f.ansage ? .08f * sinf(f.t * .8f) : 0;
        const V2 p = f.pos + (f.nach - f.pos) * v;
        for (int k = 0; k < 3; k++) {
            const float g = (.62f + .12f * (k % 2) + .25f * std::min(1.f, v * 5)) * da;
            stelle(k == 1 ? T_ROLLKUGEL : T_SCHNEEBROCKEN, p + V2{(k - 1) * f.breit * .66f + bebt, -.3f * (k % 2)},
                   g * .9f, k * 2.f, k == 1 ? g : g * 2.2f, v * 16 + k);
        }
    }
}
static void yetiBoden(const Welt& w) {
    if (!yetiDa(w) || w.boss.z == BZ::Befreit) return;
    auto& b = w.boss;
    if (b.z == BZ::Angriff && b.angriff == 0 && b.t <= b.ansage) {  // dorthin rollt er gleich los
        const V2 o = w.ge[b.teil[0]].pos, e = w.yeti.v, q{e.z, -e.x};
        const float v = std::min(1.f, float(b.t) / b.ansage), breit = .5f + w.ge[b.teil[0]].dick;
        for (int k = 0; k < 7; k++) {
            const float a = 1 + k * 1.15f, f = std::clamp(v * 9 - k, 0.f, 1.f);
            if (f <= 0) continue;
            viereck(o + e * a + q * breit, o + e * a - q * breit, o + e * (a + .8f) - q * breit,
                    o + e * (a + .8f) + q * breit, .05f, {255, 90, 70, (unsigned char)(170 * f * (1 - k / 9.f))});
        }
    }
    if (w.aufgabe() == ZS::Zapfen)
        for (auto& q : w.yeti.wolke)
            if (q.da() && !q.bricht && q.t < 8 * TAKT) zielWinkel(q.pos, w.ge[size_t(b.teil[0])].pos, float(w.takt));
    if (w.yeti.rollt) {
        kreis(w.ge[b.teil[0]].pos, .05f, .7f + w.ge[b.teil[0]].dick, {255, 90, 70, 230}, .14f, .2f);
        for (auto& o : w.zielOrte())
            if (o.jetzt && w.aufgabe() == ZS::Feuer) zielWinkel(w.ge[size_t(b.teil[0])].pos, o.ort, float(w.takt));
        if (w.hatZiel()) return;
        for (auto& d : w.dinge)  // dorthin will man ihn haben
            if (d.art == DA::Feuerschale && !d.nr)
                kreis(d.pos, .05f, 1.5f + .12f * sinf(w.takt * .2f), GOLDGELB, .12f, .15f);
    }
}
static int yetiTipp = 0;  // so oft ist er schon geschmolzen
static void yetiZeichen(const Welt& w) {
    if (!yetiDa(w) || w.hatZiel() || w.wahlZeit || w.boss.z == BZ::Befreit || w.boss.z == BZ::Auftritt) return;
    int brennt = 0;
    for (auto& d : w.dinge) brennt += d.art == DA::Feuerschale && !d.nr;
    for (auto& d : w.dinge) {
        if (w.boss.phase && brennt < 2 && w.schaleFrei(d) && d.auf <= 0)
            hinPfeil(d.pos, 2.6f, GOLDGELB, w.takt + d.pos.x);
        if (w.yeti.rollt && yetiTipp < 3 && d.art == DA::Feuerschale && !d.nr)
            hinPfeil(d.pos, 3.4f, GOLDGELB, w.takt + d.pos.x);
    }
}
static bool yetiEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::YetiRollt:
            if (yetiTipp < 3 && viewHilfen == 1 && !w.hatZiel()) sagt("Lockt ihn ins Feuer!", o, GOLDGELB);
            break;
        case EA::YetiSchmilzt:
            yetiTipp++;
            wackel = std::max(wackel, .9f);
            plus(FA::Funke, o, 1.2f, 6, 26, {255, 220, 150, 255});
            for (int k = 0; k < 3; k++)
                ringsum(FA::Staub, o, .5f + k * .7f, 12, 1.6f, 60, SCHNEEWEISS, .06f + .03f * k, .06f);
            for (int k = 0; k < 9; k++) {
                const float a = k * .7f;
                fliegt(T_SCHNEEBROCKEN, {o.x, 1 + zf(), o.z}, {.12f * sinf(a), .12f + .08f * zf(), .1f * cosf(a)}, .9f);
            }
            sagt(w.hatZiel() ? "Zisch!" : "Zisch! Aller Schnee ist weg!", o, GOLDGELB);
            break;
        case EA::YetiFeuer:
            ringsum(FA::Funke, o, 1.2f, 9, .45f, 34, GLUT, .06f, .08f);
            break;
        case EA::YetiAus:
            for (int k = 0; k < 5; k++) plus(FA::Staub, o, 1 + .3f * k, .9f, 50, {150, 146, 172, 255}, {.02f, .03f, 0});
            break;
        case EA::YetiBrummt: {
            wackel = std::max(wackel, .8f);
            const V2 r = norm(e.nach);
            for (int k = 0; k < 4; k++)
                plus(FA::Ring, o + r * (1.5f + 1.4f * k), .6f, 2.4f + 1.1f * k, 20 + 6.f * k, SCHNEEWEISS);
            for (int k = 0; k < 16; k++) {
                const float a = atan2f(r.x, r.z) + (zf() * 2 - 1) * 1.f, v = .16f + .12f * zf();
                plus(FA::Staub, o + r, 1.2f, 1.1f, 34, SCHNEEWEISS, {v * sinf(a), .01f, v * cosf(a)});
            }
            sagt("BRUMMMM!", o, WHITE);
            break;
        }
        case EA::YetiZapfen:
            wackel = std::max(wackel, .9f);
            plus(FA::Funke, o, 2.2f, 5, 18, WHITE);
            for (int k = 0; k < 10; k++) fliegt(k % 2 ? T_ZAPFEN : T_SCHNEEBROCKEN, {o.x, 2.2f, o.z}, {.12f * sinf(k * .63f), .1f + .07f * zf(), .1f * cosf(k * .63f)}, k % 2 ? .4f : .8f);
            ringsum(FA::Staub, o, 1.8f, 14, 1.3f, 40, SCHNEEWEISS, .1f, .03f);
            break;
        case EA::YetiPatscht:
            wackel = std::max(wackel, e.wert == 2 ? .8f : .45f);
            ringsum(FA::Staub, o, .3f, e.wert == 2 ? 16 : 8, 1.2f, 30, SCHNEEWEISS, .12f, .03f);
            break;
        case EA::YetiStampft:
            wackel = std::max(wackel, .5f);
            if (e.wert == 0) sagt("Lawine! Ab in die Lücken!", w.feldMitte(), {255, 190, 150, 255});
            break;
        case EA::YetiLawine:
            wackel = std::max(wackel, .9f);
            break;
        default:
            return false;
    }
    return true;
}
static bool yetiDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "feuerkorb") {
        stelle(T_FEUERSCHALE, p, 0, 1, 1.2f);
        flammeBild(p, .86f, 1.2f, zeit * 60);
        leuchte(p + V2{0, .4f}, 7, .85f);
        return true;
    }
    if (wer == "grosseglocke")
        return glockeBild(p, tut == "klingt" ? 0 : 3, tut == "klingt" ? .3f * sinf(zeit * 4) : 0, .15f), true;
    if (wer == "glockenspiel") return stelle(T_GLOCKENSPIEL, p, 0, dreh, 1.2f), true;
    if (wer != "yeti") return false;
    Rumpf r;
    r.p = p, r.dreh = dreh, r.s = .72f;
    YetiHaltung h;
    h.hoch = 1 + .02f * sinf(zeit * 3);
    if (tut == "zittert") r.p.x += .02f * sinf(zeit * 40), h.arm[0] = h.arm[1] = -.9f, h.raus[0] = h.raus[1] = -.45f;
    if (tut == "jubelt") r.y = .25f * fabsf(sinf(zeit * 5)), h.arm[0] = h.arm[1] = -2.7f, h.raus[0] = h.raus[1] = .4f;
    if (tut == "winkt") h.arm[1] = -2.6f, h.raus[1] = .4f + .3f * sinf(zeit * 6);
    yetiFigur(r, h, true, 0, WHITE, 0);
    return true;
}
