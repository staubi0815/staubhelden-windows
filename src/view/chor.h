// W-6 „Die Zugabe": vier Platten in den Farben der Spieler, dahinter schwebt Nimbus und singt mit, die Freunde aus den Wolken hören zu.
// Regeln in src/sim/chor.cpp, aufgerufen aus nimbus.h
static std::array<int, 4> chKann{};  // so oft hat es schon geklappt, dann braucht er kein Zeichen mehr
static float chJubel = 0;            // so hell ist es schon: wächst mit jedem Ton
static const Kampfplatz* chPlatz(const LevelPlan& p) {
    for (auto& k : p.kampf)
        if (k.spiel == SA::Zugabe) return &k;
    return nullptr;
}
static void chBild(const Welt& w) {
    const auto* k = chPlatz(w.plan);
    if (!k || !imBlick(k->f.mitte(), 42)) return;
    const float T = w.takt;
    const auto& c = w.chor;
    const bool an = w.chorLaeuft(), frei = w.kampfZahl >= int(k - w.plan.kampf.data());
    const V2 m = k->f.mitte();
    const float schlag = an && !c.pause ? c.t / c.schlag : T / 33.f, wipp = fabsf(sinf(schlag * PI));  // alle wippen im Takt
    if (frei) {  // Nimbus schwebt gleich hinter der Wolke
        auto& n = stelle(T_NI_GANZ_M, m + V2{0, -8.2f}, .2f + .35f * sinf(schlag * PI * .5f), -.62f, 2.7f, .05f * sinf(schlag * PI * .5f));
        n.form[1] = 1 + .02f * wipp;
        struct Gast {
            const char* wer;
            V2 o;
            float dreh;
        };
        static const Gast GAESTE[] = {{"husch", {-10.4f, 1.8f}, .8f}, {"pusta", {-11.6f, -1.6f}, .7f}, {"wirbel", {-9.2f, -4.6f}, .5f}, {"gustav", {10.2f, 2}, -.8f}, {"flitz", {11.8f, -1.2f}, -.7f}, {"graupel", {9.4f, -4.4f}, -.5f}};
        for (auto& g : GAESTE) woDorf(g.wer, "jubelt", m + g.o, g.dreh, schlag * .52f + g.o.x);
    }
    const int n = std::max(1, w.spielerzahl());
    for (int i = 0, nr = 0; i < MAX_SPIELER; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const V2 o = m + V2{(float(nr) - (n - 1) * .5f) * CH_WEIT, 1.2f + .35f * (float(nr) - (n - 1) * .5f) * (float(nr) - (n - 1) * .5f)};
        const float kl = an ? c.klingt[size_t(nr)] / 24.f : 0;
        stelle(T_KLANGRAND, o, 0, nr * 1.3f, 1);
        auto& p = stelle(T_KLANGPLATTE, o, -.07f * kl, 0, 1 + .06f * kl, 0, kl > .6f ? WHITE : SPF[i], .84f);
        p.form[1] = 1 - .3f * kl;
        nr++;
    }
}
static void chBoden(const Welt& w) {
    if (!w.chorLaeuft() || w.chor.pause || w.chor.fertig || w.wellenPause > 0) return;
    const auto& c = w.chor;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const int nr = w.chorPlatz(i);
        for (auto& k : c.note) {
            const int rest = k.wann - c.t;
            if (k.wer != nr || k.z || rest > c.vor || rest < -c.fenster) continue;
            const float f = std::clamp(float(rest) / float(c.vor), 0.f, 1.f), da = std::min(1.f, (1 - f) * 3.5f);
            const bool jetzt = rest <= c.fenster;
            const V2 o = w.chorOrt(nr);
            kreis(o, .24f, CH_R * (1 + 1.3f * f), jetzt ? WHITE : mitA(SPF[i], da), jetzt ? .2f : .15f, 0);
            if (jetzt) kreis(o, .25f, CH_R * .98f, GOLDGELB, .1f, .28f);
        }
    }
}
static void chTakt(const Welt& w) {
    if (w.takt < 3) chKann = {}, chJubel = 0;
    const auto* k = chPlatz(w.plan);
    if (!k || w.kampfZahl < int(k - w.plan.kampf.data()) || !imBlick(k->f.mitte(), 34)) return;
    const V2 m = k->f.mitte(), blas = m + V2{0, k->f.a.z - m.z - 7.5f};
    const bool ende = w.chor.fertig || w.kampfZahl > int(k - w.plan.kampf.data());
    if (ende || (w.chorLaeuft() && w.spiel.runde == 3)) {  // aus dem Blasloch sprühen Sterne, am Ende regnet es sie über alle
        if (w.takt % (ende ? 3 : 7) == 0) plus(w.takt % 2 ? FA::Stern : FA::Funke, blas + V2{(zf() - .5f) * 1.2f, 0}, 5.4f, .5f, 60, w.takt % 4 ? GOLDGELB : WHITE, {(zf() - .5f) * .14f, .16f + .06f * zf(), .05f + .05f * zf()});
        if (ende && w.takt % 4 == 0) plus(FA::Stern, m + V2{(zf() - .5f) * 24, (zf() - .5f) * 10}, 6 + 2 * zf(), .42f, 90, SPF[size_t(w.takt / 4 % 4)], {0, -.05f, 0}, zf() * 6);
    }
}
static void chZeichen(const Welt& w) {
    const auto& c = w.chor;
    if (!w.chorLaeuft() || c.pause || c.fertig || w.wellenPause > 0) return;
    if (c.t < 0) {
        const int noch = std::clamp(int(-c.t / c.schlag) + 1, 1, 4);
        viewText(TextFormat("%d", 5 - noch), 640, 170, 90 + 30 * fmodf(-c.t / c.schlag, 1.f), WHITE, 1);
    }
    for (int i = 0; i < MAX_SPIELER; i++) {  // bis es ein paarmal geklappt hat, zeigt die Taste den Augenblick
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || chKann[size_t(i)] >= 3) continue;
        for (auto& k : c.note)
            if (k.wer == w.chorPlatz(i) && !k.z && std::abs(k.wann - c.t) <= c.fenster) {
                const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
                tastenRing({std::clamp(m.x, 80.f, 1200.f), std::clamp(m.y - 26, 140.f, 560.f)}, 0, viewArt[i] == 2, "jetzt!", int(w.takt), false, i);
                break;
            }
    }
}
static bool chEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    switch (e.art) {
        case EA::ChTon: {
            Color c = WHITE;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (w.sp[size_t(i)].aktiv && w.chorPlatz(i) == int(e.nach.x)) {
                    c = SPF[i];
                    if (++chKann[size_t(i)] < 4) {
                        const int still = viewAntwort;
                        tasteJa(w, i, 'A', ""), viewAntwort = still;  // der Ton selbst ist hier das Bling
                    }
                }
            const float hoch = 1.6f + .12f * e.wert;
            plus(FA::Ring, o, .3f, e.nach.z > 0 ? 3.f : 2.2f, 20, c);
            ringsum(e.nach.z > 0 ? FA::Stern : FA::Funke, o, .6f, e.nach.z > 0 ? 8 : 5, .42f, 34, c, .07f, .1f);
            plus(FA::Stern, o, hoch, .7f, 70, c, {.02f, .05f, -.09f});  // der Ton fliegt zu Nimbus hinüber
            return true;
        }
        case EA::ChKlonk:
            plus(FA::Staub, o, .2f, .7f, 16, {200, 196, 214, 255});
            if (chKann[size_t(e.wert)] < 6) tasteNein(w, int(e.wert), 'A', e.nach.x > 1.5f ? "Zu spät!" : e.nach.x > .5f ? "Zu früh!" : "Gleich bist du dran!");
            return true;
        case EA::ChStill: plus(FA::Staub, o, .3f, .8f, 22, {170, 166, 196, 255}); return true;
        case EA::SpielRunde:
            if (w.spiel.art != SA::Zugabe) return false;
            melden(e.wert < 1.5f ? "Jeder allein" : e.wert < 2.5f ? "Immer zwei" : "Und jetzt alle!", GOLDGELB, 110);
            return true;
        case EA::ChTakt: case EA::ChTeil: return true;
        case EA::ChFertig:
            jubelnAlle(w), wackel = std::max(wackel, .2f);
            for (int k = 0; k < 4; k++) ringsum(FA::Stern, o + V2{(k - 1.5f) * 4, 0}, 1.4f, 14, .55f, 60, SPF[k], .13f, .16f);
            return true;
        default: return false;
    }
}
