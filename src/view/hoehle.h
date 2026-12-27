// Welt 9 „Die Funkelhöhle": Klingkristalle, Lichtbrücken, Fledermausschwarm und Olli. Regeln in src/sim/hoehle.cpp. Nur für view.cpp
static const Color HLFARBE[4] = {{92, 204, 255, 255}, {255, 138, 214, 255}, {158, 240, 122, 255}, {255, 198, 88, 255}}, HLWEISS{214, 206, 255, 255}, HLMAUS{255, 178, 116, 255}, HLSEE{150, 206, 240, 255};
static std::array<float, 24> hlGlut{};   // je Kristall: so hell ist er gerade
static Color hlFarbe(int bruecke) { return bruecke < 0 ? HLWEISS : HLFARBE[bruecke % 4]; }
static float hlLicht(const Welt& w, int k) {  // 0 aus, 1 an. In den letzten zwei Sekunden flackert es
    const int t = w.brueckeRest(k);
    return t <= 0 ? 0 : t < 120 ? .45f + .4f * (sinf(t * (.35f + (120 - t) * .004f)) > 0) : 1;
}
static float hlDeck(const Welt& w, int i) { return w.nass[size_t(i)] ? .28f + .06f * sinf(w.takt * .15f) - .9f * std::max(0.f, 1 - float(w.nass[size_t(i)]) / 9) : 0; }  // sitzt auf Olli
static void hlOlli(V2 p, float y, float dreh, float gr, float T, float quer = 0) {
    auto& l = stelle(T_HL_OLLI, p, y, dreh + .07f * sinf(T * .09f), gr);
    l.form[0] = 1 + .02f * sinf(T * .13f), l.form[3] = .05f * sinf(T * .07f) + quer;
}
static void hlKristalle(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.plan.klang.size() && k < hlGlut.size(); k++) {
        const auto& q = w.plan.klang[k];
        if (!imBlick(q.pos, 34)) continue;
        const Color c = hlFarbe(q.bruecke);
        const float g = hlGlut[k], ton = k < w.klang.size() ? float(w.klang[k].ton) / 22 : 0, dreh = float(k) * 1.3f;
        stelle(T_HL_SOCKEL, q.pos, 0, dreh, 1.05f);
        auto& l = stelle(T_HL_KRISTALL, q.pos, 0, dreh, 1.05f + .05f * ton * sinf(T * 1.9f), 0, c, .62f - .3f * g);
        l.form[1] = 1 + .06f * ton * sinf(T * 1.5f), l.form[3] = .05f * ton * sinf(T * 2.3f);
        if (g > .05f || imBlick(q.pos, 16)) leuchte(q.pos, 2.6f + 3.4f * g, .45f + .5f * g);
    }
}
static void hlSteine(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.plan.blatt.size() && k < moTief.size(); k++) {
        const auto& b = w.plan.blatt[k];
        if (b.licht < 0 || !imBlick(b.pos, 34)) continue;
        const float an = 1 - moTief[k], hell = hlLicht(w, b.licht);
        const Color c = hlFarbe(b.licht);
        stelle(T_HL_STUMPF, b.pos, -.06f, float(k) * 1.1f, b.r * .8f);
        if (an < .02f) continue;
        auto& l = stelle(T_HL_STEIN, b.pos, .04f + .02f * sinf(T * .06f + k), float(k) * 1.1f, b.r * .92f * (.25f + .75f * stGlatt(an)), 0, c, .5f - .22f * hell);
        l.durch = .1f + .55f * (1 - hell);
        if (k % 2 == 0) leuchte(b.pos, 3.4f, .6f * hell);
    }
}
static void hlMaus(V2 p, float y, float dreh, float gr, float fl, bool weg, Toenung t, float quer = 0) {  // fl: Flügelschlag -1 bis 1
    stelle(weg ? T_HL_MAUSWEG : T_HL_MAUS, p, y, dreh, gr, 0, t.c, t.s).form[3] = quer;
    const V2 s{cosf(dreh), -sinf(dreh)};
    for (float v : {-1.f, 1.f}) {
        auto& l = stelle(T_HL_FLUEGEL, p + s * (v * .1f * gr), y, dreh, gr * 1.15f, 0, t.c, t.s);
        l.form[0] = v, l.form[3] = v * (weg ? -.35f : .75f * fl) + quer;
    }
}
static void hlSchwarm(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    const float T = w.takt + i * 17, neu = g.z == GZ::Entsteht ? std::min(1.f, float(g.t) / 40) : 1;
    const Toenung t = toenung(g);
    const bool liegt = g.starr > 0;
    static std::array<float, MAX_GEGNER> tief{};
    float& d = tief[size_t(i)];
    if (g.z == GZ::Entsteht) d = 0;
    d = std::clamp(d + (liegt ? .11f : -.05f), 0.f, 1.f);
    const float zittert = liegt && g.starr < 50 ? .06f * sinf(T * .9f) : 0, fall = d * d;
    const int n = std::clamp(int(ceilf(9.f * float(g.leben) / float(std::max(1, g.maxLeben)))), 2, 9);  // je Treffer werden es weniger
    for (int k = 0; k < n; k++) {
        const float a = T * (g.zahl == 1 ? .13f : .075f) * (k % 2 ? 1 : -1) + float(k) * .7f, r = (g.zahl == 1 ? .95f : 1.05f + .3f * sinf(T * .03f + k)) * neu;
        const V2 flug = g.pos + V2{sinf(a), cosf(a)} * r;
        const float hoch = 1.35f + .5f * sinf(T * .06f + k * 2.1f) + (1 - neu) * 5;
        const V2 am = g.pos + V2{sinf(k * 2.4f), cosf(k * 2.4f)} * (.25f + .1f * k);
        const V2 p = flug * (1 - fall) + am * fall;
        const float y = hoch * (1 - fall) + .26f * fall, dreh = liegt ? k * 1.9f : a + (k % 2 ? 1.57f : -1.57f);
        hlMaus(p, y, dreh, 1.05f + .1f * (k % 3), sinf(T * .75f + k * 1.3f), liegt, t, fall * (.25f * sinf(k * 3.f)) + zittert);
    }
}
static bool hlTierBild(const Welt& w, int i) { return w.ge[size_t(i)].art == Art::Schwarm ? hlSchwarm(w, i), true : false; }
static void hlBild(const Welt& w) {
    if (!w.plan.hoehle) return;
    if (buInnen(w)) return buBild(w);
    if (gkInnen(w)) return pgBild(w);
    hlKristalle(w), hlSteine(w);
    const float T = w.takt;
    for (int i = 0; i < MAX_SPIELER; i++) {  // Olli trägt jeden heim, der hineinplumpst
        const auto& p = w.sp[size_t(i)];
        const V2 hin = w.sicher[size_t(i)] - p.pos;
        if (p.aktiv && w.nass[size_t(i)]) hlOlli(p.pos, -.12f - .9f * std::max(0.f, 1 - float(w.nass[size_t(i)]) / 9) + .04f * sinf(T * .15f), laenge(hin) > .3f ? atan2f(hin.x, hin.z) : 0, 1.25f, T);
        const int seit = w.takt - moSpuck[size_t(i)].seit;
        if (seit >= 0 && seit < 60) hlOlli(moSpuck[size_t(i)].pos, -.12f - 1.1f * stGlatt(std::max(0.f, float(seit - 26) / 34)), moSpuck[size_t(i)].dreh, 1.25f, T);
    }
    buAussen(w), pgBild(w), gbBild(w), psBild(w), grSzene(w);
}
static void hlBoden(const Welt& w) {
    if (!w.plan.hoehle || vonVorn(w)) return;
    pgBoden(w), gbBoden(w), psBoden(w), grBoden(w);
    const float T = w.takt;
    for (size_t k = 0; k + 1 < w.plan.blatt.size() && k + 1 < moTief.size(); k++) {  // zwischen den Steinen liegt das Licht
        const auto &a = w.plan.blatt[k], &b = w.plan.blatt[k + 1];
        if (a.licht < 0 || a.licht != b.licht || !imBlick(a.pos, 34)) continue;
        const float hell = hlLicht(w, a.licht) * (1 - moTief[k]);
        const V2 d = norm(b.pos - a.pos), q{d.z, -d.x};
        const Color c = hlFarbe(a.licht);
        if (hell < .02f) {  // erloschen: ein Hauch zeigt, wo es entlanggeht
            viereck(a.pos + q * .12f, a.pos - q * .12f, b.pos - q * .12f, b.pos + q * .12f, .035f, mitA(c, .14f + .06f * sinf(T * .04f)));
            continue;
        }
        const V2 u = k == 0 || w.plan.blatt[k - 1].licht != a.licht ? a.pos - d * .8f : a.pos, v = k + 2 >= w.plan.blatt.size() || w.plan.blatt[k + 2].licht != a.licht ? b.pos + d * .8f : b.pos;
        for (auto [weit, st] : {std::pair{1.15f, .16f}, {.85f, .3f}, {.3f, .3f}}) viereck(u + q * weit, u - q * weit, v - q * weit, v + q * weit, .04f, mitA(c, st * hell));
    }
    bool schwarm = false;
    for (auto& g : w.ge) schwarm |= g.lebt && g.art == Art::Schwarm && g.starr <= 0 && g.z != GZ::Entsteht;
    for (size_t k = 0; k < w.plan.klang.size() && k < hlGlut.size(); k++) {
        const auto& q = w.plan.klang[k];
        if (!imBlick(q.pos, 26)) continue;
        const Color c = hlFarbe(q.bruecke);
        float nah = 99;
        for (auto& p : w.sp)
            if (p.aktiv && !p.computer) nah = std::min(nah, laenge(p.pos - q.pos));
        if (hlGlut[k] < .3f && (nah < 6 || schwarm)) kreis(q.pos, .05f, 1.35f + .1f * sinf(T * .12f), c, .12f, .16f);
        if (schwarm && w.kampf >= 0) kreis(q.pos, .045f, KLANG_WEIT, c, .012f, .035f);  // so weit reicht der Klang
    }
    for (int i = 0; i < MAX_GEGNER; i++)
        if (const auto& g = w.ge[size_t(i)]; g.lebt && g.art == Art::Schwarm && imBlick(g.pos, 30)) {
            kreis(g.pos, .05f, 1.25f, {40, 24, 66, 255}, .3f, g.starr > 0 ? .12f : .22f);
            if (g.starr > 0) kreis(g.pos, .06f, 1.35f + .08f * sinf(T * .2f), GOLDGELB, .06f, .08f);
        }
}
static void hlTakt(const Welt& w) {
    if (!w.plan.hoehle) return void(buDrin = pgDrin = false);
    if (w.takt < 3) hlGlut = {}, buBlende = 0, buDrin = false;
    for (size_t k = 0; k < w.klang.size() && k < hlGlut.size(); k++) {
        const int b = w.plan.klang[k].bruecke;
        const float soll = std::max(b >= 0 ? hlLicht(w, b) : 0.f, w.klang[k].ton ? 1.f : 0.f);
        hlGlut[k] += (soll - hlGlut[k]) * (soll > hlGlut[k] ? .5f : b >= 0 ? .2f : .04f);
        if (hlGlut[k] > .5f && (w.takt + int(k) * 5) % 16 == 0 && imBlick(w.plan.klang[k].pos, 26)) plus(FA::Funke, w.plan.klang[k].pos + V2{(zf() - .5f) * 1.2f, .3f}, .6f + 1.2f * zf(), .34f, 30, hlFarbe(b), {0, .025f, 0});
    }
    if (w.takt % 7 == 0) {  // Funkeln in der Luft
        const V2 o{kam.target.x + (zf() - .5f) * 32, kam.target.z + (zf() - .5f) * 20};
        plus(FA::Funke, o, .3f + 2.5f * zf(), .16f + .14f * zf(), 60, mitA(HLFARBE[int(zf() * 3.9f)], .7f), {0, .006f, 0});
    }
    for (auto& g : w.ge)
        if (g.lebt && g.art == Art::Schwarm && g.starr > 0 && w.takt % 9 == 0 && imBlick(g.pos, 26)) plus(FA::Stern, g.pos + V2{(zf() - .5f) * 1.6f, (zf() - .5f)}, .7f, .28f, 26, GOLDGELB, {0, .025f, 0});
    buTakt(w), pgTakt(w), gbTakt(w), psTakt(w), grTakt(w);
}
static void hlKamera(const Welt& w, V2& ziel, float& weit) {
    if (!w.plan.hoehle) return;
    psKamera(w, ziel, weit), grKamera(w, ziel, weit);
    if (w.kampf >= 0) return;
    gbKamera(w, ziel, weit);
    for (auto& p : w.sp)
        if (p.aktiv && w.riesenPilz(p.pos) >= 0) return void((ziel.z -= 1.6f, weit = std::max(weit, 29.f)));  // so hoch, wie sie dort fliegen, reicht das Bild sonst nicht
    for (int i = 0; i < MAX_SPIELER; i++)  // auf der Brücke: das Ufer drüben gehört ins Bild
        if (w.sp[size_t(i)].aktiv && w.plan.uferBei(w.sp[size_t(i)].pos) < 0) {
            ziel.x += .6f, weit = std::max(weit, 30.f);
            return;
        }
}
static void hlZeichen(const Welt& w) {
    if (!w.plan.hoehle) return;
    if (buBlende > .01f) DrawRectangle(0, 0, 1280, 720, {22, 14, 40, (unsigned char)(255 * std::min(1.f, buBlende))});
    pgZeichen(w), gbZeichen(w), psZeichen(w), grZeichen(w);
    if (w.wahlZeit || w.gewonnen || gkInnen(w) || psInnen(w) || dnInnen(w)) return;
    if (buInnen(w)) return buZeichen(w);
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase) continue;
        const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 20, 190.f, 560.f)};
        const float hops = 4 * sinf(w.takt * .2f);
        if (w.nass[size_t(i)]) {
            viewText("Festhalten!", o.x, o.y, 28, HLSEE, 1);
            continue;
        }
        bool klebt = false, fliegt = false;
        for (auto& g : w.ge) {
            if (!g.lebt || g.art != Art::Schwarm || g.starr > 0 || g.z == GZ::Entsteht) continue;
            fliegt = true, klebt |= g.zahl == 1 && g.jagt == i;
        }
        int k = -1;
        float nah = 2.3f;
        for (size_t q = 0; q < w.plan.klang.size(); q++)
            if (const float l = laenge(w.plan.klang[q].pos - p.pos); l < nah) nah = l, k = int(q);
        const int b = k < 0 ? -1 : w.plan.klang[size_t(k)].bruecke;
        if (k >= 0 && (fliegt || (w.kampf < 0 && b >= 0 && w.brueckeRest(b) < 120))) tastenRing(o, 0, viewArt[i] == 2, "anschlagen!", w.takt, false, 1);
        else if (klebt) viewText("Lauf zum Kristall!", o.x, o.y + hops, 28, HLMAUS, 1);
        else if (const int s = w.blattBei(p.pos, .3f); w.kampf < 0 && w.plan.uferBei(p.pos) < 0 && s >= 0 && w.plan.blatt[size_t(s)].licht >= 0 && w.brueckeRest(w.plan.blatt[size_t(s)].licht) < 120) viewText("Schnell! Das Licht geht aus!", o.x, o.y + hops, 28, {255, 190, 150, 255}, 1);
    }
}
static bool hlDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer != "olli") return false;
    const bool froh = tut == "jubelt" || tut == "wippt";
    return hlOlli(p, .02f + (froh ? .1f * fabsf(sinf(zeit * 4)) : 0), dreh, 1.35f, zeit * 40, froh ? .06f * sinf(zeit * 5) : 0), true;
}
static bool hlEreignis(const Welt& w, const Ereignis& e) {
    if (!w.plan.hoehle) return false;
    if (buEreignis(w, e) || gbEreignis(w, e) || psEreignis(w, e) || grEreignis(w, e)) return true;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3), k = int(e.wert);
    switch (e.art) {
        case EA::TeichSpuckt: {
            const V2 hin = e.nach - o;
            moSpuck[size_t(i)] = {w.takt, laenge(hin) > .3f ? atan2f(hin.x, hin.z) : 0, o};
            ringsum(FA::Funke, o, .3f, 8, .4f, 24, HLSEE, .07f, .07f), sagtEinmal("Hopp, raus mit dir!", o, {255, 214, 210, 255});
            return true;
        }
        case EA::TeichPlumps: ringsum(FA::Funke, o, .2f, 14, .45f, 26, HLSEE, .07f, .1f), plus(FA::Ring, o, .07f, 2.2f, 26, HLSEE), sagtEinmal("Plumps!", o, SPF[i]); return true;
        case EA::BlattWackelt: case EA::BlattTaucht: case EA::BlattHoch: return true;  // die Lichtsteine sagen das mit ihrem Licht
        case EA::Klingt: {
            const Color c = hlFarbe(k >= 0 && size_t(k) < w.plan.klang.size() ? w.plan.klang[size_t(k)].bruecke : -1);
            plus(FA::Ring, o, .12f, KLANG_WEIT * (w.kampf >= 0 ? 1.f : .55f), 34, c), plus(FA::Ring, o, .14f, KLANG_WEIT * .4f, 22, WHITE), ringsum(FA::Funke, o, 1.2f, 9, .4f, 30, c, .07f, .06f);
            sagtEinmal("Pling!", o, c);
            return true;
        }
        case EA::KlangFlackert: plus(FA::Ring, o, .1f, 2.2f, 24, hlFarbe(k)); return true;
        case EA::KlangAus: plus(FA::Ring, o, .1f, 1.4f, 20, hlFarbe(k)); return true;
        case EA::SchwarmPackt: sagtEinmal("Flatter, flatter!", o, HLMAUS); return true;
        case EA::SchwarmZaust: ringsum(FA::Staub, o, 1.1f, 6, .45f, 22, HLMAUS, .05f, .03f); return true;
        case EA::SchwarmLos: return true;
        case EA::SchwarmFaellt: ringsum(FA::Stern, o, .8f, 9, .42f, 36, GOLDGELB, .08f, .07f), ringsum(FA::Staub, o, .1f, 8, .6f, 26, HLMAUS, .07f, .02f), sagtEinmal("Plumps, plumps, plumps!", o, GOLDGELB), wackel = std::max(wackel, .1f); return true;
        case EA::SchwarmHoch: ringsum(FA::Staub, o, .5f, 7, .5f, 22, HLMAUS, .06f, .06f), sagtEinmal("Wieder wach!", o, HLMAUS); return true;
        default: return false;
    }
}
// ---------- Kulisse ----------
template <class S, class G>
static void hoehleKulisse(const LevelPlan& p, V2 a, V2 b, Zufall& z, S setzt, G geh) {
    auto setz = [&](const char* n, float x, float y, float dreh, float gr, float hoch) {
        if (gbFrei(p, x, y) && psFrei(p, x, y) && grFrei(p, x, y)) setzt(p.pilze ? pgStatt(n, z.n()) : p.schafe ? psStatt(n, z.n()) : p.gleis.empty() ? n : gbStatt(n, z.n()), x, y, dreh, gr, hoch);
    };
    const auto L = strandLand(p);
    const float ab = p.hoehleAb < 1e8f ? p.hoehleAb : -1e9f, bis = p.wolkeAb < 1e8f ? p.wolkeAb - 2 : 1e9f;
    b.x = std::min(b.x, bis);
    auto verdeckt = [&](float x, float y, float hoch) {
        for (float d = 0; d < hoch; d += .8f)
            if (geh(x, y - d, d < 1 ? 1.1f : .3f)) return true;
        return false;
    };
    auto klang = [&](float x, float y) { return std::any_of(p.klang.begin(), p.klang.end(), [&](auto& k) { return laenge(k.pos - V2{x, y}) < 1.9f; }); };
    static const char* const DRUSE[3] = {"hl_druse1", "hl_druse2", "hl_druse3"};
    for (int i = 0, n = int((b.x - std::max(a.x, ab)) * (b.z - a.z) * .1f); i < n; i++) {
        const float x = z.f(std::max(a.x, ab) + 1, b.x - 1), y = z.f(a.z + 1, b.z - 1), w = z.f(0, 6), s = z.f(.85f, 1.25f), d = landTiefe(L, {x, y});
        const uint32_t art = z.n() % 20;
        if (!geh(x, y, 13) || geh(x, y, 1.2f)) continue;
        if (d < -.4f) {  // im See: Tropfsteine und Drusen, wo sie nichts verdecken
            if (art < 5 && !verdeckt(x, y, 3.4f)) setz("hl_zapfen", x, y, w, s, -.2f);
            else if (art < 9 && !verdeckt(x, y, 1.8f)) setz("hl_zapfen2", x, y, w, s * 1.1f, -.1f);
            else if (art < 12 && !verdeckt(x, y, 1.8f)) setz(DRUSE[art % 3], x, y, w, s, -.1f);
            continue;
        }
        if (art < 7) {
            if (!verdeckt(x, y, 3.4f)) setz("hl_zapfen", x, y, w, s * 1.1f, 0.f);
        } else if (art < 11) {
            if (!verdeckt(x, y, 2.4f)) setz("hl_fels", x, y, w, s * 1.1f, 0.f);
        } else if (art < 14) {
            if (!verdeckt(x, y, 1.8f)) setz(DRUSE[art % 3], x, y, w, s * 1.2f, 0.f);
        } else if (art < 16)
            setz("hl_pilz", x, y, w, s, 0.f);
        else
            setz("hl_geroell", x, y, w, s, 0.f);
    }
    for (auto& f : p.boden) {
        if (f.nass || f.nachZwei >= 0 || f.a.x < ab || f.a.x > bis) continue;
        for (float x = f.a.x + 1; x < f.b.x; x += 3.1f) {  // hinten steht die Felswand
            const float o = x + z.f(-.5f, .5f), y = f.a.z - z.f(2.5f, 3.3f), s = z.f(.9f, 1.2f), w = z.f(-.3f, .3f);
            if (!geh(o, y, 1.6f) && landTiefe(L, {o, y}) > .4f && !verdeckt(o, y, 4.4f)) setz("hl_wand", o, y, w, s, 0.f);
        }
        for (int s = 0; s < 4; s++) {  // Rand der Wege
            const bool quer = s < 2;
            for (float t = (quer ? f.a.x : f.a.z) + .5f; t < (quer ? f.b.x : f.b.z); t += 1.9f) {
                const float o = t + z.f(-.4f, .4f), x = quer ? o : s == 2 ? f.a.x - .9f : f.b.x + .9f, y = !quer ? o : s == 0 ? f.a.z - .9f : f.b.z + .9f, w = z.f(0, 6), g = z.f(.75f, 1.05f);
                const uint32_t art = z.n() % 10;
                if (geh(x, y, .5f) || landTiefe(L, {x, y}) < .1f) continue;
                setz(art < 5 ? "hl_geroell" : art < 7 ? "hl_zapfen2" : art < 9 ? "hl_pilz" : DRUSE[z.n() % 3], x, y, w, s == 1 ? g * .7f : g, 0.f);
            }
        }
        for (int i = 0, n = int((f.b.x - f.a.x) * (f.b.z - f.a.z) * .085f); i < n; i++) {  // Kleines, auch wo man geht, aber nicht auf dem Weg
            const V2 o{z.f(f.a.x, f.b.x), z.f(f.a.z, f.b.z)};
            const float w = z.f(0, 6);
            float nah = 9;
            for (V2 q : p.weg) nah = std::min(nah, laenge(q - o));
            if (p.pilze && i % 9 == 4 && nah > 3.6f && landTiefe(L, o) > 1.6f && laenge(p.start - o) > 12 && laenge(p.ziel - o) > 12) {
                setz(i % 2 ? "pg_beet" : "pg_laterne", o.x, o.z, i % 2 ? .3f * z.f(-1, 1) : w, 1.f, 0.f);
                continue;
            }
            if (nah > 3 && landTiefe(L, o) > .9f && !klang(o.x, o.z)) setz(i % 3 == 2 ? "hl_pilz" : "hl_geroell", o.x, o.z, w, i % 3 == 2 ? .5f + .25f * float(i % 2) : .55f, 0.f);
        }
    }
}
