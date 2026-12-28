// „Wie war das?“: drei große Gesichter nach einem geschafften Minispiel oder Boss. Teil von view.cpp, Ablauf in main.cpp
static void gesicht(Vector2 m, float r, int art, float leben) {  // art: 0 lacht, 1 geht so, 2 traurig. leben: 0 ruhig bis 1 hüpft
    const Color farbe[3] = {{255, 214, 80, 255}, {250, 186, 104, 255}, {128, 170, 236, 255}}, dunkel{56, 36, 66, 255};
    const Color haut = farbe[art];
    DrawCircleV({m.x + r * .05f, m.y + r * .09f}, r * 1.04f, {20, 14, 34, 120});
    DrawCircleV(m, r * 1.05f, dunkel);
    DrawCircleV(m, r * .97f, haut);
    DrawEllipse(int(m.x - r * .3f), int(m.y - r * .5f), r * .42f, r * .22f, {255, 255, 255, 70});
    const float auge = r * .13f, ax = r * .34f, ay = m.y - r * .2f;
    for (float s : {-1.f, 1.f}) {
        const Vector2 a{m.x + s * ax, ay};
        if (art == 0 && leben > .5f) DrawRing({a.x, a.y + auge * .6f}, auge * .95f, auge * 1.55f, 180, 360, 20, dunkel);  // kneift vor Lachen die Augen zu
        else {
            DrawEllipse(int(a.x), int(a.y), auge, auge * 1.35f, dunkel);
            DrawCircleV({a.x - auge * .3f, a.y - auge * .5f}, auge * .36f, WHITE);
        }
        if (art == 2) DrawLineEx({a.x - s * r * .16f, a.y - r * .34f}, {a.x + s * r * .15f, a.y - r * .22f}, r * .07f, dunkel);
    }
    if (art != 1)
        for (float s : {-1.f, 1.f}) DrawCircleV({m.x + s * r * .62f, m.y + r * .12f}, r * .14f, art ? Color{104, 140, 214, 160} : Color{255, 140, 110, 170});
    if (art == 0) {
        DrawCircleSector({m.x, m.y + r * .16f}, r * .52f, 0, 180, 32, dunkel);
        DrawCircleSector({m.x, m.y + r * .21f}, r * .42f, 0, 180, 32, {170, 50, 66, 255});
        DrawCircleSector({m.x, m.y + r * .5f}, r * .2f, 0, 360, 24, {244, 124, 130, 255});
        DrawRectangleRounded({m.x - r * .36f, m.y + r * .2f, r * .72f, r * .11f}, .5f, 6, WHITE);
    } else if (art == 1)
        DrawRectangleRounded({m.x - r * .36f, m.y + r * .36f, r * .72f, r * .1f}, 1, 8, dunkel);
    else {
        DrawRing({m.x, m.y + r * .72f}, r * .31f, r * .42f, 205, 335, 28, dunkel);
        const float fall = fmodf(leben * 1.7f, 1.f);  // eine Träne
        DrawCircleV({m.x + r * .5f, m.y + r * (.06f + .34f * fall)}, r * .09f, {214, 238, 255, 235});
        DrawTriangle({m.x + r * .5f, m.y + r * (-.12f + .34f * fall)}, {m.x + r * .42f, m.y + r * (.03f + .34f * fall)}, {m.x + r * .58f, m.y + r * (.03f + .34f * fall)}, {214, 238, 255, 235});
    }
}
void smileyTakt(SmileyBild& b, const std::array<V2, 4>& weg, const std::array<bool, 4>& sofort, float dt) {
    for (size_t i = 0; i < 4; i++) {
        if (!b.dabei[i]) continue;
        const float l = laenge(weg[i]);
        b.laeuft[i] = l > .3f;
        if (b.laeuft[i]) {
            b.blick[i] = weg[i] * (1 / l);
            b.ort[i] = b.ort[i] + b.blick[i] * (7.f * std::min(l, 1.f) * dt);
            b.ort[i] = {std::clamp(b.ort[i].x, -9.f, 9.f), std::clamp(b.ort[i].z, -1.6f, 4.6f)};
        }
        for (size_t k = 0; k < 4; k++)  // zu zweit im Kreis stehen sie nebeneinander
            if (const V2 d = b.ort[i] - b.ort[k]; k != i && b.dabei[k] && laenge(d) < .95f) b.ort[i] = b.ort[i] + (laenge(d) > .01f ? norm(d) : V2{i > k ? 1.f : -1.f, 0}) * (3 * dt);
        int hier = -1;
        for (int k = 0; k < 3; k++)
            if (laenge(b.ort[i] - smKreis(k)) < SM_WEIT) hier = k;
        if (hier != b.wahl[i]) b.wahl[i] = hier, b.steht[i] = 0;
        if (hier >= 0) b.steht[i] = sofort[i] ? SM_STEHT : std::min(SM_STEHT, b.steht[i] + dt);
        b.fertig[i] = hier >= 0 && b.steht[i] >= SM_STEHT;
    }
}
void viewSmiley(const SmileyBild& b, const Einstellung& e, float zeit) {
    static const char* WAS[3] = {"Toll!", "Geht so", "Nicht schön"};
    static const Color FARBE[3] = {{255, 214, 80, 255}, {250, 176, 104, 255}, {128, 170, 236, 255}};
    kaBuehne();
    kam.target = {0, .4f, -.9f}, kam.position = {0, 14.5f, 17};
    int hier[3]{}, fest[3]{}, rest = 0;
    for (size_t i = 0; i < 4; i++) {
        if (!b.dabei[i]) continue;
        rest += !b.fertig[i];
        if (b.wahl[i] >= 0) hier[b.wahl[i]]++, fest[b.wahl[i]] += b.fertig[i];
        kaFigurAn(int(i), b.held[i], b.waffe[i], viewKostuem[i], b.laeuft[i] ? "Running_A" : b.fertig[i] && b.wahl[i] < 2 ? "Cheer" : "Idle", zeit * (b.laeuft[i] ? 1.4f : 1.f), 0, b.ort[i], b.blick[i], viewGold[i]);
        plus(FA::Ring, b.ort[i], .06f, 2.2f, 2, SPF[i]);
    }
    for (int k = 0; k < 3; k++)
        for (int n = 0; n < 4; n++) plus(FA::Ring, smKreis(k), .05f, 3.4f * SM_WEIT * (1 - .13f * float(n)) * (hier[k] ? 1.04f : 1.f + .02f * sinf(zeit * 4)), 2, mitA(fest[k] ? Color{120, 220, 130, 255} : FARBE[k], n ? .5f : 1.f));
    kaSzene(e);
    for (int k = 0; k < 3; k++) {  // über jedem Kreis schwebt sein Gesicht
        const V2 o = smKreis(k);
        const Vector2 m = GetWorldToScreenEx({o.x * 1.04f, 2.6f, o.z - 4.6f}, kam, 1280, 720);
        const float hopst = fest[k] ? std::fabs(sinf(zeit * 7)) * 9 : 3 * sinf(zeit * 2 + float(k)), r = hier[k] ? 74.f : 64.f;
        if (hier[k]) DrawCircleGradient({m.x, m.y - hopst}, r * 1.42f, {255, 240, 170, 130}, {255, 240, 170, 0});
        gesicht({m.x, m.y - hopst}, r, k, k == 2 ? zeit * .6f : fest[k] ? 1.f : 0.f);
        viewText(WAS[k], m.x, m.y + 70, 36, hier[k] ? Color{255, 238, 170, 255} : WHITE, 1);
    }
    for (size_t i = 0; i < 4; i++) {  // über jedem Helden sein Zeichen, im Kreis läuft der Ring voll
        if (!b.dabei[i]) continue;
        const Vector2 m = GetWorldToScreenEx({b.ort[i].x, 2.75f, b.ort[i].z}, kam, 1280, 720);
        if (b.wahl[i] >= 0 && !b.fertig[i]) DrawRing(m, 25, 33, -90, -90 + 360 * b.steht[i] / SM_STEHT, 40, {255, 238, 150, 255});
        if (b.fertig[i]) DrawCircleV(m, 30, {84, 170, 96, 255});
        spielerForm(int(i), m.x, m.y, 20);
    }
    DrawRectangle(0, 0, 1280, 112, {40, 30, 62, 215}), DrawRectangle(0, 664, 1280, 56, {40, 30, 62, 225});
    viewText("Wie war das?", 640, 2, 62, {255, 238, 170, 255}, 1);
    viewText(b.art ? SPIELTITEL[b.art] : "Der Kampf gegen den Boss", 640, 70, 30, {200, 192, 220, 255}, 1);
    if (rest) viewText("Lauft in den Kreis, der passt, und bleibt kurz stehen", 640, 670, 34, WHITE, 1);
    else viewText("Danke!", 640, 668, 38, {190, 255, 200, 255}, 1);
    DrawRectangleRounded({390, 707, 500, 7}, 1, 6, {92, 76, 122, 255});  // danach geht es von allein weiter
    DrawRectangleRounded({390, 707, 500 * std::clamp(b.uebrig, .02f, 1.f), 7}, 1, 6, {190, 176, 224, 255});
    if (zeit < .3f) DrawRectangle(0, 0, 1280, 720, {30, 22, 50, uint8_t(255 * (1 - zeit / .3f))});  // weich hinüber auf die Bühne
}
