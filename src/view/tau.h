// Tauziehen mit dem Baumriesen: Wurzelseil, Zeichen, Texte. Wird nur von view.cpp eingebunden.
static bool tauDa(const Welt& w) { return w.tauLaeuft() && !w.gewonnen; }
static float tauStraff = 0, tauSchnauf = 0;  // 1: das Seil ist gespannt. 1: er ist gerade außer Atem
static bool tauHaelt(const Welt& w, int i) { return tauDa(w) && w.tau.platz[i] >= 0; }
struct SeilOrt {
    V2 p;
    float y;
};
static SeilOrt tauOrt(const Welt& w, float u) {  // u: 0 an seiner Hand, 1 hinter dem letzten Griff
    const auto& g = w.ge[w.boss.vorn()];
    const float T = w.takt, zug = w.tau.zeigt - w.tau.zug;
    const V2 a = g.pos + V2{0, g.dick + 1.3f + .5f * w.tau.zeigt}, b{g.pos.x, w.tauPlatz(3).z + 1.3f + zug * 1.5f};
    const float raus = w.tau.z == TZ::Da ? std::min(1.f, w.tau.t / 34.f) : 1;
    int haelt = 0;
    for (int p : w.tau.platz) haelt = std::max(haelt, p + 1);
    const float hand = haelt ? 1.02f : .14f, bis = haelt ? (w.tauPlatz(haelt - 1).z - a.z) / (b.z - a.z) : .55f;
    float y = u < bis ? 1.5f + (hand - 1.5f) * u / bis : hand + (.12f - hand) * std::min(1.f, (u - bis) / .16f);
    y -= .3f * (1 - tauStraff) * sinf(PI * std::min(1.f, u / bis));
    y += (1 - raus) * 1.6f * sinf(PI * u);
    const float zittert = .035f * tauStraff * sinf(T * 1.3f + u * 17),
                schlaengelt = .22f * (1 - tauStraff) * sinf(u * 9);
    return {a + (b - a) * (u * raus) + V2{zittert + schlaengelt, 0}, std::max(.1f, y)};
}
static void tauBild(const Welt& w) {
    if (!tauDa(w)) return;
    const float spannt = w.tau.z == TZ::Stemmt ? 1.f : w.tau.z == TZ::Schnauft ? .55f : .1f;
    tauStraff += (spannt - tauStraff) * .15f;
    tauSchnauf += ((w.tau.z == TZ::Schnauft) - tauSchnauf) * .16f;
    constexpr int N = 12;
    for (int k = 0; k < N; k++) {
        const auto a = tauOrt(w, float(k) / N), b = tauOrt(w, float(k + 1) / N);
        const V2 d = b.p - a.p;
        const float flach = laenge(d), h = b.y - a.y, l = sqrtf(flach * flach + h * h);
        if (l < .05f) continue;
        auto& s = stelle(T_WURZELSEIL, (a.p + b.p) * .5f, (a.y + b.y) * .5f, atan2f(d.x, d.z), 1, -atan2f(h, flach),
                         Color{255, 214, 84, 255}, .3f * tauSchnauf);
        s.form[2] = l;
    }
    const auto m = tauOrt(w, .36f);
    stelle(T_SEILTUCH, m.p, m.y, .1f * sinf(w.takt * .2f), 1.15f, .12f * sinf(w.takt * .13f));
}
static void tauBoden(const Welt& w) {
    if (!tauDa(w)) return;
    for (int k = 0; k < 4; k++) {  // freie Griffe
        bool frei = k < w.spielerzahl();
        for (int p : w.tau.platz) frei &= p != k;
        if (frei) kreis(w.tauPlatz(k), .05f, .62f, {255, 226, 120, 255}, .14f + .1f * sinf(w.takt * .15f), .5f);
    }
}
static void tauEffekte(const Welt& w) {  // Erde fliegt unter den Füßen, er schnauft Wölkchen
    if (!tauDa(w)) return;
    const auto& g = w.ge[w.boss.vorn()];
    if (w.tau.z == TZ::Stemmt && w.takt % 7 == 0)
        for (int i = 0; i < 4; i++)
            if (w.tau.platz[i] >= 0)
                plus(FA::Staub, w.sp[i].pos + V2{zf() * .6f - .3f, -.3f}, .12f, .4f, 20, {196, 170, 136, 255},
                     {0, .012f, -.03f}, zf() * 360);
    if (w.tau.z == TZ::Stemmt && w.takt % 5 == 0)
        plus(FA::Funke, g.pos + V2{zf() * 5 - 2.5f, zf() * 2}, 4.6f, .4f, 60, {250, 160, 70, 255},
             {zf() * .06f - .03f, 0, .03f});
    if (w.tau.z == TZ::Schnauft && w.tau.t % 22 == 2)
        for (int s : {-1, 1})
            for (int k = 0; k < 3; k++)
                plus(FA::Staub, g.pos + V2{s * .5f, g.dick + .8f}, 1.9f, .7f, 32, {255, 250, 232, 255},
                     {s * (.05f + .02f * k), .012f, .03f}, zf() * 360);
}
static bool tauEreignis(const Welt& w, const Ereignis& e) {
    const Color GELB{255, 226, 120, 255}, GRUEN{170, 240, 140, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 30) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::TauDa:
            melden("Er wirft euch ein Seil zu! Alle anpacken: Y halten", GELB, 260);
            wackel = std::max(wackel, .6f);
            return true;
        case EA::TauPackt:
            plus(FA::Ring, e.pos, .5f, 1.3f, 16, GELB);
            return true;
        case EA::TauStemmt:
            wackel = std::max(wackel, .35f);
            if (e.wert < 2) melden("Festhalten! Erst ziehen, wenn er schnauft", GELB, 170);
            sagt("Hrrrgh!", e.pos + V2{-2.6f, 1}, {255, 170, 120, 255});
            return true;
        case EA::TauSchnauft:
            if (w.tau.runde < 2) melden("Er ist außer Puste: Zieht mit A, alle zugleich!", GRUEN, 150);
            sagt("Puh ...", e.pos + V2{-2.6f, 1}, WHITE);
            return true;
        case EA::TauRuck:
            ringsum(FA::Staub, e.pos, .15f, 5, .5f, 20, {206, 184, 150, 255}, .06f, .02f);
            wackel = std::max(wackel, .15f);
            return true;
        case EA::TauGemeinsam:
            wackel = std::max(wackel, .6f);
            ringsum(FA::Stern, e.pos, 1.2f, 12, .42f, 40, WHITE, .12f, .09f);
            plus(FA::Ring, e.pos, .1f, 4, 24, GELB);
            sagt(e.wert > 1 ? "Hau ruck!" : "Stark!", e.pos + V2{2.4f, 0}, GELB);
            return true;
        case EA::TauRutscht:
            ringsum(FA::Staub, e.pos, .1f, 8, .7f, 26, {206, 184, 150, 255}, .08f, .02f);
            sagt("Ausgerutscht!", e.pos, {255, 190, 150, 255});
            return true;
        case EA::TauGewonnen:
            wackel = 1;
            ringsum(FA::Staub, e.pos + V2{0, 1}, .3f, 22, 1.4f, 44, {216, 196, 164, 255}, .16f, .03f);
            ringsum(FA::Stern, e.pos + V2{0, 1}, 2, 18, .5f, 54, WHITE, .16f, .1f);
            melden("Plumps! Er sitzt auf dem Po. Jetzt drauf!", GELB, 200);
            return true;
        case EA::TauVerloren:
            wackel = std::max(wackel, .7f);
            melden("Das Seil ist weg! Er war stärker", {255, 180, 150, 255}, 180);
            return true;
        default:
            return false;
    }
}
