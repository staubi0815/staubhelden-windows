// 4-3 „Die Riesenarmbrust": Armbrüste hinter der Mauer, Steine, Anrücker, Rollturm. Wird nur von view.cpp eingebunden
static std::array<int, 4> abKick{}, abVolle{};  // Takte seit dem letzten Schuss, so viele volle Schüsse schon
static std::array<float, 4> abZeigt{};          // dorthin zeigt der Bogen gerade
static int abEtageT = 999, abOffen = 0;         // seit das Stockwerk fiel, seit dem Sieg
static float abWolkeDa = 1;
struct AbStueck {  // ein Stein fliegt zurück an seinen Platz
    V2 von;
    int t = 0;
};
static std::vector<AbStueck> abFlug;
constexpr float AB_BOGEN = 1.35f, AB_HOCH = 1.62f;  // so weit steht der Fuß vor dem Helden, so hoch fliegt der Bolzen
// Welcher der Steine als Nächstes fehlt: nicht der Reihe nach, sonst entsteht nur links ein großes Loch
static bool abSteinDa(int k, int voll, int noch) {
    const int schritt = voll % 3 ? 3 : voll % 5 ? 5 : 7;
    for (int n = 0; n < voll - noch; n++)
        if ((n * schritt + 1) % voll == k) return false;
    return true;
}
static void abMann(V2 o, float y, const AbMann& m, float T, float gr, float ts, bool flach = false) {
    const float dreh = m.z == 4 ? PI / 2 : -PI / 2, hopst = m.z == 1 || m.z == 4 ? fabsf(sinf(T * .19f + m.saat)) : 0;
    const Color staub{214, 190, 246, 255};
    if (m.art == AM::Kobold) {
        auto& l = koboldLage(T_KOBOLD, o, dreh, T * .3f + m.saat, m.z == 1 || m.z == 4 ? 1.f : .3f, 1.05f * gr, staub, ts);
        l.ort[1] += y;
        return;
    }
    auto& l = stelle(T_OG_KNOCHLING, o, y + .32f * hopst, dreh + (flach ? T * .3f : .14f * sinf(T * .19f + m.saat)), 1.2f * gr, 0, staub, ts);
    l.form[1] = hopst < .15f && !flach ? .9f : 1.03f;
    if (m.schild) stelle(T_AB_SCHILD, o + V2{-.62f, 0}, y + .95f + .3f * hopst, -PI / 2, 1.12f * gr).form[3] = .08f * sinf(T * .19f + m.saat);
}
static void abBild(const Welt& w) {
    const int platz = spielPlatz(w, SA::Armbrust);
    if (platz < 0) return;
    const auto& f = w.plan.kampf[size_t(platz)].f;
    if (!imBlick(f.mitte(), 48)) return;
    const auto& s = w.schanze;
    const bool an = w.abLaeuft(), vorbei = w.kampfZahl > platz;
    const float T = w.takt, m = f.mitte().z, x0 = f.a.x;
    // Mauer. Nach dem Sieg versinkt die Mitte, und der Weg ist frei
    const float auf = vorbei ? 1.f : std::clamp((abOffen - 30) / 60.f, 0.f, 1.f);
    for (int k = 0; k < 10; k++) {
        const float z = (k - 4.5f) * 2.2f, tief = std::fabs(z) < 3.4f ? auf * 1.8f : 0;
        if (tief < 1.7f) stelle(T_AB_SOCKEL, {x0 + AB_MAUER, m + z}, -tief, -PI / 2, 1);
    }
    const int voll = an || (vorbei && s.da) ? std::max(1, s.voll) : 8, noch = an || (vorbei && s.da) ? s.stein : voll;
    for (int k = 0; k < voll; k++) {
        const float z = (k + .5f - voll * .5f) * 21.f / voll, tief = std::fabs(z) < 3.4f ? auf * 1.8f : 0;
        if (tief < 1.7f && abSteinDa(k, voll, noch)) stelle(T_AB_STEIN, {x0 + AB_MAUER, m + z}, .54f - tief, -PI / 2, 1.f);
    }
    // Staubwolken, aus denen sie kommen
    if (!vorbei && abWolkeDa > .02f)
        for (int k = 0; k < 6; k++) {
            auto& l = stelle(T_AB_WOLKE, {x0 + AB_WEIT + 1.6f + (k % 2) * .8f, m + (k - 2.5f) * 4.f + .4f * sinf(T * .013f + k)}, -.15f, -PI / 2, 1.25f * abWolkeDa);
            l.form[1] = 1 + .06f * sinf(T * .03f + k * 1.7f);
        }
    // Armbrüste
    for (int i = 0; i < 4; i++) {
        if (!w.sp[size_t(i)].aktiv) continue;
        int nr = 0;
        for (int q = 0; q < i; q++) nr += w.sp[size_t(q)].aktiv;
        const int n = w.spielerzahl();
        const V2 o{x0 + AB_HELD + AB_BOGEN, m + (float(nr) - float(n - 1) / 2) * (n > 2 ? 4.4f : 6)};
        const float tief = std::fabs(o.z - m) < 3.4f || vorbei ? auf * 3.4f : 0;
        if (tief > 3.3f) continue;
        const float spannt = an ? std::min(1.f, float(s.laed[size_t(i)]) / w.abSpann()) : 0, kick = std::max(0.f, 1 - abKick[size_t(i)] / 9.f);
        const float a = an ? abZeigt[size_t(i)] : 0, dreh = PI / 2 - a;
        const V2 r{cosf(a), sinf(a)};
        const float zittert = spannt >= 1 ? .02f * sinf(T * 1.3f) : 0;
        stelle(T_AB_FUSS, o, -tief, 0, 1.12f);
        const V2 b = o - r * (.35f * kick);
        stelle(T_AB_BOGEN, b, .3f - tief + zittert, dreh, 1.2f);
        auto& arme = stelle(T_AB_ARME, b + r * 1.32f, 1.46f - tief + zittert, dreh, 1.2f, 0, SPF[i], .75f);
        arme.form[2] = 1 + .9f * spannt - .3f * kick, arme.form[0] = 1 - .1f * spannt;
        const float zurueck = .95f - 1.45f * spannt;  // die Sehne wandert nach hinten, der Bolzen mit ihr
        stelle(T_AB_SEHNE, b + r * zurueck, 1.58f - tief, dreh, 1.f + .5f * (1 - spannt));
        if (an && !s.fertig && s.ruht[size_t(i)] < 6) stelle(T_AB_BOLZEN, b + r * (zurueck + .95f), 1.62f - tief + zittert, dreh, 1.05f, 0, spannt >= 1 ? GOLDGELB : SPF[i], spannt >= 1 ? .45f + .2f * sinf(T * .4f) : .3f);
    }
    if (!an) return;
    auto wo = [&](V2 o) { return V2{x0 + o.x, m + o.z}; };
    for (auto& b : s.bolzen) stelle(T_AB_BOLZEN, wo(b.pos), AB_HOCH, PI / 2 - atan2f(b.d.z, b.d.x), b.voll ? 1.7f : 1.05f, 0, b.voll ? GOLDGELB : SPF[b.wer], b.voll ? .4f : .3f);
    for (auto& q : s.mann) {
        if (!q.z || q.z == 5) continue;
        const V2 o = wo(q.o);
        if (q.art == AM::Fass) {
            if (q.z == 2) continue;
            const float puls = .3f + .2f * sinf(T * .3f);
            stelle(T_ROLLFASS, o, .8f, -PI / 2, 1.5f, q.z == 1 ? q.t * q.v / .8f : 0, {255, 96, 70, 255}, puls);
            AbMann hinten = q;
            hinten.art = AM::Knochling;
            abMann(o + V2{1.35f, 0}, 0, hinten, T, 1, 0);
            continue;
        }
        if (q.z == 2) {
            if (q.t > 32) continue;
            const float u = q.t / 32.f, weit = 3.4f * (1 - (1 - u) * (1 - u));
            abMann(o + q.wurf * weit, 3.4f * u * (1 - u) * 2, q, float(q.t), u < .6f ? 1.f : 1 - (u - .6f) * 2.2f, u * .9f, true);
            continue;
        }
        const float da = std::min(1.f, (AB_WEIT + .3f - q.o.x) * 1.2f + .2f), klopft = q.z == 3 ? .28f * sinf(q.t * .5f) : 0;
        abMann(o + V2{-std::max(0.f, klopft), 0}, 0, q, T, std::max(.2f, da), 0);
        if (q.z == 4) stelle(T_AB_STEIN, o, (q.art == AM::Kobold ? 1.9f : 1.95f) + .25f * fabsf(sinf(T * .19f + q.saat)), PI / 2, .8f);
    }
    for (auto& q : abFlug) {
        const float u = q.t / 34.f;
        stelle(T_AB_STEIN, q.von + (V2{x0 + AB_MAUER, q.von.z} - q.von) * u, 1 + 4 * u * (1 - u), q.t * .2f, .85f);
    }
    // Rollturm. Ist ein Stockwerk gefallen, sackt das obere nach
    const auto& u = s.turm;
    if (u.da && u.faellt < 66) {
        const float x = u.x, sackt = std::min(1.f, abEtageT / 22.f), oben = 2.85f * (1 - sackt * sackt), rollt = u.ruck || u.faellt ? 0.f : 1.f;
        const float kipp = u.faellt ? std::min(1.35f, u.faellt * u.faellt * .0006f) : u.ruck ? .05f * sinf(T * .7f) : .012f * sinf(T * .15f);
        const float weg = u.faellt > 44 ? (u.faellt - 44) * .09f : 0, gross = u.x > AB_WEIT - 1 ? std::clamp((AB_WEIT + 4.5f - u.x) / 5, .3f, 1.f) : 1;
        // alles kippt nach hinten um dieselbe Achse
        auto teil = [&](int t, float y, float vor, float quer, float skal, Color c = WHITE, float ts = 0) -> Lage& {
            const float h = y * cosf(kipp) + vor * sinf(kipp), v = vor * cosf(kipp) - y * sinf(kipp);
            return stelle(t, wo({x - v * gross, quer * gross}), (h - weg) * gross, -PI / 2, skal * gross, -kipp, c, ts);
        };
        teil(T_AB_WAGEN, .02f * rollt * fabsf(sinf(T * .2f)), 0, 0, 1);
        const int stock = std::max(1, u.etagen);
        for (int e = 0; e < stock; e++) teil(T_AB_STOCK, 1.24f + 2.72f * e + (e == stock - 1 && u.etagen < 2 ? oben : 0), 0, 0, 1);
        teil(T_AB_DACH, 1.24f + 2.72f * stock + (u.etagen < 2 ? oben : 0), 0, 0, 1);
        if (!u.faellt && sackt >= 1)
            for (int k = 0; k < w.abSchloesser(); k++) {
                const int z = u.schloss[size_t(k)];
                const bool offen = z > 90 || (z && T - 12 * floorf(T / 12) < 6);
                teil(offen ? T_AB_AUF : T_AB_ZIEL, 2.35f, 1.34f, w.abSchloss(k).z, 1.12f + (offen ? 0 : .06f * sinf(T * .14f + k)), WHITE, offen ? .25f : 0);
            }
    }
}
static void abBoden(const Welt& w) {
    if (!w.abLaeuft() || w.schanze.fertig || w.wellenPause > 0) return;
    const auto& s = w.schanze;
    const float T = w.takt;
    for (int i = 0; i < 4; i++) {  // Zielband bis zum Fadenkreuz, dahinter blass weiter: Der volle Schuss fliegt hindurch
        if (!w.sp[size_t(i)].aktiv || s.ziel[size_t(i)].x <= 0) continue;
        const float spannt = std::min(1.f, float(s.laed[size_t(i)]) / w.abSpann()), a = abZeigt[size_t(i)];
        const V2 r{cosf(a), sinf(a)}, q{-r.z, r.x}, o = w.abPlatz(i) + r * 3.2f, kreuz = w.abOrt(s.ziel[size_t(i)]);
        const float bis = laenge(kreuz - w.abPlatz(i)) - 3.2f, lang = std::min(26.f, (AB_WEIT - AB_HELD - 1) / std::max(.35f, r.x)) - 3.2f;
        const bool bereit = spannt >= 1, computer = w.sp[size_t(i)].computer;
        const Color c = bereit ? GOLDGELB : SPF[i];
        const float breit = bereit ? .34f + .05f * sinf(T * .4f) : .13f, alpha = computer ? .3f : .75f;
        for (float l = fmodf(T * .09f, 1.6f); l < lang; l += 1.6f) {  // wandernde Striche
            const V2 p = o + r * l, e = p + r * std::min(.95f, lang - l);
            if (std::fabs(l + .5f - bis) > 1.3f) viereck(p - q * breit, p + q * breit, e + q * breit, e - q * breit, .1f, mitA(c, alpha * (l < bis ? 1.f : bereit ? .55f : .2f)));
        }
        if (spannt > 0 && !bereit) {
            const V2 e = o + r * (std::max(.5f, bis) * spannt);
            viereck(o - q * .3f, o + q * .3f, e + q * .3f, e - q * .3f, .09f, mitA(WHITE, computer ? .2f : .45f));
        }
        // das Fadenkreuz: Ring und vier Striche, dunkel hinterlegt, damit es auf jedem Boden zu sehen ist
        const float gr = (bereit ? 1.12f + .06f * sinf(T * .4f) : 1.25f - .15f * spannt) * (computer ? .7f : 1.f), stark = computer ? .5f : 1.f;
        kreis(kreuz, .13f, gr + .07f, mitA({40, 30, 62, 255}, .55f * stark), .3f, 0);
        kreis(kreuz, .14f, gr, mitA(c, stark), .16f, .14f * stark);
        for (int k = 0; k < 4; k++) {
            const V2 v{k == 0 ? 1.f : k == 1 ? -1.f : 0.f, k == 2 ? 1.f : k == 3 ? -1.f : 0.f}, u{-v.z, v.x}, ab = kreuz + v * (gr * .55f), zu = kreuz + v * (gr * 1.4f);
            viereck(ab - u * .13f, ab + u * .13f, zu + u * .13f, zu - u * .13f, .15f, mitA({40, 30, 62, 255}, .55f * stark));
            viereck(ab - u * .07f, ab + u * .07f, zu + u * .07f, zu - u * .07f, .16f, mitA(c, stark));
        }
    }
    for (auto& m : s.mann)
        if (m.z == 4) kreis(w.abOrt(m.o), .1f, 1.1f, GOLDGELB, .12f, .15f);  // der hat einen Stein
}
static void abKamera(const Welt& w, V2& ziel, float& weit, float& schwenk, float& hoch) {
    if (!w.abLaeuft() || w.schanze.fertig > 95) return;
    const auto& f = w.plan.kampf[size_t(w.kampf)].f;
    schwenk = 1, weit = 39, hoch = 1.6f;
    ziel = {f.a.x + 11.4f, f.mitte().z};
}
static void abTakt(const Welt& w) {
    const auto& s = w.schanze;
    const bool an = w.abLaeuft();
    abEtageT++, abOffen = an && s.fertig ? s.fertig : 0;
    abWolkeDa += ((an && s.fertig ? 0.f : 1.f) - abWolkeDa) * .04f;
    for (int i = 0; i < 4; i++) {
        abKick[size_t(i)]++;
        abZeigt[size_t(i)] = an && w.sp[size_t(i)].aktiv ? w.abDreh(i) : abZeigt[size_t(i)] * .6f;
    }
    for (auto& q : abFlug) q.t++;
    abFlug.erase(std::remove_if(abFlug.begin(), abFlug.end(), [](auto& q) { return q.t > 34; }), abFlug.end());
    if (an)
        for (auto& b : s.bolzen)
            if (b.voll && b.t % 2 == 0) plus(FA::Stern, w.abOrt(b.pos), AB_HOCH, .3f, 16, GOLDGELB);
}
static void abZeile(const Welt& w) {
    const auto& s = w.schanze;
    const bool viele = w.spielerzahl() > 1, dieb = std::any_of(s.mann.begin(), s.mann.end(), [](auto& m) { return m.z == 4; });
    viewText(s.fertig               ? "Die Mauer hält!"
             : w.wellenPause > 0    ? "Die Riesenarmbrust"
             : dieb                 ? viele ? "Haltet den Steindieb!" : "Halt den Steindieb!"
             : w.spiel.runde == 3   ? viele ? "Trefft alle Scheiben am Turm, voll gespannt!" : "Triff alle Scheiben am Turm, voll gespannt!"
             : w.spiel.runde == 2   ? "Durch Schilde geht nur ein voll gespannter Schuss"
                                    : "Zielt mit dem Stick! A halten und loslassen: Voll gespannt fliegt die ganze Reihe um",
             640, 8, 30, WHITE, 1);
}
static void abZeichen(const Welt& w) {
    const auto& s = w.schanze;
    if (!w.abLaeuft() || w.wellenPause > 0 || s.fertig) return;
    if (bannerZeit <= 0 || !bannerOben) {
        const float B = s.voll * 26.f, X = 1238 - B, Y = 74;  // so viele Steine hat die Mauer noch
        DrawRectangleRounded({X - 14, Y - 8, B + 24, 40}, .5f, 8, {40, 30, 62, 215});
        for (int k = 0; k < s.voll; k++) {
            const bool da = k < s.stein;
            DrawRectangleRounded({X + k * 26, Y + 2, 22, 20}, .3f, 6, da ? Color{214, 210, 230, 255} : Color{78, 64, 108, 255});
            if (da) DrawRectangleRounded({X + k * 26 + 3, Y + 4, 16, 5}, .6f, 6, WHITE);
        }
        if (w.spiel.runde) viewText(TextFormat("Runde %d von %d", w.rundeNr(), w.teile()), 640, 64, 24, GOLDGELB, 1);
    }
    if (w.wahlZeit) return;
    for (int i = 0; i < 4; i++) {  // die ersten Schüsse: halten, noch halten, los
        const auto& p = w.sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i] || abVolle[size_t(i)] >= 3 || s.pause > 40) continue;
        const float spannt = float(s.laed[size_t(i)]) / w.abSpann();
        const Vector2 m = bildOrt({p.pos.x, 2.9f, p.pos.z}, kam);
        tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 10, 190.f, 560.f)}, spannt, viewArt[i] == 2, spannt >= 1 ? "loslassen!" : "halten", int(w.takt), spannt > 0, 1);
    }
}
static bool abEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const int i = std::clamp(int(e.wert), 0, 3);
    static const char* const STREICH[] = {"3 auf einen Streich!", "4 auf einen Streich!", "5 auf einen Streich!", "6 auf einen Streich!", "7 auf einen Streich!", "Alle auf einen Streich!"};
    switch (e.art) {
        case EA::SpielRunde:
            if (w.spiel.art != SA::Armbrust) return false;
            if (e.wert == 1) abEtageT = 999;
            return true;
        case EA::AbSchuss:
            abKick[size_t(i)] = 0;
            if (laenge(e.nach) > 1.5f) {
                abVolle[size_t(i)]++;
                plus(FA::Ring, o + norm(e.nach) * 3, AB_HOCH, 1.6f, 12, GOLDGELB);
                ringsum(FA::Staub, o + norm(e.nach) * 2.6f, 1.2f, 5, .4f, 16, WHITE, .05f, .02f);
            }
            break;
        case EA::AbVoll:
            ringsum(FA::Stern, o + w.sp[size_t(i)].blick * 1.6f, 1.6f, 6, .34f, 20, GOLDGELB, .05f, .05f);
            break;
        case EA::AbTrifft:
            ringsum(FA::Staub, o, .6f, 6, .7f, 24, {214, 190, 246, 255}, .08f, .05f);
            ringsum(FA::Funke, o, 1.f, 4, .4f, 14, WHITE, .1f, .06f);
            break;
        case EA::AbKlonk:
            plus(FA::Funke, o, AB_HOCH, .9f, 10, WHITE);
            if (e.nach.x > 1.5f && antwortMensch(w, i)) tasteNein(w, i, 'A', "Halt A länger!");
            else if (e.nach.x > 1.5f) sagtEinmal("Halt A länger!", o, {206, 190, 255, 255});
            break;
        case EA::AbFass:
            plus(FA::Ring, o, .3f, 3.4f, 20, {255, 170, 90, 255});
            ringsum(FA::Staub, o, .6f, 12, 1.1f, 30, {255, 214, 170, 255}, .12f, .06f);
            ringsum(FA::Funke, o, 1.f, 10, .5f, 22, {255, 200, 90, 255}, .16f, .1f);
            break;
        case EA::AbStreich:
            sagtEinmal(STREICH[std::clamp(int(e.nach.x) - 3, 0, 5)], o, GOLDGELB);
            break;
        case EA::AbStein:
            ringsum(FA::Staub, o, .8f, 8, .6f, 24, {206, 202, 220, 255}, .07f, .05f);
            sagtEinmal("Hihi, mein Stein!", o, {255, 170, 190, 255});
            break;
        case EA::AbHeim:
            abFlug.push_back({o, 0});
            sagtEinmal("Stein zurück!", o, GOLDGELB);
            break;
        case EA::AbTurm:
            melden("Der Rollturm kommt!", {255, 170, 130, 255}, 100);
            break;
        case EA::AbSchloss:
            ringsum(FA::Stern, o + V2{-.4f, 0}, 2.3f, 10, .4f, 28, GOLDGELB, .08f, .06f);
            plus(FA::Ring, o + V2{-.4f, 0}, 2.3f, 1.6f, 16, GOLDGELB);
            tasteJa(w, int(e.nach.z), 'A', e.nach.x > .5f ? "Offen! Noch mehr Scheiben" : "Offen!");
            break;
        case EA::AbZu:
            plus(FA::Funke, o + V2{-.4f, 0}, 2.3f, .8f, 10, {255, 120, 96, 255});
            break;
        case EA::AbEtage:
            abEtageT = 0;
            for (float z : {-3.f, 0.f, 3.f}) ringsum(FA::Staub, o + V2{-1.5f, z}, 1.6f, 9, 1.4f, 36, {224, 204, 255, 255}, .12f, .06f);
            ringsum(FA::Stern, o + V2{-1.8f, 0}, 2.5f, 14, .5f, 36, GOLDGELB, .14f, .1f);
            melden(int(e.wert) ? int(e.nach.x) ? "Zusammen geschafft! Und noch einmal!" : "Rumms! Und noch einmal!" : "Der Turm fällt!", GOLDGELB, 110);
            break;
        case EA::AbRammt:
            for (float z : {-3.f, 0.f, 3.f}) ringsum(FA::Staub, o + V2{0, z}, .8f, 8, 1.f, 30, {206, 202, 220, 255}, .1f, .06f);
            melden("Rumms! Er holt noch einmal Anlauf", {255, 170, 130, 255}, 100);
            break;
        case EA::AbTeil:
            for (int k = 0; k < 4; k++)
                if (w.sp[size_t(k)].aktiv) ringsum(FA::Stern, w.sp[size_t(k)].pos, 1.8f, 8, .4f, 30, GOLDGELB, .06f, .07f);
            melden(int(e.wert) == AB_TEILE && w.wertung.zugabe <= 0 && w.schanze.fertig ? "Geschafft! Die Mauer hält!" : "Geschafft! Gleich kommen die nächsten", GOLDGELB, 100);
            break;
        case EA::AbFort:
        case EA::AbLeer:
            break;
        default:
            return false;
    }
    return true;
}
