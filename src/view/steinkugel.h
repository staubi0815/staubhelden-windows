// 4-1 „Die Steinkugel": die riesige Kugel, alles, was im Weg steht, und die Kamera von hinten. Nur für view.cpp
static const Color SK_GOLD{255, 216, 96, 255}, SK_STAUB{214, 206, 222, 255}, SK_RAND{236, 226, 208, 255};
static Dreh3 skRolle;
static V2 skOrt;
static int skPlatz(const Welt& w) {  // Nummer des Kampfplatzes mit der Kugel
    for (int i = 0; i < int(w.plan.kampf.size()); i++)
        if (w.plan.kampf[size_t(i)].spiel == SA::Kugel) return i;
    return -1;
}
// So hoch stehen die Helden über dem Boden. Nur der Abstand zur Kugel zählt, dadurch steigen alle im Bogen auf und ab
static float skDeck(const Welt& w, int i) {
    const auto& s = w.steinkugel;
    if (!s.da || s.platzt) return 0;
    const float l = laenge(w.sp[i].pos - s.pos), weit = s.r + 4;
    if (l < s.r * .98f) return w.skHoehe(w.sp[i].pos - s.pos) - .06f;
    const float f = std::clamp((weit - l) / (weit - s.r * .98f), 0.f, 1.f);
    return s.r * 1.19f * f * f * (3 - 2 * f);
}
static bool skBlase(const Welt& w, int i) {
    return w.steinkugel.da && w.spiel.art == SA::Kugel && w.steinkugel.reiter[size_t(i)].faellt > 0;
}
static void skKamera(const Welt& w, V2& ziel, float& weit, float& schwenk, float& hoch) {
    const auto& s = w.steinkugel;
    if (!s.da) return;
    if (s.fertig) {  // zum Kegeln wieder von der Seite, dann stimmt danach auch der Stick
        const float da = std::min(1.f, s.fertig / float(SK_KRUMM));
        ziel = s.pos + V2{7.5f * (1 - da), 1.5f}, weit = 41 - 6 * da, hoch = s.platzt ? 2.4f : 5.f;
        return;
    }
    schwenk = 1, weit = 27 + 2.2f * s.r, hoch = s.r * 1.75f;  // was in ihr steckt, kommt von unten herauf: Dort muss Platz sein
    ziel = {s.pos.x + 1.5f + std::clamp(s.v.x, 0.f, 5.f) * .3f, w.feldMitte().z + (s.pos.z - w.feldMitte().z) * .55f};
}
static int skWas(const SkDing& d) { return int(fabsf(d.pos.x * 1.7f + d.pos.z * 2.3f)) % 3; }  // Schild, Helm oder Hellebarden
// Eine Reihe Wachen versperrt den Gang. Sie tippeln mit, wenn die Kugel schwenkt, und stehen darum genau so vor ihr, wie ihre Sachen gleich in ihr stecken
static void skWachen(const Welt& w) {
    const auto& s = w.steinkugel;
    const float T = w.takt, m = w.feldMitte().z;
    static std::map<const SkDing*, float> stand;  // letzte Stelle, damit man sieht, wer gerade läuft
    if (w.takt % 600 == 0) stand.clear();
    int nr = 0;
    for (auto& d : s.dinge) {
        nr++;
        if (d.art != SkArt::Teil || d.steckt || d.weg) continue;
        const float x = d.pos.x - PI * s.r, ab = x - s.pos.x;
        if (ab < 0 || ab > 55) continue;
        const float q = w.skTeilOrt(d).z, f = std::clamp((ab - 4) / 14, 0.f, 1.f), weit = f * f * (3 - 2 * f);
        float z = (s.pos.z + q) * (1 - weit) + (m + d.pos.z) * weit;
        for (auto& k : s.dinge)  // nicht mitten in einer Säule
            if (k.art == SkArt::Saeule && !k.weg && fabsf(k.pos.x - x) < 1.8f && fabsf(k.pos.z - z) < SK_SAEULE + .7f) z = k.pos.z + (z > k.pos.z ? 1.f : -1.f) * (SK_SAEULE + .7f);
        z = std::clamp(z, m - SK_BREIT / 2 + .6f, m + SK_BREIT / 2 - .6f);
        const float hoch = 2.6f, reicht = sqrtf(std::max(.6f, 2 * s.r * hoch - hoch * hoch - q * q)), um = std::clamp((reicht - ab) / reicht, 0.f, 1.f);
        auto [alt, neu] = stand.try_emplace(&d, z);
        const float geht = std::min(1.f, fabsf(z - alt->second) * 30);
        alt->second = z;
        const float angst = std::clamp((15 - ab) / 9, 0.f, 1.f);
        guckguckLage({x + .4f * um, z}, .1f * geht * fabsf(sinf(T * .4f + nr)), -PI / 2, angst * (.6f + .4f * sinf(T * .6f + nr * 2)), -1.45f * um,
                     (1 - um) * (.1f * geht * sinf(T * .4f + nr) + .05f * angst * sinf(T * .9f + nr)), {WHITE, 0}, 1.6f * (1 - .25f * um));
    }
}
static void skBild(const Welt& w) {
    const int platz = skPlatz(w);
    if (platz < 0 || w.kampfZahl > platz) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    const auto& s = w.steinkugel;
    const float T = w.takt;
    if (!s.da) {  // sie wartet schon
        const float r = Welt::skGross(w.spielerzahl());
        if (w.kampf < platz || w.wellenPause > 0) stelle(T_SK_KUGEL, {f.a.x + SK_AB, f.mitte().z}, r, 0, r);
        return;
    }
    if (!s.platzt) {
        const float bebt = s.fertig > SK_KRUMM - 25 ? .07f * sinf(T * 1.9f) * (s.fertig - SK_KRUMM + 25) / 25 : 0;
        auto& l = stelle(T_SK_KUGEL, s.pos + V2{bebt, 0}, s.r, 0, s.r, 0, WHITE, std::max(0.f, .02f * (s.fertig - SK_KRUMM + 25)));
        gedreht(l, skRolle);
    }
    skWachen(w);
    const float ueber = 2 * s.r, m = w.feldMitte().z;
    int nr = 0;
    for (auto& d : s.dinge) {
        nr++;
        const float ab = d.pos.x - s.pos.x;
        if (ab < -14 || ab > 70) continue;
        const float tief = s.fertig ? 0 : 2.2f * std::max(0.f, -ab - s.r * .8f);  // was hinter ihr liegt, versinkt, sonst steht es vor der Kamera
        switch (d.art) {
            case SkArt::Teil: {
                const float dreht = w.skDreht(d);
                if (d.weg || s.platzt || fabsf(dreht) > 1.65f + PI) break;
                if (!d.steckt) break;  // so lange steht die Wache noch, siehe skWachen
                const float qz = w.skTeilOrt(d).z / s.r, quer = sqrtf(1 - qz * qz), gr = std::clamp((1.65f - dreht) / .25f, 0.f, 1.f);
                const Vector3 n{quer * sinf(dreht), quer * cosf(dreht), qz};
                // Ein Riss im Stein, und darin steckt es. Nichts blinkt: Dass man darüber springt, sieht man
                gedreht(stelle(T_SK_LOCH, s.pos + V2{n.x, n.z} * s.r, s.r + n.y * s.r - .03f, 0, SK_TEIL * .78f * gr, 0, {132, 122, 160, 255}, .6f), aufrecht(n));
                static const int DING[3] = {T_SK_SCHILD, T_SK_HELM, T_SK_HELLEBARDEN};
                gedreht(stelle(DING[skWas(d)], s.pos + V2{n.x, n.z} * s.r, s.r + n.y * s.r, 0, 1.28f * gr), aufrecht(n).mal(drehUm({0, 1, 0}, -PI / 2)));
                break;
            }
            case SkArt::Saeule: {
                const float t = float(d.t), faellt = d.weg ? std::min(1.f, t / 34) : 0;  // kippt den Gang entlang um
                if (d.weg && t > 46) break;
                auto& l = stelle(T_SK_SAEULE, d.pos, -tief, PI / 2, 1, 1.5f * faellt * faellt, SK_STAUB, d.weg && t > 34 ? (t - 34) / 14 : 0);
                l.form[0] = l.form[2] = SK_SAEULE, l.form[1] = ueber + 1.2f;
                break;
            }
            case SkArt::Topfling:
                if ((d.weg && d.t > 40) || s.fertig > SK_KRUMM + 30) break;
                if (d.weg) {
                    stelle(T_TOPFLING, d.pos, .02f, PI / 2 + nr, 1.3f, 0, SK_STAUB, d.t / 60.f).form[1] = .1f;
                    break;
                }
                topflingLage(d.pos, d.rennt ? PI / 2 : -PI / 2, T * (d.rennt ? .5f : .1f) + nr, d.rennt ? 1.6f : .3f, 1, 0);
                break;
            case SkArt::Note: {
                if (d.weg && d.t > 12) break;
                const float gr = d.weg ? 1 + d.t * .06f : 1;
                stelle(T_SK_NOTE, d.pos, ueber + .7f + .12f * sinf(T * .1f + nr) + (d.weg ? d.t * .14f : 0), -PI / 2 + .5f * sinf(T * .05f + nr), 1.25f * gr, 0, WHITE,
                       d.weg ? d.t / 12.f : 0);
                break;
            }
            case SkArt::Kegel: {
                if (!d.weg) {  // sie zittern, wenn die Kugel kommt
                    const float angst = std::clamp((16 - ab) / 10, 0.f, 1.f);
                    guckguckLage(d.pos, 0, -PI / 2, .25f * angst * (.5f + .5f * sinf(T * .7f + nr * 2)), 0, .09f * angst * sinf(T * .9f + nr));
                    break;
                }
                const float t = float(d.t);
                if (t > 58) break;
                const V2 weg = norm(V2{1.3f, (d.pos.z - m) * .35f + .5f * sinf(nr * 2.4f)});
                guckguckLage(d.pos + weg * (t * .13f), std::max(0.f, .17f * t - .0036f * t * t), -PI / 2 + t * .15f, 1, t * .16f, t * .1f, {SK_STAUB, t > 44 ? (t - 44) / 14 : 0});
                break;
            }
        }
    }
}
static void skBoden(const Welt& w) {
    const auto& s = w.steinkugel;
    if (!s.da || w.spiel.art != SA::Kugel) return;
    if (!s.platzt) kreis(s.pos, .05f, s.r * .95f, {40, 30, 62, 120}, s.r * .3f, .7f);
    if (s.fertig || s.platzt) return;
    const auto& f = w.feldMitte();
    for (int q = 1; q <= w.teile(); q++) {  // die Tore: goldene Streifen am Boden
        const float x = f.x - w.feldHalb().x + SK_AB + q * SK_RUNDE;
        if (x > s.pos.x - 8 && x < s.pos.x + 50)
            viereck({x - .25f, f.z - SK_BREIT / 2}, {x + .25f, f.z - SK_BREIT / 2}, {x + .25f, f.z + SK_BREIT / 2}, {x - .25f, f.z + SK_BREIT / 2}, .05f, {255, 216, 96, 210});
    }
    for (auto& d : s.dinge) {
        const float ab = d.pos.x - s.pos.x;
        if (d.weg || ab < -4 || ab > 40) continue;
        if (d.art == SkArt::Saeule) kreis(d.pos, .06f, SK_SAEULE + .7f + .1f * sinf(w.takt * .2f), {255, 110, 80, 200}, .2f, .3f);
        if (d.art == SkArt::Note) kreis(d.pos, .06f, .45f, {255, 216, 96, 130}, .12f, .4f);
    }
}
static void skTakt(const Welt& w) {
    const auto& s = w.steinkugel;
    if (!s.da) {
        skRolle = {}, skOrt = {};
        return;
    }
    if (skOrt.x == 0) skOrt = s.pos;
    V2 d = s.pos - skOrt;
    skOrt = s.pos, d.z *= SK_SEITE;  // seitwärts rutscht sie mehr, als sie rollt: So bleibt lesbar, was in ihr steckt
    if (const float l = laenge(d); l > .0001f && l < 2) skRolle = drehUm({d.z / l, 0, -d.x / l}, l / s.r).mal(skRolle);
    if (s.fertig == SK_KRUMM + 30)  // die übrigen Töpflinge laufen davon
        for (auto& q : s.dinge)
            if (q.art == SkArt::Topfling && !q.weg) ringsum(FA::Staub, q.pos, .4f, 6, .8f, 26, {206, 176, 246, 255}, .05f, .03f);
    if (s.platzt) return;
    const float v = laenge(s.v);
    if (v > .8f && w.takt % 3 == 0)
        plus(FA::Staub, s.pos + V2{-.6f, zf() * 2.4f - 1.2f}, .15f, .5f + .12f * v, 26, SK_STAUB, {-.01f, .012f, 0}, zf() * 360);
    if (v > 2 && w.takt % 50 == 0) wackel = std::max(wackel, .035f * v / 5);
    for (auto& q : s.dinge) {
        if (!q.weg) continue;
        if (q.art == SkArt::Kegel && q.t == 56) {
            const V2 o = q.pos + V2{7, 0};
            ringsum(FA::Staub, o, .4f, 7, .8f, 26, SK_STAUB, .05f, .03f);
        }
        if (q.art == SkArt::Saeule && q.t == 34)
            for (int k = 0; k < 9; k++) ringsum(FA::Staub, q.pos + V2{1.f + k * 1.f, 0}, .5f, 4, .9f, 30, SK_STAUB, .05f, .03f);
    }
}
static void skHilfe(const Welt& w);
static void skZeichen(const Welt& w) {
    skHilfe(w);
    const auto& s = w.steinkugel;
    if (!s.da || w.wellenPause > 0 || w.spiel.art != SA::Kugel || s.fertig > 40 || (bannerZeit > 0 && bannerOben)) return;
    const float X = 440, Y = 76, B = 400, H = 20;  // der Weg mit den drei Toren
    const float ab = w.feldMitte().x - w.feldHalb().x + SK_AB, wo = std::clamp((s.pos.x - ab) / (float(w.teile()) * SK_RUNDE), 0.f, 1.f);
    DrawRectangleRounded({X - 6, Y - 6, B + 12, H + 12}, 1, 8, {40, 30, 62, 225});
    DrawRectangleRounded({X, Y, B, H}, 1, 8, {92, 76, 122, 255});
    if (wo > .03f) DrawRectangleRounded({X, Y, std::max(H, B * wo), H}, 1, 8, SK_GOLD);
    for (int q = 1; q < w.teile(); q++) DrawRectangleRec({X + B * float(q) / float(w.teile()) - 2, Y - 3, 4, H + 6}, {40, 30, 62, 255});
    DrawCircleV({X + B * wo, Y + H / 2}, 19, {40, 30, 62, 255});
    DrawCircleV({X + B * wo, Y + H / 2}, 15, {206, 200, 222, 255});
    const float a = s.weg / s.r;
    DrawCircleV({X + B * wo + 8 * cosf(a), Y + H / 2 + 8 * sinf(a)}, 4, {126, 98, 190, 255});
    DrawTexturePro(tWelt, wfeld(1), {X + B + 22, Y - 11, 42, 42}, {}, 0, WHITE);
    viewText(TextFormat("%d", s.noten), X + B + 70, Y - 8, 34, WHITE, 0);
}
// Weit unten rudert er mit den Armen: 0 gar nicht, 1 gleich fällt er
static float skRudert(const Welt& w, int i) {
    const auto& s = w.steinkugel;
    if (!s.da || s.fertig || s.alle || w.spiel.art != SA::Kugel || w.spiel.t <= 0 || s.reiter[size_t(i)].faellt || w.sp[i].z == SZ::Luft) return 0;
    return std::clamp((w.skTief(i) - .55f) / .45f, 0.f, 1.f);
}
// Der goldene Ring: Oben ist es flach. Steht jemand weit unten, sieht man auch, wo Schluss ist
static void skRing(const Welt& w) {
    const auto& s = w.steinkugel;
    if (!s.da || s.platzt || s.fertig || w.spiel.art != SA::Kugel || w.wellenPause > 0) return;
    float raus = 0;
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv) raus = std::max(raus, skRudert(w, i));
    const float r = w.skRuhe() + .5f;
    kreis(s.pos, w.skHoehe({r, 0}) + .06f, r, {255, 216, 96, 235}, .15f);
    if (raus > 0) kreis(s.pos, w.skHoehe({w.skKante(), 0}), w.skKante() + .3f, sigHell(SIG_ROT, .9f * raus), .16f, 0);  // dort unten ist Schluss
}
// Weit unten zeigt ein Pfeil über dem Kopf, wo es wieder hinaufgeht. Rot, wenn er gleich fällt
static void skHilfe(const Welt& w) {
    const auto& s = w.steinkugel;
    static int ruht = 0;  // sie bleibt liegen, bis einer der Menschen läuft: Dann wippt über ihm der Stick
    ruht = w.spiel.t > 0 && !s.fertig && !s.alle && laenge(s.v) < .5f && !w.mitgemacht() ? std::min(ruht + 1, 999) : 0;
    for (int i = 0; i < 4 && ruht > 60; i++)
        if (w.sp[i].aktiv && !w.sp[i].computer && viewArt[i] && !s.reiter[size_t(i)].faellt) {
            const Vector2 m = bildOrt({w.sp[i].pos.x, skDeck(w, i) + 2.9f, w.sp[i].pos.z}, kam);
            const float x = std::clamp(m.x, 40.f, 1240.f), y = std::clamp(m.y - 20, 130.f, 640.f);
            DrawCircleV({x, y}, 30, {40, 30, 62, 235});
            stickBild(x, y, 17, float(w.takt) / 60);
        }
    for (int i = 0; i < 4; i++) {
        const float an = std::min(1.f, 3 * skRudert(w, i));
        if (!w.sp[i].aktiv || !viewArt[i] || an <= 0) continue;
        const V2 o = s.reiter[size_t(i)].o, hin = norm(o) * -1.f;
        const float y3 = skDeck(w, i) + 2.7f;
        const Vector2 m = bildOrt({w.sp[i].pos.x, y3, w.sp[i].pos.z}, kam), z = bildOrt({w.sp[i].pos.x + hin.x, y3 + .5f, w.sp[i].pos.z + hin.z}, kam);
        const float lang = std::max(1.f, hypotf(z.x - m.x, z.y - m.y)), rx = (z.x - m.x) / lang, ry = (z.y - m.y) / lang, vor = 8 + 7 * sinf(w.takt * .35f);
        const Vector2 mi{std::clamp(m.x + rx * (46 + vor), 40.f, 1240.f), std::clamp(m.y - 14 + ry * (46 + vor), 130.f, 640.f)};
        for (float g : {24.f, 17.f}) {
            const Vector2 sp{mi.x + rx * g * 1.3f, mi.y + ry * g * 1.3f}, li{mi.x + ry * g, mi.y - rx * g}, re{mi.x - ry * g, mi.y + rx * g};
            const Color c = g > 20 ? Color{40, 30, 62, (unsigned char)(235 * an)} : mitA(s.reiter[size_t(i)].kippt ? SIG_ROT : WHITE, an);
            DrawTriangle(sp, li, re, c), DrawLineEx({mi.x - rx * (g + 6), mi.y - ry * (g + 6)}, {mi.x + rx * 2, mi.y + ry * 2}, g * .8f, c);
        }
    }
}
static void skZeile(const Welt& w) {
    const auto& s = w.steinkugel;
    // Unterwegs steht hier nichts: Was kommt, sieht man an der Kugel selbst
    viewText(s.platzt      ? "Krümel! Nur noch Krümel!"
             : s.fertig    ? (s.kegel > 9 ? "Alle umgekegelt!" : s.kegel ? "Rumms!" : "Achtung, Kegel!")
             : s.alle      ? (w.spielerzahl() > 1 ? "Zu viele sind unten! Noch einmal von hier" : "Hoppla! Noch einmal von hier")
             : w.wellenPause > 0 ? "Alle hinauf auf die Kugel!"
             : w.spiel.t < 240     ? "Bleibt oben!"
                                   : "",
             640, 8, 30, WHITE, 1);
}
static bool skEreignis(const Welt& w, const Ereignis& e) {
    const auto& s = w.steinkugel;
    const V2 o = e.pos;
    const float oben = 2 * s.r;
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    switch (e.art) {
        case EA::SpielRunde:
            if (w.spiel.art != SA::Kugel) return false;
            if (e.wert > 1.5f) melden(int(e.wert) < w.teile() ? "Wieder ein Tor geschafft!" : "Das letzte Stück! Dann kommen die Kegel", SK_GOLD, 170);
            break;
        case EA::SkFaellt:
            sagt("Huch!", o, {190, 230, 255, 255});
            break;
        case EA::SkZurueck:
            plus(FA::Ring, o, oben + .5f, 2, 18, {190, 230, 255, 255});
            ringsum(FA::Stern, o, oben + .8f, 5, .35f, 26, WHITE, .06f, .05f);
            break;
        case EA::SkAlle:
            wackel = std::max(wackel, .3f);
            break;
        case EA::SkBalken:
            break;  // man sieht es an der Kugel
        case EA::SkWache: {  // die Wachen gehen zu Staub, ihre Sachen nimmt die Kugel mit
            wackel = std::max(wackel, .16f);
            for (auto& d : s.dinge)
                if (d.art == SkArt::Teil && fabsf(d.pos.x - PI * s.r - o.x) < .1f) ringsum(FA::Staub, {o.x, s.pos.z + w.skTeilOrt(d).z}, .4f, 5, .8f, 28, {206, 176, 246, 255}, .06f, .05f);
            static const char* RUFT[5] = {"He, mein Schild!", "Mein Helm!", "Halt! Hoppla …", "Uff!", "Die Hellebarde!"};
            sagt(RUFT[int(fabsf(o.x)) % 5], {o.x - s.r, o.z + s.r * .7f}, {206, 176, 246, 255});
            break;
        }
        case EA::SkBumm:
            ringsum(FA::Stern, o, oben + 1, 6, .4f, 26, WHITE, .07f, .07f);
            sagt("Gestolpert!", o, {255, 206, 170, 255});
            wackel = std::max(wackel, .25f);
            break;
        case EA::SkAlleDrueber:
            if (w.spielerzahl() > 1) sagt("Alle drüber!", s.pos + V2{5, 0}, SK_GOLD);
            for (int i = 0; i < 4; i++)
                if (w.sp[i].aktiv) ringsum(FA::Funke, w.sp[i].pos, oben + 1, 6, .4f, 26, SK_GOLD, .05f, .05f);
            break;
        case EA::SkRums:
            wackel = std::max(wackel, e.wert > .5f ? .7f : .35f);
            ringsum(FA::Staub, o, .4f, 10, 1.f, 30, SK_STAUB, .07f, .05f);
            if (e.wert > .5f) sagt("Rums!", s.pos, {255, 206, 170, 255});
            break;
        case EA::SkPlatt:
            ringsum(FA::Staub, o, .2f, 8, .8f, 28, {206, 176, 246, 255}, .07f, .03f);
            plus(FA::Ring, o, .1f, 2.4f, 16, WHITE);
            sagt("Platt!", o, {206, 176, 246, 255});
            break;
        case EA::SkNote:
            ringsum(FA::Funke, o, oben + 1.2f, 8, .4f, 26, SK_GOLD, .06f, .05f);
            break;
        case EA::SkZiel:
            break;
        case EA::SkKegel:
            wackel = std::max(wackel, .3f);
            ringsum(FA::Stern, o, 1.f, 5, .4f, 26, WHITE, .1f, .08f);
            if (e.wert > 9.5f && e.wert < 10.5f) sagt("Alle umgekegelt!", o, SK_GOLD);
            break;
        case EA::SkPlatzt:
            wackel = 1;
            for (int k = 0; k < 4; k++) plus(FA::Ring, o, .2f, 5.f + 4 * k, 26 + 8.f * k, SK_GOLD);
            for (int k = 0; k < 90; k++) {  // die ganze Kugel wird zu Brocken und Staub
                const float h = 1 - 2 * (k + .5f) / 90, a = k * 2.39996f, q = sqrtf(1 - h * h) * (.55f + .45f * zf());
                const V2 n{cosf(a) * q, sinf(a) * q};
                plus(FA::Staub, o + n * s.r, s.r * (1 + h * .9f), k % 3 ? 1.3f : .7f, 44 + 20 * zf(), k % 3 ? SK_STAUB : k % 2 ? Color{146, 140, 170, 255} : Color{126, 98, 190, 255},
                     {n.x * .09f, .02f + .05f * zf(), n.z * .09f}, zf() * 360);
            }
            break;
        default:
            return false;
    }
    return true;
}
