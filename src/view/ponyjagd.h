// 4-5 Ponyjagd: Ponys, Knochengaul, Möhren, Hürden, Fässer und die Kulisse, die unter ihnen durchläuft. Regeln in src/sim/ponyjagd.cpp. Nur für view.cpp
constexpr float PJ_GROSS = 1.25f, PJ_GAUL = 1.3f, PJ_SITZ = 1.25f;
static float pjGang[5] = {};  // Galopp der vier Ponys und des Knochengauls
static float pjJubel = 0, pjLief = 0;
struct PjPferd {
    V2 o;
    float y = 0, dreh = 0, nick = 0, gr = 1;
    // Ort eines Teils, das am Pferd sitzt
    Vector3 da(Vector3 p) const {
        const float h = p.y * cosf(nick) - p.z * sinf(nick), z = p.y * sinf(nick) + p.z * cosf(nick), bx = sinf(dreh), bz = cosf(dreh);
        return {o.x + (bz * p.x + bx * z) * gr, y + h * gr, o.z + (-bx * p.x + bz * z) * gr};
    }
};
static bool pjOffen(const Welt& w) {  // Trifft ein Hieb gerade? Genau dann ist alles grün
    bool ja = w.jagd.fern < .05f;
    for (int i = 0; i < 4; i++) ja |= w.sp[size_t(i)].aktiv && !w.jagd.r[size_t(i)].raus && w.pjReicht(i);
    return w.jagd.z == 1 && ja;
}
static int pjPlatz(const Welt& w) { return spielPlatz(w, SA::Ponyjagd); }
static PjPferd pjPony(const Welt& w, int i) {
    const auto& s = w.jagd;
    const auto& r = s.r[size_t(i)];
    PjPferd p;
    p.gr = PJ_GROSS;
    p.o = w.feldMitte() + V2{s.x + pjVersatz(i) + r.x, r.z};
    if (r.wackelt) p.o.x -= 1.1f * float(r.wackelt) / 40;
    const float lauf = std::min(1.f, s.tempo / 9);
    const float voll = r.voll ? std::min(1.f, float(r.voll) / 12) : 0;
    p.dreh = PI / 2 - .075f * r.v;
    p.y = r.hoch() + (r.hops < 0 ? (.17f + .1f * voll) * lauf * fabsf(sinf(pjGang[i])) : 0);
    p.nick = r.hops >= 0 ? -.42f * cosf(PI * float(r.hops) / float(r.dauer())) : r.wackelt ? .22f * sinf(float(r.wackelt) * .5f) * float(r.wackelt) / 40 : (.09f + .07f * voll) * lauf * cosf(pjGang[i]) - (r.auf > .05f ? .4f : 0);
    return p;
}
static float pjSchaden(const Welt& w) {  // so viele Stücke Rüstung fehlen ihm schon
    return float(w.jagd.fertig ? PJ_RUNDEN : std::min(PJ_RUNDEN - 1, w.spiel.runde - 1));
}
static float pjUeberHuerde(const Welt& w, float x) {  // so hoch springt sein Gaul gerade
    for (auto& q : w.jagd.dinge)
        if ((q.art == 1 || q.art == 3) && !q.weg)
            if (const float u = (w.pjOrt(q).x + (q.art == 3 ? 1.2f : 0) - x) / (q.art == 3 ? 4.2f : 2.4f); fabsf(u) < 1) return (q.art == 3 ? 2.6f : 1.5f) * (1 - u * u);
    return 0;
}
static PjPferd pjGaul(const Welt& w) {
    const auto& s = w.jagd;
    PjPferd p;
    p.gr = PJ_GAUL, p.o = w.pjRitter(), p.dreh = PI / 2;
    if (s.fertig) p.o = w.feldMitte() + V2{s.x + PJ_NAH + std::min(60.f, float(s.fertig) * .17f), s.r[0].z > 1.5f ? -1.2f : 4.2f};  // ohne Reiter galoppiert er vergnügt davon
    const float lauf = s.z || s.fertig ? 1.f : 0.f, hopst = pjUeberHuerde(w, p.o.x);
    if (!s.fertig) p.dreh -= std::clamp((s.hin - s.ritter) * .12f, -.3f, .3f);
    p.y = hopst + .15f * lauf * fabsf(sinf(pjGang[4])) * (hopst > 0 ? 0 : 1);
    p.nick = .06f * lauf * cosf(pjGang[4]) + (s.z == 0 ? -.05f * fabsf(sinf(w.takt * .12f)) : 0) + (s.autsch ? .12f * sinf(float(s.autsch)) : 0);
    return p;
}
static void pjBeine(const PjPferd& p, int was, float gang, float lauf, float hoch, float breit, float lang) {
    const float ph[4] = {0, .7f, PI, PI + .7f};
    for (int k = 0; k < 4; k++) {
        const Vector3 q = p.da({k % 2 ? breit : -breit, hoch, k < 2 ? lang : -lang});
        stelle(was, {q.x, q.z}, q.y, p.dreh, p.gr, p.nick + .75f * lauf * sinf(gang + ph[k]));
    }
}
static void pjPonyBild(const PjPferd& p, int held, float gang, float lauf, float T) {
    const Color c = SPF[held];
    stelle(T_LZ_PONY, p.o, p.y, p.dreh, p.gr, p.nick);
    stelle(T_LZ_MAEHNE, p.o, p.y, p.dreh, p.gr, p.nick, c, .8f);
    const Vector3 q = p.da({0, 1, -.6f});
    stelle(T_LZ_SCHWEIF, {q.x, q.z}, q.y, p.dreh, p.gr, p.nick + .5f * lauf + .08f * sinf(T * .1f + held), c, .8f).form[3] = .2f * sinf(T * .13f + held * 2);
    pjBeine(p, T_LZ_BEIN, gang, lauf, .54f, .2f, .36f);
}
static void pjGaulBild(const PjPferd& p, float gang, float lauf, SigTon ton = {}) {
    sigAn(stelle(T_LZ_GAUL, p.o, p.y, p.dreh, p.gr, p.nick), ton);
    pjBeine(p, T_LZ_GAULBEIN, gang, lauf, .98f, .24f, .46f);
}
// Der Ritter sitzt auf dem Gaul, am Ende purzelt er in den Sand. Wird vor den Figuren gerufen
static bool pjRitterFigur(const Welt& w) {
    const int platz = pjPlatz(w);
    if (platz < 0 || w.kampfZahl > platz || (w.jagd.fertig && !w.pjLaeuft())) return false;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    const float T = w.takt;
    RiHaltung h;
    h.schwert = false, h.anim = "Sit_Chair_Idle", h.bild = T * .4f;
    if (!w.pjLaeuft()) {  // wartet vor den Ponys
        const V2 o = m + V2{-PJ_RAND + PJ_NAH, (PJ_OBEN + PJ_UNTEN) / 2};
        if (imBlick(o, 40)) riJetzt = riPose(bRitter, o, PJ_SITZ, {1, 0}, RI_GROSS, h, WHITE, 0);
        return true;
    }
    const auto& s = w.jagd;
    const float weg = pjSchaden(w);
    h.schild = weg < 1;
    const bool schaut = s.z == 0 || s.wirft >= 0 || (s.z == 2 && s.t > 30);  // dreht sich nach ihnen um
    if (weg >= 2) h.kopfDreh = PI + .1f * sinf(T * .1f);
    else if (schaut) h.kopfDreh = 2.4f;
    if (weg >= 3) h.kopfKipp = .22f * sinf(T * .5f), h.kopfDreh += .3f * sinf(T * .33f);
    if (s.fertig) {  // Plumps, und noch ein Stück durch den Sand
        const float u = std::min(1.f, float(s.fertig) / 26), y = PJ_SITZ * (1 - u) + 2.2f * u * (1 - u);
        const bool rutscht = s.z == 3 && s.tempo > .5f;
        h.anim = "Sit_Floor_Idle";
        const float d = rutscht ? T * .22f : 0;
        riJetzt = riPose(bRitter, w.pjRitter(), y, {sinf(d), cosf(d)}, RI_GROSS, h, WHITE, s.fertig < 8 ? .5f : 0);
        return true;
    }
    const auto p = pjGaul(w);
    if (s.autsch) h.anim = "Hit_A", h.bild = float(16 - s.autsch), h.schleife = false;
    else if (s.wirft >= 0 && s.wirft < w.pjAnsage()) h.anim = "Cheer", h.bild = 9;  // das Fass über dem Kopf
    if (schaut) h.kopfKipp += .15f * fabsf(sinf(T * .35f));  // lacht
    riJetzt = riPose(bRitter, p.o, p.y + PJ_SITZ + (s.autsch ? .2f * sinf(PI * float(s.autsch) / 16) : 0), {sinf(p.dreh), cosf(p.dreh)}, RI_GROSS, h, WHITE, s.autsch > 9 ? .6f : 0);
    return true;
}
// Wo der Held sitzt. Er federt dem Pony einen Augenblick hinterher. Nach dem Plumps ist er kurz weg und sitzt gleich blinkend wieder oben
static void pjSitzt(const Welt& w, int i, float& y) {
    if (!w.pjLaeuft() || w.spiel.t <= 0) return;
    const auto& r = w.jagd.r[size_t(i)];
    const float sitz = pjPony(w, i).y + .93f * PJ_GROSS;
    const float lauf = std::min(1.f, w.jagd.tempo / 9);
    y += sitz + (r.wackelt ? .25f * fabsf(sinf(float(r.wackelt) * .3f)) : r.hops < 0 && !r.raus ? (r.voll ? .13f : .09f) * lauf * fabsf(sinf(pjGang[i] - .7f)) : 0);
}
// Einmal um die Burg: Turnierplatz, Wiese, Dorfstraße und durchs Tor zurück. Alles wiederholt sich alle PJ_BAHN Meter und zieht vorbei, wenn sie galoppieren
static int pjLand(const Welt& w, float x) { return w.pjLaeuft() ? w.jagd.land(w.jagd.kulisse() + x) : 0; }
static void pjKulisse(const Welt& w, V2 m, bool an) {
    const float T = w.takt, schub = an ? fmodf(w.jagd.kulisse(), PJ_BAHN) : 0, L = PJ_LANG / 2;
    auto reihe = [&](float je, auto&& tu) {
        const int n = int(L / je) + 2;
        for (int k = -n; k <= n; k++) {
            const float x = (float(k) + .5f) * je - fmodf(schub, je);
            if (fabsf(x) < L - je / 2 && imBlick(m + V2{x, 0}, 34)) tu(x, k);
        }
    };
    auto nr = [&](float x, float je) { return int(floorf(((an ? w.jagd.kulisse() : 0) + x) / je + .01f)) + 4000; };  // bleibt am selben Baum, während er vorbeizieht
    reihe(6, [&](float x, int) {
        const V2 o = m + V2{x, 0};
        const int n = nr(x, 6), land = pjLand(w, x);
        if (!land) stelle(T_PJ_MAUER, o + V2{0, -8.1f}, 0, 0, 1);
        if (land == 1) {  // Wiese: Bäume, Büsche, Heu und Schafe, die hochhüpfen
            const float s = float(n * 37 % 10) / 10;
            stelle(T_LA_BAUM, o + V2{-1.6f + s, -7.9f}, 0, float(n), 1.05f + .35f * s), stelle(T_LA_BAUM, o + V2{1.7f, -8.7f + s}, 0, float(n) * 2.3f, 1.3f - .3f * s);
            stelle(T_LA_BUSCH, o + V2{.4f - s, -6.1f}, 0, s * 6, 1.1f), stelle(T_LA_BLUMEN, o + V2{-2 + s, -5.2f}, 0, s * 9, 1.4f), stelle(T_LA_BLUMEN, o + V2{s, 8.3f}, 0, s * 5, 1.4f);
            if (n % 3 == 0) stelle(T_HEU, o + V2{1.6f, -5.6f}, 0, s * 4, 1.1f);
            if (n % 3 == 1) stelle(T_PS_SCHAF, o + V2{1.2f, -5.4f}, .5f * std::max(0.f, sinf(T * .14f + float(n))), .6f * sinf(float(n)), .85f);
        }
        if (land == 2) {  // Dorf: Häuser, Stände, Brunnen, Hühner
            stelle(n % 3 == 0 ? T_LA_HAUS1 : n % 3 == 1 ? T_LA_HAUS2 : T_LA_HAUS3, o + V2{0, -8.3f}, 0, .06f * float(n % 3 - 1), 1.12f);
            if (n % 4 == 1) stelle(T_LA_BRUNNEN, o + V2{3, -5.7f}, 0, 0, .8f);
            if (n % 4 == 3) stelle(n % 8 == 3 ? T_OA_STAND1 : T_OA_STAND2, o + V2{3, -5.6f}, 0, 0, 1);
            if (n % 2 == 0) stelle(T_LO_HUHN, o + V2{-2.6f, -5.1f}, .3f * std::max(0.f, sinf(T * .2f + float(n))), sinf(float(n)) * 1.4f + .4f * sinf(T * .06f), .6f);
            stelle(T_LA_BLUMEN, o + V2{1.4f, -5.9f}, 0, float(n), 1.2f);
        }
    });
    if (an)
        for (int j = 1; j < 4; j++)  // Wo eine neue Landschaft beginnt, geht es durch ein Tor
            if (const float x = w.jagd.ab[size_t(j)] - w.jagd.kulisse(); fabsf(x) < L - 2 && imBlick(m + V2{x, 0}, 34)) {
                stelle(T_LA_TURM, m + V2{x, PJ_OBEN - 3.1f}, -.6f, 0, .8f), stelle(T_LA_TURM, m + V2{x, PJ_UNTEN + 3}, -4.4f, 0, .8f);  // vorn niedrig, damit er niemanden verdeckt
            }
    reihe(4, [&](float x, int) {
        if (!pjLand(w, x)) stelle(T_LZ_SCHRANKE, m + V2{x, PJ_OBEN - 1.5f}, 0, 0, 1), stelle(T_LZ_SCHRANKE, m + V2{x, PJ_UNTEN + 1.7f}, 0, 0, .8f);
        else
            for (float q : {-1.f, 1.f}) stelle(T_LA_ZAUN, m + V2{x + q, PJ_OBEN - 1.5f}, 0, 0, 1), stelle(T_LA_ZAUN, m + V2{x + q, PJ_UNTEN + 1.7f}, 0, 0, .8f);
    });
    const int lief = an ? int(floorf(w.jagd.kulisse() / PJ_BAHN)) : 0;
    reihe(PJ_BAHN, [&](float x, int k) {  // Tribünen voller Knochlinge
        if (pjLand(w, x)) return;
        const V2 o = m + V2{x, -5.7f};
        stelle(T_LZ_TRIBUENE, o, 0, 0, 1);
        for (int q = 0; q < 5; q++) {
            const int nr = (k + lief + 400) * 5 + q, oben = q % 2;
            const float froh = std::clamp(pjJubel, .2f, 1.f), h = std::max(0.f, sinf(T * (.13f + .02f * (nr % 5)) + nr * 1.9f)) * .75f * froh;
            static const Color S[4] = {{255, 190, 190, 255}, {190, 220, 255, 255}, {255, 236, 170, 255}, {200, 244, 200, 255}};
            stelle(T_LZ_FAN, o + V2{-2.2f + q * 1.1f, oben ? -1.1f : 0}, (oben ? 1.55f : .78f) + h, .3f * sinf(T * .03f + nr) + (an ? std::clamp((w.pjRitter().x - o.x) * .05f, -.7f, .7f) : 0), .95f, 0, S[nr % 4], .28f).form[3] = .15f * froh * sinf(T * .16f + nr);
        }
    });
}
static void pjBild(const Welt& w) {
    const int platz = pjPlatz(w);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, PJ_LANG / 2 + 26)) return;
    const float T = w.takt;
    const auto& s = w.jagd;
    const bool an = w.pjLaeuft();
    pjKulisse(w, m, an);
    if (!an) {
        const bool vorher = w.kampfZahl <= platz && !s.fertig;
        int k = 0;
        for (int i = 0; i < 4; i++) {
            if (!w.sp[size_t(i)].aktiv) continue;
            PjPferd p;
            p.gr = PJ_GROSS, p.o = m + V2{(vorher ? -PJ_RAND : PJ_RAND) + pjVersatz(i), PJ_OBEN + 1 + 2 * k}, p.dreh = PI / 2 + .1f * sinf(T * .02f + i), p.nick = .03f * sinf(T * .05f + i * 2), k++;
            pjPonyBild(p, i, 0, 0, T);
        }
        if (vorher) {
            PjPferd p;
            p.gr = PJ_GAUL, p.o = m + V2{-PJ_RAND + PJ_NAH, (PJ_OBEN + PJ_UNTEN) / 2}, p.dreh = PI / 2, p.nick = -.04f * fabsf(sinf(T * .1f));
            pjGaulBild(p, 0, 0);
        }
        return;
    }
    const float lauf = std::min(1.f, s.tempo / 7);
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const auto& r = s.r[size_t(i)];
        const auto p = pjPony(w, i);
        pjPonyBild(p, i, r.hops >= 0 ? 1.2f : pjGang[i], r.hops >= 0 ? .9f : lauf, T);
        if (r.raus > PJ_PLUMPS / 2) continue;
        if (r.friss) {  // Mampf: Die Möhre steckt noch im Maul
            const Vector3 q = p.da({0, 1.34f, 1.25f});
            stelle(T_PJ_MOEHRE, {q.x, q.z}, q.y, p.dreh, .85f * float(r.friss) / 16, 1.3f);
        }
        // Der Polsterhammer liegt auf der Schulter, A holt kurz aus und haut nach vorn
        const float t = float(r.hieb), k = r.hieb < 0 ? -.45f : t < 4 ? -.45f - .2f * t : t < 9 ? -1.25f + .58f * (t - 4) : t < 13 ? 1.65f : 1.65f - 2.1f * (t - 13) / float(PJ_HIEB - 13);
        const Vector3 q = p.da({-.5f, 1.5f, .1f + (r.hieb >= 4 && r.hieb < 14 ? .3f : 0.f)});
        stelle(T_PJ_HAMMER, {q.x, q.z}, q.y, p.dreh, r.hieb < 0 ? 1.f : 1.25f, k + p.nick, SPF[i], .22f);
    }
    const auto g = pjGaul(w);
    const bool nah = pjOffen(w);
    pjGaulBild(g, pjGang[4], s.z || s.fertig ? 1.f : 0, nah ? sigOffenTon(T) : SigTon{});
    if (s.wirft >= 0 && s.wirft < w.pjAnsage()) sigAn(stelle(T_TREIBFASS, g.o, g.y + 4.3f, T * .1f, .8f), sigKnalltTon(float(w.pjAnsage() - s.wirft)));
    for (auto& q : s.dinge) {
        const V2 o = w.pjOrt(q);
        if (!imBlick(o, 30)) continue;
        if (q.art == 0) {
            if (q.weg) continue;
            const float ph = T * .09f + q.pos.x;
            stelle(T_PJ_MOEHRE, o, .75f + q.y + .1f * sinf(ph), ph * .5f, 1.15f, .5f, WHITE, .1f);
        } else if (q.art == 1) {
            if (q.weg && q.wer >= 0) continue;  // im Vollgalopp zersplittert
            const float u = q.weg ? std::min(1.f, float(q.t) / 10) : 0;
            if (const float da = q.weg ? 1 - std::clamp(float(q.t - 14) / 12, 0.f, 1.f) : 1; da > 0) stelle(T_LZ_HUERDE, o + V2{.5f * u, 0}, .12f * u, 0, da).form[3] = 1.35f * u;  // kippt um und verschwindet
        } else if (q.art == 3) {
            stelle(T_RAMPE, o + V2{-.12f, 0}, 0, PI / 2, PJ_BREIT / 2.4f);
        } else if (q.zurueck) {  // kein rotes Fass mehr: Es saust zu ihm zurück
            if (!q.weg) stelle(T_TREIBFASS, o, 1.6f + .3f * sinf(T * .5f), T * .3f, 1, T * .4f);
        } else if (!q.weg)
            sigAn(stelle(T_TREIBFASS, o, .75f + .25f * fabsf(sinf(T * .2f)), PI / 2, 1, -T * .3f), {SIG_ROT, .25f});
    }
}
static void pjBoden(const Welt& w) {
    const int platz = pjPlatz(w);
    if (platz < 0) return;
    const V2 m = w.plan.kampf[size_t(platz)].f.mitte();
    if (!imBlick(m, PJ_LANG / 2 + 26)) return;
    const bool an = w.pjLaeuft();
    const auto& s = w.jagd;
    const float L = PJ_LANG / 2 - 1.5f, schub = an ? fmodf(s.kulisse(), PJ_BAHN) : 0;
    auto band = [&](float x0, float x1, float z0, float z1, float y, Color c) {
        x0 = std::max(x0, -L), x1 = std::min(x1, L);
        if (x1 > x0) viereck(m + V2{x0, z0}, m + V2{x0, z1}, m + V2{x1, z1}, m + V2{x1, z0}, y, c);
    };
    // Der ganze Platz wird übermalt: Der Boden des Levels steht still, dieser hier läuft mit
    static const Color RAND[3] = {{112, 108, 150, 255}, {122, 186, 96, 255}, {150, 176, 104, 255}}, RAND2[3] = {{98, 94, 136, 255}, {134, 198, 104, 255}, {162, 186, 114, 255}},
                       WEG[3] = {{226, 182, 122, 255}, {204, 164, 112, 255}, {190, 176, 164, 255}}, WEG2[3] = {{234, 194, 136, 255}, {212, 174, 122, 255}, {200, 187, 174, 255}};
    for (int k = -8; k < 9; k++) {
        const float x = float(k) * 6 - fmodf(schub, 6);
        if (!imBlick(m + V2{x + 3, 0}, 36)) continue;
        const int l = pjLand(w, x + 3);
        band(x, x + 6, l ? -11.f : -8.2f, PJ_OBEN - 1.4f, .024f, RAND[l]), band(x, x + 6, PJ_UNTEN + 1.6f, 8.6f, .024f, RAND[l]), band(x, x + 6, PJ_OBEN - 1.4f, PJ_UNTEN + 1.6f, .024f, WEG[l]);
    }
    for (int k = -8; k < 9; k++) {  // Platten, helle Streifen im Sand, Steinchen und alte Hufspuren
        const float x = float(k) * 6 - fmodf(schub, 6);
        if (!imBlick(m + V2{x, 0}, 34)) continue;
        const int l = pjLand(w, x + 3);
        band(x, x + 3, PJ_OBEN - 1.4f, PJ_UNTEN + 1.6f, .027f, WEG2[l]);
        for (float z : {-8.2f, -6.1f, PJ_UNTEN + 1.6f}) band(x + (z < -7 ? 1.5f : 0), x + (z < -7 ? 4.5f : 3), z, z + 2.1f, .027f, RAND2[l]);
        for (int q = 0; q < 6; q++) {
            const float a = x + float((q * 37 + 11) % 60) / 10, z = PJ_OBEN + float((q * 53 + 7) % 80) / 10;
            if (fabsf(a) < L) kreis(m + V2{a, z}, .03f, .1f + .05f * float(q % 3), l == 2 ? Color{164, 150, 142, 200} : Color{190, 142, 88, 200}, .06f, .8f);
        }
    }
    if (an)
        for (int j = 1; j < 4; j++) {  // Schwelle aus Stein unter dem Tor
            const float x = s.ab[size_t(j)] - s.kulisse();
            band(x - .9f, x + .9f, PJ_OBEN - 1.8f, PJ_UNTEN + 2, .029f, {132, 128, 160, 255}), band(x - .1f, x + .1f, PJ_OBEN - 1.8f, PJ_UNTEN + 2, .03f, {112, 108, 142, 255});
        }
    for (int k = -8; k < 9; k++)
        if (const float x = float(k) * 6 - fmodf(schub, 6); !pjLand(w, x + 3))
            for (float z : {PJ_OBEN - 1, PJ_UNTEN + 1}) band(x, x + 6, z, z + .12f, .031f, {255, 246, 220, 190});
    if (!an || w.spiel.t <= 0) return;
    if (s.wirft >= 0) {  // hier rollt gleich ein Fass
        const float rest = float(w.pjAnsage() - s.wirft), a = s.x - 9, b = w.pjRitter().x - m.x;
        const bool hell = rest < 0 || sigKnalltTon(rest).s > .5f;
        band(a, b, s.spur - PJ_SPUR, s.spur + PJ_SPUR, .034f, sigHell(SIG_ROT, hell ? .55f : .3f));
        for (float z : {s.spur - PJ_SPUR, s.spur + PJ_SPUR - .12f}) band(a, b, z, z + .12f, .036f, SIG_ROT);
        for (float x = b - 1.5f - fmodf(w.takt * .2f, 2.4f); x > a; x -= 2.4f)  // Pfeile kommen den Helden entgegen
            for (float q : {-1.f, 1.f}) viereck(m + V2{x, s.spur}, m + V2{x + .5f, s.spur}, m + V2{x + 1.2f, s.spur + q * .85f}, m + V2{x + .7f, s.spur + q * .85f}, .038f, {255, 236, 226, 220});
    }
    if (pjOffen(w)) sigOffenBoden(w.pjRitter(), 1.9f, w.takt);
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        const auto& r = s.r[size_t(i)];
        const V2 o = m + V2{s.x + pjVersatz(i) + r.x, r.z};
        if (r.voll) {  // Windstreifen hinter dem Pony in seiner Farbe
            const float da = std::min(1.f, float(r.voll) / 15);
            for (int q = 0; q < 5; q++) {
                const float z = o.z + (float(q) - 2) * .34f, x = o.x - .9f - fmodf(w.takt * .3f + float(q) * 1.7f, 2.2f), l = 1.6f + .5f * float(q % 3);
                viereck({x, z - .05f}, {x, z + .05f}, {x - l, z + .02f}, {x - l, z - .02f}, .5f + .22f * float(q % 3), mitA(q % 2 ? WHITE : SPF[i], .75f * da));
            }
        }
        kreis(o, .05f + r.auf, r.voll ? 1.2f : 1.05f, r.hops >= 0 ? Color{40, 30, 62, 150} : r.voll ? GOLDGELB : mitA(SPF[i], .9f), .1f, r.hops >= 0 ? .45f : r.voll ? .3f : .12f);
    }
    for (auto& q : s.dinge)
        if (q.art == 0 && !q.weg) kreis(w.pjOrt(q), .04f, q.y > 0 ? .28f : .4f, {150, 98, 54, q.y > 0 ? uint8_t(110) : uint8_t(150)}, .05f, .7f);
}
static void pjTakt(const Welt& w) {
    pjJubel = std::max(0.f, pjJubel - .008f);
    if (!w.pjLaeuft() || w.spiel.t <= 0) return;
    const auto& s = w.jagd;
    // Was in der Luft hängt und im Sand liegt, bleibt zurück, wenn die Bahn unter ihnen durchläuft
    if (const float weg = s.kulisse() - pjLief; weg > 0 && weg < 2) {
        for (auto& q : eff) q.p.x -= weg;
        for (auto& q : fluege) q.p.x -= weg;
    }
    pjLief = s.kulisse();
    const float gang = .06f + .028f * s.tempo;
    const Color sand{238, 206, 156, 210};
    for (int i = 0; i < 4; i++) {
        const auto& r = s.r[size_t(i)];
        if (!w.sp[size_t(i)].aktiv) continue;
        if (s.tempo > .5f && r.hops < 0) pjGang[i] += gang * (1 + .03f * i) * (r.voll ? 1.25f : 1);
        if (r.voll && r.hops < 0 && w.takt % 3 == 0) plus(FA::Staub, w.feldMitte() + V2{s.x + pjVersatz(i) + r.x - 1.1f, r.z + (zf() - .5f) * .8f}, .2f, .8f + .5f * zf(), 30, {244, 220, 176, 230}, {.05f, .03f, 0}, zf() * 360);
        if (r.raus == PJ_PLUMPS / 2) daSeit[i] = w.takt;  // sitzt wieder oben und blinkt
        if (s.tempo > 4 && r.hops < 0 && w.takt % 6 == i % 6) plus(FA::Staub, w.feldMitte() + V2{s.x + pjVersatz(i) + r.x - .9f, r.z + (zf() - .5f) * .7f}, .15f, .5f + .35f * zf(), 26, sand, {.04f, .02f, 0}, zf() * 360);
    }
    if (s.z || s.fertig) {
        pjGang[4] += .33f;
        if (w.takt % 5 == 0) plus(FA::Staub, pjGaul(w).o + V2{-1, (zf() - .5f) * .6f}, .15f, .6f + .4f * zf(), 26, sand, {.04f, .02f, 0}, zf() * 360);
        if (s.fertig && s.tempo > 2 && s.z == 3 && w.takt % 3 == 0) plus(FA::Staub, w.pjRitter() + V2{-.4f, (zf() - .5f)}, .3f, .8f + .5f * zf(), 30, sand, {0, .04f, 0}, zf() * 360);
    }
    if (s.fertig && w.takt % 14 == 0) ringsum(FA::Stern, w.feldMitte() + V2{s.x + zf() * 16 - 8, -4.5f + zf() * 8}, 3.f, 7, .4f, 34, SPF[int(zf() * 3.99f)], .09f, .08f);
}
static void ringFuer(int i, Vector2 m, float voll, bool quer, const char* text, int takt, bool laeuft, int welche);
static void pjZeichen(const Welt& w) {
    if (!w.pjLaeuft() || w.wellenPause > 0 || w.spiel.t <= 0 || w.wahlZeit) return;
    const auto& s = w.jagd;
    if ((bannerZeit <= 0 || !bannerOben) && !s.fertig) viewText(TextFormat("Runde %d von %d", w.rundeNr(), w.teile() + PJ_RUNDEN - 3), 150, 18, 26, GOLDGELB, 1);
    if (!pjOffen(w)) return;
    // Eingeholt: Sterne um ihn herum, darunter, wie viele Hiebe das nächste Stück noch hält
    const V2 o = w.pjRitter();
    sigOffenSterne(o, 3.1f, 2.5f, w.takt);  // weit genug, dass man ihn sieht
    const Vector2 q = bildOrt({o.x, 5.7f, o.z}, kam);
    const float v = 1 - float(s.treffer) / float(std::max(1, w.pjSoll()));
    DrawRectangleRounded({q.x - 64, q.y - 9, 128, 18}, 1, 8, SIG_SAUM), DrawRectangleRounded({q.x - 60, q.y - 5, std::max(10.f, 120 * v), 10}, 1, 8, SIG_GRUEN);
    for (int i = 0; i < 4; i++) {
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || s.r[size_t(i)].raus) continue;
        if (w.pjReicht(i)) ringFuer(i, {q.x, q.y - 44}, 1, viewArt[i] == 2, "hau drauf!", int(w.takt), false, 1);
    }
}
static void pjZeile(const Welt& w) {
    const auto& s = w.jagd;
    bool rot = false, huerde = false, schanze = false, voll = false;
    for (int i = 0; i < 4; i++) rot |= w.sp[size_t(i)].aktiv && w.pjRot(s.r[size_t(i)].z);
    for (auto& q : s.dinge) huerde |= !q.weg && q.art == 1 && q.pos.x > s.fahrt && q.pos.x < s.fahrt + 18, schanze |= q.art == 3 && q.pos.x > s.fahrt && q.pos.x < s.fahrt + 18;
    for (int i = 0; i < 4; i++) voll |= w.sp[size_t(i)].aktiv && s.r[size_t(i)].voll > 0;
    const bool viele = w.spielerzahl() > 1;
    viewText(s.fertig                              ? s.z == 4 ? "Hüa! Auf zu seinem Saal!" : "Sieg! Er sitzt im Sand!"
             : w.wellenPause > 0 || w.spiel.t <= 0 ? "Ponyjagd"
             : s.z == 0                            ? "Auf die Plätze ..."
             : s.z == 2                            ? "Er reißt aus! Hinterher!"
             : rot                                 ? "Ein Fass! Hau es mit A zurück!"
             : pjOffen(w)                       ? viele ? "Ihr seid dran! Reitet vor und haut mit A drauf!" : "Du bist dran! Reite vor und hau mit A drauf!"
             : huerde                              ? "Spring mit B über die Hürden!"
             : schanze                             ? "Auf die Schanze!"
             : voll                                ? "Vollgalopp!"
                                                   : "Eine ganze Reihe Möhren gibt Vollgalopp!",
             640, 8, 30, WHITE, 1);
}
static bool pjEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    const Color sand{238, 206, 156, 255}, stahl{214, 224, 244, 255};
    switch (e.art) {
        case EA::SpielRunde: return w.spiel.art == SA::Ponyjagd;
        case EA::PjLos:
            pjJubel = std::max(pjJubel, .6f);
            melden("Hüa! Hinterher!", GOLDGELB, 80);
            return true;
        case EA::PjHuepft: ringsum(FA::Staub, o, .2f, 5, .6f, 24, sand, .05f, .03f); return true;
        case EA::PjLandet:
            ringsum(FA::Staub, o, .2f, 6, .7f, 26, sand, .07f, .02f);
            if (e.nach.x > .5f) tasteJa(w, i, 'B', "Drüber!");
            return true;
        case EA::PjHieb: return true;
        case EA::PjMoehre:
            ringsum(FA::Funke, o, 1.1f, 5, .3f, 20, {255, 160, 60, 255}, .06f, .06f), plus(FA::Ring, o, 1.f, 1.2f, 12, SPF[i]);
            if (e.nach.x < .5f) sagtEinmal("Mampf!", o, {255, 196, 110, 255});
            return true;
        case EA::PjVoll:
            ringsum(FA::Stern, o, 1.6f, 8, .5f, 30, GOLDGELB, .12f, .08f), plus(FA::Ring, o, .8f, 3.f, 20, SPF[i]), ringsum(FA::Staub, o, .3f, 8, .9f, 30, sand, .1f, .04f);
            wackel = std::max(wackel, .15f);
            sagtEinmal("Vollgalopp!", o, GOLDGELB);
            return true;
        case EA::PjDurch:
            wackel = std::max(wackel, .4f);
            ringsum(FA::Staub, o, .8f, 8, .9f, 28, sand, .12f, .05f), ringsum(FA::Funke, o, 1.f, 8, .4f, 22, {255, 120, 110, 255}, .14f, .1f);
            for (int q = 0; q < 3; q++) fliegt(e.nach.x > 1.5f ? T_TREIBFASS : T_LZ_HUERDE, {o.x, .8f, o.z + float(q - 1) * .7f}, {.16f + .05f * zf(), .16f + .06f * zf(), float(q - 1) * .07f}, .38f);
            sagtEinmal("Krach!", o, GOLDGELB);
            return true;
        case EA::PjSchanze:
            ringsum(FA::Staub, o, 1.f, 6, .7f, 26, sand, .07f, .04f), ringsum(FA::Stern, o, 1.6f, 5, .36f, 26, SPF[i], .08f, .08f);
            sagtEinmal("Hui!", o, WHITE);
            return true;
        case EA::PjZurueck:
            wackel = std::max(wackel, .3f);
            plus(FA::Funke, o, 1.4f, 2.2f, 9, WHITE), ringsum(FA::Stern, o, 1.4f, 6, .42f, 26, SIG_GRUEN, .1f, .08f);
            tasteJa(w, i, 'A', "Zurück!");
            return true;
        case EA::PjBumm:
            wackel = std::max(wackel, .5f), pjJubel = std::max(pjJubel, .8f);
            plus(FA::Funke, o, 3.2f, 3.4f, 10, WHITE), ringsum(FA::Funke, o, 3.f, 10, .45f, 26, {206, 146, 92, 255}, .16f, .1f), ringsum(FA::Stern, o, 3.2f, 6, .42f, 28, GOLDGELB, .1f, .08f);
            melden("KLONG! Sein eigenes Fass!", GOLDGELB, 80);
            return true;
        case EA::PjDran:
            pjJubel = std::max(pjJubel, .8f);
            melden(w.spielerzahl() > 1 ? "Eingeholt! Haut drauf!" : "Eingeholt! Hau drauf!", SIG_GRUEN, 80);
            return true;
        case EA::PjZielt: sagtEinmal("Fass!", w.pjRitter(), {255, 150, 130, 255}); return true;
        case EA::PjWirft: ringsum(FA::Staub, o, 1.5f, 6, .6f, 22, sand, .06f, .03f); return true;
        case EA::PjRumpelt:
            wackel = std::max(wackel, .25f);
            ringsum(FA::Staub, o, .5f, 7, .8f, 28, sand, .08f, .04f);
            if (antwortMensch(w, i)) tasteNein(w, i, 'B', e.nach.x > .5f ? "Zu spät gesprungen!" : "Nicht gesprungen!");
            else sagtEinmal("Hoppla!", o, WHITE);
            return true;
        case EA::PjPlumps:
            wackel = std::max(wackel, .5f);
            ringsum(FA::Staub, o, .4f, 10, 1.f, 34, sand, .1f, .04f), ringsum(FA::Stern, o, 1.8f, 5, .4f, 30, WHITE, .06f, .07f);
            antwortMensch(w, i) ? tasteNein(w, i, 'A', "Plumps!") : sagtEinmal("Plumps!", o, {255, 170, 150, 255});
            return true;
        case EA::PjTrifft:
            wackel = std::max(wackel, .2f);
            plus(FA::Funke, o, 2.6f, 2.4f, 9, WHITE), ringsum(FA::Stern, o, 2.6f, 5, .42f, 26, SIG_GRUEN, .1f, .08f);
            if (e.nach.x > 0) sagtEinmal("Klonk!", o, WHITE);
            return true;
        case EA::PjKracht: {
            const Vector3 p{o.x, 3.1f, o.z};
            wackel = std::max(wackel, 1.f), pjJubel = 1.3f;
            plus(FA::Funke, o, 3.f, 5.f, 12, WHITE), plus(FA::Ring, o, 2.8f, 5.f, 24, GOLDGELB);
            ringsum(FA::Funke, o, 3.f, 16, .5f, 30, stahl, .18f, .12f), ringsum(FA::Staub, o, 2.f, 12, 1.4f, 40, {214, 188, 250, 255}, .12f, .05f);
            auto weg = [&](int was, float x, float gr) { fliegt(was, p, {x, .2f + .06f * zf(), .05f + .05f * zf()}, gr); };
            if (e.wert < 1.5f) weg(T_RI_SCHILD, .04f, 1.5f);
            else if (e.wert < 2.5f) weg(T_LZ_SCHULTER, .08f, 1.5f), weg(T_LZ_SCHULTER, -.02f, 1.5f);
            else weg(T_LZ_BRUST, .04f, 1.5f), weg(T_LZ_SCHULTER, .09f, 1.2f);
            static const char* const T[4] = {"KLONK! Der Schild ist weg!", "SCHEPPER! Sein Kopf sitzt verkehrt!", "KLIRR! Jetzt wackelt der Kopf!", "RUMMS! Er fliegt vom Gaul!"};
            melden(T[w.jagd.fertig ? 3 : std::clamp(int(e.wert) - 1, 0, 2)], GOLDGELB, 130);
            return true;
        }
        case EA::PjEntwischt: melden("Er reißt sich los!", {255, 150, 130, 255}, 90); return true;
        case EA::PjFertig: pjJubel = 2.f, jubelnAlle(w); return true;
        default: return false;
    }
}
