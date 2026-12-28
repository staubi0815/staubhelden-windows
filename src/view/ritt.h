// Schleimritt: Teich, Reittiere, Kobolde auf der Flucht und der Hauptmann. Wird nur von view.cpp eingebunden.
static Feder fRitt[4], fChef;
static float rittHoch(const Hops& h) { return h.hoehe(h.dauer > 60 ? 4.5f : h.dauer > 30 ? 2.9f : 1.15f); }
static bool rittLaeuft(const Welt& w) { return w.spiel.art == SA::Ritt && !w.gewonnen && w.kampf >= 0; }
static int rittPlatz(const Welt& w) {  // Nummer des Kampfplatzes mit dem Teich
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].spiel == SA::Ritt) return int(k);
    return -1;
}
static bool imTeich(const Welt& w, V2 p) {
    const int k = rittPlatz(w);
    if (k < 0) return false;
    return teichHier(p - w.plan.kampf[k].f.mitte());
}
static bool aufInsel(const Welt& w, V2 p) {
    const V2 m = w.plan.kampf[std::max(0, rittPlatz(w))].f.mitte();
    for (V2 o : RITT_INSEL)
        if (laenge(m + o - p) < 1.9f) return true;
    return false;
}
static float rittWuchs(const Welt& w) {  // die Reittiere tauchen auf, sobald der Platz schließt
    return w.spiel.t > 0 || w.wellenPause <= 0 ? 1 : std::clamp((90 - w.wellenPause) / 24.f, 0.f, 1.f);
}
static float rittDeck(const Welt& w, int i) {
    if (!rittLaeuft(w)) return 0;
    return (rittHoch(w.ritt.reiter[i].h) + .62f * 1.3f * fRitt[i].hoch) * rittWuchs(w);
}
static void rittSchleim(const Welt& w, int i) {
    auto& r = w.ritt.reiter[i];
    auto& p = w.sp[i];
    const float da = rittWuchs(w), voll = std::min(1.f, r.ladung / 36.f);
    fRitt[i].takt(r.h.t >= 0         ? 1.2f
                  : r.ladung > 0     ? .95f - .33f * voll + .03f * sinf(w.takt * .9f) * voll
                  : r.wackelt > 0    ? .75f + .12f * sinf(w.takt * .7f)
                  : w.takt % 90 < 45 ? 1.03f
                                     : .97f,
                  rittHoch(r.h));
    if (da <= .02f) return;
    const float roll = r.wackelt > 0 ? .3f * sinf(w.takt * .45f) : 0;
    weich(T_SCHLEIM, p.pos, rittHoch(r.h), atan2f(p.blick.x, p.blick.z), 1.3f * da, fRitt[i].hoch, roll, SPF[i],
          .62f + .1f * voll);
}
static void rittKobold(const Welt& w, const RittKobold& k, int nr) {
    const float T = w.takt, dreh = atan2f(k.blick.x, k.blick.z);
    if (k.gefangen) {  // kullert um, setzt sich, taucht ab
        const float g = k.gefangen;
        if (g > 110) return;
        const float f = std::min(1.f, g / 32.f), weg = std::clamp((g - 88) / 22, 0.f, 1.f);
        auto& l = stelle(T_KOBOLD_FROH, k.pos, .22f + 5.f * f * (1 - f) + .1f * fabsf(sinf(g * .25f)) * (g > 32), dreh,
                         1.18f * (1 - weg));
        l.form[3] = 6.283f * f;
        if (g < 60) {  // die Fahne fliegt davon, nach Hause
            const float u = g / 60;
            stelle(T_FAHNE, k.pos + V2{0, -3.f * u}, .8f + 6 * u, T * .3f, .8f * (1 - u * u));
        }
        return;
    }
    const bool muede = k.rast > 0;
    const float hoch = rittHoch(k.h), y = hoch + (k.h.t < 0 && aufInsel(w, k.pos) ? .22f : .1f);
    auto& l = koboldLage(T_KOBOLD, k.pos, dreh, T * .3f + nr, k.h.t >= 0 ? 1.f : 0.f);
    l.ort[1] = y;
    if (muede)  // hängt durch und japst
        l.kipp = .34f + .07f * sinf(T * .3f), l.form[1] = .86f + .05f * sinf(T * .3f);
    else if (k.angst > 0)
        l.ort[1] += .5f * fabsf(sinf(k.angst * .5f)), l.form[1] = 1.12f;
    auto& f = fahneBild(k.pos - k.blick * .32f, y + .35f, dreh, .78f, T / 60.f);
    f.kipp = muede ? .35f : -.12f;
}
static void rittChef(const Welt& w) {
    auto& c = w.ritt.chef;
    if (!c.da) return;
    const float T = w.takt, rest = float(c.leben) / c.voll, dreh = atan2f(c.blick.x, c.blick.z),
                hoch = rittHoch(c.h) * 1.35f;
    const float s =
        c.leben > 0 ? 1.7f + 1.1f * rest : std::max(0.f, 1.7f * (1 - c.t / 26.f));  // jeder Treffer lässt Luft ab
    const bool holtAus = c.h.t < 0 && c.t > 0 && c.rast <= 0;
    fChef.takt(c.h.t >= 0 ? 1.16f : c.rast > 0 ? .74f + .05f * sinf(T * .14f) : holtAus ? .7f : 1, hoch);
    if (c.leben > 0)
        weich(T_SCHLEIM, c.pos, hoch, dreh, s, fChef.hoch, c.rast > 0 ? .06f * sinf(T * .1f) : 0,
              c.blitz ? WHITE : Color{186, 120, 236, 255}, c.blitz ? .7f * c.blitz / 16 : .42f);
    float y = hoch + .6f * s * fChef.hoch;
    V2 p = c.pos;
    float roll = c.rast > 0 ? .18f * sinf(T * .13f) : 0;
    if (c.leben <= 0) {  // im hohen Bogen davon, setzt sich auf und taucht ab
        if (c.t > 105) return;
        const float f = std::min(1.f, c.t / 70.f);
        p = p + V2{3, 0} * f, y = 1 + 14 * f * (1 - f), roll = f * 12.6f;
    }
    auto& l = koboldLage(c.leben > 0 ? T_KOBOLD : T_KOBOLD_FROH, p, dreh, T * .2f, 0,
                         1.35f * (c.leben > 0 ? 1 : std::clamp((105 - c.t) / 18.f, 0.f, 1.f)));
    l.ort[1] = y, l.form[3] = roll;
    if (c.rast > 0) l.kipp = .3f;
    if (c.leben > 0) {
        auto& f = fahneBild(p - c.blick * .45f, y + .4f, dreh, 1.25f, T / 60.f, roll);
        f.kipp = -.12f;
    }
}
static void rittTeich(const Welt& w) {  // der Teich gehört zum Level, auch wenn gerade niemand reitet
    const int k = rittPlatz(w);
    if (k < 0) return;
    const V2 m = w.plan.kampf[k].f.mitte();
    if (!imBlick(m, 52)) return;
    const float T = w.takt;
    stelle(T_SEE, m, 0, 0, 1);
    for (int i = 0; i < RITT_INSELN; i++) stelle(T_INSEL, m + RITT_INSEL[i], .02f, i * 1.3f, 1);
    static const V2 R[] = {{-6.6f, 1.6f}, {6.4f, -1.4f}, {13, -.4f},   {-13.4f, .2f},
                           {1.6f, -6.4f}, {-2.2f, 6.6f}, {7.8f, 6.6f}, {-7.6f, -7}};
    for (int i = 0; i < 8; i++)
        stelle(T_SEEROSE, m + R[i], .015f + .015f * sinf(T * .03f + i), i * 2.1f + .06f * sinf(T * .011f + i), 1.05f);
    if (w.kampfZahl > k)  // danach planschen sie vergnügt weiter
        for (int i = 0; i < 4; i++) {
            const float a = T * .006f + i * 1.57f, h = fmodf(T * .02f + i * .37f, 1.f);
            weich(T_SCHLEIM_FREI, m + V2{8 * cosf(a), 4.4f * sinf(a)}, 1.6f * std::max(0.f, h - .5f) * (1 - h) * 4, -a,
                  1.1f, h > .5f ? 1.12f : .9f);
        }
}
static void rittBild(const Welt& w) {
    rittTeich(w);
    if (!rittLaeuft(w)) return;
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv) rittSchleim(w, i);
    int nr = 0;
    for (auto& k : w.ritt.kobold) rittKobold(w, k, nr++);
    rittChef(w);
}
static void rittPlatsch(const Welt& w, V2 p, float gross) {
    if (aufInsel(w, p)) {
        ringsum(FA::Staub, p, .3f, int(5 * gross), .5f * gross, 20, {150, 206, 112, 255}, .07f, .03f);
        return;
    }
    plus(FA::Ring, p, .09f, 1.3f * gross, 24, {226, 246, 255, 255});
    ringsum(FA::Funke, p, .2f, int(6 * gross), .26f, 24, {150, 218, 246, 255}, .07f * gross, .1f + .02f * gross);
}
static void rittSpur(const Welt& w) {
    if (rittLaeuft(w)) {
        if (w.spiel.runde == 1 && w.spiel.t == 260)
            melden("Haltet A und lasst los: ein Riesenhüpfer!", {190, 255, 200, 255}, 240);
        if (w.takt % 14 == 0)
            for (auto& k : w.ritt.kobold)
                if (k.rast > 0 && !k.gefangen)
                    plus(FA::Funke, k.pos + V2{(zf() - .5f) * .8f, 0}, 1.5f, .2f, 22, {150, 214, 255, 255},
                         {(zf() - .5f) * .06f, .05f, 0});
        for (int i = 0; i < 4; i++)
            if (w.sp[i].aktiv && w.ritt.reiter[i].h.t >= 0 && w.ritt.reiter[i].gross && w.takt % 3 == 0)
                plus(FA::Funke, w.sp[i].pos, rittHoch(w.ritt.reiter[i].h) + .4f, .3f, 18, SPF[i]);
        return;
    }
    if (w.takt % 16 == 0 && rittPlatz(w) >= 0)  // wer zu Fuß durchs flache Wasser läuft, zieht Kreise
        for (auto& p : w.sp)
            if (p.aktiv && p.laeuft && imTeich(w, p.pos) && !aufInsel(w, p.pos))
                plus(FA::Ring, p.pos, .08f, 1.1f, 26, {226, 246, 255, 255});
}
static void rittBoden(const Welt& w) {
    if (!rittLaeuft(w)) return;
    const Color ROT{255, 96, 86, 255}, GOLD2{255, 220, 110, 255};
    auto& c = w.ritt.chef;
    for (int i = 0; i < 4; i++) {
        auto& r = w.ritt.reiter[i];
        if (!w.sp[i].aktiv) continue;
        const bool fliegt = r.h.t >= 0 && r.gross;
        if (r.ladung < 6 && !fliegt) continue;
        const V2 z = fliegt ? r.h.nach : w.rittZiel(i), v = z - w.sp[i].pos;
        const float weit = laenge(v), lauf = fmodf(w.takt * .03f, 1.f);
        bool gut = c.da && c.rast > 0 && laenge(c.pos - z) < 3.4f;
        for (auto& k : w.ritt.kobold) gut |= k.h.t < 0 && k.rast > 0 && !k.gefangen && laenge(k.pos - z) < 2.3f;
        const Color f = gut ? GOLD2 : WHITE;  // rot wäre auch die Farbe des ersten Spielers, und Rot heißt: weg da!
        if (!fliegt)
            for (float s = 1.2f + lauf * .7f; s < weit - 1.9f; s += .7f)
                kreis(w.sp[i].pos + v * (s / weit), .33f, .11f, mitA(f, .9f), .06f, 1);
        kreis(z, .36f, 2.3f, f, gut ? .2f : .13f, gut ? .34f : .18f);
        kreis(z, .365f, .7f, SPF[i], .16f, .5f);  // in der Mitte steht, wem er gehört
    }
    for (auto& k : w.ritt.kobold)  // müde: jetzt!
        if (k.rast > 0 && !k.gefangen && k.h.t < 0)
            kreis(k.pos, .37f, 1.15f + .12f * sinf(w.takt * .2f), GOLD2, .14f, .3f);
    if (!c.da || c.leben <= 0) return;
    if (c.rast > 0)
        kreis(c.pos, .37f, 2.7f + .15f * sinf(w.takt * .2f), GOLD2, .18f, .28f);
    else if (c.t > 0 || c.h.t >= 0) {
        const float f = c.h.t >= 0 ? .5f + .5f * c.h.t / c.h.dauer : .5f * std::min(1.f, c.t / 40.f);
        kreis(c.ziel, .36f, RITT_BUMS, ROT, .17f, .16f);
        kreis(c.ziel, .365f, RITT_BUMS * f, ROT, .05f, .34f);
    }
    if (c.h.t >= 0) kreis(c.pos, .33f, 1.3f, {40, 30, 62, 130}, .3f, .5f);
}
static void rittZeichen(const Welt& w) {
    if (!rittLaeuft(w) || w.wellenPause > 0 || w.ritt.ende) return;
    for (auto& k : w.ritt.kobold)  // hat jemanden kommen sehen
        if (k.angst > 0 && !k.gefangen) {
            const Vector2 m = bildOrt({k.pos.x, 2.5f, k.pos.z}, kam);
            viewText("!", m.x, m.y - 26, 44, {255, 226, 120, 255}, 1);
        }
    auto& c = w.ritt.chef;
    if (c.da && c.leben > 0 && c.rast > 40 && !w.ritt.geschafft) {
        const Vector2 m = bildOrt({c.pos.x, 5.f, c.pos.z}, kam);
        viewText("Jetzt drauf!", m.x, std::max(96.f, m.y - 20) + 4 * sinf(w.takt * .2f), 34, {255, 226, 120, 255}, 1);
    }
}
static void rittZeile(const Welt& w) {
    auto& r = w.ritt;
    viewText(r.chef.da ? TextFormat(r.chef.leben ? "Der Hauptmann!  Noch %d" : "Alle Fahnen sind da!", r.chef.leben)
             : w.spiel.runde == 0 ? "Schleimritt!"
                                  : TextFormat("Fangt die Fahnendiebe!  %d von %d", r.geholt, r.soll),
             640, 8, 30, WHITE, 1);
    if (r.frist <= 0 || r.zeit <= 0 || r.geschafft) return;
    const float v = float(r.frist) / r.zeit, X = 1000, B = 150, Y = 84;  // so viel Zeit bleibt
    const bool knapp = r.frist < 600;
    DrawRectangleRounded({X - 40, Y - 16, B + 54, 32}, 1, 10, {40, 30, 62, 190});
    DrawCircleV({X - 22, Y}, 11, WHITE), DrawCircleV({X - 22, Y}, 8, {92, 76, 122, 255});
    DrawLineEx({X - 22, Y}, {X - 22, Y - 6}, 2.5f, WHITE), DrawLineEx({X - 22, Y}, {X - 17, Y + 2}, 2.5f, WHITE);
    DrawRectangleRounded({X, Y - 6, B, 12}, 1, 8, {92, 76, 122, 255});
    if (v > .03f)
        DrawRectangleRounded({X, Y - 6, B * v, 12}, 1, 8,
                             knapp && w.takt / 12 % 2 ? Color{255, 110, 96, 255} : Color{140, 224, 255, 255});
}
static bool rittEreignis(const Welt& w, const Ereignis& e) {
    if (w.kampf < 0 || w.plan.kampf[w.kampf].spiel != SA::Ritt) return false;
    const V2 o = e.pos;
    const Color GELB{255, 226, 120, 255}, ROSA{255, 160, 190, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::SpielRunde:
            if (e.wert > 1)
                melden(e.wert < 3 ? "Da kommen noch mehr!" : "Der Hauptmann! Springt auf ihn, wenn er müde ist", GELB,
                       220);
            return true;
        case EA::RittHops:
            rittPlatsch(w, o, e.wert < -1 ? 2.f : e.nach.x > 0 ? 1.4f : .7f);
            if (e.nach.x > 1) sagt("Huiiiii!", o, GELB);
            return true;
        case EA::RittLandet:
            rittPlatsch(w, o, e.nach.x > 0 ? 1.8f : .9f);
            if (e.nach.x > 0) wackel = std::max(wackel, .3f);
            return true;
        case EA::RittFang:
            plus(FA::Funke, o, 1, 2.8f, 12, WHITE);
            ringsum(FA::Stern, o, 1, 9, .4f, 36, WHITE, .09f, .12f);
            rittPlatsch(w, o, 1.6f);
            sagt("Erwischt!", o, SPF[std::clamp(int(e.wert), 0, 3)]);
            return true;
        case EA::RittFeder:
            plus(FA::Ring, o, .5f, 2.4f, 18, GELB);
            ringsum(FA::Stern, o, 1.2f, 6, .34f, 28, WHITE, .07f, .1f);
            sagt("Boing!", o, GELB);
            return true;
        case EA::RittMuede:
            sagt(e.wert > 0 ? "Uff!" : "Puh!", o + V2{0, -.6f}, {190, 226, 255, 255});
            return true;
        case EA::RittBums:
            wackel = std::max(wackel, .9f);
            plus(FA::Ring, o, .34f, e.wert * 1.9f, 22, {255, 200, 190, 255});
            plus(FA::Ring, o, .34f, e.wert * 1.3f, 30, WHITE);
            rittPlatsch(w, o, 3);
            return true;
        case EA::RittChef:
            if (e.wert < 0) {
                plus(FA::Ring, o, 1.2f, 2, 16, WHITE);
                sagt("Boing!", o, WHITE);
                return true;
            }
            wackel = std::max(wackel, .7f);
            plus(FA::Funke, o, 1.4f, 4.4f, 14, WHITE);
            ringsum(FA::Funke, o, 1.2f, 14, .5f, 36, {206, 160, 246, 255}, .14f, .14f);
            sagt(e.wert > 0 ? "Pffffff!" : "Volltreffer!", o, GELB);
            return true;
        case EA::RittUmgeworfen:
            ringsum(FA::Stern, o, 1.4f, 5, .34f, 34, WHITE, .06f, .08f);
            sagt("Uiuiui!", o, ROSA);
            return true;
        case EA::RittGeschafft:
            melden(e.wert < 3 ? "Alle erwischt!" : "Alle Fahnen sind wieder da!", GELB, 130);
            return true;
        case EA::RittAus:
            melden(e.wert < 3 ? "Sie sind entwischt! Gleich noch einmal"
                              : "Der Hauptmann ist entwischt! Gleich noch einmal",
                   {214, 200, 236, 255}, 150);
            return true;
        default:
            return false;
    }
}
