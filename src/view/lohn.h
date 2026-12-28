// Der Lohn für das Finale: Wolkenflügel am Rücken, Nimbus am Himmel, wenn jemand pfeift, und das Denkmal im Dorf. Teil von view.cpp, Regeln in src/sim/lohn.cpp
#pragma once
constexpr float LO_NACH_RECHTS = PI / 2;
static std::array<float, 4> lohnAuf{};  // so weit sind die Flügel gerade auf
static void lohnFluegel(V2 p, float y, V2 blick, float auf, float T, float gr = .95f) {
    if (auf < .03f) return;
    const float dreh = atan2f(blick.x, blick.z), schlag = .16f * sinf(T * .16f);
    const V2 q{cosf(dreh), -sinf(dreh)}, m = p - blick * .3f;
    for (float s : {-1.f, 1.f}) {
        auto& l = stelle(T_LO_FLUEGEL, m + q * (s * .12f), y + 1.2f, dreh, gr * auf, 0, WHITE, .12f);
        l.form[0] = s, l.form[3] = -s * (schlag - .5f + 1.1f * (1 - auf));
    }
}
// Von links nach rechts über alle hinweg, bei Takt 80 ist er genau über ihnen
static float lohnWalWeg(int t) { return t < 80 ? -36.f * (1 - t / 80.f) : 40.f * (t - 80) / 120.f; }
static void lohnBild(const Welt& w) {
    static int zuletzt = 0;
    const float T = w.takt, um = float(std::clamp(w.takt - zuletzt, 0, 4));  // läuft auch in der Pause nicht weiter
    zuletzt = w.takt;
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[size_t(i)];
        const bool an = p.aktiv && p.z == SZ::Luft && w.fliegtSacht(i, p.vorher.hoch);
        lohnAuf[size_t(i)] = w.takt < 2 ? 0 : std::clamp(lohnAuf[size_t(i)] + (an ? .14f : -.09f) * um, 0.f, 1.f);
        if (p.aktiv && p.z != SZ::Blase) lohnFluegel(p.pos, p.y, p.blick, lohnAuf[size_t(i)], T);
        if (an && w.takt % 7 == i) plus(FA::Funke, p.pos - p.blick * .5f, p.y + .7f, .22f, 24, WHITE);
    }
    if (!w.wal.t) return;
    const float x = lohnWalWeg(w.wal.t);
    auto& l = stelle(T_NI_GANZ_M, w.wal.ort + V2{x, 1.2f}, 4.2f + .5f * sinf(T * .06f), LO_NACH_RECHTS, 2.2f, .06f * sinf(T * .08f), WHITE, .08f);
    l.form[1] = 1 + .03f * sinf(T * .12f);
}
static void lohnTakt(const Welt& w) {
    if (!w.wal.t) return;
    const V2 o = w.wal.ort + V2{lohnWalWeg(w.wal.t), -2};  // hinter ihm regnet es Sternenstaub
    for (int n = 0; n < 2; n++) plus(FA::Stern, o + V2{-3 - 5 * zf(), (zf() - .5f) * 9}, 4.6f * zf() + .6f, .3f + .2f * zf(), 40, n ? GOLDGELB : NIWASSER);
}
static bool lohnEreignis(const Welt& w, const Ereignis& e) {
    if (e.art == EA::WalKommt) {
        melden("Nimbus kommt!", {150, 214, 255, 255}, 130);
        plus(FA::Ring, w.sp[size_t(std::clamp(int(e.wert), 0, 3))].pos, 1.4f, 5, 30, NIWASSER);
        return true;
    }
    if (e.art == EA::WalWirkt) {
        for (int n = 0; n < 3; n++) plus(FA::Ring, e.pos, .2f, 9.f + 6 * n, 34 + 8 * n, n == 1 ? WHITE : NIWASSER);
        for (int n = 0; n < 5; n++) ringsum(FA::Stern, e.pos, 2.f + 2.6f * n, 10, .5f, 46, n % 2 ? GOLDGELB : WHITE, .1f, .12f);
        return true;
    }
    return false;
}
// Vier goldene Helden auf dem Sockel: genau die, die zuerst bei Nimbus waren
static void lohnDenkmal(V2 o, float dreh, const std::array<int, 4>& held, float zeit) {
    static Bild b[4];
    static std::array<int, 4> war{-1, -1, -1, -1};
    const V2 q{cosf(dreh), -sinf(dreh)}, vor{sinf(dreh), cosf(dreh)};
    static const V2 PLATZ[4] = {{-.95f, .42f}, {-.47f, -.36f}, {.47f, -.36f}, {.95f, .42f}};  // zwei vorn, zwei eine Stufe höher
    stelle(T_LO_SOCKEL, o, 0, dreh, 1.15f), stelle(T_LO_SOCKEL, o - vor * .36f, .83f, dreh, .58f);
    for (int i = 0; i < 4; i++) {
        const int h = held[size_t(i)];
        if (h < 0 || h >= HELDEN) continue;
        auto& f = figurVon(h);
        if (war[size_t(i)] != h) b[i].anim = -1, war[size_t(i)] = h;
        pose(f, b[i], f.finde("Cheer"), 9 + 3.f * i, false);  // steht still, er ist ja aus Gold
        ein(f, b[i], o + q * PLATZ[i].x + vor * PLATZ[i].z, PLATZ[i].z > 0 ? 1.08f : 1.37f, vor, .7f, {255, 196, 70, 255}, .4f, 4).gold = GOLD_ALLE;
    }
    if (fmodf(zeit, .5f) < .017f) plus(FA::Funke, o + q * (2.4f * zf() - 1.2f), 1.4f + 1.1f * zf(), .3f, 26, WHITE);
}
