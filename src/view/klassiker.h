// Menüspiele S-2 bis S-4: „Das Staubgeschwader", „Kobolde im Loch", „Mauerball". Regeln in src/sim. Nur für view.cpp
static void balkenOben(float voll, Color c) {  // so weit ist es geschafft
    const float X = 480, Y = 72, B = 320, H = 24;
    DrawRectangleRounded({X - 6, Y - 6, B + 12, H + 12}, 1, 8, {40, 30, 62, 225});
    DrawRectangleRounded({X, Y, B, H}, 1, 8, {92, 76, 122, 255});
    if (voll > .04f) DrawRectangleRounded({X, Y, std::max(H, B * std::min(1.f, voll)), H}, 1, 8, c);
}
static void uhrOben(int rest) {  // die letzten Sekunden
    const bool rot = rest / 15 % 2;
    DrawCircleV({844, 84}, 27, {40, 30, 62, 235});
    viewText(TextFormat("%d", (rest + TAKT - 1) / TAKT), 844, 65, 36, rot ? Color{255, 130, 90, 255} : WHITE, 1);
}
static void jubelnAlle(const Welt& w) {
    for (int i = 0; i < 4; i++)
        if (w.sp[size_t(i)].aktiv) ringsum(FA::Stern, w.sp[size_t(i)].pos, 1.8f, 8, .4f, 30, GOLDGELB, .06f, .07f);
}
// ---------- Das Staubgeschwader ----------
constexpr float GW_HOCH = 1.f;
static float gwKick[4] = {}, gwHeuT[GW_HEUBALLEN] = {};
static void gwKlein(V2 o, float y, float s, float dreh, float schlag, float kipp, Color c, float ts) {
    const V2 e{sinf(dreh), cosf(dreh)}, q{e.z, -e.x};
    for (int k : {1, -1}) stelle(T_GW_FLUEGEL, o + q * (k * .3f * s), y + .03f, k > 0 ? dreh : dreh + PI, s * 1.1f, k * kipp, c, ts).form[3] = schlag;
    stelle(T_GW_KLEIN, o, y, dreh, s, kipp, c, ts);
}
static const Color GW_BUNT[4] = {{255, 255, 255, 255}, {255, 150, 170, 255}, {130, 230, 180, 255}, {255, 206, 110, 255}};
static void gwBild(const Welt& w) {
    if (w.plan.kampf.empty() || w.plan.kampf[0].spiel != SA::Geschwader) return;
    const auto& s = w.geschwader;
    const V2 m = w.plan.kampf[0].f.mitte();
    const float T = w.takt;
    stelle(T_GW_MAUER, m, 0, 0, 1);
    for (float x : {-13.1f, 13.1f}) leuchte(m + V2{x * .93f, 2.4f}, 8, .8f);
    leuchte(m + V2{0, 1}, 9, .55f);
    for (int k = 0; k < 7; k++) {  // Wolken ziehen unten durchs Tal
        const float x = fmodf(k * 9.3f + T * (.004f + .0015f * (k % 3)), 56) - 28;
        stelle(T_AB_WOLKE, m + V2{x, -7.f - (k * 5 % 4) * 4.2f}, -8.5f + (k % 3), 0, 1.5f + .3f * (k % 2), 0, {226, 232, 255, 255}, .75f).form[1] = .5f;
    }
    if (!w.gwLaeuft()) return;
    for (int k = 0; k < GW_HEUBALLEN; k++) {
        const float v = float(s.heu[size_t(k)]) / GW_HEUVOLL;
        if (v <= 0) continue;
        const float zuckt = gwHeuT[k] > 0 ? .1f * sinf(gwHeuT[k] * 1.4f) * gwHeuT[k] / 10 : 0;
        auto& l = stelle(T_GW_HEU, m + w.gwHeu(k) + V2{zuckt, 0}, 0, 0, 1);
        l.form[0] = .55f + .45f * v, l.form[1] = .4f + .6f * v, l.form[2] = .7f + .3f * v;
    }
    for (int i = 0; i < 4; i++) {  // jeder hat seine Armbrust vor sich
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.z == SZ::Blase || s.fertig > 20) continue;
        const float kick = std::max(0.f, 1 - gwKick[i] / 8.f), niest = s.niest[size_t(i)] > 0 ? 1.f : 0.f;
        const V2 o = p.pos + V2{.1f * niest * sinf(T * .9f), -.62f + .2f * kick};
        const float y = .5f + p.y - .25f * niest;
        stelle(T_AB_BOGEN, o, y - .5f, PI, .62f);
        stelle(T_AB_ARME, o + V2{0, -.68f}, y + .1f, PI, .62f, 0, SPF[i], .75f).form[2] = 1.5f - .8f * kick;
        const float laedt = std::clamp(float(s.laedt[size_t(i)] - 6) / (GW_LAEDT - 6), 0.f, 1.f), puls = laedt >= 1 ? 1 + .1f * sinf(T * .4f) : 1;
        if (!niest && s.ruht[size_t(i)] < 8) stelle(T_AB_BOLZEN, o + V2{0, -.45f - .35f * laedt}, y + .2f, PI, (.6f + .9f * laedt) * puls, 0, laedt >= 1 ? GOLDGELB : SPF[i], .3f + .3f * laedt);
        if (!niest && laedt > 0) leuchte(o + V2{0, -1}, 2.2f * laedt * puls, .9f * laedt);
    }
    for (auto& b : s.bolzen) stelle(T_AB_BOLZEN, m + b.o, GW_HOCH, PI - atan2f(b.quer, .3f), b.voll ? 2.3f : 1.15f, 0, s.dreier > 0 || b.voll ? GOLDGELB : SPF[b.wer], .45f);
    int nr = 0;
    for (auto& f : s.flieger) {
        nr++;
        const V2 o = m + f.o;
        const float schlag = .7f * sinf(T * (f.art ? .22f : .34f) + nr * .9f), hopst = .12f * sinf(T * .11f + nr);
        if (f.z == 2) {  // der Staub fliegt weg, darunter ist er froh und flattert davon
            if (f.t > 40) continue;
            const float u = f.t / 40.f, gr = f.art == 2 ? 2.6f : f.art ? 1.7f : 1;
            gwKlein(o + V2{(nr % 2 ? 1.f : -1.f) * u * u * 4, -u * 2.2f}, GW_HOCH + u * 5, gr * (1 - .55f * u), u * 7 * (nr % 2 ? 1 : -1), .9f * sinf(T * .8f), -.6f, {255, 236, 170, 255}, .55f);
            continue;
        }
        if (f.z != 1) continue;
        const float wackelt = f.wirft ? .12f * sinf(T * 1.1f) : 0, trifft = s.t - f.seit < 8 ? .7f : 0;
        const int bunt = s.form == 2 || s.form == 5 ? (f.gruppe > 1 ? 1 : 2) : s.form == 3 ? (f.gruppe > 0 ? 1 : 2) : s.form == 4 ? 1 + int(-f.platz.z / 1.5f) % 2 : (nr / 5) % 3;
        if (!f.art)
            gwKlein(o + V2{wackelt, 0}, GW_HOCH + hopst, 1.05f + (f.wirft ? .12f : 0), 0, schlag, -.75f, GW_BUNT[bunt], bunt ? .3f : 0.f);
        else {
            const float gr = f.art == 2 ? 3.3f : 2.3f;
            flatterlingLage(o + V2{wackelt, 0}, GW_HOCH + hopst, 0, schlag, -.75f, {trifft > 0 ? WHITE : Color{190, 150, 232, 255}, trifft > 0 ? trifft : .38f}, gr);
            if (f.art == 2) stelle(T_KRONE, o + V2{wackelt, -1.15f}, GW_HOCH + .9f + hopst, 0, .8f, -.5f);
        }
    }
    if (s.goldDa) gwKlein(m + V2{s.gold, GW_AB + .4f * sinf(T * .1f)}, GW_HOCH + .3f, 1.35f, s.goldAb * .6f, .8f * sinf(T * .5f), -.6f, GOLDGELB, .8f);
    for (auto& q : s.staub) stelle(T_GW_STAUB, m + q, .85f, T * .02f, 1.15f + .08f * sinf(T * .3f + q.x), 0);
}
static void gwBoden(const Welt& w) {
    if (!w.plan.kampf.empty() && w.plan.kampf[0].spiel == SA::Geschwader) {  // Dunst über dem Tal, davor sieht man die Flieger gut
        const V2 q = w.plan.kampf[0].f.mitte();
        viereck(q + V2{-44, -52}, q + V2{44, -52}, q + V2{44, 22}, q + V2{-44, 22}, -6.5f, {104, 122, 206, 150});
    }
    if (!w.gwLaeuft() || w.wellenPause > 0 || w.geschwader.fertig) return;
    const V2 m = w.feldMitte();
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || p.z == SZ::Blase || w.geschwader.niest[size_t(i)]) continue;
        for (int k = 0; k < 11; k++) {  // dorthin fliegt der Schuss
            const float z = p.pos.z - 2.2f - k * 1.15f - fmodf(w.takt * .03f, 1.f) * 1.15f;
            if (z > m.z + GW_AB) kreis({p.pos.x, z}, GW_HOCH, .1f, mitA(SPF[i], .75f - .055f * k), .1f, 1);
        }
    }
    for (auto& q : w.geschwader.staub)  // hier landet der Staub
        if (q.z > -7) kreis(m + V2{q.x, .7f}, .06f, .75f - .04f * (std::max(0.f, -q.z)), {190, 150, 240, (unsigned char)std::clamp(230 + q.z * 26, 40.f, 230.f)}, .1f, .25f);
}
static void gwKamera(const Welt& w, V2& ziel, float& weit, float& steil) {
    if (w.plan.kampf.empty() || w.plan.kampf[0].spiel != SA::Geschwader) return;
    ziel = w.plan.kampf[0].f.mitte() + V2{0, -6.1f}, weit = 47.5f, steil = 1;
}
static void gwTakt(const Welt& w) {
    if (!w.gwLaeuft()) return;
    const auto& s = w.geschwader;
    for (auto& k : gwKick) k++;
    for (auto& k : gwHeuT) k = std::max(0.f, k - 1);
    for (int i = 0; i < 4; i++)
        if (const int n = s.niest[size_t(i)]; w.sp[size_t(i)].aktiv && n > 0 && n % 5 == 0)
            plus(FA::Staub, w.sp[size_t(i)].pos + V2{zf() - .5f, zf() * .4f - .5f}, 1.2f, .4f, 24, {200, 172, 240, 255}, {(zf() - .5f) * .04f, .03f, -.03f}, zf() * 360);
    if (s.goldDa && w.takt % 3 == 0) plus(FA::Funke, w.feldMitte() + V2{s.gold, GW_AB + zf() - .5f}, GW_HOCH + .4f, .4f, 34, GOLDGELB);
    if (s.dreier > 0 && w.takt % 6 == 0)
        for (auto& p : w.sp)
            if (p.aktiv) plus(FA::Funke, p.pos + V2{zf() - .5f, -.6f}, .8f + zf() * .5f, .3f, 20, GOLDGELB, {0, .02f, 0});
}
static void gwZeichen(const Welt& w) {
    const auto& s = w.geschwader;
    if (!w.gwLaeuft() || w.wellenPause > 0 || s.pause || (bannerZeit > 0 && bannerOben)) return;
    if (!s.fertig) viewText(w.frist() ? TextFormat("Welle %d", s.welle) : TextFormat("Welle %d von 3", s.welle), 150, 18, 26, GOLDGELB, 1);  // kein Balken: Dort oben sind die Flieger
}
static void gwZeile(const Welt& w) {
    const auto& s = w.geschwader;
    const bool niest = std::any_of(s.niest.begin(), s.niest.end(), [](int n) { return n > 0; });
    const bool dick = std::any_of(s.flieger.begin(), s.flieger.end(), [](auto& f) { return f.z == 1 && f.art == 1; });
    viewText(s.fertig           ? "Der Himmel ist wieder klar!"
             : s.goldDa         ? "Da oben! Trefft den Goldenen!"
             : s.dreier > 0     ? "Dreierschuss!"
             : s.nah            ? "Schnell, sie sind gleich an der Mauer!"
             : niest            ? "Hatschi! Weicht dem Staub aus"
             : dick || s.form == 2 ? "A halten und loslassen: Der dicke Schuss fliegt durch!"
                                   : "A: schießen   A halten: dicker Schuss",
             640, 8, 30, WHITE, 1);
}
static bool gwEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    switch (e.art) {
        case EA::GwSchuss:
            gwKick[i] = 0;
            plus(FA::Ring, o + V2{0, -1.5f}, GW_HOCH, e.nach.z > 0 ? 1.7f : .7f, e.nach.z > 0 ? 16.f : 8.f, e.nach.z > 0 ? GOLDGELB : SPF[i]);
            if (e.nach.z > 0) ringsum(FA::Funke, o + V2{0, -1.5f}, GW_HOCH, 8, .5f, 20, GOLDGELB, .1f, .05f), wackel = std::max(wackel, .15f);
            break;
        case EA::GwTrifft:
            ringsum(FA::Staub, o, GW_HOCH, e.nach.x > .5f ? 9 : 6, e.nach.x > .5f ? .9f : .7f, 26, {206, 180, 246, 255}, .08f, .04f);
            ringsum(FA::Funke, o, GW_HOCH + .2f, 4, .4f, 16, WHITE, .1f, .05f);
            break;
        case EA::GwPlatzt:
            for (int k = 0; k < 2; k++) plus(FA::Ring, o, GW_HOCH, 3.f + 2.4f * k, 22 + 8.f * k, k ? WHITE : GOLDGELB);
            ringsum(FA::Stern, o, GW_HOCH + .3f, 14, .5f, 36, GOLDGELB, .16f, .06f);
            ringsum(FA::Staub, o, GW_HOCH, 12, 1.3f, 34, {206, 180, 246, 255}, .14f, .04f);
            sagtEinmal(e.nach.x > .5f ? "Zusammen!" : "Puff!", o, GOLDGELB);
            wackel = std::max(wackel, .4f);
            break;
        case EA::GwHatschi:
            if (e.nach.x > .5f) sagtEinmal("Hatschi!", o, {216, 196, 255, 255});
            ringsum(FA::Staub, o, 1.1f, 7, .7f, 26, {200, 172, 240, 255}, .06f, .04f);
            break;
        case EA::GwHeu:
            gwHeuT[std::clamp(int(e.wert), 0, GW_HEUBALLEN - 1)] = 10;
            ringsum(FA::Staub, o, .7f, 5, .5f, 22, {250, 216, 126, 255}, .05f, .05f);
            break;
        case EA::GwDurch:
            snprintf(banner, 64, "Sie sind an der Mauer!");
            snprintf(banner2, 64, "Diese Welle noch einmal, etwas ruhiger");
            bannerZeit = 130, bannerOben = true;
            break;
        case EA::GwRunde: {
            static const char* const NEU[GW_FORMEN] = {"In geraden Reihen", "Ein Pfeil, vorn die Dicken", "Der Anführer in seinen Ringen", "Zwei Schwärme", "Lauter Schlangen", "Der Anführer mit Leibwache"};
            snprintf(banner, 64, "Welle %d!", int(e.nach.x));
            snprintf(banner2, 64, "%s", NEU[size_t(std::clamp(int(e.wert), 0, GW_FORMEN - 1))]);
            bannerZeit = 80, bannerOben = true;
            break;
        }
        case EA::GwGold:
            ringsum(FA::Stern, o, GW_HOCH + .4f, 14, .5f, 40, GOLDGELB, .12f, .1f), jubelnAlle(w);
            melden("Dreierschuss für alle!", GOLDGELB, 100);
            break;
        case EA::GwFertig:
            jubelnAlle(w);
            for (int k = 0; k < 4; k++) plus(FA::Ring, o + V2{0, -5}, GW_HOCH, 5.f + 4 * k, 34 + 10.f * k, GOLDGELB);
            break;
        case EA::GwNah:
        case EA::GwWirft:
        case EA::GwGoldKommt:
            break;
        default:
            return false;
    }
    return true;
}
// ---------- Kobolde im Loch ----------
static float loBalken = 0;
static void loBild(const Welt& w) {
    if (w.plan.kampf.empty() || w.plan.kampf[0].spiel != SA::Loecher) return;
    const V2 m = w.plan.kampf[0].f.mitte();
    const float T = w.takt;
    stelle(T_LO_KAESE, m, 0, 0, 1);
    if (!w.loLaeuft()) return;
    for (int k = 0; k < LOECHER; k++) {
        const auto& l = w.loecher.loch[size_t(k)];
        if (!l.z) continue;
        const V2 o = w.loOrt(k);
        const float t = float(l.t), gr = l.art == 2 ? 2.05f : 1.6f, unten = l.art == 1 ? -1.6f : -1.95f * gr, oben = l.art == 1 ? -.05f : l.art == 2 ? -.5f : -.1f;
        float y = unten, dreh = .16f * sinf(T * .07f + k), s = gr, kipp = -.18f;
        Color c = WHITE;
        float ts = 0, neigt = .07f * sinf(T * .13f + k), platt = 1;
        if (l.z == 1)  // nur die Spitzen schauen heraus und wackeln
            y = unten + (l.art == 1 ? .42f : .55f * gr) * std::min(1.f, t / 8), neigt = .18f * sinf(T * .8f);
        else if (l.z == 2) {
            const float u = std::min(1.f, t / 9.f), feder = u < 1 ? 1 : 1 + .16f * expf(-(t - 9) * .14f) * cosf((t - 9) * .4f);
            y = unten + (oben - unten) * u, platt = feder;
            if (l.art != 1 && l.dauer - l.t < 26) neigt = .2f * sinf(T * .7f);  // gleich taucht er ab
            if (l.art == 2 && l.leben < 3) neigt = .22f * sinf(T * .3f);
            for (int h : l.hieb)
                if (w.takt - h < 9) ts = .5f, platt = .72f;
        } else if (l.z == 3) {  // hui! Ohne Staub ist er wieder froh und hüpft davon
            const float u = t / 44;
            const V2 weg{(k % 3 - 1) * 1.6f + (k % 2 ? .8f : -.8f), 1.4f};
            koboldLage(T_KOBOLD_FROH, o + weg * (u * 1.8f), dreh + u * 9, 0, 0, gr * (u > .7f ? std::max(.05f, (1 - u) / .3f) : 1)).ort[1] = oben + 9.5f * u * (1 - u) + 1.2f * u;
            continue;
        } else
            y = oben + (unten - oben) * std::min(1.f, t / 9);
        if (l.art == 1) {
            auto& q = stelle(T_LO_HUHN, o, y, dreh, 1.7f, kipp * .6f, c, ts);
            q.form[3] = neigt, q.form[1] = platt;
        } else {
            auto& q = koboldLage(T_KOBOLD, o, dreh, 0, 0, s, l.art == 2 && ts == 0 ? Color{180, 150, 226, 255} : c, l.art == 2 && ts == 0 ? .3f : ts);
            q.ort[1] = y, q.form[3] = neigt, q.form[1] = platt, q.kipp = kipp;
        }
    }
}
static void loBoden(const Welt& w) {
    if (!w.loLaeuft() || w.loecher.fertig || w.wellenPause > 0) return;
    for (int k = 0; k < LOECHER; k++) {
        const auto& l = w.loecher.loch[size_t(k)];
        if (l.z != 2) continue;
        const float rest = 1 - float(l.t) / float(std::max(1, l.dauer));
        if (l.art == 1)
            kreis(w.loOrt(k), .1f, 1.7f, {255, 120, 96, 255}, .12f, 0);
        else  // der Ring wird enger: So lange schaut er noch heraus
            kreis(w.loOrt(k), .1f, 1.45f + .85f * rest, l.art == 2 ? GOLDGELB : WHITE, l.art == 2 ? .16f : .1f, 0);
    }
}
static void loTakt(const Welt& w) {
    if (!w.loLaeuft()) return;
    const auto& s = w.loecher;
    loBalken += (float(s.hat) / float(std::max(1, s.soll)) - loBalken) * .2f;
    for (int k = 0; k < LOECHER; k++)
        if (const auto& l = s.loch[size_t(k)]; l.z == 1 && l.t % 7 == 1) plus(FA::Staub, w.loOrt(k) + V2{zf() - .5f, zf() - .3f}, .2f, .35f, 20, {216, 192, 246, 255}, {0, .04f, 0}, zf() * 360);
}
static void loZeichen(const Welt& w) {
    const auto& s = w.loecher;
    if (!w.loLaeuft() || w.wellenPause > 0 || s.pause || (bannerZeit > 0 && bannerOben)) return;
    balkenOben(s.fertig ? 1 : loBalken, GOLDGELB);
    if (s.fertig) return;
    viewText(rundenText(w, "Runde", 3), 640, 104, 24, GOLDGELB, 1);
    if (const int z = w.loZeit(); z > 0 && z - s.uhr < 15 * TAKT) uhrOben(z - s.uhr);
}
static void loZeile(const Welt& w) {
    const auto& s = w.loecher;
    bool dick = false, huhn = false;
    for (auto& l : s.loch) dick |= l.z == 2 && l.art == 2, huhn |= l.z == 2 && l.art == 1;
    const bool viele = w.spielerzahl() > 1;
    viewText(s.fertig           ? "Alle Kobolde sind wieder blank geputzt!"
             : s.ruhe > 30      ? "Gack! Alle haben sich geduckt"
             : dick             ? viele ? "Ein Dicker! Haut zusammen drauf!" : "Ein Dicker! Hau dreimal drauf!"
             : huhn             ? viele ? "Vorsicht, lasst das Huhn in Ruhe!" : "Vorsicht, lass das Huhn in Ruhe!"
             : viele            ? "Haut die Kobolde, wenn sie herausschauen! A"
                                : "Hau die Kobolde, wenn sie herausschauen! A",
             640, 8, 30, WHITE, 1);
}
static bool loEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    switch (e.art) {
        case EA::LoRaus:
            ringsum(FA::Staub, o, .3f, 6, .45f, 20, {216, 192, 246, 255}, .06f, .05f);
            break;
        case EA::LoTreffer:
            ringsum(FA::Staub, o, 1.f, 9, .9f, 30, {206, 180, 246, 255}, .1f, .05f);
            ringsum(FA::Stern, o, 1.4f, e.nach.x > 1.5f ? 14 : 7, .4f, 28, GOLDGELB, .1f, .08f);
            plus(FA::Ring, o, .3f, e.nach.x > 1.5f ? 3.6f : 2.2f, 18, WHITE);
            wackel = std::max(wackel, e.nach.x > 1.5f ? .4f : .16f);
            if (e.nach.x > 1.5f) sagtEinmal(e.nach.z > .5f ? "Zusammen!" : "Uff!", o, GOLDGELB);
            break;
        case EA::LoHalb:
            ringsum(FA::Staub, o, 1.2f, 6, .7f, 24, {206, 180, 246, 255}, .08f, .05f);
            sagtEinmal(w.spielerzahl() > 1 ? "Noch einer!" : "Noch mal!", o, WHITE);
            break;
        case EA::LoHuhn:
            for (int k = 0; k < 10; k++) plus(FA::Staub, o + V2{zf() - .5f, zf() - .5f}, 1 + zf(), .3f, 50, WHITE, {(zf() - .5f) * .1f, .05f + .04f * zf(), (zf() - .5f) * .1f}, zf() * 360);
            sagtEinmal("Gack gack gack!", o, {255, 206, 170, 255});
            break;
        case EA::LoLeer:
            for (int k = 0; k < 6; k++) plus(FA::Staub, o + V2{zf() - .5f, zf() - .5f}, .3f, .4f, 24, {226, 200, 140, 255}, {(zf() - .5f) * .05f, .02f, (zf() - .5f) * .05f});
            break;
        case EA::LoAetsch:
            sagtEinmal("Ätsch!", o, {216, 196, 255, 255});
            break;
        case EA::LoRunde:
            snprintf(banner, 64, "Runde %d!", w.frist() ? w.rundeNr() : int(e.wert));
            snprintf(banner2, 64, "%s", e.wert < 2.5f ? "Achtung, das Huhn nicht hauen!" : w.spielerzahl() > 1 ? "Die Dicken haut ihr am besten zu zweit" : "Die Dicken brauchen drei Schläge");
            bannerZeit = 110, bannerOben = true;
            break;
        case EA::LoKnapp:
            sagtEinmal("Schnell!", w.feldMitte(), {255, 170, 60, 255});
            break;
        case EA::LoNochmal:
            snprintf(banner, 64, "Die Zeit ist um!");
            snprintf(banner2, 64, "Diese Runde noch einmal, mit mehr Zeit");
            bannerZeit = 110, bannerOben = true;
            break;
        case EA::LoFertig:
            jubelnAlle(w);
            for (int k = 0; k < LOECHER; k++) ringsum(FA::Stern, w.loOrt(k), .6f, 6, .45f, 40, GOLDGELB, .05f, .1f);
            break;
        default:
            return false;
    }
    return true;
}
// ---------- Mauerball ----------
static float mbAuf = 0, mbKick[4] = {};
static void mbBild(const Welt& w) {
    if (w.plan.kampf.empty() || w.plan.kampf[0].spiel != SA::Mauer) return;
    const auto& s = w.mauerball;
    const V2 m = w.plan.kampf[0].f.mitte();
    const float T = w.takt;
    const V2 t = m + V2{0, -8.15f};  // dahinter wartet die Schatztruhe
    stelle(T_GOLD, t, 0, 0, 1.25f);
    stelle(T_GOLDDECKEL, t + V2{0, -.52f * 1.25f}, .63f * 1.25f, 0, 1.25f, -1.75f * mbAuf);
    if (!w.mbLaeuft()) return;
    for (auto& q : s.stein) {
        if (q.leben <= 0) continue;
        const float da = s.uhr < 40 && s.neu > 0 ? 1.f : 1.f, zuckt = q.t < 10 ? .07f * sinf(q.t * 1.6f) * (1 - q.t / 10.f) : 0;
        const bool riss = q.art == 1 && q.leben < 2;
        stelle(q.art == 1 ? T_MB_HART : q.art == 2 ? T_MB_DRIN : T_MB_STEIN, m + q.o + V2{zuckt, zuckt}, 0, 0, da, 0, riss ? Color{214, 176, 255, 255} : WHITE, riss ? .45f : 0).form[1] = riss ? .86f : 1;
    }
    for (auto& k : s.kugel) {
        if (!k.lebt) continue;
        const float faellt = std::max(0.f, k.o.z - MB_UNTEN + .4f);
        stelle(T_MB_KUGEL, m + k.o, MB_R - faellt * .5f, atan2f(k.v.x, k.v.z), 1, k.rollt, GOLDGELB, k.feuer ? .35f : 0);
        if (k.feuer) leuchte(m + k.o, 3, .8f);
    }
}
static float mbLandet(const MbKugel& k, float z) {  // dort kommt sie unten an, mit Abprallen an den Seiten
    const float b = MB_BREIT - MB_R;
    float x = k.o.x + k.v.x * (z - k.o.z) / std::max(.1f, k.v.z);
    for (int q = 0; q < 4 && std::fabs(x) > b; q++) x = std::copysign(2 * b, x) - x;
    return x;
}
static void mbBoden(const Welt& w) {
    if (!w.mbLaeuft()) return;
    const auto& s = w.mauerball;
    const V2 m = w.feldMitte();
    for (int k = 0; k < 14; k++) {  // bis hierher dürfen die Helden
        const float x = -MB_BREIT + .3f + k * 1.24f;
        viereck(m + V2{x, MB_LINIE - .07f}, m + V2{x + .7f, MB_LINIE - .07f}, m + V2{x + .7f, MB_LINIE + .07f}, m + V2{x, MB_LINIE + .07f}, .04f, {255, 226, 150, 130});
    }
    viereck(m + V2{-MB_BREIT, MB_UNTEN + .05f}, m + V2{MB_BREIT, MB_UNTEN + .05f}, m + V2{MB_BREIT, MB_UNTEN + .8f}, m + V2{-MB_BREIT, MB_UNTEN + .8f}, .035f, {40, 26, 60, 190});  // die Rinne
    for (auto& k : s.kugel) {
        if (!k.lebt) continue;
        kreis(m + k.o, .05f, .5f, {30, 20, 46, 120}, .3f, .8f);
        if (k.v.z <= 0 || k.o.z > 4.4f) continue;
        const V2 o = m + V2{mbLandet(k, 5), 5};
        const float nah = std::clamp((k.o.z + 8) / 13, 0.f, 1.f);
        kreis(o, .06f, 1.7f - .95f * nah, mitA(GOLDGELB, .3f + .6f * nah), .12f, .18f * nah);
    }
}
static void mbTakt(const Welt& w) {
    for (auto& k : mbKick) k++;
    if (!w.mbLaeuft()) {
        if (w.takt < 2 && !w.gewonnen) mbAuf = 0;
        return;
    }
    const auto& s = w.mauerball;
    mbAuf += ((s.fertig > 20 ? 1.f : 0.f) - mbAuf) * .08f;
    if (s.fertig > 30 && w.takt % 3 == 0) plus(FA::Funke, w.feldMitte() + V2{zf() * 1.6f - .8f, -7.8f}, 1.2f, .5f, 50, GOLDGELB, {(zf() - .5f) * .1f, .07f, .05f * zf()});
    for (auto& k : s.kugel)
        if (k.lebt && k.feuer && w.takt % 2 == 0) plus(FA::Funke, w.feldMitte() + k.o, .5f, .55f, 18, {255, 200, 90, 255});
}
static void mbZeichen(const Welt& w) {
    const auto& s = w.mauerball;
    if (!w.mbLaeuft() || w.wellenPause > 0 || s.pause || (bannerZeit > 0 && bannerOben)) return;
    balkenOben(1 - float(w.mbSteine()) / float(std::max(1, s.alle)), GOLDGELB);
    if (s.fertig) return;
    viewText(rundenText(w, "Runde", 3), 640, 104, 24, GOLDGELB, 1);
    if (s.vorrat > 20) return;  // auf Leicht gibt es immer neue
    const float B = s.vorrat * 32.f, X = 1238 - B;
    DrawRectangleRounded({X - 14, 60, B + 22, 40}, .5f, 8, {40, 30, 62, 215});
    for (int k = 0; k < s.vorrat; k++) DrawCircleV({X + k * 32 + 12, 80}, 12, {232, 84, 84, 255}), DrawCircleV({X + k * 32 + 9, 76}, 4, {255, 236, 220, 255});
}
static void mbZeile(const Welt& w) {
    const auto& s = w.mauerball;
    const bool viele = w.spielerzahl() > 1;
    int da = 0;
    for (auto& k : s.kugel) da += k.lebt;
    viewText(s.fertig        ? "Die Schatztruhe ist frei!"
             : da > 1        ? TextFormat("%d Kugeln! %s", da, viele ? "Teilt euch auf!" : "Halt sie oben!")
             : !da && !s.pause ? "Gleich kommt eine neue Kugel"
             : viele         ? "Schlagt die Kugel gegen die Mauer! A"
                             : "Schlag die Kugel gegen die Mauer! A",
             640, 8, 30, WHITE, 1);
}
static bool mbEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    static const char* const KETTE[] = {"3 Steine!", "4 Steine!", "5 Steine!", "6 Steine!", "Wahnsinn!"};
    switch (e.art) {
        case EA::MbSchlag:
            plus(FA::Ring, o, .4f, e.nach.x > .5f ? 2.2f : 1.3f, 14, e.nach.x > .5f ? GOLDGELB : WHITE);
            if (e.nach.x > .5f) ringsum(FA::Funke, o, .6f, 8, .45f, 18, {255, 200, 90, 255}, .12f, .05f);
            break;
        case EA::MbPrallt:
            plus(FA::Ring, o, .4f, .9f, 10, WHITE);
            break;
        case EA::MbStein:
            ringsum(FA::Staub, o, .5f, 8, .85f, 28, e.nach.z > 1.5f ? Color{255, 214, 130, 255} : Color{206, 180, 246, 255}, .09f, .06f);
            ringsum(FA::Funke, o, .8f, 4, .4f, 16, WHITE, .1f, .07f);
            if (e.nach.x > 2.5f && !worte.empty())
                for (auto& q : worte) q.zeit = std::max(q.zeit, 60);
            if (e.nach.x > 2.5f) sagtEinmal(KETTE[std::clamp(int(e.nach.x) - 3, 0, 4)], o, GOLDGELB);
            break;
        case EA::MbHart:
            ringsum(FA::Funke, o, .8f, 6, .4f, 14, {214, 220, 240, 255}, .1f, .06f);
            break;
        case EA::MbKugelFrei:
            ringsum(FA::Stern, o, .8f, 10, .45f, 30, GOLDGELB, .1f, .08f);
            sagtEinmal("Noch eine Kugel!", o, GOLDGELB);
            break;
        case EA::MbFaellt:
            ringsum(FA::Staub, o, .2f, 6, .6f, 24, {206, 202, 220, 255}, .05f, .05f);
            sagtEinmal("Hoppla!", o + V2{0, -1}, {255, 206, 170, 255});
            break;
        case EA::MbNeu:
            plus(FA::Ring, o, .3f, 2.f, 20, GOLDGELB);
            break;
        case EA::MbNochmal:
            snprintf(banner, 64, "Alle Kugeln sind weg!");
            snprintf(banner2, 64, "Hier ist eine neue Mauer und mehr Kugeln");
            bannerZeit = 120, bannerOben = true;
            break;
        case EA::MbRunde:
            snprintf(banner, 64, "Runde %d!", w.frist() ? w.rundeNr() : int(e.wert));
            snprintf(banner2, 64, "%s", e.wert < 2.5f ? "Steine mit Eisen brauchen zwei Treffer" : "Die letzte Mauer!");
            bannerZeit = 110, bannerOben = true;
            break;
        case EA::MbFertig:
            jubelnAlle(w), wackel = .5f;
            break;
        default:
            return false;
    }
    return true;
}
