// Kraft-Sprint im Bild: Runa als Kreisel, Pimm als Lichtkugel, Finn rollt und schießt, Tamo tänzelt auf seinem Pfahl, hinter Klapper springen Knochen hoch
static const char* KF_NAME[HELDEN] = {"Wirbelwind!", "Zauberspur!", "Pfeilrolle!", "Rollendes Totem!", "Knochengraben!"};
constexpr float KF_STAMM = .62f;  // so dick ist der liegende Pfahl
static struct Knochen { V2 o, v; float t = 99, dreh = 0; } kfKnochen[24];
static size_t kfNaechster = 0;
static Color kfFarbe(const Spieler& p) { const El e = elementVon(p); return e == El::Kein ? Color{150, 200, 255, 255} : farbe(e); }
static bool kfPose(const Welt& w, int i, Figur& f, Bild& b) {
    const auto& p = w.sp[i];
    if (!p.kraftlauf || p.z != SZ::Rolle) return false;
    const float t = float(p.kraftlauf);
    if (p.held == Held::Ritter) {
        const int a = f.finde("2H_Melee_Attack_Spinning");
        const auto bild = [](float x) { return fmodf(x * 16.f / 11.f, 16.f); };  // schneller als der gewöhnliche Wirbel
        pose(f, b, a, bild(t), true, .6f);
        spur(f, a, p.pos, p.blick, .92f * (w.kann(i, Kann::Groesser) ? 1.35f : 1.f), std::max(0.f, t - 8), t, 1, {255, 196, 80, 255}, bild);
    } else if (p.held == Held::Schuetze)
        pose(f, b, f.finde("Rolle"), fmodf(t, 18), false, .6f);
    else if (p.held == Held::Schnitzer)
        pose(f, b, f.finde("Running_A"), t * 1.5f, true, .5f);
    else
        pose(f, b, f.finde("Jump_Idle"), t * .5f, true, .6f);
    return true;
}
// Pimm ist unterwegs nur ein Licht
static bool kfLicht(const Welt& w, int i) {
    const auto& p = w.sp[i];
    if (!p.kraftlauf || p.z != SZ::Rolle || p.held != Held::Magier) return false;
    heldOrt[i] = {p.pos.x, p.y, p.pos.z}, heldTakt[i] = w.takt;
    return true;
}
static float kfHoch(const Welt& w, int i) {  // Tamo steht oben auf dem Stamm und wippt
    const auto& p = w.sp[i];
    return p.kraftlauf && p.z == SZ::Rolle && p.held == Held::Schnitzer ? 2 * KF_STAMM * std::min(1.f, p.kraftlauf / 7.f) + .05f * fabsf(sinf(p.kraftlauf * .4f)) : 0;
}
// Tamos rollendes Totem: Voll aufgeladen liegt es schon vor ihm, dann rollt es quer geradeaus und zerfällt am Ende in Späne
static void rollTotem(V2 o, V2 r, float gross, float roll, float hoch, int sorte, float durch) {
    const float d = atan2f(r.x, r.z);
    auto& l = stelle(T_PFAHL, o + V2{r.z, -r.x} * (1.2f * gross), KF_STAMM * gross + hoch, d, 1.4f * gross, roll, pfahlFarbe(sorte), .12f);
    l.form[3] = PI / 2, l.durch = durch;
}
static void rollBild(const Welt& w) {
    for (auto& s : w.gs)
        if (s.lebt && s.rollt) {
            const float weg = w.w.k.roll_weit / TOTEM_ROLLT * 60 - s.ttl, auf = std::min(1.f, .5f + weg / 10);
            rollTotem(s.pos, norm(s.v), auf, weg * TOTEM_ROLLT / 60 / KF_STAMM, .07f * fabsf(sinf(weg * .35f)), w.pfahlArt(s.besitzer), std::max(0.f, 1 - s.ttl / 6.f) * .8f);
        }
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = w.sp[i];
        if (!p.aktiv || p.held != Held::Schnitzer || p.z != SZ::Frei) continue;
        if (const float voll = std::min(1.f, float(p.ladung - w.ladezeit(i)) / 14.f); voll > 0)
            rollTotem(p.pos + p.blick * 1.15f, p.blick, .75f * voll, .12f * sinf(w.takt * .25f), .35f * (1 - voll), w.pfahlArt(i), 0);
    }
}
static void kfTeile(const Welt& w) {
    for (auto& p : w.sp)
        if (p.aktiv && p.kraftlauf && p.z == SZ::Rolle && p.held == Held::Schnitzer) {
            const float d = atan2f(p.rolle.x, p.rolle.z), rein = std::min(1.f, p.kraftlauf / 7.f);
            auto& l = stelle(T_PFAHL, p.pos + V2{cosf(d), -sinf(d)} * (1.3f * rein), KF_STAMM * rein, d, 1.5f, p.kraftlauf * .3f);
            l.form[3] = PI / 2 * rein;
        }
    for (auto& k : kfKnochen)
        if (k.t < 46) {
            const float hoch = .1f + 3.6f * (k.t / 46) * (1 - k.t / 46) * 1.6f;
            stelle(T_KL_ARM, k.o + k.v * k.t, hoch, k.dreh + k.t * .3f, 1.35f * std::min(1.f, (46 - k.t) / 10), k.t * .25f);
        }
}
static void kfTakt(const Welt& w) {  // einmal je Takt
    for (auto& k : kfKnochen) k.t += 1;
    for (auto& s : w.gs)
        if (s.lebt && s.rollt) {
            const V2 r = norm(s.v), q{r.z, -r.x};
            if (w.takt % 2) plus(FA::Staub, s.pos + q * (zf() * 2 - 1) - r * .4f, .1f, .55f, 22, {222, 190, 146, 240}, {r.x * -.03f, .03f, r.z * -.03f}, zf() * 360);
            if (s.ttl == 2) ringsum(FA::Staub, s.pos, .5f, 12, .6f, 26, {214, 172, 120, 255}, .09f, .05f), ringsum(FA::Funke, s.pos, .6f, 8, .4f, 24, pfahlFarbe(w.pfahlArt(s.besitzer)), .08f, .06f);
        }
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || !p.kraftlauf || p.z != SZ::Rolle) continue;
        const V2 q{p.rolle.z, -p.rolle.x};
        if (p.held == Held::Ritter) {
            const float a = p.kraftlauf * .57f;
            plus(FA::Staub, p.pos + V2{sinf(a), cosf(a)} * 1.5f, .15f, .5f, 20, {255, 246, 222, 230}, {cosf(a) * .05f, .02f, -sinf(a) * .05f}, zf() * 360);
            if (w.takt % 2) plus(FA::Funke, p.pos + V2{sinf(a + PI), cosf(a + PI)} * 1.7f, .9f, .55f, 14, {255, 210, 100, 255}, {0, .02f, 0});
        } else if (p.held == Held::Magier) {
            const Color c = kfFarbe(p);
            plus(FA::Funke, p.pos, .9f, 2.4f, 9, c), plus(FA::Funke, p.pos, .9f, 1.2f, 12, WHITE);
            for (int n = 0; n < 4; n++) plus(FA::Funke, p.pos + q * (zf() - .5f) * 1.6f - p.rolle * zf() * .5f, .3f + zf() * 1.2f, .5f, 26, n % 2 ? c : WHITE, {0, .015f, 0});
        } else if (p.held == Held::Schnitzer && w.takt % 2) {
            plus(FA::Staub, p.pos + q * (zf() * 1.6f - .8f), .1f, .55f, 22, {222, 190, 146, 240}, {p.rolle.x * -.03f, .03f, p.rolle.z * -.03f}, zf() * 360);
        } else if (p.held == Held::Schuetze && w.takt % 3 == 0)
            plus(FA::Staub, p.pos, .12f, .45f, 18, {255, 250, 232, 255}, {0, .01f, 0}, zf() * 360);
    }
}
static int kfSteht[4] = {-999, -999, -999, -999};  // seit wann der Hinweis da steht
static bool kfEreignis(const Welt& w, const Ereignis& e) {
    if (e.art != EA::KraftLauf) return false;
    const int i = std::clamp(int(e.wert), 0, 3), was = int(e.nach.x);
    const auto& p = w.sp[i];
    if (was == 0) {
        if (w.takt < kfSteht[i] || w.takt > kfSteht[i] + 70) worte.push_back({KF_NAME[int(p.held)], e.pos, 0, GOLDGELB});  // steht der Hinweis noch da, reicht der
        const Color c = p.held == Held::Magier ? kfFarbe(p) : Color{255, 226, 130, 255};
        plus(FA::Ring, e.pos, .07f, 2.f, 18, c), plus(FA::Funke, e.pos, .9f, 2.8f, 11, WHITE), ringsum(FA::Funke, e.pos, .7f, 12, .5f, 22, c, .13f, .05f);
        wackel = std::max(wackel, .3f);
    } else if (was == 1) {  // ein Knochen links, einer rechts
        for (float s : {-1.f, 1.f}) kfKnochen[kfNaechster++ % 24] = {e.pos + V2{p.rolle.z, -p.rolle.x} * (.35f * s), V2{p.rolle.z, -p.rolle.x} * (.018f * s), 0, zf() * 6.28f};
        ringsum(FA::Staub, e.pos, .2f, 9, .5f, 24, {190, 140, 100, 255}, .06f, .11f), plus(FA::Ring, e.pos, .07f, e.nach.z, 14, {150, 244, 238, 255});
    } else
        plus(FA::Ring, e.pos, .07f, 1.7f, 16, p.held == Held::Magier ? kfFarbe(p) : WHITE), ringsum(FA::Staub, e.pos, .2f, 10, .5f, 22, {255, 246, 226, 255}, .08f, .03f);
    return true;
}
static void kfHinweis(const Welt& w, const Ereignis& e) {  // „R: Wirbelwind!" beim Aufladen, je Held nur die ersten Male
    static std::array<int, HELDEN> oft{};
    const int i = std::clamp(int(e.wert), 0, 3);
    const auto& p = w.sp[i];
    if (p.computer || !w.darfKraftlauf(i) || oft[size_t(p.held)] >= 4) return;
    oft[size_t(p.held)]++;
    kfSteht[i] = w.takt;
    static const char* MIT_R[HELDEN] = {"R: Wirbelwind!", "R: Zauberspur!", "R: Pfeilrolle!", "R: Rollendes Totem!", "R: Knochengraben!"};
    static const char* QUER[HELDEN] = {"links: Wirbelwind!", "links: Zauberspur!", "links: Pfeilrolle!", "links: Rollendes Totem!", "links: Knochengraben!"};
    worte.push_back({(viewArt[i] == 2 ? QUER : MIT_R)[int(p.held)], e.pos, 0, GOLDGELB});
}
static void kfLeeren() {
    for (auto& k : kfKnochen) k.t = 99;
    for (auto& t : kfSteht) t = -999;
}
