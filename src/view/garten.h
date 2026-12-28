// S-5 „Nachts im Heckengarten": Hecken, Glühnoten, Geister, Glocke. Regeln in src/sim/garten.cpp. Nur für view.cpp
static std::array<float, GA_ZELLEN> gaHecke{}, gaNoteAuf{};  // wächst und verschwindet sanft
static float gaSchwung = 0, gaBalken = 0;
static const Color GA_BUNT[4] = {{255, 128, 164, 255}, {112, 178, 255, 255}, {132, 230, 146, 255}, {255, 206, 104, 255}};
static const char* const GA_KOMMT[4] = {"Rosi kommt!", "Schlaubi kommt!", "Trödel kommt!", "Bibber kommt!"};
static bool gaDa(const Welt& w) { return !w.plan.kampf.empty() && w.plan.kampf[0].spiel == SA::Garten; }
static void gaKamera(const Welt& w, V2& ziel, float& weit, float& steil) {
    if (gaDa(w)) ziel = w.plan.kampf[0].f.mitte() + V2{0, .55f}, weit = 47, steil = .72f;
}
static void gaGeistBild(const Welt& w, const GaGeist& g, V2 o, float T) {
    const auto& s = w.garten;
    const bool bang = s.angst > 0 && g.z == 1, bald = bang && s.angst < 2 * TAKT && s.angst / 12 % 2;
    const float q = T * .09f + g.art * 1.7f;
    float y = .28f + .1f * sinf(q), gr = 1.2f, neigt = .06f * sinf(q * .8f), dreh = std::clamp(atan2f(g.blick.x, g.blick.z), -.85f, .85f), kipp = -.2f;
    if (fabsf(g.blick.x) < .3f) dreh = .25f * sinf(q * .4f);  // auch von hinten sieht man das Gesicht
    Color c = bang && !bald ? Color{104, 116, 226, 255} : bald ? WHITE : GA_BUNT[g.art];
    float ts = bald ? .2f : .62f;
    if (g.z == 1 && !bang && g.fest > 0 && g.fest / 7 % 2) c = WHITE, ts = .45f;  // blinkt: gerade erst aufgewacht, ein Schlag hilft noch nicht
    int gesicht = bang ? T_GA_BANG : T_GA_FRECH;
    if (!g.z) y += .12f * fabsf(sinf(q * 2)), gr = 1.05f;
    if (g.z == 2) dreh = .7f * sinf(T * .16f), neigt = .22f * sinf(T * .21f), gesicht = T_GA_WIRR, y = .1f;
    if (g.z == 3) c = WHITE, ts = .25f, gr = .72f, y = 1.7f + .2f * sinf(q * 2), gesicht = T_GA_FROH;
    if (bang) o = o + V2{.05f * sinf(T * 1.3f), 0};
    auto teil = [&](int was, Color f, float t) {
        auto& l = stelle(was, o, y, dreh, gr, kipp, f, t);
        l.form[3] = neigt, l.form[1] = 1 + .05f * sinf(q * 2), l.form[0] = l.form[2] = 1 - .03f * sinf(q * 2);
    };
    teil(T_GA_GEIST, c, ts), teil(gesicht, WHITE, 0), teil(T_GA_DING0 + g.art, WHITE, 0);
}
static void gaBild(const Welt& w) {
    if (!gaDa(w)) return;
    const auto& s = w.garten;
    const V2 m = w.plan.kampf[0].f.mitte();
    const float T = float(w.takt);
    stelle(T_GA_BODEN, m, 0, 0, 1);
    stelle(T_GA_LAUBE, m + V2{0, -1}, .02f, 0, 1);
    for (int z = -1; z <= GA_Z; z++)
        for (int x = -1; x <= GA_X; x++) {
            const bool rand = x < 0 || z < 0 || x == GA_X || z == GA_Z;
            const float da = rand ? 1 : gaHecke[size_t(z * GA_X + x)];
            if (da < .03f) continue;
            const uint32_t h = (uint32_t(x + 3) * 73856093u ^ uint32_t(z + 5) * 19349663u) * 2654435761u >> 9;
            auto& l = stelle(T_GA_HECKE0 + int(h % 3), m + V2{float(x - GA_X / 2), float(z - GA_Z / 2)} * GA_MASS, -.9f * (1 - da), float(h / 3 % 4) * PI / 2, 1);
            l.form[1] = (rand && z == GA_Z ? .55f : .82f) * (.25f + .75f * da) + .02f * sinf(T * .03f + x + z * 2.f);  // vorn niedriger, sonst verdeckt sie die unterste Reihe
        }
    const bool an = w.gaLaeuft();
    int k = 0;
    for (float auf : gaNoteAuf) {
        const int hier = k++;
        if (auf < .05f || !an) continue;
        const V2 o = w.gaOrt(hier);
        const float q = T * .06f + float(hier % GA_X) * .5f;
        stelle(T_SK_NOTE, o, .3f + .12f * sinf(q), .5f * sinf(q * .6f), 1.05f * auf, -.25f, s.rest <= 6 ? WHITE : Color{255, 226, 120, 255}, s.rest <= 6 ? .55f + .3f * sinf(T * .15f) : .62f);
    }
    for (int c = 0; c < GA_ZELLEN; c++) {
        if (w.gaFeld(c % GA_X, c / GA_X) != 'B' || gaHecke[size_t(c)] > .5f) continue;
        const V2 o = m + V2{float(c % GA_X - GA_X / 2), float(c / GA_X - GA_Z / 2)} * GA_MASS;
        const bool wach = an && !s.glocke[size_t(c)];
        stelle(T_GA_SOCKEL, o, 0, 0, .9f, 0, wach ? WHITE : Color{120, 110, 150, 255}, wach ? 0 : .5f);
        stelle(T_GA_GLOCKE, o, 1.14f, 0, .95f, 0, wach ? GOLDGELB : Color{120, 110, 150, 255}, wach ? .12f + .1f * sinf(T * .1f) : .55f).form[3] = gaSchwung * sinf(T * .4f) + (wach ? .05f * sinf(T * .05f) : 0);
        if (wach) leuchte(o + V2{0, .6f}, 4, .5f);
    }
    leuchte(m + V2{0, -1}, 6, .45f);  // die Lichterkette an der Laube
    if (!an) return;
    if (s.angst > 0) leuchte(m, 19, .35f);
    for (auto& g : s.geist)
        if (g.z) leuchte(m + g.o, 3.2f, .4f);
    if (s.fertig) {  // alle vier sind froh und tanzen um die Laube
        for (int a = 0; a < 4; a++) {
            GaGeist g;
            g.art = a, g.z = 3;
            const float q = T * .03f + a * PI / 2;
            const V2 o = m + V2{0, -1} + V2{sinf(q) * 3.4f, cosf(q) * 2.6f};
            const float hopst = .35f * fabsf(sinf(T * .12f + a));
            for (int was : {int(T_GA_GEIST), int(T_GA_FROH), T_GA_DING0 + a}) stelle(was, o, .4f + hopst, .4f * sinf(q * 3), 1.35f, -.2f, GA_BUNT[a], was == T_GA_GEIST ? .3f : 0).form[3] = .15f * sinf(T * .12f + a);
        }
        return;
    }
    for (auto& g : s.geist) gaGeistBild(w, g, m + g.o, T);
}
static void gaBoden(const Welt& w) {
    if (!w.gaLaeuft() || w.garten.fertig) return;
    const auto& s = w.garten;
    const V2 m = w.feldMitte();
    const float T = float(w.takt);
    for (auto& g : s.geist) {
        if (g.z == 3) continue;
        kreis(m + g.o, .05f, .55f, {30, 20, 50, 120}, .4f, .6f);
        if (g.z == 1 && !s.angst) kreis(m + g.o, .06f, .85f + .05f * sinf(T * .2f), mitA(GA_BUNT[g.art], .75f), .1f, .12f);
    }
    if (s.rest <= 6 && !s.pause)  // die letzten findet man leicht
        for (int k = 0; k < GA_ZELLEN; k++)
            if (s.note[size_t(k)]) kreis(w.gaOrt(k), .06f, .8f + .25f * fabsf(sinf(T * .07f)), GOLDGELB, .14f, .1f);
}
static void gaTakt(const Welt& w) {
    if (!gaDa(w)) return;
    const auto& s = w.garten;
    const bool an = w.gaLaeuft(), neu = w.takt < 3;
    for (int k = 0; k < GA_ZELLEN; k++) {
        const float will = w.gaFeld(k % GA_X, k / GA_X) == '#' && !w.gewonnen ? 1.f : 0.f;
        float &h = gaHecke[size_t(k)], &n = gaNoteAuf[size_t(k)];
        h = neu ? will : h + std::clamp(will - h, -.03f, .03f);
        n = an && s.note[size_t(k)] ? n + (1 - n) * .12f : n * .6f;
    }
    gaSchwung *= .985f;
    if (!an) {
        gaBalken = 0;
        return;
    }
    const int je = std::max(1, s.soll / std::max(1, s.strophen)), fehlt = s.rest + std::max(0, s.strophen - 1 - s.strophe) * je;
    gaBalken += (1 - float(fehlt) / float(std::max(1, s.soll)) - gaBalken) * .2f;
    const V2 m = w.feldMitte();
    for (auto& g : s.geist)
        if (g.z == 1 && w.takt % 9 == g.art * 2) plus(FA::Staub, m + g.o + V2{(zf() - .5f) * .6f, .2f}, .2f, .35f, 26, mitA(GA_BUNT[g.art], .6f), {0, .015f, 0});
    if (s.fertig && w.takt % 6 == 0) ringsum(FA::Stern, m + V2{20 * zf() - 10, 10 * zf() - 5}, 1.8f, 6, .4f, 40, GA_BUNT[int(zf() * 3.99f)], .06f, .08f);
}
static void gaZeichen(const Welt& w) {
    const auto& s = w.garten;
    if (!w.gaLaeuft() || w.wellenPause > 0 || s.pause || (bannerZeit > 0 && bannerOben)) return;
    balkenOben(s.fertig ? 1 : gaBalken, GOLDGELB);
    if (s.fertig) return;
    viewText(rundenText(w, "Runde", 3), 150, 18, 26, GOLDGELB, 1);
    if (const int d = w.gaDarf()) {
        const int uebrig = std::max(0, d - s.erwischt);
        viewText(TextFormat("Noch %d %s", uebrig, uebrig == 1 ? "Versuch" : "Versuche"), 150, 50, 22, uebrig < 2 ? Color{255, 150, 130, 255} : Color{214, 206, 236, 255}, 1);
    }
    if (s.angst > 0) uhrOben(s.angst);
}
static void gaZeile(const Welt& w) {
    const auto& s = w.garten;
    const bool viele = w.spielerzahl() > 1;
    int blase = 0, alle = 0;
    for (auto& p : w.sp) blase += p.aktiv && p.z == SZ::Blase, alle += p.aktiv;
    const bool nochEine = s.strophe + 1 < s.strophen;
    viewText(s.fertig        ? "Das Lied ist wieder ganz!"
             : s.pause       ? "Geschafft! Gleich geht es weiter"
             : s.angst > 0   ? viele ? "Jetzt haben sie Angst! Fangt sie!" : "Jetzt haben sie Angst! Fang sie!"
             : blase == alle ? "Alle erwischt! Gleich geht es weiter"
             : blase         ? blase > 1 ? "Befreit eure Freunde aus den Blasen! Y halten" : "Hol deinen Freund aus der Blase! Y halten"
             : s.rest <= 6   ? TextFormat(nochEine ? s.rest == 1 ? "Noch eine Note bis zur zweiten Strophe!" : "Noch %d Noten bis zur zweiten Strophe!" : s.rest == 1 ? "Noch eine Note!" : "Noch %d Noten!", s.rest)
             : viele         ? "Sammelt alle Glühnoten ein!"
                             : "Sammle alle Glühnoten ein!",
             640, 8, 30, WHITE, 1);
}
static bool gaEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3), art = std::clamp(int(e.nach.x), 0, 3);
    switch (e.art) {
        case EA::GaNote:
            ringsum(FA::Funke, o, .8f, 5, .32f, 20, GOLDGELB, .06f, .06f), plus(FA::Ring, o, .1f, 1.1f, 14, SPF[i]);
            break;
        case EA::GaGlocke:
            gaSchwung = .5f;
            for (int k = 0; k < 4; k++) plus(FA::Ring, o, .4f, 4.f + 5 * k, 26 + 9.f * k, k % 2 ? WHITE : GOLDGELB);
            ringsum(FA::Stern, o, 1.4f, 12, .45f, 36, GOLDGELB, .1f, .08f), sagtEinmal("Dong!", o, GOLDGELB);
            break;
        case EA::GaGlockeNeu:
            plus(FA::Ring, o, .3f, 2.4f, 26, GOLDGELB), ringsum(FA::Funke, o, 1.f, 6, .4f, 26, GOLDGELB, .05f, .06f);
            break;
        case EA::GaKommt:
            sagtEinmal(GA_KOMMT[i], o + V2{i % 2 ? 1.8f : -1.8f, i / 2 * -.9f}, GA_BUNT[i]), ringsum(FA::Staub, o, .4f, 8, .6f, 26, GA_BUNT[i], .06f, .04f);
            break;
        case EA::GaWirr:
            sagtEinmal("Huch!", o, GA_BUNT[art]), ringsum(FA::Staub, o, .8f, 8, .7f, 24, GA_BUNT[art], .08f, .04f), plus(FA::Ring, o, .4f, 1.8f, 14, WHITE);
            break;
        case EA::GaPuff:
            ringsum(FA::Staub, o, .8f, 12, 1.f, 32, GA_BUNT[art], .1f, .05f), ringsum(FA::Stern, o, 1.2f, 9, .42f, 32, GOLDGELB, .1f, .09f);
            sagtEinmal("Puff!", o, GOLDGELB), wackel = std::max(wackel, .2f);
            break;
        case EA::GaErwischt:
            ringsum(FA::Staub, o, .8f, 12, .9f, 30, {206, 180, 246, 255}, .1f, .05f), sagtEinmal("Hab dich!", o, {255, 170, 200, 255});
            if (w.spielerzahl() == 1) melden("Erwischt! Zurück an den Anfang", {255, 200, 160, 255}, 100);
            break;
        case EA::GaStrophe:
            melden("Zweite Strophe! Neue Noten!", GOLDGELB, 130), jubelnAlle(w);
            break;
        case EA::GaGeschafft:
            jubelnAlle(w);
            break;
        case EA::GaRunde:
            snprintf(banner, 64, "Runde %d!", w.frist() ? w.rundeNr() : int(e.wert));
            snprintf(banner2, 64, "%s", w.wertung.dran > 0 ? "Neue Noten sind da" : e.nach.x < .5f ? "Der Garten sieht jetzt anders aus" : w.garten.geist.size() > 3 ? "Jetzt sind alle vier Geister wach" : "Noch ein Geist ist aufgewacht");
            bannerZeit = 120, bannerOben = true;
            break;
        case EA::GaFertig:
            jubelnAlle(w);
            for (int k = 0; k < 4; k++) plus(FA::Ring, o, .4f, 5.f + 5 * k, 34 + 10.f * k, GA_BUNT[k]);
            break;
        case EA::GaMutig:
            break;
        default:
            return false;
    }
    return true;
}
