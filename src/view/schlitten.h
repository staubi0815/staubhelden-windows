// Schlittenfahrt: Runa auf dem Schild, Pimm auf dem Zauberbuch, Finn auf Omas Backblech, Tamo im Baumstamm.
// Dahinter die Riesenkugel. Wird nur von view.cpp eingebunden.
static bool schlLaeuft(const Welt& w) { return w.spiel.art == SA::Schlitten && !w.gewonnen && w.kampf >= 0; }
static float schlDa(const Welt& w) {  // so weit sind die Schlitten schon aufgetaucht
    return w.spiel.t > 0 || w.wellenPause <= 0 ? 1 : std::clamp((90 - w.wellenPause) / 30.f, 0.f, 1.f);
}
static float schlNick(const Rodler& r) {
    if (r.hops < 0) return 0;
    return -(r.luft > SCHL_HOPS ? .55f : .34f) * cosf(PI * r.hops / r.luft);
}
// Wo und wie hoch der Held sitzt. Falsch: gerade unter der Kugel, dann zeichnet ihn niemand
static bool schlSitzt(const Welt& w, int i, V2& wo, float& y) {
    if (!schlLaeuft(w)) return true;
    auto& s = w.schlitten;
    auto& r = s.r[i];
    if (r.kugel > 0 && !s.geplatzt) {
        const float R = s.kugelR(w.spiel.runde), a = s.dreht + r.klebt, h = cosf(a);
        wo = {s.kugelX(w.spiel.runde) + R * .96f * sinf(a), w.feldMitte().z + (i - 1.5f) * 1.1f};
        y = R + R * .96f * h - .2f;
        return h > -.25f;
    }
    if (w.spiel.t > 0) y += r.hoehe() + .34f;
    return true;
}
static void schlBild(const Welt& w) {
    int platz = -1;
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].spiel == SA::Schlitten) platz = int(k);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[platz].f;
    if (!imBlick(f.mitte(), f.halb().x + 40)) return;
    const float T = w.takt, mitte = f.mitte().z, ziel = f.b.x - 30;
    for (float s : {-1.f, 1.f}) {  // hier bleibt die Kugel hängen, die Helden sausen hindurch
        if (!imBlick({ziel, mitte}, 40)) break;
        stelle(T_FELS, {ziel, mitte + s * 5.6f}, 0, s, 2.f);
        auto& e = stelle(T_EISFELS, {ziel - .4f, mitte + s * 4.1f}, 0, s * 2, 1.35f);
        e.form[1] = 1.2f;
    }
    auto& s = w.schlitten;
    if (!schlLaeuft(w)) {
        const bool vorher = w.kampfZahl <= platz;  // erst stehen sie bereit, danach unten im Ziel
        for (int i = 0; i < 4; i++)
            if (w.sp[i].aktiv)
                stelle(T_SCHLITTEN_RUNA + int(w.sp[i].held),
                       {vorher ? f.a.x + SCHL_AB + 1.6f - i * 1.5f : f.b.x - 6.f - i, mitte - 3.9f + i * 2.6f}, .02f,
                       PI / 2 + (vorher ? .1f * (i % 2) : .4f * (i - 1)), 1.3f);
        return;
    }
    const int runde = std::max(1, w.spiel.runde);
    const float da = schlDa(w);
    for (int i = 0; i < 4; i++) {
        if (!w.sp[i].aktiv) continue;
        auto& r = s.r[i];
        const int was = T_SCHLITTEN_RUNA + int(w.sp[i].held);
        if (r.kugel > 0 && !s.geplatzt) {  // der Schlitten klebt daneben
            const float R = s.kugelR(runde), a = s.dreht + r.klebt + .5f;
            if (cosf(a) > -.3f)
                stelle(was, {s.kugelX(runde) + R * sinf(a), mitte + (i - 1.5f) * 1.1f + .5f}, R + R * cosf(a) - .1f,
                       PI / 2, 1.2f, a);
            continue;
        }
        const float wild = r.wackelt > 0 ? sinf(r.wackelt * .45f) * r.wackelt / 80.f : 0;
        const float um = r.wackelt > 30 ? float(80 - r.wackelt) / 50 : 0;  // nach einem Rums kreiselt er einmal ganz herum
        const float dreh = atan2f(std::max(6.f, s.tempo), r.v.z) + (w.spiel.t > 0 ? (um > 0 ? 2 * PI * um * (2 - um) : 1.2f * wild) : 0);
        auto& l = stelle(was, r.pos, .02f + r.hoehe(), dreh, 1.3f * da, schlNick(r));
        l.form[3] = .2f * std::clamp(r.v.z / 8, -1.f, 1.f) + .25f * wild;
    }
    if (!s.geplatzt && (w.spiel.t > 0 || w.wellenPause < 80)) {
        const float R = s.kugelR(runde), faellt = w.spiel.t > 0 ? 0 : std::max(0.f, w.wellenPause - 30.f) * .35f;
        stelle(T_RIESENKUGEL, {s.kugelX(runde), mitte}, R + faellt, PI / 2, R, s.dreht);
    }
    int nr = 0;
    for (auto& d : s.strecke) {
        nr++;
        if (d.weg || d.pos.x > s.x + 34 || d.pos.x < s.x - 26) continue;
        const float auf = std::clamp((s.x + 34 - d.pos.x) / 6, .05f, 1.f);
        switch (d.art) {
            case SD::Fels:
                if (nr % 4 == 0)
                    stelle(T_SCHNEEMANN, d.pos, 0, -PI / 3, 1.35f * auf);
                else
                    stelle(T_EISFELS, d.pos, 0, nr * 1.7f, 1.05f * auf);
                break;
            case SD::Stamm:
                stelle(T_STAMMQUER, d.pos, 0, PI / 2, 1.f * auf).form[0] = 1.18f;
                break;
            case SD::Robbe: {
                auto& l = stelle(T_ROBBE, d.pos, 0, d.v > 0 ? 0 : PI, 1.35f * auf);
                l.form[3] = .1f * sinf(T * .4f + nr), l.form[2] = 1.1f;
                break;
            }
            case SD::Stern:
                stelle(w.wertung.an ? T_STAUBKRISTALL : T_STERNGROSS, d.pos, .7f + .14f * sinf(T * .09f + nr), .5f * sinf(T * .05f + nr), (w.wertung.an ? 1.6f : 1.f) * auf, 0,
                       w.wertung.an ? Color{206, 140, 255, 255} : Color{255, 240, 170, 255}, w.wertung.an ? .45f : .18f);
                break;
            case SD::Schanze:
                stelle(T_SCHANZE, d.pos, 0, PI / 2, 1.f * auf);
                break;
        }
    }
    for (auto& t : s.tore) {
        if (t.x > s.x + 34 || t.x < s.x - 24) continue;
        const float auf = std::clamp((s.x + 34 - t.x) / 6, .05f, 1.f),
                    huepf = t.stand && t.stand < 3 && t.t < 30 ? .5f * sinf(PI * t.t / 30.f) : 0;
        for (float q : {-1.f, 1.f}) {
            const V2 o{t.x, t.z + q * t.halb};
            const Color c = t.stand == 3 ? Color{120, 120, 150, 255} : Color{255, 226, 120, 255};
            stelle(T_TORSTANGE, o, huepf, 0, 1.12f * auf, 0, c, t.stand == 3 ? .55f : t.stand ? .4f : 0);
            auto& l = stelle(T_FAHNE, o + V2{0, -q * .1f}, huepf + .9f * auf, PI / 2 + .3f * sinf(T * .15f + t.x),
                             .62f * auf);
            if (t.stand == 3) l.ton[0] = l.ton[1] = l.ton[2] = .5f, l.ton[3] = .5f;
        }
    }
}
static void schlBoden(const Welt& w) {
    if (!schlLaeuft(w) || w.spiel.t <= 0) return;
    auto& s = w.schlitten;
    const int runde = std::max(1, w.spiel.runde);
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv && !s.r[i].kugel) {
            const float h = s.r[i].hoehe();
            kreis(s.r[i].pos, .05f, 1.15f, h > .2f ? Color{40, 30, 62, 130} : mitA(SPF[i], .9f), .1f,
                  h > .2f ? .4f : .1f);
        }
    for (auto& t : s.tore)  // zwischen den Fahnen liegt ein goldener Streifen
        if (!t.stand && t.x < s.x + 32 && t.x > s.x - 4) {
            const float p = .5f + .5f * sinf(w.takt * .2f);
            viereck({t.x - .28f, t.z - t.halb}, {t.x - .28f, t.z + t.halb}, {t.x + .28f, t.z + t.halb},
                    {t.x + .28f, t.z - t.halb}, .05f, {255, 214, 90, (unsigned char)(110 + 70 * p)});
        }
    if (!s.geplatzt && s.abstand < 6.5f) {  // sie ist ganz nah
        const float p = .5f + .5f * sinf(w.takt * .35f), x = s.kugelX(runde), R = s.kugelR(runde);
        kreis({x, w.feldMitte().z}, .06f, R * 1.25f, {255, 96, 86, (unsigned char)(120 + 100 * p)}, .12f, .18f);
    }
}
static void schlSpur(const Welt& w) {
    if (!schlLaeuft(w) || w.spiel.t <= 0) return;
    auto& s = w.schlitten;
    const int runde = std::max(1, w.spiel.runde);
    for (int i = 0; i < 4; i++) {
        auto& r = s.r[i];
        if (!w.sp[i].aktiv || r.kugel || r.hops >= 0 || s.tempo < 3 || w.takt % 3 != i % 3) continue;
        const float q = std::fabs(r.v.z) > 3 ? 1.f : .6f;  // in der Kurve stiebt es
        plus(FA::Staub, r.pos + V2{-1.1f, (zf() - .5f) * .9f}, .15f, q * (.6f + .4f * zf()), 26, SCHNEEWEISS,
             {-.02f, .018f, -r.v.z * .004f}, zf() * 360);
    }
    if (!s.geplatzt && s.tempo > 2) {
        const float R = s.kugelR(runde), x = s.kugelX(runde);
        if (w.takt % 2 == 0)
            plus(FA::Staub, {x + R * .7f, w.feldMitte().z + (zf() - .5f) * 2.4f * R}, .2f, 1.1f + .6f * zf(), 24,
                 SCHNEEWEISS, {.05f, .035f, 0}, zf() * 360);
        if (s.abstand < 9) wackel = std::max(wackel, .05f + .016f * (9 - s.abstand));
    }
    for (int i = 0; i < 4; i++)  // R gehalten: Striche hinter dem Schlitten
        if (auto& r = s.r[i]; w.sp[i].aktiv && r.rast && !r.kugel)
            for (float q : {-.7f, .7f}) plus(FA::Funke, r.pos + V2{-1.3f - zf(), q}, .4f + .5f * zf(), .42f, 16, i % 2 ? WHITE : GOLDGELB, {-.2f, 0, 0});
    if (s.tempo > 6 && w.takt % 4 == 0)  // Fahrtwind
        plus(FA::Funke, {s.x + 10 + 9 * zf(), w.feldMitte().z + (zf() - .5f) * 13}, 1.f + 2 * zf(), .2f, 30,
             {255, 255, 255, 210}, {-.24f, -.01f, 0});
    for (auto& r : s.r)
        if (r.wackelt == 79) wackel = std::max(wackel, .5f);
}
static void schlZeichen(const Welt& w) {
    if (!schlLaeuft(w) || w.wellenPause > 0 || w.spiel.t <= 0) return;
    auto& s = w.schlitten;
    const int runde = std::max(1, w.spiel.runde);
    const bool eng = w.spielerzahl() > 2;  // zu viert stehen große Tasten im Weg: jeder bekommt eine kleine in seiner Farbe
    auto klein = [&](Vector2 m, int i, int welche, const char* text) {
        m = {std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 34, 150.f, 540.f)};
        DrawCircleV(m, 24, {40, 30, 62, 235});
        DrawRing(m, 21, 26, 0, 360, 32, SPF[i]);
        if (viewArt[i] == 2) punkte(m.x, m.y, welche == 4 ? 1 : 2, WHITE, .8f);
        else viewText(welche == 4 ? "R" : "B", m.x, m.y - 16, 32, WHITE, 1);
        viewText(text, m.x, m.y - 60, 30, {190, 255, 200, 255}, 1);
    };
    std::array<Vector2, 4> ring{};  // Fahren zwei nebeneinander, rücken ihre Tasten auseinander, und nur bei einer steht der Text
    int ringe = 0;
    auto frei = [&](Vector2 m) {
        for (int runden = 0; runden < 4; runden++)
            for (int k = 0; k < ringe; k++)
                if (fabsf(ring[size_t(k)].x - m.x) < 110 && fabsf(ring[size_t(k)].y - m.y) < 80) m.x = ring[size_t(k)].x + (ring[size_t(k)].x > 1000 ? -112.f : 112.f);
        return ring[size_t(ringe++)] = m;
    };
    for (int i = 0; i < 4; i++) {
        auto& r = s.r[i];
        if (!w.sp[i].aktiv || !viewArt[i] || r.kugel || s.aus) continue;
        {  // der Schwung für R: ein kleiner Balken am Schlitten. Beim ersten Mal steht die Taste dabei
            const Vector2 u = bildOrt({r.pos.x - .4f, 0, r.pos.z + 1.7f}, kam);
            const float B = 74, x = u.x - B / 2, y = u.y;
            DrawRectangleRounded({x - 4, y - 4, B + 8, 18}, 1, 8, {40, 30, 62, 220});
            if (r.schwung > .08f) DrawRectangleRounded({x, y, B * r.schwung, 10}, 1, 8, r.leer ? Color{150, 140, 170, 255} : r.rast ? WHITE : GOLDGELB);
            static int gelernt[4];
            if (w.spiel.t < 5) gelernt[i] = 0;
            if (r.rast) gelernt[i]++;
            if (runde == 1 && w.spiel.t > 150 && gelernt[i] < 40 && r.schwung > .5f && r.hops < 0 && w.schlStamm(i) <= 0 && r.wackelt <= 0) {
                const Vector2 m = bildOrt({r.pos.x + 1, 3.2f, r.pos.z}, kam);
                const bool erster = !ringe;
                if (eng) {
                    klein(m, i, 4, erster ? "halten: schneller!" : ""), ringe++;
                    continue;
                }
                tastenRing(frei({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y, 150.f, 540.f)}), 0, viewArt[i] == 2, erster ? "halten: schneller!" : "", w.takt, false, 4);
                continue;
            }
        }
        if (r.hops >= 0 || runde > 2) continue;
        if (w.schlStamm(i) <= 0 || r.bereit) continue;  // die Taste erscheint, sobald ein Druck zählt
        const Vector2 m = bildOrt({r.pos.x + 1, 3.2f, r.pos.z}, kam);
        const bool erster = !ringe;
        if (eng) klein(m, i, 2, erster ? "hüpfen!" : ""), ringe++;
        else tastenRing(frei({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y, 150.f, 540.f)}), 0, viewArt[i] == 2, erster ? "hüpfen!" : "",
                   w.takt * 2, false, 2);
    }
    if (!s.geplatzt && !s.alle && s.abstand < 5) {
        const Vector2 m = bildOrt({s.kugelX(runde), 2 * s.kugelR(runde), w.feldMitte().z}, kam);
        viewText("Schneller!", std::clamp(m.x + 90, 170.f, 1100.f), std::clamp(m.y, 110.f, 400.f),
                 40 + 4 * sinf(w.takt * .4f), {255, 130, 110, 255}, 1);
    }
}
static void schlZeile(const Welt& w) {  // Strecke mit Helden und Kugel
    auto& s = w.schlitten;
    const auto& f = w.plan.kampf[w.kampf].f;
    const float X = 420, B = 440, Y = 26, a = f.a.x + SCHL_AB, l = float(w.teile()) * SCHL_RUNDE;
    auto bei = [&](float x) { return X + B * std::clamp((x - a) / l, 0.f, 1.f); };
    DrawRectangleRounded({X - 14, Y - 12, B + 28, 24}, 1, 10, {40, 30, 62, 190});
    DrawRectangleRounded({X, Y - 5, B, 10}, 1, 8, {92, 76, 122, 255});
    if (bei(s.x) - X > 8) DrawRectangleRounded({X, Y - 5, bei(s.x) - X, 10}, 1, 8, {255, 206, 72, 255});
    for (int k = 1; k < w.teile(); k++)
        DrawCircleV({X + B * float(k) / float(w.teile()), Y}, 6,
                    s.x - a >= k * SCHL_RUNDE ? Color{255, 238, 170, 255} : Color{130, 114, 160, 255});
    if (!s.geplatzt) {  // die Kugel übertreibt ein wenig, damit man sie auf der Leiste sieht
        const float x = bei(s.x) - 12 - std::max(0.f, s.abstand) * 3.2f;
        DrawCircleV({std::max(X - 6, x), Y}, 15, {40, 30, 62, 230});
        DrawCircleV({std::max(X - 6, x), Y}, 12, s.abstand < 5 ? Color{255, 190, 180, 255} : SCHNEEWEISS);
    }
    DrawTexturePro(tZeichen, zei(3), {bei(s.x) - 17, Y - 18, 34, 34}, {}, 0, WHITE);
}
static bool schlEreignis(const Welt& w, const Ereignis& e) {
    if (w.kampf < 0 || w.plan.kampf[w.kampf].spiel != SA::Schlitten) return false;
    const V2 o = e.pos;
    const Color GELB{255, 226, 120, 255}, ROSA{255, 160, 190, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    auto stiebt = [&](V2 p, int n, float gr) {
        ringsum(FA::Staub, p, .4f, n, gr, 32, SCHNEEWEISS, .12f, .05f);
        ringsum(FA::Funke, p, .8f, n / 2, .35f, 30, SCHNEEWEISS, .13f, .13f);
    };
    switch (e.art) {
        case EA::SpielRunde:
            if (e.wert > 1)
                melden(e.wert < 3 ? "Achtung, Robben kreuzen!" : int(e.wert) == w.teile() ? "Das letzte Stück! Haltet durch!" : "Jetzt wird es richtig schnell!", GELB, 170);
            return true;
        case EA::SchlTorJa:
            for (float q : {-1.6f, 1.6f}) ringsum(FA::Stern, o + V2{0, q}, 1.8f, 5, .42f, 34, WHITE, .07f, .09f);
            plus(FA::Ring, o, .08f, e.wert > 0 ? 5.f : 3.2f, 22, GELB);
            if (e.wert > 0) sagt("Alle zusammen!", o, GELB);
            return true;
        case EA::SchlTorNein:
            sagt("Daneben!", o, {200, 210, 236, 255});
            return true;
        case EA::SchlHuepft:
            stiebt(o, e.nach.x > 0 ? 10 : 5, .7f);
            if (e.nach.x > 0) sagt("Juhuuu!", o, GELB);
            return true;
        case EA::SchlLandet:
            stiebt(o, 7, .8f);
            return true;
        case EA::SchlRumst:
            stiebt(o, 20, 1.5f);
            ringsum(FA::Stern, o, 1.4f, 9, .55f, 46, WHITE, .1f, .1f), plus(FA::Ring, o, .3f, 4, 20, WHITE);
            sagt("Rums!", o, ROSA);
            wackel = std::max(wackel, .8f);
            return true;
        case EA::SchlRast:
            stiebt(o, 6, .8f);
            return true;
        case EA::SchlRobbe:
            sagt("Quiek!", o + V2{0, 1.2f}, WHITE);
            return true;
        case EA::SchlKugel:
            stiebt(o, 12, 1.2f);
            sagt("Mmmpf!", o, ROSA);
            wackel = std::max(wackel, .4f);
            return true;
        case EA::SchlRaus:
            stiebt(o, 12, 1.f);
            sagt("Plopp!", o, GELB);
            return true;
        case EA::SchlBald:
            wackel = std::max(wackel, .3f);
            return true;
        case EA::SchlAlle:
            melden("Alle kleben fest!", ROSA, 120);
            wackel = std::max(wackel, .6f);
            return true;
        case EA::SchlPlatzt:
            wackel = std::max(wackel, 1.4f);
            plus(FA::Funke, o, 2.5f, 9.f, 12, WHITE);
            for (float r : {1.f, 2.4f, 3.8f}) ringsum(FA::Staub, o, r, 16, 2.4f, 60, SCHNEEWEISS, .1f + .05f * r, .05f);
            ringsum(FA::Funke, o, 3.f, 30, .6f, 60, SCHNEEWEISS, .22f, .2f);
            for (float r : {5.f, 9.f, 13.f}) plus(FA::Ring, o, .08f, r, 30 + r, SCHNEEWEISS);
            melden("PLOPP! Die Kugel ist zerplatzt!", GELB, 170);
            return true;
        case EA::SternDa:
            plus(FA::Funke, o, 1.f, 1.6f, 9, WHITE);
            ringsum(FA::Stern, o, 1.f, 4, .34f, 24, WHITE, .06f, .08f);
            return true;
        default:
            return false;
    }
}
