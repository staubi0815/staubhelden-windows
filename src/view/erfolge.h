// „Erfolge" aus dem Menü: Kampagne, Minispiele und Wellen, je Stufe eine Spalte. Teil von view.cpp
const char* viewSpielTitel(int spiel) { return SPIELTITEL[spiel]; }
std::string viewRekord(int spiel, int wert) { return wert ? wertZeigt(spiel, wert) + (aufZeit(spiel) ? "" : std::string(" ") + wertWort(spiel, wert)) : ""; }
static void dunkel2d(const char* t, float x, float y, float gr, Color c) { DrawTextEx(schrift, t, {x - MeasureTextEx(schrift, t, gr, 0).x / 2, y}, gr, 0, c); }  // auf Gold: ohne den dunklen Rand von viewText
static void erfolgWellen(const ErfolgBild& b, float zeit) {
    for (int k = 0; k < STUFEN; k++) {
        const float y = 136 + float(k) * 134;
        const int n = b.wellen[size_t(k)], da = std::min(n, 31);
        DrawRectangleRounded({60, y, 1160, 122}, .16f, 8, {40, 30, 62, 225});
        viewText(SN[k], 88, y + 8, 44, STUFENFARBE[k]);
        viewText(n > 31 ? TextFormat("Welle %d, sogar noch weiter!", n) : n == 31 ? "Alle 31 Wellen geschafft!" : n ? TextFormat("Welle %d von 31 geschafft", n) : "Noch keine Welle", 1192, y + 14, 34, n ? WHITE : Color{160, 148, 192, 255}, 2);
        for (int i = 0; i < 31; i++) {  // jede fünfte ist ein Boss: größeres Feld
            const bool boss = i % 5 == 4 || i == 30, hat = i < da;
            const float x = 88 + float(i) * 35.6f, h = boss ? 40.f : 26.f, m = y + 86, puls = hat && i == da - 1 ? 2 + 2 * sinf(zeit * 4) : 0;
            DrawRectangleRounded({x - puls, m - h / 2 - puls, 31 + 2 * puls, h + 2 * puls}, .4f, 6, hat ? boss ? Color{255, 214, 90, 255} : STUFENFARBE[k] : Color{76, 62, 106, 255});
            if (boss && hat) dunkel2d(TextFormat("%d", i + 1), x + 15.5f, m - 13, 25, {74, 48, 20, 255});
            else if (boss) viewText(TextFormat("%d", i + 1), x + 15.5f, m - 13, 25, {170, 158, 202, 255}, 1);
        }
    }
}
static void erfolgKleider(const ErfolgBild& b, float zeit) {
    static Texture2D bilder{};  // tools/kleiderbilder.py: zehn Bilder, fünf nebeneinander
    if (!bilder.id) bilder = lade("kleider.png");
    static const char* const WIE[KOSTUEME] = {"Schafft den Schleimkönig", "Schafft den Flüsterwald", "Findet 6 Notenblätter", "Ein Level auf Hardcore", "30 Level auf Leicht", "30 Level auf Mittel", "30 Level auf Schwer", "30 Level auf Hardcore", "75 Sterne in Minispielen", "31 Wellen in der Arena"};
    for (int k = 0; k < KOSTUEME; k++) {
        const float x = 26 + float(k % 5) * 247, y = 80 + float(k / 5) * 298;
        const bool frei = b.frei[size_t(k + 1)];
        const auto [hat, soll] = b.kleid[size_t(k + 1)];
        DrawRectangleRounded({x, y, 238, 288}, .08f, 8, frei ? Color{74, 58, 118, 255} : Color{40, 30, 62, 235});
        if (bilder.id) DrawTexturePro(bilder, {float(k % 5) * 238, float(k / 5) * 180, 238, 180}, {x + 7, y + 7, 224, 169.4f}, {}, 0, frei ? WHITE : Color{70, 62, 96, 255});
        if (!frei) DrawTexturePro(tWelt, wfeld(11), {x + 91, y + 62, 56, 56}, {}, 0, WHITE);
        viewText(KLEIDNAME[k + 1], x + 119, y + 178, 32, frei ? Color{255, 226, 130, 255} : Color{200, 192, 220, 255}, 1);
        viewText(WIE[k], x + 119, y + 214, 21, {225, 220, 240, 255}, 1);
        if (frei) viewText("In der Rüstkammer!", x + 119, y + 246, 24, {160, 255, 160, 255}, 1);
        else {
            kuStand(std::clamp(float(hat) / float(soll), 0.f, 1.f), GOLDGELB, x + 84, y + 262, 136);
            viewText(TextFormat("%d/%d", hat, soll), x + 192, y + 247, 25, WHITE, 1);
        }
    }
    (void)zeit;
}
void viewErfolge(const ErfolgBild& b, float zeit) {
    spielGrund(zeit);
    static const char* const REITER[ERFOLG_SEITEN] = {"Kampagne", "Minispiele", "Wellen", "Kostüme"};
    viewText("Erfolge", 60, 8, 56, {255, 238, 170, 255});
    for (int k = 0; k < ERFOLG_SEITEN; k++) {
        const bool hier = k == b.reiter;
        const float x = 312 + float(k) * 232;
        DrawRectangleRounded({x, 14, 222, 50}, .5f, 8, hier ? Color{255, 214, 90, 255} : Color{40, 30, 62, 235});
        if (hier) dunkel2d(REITER[k], x + 111, 20, 36, {58, 40, 84, 255});
        else viewText(REITER[k], x + 111, 20, 36, {200, 192, 220, 255}, 1);
    }
    constexpr float SP[4] = {650, 806, 962, 1118};
    if (b.reiter == 3) erfolgKleider(b, zeit);
    else if (b.reiter == 2) erfolgWellen(b, zeit);
    else {
        std::array<int, 4> fertig{}, sterne{};
        int alle = 0;
        for (auto& z : b.zeilen) {
            if (z.kopf) continue;
            alle++;
            for (size_t k = 0; k < 4; k++) fertig[k] += z.sterne[k] & 1, sterne[k] += std::popcount(unsigned(z.sterne[k]));
        }
        DrawRectangleRounded({30, 76, 1200, 66}, .2f, 8, {40, 30, 62, 235});
        viewText("Geschafft", 60, 80, 28, {206, 196, 232, 255}), viewText("Sterne", 60, 109, 28, {206, 196, 232, 255});
        viewText(TextFormat("von %d", alle), 440, 80, 28, {206, 196, 232, 255}, 2), viewText(TextFormat("von %d", alle * 3), 440, 109, 28, {206, 196, 232, 255}, 2);
        for (int k = 0; k < STUFEN; k++) {
            viewText(SN[k], SP[k], 78, 32, STUFENFARBE[k], 1);
            viewText(TextFormat("%d", fertig[size_t(k)]), SP[k] - 34, 111, 28, WHITE, 1);
            juStern2d(SP[k] + 8, 125, 10, GOLDGELB), viewText(TextFormat("%d", sterne[size_t(k)]), SP[k] + 24, 111, 28, {255, 222, 120, 255});
        }
        constexpr float H = 58;
        for (int i = 0; i < ERFOLG_ZEILEN && b.oben + i < int(b.zeilen.size()); i++) {
            const auto& z = b.zeilen[size_t(b.oben + i)];
            const float y = 150 + float(i) * H;
            if (z.kopf) {
                viewText(z.name.c_str(), 60, y + 12, 38, {255, 222, 120, 255});
                DrawRectangle(60 + int(MeasureTextEx(schrift, z.name.c_str(), 38, 0).x) + 20, int(y) + 34, 1210 - 80 - int(MeasureTextEx(schrift, z.name.c_str(), 38, 0).x), 3, {255, 222, 120, 90});
                continue;
            }
            DrawRectangleRounded({30, y, 1200, H - 6}, .3f, 6, {40, 30, 62, 215});
            const Color f = z.offen ? WHITE : Color{150, 138, 182, 255};
            if (!z.nummer.empty()) viewText(z.nummer.c_str(), 60, y + 9, 34, z.offen ? Color{206, 196, 232, 255} : f);
            viewText(z.name.c_str(), z.nummer.empty() ? 60 : 124, y + 9, 34, f);
            for (size_t k = 0; k < 4; k++) {
                const int s = z.sterne[k];
                const bool zeile2 = !z.best[k].empty();
                const float m = y + (zeile2 ? 16.f : 26.f), g = zeile2 ? 11.f : 14.f;
                if (!s) viewText("-", SP[k], y + 8, 34, {112, 98, 144, 255}, 1);
                else for (int n = 0; n < 3; n++) juStern2d(SP[k] + float(n - 1) * g * 2.5f, m, s >> n & 1 ? g * 1.12f : g, s >> n & 1 ? GOLDGELB : Color{92, 78, 122, 255});
                if (zeile2) viewText(z.best[k].c_str(), SP[k], y + 28, 22, {225, 220, 240, 255}, 1);
            }
        }
        if (const int mehr = int(b.zeilen.size()) - ERFOLG_ZEILEN; mehr > 0) {  // Balken: wie weit unten
            const float voll = ERFOLG_ZEILEN * H - 6, lang = voll * ERFOLG_ZEILEN / float(b.zeilen.size());
            DrawRectangleRounded({1244, 150, 12, voll}, 1, 6, {40, 30, 62, 215});
            DrawRectangleRounded({1244, 150 + (voll - lang) * float(b.oben) / float(mehr), 12, lang}, 1, 6, {255, 214, 90, 255});
        }
    }
    DrawRectangle(0, 678, 1280, 42, {40, 30, 62, 235});
    viewTasten(b.reiter >= 2 ? "Links, rechts: Seite      B zurück" : "Links, rechts: Seite      Hoch, runter: blättern      B zurück", 640, 682, 30, WHITE);
}
