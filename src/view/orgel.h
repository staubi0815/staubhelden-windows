// 4-2: „Vier Lichter" und „Die Riesenorgel". Wird nur von view.cpp eingebunden
static int spielPlatz(const Welt& w, SA a) {
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].spiel == a) return int(k);
    return -1;
}
static void sagtEinmal(const char* t, V2 p, Color c) {
    for (auto& q : worte)
        if (q.t == t && q.zeit < 40) return;
    if (worte.size() < 5) worte.push_back({t, p, 0, c});
}
static void notenflug(V2 o, float y, int n, Color c) {  // kleine Noten steigen auf
    for (int k = 0; k < n; k++) plus(FA::Funke, o + V2{zf() - .5f, zf() - .5f}, y, .2f + .1f * zf(), 40, c, {(zf() - .5f) * .04f, .05f + .03f * zf(), (zf() - .5f) * .04f});
}
// ---------- Vier Lichter ----------
static const Color KR_BUNT[4] = {{84, 170, 255, 255}, {255, 206, 60, 255}, {255, 104, 136, 255}, {96, 214, 130, 255}};
static void krBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Kristalle);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    if (!imBlick(f.mitte(), 34)) return;
    const auto& q = w.kristalle;
    const bool an = w.krLaeuft(), vorbei = w.kampfZahl > platz;
    const float T = w.takt;
    for (int k = 0; k < 4; k++) {
        const V2 o = krOrtAuf(f, k);
        const float l = an ? std::min(1.f, q.leuchtet[size_t(k)] / 12.f) : vorbei ? .5f + .3f * sinf(T * .05f + k) : 0;
        const bool naechster = an && q.z == KL::Spielt && w.krHilft() && (q.folge[size_t(q.schritt)] & ~q.hat) >> k & 1;
        const float hell = std::max(l, naechster ? .3f + .25f * sinf(T * .15f) : 0.f);
        const float bebt = an && q.z == KL::Falsch && q.t < 40 ? .08f * sinf(T * 1.3f + k) : 0;
        stelle(T_KR_SOCKEL, o, 0, .4f, 1);
        const Color c = KR_BUNT[k];
        auto mal = [&](unsigned char a, float g) { return (unsigned char)std::clamp(a * (1 - g) + 255 * g, 0.f, 255.f); };
        const float g = hell > 0 ? .55f * hell : 0, d = hell > 0 ? 1 : .72f;
        stelle(T_KR_0 + k, o + V2{bebt, 0}, 2.05f + .09f * sinf(T * .05f + k * 1.6f) + .12f * l, .35f * sinf(T * .03f + k) + 6.283f * (l > 0 && an && q.z == KL::Spielt ? 1 - l : 0), 1.2f + .3f * l, 0,
               {mal((unsigned char)(c.r * d), g), mal((unsigned char)(c.g * d), g), mal((unsigned char)(c.b * d), g), 255}, .86f);
    }
}
static void krBoden(const Welt& w) {
    if (!w.krLaeuft()) return;
    const auto& q = w.kristalle;
    for (int k = 0; k < 4; k++) {
        const V2 o = w.krOrt(k);
        if (const float l = q.leuchtet[size_t(k)] / 26.f; l > 0) kreis(o, .06f, 1.3f + 2.2f * (1 - std::min(1.f, l)), mitA(KR_BUNT[k], std::min(1.f, l * 2)), .25f, .35f), flach(zei(6), o, .055f, 3.4f, 0, mitA(KR_BUNT[k], std::min(1.f, l * 1.6f)));
        if (q.z == KL::Spielt) {
            const bool soll = w.krHilft() && (q.folge[size_t(q.schritt)] & ~q.hat) >> k & 1;
            kreis(o, .06f, 1.45f + (soll ? .12f * sinf(w.takt * .2f) : 0), mitA(soll ? WHITE : KR_BUNT[k], soll ? .95f : .6f), soll ? .16f : .09f, 0);
        }
    }
}
static void krZeile(const Welt& w) {
    const auto& q = w.kristalle;
    const bool zwei = q.z == KL::Spielt && size_t(q.schritt) < q.folge.size() && std::popcount(unsigned(q.folge[size_t(q.schritt)])) > 1;
    viewText(w.wellenPause > 0     ? "Vier Lichter"
             : q.z == KL::Zeigt    ? (q.fehler ? "Schaut noch einmal gut hin!" : w.spiel.runde > 1 ? "Dieselbe Folge, und einer kommt dazu!" : "Schaut gut hin und merkt es euch!")
             : q.z == KL::Falsch   ? "Fast!"
             : q.z == KL::Richtig  ? "Richtig!"
             : q.z == KL::Lied     ? "Das klingt ja wie ein Lied!"
             : zwei                ? "Zwei zugleich! Haut zusammen drauf!"
             : w.spielerzahl() > 1 ? "Jetzt ihr, in derselben Reihenfolge! A"
                                   : "Jetzt du, in derselben Reihenfolge! A",
             640, 8, 30, WHITE, 1);
}
static void krZeichen(const Welt& w) {  // so viele Schritte sind es, so viele sitzen schon
    const auto& q = w.kristalle;
    if (!w.krLaeuft() || w.wellenPause > 0 || q.z == KL::Lied || (bannerZeit > 0 && bannerOben)) return;
    const int n = int(q.folge.size());
    const float X = 640 - (n - 1) * 21.f, Y = 92;
    DrawRectangleRounded({X - 34, Y - 24, (n - 1) * 42.f + 68, 48}, 1, 10, {40, 30, 62, 215});
    for (int k = 0; k < n; k++) {
        const bool da = q.z == KL::Richtig || (q.z == KL::Spielt && k < q.schritt), dran = q.z == KL::Spielt && k == q.schritt, zeigt = q.z == KL::Zeigt && k == q.schritt - 1 && q.t > 0;
        const float r = da ? 14 : dran ? 12 + 2 * sinf(w.takt * .15f) : zeigt ? 14 : 9;
        DrawCircleV({X + k * 42, Y}, r, da ? GOLDGELB : zeigt ? WHITE : dran ? Color{226, 214, 255, 255} : Color{112, 96, 146, 255});
    }
    viewText(TextFormat("Runde %d von %d", w.spiel.runde, KR_RUNDEN), 640, Y + 30, 24, GOLDGELB, 1);
}
static bool krEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const Color c = KR_BUNT[std::clamp(int(e.wert), 0, 3)];
    switch (e.art) {
        case EA::SpielRunde:
            return w.spiel.art == SA::Kristalle;
        case EA::KrTon:
            plus(FA::Ring, o, .1f, 3.f, 26, c);
            ringsum(FA::Funke, o, 1.8f, e.nach.x > .5f ? 12 : 6, .45f, 30, c, .06f, .06f);
            if (e.nach.x > .5f && e.nach.x < 1.5f) {
                const int still = viewAntwort;
                tasteJa(w, w.kristalle.wer, 'A', ""), viewAntwort = still;  // der Ton des Kristalls ist hier das Bling
            }
            break;
        case EA::KrFalsch:
            if (antwortMensch(w, int(e.nach.x))) tasteNein(w, int(e.nach.x), 'A', "Ein anderer!");
            else sagtEinmal("Oh, ein anderer!", o, {206, 190, 255, 255});
            ringsum(FA::Staub, o, 1.5f, 9, .8f, 30, {170, 140, 210, 255}, .05f, .03f);
            wackel = std::max(wackel, .25f);
            break;
        case EA::KrRichtig:
            for (int k = 0; k < 4; k++) ringsum(FA::Stern, w.krOrt(k), 2.f, 7, .4f, 34, KR_BUNT[k], .07f, .08f);
            for (int i = 0; i < 4; i++)
                if (w.sp[i].aktiv) ringsum(FA::Funke, w.sp[i].pos, 1.8f, 8, .4f, 28, GOLDGELB, .05f, .06f);
            break;
        case EA::KrKlonk:
            if (e.nach.z > 1.5f) sagtEinmal("Beide zugleich!", o, WHITE);
            else if (e.nach.z > .5f) tasteNein(w, int(e.nach.x), 'A', "Erst zuschauen!");
            else ringsum(FA::Staub, o, 1.2f, 4, .5f, 18, WHITE, .04f, .02f);
            break;
        case EA::KrDran:
        case EA::KrNochmal:
            break;
        default:
            return false;
    }
    return true;
}
// ---------- Die Riesenorgel ----------
static int ogSauber = 0;  // so weit ist der Hofmusiker schon entstaubt, in Takten
static float ogArm[2] = {}, ogDruck[OG_TOENE] = {};
static V2 ogPfeife(const Flaeche& f, int k) { return {f.a.x + 33.5f, f.mitte().z + (k < 4 ? -9.2f + k * 1.62f : 4.34f + (k - 4) * 1.62f)}; }
static float ogHoehe(int k) { return 5.9f - .46f * k; }
static void ogKnochling(V2 o, float y, float dreh, float gr, Color hut, float platt, float kipp, bool dick, float ts = 0) {
    for (int t : {int(T_OG_KNOCHLING), int(T_OG_HUT)}) {
        auto& l = stelle(t, o, y, dreh, gr * (dick ? 1.75f : 1.15f), kipp, t == T_OG_HUT ? hut : Color{214, 190, 246, 255}, t == T_OG_HUT ? .85f : ts);
        l.form[1] = platt, l.form[0] = l.form[2] = 1 + (1 - platt) * .5f;
    }
}
static void ogBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Orgel);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    if (!imBlick(f.mitte(), 46)) return;
    const auto& s = w.orgel;
    const bool an = w.ogLaeuft();
    const float m = f.mitte().z, x0 = f.a.x, T = w.takt;
    auto taste = [&](int k) { return m + (k - (OG_TOENE - 1) * .5f) * OG_BREIT; };
    for (int k = 0; k < OG_TOENE; k++) {
        const float kl = an ? s.klingt[size_t(k)] / 20.f : 0;
        auto& t = stelle(T_OG_TASTE, {x0 + (OG_VORN + OG_HINTEN) * .5f, taste(k)}, -.17f * ogDruck[k], -PI / 2, 1, 0, GS_BUNT[k], .34f + .4f * std::max(kl, .5f * ogDruck[k]));
        (void)t;
        stelle(T_OG_GITTER, {x0 + OG_GITTER, taste(k)}, .02f, -PI / 2, 1.08f, 0, WHITE, .6f * kl);
        const V2 o = ogPfeife(f, k);
        const float h = ogHoehe(k) * (1 + .06f * kl * sinf(T * .9f));
        stelle(T_OG_MUND, o, 2.35f, -PI / 2, 1.55f, 0, GS_BUNT[k], .3f + .5f * kl);
        stelle(T_OG_ROHR, o, 3.05f, -PI / 2, 1.55f * (1 + .1f * kl), 0, GS_BUNT[k], .3f + .5f * kl).form[1] = h / 1.55f;
        if (k % 4 < 3) stelle(T_OG_ROHR, o + V2{.45f, .92f}, 2.35f, -PI / 2, .7f).form[1] = (h + 1.4f) / .7f;
    }
    for (float q : {-1.f, 1.f}) stelle(T_OG_HAUS, {x0 + 33.5f, m + q * 6.35f}, 0, -PI / 2, 1);
    stelle(T_OG_TOR, {x0 + 33.5f, m}, 0, -PI / 2, 1.12f);
    // Rechts neben dem Tor steht der Hofmusiker auf dem Gehäuse, links sein Pult: erst verstaubt und starr, danach dirigiert er
    const float staub = 1 - std::min(1.f, ogSauber / 60.f);
    const V2 hm{x0 + 33.f, m + 3.05f};
    stelle(T_OG_PULT, {x0 + 33.f, m - 3.05f}, 2.35f, -PI / 2, 1.1f);
    stelle(T_OG_BLATT, {x0 + 32.86f, m - 3.05f}, 2.35f + 1.5f, -PI / 2, 1);
    const float hopst = staub <= 0 ? .12f * fabsf(sinf(T * .12f)) : 0;
    stelle(T_OG_MUSIKER, hm, 2.35f + hopst, -PI / 2, 1.35f, 0, {150, 118, 206, 255}, .72f * staub).form[3] = staub > 0 ? 0 : .06f * sinf(T * .12f);
    for (int k = 0; k < 2; k++)
        stelle(T_OG_ARM, hm + V2{-.05f, (k ? .42f : -.42f)}, 2.35f + 1.15f + hopst, -PI / 2, 1.35f, -2.1f * ogArm[k] * (staub > 0 ? .5f : 1.f), {150, 118, 206, 255}, .72f * staub);
    if (!an) return;
    const float schweben = s.finale ? 1.f : 0.f;
    for (auto& k : s.note) {
        if (k.wer < 0) continue;
        const float rest = (k.wann - s.t) / s.schlag;
        if (rest > s.kommt || (k.z == 2 && k.t > 70) || (k.z == 1 && k.t > 44)) continue;
        float hoch;
        const V2 o = w.ogOrt(k, hoch);
        const Color hut = k.breit ? GOLDGELB : GS_BUNT[k.ton];
        const float da = std::min(1.f, (s.kommt - rest) * 2);
        if (k.z == 1) {  // hui!
            const float t = float(k.t), v = k.genau || k.breit ? .4f : .33f;
            ogKnochling(o, .2f + v * t - .0042f * t * t, -PI / 2 + t * .35f, 1, hut, 1.15f, 0, k.breit, t > 32 ? (t - 32) / 12 : 0);
        } else if (k.z == 2) {  // hüpft über die Tasten davon, das Notenblatt über dem Kopf
            const float t = float(k.t), y = fabsf(sinf(t * .16f)) * 1.1f;
            const V2 q = o + V2{-t * .17f, 0};
            ogKnochling(q, y + .2f, -PI / 2, 1, hut, 1, 0, k.breit);
            stelle(T_OG_BLATT, q, y + (k.breit ? 4.1f : 3.f), -PI / 2 + .3f * sinf(t * .3f), 1.25f);
        } else if (rest <= 0)  // zappelt über dem Gitter
            ogKnochling(o, .1f + .1f * fabsf(sinf(T * .5f)), -PI / 2 + .25f * sinf(T * .6f), 1, hut, .94f, 0, k.breit);
        else
            ogKnochling(o, (k.breit ? .7f : 1.f) * hoch, -PI / 2 + .12f * sinf(rest * PI), da, hut, hoch > .02f ? 1.06f : .8f, 0, k.breit);
    }
    if (schweben > 0 && !s.fertig)
        for (int k = 0; k < OG_TOENE; k++) {
            const float kommt = std::clamp((s.finale - 8 - k * 5) / 34.f, 0.f, 1.f);
            const int t = s.neu[size_t(k)];
            if (t < 30 && s.finale > 80) ogKnochling({x0 + OG_GITTER, taste(k)}, .2f + .34f * t - .004f * t * t, -PI / 2 + t * .35f, 1, GS_BUNT[k], 1.15f, 0, false);
            for (int r = 0; r < s.reihen[size_t(k)]; r++) {  // dahinter warten die nächsten
                const float rueckt = r + (t < 30 && s.finale > 80 ? 1 - t / 30.f : 0), y = fabsf(sinf(T * .14f + k * .8f));
                ogKnochling({x0 + OG_GITTER + rueckt * 1.9f + 9 * (1 - kommt), taste(k)}, .1f + .55f * y, -PI / 2 + .3f * sinf(T * .14f + k), kommt, GS_BUNT[k], y < .15f ? .85f : 1, 0, false);
            }
        }
}
static void ogBoden(const Welt& w) {
    const int platz = spielPlatz(w, SA::Orgel);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    if (!imBlick(f.mitte(), 46)) return;
    const auto& s = w.orgel;
    const bool an = w.ogLaeuft();
    const float m = f.mitte().z, x0 = f.a.x, a = x0 + OG_GITTER + .9f, b = x0 + OG_GITTER + OG_LAUF;
    viereck({x0 + 2.6f, m - 9.6f}, {b + .5f, m - 9.6f}, {b + .5f, m + 9.6f}, {x0 + 2.6f, m + 9.6f}, .03f, {66, 54, 100, 255});
    for (int k = 0; k < OG_TOENE; k++) {
        const float z = m + (k - OG_TOENE * .5f) * OG_BREIT, kl = an ? s.klingt[size_t(k)] / 20.f : 0;
        viereck({a, z + .1f}, {b, z + .1f}, {b, z + OG_BREIT - .1f}, {a, z + OG_BREIT - .1f}, .04f, mitA(GS_BUNT[k], .46f + .4f * kl));
        for (int q = 0; q < 6; q++) {  // Pfeile zu den Tasten, sie wandern im Takt
            const float x = b - fmodf(q * OG_LAUF / 6 + (an ? s.t / s.schlag : w.takt / 40.f) * 1.2f, OG_LAUF - 1.6f), c = z + OG_BREIT / 2;
            viereck({x, c - .5f}, {x + .28f, c - .5f}, {x - .22f, c}, {x - .5f, c}, .05f, {255, 255, 255, 60});
            viereck({x - .5f, c}, {x - .22f, c}, {x + .28f, c + .5f}, {x, c + .5f}, .05f, {255, 255, 255, 60});
        }
    }
    if (!an || s.fertig) return;
    for (auto& k : s.note) {
        const float rest = (k.wann - s.t) / s.schlag;
        if (k.z || k.wer < 0 || rest > 2.2f) continue;
        for (int q = 0; q <= int(k.breit); q++) {  // gleich ist diese Taste dran
            const V2 o{x0 + (OG_VORN + OG_HINTEN) * .5f, w.ogTaste(k.ton + q)};
            const float v = std::clamp(1 - rest / 2.2f, 0.f, 1.f);
            const float h = OG_BREIT / 2 - .12f, l = 2.3f;
            const Color c = mitA(rest <= 0 ? GOLDGELB : WHITE, .25f + .6f * v);
            for (float r : {-1.f, 1.f}) {
                viereck({o.x - l, o.z + r * h - .07f}, {o.x + l, o.z + r * h - .07f}, {o.x + l, o.z + r * h + .07f}, {o.x - l, o.z + r * h + .07f}, .3f, c);
                viereck({o.x + r * l - .07f, o.z - h}, {o.x + r * l + .07f, o.z - h}, {o.x + r * l + .07f, o.z + h}, {o.x + r * l - .07f, o.z + h}, .3f, c);
            }
        }
        if (k.breit) kreis({x0 + OG_GITTER, (w.ogTaste(k.ton) + w.ogTaste(k.ton + 1)) / 2}, .12f, 2.1f, GOLDGELB, .2f, .25f);
    }
}
static void ogKamera(const Welt& w, V2& ziel, float& weit, float& schwenk, float& hoch) {
    if (!w.ogLaeuft() || w.orgel.fertig > 95) return;
    const auto& f = w.plan.kampf[size_t(w.kampf)].f;
    schwenk = 1, weit = 43, hoch = 1.6f;
    ziel = {f.a.x + 14.2f, f.mitte().z};
}
static void ogTakt(const Welt& w) {
    const int platz = spielPlatz(w, SA::Orgel);
    if (platz < 0) return;
    const auto& s = w.orgel;
    const bool an = w.ogLaeuft();
    if (w.kampfZahl > platz && w.kampf != platz)
        ogSauber = 999;
    else if (an && s.fertig > 20)
        ogSauber++;
    else
        ogSauber = 0;
    for (int k = 0; k < OG_TOENE; k++) {
        float soll = 0;
        for (int i = 0; i < 4; i++) soll = std::max(soll, an && w.sp[i].aktiv && s.auf[size_t(i)] == k ? 1.f : 0.f);
        ogDruck[k] += (soll - ogDruck[k]) * .35f;
    }
    for (int k = 0; k < 2; k++) {
        float soll = ogSauber > 60 ? .5f + .5f * sinf(w.takt * .12f + k * PI) : 0;
        for (int t = 0; t < 4 && an; t++) soll = std::max(soll, s.klingt[size_t(k * 4 + t)] / 20.f);
        ogArm[k] += (soll - ogArm[k]) * .2f;
    }
    if (an && s.fertig && s.fertig < 150 && w.takt % 4 == 0) {
        const auto& f = w.plan.kampf[size_t(platz)].f;
        const int k = int(zf() * 7.99f);
        notenflug(ogPfeife(f, k), 3 + ogHoehe(k), 2, GS_BUNT[k]);
    }
    if (an && s.fertig == 21) {
        const V2 o{w.plan.kampf[size_t(platz)].f.a.x + 32.6f, w.feldMitte().z + 3.05f};
        for (int k = 0; k < 16; k++) plus(FA::Staub, o + V2{0, zf() * 2 - 1}, 2.6f + 2 * zf(), .9f, 44, {190, 160, 240, 255}, {-.03f - .04f * zf(), .02f * zf(), (zf() - .5f) * .12f}, zf() * 360);
    }
}
static void ogZeile(const Welt& w) {
    const auto& s = w.orgel;
    bool dick = false;
    for (auto& k : s.note) dick |= k.breit && !k.z && k.wer >= 0 && k.wann - s.t < 4 * s.schlag;
    viewText(s.fertig              ? "Bravo! Der Hofmusiker ist frei!"
             : w.wellenPause > 0   ? "Die Riesenorgel"
             : s.finale            ? w.spielerzahl() > 1 ? "Lauft über alle Tasten!" : "Lauf über alle Tasten!"
             : s.pause && s.lob    ? "Bravo! Und gleich weiter!"
             : s.pause && s.wieder ? w.spielerzahl() > 1 ? "Noch einmal! Lauft auf die Tasten, die aufleuchten" : "Noch einmal! Lauf auf die Taste, die aufleuchtet"
             : dick                ? "Ein Dicker! Zwei Tasten zugleich!"
             : w.spielerzahl() > 1 ? "Teilt euch auf! Pustet sie mit der richtigen Taste weg"
                                   : "Steh auf der Taste, wenn einer am Gitter ankommt",
             640, 8, 30, WHITE, 1);
}
static void ogZeichen(const Welt& w) {
    const auto& s = w.orgel;
    if (!w.ogLaeuft() || w.wellenPause > 0 || s.fertig || (bannerZeit > 0 && bannerOben)) return;
    if (!s.finale) {  // so viele Notenblätter liegen noch da
        const float B = s.voll * 30.f, X = 1238 - B, Y = 74;
        DrawRectangleRounded({X - 14, Y - 8, B + 22, 48}, .5f, 8, {40, 30, 62, 215});
        for (int k = 0; k < s.voll; k++) {
            const bool da = k < s.blatt;
            DrawRectangleRec({X + k * 30, Y, 22, 31}, da ? Color{255, 252, 240, 255} : Color{92, 76, 122, 255});
            if (!da) continue;
            for (int q = 0; q < 3; q++) DrawRectangleRec({X + k * 30 + 3, Y + 7 + q * 7.f, 16, 1.5f}, {150, 140, 170, 255});
            DrawCircleV({X + k * 30 + 9, Y + 19}, 3.4f, {60, 44, 84, 255});
        }
        if (w.spiel.runde && (s.lob || !s.pause)) viewText(TextFormat("Teil %d von %d", w.rundeNr(), w.teile()), 640, 64, 24, GOLDGELB, 1);
    }
    if (s.kette > 4) viewText(TextFormat("%d Töne am Stück", s.kette), 1140, 118, 26, GOLDGELB, 1);
}
static bool ogEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int k = std::clamp(int(e.wert), 0, OG_TOENE - 1);
    switch (e.art) {
        case EA::SpielRunde:
            return w.spiel.art == SA::Orgel;
        case EA::OgTritt:
            plus(FA::Ring, o, .3f, 1.1f, 12, mitA(GS_BUNT[k], .8f));
            break;
        case EA::OgTon: {
            const auto& f = w.plan.kampf[size_t(std::max(0, w.kampf))].f;
            notenflug(ogPfeife(f, k), 3 + ogHoehe(k), e.nach.x < 0 ? 1 : 3, GS_BUNT[k]);
            if (e.nach.x < 0) break;
            for (int q = 0; q < 6; q++) plus(FA::Staub, o + V2{zf() - .5f, zf() - .5f}, .3f, .7f, 24, WHITE, {0, .1f + .08f * zf(), 0}, zf() * 360);  // der Windstoß
            plus(FA::Ring, o, .15f, 2.6f, 18, GS_BUNT[k]);
            if (e.nach.x > .5f && e.nach.x < 1.5f) sagtEinmal("Genau!", o, GOLDGELB);
            if (e.nach.x > 1.5f && e.nach.x < 2.5f) sagtEinmal("Zusammen!", o, GOLDGELB), wackel = std::max(wackel, .35f);
            break;
        }
        case EA::OgKlaut:
            sagtEinmal("He! Mein Blatt!", o, {255, 170, 150, 255});
            break;
        case EA::OgTeil:
            if (e.nach.z > .5f) break;
            for (int i = 0; i < 4; i++)
                if (w.sp[i].aktiv) ringsum(FA::Stern, w.sp[i].pos, 1.8f, 8, .4f, 30, GOLDGELB, .06f, .07f);
            break;
        case EA::OgFinale:
            melden("Und jetzt über alle Tasten!", GOLDGELB, 150);
            break;
        case EA::OgFertig:
            wackel = 1;
            for (int q = 0; q < 4; q++) plus(FA::Ring, o + V2{8, 0}, .2f, 6.f + 4 * q, 26 + 8.f * q, GS_BUNT[q * 2]);
            break;
        case EA::OgTakt:
            break;
        default:
            return false;
    }
    return true;
}
