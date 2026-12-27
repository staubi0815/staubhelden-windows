// Superkräfte (Riese, Sternenglanz) und Riesenparade. Wird nur von view.cpp eingebunden.
static const Color GLANZ{255, 224, 96, 255}, RIESIG{140, 232, 150, 255}, UHRBLAU{140, 200, 255, 255};
static Color kraftFarbe(Kr k) { return k == Kr::Stern ? GLANZ : k == Kr::Zeit ? UHRBLAU : RIESIG; }
static int kraftSymbol(Kr k) { return k == Kr::Stern ? 15 : k == Kr::Zeit ? 30 : 29; }
static float paradeLeiste_ = 1;  // Leben des Riesenknochlings, weich nachgeführt
static bool kraftTipp[KRAEFTE + 1] = {};

// Plattgetreten: breit und flach, federt langsam wieder hoch
static float plattheit(const Gegner& g) { return std::clamp(g.platt / 14.f, 0.f, 1.f); }
static void plattDruecken(const Gegner& g, size_t ab) {
    const float k = plattheit(g);
    if (k <= 0) return;
    for (size_t i = ab; i < lagen.size(); i++) {
        auto& l = lagen[i];
        l.form[0] *= 1 + .5f * k, l.form[2] *= 1 + .5f * k, l.form[1] *= 1 - .8f * k, l.ort[1] *= 1 - .8f * k;
    }
}
static void bergBild(const Welt& w, int i) {
    auto& g = w.ge[i];
    const float voll = float(g.leben) / std::max(1, g.maxLeben),
                da = w.parade.z == PZ::Kugel || (w.parade.z == PZ::Berge && w.parade.runde)
                         ? std::min(1.f, w.parade.t / 24.f)
                         : 1,
                ruck = g.blitz > 0 ? sinf(g.blitz * .63f) * g.blitz / 10 : 0;
    auto& l = stelle(T_HAUFEN, g.pos, 0, g.pos.x * 1.7f + g.pos.z, 2.1f * da * (2 - da), 0, WHITE,
                     g.blitz > 0 ? .4f * g.blitz / 10 : 0);
    l.form[0] = l.form[2] = 1 + .12f * (1 - voll) + .14f * ruck;
    l.form[1] = .4f + .85f * voll - .2f * ruck + .02f * sinf(w.takt * .06f + g.pos.x);
}
// Am Boden: Schein unter der Kugel und unter den Helden mit Superkraft
static void kraftBoden(const Welt& w) {
    if (w.torGlanz()) {
        const V2 t = w.plan.kampf[w.kampf].tor;
        const Color c = kraftFarbe(Kr::Stern);
        flach(zei(6), t, .05f, 6.5f + .4f * sinf(w.takt * .12f), 0, c);
        const float f = fmodf(w.takt * .02f, 1.f);
        kreis(t, .055f, 1.2f + 2.2f * f, mitA(c, 1 - f), .1f);
    }
    if (w.kugel.lebt) {
        const Color c = kraftFarbe(w.kugel.art);
        const float da = std::min(1.f, w.kugel.t / 30.f), r = w.kugel.alle ? 1.6f : 1.f;
        flach(zei(6), w.kugel.pos, .05f, r * (2.6f + .3f * sinf(w.takt * .1f)) * da, 0, c);
        kreis(w.kugel.pos, .06f, r * (1.f + .12f * sinf(w.takt * .1f)) * da, c, .12f, .15f);
        const float f = fmodf(w.takt * .02f, 1.f);  // ein Ring läuft nach innen und zeigt: hierher
        kreis(w.kugel.pos, .055f, r * (3.2f - 2.2f * f) * da, mitA(c, f), .08f);
    }
    for (auto& p : w.sp) {
        if (!p.aktiv || p.kraft == Kr::Keine) continue;
        const Color c = kraftFarbe(p.kraft);
        if (p.kraft == Kr::Stern)
            flach(zei(6), p.pos, .05f, 2.6f + .3f * sinf(w.takt * .3f), 0, c);
        else if (p.z == SZ::Stampf && p.t < STAMPF_WIRK)  // so weit reicht der Stampfer
            kreis(p.pos, .055f, w.w.k.riese_radius * (.5f + .5f * p.t / STAMPF_WIRK), c, .16f, .12f);
    }
}
static void kugelBild(const Welt& w) {  // leuchtende Kugel, Sterne kreisen darum
    if (!w.kugel.lebt) return;
    const Color c = kraftFarbe(w.kugel.art);
    const float T = w.takt, da = std::min(1.f, w.kugel.t / 30.f), g = (w.kugel.alle ? 1.5f : 1.f) * da,
                h = .95f * g + .12f * sinf(T * .07f) + 5 * (1 - da) * (1 - da);
    const V2 o = w.kugel.pos;
    steht({o.x, h, o.z}, 3.4f * g, 0, zuv(6), mitA(c, .75f));
    steht({o.x, h, o.z}, 1.75f * g, 0, zuv(5), mitA(c, .95f));
    for (int i = 0; i < 5; i++) {
        const float a = T * .05f + i * 1.257f;
        steht({o.x + sinf(a) * 1.05f * g, h + .25f * sinf(a * 2) * g, o.z + cosf(a) * .7f * g}, .4f * g, a, zuv(3),
              WHITE);
    }
}
static void kugelSymbol(const Welt& w) {
    if (!w.kugel.lebt) return;
    const float da = std::min(1.f, w.kugel.t / 30.f), g = (w.kugel.alle ? 1.5f : 1.f) * da,
                h = .95f * g + .12f * sinf(w.takt * .07f) + 5 * (1 - da) * (1 - da);
    steht({w.kugel.pos.x, h + .02f, w.kugel.pos.z - .02f}, 1.05f * g, .1f * sinf(w.takt * .09f),
          suv(kraftSymbol(w.kugel.art)), WHITE);
}
// Symbol mit Ring, der abläuft
static void kraftRing(float x, float y, float r, const Spieler& p, int takt) {
    const bool bald = p.kraftZeit < KRAFT_BALD;
    const float v = std::clamp(float(p.kraftZeit) / std::max(1, p.kraftVoll), 0.f, 1.f);
    DrawCircleV({x, y}, r + 5, {40, 30, 62, 225});
    DrawRing({x, y}, r - 1, r + 4, -90, -90 + 360 * v, 36,
             bald && takt / 8 % 2 ? Color{255, 110, 90, 255} : kraftFarbe(p.kraft));
    DrawTexturePro(tSymbol, sym(kraftSymbol(p.kraft)), {x - r * .8f, y - r * .8f, r * 1.6f, r * 1.6f}, {}, 0, WHITE);
}
static Vector2 freierFleck(Rectangle r, Vector2 war, float oben);  // ringe.h
static void belegen(Rectangle r);
static float rufMass(), rufOben();
static void kraftMarken(const Welt& w) {  // nie auf einem anderen Helden
    static Vector2 war[4];
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.kraft == Kr::Keine || w.parade.z != PZ::Aus) continue;  // in der Parade läuft keine Zeit ab
        const Vector2 m = bildOrt({p.pos.x, 2.f * p.gross + .9f, p.pos.z}, kam);
        const float r = 19 * std::max(.8f, rufMass()), g = 1.4f * r, x = std::clamp(m.x, 40.f, 1240.f), y = std::clamp(m.y, 130.f, 600.f);
        const Vector2 ab = freierFleck({x - g, y - g, 2 * g, 2 * g}, war[i], rufOben());
        war[i] = ab, belegen({x + ab.x - g, y + ab.y - g, 2 * g, 2 * g});
        kraftRing(x + ab.x, y + ab.y, r, p, w.takt);
    }
}
// Kopfzeile der Riesenparade. Wahr: sie ersetzt „Welle x von y"
static bool paradeZeile(const Welt& w) {
    auto& q = w.parade;
    if (q.z == PZ::Aus) return false;
    if (q.z == PZ::Riese && q.riese >= 0 && w.ge[q.riese].lebt) {
        auto& g = w.ge[q.riese];
        const float X = 400, Y = 44, B = 480, H = 22,
                    v = std::clamp(float(g.leben) / std::max(1, g.maxLeben), 0.f, 1.f);
        paradeLeiste_ += std::clamp(v - paradeLeiste_, -.008f, 1.f);
        viewText("Der Riesenknochling", 640, 4, 34, {255, 238, 170, 255}, 1);
        DrawRectangleRounded({X - 5, Y - 5, B + 10, H + 10}, 1, 10, {40, 30, 62, 235});
        DrawRectangleRounded({X, Y, B, H}, 1, 10, {92, 76, 122, 255});
        auto balken = [&](float f, Color c) {
            if (f > .02f) DrawRectangleRounded({X, Y, std::max(H, B * f), H}, 1, 10, c);
        };
        balken(paradeLeiste_, {255, 240, 214, 255});
        balken(v, {228, 74, 92, 255});
        return true;
    }
    paradeLeiste_ = 1;
    const int n = w.berge();
    viewText(q.z == PZ::Kugel ? "Riesenparade! Lauft in die Kugel"
             : n              ? TextFormat("Stampft die Staubberge platt!  Noch %d", n)
                              : "Da kommt noch etwas ...",
             640, 8, 30, WHITE, 1);
    return true;
}
static void kraftEffekt(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    switch (e.art) {
        case EA::KugelDa: {
            const Kr k = Kr(int(e.wert));
            plus(FA::Ring, o, .07f, 3.4f, 34, kraftFarbe(k));
            ringsum(FA::Stern, o, 1.f, 12, .5f, 44, WHITE, .09f, .08f);
            if (w.kugel.alle) {
                if (std::any_of(w.ereignisse.begin(), w.ereignisse.end(),
                                [](auto& q) { return q.art == EA::Neustart; }))
                    break;  // „Noch einmal!“ steht schon da
                snprintf(banner, 64, "Riesenparade!");
                snprintf(banner2, 64, "Lauft in die leuchtende Kugel");
                bannerZeit = 200, bannerOben = false;
            } else
                melden(k == Kr::Riese  ? "Riesenkraft! Wer holt sie sich?"
                       : k == Kr::Zeit ? "Eine Zauberuhr! Wer holt sie sich?"
                                       : "Sternenglanz! Wer holt ihn sich?",
                       kraftFarbe(k), 170);
            break;
        }
        case EA::Kraft: {
            const Kr k = Kr(int(e.nach.x));
            const Color c = kraftFarbe(k);
            const bool leih = e.nach.z > 0;
            plus(FA::Funke, o, .8f, leih ? 3.f : 5.f, 20, c);
            plus(FA::Ring, o, .07f, leih ? 1.8f : 3.6f, 30, c);
            ringsum(FA::Stern, o, .8f, leih ? 6 : 14, .5f, 44, WHITE, .1f, .09f);
            if (!leih) wackel = std::max(wackel, .3f);
            if (w.parade.z != PZ::Aus) bannerZeit = std::min(bannerZeit, 8.f);
            worte.push_back({k == Kr::Riese  ? "RIESE!"
                             : k == Kr::Zeit ? "ZEITLUPE!"
                             : leih          ? "Auch Glanz!"
                                             : "STERNENGLANZ!",
                             o, 0, c});
            if (!leih && !kraftTipp[int(k)]) {
                kraftTipp[int(k)] = true;
                melden(k == Kr::Riese        ? "Stampfen mit A! Die Kleinen einfach überrennen"
                       : k == Kr::Zeit       ? "Alle Gegner sind ganz langsam. Jetzt alle zusammen!"
                       : w.spielerzahl() > 1 ? "Rennt in die Gegner! Freunde berühren gibt ihnen Glanz ab"
                                             : "Nichts tut dir weh. Renn einfach in die Gegner!",
                       c, 260);
            }
            break;
        }
        case EA::KraftAus:
            ringsum(FA::Staub, o, .5f, 8, .8f, 26, {255, 250, 232, 255}, .06f, .02f);
            break;
        case EA::Stampf:
            wackel = std::max(wackel, .5f);
            plus(FA::Ring, o, .07f, e.wert * 1.1f, 18, {255, 246, 200, 255});
            plus(FA::Ring, o, .3f, e.wert * .8f, 13, WHITE);
            ringsum(FA::Staub, o, .2f, 14, 1.1f, 26, {240, 222, 196, 255}, e.wert * .05f, .02f);
            break;
        case EA::Erdbeben: {
            static int letztes = -99;
            wackel = std::max(wackel, .95f);
            for (int i = 0; i < 3; i++)
                plus(FA::Ring, o, .07f, e.wert * (.5f + .25f * i), 24 + i * 8.f, {255, 226, 130, 255});
            ringsum(FA::Funke, o, .4f, 18, .8f, 26, {255, 206, 110, 255}, e.wert * .04f, .08f);
            if (w.takt - letztes > 40 || w.takt < letztes)
                worte.push_back({"Erdbeben!", o, 0, {255, 206, 110, 255}}), letztes = w.takt;
            break;
        }
        case EA::Platt: {
            plus(FA::Ring, o, .07f, 1.2f, 12, WHITE);
            ringsum(FA::Staub, o, .1f, 6, .5f, 18, {226, 206, 255, 255}, .08f, .005f);
            bool frei = worte.size() < 3;
            for (auto& t : worte) frei &= laenge(t.p - o) > 3 || t.zeit > 30;
            if (frei && zf() < .5f) worte.push_back({"Platt!", o, 0, RIESIG});
            break;
        }
        case EA::Fliegt: {
            const V2 r = norm(e.nach);
            plus(FA::Funke, o + r * .8f, .9f, 2.4f, 10, GLANZ);
            for (int i = 0; i < 6; i++)
                plus(FA::Stern, o + r * .8f, .8f, .55f, 40 + i * 3.f, WHITE,
                     {r.x * (.12f + .05f * i) + zf() * .06f - .03f, .05f + .02f * i,
                      r.z * (.12f + .05f * i) + zf() * .06f - .03f});
            break;
        }
        case EA::BergTreffer:
            ringsum(FA::Staub, o, .8f, 8, 1.1f, 28, {206, 176, 246, 255}, .1f, .04f);
            break;
        case EA::BergPlatt:
            wackel = std::max(wackel, .6f);
            plus(FA::Staub, o, .9f, 4.f, 40, {206, 176, 246, 255}, {0, .01f, 0}, zf() * 60);
            ringsum(FA::Staub, o, .4f, 14, 1.4f, 40, {224, 204, 255, 255}, .13f, .03f);
            ringsum(FA::Stern, o, .8f, 8, .5f, 40, WHITE, .1f, .1f);
            worte.push_back({"Platt!", o, 0, RIESIG});
            break;
        case EA::RieseDa:
            wackel = std::max(wackel, .9f);
            paradeLeiste_ = 1;
            snprintf(banner, 64, "Der Riesenknochling!");
            snprintf(banner2, 64,
                     w.spielerzahl() > 1 ? "Stampft alle zusammen auf ihn drauf" : "Stampf kräftig auf ihn drauf");
            bannerZeit = 170, bannerOben = true;
            plus(FA::Ring, o, .07f, 5.f, 40, {206, 176, 246, 255});
            ringsum(FA::Staub, o, .2f, 20, 1.3f, 44, {206, 176, 246, 255}, .12f, .02f);
            break;
        case EA::RiesePlumpst:
            wackel = std::max(wackel, e.wert > 0 ? 1.f : .7f);
            plus(FA::Ring, o, .07f, e.wert > 0 ? 7.f : 3.6f, 26, {255, 246, 200, 255});
            ringsum(FA::Staub, o, .2f, 16, 1.2f, 34, {240, 222, 196, 255}, .13f, .02f);
            worte.push_back({e.wert > 0 ? "Geschafft!" : "Plumps!", o, 0, {255, 238, 170, 255}});
            break;
        default:
            break;
    }
}
static void kraftSpur(const Welt& w) {  // Sterne hinter dem Sternenglanz, Staub unter Riesenfüßen
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        if (!p.aktiv || p.kraft == Kr::Keine) continue;
        if (p.kraft == Kr::Stern && w.takt % 3 == 0)
            plus(FA::Stern, p.pos + V2{zf() * .8f - .4f, zf() * .5f - .25f}, .3f + zf() * 1.2f, .42f, 30, WHITE,
                 {0, .02f, 0});
        if (p.kraft == Kr::Riese && p.laeuft && (w.takt + i * 5) % 15 == 0) {
            wackel = std::max(wackel, .16f);
            ringsum(FA::Staub, p.pos, .12f, 5, .7f, 20, {255, 250, 232, 255}, .05f, .01f);
        }
    }
}
