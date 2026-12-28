// Rucksack: Fläschchen und Wolken in der Welt, das Fach über der Spielerleiste. Wird nur von view.cpp eingebunden.
constexpr int S_ITEM = 31;  // erstes Bild in symbole.png
constexpr int S_PFEIFE = 53, S_FLUEGEL = 54, S_DENKMAL = 55;  // der Lohn aus Level 51
static const Color ITEM_FARBE[ITEMS] = {{255, 110, 130, 255}, {255, 176, 200, 255}, {188, 202, 236, 255},
                                        {176, 226, 104, 255}, {255, 214, 84, 255},  {255, 206, 90, 255}};
static const char* const ITEM_WAS[ITEMS] = {"Drei Herzen für dich",       "Heilt alle darin",         "Gegner sehen euch nicht",
                                            "Macht Gegner langsam",       "Hüpft 20 Sekunden mit",    "10 Sekunden geschützt"};
// Die Walpfeife liegt hinter den sechs, sie gehört allen zusammen
static const char* itemName(int k) { return k == WALPFEIFE ? "Walpfeife" : ITEM_NAMEN[k]; }
static const char* itemWas(int k) { return k == WALPFEIFE ? "Ruft Nimbus, einmal je Level" : ITEM_WAS[k]; }
static Color itemFarbe(int k) { return k == WALPFEIFE ? Color{150, 214, 255, 255} : ITEM_FARBE[k]; }
static int itemBild(int k) { return k == WALPFEIFE ? S_PFEIFE : S_ITEM + k; }
static int fachZeit[4] = {}, fachNeu[4] = {}, fachNein[4] = {}, fachWas[4] = {}, helferSeit[4] = {};
static void rucksackLeer() {
    for (int i = 0; i < 4; i++) fachZeit[i] = fachNeu[i] = fachNein[i] = 0, helferSeit[i] = -999;
}
static bool rucksackEreignis(const Welt& w, const Ereignis& e) {
    const int i = std::clamp(int(e.wert), 0, 3), it = std::clamp(int(e.nach.x), 0, ITEMS - 1);
    switch (e.art) {
        case EA::Item:
            worte.push_back({ITEM_NAMEN[it], e.pos, 0, ITEM_FARBE[it]});
            plus(FA::Ring, e.pos, .1f, 2.4f, 24, ITEM_FARBE[it]);
            ringsum(FA::Stern, e.pos, .9f, 7, .4f, 30, WHITE, .05f, .09f);
            if (It(it) == It::Helfertier) helferSeit[i] = w.takt;
            return true;
        case EA::ItemDa:
            fachZeit[i] = 260, fachNeu[i] = 260, fachWas[i] = it;
            plus(FA::Funke, e.pos, 1.f, 2.4f, 18, ITEM_FARBE[it]);
            return true;
        case EA::ItemWahl:
            fachZeit[i] = std::max(fachZeit[i], 110), fachNeu[i] = 0;
            return true;
        case EA::ItemNein:
            fachNein[i] = 26;
            return true;
        case EA::Stinkt:
            plus(FA::Ring, e.pos, .1f, e.wert * 1.1f, 20, ITEM_FARBE[3]);
            ringsum(FA::Staub, e.pos, .5f, 12, 1.4f, 40, {166, 214, 96, 255}, .07f, .02f);
            worte.push_back({"Iiih!", e.pos, 0, ITEM_FARBE[3]});
            return true;
        case EA::HelferStupst:
            plus(FA::Funke, e.pos, .5f, 1.6f, 10, WHITE);
            ringsum(FA::Stern, e.pos, .6f, 4, .32f, 22, WHITE, .06f, .08f);
            return true;
        case EA::HelferWeg:
            ringsum(FA::Staub, e.pos, .4f, 7, .8f, 26, {255, 240, 190, 255}, .05f, .02f);
            return true;
        default:
            return false;
    }
}
static void rucksackTaktBild(const Welt& w) {
    for (int i = 0; i < 4; i++)
        for (int* z : {&fachZeit[i], &fachNeu[i], &fachNein[i]})
            if (*z > 0) --*z;
    for (auto& z : w.zo) {
        if (!z.lebt || z.art < ZA::Heilwolke || z.t > z.ttl - 40) continue;
        const Color f = z.art == ZA::Heilwolke ? Color{255, 232, 240, 200} : z.art == ZA::Nebel ? Color{236, 242, 255, 210} : Color{214, 246, 160, 200};
        for (int n = 0; n < (z.t < 16 ? 2 : 1); n++) {
            if (z.t >= 16 && w.takt % 9) break;
            const float a = zf() * 6.28f, r = z.r * .95f * sqrtf(zf());
            plus(FA::Staub, z.pos + V2{sinf(a) * r, cosf(a) * r}, .25f + zf() * (z.art == ZA::Nebel ? .9f : .4f), .7f + zf() * .5f, 40, f,
                 {(zf() - .5f) * .008f, .003f, (zf() - .5f) * .008f}, zf() * 360);
        }
    }
    for (auto& g : w.ge)
        if (g.lebt && g.stinkt > 0 && zf() < .07f)
            plus(FA::Staub, g.pos, kopf(g) - .5f, .5f, 34, {160, 212, 92, 230}, {(zf() - .5f) * .02f, .03f, 0}, zf() * 360);
}
static void helferBild(const Welt& w) {
    for (int i = 0; i < 4; i++) {
        auto& h = w.helfertier[i];
        if (h.t <= 0 || (h.t < 180 && h.t / 8 % 2)) continue;
        const float u = h.hops > 0 ? 1 - h.hops / float(HELFER_HOPS) : 0, y = 2.6f * u * (1 - u),
                    wippe = h.hops > 0 ? 1.f + .5f * u * (1 - u) : 1 + .05f * sinf(w.takt * .16f + i);
        weich(T_SCHLEIM_FREI, h.pos, y, atan2f(h.blick.x, h.blick.z), .85f * std::min(1.f, (w.takt - helferSeit[i]) / 14.f), wippe, 0,
              {255, 206, 60, 255}, .62f);
    }
}
// Pimms Lichtstab: Ein Lichtband läuft zu dem Freund, den er gerade heilt, und über dem hüpft ein großes Herz
static void lichtHeilBild(const Welt& w) {
    for (int i = 0; i < 4; i++) {
        if (lichtZeit[i] <= 0 || !w.sp[i].aktiv || w.sp[i].z == SZ::Blase) continue;
        const auto &p = w.sp[i], &m = w.sp[lichtVon[i]];
        const float u = 1 - float(lichtZeit[i]) / LICHT_BAND, da = std::min(1.f, 4 * (1 - u));
        if (lichtVon[i] != i && m.aktiv)
            for (int k = 0; k < 14; k++) {
                const float s = (float(k) + fmodf(float(w.takt) * .12f, 1.f)) / 14;
                if (s > u * 3) break;  // erst muss es dort ankommen
                const V2 o = m.pos + (p.pos - m.pos) * s;
                const Vector3 q{o.x, 1.5f + 2.2f * s * (1 - s) * std::min(2.f, .4f * sim::laenge(p.pos - m.pos)), o.z};
                steht(q, 1.1f, 0, zuv(6), {255, 226, 110, uint8_t(150 * da)});
                if (k % 2) steht(q, .5f, float(w.takt) * .05f + float(k), zuv(3), {255, 255, 255, uint8_t(255 * da)});
            }
        const float gr = 1.25f * std::min(1.f, u * 6) * (1 + .12f * sinf(float(w.takt) * .35f));
        steht({p.pos.x, p.y + 3.2f + .5f * u, p.pos.z}, gr, 0, zuv(0), {255, 255, 255, uint8_t(255 * da)});
    }
}
// Weiche Schwaden, die langsam kreisen. Die Mitte bleibt dünner, damit man die Helden sieht
static void wolkenBild(const Welt& w) {
    for (auto& z : w.zo) {
        if (!z.lebt || z.art < ZA::Heilwolke) continue;
        const float da = std::min(1.f, z.t / 18.f) * std::min(1.f, (z.ttl - z.t) / 45.f);
        const Color hell = z.art == ZA::Heilwolke ? Color{255, 214, 228, 255} : z.art == ZA::Nebel ? Color{226, 234, 255, 255} : Color{206, 240, 130, 255},
                    satt = z.art == ZA::Heilwolke ? Color{255, 140, 180, 255} : z.art == ZA::Nebel ? Color{150, 168, 220, 255} : Color{124, 186, 62, 255};
        for (int i = 0; i < 22; i++) {
            const float n = (i + .5f) / 22, r = z.r * sqrtf(n), a = i * 2.4f + z.t * (i % 2 ? .006f : -.004f);
            const V2 p = z.pos + V2{sinf(a) * r, cosf(a) * r};
            steht({p.x, .35f + .35f * n + .1f * sinf(z.t * .05f + i), p.z}, (2.5f + .6f * sinf(i * 1.7f)) * (.6f + .4f * da), 0, zuv(6),
                  mitA(i % 3 ? hell : satt, da * (.62f + .38f * n)));
        }
        if (z.art == ZA::Heilwolke)
            for (int i = 0; i < 5; i++) {  // kleine Herzen steigen auf
                const float u = fmodf(z.t * .012f + i * .2f, 1.f), a = i * 2.4f;
                steht({z.pos.x + sinf(a) * z.r * .6f, .4f + 2.f * u, z.pos.z + cosf(a) * z.r * .6f}, .42f, 0, zuv(0), mitA(WHITE, da * std::min(1.f, 3 * (1 - u))));
            }
    }
}
// Im Rechteck der Symbole: fliegende Stinkbombe, Items am Boden, kreisende Schilde vom Schutztrank
static void rucksackSymbole(const Welt& w) {
    for (auto& h : w.ha)
        if (h.lebt && h.fund == Fund::Item && (h.t < 15 * TAKT - 180 || h.t / 8 % 2))
            steht({h.pos.x, .7f + .1f * sinf(w.takt * .08f) + 1.2f * std::max(0.f, 1 - h.t / 24.f), h.pos.z}, .95f, 0, suv(S_ITEM + int(h.item)), WHITE);
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        if (!p.aktiv || p.trank <= 0 || p.z == SZ::Blase || (p.trank < 180 && p.trank / 8 % 2)) continue;
        for (int k = 0; k < 3; k++) {
            const float a = w.takt * .07f + k * 2.094f;
            steht({p.pos.x + sinf(a) * .95f, p.y + .95f + .08f * sinf(a * 2), p.pos.z + cosf(a) * .6f}, .52f, 0, suv(10), WHITE);
        }
    }
}
// Kein Gegner sieht mehr jemanden: Fragezeichen über den Köpfen
static void rucksackZeichen(const Welt& w) {
    int frei = 0, weg = 0;
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv && w.sp[i].z != SZ::Blase) (w.versteckt(i) ? weg : frei)++;
    if (frei || !weg) return;
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = w.ge[i];
        if (!g.lebt || steht(g.art) || g.z != GZ::Laeuft) continue;
        const Vector2 m = bildOrt({g.pos.x, kopf(g) + .1f, g.pos.z}, kam);
        if (m.x > 20 && m.x < 1260 && m.y > 90 && m.y < 600) viewText("?", m.x, m.y - 20 + 3 * sinf(w.takt * .15f + i), 36, WHITE, 1);
    }
}
// Fach über der Leiste: das gewählte Item mit Zahl und Taste. Beim Wählen und Finden klappt es auf
static void rucksackFach(const Welt& w, int i, float x, float y) {
    auto& p = w.sp[i];
    if (!w.taschen || p.computer || !viewArt[i] || w.imDorf()) return;
    int alle = 0;
    for (int k = 0; k < ITEMS; k++) alle += p.traegtItem(k) ? p.tasche[size_t(k)] : 0;
    if (!alle && !w.pfeife && fachZeit[i] <= 0) return;
    auto zahl = [&](int k) { return k == WALPFEIFE ? w.pfeife : p.tasche[size_t(k)]; };
    const float ruck = fachNein[i] > 0 ? sinf(fachNein[i] * 1.3f) * 4 : 0;
    auto bild = [&](int k, float mx, float my, float g, bool da) {
        DrawTexturePro(tSymbol, sym(itemBild(k)), {mx - g / 2, my - g / 2, g, g}, {}, 0, da ? WHITE : Color{255, 255, 255, 60});
    };
    if (fachZeit[i] > 0) {
        const float auf = std::min({1.f, fachZeit[i] / 8.f}), h = 104 * auf;
        DrawRectangleRounded({x - 8, y - 14 - h, 292, h}, .16f, 8, {40, 30, 62, 235});
        if (auf < 1) return;
        const int was = fachNeu[i] > 0 ? fachWas[i] : p.item;
        viewText(TextFormat(fachNeu[i] > 0 ? "Neu: %s" : "%s", itemName(was)), x + 138, y - 114, 25, itemFarbe(was), 1);
        viewText(fachNeu[i] > 0 && !p.traegtItem(was) ? "Kommt in die Truhe im Dorf" : itemWas(was), x + 138, y - 90, 20, WHITE, 1);
        const int faecher = ITEMS + (w.pfeife > 0);
        for (int k = 0; k < faecher; k++) {
            const float mx = x + 23 + k * 230.f / float(faecher - 1), my = y - 42;
            const bool hier = k == p.item && zahl(k);
            if (hier) DrawRectangleRounded({mx - 22, my - 23, 44, 46}, .35f, 6, mitA(SPF[i], .75f));
            const bool neu = fachNeu[i] > 0 && k == was;  // das neue hüpft
            bild(k, mx, my - (neu ? 5 * fabsf(sinf(w.takt * .12f)) : 0), hier || neu ? 40.f : 34.f, zahl(k) > 0 && (neu || k == WALPFEIFE || p.traegtItem(k)));
            if (zahl(k) > 1) viewText(TextFormat("%d", zahl(k)), mx + 15, my + 2, 21, WHITE, 1);
        }
        return;
    }
    DrawRectangleRounded({x + 194 + ruck, y - 60, 90, 50}, .4f, 8, {40, 30, 62, 190});
    const float rest = std::clamp(p.itemPause / (w.stufe == Stufe::Hardcore ? w.w.k.item_pause_hart : w.w.k.item_pause), 0.f, 1.f);
    auto q = sym(itemBild(p.item));  // füllt sich von unten wieder auf, wie die Abwehr
    DrawTexturePro(tSymbol, q, {x + 200 + ruck, y - 55, 40, 40}, {}, 0, rest > 0 ? Color{110, 100, 130, 200} : WHITE);
    q.y += q.height * rest, q.height *= 1 - rest;
    if (rest > 0) DrawTexturePro(tSymbol, q, {x + 200 + ruck, y - 55 + 40 * rest, 40, 40 * (1 - rest)}, {}, 0, WHITE);
    if (zahl(p.item) > 1) viewText(TextFormat("%d", zahl(p.item)), x + 238 + ruck, y - 34, 22, WHITE, 1);
    viewText(viewArt[i] == 2 ? "Stick" : "ZR", x + 262 + ruck, y - 56, viewArt[i] == 2 ? 18 : 23,
             rest > 0 ? Color{150, 140, 170, 255} : Color{255, 236, 170, 255}, 1);
}
