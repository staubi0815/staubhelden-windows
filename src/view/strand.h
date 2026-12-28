// Welt 5, Muschelbucht: Sand und Meer, Flutwelle, Krabbe, Buddler, Plankenhüpfen und Floßfahrt.
// Regeln in src/sim/strand.cpp, planken.cpp und floss.cpp. Nur für view.cpp. Der Boden selbst: F_STRAND in view.cpp
static float flWimpel = 0, plDeckHoch[4] = {};
static const Color SCHAUM{240, 252, 255, 255}, SANDSTAUB{244, 220, 164, 255}, NASS{150, 224, 240, 255};
static void krabbeLage(V2 p, float y, float dreh, float gr, float auf, float vor, Toenung t = {WHITE, 0}, float quer = 0, float kipp = 0) {  // auf: Scheren gehoben, vor: nach vorn gestreckt
    stelle(T_KRABBE, p, y, dreh, gr, kipp, t.c, t.s).form[3] = quer;
    const V2 e{sinf(dreh), cosf(dreh)}, q{e.z, -e.x};
    for (float k : {-1.f, 1.f}) {
        auto& l = stelle(T_KRABBE_SCHERE, p + q * (k * .5f * gr) + e * ((.28f + .35f * vor) * gr), y + (.46f + .3f * auf) * gr, dreh - k * (.35f - .55f * vor), gr * 1.15f, -.9f * auf, t.c, t.s);
        l.form[0] = k > 0 ? 1.f : -1.f;  // gespiegelt
        l.form[3] = quer;
    }
}
static int plPlatz(const Welt& w) { return spielPlatz(w, SA::Planken); }
constexpr float FL_BALLON = 1.85f;  // so hoch hängt die Glocke am Ballon
static int flPlatz(const Welt& w) { return spielPlatz(w, SA::Floss); }
// Wo Sand liegt: rund um alles Begehbare, außer unter den Stegen und in den Feldern der zwei Wasserspiele. Am Anfang und am Ende des Levels
// reicht er unten bis in die Dünen
static std::vector<Flaeche> strandLand(const LevelPlan& p) {
    std::vector<Flaeche> L;
    if (p.wolke) {  // nur wo man gehen kann, ringsum ist Himmel
        for (auto& f : p.boden)
            if (!f.nass && f.nachZwei < 0) L.push_back({f.a - V2{.55f, .55f}, f.b + V2{.55f, .55f}});  // die Wolkenbrücke zeichnet wolken.h
        return L;
    }
    if (p.moor) {  // Welt 8: Das Ufer ist genau dort, wo man gehen kann. Oben und unten geht das Land weiter, außer dort liegt ein Teich
        for (auto& f : p.boden) {
            if (f.nass || (f.nachZwei >= 0 && (p.zwei[size_t(f.nachZwei)].art == 4 || p.zwei[size_t(f.nachZwei)].art == 6))) continue;  // hinter der Wippe liegt Wasser mit einer Knüppelbrücke
            L.push_back({f.a - V2{.3f, .3f}, f.b + V2{.3f, .3f}});
            for (int s = 0; s < 2; s++) {
                Flaeche q = s ? Flaeche{{f.a.x - .3f, f.b.z - 2}, {f.b.x + .3f, f.b.z + 9}} : Flaeche{{f.a.x - .3f, f.a.z - 6}, {f.b.x + .3f, f.a.z + 2}};
                for (auto& t : p.boden) {
                    if (!t.nass || t.a.z > q.b.z || t.b.z < q.a.z) continue;
                    if (t.a.x > f.a.x + 3 && t.a.x < q.b.x) q.b.x = t.a.x;
                    else if (t.b.x < f.b.x - 3 && t.b.x > q.a.x) q.a.x = t.b.x;
                    else if (t.b.x > q.a.x && t.a.x < q.b.x) q.b.x = q.a.x;
                }
                if (q.b.x - q.a.x > 3) L.push_back(q);
            }
        }
        return L;
    }
    float erst = 1e9f, letzt = -1e9f;
    for (auto& k : p.kampf)
        if (k.spiel == SA::Planken || k.spiel == SA::Floss || k.spiel == SA::Tauchen || k.spiel == SA::Feuer || k.spiel == SA::Schiff || k.spiel == SA::Loren || k.spiel == SA::Teppich) erst = std::min(erst, k.f.a.x), letzt = std::max(letzt, k.f.b.x);
    auto gleich = [](const Flaeche& a, const Flaeche& b) { return laenge(a.a - b.a) + laenge(a.b - b.b) < .5f; };
    for (auto& f : p.boden) {
        bool nass = std::any_of(p.steg.begin(), p.steg.end(), [&](auto& s) { return gleich(s, f); });
        for (auto& k : p.kampf) nass |= (k.spiel == SA::Sandburg || k.spiel == SA::Planken || k.spiel == SA::Floss || k.spiel == SA::Tauchen || k.spiel == SA::Feuer || k.spiel == SA::Schiff || k.spiel == SA::Loren || k.spiel == SA::Teppich) && gleich(k.f, f);
        if (nass) continue;
        const float rand = p.glut ? 3.4f : p.wueste ? 1.1f : 1.5f;  // am Glutberg ist Platz für Bäume und Säulen
        Flaeche q{f.a - V2{rand, rand}, f.b + V2{rand, rand}};
        if (p.glut) q.b.x = f.b.x + 1.5f, q.a.x = f.a.x - 1.5f;
        else if (!p.wueste && (f.b.x < erst || f.a.x > letzt - 6)) q.b.z += 40;
        L.push_back(q);
    }
    if (p.strandAb < 1e8f) L.push_back({{p.strandAb - 30, -60}, {p.strandAb + 7, 60}});  // Levelkarte: hier hört die Burg auf
    if (p.wuesteAb < 1e8f) L.push_back({{p.wuesteAb - 6, -60}, {p.wuesteAb + 6, 60}});  // hinter dem Berg fängt der Sand an
    if (p.moorAb < 1e8f) L.push_back({{p.moorAb - 6, -60}, {p.moorAb + 5, 60}});       // und hier das Moor
    if (p.hoehleAb < 1e8f) L.push_back({{p.hoehleAb - 6, -60}, {p.hoehleAb + 5, 60}});  // und hier geht es hinunter
    if (p.wolkeAb < 1e8f) L.push_back({{p.wolkeAb - 8, -60}, {p.wolkeAb - 1, 60}});  // hier beginnt die Leiter in den Himmel
    if (p.glutAb < 1e8f) L.push_back({{p.glutAb - 5, -60}, {p.glutAb + 5, 60}});       // und hier das Meer
    for (auto& k : p.kampf)
        if (k.spiel == SA::Planken)
            for (int r = 0; r <= k.teile(); r++) L.push_back({{k.f.a.x + r * PL_RUNDE - (r ? 0 : 1.f), k.f.a.z - 1.6f}, {k.f.a.x + r * PL_RUNDE + PL_UFER + (r == k.teile() ? 1.f : 0), k.f.b.z + 1.6f}});
    for (auto& k : p.kampf)
        if (k.spiel == SA::Sandburg) L.push_back({{k.f.a.x - 1.5f, k.f.mitte().z + WL_Z - 1.7f}, {k.f.b.x + 1.5f, k.f.b.z + 26}});  // vor dem Wall liegt das Meer
    for (auto& k : p.kampf)
        if (k.spiel == SA::Tauchen || k.spiel == SA::Schiff || k.spiel == SA::Loren || k.spiel == SA::Teppich) {
            const float u = k.spiel == SA::Schiff ? SF_UFER : k.spiel == SA::Loren ? LR_UFER : k.spiel == SA::Teppich ? TP_LANG / 2 + 1 : TA_UFER;
            L.push_back({k.f.a - V2{1, 1}, {k.f.a.x + u, k.f.b.z + 1}}), L.push_back({{k.f.b.x - u, k.f.a.z - 1}, k.f.b + V2{1, 1}});
        }
    return L;
}
static float landTiefe(const std::vector<Flaeche>& L, V2 p) {  // Meter bis zum Ufer, im Wasser unter 0
    float d = -9;
    for (auto& f : L) {
        const V2 m = f.mitte(), h = f.halb();
        const float ecke = std::min({3.f, h.x, h.z});
        const V2 o{fabsf(p.x - m.x) - h.x + ecke, fabsf(p.z - m.z) - h.z + ecke};
        d = std::max(d, ecke - laenge(V2{std::max(0.f, o.x), std::max(0.f, o.z)}) - std::min(0.f, std::max(o.x, o.z)));
    }
    return d;
}
// Bodenkarte: Der erste Wert sagt im nassen Sand, wie weit die Welle schon sein muss, der zweite den Abstand zum Ufer
static std::vector<unsigned char> lvBasis;  // Bodenkarte ohne das Raster von Level 6-2, siehe kruste.h
static V2 lvA;
static float lvPx = 6;
static int lvBx = 0, lvBz = 0, lvStand[2] = {-1, -1};
static void strandKarte(const LevelPlan& p, std::vector<unsigned char>& karte, int bx, int bz, V2 a, float px, const std::vector<V2>* weg) {
    const auto L = strandLand(p);
    const int ab = p.strandAb < 1e8f ? std::max(0, int((p.strandAb - 1 - a.x) * px)) : 0;  // Levelkarte: nur das Stück am Meer
    for (int z = 0; z < bz; z++)
        for (int x = ab; x < bx; x++) karte[(size_t(z) * size_t(bx) + size_t(x)) * 2] = 255, karte[(size_t(z) * size_t(bx) + size_t(x)) * 2 + 1] = 0;
    auto jeder = [&](const Flaeche& f, float rand, auto tu) {
        for (int z = std::max(0, int((f.a.z - rand - a.z) * px)); z < std::min(bz, int((f.b.z + rand - a.z) * px)); z++)
            for (int x = std::max(ab, int((f.a.x - rand - a.x) * px)); x < std::min(bx, int((f.b.x + rand - a.x) * px)); x++) tu(V2{a.x + (x + .5f) / px, a.z + (z + .5f) / px}, &karte[(size_t(z) * size_t(bx) + size_t(x)) * 2]);
    };
    for (auto& f : L) {
        const std::vector<Flaeche> eine{f};
        jeder(f, 4, [&](V2 o, unsigned char* k) { k[1] = std::max(k[1], (unsigned char)(std::clamp(.5f + landTiefe(eine, o) / 8, 0.f, 1.f) * 255)); });
    }
    for (auto& k : p.kampf)
        if (k.spiel == SA::Flucht)
            for (auto& s : fuSpalten(k.f))  // quer durch den Berg
                jeder({s.a - V2{0, 30}, s.b + V2{0, 30}}, 4, [&](V2 o, unsigned char* q) { q[1] = std::min(q[1], (unsigned char)(std::clamp(.5f + (fabsf(o.x - s.mitte().x) - s.halb().x) / 8, 0.f, 1.f) * 255)); });
    if (weg)  // der Pfad ist festgetretener Sand
        for (size_t i = 0; i + 1 < weg->size(); i++) {
            const V2 u = (*weg)[i], d = (*weg)[i + 1] - u;
            const float l2 = std::max(1e-4f, d.x * d.x + d.z * d.z);
            jeder({{std::min(u.x, u.x + d.x), std::min(u.z, u.z + d.z)}, {std::max(u.x, u.x + d.x), std::max(u.z, u.z + d.z)}}, 2, [&](V2 o, unsigned char* k) {
                const float t = std::clamp(((o.x - u.x) * d.x + (o.z - u.z) * d.z) / l2, 0.f, 1.f), nah = 1 - laenge(u + d * t - o) / 1.7f;
                k[0] = std::min(k[0], (unsigned char)(255 - 48 * std::clamp(nah * 1.8f, 0.f, 1.f)));
            });
        }
    for (auto& f : p.watt)
        jeder({f.a - V2{0, 1.5f}, f.b}, 0, [&](V2 o, unsigned char* k) {
            const float seite = std::clamp(std::min(o.x - f.a.x, f.b.x - o.x) / 1.6f, 0.f, 1.f), wie = (o.z - f.a.z + 1.5f) / (f.b.z - f.a.z + 3);
            k[0] = std::min(k[0], (unsigned char)(std::clamp(1 - (1 - wie) * seite, 0.f, 1.f) * 255));
        });
    lvBasis.clear();
    if (std::any_of(p.kampf.begin(), p.kampf.end(), [](auto& k) { return k.spiel == SA::Eimer || k.spiel == SA::Frost; })) lvBasis = karte, lvA = a, lvPx = px, lvBx = bx, lvBz = bz, lvStand[0] = lvStand[1] = -1;
}
static const char* glutTeil(const std::string& n, uint32_t art) {  // was am Glutberg an derselben Stelle steht
    if (n == "palme" || n == "palme2") return art % 3 == 0 ? "gl_baum_kahl" : art % 3 == 1 ? "gl_baum" : "gl_fels";
    if (n == "duenengras") return art % 3 ? "gl_gras" : "gl_pilz";
    if (n == "seefels") return "gl_turmfels";
    if (n == "sonnenschirm") return "gl_laterne";
    if (n == "treibholz" || n == "strandstein") return art % 2 ? "gl_stein" : "gl_kristall";
    return n == "seestern" || n == "muscheln" ? "gl_gras" : "gl_stein";
}
// Palmen, Gras und Strandgut. setz(Name, x, z, Drehung, Größe, Höhe)
template <class S, class G>
static void strandKulisse(const LevelPlan& p, V2 a, V2 b, Zufall& z, S setzen, G geh) {
    const auto L = strandLand(p);
    std::vector<Flaeche> spalten;
    for (auto& k : p.kampf)
        if (k.spiel == SA::Flucht) spalten = fuSpalten(k.f);
    for (auto& k : p.kampf)
        if (k.spiel == SA::Eimer)
            for (auto [von, breit] : {std::pair{EI_G1, EI_GRABEN}, {EI_G2, EI_GRABEN}, {EI_STROM, eiBreit(3)}}) spalten.push_back({{k.f.a.x + von, 0}, {k.f.a.x + von + breit, 1}});
    auto setz = [&](const char* n, float x, float y, float dreh, float s, float hoch) {
        if (x > p.wuesteAb - 1) return;  // dort setzt wuesteKulisse
        const bool glut = p.glut || x > p.glutAb;
        if (glut && std::any_of(spalten.begin(), spalten.end(), [&](auto& q) { return fabsf(x - q.mitte().x) < q.halb().x + 1.1f; })) return;
        setzen(glut ? glutTeil(n, uint32_t(fabsf(x * 7.3f + y * 3.1f))) : n, x, y, dreh, s, hoch);
    };
    auto verdeckt = [&](float x, float y, float hoch) {
        for (float d = 0; d < hoch; d += .8f)
            if (geh(x, y - d, d < 1 ? 1.1f : .3f)) return true;
        return false;
    };
    for (int i = 0, n = int((b.x - a.x) * (b.z - a.z) * .06f); i < n; i++) {
        const float x = z.f(a.x + 1, b.x - 1), y = z.f(a.z + 1, b.z - 1), w = z.f(0, 6), s = z.f(.85f, 1.25f), d = landTiefe(L, {x, y});
        const uint32_t art = z.n() % 20;
        if (!geh(x, y, 13) || geh(x, y, 1.1f)) continue;
        if (d < -2.2f && art < 2 && !verdeckt(x, y, 3.2f)) setz("seefels", x, y, w, s, -.1f);
        if (d < .9f) continue;
        if (art < 7) {
            if (!verdeckt(x, y, 6.4f)) setz(i % 3 ? "palme" : "palme2", x, y, w, s * 1.1f, 0.f);
        } else if (art < 14)
            setz("duenengras", x, y, w, s * 1.2f, 0.f);
        else if (art < 16)
            setz("strandstein", x, y, w, s, 0.f);
        else if (art < 17)
            setz("treibholz", x, y, w, s, 0.f);
        else if (art < 18 && !verdeckt(x, y, 4.2f))
            setz("sonnenschirm", x, y, w, 1.1f, 0.f);
        else
            setz(art == 18 ? "seestern" : "muscheln", x, y, w, 1.2f, 0.f);
    }
    for (auto& f : p.boden)  // Rand der Wege: Gras und Steine, wo Land weitergeht
        for (int s = 0; s < 4; s++) {
            const bool quer = s < 2;
            for (float t = (quer ? f.a.x : f.a.z) + .5f; t < (quer ? f.b.x : f.b.z); t += 1.9f) {
                const float o = t + z.f(-.4f, .4f), x = quer ? o : s == 2 ? f.a.x - .8f : f.b.x + .8f, y = !quer ? o : s == 0 ? f.a.z - .8f : f.b.z + .8f, w = z.f(0, 6), g = z.f(.75f, 1.05f);
                const uint32_t art = z.n() % 8;
                if (geh(x, y, .5f) || landTiefe(L, {x, y}) < .5f || (s == 0 && art > 3)) continue;
                setz(art < 5 ? "duenengras" : art < 6 ? "strandstein" : art < 7 ? "seestern" : "muscheln", x, y, w, s == 1 ? g * .8f : g, 0.f);
            }
        }
    for (auto& f : p.boden)
        for (int i = 0, n = int((f.b.x - f.a.x) * (f.b.z - f.a.z) * .02f); i < n; i++) {  // flache Muscheln, auch wo man geht
            const V2 o{z.f(f.a.x, f.b.x), z.f(f.a.z, f.b.z)};
            const float w = z.f(0, 6);
            const bool stein = z.n() % 2;
            if (landTiefe(L, o) > .8f && std::none_of(p.steg.begin(), p.steg.end(), [&](auto& s) { return s.drin(o, -.6f); })) setz(stein ? "seestern" : "muscheln", o.x, o.z, w, .8f, -.03f);
        }
    for (auto& f : p.steg) {
        const int nx = std::max(1, int((f.b.x - f.a.x) / 2 + .5f)), nz = std::max(1, int(f.b.z - f.a.z + .5f));
        const float dx = (f.b.x - f.a.x) / nx, dz = (f.b.z - f.a.z) / nz;
        for (int i = 0; i < nx; i++)
            for (int k = 0; k < nz; k++) setz("steg", f.a.x + (i + .5f) * dx, f.a.z + (k + .5f) * dz, 0, 1.f, -.02f);
        for (float q : {f.a.z - .12f, f.b.z + .12f})
            for (int i = 0; i <= nx; i++) {
                const float x = f.a.x + i * dx;
                const bool frei = !geh(x, q + (q > f.mitte().z ? .5f : -.5f), 0) || landTiefe(L, {x, q}) < 0;
                if (!frei) continue;
                if (i % 2 == 0) setz("steg_pfosten", x, q, 0, 1.f, 0.f);
                if (i < nx && !geh(x + dx, q + (q > f.mitte().z ? .5f : -.5f), 0)) setz("steg_tau", x + dx / 2, q, 0, 1.f, i % 2 ? 0.f : 0.f);
            }
    }
}
// Für das Farbprogramm: wie weit die Welle ist, wie hoch das Wasser steht, wie weit das Meer zurückweicht, wie viel Schaum
static void strandFlut(const Welt* w, float* f) {
    f[0] = 0, f[1] = 0, f[2] = 0, f[3] = 0;
    if (w && tiTief > 0) return void(f[1] = -tiTief);
    if (w && sfSegelt(*w)) return void(f[2] = -9);  // auf See: ringsum tiefes Wasser
    if (!w || !w->flutDa()) return;
    float wie = 0;
    switch (w->flutPhase(&wie)) {
        case FP::Warnt: f[2] = 1.1f * wie * (2 - wie); break;
        case FP::Trifft: f[0] = wie, f[1] = 1, f[2] = 1.1f * std::max(0.f, 1 - wie * 5), f[3] = 1; break;
        case FP::Ruht: f[0] = 1, f[1] = w->flutUhr > w->flutRunde() ? std::max(0.f, 1 - wie * 3.5f) : 0; break;  // läuft ab
    }
}
static float flHoch(const Welt& w) {  // so hoch schwimmt das Floß. Nach zu vielen Rumsern sinkt es, mit allen darauf
    const auto& s = w.floss;
    return .04f + .035f * sinf(w.takt * .05f) + (w.flLaeuft() ? s.hoch - (s.sinkt ? .8f * std::max(0.f, float(s.sinkt - 30) / 80) : 0) : 0);
}
static bool plNass(const Welt& w, int i) { return w.plLaeuft() && w.planken.faellt[size_t(i)] > 0; }
static float strandDeck(const Welt& w, int i) {  // so viel höher stehen die Helden
    if (w.flLaeuft() && w.spiel.t > 0) return flHoch(w) + .13f - .075f * w.floss.neigt * (w.sp[size_t(i)].pos.z - w.flOrt(w.floss.o).z);
    return w.plLaeuft() ? plDeckHoch[i] : 0;
}
static float strandGrund(const Welt& w, int i) {  // so hoch liegt der Boden genau unter ihm, für seinen Schatten: Planke, Floß, Steg
    if (w.flLaeuft() && w.spiel.t > 0) return strandDeck(w, i) + .03f;
    if (w.plLaeuft())
        if (const int k = w.plAuf(w.plO(i), .1f); k >= 0) return .215f - .19f * w.planken.p[size_t(k)].last;
    return w.plan.strand && w.aufSteg(w.sp[size_t(i)].pos, 0) ? .03f : 0;
}
static void strandTier(const Welt& w, int i) {
    const auto& g = w.ge[i];
    const float dreh = atan2f(g.blick.x, g.blick.z), T = w.takt, t = schritt[4 + i] * .7f + i;
    const auto ton = toenung(g);
    const bool laeuft = rennt(g) && g.eis <= 0, wirr = g.z == GZ::Betaeubt;
    const float an = g.z == GZ::Ansage ? std::min(1.f, float(g.t) / g.dauer) : 0, da = (entsteht(g) ? std::min(1.f, .25f + g.t / 45.f) : 1) * (g.blitz > 0 ? 1 + .13f * sinf(g.blitz * .39f) : 1);
    if (g.art == Art::Krabbe) {
        const bool haelt = g.jagt >= 0;
        const float hub = laeuft ? .09f * fabsf(sinf(t * 1.6f)) : 0;
        krabbeLage(g.pos, hub, dreh, 1.1f * da, haelt ? .25f + .12f * sinf(T * .5f) : g.z == GZ::Ansage ? (g.t < g.dauer - 8 ? an * 1.1f : .1f) : wirr ? -.3f : .18f + .12f * sinf(T * .1f + i), haelt || (g.z == GZ::Ansage && g.t >= g.dauer - 8) ? 1.f : 0, ton,
                   laeuft ? .1f * sinf(t * 1.6f) : wirr ? .16f * sinf(g.t * .2f) : haelt ? .05f * sinf(T * .6f) : 0);
        return;
    }
    if (unten(g)) {  // nur ein wandernder Sandhügel, vor dem Auftauchen bebt er
        auto& l = stelle(T_SANDHUEGEL, g.pos, g.z == GZ::Ansage ? .05f * sinf(T * 1.3f) : .03f * sinf(T * .3f), dreh, (1.05f + .55f * an) * da, 0, ton.c, g.z == GZ::Ansage ? ton.s : 0);
        l.form[1] = .85f + .15f * sinf(T * .23f + i) + .5f * an;
        return;
    }
    stelle(T_SANDLOCH, g.pos, 0, 0, 1.1f * da);
    const float hoch = g.z == GZ::Pause ? std::min(1.f, float(g.t) / 7) : 1, springt = g.z == GZ::Pause && g.t < 22 ? .55f * sinf(PI * float(g.t) / 22) : 0;
    auto& l = stelle(T_BUDDLER, g.pos, -1.05f * (1 - hoch) + springt - .12f, dreh, 1.2f * da, 0, ton.c, ton.s);
    if (wirr) l.form[3] = .16f * sinf(g.t * .2f);
    else l.form[1] = 1 + .04f * sinf(T * .2f);
}
static void strandBild(const Welt& w) {
    if (!w.plan.strand) return;
    const float T = w.takt;
    float wie = 0;
    if (w.flutDa() && w.flutPhase(&wie) == FP::Trifft)
        for (auto& f : w.plan.watt) {
            const float z = w.flutFront(f, wie), hoch = std::min(1.f, std::min(wie * 6, (1 - wie) * 5));
            for (float x = f.a.x + .9f; x < f.b.x - .3f; x += 1.7f)
                if (imBlick({x, z}, 30) && !w.aufSteg({x, z}, -.6f)) stelle(T_SCHAUMWALZE, {x, z + .12f * sinf(x * 1.7f + T * .11f)}, -.35f + .37f * hoch, 0, 1.05f, .22f * sinf(T * .3f + x)).form[1] = .9f + .5f * hoch + .1f * sinf(x * 2.3f + T * .17f);
        }
    if (const int platz = plPlatz(w); platz >= 0) {
        const auto& f = w.plan.kampf[size_t(platz)].f;
        const auto& s = w.planken;
        const V2 null{f.a.x, f.mitte().z};
        for (size_t k = 0; k < s.p.size(); k++) {
            const auto& q = s.p[k];
            const V2 o = null + q.o;
            if (!imBlick(o, 32)) continue;
            const float wippt = q.treibt ? .025f * sinf(T * .05f + float(k) * 1.7f) : 0, taucht = q.weg ? .6f * std::min(1.f, (1 - q.last) * 4) * std::min(1.f, q.last * 6) : 0;
            const float knarrt = q.last > .6f && !q.weg ? .05f * sinf(T * .9f) : 0, y = .2f - .19f * (q.weg ? 1 : q.last) - taucht + wippt;
            if (q.rollt > 0) {  // dicke Fässer dicht an dicht, oben drehen sie sich nach hinten
                constexpr float R = .62f;
                for (int n = 0; n < 4; n++) {
                    auto& l = stelle(T_TREIBFASS, o + V2{(float(n) - 1.5f) * .95f, 0}, .2f - R, 0, 1);
                    l.form[0] = l.form[1] = R, l.form[2] = q.halb.z * 2, l.form[3] = fmodf(float(s.t) / TAKT * q.rollt / R + float(n) * .5f, 2 * PI);
                }
                continue;
            }
            for (float teil : {-.5f, .5f}) {  // aus zwei Stücken, sonst werden die Bretter zu breit
                auto& l = stelle(T_PLANKE, o + V2{teil * q.halb.x, 0}, y, 0, 1, knarrt, {255, 120, 90, 255}, q.last > .6f && !q.weg ? .25f + .2f * sinf(T * .4f) : 0);
                l.form[0] = q.halb.x * 1.02f, l.form[2] = q.halb.z * 2, l.form[3] = q.treibt ? .02f * sinf(T * .04f + float(k)) : 0;
            }
            if (!q.treibt && !q.sinkt)  // Diese stehen fest: ein Pfosten an jeder Ecke
                for (float u : {-1.f, 1.f})
                    for (float v : {-1.f, 1.f}) stelle(T_ST_PFOSTEN, o + V2{u * (q.halb.x - .02f), v * (q.halb.z - .02f)}, 0, 0, 1);
            if (q.muschel == 1 && !q.weg) stelle(T_GLUEH_MUSCHEL, o, .28f - .19f * q.last + .07f * sinf(T * .09f + float(k)), T * .025f + float(k), 1.05f, 0, {255, 250, 200, 255}, .15f + .15f * sinf(T * .1f));
        }
        for (int n = 0; n <= w.plan.kampf[size_t(platz)].teile(); n++)  // Holz am Ufer: bis hierher kann man gehen
            for (float x : {float(n) * PL_RUNDE + .42f, float(n) * PL_RUNDE + PL_UFER - .42f})
                for (int k = 0; k < 4; k++)
                    if (const V2 o = null + V2{x, (float(k) - 1.5f) * 3.6f}; ((x < float(n) * PL_RUNDE + 1) ? n > 0 : n < w.plan.kampf[size_t(platz)].teile()) && imBlick(o, 32)) {
                        auto& l = stelle(T_PLANKE, o, .1f, 0, 1);
                        l.form[0] = .84f, l.form[2] = 3.55f, l.form[3] = 0;
                    }
    }
    if (const int platz = flPlatz(w); platz >= 0) {
        const auto& f = w.plan.kampf[size_t(platz)].f;
        const auto& s = w.floss;
        const V2 null{f.a.x, f.mitte().z};
        const bool an = w.spiel.art == SA::Floss && w.kampf == platz, danach = !an && (w.kampfZahl > platz || s.fertig);
        const V2 o = null + (an ? s.o : danach ? V2{f.b.x - f.a.x - 7, 0} : V2{FL_AB, 0});
        if (imBlick(o, 40)) {
            const float y = flHoch(w), k = an ? .075f * s.neigt : 0, r = an && s.rumst ? .05f * sinf(float(s.rumst) * .5f) * float(s.rumst) / 60 : .012f * sinf(T * .045f);
            stelle(T_FLOSS, o, y, 0, 1, k).form[3] = r;
            const V2 m = o + V2{-3.f, -1.9f};
            stelle(T_FLOSS_MAST, m, y + .1f + k * 1.9f, 0, 1, k).form[3] = r;
            auto& l = stelle(T_FLOSS_WIMPEL, m + V2{.08f, 0}, y + 2.42f, .25f * sinf(T * .09f) + PI * (an ? 1 : 0), 1, 0);
            l.form[1] = 1 + .15f * sinf(T * .2f);
            for (auto& c : s.krabbe)
                if (c.z && an) {
                    const float u = std::min(1.f, float(c.t) / 40), aussen = c.o.z > 0 ? 1.f : -1.f;
                    const V2 p = o + c.o + V2{0, c.z == 1 ? aussen * .9f * (1 - u) : c.z == 3 ? aussen * 3.f * u : 0};
                    const float h = c.z == 1 ? -.6f + (y + .75f) * u : c.z == 3 ? y + .1f + 2.4f * u - 4 * u * u : y + .12f;
                    if (c.z == 3 && c.klaut) stelle(T_BOJENGLOCKE, p, h + .75f, u * 5, 1.1f, 0, GOLDGELB, .2f);
                    krabbeLage(p, h, aussen > 0 ? PI : 0, .82f, c.z == 3 ? 1.f : .35f + .35f * sinf(T * .12f), 0, {WHITE, 0}, c.z == 3 ? u * 7 : .06f * sinf(T * .2f));
                }
        }
        for (auto& d : s.dinge) {
            const V2 q = null + d.o;
            if (!an || !imBlick(q, 42)) continue;
            const float u = d.weg ? float(d.t) / 30 : 0, wogt = .05f * sinf(T * .06f + d.o.x);
            if (d.art == 0)
                stelle(T_SEEFELS, q, -.15f - std::min(1.6f, u * .55f), d.o.x, 1.15f, 0).form[3] = d.weg ? .2f * sinf(d.t * .5f) * std::max(0.f, 1 - u * .6f) : 0;
            else if (d.art == 1 && u < 1) {
                if (!d.weg) stelle(T_BOJE, q, wogt - .05f, d.o.x, .95f, .07f * sinf(T * .05f + d.o.z));
                stelle(T_BOJENGLOCKE, q, 1.05f + wogt + u * 2.2f, u * 9, 1.35f * (1 - u * u), 0, GOLDGELB, .1f + .15f * sinf(T * .1f + d.o.x)).form[3] = .45f * sinf(T * .09f + d.o.x);
            } else if (d.art == 3 && u < 2.4f) {  // hängt am Ballon. Geholt: Die Glocke wirbelt, der Ballon steigt davon
                const float hub = .08f * sinf(T * .05f + d.o.x * 2);
                if (u < 1) stelle(T_BOJENGLOCKE, q, FL_BALLON + hub + u * 1.2f, u * 9, 1.55f * (1 - u * u), 0, GOLDGELB, .15f + .2f * sinf(T * .1f)).form[3] = .4f * sinf(T * .09f + d.o.x);
                stelle(T_JU_BALLON, q, FL_BALLON + 1.25f + hub + u * u * 2.6f, .3f * sinf(T * .02f + d.o.x), 1.7f - .4f * u, .05f * sinf(T * .04f), {250, 110, 170, 255}, .85f);
            }
        }
        if (an && s.fertig && s.fertig < 150) {  // die große Welle schiebt von hinten
            const float u = float(s.fertig) / 150, gr = 2.6f * sinf(PI * std::min(1.f, u * 1.15f));
            for (int k = -3; k <= 3; k++) {
                auto& l = stelle(T_SCHAUMWALZE, o + V2{-4.6f - .3f * std::abs(k), k * 2.f}, s.hoch * .55f - .4f, PI / 2, 1.25f);
                l.form[1] = .6f + 2 * gr, l.form[2] = 1 + gr;
            }
        }
    }
}
static void strandBoden(const Welt& w) {
    if (!w.plan.strand) return;
    const float T = w.takt;
    float wie = 0;
    if (w.flutDa() && w.flutPhase(&wie) == FP::Warnt)  // Pfeile zeigen, wohin sie gleich läuft
        for (auto& f : w.plan.watt)
            for (float x = f.a.x + 1.6f; x < f.b.x - 1; x += 2.8f)
                for (int k = 0; k < 3; k++) {
                    const float z = f.a.z + .6f + (f.b.z - f.a.z - 1.6f) * (float(k) + fmodf(T * .02f, 1.f)) / 3;
                    if (!imBlick({x, z}, 26) || w.aufSteg({x, z}, -.5f)) continue;
                    const Color c = mitA({255, 255, 255, 255}, .75f * std::min(1.f, wie * 4) * std::min(1.f, (f.b.z - z) * .8f));
                    for (float q : {-1.f, 1.f}) viereck({x, z + .5f}, {x, z + .22f}, {x + q * .5f, z - .24f}, {x + q * .5f, z + .04f}, .05f, c);
                }
    if (w.plLaeuft()) {  // heller Rand um jede Planke. Fliegt einer darüber, leuchtet sie
        const auto& s = w.planken;
        auto rahmen = [&](V2 a, V2 b, float y, float d, Color c) {
            viereck({a.x, a.z}, {b.x, a.z}, {b.x, a.z + d}, {a.x, a.z + d}, y, c), viereck({a.x, b.z - d}, {b.x, b.z - d}, {b.x, b.z}, {a.x, b.z}, y, c);
            viereck({a.x, a.z}, {a.x + d, a.z}, {a.x + d, b.z}, {a.x, b.z}, y, c), viereck({b.x - d, a.z}, {b.x, a.z}, {b.x, b.z}, {b.x - d, b.z}, y, c);
        };
        std::array<int, 4> unter{-1, -1, -1, -1};
        for (int i = 0; i < 4; i++)
            if (w.sp[size_t(i)].aktiv && w.sp[size_t(i)].z == SZ::Luft && !s.faellt[size_t(i)]) unter[size_t(i)] = w.plAuf(w.plO(i), .35f);
        for (size_t k = 0; k < s.p.size(); k++) {
            const auto& q = s.p[k];
            if (q.weg || !imBlick(w.plOrt(q.o), 32)) continue;
            const bool hell = std::find(unter.begin(), unter.end(), int(k)) != unter.end();
            const Color c = q.last > .6f ? Color{255, 90, 80, 255} : hell ? GOLDGELB : Color{255, 250, 232, 255};
            rahmen(w.plOrt(q.o - q.halb), w.plOrt(q.o + q.halb), .245f - .19f * q.last, hell ? .2f : .12f, c);
        }
    }
    if (const int platz = flPlatz(w); platz >= 0 && w.flLaeuft()) {
        const auto& s = w.floss;
        for (auto& d : s.dinge) {
            const V2 q = w.flOrt(d.o);
            if (d.art == 3 && !d.weg && imBlick(q, 42)) {  // ihr Schatten: genau dort muss einer springen. Über dem Deck leuchtet der Ring
                const V2 r = d.o - s.o;
                const bool deck = std::fabs(r.x) < FL_HX && std::fabs(r.z) < FL_HZ;
                const float y = deck ? flHoch(w) + .2f : .05f, h = .5f + .5f * sinf(T * .14f);
                kreis(q, y, .42f, {20, 40, 60, 120}, .4f, 1);
                if (deck) kreis(q, y + .01f, 1.35f + .1f * h, mitA(GOLDGELB, .55f + .45f * h), .14f, .2f);
            }
            if (d.art != 2 || !imBlick(q, 42)) continue;
            for (int arm = 0; arm < 3; arm++)  // Strudel: drei Schaumarme drehen sich nach innen
                for (int k = 0; k < 14; k++) {
                    auto bei = [&](float n, float r) { const float a = arm * 2.094f + n * .3f - T * .07f; return q + V2{cosf(a), sinf(a)} * (r + 2.9f * (1 - n / 15)); };
                    viereck(bei(float(k), -.14f), bei(float(k), .14f), bei(float(k + 1), .12f), bei(float(k + 1), -.12f), .04f, mitA(SCHAUM, .35f + .045f * float(k)));
                }
            kreis(q, .035f, .55f, {30, 84, 130, 200}, .3f, .8f);
        }
        if (!s.fertig && !s.sinkt && w.wellenPause <= 0) {  // dort fährt es gleich entlang. Rot: So rumst es
            float rot = 99;
            for (float t = .1f; t < 2.6f; t += .1f)
                if (w.flFels(w.flWeg(t))) { rot = t; break; }
            const float lauf = fmodf(T / 24, 1.f);
            for (int k = 0; k < 6; k++) {
                const float t = .32f * (float(k) + lauf) + .1f;
                const V2 m = w.flWeg(t), v = norm(w.flWeg(t + .1f) - m), q{-v.z, v.x}, o = w.flOrt(m) + V2{FL_HX + .7f, 0};
                const float da = std::min(1.f, (float(k) + lauf) * 1.5f) * std::min(1.f, (6 - float(k) - lauf) * .8f);
                const Color c = mitA(rot < 50 ? Color{255, 84, 74, 255} : Color{255, 255, 255, 255}, .92f * da);
                for (float u : {-1.f, 1.f}) viereck(o + v * .55f, o + v * .12f, o + q * (u * .95f) - v * .45f, o + q * (u * .95f) - v * .02f, .07f, c);
            }
        }
    }
}
static void strandTakt(const Welt& w) {
    if (!w.plan.strand) return;
    for (int i = 0; i < 4; i++) {
        float will = 0;
        if (w.plLaeuft() && w.sp[size_t(i)].aktiv)
            if (const int k = w.plAuf(w.plO(i), .1f); k >= 0) will = .2f - .19f * w.planken.p[size_t(k)].last;
        plDeckHoch[i] += (will - plDeckHoch[i]) * .3f;
    }
    if (w.flutDa() && w.takt % 3 == 0) {
        float wie = 0;
        if (w.flutPhase(&wie) == FP::Trifft)
            for (auto& f : w.plan.watt)
                if (const V2 o{f.a.x + zf() * (f.b.x - f.a.x), w.flutFront(f, wie)}; imBlick(o, 22)) plus(FA::Staub, o, .4f, .35f + .3f * zf(), 20, SCHAUM, {0, .05f, .03f}, zf() * 360);
    }
    if (w.flLaeuft() && !w.floss.sinkt) {
        const auto& s = w.floss;
        if (w.takt % 3 == 0 && !s.fertig)  // Kielwasser von beiden Ecken: So sieht man, woher es kommt
            for (float u : {-1.f, 1.f}) plus(FA::Staub, w.flOrt(s.o) + V2{-3.6f, u * 2.1f}, .06f, .55f + .3f * zf(), 70, mitA(SCHAUM, .85f), {0, 0, u * .008f}, zf() * 360);
        if (s.fertig && s.fertig < 150 && w.takt % 2 == 0) plus(FA::Staub, w.flOrt(s.o) + V2{-4 + zf(), (zf() - .5f) * 9}, s.hoch + .4f, .7f + .6f * zf(), 30, SCHAUM, {.03f, .06f, 0}, zf() * 360);
    }
    for (auto& g : w.ge)
        if (g.lebt && unten(g) && w.takt % 7 == 0 && imBlick(g.pos)) plus(FA::Staub, g.pos + V2{(zf() - .5f) * .8f, (zf() - .5f) * .8f}, .15f, .3f + .25f * zf(), 22, SANDSTAUB, {0, .02f, 0}, zf() * 360);
}
static void strandKamera(const Welt& w, V2& ziel, float& weit) {
    if (w.spiel.art == SA::Planken) {
        float l = 1e9f, r = -1e9f;
        for (int i = 0; i < 4; i++)
            if (w.sp[size_t(i)].aktiv) l = std::min(l, w.sp[size_t(i)].pos.x), r = std::max(r, w.sp[size_t(i)].pos.x);
        ziel = {(l + r) * .5f + 3.2f, w.feldMitte().z + .2f}, weit = 31 + std::max(0.f, r - l - 8) * .8f;
    }
    if (w.spiel.art == SA::Floss) {
        const auto& s = w.floss;
        ziel = w.flOrt({s.o.x + (s.fertig ? 2.f : 6.f), s.o.z * .35f}), weit = s.fertig ? 34 : 38;
    }
}
static void strandZeichen(const Welt& w) {
    if (w.wellenPause > 0 || w.wahlZeit || (bannerZeit > 0 && bannerOben)) return;
    if (w.plLaeuft() && !w.planken.fertig) {
        const auto& s = w.planken;
        viewText(TextFormat("Strecke %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
        viewText(TextFormat("Muscheln %d von %d", s.hat, s.alle), 150, 48, 24, WHITE, 1);
    }
    if (w.flLaeuft() && !w.floss.fertig) {
        const auto& s = w.floss;
        viewText(TextFormat("Strecke %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
        viewText(TextFormat("Glocken %d von %d", s.glocken, s.alle), 150, 48, 24, WHITE, 1);
        const float weg = std::clamp((s.o.x - FL_AB - float(w.spiel.runde - 1) * FL_RUNDE) / FL_RUNDE, 0.f, 1.f);
        kuStand(weg, {130, 220, 255, 255}, 150, 82, 200);
        if (const int noch = w.flNoch(); !s.sinkt) viewText(noch > 1 ? TextFormat("Noch %d Rumser", noch) : "Noch ein Rumser!", 150, 100, 24, noch > 1 ? WHITE : Color{255, 150, 120, 255}, 1);
    }
}
static bool strandZeile(const Welt& w) {
    const bool viele = w.spielerzahl() > 1;
    if (w.spiel.art == SA::Planken) {
        const auto& s = w.planken;
        int da = 0, alle = 0;
        for (int i = 0; i < 4 && w.kampf >= 0; i++)
            if (w.sp[size_t(i)].aktiv) alle++, da += w.plO(i).x > float(w.spiel.runde) * PL_RUNDE - .1f;
        viewText(s.fertig                       ? "Alle drüben!"
                 : w.wellenPause > 0            ? "Plankenhüpfen"
                 : da && da < alle              ? TextFormat("%d von %d sind drüben. Wartet auf die anderen!", da, alle)
                 : w.spiel.runde == 1           ? viele ? "An der Kante bleibt ihr stehen. Mit B hinüber!" : "An der Kante bleibst du stehen. Mit B hinüber!"
                 : w.spiel.runde == 2           ? viele ? "Diese Planken treiben: Wartet, bis eine vor euch liegt!" : "Diese Planken treiben: Warte, bis eine vor dir liegt!"
                 : w.spiel.runde == 3           ? viele ? "Die Walzen rollen euch zurück: Lauft dagegen an!" : "Die Walzen rollen dich zurück: Lauf dagegen an!"
                                                : viele ? "Diese Planken sinken: Bleibt nicht lange stehen!" : "Diese Planken sinken: Bleib nicht lange stehen!",
                 640, 8, 30, WHITE, 1);
        return true;
    }
    if (w.spiel.art != SA::Floss) return false;
    const auto& s = w.floss;
    const bool ballon = std::any_of(s.dinge.begin(), s.dinge.end(), [&](auto& d) { return d.art == 3 && !d.weg && std::fabs(d.o.x - s.o.x - 4) < 9; });
    const bool krabbe = std::any_of(s.krabbe.begin(), s.krabbe.end(), [](auto& k) { return k.z == 1 || k.z == 2; });
    viewText(s.fertig > 150               ? "Gelandet!"
             : s.fertig                   ? "Festhalten! Juhuuu!"
             : w.wellenPause > 0          ? "Floßfahrt"
             : s.sinkt                    ? "Zu viele Rumser! Noch einmal"
             : krabbe                     ? viele ? "Die Krabbe will eine Glocke klauen: Haut sie mit A hinunter!" : "Die Krabbe will eine Glocke klauen: Hau sie mit A hinunter!"
             : ballon                     ? viele ? "Fahrt unter den Ballon und springt nach der Glocke!" : "Fahr unter den Ballon und spring nach der Glocke!"
             : viele                      ? "Stick hoch oder runter: Alle zusammen lenken das Floß!"
                                          : "Stick hoch oder runter: So lenkst du das Floß!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool strandEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto platsch = [&](float gr) { ringsum(FA::Staub, o, .2f, 9, .7f * gr, 30, SCHAUM, .07f, .09f), ringsum(FA::Funke, o, .3f, 7, .3f, 26, NASS, .08f, .13f), plus(FA::Ring, o, .06f, 1.9f * gr, 26, SCHAUM); };
    switch (e.art) {
        case EA::FlutWarnt:
            if (!w.gegnerzahl()) melden("Es rauscht! Gleich kommt eine Welle", NASS, 70);
            return true;
        case EA::FlutTrifft:
            platsch(.8f);
            if (e.wert >= 0) sagtEinmal("Huiii!", o, NASS);
            return true;
        case EA::FlutGehuepft:
            plus(FA::Ring, o, .1f, 1.2f, 16, GOLDGELB), sagtEinmal("Hopp!", o, GOLDGELB);
            return true;
        case EA::KrabbePackt:
            wackel = std::max(wackel, .15f), sagtEinmal("Zwick!", o, {255, 150, 120, 255});
            plus(FA::Ring, o, .4f, 1.3f, 14, {255, 150, 120, 255});
            return true;
        case EA::BuddlerWarnt:
            ringsum(FA::Staub, o, .2f, 6, .5f, 26, SANDSTAUB, .05f, .05f);
            return true;
        case EA::BuddlerHoch:
            ringsum(FA::Staub, o, .3f, 14, .9f, 34, SANDSTAUB, .09f, .11f), wackel = std::max(wackel, .15f);
            return true;
        case EA::BuddlerBums:
            sagtEinmal("Bong! Holz!", o, GOLDGELB), ringsum(FA::Stern, o, 1.1f, 6, .4f, 30, WHITE, .06f, .06f);
            return true;
        case EA::PlPlatsch:
            platsch(1.2f), sagtEinmal(e.nach.x > 0 ? "Wir holen dich!" : "Platsch!", o, NASS);
            return true;
        case EA::PlDa:
            plus(FA::Ring, o, .3f, 1.4f, 16, SPF[i]);
            return true;
        case EA::PlMuschel:
            ringsum(FA::Stern, o, .8f, 6, .4f, 30, GOLDGELB, .06f, .07f), sagtEinmal(e.nach.x >= e.nach.z ? "Alle Muscheln!" : "Muschel!", o, GOLDGELB);
            return true;
        case EA::PlSinkt:
        case EA::PlAuf:
            ringsum(FA::Staub, o, .1f, 7, .5f, 24, SCHAUM, .05f, .03f);
            return true;
        case EA::PlRunde:
        case EA::FlRunde:
            melden(int(e.wert) < w.teile() ? "Geschafft! Jetzt wird es wilder" : "Letzte Strecke!", GOLDGELB, 100);
            return true;
        case EA::PlKnapp:
            melden("Schnell, die Flut kommt!", {255, 150, 120, 255}, 90);
            return true;
        case EA::PlNochmal:
            melden("Die Flut war schneller. Noch einmal!", NASS, 110), wackel = std::max(wackel, .3f);
            return true;
        case EA::PlFertig:
            for (int k = 0; k < 4; k++) ringsum(FA::Stern, o + V2{w.feldHalb().x - 3, -4.f + 2.6f * k}, 1.5f, 6, .45f, 40, GOLDGELB, .08f, .1f);
            melden(w.planken.hat >= w.planken.alle ? "Und alle Muscheln eingesammelt!" : "Alle sind drüben!", GOLDGELB, 130);
            return true;
        case EA::FlRumst:
            wackel = std::max(wackel, .5f), platsch(1.4f), sagtEinmal("Rums!", o, {255, 170, 150, 255});
            return true;
        case EA::FlGlocke:
            if (e.nach.x > 0) ringsum(FA::Stern, o, 2.4f, 10, .5f, 36, GOLDGELB, .08f, .08f), sagtEinmal("Geschnappt!", o, GOLDGELB);
            ringsum(FA::Stern, o, 1.2f, 6, .4f, 30, GOLDGELB, .06f, .08f), plus(FA::Ring, o, 1.f, 1.6f, 18, GOLDGELB);
            return true;
        case EA::FlStrudel:
            sagtEinmal("Ein Strudel zieht!", o, NASS);
            return true;
        case EA::FlKrabbe:
            platsch(.6f);
            return true;
        case EA::FlKrabbeWeg:
            platsch(.6f), sagtEinmal("Und tschüss!", o, WHITE);
            return true;
        case EA::FlKrabbeKlaut:
            platsch(.6f), sagtEinmal(e.wert > 0 ? "Glocke geklaut!" : "Nichts da? Tschüss!", o, {255, 150, 120, 255});
            return true;
        case EA::FlSinkt:
            melden("Oje, zu viele Rumser!", {255, 150, 120, 255}, 100), platsch(2);
            return true;
        case EA::FlNochmal:
            melden("Noch einmal, jetzt mit mehr Platz!", GOLDGELB, 110);
            return true;
        case EA::FlWelle:
            melden(w.floss.glocken >= w.floss.alle ? "Alle Glocken! Und jetzt festhalten!" : "Eine Riesenwelle! Festhalten!", w.floss.glocken >= w.floss.alle ? GOLDGELB : NASS, 130), wackel = std::max(wackel, .4f);
            return true;
        case EA::FlLandet:
            wackel = std::max(wackel, .5f), platsch(2.2f), ringsum(FA::Staub, o + V2{3, 0}, .3f, 14, 1.1f, 40, SANDSTAUB, .1f, .07f);
            return true;
        default:
            return false;
    }
}
