// Dorf: Nachbarn, Kleiderschrank, Spieluhr und Ball. Teil von view.cpp.
#pragma once
static const char* const KLEID[HELDEN][KOSTUEME + 1] = {
    {"Runa wie immer", "Blumenritterin", "Paladinin", "Sternenritterin", "Goldene Runa", "Bienenritterin", "Eisritterin", "Feuerritterin", "Drachenritterin", "Hofnärrin", "Champion Runa"},
    {"Pimm wie immer", "Pilzzauberer", "Eulenzauberer", "Sternenzauberer", "Goldener Pimm", "Bienenzauberer", "Eiszauberer", "Feuerzauberer", "Drachenzauberer", "Zaubernarr", "Champion Pimm"},
    {"Finn wie immer", "Fuchs", "Pirat", "Sternenschütze", "Goldener Finn", "Bienenschütze", "Eisschütze", "Feuerschütze", "Drachenschütze", "Pfeilnarr", "Champion Finn"},
    {"Tamo wie immer", "Panda", "Drache", "Sternenbär", "Goldener Tamo", "Honigbär", "Eisbär", "Feuerbär", "Schattenbär", "Tanzbär", "Champion Tamo"},
    {"Klapper wie immer", "Kürbisklapper", "Zylinderklapper", "Sternenklapper", "Goldener Klapper", "Summklapper", "Eisklapper", "Glutklapper", "Drachenklapper", "Kicherklapper", "Champion Klapper"}};
static const DorfBild* dorf = nullptr;  // nur gesetzt, während das Dorf gezeichnet wird

