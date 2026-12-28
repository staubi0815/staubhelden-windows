// Die drei Wege der Arena im Bild: Karten nach jeder Welle, Schadenszahlen, und was jede dritte Stufe sichtbar macht. Teil von view.cpp, Plan in docs/WEGE.md
struct WgKann { const char *name, *was; };
static const WgKann WG_KANN[KANN] = {{"Größer", "Waffe und Reichweite wachsen"}, {"", ""}, {"Glut", "Volle Ladung brennt nach"}, {"Meisterschlag", "Volle Ladung: Druckwelle"},
                                     {"Weiter", "Spezial trifft viel mehr Platz"}, {"Rückenwind", "Nach dem Spezial seid ihr schneller"}, {"Echo", "Spezial kommt gleich noch einmal"}, {"Geschenkt", "Jedes zweite Spezial ist umsonst"},
                                     {"Seifenschild", "Fängt ab und zu einen Treffer"}, {"Dornen", "Wer dich haut, taumelt"}, {"Freundesschutz", "Auch ein Freund bekommt eins"}, {"Goldherz", "Einmal je Welle stehst du auf"}};
static const WgKann WG_DRITTER[HELDEN] = {{"Schwertwelle", "Jeder dritte Schlag fliegt weit"}, {"Drei Kugeln", "Jeder dritte Schuss: drei auf einmal"}, {"Drei Pfeile", "Jeder dritte Schuss: drei auf einmal"},
                                          {"Trommelbeben", "Jeder dritte Schlag: Bumm!"}, {"Doppelarm", "Jeder dritte Wurf: zwei Arme"}};
static int wgZeichen(Kann k) { return std::array{40, 41, 3, 12, 42, 14, 43, 44, 45, 46, 18, 47}[size_t(k)]; }
static const char* const WG_WEG[PFADE] = {"Angriff", "Spezial", "Schutz"};
static const int WG_SYMBOL[PFADE] = {12, 15, 16};
static const Color WG_FARBE[PFADE] = {{255, 150, 80, 255}, {255, 220, 90, 255}, {130, 205, 255, 255}};
static const WgKann WG_FROST = {"Dauerfrost", "Volle Ladung: Eis hält länger"};
static const WgKann& wgKann(const Spieler& p, int k) { return k == int(Kann::Glut) && p.held == Held::Magier && p.gelernt && p.wahl == EIS ? WG_FROST : k == int(Kann::Dritter) ? WG_DRITTER[int(p.held)] : WG_KANN[k]; }

