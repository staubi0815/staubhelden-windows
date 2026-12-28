// 1-1 „Fußball": Feldlinien, Tore, Ball und die Knochlinge im Feld. Wird nur von view.cpp eingebunden.
static Bild fbBild[FB_MAX];
static float fbSchritt[FB_MAX] = {}, fbRoll = 0, fbNetz[2] = {};
static int fbGeklappt[4] = {}, fbTorTakt = -99;
constexpr int FB_WEG = 165;  // nach dem Schlusspfiff zerstäubt einer nach dem anderen
static bool fussLaeuft(const Welt& w) { return w.spiel.art == SA::Fussball && !w.gewonnen && w.kampf >= 0; }
static int fussPlatz(const Welt& w) {
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].spiel == SA::Fussball) return int(k);
    return -1;
}
static void kreide(V2 a, V2 b) {
    const V2 d = b - a;
    auto& l = stelle(T_KREIDE, (a + b) * .5f, .015f, atan2f(d.x, d.z), 1);
    l.form[2] = laenge(d);
}
static void fussBild(const Welt& w) {
    const int platz = fussPlatz(w);
    if (platz < 0) return;
    const auto& r = w.plan.kampf[size_t(platz)].f;
    const V2 m = r.mitte(), h{(r.b.x - r.a.x) * .5f - FB_LINIE, (r.b.z - r.a.z) * .5f - .25f};
    if (!imBlick(m, 40)) return;
    for (int s : {-1, 1}) {
        kreide(m + V2{-h.x, h.z * s}, m + V2{h.x, h.z * s});
        kreide(m + V2{h.x * s, -h.z}, m + V2{h.x * s, h.z});
        const float tief = 3.4f, breit = FB_TOR + 1.5f;  // Torraum
        kreide(m + V2{h.x * s, -breit}, m + V2{(h.x - tief) * s, -breit});
        kreide(m + V2{h.x * s, breit}, m + V2{(h.x - tief) * s, breit});
        kreide(m + V2{(h.x - tief) * s, -breit}, m + V2{(h.x - tief) * s, breit});
        // Ihr Tor (rechts) ist lila, unseres golden. Das Netz bauscht sich, wenn der Ball einschlägt
        auto& t = stelle(T_FUSSTOR, m + V2{h.x * s, 0}, 0, s > 0 ? 0 : PI, 1, 0,
                         s > 0 ? Color{140, 60, 220, 255} : Color{255, 190, 40, 255}, .72f);
        t.form[0] = 1 + .22f * fbNetz[s > 0] * fabsf(sinf(w.takt * .35f));
    }
    kreide(m + V2{0, -h.z}, m + V2{0, h.z});
    for (int k = 0; k < 20; k++) {
        const float a = k * PI / 10, b = (k + 1) * PI / 10;
        kreide(m + V2{sinf(a), cosf(a)} * 2.6f, m + V2{sinf(b), cosf(b)} * 2.6f);
    }
    if (!fussLaeuft(w)) return;
    const auto& f = w.fuss;
    const bool heiss = f.feuer > 0;
    auto& b = stelle(T_BALL, f.ort, f.y + .4f, atan2f(f.v.x, f.v.z), 1.05f, fbRoll, {255, 120, 30, 255},
                     heiss ? .5f + .15f * sinf(w.takt * .8f) : 0);
    if (f.y < .03f && f.vy > 1) b.form[1] = .8f;
    if (heiss && laenge(f.v) > 1)  // der Feuerball zieht einen Schweif, damit man ihn im Gewusel findet
        plus(FA::Staub, f.ort - norm(f.v) * .5f, f.y + .45f, .9f, 20, w.takt % 2 ? Color{255, 140, 40, 235} : Color{255, 206, 90, 235}, {0, .02f, 0}, zf() * 360);
}
static void fussFiguren(const Welt& w) {
    if (!fussLaeuft(w)) return;
    const auto& f = w.fuss;
    auto& g = fig[3];
    auto A = [&](const char* n) { return g.finde(n); };
    for (int i = 0; i < f.n; i++) {
        const auto& k = f.k[size_t(i)];
        auto& b = fbBild[i];
        if (f.fertig > FB_WEG + i * 4) continue;
        float y = 0, platt = 0;
        V2 blick = k.blick;
        const bool freut = f.fertig || f.jubel < 0;
        if (k.purzel > 0) {  // erst kullert er, dann sitzt er benommen da und rappelt sich wieder auf
            const float t = 75.f - k.purzel, d = std::clamp(t / 22, 0.f, 1.f);
            const float dreh = atan2f(blick.x, blick.z) + (1 - d) * 9;
            blick = {sinf(dreh), cosf(dreh)};
            y = .7f * sinf(PI * d), platt = d >= 1 ? std::min(1.f, k.purzel / 14.f) : 0;
            pose(g, b, A("Hit_A"), 5 + sinf(w.takt * .2f) * 2, false);
        } else if (freut)
            pose(g, b, A("Taunt"), w.takt * .5f + i * 11, true);
        else if (f.jubel > 0)
            pose(g, b, A("Hit_A"), 4 + sinf(w.takt * .1f + i), false, .1f);  // lässt den Kopf hängen
        else if (k.holt > 0)
            pose(g, b, A("1H_Melee_Attack_Chop"), std::max(0.f, 9.f - k.holt * .35f), false, .4f);
        else if (laenge(k.v) > .5f)
            pose(g, b, A("Walking_D_Skeletons"), fbSchritt[i] + i * 5, true);
        else
            pose(g, b, A("Idle"), w.takt * .4f + i * 9, true);
        const bool gleich = k.holt > 0 && k.holt < 16;
        auto& a = ein(g, b, k.pos, y, blick, k.huete ? 1.06f : .9f,
                      gleich ? Color{255, 110, 80, 255} : k.huete ? GOLDGELB : Color{176, 120, 232, 255},
                      gleich ? .35f : k.huete ? .32f : .1f);
        if (platt > 0) a.form[0] = a.form[2] = 1 + .16f * platt, a.form[1] = 1 - .34f * platt;
    }
}
static void fussBoden(const Welt& w) {
    if (!fussLaeuft(w)) return;
    const auto& f = w.fuss;
    if (f.y > .6f) kreis(f.ort, .23f, .42f, {40, 30, 62, 150}, .06f, .5f);  // so weiß man, wo er landet
    if (f.pause == 0 && !f.fertig) kreis(f.ort, .235f, .72f + .06f * sinf(w.takt * .15f), GOLDGELB, .09f, 0);
    for (int i = 0; i < f.n; i++)
        if (const auto& k = f.k[size_t(i)]; k.holt > 0)  // gleich schießt er: hauen oder Ball wegnehmen!
            kreis(k.pos, .24f, .7f + .035f * k.holt, {255, 110, 80, 255}, .13f, .12f);
}
static void fussTakt(const Welt& w) {
    if (w.takt < 2) std::fill_n(fbGeklappt, 4, 0), fbTorTakt = -99, fbNetz[0] = fbNetz[1] = 0;
    fbNetz[0] *= .95f, fbNetz[1] *= .95f;
    if (!fussLaeuft(w)) return;
    const auto& f = w.fuss;
    if (w.spiel.t < 2)
        for (auto& b : fbBild) b.anim = -1;
    fbRoll += laenge(f.v) * DT / .42f;
    for (int i = 0; i < f.n; i++) {
        const auto& k = f.k[size_t(i)];
        fbSchritt[i] += laenge(k.v) * .28f;
        if (k.purzel > 0 && w.takt % 14 == 0) {
            const float a = w.takt * .23f;
            plus(FA::Stern, k.pos + V2{sinf(a), cosf(a)} * .4f, 1.5f, .34f, 22, WHITE, {0, .01f, 0});
        }
        if (f.fertig == FB_WEG + i * 4) {
            for (int s = 0; s < 6; s++)
                plus(FA::Staub, k.pos + V2{zf() - .5f, zf() - .5f}, .3f + zf(), 1.3f, 34, {170, 140, 210, 255},
                     {0, .03f, 0});
            ringsum(FA::Stern, k.pos, 1, 5, .4f, 30, WHITE, .05f, .07f);
        }
    }
    if (f.feuer > 0 && w.takt % 2)
        plus(FA::Funke, f.ort, f.y + .4f, .6f, 20, w.takt % 4 > 1 ? Color{255, 150, 50, 255} : GOLDGELB, {0, .015f, 0});
    if (f.fertig && f.fertig < FB_WEG && w.takt % 6 == 0) {
        const V2 o = w.feldMitte() + V2{zf() * 20 - 10, zf() * 10 - 5};
        plus(FA::Stern, o, 4 + 2 * zf(), .45f, 60, WHITE, {0, -.06f, 0});
    }
}
static void fussZeichen(const Welt& w) {
    if (!fussLaeuft(w) || w.wahlZeit || w.wellenPause > 0) return;
    const auto& f = w.fuss;
    if (bannerZeit > 0 && bannerOben) return;  // erst die Überschrift
    // Spielstand: links wir mit goldenen Bällen, rechts sie. Beim Tor hüpft die Zahl
    const float X = 640, Y = 92, hops = std::max(0.f, 1 - (w.takt - fbTorTakt) / 30.f);
    static float klar = 1;  // liegt der Ball dahinter oder steht dort eine Figur, wird die Tafel durchsichtig
    const auto dahinter = [&](V2 o) { const Vector2 q = bildOrt({o.x, .6f, o.z}, kam); return fabsf(q.x - X) < 150 && q.y > Y - 60 && q.y < Y + 74; };
    bool deckt = false;
    for (auto& g : w.ge) deckt |= g.lebt && g.art == Art::Ball && dahinter(g.pos);
    for (auto& p : w.sp) deckt |= p.aktiv && !p.computer && dahinter(p.pos);
    klar += ((deckt ? .25f : 1.f) - klar) * .15f;
    const auto matt = [&](Color c) { return Color{c.r, c.g, c.b, (unsigned char)(float(c.a) * klar)}; };
    DrawRectangleRounded({X - 118, Y - 24, 236, 56}, 1, 10, matt({40, 30, 62, 225}));
    DrawRectangleRounded({X - 112, Y - 18, 92, 44}, 1, 10, matt({255, 206, 88, 255}));
    DrawRectangleRounded({X + 20, Y - 18, 92, 44}, 1, 10, matt({176, 120, 232, 255}));
    viewText(TextFormat("%d", f.tore), X - 66, Y - 16 - 6 * hops, 40 + 14 * hops, WHITE, 1);
    viewText(TextFormat("%d", f.gegen), X + 66, Y - 16, 40, WHITE, 1);
    viewText(":", X, Y - 18, 40, WHITE, 1);
    if (f.pause > 0 || f.jubel || f.fertig) return;
    for (int i = 0; i < 4; i++) {  // bis es ein paarmal geklappt hat, zeigt die Taste, wann man schießen kann
        const auto& p = w.sp[i];
        if (!p.aktiv || !viewArt[i] || p.z != SZ::Frei || fbGeklappt[i] >= 3 || laenge(p.pos - f.ort) > 2.1f) continue;
        const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
        tastenRing({std::clamp(m.x, 80.f, 1200.f), std::clamp(m.y - 26, 170.f, 560.f)}, 0, viewArt[i] == 2, "schießen",
                   int(w.takt), false, 1);
    }
}
static void fussZeile(const Welt& w) {
    const auto& f = w.fuss;
    const int noch = FB_SOLL - f.tore;
    viewText(f.fertig        ? "Gewonnen! Der Weg ist frei!"
             : f.jubel > 0   ? "TOOOR!"
             : f.jubel < 0   ? "Oh! Gleich noch einmal!"
             : f.gegen > f.tore ? "Haut sie um, bevor sie schießen!"
             : w.frist()     ? "So viele Tore, wie ihr könnt! A halten: Feuerschuss"
             : noch == 1     ? "Noch ein Tor!"
                             : "Ab ins lila Tor! A: schießen, A halten: Feuerschuss",
             640, 8, 30, WHITE, 1);
}
static bool fussEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::FussAnstoss:
            plus(FA::Ring, o, .3f, 2.6f, 26, WHITE);
            break;
        case EA::FussTritt:
            if (e.nach.x > 8) {  // ein echter Schuss, kein Dribbeln
                const bool heiss = e.nach.z > .5f;
                plus(FA::Ring, o, .4f, heiss ? 2.6f : 1.5f, 16, heiss ? Color{255, 150, 50, 255} : WHITE);
                ringsum(FA::Staub, o, .2f, 5, .7f, 20, {236, 224, 200, 255}, .06f, .03f);
                if (heiss) wackel = std::max(wackel, .3f), melden("Feuerschuss!", {255, 170, 60, 255}, 50);
                if (const int i = int(e.wert); i >= 0 && i < 4) fbGeklappt[i]++;
            }
            break;
        case EA::FussHolt:
            break;
        case EA::FussPurzelt:
            ringsum(FA::Stern, o, .9f, 5, .4f, 26, WHITE, .06f, .08f);
            plus(FA::Staub, o, .2f, 1.2f, 24, {236, 224, 200, 255});
            break;
        case EA::FussGehalten:
            plus(FA::Ring, o, .8f, 1.8f, 18, GOLDGELB);
            sagt("Gehalten!", o, {214, 180, 255, 255});
            break;
        case EA::FussTor: {
            const bool uns = e.wert > .5f;
            fbNetz[uns] = 1;
            if (!uns) {
                ringsum(FA::Staub, o, .6f, 8, 1.1f, 34, {170, 140, 210, 255}, .06f, .04f);
                break;
            }
            fbTorTakt = w.takt;
            wackel = std::max(wackel, .5f);
            for (int k = 0; k < 3; k++) plus(FA::Ring, o, .3f, 3.f + 2.5f * k, 26 + 8.f * k, GOLDGELB);
            ringsum(FA::Stern, o, 1.2f, 14, .55f, 48, WHITE, .11f, .13f);
            ringsum(FA::Funke, o, 1, 10, .5f, 40, GOLDGELB, .14f, .1f);
            std::erase_if(worte, [](auto& q) { return !strcmp(q.t, "Gehalten!"); });
            sagt("TOOOR!", o + V2{-2.5f, 0}, GOLDGELB);
            break;
        }
        case EA::FussNochmal:
            sagt("Neues Spiel! Sie werden schon müde.", o, {255, 206, 170, 255});
            break;
        default:
            return false;
    }
    return true;
}
