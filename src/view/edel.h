// Diamanten, Kraftsteine, das Sterntor auf der Karte und Fips' Laden. Regeln in src/sim/steine.cpp, Plan in docs/EDELSTEINE.md. Teil von view.cpp.
#pragma once
static const Color DIAF[3] = {{112, 190, 255, 255}, {104, 232, 146, 255}, {255, 104, 126, 255}};
static const Color KSF[KRAFTSTEINE] = {{255, 104, 124, 255}, {255, 168, 74, 255}, {120, 224, 132, 255}, {255, 226, 96, 255}, {126, 206, 255, 255}, {250, 172, 226, 255}, {206, 220, 246, 255}, {104, 232, 214, 255}};
static const char* const KSTUT[KRAFTSTEINE][KS_STUFEN] = {
    {"Ein Herz mehr", "Zwei Herzen mehr", "Drei Herzen mehr"},
    {"A trifft 10 % stärker", "A trifft 18 % stärker", "A trifft 25 % stärker"},
    {"A reicht 12 % weiter", "A reicht 22 % weiter", "A reicht 30 % weiter"},
    {"X trifft 15 % stärker", "X trifft 28 % stärker", "X trifft 40 % stärker"},
    {"X lädt 15 % schneller", "X lädt 28 % schneller", "X lädt 40 % schneller"},
    {"10 % höher und weiter springen", "20 % höher und weiter springen", "30 % höher und weiter springen"},
    {"Ein dritter Sprung in der Luft", "Dritter Sprung, länger in der Luft", "Ein vierter Sprung in der Luft"},
    {"Zweimal hintereinander sausen", "Dreimal hintereinander sausen", "Dreimal sausen, schneller bereit"}};