// ---------- Karten ----------
static void wgMitte(const char* t, float x, float y, float gr, float breit, Color c) {  // wird kleiner, wenn es nicht passt
    viewText(t, x, y, std::min(gr, gr * breit / std::max(1.f, MeasureTextEx(schrift, t, gr, 0).x)), c, 1);
}
static void wgKarten(const Welt& w) {
    DrawRectangle(0, 0, 1280, 632, {30, 22, 50, 105});
    viewText(TextFormat("Welle %d geschafft!", w.arenaWelle()), 640, 40, 80, {255, 238, 170, 255}, 1);
    const bool boss = w.kampf >= 0 && w.welle + 1 >= int(w.wellen().size());
    viewText(boss ? "Ein Herz mehr für alle! Und was wird stärker?" : "Was soll stärker werden?", 640, 126, 38, WHITE, 1);
    viewTasten("Hoch und runter: aussuchen      A nehmen", 640, 176, 27, mitA({225, 220, 240, 255}, w.wahlZeit > w.wahlSperre() ? 1.f : .3f), 1);  // blass, solange noch gesperrt ist
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv) continue;
        const float x = 16 + i * 312.f, y = 226;
        DrawRectangleRounded({x, y, 292, 396}, .1f, 8, {40, 30, 62, 235});
        DrawRectangleRounded({x, y, 292, 10}, 1, 6, SPF[i]);
        for (int n = 0; n < PFADE; n++) {
            const float zy = y + 20 + n * 82;
            const bool hier = n == p.zeiger, aus = p.pfad[size_t(n)] >= PFAD_STUFEN;
            if (hier) DrawRectangleRounded({x + 8, zy, 276, 78}, .26f, 8, p.gewaehlt ? Color{70, 150, 90, 255} : mitA(SPF[i], .55f));
            const float g = hier ? 58 + 3 * sinf(w.wahlZeit * .12f) : 48;
            const Color c = hier || !p.gewaehlt ? WHITE : Color{255, 255, 255, 80};
            DrawTexturePro(tSymbol, sym(WG_SYMBOL[n]), {x + 42 - g / 2, zy + 39 - g / 2, g, g}, {}, 0, c);
            viewText(WG_WEG[n], x + 78, zy + 8, 31, c);
            if (aus) viewText("voll!", x + 272, zy + 12, 26, {160, 255, 160, 255}, 2);
            for (int s = 0; s < PFAD_STUFEN; s++) {  // zwölf Stufen, jede dritte ist größer: Dort kommt etwas Neues
                const bool gross = s % 3 == 2, voll = s < p.pfad[size_t(n)], neu = hier && !aus && s == p.pfad[size_t(n)];
                const float r = gross ? 8.f : 5.f, a = neu ? .55f + .45f * sinf(w.wahlZeit * .16f) : 1;
                DrawCircleV({x + 86 + s * 16.4f, zy + 58}, r + 2, mitA({30, 22, 50, 255}, c.a / 255.f));
                DrawCircleV({x + 86 + s * 16.4f, zy + 58}, r, mitA(voll ? WG_FARBE[n] : neu ? WHITE : Color{96, 82, 128, 255}, a * c.a / 255.f));
            }
        }
        const int z = std::clamp(p.zeiger, 0, PFADE - 1), stufe = p.pfad[size_t(z)], fehlt = 3 - stufe % 3;
        const float mx = x + 146;
        if (p.gewaehlt) {
            viewText("Fertig!", mx, y + 304, 38, {160, 255, 160, 255}, 1);
            continue;
        }
        if (stufe >= PFAD_STUFEN) {
            viewText("Hier geht nichts mehr", mx, y + 310, 27, {255, 244, 200, 255}, 1);
            continue;
        }
        static const char* const JE[PFADE] = {"+10 % Schaden beim Angriff", "+10 % Schaden beim Spezial", "Treffer tun weniger weh"};
        wgMitte(z == int(Pf::Schutz) && stufe % 2 ? "Tut weniger weh, ein Herz mehr" : JE[z], mx, y + 276, 26, 270, WHITE);
        const auto& k = wgKann(p, z * 4 + stufe / 3);
        const std::string name = fehlt == 1 ? std::string("Neu: ") + k.name + "!" : TextFormat("in %d Stufen: %s", fehlt, k.name);
        wgMitte(name.c_str(), mx, y + 312, fehlt == 1 ? 32 : 26, 270, fehlt == 1 ? Color{255, 226, 110, 255} : Color{214, 206, 232, 255});
        wgMitte(k.was, mx, y + 352, 24, 270, fehlt == 1 ? Color{255, 244, 200, 255} : Color{190, 182, 212, 255});
    }
}
static void wgStand(const Welt& w, int i, float x, float y) {  // in der Pause: wie weit ist wer
    for (int n = 0; n < PFADE; n++) {
        DrawTexturePro(tSymbol, sym(WG_SYMBOL[n]), {x + n * 92.f, y, 42, 42}, {}, 0, WHITE);
        viewText(TextFormat("%d", w.sp[i].pfad[size_t(n)]), x + n * 92.f + 48, y + 6, 32, WG_FARBE[n]);
    }
}

