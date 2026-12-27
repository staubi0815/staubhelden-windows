// 5-2 Flaschenpost: Strandgut bergen und Schatztauchen. Regeln in src/sim/strandgut.cpp und tauchen.cpp. Nur für view.cpp
// Unter Wasser liegt derselbe Platz: F_STRAND macht aus dem Meer Sand mit Lichtnetz (flut.y unter 0), F_ENDE färbt alles blau (nacht unter 0)
static float tiGuss = 0;  // der blaue Schwall beim Eintauchen
static int tiNahm[4] = {}, tiWarf[4] = {}, tiStups[4] = {};  // so oft schon gemacht: Dann verschwindet die Hilfe
static const Color SG_BUNT[SG_ARTEN] = {{130, 226, 180, 255}, {255, 214, 96, 255}, {120, 206, 214, 255}, {150, 170, 226, 255}, {232, 170, 110, 255}, {255, 196, 84, 255}};
static const Color LUFTBLAU{170, 226, 255, 255};
static bool taSchlapp(const Welt& w, int i) { return w.taLaeuft() && w.tauchen.schlapp[size_t(i)] > 0; }
static float tiefeDeck(const Welt& w, int i) {
    if (!w.taLaeuft()) return 0;
    const auto& s = w.tauchen;
    const float hoch = s.fertig ? std::min(1.f, float(s.fertig) / TA_HOCH) : 0;
    return s.fertig >= TA_HOCH ? 0 : .55f + .1f * sinf(w.takt * .05f + float(i) * 1.7f) + 5.5f * hoch * hoch;
}
static void tiefeTraegt(const Welt& w, int i, int was, float gr, int seit, bool wackelt) {  // über dem Kopf
    const auto& p = w.sp[size_t(i)];
    const float u = std::min(1.f, float(seit) / 6), hebt = u * u * (3 - 2 * u), T = w.takt;
    auto& l = stelle(was, p.pos + p.blick * (.1f + .7f * (1 - hebt)), p.y + tiefeDeck(w, i) + (p.held == Held::Magier ? 2.35f : 1.85f) * p.gross * hebt + (p.laeuft ? .07f * fabsf(sinf(T * .22f)) : 0), atan2f(p.blick.x, p.blick.z), gr, 0, WHITE, .1f);
    l.form[3] = wackelt ? .1f * sinf(T * .35f) : p.laeuft ? .08f * sinf(T * .22f) : 0;
}
static void sgBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Strandgut);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, 42)) return;
    const auto& s = w.strandgut;
    const bool an = w.sgLaeuft();
    const float T = w.takt;
    float huepft = 0;
    for (auto& q : s.st)
        if (q.z == 5 && q.t < 16) huepft = std::max(huepft, sinf(PI * float(q.t) / 16));
    auto& k = stelle(T_SG_KARREN, m + SG_KARREN, 0, 0, 1);
    k.form[1] = 1 - .08f * huepft;
    int nr = 0;
    auto drin = [&](int art, float t) {  // im Karren gestapelt
        const V2 o{-.75f + .5f * float(nr % 4), nr / 4 % 2 ? .3f : -.3f};
        const float h = .62f + .32f * float(nr / 8) + .06f * float(nr % 3) + (t < 10 ? .5f * (1 - t / 10) : 0);
        stelle(T_SG_0 + art, m + SG_KARREN + o, h, float(nr) * 1.3f, art >= SG_SCHWER ? .72f : .62f), nr++;
    };
    if (!an && w.kampfZahl > platz)
        for (int i = 0; i < 7; i++) drin(i % SG_ARTEN, 99);
    if (!an) return;
    for (auto& q : s.st) {
        const float u = std::clamp(float(q.t) / float(std::max(1, q.dauer)), 0.f, 1.f), gr = q.art >= SG_SCHWER ? 1.15f : 1.05f;
        const int was = T_SG_0 + q.art;
        const V2 o = m + q.o;
        if (q.z == 5) drin(q.art, float(q.t));
        else if (q.z == 1 && q.t > 0) stelle(was, o, -.25f + .27f * u + .05f * sinf(T * .1f), q.nach.x + (1 - u) * 2, gr, 0, WHITE, .08f).form[3] = .15f * (1 - u) * sinf(T * .2f);
        else if (q.z == 2) stelle(was, o, .02f, q.nach.x, gr, 0, WHITE, .1f + .08f * sinf(T * .1f + q.o.x)).form[1] = q.t < 10 ? 1 - .15f * sinf(PI * float(q.t) / 10) : 1;
        else if (q.z == 4) stelle(was, o, 1.8f * (1 - u) + .6f * u + 5.6f * u * (1 - u), T * .2f, gr, T * .14f, WHITE, .15f);
        else if (q.z == 6) stelle(was, o, .05f - .5f * u + .06f * sinf(T * .2f), q.nach.x + u * 3, gr).form[3] = .2f * sinf(T * .15f);
    }
    for (int i = 0; i < 4; i++)
        if (const int t = s.traegt[size_t(i)]; t >= 0 && w.sp[size_t(i)].aktiv) {
            const int art = s.st[size_t(t)].art;
            tiefeTraegt(w, i, T_SG_0 + art, art >= SG_SCHWER ? 1.2f : 1, s.seit[size_t(i)], art >= SG_SCHWER && !w.sgHilft(i));
        }
    for (auto& c : s.krabbe)
        if (c.z) {
            const float dreh = atan2f(c.blick.x, c.blick.z), weg = c.z == 3 ? std::min(1.f, float(c.t) / 40) : 0;
            krabbeLage(m + c.o, c.z == 3 ? 1.4f * sinf(PI * weg) : .06f * fabsf(sinf(T * .4f)), dreh + PI / 2, .85f * (c.z == 3 && c.t > 40 ? std::max(.05f, 1 - float(c.t - 40) / 20) : 1), c.z == 2 ? .3f + .2f * sinf(T * .3f) : .5f, c.z == 2 ? 1.f : 0, {WHITE, 0}, c.z == 3 ? weg * 6.2832f : .06f * sinf(T * .3f));
        }
}
constexpr V2 TI_GARTEN[] = {{-14.5f, -3.6f}, {-13.8f, 3.4f}, {-8, -10.6f}, {-3.8f, 2.8f}, {-1.4f, -10.8f}, {4.4f, 2.6f}, {8.6f, -10.4f}, {14.6f, -3.4f}, {14.4f, 4}, {16.4f, 8.6f}, {-16.6f, 8}, {0, 9.8f}, {9.6f, 9.7f}, {-9.4f, 9.8f}, {-17, -8}, {16.8f, -9}, {4, -12.6f}, {-12.4f, -12}, {12.6f, -12.6f}, {-5.6f, -13}};
static void taBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Tauchen);
    if (platz < 0 || tiTief < .02f) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    const auto& s = w.tauchen;
    const float T = w.takt;
    for (int k = 0; k < int(std::size(TI_GARTEN)); k++) {  // Korallen und Seegras wiegen sich
        const int art = k % 4 == 0 ? T_KORALLE : k % 4 == 2 ? T_KORALLE2 : T_SEEGRAS;
        const float gr = (art == T_SEEGRAS ? 1.05f : 1.15f) + .12f * sinf(float(k) * 2.3f);
        stelle(art, m + TI_GARTEN[k], 0, float(k) * 1.9f, gr * tiTief).form[3] = (art == T_SEEGRAS ? .13f : .03f) * sinf(T * .035f + float(k));
        if (art == T_SEEGRAS) stelle(T_SEEGRAS, m + TI_GARTEN[k] + V2{.7f, .25f}, 0, float(k) * 1.1f, gr * .75f * tiTief).form[3] = .15f * sinf(T * .035f + float(k) + .6f);
    }
    if (!w.taLaeuft() || s.fertig >= TA_HOCH) return;
    const float hoch = s.fertig ? 5.5f * float(s.fertig * s.fertig) / float(TA_HOCH * TA_HOCH) : 0;
    stelle(T_TA_KORB, m, .12f + .06f * sinf(T * .04f) + hoch, .06f * sinf(T * .03f), .95f).form[3] = .04f * sinf(T * .045f);
    for (int k = 0; k < std::min(s.hat, 6); k++)  // was schon darin liegt
        stelle(T_TA_S0 + k % 3, m + V2{.5f * cosf(float(k) * 1.05f), .5f * sinf(float(k) * 1.05f)}, .5f + hoch, float(k), .8f, 0, WHITE, .15f);
    for (int k = 0; k < TA_LOECHER; k++) {
        const float bald = std::clamp(1 - float(s.loch[size_t(k)]) / 40, 0.f, 1.f);
        stelle(T_TA_LOCH, m + TA_LOCH[k], 0, float(k), 1).form[1] = 1 + .12f * bald * sinf(T * .9f);
    }
    int nr = 0;
    for (auto& q : s.muschel) {
        const float auf = w.taKlappe(q), gr = q.art == TA_GROSS && !q.leer ? 1.3f : 1.1f, dreh = -.25f * q.o.x / 12;
        const V2 o = m + q.o, e{sinf(dreh), cosf(dreh)};
        const float zittert = !q.leer && auf > 0 && auf < .12f ? .04f * sinf(T * 1.2f) : 0;
        const float glanz = q.art == TA_GROSS && !q.leer ? .14f + .08f * sinf(T * .1f) : 0;
        stelle(T_TA_MUSCHEL, o, 0, dreh, gr, 0, q.leer ? Color{150, 150, 170, 255} : GOLDGELB, q.leer ? .35f : glanz).form[3] = zittert;
        stelle(T_TA_DECKEL, o - e * (.48f * gr), .34f * gr, dreh, gr, -1.25f * auf, q.leer ? Color{150, 150, 170, 255} : GOLDGELB, q.leer ? .35f : glanz).form[3] = zittert;
        if (!q.leer && auf > .15f) {
            stelle(T_TA_S0 + q.art, o, .26f * gr + .05f * sinf(T * .1f), T * .02f, q.art == TA_GROSS ? .85f : 1.05f, 0, WHITE, .3f + .15f * sinf(T * .15f));
            if (tiNacht > .3f && nr++ < 3) leuchte(o, 3.4f, .8f);
        }
    }
    for (auto& q : s.liegt) stelle(T_TA_S0 + q.art, m + q.o, .05f, 1, q.art == TA_GROSS ? .95f : 1.1f, 0, WHITE, .25f + .15f * sinf(T * .15f));
    for (auto& q : s.qualle)
        if (q.da) {
            const float puls = sinf(T * .08f + q.phase);
            auto& l = stelle(T_TA_QUALLE, m + q.o, .35f + .2f * puls, .3f * sinf(T * .02f + q.phase), 1.25f, 0, {255, 190, 230, 255}, .35f + .1f * puls);
            l.form[1] = 1 + .1f * puls, l.form[0] = l.form[2] = 1 - .07f * puls;
            leuchte(m + q.o, 4.6f, .95f);
        }
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        if (tiNacht > .1f) leuchte(w.sp[size_t(i)].pos, 5.2f, .75f);
        if (const int art = s.traegt[size_t(i)]; art >= 0) tiefeTraegt(w, i, T_TA_S0 + art, art == TA_GROSS ? 1.15f : 1.2f, s.seit[size_t(i)], art == TA_GROSS && !w.taHilft(i));
    }
    if (tiNacht > .1f) leuchte(m, 5.5f, .8f);
}
static void tiefeBild(const Welt& w) { sgBild(w), taBild(w); }
// Durchsichtiges, das zur Kamera schaut: Glaskugeln und Luftblasen
static void tiefeBlasen(const Welt& w) {
    if (!w.taLaeuft() || w.tauchen.fertig >= TA_HOCH) return;
    const auto& s = w.tauchen;
    const float T = w.takt;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || s.schlapp[size_t(i)]) continue;
        const float y = tiefeDeck(w, i) + 1.5f;
        steht({p.pos.x, y, p.pos.z + .1f}, 1.75f, 0, zuv(5), {214, 240, 255, 200});
        steht({p.pos.x - .3f, y + .35f, p.pos.z + .12f}, .4f, 0, zuv(6), WHITE);
    }
    for (auto& q : s.blasen) {
        const float gr = 1.55f * std::min(1.f, float(q.t) / 24) * (q.stups > 40 ? 1.15f : 1) * (q.t > TA_BLASE_LANG - 90 && q.t / 6 % 2 ? .92f : 1);
        const V2 o = w.taOrt(q.o);
        const float y = .95f + .16f * sinf(T * .07f + q.o.x);
        steht({o.x, y, o.z}, gr, 0, zuv(5), {200, 238, 255, 255});
        steht({o.x - .24f * gr, y + .26f * gr, o.z + .02f}, .32f * gr, 0, zuv(6), WHITE);
    }
}
static void tiefeBoden(const Welt& w) {
    const float T = w.takt;
    if (w.sgLaeuft() && !w.strandgut.fertig && w.wellenPause <= 0) {
        const auto& s = w.strandgut;
        bool traegt = false;
        for (int i = 0; i < 4; i++)
            if (const int t = s.traegt[size_t(i)]; t >= 0) {
                traegt = true;
                if (s.st[size_t(t)].art >= SG_SCHWER && !w.sgHilft(i) && w.spielerzahl() > 1) kreis(w.sp[size_t(i)].pos, .08f, 1.9f + .1f * sinf(T * .15f), GOLDGELB, .12f, .12f);  // komm und hilf!
            }
        kreis(w.sgOrt(SG_KARREN), .06f, 2.3f + (traegt ? .1f * sinf(T * .15f) : 0), traegt ? GOLDGELB : WHITE, .13f, traegt ? .14f : .05f);
        for (auto& q : s.st)
            if (q.z == 2) kreis(w.sgOrt(q.o), .06f, (q.art >= SG_SCHWER ? 1.15f : .85f) + .05f * sinf(T * .12f + q.o.x), SG_BUNT[q.art], .1f, .24f);
            else if (q.z == 4) kreis(w.sgOrt(q.nach), .06f, .7f, WHITE, .1f, .15f);
        for (auto& c : s.krabbe)
            if (c.z == 1 || c.z == 2) kreis(w.sgOrt(c.o), .07f, .95f + .06f * sinf(T * .3f), {255, 120, 100, 255}, .12f, .18f);
    }
    if (!w.taLaeuft() || w.tauchen.fertig || w.wellenPause > 0) return;
    const auto& s = w.tauchen;
    if (const V2 st = w.taStrom(); fabsf(st.x) > .1f)  // Strömung: helle Striche ziehen über den Grund
        for (int k = 0; k < 26; k++) {
            const float z = -9.2f + float(k % 13) * 1.52f, lauf = fmodf(float(k) * 7.31f + T * .055f, TA_LANG + 6) - TA_LANG / 2 - 3, x = st.x > 0 ? lauf : -lauf, l = .7f + .25f * float(k % 3);
            const Color c = mitA(WHITE, .3f * std::min(1.f, fabsf(st.x)));
            const V2 o = w.taOrt({x, z + .3f * sinf(x * .7f)}), d{st.x > 0 ? l : -l, 0};
            viereck(o - d, o - d + V2{0, .07f}, o + d + V2{0, .05f}, o + d, .05f, c);
            for (float q : {-1.f, 1.f}) viereck(o + d, o + d + V2{0, .06f}, o + d * .7f + V2{0, q * .24f + .04f}, o + d * .7f + V2{0, q * .24f - .04f}, .05f, c);
        }
    bool traegt = false;
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const int art = s.traegt[size_t(i)];
        traegt |= art >= 0;
        if (art == TA_GROSS && !w.taHilft(i) && w.spielerzahl() > 1) kreis(w.sp[size_t(i)].pos, .07f, 1.9f + .1f * sinf(T * .15f), GOLDGELB, .12f, .12f);
        if (s.schlapp[size_t(i)]) kreis(w.sp[size_t(i)].pos, .07f, 1.7f + .15f * sinf(T * .25f), {255, 130, 120, 255}, .14f, .16f);
        for (int k = i + 1; k < 4; k++)  // geteilte Luft: ein Band zwischen den beiden
            if (w.sp[size_t(k)].aktiv && !s.schlapp[size_t(i)] && !s.schlapp[size_t(k)])
                if (const V2 a = w.sp[size_t(i)].pos, d = w.sp[size_t(k)].pos - a; laenge(d) < 2.3f && laenge(d) > .3f) {
                    const V2 q = V2{-norm(d).z, norm(d).x} * (.07f + .03f * sinf(T * .2f));
                    viereck(a - q, a + q, a + d + q, a + d - q, .08f, mitA(LUFTBLAU, .7f));
                }
    }
    if (traegt) kreis(w.feldMitte(), .07f, 2.2f + .1f * sinf(T * .15f), GOLDGELB, .14f, .12f);
    for (auto& q : s.blasen) kreis(w.taOrt(q.o), .05f, .6f, LUFTBLAU, .06f, .22f);
}
static void tiefeTakt(const Welt& w) {
    const bool soll = w.taLaeuft() && w.tauchen.fertig < TA_HOCH;
    if (soll != (tiTief > .5f)) tiGuss = 1, tiTief = soll;  // platsch!
    tiGuss = std::max(0.f, tiGuss - .022f);
    const float n = soll && w.spiel.runde == TA_RUNDEN && !w.tauchen.fertig ? 1.f : 0.f;
    tiNacht += std::clamp(n - tiNacht, -.02f, .012f);
    if (!w.kampfZahl && w.kampf < 0) std::fill(tiNahm, tiNahm + 4, 0), std::fill(tiWarf, tiWarf + 4, 0), std::fill(tiStups, tiStups + 4, 0);
    if (!soll) return;
    const auto& s = w.tauchen;
    if (w.takt % 9 == 0) {
        const V2 o = w.taOrt(TA_LOCH[w.takt / 9 % TA_LOECHER]);
        plus(FA::Ring, o + V2{zf() * .4f - .2f, 0}, .2f, .16f + .14f * zf(), 60, LUFTBLAU, {0, .035f, 0});
    }
    for (int i = 0; i < 4; i++)
        if (w.sp[size_t(i)].aktiv && (w.takt + i * 17) % 46 < 3) plus(FA::Ring, w.sp[size_t(i)].pos + V2{.3f, 0}, tiefeDeck(w, i) + 1.9f, .12f + .1f * zf(), 44, LUFTBLAU, {zf() * .01f, .035f, 0});
    if (s.fertig && w.takt % 2 == 0) plus(FA::Ring, w.taOrt({zf() * 8 - 4, zf() * 6 - 3}), zf() * 2, .3f + .5f * zf(), 50, LUFTBLAU, {0, .09f, 0});
}
static void tiefeKamera(const Welt& w, V2& ziel, float& weit) {
    if (w.spiel.art == SA::Strandgut) ziel = w.feldMitte() + V2{0, .7f}, weit = 37;
    if (w.taLaeuft() && w.tauchen.fertig < TA_HOCH) {
        V2 s;
        int n = 0;
        for (auto& p : w.sp)
            if (p.aktiv) s = s + p.pos, n++;
        ziel = w.feldMitte() + (s * (1.f / float(std::max(1, n))) - w.feldMitte()) * (n < 2 ? .55f : .3f), weit = n < 2 ? 33 : 37;
    }
}
static void tiefeRing(const Welt& w, int i, Vector2 q, float r) {  // die Luft läuft als Ring um das Zeichen über dem Kopf
    if (!w.taLaeuft() || w.tauchen.fertig || w.tauchen.pause || w.tauchen.schlapp[size_t(i)]) return;
    const float l = w.tauchen.luft[size_t(i)];
    const bool knapp = l < .28f;
    r = r * 1.32f + (knapp ? 4 + 2.5f * sinf(w.takt * .35f) : 2);
    DrawCircleV(q, r + 8, {30, 34, 78, 235});
    DrawRing(q, r, r + 6, -90, -90 + 360 * l, 32, knapp ? Color{255, 110, 96, 255} : l < .55f ? Color{255, 214, 110, 255} : Color{130, 236, 255, 255});
}
static void tiefeZeichen(const Welt& w) {
    if (tiGuss > 0) {  // Wasserschwall über das ganze Bild
        const float a = std::min(1.f, tiGuss * 1.6f);
        DrawRectangle(0, 0, 1280, 720, mitA({64, 164, 214, 255}, a));
        for (int k = 0; k < 26; k++) {
            const float r = 12 + float(k * 37 % 46), x = float(k * 211 % 1280) + 20 * sinf(float(k) + tiGuss * 6), y = float(k * 157 % 760) - (1 - tiGuss) * (260 + float(k % 5) * 90) + 160;
            DrawCircleV({x, y}, r, mitA({190, 236, 255, 255}, a * .6f)), DrawCircleV({x - r * .3f, y - r * .3f}, r * .25f, mitA(WHITE, a * .9f));
        }
    }
    if (w.wellenPause > 0 || w.wahlZeit) return;
    const bool frei = !(bannerZeit > 0 && bannerOben);
    auto hilfe = [&](V2 o, float hoch, const char* text, int welche, int i) {
        const Vector2 q = bildOrt({o.x, hoch, o.z}, kam);
        tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 26, 190.f, 600.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, welche);
    };
    if (w.sgLaeuft() && !w.strandgut.fertig && !w.strandgut.pause) {
        const auto& s = w.strandgut;
        if (frei) {
            viewText(TextFormat("Runde %d von %d", w.spiel.runde, SG_RUNDEN), 150, 18, 26, GOLDGELB, 1);
            viewText(TextFormat("Im Karren: %d von %d", s.hat, int(s.st.size())), 150, 48, 24, WHITE, 1);
            if (const int bis = w.sgWellen(); bis) {
                const int noch = std::max(1, bis - s.wellen);
                viewText(noch == 1 ? "Letzte Welle!" : TextFormat("Noch %d Wellen", noch), 150, 78, 22, noch == 1 ? Color{255, 150, 120, 255} : LUFTBLAU, 1);
            }
        }
        for (int i = 0; i < 4; i++) {
            const auto& p = w.sp[size_t(i)];
            if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase || w.rettbar(i) >= 0) continue;
            if (s.traegt[size_t(i)] >= 0) {
                if (tiWarf[i] < 3 && s.st[size_t(s.traegt[size_t(i)])].art < SG_SCHWER && laenge(p.pos - w.sgOrt(SG_KARREN)) < 7) hilfe(p.pos, 3.3f, "werfen!", 1, i);
            } else if (const int b = w.sgBei(i); b >= 0 && tiNahm[i] < 4)
                hilfe(w.sgOrt(s.st[size_t(b)].o), 1.3f, "nehmen", 0, i);
        }
    }
    if (!w.taLaeuft() || w.tauchen.fertig || w.tauchen.pause) return;
    const auto& s = w.tauchen;
    if (frei) {
        viewText(TextFormat("Tauchgang %d von %d", w.spiel.runde, TA_RUNDEN), 150, 18, 26, GOLDGELB, 1);
        viewText(TextFormat("Schätze %d von %d", std::min(s.hat, s.soll), s.soll), 150, 48, 24, WHITE, 1);
        if (const int z = w.taZeit(); z > 0) {
            const float u = 1 - float(s.uhr) / float(z);
            kuStand(u, u < .25f ? Color{255, 120, 96, 255} : Color{130, 220, 255, 255}, 150, 82, 190);
        }
    }
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || s.schlapp[size_t(i)]) continue;
        const float l = s.luft[size_t(i)];
        if (p.computer || !viewArt[i] || tiStups[i] >= 3) continue;
        for (auto& b : s.blasen)
            if (b.t > 24 && !b.stups && laenge(w.taOrt(b.o) - p.pos) < 2.4f && l > .7f)
                for (int k = 0; k < 4; k++)
                    if (k != i && w.sp[size_t(k)].aktiv && s.luft[size_t(k)] < .6f) {
                        hilfe(w.taOrt(b.o), 2, "stupsen!", 1, i), k = 9;
                        break;
                    }
    }
}
static bool tiefeZeile(const Welt& w) {
    const bool viele = w.spielerzahl() > 1;
    if (w.spiel.art == SA::Strandgut) {
        const auto& s = w.strandgut;
        const bool zieht = std::any_of(s.krabbe.begin(), s.krabbe.end(), [](auto& k) { return k.z == 2; });
        bool schwer = false;
        for (int i = 0; i < 4; i++) schwer |= s.traegt[size_t(i)] >= 0 && s.st[size_t(s.traegt[size_t(i)])].art >= SG_SCHWER && !w.sgHilft(i);
        float wie = 0;
        const FP z = w.flutPhase(&wie);
        viewText(s.fertig                                     ? "Alles ist wieder da!"
                 : w.wellenPause > 0                          ? "Strandgut bergen"
                 : s.pause                                    ? "Geschafft! Die nächste Welle bringt noch mehr"
                 : z == FP::Warnt || z == FP::Trifft          ? viele ? "Die Welle kommt! Weg vom nassen Sand!" : "Die Welle kommt! Weg vom nassen Sand!"
                 : zieht                                      ? viele ? "Eine Krabbe klaut! Haut sie mit A" : "Eine Krabbe klaut! Hau sie mit A"
                 : schwer && viele                            ? "Das ist schwer! Lauft zu zweit nebeneinander"
                 : viele                                      ? "Nehmt die Sachen mit Y und bringt sie zum Karren!"
                                                              : "Nimm die Sachen mit Y und bring sie zum Karren!",
                 640, 8, 30, WHITE, 1);
        return true;
    }
    if (w.spiel.art != SA::Tauchen) return false;
    const auto& s = w.tauchen;
    bool schlapp = false, knapp = false, gross = false;
    for (int i = 0; i < 4; i++)
        if (w.sp[size_t(i)].aktiv) schlapp |= s.schlapp[size_t(i)] > 0, knapp |= s.luft[size_t(i)] < .28f, gross |= s.traegt[size_t(i)] == TA_GROSS && !w.taHilft(i);
    viewText(s.fertig                  ? "Alle Schätze gehoben! Auftauchen!"
             : w.wellenPause > 0       ? "Schatztauchen"
             : s.pause                 ? w.spiel.runde == TA_RUNDEN ? "Geschafft! Gleich wird es dunkel" : "Geschafft! Gleich kommt eine Strömung"
             : schlapp && viele        ? "Keine Luft mehr! Schwimmt hin und holt euren Freund"
             : knapp                   ? "Die Luft wird knapp! Schnell zu einer dicken Blase"
             : gross && viele          ? "Die Truhe ist schwer! Schwimmt zu zweit"
             : w.spiel.runde == 1      ? viele ? "Holt Schätze aus offenen Muscheln und bringt sie zum Korb!" : "Hol Schätze aus offenen Muscheln und bring sie zum Korb!"
             : w.spiel.runde == 2      ? "Die Strömung zieht! Mit B schwimmt ihr kräftig dagegen"
                                       : "Quallen leuchten, aber sie kitzeln!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool tiefeEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto platsch = [&](float gr) { ringsum(FA::Staub, o, .2f, 8, .6f * gr, 28, {240, 252, 255, 255}, .06f, .08f), plus(FA::Ring, o, .06f, 1.6f * gr, 24, {240, 252, 255, 255}); };
    auto blub = [&](int n, float gr) {
        for (int k = 0; k < n; k++) plus(FA::Ring, o + V2{zf() * 1.4f - .7f, zf() * .8f - .4f}, .5f + zf(), gr * (.6f + .7f * zf()), 40 + 20 * zf(), LUFTBLAU, {zf() * .04f - .02f, .04f + .03f * zf(), 0});
    };
    switch (e.art) {
        case EA::SgNimmt: tiNahm[i]++, plus(FA::Ring, o, .3f, 1.1f, 14, SG_BUNT[std::clamp(int(e.nach.x), 0, SG_ARTEN - 1)]); return true;
        case EA::SgWirft: tiWarf[i]++; return true;
        case EA::EiSchwer:
            if (!w.sgLaeuft()) return false;
            tasteNein(w, i, 'B', "Zu schwer zum Springen!");
            return true;
        case EA::SgLegt: ringsum(FA::Staub, o, .15f, 6, .45f, 22, {244, 220, 164, 255}, .05f, .03f); return true;
        case EA::SgFaengt: ringsum(FA::Stern, o, 2, 6, .35f, 26, GOLDGELB, .06f, .06f), sagtEinmal("Gefangen!", o, GOLDGELB); return true;
        case EA::SgDrin:
            ringsum(FA::Stern, o, 1.2f, 9, .42f, 32, SG_BUNT[std::clamp(int(e.nach.x), 0, SG_ARTEN - 1)], .07f, .1f);
            if (e.nach.x >= SG_SCHWER) wackel = std::max(wackel, .15f);
            sagtEinmal(e.nach.z < 1 ? "Alles drin!" : e.nach.x >= SG_SCHWER ? "Hau ruck!" : "Drin!", o + V2{0, -.6f}, GOLDGELB);
            return true;
        case EA::SgSpuelt: platsch(1); return true;
        case EA::SgAnspuelt: platsch(.7f); return true;
        case EA::SgKrabbe: melden("Eine Krabbe will auch etwas haben!", {255, 150, 120, 255}, 80); return true;
        case EA::SgKrabbeHat: sagtEinmal("Meins!", o, {255, 150, 120, 255}); return true;
        case EA::SgKrabbeWeg: ringsum(FA::Stern, o, .6f, 7, .4f, 28, WHITE, .07f, .08f), sagtEinmal("Autsch, schon gut!", o, WHITE); return true;
        case EA::SgRunde: melden(e.wert < 3 ? "Vorsicht, jetzt kommen Krabben!" : "Zum Schluss die schweren Sachen!", GOLDGELB, 110); return true;
        case EA::SgKnapp: melden("Nur noch eine Welle!", {255, 170, 130, 255}, 80); return true;
        case EA::SgNochmal: melden("Noch einmal, jetzt mit weniger Sachen!", LUFTBLAU, 130); return true;
        case EA::SgFertig:
            for (int k = 0; k < 3; k++) ringsum(FA::Stern, w.sgOrt(SG_KARREN) + V2{k * 2.f - 2, 0}, 1.5f, 10, .5f, 50, SG_BUNT[k], .09f, .12f);
            return true;
        case EA::TaStoss: blub(4, .22f); return true;
        case EA::TaStupst:
            if (e.nach.x < -1.5f) return blub(2, .2f), tasteNein(w, i, 'A', "Keine Blase da!"), true;
            tiStups[i]++, tasteJa(w, i, 'A', ""), blub(3, .3f), plus(FA::Ring, o, .8f, 1.6f, 14, WHITE); return true;
        case EA::TaBlase: blub(3, .25f); return true;
        case EA::TaAtmet: blub(7, .26f), sagtEinmal(e.nach.x >= 0 ? "Danke!" : "Aaah!", o, LUFTBLAU); return true;
        case EA::TaGerettet: blub(12, .32f), sagtEinmal("Wieder da!", o, GOLDGELB), ringsum(FA::Stern, o, 1.3f, 8, .42f, 32, GOLDGELB, .07f, .08f); return true;
        case EA::TaKnapp: sagtEinmal("Luft!", o, {255, 140, 120, 255}); return true;
        case EA::TaSchlapp: blub(9, .35f), sagtEinmal("Blubb!", o, LUFTBLAU); return true;
        case EA::TaAuf: blub(2, .16f); return true;
        case EA::TaSchnapp: sagtEinmal("Schnapp!", o, {220, 190, 255, 255}), ringsum(FA::Staub, o, .3f, 7, .5f, 24, {244, 220, 164, 255}, .06f, .04f); return true;
        case EA::TaNimmt: ringsum(FA::Stern, o, .7f, 6, .36f, 26, GOLDGELB, .05f, .07f), sagtEinmal(e.nach.x == TA_GROSS ? "Eine Truhe!" : e.nach.x == 1 ? "Ein Kelch!" : e.nach.x == 2 ? "Münzen!" : "Eine Perle!", o, GOLDGELB); return true;
        case EA::TaFaellt: blub(3, .2f), sagtEinmal("Hoppla!", o, WHITE); return true;
        case EA::TaKitzelt: ringsum(FA::Stern, o, 1.2f, 8, .36f, 26, {255, 170, 220, 255}, .07f, .05f), sagtEinmal("Hihihi!", o, {255, 170, 220, 255}); return true;
        case EA::TaDrin: ringsum(FA::Stern, o, 1.2f, 10, .45f, 34, GOLDGELB, .08f, .1f), sagtEinmal(e.nach.z < 1 ? "Alle Schätze!" : "Drin!", o, GOLDGELB); return true;
        case EA::TaRunde: melden(e.wert < 3 ? "Eine Strömung! B ist ein kräftiger Schwimmstoß" : "Es ist dunkel. Die Quallen leuchten, aber sie kitzeln!", GOLDGELB, 130); return true;
        case EA::TaEile: melden("Beeilt euch, gleich wird der Korb hochgezogen!", {255, 170, 130, 255}, 100); return true;
        case EA::TaNochmal: melden("Noch einmal, jetzt mit mehr Luftblasen!", LUFTBLAU, 120); return true;
        case EA::TaGeschafft: ringsum(FA::Stern, w.feldMitte(), 1.4f, 14, .5f, 44, GOLDGELB, .1f, .1f); return true;
        case EA::TaFertig:
            for (int k = 0; k < 3; k++) ringsum(FA::Stern, w.feldMitte() + V2{k * 2.f - 2, 0}, 1.5f, 10, .5f, 50, GOLDGELB, .09f, .12f);
            return true;
        default: return false;
    }
}
