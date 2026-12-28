// Bosse, Apfelbäume, Dorfleute und Gefahren am Boden. Wird nur von view.cpp eingebunden.
static float bDreh = 0, bSchritt = 0, bKreisel = 0, bNeigung = 0;  // Bewegung des Bosses, weich nachgeführt
static float bLeiste = 1;                                          // heller Rest in der Lebensleiste
static float grossKopf(const Gegner& g);  // grosse.h
static float kopf(const Gegner& g) {
    return g.art == Art::Teil                                    ? 4.4f
           : g.art >= Art::Lunte && g.art <= Art::Schatz         ? grossKopf(g)
           : g.art == Art::Krieger                               ? 2.7f
           : g.art == Art::Schleim                               ? 1.5f
           : g.art == Art::Wurzel                                ? 1.3f
           : g.art == Art::Kobold                                ? 1.9f
           : g.flach                                             ? 1.f
           : g.art == Art::Flatterling                           ? (fliegt(g) ? 2.5f : 1.3f)
           : g.art == Art::Krabbe || unten(g)                    ? 1.5f
           : g.art == Art::Skorpion                              ? 1.9f
           : g.art == Art::Loewe                                 ? (g.zahl == 4 ? 1.7f : 1.3f)
           : g.art == Art::Mumie                                 ? (g.zahl == 5 ? 1.8f : g.zahl == 3 ? 1.4f : 2.5f)
           : g.art == Art::Knoten                                ? 1.7f
           : g.art == Art::Kroete                                ? (kroeteRund(g) ? 2.2f : 1.4f * std::max(1.f, g.mal))
           : g.art == Art::Schwarm                               ? (g.starr > 0 ? 1.1f : 2.5f)
           : g.art == Art::Schnecke                              ? 2.9f
           : g.art == Art::Igel                                  ? 1.9f
           : g.art == Art::Spinne                                ? 1.6f + spinneHoch(g)
           : g.art == Art::Papierdrache                          ? 2.f + drachenHoch(g)
           : g.art == Art::Hagelritter                           ? (imPanzer(g) ? 2.8f : 2.2f)
           : g.art == Art::Maulwurf                              ? 2.4f
           : g.art == Art::Nebelgeist                            ? (g.gross ? 3.1f : 1.95f)
           : g.art == Art::Kroko                                 ? 1.9f
           : g.art == Art::Guckguck                              ? 2.5f
           : g.art == Art::Topfling || g.art == Art::Trommelmaus ? 2.f
           : g.art == Art::Pustepilz || g.art == Art::Socke      ? 1.8f
                                                                 : 2.1f;
}

