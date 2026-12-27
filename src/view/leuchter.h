// 4-5: Kronleuchter an Seilen über dem Knochenritter. Regeln: src/sim/leuchter.cpp. Wird nur von view.cpp eingebunden, nach ritter.h
constexpr float LEUCHTER_HOCH = 4.4f;
static float leuchterY(const Leuchter& q) {
    const float t = float(q.t);
    if (q.z == LZ_FAELLT) return LEUCHTER_HOCH + (.35f - LEUCHTER_HOCH) * std::min(1.f, t * t / 676);
    if (q.z == LZ_LIEGT) return .35f + .4f * expf(-t * .1f) * fabsf(cosf(t * .22f));
    if (q.z == LZ_STEIGT) return .35f + (LEUCHTER_HOCH - .35f) * std::min(1.f, t / 50);
    return LEUCHTER_HOCH;
}
static void seilStueck(Vector3 a, Vector3 b, SigTon t) {
    const float dx = b.x - a.x, dz = b.z - a.z, flach = sqrtf(dx * dx + dz * dz), h = b.y - a.y, l = sqrtf(flach * flach + h * h);
    if (l < .05f) return;
    auto& s = stelle(T_WURZELSEIL, {(a.x + b.x) * .5f, (a.z + b.z) * .5f}, (a.y + b.y) * .5f, flach > .01f ? atan2f(dx, dz) : 0, 1, -atan2f(h, flach), Color{236, 204, 150, 255}, .55f);
    s.form[0] = s.form[1] = t.s > 0 ? 1.5f : 1.1f, s.form[2] = l;
    sigAn(s, t);
}
static bool leuchterDa(const Welt& w) { return riDa(w) && w.zielArt() == ZM::Voll && w.boss.z != BZ::Befreit; }
static void kerzenRegen(const Welt& w);
static void leuchterBild(const Welt& w) {
    if (!leuchterDa(w)) return;
    const float T = float(w.takt);
    kerzenRegen(w);
    for (int k = 0; k < int(w.ritter.leuchter.size()); k++) {
        const auto& q = w.ritter.leuchter[size_t(k)];
        const bool haengt = q.z == LZ_HAENGT, reif = haengt && w.aufgabe() == ZS::Leuchter && w.leuchterReif(k);
        const float y = leuchterY(q), schwingt = q.z == LZ_LIEGT ? 0 : (.05f + (q.riss > 0 ? .1f : 0)) * sinf(T * .06f + float(k) * 2) + (reif ? .07f * sigWackel(T) : 0);
        const V2 o = q.ort + V2{schwingt * 1.5f, 0};
        const SigTon t = haengt ? zielTon(w, q.haken) : SigTon{};
        // Rad mit sechs Kerzen
        auto& rad = stelle(T_RAD, o, y, T * .002f + float(k), 3.1f, schwingt, {196, 148, 92, 255}, .25f);
        rad.form[3] = PI / 2, rad.form[0] = 1.3f;
        for (int n = 0; n < 6; n++) {
            const float a = float(n) * PI / 3 + T * .002f + float(k);
            const V2 p = o + V2{sinf(a), cosf(a)} * 1.42f;
            stelle(T_LEUCHTERKERZE, p, y + .1f, a, .17f);
            if (q.z != LZ_LIEGT || q.t < 20) flammeBild(p, y + .8f, .34f, T + float(n * 9 + k * 5), 1);
        }
        leuchte(q.ort + V2{0, .4f}, 7, haengt ? .55f : .3f);
        if (q.z != LZ_LIEGT)
            for (int n = 0; n < 3; n++) {
                const float a = float(n) * 2 * PI / 3;
                seilStueck({o.x + 1.3f * sinf(a), y + .1f, o.z + 1.3f * cosf(a)}, {o.x, y + 1.7f, q.ort.z}, {});
            }
        if (haengt || q.z == LZ_STEIGT) seilStueck({o.x, y + 1.7f, q.ort.z}, {q.ort.x, 9.5f, q.ort.z}, {});
        // Haken an der Wand. Von dort läuft das Seil schräg hinauf, dort haut man es durch
        stelle(T_SEILPFOSTEN, q.haken + V2{0, -.35f}, 0, 0, .8f);
        const Vector3 oben{o.x, y + 1.7f, q.ort.z}, fest{q.haken.x, 1.75f, q.haken.z};  // bis zum Knoten über dem Rad, damit man sieht, was daran hängt
        if (haengt || q.z == LZ_STEIGT) {
            seilStueck(fest, oben, t), seilStueck({q.haken.x, .15f, q.haken.z}, fest, t);
            auto& kn = stelle(T_RAD, q.haken + V2{0, .05f}, 1.15f, 0, .95f + (t.s > 0 ? .1f * sigAtem(T) : 0), 0, {196, 148, 92, 255}, .3f);  // Seilrolle
            kn.form[0] = 3, kn.form[3] = 0, kn.ort[3] = PI / 2, sigAn(kn, t);
        } else {  // das lose Ende saust hinauf
            const float f = std::min(1.f, float(q.t + (q.z == LZ_LIEGT ? 26 : 0)) / 22);
            if (f < 1) seilStueck({fest.x + (oben.x - fest.x) * f, fest.y + (oben.y - fest.y) * f, fest.z + (oben.z - fest.z) * f}, oben, {});
        }
    }
}
static void kerzenRegen(const Welt& w) {  // die Kerzen, die beim Aufstampfen herunterfallen
    if (!leuchterDa(w) || w.boss.z != BZ::Angriff) return;
    for (auto& q : w.gf)
        if (q.lebt && q.form == GF::Kreis && q.von == w.boss.teil[0] && q.t < q.ansage && laenge(q.pos - w.ge[size_t(q.von)].pos) > .4f) {
            const float f = float(q.t) / float(q.ansage), y = 9 * (1 - f * f) + .1f;
            stelle(T_LEUCHTERKERZE, q.pos, y, float(q.t) * .1f, .3f, .5f * sinf(float(q.t) * .2f));
            flammeBild(q.pos, y + 1.1f, .45f, float(w.takt), 1);
        }
}
static void leuchterBoden(const Welt& w) {  // hier kracht es herunter
    if (!leuchterDa(w)) return;
    const float T = float(w.takt);
    for (int k = 0; k < int(w.ritter.leuchter.size()); k++) {
        const auto& q = w.ritter.leuchter[size_t(k)];
        kreis(q.ort, .045f, 1.7f, {40, 30, 62, 90}, .5f, .5f);
        if (q.z == LZ_FAELLT) kreis(q.ort, .06f, 2.9f, SIG_ROT, .12f, .25f);
        if (q.z != LZ_HAENGT || w.aufgabe() != ZS::Leuchter) continue;
        const bool reif = w.leuchterReif(k);
        for (int n = 0; n < 12; n++) {  // gestrichelter Kreis: hier soll er hin. Steht er drin, dreht er sich
            const float a = (float(n) + (reif ? T * .04f : 0)) * PI / 6, b = a + PI / 10;
            auto e = [](float x) { return V2{sinf(x), cosf(x)}; };
            viereck(q.ort + e(a) * 2.7f, q.ort + e(a) * 2.95f, q.ort + e(b) * 2.95f, q.ort + e(b) * 2.7f, .055f, sigHell(SIG_GELB, reif ? .95f : .5f));
        }
    }
}
struct Schildflug {  // sein Schild saust davon
    V2 p;
    float t = 99, seite = 1;
};
static Schildflug schildflug;
static void leuchterTaktBild(const Welt& w) {
    schildflug.t = riDa(w) ? std::min(99.f, schildflug.t + 1) : 99;
}
static void schildflugBild() {
    if (schildflug.t > 70) return;
    const float f = schildflug.t / 40, u = std::min(1.f, f), y = .3f + 6 * f * std::max(0.f, 1 - f);
    auto& l = stelle(T_RI_SCHILD, schildflug.p + V2{schildflug.seite * 3.4f * u, 1.2f * u}, y, 7 * u, schildflug.t > 56 ? 1.5f * (70 - schildflug.t) / 14 : 1.5f, 9 * u);
    l.form[3] = 0;
}
static bool leuchterEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const Color SPAN{238, 206, 150, 255};
    auto ruft = [&](const char* t, V2 p, Color c) { if (worte.size() < 5) worte.push_back({t, p, 0, c}); };
    switch (e.art) {
        case EA::RiSeil:
            ringsum(FA::Funke, o, 1.3f, 7, .3f, 22, SPAN, .07f, .08f);
            return true;
        case EA::RiSeilAb:
            for (int k = 0; k < 2; k++) ringsum(FA::Funke, o, 1.3f, 10, .4f, 30, k ? SPAN : WHITE, .09f + .04f * float(k), .1f);
            ruft("Ratsch!", o, GOLDGELB);
            return true;
        case EA::RiLeuchter:
            wackel = std::max(wackel, e.wert > 0 ? 1.f : .6f);
            for (int k = 0; k < 3; k++) plus(FA::Ring, o, .07f, 3.2f + 1.8f * float(k), 20 + 8 * float(k), k ? WHITE : GOLDGELB);
            ringsum(FA::Staub, o, .3f, 18, 1.3f, 40, {236, 224, 206, 255}, .13f, .04f), ringsum(FA::Funke, o, .8f, 14, .4f, 34, {255, 190, 90, 255}, .1f, .13f);
            if (e.wert > 0) schildflug = {o, 0, o.x > w.feldMitte().x ? -1.f : 1.f};
            else ruft("Rums! Daneben!", o, WHITE);
            return true;
        case EA::RiPose: {
            static const char* const T[3] = {"Seht her, wie ich glänze!", "Bin ich nicht prächtig?", "Applaus, bitte!"};
            ruft(T[w.boss.zahl % 3], o, {255, 226, 150, 255});
            ringsum(FA::Stern, o, 2.8f, 8, .4f, 40, GOLDGELB, .06f, .06f);
            return true;
        }
        default: return false;
    }
}
