// Die große Kugel und der Wichtelturm. Wird nur von view.cpp eingebunden.
struct Dreh3 {  // Drehung im Raum, Zeilen
    float m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    Dreh3 mal(const Dreh3& o) const {
        Dreh3 r;
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++) r.m[i][j] = m[i][0] * o.m[0][j] + m[i][1] * o.m[1][j] + m[i][2] * o.m[2][j];
        return r;
    }
    Vector3 vor(Vector3 v) const {
        return {m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z, m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
                m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z};
    }
    Vector3 zurueck(Vector3 v) const {
        return {m[0][0] * v.x + m[1][0] * v.y + m[2][0] * v.z, m[0][1] * v.x + m[1][1] * v.y + m[2][1] * v.z,
                m[0][2] * v.x + m[1][2] * v.y + m[2][2] * v.z};
    }
};
static Dreh3 drehUm(Vector3 a, float w) {  // a: Länge 1
    const float s = sinf(w), k = cosf(w), t = 1 - k;
    return {{{t * a.x * a.x + k, t * a.x * a.y - s * a.z, t * a.x * a.z + s * a.y},
             {t * a.x * a.y + s * a.z, t * a.y * a.y + k, t * a.y * a.z - s * a.x},
             {t * a.x * a.z - s * a.y, t * a.y * a.z + s * a.x, t * a.z * a.z + k}}};
}
static Dreh3 aufrecht(Vector3 n) {  // stellt die Hochachse auf n
    const float w = acosf(std::clamp(n.y, -1.f, 1.f)), l = sqrtf(n.x * n.x + n.z * n.z);
    return l < .001f ? Dreh3{} : drehUm({n.z / l, 0, -n.x / l}, w);
}
// Zerlegt in Drehung, Kippen und Neigung, wie es das Schattierprogramm rechnet
static void gedreht(Lage& l, const Dreh3& d) {
    l.kipp = asinf(std::clamp(-d.m[1][2], -1.f, 1.f));
    l.form[3] = atan2f(d.m[1][0], d.m[1][1]), l.ort[3] = atan2f(d.m[0][2], d.m[2][2]);
}
struct Klebt {  // steckt in der Kugel
    int was;
    Dreh3 lage;
    Color c;
    int t;
};
struct Flug {  // fliegt im Bogen davon
    int was;
    Vector3 p, v;
    float gr, dreh;
    int t;
};
static Dreh3 kDreh;
static std::vector<Klebt> klebtDran;
static std::vector<Flug> fluege;
static V2 kVorher;
static float kGross = 0;
static int kGeschmolzen = 0;  // vor so vielen Takten, läuft ab
static bool gerollt = false;  // einmal geschoben, dann weiß man, wie es geht
struct Turmteil {
    Vector3 p{0, -9, 0};
    float dreh = 0, kipp = 0, roll = 0;
};
static Turmteil turmTeil[2][WT_GLIEDER];
static int turmZahl[2] = {};
static bool turmDa = false;
static void fliegt(int was, Vector3 p, Vector3 v, float gr) {
    if (fluege.size() < 60) fluege.push_back({was, p, v, gr, zf() * 6, 0});
}
static bool rollWeg() { return kGeschmolzen > 0; }
static bool rollLaeuft(const Welt& w) { return w.spiel.art == SA::Rollen && !w.gewonnen && w.kampf >= 0; }
static bool rollenDing(const Welt& w, const Ding& d) {
    if (d.art != DA::Muetze) return false;
    if (!d.fertig)
        stelle(T_MUETZE, d.pos, .16f + .08f * sinf(w.takt * .06f + d.pos.x), sinf(w.takt * .025f + d.pos.x) * .7f,
               1.15f)
            .form[3] = .12f;
    return true;
}
static void mauerBild(const Welt& w, int nr) {
    const float x = w.rollMauer(nr), m = w.plan.kampf[w.roll.platz].f.mitte().z, T = w.takt;
    if (!imBlick({x, m}, 40)) return;
    const int hoch = std::min(nr, 2) + 2;
    const float ruck = nr == w.roll.nr && w.roll.klein > 50 ? .12f * sinf(T * 1.4f) : 0;
    for (int k = -4; k <= 4; k++) {
        const V2 o{x + .55f + ruck, m + k * 2.f};
        for (int h = 0; h < hoch; h++) stelle((h + k) % 2 ? T_MAUER_LAGE2 : T_MAUER_LAGE, o, h * .96f, 0, 1);
        stelle(T_MAUER_ZINNE, o, hoch * .96f, 0, 1);
        if (k % 2 == 0 || nr == w.teileVon(w.roll.platz) - 1) {  // Wichte hüpfen darauf herum und lachen
            const float t = T * .13f + k * 1.7f + nr, h = std::max(0.f, sinf(t));
            auto& l = stelle(T_WICHT_ROT + (k + 6 + nr) % 3, o + V2{0, .3f}, hoch * .96f + .62f + .35f * h,
                             -PI / 2 + .5f + .3f * sinf(t * .4f), 1.05f);
            l.form[3] = .14f * sinf(t * .5f);
        }
    }
}
static Vector3 kugelPunkt(const Welt& w, Vector3 n) {  // Weltpunkt auf der Kugel in Richtung n
    const auto& k = w.roll;
    return {k.pos.x + n.x * k.r, k.r + n.y * k.r, k.pos.z + n.z * k.r};
}
// Wen die Kugel mitnimmt, der sitzt obenauf und bleibt dort, die Kugel dreht sich unter ihm weg. Mehrere sitzen nebeneinander
static bool rollSitzt(const Welt& w, int i, V2& wo, float& y) {
    if (w.roll.klebt[i] <= 0 || !w.roll.da) return false;
    int n = 0, da = 0;
    for (int k = 0; k < 4; k++)
        if (w.sp[k].aktiv && w.roll.klebt[k] > 0) n += k < i, da++;
    const float x = da < 2 ? 0 : (n - (da - 1) * .5f) * std::min(.62f, .5f / w.roll.r);
    const Vector3 p = kugelPunkt(w, {sinf(x), cosf(x), 0});
    wo = {p.x, p.z + .02f * n}, y = p.y - .1f + .03f * sinf(w.takt * .1f + i);
    return true;
}
static void kugelRollt(const Welt& w) {
    const auto& k = w.roll;
    const float da = std::min(1.f, kGross), schmilzt = k.frist && k.zeit > k.frist ? 1.f : 0.f;
    if (!k.da || k.weg || !imBlick(k.pos, 40)) return;
    const float blitz = w.rollPasst() && rollLaeuft(w) ? .12f + .1f * sinf(w.takt * .2f) : 0;
    auto& l = stelle(T_ROLLKUGEL, k.pos, k.r * da, 0, k.r * da, 0,
                     schmilzt > 0 ? Color{120, 190, 255, 255} : Color{255, 236, 150, 255},
                     schmilzt > 0 ? .2f + .1f * sinf(w.takt * .3f) : blitz);
    gedreht(l, kDreh);
    if (w.aufgabe() == ZS::Schneekugel) sigAn(l, SigTon{SIG_GELB, (k.r < w.turmKugel() ? .2f : .3f) + .3f * sigAtem(float(w.takt))});
    for (auto& q : klebtDran) {
        const Dreh3 d = kDreh.mal(q.lage);
        const Vector3 n = d.vor({0, 1, 0}), p = kugelPunkt(w, {n.x * .93f, n.y * .93f, n.z * .93f});
        if (p.y < .25f) continue;
        const float zappelt = q.was == T_BEIN ? .2f * sinf(w.takt * .12f + q.lage.m[0][1] * 9) : 0;  // baumelt nur, dreht sich mit der Kugel
        for (int s : {-1, 1}) {
            if (q.was != T_BEIN && s > 0) break;
            auto& b =
                stelle(q.was, {p.x, p.z}, p.y, 0, q.was == T_BEIN ? 1.5f : 1.f, 0, q.c, q.was == T_BEIN ? .3f : 0);
            const Dreh3 z = q.was == T_BEIN ? drehUm({1, 0, 0}, zappelt * s).mal(drehUm({0, 0, 1}, -.26f * s))
                                            : drehUm({0, 0, 1}, .5f * zappelt);
            gedreht(b, d.mal(z));
        }
    }
}
static void rollenBild(const Welt& w) {
    const auto& k = w.roll;
    if (k.platz >= 0 && w.kampfZahl <= k.platz)
        for (int nr = rollLaeuft(w) ? k.nr : 0; nr < w.teileVon(k.platz); nr++) mauerBild(w, nr);
    if (k.platz >= 0 && !k.da && w.kampfZahl <= k.platz && imBlick(k.pos, 40))
        stelle(T_ROLLKUGEL, k.pos, RO_KLEIN, .4f, RO_KLEIN);
    kugelRollt(w);
    for (auto& f : fluege) {
        auto& l = stelle(f.was, {f.p.x, f.p.z}, f.p.y, f.dreh, f.gr * std::min(1.f, (100 - f.t) / 20.f), f.t * .13f);
        l.form[3] = f.t * .07f;
    }
}
static void rollenBoden(const Welt& w) {
    const auto& k = w.roll;
    if (!k.da || w.gewonnen || (w.spiel.art == SA::Rollen && w.wellenPause > 0)) return;
    const V2 a = w.feldMitte() - w.feldHalb();
    if (w.kampf >= 0)  // wo sie schon war, ist der Schnee platt
        for (int z = 0; z < k.gz; z++)
            for (int x = 0; x < k.gx; x++) {
                const int rest = k.schnee[size_t(z * k.gx + x)] - w.takt;
                const V2 o = a + V2{x + .5f, z + .5f};
                if (rest <= 0 || !imBlick(o, 21)) continue;
                flach(zei(6), o, .035f, 1.4f, 0, {128, 158, 214, (unsigned char)(88 * std::min(1.f, rest / 400.f))});
            }
    if (k.weg) return;
    flach(zei(6), k.pos, .045f, k.r * 1.5f, 0, {60, 70, 130, 120});
    if (w.aufgabe() == ZS::Schneekugel) {
        if (k.r < w.turmKugel()) kreis(k.pos, .06f, w.turmKugel() + .35f, SIG_GELB, .14f, .06f);  // so groß muss sie noch werden
        else {
            V2 hin = w.ge[size_t(w.boss.vorn())].pos;
            for (int n : w.boss.teil)
                if (n >= 0 && laenge(w.ge[size_t(n)].pos - k.pos) < laenge(hin - k.pos)) hin = w.ge[size_t(n)].pos;
            zielWinkel(k.pos + norm(hin - k.pos) * k.r, hin, float(w.takt));
        }
    }
    if (!rollLaeuft(w) || k.fertig) return;
    const float soll = w.rollSoll(k.nr), T = w.takt;
    if (!w.rollPasst())
        kreis(k.pos, .06f, soll + .35f, {255, 214, 90, 230}, .12f, .06f);
    else {  // groß genug: goldene Winkel zeigen zur Mauer
        const float m = w.rollMauer(k.nr);
        for (float x = k.pos.x + k.r + 1 + fmodf(T * .06f, 2); x < std::min(m - .5f, k.pos.x + 18); x += 2) {
            const V2 o{x, k.pos.z}, e{1, 0}, q{0, 1};
            for (float s : {-1.f, 1.f})
                viereck(o, o + e * -.4f, o + q * (s * .9f) - e * 1.f, o + q * (s * .9f) - e * .6f, .07f,
                        {255, 206, 70, 230});
        }
    }
}
// ---------- Wichtelturm ----------
static float turmStufe(int n, int hoch) { return 1.38f - .3f * n / std::max(1, hoch - 1); }
static float turmHoehe(int n, int hoch) {
    float y = 0;
    for (int k = 0; k < n; k++) y += .6f * turmStufe(k, hoch);
    return y;
}
static void turmSoll(const Welt& w, int nr, int hoch, Turmteil* soll, float& folgt) {
    auto& b = w.boss;
    const float T = w.takt, t = b.t;
    const bool frei = b.z == BZ::Befreit, liegt = laenge(w.turm.kippt[nr]) > 0;
    const V2 o = frei ? b.von : w.ge[b.teil[nr]].pos, blick = frei ? V2{0, 1} : w.ge[b.teil[nr]].blick;
    const float gang = b.z == BZ::Laeuft ? 1.f : 0.f;
    folgt = .3f;
    for (int n = 0; n < hoch; n++) {
        auto& s = soll[n];
        const float y = turmHoehe(n, hoch), wiegt = .06f * n * sinf(T * .05f + n * .5f + nr * 2);
        s = {{o.x + wiegt, y + gang * .22f * fabsf(sinf(T * .19f + nr)), o.z},
             atan2f(blick.x, blick.z),
             0,
             .05f * sinf(T * .07f + n + nr)};
        s.dreh = std::clamp(s.dreh, -1.1f, 1.1f);
        if (frei) {  // alle tanzen im Kreis
            const float a = T * .018f + (nr * 5 + n) * 2 * PI / 9;
            s = {{o.x + 2.1f * sinf(a), .55f * fabsf(sinf(T * .15f + n * 1.3f)), o.z + 1.7f * cosf(a)},
                 a + PI / 2,
                 0,
                 .2f * sinf(T * .15f + n)};
            folgt = .12f;
            continue;
        }
        if (b.z == BZ::Auftritt) {  // einer nach dem anderen springt hinauf
            const float an = 8 + n * 9.f, f = std::clamp((t - an) / 16, 0.f, 1.f);
            const float a = n * 2.4f;
            s.p.x = o.x + (1 - f) * 3 * sinf(a), s.p.z = o.z + (1 - f) * (2 + cosf(a));
            s.p.y = y * f + 5 * f * (1 - f), folgt = .6f;
        } else if (b.z == BZ::Wandel) {  // wackelt, dann fällt alles auseinander und baut sich zweimal auf
            const float r = std::min(1.f, t / 50);
            if (t < 50) s.p.x += .5f * r * sinf(t * .5f) * n / hoch, s.roll = .3f * r * sinf(t * .5f + n);
            folgt = .16f;
        } else if (liegt && b.angriff == 1) {  // Baum fällt!
            const V2 e = w.turm.kippt[nr] - o;
            const float lang = laenge(e), wann = b.ansage + nr * 14.f;
            const V2 r = norm(e);
            float f = 0;
            if (b.z == BZ::Angriff)
                f = t < wann - 12
                        ? -.16f * std::min(1.f, t / (wann - 12))
                        : -.16f + 1.16f * std::min(1.f, (t - wann + 12) / 12) * std::min(1.f, (t - wann + 12) / 12);
            else
                f = std::clamp((b.dauer - t) / 22, 0.f, 1.f);
            const float w2 = f * PI / 2, weit = y + std::max(0.f, f) * (lang - .7f) * (n + .4f) / hoch * .45f;
            s.p = {o.x + r.x * sinf(w2) * weit, .1f + cosf(w2) * y + .2f * std::max(0.f, f),
                   o.z + r.z * sinf(w2) * weit};
            s.kipp = w2 * .95f, s.dreh = atan2f(r.x, r.z), s.roll = f > .9f ? .18f * sinf(T * .25f + n * 2) : 0;
            folgt = .7f;
        } else if (b.z == BZ::Angriff && b.angriff == 2) {  // Polonaise: hüpft herunter und reiht sich ein
            auto& z = w.turm.zug[nr];
            const float f = std::clamp(t / std::max(1, b.ansage) * 1.4f - .4f * n / hoch, 0.f, 1.f),
                        an = f * f * (3 - 2 * f);
            const V2 q = w.turm.laeuft ? z.glied(n) : o - z.vor * (WT_ABSTAND * n),
                     vor = n && w.turm.laeuft ? z.glied(n - 1) - q : z.vor;
            s.p = {o.x + (q.x - o.x) * an, y * (1 - an) + .28f * an * fabsf(sinf(T * .3f + n * .8f)),
                   o.z + (q.z - o.z) * an};
            s.dreh = atan2f(vor.x, vor.z), s.roll = .22f * an * sinf(T * .3f + n * .8f), folgt = .55f;
        } else if (b.z == BZ::Angriff && b.angriff == 0) {  // holt aus und wirft reihum
            s.kipp = .35f * sinf(t * .28f - n * .7f), s.p.y += .1f * fabsf(sinf(t * .28f - n * .7f));
        } else if (b.z == BZ::Angriff && b.angriff == 3 && b.schritt > 2) {
            const bool wirft = (b.schritt % 2 ? 0 : 1) == nr;
            const float an = std::max(1, b.dauer - (62 - 6 * int(w.stufe)));
            if (wirft) s.kipp = t < an ? -.3f * t / an : .5f * expf(-(t - an) * .12f);
        } else if (b.z == BZ::Wanken || (b.z == BZ::Rappelt && t < 24)) {  // ein Haufen Wichte, allen ist schwindlig
            const float a = n * 2.4f + nr, r = .5f + .3f * n;
            s.p = {o.x + r * sinf(a), n < 2 ? .5f * n : .05f, o.z + r * .8f * cosf(a)};
            s.roll = (n % 2 ? .5f : -.5f) + .16f * sinf(T * .2f + n), s.kipp = .2f * sinf(T * .13f + n * 2);
            s.dreh = a * .4f, folgt = .2f;
            if (b.z == BZ::Rappelt) s.p.y += .25f * fabsf(sinf(t * .5f + float(n))), s.roll *= 1.4f;  // rappeln sich auf
            else if (!w.zielFest() && b.dauer - t < 24) s.p = {o.x, y, o.z}, s.roll = 0;
        } else if (b.z == BZ::Luecke)
            s.roll = .14f * sinf(T * .16f + n * .6f);
    }
}
static void turmTaktBild(const Welt& w) {
    const bool da = bossDa(w) && w.boss.art == BA::Wichtelturm;
    if (!da) return void(turmDa = false);
    const bool frei = w.boss.z == BZ::Befreit, zwei = w.boss.teil[1] >= 0;
    for (int nr = 0; nr < 2; nr++) {
        const int hoch = frei ? (nr ? 4 : 5) : nr && !zwei ? 0 : w.turmHoch();
        for (int n = hoch; n < turmZahl[nr] && turmDa && !frei; n++) {  // die sind frei und springen davon
            auto& q = turmTeil[nr][n].p;
            const float a = zf() * 2 * PI;
            fliegt(T_WICHT_FREI + n % 3, q, {.13f * sinf(a), .16f, .1f * cosf(a)}, 1.05f);
        }
        Turmteil soll[WT_GLIEDER];
        float folgt = 1;
        if (hoch) turmSoll(w, nr, hoch, soll, folgt);
        for (int n = 0; n < hoch; n++) {
            auto& i = turmTeil[nr][n];
            if (!turmDa || i.p.y < -5 || n >= turmZahl[nr]) {
                i = nr && turmDa ? turmTeil[0][n % std::max(1, turmZahl[0])] : soll[n];
                if (nr) continue;
            }
            i.p = Vector3Add(i.p, Vector3Scale(Vector3Subtract(soll[n].p, i.p), folgt));
            i.dreh += remainderf(soll[n].dreh - i.dreh, 2 * PI) * folgt;
            i.kipp += (soll[n].kipp - i.kipp) * folgt, i.roll += (soll[n].roll - i.roll) * folgt;
        }
        turmZahl[nr] = hoch;
    }
    turmDa = true;
}
static void turmBild(const Welt& w) {
    auto& b = w.boss;
    Rumpf r;
    bossTon(w, r);
    const bool frei = b.z == BZ::Befreit;
    for (int nr = 0; nr < 2; nr++)
        for (int n = 0; n < turmZahl[nr]; n++) {
            auto& i = turmTeil[nr][n];
            const bool oben = n == turmZahl[nr] - 1 && !nr;
            const int was =
                oben ? (frei ? T_OBERWICHT_FREI : T_OBERWICHT) : (frei ? T_WICHT_FREI : T_WICHT_ROT) + (n + nr) % 3;
            auto& l = stelle(was, {i.p.x, i.p.z}, std::max(0.f, i.p.y), i.dreh, turmStufe(n, turmZahl[nr]), i.kipp,
                             r.ton, r.ts);
            l.form[3] = i.roll;
        }
    if (b.z == BZ::Angriff && b.angriff == 3 && b.schritt > 2 && b.teil[1] >= 0) {  // die Kugel fliegt hin und her
        const V2 x = w.ge[b.teil[0]].pos, y = w.ge[b.teil[1]].pos, von = b.schritt % 2 ? x : y,
                 bis = b.schritt % 2 ? y : x;
        const float flug = 62 - 6 * int(w.stufe), f = std::clamp((b.t - (b.dauer - flug)) / flug, 0.f, 1.f);
        const V2 e = norm(bis - von), o = von + e * .9f + (bis - von - e * 1.8f) * f;
        const float gr = 1.05f * std::min(1.f, .4f + b.t / 30.f);
        stelle(T_ROLLKUGEL, o, gr, atan2f(e.x, e.z), gr, f * laenge(bis - von) / 1.05f);
    }
}
static void turmWartet(V2 p, float zeit) {
    for (int n = 0; n < WT_GLIEDER; n++) {
        const float s = turmStufe(n, WT_GLIEDER);
        stelle(n == WT_GLIEDER - 1 ? T_OBERWICHT : T_WICHT_ROT + n % 3,
               p + V2{.05f * n * sinf(zeit * 1.6f + n * .5f), 0}, turmHoehe(n, WT_GLIEDER), .25f * sinf(zeit * .8f + n),
               s)
            .form[3] = .06f * sinf(zeit * 2 + n);
    }
}
static void rollenTakt(const Welt& w) {
    const auto& k = w.roll;
    if (!k.da) kGross = 0, klebtDran.clear();
    if (w.takt < 2) gerollt = false, fluege.clear();
    if (kGeschmolzen > 0) kGeschmolzen--;
    kGross = std::min(1.f, kGross + .04f);
    if (const V2 d = k.pos - kVorher; laenge(d) > 1)
        kDreh = {};
    else if (laenge(d) > .0005f)
        kDreh = drehUm({d.z / laenge(d), 0, -d.x / laenge(d)}, laenge(d) / std::max(.4f, k.r)).mal(kDreh);
    kVorher = k.pos;
    for (auto& q : klebtDran) q.t++;
    for (auto& f : fluege) {
        f.t++, f.v.y -= .009f, f.p = Vector3Add(f.p, f.v);
        if (f.p.y < .1f && f.v.y < 0) f.p.y = .1f, f.v.y *= -.55f, f.v.x *= .8f, f.v.z *= .8f;
    }
    fluege.erase(std::remove_if(fluege.begin(), fluege.end(), [](auto& f) { return f.t >= 100; }), fluege.end());
    turmTaktBild(w);
    if (!k.da || k.weg) return;
    const float v = laenge(k.v);
    if (v > 1 && w.takt % 4 == 0) {
        const V2 e = norm(k.v), q{e.z, -e.x};
        plus(FA::Staub, k.pos - e * (k.r * .5f) + q * ((zf() - .5f) * 2 * k.r), .15f, .5f + .3f * k.r, 26, SCHNEEWEISS,
             {-e.x * .02f, .02f, -e.z * .02f}, zf() * 360);
    }
    if (k.frist && k.zeit > k.frist && w.takt % 5 == 0)
        plus(FA::Funke, k.pos + V2{(zf() - .5f) * 2 * k.r, k.r * .7f}, k.r * (.4f + zf()), .3f, 24,
             {120, 200, 255, 255}, {0, -.05f, 0});
}
static void rollenZeichen(const Welt& w) {
    const auto& k = w.roll;
    if (!k.da || w.gewonnen || w.wahlZeit || w.wellenPause > 0 || k.weg) return;
    if (rollLaeuft(w) && w.spiel.runde == 0) return;
    if (!gerollt && !k.fertig && !w.hatZiel()) {
        hinPfeil(k.pos, 2 * k.r + .9f, GOLDGELB, w.takt);
        const Vector2 m = bildOrt({k.pos.x, 0, k.pos.z}, kam);
        viewText("Dagegenlaufen!", std::clamp(m.x, 160.f, 1120.f), std::clamp(m.y + 40, 130.f, 600.f), 34, GOLDGELB, 1);
    }
    for (int i = 0; i < 4; i++) {
        if (k.klebt[i] <= 0 || !viewArt[i]) continue;
        int n = 0, da = 0;
        for (int j = 0; j < 4; j++)
            if (k.klebt[j] > 0 && viewArt[j]) n += j < i, da++;
        // Unter der Kugel, sonst verdeckt der Hinweis den, der obenauf sitzt
        const Vector2 m = bildOrt({k.pos.x, 0, k.pos.z + k.r}, kam);
        tastenRing({std::clamp(m.x + (float(n) - float(da - 1) * .5f) * 150, 80.f, 1200.f), std::clamp(m.y + 75, 200.f, 560.f)},
                   1 - float(k.klebt[i]) / RO_KLEBT, viewArt[i] == 2, "strampeln!", w.takt * 2, false, true);
    }
}
static void rollenZeile(const Welt& w) {
    const auto& k = w.roll;
    const float T = w.takt;
    const bool sonne = k.frist && k.zeit > k.frist - 10 * 60;
    viewText(k.fertig             ? "Durch alle Mauern!"
             : w.spiel.runde == 0 ? "Die große Kugel"
             : k.weg              ? "Geschmolzen! Gleich kommt eine neue"
             : w.rollPasst()          ? "Groß genug! Rollt sie durch die Mauer!"
             : sonne              ? "Die Sonne! Schnell noch mehr Schnee!"
                                  : "Rollt sie durch frischen Schnee, bis sie groß genug ist",
             640, 8, 30, WHITE, 1);
    if (k.fertig || w.spiel.runde == 0 || k.weg) return;
    // Rechts: so groß ist sie, so groß muss sie werden
    const float X = 1172, Y = 100, R = 34, f = std::clamp(k.r / w.rollSoll(k.nr), 0.f, 1.1f);
    const bool ja = w.rollPasst();
    DrawCircleV({X, Y}, R + 11, {40, 30, 62, 215});
    DrawRing({X, Y}, R, R + 5, 0, 360, 40, ja ? Color{130, 255, 150, 255} : Color{255, 214, 90, 255});
    DrawCircleV({X, Y}, std::min(R, R * f), {196, 214, 244, 255});
    DrawCircleV({X - R * f * .16f, Y - R * f * .18f}, R * f * .72f, {244, 249, 255, 255});
    if (!k.frist) return;
    // Die Sonne wandert auf sie zu
    const float B = 128, x0 = X - R - 26 - B, v = std::clamp(float(k.zeit) / k.frist, 0.f, 1.f), x = x0 + B * v;
    DrawRectangleRounded({x0 - 20, Y - 14, B + 36, 28}, 1, 8, {40, 30, 62, 200});
    DrawRectangleRounded({x0, Y - 4, B, 8}, 1, 6, {92, 76, 122, 255});
    DrawRectangleRounded({x0, Y - 4, std::max(8.f, B * v), 8}, 1, 6, {255, 170, 70, 255});
    const float g = sonne ? 13 + 2 * sinf(T * .3f) : 11;
    for (int q = 0; q < 8; q++) {
        const float a = q * PI / 4 + T * .01f;
        DrawLineEx({x + sinf(a) * (g + 2), Y + cosf(a) * (g + 2)}, {x + sinf(a) * (g + 7), Y + cosf(a) * (g + 7)}, 4,
                   {255, 206, 70, 255});
    }
    DrawCircleV({x, Y}, g, {255, 206, 70, 255});
    DrawCircleV({x - 2, Y - 2}, g * .6f, {255, 236, 140, 255});
}
static bool rollenEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const Color GRUEN{190, 255, 200, 255};
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    auto stiebt = [&](V2 p, int n, float gr, float hoch, float y = .5f) {
        ringsum(FA::Staub, p, y, n, gr, 34, SCHNEEWEISS, .12f, hoch);
        ringsum(FA::Funke, p, y + .3f, n / 2 + 2, .3f, 30, SCHNEEWEISS, .13f, hoch + .08f);
    };
    auto platzt = [&](V2 p, float r, bool frei) {  // Brocken fliegen, wer daran klebte, auch
        const int n = 6 + int(r * 5);
        for (int k = 0; k < n; k++) {
            const float a = zf() * 2 * PI, v = .06f + .1f * zf();
            fliegt(T_SCHNEEBROCKEN, {p.x, r * (.5f + zf()), p.z}, {v * sinf(a), .1f + .1f * zf(), v * cosf(a)},
                   .6f + .8f * zf());
        }
        int m = 0;
        for (auto& q : klebtDran) {
            if (!frei || q.was == T_BEIN || m > 5) continue;
            const float a = m++ * 1.3f;
            fliegt(T_WICHT_FREI + m % 3, {p.x, r, p.z}, {.13f * sinf(a), .2f, .11f * cosf(a)}, 1.05f);
        }
        klebtDran.clear();
        stiebt(p, 18, 1.f + r * .4f, .08f, r);
    };
    switch (e.art) {
        case EA::SpielRunde:
            if (w.spiel.art != SA::Rollen) return false;
            if (e.wert > 1)
                melden(int(e.wert) < w.teile() ? "Die nächste Mauer ist dicker. Rollt weiter!"
                                  : "Die letzte Mauer! Macht die Kugel riesig",
                       GOLDGELB, 220);
            return true;
        case EA::RollSchiebt:
            gerollt = true;
            sagt("Hau ruck!", o, WHITE);
            return true;
        case EA::RollHappen: {
            const V2 d = norm(o - w.roll.pos);
            const int a = int(e.wert), n = std::max(1, int(e.nach.x));
            static const Color HAUT[4] = {
                {236, 230, 214, 255}, {220, 210, 196, 255}, {150, 110, 190, 255}, {134, 178, 96, 255}};
            for (int s = 0; s < n; s++) {
                const float h = .15f + .5f * s, u = 1 / sqrtf(1 + h * h);
                const Vector3 v = kDreh.zurueck({d.x * u, h * u, d.z * u});
                klebtDran.push_back({a == int(Art::Wicht)   ? T_WICHT_ROT + int(klebtDran.size()) % 3
                                     : a == int(Art::Robbe) ? T_ROBBE
                                                            : T_BEIN,
                                     aufrecht(v), HAUT[std::clamp(a, 0, 3)], int(zf() * 60)});
            }
            if (klebtDran.size() > 12) klebtDran.erase(klebtDran.begin(), klebtDran.end() - 12);
            stiebt(o, 7, .7f, .06f);
            plus(FA::Ring, o, .5f, 1.6f, 14, GOLDGELB);
            sagt(n > 1 ? "Alle auf einmal!" : "Happs!", o, GOLDGELB);
            return true;
        }
        case EA::RollKlein:
            stiebt({o.x - .4f, o.z}, 12, .9f, .06f, 1);
            wackel = std::max(wackel, .4f);
            sagt("Boing!", o + V2{-1.5f, 0}, GOLDGELB);
            if (w.hatZiel()) return sagt("Zu klein!", o, SIG_GELB), true;
            melden("Noch zu klein! Rollt sie durch frischen Schnee", {255, 214, 150, 255}, 170);
            return true;
        case EA::RollBricht: {
            const int nr = std::min(int(e.wert), 2);
            const float m = w.feldMitte().z;
            wackel = 1;
            for (int k = -4; k <= 4; k++) {
                const float z = m + k * 2;
                for (int h = 0; h < nr + 2; h += 1 + (nr > 0))
                    fliegt(T_SCHNEEBROCKEN, {o.x + .5f, h + .5f, z + zf()},
                           {.07f + .12f * zf(), .08f + .12f * zf(), (zf() - .5f) * .16f}, 1.1f + .7f * zf());
                if (k % 2 == 0 || nr == 2)
                    fliegt(T_WICHT_FREI + (k + 6) % 3, {o.x + .5f, nr + 2.5f, z},
                           {.1f + .08f * zf(), .17f + .06f * zf(), (zf() - .5f) * .1f}, 1.05f);
                plus(FA::Staub, {o.x + .5f, z}, 1.2f, 1.3f, 34, SCHNEEWEISS, {.04f, .03f, 0}, zf() * 360);
            }
            plus(FA::Funke, o, 1.5f, 7, 16, WHITE);
            for (int k = 0; k < 2; k++) plus(FA::Ring, o, .1f + k * .4f, 6.f + 3 * k, 26, k ? GOLDGELB : WHITE);
            ringsum(FA::Stern, o, 1.6f, 14, .5f, 50, WHITE, .16f, .14f);
            sagt("KRACH!", o, GOLDGELB);
            return true;
        }
        case EA::RollRumst:
            stiebt(o, 9, .8f, .06f, .8f);
            for (int k = 0; k < 3; k++)
                fliegt(T_SCHNEEBROCKEN, {o.x, 1, o.z}, {(zf() - .5f) * .16f, .12f, (zf() - .5f) * .16f},
                       .5f + .4f * zf());
            wackel = std::max(wackel, .25f);
            sagt("Rumms!", o, {190, 226, 255, 255});
            return true;
        case EA::RollHeld: {
            stiebt(o, 8, .7f, .06f);
            sagt("Huch!", o, {255, 170, 190, 255});
            return true;
        }
        case EA::RollRaus:
            stiebt(o, 8, .7f, .06f);
            sagt("Plopp!", o, GRUEN);
            return true;
        case EA::RollPasst:
            for (int k = 0; k < 2; k++) plus(FA::Ring, o, .1f, e.wert * (1.5f + k * .6f), 24 + 8 * k, GOLDGELB);
            ringsum(FA::Stern, o, e.wert, 10, .5f, 44, WHITE, .1f, .1f);
            sagt("Groß genug!", o, GOLDGELB);
            return true;
        case EA::RollSonne:
            plus(FA::Funke, o, 2, 6, 40, {255, 220, 110, 255});
            melden("Die Sonne! Gleich schmilzt die Kugel", {255, 220, 120, 255}, 240);
            return true;
        case EA::RollWeg:
            kGeschmolzen = 138;
            platzt(o, .5f, true);
            melden("Platsch, geschmolzen! Hier kommt eine neue", {160, 214, 255, 255}, 200);
            return true;
        case EA::RollDanke:
            stiebt(o, 5, .6f, .05f, 1.2f);
            sagt("Danke!", o, GRUEN);
            return true;
        case EA::RollNeu:
            klebtDran.clear(), kGross = 0;
            if (w.takt > 5) stiebt(o, 9, .8f, .05f), plus(FA::Ring, o, .07f, 2.2f, 20, WHITE);
            return true;
        case EA::RollTurm:
            wackel = 1;
            platzt(o, e.wert, false);
            plus(FA::Funke, o, 1.2f, 5, 14, WHITE);
            ringsum(FA::Stern, o, 1.6f, 12, .55f, 50, WHITE, .14f, .12f);
            sagt(e.wert > 1.05f && w.boss.z == BZ::Wanken ? "Alle Neune!" : "Rumms!", o, GOLDGELB);
            return true;
        case EA::TurmKippt: {
            wackel = std::max(wackel, .7f);
            const V2 d = e.nach - o;
            for (int k = 1; k <= 6; k++) stiebt(o + d * (k / 6.f), 4, .9f, .05f, .2f);
            return true;
        }
        case EA::TurmTanz:
            sagt("Polonäääse!", o, {255, 190, 230, 255});
            return true;
        case EA::TurmTeilt:
            stiebt(o, 18, 1.2f, .08f, 1.5f);
            return true;
        default:
            return false;
    }
}
static void turmEffekte(const Welt& w) {
    auto& b = w.boss;
    const V2 p = bossOrt(w);
    if (b.z == BZ::Angriff && b.angriff == 1 && b.t == 2) worte.push_back({"Baum fällt!", p, 0, {255, 190, 150, 255}});
    if (b.z == BZ::Auftritt && b.t >= 24 && b.t < 24 + 9 * WT_GLIEDER && (b.t - 24) % 9 == 0)
        ringsum(FA::Staub, p, .6f + (b.t - 24) / 9 * .55f, 4, .5f, 18, SCHNEEWEISS, .06f, .02f);
    if (w.turm.laeuft && b.t % 24 == 0) noten.push_back({p + V2{zf() - .5f, 0}, 0});
}
// Im Bilderbuch: Schneekugel, Mauerstück und der Oberwicht
static bool rollenDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "rollkugel") {
        stelle(T_ROLLKUGEL, p, 1.05f, dreh + .4f, 1.05f, .1f * sinf(zeit * 1.5f));
        return true;
    }
    if (wer == "mauer") {
        for (int k = -1; k <= 1; k++) {
            const V2 o = p + V2{sinf(dreh), cosf(dreh)} * (k * 2.f);
            for (int h = 0; h < 2; h++) stelle((h + k) % 2 ? T_MAUER_LAGE2 : T_MAUER_LAGE, o, h * .96f, dreh, 1);
            if (k) stelle(T_MAUER_ZINNE, o, 1.92f, dreh, 1);
        }
        return true;
    }
    if (wer != "oberwicht") return false;
    const bool kalt = tut == "zittert";
    const float h = tut == "oben" ? 1.96f : 0, hopp = kalt ? 0 : (tut == "huepft" ? .5f : .08f) * fabsf(sinf(zeit * 4));
    auto& l = stelle(T_OBERWICHT_FREI, p + V2{kalt ? .02f * sinf(zeit * 40) : 0, 0}, h + hopp, dreh, 1.2f);
    l.form[3] = kalt ? 0 : .08f * sinf(zeit * 4);
    return true;
}
