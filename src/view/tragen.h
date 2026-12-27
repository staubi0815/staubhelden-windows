// Aufheben und werfen: was über dem Kopf ist, was fliegt, wo es landet. Wird nur von view.cpp eingebunden.
static std::array<int, 4> hebZahl{}, wurfZahl{};  // so oft schon getan: Danach braucht es kein Tastenbild mehr
static int lastModell(const Welt& w, const Ding& d) {
    (void)w;
    if (d.nr == int(BR::Sandball)) return T_OA_BALL;
    if (d.nr == int(BR::Melone)) return T_ST_MELONE;
    if (d.nr >= int(BR::Knallfass)) return T_JU_KNALL;
    return T_KRUG + d.nr + (d.pos.x > bPlan.schneeAb ? 4 : 0);
}
static void lastBild(const Welt& w) {
    static const float GROSS[8] = {1.12f, 1.05f, 1.08f, 1, 1.2f, 1.1f, FASS_GROSS, FASS_GROSS};
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.last < 0) continue;
        const auto& d = w.dinge[size_t(p.last)];
        const float u = std::min(1.f, p.lastT / 5.f), auf = u * u * (3 - 2 * u);  // schwingt vom Boden über den Kopf
        const float kopf = (p.held == Held::Magier ? 2.35f : 1.85f) * p.gross;
        const V2 o = d.pos * (1 - auf) + (p.pos + p.blick * .12f) * auf;
        auto& l = stelle(lastModell(w, d), o, p.y + kopf * auf + .5f * sinf(PI * u) + (p.laeuft ? .07f * fabsf(sinf(w.takt * .22f)) : 0),
                         atan2f(p.blick.x, p.blick.z), GROSS[d.nr]);
        l.form[3] = p.laeuft ? .07f * sinf(w.takt * .22f) : 0;
        fassFarbe(w, p.last, l);
    }
    for (auto& f : w.lf) {
        if (!f.lebt) continue;
        const auto& d = w.dinge[size_t(f.ding)];
        fassFarbe(w, f.ding, stelle(lastModell(w, d), f.wo(), f.hoehe(), atan2f(f.nach.x - f.von.x, f.nach.z - f.von.z), GROSS[d.nr], f.t * .26f));
        if (f.t % 2 == 0) plus(FA::Staub, f.wo(), f.hoehe() + .3f, .35f, 14, {240, 226, 200, 255}, {0, .01f, 0});
    }
}
// ---------- Zielring ----------
// Ein Ring in der Farbe des Spielers, seine Form und Zahl daran, dazu Punkte im Bogen. Er pulsiert nie (docs/FARBEN.md). Hell gefüllt: Dort steht etwas
// Treffbares. Grau: Das Ziel ist zu weit weg. Zielen mehrere auf denselben Fleck, liegen ihre Ringe ineinander
struct WurfRing {
    bool da = false, grau = false, trifft = false;
    V2 o;
    float r = 0;
    bool bogen = false;
};
static WurfRing wurfRing(const Welt& w, int i) {
    const auto& p = w.sp[i];
    WurfRing q;
    if (!p.aktiv || p.computer || p.z == SZ::Blase || w.wahlZeit) return q;
    const bool finn = p.z == SZ::Wurf && !p.voll, hand = p.last >= 0 || w.klTraegt(i) >= 0;
    q.bogen = finn || w.ringAn(i);
    q.da = q.bogen || (hand && p.lastT >= 8 && p.anvisiert >= 0);
    if (!q.da) return q;
    q.o = finn ? p.ziel : w.lastZiel(i);
    q.r = finn ? w.wurfRadius(i) : p.itemZielt ? w.w.k.item_wolke : w.klTraegt(i) >= 0 ? 1.f : w.w.k.last_radius;
    q.trifft = w.trifftDort(q.o, q.r);
    q.grau = p.anvisiert >= 0 && !q.trifft && laenge(w.zielOrt(i) - q.o) > .4f;
    for (int k = 0; k < i; k++)
        if (const auto v = wurfRing(w, k); v.da && laenge(v.o - q.o) < .5f) q.r -= .2f;
    return q;
}
static void wurfBoden(const Welt& w) {
    for (int i = 0; i < 4; i++) {
        const auto q = wurfRing(w, i);
        if (!q.da) continue;
        const Color c = q.grau ? Color{168, 168, 182, 255} : SPF[i];
        const float y = .062f + float(i) * .003f;
        kreis(q.o, y, q.r + .07f, {40, 30, 62, 210}, .3f, 0);
        kreis(q.o, y + .001f, q.r, c, .16f, q.grau ? .08f : q.trifft ? .45f : .14f);
        kreis(q.o, y + .002f, q.trifft ? .3f : .16f, q.trifft ? WHITE : c, .07f, 1);
        if (q.trifft) kreis(q.o, y + .002f, q.r - .2f, WHITE, .06f, 0);  // sitzt
    }
}
static void wurfBogen(const Welt& w) {  // Punkte in der Luft, genau auf der Flugbahn
    for (int i = 0; i < 4; i++) {
        const auto q = wurfRing(w, i);
        const auto& p = w.sp[i];
        if (!q.bogen) continue;
        const Color c = q.grau ? Color{168, 168, 182, 255} : SPF[i];
        Last f;
        f.von = p.pos, f.nach = q.o, f.dauer = 1000;
        const int n = std::max(4, int(laenge(q.o - p.pos) * 2));
        for (int k = 1; k < n; k++) {
            const float u = (float(k) + fmodf(float(w.takt) * .05f, 1.f)) / float(n);
            f.t = int(1000 * u);
            const Vector3 o = p.z == SZ::Wurf || p.itemZielt ? bogen(f.von, f.nach, u, false) : Vector3{f.wo().x, f.hoehe(), f.wo().z};
            steht(o, .42f, 0, zuv(6), {40, 30, 62, 255});
            steht(o, .34f, 0, zuv(6), c), steht(o, .16f, 0, zuv(6), WHITE);
        }
    }
}
static void ringZahl(const Welt& w) {  // Form und Zahl des Spielers unten am Ring, damit Farbe allein nie entscheidet
    for (int i = 0; i < 4; i++) {
        const auto q = wurfRing(w, i);
        if (!q.bogen) continue;
        const float a = float(i - 1.5f) * .5f;
        Vector2 m = bildOrt({q.o.x + sinf(a) * q.r, .05f, q.o.z + cosf(a) * q.r}, kam);
        if (m.y > 612) m = bildOrt({q.o.x + sinf(a) * q.r, .05f, q.o.z - cosf(a) * q.r}, kam);  // unten stehen die Herzen, dann oben am Ring
        spielerForm(i, m.x, m.y, 12);
    }
}
static void lastBoden(const Welt& w) {
    for (auto& f : w.lf)
        if (f.lebt) kreis(f.nach, .05f, w.w.k.last_radius * (.4f + .6f * f.f()), mitA(SPF[f.wer], .85f), .1f, .1f);
}
// ---------- Gelb: was gerade gebraucht wird ----------
// Höchstens drei Dinge zugleich: erst das zum Aufheben, und hat es jemand in der Hand, das Ziel dazu
struct Nutzen {
    V2 o;
    float r = 1, hoch = 1;
    int ding = -1;
};
static std::vector<Nutzen> nutzenOrte(const Welt& w) {
    std::vector<Nutzen> v;
    if (w.wahlZeit || w.wellenPause > 0 || w.kampf < 0) return v;
    bool traegt = false, loewe = false;
    for (int i = 0; i < 4; i++) traegt |= w.sp[i].aktiv && w.sp[i].z != SZ::Blase && w.sp[i].last >= 0;
    const auto holen = [&](auto passt) {
        for (size_t k = 0; k < w.dinge.size(); k++) {
            const auto& d = w.dinge[k];
            if (d.art == DA::Bruch && !d.fertig && d.nr != int(BR::Strauch) && w.plan.kampf[size_t(w.kampf)].f.drin(d.pos, .4f) && passt(d)) v.push_back({d.pos, .75f, 1.1f, int(k)});
        }
        const auto nah = [&](const Nutzen& q) {
            float l = 99;
            for (auto& p : w.sp)
                if (p.aktiv && !p.computer) l = std::min(l, laenge(p.pos - q.o));
            return l;
        };
        std::sort(v.begin(), v.end(), [&](auto& a, auto& b) { return nah(a) < nah(b); });
    };
    if (w.boss.art == BA::Ruediger && bossDa(w)) {  // Er schaut zu oder reißt das Maul auf: Melone holen, Melone hinein
        const auto& g = w.ge[size_t(w.boss.teil[0])];
        if (traegt && w.ruOffen()) v.push_back({g.pos, 1.2f + g.dick, 2.4f, -1});
        else if (!traegt && w.boss.z == BZ::Angriff && w.boss.angriff == 5) holen([](auto& d) { return d.nr == int(BR::Melone); });
    } else if (w.boss.art == BA::Klunkerkoenig && bossDa(w)) {
        bool hand = false;
        for (auto& t : w.meister.torte) hand |= t.z == 3;
        const auto& g = w.ge[size_t(w.boss.teil[0])];
        if (w.meister.panzer && hand) v.push_back({g.pos, 1.1f + g.dick, 2.6f, -1});
        else if (w.meister.panzer)
            for (auto& t : w.meister.torte)
                if (t.z == 2) v.push_back({t.o, .95f, 1.2f, -1});
    } else {
        for (auto& g : w.ge)
            if (g.lebt && loeweSitzt(g)) {
                loewe = true;
                if (traegt && v.size() < 3) v.push_back({g.pos, 2.5f, 1.4f, -1});  // rund um den Trichter, sonst liegt es unter dem Sand
            }
        if (loewe && !traegt) holen([](auto&) { return true; });
    }
    if (v.size() > 3) v.resize(3);
    return v;
}
static std::vector<Nutzen> nutzen;  // einmal je Takt
static SigTon nutzenTon(const Welt& w, int ding) {
    for (auto& q : nutzen)
        if (q.ding == ding && ding >= 0) return sigNutzenTon(float(w.takt));
    return {};
}
static void nutzenTakt(const Welt& w) {
    nutzen = nutzenOrte(w);
    for (auto& q : nutzen) sigNutzenFunken(q.o, q.r, q.hoch, int(w.takt));
}
static void nutzenBoden(const Welt& w) {
    for (auto& q : nutzen) sigNutzenBoden(q.o, q.r, float(w.takt));
}
static void lastZeichen(const Welt& w) {
    if (w.wahlZeit || (w.spiel.art != SA::Keins && w.kampf >= 0)) return;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[i];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z != SZ::Frei) continue;
        auto ring = [&](V2 o, float hoch, const char* text, int welche) {
            const Vector2 m = bildOrt({o.x, hoch, o.z}, kam);
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 26, 190.f, 560.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, welche);
        };
        if (p.last >= 0) {
            if (wurfZahl[i] < 3 && p.lastT > 12) ring(p.pos, 3.7f, p.zielt > 0 ? "loslassen!" : "halten: zielen", 1);
        } else if (hebZahl[i] < 3 && w.rettbar(i) < 0 && w.dingBei(i) < 0)
            if (const int k = w.lastBei(i); k >= 0) ring(w.dinge[size_t(k)].pos, 1.7f, "aufheben", 0);
    }
}
static bool lastEreignis(const Welt& w, const Ereignis& e) {
    const int i = std::clamp(int(e.wert), 0, 3);
    if (e.art == EA::Gehoben || e.art == EA::Abgestellt) {
        hebZahl[i] += e.art == EA::Gehoben;
        plus(FA::Ring, e.pos, .07f, 1.1f, 12, SPF[i]);
        ringsum(FA::Staub, e.pos, .12f, 6, .45f, 18, {240, 226, 200, 255}, .04f, .015f);
        return true;
    }
    if (e.art == EA::Geworfen) {
        wurfZahl[i]++;
        plus(FA::Ring, e.pos, .3f, 1.2f, 10, WHITE);
        return true;
    }
    if (e.art != EA::LastKracht) return false;
    wackel = std::max(wackel, int(e.nach.x) == int(BR::Fass) ? .5f : .3f);
    plus(FA::Ring, e.pos, .07f, w.w.k.last_radius * 1.2f, 16, {255, 226, 150, 255});
    plus(FA::Funke, e.pos, .5f, w.w.k.last_radius * 2, 9, WHITE);
    return true;
}
