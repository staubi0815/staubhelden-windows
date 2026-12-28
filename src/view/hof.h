// 4-3 „Unser Hof": Torte, Wege, Türme, Kisten und Tortendiebe. Wird nur von view.cpp eingebunden
static const Color HF_BUNT[3] = {{240, 104, 92, 255}, {120, 220, 116, 255}, {255, 206, 80, 255}};
static std::array<int, 4> hofHob{}, hofBauteZahl{}, hofHaute{};  // so oft schon getan: Danach braucht es kein Tastenbild mehr
static std::array<int, HOF_PLAETZE> hofAlt{}, hofKick{};         // Takte seit dem Aufbau und seit dem letzten Schuss
struct HofStueck {
    V2 von, nach;
    int t = 0;
};
static std::vector<HofStueck> hofFlug;
static int hofKarrenT = 999;
static void hofTorte(V2 o, float y, int n, float gr) {
    const int unten = std::min(n, 10), mitte = std::clamp(n - 10, 0, 8);
    for (int k = 0; k < unten; k++) stelle(T_HF_STUECK, o, y, (k + .5f) * 2 * PI / 10, gr);
    for (int k = 0; k < mitte; k++) stelle(T_HF_STUECK, o, y + .64f * gr, (k + .5f) * 2 * PI / 10 + .2f, gr * .66f);
    for (int k = 0; k < std::max(0, n - 18); k++) stelle(T_HF_STUECK, o, y + 1.08f * gr, k * 2 * PI / 10, gr * .42f);
}
static float hofGross(const HofTurm& t) { return t.stufe > 1 ? 1.28f : 1.05f; }
static void hofBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Hof);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    if (!imBlick(f.mitte(), 46)) return;
    const auto& h = w.hof;
    const bool an = w.hofLaeuft(), vorbei = w.kampfZahl > platz;
    const float T = w.takt, m = f.mitte().z, x0 = f.a.x;
    const V2 torte = hofTorteOrt(f);
    stelle(T_HF_TISCH, torte, 0, 0, 1.05f);
    const float freut = an && h.fertig ? .08f * fabsf(sinf(T * .16f)) : 0;
    hofTorte(torte, 1.02f + freut, an || vorbei ? h.torte : 10, 1.05f);
    // Der Hofmusiker dirigiert neben der Torte
    const V2 hm{x0 + 1.9f, m - 3.4f};
    const float hopst = .1f * fabsf(sinf(T * .12f));
    stelle(T_OG_MUSIKER, hm, hopst, PI * .4f, 1.2f).form[3] = .06f * sinf(T * .12f);
    for (int k = 0; k < 2; k++) stelle(T_OG_ARM, hm + V2{k ? -.12f : .12f, k ? .36f : -.36f}, 1.02f + hopst, PI * .4f, 1.2f, -1.1f - .8f * sinf(T * .12f + k * PI));
    // Lampions quer über den Hof
    for (int s = 0; s < 2; s++)
        for (int k = 0; k < 12; k++) {
            const float u = (k + .5f) / 12, x = x0 + 1.5f + u * 31, haengt = 5.1f - 1.1f * sinf(fmodf(u * 3, 1) * PI);
            const Color c = HF_BUNT[size_t(k + s) % 3];
            stelle(T_HF_LAMPION, {x, f.a.z + .8f + (s ? 0.f : 0.f) + s * 21.2f}, s ? 1.9f + .15f * sinf(T * .03f + k) : haengt, .1f * sinf(T * .03f + k), s ? .7f : 1.1f, 0, c, .8f);
        }
    for (int g = 0; g < HOF_WEGE; g++) {
        const float l = hofWegLang(g);
        for (float s = 1.3f; s < l - 1.6f; s += 1.32f) {
            if (g != 1 && s > l - 3.4f) break;  // das letzte Stück gehört allen dreien
            const V2 o = hofWegOrt(f, g, s), d = hofWegOrt(f, g, s + .3f) - o;
            stelle(T_HF_PFLASTER, o, 0, atan2f(d.x, d.z), 1.18f);
        }
        if (g == 1 && vorbei) continue;
        const bool dran = an && !h.fertig && h.wege >> g & 1;
        const float bebt = dran && !h.los ? .05f * sinf(T * .4f) : 0;
        stelle(T_HF_TOR, {x0 + 33.5f, m + (g - 1) * 7.4f + bebt}, 0, -PI / 2, 1.1f, 0, {150, 112, 210, 255}, dran ? .12f + .1f * sinf(T * .1f) : 0);
    }
    if (hofKarrenT < 200) {  // der Karren rollt herein, lädt ab und rollt wieder hinaus
        const float t = hofKarrenT, fort = std::clamp((t - 110) / 80, 0.f, 1.f), da = std::clamp(t / 26, 0.f, 1.f);
        stelle(T_HF_KARREN, {x0 + 7.4f - 9 * (1 - da) * (1 - da) - 12 * fort * fort, m + 9.f}, 0, 0, .8f);
    }
    for (int k = 0; k < HOF_PLAETZE; k++) {
        const V2 o = hofPlatzOrt(f, k);
        const auto& t = h.turm[size_t(k)];
        stelle(T_HF_PLATZ, o, 0, 0, 1.12f);
        if (!h.da || !t.stufe) continue;
        const float u = std::min(1.f, hofAlt[size_t(k)] / 16.f), auf = u < 1 ? u * (1 + .6f * sinf(u * PI)) : 1, g = hofGross(t);
        const float wackelt = t.hau * .012f * sinf(T * 1.2f), stoss = std::max(0.f, 1 - hofKick[size_t(k)] / 10.f);
        auto& b = stelle(T_HF_TURM_0 + int(t.art), o, .08f, .4f, g);
        b.form[1] = auf, b.form[3] = wackelt;
        const float y = .08f + 1.34f * g * auf;
        if (t.stufe > 1) stelle(T_HF_KRONE, o, .08f + 1.0f * g * auf, T * .01f, g * 1.06f);
        if (t.art == HT::Armbrust)
            stelle(T_HF_ARMBRUST, o - t.blick * (.22f * stoss), y, atan2f(t.blick.x, t.blick.z), g * 1.15f, -.12f * stoss);
        else if (t.art == HT::Leim) {
            auto& q = stelle(T_HF_TOPF, o, y - .06f, .6f, g * 1.02f);
            q.form[1] = 1 + .05f * sinf(T * .1f + k) - .2f * stoss, q.form[0] = q.form[2] = 1 + .12f * stoss;
            if (w.takt % 26 == k * 4) plus(FA::Ring, o, y + .9f * g, .35f, 16, {190, 255, 170, 255});
        } else {
            stelle(T_HF_TROMMEL, o, y - .04f, 0, g * (1 + .1f * stoss)).form[3] = wackelt;
            for (float s : {-1.f, 1.f}) stelle(T_HF_SCHLAEGEL, o + V2{s * 1.0f, -.5f}, y + (.9f + .4f * (1 - stoss)) * g, -s * .75f, g, .2f + .7f * stoss);
        }
    }
    if (!h.da) return;
    for (auto& q : h.kiste) {
        if (q.wer < 0) {
            stelle(T_HF_KISTE_0 + int(q.art), q.pos, 0, .12f * sinf(q.pos.x * 3), 1.02f + (an && !h.los ? .03f * sinf(T * .12f + q.pos.x) : 0));
            continue;
        }
        const auto& p = w.sp[size_t(q.wer)];
        const float u = std::min(1.f, q.t / 6.f), hebt = u * u * (3 - 2 * u);
        auto& l = stelle(T_HF_KISTE_0 + int(q.art), p.pos + p.blick * (.12f + .7f * (1 - hebt)), p.y + (p.held == Held::Magier ? 2.35f : 1.85f) * p.gross * hebt + (p.laeuft ? .07f * fabsf(sinf(T * .22f)) : 0), atan2f(p.blick.x, p.blick.z), .92f);
        l.form[3] = p.laeuft ? .07f * sinf(T * .22f) : 0;
    }
    for (auto& b : h.bolzen) {
        const float u = float(b.t) / HofBolzen::FLUG;
        const V2 d = b.nach - b.von;
        stelle(T_HF_BOLZEN, b.von + d * u, 1.9f * (1 - u) + .8f * u + .3f * sinf(u * PI), atan2f(d.x, d.z), b.wer >= 0 ? 1.7f : 1.25f);
    }
    for (auto& g : w.ge)
        if (g.lebt && g.dieb == 6)
            for (int k = 0; k < std::min(2, g.zahl); k++) stelle(T_HF_STUECK, g.pos + V2{(k - .5f * (g.zahl - 1)) * .5f, 0}, (schwer(g.art) ? 2.75f : 2.1f) + .08f * sinf(T * .3f), T * .05f + k, .85f);
    for (auto& s : hofFlug) {
        const float u = s.t / 30.f;
        stelle(T_HF_STUECK, s.von + (s.nach - s.von) * u, 1 + 3.2f * sinf(u * PI) + .4f * u, s.t * .3f, .85f);
    }
}
static void hofBoden(const Welt& w) {
    if (!w.hofLaeuft()) return;
    const auto& h = w.hof;
    const auto& f = w.plan.kampf[size_t(w.kampf)].f;
    const float T = w.takt;
    if (!h.los && !h.fertig)  // rote Pfeile zeigen, wo sie gleich kommen
        for (int g = 0; g < HOF_WEGE; g++)
            for (float s = fmodf(T * .06f, 2.6f) + 1; h.wege >> g & 1 && s < hofWegLang(g) - 1; s += 2.6f) {
                const V2 o = hofWegOrt(f, g, s), r = norm(hofWegOrt(f, g, s + .4f) - o), q{-r.z, r.x};
                const Color c = mitA({255, 92, 78, 255}, .85f);
                for (float z : {-1.f, 1.f}) viereck(o + r * .55f, o + r * .15f, o - r * .5f + q * (z * .62f), o - r * .1f + q * (z * .62f), .13f, c);
            }
    for (int k = 0; k < HOF_PLAETZE; k++) {
        const auto& t = h.turm[size_t(k)];
        if (!t.stufe || t.art != HT::Leim) continue;
        for (int g = 0; g < HOF_WEGE; g++)
            if (w.hofLeimReicht(k, g)) {
                const V2 o = w.hofLeimOrt(k, g);
                const float r = LEIM_BREIT + (t.stufe > 1 ? .8f : 0), wabert = 1 + .02f * sinf(T * .07f + k);
                kreis(o, .11f, r * wabert, {112, 206, 112, 255}, .1f, .42f);
                for (int b = 0; b < 4; b++) {
                    const float a = b * 1.9f + k, p = fmodf(T * .012f + b * .27f, 1);
                    kreis(o + V2{cosf(a), sinf(a)} * (r * (.3f + .14f * b)), .12f, .12f + .2f * p, mitA({214, 255, 190, 255}, 1 - p), .06f, .3f);
                }
            }
    }
    for (int i = 0; i < 4; i++) {  // wer eine Kiste trägt, sieht, wohin sie passt und wie weit der Turm reicht
        const int k = w.hofTraegt(i);
        if (k < 0) continue;
        const HT art = h.kiste[size_t(k)].art;
        const int hier = w.hofPlatzBei(w.sp[size_t(i)].pos + w.sp[size_t(i)].blick * .5f);
        for (int n = 0; n < HOF_PLAETZE; n++)
            if (const int wie = w.hofPasst(n, art); wie == 0 || wie == 1) kreis(hofPlatzOrt(f, n), .15f, 1.45f + .1f * sinf(T * .15f), wie ? GOLDGELB : WHITE, .16f, .1f);
        if (hier >= 0 && w.hofPasst(hier, art) >= 0) {
            const float r = art == HT::Armbrust ? 7.6f : art == HT::Trommel ? 4.6f : 0;
            if (r > 0) kreis(hofPlatzOrt(f, hier), .14f, r, HF_BUNT[int(art)], .12f, .1f);
        }
    }
}
static void hofTakt(const Welt& w) {
    hofKarrenT++;
    for (int k = 0; k < HOF_PLAETZE; k++) hofAlt[size_t(k)]++, hofKick[size_t(k)]++;
    for (auto& s : hofFlug) s.t++;
    hofFlug.erase(std::remove_if(hofFlug.begin(), hofFlug.end(), [](auto& s) { return s.t > 30; }), hofFlug.end());
    if (w.hofLaeuft() && w.hof.fertig && w.takt % 9 == 0) ringsum(FA::Stern, hofTorteOrt(w.plan.kampf[size_t(w.kampf)].f) + V2{4 * zf() - 2, 4 * zf() - 2}, 3.f, 7, .4f, 34, HF_BUNT[int(zf() * 2.99f)], .07f, .06f);
}
static void hofZeile(const Welt& w) {
    const auto& h = w.hof;
    const bool viele = w.spielerzahl() > 1;
    bool dieb = false;
    for (auto& g : w.ge) dieb |= g.lebt && g.dieb == 6;
    viewText(h.fertig            ? "Die Torte ist gerettet!"
             : w.wellenPause > 0 ? "Unser Hof"
             : dieb              ? viele ? "Haltet den Dieb! Er hat Torte!" : "Halt den Dieb! Er hat Torte!"
             : h.los             ? viele ? "Beschützt die Torte! Haut auf die Türme, das hilft!" : "Beschütz die Torte! Hau auf die Türme, das hilft!"
             : h.kiste.empty()   ? "Alles steht! Gleich kommen sie"
                                 : viele ? "Baut Türme! Kisten auf die runden Plätze stellen" : "Bau Türme! Kisten auf die runden Plätze stellen",
             640, 8, 30, WHITE, 1);
}
static void hofStand(const Welt& w) {
    const auto& h = w.hof;
    const float B = h.voll * 24.f, X = 1238 - B, Y = 74;  // so viele Stücke sind noch da
    DrawRectangleRounded({X - 14, Y - 8, B + 24, 44}, .5f, 8, {40, 30, 62, 215});
    for (int k = 0; k < h.voll; k++) {
        const bool da = k < h.torte;
        const float x = X + k * 24;
        const Color c = da ? Color{255, 150, 184, 255} : Color{92, 76, 122, 255};
        DrawTriangle({x, Y + 4}, {x + 10, Y + 28}, {x + 20, Y + 4}, c);
        if (da) DrawRectangleRounded({x - 1, Y + 1, 22, 7}, 1, 6, {255, 244, 232, 255}), DrawCircleV({x + 10, Y + 1}, 4, {232, 52, 74, 255});
    }
    viewText(TextFormat("Runde %d von %d", w.spiel.runde, HOF_RUNDEN), 640, 64, 24, GOLDGELB, 1);
    if (!h.los) {
        const float u = w.hofBauRest();
        DrawRectangleRounded({520, 94, 240, 14}, 1, 8, {40, 30, 62, 215});
        DrawRectangleRounded({522, 96, std::max(10.f, 236 * u), 10}, 1, 8, u < .2f ? Color{255, 120, 96, 255} : Color{160, 226, 150, 255});
    }
}
static void hofZeichen(const Welt& w) {
    const auto& h = w.hof;
    if (!w.hofLaeuft() || w.wellenPause > 0 || h.fertig) return;
    if (bannerZeit <= 0 || !bannerOben) hofStand(w);
    if (w.wahlZeit) return;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei || w.rettbar(i) >= 0) continue;
        auto ring = [&](V2 o, float hoch, const char* text, int welche) {
            const Vector2 m = bildOrt({o.x, hoch, o.z}, kam);
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 26, 190.f, 560.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, welche);
        };
        const V2 vorn = p.pos + p.blick * .5f;
        if (const int k = w.hofTraegt(i); k >= 0) {
            const int n = w.hofPlatzBei(vorn);
            if (n < 0 || hofBauteZahl[size_t(i)] > 4) continue;
            const int wie = w.hofPasst(n, h.kiste[size_t(k)].art);
            ring(hofPlatzOrt(w.plan.kampf[size_t(w.kampf)].f, n), 2.6f, wie == 0 ? "bauen" : wie == 1 ? "größer!" : wie == 2 ? "tauschen" : "schon groß", 0);
        } else if (const int k2 = w.hofKisteBei(i); k2 >= 0 && hofHob[size_t(i)] < 4)
            ring(h.kiste[size_t(k2)].pos, 1.7f, "aufheben", 0);
        else if (h.los && hofHaute[size_t(i)] < 4)
            for (int n = 0; n < HOF_PLAETZE; n++)
                if (const V2 o = hofPlatzOrt(w.plan.kampf[size_t(w.kampf)].f, n); h.turm[size_t(n)].stufe && laenge(o - p.pos) < 2.1f) ring(o, 3.2f, "draufhauen!", 1), hofHaute[size_t(i)] += p.z == SZ::Angriff && p.t == 1;
    }
}
static bool hofEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3), n = std::clamp(int(e.wert), 0, HOF_PLAETZE - 1);
    const Color staub{206, 178, 232, 255};
    switch (e.art) {
        case EA::SpielRunde:
            return w.spiel.art == SA::Hof;
        case EA::HofKarren:
            hofKarrenT = 0;
            for (auto& q : w.hof.kiste)
                if (q.wer < 0) ringsum(FA::Stern, q.pos, .8f, 6, .32f, 30, HF_BUNT[int(q.art)], .05f, .06f);
            break;
        case EA::HofNimmt:
            hofHob[size_t(i)]++;
            plus(FA::Ring, o, .1f, 1.2f, 12, SPF[i]);
            break;
        case EA::HofLegt:
            ringsum(FA::Staub, o, .12f, 6, .45f, 18, {240, 226, 200, 255}, .04f, .015f);
            break;
        case EA::HofBaut: {
            hofAlt[size_t(n)] = 0;
            const Color c = HF_BUNT[std::clamp(int(e.nach.x), 0, 2)];
            plus(FA::Ring, o, .2f, 3.f, 24, c);
            ringsum(FA::Staub, o, .2f, 10, .8f, 26, {240, 226, 200, 255}, .07f, .03f);
            ringsum(FA::Stern, o, 1.8f, 9, .45f, 34, e.nach.z > 1.5f ? GOLDGELB : c, .06f, .08f);
            if (e.nach.z > 1.5f) sagtEinmal("Größer!", o, GOLDGELB);
            for (int k = 0; k < 4; k++)
                if (w.sp[size_t(k)].aktiv && laenge(w.sp[size_t(k)].pos - o) < 2.6f) hofBauteZahl[size_t(k)]++;
            break;
        }
        case EA::HofVoll:
            if (antwortMensch(w, i)) tasteNein(w, i, 'Y', "Der ist schon groß!");
            else sagtEinmal("Der ist schon groß!", o, {206, 190, 255, 255});
            break;
        case EA::HofLos:
            melden("Sie kommen!", {255, 170, 130, 255}, 90);
            break;
        case EA::HofSchuss:
            hofKick[size_t(n)] = 0;
            plus(FA::Funke, o + e.nach * .8f, 2.f, .8f, 8, WHITE);
            break;
        case EA::HofPlatsch:
        case EA::HofBumm: {
            hofKick[size_t(n)] = 0;
            const Color c = HF_BUNT[e.art == EA::HofBumm ? 2 : 1];
            if (e.art == EA::HofBumm)
                plus(FA::Ring, o, .2f, e.nach.x, 18, c), plus(FA::Ring, o, .3f, e.nach.x * .6f, 14, WHITE);
            else
                for (int g = 0; g < HOF_WEGE; g++)
                    if (w.hofLeimReicht(n, g)) ringsum(FA::Staub, w.hofLeimOrt(n, g), .3f, 9, .6f, 24, {150, 236, 140, 255}, .08f, .06f), plus(FA::Ring, w.hofLeimOrt(n, g), .16f, 3.2f, 18, c);
            break;
        }
        case EA::HofDicker:
            sagtEinmal("Torte!!", o, {255, 170, 130, 255});
            break;
        case EA::HofKlaut:
            sagtEinmal("Hihi, Torte!", o, {255, 170, 190, 255});
            ringsum(FA::Funke, o, 1.6f, 8, .35f, 22, {255, 170, 190, 255}, .05f, .05f);
            break;
        case EA::HofHeim:
            for (int k = 0; k < int(e.wert); k++) hofFlug.push_back({o + V2{k * .5f, 0}, e.nach, -k * 5});
            sagtEinmal("Gerettet!", o, GOLDGELB);
            break;
        case EA::HofFort:
            ringsum(FA::Staub, o, .6f, 8, .7f, 26, staub, .05f, .04f);
            break;
        case EA::HofGeschafft:
            for (int k = 0; k < 4; k++)
                if (w.sp[size_t(k)].aktiv) ringsum(FA::Stern, w.sp[size_t(k)].pos, 1.8f, 8, .4f, 30, GOLDGELB, .06f, .07f);
            melden(int(e.wert) == HOF_RUNDEN ? "Geschafft! Jetzt gibt es Torte!" : "Geschafft! Neue Kisten kommen", GOLDGELB, 130);
            break;
        case EA::HofKlonk:
            if (e.wert < 0) tasteNein(w, int(e.nach.x), 'A', "Erst zu einem Bauplatz!");
            break;
        case EA::HofGlocke:
        case EA::HofLeer:
            break;
        default:
            return false;
    }
    return true;
}
