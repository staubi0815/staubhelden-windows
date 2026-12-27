// 4-1 „Die Steinkugel": Alle stehen oben auf einer riesigen Kugel. Sie rollt von selbst und sucht sich ihren Weg um die Säulen.
// Zu tun gibt es nur zweierlei: oben bleiben (in jeder Kurve zieht es alle nach außen, da hält man dagegen) und über die Balken
// springen. Wer abrutscht, schwebt kurz in einer Blase hinterher. Unterwegs Töpflinge zum Plattrollen und Noten. Fallen alle zugleich, rollt sie zum letzten Tor zurück.
// Weh tut hier nichts. Der Stick gilt vom Bild aus: hoch heißt den Gang entlang (nach +x)
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float LAUF = 4.1f, AB = 7.4f, SCHWER = 21, RUTSCH[STUFEN] = {.62f, .95f, 1.2f, 1.45f}, RUHE[STUFEN] = {1.1f, .6f, .4f, .25f},
                GRUND[STUFEN] = {3.2f, 3.7f, 4.1f, 4.5f}, ZIEHT[STUFEN] = {1.3f, 2.1f, 2.6f, 2.9f}, WELLE[STUFEN] = {1.2f, 1.9f, 2.3f, 2.6f}, FRUEH[STUFEN] = {1.2f, .95f, .7f, .5f}, ABSPRUNG = .35f, HOCH[STUFEN] = {.22f, .36f, .42f, .5f}, JE[STUFEN] = {12.5f, 10.5f, 9.2f, 8.2f};
