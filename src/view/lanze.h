// 4-5 Lanzenstechen: Ponys, Knochengaul, Schranke, Ringe, Hürden und Tribünen. Regeln in src/sim/lanze.cpp. Nur für view.cpp
constexpr float LZ_GROSS = 1.25f, LZ_GAUL = 1.3f, LZ_SITZ = 1.25f, VORN_LZ = 14;
static float lzGang[5] = {};  // Galopp der vier Ponys und des Knochengauls
static float lzJubel = 0, lzPuff = 0;
static int lzStiess[4] = {}, lzSprang[4] = {};
struct LzPferd {
    V2 o;
    float y = 0, dreh = 0, nick = 0, gr = 1;
    // Ort eines Teils, das am Pferd sitzt
    Vector3 da(Vector3 p) const {
        const float h = p.y * cosf(nick) - p.z * sinf(nick), z = p.y * sinf(nick) + p.z * cosf(nick), bx = sinf(dreh), bz = cosf(dreh);
        return {o.x + (bz * p.x + bx * z) * gr, y + h * gr, o.z + (-bx * p.x + bz * z) * gr};
    }
};
static int lzPlatz(const Welt& w) { return spielPlatz(w, SA::Lanze); }
static float lzWendet(const Welt& w) { return w.lanze.z == 3 ? PI * std::min(1.f, float(w.lanze.t) / LZ_WENDE) : 0; }
static LzPferd lzPony(const Welt& w, int i) {
    const auto& s = w.lanze;
    const auto& r = s.r[size_t(i)];
    LzPferd p;
    p.gr = LZ_GROSS;
    p.o = w.feldMitte() + V2{s.x + lzVersatz(i), r.z};
    const float lauf = std::min(1.f, s.tempo / 9);
    p.dreh = float(s.richtung) * PI / 2 - float(s.richtung) * lzWendet(w) - .06f * r.v * float(s.richtung);
    p.y = r.hoch() + (r.hops < 0 ? .16f * lauf * fabsf(sinf(lzGang[i])) : 0) - (r.hops < 0 && r.merkt && !r.wackelt ? .16f : 0);  // duckt sich zum Sprung
    p.nick = r.hops >= 0 ? -.42f * cosf(PI * float(r.hops) / LZ_HOPS) : r.wackelt ? .22f * sinf(float(r.wackelt) * .5f) * float(r.wackelt) / 40 : .07f * lauf * cosf(lzGang[i]);
    return p;
}
static float lzSchaden(const Welt& w) {  // so viele Stücke Rüstung fehlen ihm schon
    return float(std::max(0, w.spiel.runde - 1) + (w.lanze.traf > 0 && w.lanze.z >= 2 ? 1 : 0));
}
static LzPferd lzGaul(const Welt& w) {
    const auto& s = w.lanze;
    LzPferd p;
    p.gr = LZ_GAUL;
    const float d = float(s.richtung);
    float x = s.ritter;
    const bool frei = s.fertig > 0;  // ohne Reiter galoppiert er vergnügt davon
    if (frei) x = float(s.seite) * (VORN_LZ - std::min(60.f, float(s.fertig) * .16f));
    p.o = w.feldMitte() + V2{x, LZ_RITTER};
    p.dreh = frei ? -float(s.seite) * PI / 2 : -d * PI / 2 + d * lzWendet(w);
    const float lauf = frei ? 1.f : std::min(1.f, s.z == 1 || s.z == 2 ? 1.f : 0.f);
    p.y = .15f * lauf * fabsf(sinf(lzGang[4]));
    p.nick = .06f * lauf * cosf(lzGang[4]) + (s.z == 0 ? -.05f * fabsf(sinf(w.takt * .12f)) : 0);
    return p;
}
static void lzBeine(const LzPferd& p, int was, float gang, float lauf, float hoch, float breit, float lang) {
    const float ph[4] = {0, .7f, PI, PI + .7f};
    for (int k = 0; k < 4; k++) {
        const Vector3 q = p.da({k % 2 ? breit : -breit, hoch, k < 2 ? lang : -lang});
        stelle(was, {q.x, q.z}, q.y, p.dreh, p.gr, p.nick + .75f * lauf * sinf(gang + ph[k]));
    }
}
static void lzPonyBild(const LzPferd& p, int held, float gang, float lauf, float T) {
    const Color c = SPF[held];
    stelle(T_LZ_PONY, p.o, p.y, p.dreh, p.gr, p.nick);
    stelle(T_LZ_MAEHNE, p.o, p.y, p.dreh, p.gr, p.nick, c, .8f);
    const Vector3 q = p.da({0, 1, -.6f});
    stelle(T_LZ_SCHWEIF, {q.x, q.z}, q.y, p.dreh, p.gr, p.nick + .5f * lauf + .08f * sinf(T * .1f + held), c, .8f).form[3] = .2f * sinf(T * .13f + held * 2);
    lzBeine(p, T_LZ_BEIN, gang, lauf, .54f, .2f, .36f);
}
static void lzGaulBild(const LzPferd& p, float gang, float lauf) {
    stelle(T_LZ_GAUL, p.o, p.y, p.dreh, p.gr, p.nick);
    lzBeine(p, T_LZ_GAULBEIN, gang, lauf, .98f, .24f, .46f);
}
// Der Ritter sitzt auf dem Gaul, am Ende plumpst er in den Sand. Wird vor den Figuren gerufen
static bool lzRitterFigur(const Welt& w) {
    const int platz = lzPlatz(w);
    if (platz < 0 || w.kampfZahl > platz || (w.lanze.fertig && !w.lzLaeuft())) return false;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    const float T = w.takt;
    RiHaltung h;
    h.schwert = false, h.anim = "Sit_Chair_Idle", h.bild = T * .4f;
    if (!w.lzLaeuft()) {  // wartet am anderen Ende
        if (!imBlick(m + V2{LZ_LANG / 2 - 4, LZ_RITTER}, 40)) return true;
        riJetzt = riPose(bRitter, m + V2{LZ_LANG / 2 - 4, LZ_RITTER}, LZ_SITZ, {-1, 0}, RI_GROSS, h, WHITE, 0);
        return true;
    }
    const auto& s = w.lanze;
    const float weg = lzSchaden(w);
    h.schild = weg < 1;
    if (weg >= 2) h.kopfDreh = PI + .1f * sinf(T * .1f);
    if (weg >= 3) h.kopfKipp = .22f * sinf(T * .5f), h.kopfDreh += .3f * sinf(T * .33f);
    if (s.fertig) {  // Plumps
        const float d = float(s.seite), u = std::min(1.f, float(s.fertig) / 26), y = LZ_SITZ * (1 - u) + 2.2f * u * (1 - u);
        h.anim = "Sit_Floor_Idle";
        riJetzt = riPose(bRitter, m + V2{d * (VORN_LZ + 2.2f * u), LZ_RITTER}, y, {0, 1}, RI_GROSS, h, WHITE, s.fertig < 8 ? .5f : 0);
        return true;
    }
    const auto p = lzGaul(w);
    const float hopst = s.traf > 0 && s.z == 2 && s.t < 40 ? .7f * sinf(PI * float(s.t) / 40) : 0;
    if (s.traf > 0 && s.z == 2) h.anim = "Hit_A", h.bild = std::min(14.f, float(s.t) * .5f), h.schleife = false;
    if (s.traf < 0 && s.z >= 2) h.kopfKipp += .15f * fabsf(sinf(T * .35f));  // lacht
    riJetzt = riPose(bRitter, p.o, p.y + LZ_SITZ + hopst, {sinf(p.dreh), cosf(p.dreh)}, RI_GROSS, h, WHITE, s.traf > 0 && s.z == 2 && s.t < 8 ? .6f : 0);
    return true;
}
// Wo der Held sitzt. Nach dem Plumps rennt er seinem Pony hinterher und springt wieder auf
static void lzSitzt(const Welt& w, int i, V2& wo, float& y) {
    if (!w.lzLaeuft() || w.spiel.t <= 0) return;
    const auto& r = w.lanze.r[size_t(i)];
    const auto p = lzPony(w, i);
    const float sitz = p.y + .93f * LZ_GROSS;
    if (!r.raus) {
        y += sitz + (r.wackelt ? .25f * fabsf(sinf(float(r.wackelt) * .3f)) : 0);
        return;
    }
    const float u = 1 - float(r.raus) / LZ_PLUMPS;
    y += u < .25f ? sitz * (1 - u * 4) + 3 * u * (1 - u * 4) : u > .82f ? sitz * (u - .82f) / .18f + 1.6f * sinf(PI * (u - .82f) / .18f) * .6f : 0;
    (void)wo;
}
static void lzBild(const Welt& w) {
    const int platz = lzPlatz(w);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, LZ_LANG / 2 + 26)) return;
    const float T = w.takt, RAND = LZ_LANG / 2 - 4;
    const auto& s = w.lanze;
    const bool an = w.lzLaeuft();
    for (int k = -10; k < 10; k++)
        if (const V2 o = m + V2{k * 4.f + 2, LZ_SCHRANKE}; imBlick(o, 32)) stelle(T_LZ_SCHRANKE, o, 0, 0, 1);
    for (int k = -4; k <= 4; k++) {  // Tribünen voller Knochlinge
        const V2 o = m + V2{k * 9.f, -5.7f};
        if (!imBlick(o, 32)) continue;
        stelle(T_LZ_TRIBUENE, o, 0, 0, 1);
        for (int q = 0; q < 5; q++) {
            const int nr = (k + 4) * 5 + q, reihe = q % 2;
            const float froh = std::clamp(lzJubel, .12f, 1.f), h = std::max(0.f, sinf(T * (.13f + .02f * (nr % 5)) + nr * 1.9f)) * .75f * froh;
            static const Color S[4] = {{255, 190, 190, 255}, {190, 220, 255, 255}, {255, 236, 170, 255}, {200, 244, 200, 255}};
            stelle(T_LZ_FAN, o + V2{-2.2f + q * 1.1f, reihe ? -1.1f : 0}, (reihe ? 1.55f : .78f) + h, .3f * sinf(T * .03f + nr) + (an ? std::clamp((s.x + m.x - o.x) * .05f, -.7f, .7f) : 0), .95f, 0, S[nr % 4], .28f).form[3] = .15f * froh * sinf(T * .16f + nr);
        }
    }
    if (!an) {
        const bool vorher = w.kampfZahl <= platz && !w.lanze.fertig;
        int k = 0;
        for (int i = 0; i < 4; i++) {
            if (!w.sp[size_t(i)].aktiv) continue;
            LzPferd p;
            p.gr = LZ_GROSS, p.o = m + V2{(vorher ? -RAND : RAND) + lzVersatz(i), LZ_OBEN + 1 + 1.7f * k}, p.dreh = PI / 2 + .1f * sinf(T * .02f + i), p.nick = .03f * sinf(T * .05f + i * 2), k++;
            lzPonyBild(p, i, 0, 0, T);
        }
        if (vorher) {
            LzPferd p;
            p.gr = LZ_GAUL, p.o = m + V2{RAND, LZ_RITTER}, p.dreh = -PI / 2, p.nick = -.04f * fabsf(sinf(T * .1f));
            lzGaulBild(p, 0, 0);
        }
        return;
    }
    const float lauf = std::min(1.f, s.tempo / 7);
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const auto& r = s.r[size_t(i)];
        const auto p = lzPony(w, i);
        lzPonyBild(p, i, r.hops >= 0 ? 1.2f : lzGang[i], r.hops >= 0 ? .9f : lauf, T);
        if (r.raus) continue;
        const float d = float(s.richtung), senkt = r.stoss < 0 ? 0 : std::min(1.f, r.stoss / 6.f), u = senkt * senkt * (3 - 2 * senkt);
        const Vector3 q = p.da({d * .45f, 1.72f, .1f + .35f * u});
        stelle(T_LZ_LANZE, {q.x, q.z}, q.y, p.dreh + d * .2f * u, 1.05f, .3f + 1.24f * u + p.nick, r.gab ? Color{255, 240, 190, 255} : WHITE, r.gab ? .3f : 0);
    }
    const auto g = lzGaul(w);
    const bool rennt = s.z == 1 || s.z == 2 || s.fertig;
    lzGaulBild(g, lzGang[4], rennt ? 1.f : 0);
    if (!s.fertig) {  // seine Lanze zielt quer über die Schranke
        const float d = float(s.richtung), nah = s.z == 1 ? std::clamp(1.4f - float(w.lzBis()) / 80, 0.f, 1.f) : 0;
        const Vector3 q = g.da({d * .55f, 2.1f, .2f});
        const float quer = s.spurDa ? std::clamp((s.spur - LZ_RITTER) * .09f, .1f, .8f) : .3f;
        stelle(T_LZ_RITTERLANZE, {q.x, q.z}, q.y, g.dreh + d * quer * nah, 1.3f, .3f + 1.2f * nah);
    }
    for (auto& q : s.dinge) {
        const V2 o = m + q.pos;
        if (!imBlick(o, 30)) continue;
        const float phase = T * .06f + q.pos.x;
        if (q.art == 0) {
            if (q.weg && q.t > 12) continue;
            const float u = q.weg ? float(q.t) / 12 : 0;
            stelle(T_LZ_RING, o, 1.75f + .1f * sinf(phase) + u * 1.4f, PI / 2 + (q.weg ? u * 5 : .35f * sinf(phase * .7f)), 1.55f * (1 - .75f * u), 0, WHITE, .16f + .4f * u);
        } else {
            const float u = q.weg ? std::min(1.f, float(q.t) / 10) : 0;
            stelle(T_LZ_HUERDE, o + V2{float(s.richtung) * .5f * u, 0}, .12f * u, float(s.richtung) * PI / 2 - PI / 2, 1, 0).form[3] = 1.35f * u;
        }
    }
}
static void lzBoden(const Welt& w) {
    const int platz = lzPlatz(w);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, LZ_LANG / 2 + 26)) return;
    const float L = LZ_LANG / 2 - 1.5f;
    auto band = [&](float x0, float x1, float z0, float z1, float y, Color c) { viereck(m + V2{x0, z0}, m + V2{x0, z1}, m + V2{x1, z1}, m + V2{x1, z0}, y, c); };
    band(-L, L, LZ_OBEN - .8f, LZ_UNTEN + .9f, .03f, {224, 178, 116, 225});  // Sand
    band(-L, L, LZ_RITTER - 1, LZ_RITTER + .8f, .03f, {224, 178, 116, 225});
    for (float z : {LZ_OBEN - .8f, LZ_UNTEN + .8f}) band(-L, L, z, z + .12f, .04f, {255, 246, 220, 150});
    if (!w.lzLaeuft() || w.spiel.t <= 0) return;
    const auto& s = w.lanze;
    const float d = float(s.richtung), puls = .5f + .5f * sinf(w.takt * .35f);
    if (s.spurDa && s.z == 1) {  // hier stößt er zu
        const float a = s.x - d * 3, b = d * (LZ_LANG / 2 - 4);
        band(std::min(a, b), std::max(a, b), s.spur - LZ_SPUR, s.spur + LZ_SPUR, .05f, {255, 70, 70, (unsigned char)(95 + 85 * puls)});
        for (float x = a + d * 3 + d * fmodf(w.takt * .2f, 3.f) * -1; (b - x) * d > 0; x += d * 3)  // Pfeile kommen den Helden entgegen
            for (float q : {-1.f, 1.f}) viereck(m + V2{x, s.spur}, m + V2{x + d * .5f, s.spur}, m + V2{x + d * 1.4f, s.spur + q * 1.1f}, m + V2{x + d * .9f, s.spur + q * 1.1f}, .06f, {255, 236, 226, 170});
    }
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const auto& r = s.r[size_t(i)];
        const V2 o = m + V2{s.x + lzVersatz(i), r.z};
        kreis(o, .05f, 1.05f, r.hops >= 0 ? Color{40, 30, 62, 130} : mitA(SPF[i], .9f), .1f, r.hops >= 0 ? .4f : .12f);
        const int bis = w.lzBis() - LZ_IDEAL;  // der Ring zieht sich zusammen: jetzt!
        if (s.z != 1 || bis > 52 || bis < -14 || r.gab || r.raus) continue;
        const bool jetzt = std::abs(bis) <= w.lzFenster(false);
        const Color c = jetzt ? Color{130, 255, 150, 255} : GOLDGELB;
        kreis(o, .07f, 1.3f, c, .16f, jetzt ? .3f : .06f);
        kreis(o, .08f, 1.3f + std::max(0.f, bis * (w.spielerzahl() > 1 ? .022f : .05f)), WHITE, .14f, 0);  // zu mehreren kleiner, sonst liegen sie übereinander
    }
}
static void lzTakt(const Welt& w) {
    lzJubel = std::max(0.f, lzJubel - .008f), lzPuff = std::max(0.f, lzPuff - .05f);
    if (!w.lzLaeuft() || w.spiel.t <= 0) return;
    const auto& s = w.lanze;
    const float gang = .06f + .028f * s.tempo;
    for (int i = 0; i < 4; i++) {
        const auto& r = s.r[size_t(i)];
        if (!w.sp[size_t(i)].aktiv) continue;
        if (s.tempo > .5f && r.hops < 0) lzGang[i] += gang * (1 + .03f * i);
        if (s.tempo > 4 && r.hops < 0 && w.takt % 6 == i % 6) plus(FA::Staub, w.feldMitte() + V2{s.x + lzVersatz(i) - float(s.richtung) * .9f, r.z + (zf() - .5f) * .7f}, .15f, .5f + .35f * zf(), 26, {238, 206, 156, 210}, {0, .02f, 0}, zf() * 360);
    }
    if (s.z == 1 || s.z == 2 || s.fertig) {
        lzGang[4] += .33f;
        if (w.takt % 5 == 0) plus(FA::Staub, lzGaul(w).o + V2{float(s.richtung), (zf() - .5f) * .6f}, .15f, .6f + .4f * zf(), 26, {238, 206, 156, 210}, {0, .02f, 0}, zf() * 360);
    }
    if (s.fertig && w.takt % 14 == 0) ringsum(FA::Stern, w.feldMitte() + V2{s.x + zf() * 16 - 8, -4.5f + zf() * 8}, 3.f, 7, .4f, 34, SPF[int(zf() * 3.99f)], .09f, .08f);
}
static void lzZeichen(const Welt& w) {
    if (!w.lzLaeuft() || w.wellenPause > 0 || w.spiel.t <= 0 || w.wahlZeit) return;
    const auto& s = w.lanze;
    const V2 m = w.feldMitte();
    if ((bannerZeit <= 0 || !bannerOben) && !s.fertig) {
        viewText(TextFormat("Anritt %d von %d", w.rundeNr(), w.teile() + LZ_RUNDEN - 3), 150, 18, 26, GOLDGELB, 1);
        viewText("Schwung", 150, 48, 24, WHITE, 1);
        kuStand(s.schwung, s.schwung > .7f ? Color{160, 255, 170, 255} : GOLDGELB, 150, 82, 200);
    }
    const int bis = w.lzBis() - LZ_IDEAL;
    // Der Stoß kommt für alle zugleich: Die Knöpfe stehen in einer Reihe über der Gruppe, ein Wort genügt
    const bool stoss = s.z == 1 && bis < 50 && bis > -12, jetzt = std::abs(bis) <= w.lzFenster(false);
    int dran = 0, platz = 0;
    for (int i = 0; i < 4; i++) dran += w.sp[size_t(i)].aktiv && !w.sp[size_t(i)].computer && viewArt[i] && !s.r[size_t(i)].raus;
    const Vector2 reihe = bildOrt({m.x + s.x, 4.1f, m.z - 1.5f}, kam);
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        const auto& r = s.r[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || r.raus) continue;
        const Vector2 q = bildOrt({m.x + s.x + lzVersatz(i), 4.1f + r.hoch(), m.z + r.z}, kam);
        const Vector2 o{std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 14, 190.f, 600.f)};
        if (stoss) {
            const float n = float(platz++) - (dran - 1) / 2.f, breit = 112;
            if (r.gab || r.stoss >= 0) continue;
            const Vector2 ort = dran > 1 ? Vector2{std::clamp(reihe.x, 60 + breit * dran / 2, 1220 - breit * dran / 2) + n * breit, std::clamp(reihe.y - 20, 190.f, 600.f)} : o;
            if (dran > 1) DrawCircleV(ort, 52, SPF[i]);
            tastenRing(ort, 1 - std::max(0, bis) / 50.f, viewArt[i] == 2, dran > 1 ? "" : jetzt ? "jetzt!" : "gleich", int(w.takt), bis > w.lzFenster(false), 1);
            continue;
        }
        if (lzSprang[i] > 3 || r.hops >= 0 || r.wackelt || r.merkt) continue;
        for (auto& e : s.dinge)
            if (const float dx = (e.pos.x - s.x) * float(s.richtung); e.art == 1 && !e.weg && dx > 0 && dx < s.tempo * .75f && fabsf(e.pos.z - r.z) < LZ_HUERDE + .3f) {
                tastenRing(o, 0, viewArt[i] == 2, "springen!", int(w.takt) * 2, false, 2);
                break;
            }
    }
    if (stoss && dran > 1) viewText(jetzt ? "jetzt!" : "gleich", std::clamp(reihe.x, 60 + 56.f * dran, 1220 - 56.f * dran), std::clamp(reihe.y - 20, 190.f, 600.f) - 96, 40, {190, 255, 200, 255}, 1);
}
static void lzZeile(const Welt& w) {
    const auto& s = w.lanze;
    const bool viele = w.spielerzahl() > 1;
    bool ring = false, huerde = false;
    for (auto& q : s.dinge) ring |= !q.weg && q.art == 0, huerde |= !q.weg && q.art == 1 && (q.pos.x - s.x) * float(s.richtung) > 0;
    viewText(s.fertig                                    ? s.z == 4 || s.richtung < 0 ? "Sieg! Eine Ehrenrunde für die Helden!" : "Sieg! Er sitzt im Sand!"
             : w.wellenPause > 0 || w.spiel.t <= 0       ? "Lanzenstechen"
             : s.z == 0                                  ? s.versuch ? "Noch einmal! Er grinst schon" : "Auf die Plätze ..."
             : s.z == 3                                  ? "Hüa! Wenden!"
             : s.z == 2                                  ? s.traf > 0 ? "Volltreffer!" : "Beinahe!"
             : s.spurDa                                  ? "Raus aus der roten Bahn!"
             : w.lzBis() < 90                            ? viele ? "Drückt A, wenn sich der Ring schließt!" : "Drück A, wenn sich der Ring schließt!"
             : huerde && w.spiel.runde == 2              ? viele ? "Springt mit B über die Hürden!" : "Spring mit B über die Hürden!"
             : viele                                     ? "Sammelt Ringe, das gibt Schwung!"
                                                         : "Sammle Ringe, das gibt Schwung!",
             640, 8, 30, WHITE, 1);
    (void)ring;
}
static bool lzEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    const Color sand{238, 206, 156, 255}, stahl{214, 224, 244, 255};
    switch (e.art) {
        case EA::SpielRunde:
            return w.spiel.art == SA::Lanze;
        case EA::LzLos:
            lzJubel = std::max(lzJubel, .6f);
            if (e.wert < 2 && !w.lanze.versuch)
                for (int& n : lzSprang) n = 0;
            if (e.wert < 5) melden(w.lanze.versuch ? "Und noch einmal, hüa!" : e.wert < 2 ? "Hüa! Los geht's!" : e.wert < 3 ? "Achtung, Hürden!" : e.wert < 4 ? w.spielerzahl() > 1 ? "Jetzt zielt er auf euch!" : "Jetzt zielt er auf dich!" : "Letzter Anritt!", GOLDGELB, 90);
            return true;
        case EA::LzHuepft:
            lzSprang[i] += w.spiel.runde == 2 || w.spiel.runde == 4;  // nur dort gibt es Hürden
            ringsum(FA::Staub, o, .2f, 5, .6f, 24, sand, .05f, .03f);
            return true;
        case EA::LzLandet:
            ringsum(FA::Staub, o, .2f, 6, .7f, 26, sand, .07f, .02f);
            if (e.nach.x > .5f) tasteJa(w, i, 'B', "Drüber!");
            return true;
        case EA::LzSenkt:
            lzStiess[i]++;
            if (e.nach.x > .5f) tasteNein(w, i, 'A', "Zu früh!");
            return true;
        case EA::LzRing:
            ringsum(FA::Stern, o, 1.9f, 4, .34f, 24, GOLDGELB, .05f, .06f), plus(FA::Ring, o, 1.9f, 1.5f, 14, SPF[i]);
            return true;
        case EA::LzSpur:
            if (e.wert > .5f) melden("Achtung, er wechselt!", {255, 130, 110, 255}, 70);
            return true;
        case EA::LzRumpelt:
            wackel = std::max(wackel, .25f);
            ringsum(FA::Staub, o, .5f, 7, .8f, 28, sand, .08f, .04f);
            if (antwortMensch(w, i)) tasteNein(w, i, 'B', e.nach.x > .5f ? "Zu spät gesprungen!" : "Nicht gesprungen!");
            else sagtEinmal("Hoppla!", o, WHITE);
            return true;
        case EA::LzPlumps:
            wackel = std::max(wackel, .5f);
            ringsum(FA::Staub, o, .4f, 10, 1.f, 34, sand, .1f, .04f), ringsum(FA::Stern, o, 1.8f, 5, .4f, 30, WHITE, .06f, .07f);
            sagtEinmal("Plumps!", o, {255, 170, 150, 255});
            return true;
        case EA::LzTrifft:
            if (e.nach.x > 1.5f) ringsum(FA::Stern, o, 2.6f, 8, .45f, 34, GOLDGELB, .08f, .08f);
            if (antwortMensch(w, i)) {
                if (e.nach.x > .5f) tasteJa(w, i, 'A', e.nach.x > 1.5f ? "Genau!" : "Treffer!");
                else tasteNein(w, i, 'A', e.nach.z > 1.5f ? "Gestolpert!" : e.nach.z > .5f ? "Nicht gestoßen!" : "Zu früh!");
            } else if (e.nach.x > .5f) sagtEinmal(e.nach.x > 1.5f ? "Genau!" : "Treffer!", o, e.nach.x > 1.5f ? GOLDGELB : WHITE);
            else sagtEinmal("Daneben!", o, {200, 210, 236, 255});
            return true;
        case EA::LzKracht: {
            const float d = float(w.lanze.richtung);
            const Vector3 p{o.x, 3.1f, o.z};
            wackel = std::max(wackel, 1.f), lzJubel = 1.3f;
            plus(FA::Funke, o, 3.f, 5.f, 12, WHITE), plus(FA::Ring, o, 2.8f, 5.f, 24, GOLDGELB);
            ringsum(FA::Funke, o, 3.f, 16, .5f, 30, stahl, .18f, .12f), ringsum(FA::Staub, o, 2.f, 12, 1.4f, 40, {214, 188, 250, 255}, .12f, .05f);
            auto weg = [&](int was, float x, float gr) { fliegt(was, p, {d * (.05f + .05f * zf()) + x, .2f + .06f * zf(), .05f + .05f * zf()}, gr); };
            if (e.wert < 1.5f) weg(T_RI_SCHILD, .02f, 1.5f);
            else if (e.wert < 2.5f) weg(T_LZ_SCHULTER, .06f, 1.5f), weg(T_LZ_SCHULTER, -.04f, 1.5f);
            else if (e.wert < 3.5f) weg(T_LZ_BRUST, 0, 1.5f), weg(T_LZ_SCHULTER, .06f, 1.2f);
            else weg(T_LZ_RITTERLANZE, .03f, 1.2f), weg(T_LZ_BRUST, -.05f, 1.2f);
            static const char* const T[4] = {"KLONK! Der Schild ist weg!", "SCHEPPER! Sein Kopf sitzt verkehrt!", "KLIRR! Jetzt wackelt der Kopf!", "RUMMS! Er fliegt vom Gaul!"};
            melden(T[std::clamp(int(e.wert) - 1, 0, 3)], GOLDGELB, 130);
            if (e.nach.x > .5f && w.spielerzahl() > 1) jubelnAlle(w);
            return true;
        }
        case EA::LzFast:
            lzJubel = std::max(lzJubel, .4f);
            plus(FA::Ring, o, 2.8f, 2.2f, 16, stahl);
            melden(e.wert > .6f ? "Ganz knapp! Mehr Ringe, mehr Schwung!" : w.spielerzahl() > 1 ? "Sammelt Ringe und stoßt alle zusammen!" : "Sammle Ringe und stoß im richtigen Moment!", WHITE, 140);
            return true;
        case EA::LzWende:
            ringsum(FA::Staub, o, .2f, 8, .9f, 30, sand, .08f, .03f);
            return true;
        case EA::LzFertig:
            lzJubel = 2.f, jubelnAlle(w);
            return true;
        default:
            return false;
    }
}