// ---------- Schadenszahlen ----------
int viewZahlen = 1;  // 0 nie, 1 in der Arena, 2 immer
struct WgZahl { int wen, art, t; float summe; V2 p; float hoch, seit, weicht = 0; };  // art: 0 normal, 1 geladen oder Spezial, 2 Brand und Nebenbei
static std::vector<WgZahl> wgZahlen;
static int wgPause = -1;  // Takt, in dem die Pause steht: Da stören die Zahlen hinter der Schrift
static void wgZaehlt(const Welt& w, const Ereignis& e) {
    if (!w.imDorf() && (!viewZahlen || (viewZahlen == 1 && !w.plan.arena))) return;  // an der Übungspuppe immer
    const int wen = int(e.nach.x), art = int(e.nach.z);
    for (auto& z : wgZahlen)  // kurz hintereinander auf denselben: Die Zahl wächst, statt dass es zehn werden. An den Puppen zählt jeder Schlag für sich
        if (!w.imDorf() && z.wen == wen && (z.art == 2) == (art == 2) && z.t < 24) {
            z.summe += e.wert, z.t = std::min(z.t, 4), z.p = e.pos, z.art = std::max(z.art == 2 ? 2 : z.art, art);
            return;
        }
    if (wgZahlen.size() >= 26) wgZahlen.erase(wgZahlen.begin());
    const auto& g = w.ge[size_t(std::clamp(wen, 0, MAX_GEGNER - 1))];
    wgZahlen.push_back({wen, art, 0, e.wert, e.pos, 2.f + 1.2f * g.dick, (zf() - .5f) * .8f});
}
static void wgZahlenBild(const Welt& w) {
    if (w.wahlZeit > 0 || wgPause == w.takt) return;
    struct Kasten { float x, y, b, h; };
    static std::vector<Kasten> da;
    da.clear();
    for (auto& z : wgZahlen) {
        const Vector2 m = bildOrt({z.p.x + z.seit, z.hoch + z.t * .022f, z.p.z}, kam);
        if (m.x < 20 || m.x > 1260 || m.y < 70 || m.y > 600) continue;
        const float hopp = z.t < 7 ? 1.35f - .05f * float(z.t) : 1.f, viel = std::min(1.3f, .85f + z.summe * .015f);
        const float ruhig = (z.art == 1 ? 37.f : z.art == 2 ? 23.f : 29.f) * viel, gr = ruhig * hopp;
        const std::string s = TextFormat("%d", int(std::lround(z.summe * 10)));
        Kasten k{m.x, m.y, MeasureTextEx(schrift, s.c_str(), ruhig, 0).x + 5, ruhig * .74f};
        for (int mal = 0; mal < 6; mal++) {  // steht dort schon eine, rückt diese darüber
            bool frei = true;
            for (auto& o : da)
                if (fabsf(o.x - k.x) < (o.b + k.b) / 2 && fabsf(o.y - k.y) < (o.h + k.h) / 2 - .5f) k.y = o.y - (o.h + k.h) / 2, frei = false;
            if (frei) break;
        }
        da.push_back(k);
        z.weicht = z.t < 2 ? k.y - m.y : z.weicht + (k.y - m.y - z.weicht) * .25f;  // rutscht weich, springt nicht
        const Color c = z.art == 1 ? Color{255, 222, 84, 255} : z.art == 2 ? Color{255, 170, 96, 255} : WHITE;
        viewText(s.c_str(), m.x, m.y + z.weicht - gr / 2, gr, mitA(c, std::min(1.f, (44 - float(z.t)) / 12.f)), 1);
    }
}

