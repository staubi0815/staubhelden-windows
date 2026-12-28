// Optionen: links was, rechts wie, unten wozu. Teil von view.cpp.
std::string viewLesbar(const std::string& t) {
    std::string r;
    for (size_t i = 0; i < t.size();) {
        int n = 1;
        const int c = GetCodepointNext(t.c_str() + i, &n);
        if ((c >= 32 && c < 127) || (c >= 0xC0 && c < 0x100)) r += t.substr(i, size_t(n));
        i += size_t(std::max(1, n));
    }
    return r;
}
void viewOptionen(const OptBild& o, float zeit) {
    arenaHimmel(zeit);
    viewText("Optionen", 640, 8, 62, {255, 238, 170, 255}, 1);
    static const char* WAS[OPTIONEN] = {"Musik", "Geräusche", "Bildwackeln", "Vibration", "Zeichen über den Helden",
                                        "Hilfen", "Schadenszahlen", "Aufnahme", "Schutzengel", "Spielstand", "Spiel zurücksetzen"};
    const int n = o.imSpiel ? OPTIONEN - 2 : OPTIONEN;
    const Color ruhig{200, 192, 220, 255};
    for (int i = 0; i < n; i++) {
        const bool hier = i == o.zeile;
        const float y = 80 + i * 43.6f, m = y + 2;
        DrawRectangleRounded({130, y, 1020, 40}, .4f, 8, hier ? Color{92, 70, 150, 240} : Color{40, 30, 62, 190});
        viewText(WAS[i], 160, m, 32, hier ? WHITE : ruhig);
        const Color f = hier ? WHITE : ruhig;
        auto wert = [&](const char* t) { viewText(hier ? TextFormat("<  %s  >", t) : t, 890, m, 31, f, 1); };
        if (i < 2) {  // zehn Kästchen, jedes ein Schritt
            const int v = i ? o.klang : o.musik;
            for (int k = 0; k < 10; k++)
                DrawRectangleRounded({700 + k * 34.f, y + 28 - k * 1.8f, 26, 7 + k * 1.8f}, .4f, 4,
                                     k < v ? Color{255, 214, 90, 255} : Color{92, 76, 122, 255});
            viewText(v ? TextFormat("%d", v) : "aus", 1086, m, 31, f, 1);
        } else if (i == O_WACKELN)
            wert(o.wackeln == 2 ? "normal" : o.wackeln ? "wenig" : "aus");
        else if (i == O_RUETTEL)
            wert(o.ruettel == 2 ? "normal" : o.ruettel ? "schwach" : "aus");
        else if (i == O_ZEICHEN)
            wert(o.zeichen ? "immer groß" : "normal");
        else if (i == O_HILFEN)
            wert(o.hilfen == 2 ? "Erwachsen" : o.hilfen ? "Jugendlich" : "Kind");
        else if (i == O_ZAHLEN)
            wert(o.zahlen == 2 ? "immer" : o.zahlen ? "in den Wellen" : "nie");
        else if (i == O_AUFNAHME)
            wert(o.aufnahme ? "an" : "aus");
        else if (i == O_ENGEL) {
            for (int s = 0; s < 4; s++) {
                const auto& p = o.platz[size_t(s)];
                const float x = 716 + s * 116.f;
                const bool da = p.dabei && !p.computer, an = da && p.engel && !o.hart;
                spielerForm(s, x, y + 20, da ? 17.f : 11.f);
                if (da) viewText(an ? "an" : "aus", x + 24, m + 2, 27, an ? Color{160, 255, 160, 255} : ruhig);
            }
        } else if (i == O_STAND)
            wert(o.konto.c_str());
        else
            viewText("alles auf Anfang", 890, m, 31, f, 1);
    }
    DrawRectangle(0, 562, 1280, 158, {40, 30, 62, 235});
    const char *a = "", *b = "", *tasten = "Links, rechts: ändern      B fertig";
    switch (o.zeile) {
        case O_MUSIK: a = "So laut ist die Musik."; break;
        case O_KLANG: a = "So laut sind Schwerter, Zauber und alles andere."; break;
        case O_WACKELN: a = "Bei großen Schlägen wackelt das Bild. Wem das zu viel ist, der stellt es ab."; break;
        case O_RUETTEL:
            a = "Der Controller brummt kurz, wenn dich etwas trifft oder ein Boss aufstampft.";
            b = viewBrummt;
            break;
        case O_ZEICHEN:
            a = "Findest du deine Figur manchmal nicht? Dann stell das Zeichen auf immer groß.";
            b = "Normal wird es nur im Gewusel groß.";
            break;
        case O_HILFEN:
            a = o.hilfen == 2 ? "Fast keine Hinweise, auch nicht bei Bossen. Alle Tasten stehen in der Pause: Plus drücken."
              : o.hilfen      ? "Neue Spiele werden kurz erklärt. Die Tasten verschwinden, wenn ihr sie kennt."
                              : "Alles wird erklärt: vor jedem Spiel, bei Bossen und an allem, was man anfassen kann.";
            break;
        case O_ZAHLEN:
            a = "Über den Gegnern steht, wie viel ein Treffer ausmacht. Gelb: aufgeladen oder Spezial.";
            b = "Normal nur bei den Gegnerwellen. Dort werdet ihr mit jeder Welle stärker.";
            break;
        case O_AUFNAHME:
            a = "Merkt sich eure Tastendrücke, bleibt auf diesem Gerät.";
            b = "So lässt sich nachsehen, wo ihr hängen bleibt. Nach neuen Spielen fragen drei Gesichter, wie es war.";
            break;
        case O_ENGEL:
            a = "Mit Schutzengel tun Treffer nur halb so weh, und deine Blase platzt nach 5 Sekunden von selbst.";
            b = o.hart ? "Hier gibt es keine Schutzengel." : "Jeder schaltet seinen eigenen um.";
            tasten = o.hart ? "B fertig" : "A mein Schutzengel      B fertig";
            break;
        case O_STAND:
            a = TextFormat("%s%s", o.anderes ? "" : "Damit spielt ihr gerade: ", o.stand.c_str());
            b = o.test ? "Eure eigenen Spielstände bleiben, wie sie sind. Beim nächsten Start sind sie wieder dran."
                : o.anderes && o.leer ? "Mit A fangt ihr dort neu an, mit Y nehmt ihr euren jetzigen Stand mit."
                                    : "Jedes Konto hat seinen eigenen Spielstand. „Gemeinsam\" gehört allen.";
            tasten = !o.anderes ? "Links, rechts: aussuchen      B fertig"
                     : o.leer   ? "A wechseln      Y Stand mitnehmen      B fertig"
                                : "A wechseln      B fertig";
            break;
        default:
            a = "Dann fängt dieser Spielstand ganz von vorn an: ohne Level, Kostüme, Items und Bestzeiten.";
            b = "Die anderen Spielstände bleiben.";
            tasten = "A zurücksetzen      B fertig";
    }
    const float g = std::min(30.f, 30 * 1220 / std::max(1.f, MeasureTextEx(schrift, a, 30, 0).x));
    viewText(a, 640, *b ? 574 : 592, g, WHITE, 1);
    viewText(b, 640, 612, 28, {255, 226, 150, 255}, 1);
    viewTasten(tasten, 640, 664, 32, WHITE);
    viewText("Version " PF_FASSUNG, 1268, 674, 19, {200, 192, 220, 200}, 2);
}
