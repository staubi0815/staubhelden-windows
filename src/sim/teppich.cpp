// 7-1 „Fliegender Teppich": von der Seite gesehen. Der Teppich fliegt von selbst nach rechts, alle sitzen in einer Reihe darauf. B gibt Schwung,
// und zwar dort, wo man sitzt: Drückt nur der vordere, geht die Nase hoch. Drücken alle durcheinander, wackelt er. A scheucht Geier weg.
// Anstoßen reißt einen Faden heraus, durch einen Ring geflogen wächst er wieder an. Ist keiner mehr übrig, geht die Strecke noch einmal los.
// Der Teppich bleibt an seiner Stelle im Bild, die Wüste zieht vorbei: Ort eines Dings = x minus geflogene Meter
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float TEMPO[STUFEN] = {5.6f, 7, 8.3f, 9.4f}, LANG[TP_RUNDEN] = {135, 165, 190}, LUECKE[STUFEN] = {2.9f, 2.4f, 2.05f, 1.8f};
constexpr float FAELLT = 10.5f, SCHWUNG = 5.4f, TEILT[4] = {1, .74f, .62f, .54f}, KIPPT = 1.05f, SCHWEBT = 4.6f;
constexpr int FAEDEN[STUFEN] = {5, 4, 3, 3}, EIN = 40, PAUSE = 130, IMMUN = 80, WIEDER = 25, SAND = 60, GEIER[STUFEN] = {11 * TAKT, 8 * TAKT, 6 * TAKT, 5 * TAKT}, KLAUT = 100;
float weich(float a, float b, float u) { return a + (b - a) * u * u * (3 - 2 * u); }
float wolkeY(const TpDing& d, int uhr) { return d.y + 1.1f * sinus(float(uhr) * .035f + d.x); }
}  // namespace
float tpWolke(const TpDing& d, int uhr) { return wolkeY(d, uhr); }
bool Welt::tpLaeuft() const { return spiel.art == SA::Teppich && kampf >= 0 && !gewonnen; }
V2 Welt::tpOrt(float x) const { return feldMitte() + V2{x - teppich.fahrt, 0}; }
float Welt::tpSitz(int i) const {
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[size_t(k)].aktiv;
    return (float(spielerzahl() - 1) / 2 - float(nr)) * 1.25f;  // der erste sitzt vorn
}
float Welt::tpTempo() const {
    const auto& s = teppich;
    return TEMPO[int(stufe)] * (1 + .08f * float(spiel.runde - 1)) * (1 - .05f * float(std::min(s.versuch, 4))) * (helfer ? .9f : 1.f) * (s.wackelt > 45 ? .72f : 1.f) * eilig();
}
// Erst der Weg, der immer frei ist, dann die Hindernisse darum herum und Kristalle auf der Linie
void Welt::tpMehr(float ab, float bis) {
    auto& s = teppich;
    const int r = spiel.runde, st = int(stufe);
    auto lege = [&](int art, float x, float y) {
        TpDing d;
        d.art = art, d.x = x, d.y = y;
        s.dinge.push_back(d);
    };
    const float je = TEMPO[st] * (1 + .08f * float(r - 1)) * (1.85f - .08f * float(st) - .06f * float(r)), luecke = LUECKE[st] + .2f * float(std::min(s.versuch, 3));
    float h = SCHWEBT;
    s.pfad.push_back({0, h});
    int letzte = -1;
    for (float x = ab; x < bis; x += je * zufall.f(.95f, 1.1f)) {
        const float vor = h;
        h = std::clamp(h + (h > 5.6f ? -1.f : 1.f) * zufall.f(-1.2f, 3.2f), 2.8f, 7.9f);
        const float vx = s.pfad.back().x;
        s.pfad.push_back({x, h});
        const int arten = r == 1 ? 3 : r == 2 ? 4 : 5;
        int was = int(zufall.n() % uint32_t(arten));
        if (was == letzte) was = (was + 1) % arten;
        letzte = was;
        if (was == 0) lege(TP_NADEL, x, h - luecke);
        if (was == 1) lege(TP_RING, x, h);
        if (was == 2) h < 5 ? lege(TP_ZAPFEN, x, h + luecke + .7f) : lege(TP_NADEL, x, h - luecke);
        if (was == 3) lege(TP_NADEL, x, h - luecke), lege(TP_ZAPFEN, x, h + luecke + .7f);
        if (was == 4) lege(TP_WOLKE, x, h > 5 ? h - luecke - 2 : h + luecke + 2.2f);
        const float l = x - vx;
        for (int k = 0; k < 4; k++) lege(TP_KRISTALL, vx + l * (.26f + .16f * float(k)), weich(vor, h, .26f + .16f * float(k)));
    }
    s.pfad.push_back({bis + 60, SCHWEBT});
}
void Welt::tpStrecke() {
    auto& s = teppich;
    s.fahrt = 0, s.bis = LANG[size_t(spiel.runde - 1)], s.kommt = 6 * TAKT, s.wackelt = 0;
    s.dinge.clear(), s.pfad.clear(), s.geier.fill({}), s.haengt.fill(0);
    s.faden = s.voll = FAEDEN[int(stufe)] + (spielerzahl() == 1) + std::min(s.versuch, 2);
    tpMehr(26, s.bis - 4);
}
void Welt::tpStarten() {
    teppich = Teppich{};
    spiel.runde = std::min(haltepunkt, TP_RUNDEN - 1) + 1;
    for (int i = 0; i < MAX_SPIELER; i++) teppich.von[size_t(i)] = sp[size_t(i)].pos;
    tpStrecke();
    teppich.ein = 1;
}
void Welt::tpRumst(float wo, float vy) {  // wo: an dieser Stelle des Teppichs
    auto& s = teppich;
    if (s.wackelt >= WIEDER) return;
    s.wackelt = IMMUN, s.gerumst++;
    s.vy = vy, s.vneig += wo > 0 ? .9f : -.9f;
    s.faden = std::max(stufe == Stufe::Leicht ? 1 : 0, s.faden - 1);
    s.kristalle = std::max(0, s.kristalle - 2);
    int wer = -1;  // wer dort sitzt, rutscht herunter. Einer bleibt immer oben
    float nah = 1e9f;
    int oben = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv && !s.haengt[size_t(i)]) {
            oben++;
            if (const float d = std::fabs(tpSitz(i) - wo); d < nah) nah = d, wer = i;
        }
    melde(EA::TpRumst, feldMitte() + V2{TP_X + wo, 0}, float(wer), El::Kein, {float(s.faden), float(s.voll)});
    if (wer >= 0 && oben > 1) s.haengt[size_t(wer)] = TP_HAENGT, melde(EA::TpHaengt, sp[size_t(wer)].pos, float(wer));
}
// Wahr: Er sitzt auf dem Teppich, alles andere ruht
bool Welt::tpHeld(int i, bool neuA, bool neuB) {
    auto& s = teppich;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    if (s.fertig >= TP_LAND) return false;
    p.z = SZ::Frei, p.t = 0, p.schub = p.gleit = {}, p.blick = {1, 0}, p.vy = 0, p.laeuft = p.rennt = p.voll = p.halten = false, p.ladung = 0, p.schutz = 2, p.luft = 0;
    const float sitz = tpSitz(i);
    const V2 dort = feldMitte() + V2{TP_X + sitz, 0};
    if (s.ein) {
        const float u = std::clamp((float(s.ein) - 4 * float(i)) / 28, 0.f, 1.f);
        p.pos = s.von[n] + (dort - s.von[n]) * u, p.y = 6 * u * (1 - u) + s.y * u;
        return true;
    }
    p.pos = dort, p.y = s.y + sitz * s.neig;
    if (s.haengt[n]) {  // an der Franse, vorn oder hinten
        const float seite = sitz > 0 ? 1.f : -1.f;
        p.pos = feldMitte() + V2{TP_X + seite * (TP_HALB + .35f), .25f}, p.y = s.y + seite * TP_HALB * s.neig - 1.45f;
    }
    if (s.fertig || s.pause) return true;
    if (neuB && takt - s.druck[n] >= 7) {
        s.druck[n] = takt;
        if (s.haengt[n]) {  // strampelt sich hoch
            s.haengt[n] = std::max(1, s.haengt[n] - 24);
        } else {
            s.vy = std::min(6.4f, std::max(s.vy, -1.2f) + SCHWUNG * TEILT[size_t(spielerzahl() - 1)]);
            s.vneig += KIPPT * sitz / 1.9f;
        }
        melde(EA::TpSchwung, p.pos, float(i), El::Kein, {s.haengt[n] ? 1.f : 0.f, 0});
    }
    if (!neuA || takt - s.schlag[n] < 18) return true;
    s.schlag[n] = takt;
    melde(EA::TpSchlag, p.pos, float(i));
    for (auto& g : s.geier)
        if ((g.z == 1 || g.z == 2) && laengeXY(g.x - sitz, g.y - (p.y - s.y) - .8f) < 3.6f) {
            g.z = 3, g.t = 0, gutschrift(i, 4), teamPunkte++;
            return melde(EA::TpGeierWeg, feldMitte() + V2{TP_X + g.x, 0}, float(i), El::Kein, {0, s.y + g.y}), true;
        }
    if (std::any_of(s.geier.begin(), s.geier.end(), [](auto& g) { return g.z == 1; })) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_FRUEH), 0});  // er ist noch zu weit weg
    return true;
}
bool Welt::tpSpiel() {
    auto& s = teppich;
    const int n = spielerzahl(), st = int(stufe);
    const V2 m = feldMitte();
    s.wackelt = std::max(0, s.wackelt - 1);
    if (s.ein) {
        if (s.ein > EIN) s.y += (SCHWEBT - s.y) * .06f;
        if (s.ein == EIN) melde(EA::TpLos, m);  // alle sitzen, er hebt ab
        if (++s.ein > EIN + 70) s.ein = 0, s.vy = 1, melde(EA::TpRunde, m, float(spiel.runde));
        return true;
    }
    if (s.fertig) {  // gleitet zur Oase hinunter
        const float u = std::clamp(float(s.fertig) / float(TP_LAND - 30), 0.f, 1.f);
        s.fahrt += TEMPO[st] * (1 - u) * DT;
        s.y += (weich(SCHWEBT, TP_UNTEN, u) - s.y) * .05f, s.neig *= .95f, s.vy = s.vneig = 0;
        if (++s.fertig == TP_LAND) {
            int nr = 0;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv) sp[size_t(i)].pos = {m.x + TP_LANG / 2 - 6.5f + 1.3f * float(nr % 2), m.z - 1.8f + 1.2f * float(nr)}, sp[size_t(i)].y = sp[size_t(i)].vy = 0, nr++;
        }
        return s.fertig < TP_FERTIG;
    }
    const float v = tpTempo();
    s.fahrt += v * DT, s.uhr++;
    if (s.pause > 0) {
        s.y += (SCHWEBT - s.y) * .04f, s.neig *= .94f, s.vy = s.vneig = 0;
        if (--s.pause == 0) s.vy = 1, tpStrecke(), melde(EA::TpRunde, m, float(spiel.runde));
        return true;
    }
    // Der Teppich selbst: fällt sanft, richtet sich wieder gerade, und mit der Nase nach oben steigt er
    float last = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (s.haengt[size_t(i)] && sp[size_t(i)].aktiv) {
            last += tpSitz(i) > 0 ? -1.f : 1.f;  // wer hängt, zieht sein Ende hinunter
            if (--s.haengt[size_t(i)] == 0) melde(EA::TpHoch, sp[size_t(i)].pos, float(i));
        }
    s.vy = std::max(-5.2f, s.vy - FAELLT * DT);
    s.vneig += (-15 * s.neig - 3.2f * s.vneig + 1.2f * last) * DT;
    s.neig = std::clamp(s.neig + s.vneig * DT, -.42f, .42f);
    s.y += (s.vy + v * s.neig * .5f) * DT;
    if (s.y > TP_OBEN) s.y = TP_OBEN, s.vy = std::min(s.vy, 0.f);
    if (s.y < TP_UNTEN) {  // schleift durch den Sand und federt hoch
        s.y = TP_UNTEN, s.vy = 5.4f;
        const bool kostet = stufe > Stufe::Leicht && !s.wackelt;  // der Sand scheuert einen Faden durch
        if (kostet) s.wackelt = SAND, s.faden--;
        melde(EA::TpStreift, m + V2{TP_X, 0}, kostet ? 1.f : 0.f, El::Kein, {float(s.faden), float(s.voll)});
    }
    std::erase_if(s.dinge, [&](auto& d) { return d.x - s.fahrt < -26; });
    for (auto& d : s.dinge) {
        if (d.weg) {
            d.t++;
            continue;
        }
        const float dx = d.x - s.fahrt - TP_X;
        if (d.art == TP_KRISTALL) {
            const float hier = s.y + std::clamp(dx, -TP_HALB, TP_HALB) * s.neig;
            if (std::fabs(dx) > TP_HALB + .2f || d.y < hier - .8f || d.y > hier + 1.9f) continue;
            d.weg = true, s.kristalle++, teamPunkte += s.kristalle % 3 == 0;
            melde(EA::TpKristall, m + V2{TP_X + dx, 0}, 1, El::Kein, {float(s.kristalle), d.y});
        } else if (d.art == TP_RING) {
            if (dx > 0 || d.vorbei) continue;
            d.vorbei = true;
            if (std::fabs(s.y + .7f - d.y) > 1.75f) continue;
            d.weg = true, s.ringe++, s.kristalle += 3;
            const bool neu = s.faden < s.voll;
            s.faden += neu;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv) gutschrift(i, 3);
            melde(EA::TpRing, m + V2{TP_X, 0}, neu ? 1.f : 0.f, El::Kein, {float(s.faden), d.y});
        } else if (!d.vorbei && s.wackelt < WIEDER)
            for (float wo : {1.9f, 0.f, -1.9f}) {
                const float q = dx - wo, y = s.y + wo * s.neig;
                if (d.art == TP_WOLKE) {
                    const float dy = wolkeY(d, s.uhr) - (y + .5f);
                    if (laengeXY(q, dy) > 1.55f) continue;
                    tpRumst(wo, dy > 0 ? -2.5f : 6.f);
                } else if (d.art == TP_NADEL) {
                    if (y - .15f > d.y || std::fabs(q) > .5f + .09f * (d.y - y)) continue;
                    tpRumst(wo, 6.4f);
                } else {
                    if (y + 1.15f < d.y || std::fabs(q) > .5f + .09f * (y + 1.15f - d.y)) continue;
                    tpRumst(wo, -2.8f);
                }
                d.vorbei = true;  // an jedem Ding eckt man nur einmal an
                break;
            }
    }
    // Geier hätten gern die Kristalle
    if ((spiel.runde > 1 || s.fahrt > 60) && --s.kommt <= 0) {
        s.kommt = int(float(GEIER[st]) * zufall.f(.8f, 1.3f)) * 5 / (4 + n);
        for (auto& g : s.geier)
            if (!g.z && s.kristalle > 1 && s.bis - s.fahrt > 25) {
                g = {1, 0, 21, zufall.f(-1, 5)};
                melde(EA::TpGeier, m + V2{TP_X + g.x, 0}, 0, El::Kein, {0, s.y + g.y});
                break;
            }
    }
    for (auto& g : s.geier) {
        if (!g.z) continue;
        g.t++;
        if (g.z == 1) {
            const float dx = TP_HALB + .4f - g.x, dy = 1.7f - g.y, l = laengeXY(dx, dy);
            g.x += dx / std::max(.01f, l) * std::min(l, 8 * DT), g.y += dy / std::max(.01f, l) * std::min(l, 8 * DT);
            if (l < .3f) g.z = 2, g.t = 0;
        } else if (g.z == 2) {
            g.x = TP_HALB + .4f, g.y = 1.7f + .15f * sinus(float(g.t) * .2f);
            if (g.t >= KLAUT) s.kristalle = std::max(0, s.kristalle - 3), g.z = 3, g.t = 0, melde(EA::TpKlaut, m + V2{TP_X + g.x, 0}, 3, El::Kein, {0, s.y + g.y});
        } else if (g.t > 60)
            g = {};
        else
            g.x += .14f, g.y += .12f;
    }
    const bool verschlafen = s.fahrt >= s.bis && keinerDa();
    if (s.faden <= 0 || verschlafen) {  // zerfranst: noch einmal von vorn, die Mäuse nähen ihn schnell
        s.versuch += mitgemacht(), s.pause = 110, s.kristalle = s.sicher;
        s.dinge.clear(), s.geier.fill({}), s.haengt.fill(0);
        return melde(EA::TpNochmal, m, float(s.versuch), El::Kein, {verschlafen ? 1.f : 0.f, 0}), true;
    }
    if (s.fahrt < s.bis) return true;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) gutschrift(i, 6);
    teamPunkte += 2 * anteil(Art::Knochling);
    s.versuch = 0, s.sicher = s.kristalle, s.haengt.fill(0), s.geier.fill({}), s.dinge.clear();
    if (letzteRunde(TP_RUNDEN)) {
        s.fertig = 1;
        return melde(EA::TpFertig, m, float(s.kristalle)), true;
    }
    haltepunkt = spiel.runde++, s.pause = PAUSE;
    return melde(EA::TpSprung, m, float(spiel.runde)), true;
}
// Schaut auf den freien Weg ein Stück voraus. Es drückt, wer dafür am besten sitzt, die anderen halten sich zurück
bool Welt::tpComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = teppich;
    if (!tpLaeuft()) return false;
    e = Eingabe{};
    if (s.fertig || s.ein || s.pause) return true;
    const uint32_t h = (uint32_t(s.uhr / 30) * 2654435761u + uint32_t(i + 3) * 40503u) >> 16;
    const bool wach = float(h % 100) < 45 + 55 * koennen;
    if (!wach) return true;
    for (auto& g : s.geier)
        if ((g.z == 1 || g.z == 2) && g.x < 5.5f) e.angriff = (s.uhr + i * 5) % 20 < 3;
    if (s.haengt[size_t(i)]) return e.hoch = s.uhr % 16 < 3, true;
    auto hoehe = [&](float x) {
        for (size_t k = 1; k < s.pfad.size(); k++)
            if (s.pfad[k].x >= x) return weich(s.pfad[k - 1].z, s.pfad[k].z, (x - s.pfad[k - 1].x) / std::max(.1f, s.pfad[k].x - s.pfad[k - 1].x));
        return SCHWEBT;
    };
    const float v = tpTempo(), will = hoehe(s.fahrt + TP_X + v * .45f) - .45f, dann = s.y + s.vy * .28f;
    int letzter = -99;
    for (int k = 0; k < MAX_SPIELER; k++) letzter = std::max(letzter, s.druck[size_t(k)]);
    const bool dran = spielerzahl() == 1 || (s.uhr / 9 + i) % spielerzahl() == 0 || will - dann > 1.1f;  // reihum, damit sie nicht alle zugleich drücken
    e.hoch = dran && dann < will && s.vy < 2.2f && takt - letzter > (will - dann > 1.1f ? 5 : 9) && s.uhr % 2;
    return true;
}
}  // namespace sim
