// 6-3: Feuerwerk und Alles auf einmal. Die Freunde aus den ersten Welten kommen wieder, dazu das Mäusedorf und das Drachentor.
// Regeln in src/sim/feuerwerk.cpp und zugleich.cpp. Wird von glut.h eingebunden
static const Color FW_BUNT[5] = {{255, 214, 96, 255}, {255, 120, 150, 255}, {120, 226, 255, 255}, {170, 246, 140, 255}, {226, 150, 255, 255}};
static const Color GLUTROT{255, 116, 60, 255};
static float fwDreh[3] = {}, fwLichtSeit[FW_HAEUSER] = {}, zgBeben = 0;
static int fwSchuesse[4] = {}, zgNahm[4] = {}, zgWarf[4] = {}, zgHuepfte[4] = {};
static int fwPlatzVon(const Welt& w) { return spielPlatz(w, SA::Feuerwerk); }
static int zgPlatz(const Welt& w) { return spielPlatz(w, SA::Zugleich); }
// ---------- Die vier Freunde ----------
constexpr float FD_KOENIG = 1.02f;  // etwas kleiner als im Bosskampf, die Helden hüpfen auf ihm
static float fdSchleimHoch(const Welt& w) {  // wie hoch er gerade ist, 1: ganz normal
    float hoch = 1 + .03f * sinf(w.takt * .1f);
    for (int i = 0; i < 4; i++)
        if (const int t = w.zg.auf[size_t(i)]; w.zgLaeuft() && t) {
            const float u = float(t) / ZG_HUPF;
            hoch -= .26f * std::max(0.f, 1 - u * 5) + .26f * std::max(0.f, u * 5 - 4), hoch += .1f * std::max(0.f, 1 - fabsf(u - .3f) * 5);
        }
    return std::max(.62f, hoch);
}
static void fdSchleim(V2 p, float y, float dreh, float hoch, float roll, Color ton = WHITE, float ts = 0) {
    auto& k = stelle(T_SK_FREI, p, y, dreh, FD_KOENIG, 0, ton, ts);
    k.form[1] = hoch, k.form[0] = k.form[2] = 1 + (1 - hoch) * .6f, k.form[3] = roll;
    stelle(T_KRONE, p + V2{-roll * 1.4f, 0}, y + 1.68f * FD_KOENIG * hoch, dreh + .2f, FD_KOENIG * 1.1f).form[3] = roll;
}
static void fdYeti(V2 p, float y, float dreh, const YetiHaltung& h, Color ton = WHITE, float ts = 0) {
    Rumpf r;
    r.p = p, r.y = y, r.dreh = dreh, r.s = 1.05f, r.roll = h.roll, r.kipp = h.kipp, r.ton = ton, r.ts = ts;
    yetiFigur(r, h, true, 0, ton, ts);
}
static void fdRitter(V2 p, float y, float dreh, const RiHaltung& h) { riTeile(riPose(bRitterBuch, p, y, {sinf(dreh), cosf(dreh)}, RI_GROSS, h, WHITE, 0)); }
// Freut sich: 0 steht nur da, 1 jubelt
static void fdFreut(int wer, V2 p, float dreh, float T, float froh) {
    const float s = fabsf(sinf(T * .09f + float(wer)));
    if (wer == ZG_SCHLEIM) return fdSchleim(p, froh * .5f * s, dreh, 1 + .05f * sinf(T * .1f) + froh * .1f * s, froh * .06f * sinf(T * .09f));
    if (wer == ZG_YETI) {
        YetiHaltung h;
        h.hoch = 1 + .02f * sinf(T * .05f), h.arm[0] = h.arm[1] = -2.7f * froh, h.raus[0] = h.raus[1] = .3f + .15f * froh * sinf(T * .18f);
        return fdYeti(p, froh * .28f * s, dreh, h);
    }
    if (wer == ZG_GOLEM) {
        GoHaltung h;
        h.y = froh * .3f * s, h.hoch = 1 + .02f * sinf(T * .06f), h.zu = int(T) % 190 < 8, h.roll = froh * .06f * sinf(T * .09f);
        return goKoerper(2, p, dreh, h);
    }
    RiHaltung h;
    h.bild = T * .4f, h.anim = froh > .5f ? "Cheer" : "Idle", h.kopfKipp = .08f * sinf(T * .07f);
    fdRitter(p, 0, dreh, h);
}
// ---------- Feuerwerk ----------
static void fwBild(const Welt& w) {
    const int platz = fwPlatzVon(w);
    if (platz < 0 || !imBlick(lvPunkt(w, platz, {FW_LANG / 2, 0}), 48)) return;
    const auto& s = w.feuerwerk;
    const bool an = w.fwLaeuft() && s.lang > 0, danach = w.kampfZahl > platz || (an && s.fertig);
    const float T = w.takt;
    auto ort = [&](V2 o) { return lvPunkt(w, platz, o); };
    for (int k = 0; k < FW_HAEUSER; k++) {
        if (!imBlick(ort({fwHaus(k), FW_HAUS}), 32)) continue;
        const bool hell = !an || s.licht[size_t(k)];
        const float seit = T - fwLichtSeit[k], ruck = seit >= 0 && seit < 40 ? expf(-seit * .1f) * sinf(seit * .7f) : 0;
        auto& l = stelle(hell ? T_FW_HAUS : T_FW_HAUS_AUS, ort({fwHaus(k), FW_HAUS}), 0, .1f * sinf(float(k) * 2.3f), 1);
        l.form[1] = 1 + .16f * ruck + (danach ? .05f * sinf(T * .16f + float(k)) : 0), l.form[0] = l.form[2] = 1 - .08f * ruck, l.form[3] = .05f * ruck;
        if (hell && fwNacht > .1f) leuchte(ort({fwHaus(k), FW_HAUS + 1}), 3.6f, .75f * fwNacht);
    }
    for (int k = 0; k < 3; k++) {
        const V2 o = ort({fwGolem(k), FW_HAUS});
        if (!imBlick(o, 32)) continue;
        GoHaltung h;
        h.hoch = 1 + .025f * sinf(T * .08f + float(k) * 2), h.zu = (w.takt + k * 47) % 190 < 8;
        if (an && !danach) {
            const float seit = float(s.lang - s.schoss[size_t(k)]);
            h.rohr = seit < 40 ? expf(-seit * .12f) : 0, h.hoch -= seit < 30 ? .16f * expf(-seit * .16f) : 0, h.kipp = -.32f;
        } else if (danach)
            h.y = .3f * fabsf(sinf(T * .1f + float(k)));
        goKoerper(k, o, an && !danach ? fwDreh[k] : (1 - float(k)) * .3f, h);
    }
    const int da = an ? s.freunde : danach ? 3 : 0;  // wer das Feuerwerk schon gesehen hat
    for (int k = 0; k < da; k++) {
        const int wer = std::array{ZG_SCHLEIM, ZG_YETI, ZG_RITTER}[size_t(k)];
        const int seit = an ? s.fertig ? s.fertig : s.steht : 999;
        const float u = k == da - 1 && seit && seit < 999 ? std::min(1.f, float(seit) / 90) : 1;
        const V2 o = fwFreund(k) + V2{0, 7 * (1 - u)};  // kommt von unten angelaufen
        if (imBlick(ort(o), 32)) fdFreut(wer, ort(o), PI * (an && !danach && u >= 1 ? .82f : .1f), T, u < 1 || danach || s.steht || s.kette > 2 ? 1 : .2f);
    }
    if (!an) return;
    int lampe = 0;
    for (auto& f : s.funken) {
        const V2 o = ort(f.o);
        const float dreh = atan2f(f.v.x, f.v.z), rollt = T * .13f + float(f.t % 7);
        if (f.art == 2) {
            auto& l = stelle(T_FW_RIESE, o, .1f + .25f * fabsf(sinf(T * .07f)), dreh + .2f * sinf(T * .05f), 1.15f + .07f * float(f.leben), 0, WHITE, .12f);
            l.form[1] = 1 + .06f * sinf(T * .14f);
        } else if (f.art == 1)
            stelle(T_FW_BROCKEN, o, .35f + .16f * fabsf(sinf(rollt)), dreh, 1.25f, rollt, GLUTROT, f.o.z > f.teilt - 1.4f ? .35f + .3f * sinf(T * .9f) : .1f);
        else
            stelle(T_FW_FUNKE, o, .3f + .22f * fabsf(sinf(rollt)), dreh, 1.2f, rollt * .8f, WHITE, .15f);
        if (f.art && lampe < 2) leuchte(o, 3.4f, .7f), lampe++;
    }
    for (auto& r : s.raketen) {
        const float u = std::min(1.f, float(r.t) / float(r.dauer)), hoch = 1.1f + 7.f * u * (1 - u) * (r.gold ? 1.5f : 1), steigt = 7 * (1 - 2 * u);
        const V2 d = r.nach - r.von;
        stelle(T_FW_RAKETE, ort(r.von + d * u), hoch, atan2f(d.x, d.z), r.gold ? 1.9f : 1.25f, atan2f(std::max(.1f, laenge(d)), steigt), r.gold ? GOLDGELB : SPF[std::clamp(r.wer, 0, 3)], r.gold ? .5f : .25f);
    }
    for (size_t k = s.knalle.size(); k > 0 && lampe < 5; k--, lampe++) leuchte(ort(s.knalle[k - 1].o), s.knalle[k - 1].weit() * 2.6f, .9f);
}
static void fwBoden(const Welt& w) {
    if (!w.fwLaeuft() || !w.feuerwerk.lang) return;
    const auto& s = w.feuerwerk;
    const float T = w.takt;
    for (auto& k : s.knalle) {
        const float r = k.weit(), u = float(k.t) / FW_KNALL;
        const Color c = k.gold ? GOLDGELB : FW_BUNT[size_t(k.nr) % 5];
        if (r < .05f) continue;
        kreis(w.lavaOrt(k.o), .1f, r, c, .24f, .34f), kreis(w.lavaOrt(k.o), .11f, r * .68f, WHITE, .1f, .3f * std::max(0.f, 1 - u)), kreis(w.lavaOrt(k.o), .12f, r * (.4f + .1f * sinf(T * .4f)), c, .12f, 0);
    }
    if (s.fertig || w.wellenPause > 0) return;
    for (auto& f : s.funken) kreis(w.lavaOrt(f.o), .05f, f.art == 2 ? 1.7f : f.art ? .9f : .6f, LAVA, .1f, .28f);
    for (auto& r : s.raketen) kreis(w.lavaOrt(r.nach), .13f, .34f, SPF[std::clamp(r.wer, 0, 3)], .12f, .5f);
    if (s.steht || s.dunkel) return;
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const V2 z = w.lavaOrt(s.ziel[size_t(i)]);
        const bool gold = s.topf >= w.fwTopfVoll();
        const Color c = SPF[i];
        kreis(z, .14f, w.fwWeit(), mitA(c, .7f), .09f, .07f);  // so weit reicht die Leuchtkugel
        kreis(z, .15f, .74f + .05f * sinf(T * .15f), gold ? ColorLerp(c, GOLDGELB, .5f + .5f * sinf(T * .2f)) : c, .2f, .16f);
        for (int k = 0; k < 4; k++) {  // Kreuz
            const V2 e{k == 0 ? 1.f : k == 1 ? -1.f : 0, k == 2 ? 1.f : k == 3 ? -1.f : 0}, q{e.z, -e.x};
            viereck(z + e * .5f + q * .1f, z + e * .5f - q * .1f, z + e * 1.2f - q * .1f, z + e * 1.2f + q * .1f, .16f, c);
        }
        for (int k = 0; k < FW_VORRAT; k++) kreis(z + V2{.56f * float(k - 1), 1.7f}, .16f, .21f, float(k + 1) <= s.vorrat[size_t(i)] + .01f ? c : mitA({60, 46, 80, 255}, .7f), .06f, .9f);
    }
}
static void fwBlume(V2 o, float r, Color c, bool gross) {  // die Leuchtkugel sprüht nach allen Seiten
    const int n = gross ? 22 : 12;
    for (int k = 0; k < n; k++) {
        const float a = 6.28f * float(k) / float(n) + zf() * .3f, v = r * (.05f + .02f * zf());
        plus(FA::Funke, o, 1.f, (gross ? .5f : .36f) + .15f * zf(), 34 + 14 * zf(), k % 3 ? c : WHITE, {sinf(a) * v, .05f + .07f * zf(), cosf(a) * v});
    }
    plus(FA::Ring, o, .5f, r * 1.1f, 18, c);
}
static void fwTakt(const Welt& w) {
    const int platz = fwPlatzVon(w);
    const bool an = w.fwLaeuft() && w.feuerwerk.lang > 0;
    fwNacht += std::clamp((an && w.feuerwerk.fertig < 200 ? 1.f : 0.f) - fwNacht, -.012f, .02f);
    if (platz < 0) return;
    if (!an) return;
    const auto& s = w.feuerwerk;
    for (int k = 0; k < 3; k++) {  // schaut dorthin, wohin zuletzt jemand zielt
        for (int i = 3; i >= 0; i--)
            if (w.sp[size_t(i)].aktiv && w.fwGolemVon(i) == k) {
                const V2 d = s.ziel[size_t(i)] - V2{fwGolem(k), FW_HAUS};
                fwDreh[k] += remainderf(atan2f(d.x, std::min(d.z, -.5f)) - fwDreh[k], 2 * PI) * .16f;
                break;
            }
        if (fabsf(fwDreh[k]) < .01f) fwDreh[k] = PI;
    }
    for (size_t k = 0; k < s.funken.size(); k++) {
        const auto& f = s.funken[k];
        if ((w.takt + int(k)) % (f.art == 2 ? 3 : 6) == 0) plus(FA::Funke, w.lavaOrt(f.o) + V2{(zf() - .5f) * .7f, -.3f}, .5f + .5f * zf(), f.art == 2 ? .5f : .3f, 26, zf() < .5f ? LAVAHELL : LAVA, {(zf() - .5f) * .02f, .05f, -.03f});
    }
    for (auto& r : s.raketen) {
        const float u = float(r.t) / float(r.dauer);
        plus(FA::Funke, w.lavaOrt(r.von + (r.nach - r.von) * u), 1.f + 7.f * u * (1 - u) * (r.gold ? 1.5f : 1), r.gold ? .55f : .34f, 20, r.gold ? GOLDGELB : LAVAHELL, {(zf() - .5f) * .02f, -.02f, 0});
    }
    for (auto& k : s.knalle)
        if (k.gold && k.t < 80 && k.t % 2 == 0) plus(FA::Funke, w.lavaOrt(k.o) + V2{(zf() - .5f) * 10, (zf() - .5f) * 10}, 5.5f, .4f, 60, zf() < .3f ? WHITE : GOLDGELB, {0, -.09f, 0});
    if (s.fertig && s.fertig < 230 && s.fertig % 9 == 0) fwBlume(w.lavaOrt({4 + zf() * 28, -9 + zf() * 11}), 3.2f, FW_BUNT[int(zf() * 4.99f)], true);
}
// ---------- Alles auf einmal ----------
static float zgBogen(float u, float h) { return 4 * h * u * (1 - u); }
static void zgFreundBild(const Welt& w, int platz, int f) {
    const auto& s = w.zg;
    const bool an = w.zgLaeuft(), danach = w.kampfZahl > platz || (an && s.fertig);
    const float T = w.takt;
    const V2 heim = ZG_ORT[size_t(f)];
    auto ort = [&](V2 o) { return lvPunkt(w, platz, o); };
    const auto& q = s.freund[size_t(f)];
    const float zumTor = atan2f(ZG_TOR - heim.x, -heim.z), her = f == ZG_SCHLEIM || f == ZG_RITTER ? .35f : .2f;
    if (!an || danach || !q.da) return fdFreut(f, ort(heim), her, T, danach ? 1 : an && s.tat ? .8f : .1f);
    const int t = s.tat;
    if (t) {  // alle zugleich, bei 120 kracht es
        const V2 tor{ZG_TOR - 2.6f, heim.z * .2f};
        const float hin = std::clamp(float(t - 62) / 58, 0.f, 1.f), rueck = std::clamp(float(t - 128) / 60, 0.f, 1.f), holt = std::min(1.f, float(t) / 60);
        const V2 o = heim + (tor - heim) * (hin - rueck);
        if (f == ZG_SCHLEIM) return fdSchleim(ort(o), hin > 0 && hin < 1 ? zgBogen(hin, 6.5f) : rueck > 0 && rueck < 1 ? zgBogen(rueck, 3) : 0, zumTor, hin > 0 && hin < 1 ? 1.15f : 1 - .3f * holt * (t < 62), 0);
        if (f == ZG_YETI) {  // holt mit beiden Armen aus und wirft einen Riesenschneeball
            YetiHaltung h;
            h.arm[0] = h.arm[1] = t < 88 ? -2.8f * holt : -2.8f + 3.2f * std::min(1.f, float(t - 88) / 10), h.kipp = t < 88 ? -.2f * holt : .25f * std::max(0.f, 1 - float(t - 88) / 40);
            fdYeti(ort(heim), 0, zumTor, h);
            const float u = std::clamp(float(t - 90) / 30, 0.f, 1.f);
            if (t > 20 && u < 1) stelle(T_SCHNEEBALL, ort(heim + (tor - heim) * u), 4.4f + zgBogen(u, 2) - 2.4f * u, T * .1f, 3.4f * holt, T * .12f * u);
            return;
        }
        if (f == ZG_GOLEM) {
            GoHaltung h;
            const float seit = float(t - 98);
            h.hoch = seit < 0 ? 1 + .2f * holt : 1 - .2f * expf(-seit * .1f), h.rohr = seit < 0 ? -.3f * holt : expf(-seit * .08f), h.kipp = -.1f, h.ton = LAVA, h.ts = seit < 0 ? .3f * holt : 0;
            goKoerper(2, ort(heim), zumTor, h);
            const float u = std::clamp(seit / 22, 0.f, 1.f);
            if (seit > 0 && u < 1) stelle(T_FW_RIESE, ort(heim + (tor - heim) * u), 1.6f + zgBogen(u, 1), T * .2f, .9f, 0, WHITE, .2f);
            return;
        }
        RiHaltung h;
        h.anim = hin > 0 && t < 118 ? "Running_A" : t < 62 ? "Taunt" : t < 140 ? "1H_Melee_Attack_Chop" : rueck < 1 ? "Walking_A" : "Cheer", h.bild = t < 118 ? T * .6f : t < 140 ? float(t - 112) * .8f : T * .6f;
        h.schleife = t < 118 || t >= 140;
        return fdRitter(ort(o), 0, rueck > 0 && rueck < 1 ? zumTor + PI : zumTor, h);
    }
    const float freut = q.freut > 0 ? sinf(PI * float(40 - q.freut) / 40) : 0;
    if (f == ZG_SCHLEIM) return fdSchleim(ort(heim), q.bereit ? .3f * fabsf(sinf(T * .12f)) : 0, her, fdSchleimHoch(w) + .06f * freut, .05f * sinf(T * .05f), GOLDGELB, q.bereit ? .1f + .08f * sinf(T * .15f) : 0);
    if (f == ZG_YETI) {  // je heißer, desto röter. Er wedelt sich Luft zu
        const float heiss = q.bereit ? 0 : std::max(0.f, 1 - float(q.hat) / float(std::max(1, w.zgSoll(f))));
        YetiHaltung h;
        h.hoch = 1 + .02f * sinf(T * .1f), h.roll = .05f * heiss * sinf(T * .07f);
        h.arm[0] = q.bereit ? -2.6f : -1.5f * heiss + .5f * heiss * sinf(T * .5f), h.arm[1] = q.bereit ? -2.6f : -1.5f * heiss - .5f * heiss * sinf(T * .5f), h.raus[0] = h.raus[1] = q.bereit ? .4f + .2f * sinf(T * .2f) : .2f;
        return fdYeti(ort(heim), .25f * freut + (q.bereit ? .15f * fabsf(sinf(T * .12f)) : 0), her, h, {255, 120, 90, 255}, .34f * heiss);
    }
    if (f == ZG_GOLEM) {
        const float voll = std::min(1.f, float(q.hat) / float(std::max(1, w.zgSoll(f))));
        GoHaltung h;
        h.hoch = 1 + .02f * sinf(T * .07f) + .1f * voll + .12f * freut, h.zu = !q.bereit && int(T) % (q.hat ? 150 : 60) < (q.hat ? 8 : 30), h.ton = LAVA, h.ts = .16f * voll + (q.bereit ? .08f * sinf(T * .2f) : 0), h.y = q.bereit ? .15f * fabsf(sinf(T * .13f)) : 0;
        return goKoerper(2, ort(heim), her, h);
    }
    RiHaltung h;
    h.bild = T * .4f, h.kopf = q.bereit || q.kopf;
    if (h.kopf) h.anim = q.bereit ? "Cheer" : "Idle", h.kopfDreh = q.kopf ? .5f * sinf(T * .5f) * (1 - float(q.kopf) / 80) : 0, h.kopfKipp = q.kopf ? .3f * sinf(T * .7f) * (1 - float(q.kopf) / 80) : 0;
    else h.anim = "Idle_Combat";
    fdRitter(ort(heim), 0, her + (h.kopf ? 0 : .7f * sinf(T * .03f)), h);  // ohne Kopf tastet er herum
}
static void zgBild(const Welt& w) {
    const int platz = zgPlatz(w);
    if (platz < 0 || !imBlick(lvPunkt(w, platz, {ZG_LANG / 2, 0}), 46)) return;
    const auto& s = w.zg;
    const bool an = w.zgLaeuft(), offen = w.kampfZahl > platz || (an && s.tor >= 3);
    const float T = w.takt;
    auto ort = [&](V2 o) { return lvPunkt(w, platz, o); };
    for (int k = 0; k < 3; k++) stelle(T_GL_FELS, ort(ZG_STEIN[size_t(k)]), 0, 1.1f * float(k), 1.15f);
    stelle(T_ZG_EISSTAPEL, ort(ZG_EIS), 0, -.3f, 1.05f);
    stelle(T_GL_SCHLOT, ort(ZG_SCHLOT), 0, 1, 1.05f, 0, LAVAHELL, .12f + .1f * sinf(T * .1f));
    const V2 tor = ort({ZG_TOR + .3f, 0});
    stelle(T_ZG_BOGEN, tor, 0, .3f, 1);
    if (!offen) {
        const float bebt = zgBeben * .05f * sinf(T * 1.7f);
        stelle(T_ZG_FELS0 + std::clamp(an ? s.tor : 0, 0, 2), tor + V2{bebt, bebt * .5f}, 0, .3f, 1, 0, LAVA, .12f * zgBeben);
    } else if (an && s.fertig) {  // da guckt jemand heraus, blinzelt und zieht sich wieder zurück
        const float raus = std::clamp(float(s.fertig - 20) / 40, 0.f, 1.f) * std::clamp(float(ZG_FERTIG - 24 - s.fertig) / 30, 0.f, 1.f);
        const bool zu = s.fertig % 70 > 62;
        if (raus > .02f) stelle(T_DR_AUGEN, tor + V2{3.4f - 4.f * raus, -.5f}, .2f, -PI / 2 + .9f, .95f).form[1] = zu ? .8f : 1;
        leuchte(tor + V2{2, 0}, 6, .8f);
    }
    for (int f = 0; f < 4; f++)
        if (imBlick(ort(ZG_ORT[size_t(f)]), 32)) zgFreundBild(w, platz, f);
    if (!an) return;
    for (auto& d : s.dinge) {
        const int was = d.art == ZG_YETI ? T_ZG_EIS : d.art == ZG_GOLEM ? T_FW_BROCKEN : T_RI_KOPF;
        const float gr = d.art == ZG_YETI ? 1.05f - .35f * std::min(1.f, float(d.alt) / 900) : d.art == ZG_GOLEM ? 1.05f : RI_GROSS;
        if (d.z == 1) {
            tiefeTraegt(w, d.wer, was, gr, d.t, d.art == ZG_GOLEM && d.t > 50);
            continue;
        }
        const float dreh = float(d.fuer + 2) * 1.3f;
        if (d.z == 2) {
            const float u = std::min(1.f, float(d.t) / ZG_FLUG);
            stelle(was, ort(d.o), 1.6f * (1 - u) + zgBogen(u, 2.4f) + .4f, T * .1f, gr, T * .2f);
        } else if (d.art == ZG_KOPF) {
            const float v = laenge(d.v);
            stelle(was, ort(d.o), .32f + .16f * fabsf(sinf(T * .06f * (1 + v))), v > .5f ? atan2f(d.v.x, d.v.z) : .3f, gr, v > .8f ? fmodf(T * .055f * v, 2 * PI) : .1f * sinf(T * .1f));
        } else
            stelle(was, ort(d.o), d.art == ZG_YETI ? 0 : .3f, dreh, gr, 0, LAVA, d.art == ZG_GOLEM ? std::max(0.f, .3f * (1 - float(d.t) / 900)) : 0);
    }
    for (int f = 1; f < 4; f++)  // der Wunsch schwebt über dem Kopf
        if (w.zgWill(f) && !(f == ZG_RITTER && s.freund[ZG_RITTER].kopf)) {
            const int was = f == ZG_YETI ? T_ZG_EIS : f == ZG_GOLEM ? T_FW_BROCKEN : T_RI_KOPF;
            stelle(was, ort(ZG_ORT[size_t(f)]), (f == ZG_RITTER ? 3.5f : 3.7f) + .12f * sinf(T * .08f + float(f)), T * .03f, f == ZG_RITTER ? 1.f : .8f, .15f, WHITE, .1f);
        }
}
static void zgBoden(const Welt& w) {
    if (!w.zgLaeuft() || w.zg.fertig) return;
    const auto& s = w.zg;
    const float T = w.takt, puls = .1f * sinf(T * .15f);
    std::array<bool, 4> traegt{};
    for (auto& d : s.dinge) {
        if (d.z == 1) traegt[size_t(d.art)] = true;
        if (d.z == 2) kreis(w.lavaOrt(d.nach), .06f, .75f, WHITE, .1f, .2f);
        if (d.z == 0) kreis(w.lavaOrt(d.o), .05f, .72f + .3f * puls, d.art == ZG_YETI ? EISHELL : d.art == ZG_GOLEM ? LAVA : GOLDGELB, .1f, .16f);
    }
    for (int f = 0; f < 4; f++) {
        const V2 o = w.lavaOrt(ZG_ORT[size_t(f)]);
        if (s.freund[size_t(f)].bereit) kreis(o, .05f, 2.1f + puls, GOLDGELB, .14f, .2f);
        else if (w.zgWill(f)) kreis(o, .05f, f == ZG_SCHLEIM ? 2.9f : 2.5f + (traegt[size_t(f)] ? puls * 2 : 0), mitA(WHITE, traegt[size_t(f)] ? .95f : .5f), .09f, traegt[size_t(f)] ? .14f : .03f);
    }
    if (w.zgWill(ZG_YETI)) kreis(w.lavaOrt(ZG_EIS), .05f, 2.2f + puls, EISHELL, .1f, .1f);
    if (w.zgWill(ZG_GOLEM)) kreis(w.lavaOrt(ZG_SCHLOT), .05f, 2.1f + puls, LAVA, .1f, .08f);
    if (zgBeben > .05f && !s.tat)  // hier bläst es einen nicht weg
        for (V2 m : ZG_STEIN) {
            const V2 a = w.lavaOrt(m + V2{-3.2f, -1.5f});
            const Color c = mitA({130, 255, 150, 255}, .4f + .25f * sinf(T * .25f));
            viereck(a, a + V2{2.5f, 0}, a + V2{2.5f, 3}, a + V2{0, 3}, .06f, c);
        }
}
static void zgTakt(const Welt& w) {
    const auto& s = w.zg;
    const bool an = w.zgLaeuft();
    zgBeben = std::max(0.f, zgBeben - .01f);
    if (!an) return;
    if (const int platz = zgPlatz(w); platz >= 0 && w.zgWill(ZG_YETI) && w.takt % 14 == 0) plus(FA::Funke, w.lavaOrt(ZG_ORT[ZG_YETI]) + V2{(zf() - .5f) * 1.8f, .6f}, 2.6f, .26f, 26, WASSER, {(zf() - .5f) * .05f, .02f, 0});
    if (s.freund[ZG_GOLEM].da && w.takt % (s.freund[ZG_GOLEM].bereit ? 7 : 24) == 0) plus(FA::Staub, w.lavaOrt(ZG_ORT[ZG_GOLEM]), 2.4f, .5f, 40, ASCHE, {0, .05f, 0}, zf() * 360);
    if (w.zgWill(ZG_GOLEM) && w.takt % 5 == 0) plus(FA::Funke, w.lavaOrt(ZG_SCHLOT), .8f, .34f, 34, LAVAHELL, {(zf() - .5f) * .04f, .08f, 0});
    for (int f = 0; f < 4; f++)
        if (s.freund[size_t(f)].bereit && w.takt % 11 == 0) plus(FA::Stern, w.lavaOrt(ZG_ORT[size_t(f)]) + V2{(zf() - .5f) * 2.6f, (zf() - .5f) * 2}, .4f, .3f, 40, GOLDGELB, {0, .05f, 0});
    for (auto& d : s.dinge) {
        if (d.weg) continue;
        const V2 o = d.z == 1 ? w.sp[size_t(d.wer)].pos : w.lavaOrt(d.o);
        const float y = d.z == 1 ? 2.8f : .6f;
        if (d.art == ZG_YETI && w.takt % 16 == 0) plus(FA::Funke, o + V2{(zf() - .5f) * .7f, .2f}, y - .3f, .22f, 24, WASSER, {0, -.05f, 0});
        if (d.art == ZG_GOLEM && w.takt % (d.z == 1 && d.t > 50 ? 3 : 8) == 0) plus(FA::Funke, o + V2{(zf() - .5f) * .6f, 0}, y, .3f, 24, LAVAHELL, {(zf() - .5f) * .03f, .06f, 0});
    }
    if (s.niest > 0 && zgBeben > .3f && w.takt % 3 == 0) plus(FA::Staub, w.lavaOrt({ZG_TOR - 1 - 5 * zf(), (zf() - .5f) * 6}), .4f + 2 * zf(), .5f, 24, ASCHE, {.07f, .01f, 0}, zf() * 360);  // er holt Luft
    if (s.tat == 100) plus(FA::Staub, w.lavaOrt(ZG_ORT[ZG_GOLEM] + V2{1.2f, .8f}), 1.6f, 2, 30, ASCHE, {.05f, .03f, .02f}), wackel = std::max(wackel, .2f);
}
static float zgDeck(const Welt& w, int i) {  // hüpft auf dem Schleimkönig
    const float t = float(w.zg.auf[size_t(i)]), u = t / ZG_HUPF, h = (1.68f * FD_KOENIG + .3f) * fdSchleimHoch(w);
    return t > 0 ? h + zgBogen(u, 2.1f) : w.hopsBogen(i);
}
// ---------- beide zusammen, aufgerufen aus glut.h ----------
static bool fdLaeuft(const Welt& w) { return w.fwLaeuft() || w.zgLaeuft(); }
static float fdDeck(const Welt& w, int i) { return w.zgLaeuft() ? zgDeck(w, i) : w.hopsBogen(i); }
static const char* fdPose(const Welt& w, int i) {
    if (w.hopser.fliegt[size_t(i)] || (w.zgLaeuft() && w.zg.auf[size_t(i)])) return "Jump_Idle";
    return w.fwLaeuft() ? w.feuerwerk.fertig || w.feuerwerk.steht ? "Cheer" : nullptr : w.zg.fertig || w.zg.tat ? "Cheer" : nullptr;
}
static void fdKamera(const Welt& w, V2& ziel, float& weit) {
    if (w.fwLaeuft()) ziel = w.feldMitte() + V2{0, -1.5f}, weit = 46;
    if (w.zgLaeuft()) ziel = w.feldMitte() + V2{.8f, .4f}, weit = 42;
}
static void fdZeichen(const Welt& w, bool frei) {
    auto hilfe = [&](V2 o, float hoch, const char* text, int welche, int i) {
        const Vector2 q = bildOrt({o.x, hoch, o.z}, kam);
        tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 26, 190.f, 600.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, welche);
    };
    if (w.fwLaeuft() && !w.feuerwerk.fertig && w.feuerwerk.lang) {
        const auto& s = w.feuerwerk;
        const bool voll = s.topf >= w.fwTopfVoll();
        if (frei) {
            int hell = 0;
            for (bool b : s.licht) hell += b;
            viewText(TextFormat("Runde %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
            viewText(TextFormat("Häuser %d von %d", hell, FW_HAEUSER), 150, 48, 24, hell < 3 ? Color{255, 150, 120, 255} : WHITE, 1);
            kuStand(float(s.topf) / float(w.fwTopfVoll()), voll && int(w.takt / 10) % 2 ? WHITE : GOLDGELB, 150, 82, 200);
            if (voll) viewText("X: Goldregen!", 150, 102, 24, GOLDGELB, 1);
        }
        if (!s.steht && !s.dunkel && !s.funken.empty())
            for (int i = 0; i < 4; i++) {
                bool schon = false;  // liegen zwei Kreise übereinander, reicht ein Ring
                for (int j = 0; j < i; j++) schon |= w.sp[size_t(j)].aktiv && !w.sp[size_t(j)].computer && fwSchuesse[j] < 3 && laenge(s.ziel[size_t(j)] - s.ziel[size_t(i)]) < 2.2f;
                if (!schon && w.sp[size_t(i)].aktiv && !w.sp[size_t(i)].computer && viewArt[i] && fwSchuesse[i] < 3) hilfe(w.lavaOrt(s.ziel[size_t(i)]), 1.4f, "schießen!", 1, i);
            }
    }
    if (!w.zgLaeuft() || w.zg.fertig || w.zg.tat) return;
    const auto& s = w.zg;
    if (frei) viewText(TextFormat("Runde %d von %d", w.spiel.runde, ZG_RUNDEN), 150, 18, 26, GOLDGELB, 1);
    for (int f = 0; f < 4; f++) {
        const auto& q = s.freund[size_t(f)];
        if (!q.da) continue;
        const V2 o = w.lavaOrt(ZG_ORT[size_t(f)]);
        const Vector2 m = bildOrt({o.x, f == ZG_SCHLEIM ? 4.6f : 4.7f, o.z}, kam);
        const float y = std::max(118.f, m.y);
        if (q.bereit) {
            viewText("Bereit!", m.x, y, 26, GOLDGELB, 1);
            continue;
        }
        const int soll = w.zgSoll(f);
        if (f == ZG_SCHLEIM) {
            viewText("Hüpf auf mir!", m.x, y - 32, 26, WHITE, 1), kuStand(float(q.hat) / float(soll), GOLDGELB, m.x, y, 96);
            continue;
        }
        for (int k = 0; k < soll; k++) DrawTexturePro(tZeichen, zei(k < q.hat ? 3 : 4), {m.x + (float(k) - float(soll - 1) / 2) * 24 - 13, y - 13, 26, 26}, {}, 0, WHITE);
    }
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || w.hopser.fliegt[size_t(i)]) continue;
        const V2 o = w.lavaO(i);
        if (s.auf[size_t(i)]) {
            if (zgHuepfte[i] < 6) hilfe(p.pos, 6.4f, "hüpfen!", 2, i);
            continue;
        }
        if (const int k = w.zgTraegt(i); k >= 0) {
            const auto& d = s.dinge[size_t(k)];
            const V2 r = ZG_ORT[size_t(d.art)] - o;
            if (zgWarf[i] < 3 && w.zgWill(d.art) && ((d.art == ZG_GOLEM && d.t > 30) || (laenge(r) < 8.5f && punkt(norm(r), p.blick) > .75f))) hilfe(p.pos, 3.7f, "werfen!", 1, i);
            continue;
        }
        if (w.zgWill(ZG_SCHLEIM) && laenge(ZG_ORT[ZG_SCHLEIM] - o) < 3.1f) {
            if (zgHuepfte[i] < 6) hilfe(p.pos, 3.4f, "aufspringen!", 2, i);
        } else if (zgNahm[i] < 3) {
            bool da = laenge(ZG_EIS - o) < 2.7f && s.freund[ZG_YETI].da;
            for (auto& d : s.dinge) da |= d.z == 0 && laenge(d.o - o) < 1.9f;
            if (da) hilfe(p.pos, 3.4f, "nehmen", 0, i);
        }
    }
}
static bool fdZeile(const Welt& w) {
    const bool viele = w.spielerzahl() > 1;
    if (w.spiel.art == SA::Feuerwerk) {
        const auto& s = w.feuerwerk;
        const bool riese = std::any_of(s.funken.begin(), s.funken.end(), [](auto& f) { return f.art == 2; });
        viewText(s.fertig                         ? "Was für ein Feuerwerk!"
                 : w.wellenPause > 0              ? "Feuerwerk"
                 : s.dunkel                       ? "Alle Lichter sind aus. Die Mäuse zünden sie wieder an!"
                 : s.steht && w.wertung.dran > 0 ? "Geschafft! Gleich kommen noch mehr Funken"
                 : s.steht                        ? s.freunde == 1 ? "Der Schleimkönig hat das Feuerwerk gesehen!" : "Der Brummelyeti ist auch da!"
                 : s.topf >= w.fwTopfVoll()       ? "Der Topf ist voll: X macht Goldregen!"
                 : riese                          ? viele ? "Ein Riesenfunke! Trefft ihn dreimal!" : "Ein Riesenfunke! Triff ihn dreimal!"
                 : w.spiel.runde > 1              ? viele ? "Dicke Brocken zerfallen: Fangt sie weit oben!" : "Dicke Brocken zerfallen: Fang sie weit oben!"
                                                  : viele ? "Zielt mit dem Stick ein Stück vor die Funken, dann A!" : "Ziel mit dem Stick ein Stück vor die Funken, dann A!",
                 640, 8, 30, WHITE, 1);
        return true;
    }
    if (w.spiel.art != SA::Zugleich) return false;
    const auto& s = w.zg;
    int fertig = 0, da = 0;
    const bool glut = std::any_of(s.dinge.begin(), s.dinge.end(), [](auto& d) { return d.art == ZG_GOLEM && d.z == 1; });
    for (auto& q : s.freund) fertig += q.da && q.bereit, da += q.da;
    viewText(s.fertig            ? "Das Tor ist offen! Da schnieft jemand"
             : w.wellenPause > 0 ? "Alles auf einmal"
             : s.tat             ? "Jetzt alle zusammen!"
             : zgBeben > .3f     ? viele ? "Ha… ha… Schnell hinter einen Stein oder zu einem Freund!" : "Ha… ha… Schnell hinter einen Stein!"
             : glut              ? viele ? "Die Glut ist heiß: Werft sie mit A weiter!" : "Die Glut ist heiß: Wirf sie mit A weiter!"
             : fertig && fertig == da - 1 ? "Nur noch einer!"
             : w.spiel.runde == 1 ? viele ? "Hüpft auf dem Schleimkönig und bringt dem Yeti Eis!" : "Hüpf auf dem Schleimkönig und bring dem Yeti Eis!"
             : w.spiel.runde == 2 ? viele ? "Glut für den Golem, und fangt den Kopf vom Ritter!" : "Glut für den Golem, und fang den Kopf vom Ritter!"
                                  : viele ? "Alle vier auf einmal! Teilt euch auf!" : "Alle vier auf einmal! Wer müde wird, braucht noch etwas",
             640, 8, 30, WHITE, 1);
    return true;
}
static void zgScherben(V2 o, int n) { glBrocken(o + V2{-.6f, 1}, 2, n, T_GL_BROCKEN, .55f), ringsum(FA::Staub, o + V2{-1, .6f}, 1.4f, 14, 1.5f, 40, ASCHE, .12f, .06f); }
static bool fdEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    static const char* const WER[4] = {"Der Schleimkönig", "Der Yeti", "Der Golem", "Der Ritter"};
    switch (e.art) {
        case EA::FwLos:
            for (int k = 0; k < 4; k++) fwSchuesse[k] = 0;
            for (float& t : fwLichtSeit) t = -999;
            for (float& d : fwDreh) d = PI;
            return true;
        case EA::FwNiest:
            sagtEinmal("Hatschi!", o + V2{0, 2}, LAVAHELL), wackel = std::max(wackel, .15f);
            for (int k = 0; k < 10; k++) plus(FA::Staub, o + V2{(zf() - .5f) * 7, zf()}, .5f, .7f + .5f * zf(), 36, ASCHE, {0, .02f, .06f}, zf() * 360);
            return true;
        case EA::FwRiese:
            melden("Ein Riesenfunke! Er braucht drei Treffer", LAVA, 110), wackel = std::max(wackel, .35f);
            return true;
        case EA::FwSchuss:
            fwSchuesse[i]++, plus(FA::Staub, o + V2{0, -.8f}, 1.6f, .9f, 26, ASCHE, {0, .04f, -.02f}, zf() * 360), plus(FA::Funke, o + V2{0, -.8f}, 1.7f, 1.1f, 8, LAVAHELL);
            return true;
        case EA::FwLeer:
            return true;  // das rote X sagt es
        case EA::FwGoldLos:
            fwSchuesse[i]++, plus(FA::Funke, o + V2{0, -.8f}, 1.7f, 2, 12, GOLDGELB), melden("Goldregen!", GOLDGELB, 80);
            return true;
        case EA::FwKnall:
            fwBlume(o, e.nach.x, FW_BUNT[std::max(0, w.feuerwerk.nr) % 5], e.nach.z < .5f);
            return true;
        case EA::FwGold:
            fwBlume(o, e.nach.x, GOLDGELB, true), fwBlume(o, e.nach.x * .6f, WHITE, true), wackel = std::max(wackel, .3f);
            return true;
        case EA::FwTeilt:
            ringsum(FA::Funke, o, .6f, 12, .4f, 26, LAVA, .1f, .08f), sagtEinmal("Knack!", o, LAVA);
            return true;
        case EA::FwTrifft:
            ringsum(FA::Funke, o, 1.4f, 14, .5f, 26, LAVAHELL, .12f, .08f), sagtEinmal(e.nach.x > 1.5f ? "Noch zweimal!" : "Noch einmal!", o, GOLDGELB), wackel = std::max(wackel, .15f);
            return true;
        case EA::FwFaengt:
            if (e.nach.x > 2.5f) sagtEinmal(e.nach.x > 5.5f ? "Riesenkette!" : e.nach.x > 3.5f ? "Super Kette!" : "Kette!", o, GOLDGELB);
            return true;
        case EA::FwHaus:
            fwLichtSeit[std::clamp(int(e.wert), 0, FW_HAEUSER - 1)] = float(w.takt), wackel = std::max(wackel, .25f);
            ringsum(FA::Funke, o, .8f, 14, .5f, 28, LAVA, .1f, .1f), ringsum(FA::Staub, o, .5f, 8, .8f, 34, ASCHE, .07f, .05f), sagtEinmal("Piep! Licht aus!", o, LAVA);
            return true;
        case EA::FwDaneben:
            ringsum(FA::Staub, o, .2f, 6, .5f, 24, ASCHE, .05f, .04f);
            return true;
        case EA::FwLicht:
            for (int k = 0; k < FW_HAEUSER; k++)
                if (laenge(w.lavaOrt({fwHaus(k), FW_HAUS}) - o) < .5f) fwLichtSeit[k] = float(w.takt);
            ringsum(FA::Stern, o, 1.6f, 9, .45f, 40, GOLDGELB, .07f, .09f);
            return true;
        case EA::FwTopf:
            melden("Der Topf ist voll: X macht Goldregen!", GOLDGELB, 110);
            return true;
        case EA::FwDunkel:
            wackel = std::max(wackel, .4f), melden("Oh nein, alles dunkel!", LAVA, 110);
            return true;
        case EA::FwNochmal:
            for (float& t : fwLichtSeit) t = float(w.takt);
            melden("Noch einmal! Jetzt sind es weniger Funken", GOLDGELB, 110);
            return true;
        case EA::FwRunde:
            melden(e.wert < 2.5f ? "Jetzt kommen dicke Brocken!" : w.rundeNr() < w.teile() ? "Noch mehr Funken!" : "Die letzte Runde!", LAVA, 110);
            return true;
        case EA::FwFreund:
            melden(TextFormat("%s kommt!", std::array{"Der Schleimkönig", "Der Brummelyeti", "Der Knochenritter"}[size_t(std::min(i, 2))]), GOLDGELB, 120), ringsum(FA::Stern, o, 1.2f, 10, .45f, 40, GOLDGELB, .09f, .08f);
            return true;
        case EA::FwFertig:
            return true;
        case EA::ZgLos:
            zgBeben = 0;
            for (int k = 0; k < 4; k++) zgNahm[k] = zgWarf[k] = zgHuepfte[k] = 0;
            return true;
        case EA::ZgNimmt:
            zgNahm[i]++, plus(FA::Ring, o, .3f, .9f, 12, WHITE);
            if (int(e.nach.x) == ZG_KOPF) sagtEinmal("Hab dich!", o, GOLDGELB);
            return true;
        case EA::ZgLegt:
        case EA::ZgLandet:
            ringsum(FA::Staub, o, .1f, 6, .4f, 20, ASCHE, .05f, .03f);
            return true;
        case EA::ZgWirft:
            zgWarf[i]++;
            return true;
        case EA::ZgFaengt:
            plus(FA::Ring, o, 2.2f, 1.1f, 14, GOLDGELB), ringsum(FA::Stern, o, 2.2f, 5, .35f, 24, GOLDGELB, .05f, .06f);
            return true;
        case EA::ZgSpuckt:
            ringsum(FA::Funke, o, .9f, 10, .4f, 26, LAVA, .06f, .13f);
            return true;
        case EA::ZgSchmilzt:
            ringsum(FA::Funke, o, i >= 0 && e.wert >= 0 ? 2.4f : .4f, 12, .4f, 28, WASSER, .06f, .03f);
            if (e.wert >= 0) sagtEinmal("Geschmolzen!", o, WASSER);
            return true;
        case EA::ZgAutsch:
            ringsum(FA::Funke, o, 1.6f, 9, .4f, 22, LAVA, .08f, .06f), sagtEinmal("Heiß, heiß!", o, LAVA);
            return true;
        case EA::ZgAuf:
            sagtEinmal("Hui!", o, WHITE);
            return true;
        case EA::ZgDruckt:  // gemerkt! Im Takt leuchtet es golden
            ringsum(FA::Funke, o, .9f, e.nach.x > .5f ? 7 : 4, .28f, 16, e.nach.x > .5f ? GOLDGELB : WHITE, .08f, .03f);
            return true;
        case EA::ZgHuepft:
            zgHuepfte[i] += e.nach.x > .5f;
            ringsum(FA::Funke, o, 1.8f, e.nach.x > 1.5f ? 10 : 5, .35f, 22, e.nach.x > 1.5f ? GOLDGELB : WHITE, .09f, .04f);
            if (e.nach.x > 1.5f) sagtEinmal("Boing!", o, GOLDGELB);
            return true;
        case EA::ZgGibt: {
            const int f = std::clamp(int(e.nach.x), 0, 3);
            if (f == ZG_SCHLEIM) return true;
            ringsum(FA::Stern, o, 2.2f, 8, .4f, 32, f == ZG_YETI ? EISHELL : GOLDGELB, .08f, .08f);
            sagtEinmal(f == ZG_YETI ? "Aaah, kühl!" : f == ZG_GOLEM ? "Mampf! Heiß!" : "Oh, mein Kopf!", o, f == ZG_YETI ? EISHELL : GOLDGELB);
            return true;
        }
        case EA::ZgBereit:
            ringsum(FA::Stern, o, 1.6f, 14, .5f, 44, GOLDGELB, .1f, .1f), plus(FA::Ring, o, .1f, 2.8f, 26, GOLDGELB), melden(TextFormat("%s ist bereit!", WER[i]), GOLDGELB, 90);
            return true;
        case EA::ZgMuede:
            ringsum(FA::Staub, o, 1, 8, .7f, 30, ASCHE, .05f, .03f), melden(TextFormat("%s ist wieder müde!", WER[i]), {190, 214, 255, 255}, 100);
            return true;
        case EA::ZgKopfAb:
            ringsum(FA::Staub, o, .4f, 7, .5f, 24, ASCHE, .06f, .04f), sagtEinmal("Hoppla! Fang mich!", o, WHITE);
            return true;
        case EA::ZgHa:
            zgBeben = 1.9f, sagtEinmal("Ha… ha…", o + V2{-1.5f, 0}, LAVAHELL), melden("Der Drache muss niesen! Schnell in Deckung", LAVA, 120);
            return true;
        case EA::ZgHatschi:
            zgBeben = 0, wackel = std::max(wackel, .8f), sagtEinmal("HATSCHI!", o + V2{-1.5f, 0}, LAVA);
            for (int k = 0; k < 46; k++) plus(k % 3 ? FA::Staub : FA::Funke, o + V2{-1 - zf() * 5, (zf() - .5f) * 13}, .3f + 2.4f * zf(), .6f + .6f * zf(), 44 + 20 * zf(), k % 3 ? ASCHE : LAVAHELL, {-.3f - .25f * zf(), .02f * zf(), 0}, zf() * 360);
            return true;
        case EA::ZgPurzelt:
            sagtEinmal("Uiii!", o, WHITE), ringsum(FA::Staub, o, .4f, 8, .6f, 26, ASCHE, .07f, .04f);
            return true;
        case EA::ZgTat:
            melden("Jetzt alle zusammen!", GOLDGELB, 110);
            return true;
        case EA::ZgKnall:
            zgScherben(o, e.wert > 2.5f ? 22 : 9), wackel = std::max(wackel, e.wert > 2.5f ? 1.3f : .8f), plus(FA::Ring, o + V2{-1, 0}, 1.4f, 5, 24, GOLDGELB), ringsum(FA::Stern, o + V2{-1, .5f}, 2, 14, .6f, 44, GOLDGELB, .14f, .1f);
            melden(e.wert > 2.5f ? "Das Tor ist offen!" : e.wert > 1.5f ? "Es bröckelt! Noch einmal!" : "Rumms! Ein Riss!", GOLDGELB, 110);
            return true;
        case EA::ZgRunde:
            melden(e.wert < 2.5f ? "Jetzt brauchen der Golem und der Ritter Hilfe!" : "Und jetzt alle vier auf einmal!", GOLDGELB, 120);
            return true;
        case EA::ZgFertig:
            for (int k = 0; k < 5; k++) ringsum(FA::Stern, o + V2{-14 + 3 * float(k), 0}, 1.f, 7, .5f, 46, FW_BUNT[k], .09f, .11f);
            return true;
        default:
            return false;
    }
}
