// Boss mit Ziel: die Punkte unter der Bossleiste, die Zeichen der Farbsprache (signal.h) an den Dingen der Aufgabe, Worte und Funken. Teil von view.cpp
// Neue Aufgabe: eine Zeile hier, ein Bild in zielSymbol. Anleitung: docs/BOSSBAUSTEIN.md
struct ZielWorte {
    char taste;         // S: laufen
    const char* text;   // höchstens fünf Wörter
    const char* nein;   // Schlag auf den Panzer
    const char* ja;     // ein Stück ist erledigt
};
static const ZielWorte ZIELWORTE[ZIELARTEN] = {  // in der Reihenfolge von ZS in sim.h
    {'S', "", "Zu hart!", ""},
    {'A', "Goldapfel zurückschlagen!", "Zu hart! Erst die Goldäpfel!", "Treffer!"},
    {'S', "An einen Baum locken!", "Zu hart! Lock ihn an einen Baum!", "Rums!"},
    {'A', "Ast abhauen!", "Zu hart! Erst die Äste!", "Ast ab!"},
    {'S', "Zwei Wurzeln zusammenlocken!", "Zu hart! Erst die Wurzeln!", "Verknotet!"},
    {'Y', "Knallfass an seine Nase werfen!", "Zu hart! Hol ein Knallfass!", "Rums!"},
    {'Y', "Fliegt er? Funkenfass werfen!", "Funkenfass, wenn er fliegt!", "Bzzt!"},
    {'A', "Staubkristalle zerschlagen!", "Zu hart! Erst die Kristalle!", "Klirr!"},
    {'Y', "Klangstein in der Faust wecken!", "Zu hart! Weckt den Klangstein!", "Er klingt!"},
    {'Y', "Rassel ausschütteln!", "Zu hart! Erst die Rassel!", "Ausgeschüttelt!"},
    {'A', "Knallfass auf den Helm werfen!", "Zu hart! Erst der Helm!", "Helm ab!"},
    {'A', "Torte in sein Gesicht werfen!", "Zu hart! Erst die Torte!", "Platsch!"},
    {'A', "Klunker abhauen!", "Zu hart! Erst die Klunker!", "Klirr!"},
    {'A', "Pilze auf ihn schießen!", "Zu hart! Schieß Pilze auf ihn!", "Puff!"},
    {'S', "Mit der Krone weglaufen!", "Zu hart! Hol die Krone!", "Bonk!"},
    {'Y', "Am Seil ziehen!", "Zu hart! Zieh am Seil!", "Ins Heu!"},
    {'Y', "Stolperseil spannen!", "Zu hart! Spann das Seil!", "Gestolpert!"},
    {'S', "Schneekugel zum Turm rollen!", "Zu hart! Roll die Schneekugel!", "Rums!"},
    {'S', "Ins Feuer locken!", "Zu hart! Lock ihn ins Feuer!", "Aufgetaut!"},
    {'S', "Unter den Eiszapfen locken!", "Zu hart! Lock ihn unter den Zapfen!", "Klirr!"},
    {'A', "Seil über ihm durchhauen!", "Zu hart! Lock ihn unter einen Leuchter!", "Volltreffer!"},
    {'A', "Auf den Kopf hauen!", "Zu hart! Hau auf seinen Kopf!", "Bonk!"},
    {'A', "Kugel zurückschlagen!", "Zu hart! Schlag ihre Kugeln zurück!", "Umgehauen!"},
    {'A', "Kugel in den Turm schlagen!", "Zu hart! Schlag die Kugeln zurück!", "Einer ist raus!"},
    {'S', "Auf den Krakenarm stellen!", "Zu hart! Lass dich aufs Dach werfen!", "Rums aufs Dach!"},
    {'A', "Schlösser abhauen!", "Zu hart! Hau die Schlösser ab!", "Klack!"},
    {'A', "Anker packen und wegrennen!", "Zu hart! Pack den Anker und zieh!", "Ratsch!"},
};
static void zielSymbol(ZS a, Vector2 m, float g) {  // g: halbe Größe
    const Color holz{150, 104, 66, 255}, hell{238, 206, 150, 255}, gruen{104, 176, 86, 255}, rand{40, 30, 62, 255};
    switch (a) {
        case ZS::Apfel:
            DrawCircleV({m.x, m.y + .1f * g}, .8f * g, rand), DrawCircleV({m.x, m.y + .1f * g}, .66f * g, {255, 206, 66, 255});
            DrawCircleV({m.x - .24f * g, m.y - .14f * g}, .18f * g, {255, 246, 200, 255});
            DrawLineEx({m.x, m.y - .5f * g}, {m.x + .12f * g, m.y - .98f * g}, .17f * g, holz);
            DrawEllipse(int(m.x + .42f * g), int(m.y - .78f * g), .32f * g, .16f * g, gruen);
            break;
        case ZS::Baum:
            DrawRectangleRounded({m.x - .2f * g, m.y, .4f * g, .95f * g}, .3f, 4, holz);
            for (V2 q : {V2{-.42f, -.1f}, V2{.42f, -.1f}, V2{0, -.5f}}) DrawCircleV({m.x + q.x * g, m.y + q.z * g}, .52f * g, rand);
            for (V2 q : {V2{-.42f, -.1f}, V2{.42f, -.1f}, V2{0, -.5f}}) DrawCircleV({m.x + q.x * g, m.y + q.z * g}, .43f * g, gruen);
            break;
        case ZS::Ast:
            for (int k = 0; k < 2; k++) {
                const float d = k ? 0 : .14f * g;
                const Color c = k ? holz : rand;
                DrawLineEx({m.x - .85f * g - d, m.y + .6f * g}, {m.x + .5f * g, m.y - .3f * g}, .44f * g + 2 * d, c);
                DrawLineEx({m.x + .1f * g, m.y}, {m.x + .2f * g, m.y - .8f * g}, .2f * g + 2 * d, c);
                DrawLineEx({m.x + .4f * g, m.y - .25f * g}, {m.x + .95f * g, m.y - .75f * g}, .2f * g + 2 * d, c);
            }
            DrawCircleV({m.x - .82f * g, m.y + .58f * g}, .25f * g, hell);
            break;
        case ZS::Wurzel:
            for (int k = 0; k < 2; k++) {
                const float d = k ? .24f : .42f;
                for (float s : {-1.f, 1.f})
                    DrawSplineSegmentBezierCubic({m.x - s * .85f * g, m.y + .8f * g}, {m.x - s * .7f * g, m.y - .5f * g}, {m.x + s * .7f * g, m.y + .5f * g}, {m.x + s * .8f * g, m.y - .85f * g}, d * g, k ? holz : rand);
            }
            DrawCircleV(m, .3f * g, {255, 206, 66, 255});
            break;
        case ZS::Knallfass:
        case ZS::Funkenfass: {
            const Color c = a == ZS::Knallfass ? Color{238, 96, 88, 255} : Color{84, 150, 255, 255};
            DrawEllipse(int(m.x), int(m.y + .12f * g), .74f * g, .86f * g, rand), DrawEllipse(int(m.x), int(m.y + .12f * g), .6f * g, .72f * g, c);
            for (float y : {-.22f, .42f}) DrawRectangleV({m.x - .62f * g, m.y + y * g}, {1.24f * g, .12f * g}, rand);
            if (a == ZS::Knallfass) DrawLineEx({m.x, m.y - .7f * g}, {m.x + .3f * g, m.y - 1.02f * g}, .12f * g, holz), DrawCircleV({m.x + .34f * g, m.y - 1.f * g}, .17f * g, {255, 206, 66, 255});
            else DrawTriangle({m.x + .16f * g, m.y - .3f * g}, {m.x - .28f * g, m.y + .22f * g}, {m.x + .04f * g, m.y + .2f * g}, {255, 240, 150, 255}), DrawTriangle({m.x + .28f * g, m.y + .04f * g}, {m.x - .06f * g, m.y + .06f * g}, {m.x - .16f * g, m.y + .6f * g}, {255, 240, 150, 255});
            break;
        }
        case ZS::Kristall:
        case ZS::Klunker: {
            const Color c = a == ZS::Kristall ? Color{190, 120, 240, 255} : Color{255, 96, 130, 255};
            for (int k = 0; k < 2; k++) DrawPoly({m.x, m.y}, 6, g * (k ? .8f : .98f), 0, k ? c : rand);
            DrawTriangle({m.x - .1f * g, m.y - .62f * g}, {m.x - .5f * g, m.y - .1f * g}, {m.x, m.y - .1f * g}, {255, 255, 255, 170});
            break;
        }
        case ZS::Faust:
            DrawCircleV(m, .95f * g, rand), DrawCircleV(m, .8f * g, {186, 160, 214, 255});
            DrawCircleV({m.x - .2f * g, m.y + .32f * g}, .24f * g, rand), DrawRectangleRounded({m.x - .06f * g, m.y - .55f * g, .14f * g, .9f * g}, 1, 4, rand), DrawRectangleRounded({m.x, m.y - .55f * g, .42f * g, .22f * g}, .5f, 4, rand);
            break;
        case ZS::Rassel:
            for (int k = 0; k < 2; k++) {
                const float d = k ? 0 : .1f * g;
                DrawLineEx({m.x - .75f * g, m.y + .75f * g}, {m.x + .1f * g, m.y - .1f * g}, .24f * g + 2 * d, k ? hell : rand);
                DrawCircleV({m.x + .25f * g, m.y - .25f * g}, .52f * g + d, k ? Color{255, 206, 66, 255} : rand);
            }
            break;
        case ZS::Helm:
            for (int k = 0; k < 2; k++) DrawCircleSector({m.x, m.y + .3f * g}, (k ? .74f : .9f) * g, 180, 360, 20, k ? Color{150, 166, 200, 255} : rand);
            DrawRectangleRounded({m.x - .98f * g, m.y + .22f * g, 1.96f * g, .3f * g}, .5f, 4, rand);
            break;
        case ZS::Torte:
            DrawRectangleRounded({m.x - .85f * g, m.y, 1.7f * g, .75f * g}, .3f, 6, rand), DrawRectangleRounded({m.x - .72f * g, m.y + .12f * g, 1.44f * g, .5f * g}, .3f, 6, {244, 190, 120, 255});
            for (float x : {-.45f, 0.f, .45f}) DrawCircleV({m.x + x * g, m.y}, .32f * g, WHITE);
            DrawCircleV({m.x, m.y - .42f * g}, .2f * g, {240, 60, 80, 255});
            break;
        case ZS::Pilz:
            DrawRectangleRounded({m.x - .3f * g, m.y, .6f * g, .85f * g}, .5f, 4, rand), DrawRectangleRounded({m.x - .2f * g, m.y, .4f * g, .76f * g}, .5f, 4, hell);
            DrawCircleSector({m.x, m.y + .12f * g}, .92f * g, 180, 360, 20, rand), DrawCircleSector({m.x, m.y + .04f * g}, .76f * g, 180, 360, 20, {240, 104, 92, 255});
            for (float s : {-.4f, .1f, .5f}) DrawCircleV({m.x + s * g, m.y - (s == .1f ? .48f : .2f) * g}, .13f * g, WHITE);
            break;
        case ZS::Krone:
            for (int k = 0; k < 2; k++) {
                const float d = k ? 0 : .12f * g;
                const Color c = k ? Color{255, 206, 66, 255} : rand;
                DrawRectangleRec({m.x - .75f * g - d, m.y + .1f * g - d, 1.5f * g + 2 * d, .55f * g + 2 * d}, c);
                for (float s : {-.5f, 0.f, .5f}) DrawTriangle({m.x + s * g, m.y - .72f * g - d}, {m.x + (s - .25f) * g - d, m.y + .15f * g}, {m.x + (s + .25f) * g + d, m.y + .15f * g}, c);
            }
            break;
        case ZS::Seil:
        case ZS::Falle:
            for (int k = 0; k < 2; k++) {
                const float d = k ? .16f : .32f;
                if (a == ZS::Seil) DrawLineEx({m.x, m.y - .95f * g}, {m.x, m.y + .5f * g}, d * g, k ? hell : rand), DrawRing({m.x, m.y + .55f * g}, (.34f - d / 2) * g, (.34f + d / 2) * g, 0, 360, 24, k ? hell : rand);
                else {
                    for (float s : {-.75f, .75f}) DrawLineEx({m.x + s * g, m.y - .7f * g}, {m.x + s * g, m.y + .8f * g}, (d + .12f) * g, k ? holz : rand);
                    DrawLineEx({m.x - .75f * g, m.y}, {m.x + .75f * g, m.y}, d * g, k ? hell : rand);
                }
            }
            break;
        case ZS::Schneekugel:
            DrawCircleV(m, .85f * g, rand), DrawCircleV(m, .7f * g, {214, 232, 250, 255}), DrawCircleV({m.x - .16f * g, m.y - .18f * g}, .42f * g, WHITE);
            break;
        case ZS::Feuer:
            for (int k = 0; k < 3; k++) {
                const float r = std::array{.72f, .56f, .3f}[size_t(k)];
                const Color c = std::array{rand, Color{244, 116, 50, 255}, Color{255, 222, 90, 255}}[size_t(k)];
                DrawCircleV({m.x, m.y + .3f * g}, r * g, c), DrawTriangle({m.x, m.y + (.3f - 1.85f * r) * g}, {m.x - r * .92f * g, m.y + .1f * g}, {m.x + r * .92f * g, m.y + .1f * g}, c);
            }
            break;
        case ZS::Zapfen:
            for (int k = 0; k < 2; k++) {
                const float d = k ? 0 : .13f * g;
                const Color c = k ? Color{150, 214, 250, 255} : rand;
                DrawTriangle({m.x, m.y + .95f * g + d}, {m.x + .42f * g + d, m.y - .3f * g}, {m.x - .42f * g - d, m.y - .3f * g}, c);
                for (float s : {-.45f, 0.f, .45f}) DrawCircleV({m.x + s * g, m.y - .45f * g}, .36f * g + d, k ? WHITE : rand);
            }
            break;
        case ZS::Leuchter:
            DrawLineEx({m.x, m.y - g}, {m.x, m.y - .2f * g}, .14f * g, holz);
            DrawTriangle({m.x, m.y - .55f * g}, {m.x - .8f * g, m.y + .4f * g}, {m.x + .8f * g, m.y + .4f * g}, rand);
            DrawTriangle({m.x, m.y - .3f * g}, {m.x - .5f * g, m.y + .3f * g}, {m.x + .5f * g, m.y + .3f * g}, {255, 240, 206, 255});
            DrawRectangleRounded({m.x - .95f * g, m.y + .3f * g, 1.9f * g, .3f * g}, 1, 4, holz);
            for (float x : {-.75f, 0.f, .75f}) DrawCircleV({m.x + x * g, m.y + .08f * g}, .2f * g, {255, 206, 66, 255});
            break;
        case ZS::Kopf:
            DrawCircleV({m.x, m.y - .1f * g}, .78f * g, rand), DrawRectangleRounded({m.x - .5f * g, m.y + .2f * g, g, .72f * g}, .3f, 4, rand);
            DrawCircleV({m.x, m.y - .1f * g}, .64f * g, {240, 236, 226, 255}), DrawRectangleRounded({m.x - .38f * g, m.y + .2f * g, .76f * g, .58f * g}, .3f, 4, {240, 236, 226, 255});
            for (float s : {-1.f, 1.f}) DrawCircleV({m.x + s * .28f * g, m.y - .02f * g}, .2f * g, rand);
            for (float x : {-.12f, .12f}) DrawRectangleV({m.x + x * g - .03f * g, m.y + .5f * g}, {.06f * g, .28f * g}, rand);
            break;
        case ZS::Kugel:
        case ZS::Turm:
            if (a == ZS::Turm)
                for (int k = 0; k < 3; k++) DrawRectangleRounded({m.x + .1f * g, m.y + (.36f - .62f * float(k)) * g, .8f * g, .56f * g}, .25f, 4, rand), DrawRectangleRounded({m.x + .18f * g, m.y + (.43f - .62f * float(k)) * g, .64f * g, .42f * g}, .25f, 4, k ? Color{150, 160, 214, 255} : Color{255, 150, 90, 255});
            DrawCircleV({m.x - (a == ZS::Turm ? .45f : 0) * g, m.y + .2f * g}, (a == ZS::Turm ? .46f : .74f) * g, rand);
            DrawCircleV({m.x - (a == ZS::Turm ? .55f : .2f) * g, m.y + (a == ZS::Turm ? .08f : 0) * g}, (a == ZS::Turm ? .12f : .2f) * g, {190, 196, 224, 255});
            DrawLineEx({m.x - (a == ZS::Turm ? .3f : -.3f) * g, m.y - (a == ZS::Turm ? .2f : .4f) * g}, {m.x - (a == ZS::Turm ? .12f : -.56f) * g, m.y - (a == ZS::Turm ? .52f : .86f) * g}, .14f * g, holz);
            DrawCircleV({m.x - (a == ZS::Turm ? .12f : -.56f) * g, m.y - (a == ZS::Turm ? .52f : .86f) * g}, .2f * g, {255, 206, 66, 255});
            break;
        case ZS::Dach:  // Haus mit Riss, und jemand fällt darauf
            DrawRectangleRounded({m.x - .6f * g, m.y + .1f * g, 1.2f * g, .8f * g}, .2f, 4, rand), DrawRectangleRounded({m.x - .46f * g, m.y + .2f * g, .92f * g, .58f * g}, .2f, 4, {150, 206, 226, 255});
            DrawTriangle({m.x, m.y - .5f * g}, {m.x - .95f * g, m.y + .3f * g}, {m.x + .95f * g, m.y + .3f * g}, rand), DrawTriangle({m.x, m.y - .3f * g}, {m.x - .66f * g, m.y + .2f * g}, {m.x + .66f * g, m.y + .2f * g}, {232, 104, 88, 255});
            DrawLineEx({m.x, m.y - .2f * g}, {m.x + .2f * g, m.y + .2f * g}, .12f * g, rand), DrawLineEx({m.x + .2f * g, m.y + .2f * g}, {m.x - .06f * g, m.y + .6f * g}, .12f * g, rand);
            DrawCircleV({m.x, m.y - .74f * g}, .26f * g, {255, 206, 66, 255});
            break;
        case ZS::Schloss:
            DrawRing({m.x, m.y - .2f * g}, .34f * g, .56f * g, 180, 360, 20, rand), DrawRectangleV({m.x - .56f * g, m.y - .22f * g}, {.22f * g, .34f * g}, rand), DrawRectangleV({m.x + .34f * g, m.y - .22f * g}, {.22f * g, .34f * g}, rand);
            DrawRectangleRounded({m.x - .78f * g, m.y - .02f * g, 1.56f * g, .98f * g}, .25f, 5, rand), DrawRectangleRounded({m.x - .64f * g, m.y + .12f * g, 1.28f * g, .7f * g}, .25f, 5, {255, 206, 66, 255});
            DrawCircleV({m.x, m.y + .38f * g}, .17f * g, rand), DrawRectangleV({m.x - .07f * g, m.y + .4f * g}, {.14f * g, .3f * g}, rand);
            break;
        case ZS::Anker:
            DrawRing({m.x, m.y - .72f * g}, .12f * g, .28f * g, 0, 360, 20, rand);
            DrawLineEx({m.x, m.y - .5f * g}, {m.x, m.y + .85f * g}, .24f * g, rand), DrawLineEx({m.x - .5f * g, m.y - .24f * g}, {m.x + .5f * g, m.y - .24f * g}, .2f * g, rand);
            DrawRing({m.x, m.y + .1f * g}, .62f * g, .86f * g, 0, 180, 24, rand);
            for (float s : {-1.f, 1.f}) DrawPoly({m.x + s * .76f * g, m.y + .06f * g}, 3, .32f * g, -90, rand);
            break;
        case ZS::Keine: break;
    }
}
static float zielGross = 0;  // wer lange nicht weiterkommt, liest auch, was zu tun ist
static bool zielZeigt(const Welt& w) { return (w.hatZiel() || w.eigenerBoss()) && bossDa(w) && !w.wahlZeit && !w.gewonnen && !w.verloren; }
// Gelb atmet nur, was gerade dran ist. Zu einem Baum läuft man schon hin, bevor er losrennt
static bool zielWichtig(const Welt& w, const ZielOrt& o) { return o.jetzt || w.aufgabe() == ZS::Baum; }
SigTon zielTon(const Welt& w, V2 ort) {
    if (zielZeigt(w))
        for (auto& o : w.zielOrte())
            if (zielWichtig(w, o) && laenge(o.ort - ort) < .3f) return sigNutzenTon(float(w.takt));
    return {};
}
// Für Bosse, die ihre Farbe selbst mischen: Panzer oder offen, sonst bleibt t
static Toenung zielHaut(const Welt& w, Toenung t) {
    ZielOrt o;
    if (t.s > 0 || !zielZeigt(w)) return t;
    const SigTon s = w.eigenOffen(o) ? sigOffenTon(float(w.takt)) : w.eigenPanzer() ? sigPanzerTon(zielPrallt) : SigTon{};
    return {s.c, s.s};
}
struct Astflug {  // ein abgehauener Ast segelt davon
    V2 p;
    float dreh = 0, t = 99, seite = 1;
};
static std::array<Astflug, 2> astflug;
static void zielTaktBild(const Welt& w) {
    for (auto& a : astflug) a.t = bossDa(w) ? std::min(99.f, a.t + 1) : 99;
    zielPrallt = std::max(0.f, zielPrallt - 1.f / 24), zielSchaut = std::max(0, zielSchaut - 1);
    static int offen = 0;
    if (!zielZeigt(w)) return void(offen = zielSchaut = 0);
    const auto orte = w.zielOrte();
    int n = 0;
    for (auto& o : orte)
        if (o.jetzt && ++n > offen) zielSchaut = 40, zielSchautHin = o.ort;  // da liegt etwas offen: Er zuckt und schaut hin
    offen = n;
    zielGross += (((w.aufgabe() != ZS::Keine && w.boss.panzer.seit > 25 * TAKT) || w.eigenRatlos() > 25 * TAKT ? 1.f : 0.f) - zielGross) * .08f;
}
static void zielFunken(const Welt& w) {
    if (!zielZeigt(w)) return;
    for (auto& o : w.zielOrte())
        if (zielWichtig(w, o)) sigNutzenFunken(o.ort, o.gross, o.hoch, int(w.takt));
}
// Goldene Winkel laufen am Boden vom Ding zum Boss: Dorthin muss es
static void zielWinkel(V2 von, V2 nach, float T) {
    const float l = laenge(nach - von);
    const V2 e = norm(nach - von), q{-e.z, e.x};
    for (float x = 1.5f + fmodf(T * .06f, 1.5f); x < l; x += 1.5f)
        for (int k = 0; k < 2; k++)
            for (float s : {-1.f, 1.f}) {
                const V2 o = von + e * x, a = q * s;
                const float d = k ? 0 : .09f;
                viereck(o + e * (.1f + d), o - e * (.34f + d), o + a * (.62f + d) - e * (.86f + d), o + a * (.62f + d) - e * (.42f - d), .062f + .004f * float(k), k ? sigHell(SIG_GELB, .95f) : sigHell(SIG_SAUM, .5f));
            }
}
static bool zielZwei(const Welt& w) { return (w.boss.art == BA::Schleimkoenig || w.boss.art == BA::Wichtelturm) && w.boss.teil[1] >= 0; }  // zwei Körper
static V2 zielLiegt(const Welt& w) { return w.ge[size_t(w.boss.teil[3] >= 0 ? w.boss.teil[3] : w.boss.vorn())].pos; }
static void zielBoden(const Welt& w) {
    if (!zielZeigt(w)) return;
    const float t = float(w.takt);
    for (auto& o : w.zielOrte())
        if (zielWichtig(w, o)) sigNutzenBoden(o.ort, o.gross * (1 + .25f * zielGross), t);
        else sigBaldBoden(o.ort, o.gross);
    if (w.eigenerBoss()) {
        const auto& g = w.ge[size_t(w.boss.vorn())];
        if (w.eigenPanzer() && !w.boss.luft && w.gross.tief < .3f && w.berta.tief < .3f) sigPanzerBoden(g.pos, w.boss.art == BA::Knarz ? 3.3f : g.dick + .75f);
        if (ZielOrt o; w.eigenOffen(o)) sigOffenBoden(o.ort, o.gross, t);
        return;
    }
    if (w.aufgabe() == ZS::Pilz)
        for (auto& o : w.zielOrte())
            if (const V2 b = w.ge[size_t(w.boss.vorn())].pos, e = norm(b - o.ort); laenge(b - o.ort) > 5) zielWinkel(o.ort, o.ort + e * std::min(4.2f, laenge(b - o.ort) - 2.4f), t);
    for (int k = 0; k < (zielZwei(w) ? 2 : 1); k++) {
        const auto& g = w.ge[size_t(zielZwei(w) ? w.boss.teil[size_t(k)] : w.boss.vorn())];
        if (w.panzerDa()) sigPanzerBoden(g.pos, g.dick + .75f);
        if (w.boss.z == BZ::Wanken) sigOffenBoden(zielZwei(w) ? g.pos : zielLiegt(w), w.boss.teil[3] >= 0 ? 1.9f : g.dick + 1.3f, t);
    }
}
static void zielPfeile(const Welt& w) {
    if (!zielZeigt(w)) return;
    const float t = float(w.takt);
    for (auto& o : w.zielOrte()) {
        if (!zielWichtig(w, o)) continue;
        const Vector2 b = bildOrt({o.ort.x, .5f, o.ort.z}, kam);  // ein Pfeil nur, wenn das Ding nicht im Bild ist oder lange niemand weiterkommt
        if (zielGross > .5f || b.x < 30 || b.x > 1250 || b.y < 120 || b.y > 700) hinPfeil(o.ort, o.hoch + .3f, SIG_GELB, t * 1.4f);
    }
    if (ZielOrt o; w.eigenOffen(o)) sigOffenSterne(o.ort, o.hoch, .8f * o.gross, t);
    else if (w.boss.z == BZ::Wanken) sigOffenSterne(zielLiegt(w), w.boss.teil[3] >= 0 ? 3.f : 2.2f, w.boss.teil[3] >= 0 ? 1.7f : 1.1f, t);
    if (w.boss.z == BZ::Wanken && zielZwei(w)) sigOffenSterne(w.ge[size_t(w.boss.teil[size_t(w.boss.krone ^ 1)])].pos, 2.2f, 1.1f, t);
    const auto& g = w.ge[size_t(w.boss.vorn())];
    if (w.panzerDa() || w.eigenPanzer()) sigPanzerSchild(g.pos, 3.4f + 2 * g.dick, zielPrallt, 170 + 45 * zielGross);
}
// Unter der Bossleiste: nur ein Punkt je Stück, im K.O. die ablaufende Zeit. Worte erst, wenn 25 Sekunden lang nichts vorangeht
static void zielZeile(const Welt& w) {
    const auto& b = w.boss;
    const ZS a = w.aufgabe();
    const float Y = 88;
    if (b.z == BZ::Wanken) {
        const float v = std::clamp(1 - float(b.t) / float(std::max(1, b.dauer)), 0.f, 1.f), B = 320, x = 640 - B / 2;
        DrawRectangleRounded({x - 4, Y - 10, B + 8, 20}, 1, 8, {40, 30, 62, 235});
        if (v > .03f) DrawRectangleRounded({x, Y - 6, std::max(12.f, B * v), 12}, 1, 8, v < .25f && int(w.takt) / 6 % 2 ? WHITE : SIG_GRUEN);
        DrawTexturePro(tZeichen, zei(3), {x - 40, Y - 18, 36, 36}, {}, 0, WHITE);
        return;
    }
    const bool eigen = w.eigenerBoss();
    const int n = eigen ? w.eigenStuecke() : a == ZS::Keine ? 0 : w.zielStuecke(), fertig = eigen ? w.eigenFertig() : w.zielFertig();
    if (!n) return;
    const float bp = 30.f * float(n);
    DrawRectangleRounded({640 - bp / 2 - 6, Y - 15, bp + 12, 30}, 1, 10, {40, 30, 62, 235});
    for (int k = 0; k < n; k++) {
        const Vector2 m{640 - bp / 2 + 15 + 30 * float(k), Y};
        DrawCircleV(m, 11, k < fertig ? SIG_GELB : Color{104, 92, 134, 255});
        if (k >= fertig) DrawCircleV(m, 7, {58, 46, 84, 255});
    }
    if (zielGross < .05f || eigen) return;  // eigen: den Satz sagt bossRat
    const char* text = ZIELWORTE[size_t(a)].text;
    const float g = zielGross * (1 + .02f * sinf(float(w.takt) * .16f)), gr = 34 * g, tb = MeasureTextEx(schrift, text, gr, 0).x, br = tb + 82 * g, h = 48 * g, x = 640 - br / 2, y = 134;
    DrawRectangleRounded({x - 4, y - h / 2 - 4, br + 8, h + 8}, .6f, 10, sigHell({40, 30, 62, 255}, .94f));
    DrawRectangleRounded({x, y - h / 2, br, h}, .6f, 10, {150, 100, 20, 255});
    DrawCircleV({x + 32 * g, y}, 23 * g, {255, 240, 206, 255});
    zielSymbol(a, {x + 32 * g, y}, 18 * g);
    viewText(text, x + 64 * g, y - gr / 2, gr, WHITE);
}
// Dauernde Hinweise gibt es hier nicht: Farbe und Bewegung sagen es. Nur wer gefangen ist, bekommt seine Taste
static Rat zielRat(const Welt& w) {
    if (w.boss.art == BA::Baumriese)
        for (auto& p : w.sp)
            if (p.aktiv && p.fest > 0) return w.spielerzahl() > 1 ? rBei(rTrick("Freund freihauen!", "A"), p.pos, 2.6f) : rTrick("Schnell drücken!", "A");
    return {};
}
// Wer hilft, wenn lange niemand weiterkommt
static void zielHelfer(const Welt& w) {
    const auto& p = w.boss.panzer;
    if (!w.hatZiel() || !w.panzerDa() || p.hilfe <= 0) return;
    const float f = std::min(1.f, (110 - float(p.hilfe)) / 70), t = float(w.takt);
    const V2 her = p.hilfeOrt + V2{p.hilfeOrt.x < w.feldMitte().x ? -9.f : 9.f, 1.5f}, vor{p.hilfeOrt.x < w.feldMitte().x ? -1.3f : 1.3f, .7f};
    const V2 o = her + (p.hilfeOrt + vor - her) * f;
    const float dreh = p.hilfeOrt.x < w.feldMitte().x ? 1.2f : -1.2f;
    dorfBild(w.boss.art == BA::Baumriese ? "schuettelbaum" : "oma", f < 1 ? "jubelt" : "winkt", o, dreh, t / 60);
}
static void astflugBild() {
    for (auto& a : astflug) {
        if (a.t > 70) continue;
        const float f = a.t / 40, y = .4f + 5.f * f * std::max(0.f, 1.1f - f), liegt = std::min(1.f, f);
        auto& l = stelle(T_BR_ARM, a.p + V2{a.seite * 2.6f * liegt, .4f * liegt}, std::max(.25f, y), a.dreh + 4.5f * liegt * a.seite, a.t > 56 ? (70 - a.t) / 14 : 1, .1f + 6.1f * liegt);
        l.form[2] = .75f;
    }
}
static bool zielEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const Color HOLZ{170, 122, 80, 255}, SPAN{238, 206, 150, 255};
    auto ruft = [&](const char* t, Color c) { if (worte.size() < 5) worte.push_back({t, o, 0, c}); };
    switch (e.art) {
        case EA::PanzerAb:
            wackel = std::max(wackel, .7f);
            plus(FA::Funke, o, 1.4f, 4.5f, 14, {255, 246, 200, 255});
            for (int k = 0; k < 2; k++) plus(FA::Ring, o, .07f, 3.f + 1.6f * float(k), 24 + 8 * float(k), SIG_GELB);
            ringsum(FA::Stern, o, 1.2f, 12, .5f, 44, WHITE, .11f, .1f);
            return true;
        case EA::PanzerKling:
            zielPrallt = 1;
            plus(FA::Ring, o + norm(e.nach) * -1.f, 1.3f, 1.4f, 12, SIG_GRAU);
            ringsum(FA::Funke, o + norm(e.nach) * -1.f, 1.3f, 6, .32f, 14, WHITE, .1f, .05f);
            return true;
        case EA::ZielNein: return true;  // rotes X: antwort.h
        case EA::ZielHilfe: ruft("Ich helfe euch!", {150, 240, 160, 255}); return true;
        case EA::BossKo:
            wackel = 1;
            plus(FA::Funke, o, 1.5f, 9, 22, WHITE);
            for (int k = 0; k < 3; k++) plus(FA::Ring, o, .07f, 4.f + 2.4f * float(k), 26 + 8 * float(k), SIG_GRUEN);
            for (int k = 0; k < 2; k++) ringsum(FA::Staub, o, .3f, 16, 1.7f, 46, {232, 216, 200, 255}, .13f + .05f * float(k), .03f);
            ringsum(FA::Stern, o, 2.2f, 16, .7f, 56, WHITE, .12f, .12f);
            return true;
        case EA::BossRappelt:
            ringsum(FA::Staub, o, .3f, 14, 1.2f, 30, {255, 250, 232, 255}, .09f, .03f);
            return true;
        case EA::AstHieb:
            wackel = std::max(wackel, .25f);
            ringsum(FA::Funke, o, .8f, 7, .35f, 24, SPAN, .09f, .1f);
            ringsum(FA::Funke, o, .8f, 4, .5f, 26, HOLZ, .06f, .12f);
            return true;
        case EA::AstAb: {
            wackel = std::max(wackel, .8f);
            for (int k = 0; k < 2; k++) ringsum(FA::Funke, o, .8f, 14, .6f, 40, k ? SPAN : HOLZ, .1f + .05f * float(k), .13f);
            auto& a = astflug[e.wert > .5f ? 1 : 0];
            a = {o, .4f, 0, e.wert > .5f ? 1.f : -1.f};
            ruft("Knack!", GOLDGELB);
            return true;
        }
        default: return false;
    }
}
