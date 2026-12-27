// 4-1 „Die Steinkugel": die riesige Kugel, alles, was im Weg steht, und die Kamera von hinten. Nur für view.cpp
static const Color SK_GOLD{255, 216, 96, 255}, SK_STAUB{214, 206, 222, 255};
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
    schwenk = 1, weit = 27 + 2.2f * s.r, hoch = s.r * 1.75f;  // die Löcher kommen von unten herauf: Dort muss Platz sein
    ziel = {s.pos.x + 1.5f + std::clamp(s.v.x, 0.f, 5.f) * .3f, w.feldMitte().z + (s.pos.z - w.feldMitte().z) * .55f};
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
    const float ueber = 2 * s.r, m = w.feldMitte().z;
    int nr = 0;
    for (auto& d : s.dinge) {
        nr++;
        const float ab = d.pos.x - s.pos.x;
        if (ab < -14 || ab > 70) continue;
        const float tief = s.fertig ? 0 : 2.2f * std::max(0.f, -ab - s.r * .8f);  // was hinter ihr liegt, versinkt, sonst steht es vor der Kamera
        switch (d.art) {
            case SkArt::Loch: {  // klebt auf der Kugel und dreht sich mit ihr
                const float dreht = w.skDreht(d);
                if (d.weg || s.platzt || fabsf(dreht) > 1.6f) break;
                const float qz = w.skLochOrt(d).z / s.r, quer = sqrtf(1 - qz * qz);
                const Vector3 n{quer * sinf(dreht), quer * cosf(dreht), qz};
                float blinkt = 0;
                for (int i = 0; i < 4; i++)  // gleich tritt jemand hinein
                    if (w.sp[i].aktiv && w.skRuft(i) && fabsf(s.reiter[size_t(i)].o.z - qz * s.r) < SK_LOCH && dreht < .3f) blinkt = .3f + .3f * sinf(T * .45f);
                auto& l = stelle(T_SK_LOCH, s.pos + V2{n.x, n.z} * s.r, s.r + n.y * s.r - .02f, 0, SK_LOCH, 0, {255, 120, 84, 255}, blinkt);
                gedreht(l, aufrecht(n));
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
    skOrt = s.pos, d.z *= SK_SEITE;  // seitwärts rutscht sie mehr, als sie rollt: So bleiben die Löcher lesbar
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
static void antworte(int wer, bool gut, char taste, std::string folge, V2 ort, float hoch);  // antwort.h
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
// Der sichere Fleck oben auf der Kugel. Wird er verlassen, färbt er sich rot
static float skSicher(const Welt& w) { return w.skRuhe() + .45f; }
static void skRing(const Welt& w) {
    const auto& s = w.steinkugel;
    if (!s.da || s.platzt || s.fertig || w.spiel.art != SA::Kugel || w.wellenPause > 0) return;
    float raus = 0;
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv && !s.reiter[size_t(i)].faellt) raus = std::max(raus, std::clamp((fabsf(s.reiter[size_t(i)].o.z) - skSicher(w)) / .7f, 0.f, 1.f));
    const float r = skSicher(w) + .35f;
    kreis(s.pos, w.skHoehe({r, 0}) + .06f, r, {255, (unsigned char)(216 - 130 * raus), (unsigned char)(96 - 20 * raus), 235}, .15f);
}
// Je Spieler: wann springen, und wohin gegenhalten. Der Balken über dem Kopf zeigt, wie weit er vom sicheren Fleck weg ist
static void skHilfe(const Welt& w) {
    const auto& s = w.steinkugel;
    if (!s.da || s.fertig || s.alle || w.wellenPause > 0 || w.spiel.art != SA::Kugel || w.spiel.t <= 0) return;
    for (int i = 0; i < 4; i++) {
        const auto& r = s.reiter[size_t(i)];
        if (!w.sp[i].aktiv || !viewArt[i] || r.faellt) continue;
        const Vector2 m = bildOrt({w.sp[i].pos.x, skDeck(w, i) + 2.7f + r.hoch, w.sp[i].pos.z}, kam);
        if (w.skRuft(i) && !r.bereit && r.hoch <= 0) {
            tastenRing({m.x, std::max(170.f, m.y - 34)}, 0, viewArt[i] == 2, w.spielerzahl() > 2 ? "" : "springen!", w.takt * 2, false, 2);
            continue;
        }
        const float weg = std::clamp(r.o.z / w.skKante(), -1.f, 1.f), an = std::clamp((fabsf(r.o.z) / skSicher(w) - .95f) / .2f, 0.f, 1.f);
        if (an <= 0) continue;
        const float B = 64, y = m.y - 18, seite = weg > 0 ? -1.f : 1.f;
        const Color rot = fabsf(r.o.z) > skSicher(w) ? Color{255, 96, 76, 255} : Color{255, 200, 80, 255};
        DrawRectangleRounded({m.x - B - 5, y - 11, 2 * B + 10, 22}, 1, 8, {40, 30, 62, (unsigned char)(230 * an)});
        DrawRectangleRounded({m.x - B * .42f, y - 6, B * .84f, 12}, 1, 8, {110, 220, 130, (unsigned char)(255 * an)});
        DrawCircleV({m.x + B * weg, y}, 9, mitA(rot, an));
        const float x = m.x + seite * (B + 24 + 6 * sinf(w.takt * .35f)), g = 22;  // dorthin den Stick
        const Vector2 sp{x + seite * g, y}, o{x, y - g}, u{x, y + g};
        for (float k : {1.35f, 1.f}) {
            const Vector2 mi{x + seite * g * .35f, y};
            auto ab = [&](Vector2 q) { return Vector2{mi.x + (q.x - mi.x) * k, mi.y + (q.y - mi.y) * k}; };
            const Color c = k > 1 ? Color{40, 30, 62, (unsigned char)(235 * an)} : mitA(rot, an);
            seite > 0 ? DrawTriangle(ab(o), ab(u), ab(sp), c) : DrawTriangle(ab(sp), ab(u), ab(o), c);
        }
    }
}
static void skZeile(const Welt& w) {
    const auto& s = w.steinkugel;
    int unten = 0;
    bool loch = false, saeule = false;
    for (int i = 0; i < 4; i++) unten += w.sp[i].aktiv && s.reiter[size_t(i)].faellt > 0;
    for (auto& d : s.dinge) {
        if (d.weg) continue;
        const float ab = d.pos.x - s.pos.x;
        loch |= d.art == SkArt::Loch && w.skDreht(d) > -1.3f && w.skDreht(d) < .1f;
        saeule |= d.art == SkArt::Saeule && ab > 0 && ab < 17;
    }
    viewText(s.platzt      ? "Krümel! Nur noch Krümel!"
             : s.fertig    ? (s.kegel > 9 ? "Alle umgekegelt!" : s.kegel ? "Rumms!" : "Achtung, Kegel!")
             : s.alle      ? (w.spielerzahl() > 1 ? "Zu viele sind unten! Noch einmal von hier" : "Hoppla! Noch einmal von hier")
             : w.wellenPause > 0 ? "Alle hinauf auf die Kugel!"
             : loch        ? "Löcher! Drüberspringen: B"
             : fabsf(s.neigt) > .45f ? (s.neigt > 0 ? "Sie rollt nach links! Lauft nach rechts!" : "Sie rollt nach rechts! Lauft nach links!")
             : saeule      ? "Achtung, Kurve! Haltet dagegen!"
             : unten       ? "Die Blase bringt euch wieder hinauf!"
                           : "Bleibt oben im goldenen Ring!",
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
        case EA::SkHuepft:
            break;
        case EA::SkBereit:
            if (const int i = int(e.wert); viewArt[i]) antworte(i, true, 'B', "", o, oben + 2.6f);
            break;
        case EA::SkLandet:
            ringsum(FA::Staub, o, oben, 5, .35f, 18, SK_STAUB, .04f, .01f);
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
            break;  // über jedem Spieler steht die Taste
        case EA::SkBumm:
            ringsum(FA::Stern, o, oben + 1, 6, .4f, 26, WHITE, .07f, .07f);
            sagt("Plumps, ein Loch!", o, {255, 206, 170, 255});
            wackel = std::max(wackel, .25f);
            break;
        case EA::SkAlleDrueber:
            if (w.spielerzahl() > 1) sagt("Alle drüber!", s.pos, SK_GOLD);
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
