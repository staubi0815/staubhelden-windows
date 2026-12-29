// 8-4 „Das große Quaken": Quaksteine mit Froschchor und Schilftor, Zungenkröte, Blattsumo, Frau Unke. Regeln in src/sim/quaken.cpp. Nur für view.cpp
static const Color QKFARBE[2] = {{255, 206, 84, 255}, {112, 196, 255, 255}}, QKROST{255, 200, 150, 255};
static constexpr float QK_BLATT = .42f, QK_NEIGT = .1f;  // so hoch schwimmt das Riesenblatt, so steil steht es bei voller Neigung
static std::array<float, 8> qkAuf{};                        // je Quaktor: so weit ist das Schilf zur Seite gegangen
static std::array<std::array<float, 2>, 8> qkQuakt{};       // je Quaktor und Stein: so weit ist das Froschmaul offen
static std::array<int, 8> qkNein{};                         // so lange schütteln die Frösche noch den Kopf
static float qkSchlag = 0;                                  // Frau Unkes Stöckchen
// Neigt es sich, hebt sich die Mitte mit, sonst verschwände der Rand im Wasser
static float qkHub(V2 kipp) { return std::max(0.f, QK_NEIGT * BS_R * laenge(kipp) - .35f); }
static float qkHoch(const Welt& w, V2 p) {  // Oberfläche des Riesenblatts an dieser Stelle
    const int platz = spielPlatz(w, SA::Sumo);
    if (platz < 0) return 0;
    const V2 o = w.plan.kampf[size_t(platz)].f.mitte(), d = p - o;
    if (laenge(d) > BS_R + .4f) return 0;
    return QK_BLATT + .03f + (w.bsLaeuft() ? qkHub(w.sumo.kipp) - QK_NEIGT * punkt(d, w.sumo.kipp) : 0);
}
static void qkSchieflage(const Welt& w) {  // Kreise und Funken liegen auf dem Blatt, auch wenn es kippt
    if (!w.bsLaeuft()) return;
    const V2 o = w.feldMitte(), k = w.sumo.kipp * QK_NEIGT;
    const float m[16] = {1, -k.x, 0, 0, 0, 1, 0, 0, 0, -k.z, 1, 0, 0, QK_BLATT + .02f + qkHub(w.sumo.kipp) + punkt(k, o), 0, 1};
    rlMultMatrixf(m);
}
static void unkeLage(V2 p, float dreh, float gr, float T, float schlag) {
    stelle(T_QK_UNKE, p, 0, dreh + .06f * sinf(T * .07f), gr).form[1] = 1 + .02f * sinf(T * .13f);
    const V2 v = vorn(dreh), q{v.z, -v.x};
    stelle(T_QK_ARM, p + q * (.36f * gr), .92f * gr, dreh + .25f * sinf(T * .05f), gr, .75f * schlag);
}
// ---------- Quak-Echo ----------
static V2 qkFrosch(const ZweiPlan& q, int s) { return {q.ort.x - 3.f, q.griff[s].z + (s ? 1.7f : -1.9f)}; }
static V2 qkUnke(const ZweiPlan& q) { return {q.griff[0].x - 3.1f, q.griff[0].z - 1.2f}; }
static void qkEchoBild(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.quak.size() && k < w.plan.zwei.size() && k < qkAuf.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        const auto& e = w.quak[k];
        if (q.art != 5 || !imBlick(q.ort, 44)) continue;
        for (int s = 0; s < 2; s++) {
            const float an = std::min(1.f, float(e.hell[size_t(s)]) / 9), steht = z.wer[size_t(s)] >= 0 ? .05f : 0;
            stelle(T_QK_STEIN, q.griff[s], -.05f - steht, float(s) * 1.3f, 1);
            stelle(T_QK_TON, q.griff[s], -.04f - steht + .02f * an, s ? .5f : -.5f, 1 + .05f * an, 0, z.offen ? ColorLerp(QKFARBE[s], WHITE, .4f) : QKFARBE[s], .55f + .4f * an).form[3] = 0;
            if (an > .05f) leuchte(q.griff[s] + V2{0, .1f}, 3.2f, .9f * an);
            // Der Frosch zum Stein, in derselben Farbe
            const V2 o = qkFrosch(q, s);
            const float maul = qkQuakt[k][size_t(s)], schuettelt = qkNein[k] > 0 ? .35f * sinf(T * .5f) : 0;
            stelle(T_MO_STUMPF, o, -.05f, float(s) * 2.f, 1.15f);
            moFrosch(T_MO_FROSCH, o, .55f + .12f * maul + (z.offen ? .14f * fabsf(sinf(T * .1f + s)) : 0), (s ? -1.25f : -.75f) + schuettelt, 1.02f, maul, .15f + .15f * sinf(T * .08f + s) + .9f * maul, {QKFARBE[s], .42f + .25f * maul});
        }
        if (z.wurm && !z.offen)
            for (int s = 0; s < 2; s++)
                if (z.wer[size_t(s)] < 0) moFrosch(T_MO_FROSCH, q.griff[s], .1f + .25f * std::min(1.f, float(e.hell[size_t(s)]) / 12), PI / 2, .9f, std::min(1.f, float(e.hell[size_t(s)]) / 12), .3f);
        // Schilftor: Die Büschel gehen zur Seite und tauchen ab
        const V2 a{q.ort.x, q.ort.z};
        const float u = stGlatt(std::clamp(qkAuf[k], 0.f, 1.f));
        for (int n = 0; n < 8; n++) {
            const float seit = float(n) - 3.5f, da = std::clamp(u * 1.6f - .08f * fabsf(seit), 0.f, 1.f);
            if (da >= 1) continue;
            auto& l = stelle(T_QK_HALM, a + V2{.12f * float(n % 2 * 2 - 1), seit * (1 + .35f * da)}, -3.4f * da * da, float(n) * 1.9f, 1.08f, .03f * sinf(T * .03f + n), WHITE, 0);
            l.form[3] = .04f * sinf(T * .04f + n * 1.3f) + (qkNein[k] > 0 ? .08f * sinf(T * .6f + n) : 0) + (seit > 0 ? .5f : -.5f) * da * .3f;
        }
        if (u < .9f) stelle(T_QK_SCHILD, a + V2{-.55f, 0}, 1.75f - 3.6f * u * u, -PI / 2 + .55f, 1.15f, 0).form[3] = .05f * sinf(T * .05f);
        const V2 un = qkUnke(q);
        unkeLage(un, -.5f, 1.2f, T, qkSchlag), stelle(T_QK_PULT, un + V2{-.55f, .95f}, 0, -.5f + PI, 1);
    }
    if (w.plan.nummer == "8-4") {  // Am Ende steht der ganze Chor
        const V2 o = w.plan.ziel + V2{4.6f, -5.4f};
        if (!imBlick(o, 34)) return;
        for (int n = 0; n < 6; n++) {
            const float x = (float(n) - 2.5f) * 1.75f, quak = std::max(0.f, sinf(T * .06f - (n % 2) * PI));
            const V2 p = o + V2{x, .22f * x * x * .35f - .6f};
            stelle(T_MO_STUMPF, p, -.05f, float(n) * 1.7f, .95f);
            moFrosch(n == 3 ? T_MO_ALT : T_MO_FROSCH, p, .47f + .1f * quak, -x * .16f, .85f, n == 3 ? 0 : quak, .2f + .8f * quak, {QKFARBE[n % 2], n == 3 ? 0 : .35f});
        }
        unkeLage(o + V2{.2f, 3.1f}, PI + .3f, 1.25f, T, sinf(T * .06f)), stelle(T_QK_PULT, o + V2{.1f, 2.1f}, 0, .3f, 1.05f);
    }
}
// ---------- Zungenkröte ----------
static void qkZunge(V2 von, float y0, V2 nach, float y1, float u) {  // u: so weit ist sie draußen
    const V2 d = nach - von;
    const float l = laenge(d) * u;
    if (l < .1f) return;
    const V2 r = norm(d), spitze = von + r * l;
    const float ys = y0 + (y1 - y0) * u;
    stelle(T_MO_ZUNGE, von, y0, atan2f(r.x, r.z), 1, -atan2f(ys - y0, l)).form[2] = l;
    stelle(T_MO_ZSPITZE, spitze, ys, atan2f(r.x, r.z), 1.15f);
}
static void kroeteLage(V2 p, float y, float dreh, float gr, int auge, float backe, float maul, Toenung t, const float* form, float kipp, bool oma) {
    auto teil = [&](int was, float kippt = 0) {
        auto& l = stelle(was, p, y, dreh, gr, kipp + kippt, t.c, t.s);
        for (int k = 0; k < 4; k++) l.form[k] = form[k];
    };
    teil(T_QK_LEIB), teil(auge);
    if (maul > .05f) teil(T_QK_MAUL);
    if (oma) teil(T_QK_OMA);
    if (backe > .05f) {
        const V2 v = vorn(dreh), q{v.z, -v.x};
        for (float s : {-1.f, 1.f}) stelle(T_QK_BACKE, p + (q * (s * (.44f + .12f * backe)) + v * .4f) * gr, y + .42f * gr * form[1], dreh, gr * (.35f + .85f * backe), 0, t.c, t.s);
    }
}
static bool qkTierBild(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    if (g.art != Art::Kroete) return false;
    const float T = w.takt + i * 17, da = entsteht(g) ? std::min(1.f, .2f + g.t / 40.f) : 1;
    const float gr = .98f * da * (g.blitz > 0 ? 1 + .12f * sinf(g.blitz * .39f) : 1), dreh = atan2f(g.blick.x, g.blick.z);
    const bool oma = g.stapel == 3, sumo = w.bsLaeuft();
    const Toenung t = toenung(g);
    const float grund = sumo ? qkHoch(w, g.pos) / g.mal : 0;  // gegnerMal() vergrößert am Ende alles, auch die Höhe
    const V2 mund = g.pos + g.blick * .5f, spitze = g.pos + (g.nach - g.pos) * (1 / g.mal);
    if (kroeteRund(g)) {
        const float bald = g.zahl == 2 && g.dauer - g.t < 90 ? .05f * sinf(T * .8f) : 0;
        V2 p = g.pos;
        float y = grund, kipp = 0, d = dreh;
        if (g.zahl == 3) {  // rollt über den Bauch, die Mitte bleibt auf einer Höhe
            const V2 r = norm(g.nach - g.von);
            d = atan2f(r.x, r.z), kipp = float(g.t) * .3f;
            const float c = .86f * gr;
            y += c - c * cosf(kipp) + .12f * fabsf(sinf(g.t * .2f)), p = p - r * (c * sinf(kipp));
        }
        for (int was : {T_QK_RUND, T_QK_GROSS}) {
            auto& l = stelle(was, p, y, d, gr, kipp, t.c, t.s);
            if (g.zahl == 2) l.form[0] = l.form[2] = 1 + .04f * sinf(T * .15f) + bald, l.form[1] = 1 - .04f * sinf(T * .15f) + bald, l.form[3] = .07f * sinf(T * .11f);
        }
        if (g.zahl == 2 && g.t < 12) qkZunge(mund, .9f, spitze, .5f, 1 - float(g.t) / 12);
        return true;
    }
    float form[4] = {1, 1, 1, 0}, y = grund, kipp = 0, backe = 0, maul = 0;
    int auge = g.z == GZ::Betaeubt ? T_QK_WIRR : T_QK_WACH;
    if (oma) auge = g.zahl == 5 ? T_QK_BOESE : T_QK_ZU;
    if (g.zahl == 1 && g.z == GZ::Ansage) {  // bläht die Backen, beugt sich zurück
        const float u = std::min(1.f, float(g.t) / float(std::max(1, g.dauer)));
        backe = u * (1 + .08f * sinf(T * .7f)), kipp = -.18f * u, auge = T_QK_BOESE, form[0] = 1 + .06f * u;
    } else if (g.zahl == 5 && g.z == GZ::Ansage) {
        const float u = stGlatt(std::min(1.f, float(g.t) / float(std::max(1, g.dauer))));
        form[1] = 1 - .34f * u, form[0] = form[2] = 1 + .18f * u, auge = T_QK_BOESE, form[3] = .04f * sinf(T * .9f) * u;
    } else if (g.zahl == 6) {
        const float u = std::clamp(float(g.t - g.dauer) / 15, 0.f, 1.f);
        y += (oma ? .6f : .8f) * sinf(PI * u), form[2] = 1.2f, form[1] = .88f, kipp = -.3f + .6f * u, auge = T_QK_BOESE;
    } else if (g.zahl == 4 && g.z == GZ::Pause) {
        maul = 1, form[2] = 1.05f;
        if (g.t < 20) qkZunge(mund, .42f * gr, spitze, .55f, g.t < 4 ? .4f + .15f * float(g.t) : 1 - float(g.t - 4) / 16);
        else maul = g.t < 30 ? 1.f : 0;
    } else if (rennt(g) && !oma) {
        const float u = float((w.takt + i * 17) % 46) / 46, h = u < .5f ? sinf(PI * u * 2) : 0;
        y += .34f * h, form[1] = 1 + .12f * h - .06f * (u > .5f && u < .66f), form[2] = 1 + .1f * h;
    } else
        form[1] = 1 + .025f * sinf(T * .1f), backe = .12f + .1f * sinf(T * .1f);
    if (entsteht(g)) y -= .5f * (1 - da);
    kroeteLage(g.pos, y, dreh, gr, auge, backe, maul, t, form, kipp, oma);
    return true;
}
// ---------- Blattsumo ----------
static void qkRieseBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Sumo);
    if (platz < 0) return;
    const V2 o = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(o, 46)) return;
    const V2 k = w.bsLaeuft() ? w.sumo.kipp : V2{};
    const float T = w.takt;
    auto& l = stelle(T_QK_RIESE, o, QK_BLATT - .02f + .02f * sinf(T * .04f) + qkHub(k), 0, 1, atanf(QK_NEIGT * k.z));
    l.form[3] = -atanf(QK_NEIGT * k.x);
    for (int n = 0; n < 5; n++) {  // Zuschauer im Wasser ringsum
        const float a = -1.15f + .575f * float(n), froh = w.bsLaeuft() ? .12f * fabsf(sinf(T * .09f + n)) : 0;
        const V2 p = o + V2{sinf(a) * 11.f, -cosf(a) * 8.9f};
        moFrosch(T_MO_FROSCH, p, -.35f + froh, atan2f(o.x - p.x, o.z - p.z), .8f, froh > .09f ? 1.f : 0, .3f + .3f * sinf(T * .07f + n), {QKFARBE[n % 2], .3f});
    }
}
static void qkBild(const Welt& w) {
    if (!w.plan.moor) return;
    qkEchoBild(w), qkRieseBild(w);
}
static void qkBoden(const Welt& w) {
    if (!w.plan.moor) return;
    const float T = w.takt;
    for (size_t k = 0; k < w.quak.size() && k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        const auto& e = w.quak[k];
        if (q.art != 5 || z.offen || !imBlick(q.ort, 34)) continue;
        for (int s = 0; s < 2; s++) {
            const int wer = z.wer[size_t(s)];
            kreis(q.griff[s], .19f, 1.18f + (wer < 0 ? .08f * sinf(T * .12f) : 0), wer >= 0 ? SPF[wer] : QKFARBE[s], .13f, 0);
            if (e.hell[size_t(s)] > 0) kreis(q.griff[s], .2f, 1.3f + .5f * (1 - std::min(1.f, float(e.hell[size_t(s)]) / 20)), WHITE, .1f, .35f);
        }
    }
    for (auto& g : w.ge)
        if (g.lebt && g.art == Art::Kroete && g.zahl == 2 && g.z == GZ::Pause) kreis(g.pos, .06f, 1.25f + .08f * sinf(T * .2f), GOLDGELB, .14f, .15f);
    if (!w.bsLaeuft() || w.sumo.fertig || w.wellenPause > 0) return;
    const V2 o = w.feldMitte();
    if (laenge(w.sumo.kipp) > .12f) {  // hier geht es bergab
        const V2 r = norm(w.sumo.kipp), q{r.z, -r.x};
        const Color c = w.sumo.steil ? GOLDGELB : Color{255, 255, 255, 190};
        for (int k = 0; k < 3; k++) {
            const V2 m = o + r * (3.4f + 1.1f * float(k) + .5f * fmodf(T * .02f, 1.f));
            viereck(m + q * .7f, m + r * .45f, m + r * .7f, m + q * .7f + r * .25f, .06f, mitA(c, .7f)), viereck(m - q * .7f + r * .25f, m + r * .7f, m + r * .45f, m - q * .7f, .06f, mitA(c, .7f));
        }
    }
}
static void qkTakt(const Welt& w) {
    if (!w.plan.moor) return;
    if (w.takt < 3) qkAuf = {}, qkQuakt = {}, qkNein = {}, qkSchlag = 0;
    float schlag = 0;
    for (size_t k = 0; k < w.quak.size() && k < qkAuf.size() && k < w.plan.zwei.size(); k++) {
        if (w.plan.zwei[k].art != 5) continue;
        const auto& q = w.plan.zwei[k];
        qkAuf[k] = w.takt < 8 ? float(w.zwei[k].offen) : std::clamp(qkAuf[k] + (w.zwei[k].offen ? .014f : -.1f), 0.f, 1.f);
        qkNein[k] = std::max(0, qkNein[k] - 1);
        for (int s = 0; s < 2; s++) {
            const bool an = w.quak[k].hell[size_t(s)] > 4 && w.quak[k].z == EZ_VOR;
            qkQuakt[k][size_t(s)] = std::clamp(qkQuakt[k][size_t(s)] + (an ? .3f : -.12f), 0.f, 1.f);
            if (w.quak[k].hell[size_t(s)] > 0) schlag = s ? -1.f : 1.f;
            if (w.zwei[k].offen && w.takt % 70 == s * 35 && imBlick(q.ort, 22) && w.kampf < 0) plus(FA::Funke, qkFrosch(q, s), 2.4f, .4f, 34, QKFARBE[s], {0, .03f, 0});
        }
        if (qkAuf[k] > 0 && qkAuf[k] < .8f && w.takt % 2 == 0) plus(FA::Staub, q.ort + V2{(zf() - .5f), (zf() - .5f) * 8}, .2f, .6f, 26, MOGRUEN, {(zf() - .5f) * .05f, .05f, 0}, zf() * 360);
        if (w.zwei[k].wurm && !w.zwei[k].offen && w.takt % 5 == 0) plus(FA::Funke, q.griff[w.zwei[k].wer[0] >= 0 ? 1 : 0] + V2{.5f * sinf(w.takt * .1f), 0}, 1.7f, .45f, 20, {220, 255, 140, 255});
    }
    qkSchlag += (schlag - qkSchlag) * .25f;
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Kroete || !imBlick(g.pos, 26)) continue;
        if (g.zahl == 3 && w.takt % 2 == 0) plus(FA::Staub, g.pos, .3f, .7f, 24, QKROST, {(zf() - .5f) * .05f, .04f, 0}, zf() * 360);
        if (g.stapel == 3 && w.sumo.steil && w.takt % 4 == 0) plus(FA::Staub, g.pos - norm(w.sumo.kipp) * 1.2f + V2{(zf() - .5f) * 1.6f, 0}, .1f, .5f, 22, MOHELL, {0, .05f, 0}, zf() * 360);
    }
    if (w.plan.nummer == "8-4" && w.takt % 58 == 0 && imBlick(w.plan.ziel, 18)) {
        const int n = w.takt / 58 % 6;
        worte.push_back({n % 2 ? "Quaaak!" : "Quak!", w.plan.ziel + V2{4.6f + (float(n) - 2.5f) * 1.75f, -5.6f}, 0, QKFARBE[n % 2]});
    }
}
static void qkKamera(const Welt& w, V2& ziel, float& weit) {
    if (!w.plan.moor) return;
    if (w.bsLaeuft()) ziel = w.feldMitte() + V2{0, 1.1f}, weit = std::max(weit, 35.f);  // auch wer unten im Wasser liegt, bleibt über den Spielerfeldern
    else if (w.kampf < 0)
        for (size_t k = 0; k < w.quak.size() && k < w.plan.zwei.size(); k++) {  // beide Steine, beide Frösche und das Tor auf einen Blick
            const auto& q = w.plan.zwei[k];
            if (q.art != 5 || w.zwei[k].offen) continue;
            float nah = 99;
            for (auto& p : w.sp)
                if (p.aktiv) nah = std::min(nah, laenge(p.pos - (q.griff[0] + q.griff[1]) * .5f));
            const float u = 1 - stGlatt(std::clamp((nah - 4.5f) / 4, 0.f, 1.f));
            ziel = ziel + ((q.griff[0] + q.griff[1]) * .5f + V2{3.4f, .5f} - ziel) * u, weit = weit + (std::max(weit, 27.f) - weit) * u;
        }
}
// ---------- Zeichen und Tasten ----------
static void qkNoten(const Welt& w, const Quaktor& e) {  // die Folge als Punktreihe. Beim Vorquaken leuchtet nur der Ton, der gerade klingt
    const float x0 = 640 - float(e.lang - 1) * 26, y = 142;
    int jetzt = -1;
    if (e.z == EZ_VOR)
        for (int s = 0; s < 2; s++)
            if (e.hell[size_t(s)] > 0) jetzt = s;
    static const int JE[STUFEN] = {40, 36, 30, 26};
    const int m = e.z == EZ_VOR ? (e.t - 13) / JE[int(w.stufe)] : -1;
    const bool hilfe = e.fehler > 1 && w.stufe <= Stufe::Mittel;  // zweimal vertan: Die Farben bleiben stehen
    DrawRectangleRounded({x0 - 34, y - 28, float(e.lang - 1) * 52 + 68, 56}, .5f, 8, {40, 30, 62, 190});
    for (int n = 0; n < e.lang; n++) {
        const int s = e.folge[size_t(n)];
        const bool fertig = e.z == EZ_NACH && n < e.an, klingt = n == m && jetzt >= 0, dran = e.z == EZ_NACH && n == e.an;
        const float x = x0 + float(n) * 52, r = klingt ? 20.f : dran ? 16 + 2 * sinf(w.takt * .2f) : 16.f;
        DrawCircleV({x, y}, r + 3, {24, 18, 40, 255});
        DrawCircleV({x, y}, r, klingt || fertig || (hilfe && e.z != EZ_WARTET) ? (klingt || fertig ? QKFARBE[s] : ColorLerp(QKFARBE[s], {96, 84, 124, 255}, .45f)) : Color{96, 84, 124, 255});
        if (dran) DrawRing({x, y}, r + 3, r + 6, 0, 360, 24, WHITE);
    }
}
static void qkZeichen(const Welt& w) {
    if (!w.plan.moor || w.wahlZeit || w.gewonnen) return;
    const float T = w.takt;
    for (size_t k = 0; w.kampf < 0 && k < w.quak.size() && k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        const auto& e = w.quak[k];
        if (q.art != 5 || z.offen) continue;
        bool nah = false;
        for (auto& p : w.sp) nah |= p.aktiv && laenge(p.pos - (q.griff[0] + q.griff[1]) * .5f) < 7;
        if (!nah) continue;
        const int n = (z.wer[0] >= 0) + (z.wer[1] >= 0);
        const bool los = n == 2 || (n && z.wurm);
        viewText(!los              ? (n ? "Auf den anderen Stein muss auch jemand!" : "Auf jeden Stein einer!")
                 : e.z == EZ_VOR   ? "Hört gut zu …"
                 : e.z == EZ_NACH  ? "Jetzt quakt ihr nach!"
                 : e.z == EZ_PAUSE ? (qkNein[k] ? "Hihi! Hört noch mal zu" : "Sehr gut! Noch eine Strophe")
                                   : "Gleich geht es los …",
                 640, 68, 34, GOLDGELB, 1);
        if (los && e.lang) qkNoten(w, e), viewText(TextFormat("Strophe %d von 3", std::min(3, e.runde + 1)), 640, 176, 24, WHITE, 1);
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = w.sp[size_t(i)];
            if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
            const int s = z.wer[0] == i ? 0 : z.wer[1] == i ? 1 : -1;
            const Vector2 b = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
            const Vector2 o{std::clamp(b.x, 90.f, 1190.f), std::clamp(b.y - 20, 190.f, 560.f)};
            if (s < 0) continue;
            if (los && e.z == EZ_NACH) tastenRing(o, 0, viewArt[i] == 2, "wenn dein Stein dran ist", w.takt, false, 0);
            else if (!los) viewText("Hier fehlt noch einer!", o.x, o.y + 4 * sinf(T * .1f), 28, GOLDGELB, 1);
        }
    }
    if (w.kampf >= 0 && !w.bsLaeuft())
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = w.sp[size_t(i)];
            if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
            for (auto& g : w.ge)
                if (g.lebt && g.art == Art::Kroete && g.zahl == 2 && g.z == GZ::Pause && laenge(g.pos - p.pos) < 3.6f) {
                    const Vector2 b = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
                    viewText("Kugelrund! Hau sie weg!", std::clamp(b.x, 160.f, 1120.f), std::clamp(b.y - 20, 190.f, 560.f) + 4 * sinf(T * .2f), 28, GOLDGELB, 1);
                    break;
                }
        }
    if (!w.bsLaeuft() || w.wellenPause > 0 || (bannerZeit > 0 && bannerOben) || w.sumo.fertig) return;
    int da = 0;
    bool oma = false;
    for (auto& g : w.ge) da += g.lebt && g.art == Art::Kroete && g.stapel != 3, oma |= g.lebt && g.art == Art::Kroete && g.stapel == 3;
    viewText(TextFormat("Runde %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
    const int weg = std::max(0, w.sumo.da - da);
    viewText(oma ? "Oma Unk sitzt noch" : TextFormat("Kröten %d von %d", std::min(weg, w.sumo.soll), w.sumo.soll), 150, 48, 24, WHITE, 1);
    kuStand(std::clamp(float(weg) / float(std::max(1, w.sumo.soll)), 0.f, 1.f), QKROST, 150, 82, 200);
}
static bool qkZeile(const Welt& w) {
    if (w.spiel.art != SA::Sumo) return false;
    const auto& s = w.sumo;
    const bool viele = w.spielerzahl() > 1;
    viewText(s.fertig            ? "Platsch! Das Blatt gehört euch!"
             : w.wellenPause > 0 ? "Blattsumo"
             : w.spiel.runde == 1 ? (viele ? "Schubst die Kröten ins Wasser!" : "Schubs die Kröten ins Wasser!")
             : w.spiel.runde == 2 ? "Dicke Kröten: Bergab rutschen sie leichter!"
             : s.steil            ? "Ja! Oma Unk rutscht!"
             : viele              ? "Oma Unk ist zu schwer! Alle auf dieselbe Seite!"
                                  : "Oma Unk ist zu schwer! Stell dich an den Rand, dann kippt es!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool qkDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "unke") return unkeLage(p, dreh, 1.05f, zeit * 60, tut == "steht" ? .3f * sinf(zeit * 1.5f) : sinf(zeit * 4)), true;
    if (wer == "kroete" || wer == "omaunk") {
        const float f[4] = {1, 1 + .03f * sinf(zeit * 4), 1, 0};
        return kroeteLage(p, tut == "wippt" ? .1f * fabsf(sinf(zeit * 4)) : 0, dreh, wer == "omaunk" ? 1.7f : .95f, wer == "omaunk" ? T_QK_ZU : T_QK_WACH, .3f + .3f * sinf(zeit * 2), 0, {WHITE, 0}, f, 0, wer == "omaunk"), true;
    }
    return false;
}
static bool qkEreignis(const Welt& w, const Ereignis& e) {
    if (!w.plan.moor || w.plan.hoehle) return false;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto torNr = [&](V2 q) {
        size_t best = 0;
        for (size_t k = 0; k < w.plan.zwei.size() && k < qkNein.size(); k++)
            if (laenge(w.plan.zwei[k].ort - q) < laenge(w.plan.zwei[best].ort - q)) best = k;
        return best;
    };
    auto quak = [&](V2 q, int s, const char* t) { worte.push_back({t, q, 0, QKFARBE[s & 1]}), ringsum(FA::Funke, q, 1.2f, 7, .45f, 30, QKFARBE[s & 1], .06f, .07f); };
    switch (e.art) {
        case EA::ZweiOffen:
            if (e.nach.x < 4.5f || e.nach.x > 10.5f) return false;
            melden(w.plan.wolke ? "Das Tor geht auf!" : "Das Schilftor geht auf!", GOLDGELB, 130), ringsum(FA::Stern, o, 1.6f, 16, .5f, 46, WHITE, .1f, .09f), wackel = std::max(wackel, .15f);
            return true;
        case EA::EchoBeginnt: sagtEinmal("Achtung … und …", qkUnke(w.plan.zwei[torNr(o)]), WHITE); return true;
        case EA::EchoVor: quak(qkFrosch(w.plan.zwei[torNr(o)], i), i, i ? "Quaaak!" : "Quak!"); return true;
        case EA::EchoIhr: return true;
        case EA::EchoJa: quak(o, int(e.nach.x), int(e.nach.x) ? "Quaaak!" : "Quak!"), plus(FA::Ring, o, .22f, 2.2f, 20, QKFARBE[int(e.nach.x) & 1]); return true;
        case EA::EchoNein: qkNein[torNr(o)] = 62, plus(FA::Ring, o, .22f, 1.8f, 16, {255, 120, 110, 255}), ringsum(FA::Staub, o, .4f, 8, .5f, 24, {200, 170, 170, 255}, .06f, .04f); return true;
        case EA::EchoHoer: sagtEinmal("Pssst! Erst zuhören", o, WHITE); return true;
        case EA::EchoRunde: ringsum(FA::Stern, o + V2{-1, 0}, 1.6f, 12, .5f, 40, GOLDGELB, .1f, .08f); return true;
        case EA::EchoHilft: melden("Ein Frosch hilft euch!", MOGRUEN, 130), ringsum(FA::Funke, o, .8f, 10, .5f, 30, MOGRUEN, .07f, .07f); return true;
        case EA::KroeteBlaeht: sagtEinmal("Mmmmh …", o, QKROST); return true;
        case EA::KroeteZunge: plus(FA::Ring, e.nach, .5f, 1.f, 12, {255, 170, 190, 255}); return true;
        case EA::KroeteSchluckt: ringsum(FA::Stern, w.ge[size_t(std::clamp(int(e.wert), 0, MAX_GEGNER - 1))].pos, 1.4f, 10, .5f, 34, GOLDGELB, .09f, .08f), sagtEinmal("Happs! Upsi …", o, QKROST); return true;
        case EA::KroeteZieht: sagtEinmal("Schlabber!", o, {255, 170, 190, 255}), ringsum(FA::Staub, o, .8f, 8, .5f, 24, {255, 190, 206, 255}, .07f, .05f); return true;
        case EA::KroeteKegelt: sagtEinmal("Hui!", o, GOLDGELB), plus(FA::Ring, o, .3f, 2.6f, 20, GOLDGELB), wackel = std::max(wackel, .18f); return true;
        case EA::KroeteRuelpst: sagtEinmal("Rüüülps!", o, QKROST), ringsum(FA::Staub, o, .8f, 14, .9f, 36, QKROST, .09f, .05f); return true;
        case EA::BsRunde:
            if (e.wert > 1.5f) melden(e.wert < 2.5f ? "Zweite Runde: Jetzt kommen die Dicken!" : "Platz da, Oma Unk kommt!", GOLDGELB, 110);
            return true;
        case EA::BsKommt: plus(FA::Ring, o, .06f, 1.4f * std::max(1.f, e.wert * .8f), 22, MOWASSER), ringsum(FA::Funke, o, .3f, 8, .4f, 26, MOWASSER, .06f, .09f); return true;
        case EA::BsSchubst: ringsum(FA::Stern, o, .7f, 4, .35f, 18, WHITE, .07f, .04f); return true;
        case EA::BsDuckt: return true;
        case EA::BsHuepft: sagtEinmal("Bauchklatscher!", o, QKROST); return true;
        case EA::BsLandet: plus(FA::Ring, o, .06f, e.nach.x > 2.5f ? 3.4f : 1.8f, 20, MOHELL), wackel = std::max(wackel, e.nach.x > 2.5f ? .25f : .06f); return true;
        case EA::BsRums: ringsum(FA::Stern, o, .8f, 7, .45f, 24, e.nach.x > .5f ? GOLDGELB : WHITE, .09f, .06f), sagtEinmal(e.nach.x > .5f ? "Geblockt!" : "Uff!", o, SPF[i]); return true;
        case EA::BsKippt: sagtEinmal("Es kippt!", o, GOLDGELB); return true;
        case EA::BsRutscht: sagtEinmal("Huch! Ich rutsche!", o, QKROST); return true;
        case EA::BsPlatsch: {
            const bool oma = e.nach.x > 2.5f;
            for (int k = 0; k < (oma ? 3 : 1); k++) plus(FA::Ring, o, .06f, 2.f + 1.4f * float(k), 24 + 8 * k, MOWASSER);
            ringsum(FA::Funke, o, .3f, oma ? 26 : 12, oma ? .8f : .5f, 40, MOWASSER, .09f, oma ? .2f : .13f), sagtEinmal(oma ? "PLATSCH! Herrlich erfrischend!" : "Platsch!", o, MOHELL);
            if (oma) wackel = std::max(wackel, .4f);
            return true;
        }
        case EA::BsFertig:
            for (int k = -2; k < 3; k++) ringsum(FA::Stern, o + V2{k * 2.6f, 0}, 1.2f, 10, .6f, 50, k % 2 ? GOLDGELB : WHITE, .08f, .13f);
            melden("Das Blatt gehört euch!", GOLDGELB, 140);
            return true;
        default: return false;
    }
}
