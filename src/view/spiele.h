// Minispiele aus dem Menü: Auswahl mit einem Bild je Spiel und die Schlussseite. Teil von view.cpp
static const char* const SPIELTITEL[SPIELE] = {"", "Apfel-Tennis", "Schleimbillard", "Rammwagen", "Ohne Bremse", "Schleimritt",
                                               "Moorkrake", "Gebüsch", "Brückenbauer", "Schlittenfahrt", "Trag das Licht",
                                               "Große Kugel", "Zwei Wege", "Glockenspiel", "Fußball", "Glühwürmchen", "Drehscheibe", "Steinkugel", "Vier Lichter", "Riesenorgel", "Unser Hof", "Riesenarmbrust", "Staubgeschwader", "Kobolde im Loch", "Mauerball", "Suppe kochen", "Teller fangen", "Lanzenstechen", "Heckengarten", "Plankenhüpfen", "Floßfahrt", "Strandgut", "Schatztauchen", "Spiegel drehen", "Leuchtfeuer", "Schiffsfahrt", "Sandburg", "Lauf!", "Lorenfahrt", "Eimerkette", "Kalte Füße", "Feuerwerk", "Alles auf einmal", "Drachenflug", "Spaß-Level", "Fliegender Teppich", "Hütchenspiel", "Mumienkegeln", "Sphinx-Rätsel", "Froschmaul", "Laterne im Nebel", "Blattsumo", "Zähneputzen", "Buddelschacht", "Glühkinder", "Pst!", "Dorf in Not", "Die Zugabe"};