static void bossTaktBild(const Welt& w) {
    if (!bossDa(w)) {
        bSchritt = bKreisel = bNeigung = 0, bDreh = 0, bLeiste = 1;
        return;
    }
    auto& b = w.boss;
    V2 r = b.z == BZ::Befreit ? V2{0, 1} : w.ge[b.teil[0]].blick;
    // Das Gesicht bleibt der Kamera zugewandt, sonst sieht man nicht, was er vorhat
    float will = std::clamp(atan2f(r.x, r.z), -1.f, 1.f);
    if (r.z < -.6f) will *= .5f;
    if (zielSchaut > 0) will = std::clamp(atan2f(zielSchautHin.x - w.ge[b.teil[0]].pos.x, std::max(.5f, zielSchautHin.z - w.ge[b.teil[0]].pos.z)), -1.f, 1.f);
    bDreh += std::clamp(will - bDreh, -.09f, .09f);
    if (b.z == BZ::Laeuft) bSchritt += .16f;
    bool kreisel = b.art == BA::Schuettelbaum && b.z == BZ::Angriff && b.angriff == 2;
    float dreh = !kreisel ? 0 : b.t <= b.ansage ? .05f + .3f * b.t / std::max(1, b.ansage) : .42f;
    if (kreisel)
        bKreisel += dreh;
    else  // auf dem kürzesten Weg wieder nach vorn
        bKreisel = fmodf(bKreisel, 2 * PI), bKreisel += bKreisel > PI ? (2 * PI - bKreisel) * .1f : -bKreisel * .1f;
    bNeigung += ((kreisel ? (b.t <= b.ansage ? -.22f : .2f) : 0) - bNeigung) * .12f;
    bLeiste += (float(b.leben) / b.maxLeben - bLeiste) * .03f;
}
struct Haltung {  // wie der Schüttelbaum gerade dasteht
    float dreh = 0, y = 0, kipp = 0, roll = 0, hoch = 1, krone = 1, schritt = 0, liegt = 0;  // liegt: 1 heißt flach auf dem Rücken
    Color ton = WHITE;
    float ts = 0;
};
static void schuettelbaumBild(V2 p, int kr, Haltung h) {
    const float S = 1.3f, LIEGT = -1.32f;
    if (h.liegt > .01f) {
        h.kipp += LIEGT * h.liegt, h.y += .62f * h.liegt, h.dreh *= 1 - h.liegt;
        p = p + V2{0, 1.5f * h.liegt};  // er bleibt mitten in seinem Kreis liegen
    }
    V2 vor{sinf(h.dreh), cosf(h.dreh)}, quer{vor.z, -vor.x};
    for (int s : {-1, 1}) {  // die Füße heben sich abwechselnd
        float hub = std::max(0.f, sinf(h.schritt + (s > 0 ? PI : 0))) * .28f;
        stelle(T_SB_FUSS, p + quer * (s * .42f * S) + vor * (.1f + hub * (.5f - .5f * h.liegt) + .15f * h.liegt), h.y + hub, h.dreh + s * .3f, S, LIEGT * h.liegt, h.ton,
               h.ts);
    }
    auto& st = stelle(T_SB_STAMM, p, h.y + .12f, h.dreh, S, h.kipp, h.ton, h.ts);
    st.form[1] = h.hoch, st.form[3] = h.roll;
    float o = 2.05f * S * h.hoch;  // die Krone sitzt auf dem Stamm und schwenkt mit
    V2 m = p + vor * (o * sinf(h.kipp)) - quer * (o * sinf(h.roll) * .9f);
    auto& k = stelle(kr, m, h.y + .12f + o * cosf(h.kipp), h.dreh, S * 1.06f, h.kipp * 1.3f, h.ton, h.ts);
    k.form[0] = k.form[2] = h.krone, k.form[1] = h.krone * (.5f + .5f * h.hoch), k.form[3] = h.roll * 1.5f;
}
static void schuettelbaumLage(const Welt& w) {
    auto& b = w.boss;
    auto& g = w.ge[b.teil[0]];
    Haltung h;
    float t = b.t, T = w.takt;
    const int ab = b.phase ? 0 : w.zielFertig();  // mit jedem Goldapfel wird die Krone lichter
    int kr = b.phase || ab >= 3 ? T_SB_KAHL : T_SB_KRONE;
    h.krone = 1 - .11f * float(ab);
    h.dreh = bDreh + bKreisel;
    h.kipp = bNeigung;
    h.hoch = 1 + .02f * sinf(T * .07f);
    if (b.z == BZ::Auftritt) {  // schläft, zittert, springt auf
        if (t < 40)
            h.roll = sinf(t * .9f) * .05f * t / 40;
        else if (t < 64) {
            float f = (t - 40) / 24;
            h.y = 7 * f * (1 - f), h.hoch = 1.1f;
        } else
            h.hoch = 1 - .3f * expf(-(t - 64) * .12f) * cosf((t - 64) * .4f);
    } else if (b.z == BZ::Laeuft) {
        h.schritt = bSchritt;
        h.roll = sinf(bSchritt) * .13f;
        h.y = fabsf(cosf(bSchritt)) * .1f;
    } else if (b.z == BZ::Angriff && b.angriff == 0) {  // zweimal kräftig schütteln, dabei fliegen die Äpfel
        float f = std::min(1.f, t / 26);
        h.roll = sinf(t * .75f) * .22f * (1 - f * .8f);
        h.hoch = 1 - .16f * sinf(f * PI) + (t > 26 ? .02f * sinf(t * .5f) : 0);
        h.krone = 1 + .08f * sinf(t * .75f) * (1 - f);
    } else if (b.z == BZ::Angriff && b.angriff == 1) {  // aufblasen, dann mit der Krone rundum fegen
        float f = std::min(1.f, t / std::max(1, b.ansage)), nach = t - b.ansage;
        if (nach < 0) {
            h.krone = 1 + .22f * f, h.hoch = 1 - .14f * f, h.roll = sinf(t * .9f) * .05f * f;
        } else
            h.krone = 1 + .45f * expf(-nach * .18f), h.hoch = 1 - .32f * expf(-nach * .2f);
    } else if (b.z == BZ::Angriff)
        h.schritt = t * .9f, h.roll = t > b.ansage ? .1f * sinf(t * .4f) : 0;
    else if (b.z == BZ::Wanken || b.z == BZ::Rappelt) {  // K.O.: liegt auf dem Rücken, die Füße zappeln. Danach strampelt er sich hoch
        const float f = b.z == BZ::Wanken ? std::min(1.f, t / 16) : 1 - std::clamp((t - 14) / 16, 0.f, 1.f), nach = std::max(0.f, t - 16);
        h.liegt = f * f, kr = T_SB_KAHL, h.krone = 1;
        h.roll = b.z == BZ::Wanken ? .05f * sinf(T * .07f) : .12f * sinf(t * .9f) * f;
        h.schritt = T * (b.z == BZ::Wanken ? .12f : .5f);
        if (b.z == BZ::Wanken) h.y = .5f * expf(-nach * .12f) * fabsf(sinf(nach * .22f)) * (t > 16);
        if (b.z == BZ::Rappelt && t > 22) h.hoch = 1 - .3f * expf(-(t - 22) * .14f) * cosf((t - 22) * .4f);
    } else if (b.z == BZ::Wandel) {  // schüttelt sich, dann fällt alles auf einmal ab
        if (t < 80) {
            kr = T_SB_KRONE;
            float f = t / 80;
            h.roll = sinf(t * 1.1f) * (.06f + .16f * f), h.krone = 1 + .15f * f;
        } else if (t < 130)
            h.krone = 1 + .4f * expf(-(t - 80) * .1f) * cosf((t - 80) * .3f), h.hoch = 1 + .1f * sinf((t - 80) * .3f);
        else if (t < 154) {
            float f = (t - 130) / 24;
            h.y = 7 * f * (1 - f);
        } else
            h.hoch = 1 - .25f * expf(-(t - 154) * .12f);
    } else if (b.z == BZ::Befreit) {
        kr = T_SB_FREI;
        h.krone = 1 + .5f * expf(-t * .08f) * cosf(t * .25f);
        h.roll = sinf(T * .05f) * .07f, h.hoch = 1 + .03f * sinf(T * .1f);
        if (t < 24) h.ton = WHITE, h.ts = .9f * (1 - t / 24);
    }
    bool gleich = b.z == BZ::Angriff && b.angriff && t < b.ansage && b.ansage - t < 14;
    if (b.z != BZ::Befreit && g.blitz > 0)
        h.ton = WHITE, h.ts = .22f * g.blitz / 8, h.krone *= 1 + .05f * sinf(g.blitz * .39f);
    else if (gleich)
        h.ton = {255, 90, 70, 255}, h.ts = .3f;
    else if (b.z != BZ::Befreit && g.frost > 0)
        h.ton = {130, 200, 255, 255}, h.ts = .3f;
    else if (w.panzerDa() || b.z == BZ::Wanken) {
        const SigTon s = w.panzerDa() ? sigPanzerTon(zielPrallt) : sigOffenTon(T);
        h.ton = s.c, h.ts = s.s;
    }
    if (w.panzerDa()) h.roll += .09f * zielPrallt * sinf(zielPrallt * 18) + .06f * sinf(float(zielSchaut) * .9f) * (zielSchaut > 16);  // ätsch, tut nicht weh. Und: oh!
    schuettelbaumBild(bossOrt(w), kr, h);
}
// Steht ein Held hinter dem Boss, wird der ein wenig durchscheinend, bleibt aber immer gut zu sehen. Den Helden zeigt sein farbiger Umriss (umrisse)
constexpr float BOSS_DURCH = .24f;
static void bossDurch(const Welt& w, size_t ab) {
    static float durch = 0;
    bool dahinter = false;
    if (bossDa(w) && !w.boss.luft && w.boss.z != BZ::Befreit && w.boss.art != BA::Kanonengolems && w.boss.art != BA::Einsiedler && w.boss.art != BA::Rasselina && !(w.boss.art == BA::Knarz && w.knarz.innen) && w.boss.art != BA::Drache && w.boss.art != BA::Staubkoenig)  // machen es selbst: schiff.h, einsiedler.h
        for (auto& p : w.sp)
            for (int t : w.boss.teil)
                if (p.aktiv && t >= 0) {
                    V2 d = (w.boss.z == BZ::Befreit ? w.boss.von : w.ge[t].pos) - p.pos;
                    const bool yeti = w.boss.art == BA::Brummelyeti;  // rund und nicht so hoch
                    dahinter |= d.z > .3f && d.z < (yeti ? 3.4f : 5.5f) &&
                                fabsf(d.x) < (w.boss.art == BA::Wichtelturm ? .8f : (yeti ? .7f : 1.9f) + w.ge[t].dick);
                }
    if (bossDa(w) && !w.boss.luft && w.panzerDa())  // auch was er verdeckt und was man braucht: Schneekugel, Pilz, Goldapfel, Krone
        for (auto& o : w.zielOrte())
            for (int t : w.boss.teil)
                if (o.jetzt && t >= 0 && w.ge[t].lebt)
                    if (const V2 d = w.ge[t].pos - o.ort; d.z > .3f && d.z < 5 && fabsf(d.x) < .6f + w.ge[t].dick) dahinter = true;
    durch += ((!dahinter ? 0.f : BOSS_DURCH) - durch) * .1f;
    if (durch > .08f)
        for (size_t i = ab; i < lagen.size(); i++) lagen[i].durch = durch;
}
// Boss im Level: wartet schon auf seinem Platz, kämpft oder ist befreit
static void turmBild(const Welt& w);  // rollen.h
static void turmWartet(V2 p, float zeit);
static void yetiBild(const Welt& w);  // yeti.h
static void yetiWartet(V2 p, float zeit);
static void meisterBild(const Welt& w);  // arena.h
static void ruBild(const Welt& w);  // sturm.h
static void rkBild(const Welt& w);  // rassel.h
static void kzBild(const Welt& w);  // haus.h
static void bossBild(const Welt& w) {
    if (bossDa(w)) {
        fassBild(w);
        if (w.boss.art == BA::Schleimkoenig) koenigLage(w);
        if (w.boss.art == BA::Schuettelbaum) schuettelbaumLage(w);
        if (w.boss.art == BA::Anklopfer) klopferLage(w);
        if (w.boss.art == BA::Baumriese) rieseLage(w);
        if (w.boss.art == BA::Wichtelturm) turmBild(w);
        if (w.boss.art == BA::Brummelyeti) yetiBild(w);
        if (w.boss.art == BA::Kanonengolems) golemBild(w);
        if (w.boss.art == BA::Einsiedler) esBild(w);
        if (w.boss.art == BA::Drache) drKampfBild(w);
        if (w.boss.art == BA::Ruediger) ruBild(w);
        if (w.boss.art == BA::Rasselina) rkBild(w);
        if (w.boss.art == BA::Knarz) kzBild(w);
        if (w.boss.art == BA::Grossmaul) gmBild(w);
        if (w.boss.art == BA::Granit && w.kampf >= 0) grBild(w);
        if (istMeister(w.boss.art)) meisterBild(w);
        return;
    }
    golemBild(w), esBild(w), drKampfBild(w);
    for (int i = w.kampfZahl; i < int(w.plan.kampf.size()); i++) {
        auto& k = w.plan.kampf[i];
        if (k.boss == BA::Schleimkoenig) {  // schläft und blubbert
            V2 p = k.f.mitte() + V2{0, -k.f.halb().z * .3f};
            float hoch = .92f + .07f * sinf(w.takt * .04f);
            weich(T_SK, p, 0, 0, KOENIG_GROSS, hoch);
            stelle(T_KRONE, p, 1.68f * KOENIG_GROSS * hoch, .2f, KOENIG_GROSS * 1.15f);
        }
        riesenWarten(k, w.takt / 60.f);
        if (k.boss == BA::Wichtelturm) turmWartet(k.f.mitte() + V2{0, -k.f.halb().z * .3f}, w.takt / 60.f);
        if (k.boss == BA::Brummelyeti) yetiWartet(k.f.mitte() + V2{0, -k.f.halb().z * .3f}, w.takt / 60.f);
        if (k.boss != BA::Schuettelbaum) continue;
        Haltung h;  // döst vor sich hin
        h.roll = sinf(w.takt * .035f) * .05f, h.hoch = 1 + .03f * sinf(w.takt * .05f);
        schuettelbaumBild(k.f.mitte() + V2{0, -k.f.halb().z * .3f}, T_SB_KRONE, h);
    }
}
static void baumBild(const Welt& w, const Ding& d) {
    float dr = d.dreh * DEG2RAD + .25f * sinf(d.pos.x * 1.7f);
    if (d.fertig) {  // schüttelt sich und blüht
        float t = d.t, f = expf(-t * .07f);
        auto& l = stelle(T_APFELBAUM, d.pos, 0, dr, 1, 0, WHITE, t < 14 ? .8f * (1 - t / 14) : 0);
        l.form[0] = l.form[2] = 1 + .28f * f * cosf(t * .3f), l.form[1] = 1 - .2f * f * cosf(t * .3f);
        l.form[3] = .02f * sinf(w.takt * .03f + d.pos.x);
        if (const SigTon s = zielTon(w, d.pos); s.s > 0) sigAn(l, s), l.kipp += .07f * sigWackel(float(w.takt));
        return;
    }
    const int takte[STUFEN] = {260, 200, 160, 130};
    float rest = float(takte[int(w.stufe)] - d.t), hol = rest < 45 ? (45 - rest) / 45 : 0,
          wurf = d.nr < 16 ? 1 - d.nr / 16.f : 0;
    int blitz = d.wer >= 0 ? w.ge[d.wer].blitz : 0;
    auto& l =
        stelle(T_APFELBAUM_STAUB, d.pos, 0, dr, 1, -.1f * hol + .22f * wurf, WHITE, blitz > 0 ? .55f * blitz / 10 : 0);
    l.form[1] = 1 - .08f * hol + .02f * sinf(w.takt * .05f + d.pos.x);
    if (const SigTon s = zielTon(w, d.pos); s.s > 0) sigAn(l, s), l.kipp += .07f * sigWackel(float(w.takt));
    l.form[3] =
        .03f * sinf(w.takt * .04f + d.pos.x) + .1f * sinf(blitz * 1.3f) * (blitz > 0) + hol * .05f * sinf(w.takt * .9f);
}
static float apfelBogen(float f) { return 2.6f * (1 - f) + 6.4f * f * (1 - f); }
static void aepfelBild(const Welt& w) {
    for (auto& f : w.gf)
        if (f.lebt && f.apfel && !f.ball && !f.stern && f.t < f.ansage) {
            float v = float(f.t) / f.ansage;
            V2 p = f.nach + (f.pos - f.nach) * v;
            stelle(T_APFEL, p, apfelBogen(v), f.nr * 1.3f + f.t * .1f, f.gold ? 1.9f : 1.5f, f.t * .16f,
                   {255, 206, 72, 255}, f.gold ? .7f : 0);
        }
    for (auto& h : w.ha) {
        if (!h.lebt) continue;
        int rest = (h.saft ? 60 : 15) * TAKT - h.t;
        if (rest < 180 && rest / 8 % 2) continue;
        float auf = std::min(1.f, h.t / 12.f), y = fabsf(sinf(h.t * .22f)) * .8f * std::max(0.f, 1 - h.t / 40.f);
        if (h.fund == Fund::Herz)
            stelle(T_HERZCHEN, h.pos, .22f + y + .07f * sinf(w.takt * .08f), .5f * sinf(w.takt * .05f), 1.15f * auf, 0,
                   WHITE, .25f);
        else if (h.fund == Fund::Stern)
            stelle(T_STERNGROSS, h.pos, .55f + y + .07f * sinf(w.takt * .08f), .6f * sinf(w.takt * .05f), .62f * auf, 0,
                   WHITE, .2f);
        else if (h.saft)
            stelle(T_FLASCHE, h.pos, .05f + y, w.takt * .02f, 1.55f * auf, 0, {250, 80, 110, 255}, .62f);
        else if (w.boss.art == BA::Schleimkoenig)
            stelle(T_KUCHEN, h.pos, .02f + y, h.pos.x, .8f * auf);
        else
            stelle(T_APFEL, h.pos, .02f + y + .05f * sinf(w.takt * .08f + h.pos.x), h.pos.x * 2, 1.35f * auf);
    }
}
// Dorfleute sind Holzfiguren: sie wippen, hüpfen und winken im Ganzen
static bool schneeDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit);  // schnee.h
static bool dorfBild(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (woDorf(wer, tut, p, dreh, zeit) || grDorf(wer, tut, p, dreh, zeit) || gbDorf(wer, tut, p, dreh, zeit) || psDorf(wer, tut, p, dreh, zeit) || riesenDorf(wer, tut, p, dreh, zeit) || waldDorf(wer, tut, p, dreh, zeit) || schneeDorf(wer, tut, p, dreh, zeit) || goDorf(wer, tut, p, dreh, zeit) || esDorf(wer, tut, p, dreh, zeit) || glDorf(wer, tut, p, dreh, zeit) || wsDorf(wer, tut, p, dreh, zeit) || moDorf(wer, tut, p, dreh, zeit) || nbDorf(wer, tut, p, dreh, zeit) || qkDorf(wer, tut, p, dreh, zeit) || pgDorf(wer, tut, p, dreh, zeit) || hlDorf(wer, tut, p, dreh, zeit) || hsDorf(wer, tut, p, dreh, zeit) || gmDorf(wer, tut, p, dreh, zeit))
        return true;
    if (wer == "leuchtturm") return stelle(T_LT_TURM, p, 0, -.18f, .62f), true;  // weit hinten am Ufer
    int was = wer == "oma" ? T_OMA : wer == "fiete" ? T_FIETE : wer == "moewe" ? T_MOEWE : wer == "flaschenpost" ? T_FLASCHENPOST : wer == "linse" ? T_LINSE : wer == "fietekarren" ? T_SG_KARREN : -1;
    if (wer == "schuettelbaum") {
        Haltung h;
        h.dreh = dreh, h.roll = sinf(zeit * 2.2f) * .08f, h.hoch = 1 + .03f * sinf(zeit * 4.4f);
        schuettelbaumBild(p, T_SB_FREI, h);
        return true;
    }
    if (wer == "karren") {
        karrenBild(p, {sinf(dreh), cosf(dreh)}, 0, KUCHEN, 0);
        return true;
    }
    float h = fmodf(zeit * 1.6f + p.x * .37f, 1);  // hüpft auf der Stelle
    if (wer == "schleim") {
        weich(T_SCHLEIM, p, h > .4f ? 3.f * (h - .4f) * (1 - h) : 0, dreh, 1.2f, h > .4f ? 1.15f : .84f);
        return true;
    }
    if (wer == "schleimkoenig" || wer == "brunnen") {
        bool nass = wer == "brunnen";
        float s = nass ? .52f : KOENIG_GROSS, y = nass ? .35f + .06f * sinf(zeit * 2.4f) : 0,
              hoch = 1 + .07f * sinf(zeit * 3.4f);
        if (nass) stelle(T_BRUNNEN, p, 0, 0, 1.25f);
        weich(T_SK_FREI, p, y, dreh, s, hoch, .05f * sinf(zeit * 2));
        stelle(T_KRONE, p, y + 1.68f * s * hoch, dreh + .2f, s * 1.1f);
        return true;
    }
    if (was < 0) return false;
    float huepf = tut == "jubelt" ? fabsf(sinf(zeit * 6)) * .28f : 0;
    auto& l = stelle(was, p, huepf, dreh, 1.04f);
    l.form[1] = 1 + .018f * sinf(zeit * 2.6f + p.x) + huepf * .15f;
    if (tut == "winkt") l.form[3] = sinf(zeit * 5) * .11f;
    if (tut == "zittert") l.form[3] = sinf(zeit * 40) * .02f;
    return true;
}

