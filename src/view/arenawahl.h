// Die Arena im Menü: 31 Wellen am Stück, sechs Karten und der Endboss. Von vorn oder dort weiter, wo ihr aufgehört habt. Und die Schlussseite. Teil von view.cpp
static const struct { const char *titel, *boss; } RUNDEN[6] = {
    {"Die Wiese", "Kettenkarl"}, {"Der Flüsterwald", "Schleimkönig"}, {"Der Glitzersee", "Brummelyeti"},
    {"Das Burgtor", "Hammerhans"}, {"Der Staubsaal", "Bert & Knochenritter"}, {"Die goldene Arena", "Goldritter"}};
static void arenaHimmel(float zeit) {
    ClearBackground({58, 44, 96, 255});
    for (int i = 0; i < 40; i++) {
        const float x = float((i * 337) % 1280), y = fmodf(i * 173.f - zeit * (8 + i % 5 * 3) + 72000, 760) - 20;
        DrawCircleV({x + 12 * sinf(zeit * .6f + i), y}, 2.f + i % 3, {190, 160, 240, uint8_t(36 + 18 * (i % 3))});
    }
}
void viewArena(int best, int weiter, int leben, Stufe s, float zeit, bool kammer) {
    static Texture2D bilder{};  // tools/spielbilder.py: sechs Bilder, drei nebeneinander
    if (!bilder.id) bilder = lade("runden.png");
    arenaHimmel(zeit);
    viewText("Das Staubturnier", 640, 6, 62, {255, 238, 170, 255}, 1);
    viewText(best ? TextFormat(best >= 31 ? "Euer Rekord auf %s: %d Wellen. Unglaublich!" : "Euer Rekord auf %s: %d Wellen", SN[int(s)], best) : "31 Wellen am Stück, dazwischen Spaß-Level. Wie weit kommt ihr?", 640, 72, 32,
             {225, 220, 240, 255}, 1);
    constexpr float B = 372, H = 209;
    const int hier = weiter > 0 ? std::min(5, (weiter - 1) % 31 / 5) : 0;
    for (int i = 0; i < 6; i++) {  // so sieht der Weg aus: Karte für Karte
        const bool da = i == 0 || best >= i * 5, fertig = best >= i * 5 + 5;
        const float x = 640 + (i % 3 - 1) * 402.f, y = 230 + float(i / 3) * 236;
        const Rectangle r{x - B / 2, y - H / 2, B, H};
        if (weiter > 0 && i == hier) DrawRectangleRounded({r.x - 8, r.y - 8, B + 16, H + 16}, .1f, 8, {255, 214, 90, uint8_t(205 + 50 * sinf(zeit * 4))});
        DrawRectangleRounded({r.x - 4, r.y - 4, B + 8, H + 8}, .08f, 8, {40, 30, 62, 255});
        if (bilder.id) DrawTexturePro(bilder, {float(i % 3) * 384, float(i / 3) * 216, 384, 216}, r, {}, 0, da ? WHITE : Color{96, 84, 128, 255});
        DrawRectangleRec({r.x, r.y, B, 38}, {40, 30, 62, 215});
        viewText(TextFormat("Welle %d bis %d", i * 5 + 1, i * 5 + 5), x, r.y + 3, 30, da ? WHITE : Color{176, 166, 204, 255}, 1);
        DrawRectangleRec({r.x, r.y + H - 36, B, 36}, {40, 30, 62, 225});
        viewText(da ? TextFormat("%s: %s", RUNDEN[i].titel, RUNDEN[i].boss) : "Noch nie erreicht", x, r.y + H - 33, 26, da ? Color{225, 220, 240, 255} : Color{176, 166, 204, 255}, 1);
        if (fertig) {  // Haken
            DrawCircleV({r.x + B - 34, r.y + 66}, 23, {40, 30, 62, 255}), DrawCircleV({r.x + B - 34, r.y + 66}, 20, {110, 196, 110, 255});
            DrawLineEx({r.x + B - 44, r.y + 66}, {r.x + B - 36, r.y + 74}, 5, WHITE), DrawLineEx({r.x + B - 36, r.y + 74}, {r.x + B - 24, r.y + 57}, 5, WHITE);
        }
    }
    DrawRectangle(0, 594, 1280, 126, {40, 30, 62, 235});
    static const char* const V[STUFEN] = {"Ihr habt 3 Versuche extra", "Ihr habt 2 Versuche extra", "Ihr habt einen Versuch extra", "Ein einziger Versuch"};
    if (weiter > 0) {
        viewText(TextFormat("Gespeichert: weiter ab Welle %d, noch %d %s extra", weiter, leben, leben == 1 ? "Versuch" : "Versuche"), 640, 600, 32, {255, 222, 120, 255}, 1);
        viewTasten(TextFormat("A Weiter ab Welle %d      Y Neu ab Welle 1", weiter), 640, 638, 34, WHITE);
    } else {
        viewText(TextFormat("%s. Nach jeder fünften Welle wird gespeichert.", V[int(s)]), 640, 600, 32, {255, 222, 120, 255}, 1);
        viewTasten("A Los geht's!", 640, 638, 34, WHITE);
    }
    viewTasten(TextFormat("X %s%s      B zurück", SN[int(s)], !kammer ? "" : *viewHalbe ? "      R oder SR Rüstkammer" : "      R Rüstkammer"), 640, 680, 28, {225, 220, 240, 255});
}
void viewArenaErgebnis(const Welt& w, const Einstellung& e, float zeit, int best, int vorher) {
    viewZeichne(w, e, false);
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 60});
    const bool alles = w.gewonnen;
    const int n = alles ? w.arenaWellen() * (w.zyklus + 1) : w.arenaGeschafft();
    viewText("Das Staubturnier", 640, 16, 44, WHITE, 1);
    viewText(alles ? "Ihr seid die Helden der Arena!" : n >= 20 ? "Was für ein Kampf!" : "Gut gekämpft!", 640, 60, 78, {255, 238, 170, 255}, 1);
    DrawRectangleRounded({640 - 310, 166, 620, 236}, .12f, 8, {40, 30, 62, 225});
    const float zu = std::clamp(zeit * 1.2f, 0.f, 1.f);  // die Zahl zählt hoch
    viewText(TextFormat("%d", int(std::lround(float(n) * zu))), 640, 166, 110, {255, 214, 90, 255}, 1);
    viewText(n == 1 ? "Welle geschafft" : "Wellen geschafft", 640, 268, 34, WHITE, 1);
    const bool neu = best > vorher && n >= best;
    const float g = neu ? 38 + 3 * sinf(zeit * 6) : 32;
    viewText(neu ? "Neuer Rekord!" : TextFormat("Euer Rekord auf %s: %d", SN[int(w.stufe)], best), 640, 308, g, neu ? Color{160, 255, 160, 255} : Color{225, 220, 240, 255}, 1);
    viewText(TextFormat("%d Gegner weggepustet in %s", w.besiegt, uhrzeit(int(w.takt)).c_str()), 640, 356, 30, {225, 220, 240, 255}, 1);
    if (zeit > 1.5f) {
        if (alles) viewText("Traut ihr euch weiter? Ab jetzt hört es nicht mehr auf!", 640, 606, 32, {255, 222, 120, 255}, 1);
        viewTasten(alles ? TextFormat("A Weiter mit Welle %d      B Aufhören", n + 1) : "A Noch einmal      B zum Menü", 640, 652, 34, WHITE);
    }
}
