// 5-3 Der Leuchtturm: Spiegel drehen und Leuchtfeuer. Regeln in src/sim/spiegel.cpp und feuer.cpp. Nur für view.cpp
// Oben auf dem Turm liegt alles andere tiefer: Boden und Kulisse rutschen um tuTief nach unten, der Turm von außen verschwindet
static float tuWisch = 0, tuDreh[8] = {}, tuSchiene[8] = {}, tuBlank = 0, tuHalb = 0;  // tuWisch: Blende beim Hinaufsteigen
static int tuGedreht[4] = {}, tuGelenkt[4] = {}, tuRunde = -1;
constexpr float LR_TIEF = 2.4f;  // glut.h: und so tief die Lava unter den Gleisen
constexpr float SF_TIEF = 1.1f;  // schiff.h: so tief liegt das Meer unter dem Deck
constexpr float TU_TIEF = 3, TU_STRAHL = 1.18f;
static const Color LICHTGELB{255, 236, 158, 255}, MOTTENLILA{206, 190, 236, 255};
static int tuPlatz(const Welt& w) { return spielPlatz(w, SA::Feuer); }
static V2 achtel(float d) { return {cosf(d * PI / 4), sinf(d * PI / 4)}; }
// Dreht einer allein, trägt das Licht seine Farbe. Bei mehreren sagen es die Pfeile
static Color lfFarbe(const Welt& w, Color sonst) {
    for (int i = 0; i < 4; i++)
        if (w.feuer.sitzt[size_t(i)] && w.feuer.sitzen() == 1) return ColorLerp(sonst, SPF[i], .6f);
    return sonst;
}
// Ein dicker Pfeil mit dunklem Rand, obenauf gemalt: Die Lampe darf ihn nicht verdecken
static void lfPfeil(const Welt& w, V2 von, V2 hin, float lang, float dick, Color c) {
    const Vector2 a = bildOrt({von.x, 1.1f, von.z}, kam), e = bildOrt({von.x + hin.x * lang, 1.1f, von.z + hin.z * lang}, kam);
    const float l = std::max(1.f, hypotf(e.x - a.x, e.y - a.y));
    const Vector2 d{(e.x - a.x) / l, (e.y - a.y) / l}, q{-d.y, d.x};
    auto ort = [&](float vor, float seit) { return Vector2{a.x + d.x * vor + q.x * seit, a.y + d.y * vor + q.y * seit}; };
    auto form = [&](float rand, Color f) {
        DrawLineEx(ort(-rand, 0), ort(l * .6f, 0), 2 * (dick + rand), f);
        DrawTriangle(ort(l * .55f - rand, -(dick * 2.4f + rand * 1.7f)), ort(l * .55f - rand, dick * 2.4f + rand * 1.7f), ort(l + rand * 1.8f, 0), f);
    };
    form(4, {42, 32, 76, 240}), form(0, c);
}
static void spBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Spiegel);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, 34)) return;
    const auto& s = w.spiegel;
    const float T = w.takt;
    if (s.sp.empty()) return void(stelle(T_LT_LATERNE, m + V2{-12, 4}, 0, PI / 2, 1.1f));  // noch hat niemand angefangen
    stelle(T_LT_LATERNE, m + s.lampe, 0, PI / 2, 1.1f, 0, LICHTGELB, .12f + .05f * sinf(T * .13f));
    leuchte(m + s.lampe, 5, .8f);
    for (V2 o : s.fels) stelle(T_SEEFELS, m + o, -.1f, o.x * 3, .8f);
    for (size_t k = 0; k < s.sp.size() && k < 8; k++) {
        const auto& q = s.sp[k];
        const V2 o = m + q.o + V2{0, q.schiene >= 0 ? SP_SCHIENE * tuSchiene[k] : 0}, d = achtel(tuDreh[k]);
        if (q.schiene >= 0) stelle(T_LT_SCHIENE, m + q.o, 0, 0, 1);
        const float wackelt = q.t < 12 ? .08f * sinf(PI * float(q.t) / 6) * (1 - float(q.t) / 12) : 0;
        auto& l = stelle(q.doppelt ? T_LT_DOPPEL : T_LT_SPIEGEL, o, q.schiene >= 0 ? .14f : 0, atan2f(d.x, d.z), 1.12f, 0, q.blind ? Color{150, 140, 180, 255} : LICHTGELB, q.blind ? .5f : s.tipp == int(k) ? .16f + .16f * sinf(T * .13f) : 0);
        l.form[3] = wackelt;
    }
    for (size_t k = 0; k < s.glas.size(); k++) {
        const bool hell = std::any_of(s.strahl.begin(), s.strahl.end(), [&](auto& q) { return q.bei == 100 + int(k); });
        stelle(T_LT_GLAS, m + s.glas[k], 0, 0, 1.15f);
        auto& l = stelle(T_LT_KRISTALL, m + s.glas[k], 1.5f + .06f * sinf(T * .06f + float(k)), T * (hell ? .06f : .01f), hell ? 1.35f + .08f * sinf(T * .2f) : 1.1f, 0, hell ? LICHTGELB : Color{120, 150, 200, 255}, hell ? .55f : .25f);
        l.form[1] = 1.1f;
        if (hell) leuchte(m + s.glas[k], 5.5f, 1);
    }
    if (w.spLaeuft())
        for (auto& q : s.strahl)
            if (q.bei >= 0 && q.bei < 100) leuchte(m + q.b, 4, .7f);
    for (auto& k : s.motte) {
        if (!k.z) continue;
        const float weg = k.z == 3 ? std::max(0.f, 1 - float(k.t) / 30) : 1, hoch = k.z == 2 ? 1.95f + .03f * sinf(T * .1f) : k.z == 3 ? 1.6f + float(k.t) * .03f : 1.5f + .22f * sinf(T * .13f), dreh = k.z == 2 ? T * .01f : atan2f(k.blick.x, k.blick.z);
        stelle(T_LT_MOTTE, m + k.o, hoch, dreh, 1.15f * weg);
        stelle(T_LT_FLUEGEL, m + k.o, hoch + .04f, dreh, 1.15f * weg).form[0] = k.z == 2 ? .75f + .25f * sinf(T * .06f) : .3f + .7f * fabsf(sinf(T * .33f));
    }
}
static void lfBild(const Welt& w) {
    const int platz = tuPlatz(w);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    const auto& s = w.feuer;
    const float T = w.takt;
    if (tuTief < .1f) {
        if (imBlick(m + V2{-14.5f, -2.6f}, 26)) {
            stelle(T_LT_TURM, m + V2{-14.5f, -2.6f}, 0, -.18f, 1);
            leuchte(m + V2{-14.5f, 1.4f}, 6, .9f);
        }
        return;
    }
    const bool hell = !s.staub && s.glut > 0;
    const float glut = std::clamp(s.glut * 2.2f, 0.f, 1.f);
    stelle(T_LT_PLATTFORM, m, 0, 0, 1);
    stelle(T_LT_LAMPE, m, 0, 0, 1, 0, s.staub ? Color{130, 120, 160, 255} : lfFarbe(w, LICHTGELB), s.staub ? .5f : .15f + .4f * glut);
    const V2 d{cosf(s.winkel), sinf(s.winkel)};
    stelle(T_LT_KRANZ, m, 0, atan2f(d.x, d.z), 1, 0, s.staub ? Color{150, 140, 178, 255} : lfFarbe(w, WHITE), s.staub ? .45f : s.sitzen() ? .25f : 0);
    leuchte(m, 8.5f, .55f + .45f * glut * hell);
    if (hell)
        for (float r : {9.f, 13.f, 17.f}) leuchte(m + d * r, 4.6f, .95f * glut);
    for (auto& q : s.muschel)
        if (q.da) stelle(T_GLUEH_MUSCHEL, m + q.o, .02f + .05f * sinf(T * .1f), 1, 1.4f * std::min(1.f, float(q.t) / 14), 0, {255, 206, 70, 255}, .65f + .25f * sinf(T * .12f)), leuchte(m + q.o, 2.6f, .7f);
    for (int i = 0; i < 4; i++)
        if (s.traegt[size_t(i)] && w.sp[size_t(i)].aktiv) tiefeTraegt(w, i, T_GLUEH_MUSCHEL, 1.1f, 20, false);
    for (auto& q : s.schiff) {
        if (!q.z) continue;
        const float r = laenge(q.o), dreh = atan2f(-q.o.x, -q.o.z), da = q.z == 1 ? std::min(1.f, float(q.t) / 30) : 1, weg = q.z == 2 ? 1 - std::min(1.f, float(q.t) / 45) : q.z == 4 ? std::max(0.f, 1 - float(q.t) / 40) : 1;
        const float y = -tuTief + .06f + .08f * sinf(T * .06f + r);
        if (q.boot) {
            auto& l = stelle(T_LT_BOOT, m + q.o, y + (q.z == 3 ? .25f * fabsf(sinf(T * .2f)) : 0), dreh, 1.25f * da * (q.z == 3 ? std::max(.05f, std::min(1.f, float(90 - q.t) / 20)) : 1), 0, LICHTGELB, q.licht ? .12f : 0);
            l.form[3] = .07f * sinf(T * .05f + r);
            leuchte(m + q.o, 3.2f, .75f);
        } else {
            const float zerf = std::min(1.f, float(q.licht) / 40);
            auto& l = stelle(T_LT_SCHIFF, m + q.o + (zerf > 0 ? V2{.07f * sinf(T * 1.3f), 0} : V2{}), y, dreh, 1.3f * da * (.3f + .7f * weg), 0, WHITE, .5f * zerf);
            l.form[3] = .1f * sinf(T * .045f + r), l.durch = 1 - .9f * weg;
        }
    }
}
static void leuchtBild(const Welt& w) { spBild(w), lfBild(w); }
// Lichtbahn von a nach b: heller Kern, weiche Ränder. Liegt flach in der Luft
static void lichtBahn(V2 a, V2 b, float y, float dick, Color c, float stark) {
    const V2 d = norm(b - a), q{-d.z, d.x};
    const float al[4] = {0, .55f, .55f, 0}, br[4] = {-1, -.32f, .32f, 1};
    for (int k = 0; k < 3; k++)
        for (auto [u, z] : {std::pair{0, k}, {0, k + 1}, {1, k + 1}, {1, k}}) {
            const V2 o = (u ? b : a) + q * (br[z] * dick);
            rlColor4ub(c.r, c.g, c.b, (unsigned char)(255 * al[z] * stark));
            rlTexCoord2f(6.5f / 8, .5f);
            rlVertex3f(o.x, y, o.z);
        }
}
static void turmLicht(const Welt& w) {  // durchsichtig, nach allem Festen
    const float T = w.takt;
    if (w.spiel.art == SA::Spiegel && w.kampf >= 0) {
        const auto& s = w.spiegel;
        const V2 m = w.feldMitte();
        const float puls = 1 + .08f * sinf(T * .15f), voll = s.hell || s.pause || s.fertig ? 1.35f : 1;
        for (auto& q : s.strahl) {
            const V2 a = m + q.a, b = m + q.b, d = b - a;
            const float l = laenge(d);
            if (l < .3f) continue;
            lichtBahn(a, b, TU_STRAHL, .42f * puls * voll, LICHTGELB, .85f), lichtBahn(a, b, TU_STRAHL + .01f, .13f * voll, WHITE, 1.4f);
            for (int k = 0; k < int(l * .6f); k++) {  // Staubkörnchen tanzen im Licht
                const float u = fmodf(float(k) * .618f + T * .0025f, 1.f);
                steht({a.x + d.x * u + .16f * sinf(T * .05f + k * 2.f), TU_STRAHL + .14f * sinf(T * .07f + k), a.z + d.z * u}, .12f, 0, zuv(6), mitA(WHITE, .8f));
            }
            if (q.bei == -2 || q.bei == -1) steht({b.x, TU_STRAHL, b.z}, .9f, 0, zuv(6), mitA(LICHTGELB, .5f));
            else steht({b.x, TU_STRAHL + (q.bei >= 100 ? .35f : 0), b.z}, (q.bei >= 100 ? 2.2f : 1.3f) * puls, 0, zuv(6), mitA(LICHTGELB, q.bei >= 100 ? .8f : .6f));
        }
        for (size_t k = 0; k < s.sp.size(); k++)
            if (s.tipp == int(k)) {
                const V2 o = m + w.spPlatz(s.sp[k]);
                steht({o.x, 2.5f + .1f * sinf(T * .12f), o.z}, .6f, .2f * sinf(T * .1f), zuv(3), WHITE);
            }
    }
    if (tuTief < .1f || tuPlatz(w) < 0) return;
    const auto& s = w.feuer;
    if (s.staub > 0 || s.glut <= 0) return;
    const V2 m = w.plan.kampf[size_t(tuPlatz(w))].f.mitte();
    const float glut = std::clamp(s.glut * 2.6f, .12f, 1.f) * (s.glut < .25f ? .8f + .2f * sinf(T * .4f) : 1), y = -tuTief + .12f;
    const Color bahn = lfFarbe(w, {255, 226, 182, 255}), kegel = lfFarbe(w, {255, 246, 200, 255});
    const float R[6] = {4.4f, 7, 10, 13.5f, 17, 21}, A[6] = {.72f, .7f, .62f, .5f, .3f, 0};
    auto ort = [&](float r, float seite, float hoch) {
        const float w2 = s.winkel + seite * (LF_BREIT + .55f / std::max(3.f, r));
        rlVertex3f(m.x + cosf(w2) * r, hoch, m.z + sinf(w2) * r);
    };
    const float S[5] = {-1.12f, -.8f, 0, .8f, 1.12f}, SA_[5] = {0, .8f, 1, .8f, 0};
    for (int k = 0; k < 5; k++)
        for (int z = 0; z < 4; z++)
            for (auto [a, b] : {std::pair{k, z}, {k, z + 1}, {k + 1, z + 1}, {k + 1, z}}) {
                rlColor4ub(bahn.r, bahn.g, bahn.b, (unsigned char)(255 * A[a] * SA_[b] * glut)), rlTexCoord2f(6.5f / 8, .5f);
                ort(R[a], S[b], y);
            }
    for (int z = 1; z < 3; z++)  // und der Kegel in der Luft, von der Linse schräg hinunter
        for (auto [a, b] : {std::pair{0, z}, {0, z + 1}, {1, z + 1}, {1, z}}) {
            rlColor4ub(kegel.r, kegel.g, kegel.b, (unsigned char)(255 * (a ? 0.f : .5f) * glut)), rlTexCoord2f(6.5f / 8, .5f);
            if (a) ort(15, S[b], y + .8f);
            else rlVertex3f(m.x + cosf(s.winkel) * .9f - sinf(s.winkel) * .42f * (S[b] > 0 ? 1.f : S[b] < 0 ? -1.f : 0.f), 1.3f, m.z + sinf(s.winkel) * .9f + cosf(s.winkel) * .42f * (S[b] > 0 ? 1.f : S[b] < 0 ? -1.f : 0.f));
        }
    steht({m.x + cosf(s.winkel) * 1.05f, 1.35f, m.z + sinf(s.winkel) * 1.05f}, 2.3f, 0, zuv(6), mitA(lfFarbe(w, LICHTGELB), .75f * glut));
}
static void turmBoden(const Welt& w) {
    const float T = w.takt;
    if (w.spLaeuft() && !w.spiegel.fertig) {
        const auto& s = w.spiegel;
        for (int i = 0; i < 4; i++)
            if (w.sp[size_t(i)].aktiv)
                if (const int b = w.spBei(i); b >= 0) kreis(w.spOrt(w.spPlatz(s.sp[size_t(b)])), .07f, 1.62f + .05f * sinf(T * .15f), SPF[i], .1f, .06f);
        if (s.tipp >= 0) kreis(w.spOrt(w.spPlatz(s.sp[size_t(s.tipp)])), .06f, 1.85f + .12f * sinf(T * .12f), GOLDGELB, .12f, .1f);
    }
    if (w.lfLaeuft() && !w.feuer.fertig) {
        const auto& s = w.feuer;
        if (!s.sitzen())  // noch ist keiner am Kranz: gelb atmend
            kreis(w.feldMitte(), .05f, LF_KRANZ + .1f + .08f * sinf(T * .09f), GOLDGELB, .16f, .12f + .08f * sinf(T * .09f));
        else
            kreis(w.feldMitte(), .05f, LF_KRANZ + .1f, WHITE, .07f, .05f);
        for (int i = 0; i < 4; i++) {
            const size_t n = size_t(i);
            const auto& p = w.sp[n];
            if (s.sitzt[n]) {
                kreis(p.pos, .07f, .85f + .05f * sinf(T * .15f), SPF[i], .14f, .28f);
            }
        }
        for (auto& q : s.muschel)
            if (q.da) kreis(w.lfOrt(q.o), .06f, .75f + .06f * sinf(T * .15f), GOLDGELB, .1f, .2f);
    }
}
static void turmTakt(const Welt& w) {
    const bool oben = tuPlatz(w) >= 0 && (w.lfLaeuft() || w.kampfZahl > tuPlatz(w));
    if (const float soll = oben ? TU_TIEF : sfSegelt(w) ? SF_TIEF : lrFaehrt(w) ? LR_TIEF : 0.f; soll != tuTief) tuWisch = 1, tuTief = soll;
    tuWisch = std::max(0.f, tuWisch - .02f), tuBlank = std::max(0.f, tuBlank - .05f);
    if (!w.kampfZahl && w.kampf < 0) std::fill(tuGedreht, tuGedreht + 4, 0), std::fill(tuGelenkt, tuGelenkt + 4, 0);
    for (int i = 0; i < 4 && w.lfLaeuft(); i++)
        if (w.feuer.sitzt[size_t(i)] && laenge(w.feuer.zug[size_t(i)]) > .4f) tuGelenkt[i]++;
    if (w.spiel.art == SA::Spiegel) {
        const auto& s = w.spiegel;
        const bool neu = tuRunde != w.spiel.runde || s.uhr < 2;
        tuRunde = w.spiel.runde;
        for (size_t k = 0; k < s.sp.size() && k < 8; k++) {
            float d = fmodf(float(s.sp[k].dir) - tuDreh[k] + 16, 8.f);
            if (d > 7) d -= 8;
            tuDreh[k] = neu ? float(s.sp[k].dir) : tuDreh[k] + d * .28f;
            tuSchiene[k] = neu ? float(s.sp[k].schiene) : tuSchiene[k] + (float(s.sp[k].schiene) - tuSchiene[k]) * .22f;
        }
    }
    if (tuTief > .1f && w.lfLaeuft()) {
        const auto& s = w.feuer;
        const V2 m = w.feldMitte();
        for (auto& q : s.schiff) {
            if (!q.boot && q.z == 1 && w.takt % 7 == 0) plus(FA::Staub, m + q.o - norm(V2{} - q.o) * 1.2f, -tuTief + .4f, .8f, 40, MOTTENLILA, {zf() * .02f - .01f, .015f, 0});
            if (!q.boot && q.z == 1 && q.licht > 4 && w.takt % 3 == 0) plus(FA::Staub, m + q.o + V2{zf() * 1.6f - .8f, zf() * 1.6f - .8f}, -tuTief + 1, .6f, 26, {250, 240, 214, 255}, {0, .06f, 0});
            if (q.boot && q.z == 1 && q.licht && w.takt % 10 == 0) plus(FA::Ring, m + q.o, -tuTief + .1f, 1.1f, 30, {230, 250, 255, 255});
        }
    }
}
static void turmKamera(const Welt& w, V2& ziel, float& weit) {
    if (w.spiel.art == SA::Spiegel) ziel = w.feldMitte() + V2{0, .9f}, weit = 38;
    if (tuTief > .1f && tuPlatz(w) >= 0) ziel = w.plan.kampf[size_t(tuPlatz(w))].f.mitte() + V2{0, w.lfLaeuft() ? 2.f : .5f}, weit = w.lfLaeuft() ? 42.5f : 30;
}
static bool turmEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto zerfaellt = [&](float y, int n, float gr) {
        for (int k = 0; k < n; k++) plus(FA::Staub, o + V2{zf() * 1.8f - .9f, zf() * 1.4f - .7f}, y + zf(), gr * (.6f + .6f * zf()), 34 + 20 * zf(), k % 3 ? MOTTENLILA : Color{250, 240, 214, 255}, {zf() * .06f - .03f, .03f + .05f * zf(), zf() * .04f - .02f});
    };
    switch (e.art) {
        case EA::SpDreht:
            tuGedreht[i]++, plus(FA::Ring, o, 1.2f, 1.2f, 14, e.nach.z > 0 ? LICHTGELB : WHITE);
            if (e.nach.z > 0) ringsum(FA::Stern, o, 1.4f, 5, .3f, 22, LICHTGELB, .05f, .05f);
            return true;
        case EA::SpSchiebt: ringsum(FA::Staub, o, .2f, 6, .45f, 22, SANDSTAUB, .05f, .03f), wackel = std::max(wackel, .08f); return true;
        case EA::SpPutzt: ringsum(FA::Stern, o, 1.3f, 8, .4f, 28, WHITE, .06f, .07f), zerfaellt(1.4f, 8, .5f), sagtEinmal("Blitzblank!", o, LUFTBLAU); return true;
        case EA::SpMotte: melden("Staubmotten! Sie setzen sich auf die Spiegel", MOTTENLILA, 80); return true;
        case EA::SpSetzt: sagtEinmal("Blind!", o, MOTTENLILA), zerfaellt(1.6f, 5, .4f); return true;
        case EA::SpMotteWeg: zerfaellt(1.5f, 10, .5f), ringsum(FA::Stern, o, 1.5f, 6, .34f, 26, e.wert < 0 ? LICHTGELB : WHITE, .06f, .06f); return true;
        case EA::SpGlas: ringsum(FA::Stern, o, 1.6f, 8, .42f, 32, LICHTGELB, .07f, .08f), plus(FA::Ring, o, 1.5f, 1.9f, 22, LICHTGELB); return true;
        case EA::SpRunde: melden(std::none_of(w.spiegel.sp.begin(), w.spiegel.sp.end(), [](auto& q) { return q.schiene >= 0; }) ? "Dieser Spiegel schickt zwei Strahlen los!" : "Einer steht auf Schienen: dagegenlaufen schiebt ihn!", GOLDGELB, 150); return true;
        case EA::SpGeschafft:
        case EA::SpFertig:
            for (V2 g : w.spiegel.glas) ringsum(FA::Stern, w.spOrt(g), 1.6f, 14, .5f, 46, LICHTGELB, .1f, .11f);
            for (auto& q : w.spiegel.sp) plus(FA::Ring, w.spOrt(w.spPlatz(q)), 1.2f, 2, 30, LICHTGELB);
            return true;
        case EA::LfBoot: sagtEinmal("Ahoi! Leuchtet uns heim!", w.feldMitte() + norm(o - w.feldMitte()) * 8, LUFTBLAU); return true;
        case EA::LfSchiff: return true;
        case EA::LfTrifft: zerfaellt(-tuTief + .4f, 16, .8f), ringsum(FA::Stern, o, -tuTief + 1.5f, 8, .45f, 32, LICHTGELB, .08f, .09f), sagtEinmal("Puff!", o, MOTTENLILA); return true;
        case EA::LfDaheim: ringsum(FA::Stern, o, -tuTief + 2, 14, .5f, 44, GOLDGELB, .09f, .12f), sagtEinmal(e.wert > 0 ? "Daheim!" : "Alle daheim!", w.feldMitte() + norm(o - w.feldMitte()) * 5, GOLDGELB); return true;
        case EA::LfPustet:
            zerfaellt(-tuTief + 1, 14, 1);
            for (int k = 0; k < 16; k++) plus(FA::Staub, w.feldMitte() + V2{zf() * 2.4f - 1.2f, zf() * 2 - 1}, 1 + zf(), .9f, 40 + 20 * zf(), MOTTENLILA, {zf() * .04f - .02f, .02f, 0});
            wackel = std::max(wackel, .22f), melden(w.spielerzahl() > 1 ? "Die Linse ist voll Staub! Wischt sie mit A blank" : "Die Linse ist voll Staub! Wisch sie mit A blank", {255, 170, 130, 255}, 90);
            return true;
        case EA::LfWischt: tuBlank = 1, zerfaellt(1.2f, 5, .5f); return true;
        case EA::LfBlank: tuBlank = 1, ringsum(FA::Stern, o, 1.5f, 12, .5f, 36, WHITE, .09f, .08f), sagtEinmal("Blitzblank!", o, LICHTGELB); return true;
        case EA::LfPosten: plus(FA::Ring, o, .3f, 1.5f, 24, SPF[i]), ringsum(FA::Stern, o, 1.6f, 8, .4f, 28, SPF[i], .07f, .08f); return true;
        case EA::LfMuschelDa: plus(FA::Ring, o, .3f, 1, 26, GOLDGELB); return true;
        case EA::LfNimmt: ringsum(FA::Stern, o, .8f, 6, .34f, 24, GOLDGELB, .05f, .06f); return true;
        case EA::LfFutter: ringsum(FA::Stern, o, 1.4f, 10, .45f, 34, LICHTGELB, .08f, .09f), plus(FA::Ring, o, 1.3f, 2.6f, 24, LICHTGELB), sagtEinmal("Hell!", o, LICHTGELB); return true;
        case EA::LfDunkel: melden(w.spielerzahl() > 1 ? "Das Licht wird schwach! Bringt eine Glühmuschel zur Lampe" : "Das Licht wird schwach! Bring eine Glühmuschel zur Lampe", {255, 196, 120, 255}, 100); return true;
        case EA::LfRunde: melden(e.wert < 3 ? "Noch mehr Boote wollen heim!" : "Die letzten Boote! Haltet durch!", GOLDGELB, 110); return true;
        case EA::LfNochmal: melden("Noch einmal! Jetzt kommen weniger Staubschiffe", LUFTBLAU, 130); return true;
        case EA::LfGeschafft:
        case EA::LfFertig:
            for (int k = 0; k < 3; k++) ringsum(FA::Stern, w.feldMitte() + V2{k * 2.f - 2, 0}, 1.8f, 10, .5f, 50, LICHTGELB, .1f, .12f);
            return true;
        default: return false;
    }
}
static bool turmZeile(const Welt& w) {
    const bool viele = w.spielerzahl() > 1;
    if (w.spiel.art == SA::Spiegel) {
        const auto& s = w.spiegel;
        bool blind = false;
        for (auto& q : s.sp) blind |= q.blind > 0;
        viewText(s.fertig                ? "Das Tor zum Leuchtturm geht auf!"
                 : w.wellenPause > 0     ? "Spiegel drehen"
                 : s.pause               ? "Es leuchtet! Gleich kommt das nächste Rätsel"
                 : blind                 ? viele ? "Ein Spiegel ist blind! Putzt ihn mit Y" : "Ein Spiegel ist blind! Putz ihn mit Y"
                 : s.glas.size() > 1     ? "Bringt das Licht zu beiden Kristallen!"
                 : viele                 ? "Dreht die Spiegel mit Y, bis der Kristall leuchtet!"
                                         : "Dreh die Spiegel mit Y, bis der Kristall leuchtet!",
                 640, 8, 30, WHITE, 1);
        return true;
    }
    if (w.spiel.art != SA::Feuer) return false;
    const auto& s = w.feuer;
    const bool nah = std::any_of(s.schiff.begin(), s.schiff.end(), [](auto& q) { return q.z == 1 && !q.boot && laenge(q.o) < 10; });
    const bool boot = std::any_of(s.schiff.begin(), s.schiff.end(), [](auto& q) { return q.z == 1 && q.boot; });
    viewText(s.fertig            ? "Alle Boote sind daheim!"
             : w.wellenPause > 0 ? "Leuchtfeuer"
             : s.pause           ? "Geschafft! Gleich kommen noch mehr Boote"
             : s.staub           ? viele ? "Wischt die Linse mit A blank!" : "Wisch die Linse mit A blank!"
             : s.glut < .25f     ? viele ? "Die Lampe hat Hunger! Holt eine Glühmuschel" : "Die Lampe hat Hunger! Hol eine Glühmuschel"
             : !s.sitzen()       ? viele ? "Geht an die Lampe: am Kranz Y drücken!" : "An die Lampe: am Kranz Y drücken!"
             : s.gegen           ? "Ihr drückt gegeneinander! Schaut auf die Pfeile"
             : nah               ? viele ? "Ein Staubschiff kommt! Leuchtet es an!" : "Ein Staubschiff kommt! Leuchte es an!"
             : boot              ? viele ? "Ein Boot will heim: Leuchtet ihm den Weg!" : "Ein Boot will heim: Leuchte ihm den Weg!"
             : viele             ? "Leuchtet auf die Staubschiffe, dann zerfallen sie!"
                                 : "Leuchte auf die Staubschiffe, dann zerfallen sie!",
             640, 8, 30, s.gegen ? GOLDGELB : WHITE, 1);
    return true;
}
static void turmZeichen(const Welt& w) {
    if (tuWisch > 0) {  // Blende: nachtblau mit Sternen, geht wie ein Lichtkreis auf
        const float a = std::min(1.f, tuWisch * 1.7f);
        DrawRectangle(0, 0, 1280, 720, mitA({34, 40, 86, 255}, a));
        for (int k = 0; k < 22; k++) DrawCircleV({float(k * 197 % 1280), float(k * 131 % 700)}, 2 + float(k % 4), mitA(LICHTGELB, a * (.5f + .5f * sinf(float(k) + tuWisch * 9))));
        if (tuPlatz(w) >= 0)
            for (int k = 0; k < 6; k++) DrawRectangleRounded({540 + float(k) * 32, 440 - float(k) * 34 - (1 - tuWisch) * 120, 90, 22}, .5f, 4, mitA({206, 198, 226, 255}, a));  // die Treppe hinauf
    }
    if (w.wellenPause > 0 || w.wahlZeit) return;
    const bool frei = !(bannerZeit > 0 && bannerOben);
    auto hilfe = [&](V2 o, float hoch, const char* text, int welche, int i) {
        const Vector2 q = bildOrt({o.x, hoch, o.z}, kam);
        tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 26, 190.f, 600.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, welche);
    };
    auto echt = [&](int i) { return w.sp[size_t(i)].aktiv && !w.sp[size_t(i)].computer && viewArt[i] && w.sp[size_t(i)].z != SZ::Blase && w.rettbar(i) < 0; };
    if (w.spLaeuft() && !w.spiegel.fertig && !w.spiegel.pause) {
        const auto& s = w.spiegel;
        if (frei) {
            viewText(TextFormat("Rätsel %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
            int hell = 0;
            for (size_t k = 0; k < s.glas.size(); k++) hell += std::any_of(s.strahl.begin(), s.strahl.end(), [&](auto& q) { return q.bei == 100 + int(k); });
            viewText(TextFormat("Kristalle: %d von %d", hell, int(s.glas.size())), 150, 48, 24, WHITE, 1);
        }
        for (int i = 0; i < 4; i++)
            if (echt(i))
                if (const int b = w.spBei(i); b >= 0) {
                    const auto& q = s.sp[size_t(b)];
                    if (q.blind) hilfe(w.spOrt(w.spPlatz(q)), 2.4f, "putzen!", 0, i);
                    else if (tuGedreht[i] < 5) hilfe(w.spOrt(w.spPlatz(q)), 2.2f, "drehen", 0, i);
                }
    }
    if (!w.lfLaeuft() || w.feuer.fertig || w.feuer.pause) return;
    const auto& s = w.feuer;
    if (frei) {
        viewText(rundenText(w, "Runde", LF_RUNDEN), 150, 18, 26, GOLDGELB, 1);
        viewText(TextFormat("Boote daheim: %d von %d", s.daheim, s.soll), 150, 48, 24, WHITE, 1);
        if (const int d = w.lfDarf(); d && s.gepustet) {
            const int noch = d - s.gepustet;
            viewText(noch == 1 ? "Keinen Staub mehr hereinlassen!" : TextFormat("Noch %d-mal Staub", noch), 150, 100, 20, noch == 1 ? Color{255, 150, 120, 255} : MOTTENLILA, 1);
        }
    }
    const V2 m = w.feldMitte();
    for (int i = 0; i < 4; i++) {  // wohin jeder drückt. Gegeneinander: die Pfeile zucken und blinken
        const size_t n = size_t(i);
        const auto& p = w.sp[n];
        if (s.sitzt[n] && laenge(s.zug[n]) > .4f) {
            const V2 hin = norm(s.zug[n]);
            const float zuckt = s.gegen ? .16f * sinf(float(w.takt) * .55f) : 0;
            lfPfeil(w, p.pos + hin * (.75f + zuckt), hin, 2.3f, 8, s.gegen && w.takt / 8 % 2 ? ColorLerp(SPF[i], WHITE, .65f) : SPF[i]);
        } else if (p.aktiv && s.traegt[n] && laenge(m - p.pos) > 2.9f) {  // mit der Muschel zur Lampe
            const V2 hin = norm(m - p.pos);
            lfPfeil(w, p.pos + hin * (.7f + .15f * sinf(float(w.takt) * .2f)), hin, 1.3f, 6, GOLDGELB);
        }
    }
    // Über der Lampe steht immer, wie es ihr geht und was sie braucht
    const Vector2 oben = bildOrt({m.x, 3.3f, m.z}, kam);
    const float lx = oben.x, ly = std::clamp(oben.y - 30, 190.f, 520.f), puls = .5f + .5f * sinf(float(w.takt) * .2f);
    const bool hunger = s.glut < .25f, traegt = std::any_of(s.traegt.begin(), s.traegt.end(), [](int q) { return q > 0; });
    auto schild = [&](const char* text, float y, Color c) {
        const float b = MeasureTextEx(schrift, text, 28, 0).x + 30;
        DrawRectangleRounded({lx - b / 2, y - 4, b, 36}, .5f, 8, {40, 30, 62, 225});
        viewText(text, lx, y, 28, c, 1);
    };
    viewText("Licht", lx - 104, ly - 5, 22, WHITE, 1);
    kuStand(s.staub ? 0 : s.glut, hunger ? Color{255, 120, 96, 255} : Color{255, 206, 104, 255}, lx + 20, ly, 170);
    if (s.staub) {  // je Punkt einmal wischen
        schild("Staub! Mit A wischen", ly - 72, ColorLerp(GOLDGELB, WHITE, puls));
        for (int k = 0; k < s.staub; k++) DrawCircleV({lx + (float(k) - float(s.staub - 1) / 2) * 22, ly - 24}, 8, {206, 190, 236, 255});
    } else if (hunger && !traegt)
        schild(s.glut <= 0 ? "Licht aus! Muschel bringen" : "Bringt eine Glühmuschel!", ly - 44, ColorLerp(GOLDGELB, WHITE, puls));
    if (hunger && !s.staub && !traegt)
        for (auto& q : s.muschel)
            if (q.da) hinPfeil(w.lfOrt(q.o), 1.1f, GOLDGELB, float(w.takt));
    for (int i = 0; i < 4; i++) {
        if (!echt(i)) continue;
        const auto& p = w.sp[size_t(i)];
        const float l = laenge(p.pos - m);
        if (s.staub && l < LF_KRANZ + 1.4f) hilfe(p.pos, 2.6f, "wischen!", 1, i);
        else if (s.sitzt[size_t(i)]) {
            const Vector2 q = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
            const float hx = std::clamp(q.x, 150.f, 1130.f), hy = std::clamp(q.y + 96, 250.f, 640.f);
            if (tuGelenkt[i] < 90) stickBild(hx, hy, 22, float(w.takt) / 60), viewText("Stick: dorthin leuchten", hx, hy + 30, 22, WHITE, 1);
            else if (tuGelenkt[i] < 400) viewText("B: aufstehen", hx, hy, 20, mitA(WHITE, .75f), 1);
        } else if (l > 1.4f && l < LF_KRANZ + 1.35f && !s.traegt[size_t(i)] && (!s.sitzen() || !tuGelenkt[i]))
            hilfe(p.pos, 2.6f, s.sitzen() ? "mitdrücken!" : "an die Lampe!", 0, i);
    }
}
