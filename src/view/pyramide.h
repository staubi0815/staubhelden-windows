// 7-4 „Die Pyramide": Wickelmumie, Freundeswurf, Mumienkegeln und die Sphinx Mirabella. Regeln in src/sim/pyramide.cpp, kegeln.cpp und sphinx.cpp.
// Wird nur von view.cpp eingebunden, die Aufrufe laufen über wueste.h
static const Color BINDE{236, 218, 180, 255}, STEINSAND{238, 204, 146, 255}, MUMGRUEN{170, 240, 150, 255};
static const int PYZ[SX_ZEICHEN] = {T_PY_Z_SONNE, T_PY_Z_MOND, T_PY_Z_STERN, T_PY_Z_AUGE, T_PY_Z_WELLE};
static const Color PYZF[SX_ZEICHEN] = {{255, 214, 90, 255}, {206, 220, 255, 255}, {255, 140, 160, 255}, {140, 226, 140, 255}, {120, 180, 255, 255}};
static std::array<float, 64> pyOffen{};  // je Fläche: so weit ist ihr Steintor versunken
static float pyKopf = 0, pyMaul = 0;     // Mirabellas Kopf nickt, ihr Maul gähnt
static V2 vorn(float dreh) { return {sinf(dreh), cosf(dreh)}; }
// ---------- Wickelmumie ----------
// arm: 0 hängen, 1 nach vorn, 2 weit offen. Rechter und linker Arm können verschieden sein
static void mumieLage(int was, V2 p, float y, float dreh, float gr, float kipp, float quer, float armL, float armR, Toenung t = {WHITE, 0}, float breit = 1) {
    auto& l = stelle(was, p, y, dreh, gr, kipp, t.c, t.s);
    l.form[3] = quer;
    const V2 e = vorn(dreh), q{e.z, -e.x};
    const float h = 1.06f * gr;
    for (float v : {1.f, -1.f}) {
        const float a = v > 0 ? armR : armL, auf = std::clamp(a - 1, 0.f, 1.f), hoch = 1.25f * (1 - std::min(1.f, a)) - .35f * auf;
        const V2 o = p + q * (.48f * gr * breit * v) + e * (h * sinf(kipp) + .1f * gr);
        auto& m = stelle(T_PY_ARM, o - q * (h * sinf(quer) * .8f), y + h * cosf(kipp), dreh + v * 1.25f * auf, gr, kipp + hoch, t.c, t.s);
        m.form[3] = 0;
    }
}
static void bandLage(V2 von, float y, V2 nach, float yn, Color c, float s, float breit = 1) {  // Binde zwischen zwei Punkten, das eingerollte Ende liegt bei nach
    const V2 d = nach - von;
    const float l = std::max(.05f, laenge(d)), hoch = yn - y;
    auto& b = stelle(T_PY_BAND, von, y, atan2f(-d.x, -d.z), 1, atan2f(hoch, l), c, s);
    b.form[2] = std::hypot(l, hoch), b.form[0] = breit;
}
static void kleinLage(V2 p, float y, float dreh, float gr, float kipp, float quer, Toenung t = {WHITE, 0}) { stelle(T_PY_KLEIN, p, y, dreh, gr, kipp, t.c, t.s).form[3] = quer; }
static void mumieTier(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    const float dreh = atan2f(g.blick.x, g.blick.z), T = w.takt + i * 7, t = schritt[4 + i] * .9f + i;
    const auto ton = toenung(g);
    const float da = 1.12f * (entsteht(g) ? std::min(1.f, .25f + g.t / 45.f) : 1) * (g.blitz > 0 ? 1 + .1f * sinf(g.blitz * .39f) : 1);
    if (g.zahl == 5) {  // ausgewickelt, verlegen und schwindlig
        const float a = T * .16f;
        kleinLage(g.pos + V2{sinf(a), cosf(a)} * .12f, .06f * fabsf(sinf(T * .3f)), dreh + .5f * sinf(a), da * 1.05f, .1f * cosf(a), .2f * sinf(T * .22f), ton);
        return bandLage(g.pos - vorn(dreh) * .3f, .05f, g.pos - vorn(dreh + .8f) * 1.5f, .05f, BINDE, 0);
    }
    if (g.zahl == 4) {  // Kreisel: Die Binden fliegen in Schlangen davon
        const float a = T * .75f, l = 1.1f + .9f * std::min(1.f, g.t / 30.f), rest = 1 - .25f * std::min(1.f, float(g.t) / std::max(1, g.dauer));
        mumieLage(T_PY_MUMIE, g.pos, .06f, a, da * rest, .12f, .1f * sinf(T * .4f), 2, 2, ton);
        for (int k = 0; k < 3; k++) {
            const float b = a * 1.1f + k * 2.1f, h = .5f + .45f * k;
            bandLage(g.pos + vorn(b) * (.45f * da), h * da, g.pos + vorn(b + .7f) * (l + .2f * k), h * da + .2f * sinf(T * .3f + k), BINDE, .1f);
        }
        return;
    }
    const V2 e = vorn(dreh), hinten = g.pos - e * (.42f * da);
    int zieht = -1;
    for (int k = 0; k < 4; k++)
        if (const auto& p = w.sp[size_t(k)]; p.aktiv && p.z == SZ::Frei && p.zieht == i && p.stemmt > 0) zieht = k;
    const bool los = mumieZiehbar(g);
    const float blinkt = los ? .22f + .22f * sinf(T * .13f) : 0;
    float kipp = 0, quer = 0, y = 0, armL = 1, armR = 1;
    if (g.zahl == 3) {  // liegt auf dem Bauch und strampelt
        kipp = 1.38f, y = .42f * da, quer = 0, armL = 1.6f + .4f * sinf(T * .4f), armR = 1.6f - .4f * sinf(T * .4f);
        mumieLage(T_PY_MUMIE, g.pos - e * (.9f * da), y, dreh + .08f * sinf(T * .25f), da, kipp, quer, armL, armR, ton);
    } else {
        const bool lauf = rennt(g);
        quer = lauf ? .13f * sinf(t) : .03f * sinf(T * .05f), y = lauf ? .07f * fabsf(sinf(t)) : 0;
        armL = 1 - .1f * sinf(t), armR = 1 + .1f * sinf(t) - .1f;
        armL = std::min(armL, 1.f), armR = std::min(armR, 1.f);
        if (g.rad > 0) kipp = -.12f - .14f * g.rad, quer = .06f * sinf(T * .9f), armL = armR = 2;  // jemand zieht hinten!
        else if (g.z == GZ::Ansage && g.zahl == 2) {
            const float an = std::min(1.f, g.t / float(std::max(1, g.dauer)));
            const bool rennt = g.t > g.dauer;
            armL = armR = 1 + an, kipp = rennt ? .3f : -.14f * an, y = rennt ? .12f * fabsf(sinf(T * .5f)) : 0, quer = rennt ? .16f * sinf(T * .5f) : .05f * sinf(T * .6f) * an;
        } else if ((g.z == GZ::Ansage || g.z == GZ::Pause) && g.zahl == 1) {  // holt mit der Binde aus, dann fliegt sie
            const float an = g.z == GZ::Ansage ? std::min(1.f, g.t / float(std::max(1, g.dauer))) : 1, fliegt = g.z == GZ::Ansage ? std::clamp(float(g.t - g.dauer) / 5, 0.f, 1.f) : std::max(0.f, 1 - g.t / 16.f);
            armR = fliegt > 0 ? 1 : 1 - .9f * an, kipp = fliegt > 0 ? .16f : -.16f * an;
            const V2 hand = g.pos + e * (.7f * da) + V2{e.z, -e.x} * (.48f * da);
            if (fliegt > 0) bandLage(hand, 1.05f * da, hand + (g.nach - hand) * fliegt, 1.05f * da * (1 - fliegt) + .5f * fliegt, WHITE, .2f, 1.7f);
            else stelle(T_PY_BAND, g.pos - e * (.2f * da) + V2{e.z, -e.x} * (.6f * da), 1.5f * da, dreh + PI + T * .35f, .7f, -.4f, WHITE, .2f);  // lässt sie kreisen
        }
        mumieLage(T_PY_MUMIE, g.pos, y, dreh, da, kipp, quer, armL, armR, ton);
    }
    if (g.flach || entsteht(g)) return;
    if (zieht >= 0) {  // straff bis in die Hände
        const auto& p = w.sp[size_t(zieht)];
        return bandLage(hinten, .75f * da, p.pos + p.blick * .35f, .75f, GOLDGELB, .35f + .2f * sinf(T * .5f), 1.2f);
    }
    bandLage(hinten, .12f, mumieEnde(g), .03f, GOLDGELB, blinkt, 1.25f);
}
static void mumieBoden(const Welt& w, const Gegner& g) {  // Hier kann man ziehen
    if (!mumieZiehbar(g) || entsteht(g)) return;
    const float T = w.takt;
    kreis(mumieEnde(g), .05f, .55f + .06f * sinf(T * .14f), g.rad > 0 ? WHITE : GOLDGELB, .08f, .12f + .4f * g.rad);
}
// ---------- Steintore, Zierrat ----------
// Eine Fläche, die erst später aufgeht, ist an jedem Ende zu: überall dort, wo sie quer in eine andere übergeht
template <class F> static void pyTore(const Welt& w, F f) {
    const auto& B = w.plan.boden;
    for (size_t k = 0; k < B.size() && k < pyOffen.size(); k++) {
        const auto& a = B[k];
        if ((a.nachKampf <= 0 && !a.nachPlatten) || a.nachZwei >= 0 || pyOffen[k] >= 1 || a.drin(w.plan.ziel, 0)) continue;  // vor dem Ausgang liegt Mirabella
        for (size_t n = 0; n < B.size(); n++) {
            const auto& b = B[n];
            if (n == k || b.nachZwei >= 0) continue;
            const float x0 = std::max(a.a.x, b.a.x), x1 = std::min(a.b.x, b.b.x), z0 = std::max(a.a.z, b.a.z), z1 = std::min(a.b.z, b.b.z);
            if (x1 <= x0 || z1 <= z0) continue;
            const bool laengsX = a.b.x - a.a.x > a.b.z - a.a.z ? z0 <= a.a.z + .1f && z1 >= a.b.z - .1f && x1 - x0 < 4 : !(x0 <= a.a.x + .1f && x1 >= a.b.x - .1f && z1 - z0 < 4);
            if (laengsX) f(V2{b.b.x < a.b.x ? b.b.x + .3f : b.a.x - .3f, a.mitte().z}, PI / 2 * (b.b.x < a.b.x ? -1.f : 1.f), a.b.z - a.a.z, pyOffen[k]);
            else if (x0 <= a.a.x + .1f && x1 >= a.b.x - .1f) f(V2{a.mitte().x, b.b.z < a.b.z ? b.b.z + .3f : b.a.z - .3f}, 0.f, a.b.x - a.a.x, pyOffen[k]);
        }
    }
}
static void pyTor(V2 o, float dreh, float breit, float auf, float T) {
    const int n = std::max(1, int(breit / 4 + .5f));
    const float l = breit / float(n), y = -2.9f * auf * auf * (3 - 2 * auf), ruck = auf > 0 && auf < 1 ? .03f * sinf(T * 1.1f) : 0;
    for (int k = 0; k < n; k++) stelle(T_PY_TOR, o + V2{cosf(dreh), -sinf(dreh)} * ((float(k) - float(n - 1) / 2) * l + ruck), y, dreh, 1).form[0] = l / 4;
}
// ---------- Freundeswurf ----------
static const Flaeche* pyBruecke(const Welt& w, int k) {
    for (auto& f : w.plan.boden)
        if (f.nachZwei == k) return &f;
    return nullptr;
}
static void pyWurf(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.plan.zwei.size() && k < w.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (q.art != 2 || !imBlick(q.ort, 40)) continue;
        const bool braucht = !z.offen && z.traeger < 0;
        stelle(T_PY_HAND, q.griff[0], 0, PI / 2 - PI, 1, 0, GOLDGELB, braucht ? .14f + .14f * sinf(T * .1f) : 0);
        const V2 kurbel = q.griff[1] + V2{0, -1.35f};
        stelle(T_PY_KURBEL, kurbel, 0, 0, 1.1f);
        stelle(T_PY_RAD, kurbel, 1.36f, 0, 1.1f, 14 * z.auf + (z.wer[1] >= 0 && !z.offen ? .05f * sinf(T * .8f) : 0), GOLDGELB, z.offen ? 0 : .12f + .12f * sinf(T * .1f));
        if (const auto* f = pyBruecke(w, int(k)); f && z.auf > .01f) {  // rollt sich von drüben herüber aus
            const float lang = f->b.x - f->a.x - 3.6f, l = lang * stGlatt(z.auf);
            stelle(T_PY_BRUECKE, {q.ort.x + lang / 2 - l / 2, f->mitte().z}, .03f + (z.offen ? 0 : .02f * sinf(T * 1.3f)), 0, 1).form[0] = l / 4;
            lagen.back().form[2] = (f->b.z - f->a.z) / 6;
        }
    }
}
// ---------- Mumienkegeln ----------
static void keMumie(int was, V2 o, float dreh, float quer, float arm, float gr, float kipp, float heiss, bool dick) { mumieLage(was, o, 0, dreh, gr, kipp, quer, arm, arm, {{255, 120, 90, 255}, heiss}, dick ? 1.8f : 1); }
static void keBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Kegeln);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, 42)) return;
    const float T = w.takt;
    const auto& s = w.bahn;
    if (!w.keLaeuft()) {  // vorher schlafen sie im Stehen, nachher ist die Bahn leer gefegt
        for (int k = 0; k < 6 && w.kampfZahl <= platz; k++) {
            const int r = k < 1 ? 0 : k < 3 ? 1 : 2, n = k - r * (r + 1) / 2;
            keMumie(T_PY_MUMIE, m + V2{3 + 2.f * float(r), (float(n) - float(r) / 2) * 2.3f}, -PI / 2, .05f * sinf(T * .04f + k), 0, 1, 0, 0, false);
        }
        return;
    }
    for (auto& q : s.m) {
        if (q.z == KM_WEG) continue;
        const float ph = float(q.t) * .1f + q.heim.z;
        if (q.z == KM_DREHT) {
            const float u = float(q.t);
            if (u < 34) {  // Kreisel mit fliegender Binde
                keMumie(q.dick ? T_PY_DICKE : T_PY_MUMIE, q.pos, q.dreh, .16f * sinf(u * .5f), 2, 1 - .012f * u, .1f, 0, q.dick);
                bandLage(q.pos + vorn(q.dreh) * .5f, .9f, q.pos + vorn(q.dreh + .8f) * (.9f + .05f * u), .8f, BINDE, .1f, 1.4f);
            } else  // und schon ist er ausgewickelt und läuft kichernd davon
                kleinLage(q.pos + V2{(u - 34) * .1f, 0}, .22f * fabsf(sinf(u * .35f)), PI / 2, (q.dick ? 1.25f : 1) * std::min(1.f, (70 - u) / 8), .15f, .2f * sinf(u * .35f));
            continue;
        }
        if (q.z == KM_DRUECKT && q.wen >= 0) {  // drückt ganz fest
            keMumie(q.dick ? T_PY_DICKE : T_PY_MUMIE, q.pos, -PI / 2, .1f * sinf(T * .3f), 1, 1, .12f, 0, q.dick);
            continue;
        }
        const bool kommt = w.spiel.runde == 3 && s.t > 80 && !q.wackelt;
        const float wa = q.wackelt ? .3f * sinf(T * .45f) * std::min(1.f, float(q.wackelt) / 40) : (kommt ? .12f : .05f) * sinf(ph);
        keMumie(q.dick ? T_PY_DICKE : T_PY_MUMIE, q.pos, -PI / 2, wa, kommt ? 1.7f : w.spiel.runde == 2 ? 1 : .3f, 1, 0, q.wackelt ? .2f + .15f * sinf(T * .4f) : 0, q.dick);
    }
    const float r = w.keKugelR();
    for (auto& k : s.k)
        if (k.lebt) stelle(T_PY_KUGEL, k.pos, r, atan2f(k.v.x, k.v.z), r, fmodf(k.rollt, 2 * PI));
    for (int i = 0; i < 4; i++) {  // die nächste Kugel liegt schon bereit
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.z == SZ::Blase || s.fertig || p.fest > 0) continue;
        const float laed = std::min(1.f, float(s.laed[size_t(i)]) / 50), da = std::min(1.f, 1 - float(s.ruht[size_t(i)]) / 20);
        if (da > 0) stelle(T_PY_KUGEL, p.pos + p.blick * (.75f - .35f * laed) + V2{0, .1f}, r + .15f * laed, atan2f(p.blick.x, p.blick.z), r * da, -1.6f * laed);
    }
}
static void keBoden(const Welt& w) {
    if (!w.keLaeuft()) return;
    const auto& s = w.bahn;
    const V2 m = w.feldMitte();
    const float T = w.takt, x = m.x + KE_LINIE + .25f, h = KE_QUER / 2;
    viereck({x - .1f, m.z - h}, {x - .1f, m.z + h}, {x + .1f, m.z + h}, {x + .1f, m.z - h}, .05f, mitA(GOLDGELB, .85f));
    for (int k = 0; k < 7; k++) {  // Pfeile auf der Bahn wie beim echten Kegeln
        const float z = m.z + (float(k) - 3) * 1.9f, a = m.x - 3.4f - .5f * fabsf(float(k) - 3);
        viereck({a, z - .22f}, {a, z + .22f}, {a + .75f, z + .02f}, {a + .75f, z - .02f}, .05f, mitA({120, 200, 200, 255}, .5f));
    }
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || !s.laed[size_t(i)] || p.computer) continue;
        const float voll = std::min(1.f, float(s.laed[size_t(i)]) / 50), l = 4 + 7 * voll;
        V2 d = p.blick;
        if (d.x < .8f) d = norm(V2{.8f, std::clamp(d.z, -.45f, .45f)});
        const V2 q{-d.z * .16f, d.x * .16f}, a = p.pos + d * 1.4f, b = p.pos + d * l;
        viereck(a - q, a + q, b + q, b - q, .055f, mitA(SPF[i], .7f));
        viereck(b - q * 3, b + q * 3, b + d * .9f + q * .1f, b + d * .9f - q * .1f, .056f, mitA(SPF[i], .9f));
        if (voll >= 1) kreis(p.pos, .055f, .9f + .08f * sinf(T * .4f), WHITE, .1f, .2f);
    }
    for (auto& q : s.m)
        if (q.z == KM_STEHT && q.wackelt) kreis(q.pos, .05f, 1.35f + .1f * sinf(T * .4f), GOLDGELB, .12f, .25f);  // jetzt noch eine!
}
// ---------- Mirabella ----------
static float pyAufgang(const Welt& w) { return w.spiel.runde == 1 && w.sphinx.phase == SX_KOMMT ? stGlatt(float(w.sphinx.t) / 52) : 1; }  // die Säulen kommen aus dem Boden
// auge: 0 zu, 1 schläfrig, 2 hellwach. gaehnt 0 bis 1
static void sphinxLage(V2 p, float y, float dreh, float gr, int auge, float gaehnt, float nickt, float schief) {
    stelle(T_PY_SPHINX, p, y, dreh, gr);
    const V2 k = p + vorn(dreh) * (-.15f * gr);
    const float h = y + 2.95f * gr;
    auto teil = [&](int was) { stelle(was, k, h, dreh, gr, nickt - .22f * gaehnt).form[3] = schief; };
    teil(T_PY_KOPF), teil(gaehnt > .3f || !auge ? T_PY_SX_ZU : auge > 1 ? T_PY_SX_WACH : T_PY_SX_AUF), teil(gaehnt > .3f ? T_PY_SX_GAEHNT : T_PY_SX_MUND);
}
static bool sxGaehnt(const Welt& w) { return w.sxLaeuft() && w.sphinx.phase == SX_RAET && !w.sphinx.fertig && w.sphinx.wer >= 0 && w.sphinx.offen <= 0; }
static V2 sxLiegt(const Welt& w, int platz) { return {w.plan.kampf[size_t(platz)].f.mitte().x, w.plan.kampf[size_t(platz)].f.a.z - 1.1f}; }
static void sxZeichen(int z, V2 o, float y, float dreh, float gr, float kipp, float hell = 0) { stelle(PYZ[z], o, y, dreh, gr, kipp, WHITE, hell); }
static void sxBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Sphinx);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    const V2 m = f.mitte(), da = sxLiegt(w, platz);
    if (!imBlick(m, 46)) return;
    const float T = w.takt;
    const auto& s = w.sphinx;
    const bool an = w.sxLaeuft() && !s.ist.empty(), vorbei = w.kampfZahl > platz;
    // Am Ende springt sie auf und macht den Weg frei
    const float sprung = vorbei ? 1 : an && s.fertig ? stGlatt((float(s.fertig) - 90) / 60) : 0;
    const V2 dort{m.x + 9.6f, f.a.z + 1.2f};
    const int weg = w.kampfZahl;
    int auge = an ? s.phase == SX_ANTWORT || s.fertig ? 2 : 1 : vorbei ? 2 : weg < 2 ? 0 : weg < 4 ? (w.takt / 170 % 3 ? 0 : 1) : 1;
    const bool froh = vorbei || (an && (s.fertig || (s.phase == SX_ANTWORT && s.t > 40 && s.richtig == int(s.ist.size()))));
    sphinxLage(da + (dort - da) * sprung, 3.2f * sinf(PI * std::clamp(sprung, 0.f, 1.f)) + (froh ? .12f * fabsf(sinf(T * .12f)) : .03f * sinf(T * .03f)), -.42f * sprung, 1, auge, pyMaul, pyKopf, an && s.phase == SX_ANTWORT && s.t < 45 ? .16f * sinf(T * .09f) : .02f * sinf(T * .025f));
    if (vorbei || sprung > 0) stelle(T_PY_TREPPE, w.plan.ziel + V2{0, -.6f}, 0, 0, 1);
    if (!an) return;
    const float hoch = pyAufgang(w), weich = s.fertig ? 1 - stGlatt(float(s.fertig - 40) / 40) : hoch;
    stelle(T_ST_SONNE, w.sxPlatte(), s.wer >= 0 ? -.09f : 0, 0, .95f, 0, {255, 246, 170, 255}, s.wer >= 0 ? .5f + .1f * sinf(T * .15f) : .12f + .12f * sinf(T * .1f));
    const int n = int(s.soll.size());
    if (const float u = stGlatt(float(s.offen) / 30); u > .02f && !s.fertig) {  // die Tafel fährt aus dem Boden
        constexpr float G = 1.5f;  // schwebt über dem Kopf von dem, der schaut, sonst verdeckt er sie
        const V2 o = w.sxPlatte() + V2{0, -2.7f};
        const float y = 1.15f * u - 3.4f * (1 - u) + .06f * sinf(T * .05f), kipp = -.42f;
        stelle(T_PY_TAFEL, o, y, 0, G, kipp);
        for (int k = 0; k < n; k++) sxZeichen(s.soll[size_t(k)], o + V2{(float(k) - float(n - 1) / 2) * 1.08f, .16f * cosf(kipp) + .88f * sinf(kipp)} * G, y + (.88f * cosf(kipp) - .16f * sinf(kipp)) * G, 0, .98f * G, kipp, .12f);
    }
    for (int k = 0; k < n; k++) {
        const V2 o = w.sxSaeule(k);
        const float y = -2.8f * (1 - weich), ruck = float(s.ruck[size_t(k)]) / 20;
        if (weich <= 0) continue;
        const bool stimmt = s.phase == SX_ANTWORT && s.t > 40 && s.richtig == n;
        stelle(T_PY_SAEULE, o, y, 0, 1), stelle(T_PY_TROMMEL, o, y + .08f * sinf(PI * ruck), ruck * .4f * PI, 1, 0, GOLDGELB, stimmt ? .3f + .2f * sinf(T * .3f) : 0);
        for (int z = 0; z < SX_ZEICHEN; z++) {
            const float a = (float(z - s.ist[size_t(k)]) + ruck) * .4f * PI;
            if (cosf(a) < -.2f) continue;
            sxZeichen(z, o + vorn(a) * .8f, y + 1.58f + .08f * sinf(PI * ruck), a, .98f, -.09f, stimmt ? .35f : 0);
        }
    }
    for (auto& d : s.dieb) {
        if (!d.lebt) continue;
        const bool dreht = d.dreht > 0;
        kleinLage(d.pos, d.weg ? .5f * fabsf(sinf(d.weg * .25f)) : dreht ? .05f * fabsf(sinf(T * .4f)) : .12f * fabsf(sinf(T * .3f)), d.weg ? T * .5f : PI, .85f, dreht ? .2f : .1f, dreht ? .14f * sinf(T * .6f) : .16f * sinf(T * .3f));
    }
}
static void sxBoden(const Welt& w) {
    if (!w.sxLaeuft() || w.sphinx.fertig) return;
    const auto& s = w.sphinx;
    const float T = w.takt;
    kreis(w.sxPlatte(), .055f, 1.42f + (s.wer < 0 ? .08f * sinf(T * .12f) : 0), s.wer >= 0 ? SPF[s.wer] : GOLDGELB, .12f, s.wer >= 0 ? .3f : .12f);
    for (int i = 0; i < 4; i++)
        if (const auto& p = w.sp[size_t(i)]; p.aktiv && p.z != SZ::Blase && s.phase == SX_RAET)
            if (const int k = w.sxBei(p.pos); k >= 0) kreis(w.sxSaeule(k), .055f, 1.25f, SPF[i], .1f, .2f);
    for (auto& d : s.dieb)
        if (d.lebt && !d.weg) kreis(d.pos, .055f, .75f + .06f * sinf(T * .3f), ROT, .09f, .15f + .4f * std::min(1.f, float(d.dreht) / 95));
}
// ---------- Zeichen und Tasten ----------
static void rkTasten(const Welt& w);  // rassel.h
static void pyTasten(const Welt& w) {
    const float T = w.takt;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
        const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 20, 190.f, 560.f)};
        const bool quer = viewArt[i] == 2;
        if (w.wurfGetragen(i) >= 0) {
            tastenRing(o, 0, quer, "abspringen", w.takt, false, 2);
            continue;
        }
        if (w.sxLaeuft()) {
            const auto& s = w.sphinx;
            if (s.phase != SX_RAET || s.fertig || w.wellenPause > 0) continue;
            if (const int k = w.sxBei(p.pos); k >= 0) {
                bool schon = false;  // stehen zwei an derselben Säule, reicht ein Ring
                for (int j = 0; j < i; j++) schon |= w.sp[size_t(j)].aktiv && !w.sp[size_t(j)].computer && viewArt[j] == viewArt[i] && w.sxBei(w.sp[size_t(j)].pos) == k;
                if (!schon) tastenRing({o.x + (quer && viewArt[0] == 1 ? 76.f : 0.f), o.y}, 0, quer, "drehen", w.takt, false, 0);
            }
            else if (s.wer == i) tastenRing(o, 0, quer, "Stimmt es?", w.takt, false, 0);
            continue;
        }
        if (w.keLaeuft() && w.bahn.ruht[size_t(i)] && !w.bahn.fertig && !w.bahn.pause) {  // gleich ist die neue Kugel da
            const Vector2 u = bildOrt({p.pos.x, -.2f, p.pos.z}, kam);
            kuStand(1 - float(w.bahn.ruht[size_t(i)]) / 105, WHITE, u.x, u.y + 12, 64);
        }
        if (w.kampf >= 0) {
            if (w.spiel.art != SA::Keins) continue;
            for (auto& g : w.ge)
                if (mumieZiehbar(g) && g.z != GZ::Entsteht && laenge(mumieEnde(g) - p.pos) < 1.45f) {
                    tastenRing(o, g.rad, quer, "ziehen!", w.takt, false, 0);
                    break;
                }
            continue;
        }
        for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++) {
            const auto& z = w.zwei[k];
            const auto& q = w.plan.zwei[k];
            if (q.art != 2 || z.offen) continue;
            if (z.traeger == i) tastenRing(o, 0, quer, "loslassen!", w.takt, false, 0);
            else if (laenge(p.pos - q.griff[1]) < 1.6f) tastenRing(o, z.auf, quer, "kurbeln!", w.takt, false, 0);
            else if (laenge(p.pos - q.griff[0]) < 1.6f && z.traeger < 0) {
                if (w.wurfFreund(int(k), i) >= 0) tastenRing(o, 0, quer, "hochheben!", w.takt, false, 0);
                else viewText("Hol einen Freund her!", o.x, o.y + 4 * sinf(T * .1f), 28, GOLDGELB, 1);
            }
        }
    }
}
static void pyZeichen(const Welt& w) {
    if (!w.plan.pyramide || w.wahlZeit || w.gewonnen) return;
    pyTasten(w), rkTasten(w);
    if (w.wellenPause > 0 || (bannerZeit > 0 && bannerOben)) return;
    if (w.keLaeuft() && !w.bahn.fertig) {
        viewText(TextFormat("Runde %d von 3", w.spiel.runde), 150, 18, 26, GOLDGELB, 1);
        viewText(TextFormat(w.keSteht() == 1 ? "Noch %d Mumie" : "Noch %d Mumien", w.keSteht()), 150, 48, 24, WHITE, 1);
    }
    if (w.sxLaeuft() && !w.sphinx.fertig) {
        const auto& s = w.sphinx;
        viewText(TextFormat("Rätsel %d von 3", w.spiel.runde), 150, 18, 26, GOLDGELB, 1);
        if (s.versuch) viewText(TextFormat("Zuletzt richtig: %d von %d", s.richtig, int(s.ist.size())), 150, 48, 22, WHITE, 1);
        if (s.phase == SX_ANTWORT && s.t > 40) {  // sie sagt nie „falsch"
            const V2 o = sxLiegt(w, spielPlatz(w, SA::Sphinx));
            const Vector2 b = bildOrt({o.x, 4.6f, o.z}, kam);
            const bool alle = s.richtig == int(s.ist.size());
            viewText(alle ? "Ja! Das war es!" : TextFormat(s.richtig == 1 ? "Hm … %d von %d stimmt" : "Hm … %d von %d stimmen", s.richtig, int(s.ist.size())), b.x, std::max(70.f, b.y - 30), 40, alle ? MUMGRUEN : GOLDGELB, 1);
        }
    }
}
static bool pyZeile(const Welt& w) {
    const bool viele = w.spielerzahl() > 1;
    if (w.spiel.art == SA::Kegeln) {
        const auto& s = w.bahn;
        const bool wackelt = std::any_of(s.m.begin(), s.m.end(), [](auto& q) { return q.z == KM_STEHT && q.wackelt; });
        viewText(s.fertig                  ? "Alle Neune! Und noch ein paar mehr"
                 : w.wellenPause > 0       ? "Mumienkegeln"
                 : s.pause                 ? "Stark gekegelt!"
                 : wackelt                 ? "Sie wackelt! Schnell noch eine Kugel!"
                 : w.spiel.runde == 1      ? "A halten, zielen, loslassen!"
                 : w.spiel.runde == 2      ? (viele ? "Sie rutschen! Zielt ein Stück voraus" : "Sie rutschen! Ziel ein Stück voraus")
                 : viele                   ? "Sie wollen kuscheln! Lasst sie nicht über die Linie"
                                           : "Sie wollen kuscheln! Lass sie nicht über die Linie",
                 640, 8, 30, WHITE, 1);
        return true;
    }
    if (w.spiel.art != SA::Sphinx) return false;
    const auto& s = w.sphinx;
    const bool dieb = std::any_of(s.dieb.begin(), s.dieb.end(), [](auto& d) { return d.lebt && !d.weg; });
    viewText(s.fertig              ? "Mirabella erinnert sich!"
             : w.wellenPause > 0   ? "Das Gedächtnis der Sphinx"
             : s.phase != SX_RAET  ? "Mirabella denkt nach …"
             : dieb                ? (viele ? "Eine kleine Mumie verdreht die Säulen! Verscheucht sie mit A" : "Eine kleine Mumie verdreht die Säulen! Verscheuch sie mit A")
             : sxGaehnt(w)         ? (viele ? "Sie muss gähnen. Merkt euch die Zeichen!" : "Sie muss gähnen. Merk dir die Zeichen!")
             : s.wer < 0           ? (viele ? "Einer stellt sich auf die Sonne, dann zeigt sie ihre Tafel" : "Stell dich auf die Sonne, dann zeigt sie ihre Tafel")
             : viele               ? "Die anderen drehen die Säulen so, wie es auf der Tafel steht"
                                   : "Dreh die Säulen so, wie es auf der Tafel steht",
             640, 8, 30, WHITE, 1);
    return true;
}
// ---------- Anschlüsse ----------
#include "rassel.h"
static void pyBild(const Welt& w) {
    const float T = w.takt;
    pyTore(w, [&](V2 o, float dreh, float breit, float auf) {
        if (imBlick(o, 40)) pyTor(o, dreh, breit, auf, T);
    });
    for (auto& z : bZier)
        if (imBlick(z.pos, 36)) {
            if (z.art < SX_ZEICHEN) sxZeichen(z.art, z.pos, z.y, 0, 1.25f, 0);
            else stelle(z.art == SX_ZEICHEN ? T_PY_SARG : T_PY_KATZE, z.pos, 0, z.dreh, z.art == SX_ZEICHEN ? 1.2f : 1);
        }
    pyWurf(w), keBild(w), sxBild(w), kgBild(w), rkWartet(w), rkKinderBild(w);
}
static void pyBoden(const Welt& w) {
    for (auto& g : w.ge)
        if (g.lebt && g.art == Art::Mumie && imBlick(g.pos, 34)) mumieBoden(w, g);
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++)
        if (const auto& q = w.plan.zwei[k]; q.art == 2 && !w.zwei[k].offen && imBlick(q.ort, 34)) {
            const auto& z = w.zwei[k];
            const float T = w.takt;
            kreis(q.griff[0], .1f, 1.45f + .06f * sinf(T * .12f), z.traeger >= 0 ? SPF[z.traeger] : GOLDGELB, .1f, z.traeger >= 0 ? .3f : .06f);
            kreis(q.griff[1], .06f, .9f + .06f * sinf(T * .12f), z.wer[1] >= 0 ? SPF[z.wer[1]] : GOLDGELB, .12f, z.wer[1] >= 0 ? .4f : .12f);
            if (z.traeger >= 0) kreis(q.ort * 2.f - q.griff[0], .06f, .8f + .08f * sinf(T * .3f), SPF[z.last], .12f, .3f);  // hier landet er
        }
    keBoden(w), sxBoden(w), rkBoden(w);
}
static void pyTakt(const Welt& w) {
    rkTaktBild(w);
    for (size_t k = 0; k < w.plan.boden.size() && k < pyOffen.size(); k++) {
        const bool auf = w.flaecheOffen(w.plan.boden[k]);
        pyOffen[k] = w.takt < 8 ? float(auf) : std::clamp(pyOffen[k] + (auf ? .011f : -.05f), 0.f, 1.f);
    }
    pyTore(w, [&](V2 o, float dreh, float breit, float auf) {
        if (auf > 0 && w.takt % 2 == 0 && imBlick(o, 30)) plus(FA::Staub, o + V2{cosf(dreh), -sinf(dreh)} * ((zf() - .5f) * breit), .15f, .6f, 34, STEINSAND, {(zf() - .5f) * .05f, .03f + .03f * zf(), .02f}, zf() * 360);
    });
    const bool nickt = w.sxLaeuft() && w.sphinx.phase == SX_ANTWORT;
    pyKopf += ((nickt ? .14f * sinf(w.takt * .14f) : w.kampfZahl < 2 ? .16f : .03f) - pyKopf) * .12f, pyMaul += ((sxGaehnt(w) ? 1.f : 0.f) - pyMaul) * .1f;
    if (const int platz = spielPlatz(w, SA::Sphinx); platz >= 0 && w.kampfZahl < 2 && w.takt % 90 == 0)
        if (const V2 o = sxLiegt(w, platz); imBlick(o, 26)) worte.push_back({"Zzz…", o + V2{1.6f, .4f}, 0, {190, 220, 255, 255}});
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Mumie || !imBlick(g.pos, 28)) continue;
        if (g.zahl == 4 && w.takt % 2 == 0) {
            const float a = w.takt * .8f;
            plus(FA::Staub, g.pos + vorn(a) * 1.1f, .3f + zf(), .4f, 24, BINDE, {sinf(a) * .05f, .02f, cosf(a) * .05f}, zf() * 360);
        }
        if (g.zahl == 2 && g.z == GZ::Ansage && g.t > g.dauer && w.takt % 4 == 0) plus(FA::Staub, g.pos - g.blick * .5f, .1f, .5f, 26, STEINSAND, {0, .02f, 0}, zf() * 360);
    }
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++)
        if (const auto& z = w.zwei[k]; w.plan.zwei[k].art == 2 && z.wurm && !z.offen && w.takt % 4 == 0) plus(FA::Funke, w.plan.zwei[k].griff[1] + V2{.5f * sinf(w.takt * .1f), -1.2f}, 1.4f + .3f * cosf(w.takt * .13f), .55f, 20, {220, 255, 140, 255});
    if (w.keLaeuft()) {
        for (auto& k : w.bahn.k)
            if (k.lebt && k.t % 3 == 0) plus(FA::Staub, k.pos - norm(k.v) * .5f, .1f, .4f, 22, STEINSAND, {0, .015f, 0}, zf() * 360);
        for (auto& q : w.bahn.m)
            if (q.z == KM_DRUECKT && w.takt % 16 == 0) worte.push_back({"Drück!", q.pos + V2{0, -.4f}, 0, {255, 170, 190, 255}});
    }
}
static void pyKamera(const Welt& w, V2& ziel, float& weit, float& steil) {
    if (w.kampf < 0) return;
    if (w.spiel.art == SA::Kegeln) ziel = w.feldMitte() + V2{0, -.2f}, weit = 38, steil = .35f;
    if (w.spiel.art == SA::Sphinx) {
        float tief = 0;  // steht jemand ganz vorn, geht der Blick mit
        for (auto& p : w.sp)
            if (p.aktiv) tief = std::max(tief, p.pos.z - w.feldMitte().z - 5.5f);
        ziel = w.feldMitte() + V2{0, -1.1f + .95f * std::min(tief, 4.5f)}, weit = 41, steil = 0;
    }
}
static const char* pyPose(const Welt& w, int i) {
    if (w.wurfGetragen(i) >= 0) return "Sit_Floor_Idle";
    if (!w.hopser.fliegt.empty() && w.hopser.fliegt[size_t(i)] && !w.zwei.empty()) return "Cheer";
    if (w.keLaeuft() && (w.bahn.fertig || w.sp[size_t(i)].fest > 0)) return "Cheer";
    return w.sxLaeuft() && (w.sphinx.fertig || (w.sphinx.phase == SX_ANTWORT && w.sphinx.t > 45 && w.sphinx.richtig == int(w.sphinx.ist.size()))) ? "Cheer" : nullptr;
}
static bool pyDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    const bool froh = tut == "jubelt";
    if (wer == "sphinx") return sphinxLage(p, froh ? .15f * fabsf(sinf(zeit * 5)) : 0, dreh, .62f, tut == "schlaeft" ? 0 : froh ? 2 : 1, 0, .04f * sinf(zeit * 1.5f), .03f * sinf(zeit)), true;
    if (wer == "mumie") return mumieLage(T_PY_MUMIE, p, 0, dreh, 1.1f, 0, .06f * sinf(zeit * 2), 1, 1), true;
    if (wer == "mumieklein") return kleinLage(p, froh ? .2f * fabsf(sinf(zeit * 6)) : 0, dreh, 1.1f, 0, .05f * sinf(zeit * 3)), true;
    return rkDorf(wer, tut, p, dreh, zeit);
}
static bool pyEreignis(const Welt& w, const Ereignis& e) {
    if (rkEreignis(w, e)) return true;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    switch (e.art) {
        case EA::MumieHolt: sagtEinmal("Komm her!", o, BINDE); return true;
        case EA::MumieBand: ringsum(FA::Staub, o, .8f, 6, .4f, 20, BINDE, .06f, .03f); return true;
        case EA::MumieArme: sagtEinmal("Uuuuh, drücken!", o, {255, 180, 170, 255}); return true;
        case EA::MumieRennt: ringsum(FA::Staub, o, .1f, 8, .6f, 26, STEINSAND, .06f, .04f); return true;
        case EA::MumieStolpert: ringsum(FA::Staub, o, .2f, 12, .7f, 30, STEINSAND, .09f, .05f), sagtEinmal("Plumps!", o, GOLDGELB), wackel = std::max(wackel, .1f); return true;
        case EA::MumieZieht: plus(FA::Ring, o, .4f, 1.2f, 14, GOLDGELB), sagtEinmal("Zieh!", o, SPF[i]); return true;
        case EA::MumieDreht:
            ringsum(FA::Staub, o, .8f, 16, .7f, 34, BINDE, .12f, .06f), plus(FA::Ring, o, .1f, 3, 20, GOLDGELB), sagtEinmal("Huiiiii!", o, GOLDGELB), wackel = std::max(wackel, .2f);
            return true;
        case EA::MumieFrei: ringsum(FA::Staub, o, .8f, 14, .6f, 34, BINDE, .09f, .08f), ringsum(FA::Stern, o, 1.6f, 6, .35f, 34, WHITE, .04f, .05f), sagtEinmal("Ups!", o, {255, 180, 170, 255}); return true;
        case EA::MumieWickelt: ringsum(FA::Staub, o, .8f, 8, .5f, 22, BINDE, -.03f, .03f); return true;
        case EA::ZweiFasst: return true;
        case EA::ZweiWurm: melden("Ein Glühwürmchen dreht für euch die Kurbel!", {220, 255, 140, 255}, 130), ringsum(FA::Funke, o, 1, 12, .4f, 40, {220, 255, 140, 255}, .06f, .05f); return true;
        case EA::ZweiOffen:
            melden("Die Brücke ist da!", GOLDGELB, 130), ringsum(FA::Staub, o, .2f, 22, .9f, 36, STEINSAND, .13f, .05f), ringsum(FA::Stern, o, 1, 14, .5f, 44, WHITE, .1f, .09f), wackel = std::max(wackel, .25f);
            return true;
        case EA::WurfHebt: plus(FA::Ring, o, .1f, 1.8f, 16, SPF[i]), sagtEinmal("Hopp!", o, SPF[i]); return true;
        case EA::WurfFliegt: ringsum(FA::Staub, o, .2f, 10, .6f, 26, STEINSAND, .07f, .04f), sagtEinmal("Huiii!", o + V2{1, 0}, SPF[i]); return true;
        case EA::WurfAb: ringsum(FA::Staub, o, .1f, 8, .5f, 22, STEINSAND, .06f, .03f); return true;
        case EA::KurbelDreht: plus(FA::Ring, o, .1f, 1.6f, 16, SPF[i]), sagtEinmal("Rassel, rassel!", o, STEINSAND); return true;
        case EA::KeWelle: ringsum(FA::Staub, o + V2{5, 0}, .2f, 16, .8f, 30, STEINSAND, .1f, .04f); return true;
        case EA::KeRollt: ringsum(FA::Staub, o, .1f, 6, .45f, 20, STEINSAND, .05f, .02f); return true;
        case EA::KeTrifft: sagtEinmal(HN[int(w.sp[size_t(i)].held)], o, SPF[i]), ringsum(FA::Stern, o, 1, e.nach.x > .5f ? 11 : 6, .38f, 30, SPF[i], .08f, .08f), ringsum(FA::Staub, o, .8f, 6, .5f, 28, BINDE, .08f, .05f), wackel = std::max(wackel, e.nach.x > .5f ? .16f : .06f); return true;
        case EA::KeWackelt: plus(FA::Ring, o, .1f, 2, 18, GOLDGELB), sagtEinmal("Noch eine!", o, GOLDGELB); return true;
        case EA::KeAlle:
            for (int k = -2; k < 3; k++) ringsum(FA::Stern, o + V2{0, k * 2.4f}, 1, 6, .42f, 40, GOLDGELB, .07f, .12f);
            melden("Abgeräumt!", GOLDGELB, 80);
            return true;
        case EA::KeAuf: plus(FA::Ring, o, .1f, 2, 20, BINDE), ringsum(FA::Staub, o, .2f, 9, .6f, 28, STEINSAND, .06f, .04f), sagtEinmal("Bin wieder da!", o, BINDE); return true;
        case EA::KeDrueckt: sagtEinmal("Hab dich lieb!", o, {255, 170, 190, 255}); return true;
        case EA::KeRunde: melden(e.wert < 2.5f ? "Zweite Runde: Sie rutschen hin und her!" : w.frist() || w.rundeNr() < w.teile() ? "Weiter! Sie kommen näher" : "Letzte Runde: Sie kommen näher!", GOLDGELB, 110); return true;
        case EA::KeFertig: melden("Die Mumien verbeugen sich. Hihi!", GOLDGELB, 130); return true;
        case EA::SxTafel: plus(FA::Ring, o, .1f, 2.4f, 18, GOLDGELB), ringsum(FA::Staub, o + V2{0, -2.5f}, .1f, 14, .6f, 28, STEINSAND, .08f, .04f); return true;
        case EA::SxZu:
            if (e.wert > .5f) sagtEinmal("Uuuaaah …", o + V2{0, -5}, {190, 210, 240, 255});
            return true;
        case EA::SxDreht: plus(FA::Ring, o, .3f, 1.6f, 14, PYZF[std::clamp(int(e.nach.z), 0, SX_ZEICHEN - 1)]); return true;
        case EA::SxFast: return true;
        case EA::SxRichtig:
            for (int k = 0; k < int(w.sphinx.ist.size()); k++) ringsum(FA::Stern, w.sxSaeule(k), 2, 7, .4f, 40, GOLDGELB, .06f, .1f);
            return true;
        case EA::SxDieb: ringsum(FA::Staub, o, .1f, 6, .45f, 22, BINDE, .05f, .03f); return true;
        case EA::SxVerdreht: sagtEinmal("Hihi!", o, {255, 190, 150, 255}), ringsum(FA::Staub, o, .5f, 6, .4f, 20, STEINSAND, .06f, .03f); return true;
        case EA::SxDiebWeg: ringsum(FA::Stern, o, .8f, 7, .36f, 28, SPF[i], .07f, .08f), sagtEinmal("Huch!", o, SPF[i]); return true;
        case EA::SxFertig:
            for (int k = -2; k < 3; k++) ringsum(FA::Stern, o + V2{k * 4.f, 0}, 1.2f, 8, .45f, 46, WHITE, .08f, .13f);
            melden("„Jetzt weiß ich es wieder!“", MUMGRUEN, 150);
            return true;
        default: return false;
    }
}
