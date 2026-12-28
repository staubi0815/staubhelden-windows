// 7-2 „Drei Oasen": Trugbilder ohne Schatten, der Ameisenlöwe und das Hütchenspiel. Regeln in src/sim/oasen.cpp und huetchen.cpp.
// Wird nur von view.cpp eingebunden, die Aufrufe laufen über wueste.h
static void spielerForm(int i, float x, float y, float r, float a);
static const Color LUFTIG{226, 240, 255, 255};
static float fipsX = 0;  // Fips läuft hinter den Krügen mit
// Alles ab hier flimmert wie heiße Luft. luft: Es ist gar nicht da und wirft darum keinen Schatten
static void flimmert(size_t ab, float T, float ph, bool luft, float weg = 0) {
    const float a = .035f * sinf(T * .13f + ph) + .025f * sinf(T * .31f + ph * 2);
    for (size_t k = ab; k < lagen.size(); k++) {
        auto& l = lagen[k];
        l.luft = luft;
        l.form[0] *= 1 + a + weg * 1.1f, l.form[1] *= (1 - .5f * a) * (1 - .55f * weg), l.durch = std::max(l.durch, luft ? .1f + .9f * weg : 0);
    }
}
static void oaseTeile(V2 o, float T, bool froh) {
    stelle(T_WU_TEICH, o, 0, .3f, .95f);
    static const float P[4][4] = {{-2.1f, -1.5f, .4f, 1.1f}, {-.5f, -2.3f, 2.1f, 1.28f}, {1.9f, -1.7f, 4.f, 1.05f}, {2.5f, .5f, 5.2f, .85f}};
    for (auto& p : P) stelle(T_WU_PALME, o + V2{p[0], p[1]}, 0, p[2], p[3]).form[3] = .03f * sinf(T * .04f + p[2]) + (froh ? .06f * sinf(T * .2f + p[0]) : 0);
    for (int k = 0; k < 5; k++) stelle(T_WU_GRAS, o + V2{2.1f * sinf(k * 1.3f + .6f), 1.5f * cosf(k * 1.3f + .6f)}, 0, float(k), .95f);
}
static bool oaDing(const Welt& w, const Ding& d) {
    if (d.art != DA::Luft && d.art != DA::Oase) return false;
    const float T = w.takt, ph = d.pos.x * 1.7f, weg = d.fertig ? std::min(1.f, float(d.t) / 20) : 0;
    const size_t ab = lagen.size();
    if (d.art == DA::Oase) {
        const bool echt = d.nr == 1;
        if (weg >= 1 && !echt) return true;
        oaseTeile(d.pos, T, echt && d.fertig);
        if (!echt || !d.fertig) flimmert(ab, T, ph, !echt, echt ? 0 : weg);
        return true;
    }
    if (weg >= 1) return true;
    const float dr = d.dreh * DEG2RAD;
    if (d.nr < 2) {
        const float g = d.nr ? 1.12f : 1;
        stelle(d.nr ? T_GOLD : T_TRUHE, d.pos, 0, dr, g);
        stelle(d.nr ? T_GOLDDECKEL : T_DECKEL, d.pos - V2{sinf(dr), cosf(dr)} * (.565f * g), .5f * g, dr, g);
    } else if (d.nr == 2)
        stelle(T_FLASCHE, d.pos, .05f, T * .02f, 1.55f, 0, {250, 80, 110, 255}, .62f);
    else if (d.nr == 3)
        stelle(T_WU_PALME, d.pos, 0, .6f, 1.25f);
    else
        stelle(T_WU_WAGEN, d.pos, 0, .4f, 1.25f);
    flimmert(ab, T, ph, true, weg);
    return true;
}
// ---------- Ameisenlöwe ----------
static void trichter(V2 p, float gr, float dreh) {
    if (gr > .03f) stelle(T_OA_TRICHTER, p, -.02f, dreh, 1).form[0] = lagen.back().form[2] = gr, lagen.back().form[1] = std::min(1.f, gr * 1.1f);
}
// auf: so weit stehen die Zangen offen. kipp PI: liegt auf dem Rücken
static void loeweLage(V2 p, float y, float dreh, float gr, float kipp, float auf, Toenung t = {WHITE, 0}, float quer = 0, float hoch = 1) {
    const V2 e{sinf(dreh), cosf(dreh)}, q{e.z, -e.x};
    auto& l = stelle(T_OA_LOEWE, p, y, dreh, gr, kipp, t.c, t.s);
    l.form[3] = quer, l.form[1] = hoch;
    const float vor = (.55f * sinf(kipp) + .85f * cosf(kipp)) * gr, h = (.55f * cosf(kipp) - .85f * sinf(kipp)) * gr * hoch;
    for (float v : {1.f, -1.f})
        stelle(v > 0 ? T_OA_ZANGE1 : T_OA_ZANGE2, p + e * vor + q * (.2f * v * gr), y + h, dreh + v * auf * (kipp > 1 ? -1.f : 1.f), gr, kipp, t.c, t.s);
}
static float loeweBall(const Gegner& g) { return std::clamp((float(g.t) - float(g.dauer) + 26) / 26, 0.f, 1.f); }  // so weit ist der Klumpen schon geflogen
static void loeweTier(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    const float dreh = atan2f(g.blick.x, g.blick.z), T = w.takt + i * 7, da = 1.12f * (g.blitz > 0 ? 1 + .13f * sinf(g.blitz * .39f) : 1), unten = -.4f;
    const auto ton = toenung(g);
    const float u = std::min(1.f, float(g.t) / 34);
    if (entsteht(g)) return trichter(g.pos, std::min(1.f, g.t / 40.f), T * .1f), loeweLage(g.pos, unten - 1.1f * (1 - std::min(1.f, g.t / 45.f)), dreh, da, 0, .2f, ton);
    if (g.zahl == 4) return loeweLage(g.pos, 1.02f * da, dreh, da, PI, .35f + .25f * sinf(T * .35f), ton, .14f * sinf(T * .3f), 1 + .05f * sinf(T * .6f));
    if (g.zahl == 5) return trichter(g.pos, u, T * .16f), loeweLage(g.pos, -1.5f * u * u, dreh + u * 5, da, 0, .2f, ton);
    if (g.zahl == 0) return trichter(g.pos, u, T * .16f), loeweLage(g.pos, unten - 1.1f * (1 - u), dreh, da, 0, .2f + .3f * u, ton);
    float auf = .16f + .12f * sinf(T * .06f), y = unten + .03f * sinf(T * .09f), kipp = 0, gr = 1, dr = T * .012f;
    if (g.z == GZ::Ansage && g.zahl == 3) {  // Sog: Der Trichter wirbelt, die Zangen stehen weit offen
        const float an = std::min(1.f, g.t / 34.f);
        auf = .2f + .65f * an + .07f * sinf(T * .8f) * an, gr = 1 + .16f * an + .03f * sinf(T * .5f), dr = T * .012f + std::max(0.f, g.t - 12.f) * .2f, y += .12f * an, kipp = -.22f * an;
    } else if (g.z == GZ::Ansage && g.zahl == 2) {  // holt mit dem Klumpen aus
        const float f = loeweBall(g), aus = f > 0 ? std::max(0.f, 1 - f * 4) : std::min(1.f, g.t / 20.f);
        kipp = -.5f * aus + (f > 0 && f < .5f ? .3f * sinf(PI * f * 2) : 0), y += .15f * aus, auf = .55f * aus + .1f;
        if (f <= 0)
            stelle(T_OA_BALL, g.pos + V2{sinf(dreh), cosf(dreh)} * (.75f * da), y + (.75f + .35f * aus) * da, T * .1f, 1.1f * std::min(1.f, g.t / 14.f));
        else
            stelle(T_OA_BALL, g.pos + (g.nach - g.pos) * f, .9f * (1 - f) + 3.2f * sinf(PI * f) * std::min(1.f, laenge(g.nach - g.pos) / 5), T * .1f, 1.1f, f * 9);
    } else if (g.z == GZ::Pause)
        auf = .1f + .1f * fabsf(sinf(g.t * .25f));
    trichter(g.pos, gr, dr);
    loeweLage(g.pos, y, dreh, da, kipp, auf, ton);
}
static void loeweBoden(const Welt& w, const Gegner& g) {  // Ringe laufen zur Mitte: So weit reicht der Sog
    if (g.z != GZ::Ansage || g.zahl != 3) return;
    const float an = std::min(1.f, g.t / 34.f), T = w.takt;
    kreis(g.pos, .05f, 5 * (.4f + .6f * an), mitA(an < 1 ? Color{255, 150, 124, 255} : ROT, .8f), .13f, .1f + .08f * an);
    for (int k = 0; k < 3 && an >= 1; k++) {
        const float f = fmodf(T * .017f + k / 3.f, 1.f);
        kreis(g.pos, .055f, 1.4f + 3.5f * (1 - f), mitA(SANDHELL, .75f * std::min(1.f, 3 * f)), .1f, 0);
    }
}
// ---------- Hütchenspiel ----------
static int huSpielPlatz(const Welt& w) { return spielPlatz(w, SA::Huetchen); }
static int huRichtigSeit(const Welt& w, int i) {  // seit so vielen Takten steht das Ergebnis dieses Helden fest
    int nr = 0;
    for (int k = 0; k < i; k++) nr += w.sp[size_t(k)].aktiv;
    return w.huetchen.t - 24 - 20 * nr;
}
static float huHeben(const Welt& w, int k) {  // 0 steht, 1 ganz oben
    const auto& s = w.huetchen;
    auto weich = [](float u) { return u = std::clamp(u, 0.f, 1.f), u * u * (3 - 2 * u); };
    if (s.fertig) return 1;
    if (s.phase == HU_ZEIGT) return weich(float(s.t) / 16) * (1 - weich(float(s.t - HU_DECKEL) / 26));
    if (s.phase != HU_HOCH) return 0;
    for (int i = 0; i < 4; i++)
        if (w.sp[size_t(i)].aktiv && s.wahl[size_t(i)] == k) return weich(float(huRichtigSeit(w, i)) / 12);
    int nr = 0;
    for (auto& p : w.sp) nr += p.aktiv;
    return weich(float(s.t - 30 - 20 * nr) / 14);  // was keiner genommen hat, kommt zum Schluss
}
static void krugLage(V2 o, float hebt, float dreh, float neig, float gr = 1.2f) {
    auto& l = stelle(T_OA_KRUG, o + V2{0, -.55f * hebt}, 1.75f * hebt, dreh, gr, -.35f * hebt);
    l.form[3] = neig;
}
static void dattelLage(V2 o, float y, int wem, float dreh, float gr) {
    stelle(T_OA_DATTEL, o, y, dreh, gr, 0, SPF[wem], .8f), stelle(T_OA_STIEL, o, y, dreh, gr);
}
static void fipsLage(V2 p, float dreh, float zeit, bool froh, float gr = 1.35f) {
    stelle(T_OA_FUCHS, p, froh ? .26f * fabsf(sinf(zeit * 6)) : 0, dreh, gr).form[1] = 1 + .02f * sinf(zeit * 2.4f);
    lagen.back().form[3] = .04f * sinf(zeit * (froh ? 6.f : 1.7f));
}
static void huBild(const Welt& w) {
    const int platz = huSpielPlatz(w);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    const V2 m = f.mitte();
    if (!imBlick(m, 40)) return;
    const float zeit = w.takt / 60.f;
    const auto& s = w.huetchen;
    const bool an = w.spiel.art == SA::Huetchen && w.kampf >= 0 && !s.k.empty(), vorbei = w.kampfZahl > platz && !an;
    stelle(T_OA_TEPPICH, m + V2{0, HU_REIHE - .1f}, .01f, 0, 1).form[2] = 1.25f;
    for (int k = 0; k < 4; k++) stelle(k % 2 ? T_OA_STAND2 : T_OA_STAND1, {m.x + (k - 1.5f) * 6.4f, f.a.z - 2.4f - .4f * (k % 2)}, 0, .12f * (1.5f - k), 1.45f);
    for (float v : {-1.f, 1.f}) {
        stelle(T_OA_MAST, {m.x + v * 12.4f, f.a.z + .4f}, 0, v > 0 ? PI : 0, 1.35f);
        stelle(T_OA_KISSEN, {m.x + v * 11.6f, m.z + 4.6f}, 0, v, 1.3f), stelle(T_OA_KISSEN, {m.x + v * 10.f, m.z + 6.4f}, 0, v * 2, 1.15f);
    }
    float hin = 0;
    if (!an) {  // vorher und nachher stehen drei Krüge zum Anschauen da
        for (int k = -1; k < 2; k++) krugLage(m + V2{2.7f * k, HU_REIHE}, 0, k * 1.3f, 0);
    } else {
        int n = 0;
        for (int k = 0; k < int(s.k.size()); k++) {
            const auto& q = s.k[size_t(k)];
            const V2 o = w.huOrt(k);
            const float hebt = huHeben(w, k), wackelt = s.phase == HU_MISCHT && q.von != q.platz ? 1.f : 0.f;
            const float ruck = s.phase == HU_WAEHLT && std::find(s.wahl.begin(), s.wahl.end(), k) != s.wahl.end() ? .05f * sinf(w.takt * .5f) : 0;
            if (wackelt > 0) hin += o.x - m.x, n++;
            krugLage(o, hebt, k * 1.3f, wackelt * .09f * (q.platz > q.von ? -1.f : 1.f) * sinf(PI * std::min(1.f, float(s.t) / s.dauer)) + ruck);
            if (hebt <= .02f) continue;
            if (q.dattel >= 0) {
                const bool froh = s.phase == HU_HOCH && s.gut[size_t(q.dattel)] > 0;
                dattelLage(o, froh ? .35f + .25f * fabsf(sinf(zeit * 5)) : 0, q.dattel, zeit * (froh ? 3 : .8f), 1.25f * std::min(1.f, hebt * 3));
            } else if (s.phase != HU_ZEIGT)
                mausLage(o, .3f * sinf(zeit * 3 + k), zeit, true);
        }
        if (n) hin /= n;
    }
    const bool jubelt = an && (s.fertig || (s.phase == HU_HOCH && std::any_of(s.gut.begin(), s.gut.end(), [](int g) { return g < 0; })));
    fipsX += (hin - fipsX) * .08f;
    fipsLage({m.x + fipsX, m.z + HU_REIHE - 2.9f}, .1f * sinf(zeit), zeit, jubelt || (an && s.phase == HU_MISCHT));
    (void)vorbei;
}
static void huBoden(const Welt& w) {
    if (!w.huLaeuft()) return;
    const auto& s = w.huetchen;
    const float T = w.takt;
    if (s.phase == HU_ZEIGT || s.phase == HU_MISCHT) {  // bis hierher, sonst steht einer im Bild
        const V2 m = w.feldMitte();
        viereck({m.x - 12, m.z + .42f}, {m.x - 12, m.z + .56f}, {m.x + 12, m.z + .56f}, {m.x + 12, m.z + .42f}, .05f, mitA(GOLDGELB, .5f));
    }
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv) continue;
        if (s.wahl[size_t(i)] >= 0) kreis(w.huOrt(s.wahl[size_t(i)]), .06f, 1.05f + .05f * sinf(T * .15f), SPF[i], .16f, .3f);
        else if (s.phase == HU_WAEHLT && !p.computer) {  // was er gerade nehmen würde
            int b = -1;
            float nah = 1.75f;
            for (int k = 0; k < int(s.k.size()); k++)
                if (const float d = laenge(w.huOrt(k) - p.pos); d < nah && std::find(s.wahl.begin(), s.wahl.end(), k) == s.wahl.end()) nah = d, b = k;
            if (b >= 0) kreis(w.huOrt(b), .055f, .95f, mitA(SPF[i], .6f), .09f, .1f);
        }
    }
}
static void huZeichen(const Welt& w) {
    if (!w.huLaeuft() || w.wellenPause > 0 || w.wahlZeit) return;
    const auto& s = w.huetchen;
    for (int k = 0; k < int(s.k.size()); k++) {  // Zeichen des Mitspielers an seiner Dattel und an seinem Krug
        const V2 o = w.huOrt(k);
        const int wem = s.k[size_t(k)].dattel;
        if (wem >= 0 && huHeben(w, k) > .6f && s.phase == HU_ZEIGT) {
            const Vector2 b = bildOrt({o.x, .2f, o.z + 1.1f}, kam);
            spielerForm(wem, b.x, b.y, 15, 1);
        }
        for (int i = 0; i < 4; i++)
            if (w.sp[size_t(i)].aktiv && s.wahl[size_t(i)] == k) {
                const Vector2 b = bildOrt({o.x, 1.9f + 1.75f * huHeben(w, k), o.z}, kam);
                const int seit = huRichtigSeit(w, i);
                spielerForm(i, b.x, b.y - 12 + 4 * sinf(w.takt * .12f), 17, 1);
                if (s.phase == HU_HOCH && seit > 6) viewText(s.gut[size_t(i)] > 0 ? "Richtig!" : "Hihi!", b.x, b.y - 62, 28, s.gut[size_t(i)] > 0 ? Color{170, 240, 150, 255} : LUFTIG, 1);
            }
    }
    if ((bannerZeit > 0 && bannerOben) || s.fertig) return;
    viewText(TextFormat("Runde %d von 3", w.spiel.runde), 150, 18, 26, GOLDGELB, 1);
    viewText(TextFormat("Datteln %d", s.datteln), 150, 48, 24, WHITE, 1);
    if (s.phase == HU_WAEHLT) kuStand(float(s.rest) / float(std::max(1, s.voll)), s.rest < 3 * 60 ? ROT : GOLDGELB, 640, 52, 260);
}
static bool huZeile(const Welt& w) {
    if (w.spiel.art != SA::Huetchen) return false;
    const auto& s = w.huetchen;
    const bool viele = w.spielerzahl() > 1;
    viewText(s.fertig                ? "Fips gibt sich geschlagen!"
             : w.wellenPause > 0     ? "Das Hütchenspiel"
             : s.phase == HU_ZEIGT   ? viele ? "Jeder merkt sich seine eigene Dattel!" : "Merk dir deine Dattel!"
             : s.phase == HU_MISCHT  ? viele ? "Lasst eure Krüge nicht aus den Augen!" : "Lass deinen Krug nicht aus den Augen!"
             : s.phase == HU_WAEHLT  ? viele ? "Lauft zu eurem Krug und drückt Y!" : "Lauf zu deinem Krug und drück Y!"
                                     : "Und hoch damit!",
             640, 8, 30, WHITE, 1);
    return true;
}
// ---------- Anschlüsse ----------
static void oaBild(const Welt& w) { huBild(w); }
static void oaBoden(const Welt& w) {
    for (auto& g : w.ge)
        if (g.lebt && g.art == Art::Loewe && imBlick(g.pos, 34)) loeweBoden(w, g);
    huBoden(w);
}
static void oaTakt(const Welt& w) {
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Loewe || !imBlick(g.pos, 28)) continue;
        if (g.z == GZ::Ansage && g.zahl == 3 && g.t > 20 && w.takt % 2 == 0) {  // Sand fliegt zur Mitte
            const float a = zf() * 6.28f, r = 3 + 2 * zf();
            const V2 q{sinf(a), cosf(a)};
            plus(FA::Staub, g.pos + q * r, .12f, .5f, 30, mitA(zf() < .5f ? SANDHELL : WSSAND, .9f), {-q.x * r / 34 - q.z * .03f, .006f, -q.z * r / 34 + q.x * .03f}, zf() * 360);
        }
        if ((g.zahl == 5 || g.zahl == 0) && w.takt % 3 == 0) plus(FA::Staub, g.pos + V2{zf() - .5f, zf() - .5f} * 1.5f, .2f, .6f, 26, WSSAND, {(zf() - .5f) * .06f, .05f + .05f * zf(), 0}, zf() * 360);
    }
    for (auto& d : w.dinge) {
        if (d.art != DA::Oase || !imBlick(d.pos, 26)) continue;
        if (d.nr == 1 && d.fertig && w.takt % 14 == 0) plus(FA::Stern, d.pos + V2{(zf() - .5f) * 4, (zf() - .5f) * 3}, .4f, .3f, 44, WHITE, {0, .03f, 0});
        if (!d.fertig && w.takt % 9 == 0) plus(FA::Staub, d.pos + V2{(zf() - .5f) * 5, 1 - 3 * zf()}, .2f, .3f, 50, mitA(LUFTIG, .55f), {0, .03f, 0}, zf() * 360);  // heiße Luft steigt auf
    }
    const auto& s = w.huetchen;
    if (w.huLaeuft() && s.phase == HU_MISCHT && w.takt % 3 == 0)
        for (int k = 0; k < int(s.k.size()); k++)
            if (s.k[size_t(k)].von != s.k[size_t(k)].platz) plus(FA::Staub, w.huOrt(k) + V2{(zf() - .5f), .3f}, .08f, .4f, 20, SANDHELL, {0, .012f, 0}, zf() * 360);
}
static void oaKamera(const Welt& w, V2& ziel, float& weit, float& steil) {
    if (w.spiel.art == SA::Huetchen && w.kampf >= 0) ziel = w.feldMitte() + V2{0, -.4f}, weit = 35, steil = .35f;  // steht still, alle Krüge sind im Bild
}
static const char* oaPose(const Welt& w, int i) {
    if (!w.huLaeuft()) return nullptr;
    return w.huetchen.fertig || (w.huetchen.phase == HU_HOCH && w.huetchen.gut[size_t(i)] > 0) ? "Cheer" : nullptr;
}
static bool oaDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "fuchs") return fipsLage(p, dreh, zeit, tut == "jubelt" || tut == "winkt", 1.25f), true;
    if (wer == "loewe") return trichter(p, 1, zeit), loeweLage(p, -.4f, dreh, 1.1f, 0, .3f + .2f * sinf(zeit * 3)), true;
    if (wer == "oase" || wer == "luftoase") {
        const size_t ab = lagen.size();
        oaseTeile(p, zeit * 60, false);
        if (wer == "luftoase") flimmert(ab, zeit * 60, p.x, true);
        return true;
    }
    if (wer == "krug") return krugLage(p, 0, dreh, 0), true;
    if (wer == "dattel") return dattelLage(p, .1f + .05f * sinf(zeit * 3), std::clamp(int(p.x) & 3, 0, 3), zeit, 1.1f), true;
    return false;
}
static bool oaEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    switch (e.art) {
        case EA::LuftWeg: {
            const bool gross = e.wert > 2.5f;  // Palme, Karren oder eine ganze Oase
            ringsum(FA::Staub, o, gross ? 1.2f : .6f, gross ? 16 : 9, gross ? 1.f : .65f, 30, LUFTIG, .07f, .04f), plus(FA::Ring, o, .1f, gross ? 3.f : 1.5f, 18, LUFTIG);
            sagtEinmal("Pffft!", o, LUFTIG);
            return true;
        }
        case EA::OaseLuft:
            ringsum(FA::Staub, o, 1, 20, 1.2f, 36, LUFTIG, .1f, .05f), plus(FA::Ring, o, .1f, 3.6f, 22, LUFTIG);
            melden("Pffft! Alles nur Luft!", {255, 190, 150, 255}, 110);
            return true;
        case EA::OaseEcht:
            for (int k = 0; k < 3; k++) ringsum(FA::Stern, o, .6f + .7f * k, 10, .45f, 44, WHITE, .08f + .02f * k, .09f);
            plus(FA::Funke, o, 1.2f, 4, 18, OASE), melden("Die ist echt! Alle Herzen sind wieder voll", OASE, 150);
            return true;
        case EA::LoeweGraebt:
            ringsum(FA::Staub, o, .2f, 12, .8f, 32, WSSAND, .08f, .06f);
            return true;
        case EA::SogAnsage:
            sagtEinmal("Er zieht! Weg da!", o, GOLDGELB);
            return true;
        case EA::SogZieht:
            wackel = std::max(wackel, .08f);
            return true;
        case EA::Schnapp:
            ringsum(FA::Stern, o, .9f, 8, .4f, 28, WHITE, .08f, .08f), ringsum(FA::Staub, o, .2f, 14, .8f, 30, WSSAND, .11f, .08f), sagtEinmal("Schnapp!", o, Color{255, 150, 130, 255}), wackel = std::max(wackel, .2f);
            return true;
        case EA::KlumpenWurf:
            ringsum(FA::Staub, o, .4f, 6, .5f, 24, WSSAND, .05f, .05f);
            return true;
        case EA::KlumpenDa:
            ringsum(FA::Staub, o, .2f, 14, .8f, 28, WSSAND, .1f, .05f), plus(FA::Ring, o, .07f, 1.7f, 16, SANDHELL), wackel = std::max(wackel, .12f);
            return true;
        case EA::LoeweKlonk:
            plus(FA::Funke, o, .6f, 1.4f, 9, WHITE), sagtEinmal("Klonk!", o, WHITE);
            return true;
        case EA::LoeweRaus:
            ringsum(FA::Staub, o, .3f, 18, 1.f, 36, WSSAND, .12f, .1f), ringsum(FA::Stern, o, 1.2f, 9, .42f, 32, GOLDGELB, .07f, .1f), sagtEinmal("Plumps! Jetzt drauf!", o, GOLDGELB), wackel = std::max(wackel, .22f);
            return true;
        case EA::HuDeckel:
        case EA::HuTausch:
        case EA::HuHoch:
            return true;
        case EA::HuWahl:
            plus(FA::Ring, o, .1f, 6, 24, GOLDGELB);
            return true;
        case EA::HuWaehlt:
            plus(FA::Ring, o, .1f, 1.6f, 14, SPF[i]), ringsum(FA::Staub, o, .1f, 6, .45f, 20, SANDHELL, .05f, .02f);
            return true;
        case EA::HuRichtig:
            ringsum(FA::Stern, o, .8f, 12, .42f, 36, SPF[i], .08f, .1f), plus(FA::Funke, o, .8f, 2.4f, 12, SPF[i]);
            return true;
        case EA::HuFalsch:
            ringsum(FA::Staub, o, .3f, 9, .6f, 26, SANDHELL, .07f, .04f);
            return true;
        case EA::HuVoll:
            for (int k = -2; k < 3; k++) ringsum(FA::Stern, o + V2{k * 3.f, 0}, 1, 5, .42f, 40, GOLDGELB, .07f, .12f);
            if (e.wert > 1.5f) melden("Alle richtig!", GOLDGELB, 90);
            return true;
        case EA::HuNochmal:
            melden(e.nach.x > .5f ? "Fips wartet! Lauft zu einem Krug und drückt Y" : "Noch einmal! Fips mischt jetzt langsamer", {255, 200, 150, 255}, 120);
            return true;
        case EA::HuRunde:
            melden(e.wert < 2.5f ? "Zweite Runde: ein bisschen flinker!" : w.frist() || w.rundeNr() < w.teile() ? "Und noch eine, mit einem Krug mehr!" : "Letzte Runde: ein Krug mehr!", GOLDGELB, 110);
            return true;
        case EA::HuFertig:
            for (int k = -2; k < 3; k++) ringsum(FA::Stern, w.feldMitte() + V2{k * 3.f, HU_REIHE}, 1.2f, 8, .45f, 46, WHITE, .08f, .13f);
            melden("Fips verbeugt sich", GOLDGELB, 130);
            return true;
        default:
            return false;
    }
}
