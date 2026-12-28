// Staubbande: Topfling, Trommelmaus, Flatterling, Pustepilz und Sockenpaar. Wird nur von view.cpp eingebunden.
static Vorstellung vorstellung(int art) {
    switch (Art(art)) {
        case Art::Topfling:
            return {"Ein Topfling!", "Von vorn prallt alles ab. Lauft um ihn herum!"};
        case Art::Guckguck:
            return {"Eine Guckguck-Rüstung!", "Hinschauen hält sie kurz auf. Haut sie von hinten!"};
        case Art::Trommelmaus:
            return {"Eine Trommelmaus!", "Ihr Trommeln macht alle schneller. Schnappt sie zuerst!"};
        case Art::Flatterling:
            return {"Flatterlinge!", "Raus aus dem roten Kreis! Danach sitzen sie am Boden."};
        case Art::Pustepilz:
            return {"Pustepilze!", "Schießt sie wie einen Ball in die anderen!"};
        case Art::Robbe:
            return {"Rutschrobben!", "Sie sausen geradeaus. Lockt sie gegen einen Eisfels!"};
        case Art::Wicht:
            return {"Schneewichte!", "Haut unten drauf! Ein voller Schlag wirft alle um."};
        case Art::Socke:
            return {"Ein Sockenpaar!", "Schnell beide schaffen, sonst helfen sie sich auf!"};
        case Art::Krabbe:
            return {"Schnappkrabben!", "Hält dich eine fest: schnell A! Oder ein Freund haut drauf."};
        case Art::Buddler:
            return {"Buddler!", "Bleibt nicht stehen, wenn der Sandhügel bebt!"};
        case Art::Murmel:
            return {"Eine Magmurmel!", "Sie zerplatzt in kleine. Fegt sie weg, bevor sie wieder kleben!"};
        case Art::Kaefer:
            return {"Glutkäfer!", "Glüht einer, dann Abstand! Ist er schwarz, haut drauf."};
        case Art::Skorpion:
            return {"Rollskorpione!", "Schwanz hoch? Zur Seite! Dann klemmt der Stachel fest."};
        case Art::Loewe:
            return {"Ein Ameisenlöwe!", "Hauen nützt nichts. Heb seinen Sandball auf und wirf ihn hinein!"};
        case Art::Mumie:
            return {"Wickelmumien!", "Von vorn zu dick eingepackt. Lauft nach hinten, haltet Y und zieht am Band!"};
        case Art::Knoten:
            return {"Knotenschlange!", "Wen sie jagt, der läuft im Kreis. Kreuzt sie sich selbst, ist sie verknotet: draufhauen!"};
        case Art::Kroete:
            return {"Zungenkröten!", "Backen dick? Geht zur Seite! Erwischt die Zunge einen Gegner, ist sie kugelrund: draufhauen!"};
        case Art::Schwarm:
            return {"Fledermausschwärme!", "Jeder Hieb geht hindurch. Schlagt einen Kristall an, dann plumpsen sie herunter: draufhauen!"};
        case Art::Schnecke:
            return {"Tropfsteinschnecken!", "Läuft euch ein Schatten nach? Lauft weg! Steckt sie kopfüber fest: draufhauen!"};
        case Art::Spinne:
            return {"Ballonspinnen!", "Sie hängen hoch am Ballon. Schießt, oder springt und schlagt zu: Dann plumpsen sie herunter!"};
        case Art::Hagelritter:
            return {"Hagelritter!", "Alles prallt ab! Schlagt ihm sein eigenes Hagelkorn zurück, dann ist der Panzer weg: draufhauen!"};
        case Art::Papierdrache:
            return {"Papierdrachen!", "Zu hoch für jeden Schlag! Einer hält die Schnur mit Y fest. Hängt er unten: draufhauen!"};
        case Art::Igel:
            return {"Kristalligel!", "Von außen piekst er nur! Springt über die Stacheln. Danach ist er nackt: draufhauen!"};
        case Art::Maulwurf:
            return {"Karrenmaulwürfe!", "Von vorn prallt alles ab! Rennt einer los: zur Seite. Kippt die Karre um: draufhauen!"};
        case Art::Nebelgeist:
            return {"Nebelgeister!", "Nur im Licht könnt ihr sie treffen!"};
        case Art::Kroko:
            return {"Stammkrokodile!", "Hat es zugeschnappt, hält einer mit Y das Maul zu. Die anderen hauen drauf!"};
        case Art::Lunte:
            return {"Bombenträger!", "Haut sie weg, dann knallt es bei ihren Freunden!"};
        case Art::Kipp:
            return {"Ein Kippstein!", "Lasst ihn umfallen und springt ihm auf den Rücken!"};
        default:
            return {"", ""};
    }
}
static const Color ANFEUERN{255, 196, 90, 255}, EIGEN{255, 214, 84, 255};
struct Toenung {
    Color c;
    float s;
};
static Toenung toenung(const Gegner& g) {  // Treffer, Ansage, Feuer, Eis
    bool ans = g.z == GZ::Ansage && !g.gekickt && g.dauer - g.t < 14 && g.eis <= 0;
    if (g.blitz > 0) return {WHITE, .8f * g.blitz / 8};
    if (ans) return {{255, 110, 80, 255}, .35f};
    if (g.eis > 0) return {{130, 200, 255, 255}, .68f};
    if (g.brand > 0) return {{255, 130, 50, 255}, .22f};
    if (g.frost > 0) return {{130, 200, 255, 255}, .35f};
    return {WHITE, 0};
}
static Lage& topflingLage(V2 p, float dreh, float takt, float schwung, float deckel, float vor, Toenung t = {WHITE, 0},
                          float s = 1.12f) {  // deckel: 1 davor, 0 heruntergeklappt
    V2 e{sinf(dreh), cosf(dreh)}, q{e.z, -e.x};
    float hub = schwung * .07f * fabsf(sinf(takt));
    auto& d = stelle(T_TOPFLING_DECKEL, p + e * ((.52f + vor) * s) + q * (.5f * (1 - deckel) * s),
                     (.2f + .37f * deckel) * s + hub, dreh + .5f * (1 - deckel), s, -1.15f * (1 - deckel), t.c, t.s);
    d.form[3] = schwung * .1f * sinf(takt);
    auto& l = stelle(T_TOPFLING, p, hub, dreh, s, 0, t.c, t.s);
    l.form[3] = schwung * .13f * sinf(takt);
    return l;
}
static Lage& flatterlingLage(V2 p, float y, float dreh, float schlag, float kipp, Toenung t = {WHITE, 0},
                             float s = 1.15f) {
    V2 e{sinf(dreh), cosf(dreh)}, q{e.z, -e.x};
    for (int k : {1, -1}) {  // zwei gleiche Flügel, einer davon umgedreht
        auto& f = stelle(T_FLATTERLING_FLUEGEL, p + q * (k * .28f * s) - e * .05f, y + .03f, k > 0 ? dreh : dreh + PI,
                         s, k * kipp, t.c, t.s);
        f.form[3] = schlag;
    }
    return stelle(T_FLATTERLING, p, y, dreh, s, kipp, t.c, t.s);
}
static void guckguckLage(V2 p, float y, float dreh, float visier, float kipp, float quer, Toenung t = {WHITE, 0},
                         float s = 1.12f) {  // visier: 0 zu, 1 ganz offen
    auto& l = stelle(T_GUCKGUCK, p, y, dreh, s, kipp, t.c, t.s);
    l.form[3] = quer;
    // Das Visier dreht sich um die Schrauben am Helm, der Helm kippt mit dem Körper
    const float h = 1.36f * s;
    V2 e{sinf(dreh), cosf(dreh)}, q{e.z, -e.x};
    auto& v = stelle(T_GUCKGUCK_VISIER, p + e * (h * sinf(kipp)) - q * (h * sinf(quer)), y + h * cosf(kipp) * cosf(quer),
                     dreh, s, kipp - 1.2f * visier, t.c, t.s);
    v.form[3] = quer;
}
static void bandeBild(const Welt& w, int i) {
    auto& g = w.ge[i];
    float dreh = atan2f(g.blick.x, g.blick.z), t = schritt[4 + i] * .5f + i, T = w.takt;
    auto ton = toenung(g);
    const bool laeuft = rennt(g) && g.eis <= 0, wirr = g.z == GZ::Betaeubt;
    const float an = g.z == GZ::Ansage ? std::min(1.f, float(g.t) / g.dauer) : 0,
                da = entsteht(g) ? std::min(1.f, .25f + g.t / 45.f) : 1;
    auto gross = [&](Lage& l, float s) { l.skal *= da * s; };
    const float ruck = g.blitz > 0 ? 1 + .13f * sinf(g.blitz * .39f) : 1;
    switch (g.art) {
        case Art::Topfling: {
            static float deckel[MAX_GEGNER];
            float will = ungedeckt(g) || entsteht(g) ? 0.f : 1.f;
            deckel[i] += (will - deckel[i]) * .22f;
            float vor = an <= 0 ? 0 : an < .85f ? -.22f * an : .35f;  // holt aus und stößt zu
            auto& l = topflingLage(g.pos, dreh, t, laeuft, deckel[i], vor, ton, 1.12f * da);
            if (g.z == GZ::Ansage) l.kipp = an < .85f ? -.2f * an : .3f;
            if (wirr) l.form[3] = .16f * sinf(g.t * .2f);
            l.form[1] = ruck * (g.z == GZ::Pause && g.dauer > 30 ? .93f + .03f * sinf(T * .25f) : 1);
            return;
        }
        case Art::Guckguck: {  // steht still da wie Zierde. Schleicht auf Zehenspitzen, dann ist das Visier offen
            static float visier[MAX_GEGNER];
            const bool steif = laeuft && g.starr > 0, offen = ungedeckt(g);
            visier[i] += ((steif ? 0.f : offen ? 1.f : .62f) - visier[i]) * (steif ? .45f : .16f);
            const float hub = laeuft && !steif ? .13f * fabsf(sinf(t * 1.4f)) : 0;
            float kipp = 0, quer = laeuft && !steif ? .13f * sinf(t * 1.4f) : 0;
            if (steif && g.lauert > 25) quer = .05f * sinf(g.lauert * .9f);  // gleich hält sie es nicht mehr aus
            if (g.z == GZ::Ansage) kipp = an < .85f ? -.26f * an : .4f;
            if (wirr || (g.z == GZ::Pause && offen)) quer = .15f * sinf(g.t * .16f);
            guckguckLage(g.pos, hub, dreh, visier[i], kipp, quer, ton, 1.12f * da * ruck);
            return;
        }
        case Art::Trommelmaus: {
            bool trommelt = laeuft && !g.bange && g.frist > 0;
            float takt = trommelt ? float((g.frist - 1) % TROMMEL_TAKT) : 0;
            auto& l = stelle(T_TROMMELMAUS, g.pos, laeuft && !trommelt && !g.bange ? .12f * fabsf(sinf(t * 1.5f)) : 0,
                             dreh, 1.15f, 0, ton.c, ton.s);
            gross(l, ruck);
            if (trommelt) {  // springt auf den Schlag in die Höhe
                l.ort[1] = std::max(0.f, .5f * sinf(takt * PI / 16)) * (takt < 16);
                l.form[1] = takt < 16 ? 1.08f : 1 - .07f * sinf((takt - 16) * .19f);
                l.form[3] = .1f * sinf(takt * .39f);
            } else if (g.bange)
                l.form[3] = .05f * sinf(T * 1.3f), l.form[1] = .84f, l.form[0] = 1.06f;
            else if (wirr)
                l.form[3] = .16f * sinf(g.t * .2f);
            return;
        }
        case Art::Flatterling: {
            static float hoch[MAX_GEGNER];
            const int flug = std::min(14, g.dauer - 6);
            float will = laeuft ? 1.5f + .16f * sinf(T * .09f + i) : .42f, kipp = 0, schlag = .55f * sinf(T * .55f + i);
            if (g.z == GZ::Ansage && g.eis <= 0) {
                bool stuerzt = g.t >= g.dauer - flug;
                will = stuerzt ? .45f : 1.5f + 1.f * an;
                kipp = stuerzt ? .8f : -.35f * an;
                if (stuerzt) schlag = .9f;
            }
            if (entsteht(g)) will = .4f + g.t / 45.f, hoch[i] = will;
            hoch[i] += (will - hoch[i]) * (g.z == GZ::Ansage ? .2f : .14f);
            if (!laeuft && g.z != GZ::Ansage && g.z != GZ::Entsteht) schlag = -.35f + .1f * sinf(T * .1f + i);
            auto& l = flatterlingLage(g.pos, hoch[i], dreh, schlag, kipp, ton, 1.15f * da * ruck);
            if (wirr || g.z == GZ::Pause) l.form[3] = .18f * sinf(T * .16f);
            return;
        }
        case Art::Pustepilz: {
            auto& l = stelle(T_PUSTEPILZ, g.pos, laeuft ? .07f * fabsf(sinf(t)) : 0, dreh, 1.12f, 0, ton.c, ton.s);
            if (const SigTon s = zielTon(w, g.pos); s.s > 0 && ton.s <= .01f) {  // gelb, und zwischendurch rot, wenn er gleich pufft
                const SigTon rot = sigKnalltTon(float(g.dauer - g.t));
                sigAn(l, g.z == GZ::Ansage && rot.s > .5f ? rot : s), l.skal *= 1.15f;
            }
            gross(l, ruck);
            if (laeuft) l.form[3] = .16f * sinf(t);
            if (g.gekickt) {  // hüpft als Kugel davon
                float f = std::min(1.f, g.t / 40.f);
                l.ort[1] = .75f * fabsf(sinf(g.t * .16f)) * (1 - f) + .02f, l.ort[3] = dreh + g.t * .5f * (1.2f - f);
                l.form[0] = l.form[2] = 1 + .4f * an * an, l.form[1] = .92f + .3f * an * an;
            } else if (g.z == GZ::Ansage) {  // holt tief Luft, wird dick und zittert
                l.form[0] = l.form[2] = 1 + .5f * an + .05f * an * sinf(T * .9f), l.form[1] = 1 + .28f * an;
                l.form[3] = .05f * an * sinf(T * 1.1f);
            } else if (wirr)
                l.form[3] = .16f * sinf(g.t * .2f);
            return;
        }
        case Art::Socke: {
            bool rot = g.paar < 0 || i < g.paar;
            float hub = laeuft ? fabsf(sinf(t * .8f)) : 0;
            auto& l = stelle(rot ? T_SOCKE_ROT : T_SOCKE_BLAU, g.pos, .3f * hub, dreh, 1.2f, 0, ton.c, ton.s);
            gross(l, ruck);
            if (g.flach) {  // liegt auf dem Rücken, beim Aufhelfen ruckelt es
                float f = std::min(1.f, g.t / 10.f), hilft = g.hilfe > 0 ? 1.f : 0.f;
                l.kipp = -1.35f * f + hilft * .22f * sinf(T * .3f), l.ort[1] = .18f;
                l.ton[0] = .72f, l.ton[1] = .62f, l.ton[2] = .84f, l.ton[3] = .4f;
                return;
            }
            l.form[1] = laeuft ? .9f + .2f * hub : 1, l.form[0] = laeuft ? 1.08f - .12f * hub : 1;
            if (g.z == GZ::Ansage) l.kipp = g.t < g.dauer - 5 ? -.4f * an : .55f;
            if (g.z == GZ::Pause && g.dauer > 30) l.kipp = .5f * std::max(0.f, 1 - g.t / 16.f);
            if (wirr) l.form[3] = .16f * sinf(g.t * .2f);
            return;
        }
        default:
            return;
    }
}
static void bandeBoden(const Welt& w) {
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = w.ge[i];
        if (!g.lebt || !imBlick(g.pos)) continue;
        if (g.munter > 0 && !g.flach)  // von der Trommel angetrieben
            kreis(g.pos, .048f, .62f + .1f * sinf(w.takt * .26f), mitA(ANFEUERN, std::min(1.f, g.munter / 20.f)), .09f,
                  .16f);
        if (g.art == Art::Flatterling && g.z != GZ::Entsteht) kreis(g.pos, .046f, .42f, {40, 30, 62, 120}, .42f, .5f);
        if (g.art != Art::Socke || !w.hatPaar(i)) continue;
        auto& p = w.ge[g.paar];
        if (i < g.paar) {  // der Wollfaden zwischen beiden
            V2 d = p.pos - g.pos, e = norm(d), q{e.z, -e.x};
            float l = laenge(d);
            const int n = std::clamp(int(l * 3), 2, 60);
            auto bei = [&](int k) { return g.pos + e * (l * k / n) + q * (.14f * sinf(k * 1.1f + w.takt * .04f)); };
            for (int k = 0; k < n; k++)
                viereck(bei(k) + q * .08f, bei(k) - q * .08f, bei(k + 1) - q * .08f, bei(k + 1) + q * .08f, .05f,
                        k % 2 ? Color{246, 110, 110, 230} : Color{120, 170, 240, 230});
        }
        if (g.flach) {  // so weit ist die andere mit dem Aufhelfen
            kreis(g.pos, .05f, 1.05f, {214, 188, 250, 190}, .08f, .12f);
            if (g.hilfe > 0)
                kreis(g.pos, .056f, 1.05f * g.hilfe / SOCKE_HILFT[int(w.stufe)], {255, 110, 90, 235}, .14f, .3f);
        }
    }
}
// Weggeschossener Pustepilz: goldener Ring, der tut keinem Helden weh
static void eigenBild(const Gefahr& f, int takt) {
    float v = std::min(1.f, float(f.t) / f.ansage), a = std::min(1.f, f.t / 6.f);
    kreis(f.pos, .052f, f.r, mitA(EIGEN, .6f * a), .1f, .1f);
    kreis(f.pos, .054f, f.r * v, mitA(EIGEN, .5f * a), .07f, .3f);
    kreis(f.pos, .056f, f.r + .06f * sinf(takt * .5f), mitA({255, 246, 200, 255}, a), .06f, 0);
}
static bool bandeEreignis(const Welt&, const Ereignis& e) {
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    const Color ROSA{255, 170, 190, 255}, HUT{246, 140, 120, 255}, CREME{255, 240, 214, 255};
    switch (e.art) {
        case EA::Trommel:
            plus(FA::Ring, e.pos, .07f, e.wert, 30, ANFEUERN);
            plus(FA::Ring, e.pos, .08f, e.wert * .55f, 22, {255, 236, 190, 255});
            return true;
        case EA::BallTritt:
            plus(FA::Ring, e.pos, .4f, 1.1f, 12, {255, 238, 170, 255});
            if (e.nach.x > 0 && int(e.nach.x) % 5 == 0) ringsum(FA::Stern, e.pos, .8f, 10, .45f, 34, WHITE, .09f, .08f);
            return true;
        case EA::BallTippt:
            plus(FA::Staub, e.pos, .1f, .5f, 14, {236, 226, 200, 255});
            return true;
        case EA::Kick:
            sagt("Kick!", e.pos, EIGEN);
            ringsum(FA::Stern, e.pos, .6f, 7, .4f, 26, WHITE, .08f, .06f);
            plus(FA::Ring, e.pos, .3f, 1.6f, 14, EIGEN);
            return true;
        case EA::Puff:
            sagt("Puff!", e.pos, CREME);
            wackel = std::max(wackel, .22f);
            plus(FA::Ring, e.pos, .07f, e.wert * 1.15f, 18, CREME);
            ringsum(FA::Staub, e.pos, .4f, 16, 1.1f, 34, HUT, .10f, .03f);
            ringsum(FA::Staub, e.pos, .7f, 12, .9f, 40, CREME, .06f, .05f);
            ringsum(FA::Funke, e.pos, .8f, 12, .4f, 30, EIGEN, .12f, .09f);
            return true;
        case EA::GuckStarr:
            sagt("Erwischt!", e.pos, CREME);
            plus(FA::Ring, e.pos, .3f, 1.2f, 14, CREME);
            return true;
        case EA::GuckLos:
            plus(FA::Staub, e.pos, .1f, .5f, 16, {214, 206, 226, 255});
            return true;
        case EA::SockeFaellt:
            sagt("Schnell, die andere!", e.pos, EIGEN);
            ringsum(FA::Staub, e.pos, .2f, 6, .6f, 24, {214, 188, 250, 255}, .05f, .02f);
            return true;
        case EA::SockeHoch:
            sagt("Wieder da!", e.pos, ROSA);
            ringsum(FA::Funke, e.pos, .6f, 9, .4f, 26, ROSA, .06f, .07f);
            return true;
        default:
            return false;
    }
}