// ---------- im Spiel ----------
static void diamantLage(Dia a, V2 o, float y, float dreh, float gr) { stelle(a == Dia::Blau ? T_ED_BLAU : a == Dia::Gruen ? T_ED_GRUEN : T_ED_ROT, o, y, dreh, gr); }
static void diamanten(const Welt& w) {
    if (!w.edel) return;
    for (size_t k = 0; k < w.dia.size(); k++) {
        const auto& d = w.dia[k];
        if (!d.lebt) continue;
        const float T = float(w.takt) + float(k) * 9, f = std::min(1.f, float(d.t) / 22), y = d.t < 22 ? 2.1f * sinf(PI * f) + .15f : d.wer >= 0 ? .3f + std::min(.5f, .03f * float(d.fliegt)) : .22f + .1f * sinf(T * .1f);
        diamantLage(d.art, d.pos, y, T * .09f, (1.15f + .1f * float(int(d.art))) * std::min(1.f, .4f + f));
        if (w.takt % 9 == int(k) % 9) {
            static int funkelt[24] = {};
            if (funkelt[k] != w.takt) funkelt[k] = w.takt, plus(FA::Funke, d.pos + V2{zf() - .5f, zf() - .5f} * .5f, y + .4f, .45f, 14, DIAF[size_t(d.art)]);
        }
    }
}
// Der Freundschaftsbonus: Zwischen zwei Freunden schwebt der Stein, den beide tragen, und ein Band aus Funken verbindet sie
static int ksVerbunden(const Welt& w, int i) {  // welcher Stein gerade verbindet, oder -1
    for (int k = 0; k < KRAFTSTEINE; k++)
        if (w.ksBund(i, KS(k)) >= 0) return k;
    return -1;
}
static void steinLage(int k, V2 o, float y, float dreh, float gr) { stelle(T_ED_STEIN, o, y, dreh, gr, 0, KSF[k], .72f), stelle(T_ED_FASSUNG, o, y, dreh, gr); }
static void kraftsteine(const Welt& w) {
    if (!w.edel || w.gewonnen) return;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.z == SZ::Blase || p.sinkt || p.graebt) continue;
        const int k = ksVerbunden(w, i);
        if (k >= 0) {
            const float T = float(w.takt) * .05f + float(i);
            if (const int n = w.ksBund(i, KS(k)); n > i || w.ksBund(n, KS(k)) != i) steinLage(k, (p.pos + w.sp[size_t(n)].pos) * .5f, 1.75f + .1f * sinf(T * 2), T, .95f);  // mitten zwischen beiden
            static int glitz[4] = {};
            if (w.takt % 5 == 0 && glitz[i] != w.takt) {
                glitz[i] = w.takt;
                const V2 zu = w.sp[size_t(w.ksBund(i, KS(k)))].pos - p.pos;
                plus(FA::Funke, p.pos + zu * (.1f + .4f * zf()), p.y + .5f + zf() * .5f, .5f, 20, KSF[k], {0, .012f, 0});
            }
            continue;
        }
        if (w.takt > 5 * TAKT) continue;  // am Anfang zeigen die Steine sich kurz, dann stören sie nicht mehr
        int zahl = 0, nr = 0;
        for (int s : p.ks) zahl += s > 0;
        for (int s = 0; s < KRAFTSTEINE; s++) {
            if (!p.ks[size_t(s)]) continue;
            const float a = float(w.takt) * .06f + 6.283f * float(nr++) / float(zahl), g = std::min(1.f, float(5 * TAKT - w.takt) / 30);
            steinLage(s, p.pos + V2{sinf(a), cosf(a)} * .95f, p.y + 1.1f, a, .55f * g);
        }
    }
}
static void ksScheine(const Welt& w) {  // Bodenphase: ein Ring unter jedem der beiden
    if (!w.edel || w.gewonnen) return;
    for (int i = 0; i < 4; i++)
        if (const auto& p = w.sp[size_t(i)]; p.aktiv && p.z != SZ::Blase && !p.sinkt)
            if (const int k = ksVerbunden(w, i); k >= 0) kreis(p.pos, .05f, 1.05f + .06f * sinf(float(w.takt) * .12f), mitA(KSF[k], .75f), .1f, .3f);
}
static float beuteHuepft = 0;  // der Zähler hüpft, wenn etwas dazukommt
static bool edelEreignis(const Welt&, const Ereignis& e) {
    if (e.art == EA::DiaDa) return plus(FA::Funke, e.pos, .7f, 1.5f + e.wert * .8f, 14, DIAF[std::clamp(int(e.wert), 0, 2)]), true;
    if (e.art != EA::DiaGeholt) return false;
    const int a = std::clamp(int(e.nach.x), 0, 2);
    plus(FA::Funke, e.pos, 1.1f, 1.4f + .6f * float(a), 14, DIAF[a]), ringsum(FA::Stern, e.pos, 1.1f, 2 + 3 * a, .3f + .05f * float(a), 24, WHITE, .05f, .07f);
    if (a) worte.push_back({a == 1 ? "+10" : "+20", e.pos, 0, DIAF[a]});
    beuteHuepft = 1;
    return true;
}

