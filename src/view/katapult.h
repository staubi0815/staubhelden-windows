// Katapult mit Steinen, Rammwagen, Turm auf Rädern und das Seil am Burgtor. Wird nur von view.cpp eingebunden.
static const Color STEINWEISS{226, 226, 240, 255}, HEUGELB{250, 222, 120, 255}, HOLZ{190, 134, 84, 255};
static void tastenRing(Vector2 m, float voll, bool quer, const char* text, int takt, bool laeuft, int welche);
static float wagenFahrt[MAX_GEGNER] = {};
static bool schiesst(const Welt& w) {
    for (auto& p : w.sp)
        if (p.aktiv && p.schuetze >= 0) return true;
    return false;
}
static bool imKreis(const Welt& w, V2 z) {  // würde dort jemand getroffen? Wagen rollen weiter, solange der Stein fliegt
    for (auto& g : w.ge) {
        const V2 o = g.pos - V2{g.art == Art::Wagen && g.z == GZ::Laeuft && g.frist <= 0 ? g.von.x * .75f : 0.f, 0};
        if (g.lebt && g.z != GZ::Entsteht && g.art != Art::Ball && laenge(o - z) - g.dick < 2.1f) return true;
    }
    return false;
}
static void katapultBild(const Welt& w, const Ding& d) {
    const bool spannt = d.wer >= 0 && d.spannt > 0;
    const V2 blick = norm(w.katapultZiel(d) - d.pos);  // es dreht sich mit dem Zielkreis mit
    Rumpf r;
    r.p = d.pos, r.dreh = atan2f(blick.x, blick.z);
    // Der Arm schnellt hoch, prallt ans Polster und sinkt langsam zurück
    float kipp = .13f, ruck = 0;
    if (d.t < 6)
        kipp = .13f + 1.4f * d.t / 6.f;
    else if (d.t < 80)
        kipp = 1.53f - .16f * expf(-(d.t - 6) * .16f) * fabsf(sinf((d.t - 6) * .5f)) -
               1.4f * std::clamp((d.t - 40) / 40.f, 0.f, 1.f);
    if (d.nr) kipp = std::min(kipp, .13f);
    if (d.t < 24) ruck = .1f * expf(-d.t * .16f) * cosf(d.t * .7f);
    if (spannt) kipp = .13f - .17f * std::min(1.f, d.spannt / 14.f) + .012f * sinf(w.takt * 1.3f);
    r.kipp = -ruck;
    r.an(T_KATAPULT, 0, 0, 0);
    const auto o = r.punkt(0, .64f, .05f);
    Rumpf arm = r;
    arm.p = {o.x, o.z}, arm.y = o.y, arm.kipp = kipp;
    arm.an(T_KATAPULT_ARM, 0, 0, 0);
    if (d.nr) arm.an(T_WURFSTEIN, 0, .3f, -1.75f);
}
// Stolperseil in der Bahn des Anklopfers. Schlaff liegt es im Bogen am Boden, gespannt ist es kniehoch und gerade
static void stolperBild(const Welt& w, const Ding& d) {
    const auto& b = w.boss;
    if (b.art != BA::Anklopfer || b.phase != 1 || b.z == BZ::Befreit || (b.z == BZ::Wandel && b.t < 60)) return;
    static float stramm = 0;
    const float T = float(w.takt), will = d.prall > 0 ? 1.f : std::min(.85f, d.auf);
    stramm += (will - stramm) * .3f;
    const SigTon s = zielTon(w, d.pos);
    const V2 zu = norm(d.loch - d.pos);
    for (V2 q : {d.pos, d.loch}) {
        auto& l = stelle(T_ST_PFOSTEN, q, 0, q.z, .95f);
        sigAn(l, s), l.kipp += .06f * sigWackel(T);
    }
    constexpr int N = 10;
    auto ort = [&](int k) {
        const float u = float(k) / N, bogen = sinf(PI * u), rand = std::clamp(std::min(u, 1 - u) * 6, 0.f, 1.f);
        const float zittert = d.prall > 0 ? .03f * sinf(T * 1.1f + float(k)) : d.t < 40 && b.z == BZ::Wanken ? .3f * sinf(float(d.t) * .6f) * (1 - float(d.t) / 40) : 0;
        const V2 p = d.pos + (d.loch - d.pos) * u + V2{zu.z, -zu.x} * ((1 - stramm) * .9f * bogen);
        return Vector3{p.x, .75f - (1 - stramm) * .62f * rand + zittert * bogen, p.z};
    };
    for (int k = 0; k < N; k++) {
        const Vector3 a = ort(k), e = ort(k + 1);
        const V2 r{e.x - a.x, e.z - a.z};
        const float flach = laenge(r), h = e.y - a.y;
        auto& l = stelle(T_WURZELSEIL, V2{(a.x + e.x) / 2, (a.z + e.z) / 2}, (a.y + e.y) / 2, atan2f(r.x, r.z), 1, -atan2f(h, flach), {255, 236, 190, 255}, .55f);
        l.form[0] = l.form[1] = 1.5f, l.form[2] = sqrtf(flach * flach + h * h) * 1.05f;
        sigAn(l, s);
    }
}
static bool katapultDing(const Welt& w, const Ding& d) {
    if (d.art == DA::Katapult) {
        katapultBild(w, d);
        return true;
    }
    if (d.art == DA::Steine) {  // wippt, wenn ein Stein bereitliegt
        const float f = d.nr > 0 ? expf(-std::min(d.t, 200) * .12f) * cosf(d.t * .5f) : 0;
        auto& l = stelle(w.krakeDing() ? T_SAECKE : T_STEINE, d.pos, 0, .3f, d.nr > 0 ? 1.f : .86f, 0,
                         d.nr > 0 ? WHITE : Color{110, 100, 140, 255}, d.nr > 0 ? 0.f : .35f);
        l.form[1] = 1 + .12f * f;
        return true;
    }
    if (d.art != DA::Seil) return false;
    if (d.nr) return stolperBild(w, d), true;
    const bool frei = w.seilFrei(d);
    const float zug = d.prall > 0 && d.t < 40 ? sinf(PI * d.t / 40.f) : d.auf * .8f;
    sigAn(stelle(T_SEILPFOSTEN, d.pos, 0, .5f, 1.1f), zielTon(w, d.pos));
    const V2 q = d.pos + V2{sinf(.5f), cosf(.5f)} * .88f;
    auto& l = stelle(T_SEIL, q, 2.62f - .45f * zug, 0, 1.1f, .06f * sinf(w.takt * .05f), GOLDGELB,
                     frei ? .3f + .25f * sinf(w.takt * .25f) : 0);
    l.form[3] = (frei ? .22f : .07f) * sinf(w.takt * (frei ? .2f : .04f));
    return true;
}
static void wagenBild(const Welt& w, int i) {
    auto& g = w.ge[i];
    const float T = w.takt, blitz = g.blitz > 0 ? .7f * std::min(1.f, g.blitz / 10.f) : 0;
    const bool turm = g.dick > 0, taumelt = g.z == GZ::Betaeubt;
    // Vor dem Schlag rollt er ein Stück zurück, dann kracht er vor
    const float f = float(g.frist) / std::max(1, w.w.tor.takt * 5 / 4);
    const float stoss = f > .55f           ? -.9f * sinf((f - .55f) / .45f * PI * .5f)
                        : f > 0 && f < .1f ? .3f * (1 - f / .1f)
                                           : 0;
    Rumpf r;
    r.p = g.pos + g.blick * stoss, r.dreh = atan2f(g.blick.x, g.blick.z);
    r.ton = blitz > 0  ? WHITE
            : f > .75f ? Color{255, 90, 70, 255}
                       : WHITE,
    r.ts = blitz > 0  ? blitz
           : f > .75f ? .3f
                      : 0;
    r.s = g.z == GZ::Entsteht ? std::min(1.f, .3f + g.t / 40.f) : 1;
    r.y = .04f * fabsf(sinf(wagenFahrt[i] * 3.1f));
    r.roll = (taumelt ? .11f * sinf(T * .5f) * (1 - g.t / 110.f) : .025f * sinf(wagenFahrt[i] * 2.3f));
    if (!turm) {
        r.s *= 1.08f;
        r.an(T_RAMMWAGEN, 0, 0, 0);
        return;
    }
    r.an(T_TURM_WAGEN, 0, 0, 0);
    for (int k = 0; k < g.zahl; k++)  // oben schwankt es mehr als unten
        r.an(T_TURM_STOCK, .04f * k * sinf(T * .06f + k), .69f + 1.25f * k, 0, k % 2 ? .05f : -.04f);
    r.an(T_TURM_DACH, .04f * g.zahl * sinf(T * .06f + g.zahl), .69f + 1.25f * g.zahl, 0);
}
static Vector3 steinOrt(const Stein& s) {
    const float f = float(s.t) / s.dauer, weit = laenge(s.nach - s.von);
    const bool gross = s.r > 2;
    const V2 p = s.von + (s.nach - s.von) * f;
    return {p.x, (gross ? 2.5f : 1.9f) * (1 - f) + (gross ? 2.4f + .14f * weit : .9f) * 4 * f * (1 - f) + .2f * f, p.z};
}
static void steinBild(const Welt& w) {
    for (auto& s : w.steine)
        if (s.t >= 0) {
            const auto o = steinOrt(s);
            stelle(w.krakeDing() ? T_PFEFFER : T_WURFSTEIN, {o.x, o.z}, o.y, s.t * .1f, s.r > 3 ? 1.9f : s.r > 2 ? 1.25f : 1.f, s.t * .16f);
        }
    for (auto& p : w.sp)  // wer trägt, hält ihn über dem Kopf
        if (p.aktiv && p.stein)
            stelle(
                w.krakeDing() ? T_PFEFFER : T_WURFSTEIN, p.pos,
                (p.held == Held::Magier ? 2.6f : 2.1f) * p.gross + (p.laeuft ? .07f * fabsf(sinf(w.takt * .22f)) : 0),
                atan2f(p.blick.x, p.blick.z), 1.05f);
}
static void katapultSpur(const Welt& w) {
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = w.ge[i];
        static V2 war[MAX_GEGNER];
        if (g.lebt && g.art == Art::Wagen) {
            const float v = laenge(g.pos - war[i]);
            if (v < 1) wagenFahrt[i] += v;
            if (v > .005f && v < 1 && (w.takt + i * 7) % 16 == 0)
                plus(FA::Staub, g.pos - g.blick * (1.2f + g.dick), .15f, .8f, 26, {214, 196, 170, 255}, {0, .008f, 0},
                     zf() * 360);
        }
        war[i] = g.pos;
    }
    for (auto& s : w.steine)
        if (s.t >= 0 && s.t % 3 == 0) {
            const auto o = steinOrt(s);
            plus(FA::Staub, {o.x, o.z}, o.y, .5f, 18, {240, 236, 250, 255}, {}, zf() * 360);
        }
    if (!seilTipp && bossDa(w) && !w.hatZiel())  // erst zeigen, wenn es das erste Mal zählt
        for (auto& d : w.dinge)
            if (d.art == DA::Seil && w.seilFrei(d)) {
                seilTipp = true;
                if (viewHilfen == 1) melden("Er nimmt Anlauf! Schnell, zieht am Seil!", GOLDGELB, 260);
            }
}
// Jedes Katapult hat eine Farbe, sein Steinhaufen dieselbe: So sieht man, was zusammengehört
static Color katFarbe(const Welt& w, const Ding& d) {
    const Ding* k = d.art == DA::Katapult ? &d : nullptr;
    for (auto& q : w.dinge)
        if (d.art != DA::Katapult && q.art == DA::Katapult && w.katapultHier(q) && (!k || laenge(q.pos - d.pos) < laenge(k->pos - d.pos))) k = &q;
    int nr = 0;
    for (auto& q : w.dinge) nr += k && q.art == DA::Katapult && w.katapultHier(q) && q.pos.z < k->pos.z;
    return nr % 2 ? Color{255, 172, 84, 255} : Color{104, 196, 255, 255};
}
static const Ding* katHaufen(const Welt& w, const Ding& kat) {  // der Haufen, der dazugehört
    const Ding* h = nullptr;
    for (auto& q : w.dinge)
        if (q.art == DA::Steine && w.katapultHier(q) && (!h || laenge(q.pos - kat.pos) < laenge(h->pos - kat.pos))) h = &q;
    return h;
}
static void katapultBoden(const Welt& w) {
    for (auto& s : w.steine)  // Schatten wird schärfer, der Kreis zeigt den Einschlag
        if (s.t >= 0) {
            const float f = float(s.t) / s.dauer;
            const V2 p = s.von + (s.nach - s.von) * f;
            if (s.r < 0) continue;
            kreis(p, .05f, .75f - .3f * 4 * f * (1 - f), {40, 30, 62, 130}, .3f, .5f);
            kreis(s.nach, .055f, s.r, mitA(s.wer >= 0 ? SPF[s.wer] : WHITE, .9f), .12f, .2f);
        }
    for (auto& d : w.dinge) {  // hier stehen, um es zu bedienen. Der Farbweg führt vom Haufen her
        if (d.art != DA::Katapult || !w.katapultHier(d) || w.wellenPause > 0) continue;
        const Color c = katFarbe(w, d);
        const float puls = .5f + .5f * sinf(w.takt * .1f);
        kreis(d.pos, .05f, KAT_R, mitA(d.wer >= 0 ? SPF[d.wer] : c, .75f), .13f, .1f + (d.nr && d.wer < 0 ? .12f * puls : 0));
        const Ding* h = katHaufen(w, d);
        if (!h) continue;
        kreis(h->pos, .05f, 1.9f, mitA(c, .7f), .11f, .1f);
        if (d.nr) continue;
        const V2 v = d.pos - h->pos;
        const float weit = laenge(v), lauf = fmodf(w.takt * .02f, 1.f);
        for (float s = 2.1f + lauf * .8f; s < weit - KAT_R; s += .8f) kreis(h->pos + v * (s / weit), .055f, .16f, mitA(c, .9f), .08f, 1);
    }
    for (auto& d : w.dinge) {
        if (d.art != DA::Katapult || d.wer < 0 || d.spannt <= 0 || !w.katapultHier(d)) continue;
        const V2 z = w.katapultZiel(d), v = z - d.pos;
        const bool gut = imKreis(w, z);
        const Color c = gut ? GOLDGELB : SPF[d.wer];
        const float weit = laenge(v), lauf = fmodf(w.takt * .03f, 1.f);
        for (float s = 2 + lauf * .9f; s < weit - w.katapultR(d); s += .9f)
            kreis(d.pos + v * (s / weit), .06f, .13f, mitA(c, .85f), .06f, 1);
        kreis(z, .058f, w.katapultR(d), c, gut ? .2f : .14f, gut ? .34f : .2f);
        kreis(z, .06f, .3f, WHITE, .1f, .7f);
    }
}
static void hinPfeil(V2 p, float hoch, Color c, float takt) {  // hüpfender Pfeil über einem Gerät
    Vector2 m = bildOrt({p.x, hoch, p.z}, kam);
    const float x = std::clamp(m.x, 40.f, 1240.f), y = std::clamp(m.y, 130.f, 590.f) + 7 * sinf(takt * .14f);
    auto pf = [&](float g, Color f) {
        DrawRectangleRounded({x - 7 - g, y - 26 - g, 14 + 2 * g, 22 + 2 * g}, .3f, 4, f);
        DrawTriangle({x - 19 - g * 1.8f, y - 6 - g}, {x, y + 16 + g * 1.6f}, {x + 19 + g * 1.8f, y - 6 - g}, f);
    };
    pf(4, {52, 42, 92, 245}), pf(0, c);
}
static int katKann = 0;  // so viele Treffer sitzen schon. Danach stehen keine Sätze mehr im Feld
static void katapultZeichen(const Welt& w) {
    if (w.kampf < 0 || w.wahlZeit || w.gewonnen || w.wellenPause > 0) return;
    bool feind = false, hilfe = false;
    for (auto& g : w.ge) feind |= g.lebt && g.z != GZ::Entsteht && (!steht(g.art) || g.art == Art::Wagen || g.art == Art::Teil);
    auto oben = [&](V2 p, float hoch, float hebt) {
        const Vector2 m = bildOrt({p.x, hoch, p.z}, kam);
        return Vector2{std::clamp(m.x, 110.f, 1170.f), std::clamp(m.y - hebt, w.spiel.runde ? 175.f : 130.f, 560.f)};
    };
    for (size_t k = 0; k < w.dinge.size(); k++) {
        auto& d = w.dinge[k];
        if (d.art == DA::Seil && w.seilFrei(d)) {
            if (w.hatZiel()) continue;  // zielPfeile
            bool nah = false;
            for (int i = 0; i < 4; i++) nah |= w.sp[i].aktiv && viewArt[i] && w.dingBei(i) == int(k);
            if (!nah) hinPfeil(d.pos, 3.5f, GOLDGELB, w.takt * 1.8f);
            continue;
        }
        if (d.art != DA::Katapult || !w.katapultHier(d)) continue;
        const Color c = katFarbe(w, d);
        const Ding* haufen = katHaufen(w, d);
        int hier = -1, traegt = -1;  // wer steht am Katapult, wer hat einen Stein
        for (int i = 0; i < 4; i++) {
            auto& p = w.sp[i];
            if (!p.aktiv || !viewArt[i] || p.z == SZ::Blase) continue;
            if (p.stein) traegt = i;
            else if (laenge(d.pos - p.pos) < KAT_R && i != d.wer && p.z == SZ::Frei) hier = i;
        }
        if (d.wer >= 0) {  // golden heißt: jetzt!
            const Vector2 m = oben(d.pos, 2.6f, 30);
            const bool jetzt = imKreis(w, w.katapultZiel(d));
            if (viewArt[d.wer] && (jetzt || katKann < 2)) viewText(jetzt ? "Y loslassen!" : "Stick: frei zielen", m.x, m.y, jetzt ? 34.f : 28.f, jetzt ? GOLDGELB : WHITE, 1);
            if (d.hilfT > 0) viewText("Riesenstein!", m.x, m.y - 32, 30, {190, 255, 200, 255}, 1);
            else if (hier >= 0) {
                const Vector2 q = oben(w.sp[hier].pos, 2.4f, 20);
                tastenRing(q, 0, viewArt[hier] == 2, "mitziehen!", w.takt, false, 0);
            }
            continue;
        }
        if (d.nr) {
            if (hier >= 0) tastenRing(oben(d.pos, 2.6f, 16), 0, viewArt[hier] == 2, "halten und zielen!", w.takt, false, 0);
            else if (feind) {  // nur, wenn wirklich jemand frei ist: Wer einen Stein trägt oder selbst zielt, wird sonst weggeschickt
                bool frei = false;
                for (int i = 0; i < 4; i++) {
                    auto& p = w.sp[i];
                    if (!p.aktiv || !viewArt[i] || p.z != SZ::Frei || p.stein) continue;
                    frei |= std::none_of(w.dinge.begin(), w.dinge.end(), [&](auto& o) { return o.art == DA::Katapult && &o != &d && (o.wer == i || (o.nr && laenge(o.pos - p.pos) < KAT_R)); });
                }
                if (frei) hinPfeil(d.pos, 2.5f, {150, 236, 130, 255}, w.takt);
            }
            continue;
        }
        // leer: erst der Weg zum Haufen, dann der Weg zurück
        if (traegt >= 0) {
            if (w.dingBei(traegt) != int(k)) hinPfeil(d.pos, 2.5f, c, w.takt);
        } else if (feind) {
            if (hier >= 0 && haufen && katKann < 2) {
                const Vector2 m = oben(d.pos, 2.4f, 24);
                viewText("Leer! Holt einen Stein", m.x, m.y, 28, c, 1);
            }
            bool nah = false;
            for (int i = 0; i < 4 && haufen; i++) nah |= w.sp[i].aktiv && viewArt[i] && w.dingBei(i) >= 0 && &w.dinge[size_t(w.dingBei(i))] == haufen;
            if (haufen && haufen->nr > 0 && !nah && !hilfe) hinPfeil(haufen->pos, 1.9f, c, w.takt), hilfe = w.spielerzahl() < 2;
        }
    }
}
static void katapultZeile(const Welt& w) {
    if (w.spiel.runde && !w.gewonnen && w.spielerzahl() < 3) {  // drei Schritte, der nächste leuchtet. Zu dritt macht jeder einen anderen
        bool traegt = false, geladen = false;
        for (auto& p : w.sp) traegt |= p.aktiv && p.stein;
        for (auto& d : w.dinge) geladen |= d.art == DA::Katapult && d.nr && w.katapultHier(d);
        const int nun = geladen ? 2 : traegt ? 1 : 0;
        const char* T[3] = {"1  Stein holen", "2  Katapult laden", "3  Zielen und los!"};
        const float X[3] = {412, 632, 868}, B[3] = {190, 230, 230};
        for (int k = 0; k < 3; k++) {
            DrawRectangleRounded({X[k] - B[k] / 2, 74, B[k], 34}, .6f, 8, k == nun ? Color{96, 72, 150, 240} : Color{40, 30, 62, 170});
            viewText(T[k], X[k], 77, 26, k == nun ? GOLDGELB : Color{190, 180, 214, 255}, 1);
        }
    }
    const int noch = w.spiel.wurf + w.rammwagen();
    if (!noch && w.spiel.runde < 3)
        return viewText(w.spiel.runde ? "Gleich kommen die nächsten!" : "Gleich kommen die Rammwagen!", 640, 8, 30,
                        WHITE, 1);
    viewText(noch ? TextFormat("Haltet die Rammwagen auf!  Noch %d", noch) : "Der Hof ist frei!", 640, 8, 30, WHITE, 1);
}
static bool katapultEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::SpielRunde:
            if (w.spiel.art != SA::Katapult) return false;
            if (e.wert < 2) katKann = 0;
            if (e.wert > 1)
                melden(e.wert < 3 ? "Die nächsten sind schneller!" : "Ein Turm auf Rädern! Er braucht drei Treffer",
                       GOLDGELB, 200);
            return true;
        case EA::SteinDa:
            ringsum(FA::Staub, o, .5f, 6, .5f, 18, STEINWEISS, .06f, .02f);
            if (!steinTipp)
                steinTipp = true,
                melden("Bringt den Stein zum Katapult in derselben Farbe!", STEINWEISS, 240);
            return true;
        case EA::SteinLiegt:
            plus(FA::Ring, o, .07f, 2.2f, 18, {150, 236, 130, 255});
            sagt("Geladen!", o, {150, 236, 130, 255});
            return true;
        case EA::SteinWurf:
            ringsum(FA::Staub, o, 1.6f, 4, .4f, 14, STEINWEISS, .05f, .02f);
            return true;
        case EA::KatapultSpannt:
            if (e.nach.x > 0) sagt("Zusammen!", o + V2{0, -.6f}, {190, 255, 200, 255}), plus(FA::Ring, o, .07f, 3.2f, 20, {190, 255, 200, 255});
            return true;
        case EA::KatapultSchuss:
            wackel = std::max(wackel, .4f);
            plus(FA::Funke, o + V2{.4f, 0}, 2.4f, 2.4f, 10, WHITE);
            ringsum(FA::Staub, o, .3f, 12, .8f, 26, {224, 208, 186, 255}, .1f, .02f);
            return true;
        case EA::SteinTrifft: {
            const bool gross = e.nach.x > 2;
            const int n = int(e.wert);
            katKann += n > 0;
            wackel = std::max(wackel, gross ? .75f : .3f);
            plus(FA::Ring, o, .07f, e.nach.x * 1.7f, 22, n ? GOLDGELB : STEINWEISS);
            plus(FA::Funke, o, .8f, gross ? 4.f : 2.f, 11, WHITE);
            ringsum(FA::Staub, o, .3f, gross ? 14 : 6, gross ? 1.1f : .6f, 32, {214, 200, 186, 255}, .11f, .04f);
            ringsum(FA::Funke, o, .4f, gross ? 9 : 4, .3f, 26, {170, 168, 190, 255}, .1f, .12f);
            if (gross)
                sagt(n > 2    ? "Unglaublich!"
                     : n == 2 ? "Doppeltreffer!"
                     : n      ? "Volltreffer!"
                              : "Daneben!",
                     o + V2{0, -.8f}, n ? GOLDGELB : STEINWEISS);
            return true;
        }
        case EA::WagenRammt:
            wackel = std::max(wackel, .5f);
            plus(FA::Ring, o - V2{1.4f, 0}, .8f, 2.f, 16, {255, 150, 110, 255});
            ringsum(FA::Staub, o - V2{1.6f, 0}, .9f, 8, .6f, 22, {224, 208, 186, 255}, .08f, .03f);
            sagt("Schnell, haut drauf!", o + V2{.6f, 0}, {255, 170, 130, 255});
            return true;
        case EA::WagenBricht: {
            const float h = e.wert > 0 ? 1.2f + 1.25f * e.wert : .8f;
            plus(FA::Staub, o, h, 3.4f, 36, {206, 176, 246, 255}, {0, .01f, 0}, zf() * 60);
            ringsum(FA::Staub, o, h, 12, 1.2f, 36, {224, 204, 255, 255}, .11f, .03f);
            ringsum(FA::Funke, o, h, 12, .34f, 34, HOLZ, .12f, .15f);
            ringsum(FA::Stern, o, h, 5, .4f, 36, WHITE, .07f, .1f);
            if (e.wert > 0)
                sagt(e.wert > 1 ? "Noch zwei!" : "Noch einer!", o + V2{0, .8f}, GOLDGELB);
            else if (w.takt % 3 == 0)
                sagt("Nichts wie weg!", o + V2{0, 1.4f}, {186, 236, 140, 255});
            return true;
        }
        case EA::SeilZug:
            plus(FA::Ring, o, 1.6f, 2.f, 20, GOLDGELB);
            sagt(e.nach.x > .5f ? "Gespannt!" : "Tor auf!", o, GOLDGELB);
            return true;
        case EA::InsHeu:
            wackel = std::max(wackel, 1.f);
            plus(FA::Funke, o, 1.6f, 4.f, 14, WHITE);
            ringsum(FA::Funke, o, 1.4f, 20, .5f, 46, HEUGELB, .13f, .15f);
            ringsum(FA::Staub, o, 1.f, 12, 1.1f, 36, HEUGELB, .1f, .04f);
            sagt("Rums! Ins Heu!", o + V2{1, 0}, HEUGELB);
            return true;
        case EA::AusHeu:
            ringsum(FA::Funke, o, 1.8f, 12, .4f, 36, HEUGELB, .1f, .12f);
            sagt("Ha... ha... hatschi!", o + V2{1.4f, 0}, WHITE);
            return true;
        default:
            return false;
    }
}
