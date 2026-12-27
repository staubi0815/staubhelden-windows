// Moorkrake: Tümpel, Kopf, Arme, Pfeffersäcke. Wird nur von view.cpp eingebunden.
static const Color ROSIG{255, 170, 190, 255}, TINTE{74, 52, 112, 255};
static bool krakeLaeuft(const Welt& w) { return w.spiel.art == SA::Krake && !w.gewonnen && w.kampf >= 0; }
static int krakePlatz(const Welt& w) {
    for (size_t k = 0; k < w.plan.kampf.size(); k++)
        if (w.plan.kampf[k].spiel == SA::Krake) return int(k);
    return -1;
}
static bool krakeFrei(const Welt& w) {
    return krakeLaeuft(w) ? w.krake.frei : w.kampf < 0 && w.kampfZahl > krakePlatz(w);
}
// Ein Arm aus lauter Gliedern, vorn dünner. weit: so weit wölbt er sich, welle: wie stark er sich schlängelt
static void krakeArm(Vector3 a, Vector3 b, float weit, float dick, float welle, float zeit, bool frei,
                     Color ton = WHITE, float ts = 0) {
    const int N = std::clamp(int(laenge(V2{b.x - a.x, b.z - a.z}) / .72f), 17, 30);
    const V2 r = norm(V2{b.x - a.x, b.z - a.z}), quer{r.z, -r.x};
    const Vector3 m{(a.x + b.x) * .5f, std::max(a.y, b.y) + weit, (a.z + b.z) * .5f};
    for (int k = 0; k < N; k++) {
        const float s = float(k) / (N - 1), t = 1 - s, w = welle * s * sinf(s * 7 - zeit * .09f);
        const V2 p{t * t * a.x + 2 * s * t * m.x + s * s * b.x + quer.x * w,
                   t * t * a.z + 2 * s * t * m.z + s * s * b.z + quer.z * w};
        stelle(frei ? T_GLIED_FREI : T_GLIED, p, t * t * a.y + 2 * s * t * m.y + s * s * b.y, atan2f(r.x, r.z),
               dick * (1 - .6f * s), 0, ton, ts);
    }
}
static void krakeBild(const Welt& w, const Ding& d) {
    const int platz = krakePlatz(w);
    if (platz < 0 || !imBlick(d.pos, 40)) return;
    auto& k = w.krake;
    const V2 o = d.pos;
    const float T = w.takt;
    const bool an = krakeLaeuft(w), frei = krakeFrei(w);
    stelle(T_MOOR, o, 0, 0, 1);
    for (int i = 0; i < 4; i++)
        stelle(T_SEEROSE, o + V2{(i - 1.5f) * 3.1f, 2.6f - .9f * (i == 0 || i == 3) + .3f * (i % 2)},
               .02f + .015f * sinf(T * .03f + i), i * 1.9f, .8f);
    // Vorher schauen nur die Augen aus dem Wasser
    static float hoch = -2.5f;
    float soll = frei ? .1f : !an ? -2.5f : w.spiel.runde == 0 && w.spiel.t < 20 && !k.frei ? -3.2f : -.1f;
    hoch += (soll - hoch) * (soll > hoch ? .09f : .05f);
    float streck = 1 + .02f * sinf(T * .05f), schief = 0, blick = 0;
    int was = frei ? T_KRAKE_FREI : k.maul > 0 && an ? T_KRAKE_AUF : T_KRAKE_ZU;
    V2 mitte{};
    int n = 0;
    for (auto& p : w.sp)
        if (p.aktiv && laenge(p.pos - o) < 30) mitte = mitte + p.pos, n++;
    if (n) blick = std::clamp((mitte.x / n - o.x) / 14, -.45f, .45f);
    Color ton = WHITE;
    float ts = 0;
    if (an) {
        if (k.niest > 0 && k.niest < 80)  // holt immer tiefer Luft
            was = T_KRAKE_AUF, streck = 1 + .3f * k.niest / 80.f + .04f * sinf(k.niest * .5f), blick = 0;
        else if (k.niest >= 80 && k.niest < 120) {
            const float f = (k.niest - 80) / 40.f;
            streck = .62f + .38f * f + .2f * sinf(f * 14) * (1 - f), ton = WHITE, ts = .7f * (1 - f);
        } else if (k.mampft > 0)
            streck = 1 + .16f * sinf(k.mampft * .7f);
        if (k.kitzel > 0) schief = .12f * sinf(T * .5f) * std::min(1.f, k.kitzel / 20.f);
        if (k.maul > 0 && k.maul < 100 && k.maul / 12 % 2) ts = .35f;  // gleich geht es zu
    } else if (frei)
        streck = 1 + .05f * sinf(T * .11f), schief = .06f * sinf(T * .055f);
    weich(was, o + V2{0, .9f}, hoch + .06f * sinf(T * .045f), blick, 1.12f, streck, schief, ton, ts);
    if (!frei) leuchte(o + V2{0, 3}, 7, .45f);
    // Arme zum Klatschen und Greifen
    if (an)
        for (auto& a : k.arm) {
            if (a.z == AZ::Weg) continue;
            Vector3 fuss{a.fuss.x, -.3f, a.fuss.z},
                oben{a.fuss.x + (a.spitze.x - a.fuss.x) * .5f, 5.4f, a.fuss.z + (a.spitze.z - a.fuss.z) * .5f},
                da{a.spitze.x, .36f, a.spitze.z};
            const float f = std::min(1.f, float(a.t) / a.dauer);
            switch (a.z) {
                case AZ::Ansage: {
                    const float auf = std::min(1.f, a.t / 26.f),
                                zu = powf(std::max(0.f, (a.t - a.dauer + 11) / 11.f), 2);
                    Vector3 v = Vector3Lerp({fuss.x, -.4f, fuss.z}, oben, 1 - (1 - auf) * (1 - auf));
                    v = Vector3Lerp(v, da, zu);
                    krakeArm(fuss, v, 1.6f * auf * (1 - zu) + .5f * zu, 1.75f, .5f * (1 - zu), T, false,
                             {255, 110, 90, 255}, f > .6f ? .3f : 0);
                    break;
                }
                case AZ::Liegt: {
                    const float zug = a.zug, zerrt = a.zieht ? 1 : 0;
                    const V2 r = norm(a.spitze - a.fuss);
                    da.x += r.x * zug * 1.1f + .12f * zerrt * sinf(T * .9f), da.z += r.z * zug * 1.1f;
                    da.y += .25f * expf(-a.t * .1f) * fabsf(sinf(a.t * .4f));
                    krakeArm(fuss, da, .45f - .35f * zug, 1.75f - .35f * zug, .34f * (1 - .8f * zug), T, false,
                             {255, 226, 120, 255}, a.zieht ? .2f + .35f * zug : .1f + .1f * sinf(T * .16f));
                    break;
                }
                case AZ::Zurueck: {
                    const float g = std::min(1.f, a.t / 40.f);
                    const Vector3 v = Vector3Lerp(da, {fuss.x, -1.2f, fuss.z}, g * g);
                    krakeArm(fuss, {v.x, v.y + 5 * g * (1 - g), v.z}, 1.f * (1 - g), 1.75f * (1 - .3f * g), .5f, T,
                             false);
                    break;
                }
                case AZ::Greift: {
                    const float zu = powf(std::max(0.f, (a.t - a.dauer + 9) / 9.f), 2), auf = std::min(1.f, a.t / 24.f);
                    Vector3 v{a.spitze.x + .7f * sinf(T * .13f) * (1 - zu), 3.7f,
                              a.spitze.z + .5f * cosf(T * .13f) * (1 - zu)};
                    v = Vector3Lerp(Vector3Lerp(fuss, v, auf), {da.x, .8f, da.z}, zu);
                    krakeArm(fuss, v, 1.8f * auf, 1.6f, .3f, T, false, {190, 120, 255, 255}, .25f);
                    break;
                }
                case AZ::Haelt: {
                    const float g = std::min(1.f, a.t / 14.f);
                    krakeArm(fuss, {da.x + .3f * sinf(T * .1f), .8f + 1.4f * g, da.z}, 1.9f, 1.6f, .3f, T, false,
                             {190, 120, 255, 255}, .15f);
                    break;
                }
                default:
                    break;
            }
        }
    // Zwei Arme halten die Bewohner in die Luft, später winken sie
    int nr = 0;
    for (size_t q = 0; q < w.dinge.size(); q++) {
        if (w.dinge[q].art != DA::Bewohner || q >= w.plan.dinge.size() || !w.plan.dinge[q].gefangen) continue;
        const float s = nr++ ? 1.f : -1.f, wipp = sinf(T * .07f + s);
        const bool haelt = w.dinge[q].gefangen;
        const Vector3 a{o.x + s * 3.4f, -.3f, o.z + .9f}, b{o.x + s * (4.7f + .35f * wipp),
                                                            haelt  ? 2.6f + .4f * wipp
                                                            : frei ? 3.6f + .3f * wipp
                                                                   : -.6f,
                                                            o.z + 1.7f + .3f * wipp};
        if (haelt || frei) krakeArm(a, b, haelt ? 1.2f : .8f, 1.3f, frei ? .5f : .2f, T * (frei ? 1.6f : 1), frei);
        if (haelt) {
            bewohnerBild(bewohnerArt(w, w.dinge[q]), {b.x, b.z + .15f}, .3f * wipp, T / 60, false, true);
            lagen.back().ort[1] += b.y - .1f, lagen.back().form[3] = .3f * wipp;
        }
    }
    // Tinte fliegt
    for (auto& f : w.gf)
        if (f.lebt && f.tinte && f.t < f.ansage) {
            const float u = float(f.t) / f.ansage;
            const V2 p = f.nach + (f.pos - f.nach) * u;
            auto& l =
                stelle(T_GLIED, p, 1.6f * (1 - u) + 17.f * u * (1 - u) + .2f, T * .1f, 1.15f, T * .13f, TINTE, .85f);
            l.form[1] = 1.1f;
        }
}
static bool krakeBewohner(const Welt& w, const Ding& d) {  // wahr: hängt noch am Arm oder fliegt gerade in Sicherheit
    if (d.gefangen) return true;
    const size_t q = size_t(&d - w.dinge.data());
    if (!d.fertig || d.t > 44 || q >= w.plan.dinge.size() || !w.plan.dinge[q].gefangen) return false;
    const float u = d.t / 45.f;
    const V2 von = w.plan.dinge[q].pos + V2{0, 1.8f};
    bewohnerBild(bewohnerArt(w, d), von + (d.pos - von) * u, u * 6.28f, w.takt / 60.f, false, true);
    lagen.back().ort[1] = 2.6f * (1 - u) + 9 * u * (1 - u);
    return true;
}
static float krakeDeck(const Welt& w, int i) {  // so hoch hält er diesen Helden
    if (!krakeLaeuft(w)) return 0;
    for (auto& a : w.krake.arm)
        if (a.z == AZ::Haelt && a.wen == i && w.sp[i].fest > 0)
            return std::min(1.f, a.t / 14.f) * (1.25f + .22f * sinf(w.takt * .14f));
    return 0;
}
static void krakeSpur(const Welt& w) {
    if (krakePlatz(w) < 0) return;
    const Ding* d = w.krakeDing();
    if (!d) return;
    if (w.takt % 30 == 0 && imBlick(d->pos, 34))  // es blubbert
        plus(FA::Ring, d->pos + V2{(zf() - .5f) * 9, 1.4f + 2.2f * zf()}, .08f, .5f + .5f * zf(), 34,
             {214, 246, 226, 255});
    if (!krakeLaeuft(w)) return;
    if (w.krake.maul > 0 && w.takt % 7 == 0)
        plus(FA::Funke, d->pos + V2{(zf() - .5f) * 2, 3}, 1.2f, .25f, 20, WHITE, {(zf() - .5f) * .05f, .05f, .02f});
    if (w.krake.niest > 10 && w.krake.niest < 80 && w.takt % 3 == 0) {  // saugt Luft ein
        const float a = 3.14f * zf();
        plus(FA::Funke, d->pos + V2{6 * cosf(a), 3 + 4 * sinf(a)}, 1.6f, .24f, 22, {226, 214, 250, 255},
             {-.16f * cosf(a), 0, -.13f * sinf(a)});
    }
}
static void krakeBoden(const Welt& w) {
    if (!krakeLaeuft(w)) return;
    const float T = w.takt;
    for (auto& a : w.krake.arm)
        if (a.z == AZ::Liegt) {
            kreis(a.spitze, .06f, 1.7f + .1f * sinf(T * .16f), {255, 222, 110, 255}, .14f, .2f);
            if (a.zug > 0) kreis(a.spitze, .065f, 1.7f * a.zug, {150, 255, 150, 255}, .08f, .35f);
        }
    for (auto& s : w.steine)
        if (s.t >= 0 && s.r < 0) {
            const float f = float(s.t) / s.dauer;
            kreis(s.von + (s.nach - s.von) * f, .05f, .5f, {40, 30, 62, 120}, .3f, .5f);
        }
}
static void krakeZeichen(const Welt& w) {
    if (!krakeLaeuft(w) || w.wellenPause > 0 || w.wahlZeit || w.krake.niest > 0) return;
    auto& k = w.krake;
    const bool auf = k.maul > 0 && k.happen < k.soll;
    int traeger = 0, text = 0;
    bool ring = false;
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        if (!p.aktiv) continue;
        traeger += p.stein;
        if (!viewArt[i] || p.z == SZ::Blase || p.fest > 0) continue;
        const int arm = w.armBei(p.pos);
        if (auf && p.stein) {
            Vector2 m = bildOrt({p.pos.x, 3.4f, p.pos.z}, kam);
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 16, 130.f, 560.f)}, 0, viewArt[i] == 2,
                       text++ ? "" : "hineinwerfen!", w.takt * 2, false, true);
        } else if (arm >= 0 && !ring) {
            ring = true;
            auto& a = k.arm[arm];
            Vector2 m = bildOrt({a.spitze.x, 2.f, a.spitze.z}, kam);
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 16, 205.f, 560.f)}, a.zug, viewArt[i] == 2,
                       "halten und ziehen!", w.takt, a.zieht != 0, false);
        }
    }
    for (auto& a : k.arm)
        if (a.z == AZ::Liegt && !a.zieht && !ring && !auf) hinPfeil(a.spitze, 1.6f, GOLDGELB, w.takt);
    if (auf) hinPfeil(k.ort + V2{0, 1.6f}, 3.9f, {150, 236, 130, 255}, w.takt * 1.7f);
    if (k.soll - k.happen > traeger)
        for (auto& d : w.dinge) {
            if (d.art != DA::Steine || d.nr <= 0 || !w.katapultHier(d)) continue;
            bool nah = false;
            for (int i = 0; i < 4; i++) nah |= w.sp[i].aktiv && viewArt[i] && w.dingBei(i) == int(&d - w.dinge.data());
            if (!nah) hinPfeil(d.pos, 1.9f, auf ? Color{150, 236, 130, 255} : Color{236, 226, 250, 255}, w.takt);
        }
}
static void krakeZeile(const Welt& w) {
    auto& k = w.krake;
    viewText(k.frei               ? "Er war nur verstaubt!"
             : w.spiel.runde == 0 ? "Der Moorkrake!"
             : k.niest > 80       ? "Hatschi!"
             : k.niest > 0        ? "Gleich niest er!"
             : k.maul > 0         ? TextFormat("Maul auf! Pfeffer hinein!  %d von %d", k.happen, k.soll)
                                  : TextFormat("Zieht an seinem Arm!  Pfeffer %d von %d", k.happen, k.soll),
             640, 8, 30, WHITE, 1);
}
static bool krakeEreignis(const Welt& w, const Ereignis& e) {
    if (krakePlatz(w) < 0) return false;
    const V2 o = e.pos;
    auto sagt = [&](const char* t, V2 p, Color c) {
        for (auto& q : worte)
            if (q.t == t && q.zeit < 40) return;  // nicht zweimal übereinander
        if (worte.size() < 5) worte.push_back({t, p, 0, c});
    };
    const V2 kopf = w.krake.ort, ruf = kopf + V2{8.4f, .6f};  // Rufe neben dem Kopf, darüber steht die Meldung
    switch (e.art) {
        case EA::SteinDa:
            ringsum(FA::Staub, o, .5f, 5, .4f, 18, {236, 216, 176, 255}, .05f, .02f);
            if (!pfefferTipp && krakeLaeuft(w) && w.krake.maul <= 0)
                pfefferTipp = true, melden("Pfeffer! Wartet, bis er das Maul aufreißt", {255, 236, 190, 255}, 220);
            return true;
        case EA::SpielRunde:
            if (!krakeLaeuft(w)) return false;
            if (e.wert > 1)
                melden(e.wert < 3 ? "Vorsicht, jetzt greift er zu!" : "Jetzt spuckt er auch noch Tinte!", GOLDGELB,
                       200);
            return true;
        case EA::KrakeDa:
            wackel = std::max(wackel, .8f);
            for (int i = 0; i < 3; i++)
                plus(FA::Ring, o + V2{0, 1.6f}, .09f, 3.f + i * 2.4f, 30 + i * 9.f, {226, 250, 236, 255});
            ringsum(FA::Funke, o + V2{0, 1.4f}, .4f, 22, .5f, 40, {150, 214, 190, 255}, .14f, .2f);
            sagt("BLUBB!", ruf, {190, 246, 214, 255});
            return true;
        case EA::KrakeHolt:
            return true;
        case EA::KrakeKlatscht:
            wackel = std::max(wackel, .8f);
            for (float s : {.45f, .72f, 1.f}) {
                const V2 p = e.nach + (o - e.nach) * s;
                ringsum(FA::Staub, p, .25f, 7, .8f, 26, {196, 206, 160, 255}, .12f, .03f);
            }
            plus(FA::Ring, o, .07f, 2.8f, 18, WHITE);
            sagt("KLATSCH!", e.nach + (o - e.nach) * .45f, WHITE);
            return true;
        case EA::KrakeZieht:
            sagt("Hau ruck!", kopf + (o - kopf) * .5f + V2{0, -2.2f}, GOLDGELB);
            return true;
        case EA::KrakeHaelt:
            plus(FA::Ring, o, .6f, 2.f, 18, {214, 160, 255, 255});
            return true;
        case EA::KrakeMaul:
            wackel = std::max(wackel, .6f);
            plus(FA::Funke, o, .8f, 3.f, 12, WHITE);
            ringsum(FA::Stern, o, .8f, 9, .4f, 34, WHITE, .1f, .1f);
            sagt("Autsch!", ruf, ROSIG);
            return true;
        case EA::KrakeSchnapp:
            sagt("Mmmpf!", ruf, {214, 200, 236, 255});
            return true;
        case EA::KrakeHappen:
            plus(FA::Funke, kopf + V2{0, 2}, 1.4f, 3.4f, 12, WHITE);
            ringsum(FA::Funke, kopf + V2{0, 2}, 1.2f, 14, .22f, 34, {92, 72, 74, 255}, .11f, .1f);
            ringsum(FA::Stern, kopf + V2{0, 2}, 1.6f, 5, .36f, 30, WHITE, .07f, .1f);
            sagt(int(e.wert) > 0 ? "Schluck!" : "Uiuiui, scharf!", ruf, GOLDGELB);
            return true;
        case EA::KrakeZu:
            ringsum(FA::Funke, kopf + V2{0, 2}, 1.f, 10, .2f, 26, {92, 72, 74, 255}, .1f, .08f);
            sagt("Maul zu!", ruf, WHITE);
            melden("Erst am Arm ziehen, dann werfen!", {255, 236, 190, 255}, 170);
            return true;
        case EA::KrakeKitzel:
            sagt(w.takt % 2 ? "Hihihi!" : "Das kitzelt!", ruf, ROSIG);
            return true;
        case EA::KrakeSpuckt:
            ringsum(FA::Funke, kopf + V2{0, 2}, 1.4f, 14, .34f, 26, TINTE, .12f, .14f);
            sagt("Pffft!", kopf + V2{-8.4f, 3.2f}, {190, 160, 236, 255});
            return true;
        case EA::KrakeLuft:
            std::erase_if(worte, [](auto& q) { return !strcmp(q.t, "Uiuiui, scharf!") || !strcmp(q.t, "Schluck!"); });
            sagt("Haaa ... haaa ...", ruf, WHITE);
            return true;
        case EA::KrakeNiest:
            wackel = std::max(wackel, 1.4f);
            for (int i = 0; i < 4; i++)
                plus(FA::Ring, o + V2{0, 2}, .4f, 5.f + i * 4, 26 + i * 8.f, {240, 226, 255, 255});
            ringsum(FA::Staub, o + V2{0, 2}, 1.2f, 26, 1.8f, 56, {206, 176, 246, 255}, .24f, .05f);
            ringsum(FA::Staub, o + V2{0, 1}, 2.4f, 16, 1.4f, 50, {224, 204, 255, 255}, .16f, .07f);
            if (e.wert > 2) ringsum(FA::Stern, o + V2{0, 2}, 2.f, 22, .55f, 70, WHITE, .16f, .16f);
            sagt("HATSCHIII!", ruf, WHITE);
            if (e.wert > 2) melden("Der Staub ist weg! Er wollte gar nicht böse sein", GOLDGELB, 280);
            return true;
        case EA::KrakeFrei:
            ringsum(FA::Stern, o, 1.f, 8, .4f, 40, WHITE, .08f, .1f);
            sagt("Danke!", o, {190, 255, 200, 255});
            return true;
        case EA::Einschlag: {
            bool tinte = false;
            for (auto& f : w.gf) tinte |= f.tinte && laenge(f.pos - o) < .01f;
            if (!tinte) return false;
            plus(FA::Staub, o, .1f, e.wert * 1.5f, 60, TINTE, {}, zf() * 360);
            ringsum(FA::Funke, o, .2f, 12, .34f, 26, TINTE, .11f, .12f);
            return true;
        }
        default:
            return false;
    }
}
