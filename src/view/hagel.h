// W-3 „Die Hagelburg": Hageltürme, Hagelritter, Zugbrücke, Hagelkanone mit drei Luken, Burgmauer und Graf Graupel.
// Regeln in src/sim/hagel.cpp, aufgerufen aus wolken.h. Nur für view.cpp
static const Color HGEIS{190, 232, 255, 255}, HGROT{255, 104, 84, 255}, HGGLUT{255, 170, 70, 255}, HGGOLD{255, 216, 96, 255}, HGBLAU{110, 190, 255, 255};
constexpr float HGHOCH = .75f;  // so hoch steht ein Turm auf seiner Wolke, sonst verdeckt ihn der Rand
static std::array<int, 16> hgFiel{}, hgWarf{};  // wann ein Turm fiel und wann er zuletzt geworfen hat
static std::array<float, 3> hgAuf{};            // so weit ist eine Luke offen
static std::array<int, 3> hgBumms{};            // so lange wackelt eine Luke nach einem Treffer
static std::array<int, 4> hgKann{};             // so oft hat dieser Held schon ein Korn zurückgeschlagen
static std::array<float, 8> hgFaellt{};         // je Brücke: 0 oben, 1 liegt
static int hgBummUhr = 0;
static bool hgDa(const Welt& w) { return !w.plan.tuerme.empty(); }
static bool hgFaelltJetzt(const Welt& w, V2& wo) {  // eine Brücke kommt gerade herunter, die gehört ins Bild
    for (size_t k = 0; k < w.zwei.size() && k < hgFaellt.size(); k++)
        if ((w.plan.zwei[k].art == 11 || w.plan.zwei[k].art == 12) && w.zwei[k].offen && w.kampf < 0 && hgFaellt[k] < 1) return wo = w.plan.zwei[k].ort, true;
    return false;
}
static float hgSatt(float u) { return u * u * (3 - 2 * u); }
static int hgWerk(const Welt& w, float weit = 34) {  // die Kanone, die gerade im Bild ist
    for (size_t k = 0; k < w.plan.zwei.size(); k++)
        if (w.plan.zwei[k].art == 11 && imBlick(w.plan.zwei[k].griff[0] + V2{7, 0}, weit)) return int(k);
    return -1;
}
static void hgWatte(V2 p, float y, float gr) {  // darauf steht, was hinter dem Rand steht
    stelle(T_WO_WATTE1, p + V2{.1f, .5f * gr}, y, p.x, 1.35f * gr), stelle(T_WO_WATTE2, p + V2{-.95f * gr, .1f}, y - .1f, p.x + 2, 1.1f * gr), stelle(T_WO_WATTE2, p + V2{.95f * gr, 0}, y - .12f, p.x + 4, 1.1f * gr);
}
static void hgKorn(V2 p, float y, float gr, float dreh, Color f = WHITE, float s = 0) { stelle(T_HG_KORN, p, y, dreh, gr, dreh * .7f, f, s); }
// ---------- Türme ----------
static void hgTurm(V2 p, float dreh, float gr, float laden, int warf, float bebt, bool riss, float zeit, float sinkt = 0, float hoch = 0) {
    const float puste = warf < 14 ? 1 - warf / 14.f : 0, zittert = bebt * .07f * sinf(zeit * 2.1f) + (laden > .75f ? .02f * sinf(zeit * 1.9f) : 0);
    const V2 o = p + V2{zittert, 0};
    auto& l = stelle(T_HG_TURM, o, hoch - 3.2f * sinkt, dreh, gr);
    l.form[0] = l.form[2] = 1 + .09f * laden - .07f * puste, l.form[1] = 1 - .05f * laden + .09f * puste, l.form[3] = .5f * sinkt;
    if (riss) {
        auto& r = stelle(T_HG_RISS, o, hoch - 3.2f * sinkt, dreh, gr);
        r.form[0] = r.form[2] = l.form[0], r.form[1] = l.form[1], r.form[3] = l.form[3];
    }
    if (sinkt < .1f) stelle(T_HG_FAHNE, o, hoch + 3.55f * gr * l.form[1], .25f * sinf(zeit * .06f + p.x), gr).form[3] = .08f * sinf(zeit * .11f + p.x);
    if (laden > 0) {  // das Korn wächst im Mund
        const V2 v = vorn(dreh);
        hgKorn(o + v * (.98f * gr), hoch + .95f * gr, .25f + .75f * laden, zeit * .05f, HGGLUT, .6f * laden);
        leuchte(p + v, 2.2f + 1.4f * laden, .7f * laden);
    }
}
static float hgBlickt(V2 von, V2 nach) {  // Sein Gesicht soll man immer sehen
    const V2 d = nach - von;
    const float a = atan2f(d.x, d.z);
    return std::clamp(a, -1.05f, 1.05f);
}
static void hgTuerme(const Welt& w) {
    for (size_t t = 0; t < w.tuerme.size() && t < hgFiel.size(); t++) {
        const auto& q = w.plan.tuerme[t];
        const auto& z = w.tuerme[t];
        if (!imBlick(q.pos, 30)) continue;
        hgWatte(q.pos, HGHOCH - .95f, 1.1f);
        const float sinkt = z.heil > 0 ? 0 : hgFiel[t] ? std::min(1.f, float(w.takt - hgFiel[t]) / 34.f) : 1;
        if (sinkt >= 1) {  // ein Häufchen Schnee und die Fahne bleiben
            for (int k = 0; k < 4; k++) hgKorn(q.pos + V2{.55f * cosf(k * 1.7f), .4f * sinf(k * 1.7f)}, HGHOCH - .2f + .1f * (k % 2), .8f - .12f * k, k * 2.1f);
            stelle(T_HG_FAHNE, q.pos + V2{-.2f, .1f}, HGHOCH + .6f, .3f, .9f).form[3] = -.5f + .05f * sinf(w.takt * .1f);
            continue;
        }
        const bool dran = w.turmDran == int(t);
        const V2 zu = dran ? z.wo : V2{q.pos.x - .6f, q.pos.z + (q.pos.z < 0 ? 3.f : -1.f)};
        static std::array<float, 16> dreh{};
        const float will = hgBlickt(q.pos, zu);
        dreh[t] = w.takt < 3 ? will : dreh[t] + (will - dreh[t]) * .12f;
        hgTurm(q.pos, dreh[t], q.uebt ? .85f : 1.f, dran ? std::min(1.f, float(w.turmT) / HT_SAGT) : 0, hgWarf[t] ? w.takt - hgWarf[t] : 99, z.bebt / 30.f, z.heil < q.haelt, w.takt, hgSatt(sinkt), HGHOCH);
    }
}
// ---------- Brücken ----------
static void hgBruecken(const Welt& w) {
    for (auto f : w.plan.boden) {
        f.a.x += 1.1f, f.b.x -= 1.1f;  // was auf dem festen Land liegt, sieht man nicht
        if (f.nachZwei < 0 || w.plan.zwei[size_t(f.nachZwei)].art < 11 || !imBlick((f.a + f.b) * .5f, 34)) continue;
        const size_t k = size_t(f.nachZwei);
        const bool zug = w.plan.zwei[k].art == 12;
        const float u = hgFaellt[k % 8], lang = f.b.x - f.a.x, breit = f.b.z - f.a.z;
        if (!zug && u <= 0) continue;
        const float fall = u < .7f ? (u / .7f) * (u / .7f) : 1 - .12f * sinf((u - .7f) / .3f * PI);  // schlägt auf und federt einmal nach
        auto& l = stelle(T_HG_BRUECKE, {f.b.x, (f.a.z + f.b.z) / 2}, .08f, -PI / 2, 1, -(zug ? 1.42f : 1.1f) * (1 - fall));
        l.form[0] = breit, l.form[1] = 1.6f, l.form[2] = lang * (zug ? 1.f : std::min(1.f, u * 2.2f));
    }
}
// ---------- Kanone und Luken ----------
static void hgKanone(V2 o, float zeigt, float hoch, float rueck, bool geladen, V2 ziel, float zeit, float dreh0 = 99) {
    const float dreh = dreh0 < 90 ? dreh0 : atan2f(ziel.x - o.x, ziel.z - o.z);
    const V2 v = vorn(dreh), p = o - v * (.55f * rueck);
    stelle(T_HG_LAFETTE, p, 0, dreh, 1.2f);
    auto& l = stelle(T_HG_ROHR, p, 1.12f, dreh, 1.1f, .22f - .52f * hoch + .02f * sinf(zeit * .08f + zeigt));
    l.form[0] = l.form[1] = 1 + .12f * rueck, l.form[2] = 1 - .16f * rueck;
    if (geladen) {
        const float hebt = .22f - .52f * hoch;
        hgKorn(p + v * (1.85f * cosf(hebt)), 1.12f - 1.85f * sinf(hebt), .72f, 0);
        leuchte(p + v * 1.6f, 2, .4f);
    }
}
static void hgWerkBild(const Welt& w) {
    for (size_t k = 0; k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        if (q.art != 11 || !imBlick(q.griff[0] + V2{7, 0}, 36)) continue;
        const auto& s = w.kanone;
        const float T = w.takt, weg = w.zwei[k].offen ? hgSatt(std::min(1.f, hgFaellt[k % 8] * 1.6f)) : 0;
        hgKanone(q.griff[0], s.zeigt, w.zwei[k].offen ? .4f : s.hoch, s.schuss >= 0 ? std::max(0.f, 1 - s.schuss / 12.f) : 0, s.geladen, w.hkLuke(int(k), s.zeigt), T);
        if (s.schuss >= 0) {  // das Korn fliegt im Bogen hinüber
            const float u = float(s.schuss) / HK_FLUG;
            const V2 a = q.griff[0] + norm(w.hkLuke(int(k), s.nach) - q.griff[0]) * 1.8f, m = a + (w.hkLuke(int(k), s.nach) - a) * u;
            hgKorn(m, 1.3f + 7 * u * (1 - u), 1.05f, T * .3f, HGGOLD, .3f), leuchte(m, 3, .7f);
            plus(FA::Funke, m, 1.3f + 7 * u * (1 - u), .5f, 18, HGGOLD);
        }
        if (weg >= 1) continue;
        const float y = -4.4f * weg;
        for (float z : {-1.5f, -.5f, .5f, 1.5f}) stelle(T_HG_MAUER, w.hkLuke(int(k), z), y, -PI / 2, 1).form[3] = .3f * weg * z;
        for (int g = 0; g < 3; g++) {
            const V2 o = w.hkLuke(int(k), float(g - 1));
            const float dreh = -.95f, bebt = hgBumms[size_t(g)] * .004f * sinf(T * 2.3f), auf = hgAuf[size_t(g)];  // schräg zur Kamera, damit man das Tor sieht
            const V2 v = vorn(dreh);
            hgWatte(o, -1.f + y, 1.1f);
            stelle(T_HG_LUKE, o + V2{bebt, 0}, y, dreh, 1).form[1] = .86f;
            const bool bald = s.auf == g && w.hkAuf() - s.aufT < 100;
            const float zit = bald ? .05f * sinf(T * 1.6f) : 0;
            if (auf > .05f) {
                stelle(T_HG_ZIEL, o + V2{-.2f + zit, .3f}, 1.9f + 1.7f * auf + y, -.35f, (1.5f + .1f * sinf(T * .15f)) * std::min(1.f, auf * 1.5f), -.62f, HGGOLD, .12f + .12f * sinf(T * .15f));
                leuchte(o + V2{-.5f, .8f}, 3.4f, .9f * auf);
            }
            auto& t = stelle(T_HG_KLAPPE, o + v * (1.36f + .12f * auf) + V2{zit, 0}, (1.f + 1.1f * auf) * .86f + y, dreh, .92f);
            t.form[1] = 1 - .45f * auf;
        }
    }
}
static void hgKoerner(const Welt& w) {  // liegende, getragene und fallende
    const float T = w.takt;
    if (hgWerk(w) >= 0) {
        for (auto& q : w.kanone.korn)
            if (q.lebt) hgKorn(q.pos, .34f + .05f * fabsf(sinf(T * .09f + q.pos.x)) + std::max(0.f, .5f - q.t * .05f), .85f, q.pos.x + q.pos.z, HGGOLD, .12f + .12f * sinf(T * .12f + q.pos.z)), leuchte(q.pos, 1.6f, .35f);
        for (int i = 0; i < MAX_SPIELER; i++)
            if (const auto& p = w.sp[size_t(i)]; p.aktiv && w.kanone.traegt[size_t(i)]) hgKorn(p.pos, 2.55f + p.y + .05f * sinf(T * .3f), .95f, T * .02f);
    }
    for (auto& f : w.gf)
        if (f.lebt && f.hagel && f.t <= f.ansage) {
            const float u = std::min(1.f, float(f.t) / float(std::max(1, f.ansage)));
            const V2 m = f.nach + (f.pos - f.nach) * u;
            hgKorn(m, 1.6f * (1 - u) + 15 * u * (1 - u) + .35f * u, 1.15f, T * .16f + f.pos.x, HGGLUT, .4f);
        }
    for (auto& s : w.gs)
        if (s.lebt && s.korn) {
            const bool feind = s.art == GA::Feind;
            const float dreh = atan2f(s.v.x, s.v.z);
            stelle(T_HG_KORN, s.pos, .85f, dreh, feind ? 1.2f : 1.1f, T * (feind ? .13f : .34f), feind ? HGGLUT : HGGOLD, feind ? .4f : .5f);
            leuchte(s.pos, 2.6f, feind ? .5f : .9f);
            if (w.takt % (feind ? 4 : 1) == 0) plus(feind ? FA::Staub : FA::Funke, s.pos - norm(s.v) * .4f, .8f + .3f * (zf() - .5f), feind ? .38f : .5f, feind ? 20 : 24, feind ? Color{226, 240, 255, 255} : HGGOLD, {(zf() - .5f) * .03f, .01f, (zf() - .5f) * .03f});
        }
}
// ---------- Die Mauer hinter dem Burghof ----------
static void hgMauer(const Welt& w) {
    float ab = 1e9f;
    for (auto& z : w.plan.zwei)
        if (z.art == 12) ab = z.ort.x + 2;
    for (auto& f : w.plan.boden) {
        if (f.nass || f.nachZwei >= 0 || f.a.x < ab || f.b.z - f.a.z < 9) continue;
        const int n = int((f.b.x - f.a.x) / 2.25f);
        const float schritt = (f.b.x - f.a.x) / float(n);
        for (int k = 0; k < n; k++) {
            const V2 o{f.a.x + (float(k) + .5f) * schritt, f.a.z - .55f};
            if (!imBlick(o, 26)) continue;
            bool frei = true;
            for (auto& t : w.plan.tuerme) frei &= laenge(t.pos - o) > 1.9f;
            for (auto& b : w.plan.boden) frei &= &b == &f || !b.drin(o, .2f);
            if (frei) stelle(T_HG_MAUER, o, -.25f, 0, 1).form[0] = schritt / 2.2f;
        }
    }
}
static void hgBild(const Welt& w) {
    if (!hgDa(w)) return;
    hgMauer(w), hgTuerme(w), hgBruecken(w), hgWerkBild(w), hgKoerner(w);
}
// ---------- Hagelritter ----------
static bool hgTierBild(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    if (g.art != Art::Hagelritter) return false;
    const float T = w.takt + i * 37, neu = entsteht(g) ? std::min(1.f, g.t / 34.f) : 1, dreh = atan2f(g.blick.x, g.blick.z);
    Toenung t = toenung(g);
    const float stampf = g.zahl == 2 ? std::min(1.f, float(g.frist) / float(std::max(1, g.dauer))) : 0;
    if (!imPanzer(g)) {  // im Unterhemd: bibbert, die Knie schlottern
        const bool liegt = g.z == GZ::Betaeubt, bald = g.hilfe < HR_GLITZERT && !liegt;
        if (bald && t.s < .05f) t = {HGEIS, .35f + .35f * sinf(T * .3f)};
        auto& l = stelle(T_HG_NACKT, g.pos + V2{.045f * sinf(T * 1.9f), 0}, liegt ? .12f : .1f * fabsf(sinf(T * .32f)), dreh + (liegt ? .5f * sinf(T * .07f) : 0), 1.12f, 0, t.c, t.s);
        l.form[3] = liegt ? .12f * sinf(T * .16f) : .13f * sinf(T * .32f), l.form[1] = 1 + .04f * sinf(T * .5f);
        if (bald && w.takt % 4 == 0) plus(FA::Stern, g.pos + V2{(zf() - .5f) * 1.1f, (zf() - .5f) * .5f}, .4f + 1.4f * zf(), .22f, 20, WHITE, {0, .02f, 0});
        return true;
    }
    const float gang = g.zahl == 0 && g.z != GZ::Entsteht && g.z != GZ::Betaeubt ? 1.f : 0.f, watschelt = .1f * sinf(T * .17f) * gang, m = 1.12f;
    const float hops = g.zahl == 2 ? (g.frist < g.dauer ? 1.15f * sinf(std::min(1.f, stampf * 1.02f) * PI) * (stampf > .45f ? 1.f : .6f) : 0) : .07f * fabsf(sinf(T * .17f)) * gang;
    auto& l = stelle(T_HG_RITTER, g.pos, hops - 1.6f * (1 - neu), dreh, m, 0, t.c, t.s);
    l.form[3] = watschelt;
    if (g.zahl == 2 && g.frist >= g.dauer) l.form[1] = .86f, l.form[0] = l.form[2] = 1.1f;
    const float hebt = g.zahl == 1 ? std::min(1.f, float(g.frist) / 16.f) : 0, arm = .5f + 2.3f * hebt + (g.zahl == 2 ? 1.5f : 0);
    const V2 q{cosf(dreh), -sinf(dreh)};
    for (float s : {-1.f, 1.f}) stelle(T_HG_ARM, g.pos + q * (s * .72f * m), 1.22f * m + hops - 1.6f * (1 - neu), dreh, m * 1.05f, 0, t.c, t.s).form[3] = s * (arm - PI + .12f * sinf(T * .17f) * gang) * -1.f;
    if (g.zahl == 1) {  // das Korn über dem Kopf glüht auf
        const float u = std::min(1.f, float(g.frist) / float(std::max(1, g.dauer)));
        hgKorn(g.pos, 2.95f + .06f * sinf(T * .7f) * u, .35f + .85f * u, T * .03f, HGGLUT, .6f * u), leuchte(g.pos, 2.4f, .7f * u);
    }
    return true;
}
// ---------- Boden: Wohin das Korn fliegt ----------
static void hgLinie(V2 von, V2 nach, float voll, int takt) {  // voll 1: Jetzt wandert sie nicht mehr
    const V2 d = norm(nach - von), q{d.z, -d.x};
    const float weit = laenge(nach - von);
    const Color c = voll >= 1 ? HGROT : Color{255, 150, 110, 255};
    for (float s = 1.4f; s < weit + 3.2f; s += .8f) {
        const float u = s + fmodf(takt * .03f, .8f), a = std::clamp((weit + 3.4f - u) / 2.4f, 0.f, 1.f) * (.5f + .45f * voll), b = .09f + .05f * voll;
        viereck(von + d * u - q * b, von + d * (u + .34f), von + d * u + q * b, von + d * (u + .1f), .055f, mitA(c, a));
    }
    kreis(nach, .056f, .62f + .5f * (1 - voll), mitA(c, .55f + .4f * voll), .12f, .16f * voll);
}
static void hgBoden(const Welt& w) {
    if (!hgDa(w)) return;
    const float T = w.takt;
    if (const int t = w.turmDran; t >= 0) hgLinie(w.plan.tuerme[size_t(t)].pos, w.tuerme[size_t(t)].wo, std::min(1.f, float(w.turmT) / float(HT_SAGT - HT_FEST)), w.takt);
    for (auto& g : w.ge)
        if (g.lebt && g.art == Art::Hagelritter && imPanzer(g) && g.zahl == 1 && g.z != GZ::Betaeubt) hgLinie(g.pos, g.nach, std::min(1.f, float(g.frist) / float(std::max(1, g.dauer - HT_FEST))), w.takt);
    for (auto& s : w.gs)
        if (s.lebt && s.korn) kreis(s.pos, .05f, .52f, s.art == GA::Feind ? mitA(HGROT, .8f) : mitA(HGGOLD, .8f), .09f, .3f);
    const int k = w.hkDran();
    if (k < 0) return;
    const auto& s = w.kanone;
    const auto& z = w.plan.zwei[size_t(k)];
    const bool trifft = w.hkTrifft();
    const V2 a = z.griff[0], b = w.hkLuke(k, s.zeigt), d = norm(b - a), q{d.z, -d.x};
    const Color c = trifft ? HGGOLD : Color{236, 240, 255, 255};
    for (float u = 2.2f + fmodf(T * .02f, .8f); u < laenge(b - a) - 1.4f; u += .8f) viereck(a + d * u - q * .13f, a + d * (u + .4f), a + d * u + q * .13f, a + d * (u + .1f), .054f, mitA(c, (trifft ? .95f : .6f) * (.35f + .65f * s.hoch)));
    for (int r = 0; r < 3; r++) {
        const V2 p = w.hkPlatz(k, r);
        bool da = false;
        for (int i = 0; i < MAX_SPIELER; i++) da |= w.sp[size_t(i)].aktiv && laenge(w.sp[size_t(i)].pos - p) < .9f;
        kreis(p, .052f, .8f + (da ? 0 : .06f * sinf(T * .1f)), da ? mitA(WHITE, .8f) : mitA(HGGOLD, .7f + .3f * sinf(T * .1f)), .13f, da ? .3f : .16f);  // Gelb: hier fehlt einer
    }
}
static void hgTakt(const Welt& w) {
    if (!hgDa(w)) return;
    if (w.takt < 3) hgFiel = {}, hgWarf = {}, hgAuf = {}, hgBumms = {}, hgFaellt = {}, hgBummUhr = 0;
    if (w.takt < 3 && w.kampf < 0) hgKann = {};
    hgBummUhr = std::max(0, hgBummUhr - 1);
    for (int& n : hgBumms) n = std::max(0, n - 1);
    for (int g = 0; g < 3; g++) hgAuf[size_t(g)] += std::clamp((w.kanone.auf == g ? 1.f : 0.f) - hgAuf[size_t(g)], -.12f, .09f);
    for (size_t k = 0; k < w.zwei.size() && k < hgFaellt.size(); k++) {
        auto& u = hgFaellt[k];
        const float vorher = u;
        u = !w.zwei[k].offen ? 0 : w.takt < 8 ? 1 : std::min(1.f, u + .016f);
        if ((w.plan.zwei[k].art == 11 || w.plan.zwei[k].art == 12) && vorher < .7f && u >= .7f && w.takt >= 8) {  // schlägt auf
            const V2 o = w.plan.zwei[k].ort;
            for (float x = -3; x <= 3; x += 1.5f) ringsum(FA::Staub, o + V2{x, 0}, .1f, 5, .9f, 34, WHITE, .09f, .03f);
            wackel = std::max(wackel, .35f);
        }
    }
}
// ---------- Hinweise ----------
static void hgZeichen(const Welt& w) {
    if (!hgDa(w)) return;
    std::array<bool, MAX_SPIELER> ring{};
    for (int i = 0; i < MAX_SPIELER; i++) {  // Kommt eins auf mich zu, dann zeigt der Ring, wann. Wer es kann, braucht ihn nicht mehr
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase || hgKann[size_t(i)] >= 5) continue;
        for (auto& s : w.gs) {
            const V2 d = p.pos - s.pos;
            const float l = laenge(d);
            if (!s.lebt || !s.korn || s.art != GA::Feind || l > 6 || punkt(norm(s.v), norm(d)) < .8f) continue;
            bool anderer = false;  // stehen zwei dicht beisammen, bekommt nur einer den Ring
            for (int j = 0; j < i; j++) anderer |= ring[size_t(j)] && laenge(w.sp[size_t(j)].pos - p.pos) < 2.4f;
            if (anderer) break;
            ring[size_t(i)] = true;
            const Vector2 m = bildOrt({p.pos.x, 0, p.pos.z}, kam);  // unter ihm, sonst verdeckt der Ring das Korn
            tastenRing({std::clamp(m.x, 110.f, 1170.f), std::clamp(m.y + 74, 230.f, 560.f)}, std::clamp(1 - (l - 1.6f) / 4.4f, 0.f, 1.f), viewArt[i] == 2, l < 2.2f ? "Jetzt!" : "gleich …", w.takt, l < 2.2f, 1);
            break;
        }
    }
    const int k = w.hkDran();
    if (k < 0) return;
    const auto& s = w.kanone;
    const V2 mitte = w.hkLuke(k, 0);
    const Vector2 oben = bildOrt({mitte.x - 3.5f, 3.f, mitte.z - 3.6f}, kam);
    for (int n = 0; n < HK_TREFFER; n++) {  // so viele Treffer sitzen schon
        const Vector2 o{std::clamp(oben.x, 60.f, 1220.f), std::max(185.f, oben.y) + float(n) * 50};
        const bool an = n < s.treffer;
        DrawCircleV(o, 23, {40, 30, 62, 220}), DrawCircleV(o, 19, an ? HGROT : Color{96, 88, 134, 255}), DrawCircleV(o, 12, an ? WHITE : Color{120, 112, 158, 255}), DrawCircleV(o, 6, an ? HGGOLD : Color{96, 88, 134, 255});
    }
    static const char* const NAME[3] = {"laden", "zielen", "feuern"};
    for (int r = 0; r < 3; r++) {
        const V2 p = w.hkPlatz(k, r);
        bool da = false;
        for (int i = 0; i < MAX_SPIELER; i++) da |= w.sp[size_t(i)].aktiv && laenge(w.sp[size_t(i)].pos - p) < 1.3f;
        if (da) continue;
        const Vector2 o = bildOrt({p.x, .1f, p.z}, kam);
        viewText(NAME[r], o.x, o.y - 14 + 3 * sinf(w.takt * .12f + r), 28, WHITE, 1);
    }
    float holt = -999;  // stehen zwei beisammen, genügt der Hinweis einmal
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
        const Vector2 m = bildOrt({p.pos.x, 0, p.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 150.f, 1130.f), std::clamp(m.y + 74, 230.f, 560.f)};
        const bool haelt = s.haelt[size_t(i)];
        if (haelt || laenge(p.pos - w.hkPlatz(k, HK_ZIELEN)) < HK_NAH) {
            const Vector2 kopf = bildOrt({p.pos.x, 2.9f, p.pos.z}, kam);  // über ihm, unter ihm steht der, der feuert
            tastenRing({std::clamp(kopf.x, 150.f, 1130.f), std::clamp(kopf.y - 58, 200.f, 560.f)}, haelt ? 1 : 0, viewArt[i] == 2, !haelt ? "festhalten!" : s.auf < 0 ? "warten …" : w.hkTrifft() ? "Genau so!" : float(s.auf - 1) > s.zeigt ? "Stick nach unten!" : "Stick nach oben!", w.takt, haelt, 0);
        } else if (laenge(p.pos - w.hkPlatz(k, HK_FEUERN)) < HK_NAH) {
            const bool jetzt = s.geladen && s.hoch >= .9f && w.hkTrifft();
            if (jetzt) tastenRing(o, 1, viewArt[i] == 2, "Feuer!", w.takt, false, 0);
            else viewText(!s.geladen ? "Es fehlt ein Korn!" : s.hoch < .9f ? "Einer muss zielen!" : "gleich …", o.x, o.y - 20, 28, WHITE, 1);
        } else if (s.traegt[size_t(i)])
            viewText(s.geladen ? "Schon geladen, warten …" : "Hinten hineinstecken!", o.x, o.y - 20, 28, HGBLAU, 1);
        else if (!s.geladen && fabsf(o.x - holt) > 240)
            holt = o.x, viewText("Hol ein Hagelkorn!", o.x, o.y - 20, 28, HGBLAU, 1);
    }
}
static const char* hgPose(const Welt& w, int i) { return !hgDa(w) ? nullptr : w.kanone.traegt[size_t(i)] ? "Cheer" : w.kanone.haelt[size_t(i)] ? "Spellcast_Raise" : nullptr; }
static bool hgEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const size_t n = size_t(std::clamp(int(e.wert), 0, 15));
    switch (e.art) {
        case EA::HagelSagt: plus(FA::Ring, o + V2{0, .6f}, 1.f, 1.6f, 24, HGROT); return true;
        case EA::HagelWirft:
            if (e.wert >= 0) hgWarf[n] = w.takt;
            ringsum(FA::Staub, o + V2{0, .7f}, 1.f, 8, .5f, 22, WHITE, .08f, .03f);
            return true;
        case EA::HagelZurueck:
            if (n < 4) hgKann[n]++;
            plus(FA::Ring, o, .8f, 2.4f, 18, HGGOLD), ringsum(FA::Stern, o, .8f, 8, .42f, 24, HGGOLD, .1f, .07f), wackel = std::max(wackel, .08f);
            return true;
        case EA::HagelPlatzt: ringsum(FA::Funke, o, .7f, 9, .3f, 24, HGEIS, .1f, .08f), ringsum(FA::Staub, o, .5f, 5, .6f, 22, WHITE, .05f, .03f); return true;
        case EA::TurmRiss: ringsum(FA::Funke, o + V2{0, .8f}, 1.3f, 12, .4f, 28, HGEIS, .12f, .09f), sagtEinmal("Krack! Noch einmal!", o, HGGOLD), wackel = std::max(wackel, .14f); return true;
        case EA::TurmFaellt:
            for (size_t t = 0; t < w.plan.tuerme.size() && t < hgFiel.size(); t++)
                if (laenge(w.plan.tuerme[t].pos - o) < .1f) hgFiel[t] = w.takt;
            for (float y : {.4f, 1.3f, 2.2f}) ringsum(FA::Staub, o, y, 9, 1.f, 38, WHITE, .1f, .03f);
            ringsum(FA::Stern, o, 1.8f, 12, .5f, 40, HGGOLD, .13f, .11f), sagtEinmal("Umgefallen!", o + V2{-1.5f, 3.2f}, HGGOLD), wackel = std::max(wackel, .24f);
            return true;
        case EA::RitterHebt: plus(FA::Ring, o, 2.6f, 1.4f, 22, HGROT); return true;
        case EA::RitterKlonk: ringsum(FA::Funke, o, 1.2f, 6, .28f, 16, HGEIS, .09f, .06f), sagtEinmal("Klonk!", o, HGEIS); return true;
        case EA::RitterKnackt:
            for (int q = 0; q < 14; q++) {
                const float a = q * .449f;
                plus(FA::Funke, o, .8f + .1f * (q % 5), .5f, 34, q % 2 ? HGEIS : WHITE, {sinf(a) * .13f, .1f + .02f * (q % 3), cosf(a) * .13f});
            }
            plus(FA::Ring, o, .3f, 3.4f, 24, HGGOLD), sagtEinmal("Knack! Panzer weg!", o, HGGOLD), wackel = std::max(wackel, .18f);
            return true;
        case EA::RitterZu: plus(FA::Ring, o, .4f, 2.4f, 24, HGEIS), ringsum(FA::Stern, o, 1.f, 8, .35f, 24, WHITE, .05f, .05f), sagtEinmal("Wieder zugefroren!", o, HGEIS); return true;
        case EA::KornLiegt: ringsum(FA::Staub, o, .1f, 6, .5f, 22, WHITE, .06f, .03f); return true;
        case EA::KornNimmt: ringsum(FA::Funke, o, 1.6f, 6, .3f, 20, HGGOLD, .04f, .08f); return true;
        case EA::KornLaedt: ringsum(FA::Staub, o + V2{-1.2f, 0}, 1.f, 8, .4f, 20, WHITE, .06f, .05f), sagtEinmal("Plopp! Geladen!", o + V2{-1, 0}, HGBLAU); return true;
        case EA::KanoneKlack: ringsum(FA::Staub, o + V2{1.6f, 0}, 1.1f, 4, .35f, 18, {190, 180, 210, 255}, .03f, .03f); return true;
        case EA::KanoneBumm:
            for (int q = 0; q < 8; q++) plus(FA::Staub, o + norm(e.nach - o) * 1.9f, 1.4f, .9f + .1f * q, 30, WHITE, {.10f + .02f * q, .02f, (zf() - .5f) * .09f});
            plus(FA::Ring, o + norm(e.nach - o) * 1.9f, 1.3f, 2.2f, 16, HGGOLD), sagtEinmal("Bumm!", o, HGGOLD), wackel = std::max(wackel, .22f), hgBummUhr = 20;
            return true;
        case EA::KanoneTrifft:
            for (int g = 0; g < 3; g++)
                if (fabsf(w.hkLuke(std::max(0, hgWerk(w)), float(g - 1)).z - o.z) < 1.5f) hgBumms[size_t(g)] = 40;
            for (float y : {.8f, 1.6f}) ringsum(FA::Staub, o, y, 9, .8f, 30, WHITE, .11f, .04f);
            ringsum(FA::Stern, o, 1.6f, 12, .55f, 36, HGGOLD, .14f, .1f), plus(FA::Ring, o, .8f, 4, 24, HGGOLD), wackel = std::max(wackel, .26f);
            if (e.wert < HK_TREFFER) melden(e.wert < 2 ? "Treffer! Noch zwei!" : "Treffer! Noch einer!", HGGOLD, 110);
            return true;
        case EA::KanoneDaneben: ringsum(FA::Staub, o, 1.f, 10, .6f, 26, {214, 220, 240, 255}, .08f, .04f), sagtEinmal("Daneben!", o, HGROT); return true;
        case EA::LukeAuf: plus(FA::Ring, o, 1.f, 2.6f, 26, HGGOLD), sagtEinmal("Hierher!", o, HGGOLD); return true;
        case EA::LukeZu: sagtEinmal("Zu spät! Achtung!", o, HGROT); return true;
        case EA::ZweiOffen:
            if (e.nach.x < 10.5f || e.nach.x > 12.5f) return e.nach.x > 12.5f;  // der Vogelzug sagt es selbst
            melden(e.nach.x > 11.5f ? "Die Zugbrücke fällt!" : "Die Mauer fällt! Hinüber!", HGGOLD, 150), ringsum(FA::Stern, o, 1, 14, .5f, 44, HGGOLD, .12f, .1f);
            return true;
        default: return false;
    }
}
static bool hgDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "graupel") {
        const bool froh = tut == "jubelt" || tut == "ruft", trauer = tut == "traurig" || tut == "zittert", neigt = tut == "verbeugt";
        const float hops = froh ? .16f * fabsf(sinf(zeit * 4)) : 0;
        const V2 q{cosf(dreh), -sinf(dreh)};
        auto& l = stelle(T_HG_GRAF, p, hops, dreh + (trauer ? .1f * sinf(zeit * 9) : 0), 1.12f, neigt ? .32f + .06f * sinf(zeit * 2) : 0);
        l.form[1] = 1 + .02f * sinf(zeit * 2.4f), l.form[3] = .04f * sinf(zeit * 1.6f);
        for (float s : {-1.f, 1.f}) stelle(T_HG_GRAFARM, p + q * (s * .82f), 1.02f + hops, dreh, 1.05f).form[3] = -s * (froh ? .7f + .35f * sinf(zeit * 8 + s) : trauer ? 1.1f : s > 0 && tut == "zeigt" ? 1.2f : 2.3f);
        return true;
    }
    if (wer == "hagelturm") {
        const bool wirft = tut == "wirft";
        const float u = wirft ? fmodf(zeit * .7f, 1.f) : 0;
        hgWatte(p, -.95f, 1), hgTurm(p, dreh, 1.05f, u < .75f ? u / .75f : 0, u >= .75f ? int((u - .75f) * 80) : 99, 0, tut == "kaputt", zeit * 60);
        if (wirft && u >= .72f) hgKorn(p + vorn(dreh) * (1 + (u - .72f) * 26), 1 + (u - .72f) * 3, 1.1f, zeit * 9);
        return true;
    }
    if (wer == "hagelkorn") return hgKorn(p, .4f, 1, dreh), true;
    if (wer == "goldruestung") {
        stelle(T_HG_RUESTUNG, p, .04f * sinf(zeit * 2), dreh + .3f * sinf(zeit), 1.15f), leuchte(p, 3, .8f);
        return true;
    }
    if (wer == "hagelritter") {
        stelle(T_HG_RITTER, p, 0, dreh, 1.12f).form[3] = .04f * sinf(zeit * 2);
        const V2 q{cosf(dreh), -sinf(dreh)};
        for (float s : {-1.f, 1.f}) stelle(T_HG_ARM, p + q * (s * .8f), 1.36f, dreh, 1.15f).form[3] = -s * (tut == "jubelt" ? .5f + .3f * sinf(zeit * 7) : 2.6f);
        return true;
    }
    if (wer == "hagelkanone") return hgKanone(p, 0, .5f, 0, tut == "geladen", {}, zeit * 60, dreh), true;
    return false;
}
