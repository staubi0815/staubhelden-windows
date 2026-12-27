// 4-1 „Die Steinkugel": Alle stehen oben auf einer riesigen Kugel. Sie rollt von selbst und sucht sich ihren Weg um die Säulen.
// Zu tun gibt es nur zweierlei: oben bleiben (in jeder Kurve zieht es alle nach außen, da hält man dagegen) und nicht in die Löcher
// treten: Sie rollen von hinten unter den Füßen durch, man springt darüber oder geht zur Seite. Je mehr Spieler, desto größer die Kugel. Wer abrutscht, schwebt kurz in einer Blase hinterher. Unterwegs Töpflinge zum Plattrollen und Noten. Sind zu viele zugleich unten, rollt sie zum letzten Tor zurück.
// Weh tut hier nichts. Der Stick gilt vom Bild aus: hoch heißt den Gang entlang (nach +x)
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
constexpr float LAUF = 4.1f, AB = 7.4f, SCHWER = 21, RUTSCH[STUFEN] = {.62f, .95f, 1.2f, 1.45f}, RUHE[STUFEN] = {1.1f, .6f, .4f, .25f},
                GRUND[STUFEN] = {3.2f, 3.7f, 4.1f, 4.5f}, ZIEHT[STUFEN] = {1.3f, 2.1f, 2.6f, 2.9f}, WELLE[STUFEN] = {2.4f, 3.2f, 3.6f, 4.f}, FRUEH[STUFEN] = {1.2f, .95f, .7f, .5f}, ABSPRUNG = .35f, HOCH[STUFEN] = {.22f, .36f, .42f, .5f}, JE[STUFEN] = {12.5f, 10.5f, 9.2f, 8.2f};
