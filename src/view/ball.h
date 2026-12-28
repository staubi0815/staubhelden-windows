// Goldapfel, Apfel-Tennis und Schleimbillard. Wird nur von view.cpp eingebunden.
static const Color GOLDGELB{255, 206, 72, 255}, APFELROT{255, 120, 92, 255}, SCHLEIMGRUEN{150, 236, 130, 255},
    BRUNNENBLAU{130, 210, 255, 255};
static float ballDreh[MAX_GEGNER] = {}, ballHoch[MAX_GEGNER] = {};
static int ballDa[MAX_GEGNER] = {};  // so lange ist er schon da
static void ballSpur(const Welt& w) {  // Drehung läuft mit dem Tempo mit, goldene Funken hinter dem Goldapfel
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = w.ge[i];
        if (!g.lebt || g.art != Art::Ball) {
            ballDreh[i] = 0, ballHoch[i] = 1, ballDa[i] = 0;
            continue;
        }
        ballDa[i]++;
        const float v = laenge(g.schub);
        ballDreh[i] += v * .025f;
        ballHoch[i] += (1 - ballHoch[i]) * .16f;
        if (g.blitz == 8) ballHoch[i] = .6f;
        const bool fliegt = g.sorte == BS::Riesig || (g.sorte == BS::Apfel && g.z == GZ::Laeuft);
        if ((g.sorte == BS::Gold && (v > 3 || (w.takt + i) % 20 == 0)) || (fliegt && w.takt % 2 == 0))
            plus(FA::Stern, g.pos + V2{zf() * .4f - .2f, zf() * .3f - .15f}, .5f + (fliegt ? 1.2f : 0.f), .3f, 22,
                 WHITE, {0, .012f, 0});
    }
}
// Höhe eines fliegenden Apfels: hoch aus der Krone, vor dem Helden hängt er einen Augenblick in Schlaghöhe
static float tennisHoehe(const Gegner& g, Stufe s) {
    if (g.z == GZ::Laeuft) {
        const float f = std::min(1.f, float(g.t) / g.dauer);
        return 1.1f + 2.4f * f + 3.2f * f * (1 - f);
    }
    const int haengt[STUFEN] = {40, 26, 18, 12}, H = haengt[int(s)], vor = std::max(1, g.dauer - H);
    if (g.t < vor) {
        const float f = float(g.t) / vor;
        return 3.6f * (1 - f) + 1.25f * f + 5.f * f * (1 - f);
    }
    const float f = std::min(1.f, float(g.t - vor) / H);
    return 1.25f - 1.05f * f * f;
}
static void ballBild(const Welt& w, int i) {
    auto& g = w.ge[i];
    const float T = w.takt, blitz = g.blitz > 0 ? .7f * g.blitz / 8 : 0, da = std::min(1.f, .3f + ballDa[i] / 14.f);
    switch (g.sorte) {
        case BS::Gold: {
            const float weg = g.t > 480 - 90 && g.t / 6 % 2 ? .75f : 1;  // blinkt, bevor er verschwindet
            const bool ruht = laenge(g.schub) < 1;  // liegt er da, hüpft er und atmet gelb
            auto& l = stelle(T_APFEL, g.pos, .1f + .3f * fabsf(sinf(T * .08f)) * ruht, ballDreh[i] + .3f * sigWackel(T) * ruht,
                             2.1f * weg, ballDreh[i] * 2.2f, blitz > 0 ? WHITE : SIG_GELB, blitz > 0 ? blitz : .55f + .35f * sigAtem(T));
            l.form[1] = ballHoch[i];
            return;
        }
        case BS::Apfel:
        case BS::Riesig: {
            const bool riesig = g.sorte == BS::Riesig;
            stelle(T_APFEL, g.pos, tennisHoehe(g, w.stufe) - (riesig ? .7f : 0), g.zahl * 1.3f,
                   (riesig ? 4.6f : 1.9f) * std::min(1.f, .4f + g.t / 14.f), g.t * (g.z == GZ::Laeuft ? .5f : .13f),
                   WHITE, blitz);
            return;
        }
        default: {
            const bool dick = g.sorte == BS::Dick;
            const float s = dick ? 2.05f : 1.05f, v = laenge(g.schub);
            float hoch = ballHoch[i] * (1 + .04f * sinf(T * .1f + i)), y = 0, dreh = atan2f(g.blick.x, g.blick.z);
            const bool sagt = g.z == GZ::Ansage;
            if (sagt) {
                const int flug = 22;
                const float f = float(g.t - g.dauer + flug) / flug;
                if (f <= 0)
                    hoch = .68f + .05f * sinf(T * .8f);
                else
                    y = 4.6f * f * (1 - f), hoch = 1.18f;
            } else if (v > .3f)
                dreh = ballDreh[i] * 4, y = .06f * fabsf(sinf(ballDreh[i] * 5));
            weich(T_SCHLEIM, g.pos, y, dreh, s * da, hoch, v > .3f ? .16f * sinf(ballDreh[i] * 5) : 0,
                  blitz > 0 ? WHITE
                  : sagt    ? Color{255, 110, 80, 255}
                            : WHITE,
                  blitz > 0 ? blitz
                  : sagt    ? .3f
                            : 0);
        }
    }
}
static bool ballDing(const Welt& w, const Ding& d) {
    const float T = w.takt;
    if (d.art == DA::Bande) {  // Federpilz: gibt nach und schnellt zurück
        const float f = expf(-d.t * .09f), s = 1 - .32f * f * cosf(d.t * .55f);
        auto& l = stelle(T_FEDERPILZ, d.pos, 0, .2f * sinf(d.pos.x), 1);
        l.form[1] = s * (1 + .02f * sinf(T * .05f + d.pos.x)), l.form[0] = l.form[2] = 1 + (1 - s) * .5f;
        return true;
    }
    if (d.art == DA::Brunnen) {  // wer schon drin ist, planscht vergnügt
        stelle(T_TEICH, d.pos, 0, d.pos.x, 1);
        for (int k = 0; k < std::min(5, d.nr); k++) {
            const float a = k * 1.257f + T * .012f, h = d.t < 30 && k == d.nr - 1 ? 1.6f * (1 - d.t / 30.f) : 0;
            weich(T_SCHLEIM, d.pos + V2{sinf(a), cosf(a)} * .55f, .16f + .06f * sinf(T * .11f + k * 2) + h, a + PI / 2,
                  .5f, 1 + .1f * sinf(T * .14f + k));
        }
        return true;
    }
    if (d.art != DA::Wurfbaum) return false;
    int nr = 0;
    for (auto& o : w.dinge) {
        if (&o == &d) break;
        nr += o.art == DA::Wurfbaum;
    }
    const float gross = nr == 2 ? 2.1f : 1.6f, dr = .25f * sinf(d.pos.x * 1.7f);
    if (d.fertig) {
        const float t = std::min(d.t, 200), f = expf(-t * .07f);
        auto& l = stelle(T_APFELBAUM, d.pos, 0, dr, gross, 0, WHITE, t < 14 ? .8f * (1 - t / 14) : 0);
        l.form[0] = l.form[2] = 1 + .24f * f * cosf(t * .3f), l.form[1] = 1 - .18f * f * cosf(t * .3f);
        l.form[3] = .02f * sinf(T * .03f + d.pos.x);
        return true;
    }
    const bool dran = w.spiel.art == SA::Tennis && w.spiel.runde == nr && w.spiel.t > 40;
    const float wurf = dran && d.t < 18 ? 1 - d.t / 18.f : 0;
    auto& l = stelle(T_APFELBAUM_STAUB, d.pos, 0, dr, gross, .2f * wurf, WHITE, wurf > .5f ? .3f * wurf : 0);
    l.form[1] = 1 + .03f * sinf(T * (dran ? .16f : .05f) + d.pos.x) - .12f * wurf;
    l.form[3] = (dran ? .05f : .02f) * sinf(T * (dran ? .13f : .04f) + d.pos.x);
    return true;
}
// Landeplatz eines Apfels. Der weite Ring zieht sich zu: Berührt er den Kreis, ist der Augenblick zum Schlagen da
static void apfelKreis(const Welt& w, const Gefahr& f) {
    const int vor = std::max(1, f.ansage - w.apfelHaengt());
    const float v = std::min(1.f, float(f.t) / vor), a = std::min(1.f, f.t / 8.f);
    const bool jetzt = f.t >= vor;
    kreis(f.pos, .052f, f.r, mitA(jetzt ? Color{255, 246, 190, 255} : GOLDGELB, .8f * a), .12f, jetzt ? .45f : .16f);
    if (!jetzt)
        kreis(f.pos, .056f, f.r + 2.6f * (1 - v), mitA({255, 246, 190, 255}, a * (.35f + .6f * v)), .1f, 0);
    else
        flach(zei(6), f.pos, .06f, f.r * 2.4f, 0, GOLDGELB);
}
static void ballBoden(const Welt& w) {
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Ball) continue;
        if (g.sorte == BS::Gold) {
            if (!w.hatZiel() || w.aufgabe() != ZS::Apfel) flach(zei(6), g.pos, .05f, 2.1f, 0, GOLDGELB);  // sonst: zielBoden
        }
    }
    // Steht ein Held an einer Kugel, zeigen Punkte, wohin sie rollt
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        if (!p.aktiv || p.computer || p.z == SZ::Blase) continue;
        int b = -1;
        float nah = 2.6f;
        for (int g = 0; g < MAX_GEGNER; g++) {
            auto& q = w.ge[g];
            if (!q.lebt || q.art != Art::Ball || q.sorte == BS::Apfel || q.sorte == BS::Riesig || laenge(q.schub) > 1)
                continue;
            if (const float d = laenge(q.pos - p.pos) - BALL_R[int(q.sorte)]; d < nah) nah = d, b = g;
        }
        if (b < 0) continue;
        const V2 o = w.ge[b].pos, r = w.ballRichtung(b, o - p.pos);
        const float ab = BALL_R[int(w.ge[b].sorte)] + .5f;
        for (int k = 0; k < 9; k++) {
            const float s = ab + k * .62f + fmodf(w.takt * .02f, 1.f) * .62f;
            const V2 q = o + r * s;
            if (!w.begehbar(q, .2f)) break;
            kreis(q, .06f, .15f - .011f * k, mitA(SPF[i], 1 - k * .1f), .06f, 1);
        }
    }
}
static void katapultZeile(const Welt& w);
static void fahrtZeile(const Welt& w);
static void rittZeile(const Welt& w);
static void krakeZeile(const Welt& w);
static void buschZeile(const Welt& w);
static void brueckeZeile(const Welt& w);
static void schlZeile(const Welt& w);
static void lichtZeile(const Welt& w);
static void rollenZeile(const Welt& w);
static void schlachtZeile(const Welt& w);
static void glockenZeile(const Welt& w);
static void fussZeile(const Welt& w);
static void wuZeile(const Welt& w);
static void dsZeile(const Welt& w);
static void skZeile(const Welt& w);
// Kopfzeile der Spiele. Wahr: sie ersetzt „Welle x von y"
static bool spielZeile(const Welt& w) {
    if (w.spiel.art == SA::Keins) return false;
    if (w.spiel.art == SA::Busch) {
        buschZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Schlitten) {
        schlZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Schlacht) {
        schlachtZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Kristalle) {
        krZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Armbrust) {
        abZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Suppe || w.spiel.art == SA::Teller) {
        w.spiel.art == SA::Suppe ? suZeile(w) : teZeile(w);
        return true;
    }
    if (juZeile(w)) return true;
    if (strandZeile(w) || tiefeZeile(w) || turmZeile(w) || sfZeile(w) || sandburgZeile(w) || glZeile(w) || wsZeile(w) || moZeile(w) || nbZeile(w) || qkZeile(w) || buZeile(w) || gkZeile(w) || psZeile(w) || dnZeile(w) || zpZeile(w)) return true;
    if (w.spiel.art == SA::Garten) {
        gaZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Ponyjagd) {
        pjZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Hof) {
        hofZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Orgel) {
        ogZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Kugel) {
        skZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Scheibe) {
        dsZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Geschwader || w.spiel.art == SA::Loecher || w.spiel.art == SA::Mauer) {
        w.spiel.art == SA::Geschwader ? gwZeile(w) : w.spiel.art == SA::Loecher ? loZeile(w) : mbZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Wuermchen) {
        wuZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Fussball) {
        fussZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Glocken) {
        glockenZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Rollen) {
        rollenZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Licht) {
        lichtZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Bruecke) {
        brueckeZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Krake) {
        krakeZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Ritt) {
        rittZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Talfahrt) {
        fahrtZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Katapult) {
        katapultZeile(w);
        return true;
    }
    if (w.spiel.art == SA::Billard) {
        const int n = w.baelle(BS::Schleim), d = w.baelle(BS::Dick);
        viewText(n + d == 0 ? "Schleimbillard!"
                 : n == 0   ? "Der ist zu dick! Schubst ihn, bis er zerspringt"
                            : TextFormat("Ab in den Teich!  Noch %d", n),
                 640, 8, 30, WHITE, 1);
        return true;
    }
    if (w.spiel.art == SA::Zugabe) {
        viewText(w.chor.fertig ? "Bravo!" : TextFormat("Die Zugabe  Teil %d von 3", std::clamp(w.spiel.runde + 1, 1, 3)), 640, 8, 30, WHITE, 1);
        return true;
    }
    int nr = 0, noch = 0;
    for (auto& d : w.dinge)
        if (d.art == DA::Wurfbaum && nr++ == w.spiel.runde) noch = d.nr;
    viewText(noch ? TextFormat("Schlagt die Äpfel zurück!  Noch %d", noch) : "Alle Bäume blühen!", 640, 8, 30, WHITE,
             1);
    return true;
}
static bool ballEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::SpielRunde: {
            const int n = int(e.wert);
            if (n < 2) return true;
            const bool tennis = w.spiel.art == SA::Tennis;
            melden(tennis ? (n == 2 ? "Der nächste wirft schneller!" : "Achtung, der Riesenapfel!")
                          : (n == 2 ? "Noch mehr Kugeln!" : "Oh! Der passt nicht in den Teich!"),
                   tennis ? GOLDGELB : SCHLEIMGRUEN, 170);
            return true;
        }
        case EA::BallSchuss: {
            const BS s = BS(int(e.nach.x));
            const Color c = s == BS::Gold ? GOLDGELB : s == BS::Apfel || s == BS::Riesig ? APFELROT : SCHLEIMGRUEN;
            const float h = s == BS::Apfel || s == BS::Riesig ? 1.1f : .4f;
            plus(FA::Funke, o, h, s == BS::Riesig ? 3.4f : 2.2f, 10, WHITE);
            plus(FA::Ring, o, .07f, s == BS::Riesig ? 2.4f : 1.4f, 14, c);
            ringsum(FA::Funke, o, h, 7, .4f, 16, c, .11f, .05f);
            if (s == BS::Riesig) {
                wackel = std::max(wackel, .35f);
                static const char* ZAHL[] = {"1!", "2!", "3!", "4!", "5!", "6!", "7!", "8!", "Immer weiter!"};
                sagt(ZAHL[std::clamp(int(e.nach.z), 0, 8)], o, GOLDGELB);
            } else if (s == BS::Apfel)
                sagt("Zurück!", o, GOLDGELB);
            return true;
        }
        case EA::BallPrallt:
            plus(FA::Ring, o, .3f, 1.1f, 12, WHITE);
            ringsum(FA::Staub, o, .3f, 5, .4f, 16, {255, 250, 232, 255}, .06f, .02f);
            return true;
        case EA::BallKlackt:
            plus(FA::Funke, o, .5f, 1.5f, 9, WHITE);
            return true;
        case EA::BallPlatzt:
            wackel = std::max(wackel, .5f);
            plus(FA::Ring, o, .07f, 3.f, 22, SCHLEIMGRUEN);
            ringsum(FA::Funke, o, .8f, 16, .6f, 28, SCHLEIMGRUEN, .13f, .1f);
            sagt("Plopp!", o, SCHLEIMGRUEN);
            return true;
        case EA::Eingelocht: {
            const int n = int(e.nach.x);
            plus(FA::Ring, o, .8f, 2.4f, 24, BRUNNENBLAU);
            ringsum(FA::Funke, o, 1.f, 12 + 4 * n, .5f, 30, BRUNNENBLAU, .08f, .13f);
            ringsum(FA::Stern, o, 1.f, 4 + 3 * n, .45f, 34, WHITE, .06f, .1f);
            sagt(n < 2    ? "Platsch!"
                 : n == 2 ? "Doppelt!"
                 : n == 3 ? "Dreifach!"
                          : "Unglaublich!",
                 o, n < 2 ? BRUNNENBLAU : GOLDGELB);
            return true;
        }
        case EA::ApfelWurf:
            ringsum(FA::Staub, o + V2{0, -.6f}, 3.f, e.wert > 0 ? 10 : 5, .8f, 26, {206, 176, 246, 255}, .07f, .02f);
            return true;
        case EA::BaumTreffer:
            wackel = std::max(wackel, .25f);
            plus(FA::Staub, o, 2.6f, 3.f, 32, {206, 176, 246, 255}, {0, .01f, 0}, zf() * 60);
            ringsum(FA::Staub, o, 2.4f, 10, 1.1f, 34, {224, 204, 255, 255}, .1f, .02f);
            ringsum(FA::Funke, o, 2.4f, 8, .5f, 22, APFELROT, .1f, .08f);
            return true;
        case EA::GoldDa:
            plus(FA::Ring, o, .07f, 2.2f, 24, GOLDGELB);
            ringsum(FA::Stern, o, .5f, 7, .4f, 34, WHITE, .06f, .08f);
            if (!ballTipp && viewHilfen == 1) ballTipp = true, melden("Ein Goldapfel! Schlagt ihn zum Schüttelbaum zurück", GOLDGELB, 260);
            return true;
        case EA::GoldTrifft:
            wackel = std::max(wackel, .7f);
            plus(FA::Funke, o, 1.4f, 5.f, 14, WHITE);
            plus(FA::Ring, o, .07f, 3.4f, 24, GOLDGELB);
            ringsum(FA::Stern, o, 1.4f, 14, .5f, 40, WHITE, .12f, .1f);
            if (!w.hatZiel()) sagt("Volltreffer!", o, GOLDGELB);
            return true;
        case EA::BaumKracht:
            wackel = std::max(wackel, 1.f);
            plus(FA::Ring, o, .07f, 4.5f, 26, {255, 246, 200, 255});
            ringsum(FA::Staub, o, 1.6f, 18, 1.3f, 40, {224, 204, 255, 255}, .13f, .03f);
            ringsum(FA::Stern, o, 2.f, 10, .5f, 44, WHITE, .1f, .1f);
            sagt("Rums! In den Baum!", o, GOLDGELB);
            return true;
        case EA::Knoten:
            wackel = std::max(wackel, .6f);
            plus(FA::Ring, o, .07f, 3.f, 26, {190, 230, 130, 255});
            ringsum(FA::Funke, o, .5f, 14, .6f, 30, {150, 110, 70, 255}, .1f, .11f);
            sagt("Verknotet!", o, {190, 236, 130, 255});
            return true;
        default:
            return false;
    }
}
