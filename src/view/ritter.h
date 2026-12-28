// 4-5 Der Knochenritter: Figur ohne Kopf, dazu Kopf, Schwert und Schild als eigene Teile. Wird nur von view.cpp eingebunden
struct RiHaltung {
    const char* anim = "Idle";
    float bild = 0, blend = .2f;
    bool schleife = true, kopf = true, schwert = true, schild = true;
    float kopfDreh = 0, kopfKipp = 0;
    float liegt = 0;  // 1: flach auf dem Rücken
};
struct RiTeil {
    Vector3 o{};
    float dreh = 0, kipp = 0;
};
struct RiBild {
    bool da = false;
    RiHaltung h;
    RiTeil kopf, schild, hand;
    float gr = 1;
    Color ton = WHITE;
    float ts = 0;
};
static Figur figR;
static Bild bRitter, bRitterBuch;
static RiBild riJetzt;
constexpr float RI_GROSS = 1.4f;
static float riDreh = 0, riSchritt = 0, riNick = 0;
static int riTipp = 0;  // so oft wurde der Kopf im Wirbel schon getroffen
static bool riDa(const Welt& w) { return bossDa(w) && w.boss.art == BA::Knochenritter; }
// Stellt die Figur hin und merkt sich, wo Kopf, Schild und Hand sind
static RiBild riPose(Bild& b, V2 o, float y, V2 blick, float gr, const RiHaltung& h, Color ton, float ts) {
    if (!figR.vao) figR = ladeFigur("knochenritter");
    auto& f = figR;
    pose(f, b, f.finde(h.anim), h.bild, h.schleife, h.blend);
    if (h.liegt > 0) {  // die ganze Figur kippt nach hinten um
        const float s = -sinf(1.5f * h.liegt), c = cosf(1.5f * h.liegt);
        for (int k = 0; k < f.knochen; k++)
            for (int n = 0; n < 4; n++) {
                float &u = b.jetzt[size_t(k * 12 + 4 + n)], &v = b.jetzt[size_t(k * 12 + 8 + n)];
                const float yy = u, zz = v;
                u = c * yy - s * zz, v = s * yy + c * zz;
            }
        y += .3f * h.liegt;
    }
    ein(f, b, o, y, blick, gr, ton, ts, 1);
    RiBild r;
    r.da = true, r.h = h, r.gr = gr, r.ton = ton, r.ts = ts;
    auto welt = [&](int k, Vector3 p, bool ort) {
        const float* q = &b.jetzt[size_t(k) * 12];
        const float x = q[0] * p.x + q[1] * p.y + q[2] * p.z + (ort ? q[3] : 0), hoch = q[4] * p.x + q[5] * p.y + q[6] * p.z + (ort ? q[7] : 0),
                    z = q[8] * p.x + q[9] * p.y + q[10] * p.z + (ort ? q[11] : 0);
        const Vector3 v{blick.z * x + blick.x * z, hoch, -blick.x * x + blick.z * z};
        return ort ? Vector3{v.x * gr + o.x, v.y * gr + y, v.z * gr + o.z} : v;
    };
    auto teil = [&](int k) {
        const auto& p = f.punkte[size_t(k)];
        const Vector3 d = Vector3Normalize(welt(p.knochen, p.r, false));
        return RiTeil{welt(p.knochen, p.o, true), atan2f(d.x, d.z), -asinf(std::clamp(d.y, -1.f, 1.f))};
    };
    if (f.punkte.size() > 1) r.kopf = teil(0), r.schild = teil(1);
    const Vector3 k0 = welt(f.hand, f.k0, true), d = Vector3Subtract(welt(f.hand, f.k1, true), k0), e = Vector3Normalize(d);
    r.hand = {Vector3Subtract(k0, Vector3Scale(d, .35f / .65f)), atan2f(e.x, e.z), acosf(std::clamp(e.y, -1.f, 1.f))};
    return r;
}
static void riTeile(const RiBild& r) {
    if (!r.da) return;
    if (r.h.kopf) stelle(T_RI_KOPF, {r.kopf.o.x, r.kopf.o.z}, r.kopf.o.y, r.kopf.dreh + r.h.kopfDreh, r.gr, r.kopf.kipp + r.h.kopfKipp, r.ton, r.ts);
    if (r.h.schwert) stelle(T_RI_SCHWERT, {r.hand.o.x, r.hand.o.z}, r.hand.o.y, r.hand.dreh, r.gr * .95f, r.hand.kipp, r.ton, r.ts);
    if (r.h.schild) stelle(T_RI_SCHILD, {r.schild.o.x, r.schild.o.z}, r.schild.o.y, r.schild.dreh, r.gr * 1.1f, r.schild.kipp, r.ton, r.ts);
}
static bool pjRitterFigur(const Welt& w);  // ponyjagd.h
static void ritterFigur(const Welt& w) {
    riJetzt.da = false;
    if (!riDa(w)) {
        riDreh = 0, riTipp = 0;
        if (pjRitterFigur(w)) return;
        for (size_t k = size_t(std::max(0, w.kampfZahl)); k < w.plan.kampf.size(); k++)  // wartet im Saal und nickt immer wieder ein
            if (const auto& q = w.plan.kampf[k]; q.boss == BA::Knochenritter && imBlick(q.f.mitte(), 40)) {
                RiHaltung h;
                h.bild = w.takt * .3f, h.kopfKipp = .16f + .14f * sinf(w.takt * .03f);
                riJetzt = riPose(bRitter, q.f.mitte() + V2{0, -q.f.halb().z * .3f}, 0, {0, 1}, RI_GROSS, h, WHITE, 0);
            }
        return;
    }
    const auto& b = w.boss;
    const auto& r = w.ritter;
    const auto& g = w.ge[b.teil[0]];
    const float t = float(b.t), T = float(w.takt), an = float(std::max(1, b.ansage));
    const int klein = std::max(w.ansagezeit(w.w.br.klein), 26);
    float will = atan2f(g.blick.x, g.blick.z), y = 0, folgt = .3f;
    RiHaltung h;
    h.bild = T * .4f, h.kopf = !r.ab, h.schild = !r.nackt;
    const bool fest = w.zielArt() == ZM::Voll;
    switch (b.z) {
        case BZ::Auftritt:
            will = 0, h.anim = t < 60 ? "Idle" : "Taunt", h.bild = t < 60 ? t * .4f : (t - 60) * .5f;
            break;
        case BZ::Wandel:  // wackelt, plopp, dann tastet er nach seinem Kopf
            will = 0;
            if (t < 90)
                h.anim = "Hit_A", h.bild = 5 + 3 * sinf(t * .5f), h.schleife = false, h.kopfKipp = .3f * sinf(t * .9f) * t / 90, h.kopfDreh = .5f * sinf(t * .6f) * t / 90;
            else
                h.anim = "Cheer", h.bild = t * .4f;
            break;
        case BZ::Laeuft:
            h.anim = "Walking_A", h.bild = riSchritt;
            break;
        case BZ::Rappelt:  // kommt wackelnd wieder hoch
            will = 0, h.liegt = 1 - std::min(1.f, t / 40), h.kopfKipp = .2f * sinf(T * .5f), y = t > 40 ? .1f * fabsf(sinf(T * .5f)) : 0;
            break;
        case BZ::Luecke:
            if (r.schreck > 0)  // oh oh, was kommt da von oben?
                h.anim = r.schreck > 60 ? "Idle" : "Hit_A", h.bild = r.schreck > 60 ? T * .8f : 5 + 3 * sinf(T * .6f), h.schleife = r.schreck > 60, h.kopfKipp = r.schreck > 60 ? -.6f : .25f * sinf(T * .7f), will = 0;
            else if (r.sitzt > 0)
                h.anim = "Sit_Floor_Idle", h.bild = t * .5f, h.blend = .2f;
            else if (fest && b.angriff == 0)  // sein Schwert steckt fest
                h.anim = "2H_Melee_Attack_Chop", h.bild = 23 + 1.2f * sinf(t * .5f), h.schleife = false;
            break;
        case BZ::Wanken:
            if (fest) {  // K.O.: Er liegt auf dem Rücken und zappelt
                will = 0, h.liegt = std::min(1.f, t / 10), h.kopfKipp = .15f * sinf(t * .13f), h.bild = t * .9f, h.schwert = false;
                break;
            }
            if (b.lohn || b.angriff != 0)
                h.anim = "Sit_Floor_Idle", h.bild = t * .5f, h.blend = .14f, will = std::clamp(will, -1.f, 1.f), h.kopfKipp = .12f * sinf(t * .13f);
            else  // zieht am Schwert, es steckt fest
                h.anim = "2H_Melee_Attack_Chop", h.bild = 23 + 1.2f * sinf(t * .5f), h.schleife = false;
            break;
        case BZ::Befreit:
            will = 0, h.kopf = t > 66;
            if (t < 66)
                h.anim = "Sit_Floor_Idle", h.bild = t * .5f, h.schwert = h.schild = false;
            else
                h.anim = "Cheer", h.bild = T * .5f, h.kopfDreh = PI, h.schwert = h.schild = false, y = .2f * fabsf(sinf(T * .1f));
            break;
        case BZ::Angriff:
            if (b.angriff == 0) {
                const float je = !b.schritt ? an : float(b.schritt == 2 ? klein + 14 + (int(w.stufe) > 1 ? 22 : 0) : klein);
                h.schleife = false, h.blend = .35f;
                if (b.schritt == 2)
                    h.anim = "2H_Melee_Attack_Chop", h.bild = schwungBild(t, je);
                else {
                    const Punkt P[5] = {{0, 1}, {je * .55f, 7}, {je - 5, 8}, {je, 15}, {je + 9, 21}};
                    h.anim = b.schritt ? "1H_Melee_Attack_Slice_Horizontal" : "1H_Melee_Attack_Slice_Diagonal", h.bild = kurve(P, 5, t);
                }
            } else if (b.angriff == 1) {
                if (b.schritt && t > r.seit + klein - 8)
                    h.anim = "Block_Attack", h.bild = std::max(0.f, t - float(r.seit + klein - 8)) * .7f, h.schleife = false, h.blend = .5f;
                else
                    h.anim = "Blocking", h.bild = T * .4f, y = b.schritt ? 0 : .04f * fabsf(sinf(T * .1f));
            } else if (b.angriff == 2) {
                const auto &q = r.wurf[0], &q2 = r.wurf[1];
                const float wirft = float(q2.start && t > float(q.start) + 14 ? q2.start : q.start);
                const Punkt P[4] = {{-an, 1}, {-8, 14}, {0, 18}, {14, 24}};
                h.anim = "Throw", h.schleife = false, h.bild = kurve(P, 4, t - wirft);
                if (t > wirft + 14) h.anim = "Idle_Combat", h.bild = T * .4f, h.schleife = true;
                h.schwert = !q.fliegt(b.t) && (q.da || t > 2), h.schild = !q2.fliegt(b.t);
                if (q2.fliegt(b.t)) will = atan2f(q2.aus.x - q2.ab.x, q2.aus.z - q2.ab.z);
            } else if (b.angriff == 4) {  // schreitet unter den Leuchter und gibt an
                if (t <= float(r.geht)) h.anim = "Walking_A", h.bild = T * 1.1f;
                else {
                    const float rest = float(r.steht) - t;
                    will = 0, h.anim = rest > 16 ? "Taunt" : "2H_Melee_Attack_Chop", h.bild = rest > 16 ? (t - float(r.geht)) * .5f : 8 + (16 - rest), h.schleife = rest > 16, h.kopfKipp = rest > 16 ? -.25f : 0;
                }
            } else {
                const float f = std::min(1.f, t / an);
                h.anim = "2H_Melee_Attack_Spinning", h.bild = 4, h.schleife = false, folgt = 1;
                will = riDreh + (.05f + .33f * f * f);
            }
            break;
        default:
            break;
    }
    riDreh += remainderf(will - riDreh, 2 * PI) * std::min(1.f, folgt);
    float gr = RI_GROSS;
    if (g.blitz > 0 && b.z != BZ::Befreit) gr *= 1 + .05f * sinf(g.blitz * .39f);
    Rumpf q;
    bossTon(w, q);
    const V2 blick{sinf(riDreh), cosf(riDreh)}, o = bossOrt(w);
    riJetzt = riPose(bRitter, o, y, blick, gr, h, q.ton, q.ts);
    if (b.z == BZ::Angriff && b.angriff == 0) {
        const float je = !b.schritt ? an : float(b.schritt == 2 ? klein + 14 + (int(w.stufe) > 1 ? 22 : 0) : klein);
        if (t > je - 6 && t < je + 9) {
            const float s = float(b.schritt);
            spur(figR, figR.finde(h.anim), o, blick, gr, std::max(0.f, t - 6), t, .8f, {255, 232, 190, 255}, [&](float x) {
                if (s > 1) return schwungBild(x, je);
                const Punkt P[5] = {{0, 1}, {je * .55f, 7}, {je - 5, 8}, {je, 15}, {je + 9, 21}};
                return kurve(P, 5, x);
            });
        }
    }
}
static void ritterBild(const Welt& w) {
    const auto& r = w.ritter;
    const auto& b = w.boss;
    const float T = float(w.takt);
    riTeile(riJetzt);
    if (r.ab && !(b.z == BZ::Befreit && b.t > 66)) {
        const bool ruft = b.z == BZ::Angriff && b.angriff == 3, rollt = laenge(r.v) > .7f && r.huepft < 0;
        float nah = 1e9f, dreh = 0;
        for (auto& p : w.sp)  // schaut den nächsten Helden an, aber nie ganz weg von der Kamera
            if (p.aktiv && laenge(p.pos - r.kopf) < nah) nah = laenge(p.pos - r.kopf), dreh = atan2f(p.pos.x - r.kopf.x, p.pos.z - r.kopf.z);
        dreh = std::clamp(dreh, -1.1f, 1.1f);
        if (rollt) dreh = T * .5f;
        auto& l = stelle(T_RI_KOPF, r.kopf, .1f + (rollt ? 0 : .16f) + r.hoch + (ruft ? .1f * fabsf(sinf(T * .22f)) : 0), dreh, RI_GROSS, rollt ? .3f * sinf(T * .4f) : -.42f + (ruft ? .14f * sinf(T * .3f) : 0), WHITE, r.ruhe > (w.zielFest() ? 142 : 18) ? .5f : 0);
        if (const SigTon s = zielTon(w, r.kopf); s.s > 0) sigAn(l, s), l.form[3] += .16f * sigWackel(T);
        if (r.huepft >= 0) l.form[1] = 1 + .12f * sinf(float(r.huepft) * .28f);
    }
    if (b.z == BZ::Angriff && b.angriff == 2)
        for (int k = 0; k < 2; k++)
            if (const auto& q = r.wurf[size_t(k)]; q.fliegt(b.t)) stelle(k ? T_RI_SCHILD : T_RI_SCHWERT, q.ort(b.t), 1.05f, T * .5f, k ? 1.7f : 1.35f, PI / 2, {255, 240, 190, 255}, .25f);
}
static void ritterBoden(const Welt& w) {
    if (!riDa(w) || w.boss.z == BZ::Befreit) return;
    const auto& r = w.ritter;
    const auto& b = w.boss;
    const auto& g = w.ge[b.teil[0]];
    const float puls = .5f + .5f * sinf(w.takt * .2f);
    if (r.ab) kreis(r.kopf, .05f, .8f, {40, 30, 62, 120}, .5f, .5f);
    if (r.ab && !w.hatZiel() && b.z == BZ::Angriff && b.angriff == 3) kreis(r.kopf, .06f, 1.15f + .2f * puls, GOLDGELB, .16f, .16f);
    if (r.wache) {  // hinten ist er offen: goldener Bogen hinter ihm
        const float a0 = atan2f(-g.blick.x, -g.blick.z), innen = .7f + g.dick, aus = 2.1f + g.dick;
        auto e = [&](float a) { return V2{sinf(a), cosf(a)}; };
        for (int k = -4; k < 4; k++) {
            const V2 x = e(a0 + k * .24f), y = e(a0 + (k + 1) * .24f);
            viereck(g.pos + x * innen, g.pos + x * aus, g.pos + y * aus, g.pos + y * innen, .055f, {255, 216, 96, (unsigned char)(90 + 80 * puls)});
        }
    }
    if (b.z == BZ::Angriff && b.angriff == 2)
        for (auto& q : r.wurf)
            if (q.fliegt(b.t)) kreis(q.ort(b.t), .055f, .7f, {40, 30, 62, 130}, .5f, .5f);
}
static void ritterTaktBild(const Welt& w) {
    if (!riDa(w)) return;
    riSchritt += .55f * w.bossWerte().tempo * .5f;
    const auto& b = w.boss;
    const V2 o = bossOrt(w);
    if (b.z == BZ::Angriff && b.angriff == 3 && b.t > b.ansage && w.takt % 2 == 0) {
        const float a = zf() * 6.28f;
        plus(FA::Staub, o + V2{sinf(a), cosf(a)} * 1.6f, .2f + zf(), .8f, 26, {226, 214, 244, 230}, {.06f * cosf(a), .02f, -.06f * sinf(a)}, zf() * 360);
        if (w.takt % 6 == 0) plus(FA::Ring, o, .6f + zf(), 3.4f, 12, {255, 240, 210, 180});
    }
    if (b.z == BZ::Befreit && b.t == 66) wackel = std::max(wackel, .3f), ringsum(FA::Stern, o, 3.2f, 10, .5f, 40, GOLDGELB, .08f, .06f), sagtEinmal("Plopp! Verkehrt herum?", o, GOLDGELB);
}
static void ritterZeichen(const Welt& w) {
    if (!riDa(w) || w.wahlZeit) return;
    const auto& b = w.boss;
    const auto& r = w.ritter;
    if (b.z == BZ::Angriff && b.angriff == 3 && r.ab && riTipp < 4 && !w.hatZiel()) hinPfeil(r.kopf, 2.6f, GOLDGELB, float(w.takt));
    if (r.wache && riTipp < 4) hinPfeil(w.ge[b.teil[0]].pos - w.ge[b.teil[0]].blick * 1.9f, 1.5f, GOLDGELB, float(w.takt));
}
static bool ritterEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const Color stahl{214, 224, 244, 255};
    switch (e.art) {
        case EA::RiHieb: {
            const V2 r = norm(e.nach);
            const bool lang = e.wert > 1.5f;
            wackel = std::max(wackel, lang ? .7f : .3f);
            for (int k = 0; k < (lang ? 8 : 4); k++) ringsum(FA::Staub, o + r * (1.4f + k * (lang ? .95f : .6f)), .2f, lang ? 4 : 2, .8f, 24, {236, 224, 206, 230}, .06f, .03f);
            sagtEinmal(lang ? "Und ZACK!" : e.wert > .5f ? "Zack!" : "Zick!", o, lang ? Color{255, 170, 130, 255} : WHITE);
            break;
        }
        case EA::RiWache:
            if (viewHilfen == 1) sagtEinmal(riTipp < 3 ? w.spielerzahl() > 1 ? "Lauft hinter ihn!" : "Lauf hinter ihn!" : "Hier kommt keiner vorbei!", o, GOLDGELB);
            break;
        case EA::RiKling:
            ringsum(FA::Funke, o, 1.7f, e.nach.x > .5f ? 7 : 4, .3f, 16, stahl, .09f, .05f);
            if (e.nach.x > .5f) plus(FA::Ring, o, 1.6f, 1.4f, 12, stahl), sagtEinmal("Kling!", o, stahl);
            break;
        case EA::RiStoss:
            wackel = std::max(wackel, .4f);
            for (int k = 0; k < 3; k++) plus(FA::Ring, o + norm(e.nach) * (1.2f + .7f * k), .9f, 1.8f + .5f * k, 14 + 4.f * k, stahl);
            break;
        case EA::RiWirft:
            if (e.wert < .5f) sagtEinmal("Achtung, es kommt zurück!", o, {255, 214, 150, 255});
            break;
        case EA::RiZurueck:
            plus(FA::Ring, o, .8f, 2.2f, 14, {255, 226, 150, 255});
            break;
        case EA::RiFaengt:
            ringsum(FA::Stern, o, 2.6f, 5, .32f, 22, stahl, .05f, .05f);
            break;
        case EA::RiKopfAb:
            wackel = std::max(wackel, .6f);
            ringsum(FA::Staub, o, 3.f, 12, 1.f, 36, {214, 188, 250, 255}, .1f, .06f), ringsum(FA::Stern, o, 3.2f, 8, .45f, 34, WHITE, .08f, .08f);
            sagtEinmal("Plopp!", o, GOLDGELB);
            break;
        case EA::RiKopf:
            ringsum(FA::Stern, o, .9f, 6, .4f, 26, GOLDGELB, .08f, .06f), ringsum(FA::Staub, o, .4f, 5, .6f, 22, {214, 188, 250, 255}, .06f, .03f);
            sagtEinmal(w.takt % 3 == 0 ? "Autsch! Ich bin kein Ball!" : w.takt % 3 == 1 ? "He! Nicht rollen!" : "Mir wird schlecht!", o, WHITE);
            break;
        case EA::RiStolpert:
            riTipp++, wackel = std::max(wackel, .8f);
            ringsum(FA::Staub, o, .3f, 14, 1.2f, 34, {236, 224, 206, 255}, .12f, .03f);
            if (viewHilfen == 1 && !w.zielFest()) melden(w.spielerzahl() > 1 ? "Er stolpert! Alle drauf!" : "Er stolpert! Los, drauf!", GOLDGELB, 110);
            break;
        case EA::RiRuft: {
            static const char* const T[4] = {"Links! Nein, das andere Links!", "Da drüben! Lauf, Körper, lauf!", "Hinter dir! Äh, vor dir!", "Ich seh alles! Du nichts!"};
            sagtEinmal(T[std::clamp(int(e.wert), 0, 3)], o, {255, 226, 150, 255});
            break;
        }
        case EA::RiWirbelt:
            if (riTipp < 2 && viewHilfen == 1 && !w.zielFest()) melden(w.spielerzahl() > 1 ? "Haut auf den Kopf, dann stolpert er!" : "Hau auf den Kopf, dann stolpert er!", GOLDGELB, 130);
            break;
        default:
            return false;
    }
    return true;
}
static bool ritterDorf(const std::string& wer, const std::string& tut, V2 p, float dreh, float zeit) {
    if (wer == "trompete") return stelle(T_RI_TROMPETE, p, .62f + .05f * sinf(zeit * 2), PI / 2 - .35f, 1.05f, -.35f), true;
    if (wer != "knochenritter") return false;
    RiHaltung h;
    h.bild = zeit * 24, h.schwert = h.schild = tut == "steht";
    const V2 blick{sinf(dreh), cosf(dreh)};
    if (tut == "verkehrt") h.kopfDreh = PI + .25f * sinf(zeit * 1.6f), h.anim = "Idle_Combat";
    if (tut == "kopflos") h.kopf = false, h.anim = "Cheer";
    riTeile(riPose(bRitterBuch, p, 0, blick, RI_GROSS, h, WHITE, 0));
    if (tut == "kopflos") stelle(T_RI_KOPF, p + V2{-1.2f, -.1f}, .3f + .14f * fabsf(sinf(zeit * 4)), .2f * sinf(zeit * 2), RI_GROSS, -.3f);
    return true;
}
