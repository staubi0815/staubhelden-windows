// Flüsterwald: Kobolde, Glocken, Schläfer, Flüsterblumen, Fahnen und verlaufene Leute. Wird nur von view.cpp
// eingebunden.
static bool imBlick(V2 p, float weit = 34) { return laenge(p - V2{kam.target.x, kam.target.z}) < weit; }
// ---------- Kobolde ----------
// takt: läuft weiter, schwung: 0 steht, 1 watschelt
static Lage& koboldLage(int was, V2 p, float dreh, float takt, float schwung, float s = 1, Color ton = WHITE,
                        float ts = 0) {
    auto& l = stelle(was, p, schwung * .16f * fabsf(sinf(takt)), dreh, 1.18f * s, .1f * schwung, ton, ts);
    l.form[3] = .17f * schwung * sinf(takt), l.form[1] = 1 + .02f * sinf(takt * .5f);
    return l;
}
static Lage& schlafend(V2 p, float dreh, float t) {  // eingerollt auf der Seite, der Bauch hebt und senkt sich
    auto& l = stelle(T_KOBOLD_FROH, p, .3f, dreh, 1.12f);
    l.form[3] = 1.2f, l.form[0] = 1 + .06f * sinf(t * 1.7f);
    return l;
}
static void koboldBild(const Welt& w, int i) {
    auto& g = w.ge[i];
    float dreh = atan2f(g.blick.x, g.blick.z), t = schritt[4 + i] * .55f + i;
    if (g.z == GZ::Schlaeft) {
        schlafend(g.pos, i * 1.3f, w.takt / 60.f + i);
        return;
    }
    bool ans = g.z == GZ::Ansage && g.dauer - g.t < 14 && g.eis <= 0;
    Color ton = g.blitz > 0                        ? WHITE
                : ans                              ? Color{255, 110, 80, 255}
                : g.brand && !g.frost && g.eis < 1 ? Color{255, 130, 50, 255}
                                                   : Color{130, 200, 255, 255};
    float ts = g.blitz > 0   ? .8f * g.blitz / 8
               : ans         ? .35f
               : g.eis > 0   ? .68f
               : g.brand > 0 ? .22f
               : g.frost > 0 ? .35f
                             : 0,
          s = 1 + .14f * sinf(g.blitz * .39f) * (g.blitz > 0);
    auto& l = koboldLage(T_KOBOLD, g.pos, dreh, t, g.z == GZ::Laeuft && g.eis <= 0, s, ton, ts);
    if (g.z == GZ::Entsteht) {  // springt aus dem Moos
        float f = std::min(1.f, g.t / 40.f);
        l.ort[1] += 5.f * f * (1 - f), l.skal *= .3f + .7f * f;
    } else if (g.z == GZ::Ansage) {  // holt mit dem ganzen Körper aus
        float f = std::min(1.f, float(g.t) / std::max(1, g.dauer - 5));
        l.kipp = g.t < g.dauer - 5 ? -.42f * f : .5f, l.form[1] = 1 - .1f * f;
    } else if (g.z == GZ::Pause && g.dauer == 50) {  // Haken geschlagen, jetzt streckt er die Zunge heraus
        const float f = std::min(1.f, g.t / 16.f);
        l.ort[1] += 4.4f * f * (1 - f);
        if (g.t > 16) l.form[3] = .22f * sinf(g.t * .55f), l.form[1] = 1 + .07f * fabsf(sinf(g.t * .55f));
    } else if (g.z == GZ::Pause && g.dauer > 30)
        l.kipp = .5f * std::max(0.f, 1 - g.t / 16.f);
    else if (g.z == GZ::Betaeubt)
        l.form[3] = .2f * sinf(g.t * .2f), l.form[1] = .9f;
}
// ---------- Glocken ----------
// Eine feste Glocke hängt am Stock, eine wandernde trägt ein Glockenkäfer spazieren
static void glockenBild(const Welt& w, const Ding& d) {
    V2 o = glockeOrt(d, w.takt);
    float klang = d.nr > 0 ? d.nr / 150.f : 0, schwing = .3f * klang * klang * sinf(d.nr * .55f);
    if (!d.pendelt) {
        auto& l = stelle(T_GLOCKE, o, 0, .15f * sinf(d.pos.x), 1);
        l.form[3] = schwing + .015f * sinf(w.takt * .03f + d.pos.x);
        return;
    }
    V2 r = glockeOrt(d, w.takt + 1) - o;
    static std::map<const Ding*, float> blick;
    float& b = blick[&d];
    if (laenge(r) > .004f) {  // dreht am Ende gemütlich um
        float will = atan2f(r.x, r.z), df = will - b;
        while (df > PI) df -= 2 * PI;
        while (df < -PI) df += 2 * PI;
        b += df * std::min(1.f, .12f * std::max(1, takteSeit));
    }
    auto& l = stelle(T_KAEFER, o, .05f * fabsf(sinf(w.takt * .22f)), b, .95f);
    l.form[3] = .05f * sinf(w.takt * .22f) + schwing;
}
// Kreise am Boden: hierher treten macht Lärm. Während die Glocke ausklingt, ist sie harmlos
static void waldBoden(const Welt& w) {
    for (auto& d : w.dinge) {
        if (d.art != DA::Glocke || w.kampf >= 0 || !imBlick(d.pos)) continue;
        V2 o = glockeOrt(d, w.takt);
        bool still = d.nr > 0;
        Color c = still ? Color{190, 200, 220, 110} : Color{255, 206, 80, 255};
        kreis(o, .05f, GLOCKE_R + (still ? 0 : .05f * sinf(w.takt * .09f + d.pos.x)), c, .1f, still ? .08f : .24f);
        if (d.pendelt)  // so weit wandert der Käfer
            for (V2 e : {d.pos, d.loch}) kreis(e, .045f, .34f, {255, 206, 80, 130}, .08f, .1f);
    }
    if (w.kampf >= 0 && w.fahnenZahl()) {
        bool eilig = false;
        for (int i = 0; i < 4; i++) eilig |= w.traegt(i) >= 0;
        if (eilig)
            kreis(w.plan.kampf[w.kampf].heim, .19f, 2.4f + .12f * sinf(w.takt * .12f), {255, 236, 140, 255}, .2f, .16f);
        for (int i = 0; i < w.fahnenZahl(); i++)
            if (w.fahnen[i].z == FZ::Liegt || w.fahnen[i].z == FZ::Lager)
                kreis(w.fahnen[i].pos, .055f, .85f + .06f * sinf(w.takt * .12f + i), {255, 240, 170, 230}, .1f, .14f);
    }
}
// ---------- Blumen, Wimpel, Leute ----------
static void blumeBild(V2 p, bool auf, float t, float zeit) {  // t: Takte seit dem Aufwachen
    float f = auf ? std::min(1.f, t / 18.f) : 0, wippe = auf ? .5f * expf(-t * .06f) * sinf(t * .4f) : 0;
    auto& l = stelle(auf ? T_BLUME_AUF : T_BLUME_ZU, p, 0, p.x, auf ? 1.05f + .35f * f : 1.05f);
    l.form[1] = 1 + wippe + .03f * sinf(zeit * 2 + p.x), l.form[3] = .05f * sinf(zeit * 1.3f + p.z);
    leuchte(p, auf ? 5.5f : 2.4f, auf ? .75f : .32f + .08f * sinf(zeit * 2.4f + p.x));
}
static void bewohnerBild(int was, V2 p, float dreh, float zeit, bool laeuft, bool ruft) {
    auto& l = stelle(was, p, laeuft ? .16f * fabsf(sinf(zeit * 9)) : ruft ? .12f * fabsf(sinf(zeit * 5)) : 0, dreh, 1);
    l.form[3] = laeuft ? .1f * sinf(zeit * 9) : ruft ? .12f * sinf(zeit * 5) : .02f * sinf(zeit * 1.4f + p.x);
    l.form[1] = 1 + .015f * sinf(zeit * 2.6f + p.x);
}
static int bewohnerArt(const Welt& w, const Ding& d) {
    int n = 0;
    for (auto& q : w.dinge) {
        if (&q == &d) break;
        n += q.art == DA::Bewohner;
    }
    return T_BEWOHNER + n % 3;
}
static bool krakeBewohner(const Welt& w, const Ding& d);
static bool waldDing(const Welt& w, const Ding& d) {
    float zeit = w.takt / 60.f;
    if (d.art == DA::Glocke) return glockenBild(w, d), true;
    if (d.art == DA::Schlaefer) return true;  // die Schläfer selbst sind Gegner
    if (d.art == DA::Blume) return blumeBild(d.pos, d.fertig, float(d.t), zeit), true;
    if (d.art == DA::Wimpel) {
        if (d.fertig && d.t > 34) return true;
        float f = d.fertig ? d.t / 34.f : 0;
        auto& l =
            stelle(T_WIMPEL, d.pos, 2.2f * f * f, .3f * sinf(zeit * 1.6f + d.pos.x) + 9 * f, 1.35f * (1 - .8f * f));
        l.form[3] = .05f * sinf(zeit * 2.2f + d.pos.x);
        return true;
    }
    if (d.art == DA::Bewohner) {
        if (krakeBewohner(w, d)) return true;
        bewohnerBild(bewohnerArt(w, d), d.pos, d.dreh * DEG2RAD, zeit, d.fertig && d.auf > 0, !d.fertig);
        if (!d.fertig) leuchte(d.pos, 3.4f, .4f);
        return true;
    }
    return false;
}
// ---------- Fahnen ----------
static Lage& fahneBild(V2 p, float y, float dreh, float s, float zeit, float roll = 0) {
    auto& l = stelle(T_FAHNE, p, y, dreh + .16f * sinf(zeit * 2.4f + p.z), s, 0);
    l.form[3] = roll + .02f * sinf(zeit * 3 + p.z);
    return l;
}
static void lagerBild(const Welt& w) {
    float zeit = w.takt / 60.f;
    int spieler = 0;
    for (auto& p : w.sp) spieler += p.aktiv;
    for (int k = 0; k < int(w.plan.kampf.size()); k++) {
        auto& q = w.plan.kampf[k];
        if (!q.fahnen || !imBlick(q.f.mitte(), 46)) continue;
        stelle(T_ZELT, {q.f.b.x - 3.f, q.f.a.z + 1.2f}, 0, -.35f, 1.15f);
        stelle(T_MASTPLATZ, q.heim, 0, 0, 1.55f);
        if (k == w.kampf) continue;
        int n = std::min(q.fahnen, 1 + spieler);
        for (int i = 0; i < n; i++)
            fahneBild((k < w.kampfZahl ? q.heim : q.lager) + V2{0, (i - (n - 1) * .5f) * 1.5f}, .1f, 0, 1, zeit);
    }
    for (int i = 0; i < w.fahnenZahl(); i++) {
        auto& f = w.fahnen[i];
        if (f.z == FZ::Lager)
            fahneBild(f.pos, 0, 0, 1, zeit);
        else if (f.z == FZ::Daheim)
            fahneBild(f.pos, .15f + 1.6f * expf(-f.t * .1f), 0, 1, zeit);
        else if (f.z == FZ::Liegt)
            fahneBild(f.pos, .12f, 0, .95f, zeit, 1.15f * std::min(1.f, f.t / 12.f));
        else if (f.z == FZ::Held) {  // auf dem Rücken, damit man die Waffe noch sieht
            auto& p = w.sp[f.wer];
            fahneBild(p.pos - p.blick * .32f, .35f, 0, .92f, zeit * 1.8f, .1f);
        } else
            fahneBild(w.ge[f.wer].pos - w.ge[f.wer].blick * .25f, .25f, 0, .85f, zeit * 2.2f, .16f * sinf(zeit * 9));
    }
}
// ---------- Zeichen über dem Bild ----------
static void marke(V2 p, float hoch, int bild, Color rand, float zappel) {  // bleibt am Bildrand stehen
    Vector2 m = bildOrt({p.x, hoch, p.z}, kam);
    float x = std::clamp(m.x, 50.f, 1230.f), y = std::clamp(m.y - 14, 130.f, 590.f) + 6 * sinf(zappel);
    DrawCircleV({x, y}, 27, rand);
    DrawCircleV({x, y}, 23, {52, 42, 92, 245});
    DrawTexturePro(tWelt, wfeld(bild), {x - 20, y - 20, 40, 40}, {}, 0, WHITE);
}
static void waldZeichen(const Welt& w) {
    if (w.wahlZeit || w.gewonnen) return;
    const Color GELB{255, 214, 84, 235}, ROTRAND{255, 96, 96, 240};
    for (auto& g : w.ge)  // wer schläft, schnarcht
        if (g.lebt && g.z == GZ::Schlaeft && imBlick(g.pos, 24))
            for (int k = 0; k < 2; k++) {
                float f = fmodf(w.takt / 110.f + g.pos.x * .3f + k * .5f, 1);
                Vector2 m = bildOrt({g.pos.x + .4f + .5f * f, 1.1f + 1.5f * f, g.pos.z}, kam);
                viewText(k ? "z" : "Z", m.x, m.y, 24 + 14 * f, mitA({206, 222, 255, 255}, 2.4f * std::min(f, 1 - f)),
                         1);
            }
    if (w.kampf < 0) {
        for (auto& d : w.dinge)  // wer sich verlaufen hat, ruft
            if (d.art == DA::Bewohner && !d.fertig && !d.gefangen) {
                float nah = 99;
                for (auto& p : w.sp)
                    if (p.aktiv) nah = std::min(nah, laenge(p.pos - d.pos));
                if ((nah < 32 || &d == w.fehlender()) && nah > 2) marke(d.pos, 2.5f, 17, GELB, w.takt * .1f);
            }
        return;
    }
    int n = w.fahnenZahl();
    if (!n) return;
    for (int i = 0; i < n; i++) {  // oben: wo ist welche Fahne?
        auto& f = w.fahnen[i];
        float x = 640 + (i - (n - 1) * .5f) * 52.f;
        bool heim = f.z == FZ::Daheim, weg = f.z == FZ::Kobold;
        DrawCircleV({x, 92}, 23, heim ? Color{120, 220, 130, 235} : weg ? ROTRAND : Color{60, 48, 92, 220});
        if (f.z == FZ::Held) DrawCircleV({x, 92}, 23, SPF[f.wer]);
        DrawTexturePro(tWelt, wfeld(15), {x - 19, 73, 38, 38}, {}, 0,
                       heim || f.z == FZ::Held ? WHITE : Color{190, 180, 214, 235});
    }
    if (w.wellenPause > 0) return;
    bool frei = false;
    for (int i = 0; i < n; i++) {
        auto& f = w.fahnen[i];
        if (f.z == FZ::Kobold) marke(f.pos, 3.4f, 15, ROTRAND, w.takt * .2f);
        if (f.z == FZ::Liegt) marke(f.pos, 1.6f, 15, GELB, w.takt * .14f);
        frei |= f.z == FZ::Lager;
    }
    bool traegt = false, alle = true;
    for (int i = 0; i < 4; i++)
        if (w.sp[i].aktiv && w.sp[i].z != SZ::Blase) {
            bool t = w.traegt(i) >= 0;
            traegt |= t, alle &= t;
        }
    auto& k = w.plan.kampf[w.kampf];
    if (traegt) marke(k.heim, 1.2f, 3, {120, 230, 140, 240}, w.takt * .14f);
    if (frei && !alle) marke(k.lager, 3.4f, 15, GELB, w.takt * .1f);
}
// ---------- Ereignisse ----------
static bool waldEreignis(const Welt& w, const Ereignis& e) {
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    const Color GELB{255, 232, 130, 255}, ROSA{255, 170, 190, 255}, BLAU{170, 240, 236, 255};
    switch (e.art) {
        case EA::Glocke:
            plus(FA::Ring, e.pos, .08f, GLOCKE_WEIT, 34, GELB);
            plus(FA::Ring, e.pos, .09f, GLOCKE_WEIT * .6f, 26, {255, 250, 220, 255});
            ringsum(FA::Funke, e.pos, 1.4f, 9, .4f, 26, GELB, .08f, .06f);
            sagt(e.wert > 0 ? "Klingeling! Alle wach!" : "Klingeling!", e.pos, e.wert > 0 ? ROSA : GELB);
            return true;
        case EA::Wach:
            sagt("!", e.pos, ROSA);
            ringsum(FA::Staub, e.pos, .3f, 5, .5f, 20, {206, 222, 255, 255}, .05f, .03f);
            return true;
        case EA::Gefunden: {
            int a = int(e.wert);
            sagt(a == int(DA::Blume)    ? "Danke!"
                 : a == int(DA::Wimpel) ? "Ein Wimpel!"
                                        : "Endlich! Ich komme mit!",
                 e.pos, a == int(DA::Blume) ? BLAU : GELB);
            ringsum(FA::Stern, e.pos, .9f, 9, .45f, 38, WHITE, .07f, .08f);
            if (a == int(DA::Blume)) plus(FA::Funke, e.pos, .9f, 3.f, 22, BLAU);
            return true;
        }
        case EA::Fehlt:
            melden(int(e.wert) == 1 ? "Einer fehlt noch. Hört ihr das Rufen?"
                                    : TextFormat("Es fehlen noch %d Leute. Folgt den Rufen!", int(e.wert)),
                   GELB, 150);
            return true;
        case EA::FahneHoch:
            sagt("Hab sie!", e.pos, GELB);
            ringsum(FA::Funke, e.pos, 1.2f, 8, .4f, 24, GELB, .07f, .07f);
            return true;
        case EA::FahneFaellt:
            sagt("Fahne liegt!", e.pos, ROSA);
            ringsum(FA::Staub, e.pos, .2f, 5, .5f, 20, {240, 232, 210, 255}, .05f, .02f);
            return true;
        case EA::FahneRaub:
            sagt("Hihi, meine!", e.pos, ROSA);
            return true;
        case EA::FahneWeg:
            sagt("Wieder im Lager", e.pos, {214, 200, 236, 255});
            return true;
        case EA::FahneHeim:
            sagt(w.daheim() >= w.fahnenZahl() ? "Alle daheim!" : "Daheim!", e.pos, GELB);
            plus(FA::Ring, e.pos, .2f, 3.f, 24, GELB);
            ringsum(FA::Stern, e.pos, 1.6f, 12, .5f, 42, WHITE, .09f, .09f);
            return true;
        default:
            return false;
    }
}
// ---------- Buch ----------
static bool waldDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    bool fahne = wer == "koboldfahne";
    if (fahne || wer == "kobold") {
        if (tut == "schläft") return schlafend(p, dreh, zeit), true;
        bool renn = tut == "rennt", jubel = tut == "jubelt", freut = tut == "freut";
        auto& l = koboldLage(jubel || freut ? T_KOBOLD_FROH : T_KOBOLD, p, dreh, zeit * (renn ? 13 : 6), renn, 1.05f);
        if (jubel) l.ort[1] = .4f * fabsf(sinf(zeit * 6));
        if (tut == "wippt" || freut) l.form[3] = .1f * sinf(zeit * 4 + p.x);
        if (fahne) fahneBild(p - V2{sinf(dreh), cosf(dreh)} * .3f, .25f + l.ort[1], 0, .85f, zeit * 1.6f, .1f);
        return true;
    }
    if (wer == "glocke") {
        stelle(T_GLOCKE, p, 0, dreh, 1.1f).form[3] = .2f * sinf(zeit * 13) * std::max(0.f, sinf(zeit * 1.6f));
        return true;
    }
    if (wer == "blume") return blumeBild(p, true, 99, zeit), true;
    if (wer == "wimpel") return stelle(T_WIMPEL, p, 0, dreh + .2f * sinf(zeit * 2), 1.35f), true;
    if (wer == "fahne") return stelle(T_MASTPLATZ, p, 0, 0, 1), fahneBild(p, .15f, dreh, 1.1f, zeit), true;
    if (wer == "lager") {
        stelle(T_ZELT, p + V2{0, -1.6f}, 0, dreh, 1.15f);
        fahneBild(p + V2{2.4f, .4f}, 0, 0, 1, zeit);
        return true;
    }
    if (wer.rfind("bewohner", 0) == 0) {
        int n = wer.size() > 8 ? wer.back() - '1' : 0;
        bewohnerBild(T_BEWOHNER + std::clamp(n, 0, 2), p, dreh, zeit, false, tut == "winkt" || tut == "jubelt");
        return true;
    }
    return false;
}