constexpr int SPALTEN = 4;
static const Color STUFENFARBE[4] = {{150, 226, 150, 255}, {255, 222, 120, 255}, {255, 172, 104, 255}, {255, 124, 132, 255}};
static Texture2D spielBild(int bild, Rectangle& aus) {
    static Texture2D bilder{};  // tools/spielbilder.py: je Spiel ein Bild, vier nebeneinander, in der Reihenfolge von SA
    if (!bilder.id) bilder = lade("spiele.png");
    aus = {float((bild - 1) % 4) * 384, float((bild - 1) / 4) * 216, 384, 216};
    return bilder;
}
static void spielGrund(float zeit) {
    ClearBackground({58, 44, 96, 255});
    for (int i = 0; i < 40; i++) {  // Staubkörner im Licht
        const float x = float((i * 337) % 1280), y = fmodf(i * 173.f - zeit * (8 + i % 5 * 3) + 72000, 760) - 20;
        DrawCircleV({x + 12 * sinf(zeit * .6f + i), y}, 2.f + i % 3, {190, 160, 240, uint8_t(36 + 18 * (i % 3))});
    }
}
void viewSpiele(const std::vector<SpielFeld>& f, int wahl, float zeit) {
    spielGrund(zeit);
    viewText("Minispiele", 640, 4, 58, {255, 238, 170, 255}, 1);
    int hat = 0, alle = 0;
    for (auto& q : f)
        for (int n : q.sterne) hat += n, alle += 3;
    juStern2d(1108, 36, 17, GOLDGELB), viewText(TextFormat("%d von %d", hat, alle), 1132, 20, 32, {255, 238, 170, 255});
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
        Rectangle aus;
        const Texture2D bilder = spielBild(q.bild, aus);
        DrawTexturePro(bilder, aus, r, {}, 0, q.offen ? WHITE : Color{96, 84, 128, 255});
        DrawRectangleRec({r.x, r.y + h - 34 * g, b, 34 * g}, {40, 30, 62, 225});
        viewText(SPIELTITEL[q.bild], x, r.y + h - 33 * g, 29 * g, q.offen ? WHITE : Color{176, 166, 204, 255}, 1);
        if (!q.offen) {
            DrawTexturePro(tWelt, wfeld(11), {x - 30, y - 50, 60, 60}, {}, 0, WHITE);
        } else if (const int n = q.sterne[0] + q.sterne[1] + q.sterne[2] + q.sterne[3]) {
            DrawRectangleRounded({r.x + b - 92 * g, r.y + 6, 86 * g, 32 * g}, .5f, 8, {40, 30, 62, 215});
            juStern2d(r.x + b - 74 * g, r.y + 22 * g, 11 * g, GOLDGELB);
            viewText(TextFormat("%d/12", n), r.x + b - 35 * g, r.y + 8, 27 * g, {255, 222, 120, 255}, 1);
        }
    };
    for (int i = erste * SPALTEN; i < std::min(int(f.size()), (erste + 4) * SPALTEN); i++)
        if (i != wahl) karte(i, false);
    karte(wahl, true);
    const auto& q = f[size_t(wahl)];
    DrawRectangle(0, 678, 1280, 42, {40, 30, 62, 235});
    if (q.offen)
        viewTasten("A Auswählen      Y Überraschung      B zurück", 640, 682, 30, WHITE);
    else
        viewTasten(TextFormat("Schafft zuerst Level %s im Abenteuer!      B zurück", q.ab.c_str()), 640, 682, 30,
                   {255, 222, 120, 255});
}
static const std::initializer_list<SA> WEGE{SA::Talfahrt, SA::Schlitten, SA::Busch, SA::Kugel, SA::Floss, SA::Flucht, SA::Planken, SA::Rollen, SA::Licht, SA::Schlacht, SA::Loren, SA::Teppich, SA::Schiff};
void viewSpielStufen(const SpielFeld& q, Stufe s, float zeit) {
    spielGrund(zeit);
    viewText(SPIELTITEL[q.bild], 640, 14, 62, {255, 238, 170, 255}, 1);
    const WertRegel r = wertRegel(SA(q.bild));
    Rectangle aus;
    const Texture2D bilder = spielBild(q.bild, aus);
    DrawRectangleRounded({62, 104, 476, 272}, .06f, 8, {40, 30, 62, 255});
    DrawTexturePro(bilder, aus, {68, 110, 464, 260}, {}, 0, WHITE);
    DrawRectangleRounded({62, 392, 476, 268}, .06f, 8, {40, 30, 62, 220});
    float y = 402;
    viewText("Was zählt?", 84, y, 34, {255, 222, 120, 255}), y += 38;
    for (auto& z : umbruch(WERTTEXT[q.bild].zaehlt, 28, 430)) viewText(z.c_str(), 84, y, 28, WHITE), y += 30;
    y += 10;
    viewText("Schwerer heißt:", 84, y, 34, {255, 222, 120, 255}), y += 38;
    for (auto& z : umbruch(WERTTEXT[q.bild].schwerer, 28, 430)) viewText(z.c_str(), 84, y, 28, WHITE), y += 30;
    for (int k = 0; k < 4; k++) {
        const bool hier = k == int(s);
        const float g = hier ? 6 + 1.5f * sinf(zeit * 5) : 0, o = 104 + float(k) * 140;
        if (hier) DrawRectangleRounded({574 - g - 5, o - g - 5, 644 + 2 * g + 10, 124 + 2 * g + 10}, .22f, 8, {255, 214, 90, 255});
        DrawRectangleRounded({574 - g, o - g, 644 + 2 * g, 124 + 2 * g}, .2f, 8, hier ? Color{84, 64, 132, 255} : Color{40, 30, 62, 235});
        viewText(SN[k], 600, o + 12, 48, STUFENFARBE[k]);
        const bool lang = std::any_of(r.mehr.begin(), r.mehr.end(), [](int m) { return m > 0; }), weg = std::find(WEGE.begin(), WEGE.end(), SA(q.bild)) != WEGE.end();
        const std::string viele = lang ? TextFormat(", %d %s", 3 + r.mehr[size_t(k)], weg ? "Abschnitte" : "Runden") : "";
        const std::string wie = r.art == WA::Frist ? uhrzeit(r.dauer[size_t(k)] * TAKT) + " Minuten Zeit" : (r.art == WA::Zeit ? "So schnell ihr könnt" : "Bis ans Ziel") + viele;
        viewText(wie.c_str(), 600, o + 72, 30, {206, 196, 232, 255});
        dreiSterne(1106, o + 42, 22, q.sterne[size_t(k)], 56);
        const int b = q.best[size_t(k)];
        viewText(b ? (wertZeigt(q.bild, b) + (r.art == WA::Zeit ? "" : std::string(" ") + wertWort(q.bild, b))).c_str() : q.sterne[size_t(k)] ? "schwerer geschafft" : "noch nicht gespielt", 1192, o + 78, b ? 34 : 26, b ? WHITE : Color{160, 148, 192, 255}, 2);
    }
    DrawRectangle(0, 678, 1280, 42, {40, 30, 62, 235});
    viewTasten("A Los geht's!      B zurück", 640, 682, 30, WHITE);
}
void viewSpielErgebnis(const Welt& w, const Einstellung& e, float zeit, int spiel, int best, bool neu) {
    viewZeichne(w, e, false);
    DrawRectangle(0, 0, 1280, 720, {30, 22, 50, 70});
    const bool schnell = aufZeit(spiel);
    const int wert = w.wert(), n = sterneFuer(SA(spiel), int(w.stufe), w.spielerzahl(), wert);
    viewText(TextFormat("%s, %s", SPIELTITEL[spiel], SN[int(w.stufe)]), 640, 14, 42, WHITE, 1);
    viewText(n == 3 ? "Meisterhaft!" : n == 2 ? "Super gemacht!" : "Geschafft!", 640, 52, 92, {255, 238, 170, 255}, 1);
    DrawRectangleRounded({640 - 330, 160, 660, 346}, .1f, 8, neu ? Color{54, 92, 78, 235} : Color{40, 30, 62, 225});
    for (int k = 0; k < 3; k++) {  // einer nach dem anderen
        const float t = zeit - .4f - .45f * float(k), auf = std::clamp(t * 4, 0.f, 1.f), x = 640 + (float(k) - 1) * 118, y = k == 1 ? 214.f : 224.f;
        juStern2d(x, y, 40, {84, 72, 112, 255});
        if (k < n && auf > 0) juStern2d(x, y, 46 * auf * (1 + .5f * std::max(0.f, 1 - t * 2.5f)), GOLDGELB);
    }
    const int zeigt = schnell ? wert : int(std::lround(float(wert) * std::clamp(zeit / .9f, 0.f, 1.f)));
    const std::string z = wertZeigt(spiel, zeigt), wort = schnell ? "" : std::string(" ") + wertWort(spiel, wert);
    if (SA(spiel) == SA::Fussball || schnell) viewText((z + wort).c_str(), 640, 268, 92, WHITE, 1);
    else {
        const float b = MeasureTextEx(schrift, z.c_str(), 92, 0).x;
        kristall2d(640 - b / 2 - 14, 314, 34, false), viewText(z.c_str(), 640 + 26, 268, 92, WHITE, 1);
    }
    {  // woraus es sich zusammensetzt: Gesammeltes, Fehler, heile Kuchen, Zeit
        const auto& s = w.wertung;
        struct Teil {
            std::string t;
            Color c;
        };
        std::vector<Teil> teile;
        const Color gut{190, 255, 200, 255}, schlecht{255, 150, 130, 255};
        if (schnell) teile.push_back({"Gespielt " + uhrzeit(w.spielTakte), WHITE});
        else teile.push_back({(SA(spiel) == SA::Fussball ? "Geschossen " : "Gesammelt ") + std::to_string(s.geholt), WHITE});
        if (s.strafe > 0) teile.push_back({TextFormat(schnell ? "%d Fehler +%d s" : "%d Fehler -%d", s.fehler, s.strafe), schlecht});
        else teile.push_back({"Kein Fehler!", gut});
        if (s.dazu > 0) teile.push_back({"Heile Kuchen +" + std::to_string(s.dazu), gut});
        if (s.bonus > 0) teile.push_back({"Schnell +" + std::to_string(s.bonus), gut});
        float breit = -28;
        for (auto& q : teile) breit += MeasureTextEx(schrift, q.t.c_str(), 30, 0).x + 28;
        const float kleiner = std::min(1.f, 620 / breit);
        float x = 640 - breit * kleiner / 2;
        for (auto& q : teile) viewText(q.t.c_str(), x, 360, 30 * kleiner, q.c), x += (MeasureTextEx(schrift, q.t.c_str(), 30, 0).x + 28) * kleiner;
    }
    const float g = neu ? 38 + 2 * sinf(zeit * 6) : 34;
    viewText(neu ? "Neuer Rekord!" : ("Euer Rekord: " + wertZeigt(spiel, best)).c_str(), 640, 402, g, neu ? Color{255, 222, 120, 255} : Color{225, 220, 240, 255}, 1);
    if (const int grenze = n < 3 ? sternGrenze(SA(spiel), int(w.stufe), w.spielerzahl(), n + 1) : 0; grenze > 0)
        viewText((std::string(n == 1 ? "Zweiter" : "Dritter") + " Stern " + (schnell ? "bis " : "ab ") + wertZeigt(spiel, grenze) + (schnell ? "" : std::string(" ") + wertWort(spiel, 2))).c_str(), 640, 452, 30, {206, 196, 232, 255}, 1);
    viewTasten("A zur Auswahl      Y noch einmal      B zum Menü", 640, 640, 34, WHITE);
}
