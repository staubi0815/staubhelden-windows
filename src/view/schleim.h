// Schleime, Schleimkönig, Omas Karren und Büsche mit Augen. Wird nur von view.cpp eingebunden.
struct Feder {  // schwabbelt nach: Höhe der Form, 1 = in Ruhe
    float hoch = 1, tempo = 0, y = 0;
    void takt(float ziel, float neuY) {
        if (y > .06f && neuY <= .06f) tempo = -.2f;  // gelandet
        y = neuY;
        tempo += (ziel - hoch) * .11f - tempo * .17f;
        hoch = std::clamp(hoch + tempo, .2f, 1.6f);
    }
};
static Feder fGe[MAX_GEGNER], fKoenig[2];
static float kroneY = 0, kroneV = 0, kroneFlug = 1;  // Krone hüpft und klappert. kroneFlug: 0 … 1 unterwegs zum anderen
static V2 kroneVon;
struct KuchenFlug {
    V2 von, nach;
    float t;
};
static std::vector<KuchenFlug> kuchenFlug;
static Lage& weich(int was, V2 p, float y, float dreh, float s, float hoch, float roll = 0, Color ton = WHITE,
                   float ts = 0) {
    auto& l = stelle(was, p, y, dreh, s, 0, ton, ts);
    l.form[1] = hoch, l.form[0] = l.form[2] = 1 / sqrtf(std::max(.2f, hoch)), l.form[3] = roll;
    return l;
}
// ---------- Kleine Schleime ----------
static void schleimZiel(const Gegner& g, float& hoch, float& y) {
    hoch = 1, y = 0;
    if (g.eis > 0) return;
    if (entsteht(g))
        hoch = std::min(1.f, .25f + g.t / 50.f);
    else if (rennt(g)) {
        int c = g.t % HUEPFER;
        float f = float(c - HUEPFER / 3) / (HUEPFER - HUEPFER / 3);
        if (f <= 0)
            hoch = .78f;
        else
            y = 2.f * f * (1 - f), hoch = 1.16f;
    } else if (g.z == GZ::Ansage) {
        const int flug = std::min(20, g.dauer - 6);
        float f = float(g.t - g.dauer + flug) / flug;
        if (f <= 0)
            hoch = .62f;
        else
            y = 5.2f * f * std::max(0.f, 1 - f), hoch = 1.22f;
    } else if (g.z == GZ::Pause && g.dauer > 30 && g.t < g.dauer - 16)
        hoch = .7f;
    else if (g.z == GZ::Betaeubt)
        hoch = .8f + .06f * sinf(g.t * .3f);
}
static void schleimBild(const Welt& w, int i) {
    auto& g = w.ge[i];
    auto& f = fGe[i];
    bool ans = g.z == GZ::Ansage && g.dauer - g.t < 26 && g.eis <= 0;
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
          dreh = atan2f(g.blick.x, g.blick.z), s = 1.12f * (1 + .1f * sinf(g.blitz * .39f) * (g.blitz > 0));
    if (entsteht(g)) s *= std::min(1.f, .3f + g.t / 45.f);  // wächst aus einer Pfütze
    weich(T_SCHLEIM, g.pos, f.y, dreh, s, f.hoch, g.z == GZ::Betaeubt ? .12f * sinf(g.t * .2f) : 0, ton, ts);
    if (g.dieb == 2)  // der Kuchen auf dem Kopf wird immer kleiner
        stelle(T_KUCHEN, g.pos, f.y + .7f * s * f.hoch, w.takt * .03f, .35f + .75f * std::min(1.f, g.frist / 600.f),
               .08f * sinf(w.takt * .3f));
}
// ---------- Omas Karren ----------
static Lage& karrenBild(V2 p, V2 blick, float strecke, int kuchen, float ruck, const float S = 1.12f, int rad = 0) {  // rad: siehe Karren
    float dreh = atan2f(blick.x, blick.z);
    V2 quer{blick.z, -blick.x};
    auto bei = [&](float x, float z) { return p + quer * x + blick * z; };
    const size_t nr = lagen.size();
    stelle(T_KARREN, p, ruck, dreh, S);
    if (rad == 2) ruck += .05f * fabsf(sinf(strecke * 1.6f));  // ein Kuchen rollt nicht ganz rund
    for (float s : {-1.f, 1.f}) {
        auto& r = stelle(T_RAD, bei(s * .88f * S, -.2f * S), .52f * S + (S > 1.2f ? ruck : 0), dreh, S, strecke / (.52f * S));
        if (s > 0 || !rad) continue;
        if (rad == 1) r.skal = 0;
        else r.was = T_KUCHEN, r.skal = 1.35f * S, r.form[3] = PI / 2;  // hochkant, die Kirsche nach außen
    }
    static const float O[KUCHEN][2] = {{-.36f, -.72f}, {.36f, -.72f}, {-.36f, .08f}, {.36f, .08f}, {0, .62f}};
    for (int k = 0; k < kuchen; k++)
        stelle(T_KUCHEN, bei(O[k][0] * S, (O[k][1] - .1f) * S), .7f * S + ruck, dreh + k, .82f * std::min(S, 1.25f));
    return lagen[nr];
}
static void karrenLage(const Welt& w) {
    auto& k = w.karren;
    if (!k.da) return;
    bool faehrt = k.tempo > .1f, angst = k.halt == KH::Kampf || k.halt == KH::Gegner;
    karrenBild(k.pos, k.blick, k.strecke, std::max(0, k.kuchen - int(kuchenFlug.size())),
               faehrt ? .025f * fabsf(sinf(k.strecke * 5)) : 0, 1.12f, k.rad);
    // Oma Hild zieht. Wird gekämpft, duckt sie sich unter ihren Topf, sonst schaut sie sich nach den Helden um.
    V2 o = k.pos + k.blick * 2.7f;
    float d = faehrt ? atan2f(k.blick.x, k.blick.z) : .35f * sinf(w.takt * .02f);
    auto& l = stelle(T_OMA, o, faehrt ? .12f * fabsf(sinf(k.strecke * 3.2f)) : 0, d, 1.04f);
    l.form[1] = angst ? .72f + .012f * sinf(w.takt * .8f) : 1 + .018f * sinf(w.takt * .05f);
    if (faehrt) l.form[3] = .07f * sinf(k.strecke * 3.2f);
    if (!faehrt && k.halt == KH::Allein) l.form[3] = .1f * sinf(w.takt * .12f);  // winkt
    for (auto& f : kuchenFlug) {
        float t = f.t / 34;
        stelle(T_KUCHEN, f.von + (k.pos - f.von) * t, .7f + 9.f * t * (1 - t), f.t * .3f, .9f);
    }
}
static void buschBild(const Welt& w, const Ding& d) {
    float nah = 99;
    for (auto& p : w.sp)
        if (p.aktiv) nah = std::min(nah, laenge(p.pos - d.pos));
    float t = w.takt * .05f, wild = std::clamp((13 - nah) / 7, .15f, 1.f);
    if (d.fertig && d.t > 16) return;
    float weg = d.fertig ? 1 - d.t / 16.f : 1;
    // wackelt in kurzen Schüben
    float schub = std::max(0.f, sinf(t * .8f + d.pos.x));
    auto& l = stelle(T_BUSCHAUGEN, d.pos, 0, .2f * sinf(t * .4f), 1.35f * weg);
    l.form[3] = .1f * wild * schub * sinf(t * 9), l.form[1] = 1 + .05f * wild * schub * sinf(t * 11);
}
// ---------- Schleimkönig ----------
constexpr float KOENIG_GROSS = 1.3f, KOENIG_HALB = .84f;
// Was der Körper k gerade tut: gewünschte Form und Höhe über dem Boden
static void koenigZiel(const Welt& w, int k, float& hoch, float& y) {
    auto& b = w.boss;
    hoch = 1, y = 0;
    float t = b.t, T = w.takt;
    bool dran = k == b.krone;
    if (b.z == BZ::Auftritt) {
        y = t < 34 ? 15 * (1 - t / 34) * (1 + t / 60) : 0;
        if (t < 34) hoch = 1.2f;
    } else if (b.z == BZ::Laeuft && dran) {
        float c = fmodf(T, 26) / 26;
        y = c > .3f ? 1.7f * (c - .3f) * (1 - c) / .5f : 0, hoch = c > .3f ? 1.08f : .86f;
    } else if (b.z == BZ::Wanken && w.zielFest())  // K.O.: platt wie ein Pfannkuchen
        hoch = .42f + .04f * sinf(t * .12f + float(k));
    else if (b.z == BZ::Rappelt)
        hoch = t < 22 ? .42f + .16f * sinf(t * .9f) : 1.25f, y = t < 22 || t > 44 ? 0 : 3.f * (t - 22) * (44 - t) / 484;
    else if (b.z == BZ::Klau && w.krone.z == KZ::Liegt && w.krone.satz <= 0)  // schwindlig
        hoch = .84f + .08f * sinf(t * .2f + 2 * float(k));
    else if (b.z == BZ::Wanken)
        hoch = b.angriff == 2 && dran ? .3f : .8f + .05f * sinf(t * .12f);
    else if (b.z == BZ::Wandel)
        hoch = 1 + (t < 88 ? .16f * sinf(t * .8f) * t / 88 : 0);
    else if (b.z == BZ::Angriff && b.angriff == 0 && dran) {
        const int ab = b.ansage * 45 / 100, unten = ab + 60 + std::max(b.ansage / 2, 36);
        if (t < ab)
            hoch = .6f;
        else if (t < unten) {
            float auf = (t - ab) / 22, zu = (unten - t) / 15;
            y = 15 * std::min({1.f, auf * (2 - std::min(1.f, auf)), zu}), hoch = 1.25f;
        }
    } else if (b.z == BZ::Angriff && b.angriff == 2 && dran)
        hoch = t < b.ansage * .7f ? 1 + .4f * t / (b.ansage * .7f) : .3f;
    else if (b.z == BZ::Angriff && b.angriff == 3)
        hoch = b.schritt == 3 && t <= b.ansage ? .92f + .05f * sinf(t * .9f) : 1;
    else if (!dran)
        hoch = .9f + .06f * sinf(T * .05f);     // döst
    if (b.z == BZ::Klau && w.krone.satz < 0) {  // prallt ab und kugelt davon
        const float f = 1 + w.krone.satz / 34.f;
        y = 5.5f * f * (1 - f), hoch = f < .2f ? .6f : 1.15f;
    }
    if ((b.z == BZ::Angriff && b.angriff != 3) || b.z == BZ::Klau)  // hüpft auf eine angesagte Stelle
        for (auto& f : w.gf)
            if (f.lebt && f.nass && f.form == GF::Kreis && f.von == b.teil[k] &&
                (b.z == BZ::Klau || !(dran && b.angriff != 1))) {
                const int flug = std::min(24, f.ansage - 4);
                float g = float(f.t - f.ansage + flug) / flug;
                if (g <= 0)
                    hoch = .66f;
                else
                    y = 6.5f * g * std::max(0.f, 1 - g), hoch = 1.2f;
            }
}
static float koenigGroesse(const Welt& w, int k) {
    const float d = w.ge[std::max(0, w.boss.teil[k])].dick, voll = w.zielFest() && w.aufgabe() == ZS::Pilz ? 1 + .13f * float(w.zielFertig()) : 1;  // jeder Pilz bläst ihn weiter auf
    return (d > 1.1f ? KOENIG_GROSS * 1.12f : d > .8f ? KOENIG_GROSS : KOENIG_HALB) * voll;
}
static void koenigTakt(const Welt& w) {
    auto& b = w.boss;
    if (b.z == BZ::Befreit) return;
    for (int k = 0; k < 2; k++) {
        if (b.teil[k] < 0) continue;
        float hoch, y;
        koenigZiel(w, k, hoch, y);
        fKoenig[k].takt(hoch, y);
    }
    kroneFlug = std::min(1.f, kroneFlug + .04f);
    int k = b.krone;
    float oben = fKoenig[k].y + 1.7f * koenigGroesse(w, k) * fKoenig[k].hoch;
    kroneV -= .022f, kroneY += kroneV;
    if (kroneY <= oben) kroneV = std::clamp(oben - kroneY, 0.f, .22f), kroneY = oben;
    if (b.z == BZ::Auftritt && b.t < 60) kroneY = 12, kroneV = 0;  // fällt ihm hinterher auf den Kopf
}
// Kronenklau: Sie kullert, liegt, sitzt schief auf einem Helden oder fliegt. Bleibt deckend, wenn die Schleime
// durchscheinen
static void kroneFrei(const Welt& w) {
    if (w.boss.art != BA::Schleimkoenig || w.krone.z == KZ::Sitzt) return;
    const int T = w.takt;
    auto& q = w.krone;
    if (q.z == KZ::Liegt) {
        const float f = std::min(1.f, q.t / 26.f);
        stelle(T_KRONE, q.von + (q.ort - q.von) * f, .12f + 5 * f * (1 - f) + (f < 1 ? 0 : .08f * (1 + sinf(T * .12f))),
               f < 1 ? f * 11 : T * .03f, 1.5f, .3f * (1 - f), Color{255, 206, 72, 255}, .18f + .14f * sinf(T * .15f));
    } else if (q.z == KZ::Kopf) {
        const auto& p = w.sp[q.wer];
        auto& l = stelle(T_KRONE, p.pos, 2.28f * p.gross + .05f * fabsf(sinf(T * .25f)), atan2f(p.blick.x, p.blick.z), .92f,
                         .12f + .05f * sinf(T * .25f));
        sigAn(l, zielTon(w, p.pos));
    } else {
        const float f = std::min(1.f, q.t / 24.f);
        const V2 z = q.wer >= 0 ? w.sp[q.wer].pos : q.ort;
        stelle(T_KRONE, q.von + (z - q.von) * f, 2 + 6 * f * (1 - f), f * 12, 1.f);
    }
}
static void koenigLage(const Welt& w) {
    auto& b = w.boss;
    float t = b.t, T = w.takt;
    if (b.z == BZ::Befreit) {  // zerfällt in Schleimkinder, die fließen zu einem fröhlichen König zusammen
        if (t < 150)
            for (int i = 0; i < 9; i++) {
                float a = i * .698f + 1, r = 3.4f * std::min(1.f, t / 26) * std::min(1.f, std::max(0.f, 150 - t) / 40),
                      h = fmodf(t + i * 5, 24) / 24;
                weich(T_SCHLEIM_FREI, b.von + V2{sinf(a), cosf(a) * .8f} * r, 2.4f * h * (1 - h), a, 1.1f,
                      .9f + .25f * sinf(h * PI));
            }
        else {
            float f = t - 150, h = fmodf(T, 34) / 34;
            float s = KOENIG_GROSS * std::min(1.f, .3f + f / 14);
            float hoch = 1 + .45f * expf(-f * .07f) * cosf(f * .3f) + .05f * sinf(h * 2 * PI);
            weich(T_SK_FREI, b.von, 0, .2f * sinf(T * .03f), s, hoch, .05f * sinf(T * .06f));
            stelle(T_KRONE, b.von, 1.68f * s * hoch, .3f, s * 1.1f);
        }
        return;
    }
    for (int k = 0; k < 2; k++) {
        int nr = b.teil[k];
        if (nr < 0) continue;
        auto& g = w.ge[nr];
        auto& f = fKoenig[k];
        float s = koenigGroesse(w, k), dreh = std::clamp(atan2f(g.blick.x, g.blick.z), -1.f, 1.f), roll = 0, y = f.y;
        V2 p = g.pos;
        int was = b.z == BZ::Wanken ? T_SK_SCHWINDLIG : T_SK;
        if (b.z == BZ::Klau && w.krone.z == KZ::Liegt && w.krone.satz <= 0) was = T_SK_SCHWINDLIG, roll = .12f * sinf(t * .09f + float(k) * 2);
        if (b.z == BZ::Wanken && !w.zielFest() && !(b.angriff == 2 && k == b.krone)) roll = .1f * sinf(t * .09f + k);
        if (b.z == BZ::Wandel) roll = t < 88 ? .08f * sinf(t * 1.1f) * t / 88 : 0;
        if (b.z == BZ::Angriff && b.angriff == 3 && b.schritt == 3) {  // rollt über den Boden, um seine Mitte
            dreh = 0;
            float weg = laenge(p - g.von), richtung = g.nach.x > g.von.x ? -1.f : 1.f;
            if (t < b.ansage)
                roll = richtung * -.25f * std::min(1.f, t / b.ansage);
            else
                roll = richtung * weg / (.8f * s);
            float h = .8f * s;
            p.x += sinf(roll) * h, y += h - cosf(roll) * h;
        }
        bool gleich = b.z == BZ::Angriff && ((b.angriff == 2 && k == b.krone) || b.angriff == 3) && t < b.ansage &&
                      b.ansage - t < 14;
        Color ton = WHITE;
        float ts = 0;
        if (g.blitz > 0)
            ts = .22f * g.blitz / 8;
        else if (gleich)
            ton = {255, 90, 70, 255}, ts = .3f;
        else if (g.frost > 0)
            ton = {130, 200, 255, 255}, ts = .3f;
        else if (w.zielFest() && (w.panzerDa() || b.z == BZ::Wanken)) {
            const SigTon s2 = w.panzerDa() ? sigPanzerTon(zielPrallt) : sigOffenTon(T);
            ton = s2.c, ts = s2.s;
        }
        weich(was, p, y, dreh, s, f.hoch, roll, ton, ts);
        if (k == b.krone && kroneFlug >= 1 && w.krone.z == KZ::Sitzt)
            stelle(T_KRONE, p, kroneY, dreh + .2f, s * 1.15f, .06f * sinf(T * .2f) * (kroneV != 0));
    }
    if (w.krone.z != KZ::Sitzt) return;  // kroneFrei
    if (kroneFlug < 1) {                 // springt zum anderen
        V2 z = w.ge[b.vorn()].pos;
        float f = kroneFlug;
        stelle(T_KRONE, kroneVon + (z - kroneVon) * f, 1.4f + 9 * f * (1 - f), f * 9, KOENIG_HALB * 1.15f);
    }
}
static void schleimTakt(const Welt& w) {
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = w.ge[i];
        if (!g.lebt || g.art != Art::Schleim) {
            fGe[i] = Feder{.25f};
            continue;
        }
        float hoch, y;
        schleimZiel(g, hoch, y);
        fGe[i].takt(hoch, y);
    }
    for (auto& f : kuchenFlug) f.t++;
    kuchenFlug.erase(std::remove_if(kuchenFlug.begin(), kuchenFlug.end(), [](auto& f) { return f.t > 33; }),
                     kuchenFlug.end());
    if (bossDa(w) && w.boss.art == BA::Schleimkoenig)
        koenigTakt(w);
    else
        fKoenig[0] = fKoenig[1] = Feder{}, kroneY = kroneV = 0, kroneFlug = 1;
}
static void spritzer(V2 p, float r, int n) {
    const Color GRUEN{130, 220, 150, 255}, HELL{206, 250, 210, 255};
    plus(FA::Ring, p, .07f, r * 1.2f, 16, HELL);
    ringsum(FA::Funke, p, .25f, n, .42f, 24, GRUEN, .04f + r * .035f, .09f);
    ringsum(FA::Staub, p, .12f, n / 2, .5f + r * .1f, 20, HELL, .03f + r * .02f, .012f);
}
static bool schleimEreignis(const Welt& w, const Ereignis& e) {
    auto sagt = [&](const char* t, V2 p, Color c) {
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    const Color GELB{255, 232, 130, 255}, ROSA{255, 170, 190, 255};
    switch (e.art) {
        case EA::Platsch:
            if (e.wert > 1.5f) wackel = std::max(wackel, .4f);
            spritzer(e.pos, e.wert, e.wert > 1.5f ? 14 : 7);
            return true;
        case EA::Busch:
            ringsum(FA::Staub, e.pos, .6f, 9, .9f, 30, {130, 196, 110, 255}, .09f, .05f);
            sagt("Raschel!", e.pos, {196, 255, 170, 255});
            return true;
        case EA::Geklaut:
            sagt("Kuchen geklaut!", e.nach, ROSA);
            ringsum(FA::Funke, e.nach, 1.f, 8, .4f, 24, {255, 170, 190, 255}, .07f, .06f);
            return true;
        case EA::KuchenHeim:
            kuchenFlug.push_back({e.pos, e.nach, 0});
            sagt("Gerettet!", e.pos, GELB);
            ringsum(FA::Stern, e.pos, 1.f, 9, .45f, 38, WHITE, .07f, .08f);
            return true;
        case EA::KuchenWeg:
            sagt("Mampf! Weg ist er.", e.pos, {214, 200, 236, 255});
            return true;
        case EA::Krone:
            kroneVon = e.pos, kroneFlug = 0;
            plus(FA::Funke, e.pos, 1.8f, 2.4f, 14, GELB);
            return true;
        case EA::KroneKullert:
            sagt("Hoppla! Die Krone!", e.pos, GELB);
            ringsum(FA::Stern, e.pos, 1.f, 9, .4f, 34, WHITE, .08f, .08f);
            return true;
        case EA::KroneHat:
            plus(FA::Ring, e.pos, .1f, 2.4f, 20, GELB);
            ringsum(FA::Stern, e.pos, 1.8f, 8, .4f, 34, WHITE, .07f, .07f);
            return true;
        case EA::KroneWurf:
            sagt("Fang!", e.pos, WHITE);
            return true;
        case EA::KroneWeg:
            sagt("Autsch! Meine Krone!", e.pos, ROSA);
            return true;
        case EA::KroneBonk:
            wackel = 1;
            spritzer(e.pos, 3, 16);
            ringsum(FA::Stern, e.pos, 1.4f, 14, .5f, 44, WHITE, .16f, .1f);
            sagt("BONK!", e.pos + V2{0, -1}, GELB);
            return true;
        case EA::Halt: {
            V2 o = w.karren.pos + w.karren.blick * 2.4f;
            if (int(e.wert) == int(KH::Staub)) sagt("Staub im Weg!", o, {214, 188, 250, 255});
            if (int(e.wert) == int(KH::Allein) && w.takt > 200) sagt("Wartet auf mich!", o, GELB);
            if (int(e.wert) == int(KH::Kampf) && (w.kampf < 0 || w.plan.kampf[w.kampf].spiel != SA::Talfahrt))
                sagt("Meine Kuchen!", o, ROSA);
            return true;
        }
        default:
            return false;
    }
}
// Wer hat den Kuchen? Zeichen über dem Dieb, auch am Bildrand. Dasselbe über dem Karren, wenn er allein steht
static void kuchenZeichen(const Welt& w) {
    if (!w.karren.da || w.wahlZeit || w.gewonnen) return;
    auto zeigen = [&](V2 p, float hoch, Color c) {
        Vector2 m = bildOrt({p.x, hoch, p.z}, kam);
        float x = std::clamp(m.x, 50.f, 1230.f), y = std::clamp(m.y - 14, 130.f, 590.f) + 6 * sinf(w.takt * .15f);
        DrawCircleV({x, y}, 29, c);
        DrawCircleV({x, y}, 24, {52, 42, 92, 245});
        DrawTexturePro(tWelt, wfeld(13), {x - 21, y - 21, 42, 42}, {}, 0, WHITE);
    };
    for (auto& g : w.ge)
        if (g.lebt && g.dieb == 2) zeigen(g.pos, 2.3f, {255, 96, 96, 240});
    if (w.kampf < 0 && w.karren.halt == KH::Allein && w.takt > 240) zeigen(w.karren.pos, 2.6f, {255, 214, 84, 235});
}
