// Omas Karren ohne Bremse: Fahrt, Hindernisse, Anzeige. Wird nur von view.cpp eingebunden.
static const float FAHRT_GROSS = 1.5f;
static float fahrtDeck(const Welt& w) {  // so hoch stehen die Helden
    if (w.spiel.art != SA::Talfahrt || w.gewonnen) return 0;
    const float auf = w.spiel.t > 0 ? 1.f : std::clamp((80 - w.wellenPause) / 30.f, 0.f, 1.f);
    return w.fahrtHoehe() + (.68f * FAHRT_GROSS + .03f * fabsf(sinf(w.karren.strecke * 3))) * auf * (2 - auf);
}
static float laengs(V2 a, V2 b) { return a.x * b.x + a.z * b.z; }
static float fahrtNick(const Welt& w) {  // Nase hoch (positiv) oder runter
    auto& r = w.fahrt;
    if (w.spiel.art != SA::Talfahrt || w.kampf < 0) return 0;
    if (r.hops >= 0) return (r.flug ? .4f : .28f) * cosf(PI * float(r.hops) / float(w.fahrtDauer()));
    const float h = w.fahrtHoehe();
    return h > 0 ? .4f * sqrtf(h / FAHRT_KANTE) : 0;
}
static void fahrtBild(const Welt& w) {
    auto& k = w.karren;
    auto& r = w.fahrt;
    const float T = w.takt, hoch = w.fahrtHoehe(), kippt = r.umgekippt ? std::min(1.f, r.umgekippt / 14.f) : 0;
    const float puff = w.spiel.t > 0 || w.wellenPause <= 0 ? 1 : std::clamp((80 - w.wellenPause) / 16.f, 0.f, 1.f);
    const float ruck = hoch + .05f * fabsf(sinf(k.strecke * 3)) * (r.tempo > 1);
    float lenk = 0;
    for (float l : r.lehnt) lenk += l * .06f;
    const float wild = r.wackelt > 0 ? .22f * sinf(r.wackelt * .5f) * r.wackelt / 80.f : 0;
    const size_t nr0 = lagen.size();
    karrenBild(k.pos, k.blick, k.strecke, std::max(0, k.kuchen - int(kuchenFlug.size())), ruck,
               1.12f + (FAHRT_GROSS - 1.12f) * puff, k.rad);
    const float nick = fahrtNick(w);
    const bool radAb = k.rad > 0;
    for (size_t n = nr0; n < lagen.size(); n++)  // Räder und Kuchen kippen mit
        lagen[n].ort[1] += sinf(nick) * laengs(V2{lagen[n].ort[0], lagen[n].ort[2]} - k.pos, k.blick);
    lagen[nr0].kipp = -nick;
    lagen[nr0].form[3] = -lenk + wild + .7f * kippt - (k.rad == 1 ? .15f + .05f * sinf(k.strecke * 1.7f) : 0);
    if (radAb) {  // das vordere Rad macht sich selbständig
        const float x3 = w.plan.kampf[w.kampf].f.a.x + 6 + float(w.teile() - 1) * FAHRT_RUNDE, d = k.pos.x - x3;
        if (d < 34)
            stelle(T_RAD, {x3 + d * 1.45f, k.pos.z + 1.6f + d * .1f},
                   .8f + 1.3f * fabsf(cosf(d * .3f)) / (1 + d * .06f), PI / 2 - .1f, FAHRT_GROSS, d * 1.6f);
    }
    // Oma Hild hält sich hinten fest und flattert im Wind
    const V2 o = k.pos - k.blick * (2.8f + .4f * std::min(1.f, r.tempo / 8));
    const float wind = std::min(1.f, r.tempo / 7);
    auto& a = stelle(T_OMA, o, .6f * wind + std::max(0.f, ruck - 2.8f * sinf(nick)) + .12f * wind * sinf(T * .4f),
                     atan2f(k.blick.x, k.blick.z), 1.04f, .95f * wind + .1f * sinf(T * .55f) * wind);
    a.form[3] = .16f * wind * sinf(T * .33f) + .4f * kippt;
    for (auto& f : kuchenFlug) {
        const float t = f.t / 34;
        stelle(T_KUCHEN, f.von + (k.pos - f.von) * t, .7f + 9.f * t * (1 - t), f.t * .3f, .9f);
    }
    if (const auto& f = w.plan.kampf[w.kampf].f; imBlick({f.b.x - 34, f.mitte().z}, 40))
        stelle(T_RAMPE, {f.b.x - 35 - FAHRT_RAMPE / 2, f.mitte().z}, 0, PI / 2, 1.55f);
    int nr = 0;
    for (auto& h : r.strecke) {
        nr++;
        if (h.weg || h.pos.x > k.pos.x + 34) continue;
        // Was näher kommt, wächst am Bildrand aus dem Boden
        const float da = std::clamp((k.pos.x + 34 - h.pos.x) / 6, .05f, 1.f);
        switch (h.art) {
            case FD::Fels:
                stelle(T_FELS, h.pos, 0, nr * 1.7f, 1.12f * da);
                break;
            case FD::Stamm:
                stelle(T_STAMMQUER, h.pos, 0, PI / 2, 1.f * da);
                break;
            case FD::Stern:
                stelle(w.wertung.an ? T_STAUBKRISTALL : T_STERNGROSS, h.pos, .85f + .14f * sinf(T * .09f + nr), .5f * sinf(T * .05f + nr), (w.wertung.an ? 1.6f : 1.05f) * da, 0,
                       w.wertung.an ? Color{206, 140, 255, 255} : Color{255, 240, 170, 255}, w.wertung.an ? .45f : .18f);
                break;
            case FD::Schleim: {
                const float f = .5f + .5f * sinf(T * .16f + nr);
                weich(T_SCHLEIM, h.pos, .25f * f, -PI / 2 + .6f, 1.1f * da, .9f + .2f * f, 0, WHITE, 0);
                break;
            }
            case FD::Kuchen: {
                const float f = std::clamp((h.t + 80) / 80.f, 0.f, 1.f);
                const V2 p = h.von + (h.pos - h.von) * f;
                stelle(T_KUCHEN, p, .15f + 1.2f * (1 - f) + 15.f * f * (1 - f), T * .12f, 1.25f,
                       f < 1 ? .3f * sinf(T * .2f) : 0);
                break;
            }
        }
    }
}
static void fahrtSpur(const Welt& w) {
    if (w.spiel.art != SA::Talfahrt || w.wellenPause > 0) return;
    auto& k = w.karren;
    auto& r = w.fahrt;
    if (r.hops < 0 && r.tempo > 3 && w.takt % 3 == 0)
        for (float s : {-1.3f, 1.3f})
            plus(FA::Staub, k.pos - k.blick * 1.2f + V2{-k.blick.z, k.blick.x} * s, .2f, .7f + .5f * zf(), 26,
                 {226, 214, 178, 255}, {0, .012f, 0}, zf() * 360);
    if (r.tempo > 5 && w.takt % 4 == 0)  // Fahrtwind
        plus(FA::Funke, k.pos + V2{12 + 8 * zf(), (zf() - .5f) * 12}, 1.5f + 2 * zf(), .22f, 34, {255, 255, 255, 200},
             {-.22f, 0, 0});
    if (r.schwung > .6f && w.takt % 2 == 0)
        plus(FA::Stern, k.pos - k.blick * 1.6f + V2{0, (zf() - .5f) * 2}, .8f, .4f, 24, WHITE, {-.05f, .02f, 0});
    if (r.wackelt == 79) wackel = std::max(wackel, .9f);
}
static void fahrtBoden(const Welt& w) {
    if (w.spiel.art != SA::Talfahrt) return;
    for (auto& h : w.fahrt.strecke)
        if (!h.weg && h.art == FD::Kuchen) {  // hier landet der Kuchen
            const float f = std::clamp((h.t + 80) / 80.f, 0.f, 1.f), p = .5f + .5f * sinf(w.takt * .3f);
            kreis(h.pos, .055f, 1.5f, {255, 150, 180, 255}, .16f, .2f + .15f * p);
            kreis(h.pos, .06f, 1.5f + 2.6f * (1 - f), mitA({255, 214, 224, 255}, .4f + .6f * f), .1f, 0);
        }
    if (w.fahrt.hops >= 0 && w.fahrtHoehe() > .1f) kreis(w.karren.pos, .05f, 1.5f, {40, 30, 62, 120}, .4f, .45f);
}
static void fahrtZeichen(const Welt& w) {  // am Anfang: wohin der Stick lenkt
    auto& r = w.fahrt;
    if (w.spiel.art != SA::Talfahrt || w.wellenPause > 0 || r.hops >= 0 || r.umgekippt || r.aus) return;
    int art = 0;
    for (int i = 3; i >= 0; i--)
        if (w.sp[i].aktiv && viewArt[i]) art = viewArt[i];
    if (!art) return;
    if (w.fahrtStamm()) return;
    if (w.spiel.runde > 1 || w.spiel.t > 330) return;
    for (float s : {-1.f, 1.f}) {  // am Anfang zeigen zwei Pfeile, wohin der Stick lenkt
        const float h = 3 * sinf(w.takt * .15f);
        Vector2 m = bildOrt({w.karren.pos.x, .6f, w.karren.pos.z + 3.1f * s}, kam);
        m.y += s * h;
        for (float g : {20.f, 14.f}) {
            const Vector2 a{m.x, m.y + s * g}, b{m.x - g, m.y - s * g * .5f}, c{m.x + g, m.y - s * g * .5f};
            DrawTriangle(a, s > 0 ? c : b, s > 0 ? b : c, g > 15 ? Color{40, 30, 62, 220} : Color{255, 226, 120, 255});
        }
    }
}
static void fahrtZeile(const Welt& w) {  // wie weit es noch bis unten ist
    const auto& f = w.plan.kampf[w.kampf].f;
    const float v = std::clamp((w.karren.pos.x - f.a.x - 6) / (float(w.teile()) * FAHRT_RUNDE), 0.f, 1.f), X = 440, B = 400, Y = 26;
    DrawRectangleRounded({X - 14, Y - 12, B + 28, 24}, 1, 10, {40, 30, 62, 190});
    DrawRectangleRounded({X, Y - 5, B, 10}, 1, 8, {92, 76, 122, 255});
    if (v > .02f) DrawRectangleRounded({X, Y - 5, B * v, 10}, 1, 8, {255, 206, 72, 255});
    for (int k = 1; k < w.teile(); k++)
        DrawCircleV({X + B * float(k) / float(w.teile()), Y}, 6, v * float(w.teile()) >= float(k) ? Color{255, 238, 170, 255} : Color{130, 114, 160, 255});
    DrawTexturePro(tWelt, wfeld(13), {X + B * v - 20, Y - 22, 40, 40}, {}, 0, WHITE);
}
static bool fahrtEreignis(const Welt& w, const Ereignis& e) {
    if (w.kampf < 0 || w.plan.kampf[w.kampf].spiel != SA::Talfahrt) return false;
    const V2 o = e.pos;
    const Color GELB{255, 226, 120, 255}, ROSA{255, 160, 190, 255}, GRUEN{160, 240, 140, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    const V2 mit = w.karren.pos + V2{2.5f, 0};
    switch (e.art) {
        case EA::SpielRunde:
            if (e.wert > 1) melden(int(e.wert) < w.teile() ? int(e.wert) % 2 ? "Immer weiter bergab!" : "Es wird noch steiler!" : (w.spielerzahl() > 1 ? "Ein Rad ist ab! Er zieht nach unten: Lenkt nach oben!" : "Ein Rad ist ab! Er zieht nach unten: Lenk nach oben!"), GELB, 170);
            if (int(e.wert) == w.teile()) ringsum(FA::Funke, w.karren.pos, .6f, 12, .5f, 34, {190, 134, 84, 255}, .12f, .14f);
            return true;
        case EA::KarrenHuepft:
            ringsum(FA::Staub, o, .2f, e.wert < 0 ? 16 : 8, .9f, 26, {226, 214, 178, 255}, .1f, .02f);
            if (e.wert < 0) sagt("Huiiiiii!", mit, GELB);
            if (e.nach.x > 0) plus(FA::Ring, o, w.fahrtHoehe(), 2.4f, 18, WHITE);
            return true;
        case EA::KarrenKuchenrad:
            melden("Oma steckt einen Kuchen an: Der rollt auch!", GELB, 170);
            ringsum(FA::Stern, o, 1.2f, 12, .45f, 40, WHITE, .1f, .1f), plus(FA::Ring, o, .3f, 3.f, 24, ROSA);
            return true;
        case EA::KarrenJubelt:  // wer mitjubelt, streut Sterne
            ringsum(FA::Stern, o, w.fahrtHoehe() + 1.6f, 6, .4f, 34, WHITE, .07f, .1f);
            if (worte.empty() || worte.back().zeit > 16) sagt(int(e.wert) % 2 ? "Jippie!" : "Juhu!", o + V2{0, -1.2f}, SPF[size_t(e.wert)]);
            return true;
        case EA::KarrenLandet:
            wackel = std::max(wackel, e.wert > 0 ? 1.f : .25f);
            ringsum(FA::Staub, o, .2f, e.wert > 0 ? 18 : 8, e.wert > 0 ? 1.2f : .7f, 30, {226, 214, 178, 255}, .12f,
                    .03f);
            if (e.wert > 0) {
                plus(FA::Ring, o, .07f, 4.f, 26, GELB);
                ringsum(FA::Stern, o, 1.f, 14, .5f, 44, WHITE, .11f, .12f);
                sagt("Gelandet!", mit, GELB);
            }
            return true;
        case EA::KarrenRumst:
            plus(FA::Funke, o, 1.2f, 4.f, 13, WHITE);
            ringsum(FA::Staub, o, .8f, 14, 1.f, 34, {214, 206, 226, 255}, .12f, .06f);
            ringsum(FA::Funke, o, 1.f, 10, .4f, 32, {170, 164, 192, 255}, .13f, .14f);
            sagt(e.wert > 0 ? "Fangt den Kuchen!" : "Rums!", mit, ROSA);
            return true;
        case EA::KarrenKratzt:
            ringsum(FA::Staub, o, .4f, 5, .5f, 18, {130, 196, 110, 255}, .07f, .04f);
            return true;
        case EA::KarrenKippt:
            wackel = std::max(wackel, 1.f);
            ringsum(FA::Staub, o, .6f, 20, 1.4f, 50, {226, 214, 178, 255}, .13f, .04f);
            ringsum(FA::Stern, o, 1.6f, 8, .5f, 60, WHITE, .06f, .08f);
            sagt("Uff!", o, WHITE);
            return true;
        case EA::KarrenPlatsch:
            plus(FA::Ring, o, .1f, 2.2f, 18, GRUEN);
            ringsum(FA::Funke, o, .6f, 10, .5f, 28, GRUEN, .13f, .13f);
            std::erase_if(worte, [](auto& q) { return !strcmp(q.t, "Platsch!") || !strcmp(q.t, "Blubb!") || !strcmp(q.t, "Juhu!"); });
            sagt(e.wert < 1 ? "Platsch!" : e.wert < 2 ? "Blubb!" : "Juhu!", o, GRUEN);
            return true;
        case EA::SternDa:
            plus(FA::Funke, o, 1.f, 1.6f, 9, WHITE);
            ringsum(FA::Stern, o, 1.f, 4, .34f, 24, WHITE, .06f, .08f);
            return true;
        case EA::KuchenFang:
            return true;
        case EA::KuchenWeg:
            ringsum(FA::Funke, o, .3f, 8, .4f, 26, ROSA, .08f, .08f);
            sagt("Oh nein, der Kuchen!", w.karren.pos, {214, 200, 236, 255});
            return true;
        default:
            return false;
    }
}