constexpr int BLASE[STUFEN] = {80, 110, 140, 170}, PATZER[STUFEN] = {99, 99, 5, 2}, FERTIG = SK_KRUMM + 65;
// Nach jedem gemeinsamen Sturz geht es etwas leichter, nur nicht auf Hardcore
static float milde(const Welt& w) { return w.stufe == Stufe::Hardcore ? 0.f : float(std::min(4, w.steinkugel.patzer + w.pech)); }
float Welt::skKante() const { return steinkugel.r * .74f; }
float Welt::skBalken(int i) const {
    float nah = -1;
    for (auto& d : steinkugel.dinge)
        if (d.art == SkArt::Balken && !d.weg)
            if (const float t = (d.pos.x - steinkugel.pos.x - steinkugel.reiter[size_t(i)].o.x) / std::max(1.f, steinkugel.v.x); t > .05f && (nah < 0 || t < nah)) nah = t;
    return nah;
}
bool Welt::skRuft(int i) const {
    const float t = skBalken(i);
    return t >= 0 && t < FRUEH[int(stufe)] && !steinkugel.reiter[size_t(i)].faellt && !steinkugel.alle;
}
float Welt::skHoehe(V2 o) const {  // so hoch liegt die Oberfläche hier über dem Boden
    const float r = steinkugel.r, l = std::min(laenge(o), r * .98f);
    return r + std::sqrt(r * r - l * l);
}
void Welt::skStarten() {
    auto& s = steinkugel;
    s = Steinkugel{};
    s.da = true, s.dinge.reserve(128);
    const auto& f = plan.kampf[size_t(kampf)].f;
    const int n = spielerzahl(), st = int(stufe);
    s.r = 3.2f + .35f * n;
    s.pos = {f.a.x + SK_AB + haltepunkt * SK_RUNDE, f.mitte().z};
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        s.reiter[size_t(i)].o = {-.3f + .5f * (nr % 2), (float(nr) - (n - 1) * .5f) * 1.1f};
        nr++;
        if (laenge(sp[i].pos - s.pos) > 9) sp[i].pos = s.pos - V2{4, 0};
    }
    const float m = f.mitte().z, eng = SK_BREIT / 2;
    float seite = zufall.n() % 2 ? 1.f : -1.f;
    for (int q = haltepunkt; q < teile(); q++) {
        int letzte = -1, nummer = 0;
        for (float x = f.a.x + SK_AB + q * SK_RUNDE + 11; x < f.a.x + SK_AB + (q + 1) * SK_RUNDE - 4; x += JE[st], nummer++) {
            // Erst nur Balken und Töpflinge, dann Säulen, am Schluss alles. Nie zweimal dasselbe
            int was = nummer == 0 ? (q == 1 ? 2 : 0) : int(zufall.n() % uint32_t(q ? 5 : 3));
            if (!q && was == 2) was = 3;
            if (was == letzte) was = q ? (was + 1) % 5 : was ? 0 : 1;
            letzte = was;
            if (was == 0 || was == 4) {
                s.dinge.push_back({SkArt::Balken, {x, m}});
                if (was == 4 && q >= 2 && st > 0) s.dinge.push_back({SkArt::Balken, {x + 4.6f, m}}), x += 3;
                if (was == 4)
                    for (int k = 0; k < 3; k++) s.dinge.push_back({SkArt::Note, {x + 5 + k * 1.4f, m - seite * 1.2f}});
            } else if (was == 1) {
                for (int k = 0; k < 4 + std::min(q, 2); k++)
                    s.dinge.push_back({SkArt::Topfling, {x + zufall.f(-1.6f, 1.6f), m + (k - (3 + std::min(q, 2)) * .5f) * 2.f}});
            } else if (was == 2) {  // Säule: Auf der anderen Seite geht es durch, dort liegen Noten
                seite = -seite;
                s.dinge.push_back({SkArt::Saeule, {x, m + seite * (s.r + .4f)}});
                for (int k = 0; k < 3; k++) s.dinge.push_back({SkArt::Note, {x - 1.4f + k * 1.4f, m - seite * 1.7f}});
            } else
                for (int k = 0; k < 4; k++)
                    s.dinge.push_back({SkArt::Note, {x - 2 + k * 1.4f, m + seite * (eng - s.r - .8f) * std::sin(k * .8f + .5f)}});
        }
    }
    for (int reihe = 0; reihe < 4; reihe++)  // am Ende stehen zehn Rüstungen wie Kegel
        for (int k = 0; k <= reihe; k++)
            s.dinge.push_back({SkArt::Kegel, {f.a.x + SK_AB + float(teile()) * SK_RUNDE + 13.5f + reihe * 1.7f, m + (k - reihe * .5f) * 1.9f}});
}
void Welt::skFaellt(int i) {
    auto& r = steinkugel.reiter[size_t(i)];
    r.faellt = BLASE[int(stufe)], r.u = {}, r.hoch = r.vy = 0;
    melde(EA::SkFaellt, sp[i].pos, float(i));
}
void Welt::skHeld(int i, const Eingabe& e, bool huepft) {
    auto& p = sp[i];
    auto& s = steinkugel;
    auto& r = s.reiter[size_t(i)];
    p.z = SZ::Frei;
    p.schub = p.gleit = {}, p.ladung = 0, p.laeuft = p.rennt = p.stein = p.halten = false;
    p.schutz = 0, p.leben = std::max(p.leben, 1);
    if (spiel.t == 0) {  // hinauf
        const V2 d = s.pos + r.o - p.pos;
        p.pos = laenge(d) > .2f ? p.pos + norm(d) * .16f : s.pos + r.o;
        p.laeuft = laenge(d) > .2f, p.blick = p.laeuft ? norm(d) : V2{1, 0};
        return;
    }
    if (r.schutz > 0) r.schutz--;
    if (r.faellt > 0) {  // die Blase schwebt hinterher
        const V2 dort{-.7f, (i - 1.5f) * .5f};
        if (s.alle) r.faellt = std::max(r.faellt, SK_HOLT + 1);
        if (r.faellt > SK_HOLT)
            {  // neben der Kugel, dort sieht man ihn
            V2 hin = s.pos + V2{2.f - i / 2 * 1.9f, (i % 2 ? 1.f : -1.f) * (s.r + 1.3f)};
            hin.z = std::clamp(hin.z, feldMitte().z - SK_BREIT / 2 + .8f, feldMitte().z + SK_BREIT / 2 - .8f);
            p.pos = p.pos + (hin - p.pos) * .08f;
        } else  // und am Ende im Bogen wieder hinauf
            p.pos = p.pos + s.v * DT + (s.pos + dort - p.pos) * (1.f / float(r.faellt));
        p.y = 0, p.blick = {1, 0};
        if (s.alle || --r.faellt) return;
        r.o = dort, r.hoch = 1.1f, r.vy = 0, r.schutz = 70;
        p.pos = s.pos + r.o;
        melde(EA::SkZurueck, p.pos, float(i));
        return;
    }
    const V2 weg = s.fertig ? r.o * -.9f : V2{-e.weg.z * .6f, e.weg.x};
    r.u = r.u + (weg * LAUF - r.u) * (r.hoch > 0 ? .04f : .17f);
    const float l = laenge(r.o), rutscht = r.hoch > 0 || s.fertig || r.schutz > 0 ? 0.f : std::max(0.f, l - RUHE[int(stufe)] - .12f * milde(*this)) * RUTSCH[int(stufe)] * (1 - .1f * milde(*this));
    const bool fest = s.fertig || s.alle || r.schutz > 0;
    r.o = r.o + (r.u + V2{-r.o.x * 1.1f, (laenge(r.o) > .01f ? norm(r.o).z * rutscht : 0) + (fest ? 0 : s.neigt * ZIEHT[int(stufe)] * (r.hoch > 0 ? .35f : 1.f) * (1 - .12f * milde(*this)))}) * DT;
    // Zu früh gedrückt zählt auch: Er springt dann im richtigen Augenblick ab
    const bool ruft = skRuft(i);
    if (huepft && ruft && r.hoch <= 0) r.bereit = true;
    if (!ruft) r.bereit = false;
    if ((r.bereit ? skBalken(i) <= ABSPRUNG : huepft) && r.hoch <= 0 && !s.fertig) r.bereit = false, r.vy = AB, r.hoch = .01f, melde(EA::SkHuepft, p.pos, float(i));
    if (r.hoch > 0) {
        r.vy -= SCHWER * DT, r.hoch += r.vy * DT;
        if (r.hoch <= 0) r.hoch = r.vy = 0, melde(EA::SkLandet, p.pos, float(i));
    }
    if (const float k = skKante(); laenge(r.o) > k) {
        if (s.fertig || r.schutz > 0)
            r.o = norm(r.o) * k;
        else if (r.hoch <= 0)
            skFaellt(i);
    }
    p.pos = s.pos + r.o, p.y = r.hoch;
    p.laeuft = laenge(weg) > .2f || s.v.x > 1;  // wer stehen will, muss rückwärts mitlaufen
    p.vorher.weg = laenge(weg) > .2f ? norm(weg) : V2{-1, 0};
    p.blick = norm(p.blick + norm(V2{1.6f, s.v.z * .3f + weg.z * .5f}) * .15f);
}
bool Welt::skSpiel() {
    auto& s = steinkugel;
    const auto& f = plan.kampf[size_t(kampf)].f;
    const float m = f.mitte().z, ab = f.a.x + SK_AB, ziel = ab + float(teile()) * SK_RUNDE;
    if (spiel.runde <= haltepunkt) spiel.runde = haltepunkt + 1, melde(EA::SpielRunde, s.pos, float(spiel.runde));
    for (int i = 0; i < MAX_SPIELER; i++)  // niemand steht im anderen
        for (int k = i + 1; k < MAX_SPIELER; k++) {
            auto &a = s.reiter[size_t(i)], &b = s.reiter[size_t(k)];
            if (!sp[i].aktiv || !sp[k].aktiv || a.faellt || b.faellt) continue;
            const V2 d = b.o - a.o;
            const float l = laenge(d);
            if (l >= .95f) continue;
            const V2 n = l > .01f ? norm(d) : V2{0, 1};
            a.o = a.o - n * ((.95f - l) * .15f), b.o = b.o + n * ((.95f - l) * .15f);
        }
    int oben = 0, kommt = 0;  // kommt: schwebt gerade wieder hinauf
    V2 wo;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && !s.reiter[size_t(i)].faellt) oben++;
    for (int i = 0; i < MAX_SPIELER; i++) kommt += sp[i].aktiv && s.reiter[size_t(i)].faellt > 0 && s.reiter[size_t(i)].faellt <= SK_HOLT;
    if (!oben && !kommt && !s.alle && !s.fertig) {
        s.alle = 1, s.patzer++;
        melde(EA::SkAlle, s.pos);
    }
    // Ihr Weg: in sanften Bögen den Gang entlang, um jede Säule herum und über die Noten
    float spur = m + WELLE[int(stufe)] * std::sin((s.pos.x - ab) * .16f), weit = 99;
    for (auto& d : s.dinge) {
        const float dx = d.pos.x - s.pos.x;
        if (d.weg || dx < -s.r) continue;
        if (d.art == SkArt::Saeule && dx < 15 && dx < weit) weit = dx, spur = d.pos.z > m ? m - 2.f : m + 2.f;
        if (d.art == SkArt::Note && weit > 90 && dx > -.5f && dx < 6) weit = 90, spur = d.pos.z;
    }
    V2 will{(GRUND[int(stufe)] - .12f * milde(*this)) * (1 + .06f * float(spiel.runde - 1)), std::clamp((spur - s.pos.z) * 1.1f, -2.8f, 2.8f)};
    s.neigt += ((s.alle || s.fertig ? 0 : std::clamp(-s.v.z / 1.7f, -1.f, 1.f)) - s.neigt) * .07f;
    if (!oben) will = {};  // ohne jemanden darauf bleibt sie liegen
    if (s.alle) {  // zurück zum letzten Tor. Auf Leicht wartet sie nur
        const float tor = ab + (spiel.runde - 1) * SK_RUNDE;
        const bool rollt = stufe != Stufe::Leicht && s.alle > 45 && s.pos.x > tor + .5f;
        will = {rollt ? -std::min(13.f, 2 + (s.pos.x - tor) * 1.6f) : 0.f, (m - s.pos.z) * .8f};
        s.v = s.v + (will - s.v) * .06f;
        if (++s.alle > 100 && !rollt) {
            if (s.patzer > PATZER[int(stufe)] + (hart() ? 0 : pech)) {
                neuerVersuch();
                return true;
            }
            s.alle = 0, s.v = {};
            for (auto& r : s.reiter)
                if (r.faellt) r.faellt = SK_HOLT;
        }
    } else if (s.fertig)
        will = {s.fertig > SK_KRUMM - 25 ? 0.f : 6.5f, (m - s.pos.z) * 1.5f}, s.v = s.v + (will - s.v) * .05f;
    else
        s.v = s.v + (will - s.v) * .045f;
    s.pos = s.pos + s.v * DT;
    s.weg += s.v.x * DT;
    // Wände: ein Rums, der alle ins Wanken bringt
    if (const float rand = SK_BREIT / 2 - s.r; std::fabs(s.pos.z - m) > rand) {
        const float seite = s.pos.z > m ? 1.f : -1.f, wucht = std::fabs(s.v.z);
        s.pos.z = m + seite * rand;
        if (wucht > 1.3f) {
            for (auto& r : s.reiter) r.u.z += seite * 1.6f;
            melde(EA::SkRums, s.pos + V2{0, seite * s.r}, 0);
        }
        s.v.z *= -.35f;
    }
    if (!s.fertig && !s.alle && spiel.runde < teile() && s.pos.x > ab + spiel.runde * SK_RUNDE) {
        haltepunkt = spiel.runde++;
        melde(EA::SpielRunde, s.pos, float(spiel.runde));
    }
    if (!s.fertig && !s.alle && s.pos.x > ziel) s.fertig = 1, melde(EA::SkZiel, s.pos);
    for (auto& d : s.dinge) {
        d.t++;
        const V2 ab_ = d.pos - s.pos;
        if (d.weg) continue;
        if (d.art == SkArt::Topfling && ab_.x < 13 && ab_.x > -1) {  // nichts wie weg! Weit kommt keiner
            const V2 hin{1.7f, 1.1f * std::sin(d.t * .07f + d.pos.x * .3f) + (ab_.z > 0 ? .12f : -.12f)};
            d.pos = d.pos + hin * DT, d.rennt = true;
            d.pos.z = std::clamp(d.pos.z, m - SK_BREIT / 2 + .7f, m + SK_BREIT / 2 - .7f);
        }
        if (s.alle) {  // beim Zurückrollen fällt um, was sie noch streift
            if (d.art == SkArt::Saeule && laenge(ab_) < s.r + SK_SAEULE) d.weg = true, d.t = 0, melde(EA::SkRums, d.pos, .4f);
            continue;
        }
        switch (d.art) {
            case SkArt::Balken:
                if (!d.nah) {  // der Ruf kommt so, dass ein Sprung darauf hin den Vordersten hinüberbringt
                    float vorn = -s.r;
                    for (int i = 0; i < MAX_SPIELER; i++)
                        if (sp[i].aktiv && !s.reiter[size_t(i)].faellt) vorn = std::max(vorn, s.reiter[size_t(i)].o.x);
                    if (ab_.x - vorn < std::max(1.f, s.v.x) * .7f) d.nah = true, melde(EA::SkBalken, d.pos);
                }
                for (int i = 0; i < MAX_SPIELER; i++) {
                    auto& r = s.reiter[size_t(i)];
                    if (!sp[i].aktiv || r.faellt || r.schutz > 0 || s.fertig || std::fabs(s.pos.x + r.o.x - d.pos.x) > .32f) continue;
                    if (r.hoch > HOCH[int(stufe)]) {
                        if (!(d.wer >> i & 1)) d.wer |= 1 << i, gutschrift(i, 2);
                        continue;
                    }
                    d.traf = true;
                    melde(EA::SkBumm, sp[i].pos, float(i));
                    skFaellt(i);
                }
                if (ab_.x < -s.r - 1) {
                    d.weg = true;
                    if (oben == spielerzahl() && !d.traf) s.zusammen++, melde(EA::SkAlleDrueber, s.pos, float(oben));
                }
                break;
            case SkArt::Saeule:
                if (laenge(ab_) > s.r + SK_SAEULE) break;
                d.weg = true, d.t = 0;
                s.v = {-1.4f, ab_.z > 0 ? -1.6f : 1.6f};
                for (auto& r : s.reiter)
                    if (r.schutz <= 0) r.u.x += 3.2f;  // die Kugel bremst, alle stolpern nach vorn
                melde(EA::SkRums, d.pos, 1);
                break;
            case SkArt::Topfling:
                if (laenge(ab_) > s.r * .45f + .3f) break;
                d.weg = true, d.t = 0, s.platt++;
                besiegt++, teamPunkte += anteil(Art::Knochling);
                melde(EA::SkPlatt, d.pos, float(s.platt));
                break;
            case SkArt::Note:
                for (int i = 0; i < MAX_SPIELER && !d.weg; i++)
                    if (sp[i].aktiv && !s.reiter[size_t(i)].faellt && laenge(s.pos + s.reiter[size_t(i)].o - d.pos) < 1.35f) {
                        d.weg = true, d.t = 0, s.noten++;
                        gutschrift(i, 3);
                        melde(EA::SkNote, d.pos, float(s.noten), El::Kein, {float(i), 0});
                    }
                if (ab_.x < -s.r - 2) d.weg = true, d.t = 999;
                break;
            case SkArt::Kegel:
                if (laenge(ab_) > s.r * .8f + .4f) break;
                d.weg = true, d.t = 0, s.kegel++;
                melde(EA::SkKegel, d.pos, float(s.kegel), El::Kein, norm(ab_));
                for (auto& q : s.dinge)  // sie reißen einander um
                    if (q.art == SkArt::Kegel && !q.weg && laenge(q.pos - d.pos) < 2.3f && zufall.n() % 3 == 0)
                        q.weg = true, q.t = 0, s.kegel++, melde(EA::SkKegel, q.pos, float(s.kegel), El::Kein, norm(ab_));
                break;
        }
    }
    if (!s.fertig) return true;
    if (++s.fertig == SK_KRUMM) melde(EA::SkPlatzt, s.pos, s.r);  // an der letzten Mauer zerbröselt sie
    if (s.fertig == SK_KRUMM + 1) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) s.reiter[size_t(i)].hoch += skHoehe(s.reiter[size_t(i)].o), s.reiter[size_t(i)].faellt = 0;
        s.platzt = true;
    }
    if (s.fertig < FERTIG) return true;
    for (auto& p : sp) p.y = 0;
    s.da = false;
    return false;
}
// Computerfreunde: in der Mitte bleiben, gegen den Zug der Kurve halten, vor dem Balken hüpfen
bool Welt::skComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = steinkugel;
    if (spiel.art != SA::Kugel) return false;
    e = Eingabe{};
    const auto& r = s.reiter[size_t(i)];
    if (spiel.t <= 0 || s.fertig || s.alle || r.faellt) return true;
    auto wuerfel = [&](int a, int b) {
        const uint32_t h = uint32_t(a) * 73856093u ^ uint32_t(b) * 19349663u ^ uint32_t(i + 1) * 83492791u;
        return float((h >> 7) % 1000) / 1000;
    };
    for (auto& d : s.dinge) {
        const float dx = d.pos.x - s.pos.x;
        if (d.weg || dx < -1) continue;
        if (d.art == SkArt::Balken && r.hoch <= 0) {
            const float bis = d.pos.x - (s.pos.x + r.o.x), v = std::max(1.f, s.v.x + r.u.x);
            if (bis > .2f && bis < v * .3f + .1f && wuerfel(int(d.pos.x * 3), 7 + s.patzer * 5) < .45f + .56f * koennen) e.hoch = takt % 2;
        }
    }
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    const V2 dort{.35f - .7f * (nr / 2), (nr % 2 ? .55f : -.55f) * (spielerzahl() > 1 ? 1.f : 0.f)};
    if (wuerfel(takt / 20, 3) > .62f + .4f * koennen) return true;
    const V2 weg = (dort - r.o) * .9f - V2{0, s.neigt * ZIEHT[int(stufe)] / LAUF} - norm(r.o) * (std::max(0.f, laenge(r.o) - RUHE[int(stufe)]) * RUTSCH[int(stufe)] / LAUF);
    const V2 b = laenge(weg) > 1 ? norm(weg) : weg;
    e.weg = {b.z, -b.x};
    return true;
}
}  // namespace sim