// ---------- flache Zeichen ----------
static void eck3(Vector2 a, Vector2 b, Vector2 c, Color f) {  // egal, wie herum
    if ((b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) > 0) std::swap(b, c);
    DrawTriangle(a, b, c, f);
}
static Color heller(Color c, float f) { return {(unsigned char)std::min(255.f, float(c.r) * f), (unsigned char)std::min(255.f, float(c.g) * f), (unsigned char)std::min(255.f, float(c.b) * f), c.a}; }
static void vieleck(const std::vector<Vector2>& r, Vector2 m, Color f, float wechsel) {  // Fächer um m, jede Seite in anderem Ton
    for (size_t k = 0; k < r.size(); k++) eck3(m, r[k], r[(k + 1) % r.size()], heller(f, 1 + wechsel * (k % 3 == 0 ? .25f : k % 3 == 1 ? -.12f : .02f)));
}
static void diaZeichen(int a, float x, float y, float r, float al = 1) {  // Form wie im Spiel: spitz, viereckig, rund
    std::vector<Vector2> v, rand;
    if (a == 0) v = {{0, -1}, {.72f, 0}, {0, 1}, {-.72f, 0}};
    else if (a == 1) v = {{-.62f, -.92f}, {.62f, -.92f}, {.92f, -.62f}, {.92f, .62f}, {.62f, .92f}, {-.62f, .92f}, {-.92f, .62f}, {-.92f, -.62f}};
    else
        for (int k = 0; k < 10; k++) v.push_back({sinf(float(k) * PI / 5), -cosf(float(k) * PI / 5)});
    for (auto& q : v) rand.push_back({x + q.x * r * 1.2f, y + q.y * r * 1.2f}), q = {x + q.x * r, y + q.y * r};
    vieleck(rand, {x, y}, mitA({40, 30, 62, 255}, al), 0), vieleck(v, {x, y}, mitA(DIAF[a], al), 1);
    if (a)
        for (auto& q : v) q = {x + (q.x - x) * .5f, y + (q.y - y) * .5f};
    if (a) vieleck(v, {x, y}, mitA(heller(DIAF[a], 1.22f), al), 0);
}
static void ksZeichen(int k, float x, float y, float r, bool da = true) {  // runder Stein in Gold, darauf ein Bildchen
    const Color grau{92, 84, 120, 255}, F = da ? KSF[k] : grau, W = da ? WHITE : Color{150, 142, 180, 255}, D = da ? heller(F, .62f) : Color{70, 62, 96, 255};
    DrawCircleV({x, y}, r * 1.16f, da ? Color{255, 206, 92, 255} : Color{70, 62, 96, 255}), DrawCircleV({x, y}, r, D), DrawCircleV({x, y - r * .06f}, r * .9f, F);
    auto P = [&](float a, float b) { return Vector2{x + a * r, y + b * r}; };
    auto T = [&](float a, float b, float c, float d, float e, float f, Color q) { eck3(P(a, b), P(c, d), P(e, f), q); };
    auto L = [&](float a, float b, float c, float d, float dick) { DrawLineEx(P(a, b), P(c, d), dick * r, W), DrawCircleV(P(a, b), dick * r / 2, W), DrawCircleV(P(c, d), dick * r / 2, W); };
    switch (KS(k)) {
        case KS::Herz: DrawCircleV(P(-.25f, -.16f), r * .3f, W), DrawCircleV(P(.25f, -.16f), r * .3f, W), T(-.52f, -.02f, .52f, -.02f, 0, .58f, W), T(-.4f, -.2f, .4f, -.2f, 0, .3f, W); break;
        case KS::Kraft: L(-.3f, .3f, .38f, -.42f, .2f), L(-.46f, .06f, -.06f, .46f, .14f), L(-.34f, .34f, -.5f, .5f, .16f); break;
        case KS::Weit: L(-.5f, 0, .5f, 0, .16f), T(.68f, 0, .3f, -.32f, .3f, .32f, W), T(-.68f, 0, -.3f, -.32f, -.3f, .32f, W); break;
        case KS::Funken:
            for (int n = 0; n < 4; n++) {
                const float a = float(n) * PI / 2, s = sinf(a), c = cosf(a);
                T(s * .68f, c * .68f, c * .2f, -s * .2f, -c * .2f, s * .2f, W);
            }
            break;
        case KS::Blitz: T(.16f, -.68f, -.4f, .12f, .1f, .12f, W), T(-.16f, .68f, .4f, -.12f, -.1f, -.12f, W); break;
        case KS::Feder: T(0, -.66f, -.42f, -.1f, .42f, -.1f, W), L(0, -.1f, 0, .2f, .26f), L(-.3f, .5f, .3f, .5f, .14f); break;
        case KS::Wolken: DrawCircleV(P(-.3f, .1f), r * .28f, W), DrawCircleV(P(.32f, .12f), r * .26f, W), DrawCircleV(P(0, -.12f), r * .36f, W), L(-.3f, .26f, .32f, .26f, .24f); break;
        case KS::Wind: L(-.5f, -.3f, .3f, -.3f, .14f), L(-.3f, 0, .56f, 0, .14f), L(-.5f, .3f, .2f, .3f, .14f), T(.62f, -.3f, .28f, -.52f, .28f, -.08f, W); break;
    }
}
static void beuteAnzeige(const Welt& w) {  // oben links: was dieser Durchgang schon gebracht hat
    if (!w.edel || w.spiel.art != SA::Keins || w.amTor()) return;  // dort stehen schon Runde und Tor
    beuteHuepft = std::max(0.f, beuteHuepft - .06f * float(std::min(3, takteSeit)));
    const float g = 1 + .3f * beuteHuepft;
    const std::string t = std::to_string(w.beute);
    DrawRectangleRounded({16, 8, 58 + MeasureTextEx(schrift, t.c_str(), 32, 0).x, 40}, .5f, 8, {40, 30, 62, 165});
    diaZeichen(0, 38, 28, 13 * g), viewText(t.c_str(), 58, 12, 32, WHITE);
}

