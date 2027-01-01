// 5-4 Kanonenbucht: Schiffsfahrt und Kanonengolems. Regeln in src/sim/schiff.cpp und golem.cpp. Nur für view.cpp
// Das Schiff steht fest in der Platzmitte, sein Deck liegt auf Höhe 0. Während der Fahrt sinkt das Meer um SF_TIEF, überall ist Wasser
// (strandFlut), und sein Muster zieht mit sfWeite vorbei. Davor und danach liegt das Schiff am Ufer
static float sfWeite = 0, sfVorher = 0, sfRad = 0, sfStoss[2] = {};
static int sfTat[4][3] = {};  // wie oft: gelenkt, geschossen, geflickt. Danach verschwinden die Tasten
static int sfFahrtPlatz(const Welt& w) { return spielPlatz(w, SA::Schiff); }
static bool sfSegelt(const Welt& w) { return w.sfLaeuft() && w.schiff.fertig < SF_LAND; }
static void sfWasser(const Welt& w, float* zeit) {
    if (sfSegelt(w)) zeit[1] = sfWeite, zeit[2] = w.schiff.z;
}
static void sfBild(const Welt& w) {
    const int platz = sfFahrtPlatz(w);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    const V2 m = f.mitte();
    const float T = w.takt;
    const bool see = sfSegelt(w);
    const auto& s = w.schiff;
    const bool drueben = w.kampfZahl > platz || (w.spiel.art == SA::Schiff && s.fertig >= SF_LAND);
    const V2 o = see ? m : drueben ? V2{f.b.x - SF_UFER - 10.6f, m.z - 1} : V2{f.a.x + SF_UFER + 8.6f, m.z};
    if (!imBlick(o, 30)) return;
    const float y = see ? 0 : SF_TIEF + .05f * sinf(T * .04f);
    stelle(T_KB_SCHIFF, o, y, 0, 1);
    stelle(T_KB_BOCK, o + V2{-6.45f, -.35f}, y, .55f, 1.05f);
    stelle(T_KB_RAD, o + V2{-6.38f, -.22f}, y + 1.12f, .55f, 1.05f).form[3] = sfRad;
    stelle(T_KB_KISTE, o + V2{6.2f, 0}, y, .2f, .92f);
    for (int k = 0; k < 2; k++) {
        const float seite = k ? 1.f : -1.f;
        const V2 q = o + V2{SF_PLATZ[k + 1].x, seite * 2.5f};
        const float zurueck = sfStoss[k] * .5f;
        const float dreh = !see ? (k ? 0 : PI) : k ? s.rohr[1] : PI - s.rohr[0];  // das Rohr zeigt dorthin, wohin es schießt
        stelle(T_KB_LAFETTE, q, y, dreh, 1);
        stelle(T_KB_ROHR, q - V2{sinf(dreh), cosf(dreh)} * zurueck, y + .62f, dreh, 1, 0, GOLDGELB, see && s.laed[size_t(k)] ? .05f : 0);
        for (int n = 0; see && n < s.laed[size_t(k)]; n++) stelle(T_KB_KUGEL, o + V2{SF_PLATZ[k + 1].x + .78f + .4f * float(n), seite * 2.35f}, .19f, 0, .56f);
    }
    if (!see) return;
    for (int i = 0; i < 4; i++)
        if (s.traegt[size_t(i)] && w.sp[size_t(i)].aktiv) tiefeTraegt(w, i, T_KB_KUGEL, .95f, 20, false);
    for (auto& q : s.leck) {
        stelle(T_KB_LECK, m + q.o, .01f, q.o.x * 3, 1);
        for (int k = 0; k < q.schlaege; k++) stelle(T_KB_FLICKEN, m + q.o, .03f + .04f * float(k), q.o.x * 2 + float(k) * 1.1f, .8f);
    }
    for (auto& d : s.dinge) {
        const V2 p = m + w.sfDort(d);
        if (!imBlick(p, 30)) continue;
        const float weg = d.weg ? std::max(0.f, 1 - float(d.fort) / 26) : 1, wippt = .05f * sinf(T * .05f + d.o.x), rein = d.art == SF_FESTUNG ? std::min(1.f, float(s.festung) / 50) : 1;
        if (weg <= 0) continue;
        const Color ton = d.ruckt ? WHITE : MOTTENLILA;
        const float ts = d.ruckt ? .4f * float(d.ruckt) / 14 : d.art == SF_TURM || d.art == SF_FESTUNG ? .14f : 0, zu = p.z < m.z ? 0 : PI;
        if (d.art == SF_FELS) stelle(T_SEEFELS, p, -SF_TIEF - .15f, d.o.x * 3, 1.15f * weg);
        if (d.art == SF_FASS) stelle(T_KB_FASS, p, -SF_TIEF + wippt * 2, d.o.x + .3f * sinf(T * .03f), 1.15f * weg).form[3] = .1f * sinf(T * .06f + d.o.x);
        if (d.art == SF_TURM) {
            stelle(T_KB_TURM, p, -SF_TIEF, d.o.x, 1.15f * weg, 0, ton, ts);
            const float ziel = d.laedt < 30 ? .12f * sinf(float(d.laedt) * 1.4f) : 0;
            stelle(T_KB_STAUBROHR, p, -SF_TIEF + 1.75f * weg, zu + std::clamp((m.x - p.x) * (p.z < m.z ? .06f : -.06f), -.7f, .7f) + ziel, 1.1f * weg, 0, d.laedt < 30 ? Color{255, 120, 90, 255} : ton, d.laedt < 30 ? .35f : ts);
        }
        if (d.art == SF_FESTUNG) {
            stelle(T_KB_FESTUNG, p, -SF_TIEF - 3 * (1 - rein) + wippt, 0, 1.12f * weg, 0, ton, ts).form[3] = d.ruckt ? .05f * sinf(float(d.ruckt) * 1.2f) : .02f * sinf(T * .05f);
            stelle(T_KB_STAUBROHR, p + V2{0, p.z < m.z ? .95f : -.95f}, -SF_TIEF - 3 * (1 - rein) + .8f + wippt, zu, 1.2f * weg, 0, d.laedt < 30 ? Color{255, 120, 90, 255} : ton, d.laedt < 30 ? .35f : ts);
        }
    }
    for (auto& q : s.kugel)
        if (q.t < 900) stelle(T_KB_KUGEL, m + q.o, std::max(-SF_TIEF + .4f, .62f - float(q.t) * .03f), 0, .95f);
    for (auto& q : s.schuss) {
        const float u = std::clamp(float(q.t) / float(q.dauer), 0.f, 1.f), f2 = std::max(0.f, (u - .25f) / .75f);
        if (u < .25f) continue;
        stelle(T_KB_KUGEL, m + q.von + (q.ziel - q.von) * f2, 1 - f2 + 4.6f * 4 * f2 * (1 - f2) * .5f, 0, 1.05f, 0, MOTTENLILA, .35f);
    }
}
static void sfBoden(const Welt& w) {
    if (!sfSegelt(w)) return;
    const auto& s = w.schiff;
    const V2 m = w.feldMitte();
    const float T = w.takt, puls = .5f + .5f * sinf(T * .15f);
    const Color SCHAUM{236, 252, 255, 255};
    for (float v : {-1.f, 1.f}) {  // Bugwelle und Kielwasser: ein Schaumband, das breiter und blasser wird
        auto band = [&](float x0, float z0, float x1, float z1, float br, float stark) {
            const V2 a{x0, z0}, d = (V2{x1, z1} - a) * (1.f / 14);
            V2 vor = a;
            for (int k = 0; k < 14; k++) {
                const float f = float(k + 1) / 14, wackelt = .16f * sinf((x0 + d.x * float(k + 1) + sfWeite) * 1.7f) * f;
                const V2 nun{a.x + d.x * float(k + 1), a.z + d.z * float(k + 1) + wackelt};
                const float b0 = br * (.35f + .65f * (f - .07f)), b1 = br * (.35f + .65f * f);
                const Color c = mitA(SCHAUM, stark * (1 - f) * (.75f + .25f * sinf((nun.x + sfWeite) * 2.6f)));
                viereck(m + V2{vor.x, v * vor.z}, m + V2{nun.x, v * nun.z}, m + V2{nun.x, v * (nun.z + b1)}, m + V2{vor.x, v * (vor.z + b0)}, -SF_TIEF + .06f, c);
                vor = nun;
            }
        };
        band(8.8f, .5f, -4, 4.7f, .75f, .8f), band(-7.6f, 1.2f, -19, 2.6f, .9f, .6f), band(-7.6f, .3f, -15, .6f, .6f, .45f);
    }
    if (s.wasser > .02f) {  // so nass ist es an Deck
        const float y = .03f + .24f * s.wasser;
        const Color c = mitA({70, 170, 224, 255}, .25f + .4f * s.wasser);
        const float X[5] = {-7.6f, 3.6f, 5.6f, 7.2f, 8.6f}, B[5] = {2.75f, 2.75f, 2.4f, 1.7f, .6f};
        for (int k = 0; k < 4; k++) viereck(m + V2{X[k], -B[k]}, m + V2{X[k + 1], -B[k + 1]}, m + V2{X[k + 1], B[k + 1]}, m + V2{X[k], B[k]}, y, c);
        for (int k = 0; k < 6; k++) {
            const float x = -6.8f + 2.2f * float(k) + .5f * sinf(T * .03f + float(k)), z = 1.7f * sinf(T * .021f + float(k) * 2.1f);
            kreis(m + V2{x, z}, y + .01f, .35f + .12f * sinf(T * .08f + float(k)), SCHAUM, .06f, 0);
        }
    }
    for (auto& q : s.leck) kreis(m + q.o, .07f + .24f * s.wasser, .95f + .08f * puls, LUFTBLAU, .1f, .12f);
    for (auto& q : s.schuss) {
        const float u = std::clamp(float(q.t) / float(q.dauer), 0.f, 1.f);
        kreis(m + q.ziel, .3f, 1.45f, mitA(ROT, .85f), .14f, .22f), kreis(m + q.ziel, .31f, 1.45f * u, mitA(ROT, .6f), .06f, .7f);
    }
    if (s.fertig || s.pause || s.voll) return;
    for (int k = 0; k < 3; k++) {  // die drei Plätze: Gelb ist frei, sonst trägt der Ring die Farbe dessen, der dort sitzt
        int wer = -1;
        for (int i = 0; i < 4; i++)
            if (w.sp[size_t(i)].aktiv && s.posten[size_t(i)] == k) wer = i;
        if (wer < 0) kreis(m + SF_PLATZ[k], .05f, .95f + .1f * puls, mitA(GOLDGELB, .55f + .35f * puls), .1f, .08f);
        else kreis(m + SF_PLATZ[k], .05f, 1.1f, SPF[wer], .18f, .18f);
        if (wer < 0 || k == 0) continue;
        const float a = s.rohr[size_t(k - 1)];
        const V2 d{sinf(a), (k == 2 ? 1.f : -1.f) * cosf(a)}, quer{-d.z, d.x};
        const bool voll = s.laed[size_t(k - 1)] > 0;
        for (int n = 0; n < 7; n++) {  // Ziellinie: dorthin fliegt die Kugel
            const V2 p = m + SF_PLATZ[k] + d * (3.4f + float(n) + fmodf(T * .05f, 1.f));
            viereck(p - quer * .13f, p + quer * .13f, p + quer * .13f + d * .5f, p - quer * .13f + d * .5f, -SF_TIEF + .3f, mitA(voll ? SPF[wer] : Color{170, 160, 190, 255}, voll ? .9f : .4f));
        }
    }
    for (int i = 0; i < 4; i++)
        if (w.sp[size_t(i)].aktiv && w.sfPlatz(i) == 3) kreis(m + SF_PLATZ[3], .05f, 1.05f, SPF[i], .1f, .08f);
}
static void sfTakt(const Welt& w) {
    for (float& s : sfStoss) s = std::max(0.f, s * .9f - .005f);
    if (!w.kampfZahl && w.kampf < 0) memset(sfTat, 0, sizeof sfTat);
    if (!sfSegelt(w)) return;
    const auto& s = w.schiff;
    if (s.fahrt > sfVorher) sfWeite = fmodf(sfWeite + s.fahrt - sfVorher, 40 * PI);
    sfVorher = s.fahrt;
    sfRad += s.vz * .025f;
    const V2 m = w.feldMitte();
    if (w.takt % 5 == 0) plus(FA::Staub, m + V2{8.6f, zf() * 1.6f - .8f}, -SF_TIEF + .2f, .5f, 26, {236, 252, 255, 255}, {-.05f, .035f, (zf() - .5f) * .05f});
    for (auto& q : s.leck)
        if ((w.takt + int(q.o.x * 9)) % 7 == 0) plus(FA::Funke, m + q.o, .2f, .3f, 24, {150, 214, 246, 255}, {zf() * .03f - .015f, .09f, zf() * .03f - .015f});
    for (auto& d : s.dinge)
        if (!d.weg && (d.art == SF_TURM || d.art == SF_FESTUNG) && w.takt % 9 == 0) plus(FA::Staub, m + w.sfDort(d) + V2{zf() * 2 - 1, zf() - .5f}, 1.2f, .5f, 36, MOTTENLILA, {-.01f, .02f, 0});
}
static void sfKamera(const Welt& w, V2& ziel, float& weit) {
    if (sfSegelt(w)) ziel = w.feldMitte() + V2{.8f, -.1f}, weit = 45;
}
static bool sfEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto spritzt = [&](V2 p, float y, int n, float gr) {
        for (int k = 0; k < n; k++) plus(FA::Funke, p + V2{zf() - .5f, zf() - .5f}, y, gr * (.5f + .7f * zf()), 30 + 14 * zf(), k % 3 ? Color{190, 236, 255, 255} : WHITE, {zf() * .1f - .05f, .08f + .1f * zf(), zf() * .08f - .04f});
        plus(FA::Ring, p, y + .05f, 1.5f, 24, {236, 252, 255, 255});
    };
    auto staub = [&](V2 p, float y, int n, float gr) {
        for (int k = 0; k < n; k++) plus(FA::Staub, p + V2{zf() * 2 - 1, zf() * 1.6f - .8f}, y + 1.6f * zf(), gr * (.6f + .7f * zf()), 34 + 22 * zf(), k % 3 ? MOTTENLILA : Color{250, 240, 214, 255}, {zf() * .08f - .04f, .03f + .05f * zf(), zf() * .06f - .03f});
    };
    switch (e.art) {
        case EA::SfNimmt: plus(FA::Ring, o, .8f, .8f, 14, WHITE); return true;
        case EA::SfPosten: plus(FA::Ring, o, .2f, 1.4f, 18, SPF[i]), ringsum(FA::Stern, o, .9f, 6, .4f, 22, SPF[i], .05f, .06f); return true;
        case EA::SfLaedt: ringsum(FA::Stern, o, .9f, 5, .3f, 22, GOLDGELB, .05f, .06f); return true;
        case EA::SfLeer: sagtEinmal("Leer!", o, {220, 210, 240, 255}); return true;
        case EA::SfSchuss: {
            const int k = e.nach.x > .5f;
            sfStoss[k] = 1, sfTat[i][1]++, wackel = std::max(wackel, .16f);
            const float a = w.schiff.rohr[size_t(k)];
            const V2 r{sinf(a), (k ? 1.f : -1.f) * cosf(a)};
            for (int n = 0; n < 9; n++) plus(FA::Staub, o + r * (.6f + .2f * float(n)), .7f, .5f + .35f * zf(), 26 + 14 * zf(), {250, 246, 238, 255}, {r.x * (.05f + .06f * zf()) + zf() * .05f - .025f, .02f, r.z * (.05f + .06f * zf())});
            plus(FA::Ring, o + r, .8f, 1.2f, 12, {255, 226, 150, 255});
            return true;
        }
        case EA::SfTrifft: staub(o, -.4f, e.nach.x > 2.5f ? 14 : 8, .7f), ringsum(FA::Stern, o, .6f, 6, .4f, 26, WHITE, .07f, .07f); return true;
        case EA::SfTurmWeg: staub(o, -.6f, 18, .95f), spritzt(o, -SF_TIEF, 8, .5f), sagtEinmal("Volltreffer!", o, GOLDGELB); return true;
        case EA::SfFestungWeg:
            staub(o, -.6f, 34, 1.2f), spritzt(o, -SF_TIEF, 16, .7f), ringsum(FA::Stern, o, 1.6f, 14, .55f, 48, GOLDGELB, .1f, .12f);
            wackel = std::max(wackel, .4f), sagtEinmal("Zerstäubt!", o, GOLDGELB);
            return true;
        case EA::SfZielt: plus(FA::Staub, e.nach, 1.2f, .9f, 26, MOTTENLILA, {0, .03f, 0}); return true;
        case EA::SfEinschlag: wackel = std::max(wackel, .25f), spritzt(o, .2f, 10, .5f), ringsum(FA::Staub, o, .2f, 8, .7f, 26, MOTTENLILA, .07f, .03f); return true;
        case EA::SfPurzelt: sagtEinmal("Uff!", o, {255, 196, 170, 255}); return true;
        case EA::SfLeck: melden(w.spielerzahl() > 1 ? "Ein Leck! Stopft es mit A" : "Ein Leck! Stopf es mit A", LUFTBLAU, 60); return true;
        case EA::SfFlickt: ringsum(FA::Staub, o, .2f, 5, .4f, 20, {232, 200, 150, 255}, .05f, .03f), sfTat[i][2]++; return true;
        case EA::SfDicht: ringsum(FA::Stern, o, .5f, 9, .4f, 30, WHITE, .07f, .07f), sagtEinmal("Dicht!", o, LUFTBLAU); return true;
        case EA::SfRumst: wackel = std::max(wackel, .6f), spritzt(o, -SF_TIEF, 16, .7f), ringsum(FA::Staub, o, 0, 10, .9f, 30, {170, 164, 190, 255}, .08f, .04f), sagtEinmal("Rums!", o, {255, 196, 170, 255}); return true;
        case EA::SfSchatz: spritzt(o, -SF_TIEF, 6, .4f), ringsum(FA::Stern, o, .4f, 9, .42f, 34, GOLDGELB, .07f, .1f), sagtEinmal("Schatz!", o, GOLDGELB); return true;
        case EA::SfFestung: melden(e.wert > .5f ? "Eine Festung! Schießt nach unten, wenn sie davor steht" : "Eine Festung! Schießt nach oben, wenn sie davor steht", GOLDGELB, 150); return true;
        case EA::SfKnapp: melden("Viel Wasser im Schiff! Erst die Lecks!", {255, 150, 120, 255}, 100); return true;
        case EA::SfVoll: melden(w.spielerzahl() > 1 ? "Alle Mann pumpen!" : "Pumpen, pumpen!", LUFTBLAU, 130), spritzt(o, .2f, 20, .6f); return true;
        case EA::SfNochmal: melden("Noch einmal! Jetzt schießen sie langsamer", LUFTBLAU, 130), sfVorher = 0; return true;
        case EA::SfRunde: sfVorher = 0, melden(e.wert < 3 ? "Weiter! Jetzt kommen mehr Kanonen" : "Fast da! Am Ende warten zwei Festungen", GOLDGELB, 130); return true;
        case EA::SfGeschafft:
        case EA::SfFertig:
            for (int k = 0; k < 5; k++) ringsum(FA::Stern, o + V2{k * 2.6f - 5.2f, 0}, 1.4f, 8, .45f, 48, GOLDGELB, .09f, .12f);
            return true;
        default: return false;
    }
}
static bool sfZeile(const Welt& w) {
    if (w.spiel.art != SA::Schiff) return false;
    const auto& s = w.schiff;
    const bool viele = w.spielerzahl() > 1;
    viewText(s.fertig            ? "Durch! Das Land ist in Sicht"
             : w.wellenPause > 0 ? "Schiffsfahrt"
             : s.pause           ? "Freie Fahrt! Kurz durchatmen"
             : s.voll            ? viele ? "Alle Mann pumpen!" : "Pumpen, pumpen!"
             : s.wasser > .6f    ? viele ? "Stopft die Lecks, das Schiff läuft voll!" : "Stopf die Lecks, das Schiff läuft voll!"
             : s.festung         ? viele ? "Schießt, wenn die Festung vor der Kanone steht!" : "Schieß, wenn die Festung vor der Kanone steht!"
                                 : viele ? "Mit Y ans Steuer oder an eine Kanone! Laden, schießen, flicken" : "Mit Y ans Steuer oder an eine Kanone, dann schießen und flicken",
             640, 8, 30, WHITE, 1);
    return true;
}
static void sfZeichen(const Welt& w) {
    if (!sfSegelt(w) || w.wellenPause > 0 || w.wahlZeit) return;
    const auto& s = w.schiff;
    if (s.fertig || s.pause) return;
    const V2 m = w.feldMitte();
    if (!(bannerZeit > 0 && bannerOben)) {
        viewText(TextFormat("Strecke %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
        DrawRectangleRounded({53, 56, 194, 10}, 1, 6, {40, 30, 62, 215});  // so weit ist es noch
        const float f = std::clamp(s.fahrt / SF_STRECKE, 0.f, 1.f);
        DrawRectangleRounded({55, 58, 190 * std::max(.05f, f), 6}, 1, 6, WHITE), DrawCircleV({55 + 190 * f, 61}, 7, GOLDGELB);
        if (s.wasser > .02f) viewText("Wasser", 150, 72, 22, LUFTBLAU, 1), kuStand(s.wasser, s.wasser > .7f ? Color{255, 120, 96, 255} : Color{86, 186, 240, 255}, 150, 100, 190);
    }
    for (auto& d : s.dinge)
        if (d.art == SF_FESTUNG && !d.weg) {
            const V2 p = m + w.sfDort(d);
            const Vector2 q = bildOrt({p.x, 3.6f, p.z}, kam);
            for (int k = 0; k < d.voll; k++) DrawCircleV({q.x + (float(k) - .5f * float(d.voll - 1)) * 24, std::max(150.f, q.y)}, 10, {40, 30, 62, 235}), DrawCircleV({q.x + (float(k) - .5f * float(d.voll - 1)) * 24, std::max(150.f, q.y)}, 7, k < d.leben ? Color{255, 110, 110, 255} : Color{96, 84, 128, 255});
        }
    auto hilfe = [&](V2 o, float hoch, const char* text, int welche, int i) {
        const Vector2 q = bildOrt({o.x, hoch, o.z}, kam);
        tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 26, 190.f, 600.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, welche);
    };
    bool seite[2] = {};
    for (auto& d : s.dinge)
        if (!d.weg && (d.art == SF_TURM || d.art == SF_FESTUNG) && fabsf(d.o.x - s.fahrt) < 12) seite[d.o.z > 0] = true;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase) continue;
        if (s.lenkt[size_t(i)] && w.takt % 2 == 0) sfTat[i][0]++;
        const int k = w.sfPlatz(i), post = s.posten[size_t(i)];
        const Vector2 oben = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
        const float hx = std::clamp(oben.x, 120.f, 1160.f), hy = std::max(200.f, oben.y - 20);
        if (post == 0) {
            if (sfTat[i][0] < 60) stickBild(hx, hy, 26, float(w.takt) / 60), viewText("hoch und runter lenken", hx, hy - 58, 24, WHITE, 1);
            else viewText("B: aufstehen", hx, hy - 10, 20, mitA(WHITE, .75f), 1);
        } else if (post > 0) {
            const bool voll = s.laed[size_t(post - 1)] > 0;
            if (!voll) hinPfeil(m + SF_PLATZ[3], 2, GOLDGELB, float(w.takt)), viewText("Leer! B: aufstehen und Kugeln holen", hx, hy - 40, 22, WHITE, 1);
            else if (sfTat[i][1] < 4) stickBild(hx, hy, 24, float(w.takt) / 60), viewText("zielen, A: Feuer!", hx, hy - 54, 24, WHITE, 1);
            else viewText("B: aufstehen", hx, hy - 10, 20, mitA(WHITE, .75f), 1);
        } else if (w.sfLeckBei(i) >= 0) {
            if (sfTat[i][2] < 6) hilfe(p.pos, 2.6f, "flicken!", 1, i);
        } else if ((k == 1 || k == 2) && !s.laed[size_t(k - 1)] && !s.traegt[size_t(i)])
            hinPfeil(m + SF_PLATZ[3], 2, GOLDGELB, float(w.takt));
        else if (k >= 0 && k < 3 && !s.traegt[size_t(i)]) {
            bool belegt = false;
            for (int j = 0; j < 4; j++) belegt |= j != i && w.sp[size_t(j)].aktiv && !w.sp[size_t(j)].computer && s.posten[size_t(j)] == k;
            if (!belegt) hilfe(p.pos, 2.6f, k ? "an die Kanone!" : "ans Steuer!", 0, i);
        } else if (s.traegt[size_t(i)])
            for (int q = 0; q < 2; q++)  // steht nur auf einer Seite etwas zum Treffen, dann nur dorthin
                if (s.laed[size_t(q)] < SF_VOLL && (seite[q] || !seite[1 - q])) hinPfeil(m + SF_PLATZ[q + 1], 2, GOLDGELB, float(w.takt));
    }
}

