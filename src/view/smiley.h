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
void viewSmiley(const SmileyBild& b, float zeit) {
    const float auf = std::min(1.f, zeit / .22f), schub = (1 - auf) * (1 - auf) * 60;
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, uint8_t(150 * auf)});
    DrawRectangleRounded({130, 72 + schub, 1020, 566}, .1f, 10, {70, 52, 110, 245});
    DrawRectangleRounded({138, 80 + schub, 1004, 550}, .1f, 10, {40, 30, 62, 250});
    viewText("Wie war das?", 640, 90 + schub, 68, {255, 238, 170, 255}, 1);
    viewText(b.art ? SPIELTITEL[b.art] : "Der Kampf gegen den Boss", 640, 164 + schub, 32, {200, 192, 220, 255}, 1);
    static const char* WAS[3] = {"Toll!", "Geht so", "Nicht schön"};
    for (int k = 0; k < 3; k++) {
        int hier = 0, fest = 0;
        for (int i = 0; i < 4; i++) hier += b.dabei[size_t(i)] && b.wahl[size_t(i)] == k, fest += b.dabei[size_t(i)] && b.wahl[size_t(i)] == k && b.fertig[size_t(i)];
        const float x = 330 + float(k) * 310, hopst = fest ? std::fabs(sinf(zeit * 7)) * 9 : 0, r = hier ? 92.f : 80.f;
        const Vector2 m{x, 322 + schub - hopst};
        if (hier) DrawCircleGradient(m, r * 1.42f, {255, 240, 170, 110}, {255, 240, 170, 0});
        gesicht(m, r, k, k == 2 ? zeit * .6f : fest ? 1.f : 0.f);
        viewText(WAS[k], x, 428 + schub, 36, hier ? WHITE : Color{200, 192, 220, 255}, 1);
        for (int i = 0, n = 0; i < 4; i++) {  // wer dieses Gesicht meint, steht darunter
            if (!b.dabei[size_t(i)] || b.wahl[size_t(i)] != k) continue;
            const bool ja = b.fertig[size_t(i)];
            const float px = x + (float(n++) - float(hier - 1) / 2) * 62, py = 506 + schub - (ja ? 0 : std::fabs(sinf(zeit * 4 + float(i))) * 7);
            if (ja) DrawCircleV({px, py}, 31, {84, 170, 96, 255});
            spielerForm(i, px, py, ja ? 19.f : 21.f);
        }
    }
    int rest = 0;
    for (int i = 0; i < 4; i++) rest += b.dabei[size_t(i)] && !b.fertig[size_t(i)];
    if (rest) viewTasten("Links, rechts: aussuchen      A das ist es      B weiter", 640, 560 + schub, 32, WHITE);
    else viewText("Danke!", 640, 556 + schub, 38, {190, 255, 200, 255}, 1);
    DrawRectangleRounded({390, 612 + schub, 500, 8}, 1, 6, {92, 76, 122, 255});  // danach geht es von allein weiter
    DrawRectangleRounded({390, 612 + schub, 500 * std::clamp(b.uebrig, .02f, 1.f), 8}, 1, 6, {190, 176, 224, 255});
}