// ---------- Gefahren am Boden: rot mit hellem Rand und Streifen, voll gefüllt heißt Treffer ----------
static void viereck(V2 a, V2 b, V2 c, V2 d, float y, Color f) {
    rlColor4ub(f.r, f.g, f.b, f.a);
    for (V2 q : {a, b, c, d, d, c, b, a}) rlTexCoord2f(6.5f / 8, .5f), rlVertex3f(q.x, y, q.z);  // von beiden Seiten
}
static const Color ROT{255, 70, 52, 255}, ROTHELL{255, 236, 214, 255};
static void gefahrBild(const Gefahr& f, int takt) {
    if (f.nass && !f.wirkt()) kreis(f.pos, .05f, f.r * .8f, {40, 30, 62, 120}, .5f, .5f);
    float v = std::min(1.f, float(f.t) / f.ansage), gleich = v > .8f ? .5f + .5f * sinf(takt * .9f) : 0;
    float a = std::min(1.f, f.t / 8.f);
    if (f.form == GF::Kreis) {
        if (f.wirkt() && !f.zeigt) return;
        kreis(f.pos, .052f, f.r, mitA(ROT, a * (.75f + .25f * gleich)), .2f, .24f);
        if (v > .06f) kreis(f.pos, .054f, f.r * v, mitA(ROT, .55f * a), .05f, .8f);
        kreis(f.pos, .056f, f.r + .05f, mitA(ROTHELL, a), .07f, 0);
        int n = std::max(6, int(f.r * 5));
        for (int i = 0; i < n; i++) {  // wandernde Zacken, auch ohne Farbe zu erkennen
            float w = i * 2 * PI / n + takt * .015f;
            V2 e{sinf(w), cosf(w)}, q{e.z, -e.x};
            V2 aus = f.pos + e * (f.r - .06f), in = f.pos + e * (f.r - .36f);
            viereck(aus + q * .1f, aus - q * .1f, in, in, .057f, mitA(ROTHELL, .9f * a));
        }
    } else if (f.form == GF::Ring) {
        if (!f.wirkt()) {
            kreis(f.pos, .052f, f.r, mitA(ROT, .45f * a), .12f, .18f);
            kreis(f.pos, .054f, std::max(.3f, f.r * v), mitA(ROT, .5f * a), .3f, .1f);
            kreis(f.pos, .056f, f.r + .05f, mitA(ROTHELL, a), .07f, 0);
        } else {
            kreis(f.pos, .054f, f.ring() + .5f, ROT, 1.f, 0);
            kreis(f.pos, .058f, f.ring() + .1f, ROTHELL, .22f, 0);
        }
    } else if (f.form == GF::Bahn) {
        V2 d = f.nach - f.pos, e = norm(d), q{e.z, -e.x};
        float l = laenge(d), b = f.breit, weg = f.wirkt() ? l * std::min(1.f, float(f.t - f.ansage) / f.dauer) : 0;
        auto bei = [&](float s, float r) { return f.pos + e * s + q * r; };
        viereck(bei(weg, b), bei(weg, -b), bei(l, -b), bei(l, b), .052f, mitA(ROT, a * (.34f + .2f * gleich)));
        if (!f.wirkt()) viereck(bei(0, b), bei(0, -b), bei(l * v, -b), bei(l * v, b), .054f, mitA(ROT, .42f * a));
        for (int s : {-1, 1})
            viereck(bei(weg, s * b), bei(weg, s * (b - .13f)), bei(l, s * (b - .13f)), bei(l, s * b), .056f,
                    mitA(ROTHELL, a));
        for (float s = fmodf(takt * .06f, 1.8f); s < l - .5f; s += 1.8f) {  // Winkel zeigen, wohin er rennt
            if (s < weg) continue;
            for (int k : {-1, 1})
                viereck(bei(s + .5f, 0), bei(s + .9f, 0), bei(s + .4f, k * b * .62f), bei(s, k * b * .62f), .057f,
                        mitA(ROTHELL, .75f * a));
        }
    } else {
        if (f.wirkt()) return;
        float m = atan2f(f.nach.x, f.nach.z), h = acosf(std::clamp(f.breit, -1.f, 1.f));
        const int N = 20;
        for (int i = 0; i < N; i++) {
            auto e = [&](int k, float r) {
                float w = m - h + 2 * h * k / N;
                return f.pos + V2{sinf(w), cosf(w)} * r;
            };
            viereck(e(i, 0), e(i, f.r), e(i + 1, f.r), e(i + 1, 0), .052f, mitA(ROT, a * (.34f + .2f * gleich)));
            viereck(e(i, 0), e(i, f.r * v), e(i + 1, f.r * v), e(i + 1, 0), .054f, mitA(ROT, .42f * a));
            viereck(e(i, f.r - .14f), e(i, f.r), e(i + 1, f.r), e(i + 1, f.r - .14f), .056f, mitA(ROTHELL, a));
        }
        for (int s : {-1, 1}) {
            float w = m + s * h;
            V2 e{sinf(w), cosf(w)}, q{e.z * .07f, -e.x * .07f};
            viereck(f.pos + q, f.pos - q, f.pos + e * f.r - q, f.pos + e * f.r + q, .056f, mitA(ROTHELL, a));
        }
    }
}

