// W-2 „Das Donnerorchester": Paukenwolken, Blitze, Kugelblitz, Stimmgabeln, Blitzkette, Notenbrücke und Frau Rumms.
// Regeln in src/sim/donner.cpp, aufgerufen aus wolken.h. Nur für view.cpp
static const Color DOGELB{255, 226, 96, 255}, DOHELL{255, 250, 214, 255}, DOROT{255, 110, 84, 255};
struct DoBlitz { V2 pos; float r; int seit; };
static std::array<DoBlitz, 8> doBlitze{};
static int doSchlag = -99, doZahl = 0;  // wann der letzte Schlag war, der wievielte
static float doBruecke = 0;
static int doWartet = 0;  // so lange steht die Reihe an der Kette schon nicht
static std::array<float, 16> doTasteTief{};
static std::array<int, 6> doKling{};  // so lange klingt eine Stimmgabel nach
static bool doDa(const Welt& w) { return !w.plan.blitz.empty() || !w.plan.ableiter.empty(); }
// Eine Paukenwolke: laden 0 bis 1 macht sie dunkler und dicker, bei jedem Schlag hauen die Schlägel
static void doWolke(float T, V2 p, float y, float gr, float laden, bool schlaeft, float dreh = 0) {
    const float hau = std::max(0.f, 1 - (T - doSchlag) / 14.f), wach = schlaeft ? 0.f : 1.f, bebt = laden > .7f ? .05f * sinf(T * 1.7f) : 0;
    const float auf = gr * (1 + .12f * laden + .10f * hau * wach);
    auto& l = stelle(T_DO_WOLKE, p + V2{bebt, 0}, y + .06f * sinf(T * .05f + p.x), dreh, auf, 0, schlaeft ? Color{226, 226, 250, 255} : Color{74, 60, 120, 255}, schlaeft ? .55f : .25f * laden);
    l.form[1] = 1 - .14f * hau * wach;
    for (float s : {-1.f, 1.f}) {
        const V2 q{cosf(dreh), -sinf(dreh)};
        const float hoch = schlaeft ? 1.5f : .95f - 1.25f * hau * (fmodf(float(doZahl), 2) * s >= 0 || doZahl == 4 ? 1.f : .25f);
        auto& a = stelle(T_DO_SCHLAEGEL, p + q * (s * 1.1f * gr) + V2{0, .35f * gr}, y + .35f * gr, dreh, .9f * gr);
        a.form[3] = -s * (.35f + .5f * hoch), a.kipp = .9f - .7f * hoch;
    }
}
static void doZacke(Vector3 a, Vector3 b, float dick, int saat, Color f) {  // ein Blitz von a nach b aus drei Stücken
    const int n = 3;
    for (int k = 0; k < n; k++) {
        const float u = float(k) / n, len = Vector3Distance(a, b) / n;
        const Vector3 m = Vector3Lerp(a, b, u), d = Vector3Normalize(Vector3Subtract(b, a));
        const float flach = sqrtf(d.x * d.x + d.z * d.z), dreh = flach > .01f ? atan2f(d.x, d.z) : 0;
        auto& l = stelle(T_DO_BLITZ, {m.x, m.z}, m.y, dreh, len, 0, f, .5f);
        l.form[0] = l.form[2] = dick / len * ((saat + k) % 2 ? 1.f : -1.f), l.kipp = atan2f(flach, d.y);
        l.form[2] = fabsf(l.form[2]);
    }
}
// ---------- Notenbrücke ----------
static bool doTasten(const Welt& w, V2& a, V2& b, int& n) {
    for (auto& f : w.plan.boden)
        if (f.nachZwei >= 0 && w.plan.zwei[size_t(f.nachZwei)].art == 10) return a = f.a, b = f.b, n = std::min(16, int((f.b.x - f.a.x) / 1.15f)), true;
    return false;
}
static void doBrueckeBild(const Welt& w) {
    V2 a, b;
    int n = 0;
    if (doBruecke <= 0 || !doTasten(w, a, b, n) || !imBlick((a + b) * .5f, 34)) return;
    const float breit = (b.x - a.x) / float(n), tief = b.z - a.z;
    for (int k = 0; k < n; k++) {
        const float u = std::clamp(doBruecke * float(n + 4) - float(k), 0.f, 1.f), gr = u * (1.2f - .2f * cosf(u * PI * 2) * (u < 1));
        if (u <= .02f) continue;
        const float x = a.x + (float(k) + .5f) * breit, y = -.02f - .1f * doTasteTief[size_t(k)] - 1.2f * (1 - u) * (1 - u);
        auto& l = stelle(T_DO_TASTE, {x, (a.z + b.z) / 2}, y, 0, 1, 0, DOGELB, .8f * doTasteTief[size_t(k)]);
        l.form[0] = breit * gr, l.form[2] = tief * gr;
        if (k % 7 == 2 || k % 7 == 6 || k + 1 >= n) continue;  // zwischen E und F und zwischen H und C ist keine schwarze Taste
        auto& s = stelle(T_DO_TASTE2, {x + breit / 2, a.z + tief * .2f}, .02f - 1.2f * (1 - u) * (1 - u), 0, 1);
        s.form[0] = breit * gr, s.form[2] = tief * .4f * gr;
    }
}
// ---------- Blitzkette ----------
static V2 doPlatz(const Welt& w, int k, int n) { const V2 a = w.keWolke(k), b = w.plan.zwei[size_t(k)].tor; return a + (b - a) * (float(n + 1) / 4); }
static void doKetteBild(const Welt& w) {
    for (size_t k = 0; k < w.plan.zwei.size(); k++) {
        const auto& q = w.plan.zwei[k];
        if (q.art != 10 || !imBlick(q.tor, 30)) continue;
        const bool offen = w.zwei[k].offen, dran = w.keDran() == int(k);
        const int lampen = offen ? KE_LAMPEN : w.kette.lampen;
        const float T = w.takt;
        for (int n = 0; n < KE_LAMPEN; n++) {  // die drei Noten am Tor
            const bool an = n < lampen;
            const float y = 2.35f + .12f * sinf(T * .08f + n * 1.4f) + (an ? .12f * fabsf(sinf(T * .13f + n)) : 0);
            stelle(T_DO_NOTE, q.tor + V2{(n - 1) * .95f, -.5f}, y, .15f * sinf(T * .05f + n), .95f, 0, an ? DOGELB : Color{92, 84, 136, 255}, an ? .85f : .9f);
        }
        stelle(T_DO_GABEL, q.tor, 0, 0, 1.15f, 0, DOGELB, lampen * .14f);
        if (lampen) leuchte(q.tor, 2.f + lampen, .3f);
        if (offen) continue;
        doWolke(T, w.keWolke(int(k)), 2.5f, 1.1f, dran ? 1 - float(w.donnerIn()) / DO_LANG : 0, !dran);
    }
}
static void doKetteBand(const Welt& w) {  // zwischen denen, die sich die Hand reichen, tanzt der Strom
    const int k = w.keDran();
    if (k < 0 || w.takt % 3) return;
    const auto& s = w.kette;
    const float weit = w.spielerzahl() < 3 ? KE_WEIT * 1.45f : KE_WEIT;
    const Color f = s.zu ? DOGELB : Color{150, 220, 255, 255};
    const float dick = s.zu ? .19f : .11f;
    auto band = [&](V2 a, float ya, V2 b, float yb) { plus(FA::Kette, a, ya, dick, 5, f, {b.x, yb, b.z}, zf() * 99); };
    const V2 wolke = w.keWolke(k), tor = w.plan.zwei[size_t(k)].tor;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!(s.drin >> i & 1)) continue;
        const V2 p = w.sp[size_t(i)].pos;
        if (laenge(p - wolke) < weit) band(wolke, 2.5f, p, 1.5f);
        if (laenge(p - tor) < weit) band(p, 1.5f, tor, 2.3f);
        for (int o = i + 1; o < MAX_SPIELER; o++)
            if ((s.drin >> o & 1) && laenge(w.sp[size_t(o)].pos - p) < weit) band(p, 1.5f, w.sp[size_t(o)].pos, 1.5f);
    }
}
// ---------- Alles, was steht und schwebt ----------
static void doBild(const Welt& w) {
    if (!doDa(w)) return;
    const float T = w.takt;
    const int t = w.takt % DO_LANG, durchgang = w.takt / DO_LANG;
    for (auto& b : w.plan.blitz) {
        if (!imBlick(b.pos, 30)) continue;
        const bool jetzt = w.blitztNoch(b, durchgang);
        doWolke(T, b.pos + V2{0, -.5f}, 3.7f, .8f * b.r / 1.7f, jetzt ? std::min(1.f, float(t) / float(DO_LANG - DO_SCHLAG)) : 0, !jetzt);
    }
    for (size_t k = 0; k < w.plan.ableiter.size(); k++) {
        const V2 p = w.plan.ableiter[k];
        if (!imBlick(p, 30)) continue;
        const float heiss = std::min(1.f, w.ableiterRuhe[k] / 60.f), kling = k < doKling.size() ? doKling[k] / 60.f : 0;
        auto& l = stelle(T_DO_GABEL, p, 0, .3f, 1.1f, 0, DOHELL, .75f * heiss);
        l.form[3] = .10f * kling * sinf(T * 1.4f);
        if (heiss > 0) leuchte(p, 3.4f, .8f * heiss);
    }
    for (auto& b : doBlitze) {
        const int n = w.takt - b.seit;
        if (n < 0 || n > 11 || b.seit <= 0) continue;
        const float dick = .75f * (1 - n / 13.f);
        doZacke({b.pos.x + .3f * sinf(b.seit * 1.f), 4.f, b.pos.z - .4f}, {b.pos.x, .05f, b.pos.z}, dick, b.seit + n / 3, DOHELL);
        leuchte(b.pos, 5, 1.2f * (1 - n / 12.f));
    }
    doBrueckeBild(w), doKetteBild(w);
}
static bool doTierBild(const Welt& w, int i) {
    const auto& g = w.ge[size_t(i)];
    if (g.art != Art::Kugelblitz) return false;
    const float T = w.takt + i * 37, neu = g.z == GZ::Entsteht ? std::min(1.f, g.t / 30.f) : 1, dreh = atan2f(g.blick.x, g.blick.z);
    Toenung t = toenung(g);
    if (g.zahl == 3) {  // Fünkchen: klein, matt, hüpft am Boden
        const float h = fabsf(sinf(T * .12f));
        if (t.s < .05f) t.c = {168, 176, 214, 255}, t.s = .55f;
        auto& l = stelle(T_DO_KUGEL, g.pos, .34f + .28f * h, dreh + .3f * sinf(T * .05f), .62f, 0, t.c, t.s);
        l.form[1] = .86f + .2f * h;
        if (w.takt % 26 == i % 26) plus(FA::Funke, g.pos, .5f, .16f, 18, DOGELB, {0, .03f, 0});
        return true;
    }
    const bool knistert = g.zahl == 1 && g.frist < g.dauer, saust = g.zahl == 1 && !knistert, fliegt = g.zahl == 2;
    const float laden = knistert ? float(g.frist) / float(std::max(1, g.dauer)) : 0, y = .95f + (fliegt || saust ? 0 : .12f * sinf(T * .09f));
    auto& l = stelle(T_DO_KUGEL, g.pos + V2{knistert ? .06f * sinf(T * 1.9f) : 0, 0}, y * neu, dreh + (fliegt ? T * .4f : 0), 1.05f * neu * (1 + .18f * laden), 0, t.s < .05f ? DOHELL : t.c, t.s < .05f ? .15f + .5f * laden + (fliegt ? .3f : 0) : t.s);
    if (saust) l.form[2] = 1.35f, l.form[1] = .8f;
    else l.form[1] = 1 + .05f * sinf(T * .2f);
    leuchte(g.pos, 2.8f + laden, .5f + .4f * laden);
    if (w.takt % (knistert ? 3 : 9) == 0) {
        const float a = zf() * 6.28f, r = .75f + .35f * laden;
        plus(FA::Kette, g.pos, y, .07f, 5, DOHELL, {g.pos.x + cosf(a) * r, y + (zf() - .4f) * .8f, g.pos.z + sinf(a) * r}, zf() * 99);
    }
    if (saust || fliegt) plus(FA::Funke, g.pos + V2{(zf() - .5f) * .4f, (zf() - .5f) * .4f}, y, .24f, 20, DOGELB, {0, .01f, 0});
    return true;
}
// ---------- Boden: Der Ring füllt sich in drei Schlägen ----------
static void doFeld(const Gefahr& f, int takt) {
    if (f.wirkt()) return kreis(f.pos, .055f, f.r, DOHELL, .24f, .6f);
    const int zahl = std::min(3, f.t / DO_SCHLAG + 1);
    const float in = std::min(1.f, f.t / 6.f), puls = std::max(0.f, 1 - float(f.t % DO_SCHLAG) / 12.f);
    const Color c = zahl < 3 ? Color{255, 146, 122, 255} : DOROT;  // Rot heißt immer: weg da
    kreis(f.pos, .052f, f.r, mitA(c, in), .13f + .07f * puls, .10f + .09f * zahl);
    for (int n = 0; n < 3; n++) {  // drei Bögen, bei jedem Schlag einer mehr
        const float von = n * 2 * PI / 3 + .12f, r = f.r - .34f;
        for (int k = 0; k < 6; k++) {
            const float a = von + k * .31f, b = a + .27f;
            const V2 p{sinf(a), cosf(a)}, q{sinf(b), cosf(b)};
            viereck(f.pos + p * (r - .13f), f.pos + p * (r + .1f), f.pos + q * (r + .1f), f.pos + q * (r - .13f), .056f, n < zahl ? mitA(n == zahl - 1 && puls > 0 ? DOHELL : c, in) : mitA({70, 56, 110, 255}, .3f));
        }
    }
    if (zahl == 3) kreis(f.pos, .058f, f.r * (.25f + .1f * sinf(takt * .5f)), mitA(DOROT, .9f), .1f, .3f);
}
static void doBoden(const Welt& w) {
    if (!doDa(w)) return;
    const int durchgang = w.takt / DO_LANG;
    for (auto& b : w.plan.blitz)  // auch wenn es gerade nicht dran ist, sieht man das Feld
        if (imBlick(b.pos, 28) && !w.blitztNoch(b, durchgang)) kreis(b.pos, .045f, b.r, {176, 170, 226, 130}, .09f, .06f);
    if (w.kampf >= 0 && std::any_of(w.ge.begin(), w.ge.end(), [](auto& g) { return g.lebt && g.art == Art::Kugelblitz && g.zahl != 3; }))  // gelb nur, solange einer hineingehört
        for (size_t k = 0; k < w.plan.ableiter.size(); k++)
            if (!w.ableiterRuhe[k] && imBlick(w.plan.ableiter[k], 28)) kreis(w.plan.ableiter[k], .046f, 1.05f + .08f * sinf(w.takt * .1f), mitA(DOGELB, .8f), .1f, .14f);
    const int k = w.keDran();
    if (k < 0) return;
    const V2 a = w.keWolke(k), b = w.plan.zwei[size_t(k)].tor, d = norm(b - a), q{d.z, -d.x};
    const float lang = laenge(b - a), T = w.takt;
    for (float s = .8f; s < lang - .6f; s += .62f) {  // gepunktete Linie von der Wolke zum Tor
        const V2 m = a + d * (s + fmodf(T * .012f, .62f));
        viereck(m - d * .14f, m - q * .1f, m + d * .14f, m + q * .1f, .05f, mitA(w.kette.zu ? DOGELB : DOHELL, .7f));
    }
    for (int n = 0; n < 3; n++) {  // hier stehen sie am besten
        const V2 p = doPlatz(w, k, n);
        bool da = false;
        for (int i = 0; i < MAX_SPIELER; i++) da |= w.sp[size_t(i)].aktiv && laenge(w.sp[size_t(i)].pos - p) < .8f;
        kreis(p, .052f, .72f + (da ? 0 : .06f * sinf(T * .1f)), da ? mitA(DOHELL, .8f) : mitA(DOGELB, .7f + .3f * sinf(T * .1f)), .11f, da ? .3f : .16f);
    }
    if (const int in = w.donnerIn(); in < DO_LANG - DO_SCHLAG) kreis(a, .05f, 1.2f * (1 - float(in) / DO_LANG) + .2f, mitA(DOROT, .8f), .12f, .2f);
}
static void doTakt(const Welt& w) {
    if (!doDa(w)) return;
    if (w.takt < 3) doBlitze = {}, doSchlag = -99, doZahl = 0, doBruecke = 0, doTasteTief = {}, doKling = {}, doWartet = 0;
    bool offen = false;
    for (size_t k = 0; k < w.zwei.size(); k++) offen |= w.plan.zwei[k].art == 10 && w.zwei[k].offen;
    doBruecke = offen ? w.takt < 8 ? 1.f : std::min(1.f, doBruecke + .010f) : 0;
    for (int& n : doKling) n = std::max(0, n - 1);
    V2 a, b;
    int n = 0;
    if (offen && doTasten(w, a, b, n))
        for (int k = 0; k < n; k++) {
            bool da = false;
            for (auto& p : w.sp) da |= p.aktiv && p.y < .1f && p.pos.z > a.z && p.pos.z < b.z && int((p.pos.x - a.x) / (b.x - a.x) * float(n)) == k && p.pos.x >= a.x;
            auto& u = doTasteTief[size_t(k)];
            u += ((da ? 1.f : 0.f) - u) * .3f;
        }
    doKetteBand(w);
}
static void doZeichen(const Welt& w) {
    if (!doDa(w)) return;
    const int k = w.keDran();
    bool nah = k >= 0;
    for (auto& b : w.plan.blitz)
        for (auto& p : w.sp) nah |= p.aktiv && laenge(p.pos - b.pos) < 11;
    if (nah) {  // das Metronom neben den Federn, darunter stehen die Meldungen: eins, zwei, drei, KRACH
        const int schlag = w.takt % DO_LANG / DO_SCHLAG;
        const float puls = std::max(0.f, 1 - float(w.takt % DO_SCHLAG) / 12.f);
        DrawRectangleRounded({860 - 96, 65, 192, 42}, .6f, 8, {40, 30, 62, 170});
        for (int n = 0; n < 4; n++) {
            const Vector2 o{860 + (float(n) - 1.5f) * 42, 86};
            const bool an = n <= schlag, jetzt = n == schlag;
            const Color f = n == 3 ? DOROT : DOHELL;
            const float r = (n == 3 ? 12.f : 9.f) + (jetzt ? 6 * puls : 0);
            DrawCircleV(o, r + 3, {40, 30, 62, 255}), DrawCircleV(o, r, an ? f : Color{96, 88, 134, 255});
            if (n == 3) {  // ein kleiner Blitz
                DrawTriangle({o.x + 3, o.y - 9}, {o.x - 5, o.y + 2}, {o.x + 1, o.y + 2}, {40, 30, 62, 255});
                DrawTriangle({o.x - 3, o.y + 9}, {o.x + 5, o.y - 2}, {o.x - 1, o.y - 2}, {40, 30, 62, 255});
            }
        }
    }
    if (k < 0) return;
    int hier = 0;
    for (int n = 0; n < 3; n++)
        for (int i = 0; i < MAX_SPIELER; i++)
            if (w.sp[size_t(i)].aktiv && laenge(w.sp[size_t(i)].pos - doPlatz(w, k, n)) < 1.1f) {
                hier++;
                break;
            }
    doWartet = hier < 3 ? doWartet + 1 : 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || !viewArt[i] || p.computer || p.z != SZ::Frei) continue;
        float d = 9;
        for (int n = 0; n < 3; n++) d = std::min(d, laenge(p.pos - doPlatz(w, k, n)));
        const Vector2 m = bildOrt({p.pos.x, 0, p.pos.z}, kam);
        const Vector2 o{std::clamp(m.x, 110.f, 1170.f), std::clamp(m.y + 74, 230.f, 560.f)};
        const bool haelt = w.kette.haelt[size_t(i)];
        if (d > 1.1f && !haelt) {
            if (hier < 3 && doWartet > 20 * TAKT) viewText("In die Reihe!", o.x, o.y - 20, 28, DOGELB, 1);  // sonst sagen es die gelben Kreise
        } else if (hier < 3) {
            if (doWartet > 8 * TAKT) viewText("Hier fehlt noch einer!", o.x, o.y - 20, 26, WHITE, 1);
        } else tastenRing(o, haelt ? 1 : 0, viewArt[i] == 2, w.kette.zu ? "festhalten!" : haelt ? "Die Reihe ist offen!" : "halten!", w.takt, haelt, 0);
    }
}
static const char* doPose(const Welt& w, int i) { return w.kette.haelt[size_t(i)] ? "Spellcast_Raise" : nullptr; }
static bool doEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    switch (e.art) {
        case EA::DonnerTick: doSchlag = w.takt, doZahl = int(e.wert); return true;
        case EA::BlitzSchlag: {
            if (!imBlick(o, 26)) return true;
            auto& b = *std::min_element(doBlitze.begin(), doBlitze.end(), [](auto& x, auto& y) { return x.seit < y.seit; });
            b = {o, e.wert, w.takt};
            plus(FA::Ring, o, .1f, e.wert * 1.9f, 20, DOHELL), ringsum(FA::Funke, o, .2f, 12, .3f, 26, DOGELB, .1f, .1f), ringsum(FA::Staub, o, .1f, 6, .6f, 24, {214, 206, 244, 255}, .06f, .03f);
            wackel = std::max(wackel, .14f);
            return true;
        }
        case EA::KbKnistert: ringsum(FA::Funke, o, .9f, 5, .2f, 16, DOHELL, .05f, .05f); if (e.nach.z > 0) sagtEinmal("Er springt weiter! Auseinander!", o, DOROT); return true;
        case EA::KbFliegt: ringsum(FA::Stern, o, .9f, 6, .35f, 22, DOGELB, .08f, .06f), sagtEinmal("Zur Stimmgabel damit!", o, DOGELB); return true;
        case EA::KbEntlaedt:
            for (size_t k = 0; k < w.plan.ableiter.size() && k < doKling.size(); k++)
                if (laenge(w.plan.ableiter[k] - o) < .5f) doKling[k] = 60;
            for (int n = 0; n < 3; n++) plus(FA::Kette, o, .3f, .2f, 12, DOHELL, {o.x + (zf() - .5f), 2.7f, o.z + (zf() - .5f)}, zf() * 99);
            plus(FA::Ring, o, .2f, 3.6f, 26, DOGELB), ringsum(FA::Stern, o, 1.4f, 10, .45f, 32, DOGELB, .09f, .1f), sagtEinmal("Diiing!", o, DOGELB), wackel = std::max(wackel, .1f);
            return true;
        case EA::KbLaedt: plus(FA::Ring, o, .3f, 1.8f, 22, DOROT), sagtEinmal("Er lädt sich wieder auf!", o, DOROT); return true;
        case EA::KetteReisst:
            if (e.wert > 0) ringsum(FA::Funke, o, 1.6f, 14, .3f, 24, DOROT, .1f, .04f), sagtEinmal("Autsch! Da war eine Lücke!", o, DOROT), wackel = std::max(wackel, .1f);
            return true;
        case EA::KetteGut: {
            doZacke({e.nach.x, 2.6f, e.nach.z}, {o.x, 2.4f, o.z}, .5f, w.takt, DOHELL);
            for (int n = 0; n < 4; n++) plus(FA::Kette, e.nach, 2.4f, .34f, 16, DOGELB, {o.x, 2.4f, o.z}, zf() * 99);
            plus(FA::Ring, o, .3f, 4, 28, DOGELB), ringsum(FA::Stern, o, 2, 14, .5f, 40, DOGELB, .11f, .1f), wackel = std::max(wackel, .12f);
            if (e.wert < KE_LAMPEN) melden(e.wert < 2 ? "Die erste Note leuchtet! Die Wolke zieht um" : "Noch eine! Die Wolke zieht wieder um", DOGELB, 130);
            return true;
        }
        case EA::ZweiOffen:
            if (e.nach.x < 9.5f) return false;
            melden("Geschafft! Die Tastenbrücke ist da!", DOGELB, 150), ringsum(FA::Stern, o, 1, 14, .5f, 44, DOGELB, .12f, .1f);
            return true;
        default: return false;
    }
}
static bool doDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "rumms") {
        const bool gibt = tut == "dirigiert" || tut == "jubelt" || tut == "ruft", traurig = tut == "sucht" || tut == "traurig";
        const float y = .35f + .08f * sinf(zeit * 2), schwung = gibt ? sinf(zeit * 6) : .15f * sinf(zeit * 2);
        const V2 q{cosf(dreh), -sinf(dreh)};
        auto& l = stelle(T_DO_RUMMS, p, y, dreh + (traurig ? .4f * sinf(zeit * 1.6f) : 0), 1.15f);
        l.form[3] = .05f * schwung, l.form[1] = 1 + .03f * sinf(zeit * (gibt ? 12 : 3));
        for (float s : {-1.f, 1.f}) {
            auto& a = stelle(T_DO_ARM, p + q * (s * 1.02f), y + .7f, dreh, 1.1f);
            a.form[0] = s, a.form[3] = -s * (.7f + (gibt ? .5f * schwung * s : traurig ? .7f : .1f * schwung));
        }
        return true;
    }
    if (wer == "paukenwolke") {
        doWolke(zeit * 60, p, tut == "schlaeft" ? .3f : .5f + .1f * sinf(zeit * 3), .95f, tut == "blitzt" ? 1.f : .3f, tut == "schlaeft", dreh);
        return true;
    }
    if (wer == "stimmgabel") return stelle(T_DO_GABEL, p, 0, dreh, 1.1f), true;
    return false;
}
