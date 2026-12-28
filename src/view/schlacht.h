// 3-4 „Zwei Wege": die Schneeballschlacht über die Schlucht. Wird nur von view.cpp eingebunden.
static int sbGeworfen[4] = {}, sbWurfT[5] = {-99, -99, -99, -99, -99};
static int sbHinweis[2] = {};
static float oberLauf = 0;
static V2 oberVorher;
static bool schlachtLaeuft(const Welt& w) { return w.spiel.art == SA::Schlacht && !w.gewonnen && w.kampf >= 0; }
static bool schlachtDing(const Welt& w, const Ding& d) {
    if (d.art != DA::Flocke) return false;
    if (d.fertig) return true;
    const float T = w.takt, tief = std::fabs(d.pos.z - w.schlacht.mitte) < SB_TIEF ? 1.f : .7f;
    stelle(T_FLOCKE, d.pos, tief + .14f * sinf(T * .06f + d.pos.x), T * .035f + d.pos.x, 1.25f);
    return true;
}
static void burgBild(const Welt& w, const Schneeburg& b, int nr) {
    if (!imBlick(b.pos, 36)) return;
    const float T = w.takt, rueck = b.wackelt * .012f;
    const float dreh = b.seite ? PI : 0;
    auto& g = stelle(T_SCHNEEBURG, b.pos, 0, dreh, 1.12f);
    g.form[3] = rueck * sinf(b.wackelt * 1.1f), g.form[1] = b.wichte ? 1.f : .55f;
    for (int n = 0; n < b.wichte; n++) {
        const bool wirft = n == 0;  // der Erste klettert hinauf und wirft
        const float reihe = (n - (b.wichte - 1) * .5f) * .56f, an = std::min(1.f, b.t / 14.f),
                    hoch = !b.oben || !wirft ? 0.f : an * (2 - an) * .78f;
        const V2 o = b.pos + V2{wirft && b.oben ? reihe * (1 - an) : reihe, (b.seite ? -.12f : .12f) + (n % 2) * .3f};
        auto& l = stelle(T_WICHT_ROT + (nr + n) % 3, o, hoch + (b.oben ? .05f * fabsf(sinf(T * .2f + n)) : 0),
                         dreh + .25f * sinf(T * .05f + n * 2), 1.08f);
        if (!b.oben) l.form[1] = .8f + .04f * sinf(T * .14f + n), l.form[0] = l.form[2] = 1.08f;  // geduckt
        l.form[3] = .08f * sinf(T * .11f + n) + rueck * 2;
        if (!wirft || !b.oben || an < 1) continue;
        const V2 e{0, b.seite ? -1.f : 1.f};
        if (b.warf > 0)
            l.kipp = .45f * b.warf / 16.f;
        else {
            l.kipp = -.25f;
            stelle(T_SCHNEEBALL, o + V2{.3f, 0} - e * .15f, hoch + 1.2f, 0, 1.25f);
        }
    }
}
static void scheibenBild(const Welt& w, int s) {
    const auto& c = w.schlacht.scheibe[s];
    const auto& l = w.schlacht;
    const float T = w.takt, sinkt = l.tor[l.nr][s] / 40.f;
    if (sinkt >= 1 || !imBlick(c.pos, 36)) return;
    static float dreh[2] = {};
    const float soll = c.offen || c.an || c.dreht ? 0 : PI;
    dreh[s] += (soll - dreh[s]) * .2f;
    stelle(T_ZIELPFAHL, c.pos, -1.8f * sinkt, 0, 1.15f);
    Color ton = WHITE;
    float ts = 0;
    if (c.an)
        ton = {255, 224, 120, 255}, ts = .4f + .2f * sinf(T * .2f);
    else if (c.zu)
        ton = {130, 196, 255, 255}, ts = .55f;
    else if (c.dreht > 40)
        ts = .7f;
    const float puls = c.offen ? 1 + .05f * sinf(T * .2f) : 1;
    stelle(T_ZIELSCHEIBE, c.pos, 1.75f - 1.8f * sinkt, dreh[s] + (c.dreht ? 4 * PI * c.dreht / 55.f : 0), 1.2f * puls,
           0, ton, ts);
}
// Wahr: Der Held steckt im Schneemann und wird nicht selbst gemalt
static bool schneeHeld(const Welt& w, int i) {
    return w.schlacht.mann[i] > 0 && w.sp[i].z != SZ::Blase && w.spiel.art == SA::Schlacht;
}
static void schneemannBild(const Welt& w, int i) {
    const auto& p = w.sp[i];
    const float T = w.takt, neu = std::min(1.f, (SB_MANN - w.schlacht.mann[i]) / 10.f),
                ruck = p.vorher.angriff ? .1f : .03f;
    for (int was : {int(T_SCHNEEHELD), int(T_SCHAL)}) {
        auto& m = stelle(was, p.pos, 0, .35f * sinf(i * 2.f), .95f * (.6f + .4f * neu), 0,
                         was == T_SCHAL ? SPF[i] : WHITE, was == T_SCHAL ? 1.f : 0.f);
        m.form[3] = ruck * sinf(T * .7f + i), m.form[1] = 1 + .02f * sinf(T * .2f);
    }
}
static void schlachtBild(const Welt& w) {
    const auto& l = w.schlacht;
    if (l.platz < 0) return;
    const float ende = l.ab + float(w.teileVon(l.platz)) * SB_RUNDE - SB_TIEF, stueck = 6.1f;
    for (int k = 0; k < 4 * w.teileVon(l.platz); k++)
        if (const float x = l.ab + SB_TIEF + float(k) * stueck; x < ende - 1 && imBlick({x + stueck / 2, l.mitte}, 40))
            stelle(T_SCHLUCHT, {x, l.mitte}, 0, 0, 1);
    if (imBlick({l.ab, l.mitte}, 40)) stelle(T_SCHLUCHT_L, {l.ab + SB_TIEF, l.mitte}, 0, 0, 1);
    if (imBlick({ende, l.mitte}, 40)) stelle(T_SCHLUCHT_R, {ende, l.mitte}, 0, 0, 1);
    if (w.kampfZahl <= l.platz || w.kampf == l.platz)
        for (int k = 0; k < w.teileVon(l.platz); k++)
            for (int s = 0; s < 2; s++) {
                const float f = l.tor[k][s] / 40.f;
                const V2 o{l.torX(k), s ? l.mitte + SB_TIEF : l.mitte - 8.5f};
                if (f >= 1 || !imBlick(o, 40)) continue;
                auto& t = stelle(T_EISTOR, o, -3.1f * f * f, 0, 1);
                if (f > 0) t.form[3] = .03f * sinf(w.takt * 1.3f);
            }
    if (!schlachtLaeuft(w)) return;
    const float T = w.takt;
    if (w.spiel.runde && !l.fertig)
        for (int s = 0; s < 2; s++) scheibenBild(w, s);
    for (size_t k = 0; k < l.burg.size(); k++) burgBild(w, l.burg[k], int(k));
    for (auto& s : l.wurf) {
        if (!s.lebt) continue;
        const float f = float(s.t) / s.dauer, weit = laenge(s.nach - s.von);
        // Die Wichte werfen im hohen Bogen, die Helden geradeaus
        const float y = s.wer < 0 ? 2 - 1.7f * f + (1.5f + weit * .16f) * 4 * f * (1 - f) : 1.5f + .012f * s.t - .0005f * s.t * s.t;
        const V2 o = s.von + (s.nach - s.von) * f;
        if (s.gross)
            stelle(T_ROLLKUGEL, o, y, T * .2f, .5f, T * .3f);
        else
            stelle(T_SCHNEEBALL, o, y, T * .3f, s.wer < 0 ? 1.5f : 1.35f, T * .4f);
    }
    if (l.spiegel >= 0 && w.spiel.runde) {  // drüben macht der Oberwicht alles nach
        const float geht = std::min(1.f, laenge(l.ober - oberVorher) * 30), wurf = T - sbWurfT[4];
        oberLauf += geht * .3f;
        const bool lacht = l.mann[l.spiegel] > 0 && l.spHilft < 150;
        auto& o = stelle(T_OBERWICHT_FREI, l.ober,
                         .2f * geht * fabsf(sinf(oberLauf)) + (lacht ? .2f * fabsf(sinf(T * .3f)) : 0),
                         atan2f(l.oberBlick.x, l.oberBlick.z), 1.25f, wurf < 14 ? .5f * (1 - wurf / 14) : 0);
        o.form[3] = .12f * geht * sinf(oberLauf);
        if (l.ladung[l.spiegel] > 8)
            stelle(T_SCHNEEBALL, l.ober + V2{.4f, 0}, 1.7f, 0,
                   1 + 2.2f * std::min(1.f, float(l.ladung[l.spiegel]) / SB_GROSS));
        oberVorher = l.ober;
    }
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv && schneeHeld(w, i) && !(viewOhne >> i & 1)) schneemannBild(w, i);
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.z == SZ::Blase || l.mann[i] > 0) continue;
        const V2 q{p.blick.z, -p.blick.x};
        for (int k = 0; k < l.schicht[i]; k++) {  // Schnee auf Schultern und Kopf
            stelle(T_SCHNEEBALL, p.pos + q * (k ? -.36f : .36f), 1.12f, k * 2.f, 1.5f).form[1] = .7f;
            if (k) stelle(T_SCHNEEBALL, p.pos - p.blick * .22f, .85f, 1, 1.7f);
        }
        if (const float v = std::min(1.f, float(l.ladung[i]) / SB_GROSS); l.ladung[i] > 5) {
            const V2 o = p.pos + q * -.42f - p.blick * .1f;
            if (v < 1)
                stelle(T_SCHNEEBALL, o, 1.75f + .3f * v, 0, 1 + 2.2f * v);
            else
                stelle(T_ROLLKUGEL, o, 2.2f, T * .05f, .5f + .02f * sinf(T * .4f));
        }
    }
}
// Dorthin fliegt der Ball: Punkte bis zum Ziel, ein Ring um das, was er trifft, sonst ein Kreuz im Schnee
static void sbLinie(const Welt& w, V2 von, V2 blick, int wer, Color c, bool zielt, bool gross) {
    SB art;
    V2 nach;
    const int z = w.schlachtBahn(von, blick, wer, gross, art, nach);
    const float weit = laenge(nach - von), lauf = zielt ? fmodf(w.takt * .05f, .9f) : 0;
    for (float l = 1.2f + lauf; l < weit - .4f; l += .9f) kreis(von + blick * l, .058f, zielt ? .15f : .1f, mitA(c, zielt ? .95f : .5f), .05f, 1);
    if (z < 0) {
        const V2 q{blick.z, -blick.x};
        for (float s : {-1.f, 1.f}) {
            const V2 e = norm(blick + q * s) * .42f, f = norm(blick - q * s) * .09f;
            viereck(nach - e - f, nach - e + f, nach + e - f, nach + e + f, .062f, mitA(c, zielt ? .95f : .5f));
        }
        return;
    }
    const V2 o = w.schlachtOrt(art, z);
    const float r = (art == SB::Burg ? 1.5f : art == SB::Flocke ? .7f : 1.05f) + (wer % 4) * .07f;
    kreis(o, .062f + wer * .004f, r, c, .1f, .08f);
    for (int k = 0; k < 4; k++) {
        const float a = w.takt * .04f + k * PI / 2 + wer * .4f;
        kreis(o + V2{sinf(a), cosf(a)} * (r + .22f), .07f, .17f, c, .06f, 1);
    }
}
static void schlachtBoden(const Welt& w) {
    const auto& l = w.schlacht;
    if (!schlachtLaeuft(w) || w.wellenPause > 0) return;
    for (auto& b : l.burg)
        if (b.wichte > 0) flach(zei(6), b.pos, .04f, 1.5f, 0, {70, 90, 150, 90});
    for (auto& s : l.wurf)
        if (s.lebt && s.wer < 0) {  // hier landet gleich ein Schneeball der Wichte
            const float f = float(s.t) / s.dauer;
            kreis(s.nach, .06f, SB_TRIFFT, {255, 84, 74, 235}, .12f, .2f + .3f * f);
            kreis(s.nach, .07f, SB_TRIFFT * std::max(.1f, f), {255, 150, 120, 200}, .06f, .15f);
        }
    if (l.spiegel >= 0 && w.spiel.runde) kreis(l.ober, .05f, .8f, mitA(SPF[l.spiegel], .8f), .1f);
    if (!w.spiel.runde || l.fertig) return;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.z == SZ::Blase || l.mann[i] > 0) continue;
        if (l.ladung[i] > 5) kreis(p.pos, .055f, 1.05f, l.ladung[i] >= SB_GROSS ? GOLDGELB : WHITE, .09f, .05f);
        if (viewArt[i]) sbLinie(w, p.pos, p.blick, i, SPF[i], l.ladung[i] > 5, l.ladung[i] >= SB_GROSS);
        if (l.spiegel == i) sbLinie(w, l.ober, l.oberBlick, 4, SPF[i], l.ladung[i] > 5, l.ladung[i] >= SB_GROSS);
    }
}
static void schlachtTakt(const Welt& w) {
    if (w.takt < 2) std::fill_n(sbGeworfen, 4, 0), std::fill_n(sbWurfT, 5, -99), sbHinweis[0] = sbHinweis[1] = 0;
    if (!schlachtLaeuft(w)) return;
    for (auto& s : w.schlacht.wurf)
        if (s.lebt && s.gross && w.takt % 2 == 0) {
            const float f = float(s.t) / s.dauer;
            plus(FA::Funke, s.von + (s.nach - s.von) * f, 1.6f + 3 * f * (1 - f) * 2, .4f, 18, SCHNEEWEISS);
        }
    for (int s = 0; s < 2; s++)
        if (auto& c = w.schlacht.scheibe[s]; c.an > 0 && w.takt % 6 == 0)
            plus(FA::Funke, c.pos + V2{zf() * 1.6f - .8f, 0}, 1.2f + zf(), .35f, 26, GOLDGELB, {0, .03f, 0});
}
static void schlachtZeichen(const Welt& w) {
    const auto& l = w.schlacht;
    if (!schlachtLaeuft(w) || w.wahlZeit || w.wellenPause > 0 || !w.spiel.runde || l.fertig) return;
    const float T = w.takt;
    auto schirm = [&](V2 o, float y) {
        const Vector2 m = bildOrt({o.x, y, o.z}, kam);
        return Vector2{std::clamp(m.x, 80.f, 1200.f), std::clamp(m.y, 140.f, 560.f)};
    };
    for (int s = 0; s < 2; s++) {  // so viele Treffer braucht jede Scheibe noch
        const auto& c = l.scheibe[s];
        if (l.tor[l.nr][s]) continue;
        const Vector2 m = schirm(c.pos, 3.2f);
        const float b = c.soll * 24.f;
        DrawRectangleRounded({m.x - b / 2 - 8, m.y - 15, b + 16, 30}, 1, 8, {40, 30, 62, 215});
        for (int k = 0; k < c.soll; k++)
            DrawCircleV({m.x - b / 2 + 12 + k * 24, m.y}, 8, k < c.treffer ? GOLDGELB : Color{104, 92, 136, 255});
        if (c.an > 0) {  // läuft ab
            const float f = std::min(1.f, float(c.an) / std::max(1, l.frist));
            DrawRing({m.x, m.y - 44}, 12, 20, -90, -90 + 360 * f, 30, f < .35f && w.takt / 6 % 2 ? WHITE : GOLDGELB);
        }
    }
    bool gezeigt[2] = {};
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.z == SZ::Blase) continue;
        const bool quer = viewArt[i] == 2;
        if (l.mann[i] > 0) {
            Vector2 m = schirm(p.pos, 3.4f);
            if (viewArt[i])
                tastenRing({m.x, m.y - 30}, 1 - float(l.mann[i]) / SB_MANN, quer, "strampeln!", int(T) * 2, false,
                           true);
            else if (w.spielerzahl() > 1)
                hinPfeil(p.pos, 3.f, SPF[i], T);
            continue;
        }
        if (!viewArt[i] || sbGeworfen[i] >= 3 || l.ladung[i] || bannerZeit > 0 || meldungZeit > 0)
            continue;                                   // bis man es einmal gemacht hat
        bool& schon = gezeigt[w.schlachtSeite(p.pos)];  // je Seite nur einmal
        if (schon) continue;
        schon = true;
        const Vector2 m = schirm(p.pos, 2.6f);
        tastenRing({m.x, m.y - 24}, 0, quer, "halten: zielen, loslassen!", int(T), false, true);
    }
}
static void schlachtZeile(const Welt& w) {
    const auto& l = w.schlacht;
    bool mann = false, bewacht = false;
    for (int i = 0; i < 4; i++) mann |= w.sp[i].aktiv && l.mann[i] > 0;
    for (int s = 0; s < 2; s++) bewacht |= l.scheibe[s].zu && !l.tor[l.nr][s];
    const bool eins = l.tor[l.nr][0] || l.tor[l.nr][1];
    viewText(l.fertig                      ? "Beide Wege geschafft!"
             : w.spiel.runde == 0          ? "Zwei Wege"
             : mann && w.spielerzahl() > 1 ? "Ein Schneeball befreit den Schneemann!"
             : eins && w.spielerzahl() < 2 ? "Ein Tor ist offen. Jetzt das andere!"
             : eins                        ? "Ein Tor ist offen. Helft auch den anderen!"
             : bewacht                     ? "Vertreibt die Wichte drüben, dann taut die Scheibe auf"
             : w.teilArt(l.nr) == 2         ? "Beide Scheiben müssen zugleich leuchten!"
                                           : "Trefft die Scheibe drüben, dann geht dort das Tor auf",
             640, 8, 30, WHITE, 1);
}
static bool schlachtEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const Color GRUEN{190, 255, 200, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    auto stiebt = [&](V2 p, int n, float gr, float hoch, float y = .5f) {
        ringsum(FA::Staub, p, y, n, gr, 30, SCHNEEWEISS, .1f, hoch);
        ringsum(FA::Funke, p, y + .3f, n / 2 + 2, .3f, 26, SCHNEEWEISS, .12f, hoch + .06f);
    };
    switch (e.art) {
        case EA::SbTeilt:
            sagt("Aufteilen!", o, GOLDGELB);
            break;
        case EA::SbWurf:
            if (const int i = int(e.wert); i >= 0 && i < 5) {
                sbWurfT[i] = w.takt;
                if (i < 4) sbGeworfen[i]++;
            }
            break;
        case EA::SbVoll:
            ringsum(FA::Funke, o, 2.1f, 8, .35f, 24, GOLDGELB, .07f, .03f);
            break;
        case EA::SbPaff:
            stiebt(o, e.wert == 0 ? 6 : 8, .6f, .05f, e.wert == 0 ? .3f : 1.3f);
            if (e.wert == 1 && sbHinweis[0]++ < 4) sagt("Geduckt! Lange zielen: große Kugel", o, WHITE);
            if (e.wert == 2 && sbHinweis[1]++ < 5)
                sagt(w.schlacht.scheibe[o.z > w.schlacht.mitte].zu ? "Noch bewacht!" : "Weggedreht! Kurz warten", o, WHITE);
            if (e.wert == 3) sagt("Geblockt!", o, {150, 210, 255, 255});
            if (e.wert == 4) sagt("Aus! Schneller zusammen!", o, {255, 190, 150, 255});
            break;
        case EA::SbWicht: {
            stiebt(o, 12, .8f, .07f, .9f);
            const float a = zf() * 6;
            fliegt(T_WICHT_FREI + int(a) % 3, {o.x, .9f, o.z},
                   {.05f * sinf(a), .22f, o.z > w.schlacht.mitte ? .09f : -.09f}, 1.05f);
            if (e.wert == 0) sagt("Frei!", o, GRUEN);
            break;
        }
        case EA::SbScheibe:
        case EA::SbZusammen: {
            const bool beide = e.art == EA::SbZusammen;
            for (int s = 0; s < 2; s++) {
                const V2 p = beide ? w.schlacht.scheibe[s].pos : o;
                ringsum(FA::Funke, p, 1.75f, 12, .45f, 32, GOLDGELB, .11f, .05f);
                plus(FA::Ring, p, .07f, 3.2f, 26, GOLDGELB);
                stiebt(p, 6, .5f, .05f, 1.6f);
                if (!beide) break;
            }
            if (beide) std::erase_if(worte, [](auto& q) { return !strcmp(q.t, "Leuchtet! Jetzt die andere!"); });
            sagt(beide ? "Zusammen!" : "Treffer!", o, GOLDGELB);
            break;
        }
        case EA::SbLeuchtet:
            ringsum(FA::Funke, o, 1.75f, 12, .45f, 32, GOLDGELB, .1f, .06f);
            sagt("Leuchtet! Jetzt die andere!", o, GOLDGELB);
            break;
        case EA::SbTor:
            wackel = std::max(wackel, .5f);
            for (float z = -2.6f; z <= 2.7f; z += 1.3f) stiebt(o + V2{0, z}, 6, .9f, .05f, .2f);
            sagt("Tor auf!", o, GRUEN);
            break;
        case EA::SbSchicht:
            stiebt(o, 10, .7f, .05f, 1.2f);
            break;
        case EA::SbMann:
            stiebt(o, 16, 1.1f, .07f, 1);
            sagt("Schneemann!", o, WHITE);
            break;
        case EA::SbFrei: {
            stiebt(o, 14, 1, .08f, 1);
            for (int k = 0; k < 9; k++) {
                const float a = zf() * 2 * PI, v = .06f + .08f * zf();
                fliegt(T_SCHNEEBROCKEN, {o.x, .5f + zf(), o.z}, {v * sinf(a), .1f + .1f * zf(), v * cosf(a)},
                       .5f + .5f * zf());
            }
            if (e.nach.x >= 0) sagt("Befreit!", o, GRUEN);
            break;
        }
        case EA::SbAlle:
            sagt("Lauter Schneemänner!", o, {255, 190, 150, 255});
            break;
        case EA::SbFlocke:
            ringsum(FA::Funke, o, 1, 12, .4f, 34, GOLDGELB, .08f, .06f);
            sagt("Eine goldene Flocke!", o, GOLDGELB);
            break;
        case EA::SbGeschafft:
            for (int k = 0; k < 24; k++)
                plus(FA::Funke, o + V2{zf() * 16 - 8, zf() * 14 - 7}, 2 + 3 * zf(), .5f, 70 + 40 * zf(),
                     k % 2 ? GOLDGELB : SCHNEEWEISS, {0, -.02f, 0});
            break;
        default:
            return false;
    }
    return true;
}
// Im Bilderbuch: Schlucht und Zielscheibe
static bool schlachtDorf(const std::string& wer, V2 p, float dreh) {
    if (wer == "zielscheibe") {
        stelle(T_ZIELPFAHL, p, 0, dreh, 1.15f), stelle(T_ZIELSCHEIBE, p, 1.75f, dreh, 1.2f);
        return true;
    }
    return false;
}
