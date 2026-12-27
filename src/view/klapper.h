// Klapper, der fünfte Held: Arme und Kopf gehen auf Reisen. Fehlende Teile werden an der Figur eingezogen, unterwegs zeichnen wir sie einzeln.
// Wird nur von view.cpp eingebunden
static float klRoll[4] = {};  // so weit hat sich der Kopf schon gedreht
static float armBild(float t) {
    static const Punkt P[4] = {{0, 4}, {5, 9}, {float(WIRK_FERN), 13}, {24, 28}};
    return kurve(P, 4, t);
}
// Zieht die Knochen der Stellen von..bis auf den ersten zusammen, das Teil ist dann nicht mehr zu sehen
static void klEin(const Figur& f, Bild& b, size_t von, size_t bis) {
    if (f.punkte.size() <= bis) return;
    const auto& p = f.punkte[von];
    const float* m = &b.jetzt[size_t(p.knochen) * 12];
    float o[3];
    for (int z = 0; z < 3; z++) o[z] = m[z * 4] * p.o.x + m[z * 4 + 1] * p.o.y + m[z * 4 + 2] * p.o.z + m[z * 4 + 3];
    for (size_t k = von; k <= bis; k++) {
        float* q = &b.jetzt[size_t(f.punkte[k].knochen) * 12];
        for (int z = 0; z < 3; z++) q[z * 4] = q[z * 4 + 1] = q[z * 4 + 2] = 0, q[z * 4 + 3] = o[z];
    }
}
static void klArme(const Welt& w, int i, const Figur& f, Bild& b) {
    const int weg = ARME - w.armeFrei(i);
    const bool holtAus = w.sp[i].z == SZ::Angriff && w.sp[i].t < WIRK_FERN;  // mit dem Arm, der noch da ist
    if (weg > 1 || (weg == 1 && !holtAus)) klEin(f, b, 1, 4);
    if (weg > 1 || (weg == 1 && holtAus)) klEin(f, b, 5, 8);
}
// Die Figur fällt lang hin. Für einen Haufen rücken alle Knochen zur Mitte (u von 0 bis 1), der Kopf liegt obenauf
static void klHaufen(const Figur& f, Bild& b, float u) {
    if (f.punkte.size() < 20) return;
    std::array<Vector3, 24> o{};
    auto wo = [&](size_t k) {
        const auto& p = f.punkte[k];
        const float* m = &b.jetzt[size_t(p.knochen) * 12];
        return Vector3{m[0] * p.o.x + m[1] * p.o.y + m[2] * p.o.z + m[3], m[4] * p.o.x + m[5] * p.o.y + m[6] * p.o.z + m[7], m[8] * p.o.x + m[9] * p.o.y + m[10] * p.o.z + m[11]};
    };
    for (size_t k = 0; k < f.punkte.size(); k++) o[k] = wo(k);
    const Vector3 c = o[9];  // Brust
    for (size_t k = 0; k < f.punkte.size(); k++) {
        const float zu = k == 0 ? 1.f : k < 9 ? .05f : k < 12 ? 0.f : .35f;
        float* m = &b.jetzt[size_t(f.punkte[k].knochen) * 12];
        m[3] -= c.x * u + (o[k].x - c.x) * zu * u, m[11] -= c.z * u + (o[k].z - c.z) * zu * u;
        if (k == 0) m[7] += .38f * u, m[11] -= .1f * u;
    }
}
static float klSatz(const Welt& w, int i) {  // so weit ist er mit dem Sprung aus der Erde, 0 bis 1
    const auto& p = w.sp[i];
    const float v = (w.w.k.grab_pause - float(p.grabPause)) / 20;
    return p.held == Held::Klapper && p.grabPause > 0 && p.z != SZ::Luft && v < 1 ? v : 1;
}
// Haufen, Kegeln und Würfe. Falsch: Er bewegt sich gerade wie alle anderen
static bool klPose(const Welt& w, int i, Figur& f, Bild& b) {
    const auto& p = w.sp[i];
    const float t = float(p.t);
    if (p.z == SZ::Haufen) {
        if (p.voll && p.t > 52)  // setzt sich selbst wieder zusammen
            pose(f, b, f.finde("Death_C_Skeletons_Resurrect"), (t - 52) * 65.f / 48, false, .5f);
        else
            pose(f, b, f.finde("Death_C_Skeletons"), 4 + t * 2.4f, false, .5f);
        const float u = std::clamp(t / 16, 0.f, 1.f) * (p.voll ? std::clamp((100 - t) / 24, 0.f, 1.f) : 1.f);
        klHaufen(f, b, u * u * (3 - 2 * u));
        return true;
    }
    if (p.z == SZ::Frei && klSatz(w, i) < 1) {  // springt aus der Erde
        pose(f, b, f.finde("Taunt"), 6 + 14 * klSatz(w, i), false, .6f);
        return true;
    }
    if (p.z == SZ::Kegeln) {  // der Körper tastet, wo sein Kopf geblieben ist
        pose(f, b, f.finde("Taunt"), w.takt * .5f, true, .3f);
        return true;
    }
    if (p.z == SZ::Angriff) {
        pose(f, b, f.finde("Throw"), armBild(t), false, .5f);
        return true;
    }
    if (p.z == SZ::Frei && p.ladung > 8 && !p.laeuft) {
        pose(f, b, f.finde("Throw"), 9 * std::min(1.f, p.ladung / 30.f) + sinf(w.takt * .5f) * .3f, false, .3f);
        return true;
    }
    return false;
}
// Unter der Erde: Nur ein wandernder Hügel ist zu sehen, vorn spritzt Erde. Beim Abtauchen dreht er sich noch hinein
static bool klGraebt(const Welt& w, int i, Figur& f, Bild& b) {
    const auto& p = w.sp[i];
    if (p.held != Held::Klapper || !p.graebt) return false;
    const float t = float(p.graebt);
    if (t < 9) ein(f, b, p.pos, -.24f * t, {sinf(t * .9f), cosf(t * .9f)}, .92f * p.gross, SPF[i], 0, viewKostuem[i]).wer = i + 1, auf.back().gold = p.gold;
    if (w.takt % 2 == 0) plus(FA::Staub, p.pos + p.rolle * .5f, .2f, .26f + .2f * zf(), 20, {196, 146, 104, 255}, {(zf() - .5f) * .08f, .07f + .05f * zf(), (zf() - .5f) * .08f}, zf() * 360);
    heldOrt[i] = {p.pos.x, p.y - .9f, p.pos.z}, heldTakt[i] = w.takt;
    return true;
}
static void klKopfueber(const Figur& f, Bild& b) {  // mit der Mütze voran: halb gedreht, der Kopf ist unten
    for (int k = 0; k < f.knochen; k++) {
        float* m = &b.jetzt[size_t(k) * 12];
        for (int z = 0; z < 8; z++) m[z] = -m[z];
        m[7] += 1.9f;
    }
}
static float klHops(const Welt& w, int i) { return .16f * fabsf(sinf(w.takt * .15f + i)); }
// Beim Kegeln: Körper am alten Platz, der Kopf rollt. Der Ort des Helden ist der Kopf
static bool klKegelt(const Welt& w, int i, Figur& f, Bild& b) {
    const auto& p = w.sp[i];
    if (p.held != Held::Klapper || p.z != SZ::Kegeln) {
        klRoll[i] = 0;
        return false;
    }
    klEin(f, b, 0, 0);
    const V2 z = p.pos - p.ziel;
    ein(f, b, p.ziel, w.unter(p.ziel, 3), laenge(z) > .5f ? norm(z) : p.blick, .92f * p.gross, SPF[i], 0, viewKostuem[i]).wer = i + 1, auf.back().gold = p.gold;
    klRoll[i] += .34f * std::max(1, takteSeit);
    const float hops = klHops(w, i);
    heldOrt[i] = {p.pos.x, p.y + hops - .9f, p.pos.z}, heldTakt[i] = w.takt;
    if (w.takt % 3 == 0) plus(FA::Staub, p.pos - p.blick * .4f, .12f, .45f, 20, {236, 226, 214, 190}, {0, .02f, 0}, zf() * 360);
    return true;
}
// Köpfe und Arme, die gerade unterwegs sind
static void klTeile(const Welt& w) {
    for (auto& p : w.sp)
        if (p.aktiv && p.held == Held::Klapper && p.graebt) {  // der Hügel wandert, dahinter sackt die Spur langsam zusammen
            const Color ERDE{170, 116, 78, 255};
            const float t = float(p.graebt);
            auto& l = stelle(T_SANDHUEGEL, p.pos, .03f * sinf(w.takt * .9f), atan2f(p.rolle.x, p.rolle.z), 1.2f * std::min(1.f, t / 6), .06f * sinf(w.takt * 1.1f), ERDE, .55f);
            l.form[1] = 1.15f + .18f * sinf(w.takt * .8f);
            for (int k = 1; k < 5 && 5 + k * 4 < t; k++) stelle(T_SANDHUEGEL, p.pos - p.rolle * (.66f * float(k)), -.03f * float(k), float(k) * 1.7f, .82f - .13f * float(k), 0, ERDE, .55f);
        }
    for (int i = 0; i < 4; i++)
        if (const auto& p = w.sp[i]; p.aktiv && p.held == Held::Klapper && p.z == SZ::Kegeln)
            stelle(T_KL_KOPF0 + std::clamp(viewKostuem[i], 0, KOSTUEME), p.pos, p.y + .44f * p.gross + klHops(w, i), atan2f(p.blick.x, p.blick.z), 1.05f * p.gross, fmodf(klRoll[i], 2 * PI));
    for (auto& s : w.gs)
        if (s.lebt && s.art == GA::Arm) {
            const bool gold = viewKostuem[s.besitzer] == 4;
            stelle(T_KL_ARM, s.pos, 1.f, float(w.takt) * (s.heim ? -.5f : .5f), (s.voll ? 1.9f : 1.25f) * (w.kann(s.besitzer, Kann::Groesser) ? 1.3f : 1.f), 0, gold ? Color{255, 206, 90, 255} : WHITE, gold ? .5f : 0);
        }
}
static void klArmSpur(const Welt& w, const Geschoss& s) {  // zwei Schweife an den Enden, dazu ein Hauch in Spielerfarbe
    const float T = float(w.takt), gr = (s.voll ? 1.9f : 1.25f) * .45f, d = s.heim ? -.5f : .5f;
    for (int e : {-1, 1})
        for (int k = 6; k > 0; k--) {
            const float a = (T - k * .7f) * d;
            const V2 q = s.pos - s.v * (k * .7f * DT) + V2{cosf(a), -sinf(a)} * (gr * float(e));
            steht({q.x, 1.f, q.z}, (.44f - .05f * k) * (s.voll ? 1.5f : 1.f), 0, zuv(6), mitA(k % 2 ? Color{190, 250, 246, 255} : SPF[s.besitzer], .62f - .08f * k));
        }
}
static void klBoden(const Welt& w, int i) {
    const auto& p = w.sp[i];
    if (p.held != Held::Klapper) return;
    if (const float r = w.lockt(i); r > 0) {  // so weit hören ihn die Gegner
        const float v = fmodf(w.takt / 48.f, 1.f);
        kreis(p.pos, .055f, r, {120, 230, 226, 110}, .1f, .06f);
        kreis(p.pos, .06f, r * v, mitA({160, 246, 240, 255}, .8f * (1 - v)), .12f);
    }
    if (p.graebt > 5) {  // hier kommt er heraus
        const float v = std::min(1.f, float(p.graebt) / (p.kraftlauf ? 60 : w.w.k.grab_lang));
        kreis(p.pos, .055f, w.w.k.grab_radius, mitA(SPF[i], .35f + .3f * v), .1f, .1f);
        kreis(p.pos, .06f, w.w.k.grab_radius * v, {255, 226, 120, 200}, .08f);
    }
    if (p.z == SZ::Kegeln) {  // wohin der Kopf rollt, und wie lange noch
        const float v = std::clamp(1 - p.t / float(std::max(1, p.kegel)), 0.f, 1.f);
        kreis(p.pos, .06f, .75f + .55f * v, {255, 226, 120, 220}, .1f);
        for (int k = 1; k < 4; k++) flach(zei(6), p.pos + p.rolle * (.8f + .5f * k), .06f, .5f - .09f * k, 0, mitA({255, 240, 180, 255}, .9f - .2f * k));
        kreis(p.ziel, .055f, .8f, mitA(SPF[i], .7f), .1f);
    }
}
static bool klEreignis(const Welt& w, const Ereignis& e) {
    static const Color TUERKIS{150, 244, 238, 255};
    const int i = std::clamp(int(e.wert), 0, 3);
    switch (e.art) {
        case EA::KnWirft:
            plus(FA::Staub, e.pos, 1.f, e.nach.x > .5f ? 1.1f : .6f, 14, {240, 250, 250, 170});
            break;
        case EA::KnWende:
            ringsum(FA::Funke, e.pos, 1.f, 5, .3f, 16, TUERKIS, .07f, .03f);
            break;
        case EA::KnFaengt:
            plus(FA::Ring, e.pos, 1.f, .8f, 12, mitA(SPF[i], .8f));
            break;
        case EA::KnHolt:
            worte.push_back({"Hiergeblieben!", e.pos, 0, TUERKIS});
            ringsum(FA::Funke, e.pos, 1.f, 9, .4f, 22, TUERKIS, .09f, .05f);
            break;
        case EA::KnKegelt:
            worte.push_back({"Huiiii!", e.pos, 0, TUERKIS});
            ringsum(FA::Staub, e.pos, 1.6f, 7, .5f, 22, {250, 244, 232, 220}, .06f, .05f);
            break;
        case EA::KnKegel: {
            const int n = int(e.nach.x);
            ringsum(FA::Stern, e.pos, .9f, 5, .4f, 26, {255, 226, 110, 255}, .1f, .09f);
            plus(FA::Ring, e.pos, .5f, 1.3f, 14, WHITE);
            if (n == 3 || n == 6 || n == 9) worte.push_back({n == 3 ? "Drei auf einmal!" : n == 6 ? "Sechs auf einmal!" : "Alle neune!", e.pos, 0, GOLDGELB}), wackel = .4f;
            break;
        }
        case EA::KnZusammen:
            ringsum(FA::Staub, e.nach, .8f, 9, .7f, 26, {250, 244, 232, 220}, .05f, .05f);
            ringsum(FA::Funke, e.pos, 1.2f, 10, .4f, 26, TUERKIS, .08f, .07f);
            break;
        case EA::KnKlappert:
            if (e.nach.x > .5f)
                ringsum(FA::Staub, e.pos, .3f, 8, .6f, 22, {250, 244, 232, 210}, .06f, .03f);
            else if (w.takt / 24 % 3 == 0 && worte.size() < 6)
                worte.push_back({"Klapper, klapper!", e.pos, 0, TUERKIS});
            break;
        case EA::KnSpringt:
            if (e.nach.x < 1.5f) plus(FA::Ring, e.pos, .08f, e.wert, 18, TUERKIS), wackel = .35f;
            if (e.nach.x > .5f && e.nach.x < 1.5f) worte.push_back({"Buh!", e.pos, 0, GOLDGELB});
            if (e.nach.x > 1.5f) worte.push_back({"Nichts passiert!", e.pos, 0, TUERKIS});
            ringsum(FA::Funke, e.pos, .8f, 14, .45f, 26, TUERKIS, .13f, .08f);
            break;
        case EA::KnGraebt: {
            const Color ERDE{190, 140, 100, 255}, HELL{226, 190, 146, 255};
            const int was = int(e.nach.x);
            if (was == 1) {
                worte.push_back({"Kopfüber!", e.pos, 0, TUERKIS});
                break;
            }
            ringsum(FA::Staub, e.pos, .2f, was == 0 ? 8 : 14, was == 0 ? .4f : .6f, 26, ERDE, was == 0 ? .05f : .1f, was == 0 ? .05f : .09f);
            if (was < 2) break;
            ringsum(FA::Staub, e.pos, .3f, 9, .8f, 30, HELL, .06f, .13f);
            plus(FA::Ring, e.pos, .07f, e.nach.z, was == 2 ? 14 : 18, was == 2 ? HELL : TUERKIS);
            wackel = std::max(wackel, was == 2 ? .3f : .45f);
            if (was == 3) worte.push_back({"Kuckuck!", e.pos, 0, GOLDGELB});
            break;
        }
        case EA::KnFaellt:
            melden(std::string(wer(w, i)) + " setzt sich gleich wieder zusammen!", SPF[i], 120);
            ringsum(FA::Staub, e.pos, .5f, 12, .8f, 30, {250, 244, 232, 220}, .08f, .05f);
            break;
        default: return false;
    }
    return true;
}
