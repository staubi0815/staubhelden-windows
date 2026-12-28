// Die fünf Zeichen der Farbsprache (docs/FARBEN.md). Jedes hat Farbe, Form UND Bewegung. Nur von hier nehmen, nirgends eigene Farben mischen. Teil von view.cpp
//   …Boden: beim Malen des Bodens rufen · …Ton: Färbung für ein Bauteil, mit sigAn(lage, ton) · …Funken: einmal je Takt in den Effekten · …Schild: im flachen Bild obendrauf
static const Color SIG_GELB{255, 206, 48, 255};    // hier kannst du etwas tun
static const Color SIG_LEISE{232, 92, 78, 235};   // geh da nicht hin, zum Beispiel Glocken: ruhiger Rand, blinkt nie
static const Color SIG_ROT{240, 58, 46, 255};      // weg da, gleich knallt es
static const Color SIG_GRUEN{118, 236, 108, 255};  // jetzt draufhauen
static const Color SIG_GRAU{134, 152, 188, 255};   // geht gerade nicht
static const Color SIG_SAUM{54, 38, 30, 255};      // dunkler Saum, damit sich Gelb auch auf Sand abhebt
struct SigTon {
    Color c = WHITE;
    float s = 0;  // so stark deckt die Farbe
};
static void sigAn(Lage& l, SigTon t) {
    if (t.s <= 0) return;
    l.ton[0] = float(t.c.r) / 255, l.ton[1] = float(t.c.g) / 255, l.ton[2] = float(t.c.b) / 255, l.ton[3] = t.s;
}
static Color sigHell(Color c, float a) { return c.a = (unsigned char)(255 * std::clamp(a, 0.f, 1.f)), c; }

