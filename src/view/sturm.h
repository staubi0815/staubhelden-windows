// 7-3 „Der Sandsturm": Zweier (schweres Tor, Sonnenplatten), Schnarchwind, Seil, Steppenläufer und Rüdiger. Regeln in src/sim/sturm.cpp und ruediger.cpp.
// Wird nur von view.cpp eingebunden, die Aufrufe laufen über wueste.h
static void tastenRing(Vector2 m, float voll, bool quer, const char* text, int takt, bool laeuft, int welche);
constexpr float RU_GROSS = 1.3f;
struct RuKernFlug {
    V2 von, nach;
    float hoch = 1.5f;
    int t = 0, lang = 0;
    bool melone = false;
};
static std::vector<RuKernFlug> ruKerne;
static float stStaerke = 0, ruMaul = 0, ruAus = 1;  // Wind im Bild, Maul offen, so weit aus dem Sand
static float stGlatt(float f) { return f = std::clamp(f, 0.f, 1.f), f * f * (3 - 2 * f); }
static void stStrick(V2 a, float ya, V2 b, float yb, float haengt) {
    constexpr int N = 9;
    V2 p = a;
    float y = ya;
    for (int k = 1; k <= N; k++) {
        const float f = float(k) / N, z = ya + (yb - ya) * f - haengt * 4 * f * (1 - f);
        const V2 q = a + (b - a) * f, d = q - p;
        const float flach = laenge(d), h = z - y, l = sqrtf(flach * flach + h * h);
        if (l > .03f) stelle(T_WURZELSEIL, (p + q) * .5f, (y + z) * .5f, atan2f(d.x, d.z), 1, -atan2f(h, flach), {255, 226, 150, 255}, .35f).form[2] = l;
        p = q, y = z;
    }
}
// ---------- Rüdiger ----------
// auf: Maul offen. blick: 0 wach, 1 zu, 2 schwindlig
static void ruKopf(V2 p, float y, float dreh, float kipp, float auf, int blick, float gr, Toenung t = {WHITE, 0}, float hoch = 1) {
    const size_t ab = lagen.size();
    stelle(T_RU_KOPF, p, y, dreh, gr, kipp - .42f * auf, t.c, t.s);
    stelle(blick == 1 ? T_RU_ZU : blick == 2 ? T_RU_WIRR : T_RU_WACH, p, y, dreh, gr, kipp - .42f * auf, t.c, t.s);
    stelle(T_RU_MUETZE, p, y, dreh, gr, kipp - .42f * auf, t.c, t.s * .5f);
    stelle(T_RU_KIEFER, p, y, dreh, gr, kipp + .5f * auf, t.c, t.s);
    for (size_t k = ab; k < lagen.size(); k++) lagen[k].form[1] = hoch;
}
static void ruHuegel(V2 p, float T, float gr) { stelle(T_RU_HUEGEL, p, -.05f, T * .02f, gr).form[1] = 1 + .12f * sinf(T * .3f); }
// aus: 0 unter dem Sand, 1 ganz heraus
static void ruSteht(V2 p, float dreh, float aus, float auf, int blick, float kipp, float T, Toenung t, float puls = 0) {
    const V2 e{sinf(dreh), cosf(dreh)}, q{e.z, -e.x};
    const float u = stGlatt(aus), h = -3.1f * (1 - u), w = .1f * sinf(T * .05f) * u;
    stelle(T_RU_HUEGEL, p, -.12f, .6f, 1.12f);
    for (int k = 0; k < 4; k++) {
        const float s = 1.02f - .05f * k + puls * (k == 1 ? .28f : k == 2 ? .2f : .05f);
        stelle(T_RU_GLIED, p + q * (w * k * .4f) - e * (.12f * k * (k < 2)), h + .15f + .46f * k, dreh, s, 0, t.c, t.s);
    }
    ruKopf(p + q * (w * 1.8f) + e * .12f, h + 1.72f, dreh + w * .5f, kipp, auf, blick, RU_GROSS, t);
}
// In Bögen durch den Sand: wo ist das Glied, das s Meter hinter dem Kopf kommt
static float ruBogen(float s) { return 1.55f * sinf(s * .95f) - .35f; }
static void ruLiegt(V2 p, float dreh, float T, int blick, Toenung t, float auf, float seite) {  // platt am Boden, der Leib im Bogen dahinter
    const V2 e{sinf(dreh), cosf(dreh)}, q{e.z, -e.x};
    for (int k = 1; k < 6; k++) {
        const float s = 1.12f - .1f * k + (k < 4 ? .06f * sinf(T * .07f + k) : 0);
        auto& l = stelle(T_RU_GLIED, p - e * (.85f * k) + q * (.16f * k * k * .5f), .55f * s, dreh - .16f * k, s, 1.45f, t.c, t.s);
        l.form[1] = 1.35f;
    }
    ruKopf(p + e * .1f, .42f + .04f * sinf(T * .07f), dreh, .05f, auf, blick, RU_GROSS, t, 1 - .06f * seite);
}
static bool ruDa(const Welt& w) { return bossDa(w) && w.boss.art == BA::Ruediger; }
static void ruBild(const Welt& w) {
    const auto& b = w.boss;
    const auto& r = w.ruediger;
    const float T = w.takt;
    if (b.z == BZ::Befreit) return ruLiegt(b.von, .5f, T, 1, {WHITE, 0}, .1f + .08f * sinf(T * .04f), 1);  // schläft auf der Seite, und kein Laut
    const auto& g = w.ge[size_t(b.teil[0])];
    const auto ton = toenung(g);
    const float dreh = atan2f(g.blick.x, g.blick.z);
    if (b.z == BZ::Wanken) return ruLiegt(g.pos, dreh, T, 2, ton, .3f + .1f * sinf(T * .2f), 0);
    // Wellen: Kopf voran, der Leib taucht auf und ab
    if (b.z == BZ::Angriff && b.angriff == 1 && b.luft && r.laufT > 4 && laenge(b.nach - b.von) > 1) {
        const V2 e = norm(b.nach - b.von);
        const float weit = laenge(b.nach - b.von), s0 = laenge(g.pos - b.von);
        if (s0 < .05f) return ruHuegel(g.pos, T, 1);
        for (int k = 11; k >= 0; k--) {
            const float s = s0 - .62f * k;
            if (s < 0 || s > weit - .2f) continue;
            const float y = ruBogen(s), steigt = atan2f(1.55f * .95f * cosf(s * .95f), 1.f), gr = 1.08f - .055f * k;
            if (y < -.9f) continue;
            if (!k)
                ruKopf(b.von + e * s, y + .1f, atan2f(e.x, e.z), -steigt, .25f, 0, RU_GROSS, ton);
            else
                stelle(T_RU_GLIED, b.von + e * s, y + .35f, atan2f(e.x, e.z), gr, PI / 2 - steigt, ton.c, ton.s).form[1] = 1.25f;
        }
        return;
    }
    if (b.z == BZ::Angriff && b.angriff == 4 && r.schwanzT > 0) {  // der Schwanz kommt woanders heraus
        const float t = float(r.schwanzT), an = float(std::max(1, r.schwanzLang)), hebt = stGlatt(t / (an * .55f)), haut = stGlatt((t - an + 7) / 7), weg = stGlatt((t - an - 14) / 18);
        stelle(T_RU_HUEGEL, r.schwanz, -.1f, 1, .85f);
        stelle(T_RU_SCHWANZ, r.schwanz, -5.4f * (1 - hebt) - 2.5f * weg, atan2f(r.schwanzZu.x, r.schwanzZu.z), 1.62f, -.35f * hebt * (1 - haut) + 1.42f * haut + .08f * sinf(T * .3f) * (1 - haut), ton.c, ton.s);
        ruHuegel(g.pos, T, .8f);
        return;
    }
    if (b.luft) return ruHuegel(g.pos, T, 1 + .1f * float(r.ruhe <= 0));
    const bool schaut = b.z == BZ::Angriff && b.angriff == 5, saugt = b.z == BZ::Angriff && b.angriff == 3 && b.t > b.ansage - 30 && b.t < b.ansage + 130;
    float kipp = 0, auf = ruMaul;
    if (r.kaut > 0) auf = .35f * fabsf(sinf(T * .45f)), kipp = -.12f * fabsf(sinf(T * .45f));  // mampf
    if (b.z == BZ::Angriff && b.angriff == 2 && b.t > 14 && (b.t - 14) % 13 < 5) kipp = .22f, auf = .5f;  // ptuh!
    if (schaut) kipp = -.1f + .09f * sinf(T * .2f);  // nickt im Takt mit
    ruSteht(g.pos, dreh, ruAus, auf, 0, kipp, T, ton, saugt ? .35f + .1f * sinf(T * .4f) : r.kaut > 0 ? .6f : 0);
}
// Vor dem Kampf: nur die Mütze schaut aus dem Sand. Sie bläht sich mit jedem Schnarcher
static void ruWartet(const Welt& w, V2 p) {
    const float T = w.takt, a = w.sturm.z == SW::Pustet ? 1.f : w.sturm.z == SW::Zieht ? -.5f : 0;
    ruMaul += (a - ruMaul) * .06f;
    stelle(T_RU_HUEGEL, p, -.05f, .4f, 1.5f).form[1] = 1.2f + .3f * ruMaul;
    auto& l = stelle(T_RU_MUETZE, p, -.55f + .15f * ruMaul, .5f, 1.5f, -.1f);
    l.form[0] = l.form[2] = 1 + .16f * ruMaul, l.form[3] = .05f * sinf(T * .05f);
}
// ---------- Tor, Platten, Seil ----------
static void stZweier(const Welt& w) {
    for (size_t k = 0; k < w.plan.zwei.size() && k < w.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (!imBlick(q.ort, 36)) continue;
        const float T = w.takt, auf = z.offen ? 1.f : z.auf, ruck = !z.offen && z.auf > .02f ? .03f * sinf(T * .9f) : 0;
        stelle(T_ST_RAHMEN, q.ort, 0, 0, 1);
        stelle(T_ST_PLATTE, q.ort + V2{0, ruck}, 3.05f * stGlatt(auf) - .02f, q.art ? PI : 0, 1).form[1] = 1 - .02f * fabsf(ruck) * 10;
        if (!q.art) continue;
        stelle(T_ST_SONNENSCHILD, q.ort + V2{-.75f, 0}, 3.95f, .5f * PI, .8f, .5f * PI, GOLDGELB, .5f * auf).form[3] = 0;
        for (int g = 0; g < 2; g++) {
            const bool an = z.offen || z.wer[size_t(g)] >= 0 || (z.wurm && z.wer[size_t(1 - g)] >= 0);
            stelle(T_ST_SONNE, q.griff[g], an ? -.1f : 0, 0, 1, 0, {255, 246, 170, 255}, an ? .55f + .15f * sinf(T * .15f) : 0);
        }
    }
}
static V2 stHand(const Spieler& p) { return p.pos + p.blick * .25f; }
static void stSeil(const Welt& w) {
    for (size_t k = 0; k < w.plan.seil.size(); k++) {
        const auto& s = w.plan.seil[k];
        for (V2 q : s.pfosten)
            if (imBlick(q, 30)) stelle(T_ST_PFOSTEN, q, 0, q.x, 1.15f);
        // Das Seil läuft vom Vordersten zum Letzten. Straff, wenn der Wind geht
        std::vector<int> da;
        for (int i = 0; i < 4; i++) {
            const auto& p = w.sp[size_t(i)];
            if (p.aktiv && p.z != SZ::Blase && p.pos.x > s.f.a.x - 8 && p.pos.x < s.f.b.x + 8) da.push_back(i);
        }
        if (da.size() < 2 || w.kampf >= 0) continue;
        std::sort(da.begin(), da.end(), [&](int a, int b) { return w.sp[size_t(a)].pos.x < w.sp[size_t(b)].pos.x; });
        for (size_t n = 0; n + 1 < da.size(); n++) {
            const auto &a = w.sp[size_t(da[n])], &b = w.sp[size_t(da[n + 1])];
            const float l = laenge(a.pos - b.pos);
            if (l > 26) continue;
            stStrick(stHand(a), a.y + .75f, stHand(b), b.y + .75f, std::max(0.f, (1 - w.sturm.kraft) * std::min(.6f, 6 / std::max(1.f, l))));
        }
        for (int i : da)
            if (w.sturm.haelt[size_t(i)] >= 0) stStrick(stHand(w.sp[size_t(i)]), .75f, s.pfosten[size_t(w.sturm.haelt[size_t(i)])], .95f, 0);
    }
}
static void stBild(const Welt& w) {
    stZweier(w);
    if (!w.plan.sturm) return;
    const float T = w.takt;
    stSeil(w);
    for (auto& l : w.sturm.lauf)
        if (l.lebt && imBlick(l.pos, 34)) stelle(T_ST_LAEUFER, l.pos, .78f + l.y, -.5f * PI, 1.05f, float(l.t) * .17f);
    if (const V2 z = w.plan.ziel + V2{9, -17}; imBlick(z, 60)) stelle(T_ST_PYRAMIDE, z, -.3f, -.25f, 1.25f);
    for (int k = w.kampfZahl; k < int(w.plan.kampf.size()); k++)
        if (w.plan.kampf[size_t(k)].boss == BA::Ruediger && !ruDa(w) && imBlick(w.plan.kampf[size_t(k)].f.mitte(), 40)) ruWartet(w, w.plan.kampf[size_t(k)].f.mitte() + V2{0, -3});
    if (w.kampf >= 0 && ruDa(w) && w.boss.z != BZ::Befreit) {  // Trudi schaut zu und springt ein, wenn etwas fehlt
        const auto& r = w.ruediger;
        const bool huepft = r.hoerer == 4;
        const V2 zu = w.ge[size_t(w.boss.teil[0])].pos - r.trudi;
        kamelLage(r.trudi, huepft ? .8f * fabsf(sinf(T * .1f)) : 0, atan2f(zu.x, zu.z), T / 60, r.trudiT > 0);
        if (!huepft && !r.trudiT && r.geduld > 1500) stelle(T_ST_MELONE, r.trudi + V2{1.2f, .5f}, 0, 1, 1.05f);
    }
    for (auto& k : ruKerne) {
        const float f = float(k.t) / float(std::max(1, k.lang));
        stelle(k.melone ? T_ST_MELONE : T_RU_KERN, k.von + (k.nach - k.von) * f, k.hoch * (1 - f) + 3.4f * sinf(PI * f), T * .1f, k.melone ? 1.1f : 1.7f, f * 9);
    }
}
static void stBoden(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.plan.zwei.size() && k < w.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (z.offen || !imBlick(q.ort, 30)) continue;
        for (int g = 0; g < 2; g++) {
            const int i = z.wer[size_t(g)];
            kreis(q.griff[g] + V2{0, 0}, .06f, q.art ? 1.45f : .8f + .06f * sinf(T * .12f), i >= 0 ? SPF[i] : GOLDGELB, .12f, i >= 0 ? .45f : .12f);
        }
        if (z.auf > .03f) kreis(q.ort + V2{-3.4f, 0}, .06f, .3f + 1.1f * z.auf, GOLDGELB, .1f, .5f);
    }
    if (!w.plan.sturm) return;
    for (size_t k = 0; k < w.plan.seil.size(); k++)
        for (size_t n = 0; n < w.plan.seil[k].pfosten.size(); n++) {
            const V2 q = w.plan.seil[k].pfosten[n];
            if (!imBlick(q, 30)) continue;
            int wer = -1;
            for (int i = 0; i < 4; i++)
                if (w.sp[size_t(i)].aktiv && w.sturm.haelt[size_t(i)] == int(n) && w.seilBei(w.sp[size_t(i)].pos) == int(k)) wer = i;
            kreis(q, .055f, 1.5f, wer >= 0 ? SPF[wer] : mitA(GOLDGELB, .7f), .1f, wer >= 0 ? .35f : .08f);
        }
    for (auto& l : w.sturm.lauf)
        if (l.lebt && imBlick(l.pos, 34)) {  // da rollt er gleich
            const V2 a = l.pos + V2{-1, 0}, b = l.pos + V2{-5.5f, 0};
            viereck({a.x, a.z - .5f}, {a.x, a.z + .5f}, {b.x, b.z + .1f}, {b.x, b.z - .1f}, .05f, mitA(ROT, .35f));
        }
    if (ruDa(w) && w.boss.z == BZ::Laeuft && w.ruediger.ruhe <= 0)  // spitzt die Ohren
        kreis(w.ge[size_t(w.boss.teil[0])].pos, .06f, 1.7f + .25f * sinf(T * .2f), GOLDGELB, .1f, .1f);
    for (auto& k : ruKerne)
        if (!k.melone) kreis(k.nach, .06f, .2f + .8f * float(k.t) / float(std::max(1, k.lang)), mitA({52, 40, 66, 255}, .5f), .08f, .5f);
}
static void stTakt(const Welt& w) {
    for (size_t k = 0; k < w.zwei.size(); k++)
        if (w.zwei[k].wurm && !w.zwei[k].offen && w.takt % 4 == 0) {
            const auto& q = w.plan.zwei[k];
            plus(FA::Funke, q.griff[w.zwei[k].wer[0] >= 0 ? 1 : 0] + V2{.4f * sinf(w.takt * .1f), 0}, .9f + .2f * cosf(w.takt * .13f), .55f, 20, {220, 255, 140, 255});
        }
    if (!w.plan.sturm) return;
    const auto& s = w.sturm;
    const float will = s.z == SW::Zieht ? .5f * s.kraft : s.z == SW::Pustet ? -s.kraft : 0;
    stStaerke += (will - stStaerke) * .14f;
    if (fabsf(stStaerke) > .06f) {
        const int n = stStaerke < 0 ? 2 : 1;
        for (int k = 0; k < n; k++) {
            const V2 o = V2{kMitte.x, kMitte.z} + V2{(stStaerke < 0 ? 8.f : -9.f) + (zf() - .5f) * 24, (zf() - .5f) * 17};
            plus(FA::Staub, o, .2f + 1.6f * zf(), .22f + .3f * zf(), 34, mitA(zf() < .5f ? SANDHELL : WSSAND, .8f), {.34f * stStaerke, .004f, 0}, zf() * 360);
        }
    }
    if (s.wurm && w.takt % 5 == 0)
        for (auto& p : w.sp)
            if (p.aktiv && w.seilBei(p.pos) >= 0) plus(FA::Funke, p.pos + V2{.8f, 0}, 1.3f + .2f * sinf(w.takt * .1f), .5f, 18, {220, 255, 140, 255});
    for (auto& l : s.lauf)
        if (l.lebt && l.t % 12 == 0 && imBlick(l.pos, 28)) plus(FA::Staub, l.pos + V2{.5f, 0}, .1f, .45f, 26, WSSAND, {.02f, .02f, 0}, zf() * 360);
    for (auto& k : ruKerne) k.t++;
    std::erase_if(ruKerne, [](auto& k) { return k.t >= k.lang; });
    if (!ruDa(w)) return void(ruAus = 0);
    const auto& b = w.boss;
    if (b.z == BZ::Befreit) {
        if (w.takt % 80 == 0) worte.push_back({"Zzz…", b.von + V2{.9f, -.5f}, 0, {190, 220, 255, 255}});
        return;
    }
    const auto& g = w.ge[size_t(b.teil[0])];
    ruAus += ((b.luft ? 0.f : 1.f) - ruAus) * (b.luft ? .5f : .22f);
    const bool auf = b.z == BZ::Angriff && !b.luft && (b.angriff == 5 || (b.angriff == 3 && b.t > b.ansage - 30));
    ruMaul += ((auf ? 1.f : 0.f) - ruMaul) * .12f;
    if (b.luft && w.takt % 3 == 0) plus(FA::Staub, g.pos + V2{zf() - .5f, zf() - .5f} * 2.f, .15f, .55f, 28, WSSAND, {(zf() - .5f) * .03f, .04f, 0}, zf() * 360);
    if (b.z == BZ::Angriff && b.angriff == 1 && b.luft && w.takt % 2 == 0) plus(FA::Staub, g.pos + V2{zf() - .5f, zf() - .5f} * 1.6f, .15f, .7f, 34, WSSAND, {(zf() - .5f) * .05f, .06f + .05f * zf(), 0}, zf() * 360);
    if (w.ruediger.saugt > .1f && w.takt % 2 == 0) {  // alles fliegt ins Maul
        const float a = zf() * 6.28f, l = 4 + 5 * zf();
        const V2 q{sinf(a), cosf(a)};
        plus(FA::Staub, g.pos + q * l, .3f + zf(), .5f, 32, mitA(zf() < .5f ? SANDHELL : WSSAND, .9f), {-q.x * l / 34, .03f, -q.z * l / 34}, zf() * 360);
    }
}
static void stZeichen(const Welt& w) {
    if (w.wahlZeit || w.gewonnen) return;
    const float T = w.takt;
    if (w.plan.sturm && fabsf(stStaerke) > .08f) {  // Sandschleier vor der Kamera
        const float a = fabsf(stStaerke);
        for (int k = 0; k < 16; k++) {
            const float h = float((k * 7919) % 997) / 997, tempo = 14 + 20 * h, x = 1280 * (stStaerke < 0 ? 1.f : 0.f) + (stStaerke < 0 ? -1.f : .45f) * fmodf(T * tempo + h * 1700, 1700), y = 90 + 560 * float((k * 613) % 991) / 991;
            DrawLineEx({x, y}, {x + 120 + 160 * h, y - 6 + 12 * h}, 2 + 3 * h, mitA(SANDHELL, .3f * a));
        }
        const char* t = stStaerke < 0 ? "Püüüh!" : "Chrrr…";
        if (w.kampf < 0 || w.wellenPause <= 0) viewText(t, 1070 + (stStaerke < 0 ? -26.f : 14.f) * sinf(T * .06f), 128, 40 + int(16 * a), mitA({255, 236, 190, 255}, std::min(1.f, 1.6f * a)), 1);
    }
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
        const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 20, 190.f, 560.f)};
        int g = 0;
        if (p.last >= 0) {  // mit vollen Händen kann man nicht zupacken
            const int s = w.plan.sturm ? w.seilBei(p.pos) : -1, k = w.zweiBei(p.pos, g);
            if (w.kampf < 0 && ((k >= 0 && !w.plan.zwei[size_t(k)].art) || (s >= 0 && w.pfostenBei(s, p.pos, 1.6f) >= 0))) tastenRing(o, 0, viewArt[i] == 2, "erst abstellen!", w.takt, false, 0);
        } else if (const int k = w.kampf < 0 ? w.zweiBei(p.pos, g) : -1; k >= 0) {
            const auto& z = w.zwei[size_t(k)];
            const bool allein = (z.wer[0] >= 0) + (z.wer[1] >= 0) < 2;
            if (w.plan.zwei[size_t(k)].art || p.stemmt)
                viewText(allein ? "Hier fehlt noch einer!" : "Gleich!", o.x, o.y, 28, allein ? GOLDGELB : Color{190, 255, 200, 255}, 1);
            else
                tastenRing(o, z.auf, viewArt[i] == 2, "halten!", w.takt, false, 0);
        } else if (const int s = w.plan.sturm && w.kampf < 0 ? w.seilBei(p.pos) : -1; s >= 0 && w.pfostenBei(s, p.pos, 1.6f) >= 0 && w.sturm.haelt[size_t(i)] < 0)
            tastenRing(o, 0, viewArt[i] == 2, "festhalten!", w.takt, false, 0);
    }
    if (!ruDa(w) || w.boss.z == BZ::Befreit || w.boss.z == BZ::Auftritt) return;
    const int soll = w.ruSoll();  // so satt ist er schon
    for (int k = 0; k < soll; k++) {
        const float x = 938 + float(k) * 32;  // neben der Bossleiste
        DrawCircleV({x, 57}, 13, {40, 30, 62, 235});
        DrawCircleV({x, 57}, 10, k < w.ruediger.satt || w.boss.z == BZ::Wanken ? Color{120, 214, 120, 255} : Color{96, 84, 124, 255});
        if (k < w.ruediger.satt || w.boss.z == BZ::Wanken) DrawCircleV({x, 57}, 6, {250, 100, 110, 255});
    }
}
static bool stDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "ruediger") return ruLiegt(p, dreh + .5f, zeit * 60, 1, {WHITE, 0}, .12f + .08f * sinf(zeit * 2.4f), 1), true;
    if (wer == "ruedigerwach") return ruSteht(p, dreh, 1, tut == "jubelt" ? 1.f : .1f, 0, 0, zeit * 60, {WHITE, 0}), true;
    if (wer == "pyramide") return stelle(T_ST_PYRAMIDE, p, -.3f, dreh, 1), true;
    if (wer == "melone") return stelle(T_ST_MELONE, p, 0, dreh, 1.1f), true;
    return false;
}
static bool stEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    const Color ROSA{255, 190, 176, 255}, GRUEN{170, 240, 150, 255};
    switch (e.art) {
        case EA::ZweiFasst: plus(FA::Ring, o, .08f, 1.7f, 16, GOLDGELB), ringsum(FA::Staub, o, .1f, 7, .45f, 22, WSSAND, .05f, .03f); return true;
        case EA::ZweiWurm: melden("Ein Glühwürmchen hilft mit!", {220, 255, 140, 255}, 130), ringsum(FA::Funke, o, 1, 12, .4f, 40, {220, 255, 140, 255}, .06f, .05f); return true;
        case EA::ZweiOffen:
            melden(e.nach.x > .5f ? "Die Sonnen leuchten: Das Tor geht auf!" : "Hauruck! Zu zweit geht es", GOLDGELB, 130);
            for (float v : {-3.f, 0.f, 3.f}) ringsum(FA::Staub, o + V2{0, v}, .2f, 10, .8f, 34, WSSAND, .08f, .05f);
            ringsum(FA::Stern, o, 1.6f, 14, .5f, 44, WHITE, .1f, .09f), wackel = std::max(wackel, .35f);
            return true;
        case EA::SturmZieht:
        case EA::SturmAus: return true;
        case EA::SturmPustet: wackel = std::max(wackel, .14f); return true;
        case EA::SturmHaelt: plus(FA::Ring, o, .5f, 1.5f, 14, SPF[i]), sagtEinmal("Hab dich!", o, SPF[i]); return true;
        case EA::SturmWeg: ringsum(FA::Staub, o, .2f, 10, .7f, 28, WSSAND, .08f, .05f), sagtEinmal("Huiii!", o, SANDHELL); return true;
        case EA::SturmBumm: ringsum(FA::Stern, o, 1.2f, 5, .35f, 28, WHITE, .05f, .06f), sagtEinmal("Bumm!", o, SANDHELL); return true;
        case EA::LaeuferLos: return true;
        case EA::LaeuferWeg:
            ringsum(FA::Staub, o, .6f, 9, .5f, 28, {206, 164, 96, 255}, .09f, .07f);
            if (e.wert >= 0) sagtEinmal("Raschel!", o, {255, 224, 160, 255});
            return true;
        case EA::RuTapp: plus(FA::Ring, o, .06f, 1.f + .35f * std::min(3.f, e.nach.x), 16, GOLDGELB), sagtEinmal(e.nach.x > 1.5f ? "Tapp-tapp!" : "Tapp!", o, GOLDGELB); return true;
        case EA::RuGraebt: ringsum(FA::Staub, o, .2f, 14, .9f, 34, WSSAND, .09f, .08f); return true;
        case EA::RuSpringt: ringsum(FA::Staub, o, .2f, 20, 1.1f, 38, WSSAND, .13f, .11f), plus(FA::Ring, o, .08f, 3.6f, 18, SANDHELL), wackel = std::max(wackel, .45f), ruAus = std::max(ruAus, .55f); return true;
        case EA::RuWelle: ringsum(FA::Staub, o, .2f, 14, 1, 32, WSSAND, .1f, .1f), wackel = std::max(wackel, .3f); return true;
        case EA::RuKern: ruKerne.push_back({o, e.nach, 2.1f, 0, std::max(8, int(e.wert)), false}); return true;
        case EA::RuSaugt: sagtEinmal("Chrrr…", o, SANDHELL), wackel = std::max(wackel, .2f); return true;
        case EA::RuPfui: ringsum(FA::Funke, o, 1.4f, 10, .4f, 26, {190, 230, 255, 255}, .1f, .08f), sagtEinmal("Bäh! Ptuh!", o, ROSA); return true;
        case EA::RuPustet: sagtEinmal("Püüüh!", o, SANDHELL), ringsum(FA::Staub, o, .4f, 22, .9f, 36, SANDHELL, .2f, .03f), wackel = std::max(wackel, .4f); return true;
        case EA::RuSchwanz: ringsum(FA::Staub, o, .2f, 10, .8f, 30, WSSAND, .07f, .08f); return true;
        case EA::RuPatsch: ringsum(FA::Staub, o, .2f, 20, 1.1f, 34, WSSAND, .13f, .05f), plus(FA::Ring, o, .08f, 3.2f, 16, SANDHELL), wackel = std::max(wackel, .55f); return true;
        case EA::RuSchaut:
            sagtEinmal("Ooooh!", o, ROSA), ringsum(FA::Staub, o, .2f, 16, 1, 34, WSSAND, .1f, .1f), ruAus = std::max(ruAus, .5f);
            if (w.spielerzahl() > 1 && !viewRat) melden(e.wert > 3.5f ? "Trudi hüpft! Werft ihm eine Melone ins Maul" : "Weiterhüpfen! Ein anderer wirft die Melone", GOLDGELB, 150);
            return true;
        case EA::RuGelangweilt: sagtEinmal("Gähn…", o, {190, 210, 240, 255}); return true;
        case EA::RuHapps:
            sagtEinmal("Happs!", o, GRUEN), ringsum(FA::Funke, o, 2, 16, .4f, 34, {250, 100, 110, 255}, .1f, .09f), ringsum(FA::Stern, o, 2.4f, 6, .4f, 34, WHITE, .06f, .06f);
            return true;
        case EA::RuBaeh: sagtEinmal("Bäh, keine Melone!", o, ROSA); return true;
        case EA::RuSatt: melden("Pappsatt! Jetzt draufhauen!", GRUEN, 130), wackel = std::max(wackel, .6f), ringsum(FA::Staub, o, .2f, 22, 1.2f, 40, WSSAND, .14f, .08f); return true;
        case EA::RuMelone: ringsum(FA::Funke, o, .4f, 7, .35f, 28, GRUEN, .05f, .05f); return true;
        case EA::RuTrudi:
            if (e.wert > .5f) ruKerne.push_back({o, e.nach, 1.4f, 0, 40, true});
            melden(e.wert > .5f ? "Trudi wirft eine Melone!" : "Trudi hüpft für euch!", GOLDGELB, 110);
            return true;
        default: return false;
    }
}
