// Was in den Minispielen zählt: Staubkristalle auf dem Feld, Zähler mit Uhr und Sternen, Texte für Auswahl und Schluss. Regeln in src/sim/wertung.cpp.
// Wird nur von view.cpp eingebunden
struct WertText {
    const char *zaehlt, *schwerer;
};
static constexpr WertText WERTTEXT[SPIELE] = {
    {"", ""},
    {"Jeder Apfel an den Baum bringt drei Kristalle. Ein Apfel auf den Kopf kostet einen.", "mehr Zeit, mehr Äpfel auf einmal"},
    {"Jeder Schleim im Brunnen zählt, mehrere kurz hintereinander noch mehr.", "mehr Zeit, dazu Knochlinge"},
    {"Je schneller alle Wagen weg sind, desto besser. Daneben schießen und Rammen kosten Zeit.", "mehr Runden, mehr und schnellere Wagen"},
    {"Bringt heile Kuchen ins Tal! Jeder zählt vier. Jeder Rums kostet sechs Kristalle.", "viel längere Fahrt, schneller, mehr im Weg"},
    {"Je schneller ihr alle Fahnen habt, desto besser. Umgeworfen werden kostet Zeit.", "mehr Kobolde, sie halten mehr aus"},
    {"Je schneller die Krake abtaucht, desto besser. Gepackt werden kostet Zeit.", "mehr Runden, die Arme schlagen öfter"},
    {"Leckereien zählen 2, Torten 4, eine überlistete Eule 3. Erwischt sie euch, sind drei weg.", "längerer Weg, schnellere Eulen, mehr Wächter"},
    {"Je schneller alle Brücken stehen, desto besser. Ins Wasser fallen kostet Zeit.", "breitere Bäche, die Flut kommt früher"},
    {"Fahrt durch die Tore und sammelt! Jeder Rums kostet zwei Kristalle.", "viel längere Fahrt, engere Tore"},
    {"Je schneller Funkel am Ziel ist, desto besser. Geht er aus, kostet das fünf Sekunden.", "längerer Weg, mehr Wind, weniger Funken"},
    {"Je schneller die Mauern fallen, desto besser. Schmilzt die Kugel, kostet das Zeit.", "mehr Mauern, mehr Gegner, heiße Sonne"},
    {"Je schneller alle Tore offen sind, desto besser. Wer Schneemann wird, kostet Zeit.", "längerer Weg, mehr Burgen"},
    {"Jeder Ton zählt, genau im Takt zwei. Falsche und verpasste kosten.", "mehr Strophen, schneller"},
    {"Die Uhr läuft: Schießt viele Tore! Gegentore werden abgezogen.", "mehr Zeit, besserer Torwart, mehr Knochlinge"},
    {"Jedes Würmchen in der Laterne zählt. Geklaute werden abgezogen.", "mehr Zeit, scheuere Würmchen, mehr Falter"},
    {"Jeder Ton bringt fünf. Ein Fass am Kopf kostet zwei.", "mehr Zeit, schnellere Scheibe"},
    {"Rollt über die Noten und kegelt alles um! Rempler und Stürze kosten.", "längerer Weg, steiler, mehr im Weg"},
    {"Jeder richtige Ton zählt, die ganze Melodie drei dazu. Ein falscher kostet drei.", "mehr Zeit, längere Melodien"},
    {"Jeder Ton zählt, genau getroffen zwei. Geklaute Noten kosten zwei.", "mehr Runden, schneller"},
    {"Jede Torte, die am Ende noch da ist, zählt.", "mehr und schnellere Diebe, weniger Bauzeit"},
    {"Jeder Treffer zählt, ein ganzes Schloss drei. Verlorene Steine kosten.", "mehr Runden, mehr Gegner, weniger Steine"},
    {"Trefft viele, die Goldenen bringen fünf. Niesen kostet drei!", "mehr Zeit, schneller, sie werfen mehr"},
    {"Jeder Kobold zählt, die Dicken drei. Ein Huhn kostet drei!", "mehr Zeit, sie schauen nur ganz kurz heraus"},
    {"Je schneller die Mauer weg ist, desto besser. Fällt die Kugel, kostet das Zeit.", "dickere Mauer, schnellere Bälle"},
    {"Jede Zutat zählt, jede fertige Suppe drei. Falsches und Überkochen kosten.", "mehr Zeit, kocht schneller über"},
    {"Jeder Teller im Stapel zählt, die großen drei. Scherben kosten zwei.", "mehr Zeit, sie fliegen schneller"},
    {"Jeder Ring zählt, gute Stöße zwei bis vier. Stürze kosten drei.", "mehr Anritte, schnellere Pferde"},
    {"Jede Note zählt, ein verwirrter Geist zwei. Erwischt werden kostet vier.", "mehr Zeit, schnellere Geister"},
    {"Je schneller ihr drüben seid, desto besser. Ins Wasser fallen kostet Zeit.", "längerer Weg, Planken sinken schneller"},
    {"Sammelt Kristalle und läutet die Glocken! Jeder Rums kostet vier.", "längere Fahrt, mehr Felsen und Krabben"},
    {"Alles im Karren zählt, Schweres drei. Was Krabben oder Wellen holen, kostet.", "mehr Zeit, mehr Krabben"},
    {"Jede Muschel zählt zwei, die große vier. Geht die Luft aus, kostet es vier.", "mehr Zeit, weniger Luft, mehr Quallen"},
    {"Je schneller das Licht am Kristall ist, desto besser.", "mehr Rätsel, mehr Motten"},
    {"Jedes Boot daheim bringt drei. Geht das Feuer aus, kostet es drei.", "mehr Zeit, mehr Boote, das Feuer brennt kürzer"},
    {"Jeder Treffer zählt, Schätze drei, Türme fünf. Rempler und Lecks kosten.", "längere Fahrt, die Türme schießen öfter"},
    {"Jede Mauer, die hält, zählt. Ein Kind zwei. Zerbrochene kosten zwei.", "mehr Fluten, weniger Zeit zum Bauen"},
    {"Sammelt Kristalle und rettet die Mäuse! Heiße Füße kosten zwei.", "längerer Weg, schnellere Lava"},
    {"Jeder Feuerstein zählt. Rempler und Diebe kosten.", "längere Fahrt, mehr Fledermäuse"},
    {"Je schneller alle Mäuse da sind, desto besser. Verlorene Eimer kosten Zeit.", "mehr Brücken, Steine werden schnell heiß"},
    {"Je schneller alle Spuren weg sind, desto besser. Heiße Füße kosten Zeit.", "mehr Geister, kältere Füße"},
    {"Jeder Funke zählt, goldene drei. Was daneben fällt, kostet.", "mehr Runden, mehr und schnellere Funken"},
    {"Je schneller alles zugleich klappt, desto besser. Autsch kostet Zeit.", "Eis und Glut halten kürzer"},
    {"Kitzelt Fusseln weg und fangt Kristalle! Herunterfallen kostet zwei.", "mehr Fusseln, mehr Wind"},
    {"", ""},
    {"Fliegt durch die Kristalle! Ringe zählen drei. Rempler und Geier kosten drei.", "längerer Flug, engere Lücken"},
    {"Jeder richtige Krug bringt zwei, alle richtig drei dazu. Falsche kosten.", "mehr Zeit, mehr und schnellere Züge"},
    {"Jede Mumie zählt, die Dicken drei. Liegen alle auf einmal, gibt es drei dazu.", "mehr Zeit, schnellere und mehr dicke Mumien"},
    {"Je schneller sich die Sphinx erinnert, desto besser. Falsch geraten kostet Zeit.", "mehr Runden, mehr Säulen, die Tafel geht öfter zu"},
    {"Fliegen zählen eins, goldene drei, der Brummer fünf. Daneben kostet einen.", "mehr Zeit, schnellere Fliegen, zähere Brummer"},
    {"Je schneller der Nebel leer ist, desto besser. Wer sich erschrecken lässt, verliert Zeit.", "mehr Geister, schmaleres Licht, der Blitz lädt länger"},
    {"Je schneller alle Kröten im Wasser sind, desto besser. Jeder eigene Plumps kostet Zeit.", "mehr Kröten, kräftigere Bauchklatscher, das Blatt wird rutschiger"},
    {"Je schneller alles blitzt und die Tuba heraus ist, desto besser. Verklebte Zähne, Wellen und Zwicker kosten Zeit.", "mehr staubige Zähne, mehr Schleime, schnellere Wellen, kürzeres Aaaa"},
    {"Je schneller alle unten sind, desto besser. Wer platt ist, verliert Zeit.", "tiefere Abschnitte, mehr Edelsteine und graue Steine, zusammen stampfen wird knapper"},
    {"Je schneller alle im Bett sind, desto besser. Jeder Plumps ins Moos kostet zwei Sekunden.", "mehr Kinder, mehr auf einmal, kleinere Hüte"},
    {"Je schneller er zugedeckt schläft, desto besser. Jedes Erwischtwerden kostet zwei Sekunden.", "mehr Kuschelsachen, kürzeres Schnarchen, und er schaut länger hin"},
    {"Je seltener ein Haus herunterfällt, desto besser. Jedes gefallene Haus kostet drei Sekunden.", "Er wackelt öfter und stärker und sagt es kürzer vorher an"},
    {"", ""}};
