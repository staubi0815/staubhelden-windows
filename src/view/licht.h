// Trag das Licht: Funkel, Feuerschalen, Eiswände, Wind und Glöckchen. Wird nur von view.cpp eingebunden.
static const Color GLUT{255, 206, 120, 255}, FEUERROT{255, 150, 70, 255};
static bool lichtLaeuft(const Welt& w) { return w.spiel.art == SA::Licht && !w.gewonnen && w.kampf >= 0; }
static float windStark = 0;   // 0 … 1, folgt den Böen weich
static float funkelTief = 0;  // 1: in den Händen vor dem Bauch
static int lichtTipp = 0;     // so lange steht „zuwerfen“ noch über dem Träger
static void flammeBild(V2 p, float y, float g, float zeit, float hoch = 1) {
    auto& l = stelle(T_FLAMME, p, y, .3f * sinf(zeit * .05f), g, .07f * sinf(zeit * .21f), GLUT, .3f);
    l.form[1] = hoch * (1 + .13f * sinf(zeit * .33f) + .06f * sinf(zeit * .71f));
    l.form[0] = l.form[2] = 1 + .05f * sinf(zeit * .27f + 1);
    l.form[3] = .09f * sinf(zeit * .17f);
}
static void glockeBild(const Welt& w, const Ding& d) {
    stelle(T_GLOCKENBOGEN, d.pos, 0, 0, 1.25f);
    const float T = w.takt, frei = d.fertig ? 1 : 0, eis = 1 - d.auf;
    const float schwing = frei * (.5f * expf(-d.t * .02f) + .06f) * sinf(T * .16f + d.pos.x);
    auto& l = stelle(T_GLOECKCHEN, d.pos, 1.42f, 0, 1.25f, 0, GOLDGELB, .1f + .12f * frei);
    l.form[3] = schwing;
    if (d.fertig) return;
    auto& e = stelle(T_EISBLOCK, d.pos, 0, 0, 1.3f, 0, WHITE, .2f * (d.wer >= 0));
    e.form[1] = .25f + .75f * eis, e.form[0] = e.form[2] = .6f + .4f * eis, e.durch = .45f;
}
static bool lichtDing(const Welt& w, const Ding& d) {
    if (d.art != DA::Gloeckchen) return false;
    glockeBild(w, d);
    return true;
}
static V2 funkelOrt(const Welt& w, float& y) {  // Füße von Funkel
    auto& l = w.licht;
    const float T = w.takt;
    if (l.z == LZ::Hand) {
        auto& p = w.sp[l.wer];
        y = 2.12f - 1.35f * funkelTief + .04f * sinf(T * .2f);
        return p.pos + p.blick * (.72f * funkelTief);
    }
    if (l.z == LZ::Fliegt) {
        const float f = std::min(1.f, float(l.t) / LI_FLUG);
        y = 2.1f + 7.5f * f * (1 - f);
        return l.von + (l.ort - l.von) * f;
    }
    if (l.z == LZ::Boden) {
        const float f = std::min(1.f, l.t / 20.f);
        y = .05f + 3 * f * (1 - f) + .12f * fabsf(sinf(T * .25f));
        return l.von + (l.ort - l.von) * f;
    }
    const bool gross = l.gross(l.letzte);
    y = (gross ? 1.3f : 1.12f) + .06f * fabsf(sinf(T * .12f));
    return l.ort;
}
static void lichtBild(const Welt& w) {
    auto& l = w.licht;
    if (l.platz < 0) return;
    const float T = w.takt;
    for (int k = 0; k <= w.lichtSchalen(); k++) {
        const V2 o = w.lichtSchale(k);
        if (!imBlick(o)) continue;
        const bool gross = l.gross(k), an = k <= l.letzte && (l.da || k == 0);
        stelle(gross ? T_FEUERSTELLE : T_FEUERSCHALE, o, 0, k * 1.7f, gross ? 1.15f : 1.2f);
        const bool ende = k == w.lichtSchalen();
        if (!an || (k == 0 && l.letzte == 0 && l.z == LZ::Schale)) continue;  // dort sitzt nur Funkel selbst
        const float t = k == l.letzte && l.z == LZ::Schale ? std::min(1.f, l.t / 30.f) : 1;
        float g = gross ? 1.6f : 1.2f;
        if (ende) g = l.fertig ? 2.5f + .3f * expf(-l.fertig * .05f) * sinf(l.fertig * .3f) : .7f + 1.2f * l.glut;
        if (gross) {
            for (int q = 0; q < 5; q++) {  // in der Mitte die größte, außen kleinere Zungen
                const float a = q * 1.257f + .5f, r = q ? .3f * g : 0;
                flammeBild(o + V2{sinf(a) * r, cosf(a) * r * .8f}, .5f, g * t * (q ? .5f + .08f * (q % 3) : .8f),
                           T + q * 31, q ? 1.35f : 1.7f);
            }
            leuchte(o + V2{0, .5f}, ende && l.fertig ? 15 : 9.f, (.8f + .04f * sinf(T * .13f)) * t);
        } else {
            flammeBild(o, .86f, g * t, T + k * 13);
            leuchte(o + V2{0, .4f}, 5.2f, .62f + .04f * sinf(T * .13f + k));
        }
    }
    for (int r = l.nr; r < w.teileVon(l.platz) - 1; r++) {  // Eiswände
        const float x = w.lichtWand(r) + .4f;
        if (!imBlick({x, l.mitte}, 12)) continue;
        for (int k = -8; k <= 8; k++) {
            const float weg =
                r == l.nr && l.taut ? std::clamp((l.taut - 12 - fabsf(float(k)) * 5) / 45.f, 0.f, 1.f) : 0;
            if (weg >= 1) continue;
            auto& q = stelle(T_EISWAND, {x + .16f * sinf(k * 2.3f), l.mitte + k * 1.02f}, -.4f * weg, k * 2.1f,
                             1.05f + .12f * sinf(k * 1.7f));
            q.form[1] = 1 - .9f * weg, q.form[0] = q.form[2] = 1 - .4f * weg;
        }
    }
    if (l.pusten || l.fertig) return;  // er ist jetzt das große Feuer
    if (l.aus) return;
    float y;
    const V2 o = funkelOrt(w, y);
    const float k = std::clamp(l.kraft, 0.f, 1.f), zittert = k < .3f ? .5f : 1;
    const bool draussen = l.z != LZ::Schale;
    const float g = (.85f + .6f * k) * (1 - .12f * funkelTief);
    const bool weht = draussen && l.wz == WZ::Weht && !l.schutz;
    auto& q = stelle(k < .35f || weht ? T_FUNKEL_MATT : T_FUNKEL, o, y, .22f * sinf(T * .06f), g, 0, GLUT, .22f);
    q.form[1] = 1 + .07f * sinf(T * .3f * (2 - zittert)) - (weht ? .16f : 0),
    q.form[0] = q.form[2] = 1 + .04f * sinf(T * .23f);
    if (draussen) {  // der Wind drückt ihn zur Seite
        const float s = windStark * (l.schutz ? .25f : 1);
        q.form[3] = l.wind.x * -.75f * s + .08f * sinf(T * .4f) * s, q.kipp = l.wind.z * .75f * s;
    }
    if (l.da || w.kampfZahl == l.platz)
        leuchte(o + V2{0, .2f}, 4.2f + 5.6f * k, .5f + .36f * k + .03f * sinf(T * .19f));
}
// Weicher Schein, liegt über allem
static void lichtGlanz(const Welt& w) {
    auto& l = w.licht;
    if (l.platz < 0 || l.aus) return;
    const float T = w.takt;
    for (int k = 0; k <= l.letzte && l.da; k++) {
        const V2 o = w.lichtSchale(k);
        if (!imBlick(o) || (k == l.letzte && l.z == LZ::Schale && !l.gross(k))) continue;
        const float g = l.gross(k) ? (k == w.lichtSchalen() ? 4 + 3 * (l.fertig ? 1 : l.glut) : 4.6f) : 2.6f;
        steht({o.x, l.gross(k) ? 1.5f : 1.3f, o.z}, g + .15f * sinf(T * .15f + k), 0, zuv(6), {255, 150, 50, 60});
    }
    if (l.pusten || l.fertig) return;
    float y;
    const V2 o = funkelOrt(w, y);
    if (!imBlick(o)) return;
    const float g = 1.7f + 1.9f * l.kraft + .12f * sinf(T * .3f);
    steht({o.x, y + .55f, o.z}, g, 0, zuv(6), {255, 150, 50, 50});
}
static void lichtBoden(const Welt& w) {
    auto& l = w.licht;
    if (!lichtLaeuft(w) || w.wellenPause > 0) return;
    const float T = w.takt;
    if (l.taut || l.fertig || l.aus) return;
    if (l.pusten) return kreis(l.ort, .06f, LI_PUST, GOLDGELB, .1f, .06f);
    if (l.z == LZ::Boden) kreis(l.ort, .05f, 1.3f, GOLDGELB, .16f + .08f * sinf(T * .3f), .4f);  // aufheben, also Gelb
    if (l.z == LZ::Schale) kreis(l.ort, .05f, 1.9f + .1f * sinf(T * .1f), GOLDGELB, .12f, .2f);
    if (l.wz == WZ::Ruhe || l.z == LZ::Schale) return;
    const float an = l.wz == WZ::Ansage ? std::min(1.f, l.wt / 12.f) : 1;
    const V2 e = l.wind, q{e.z, -e.x};
    const bool heil = l.schutz == 1 || l.schutz == 2 || l.schutz == 4;
    const Color c = heil ? Color{150, 236, 255, 255} : Color{255, 236, 170, 255};
    for (int k = 0; k < 4; k++) {  // Winkel laufen von der Windseite auf ihn zu
        const float s = 6.4f - fmodf(T * .07f + k * 1.35f, 5.4f),
                    a = std::min(1.f, (6.4f - s) * .8f) * std::min(1.f, (s - .9f) * .9f);
        const V2 m = l.ort - e * s;
        for (float seite : {-1.f, 1.f})
            viereck(m, m + e * -.34f, m + q * (seite * .8f) - e * .84f, m + q * (seite * .8f) - e * .5f, .07f,
                    mitA(c, .75f * a * an));
    }
    if (w.spielerzahl() > 1 && l.schutz != 1 && l.schutz != 2 && l.schutz != 4)
        kreis(w.lichtPlatz(), .06f, .85f + .06f * sinf(T * .25f), {150, 255, 150, 255}, .14f, .3f);
}
static void lichtSturm(const Welt& w) {  // weiße Striche fliegen durchs Bild
    auto& l = w.licht;
    if (!lichtLaeuft(w) || windStark < .05f) return;
    const V2 e = l.wind, q{e.z, -e.x};
    const float T = w.takt;
    for (int k = 0; k < 34; k++) {
        const float a = fmodf(k * .618034f, 1.f), b = fmodf(k * .381966f + .3f, 1.f), lang = 1.6f + 2.4f * b;
        const float s = fmodf(T * (.42f + .22f * a) + a * 41, 36) - 18, r = (b - .5f) * 32 + sinf(T * .02f + k) * .8f;
        const V2 m = kMitte + e * s + q * r;
        viereck(m, m + q * .1f, m + q * .1f + e * lang, m + e * lang, .5f + 1.8f * a,
                {236, 246, 255, (unsigned char)(150 * windStark * (.4f + .6f * b))});
    }
}
static void lichtTakt(const Welt& w) {
    auto& l = w.licht;
    const bool an = lichtLaeuft(w) && !l.fertig;
    const float soll = !an || l.z == LZ::Schale ? 0
                       : l.wz == WZ::Weht       ? 1.f
                       : l.wz == WZ::Ansage     ? .25f * l.wt / std::max(1, l.dauer)
                                                : 0;
    windStark += (soll - windStark) * .08f;
    flockenWind = flockenWind + l.wind * (.22f * windStark);
    funkelTief += ((l.z == LZ::Hand && l.haende ? 1.f : 0.f) - funkelTief) * .22f;
    if (lichtTipp > 0) lichtTipp--;
    if (!an || l.aus) return;
    if (l.pusten || l.z == LZ::Schale) {
        if (w.takt % 9 == 0)
            plus(FA::Funke, l.ort + V2{(zf() - .5f) * .8f, 0}, 1.6f, .2f, 40, GLUT, {(zf() - .5f) * .02f, .05f, 0});
        return;
    }
    if (w.takt % 7) return;
    float y;
    const V2 o = funkelOrt(w, y);
    const float s = windStark * (l.schutz ? .2f : 1.f);
    plus(FA::Funke, o, y + .8f, .16f + .1f * l.kraft, 30, GLUT,
         {l.wind.x * .12f * s + (zf() - .5f) * .02f, .035f, l.wind.z * .12f * s});
}
static void lichtZeichen(const Welt& w) {
    if (!lichtLaeuft(w) || w.wellenPause > 0 || w.wahlZeit) return;
    auto& l = w.licht;
    if (l.taut || l.fertig || l.aus || w.spiel.runde == 0) return;
    const float T = w.takt;
    if (l.pusten) {
        int art = 0;
        for (int i = 0; i < 4; i++) art = std::max(art, w.sp[i].aktiv ? viewArt[i] : 0);
        const Vector2 m = bildOrt({l.ort.x, 4.4f, l.ort.z}, kam);
        if (art) tastenRing({m.x, std::max(170.f, m.y)}, l.glut, art == 2, "Alle pusten!", w.takt * 2, false, true);
        return;
    }
    const Vector2 f = bildOrt({l.ort.x, 3.4f, l.ort.z}, kam);
    const Vector2 u = bildOrt({l.ort.x, 0, l.ort.z}, kam);
    const float fx = std::clamp(f.x, 170.f, 1110.f), fy = std::clamp(f.y - 40, 200.f, 560.f),
                fu = std::clamp(u.y + 34, 200.f, 580.f);
    if (l.z == LZ::Schale) {
        if (l.t > 50) hinPfeil(l.ort, 2.9f, GOLDGELB, T);
        return;
    }
    if (l.z == LZ::Boden)
        return viewText("Hebt ihn auf!", fx, fy + 30, 36 + 2 * sinf(T * .4f), {255, 190, 110, 255}, 1);
    if (l.z != LZ::Hand) return;
    for (int k = l.letzte + 1; k <= (l.nr + 1) * LI_JE; k++)  // dorthin geht es weiter
        if (const V2 o = w.lichtSchale(k); o.x > l.ort.x - 1 || l.gross(k)) {
            hinPfeil(o, l.gross(k) ? 3.f : 2.3f, GOLDGELB, T);
            break;
        }
    const int i = l.wer;
    const bool mensch = viewArt[i], quer = viewArt[i] == 2, wind = l.wz != WZ::Ruhe;
    if (wind && w.spielerzahl() > 1 && l.schutz != 1 && l.schutz != 2 && l.schutz != 4) {
        const V2 o = w.lichtPlatz();
        bool da = false;  // steht schon einer richtig, verdeckt der Text nur seinen Kopf
        for (int k = 0; k < 4; k++) da |= k != l.wer && w.sp[k].aktiv && laenge(w.sp[k].pos - o) < 1;
        const Vector2 m = bildOrt({o.x, .1f, o.z}, kam);
        if (!da) viewText("Hier stehen!", std::clamp(m.x, 150.f, 1130.f),
                 std::clamp(m.y + (l.wind.z < 0 ? 18.f : -58.f), 130.f, 580.f), 34, {170, 255, 160, 255}, 1);
    }
    if (!mensch) return;
    int eng = 0;
    for (auto& g : w.ge) eng += g.lebt && !steht(g.art) && g.z != GZ::Entsteht && laenge(g.pos - l.ort) < LI_STOSS;
    if (wind && !l.schutz)
        viewTasten("ZL halten!", fx, l.wind.z < 0 && w.spielerzahl() > 1 ? fy : fu, 38,
                   l.wz == WZ::Weht && w.takt / 8 % 2 ? Color{255, 170, 130, 255} : WHITE, 1, viewArt[i]);
    else if (eng && !l.ruhe && l.kraft >= .3f)
        viewTasten("X fauchen!", fx, fy, 36, {255, 214, 140, 255}, 1, viewArt[i]);
    else if (lichtTipp > 0 && !wind && w.lichtFreund(i) >= 0)
        tastenRing({fx, fy}, 0, quer, "zuwerfen", w.takt, false, true);
}
static void lichtZeile(const Welt& w) {
    auto& l = w.licht;
    const float T = w.takt;
    viewText(l.fertig             ? "Das Dorffeuer brennt!"
             : l.pusten           ? "Alle zusammen: Pustet das Feuer an!"
             : l.aus              ? "Oh nein! Es ist dunkel ..."
             : l.taut             ? "Das Eis schmilzt!"
             : w.spiel.runde == 0 ? "Trag das Licht"
             : l.z == LZ::Schale  ? "Nehmt Funkel mit!"
             : l.z == LZ::Boden   ? "Funkel ist hingefallen!"
             : l.wz == WZ::Weht   ? (l.schutz == 3 && w.spielerzahl() > 1 ? "Stellt euch vor Funkel, in den grünen Kreis!" : l.schutz ? "Gut so, Funkel ist geschützt!" : "Schützt Funkel vor dem Wind!")
             : l.wz == WZ::Ansage ? (w.spielerzahl() > 1 ? "Gleich weht es! Stellt euch davor"
                                                         : "Gleich weht es! Hände davor oder hinter einen Fels")
                                  : "Bringt Funkel zum nächsten Feuer",
             640, 8, 30, WHITE, 1);
    if (l.fertig || l.pusten || w.spiel.runde == 0) return;
    const float X = 1010, B = 140, Y = 84, v = std::clamp(l.kraft, 0.f, 1.f);
    const bool knapp = v < .35f;
    DrawRectangleRounded({X - 44, Y - 18, B + 58, 36}, 1, 10, {40, 30, 62, 200});
    auto flamme = [&](float x, float y, float g, Color a, Color b) {
        DrawCircleV({x, y + g * .2f}, g * .62f, a);
        DrawTriangle({x - g * .56f, y - g * .06f}, {x + g * .56f, y - g * .06f}, {x + g * .1f, y - g * 1.15f}, a);
        DrawCircleV({x, y + g * .3f}, g * .34f, b);
    };
    flamme(X - 21, Y + 1, knapp ? 17 + 2 * sinf(T * .5f) : 17, {255, 140, 56, 255}, {255, 226, 120, 255});
    DrawRectangleRounded({X, Y - 7, B, 14}, 1, 8, {92, 76, 122, 255});
    if (v > .04f)
        DrawRectangleRounded({X, Y - 7, B * v, 14}, 1, 8,
                             knapp && w.takt / 10 % 2 ? Color{255, 100, 86, 255} : Color{255, 182, 74, 255});
    for (int k = 0; k < l.funken && l.funken < 20; k++)  // so oft darf er noch ausgehen
        flamme(X - 30 + k * 21.f, Y + 36, 8, {255, 150, 70, 255}, {255, 232, 140, 255});
}
static bool lichtEreignis(const Welt& w, const Ereignis& e) {
    if (w.kampf < 0 || w.plan.kampf[w.kampf].spiel != SA::Licht) return false;
    const V2 o = e.pos;
    const Color GELB{255, 226, 120, 255}, GRUEN{190, 255, 200, 255}, KALT{190, 226, 255, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::SpielRunde:
            if (e.wert > 1)
                melden(int(e.wert) < w.teile() ? "Vorsicht, hier warten Wichte im Dunkeln!"
                       : w.spielerzahl() > 1 ? "Jetzt weht es von vorn! Geht hinter einem Freund"
                                             : "Jetzt weht es von vorn! Such dir einen Eisfels",
                       GELB, 240);
            return true;
        case EA::LichtHat:
            ringsum(FA::Funke, o, 1.8f, 8, .3f, 26, GLUT, .07f, .05f);
            if (e.nach.x > 0)
                sagt("Gefangen!", o + V2{0, -1.2f}, GRUEN);
            else if (w.spielerzahl() > 1 && w.licht.nr == 0)
                lichtTipp = 420;
            return true;
        case EA::LichtWurf:
            sagt("Hui!", o + V2{0, -1.2f}, GELB);
            return true;
        case EA::LichtFaellt:
            ringsum(FA::Funke, o, .5f, 12, .3f, 30, GLUT, .1f, .08f);
            sagt("Uff!", o + V2{0, -1.f}, GELB);
            return true;
        case EA::LichtStoss:
            plus(FA::Ring, o, .3f, e.wert * 1.9f, 20, FEUERROT);
            plus(FA::Ring, o, .5f, e.wert * 1.4f, 16, GELB);
            ringsum(FA::Funke, o, .8f, 26, .5f, 30, GLUT, .17f, .05f);
            ringsum(FA::Staub, o, .4f, 12, .9f, 26, {255, 190, 120, 255}, .15f, .03f);
            wackel = std::max(wackel, .25f);
            sagt("Fauch!", o + V2{0, -1.4f}, {255, 180, 100, 255});
            return true;
        case EA::LichtSchwach:
            sagt("Brrr!", o + V2{0, -1.4f}, KALT);
            return true;
        case EA::LichtAus:
            ringsum(FA::Staub, o, 1.6f, 10, .8f, 40, {120, 112, 140, 255}, .04f, .05f);
            sagt("Pffft!", o + V2{0, -1.f}, KALT);
            melden(e.wert < 0 ? "Das war der letzte Funke!" : "Funkel ist ausgegangen! Holt ihn am letzten Feuer",
                   {255, 206, 150, 255}, 240);
            return true;
        case EA::SchaleAn: {
            const bool gross = e.wert > 0;
            plus(FA::Funke, o, 1.3f, gross ? 6 : 3, 20, GELB);
            plus(FA::Ring, o, .1f, gross ? 6 : 3, 26, FEUERROT);
            ringsum(FA::Funke, o, 1.2f, gross ? 24 : 12, .4f, 40, GLUT, .1f, .12f);
            if (!gross) sagt("Wusch!", o + V2{0, -1.f}, GELB);
            if (gross) wackel = std::max(wackel, .3f), sagt("Schön warm!", o + V2{0, -1.f}, GELB);
            return true;
        }
        case EA::EisWeg:
            for (int k = -3; k <= 3; k++) ringsum(FA::Funke, {o.x, o.z + k * 2.f}, .3f, 5, .4f, 34, KALT, .08f, .08f);
            return true;
        case EA::WindWeht:
            sagt("Huuuiii!", w.licht.ort - e.nach * 3.4f, KALT);
            return true;
        case EA::WindKommt:
        case EA::WindAus:
            return true;
        case EA::LichtPust:
            plus(FA::Staub, o + w.sp[int(e.wert)].blick * .9f, 1.1f, .6f, 20, WHITE,
                 {w.sp[int(e.wert)].blick.x * .1f, .01f, w.sp[int(e.wert)].blick.z * .1f});
            plus(FA::Funke, w.licht.ort, 1.4f, .5f, 26, GLUT, {(zf() - .5f) * .06f, .09f, (zf() - .5f) * .04f});
            sagt("Pust!", o + V2{0, -1.2f}, WHITE);
            return true;
        case EA::LichtFertig:
            for (int k = 0; k < 3; k++)
                plus(FA::Ring, o, .1f + k * .3f, 7.f + k * 4, 34 + k * 10.f, k % 2 ? GELB : FEUERROT);
            ringsum(FA::Stern, o, 1.6f, 22, .5f, 60, WHITE, .2f, .16f);
            ringsum(FA::Funke, o, 1.6f, 30, .5f, 60, GLUT, .14f, .2f);
            wackel = std::max(wackel, .8f);
            melden("Geschafft! Das Dorffeuer brennt wieder!", GELB, 200);
            return true;
        case EA::Gloeckchen:
            ringsum(FA::Stern, o, 1.4f, 9, .4f, 44, WHITE, .1f, .1f);
            ringsum(FA::Funke, o, 1.f, 9, .3f, 34, KALT, .09f, .06f);
            sagt("Kling!", o + V2{0, -1.f}, GELB);
            return true;
        default:
            return false;
    }
}
// Im Bilderbuch: Funkel, das Dorffeuer (tut „aus“: kalt) und ein Glöckchen
static bool lichtDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    const float T = zeit * 60;
    if (wer == "funkel" || wer == "funkel_schale") {
        const bool matt = tut == "zittert", schale = wer != "funkel";
        if (schale) stelle(T_FEUERSCHALE, p, 0, 1, 1.2f);
        auto& l = stelle(matt ? T_FUNKEL_MATT : T_FUNKEL, p,
                         (schale ? 1.05f : .05f) + (matt ? 0 : .12f * fabsf(sinf(zeit * 4))), dreh, matt ? .9f : 1.25f,
                         0, GLUT, .22f);
        l.form[1] = 1 + .07f * sinf(T * .3f), l.form[3] = matt ? .03f * sinf(T * .8f) : .06f * sinf(zeit * 2);
        leuchte(p + V2{0, .3f}, matt ? 5.f : 8.f, matt ? .7f : .9f);
        return true;
    }
    if (wer == "dorffeuer") {
        stelle(T_FEUERSTELLE, p, 0, dreh, 1.15f);
        if (tut == "aus") return true;
        for (int q = 0; q < 6; q++) {
            const float a = q * 1.257f + .5f, r = q ? .62f : 0;
            flammeBild(p + V2{sinf(a) * r, cosf(a) * r * .8f}, .5f, q ? 1.2f + .2f * (q % 3) : 2.f, T + q * 31,
                       q ? 1.3f : 1.6f);
        }
        leuchte(p + V2{0, .5f}, 15, .95f);
        return true;
    }
    if (wer != "gloeckchen") return false;
    stelle(T_GLOCKENBOGEN, p, 0, dreh, 1.25f);
    stelle(T_GLOECKCHEN, p, 1.42f, dreh, 1.25f, 0, GOLDGELB, .2f).form[3] =
        tut == "aus" ? 0 : .35f * sinf(zeit * 5 + p.x);
    return true;
}
