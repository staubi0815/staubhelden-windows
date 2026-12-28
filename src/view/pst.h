// 9-4 „Pst!": Traumschäfchen, Kristalligel, Decke und das Minispiel mit Opa Granit. Regeln in src/sim/schaefchen.cpp und src/sim/pst.cpp. Nur für view.cpp, vor hoehle.h
static const Color PSWOLLE{240, 232, 255, 255}, PSEIS{186, 236, 255, 255}, PSROSA{255, 170, 200, 255}, PSBLAU{150, 178, 250, 255}, PSROT{255, 140, 122, 255}, PSGRUEN{170, 244, 150, 255};
enum { PS_ZU, PS_BLINZELT, PS_OFFEN };
static float psEis = 1, psAuge = 0, psLaut = 0;  // Eis vor dem Gesicht. 0 schläft, 1 schaut. So laut schnarcht er gerade
static std::array<float, 16> psNick{};           // je Schäfchen: so tief drückt es ein, wer draufhüpft
static bool psDa(const Welt& w) { return w.plan.schafe || !w.plan.herde.empty(); }
static bool psInnen(const Welt& w) { return w.spiel.art == SA::Pst && w.kampf >= 0; }
static int psPlatz(const Welt& w) { return psDa(w) ? spielPlatz(w, SA::Pst) : -1; }
static float psDeck(const Welt& w, int i) {  // wer auf einem Schäfchen steht, steht auf der Wolle
    if (!w.plan.schafe || w.nass[size_t(i)] || w.kampf >= 0) return 0;
    const auto& p = w.sp[size_t(i)];
    const int b = w.blattBei(p.pos);
    return b >= 0 && w.plan.blatt[size_t(b)].schaf && w.plan.uferBei(p.pos) < 0 && size_t(b) < psNick.size() ? .82f - .22f * psNick[size_t(b)] : 0;
}
static const char* psPose(const Welt& w, int i) {
    if (!psInnen(w)) return nullptr;
    const auto& s = w.pst;
    const size_t n = size_t(i);
    if (s.fertig) return "Cheer";
    if (s.weg[n] > 0 || s.teddyT > 0) return "Jump_Idle";
    return nullptr;
}
// ---------- Opa Granit ----------
static void psGesicht(V2 p, float dreh, float gr, float T, int auge, bool offen, float laut, float y = 0, float kipp = 0) {  // laut: so tief atmet er. kipp: lehnt sich zurück
    const float atmet = sinf(T * .045f), gross = 1 + .018f * atmet * (.5f + laut);
    for (int was : {int(T_PS_GESICHT), int(auge == PS_ZU ? T_PS_AUGEZU : auge == PS_BLINZELT ? T_PS_AUGEBLINZELT : T_PS_AUGEAUF)}) stelle(was, p, y, dreh, gr, kipp).form[1] = gross;
    auto& m = stelle(offen ? T_PS_MUNDAUF : T_PS_MUNDZU, p, y, dreh, gr, kipp);
    m.form[1] = gross;
}
static void psBuchstaben(V2 p, float y, float gr, float T, float laut, int n = 3) {  // Zzz: je lauter, desto größer
    for (int k = 0; k < n; k++) {
        const float u = fmodf(T / 110 + float(k) / float(n), 1), g = gr * (.35f + .85f * u) * laut * std::min(1.f, (1 - u) * 4);
        if (g < .05f) continue;
        auto& l = stelle(T_PS_Z, p + V2{(.7f * u + .35f * sinf(u * 5 + k)) * gr, -.3f * u}, y + 2.4f * u * gr, .25f * sinf(u * 4 + k), g, -.35f, {214, 224, 255, 255}, .45f);
        l.form[3] = .22f * sinf(u * 6 + k), l.luft = true;
    }
}
// ---------- Schäfchen ----------
static void psSchafe(const Welt& w) {
    const float T = w.takt;
    for (size_t k = 0; k < w.plan.blatt.size(); k++) {
        const auto& b = w.plan.blatt[k];
        if (!b.schaf || !imBlick(b.pos, 34)) continue;
        const float nick = k < psNick.size() ? psNick[k] : 0;
        const V2 hin = b.b - b.a;
        const bool wartet = w.schafWartet(int(k));
        const float u = laenge(b.pos - b.a) / std::max(.1f, laenge(hin)), dreh = atan2f(hin.x, hin.z) + (wartet ? 0 : .06f * sinf(T * .05f)) + (u > .98f ? PI : 0);  // wartet es drüben, schaut es schon zurück
        auto& l = stelle(T_PS_SCHAFSEE, b.pos, .03f * sinf(T * .05f + k) - .1f * nick, dreh, b.r * .98f);
        l.form[1] = 1 - .16f * nick, l.form[3] = .03f * sinf(T * .06f + k * 2);
        leuchte(b.pos, 3.6f, .5f);
        if (wartet) psBuchstaben(b.pos + V2{sinf(dreh), cosf(dreh)} * 1.4f, 1.6f, .5f, T + k * 31, 1, 2);
    }
    for (size_t k = 0; k < w.herde.size() && k < w.plan.herde.size(); k++) {
        if (!w.herdeHuepft(int(k))) continue;
        const auto& q = w.plan.herde[k];
        const V2 d = norm(q.b - q.a);
        const float lang = laenge(q.b - q.a);
        for (int nr = 0; nr < HERDE_N; nr++) {
            const float s = w.herde[k].s - float(nr) * HERDE_LUECKE;
            if (s < -.4f || s > lang + .4f) continue;
            const float rand = std::clamp(std::min(s + .4f, lang + .4f - s) / 1.2f, 0.f, 1.f), h = fabsf(sinf(s * 1.15f + nr));
            auto& l = stelle(T_PS_SCHAF, w.herdeOrt(int(k), nr), .75f * h, atan2f(d.x, d.z), .95f * rand, .18f * cosf(s * 1.15f + nr));
            l.form[1] = 1 + .1f * h - .08f * (h < .2f);
            leuchte(w.herdeOrt(int(k), nr), 3, .6f);
        }
    }
    for (auto& g : w.ge)
        if (g.lebt && g.traum > 0 && imBlick(g.pos, 26)) psBuchstaben(g.pos, 1.3f + g.dick, .62f, T + g.pos.x * 9, 1);
}
// ---------- Kristalligel ----------
static void psIgel(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    const float T = w.takt + i * 23, dreh = atan2f(g.blick.x, g.blick.z), neu = entsteht(g) ? std::min(1.f, g.t / 34.f) : 1, mal = 1.22f;
    const Toenung t = toenung(g);
    const float unten = -1.3f * (1 - neu);
    if (g.zahl == 1) {  // zusammengerollt: Er zittert immer stärker, bis alles losfliegt
        const float u = std::clamp(float(g.t) / float(std::max(1, g.dauer)), 0.f, 1.f), z = .02f + .09f * u;
        const Color c = u > .55f && w.takt / 4 % 2 ? Color{255, 236, 190, 255} : t.c;
        auto& l = stelle(T_PS_IGELKUGEL, g.pos + V2{z * sinf(T * 1.7f), z * cosf(T * 2.1f)}, unten, dreh + .1f * sinf(T * 1.3f), mal * (.92f + .16f * u), 0, c, std::max(t.s, .3f * u));
        l.form[3] = .5f * z * sinf(T * 2.3f);
        return void(leuchte(g.pos, 3.2f, .5f + .5f * u));
    }
    const bool nackt = g.zahl == 3, schlaeft = g.z == GZ::Betaeubt;
    const float lauf = rennt(g) && !nackt ? 1.f : 0.f, wippt = .05f * fabsf(sinf(T * .3f)) * lauf, roll = nackt ? .05f * sinf(T * .9f) : .06f * sinf(T * .3f) * lauf + (schlaeft ? .06f * sinf(T * .06f) : 0);
    stelle(nackt ? T_PS_IGELNACKT : T_PS_IGEL, g.pos, unten + wippt, dreh, mal, 0, t.c, t.s).form[3] = roll;
    float waechst = 1;
    if (nackt) waechst = std::clamp((40 - float(g.dauer - g.t)) / 40, 0.f, .55f);  // sie sprießen schon wieder
    if (waechst < .05f) return;
    auto& l = stelle(T_PS_IGELKLEID, g.pos, unten + wippt + .3f * (1 - waechst), dreh, mal * (.4f + .6f * waechst), 0, t.c, std::max(t.s, .06f));
    l.form[3] = roll;
    leuchte(g.pos, 2.6f, .45f);
}
static bool psTierBild(const Welt& w, int i) { return w.ge[size_t(i)].art == Art::Igel ? psIgel(w, i), true : false; }
static void psStacheln(const Welt& w) {  // ein Kranz fliegender Stacheln, genau dort, wo es piekst
    for (const auto& f : w.gf) {
        if (!f.lebt || !f.stachel || !f.wirkt() || !imBlick(f.pos, 30)) continue;
        const float r = f.ring();
        const int n = std::clamp(int(r * 5), 10, 24);
        for (int k = 0; k < n; k++) {
            const float a = float(k) * 2 * PI / float(n) + f.nr;
            const V2 d{sinf(a), cosf(a)};
            stelle(T_PS_STACHEL, f.pos + d * r, .42f, a, 1.25f, 0, k % 3 == 0 ? Color{255, 142, 200, 255} : k % 3 == 1 ? Color{190, 150, 255, 255} : WHITE, k % 3 == 2 ? 0 : .5f);
        }
    }
}
// ---------- Decke ----------
static int psDecke(const Welt& w) {
    for (size_t k = 0; k < w.zwei.size() && k < w.plan.zwei.size(); k++)
        if (w.plan.zwei[k].art == 8) return int(k);
    return -1;
}
static void psDeckeBild(const Welt& w) {
    const int k = psDecke(w);
    if (k < 0) return;
    const auto& q = w.plan.zwei[size_t(k)];
    if (!imBlick((q.griff[0] + q.ort) * .5f, 44)) return;
    const float T = w.takt;
    const bool offen = w.zwei[size_t(k)].offen;
    const V2 kopf{q.ort.x + 3.2f, w.plan.boden.empty() ? -8.f : q.griff[0].z - 7.7f};
    psGesicht(kopf, -.42f, 1.12f, offen ? T : T * 2.2f, PS_ZU, !offen, offen ? 1.f : .4f), leuchte(kopf + V2{-1, 5}, 7, 1);
    if (offen) psBuchstaben(kopf + V2{1.4f, 1}, 6.2f, 1.1f, T, 1);
    const std::array<float, 2> s{offen ? DK_LANG : w.decke.s[0], offen ? DK_LANG : w.decke.s[1]};
    const V2 a = q.griff[0], b = q.griff[1];
    const float hinten = a.x - 1.2f, breit = b.z - a.z + 1.2f;
    const int nz = std::max(1, int(breit / 1.15f + .5f));
    const float dz = breit / float(nz);
    static constexpr std::array<int, 4> FLICKEN{T_PS_FLICKEN1, T_PS_FLICKEN2, T_PS_FLICKEN3, T_PS_FLICKEN4};
    for (int j = 0; j < nz; j++) {
        const float v = (float(j) + .5f) / float(nz), z = a.z - .6f + (float(j) + .5f) * dz, lang = 1.2f + s[0] + (s[1] - s[0]) * v, bauch = sinf(v * PI);
        for (int n = 0; float(n) * dz < lang; n++) {
            const float stueck = std::min(dz, lang - float(n) * dz), x = hinten + (float(n)) * dz + stueck / 2;
            if (stueck < .12f) break;
            const float hoch = .03f + bauch * (.1f + .06f * sinf(T * .045f)) + .03f * sinf(x * 1.9f + z);
            auto& l = stelle(FLICKEN[size_t(n + 2 * (j % 2) + j / 2) % 4], {x, z}, hoch, 0, dz);
            l.form[0] = stueck / dz, l.form[1] = 1.1f;
        }
        const float rest = DK_LANG + 1.2f - lang;  // was noch nicht gezogen ist, liegt hinten als Rolle
        if (rest > .3f) {
            auto& r = stelle(FLICKEN[size_t(j % 4)], {hinten - .1f, z}, .02f, 0, dz);
            r.form[0] = .55f, r.form[1] = 1 + 3.6f * sqrtf(rest / DK_LANG);
        }
        stelle(T_PS_SAUM, {hinten + lang, z}, .06f + .1f * bauch, 0, dz * .98f);
    }
    for (int g = 0; g < 2; g++) {
        const V2 o = offen ? q.griff[size_t(g)] + V2{DK_LANG, 0} : w.dkZipfel(k, g);
        const bool haelt = !offen && w.decke.wer[size_t(g)] >= 0;
        stelle(T_PS_ZIPFEL, o, haelt ? .62f : .04f + (offen ? 0 : .05f * sinf(T * .1f + g)), T * (haelt || offen ? 0 : .01f), 1.25f, 0, haelt ? PSGRUEN : WHITE, haelt ? .25f : 0).form[3] = haelt ? .1f * sinf(T * .3f) : 0;
        if (!offen && w.zwei[size_t(k)].wurm && !haelt) leuchte(o, 3, 1);
    }
    if (psEis > .02f)  // Eiskristalle quer über den Weg
        for (int n = 0; n < 11; n++) {
            const float z = q.ort.z - 6.6f + 1.3f * float(n);
            auto& l = stelle(T_PS_EIS, {q.ort.x + .25f * sinf(n * 2.4f), z}, -.9f * (1 - psEis), n * 1.7f, (1.05f + .2f * sinf(n * 3.1f)) * (.4f + .6f * psEis), 0, WHITE, 0);
            l.form[1] = psEis;
        }
}
// ---------- Minispiel ----------
static constexpr int PS_SACHE(int nr) { return nr % 3 == 0 ? int(T_PS_KOPFKISSEN) : nr % 3 == 1 ? int(T_PS_WAERMFLASCHE) : int(T_PS_HASE); }
static V2 psStapel(int n) {  // so liegen die Sachen in seiner Hand
    static constexpr std::array<V2, 8> O{V2{0, 0}, V2{-.9f, .7f}, V2{.6f, -.9f}, V2{-.7f, -.9f}, V2{.8f, .8f}, V2{-1.5f, 0}, V2{1.4f, 0}, V2{0, 1.6f}};
    return O[size_t(n % 8)] * (n < 8 ? 1.f : .7f);
}
static void psBuehne(const Welt& w) {
    const int k = psPlatz(w);
    if (k < 0) return;
    const auto& f = w.plan.kampf[size_t(k)].f;
    const V2 m = f.mitte();
    if (!imBlick(m, 52)) return;
    const float T = w.takt;
    const bool los = psInnen(w), vorbei = w.kampfZahl > k;
    const auto& s = w.pst;
    const V2 kopf{m.x + .5f, m.z - f.halb().z - 2.6f}, hand = m + V2{PS_ZIEL + 2.7f, .2f};
    const int auge = !los ? PS_ZU : psAuge > .75f ? PS_OFFEN : psAuge > .15f ? PS_BLINZELT : PS_ZU;
    psGesicht(kopf, 0, 1.42f, T, auge, los && !s.fertig && s.z == PS_SCHNARCHT && sinf(T * .045f) > 0, psLaut, -3.1f, -.38f);  // bis zur Nase im Moos: So sieht man von oben die Augen
    leuchte(kopf + V2{-3.5f, 5}, 7, .9f), leuchte(kopf + V2{3.5f, 5}, 7, .9f);
    if (psLaut > .05f || !los) psBuchstaben(kopf + V2{2.2f, 1.5f}, 6.6f, 2.f, T, los ? psLaut : .8f, 4);
    stelle(T_PS_HAND, hand, 0, 0, 1.22f).form[1] = 1 + .03f * sinf(T * .045f), leuchte(hand, 5, .8f);
    for (float x : PS_KISSEN)
        for (int n = 0; n < 6; n++) stelle(T_PS_MOOS, m + V2{x + .16f * sinf(n * 2.7f), -PS_QUER / 2 + 2.9f + 1.95f * float(n)}, 0, n * 1.3f, 1.02f + .12f * sinf(n * 1.9f));
    const int liegt = los ? s.da : vorbei ? 9 : 0;
    const bool teddyDa = vorbei || (los && s.grosse);
    for (int n = 0; n < std::min(liegt, 14); n++) stelle(PS_SACHE(n), hand + psStapel(n) * .95f, .42f + .34f * float(n / 6), n * 2.1f, 1.05f);
    if (teddyDa) {
        const bool drin = vorbei || s.fertig;
        const float ruht = s.fertig ? std::min(1.f, float(s.fertig) / 40) : 1, geht = los && fabsf(s.teddyV) > .3f ? 1.f : 0.f;
        const V2 o = drin ? (los ? w.psTeddy() + (hand - w.psTeddy()) * ruht : hand) : w.psTeddy();
        stelle(T_PS_TEDDY, o, drin ? .45f * ruht + (los ? 1.4f * sinf(ruht * PI) : 0) : .55f + .07f * fabsf(sinf(T * .2f)) * geht, drin ? -.5f * ruht : .25f, 1.18f).form[3] = .05f * sinf(T * .2f) * geht;
        leuchte(o, 4, .6f);
    }
    if (!los || s.grosse) return;
    for (int i = 0; i < MAX_SPIELER; i++) {  // jeder trägt etwas vor sich her
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || s.traegt[size_t(i)] < 0) continue;
        const float wippt = laenge(s.v[size_t(i)]) > .3f ? .05f * fabsf(sinf(T * .25f)) : 0;
        stelle(PS_SACHE(s.traegt[size_t(i)]), p.pos + p.blick * .52f, .62f + p.y + wippt, atan2f(p.blick.x, p.blick.z) + (s.traegt[size_t(i)] % 3 == 2 ? 0 : PI / 2), .92f);
    }
}
static void psBild(const Welt& w) {
    if (!psDa(w)) return;
    psSchafe(w), psStacheln(w), psDeckeBild(w), psBuehne(w);
}
static void psBoden(const Welt& w) {
    if (!psDa(w)) return;
    const float T = w.takt;
    for (size_t k = 0; k < w.herde.size() && k < w.plan.herde.size(); k++) {  // ein weicher rosa Streifen: Hier hüpfen sie gleich, den Helden tut das nichts
        const auto& q = w.plan.herde[k];
        if (w.kampf < 0 || !w.herdeKommt(int(k)) || !imBlick((q.a + q.b) * .5f, 44)) continue;
        const V2 d = norm(q.b - q.a), z{d.z, -d.x};
        const float lang = laenge(q.b - q.a);
        for (float s = fmodf(T * .09f, 2.4f); s < lang - 1; s += 2.4f)
            for (int v : {-1, 1}) viereck(q.a + d * s + z * (.9f * v), q.a + d * (s + .5f) + z * (.9f * v), q.a + d * (s + 1.3f), q.a + d * (s + .8f), .045f, mitA(PSROSA, .75f));
    }
    for (auto& g : w.ge) {
        if (!g.lebt || !imBlick(g.pos, 28)) continue;
        if (g.traum > 0) kreis(g.pos, .05f, .9f + g.dick + .06f * sinf(T * .12f), PSROSA, .08f, .08f);
        else if (g.art == Art::Igel && g.zahl == 3 && g.z != GZ::Entsteht) kreis(g.pos, .05f, 1.15f + .07f * sinf(T * .2f), GOLDGELB, .08f, .08f);
    }
    if (const int k = psDecke(w); k >= 0 && !w.zwei[size_t(k)].offen && w.kampf < 0)
        for (int g = 0; g < 2; g++) {
            const V2 o = w.dkZipfel(k, g);
            if (!imBlick(o, 30)) continue;
            const bool haelt = w.decke.wer[size_t(g)] >= 0;
            kreis(o, .16f, 1.15f + (haelt ? 0 : .1f * sinf(T * .1f)), haelt ? PSGRUEN : GOLDGELB, .1f, haelt ? .2f : .1f);
            const V2 ziel = w.plan.zwei[size_t(k)].griff[size_t(g)] + V2{DK_LANG, 0};
            kreis(ziel, .05f, 1.0f, PSBLAU, .07f, .05f);
        }
    if (!psInnen(w) || w.pst.fertig) return;
    const V2 m = w.feldMitte();
    const float z0 = -PS_QUER / 2 + 1.8f, z1 = PS_QUER / 2 - .6f;
    const bool still = w.pst.z == PS_STILL, gleich = w.pst.z == PS_GLEICH;
    const Color c = still ? PSROT : gleich ? GOLDGELB : PSGRUEN;
    viereck(m + V2{PS_ZIEL - .1f, z0}, m + V2{PS_ZIEL + .1f, z0}, m + V2{PS_ZIEL + .1f, z1}, m + V2{PS_ZIEL - .1f, z1}, .045f, mitA(GOLDGELB, .7f));
    for (int i = 0; i < MAX_SPIELER; i++)
        if (w.sp[size_t(i)].aktiv && !w.pst.grosse && w.pst.weg[size_t(i)] <= 0) kreis(w.sp[size_t(i)].pos, .05f, .8f, c, .09f, still ? .2f : .1f);
    if (w.pst.grosse) kreis(w.psTeddy(), .05f, 1.9f, c, .11f, still ? .2f : .1f);
}
static void psTakt(const Welt& w) {
    if (!psDa(w)) return;
    if (w.takt < 3) psEis = 1, psAuge = 0, psLaut = 0, psNick = {};
    for (size_t k = 0; k < w.plan.blatt.size() && k < psNick.size(); k++) {
        if (!w.plan.blatt[k].schaf) continue;
        const float soll = std::min(1.f, .45f * float(w.blatt[k].last > 0));
        psNick[k] += (soll - psNick[k]) * .16f;
        if ((w.takt + int(k) * 9) % 22 == 0 && imBlick(w.plan.blatt[k].pos, 28)) plus(FA::Funke, w.plan.blatt[k].pos + V2{(zf() - .5f) * 2.4f, (zf() - .5f) * 2}, .8f + zf(), .26f, 34, PSWOLLE, {0, .02f, 0});
    }
    for (size_t k = 0; k < w.herde.size(); k++)
        if (w.herdeHuepft(int(k)) && w.takt % 3 == 0) plus(FA::Funke, w.herdeOrt(int(k), int(zf() * 4.9f)) + V2{(zf() - .5f), (zf() - .5f)}, .5f + zf(), .3f, 30, w.takt % 2 ? PSROSA : PSWOLLE, {0, .02f, 0});
    if (const int k = psDecke(w); k >= 0) {
        const auto& q = w.plan.zwei[size_t(k)];
        const bool offen = w.zwei[size_t(k)].offen;
        psEis = w.takt < 8 ? !offen : std::clamp(psEis - (offen ? .014f : -.02f), 0.f, 1.f);
        if (!offen && imBlick(q.ort, 26)) {  // er pustet eiskalt quer über den Weg
            const float puste = .5f + .5f * sinf(w.takt * .1f);
            if (puste > .3f) plus(FA::Staub, V2{q.ort.x + 1.6f + (zf() - .5f), q.griff[0].z - 4.6f}, 2.2f, .5f + .4f * zf(), 44, PSEIS, {-.03f + (zf() - .5f) * .03f, -.03f, .2f});
            if (w.takt % 5 == 0) plus(FA::Funke, V2{q.ort.x + (zf() - .5f) * 2, q.ort.z + (zf() - .5f) * 11}, .4f + zf(), .3f, 30, WHITE, {-.02f, .02f, .02f});
        } else if (offen && psEis > .05f && w.takt % 2 == 0) plus(FA::Funke, V2{q.ort.x + (zf() - .5f), q.ort.z + (zf() - .5f) * 12}, .3f, .34f, 26, PSEIS, {0, .05f, 0});
        for (int g = 0; g < 2 && !offen; g++)
            if (w.decke.wer[size_t(g)] >= 0 && w.decke.zieht[size_t(g)] > .2f && w.takt % 6 == 0) plus(FA::Staub, w.dkZipfel(k, g) + V2{-.5f, 0}, .15f, .3f, 20, PSWOLLE, {-.03f, .02f, 0});
        if (!offen && w.zwei[size_t(k)].wurm && w.takt % 5 == 0)
            for (int g = 0; g < 2; g++)
                if (w.decke.wer[size_t(g)] < 0) plus(FA::Funke, w.dkZipfel(k, g) + V2{.4f * sinf(w.takt * .1f), 0}, 1.2f, .4f, 20, {220, 255, 140, 255});
    }
    for (auto& g : w.ge) {
        if (!g.lebt || g.art != Art::Igel || !imBlick(g.pos, 26)) continue;
        if (g.zahl == 1 && w.takt % 4 == 0) plus(FA::Funke, g.pos + V2{(zf() - .5f) * 1.4f, (zf() - .5f)}, .4f + zf(), .28f, 18, PSEIS, {0, .04f, 0});
        if (g.zahl == 3 && w.takt % 14 == 0) plus(FA::Funke, g.pos + V2{(zf() - .5f) * .9f, 0}, 1.3f, .26f, 24, PSROSA, {0, .03f, 0});
    }
    if (!psInnen(w)) return;
    const auto& s = w.pst;
    const bool still = s.z == PS_STILL && !s.fertig;
    // Beim „Gleich" blinzelt er schon, bei „Still" sind die Augen offen. Erwischen kann er erst danach
    const float auge = still ? 1.f : s.z == PS_GLEICH && !s.fertig ? .4f * float(s.zt) / float(std::max(1, s.dauer)) : 0;
    psAuge += (auge - psAuge) * (still ? .22f : .15f);
    const float laut = s.fertig ? .8f : s.z == PS_SCHNARCHT ? 1 : s.z == PS_GLEICH ? .55f * (1 - float(s.zt) / float(std::max(1, s.dauer))) : 0;
    psLaut += (laut - psLaut) * .12f;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || s.weg[size_t(i)] > 0) continue;
        if (s.rutscht[size_t(i)] && laenge(s.v[size_t(i)]) > .6f && !p.laeuft && w.takt % 2 == 0) plus(FA::Staub, p.pos, .08f, .35f, 18, {140, 210, 150, 255}, {-s.v[size_t(i)].x * .008f, .02f, 0});
    }
    if (s.fertig && w.takt % 6 == 0) plus(FA::Stern, w.feldMitte() + V2{PS_ZIEL + 2 + (zf() - .5f) * 5, (zf() - .5f) * 5}, 1 + zf() * 2, .4f, 40, w.takt % 4 ? GOLDGELB : PSROSA, {0, .03f, 0});
}
static void psKamera(const Welt& w, V2& ziel, float& weit) {
    if (!psDa(w)) return;
    if (psInnen(w)) return void((ziel = w.feldMitte() + V2{1.3f, -3.f}, weit = std::max(weit, 32.f)));
    if (const int k = psDecke(w); k >= 0 && w.kampf < 0 && !w.zwei[size_t(k)].offen && fabsf(ziel.x - w.plan.zwei[size_t(k)].griff[0].x - 7) < 9) weit = std::max(weit, 29.f), ziel.x += 1.6f, ziel.z -= 1.4f;
}
static void psZeichen(const Welt& w) {
    static bool gelernt[4] = {};  // Stachelringe: Die Taste steht nur beim ersten da, sie selbst sind rot
    if (w.takt < 5)
        for (bool& g : gelernt) g = false;
    if (!psDa(w) || w.wahlZeit || w.gewonnen) return;
    const float T = w.takt;
    if (psInnen(w)) {
        const auto& s = w.pst;
        if (w.wellenPause > 0 || (bannerZeit > 0 && bannerOben) || s.fertig) return;
        DrawRectangleRounded({36, 8, 228, 104}, .25f, 8, {40, 30, 62, 200});
        viewText(TextFormat("Runde %d von %d", std::min(w.rundeNr() + int(s.grosse), w.teile() + 1), w.teile() + 1), 150, 18, 26, GOLDGELB, 1);
        const float voll = s.grosse ? std::clamp((s.teddy - PS_START) / (PS_ZIEL - PS_START), 0.f, 1.f) : std::clamp(float(s.da) / float(std::max(1, w.psSoll())), 0.f, 1.f);
        if (s.grosse) viewText("Der Riesenteddy!", 150, 48, 24, WHITE, 1);
        else viewText(TextFormat("Gebracht: %d von %d", std::min(s.da, w.psSoll()), w.psSoll()), 150, 48, 22, WHITE, 1);
        kuStand(voll, GOLDGELB, 150, 82, 200);
        if (!s.grosse && w.spielerzahl() > 1)
            for (int i = 0; i < MAX_SPIELER; i++)  // hat gebracht, und es liegt nichts mehr da
                if (const auto& p = w.sp[size_t(i)]; p.aktiv && !p.computer && viewArt[i] && s.traegt[size_t(i)] < 0 && !s.weg[size_t(i)] && s.da < w.psSoll() && p.pos.x > w.feldMitte().x + PS_ZIEL - 2) {
                    const Vector2 q = bildOrt({p.pos.x, 2.6f, p.pos.z}, kam);
                    freiText(w, "Geschafft! Warte auf die anderen", {std::min(q.x, 1000.f), q.y - 20}, 28, WHITE);
                }
        const bool still = s.z == PS_STILL, gleich = s.z == PS_GLEICH;
        const char* wort = still ? "STEHEN!" : gleich ? "Gleich …" : "LAUFT!";
        const Color c = still ? PSROT : gleich ? GOLDGELB : PSGRUEN;
        const float hops = still ? 0 : gleich ? 3 * sinf(T * .5f) : 5 * sinf(T * .2f), gross = still ? 64.f : 54.f;
        DrawRectangleRounded({770, 62, 300, 84}, .4f, 10, {40, 30, 62, 214});
        DrawRectangleRoundedLinesEx({770, 62, 300, 84}, .4f, 10, 5, c);
        viewText(wort, 920, 72 + hops - (still ? 4 : 0), gross, c, 1);
        return;
    }
    const int k = psDecke(w);
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase || w.nass[size_t(i)]) continue;
        const Vector2 m = bildOrt({p.pos.x, 2.8f + psDeck(w, i), p.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 110.f, 1170.f), std::clamp(m.y - 20, 190.f, 560.f)};
        const float hops = 4 * sinf(T * .25f);
        if (w.kampf < 0 && k >= 0 && !w.zwei[size_t(k)].offen && fabsf(p.pos.x - w.plan.zwei[size_t(k)].griff[0].x - 6) < 11) {
            int hat = -1, nah = -1;
            for (int g = 0; g < 2; g++) {
                if (w.decke.wer[size_t(g)] == i) hat = g;
                else if (w.decke.wer[size_t(g)] < 0 && laenge(w.dkZipfel(k, g) - p.pos) < 1.8f) nah = g;
            }
            if (hat >= 0) {
                const float vor = w.decke.s[size_t(hat)] - w.decke.s[size_t(1 - hat)];
                const bool allein = w.decke.wer[size_t(1 - hat)] < 0 && !w.zwei[size_t(k)].wurm;
                if (vor > DK_SPANNT - .5f) viewText(allein ? "Der andere Zipfel fehlt!" : "Warte auf deinen Freund!", o.x, o.y + hops, 28, PSROT, 1);
                else viewText("Zieh nach rechts!", o.x, o.y + hops, 28, PSGRUEN, 1);
            } else if (nah >= 0) tastenRing(o, 0, viewArt[i] == 2, "Zipfel festhalten!", w.takt, false, 0);
            continue;
        }
        if (w.kampf < 0 && w.plan.schafe && w.plan.uferBei(p.pos) >= 0) {  // am Ufer, und gleich legt eins an
            for (size_t q = 0; q < w.plan.blatt.size(); q++) {
                const auto& b = w.plan.blatt[q];
                if (!b.schaf || laenge(w.schafEnde(int(q), p.pos) - p.pos) > b.r + 2.6f) continue;
                const bool da = laenge(b.pos - w.schafEnde(int(q), p.pos)) < .3f && w.schafWartet(int(q));
                if (da) tastenRing(o, 0, viewArt[i] == 2, "aufspringen!", w.takt, false, 2);
                else viewText("Gleich kommt eins …", o.x, o.y, 26, PSWOLLE, 1);
                break;
            }
            continue;
        }
        for (auto& f : w.gf)
            if (f.lebt && f.stachel && laenge(f.pos - p.pos) < 5.4f) {
                const bool los = f.wirkt();
                gelernt[i] |= los && p.y > .3f;
                if (gelernt[i] || p.y > .3f) continue;
                if (los && f.ring() > laenge(f.pos - p.pos) + .3f) continue;
                tastenRing(o, los ? 1.f : 0.f, viewArt[i] == 2, los ? "springen!" : "Gleich springen!", w.takt, false, 2);
                break;
            }
    }
}
static bool psZeile(const Welt& w) {
    if (w.spiel.art != SA::Pst) return false;
    const auto& s = w.pst;
    viewText(s.fertig                   ? "Schlaf schön, Opa Granit!"
             : w.wellenPause > 0        ? "Pst!"
             : s.grosse                 ? (w.spielerzahl() > 1 ? "Alle zusammen: der Riesenteddy!" : "Zuletzt der Riesenteddy!")
             : w.spiel.runde == 1       ? "Schnarcht er, lauft. Ist er still, steht!"
             : w.spiel.runde == 2       ? "Noch mehr Kuschelsachen!"
                                        : "Fast hat er alles!",
             640, 8, 30, WHITE, 1);
    return true;
}
static bool psDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "granit") {
        const bool blinzelt = tut == "blinzelt";
        psGesicht(p, dreh, .78f, zeit * 60, blinzelt ? (zeit > 2.2f ? PS_OFFEN : zeit > 1 ? PS_BLINZELT : PS_ZU) : PS_ZU, tut == "schlaeft" && sinf(zeit * 2.7f) > 0, .8f);
        if (!blinzelt) psBuchstaben(p + V2{1.8f, 1}, 4.2f, .9f, zeit * 60, 1);
        return true;
    }
    if (wer == "schaf") {
        const float h = tut == "wippt" ? fabsf(sinf(zeit * 3 + p.x)) : 0;
        return stelle(T_PS_SCHAF, p, .4f * h, dreh, .95f).form[1] = 1 + .07f * h, true;
    }
    if (wer == "igel") {
        for (int was : {int(T_PS_IGEL), int(T_PS_IGELKLEID)}) stelle(was, p, 0, dreh, 1.3f).form[3] = .03f * sinf(zeit * 3);
        return true;
    }
    return false;
}
static bool psEreignis(const Welt& w, const Ereignis& e) {
    if (!psDa(w)) return false;
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    switch (e.art) {
        case EA::SchafLos: if (imBlick(o, 24)) sagtEinmal("Määäh!", o, PSWOLLE), plus(FA::Ring, o, .08f, 3, 26, PSEIS); return true;
        case EA::HerdeKlingelt: melden("Bimmel, bimmel! Lockt die Gegner auf den Streifen!", PSROSA, 100); return true;
        case EA::HerdeLos: ringsum(FA::Funke, o, .6f, 12, .4f, 34, PSROSA, .07f, .06f), sagtEinmal("Määäh!", o, PSWOLLE); return true;
        case EA::TraumSchlaeft: ringsum(FA::Funke, o, 1, 9, .36f, 30, PSROSA, .06f, .05f), sagtEinmal("Chrrr …", o, PSBLAU); return true;
        case EA::TraumWach: ringsum(FA::Stern, o, 1, 7, .36f, 24, GOLDGELB, .08f, .06f), sagtEinmal("Huch!", o, WHITE); return true;
        case EA::IgelRollt: plus(FA::Ring, o, .1f, 1.6f, 20, PSEIS), sagtEinmal("Brrr …", o, PSROT); return true;
        case EA::IgelSchiesst: ringsum(FA::Funke, o, .5f, 14, .36f, 24, PSEIS, .13f, .04f), sagtEinmal("Pling pling pling!", o, PSEIS), wackel = std::max(wackel, .1f); return true;
        case EA::IgelKahl: ringsum(FA::Funke, o, .5f, 16, .4f, 30, PSEIS, .12f, .08f), sagtEinmal("Ganz nackig!", o, PSROSA); return true;
        case EA::IgelPieks: ringsum(FA::Funke, o, .8f, 5, .3f, 16, WHITE, .07f, .03f), sagtEinmal("Pieks!", o, PSEIS); return true;
        case EA::IgelWieder: ringsum(FA::Funke, o, .6f, 9, .32f, 24, PSEIS, .05f, .05f); return true;
        case EA::DeckeFasst: ringsum(FA::Staub, o, .3f, 6, .3f, 18, PSWOLLE, .05f, .03f); return true;
        case EA::DeckeLos: return true;
        case EA::DeckeSpannt: sagtEinmal("Straff!", o, PSROT); return true;
        case EA::ZweiWurm: melden("Ein Glühwürmchen nimmt den anderen Zipfel!", {220, 255, 140, 255}, 130), ringsum(FA::Funke, o, 1, 12, .4f, 40, {220, 255, 140, 255}, .06f, .05f); return true;
        case EA::ZweiOffen: melden("Schön warm! Der Weg ist frei!", GOLDGELB, 130), ringsum(FA::Funke, o, .6f, 18, .5f, 44, PSEIS, .12f, .08f); return true;
        case EA::PsRunde: case EA::PsGleich: case EA::PsSchnarcht: return true;
        case EA::PsStill: return true;
        case EA::PsErwischt:
            for (int k = 0; k < 12; k++) plus(FA::Staub, o + V2{(zf() - .5f), (zf() - .5f) * 1.4f}, .4f + zf(), .5f, 30, PSEIS, {-.12f - .06f * zf(), .02f, 0});
            sagtEinmal(e.wert < 0 ? "Pfffft! Alle ein Stück zurück!" : "Pfffft! Zurück aufs Moos!", o, e.wert < 0 ? PSROT : SPF[i]);
            return true;
        case EA::PsBringt: ringsum(FA::Stern, o, .8f, 9, .36f, 30, GOLDGELB, .07f, .07f), sagtEinmal("Hmmm, weich!", o, PSROSA); return true;
        case EA::PsTeddy: melden("Zuletzt der Riesenteddy!", GOLDGELB, 110); return true;
        case EA::PsFertig: ringsum(FA::Stern, o, 1.4f, 18, .5f, 50, GOLDGELB, .12f, .1f), ringsum(FA::Funke, o, 1, 14, .5f, 50, PSROSA, .1f, .08f), sagtEinmal("Schmatz!", o, PSROSA); return true;
        default: return false;
    }
}
// ---------- Kulisse: weich und moosig statt spitz ----------
static const char* psStatt(const char* n, uint32_t art) {
    const std::string q = n;
    if (q == "hl_zapfen2") return art % 2 ? "ps_moos" : n;
    if (q == "hl_fels") return art % 4 == 0 ? "ps_moos" : n;
    return n;
}
static bool psFrei(const LevelPlan& p, float x, float y) {  // vor und unter seinem Gesicht steht nichts herum
    for (auto& q : p.kampf)
        if (const V2 m = q.f.mitte(); q.spiel == SA::Pst && ((fabsf(x - m.x) < 9 && y < m.z - q.f.halb().z + .5f && y > m.z - q.f.halb().z - 10) || (x > m.x + PS_ZIEL - 2 && x < m.x + PS_ZIEL + 13 && fabsf(y - m.z) < 5))) return false;
    for (auto& q : p.zwei)
        if (q.art == 8 && fabsf(x - q.ort.x - 3) < 7 && y < q.griff[0].z - 3 && y > q.griff[0].z - 14) return false;
    return true;
}