// ---------- Lebensleiste und Texte ----------
static void tauLeiste(const Welt& w);
static float kzMuede(const Welt& w) {  // so viel von den nötigen Füßen schläft schon
    const auto& u = w.knarz.fuss[size_t(w.knarz.dran)];
    return (float(w.kzSchlafen()) + (u.z == KZF_STECKT || u.z == KZF_DA ? std::min(1.f, u.muede) : 0.f)) / float(w.kzSoll());
}
static const char* wiName(const Welt& w);  // winde.h
static void bossLeiste(const Welt& w) {
    auto& b = w.boss;
    if (!bossDa(w) || b.z == BZ::Auftritt || b.z == BZ::Befreit) return;
    if (b.z == BZ::Zieht && b.art != BA::Knarz) return b.art == BA::Drache ? drLeiste(w) : b.art == BA::Staubkoenig ? stkLeiste(w) : tauLeiste(w);
    const float X = 380, Y = 44, B = 520, H = 24;
    float v = std::clamp(float(b.leben) / b.maxLeben, 0.f, 1.f);
    viewText(b.art == BA::Knarz && w.knarz.innen ? "Rappel, der Wecker" : b.art == BA::DreiWinde && w.winde.zahl == 1 ? wiName(w) : b.art == BA::Nimbus && w.nimbus.teil == NI_BAUCH ? "Der Urstaub" : w.bossWerte().name.c_str(), 640, 4, 34, {255, 238, 170, 255}, 1);
    DrawRectangleRounded({X - 5, Y - 5, B + 10, H + 10}, 1, 10, {40, 30, 62, 235});
    DrawRectangleRounded({X, Y, B, H}, 1, 10, {92, 76, 122, 255});
    auto balken = [&](float f, Color c) {
        if (f > .02f) DrawRectangleRounded({X, Y, std::max(H, B * f), H}, 1, 10, c);
    };
    balken(bLeiste, {255, 240, 214, 255});
    balken(v, w.bossSchild() ? Color{246, 190, 62, 255} : b.phase ? Color{255, 120, 60, 255} : Color{228, 74, 92, 255});  // Gold: gerade prallt alles ab
    DrawRectangleRounded({X + 10, Y + 4, std::max(0.f, B * v - 20), 5}, 1, 6, {255, 255, 255, 70});
    if (b.art == BA::Einsiedler || w.hatZiel()) {  // je Runde eine Kerbe
        const int n = w.bossRunden();
        for (int k = b.phase + 1; k < n; k++) DrawRectangleRounded({X + B * float(n - k) / float(n) - 3, Y - 5, 6, H + 10}, 1, 4, {40, 30, 62, 255});
    } else if (!b.phase)
        DrawRectangleRounded({X + B / 2 - 3, Y - 5, 6, H + 10}, 1, 4, {40, 30, 62, 255});
    if (w.zielFest()) return zielZeile(w);
    // Darunter füllt sich die Schwindelleiste. Voll: er sitzt da und kann nichts tun
    bool sitzt = b.z == BZ::Wanken;
    float s = sitzt ? 1 - float(b.t) / std::max(1, b.dauer) : std::min(1.f, b.art == BA::Kanonengolems && w.golem.turm ? w.golem.wackel : b.art == BA::Knarz && !w.knarz.innen ? kzMuede(w) : b.wanken);
    DrawRectangleRounded({X + 90, Y + H + 9, B - 180, 11}, 1, 8, {40, 30, 62, 215});
    if (s > .03f)
        DrawRectangleRounded({X + 92, Y + H + 11, std::max(8.f, (B - 184) * s), 7}, 1, 8,
                             sitzt ? Color{255, 226, 110, 255} : Color{150, 214, 255, 255});
    DrawTexturePro(tZeichen, zei(3), {X + 64, Y + H, 28, 28}, {}, 0, sitzt ? WHITE : Color{190, 200, 230, 255});
    // Wen er gerade im Blick hat, bekommt ein Ausrufezeichen
    if (b.ziel >= 0 && (b.z == BZ::Laeuft || (b.z == BZ::Angriff && b.t < b.ansage)) && !b.heu && w.sp[b.ziel].aktiv &&
        w.sp[b.ziel].z != SZ::Blase && !w.wahlZeit) {
        auto& p = w.sp[b.ziel];
        Vector2 m = bildOrt({p.pos.x, 2.9f, p.pos.z}, kam);
        float r = 20 + 2 * sinf(w.takt * .25f);
        m.y = std::max(m.y, 120.f);
        DrawCircleV(m, r + 3, WHITE);
        DrawCircleV(m, r, {235, 60, 60, 255});
        viewText("!", m.x, m.y - 20, 40, WHITE, 1);
    }
}
static void bossEreignis(const Welt& w, const Ereignis& e) {
    struct Texte {
        const char *da, *wie, *halb, *halb2, *frei;
    };
    static const Texte T[BOSSE] = {
        {"Der Schüttelbaum!", "Schlagt ihm die Goldäpfel zurück", "Alle Äpfel weg!", "Jetzt dreht er richtig auf",
         "Er blüht wieder!"},
        {"Der Schleimkönig!", "Schießt ihm seine Pilze zurück", "Plopp! Zwei Könige!",
         "Da kullert ihre Krone!", "Er ist wieder fröhlich!"},
        {"Der große Anklopfer!", "Rennt er los, zieht am Seil neben dem Tor", "Jetzt holt er einen Baumstamm!",
         "Spannt das Seil in seiner Bahn", "Endlich ist der Eimer ab!"},
        {"Der alte Baumriese!", "Steckt sein Ast fest, haut ihn ab", "Jetzt kommen die Wurzeln!",
         "Lockt sie zusammen", "Er ist aufgewacht!"},
        {"Der Wichtelturm!", "Rollt ihm die Schneekugel unter die Füße", "Jetzt sind es zwei Türme!",
         "Sie halten mehr aus: Macht die Kugel groß", "Endlich Feierabend!"},
        {"Der Brummelyeti!", "Rollt er, lockt ihn in ein Feuer", "Er pustet die Feuer aus!",
         "Zündet eine an und lockt ihn hinein", "Er war nur ganz durchgefroren!"},
        {"Der Knochenritter!", "Er stellt sich gern unter die Kronleuchter", "Hoppla! Der Kopf ist ab!",
         "Fangt ihn, er hüpft davon", "Der Kopf ist wieder dran!"},
        {"Die Kanonengolems!", "Liegt eine Kugel da? Haut sie zurück!", "Jetzt stapeln sie sich!",
         "Haut ihnen unten die Würfel heraus", "Peng! Buntes Feuerwerk!"},
        {"Der Einsiedler!", "Sein Haus ist hart, aber der Moorkrake hilft", "Er zieht um!",
         "Klappt die Truhe zu, hängen zwei Schlösser dran", "Er wollte nur ein Zuhause!"},
        {"Der Drache!", "Seine Nase mag keine Knallfässer", "Er hebt ab!",
         "Da oben kitzeln ihn nur Funken", "Endlich ist die Nase frei!"},
        {"Der Staubkönig!", "Kristalle nähren seinen Mantel", "Er wächst! Und ihr auch!",
         "In seiner Faust steckt ein Klangstein", "Er hört die ganze Musik!"},
        {"Kettenkarl!", "Steckt die Kugel fest, haut drauf", "Jetzt fegt er mit der Kette!",
         "Springt mit B drüber", "Karl jubelt euch zu!"},
        {"Hammerhans!", "Sein Helm ist hart wie ein Amboss", "Er setzt einen neuen Helm auf!",
         "Jetzt reißt er auch den Boden auf", "Hans klatscht für euch!"},
        {"Bumerang-Bert!", "Kommt sein Bumerang zurück: A!", "Jetzt wirft er zwei!",
         "Schlagt sie ihm an den Hut", "Bert zieht den Hut vor euch!"},
        {"Der Goldritter!", "Er kann alles, was die anderen können", "Jetzt macht er Ernst!",
         "Ihr kennt jeden seiner Angriffe schon", "Der Goldritter verneigt sich!"},
        {"Der Klunkerkönig!", "Das Publikum hält Torten bereit", "Jetzt wird er richtig wütend!",
         "Seht ihr, wie sein Mantel funkelt?", "Ihr seid die Helden der Arena!"},
        {"Rüdiger, der Riesenwurm!", "Einer hüpft, ein anderer wirft die Melone", "Jetzt ist er richtig wach!",
         "Er zieht alles an und klatscht mit dem Schwanz", "Er schläft, und keiner hört ihn!"},
        {"Königin Rasselina!", "Ihre Rassel ist voller Staub", "Mama, wir auch!",
         "Alle Kinder rasseln mit", "Endlich schlafen alle!"},
        {"Knarz, das Haus auf Beinen!", "Haut auf den Fuß, der feststeckt", "Hinein in die Stube!",
         "Springt mit B über den großen Zeiger", "Knarz schläft endlich!"},
        {"König Großmaul!", "Reißt er das Maul auf, klemmt einen Balken hinein", "Jetzt bekommt er Schluckauf!",
         "Balken ins Maul, dann haut auf den wehen Zahn", "Hinein, zum Zähneputzen!"},
        {"Bohrmaschine Berta!", "Läutet eine Glocke und lauft weg", "Jetzt gräbt sie Tunnel!",
         "Läutet, auch wenn sie unten ist", "Endlich Feierabend!"},
        {"Opa Granit!", "Lockt die Faust ins Moos, dann den Arm hinauf", "Hatschi! Jetzt wackelt der Berg!",
         "Einer kitzelt den Daumen, die anderen klettern", "Endlich ist es still!"},
        {"Die drei Winde!", "Nur wenn alle drei zugleich müde sind, schlafen sie ein", "Der Sturm dreht sich!",
         "Außen zieht jetzt der Wind im Kreis", "Pssst! Alle drei schlafen!"},
        {"Nimbus, der Himmelswal!", "Vor dem großen Hicks halten sich alle fest", "Der sitzt aber fest!",
         "Jetzt kommen die Hickse schneller", "Der Pfropf ist draußen!"}};
    auto t = T[std::clamp(int(w.boss.art) - 1, 0, BOSSE - 1)];
    if (w.plan.arena && w.boss.art == BA::Knochenritter) t.wie = "Geht zur Seite, wenn er wirft";  // hier hängen keine Leuchter
    if (w.plan.arena && w.boss.art == BA::Schleimkoenig) t.halb2 = "Schießt auch ihnen die Pilze zurück";  // hier kullert keine Krone
    auto gross = [&](const char* a, const char* b, float z) {
        snprintf(banner, 64, "%s", a), snprintf(banner2, 64, "%s", b);
        bannerZeit = z;
    };
    const Color LAUB{150, 176, 110, 255}, WEISS{255, 250, 232, 255}, LILA{206, 176, 246, 255};
    switch (e.art) {
        case EA::BossDa:
            if (std::none_of(w.ereignisse.begin(), w.ereignisse.end(), [](auto& q) { return q.art == EA::Neustart; }))
            {
                static const char* const WIE[WINDE][2] = {{"Husch!", "Haltet ihm einen Windsack hin"}, {"Pusta!", "Holt sie Luft, werft ihr ein Kissen in den Mund"}, {"Wirbel!", "Haltet sein Band zu zweit fest"}};
                if (w.boss.art == BA::DreiWinde && w.winde.zahl == 1) gross(WIE[size_t(w.winde.wer[0])][0], WIE[size_t(w.winde.wer[0])][1], 210);
                else if (w.boss.art == BA::Nimbus && w.nimbus.teil == NI_MAUL) gross("Er hat Durst!", "Holt er Luft, werft ihm Regenwolken ins Maul", 210);
                else if (w.boss.art == BA::Nimbus && w.nimbus.teil == NI_BAUCH) gross("Der Urstaub!", "Deinen eigenen Schatten triffst du nicht: Tauscht!", 210);
                else gross(t.da, t.wie, 210);
            }
            bLeiste = 1;
            break;
        case EA::BossWirkt:
            wackel = std::max(wackel, .6f);
            plus(FA::Ring, e.pos, .07f, e.wert * 1.15f, 20, {255, 240, 210, 255});
            ringsum(FA::Staub, e.pos, .3f, 16, 1.2f, 30, WEISS, e.wert * .04f, .02f);
            ringsum(FA::Staub, e.pos, 1.4f, 10, .5f, 40, LAUB, e.wert * .05f, .05f);
            break;
        case EA::BossPrallt:
            wackel = std::max(wackel, .6f);
            plus(FA::Ring, e.pos, .07f, e.wert * 2, 18, WEISS);
            ringsum(FA::Staub, e.pos, .3f, 12, 1.1f, 28, WEISS, .1f, .02f);
            ringsum(FA::Stern, e.pos, 2.4f, 5, .5f, 34, WHITE, .07f, .05f);
            break;
        case EA::BossWandel:
            if (w.boss.art == BA::Baumriese && w.boss.phase > 1) gross("Seine Äste sind wieder da!", "", 150);
            else if (w.boss.art == BA::Schleimkoenig && w.boss.phase > 1) gross("Jetzt sind sie richtig sauer!", "", 150);
            else if (w.boss.art == BA::Brummelyeti && w.boss.phase > 1) gross("Oh, eine Wolke mit Eiszapfen!", "", 150);
            else if (w.boss.art == BA::Drache && w.boss.phase > 1) gross("Jetzt kitzelt es richtig!", "Unten knallt es, oben funkt es", 150);
            else if (w.boss.art == BA::Knochenritter && w.boss.phase > 1) gross("Jetzt ist er wütend!", w.plan.arena ? "Haltet zusammen!" : "Leuchter und Kopf, beides hilft", 150);
            else if (w.boss.art == BA::Einsiedler && w.boss.phase > 1) gross("Er zieht noch einmal um!", "Ein Schiff! Der Anker sitzt locker", 150);
            else if (w.boss.art == BA::DreiWinde && w.boss.phase > 1) gross("Noch einmal, ihr drei!", "Husch rennt jetzt zweimal", 150);
            else if (w.boss.art == BA::Nimbus && w.nimbus.teil == NI_MAUL) gross("Noch mehr Durst!", "Einen Schluck mehr als eben", 150);
            else if (w.boss.art == BA::Nimbus && w.nimbus.teil == NI_BAUCH) gross("Die Schatten sind wieder da!", "Jetzt tauschen sie untereinander", 150);
            else gross(t.halb, t.halb2, 150);
            wackel = std::max(wackel, .5f);
            break;
        case EA::BossFrei:
            torBrach = false;
            wackel = 1;
            bannerZeit = 0;
            worte.clear();
            gross(w.boss.art == BA::DreiWinde && w.winde.zahl == 1 ? "Gääähn! Aber die anderen pusten noch!" : w.boss.art == BA::Nimbus && w.nimbus.teil ? w.nimbus.teil == NI_MAUL ? "Schluck! Hinein mit euch!" : "Huuuch! Der Schluckauf ist weg!" : t.frei, "", 170);
            plus(FA::Funke, e.pos, 1.5f, 11, 40, {255, 250, 220, 255});
            for (int i = 0; i < 4; i++) plus(FA::Ring, e.pos, .07f, 4.f + i * 3, 30 + i * 9.f, {255, 244, 190, 255});
            for (int k = 0; k < 3; k++) {
                ringsum(FA::Staub, e.pos, 1.f + k, 12, 1.7f, 60, LILA, .09f + k * .03f, .05f);
                ringsum(FA::Stern, e.pos, 1.f + k, 9, .6f, 70, WHITE, .07f + k * .03f, .1f);
            }
            break;
        case EA::Einschlag:
            plus(FA::Ring, e.pos, .07f, e.wert * 1.2f, 14, {255, 236, 210, 255});
            ringsum(FA::Staub, e.pos, .15f, 5, .7f, 22, WEISS, .05f, .015f);
            ringsum(FA::Funke, e.pos, .3f, 5, .4f, 20, {255, 110, 90, 255}, .08f, .09f);
            break;
        case EA::Abprall:
            plus(FA::Ring, e.pos, 1.2f, 1.1f, 10, {214, 214, 230, 255});
            break;
        case EA::BaumFrei:
            plus(FA::Funke, e.pos, 1.5f, 6, 26, {255, 220, 236, 255});
            plus(FA::Ring, e.pos, .07f, 3.2f, 28, {255, 200, 220, 255});
            ringsum(FA::Staub, e.pos, 2.4f, 10, 1.3f, 40, LILA, .09f, .04f);
            ringsum(FA::Stern, e.pos, 2.2f, 8, .45f, 50, WHITE, .07f, .07f);
            if (worte.size() < 5) worte.push_back({"Er blüht!", e.pos, 0, {255, 206, 226, 255}});
            break;
        case EA::Imbiss:
            if (worte.size() < 5) worte.push_back({"Mjam!", e.pos, 0, {255, 170, 160, 255}});
            ringsum(FA::Funke, e.pos, .8f, 6, .4f, 26, {255, 130, 120, 255}, .05f, .07f);
            break;
        default:
            break;
    }
}
static void turmEffekte(const Welt& w);
static void bossEffekte(const Welt& w) {  // was von Takt zu Takt fliegt
    if (!bossDa(w)) return;
    auto& b = w.boss;
    V2 p = bossOrt(w);
    const Color LAUB{150, 176, 110, 255}, LILA{206, 176, 246, 255};
    if (b.z == BZ::Wanken && b.t == 1) {
        if (viewHilfen == 1 && !w.zielFest()) worte.push_back({"Jetzt!", p, 0, {255, 232, 120, 255}});
        ringsum(FA::Stern, p, 3.6f, 10, .6f, 40, WHITE, .1f, .06f);
    }
    if (b.art == BA::Schleimkoenig) {
        if (b.z == BZ::Auftritt && b.t == 34) wackel = 1, spritzer(p, 3.5f, 18);
        if (b.z == BZ::Wandel && b.t == 90) wackel = std::max(wackel, .8f), spritzer(p, 3.5f, 22);
        if (b.z == BZ::Befreit && (b.t == 2 || b.t == 150)) spritzer(p, 3, 20);
        if (b.z == BZ::Befreit && b.t < 500 && b.t % 11 == 0)
            plus(FA::Funke, p + V2{zf() * 4 - 2, zf() * 2 - 1}, .4f, .4f, 50, {150, 236, 170, 255}, {0, .05f, 0});
        return;
    }
    if (b.art == BA::Wichtelturm) return turmEffekte(w);
    if (b.art != BA::Schuettelbaum) return;
    if (b.z == BZ::Auftritt && (b.t == 64 || (b.t < 40 && b.t % 5 == 0))) {
        if (b.t == 64) wackel = std::max(wackel, .8f);
        ringsum(FA::Staub, p, b.t == 64 ? .3f : 2.6f, b.t == 64 ? 14 : 2, 1.1f, 30, LILA, b.t == 64 ? .13f : .04f,
                .02f);
    }
    if (b.z == BZ::Wandel && b.t == 80) {  // Blätter und Äpfel fallen auf einen Schlag
        wackel = std::max(wackel, .8f);
        for (int k = 0; k < 3; k++) ringsum(FA::Staub, p, 2.4f + k * .5f, 14, 1.f, 50, LAUB, .08f + k * .04f, .04f);
        ringsum(FA::Funke, p, 2.6f, 16, .8f, 50, {255, 80, 70, 255}, .13f, .06f);
    }
    if (b.z == BZ::Wandel && b.t == 154) wackel = std::max(wackel, .7f);
    if (b.z == BZ::Angriff && b.angriff == 2 && b.t > b.ansage && b.t % 2 == 0)
        ringsum(FA::Staub, p, .2f, 2, .9f, 24, {255, 250, 232, 255}, .07f, .02f);
    if (b.z == BZ::Angriff && b.angriff == 0 && b.t < 24 && b.t % 4 == 0)
        ringsum(FA::Staub, p, 2.8f, 2, .6f, 30, LAUB, .06f, .02f);
    if (b.z == BZ::Befreit && b.t < 500 && b.t % 9 == 0)  // Blütenblätter rieseln
        plus(FA::Funke, p + V2{zf() * 3 - 1.5f, zf() * 2 - 1}, 3.2f, .34f, 70, {255, 196, 216, 255},
             {zf() * .02f - .01f, .02f, 0});
}
