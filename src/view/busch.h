// Wanderndes Gebüsch: Busch mit Füßen, Eulen, Nachtwächter, Leckereien. Wird nur von view.cpp eingebunden.
static const Color EULENLICHT{255, 226, 130, 255};
static const char* const TIERLAUT[HELDEN] = {"Muh!", "Quak!", "Miau!", "Mäh!", "Wuff!"};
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
static void eulenBild(const Welt& w, V2 o, bool wach, float dreht, bool weit, int nr, float hin) {  // hin: in diese Richtung schaut sie, links wie rechts gleich weit
    const float T = w.takt, atmet = 1 + .025f * sinf(T * .05f + nr);
    stelle(T_STUMPF, o, 0, nr * 1.7f, 1.25f);
    auto& k = stelle(T_EULE, o, 1.22f, 0, 1.25f * (1 + .06f * weit));
    k.form[1] = atmet;
    const float y = 1.22f + 1.25f * atmet * 1.08f;
    if (!wach) {  // döst
        stelle(T_EULE_KOPF, o, y - .05f, .12f * sinf(T * .02f + nr), 1.25f, .12f + .06f * sinf(T * .03f + nr));
        return;
    }
    const float dreh = (hin < 0 ? -PI : PI) * (1 - dreht) + hin * dreht + .25f * sinf(T * .03f) * (1 - dreht);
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
    for (int k = 0; k < 2 * w.plan.kampf[size_t(platz)].teile(); k++) {
        const V2 o = eulenOrt(f, k);
        if (!imBlick(o, 32)) continue;
        const bool wach = an && k == b.wo && w.spiel.runde > 0 && !b.fertig;
        eulenBild(w, o, wach, wach ? (b.erwischt ? 1.f : buschDreht(b)) : 0,
                  wach && (b.erwischt || b.eule == EU::Schaut), k, atan2f(b.pos.x - o.x, b.pos.z - o.z));
    }
    static std::array<Ding, 12> schelle;  // dieselben Glocken wie vorher im Wald
    for (size_t k = 0; an && k < std::min(b.glocken.size(), schelle.size()); k++) {
        auto& g = b.glocken[k];
        schelle[k].art = DA::Glocke, schelle[k].pos = b.glocke(g, w.takt), schelle[k].loch = b.glocke(g, w.takt + 1), schelle[k].pendelt = g.laeuft(), schelle[k].nr = g.ruht;
        if (imBlick(schelle[k].pos, 30)) glockenBild(w, schelle[k]);
    }
    if (!an) {  // er liegt bereit, danach bleibt er am anderen Ende stehen
        const float x = w.kampfZahl > platz ? f.b.x - 5 : f.a.x + BUSCH_AB;
        stelle(T_GEBUESCH, {x, f.mitte().z}, -.12f, .4f, 1.15f);
        return;
    }
    const int n = w.spielerzahl();
    const float gross = (1.02f + .07f * n) * (1 + std::min(.3f, .02f * float(b.satt))), da = buschWuchs(w), lauf = std::min(1.f, laenge(b.v) / 2.5f);
    const float ruettelt = b.erwischt > 0 && b.erwischt < 112 ? sinf(b.erwischt * .8f) : 0;
    const int raus = b.fertig - BUSCH_HATSCHI;  // danach ist das Laub weg
    const float kitzelt = b.fertig && raus < 0 ? float(b.fertig) / BUSCH_HATSCHI : 0;
    const float hoch = .42f * da - .12f * (1 - da) + .07f * lauf * fabsf(sinf(b.weg * 4.2f)) + .12f * kitzelt;
    if (raus < 0) {
        const float bebt = ruettelt + .5f * kitzelt * sinf(T * 1.1f);
        auto& l = stelle(T_GEBUESCH, b.pos, hoch, .4f + .05f * sinf(b.weg * 2.1f) + .16f * bebt, gross * (1 + .12f * kitzelt));
        l.form[1] = 1 + .05f * sinf(b.weg * 8.4f) * lauf + .14f * kitzelt;
        l.form[3] = .05f * lauf * sinf(b.weg * 4.2f) + .14f * bebt;
    }
    leuchte(b.pos, 5, .3f);
    if (da > .5f && raus < 0)  // für jeden ein Augenpaar
        for (int i = 0, nr = 0; i < 4; i++) {
            if (!w.sp[i].aktiv) continue;
            const float q = (nr++ - (n - 1) * .5f) * .78f * gross;
            const bool zu = (w.takt + i * 47) % 190 < 7 || kitzelt > .3f;
            const V2 o{b.pos.x + q, b.pos.z + (1.33f - .1f * q * q) * gross};
            auto& a = stelle(T_AUGENPAAR, o, hoch + (1.02f + .1f * (i % 2)) * gross + .04f * ruettelt,
                             .5f * w.sp[i].blick.x, 1.25f, -.25f);
            if (zu) a.form[1] = .18f;
            if (b.ruft[i] > 0) a.form[1] = 1.3f, a.ort[1] += .1f * sinf(float(b.ruft[i]) / 45 * PI);
        }
    static const int LECKER[4] = {T_KEKS, T_APFEL, T_KUCHEN, T_JU_TORTE};
    static const float GR[4] = {1.25f, 1.7f, 1.05f, 1.75f};
    for (auto& q : b.happen)
        if (!q.weg && imBlick(q.pos, 28)) stelle(LECKER[q.art], q.pos, (q.art == HP_TORTE ? .5f : .3f) + .1f * sinf(T * .07f + q.pos.x), T * .02f + q.pos.x, GR[q.art]);
    int nr = 0;
    for (auto& q : b.waechter) {  // Nachtwächter mit Laterne
        nr++;
        if (!imBlick(q.pos, 30)) continue;
        auto& k = koboldLage(T_KOBOLD, q.pos, -.7f + .4f * nr, 0, 0, 1.15f);  // im Sitzen eingeschlafen, der Kopf sinkt immer wieder weg
        k.kipp = .3f + .12f * sinf(T * .035f + nr) + (q.murmelt > 0 ? .06f * sinf(T * .3f) : 0), k.ort[1] -= .22f, k.form[1] = 1 + .045f * sinf(T * .05f + nr);
        stelle(T_LATERNE_AN, q.pos + V2{.9f, .3f}, .02f, .4f, .5f, 0, {255, 240, 190, 255}, .3f);
        leuchte(q.pos + V2{.9f, .3f}, 5, .55f);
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
    for (auto& g : b.glocken) {  // wie im Wald: Hier klingelt es
        const V2 m = b.glocke(g, w.takt);
        if (!imBlick(m, 28)) continue;
        kreis(m, .05f, 1.f + (g.ruht ? 0 : .05f * sinf(w.takt * .09f + g.a.x)), g.ruht ? Color{190, 200, 220, 110} : Color{255, 206, 80, 255}, .1f, g.ruht ? .08f : .24f);
        if (g.laeuft())
            for (V2 e : {g.a, g.b}) kreis(e, .045f, .34f, {255, 206, 80, 130}, .08f, .1f);
    }
    if (w.spiel.eile > .3f && laenge(b.v) > 3 && w.takt % 5 == 0) ringsum(FA::Staub, b.pos - norm(b.v) * 1.2f, .5f, 3, .4f, 24, {150, 206, 112, 255}, .05f, .05f);  // es raschelt
    for (auto& q : b.happen)
        if (!q.weg && imBlick(q.pos, 28)) kreis(q.pos, .05f, q.art == HP_TORTE ? 1.1f : .75f, GOLDGELB, .1f, .3f);
}
static void buschZeichen(const Welt& w) {
    if (!buschLaeuft(w) || w.wellenPause > 0 || w.busch.erwischt) return;
    auto& b = w.busch;
    const Vector2 m = bildOrt({b.pos.x, 3.3f, b.pos.z}, kam);
    const float y = std::clamp(m.y - 40, 120.f, 480.f), T = float(w.takt);
    if (b.fertig) {
        if (b.fertig < BUSCH_HATSCHI) viewText(b.fertig < 28 ? "Ha ..." : "Haaa ... haaa ...", m.x, y, 40 + b.fertig * .3f, WHITE, 1);
        return;
    }
    for (auto& q : b.waechter) {  // Chrrr …
        const float u = fmodf(T * .012f + q.pos.x, 1.f);
        const Vector2 z = bildOrt({q.pos.x, 1.7f + .8f * u, q.pos.z}, kam);
        if (imBlick(q.pos, 16)) viewText(q.murmelt > 0 ? "Mmm ... Torte ..." : "z Z z", z.x + 22 * u, z.y - 20, q.murmelt > 0 ? 28.f : 24 + 8 * u, mitA({200, 220, 255, 255}, q.murmelt > 0 ? 1 : 1 - u), 1);
    }
    const bool schaut = b.eule == EU::Schaut, still = laenge(b.v) < BUSCH_STILL;
    if (schaut && still) {  // ein Schild wächst aus dem Busch
        const float auf = std::min(1.f, b.t / 8.f), h = 46 * auf;
        DrawRectangleRounded({m.x - 7, y + 20, 14, 70}, .4f, 4, {92, 62, 44, 255});
        DrawRectangleRounded({m.x - 132, y - h / 2 + 4, 264, h + 8}, .3f, 8, {92, 62, 44, 255});
        DrawRectangleRounded({m.x - 126, y - h / 2 + 8, 252, h}, .3f, 8, {168, 116, 70, 255});
        if (auf >= 1) viewText("Nur ein Busch", m.x, y - 12, 34, WHITE, 1);
    } else if (schaut)
        viewText("Stillhalten!", m.x, y + 3 * sinf(T * .4f), 46, {255, 130, 110, 255}, 1);
    else if (b.eule == EU::Ansage) {  // der Balken läuft ab: noch so viel Zeit
        const float rest = 1 - std::min(1.f, float(b.t) / float(std::max(1, b.dauer)));
        viewText("Gleich schaut sie her!", m.x, y - 14, 38, {255, 226, 120, 255}, 1);
        DrawRectangleRounded({m.x - 104, y + 28, 208, 18}, 1, 8, {40, 30, 62, 235});
        DrawRectangleRounded({m.x - 100, y + 32, 200 * rest, 10}, 1, 8, rest > .4f ? Color{255, 226, 120, 255} : Color{255, 130, 110, 255});
    }
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const float x = std::clamp(m.x + (float(i) - 1.5f) * 130, 90.f, 1190.f), u = std::min(m.y + 215, 550.f);
        if (b.ruft[size_t(i)] > 0)
            viewText(TIERLAUT[int(w.sp[size_t(i)].held)], x, u - 30 - (45 - float(b.ruft[size_t(i)])) * .6f, 40, SPF[i], 1);
    }
}
static void buschZeile(const Welt& w) {
    auto& b = w.busch;
    viewText(b.fertig               ? (b.patzer ? "Geschafft!" : "Unbemerkt hindurch!")
             : b.erwischt           ? "Erwischt!"
             : w.spiel.runde == 0   ? "Das wandernde Gebüsch"
             : b.eule == EU::Schaut ? "Pssst! Stillhalten!"
                                    : "Holt euch die Leckereien zurück!",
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
            if (e.wert > 1 && w.busch.eule == EU::Weg)  // während die Eule schaut, zählt nur eines: stillhalten
                melden(
                    int(e.wert) < w.teile() ? "Der Nachtwächter schläft! Holt euch seine Torte" : "Gleich sind wir durch! Ganz leise ...",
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
        case EA::BuschNascht: {
            static const char* const MAMPF[4] = {"Knusper!", "Schmatz!", "Mampf!", "Meine Torte!"};
            ringsum(FA::Stern, o, .8f, int(e.wert) >= HP_TORTE ? 10 : 5, .4f, 26, GOLDGELB, .07f, .08f);
            sagt(MAMPF[std::clamp(int(e.wert), 0, 3)], o + V2{0, 1.8f}, GOLDGELB);  // unter dem Busch, darüber steht die Warnung
            return true;
        }
        case EA::WaechterStutzt:
            return true;
        case EA::BuschRuft:
            ringsum(FA::Staub, o, 1.4f, 5, .4f, 22, {150, 206, 112, 255}, .06f, .07f);
            return true;
        case EA::EuleGlaubt:
            ringsum(FA::Stern, o, 2.6f, 10, .45f, 34, GELB, .08f, .08f);
            sagt("Ach, nur ein Tier!", o + V2{0, -1.2f}, GELB);
            return true;
        case EA::BuschNiest:
            wackel = std::max(wackel, .9f);
            plus(FA::Ring, o, .4f, 7, 30, WHITE), ringsum(FA::Staub, o, 1.2f, 26, .9f, 60, {136, 200, 104, 255}, .22f, .12f);
            ringsum(FA::Stern, o, 1.4f, 14, .5f, 50, WHITE, .16f, .14f);
            sagt("HATSCHIII!", o, WHITE);
            return true;
        case EA::BuschErwischt:
            wackel = std::max(wackel, .8f);
            plus(FA::Ring, o, .1f, 5, 26, {255, 130, 110, 255});
            ringsum(FA::Staub, o, 1.4f, 14, .5f, 60, {136, 200, 104, 255}, .1f, .1f);
            sagt("Da bewegt sich was!", o + V2{0, -1.4f}, {255, 150, 120, 255});
            return true;
        case EA::BuschFertig:
            melden(TextFormat("Geschafft! %d Leckereien zurückgeholt", w.busch.satt),
                   GELB, 170);
            return true;
        default:
            return false;
    }
}
