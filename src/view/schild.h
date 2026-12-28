// Der goldene Schild vor der großen Attacke: eine Blase um Boss oder starken Gegner. Danach ist er außer Atem. Regeln: bossSchild. Teil von view.cpp
static float sdDa = 0, sdBlitz = 0;  // so weit steht er schon, und so hell blitzt er nach einem Treffer
static int sdWort = 0;
static bool sdErklaert = false;
static const Color SDGOLD{255, 214, 96, 255};
static void sdLeeren() { sdDa = sdBlitz = 0, sdWort = 0; }
static float sdGross(const Welt& w, const Gegner& g) {  // Durchmesser der Blase
    switch (w.boss.art) {
        case BA::Drache: return 8.6f;
        case BA::Schuettelbaum: return 5.4f;
        case BA::Baumriese: return 7.2f;
        case BA::Brummelyeti: return 5.6f;
        case BA::Rasselina: return 5.4f;
        case BA::Knarz: return 5;
        case BA::Staubkoenig: return 5.6f;
        case BA::Einsiedler: return 5.4f;
        case BA::Wichtelturm: return 5;
        default: return 3.2f + 1.7f * g.dick;
    }
}
static bool sdZwei(BA a) { return a == BA::Schleimkoenig || a == BA::Wichtelturm || a == BA::Kanonengolems || a == BA::DreiWinde; }  // alle Körper bekommen einen
static void sdBlase(V2 o, float y, float gr, float da, float T) {
    const float puls = (1 + .025f * sinf(T * .13f)) * (.6f + .4f * da) * (1 + .1f * sdBlitz);
    steht({o.x, y, o.z}, gr * puls, 0, zuv(5), mitA(SDGOLD, .95f * da));
    steht({o.x, y, o.z}, gr * puls * .93f, 0, zuv(5), mitA(WHITE, (.25f + .7f * sdBlitz) * da));
    steht({o.x - gr * .21f, y + gr * .24f, o.z}, gr * .2f, 0, zuv(6), mitA(WHITE, .85f * da));
    for (int k = 0; k < 6; k++) {  // Funken kreisen darum
        const float a = T * .05f + k * 1.0472f;
        steht({o.x + sinf(a) * gr * .5f, y + sinf(a * 2 + k) * gr * .12f, o.z + cosf(a) * gr * .5f}, gr * .07f, T * 2, zuv(3), mitA(SDGOLD, da));
    }
}
static void sdLeuchten(const Welt& w) {
    const float T = float(w.takt);
    if (bossDa(w) && sdDa > .02f)
        for (int k = 0; k < (sdZwei(w.boss.art) ? 3 : 1); k++)
            if (const int t = k ? w.boss.teil[size_t(k)] : w.boss.vorn(); t >= 0 && w.ge[size_t(t)].lebt && (!k || t != w.boss.vorn())) {
                const auto& g = w.ge[size_t(t)];
                const float gr = sdGross(w, g);
                sdBlase(g.pos + V2{0, gr * .3f}, gr * .62f, gr, sdDa, T + k * 20);  // ein Stück zur Kamera hin, sonst steckt sie im Boss
            }
    for (auto& g : w.ge)
        if (w.starkSchild(g)) {
            const float h = std::max(1.f, kopf(g));
            sdBlase(g.pos + V2{0, .5f}, h * .5f + .35f, h * 1.25f + .7f, std::min(1.f, float(g.t + 2) / 9), T);
        }
}
static void sdBoden(const Welt& w) {
    if (bossDa(w) && sdDa > .02f)
        if (const auto& g = w.ge[size_t(w.boss.vorn())]; true) kreis(g.pos, .055f, sdGross(w, g) * .5f, mitA(SDGOLD, .8f * sdDa), .14f, .12f);
}
static void sdTakt(const Welt& w) {
    if (sdWort > 0) sdWort--;
    if (w.spiel.eile > .15f && w.takt % 4 == 0)  // Fahrtwind
        for (int i = 0; i < 4; i++)
            if (w.sp[i].aktiv && (w.spiel.eilt >> i & 1)) plus(FA::Funke, w.sp[i].pos + V2{-.8f, zf() * 1.4f - .7f}, heldOrt[i].y + .3f + zf(), .35f, 16, {255, 255, 255, 170}, {-.12f, 0, 0});
    sdBlitz *= .86f;
    if (!bossDa(w)) sdDa = 0;
    else sdDa += ((w.bossSchild() ? 1.f : 0.f) - sdDa) * (w.bossSchild() ? .16f : .4f);
    auto schnauf = [&](V2 o, float y, float gr) { plus(FA::Staub, o + V2{(zf() - .5f) * gr, .4f}, y, .3f * gr, 26, {236, 240, 250, 210}, {(zf() - .5f) * .03f, .035f, .01f}, zf() * 360); };
    if (bossDa(w) && w.boss.puste && w.takt % 9 == 0) schnauf(bossOrt(w), sdGross(w, w.ge[size_t(w.boss.vorn())]) * .5f, 1.6f);
    if (w.takt % 13 == 0)
        for (auto& g : w.ge)
            if (g.lebt && g.puste && g.z == GZ::Pause) schnauf(g.pos, kopf(g) * .8f, .8f);
}
static bool sdEreignis(const Welt& w, const Ereignis& e) {
    if (e.art == EA::Eile && e.nach.x > 0) return true;
    if (e.art == EA::Eile) {  // jemand treibt an: Staub nach hinten
        for (int k = 0; k < 7; k++) plus(FA::Staub, e.pos - V2{.5f + .3f * zf(), zf() - .5f}, .3f + .5f * zf(), .5f, 24, Color{244, 240, 250, 230}, {-.09f - .05f * zf(), .015f, 0}, zf() * 360);
        return true;
    }
    const bool boss = e.wert >= 2;
    switch (e.art) {
        case EA::SchildAuf:
            plus(FA::Ring, e.pos, .08f, boss ? 5.f : 2.6f, 18, SDGOLD);
            ringsum(FA::Funke, e.pos, boss ? 1.6f : .8f, boss ? 12 : 7, .4f, 24, SDGOLD, .05f, .08f);
            return true;
        case EA::SchildKling: {
            const V2 r = norm(e.nach);  // dort, wo der Schlag ankam
            const float weit = bossDa(w) && w.bossSchild() ? 1.3f : .7f;
            const V2 o = e.pos - r * weit;
            plus(FA::Ring, o, 1.2f, 1.5f, 11, SDGOLD), plus(FA::Funke, o, 1.2f, 1.6f, 9, WHITE);
            ringsum(FA::Stern, o, 1.2f, 5, .26f, 20, SDGOLD, .08f, .05f);
            sdBlitz = 1;
            if (sdWort <= 0 && worte.size() < 6) worte.push_back({"Kling!", o, 0, SDGOLD}), sdWort = 34;
            if (!sdErklaert && e.wert >= 0 && !w.zielFest()) sdErklaert = true, melden("Goldener Schild! Kurz warten, danach ist er außer Puste", SDGOLD, 200);
            return true;
        }
        case EA::SchildWeg:
            ringsum(FA::Funke, e.pos, 1.8f, 14, .5f, 26, SDGOLD, .1f, .06f), plus(FA::Ring, e.pos, 1.4f, 4, 14, SDGOLD);
            return true;
        case EA::BossPuste:
            if (worte.size() < 6) worte.push_back({"Puuuh!", e.pos, 0, {200, 240, 255, 255}});
            return true;
        default: return false;
    }
}
