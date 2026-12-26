// Was in den Minispielen zählt: Staubkristalle auf dem Feld, Zähler mit Uhr und Sternen, Texte für Auswahl und Schluss. Regeln in src/sim/wertung.cpp.
// Wird nur von view.cpp eingebunden
struct WertText {
    const char *zaehlt, *schwerer;
};
static const WertText WERTTEXT[SPIELE] = {
    {"", ""},
    {"Jeder Apfel, der den Baum trifft, bringt drei Kristalle. Auf der Wiese tauchen noch mehr auf.", "mehr Äpfel auf einmal und weniger Zeit zum Schlagen"},
    {"Jeder Schleim im Brunnen bringt Kristalle, mehrere kurz hintereinander noch mehr.", "schneller wieder wach, dazu Knochlinge"},
    {"Je schneller das Tor offen ist, desto besser.", "mehr Knochlinge, die schneller nachkommen"},
    {"Sammelt unterwegs Kristalle und fangt die Kuchen!", "schnellere Fahrt und mehr Hindernisse"},
    {"Je schneller alle Wagen kippen, desto besser.", "die Wagen halten mehr aus, die Schleime werden wilder"},
    {"Je schneller die Krake abtaucht, desto besser.", "die Arme liegen kürzer und schlagen öfter"},
    {"Sammelt Kristalle, ohne dass euch die Eulen sehen!", "mehr Äste, schärfere Eulen, weniger Blätter"},
    {"Je schneller die Brücke steht, desto besser.", "die Fische springen öfter, Bretter halten kürzer"},
    {"Sammelt Kristalle und fahrt genau durch die Tore!", "schneller, engere Tore, die Kugel ist euch dicht auf den Fersen"},
    {"Je schneller das Licht am Ziel ist, desto besser.", "mehr Wind, mehr Motten, weniger Funken"},
    {"Je schneller die Kugel oben ist, desto besser.", "mehr Gegner, und die Kugel rollt eher zurück"},
    {"Je schneller die Schneeburgen fallen, desto besser.", "mehr Burgen, sie ducken sich länger und werfen öfter"},
    {"Jeder Ton bringt einen Kristall, genau im Takt zwei.", "schnelleres Lied und weniger Zeit je Ton"},
    {"Die Uhr läuft. Schießt so viele Tore, wie ihr könnt!", "schnellere Gegner, ein besserer Torwart, mehr Knochlinge"},
    {"Jedes Glühwürmchen in der Laterne ist ein Kristall.", "scheuere Würmchen, mehr Falter, vollere Laternen"},
    {"Jeder Ton bringt fünf Kristalle. Dazwischen liegen noch mehr auf der Scheibe.", "die Scheibe dreht schneller, mehr Fässer rollen"},
    {"Rollt über die Noten und kegelt alles um!", "steilere Hänge, höhere Stufen, weniger Fehler erlaubt"},
    {"Jeder richtige Ton ist ein Kristall, jede ganze Melodie bringt drei dazu.", "längere und schnellere Melodien"},
    {"Jeder Ton bringt einen Kristall, genau getroffen zwei.", "schnelleres Lied und weniger Zeit je Ton"},
    {"Jede Torte, die nach einer Runde noch da ist, zählt.", "mehr und schnellere Diebe, weniger Bauzeit"},
    {"Jeder Treffer zählt, ein ganzes Schloss bringt drei.", "mehr Gegner, längeres Spannen, weniger Steine"},
    {"Trefft so viele, wie ihr könnt! Die Goldenen bringen fünf.", "schneller, tiefer, und sie werfen mehr"},
    {"Jeder Kobold zählt, die Dicken drei. Finger weg von den Hühnern!", "die Kobolde schauen nur noch ganz kurz heraus"},
    {"Je schneller die Mauer weg ist, desto besser.", "schnellere Bälle, und ihr habt weniger davon"},
    {"Jede Zutat ist ein Kristall, jede fertige Suppe drei.", "die Suppe kocht schneller über, die Maus klaut öfter"},
    {"Jeder Teller im Stapel zählt, die großen drei.", "die Teller fliegen schneller und genauer"},
    {"Jeder Ring zählt, gute Stöße zwei bis vier.", "schnellere Pferde und weniger Zeit zum Zustoßen"},
    {"Jede Note zählt, ein verwirrter Geist zwei.", "schnellere Geister, die länger jagen"},
    {"Je schneller ihr drüben seid, desto besser.", "Planken treiben und sinken schneller, mehr Fische"},
    {"Sammelt Kristalle und läutet die Glocken am Ufer!", "schnellere Fahrt, mehr Felsen, mehr Krabben"},
    {"Jedes Stück im Karren zählt, die schweren drei. Am Strand liegen Kristalle.", "mehr Krabben zwicken sich etwas"},
    {"Jede Muschel zählt zwei, die große vier. Unten glitzern Kristalle.", "weniger Luft und schnellere Quallen"},
    {"Je schneller das Licht den Kristall trifft, desto besser.", "die Motten kommen viel öfter"},
    {"Jedes Boot, das heimfindet, bringt drei Kristalle.", "mehr und schnellere Boote, das Feuer brennt kürzer"},
    {"Jeder Treffer zählt, Schätze drei, Türme fünf.", "schnellere Fahrt, die Türme schießen öfter"},
    {"Jede Mauer, die hält, zählt. Ein gerettetes Kind zwei.", "weniger Zeit zum Bauen, höhere Wellen"},
    {"Sammelt Kristalle und rettet die Mäuse!", "die Lava ist schneller, mehr Brocken fallen"},
    {"Jeder Feuerstein ist ein Kristall.", "schnellere Loren, mehr Fledermäuse"},
    {"Je schneller alles gelöscht ist, desto besser.", "die Steine werden schneller wieder heiß"},
    {"Je schneller alle Spuren weg sind, desto besser.", "mehr Geister, kältere Füße"},
    {"Jeder gefangene Funke zählt, die goldenen drei.", "mehr und schnellere Funken, kleinere Leuchtkugeln"},
    {"Je schneller alle drei Dinge gleichzeitig klappen, desto besser.", "Eis und Glut halten kürzer"},
    {"Kitzelt Fusseln weg und fangt Kristalle in der Luft!", "mehr Fusseln, mehr Wind, weniger Pausen"},
    {"", ""},
    {"Fliegt durch die Kristalle! Ringe zählen drei, verscheuchte Geier zwei.", "schnellerer Flug, engere Lücken, weniger Fäden"},
    {"Jeder richtige Krug bringt zwei Kristalle. Liegen alle richtig, gibt es drei dazu.", "mehr leere Krüge, mehr und schnellere Züge"}};
