// 6-2: Eimerkette und Kalte Füße. Das Raster aus Stein und Lava liegt in der Bodenkarte, F_GLUT malt daraus Ufer, Glut und Eis.
// Regeln in src/sim/kruste.cpp, eimer.cpp und frost.cpp. Wird von glut.h eingebunden
static void glBrocken(V2 o, float y, int n, int was, float gr);  // glut.h
static const Color WASSER{110, 206, 250, 255}, EISHELL{190, 238, 255, 255}, GEIST{226, 120, 232, 255}, GEISTDUNKEL{96, 40, 130, 255};
static int lvNahm[4] = {}, lvWarf[4] = {}, lvGoss[4] = {}, lvPuste[4] = {};  // so oft klappte es schon, danach kommt kein Hinweis mehr
static int eiPlatz(const Welt& w) { return spielPlatz(w, SA::Eimer); }
static int frPlatz(const Welt& w) { return spielPlatz(w, SA::Frost); }
static V2 lvPunkt(const Welt& w, int platz, V2 o) {
    const auto& f = w.plan.kampf[size_t(platz)].f;
    return V2{f.a.x, f.mitte().z} + o;
}
// Vor dem Spiel liegt dort Lava wie in Runde 1, danach bleibt nur, was der Weg braucht
static Kruste lvRuhe(SA was, bool danach) {
    Kruste kr;
    if (was == SA::Eimer) {
        kr.anlegen(EI_LANG, EI_QUER);
        kr.flaeche(EI_G1, EI_G1 + EI_GRABEN, 99, 0), kr.flaeche(EI_STROM, EI_STROM + eiBreit(danach ? 3 : 1), 99, 0);
        if (danach) kr.flaeche(EI_G2, EI_G2 + EI_GRABEN, 99, 0), kr.flaeche(EI_G1, EI_STROM + eiBreit(3), EI_STEG + .3f, KR_FEST);
        return kr;
    }
    kr.anlegen(FR_LANG, FR_QUER);
    for (int k = 0; k < kr.nx * kr.nz; k++)
        if (const V2 o = kr.ort(k) - V2{FR_LANG / 2, 0}; fabsf(o.x) < FR_LANG / 2 - FR_RAND && fabsf(o.z) < FR_QUER / 2 - FR_RAND) kr.halt[size_t(k)] = danach ? KR_FEST - 1 : 0;
    return kr;
}
static void lvMalen(const Welt& w, int platz, const Kruste& kr, const std::vector<uint8_t>* spur) {
    const bool eis = w.plan.kampf[size_t(platz)].spiel == SA::Frost;
    const int nx = kr.nx, nz = kr.nz;
    static std::vector<float> weit, kalt;  // Meter bis zum Ufer und wie viel Eis, je Zelle
    weit.assign(size_t(nx * nz), 0), kalt.assign(size_t(nx * nz), 255);
    auto fest = [&](int k) { return kr.halt[size_t(k)] || (spur && (*spur)[size_t(k)]); };
    std::vector<float> bis[2];
    for (int s = 0; s < 2; s++) {  // zwei Durchgänge: Abstand zur nächsten Zelle der anderen Art
        auto& d = bis[s];
        d.assign(size_t(nx * nz), 9);
        for (int k = 0; k < nx * nz; k++)
            if (fest(k) == (s == 0)) d[size_t(k)] = 0;
        auto nimm = [&](int x, int z, int dx, int dz) {
            if (x + dx < 0 || x + dx >= nx || z + dz < 0 || z + dz >= nz) return;
            auto& q = d[size_t(z * nx + x)];
            q = std::min(q, d[size_t((z + dz) * nx + x + dx)] + (dx && dz ? .707f : .5f));
        };
        for (int z = 0; z < nz; z++)
            for (int x = 0; x < nx; x++) nimm(x, z, -1, 0), nimm(x, z, 0, -1), nimm(x, z, -1, -1), nimm(x, z, 1, -1);
        for (int z = nz - 1; z >= 0; z--)
            for (int x = nx - 1; x >= 0; x--) nimm(x, z, 1, 0), nimm(x, z, 0, 1), nimm(x, z, 1, 1), nimm(x, z, -1, 1);
    }
    for (int k = 0; k < nx * nz; k++) {
        const uint16_t h = kr.halt[size_t(k)];
        weit[size_t(k)] = fest(k) ? bis[1][size_t(k)] - .25f : .25f - bis[0][size_t(k)];
        if (h && h <= 120) weit[size_t(k)] = std::min(weit[size_t(k)], .2f);  // gleich schmilzt er
        if (eis) kalt[size_t(k)] = spur && (*spur)[size_t(k)] ? 0 : h == KR_FEST - 1 ? 92 : 255;
    }
    const V2 null = lvPunkt(w, platz, {0, -float(nz) * KR_M / 2});
    const float rand = eis ? 0 : 5;  // die Gräben gehen über den Platz hinaus bis zum Abgrund
    const int x0 = std::max(0, int((null.x - lvA.x) * lvPx)), x1 = std::min(lvBx, int((null.x + float(nx) * KR_M - lvA.x) * lvPx)), z0 = std::max(0, int((null.z - rand - lvA.z) * lvPx)), z1 = std::min(lvBz, int((null.z + float(nz) * KR_M + rand - lvA.z) * lvPx));
    if (x1 <= x0 || z1 <= z0) return;
    static std::vector<unsigned char> bild;
    bild.resize(size_t((x1 - x0) * (z1 - z0) * 2));
    for (int z = z0; z < z1; z++) {
        const float fz = std::clamp((lvA.z + (float(z) + .5f) / lvPx - null.z) / KR_M - .5f, 0.f, float(nz) - 1.001f);
        const int kz = int(fz);
        const float v = fz - float(kz);
        for (int x = x0; x < x1; x++) {
            const float fx = std::clamp((lvA.x + (float(x) + .5f) / lvPx - null.x) / KR_M - .5f, 0.f, float(nx) - 1.001f), u = fx - float(int(fx));
            const size_t k = size_t(kz * nx + int(fx));
            auto misch = [&](const std::vector<float>& q) { return (q[k] * (1 - u) + q[k + 1] * u) * (1 - v) + (q[k + size_t(nx)] * (1 - u) + q[k + size_t(nx) + 1] * u) * v; };
            const auto* alt = &lvBasis[(size_t(z) * size_t(lvBx) + size_t(x)) * 2];
            auto* neu = &bild[(size_t(z - z0) * size_t(x1 - x0) + size_t(x - x0)) * 2];
            neu[0] = std::min(alt[0], (unsigned char)(eis ? kalt[k + size_t(u > .5f) + size_t(v > .5f) * size_t(nx)] : 255));
            neu[1] = std::min(alt[1], (unsigned char)(std::clamp(.5f + misch(weit) / 8, 0.f, 1.f) * 255));
        }
    }
    UpdateTextureRec(tKarte, {float(x0), float(z0), float(x1 - x0), float(z1 - z0)}, bild.data());
}
static void lvKarte(const Welt& w) {  // höchstens alle drei Takte, und nur wenn sich etwas geändert hat
    if (lvBasis.empty()) return;
    for (int s = 0; s < 2; s++) {
        const int platz = s ? frPlatz(w) : eiPlatz(w);
        if (platz < 0) continue;
        const bool an = s ? w.frLaeuft() : w.eiLaeuft(), danach = w.kampfZahl > platz || (s ? w.frost.fertig : w.eimer.fertig);
        const auto& kr = s ? w.frost.kr : w.eimer.kr;
        const int stand = an && kr.nx ? 10 + kr.stand : danach ? 2 : 1;
        if (stand == lvStand[s] || (an && lvStand[s] >= 10 && w.takt % 3)) continue;
        lvStand[s] = stand;
        lvMalen(w, platz, stand >= 10 ? kr : lvRuhe(s ? SA::Frost : SA::Eimer, danach), s && stand >= 10 ? &w.frost.spur : nullptr);
    }
}
static void lvMaus(V2 o, float y, float dreh, float kipp = 0) { stelle(T_GL_MAUS, o, y, dreh, 1.25f).form[3] = kipp; }
static void eiBild(const Welt& w) {
    const int platz = eiPlatz(w);
    if (platz < 0 || !imBlick(lvPunkt(w, platz, {EI_LANG / 2, 0}), 46)) return;
    const auto& s = w.eimer;
    const bool an = w.eiLaeuft() && !s.e.empty(), danach = w.kampfZahl > platz || s.fertig;
    const float T = w.takt;
    auto ort = [&](V2 o) { return lvPunkt(w, platz, o); };
    stelle(T_EI_HAHN, ort(EI_QUELLE + V2{0, -.3f}), 0, .25f, 1.1f);
    for (int g = 0; g < (an && !danach ? eiGraeben(w.spiel.runde) : 1); g++) stelle(T_EI_ASCHE, ort(w.eiAsche(g)), 0, 0, 1);
    const int raus = an ? s.maeuse : danach ? w.teileVon(platz) : 0;
    for (int k = 0; k < w.teileVon(platz); k++) {
        const V2 drueben{EI_STROM + eiBreit(3) + 1.8f + .5f * float(k % 2) + 1.7f * float(k / 3), -3.6f + 3.f * float(k % 3)}, hier{7.6f + 1.4f * float(k), 7.2f - .5f * float(k % 2)};
        if (k == raus - 1 && s.steht && an) {  // die nächste rennt herüber
            const float u = std::min(1.f, float(s.steht) / 150);
            const V2 a{EI_STROM - 2, s.weg}, b = u < .55f ? drueben + (a - drueben) * (u / .55f) : a + (hier - a) * ((u - .55f) / .45f);
            lvMaus(ort(b), .22f * fabsf(sinf(T * .35f)) + (u > .55f && u < .97f ? .25f : 0), -PI / 2);
        } else if (k < raus)
            lvMaus(ort(hier), .36f * fabsf(sinf(T * .13f + float(k))), .3f * sinf(T * .07f + float(k)));
        else
            lvMaus(ort(drueben), k == raus && int(T / 70) % 3 == 0 ? .3f * fabsf(sinf(T * .25f)) : 0, -PI / 2 + .4f, .05f * sinf(T * .9f + float(k)));
    }
    if (!an) {
        for (int k = 0; k < 3; k++) stelle(T_EI_EIMER, ort(w.eiHeim(k)), 0, .6f * float(k), 1.05f);
        return;
    }
    for (size_t k = 0; k < s.e.size(); k++) {
        const auto& q = s.e[k];
        const int was = q.voll ? T_EI_VOLL : T_EI_EIMER;
        if (q.z == 1) {
            tiefeTraegt(w, q.wer, was, 1.05f, q.t, false);
            continue;
        }
        if (q.z == 2) {
            const float u = std::min(1.f, float(q.t) / EI_FLUG);
            stelle(was, ort(q.o), 1.7f + 6.4f * u * (1 - u) - (q.zu < 0 ? 1.3f * u : 0), T * .12f, 1.05f, .5f * sinf(u * 6.28f));
            continue;
        }
        bool weich = false;
        for (int g = 0; g < eiGraeben(w.spiel.runde); g++) weich |= laenge(w.eiAsche(g) - q.o) < 1.3f;
        stelle(was, ort(q.o), weich ? .42f : 0, float(k) * .6f, 1.05f, weich ? .12f : 0);
    }
    if (s.blase.t > 0) {
        const float u = w.eiBlaseReif();
        auto& l = stelle(T_EI_BLASE, ort(s.blase.o), -.1f, T * .02f, .35f + 1.05f * u, 0, LAVAHELL, u > .7f ? .3f + .3f * sinf(T * .5f) : 0);
        l.form[1] = 1 + .1f * sinf(T * (.12f + .3f * u)), l.form[0] = l.form[2] = 1 - .05f * sinf(T * (.12f + .3f * u));
    }
}
static void frBild(const Welt& w) {
    const int platz = frPlatz(w);
    if (platz < 0 || !imBlick(lvPunkt(w, platz, {FR_LANG / 2, 0}), 46)) return;
    const auto& s = w.frost;
    const float T = w.takt;
    if (!w.frLaeuft() || s.geist.empty()) return;
    for (size_t k = 0; k < s.geist.size(); k++) {
        const auto& g = s.geist[k];
        const V2 o = lvPunkt(w, platz, g.o);
        const float dreh = atan2f(g.v.x, g.v.z), f = T * .16f + float(k) * 2;
        if (g.z == 2) {
            const float u = std::min(1.f, float(g.t) / 20);
            stelle(T_FR_SCHLAF, o, 0, .3f * float(k), 1.15f).form[1] = (1 + .05f * sinf(T * .06f + float(k))) * (1.3f - .3f * u);
            continue;
        }
        if (g.z == 1) {
            stelle(T_FR_STARR, o, 0, dreh + PI, 1.45f, 0, WHITE, g.t > 100 ? .5f : 0).form[3] = g.t < 36 ? .12f * sinf(T * 1.1f) : 0;
            continue;
        }
        auto& l = stelle(T_FR_GEIST, o, .1f + .24f * fabsf(sinf(f)), dreh, 1.5f, .15f);
        l.form[1] = 1 + .11f * sinf(f * 2 + 1), l.form[0] = l.form[2] = 1 - .05f * sinf(f * 2 + 1);
    }
}
static void lvBoden(const Welt& w) {
    const float T = w.takt;
    if (w.eiLaeuft() && !w.eimer.fertig && !w.eimer.e.empty()) {
        const auto& s = w.eimer;
        bool leer = false, voll = false;
        for (auto& q : s.e) leer |= q.z == 1 && !q.voll, voll |= q.z == 1 && q.voll;
        kreis(w.lavaOrt(EI_QUELLE), .04f, EI_NAH + (leer ? .1f * sinf(T * .15f) : 0), leer ? WASSER : mitA(WASSER, .5f), .12f, leer ? .16f : .05f);
        for (int g = 0; g < eiGraeben(w.spiel.runde); g++)
            if (voll) kreis(w.lavaOrt(w.eiAsche(g)), .05f, 1.7f + .1f * sinf(T * .15f), GOLDGELB, .12f, .08f);
        for (auto& q : s.e) {
            if (q.z == 0) kreis(w.lavaOrt(q.o), .05f, .72f + .05f * sinf(T * .12f), q.voll ? WASSER : WHITE, .08f, .1f);
            if (q.z == 2) kreis(w.lavaOrt(q.nach), .06f, .8f, q.voll ? WASSER : WHITE, .1f, .2f);
        }
        if (!s.steht)
            for (int i = 0; i < 4; i++) {
                const int k = w.sp[size_t(i)].aktiv ? w.eiTraegt(i) : -1;
                V2 wo;
                if (k >= 0 && s.e[size_t(k)].voll && w.eiGussOrt(i, wo)) kreis(w.lavaOrt(wo), .07f, 1.5f, WASSER, .14f, .22f + .08f * sinf(T * .2f));
            }
        if (s.blase.t > 0) kreis(w.lavaOrt(s.blase.o), .08f, 1.55f, LAVA, .12f, .1f + .3f * w.eiBlaseReif());
    }
    if (!w.frLaeuft() || w.frost.fertig) return;
    const auto& s = w.frost;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.z == SZ::Blase || w.hopser.fliegt[size_t(i)]) continue;
        const float u = float(w.frWarm(i)) / 100;
        kreis(p.pos, .06f, .62f, u > .35f ? EISHELL : ColorLerp(LAVA, EISHELL, u / .35f), .16f, .12f);
        if (s.puste[size_t(i)] > 150) kreis(p.pos, .1f, 3.8f * float(171 - s.puste[size_t(i)]) / 20, EISHELL, .2f, .1f);
    }
    for (auto& g : s.geist)
        if (g.z == 0) kreis(w.lavaOrt(g.o), .05f, 1.05f + .06f * sinf(T * .2f), GEISTDUNKEL, .1f, .4f);
}
static void lvTakt(const Welt& w) {
    lvKarte(w);
    if (const int platz = eiPlatz(w); platz >= 0 && imBlick(lvPunkt(w, platz, EI_QUELLE), 24) && w.takt % 9 == 0) plus(FA::Funke, lvPunkt(w, platz, EI_QUELLE + V2{.1f, .1f}), 1.f, .22f, 22, WASSER, {(zf() - .5f) * .01f, -.03f, .01f});
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv) continue;
        if ((w.eiLaeuft() || w.frLaeuft()) && w.hopser.fliegt[size_t(i)] && w.takt % 2 == 0) {  // heißer Po
            const float y = .5f + w.hopsBogen(i);
            plus(FA::Staub, p.pos, y, .5f, 30, ASCHE, {0, .01f, 0}, zf() * 360), plus(FA::Funke, p.pos, y, .3f, 18, LAVA, {0, .01f, 0});
        }
        if (w.eiLaeuft() && !w.eimer.e.empty())
            if (const int k = w.eiTraegt(i); k >= 0 && w.eimer.e[size_t(k)].fuellt > 0 && w.takt % 3 == 0) plus(FA::Funke, p.pos + V2{(zf() - .5f) * .5f, (zf() - .5f) * .5f}, 2.7f, .3f, 18, WASSER, {(zf() - .5f) * .04f, .05f, 0});
        if (w.frLaeuft() && w.frost.zellen[size_t(i)] && p.laeuft && w.takt % 4 == 0) plus(FA::Funke, p.pos + V2{(zf() - .5f) * .8f, (zf() - .5f) * .8f}, .1f, .28f, 26, EISHELL, {0, .035f, 0});
        if (w.frLaeuft() && w.frWarm(i) < 35 && w.takt % 5 == 0) plus(FA::Staub, p.pos, .2f, .45f, 26, DAMPF, {0, .04f, 0}, zf() * 360);
    }
    if (w.frLaeuft())
        for (auto& g : w.frost.geist) {
            if (g.z == 0 && w.takt % 4 == 0) plus(FA::Funke, w.lavaOrt(g.o) + V2{(zf() - .5f) * .5f, (zf() - .5f) * .5f}, .8f, .34f, 26, zf() < .5f ? GEIST : LAVAHELL, {0, .05f, 0});
            if (g.z == 2 && (w.takt + int(g.o.x * 9)) % 60 == 0) plus(FA::Staub, w.lavaOrt(g.o), 1.f, .35f, 60, EISHELL, {.008f, .02f, 0});
        }
    if (w.eiLaeuft() && w.eimer.blase.t > 0 && w.takt % 6 == 0) plus(FA::Funke, w.lavaOrt(w.eimer.blase.o) + V2{zf() * 1.6f - .8f, zf() * 1.6f - .8f}, .5f, .3f, 26, LAVAHELL, {0, .06f, 0});
}
static void lvKamera(const Welt& w, V2& ziel, float& weit) {
    if (w.eiLaeuft()) ziel = w.feldMitte() + V2{-.6f, .2f}, weit = 42;
    if (w.frLaeuft()) ziel = w.feldMitte() + V2{0, .6f}, weit = 43;
}
static void lvZeichen(const Welt& w, bool frei) {
    auto hilfe = [&](V2 o, float hoch, const char* text, int welche, int i) {
        const Vector2 q = bildOrt({o.x, hoch, o.z}, kam);
        tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 26, 190.f, 600.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, welche);
    };
    if (w.eiLaeuft() && !w.eimer.fertig && !w.eimer.e.empty()) {
        const auto& s = w.eimer;
        if (frei) {
            viewText(TextFormat("Brücke %d von %d", std::min(w.rundeNr(), w.teile()), w.teile()), 150, 18, 26, GOLDGELB, 1);
            viewText(TextFormat("Mäuse %d von %d", s.maeuse, w.teile()), 150, 48, 24, WHITE, 1);
            kuStand(s.steht ? 1.f : std::clamp((s.vorn.x - EI_STROM + .8f) / eiBreit(w.spiel.runde), 0.f, 1.f), WASSER, 150, 82, 200);
        }
        for (int i = 0; i < 4 && !s.steht; i++) {
            const auto& p = w.sp[size_t(i)];
            if (!p.aktiv || p.computer || !viewArt[i]) continue;
            V2 wo;
            if (const int k = w.eiTraegt(i); k >= 0) {
                if (!s.e[size_t(k)].voll) continue;
                if (w.eiGussOrt(i, wo)) {
                    if (lvGoss[i] < 3) hilfe(p.pos, 3.7f, "gießen!", 1, i);
                } else if (const float x = w.lavaO(i).x; lvWarf[i] < 3 && ((x < EI_G1 && x > EI_G1 - 3.5f) || (eiGraeben(w.spiel.runde) > 1 && x < EI_G2 && x > EI_G2 - 3.5f)))
                    hilfe(p.pos, 3.7f, "werfen!", 1, i);
                continue;
            }
            if (lvNahm[i] < 3)
                for (auto& q : s.e)
                    if (q.z == 0 && laenge(q.o - w.lavaO(i)) < 1.7f) {
                        hilfe(w.lavaOrt(q.o), 1.6f, "nehmen", 0, i);
                        break;
                    }
        }
    }
    if (!w.frLaeuft() || w.frost.fertig || w.frost.geist.empty()) return;
    const auto& s = w.frost;
    if (frei) {
        viewText(TextFormat("Feld %d von %d", w.spiel.runde, FR_RUNDEN), 150, 18, 26, GOLDGELB, 1);
        viewText(TextFormat("Kalt: %d von %d %%", std::min(s.prozent(), s.soll), s.soll), 150, 48, 24, WHITE, 1);
        kuStand(std::min(1.f, float(s.prozent()) / float(s.soll)), EISHELL, 150, 82, 200);
    }
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || s.pause || w.hopser.fliegt[size_t(i)]) continue;
        const float u = float(w.frWarm(i)) / 100;
        if (u < .7f) {
            const Vector2 q = bildOrt({p.pos.x, 2.9f, p.pos.z}, kam);
            kuStand(u, u < .35f ? Color{255, 130, 90, 255} : EISHELL, q.x, q.y, 64);
        }
        if (s.puste[size_t(i)] > 0) {  // holt Luft: Ist der Balken voll, geht A wieder
            const Vector2 q = bildOrt({p.pos.x, 0, p.pos.z}, kam);
            kuStand(1 - float(s.puste[size_t(i)]) / FR_PUSTET, WHITE, q.x, q.y + 26, 56);
        }
        if (viewArt[i] && lvPuste[i] < 3 && !s.puste[size_t(i)])
            for (auto& g : s.geist)
                if (g.z == 0 && laenge(g.o - w.lavaO(i)) < 3.6f) {
                    hilfe(p.pos, 3.5f, "pusten!", 1, i);
                    break;
                }
    }
}
static bool lvZeile(const Welt& w) {
    const bool viele = w.spielerzahl() > 1;
    if (w.spiel.art == SA::Eimer) {
        const auto& s = w.eimer;
        bool voll = false, vorn = false;
        for (auto& q : s.e) voll |= q.voll, vorn |= q.voll && q.o.x > (eiGraeben(w.spiel.runde) > 1 ? EI_G2 : EI_G1) + EI_GRABEN;
        viewText(s.fertig                 ? "Alle Mäuse sind drüben!"
                 : w.wellenPause > 0      ? "Eimerkette"
                 : s.steht                ? "Die Brücke hält! Lauf, Maus, lauf!"
                 : s.blase.t > 0          ? viele ? "Eine Lavablase! Gießt Wasser darauf!" : "Eine Lavablase! Gieß Wasser darauf!"
                 : vorn                   ? viele ? "Tragt ihn zum Glutstrom und gießt mit A" : "Trag ihn zum Glutstrom und gieß mit A"
                 : voll                   ? viele ? "Volle Eimer sind schwer: Werft sie mit A über den Graben!" : "Voll ist er schwer: Wirf ihn mit A in die Asche hinter dem Graben!"
                                          : viele ? "Füllt die Eimer an der Quelle" : "Füll einen Eimer an der Quelle",
                 640, 8, 30, WHITE, 1);
        return true;
    }
    if (w.spiel.art != SA::Frost) return false;
    const auto& s = w.frost;
    int offen = 0;
    bool warm = false;
    for (int i = 0; i < 4; i++)
        if (w.sp[size_t(i)].aktiv) offen += s.zellen[size_t(i)] > 0, warm |= w.frWarm(i) < 30;
    viewText(s.fertig            ? "Alles kalt, alles gut!"
             : w.wellenPause > 0 ? "Kalte Füße"
             : s.pause           ? "Kalt! Gleich kommt das nächste Feld"
             : warm              ? "Die Eisschuhe werden warm: schnell auf den Stein!"
             : offen             ? "Zurück auf den Stein, dann kühlt alles innen ab!"
                                 : viele ? "Lauft einen Bogen über die Lava. A pustet Geister weg" : "Lauf einen Bogen über die Lava. A pustet Geister weg",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool lvEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    switch (e.art) {
        case EA::KrHeiss:
            ringsum(FA::Funke, o, .3f, 14, .5f, 30, LAVA, .09f, .14f), plus(FA::Ring, o, .1f, 1.6f, 18, LAVAHELL);
            if (std::none_of(w.ereignisse.begin(), w.ereignisse.end(), [](auto& q) { return q.art == EA::EiWeg; })) sagtEinmal("Heißer Po!", o, LAVA);
            wackel = std::max(wackel, .12f);
            return true;
        case EA::KrLandet:
            ringsum(FA::Staub, o, .15f, 8, .6f, 24, ASCHE, .06f, .02f);
            return true;
        case EA::EiLos:
            for (int k = 0; k < 4; k++) lvNahm[k] = lvWarf[k] = lvGoss[k] = lvPuste[k] = 0;
            return true;
        case EA::EiNimmt:
            lvNahm[i]++, plus(FA::Ring, o, .3f, .9f, 12, WHITE);
            return true;
        case EA::EiSteht:
            ringsum(FA::Staub, o, .1f, 5, .4f, 18, ASCHE, .04f, .02f);
            return true;
        case EA::EiVoll:
            ringsum(FA::Funke, o, 2.5f, 12, .4f, 28, WASSER, .06f, .09f), sagtEinmal("Voll!", o, WASSER);
            return true;
        case EA::EiWirft:
            lvWarf[i]++;
            if (e.nach.x > 0) sagtEinmal("Fang!", w.lavaOrt(w.lavaO(i)) + V2{0, -1.6f}, WHITE);
            return true;
        case EA::EiFaengt:
            plus(FA::Ring, o, 2.2f, 1.1f, 14, GOLDGELB), ringsum(FA::Stern, o, 2.2f, 5, .35f, 24, GOLDGELB, .05f, .06f);
            if (e.nach.x > .5f) ringsum(FA::Funke, o, 2.4f, 6, .3f, 22, WASSER, .05f, .07f);
            return true;
        case EA::EiLandet:
            ringsum(FA::Staub, o, .3f, 10, .7f, 28, {230, 220, 222, 255}, .07f, .05f);
            return true;
        case EA::EiPlatsch:
            ringsum(FA::Funke, o, .2f, 16, .5f, 30, WASSER, .1f, .1f), plus(FA::Ring, o, .1f, 1.8f, 20, WASSER), sagtEinmal("Platsch!", o, WASSER);
            return true;
        case EA::EiWeg:
            ringsum(FA::Funke, o, .2f, 10, .45f, 26, LAVAHELL, .06f, .12f), sagtEinmal("Heiß! Der Eimer ist weg", o, LAVA), melden("An der Quelle steht ein neuer Eimer", WASSER, 80);
            return true;
        case EA::EiGiesst:
            lvGoss[i]++;
            for (int k = 0; k < 14; k++) plus(FA::Staub, o + V2{(zf() - .5f) * 2.6f, (zf() - .5f) * 2.6f}, .2f + .4f * zf(), .7f + .6f * zf(), 40 + 16 * zf(), DAMPF, {(zf() - .5f) * .03f, .04f + .05f * zf(), 0}, zf() * 360);
            ringsum(FA::Funke, o, .4f, 14, .45f, 26, WASSER, .08f, .08f), plus(FA::Ring, o, .1f, 1.9f, 22, WASSER), wackel = std::max(wackel, .08f);
            return true;
        case EA::EiSchwer:
            return true;  // das rote X sagt es
        case EA::EiBlase:
            plus(FA::Ring, o, .1f, 1.6f, 26, LAVA), melden("Eine Lavablase! Schnell Wasser darauf", LAVA, 70);
            return true;
        case EA::EiBlasePlatzt:
            glBrocken(o, .4f, 5, T_GL_BROCKEN, .3f), ringsum(FA::Funke, o, .4f, 18, .55f, 32, LAVA, .12f, .12f), plus(FA::Ring, o, .1f, 2.2f, 18, LAVAHELL), wackel = std::max(wackel, .2f);
            return true;
        case EA::EiBlaseFest:
            ringsum(FA::Stern, o, .8f, 8, .45f, 34, GOLDGELB, .08f, .08f), sagtEinmal("Zisch! Fels!", o, WASSER);
            return true;
        case EA::EiBruecke:
        case EA::EiFertig:
            for (int k = 0; k < 4; k++) ringsum(FA::Stern, o + V2{0, -4.f + 2.6f * float(k)}, 1.2f, 6, .45f, 40, GOLDGELB, .08f, .1f);
            melden(e.art == EA::EiFertig ? "Die letzte Maus ist da!" : "Die Brücke steht!", GOLDGELB, 120);
            return true;
        case EA::EiRunde:
            melden(e.wert < 2.5f ? w.stufe == Stufe::Leicht ? "Der Strom wird breiter!" : "Der Strom wird breiter, und er blubbert" : "Jetzt sind es zwei Gräben!", LAVA, 110), wackel = std::max(wackel, .25f);
            return true;
        case EA::FrLos:
            lvStand[1] = -1;
            for (int k = 0; k < 4; k++) lvPuste[k] = 0;
            return true;
        case EA::FrKuehlt: {
            const float viel = std::min(1.f, e.nach.x / 160);
            for (int k = 0; k < 10 + int(20 * viel); k++) plus(FA::Staub, o + V2{(zf() - .5f) * (3 + 7 * viel), (zf() - .5f) * (2 + 5 * viel)}, .2f, .6f + .6f * zf(), 40 + 20 * zf(), DAMPF, {0, .04f + .04f * zf(), 0}, zf() * 360);
            ringsum(FA::Funke, o, .3f, 12, .5f, 34, EISHELL, .1f, .06f), wackel = std::max(wackel, .06f + .12f * viel);
            static char wort[6][32];  // worte merkt sich nur, wo der Text steht
            static int nr = 0;
            const int mehr = int(100 * e.nach.x / float(std::max(1, w.frost.ganz)));
            nr = (nr + 1) % 6, snprintf(wort[nr], 32, mehr > 0 ? e.nach.z > 1.5f ? "Zusammen! +%d %%" : viel > .8f ? "Riesig! +%d %%" : "+%d %%" : "Zisch!", mehr);
            sagtEinmal(wort[nr], o, EISHELL);
            return true;
        }
        case EA::FrFang:
            ringsum(FA::Stern, o, 1.f, 9, .5f, 40, GOLDGELB, .08f, .1f), melden("Gefangen! Er schläft ein", GOLDGELB, 80);
            return true;
        case EA::FrSchmilzt:
            ringsum(FA::Funke, o, .3f, 10, .45f, 26, LAVA, .08f, .08f), melden(TextFormat("Die Spur von %s ist geschmolzen!", HN[int(w.sp[size_t(i)].held)]), LAVA, 70);
            return true;
        case EA::FrWarm:
            ringsum(FA::Staub, o, .3f, 10, .6f, 30, DAMPF, .05f, .06f), sagtEinmal("Zu warm!", o, LAVA);
            return true;
        case EA::FrPustet:
            lvPuste[i]++;
            for (int k = 0; k < 14; k++) {
                const float a = 6.28f * float(k) / 14;
                plus(FA::Staub, o + V2{sinf(a), cosf(a)} * .5f, 1.f, .5f, 22, EISHELL, {sinf(a) * .15f, .0f, cosf(a) * .15f}, zf() * 360);
            }
            return true;
        case EA::FrStarr:
            ringsum(FA::Funke, o, .6f, 9, .4f, 26, EISHELL, .06f, .07f), sagtEinmal("Brrr!", o, EISHELL);
            return true;
        case EA::FrKnabbert:
            glBrocken(o, .2f, 2, T_GL_BROCKEN, .2f), ringsum(FA::Funke, o, .2f, 5, .3f, 18, LAVA, .05f, .05f);
            return true;
        case EA::FrKalt:
        case EA::FrFertig:
            for (int k = 0; k < 5; k++) ringsum(FA::Stern, o + V2{-8.f + 4 * float(k), 0}, 1.f, 6, .5f, 44, k % 2 ? EISHELL : GOLDGELB, .09f, .1f);
            melden(e.art == EA::FrFertig ? "Der ganze Hang ist kalt!" : e.nach.x > .5f ? "Alle Geister schlafen!" : "Geschafft, alles kalt!", GOLDGELB, 120);
            return true;
        case EA::FrRunde:
            melden(e.wert < 2.5f ? "Ein neues Feld, mit Felsen darin" : "Das letzte Feld!", LAVA, 100);
            return true;
        default:
            return false;
    }
}
