// Burgtor, Anklopfer, Baumriese und Wanderwurzeln. Wird nur von view.cpp eingebunden.
static void viereck(V2 a, V2 b, V2 c, V2 d, float y, Color f);
// ---------- Bewegliche Figur aus festen Teilen ----------
struct Rumpf {  // Teile sitzen am Körper und kippen mit ihm
    V2 p;
    float y = 0, dreh = 0, s = 1, kipp = 0, roll = 0;
    Color ton = WHITE;
    float ts = 0;
    Vector3 punkt(float x, float h, float z) const {
        float c = cosf(roll), q = sinf(roll), x1 = c * x - q * h, y1 = q * x + c * h;
        c = cosf(kipp), q = sinf(kipp);
        float y2 = c * y1 - q * z, z2 = q * y1 + c * z;
        c = cosf(dreh), q = sinf(dreh);
        return {p.x + (c * x1 + q * z2) * s, y + y2 * s, p.z + (-q * x1 + c * z2) * s};
    }
    Lage& an(int was, float x, float h, float z, float dr = 0, float ki = 0, float ro = 0) const {
        auto o = punkt(x, h, z);
        auto& l = stelle(was, {o.x, o.z}, o.y, dreh + dr, s, kipp + ki, ton, ts);
        l.form[3] = roll + ro;
        return l;
    }
};
static void bossTon(const Welt& w, Rumpf& r) {  // Treffer blitzt weiß, kurz vor dem Schlag rot, Frost blau
    auto& b = w.boss;
    auto& g = w.ge[b.teil[0]];
    if (b.z == BZ::Befreit) {
        r.ts = b.t < 24 ? .9f * (1 - b.t / 24.f) : 0;
        return;
    }
    if (g.blitz > 0)
        r.ts = .24f * g.blitz / 8;
    else if (b.z == BZ::Angriff && b.t < b.ansage && b.ansage - b.t < 14 &&
             !(b.art == BA::Anklopfer && b.schritt % 2 == 0 && !b.angriff))
        r.ton = {255, 90, 70, 255}, r.ts = .28f;
    else if (g.frost > 0)
        r.ton = {130, 200, 255, 255}, r.ts = .3f;
    else if (w.hatZiel() && (w.panzerDa() || b.z == BZ::Wanken)) {
        const SigTon s = w.panzerDa() ? sigPanzerTon(zielPrallt) : sigOffenTon(float(w.takt));
        r.ton = s.c, r.ts = s.s;
    }
}
static float riesenSeite = 1;  // dorthin ist der Baumriese umgefallen
static float riesenDreh = 0;  // wohin Anklopfer und Baumriese schauen, weich nachgeführt
// ---------- Burgtor ----------
static float torAuf = 1, torRuck = 0, torZeigt = 1;  // 1 = offen. Ruck: gerade getroffen
static bool torNeu() {
    bool b = torBrach;
    torBrach = false;
    return b;
}
static const Kampfplatz* torPlatz(const std::vector<Kampfplatz>& k) {
    for (auto& q : k)
        if (q.mitTor) return &q;
    return nullptr;
}
static void torBild(V2 o, float auf, float ruck, float voll, int takt) {
    const float D = 1.22f, S = 1.12f;  // steht etwas schräg, damit man es von vorn sieht
    V2 quer{cosf(D), -sinf(D)}, vor{sinf(D), cosf(D)};
    o = o + V2{-1.3f, 0} - vor * (.14f * ruck * fabsf(sinf(takt * .8f)));
    stelle(T_BURGTOR, o, 0, D, S);
    const int f = voll < .5f ? T_TORFLUEGEL_KAPUTT : T_TORFLUEGEL;
    const float a = 1.75f * auf + .1f * ruck * sinf(takt * .9f);
    stelle(f, o - quer * (1.95f * S), 0, D + a, S);
    stelle(f, o + quer * (1.95f * S), 0, D + PI - a, S);
}
static bool torNah(const Welt& w) {  // die Helden sind so nah, dass das Tor mit ins Bild passt
    if (!w.amTor()) return false;
    float links = 1e9f;
    for (auto& p : w.sp)
        if (p.aktiv) links = std::min(links, p.pos.x);
    return links - w.plan.kampf[w.kampf].tor.x < 14;
}
static void torTaktBild(const Welt& w) {
    auto* k = torPlatz(w.plan.kampf);
    if (!w.level || !k) {
        torAuf = 1, torRuck = 0;
        return;
    }
    const bool auf = w.boss.art == BA::Anklopfer && w.boss.offen;  // am Seil gezogen
    bool zu = w.amTor() && !auf && !(w.boss.art != BA::Keiner && w.boss.z == BZ::Befreit);
    torAuf += std::clamp((zu ? 0.f : 1.f) - torAuf, -.03f, auf ? .09f : .03f);
    torRuck *= .9f;
    torZeigt += (float(w.torHalt) / std::max(1, w.torVoll) - torZeigt) * .05f;
}
static void torLage(const Welt& w) {
    auto* k = torPlatz(w.plan.kampf);
    if (k && imBlick(k->tor, 40))
        torBild(k->tor, torAuf, torRuck, w.amTor() ? float(w.torHalt) / std::max(1, w.torVoll) : 1, w.takt);
}
static void torLeiste(const Welt& w) {
    if (!w.amTor() || (w.boss.art != BA::Keiner && w.boss.z == BZ::Befreit)) return;
    const float X = 74, Y = 22, B = 210, H = 22, v = std::clamp(float(w.torHalt) / std::max(1, w.torVoll), 0.f, 1.f);
    const float ruck = torRuck * 5 * sinf(w.takt * 1.1f);
    const bool wenig = v < .35f;
    DrawRectangleRounded({X - 46 + ruck, Y - 12, B + 66, 60}, .5f, 8, {40, 30, 62, 175});
    DrawTexturePro(tWelt, wfeld(18), {X - 44 + ruck, Y - 6, 46, 46}, {}, 0, WHITE);
    viewText("Das Tor", X + 6 + ruck, Y - 10, 24, wenig ? Color{255, 150, 130, 255} : WHITE);
    DrawRectangleRounded({X + 4 + ruck, Y + 16, B, H}, 1, 10, {92, 76, 122, 255});
    auto balken = [&](float f, Color c) {
        if (f > .02f) DrawRectangleRounded({X + 4 + ruck, Y + 16, std::max(H, B * f), H}, 1, 10, c);
    };
    balken(torZeigt, {255, 240, 214, 255});
    balken(v, wenig ? Color{236, 84, 80, 255} : v < .7f ? Color{250, 176, 70, 255} : Color{126, 206, 110, 255});
}
static void torZeichen(const Welt& w) {
    if (!w.amTor() || w.wahlZeit || w.gewonnen || w.wellenPause > 0) return;
    if (w.boss.art != BA::Keiner && w.boss.z == BZ::Befreit) return;
    const V2 t = w.plan.kampf[w.kampf].tor;
    bool klopft = false, nah = false;
    for (int i = 0; i < 4; i++)
        if (const int k = w.sp[i].aktiv ? w.dingBei(i) : -1; k >= 0) nah |= w.dinge[k].art == DA::Burgtor;
    for (auto& g : w.ge)  // wer gerade aufs Tor einschlägt, bekommt ein Ausrufezeichen
        if (g.lebt && (g.dieb == 3 ? g.pos.x < t.x + 3.2f : g.art == Art::Wagen && g.frist > 0)) {
            klopft = true;
            if (nah) continue;  // die Taste zum Flicken bleibt frei
            Vector2 m = bildOrt(
                {g.pos.x, g.art == Art::Wagen ? 2.6f + 1.4f * g.zahl * (g.dick > 0) : 2.5f, g.pos.z}, kam);
            m.y = std::max(m.y, 90.f);
            if (m.x < 30) continue;
            float r = 14 + 1.5f * sinf(w.takt * .3f);
            DrawCircleV(m, r + 2, WHITE), DrawCircleV(m, r, {235, 60, 60, 255});
            viewText("!", m.x, m.y - 15, 30, WHITE, 1);
        }
    if (nah || (w.torHalt >= w.torVoll && !klopft)) return;
    const bool heil = w.torPause <= 0 && w.torHalt < w.torVoll * 3 / 4;
    if (klopft || heil)
        marke(t + V2{.6f, 0}, 3.2f, 18, klopft ? Color{255, 96, 96, 240} : Color{255, 214, 84, 235}, w.takt * .16f);
}
// ---------- Der große Anklopfer ----------
struct Klopfer {
    float dreh = 0, y = 0, kipp = 0, roll = 0, hoch = 1, schritt = 0, gang = 0, scharrt = 0;
    float armL = -.25f, armR = -.25f, spreiz = .25f;               // Arme: 0 hängen, -1.6 nach vorn, -2.9 nach oben
    bool stamm = false, frei = false, eimer = false, heu = false;  // eimer: hält ihn unter dem Arm
    float stammHoch = 0;
};
static const float AK_GROSS = 1.42f;
static void klopferBild(Rumpf r, const Klopfer& h) {
    r.dreh = h.dreh, r.y = h.y + .1f, r.kipp = h.kipp, r.roll = h.roll;
    if (r.s == 1) r.s = AK_GROSS;
    for (int s : {-1, 1}) {
        float t = h.schritt + (s > 0 ? PI : 0), hub = std::max(0.f, sinf(t)) * .22f * h.gang,
              vor = cosf(t) * .3f * h.gang;
        if (h.scharrt > 0 && s > 0)
            hub = .1f * h.scharrt * std::max(0.f, sinf(h.schritt * 2)), vor = -.35f * h.scharrt * cosf(h.schritt * 2);
        r.an(T_AK_FUSS, s * .44f, hub - .08f, .08f + vor, s * .22f);
    }
    auto& l = r.an(h.frei ? T_AK_FREI : T_AK_KOERPER, 0, 0, 0);
    l.form[1] = h.hoch;
    for (int s : {-1, 1}) r.an(T_AK_ARM, s * .9f, 1.42f * h.hoch, .06f, 0, s < 0 ? h.armL : h.armR, s * h.spreiz);
    if (h.heu) r.an(T_HEU, 0, 2.5f * h.hoch, 0, .4f);
    if (h.stamm) r.an(T_AK_STAMM, 0, 1.05f + h.stammHoch, 1.12f);
    if (h.eimer) r.an(T_AK_EIMER, 1.02f, .62f, .5f, .3f, 0, -.5f);
}
static float akSchritt = 0, akGang = 0;
static void klopferLage(const Welt& w) {
    auto& b = w.boss;
    if (b.luft && b.t < 150) return;  // steckt hinter dem Tor im Heu
    const float t = b.t, T = w.takt;
    Rumpf r;
    r.p = bossOrt(w);
    bossTon(w, r);
    Klopfer h;
    h.dreh = riesenDreh, h.schritt = akSchritt, h.gang = akGang;
    h.stamm = b.phase == 1, h.heu = b.heu && b.z != BZ::Befreit, h.hoch = 1 + .015f * sinf(T * .08f);
    if (h.stamm) h.armL = h.armR = -1.25f, h.spreiz = -.05f;
    h.roll = .1f * akGang * sinf(akSchritt), h.y = .06f * akGang * fabsf(cosf(akSchritt));
    const float v = std::min(1.f, t / std::max(1, b.ansage));
    if (b.z == BZ::Auftritt) {  // plumpst vom Himmel und klopft sich auf den Eimer
        if (t < 30)
            h.y = 9 * (1 - t / 30) * (1 - t / 30), h.armL = h.armR = -2.6f;
        else if (t < 56)
            h.hoch = 1 - .28f * expf(-(t - 30) * .14f) * cosf((t - 30) * .4f);
        else {
            float k = sinf((t - 56) * .42f);
            h.armL = -2.5f + .5f * k, h.armR = -2.5f - .5f * k, h.spreiz = -.35f, h.roll = .05f * k;
        }
    } else if (b.luft)  // tappt benommen aus dem Tor
        h.roll = .14f * sinf(T * .2f), h.armL = h.armR = -.3f, h.stamm = false;
    else if (b.z == BZ::Angriff && b.angriff == 0 && b.schritt % 2) {
        if (t <= b.ansage)  // scharrt mit dem Fuß und duckt sich
            h.scharrt = 1, h.schritt = t * .22f, h.kipp = .16f * v, h.armL = h.armR = h.stamm ? -1.25f : .5f * v,
            h.gang = 0;
        else  // rennt, den Eimer voraus
            h.kipp = .34f, h.armL = h.stamm ? -1.4f : .7f, h.armR = h.armL, h.roll = .06f * sinf(akSchritt);
    } else if (b.z == BZ::Angriff && b.angriff == 1) {  // reißt alles hoch und stampft auf
        float nach = t - b.ansage;
        if (nach < 0)
            h.armL = h.armR = (h.stamm ? -1.25f : -.25f) - 1.7f * v, h.hoch = 1 + .1f * v, h.kipp = -.14f * v,
            h.stammHoch = 1.3f * v, h.y = std::max(0.f, v - .8f) * 3.5f;
        else
            h.armL = h.armR = -.9f, h.hoch = 1 - .3f * expf(-nach * .2f), h.kipp = .2f * expf(-nach * .1f);
    } else if (b.z == BZ::Angriff && b.angriff == 2) {  // Rundschwung: links, rechts, ganz herum. Zeiten wie in tor.cpp
        const int wie[3] = {b.ansage, std::max(b.ansage * 7 / 10, 30), std::max(b.ansage * 5 / 4, 44)};
        const float je = wie[std::clamp(b.schritt, 0, 2)], u = std::min(1.f, t / je),
                    s = std::clamp((t - je + 5) / 12, 0.f, 1.f), zug = s * s * (3 - 2 * s);
        h.gang = 0;
        if (b.schritt < 2) {  // dreht sich weit auf und wischt nach vorn herum
            const float seite = b.schritt ? 1 : -1;
            h.dreh += seite * (-.9f * std::min(1.f, u * 1.6f) + 1.9f * zug), h.kipp = .16f * zug;
            h.armL = h.armR = -1.45f, h.spreiz = h.stamm ? -.05f : .1f, h.roll = -seite * .12f * u * (1 - zug);
        } else {  // geht in die Knie, dann einmal ganz herum
            h.hoch = 1 - .2f * u * (1 - zug), h.dreh += -.7f * u + (2 * PI + .7f) * zug;
            h.armL = h.armR = -1.5f, h.spreiz = h.stamm ? -.05f : .9f * u, h.y = .5f * sinf(PI * zug);
        }
    } else if (b.z == BZ::Luecke)  // reibt sich den Eimer
        h.roll = .07f * sinf(T * .16f), h.armR = h.stamm ? h.armR : -2.4f + .25f * sinf(T * .3f),
        h.spreiz = h.stamm ? h.spreiz : -.2f;
    else if (b.z == BZ::Wanken) {  // liegt wie ein Käfer auf dem Rücken und zappelt
        float rein = std::min(1.f, t / 16), raus = w.zielFest() ? 1 : std::min(1.f, (b.dauer - t) / 18),
              f = std::max(0.f, std::min(rein, raus));
        const bool bauch = w.zielFest() && b.phase == 1;  // über das Seil gestolpert
        h.kipp = (bauch ? 1.4f : -1.36f) * f, h.y = .78f * AK_GROSS * f + 1.2f * f * (1 - f), h.roll = .16f * f * sinf(T * .11f);
        h.gang = .9f * f, h.schritt = T * .3f;
        h.armL = -1.2f + .6f * sinf(T * .29f), h.armR = -1.2f - .6f * sinf(T * .29f), h.spreiz = .7f;
        h.stamm = false;
        if (bauch) h.armL = -2.7f + .4f * sinf(T * .29f), h.armR = -2.7f - .4f * sinf(T * .29f), h.spreiz = .5f;
    } else if (b.z == BZ::Rappelt) {  // zappelt, dann springt er auf
        const float f = 1 - std::clamp((t - 22) / 16, 0.f, 1.f);
        h.kipp = (b.panzer.neu || b.phase == 0 ? -1.36f : 1.4f) * f, h.y = .78f * AK_GROSS * f + 5 * f * (1 - f), h.roll = .22f * f * sinf(T * .6f);
        h.gang = f, h.schritt = T * .7f, h.armL = -1.2f + .8f * f * sinf(T * .6f), h.armR = -1.2f - .8f * f * sinf(T * .6f), h.spreiz = .7f * f, h.stamm = b.phase == 1 && !b.panzer.neu && f < .3f;
    } else if (b.z == BZ::Wandel) {  // ärgert sich, dann holt er den Baumstamm
        h.stamm = t > 84;
        if (t < 70)
            h.roll = .12f * sinf(t * .8f), h.armL = -1.6f + sinf(t * .8f), h.armR = -1.6f - sinf(t * .8f),
            h.y = .25f * fabsf(sinf(t * .4f));
        else if (t < 100)
            h.kipp = .5f * sinf((t - 70) / 30 * PI), h.armL = h.armR = -.9f,
            h.stammHoch = -.8f * (1 - std::clamp((t - 84) / 16, 0.f, 1.f));
        else
            h.armL = h.armR = -1.4f,
            h.stammHoch = .9f * fabsf(sinf((t - 100) * .16f)) * std::max(0.f, 1 - (t - 100) / 60);
    } else if (b.z == BZ::Befreit) {
        h.frei = true, h.stamm = false;
        h.eimer = t > 40;
        h.armL = -2.7f + .3f * sinf(T * .3f), h.armR = h.eimer ? -.5f : -2.7f, h.y = .3f * fabsf(sinf(T * .12f));
        h.roll = .06f * sinf(T * .12f), h.spreiz = .15f;
        if (!h.eimer)  // der Eimer fliegt hoch und landet unter dem Arm
            stelle(T_AK_EIMER, r.p, 1.62f * AK_GROSS + 6 * (t / 40) * (1 - t / 40) * 2, t * .2f, AK_GROSS, t * .15f);
    }
    if (b.z != BZ::Befreit && r.ts > 0 && w.ge[b.teil[0]].blitz > 0)
        h.hoch *= 1 + .02f * sinf(w.ge[b.teil[0]].blitz * .39f);
    klopferBild(r, h);
}
// ---------- Der alte Baumriese ----------
struct Riese {
    int koerper = T_BR_WACH, krone = T_BR_KRONE;
    float y = 0, kipp = 0, roll = 0, hoch = 1, gross = 1, kroneRoll = 0;
    float dreh[2] = {-.55f, .55f}, heb[2] = {.62f, .62f}, lang[2] = {.62f, .62f};  // heb: 1.2 zum Boden, -1.2 nach oben
    bool stumpf[2] = {false, false};  // dieser Ast ist abgehauen
    SigTon farbe[2];                  // der steckt fest und lässt sich abhauen
};
static void rieseBild(Rumpf r, const Riese& h) {
    r.y = h.y, r.kipp = h.kipp, r.roll = h.roll;
    r.an(h.koerper, 0, 0, 0).form[1] = h.hoch;
    auto& k = r.an(h.krone, 0, 3.72f * h.hoch, 0, 0, h.kipp * .6f, h.kroneRoll);
    k.form[0] = k.form[1] = k.form[2] = h.gross;
    for (int i = 0; i < 2; i++) {
        auto o = r.punkt(i ? 1.15f : -1.15f, 2.5f * h.hoch, .35f);
        auto& l = stelle(h.stumpf[i] ? T_BR_STUMPF : T_BR_ARM, {o.x, o.z}, o.y, r.dreh + (h.stumpf[i] ? (i ? .7f : -.7f) : h.dreh[i]), r.s, h.stumpf[i] ? -.1f + h.kipp : h.heb[i], r.ton, r.ts);
        if (!h.stumpf[i]) l.form[2] = h.lang[i];
        l.form[3] = h.stumpf[i] ? h.roll : 0;
        sigAn(l, h.farbe[i]);
    }
}
static void greifen(const Rumpf& r, Riese& h, int arm, V2 ziel, float hoehe) {  // Hand genau auf den Punkt
    auto o = r.punkt(arm ? 1.15f : -1.15f, 2.5f, .35f);
    float dx = ziel.x - o.x, dz = ziel.z - o.z, flach = sqrtf(dx * dx + dz * dz), tief = o.y - hoehe;
    h.dreh[arm] = atan2f(dx, dz) - r.dreh, h.heb[arm] = atan2f(tief, flach);
    h.lang[arm] = sqrtf(flach * flach + tief * tief) / (4 * r.s);
}
static void rieseLage(const Welt& w) {
    auto& b = w.boss;
    const float t = b.t, T = w.takt;
    Rumpf r;
    r.p = bossOrt(w), r.dreh = riesenDreh * .28f;
    bossTon(w, r);
    Riese h;
    h.koerper = b.phase ? T_BR_WILD : T_BR_WACH, h.krone = b.phase ? T_BR_KRONE_HERBST : T_BR_KRONE;
    h.hoch = 1 + .012f * sinf(T * .06f), h.kroneRoll = .025f * sinf(T * .045f);
    for (int i = 0; i < 2; i++) h.heb[i] += .06f * sinf(T * .06f + i);
    const float v = std::min(1.f, t / std::max(1, b.ansage)), nach = t - b.ansage;
    if (b.z != BZ::Befreit && b.z != BZ::Auftritt)
        for (int i = 0; i < 2; i++) h.stumpf[i] = b.panzer.ast[size_t(i)] <= 0;
    if (b.z == BZ::Auftritt) {  // blinzelt, gähnt und reckt sich
        h.koerper = t < 46 ? T_BR_SCHLAF : T_BR_WACH;
        float f = std::clamp((t - 40) / 30, 0.f, 1.f), z = std::clamp((110 - t) / 20, 0.f, 1.f);
        for (int i = 0; i < 2; i++) h.heb[i] = .62f - 1.7f * f * z;
        h.hoch = 1 + .07f * f * z, h.kroneRoll = t < 46 ? .08f * sinf(t * .8f) * t / 46 : .06f * sinf(t * .3f);
    } else if (b.z == BZ::Angriff && b.angriff == 0) {  // drückt beide Hände in die Erde
        for (int i = 0; i < 2; i++)
            h.dreh[i] = (i ? .32f : -.32f), h.heb[i] = .75f, h.lang[i] = .86f + .05f * sinf(T * .4f + i * 2);
        h.kipp = .1f, h.kroneRoll = .05f * sinf(T * .5f);
    } else if (b.z == BZ::Angriff && b.angriff == 1 && nach <= 0) {
        for (int a : {0, 1}) {
            if (!(b.panzer.schlaegt >> a & 1)) continue;
            V2 hand = a ? b.nach : b.von;
            greifen(r, h, a, hand, .3f);
            float unten = h.heb[a], hebt = v < .3f ? v / .3f : 1, f = std::clamp((t - (b.ansage - 7)) / 7, 0.f, 1.f);
            h.heb[a] = (.62f + (-1.25f - .62f) * hebt) * (1 - f * f) + unten * f * f;
            h.lang[a] = .62f + (h.lang[a] - .62f) * std::max(f, v);
        }
        h.kipp = -.07f * v * (nach < 0), h.koerper = T_BR_WILD;
    } else if (b.z == BZ::Angriff && b.angriff == 2) {  // breitet die Arme aus und schließt sie langsam
        for (int i = 0; i < 2; i++)
            h.dreh[i] = (i ? 1 : -1) * (1.25f - 1.05f * v), h.heb[i] = .2f + .2f * v, h.lang[i] = .9f;
        h.kipp = .08f * v;
    } else if (b.z == BZ::Angriff) {  // Waldkarussell: rührt mit beiden Armen in der Luft
        for (int i = 0; i < 2; i++)
            h.dreh[i] = (i ? .9f : -.9f) + .7f * sinf(T * .07f), h.heb[i] = -.75f + .15f * sinf(T * .14f + i * PI);
        h.kroneRoll = .1f * sinf(T * .07f), h.roll = .035f * sinf(T * .07f);
    } else if (b.z == BZ::Wanken || b.z == BZ::Rappelt) {  // K.O.: fällt schräg nach vorn auf die Seite, das Gesicht schaut zu den Helden
        if (b.teil[3] >= 0) riesenSeite = w.ge[size_t(b.teil[3])].pos.x < r.p.x ? -1.f : 1.f;
        const float f = b.z == BZ::Wanken ? std::min(1.f, t / 22) : 1 - std::clamp((t - 10) / 26, 0.f, 1.f), fall = f * f, nach2 = std::max(0.f, t - 22);
        h.koerper = b.z == BZ::Wanken || t < 12 ? T_BR_SCHLAF : T_BR_WILD;
        h.roll = -riesenSeite * (1.3f * fall - (b.z == BZ::Wanken && t > 22 ? .22f * expf(-nach2 * .1f) * fabsf(sinf(nach2 * .2f)) : 0));
        h.y = 1.2f * fall, h.kipp = -.6f * fall, r.dreh = r.dreh * (1 - fall) + riesenSeite * .4f * fall, r.p.z += 1.5f * fall;  // Krone nach hinten, Gesicht nach oben zur Kamera
        h.hoch = 1 + .02f * sinf(T * .1f), h.kroneRoll = .04f * sinf(T * .06f);
    } else if (b.z == BZ::Wandel) {  // schüttelt sich, die Krone wird bunt
        h.koerper = T_BR_WILD, h.krone = t < 90 ? T_BR_KRONE : T_BR_KRONE_HERBST;
        float f = t < 90 ? t / 90 : expf(-(t - 90) * .05f);
        h.roll = .06f * f * sinf(t * .9f), h.kroneRoll = .14f * f * sinf(t * .9f);
        h.gross = t < 90 ? 1 - .1f * f : 1 + .25f * f * cosf((t - 90) * .3f);
        for (int i = 0; i < 2; i++) h.heb[i] = -.9f * f + .4f * (1 - f);
    } else if (b.z == BZ::Zieht) {  // Tauziehen: lehnt sich zurück, schnauft, wird immer weiter nach vorn gezogen
        const bool stemmt = w.tau.z == TZ::Stemmt;
        h.koerper = stemmt || w.tau.z == TZ::Da ? T_BR_WILD : T_BR_SCHLAF;
        h.kipp = -.2f + .1f * w.tau.zeigt - .16f * tauStraff + .06f * tauSchnauf;
        h.hoch = 1 + .05f * tauSchnauf * sinf(T * .22f), h.roll = .02f * tauStraff * sinf(T * .8f);
        h.kroneRoll = .05f * tauStraff * sinf(T * .7f);
        const auto o = tauOrt(w, 0);
        for (int i = 0; i < 2; i++) greifen(r, h, i, o.p + V2{i ? .16f : -.16f, i * .3f}, o.y);
    } else if (b.z == BZ::Befreit) {
        h.koerper = T_BR_FREI, h.krone = T_BR_KRONE_FREI;
        h.gross = 1 + .35f * expf(-t * .07f) * cosf(t * .22f), h.kroneRoll = .05f * sinf(T * .05f);
        for (int i = 0; i < 2; i++)
            h.heb[i] = -.7f + .2f * sinf(T * .08f + i * PI), h.dreh[i] = i ? 1.f : -1.f, h.lang[i] = .75f;
    }
    if (b.z != BZ::Befreit)  // liegt eine Hand am Boden, bleibt sie dort
        for (int k : {1, 2})
            if (b.teil[k] >= 0 && w.ge[b.teil[k]].lebt) {
                const auto& hand = w.ge[size_t(b.teil[k])];
                greifen(r, h, k - 1, hand.pos + V2{.12f * sigWackel(T) + .1f * sinf(float(hand.blitz) * 1.9f), 0}, .3f);  // er zerrt und kommt nicht los
                h.farbe[k - 1] = hand.blitz > 6 ? SigTon{WHITE, .8f} : zielTon(w, hand.pos);
                h.koerper = T_BR_WILD;
            }
    if (w.panzerDa()) h.roll += .04f * zielPrallt * sinf(zielPrallt * 18) + .03f * sinf(float(zielSchaut) * .9f) * (zielSchaut > 16);
    rieseBild(r, h);
    if (b.z == BZ::Befreit && t > 50)  // Vögel kommen zu Besuch
        for (int i = 0; i < 3; i++) {
            float f = std::min(1.f, (t - 50 - i * 14) / 60);
            if (f <= 0) continue;
            V2 sitz = r.p + V2{(i - 1) * 1.7f, 1.25f};
            V2 von = sitz + V2{(i - 1) * 7.f + 4, -3};
            stelle(T_VOGEL, von + (sitz - von) * (f * (2 - f)),
                   5.4f + (i == 1 ? .5f : 0) + 2 * (1 - f) + .12f * fabsf(sinf(T * .1f + i)) +
                       (f < 1 ? .3f * sinf(T * .5f) : 0),
                   .5f * (i - 1), 1.5f);
        }
}
static void riesenTakt(const Welt& w) {
    torTaktBild(w);
    if (!bossDa(w) || (w.boss.art != BA::Anklopfer && w.boss.art != BA::Baumriese)) {
        riesenDreh = akSchritt = akGang = 0;
        return;
    }
    auto& b = w.boss;
    static V2 war;
    V2 p = bossOrt(w), r = b.z == BZ::Befreit ? V2{.3f, 1} : w.ge[b.teil[0]].blick;
    float will = atan2f(r.x, r.z);
    if (b.art == BA::Anklopfer) will = b.z == BZ::Auftritt ? -.5f : will;
    if (zielSchaut > 0) will = atan2f(zielSchautHin.x - p.x, std::max(.5f, zielSchautHin.z - p.z)) * 2;
    will = std::clamp(will, -1.15f, 1.15f);  // das Gesicht bleibt zu sehen
    riesenDreh += std::clamp(will - riesenDreh, -.08f, .08f);
    float weg = laenge(p - war);
    war = p;
    if (weg > 1) weg = 0;
    akGang += ((weg > .004f ? 1 : 0) - akGang) * .2f;
    akSchritt += std::min(.42f, weg * 5.2f);
}
// ---------- Wurzeln ----------
static void huegelBild(V2 p, float s, float zeit, float unruhe, Color ton = WHITE, float ts = 0) {
    auto& l = stelle(T_WURZELHUEGEL, p, -.04f, p.x + .3f * unruhe * sinf(zeit * 5), s, .09f * unruhe * sinf(zeit * 11),
                     ton, ts);
    l.form[1] = 1 + (.05f + .16f * unruhe) * sinf(zeit * (2 + 9 * unruhe)),
    l.form[3] = .1f * unruhe * sinf(zeit * 13 + 1);
}
static void wurzelBild(const Welt& w, int i) {
    auto& g = w.ge[i];
    float zeit = w.takt / 60.f + i;
    Color ton = g.blitz > 0 ? WHITE : g.eis > 0 || g.frost > 0 ? Color{130, 200, 255, 255} : Color{255, 130, 50, 255};
    float ts = g.blitz > 0   ? .8f * g.blitz / 8
               : g.eis > 0   ? .68f
               : g.frost > 0 ? .35f
               : g.brand > 0 ? .22f
                             : 0,
          s = 1.12f + .16f * sinf(g.blitz * .39f) * (g.blitz > 0);
    if (g.knoten >= 0) {
        auto& l = stelle(T_KNOTEN, g.pos, .12f + .06f * sinf(zeit * 5), zeit * 1.4f,
                         1.25f * s * std::min(1.f, g.t / 24.f), 0, ton, ts);
        l.form[1] = 1 + .05f * sinf(zeit * 7);
        return;
    }
    if (g.z == GZ::Pause) {  // ausgebrochen, zieht sich am Ende zurück
        float auf = std::min(1.f, (g.t + 3) / 7.f), weg = std::clamp((g.dauer - g.t) / 16.f, 0.f, 1.f);
        auto& l = stelle(T_WURZEL_AUF, g.pos, -.25f * (1 - weg), g.pos.x, 1.15f, 0, ton, ts);
        l.form[1] = (1.15f - .15f * auf) * auf * (.05f + .95f * weg) * (1 + .04f * sinf(zeit * 8));
        return;
    }
    float f = g.z == GZ::Entsteht ? std::min(1.f, g.t / 26.f) : 1;
    if (g.z == GZ::Ansage) f = 1 + .22f * g.t / std::max(1, g.dauer);
    if (const SigTon s2 = zielTon(w, g.pos); s2.s > 0 && ts == 0) ton = s2.c, ts = s2.s;
    huegelBild(g.pos, s * f, zeit, g.eis > 0 ? 0 : g.z == GZ::Ansage ? 1.2f : g.z == GZ::Laeuft ? .7f : .2f, ton, ts);
}
static bool riesenDing(const Welt& w, const Ding& d) {
    float zeit = w.takt / 60.f;
    if (d.art == DA::Burgtor) return true;
    if (d.art == DA::Brett) {
        if (d.fertig && d.t > 34) return true;
        float f = d.fertig ? d.t / 34.f : 0;
        stelle(T_BRETT, d.pos, .12f + .08f * sinf(zeit * 3 + d.pos.x) + 2.4f * f * f,
               .5f * sinf(zeit * 1.4f + d.pos.x) + 9 * f, 1.35f * (1 - .8f * f));
        return true;
    }
    if (d.art != DA::Wurzel) return false;
    if (d.fertig) {  // schläft jetzt ruhig, mit einer Blume obendrauf
        float f = std::min(1.f, d.t / 30.f);
        huegelBild(d.pos, .7f * f, zeit * .3f, 0);
        stelle(T_BLUME_AUF, d.pos, .28f * f, d.pos.x, .8f * f);
        return true;
    }
    for (auto& g : w.ge)
        if (g.lebt && g.quelle >= 0 && &w.dinge[g.quelle] == &d) return true;  // ist gerade unterwegs
    huegelBild(d.pos, .9f, zeit, .12f);
    return true;
}
// Stacheln um einen festgehaltenen Helden, der Ring der Umarmung und die Zeiger des Waldkarussells
static float zeigerEnde(const Welt& w, const Gefahr& f, V2 e) {
    return std::min(f.r, laenge(w.rand(f.pos, e, .1f) - f.pos));
}
static void riesenGefahr(const Welt& w) {
    for (auto& p : w.sp)
        if (p.aktiv && p.fest > 0 && w.spiel.art != SA::Krake && !w.plan.wolke)
            for (int i = 0; i < 6; i++) {
                float a = i * 1.047f + .3f, h = std::min(1.f, .35f + p.fest / 200.f);
                auto& l = stelle(T_WURZELSPITZE, p.pos + V2{sinf(a), cosf(a)} * 1.f, 0, a + PI, 1.7f,
                                 .12f * sinf(w.takt * .3f + i));
                l.form[1] = h * (1 + .05f * sinf(w.takt * .5f + i));
            }
    for (auto& f : w.gf) {
        if (!f.lebt) continue;
        if (f.haelt && !f.wirkt() && w.spiel.art != SA::Krake && !w.plan.wolke) {
            float v = float(f.t) / f.ansage;
            for (int i = 0; i < 10; i++) {
                float a = i * .628f + f.pos.x;
                auto& l = stelle(T_WURZELSPITZE, f.pos + V2{sinf(a), cosf(a)} * (f.r - .1f), 0, a + PI, 1.25f,
                                 .05f * sinf(w.takt * .25f + i));
                l.form[1] = .15f + .85f * v * v;
            }
        }
        if (f.form != GF::Zeiger || f.loch <= 0) continue;
        float a = f.winkel(f.t), v = std::min(1.f, float(f.t) / f.ansage),
              rest = std::min(1.f, float(f.ansage + f.dauer - f.t) / 20);
        V2 e{sinf(a), cosf(a)};
        const float ende = zeigerEnde(w, f, e);
        for (float s = 1.9f; s + .4f < ende; s += .96f) {
            if (fabsf(s + .5f - f.loch) < LOCH + .1f) continue;
            float da = std::clamp(v * (ende + 5) / (s + 1) - .6f, 0.f, 1.f) * rest;
            if (da <= 0) continue;
            auto& l = stelle(T_ZEIGER, f.pos + e * s, -.35f * (1 - da) + .04f * sinf(w.takt * .3f + s), a, 1.1f);
            l.form[1] = (f.wirkt() ? 1.5f : .8f) * da, l.form[0] = 1.25f;
        }
    }
}
static void zeigerBoden(const Welt& w, const Gefahr& f) {
    const float a = f.winkel(f.t), v = std::min(1.f, float(f.t) / f.ansage), in = std::min(1.f, f.t / 8.f);
    const Color ROT{255, 70, 52, 255}, HELL{255, 236, 214, 255}, GELB{255, 214, 84, 255};
    const float richtung = f.nach.z > f.nach.x ? 1 : -1;
    auto e = [&](float w0) { return V2{sinf(w0), cosf(w0)}; };
    const V2 r = e(a), q{r.z, -r.x};
    const float ende = zeigerEnde(w, f, r), innen = f.loch - LOCH, aussen = f.loch + LOCH;
    auto streifen = [&](float von, float bis, float b, float y, Color c) {
        bis = std::min(bis, ende);
        if (bis > von)
            viereck(f.pos + r * von + q * b, f.pos + r * von - q * b, f.pos + r * bis - q * b, f.pos + r * bis + q * b,
                    y, c);
    };
    for (auto [von, bis] : {std::pair{1.2f, innen}, std::pair{aussen, f.r}}) {
        streifen(von, bis, f.breit + .1f, .052f, mitA(ROT, in * (.4f + .35f * v)));
        streifen(von, bis, f.breit * v, .054f, mitA(ROT, .5f * in));
        // Der helle Schein vorneweg zeigt, wohin der Zeiger wandert
        for (int k = 0; k < 4; k++) {
            V2 x = e(a + richtung * (.03f + .05f * k)), y = e(a + richtung * (.03f + .05f * (k + 1)));
            float b0 = std::min(bis, zeigerEnde(w, f, x)), b1 = std::min(bis, zeigerEnde(w, f, y));
            if (b0 > von && b1 > von)
                viereck(f.pos + x * von, f.pos + x * b0, f.pos + y * b1, f.pos + y * von, .051f,
                        mitA(HELL, in * (.34f - .08f * k)));
        }
    }
    if (f.loch + LOCH < ende + 1) {  // die Lücke leuchtet golden
        V2 m = f.pos + r * f.loch;
        kreis(m, .058f, LOCH - .2f + .07f * sinf(w.takt * .15f), GELB, .14f, .22f);
        flach(zei(6), m, .05f, 2.6f, 0, mitA({255, 224, 110, 255}, .6f));
    }
}
static void umarmungBoden(const Gefahr& f, int takt) {
    if (f.wirkt()) return;
    const Color FARBE{236, 84, 70, 255}, HELL{255, 238, 214, 255};  // wie jede Gefahr
    float v = std::min(1.f, float(f.t) / f.ansage), in = std::min(1.f, f.t / 8.f);
    kreis(f.pos, .052f, f.r, mitA(FARBE, in * .85f), .2f, .26f);
    kreis(f.pos, .054f, f.r * (1 - v) + .2f, mitA(HELL, in), .1f, 0);  // zieht sich zu: raus hier
    for (int i = 0; i < 8; i++) {                                      // Pfeile zeigen nach außen
        float w = i * PI / 4 + .2f, s = f.r - .75f + .25f * fmodf(takt * .03f, 1);
        V2 e{sinf(w), cosf(w)}, q{e.z, -e.x};
        viereck(f.pos + e * s + q * .2f, f.pos + e * (s + .34f), f.pos + e * (s + .34f), f.pos + e * s - q * .2f, .057f,
                mitA(HELL, .85f * in));
    }
}
// ---------- Ereignisse ----------
static bool riesenEreignis(const Welt& w, const Ereignis& e) {
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    const Color GELB{255, 232, 130, 255}, GRUEN{170, 255, 180, 255}, HOLZ{206, 150, 96, 255}, ERDE{170, 136, 112, 255},
        ROSA{255, 170, 190, 255};
    switch (e.art) {
        case EA::TorTreffer:
            if (e.wert <= 0) {  // im Sternenglanz prallt alles ab
                plus(FA::Ring, e.pos, 1.f, 2.6f, 16, kraftFarbe(Kr::Stern));
                ringsum(FA::Stern, e.pos + V2{.3f, 0}, 1.2f, 5, .4f, 26, WHITE, .07f, .07f);
                return true;
            }
            torRuck = std::min(1.6f, torRuck + (e.wert > 3 ? 1.6f : .5f));
            if (e.wert > 3) {
                wackel = std::max(wackel, 1.f);
                sagt("RUMMS!", e.pos + V2{1.4f, 0}, ROSA);
                ringsum(FA::Staub, e.pos + V2{.4f, 0}, 1.f, 16, 1.2f, 34, {255, 250, 232, 255}, .12f, .03f);
            }
            ringsum(FA::Funke, e.pos + V2{.2f, 0}, 1.1f, e.wert > 3 ? 12 : 4, .34f, 22, HOLZ, .08f, .06f);
            return true;
        case EA::TorHeil:
            sagt("Repariert!", e.pos + V2{1, 0}, GRUEN);
            plus(FA::Ring, e.pos, .1f, 3.4f, 24, GRUEN);
            ringsum(FA::Stern, e.pos + V2{.4f, 0}, 1.4f, 10, .5f, 40, WHITE, .08f, .08f);
            return true;
        case EA::TorBricht:
            torBrach = true, wackel = 1.2f, torRuck = 2;
            ringsum(FA::Staub, e.pos, 1.f, 22, 1.6f, 46, {255, 250, 232, 255}, .14f, .05f);
            ringsum(FA::Funke, e.pos, 1.4f, 18, .5f, 40, HOLZ, .14f, .1f);
            return true;
        case EA::WurzelBricht:
            wackel = std::max(wackel, .3f);
            plus(FA::Ring, e.pos, .07f, 1.9f, 16, {255, 236, 210, 255});
            ringsum(FA::Staub, e.pos, .2f, 10, .9f, 28, ERDE, .08f, .04f);
            return true;
        case EA::WurzelWeg:
            sagt(e.wert > 0 ? "Aufgedreht!" : "Schlaf schön!", e.pos, e.wert > 0 ? GELB : GRUEN);
            plus(FA::Ring, e.pos, .08f, 3, 24, GELB);
            ringsum(FA::Stern, e.pos, .9f, 10, .5f, 40, WHITE, .09f, .08f);
            ringsum(FA::Funke, e.pos, .6f, 8, .4f, 30, {130, 220, 120, 255}, .08f, .07f);
            return true;
        case EA::Fest:
            sagt("Festgehalten!", e.pos, ROSA);
            ringsum(FA::Staub, e.pos, .2f, 9, .7f, 26, ERDE, .05f, .03f);
            return true;
        case EA::Los:
            sagt(e.nach.x >= 0 ? "Danke!" : "Los!", e.pos, GRUEN);
            ringsum(FA::Funke, e.pos, .7f, 12, .4f, 28, ERDE, .1f, .08f);
            plus(FA::Ring, e.pos, .07f, 2, 18, GRUEN);
            return true;
        case EA::Gefunden:
            if (int(e.wert) != int(DA::Brett)) return false;
            sagt("Ein Brett!", e.pos, GELB);
            ringsum(FA::Stern, e.pos, .9f, 9, .45f, 38, WHITE, .07f, .08f);
            return true;
        default:
            return false;
    }
}
static void riesenEffekte(const Welt& w) {
    for (auto& g : w.ge)  // wo ein Hügel wandert, fliegt Erde
        if (g.lebt && g.art == Art::Wurzel && g.knoten < 0 && (g.z == GZ::Laeuft || g.z == GZ::Ansage) &&
            w.takt % 5 == 0)
            plus(FA::Staub, g.pos + V2{zf() - .5f, zf() * .6f}, .15f, .45f, 22, {170, 136, 112, 255}, {0, .012f, 0},
                 zf() * 360);
    if (!bossDa(w)) return;
    auto& b = w.boss;
    const V2 p = bossOrt(w);
    const Color WEISS{255, 250, 232, 255};
    if (b.art == BA::Anklopfer) {
        if (b.z == BZ::Auftritt && b.t == 30) wackel = 1, ringsum(FA::Staub, p, .3f, 16, 1.4f, 34, WEISS, .14f, .02f);
        if (b.z == BZ::Auftritt && b.t > 56 && b.t % 15 == 0)
            plus(FA::Ring, p + V2{0, -.4f}, 3.9f, 1.2f, 14, {214, 220, 240, 255}),
                ringsum(FA::Stern, p, 4, 3, .4f, 24, WHITE, .07f, .03f);
        if (b.z == BZ::Wandel && b.t == 100)
            wackel = std::max(wackel, .8f), ringsum(FA::Staub, p, .3f, 12, 1.1f, 30, WEISS, .12f, .02f);
        bool rennt = b.z == BZ::Angriff && !b.angriff && b.schritt % 2 && b.t > b.ansage;
        if (rennt && b.t % 3 == 0)
            plus(FA::Staub, p + V2{1.2f, zf() * 1.6f - .8f}, .25f, .9f, 26, WEISS, {.02f, .012f, 0}, zf() * 360);
        if (b.z == BZ::Angriff && !b.angriff && b.schritt % 2 && b.t < b.ansage && b.t % 14 == 0)
            for (int k = 0; k < 3; k++)
                plus(FA::Staub, p + V2{.7f, .3f}, .2f, .7f, 24, WEISS, {.05f + .02f * k, .02f, 0}, zf() * 360);
        if (b.z == BZ::Befreit && b.t < 400 && b.t % 13 == 0)
            plus(FA::Stern, p + V2{zf() * 3 - 1.5f, zf()}, 3, .4f, 50, WHITE, {0, .03f, 0});
        return;
    }
    if (b.art != BA::Baumriese) return;
    tauEffekte(w);
    const Color BLATT = b.phase ? Color{250, 160, 70, 255} : Color{130, 170, 110, 255};
    if (b.z == BZ::Auftritt && b.t > 44 && b.t % 6 == 0)
        ringsum(FA::Staub, p + V2{0, 1}, 4.6f, 3, .8f, 40, {206, 176, 246, 255}, .06f, .0f);
    if (b.z == BZ::Auftritt && b.t == 60) wackel = std::max(wackel, .7f);
    if (b.z == BZ::Wandel && b.t == 90) {
        wackel = 1;
        for (int k = 0; k < 3; k++)
            ringsum(FA::Funke, p + V2{0, 1}, 5, 14, .7f, 70, {250, 170, 70, 255}, .1f + k * .05f, .05f);
    }
    if (b.z != BZ::Befreit && b.z != BZ::Auftritt && w.takt % (b.phase ? 9 : 26) == 0)  // Blätter rieseln
        plus(FA::Funke, p + V2{zf() * 6 - 3, zf() * 2}, 5, .4f, 90, BLATT, {zf() * .03f - .015f, 0, .01f});
    if (b.z == BZ::Wanken && b.t == 22) wackel = 1, ringsum(FA::Staub, w.ge[size_t(b.teil[3] >= 0 ? b.teil[3] : b.teil[0])].pos, .3f, 18, 1.6f, 44, WEISS, .15f, .03f);
    if (b.z == BZ::Befreit && b.t < 600 && b.t % 6 == 0)
        plus(FA::Funke, p + V2{zf() * 7 - 3.5f, zf() * 3}, 5.5f, .4f, 100, {255, 196, 216, 255},
             {zf() * .03f - .015f, .01f, .01f});
}
// ---------- Vor dem Kampf und im Buch ----------
static void riesenWarten(const Kampfplatz& k, float zeit) {
    if (k.boss != BA::Baumriese) return;
    Rumpf r;
    r.p = k.f.mitte() + V2{0, 2.4f - k.f.halb().z};
    Riese h;  // schläft und schnarcht
    h.koerper = T_BR_SCHLAF, h.hoch = 1 + .02f * sinf(zeit * 1.6f), h.kroneRoll = .02f * sinf(zeit);
    for (float& x : h.heb) x = 1.02f + .02f * sinf(zeit * 1.6f);
    rieseBild(r, h);
}
static bool riesenDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "anklopfer") {
        Rumpf r;
        r.p = p, r.s = 1.12f;
        Klopfer h;
        h.frei = h.eimer = true, h.dreh = dreh, h.hoch = 1 + .015f * sinf(zeit * 2.4f);
        h.armL = tut == "klopft" ? -1.75f + .3f * std::max(0.f, sinf(zeit * 7)) * (sinf(zeit * 1.4f) > 0)
                                 : -.3f + .06f * sinf(zeit * 2);
        h.armR = -.5f;
        klopferBild(r, h);
        return true;
    }
    if (wer == "riese") {
        Rumpf r;
        r.p = p, r.dreh = dreh;
        Riese h;
        bool froh = tut == "freut";
        h.koerper = froh ? T_BR_FREI : T_BR_SCHLAF, h.krone = froh ? T_BR_KRONE_FREI : T_BR_KRONE;
        h.hoch = 1 + .02f * sinf(zeit * 1.6f), h.kroneRoll = .03f * sinf(zeit * 1.1f);
        for (int i = 0; i < 2; i++)
            h.heb[i] = froh ? -.6f + .1f * sinf(zeit * 2 + i) : 1.02f, h.dreh[i] = (i ? 1 : -1) * (froh ? 1.f : .55f);
        rieseBild(r, h);
        return true;
    }
    if (wer == "wurzel") return huegelBild(p, 1.1f, zeit, .5f), true;
    if (wer == "pfahl") {
        stelle(T_PFAHL, p, 0, dreh, 1.05f);
        return true;
    }
    if (wer == "trommel") {
        stelle(T_TROMMEL, p, .06f * fabsf(sinf(zeit * 5)), dreh, 1.3f);
        return true;
    }
    return false;
}