// ---------- Was man an der Figur sieht ----------
static float wgWaffe(const Welt& w, int i) { return w.kann(i, Kann::Groesser) ? 1.35f : 1.f; }
static void wgFigur(const Welt& w, int i, const Figur& f, Bild& b) {  // die Waffe wächst aus der Hand heraus
    const float s = wgWaffe(w, i);
    if (s == 1 || f.hand < 0) return;
    float* m = &b.jetzt[size_t(f.hand) * 12];
    const float h[3] = {f.k0.x, f.k0.y, f.k0.z};
    for (int z = 0; z < 3; z++) {
        for (int k = 0; k < 3; k++) m[z * 4 + 3] += m[z * 4 + k] * h[k] * (1 - s);
        for (int k = 0; k < 3; k++) m[z * 4 + k] *= s;
    }
}
static void wgLeuchten(const Welt& w) {  // Seifenhülle, Schwertwelle
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.z == SZ::Blase || !p.huelle || p.kraftlauf || p.graebt) continue;
        const float y = heldOrt[i].y + .95f, puls = 1 + .03f * sinf(w.takt * .09f + i * 2);
        steht({p.pos.x, y, p.pos.z}, 2.15f * puls * p.gross, 0, zuv(5), mitA(SPF[i], .8f));
        steht({p.pos.x - .4f, y + .5f, p.pos.z}, .42f, 0, zuv(6), mitA(WHITE, .9f));
    }
    for (auto& s : w.gs)
        if (s.lebt && s.klinge) {  // eine Sichel, die durch alle hindurchfliegt
            const V2 r = norm(s.v), q{r.z, -r.x};
            const float da = std::min(1.f, float(s.ttl) / 8.f);
            for (int schicht = 0; schicht < 3; schicht++)
                for (int k = -5; k <= 5; k++) {
                    const float u = float(k) / 5, zur = u * u * .75f + schicht * .26f;
                    const V2 o = s.pos + q * (u * 1.15f) - r * zur;
                    steht({o.x, .85f, o.z}, (schicht ? .75f : .62f) * (1.15f - .55f * fabsf(u)), 0, zuv(6), mitA(schicht == 0 ? WHITE : schicht == 1 ? Color{255, 226, 120, 255} : Color{255, 160, 60, 255}, da * (.95f - .28f * schicht)));
                }
        }
}
static void wgTakt(const Welt& w) {
    for (auto& z : wgZahlen) z.t++;
    std::erase_if(wgZahlen, [](auto& z) { return z.t > 44; });
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (p.aktiv && p.z != SZ::Blase && w.erwacht(i) && (w.takt + i * 5) % 9 == 0)  // die erwachte Rüstung: Goldstaub steigt auf
            plus(FA::Funke, p.pos + V2{zf() - .5f, zf() - .5f} * .9f, .3f + zf() * .9f, .2f, 34, zf() < .3f ? WHITE : GOLDGELB, {0, .016f, 0});
        if (p.aktiv && p.wind > 0 && p.laeuft && p.z != SZ::Blase && w.takt % 3 == 0)  // Rückenwind: Striche hinter den Füßen
            plus(FA::Staub, p.pos - p.blick * .5f + V2{zf() - .5f, zf() - .5f} * .5f, .25f + zf() * .8f, .38f, 18, {214, 246, 255, 230}, {p.blick.x * -.03f, .005f, p.blick.z * -.03f}, zf() * 360);
    }
}
static bool wgEreignis(const Welt& w, const Ereignis& e) {
    if (e.art == EA::Zahl) return wgZaehlt(w, e), true;
    if (e.art == EA::GoldPrallt)  // die erwachte Rüstung
        return plus(FA::Ring, e.pos, .9f, 1.3f, 14, WHITE), ringsum(FA::Funke, e.pos, 1.f, 8, .35f, 20, GOLDGELB, .09f, .05f), true;
    if (e.art == EA::GoldFunke) {
        plus(FA::Ring, e.pos, .07f, 4.f, 30, GOLDGELB), plus(FA::Funke, e.pos, .9f, 4.4f, 20, GOLDGELB), ringsum(FA::Stern, e.pos, .7f, 18, .6f, 48, WHITE, .08f, .1f);
        worte.push_back({"Goldfunke!", e.pos, 0, GOLDGELB});
        return true;
    }
    if (e.art != EA::Pfad) return false;
    const int i = std::clamp(int(e.wert), 0, 3);
    const auto& p = w.sp[i];
    const float r = e.nach.z;
    const Color c = e.el == El::Kein ? Color{255, 214, 110, 255} : farbe(e.el);
    switch (Kann(int(e.nach.x))) {
        case Kann::Dritter:
            plus(FA::Funke, e.pos + p.blick * .7f, .9f, 1.5f, 10, WHITE);
            if (p.held == Held::Schnitzer) plus(FA::Ring, e.pos, .07f, r, 16, c), ringsum(FA::Staub, e.pos, .15f, 10, .5f, 20, {222, 190, 146, 240}, .1f, .04f);
            break;
        case Kann::Meister:
            plus(FA::Ring, e.pos, .07f, r, 20, c), plus(FA::Ring, e.pos, .5f, r * .8f, 16, WHITE), plus(FA::Funke, e.pos, .8f, 4.2f, 12, c);
            ringsum(FA::Staub, e.pos, .2f, 18, .7f, 26, {255, 246, 222, 240}, .17f, .03f), ringsum(FA::Stern, e.pos, .5f, 8, .5f, 30, WHITE, .12f, .07f);
            wackel = std::max(wackel, .55f);
            break;
        case Kann::Rueckenwind:
            for (float s : {.35f, .7f, 1.f}) plus(FA::Ring, e.pos, .1f, r * s, 22 + 8 * s, {190, 240, 255, 210});
            for (auto& q : w.sp)
                if (q.aktiv && q.wind > 0) ringsum(FA::Funke, q.pos, .5f, 7, .45f, 24, {190, 240, 255, 255}, .05f, .05f);
            break;
        case Kann::Echo:
            plus(FA::Ring, e.pos, .07f, r, 22, c), plus(FA::Ring, e.pos, .9f, r * .7f, 18, mitA(WHITE, .8f)), plus(FA::Funke, e.pos, .8f, 3.2f, 13, c);
            ringsum(FA::Funke, e.pos, .6f, 14, .55f, 24, c, .13f, .05f);
            worte.push_back({"Echo!", e.pos, 0, c});
            break;
        case Kann::Geschenkt:
            ringsum(FA::Stern, e.pos, .8f, 7, .5f, 34, WHITE, .05f, .09f);
            worte.push_back({"Geschenkt!", e.pos, 0, GOLDGELB});
            break;
        case Kann::Huelle:
            if (r > 0) plus(FA::Ring, e.pos, .8f, 1.4f, 18, SPF[i]), ringsum(FA::Funke, e.pos, .9f, 6, .35f, 20, WHITE, .03f, .04f);
            else {
                ringsum(FA::Funke, e.pos, .9f, 16, .5f, 24, SPF[i], .1f, .05f), plus(FA::Ring, e.pos, .8f, 2.2f, 14, WHITE);
                worte.push_back({"Plopp!", e.pos, 0, SPF[i]});
            }
            break;
        case Kann::Dornen:
            plus(FA::Funke, e.pos, .9f, 1.8f, 10, {170, 240, 120, 255}), ringsum(FA::Stern, e.pos, .9f, 6, .4f, 26, {190, 245, 130, 255}, .07f, .05f);
            break;
        case Kann::Goldherz:
            plus(FA::Ring, e.pos, .07f, 3.2f, 26, GOLDGELB), plus(FA::Funke, e.pos, .9f, 3.8f, 18, GOLDGELB), ringsum(FA::Stern, e.pos, .7f, 14, .55f, 44, WHITE, .07f, .09f);
            worte.push_back({"Goldherz!", e.pos, 0, GOLDGELB});
            break;
        default: break;
    }
    return true;
}
static void wgLeeren() { wgZahlen.clear(); }
