// Ansturm: Staub am Rand, bevor sie kommen, die Sperren am Weg und der große Countdown. Regeln in src/sim/ansturm.cpp. Nur für view.cpp
struct Vorbote {  // hier kommen sie gleich herein
    V2 ort;
    int seite = 0;
    float t = 0;
};
static std::array<Vorbote, 2> anVor;
static float anLos = 0, anWeiter = 0, anMal = 0;  // so lange steht noch „Los!" und der Pfeil „Weiter". anMal: seit wann die Zahl dasteht
static int anZahl = 0;
static V2 anPfeil;
static void zahlMalen(int z);
static void anLeeren() { anVor = {}, anLos = anWeiter = anMal = 0, anZahl = 0; }
static bool anMeer = false;  // hinter diesem Platz liegt das Meer
static float anHopp(const Gegner& g) {  // im Einlaufen ein Satz über Zaun oder Sperre
    if (!g.kommt || g.dauer <= 1) return 0;
    const float weg = laenge(g.nach - g.von), x = weg * float(g.kommt) / float(g.dauer) - (weg - 2.4f);
    if (anMeer && x <= -1.3f && g.nach.z > g.von.z + 2) return -.75f * std::min(1.f, (-1.3f - x) * 1.2f);  // bis zur Brust im Wasser
    return std::fabs(x) < 1.3f ? 1.25f * (1 - x * x / 1.69f) : 0;
}
struct Riegel {
    int was;
    float breit, gross, hoch;  // so breit ist ein Stück, so groß wird es gemalt, so weit steht es über dem Boden
    Color ton;
    float ts;
    int zweites;               // jedes dritte Stück sieht anders aus
    Color staub;
};
static Riegel anRiegel(const Welt& w, V2 o) {
    const auto& p = w.plan;
    if (p.aufTisch(o.x)) return {T_KU_Z2, 1.5f, 2.3f, .05f, WHITE, 0, T_KU_Z4, {255, 236, 170, 255}};  // T_LO_KAESE ist der riesige Käse aus S-3
    if (p.wolke) return {T_DF_WOLKE, 1.5f, .62f, .1f, {128, 124, 168, 255}, .45f, T_DF_WOLKE, {200, 196, 230, 255}};
    if (p.hoehle) return {T_HL_DRUSE1, 1.3f, 1.2f, 0, WHITE, 0, T_HL_DRUSE2, {186, 170, 226, 255}};
    if (p.moor) return {T_MO_STUMPF, 1.3f, 1.1f, 0, WHITE, 0, T_MO_FARN, {150, 176, 120, 255}};
    if (p.pyramide) return {T_GL_STEIN, 1.3f, 1.1f, 0, {236, 200, 140, 255}, .5f, T_GL_STEIN, SANDHELL};
    if (p.burg) return {T_LZ_SCHRANKE, 1.6f, 1, 0, WHITE, 0, T_LZ_SCHRANKE, {206, 200, 214, 255}};
    if (p.glut) return {T_GL_FELS, 1.4f, .8f, 0, WHITE, 0, T_GL_FELS, {176, 144, 122, 255}};
    if (p.wueste) return {T_WU_KAKTUS1, 1.3f, 1, 0, WHITE, 0, T_WU_FELS1, SANDHELL};
    if (p.strand) return {T_ROLLFASS, 1.25f, 1, .55f, WHITE, 0, T_ROLLFASS, SANDHELL};
    if (o.x > p.schneeAb) return {T_EISBLOCK, 1.35f, 1, 0, WHITE, 0, T_SCHNEEHAUFEN, {236, 246, 255, 255}};
    if (o.x > p.waldAb) return {T_GEBUESCH, 1.5f, .6f, 0, WHITE, 0, T_GEBUESCH, {170, 200, 120, 255}};
    return {T_STAMMQUER, 1.5f, .8f, 0, WHITE, 0, T_HEU, {206, 184, 150, 255}};
}
static void sperrenBild(const Welt& w) {
    if (!w.sperre || (w.kampf < 0 && w.kampfZahl < 1)) return;
    for (size_t l = 0; l < w.luecken.size(); l++) {
        const auto& q = w.luecken[l];
        const bool quer = q.seite >= 2;
        const V2 m = w.lueckeOrt(q, 1.05f), z = quer ? V2{1, 0} : V2{0, 1};
        const auto r = anRiegel(w, m);
        const float lang = q.bis - q.von;
        const int n = std::max(1, int(std::lround(lang / r.breit)));
        for (int k = 0; k < n; k++) {
            const float s = (float(k) + .5f) / float(n) - .5f;
            const V2 o = m + z * (s * lang);
            const uint32_t h = uint32_t(k * 7 + int(l) * 13 + 3);
            const float zu = std::clamp((float(w.sperre) - float(h % 5) * 1.6f) / 14.f, 0.f, 1.f), weg = std::clamp((float(w.sperreAuf) - float(h % 7)) / 16.f, 0.f, 1.f);
            const float da = zu < 1 ? 1.12f * zu * (1.9f - zu) : 1, hoch = std::min(da, 1.12f) * (1 - weg * weg) * (q.seite == 3 ? .72f : 1.f);  // vorn niedriger, damit niemand dahinter verschwindet
            if (hoch < .03f) continue;
            auto& a = stelle(h % 3 ? r.was : r.zweites, o, r.hoch * hoch, quer ? 0 : PI / 2, r.gross * (.94f + .03f * float(h % 5)), 0, r.ton, r.ts);
            a.form[1] = hoch, a.form[3] = r.was == T_LZ_SCHRANKE ? 0 : .05f * (float(h % 3) - 1);
        }
    }
}
static void ansturmTakt(const Welt& w) {
    anMeer = w.vomMeer();
    for (auto& v : anVor)
        if (v.t > 0) {
            v.t--;
            if (w.takt % 3) continue;
            const V2 n = w.raus(v.seite), q{n.z, n.x};
            if (v.seite == 2 && w.vomMeer()) {  // im Wasser sprudelt es
                const V2 o = v.ort + n * (.8f + 1.8f * zf()) + q * (6 * zf() - 3);
                plus(FA::Staub, o, .1f, .8f + .7f * zf(), 34, SCHAUM, {0, .05f + .04f * zf(), .01f}, zf() * 360), plus(FA::Ring, o, .06f, 1.1f, 26, SCHAUM);
                continue;
            }
            const Color f = anRiegel(w, v.ort).staub;
            plus(FA::Staub, v.ort + n * (1.2f + 1.6f * zf()) + q * (5 * zf() - 2.5f), .2f + .4f * zf(), 1.5f + zf(), 40, f, {-n.x * .02f, .02f + .02f * zf(), -n.z * .02f}, zf() * 360);
        }
    if (anLos > 0) anLos--;
    if (anWeiter > 0 && (w.kampf >= 0 || w.gewonnen)) anWeiter = 0;
    if (anWeiter > 0) anWeiter--;
    if (const int z = w.countdown(); z != anZahl) anZahl = z, anMal = 0, w.arenaDa() ? zahlMalen(z) : void();
    anMal++;
}
static bool ansturmEreignis(const Welt& w, const Ereignis& e) {
    switch (e.art) {
        case EA::SchubWarnt:
            anVor[size_t(e.nach.z)] = {e.pos, int(e.nach.x), 115};
            if (e.wert > 0 && w.arenaDa() && !e.nach.z) melden("Der letzte Ansturm!", WHITE, 150), wackel = std::max(wackel, .35f);
            return true;
        case EA::Drin:
            if (w.vomMeer() && e.pos.z < w.feldMitte().z - w.feldHalb().z + 1.6f) return ringsum(FA::Staub, e.pos, .3f, 7, .7f, 26, SCHAUM, .07f, .08f), true;
            ringsum(FA::Staub, e.pos, .15f, 5, .55f, 20, anRiegel(w, e.pos).staub, .05f, .02f); return true;
        case EA::Countdown:
            if (!e.wert) anLos = 45;
            return true;
        case EA::SperreZu:
        case EA::SperreAuf: {
            const bool auf = e.art == EA::SperreAuf;
            wackel = std::max(wackel, auf ? .2f : .4f);
            for (auto& l : w.luecken) {
                const V2 m = w.lueckeOrt(l, 1.f), z = l.seite >= 2 ? V2{1, 0} : V2{0, 1};
                for (float t = (l.von - l.bis) * .5f; t < (l.bis - l.von) * .5f; t += 1.1f) plus(FA::Staub, m + z * t, .25f, 1.3f, 34, anRiegel(w, m).staub, {0, .03f, 0}, zf() * 360);
            }
            if (auf && !w.gewonnen) anPfeil = e.pos, anWeiter = 260;
            return true;
        }
        default: return false;
    }
}
static void anSpitze(Vector2 m, float a, float gr, Color f) {  // dicker Pfeil mit dunklem Rand
    for (int k = 0; k < 2; k++) {
        const float g = k ? gr : gr * 1.3f, c = cosf(a), s = sinf(a);
        auto p = [&](float x, float y) { return Vector2{m.x + (x * c - y * s) * g, m.y + (x * s + y * c) * g}; };
        const Color t = k ? f : mitA({40, 30, 60, 255}, f.a / 255.f);
        DrawTriangle(p(1, 0), p(-.1f, -.95f), p(-.1f, .95f), t);
        DrawTriangle(p(0, .42f), p(0, -.42f), p(-.9f, -.42f), t), DrawTriangle(p(0, .42f), p(-.9f, -.42f), p(-.9f, .42f), t);
    }
}
static void ansturmZeichen(const Welt& w) {
    for (auto& v : anVor)
        if (v.t > 0) {  // liegt die Stelle außerhalb oder knapp am Rand: ein roter Pfeil dorthin, Rot ist Gefahr
            const V2 a = v.ort + w.raus(v.seite) * 1.5f;
            const Vector2 b = bildOrt({a.x, .8f, a.z}, kam);
            Vector2 m{std::clamp(b.x, 60.f, 1220.f), std::clamp(b.y, 126.f, 540.f)};
            if (anLos > 0 && m.y < 320 && std::fabs(m.x - 640) < 250) m.x = m.x < 640 ? 390 : 890;  // neben „Los!“, nicht darauf
            if (std::fabs(b.x - m.x) + std::fabs(b.y - m.y) > 12) anSpitze(m, atan2f(b.y - m.y, b.x - m.x), 34 + 5 * sinf(w.takt * .25f), mitA({255, 66, 52, 255}, v.t / 15.f));
        }
    if (anWeiter > 0) {
        const V2 n = w.luecken.empty() ? V2{1, 0} : w.raus(w.luecken[size_t(std::clamp(w.sperreVorn, 0, int(w.luecken.size()) - 1))].seite);
        const Vector2 b = bildOrt({anPfeil.x, 1.2f, anPfeil.z}, kam), c = bildOrt({anPfeil.x + n.x, 1.2f, anPfeil.z + n.z}, kam);
        const float wipp = 9 * sinf(w.takt * .13f), a = atan2f(c.y - b.y, c.x - b.x);
        const Vector2 m{std::clamp(b.x, 90.f, 1190.f) + cosf(a) * wipp, std::clamp(b.y, 190.f, 520.f) + sinf(a) * wipp};
        anSpitze(m, a, 42 + 4 * sinf(w.takt * PI / 30), mitA(GOLDGELB, anWeiter / 25.f));  // Gelb: hier geht etwas, einmal je Sekunde
        viewText("Weiter!", std::clamp(m.x, 90.f, 1190.f), m.y - 92, 38, mitA(WHITE, anWeiter / 25.f), 1);
    }
}
// Vor jeder Welle: 5 4 3 2 1 Los! Groß genug für das Sofa und über der Bildmitte. Steht jemand dahinter, scheint er durch
static RenderTexture2D anZettel{};
static void zahlMalen(int z) {  // Zahl und Rand erst auf einen Zettel, sonst sähe man durch die Zahl den Rand
    const char* t = z ? TextFormat("%d", z) : "Los!";
    const float gr = z ? 380 : 230, o = gr * .034f;
    const Vector2 m = MeasureTextEx(schriftGross, t, gr, 0), p{256 - m.x / 2, 192 - m.y / 2};
    if (!anZettel.id) anZettel = LoadRenderTexture(512, 384), SetTextureFilter(anZettel.texture, TEXTURE_FILTER_BILINEAR);
    BeginTextureMode(anZettel);
    ClearBackground(BLANK);
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD, RL_FUNC_ADD);  // sonst werden die Kanten löchrig
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    for (int k = 0; k < 12; k++) DrawTextEx(schriftGross, t, {p.x + o * cosf(float(k) * PI / 6), p.y + o * sinf(float(k) * PI / 6) + (k < 7 ? o * .4f : 0)}, gr, 0, {40, 30, 60, 255});
    DrawTextEx(schriftGross, t, p, gr, 0, z ? Color{255, 246, 200, 255} : Color{176, 255, 160, 255});
    EndBlendMode();
    EndTextureMode();
}
static bool countdownBild(const Welt& w) {
    const int z = w.countdown();
    if ((!z && anLos <= 0) || w.wahlZeit || w.gewonnen || !w.arenaDa() || !anZettel.id) return false;
    const float neu = z ? anMal : 45 - anLos, auf = neu < 14 ? 1.3f - .3f * sinf(neu / 14 * PI / 2) + .06f * sinf(neu / 14 * PI) : 1;
    bool davor = false;
    for (auto& p : w.sp)
        if (p.aktiv)
            if (const Vector2 b = bildOrt({p.pos.x, .8f, p.pos.z}, kam); std::fabs(b.x - 640) < 130 && b.y < 345) davor = true;
    static float klar = .92f;
    klar += ((davor ? .55f : .92f) - klar) * .12f;
    const float b = 512 * auf, h = 384 * auf;
    DrawTexturePro(anZettel.texture, {0, 0, 512, -384}, {640 - b / 2, 184 - h / 2, b, h}, {}, 0, mitA(WHITE, klar * (z ? 1 : std::min(1.f, anLos / 14.f))));
    if (z && banner[0])  // unter den Figuren, die in der Mitte stehen
        viewText(banner, 640, 462, 46, {255, 244, 190, 255}, 1);
    if (z && banner2[0]) viewText(banner2, 640, 510, 30, WHITE, 1);
    return true;
}