// ---------- Sterntor auf der Karte ----------
static float torOffenBild[3] = {};  // so weit ist das Gitter schon oben
static void torAufKarte(int nr, V2 o, float dreh, bool offen, bool sofort, float zeit, float dt) {
    float& auf_ = torOffenBild[nr];
    auf_ = !offen ? 0.f : sofort ? 1.f : std::min(1.f, auf_ + dt * .5f);
    stelle(T_ED_TOR, o, 0, dreh, 1.25f);
    if (auf_ < 1) stelle(T_ED_GITTER, o, 0, dreh, 1.25f).form[1] = 1 - .94f * auf_ * auf_ * (3 - 2 * auf_), lagen.back().ort[1] = 3.4f * auf_ * auf_;
    stelle(T_ED_STERN, o, 5.9f + .12f * sinf(zeit * 2), offen ? zeit * 1.4f : dreh, offen ? 1.1f : .95f, 0, offen ? Color{255, 220, 90, 255} : Color{120, 112, 150, 255}, .8f);
}
static void torSchild(const TorBild& t, V2 o) {  // am geschlossenen Tor: so viele Sterne von so vielen
    const Vector2 m = bildOrt({o.x, 7.4f, o.z}, kam);
    if (m.x < -80 || m.x > 1360) return;
    DrawRectangleRounded({m.x - 74, m.y - 22, 148, 44}, .5f, 8, {40, 30, 62, 235});
    DrawTexturePro(tZeichen, zei(3), {m.x - 70, m.y - 20, 40, 40}, {}, 0, WHITE);
    viewText(TextFormat("%d/%d", t.sterne, t.vonSterne), m.x + 18, m.y - 16, 32, WHITE, 1);
}
static void torTafel(const TorBild& t) {  // unter der Karte: wie weit wir sind
    DrawRectangleRounded({150, 528, 980, 178}, .16f, 8, {40, 30, 62, 235});
    viewText("Das Sterntor", 640, 534, 46, {255, 238, 170, 255}, 1);
    auto balken = [&](float x, const char* text, int da, int von, bool stern) {
        DrawRectangleRounded({x, 586, 440, 46}, .5f, 8, {72, 56, 110, 255});
        const float v = std::clamp(float(da) / float(von), 0.f, 1.f);
        if (v > 0) DrawRectangleRounded({x + 4, 590, std::max(38.f, 432 * v), 38}, .5f, 8, stern ? Color{226, 160, 58, 255} : Color{196, 74, 92, 255});
        viewText(TextFormat(text, da, von), x + 220, 591, 32, WHITE, 1);
    };
    balken(180, "Sterne: %d von %d", t.sterne, t.vonSterne, true), balken(660, t.nr == 2 ? "Welt 8 auf Schwer: %d von %d" : t.nr ? "Welt 7 auf Schwer: %d von %d" : "Auf Schwer: %d von %d", t.schwer, t.vonSchwer, false);
    viewText("oder", 640, 594, 26, {225, 220, 240, 255}, 1);
    viewText(t.fehlt.empty() ? "Schafft mehr Level auf Schwer, dann geht es auf!" : TextFormat("Eins von beiden reicht. Der nächste Stern wartet in Level %s", t.fehlt.c_str()), 640, 640, 28, {225, 220, 240, 255}, 1);
    viewTasten(t.nr == 2 ? "Links, rechts: Level      A 8-5 noch einmal      B zurück" : t.nr ? "Links, rechts: Level      A 7-5 noch einmal      B zurück" : "Links, rechts: Level      A 6-5 noch einmal      B zurück", 640, 672, 26, WHITE);
}

