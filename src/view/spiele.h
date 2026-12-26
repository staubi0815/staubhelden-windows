// Minispiele aus dem Menü: Auswahl mit einem Bild je Spiel und die Schlussseite. Teil von view.cpp
static const char* const SPIELTITEL[SPIELE] = {"", "Apfel-Tennis", "Schleimbillard", "Rammwagen", "Ohne Bremse", "Schleimritt",
                                               "Moorkrake", "Gebüsch", "Brückenbauer", "Schlittenfahrt", "Trag das Licht",
                                               "Große Kugel", "Zwei Wege", "Glockenspiel", "Fußball", "Glühwürmchen", "Drehscheibe", "Steinkugel", "Vier Lichter", "Riesenorgel", "Unser Hof", "Riesenarmbrust", "Staubgeschwader", "Kobolde im Loch", "Mauerball", "Suppe kochen", "Teller fangen", "Lanzenstechen", "Heckengarten", "Plankenhüpfen", "Floßfahrt", "Strandgut", "Schatztauchen", "Spiegel drehen", "Leuchtfeuer", "Schiffsfahrt", "Sandburg", "Lauf!", "Lorenfahrt", "Eimerkette", "Kalte Füße", "Feuerwerk", "Alles auf einmal", "Drachenflug", "Spaß-Level"};
constexpr int SPALTEN = 4;
void viewSpiele(const std::vector<SpielFeld>& f, int wahl, Stufe s, float zeit) {
    static Texture2D bilder{};  // tools/spielbilder.py: je Spiel ein Bild, vier nebeneinander, in der Reihenfolge von SA
    if (!bilder.id) bilder = lade("spiele.png");
    ClearBackground({58, 44, 96, 255});
    for (int i = 0; i < 40; i++) {  // Staubkörner im Licht
        const float x = float((i * 337) % 1280), y = fmodf(i * 173.f - zeit * (8 + i % 5 * 3) + 72000, 760) - 20;
        DrawCircleV({x + 12 * sinf(zeit * .6f + i), y}, 2.f + i % 3, {190, 160, 240, uint8_t(36 + 18 * (i % 3))});
    }
    viewText("Minispiele", 640, 4, 58, {255, 238, 170, 255}, 1);
    const int reihen = (int(f.size()) + SPALTEN - 1) / SPALTEN, hier = wahl / SPALTEN;
    const int erste = std::clamp(hier - 2, 0, std::max(0, reihen - 4));  // mehr als vier Reihen: mitlaufen
    constexpr float B = 256, H = 144;
    auto karte = [&](int i, bool gross) {
        const auto& q = f[size_t(i)];
        const float g = gross ? 1.07f + .01f * sinf(zeit * 5) : 1, b = B * g, h = H * g;
        const float x = 640 + (i % SPALTEN - 1.5f) * 286, y = 142 + (i / SPALTEN - erste) * 153.f;
        const Rectangle r{x - b / 2, y - h / 2, b, h};
        if (gross) DrawRectangleRounded({r.x - 7, r.y - 7, b + 14, h + 14}, .1f, 8, {255, 214, 90, 255});
        DrawRectangleRounded({r.x - 3, r.y - 3, b + 6, h + 6}, .08f, 8, {40, 30, 62, 255});
        const Rectangle aus{((q.bild - 1) % 4) * 384.f, ((q.bild - 1) / 4) * 216.f, 384, 216};
        DrawTexturePro(bilder, aus, r, {}, 0, q.offen ? WHITE : Color{96, 84, 128, 255});
        DrawRectangleRec({r.x, r.y + h - 34 * g, b, 34 * g}, {40, 30, 62, 225});
        viewText(SPIELTITEL[q.bild], x, r.y + h - 33 * g, 29 * g, q.offen ? WHITE : Color{176, 166, 204, 255}, 1);
        if (!q.offen) {
            DrawTexturePro(tWelt, wfeld(11), {x - 30, y - 50, 60, 60}, {}, 0, WHITE);
        } else if (q.best) {
            DrawRectangleRounded({r.x + b - 84 * g, r.y + 6, 78 * g, 32 * g}, .5f, 8, {40, 30, 62, 215});
            viewText(uhrzeit(q.best).c_str(), r.x + b - 45 * g, r.y + 8, 27 * g, {255, 222, 120, 255}, 1);
        }
    };
    for (int i = erste * SPALTEN; i < std::min(int(f.size()), (erste + 4) * SPALTEN); i++)
        if (i != wahl) karte(i, false);
    karte(wahl, true);
    const auto& q = f[size_t(wahl)];
    DrawRectangle(0, 678, 1280, 42, {40, 30, 62, 235});
    if (q.offen)
        viewTasten(TextFormat("A Los geht's!      Y Überraschung      X %s      B zurück", SN[int(s)]), 640, 682, 30, WHITE);
    else
        viewTasten(TextFormat("Schafft zuerst Level %s im Abenteuer!      B zurück", q.ab.c_str()), 640, 682, 30,
                   {255, 222, 120, 255});
}
void viewSpielErgebnis(const Welt& w, const Einstellung& e, float zeit, int spiel, int best, bool neu) {
    viewZeichne(w, e, false);
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 70});
    viewText(SPIELTITEL[spiel], 640, 20, 44, WHITE, 1);
    viewText("Geschafft!", 640, 62, 96, {255, 238, 170, 255}, 1);
    DrawRectangleRounded({640 - 250, 184, 500, 168}, .16f, 8, neu ? Color{54, 92, 78, 235} : Color{40, 30, 62, 225});
    viewText(uhrzeit(w.spielTakte).c_str(), 640, 190, 100, WHITE, 1);
    const float g = neu ? 38 + 2 * sinf(zeit * 6) : 34;
    viewText(neu ? "Neue Bestzeit!" : ("Eure Bestzeit: " + uhrzeit(best)).c_str(), 640, 300, g,
             neu ? Color{255, 222, 120, 255} : Color{225, 220, 240, 255}, 1);
    viewTasten("A zur Auswahl      Y noch einmal      B zum Menü", 640, 640, 34, WHITE);
}
