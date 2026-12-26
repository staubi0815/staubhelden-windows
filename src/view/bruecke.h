// Brückenbauer: Bäche, Trittplatten, Umrisse, Fels, Staubfrösche. Wird nur von view.cpp eingebunden.
static bool brueckeLaeuft(const Welt& w) { return w.spiel.art == SA::Bruecke && !w.gewonnen && w.kampf >= 0; }
static int platteFall[3][8];  // Takte, seit die Platte liegt
static bool brueckeTipp = false;
static float bachHoch(const Welt& w, int nr) {  // die Flut hebt das Wasser
    auto& b = w.bruecke;
    if (!brueckeLaeuft(w) || nr != b.nr) return 0;
    if (b.flut) return .42f * sinf(PI * std::min(1.f, b.flut / 125.f));
    if (b.bach[nr].fertig || w.spiel.runde == 0) return 0;
    const float knapp = std::clamp(1 - b.frist / 720.f, 0.f, 1.f);
    return .05f * knapp * (1 + .5f * sinf(w.takt * .12f));
}
static void brueckeBild(const Welt& w) {
    auto& b = w.bruecke;
    if (!b.da) return;
    const float T = w.takt;
    const bool an = brueckeLaeuft(w);
    const bool allein = w.spielerzahl() < 2;
    for (int r = 0; r < 3; r++) {
        auto& q = b.bach[r];
        const float mx = (q.a + q.b) * .5f, breit = q.b - q.a;
        if (!imBlick({mx, b.mitte}, 44)) continue;
        const float hoch = bachHoch(w, r);
        stelle(T_BACHUFER, {q.a, b.mitte}, 0, 0, 1);
        stelle(T_BACHUFER, {q.b, b.mitte}, 0, PI, 1);
        auto& l = stelle(T_BACHWASSER, {mx, b.mitte}, hoch, 0, 1);
        l.form[0] = breit - 3.8f + (hoch > .06f ? 4.6f : 0);
        const float eil = b.flut && r == b.nr ? 3.2f : 1;
        for (int k = 0; k < 11; k++) {  // Schaum treibt nach vorn
            const float zz = fmodf(k * 4.7f + T * .032f * eil + 60, 46) - 23;
            const float xx = q.a + 1.1f + fmodf(k * 3.37f + r, breit - 2.2f);
            if (std::fabs(zz) < 2.3f && q.liegt[0]) continue;
            stelle(T_SCHAUM, {xx + .15f * sinf(T * .04f + k), b.mitte + zz}, hoch + .012f, 0,
                   (.75f + .25f * sinf(k * 2.f)) * (b.flut ? 1.5f : 1));
        }
        if (hoch > .1f)  // die Flut schäumt am Rand
            for (int k = 0; k < 44; k++) {
                const float zz = fmodf(k * 1.05f + T * .09f, 46) - 23, s = (k % 2 ? .5f : -.5f) * (breit + .7f);
                stelle(T_SCHAUM, {mx + s + .22f * sinf(k * 1.9f + T * .1f), b.mitte + zz}, hoch + .03f,
                       (k % 2 ? .5f : -.5f) * PI, 1.35f + .4f * sinf(k * 2.3f));
            }
        for (int k = 0; k < q.spalten * 2; k++) {
            if (!q.liegt[k]) {
                platteFall[r][k] = 0;
                continue;
            }
            if (q.liegt[k] == 2 && k % 2) continue;
            const int t = ++platteFall[r][k];
            const float x = q.a + (k / 2 + .5f) * BR_SPALTE,
                        z = b.mitte + (q.liegt[k] == 2 ? 0 : (k % 2 ? .5f : -.5f) * BR_BREIT);
            const float f = expf(-t * .11f);
            stelle(q.liegt[k] == 2 ? T_TRITTPLATTE_BREIT : T_TRITTPLATTE, {x, z}, -.12f * f * cosf(t * .35f), k * PI, 1,
                   .16f * f * sinf(t * .4f));
        }
        if (an && r == b.nr && !b.flut && !q.fertig) {  // hier fehlt noch etwas
            const float puls = .5f + .5f * sinf(T * .11f);
            for (int s = 0; s < q.spalten; s++) {
                if (q.liegt[s * 2] && q.liegt[s * 2 + 1]) continue;
                bool vorn = true;
                for (int v = 0; v < s * 2; v++) vorn &= q.liegt[v] != 0;
                for (int n = 0; n < 2; n++) {
                    if (q.liegt[s * 2 + n] || (allein && n && !q.liegt[s * 2])) continue;
                    const bool ganz = allein && !q.liegt[s * 2 + 1];
                    const V2 o{q.a + (s + .5f) * BR_SPALTE, b.mitte + (ganz ? 0 : (n ? .5f : -.5f) * BR_BREIT)};
                    stelle(ganz ? T_UMRISS_BREIT : T_UMRISS, o, hoch + .02f + (vorn ? .05f * puls : 0), 0,
                           vorn ? .94f + .05f * puls : .8f, 0, vorn ? GOLDGELB : Color{120, 170, 210, 255},
                           vorn ? .35f + .4f * puls : .75f);
                }
            }
            if (q.fels) {  // das Loch für den Fels
                const V2 o{q.b - BR_FELS * .5f, b.mitte};
                const bool bald = w.brueckeSteht(r);
                stelle(T_UMRISS_BREIT, o, hoch + .02f + (bald ? .05f * puls : 0), 0, bald ? 1 + .05f * puls : .9f, 0,
                       bald ? GOLDGELB : Color{120, 170, 210, 255}, bald ? .35f + .4f * puls : .75f);
            }
        }
    }
    auto& q = b.bach[2];
    if (imBlick(b.fels, 34)) {
        static int fiel = 0;
        fiel = q.fertig ? fiel + 1 : 0;
        const float f = std::min(1.f, fiel / 16.f), wipp = q.fertig ? 0 : .02f * sinf(T * .5f) * (b.schiebt != 0);
        const float y =
            1.42f + wipp - 1.62f * f * f + (fiel > 16 ? .1f * expf(-(fiel - 16) * .1f) * cosf(fiel * .4f) : 0);
        auto& l = stelle(T_ROLLFELS, b.fels, y, PI * .5f, 1.04f, b.rollt);
        if (q.fertig) l.form[0] = l.form[2] = 1 + .16f * f;
    }
}
static void froschBild(const Welt& w, int i) {
    auto& g = w.ge[i];
    const float T = w.takt;
    const int flug = std::min(20, g.dauer - 6);
    const bool ansagt = g.z == GZ::Ansage, fliegt = ansagt && g.t >= g.dauer - flug;
    float y = 0, dick = 1, hoch = 1;
    if (fliegt) {
        const float f = std::clamp(float(g.t - g.dauer + flug) / flug, 0.f, 1.f);
        y = 1.9f * 4 * f * (1 - f), hoch = 1.12f;
    } else if (ansagt)  // duckt sich und bläst die Backen auf
        hoch = .74f + .05f * sinf(T * .8f), dick = 1.12f;
    else if (g.z == GZ::Laeuft) {
        const float f = float(g.t % HUEPFER) / HUEPFER;
        y = f > .33f ? .75f * sinf((f - .33f) / .67f * PI) : 0, hoch = f > .33f ? 1.05f : .9f;
    } else if (g.z == GZ::Pause)
        hoch = 1 + .06f * sinf(T * .3f);
    if (g.z == GZ::Entsteht) y = -.6f + .6f * std::min(1.f, g.t / 40.f);
    const bool heiss = ansagt && g.dauer - g.t < 26;
    auto& l = stelle(fliegt || y > .3f ? T_FROSCH_SPRUNG : T_FROSCH, g.pos, y, atan2f(g.blick.x, g.blick.z), 1.18f,
                     fliegt                ? -.18f
                     : g.z == GZ::Betaeubt ? .16f * sinf(g.t * .2f)
                                           : 0,
                     g.blitz > 0 ? WHITE
                     : heiss     ? Color{255, 110, 80, 255}
                                 : Color{130, 200, 255, 255},
                     g.blitz > 0 ? .7f
                     : heiss     ? .3f
                     : g.eis > 0 ? .65f
                                 : 0);
    l.form[1] = hoch, l.form[0] = l.form[2] = dick;
}
static void brueckeBoden(const Welt& w) {
    if (!brueckeLaeuft(w) || w.wellenPause > 0) return;
    auto& b = w.bruecke;
    if (b.schiebt) kreis(b.fels, .06f, 1.9f, {150, 255, 150, 255}, .1f, .2f);
}
static void brueckeZeichen(const Welt& w) {
    if (!brueckeLaeuft(w) || w.wellenPause > 0 || w.wahlZeit || w.bruecke.flut || w.spiel.runde == 0) return;
    auto& b = w.bruecke;
    auto& q = b.bach[b.nr];
    if (q.fertig) {
        if (!b.fertig) hinPfeil({q.b + 2.6f, b.mitte}, 1.6f, {150, 236, 130, 255}, w.takt * 1.5f);
        return;
    }
    const bool felsDran = q.fels && w.brueckeSteht(b.nr);
    int leer = 0, trage = 0, text = 0;
    for (int k = 0; k < q.spalten * 2; k++) leer += !q.liegt[k];
    if (w.spielerzahl() < 2) leer = (leer + 1) / 2;
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        if (!p.aktiv) continue;
        trage += p.stein;
        if (!viewArt[i] || p.z == SZ::Blase || !p.stein) continue;
        const int k = w.brueckeFrei(p.pos);
        int an = -1;
        const bool legt = k >= 0 && laenge(w.brueckePlatz(k) - p.pos) < 2.5f;
        const int wurf = legt ? 0 : w.brueckeWurfziel(i, an);
        if (!legt && !wurf) continue;
        Vector2 m = bildOrt({p.pos.x, 3.5f, p.pos.z}, kam);
        tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 16, 205.f, 560.f)}, 0, viewArt[i] == 2,
                   text++     ? ""
                   : legt     ? "hinlegen!"
                   : wurf > 1 ? "zuwerfen!"
                              : "werfen!",
                   w.takt * 1.4f, false, !legt);
    }
    if (felsDran) {
        if (!b.schiebt) hinPfeil(b.fels, 3.3f, GOLDGELB, w.takt * 1.4f);
        return;
    }
    if (trage)
        if (const int k = w.brueckeFrei({q.a, b.mitte}); k >= 0) hinPfeil(w.brueckePlatz(k), .8f, GOLDGELB, w.takt);
    if (leer > trage)
        for (auto& d : w.dinge) {
            if (d.art != DA::Steine || d.nr <= 0 || !w.katapultHier(d) || d.pos.x > q.a || d.pos.x < q.a - BR_BACH)
                continue;
            bool nah = false;
            for (int i = 0; i < 4; i++) nah |= w.sp[i].aktiv && viewArt[i] && w.dingBei(i) == int(&d - w.dinge.data());
            if (!nah) hinPfeil(d.pos, 1.9f, {236, 226, 250, 255}, w.takt);
        }
}
static void brueckeZeile(const Welt& w) {
    auto& b = w.bruecke;
    auto& q = b.bach[b.nr];
    int leer = 0;
    for (int k = 0; k < q.spalten * 2; k++) leer += !q.liegt[k];
    if (w.spielerzahl() < 2) leer = (leer + 1) / 2;
    viewText(b.flut               ? "Die Flut kommt!"
             : q.fertig           ? "Die Brücke hält! Alle hinüber!"
             : w.spiel.runde == 0 ? "Die Brückenbauer"
             : leer
                 ? TextFormat(leer > 1 ? "Baut die Brücke!  Noch %d Steine" : "Baut die Brücke!  Noch %d Stein", leer)
                 : "Alle zusammen: Schiebt den Fels!",
             640, 8, 30, WHITE, 1);
    if (b.flut || q.fertig || w.spiel.runde == 0 || b.zeit <= 0) return;
    const float v = float(b.frist) / b.zeit, X = 1000, B = 150, Y = 84;  // so lange noch bis zur Flut
    const bool knapp = b.frist < 720;
    DrawRectangleRounded({X - 40, Y - 16, B + 54, 32}, 1, 10, {40, 30, 62, 190});
    for (int k = 0; k < 2; k++)  // zwei Wellen
        for (int s = 0; s < 6; s++) {
            const float x = X - 33 + s * 3.6f, y = Y - 4 + k * 8;
            DrawLineEx({x, y + 2.6f * sinf(s * 1.4f)}, {x + 3.6f, y + 2.6f * sinf(s * 1.4f + 1.4f)}, 3,
                       {140, 214, 255, 255});
        }
    DrawRectangleRounded({X, Y - 6, B, 12}, 1, 8, {92, 76, 122, 255});
    if (v > .03f)
        DrawRectangleRounded({X, Y - 6, B * v, 12}, 1, 8,
                             knapp && w.takt / 12 % 2 ? Color{255, 110, 96, 255} : Color{140, 224, 255, 255});
}
static bool brueckeEreignis(const Welt& w, const Ereignis& e) {
    if (w.kampf < 0 || w.plan.kampf[w.kampf].spiel != SA::Bruecke) return false;
    const V2 o = e.pos;
    const Color GELB{255, 226, 120, 255}, NASS{206, 240, 255, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    auto platsch = [&](V2 p, float r) {
        plus(FA::Ring, p, .09f, r * 1.5f, 24, NASS);
        ringsum(FA::Funke, p, .2f, int(9 * r), .4f, 28, NASS, .05f * r, .13f);
        ringsum(FA::Staub, p, .1f, int(5 * r), .6f * r, 24, WHITE, .04f * r, .03f);
    };
    switch (e.art) {
        case EA::SpielRunde:
            if (e.wert > 1)
                melden(e.wert < 3 ? "Ein breiterer Bach. Und hier quakt etwas!"
                                  : "Der letzte Bach! Zum Schluss rollt der Fels",
                       GELB, 220);
            return true;
        case EA::SteinDa:
            ringsum(FA::Staub, o, .5f, 5, .4f, 18, {214, 206, 226, 255}, .05f, .02f);
            if (!brueckeTipp && w.spielerzahl() > 1)
                brueckeTipp = true, melden("Mit A werft ihr einem Freund den Stein zu", {255, 236, 190, 255}, 220);
            return true;
        case EA::BrueckeLiegt:
            platsch(o, e.nach.z > 1 ? 1.6f : 1.1f);
            wackel = std::max(wackel, .25f);
            ringsum(FA::Stern, o, .5f, 5, .32f, 30, WHITE, .06f, .08f);
            sagt(int(e.wert) ? "Klonk!" : "Passt!", o + V2{0, -1.6f}, GELB);
            return true;
        case EA::BrueckeFang:
            plus(FA::Ring, o, 1.6f, 1.6f, 16, WHITE);
            ringsum(FA::Stern, o, 1.8f, 5, .3f, 26, WHITE, .06f, .06f);
            sagt("Gefangen!", o + V2{0, -1.2f}, {190, 255, 200, 255});
            return true;
        case EA::BrueckePlatsch:
            platsch(o, 1);
            sagt("Platsch!", o, NASS);
            return true;
        case EA::BrueckeFertig:
            ringsum(FA::Stern, o, .8f, 22, .5f, 54, WHITE, .2f, .14f);
            wackel = std::max(wackel, e.wert > 2 ? 1.f : .3f);
            if (e.wert > 2) platsch(w.bruecke.fels, 2.4f), sagt("RUMMS!", w.bruecke.fels, GELB);
            if (e.wert > 2) melden("Geschafft! Was für eine Brücke!", GELB, 200);
            return true;
        case EA::BrueckeRollt:
            ringsum(FA::Staub, o + V2{0, 1.f}, .1f, 5, .6f, 24, {206, 196, 176, 255}, .04f, .02f);
            sagt("Hau ruck!", o + V2{0, -2.4f}, GELB);
            return true;
        case EA::BrueckeBald:
            melden("Das Wasser steigt! Gleich kommt die Flut", {150, 220, 255, 255}, 220);
            return true;
        case EA::BrueckeFlut:
            wackel = std::max(wackel, 1.f);
            for (int k = 0; k < 9; k++) platsch({o.x + (zf() - .5f) * 7, o.z - 7 + k * 1.7f}, 1.5f);
            sagt("WUSCH!", o, NASS);
            return true;
        case EA::FroschDa:
            platsch(o, 1.2f);
            sagt("Quak!", o + V2{0, -.8f}, {180, 240, 140, 255});
            return true;
        case EA::FroschWeg:
            platsch(o, 1);
            sagt("Quaaak!", o + V2{0, -.8f}, {180, 240, 140, 255});
            return true;
        default:
            return false;
    }
}
// Zeichen fürs Tauziehen, der Rest steht in tau.h. Erst einmal Y, danach zählt nur noch ein großer Knopf neben dem Seil: Sein Ring
// schließt sich, solange der Riese zieht, und wird grün, wenn alle A drücken sollen
static void punkte(float x, float y, int welche, Color c, float g);
static void tauKnopf(const Welt& w, Vector2 m, float r, float v, bool jetzt) {
    const Color grund = jetzt ? Color{52, 168, 84, 255} : Color{96, 88, 124, 255}, schrift = jetzt ? WHITE : Color{176, 168, 200, 255};
    int arten = 0;
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv) arten |= viewArt[i];
    if (arten == 3) m.x -= r + 26;
    for (int art = 1; art < 3; art++) {
        if (!((arten ? arten : 1) & art)) continue;
        DrawCircleV(m, r + 7, {40, 30, 62, 245}), DrawCircleV(m, r, grund);
        if (art == 2) punkte(m.x, m.y, 0, schrift, r * .042f);
        else viewText("A", m.x, m.y - r * .74f, r * 1.5f, schrift, 1);
        if (!jetzt) DrawRing(m, r + 8 + 34 * (1 - v), r + 15 + 34 * (1 - v), 0, 360, 48, {255, 150, 90, uint8_t(120 + 120 * v)});
        else DrawRing(m, r + 9, r + 18, -90, -90 + 360 * (1 - v), 48, {150, 240, 140, 255});
        m.x += 2 * r + 52;
    }
}
static void tauZeichen(const Welt& w) {
    if (!tauDa(w)) return;
    auto& t = w.tau;
    const float T = w.takt;
    const auto& g = w.ge[w.boss.vorn()];
    int text = 0, haelt = 0;
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        haelt += p.aktiv && t.platz[i] >= 0;
        if (!p.aktiv || !viewArt[i] || p.z != SZ::Frei || p.fest > 0 || t.rutscht[i] > 0 || t.platz[i] >= 0) continue;
        const Vector2 m = bildOrt({p.pos.x, 1.4f, p.pos.z}, kam);
        if (w.tauFrei(i) >= 0)
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 96, 205.f, 560.f)}, 0, viewArt[i] == 2, text++ ? "" : "festhalten!", T, false, false);
        else  // zu weit weg: Der Pfeil zeigt auf einen freien Griff
            for (int q = 0; q < w.spielerzahl(); q++)
                if (std::none_of(t.platz.begin(), t.platz.end(), [&](int x) { return x == q; })) {
                    hinPfeil(w.tauPlatz(q), 1.2f, GOLDGELB, T);
                    break;
                }
    }
    if (!haelt || t.z == TZ::Da) return;
    const Vector2 o = bildOrt({g.pos.x + 5.2f, 1.2f, w.tauPlatz(1).z}, kam);
    const Vector2 m{std::clamp(o.x, 940.f, 1080.f), std::clamp(o.y, 300.f, 430.f)};
    const bool jetzt = t.z == TZ::Schnauft;
    const float v = std::min(1.f, float(t.t) / std::max(1, t.dauer)), r = jetzt ? 60 + 4 * sinf(T * .5f) : 46;
    tauKnopf(w, m, r, v, jetzt);
    viewText(jetzt ? "Jetzt ziehen!" : v > .72f ? "Gleich ..." : "Nur festhalten!", m.x, m.y - r - 74, jetzt ? 48 : 36, jetzt ? Color{160, 246, 140, 255} : Color{255, 176, 130, 255}, 1);
    float x = m.x - 21 * float(w.spielerzahl() - 1);
    for (int i = 0; i < 4; i++) {  // wer in dieser Runde schon gezogen hat, leuchtet
        if (!w.sp[i].aktiv) continue;
        const Vector2 q{x, m.y + r + 40};
        DrawCircleV(q, 17, {40, 30, 62, 240}), DrawCircleV(q, 13, jetzt && t.ruck[i] ? SPF[i] : Color{92, 82, 118, 255});
        if (jetzt && t.ruck[i]) DrawTexturePro(tZeichen, zei(3), {q.x - 10, q.y - 10, 20, 20}, {}, 0, WHITE);
        x += 42;
    }
}
static void tauLeiste(const Welt& w) {  // statt der Lebensleiste: Auf welcher Seite hängt das Tuch?
    if (!tauDa(w)) return;
    auto& t = w.tau;
    const float X = 400, B = 480, Y = 52, mx = X + B * (.5f + .5f * std::clamp(t.zeigt, -1.f, 1.f));
    viewText("Tauziehen!", 640, 4, 34, {255, 238, 170, 255}, 1);
    DrawRectangleRounded({X - 6, Y - 6, B + 12, 32}, 1, 10, {40, 30, 62, 235});
    DrawRectangleRounded({X, Y, B, 20}, 1, 10, {214, 96, 84, 255});
    DrawRectangleRounded({X + B / 2, Y, B / 2, 20}, 1, 10, {120, 206, 112, 255});
    DrawRectangleRec({X + B / 2, Y, 14, 20}, {120, 206, 112, 255});
    DrawRectangleRec({X + B / 2 - 2, Y - 5, 4, 30}, {40, 30, 62, 255});
    const float r = t.z == TZ::Schnauft ? 20 + 2 * sinf(w.takt * .4f) : 18;
    DrawCircleV({mx, Y + 10}, r, {40, 30, 62, 255});
    DrawCircleV({mx, Y + 10}, r - 4, {255, 214, 84, 255});
}
static void kroneBoden(const Welt& w) {  // Ring um die liegende Krone, in der Jagd ein Fleck genau zwischen den beiden
    if (!w.bossKampf() || w.krone.z == KZ::Sitzt) return;
    auto& k = w.krone;
    const float T = w.takt;
    if (k.z == KZ::Liegt) kreis(k.ort, .05f, 1.2f, GOLDGELB, .16f + .08f * sinf(T * .15f), .4f);
    if (w.boss.z != BZ::Klau || k.z != KZ::Kopf || w.boss.teil[1] < 0) return;
    const V2 a = w.ge[w.boss.teil[0]].pos, b = w.ge[w.boss.teil[1]].pos;
    const bool kommen = k.satz > 0 && k.satz <= w.kroneSprung();
    if (!kommen) kreis((a + b) * .5f, .05f, 1.1f + .1f * sinf(T * .2f), {150, 255, 150, 255}, .24f, .55f);
}
static void kroneZeichen(const Welt& w) {
    if (!w.bossKampf() || w.gewonnen || w.wahlZeit || w.krone.z == KZ::Sitzt) return;
    auto& k = w.krone;
    const float T = w.takt;
    if (k.z == KZ::Liegt && k.t > 26) return hinPfeil(k.ort, 1.7f, GOLDGELB, T);
    const int i = w.kroneTraegt();
    if (i < 0) return;
    const auto& p = w.sp[i];
    const Vector2 m = bildOrt({p.pos.x, 3.5f, p.pos.z}, kam);
    const float x = std::clamp(m.x, 150.f, 1130.f), y = std::clamp(m.y - 22, 210.f, 560.f);
    if (w.boss.z != BZ::Klau) return viewText("Gleich geht es los!", x, y, 32, {255, 226, 120, 255}, 1);
    const bool kommen = k.satz > 6 && k.satz <= w.kroneSprung();
    viewText(kommen       ? "Weg da!"
             : k.satz < 0 ? "Zwischen die beiden!"
                          : "Warte ...",
             x, y, kommen ? 44 : 32, kommen ? Color{255, 150, 110, 255} : Color{170, 246, 150, 255}, 1);
    if (viewArt[i] && w.kroneFreund(i) >= 0 && !kommen)
        tastenRing({std::clamp(m.x + 96, 90.f, 1190.f), std::clamp(m.y + 128, 205.f, 560.f)}, 0, viewArt[i] == 2,
                   "zuwerfen", T, false, true);
    for (int n = 0; n < w.kroneSoll(); n++) {  // so viele Bonks fehlen noch
        const Vector2 o{948 + n * 42.f, 56};
        DrawCircleV(o, 18, {40, 30, 62, 235});
        DrawCircleV(o, 13, n < k.bonk ? Color{255, 214, 84, 255} : Color{92, 76, 122, 255});
    }
}
