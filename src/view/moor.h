// Welt 8 „Das Blubbermoor": Seerosen, Blattwippe, Stammkrokodil, Froschmaul und alles, was am Wasser wächst. Regeln in src/sim/moor.cpp und froschmaul.cpp.
// Nur für view.cpp. Der Boden selbst: strandProgramm in view.cpp
static const Color MOGRUEN{150, 226, 120, 255}, MOHELL{206, 244, 160, 255}, MOWASSER{168, 226, 190, 255}, MORINDE{196, 152, 108, 255}, MOROSA{255, 170, 204, 255};
static std::array<float, 48> moTief{};  // je Blatt: so weit ist es untergetaucht
static std::array<float, 8> moBrett{};  // je Wippe: 1 hohes Ende oben, -1 heruntergeschlagen
static std::array<float, 8> moSteg{};   // je Wippe: so weit ist die Knüppelbrücke aufgetaucht
static float moZug(const Welt& w, int i) {  // so weit hinten sitzt er gerade im Froschmaul: 0 draußen, 1 verschluckt
    const int n = w.nass[size_t(i)];
    return n ? std::min(1.f, float(n) / 8) : 0;
}
static bool moReitet(const Welt& w) { return w.fmLaeuft() && w.spiel.t > 0; }
static float moDeck(const Welt& w, int i) {
    if (!w.plan.moor) return 0;
    if (w.plan.wolke) return woDeck(w, i);
    if (moReitet(w)) return .98f + .05f * fabsf(sinf(w.takt * .06f + i));
    if (const int t = w.hopser.fliegt[size_t(i)]; t) {
        const int b = w.blattBei(w.sp[size_t(i)].pos);
        const float u = float(t) / float(std::max(1, w.hopser.dauer[size_t(i)]));
        return w.wurfHoch(i) + (b >= 0 && w.plan.blatt[size_t(b)].r > 5 ? u * qkHoch(w, w.sp[size_t(i)].pos) : 0);
    }
    if (w.nass[size_t(i)]) return w.plan.hoehle ? 0 : -2.4f * moZug(w, i);
    const auto& p = w.sp[size_t(i)];
    if (const int b = p.z == SZ::Luft ? -1 : w.blattBei(p.pos); b >= 0) return w.plan.blatt[size_t(b)].r > 5 ? qkHoch(w, p.pos) : .1f - .9f * moTief[size_t(b) % moTief.size()];
    return 0;
}
static const char* moPose(const Welt& w, int i) {
    if (!w.plan.moor) return nullptr;
    if (w.plan.wolke) return woPose(w, i);
    if (moReitet(w)) return w.frosch.fertig || w.frosch.z[size_t(i)].z == 3 ? "Cheer" : "Sit_Floor_Idle";
    return w.nass[size_t(i)] || w.hopser.fliegt[size_t(i)] ? "Cheer" : nullptr;
}
// ---------- Stammkrokodil ----------
struct MoKroko {
    float y = 0, dreh = 0, gr = 1.12f, roll = 0, maul = 0, kopf = 0, wedelt = 0, beine = 0, schritt = 0;
    int auge = 0;  // 0 zu: ein Baumstamm, 1 wach, 2 schwindlig, 3 große Augen
    Toenung t = {WHITE, 0};
};
static void krokoLage(V2 p, const MoKroko& h) {
    const float G = h.gr, mitte = h.y + .5f * G;
    const V2 vor = vorn(h.dreh), quer{vor.z, -vor.x};
    auto teil = [&](int was, float z, float dreh = 0, float kipp = 0) { stelle(was, p + vor * (z * G), mitte, h.dreh + dreh, G, kipp, h.t.c, h.t.s).form[3] = h.roll; };
    teil(T_MO_K_LEIB, 0);
    teil(T_MO_K_OBER, .75f, h.kopf, -.62f * h.maul), teil(T_MO_K_UNTER, .75f, h.kopf, .3f * h.maul);
    static const int AUGE[4] = {T_MO_K_ZU, T_MO_K_WACH, T_MO_K_WIRR, T_MO_K_GROSS};
    teil(AUGE[h.auge], .75f, h.kopf, -.62f * h.maul);
    teil(T_MO_K_SCHWANZ, -1.2f, -h.wedelt);
    if (h.beine < .05f) return;  // als Baumstamm hat er keine
    for (float s : {-1.f, 1.f})
        for (float z : {.45f, -.75f}) {
            const float a = h.schritt + (s > 0) * PI + (z > 0) * PI / 2;
            auto& l = stelle(T_MO_K_BEIN, p + quer * (s * .42f * G) + vor * (z * G), h.y + (.33f + .08f * std::max(0.f, sinf(a))) * G, h.dreh + (s > 0 ? 0 : PI) + .3f * cosf(a) * s, G * h.beine, 0, h.t.c, h.t.s);
            l.form[2] = s;  // Zehen nach vorn
        }
}
static void moTier(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    const float T = w.takt + i * 9;
    MoKroko h;
    h.dreh = atan2f(g.blick.x, g.blick.z), h.t = toenung(g), h.beine = 1, h.auge = 1;
    h.gr = 1.12f * (entsteht(g) ? std::min(1.f, .25f + g.t / 45.f) : 1) * (g.blitz > 0 ? 1 + .08f * sinf(g.blitz * .39f) : 1);
    h.wedelt = .3f * sinf(T * .06f);
    if (rennt(g)) h.schritt = T * .22f, h.kopf = .12f * sinf(T * .11f), h.wedelt = .42f * sinf(T * .11f), h.y = .04f;
    if (g.z == GZ::Betaeubt) h.auge = 2, h.roll = .1f * sinf(g.t * .16f), h.kopf = .2f * sinf(g.t * .12f);
    if (g.z == GZ::Ansage && g.zahl == 1) {
        const float u = std::min(1.f, float(g.t) / std::max(1, g.dauer));
        const V2 d = norm(g.nach - g.von);
        const float zu = punkt(V2{cosf(h.dreh), -sinf(h.dreh)}, d) > 0 ? -1.f : 1.f;  // rollt in seine Richtung
        h.beine = std::max(0.f, 1 - u * 3), h.auge = g.rutscht ? 2 : 0, h.wedelt = 0;
        h.roll = g.rutscht ? fmodf(zu * laenge(g.pos - g.von) / .56f, 2 * PI) : -zu * .5f * sinf(PI * std::min(1.f, u * 1.1f)) + .05f * sinf(T * .9f) * u;
    }
    if (g.z == GZ::Ansage && g.zahl == 2) {
        const float u = std::min(1.f, float(g.t) / std::max(1, g.dauer));
        const bool zu = g.t >= g.dauer;
        h.maul = zu ? 0 : 1.05f * stGlatt(std::min(1.f, u * 1.6f)) + .04f * sinf(T * .8f), h.auge = 3, h.kopf = 0;
        h.y = zu ? .12f : 0;
    }
    if (g.z == GZ::Pause && g.zahl == 3) h.auge = 3, h.maul = .06f + .05f * sinf(T * .5f), h.kopf = .08f * sinf(T * .3f);  // hat sich verbissen und schluckt
    if (g.z == GZ::Pause && g.zahl == 4) h.auge = 3, h.kopf = .1f * sinf(T * .8f), h.wedelt = .6f * sinf(T * .5f), h.schritt = T * .6f, h.y = .05f * fabsf(sinf(T * .6f));
    if (g.z == GZ::Pause && g.zahl == 5) h.maul = .7f, h.auge = 1, h.kopf = .3f * sinf(T * .5f);
    if (g.z == GZ::Pause && g.zahl == 0) h.auge = 2, h.beine = std::min(1.f, float(g.t) / 14);
    krokoLage(g.pos, h);
}
static void moKrokoBoden(const Welt& w, const Gegner& g) {
    if (g.z == GZ::Ansage && g.zahl == 1) {  // die Bahn füllt sich, bevor er losrollt
        const V2 d = norm(g.nach - g.von), q{d.z, -d.x};
        const float voll = std::min(1.f, float(g.t) / std::max(1, g.dauer));
        auto bahn = [&](float weit, float f) { viereck(g.von + q * 1.35f, g.von + q * -1.35f, g.von + d * weit + q * -1.35f, g.von + d * weit + q * 1.35f, .05f, mitA({255, 110, 90, 255}, f)); };
        bahn(laenge(g.nach - g.von), .2f), bahn(laenge(g.nach - g.von) * voll, .24f);
    }
    if (krokoFest(g)) {
        const bool haelt = g.zahl == 4;
        kreis(krokoMaul(g), .06f, 1.05f + .08f * sinf(w.takt * .2f), haelt ? MOGRUEN : GOLDGELB, .14f, haelt ? .35f : .18f);
    }
}
// ---------- Frösche ----------
static void moFrosch(int was, V2 p, float y, float dreh, float gr, float maul, float backen, Toenung t = {WHITE, 0}) {
    auto& l = stelle(was, p, y, dreh, gr, -.1f * maul, t.c, t.s);
    l.form[0] = 1 + .16f * backen, l.form[1] = 1 - .05f * backen;
    if (maul > .05f) stelle(T_MO_MAUL, p, y, dreh, gr, -.1f * maul, t.c, t.s).form[1] = .7f + .5f * maul;
}
static void moTeich(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.plan.blatt.size() && k < w.blatt.size() && k < moTief.size(); k++) {
        const auto& b = w.plan.blatt[k];
        if (!imBlick(b.pos, 34) || b.r > 5 || b.licht >= 0 || b.pilz || b.schaf) continue;  // das Riesenblatt: quaken.h, die Lichtsteine: hoehle.h, die Pilze: pilze.h, die Schäfchen: pst.h
        const float voll = b.bluete ? 0 : float(w.blatt[k].last) / float(w.blattTraegt()), zit = voll > .33f ? (voll - .33f) * 1.5f : 0, tief = moTief[k];
        const float y = -.03f + .025f * sinf(T * .05f + k * 1.7f) - .1f * voll - 1.2f * tief;
        auto& l = stelle(b.bluete ? T_MO_BBLATT : T_MO_BLATT, b.pos, y, float(k) * 2.1f + .05f * sinf(T * .013f + k), b.r * 1.04f, .13f * zit * sinf(T * .55f), voll > .6f && w.takt / 6 % 2 ? Color{255, 226, 120, 255} : WHITE, voll > .6f ? .3f : 0);
        l.form[1] = .8f / b.r, l.form[3] = .13f * zit * cosf(T * .47f);
        if (b.bluete) stelle(T_MO_BLUETE, b.pos + V2{-.62f, -.72f} * b.r, y + .06f, .2f * sinf(T * .02f + k), 1.f + .03f * sinf(T * .05f + k));
    }
    if (w.plan.hoehle) return;  // dort trägt Olli
    for (int i = 0; i < MAX_SPIELER; i++) {  // wer hineinplumpst, sitzt im Froschmaul
        const auto& p = w.sp[size_t(i)];
        const int n = w.nass[size_t(i)];
        if (!p.aktiv || !n) continue;
        const V2 hin = w.sicher[size_t(i)] - p.pos;
        const float dreh = laenge(hin) > .3f ? atan2f(hin.x, hin.z) : 0, da = stGlatt(std::min(1.f, float(n) / 12)), maul = n < 10 ? 1.f : n > 35 ? .6f : 0;
        moFrosch(T_MO_FROSCH, p.pos, -1.05f + .8f * da + .05f * sinf(n * .5f), dreh, 1.25f, maul, n > 9 && n < 36 ? 1.f + .3f * sinf(n * .7f) : 0);
    }
    for (int i = 0; i < MAX_SPIELER; i++) {  // nach dem Spucken taucht er wieder unter
        const int seit = w.takt - moSpuck[size_t(i)].seit;
        if (seit < 0 || seit > 40) continue;
        moFrosch(T_MO_FROSCH, moSpuck[size_t(i)].pos, -.25f - 1.2f * stGlatt(std::max(0.f, float(seit - 14) / 26)), moSpuck[size_t(i)].dreh, 1.25f, seit < 14 ? 1.f : 0, 0);
    }
}
static void moWippe(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size() && k < moBrett.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (q.art != 4 || !imBlick(q.ort, 40)) continue;
        const V2 ab = norm(q.griff[0] - q.ort), m = (q.griff[0] + q.wippe()) * .5f;  // z zeigt zum hohen Ende
        const float dreh = atan2f(ab.x, ab.z);
        stelle(T_MO_W_BOCK, m, .4f, dreh, 1);
        stelle(T_MO_W_BRETT, m, .78f, dreh, 1, -.33f * moBrett[k]);
        stelle(T_MO_SEIL, q.griff[1], 0, atan2f(-1.f, .6f), 1.15f, z.wer[1] >= 0 && !z.offen ? .06f * sinf(T * .4f) : 0, GOLDGELB, z.offen ? 0 : .1f + .08f * sinf(T * .1f));
    }
    for (auto& f : w.plan.boden) {  // Knüppelbrücke: Die Stämme tauchen der Reihe nach auf
        if (f.nachZwei < 0 || size_t(f.nachZwei) >= moSteg.size() || moSteg[size_t(f.nachZwei)] < .01f || !imBlick(f.mitte(), 40)) continue;
        const int n = std::max(1, int((f.b.x - f.a.x) / 2 + .5f));
        const float lang = (f.b.x - f.a.x) / float(n), auf = moSteg[size_t(f.nachZwei)] * float(n + 2);
        for (int s = 0; s < n; s++) {
            const float u = std::clamp((auf - float(n - 1 - s)) / 3, 0.f, 1.f);
            if (u <= 0) continue;
            auto& l = stelle(T_MO_BRUECKE, {f.a.x + (float(s) + .5f) * lang, f.mitte().z}, -.9f * (1 - u) * (1 - u) + .1f * sinf(PI * u) + .05f, 0, 1);
            l.form[0] = lang / 2, l.form[2] = (f.b.z - f.a.z) / 7.9f;
        }
    }
}
// ---------- Froschmaul ----------
static void moFliege(V2 p, float y, float dreh, int art, float gr, float T, float quer = 0) {
    stelle(art == 2 ? T_MO_BRUMMER : art == 1 ? T_MO_GOLD : T_MO_FLIEGE, p, y, dreh, gr, 0, WHITE, art == 1 ? .1f : 0).form[3] = quer;
    const float fl = .5f + .5f * sinf(T * (art == 2 ? 1.3f : 1.9f)), g = art == 2 ? 2.1f : 1;
    for (float s : {-1.f, 1.f}) {
        const V2 q{cosf(dreh) * s, -sinf(dreh) * s};
        auto& l = stelle(T_MO_FLUEGEL, p + q * ((art == 2 ? .3f : .08f) * gr), y + (art == 2 ? .55f : .16f) * gr, dreh, gr * g);
        l.form[0] = s, l.form[3] = s * (.15f + .75f * fl) + quer, l.durch = .25f, l.luft = true;
    }
}
constexpr float FM_HOCH = 1.05f;
static void moSpielBild(const Welt& w) {
    if (!moReitet(w)) {  // vorher und nachher sitzen die Frösche am Ufer und warten
        const int platz = spielPlatz(w, SA::Froschmaul);
        if (platz < 0) return;
        const V2 o = w.plan.kampf[size_t(platz)].f.mitte();
        if (!imBlick(o, 44)) return;
        for (int k = 0; k < std::max(2, w.spielerzahl()); k++) {
            const float x = (float(k) - float(std::max(2, w.spielerzahl()) - 1) / 2) * 5;
            moFrosch(T_MO_REIT, o + V2{x, 5.1f - .9f}, .03f * sinf(w.takt * .07f + k), w.kampfZahl > platz ? .3f * sinf(w.takt * .02f + k) : PI, 1.15f, 0, .3f + .3f * sinf(w.takt * .05f + k));
        }
        return;
    }
    const auto& s = w.frosch;
    const float T = w.takt;
    for (size_t k = 0; k < s.f.size(); k++) {
        const auto& f = s.f[k];
        if (f.z == 2) continue;
        bool klebt = false;
        for (auto& z : s.z) klebt |= z.z == 3 && z.hat == int(k);
        const float dreh = laenge(f.v) > .2f ? atan2f(f.v.x, f.v.z) : 0, y = FM_HOCH + (f.z ? 0 : .14f * sinf(T * .13f + float(k) * 2)) + (f.art == 2 ? .25f : 0);
        moFliege(f.pos, y, klebt ? .3f * sinf(T * .4f) : dreh * .5f, f.art, (f.art == 2 ? 1.25f : 1.55f) * std::min(1.f, float(f.t) / 12), T + float(k) * 5, klebt ? .25f * sinf(T * .9f) : 0);
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv) continue;
        const auto& z = s.z[size_t(i)];
        const V2 o = w.fmSitz(i), e = p.blick;
        const float dreh = atan2f(e.x, e.z), an = z.z ? 1.f : 0.f;
        moFrosch(T_MO_REIT, o, .03f * fabsf(sinf(T * .06f + i)), dreh, 1.15f, an, s.fertig ? .8f + .3f * sinf(T * .1f + i) : z.z ? 0 : float(z.ruht) * .02f);
        if (!z.z || z.lang < .9f) continue;
        const V2 von = o + z.d * .85f, nach = o + z.d * z.lang;
        const float l = std::max(.05f, laenge(nach - von)), y0 = .72f, y1 = FM_HOCH, bauch = z.z == 3 ? .05f * sinf(T * .9f) : 0;
        auto& q = stelle(T_MO_ZUNGE, von, y0 + bauch, atan2f(z.d.x, z.d.z), 1, -atan2f(y1 - y0, l));
        q.form[2] = l;
        stelle(T_MO_ZSPITZE, nach, y1, atan2f(z.d.x, z.d.z), z.hat >= 0 ? 1.35f : 1.15f);
    }
}
static void moLibellen(const Welt& w) {  // schwirren über dem Wasser, nur Zierrat
    const float T = w.takt;
    for (size_t k = 1; k < w.plan.blatt.size(); k += 4) {
        const V2 o = w.plan.blatt[k].pos;
        if (!imBlick(o, 30)) continue;
        const float a = T * .012f + float(k) * 2, r = 2.6f + sinf(T * .021f + float(k));
        const V2 p = o + V2{sinf(a) * r, cosf(a * 1.7f) * r * .7f};
        const float dreh = a + 1.57f;
        stelle(T_MO_LIBELLE, p, 1.7f + .25f * sinf(T * .05f + float(k)), dreh, 1.2f).luft = true;
        for (float s : {-1.f, 1.f}) {
            auto& l = stelle(T_MO_FLUEGEL, p, 1.72f + .25f * sinf(T * .05f + float(k)), dreh, 1.15f);
            l.form[0] = s, l.form[3] = s * .5f * sinf(T * 1.7f), l.durch = .25f, l.luft = true;
        }
    }
}
static void moBild(const Welt& w) {
    if (!w.plan.moor) return;
    if (w.plan.wolke) return woBild(w);
    moTeich(w), moWippe(w), moSpielBild(w);
    if (!w.plan.hoehle) moLibellen(w);
}
static void moBoden(const Welt& w) {
    if (!w.plan.moor) return;
    if (w.plan.wolke) return woBoden(w);
    const float T = w.takt;
    for (auto& g : w.ge)
        if (g.lebt && g.art == Art::Kroko && imBlick(g.pos, 34)) moKrokoBoden(w, g);
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        const auto& z = w.zwei[k];
        if (q.art != 4 || z.offen || !imBlick(q.ort, 34)) continue;
        int tief = -1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (const auto& p = w.sp[size_t(i)]; p.aktiv && p.z == SZ::Frei && laenge(p.pos - q.griff[0]) < 1.35f) tief = i;
        kreis(q.griff[0], .06f, 1.3f + .06f * sinf(T * .12f), tief >= 0 ? SPF[tief] : GOLDGELB, .12f, tief >= 0 ? .3f : .1f);
        kreis(q.wippe(), .06f, 1.15f + (tief >= 0 ? .14f * sinf(T * .25f) : 0), GOLDGELB, .12f, tief >= 0 ? .3f : .05f);  // steht unten einer, blinkt das hohe Ende
        kreis(q.griff[1], .06f, .95f + .06f * sinf(T * .12f), z.wer[1] >= 0 ? SPF[z.wer[1]] : GOLDGELB, .12f, z.wer[1] >= 0 ? .4f : .12f);
        if (tief >= 0) kreis(q.ort * 2.f - q.griff[0], .06f, .8f + .06f * sinf(T * .2f), SPF[tief], .12f, .2f);  // hier landet er
    }
    if (!moReitet(w) || w.wellenPause > 0 || w.frosch.fertig) return;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv) continue;
        const V2 o = w.fmSitz(i), e = p.blick, q{e.z, -e.x};
        kreis(o, .05f, 1.5f, SPF[i], .1f, .25f);
        if (!w.frosch.z[size_t(i)].z)  // dahin schnappt sie
            for (float l = 1.8f; l < FM_WEIT; l += 1.3f) viereck(o + e * l + q * .1f, o + e * l - q * .1f, o + e * (l + .7f) - q * .1f, o + e * (l + .7f) + q * .1f, .07f, mitA(SPF[i], .55f));
        kreis(o + e * FM_WEIT, .07f, .38f, SPF[i], .1f, .2f);
    }
}
static void moTakt(const Welt& w) {
    if (!w.plan.moor) return;
    if (w.takt < 3) moTief = {}, moSteg = {}, moBrett.fill(1), moSpuck = {};
    if (w.plan.wolke) return woTakt(w);
    for (size_t k = 0; k < w.blatt.size() && k < moTief.size(); k++) moTief[k] = std::clamp(moTief[k] + (w.blatt[k].weg > 8 ? .14f : -.12f), 0.f, 1.f);
    for (size_t k = 0; k < w.zwei.size() && k < moBrett.size(); k++) {
        const float ziel = w.zwei[k].schnapp > 18 ? -1.f : 1.f;
        moBrett[k] += (ziel - moBrett[k]) * (ziel < 0 ? .45f : .08f);
        if (w.plan.zwei[k].art != 4) continue;  // hinter dem Schilftor ist gewöhnlicher Boden
        moSteg[k] = w.takt < 8 ? float(w.zwei[k].offen) : std::clamp(moSteg[k] + (w.zwei[k].offen ? .016f : -.05f), 0.f, 1.f);
        if (moSteg[k] > 0 && moSteg[k] < 1 && w.takt % 3 == 0 && imBlick(w.plan.zwei[k].ort, 30)) plus(FA::Staub, w.plan.zwei[k].ort + V2{(zf() - .5f) * 9, (zf() - .5f) * 7}, .1f, .5f, 26, MOWASSER, {0, .07f, 0}, zf() * 360);
        if (w.zwei[k].wurm && !w.zwei[k].offen && w.takt % 4 == 0) plus(FA::Funke, w.plan.zwei[k].griff[1] + V2{.5f * sinf(w.takt * .1f), -.4f}, 1.7f + .3f * cosf(w.takt * .13f), .55f, 20, {220, 255, 140, 255});
    }
    for (int i = 0; i < MAX_SPIELER; i++)
        if (const auto& p = w.sp[size_t(i)]; p.aktiv && w.nass[size_t(i)] && w.takt % 5 == 0) plus(FA::Ring, p.pos, .06f, .7f + .8f * zf(), 24, MOWASSER);
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Kroko || !imBlick(g.pos, 28)) continue;
        if (g.rutscht && w.takt % 2 == 0) plus(FA::Staub, g.pos + g.blick * ((zf() - .5f) * 2.6f), .15f, .55f, 28, MORINDE, {(zf() - .5f) * .04f, .03f + .03f * zf(), (zf() - .5f) * .04f}, zf() * 360);
        if (g.zahl == 4 && g.z == GZ::Pause && w.takt % 14 == 0) plus(FA::Funke, krokoMaul(g) + V2{(zf() - .5f), (zf() - .5f)}, 1.1f, .5f, 18, MOGRUEN, {0, .04f, 0});
    }
    if (w.takt % 9 == 0) {  // Blasen steigen im Moor auf
        const V2 o{kam.target.x + (zf() - .5f) * 34, kam.target.z + (zf() - .5f) * 22};
        if (w.imTeich(o) && w.blattBei(o, .3f) < 0) plus(FA::Ring, o, .05f, .35f + .3f * zf(), 26, mitA(MOHELL, .8f));
    }
}
static void moKamera(const Welt& w, V2& ziel, float& weit, float& steil) {
    if (!w.plan.moor || w.kampf < 0 || w.spiel.art != SA::Froschmaul) return;
    ziel = w.feldMitte() + V2{0, -.3f}, weit = 34, steil = .3f;
}
// ---------- Zeichen und Tasten ----------
static void moTasten(const Welt& w) {
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei || moReitet(w)) continue;
        const Vector2 m = bildOrt({p.pos.x, 2.7f, p.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 20, 190.f, 560.f)};
        const bool quer = viewArt[i] == 2;
        if (w.nass[size_t(i)]) {
            if (w.nass[size_t(i)] > 8) viewText(w.plan.hoehle ? "" : "Mmpf!", o.x, o.y, 30, MOHELL, 1);
            continue;
        }
        if (w.kampf >= 0) {
            if (w.spiel.art != SA::Keins) continue;
            for (auto& g : w.ge) {
                if (!krokoFest(g)) continue;
                if (p.zieht >= 0 && p.stemmt > 0 && &g == &w.ge[size_t(p.zieht)]) viewText("Festhalten!", o.x, o.y + 4 * sinf(w.takt * .2f), 30, MOGRUEN, 1);
                else if (g.zahl == 3 && laenge(krokoMaul(g) - p.pos) < 1.9f) tastenRing(o, 0, quer, "zuhalten!", w.takt, false, 0);
                else if (g.zahl == 4 && laenge(g.pos - p.pos) < 4) viewText("Jetzt! Hau drauf!", o.x, o.y + 4 * sinf(w.takt * .2f), 30, GOLDGELB, 1);
                else continue;
                break;
            }
            continue;
        }
        for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++) {
            const auto& q = w.plan.zwei[k];
            const auto& z = w.zwei[k];
            if (q.art != 4 || z.offen) continue;
            int tief = -1, oben = -1;
            for (int s = 0; s < MAX_SPIELER; s++)
                if (const auto& f = w.sp[size_t(s)]; s != i && f.aktiv && f.z == SZ::Frei) {
                    if (laenge(f.pos - q.griff[0]) < 1.35f) tief = s;
                    if (laenge(f.pos - q.wippe()) < 1.35f) oben = s;
                }
            if (laenge(p.pos - q.griff[1]) < 1.6f) tastenRing(o, z.auf, quer, "ziehen: halten!", w.takt, false, 0);
            else if (laenge(p.pos - q.wippe()) < 1.4f) {
                if (tief >= 0) tastenRing(o, 0, quer, "springen!", w.takt, false, 2);
                else viewText("Einer muss auf das andere Ende!", o.x, o.y + 4 * sinf(w.takt * .1f), 28, GOLDGELB, 1);
            } else if (laenge(p.pos - q.griff[0]) < 1.4f) viewText(oben >= 0 ? "Gleich geht es los!" : "Bleib stehen! Ein Freund springt aufs hohe Ende", o.x, o.y + 4 * sinf(w.takt * .1f), 28, GOLDGELB, 1);
        }
    }
}
static void moZeichen(const Welt& w) {
    if (!w.plan.moor || w.wahlZeit || w.gewonnen) return;
    if (w.plan.wolke) return woZeichen(w);
    moTasten(w);
    if (w.wellenPause > 0 || (bannerZeit > 0 && bannerOben) || !moReitet(w) || w.frosch.fertig) return;
    const auto& s = w.frosch;
    viewText(TextFormat("Runde %d von %d", w.rundeNr(), w.teile()), 150, 18, 26, GOLDGELB, 1);
    viewText(TextFormat(w.spiel.runde == 3 ? "Brummer %d von %d" : "Fliegen %d von %d", std::min(s.satt, w.fmSoll()), w.fmSoll()), 150, 48, 24, WHITE, 1);
    kuStand(std::clamp(float(s.satt) / float(std::max(1, w.fmSoll())), 0.f, 1.f), MOGRUEN, 150, 82, 200);
}
static bool moZeile(const Welt& w) {
    if (w.spiel.art != SA::Froschmaul) return false;
    const auto& s = w.frosch;
    const bool viele = w.spielerzahl() > 1, klebt = std::any_of(s.z.begin(), s.z.end(), [](auto& z) { return z.z == 3; });
    viewText(s.fertig                ? "Rülps! Alle Frösche sind satt"
             : w.wellenPause > 0     ? "Froschmaul"
             : s.pause               ? "Mjam!"
             : klebt                 ? (viele ? "Einer klebt am Brummer! Schnappt auch nach ihm!" : "Du hast ihn!")
             : w.spiel.runde == 1    ? "Stick zielt, A schnappt!"
             : w.spiel.runde == 2    ? "Die goldenen zählen dreifach!"
             : viele                 ? "Der dicke Brummer: Den schafft ihr nur zu zweit!"
                                     : "Der dicke Brummer: Schnapp ihn dir!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool moDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (woDorf(wer, tut, p, dreh, zeit)) return true;
    const bool froh = tut == "jubelt" || tut == "wippt";
    const float hupf = froh ? .12f * fabsf(sinf(zeit * 4)) : 0;
    if (wer == "frosch") return moFrosch(T_MO_FROSCH, p, hupf, dreh, .95f, tut == "ruft" ? .5f + .5f * sinf(zeit * 5) : 0, .4f + .4f * sinf(zeit * 2.2f)), true;
    if (wer == "altfrosch") return moFrosch(T_MO_ALT, p, hupf, dreh, 1.15f, 0, .25f + .25f * sinf(zeit * 1.4f)), true;
    if (wer == "kroko") {
        MoKroko h;
        h.dreh = dreh, h.beine = 1, h.auge = tut == "schlaeft" ? 0 : 3, h.wedelt = .3f * sinf(zeit * 3), h.maul = froh ? .3f + .3f * sinf(zeit * 4) : 0;
        return krokoLage(p, h), true;
    }
    return false;
}
static bool moEreignis(const Welt& w, const Ereignis& e) {
    if (!w.plan.moor) return false;
    if (w.plan.wolke) return woEreignis(w, e);
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    auto platsch = [&](float gr, int n) { ringsum(FA::Funke, o, .2f, n, .45f * gr, 26, MOWASSER, .07f * gr, .1f), plus(FA::Ring, o, .07f, 2.2f * gr, 26, MOHELL), plus(FA::Ring, o, .07f, 1.2f * gr, 18, WHITE); };
    switch (e.art) {
        case EA::TeichPlumps: platsch(1, 14), sagtEinmal("Plumps!", o, SPF[i]); return true;
        case EA::TeichSpuckt: {
            const V2 hin = e.nach - o;
            moSpuck[size_t(i)] = {w.takt, laenge(hin) > .3f ? atan2f(hin.x, hin.z) : 0, o};
            ringsum(FA::Funke, o, .8f, 10, .4f, 24, MOWASSER, .08f, .08f), sagtEinmal("Ptuuh!", o, MOHELL);
            return true;
        }
        case EA::BlattWackelt: plus(FA::Ring, o, .07f, 2.4f, 22, MOHELL); return true;
        case EA::BlattTaucht: platsch(.7f, 8), sagtEinmal("Blubb!", o, MOWASSER); return true;
        case EA::BlattHoch: plus(FA::Ring, o, .07f, 1.8f, 22, MOHELL); return true;
        case EA::WippeFliegt: ringsum(FA::Staub, o, .2f, 10, .6f, 26, MOHELL, .08f, .05f), sagtEinmal("Huiiii!", o + V2{1, 0}, SPF[i]), wackel = std::max(wackel, .1f); return true;
        case EA::WippeLeer: ringsum(FA::Staub, o, .1f, 6, .45f, 22, MOHELL, .05f, .03f), sagtEinmal("Da fehlt einer!", o, GOLDGELB); return true;
        case EA::ZweiFasst: return true;
        case EA::ZweiWurm: melden("Ein Glühwürmchen zieht für euch am Seil!", {220, 255, 140, 255}, 130), ringsum(FA::Funke, o, 1, 12, .4f, 40, {220, 255, 140, 255}, .06f, .05f); return true;
        case EA::ZweiOffen: melden("Die Knüppelbrücke ist da!", GOLDGELB, 130), platsch(1.6f, 22), ringsum(FA::Stern, o, 1, 14, .5f, 44, WHITE, .1f, .09f), wackel = std::max(wackel, .2f); return true;
        case EA::WurfAb: ringsum(FA::Staub, o, .1f, 8, .5f, 22, MOHELL, .06f, .03f); return true;
        case EA::KurbelDreht: plus(FA::Ring, o, .1f, 1.6f, 16, SPF[i]), sagtEinmal("Hau ruck!", o, MORINDE); return true;
        case EA::KrokoStamm: sagtEinmal("Knarz …", o, MORINDE); return true;
        case EA::KrokoRollt: ringsum(FA::Staub, o, .1f, 10, .7f, 26, MORINDE, .08f, .04f); return true;
        case EA::KrokoSteht: ringsum(FA::Staub, o, .1f, 8, .6f, 24, MORINDE, .06f, .04f); return true;
        case EA::KrokoAuf: sagtEinmal("Haaaa …", o, {255, 170, 180, 255}); return true;
        case EA::KrokoSchnapp: plus(FA::Funke, o, .8f, 2, 9, WHITE), sagtEinmal("SCHNAPP!", o, {255, 150, 140, 255}), wackel = std::max(wackel, .14f); return true;
        case EA::KrokoZu: plus(FA::Ring, o, .1f, 1.7f, 18, GOLDGELB); return true;
        case EA::KrokoHaelt: plus(FA::Ring, o, .3f, 1.8f, 16, SPF[i]), ringsum(FA::Stern, o, 1, 6, .35f, 26, MOGRUEN, .06f, .06f), sagtEinmal("Hab ihn!", o, SPF[i]); return true;
        case EA::KrokoLos: ringsum(FA::Staub, o, .5f, 10, .6f, 26, MORINDE, .1f, .06f), sagtEinmal("Losgezappelt!", o, {255, 200, 150, 255}); return true;
        case EA::KrokoFrueh: sagtEinmal("Erst zuschnappen lassen!", o, {255, 170, 150, 255}); return true;
        case EA::FmRunde:
            if (e.wert > 1.5f) melden(e.wert < 2.5f ? "Zweite Runde: Jetzt kommen Schwärme!" : w.frist() || w.rundeNr() < w.teile() ? "Der dicke Brummer kommt!" : "Letzte Runde: Der dicke Brummer!", GOLDGELB, 110);
            return true;
        case EA::FmSchnappt: plus(FA::Ring, o + e.nach * .9f, .7f, .7f, 10, MOROSA); return true;
        case EA::FmHapps: ringsum(FA::Stern, o + V2{0, -.8f}, 1, e.nach.x > .5f ? 9 : 4, .32f, 24, e.nach.x > .5f ? GOLDGELB : MOHELL, .06f, .07f), sagtEinmal(e.nach.x > .5f ? "Gold!" : "Happs!", o, SPF[i]); return true;
        case EA::FmDaneben: plus(FA::Funke, o, FM_HOCH, .5f, 9, {200, 210, 214, 255}); return true;
        case EA::FmKlebt: plus(FA::Ring, o, FM_HOCH, 2, 16, SPF[i]), sagtEinmal("Er klebt! Hilf mir!", o * .5f + w.fmSitz(i) * .5f, SPF[i]); return true;
        case EA::FmPlumps:
            std::erase_if(worte, [](auto& q) { return !strcmp(q.t, "Er klebt! Hilf mir!"); });
            ringsum(FA::Stern, o, FM_HOCH, 14, .45f, 36, GOLDGELB, .1f, .08f), ringsum(FA::Funke, o, .2f, 14, .5f, 28, MOWASSER, .09f, .1f), sagtEinmal("Plumps!", o, GOLDGELB), wackel = std::max(wackel, .18f);
            return true;
        case EA::FmRutscht: ringsum(FA::Funke, o, FM_HOCH, 5, .35f, 18, MOROSA, .05f, .04f), sagtEinmal("Abgerutscht!", o, {255, 190, 170, 255}); return true;
        case EA::FmSatt: melden("Mjam!", GOLDGELB, 80); return true;
        case EA::FmFertig:
            for (int k = -2; k < 3; k++) ringsum(FA::Stern, o + V2{k * 4.f, 2}, 1.2f, 8, .45f, 46, WHITE, .08f, .13f);
            melden("Quaaaak! Alle satt!", MOGRUEN, 140);
            return true;
        default: return false;
    }
}
// ---------- Kulisse ----------
template <class S, class G>
static void moorKulisse(const LevelPlan& p, V2 a, V2 b, Zufall& z, S setz, G geh) {
    const auto L = strandLand(p);
    const float ab = p.moorAb < 1e8f ? p.moorAb : -1e9f;
    b.x = std::min(b.x, p.hoehleAb < 1e8f ? p.hoehleAb + 2 : b.x);
    auto verdeckt = [&](float x, float y, float hoch) {
        for (float d = 0; d < hoch; d += .8f)
            if (geh(x, y - d, d < 1 ? 1.1f : .3f)) return true;
        return false;
    };
    for (int i = 0, n = int((b.x - std::max(a.x, ab)) * (b.z - a.z) * .085f); i < n; i++) {
        const float x = z.f(std::max(a.x, ab) + 1, b.x - 1), y = z.f(a.z + 1, b.z - 1), w = z.f(0, 6), s = z.f(.85f, 1.25f), d = landTiefe(L, {x, y});
        const uint32_t art = z.n() % 20;
        if (!geh(x, y, 13) || geh(x, y, 1.1f)) continue;
        if (d < -.3f) {  // im Wasser
            if (art < 5) setz("mo_linse", x, y, w, s * 1.2f, .03f);
            else if (art < 9 && d > -2.4f && !verdeckt(x, y, 1.6f)) setz("mo_schilf", x, y, w, s * 1.05f, -.1f);
            else if (art < 10 && !verdeckt(x, y, 1.6f)) setz("mo_ast", x, y, w, s, -.15f);
            else if (art < 12) setz("mo_blatt", x, y, w, .5f * s, 0.f);
            continue;
        }
        if (d < .5f) {
            if (art < 14 && !verdeckt(x, y, 1.6f)) setz("mo_schilf", x, y, w, s, 0.f);
            continue;
        }
        if (art < 6) {
            if (!verdeckt(x, y, 5.6f) && (ab < -1e8f || y < 5)) setz("mo_weide", x, y, w, s * 1.15f, 0.f);
        } else if (art < 11)
            setz("mo_farn", x, y, w, s, 0.f);
        else if (art < 14)
            setz("mo_gras", x, y, w, s * 1.4f, 0.f);
        else if (art < 16)
            setz("mo_stumpf", x, y, w, s, 0.f);
        else
            setz("mo_stein", x, y, w, s, 0.f);
    }
    for (auto& f : p.boden)  // Rand der Wege
        for (int s = 0; s < 4; s++) {
            if (f.nass || f.nachZwei >= 0 || f.a.x < ab || f.a.x > b.x) break;
            const bool quer = s < 2;
            for (float t = (quer ? f.a.x : f.a.z) + .5f; t < (quer ? f.b.x : f.b.z); t += 1.7f) {
                const float o = t + z.f(-.4f, .4f), x = quer ? o : s == 2 ? f.a.x - .8f : f.b.x + .8f, y = !quer ? o : s == 0 ? f.a.z - .8f : f.b.z + .8f, w = z.f(0, 6), g = z.f(.8f, 1.1f);
                const uint32_t art = z.n() % 10;
                if (geh(x, y, .5f) || landTiefe(L, {x, y}) < .1f) continue;
                setz(art < 5 ? "mo_gras" : art < 7 ? "mo_farn" : art < 9 ? "mo_stein" : "mo_stumpf", x, y, w, s == 1 ? g * .7f : g, 0.f);
            }
        }
    for (auto& f : p.boden) {
        if (f.nass || f.nachZwei >= 0 || f.a.x < ab || f.a.x > b.x) continue;
        for (int i = 0, n = int((f.b.x - f.a.x) * (f.b.z - f.a.z) * .075f); i < n; i++) {  // kleine Büschel, auch wo man geht, aber nicht auf dem Weg
            const V2 o{z.f(f.a.x, f.b.x), z.f(f.a.z, f.b.z)};
            const float w = z.f(0, 6);
            float nah = 9;
            for (V2 q : p.weg) nah = std::min(nah, laenge(q - o));
            if (nah > 3 && landTiefe(L, o) > .9f) setz(i % 5 == 4 ? "mo_farn" : "mo_gras", o.x, o.z, w, i % 5 == 4 ? .5f : .75f, 0.f);
        }
    }
}