// ---------- Gelb: hier kannst du etwas tun. Atmet einmal je Sekunde, wackelt kurz, Funken steigen auf. Höchstens drei zugleich ----------
static float sigAtem(float takt) { return .5f - .5f * cosf(takt * 2 * PI / 60); }
static float sigWackel(float takt) {  // alle anderthalb Sekunden ein kurzes Zittern, -1 bis 1
    const float t = fmodf(takt, 90);
    return t < 24 ? sinf(t * 1.3f) * (1 - t / 24) : 0;
}
static SigTon sigNutzenTon(float takt) { return {SIG_GELB, .42f + .4f * sigAtem(takt)}; }
static void sigNutzenBoden(V2 o, float r, float takt) {
    const float a = sigAtem(takt), g = r * (1 + .08f * a);
    kreis(o, .05f, g + .13f, SIG_SAUM, .42f, 0);
    kreis(o, .056f, g, SIG_GELB, .22f, .2f + .25f * a);
}
static void sigBaldBoden(V2 o, float r) { kreis(o, .05f, r, sigHell(SIG_GELB, .55f), .1f, .06f); }  // kommt gleich: steht still und bleibt blass
static void sigNutzenFunken(V2 o, float r, float hoch, int takt) {
    if (takt % 7 == 0) {
        const float w = zf() * 6.2832f;
        plus(FA::Funke, o + V2{sinf(w), cosf(w)} * (r * .8f), hoch * zf() * .5f, .42f, 46, {255, 232, 120, 255}, {0, .035f, 0});
    }
    if (takt % 60 == 0) plus(FA::Stern, o, hoch, .7f, 30, WHITE, {0, .02f, 0});
}
// ---------- Rot: gleich knallt es. Blinkt immer schneller und bläht sich auf. rest: Takte bis zum Knall ----------
static SigTon sigKnalltTon(float rest) {
    const float je = std::clamp(rest / 5, 4.f, 26.f);  // so lang ist ein Blinken
    return {SIG_ROT, fmodf(std::max(0.f, rest), je) < je / 2 ? .75f : .1f};
}
static float sigKnalltGross(float rest) { return 1 + .28f * std::clamp(1 - rest / 90, 0.f, 1.f) + (sigKnalltTon(rest).s > .5f ? .05f : 0); }
static void sigKnalltFunken(V2 o, float hoch, int takt) {  // die Zündschnur sprüht
    if (takt % 3 == 0) plus(FA::Funke, o, hoch, .3f, 14, {255, 220, 120, 255}, {zf() * .1f - .05f, .05f, zf() * .1f - .05f});
}
// ---------- Grün: jetzt draufhauen. Der Ring hüpft, Sterne kreisen um den Kopf ----------
static SigTon sigOffenTon(float takt) { return {SIG_GRUEN, .12f + .14f * fabsf(sinf(takt * .12f))}; }
static void sigOffenBoden(V2 o, float r, float takt) {
    const float h = fabsf(sinf(takt * .12f));
    kreis(o, .05f, r * (1 + .1f * h) + .12f, SIG_SAUM, .34f, 0);
    kreis(o, .056f, r * (1 + .1f * h), SIG_GRUEN, .22f, .12f);
}
static void sigOffenSterne(V2 o, float hoch, float r, float takt) {
    for (int k = 0; k < 5; k++) {
        const float w = takt * .06f + float(k) * 2 * PI / 5;
        const Vector2 m = bildOrt({o.x + r * sinf(w), hoch + .16f * sinf(takt * .2f + float(k) * 2), o.z + r * .8f * cosf(w)}, kam);
        const float g = 46 + 10 * cosf(w), y = m.y - 8 * fabsf(sinf(takt * .12f));
        DrawTexturePro(tZeichen, zei(3), {m.x, y, g + 10, g + 10}, {(g + 10) / 2, (g + 10) / 2}, takt * 2, SIG_SAUM);
        DrawTexturePro(tZeichen, zei(3), {m.x, y, g, g}, {g / 2, g / 2}, takt * 2, k % 2 ? SIG_GRUEN : WHITE);
    }
}
// ---------- Grau-Blau: geht gerade nicht. Steht still: Platten rund um die Füße, der Körper stumpf wie Metall. prall: gerade abgeprallt, 1 bis 0 ----------
static SigTon sigPanzerTon(float prall = 0) { return {prall > 0 ? Color{226, 234, 250, 255} : SIG_GRAU, .34f + .3f * prall}; }
static void sigPanzerBoden(V2 o, float r) {
    constexpr int N = 8;
    for (int k = 0; k < N; k++) {
        const float a = (float(k) + .1f) * 2 * PI / N, b = (float(k) + .9f) * 2 * PI / N;
        for (int s = 0; s < 3; s++) {
            const float u = a + (b - a) * float(s) / 3, v = a + (b - a) * float(s + 1) / 3;
            for (int z = 0; z < 2; z++) {
                const float i = r + (z ? .06f : 0.f), q = r + (z ? .3f : .38f);
                const Color c = z ? SIG_GRAU : SIG_SAUM;
                rlColor4ub(c.r, c.g, c.b, 235);
                for (V2 p : {V2{sinf(u) * i, cosf(u) * i}, V2{sinf(u) * q, cosf(u) * q}, V2{sinf(v) * q, cosf(v) * q}, V2{sinf(v) * i, cosf(v) * i}})
                    rlTexCoord2f(6.5f / 8, .5f), rlVertex3f(o.x + p.x, .05f + .004f * float(z), o.z + p.z);
            }
        }
    }
}
static void sigPanzerSchild(V2 o, float hoch, float prall, float ab = 170) {  // beim Abprallen blitzt über ihm kurz ein Schild auf
    if (prall <= 0) return;
    const Vector2 m = bildOrt({o.x, hoch, o.z}, kam);
    const float g = 30 + 12 * prall, y = std::clamp(m.y, ab, 600.f);
    for (int z = 0; z < 2; z++) {
        const float q = g + (z ? 0 : 6);
        const Color c = sigHell(z ? SIG_GRAU : SIG_SAUM, prall * 2.5f);
        DrawRectangleRounded({m.x - q * .8f, y - q, q * 1.6f, q * 1.15f}, .25f, 6, c);
        DrawTriangle({m.x - q * .8f, y + q * .05f}, {m.x, y + q * 1.05f}, {m.x + q * .8f, y + q * .05f}, c);
    }
    DrawRectangleRounded({m.x - 4, y - g * .75f, 8, g * 1.3f}, 1, 4, sigHell({214, 224, 244, 255}, prall * 2.5f));
}
