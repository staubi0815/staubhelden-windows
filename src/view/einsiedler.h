// 5-5 Der Einsiedler: Sandburg und der Krebs mit seinen drei Häusern. Regeln in src/sim/burg.cpp und einsiedler.cpp. Nur für view.cpp
static const Color SANDGELB{244, 214, 150, 255}, MEERBLAU{120, 206, 236, 255}, GISCHT{236, 252, 255, 255}, TEE{206, 122, 54, 255};
static V2 esDort(V2 o, float dreh, float x, float z) { return o + V2{x * cosf(dreh) + z * sinf(dreh), z * cosf(dreh) - x * sinf(dreh)}; }
static void esKind(V2 o, float y, float dreh, float T, bool froh, float gr = 1) {
    stelle(T_ES_KIND, o, y + (froh ? .22f * fabsf(sinf(T * .13f + o.x * 3)) : .03f * fabsf(sinf(T * .07f + o.x * 3))), dreh, 1.25f * gr).form[3] = .07f * sinf(T * (froh ? .13f : .05f) + o.x);
}

// ---------- Sandburg ----------
static int wlTat[4][4] = {};  // wie oft geschaufelt, gebaut, geklopft, gestemmt. Danach verschwinden die Tasten
static bool wlStemmt(const Welt& w, int i) { return w.wlLaeuft() && w.burg.flut && w.burg.flut <= WL_DA && w.burg.haelt[size_t(i)]; }
static void sandburgBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Sandburg);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, 40)) return;
    const auto& s = w.burg;
    const bool an = w.wlLaeuft(), danach = !an && w.kampfZahl > platz, fertig = danach || (an && s.fertig);
    const float T = w.takt;
    for (int k = 0; k < 3; k++) {
        float zuckt = 0;
        for (int i = 0; an && i < 4; i++)
            if (w.sp[size_t(i)].aktiv && s.ruht[size_t(i)] && w.wlSandBei(w.sp[size_t(i)].pos) == k) zuckt = float(s.ruht[size_t(i)]) / 9;
        auto& l = stelle(T_WL_HAUFEN, m + WL_SAND[k], 0, float(k) * 2.1f + .4f, 1.12f);
        l.form[1] = 1 - .12f * zuckt, l.form[0] = l.form[2] = 1 + .06f * zuckt;
    }
    stelle(T_ES_NEST, m + WL_NEST, 0, .3f, 1);
    for (int k = 0; k < 6; k++) {
        const auto& q = s.kind[size_t(k)];
        const float a = float(k) * 6.283f / 6;
        if (!an) esKind(m + WL_NEST + V2{sinf(a) * 1.05f, cosf(a) * .8f}, .05f, a * .3f, T + float(k) * 9, fertig);
        else if (q.z == 0) esKind(m + q.o, .05f, .5f * sinf(a), T + float(k) * 9, fertig || q.t < 60);
        else if (q.z == 1) esKind(m + q.o, .02f, float(q.t) * .02f * (q.t < 60) + sinf(T * .1f + a), T * 2, false);
        else tiefeTraegt(w, q.wer, T_ES_KIND, 1.2f, q.t, true);
    }
    for (int i = 0; an && i < 4; i++)
        if (s.eimer[size_t(i)] && w.sp[size_t(i)].aktiv) tiefeTraegt(w, i, T_WL_EIMER, 1.3f, 20, false);
    for (int k = 0; k < WL_ZAHL; k++) {
        const V2 o = m + V2{(float(k) - float(WL_ZAHL - 1) * .5f) * WL_JE, WL_Z};
        const auto& q = s.wall[size_t(k)];
        const int h = fertig ? WL_HOCH : an ? q.h : 0;
        if (!h) {
            stelle(T_WL_REST, o, 0, 0, 1);
            continue;
        }
        const float neu = an ? T - float(q.neu) : 99, hops = neu < 20 ? 1 + .22f * expf(-neu * .2f) * cosf(neu * .6f) : 1, bebt = an && s.flut > WL_DA - 40 && s.flut <= WL_DA && q.kraft ? .02f * sinf(T * 1.4f) : 0;
        auto& l = stelle(T_WL_1 + std::min(h, 3) - 1, o + V2{0, bebt}, 0, 0, 1);
        l.form[1] = hops, l.form[0] = std::min(1.02f, 2 - hops);
        if (q.fest || fertig) stelle(T_WL_BAND, o, 0, 0, 1);
    }
    if (!an || s.fertig || s.pause) return;
    // Das Meer davor zeigt, wo es stark kommt: je höher die Walze, desto kräftiger
    for (int k = 0; k < WL_ZAHL; k++) {
        const auto& q = s.wall[size_t(k)];
        if (!q.kraft || s.flut > WL_DA + 12) continue;
        const float bald = 1 - float(s.frist) / float(std::max(1, s.zeit)), u = s.flut ? std::min(1.f, float(s.flut) / float(WL_DA)) : 0;
        const float hoch = .16f + .15f * float(q.kraft), z = WL_Z - 4.6f + .5f * bald + 3.3f * u * u, y = -.42f + hoch * (.55f + .3f * bald + .5f * u) + .75f * u * u;
        for (int n = -1; n <= 1; n++) {
            const float x = (float(k) - 3) * WL_JE + float(n) * 1.13f;
            auto& l = stelle(T_SCHAUMWALZE, m + V2{x, z + .1f * sinf(T * .07f + x) + .16f * fabsf(float(n))}, y + .05f * sinf(T * .09f + x * 1.3f), 0, .62f + .1f * float(q.kraft), .1f * sinf(T * .1f + x));
            l.form[1] = (.7f + .3f * float(q.kraft)) * (1 + 1.1f * u), l.form[2] = 1 + .6f * u;
        }
    }
}
static void sandburgBoden(const Welt& w) {
    if (!w.wlLaeuft()) return;
    const auto& s = w.burg;
    const V2 m = w.feldMitte();
    const float T = w.takt, puls = .5f + .5f * sinf(T * .15f);
    if (s.fertig || s.pause) return;
    for (int k = 0; k < WL_ZAHL; k++) {
        const auto& q = s.wall[size_t(k)];
        const V2 o = w.wlOrt(k);
        if (q.bricht && s.flut >= WL_DA) {  // hier strömt es herein
            const float u = float(s.flut - WL_DA) / 70, l = 7 * (1 - (1 - u) * (1 - u));
            viereck(o + V2{-1.7f, -.6f}, o + V2{1.7f, -.6f}, o + V2{2.4f, l}, o + V2{-2.4f, l}, .04f, mitA(MEERBLAU, .6f * (1 - u)));
            viereck(o + V2{-2.4f, l - .3f}, o + V2{2.4f, l - .3f}, o + V2{2.4f, l + .1f}, o + V2{-2.4f, l + .1f}, .045f, mitA(GISCHT, .9f * (1 - u)));
        }
        if (q.kraft && !q.bricht && s.flut <= WL_DA && (s.flut || s.frist < 5 * TAKT)) {  // wo man stemmen muss
            const bool haelt = q.kraft <= w.wlHalt(k);
            const Color c = haelt ? Color{150, 240, 170, 255} : Color{255, 140, 110, 255};
            viereck(o + V2{-1.5f, .75f}, o + V2{1.5f, .75f}, o + V2{1.5f, 1.95f}, o + V2{-1.5f, 1.95f}, .05f, mitA(c, haelt ? .22f : .28f + .3f * puls));
        }
    }
    for (int i = 0; i < 4; i++)
        if (s.kindVon(i) >= 0 && w.sp[size_t(i)].aktiv) kreis(m + WL_NEST, .06f, 2.1f, SPF[i], .12f, .1f);
}
static void sandburgKamera(const Welt& w, V2& ziel, float& weit) {
    if (w.wlLaeuft()) ziel = w.feldMitte() + V2{0, .5f}, weit = 38;
}
static bool sandburgEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto spritzt = [&](V2 p, int n, float gr) {
        for (int k = 0; k < n; k++) plus(FA::Funke, p + V2{zf() * 3 - 1.5f, zf() * .6f - .3f}, .5f, gr * (.5f + .7f * zf()), 30 + 14 * zf(), k % 3 ? Color{190, 236, 255, 255} : WHITE, {zf() * .08f - .04f, .1f + .1f * zf(), zf() * .06f - .01f});
    };
    const bool viele = w.spielerzahl() > 1;
    switch (e.art) {
        case EA::WlKommt: melden(e.wert < .5f ? "Kleine Wellen zeigen, wo es stark kommt" : "Gleich noch eine Welle! Flickt den Wall", MEERBLAU, 120); return true;
        case EA::WlSchaufelt: wlTat[0][0]++, ringsum(FA::Staub, o, .6f, 5, .45f, 20, SANDGELB, .06f, .07f); return true;
        case EA::WlVoll: plus(FA::Ring, o, 1.4f, .8f, 14, WHITE); return true;
        case EA::WlBaut: wlTat[i][1]++, ringsum(FA::Staub, o, .3f, 10, .6f, 26, SANDGELB, .08f, .03f), ringsum(FA::Stern, o, 1.2f, 5, .3f, 24, WHITE, .05f, .06f); return true;
        case EA::WlReicht: sagtEinmal("Hoch genug!", o, SANDGELB); return true;
        case EA::WlKlopft: ringsum(FA::Staub, o + V2{0, .7f}, .5f, 4, .35f, 16, SANDGELB, .04f, .03f); return true;
        case EA::WlFest: wlTat[i][2]++, sagtEinmal("Fest!", o, WHITE), ringsum(FA::Stern, o, .8f, 7, .35f, 28, GOLDGELB, .06f, .07f); return true;
        case EA::WlGleich: melden(viele ? "Gleich kommt sie! Alle hinter den Wall" : "Gleich kommt sie! Stell dich hinter den Wall", {255, 214, 120, 255}, 110); return true;
        case EA::WlRollt:
            if (std::none_of(w.burg.wall.begin(), w.burg.wall.end(), [](auto& q) { return q.kraft > q.h + q.fest; })) return melden("Der Wall ist hoch genug!", {190, 240, 170, 255}, 100), true;
            melden(viele ? "Stemmt euch dagegen, wo es rot leuchtet!" : "Stemm dich dagegen, wo es rot leuchtet!", {255, 170, 130, 255}, 100); return true;
        case EA::WlHaelt:
            spritzt(o + V2{0, -.6f}, 9, .6f), plus(FA::Ring, o + V2{0, -.6f}, .3f, 2, 18, GISCHT);
            if (e.nach.x > .5f) sagtEinmal("Gestemmt!", o, GOLDGELB), ringsum(FA::Stern, o, 1.2f, 7, .4f, 30, GOLDGELB, .07f, .08f);
            return true;
        case EA::WlBricht: wackel = std::max(wackel, .4f), spritzt(o, 16, .8f), ringsum(FA::Staub, o, .4f, 14, .9f, 32, SANDGELB, .11f, .05f), sagtEinmal("Durchgebrochen!", o, {255, 170, 140, 255}); return true;
        case EA::WlPurzelt: sagtEinmal("Platsch!", o, MEERBLAU); return true;
        case EA::WlSpuelt: melden(viele ? "Krebskinder treiben davon! Tragt sie heim" : "Ein Krebskind treibt davon! Trag es heim", {255, 190, 170, 255}, 120); return true;
        case EA::WlDa: wackel = std::max(wackel, .3f); if (e.wert < .5f) melden("Der Wall hält!", GOLDGELB, 90); return true;
        case EA::WlNimmt: plus(FA::Ring, o, .8f, .9f, 14, {255, 190, 180, 255}); return true;
        case EA::WlDaheim: ringsum(FA::Stern, o, .8f, 9, .4f, 34, GOLDGELB, .06f, .09f), sagtEinmal("Daheim!", o, {255, 200, 190, 255}); return true;
        case EA::WlNochmal: melden("Das Meer war stärker. Noch einmal, etwas ruhiger", MEERBLAU, 140); return true;
        case EA::WlGeschafft: melden(e.wert < 2 ? "Geschafft! Die nächste Flut wird größer" : "Geschafft! Jetzt kommt die größte", GOLDGELB, 120); return true;
        case EA::WlFertig:
            for (int k = 0; k < 7; k++) ringsum(FA::Stern, w.wlOrt(k), 1.8f, 8, .45f, 50, GOLDGELB, .08f, .11f);
            return true;
        default: return false;
    }
}
static bool sandburgZeile(const Welt& w) {
    if (w.spiel.art != SA::Sandburg) return false;
    const auto& s = w.burg;
    const bool viele = w.spielerzahl() > 1, fort = std::any_of(s.kind.begin(), s.kind.end(), [](auto& q) { return q.z == 1; });
    viewText(s.fertig            ? "Die Burg steht! Alle Krebskinder sind trocken"
             : w.wellenPause > 0 ? "Sandburg"
             : s.pause           ? "Das Meer holt Luft"
             : s.flut            ? viele ? "Haltet A und stemmt euch gegen den Wall!" : "Halte A und stemm dich gegen den Wall!"
             : fort              ? viele ? "Holt die Krebskinder zurück ins Nest!" : "Hol die Krebskinder zurück ins Nest!"
                                 : viele ? "Schaufelt Sand und baut den Wall, wo das Meer stark kommt!" : "Schaufel Sand und bau den Wall, wo das Meer stark kommt!",
             640, 8, 30, WHITE, 1);
    return true;
}
static void sandburgZeichen(const Welt& w) {
    if (!w.wlLaeuft() || w.wellenPause > 0 || w.wahlZeit) return;
    if (!w.kampfZahl && w.spiel.runde == 1 && w.burg.uhr < 2) memset(wlTat, 0, sizeof wlTat);
    const auto& s = w.burg;
    if (s.fertig || s.pause) return;
    if (!(bannerZeit > 0 && bannerOben)) {
        viewText(TextFormat("Flut %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
        kuStand(s.flut ? 1 : 1 - float(s.frist) / float(std::max(1, s.zeit)), s.frist < 5 * TAKT ? Color{255, 130, 96, 255} : MEERBLAU, 150, 54, 190);
    }
    // Über jedem bedrohten Stück: so viele Tropfen kommen, so viele hält es schon ab
    for (int k = 0; k < WL_ZAHL; k++) {
        const auto& q = s.wall[size_t(k)];
        if (!q.kraft || s.flut > WL_DA) continue;
        const Vector2 b = bildOrt({w.wlOrt(k).x, 2.9f, w.wlOrt(k).z}, kam);
        const int halt = w.wlHalt(k);
        const float ab = b.x - 13 * float(q.kraft - 1), y = std::max(150.f, b.y);
        DrawRectangleRounded({ab - 17, y - 17, 26 * float(q.kraft - 1) + 34, 34}, 1, 8, {40, 30, 62, 170});
        for (int n = 0; n < q.kraft; n++) {
            const float x = ab + 26 * float(n);
            const Color c = n < halt ? Color{140, 236, 160, 255} : Color{92, 196, 250, 255};
            DrawCircleV({x, y + 3}, 9, c), DrawTriangle({x, y - 13}, {x - 7.5f, y - 1}, {x + 7.5f, y - 1}, c);
            if (n < halt) DrawLineEx({x - 4, y + 3}, {x - 1, y + 7}, 3, {40, 90, 60, 255}), DrawLineEx({x - 1, y + 7}, {x + 5, y - 2}, 3, {40, 90, 60, 255});
        }
    }
    auto hilfe = [&](V2 o, float hoch, const char* text, int i) {
        const Vector2 q = bildOrt({o.x, hoch, o.z}, kam);
        tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 26, 190.f, 600.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, 1);
    };
    for (int i = 0; i < 4; i++) {  // über jeder Figur: so viel Sand hat sie schon. Drei Schippen sind ein voller Eimer
        const size_t n = size_t(i);
        const auto& p = w.sp[n];
        if (!p.aktiv || p.z == SZ::Blase) continue;
        const Vector2 q = bildOrt({p.pos.x, 2.45f, p.pos.z}, kam);
        const int voll = s.eimer[n] ? 3 : s.schaufel[n];
        if (voll) {
            DrawRectangleRounded({q.x - 40, q.y - 15, 80, 30}, 1, 8, {40, 30, 62, 200});
            DrawRectangleRounded({q.x - 40, q.y + 11, 80, 4}, 1, 4, SPF[i]);
            for (int k = 0; k < 3; k++) {
                const Vector2 o{q.x - 22 + 22 * float(k), q.y - 1};
                DrawCircleV(o, 9, k < voll ? SANDGELB : Color{96, 82, 112, 255});
                if (s.eimer[n]) DrawCircleLines(int(o.x), int(o.y), 10.5f, WHITE);
            }
        }
        if (wlStemmt(w, i)) {  // man sieht, dass er gerade hält: ein Ring pulsiert um ihn
            const Vector2 m = bildOrt({p.pos.x, 1.f, p.pos.z}, kam);
            const float u = fmodf(float(w.takt) / 26.f, 1.f);
            DrawRing(m, 34 + 22 * u, 39 + 22 * u, 0, 360, 32, mitA(SPF[i], 1 - u));
        }
    }
    for (int i = 0; i < 4; i++) {
        const size_t n = size_t(i);
        const auto& p = w.sp[n];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase) continue;
        const int stueck = w.wlWallBei(p.pos);
        if (s.kindVon(i) >= 0) {
            hinPfeil(w.feldMitte() + WL_NEST, 1.6f, GOLDGELB, float(w.takt));
        } else if (s.flut) {
            if (stueck >= 0 && s.flut <= WL_DA) {  // hier wird gehalten: der A-Knopf bleibt stehen, solange die Welle kommt
                const Vector2 q = bildOrt({p.pos.x, 3.1f, p.pos.z}, kam);
                tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 26, 190.f, 600.f)}, s.haelt[n] ? 1.f : 0.f, viewArt[i] == 2, s.haelt[n] ? "hält!" : "halten!", int(w.takt), true, 1);
            }
        } else if (s.eimer[n]) {
            if (stueck >= 0 && s.wall[size_t(stueck)].h < WL_HOCH && wlTat[i][1] < 3) hilfe(p.pos, 3.f, "bauen!", i);
            if (stueck < 0 && wlTat[i][1] < 3)
                for (int k = 0; k < WL_ZAHL; k++)
                    if (s.wall[size_t(k)].kraft > w.wlHalt(k)) hinPfeil(w.wlOrt(k), 1.4f, GOLDGELB, float(w.takt));
        } else if (w.wlSandBei(p.pos) >= 0) {
            if (wlTat[i][1] < 3) hilfe(p.pos, 2.7f, "schaufeln!", i);
        } else if (stueck >= 0 && s.wall[size_t(stueck)].h && !s.wall[size_t(stueck)].fest) {
            if (wlTat[i][2] < 3) hilfe(p.pos, 2.7f, "festklopfen!", i);
        } else if (wlTat[i][1] < 2)
            for (V2 q : WL_SAND) hinPfeil(w.feldMitte() + q, 1.7f, GOLDGELB, float(w.takt));
    }
}

