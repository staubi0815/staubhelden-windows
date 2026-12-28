// 4-4 Küchenschlacht: Suppenkessel, die lange Tafel mit dem riesigen Gedeck und der Küchenmeister, der Teller wirft. Nur für view.cpp
static const Color KU_BUNT[SU_ARTEN] = {{250, 150, 66, 255}, {232, 92, 92, 255}, {255, 216, 98, 255}, {112, 178, 238, 255}, {232, 168, 220, 255}, {255, 134, 40, 255}};
static std::array<int, 4> kuNahm{}, kuWarf{};  // so oft schon getan: Danach braucht es kein Tastenbild mehr
static float suDreh = 0, suPlatscht = 0;
// Das Rezept: Bilder auf einer Schiefertafel an der hinteren Wand. y = Höhe, zurück kommt der Ort neben der Mitte
static V2 suBild(const Welt& w, int k, float& y, float vor = 0) {
    const int n = int(w.suppe.soll.size()), oben = n > 5 ? (n + 1) / 2 : n, r = k >= oben;
    const int hier = r ? k - oben : k, reihe = r ? n - oben : oben;
    const float hoch = n > 5 ? (r ? -.85f : .85f) : 0;
    y = 3.1f + kOben.y * hoch + .55f * vor;
    return {(hier - (reihe - 1) * .5f) * 1.62f, -7.3f + kOben.z * hoch + .4f * vor};
}
static void suTafel(const Welt& w, V2 m) {
    const int n = int(w.suppe.soll.size());
    const float hoch = n > 5 ? 1.85f : 1.05f, breit = float(n > 5 ? (n + 1) / 2 : n) * .81f + .3f;
    float s = .28f;
    for (Color c : {Color{150, 98, 62, 255}, Color{48, 44, 62, 255}}) {
        const V2 o = m + V2{0, -7.3f};
        rlColor4ub(c.r, c.g, c.b, 255);
        for (auto [x, y] : {std::pair{-1.f, 1.f}, {-1.f, -1.f}, {1.f, -1.f}, {1.f, 1.f}}) {
            const float a = x * (breit + s), b = y * (hoch + s) - .1f, t = s > 0 ? 0 : .06f;
            rlTexCoord2f(6.5f / 8, .5f);
            rlVertex3f(o.x + a, 3.1f + kOben.y * b + .3f * t, o.z + kOben.z * b + t);
        }
        s = 0;
    }
}
static void suBildAlles(const Welt& w) {
    const int platz = spielPlatz(w, SA::Suppe);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, 40)) return;
    const auto& s = w.suppe;
    const bool an = w.suLaeuft();
    const float T = w.takt, kocht = an ? s.kocht : 0;
    const float zittert = kocht > .55f ? (kocht - .55f) * .09f * sinf(T * 1.3f) : 0;
    auto& k = stelle(T_KU_KESSEL, m + V2{zittert, 0}, 0, 0, 1);
    k.form[1] = 1 - .05f * suPlatscht, k.form[0] = k.form[2] = 1 + .03f * suPlatscht;
    const float voll = !an ? 1.f : s.alles || s.fertig || s.soll.empty() ? 1.f : float(std::count(s.drin.begin(), s.drin.end(), 1)) / float(s.soll.size());
    auto misch = [](Color a, Color b, float u) { return Color{(unsigned char)(a.r + (b.r - a.r) * u), (unsigned char)(a.g + (b.g - a.g) * u), (unsigned char)(a.b + (b.b - a.b) * u), 255}; };
    const Color brueh = misch(misch({150, 176, 112, 255}, {255, 190, 84, 255}, voll), {255, 96, 70, 255}, std::max(0.f, kocht - .4f));
    stelle(T_KU_SUPPE, m + V2{zittert, 0}, 1.61f + .1f * kocht + .015f * sinf(T * .13f), suDreh * .5f, .98f, 0, brueh, .55f);
    stelle(T_KU_LOEFFEL, m + V2{sinf(suDreh) * .75f, cosf(suDreh) * .75f}, 1.45f, suDreh + PI / 2, 1.05f, 0);
    flammeBild(m + V2{0, 1.5f}, .1f, .5f, T, 1), flammeBild(m + V2{-1.1f, 1.2f}, .1f, .42f, T + 40, 1), flammeBild(m + V2{1.1f, 1.2f}, .1f, .42f, T + 90, 1);
    leuchte(m + V2{0, 2.2f}, 9, .9f);
    if (w.takt % (kocht > .6f ? 7 : 22) == 0) plus(FA::Ring, m + V2{zf() * 1.6f - .8f, zf() * 1.4f - .7f}, 1.75f, .5f, 18, brueh);
    if (w.takt % 16 == 0) plus(FA::Staub, m + V2{zf() - .5f, 0}, 1.9f, .7f, 50, {236, 236, 250, 120}, {0, .03f, 0});
    for (int a = 0; a < SU_ARTEN; a++) {  // die Regale
        const V2 o = an ? w.suRegal(a) : w.suRegal(a) - w.feldMitte() + m;
        const bool braucht = an && !s.alles && !s.pause && w.suFehlt(a) > 0;
        const float dreh = std::fabs(o.x - m.x) > 8 ? (o.x < m.x ? .35f : -.35f) : 0, rollt = s.faehrt > 0 ? .06f * sinf(T * .7f) : 0;
        stelle(T_KU_REGAL, o, 0, dreh, 1.05f).form[3] = rollt;
        stelle(T_KU_TUCH, o, 0, dreh, 1.05f, 0, KU_BUNT[a], .5f).form[3] = rollt;
        const float hopst = braucht ? .1f * fabsf(sinf(T * .09f + a)) : 0;
        stelle(T_KU_Z0 + a, o, .8f + hopst, dreh + .3f, a == SU_ARTEN - 1 ? 1.05f : 1.25f, 0, WHITE, braucht ? .12f + .1f * sinf(T * .09f + a) : 0);
    }
    if (!an) return;
    for (auto& q : s.zutat) stelle(T_KU_Z0 + q.art, m + q.o, q.z ? q.hoch() : .04f, q.z ? T * .2f : .4f, 1.05f, q.z ? T * .12f : 0, WHITE, q.z ? .15f : .1f);
    for (int i = 0; i < 4; i++) {
        const int art = s.traegt[size_t(i)];
        const auto& p = w.sp[size_t(i)];
        if (art < 0 || !p.aktiv) continue;
        const float u = std::min(1.f, s.seit[size_t(i)] / 6.f), hebt = u * u * (3 - 2 * u);
        const bool schwerer = art == SU_ARTEN - 1;
        auto& l = stelle(T_KU_Z0 + art, p.pos + p.blick * (.12f + .7f * (1 - hebt)), p.y + (p.held == Held::Magier ? 2.35f : 1.85f) * p.gross * hebt + (p.laeuft ? .07f * fabsf(sinf(T * .22f)) : 0), atan2f(p.blick.x, p.blick.z), schwerer ? 1.35f : 1.1f, 0, WHITE, .12f);
        l.form[3] = p.laeuft ? .08f * sinf(T * .22f) : schwerer && !w.suHilft(i) ? .1f * sinf(T * .35f) : 0;
    }
    for (auto& q : s.maus) {
        if (!q.z) continue;
        const float hoch = q.z == 2 ? 1.5f * std::min(1.f, q.t / 20.f) : q.z == 4 ? .5f * fabsf(sinf(q.t * .22f)) : .05f * fabsf(sinf(T * .5f));
        stelle(T_KU_MAUS, m + q.o, hoch, atan2f(q.blick.x, q.blick.z), 1.5f, q.z == 2 ? .5f : 0, WHITE, .1f);
        if (q.hat >= 0) stelle(T_KU_Z0 + q.hat, m + q.o - q.blick * .1f, hoch + 1.0f, T * .03f, .9f, 0, WHITE, .2f);
    }
    if (s.pause || s.fertig || s.alles || w.wellenPause > 0) return;
    for (int n = 0; n < int(s.soll.size()); n++) {  // das Rezept
        float y;
        const V2 o = suBild(w, n, y, 1);
        const bool da = s.drin[size_t(n)];
        stelle(T_KU_Z0 + s.soll[size_t(n)], m + o, y - .4f, .2f * sinf(T * .04f + n) + .25f, (s.soll[size_t(n)] == SU_ARTEN - 1 ? 1.05f : 1.3f) * (da ? .8f : 1.f), .45f, da ? Color{70, 110, 86, 255} : WHITE, da ? .75f : .22f);
    }
}
static void suBoden(const Welt& w) {
    if (!w.suLaeuft()) return;
    const auto& s = w.suppe;
    const V2 m = w.feldMitte();
    const float T = w.takt;
    for (float x : {-10.8f, 10.8f}) kreis(m + V2{x, 7}, .06f, .7f, {34, 26, 50, 255}, .1f, .95f);  // Mauselöcher
    if (s.pause || s.fertig || w.wellenPause > 0) return;
    if (s.alles || s.kocht > .5f) {  // rühren!
        const float puls = 1 + .04f * sinf(T * .2f);
        kreis(m, .07f, (SU_KESSEL + 1.5f) * puls, s.alles ? GOLDGELB : Color{255, 120, 84, 255}, .16f, .14f);
    }
    if (s.alles) return;
    bool traegt = false;
    for (int i = 0; i < 4; i++) {
        const int art = s.traegt[size_t(i)];
        if (art < 0) continue;
        if (w.suFehlt(art) > 0) traegt = true;
        if (art == SU_ARTEN - 1 && !w.suHilft(i)) kreis(w.sp[size_t(i)].pos, .08f, 1.9f + .1f * sinf(T * .15f), GOLDGELB, .12f, .12f);  // komm und hilf!
    }
    if (traegt && s.kocht <= .5f) kreis(m, .07f, SU_KESSEL + 1.1f + .08f * sinf(T * .15f), WHITE, .14f, .08f);
    for (int a = 0; a < SU_ARTEN; a++)
        if (w.suFehlt(a) > 0) kreis(w.suRegal(a), .07f, 1.5f + .07f * sinf(T * .12f + a), KU_BUNT[a], .15f, .2f);
    for (auto& q : s.zutat)
        if (!q.z) kreis(m + q.o, .07f, .75f, KU_BUNT[q.art], .1f, .3f);
        else if (q.z == 1) kreis(m + q.nach, .07f, .7f, WHITE, .1f, .15f);
    for (auto& q : s.maus)
        if (q.z >= 1 && q.z <= 3) kreis(m + q.o, .08f, .95f + .06f * sinf(T * .3f), {255, 120, 150, 255}, .12f, .18f);
    suTafel(w, m);
}
static void kuTakt(const Welt& w) {
    if (w.suLaeuft()) suDreh += .012f + .16f * w.suppe.ruehrt;
    suPlatscht = std::max(0.f, suPlatscht - .06f);
    if (w.suLaeuft() && w.suppe.fertig && w.takt % 8 == 0) ringsum(FA::Stern, w.feldMitte(), 2.2f, 7, .4f, 34, KU_BUNT[int(zf() * 5.99f)], .09f, .09f);
}
static void kuStand(float voll, Color c, float x, float y, float b) {
    DrawRectangleRounded({x - b / 2 - 2, y - 2, b + 4, 18}, 1, 8, {40, 30, 62, 215});
    DrawRectangleRounded({x - b / 2, y, std::max(14.f, b * std::clamp(voll, 0.f, 1.f)), 14}, 1, 8, c);
}
static void suZeichen(const Welt& w) {
    const auto& s = w.suppe;
    if (!w.suLaeuft() || w.wellenPause > 0 || s.fertig || s.pause) return;
    const V2 m = w.feldMitte();
    if (bannerZeit <= 0 || !bannerOben) {
        viewText(TextFormat("Suppe %d von %d", w.spiel.runde, SU_RUNDEN), 150, 18, 26, GOLDGELB, 1);
        if (s.alles)
            kuStand(float(s.hiebe) / float(w.suHiebe()), GOLDGELB, 640, 134, 320);
        else if (const int z = w.suZeit(); z > 0) {
            const float u = 1 - float(s.uhr) / float(z);
            kuStand(u, u < .25f ? Color{255, 120, 96, 255} : Color{160, 226, 150, 255}, 150, 56, 190);
        }
    }
    if (!s.alles)
        for (int n = 0; n < int(s.soll.size()); n++)
            if (s.drin[size_t(n)]) {  // Haken
                float y;
                const V2 o = suBild(w, n, y);
                const Vector2 q = bildOrt({m.x + o.x, y, m.z + o.z}, kam);
                for (int d : {9, 5}) {
                    const Color c = d == 9 ? Color{30, 70, 44, 255} : WHITE;
                    DrawLineEx({q.x - 11, q.y}, {q.x - 3, q.y + 10}, float(d), c), DrawLineEx({q.x - 3, q.y + 10}, {q.x + 14, q.y - 12}, float(d), c);
                    DrawCircleV({q.x - 3, q.y + 10}, d * .5f, c), DrawCircleV({q.x - 11, q.y}, d * .5f, c), DrawCircleV({q.x + 14, q.y - 12}, d * .5f, c);
                }
            }
    if (w.wahlZeit) return;
    int ruehrt = 0;
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || p.z == SZ::Blase || w.rettbar(i) >= 0) continue;
        auto ring = [&](V2 o, float hoch, const char* text, int welche) {
            const Vector2 q = bildOrt({o.x, hoch, o.z}, kam);
            tastenRing({std::clamp(q.x, 90.f, 1190.f), std::clamp(q.y - 26, 190.f, 600.f)}, 0, viewArt[i] == 2, text, int(w.takt), false, welche);
        };
        const float weit = laenge(p.pos - m);
        if (s.traegt[size_t(i)] >= 0) {
            if (kuWarf[size_t(i)] < 4 && w.suTrifft(i) && w.suFehlt(s.traegt[size_t(i)]) > 0) ring(p.pos, 3.3f, "hinein!", 1);
        } else if ((s.alles || s.kocht > .5f) && weit < SU_KESSEL + 1.7f)
            ring(p.pos, 2.6f, ruehrt++ ? "" : "rühren!", 1);  // das Wort nur einmal, sonst liegen sie übereinander
        else if (kuNahm[size_t(i)] < 4) {
            if (const int b = w.suBodenBei(i); b >= 0) ring(m + s.zutat[size_t(b)].o, 1.4f, "nehmen", 0);
            else if (const int r = w.suRegalBei(i); r >= 0 && w.suFehlt(r) > 0) ring(w.suRegal(r), 2.4f, "nehmen", 0);
        }
    }
}
static void suZeile(const Welt& w) {
    const auto& s = w.suppe;
    const bool viele = w.spielerzahl() > 1, maus = std::any_of(s.maus.begin(), s.maus.end(), [](auto& q) { return q.z >= 1 && q.z <= 3; });
    bool allein = false;
    for (int i = 0; i < 4; i++) allein |= s.traegt[size_t(i)] == SU_ARTEN - 1 && !w.suHilft(i);
    viewText(s.fertig                  ? "Mmh! Das duftet!"
             : w.wellenPause > 0       ? "Suppe kochen"
             : s.pause                 ? "Lecker! Gleich kommt die nächste"
             : s.alles                 ? viele ? "Alles drin! Jetzt alle zusammen rühren: A" : "Alles drin! Jetzt rühren: A"
             : s.kocht > .55f          ? (s.kocht > .8f ? "Sie kocht gleich über! Schnell: A am Kessel" : "Sie brodelt! Rühren hilft: A am Kessel")
             : maus                    ? viele ? "Eine Küchenmaus! Erwischt sie mit A" : "Eine Küchenmaus! Erwisch sie mit A"
             : s.faehrt > 0            ? "Huch, die Regale rollen!"
             : allein && viele         ? "Der Kürbis ist schwer. Geht zusammen!"
             : viele                   ? "Werft in den Kessel, was auf der Tafel steht!"
                                       : "Wirf in den Kessel, was auf der Tafel steht!",
             640, 8, 30, WHITE, 1);
}
// ---------- Teller fangen ----------
constexpr float TE_UNTEN = -5.4f;  // so tief steht der Küchenmeister hinter dem Tisch
static std::array<float, 4> teWackelt{};
static float teLachtT = 0, teKlirr = 0;
static float teBiegt(const Welt& w, int i, int n) { return teWackelt[size_t(i)] * (.05f + .05f * n) + (w.sp[size_t(i)].laeuft ? .05f * n * sinf(w.takt * .2f + i) : 0); }
static void teBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Teller);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    const V2 m = f.mitte();
    if (!imBlick(m, 40)) return;
    const auto& s = w.teller;
    const bool an = w.teLaeuft(), froh = w.kampfZahl > platz || (an && s.fertig > 40);
    const float T = w.takt, atmet = sinf(T * .035f), lacht = teLachtT > 0 ? .14f * fabsf(sinf(T * .35f)) : 0;
    // Der Küchenmeister: läuft hinter dem Tisch hin und her, holt aus und wirft
    const float seit = an && !s.fertig ? sinf(float(s.t) * .013f) * 4 : 0, holt = an ? float(s.holtAus) / 34.f : 0;
    const V2 k{m.x + seit, m.z - 9.2f};
    const float y = TE_UNTEN + .12f * atmet + lacht;
    auto& bauch = stelle(T_TE_KOCH, k, y, 0, 1);
    bauch.form[0] = 1 + .012f * atmet, bauch.form[3] = .03f * sinf(T * .03f);
    const V2 kopf = k + V2{.1f * sinf(T * .03f), -.7f};
    const float ky = y + 7.7f, nickt = lacht * 1.2f - .15f * holt;
    stelle(froh ? T_TE_KOPF_FROH : T_TE_KOPF, kopf, ky, -seit * .04f, 1, nickt);
    stelle(T_TE_MUETZE, kopf + V2{0, -.3f}, ky + 1.35f, 0, 1, nickt - .08f).form[3] = .05f * sinf(T * .05f);
    for (int a : {-1, 1}) {  // der Arm, der gleich wirft, geht hoch
        const bool wirft = a > 0;
        const float hoch = froh ? 2.5f + .3f * sinf(T * .2f + a) : wirft ? .9f + 1.9f * std::min(1.f, holt * 2.2f) : .75f + .15f * atmet;
        stelle(T_TE_ARM, k + V2{a * 3.3f, -.5f}, y + 4.5f, a * .25f, 1, -hoch);
    }
    if (an && s.holtAus > 0 && !s.fertig) stelle(s.letzt ? T_TE_TORTE : T_TE_TELLER, k + V2{3.6f, 1.1f}, y + 8.4f, T * .1f, s.letzt ? .8f : 1.5f, 0, WHITE, .2f);
    const V2 st = an ? w.teStapel() : m + V2{0, 2.6f};
    const int hat = an ? s.hat : w.kampfZahl > platz ? 12 : 0;
    stelle(T_TE_RIESE, st, .02f, 0, .72f, 0, {190, 200, 240, 255}, .2f);
    for (int q = 0; q < hat; q++)
        stelle(T_TE_TELLER, st + V2{sinf(q * 2.1f) * .035f + teKlirr * .03f * sinf(T + q), 0}, .14f + q * .13f, q * .7f, 1);
    if (!an) return;
    for (auto& q : s.wurf) {
        const float u = std::min(1.f, float(q.t) / float(q.dauer));
        const V2 o = m + q.von + (q.nach - q.von) * u;
        stelle(q.art == 3 ? T_TE_TORTE : q.art == 2 ? T_TE_KARTOFFEL : q.art == 1 ? T_TE_RIESE : T_TE_TELLER, o, q.hoch() + .3f, T * .16f, q.art == 2 ? 1.5f : q.art ? 1.f : 1.3f, q.art == 2 ? T * .1f : q.art == 3 ? 0 : .18f, WHITE, .15f);
        if (q.art == 2 && w.takt % 5 == 0) plus(FA::Staub, o, q.hoch() + .8f, .45f, 26, {240, 240, 250, 170}, {0, .03f, 0});
    }
    if (s.fertig) stelle(T_TE_TORTE, m + s.torte, .05f, T * .01f, 1);
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        for (int n = 0; p.aktiv && n < s.traegt[size_t(i)]; n++)
            stelle(T_TE_TELLER, p.pos + V2{teBiegt(w, i, n), 0}, p.y + (p.held == Held::Magier ? 2.4f : 1.95f) * p.gross + n * .17f + (p.laeuft ? .06f * fabsf(sinf(T * .22f)) : 0), T * .05f, 1, 0, WHITE, .1f).form[3] = teBiegt(w, i, n);
    }
}
static void teBoden(const Welt& w) {
    if (!w.teLaeuft()) return;
    const auto& s = w.teller;
    const V2 m = w.feldMitte();
    const float T = w.takt;
    if (s.pause || s.fertig) return;
    bool voll = false;
    for (int i = 0; i < 4; i++) voll |= w.sp[size_t(i)].aktiv && !w.sp[size_t(i)].computer && s.traegt[size_t(i)] > 0;
    if (voll) kreis(w.teStapel(), .06f, 2.1f + .1f * sinf(T * .16f), {150, 226, 255, 255}, .14f, .16f);
    for (auto& q : s.wurf) {  // der Ring wird enger, bis der Teller da ist
        const float u = std::min(1.f, float(q.t) / float(q.dauer));
        const Color c = q.art == 2 ? Color{255, 84, 70, 255} : q.art ? GOLDGELB : WHITE;
        const V2 o = m + q.nach;
        kreis(o, .08f, q.r, c, .16f, .14f + .3f * u);
        kreis(o, .085f, q.r * (1 + 1.6f * (1 - u)), mitA(c, .35f + .5f * u), .09f, 0);
        kreis(o, .09f, .2f + q.r * .8f * u, {30, 22, 50, (unsigned char)(60 + 90 * u)}, .1f, .7f);
    }
}
static void teTakt(const Welt& w) {
    teLachtT = std::max(0.f, teLachtT - 1), teKlirr = std::max(0.f, teKlirr - .05f);
    for (auto& q : teWackelt) q *= .93f;
    if (!w.teLaeuft()) return;
    for (int i = 0; i < 4; i++)
        if (w.sp[size_t(i)].aktiv && w.teller.heiss[size_t(i)] > 10 && w.takt % 4 == 0) plus(FA::Staub, w.sp[size_t(i)].pos, .7f, .4f, 24, {250, 236, 226, 190}, {(zf() - .5f) * .03f, .04f, 0});
    if (w.teller.fertig && w.takt % 9 == 0) ringsum(FA::Stern, w.feldMitte() + V2{8 * zf() - 4, 4 * zf() - 2}, 2.5f, 7, .4f, 34, KU_BUNT[int(zf() * 5.99f)], .07f, .06f);
}
static void teZeichen(const Welt& w) {
    const auto& s = w.teller;
    if (!w.teLaeuft() || w.wellenPause > 0 || s.fertig || s.pause || (bannerZeit > 0 && bannerOben)) return;
    viewText(TextFormat("Runde %d von 3", w.spiel.runde), 150, 18, 26, GOLDGELB, 1);
    if (s.darf) viewText(TextFormat("Scherben %d von %d", std::min(s.scherben, s.darf), s.darf), 150, 50, 22, s.scherben * 3 > s.darf * 2 ? Color{255, 150, 130, 255} : Color{214, 206, 236, 255}, 1);
    const V2 o = w.teStapel();
    const Vector2 q = bildOrt({o.x, .9f + s.hat * .13f, o.z}, kam);
    DrawRectangleRounded({q.x - 52, q.y - 40, 104, 36}, .5f, 8, {40, 30, 62, 215});
    viewText(TextFormat("%d / %d", std::min(s.hat, s.soll), s.soll), q.x, q.y - 39, 28, s.hat >= s.soll ? GOLDGELB : WHITE, 1);
}
static void teZeile(const Welt& w) {
    const auto& s = w.teller;
    const bool viele = w.spielerzahl() > 1, riese = std::any_of(s.wurf.begin(), s.wurf.end(), [](auto& q) { return q.art == 1; }), heiss = std::any_of(s.wurf.begin(), s.wurf.end(), [](auto& q) { return q.art == 2; });
    bool hand = false;
    for (int i = 0; i < 4; i++) hand |= s.traegt[size_t(i)] >= TE_VOLL && !w.sp[size_t(i)].computer;
    viewText(s.fertig            ? "Hatschi! Der Staub ist ab!"
             : w.wellenPause > 0 ? "Teller fangen"
             : s.pause           ? "Geschafft! Er holt noch mehr Teller"
             : s.letzt           ? viele ? "Die Torte! Alle in den goldenen Ring!" : "Die Torte! Stell dich in den goldenen Ring!"
             : heiss             ? "Heiße Kartoffel! Weg vom roten Ring!"
             : riese             ? viele ? "Ein Riesenteller! Zwei müssen in den goldenen Ring" : "Ein Riesenteller! Schnell in den goldenen Ring"
             : hand              ? "Voll! Schnell zum Stapel damit"
             : viele             ? "Stellt euch in die weißen Ringe und fangt die Teller!"
                                 : "Stell dich in die weißen Ringe und fang die Teller!",
             640, 8, 30, WHITE, 1);
}
static bool kuEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3), art = std::clamp(int(e.nach.x), 0, SU_ARTEN - 1);
    const Color dampf{240, 238, 252, 220}, blau{118, 160, 232, 255};
    switch (e.art) {
        case EA::Winzig:
            for (int k = 0; k < 3; k++) ringsum(FA::Staub, o, .3f + .5f * k, 8, .9f, 34, {214, 190, 255, 230}, .07f, .03f);
            ringsum(FA::Stern, o, 1.2f, 7, .4f, 36, GOLDGELB, .07f, .08f);
            plus(FA::Ring, o, .3f, 3.f, 22, {200, 170, 255, 255});
            if (e.nach.x > .5f) melden("Hoppla, winzig!", {226, 204, 255, 255}, 150);
            break;
        case EA::SuNimmt:
            kuNahm[size_t(i)]++, plus(FA::Ring, o, .1f, 1.2f, 12, SPF[i]);
            break;
        case EA::SuWirft:
            kuWarf[size_t(i)] += e.nach.z > .5f;
            break;
        case EA::SuFaengt:
            sagtEinmal("Gefangen!", o, SPF[i]), ringsum(FA::Stern, o, 2.f, 6, .35f, 24, SPF[i], .06f, .05f);
            break;
        case EA::SuLegt:
            ringsum(FA::Staub, o, .12f, 5, .35f, 16, {240, 226, 200, 255}, .04f, .015f);
            break;
        case EA::SuPlatsch:
            suPlatscht = 1;
            ringsum(FA::Funke, o, 1.9f, 12, .4f, 26, KU_BUNT[art], .09f, .11f), ringsum(FA::Staub, o, 1.8f, 7, .7f, 26, dampf, .05f, .06f);
            plus(FA::Ring, o, 1.8f, 2.6f, 18, KU_BUNT[art]);
            tasteJa(w, int(e.wert), 'A', "Richtig!");
            break;
        case EA::SuFalsch:
            suPlatscht = 1;
            tasteNein(w, int(e.wert), 'A', "Das steht nicht auf der Tafel!");
            sagtEinmal("Börps!", o + V2{0, -1}, {190, 230, 150, 255}), ringsum(FA::Staub, o, 1.9f, 9, .8f, 30, {176, 210, 130, 255}, .06f, .06f);
            break;
        case EA::SuRuehrt:
            ringsum(FA::Funke, o, 1.8f, 5, .3f, 18, GOLDGELB, .06f, .05f);
            break;
        case EA::SuUeber:
            suPlatscht = 1, melden("Übergekocht!", {255, 170, 130, 255}, 80);
            for (int k = 0; k < 2; k++) ringsum(FA::Staub, o, 1.4f - k * .8f, 14, 1.1f, 36, dampf, .12f, .02f);
            break;
        case EA::SuMausKommt:
            sagtEinmal("Fiep!", o, {255, 170, 190, 255});
            break;
        case EA::SuMausHat:
            sagtEinmal("Hihi, meins!", o, {255, 170, 190, 255});
            break;
        case EA::SuMausFort:
            ringsum(FA::Staub, o, .4f, 6, .5f, 20, {206, 178, 232, 255}, .04f, .03f);
            break;
        case EA::SuGerettet:
            sagtEinmal("Erwischt!", o, GOLDGELB), ringsum(FA::Stern, o, .8f, 8, .4f, 28, GOLDGELB, .07f, .07f);
            break;
        case EA::SuAlles:
            melden("Alles drin! Rühren!", GOLDGELB, 100);
            break;
        case EA::SuGekocht:
            for (int k = 0; k < 2; k++) ringsum(FA::Stern, o, 2.f, 12, .5f, 40, k ? GOLDGELB : Color{255, 170, 120, 255}, .1f + .05f * k, .1f);
            jubelnAlle(w);
            if (int(e.wert) < SU_RUNDEN) melden(int(e.wert) == 1 ? "Lecker! Achtung, gleich kocht sie über" : int(e.wert) == 2 ? "Lecker! Gleich rollen die Regale" : "Lecker! Und jetzt die Kürbissuppe", GOLDGELB, 130);
            break;
        case EA::SuRegale:
            sagtEinmal("Die Regale rollen!", o + V2{0, -4}, {206, 190, 255, 255});
            break;
        case EA::SuKnapp:
            melden(w.spielerzahl() > 1 ? "Beeilt euch, gleich brennt sie an!" : "Beeil dich, gleich brennt sie an!", {255, 190, 120, 255}, 90);
            break;
        case EA::SuNochmal:
            ringsum(FA::Staub, o, 1.9f, 14, 1.f, 40, {92, 80, 110, 255}, .08f, .06f), melden(w.suppe.versuch > 2 ? "Angebrannt! Noch einmal" : "Angebrannt! Noch einmal, mit weniger Zutaten", {255, 200, 160, 255}, 140);
            break;
        case EA::SuFertig:
        case EA::TeFertig:
            melden(e.art == EA::SuFertig ? "Fertig! Jeder darf kosten!" : "Gefangen! Hatschi!", GOLDGELB, 150), jubelnAlle(w);
            if (e.art == EA::TeFertig) ringsum(FA::Staub, w.feldMitte() + V2{0, -8}, 3, 18, 1.4f, 50, {190, 160, 236, 255}, .14f, .06f);
            break;
        case EA::TeFaengt:
            teWackelt[size_t(i)] = 1, plus(FA::Ring, o, 2.2f, 1.3f, 14, e.nach.x > .5f ? GOLDGELB : WHITE);
            if (e.nach.x > .5f) sagtEinmal(w.spielerzahl() > 1 ? "Zusammen gefangen!" : "Riesenfang!", o, GOLDGELB), ringsum(FA::Stern, o, 2, 10, .45f, 30, GOLDGELB, .08f, .06f);
            else tasteJa(w, i, 'S', e.nach.z > 2.5f ? "Voll! Zum Stapel" : "");
            break;
        case EA::TeStapelt:
            teKlirr = 1, plus(FA::Ring, o, .4f + e.nach.x * .13f, 1.2f, 12, blau);
            break;
        case EA::TeScherben:
            for (int k = 0; k < (e.nach.x > .5f ? 16 : 9); k++) plus(FA::Funke, o + V2{zf() - .5f, zf() - .5f}, .2f, .34f, 24, k % 3 ? WHITE : blau, {(zf() - .5f) * .12f, .05f + zf() * .05f, (zf() - .5f) * .12f}, zf() * 360);
            if (e.nach.x > 2.5f) melden(w.spielerzahl() > 1 ? "Alle müssen in den Ring! Noch einmal" : "Daneben! Noch einmal", {255, 200, 160, 255}, 110);
            else if (e.nach.x > .5f && e.nach.z > .5f) sagtEinmal("Da braucht es zwei!", o, GOLDGELB);
            break;
        case EA::TeHeiss:
            ringsum(FA::Staub, o, .4f, 10, .7f, 30, dampf, .07f, .05f);
            if (e.wert > .5f) sagtEinmal("Autsch, heiß!", o, {255, 150, 110, 255});
            break;
        case EA::TeVoll:
            if (antwortMensch(w, i)) e.nach.x > 0 ? sagtEinmal("Noch zu heiß!", o, {255, 150, 110, 255}) : tasteNein(w, i, 'S', "Hände voll! Erst zum Stapel");
            else sagtEinmal("Erst zum Stapel!", o, {150, 226, 255, 255});
            break;
        case EA::TeLacht:
            teLachtT = 90, jubelnAlle(w), melden(w.spiel.runde < 3 ? "Geschafft! Jetzt kommen Riesenteller" : "Geschafft! Jetzt rutscht das Tischtuch", GOLDGELB, 130);
            break;
        case EA::TeNochmal:
            teLachtT = 110, melden("Hoho! Zu viele Scherben. Noch einmal!", {255, 200, 160, 255}, 130);
            break;
        case EA::TeTorte:
            melden("Jetzt kommt die Torte!", GOLDGELB, 100);
            break;
        case EA::SuRunde:
        case EA::TeWirft:
        case EA::TeRunde:
            break;
        default:
            return false;
    }
    return true;
}