// ---------- Fips' Laden ----------
static void ladenLage(const Welt& w) {  // im Dorf: der Stand, Fips dahinter, die Steine auf dem Tisch
    if (!w.plan.ladenDa) return;
    const V2 o = w.plan.laden;
    const float zeit = float(w.takt) / 60, dreh = .16f;
    stelle(T_OA_STAND1, o, 0, dreh, 1.25f);
    bool besuch = false;
    for (int i = 0; i < 4; i++) besuch |= w.dorfOrt(i).first == DorfOrt::Laden;
    fipsLage(o + V2{2.15f, .75f}, dreh + .3f + .1f * sinf(zeit), zeit, besuch, 1.2f);
    steinLage(int(zeit / 3) % KRAFTSTEINE, o + V2{0, .5f}, 3.05f + .1f * sinf(zeit * 2), zeit, 1.05f);
    for (int a = 0; a < 3; a++) diamantLage(Dia(a), o + V2{-2.05f + .1f * float(a), 1.f + .42f * float(a)}, 0, .5f + float(a), 1.1f);
}
static std::vector<std::string> umbruch(const std::string& t, float g, float breit);
void viewLaden(const LadenBild& d, float zeit) {
    ClearBackground({58, 42, 84, 255});
    for (int k = 0; k < 9; k++) DrawRectangle(k * 160 - 80, 0, 80, 720, {64, 47, 92, 255});  // Zeltbahnen
    for (int k = 0; k < 16; k++) {  // gestreiftes Dach
        const Color f = k % 2 ? Color{255, 244, 222, 255} : Color{232, 100, 92, 255};
        DrawRectangle(k * 80, 0, 80, 40, f), DrawCircleV({float(k) * 80 + 40, 40}, 40, f);
    }
    viewText("Fips' Kraftsteine", 40, 90, 58, {255, 238, 170, 255});
    const std::string kasse = std::to_string(d.diamanten);
    const float kb = MeasureTextEx(schrift, kasse.c_str(), 46, 0).x;
    DrawRectangleRounded({1240 - kb - 74, 90, kb + 74, 56}, .5f, 8, {40, 30, 62, 235});
    diaZeichen(0, 1240 - kb - 42, 118, 18), viewText(kasse.c_str(), 1240 - kb - 16, 94, 46, WHITE);
    for (int k = 0; k < KRAFTSTEINE; k++) {  // links: acht Steine
        const float x = 40 + float(k % 4) * 186, y = 168 + float(k / 4) * 178;
        const bool hier = k == d.wahl;
        const int s = d.stufe[size_t(k)], preis = d.preis[size_t(k)];
        if (hier) DrawRectangleRounded({x - 5, y - 5, 184, 176}, .16f, 8, {255, 220, 96, 255});
        DrawRectangleRounded({x, y, 174, 166}, .16f, 8, hier ? Color{98, 76, 144, 255} : Color{74, 56, 112, 255});
        ksZeichen(k, x + 87, y + 50 + (hier ? 3 * sinf(zeit * 4) : 0), 32, s > 0 || preis <= d.diamanten);
        viewText(KS_NAMEN[k], x + 87, y + 88, 27, WHITE, 1);
        for (int n = 0; n < KS_STUFEN; n++) DrawCircleV({x + 87 + float(n - 1) * 24, y + 126}, 8, n < s ? KSF[k] : Color{46, 34, 72, 255});
        if (preis) {
            const std::string p = std::to_string(preis);
            const float b = MeasureTextEx(schrift, p.c_str(), 25, 0).x;
            diaZeichen(0, x + 87 - b / 2 - 6, y + 150, 8), viewText(p.c_str(), x + 87 - b / 2 + 8, y + 138, 25, preis <= d.diamanten ? Color{170, 255, 180, 255} : Color{190, 180, 214, 255});
        } else
            viewText("fertig", x + 87, y + 138, 25, {255, 220, 110, 255}, 1);
    }
    // rechts: der gewählte Held mit seinen Plätzen
    DrawRectangleRounded({800, 168, 440, 344}, .1f, 8, {74, 56, 112, 255});
    const bool quer = std::find(viewArt, viewArt + 4, 1) == viewArt + 4;  // am halben Controller sitzen dort SL und SR
    viewText(quer ? "< SL" : "< L", 852, 182, 36, {255, 238, 170, 255}, 1), viewText(quer ? "SR >" : "R >", 1188, 182, 36, {255, 238, 170, 255}, 1);
    viewText(HN[d.held], 1020, 178, 46, WHITE, 1);
    for (int n = 0; n < 3; n++) {
        const float x = 1020 + float(n - 1) * 134, y = 304;
        const int s = d.traegt[size_t(n)];
        DrawCircleV({x, y}, 54, {46, 34, 72, 255});
        if (n >= d.plaetze) {
            DrawTexturePro(tWelt, wfeld(11), {x - 26, y - 32, 52, 52}, {}, 0, WHITE);
            viewText(n == 1 ? "nach 7-3" : "nach 7-5", x, y + 62, 24, {190, 180, 214, 255}, 1);
        } else if (s >= 0) {
            ksZeichen(s, x, y, 40), viewText(KS_NAMEN[s], x, y + 62, 24, WHITE, 1);
            for (int q = 0; q < d.stufe[size_t(s)]; q++) DrawCircleV({x + (float(q) - float(d.stufe[size_t(s)] - 1) / 2) * 18, y + 100}, 6, KSF[s]);
        } else
            viewText("frei", x, y - 14, 28, {150, 142, 180, 255}, 1), viewText("Platz", x, y + 62, 24, {190, 180, 214, 255}, 1);
    }
    viewText("Gekaufte Steine gehören allen.", 1020, 432, 27, {225, 220, 240, 255}, 1);
    viewText("Jeder darf sie tragen, auch gleichzeitig!", 1020, 464, 27, {225, 220, 240, 255}, 1);
    // unten: was der Stein tut und was die Tasten machen
    const int s = d.stufe[size_t(d.wahl)], preis = d.preis[size_t(d.wahl)];
    const bool traegt = std::find(d.traegt.begin(), d.traegt.end(), d.wahl) != d.traegt.end();
    DrawRectangleRounded({40, 530, 1200, 116}, .2f, 8, {40, 30, 62, 235});
    ksZeichen(d.wahl, 104, 588, 38);
    if (s) viewText(TextFormat("Jetzt: %s", KSTUT[d.wahl][s - 1]), 168, 540, 32, WHITE);
    if (s < KS_STUFEN) viewText(TextFormat(s ? "Nächste Stufe: %s" : "%s", KSTUT[d.wahl][s]), 168, s ? 578.f : 546.f, s ? 30.f : 36.f, {170, 255, 180, 255});
    else viewText("Besser geht es nicht!", 168, 578, 30, {255, 220, 110, 255});
    const bool bund = d.wahl != int(KS::Herz) && d.wahl != int(KS::Wolken) && d.wahl != int(KS::Wind);
    viewText(bund ? "Trägt ihn auch ein Freund neben dir, leuchtet ihr beide und er wirkt stärker." : "Dieser Stein wirkt immer gleich, auch ohne Freund daneben.", 168, 612, 25, {200, 190, 226, 255});
    std::string t = !preis ? "" : preis <= d.diamanten ? std::string(s ? "A verbessern (" : "A kaufen (") + std::to_string(preis) + ")      " : "";
    if (s) t += traegt ? "X ablegen      " : "X anlegen      ";
    t += "B zurück ins Dorf";
    viewTasten(t.c_str(), 640, 662, 34, WHITE);
    if (preis > d.diamanten) viewText(TextFormat("Es fehlen noch %d", preis - d.diamanten), 1214, 542, 30, {255, 176, 150, 255}, 2);
    if (d.seitKauf < 1.4f) {  // gekauft: der Stein glänzt auf
        const float a = std::clamp(1.4f - d.seitKauf, 0.f, 1.f), x = 127 + float(d.wahl % 4) * 186, y = 218 + float(d.wahl / 4) * 178;
        for (int k = 0; k < 10; k++) {
            const float w_ = float(k) * .628f + d.seitKauf, r = 30 + 90 * std::min(1.f, d.seitKauf * 1.6f);
            DrawTexturePro(tZeichen, zei(3), {x + sinf(w_) * r - 13, y + cosf(w_) * r - 13, 26, 26}, {}, 0, mitA(WHITE, a));
        }
    }
    if (d.erklaert > 0) {  // Fips erklärt beim ersten Besuch, drei Seiten
        DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 170});
        DrawRectangleRounded({200, 150, 880, 400}, .1f, 8, {96, 62, 40, 255}), DrawRectangleRounded({206, 156, 868, 388}, .1f, 8, {255, 250, 232, 255});
        const Color T{72, 46, 40, 255};
        const char *kopf[3] = {"Ich bin Fips! Ich tausche Diamanten.", "Dafür gibt es Kraftsteine!", "Und mein bestes Geheimnis:"},
                   *fuss[3] = {"Gegner, Krüge, Truhen und Bosse haben welche.", "Kauft einen und legt ihn an. Er gehört dann allen Helden.", "Gleicher Stein, nah beieinander: Ihr leuchtet und seid stärker!"};
        const int n = std::clamp(d.erklaert, 1, 3) - 1;
        auto text = [&](const char* q, float x, float y, float g) { DrawTextEx(schrift, q, {x - MeasureTextEx(schrift, q, g, 0).x / 2, y}, g, 0, T); };
        text(kopf[n], 640, 182, 46), text(fuss[n], 640, 428, 32);
        if (n == 0)
            for (int a = 0; a < 3; a++) diaZeichen(a, 440 + float(a) * 200, 310, 36 + 8 * float(a)), text(TextFormat("%d", DIA_WERT[a]), 440 + float(a) * 200, 370, 40);
        else if (n == 1)
            for (int k = 0; k < KRAFTSTEINE; k++) ksZeichen(k, 640 + (float(k) - 3.5f) * 100, 320 + 6 * sinf(zeit * 3 + float(k)), 36);
        else {
            for (int v = 0; v < 2; v++) {
                const float x = 640 + (v ? 90.f : -90.f);
                DrawCircleV({x, 330}, 62 + 4 * sinf(zeit * 4), mitA(KSF[1], .35f)), DrawCircleV({x, 352}, 30, SPF[v]), DrawCircleV({x, 312}, 24, {255, 220, 190, 255}), ksZeichen(1, x, 262, 20);
            }
            for (int k = 0; k < 4; k++) DrawTexturePro(tZeichen, zei(3), {640 - 40 + float(k) * 22 - 12, 318 + 8 * sinf(zeit * 5 + float(k)), 24, 24}, {}, 0, WHITE);
        }
        viewTasten("A weiter", 640, 486, 36, WHITE);
        for (int k = 0; k < 3; k++) DrawCircleV({1000 + float(k) * 22, 512}, k == n ? 7 : 4, {150, 104, 84, 255});
    }
}
void viewErnte(int geerntet, int kasse, float zeit) {
    if (geerntet <= 0) return;
    const int n = int(float(geerntet) * std::clamp((zeit - .8f) / 1.2f, 0.f, 1.f));  // zählt hoch
    const std::string t = "+" + std::to_string(n), g = "Kasse: " + std::to_string(kasse);
    DrawRectangleRounded({1030, 14, 230, 84}, .3f, 8, {40, 30, 62, 235});
    diaZeichen(0, 1062, 40, 13), diaZeichen(1, 1084, 48, 11), viewText(t.c_str(), 1106, 18, 42, {170, 255, 180, 255}), viewText(g.c_str(), 1145, 66, 24, {225, 220, 240, 255}, 1);
}