constexpr int BLASE[STUFEN] = {80, 110, 140, 170}, PATZER[STUFEN] = {99, 99, 6, 3}, FERTIG = SK_KRUMM + 65;
// Nach jedem gemeinsamen Sturz geht es etwas leichter, nur nicht auf Hardcore
static float milde(const Welt& w) { return w.stufe == Stufe::Hardcore ? 0.f : float(std::min(4, w.steinkugel.patzer + w.pech)); }
float Welt::skKante() const { return steinkugel.r * .74f; }
float Welt::skRuhe() const { return RUHE[int(stufe)] + .75f * (steinkugel.r - 3.6f); }
int Welt::skNoetig() const {  // so viele müssen oben bleiben, sonst rollt sie zurück
    const int n = std::max(1, spielerzahl());
    if (!mitgemacht()) return n;  // liegen alle Steuerungen herum, kommt sie nicht voran
    return int(stufe) < 2 ? (n + 1) / 2 : std::max(1, n - 1);
}
float Welt::skGross(int n) { return n < 2 ? 3.6f : n == 2 ? 4.5f : n == 3 ? 5.5f : 6.3f; }
// Wo ist das Loch gerade? pos.x: dort muss die Kugel sein, damit es ganz oben liegt. pos.z: so weit neben ihrer Mitte bleibt es immer
float Welt::skDreht(const SkDing& d) const { return (steinkugel.pos.x - d.pos.x) / steinkugel.r; }
V2 Welt::skLochOrt(const SkDing& d) const {
    const float r = steinkugel.r;
    // Rollt sie zur Seite, wandern die Löcher ein wenig mit
    const float z = std::clamp(d.pos.z + SK_SEITE * (steinkugel.pos.z - feldMitte().z), -.95f * r, .95f * r);
    return {std::sqrt(r * r - z * z) * std::sin(std::clamp(skDreht(d), -1.57f, 1.57f)), z};
}
float Welt::skLoch(int i) const {
    float nah = -1;
    const auto& s = steinkugel;
    const V2 o = s.reiter[size_t(i)].o;
    for (auto& d : s.dinge) {
        if (d.art != SkArt::Loch || d.weg) continue;
        const float z = skLochOrt(d).z, quer = std::sqrt(std::max(.1f, s.r * s.r - z * z));
        const float t = (d.pos.x + s.r * std::asin(std::clamp(o.x / quer, -.95f, .95f)) - s.pos.x) / std::max(1.f, s.v.x);
        if (t > .05f && t < 2 && (nah < 0 || t < nah) && std::fabs(o.z - z - SK_SEITE * s.v.z * t) < SK_LOCH) nah = t;
    }
    return nah;
}
bool Welt::skRuft(int i) const {
    const float t = skLoch(i);
    return t >= 0 && t < FRUEH[int(stufe)] && !steinkugel.reiter[size_t(i)].faellt && !steinkugel.alle && !steinkugel.fertig;
}
V2 Welt::skSteht(int i) const {  // sein Platz: alle nebeneinander, jeder zweite einen Schritt weiter hinten
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[size_t(k)].aktiv;
    const int n = std::max(1, spielerzahl());
    return {n > 1 ? steinkugel.r * (nr % 2 ? -.17f : .17f) : 0.f, (float(nr) - float(n - 1) * .5f) * 1.9f};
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
    s.r = skGross(n);
    s.pos = {f.a.x + SK_AB + haltepunkt * SK_RUNDE, f.mitte().z};
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        s.reiter[size_t(i)].o = skSteht(i);
        if (laenge(sp[i].pos - s.pos) > 9) sp[i].pos = s.pos - V2{4, 0};
    }
    const float m = f.mitte().z;
    float seite = zufall.n() % 2 ? 1.f : -1.f;
    s.bogen = zufall.f(0, 6.28f);
    // Eine Reihe Löcher quer über die Kugel. Auf Leicht bleiben zwei Plätze frei, dort steht man sicher. Die allererste geht über die ganze Breite
    const int plaetze = int(2 * skKante() * .95f / SK_REIHE);
    auto reihe = [&](float x, int frei) {
        uint32_t zu = 0;
        while (frei-- > 0) zu |= 1u << (zufall.n() % uint32_t(plaetze));
        bool erstes = true;
        for (int k = 0; k < plaetze; k++) {
            if (zu >> k & 1) continue;
            SkDing d{SkArt::Loch, {x, (float(k) - float(plaetze - 1) * .5f) * SK_REIHE}};
            d.rennt = std::exchange(erstes, false);
            s.dinge.push_back(d);
        }
    };
    for (int q = haltepunkt; q < teile(); q++) {
        int letzte = -1, nummer = 0;
        for (float x = f.a.x + SK_AB + q * SK_RUNDE + 11; x < f.a.x + SK_AB + (q + 1) * SK_RUNDE - 4; x += JE[st], nummer++) {
            // Erst nur Löcher und Töpflinge, dann Säulen, am Schluss alles. Nie zweimal dasselbe
            int was = nummer == 0 ? (q == 1 ? 2 : 0) : int(zufall.n() % uint32_t(q ? 5 : 3));
            if (!q && was == 2) was = 3;
            if (was == letzte) was = q ? (was + 1) % 5 : was ? 0 : 1;
            letzte = was;
            if (was == 0 || was == 4) {
                const int frei = q == 0 && nummer == 0 ? 0 : st == 0 ? 2 : st == 1 ? 1 : int(zufall.n() % 2);
                reihe(x, frei);
                if (was == 4 && q >= 2 && st > 0) reihe(x + 4.8f, frei), x += 3;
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
                    s.dinge.push_back({SkArt::Note, {x - 2 + k * 1.4f, m + seite * 2.6f * std::sin(k * .8f + .5f)}});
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
        const V2 dort = skSteht(i);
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
    const V2 weg = s.fertig ? r.o * -.9f : V2{-e.weg.z * .8f, e.weg.x};
    r.u = r.u + (weg * LAUF - r.u) * (r.hoch > 0 ? .04f : .17f);
    // Oben ist es flach: Auf der großen Kugel ist der flache Fleck größer, und erst ein Stück daneben fängt es an zu rutschen
    const float gross = s.r / 3.55f, quer = std::max(0.f, std::fabs(r.o.x) - .24f * s.r) * (r.o.x > 0 ? 1.f : -1.f);
    const float l = laenge(r.o), rutscht = r.hoch > 0 || s.fertig || r.schutz > 0 ? 0.f : std::max(0.f, l - skRuhe() - .12f * milde(*this)) / gross * RUTSCH[int(stufe)] * (1 - .1f * milde(*this));
    const bool fest = s.fertig || s.alle || r.schutz > 0;
    r.o = r.o + (r.u + V2{-quer * 1.6f, (laenge(r.o) > .01f ? norm(r.o).z * rutscht : 0) + (fest ? 0 : s.neigt * ZIEHT[int(stufe)] * (r.hoch > 0 ? .35f : 1.f) * (1 - .12f * milde(*this)))}) * DT;
    // Zu früh gedrückt zählt auch, sogar noch in der Luft: Er geht in die Hocke und springt im richtigen Augenblick ab
    const bool ruft = skRuft(i);
    if (huepft && ruft && !r.bereit) r.bereit = true, melde(EA::SkBereit, p.pos, float(i));
    if (!ruft) r.bereit = false;
    if ((r.bereit ? skLoch(i) <= ABSPRUNG : huepft) && r.hoch <= 0 && !s.fertig) r.bereit = false, r.vy = AB, r.hoch = .01f, melde(EA::SkHuepft, p.pos, float(i));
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
    if (oben + kommt < skNoetig() && !s.alle && !s.fertig) {
        const bool dabei_ = mitgemacht();
        s.alle = 1, s.patzer += dabei_, s.hier += dabei_, s.fiel = s.pos.x;
        melde(EA::SkAlle, s.pos);
    }
    // Ihr Weg: mal nach links, mal nach rechts, nie ganz gleich lang. Dazu um jede Säule herum und über die Noten
    const float lauf = s.pos.x - ab;
    float spur = m + WELLE[int(stufe)] * std::min(1.f, lauf / 12) * std::sin(lauf * .2f + 1.1f * std::sin(lauf * .083f + s.bogen) + s.bogen), weit = 99;
    for (auto& d : s.dinge) {
        const float dx = d.pos.x - s.pos.x;
        if (d.weg || dx < -s.r) continue;
        if (d.art == SkArt::Saeule && dx < 15 && dx < weit) weit = dx, spur = d.pos.z > m ? m - 2.f : m + 2.f;
        if (d.art == SkArt::Note && weit > 90 && dx > -.5f && dx < 6) weit = 90, spur = d.pos.z;
    }
    spur = std::clamp(spur, m - (SK_BREIT / 2 - s.r - .15f), m + (SK_BREIT / 2 - s.r - .15f));
    V2 will{(GRUND[int(stufe)] - .12f * milde(*this)) * (1 + .06f * float(spiel.runde - 1)), std::clamp((spur - s.pos.z) * 1.3f, -2.9f, 2.9f)};
    s.neigt += ((s.alle || s.fertig ? 0 : std::clamp(-s.v.z / 1.9f, -1.f, 1.f)) - s.neigt) * .07f;
    if (!oben) will = {};  // ohne jemanden darauf bleibt sie liegen
    if (s.alle) {  // zurück zum letzten Tor. Auf Leicht nur ein kleines Stück
        const float anfang = ab + (spiel.runde - 1) * SK_RUNDE, tor = stufe == Stufe::Leicht ? std::max(anfang, s.fiel - 8) : anfang;
        const bool rollt = s.alle > 45 && s.pos.x > tor + .5f;
        will = {rollt ? -std::min(13.f, 2 + (s.pos.x - tor) * 1.6f) : 0.f, (m - s.pos.z) * .8f};
        s.v = s.v + (will - s.v) * .06f;
        if (++s.alle > 100 && !rollt) {
            if (s.patzer > PATZER[int(stufe)] + (hart() ? 0 : pech)) {
                neuerVersuch();
                return true;
            }
            s.alle = 0, s.v = {};
            // Die Löcher sind alle wieder da. Wer es dreimal an derselben Stelle versucht hat, kommt auf Leicht und Mittel ohne sie vorbei
            for (auto& d : s.dinge)
                if (d.art == SkArt::Loch && d.pos.x > s.pos.x + 2) d.weg = d.nah = d.traf = d.gezaehlt = false, d.wer = 0, d.t = 0;
            if (s.hier >= 3 && int(stufe) < 2)
                for (auto& d : s.dinge) d.weg |= d.art == SkArt::Loch && std::fabs(d.pos.x - s.fiel) < s.r + 1;
            for (auto& r : s.reiter)
                if (r.faellt) r.faellt = SK_HOLT;
        }
    } else if (s.fertig)
        will = {s.fertig > SK_KRUMM - 25 ? 0.f : 6.5f, (m - s.pos.z) * 1.5f}, s.v = s.v + (will - s.v) * .05f;
    else
        s.v = s.v + (will - s.v) * .045f;
    s.pos = s.pos + s.v * DT;
    s.weg += s.v.x * DT;
    if (s.pos.x > s.fiel + s.r + 6) s.hier = 0;  // vorbei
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
            case SkArt::Loch: {
                const float dreht = skDreht(d);
                if (dreht > 1.65f) d.weg = true;
                if (dreht < -1.65f || d.weg) break;
                if (d.rennt && !d.nah) {  // der Ruf kommt so, dass ein Sprung darauf hin den Hintersten hinüberbringt
                    float hinten = s.r;
                    for (int i = 0; i < MAX_SPIELER; i++)
                        if (sp[i].aktiv && !s.reiter[size_t(i)].faellt) hinten = std::min(hinten, s.reiter[size_t(i)].o.x);
                    if (ab_.x + hinten < std::max(1.f, s.v.x) * .7f) d.nah = true, melde(EA::SkBalken, d.pos);
                }
                const V2 loch = skLochOrt(d);
                for (int i = 0; i < MAX_SPIELER; i++) {
                    auto& r = s.reiter[size_t(i)];
                    if (!sp[i].aktiv || r.faellt || r.schutz > 0 || s.fertig) continue;
                    const V2 zu = r.o - loch;
                    if (const float flach = std::max(.35f, std::cos(dreht)); laenge({zu.x / flach, zu.z}) > SK_LOCH - .12f) continue;
                    if (r.hoch > HOCH[int(stufe)]) {
                        if (!(d.wer >> i & 1)) d.wer |= 1 << i, gutschrift(i, 2);
                        continue;
                    }
                    if (r.vy > 0) continue;  // schon abgesprungen, das gilt
                    for (auto& q : s.dinge) q.traf |= q.art == SkArt::Loch && std::fabs(q.pos.x - d.pos.x) < .1f;
                    melde(EA::SkBumm, sp[i].pos, float(i));
                    skFaellt(i);
                }
                if (d.rennt && !d.gezaehlt && dreht > .6f) {
                    d.gezaehlt = true;
                    if (oben == spielerzahl() && !d.traf) s.zusammen++, melde(EA::SkAlleDrueber, s.pos, float(oben));
                }
                break;
            }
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
// Computerfreunde: in der Mitte bleiben, gegen den Zug der Kurve halten, vor dem Loch hüpfen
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
    if (skRuft(i) && !r.bereit && r.hoch <= 0) {  // jedes Loch ein neuer Versuch
        const float bis = skLoch(i);
        if (bis < .45f && bis > .2f && wuerfel(int((s.pos.x + bis * s.v.x) / 2), 7 + s.patzer * 5) < .45f + .56f * koennen) e.hoch = takt % 2;
    }
    const V2 dort = skSteht(i);
    if (wuerfel(takt / 20, 3) > .62f + .4f * koennen) return true;
    const V2 weg = (dort - r.o) * .9f - V2{0, s.neigt * ZIEHT[int(stufe)] / LAUF} - norm(r.o) * (std::max(0.f, laenge(r.o) - skRuhe()) * RUTSCH[int(stufe)] * 3.55f / s.r / LAUF);
    const V2 b = laenge(weg) > 1 ? norm(weg) : weg;
    e.weg = {b.z, -b.x / .8f};
    return true;
}
}  // namespace sim
