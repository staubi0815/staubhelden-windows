// Wanderndes Gebüsch: Busch mit Füßen, Eulen, Nachtwächter. Wird nur von view.cpp eingebunden.
static const Color EULENLICHT{255, 226, 130, 255};
static bool buschLaeuft(const Welt& w) { return w.spiel.art == SA::Busch && !w.gewonnen && w.kampf >= 0; }
static int buschPlatz(const Welt& w) {
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].spiel == SA::Busch) return int(k);
    return -1;
}
static float buschWuchs(const Welt& w) {  // so weit steckt schon jemand darunter
    return w.spiel.t > 0 || w.wellenPause <= 0 ? 1 : std::clamp((70 - w.wellenPause) / 24.f, 0.f, 1.f);
}
// Die Eule sitzt auf einem Baumstumpf. dreht: 0 schaut weg, 1 schaut her
static void eulenBild(const Welt& w, V2 o, bool wach, float dreht, bool weit, int nr) {
    const float T = w.takt, atmet = 1 + .025f * sinf(T * .05f + nr);
    stelle(T_STUMPF, o, 0, nr * 1.7f, 1.25f);
    auto& k = stelle(T_EULE, o, 1.22f, 0, 1.25f * (1 + .06f * weit));
    k.form[1] = atmet;
    const float y = 1.22f + 1.25f * atmet * 1.08f;
    if (!wach) {  // döst
        stelle(T_EULE_KOPF, o, y - .05f, .12f * sinf(T * .02f + nr), 1.25f, .12f + .06f * sinf(T * .03f + nr));
        return;
    }
    const float dreh = PI * (1 - dreht) + .25f * sinf(T * .03f) * (1 - dreht);
    stelle(dreht > .25f ? T_EULE_KOPF_AUF : T_EULE_KOPF, o, y, dreh, 1.25f * (1 + .1f * weit), weit ? .16f : 0,
           EULENLICHT, weit ? .12f + .08f * sinf(T * .3f) : 0);
    if (dreht > .4f) leuchte(o + V2{0, 1}, 5, .5f * dreht);
}
static float buschDreht(const Busch& b) {
    if (b.eule == EU::Schaut) return b.t > b.dauer - 14 ? (b.dauer - b.t) / 14.f : 1;
    if (b.eule == EU::Weg) return 0;
    const float f = std::min(1.f, float(b.t) / b.dauer);
    return b.finte ? .62f * sinf(std::min(1.f, f / .6f) * PI) : f * f * (3 - 2 * f);
}
static void buschBild(const Welt& w) {
    const int platz = buschPlatz(w);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[platz].f;
    if (!imBlick(f.mitte(), 80)) return;
    const float T = w.takt;
    auto& b = w.busch;
    const bool an = buschLaeuft(w);
    for (int k = 0; k < BUSCH_EULEN; k++) {
        const V2 o = eulenOrt(f, k);
        if (!imBlick(o, 32)) continue;
        const bool wach = an && k == b.wo && w.spiel.runde > 0 && !b.fertig;
        eulenBild(w, o, wach, wach ? (b.erwischt ? 1.f : buschDreht(b)) : 0,
                  wach && (b.erwischt || b.eule == EU::Schaut), k);
    }
    if (!an) {  // er liegt bereit, danach bleibt er am anderen Ende stehen
        const float x = w.kampfZahl > platz ? f.b.x - 5 : f.a.x + BUSCH_AB;
        stelle(T_GEBUESCH, {x, f.mitte().z}, -.12f, .4f, 1.15f);
        return;
    }
    const int n = w.spielerzahl();
    const float gross = 1.02f + .07f * n, da = buschWuchs(w), lauf = std::min(1.f, laenge(b.v) / 2.5f);
    const float ruettelt = b.erwischt > 0 && b.erwischt < 112 ? sinf(b.erwischt * .8f) : 0;
    const float hin = b.fertig ? std::min(1.f, b.fertig / 20.f) : 0;
    const float hoch = (.42f * da) * (1 - hin) - .12f * std::max(1 - da, hin) + .07f * lauf * fabsf(sinf(b.weg * 4.2f));
    auto& l = stelle(T_GEBUESCH, b.pos, hoch, .4f + .05f * sinf(b.weg * 2.1f) + .16f * ruettelt, gross);
    l.form[1] = 1 + .05f * sinf(b.weg * 8.4f) * lauf + .1f * hin * sinf(b.fertig * .5f) * (1 - b.fertig / 100.f);
    l.form[3] = .05f * lauf * sinf(b.weg * 4.2f) + .14f * ruettelt;
    leuchte(b.pos, 5, .3f);
    if (da > .5f && !b.fertig)  // für jeden ein Augenpaar
        for (int i = 0, nr = 0; i < 4; i++) {
            if (!w.sp[i].aktiv) continue;
            const float q = (nr++ - (n - 1) * .5f) * .78f * gross;
            const bool zu = (w.takt + i * 47) % 190 < 7 || b.nies[i] > 0;
            const V2 o{b.pos.x + q, b.pos.z + (1.33f - .1f * q * q) * gross};
            auto& a = stelle(T_AUGENPAAR, o, hoch + (1.02f + .1f * (i % 2)) * gross + .04f * ruettelt,
                             .5f * w.sp[i].blick.x, 1.25f, -.25f);
            if (zu) a.form[1] = .18f;
            if (b.nies[i] > 0) a.ort[0] += .05f * sinf(T * 1.3f);
        }
    for (auto& q : b.zweige)
        if (imBlick(q.pos, 26)) {
            if (!q.weg) {
                stelle(T_ZWEIG, q.pos, .02f, q.pos.x * 1.7f, 1.2f);
            } else
                for (float s : {-.5f, .5f}) stelle(T_ZWEIG, q.pos + V2{s, s * .4f}, .02f, q.pos.x + s * 3, .5f);
        }
    int nr = 0;
    for (auto& q : b.waechter) {  // Nachtwächter mit Laterne
        nr++;
        if (!imBlick(q.pos, 30)) continue;
        const V2 r = q.stutzt > 0 ? norm(b.pos - q.pos) : norm(q.nach - q.pos);
        const float dreh = atan2f(r.x, r.z);
        auto& k = koboldLage(T_KOBOLD, q.pos, dreh, T * .16f + nr, q.stutzt > 0 ? 0 : .7f, 1.15f);
        if (q.stutzt > 0) k.kipp = .3f + .1f * sinf(T * .3f);
        if (q.gaehnt > 90) k.kipp = -.22f;
        const V2 vorn = q.pos + r * .62f + V2{-r.z, r.x} * .42f;
        stelle(T_LATERNE_AN, vorn, .5f + .06f * sinf(T * .16f + nr), dreh, .42f, .12f * sinf(T * .16f + nr),
               {255, 240, 190, 255}, .3f);
        leuchte(q.pos + r * .6f, 5, q.gaehnt > 0 ? .3f : .7f);
    }
    if (b.erwischt > 0)  // drei Kobolde kommen angerannt und rütteln
        for (int k = 0; k < 3; k++) {
            const float a = k * 2.1f + .5f, u = b.erwischt < 26    ? 1 - b.erwischt / 26.f
                                                : b.erwischt > 104 ? (b.erwischt - 104) / 26.f
                                                                   : 0;
            const V2 o = b.pos + V2{sinf(a), cosf(a) * .8f} * (2.1f * gross + 7 * u);
            const V2 r = (b.pos - o) * (b.erwischt > 104 ? -1.f : 1.f);
            auto& q = koboldLage(T_KOBOLD, o, atan2f(r.x, r.z), T * .5f + k, u > 0 ? 1 : .8f);
            if (u <= 0) q.kipp = .3f + .25f * ruettelt;
        }
}
static void buschBoden(const Welt& w) {
    if (!buschLaeuft(w) || w.wellenPause > 0 || w.busch.fertig) return;
    auto& b = w.busch;
    const Color ROT{255, 96, 86, 255};
    const V2 o = eulenOrt(w.plan.kampf[w.kampf].f, b.wo);
    const bool still = laenge(b.v) < BUSCH_STILL;
    if (b.eule != EU::Weg && !b.erwischt) {  // der Blick fällt wie ein Lichtkegel auf den Busch
        const float an = buschDreht(b);
        const Color c = b.eule == EU::Schaut ? still ? EULENLICHT : ROT : EULENLICHT;
        for (int k = 1; k <= 7; k++)
            kreis(o + (b.pos - o) * (k / 7.f), .04f + .002f * k, (.5f + .36f * k) * an, mitA(c, .35f * an), .01f, .28f);
        kreis(b.pos, .07f, 3.f, mitA(c, an), .16f, .1f);
    }
    for (auto& q : b.waechter) {
        const bool nah = q.gaehnt == 0 && laenge(q.pos - b.pos) < WAECHTER_WEIT;
        const Color c = q.gaehnt > 0 ? Color{170, 190, 220, 120} : nah && !still ? ROT : EULENLICHT;
        kreis(q.pos, .05f, WAECHTER_WEIT, c, .1f, q.gaehnt > 0 ? .06f : .2f);
    }
}
static void buschZeichen(const Welt& w) {
    if (!buschLaeuft(w) || w.wellenPause > 0 || w.busch.fertig || w.busch.erwischt) return;
    auto& b = w.busch;
    const Vector2 m = bildOrt({b.pos.x, 3.3f, b.pos.z}, kam);
    const float y = std::clamp(m.y - 40, 120.f, 480.f);
    bool nah = false;
    for (auto& q : b.waechter) nah |= q.gaehnt == 0 && laenge(q.pos - b.pos) < WAECHTER_WEIT + .4f;
    if (b.eule == EU::Schaut || nah)
        viewText("Stillhalten!", m.x, y + 3 * sinf(w.takt * .4f), 46, {255, 130, 110, 255}, 1);
    else if (b.eule == EU::Ansage)
        viewText("Pssst!", m.x, y, 40 + 6 * sinf(w.takt * .35f), {255, 226, 120, 255}, 1);
    static const int ZEIT[STUFEN] = {190, 140, 105, 75};
    for (int i = 0; i < 4; i++) {
        if (!w.sp[i].aktiv || b.nies[i] <= 0) continue;
        const float x = m.x + (i - 1.5f) * 130;
        if (viewArt[i]) {
            const Vector2 o{std::clamp(x, 90.f, 1190.f), std::min(m.y + 210, 540.f)};
            DrawRing(o, 45, 52, 0, 360, 40, SPF[i]);  // wer ist gemeint?
            tastenRing(o, b.nies[i] / float(ZEIT[int(w.stufe)]), viewArt[i] == 2, "Nase zuhalten!", w.takt * 2, false,
                       true);
        } else
            viewText("Ha ... haa ...", m.x, m.y + 150, 28, WHITE, 1);
    }
}
static void buschZeile(const Welt& w) {
    auto& b = w.busch;
    viewText(b.fertig               ? (b.patzer ? "Geschafft!" : "Unbemerkt hindurch!")
             : b.erwischt           ? "Huch, ein Busch?"
             : w.spiel.runde == 0   ? "Das wandernde Gebüsch"
             : b.eule == EU::Schaut ? "Die Eule schaut her!"
                                    : "Schleicht zusammen nach rechts",
             640, 8, 30, WHITE, 1);
    for (int k = 0; k < b.voll; k++) {  // so viele Blätter hat der Busch noch
        const float x = 1000 + k * 26.f, y = 84;
        DrawEllipse(int(x), int(y), 12, 9, {40, 30, 62, 230});
        DrawEllipse(int(x), int(y), 9, 6, k < b.blaetter ? Color{136, 214, 112, 255} : Color{92, 76, 122, 255});
    }
}
static bool buschEreignis(const Welt& w, const Ereignis& e) {
    if (w.kampf < 0 || w.plan.kampf[w.kampf].spiel != SA::Busch) return false;
    const V2 o = e.pos;
    const Color GELB{255, 226, 120, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::SpielRunde:
            if (e.wert > 1)
                melden(
                    e.wert < 3 ? "Achtung, trockene Äste und Nachtwächter!" : "Gleich sind wir durch! Ganz leise ...",
                    GELB, 220);
            return true;
        case EA::EuleDreht:
            plus(FA::Ring, o, 2.6f, 2.f, 26, GELB);
            sagt("Hu?", o + V2{0, -1.2f}, GELB);
            return true;
        case EA::EuleFinte:
            sagt("Hihi, reingelegt!", o + V2{0, -1.2f}, WHITE);
            return true;
        case EA::EuleSchaut:
            plus(FA::Ring, o, 2.6f, 4.f, 22, GELB);
            return true;
        case EA::EuleWeg:
            sagt("Hm. Nichts.", o + V2{0, -1.2f}, {200, 220, 255, 255});
            return true;
        case EA::ZweigKnackt:
            ringsum(FA::Staub, o, .2f, 7, .4f, 20, {196, 160, 124, 255}, .08f, .06f);
            sagt("KNACK!", o, {255, 190, 130, 255});
            return true;
        case EA::WaechterStutzt:
            sagt("Nur ein Busch ...", o + V2{0, 1.6f}, {200, 220, 255, 255});
            return true;
        case EA::NaseKitzelt:
            sagt("Ha ...", o, WHITE);
            return true;
        case EA::NaseZu:
            ringsum(FA::Stern, o, 1.6f, 4, .3f, 24, WHITE, .06f, .08f);
            sagt("Mmpf!", o, {190, 255, 200, 255});
            return true;
        case EA::NaseNiest:
            ringsum(FA::Staub, o, 1.f, 12, .7f, 30, {150, 206, 112, 255}, .15f, .06f);
            wackel = std::max(wackel, .4f);
            sagt("HATSCHI!", o, WHITE);
            return true;
        case EA::BuschErwischt:
            wackel = std::max(wackel, .8f);
            plus(FA::Ring, o, .1f, 5, 26, {255, 130, 110, 255});
            ringsum(FA::Staub, o, 1.4f, 14, .5f, 60, {136, 200, 104, 255}, .1f, .1f);
            sagt("Da bewegt sich was!", o + V2{0, -1.4f}, {255, 150, 120, 255});
            return true;
        case EA::BuschFertig:
            ringsum(FA::Stern, o, 1, 18, .5f, 50, WHITE, .14f, .14f);
            ringsum(FA::Staub, o, 1, 12, .5f, 40, {136, 200, 104, 255}, .14f, .1f);
            melden(e.wert < 1 ? "Leise wie die Mäuschen! Niemand hat euch bemerkt" : "Geschafft! Raus aus dem Busch",
                   GELB, 170);
            return true;
        default:
            return false;
    }
}
