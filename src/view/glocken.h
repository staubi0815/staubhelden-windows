// 3-5 „Glockenspiel": acht Klangplatten vor der eingefrorenen Glocke. Wird nur von view.cpp eingebunden.
static const Color GS_BUNT[GS_TOENE] = {{240, 88, 92, 255},   {255, 154, 66, 255}, {250, 214, 74, 255},
                                        {124, 210, 106, 255}, {70, 206, 196, 255}, {92, 150, 246, 255},
                                        {168, 126, 236, 255}, {250, 142, 200, 255}};
static void antworte(int wer, bool gut, char taste, std::string folge, V2 ort, float hoch);
static bool antwortMensch(const Welt& w, int i);
// Bling oder rotes X über einem Menschen. Computerfreunde brauchen keine Antwort
static void tasteJa(const Welt& w, int i, char taste, const char* t) {
    if (!viewRuhig && antwortMensch(w, i)) antworte(i, true, taste, t, w.sp[size_t(i)].pos, 2.6f);
}
static void tasteNein(const Welt& w, int i, char taste, const char* t) {
    if (!viewRuhig && antwortMensch(w, i)) antworte(i, false, taste, t, w.sp[size_t(i)].pos, 2.6f);
}
static float gsEis = 3, gsSchwung = 0;  // so viel Eis ist zu sehen, so stark pendelt die Glocke
static int gsGeklappt[4] = {}, gsHupf[2] = {-99, -99}, gsTakt = -99;
static bool glockenLaeuft(const Welt& w) { return w.spiel.art == SA::Glocken && !w.gewonnen && w.kampf >= 0; }
static int glockenPlatz(const Welt& w) {
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].spiel == SA::Glocken) return int(k);
    return -1;
}
// Die große Glocke im Stuhl. eis 3: ganz zugefroren
static void glockeBild(V2 g, float eis, float pendel, float glanz) {
    const float S = 1.35f;
    auto dick = [&](float k) { return std::clamp(eis - k, 0.f, 1.f); };
    const float reif = dick(0);
    stelle(T_GLOCKENSTUHL, g, 0, 0, S, 0, {214, 236, 255, 255}, .3f * reif);
    auto& b = stelle(T_GLOCKE_GROSS, g, 3.18f * S, 0, S, 0, reif > .05f ? Color{150, 206, 250, 255} : GOLDGELB,
                     reif > .05f ? .72f * reif : glanz);
    b.form[3] = pendel;
    if (reif > 0)  // Eiszapfen am Balken und am Rand der Glocke
        for (int k = 0; k < 9; k++) {
            const bool oben = k < 4;
            const V2 o = oben ? V2{(k - 1.5f) * 1.15f, .32f} : V2{(k - 6) * .52f, 1.12f - .16f * std::abs(k - 6)};
            const float l = (oben ? .5f : .42f) + .1f * (k % 3);
            auto& e = stelle(T_ZAPFEN, g + o, (oben ? 3.2f : 1.62f) * S - 1.55f * l * reif, 0, l);
            e.form[1] = reif;
        }
    if (const float d = dick(1); d > 0)
        for (int k = 0; k < 5; k++) {
            auto& e = stelle(T_EISWAND, g + V2{(k - 2) * 1.05f, 1.35f - .12f * std::abs(k - 2)}, 0, k * 2.1f,
                             (1.05f + .1f * (k % 2)) * (.4f + .6f * d));
            e.form[1] = (k % 2 ? .75f : .95f) * d;
        }
    if (const float d = dick(2); d > 0)
        for (int k = 0; k < 8; k++) {
            auto& e = stelle(T_EISWAND, g + V2{(k - 3.5f) * 1.02f, 2.15f - .05f * fabsf(k - 3.5f)}, 0, k * 1.7f + 1,
                             (.95f + .1f * (k % 3)) * (.4f + .6f * d));
            e.form[1] = (.55f + .16f * (k % 3)) * d;
        }
}
static void glockenBild(const Welt& w) {
    const int platz = glockenPlatz(w);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    const V2 m = f.mitte() + V2{0, GS_TIEFER}, g{f.mitte().x, f.a.z + GS_GLOCKE};
    if (!imBlick(m, 40)) return;
    const float T = w.takt;
    const bool an = glockenLaeuft(w);
    const auto& l = w.glocken;
    for (int k = 0; k < GS_TOENE; k++) {
        const V2 o = m + V2{(k % 4 - 1.5f) * GS_WEIT, k < 4 ? GS_WEIT * .5f : -GS_WEIT * .5f};
        const float kling = an ? l.klingt[size_t(k)] / 18.f : 0;
        stelle(T_KLANGRAND, o, 0, k * 1.3f, 1);
        auto& p = stelle(T_KLANGPLATTE, o, -.07f * kling, 0, 1 + .05f * kling, 0,
                         kling > .6f ? Color{255, 255, 255, 255} : GS_BUNT[k], kling > .6f ? .85f : .82f);
        p.form[1] = 1 - .3f * kling;
    }
    // Die Glocke im Eis
    glockeBild(g, gsEis, gsSchwung * sinf(T * .085f), .06f + .1f * gsSchwung);
    for (int s = 0; s < 2; s++) {  // zwei Wichte spielen, was übrig bleibt
        const float h = T - gsHupf[s];
        auto& q = stelle(T_WICHT_FREI + s, g + V2{s ? 4.3f : -4.3f, 1.2f}, h < 16 ? .5f * sinf(h / 16 * PI) : 0,
                         (s ? -.35f : .35f) + .1f * sinf(T * .05f + s), 1.15f);
        q.form[3] = an && !l.pause ? .1f * sinf(T * PI / std::max(1.f, l.schlag)) : .04f * sinf(T * .06f + s);
    }
}
static void glockenBoden(const Welt& w) {
    if (!glockenLaeuft(w) || w.wellenPause > 0 || w.glocken.pause || w.glocken.fertig) return;
    const auto& l = w.glocken;
    for (auto& k : l.note) {
        const int rest = k.wann - l.t;
        if (k.z || k.wer < 0 || rest > l.vor || rest < -l.fenster) continue;
        const V2 o = w.glockenOrt(k.ton);
        const float f = std::clamp(float(rest) / l.vor, 0.f, 1.f), da = std::min(1.f, (1 - f) * 3.5f);
        const bool jetzt = rest <= l.fenster;
        const Color c = GS_BUNT[k.ton];
        kreis(o, .24f, GS_R * (1 + 1.55f * f), jetzt ? Color{255, 255, 255, 255} : mitA(c, da), jetzt ? .2f : .15f, 0);
        if (jetzt) kreis(o, .25f, GS_R * .98f, GOLDGELB, .1f, .28f);
    }
}
static void glockenTakt(const Welt& w) {
    if (w.takt < 2) std::fill_n(gsGeklappt, 4, 0), gsEis = 3, gsSchwung = 0, gsHupf[0] = gsHupf[1] = gsTakt = -99;
    const int platz = glockenPlatz(w);
    const bool vorbei = w.kampfZahl > platz && w.kampf != platz;
    gsEis += std::clamp((vorbei ? 0.f : glockenLaeuft(w) ? float(w.glocken.eis) : 3.f) - gsEis, -.02f, .3f);
    if (vorbei) gsEis = 0;
    gsSchwung *= glockenLaeuft(w) && w.glocken.fertig ? 1 : .985f;
    if (!glockenLaeuft(w)) return;
    if (w.glocken.fertig && w.takt % 5 == 0) {
        const V2 o = w.grosseGlocke();
        plus(FA::Funke, o + V2{zf() * 8 - 4, zf() * 2}, 1 + 4 * zf(), .45f, 40, w.takt % 2 ? GOLDGELB : SCHNEEWEISS,
             {0, .02f, 0});
    }
}
static void glockenZeichen(const Welt& w) {
    const auto& l = w.glocken;
    if (!glockenLaeuft(w) || w.wahlZeit || w.wellenPause > 0 || !w.spiel.runde || l.fertig) return;
    const float T = w.takt;
    // Rechts: so viele Töne sitzen, bis zur Marke müssen es werden
    if (l.soll && !l.pause) {
        const float X = 1016, Y = 92, B = 216, f = std::clamp(float(l.getroffen) / l.soll, 0.f, 1.f),
                    q = w.glockenQuote();
        DrawRectangleRounded({X - 14, Y - 16, B + 28, 34}, 1, 8, {40, 30, 62, 215});
        DrawRectangleRounded({X, Y - 6, B, 14}, 1, 8, {92, 76, 122, 255});
        if (f > .03f) DrawRectangleRounded({X, Y - 6, B * f, 14}, 1, 8, f >= q ? Color{130, 240, 150, 255} : GOLDGELB);
        DrawRectangleRounded({X + B * q - 3, Y - 13, 6, 28}, 1, 4, WHITE);
        if (l.kette > 4) viewText(TextFormat("%d am Stück", l.kette), X + B / 2, Y + 20, 28, GOLDGELB, 1);
    }
    if (l.t < 0 && !l.pause) {  // einzählen
        const int noch = std::clamp(int(-l.t / l.schlag) + 1, 1, 4);
        const float v = fmodf(-l.t / l.schlag, 1.f);
        viewText(TextFormat("%d", 5 - noch), 640, 180, 90 + 30 * v, WHITE, 1);
    }
    for (int i = 0; i < 4; i++) {  // bis es ein paarmal geklappt hat, zeigt die Taste den Augenblick
        const auto& p = w.sp[i];
        if (!p.aktiv || !viewArt[i] || p.z == SZ::Blase || gsGeklappt[i] >= 5 || l.pause) continue;
        for (auto& k : l.note) {
            const int rest = k.wann - l.t;
            if (k.z || k.wer < 0 || rest > l.fenster || rest < -l.fenster || laenge(p.pos - w.glockenOrt(k.ton)) > GS_R)
                continue;
            const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
            tastenRing({std::clamp(m.x, 80.f, 1200.f), std::clamp(m.y - 26, 140.f, 560.f)}, 0, viewArt[i] == 2,
                       "jetzt!", int(T), false, true);
            break;
        }
    }
}
static void glockenZeile(const Welt& w) {
    const auto& l = w.glocken;
    viewText(l.fertig                   ? "Bimm, bamm! Die Glocke ist frei!"
             : w.spiel.runde == 0       ? "Das Glockenspiel"
             : l.pause && !l.gelang     ? "Fast! Dieselbe Strophe noch einmal"
             : l.pause && l.gelang < 2 ? "Wunderschön! Eine Strophe noch"
             : l.pause                  ? "Eine Schicht Eis ist weg!"
             : w.stufe == Stufe::Leicht ? "Stellt euch rechtzeitig auf die Platte. Noch schöner: A!"
             : w.spielerzahl() > 1      ? "Teilt euch die Platten auf! Schließt sich der Ring: A"
                                        : "Auf die Platte, und wenn sich der Ring schließt: A",
             640, 8, 30, WHITE, 1);
    if (w.spiel.runde && !l.fertig) viewText(TextFormat("Strophe %d von %d", w.rundeNr(), w.teile()), 640, 64, 24, GOLDGELB, 1);
}
static bool glockenEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::GsTon: {
            const Color c = GS_BUNT[std::clamp(int(e.wert), 0, GS_TOENE - 1)];
            if (e.nach.x == 4) {
                const int s = int(e.wert) % 2;
                gsHupf[s] = w.takt;
                plus(FA::Funke, w.grosseGlocke() + V2{s ? 4.3f : -4.3f, 1.4f}, 2.2f, .4f, 26, c, {0, .04f, 0});
                break;
            }
            plus(FA::Ring, o, .3f, e.nach.x == 2 ? 3.f : 2.2f, 20, c);
            ringsum(FA::Funke, o, .4f, e.nach.x == 2 ? 9 : 5, .4f, 28, c, .07f, .09f);
            if (e.nach.x == 2) ringsum(FA::Stern, o, .9f, 4, .4f, 34, WHITE, .05f, .09f);
            for (int i = 0; i < 4; i++)
                if (w.sp[i].aktiv && laenge(w.sp[i].pos - o) < GS_R + .3f && w.glocken.schlug[i] > 12 && ++gsGeklappt[i] < 4) {
                    const int still = viewAntwort;
                    tasteJa(w, i, 'A', ""), viewAntwort = still;  // der Ton der Platte ist hier das Bling
                }
            if (const int k = int(e.nach.z); k && k % 10 == 0)
                sagt(k > 10 ? "Wunderbar!" : "Zehn am Stück!", o, GOLDGELB);
            break;
        }
        case EA::GsKlonk:
            plus(FA::Staub, o, .2f, .7f, 16, {200, 196, 214, 255});
            tasteNein(w, int(e.nach.x), 'A', e.nach.z > 1.5f ? "Zu spät!" : e.nach.z > .5f ? "Zu früh!" : e.nach.z > -.5f ? "Warte auf den Ring!" : "Erst auf eine Platte!");
            break;
        case EA::SpielRunde:
            return w.spiel.art == SA::Glocken;
        case EA::GsVerpasst:
            plus(FA::Staub, o, .3f, 1.f, 24, {150, 146, 172, 255});
            break;
        case EA::GsSchmilzt:
            wackel = std::max(wackel, .5f);
            gsSchwung = e.wert == 0 ? .42f : .14f;
            for (int k = 0; k < 14; k++) {
                const float x = zf() * 7 - 3.5f, y = .5f + 3 * zf();
                plus(FA::Staub, o + V2{x, 1.5f}, y, 1.3f, 44, SCHNEEWEISS, {0, .02f, .02f});
                if (k % 2) fliegt(T_SCHNEEBROCKEN, {o.x + x, y, o.z + 1.8f}, {x * .03f, .12f, .05f + .06f * zf()}, .8f);
            }
            sagt(e.wert == 0 ? "BIMM! BAMM!" : e.nach.z > 0 ? "Zugabe!" : "Es taut!", o + V2{0, 2}, GOLDGELB);
            break;
        case EA::GsNochmal:
            sagt("Fast! Noch einmal!", o, {255, 206, 170, 255});
            break;
        case EA::GsTakt:
            gsTakt = w.takt;
            break;
        default:
            return false;
    }
    return true;
}
