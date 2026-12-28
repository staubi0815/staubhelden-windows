// Wolken (W-1 bis W-6): Aufwind, Federn, Kapitän Flitz und die Watte am Rand. Regeln in src/sim/wolke.cpp. Nur für view.cpp, vor moor.h, dort wird es aufgerufen
static const Color WOWIND{214, 244, 255, 255}, WOGOLD{255, 224, 130, 255}, WOSCHATTEN{120, 140, 200, 255};
static std::array<int, 4> woGelernt{};  // so lange hat dieser Held schon im Aufwind gehangen. Dann braucht er den Hinweis nicht mehr
static int woFederUhr = 0, woFederArt = 0;  // die Anzeige hüpft: 1 eine weg, 2 eine dazu
constexpr int WO_FALL = 16, WO_HOLT = 40;  // so lange fällt einer, dann hat ihn Flitz, danach wirft er ihn hoch
static float woFallHoch(int n) { return n < WO_FALL ? -4.6f * float(n * n) / float(WO_FALL * WO_FALL) : -4.6f + 5.f * stGlatt(std::min(1.f, float(n - WO_FALL) / float(WO_HOLT - WO_FALL))); }
static int woWaage(const Welt& w, float weit = 26) {  // welche Waage gerade im Bild ist
    for (size_t k = 0; k < w.plan.zwei.size(); k++)
        if (w.plan.zwei[k].art == 9 && imBlick(w.waOrt(int(k), 1), weit)) return int(k);
    return -1;
}
static float vzDeck(const Welt& w, int i);  // vz: vogelzug.h
static float woDeck(const Welt& w, int i) {
    if (w.vzFliegt()) return vzDeck(w, i);
    if (const int k = woWaage(w); k >= 0 && !w.zwei[size_t(k)].offen)
        for (int g = 0; g < 3; g++)
            if (w.waage.wer[size_t(g)] == i) return .16f + w.waHoch(g);
    if (const int n = w.nass[size_t(i)]) return woFallHoch(n);
    return w.hopser.fliegt[size_t(i)] ? w.wurfHoch(i) : 0;
}
static const char *doPose(const Welt& w, int i), *hgPose(const Welt& w, int i), *vzPose(const Welt& w, int i);
static const char* woPose(const Welt& w, int i) {
    const auto& p = w.sp[size_t(i)];
    if (const char* n = vzPose(w, i)) return n;
    if (const char* n = hgPose(w, i)) return n;
    if (const char* n = doPose(w, i)) return n;
    if (w.nass[size_t(i)]) return w.nass[size_t(i)] < WO_FALL ? "Cheer" : "Sit_Floor_Idle";
    return w.hopser.fliegt[size_t(i)] || (p.traegt && p.z == SZ::Luft && w.windBei(p.pos, .2f) >= 0) ? "Cheer" : nullptr;
}
static void woFlitz(V2 p, float y, float dreh, float gr, float schlag, float neigt = 0) {
    stelle(T_WO_FLITZ, p, y, dreh, gr).form[3] = neigt;
    const V2 q{cosf(dreh), -sinf(dreh)};
    for (float s : {-1.f, 1.f}) {
        auto& l = stelle(T_WO_FLUEGEL, p + q * (s * .3f * gr), y + .08f * gr, dreh, gr);
        l.form[0] = s, l.form[3] = -s * schlag;
    }
}
static void woEingewickelt(const Welt& w), woWaageBild(const Welt& w), doBild(const Welt& w), doBoden(const Welt& w), doTakt(const Welt& w), doZeichen(const Welt& w);  // do: donner.h
static void hgBild(const Welt& w), hgBoden(const Welt& w), hgTakt(const Welt& w), hgZeichen(const Welt& w);  // hg: hagel.h
static void vzBild(const Welt& w), vzBoden(const Welt& w), vzTakt(const Welt& w), vzZeichen(const Welt& w);
static void wiBild(const Welt& w), wiBoden(const Welt& w), wiTakt(const Welt& w), wiZeichen(const Welt& w);  // wi: winde.h
static void niBild(const Welt& w), niBoden(const Welt& w), niTakt(const Welt& w), niZeichen(const Welt& w);  // ni: nimbus.h
static void chBild(const Welt& w), chBoden(const Welt& w), chTakt(const Welt& w), chZeichen(const Welt& w);  // chor.h, die Zugabe
static bool chEreignis(const Welt& w, const Ereignis& e);
static bool niEreignis(const Welt& w, const Ereignis& e), niDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static bool wiEreignis(const Welt& w, const Ereignis& e), wiDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static bool vzTierBild(const Welt& w, int i), vzEreignis(const Welt& w, const Ereignis& e), vzDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static bool hgTierBild(const Welt& w, int i), hgEreignis(const Welt& w, const Ereignis& e), hgDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static bool doTierBild(const Welt& w, int i), doEreignis(const Welt& w, const Ereignis& e), doDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);
static void woBild(const Welt& w) {
    woEingewickelt(w), woWaageBild(w), doBild(w), hgBild(w), vzBild(w), wiBild(w), niBild(w), chBild(w);
    const float T = w.takt;
    for (size_t k = 0; k < w.plan.blatt.size(); k++) {
        const auto& b = w.plan.blatt[k];
        if (!b.wind || !imBlick(b.pos, 30)) continue;
        for (int n = 0; n < 4; n++) {  // Federn treiben im Kreis nach oben
            const float u = fmodf(T * .011f + n * .25f + k * .13f, 1.f), a = T * .045f + n * 1.7f + k, r = b.r * (.55f + .25f * sinf(n * 2.f));
            stelle(T_WO_FEDER, b.pos + V2{cosf(a) * r, sinf(a) * r * .8f}, -1.2f + 5.4f * u, a, .62f * std::min({1.f, u * 7, (1 - u) * 5}), .5f * sinf(T * .06f + n));
        }
    }
    for (int i = 0; i < MAX_SPIELER; i++) {  // Flitz fängt den, der fällt
        const auto& p = w.sp[size_t(i)];
        const int n = w.nass[size_t(i)];
        if (!p.aktiv) continue;
        const V2 hin = (n ? w.sicher[size_t(i)] : moSpuck[size_t(i)].pos) - p.pos;
        const float dreh = laenge(hin) > .3f ? atan2f(hin.x, hin.z) : 0;
        if (n >= 4) {
            const float da = stGlatt(std::clamp(float(n - 4) / float(WO_FALL - 4), 0.f, 1.f));
            woFlitz(p.pos - norm(laenge(hin) > .3f ? hin : V2{1, 0}) * (6 * (1 - da)), woFallHoch(std::max(n, WO_FALL)) - .35f, dreh, 1.5f, .75f * sinf(T * .55f));
        }
        const int seit = w.takt - moSpuck[size_t(i)].seit;  // danach dreht er ab
        if (seit < 0 || seit > 50 || n) continue;
        const V2 v = vorn(moSpuck[size_t(i)].dreh), q{v.z, -v.x};
        woFlitz(moSpuck[size_t(i)].pos + v * (seit * .05f) + q * (seit * seit * .005f), -.2f + seit * seit * .0032f, moSpuck[size_t(i)].dreh + seit * .02f, 1.5f, .6f * sinf(T * .5f), -.012f * seit);
    }
}
// ---------- Ballonspinne ----------
constexpr float SP_FALL = 1.6f;  // von hier plumpst sie
static bool woTierBild(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    if (g.art != Art::Spinne) return vzTierBild(w, i) || hgTierBild(w, i) || doTierBild(w, i);
    const float T = w.takt + i * 37, neu = entsteht(g) ? std::min(1.f, g.t / 34.f) : 1, dreh = atan2f(g.blick.x, g.blick.z), mal = 1.15f;
    Toenung t = toenung(g);
    if (t.s < .05f) t.c = {70, 186, 214, 255}, t.s = .62f;  // himmelblau, damit sie zwischen den Knochen auffällt
    const bool liegt = g.zahl == 2;
    const float h = spinneHoch(g) + 5 * (1 - neu), wind = .10f * sinf(T * .045f), u = float(g.frist);
    if (liegt) {  // auf dem Rücken, die Beine zappeln. Der Ballon ist weg
        const float fall = std::min(1.f, u / 12), hops = u < 34 ? .35f * fabsf(sinf(u * .2f)) * (1 - u / 34) : 0;
        auto& l = stelle(T_WO_SPINNE, g.pos, 1.15f * mal * fall + SP_FALL * (1 - fall) + hops, dreh + .1f * sinf(T * .35f), mal, 0, t.c, t.s);
        l.form[3] = PI * fall + .12f * sinf(T * .5f);
        l.form[1] = 1 + .06f * sinf(T * .6f);
        if (u < 70) stelle(T_WO_BALLON, g.pos + V2{u * .03f, -u * .015f}, SP_FALL + 2.4f + u * .09f, T * .1f, .9f * (1 - u / 90)).form[3] = .4f * sinf(u * .2f);
        return true;
    }
    const V2 ob = g.pos + V2{wind * 2.2f, 0};
    auto& l = stelle(T_WO_SPINNE, g.pos + V2{wind, 0}, h, dreh, mal, 0, t.c, t.s);
    l.form[3] = wind * .8f, l.form[1] = 1 + .04f * sinf(T * .11f) + (g.zahl == 4 ? .05f * sinf(T * .5f) : 0);
    const float oben = h + 3.15f + .08f * sinf(T * .06f);
    stelle(T_WO_BALLON, ob, oben, T * .01f, .95f).form[3] = wind;
    auto& f = stelle(T_WO_FADEN, g.pos + V2{wind, 0}, h + .8f, 0, 1.3f);
    f.form[1] = (oben - 1.75f - h - .7f) / 1.3f;
    leuchte(g.pos, 3.f, .4f);
    return true;
}
// ---------- Wolkenwaage ----------
static const Color WAAGEN[3] = {{255, 170, 120, 255}, {255, 224, 120, 255}, {150, 214, 255, 255}};
static float woBruecke = 0;  // so weit ist die Wolkenbrücke schon da
static void woWaageBild(const Welt& w) {
    const int k = woWaage(w, 34);
    if (k < 0) return;
    const auto& z = w.zwei[size_t(k)];
    const auto& s = w.waage;
    const V2 m = w.waOrt(k, 1);
    const float T = w.takt, breit = laenge(w.waOrt(k, 2) - w.waOrt(k, 0)), auf = z.offen ? 1.f : 0.f, neigt = auf ? 0.f : -atanf(.84f * s.kipp / breit);
    auto& b = stelle(T_WO_FADEN, m + V2{breit * .5f * cosf(neigt), -1.5f}, .55f + sinf(neigt) * breit * .5f, 0, 1, 0, {255, 214, 130, 255}, .5f);  // der Balken hinter den Wolken
    b.form[0] = b.form[2] = 4.5f, b.form[1] = breit, b.form[3] = PI / 2 + neigt;
    auto& st = stelle(T_WO_FADEN, m + V2{0, -1.5f}, -.2f, 0, 1, 0, {214, 170, 110, 255}, .5f);
    st.form[0] = st.form[2] = 6, st.form[1] = .8f;
    for (int g = 0; g < 3; g++) {
        const bool da = s.wer[size_t(g)] >= 0;
        auto& l = stelle(T_WO_WATTE1, w.waOrt(k, g), (auf ? 0 : w.waHoch(g)) - .42f + (da || auf ? 0 : .05f * sinf(T * .07f + g * 2)), g * .7f, 1.45f, 0, WAAGEN[g], .32f);
        l.form[1] = .8f, l.form[2] = 1.35f;
    }
    if (woBruecke <= 0) return;
    const V2 o = w.plan.zwei[size_t(k)].ort;
    for (int x = 0; x < 9; x++)
        for (int q = 0; q < 4; q++) {
            const float u = std::clamp(woBruecke * 14 - x - .4f * q, 0.f, 1.f), gr = u * (1.25f - .25f * cosf(u * PI * 2) * (u < 1));
            if (gr <= .02f) continue;
            auto& l = stelle((x + q) % 2 ? T_WO_WATTE1 : T_WO_WATTE2, o + V2{(x - 4) * 1.45f + .2f * (q % 2), (q - 1.5f) * 1.55f}, -.62f + .04f * sinf(T * .05f + x + q), x * 1.7f + q, gr * 1.35f);
            l.form[1] = .72f, l.form[2] = 1.2f;
        }
}
static void woWaageZeichen(const Welt& w) {
    const int k = woWaage(w, 18);
    if (k < 0 || w.zwei[size_t(k)].offen || w.kampf >= 0) return;
    const auto& s = w.waage;
    int da = 0;
    bool nah = false;
    for (int g = 0; g < 3; g++) da += s.wer[size_t(g)] >= 0;
    for (auto& p : w.sp) nah |= p.aktiv && laenge(p.pos - w.waOrt(k, 1)) < 8;
    if (!nah) return;
    const Vector2 mitte = bildOrt({w.waOrt(k, 1).x, 4.6f, w.waOrt(k, 1).z}, kam);
    for (int n = 0; n < WA_SCHWUNG; n++) {  // so viel Schwung ist schon da
        const Vector2 o{mitte.x + (float(n) - float(WA_SCHWUNG - 1) / 2) * 46.f, std::max(150.f, mitte.y)};
        const bool an = n < s.schwung;
        DrawPoly(o, 6, an ? 19 + 6 * s.stoss * (n == s.schwung - 1) : 17, 0, an ? WOGOLD : Color{50, 40, 80, 170});
        DrawPolyLinesEx(o, 6, an ? 21 : 18, 0, 3, {40, 30, 62, 230});
    }
    for (int g = 0; g < 3; g++) {
        const V2 q = w.waOrt(k, g);
        const int i = s.wer[size_t(g)];
        const Vector2 b = bildOrt({q.x, i < 0 ? 1.2f : 3.1f, q.z}, kam);
        if (i < 0) {
            viewText(da ? "Hier fehlt einer!" : "drauf!", b.x, b.y + 4 * sinf(w.takt * .12f + g), 28, WAAGEN[g], 1);
            continue;
        }
        const auto& p = w.sp[size_t(i)];
        if (!viewArt[i] || p.computer || !s.laeuft) continue;
        const float unten = (g ? 1.f : -1.f) * s.kipp;
        const Vector2 o{b.x, std::clamp(b.y - 8, 200.f, 560.f)};
        if (g == 1) tastenRing(o, s.gerade() && s.bereit && !s.ruhe, viewArt[i] == 2, s.gerade() && s.bereit ? "Jetzt! Schwung!" : "warten …", w.takt, false, 0);
        else if (unten > .25f) tastenRing(o, std::clamp((unten - .25f) / .7f, 0.f, 1.f), viewArt[i] == 2, "unten! Springen!", w.takt, false, 2);
        else viewText(unten < -.25f ? "oben: warten …" : "gleich …", o.x, o.y, 26, WHITE, 1);
    }
}
static void woEingewickelt(const Welt& w) {  // Fäden rund um den Helden, je länger er zappelt, desto weniger
    for (auto& p : w.sp)
        if (p.aktiv && p.fest > 0)
            for (int k = 0; k < 2 + p.fest / 36; k++) {
                const float a = k * 1.9f + w.takt * .01f, h = .25f + .2f * k;
                for (int n = 0; n < 6; n++) {
                    const float b = a + n * 1.047f;
                    auto& l = stelle(T_WO_FADEN, p.pos + V2{sinf(b), cosf(b)} * .56f, h + .06f * sinf(w.takt * .5f + n), b + PI / 2 - .52f, 1.9f);
                    l.form[1] = .3f, l.kipp = PI / 2;
                }
            }
}
static void woBoden(const Welt& w) {
    doBoden(w), hgBoden(w), vzBoden(w), wiBoden(w), niBoden(w), chBoden(w);
    if (const int k = woWaage(w); k >= 0 && !w.zwei[size_t(k)].offen)
        for (int g = 0; g < 3; g++) kreis(w.waOrt(k, g), .07f + .16f + w.waHoch(g), WA_R, w.waage.wer[size_t(g)] >= 0 ? WAAGEN[g] : mitA(WAAGEN[g], .55f + .4f * sinf(w.takt * .12f)), .14f, w.waage.wer[size_t(g)] >= 0 ? .28f : .12f);
    for (auto& g : w.ge)  // Schatten und Zielring: Hier kommt sie herunter
        if (g.lebt && g.art == Art::Spinne && g.zahl != 2 && imBlick(g.pos, 24)) kreis(g.pos, .045f, .75f - .1f * spinneHoch(g), {70, 40, 110, 120}, .06f, .3f);
    const float T = w.takt;
    for (size_t k = 0; k < w.plan.blatt.size(); k++) {
        const auto& b = w.plan.blatt[k];
        if (!b.wind || !imBlick(b.pos, 32)) continue;
        for (int n = 0; n < 5; n++) {  // Ringe steigen auf
            const float u = fmodf(T * .013f + n * .2f, 1.f), hell = std::min({1.f, u * 5, (1 - u) * 3});
            kreis(b.pos, -1.4f + 5.2f * u, b.r * (1.06f - .16f * u + .05f * sinf(u * 9 + T * .05f)), mitA(WOWIND, .85f * hell), .10f, .05f * hell);
        }
        kreis(b.pos, .04f, b.r, mitA(WHITE, .7f), .09f, .16f + .05f * sinf(T * .1f));
    }
    for (int i = 0; i < MAX_SPIELER; i++)  // wer schwebt, sieht genau, wo er gerade landen würde
        if (const auto& p = w.sp[size_t(i)]; p.aktiv && p.z == SZ::Luft && p.y > .5f) kreis(p.pos, .06f, .55f, w.plan.uferBei(p.pos) >= 0 ? SPF[i] : Color{255, 130, 130, 255}, .1f, .25f);
}
static void woTakt(const Welt& w) {
    doTakt(w), hgTakt(w), vzTakt(w), wiTakt(w), niTakt(w), chTakt(w);
    if (w.takt < 3) woGelernt = {}, woFederUhr = 0, woBruecke = 0;
    bool offen = false;
    for (size_t k = 0; k < w.zwei.size(); k++) offen |= w.plan.zwei[k].art == 9 && w.zwei[k].offen;
    woBruecke = offen ? w.takt < 8 ? 1.f : std::min(1.f, woBruecke + .012f) : 0;
    woFederUhr = std::max(0, woFederUhr - 1);
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.z != SZ::Luft || !p.traegt) continue;
        if (w.windBei(p.pos, .2f) >= 0) woGelernt[size_t(i)]++;
        if (w.takt % 5 == i) plus(FA::Funke, p.pos + V2{(zf() - .5f) * .7f, (zf() - .5f) * .5f}, p.y - .1f, .3f, 22, WOWIND, {0, -.03f, 0});
    }
    for (auto& b : w.plan.boe) {  // Blätter und Streifen ziehen quer durchs Bild, ein paar schon kurz davor
        const float mx = std::clamp(kam.target.x, b.a, b.b), v = w.boeBei({mx, 0}), bald = w.boeBei({mx, 0}, 45);
        if (fabsf(mx - kam.target.x) > 16 || (v == 0 && (bald == 0 || w.takt % 4))) continue;
        const float x = std::clamp(kam.target.x + (zf() - .5f) * 30, b.a, b.b), s = b.dahin * (v == 0 ? .09f : .26f);
        plus(FA::Funke, {x, kam.target.z - b.dahin * (4 + 7 * zf())}, .6f + 2.6f * zf(), v == 0 ? .3f : .42f, 46, mitA(WHITE, .9f), {.02f * (zf() - .5f), .01f * (zf() - .5f), s});
        if (v != 0 && w.takt % 3 == 0) plus(FA::Staub, {x, kam.target.z - b.dahin * (3 + 6 * zf())}, .5f + 2 * zf(), .8f, 40, mitA(WHITE, .45f), {0, 0, s * .9f});
    }
    for (size_t k = 0; k < w.plan.blatt.size(); k++)
        if (const auto& b = w.plan.blatt[k]; b.wind && (w.takt + int(k)) % 4 == 0 && imBlick(b.pos, 24)) plus(FA::Funke, b.pos + V2{(zf() - .5f) * 2 * b.r, (zf() - .5f) * 1.7f * b.r}, -1.f + zf(), .28f, 46, mitA(WHITE, .9f), {0, .085f, 0});
}
static void woFederBild(float x, float y, float gr, bool da, float kipp) {  // eine Feder aus einem Blatt und dem Kiel
    const float a = .55f + kipp, c = cosf(a), s = sinf(a);
    auto o = [&](float u, float v) { return Vector2{x + (u * c + v * s) * gr, y + (u * s - v * c) * gr}; };
    for (int rand = 1; rand >= 0; rand--) {
        const float g = rand ? 1.22f : 1;
        const Color f = rand ? Color{46, 34, 72, 235} : da ? Color{252, 252, 255, 255} : Color{104, 96, 138, 210};
        for (int n = 0; n < 8; n++) {
            auto b = [&](int m) { return .30f * g * powf(sinf(PI * (.06f + .9f * float(m) / 8)), .7f); };
            const float v0 = (-.42f + float(n) / 8) * g + .04f, v1 = (-.42f + float(n + 1) / 8) * g + .04f;
            DrawTriangle(o(-b(n), v0), o(b(n + 1), v1), o(-b(n + 1), v1), f), DrawTriangle(o(-b(n), v0), o(b(n), v0), o(b(n + 1), v1), f);
            DrawTriangle(o(-b(n), v0), o(-b(n + 1), v1), o(b(n + 1), v1), f), DrawTriangle(o(-b(n), v0), o(b(n + 1), v1), o(b(n), v0), f);
        }
    }
    DrawLineEx(o(0, -.68f), o(.02f, .4f), std::max(1.5f, gr * .07f), da ? Color{226, 190, 110, 255} : Color{130, 122, 160, 255});
}
static void woZeichen(const Welt& w) {
    if (w.wahlZeit || w.gewonnen) return;
    const float x0 = 46, hops = woFederUhr > 0 ? fabsf(sinf(woFederUhr * .25f)) * std::min(1.f, woFederUhr / 30.f) : 0;
    const float y = 36;  // links oben: In der Mitte stehen Bossleiste und Schilder
    DrawRectangleRounded({x0 - 30, y - 24, 34.f * (FEDERN - 1) + 60, 48}, .6f, 8, {40, 30, 62, 170});
    for (int k = 0; k < FEDERN; k++) {
        const bool da = k < w.federn, neu = woFederUhr > 0 && k == (woFederArt == 1 ? w.federn : w.federn - 1);
        woFederBild(x0 + 34 * k, y - (neu ? 12 * hops : 0), neu ? 38 + 12 * hops : 38, da || (neu && woFederArt == 1 && woFederUhr / 5 % 2), .08f * sinf(w.takt * .04f + k));
    }
    woWaageZeichen(w), doZeichen(w), hgZeichen(w), vzZeichen(w), wiZeichen(w), niZeichen(w), chZeichen(w);
    std::array<int, MAX_SPIELER> bei{-1, -1, -1, -1};  // je Aufwind ein Hinweis, unter ihm: Der Nächste ist dran
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase || w.nass[size_t(i)] || w.hopser.fliegt[size_t(i)] || w.kampf >= 0 || woGelernt[size_t(i)] > 240) continue;
        if (p.z == SZ::Luft && p.traegt) {
            const Vector2 b = bildOrt({p.pos.x, 2.9f + p.y, p.pos.z}, kam);
            tastenRing({std::clamp(b.x, 90.f, 1190.f), std::clamp(b.y - 20, 190.f, 560.f)}, 1, viewArt[i] == 2, w.windBei(p.pos, .2f) >= 0 ? "festhalten!" : "loslassen: landen", w.takt, false, 2);
        } else
            bei[size_t(i)] = w.windBei(p.pos, 3.2f);
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        const int n = bei[size_t(i)];
        if (n < 0) continue;
        const V2 m = w.plan.blatt[size_t(n)].pos;
        bool naeher = false;
        for (int k = 0; k < MAX_SPIELER; k++) naeher |= k != i && bei[size_t(k)] == n && laenge(w.sp[size_t(k)].pos - m) + (k < i ? 0.f : .01f) < laenge(w.sp[size_t(i)].pos - m);
        if (naeher) continue;
        const Vector2 b = bildOrt({m.x, 0, m.z + 1.6f}, kam);
        tastenRing({std::clamp(b.x, 130.f, 1150.f), std::clamp(b.y + 62, 220.f, 560.f)}, 0, viewArt[i] == 2, "hinein und festhalten!", w.takt, false, 2);
    }
}
static bool woEreignis(const Welt& w, const Ereignis& e) {
    if (chEreignis(w, e) || niEreignis(w, e) || wiEreignis(w, e) || vzEreignis(w, e) || hgEreignis(w, e) || doEreignis(w, e)) return true;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    switch (e.art) {
        case EA::ZweiFasst: plus(FA::Ring, o, .3f, 1.9f, 18, WOGOLD); return true;
        case EA::ZweiOffen: melden("Geschafft! Die Wolkenbrücke ist da!", WOGOLD, 140), ringsum(FA::Stern, o, 1, 14, .5f, 44, WHITE, .12f, .1f); return true;
        case EA::WaageLos: sagtEinmal("Alle drei da!", o, WOGOLD); return true;
        case EA::WaageHopp: ringsum(FA::Funke, o, .4f, 9, .4f, 22, {150, 255, 170, 255}, .07f, .07f), sagtEinmal("Hopp!", o, {150, 255, 170, 255}); return true;
        case EA::WaageSchwung: ringsum(FA::Stern, o, .8f, 10, .5f, 30, WOGOLD, .08f, .12f), plus(FA::Ring, o, .2f, 3, 22, WOGOLD), sagtEinmal(e.nach.x > 2.5f ? "Und hoch!" : e.nach.x > 1.5f ? "Noch einmal!" : "Schwung!", o, WOGOLD); return true;
        case EA::WaageFalsch: plus(FA::Ring, o, .3f, 1.4f, 16, {255, 96, 84, 255}), sagtEinmal("Zu früh!", o, {255, 120, 100, 255}); return true;
        case EA::WaageKippt: ringsum(FA::Staub, o, .3f, 12, .8f, 28, WHITE, .1f, .04f), melden("Gekippt! Noch einmal!", {255, 190, 150, 255}, 110); return true;
        case EA::SpinneSinkt: plus(FA::Ring, o, .1f, 1.5f, 26, {214, 190, 255, 255}); return true;
        case EA::SpinnePlumpst: ringsum(FA::Staub, o, .2f, 10, .6f, 26, WHITE, .07f, .05f), plus(FA::Ring, o, .1f, 2.4f, 22, WOGOLD), sagtEinmal("Plumps!", o, WOGOLD); return true;
        case EA::SpinneSteigt: ringsum(FA::Funke, o, .5f, 6, .3f, 24, WHITE, .03f, .08f); return true;
        case EA::SpinneZuHoch: sagtEinmal("Zu hoch! Springen!", o, WHITE); return true;
        case EA::WindTraegt: ringsum(FA::Funke, o, .3f, 12, .4f, 30, WOWIND, .05f, .13f), plus(FA::Ring, o, .3f, 3.2f, 24, WHITE); return true;
        case EA::TeichPlumps: ringsum(FA::Staub, o, .1f, 10, .7f, 26, WHITE, .07f, .03f), sagtEinmal("Huch!", o, SPF[i]); return true;
        case EA::TeichSpuckt: {
            const V2 hin = e.nach - o;
            moSpuck[size_t(i)] = {w.takt, laenge(hin) > .3f ? atan2f(hin.x, hin.z) : 0, o};
            ringsum(FA::Funke, o, .8f, 8, .4f, 24, WHITE, .07f, .08f), sagtEinmal("Hab dich!", o, WOGOLD);
            return true;
        }
        case EA::FederWeg:
            woFederUhr = 80, woFederArt = 1;
            if (const int n = int(e.nach.x); n > 0) melden(n == 1 ? "Nur noch eine Feder!" : TextFormat("Noch %d Federn", n), n == 1 ? Color{255, 150, 130, 255} : Color{230, 240, 255, 255}, 100);
            return true;
        case EA::FederDa: woFederUhr = 80, woFederArt = 2, melden("Eine Feder dazu!", WOGOLD, 110); return true;
        case EA::BlattWackelt: case EA::BlattTaucht: case EA::BlattHoch: return true;
        default: return false;
    }
}
static bool woDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer != "flitz") return niDorf(wer, tut, p, dreh, zeit) || wiDorf(wer, tut, p, dreh, zeit) || vzDorf(wer, tut, p, dreh, zeit) || hgDorf(wer, tut, p, dreh, zeit) || doDorf(wer, tut, p, dreh, zeit);
    const bool froh = tut == "jubelt" || tut == "wippt", fliegt = tut == "fliegt" || tut == "ruft";
    woFlitz(p, fliegt ? 1.5f + .15f * sinf(zeit * 2.6f) : .52f + (froh ? .14f * fabsf(sinf(zeit * 4.5f)) : 0), dreh, 1.25f, fliegt ? .7f * sinf(zeit * 13) : froh ? .5f * sinf(zeit * 9) : -1.15f);
    return true;
}
// ---------- Watte am Rand ----------
template <class S, class G>
static void woKulisse(const LevelPlan& p, Zufall& z, S setz, G) {
    const float von = p.wolkeAb < 1e8f ? p.wolkeAb - 1 : -1e9f;  // auf der Levelkarte nur das letzte Stück
    auto land = [&](V2 o, float rand) {
        for (auto& f : p.boden)
            if (!f.nass && f.nachZwei < 0 && f.drin(o, -rand)) return true;
        return false;
    };
    for (auto& f : p.boden) {
        if (f.nass || f.nachZwei >= 0 || f.a.x < von || f.wal == 2) continue;  // in Nimbus' Bauch gibt es keine Watte
        for (int s = 0; s < 4; s++) {
            const bool quer = s < 2;
            for (float t = (quer ? f.a.x : f.a.z) - .4f; t < (quer ? f.b.x : f.b.z) + .4f; t += 1.35f) {
                const float u = t + z.f(-.3f, .3f), ab = .75f + z.f(0, .5f), x = quer ? u : s == 2 ? f.a.x - ab : f.b.x + ab, y = !quer ? u : s == 0 ? f.a.z - ab : f.b.z + ab, g = z.f(.8f, 1.15f), w = z.f(-.5f, .5f) + (z.n() % 2 ? PI : 0);
                if (land({x, y}, .25f)) continue;
                bool steg = false;  // unter einer Zugbrücke liegt die Watte tiefer, sonst quillt sie durch die Bretter
                for (auto& b : p.boden) steg |= b.nachZwei >= 0 && p.zwei[size_t(b.nachZwei)].art >= 11 && b.drin({x, y}, -.7f);
                setz(z.n() % 3 ? "wo_watte1" : s == 0 ? "wo_watte3" : "wo_watte2", x, y, w, s == 1 ? g * .85f : g, (s == 1 ? -.55f : s == 0 ? -.12f : -.38f) - (steg ? .75f : 0));
            }
        }
        if (f.wal) continue;
        for (int i = 0, n = int((f.b.x - f.a.x) * (f.b.z - f.a.z) * .012f); i < n; i++) {  // flache Kissen auf der Wolke, nicht auf dem Weg
            const V2 o{z.f(f.a.x + 1, f.b.x - 1), z.f(f.a.z + 1, f.b.z - 1)};
            float nah = 9;
            for (V2 q : p.weg) nah = std::min(nah, laenge(q - o));
            if (nah > 4) setz("wo_watte2", o.x, o.z, z.f(0, 6), z.f(.6f, .9f), -.22f);
        }
    }
}