static const Color KRISTALL_LILA{190, 140, 255, 255}, KRISTALL_GOLD{255, 214, 96, 255};
static void kristall2d(float x, float y, float g, bool gold) {  // geschliffener Stein mit vier Flächen
    const Color c[4] = {gold ? Color{255, 240, 170, 255} : Color{232, 206, 255, 255}, gold ? KRISTALL_GOLD : KRISTALL_LILA, gold ? Color{232, 160, 50, 255} : Color{140, 92, 220, 255},
                        gold ? Color{250, 190, 74, 255} : Color{166, 116, 244, 255}};
    const Vector2 o{x, y - g}, u{x, y + g}, l{x - g * .68f, y - g * .15f}, r{x + g * .68f, y - g * .15f}, m{x, y + g * .1f};
    const float d = 1.16f;
    DrawTriangle({x, y - g * d - 1}, {x - g * .84f, y - g * .15f}, {x + g * .84f, y - g * .15f}, {40, 30, 62, 255});
    DrawTriangle({x - g * .84f, y - g * .15f}, {x, y + g * d + 1}, {x + g * .84f, y - g * .15f}, {40, 30, 62, 255});
    DrawTriangle(o, l, m, c[0]), DrawTriangle(o, m, r, c[1]), DrawTriangle(l, u, m, c[3]), DrawTriangle(m, u, r, c[2]);
}
static void dreiSterne(float x, float y, float g, int n, float abstand) {
    for (int k = 0; k < 3; k++) juStern2d(x + (float(k) - 1) * abstand, y, k < n ? g * 1.15f : g, k < n ? GOLDGELB : Color{104, 90, 134, 255});
}
static bool aufZeit(int art) { return wertRegel(SA(art)).art == WA::Zeit; }
static std::string wertZeigt(int art, int wert) { return aufZeit(art) ? uhrzeit(wert) : std::to_string(wert); }
static const char* wertWort(int art, int n) { return SA(art) == SA::Fussball ? (n == 1 ? "Tor" : "Tore") : n == 1 ? "Kristall" : "Kristalle"; }
static void kristallBild(const Welt& w) {
    if (!w.wertung.an) return;
    const float T = float(w.takt);
    int nr = 0;
    for (auto& k : w.wertung.k) {
        nr++;
        const float da = std::min(1.f, float(k.t) / 16), rest = k.lebt ? float(k.lebt - k.t) : 999;
        if (rest < 100 && int(rest) / 7 % 2) continue;  // gleich ist er weg
        const float h = .85f + .12f * sinf(T * .08f + nr * 1.7f), g = (k.gross ? 2.1f : 1.65f) * (da < 1 ? da * (2.2f - 1.2f * da) : 1);
        stelle(k.gross ? T_STAUBGOLD : T_STAUBKRISTALL, k.pos, h, T * .035f + nr, g, 0, k.gross ? Color{255, 226, 110, 255} : Color{206, 140, 255, 255}, .45f);
        if ((w.takt + nr * 13) % 34 == 0 && !viewRuhig) plus(FA::Funke, k.pos, h + .3f, .7f, 14, WHITE);
    }
}
static void kristallBoden(const Welt& w) {  // leuchtender Fleck darunter, damit man ihn überall gleich findet
    if (!w.wertung.an) return;
    int nr = 0;
    for (auto& k : w.wertung.k) {
        nr++;
        const float puls = .9f + .1f * sinf(float(w.takt) * .1f + float(nr));
        if (laenge(k.pos - kMitte) < 24) kreis(k.pos, .06f, (k.gross ? 1.f : .78f) * puls * std::min(1.f, float(k.t) / 16), k.gross ? KRISTALL_GOLD : Color{226, 190, 255, 255}, .1f, .4f);
    }
}
static std::vector<JuZahl> wertZahlen;
static bool wertEreignis(const Welt& w, const Ereignis& e) {
    switch (e.art) {
        case EA::WertPunkt: {
            const int wer = int(e.nach.z);
            for (auto& z : wertZahlen)  // gleiche Stelle, gleicher Augenblick: zusammenzählen
                if (w.takt - z.start < 8 && laenge(z.o - e.pos) < 1.2f) return z.n += int(e.wert), true;
            if (wertZahlen.size() < 14) wertZahlen.push_back({e.pos, 1.f, int(e.wert), w.takt, wer >= 0 && wer < 4 ? wer : -1});
            if (e.nach.x > 0) plus(FA::Ring, e.pos, .3f, 2.2f, 16, KRISTALL_LILA), ringsum(FA::Stern, e.pos, .7f, e.wert > 1 ? 10 : 5, .5f, 24, e.wert > 1 ? KRISTALL_GOLD : Color{226, 200, 255, 255}, .06f, .06f);
            return true;
        }
        case EA::WertLos: {
            const auto& r = w.wertung.regel;
            const std::string zeit = uhrzeit(r.dauer[size_t(w.stufe)] * TAKT);
            melden(r.art == WA::Zeit ? "So schnell ihr könnt!" : r.art == WA::Strecke ? "Sammelt unterwegs Staubkristalle!" : w.wertung.art == SA::Fussball ? (zeit + " Minuten: Schießt viele Tore!").c_str() : (zeit + " Minuten: Sammelt, so viel ihr könnt!").c_str(), GOLDGELB, 200);
            return true;
        }
        case EA::WertKnapp:
            melden("Noch zehn Sekunden!", GOLDGELB, 110);
            return true;
        case EA::WertEnde:
            snprintf(banner, 64, "Die Zeit ist um!"), banner2[0] = 0, bannerZeit = 120, jubelnAlle(w);
            return true;
        default:
            return false;
    }
}
// Oben rechts: Uhr, Zähler, drei Sterne und was bis zum nächsten fehlt
static void wertKopf(const Welt& w) {
    std::erase_if(wertZahlen, [&](auto& f) { return w.takt - f.start > 46 || w.takt < f.start; });
    for (auto& z : wertZahlen) {
        const float t = float(w.takt - z.start), v = std::clamp((46 - t) / 14, 0.f, 1.f);
        const Vector2 m = bildOrt({z.o.x, z.h + .6f + t * .035f, z.o.z}, kam);
        viewText(TextFormat("+%d", z.n), m.x, m.y - 16, (z.n >= 5 ? 44.f : z.n > 1 ? 36.f : 30.f) * (1 + .4f * std::max(0.f, 1 - t / 8)), mitA(z.wer >= 0 ? SPF[z.wer] : GOLDGELB, v), 1);
    }
    const auto& s = w.wertung;
    const int art = int(s.art), n = w.sterne();
    const bool zeit = s.regel.art == WA::Zeit, frist = s.regel.art == WA::Frist;
    constexpr float B = 182;
    static const std::initializer_list<SA> LINKS{SA::Ritt, SA::Busch, SA::Bruecke, SA::Licht, SA::Rollen, SA::Glocken, SA::Orgel, SA::Hof, SA::Armbrust, SA::Mauer};  // dort ist rechts oben schon etwas
    const float X = std::find(LINKS.begin(), LINKS.end(), s.art) != LINKS.end() ? 12.f : 1086.f;
    DrawRectangleRounded({X, 6, B, zeit ? 76.f : 112.f}, .2f, 8, {40, 30, 62, 210});
    float y = 8;
    const int takte = frist ? std::max(0, s.rest + TAKT - 1) : w.spielTakte;
    const bool eilt = frist && s.rest < 10 * TAKT;
    viewText(uhrzeit(takte).c_str(), X + B / 2, y, eilt ? 38 + 4 * sinf(w.takt * .2f) : 36, eilt ? Color{255, 150, 130, 255} : WHITE, 1), y += 36;
    if (!zeit) {
        static int letzte = 0, seit = 0;
        if (s.punkte != letzte) letzte = s.punkte, seit = w.takt;
        const float g = 42 * (1 + .25f * std::max(0.f, 1 - float(w.takt - seit) / 12));
        if (SA(art) == SA::Fussball) viewText(TextFormat("%d %s", s.punkte, wertWort(art, s.punkte)), X + B / 2, y, g, GOLDGELB, 1);
        else kristall2d(X + 46, y + 20, 15, false), viewText(TextFormat("%d", s.punkte), X + 74, y, g, GOLDGELB);
        y += 40;
    }
    dreiSterne(X + 42, y + 13, 9, n, 24);
    const int k = zeit ? n : n + 1, grenze = k >= 2 && k <= 3 ? sternGrenze(s.art, int(w.stufe), w.spielerzahl(), k) : 0;
    if (grenze > 0) viewText(zeit ? TextFormat("bis %s", uhrzeit(grenze).c_str()) : TextFormat("ab %d", grenze), X + B - 12, y, 25, {216, 206, 240, 255}, 2);
}