// ---------- Der Einsiedler ----------
static float esDreh = 0, esGang = 0, esSchnapp = 0, esKnall = 0, esKracht = 0, esNeuHaus = 0, esTaucht = 0;
static int esSeite = 1, esTipp = 0;
static V2 esOrt;
struct EsWeg {  // ein Schloss oder eine Planke segelt davon
    V2 p;
    float t = 99, seite = 0;
    V2 r{};
};
static EsWeg esWeg;
static bool esDa(const Welt& w) { return bossDa(w) && w.boss.art == BA::Einsiedler; }
struct EsHaltung {
    float y = 0, kipp = 0, roll = 0, hoch = 1, ts = 0, gang = 0, deckel = -.32f;
    float arm[2] = {}, hebt[2] = {}, offen[2] = {.2f, .2f}, vor[2] = {};  // links, rechts: zur Seite, hoch, Zange, gestreckt
    bool zu = false, boese = false, blinzelt = false;
    Color ton = WHITE;
    float uhr = 0;
    int risse = 0;                        // so oft hat es am Haus schon gekracht
    std::array<bool, 2> schloss{true, true};
    std::array<SigTon, 2> schlossTon{};
};
static void esHaus(int haus, V2 o, float dreh, const EsHaltung& h) {
    auto setz = [&](int was, V2 p, float y, float kipp) {
        auto& l = stelle(was, p, y, dreh, 1, kipp, h.ton, h.ts * .7f);
        l.form[1] = h.hoch, l.form[3] = h.roll;
    };
    if (haus < 0) return setz(T_ES_SCHWANZ, o, h.y, h.kipp);
    if (haus == 3) return setz(T_ES_BURG, o, h.y, h.kipp);
    setz(haus == 0 ? T_ES_KANNE : haus == 1 ? T_ES_TRUHE : T_ES_SCHIFF, o, h.y, h.kipp);
    if (haus == 1) {  // der Deckel hängt hinten am Scharnier
        const float cy = cosf(h.kipp), sy = sinf(h.kipp);
        setz(T_ES_DECKEL, esDort(o, dreh, 0, -1.76f * cy + 1.42f * sy), h.y + (1.42f * cy + 1.76f * sy) * h.hoch, h.kipp + h.deckel);
        const float k = h.kipp + h.deckel, ck = cosf(k), sk = sinf(k);
        for (int n = 0; n < 2; n++)  // zwei Schlösser vorn am Deckel
            if (h.schloss[size_t(n)]) {
                const bool gelb = h.schlossTon[size_t(n)].s > 0;
                const float y = -.42f, z = 2.32f, zappelt = gelb ? .3f * sigWackel(h.uhr) : 0;
                auto& l = stelle(T_ES_SCHLOSS, esDort(o, dreh, n ? .72f : -.72f, -1.76f * cy + 1.42f * sy + z * ck + y * sk), h.y + (1.42f * cy + 1.76f * sy + y * ck - z * sk) * h.hoch, dreh, gelb ? 1.45f + .1f * sigAtem(h.uhr) : 1.1f, h.kipp, h.ton, h.ts * .4f);
                l.form[3] = h.roll + zappelt;
                sigAn(l, h.schlossTon[size_t(n)]);
            }
    }
    for (int k = 0; k < std::min(h.risse, 2) && haus != 1; k++) setz((haus ? T_ES_LOCH_1 : T_ES_RISSE_1) + k, o, h.y, h.kipp);
}
// haus -1: nackt, 3: seine Burg aus Sand
static void esKoerper(int haus, V2 o, float dreh, const EsHaltung& h) {
    esHaus(haus, o, dreh, h);
    if (h.zu) return;
    auto setz = [&](int was, float y, float quer = 0) {
        auto& l = stelle(was, o, y, dreh + quer, 1, h.kipp, h.ton, h.ts);
        l.form[1] = h.hoch, l.form[3] = h.roll;
    };
    setz(T_ES_KREBS, h.y + .03f * sinf(h.gang * 2));
    if (h.boese) setz(T_ES_BRAUEN, h.y + .03f * sinf(h.gang * 2));
    if (h.blinzelt) setz(T_ES_LIDER, h.y + .03f * sinf(h.gang * 2));
    for (int k = 0; k < 2; k++) setz(T_ES_BEINE_0 + k, h.y + .13f * std::max(0.f, sinf(h.gang + float(k) * PI)), .16f * cosf(h.gang + float(k) * PI) * (h.gang != 0));
    for (int k = 0; k < 2; k++) {
        const float s = k ? 1.f : -1.f, w = dreh + s * (.12f + h.arm[k]), kipp = h.kipp - h.hebt[k], cy = cosf(h.kipp), sy = sinf(h.kipp);
        const V2 a = esDort(o, dreh, s * 1.02f, (.62f + h.vor[k]) * cy + .72f * sy);
        const float ya = h.y + (.72f * cy - .62f * sy) * h.hoch + s * -.9f * sinf(h.roll);
        stelle(T_ES_SCHERE, a, ya, w, 1.08f, kipp, h.ton, h.ts);
        const float ck = cosf(kipp), sk = sinf(kipp);  // Gelenk der Zange auf der Schere: .85 nach vorn, .3 hoch
        stelle(T_ES_ZANGE, esDort(a, w, 0, (.85f * ck + .3f * sk) * 1.08f), ya + (.3f * ck - .85f * sk) * 1.08f, w, 1.08f, kipp - h.offen[k], h.ton, h.ts);
    }
}
static bool esDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    const bool froh = tut == "jubelt";
    if (wer == "krebskind") return esKind(p, 0, dreh, zeit * 60, froh), true;
    if (wer == "topfhaus") return esHaus(0, p + V2{0, .45f}, dreh, EsHaltung{}), true;
    if (wer == "akkordeon") {
        auto& l = stelle(T_ES_AKKORDEON, p, .25f + .08f * sinf(zeit * 2), dreh + .3f * sinf(zeit * .8f), 1.15f);
        l.form[0] = 1.05f + .16f * sinf(zeit * 3), l.form[3] = .07f * sinf(zeit * 1.5f);
        return true;
    }
    if (wer == "moorkrake") {  // winkt aus dem Meer
        weich(T_KRAKE_FREI, p, .1f + .1f * sinf(zeit * 2), 0, .95f, 1 + .05f * sinf(zeit * 4), .05f * sinf(zeit * 2), WHITE, 0);
        for (float v : {-1.f, 1.f}) krakeArm({p.x + v * 2, -.4f, p.z + 1}, {p.x + v * 4.4f, 3 + .8f * sinf(zeit * 5 + v), p.z + 1.4f}, 1.6f, .85f, .5f, zeit * 60, true);
        return true;
    }
    if (wer != "einsiedler" && wer != "einsiedlerburg") return false;
    EsHaltung h;
    h.blinzelt = fmodf(zeit, 3.1f) < .13f, h.hoch = 1 + .02f * sinf(zeit * 2.4f);
    for (int k = 0; k < 2; k++) {
        h.offen[k] = froh ? .3f + .3f * sinf(zeit * 7 + float(k)) : .06f;
        h.hebt[k] = froh ? .75f + .2f * sinf(zeit * 5 + float(k) * 2) : -.2f, h.arm[k] = froh ? .3f : -.55f;
    }
    if (froh) h.y = .2f * fabsf(sinf(zeit * 4)), h.roll = .04f * sinf(zeit * 4);
    if (wer == "einsiedler") h.ton = {255, 120, 120, 255}, h.ts = .12f + .08f * sinf(zeit * 1.7f);  // er schämt sich
    esKoerper(wer == "einsiedler" ? -1 : 3, p, dreh, h);
    return true;
}
static void esBild(const Welt& w) {
    const float T = w.takt;
    int platz = -1;
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].boss == BA::Einsiedler) platz = int(k);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    if (!imBlick(f.mitte(), 44)) return;
    const V2 hf = f.halb();
    auto ort = [&](int k) { return f.mitte() + V2{(k == 1 ? -1.f : 1.f) * (hf.x - 4), 1.2f - hf.z}; };
    const bool da = esDa(w);
    const auto& b = w.boss;
    const auto& s = w.krebs;
    // Leere Häuser, die noch auf ihn warten
    const int wohnt = da ? s.haus : w.kampfZahl > platz ? 3 : 0;
    for (int k = wohnt + 1; k < 3; k++) {
        if (da && b.z == BZ::Wandel && b.phase == k && b.t > 98) continue;
        EsHaltung h;
        h.hoch = 1 + .012f * sinf(T * .04f + float(k)), h.ton = MOTTENLILA, h.ts = .16f, h.deckel = -.12f + .05f * sinf(T * .05f);
        esHaus(k, ort(k), 0, h);
    }
    // Der Moorkrake schaut im Meer zu
    const V2 kr{f.mitte().x + 4.5f, f.a.z - 3.6f};
    const bool jubelt = da && b.z == BZ::Befreit;
    if (da || w.kampfZahl > platz) {
        const float soll = jubelt || w.kampfZahl > platz ? .3f : s.arm ? .1f : -.7f;
        esTaucht += (soll - esTaucht) * .06f;
        weich(T_KRAKE_FREI, kr, esTaucht + .07f * sinf(T * .045f), 0, .95f, 1 + (jubelt ? .08f * sinf(T * .2f) : .02f * sinf(T * .05f)), .05f * sinf(T * .05f), WHITE, 0);
        if (jubelt || w.kampfZahl > platz)
            for (float v : {-1.f, 1.f}) krakeArm({kr.x + v * 2, -.4f, kr.z + 1}, {kr.x + v * 4.2f, 2.8f + .8f * sinf(T * .12f + v), kr.z + 1.4f}, 1.6f, .85f, .5f, T, true);
    } else
        esTaucht = -2.6f;
    if (!da) {
        if (w.kampfZahl > platz) return;
        EsHaltung h;  // döst in seiner Kanne
        h.ton = MOTTENLILA, h.ts = .3f, h.blinzelt = true, h.hoch = 1 + .025f * sinf(T * .035f), h.y = 0;
        for (int k = 0; k < 2; k++) h.hebt[k] = -.12f, h.arm[k] = -.35f, h.offen[k] = .03f;
        esDreh = 0, esKoerper(0, f.mitte() + V2{0, -hf.z * .3f}, 0, h);
        return;
    }
    if (esWeg.t < 46) {
        const float u = esWeg.t / 46;
        const V2 r = esWeg.seite != 0 ? V2{esWeg.seite * 2.6f, 1.6f} : esWeg.r * 4.f;
        if (esWeg.seite != 0) stelle(T_ES_SCHLOSS, esWeg.p + r * u, 1 + 7 * u * (1 - u) - .8f * u, 5 * u, 1.3f, 6 * u, SIG_GELB, .3f);
        else
            for (int k = 0; k < 3; k++) stelle(T_LR_BALKEN, esWeg.p + r * u + V2{float(k - 1) * 1.1f * u, .3f * float(k)}, 1.2f + 8 * u * (1 - u) - u, float(k) + 4 * u, .5f, 7 * u + float(k));
    }
    const auto& g = w.ge[size_t(b.teil[0])];
    const float t = float(b.t);
    if (b.z != BZ::Befreit) esOrt = g.pos;
    V2 o = esOrt;
    int haus = b.z == BZ::Befreit ? -1 : s.haus;
    EsHaltung h;
    h.risse = s.risse, h.uhr = T;
    for (size_t k = 0; k < 2; k++) h.schloss[k] = s.schloss[k] > 0, h.schlossTon[k] = zielTon(w, w.esSchlossOrt(int(k)));
    h.ton = MOTTENLILA, h.ts = .16f, h.boese = true, h.gang = esGang, h.blinzelt = w.takt % 170 < 8;
    h.hoch = 1 + .02f * sinf(T * .07f);
    for (int k = 0; k < 2; k++) h.hebt[k] = .22f + .08f * sinf(T * .09f + float(k) * 2), h.offen[k] = .2f + .16f * sinf(T * .13f + float(k)), h.arm[k] = .1f;
    if (s.gerumst) h.hoch -= .2f * float(s.gerumst) / 24 * fabsf(cosf(float(s.gerumst) * .4f)), h.roll = .08f * sinf(float(s.gerumst) * .8f);
    if (w.panzerDa()) h.ton = sigPanzerTon(zielPrallt).c, h.ts = sigPanzerTon(zielPrallt).s, h.roll += .06f * zielPrallt * sinf(zielPrallt * 18);
    if (b.z == BZ::Auftritt) {  // Augen auf, Scheren hoch
        const float f2 = std::clamp((t - 24) / 26, 0.f, 1.f);
        h.blinzelt = t < 24, h.y = .7f * sinf(std::clamp((t - 24) / 20, 0.f, 1.f) * PI);
        for (int k = 0; k < 2; k++) h.hebt[k] = -.12f + 1.1f * f2, h.arm[k] = -.35f + .8f * f2, h.offen[k] = .5f * f2 * (.6f + .4f * sinf(T * .5f + float(k)));
    }
    if (b.z == BZ::Angriff) {
        const float an = std::clamp(t / float(std::max(1, b.ansage)), 0.f, 1.f);
        if (b.angriff == 0) h.roll = -.12f + .05f * sinf(T * .5f), h.y = .1f + .06f * fabsf(sinf(T * .25f));  // schüttelt den Tee heraus
        if (b.angriff == 1) {
            const int k = esSeite > 0;
            h.arm[k] = .25f + .5f * (1 - esSchnapp), h.hebt[k] = .75f * (1 - esSchnapp), h.offen[k] = .75f * (1 - esSchnapp), h.vor[k] = .9f * esSchnapp - .25f * (1 - esSchnapp);
            if (esSchnapp < .1f) h.ton = {255, 90, 70, 255}, h.ts = .16f + .2f * an * (.5f + .5f * sinf(T * .6f));
        }
        if (s.zu) h.zu = true, h.deckel = 0, h.y = .05f * fabsf(sinf(T * .6f)), h.roll = .05f * sinf(T * .9f);
        if (b.angriff == 3) h.deckel = -.32f - .75f * an * (1 - esKnall), h.hoch = 1 - .14f * esKnall, h.zu = esKnall > .5f;
        if (b.angriff == 4) h.hoch = 1 + .06f * an - .16f * esKnall, h.roll = .03f * sinf(T * 1.2f) * an;
        if (b.angriff == 5 && s.wirbelt > b.ansage) h.roll = .06f * sinf(T * .3f), h.gang = T * .3f;
    }
    if (b.z == BZ::Luecke && s.zu)  // zu und schwindlig: Die Truhe eiert
        h.zu = true, h.ton = {92, 98, 136, 255}, h.ts = .85f, h.deckel = .03f * fabsf(sinf(T * .23f)), h.roll = .07f * sinf(T * .16f) * std::max(.3f, 1 - t / 90);
    if (s.anker) {  // die Kette hält ihn fest, er stemmt sich dagegen
        const float zerrt = std::min(1.f, float(s.zug) / 60);
        h.kipp = .1f + .2f * zerrt + .04f * zerrt * sinf(T * .9f), h.y = .12f * zerrt, h.gang = T * (.2f + .3f * zerrt), h.boese = false, h.roll = .05f * sinf(T * .14f);
        for (int k = 0; k < 2; k++) h.hebt[k] = .7f + .4f * zerrt + .3f * sinf(T * .3f + float(k) * 3), h.offen[k] = .5f + .3f * sinf(T * .4f + float(k));
    }
    if (b.z == BZ::Wanken || b.z == BZ::Rappelt) {  // K.O.: liegt auf dem Haus und strampelt
        const float u = std::min(1.f, t / 10), auf = b.z == BZ::Rappelt ? 1 - std::min(1.f, t / 40) : 1;
        if (b.z == BZ::Wanken) h.ton = sigOffenTon(T).c, h.ts = sigOffenTon(T).s;
        h.kipp = -.62f * u * auf, h.y = .42f * u * auf, h.gang = T * .45f, h.blinzelt = w.takt / 14 % 2, h.roll = .07f * sinf(T * .2f), h.boese = false;
        for (int k = 0; k < 2; k++) h.hebt[k] = .8f + .35f * sinf(T * .33f + float(k) * 3), h.arm[k] = .35f, h.offen[k] = .5f + .3f * sinf(T * .4f + float(k));
    }
    if (b.z == BZ::Wandel) {
        h.boese = false;
        if (t < 112) haus = -1;
        if (t < 45) h.y = .9f * fabsf(sinf(t * .14f)) * (1 - t / 45), h.roll = .06f * sinf(t);
        if (t >= 45 && t < 105) h.y = .12f * fabsf(sinf(t * .7f)), h.gang = t * .9f;
        for (int k = 0; k < 2; k++) h.hebt[k] = 1.15f + .2f * sinf(T * .5f + float(k) * 3), h.arm[k] = .1f, h.offen[k] = .4f;
        if (t > 98 && t < 112) {  // das neue Haus hopst auf seinen Rücken
            const float u = (t - 98) / 14;
            EsHaltung n;
            n.y = 2.2f * u * (1 - u), n.ton = MOTTENLILA, n.ts = .16f;
            esHaus(b.phase, ort(b.phase) + (o - ort(b.phase)) * u, 0, n);
        }
        if (t >= 112) h.hoch = 1 - .2f * expf(-(t - 112) * .14f) * cosf((t - 112) * .45f), h.boese = true;
    }
    if (b.z == BZ::Befreit) {
        h.boese = false, h.ton = WHITE, h.ts = t < 24 ? .9f * (1 - t / 24) : 0, h.y = .25f * fabsf(sinf(T * .1f)), h.roll = .05f * sinf(T * .1f);
        for (int k = 0; k < 2; k++) h.hebt[k] = .8f + .25f * sinf(T * .16f + float(k) * 2), h.offen[k] = .35f + .3f * sinf(T * .3f + float(k)), h.arm[k] = .3f;
    }
    if (g.blitz > 0 && b.z != BZ::Befreit) h.ton = WHITE, h.ts = .3f * float(g.blitz) / 8, h.hoch *= 1 + .04f * sinf(float(g.blitz) * .39f);
    else if (g.frost > 0 && b.z != BZ::Befreit) h.ton = {130, 200, 255, 255}, h.ts = .3f;
    // Steht jemand hinter ihm, wird nur er selbst durchscheinend, nicht die leeren Häuser
    static float durch = 0;
    bool dahinter = false;
    for (auto& p : w.sp)
        if (const V2 d = g.pos - p.pos; p.aktiv && b.z != BZ::Befreit) dahinter |= d.z > .5f && d.z < 3.4f && fabsf(d.x) < 1.5f;
    durch += ((dahinter ? BOSS_DURCH : 0) - durch) * .12f;
    const size_t ab = lagen.size();
    esKoerper(haus, o, esDreh, h);
    for (size_t i = ab; i < lagen.size() && durch > .08f; i++) lagen[i].durch = durch;
    // Was fliegt: Teetropfen, der Anker an der Kette
    if (b.z == BZ::Angriff && b.angriff == 0)
        for (auto& q : w.gf)
            if (q.lebt && q.form == GF::Kreis && q.von == b.teil[0] && q.t < q.ansage) {
                const float v = float(q.t) / float(q.ansage);
                const V2 ab = esDort(o, esDreh, 1.98f, -.2f), p = ab + (q.pos - ab) * v;
                auto& l = stelle(T_KB_KUGEL, p, 2.6f * (1 - v) + 11 * v * (1 - v) + .2f, T * .1f, 1.1f, 0, TEE, .92f);
                l.form[1] = 1.15f + .2f * sinf(T * .4f + float(q.t));
            }
    if (b.z == BZ::Angriff && b.angriff == 5)
        for (auto& q : w.gf)
            if (q.lebt && q.form == GF::Zeiger && q.von == b.teil[0]) {
                const float a = q.winkel(q.t), warm = q.t < q.ansage ? .25f + .2f * sinf(T * .6f) : 0, weit = s.weit - 1.2f;
                const V2 r{sinf(a), cosf(a)};
                for (float d = 1.6f; d < weit; d += .36f) stelle(T_ES_GLIED, o + r * d, .42f + .08f * sinf(d * 2 + T * .3f), a, 1.15f, 0, {255, 90, 70, 255}, warm);
                stelle(T_ES_ANKER, o + r * weit, .42f, a, 1.05f, 0, {255, 90, 70, 255}, warm);
            }
    if (s.anker) {  // Kette und Anker. Hängt sie durch, liegt er noch, straff wird sie erst beim Ziehen
        const V2 d = s.ankerOrt - o;
        const float weit = laenge(d), a = atan2f(d.x, d.z), f = s.anker == 1 ? std::min(1.f, float(s.ankerT) / 28) : 1, hoch = 5 * f * (1 - f), lose = s.zug ? .02f : .22f;
        const V2 r = norm(d);
        const SigTon ton = zielTon(w, s.ankerOrt);
        for (float v = 1.2f; v < weit - .1f; v += .34f) {
            const float u = v / std::max(1.f, weit);
            auto& l = stelle(T_ES_GLIED, o + r * v, std::max(.12f, .75f * (1 - u) + .45f * u - lose * sinf(u * PI) * 2) + hoch * u + (s.zug ? .03f * sinf(T * 1.3f + v * 5) : 0), a, 1.4f);
            sigAn(l, ton);
        }
        auto& l = stelle(T_ES_ANKER, o + r * (weit - .75f), (s.zug ? .75f : .62f) + hoch, a, 1.5f + .12f * sigAtem(T) * (ton.s > 0), s.anker == 1 ? 0 : .32f);
        l.form[3] = .16f * sigWackel(T) * (ton.s > 0);
        sigAn(l, ton);
        for (size_t i = 0; i < 4; i++)
            if (s.zieht[i] && s.zug && w.takt % 5 == int(i)) plus(FA::Staub, w.sp[i].pos - r * .4f, .1f, .4f, 20, SANDSTAUB, {-r.x * .03f, .03f, -r.z * .03f});
    }
    // Der helfende Arm
    if (s.arm) {
        const float at = float(s.armT), u = s.arm == 1 ? std::clamp(at / 50, 0.f, 1.f) : s.arm == 2 ? 1 : std::clamp(1 - at / 40, 0.f, 1.f), v = u * u * (3 - 2 * u);
        const Vector3 fuss{kr.x - 1.2f, -.4f, kr.z + 1.2f};
        Vector3 da{kr.x - 2 + (s.armOrt.x - kr.x + 2) * v, .16f + (s.arm == 3 ? 5.5f * sinf(std::min(1.f, at / 16) * PI * .5f) * u : 2.4f * sinf(v * PI)), kr.z + 2 + (s.armOrt.z - kr.z - 2) * v};
        const size_t arm = lagen.size();
        krakeArm(fuss, da, 1.4f + 1.6f * (1 - v), 1.15f, .25f, T, true);
        const SigTon ton = s.arm == 2 ? zielTon(w, s.armOrt) : SigTon{};
        for (size_t i = arm; i < lagen.size(); i++) sigAn(lagen[i], ton);
    }
}
static void esBoden(const Welt& w) {  // dunkel darunter, damit sich das Gelb vom Sand abhebt
    if (esDa(w) && w.krebs.anker == 2) kreis(w.krebs.ankerOrt, .045f, 1.25f, {40, 30, 62, 170}, .5f, .5f);
    if (esDa(w) && w.krebs.arm == 2) kreis(w.krebs.armOrt, .045f, 1.6f, {40, 30, 62, 130}, .5f, .5f);
}
static void esTakt(const Welt& w) {
    if (!esDa(w)) {
        esOrt = {1e6f, 0};
        return;
    }
    const auto& b = w.boss;
    const auto& s = w.krebs;
    const auto& g = w.ge[size_t(b.teil[0])];
    const float lief = esOrt.x > 1e5f ? 0 : laenge(g.pos - esOrt), will = b.z == BZ::Befreit || (b.z == BZ::Wandel && (b.t < 45 || b.t > 98)) ? 0 : atan2f(g.blick.x, g.blick.z);
    esGang = b.z == BZ::Laeuft && lief > .004f ? fmodf(esGang + .3f, 2 * PI) : 0;
    esDreh += remainderf(will - esDreh, 2 * PI) * .16f;
    esWeg.t = std::min(99.f, esWeg.t + 1);
    esKnall = std::max(0.f, esKnall - .06f), esSchnapp = std::max(0.f, esSchnapp - .05f), esKracht = std::max(0.f, esKracht - .05f);
    const V2 o = g.pos;
    if (b.z == BZ::Laeuft && s.haus == 0 && w.takt % 11 == 0) plus(FA::Staub, esDort(o, esDreh, 2, -.2f), 2.6f, .35f, 40, {240, 240, 246, 255}, {.01f, .035f, 0});  // sie dampft
    if (s.zu && lief > .05f && w.takt % 2 == 0) plus(FA::Staub, o + V2{zf() * 2 - 1, zf() * 2 - 1}, .2f, .7f, 28, SANDSTAUB, {0, .03f, 0});
    if (b.z == BZ::Wandel && b.t > 45 && b.t < 105 && b.t % 4 == 0) plus(FA::Staub, o + V2{zf() - .5f, 0}, .1f, .5f, 24, SANDSTAUB, {0, .03f, 0});
    if ((b.z == BZ::Wanken || (b.z == BZ::Luecke && s.zu)) && w.takt % 14 == 0) plus(FA::Stern, o + V2{zf() * 2 - 1, .6f}, 2.5f, .4f, 30, WHITE, {0, .02f, 0});
    if (s.wirbelt > b.ansage && w.takt % 3 == 0)
        for (auto& q : w.gf)
            if (q.lebt && q.form == GF::Zeiger && q.von == b.teil[0]) plus(FA::Staub, o + V2{sinf(q.winkel(q.t)), cosf(q.winkel(q.t))} * s.weit, .3f, .5f, 20, SANDSTAUB, {0, .03f, 0});
    if (s.arm == 1 && s.armT == 1)
        for (int k = 0; k < 10; k++) plus(FA::Funke, {w.feldMitte().x + 3 + zf() * 3, w.feldMitte().z - w.feldHalb().z - 4}, .3f, .5f, 34, GISCHT, {zf() * .1f - .05f, .1f + .08f * zf(), .04f});
}
static void esZeichen(const Welt& w) {  // bei den ersten beiden Malen zeigt ein Pfeil auf den Arm
    if (esDa(w) && !w.wahlZeit && w.krebs.arm == 2 && esTipp < 2) hinPfeil(w.krebs.armOrt, 1.5f, SIG_GELB, float(w.takt));
}
static bool esEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    switch (e.art) {
        case EA::EsTee: plus(FA::Staub, esDort(o, esDreh, 1.9f, -.2f), 2.5f, .5f, 24, {250, 236, 220, 255}, {0, .04f, 0}); return true;
        case EA::EsHolt: esSeite = -esSeite, esSchnapp = 0; return true;
        case EA::EsSchnapp: esSchnapp = 1, wackel = std::max(wackel, .25f), plus(FA::Ring, o, 1, 1.5f, 12, WHITE), ringsum(FA::Funke, o, .8f, 6, .35f, 16, {255, 236, 190, 255}, .1f, .04f), sagtEinmal("Schnapp!", o, {255, 206, 170, 255}); return true;
        case EA::EsZu: esKnall = 1, sagtEinmal("Klapp!", o, SANDGELB); return true;
        case EA::EsRutscht: ringsum(FA::Staub, o, .2f, 10, .9f, 28, SANDSTAUB, .09f, .03f); return true;
        case EA::EsPrallt: wackel = std::max(wackel, .4f), ringsum(FA::Staub, o, .4f, 12, 1, 28, SANDSTAUB, .11f, .04f), sagtEinmal("Rums!", o, {255, 206, 170, 255}); return true;
        case EA::EsKlappe: esKnall = 1, wackel = std::max(wackel, .4f), ringsum(FA::Staub, o, .3f, 16, .9f, 26, WHITE, .12f, .02f); return true;
        case EA::EsSalve:
            esKnall = 1, wackel = std::max(wackel, .4f);
            for (float v : {-1.f, 1.f})
                for (int k = -1; k <= 1; k++)
                    for (int n = 0; n < 5; n++) {
                        const V2 r = e.nach * v, p = o + V2{-e.nach.z, e.nach.x} * (float(k) * 1.1f) + r * (1.8f + .4f * float(n));
                        plus(FA::Staub, p, 1, .8f + .5f * zf(), 26 + 12 * zf(), {250, 246, 238, 255}, {r.x * .12f, .02f, r.z * .12f});
                    }
            return true;
        case EA::EsKette: sagtEinmal("Rassel, rassel!", o, {214, 224, 244, 255}); return true;
        case EA::EsWirbel: if (viewHilfen == 1) melden(w.spielerzahl() > 1 ? "Springt über den Anker!" : "Spring über den Anker!", GOLDGELB, 80); return true;
        case EA::EsArm: if (esTipp < 1) melden("Der Moorkrake hilft!", {255, 190, 210, 255}, 100); return true;
        case EA::EsWurf: esTipp++, plus(FA::Ring, o, .2f, 1.8f, 16, WHITE), sagtEinmal("Huiii!", o, {255, 206, 226, 255}); return true;
        case EA::EsDach:
            esKracht = 1, wackel = std::max(wackel, .5f), ringsum(FA::Stern, o, 2.6f, 10, .5f, 34, GOLDGELB, .1f, .08f), ringsum(FA::Staub, o, 2, 10, .9f, 30, MOTTENLILA, .09f, .04f);
            return true;
        case EA::EsSchloss: wackel = std::max(wackel, .15f), ringsum(FA::Funke, o, 1, 7, .32f, 18, {255, 236, 170, 255}, .1f, .06f); return true;
        case EA::EsSchlossAb:
            wackel = std::max(wackel, .4f), plus(FA::Ring, o, 1, 1.8f, 16, GOLDGELB), ringsum(FA::Stern, o, 1.1f, 9, .4f, 34, GOLDGELB, .1f, .1f);
            esWeg = {o, 0, e.wert > .5f ? 1.f : -1.f};
            return true;
        case EA::EsLos: sagtEinmal("Hoppla!", o, {214, 224, 244, 255}); return true;
        case EA::EsAnker: wackel = std::max(wackel, .4f), plus(FA::Ring, o, .1f, 2.2f, 18, WHITE), ringsum(FA::Staub, o, .2f, 14, .9f, 30, SANDSTAUB, .1f, .06f); return true;
        case EA::EsPackt: plus(FA::Ring, o, .8f, 1.3f, 14, GOLDGELB), ringsum(FA::Funke, o, .8f, 6, .3f, 18, GOLDGELB, .07f, .06f); return true;
        case EA::EsZerrt: wackel = std::max(wackel, .12f), ringsum(FA::Staub, o, .2f, 6, .5f, 22, SANDSTAUB, .07f, .04f); return true;
        case EA::EsPlanke:
            wackel = std::max(wackel, .7f), ringsum(FA::Staub, o, 1.2f, 16, 1, 36, {214, 166, 112, 255}, .12f, .08f), ringsum(FA::Stern, o, 1.8f, 9, .45f, 36, GOLDGELB, .1f, .1f);
            esWeg = {o, 0, 0, e.nach};
            return true;
        case EA::EsHausWeg: {  // sein Haus zerspringt
            wackel = std::max(wackel, .7f);
            const Color F[3] = {{150, 206, 226, 255}, {214, 166, 112, 255}, {178, 126, 84, 255}}, c = F[std::clamp(int(e.wert), 0, 2)];
            for (int k = 0; k < 3; k++) ringsum(FA::Staub, o - V2{sinf(esDreh), cosf(esDreh)} * .7f, .6f + .7f * float(k), 12, 1.1f, 44, k == 1 ? MOTTENLILA : c, .1f + .03f * float(k), .08f);
            ringsum(FA::Stern, o, 1.8f, 10, .5f, 44, WHITE, .1f, .1f);
            return true;
        }
        case EA::EsHausNeu: esNeuHaus = 1, wackel = std::max(wackel, .5f), ringsum(FA::Staub, o, .3f, 16, 1.1f, 32, SANDSTAUB, .12f, .03f), sagtEinmal("Eingezogen!", o, WHITE); return true;
        default: return false;
    }
}
