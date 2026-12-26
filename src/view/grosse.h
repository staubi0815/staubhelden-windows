// Die Großen der Arena: Troll, Magier, Bogenschütze, Kesselhexe, Schatzkobold. Regeln: src/sim/starke.cpp. Wird nur von view.cpp eingebunden
struct GrossWurf {  // was gerade durch die Luft fliegt: großer Pfeil, Pfeil vom Himmel, Flasche
    int art;
    V2 ab, nach;
    int start, dauer;
};
static std::vector<GrossWurf> grossWuerfe;
static int trollTipp = 0, magusTipp = 0, schuetzTipp = 0, kesselTipp = 0, schatzTipp = 0;
static float grossKopf(const Gegner& g) {
    return g.art == Art::Troll ? 3.7f : g.art == Art::Magus ? 4.1f : g.art == Art::Schuetz ? 3.5f : g.art == Art::Hexe ? 3.2f : g.art == Art::Kessel ? 1.9f : g.art == Art::Schatz ? 2.5f
           : g.art == Art::Golem ? 3.6f : g.art == Art::Kipp ? (kippLiegt(g) ? 1.5f : 3.2f) : 3.1f;
}
static void grosseTier(const Welt& w, int i) {
    const auto& g = w.ge[i];
    const float T = float(w.takt), hops = hopsHoch(g);
    float dreh = atan2f(g.blick.x, g.blick.z);
    auto ton = toenung(g);
    const bool laeuft = g.z == GZ::Laeuft && g.eis <= 0, wirr = g.z == GZ::Betaeubt, sagtAn = g.z == GZ::Ansage;
    const float an = sagtAn ? std::min(1.f, float(g.t) / float(g.dauer)) : 0;
    const float S = (g.art == Art::Troll ? 1.12f : g.art == Art::Magus ? 1.12f : g.art == Art::Schuetz ? 1.12f : 1.08f) * (g.z == GZ::Entsteht ? std::min(1.f, .25f + g.t / 45.f) : 1) * (g.blitz > 0 ? 1 + .1f * sinf(g.blitz * .39f) : 1);
    const V2 vor{sinf(dreh), cosf(dreh)};
    const float t = schritt[4 + i] * 1.2f + i;
    if (g.art == Art::Troll) {
        const bool steckt = trollOffen(g) && g.zahl == 0 && !wirr, dreht = sagtAn && g.zahl == 1, mampft = nascht(g);
        if (dreht) {  // holt weit aus, dann einmal ganz herum
            const int rest = g.dauer - g.t;
            dreh += rest > 14 ? -1.1f * std::min(1.f, an * 2) : -1.1f + (1.1f + 2 * PI) * (1 - rest / 14.f);
        }
        const float y = laeuft ? .09f * fabsf(sinf(t)) : 0, zieht = steckt ? .5f + .5f * sinf(g.t * .22f) : 0;
        const float roll = laeuft ? .08f * sinf(t) : wirr || (trollOffen(g) && g.zahl == 1) ? .13f * sinf(g.t * .16f) : 0;
        const float neigt = steckt ? .26f - .3f * zieht : sagtAn && !dreht ? (g.t > g.dauer - 6 ? .2f : -.2f * std::min(1.f, an * 1.6f)) : 0;
        auto& l = stelle(T_GR_TROLL, g.pos, y + hops, dreh, S, neigt, ton.c, ton.s);
        l.form[3] = roll, l.form[1] = mampft ? 1 + .025f * sinf(g.t * .5f) : 1;
        const V2 v{sinf(dreh), cosf(dreh)}, q{v.z, -v.x};
        const float hoch = 1.9f * cosf(neigt), raus = 1.9f * sinf(neigt);
        float keule = laeuft ? -.12f + .18f * sinf(t) : 0, hand = laeuft ? -.45f * sinf(t) : .1f;
        if (sagtAn && !dreht) keule = g.t > g.dauer - 6 ? -2.f + 2.45f * (1 - (g.dauer - g.t) / 6.f) : -2.f * std::min(1.f, an * 1.7f), hand = keule * .8f;
        if (steckt) keule = .45f - .05f * zieht, hand = -.9f - .3f * zieht;  // zerrt mit beiden Händen daran
        if (mampft) hand = -2.15f + .16f * sinf(g.t * .5f), keule = .1f;
        auto& a = stelle(T_GR_TROLLKEULE, g.pos + q * (1.02f * S) + v * (raus * S), hoch * S + y + hops, dreh, S, keule, ton.c, ton.s);
        a.form[3] = roll;
        auto& b = stelle(T_GR_TROLLARM, g.pos + q * (-1.02f * S) + v * (raus * S), hoch * S + y + hops, dreh + (steckt ? .5f : mampft ? .45f : 0), S, hand, ton.c, ton.s);
        b.form[3] = roll;
        if (mampft) {
            const float weg = 1 - .75f * float(g.t) / float(g.dauer);  // der Keks wird immer kleiner
            stelle(T_GR_KEKS, g.pos + v * (1.12f * S) - q * (.3f * S), 2.05f * S, dreh, 1.05f * weg, PI / 2 - .3f);
        }
        return;
    }
    if (g.art == Art::Magus) {
        const bool frisch = laeuft && g.t < 16 && (g.trug || g.frist > 1), offen = !g.trug && (g.z == GZ::Pause || wirr);
        const float da = frisch ? std::min(1.f, g.t / 13.f) : 1, y = offen ? .02f : .2f + .09f * sinf(T * .07f + i);
        if (g.trug) ton = {{214, 206, 255, 255}, std::max(ton.s, .3f + .1f * sinf(T * .2f))};  // etwas blasser als der echte, und sein Stab ist dunkel
        const float neigt = offen ? .12f : sagtAn ? -.12f * an : 0;
        auto& l = stelle(T_GR_MAGUS, g.pos, y + hops, dreh, S * da, neigt, ton.c, ton.s);
        l.form[3] = .05f * sinf(T * .05f + i);
        // Nach dem Zaubern rutscht ihm der Hut über die Augen
        const float rutscht = offen ? std::min(1.f, g.t / 12.f) * std::min(1.f, std::max(0.f, float(g.dauer - g.t) / 14.f)) : 0;
        stelle(T_GR_HUT, g.pos + vor * ((.03f + 2.1f * sinf(neigt) + .1f * rutscht) * S * da), (2.18f - .3f * rutscht + .12f * an) * S * da + y + hops, dreh, S * da, neigt + .28f * rutscht, ton.c, ton.s);
        const float hebt = sagtAn ? -1.15f * std::min(1.f, an * 2) + .1f * sinf(T * .5f) : offen ? .15f : -.1f + .06f * sinf(T * .06f);
        stelle(T_GR_STAB, g.pos + V2{vor.z, -vor.x} * (.52f * S * da), 1.42f * S * da + y + hops, dreh, S * da, hebt, ton.c, ton.s);
        if (!g.trug) {
            leuchte(g.pos + vor * .5f, sagtAn ? 4.f : 2.4f, sagtAn ? .7f : .35f);
            if (w.takt % (sagtAn ? 3 : 9) == 0) plus(FA::Funke, g.pos + V2{vor.z, -vor.x} * .6f + vor * (sagtAn ? 1.f : .4f), sagtAn ? 2.6f : 2.5f, .3f, 24, {170, 236, 255, 255}, {zf() * .04f - .02f, .02f, zf() * .04f - .02f});
        }
        return;
    }
    if (g.art == Art::Schuetz) {
        const float y = laeuft ? .1f * fabsf(sinf(t)) : 0, hoch = sagtAn && g.zahl ? -.95f * std::min(1.f, an * 2) : 0;
        const bool spannt = sagtAn, los = g.z == GZ::Pause && g.t < 10 && g.dauer > 60;
        auto& l = stelle(T_GR_SCHUETZ, g.pos, y + hops, dreh, S, spannt ? -.08f * an : 0, ton.c, ton.s);
        l.form[3] = laeuft ? .07f * sinf(t) : wirr ? .12f * sinf(g.t * .17f) : 0;
        const float zittert = spannt && !g.zahl && g.t > g.dauer - STRICH_FEST ? .02f * sinf(T * 1.7f) : 0;
        stelle(T_GR_BOGEN, g.pos, (1.45f + zittert) * S + y + hops, dreh, S * (los ? 1.06f : 1), spannt ? hoch : wirr || (g.z == GZ::Pause && !los) ? .5f : .3f, ton.c, ton.s);
        if (spannt) stelle(T_GR_PFEIL, g.pos + vor * ((.85f - .25f * an) * S * cosf(hoch)), (1.45f + zittert - .8f * sinf(hoch)) * S, dreh, S, hoch, WHITE, !g.zahl && g.t > g.dauer - STRICH_FEST ? .35f + .35f * sinf(T * .8f) : 0);
        return;
    }
    if (g.art == Art::Hexe) {
        const float y = laeuft ? .07f * fabsf(sinf(t)) : 0, neigt = wirr ? .22f : sagtAn && g.zahl ? -.18f * an : 0;
        auto& l = stelle(T_GR_HEXE, g.pos, y + hops, dreh, S, neigt, ton.c, ton.s);
        l.form[3] = laeuft ? .08f * sinf(t) : wirr ? .06f * sinf(g.t * .3f) : 0;
        const float arm = sagtAn ? (g.zahl ? -2.2f * std::min(1.f, an * 1.5f) : -.9f + .5f * sinf(T * .3f)) : wirr ? .3f : -.2f + (laeuft ? .2f * sinf(t) : .1f * sinf(T * .1f));
        const V2 hand = g.pos + V2{vor.z, -vor.x} * (.44f * S);
        stelle(T_GR_LOEFFEL, hand + vor * (1.05f * sinf(neigt) * S), 1.05f * S + y + hops, dreh, S, arm, ton.c, ton.s);
        if (sagtAn && g.zahl) stelle(T_GR_FLASCHE, hand - vor * .1f, 2.f * S, T * .2f, 1.1f);
        if (wirr && w.takt % 9 == 0)
            for (int s : {-1, 1}) plus(FA::Funke, g.pos + V2{vor.z, -vor.x} * (.2f * s) + vor * .45f, 1.6f, .26f, 22, {120, 200, 255, 255}, {s * .03f, .03f, 0});
        return;
    }
    if (g.art == Art::Kessel) {
        const int rest = KESSEL_KOCHT[int(w.stufe)] - g.t;
        const bool gleich = laeuft && rest < 50;
        const float b = gleich ? (1 - rest / 50.f) : 0;
        auto& l = stelle(T_GR_KESSEL, g.pos, 0, dreh + .06f * b * sinf(T * .9f), S * 1.05f, 0, ton.c, ton.s);
        l.form[1] = 1 + (gleich ? -.14f * b + .05f * sinf(T * .8f) : .02f * sinf(T * .09f)), l.form[0] = l.form[2] = 1 + .1f * b;
        if (g.eis <= 0 && w.takt % (gleich ? 3 : 10) == 0) plus(FA::Funke, g.pos + V2{zf() - .5f, zf() - .5f}, 1.4f, .3f + .2f * zf(), 34, {180, 255, 130, 255}, {0, .025f, 0});
        if (w.takt % 6 == 0) plus(FA::Funke, g.pos + V2{zf() * 1.2f - .6f, .3f + zf() * .5f}, .15f, .4f, 16, zf() < .5f ? Color{255, 190, 90, 255} : Color{255, 120, 60, 255}, {0, .03f, 0});
        return;
    }
    // Schatzkobold
    const bool puste = g.z == GZ::Pause && g.dauer > 40;
    const float u = sagtAn ? an : 0, y = laeuft ? .16f * fabsf(sinf(t * 1.4f)) : 0;
    auto& l = stelle(T_GR_SCHATZ, g.pos, y + hops - 2.f * u * u, dreh + (sagtAn ? g.t * .35f : 0), S, laeuft ? .18f : puste ? .1f + .08f * sinf(g.t * .3f) : 0, ton.c, ton.s);
    l.form[3] = laeuft ? .12f * sinf(t * 1.4f) : wirr ? .12f * sinf(g.t * .2f) : 0;
    if (puste) l.form[1] = 1 + .06f * sinf(g.t * .3f);
    if (sagtAn && w.takt % 3 == 0) ringsum(FA::Staub, g.pos, .1f, 2, .5f, 18, {176, 144, 122, 255}, .07f, .08f);
    if (laeuft && w.takt % 11 == 0) plus(FA::Stern, g.pos - g.blick * .8f, 1.8f, .24f, 26, GOLDGELB, {0, .01f, 0}, zf() * 360);
}
static void grosseFlug(const Welt& w) {
    for (size_t k = 0; k < grossWuerfe.size();) {
        const auto& f = grossWuerfe[k];
        const int t = w.takt - f.start;
        if (t < 0 || t > f.dauer) {
            grossWuerfe.erase(grossWuerfe.begin() + long(k));
            continue;
        }
        const float u = float(t) / float(f.dauer);
        const V2 d = f.nach - f.ab, o = f.ab + d * u;
        const float dreh = atan2f(d.x, d.z);
        if (f.art == 0) {
            stelle(T_GR_PFEIL, o, 1.45f, dreh, 1.7f, 0, WHITE, .3f);
            if (t % 2 == 0) plus(FA::Funke, o, 1.45f, .5f, 14, {255, 240, 190, 255});
        } else if (f.art == 1) {  // erst hinauf, dann senkrecht herunter
            const int fall = 20, rest = f.dauer - t;
            if (rest < fall) stelle(T_GR_PFEIL, f.nach, .5f + rest * .62f, 0, 1.15f, PI / 2);
            else if (t < 16) stelle(T_GR_PFEIL, f.ab + norm(d) * (t * .12f), 2.f + t * .75f, dreh, 1.f, -1.2f);
        } else {
            stelle(T_GR_FLASCHE, o, 1.6f * (1 - u) + 11.f * u * (1 - u), t * .1f, 1.15f, t * .22f);
        }
        k++;
    }
}
static void grosseZeichen(const Welt& w) {
    if (w.wahlZeit) return;
    for (auto& g : w.ge) {
        if (!g.lebt || !imBlick(g.pos)) continue;
        const char* t = nullptr;
        if (nascht(g) && trollTipp < 6) t = "Er nascht! Stört ihn!";
        if (trollOffen(g) && g.zahl == 0 && g.z == GZ::Pause && g.dauer > 60 && trollTipp < 4) t = "Die Keule steckt fest!";
        if (g.art == Art::Kessel && g.z == GZ::Laeuft && kesselTipp < 3) t = "Kessel umhauen!";
        if (!t) continue;
        const Vector2 m = bildOrt({g.pos.x, grossKopf(g) + (g.gross ? 1.5f : .8f), g.pos.z}, kam);
        viewText(t, m.x, std::max(56.f, m.y - 14), 28, {255, 236, 150, 255}, 1);
    }
}
static const char* starkRat(Art a) {
    switch (a) {
        case Art::Krieger: return "Achtung, ein großer Ritter!";
        case Art::Golem: return "Ein Golem! Haut zu, wenn er schnauft.";
        case Art::Troll: return "Ein Troll! Seine Keule bleibt stecken.";
        case Art::Magus: return "Ein großer Magier! Welcher ist der echte?";
        case Art::Schuetz: return "Ein Meisterschütze! Weg von der Linie!";
        case Art::Hexe: return "Eine Kesselhexe! Haut den Kessel um!";
        case Art::Schatz: return "Ein Schatzkobold! Fangt ihn, schnell!";
        case Art::Kipp: return "Ein Riesen-Kippstein! Springt ihm auf den Rücken!";
        case Art::Topfling: return "Achtung, ein Riesen-Topfling!";
        default: return "Achtung, ein ganz Starker!";
    }
}
static bool grosseEreignis(const Welt& w, const Ereignis& e) {
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    const Color ERDE{176, 144, 122, 255}, WEISS{255, 250, 232, 255}, LILA{206, 170, 255, 255}, GRUEN{170, 240, 120, 255};
    switch (e.art) {
        case EA::TrollHaut:
            wackel = std::max(wackel, e.wert ? .5f : .9f);
            ringsum(FA::Staub, e.pos, .2f, 14, 1.3f, 30, ERDE, e.wert ? .16f : .1f, .03f), plus(FA::Ring, e.pos, .1f, e.wert ? 5.f : 3.4f, 18, WEISS);
            if (!e.wert)
                for (int k = 0; k < 5; k++) fliegt(T_FELS, {e.pos.x, .3f, e.pos.z}, {zf() * .14f - .07f, .13f + .06f * zf(), zf() * .14f - .07f}, .26f);
            else sagt("Huiii!", e.pos, WEISS);
            return true;
        case EA::TrollNascht: sagt("Mjam!", e.pos, {255, 214, 150, 255}); return true;
        case EA::TrollSatt:
            ringsum(FA::Stern, e.pos, 1.4f, 8, .4f, 34, {150, 240, 150, 255}, .06f, .07f);
            sagt("Gestärkt!", e.pos, {150, 240, 150, 255});
            return true;
        case EA::TrollKeks:
            trollTipp += 2;
            sagt("Mein Keks!", e.pos, {255, 214, 150, 255});
            for (int k = 0; k < 5; k++) fliegt(T_GR_KEKS, {e.pos.x, 2, e.pos.z}, {zf() * .12f - .06f, .1f + .05f * zf(), zf() * .12f - .06f}, .28f);
            return true;
        case EA::MagusWeg: ringsum(FA::Staub, e.pos, 1.f, 10, 1.1f, 26, LILA, .07f, .03f), plus(FA::Ring, e.pos, .3f, 2.6f, 18, LILA); return true;
        case EA::MagusDa:
            ringsum(FA::Stern, e.pos, 1.2f, 8, .4f, 30, {200, 230, 255, 255}, .09f, .05f), plus(FA::Staub, e.pos, 1.f, 2.2f, 22, LILA);
            return true;
        case EA::MagusZaubert: ringsum(FA::Funke, e.pos, 2.4f, 7, .4f, 26, {170, 236, 255, 255}, .05f, .05f); return true;
        case EA::MagusWirkt: wackel = std::max(wackel, .35f), plus(FA::Ring, e.pos, 1.8f, 3, 18, {190, 240, 255, 255}); return true;
        case EA::MagusKonfetti: {  // aus den falschen kommt nur Konfetti
            static const Color K[5] = {{255, 120, 130, 255}, {255, 214, 96, 255}, {130, 220, 140, 255}, {130, 190, 255, 255}, {220, 160, 255, 255}};
            for (int k = 0; k < 12; k++) plus(FA::Funke, e.pos, 2.4f, .3f, 40, K[k % 5], {zf() * .16f - .08f, .06f + zf() * .07f, zf() * .16f - .08f});
            return true;
        }
        case EA::TrugPlatzt:
            ringsum(FA::Staub, e.pos, 1.2f, 9, 1.f, 24, LILA, .08f, .03f), plus(FA::Ring, e.pos, 1.f, 2.4f, 14, WHITE);
            if (e.wert) sagt("Puff! Falscher!", e.pos, LILA);
            return true;
        case EA::SchuetzSpannt: return true;
        case EA::SchuetzSchuss:
            wackel = std::max(wackel, .5f);
            grossWuerfe.push_back({0, e.pos, e.nach, w.takt, 13});
            plus(FA::Ring, e.pos + norm(e.nach - e.pos) * 1.2f, 1.4f, 2.2f, 12, WEISS);
            return true;
        case EA::SchuetzOha:
            sagt(schuetzTipp++ % 2 ? "Oh, Entschuldigung!" : "Ups, der war für die!", e.pos, GOLDGELB);
            ringsum(FA::Stern, e.pos, 1.2f, 6, .4f, 26, GOLDGELB, .09f, .06f);
            return true;
        case EA::SchuetzRegen: grossWuerfe.push_back({1, e.pos, e.nach, w.takt, int(e.wert)}); return true;
        case EA::HexeStellt: ringsum(FA::Funke, e.pos, 1.2f, 6, .4f, 30, GRUEN, .05f, .05f); return true;
        case EA::HexeWirft: grossWuerfe.push_back({2, e.pos, e.nach, w.takt, int(e.wert)}); return true;
        case EA::KesselDa: ringsum(FA::Staub, e.pos, .2f, 10, 1.f, 26, ERDE, .09f, .03f), wackel = std::max(wackel, .3f); return true;
        case EA::KesselBrodelt: sagt("Blubb!", e.pos, GRUEN); return true;
        case EA::KesselSpuckt:
            for (int k = 0; k < 9; k++) plus(FA::Funke, e.pos, 1.5f, .5f, 30, GRUEN, {(e.nach.x - e.pos.x) * .03f + zf() * .06f - .03f, .1f + .04f * zf(), (e.nach.z - e.pos.z) * .03f + zf() * .06f - .03f});
            return true;
        case EA::KesselUm:
            kesselTipp += 2;
            wackel = std::max(wackel, .6f);
            fliegt(T_GR_KESSEL, {e.pos.x, .6f, e.pos.z}, {.05f, .2f, .06f}, .9f);
            ringsum(FA::Staub, e.pos, .3f, 16, 1.2f, 40, GRUEN, .13f, .03f), plus(FA::Ring, e.pos, .1f, 5, 24, GRUEN);
            sagt("Mein schöner Kessel!", e.pos, GRUEN);
            return true;
        case EA::SchatzGraebt: sagt("Er gräbt sich weg!", e.pos, GOLDGELB); return true;
        case EA::SchatzPuste: sagt(schatzTipp++ % 2 ? "Uff!" : "Puh, schwer!", e.pos, GOLDGELB); return true;
        case EA::SchatzVerliert: ringsum(FA::Stern, e.pos, 1.4f, 6, .34f, 26, GOLDGELB, .1f, .09f); return true;
        case EA::SchatzWeg:
            ringsum(FA::Staub, e.pos, .2f, 10, 1.1f, 28, ERDE, .08f, .05f);
            sagt("Weg ist er!", e.pos, WEISS);
            return true;
        case EA::SchatzGefangen:
            wackel = std::max(wackel, .4f);
            ringsum(FA::Stern, e.pos, .8f, 20, .5f, 50, GOLDGELB, .13f, .13f), plus(FA::Ring, e.pos, .2f, 5, 26, GOLDGELB);
            sagt("Schatz erwischt!", e.pos, GOLDGELB);
            return true;
        default: return false;
    }
}