static void dorfLeute(const Welt& w) {
    static Bild b[4];
    const float zeit = w.takt / 60.f;
    const bool tanz = dorf && dorf->lied >= 0;
    int knochling = 0;
    for (size_t n = 0; n < w.plan.leute.size(); n++) {
        auto& q = w.plan.leute[n];
        float dreh = q.dreh * DEG2RAD, nah = 4.5f;
        for (auto& p : w.sp)  // wer Besuch bekommt, schaut hin
            if (V2 d = p.pos - q.pos; p.aktiv && laenge(d) - q.r < nah && q.wer != "karren")
                nah = laenge(d) - q.r, dreh = atan2f(d.x, d.z);
        if (q.r > 2) dreh = q.dreh * DEG2RAD;  // der Riese bleibt sitzen
        static std::array<float, 32> war;
        if (n < war.size()) {  // sanft umdrehen
            float um = remainderf(dreh - war[n], 2 * PI);
            war[n] = w.takt < 2 ? dreh : war[n] + std::clamp(um, -.09f, .09f) * std::min(3, takteSeit);
            dreh = war[n];
        }
        if (q.wer == "knochling") {
            if (knochling >= 4) continue;
            auto &f = fig[3], &k = f;
            auto& bild = b[knochling];
            if (w.takt < 2) bild.anim = -1;
            pose(k, bild, f.finde(tanz ? "Taunt" : "Idle"), zeit * 24 + knochling * 9, true);
            ein(f, bild, q.pos, 0, {sinf(dreh), cosf(dreh)}, .88f, WHITE, 0);
            knochling++;
            continue;
        }
        const char* tut = tanz ? "jubelt" : q.wer == "riese" || q.wer == "kobold" ? "freut" : nah < 4.5f ? "winkt" : "";
        dorfBild(q.wer, q.wer == "riese" ? "freut" : tut, q.pos, dreh, zeit);
    }
    stelle(T_SCHRANK, w.plan.schrank, 0, -.12f, 1.12f);
    ladenLage(w);
    auto& b_ = w.ball;
    float roll = (b_.pos.x + b_.pos.z) / .4f;
    auto& l = stelle(T_BALL, b_.pos, b_.y + .4f, atan2f(b_.v.x, b_.v.z), 1, roll);
    if (b_.y < .02f && b_.vy > 1) l.form[1] = .8f;
    if (!dorf) return;
    const Color F[6] = {{120, 226, 130, 255}, {255, 170, 80, 255}, {150, 214, 255, 255},
                        {255, 224, 90, 255},  {90, 170, 255, 255}, {255, 110, 110, 255}};
    for (int i = 0; i < dorf->klangsteine; i++) {  // zurückgebrachte Klangsteine kreisen um den Stern der Spieluhr
        float a = zeit * .7f + i * 2 * PI / std::max(2, dorf->klangsteine);
        stelle(T_KLANGSTEIN, w.plan.uhrOrt + V2{sinf(a) * 1.5f, cosf(a) * .5f}, 4.3f + .12f * sinf(zeit * 2 + i), a,
               1.15f, 0, F[i % 6], .75f);
    }
}
void viewUmziehen(const Welt& w, int i) {
    ringsum(FA::Stern, w.sp[i].pos, 1.f, 9, .5f, 30, WHITE, .06f, .06f);
    ringsum(FA::Staub, w.sp[i].pos, .7f, 8, .8f, 26, {255, 250, 235, 255}, .05f, .03f);
}
static std::vector<std::string> umbruch(const std::string& t, float g, float breit) {
    std::vector<std::string> z{""};
    std::string wort;
    for (char c : t + " ") {
        if (c != ' ') {
            wort += c;
            continue;
        }
        std::string neu = z.back().empty() ? wort : z.back() + " " + wort;
        if (!z.back().empty() && MeasureTextEx(schrift, neu.c_str(), g, 0).x > breit)
            z.push_back(wort);
        else
            z.back() = neu;
        wort.clear();
    }
    return z;
}
static std::vector<Rectangle> blasen;  // dieses Bild: eine zweite Blase weicht der ersten aus
static void sprechblase(V2 p, float hoch, V2 gast, const std::string& t, int art, bool mehr) {
    const float G = 31;
    auto z = umbruch(t, G, 340);
    float b = 0;
    for (auto& q : z) b = std::max(b, MeasureTextEx(schrift, q.c_str(), G, 0).x);
    float h = z.size() * 33 + 18 + (mehr ? 6 : 0);
    Vector2 m = bildOrt({p.x, hoch, p.z}, kam);
    Vector2 g = bildOrt({gast.x, 2.2f, gast.z}, kam);
    if (std::fabs(g.x - m.x) < b / 2 + 60) m.y = std::min(m.y, g.y);  // wer zuhört, bleibt zu sehen
    m.x = std::clamp(m.x, b / 2 + 40, 1240 - b / 2), m.y = std::clamp(m.y - 14, h + 20, 560.f);
    const Vector2 spitze = {m.x, m.y + 24};
    Rectangle kasten{m.x - b / 2 - 24, m.y - h - 4, b + 48 + (mehr ? 18 : 0), h + 8};
    for (int n = 0; n < 4; n++)
        for (auto& q : blasen)
            if (CheckCollisionRecs(kasten, q)) {  // zur freien Seite rücken, sonst darüber
                float links = q.x - 8 - kasten.width, rechts = q.x + q.width + 8,
                      will = m.x < q.x + q.width / 2 ? links : rechts;
                if (will < 12 || will + kasten.width > 1268 || std::fabs(will - kasten.x) > kasten.width * .6f)
                    kasten.y = q.y - 8 - kasten.height > 12 ? q.y - 8 - kasten.height : q.y + q.height + 8;
                else
                    kasten.x = will;
            }
    blasen.push_back(kasten);
    const float sx = std::clamp(spitze.x, kasten.x + 40, kasten.x + b + 8);
    m = {kasten.x + b / 2 + 24, kasten.y + h + 4};
    DrawRectangleRounded({m.x - b / 2 - 24, m.y - h - 4, b + 48, h + 8}, .4f, 8, {96, 62, 40, 255});
    DrawTriangle({sx - 16, m.y}, {sx, m.y + 24}, {sx + 16, m.y}, {96, 62, 40, 255});
    DrawRectangleRounded({m.x - b / 2 - 20, m.y - h, b + 40, h}, .4f, 8, {255, 250, 232, 255});
    DrawTriangle({sx - 11, m.y - 2}, {sx, m.y + 17}, {sx + 11, m.y - 2}, {255, 250, 232, 255});
    for (size_t i = 0; i < z.size(); i++) {
        float x = MeasureTextEx(schrift, z[i].c_str(), G, 0).x;
        DrawTextEx(schrift, z[i].c_str(), {m.x - x / 2, m.y - h + 9 + i * 33.f}, G, 0, {72, 46, 40, 255});
    }
    if (mehr) viewTasten("Y", m.x + b / 2 + 8, m.y - 16, 30, WHITE, 1, art);  // es gibt noch mehr zu hören
}
void viewDorf(const Welt& w, const Einstellung& e, const std::array<Platz, 4>& p, const DorfBild& d, float zeit) {
    dorf = &d;
    static int letzte = 0;
    if (d.lied >= 0 && std::abs(w.takt - letzte) >= 22) {  // Noten steigen aus der Spieluhr
        letzte = w.takt;
        for (float x : {-2.3f, 2.3f}) noten.push_back({w.plan.uhrOrt + V2{x + zf() - .5f, 1.f}, 0});
    }
    viewZeichne(w, e, false);
    dorf = nullptr;
    bool uhr = false, schrank = false;
    int uhrWer = 0, ladenWer = -1;
    std::vector<std::pair<int, int>> reden;  // Nachbar, wer daneben steht
    for (int i = 0; i < 4; i++) {
        if (!w.sp[i].aktiv || w.sp[i].computer) continue;
        auto [was, nr] = w.dorfOrt(i);
        if (was == DorfOrt::Uhr) uhr = true, uhrWer = i;
        if (was == DorfOrt::Schrank) schrank = true;
        if (was == DorfOrt::Laden) ladenWer = i;
        if (was == DorfOrt::Nachbar &&
            std::none_of(reden.begin(), reden.end(), [&, n = nr](auto& q) { return q.first == n; }))
            reden.push_back({nr, i});
    }
    blasen.clear();
    for (auto [n, i] : reden) {
        auto& q = w.plan.leute[n];
        if (q.wer == "bewohner3" && w.ball.paesse >= 2) continue;  // jetzt wird gespielt, nicht geredet
        float hoch = q.r > 2                    ? 5.2f
                     : q.wer == "schuettelbaum" ? 4.6f
                     : q.wer == "anklopfer"     ? 3.8f
                     : q.wer == "brunnen"       ? 2.9f
                                                : 2.3f;
        sprechblase(q.pos, hoch, w.sp[i].pos, q.sagt[size_t(d.satz[n]) % q.sagt.size()], viewArt[i] == 2 ? 2 : 1,
                    q.sagt.size() > 1);
    }
    if (ladenWer >= 0) sprechblase(w.plan.laden + V2{2.15f, .75f}, 5.f, w.sp[ladenWer].pos, "Kraftsteine! Frisch aus der Wüste! Drück Y.", 0, false);
    if (uhr && d.lied < 0) {                                       // die Notenblätter, gefundene leuchten
        const float o = schrank ? 12 : d.noten >= 10 ? 482 : 540;  // unten, sonst verdeckt die Tafel die Spieluhr
        // je Lied eine Reihe, die zweite erst, wenn die erste voll ist
        const int reihe = 10, alle = d.noten >= reihe ? 2 * reihe : reihe;
        const float hoch = (alle / reihe - 1) * 58.f, u = o + hoch;
        DrawRectangleRounded({640 - 330, o, 660, 128 + hoch}, .22f, 8, {40, 30, 62, 225});
        for (int k = 0; k < alle; k++)
            DrawTexturePro(tWelt, wfeld(4),
                           {640 + (k % reihe - reihe * .5f) * 60, o + 8 + float(k / reihe) * 58, 56, 56}, {}, 0,
                           k < d.noten ? WHITE : Color{96, 88, 130, 200});
        if (d.noten)
            viewTasten("Y Spieluhr aufziehen", 640, u + 74, 36, WHITE, 1, viewArt[uhrWer] == 2 ? 2 : 1);
        else
            viewText("Noch keine Noten. Sucht die summenden Kisten!", 640, u + 76, 30, WHITE, 1);
    }
    for (int i = 0; i < 4 && schrank; i++) {  // für jeden, der am Schrank steht, eine Karte
        if (!w.sp[i].aktiv || w.sp[i].computer || w.dorfOrt(i).first != DorfOrt::Schrank) continue;
        const float x = 640 + (i - 1.5f) * 306;
        const int h = int(w.sp[i].held);
        DrawRectangleRounded({x - 146, 548, 292, 122}, .22f, 8, {40, 30, 62, 230});
        DrawRectangleRounded({x - 146, 548, 292, 9}, 1, 6, SPF[i]);
        viewText(KLEID[h][p[i].kostuem], x, 562, 33, WHITE, 1);
        for (int k = 0; k <= KOSTUEME; k++) {
            float cx = x + (k - KOSTUEME * .5f) * 26;
            DrawCircleV({cx, 612}, k == p[i].kostuem ? 13 : 10,
                        !d.frei[k]          ? Color{84, 76, 116, 255}
                        : k == p[i].kostuem ? Color{255, 220, 96, 255}
                                            : Color{214, 204, 240, 255});
            if (!d.frei[k]) viewText("?", cx, 601, 21, {170, 160, 200, 255}, 1);
        }
        const bool wahl = std::count(d.frei.begin(), d.frei.end(), true) > 1;
        if (wahl)
            viewTasten("Y umziehen", x, 632, 28, {225, 220, 240, 255}, 1, viewArt[i] == 2 ? 2 : 1);
        else
            viewText("Hier hängt bald mehr!", x, 634, 26, {225, 220, 240, 255}, 1);
    }
    if (w.ball.paesse >= 2) {
        Vector2 m = bildOrt({w.ball.pos.x, 1.6f + w.ball.y, w.ball.pos.z}, kam);
        viewText(TextFormat(w.ball.paesse % 10 == 0 ? "%d Pässe!!" : "%d Pässe", w.ball.paesse),
                 std::clamp(m.x, 110.f, 1170.f), std::clamp(m.y - 44, 90.f, 580.f),
                 36 + std::min(20.f, w.ball.paesse * 1.2f), {255, 238, 170, 255}, 1);
    }
    if (zeit < 4) viewText("Lichtental", 640, 90, 84, mitA({255, 238, 170, 255}, std::min(1.f, 4 - zeit)), 1);
    viewTasten("Plus zur Karte", 640, 684, 27, {235, 230, 245, 255});
}
