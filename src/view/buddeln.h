// 9-1 „Buddelschacht": von der Seite gesehen. Regeln in src/sim/buddeln.cpp. Nur für view.cpp, vor hoehle.h
static float buBlende = 0;  // 1: alles dunkel
static bool buDrin = false;
static const Color BUFARBE[4] = {{255, 128, 138, 255}, {120, 190, 255, 255}, {142, 230, 150, 255}, {255, 214, 110, 255}}, BUERDE{186, 150, 122, 255};
static bool buInnen(const Welt& w) { return buDrin && w.plan.hoehle && spielPlatz(w, SA::Buddeln) >= 0; }
static bool buKamera(const Welt& w) {  // gerade von vorn, wie in einem Guckkasten
    if (!buInnen(w)) return false;
    const V2 m = w.plan.kampf[size_t(spielPlatz(w, SA::Buddeln))].f.mitte();
    const float s = wackel * .06f * viewWackeln;
    kMitte = m, kWeit = 27;
    kam.up = {0, 1, 0}, kam.target = {m.x + sinf(wackel * 40) * s, 5.15f + cosf(wackel * 33) * s, m.z}, kam.position = {m.x, 6.5f, m.z + 25.6f};
    return true;
}
static float buMass(const Welt& w) { return buInnen(w) ? .7f : 1.f; }
static const char* buPose(const Welt& w, int i) {
    if (!buInnen(w)) return nullptr;
    const auto& b = w.buddel.wer[size_t(i)];
    return w.buddel.fertig ? "Cheer" : b.platt ? "Sit_Floor_Idle" : b.vy < -.5f ? "Jump_Idle" : b.vy > 2 ? "Cheer" : nullptr;
}
static void buBild(const Welt& w) {
    const auto& s = w.buddel;
    const float T = w.takt, schritt = 1 - float(w.takt % 7 + 1) / 7;
    const V2 m = w.plan.kampf[size_t(spielPlatz(w, SA::Buddeln))].f.mitte();
    const int oben = int(std::floor(s.kam)) - 2, viele = int(s.reihen.size());
    auto hoch = [&](float y) { return BU_OBEN - (y - s.kam) * BU_Z; };
    const bool reicht = s.hier >= s.brauch && !s.schluss, stampft = std::any_of(s.wer.begin(), s.wer.end(), [](auto& b) { return b.stampft > 0; });
    for (int y = oben; y < oben + 13; y++) {
        const float h = hoch(float(y) + .5f);
        if (h < -3.2f || h > 13.4f) continue;
        stelle(T_BU_HINTEN, m, h, 0, 1).form[0] = y % 2 ? 1.f : -1.f;
        for (int k = 0; k < 4; k++) {  // Felswand links und rechts
            const float v = k % 2 ? 1.f : -1.f, r = float(((y * 7 + k * 5) % 16 + 16) % 16) * .39f;
            stelle(T_BU_RAND, m + V2{v * (BU_W * BU_Z / 2 + .98f + (k / 2) * 1.75f), -.1f * (k / 2)}, h, 0, 1.02f).form[3] = r;
        }
        if (y < 0 || y >= viele) continue;
        for (int x = 0; x < BU_W; x++) {
            const auto& f = s.reihen[size_t(y)][size_t(x)];
            if (f.art == BU_LUFT) continue;
            const V2 o = m + V2{(float(x) + .5f - float(BU_W) / 2) * BU_Z, 0};
            if (f.art == BU_WAND) {
                stelle(T_BU_RAND, o, h, 0, .98f).form[3] = float((x * 5) % 16) * .39f;
                continue;
            }
            const float ab = f.faellt ? schritt * BU_Z : 0, w2 = f.wackelt && !f.faellt ? 1.f : 0.f;
            const V2 p = o + V2{w2 * .05f * sinf(T * 1.1f + x), 0};
            if (f.art == BU_PLATTE) {
                stelle(T_BU_PLATTE, p, h + (stampft ? .06f * sinf(T * 1.3f + x) : 0), 0, 1, 0, GOLDGELB, reicht ? .16f + .14f * sinf(T * .12f) : 0);
                continue;
            }
            const float roll = w2 * .05f * sinf(T * .9f + y);
            stelle(f.art == BU_STEIN ? T_BU_STEIN : T_BU_1 + f.art - 1, p, h + ab, 0, 1).form[3] = roll;
            for (int r = 0; r < f.kaputt; r++) stelle(T_BU_RISS, p, h + ab, 0, 1).form[3] = roll + r * 1.9f;
            if (f.gem) stelle(T_BU_GEM, p, h + ab, 0, .92f + .06f * sinf(T * .1f + x * 2 + y)).form[3] = roll + .1f * sinf(T * .05f + x);
        }
    }
    if (s.schluss) {  // die Schatzkammer
        const float h = hoch(float(viele) - 1);
        for (int k = 0; k < 7; k++) stelle(T_HL_DRUSE1 + k % 3, m + V2{(float(k) - 3) * 3.1f + .3f * sinf(k * 3.f), -.35f}, h, float(k), 1.1f + .15f * (k % 2));
        for (int k = 0; k < 6; k++) stelle(T_BU_GEM, m + V2{(float(k) - 2.5f) * 3.1f, 0}, h + 2.1f + .25f * sinf(T * .06f + k), 0, 1);
    }
}
static void buAussen(const Welt& w) {  // davor und danach: ein Loch im Boden, daneben ein Haufen bunter Klötze
    const int k = spielPlatz(w, SA::Buddeln);
    if (k < 0 || !imBlick(w.plan.kampf[size_t(k)].f.mitte(), 34)) return;
    const V2 m = w.plan.kampf[size_t(k)].f.mitte();
    for (int q = 0; q < 14; q++) stelle(T_BU_RAND, m + V2{sinf(q * .449f) * 4.6f, cosf(q * .449f) * 2.9f - .6f}, .1f, q * 1.3f, .5f + .08f * (q % 3));
    static constexpr float ORT[5][3] = {{-6.6f, -2.4f, .5f}, {-5.8f, -2.5f, 1.4f}, {-5.2f, -2.2f, .5f}, {6.4f, -2.6f, .5f}, {7.2f, -1.9f, .5f}};
    for (int q = 0; q < 5; q++) stelle(T_BU_1 + q % 4, m + V2{ORT[q][0], ORT[q][1]}, ORT[q][2], q * .7f, .68f);
}
static void buTakt(const Welt& w) {
    const int platz = spielPlatz(w, SA::Buddeln);
    if (platz < 0) return void(buDrin = false);
    const bool soll = w.buLaeuft();
    buBlende = std::clamp(buBlende + (soll != buDrin ? .09f : -.04f), 0.f, 1.f);
    if (soll != buDrin && (buBlende >= 1 || w.takt < 3)) buDrin = soll, kSprung = true;
    if (!buInnen(w)) return;
    dunkel += std::clamp(.08f - dunkel, -.05f, .05f);
    const auto& s = w.buddel;
    if (w.takt % 5 == 0) {  // ein Edelstein im Bild funkelt
        const int y = int(s.kam) + int(zf() * 9), x = int(zf() * (BU_W - .01f));
        if (y >= 0 && y < int(s.reihen.size()) && s.reihen[size_t(y)][size_t(x)].gem) plus(FA::Stern, w.buOrt(float(x) + .3f + .4f * zf()) + V2{0, 1.1f}, w.buHoch(float(y) + .3f + .4f * zf()), .3f, 22, WHITE);
    }
}
static void buZeichen(const Welt& w) {
    const auto& s = w.buddel;
    if (w.wellenPause > 0 || (bannerZeit > 0 && bannerOben) || s.fertig) return;
    const bool reicht = s.hier >= s.brauch;
    DrawRectangleRounded({36, 8, 228, s.schluss ? 44.f : 104.f}, .25f, 8, {40, 30, 62, 200});
    viewText(TextFormat("Abschnitt %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
    if (!s.schluss) {
        viewText(TextFormat("Edelsteine %d von %d", std::min(s.hier, s.brauch), s.brauch), 150, 48, 24, WHITE, 1);
        kuStand(std::clamp(float(s.hier) / float(std::max(1, s.brauch)), 0.f, 1.f), reicht ? MOGRUEN : GOLDGELB, 150, 82, 200);
    }
    if (!s.schluss && !reicht)  // steckt über dem Bild noch einer? Kleine Raute am oberen Rand
        for (int x = 0; x < BU_W; x++)
            for (int y = std::max(0, int(s.kam) - 14); y < int(s.kam) - 1 && y < int(s.reihen.size()); y++)
                if (s.reihen[size_t(y)][size_t(x)].gem) {
                    const Vector2 q = bildOrt({w.buOrt(float(x) + .5f).x, 11, w.feldMitte().z}, kam);
                    const float r = 9 + 2 * sinf(w.takt * .15f + x);
                    DrawPoly({q.x, 116}, 4, r + 3, 0, {40, 30, 62, 230}), DrawPoly({q.x, 116}, 4, r, 0, GOLDGELB);
                    break;
                }
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        const auto& b = s.wer[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || b.platt || s.schluss) continue;
        const int x = int(floorf(b.x)), y = int(floorf(b.y + .02f));
        if (w.buFeld(x, y) != BU_PLATTE || b.vy < 0) continue;
        const Vector2 q = bildOrt({p.pos.x, p.y + 2.1f, p.pos.z}, kam);
        if (reicht && !b.stampft) tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 34, 190.f, 600.f)}, 0, viewArt[i] == 2, w.spielerzahl() > 1 ? "zusammen stampfen!" : "stampfen!", w.takt, false, 1);
    }
}
static bool buZeile(const Welt& w) {
    if (w.spiel.art != SA::Buddeln) return false;
    const auto& s = w.buddel;
    const bool viele = w.spielerzahl() > 1;
    int oben = 0;  // so viele Edelsteine stecken noch
    if (!s.schluss)
        for (auto& r : s.reihen)
            for (auto& f : r) oben += f.gem;
    const bool stampft = std::any_of(s.wer.begin(), s.wer.end(), [](auto& b) { return b.stampft > 0; });
    for (int i = 0; i < MAX_SPIELER; i++) {  // oben aus dem Bild gerutscht: ein Pfeil in seiner Farbe zeigt, wo er steckt
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || s.fertig) continue;
        const Vector2 m = bildOrt({p.pos.x, w.buHoch(s.wer[size_t(i)].y) + .6f, p.pos.z}, kam);
        if (m.y > 60) continue;
        const float y = 66 + 5 * sinf(w.takt * .2f);
        DrawTriangle({m.x, y - 4}, {m.x - 26, y + 34}, {m.x + 26, y + 34}, {40, 30, 62, 255});
        DrawTriangle({m.x, y + 4}, {m.x - 18, y + 30}, {m.x + 18, y + 30}, SPF[i]);
        viewText(HN[int(p.held)], m.x, y + 38, 26, SPF[i], 1);
    }
    viewText(s.fertig                  ? "Unten angekommen!"
             : w.wellenPause > 0       ? "Buddelschacht"
             : s.schluss               ? "Hinein in die Schatzkammer!"
             : s.hier >= s.brauch      ? (viele ? (stampft ? "Jetzt noch einer!" : "Genug! Stampft zu zweit auf die Platte!") : "Genug! Stampf auf die Platte!")
             : w.spiel.runde == 1      ? (viele ? "Grabt euch zu den Edelsteinen!" : "Grab dich zu den Edelsteinen!")
             : w.spiel.runde == 2      ? "Gleiche Farben verschwinden zusammen!"
             : w.rundeNr() < w.teile() ? "Weiter hinunter!"
                                       : "Letzter Abschnitt!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool buEreignis(const Welt& w, const Ereignis& e) {
    if (e.art < EA::BuRunde || e.art > EA::BuFertig) return false;
    const V2 o = e.pos + V2{0, 1.0f};  // vor den Klötzen
    const float y = e.nach.x;
    const int i = std::clamp(int(e.wert), 0, 3);
    switch (e.art) {
        case EA::BuRunde:
            if (e.wert > 1.5f) melden(e.wert < 2.5f ? "Tiefer! Der nächste Abschnitt!" : "Der letzte Abschnitt!", GOLDGELB, 100);
            break;
        case EA::BuLuft: plus(FA::Staub, o + V2{e.nach.z == 0 ? -.6f : e.nach.z == 1 ? .6f : 0.f, 0}, e.nach.x + .7f, .3f, 12, WHITE, {(zf() - .5f) * .04f, .02f, 0}); break;
        case EA::BuGraebt: plus(FA::Staub, o, y + .6f, .45f, 16, BUERDE, {(zf() - .5f) * .05f, .03f, 0}); break;
        case EA::BuWeg: {
            const Color c = e.wert >= 1 && e.wert <= 4 ? BUFARBE[int(e.wert) - 1] : BUERDE;
            const int n = e.nach.z > 8 ? 2 : e.nach.z > 4 ? 3 : 5;  // viele auf einmal: je Klotz weniger Krümel
            for (int k = 0; k < n; k++) plus(FA::Funke, o + V2{(zf() - .5f) * 1.2f, 0}, y + (zf() - .5f) * 1.2f, .42f, 26, c, {(zf() - .5f) * .12f, .05f + .05f * zf(), 0});
            plus(FA::Staub, o, y, .8f, 20, c);
            if (e.nach.z >= 6) wackel = std::max(wackel, .08f);
            break;
        }
        case EA::BuFund:
            for (int k = 0; k < 7; k++) plus(FA::Stern, o, y, .4f, 34, k % 2 ? GOLDGELB : WHITE, {sinf(k * .9f) * .08f, .04f + cosf(k * .9f) * .07f, 0});
            break;
        case EA::BuKlonk: plus(FA::Funke, o, y, .6f, 10, WHITE); break;
        case EA::BuWackelt: plus(FA::Staub, o, y, .4f, 24, BUERDE, {0, -.03f, 0}); break;
        case EA::BuRums:
            for (int k = -1; k < 2; k++) plus(FA::Staub, o + V2{k * .7f, 0}, y + .1f, .5f, 22, BUERDE, {k * .03f, .02f, 0});
            wackel = std::max(wackel, e.wert > 3 ? .12f : .05f);
            break;
        case EA::BuPlatt:
            for (int k = 0; k < 6; k++) plus(FA::Stern, o, y + .7f, .36f, 40, GOLDGELB, {sinf(k * 1.05f) * .06f, .05f, 0});
            sagtEinmal("Bonk!", {o.x, y + 1.6f}, SPF[i]), wackel = std::max(wackel, .14f);
            break;
        case EA::BuStampft:
            for (int k = -1; k < 2; k += 2) plus(FA::Staub, o + V2{k * .4f, 0}, y + .1f, .5f, 18, BUERDE, {k * .05f, .02f, 0});
            wackel = std::max(wackel, .06f);
            break;
        case EA::BuBricht:
            for (int k = 0; k < BU_W; k++) {
                const V2 q = o + V2{(float(k) + .5f - BU_W / 2.f) * BU_Z, 0};
                plus(FA::Staub, q, y - .7f, 1.f, 30, {232, 186, 122, 255}, {(zf() - .5f) * .06f, .04f * zf(), 0}, zf() * 360), plus(FA::Funke, q, y - .7f, .5f, 34, GOLDGELB, {(zf() - .5f) * .1f, .08f, 0});
            }
            melden("Krach! Hinunter!", GOLDGELB, 90), wackel = std::max(wackel, .4f);
            break;
        case EA::BuHolt: plus(FA::Stern, o, y + .8f, .8f, 24, SPF[i]), sagtEinmal("Hier bin ich!", {o.x, y + 1.6f}, SPF[i]); break;
        case EA::BuFertig:
            for (int k = -3; k < 4; k++) plus(FA::Stern, o + V2{k * 2.6f, 0}, 3 + zf() * 4, .7f, 60, k % 2 ? GOLDGELB : WHITE, {0, .04f, 0});
            melden("Die Schatzkammer!", GOLDGELB, 130);
            break;
        default: break;
    }
    return true;
}
