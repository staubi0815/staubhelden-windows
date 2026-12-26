// Die Spaß-Level der Arena: Jahrmarkt mit Krügen, Tortenschlacht, Hüpfburg. Regeln in src/sim/jux.cpp. Wird nur von view.cpp eingebunden
static const Color JU_BUNT[5] = {{255, 122, 140, 255}, {255, 206, 96, 255}, {126, 214, 150, 255}, {120, 190, 255, 255}, {206, 150, 255, 255}};
static const Color SAHNE{255, 250, 238, 255}, TON{222, 134, 88, 255};
struct JuFleck {
    V2 o;
    int start;
    float gr, dreh;
};
struct JuZahl {
    V2 o;
    float h;
    int n, start, wer;
};
static int juJetzt = 0;
static std::vector<JuFleck> juFlecken;
static std::vector<JuZahl> juZahlen;
static bool juDa(const Welt& w, int art) { return w.juLaeuft() && w.jux.art == art; }
static const V2* juMitte(const Welt& w, int& art) {  // der Spielplatz, der gerade zu sehen ist
    static V2 m;
    if (!w.level || !w.plan.arena) return nullptr;
    for (auto& k : w.plan.kampf)
        if (k.spiel == SA::Jux && imBlick(k.f.mitte(), 34)) return art = k.jux, m = k.f.mitte(), &m;
    return nullptr;
}
static void juFleck(V2 o, float gr) {
    if (juFlecken.size() > 26) juFlecken.erase(juFlecken.begin());
    juFlecken.push_back({o, juJetzt, gr, zf() * 6});
}
static void juBonbons(V2 o, float y, int n, float weit) {
    for (int k = 0; k < n; k++) {
        const float a = zf() * 6.283f, v = weit * (.4f + zf());
        fliegt(T_JU_BONBON + int(zf() * 2.99f), {o.x, y, o.z}, {sinf(a) * v, .1f + .12f * zf(), cosf(a) * v}, 1.5f);
    }
}
static void juKonfetti(V2 o, float y, int n, float tempo) {
    for (int k = 0; k < n; k++) {
        const float a = zf() * 6.283f, v = tempo * (.4f + .6f * zf());
        plus(FA::Funke, o, y, .3f + .16f * zf(), 50, JU_BUNT[k % 5], {sinf(a) * v, .03f + .05f * zf(), cosf(a) * v});
    }
}
static void juBoden(const Welt& w) {
    int art = 0;
    const V2* m = juMitte(w, art);
    if (!m) return;
    const V2 h{15, 9.5f};
    if (art == JU_HUEPFEN) {  // bunte Luftkissen, unter jedem gibt der Stoff nach
        for (int k = 0; k < 10; k++) {
            const float x = -h.x + 3 * float(k);
            viereck(*m + V2{x, -h.z}, *m + V2{x + 3, -h.z}, *m + V2{x + 3, h.z}, *m + V2{x, h.z}, .02f, mitA(JU_BUNT[(k * 3) % 5], .86f));
            viereck(*m + V2{x + .5f, -h.z}, *m + V2{x + 1.1f, -h.z}, *m + V2{x + 1.1f, h.z}, *m + V2{x + .5f, h.z}, .024f, {255, 255, 255, 64});
            viereck(*m + V2{x - .07f, -h.z}, *m + V2{x + .07f, -h.z}, *m + V2{x + .07f, h.z}, *m + V2{x - .07f, h.z}, .026f, {120, 84, 140, 90});
        }
    } else {
        const Color A = art == JU_KRUEGE ? Color{255, 214, 142, 255} : Color{255, 196, 214, 255}, B = art == JU_KRUEGE ? Color{240, 146, 104, 255} : Color{255, 246, 226, 255};
        for (int x = 0; x < 10; x++)
            for (int z = 0; z < 6; z++) {
                const V2 o = *m + V2{-h.x + 3 * float(x), -h.z + 3.1667f * float(z)};
                viereck(o, o + V2{3, 0}, o + V2{3, 3.1667f}, o + V2{0, 3.1667f}, .02f, mitA((x + z) % 2 ? A : B, .8f));
            }
        kreis(*m, .024f, 3.1f, mitA(WHITE, .85f), .16f, .25f), kreis(*m, .024f, 7.6f, mitA(WHITE, .6f), .14f, 0);
    }
    for (auto& f : juFlecken) {
        const float t = float(w.takt - f.start), v = std::min(1.f, t / 6) * std::clamp((420 - t) / 60, 0.f, 1.f);
        if (t >= 0 && v > .02f) stelle(T_JU_KLECKS, f.o, .02f, f.dreh, f.gr * v, 0, SAHNE, .1f);
    }
    if (!w.juLaeuft()) return;
    const auto& s = w.jux;
    const Color DU{40, 30, 62, 130};
    if (s.finale && s.riesigH > .1f && !s.fertig) kreis(s.riese, .05f, 2.6f * std::max(.25f, 1 - s.riesigH / 18), DU, .5f, .55f);
    for (auto& q : s.krug)
        if (!q.weg && q.h > 0 && q.h < 13) kreis(q.o, .04f, .62f * (1 - q.h / 15), DU, .5f, .5f);
    for (auto& q : s.torte) kreis(q.o, .045f, q.gross ? .7f : .42f, DU, .5f, .5f);
    for (auto& q : s.ballon)
        if (!q.weg && q.t > 12) kreis(q.o, .045f, .5f, q.art == 1 ? Color{200, 140, 30, 170} : DU, .12f, .3f);
    for (int i = 0; i < 4; i++)
        if (w.sp[size_t(i)].aktiv && s.art == JU_TORTEN && s.laedt[size_t(i)] > 6) kreis(w.sp[size_t(i)].pos, .06f, 1.7f - .7f * std::min(1.f, float(s.laedt[size_t(i)]) / 40), {255, 164, 194, 230}, .12f, .1f);
}
static void juKulisse(const Welt& w, V2 m, int art) {
    const float T = float(w.takt);
    const V2 h{15, 9.5f};
    if (art == JU_HUEPFEN) {
        for (int k = 0; k < 13; k++)
            for (int v : {-1, 1}) stelle(T_JU_WULST, m + V2{-13.8f + 2.3f * float(k), float(v) * (h.z + .55f)}, 0, 0, 1, 0, JU_BUNT[(k + (v > 0)) % 5], .55f).form[1] = 1 + .03f * sinf(T * .06f + float(k));
        for (int v : {-1, 1})
            for (float z : {-7.9f, -5.6f, 5.6f, 7.9f}) stelle(T_JU_WULST, m + V2{float(v) * (h.x + .5f), z}, 0, PI / 2, 1, 0, JU_BUNT[int(z + 9) % 5], .55f);
        for (int v : {-1, 1})
            for (int q : {-1, 1}) stelle(T_JU_TURM, m + V2{float(v) * (h.x + .4f), float(q) * (h.z + .4f)}, 0, 0, 1.05f + .01f * sinf(T * .05f + float(v + q * 2)), 0, JU_BUNT[v > 0 ? 3 : 0], .35f);
        return;
    }
    for (int k = 0; k < 4; k++) stelle(T_JU_BUDE, m + V2{-11.4f + 7.6f * float(k), -h.z - 2.3f}, 0, .06f * (1.5f - float(k)), 1.15f);
    for (int k = 0; k < 4; k++) {  // hinter der Theke winkt je ein Kobold
        auto& l = koboldLage(T_KOBOLD_FROH, m + V2{-11.4f + 7.6f * float(k), -h.z - 2.7f}, 0, T * .1f + float(k), .4f, 1);
        l.ort[1] = 1.0f + .12f * fabsf(sinf(T * .07f + float(k) * 1.3f));
    }
    const float X[5] = {-15.4f, -7.6f, 0, 7.6f, 15.4f};
    for (float x : X) stelle(T_JU_MAST, m + V2{x, -h.z - .9f}, 0, 0, 1);
    for (int k = 0; k < 4; k++)
        for (int j = 1; j < 9; j++) {  // Wimpelketten
            const float u = float(j) / 9, sack = 1.1f * 4 * u * (1 - u);
            stelle(T_JU_FAEHNCHEN, m + V2{X[k] + (X[k + 1] - X[k]) * u, -h.z - .9f}, 4.4f - sack, 0, 1.5f, .14f * sinf(T * .07f + float(j + k * 3)), JU_BUNT[(j + k) % 5], .7f);
        }
    for (int v : {-1, 1}) stelle(T_JU_MAST, m + V2{float(v) * 15.6f, h.z + .7f}, 0, 0, .8f);
}
static void juKrugBild(const Welt& w) {
    const auto& s = w.jux;
    const float T = float(w.takt);
    for (auto& q : s.krug) {
        if (q.weg || q.h > 13) continue;
        const float dreh = float(q.nr) * 1.7f, zit = q.zuend ? .12f * sinf(T * 1.3f) : 0;
        if (q.art == 3) {  // er rennt mit einem ganzen Stapel vorbei
            const float t = T * .55f, d = atan2f(q.blick.x, q.blick.z);
            koboldLage(T_KOBOLD_FROH, q.o, d, t, 1, .95f);
            for (int k = 0; k < 3; k++) stelle(k == 1 ? T_FASS : T_KRUG, q.o + V2{.05f * float(k + 1) * sinf(t * .5f + float(k) * .6f), 0}, 1.42f + .68f * float(k) + .08f * fabsf(sinf(t)), d + float(k), .78f).form[3] = .05f * float(k + 1) * sinf(t * .5f);
            continue;
        }
        const float staucht = q.h <= 0 && q.t < 10 ? .22f * sinf(float(q.t) / 10 * PI) : 0;
        auto& l = stelle(q.art == 1 ? T_JU_VASE : q.art == 2 ? T_JU_KNALL : q.nr % 4 == 3 ? T_FASS : T_KRUG, q.o, q.h, dreh, q.art ? 1.2f : 1.12f);
        l.form[3] = zit, l.form[1] = 1 - staucht, l.form[0] = l.form[2] = 1 + staucht * .6f;
        if (q.art == 1 && (w.takt + q.nr * 13) % 40 == 0 && q.h <= 0) plus(FA::Funke, q.o + V2{zf() - .5f, .2f}, .5f + zf() * .7f, .5f, 26, GOLDGELB, {0, .01f, 0});
    }
    if (!s.finale) return;
    if (!s.fertig) {
        const float r = float(s.ruck) / 14, voll = float(s.hp) / float(std::max(1, s.maxHp));
        const float schnarcht = s.riesigH <= 0 ? .025f * sinf(T * .06f) : 0;
        for (int t : {int(T_JU_RIESE), voll < .75f ? int(T_JU_RISS1) : -1, voll < .5f ? int(T_JU_RISS2) : -1, voll < .25f ? int(T_JU_RISS3) : -1}) {
            if (t < 0) continue;
            auto& l = stelle(t, s.riese, s.riesigH, .25f, 1);
            l.form[3] = .09f * r * sinf(float(s.ruck) * 1.3f), l.form[1] = 1 + schnarcht - .06f * r, l.form[0] = l.form[2] = 1 - schnarcht + .05f * r;
        }
        return;
    }
    const float t = float(s.fertig);  // da sitzt er, reibt sich die Augen und freut sich
    const float hops = t > 70 ? .7f * fabsf(sinf(t * .11f)) : 0;
    auto& l = koboldLage(T_KOBOLD_FROH, s.riese, .3f * sinf(t * .05f), t * .2f, t > 70 ? .8f : .1f, 1.5f);
    l.ort[1] = hops;
    if (t < 70) l.form[1] = 1 + .12f * sinf(t * .13f);
}
static void juWichtBild(const Welt& w, const JuWicht& q) {
    static const Color FARBE[4] = {WHITE, {255, 120, 96, 255}, {160, 190, 255, 255}, {255, 206, 70, 255}};
    static const float TS[4] = {0, .22f, .12f, .42f}, GR[4] = {1.05f, .86f, 1.1f, 1.15f};
    const int a = std::clamp(q.art, 0, 3);
    const float t = float(w.takt) * .5f + float(q.nr) * 1.7f, d = atan2f(q.blick.x, q.blick.z), gr = GR[a];
    const float lauf = std::min(1.f, laenge(q.v) / 2);
    float y = 0;
    auto& l = koboldLage(q.z == 2 ? T_KOBOLD_FROH : T_KOBOLD, q.o, d, q.z == 1 ? t * 1.5f : t, q.z == 2 ? 0 : std::max(.12f, lauf), gr, FARBE[a], TS[a]);
    if (q.z == 2) l.kipp = -.32f, l.form[3] = .12f * sinf(t * .5f), l.form[1] = .92f + .05f * sinf(t * .9f);  // sitzt und lacht
    if (q.z == 1) l.form[3] += .2f * sinf(t * 1.1f);
    if (q.z == 3) {  // holt aus, die Torte über dem Kopf
        l.kipp = q.t < 40 ? -.25f * std::min(1.f, float(q.t) / 20) : .3f;
        if (q.t < 46) stelle(T_JU_TORTE, q.o - q.blick * .1f, 1.95f * gr, t, 1.05f);
    }
    if (q.ruck) l.form[3] += .2f * sinf(float(q.ruck) * 1.4f);
    y = l.ort[1];
    if (q.creme && (q.z == 1 || (q.z == 2 && q.t < 60))) stelle(T_JU_SAHNE, q.o + q.blick * (.44f * gr), y + 1.0f * gr, d, .92f * gr * (q.z == 2 ? 1 - .5f * float(q.t) / 60 : 1), q.z == 2 ? -.32f : 0);
    if (q.art == 2 && !q.z) stelle(T_TOPFLING_DECKEL, q.o + q.blick * .62f, .66f + .04f * sinf(t), d, 1.05f, 0).form[3] = q.ruck ? .5f * sinf(float(q.ruck) * 1.1f) : 0;
    if (q.art == 3 && w.takt % 9 == q.nr % 9) plus(FA::Stern, q.o, 1.4f, .3f, 26, GOLDGELB, {0, .02f, 0}, zf() * 360);
}
static void juTortenBild(const Welt& w) {
    const auto& s = w.jux;
    const float T = float(w.takt);
    for (auto& q : s.wicht) juWichtBild(w, q);
    for (auto& q : s.torte) stelle(T_JU_TORTE, q.o, q.h, T * .12f, q.gross ? 1.75f : 1.1f, .5f * sinf(float(q.t) * .16f));
    for (int i = 0; i < 4; i++) {  // jeder hält die nächste Torte schon in den Händen
        const auto& p = w.sp[size_t(i)];
        const size_t n = size_t(i);
        if (!p.aktiv || p.z == SZ::Blase || s.fertig || s.sahne[n] > 60 || w.takt - s.wurf[n] < 14) continue;
        const float v = std::min(1.f, float(s.laedt[n]) / 40), neu = std::min(1.f, float(w.takt - s.wurf[n] - 14) / 10);
        stelle(T_JU_TORTE, p.pos + p.blick * .1f, p.y + 2.12f + .04f * sinf(T * .2f + float(i)), T * (.02f + .2f * v), neu * (1.02f + .7f * v) * (v >= 1 ? 1 + .05f * sinf(T * .5f) : 1));
    }
    if (!s.finale) return;
    const float r = float(s.ruck) / 14, auf = w.juMund() ? 1.f : 0.f;
    auto& l = stelle(s.fertig ? T_JU_VIEL_SATT : auf > 0 ? T_JU_VIEL_AUF : T_JU_VIEL_ZU, s.riese, s.riesigH, .1f * sinf(T * .03f), 1.25f);
    const float kaut = !s.fertig && !w.juMund() && s.riesigH <= 0 ? .07f * sinf(T * .5f) : .02f * sinf(T * .08f), dick = .14f * (1 - float(std::max(0, s.hp)) / float(std::max(1, s.maxHp)));
    l.form[1] = 1 + kaut - .1f * r, l.form[0] = l.form[2] = 1 + dick - kaut * .6f + .08f * r;
    if (s.fertig) l.form[3] = .06f * sinf(float(s.fertig) * .12f);
}
static void juBallonBild(const Welt& w) {
    const auto& s = w.jux;
    const float T = float(w.takt);
    for (size_t k = 0; k < s.ballon.size(); k++) {
        const auto& q = s.ballon[k];
        if (q.weg) continue;
        const float gr = 1.35f * std::min(1.f, float(q.t) / 22) * (q.zuend ? 1.12f : 1) * (q.art == 1 ? 1.1f : 1);
        auto& l = stelle(q.art == 1 ? T_JU_BALLON_GOLD : q.art == 2 ? T_JU_BALLON_BUNT : T_JU_BALLON, q.o, q.h, T * .01f + float(q.nr), gr, .08f * sinf(T * .05f + float(k)), JU_BUNT[q.nr % 5], q.art ? 0 : .62f);
        l.form[3] = .1f * sinf(T * .043f + float(k) * 2);
    }
    if (!s.finale || s.fertig) return;
    const float r = float(s.ruck) / 14;
    const V2 o = s.riese + V2{s.pendel * 2, 0};
    auto& l = stelle(T_JU_PINATA, o, s.riesigH + .9f, .2f * sinf(T * .02f), 1.05f, 0);
    l.form[3] = s.pendel * .6f + .12f * r * sinf(float(s.ruck) * 1.2f), l.form[0] = 1 + .08f * r;
    stelle(T_JU_SEIL, o, s.riesigH + 2.1f, 0, 1).form[1] = 12;
}
static void juBild(const Welt& w) {
    int art = 0;
    const V2* m = juMitte(w, art);
    if (!m) return;
    juKulisse(w, *m, art);
    leuchte(*m, 9, .5f);
    if (!w.juLaeuft()) return;
    if (art == JU_KRUEGE) juKrugBild(w);
    if (art == JU_TORTEN) juTortenBild(w);
    if (art == JU_HUEPFEN) juBallonBild(w);
    for (int i = 0; i < 4; i++)  // Sahne im Gesicht, bis er sie abgewischt hat
        if (const int z = w.jux.sahne[size_t(i)]; w.sp[size_t(i)].aktiv && z > 0) {
            const auto& p = w.sp[size_t(i)];
            stelle(T_JU_SAHNE, p.pos + p.blick * .5f, p.y + 1.28f, atan2f(p.blick.x, p.blick.z), 1.1f * std::min(1.f, float(z) / 50));
        }
}
// Haltung der Helden: werfen, Torte hoch, Tritt in der Luft
static bool juPose(const Welt& w, int i, Figur& f, Bild& b) {
    if (!w.juLaeuft()) return false;
    const auto& p = w.sp[size_t(i)];
    const auto& s = w.jux;
    const size_t n = size_t(i);
    if (s.art == JU_TORTEN && p.z == SZ::Frei) {
        if (s.fertig) return pose(f, b, f.finde("Cheer"), float(w.takt) * .5f + float(i) * 7, true, .3f), true;
        if (s.sahne[n] > 20) return pose(f, b, f.finde("Hit_A"), 6 + 2 * sinf(float(w.takt) * .4f), false, .3f), true;
        if (const int t = w.takt - s.wurf[n]; t < 14) return pose(f, b, f.finde("Throw"), 11 + float(t) * .9f, false, .6f), true;
        if (!p.laeuft) return pose(f, b, f.finde("Cheer"), 9 + .6f * sinf(float(w.takt) * .2f), false, .3f), true;
        return false;
    }
    if (s.art != JU_HUEPFEN) return s.fertig && !p.laeuft && p.z == SZ::Frei && (pose(f, b, f.finde("Cheer"), float(w.takt) * .5f + float(i) * 7, true, .3f), true);
    if (p.z != SZ::Luft) return false;
    if (s.steht[n] > 0) pose(f, b, f.finde("Jump_Idle"), 2, false, .5f);
    else if (s.tritt[n] > 6) pose(f, b, f.finde("Cheer"), float(w.takt), true, .5f);
    else if (p.vy > 0) pose(f, b, f.finde("Cheer"), 9 + sinf(float(w.takt) * .5f), false, .3f);
    else pose(f, b, f.finde("Jump_Idle"), float(w.takt) * .6f, true, .3f);
    return true;
}
static void juTaktBild(const Welt& w) {
    if (!w.level || !w.plan.arena) return void((juFlecken.clear(), juZahlen.clear()));
    std::erase_if(juFlecken, [&](auto& f) { return w.takt - f.start > 420 || w.takt < f.start; });
    std::erase_if(juZahlen, [&](auto& f) { return w.takt - f.start > 46 || w.takt < f.start; });
    if (!w.juLaeuft()) return;
    const auto& s = w.jux;
    if (s.fertig > 0 && s.fertig < 230 && s.fertig % 9 == 0) juKonfetti(w.feldMitte() + V2{(zf() - .5f) * 24, (zf() - .5f) * 14}, 3.5f, 14, .12f);
    if (s.fertig > 0 && s.fertig < 120 && s.fertig % 12 == 0 && s.art == JU_HUEPFEN) juBonbons(s.riese, 4.6f, 5, .09f);
    if (s.art == JU_KRUEGE && s.finale && s.riesigH <= 0 && !s.fertig && w.takt % 70 == 0) worte.push_back({"Zzz…", s.riese + V2{.8f, -.6f}, 0, {190, 220, 255, 255}});
    if (s.art == JU_TORTEN)
        for (auto& q : s.torte)
            if (q.gross && w.takt % 3 == 0) plus(FA::Staub, q.o, q.h, .5f, 18, SAHNE, {0, .005f, 0}, zf() * 360);
}
static void juStern2d(float x, float y, float r, Color c) {
    Vector2 p[10];
    for (int k = 0; k < 10; k++) {
        const float a = PI + float(k) * PI / 5, g = k % 2 ? r * .47f : r;
        p[k] = {x + sinf(a) * g, y + cosf(a) * g};
    }
    for (int k = 0; k < 10; k++) DrawTriangle({x, y}, p[k], p[(k + 1) % 10], c), DrawTriangle({x, y}, p[(k + 1) % 10], p[k], c);
}
static bool juZeile(const Welt& w) {
    if (w.spiel.art != SA::Jux) return false;
    const auto& s = w.jux;
    const bool viele = w.spielerzahl() > 1;
    const char* t = "Spaß-Level!";
    if (w.wellenPause > 0) t = "Spaß-Level!";
    else if (s.fertig) t = s.art == JU_KRUEGE ? "Aufgewacht! Guten Morgen!" : s.art == JU_TORTEN ? "Pappsatt! Büüürps!" : "Bonbons für alle!";
    else if (s.finale && s.riesigH > 4) t = "Achtung, da kommt was Großes!";
    else if (s.art == JU_KRUEGE) t = s.finale ? viele ? "Haut auf den Riesenkrug, bis er wach ist!" : "Hau auf den Riesenkrug, bis er wach ist!" : viele ? "Zerdeppert alle Krüge!" : "Zerdepper alle Krüge!";
    else if (s.art == JU_TORTEN) t = s.finale ? w.juMund() ? "Mund auf! Rein mit der Torte!" : "Er kaut noch … gleich geht der Mund wieder auf" : "A: Torte werfen. A halten: Riesentorte!";
    else t = s.finale ? viele ? "Springt gegen das Zuckerpony!" : "Spring gegen das Zuckerpony!" : "B beim Aufkommen: höher! A: Drehtritt";
    viewText(t, 640, 8, 30, WHITE, 1);
    return true;
}
static void juZeichen(const Welt& w) {
    if (!w.juLaeuft() || w.wahlZeit || w.wellenPause > 0) return;
    const auto& s = w.jux;
    for (auto& z : juZahlen) {
        const float t = float(w.takt - z.start), v = std::clamp((46 - t) / 14, 0.f, 1.f);
        const Vector2 m = bildOrt({z.o.x, z.h + .6f + t * .035f, z.o.z}, kam);
        viewText(TextFormat("+%d", z.n), m.x, m.y - 16, (z.n >= 5 ? 44.f : z.n > 1 ? 34.f : 26.f) * (1 + .4f * std::max(0.f, 1 - t / 8)), mitA(z.wer >= 0 ? SPF[z.wer] : GOLDGELB, v), 1);
    }
    const bool vorn = bannerZeit > 0 && bannerOben;
    if (!vorn) {
        DrawRectangleRounded({504, 48, 272, 46}, 1, 8, {40, 30, 62, 215});
        const int n = w.juSterne();
        for (int k = 0; k < 3; k++) juStern2d(540 + 40 * float(k), 71, k < n ? 18 : 15, k < n ? GOLDGELB : Color{104, 90, 134, 255});
        viewText(TextFormat("%d", s.punkte), 758, 50, 38, WHITE, 2);
        const int rest = JU_DAUER - s.uhr;
        if (!s.finale) {
            DrawRectangleRounded({504, 100, 272, 12}, 1, 8, {40, 30, 62, 215});
            DrawRectangleRounded({506, 102, std::max(8.f, 268 * float(rest) / float(JU_DAUER)), 8}, 1, 8, {150, 220, 255, 255});
        } else if (!s.fertig) {
            DrawRectangleRounded({474, 100, 332, 24}, 1, 8, {40, 30, 62, 225});
            const float v = 1 - float(std::max(0, s.hp)) / float(std::max(1, s.maxHp));
            if (v > .05f) DrawRectangleRounded({477, 103, 326 * v, 18}, 1, 8, {255, 150, 180, 255});
        }
    }
    if (s.kette >= 6 && !s.finale) {
        const float g = 40 + 8 * std::max(0.f, float(s.ketteT - 63) / 12);
        viewText(TextFormat("%d am Stück!", s.kette), 1240, 96, g, JU_BUNT[s.kette / 6 % 5], 2);
    }
    if (s.fertig > 60 && w.spielerzahl() > 1)
        for (int i = 0; i < 4; i++)  // was jeder dazu beigetragen hat
            if (const auto& p = w.sp[size_t(i)]; p.aktiv) {
                const Vector2 m = bildOrt({p.pos.x, p.y + 3.1f, p.pos.z}, kam);
                viewText(TextFormat("%d", s.von[size_t(i)]), m.x, m.y - 30, 40, SPF[i], 1);
            }
}
static bool juEreignis(const Welt& w, const Ereignis& e) {
    juJetzt = w.takt;
    const auto& s = w.jux;
    const int wer = int(e.wert);
    const V2 o = e.pos;
    static const char* const PENG[3] = {"Schepper!", "Klirr!", "Peng!"};
    switch (e.art) {
        case EA::JuPunkt:
            if (juZahlen.size() < 18) juZahlen.push_back({o, e.nach.z, int(e.nach.x), w.takt, wer < 4 ? wer : -1});
            return true;
        case EA::JuStern:
            melden(wer >= 3 ? "Der dritte Stern!" : "Der zweite Stern!", GOLDGELB, 110), jubelnAlle(w);
            return true;
        case EA::JuLos: return true;
        case EA::JuRiese:
            wackel = std::max(wackel, .5f);
            return true;
        case EA::JuPlumps:
            wackel = std::max(wackel, 1.f);
            ringsum(FA::Staub, o, .3f, 22, 1.8f, 44, s.art == JU_TORTEN ? SAHNE : Color{255, 226, 180, 255}, .2f, .04f), plus(FA::Ring, o, .2f, 11, 36, GOLDGELB);
            worte.push_back({s.art == JU_KRUEGE ? "RUMMS!" : s.art == JU_TORTEN ? "HUNGER!" : "Hüaaa!", o + V2{0, -1}, 0, GOLDGELB});
            return true;
        case EA::JuRieseTreffer:
            wackel = std::max(wackel, .22f);
            if (s.art == JU_KRUEGE) {
                for (int k = 0; k < 3; k++) {
                    const float a = zf() * 6.283f;
                    fliegt(T_SCHERBE, {o.x + sinf(a) * 1.5f, 1 + zf(), o.z + cosf(a) * 1.5f}, {sinf(a) * .09f, .13f + .08f * zf(), cosf(a) * .09f}, .8f);
                }
            } else if (s.art == JU_HUEPFEN)
                juBonbons(o, 4, 4, .08f), juKonfetti(o, 4, 8, .1f);
            return true;
        case EA::JuFertig:
            wackel = std::max(wackel, 1.1f);
            jubelnAlle(w), juKonfetti(o, 2, 40, .2f), plus(FA::Ring, o, .4f, 14, 40, WHITE), ringsum(FA::Stern, o, 1.6f, 18, .7f, 56, GOLDGELB, .17f, .1f);
            if (s.art == JU_KRUEGE)
                for (int k = 0; k < 22; k++) {
                    const float a = zf() * 6.283f, v = .07f + .12f * zf();
                    fliegt(T_SCHERBE, {o.x + sinf(a), .6f + 1.6f * zf(), o.z + cosf(a)}, {sinf(a) * v, .16f + .16f * zf(), cosf(a) * v}, 1 + zf());
                }
            if (s.art == JU_TORTEN) worte.push_back({"BÜÜÜRPS!", o + V2{0, 1}, 0, {190, 255, 170, 255}}), ringsum(FA::Staub, o, 2.4f, 26, 1.6f, 50, {190, 236, 170, 255}, .26f, .01f);
            snprintf(banner, 64, "Das hat Spaß gemacht!"), snprintf(banner2, 64, "%d Punkte und %d von 3 Sternen", int(e.nach.z), int(e.nach.x));
            bannerZeit = 200, bannerOben = false;
            return true;
        case EA::JuMuster:
            if (wer > 1) melden("Und noch mehr Krüge!", WHITE, 70);
            return true;
        case EA::JuBricht: {
            const int art = int(e.nach.x);
            const Color c = art == 1 ? GOLDGELB : art == 2 ? Color{255, 130, 110, 255} : TON;
            wackel = std::max(wackel, art == 2 ? .5f : .13f);
            for (int k = 0; k < (art == 3 ? 9 : 5); k++) {
                const float a = zf() * 6.283f, v = .04f + .08f * zf();
                fliegt(T_SCHERBE, {o.x, .5f, o.z}, {sinf(a) * v, .13f + .12f * zf(), cosf(a) * v}, .75f + .4f * zf());
            }
            ringsum(FA::Staub, o, .5f, 6, .9f, 24, c, .08f, .05f), plus(FA::Funke, o, .7f, 1.6f, 9, WHITE);
            if (art == 1) ringsum(FA::Stern, o, .8f, 9, .5f, 36, GOLDGELB, .09f, .09f);
            if (art == 2) juKonfetti(o, .8f, 22, .17f), plus(FA::Ring, o, .3f, 6.2f, 22, {255, 190, 120, 255});
            if (art) worte.push_back({PENG[art % 3], o, 0, c});
            return true;
        }
        case EA::JuLandet:
            if (wer % 3 == 0) ringsum(FA::Staub, o, .1f, 4, .5f, 18, {255, 240, 214, 255}, .05f, .02f);
            return true;
        case EA::JuWirft:
            if (wer >= 0) plus(FA::Staub, o, 1.8f, .6f, 16, SAHNE, {0, .02f, 0});
            return true;
        case EA::JuSahne:
            ringsum(FA::Staub, o, 1, 8, .7f, 26, SAHNE, .08f, .06f);
            juFleck(o, .8f + .3f * zf());
            if (int(e.nach.z) % 3 == 0) worte.push_back({"Platsch!", o, 0, SAHNE});
            return true;
        case EA::JuHeldSahne:
            ringsum(FA::Staub, o, 1.2f, 10, .8f, 28, SAHNE, .09f, .06f), juFleck(o, 1);
            worte.push_back({"Mmmh, lecker!", o, 0, {255, 190, 210, 255}});
            return true;
        case EA::JuMampf:
            sagtEinmal("Mampf!", o + V2{0, .6f}, GOLDGELB), ringsum(FA::Staub, o + V2{0, 1.8f}, 2.3f, 7, .7f, 24, SAHNE, .08f, .05f);
            return true;
        case EA::JuBauch:
            sagtEinmal("Boing!", o, WHITE), ringsum(FA::Staub, o, 1.4f, 5, .6f, 22, SAHNE, .07f, .04f);
            return true;
        case EA::JuPling:
            sagtEinmal(e.wert > 0 ? "Deckel weg!" : "Pling!", o, {190, 214, 255, 255}), ringsum(FA::Stern, o, 1, 5, .4f, 22, WHITE, .09f, .06f);
            return true;
        case EA::JuPlatsch:
            juFleck(o, e.nach.x > 0 ? 2.4f : .9f);
            if (e.nach.x > 0) wackel = std::max(wackel, .5f), ringsum(FA::Staub, o, .6f, 18, 1.3f, 34, SAHNE, .17f, .05f), plus(FA::Ring, o, .3f, 5.4f, 24, {255, 190, 210, 255});
            return true;
        case EA::JuBums:
            sagtEinmal("Bums!", o, GOLDGELB), ringsum(FA::Stern, o, 1.7f, 7, .45f, 34, GOLDGELB, .07f, .06f);
            return true;
        case EA::JuTritt: return true;
        case EA::JuHopst:
            ringsum(FA::Staub, o, .1f, 5, .5f, 18, WHITE, .07f, .02f);
            if (e.nach.z > 0 && e.nach.x > 1) plus(FA::Ring, o, .1f, 3.4f, 22, GOLDGELB), sagtEinmal("Super hoch!", o, GOLDGELB);
            return true;
        case EA::JuFedert:
            if (wer >= 0 && wer < 4) plus(FA::Ring, o, .06f, 2.2f, 14, {255, 255, 255, 180});
            return true;
        case EA::JuPeng:
            juKonfetti(o, e.nach.z, e.nach.x == 2 ? 26 : 10, e.nach.x == 2 ? .2f : .11f), plus(FA::Funke, o, e.nach.z, 1.7f, 8, WHITE);
            if (e.nach.x == 1) ringsum(FA::Stern, o, e.nach.z, 9, .5f, 34, GOLDGELB, .1f, .05f), worte.push_back({"Gold!", o, 0, GOLDGELB});
            return true;
        case EA::JuVersuch:
            melden("Ein Versuch mehr für den Endspurt!", {160, 255, 170, 255}, 170), jubelnAlle(w);
            return true;
        default: return false;
    }
}
