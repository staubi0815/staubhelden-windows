// 6-4: der verschnupfte Drache im Kampf und der Flug auf seinem Rücken. Regeln in src/sim/drache.cpp und flug.cpp. Wird von glut.h eingebunden
static const Color DRTUERKIS{124, 220, 200, 255}, DRROSA{255, 176, 160, 255}, DRSTAUB{206, 192, 200, 255};
static float drHoch = 0, drNicken = 0, drNase = 1, drFort = 0, dfRoll = 0, dfNick = 0, dfFahrt = 0, dfTempo = 0, dfFrei = 0;
static int dfLernt[4][3] = {};
static bool drDa(const Welt& w) { return w.kampf >= 0 && bossDa(w) && w.boss.art == BA::Drache; }
static int dfPlatz(const Welt& w) { return spielPlatz(w, SA::Drachenflug); }
static bool dfFliegt(const Welt& w) { return w.dfLaeuft() && w.flug.uhr > 0 && w.flug.fertig < DF_ENDE; }
struct DrHaltung {
    V2 kopf, wurzel;
    float y = 1, dreh = 0, kipp = 0, roll = 0, nase = 1;          // Kopf
    float wy = 0, wdreh = 0, hebt = -.35f, atmet = 1, neigt = 0;  // Körper, Flügel
    int auge = 0;                                                 // 0 müde, 1 zu, 2 froh
    bool gesund = false;
    Color ton = WHITE;
    float ts = 0;
    SigTon kopfTon, nasenTon;  // Ruß im Gesicht, leuchtende Nase
};
static V2 drLok(V2 m, float dreh, float x, float z) { return m + V2{x * cosf(dreh) + z * sinf(dreh), -x * sinf(dreh) + z * cosf(dreh)}; }
static void drGlied(Vector3 p, float dreh, float kipp, float gr, Color ton, float ts) { stelle(T_DR_GLIED, {p.x, p.z}, p.y, dreh, gr, kipp, ton, ts); }
static void drHals(Vector3 a, Vector3 b, float hoch, int n, float r0, float r1, float schal, Color ton, float ts) {  // im Bogen von a nach b
    const Vector3 c{(a.x + b.x) / 2, std::max(a.y, b.y) + hoch, (a.z + b.z) / 2};
    const float dreh = atan2f(b.x - a.x, b.z - a.z);
    for (int k = 0; k <= n; k++) {
        const float u = float(k) / float(n), v = 1 - u;
        const Vector3 p{v * v * a.x + 2 * u * v * c.x + u * u * b.x, v * v * a.y + 2 * u * v * c.y + u * u * b.y, v * v * a.z + 2 * u * v * c.z + u * u * b.z};
        const float dy = 2 * v * (c.y - a.y) + 2 * u * (b.y - c.y), flach = 2 * v * hypotf(c.x - a.x, c.z - a.z) + 2 * u * hypotf(b.x - c.x, b.z - c.z);
        const float kipp = -atan2f(dy, std::max(.2f, flach)), gr = r0 + (r1 - r0) * u;
        drGlied(p, dreh, kipp, gr, ton, ts);
        if (schal > 0 && k == int(schal * float(n) + .5f)) stelle(T_DR_SCHAL, {p.x, p.z}, p.y, dreh, gr * .98f, kipp * .7f);
    }
}
static void drKopf(V2 p, float y, float dreh, float kipp, float roll, int auge, float nase, bool gesund, float gr, Color ton, float ts, SigTon leuchtet = {}) {
    stelle(auge == 1 ? T_DR_KOPF_ZU : auge == 2 ? T_DR_KOPF_FROH : T_DR_KOPF, p, y, dreh, gr, kipp, ton, ts).form[3] = roll;
    const float ny = 1.3f, nz = 1.95f, vor = nz * cosf(kipp) + ny * sinf(kipp), hoch = ny * cosf(kipp) - nz * sinf(kipp);  // die Nase kippt mit
    const V2 o = drLok(p, dreh, -hoch * sinf(roll) * gr, vor * gr);
    sigAn(stelle(T_DR_NASE, o, y + hoch * cosf(roll) * gr, dreh, gr * nase, kipp, gesund ? DRROSA : Color{255, 90, 70, 255}, gesund ? .75f : std::max(0.f, nase - 1.1f) * .5f), leuchtet);
}
static void drFluegel(V2 m, float y, float dreh, float gr, float hebt, Color ton, float ts, float weit = 2.1f, float z = -2.7f) {
    stelle(T_DR_FLUEGEL_R, drLok(m, dreh, weit, z), y, dreh, gr, 0, ton, ts).form[3] = hebt;
    stelle(T_DR_FLUEGEL_L, drLok(m, dreh, -weit, z), y, dreh, gr, 0, ton, ts).form[3] = -hebt;
}
static void drKoerper(const DrHaltung& h, float T, bool schwanz) {
    auto& r = stelle(T_DR_RUMPF, h.wurzel, h.wy, h.wdreh, 1, h.neigt, h.ton, h.ts);
    r.form[1] = h.atmet, r.form[0] = 1 + (1 - h.atmet) * .5f;
    drFluegel(h.wurzel, h.wy + 3.f * h.atmet, h.wdreh, 1.15f, h.hebt, h.ton, h.ts);
    const V2 a = drLok(h.wurzel, h.wdreh, 0, -.8f), b = drLok(h.kopf, h.dreh, 0, -1.f);
    drHals({a.x, h.wy + 2.1f, a.z}, {b.x, h.y + 1.25f, b.z}, .5f, 5, 1.12f, .86f, .62f, h.ton, h.ts);
    drKopf(h.kopf, h.y, h.dreh, h.kipp, h.roll, h.auge, h.nase, h.gesund, 1.05f, h.kopfTon.s > 0 ? h.kopfTon.c : h.ton, h.kopfTon.s > 0 ? h.kopfTon.s : h.ts, h.nasenTon);
    if (!schwanz) return;
    const float wedelt = .5f * sinf(T * .05f);
    for (int k = 0; k < 5; k++) {
        const float u = float(k) / 5, w = -.2f + 1.9f * u;
        const V2 o = drLok(h.wurzel, h.wdreh, 4.9f * sinf(w) + wedelt * u, -5.2f - 2.9f * cosf(w));
        drGlied({o.x, h.wy + .95f - .5f * u, o.z}, h.wdreh + PI / 2 - w, 0, 1.15f - .7f * u, h.ton, h.ts);
    }
    stelle(T_DR_SPITZE, drLok(h.wurzel, h.wdreh, 5.3f + wedelt, -4.4f), h.wy + .35f, h.wdreh + .2f, .42f, 0, h.ton, h.ts);
}
// Liegt nach dem Kampf auf dem Vorsprung und wartet auf seine Fluggäste
static void drLiegt(V2 m, float T) {
    const V2 o = m + V2{-1, -DF_LIEGT - 3.2f};
    stelle(T_DR_RUECKEN, o, 2.1f, 0, 1).form[1] = 1 + .02f * sinf(T * .05f);
    stelle(T_DR_FLUEGEL_L, o + V2{1.5f, -2.2f}, 1.7f, 0, 1.7f).form[3] = .35f + .05f * sinf(T * .05f);
    drHals({o.x + 7.6f, 1.6f, o.z}, {o.x + 10.4f, 1.5f, o.z + .8f}, .9f, 4, 1.05f, .85f, .6f, WHITE, 0);
    drKopf(o + V2{11.4f, 1.4f}, .1f + .05f * sinf(T * .06f), .6f + .1f * sinf(T * .03f), 0, .04f * sinf(T * .05f), int(T) % 200 < 8 ? 1 : 2, 1, true, 1.05f, WHITE, 0);
    for (int k = 0; k < 5; k++) drGlied({o.x - 9.4f - 1.1f * float(k), 1.1f - .16f * float(k), o.z + .25f * float(k * k) * .3f}, -PI / 2, 0, 1.05f - .13f * float(k), WHITE, 0);
    stelle(T_DR_SPITZE, o + V2{-15.6f, 2.2f}, .4f, -PI / 2 + .7f + .1f * sinf(T * .05f), .5f);
}
static void drKampfBild(const Welt& w) {
    int platz = -1;
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].boss == BA::Drache) platz = int(k);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    if (!imBlick(f.mitte(), 46)) return;
    const float T = w.takt;
    const V2 m = f.mitte(), hf = f.halb();
    for (V2 q : {V2{-13.4f, -10.6f}, {-10.2f, -11.8f}, {12.6f, -11}, {14.2f, -9.8f}, {-16.6f, 4}, {16.4f, 8.4f}}) stelle(T_DR_KNUELL, m + q, 0, q.x * 2, 1.05f + .25f * sinf(q.x * 5));  // so viele Taschentücher
    const bool da = drDa(w), danach = !da && w.kampfZahl > platz;
    DrHaltung h;
    h.wurzel = m - V2{0, hf.z}, h.kopf = h.wurzel + V2{0, DR_RAGT}, h.atmet = 1 + .025f * sinf(T * .05f), h.y = .85f + .08f * sinf(T * .05f), h.auge = w.takt % 190 < 9 ? 1 : 0;
    h.nase = 1.05f + .06f * sinf(T * .08f);
    if (danach) {  // winkt mit den Flügeln und fliegt voraus
        if (drFort >= 1) return;
        const float u = drFort * drFort;
        h.auge = 2, h.gesund = true, h.nase = 1, h.wy = 9 * drFort * drFort, h.y = h.wy + 1.2f, h.hebt = .1f + .8f * sinf(T * .3f);
        const V2 vor = w.drVor(), ab = m - vor * (w.drache.seite ? hf.x : hf.z) + w.drQuer() * (w.drache.quer * .72f);  // von dort, wo er zuletzt lag
        const float von = atan2f(vor.x, vor.z), dreht = std::min(1.f, u * 4);
        h.wdreh = von + (1.45f - von) * dreht, h.dreh = h.wdreh + .3f * dreht * (1 - u);
        h.wurzel = ab + V2{40 * u, -4 * u}, h.kopf = drLok(h.wurzel, h.dreh, 0, DR_RAGT);
        return drKoerper(h, T, true);
    }
    if (!da) {  // schnieft und wartet
        const float zieht = powf(std::max(0.f, sinf(T * .02f)), 6);
        h.nase += .25f * zieht, h.kipp = -.14f * zieht, h.y += .25f * zieht;
        return drKoerper(h, T, true);
    }
    const auto& b = w.boss;
    const auto& s = w.drache;
    const auto& g = w.ge[size_t(b.teil[0])];
    const float t = float(b.t), an = t - float(b.ansage);
    const V2 vor = w.drVor(), quer = w.drQuer();
    for (int k = 0; k < 4; k++) {
        const auto& q = s.fels[size_t(k)];
        if (!q.z) continue;
        const float fall = q.z == 1 ? 1 - float(q.t) / DR_FAELLT : 0;
        auto& l = stelle(q.halt == 1 && q.z == 2 ? T_DR_FELS_RISS : T_DR_FELS, q.o, 13 * fall * fall, float(k) * 1.7f + 5 * fall, 1.08f, 3 * fall);
        if (q.z == 2 && q.t < 0) l.form[3] = .04f * sinf(T);
    }
    for (auto& q : w.gf)  // was der Flügelwind heranrollt
        if (q.lebt && q.form == GF::Bahn && q.wirkt() && b.z == BZ::Angriff && b.angriff == 1) {
            const float u = float(q.t - q.ansage) / float(std::max(1, q.dauer));
            stelle(T_DF_FLUSE, q.pos + (q.nach - q.pos) * u, .15f + .2f * fabsf(sinf(u * 14)), atan2f(vor.x, vor.z), 1.6f, 9 * u, {190, 172, 186, 255}, .5f);
        }
    h.wdreh = atan2f(vor.x, vor.z), h.wurzel = w.drWurzel() + quer * (s.quer * .72f), h.kopf = b.z == BZ::Befreit ? w.drWurzel() + vor * DR_RAGT + quer * s.quer : g.pos;
    for (auto& q : w.gf)  // was er beim Schweben herunterschüttelt
        if (q.lebt && q.form == GF::Kreis && q.von == b.teil[0] && !q.wirkt() && b.angriff == 5) {
            const float u = float(q.t) / float(std::max(1, q.ansage));
            stelle(T_DF_FLUSE, q.nach + (q.pos - q.nach) * u, .3f + 5.f * (1 - u * u), u * 5, 1.7f, 4 * u, {190, 172, 186, 255}, .5f);
        }
    h.dreh = atan2f(g.blick.x, g.blick.z), h.ton = toenung(g).c, h.ts = toenung(g).s * .5f;
    if (g.blitz <= 0 && (w.panzerDa() || b.z == BZ::Wanken)) {
        const SigTon q = w.panzerDa() ? sigPanzerTon(zielPrallt) : sigOffenTon(T);
        h.ton = q.c, h.ts = q.s;
    }
    if (w.panzerDa()) h.roll += .1f * zielPrallt * sinf(zielPrallt * 18) + .05f * sinf(float(zielSchaut) * .9f) * (zielSchaut > 16), h.nasenTon = zielTon(w, w.drNase());
    if (const float u = float(w.takt - s.russ) / 110; u < 1 && b.z != BZ::Wanken) h.kopfTon = {{42, 38, 48, 255}, .72f * std::min(1.f, 2.5f * (1 - u))};
    float y = .75f, kipp = 0;
    if (s.liegt) {
        y = -.12f, kipp = .1f, h.auge = 1, h.hebt = -.6f, h.nase = 1.2f + .06f * sinf(T * .3f);
        h.roll = .12f * sinf(T * .12f);
    }
    if (b.z == BZ::Luecke && w.takt - s.russ < 46) y = .35f, kipp = .2f * fabsf(sinf(T * .3f)), h.auge = 1, h.nase = 1.35f + .1f * sinf(T * .6f);  // hustet
    if (b.z == BZ::Rappelt) y = .75f * std::min(1.f, float(b.t) / 40), kipp = .1f * sinf(T * .9f), h.roll = .1f * sinf(T * .8f), h.auge = b.t < 24 ? 1 : 0, h.hebt = -.3f + .6f * fabsf(sinf(T * .25f));
    if (b.z == BZ::Wandel) y = 1.6f, kipp = -.25f + .1f * sinf(T * .9f), h.auge = 1, h.hebt = .5f * sinf(T * .4f), h.nase = 1.5f;
    if (b.z == BZ::Angriff) {
        if (b.angriff == 0) {  // Ha… haa… haaa…
            const float u = std::clamp(t / float(std::max(1, b.ansage)), 0.f, 1.f), stufe = std::min(2.f, floorf(u / .3f)) / 2, puls = fmodf(u, .3f) / .3f;
            if (an < 0) y = .9f + 1.1f * u + .25f * expf(-puls * 5), kipp = -.18f - .3f * u - .08f * expf(-puls * 4), h.nase = 1.15f + .75f * stufe + .18f * expf(-puls * 5) + .04f * sinf(T * .9f), h.atmet = 1.02f + .12f * u, h.auge = u > .55f, h.hebt = -.3f + .5f * u;
            else y = .15f, kipp = .42f * expf(-an * .05f), h.auge = 1, h.nase = 1.f, h.atmet = .9f + .1f * std::min(1.f, an / 40), h.hebt = .7f * expf(-an * .06f);
        } else if (b.angriff == 1) {
            y = 1.7f, kipp = .06f, h.neigt = -.12f, h.wy = .35f;
            h.hebt = an < 0 ? .9f * std::min(1.f, t / float(std::max(1, b.ansage))) : .2f + .75f * sinf(T * .32f);
        } else if (b.angriff == 2) {
            y = 1.f, h.auge = 0, h.roll = .1f * sinf(T * .12f);
        } else if (b.angriff == 3) {  // hebt ab, fliegt tief über den Platz und setzt auf der neuen Seite auf
            const float geflogen = an - DR_FLUG;
            h.hebt = .15f + .8f * sinf(T * .36f), h.auge = 2, h.kipp = 0;
            if (an < 0) {
                const float u = std::clamp(t / float(std::max(1, b.ansage)), 0.f, 1.f);
                h.wy = 4.2f * u * u, y = h.wy + 1.2f;
            } else if (geflogen < 12) {
                const float u = an / DR_FLUG;
                h.kopf = b.von + (b.nach - b.von) * u + quer * 0.f, h.wy = 4.2f + 6 * std::max(0.f, u - .85f), y = h.wy + .9f;
                const V2 d = norm(b.nach - b.von);
                h.dreh = h.wdreh = atan2f(d.x, d.z), h.kopf = h.kopf + d * 2.4f, h.wurzel = h.kopf - d * 3.2f;
            } else {
                const float u = std::clamp((geflogen - 12) / float(s.sinkt - 12), 0.f, 1.f), r = 1 - u;
                h.wurzel = w.drWurzel(), h.kopf = h.wurzel + vor * DR_RAGT, h.wy = 12 * r * r, y = h.wy + 1.2f, h.dreh = h.wdreh;
                if (u >= 1) h.atmet = 1 - .1f * expf(-(geflogen - float(s.sinkt)) * .2f), h.auge = 0;
            }
        } else if (b.angriff == 5) {  // schwebt mit schweren Flügelschlägen über dem Rand
            h.wy = 3.3f * s.hoch + .25f * s.hoch * sinf(T * .16f), y = h.wy + .9f + .4f * s.hoch, h.hebt = .1f + .8f * sinf(T * .3f) * s.hoch, h.neigt = -.1f * s.hoch, kipp = .22f * s.hoch;
        } else {  // Hicks!
            const int je = std::max(50, b.ansage * 4 / 5);
            const float seit = an < 0 ? -1 : fmodf(an, float(je)), hupf = seit >= 0 && seit < 16 ? sinf(PI * seit / 16) : 0;
            h.wy = .7f * hupf, y = 1 + 1.1f * hupf, h.auge = hupf > 0 ? 1 : 0, h.atmet = 1 + .06f * hupf, h.hebt = -.35f + .8f * hupf, h.nase = 1.1f + .2f * hupf;
        }
    }
    if (b.z == BZ::Zieht) {
        y = .35f, kipp = .08f, h.auge = s.troet ? 1 : 0, h.nase = s.troet ? 1.3f + .3f * sinf(T * .9f) : 1.5f + .1f * sinf(T * .15f), h.hebt = s.troet ? .3f * sinf(T * .8f) : -.5f;
        if (s.troet) h.kipp = 0, kipp = .15f * sinf(T * .7f), y = .5f + .12f * sinf(T * .9f);
        const V2 nase = drLok(h.kopf, h.dreh, 0, 2.5f), von = w.drTuchOrt();
        const float u = s.troet ? 1.f : std::min(1.f, s.zieht), fall = std::max(0.f, 1 - float(s.tuch) / 50);
        auto& l = stelle(T_DR_TUCH, von + (nase - von) * u, .2f + 1.25f * u + 7 * fall, h.dreh + .1f * sinf(T * .05f), 1.15f - .35f * u, -1.25f * u + (s.troet ? .12f * sinf(T * .8f) : 0));
        l.form[1] = 1 + .6f * fabsf(sinf(T * .1f)) * (s.troet ? 1.f : .3f);
    }
    if (b.z == BZ::Befreit) y = 1.1f + .35f * fabsf(sinf(T * .1f)), h.auge = 2, h.gesund = true, h.nase = 1, h.roll = .12f * sinf(T * .1f), h.hebt = .1f + .7f * sinf(T * .25f), h.ts = 0, h.dreh = h.wdreh;
    drHoch += (y - drHoch) * (b.z == BZ::Angriff && (b.angriff == 3 || b.angriff == 5) ? 1.f : .24f), drNicken += (kipp - drNicken) * .3f, drNase += (h.nase - drNase) * .3f;
    h.y = drHoch, h.kipp = drNicken, h.nase = drNase;
    const bool fegt = b.z == BZ::Angriff && b.angriff == 2;
    drKoerper(h, T, !fegt);
    if (!fegt) return;
    // Der Schwanz kommt im hohen Bogen von hinten und wischt quer über den Platz
    const int wischt = s.seite ? 34 : 46, je = b.ansage + wischt + DR_PAUSE;
    const int kk = (b.t - 1) / std::max(1, je);
    const float seit = float((b.t - 1) - kk * je), u = seit < float(b.ansage) ? 0.f : std::min(1.f, (seit - float(b.ansage)) / float(wischt)), raus = std::clamp((seit - float(b.ansage + wischt)) / 14, 0.f, 1.f), rein = std::min(1.f, seit / 20);
    const float weit = w.drBreit(), klopft = seit < float(b.ansage) ? .5f * fabsf(sinf(seit * .2f)) : 0;
    const V2 o = s.feger + s.fegt * (-weit - 1.2f + (2 * weit + 2.4f) * u);
    const float hebt = klopft + 4 * (1 - rein) + 4 * raus;
    const V2 hin = punkt(s.feger - w.drWurzel(), vor) > w.drTief() * .5f ? vor : vor;
    stelle(T_DR_SPITZE, o, .35f + hebt, atan2f(hin.x, hin.z), .95f, .06f, h.ton, h.ts).form[3] = .5f * (s.fegt.x + s.fegt.z) * (u > 0 && u < 1 ? 1.f : 0.f);
    const V2 huefte = drLok(h.wurzel, h.wdreh, punkt(o - h.wurzel, quer) * (s.seite == 0 ? 1.f : s.seite == 1 ? 1.f : -1.f) > 0 ? 2.6f : -2.6f, -5.4f), ende = o - hin * 3;
    const int glieder = std::clamp(int(laenge(ende - huefte) * 1.15f), 9, 26);
    drHals({huefte.x, 1.6f, huefte.z}, {ende.x, .8f + hebt, ende.z}, 4.2f, glieder, 1.3f, .8f, 0, h.ton, h.ts);
}
// ---------- Drachenflug ----------
constexpr int DF_WOLKEN = 20;
static V2 dfWolkeOrt(int k) { return {fmodf(float(k * 37 % 71) + 71 * 40 - dfFahrt * (.75f + .5f * float(k % 5) / 5), 71.f) - 33, float(k * 53 % 47) - 25}; }
static float dfDeckBei(V2 o) { return o.x * tanf(dfNick) - o.z * tanf(dfRoll); }  // der Rücken kippt, alle kippen mit
static void dfBild(const Welt& w) {
    const int platz = dfPlatz(w);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    const float T = w.takt;
    if (!imBlick(m, 46)) return;
    if (!dfFliegt(w)) {
        if (w.kampfZahl >= platz) drLiegt(m, T);
        if (w.kampfZahl > platz || w.dfLaeuft()) stelle(T_DF_SCHLOSS, m + V2{45, -17}, 0, -.25f, 2.1f);
        return;
    }
    const auto& s = w.flug;
    const float holt = s.niest ? float(s.niest) / DF_NIEST : 0, kitzel = s.kitzel;
    for (int k = 0; k < DF_WOLKEN; k++) {  // weit unter ihnen
        const float tief = 6.5f + float(k * 29 % 9);
        stelle(T_DF_WOLKE, m + dfWolkeOrt(k), -tief, 0, 1.7f + .32f * float(k % 6), 0, {255, 214, 206, 255}, .1f + .035f * tief);
    }
    stelle(T_DR_RUECKEN, m, 0, 0, 1, dfRoll).form[3] = dfNick;
    const float schlag = s.art == DF_STURZ && s.t > 60 ? .55f : .05f + .42f * sinf(T * .11f);
    // Die Flügel stehen quer ab, der vordere schlägt nur nach unten, damit er niemanden verdeckt
    stelle(T_DR_FLUEGEL_R, m + V2{1.6f, -2.3f}, -.8f + dfRoll * 2, PI / 2, 2.1f).form[3] = schlag;
    stelle(T_DR_FLUEGEL_L, m + V2{1.6f, 2.3f}, -.9f - dfRoll * 2, PI / 2, 2.1f).form[3] = .32f - .5f * schlag;
    // Kopf: schnuppert, schaut sich um, holt Luft
    const bool los = s.fertig && s.fertig < 40;
    const float schaut = holt || los ? 0 : .3f * sinf(T * .017f), hals = s.wand ? .1f * sinf(T * .4f) * kitzel : 0;
    const V2 kopf = m + V2{12.2f - .8f * holt + (los ? .9f : 0), hals * 2 + (s.art == DF_KURVE ? 1.4f * float(s.seite) * std::min(1.f, float(s.t) / 50) : 0)};
    const float hicks = s.art == DF_HICKS ? s.t < DF_HOLT ? .35f * powf(std::max(0.f, sinf(float(s.t) / DF_HOLT * PI * 3)), 2) : .9f * expf(-float(s.t - DF_HOLT) * .1f) : 0;
    const float y = .1f + 1.3f * holt + hicks + dfDeckBei({11, 0}) - (s.art == DF_STURZ ? .8f : 0) * std::min(1.f, float(s.t) / 40), nase = 1 + .5f * kitzel + .7f * holt + .08f * sinf(T * (.1f + .5f * kitzel)) + .4f * hicks;
    drHals({m.x + 8.f, -.7f + dfDeckBei({8, 0}), m.z}, {kopf.x - 1, y + 1.15f, kopf.z}, .15f, 4, 1.15f, .9f, .75f, WHITE, 0);
    drKopf(kopf, y, PI / 2 + schaut + hals, los ? .4f : -.45f * holt - .3f * hicks, .1f * sinf(T * .04f), holt > .4f || los || hicks > .5f ? 1 : s.fertig || (kitzel < .35f && !s.wand) ? 2 : 0, nase, s.fertig > 60, 1.15f, {255, 110, 90, 255}, .12f * kitzel);
    for (int k = 0; k < 7; k++) {  // der Schwanz schlängelt hinterher
        const float u = float(k) / 7;
        drGlied({m.x - 10.4f - 1.25f * float(k), -.9f - .35f * float(k) + dfDeckBei({-9, 0}) + .3f * sinf(T * .07f - u * 3) * u, m.z + 1.5f * u * sinf(T * .06f - u * 3)}, PI / 2, 0, 1.12f - .75f * u, WHITE, 0);
    }
    if (const float x = w.dfWelle(); x < 50 && x > -DF_HINTEN - .5f) {
        auto& l = stelle(T_DR_WELLE, m + V2{x, 0}, dfDeckBei({x, 0}) - .22f, 0, 1);
        l.form[2] = Welt::dfBreit(x) * 1.02f;
        float rest = 1e9f;  // rot, und immer schneller, bis sie beim Nächsten ist
        for (int i = 0; i < 4; i++)
            if (const float ab = x - w.dfO(i).x; w.sp[size_t(i)].aktiv && ab > 0) rest = std::min(rest, ab / (DF_VORN + 2 + DF_HINTEN) * float(w.dfHicks()));
        if (rest < 200) sigAn(l, sigKnalltTon(rest));
    }
    for (auto& f : s.flusen) {
        const float u = std::min(1.f, float(f.t) / DF_SETZT), r = 1 - u, zuckt = float(f.zuckt) / 10;
        auto& l = stelle(T_DF_FLUSE, m + f.o + V2{7 * r * r, -2 * r}, dfDeckBei(f.o) + 5 * r + .08f * fabsf(sinf(T * .14f + f.o.x)), .5f * sinf(T * .05f + f.o.x) + 6 * r, f.gr * 1.15f, 0, WHITE, .7f * zuckt);
        l.form[1] = 1 - .35f * zuckt, l.form[0] = l.form[2] = 1 + .25f * zuckt;
    }
    for (int i = 0; i < 4; i++)  // auf dieser kleinen Wolke landet man weich
        if (w.sp[size_t(i)].aktiv && s.wolke[size_t(i)]) {
            const bool fliegt = w.hopser.fliegt[size_t(i)];
            const V2 o = fliegt ? w.hopser.nach[size_t(i)] : w.sp[size_t(i)].pos;
            stelle(T_DF_WOLKCHEN, o, -.95f + .06f * sinf(T * .1f + float(i)), 0, 1.15f);
        }
    if (s.wand || (s.fertig && s.fertig < 70)) {  // die Staubwand
        const float da = s.wand ? std::min(1.f, float(s.wand) / 60) : 1, weg = s.fertig ? float(s.fertig) / 70 : 0;
        for (int k = 0; k < 17; k++) {
            const float z = -9.6f + 1.2f * float(k), wogt = .5f * sinf(T * .05f + float(k) * 1.7f);
            stelle(T_DF_WOLKE, m + V2{18.6f + 14 * (1 - da) + wogt + 2 * float(k % 2) + weg * weg * 26, z * (1 + weg * 1.6f)}, -1.6f + 1.9f * float(k % 3) + weg * 5 * float(k % 3), float(k), (2.3f + .3f * float(k % 4)) * (1 - weg * .7f), 0, {150, 134, 154, 255}, .62f);
        }
    }
    if (s.fertig > 30) {  // dahinter steht das Schloss
        const float u = std::min(1.f, float(s.fertig - 30) / float(DF_ENDE - 60)), r = 1 - u;
        stelle(T_DF_SCHLOSS, m + V2{15.2f + 26 * r * r, -7.2f}, -2.6f, -.3f, 1.2f + .2f * u);
    }
}
static float dfDeck(const Welt& w, int i) {
    const auto& s = w.flug;
    if (w.hopser.fliegt[size_t(i)] || !dfFliegt(w)) return w.hopsBogen(i);
    if (s.wolke[size_t(i)]) return .02f + .06f * sinf(float(w.takt) * .1f + float(i));
    return dfDeckBei(w.dfO(i));
}
static void drSicher(const Welt& w) {  // liegt über der roten Fläche: Hinter diesen Felsen ist man sicher
    if (!drDa(w) || w.boss.z != BZ::Angriff || w.boss.angriff != 0 || w.boss.t > w.boss.ansage) return;
    const V2 kopf = w.ge[size_t(w.boss.teil[0])].pos;
    const float puls = .5f + .5f * sinf(float(w.takt) * .2f);
    for (auto& f : w.drache.fels) {
        if (f.z != 2) continue;
        const V2 e = norm(f.o - kopf), q{-e.z, e.x}, a = f.o + e * .7f, z = f.o + e * DR_SCHATTEN;
        viereck(a - q * 1.27f, a + q * 1.27f, z + e * .14f + q * 1.69f, z + e * .14f - q * 1.69f, .075f, {255, 255, 255, 255});
        viereck(a - q * 1.15f, a + q * 1.15f, z + q * 1.55f, z - q * 1.55f, .085f, ColorLerp({255, 214, 84, 255}, {255, 240, 150, 255}, puls));
    }
}
static void drBoden(const Welt& w) {
    const float T = w.takt, puls = .5f + .5f * sinf(T * .2f);
    if (drDa(w)) {
        const auto& b = w.boss;
        const auto& s = w.drache;
        const V2 kopf = b.z == BZ::Befreit ? V2{} : w.ge[size_t(b.teil[0])].pos;
        if (b.z == BZ::Zieht && !s.troet && s.tuch > 40) kreis(w.drTuchOrt(), .06f, DR_TUCH + .1f * puls, GOLDGELB, .14f, .16f);
        if (s.liegt) kreis(kopf, .06f, 2.f + .12f * puls, GOLDGELB, .12f, .16f);
    }
    if (!dfFliegt(w)) return;
    const V2 m = w.feldMitte();
    const auto& s = w.flug;
    for (auto& f : s.flusen)
        if (f.t < DF_SETZT) kreis(m + f.o, .06f + dfDeckBei(f.o), .5f * f.gr, {60, 40, 80, 255}, .06f, .22f);
    if (s.art == DF_KURVE)  // Pfeile: hier lang
        for (int k = -2; k < 3; k++) {
            const float v = -float(s.seite), u = fmodf(T * .03f, 1.f) - .5f;
            const V2 o = m + V2{3.6f * float(k) * .97f, v * (.6f + u * 1.8f)};
            const float h = .09f + dfDeckBei(o - m);
            for (float q : {-1.f, 1.f}) viereck(o + V2{0, v * .7f}, o + V2{0, v * .1f}, o + V2{q * .9f, -v * .5f}, o + V2{q * .9f, v * .1f}, h, mitA({255, 250, 214, 255}, 1.f - fabsf(u) * 1.7f));
        }
    if (s.art == DF_STURZ || (s.niest && !s.wand))
        for (float x : DF_ZACKE) kreis(m + V2{x, 0}, .08f + dfDeckBei({x, 0}), 1.5f + .12f * puls, GOLDGELB, .12f, .18f);
    if (s.wand && !s.niest) {
        const float b = Welt::dfBreit(DF_KITZEL);
        viereck(m + V2{DF_KITZEL, -b}, m + V2{DF_VORN - .2f, -Welt::dfBreit(DF_VORN)}, m + V2{DF_VORN - .2f, Welt::dfBreit(DF_VORN)}, m + V2{DF_KITZEL, b}, .07f, mitA(GOLDGELB, .22f + .22f * puls));
    }
}
static void drTakt(const Welt& w) {
    const float T = w.takt;
    if (!drDa(w)) {
        const bool frei = std::any_of(w.plan.kampf.begin(), w.plan.kampf.begin() + std::min(int(w.plan.kampf.size()), w.kampfZahl), [](auto& k) { return k.boss == BA::Drache; });
        drFort = frei ? std::min(1.f, drFort + .0045f) : 0;
        if (frei && drFort < 1 && w.kampf >= 0) drFort = 1;
        drHoch = .75f, drNicken = 0, drNase = 1;
    } else {
        const auto& b = w.boss;
        const auto& s = w.drache;
        const V2 kopf = b.z == BZ::Befreit ? w.drWurzel() + w.drVor() * DR_RAGT : w.ge[size_t(b.teil[0])].pos, m = w.feldMitte();
        if (b.z == BZ::Angriff && b.angriff == 0 && b.t < b.ansage && w.takt % 2 == 0) {  // er saugt die Luft ein
            const float a = (zf() - .5f) * 1.6f, r = 5 + 4 * zf();
            const V2 d = s.weht * cosf(a) + V2{-s.weht.z, s.weht.x} * sinf(a);
            plus(FA::Staub, kopf + d * r, .6f + 1.4f * zf(), .3f + .2f * zf(), 26, mitA(WHITE, .8f), {-d.x * r / 27, .03f, -d.z * r / 27}, zf() * 360);
        }
        if (s.wind > .2f)
            for (int k = 0; k < 2; k++) {
                const V2 o = m + V2{(zf() * 2 - 1) * w.feldHalb().x, (zf() * 2 - 1) * w.feldHalb().z};
                plus(FA::Funke, o, .4f + 2 * zf(), .26f, 24, mitA(WHITE, .8f), {w.drVor().x * .3f, 0, w.drVor().z * .3f});
                if (w.takt % 3 == 0) plus(FA::Staub, o, .3f, .6f, 30, mitA(DRSTAUB, .7f), {w.drVor().x * .16f, .01f, w.drVor().z * .16f}, zf() * 360);
            }
        if (b.z == BZ::Angriff && b.angriff == 2 && w.takt % 2 == 0) {
            const int wischt = s.seite ? 34 : 46, je = b.ansage + wischt + DR_PAUSE, seit = (b.t - 1) % je;
            if (seit > b.ansage && seit < b.ansage + wischt) {
                const float weit = w.drBreit(), u = float(seit - b.ansage) / float(wischt);
                const V2 o = s.feger + s.fegt * (-weit + 2 * weit * u);
                for (int k = 0; k < 3; k++) plus(FA::Staub, o + w.drVor() * ((zf() * 2 - 1) * 3), .3f, .9f + .6f * zf(), 34, DRSTAUB, {s.fegt.x * .08f, .04f, s.fegt.z * .08f}, zf() * 360);
            }
        }
        if (b.z == BZ::Zieht && s.troet && w.takt % 3 == 0) {
            const V2 o = kopf + w.drVor() * 2.4f;
            for (int k = 0; k < 3; k++) plus(FA::Staub, o, 1.4f, .8f + .8f * zf(), 44, k ? DRSTAUB : WHITE, {(zf() - .5f) * .3f, .06f * zf(), w.drVor().z * .1f * zf()}, zf() * 360);
            if (w.takt % 9 == 0) wackel = std::max(wackel, .3f), plus(FA::Ring, o, 1.2f, 3, 18, GOLDGELB);
        }
        if (s.liegt && w.takt % 5 == 0) {  // Sternchen kreisen: jetzt draufhauen
            const float a = T * .12f;
            plus(FA::Stern, kopf + V2{cosf(a) * 1.5f, sinf(a)}, 3.2f, .5f, 22, GOLDGELB, {0, .01f, 0});
        }
        if (b.z != BZ::Zieht && b.z != BZ::Befreit && w.takt % 70 == 0) plus(FA::Funke, kopf + w.drVor() * 2, 1.f, .4f, 40, {170, 230, 240, 255}, {0, -.03f, 0});  // die Nase läuft
        if (b.z == BZ::Befreit && w.takt % 8 == 0) plus(FA::Stern, kopf + V2{(zf() - .5f) * 5, (zf() - .5f) * 3}, 1 + 2 * zf(), .4f, 50, GOLDGELB, {0, .04f, 0});
    }
    if (!dfFliegt(w)) return void((dfRoll = dfNick = 0, dfTempo = .16f));
    const auto& s = w.flug;
    const float voll = s.art == DF_STURZ && s.t > 85 ? .5f : s.zurueck ? -.1f : s.wand ? .05f : s.fertig ? .24f : .17f;
    dfTempo += (voll - dfTempo) * .05f, dfFahrt = fmodf(dfFahrt + dfTempo, 71 * 40.f);
    const float roll = s.art == DF_KURVE ? .13f * float(s.seite) * std::min(1.f, float(s.t) / 55) : .015f * sinf(T * .03f), nick = s.art == DF_STURZ ? -.1f * std::clamp(float(s.t - 30) / 55, 0.f, 1.f) : s.niest ? .05f * float(s.niest) / DF_NIEST : .008f * sinf(T * .04f);
    dfRoll += (roll - dfRoll) * .08f, dfNick += (nick - dfNick) * .08f;
    const V2 m = w.feldMitte();
    if (s.art == DF_STURZ && s.t > 60) plus(FA::Funke, m + V2{zf() * 40 - 16, zf() * 20 - 10}, zf() * 3 - 1, .3f, 20, WHITE, {-.7f, .02f, 0});
    else if (w.takt % 6 == 0) plus(FA::Funke, m + V2{zf() * 44 - 14, zf() * 24 - 12}, zf() * 3 - 2, .2f, 40, mitA(WHITE, .7f), {-.25f - dfTempo * .5f, 0, 0});
    if (s.niest && w.takt % 2 == 0) {
        const float a = (zf() - .5f) * 2, r = 5 + 2 * zf();
        plus(FA::Staub, m + V2{14 + r * cosf(a), r * sinf(a)}, 1 + zf(), .4f, 22, mitA(WHITE, .8f), {-r * cosf(a) / 24, 0, -r * sinf(a) / 24}, zf() * 360);
    }
    if (s.wand && w.takt % 4 == 0) plus(FA::Staub, m + V2{16 + 2 * zf(), zf() * 18 - 9}, 2 * zf(), 1.2f, 40, mitA({150, 134, 154, 255}, .7f), {-.03f, .02f, 0}, zf() * 360);
}
static void drKamera(const Welt& w, V2& ziel, float& weit) {
    if (drDa(w) && w.kampf >= 0) ziel.z -= w.drache.seite ? .4f : 1.7f, weit += w.drache.seite ? 2.f : 3.5f;  // so ein großer Kopf braucht Platz
    if (w.dfLaeuft() && !dfFliegt(w)) ziel.z -= 2.6f, weit += 5;
    if (!dfFliegt(w)) return;
    const auto& s = w.flug;
    const bool vorn = s.wand || s.fertig;
    dfFrei += ((vorn ? 1.f : 0.f) - dfFrei) * .03f;
    if (s.uhr < 3) dfFrei = 0;
    ziel = w.feldMitte() + V2{1.6f + 2.4f * dfFrei, -.3f}, weit = 33 + 3 * dfFrei;
}
static const char* drPose(const Welt& w, int i) {
    if (w.dfLaeuft()) return w.hopser.fliegt[size_t(i)] ? "Jump_Idle" : w.flug.fertig > 50 ? "Cheer" : w.flug.haelt[size_t(i)] ? "Blocking" : nullptr;
    return nullptr;
}
static void drHilfe(const Welt& w, int i, V2 o, float hoch, const char* text, int welche, float voll = 0) {
    const Vector2 q = bildOrt({o.x, hoch, o.z}, kam);
    tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 26, 190.f, 600.f)}, voll, viewArt[i] == 2, text, int(w.takt), voll > 0, welche);
}
static void drZeichen(const Welt& w, bool frei) {
    if (drDa(w) && w.boss.z == BZ::Zieht && !w.drache.troet && w.drache.tuch > 50)
        for (int i = 0; i < 4; i++)
            if (w.sp[size_t(i)].aktiv && !w.sp[size_t(i)].computer && viewArt[i]) drHilfe(w, i, w.sp[size_t(i)].pos, 3.2f, laenge(w.sp[size_t(i)].pos - w.drTuchOrt()) < DR_TUCH ? "ziehen!" : "zum Tuch!", 0, w.drache.haelt[size_t(i)] ? w.drache.zieht : 0);
    if (!dfFliegt(w) || w.flug.fertig || w.flug.uhr < 40) return;
    const auto& s = w.flug;
    if (frei) {
        viewText(TextFormat("Strecke %d von %d", w.spiel.runde, DF_RUNDEN), 150, 18, 26, GOLDGELB, 1);
        kuStand(std::min(1.f, s.weg), WASSER, 150, 52, 190);
        viewText("Kitzel", 150, 72, 24, s.kitzel > .7f && !s.wand ? Color{255, 150, 120, 255} : WHITE, 1);
        kuStand(s.kitzel, s.wand ? GOLDGELB : s.kitzel > .7f && w.takt / 8 % 2 ? WHITE : Color{255, 120, 100, 255}, 150, 106, 190);
    }
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || w.hopser.fliegt[size_t(i)] || s.wolke[size_t(i)]) continue;
        const float ab = w.dfWelle() < 50 ? w.dfWelle() - w.dfO(i).x : 99;
        if (s.art == DF_HICKS && ab > 0 && ab < 5 && !dfLernt[i][0]) drHilfe(w, i, p.pos, 2.9f, "springen!", 2);
        else if ((s.art == DF_STURZ || (s.niest && !s.wand)) && !s.haelt[size_t(i)]) drHilfe(w, i, p.pos, 2.9f, w.dfBeiZacke(i) ? "festhalten!" : "zu einer Zacke!", 0);
        else if (s.wand && !s.niest && w.dfO(i).x > DF_KITZEL && dfLernt[i][2] < 12) drHilfe(w, i, p.pos, 2.9f, "kitzeln!", 1);
        else if (!s.art && !s.wand && dfLernt[i][1] < 3 && std::any_of(s.flusen.begin(), s.flusen.end(), [&](auto& f) { return f.t > DF_SETZT && laenge(f.o - w.dfO(i)) < 2.2f; })) drHilfe(w, i, p.pos, 2.9f, "klopfen!", 1);
    }
}
static void drLeiste(const Welt& w) {  // Schnäuzen: statt der Lebensleiste
    viewText(w.drache.troet ? "Trööööt!" : w.spielerzahl() > 1 ? "Alle ziehen am Taschentuch!" : "Zieh am Taschentuch!", 640, 4, 34, {255, 238, 170, 255}, 1);
    kuStand(w.drache.troet ? 1.f : w.drache.zieht, GOLDGELB, 640, 56, 420);
}
static bool drZeile(const Welt& w) {
    if (w.spiel.art != SA::Drachenflug) return false;
    const auto& s = w.flug;
    const bool viele = w.spielerzahl() > 1;
    viewText(s.fertig > 60                ? "Da ist es: das Schloss des Staubkönigs!"
             : s.fertig                   ? "HATSCHIII!"
             : w.wellenPause > 0          ? "Der Drachenflug"
             : s.wand && s.niest          ? "Ha… haa… haaa…"
             : s.wand                     ? viele ? "Jetzt darf er niesen! Kitzelt ihn vorn am Hals!" : "Jetzt darf er niesen! Kitzel ihn vorn am Hals!"
             : s.niest                    ? viele ? "Oh nein, er muss niesen! Haltet euch fest!" : "Oh nein, er muss niesen! Halt dich fest!"
             : s.art == DF_HICKS          ? viele ? "Schluckauf! Springt mit B über die Welle!" : "Schluckauf! Spring mit B über die Welle!"
             : s.art == DF_KURVE          ? viele ? "Er legt sich in die Kurve: Lauft dagegen!" : "Er legt sich in die Kurve: Lauf dagegen!"
             : s.art == DF_STURZ          ? viele ? "Sturzflug! Haltet Y an einer Zacke!" : "Sturzflug! Halte Y an einer Zacke!"
             : s.kitzel > .6f             ? "Es kitzelt! Schnell, die Flusen müssen weg!"
                                          : viele ? "Klopft ihm die Staubflusen vom Rücken!" : "Klopf ihm die Staubflusen vom Rücken!",
             640, 8, 30, WHITE, 1);
    return true;
}
static void drScherben(V2 o, int n, float y) { glBrocken(o, y, n, T_GL_BROCKEN, .5f), ringsum(FA::Staub, o, .8f, 12, 1.2f, 36, DRSTAUB, .1f, .05f); }
static bool drEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    static const char* const HA[3] = {"Ha…", "Haaa…", "HAAAA…"};
    switch (e.art) {
        case EA::DrFelsFaellt:
            return true;
        case EA::DrFelsLiegt:
            wackel = std::max(wackel, .3f), ringsum(FA::Staub, o, .3f, 12, .9f, 32, ASCHE, .1f, .03f);
            return true;
        case EA::DrFelsKnackt:
            drScherben(o, 3, 1.4f);
            return true;
        case EA::DrFelsWeg:
            drScherben(o, 9, 1.4f);
            return true;
        case EA::DrHa:
            sagtEinmal(HA[std::min(i, 2)], o + V2{0, i % 2 ? -1.f : 0.f}, i > 1 ? LAVAHELL : WHITE);
            if (!i && viewHilfen == 1) melden("Schnell hinter einen Felsen!", GOLDGELB, 80);
            return true;
        case EA::DrHatschi:
            melden("HATSCHI!", GOLDGELB, 60), wackel = std::max(wackel, .9f);
            for (int k = 0; k < 46; k++) {
                const float a = (zf() - .5f) * 1.5f, v = .16f + .3f * zf();
                const V2 d = e.nach * cosf(a) + V2{-e.nach.z, e.nach.x} * sinf(a);
                plus(k % 4 ? FA::Staub : FA::Funke, o + d * 2, .6f + 1.4f * zf(), k % 4 ? 1 + 1.2f * zf() : .5f, 44, k % 3 ? DRSTAUB : WHITE, {d.x * v, .02f * zf(), d.z * v}, zf() * 360);
            }
            return true;
        case EA::DrPlumps:
            wackel = std::max(wackel, .8f);
            for (int k = 0; k < 2; k++) ringsum(FA::Staub, o, .3f, 16, 1.5f, 40, WHITE, .11f + .06f * float(k), .03f);
            return true;
        case EA::FassTrifft:
            wackel = std::max(wackel, .7f);
            for (int k = 0; k < 16; k++) plus(FA::Staub, o + V2{2 * zf() - 1, 2 * zf() - 1}, 1 + 2 * zf(), 1.2f, 50, e.nach.x > .5f ? Color{170, 200, 240, 255} : Color{58, 52, 64, 255}, {.06f * zf() - .03f, .05f, .06f * zf() - .03f});
            if (e.nach.x > .5f)
                for (int k = 0; k < 9; k++) plus(FA::Kette, o + V2{2.4f * zf() - 1.2f, 0}, .5f + 3 * zf(), .16f, 22, k % 2 ? FASSBLAU : BLITZHELL, {o.x + 6 * zf() - 3, .5f + 4 * zf(), o.z + 3 * zf() - 1.5f}, zf() * 99);
            return true;
        case EA::DrSchwebt:
            ringsum(FA::Staub, o, .3f, 16, 1.2f, 40, ASCHE, .16f, .03f);
            return true;
        case EA::DrRichtet:
            if (viewHilfen == 1) melden("Er holt mit den Flügeln aus!", WHITE, 80);
            return true;
        case EA::DrWind:
            wackel = std::max(wackel, .3f);
            return true;
        case EA::DrKlopft:
            ringsum(FA::Staub, o, .2f, 8, .7f, 26, ASCHE, .08f, .03f), wackel = std::max(wackel, .15f);
            return true;
        case EA::DrFegt:
            wackel = std::max(wackel, .35f);
            return true;
        case EA::DrHebt:
            melden("Er hebt ab! Weg aus dem Streifen!", WHITE, 90), ringsum(FA::Staub, o, .3f, 16, 1.2f, 40, ASCHE, .16f, .03f);
            return true;
        case EA::DrFliegt:
            wackel = std::max(wackel, .5f);
            return true;
        case EA::DrLandet:
            wackel = std::max(wackel, .8f), plus(FA::Ring, o, .08f, 5, 24, WHITE), ringsum(FA::Staub, o, .3f, 20, 1.5f, 40, ASCHE, .2f, .04f);
            return true;
        case EA::DrHicks:
            sagtEinmal("Hicks!", o, WHITE), wackel = std::max(wackel, .3f), plus(FA::Staub, o, 1.6f, .7f, 24, WHITE, {0, .06f, 0});
            return true;
        case EA::DrTuch:
            snprintf(banner, 64, "%s", "Da steckt noch etwas!"), snprintf(banner2, 64, "%s", w.spielerzahl() > 1 ? "Haltet alle Y am Taschentuch" : "Halte Y am Taschentuch"), bannerZeit = 190;
            return true;
        case EA::DrPackt:
        case EA::DfPackt:
            plus(FA::Funke, o, 1.2f, .5f, 14, GOLDGELB);
            return true;
        case EA::DrZieht:
            ringsum(FA::Staub, o, .2f, 6, .5f, 22, WHITE, .05f, .02f);
            return true;
        case EA::DrTroet:
            melden("TRÖÖÖÖT!", GOLDGELB, 100), wackel = std::max(wackel, 1.f);
            return true;
        case EA::DfLos:
            for (auto& l : dfLernt) l[0] = l[1] = l[2] = 0;
            return true;
        case EA::DfAnsage:
            sagtEinmal(e.wert < 1.5f ? "Hi… hi…" : e.wert < 2.5f ? "Huiii!" : "Festhalten!", o + V2{2.4f, 0}, WHITE);
            return true;
        case EA::DfHicks:
            sagtEinmal("HICKS!", o + V2{4, 0}, GOLDGELB), wackel = std::max(wackel, .35f);
            return true;
        case EA::DfDrueber:
            dfLernt[i][0]++, plus(FA::Stern, o, .5f, .6f, 24, GOLDGELB, {0, .05f, 0});
            return true;
        case EA::DfKurve:
        case EA::DfSturz:
            wackel = std::max(wackel, .2f);
            return true;
        case EA::DfSetzt:
            ringsum(FA::Staub, o, .3f, 6, .4f, 20, DRSTAUB, .05f, .02f);
            return true;
        case EA::DfKlopft:
            plus(FA::Staub, o, .6f, .8f, 20, DRSTAUB, {0, .04f, 0}, zf() * 360);
            return true;
        case EA::DfFluse:
            if (e.wert >= 0) dfLernt[i][1]++;
            for (int k = 0; k < 9; k++) plus(FA::Staub, o, .5f, .5f + .6f * zf(), 34, k % 2 ? DRSTAUB : WHITE, {-.1f - .1f * zf(), .05f * zf(), (zf() - .5f) * .16f}, zf() * 360);
            plus(FA::Stern, o, .8f, .5f, 26, GOLDGELB, {-.05f, .05f, 0});
            return true;
        case EA::DfWirbelt:
            plus(FA::Ring, o, .4f, 3.3f, 14, WHITE), ringsum(FA::Funke, o, .6f, 10, .4f, 16, WHITE, .16f, .01f);
            return true;
        case EA::DfFaellt:
            ringsum(FA::Staub, o, .6f, 10, .7f, 26, WHITE, .08f, .04f), wackel = std::max(wackel, .35f);
            return true;  // das rote X sagt, warum
        case EA::DfZurueck:
            for (int k = 0; k < 6; k++) plus(FA::Staub, o, 0, .7f, 30, WHITE, {(zf() - .5f) * .1f, -.02f, (zf() - .5f) * .1f}, zf() * 360);
            return true;
        case EA::DfHa:
            sagtEinmal("Ha… haaa…", o + V2{2, -1}, e.wert > .5f ? GOLDGELB : LAVAHELL);
            return true;
        case EA::DfHatschi:
            melden(e.wert > .5f ? "HATSCHIIII!" : "Hatschi!", GOLDGELB, e.wert > .5f ? 110 : 70), wackel = std::max(wackel, e.wert > .5f ? 1.4f : .9f);
            for (int k = 0; k < (e.wert > .5f ? 70 : 36); k++) {
                const float a = (zf() - .5f) * 1.3f, v = .25f + .5f * zf();
                plus(k % 4 ? FA::Staub : FA::Funke, o + V2{4, 0}, 1 + zf(), 1 + 1.4f * zf(), 48, k % 3 ? DRSTAUB : WHITE, {cosf(a) * v, .03f * zf(), sinf(a) * v}, zf() * 360);
            }
            return true;
        case EA::DfWand:
            snprintf(banner, 64, "%s", "Eine Staubwand!"), snprintf(banner2, 64, "%s", w.spielerzahl() > 1 ? "Jetzt soll er niesen: Kitzelt ihn vorn!" : "Jetzt soll er niesen: Kitzel ihn vorn!"), bannerZeit = 190;
            return true;
        case EA::DfKitzelt:
            dfLernt[i][2]++, plus(FA::Funke, o + V2{.6f, 0}, .5f, .4f, 16, DRROSA, {.04f, .06f, 0});
            if (dfLernt[i][2] % 6 == 0) sagtEinmal("Hihihi!", o + V2{4, 0}, WHITE);
            return true;
        case EA::DfRunde:
            snprintf(banner, 64, "Strecke %d", int(e.wert)), snprintf(banner2, 64, "%s", e.wert > 2.5f ? "Jetzt kommt auch noch ein Sturzflug" : "Er legt sich in die Kurve"), bannerZeit = 130;
            return true;
        case EA::DfFertig:
            return true;
        default:
            return false;
    }
}
