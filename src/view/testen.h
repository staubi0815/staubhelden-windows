// Testmodus: die Liste zum Umschalten und die Messwerte am Rand. Teil von view.cpp, Ablauf in main.cpp
void viewTestmodus(const TestBild& t) {
    static const char* WAS[TESTZEILEN] = {"Unbesiegbar", "Superstark", "Items gehen nie aus", "Spezialattacke immer bereit", "Messwerte zeigen", "Alle Level offen",
                                          "Zum nächsten Kampf springen", "Direkt zum Boss springen", "Ans Ziel springen", "Testmodus beenden"};
    static const char* WOZU[TESTZEILEN] = {"Treffer tun nicht weh. Gezählt werden sie trotzdem, unter den Messwerten.", "Eure Schläge und Schüsse wirken fünfmal so stark.",
                                           "Jedes Item ist da und bleibt da.", "X geht immer, ohne Sterne zu sammeln.",
                                           "Zeit, Treffer und Blasen stehen links am Rand. So seht ihr, wie schwer es war.", "Auf der Karte ist jedes Level offen, und im Laden liegen viele Diamanten.",
                                           "Es geht vor dem nächsten Kampfplatz weiter.", "Es geht vor dem Boss dieses Levels weiter.", "Alle Kämpfe gelten als geschafft, es fehlt nur das Ziel.",
                                           "Alles geht aus, und euer Spielstand ist wieder genau wie vorher."};
    DrawRectangle(0, 0, 1280, 720, {24, 18, 44, 235});
    viewText("Testmodus", 640, 6, 58, {190, 255, 200, 255}, 1);
    const Color ruhig{200, 192, 220, 255}, blass{120, 112, 144, 255};
    for (int i = 0; i < TESTZEILEN; i++) {
        const bool hier = i == t.zeile, geht = t.geht[size_t(i)];
        const float y = 76 + float(i) * 49;
        DrawRectangleRounded({190, y, 900, 44}, .4f, 8, hier ? Color{70, 110, 120, 240} : Color{44, 36, 70, 200});
        viewText(WAS[i], 220, y + 5, 31, !geht ? blass : hier ? WHITE : ruhig);
        const char* wert = i <= T_OFFEN ? t.an[size_t(i)] ? "an" : "aus" : !geht ? "nur im Level" : "A";
        viewText(wert, 960, y + 5, 31, i <= T_OFFEN && t.an[size_t(i)] ? Color{160, 255, 160, 255} : geht ? ruhig : blass, 1);
    }
    viewText(WOZU[t.zeile], 640, 574, 29, WHITE, 1);
    viewText("Solange der Testmodus läuft, wird nichts gespeichert.", 640, 612, 27, {255, 226, 150, 255}, 1);
    viewTasten("A ändern      B zurück zum Spiel", 640, 662, 32, WHITE);
}
void viewTestZahlen(const TestZahlen& z) {
    DrawRectangleRounded({12, 150, 222, 226}, .12f, 8, {24, 18, 44, 190});
    const auto zeile = [&](int n, const char* was, const std::string& wert) {
        viewText(was, 26, 158 + float(n) * 30, 23, {200, 192, 220, 255});
        viewText(wert.c_str(), 220, 158 + float(n) * 30, 23, WHITE, 2);
    };
    const auto uhr = [](int s) { return std::string(TextFormat("%d:%02d", s / 60, s % 60)); };
    zeile(0, "Zeit", uhr(z.sekunden)), zeile(1, "Treffer", std::to_string(z.treffer)), zeile(2, "Blasen", std::to_string(z.blasen)), zeile(3, "Neustarts", std::to_string(z.neustarts));
    zeile(4, z.kampf ? TextFormat("Kampf %d von %d", z.kampf, z.kaempfe) : "Unterwegs", z.kampf ? uhr(z.dauer) : ""), zeile(5, "Kampf davor", z.davor ? uhr(z.davor) : "–");
    zeile(6, "Boss", z.boss < 0 ? "–" : std::to_string(int(std::ceil(z.boss * 100))) + " %");
}
void viewTestZeichen() { viewText("Testmodus", 1268, 696, 19, {190, 255, 200, 200}, 2); }