// ---------- Die Kanonengolems ----------
static float goDreh[3] = {}, goGang[3] = {};
static V2 goOrt[3];
static int goTipp = 0;  // so oft flog schon eine Kugel zurück
static bool goDa(const Welt& w) { return bossDa(w) && w.boss.art == BA::Kanonengolems; }
struct GoHaltung {
    float y = 0, kipp = 0, roll = 0, hoch = 1, rohr = 0, ts = 0;
    bool zu = false, boese = false;
    Color ton = WHITE;
};
static void goKoerper(int nr, V2 o, float dreh, const GoHaltung& h) {
    auto setz = [&](int was, V2 p, float y) {
        auto& l = stelle(was, p, y, dreh, 1.12f, h.kipp, h.ton, h.ts);
        l.form[1] = h.hoch, l.form[0] = l.form[2] = 1 + (1 - h.hoch) * .5f, l.form[3] = h.roll;
    };
    setz(T_GO_0 + nr, o, h.y);
    if (h.zu) setz(T_GO_LIDER, o, h.y);
    if (h.boese) setz(T_GO_BRAUEN, o, h.y);
    setz(T_GO_ROHR, o - V2{sinf(dreh), cosf(dreh)} * (h.rohr * .32f), h.y);
}
static bool goDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer.rfind("golem", 0) != 0 || wer.size() != 6) return false;
    GoHaltung h;
    if (tut == "jubelt") h.y = .32f * fabsf(sinf(zeit * 5 + float(wer[5]))), h.roll = .06f * sinf(zeit * 5);
    if (tut == "zittert") h.roll = .02f * sinf(zeit * 40);
    h.hoch = 1 + .02f * sinf(zeit * 2.4f), h.zu = fmodf(zeit + float(wer[5]) * .7f, 3.4f) < .14f;
    goKoerper(std::clamp(wer[5] - '1', 0, 2), p, dreh, h);
    return true;
}
static void golemBild(const Welt& w) {
    const float T = w.takt;
    if (!goDa(w)) {  // sie schlafen, ganz verstaubt, übereinander
        goTipp = 0;
        for (size_t k = size_t(std::max(0, w.kampfZahl)); k < w.plan.kampf.size(); k++)
            if (const auto& q = w.plan.kampf[k]; q.boss == BA::Kanonengolems && imBlick(q.f.mitte(), 34))
                for (int n = 0; n < 3; n++) {
                    GoHaltung h;
                    h.zu = true, h.ton = MOTTENLILA, h.ts = .3f, h.hoch = 1 + .03f * sinf(T * .04f + float(n)), h.roll = .02f * sinf(T * .03f + float(n) * 2);
                    goKoerper(n, q.f.mitte() + V2{(float(n) - 1) * 3.4f, -q.f.halb().z * .3f + (n == 1 ? 0 : 1.4f)}, (1 - float(n)) * .35f, h);
                }
        return;
    }
    const auto& b = w.boss;
    const auto& s = w.golem;
    const float t = b.t;
    for (int k = 0; k < 3; k++) {
        const size_t n = size_t(k);
        const auto& g = w.ge[size_t(b.teil[n])];
        if (b.z != BZ::Befreit) goOrt[k] = g.pos;
        V2 o = goOrt[k];
        GoHaltung h;
        h.ton = MOTTENLILA, h.ts = .16f, h.y = s.hoch[n], h.boese = true;
        h.hoch = 1 + .025f * sinf(T * .08f + float(k) * 2), h.zu = (w.takt + k * 47) % 190 < 8;
        const float seit = T - float(s.stoss[n]);
        h.rohr = seit < 40 ? expf(-seit * .12f) : 0, h.hoch -= seit < 30 ? .16f * expf(-seit * .16f) : 0;
        h.roll = .07f * sinf(goGang[k]), h.y += .1f * fabsf(cosf(goGang[k])) * (goGang[k] > 0 ? 1 : 0);
        if (s.laedt[n] && b.z == BZ::Angriff && b.angriff == 0) {  // bläst sich auf
            const float f = std::clamp(1 - float(s.laedt[n]) / float(std::max(1, b.ansage)), 0.f, 1.f);
            h.hoch = 1 + .12f * f, h.rohr = -.25f * f * (.5f + .5f * sinf(T * .8f));
            if (s.laedt[n] < 16) h.ton = {255, 90, 70, 255}, h.ts = .32f;
        }
        if (s.springt[n]) h.hoch = s.hoch[n] > .05f ? 1.1f : 1 - .22f * std::min(1.f, t / 24) + .02f * sinf(T * .9f);
        if (s.liegt[n] && !s.turm) {  // umgefallen, das Rohr zeigt in den Himmel
            const float f = b.z == BZ::Rappelt ? 1 - std::min(1.f, t / 30) : std::min(1.f, float(w.takt - s.raus[n]) / 20);
            h.kipp = -1.35f * f, h.y += .75f * f, h.roll = .08f * sinf(T * .09f + float(k)) + (b.z == BZ::Rappelt ? .1f * sinf(T * .8f) : 0), h.zu = w.takt / 20 % 2 && b.z != BZ::Rappelt;
            h.ton = b.z == BZ::Wanken ? sigOffenTon(T).c : WHITE, h.ts = b.z == BZ::Wanken ? sigOffenTon(T).s : .1f;
        } else if (w.panzerDa() && s.laedt[n] == 0) {
            const SigTon q = sigPanzerTon(zielPrallt);
            h.ton = q.c, h.ts = q.s, h.roll += .07f * zielPrallt * sinf(zielPrallt * 18);
        }
        if (s.liegt[n] && s.turm) {  // purzelt gerade unten heraus
            const float f = std::min(1.f, float(w.takt - s.raus[n]) / 20);
            h.kipp = -1.35f * f, h.y += .75f * f, h.ts = .1f, h.ton = WHITE, h.zu = w.takt / 20 % 2;
        }
        if (s.turm && !s.liegt[n]) {
            const float neigt = (.02f + .13f * s.wackel) * sinf(T * (.06f + .1f * s.wackel));
            o.x -= neigt * s.hoch[n], h.roll = neigt;
        }
        if (b.z == BZ::Auftritt) {  // purzeln nacheinander herein
            const float f = std::clamp((t - float(k) * 18) / 26, 0.f, 1.f), nach = t - float(k) * 18 - 26;
            h.y += 11 * (1 - f) * (1 - f) * (f < 1), h.hoch = f < 1 ? 1.1f : 1 - .3f * expf(-nach * .13f) * cosf(nach * .4f);
        }
        if (b.z == BZ::Wandel) h.roll = .06f * sinf(T * 1.1f + float(k)), h.ton = {255, 110, 80, 255}, h.ts = t > 60 ? .3f + .1f * sinf(T * .4f) : .16f;
        if (b.z == BZ::Befreit) h = GoHaltung{}, h.ts = t < 24 ? .9f * (1 - t / 24) : 0, h.y = .34f * fabsf(sinf(T * .1f + float(k))), h.zu = (w.takt + k * 47) % 150 < 8, h.rohr = fmodf(t + float(k) * 24, 72) < 14 ? 1 - fmodf(t + float(k) * 24, 72) / 14 : 0, h.kipp = -.5f;
        if (g.blitz > 0 && b.z != BZ::Befreit) h.ton = WHITE, h.ts = .3f * float(g.blitz) / 8, h.hoch *= 1 + .05f * sinf(float(g.blitz) * .39f);
        else if (g.frost > 0 && b.z != BZ::Befreit) h.ton = {130, 200, 255, 255}, h.ts = .3f;
        static float durch[3] = {};
        bool dahinter = false;
        for (auto& p : w.sp)
            if (const V2 d = g.pos - p.pos; p.aktiv && b.z != BZ::Befreit) dahinter |= d.z > .3f && d.z < 1.9f + s.hoch[n] * 1.2f && fabsf(d.x) < 1.2f;
        durch[k] += ((dahinter ? BOSS_DURCH : 0) - durch[k]) * .12f;
        const size_t ab = lagen.size();
        goKoerper(k, o, b.z == BZ::Befreit ? (1 - float(k)) * .3f : goDreh[k], h);
        for (size_t i = ab; i < lagen.size() && durch[k] > .08f; i++) lagen[i].durch = durch[k];
    }
}
static void goKugeln(const Welt& w) {
    if (!goDa(w)) return;
    const float T = w.takt;
    for (auto& q : w.golem.kugel) {
        if (!q.z) continue;
        const V2 r = norm(q.nach - q.von);
        const float rest = float(q.brennt - q.t);
        if (q.z == 1) {
            auto& l = stelle(T_KB_BOMBE, q.o, .3f * fabsf(sinf(float(q.t) * .22f)), atan2f(r.x, r.z), 1.05f);
            l.form[1] = 1 + .1f * sinf(float(q.t) * .44f);
        } else if (q.z == 2) {
            const bool eilig = rest <= float(GO_EILIG);
            auto& l = stelle(T_KB_BOMBE, q.o, .02f, .2f * sinf(T * .05f), 1.25f * (eilig ? sigKnalltGross(rest) : 1 + .06f * sigAtem(T)));
            sigAn(l, eilig ? sigKnalltTon(rest) : sigNutzenTon(T));
            l.form[3] = eilig ? 0 : .16f * sigWackel(T);
        } else
            stelle(T_KB_BOMBE, q.o, .5f + .3f * sinf(std::min(1.f, float(q.t) / 24) * PI), T * .5f, 1.05f, 0, GOLDGELB, .35f);
    }
}
static void golemBoden(const Welt& w) {
    if (!goDa(w)) return;
    for (auto& q : w.golem.kugel)
        if (q.z == 1 || q.z == 3) kreis(q.o, .05f, .5f, {40, 30, 62, 120}, .5f, .5f);
    if (w.boss.z == BZ::Wanken)  // alle drei liegen, auf jeden darf man hauen
        for (int k = 0; k < 3; k++)
            if (w.boss.teil[size_t(k)] != w.boss.vorn()) sigOffenBoden(goOrt[k], 1.65f, float(w.takt));
    for (int k = 0; k < 3; k++)
        if (w.golem.hoch[size_t(k)] > .3f && !w.golem.turm) kreis(goOrt[k], .05f, .9f, {40, 30, 62, 130}, .5f, .5f);
}
static void golemTaktBild(const Welt& w) {
    if (!goDa(w)) return;
    const auto& b = w.boss;
    const auto& s = w.golem;
    for (int k = 0; k < 3; k++) {
        const auto& g = w.ge[size_t(b.teil[size_t(k)])];
        const float lief = laenge(g.pos - goOrt[k]);
        goGang[k] = b.z != BZ::Befreit && lief > .006f && s.hoch[size_t(k)] < .05f && !s.turm ? goGang[k] + .22f : 0;
        const float will = atan2f(g.blick.x, g.blick.z);
        goDreh[k] += remainderf(will - goDreh[k], 2 * PI) * (s.turm == 2 ? 1 : .16f);
        if (s.liegt[size_t(k)] && b.z != BZ::Rappelt && w.takt % 16 == k * 5) plus(FA::Stern, g.pos + V2{zf() * 1.4f - .7f, zf() - .5f}, 1.9f, .36f, 30, WHITE, {0, .02f, 0});
        if (b.z == BZ::Auftritt && b.t == k * 18 + 26) wackel = std::max(wackel, .4f), ringsum(FA::Staub, g.pos, .2f, 12, .9f, 30, SANDSTAUB, .09f, .03f);
        if (b.z == BZ::Befreit && b.t > 30 && b.t < 900 && (b.t + k * 24) % 72 == 0) {  // Feuerwerk statt Staub
            const Color F[3] = {{255, 130, 120, 255}, {130, 196, 255, 255}, {255, 220, 110, 255}};
            const V2 o = goOrt[k] + V2{zf() * 3 - 1.5f, -1.5f - zf()};
            for (int v = 0; v < 2; v++) ringsum(FA::Stern, o, 4.6f + zf(), 12, .5f, 46, F[(k + v) % 3], .07f + .05f * float(v), .02f);
            plus(FA::Ring, o, 4.8f, 1.6f, 22, F[k]);
        }
    }
    for (auto& q : s.kugel) {
        if (q.z == 2 && w.takt % 3 == 0) plus(FA::Funke, q.o + V2{.26f, 0}, 1.45f, .22f, 14, {255, 226, 130, 255}, {zf() * .05f - .025f, .04f, zf() * .04f - .02f});
        if (q.z == 3) plus(FA::Funke, q.o, 1, .4f, 18, GOLDGELB, {});
        if (q.z == 1 && w.takt % 4 == 0) plus(FA::Staub, q.o, .2f, .4f, 20, SANDSTAUB, {0, .02f, 0});
    }
}
static void golemZeichen(const Welt& w) {
    if (!goDa(w) || w.wahlZeit || goTipp > 2) return;
    for (auto& q : w.golem.kugel) {
        if (q.z != 2) continue;
        bool nah = false;  // nur bei den ersten Kugeln: die Taste, wenn einer davorsteht
        for (int i = 0; i < 4; i++)
            if (const auto& p = w.sp[size_t(i)]; p.aktiv && !p.computer && viewArt[i] && p.z != SZ::Blase && laenge(p.pos - q.o) < 2.6f && !nah) {
                const Vector2 v = bildOrt({q.o.x, 2, q.o.z}, kam);
                nah = true, tastenRing({v.x, std::clamp(v.y - 26, 190.f, 600.f)}, 0, viewArt[i] == 2, "zurück!", int(w.takt), false, 1);
            }
    }
}
static bool golemEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    switch (e.art) {
        case EA::GoZielt: return true;
        case EA::GoSchuss: {
            const V2 r = norm(e.nach);
            wackel = std::max(wackel, .2f), plus(FA::Ring, o, 1, 1.3f, 12, {255, 226, 150, 255});
            for (int n = 0; n < 7; n++) plus(FA::Staub, o + r * (.2f * float(n)), 1, .5f + .4f * zf(), 26 + 12 * zf(), {250, 246, 238, 255}, {r.x * .07f + zf() * .04f - .02f, .02f, r.z * .07f + zf() * .04f - .02f});
            return true;
        }
        case EA::GoBleibt: ringsum(FA::Staub, o, .2f, 6, .5f, 22, SANDSTAUB, .05f, .03f); return true;
        case EA::GoKnall:
            wackel = std::max(wackel, .4f), plus(FA::Ring, o, .2f, 2.4f, 18, {255, 200, 130, 255});
            ringsum(FA::Staub, o, .5f, 14, 1, 32, MOTTENLILA, .1f, .05f), sagtEinmal("Bumm!", o, {255, 170, 130, 255});
            return true;
        case EA::GoZurueck: goTipp++, plus(FA::Ring, o, .7f, 1.6f, 14, WHITE), ringsum(FA::Stern, o, .8f, 7, .4f, 26, GOLDGELB, .08f, .06f), sagtEinmal(goTipp % 2 ? "Zurück damit!" : "Hepp!", o, GOLDGELB); return true;
        case EA::GoTrifft: wackel = std::max(wackel, .4f), ringsum(FA::Stern, o, 1.6f, 12, .5f, 36, GOLDGELB, .1f, .09f), ringsum(FA::Staub, o, 1, 14, .9f, 34, MOTTENLILA, .09f, .05f); return true;
        case EA::GoFaellt: sagtEinmal("Plumps!", o, WHITE), ringsum(FA::Staub, o, .2f, 10, .8f, 28, SANDSTAUB, .08f, .03f); return true;
        case EA::GoAuf: plus(FA::Ring, o, .3f, 1.3f, 16, {236, 224, 206, 255}); return true;
        case EA::GoRumst: wackel = std::max(wackel, .4f), plus(FA::Ring, o, .1f, 2.2f, 18, {255, 240, 210, 255}), ringsum(FA::Staub, o, .2f, 12, .9f, 28, SANDSTAUB, .1f, .03f); return true;
        case EA::GoTurm: sagtEinmal("Alle Mann aufeinander!", o, GOLDGELB); return true;
        case EA::GoRing: wackel = std::max(wackel, .3f), ringsum(FA::Staub, o, .3f, 14, .8f, 26, WHITE, .11f, .02f); return true;
        case EA::GoKippt: wackel = std::max(wackel, .8f), ringsum(FA::Staub, o, .4f, 22, 1.2f, 40, SANDSTAUB, .13f, .05f), ringsum(FA::Stern, o, 2.6f, 14, .55f, 46, GOLDGELB, .11f, .1f), sagtEinmal("Umgepurzelt!", o, GOLDGELB); return true;
        case EA::GoWuetend: wackel = std::max(wackel, .4f); return true;
        default: return false;
    }
}
