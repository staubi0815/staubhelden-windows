// Rüstkammer: das Zelt im Dorf und die Seite, auf der sich alle gleichzeitig ausrüsten. Plan in docs/RUESTKAMMER.md. Teil von view.cpp.
#pragma once
static void uhr();
static void kammerLage(const Welt& w) {  // im Dorf: Zelt mit Kleiderschrank, Waffenständer und Truhe, davor die Übungspuppen
    const V2 o = w.plan.kammer;
    stelle(T_RK_ZELT, o, 0, 0, 1);
    stelle(T_SCHRANK, o + V2{-1.25f, -.5f}, 0, .06f, .82f);
    stelle(T_RK_STAENDER, o + V2{1.2f, -.45f}, 0, -.1f, .98f);
    stelle(T_TRUHE, o + V2{.02f, -.55f}, 0, 0, .55f), stelle(T_DECKEL, o + V2{.02f, -.55f}, 0, 0, .55f);
    for (size_t n = 0; n < w.plan.puppen.size(); n++) {
        const float t = float(w.puppen[n].ruhe), stoss = t < 40 ? expf(-t * .09f) : 0;  // wackelt nach jedem Treffer
        auto& l = stelle(T_RK_PUPPE, w.plan.puppen[n], 0, .25f * stoss * sinf(t * .7f), 1.08f, .22f * stoss * cosf(t * .55f));
        l.form[1] = 1 - .1f * stoss * fabsf(cosf(t * .5f));
    }
}
static void puppenZahl(const Welt& w) {  // so viel machte der letzte Schlag
    for (size_t n = 0; n < w.plan.puppen.size(); n++) {
        const auto& q = w.puppen[n];
        if (q.schlag <= 0) continue;
        const Vector2 m = bildOrt({w.plan.puppen[n].x, 0, w.plan.puppen[n].z + .55f}, kam);
        const std::string t = TextFormat("%d", int(std::lround(q.schlag * 10)));
        const float b = MeasureTextEx(schrift, t.c_str(), 30, 0).x, a = std::min(1.f, float(4 * TAKT - q.ruhe) / 25);
        DrawRectangleRounded({m.x - b / 2 - 12, m.y, b + 24, 36}, .5f, 8, mitA({40, 30, 62, 220}, a));
        viewText(t.c_str(), m.x, m.y + 2, 30, mitA({255, 238, 170, 255}, a), 1);
    }
}
static void kaSchloss(float x, float y, float g) { DrawTexturePro(tWelt, wfeld(11), {x - g / 2, y - g / 2, g, g}, {}, 0, WHITE); }
constexpr int S_GOLD = 48;
static const char* const GOLDNAME[GOLDTEILE] = {"Goldene Schuhe", "Goldene Handschuhe", "Goldene Rüstung", "Goldener Helm", "Goldene Waffe"};
static const char* const GOLDTUT[GOLDTEILE] = {"Du läufst ein bisschen schneller", "Du befreist Freunde schneller", "Ein halbes Herz mehr", "Ein halbes Herz mehr", "Du schlägst ein bisschen stärker"};
static void kaFeld(const KammerPlatz& p, const KammerBild& d, int i, float x, float y, float zeit) {
    const Color F = SPF[i], still{190, 182, 212, 255};
    DrawRectangleRounded({x, y, 292, d.nurWaffe ? 176.f : 350.f}, .08f, 8, {40, 30, 62, 238}), DrawRectangleRounded({x, y, 292, 10}, 1, 6, F);
    if (!p.dabei) return viewText("frei", x + 146, y + (d.nurWaffe ? 70 : 150), 30, {120, 110, 150, 255}, 1);
    viewText(HN[p.held], x + 14, y + 13, 31, WHITE);
    if (p.computer) viewText("Computer", x + 278, y + 18, 23, still, 2);
    else if (p.fertig) viewText("Fertig!", x + 278, y + 15, 28, {160, 255, 160, 255}, 2);
    else if (!d.nurWaffe)  // was der Held schon gelernt hat, der Rest wartet noch
        for (int n = 0; n < LERNEN; n++) DrawTexturePro(tSymbol, sym(wgZeichen(LERNT[p.held][n])), {x + 128 + float(n) * 26, y + 16, 25, 25}, {}, 0, n < d.gelernt ? WHITE : Color{120, 110, 160, 70});
    static const char* const NAME[5] = {"Waffe", "Kraftsteine", "Rucksack", "Kostüm", "Gold"};
    const int zeilen = d.nurWaffe ? 1 : d.goldDa ? 5 : 4;
    const float hoch = zeilen == 5 ? 46.f : 57.f;
    const bool eng = zeilen == 5;
    Spieler q;
    q.held = Held(p.held), q.gelernt = true;
    const bool tamo = q.held == Held::Schnitzer;
    std::string kopf, was;
    for (int z = 0; z < zeilen; z++) {
        const float zy = y + 50 + float(z) * hoch;
        const bool hier = z == p.zeile && !p.fertig && !p.computer;
        if (hier) DrawRectangleRounded({x + 6, zy, 280, hoch - 2}, .25f, 8, mitA(F, .5f));
        const Color c = p.computer ? mitA(WHITE, .5f) : WHITE;
        auto rahmen = [&](float mx, float my, float r, bool drin, bool zeiger) {  // hell umrandet: ist angelegt. Pulsiert: hier steht der Zeiger
            if (drin) DrawCircleV({mx, my}, r + 3, {255, 220, 96, 255}), DrawCircleV({mx, my}, r, {72, 56, 110, 255});
            if (zeiger && hier) DrawRing({mx, my}, r + 4, r + 7 + 1.5f * sinf(zeit * 6), 0, 360, 24, WHITE);
        };
        viewText(NAME[z], x + 14, zy + (eng ? 0 : 2), eng ? 16 : 18, hier ? WHITE : still);
        const float my = zy + (eng ? 30.f : 34.f), rk = eng ? 11.f : 14.f, wy = zy + (hoch - 1) / 2;
        if (z == 0) {
            for (int n = 0; n < 3; n++) {
                const float mx = x + 128 + float(n) * 56, g = (!tamo && n == p.waffe ? 42.f : 34.f) * (zeilen == 5 ? .84f : 1.f);
                q.wahl = n;
                rahmen(mx, wy, zeilen == 5 ? 18 : 22, tamo || n == p.waffe, !tamo && n == p.waffe);
                const bool auf = tamo || n < p.waffen;
                DrawTexturePro(tSymbol, sym(symbolWahl(q)), {mx - g / 2, wy - g / 2, g, g}, {}, 0, auf ? c : mitA(WHITE, .25f));
                if (!auf) kaSchloss(mx + 9, wy + 10, 26);
            }
            if (hier || d.nurWaffe) {
                kopf = tamo ? "Alle drei Totems" : WEG[p.held][p.waffe].name;
                was = tamo ? viewArt[i] == 2 ? "Wechsle sie im Spiel\nmit SL" : "Wechsle sie im Spiel mit dem\nSteuerkreuz hoch und runter" : WEG[p.held][p.waffe].was;
                if (d.nurWaffe && p.verbraucht) was = "Einmal je Level, das war es\nschon. Im Dorf geht es wieder";
            }
        } else if (z == 1) {
            if (!d.plaetze) {
                kaSchloss(x + 128, zy + 28, 32), viewText("ab dem Sterntor", x + 150, zy + 18, 22, still);
                if (hier) kopf = "Kraftsteine", was = "Hinter dem Sterntor verkauft\nFips sie im Dorf";
            } else {
                int da = 0;
                for (int n = 0; n < KRAFTSTEINE; n++) {
                    const bool hat = d.stufe[size_t(n)] > 0, drin = std::find(p.traegt.begin(), p.traegt.end(), n) != p.traegt.end();
                    da += hat;
                    rahmen(x + 24 + float(n) * 35, my + 1, rk, drin, n == p.stein);
                    ksZeichen(n, x + 24 + float(n) * 35, my + 1, eng ? 9 : 11, hat);
                }
                if (hier) {
                    const int s = d.stufe[size_t(p.stein)];
                    kopf = KS_NAMEN[p.stein], was = s ? KSTUT[p.stein][s - 1] : "Den gibt es bei Fips im Laden";
                    was += TextFormat("\n%d von %d Plätzen belegt", int(std::count_if(p.traegt.begin(), p.traegt.end(), [](int t) { return t >= 0; })), d.plaetze);
                }
            }
        } else if (z == 2) {
            for (int n = 0; n < ITEMS; n++) {
                const float mx = x + 28 + float(n) * 47;
                const bool drin = p.mit[0] == n || p.mit[1] == n;
                rahmen(mx, my + (eng ? 0 : 2), rk, drin, n == p.item);
                DrawTexturePro(tSymbol, sym(S_ITEM + n), {mx - rk, my - (eng ? 11 : 12), 2 * rk, 2 * rk}, {}, 0, p.tasche[size_t(n)] ? c : mitA(WHITE, .3f));
                viewText(TextFormat("%d", p.tasche[size_t(n)]), mx + 13, my + 3, 19, p.tasche[size_t(n)] ? WHITE : still, 1);
            }
            if (hier) kopf = ITEM_NAMEN[p.item], was = std::string(ITEM_WAS[p.item]) + "\n" + (p.mit[0] == p.item || p.mit[1] == p.item ? "Kommt mit" : "Bleibt in der Truhe");
        } else if (z == 3) {
            for (int n = 0; n <= KOSTUEME; n++) {
                const float mx = x + 24 + float(n) * 24.4f;
                DrawCircleV({mx, my + 1}, n == p.kostuem ? (eng ? 11 : 12) : 9, !d.frei[size_t(n)] ? Color{84, 76, 116, 255} : n == p.kostuem ? Color{255, 220, 96, 255} : Color{214, 204, 240, 255});
                if (!d.frei[size_t(n)]) viewText("?", mx, my - 9, 19, {170, 160, 200, 255}, 1);
            }
            if (hier) kopf = KLEID[p.held][p.kostuem], was = "Welche es gibt, steht im\nHauptmenü unter „Erfolge\"";
        } else {
            for (int n = 0; n < GOLDTEILE; n++) {
                const float mx = x + 90 + float(n) * 44;
                const bool da = d.goldDa >> n & 1;
                rahmen(mx, wy, 16, p.gold >> n & 1, n == p.teil);
                DrawTexturePro(tSymbol, sym(S_GOLD + n), {mx - 15, wy - 15, 30, 30}, {}, 0, da ? c : Color{70, 62, 104, 160});
            }
            if (hier) {
                const bool da = d.goldDa >> p.teil & 1;
                kopf = GOLDNAME[p.teil], was = p.gold == GOLD_ALLE ? "Alle fünf: Die Rüstung ist erwacht!\nAngezogen, A zieht aus" : da ? std::string(GOLDTUT[p.teil]) + (p.gold >> p.teil & 1 ? "\nAngezogen, A zieht aus" : "\nAusgezogen, A zieht an") : TextFormat("Wartet in den Wolken,\nin Level W-%d", p.teil + 1);
            }
        }
    }
    const float u = y + (d.nurWaffe ? 108 : 281);
    if (p.fertig && kopf.empty()) return viewText("Auf geht's!", x + 146, u + 14, 32, {160, 255, 160, 255}, 1);
    if (kopf.empty()) return;
    const auto t = was.find('\n');
    wgMitte(kopf.c_str(), x + 146, u, 25, 272, {255, 226, 110, 255});
    wgMitte(was.substr(0, t).c_str(), x + 146, u + 24, 20, 272, {255, 244, 200, 255});
    if (t != std::string::npos) wgMitte(was.substr(t + 1).c_str(), x + 146, u + 43, 20, 272, {255, 244, 200, 255});
}
static void kaBuehne() {  // leere Bühne im Dorf, die Kamera von vorn
    auf.clear(), baender.clear(), eff.clear(), worte.clear();
    rucksackLeer(), meldungZeit = 0;
    kam.up = {0, 1, 0}, kam.target = {0, -.95f, 1.2f}, kam.position = {0, 5.6f, 19.4f};
}
static void kaFigurAn(int i, int held, int waffe, int kostuem, const char* tut, float zeit, float hoch, V2 wo, V2 blick, int gold = 0, float glanz = 0) {
    auto& f = held == int(Held::Ritter) && waffe ? fig[5 + waffe] : figurVon(held);
    static int alt[4] = {-1, -1, -1, -1};
    const int jetzt = held * 4 + (held == int(Held::Ritter) ? waffe : 0);
    if (alt[i] != jetzt) bSp[i].anim = -1, alt[i] = jetzt;
    pose(f, bSp[i], f.finde(tut), zeit * 24 + float(i) * 7, true);
    ein(f, bSp[i], wo, hoch, blick, 1.15f, {255, 216, 112, 255}, glanz, kostuem).gold = gold;
}
static void kaFigur(int i, int held, int waffe, int kostuem, const char* tut, float zeit, float hoch, int gold = 0, float glanz = 0) {
    kaFigurAn(i, held, waffe, kostuem, tut, zeit, hoch, {-6.2f + float(i) * 4.13f, 1.4f}, {0, 1}, gold, glanz);
}
static void kaSzene(const Einstellung& e, const std::function<void()>& mehr = {}) {
    lagen.clear(), uhr(), lampenZahl = 0;
    if (mehr) mehr();
    const float war = front[SCHLEIER - 1];
    front[SCHLEIER - 1] = 60;
    szene(nullptr, e);
    front[SCHLEIER - 1] = war, kMitte = {};
}
void viewKammer(const KammerBild& d, const Einstellung& e, float zeit) {
    if (d.nurWaffe) {  // aus der Pause heraus, das Level bleibt dahinter stehen
        DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 150});
        viewText("Waffe tauschen", 640, 150, 76, {255, 238, 170, 255}, 1);
        viewText(d.arenaPause ? "Vor dem Portal so oft ihr wollt" : "Jeder einmal je Level", 640, 236, 32, WHITE, 1);
    } else {
        kaBuehne();
        for (int i = 0; i < 4; i++)
            if (const auto& p = d.p[size_t(i)]; p.dabei) kaFigur(i, p.held, p.waffe, p.kostuem, p.fertig ? "Cheer" : "Idle", zeit, 0, p.gold);
        kaSzene(e);
        DrawRectangle(0, 0, 1280, 92, {40, 30, 62, 205}), DrawRectangle(0, 682, 1280, 38, {40, 30, 62, 225});
        viewText("Rüstkammer", 640, 2, 54, {255, 238, 170, 255}, 1);
        viewTasten("Hoch, runter: Zeile      Links, rechts: aussuchen      A anlegen, ablegen      B fertig", 640, 686, 27, WHITE, 1);
        viewText("Zusammen stark:  Eis + Schlag      Feuer + Bombe      Netz + Pfeil      Haut alle auf Tamos Totems!", 640, 58, 25, {255, 226, 130, 255}, 1);
    }
    for (int i = 0; i < 4; i++) kaFeld(d.p[size_t(i)], d, i, 16 + float(i) * 312, d.nurWaffe ? 296.f : 326.f, zeit);
    if (d.nurWaffe) viewTasten("Links, rechts: aussuchen      B fertig", 640, 500, 32, WHITE, 1);
}
// Alle fünf Teile sind da. Erst zittert die Rüstung und zieht Goldstaub an, dann ein Blitz, und alle schweben im Licht
static void kaErwacht(const LernBild& d, const Einstellung& e, float zeit) {
    constexpr float BLITZ = 2.2f;
    const float da = std::clamp((zeit - BLITZ) * 1.4f, 0.f, 1.f), hoch = da * da * (3 - 2 * da);
    kaBuehne();
    kam.target = {0, 1.9f - .25f * hoch, 1.2f}, kam.position = {0, 3.6f, 18.2f - 1.2f * hoch};  // näher und tiefer als in der Kammer: Sie sind die Hauptsache
    for (int i = 0; i < 4; i++) {
        if (d.held[size_t(i)] < 0) continue;
        const float ruhig = zeit < BLITZ ? zeit * .4f + .012f * sinf(zeit * 50) * std::min(1.f, zeit) : zeit;
        kaFigur(i, d.held[size_t(i)], d.waffe[size_t(i)], d.kostuem[size_t(i)], zeit < BLITZ ? "Idle" : "Cheer", ruhig, hoch * (.75f + .16f * sinf(zeit * 2 + float(i))), GOLD_ALLE,
                zeit < BLITZ ? .5f * zeit / BLITZ : .16f + .8f * std::max(0.f, 1 - (zeit - BLITZ) * 1.1f) + .05f * sinf(zeit * 4));
        const V2 fuss{-6.2f + float(i) * 4.13f, 1.4f};
        for (int n = 0; n < 14; n++) {  // vorher zieht es den Goldstaub zu ihnen hin, danach steigt er auf
            const float u = fmodf(zeit * .55f + float(n) * .37f + float(i) * .11f, 1.f), a = float(n) * 2.4f + zeit * .8f, r = zeit < BLITZ ? 2.3f * (1 - u) + .35f : .5f + .5f * u;
            plus(FA::Funke, fuss + V2{r * sinf(a), r * cosf(a)}, zeit < BLITZ ? .3f + 1.1f * u : .2f + 3.2f * u, .26f * (zeit < BLITZ ? u : 1 - u) + .06f, 2, n % 4 ? GOLDGELB : WHITE);
        }
        if (hoch > 0) plus(FA::Ring, fuss, .07f, 1.7f + .2f * sinf(zeit * 3 + float(i)), 2, GOLDGELB);
    }
    kaSzene(e);
    if (zeit > BLITZ && zeit < BLITZ + .7f) DrawRectangle(0, 0, 1280, 720, mitA({255, 244, 200, 255}, 1 - (zeit - BLITZ) / .7f));
    if (da <= 0) return;
    DrawRectangle(0, 0, 1280, 92, mitA({40, 30, 62, 205}, da)), DrawRectangle(0, 682, 1280, 38, mitA({40, 30, 62, 225}, da));
    viewText("Die goldene Rüstung erwacht!", 640, 8, 72, mitA({255, 226, 110, 255}, da), 1);
    static const char* const WAS[4][2] = {{"Drei Herzen mehr", "für jeden von euch"}, {"Sie hält viel ab", "Jeder vierte Treffer prallt ab"}, {"Stark und flink", "Mehr Kraft, schneller, standfest"}, {"Goldfunke", "Einmal je Kampf gleich wieder da"}};
    for (int n = 0; n < 4; n++) {
        const float t = std::clamp((zeit - BLITZ - .7f - float(n) * .35f) * 3, 0.f, 1.f), x = 16 + float(n) * 312, y = 536 + 50 * (1 - t) * (1 - t);
        if (t <= 0) continue;
        DrawRectangleRounded({x, y, 292, 126}, .14f, 8, mitA({40, 30, 62, 240}, t)), DrawRectangleRounded({x, y, 292, 8}, 1, 6, mitA({255, 206, 70, 255}, t));
        static const int SYM[4] = {S_GOLD + 2, S_GOLD + 3, S_GOLD + 4, S_GOLD + 1};
        DrawTexturePro(tSymbol, sym(SYM[n]), {x + 118, y + 12, 56, 56}, {}, 0, mitA(WHITE, t));
        wgMitte(WAS[n][0], x + 146, y + 66, 27, 272, mitA({255, 226, 110, 255}, t)), wgMitte(WAS[n][1], x + 146, y + 94, 21, 272, mitA({255, 244, 200, 255}, t));
    }
    if (zeit > 5) viewTasten("A weiter", 640, 686, 27, WHITE, 1);
}
// Nimbus ist befreit: Alle schweben auf ihren neuen Flügeln, er zieht hinter ihnen vorbei, und drei Karten zeigen, was sie bekommen
static void kaLohn(const LernBild& d, const Einstellung& e, float zeit) {
    kaBuehne();
    const float hoch = std::clamp(zeit * 1.2f - .5f, 0.f, 1.f), auf = std::clamp(zeit * 2 - 1.2f, 0.f, 1.f);
    kam.target = {0, 1.7f, 1.2f}, kam.position = {0, 3.6f, 17.6f};
    auto hoehe = [&](int i) { return hoch * (.8f + .2f * sinf(zeit * 2 + float(i))); };
    for (int i = 0; i < 4; i++) {
        if (d.held[size_t(i)] < 0) continue;
        kaFigur(i, d.held[size_t(i)], d.waffe[size_t(i)], d.kostuem[size_t(i)], "Cheer", zeit, hoehe(i), viewGold[i]);
    }
    kaSzene(e, [&] {
        for (int i = 0; i < 4; i++)
            if (d.held[size_t(i)] >= 0) lohnFluegel({-6.2f + float(i) * 4.13f, 1.4f}, hoehe(i), {0, 1}, auf, zeit * 60 + float(i) * 9, 1.2f);
        stelle(T_NI_GANZ_M, {-26 + 5.5f * std::min(zeit, 5.f) + .4f * std::max(0.f, zeit - 5), -13}, .6f + .5f * sinf(zeit), PI / 2 - .45f, 2.3f, .05f * sinf(zeit * 1.3f));
    });
    DrawRectangle(0, 0, 1280, 92, {40, 30, 62, 205}), DrawRectangle(0, 682, 1280, 38, {40, 30, 62, 225});
    viewText("Danke, sagt Nimbus!", 640, 8, 72, {150, 214, 255, 255}, 1);
    static const char* const WAS[3][3] = {{"Die Walpfeife", "Einmal je Level kommt Nimbus", "Sucht sie im Rucksack"}, {"Wolkenflügel", "B gedrückt halten", "Dann schwebt ihr sanft hinab"}, {"Euer Denkmal", "Vier Helden aus Gold", "Es steht jetzt im Dorf"}};
    static const int SYM[3] = {S_PFEIFE, S_FLUEGEL, S_DENKMAL};
    for (int n = 0; n < 3; n++) {
        const float t = std::clamp((zeit - 1.f - float(n) * .5f) * 3, 0.f, 1.f), x = 40 + float(n) * 410, y = 498 + 50 * (1 - t) * (1 - t);
        if (t <= 0) continue;
        DrawRectangleRounded({x, y, 380, 168}, .12f, 8, mitA({40, 30, 62, 240}, t)), DrawRectangleRounded({x, y, 380, 8}, 1, 6, mitA({150, 214, 255, 255}, t));
        DrawTexturePro(tSymbol, sym(SYM[n]), {x + 14, y + 38, 100, 100}, {}, 0, mitA(WHITE, t));
        wgMitte(WAS[n][0], x + 246, y + 26, 36, 250, mitA({255, 226, 110, 255}, t));
        if (n == 1) viewTasten(WAS[n][1], x + 246, y + 78, 24, mitA({255, 244, 200, 255}, t), 1);
        else wgMitte(WAS[n][1], x + 246, y + 78, 24, 250, mitA({255, 244, 200, 255}, t));
        wgMitte(WAS[n][2], x + 246, y + 112, 24, 250, mitA({255, 244, 200, 255}, t));
    }
    if (zeit > 4) viewTasten("A weiter", 640, 686, 27, WHITE, 1);
}
// Nach dem dritten Level jeder Welt: Alle freuen sich, und eine Karte sagt, was jetzt neu ist
void viewLernt(const LernBild& d, const Einstellung& e, float zeit) {
    if (d.erwacht) return kaErwacht(d, e, zeit);
    if (d.lohn) return kaLohn(d, e, zeit);
    kaBuehne();
    for (int i = 0; i < 4; i++)
        if (d.held[size_t(i)] >= 0) kaFigur(i, d.held[size_t(i)], d.waffe[size_t(i)], d.kostuem[size_t(i)], "Cheer", zeit, 0, viewGold[i]);
    kaSzene(e);
    if (d.gold >= 0) {  // ein Teil der goldenen Rüstung, es gehört allen
        const float g = std::clamp((zeit - .4f) * 2.5f, 0.f, 1.f), gr = 190 * g + 30 * sinf(g * PI) + 5 * sinf(zeit * 3);
        DrawRectangle(0, 0, 1280, 92, {40, 30, 62, 205}), DrawRectangle(0, 682, 1280, 38, {40, 30, 62, 225});
        viewText((std::string(GOLDNAME[d.gold]) + "!").c_str(), 640, 8, 72, {255, 226, 110, 255}, 1);
        DrawRectangleRounded({250, 404, 780, 252}, .12f, 8, {40, 30, 62, 240}), DrawRectangleRounded({250, 404, 780, 10}, 1, 6, {255, 206, 70, 255});
        for (int n = 0; n < 12; n++) {
            const float a = float(n) * PI / 6 + zeit * .5f;
            DrawTriangle({384, 532}, {384 + 150 * g * sinf(a + .12f), 532 + 116 * g * cosf(a + .12f)}, {384 + 150 * g * sinf(a - .12f), 532 + 116 * g * cosf(a - .12f)}, {255, 226, 110, 60});
        }
        DrawTexturePro(tSymbol, sym(S_GOLD + d.gold), {384 - gr / 2, 532 - gr / 2, gr, gr}, {}, 0, WHITE);
        viewText(GOLDTUT[d.gold], 500, 432, 34, {255, 244, 200, 255});
        viewText("Es passt allen fünf Helden. An und", 500, 486, 28, WHITE), viewText("ausziehen könnt ihr es in der Rüstkammer.", 500, 518, 28, WHITE);
        int alle = 0;
        for (int n = 0; n < GOLDTEILE; n++) alle += viewGold[4] >> n & 1, DrawTexturePro(tSymbol, sym(S_GOLD + n), {500 + float(n) * 62, 572, 54, 54}, {}, 0, viewGold[4] >> n & 1 ? WHITE : Color{70, 62, 104, 200});
        viewText(TextFormat("%d von 5", alle), 830, 584, 32, {255, 226, 110, 255});
        if (zeit > 2) viewTasten("A weiter", 640, 686, 27, WHITE, 1);
        return;
    }
    int da = 0, wer = 0;
    for (int h : d.held)
        if (h >= 0) da++, wer = h;
    DrawRectangle(0, 0, 1280, 92, {40, 30, 62, 205}), DrawRectangle(0, 682, 1280, 38, {40, 30, 62, 225});
    viewText(da == 1 ? (std::string(HN[wer]) + " hat etwas gelernt!").c_str() : "Ihr habt etwas gelernt!", 640, 8, 72, {255, 238, 170, 255}, 1);
    if (zeit > 2) viewTasten("A weiter", 640, 686, 27, WHITE, 1);
    for (int i = 0; i < 4; i++) {
        const int h = d.held[size_t(i)];
        if (h < 0) continue;
        const float t = std::clamp((zeit - .5f - float(i) * .25f) * 3, 0.f, 1.f), x = 16 + float(i) * 312, y = 344 + 60 * (1 - t) * (1 - t);
        if (t <= 0) continue;
        DrawRectangleRounded({x, y, 292, 318}, .1f, 8, mitA({40, 30, 62, 240}, t)), DrawRectangleRounded({x, y, 292, 10}, 1, 6, mitA(SPF[i], t));
        Spieler q;
        q.held = Held(h);
        const Kann k = LERNT[h][std::clamp(d.nr, 0, LERNEN - 1)];
        const auto& T = wgKann(q, int(k));
        const float g = 132 + 26 * std::max(0.f, sinf(std::clamp((zeit - .8f - float(i) * .25f) * 5, 0.f, PI))) + 4 * sinf(zeit * 3);
        viewText(HN[h], x + 146, y + 16, 30, mitA(WHITE, t), 1);
        DrawTexturePro(tSymbol, sym(wgZeichen(k)), {x + 146 - g / 2, y + 116 - g / 2, g, g}, {}, 0, mitA(WHITE, t));
        wgMitte(T.name, x + 146, y + 184, 36, 272, mitA({255, 226, 110, 255}, t));
        wgMitte(T.was, x + 146, y + 226, 22, 272, mitA({255, 244, 200, 255}, t));
        for (int n = 0; n < LERNEN; n++) DrawTexturePro(tSymbol, sym(wgZeichen(LERNT[h][n])), {x + 26 + float(n) * 41, y + 266, 36, 36}, {}, 0, n <= d.nr ? mitA(WHITE, t) : Color{120, 110, 160, 70});  // und das kommt noch
    }
}