static_assert(WERTTEXT[SPIELE - 1].zaehlt, "je Minispiel eine Zeile");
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
static float wertHoch(const Welt& w, V2 o) {  // im Schacht steht die Zahl neben dem, den es betrifft
    if (w.spiel.art != SA::Buddeln) return 0;
    float nah = 3, h = 0;
    for (size_t i = 0; i < 4; i++)
        if (w.sp[i].aktiv && std::fabs(w.sp[i].pos.x - o.x) < nah) nah = std::fabs(w.sp[i].pos.x - o.x), h = w.buHoch(w.buddel.wer[i].y);
    return h;
}
static bool wertEreignis(const Welt& w, const Ereignis& e) {
    switch (e.art) {
        case EA::WertPunkt: {
            const int wer = int(e.nach.z);
            for (auto& z : wertZahlen)  // gleiche Stelle, gleicher Augenblick: zusammenzählen
                if (w.takt - z.start < 8 && laenge(z.o - e.pos) < 1.2f) if (z.n > 0) return z.n += int(e.wert), true;
            if (wertZahlen.size() < 14) wertZahlen.push_back({e.pos, 1.f + wertHoch(w, e.pos), int(e.wert), w.takt, wer >= 0 && wer < 4 ? wer : -1});
            if (e.nach.x > 0) plus(FA::Ring, e.pos, .3f, 2.2f, 16, KRISTALL_LILA), ringsum(FA::Stern, e.pos, .7f, e.wert > 1 ? 10 : 5, .5f, 24, e.wert > 1 ? KRISTALL_GOLD : Color{226, 200, 255, 255}, .06f, .06f);
            return true;
        }
        case EA::WertFehler:
            if (e.wert > 0 && wertZahlen.size() < 14) wertZahlen.push_back({e.pos, 1.9f + wertHoch(w, e.pos) + (w.spiel.art == SA::Kugel ? w.skHoehe(e.pos - w.steinkugel.pos) : 0.f), -int(e.wert), w.takt, -1});
            return true;
        case EA::WertLos: {
            if (w.bossKampf()) return true;  // beim Boss zählt der Boss, die Uhr sieht man auch so
            const auto& r = w.wertung.regel;
            const std::string zeit = uhrzeit(r.dauer[size_t(w.stufe)] * TAKT);
            melden(r.art == WA::Zeit ? "Schnell und ohne Fehler!" : r.art == WA::Strecke ? "Sammelt Kristalle! Fehler kosten welche" : w.wertung.art == SA::Fussball ? (zeit + " Minuten: Schießt viele Tore!").c_str() : (zeit + " Minuten: Sammelt, so viel ihr könnt!").c_str(), GOLDGELB, 110);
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
        const int n = std::abs(z.n);
        viewText(z.n > 0 ? TextFormat("+%d", n) : w.wertung.regel.art == WA::Zeit ? TextFormat("+%d s", n) : TextFormat("-%d", n), m.x, m.y - 16, (n >= 5 ? 44.f : n > 1 ? 36.f : 30.f) * (1 + .4f * std::max(0.f, 1 - t / 8)), mitA(z.n < 0 ? Color{255, 110, 96, 255} : z.wer >= 0 ? SPF[z.wer] : GOLDGELB, v), 1);
    }
    const auto& s = w.wertung;
    const int art = int(s.art), n = w.sterne();
    const bool zeit = s.regel.art == WA::Zeit, frist = s.regel.art == WA::Frist;
    constexpr float B = 182;
    static const std::initializer_list<SA> LINKS{SA::Ritt, SA::Busch, SA::Bruecke, SA::Licht, SA::Rollen, SA::Glocken, SA::Orgel, SA::Hof, SA::Armbrust, SA::Mauer};  // dort ist rechts oben schon etwas
    const float X = std::find(LINKS.begin(), LINKS.end(), s.art) != LINKS.end() ? 12.f : 1086.f;
    DrawRectangleRounded({X, 6, B, zeit ? 76.f : 112.f}, .2f, 8, {40, 30, 62, 210});
    float y = 8;
    const int takte = frist ? std::max(0, s.rest + TAKT - 1) : zeit ? w.wert() : w.spielTakte;
    const bool eilt = frist && s.rest < 10 * TAKT;
    static int fehler = 0, rot = 0;  // kurz rot, wenn etwas danebenging
    if (s.fehler != fehler) rot = s.fehler > fehler ? w.takt : -99, fehler = s.fehler;
    const bool weh = w.takt - rot >= 0 && w.takt - rot < 36;
    viewText(uhrzeit(takte).c_str(), X + B / 2, y, eilt ? 38 + 4 * sinf(w.takt * .2f) : 36, eilt || (weh && zeit) ? Color{255, 150, 130, 255} : WHITE, 1), y += 36;
    if (!zeit) {
        static int letzte = 0, seit = 0;
        if (s.punkte != letzte || w.takt < seit) letzte = s.punkte, seit = w.takt;
        const float g = 42 * (1 + .25f * std::max(0.f, 1 - float(w.takt - seit) / 12));
        if (SA(art) == SA::Fussball) viewText(TextFormat("%d %s", s.punkte, wertWort(art, s.punkte)), X + B / 2, y, g, weh ? Color{255, 130, 112, 255} : GOLDGELB, 1);
        else kristall2d(X + 46, y + 20, 15, false), viewText(TextFormat("%d", s.punkte), X + 74, y, g, weh ? Color{255, 130, 112, 255} : GOLDGELB);
        y += 40;
    }
    dreiSterne(X + 42, y + 13, 9, n, 24);
    const int k = zeit ? n : n + 1, grenze = k >= 2 && k <= 3 ? sternGrenze(s.art, int(w.stufe), w.spielerzahl(), k) : 0;
    if (grenze > 0) viewText(zeit ? TextFormat("bis %s", uhrzeit(grenze).c_str()) : TextFormat("ab %d", grenze), X + B - 12, y, 25, {216, 206, 240, 255}, 2);
}
