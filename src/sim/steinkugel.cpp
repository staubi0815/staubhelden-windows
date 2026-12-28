// 4-1 „Die Steinkugel": Alle stehen oben auf einer riesigen Kugel. Sie rollt von selbst und sucht sich ihren Weg um die Säulen.
// Zu tun gibt es nur zweierlei: oben bleiben (in jeder Kurve zieht es alle nach außen, da hält man dagegen) und nicht über das
// stolpern, was in ihr steckt: Im Gang stehen Wachen. Die Kugel rollt über sie hinweg, und ihre Schilde, Helme und Hellebarden bleiben stecken. Eine halbe
// Drehung später kommen sie von hinten unter den Füßen durch, in genau der Reihe, in der die Wachen standen. Man springt darüber (auch doppelt) oder geht zur Seite.
// Man kann weit hinunterlaufen, fast bis an die Seite. Gehend kommt man von dort nur langsam wieder hoch, rennend immer. Je mehr Spieler, desto größer die Kugel. Wer abrutscht, schwebt kurz in einer Blase hinterher. Unterwegs Töpflinge zum Plattrollen und Noten. Sind zu viele zugleich unten, rollt sie zum letzten Tor zurück.
// Weh tut hier nichts. Der Stick gilt vom Bild aus: hoch heißt den Gang entlang (nach +x)
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
constexpr float PI = 3.14159265f, LAUF = 4.3f, RUTSCH[STUFEN] = {.9f, 1.5f, 1.9f, 2.2f}, RUHE[STUFEN] = {1.7f, 1.3f, 1.f, .8f}, BERG[STUFEN] = {.4f, .52f, .58f, .62f},  // BERG: so mühsam wird es zu Fuß ganz unten
                SANFT[STUFEN] = {1.f, 1.5f, 2.f, 2.4f},  // schneller zieht es ganz unten niemanden hinunter: Rennen ist immer stärker
                GRUND[STUFEN] = {3.2f, 3.7f, 4.1f, 4.5f}, ZIEHT[STUFEN] = {1.3f, 2.1f, 2.6f, 2.9f}, WELLE[STUFEN] = {2.4f, 3.2f, 3.6f, 4.f}, JE[STUFEN] = {12.5f, 10.5f, 9.2f, 8.2f},
                HOCH[STUFEN] = {.12f, .2f, .3f, .4f}, TRITT[STUFEN] = {.5f, .58f, .68f, .7f};  // so hoch ist drüber, und so nah an seiner Mitte stolpert man
constexpr float TRIFFT[STUFEN][2] = {{.98f, .95f}, {.8f, .7f}, {.82f, .83f}, {.45f, .4f}};  // Computerfreunde: so sicher springen auch die Schwachen, allein und in der Gruppe
constexpr int HALT[STUFEN] = {50, 36, 26, 18};  // so lange rudert er ganz unten noch, dann fällt er
constexpr int BLASE[STUFEN] = {80, 110, 140, 170}, PATZER[STUFEN] = {99, 99, 6, 3}, FERTIG = SK_KRUMM + 65;
// Nach jedem gemeinsamen Sturz geht es etwas leichter, nur nicht auf Hardcore
static float milde(const Welt& w) { return w.stufe == Stufe::Hardcore ? 0.f : float(std::min(4, w.steinkugel.patzer + w.pech)); }
// Das erste Drittel ist gemütlich, danach rollt sie immer schneller und schwenkt schärfer. In den letzten Kurven kommt man nur noch mit R nach oben
constexpr float FLINK[STUFEN] = {.22f, .34f, .4f, .45f}, ENG[STUFEN] = {.35f, 1.35f, .95f, .95f}, REISST[STUFEN] = {.4f, 1.9f, 1.9f, 2.f};
float Welt::skWild(float x) const {
    const float u = (x - plan.kampf[size_t(kampf)].f.a.x - SK_AB) / (float(teile()) * SK_RUNDE);
    return std::clamp((u - .33f) / .55f, 0.f, 1.f);
}
float Welt::skKante() const { return steinkugel.r * .9f; }
float Welt::skRuhe() const { return RUHE[int(stufe)] + .75f * (steinkugel.r - 4.2f); }
int Welt::skNoetig() const {  // so viele müssen oben bleiben, sonst rollt sie zurück
    if (!mitgemacht()) return std::max(1, spielerzahl());  // liegen alle Steuerungen herum, kommt sie nicht voran
    const int n = int(std::count_if(sp.begin(), sp.end(), [&](auto& p) { return p.aktiv && (p.computer || takt - p.regt < 20 * TAKT); }));  // wer seine weggelegt hat, hält die anderen nicht auf
    return stufe == Stufe::Leicht ? (n + 1) / 2 : std::max(1, n - 1);
}
float Welt::skGross(int n) { return n < 2 ? 4.2f : n == 2 ? 4.9f : n == 3 ? 5.7f : 6.3f; }
// Wo ist das Teil gerade? pos.x: dort muss die Kugel sein, damit es ganz oben liegt. Eine halbe Drehung davor steht die Wache. pos.z: so weit neben ihrer Mitte bleibt es immer
float Welt::skDreht(const SkDing& d) const { return (steinkugel.pos.x - d.pos.x) / steinkugel.r; }
V2 Welt::skTeilOrt(const SkDing& d) const {
    const float r = steinkugel.r;
    // Rollt sie zur Seite, wandert alles ein wenig mit
    const float z = std::clamp(d.pos.z + SK_SEITE * (steinkugel.pos.z - feldMitte().z), -.95f * r, .95f * r);
    return {std::sqrt(r * r - z * z) * sinus(std::clamp(skDreht(d), -1.57f, 1.57f)), z};
}
// So weit unten steht er: 0 oben, wo es flach ist, 1 an der Kante
float Welt::skTief(int i) const {
    const float l = laenge(steinkugel.reiter[size_t(i)].o), a = skRuhe();
    return std::clamp((l - a) / (skKante() - a), 0.f, 1.f);
}
float Welt::skTeil(int i, float ab, int* welches) const {
    float nah = -1;
    bool da = false;
    const auto& s = steinkugel;
    const V2 o = s.reiter[size_t(i)].o;
    for (auto& d : s.dinge) {
        if (d.art != SkArt::Teil || d.weg) continue;
        const float z = skTeilOrt(d).z, quer = std::sqrt(std::max(.1f, s.r * s.r - z * z));
        const float t = (d.pos.x + s.r * arcsin(std::clamp(o.x / quer, -.95f, .95f)) - s.pos.x) / std::max(1.f, s.v.x);
        if (t > ab && t < 2 && (!da || t < nah) && std::fabs(o.z - z - SK_SEITE * s.v.z * t) < SK_TEIL) {
            nah = t, da = true;
            if (welches) *welches = int(&d - s.dinge.data());
        }
    }
    return nah;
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
    // Eine Reihe Wachen, quer über die ganze Kugel. Auf Leicht bleiben zwei Plätze frei, dort steht man sicher. Die allererste geht über die ganze Breite
    int plaetze = int(2 * skKante() * .95f / SK_REIHE);
    plaetze += (plaetze ^ n) & 1;  // so viele, dass am Startplatz jedes Spielers etwas steckt und nie eine Lücke
    auto reihe = [&](float x, int frei) {
        uint32_t zu = 0;
        while (frei-- > 0) zu |= 1u << (zufall.n() % uint32_t(plaetze));
        bool erstes = true;
        for (int k = 0; k < plaetze; k++) {
            if (zu >> k & 1) continue;
            SkDing d{SkArt::Teil, {x, (float(k) - float(plaetze - 1) * .5f) * SK_REIHE}};
            d.rennt = std::exchange(erstes, false);
            s.dinge.push_back(d);
        }
    };
    for (int k = 0; k < 4 && !haltepunkt; k++) s.dinge.push_back({SkArt::Note, {s.pos.x + 7 + k * 1.4f, m + seite * 1.6f}});
    for (int q = haltepunkt; q < teile(); q++) {
        int letzte = -1, nummer = 0;
        // Die allererste Reihe steht noch vor der Kugel: Man sieht zu, wie sie hinüberrollt, und dann, was davon oben ankommt
        for (float x = f.a.x + SK_AB + q * SK_RUNDE + (q ? 11.f : PI * s.r + 8); x < f.a.x + SK_AB + (q + 1) * SK_RUNDE - 4; x += JE[st] * (1 + FLINK[st] * skWild(x)), nummer++) {
            // Erst nur Wachen und Töpflinge, dann Säulen, am Schluss alles. Nie zweimal dasselbe
            // Jede zweite Aufgabe ist eine Reihe Wachen: 0, ab dem zweiten Tor auch 4 mit Noten dahinter
            int was = 0;
            if ((nummer + (q == 1)) % 2 == 0) was = q && zufall.n() % 2 ? 4 : 0;
            else {
                was = nummer == 0 ? 2 : 1 + int(zufall.n() % 3);
                if (!q && was == 2) was = 3;
                if (was == letzte) was = !q ? 4 - was : was % 3 + 1;
                letzte = was;
            }
            if (was == 0 || was == 4) {
                const int frei = q == 0 && nummer == 0 ? 0 : st == 0 ? 2 : st == 1 ? 1 : int(zufall.n() % 2);
                reihe(x, frei);
                if (was == 4 && q >= 2 && st > 0) reihe(x + 4.8f * (1 + FLINK[st] * skWild(x)), frei), x += 3;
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
                    s.dinge.push_back({SkArt::Note, {x - 2 + k * 1.4f, m + seite * 2.6f * sinus(k * .8f + .5f)}});
        }
    }
    for (auto& d : s.dinge) d.steckt = d.art == SkArt::Teil && skDreht(d) > -PI;  // geht es mittendrin los, steckt schon etwas
    for (int reihe = 0; reihe < 4; reihe++)  // am Ende stehen zehn Rüstungen wie Kegel
        for (int k = 0; k <= reihe; k++)
            s.dinge.push_back({SkArt::Kegel, {f.a.x + SK_AB + float(teile()) * SK_RUNDE + 13.5f + reihe * 1.7f, m + (k - reihe * .5f) * 1.9f}});
}
void Welt::skFaellt(int i) {
    auto& r = steinkugel.reiter[size_t(i)];
    auto& p = sp[i];
    r.faellt = BLASE[int(stufe)], r.u = {}, r.kippt = 0;
    p.z = SZ::Frei, p.y = p.vy = 0, p.luft = p.hMerken = 0, p.rennt = false;
    melde(EA::SkFaellt, sp[i].pos, float(i));
}
void Welt::skHeld(int i, const Eingabe& e, bool huepft) {
    auto& p = sp[i];
    auto& s = steinkugel;
    auto& r = s.reiter[size_t(i)];
    if (p.z != SZ::Luft || spiel.t == 0 || r.faellt > 0) p.z = SZ::Frei;
    p.schub = p.gleit = {}, p.ladung = 0, p.laeuft = p.rennt = p.stein = p.halten = false;
    p.schutz = 0, p.leben = std::max(p.leben, 1);
    if (p.hMerken > 0) p.hMerken--;
    if (spiel.t == 0) {  // hinauf
        p.y = 0;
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
        r.o = dort, r.schutz = 70;
        p.z = SZ::Luft, p.y = 1.1f, p.vy = 0, p.luft = 1, p.kante = 0, p.schlag = false;
        p.pos = s.pos + r.o;
        melde(EA::SkZurueck, p.pos, float(i));
        return;
    }
    const bool luft = p.z == SZ::Luft, fest = s.fertig || s.alle || r.schutz > 0;
    const int st = int(stufe);
    const float wild = skWild(s.pos.x);
    const float l = laenge(r.o), tief = luft ? 0.f : skTief(i), leicht = milde(*this), kante = skKante();
    const V2 aussen = l > .01f ? norm(r.o) : V2{};
    p.rennt = e.renn && !s.fertig && laenge(e.weg) > .5f;
    V2 weg = (s.fertig ? r.o * -.9f : V2{-e.weg.z * .8f, e.weg.x}) * (LAUF * (p.rennt ? w.k.rennen : 1.f));
    // Hinunter bremst er von selbst, sonst schösse man rennend über die Kante. Hinauf wird es zu Fuß immer mühsamer
    if (const float raus = punkt(weg, aussen); !s.fertig) weg = weg - aussen * (raus * tief * (raus > 0 ? .75f : p.rennt ? .12f : BERG[st]));
    r.u = r.u + (weg - r.u) * .2f;
    // Oben ist es flach, weiter unten rutscht er sacht, und in der Kurve zieht es alle nach außen
    const float quer = std::max(0.f, std::fabs(r.o.x) - .24f * s.r) * (r.o.x > 0 ? 1.f : -1.f), seite = r.o.z > 0 ? 1.f : -1.f;
    float zug = fest ? 0 : aussen.z * RUTSCH[st] * tief * (1 - .1f * leicht) + s.neigt * ZIEHT[st] * (1 + ENG[st] * wild) * (luft ? .35f : 1.f) * (1 - .12f * leicht);
    if (const float hoechstens = 3.2f + REISST[st] * wild * (1 - tief) + (SANFT[st] - 3.2f) * tief; zug * seite > hoechstens) zug = seite * hoechstens;
    r.o = r.o + (r.u + V2{-quer * 1.6f, zug}) * DT;
    // Springen geht wie überall: zweimal, kurz oder lang gedrückt, und in der Luft lenkt man weiter. Die Kugel nimmt ihn dabei mit
    if (luft) {
        Eingabe f = e;
        f.hoch |= f.angriff || st == 0;  // auf Leicht springt auch ein kurzer Druck ganz hoch
        inDerLuft(i, f, false, huepft && !s.fertig);
    } else if ((huepft || p.hMerken > 0) && !s.fertig)
        springen(i);
    if (laenge(r.o) > kante) {  // ganz unten rudert er noch ein wenig, dann erst fällt er
        r.o = norm(r.o) * kante;
        if (!fest && p.z != SZ::Luft && ++r.kippt > HALT[st]) skFaellt(i);
    } else if (r.kippt > 0 && p.z != SZ::Luft)
        r.kippt--;
    if (r.faellt) return;
    p.pos = s.pos + r.o;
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
    float spur = m + WELLE[int(stufe)] * std::min(1.f, lauf / 12) * sinus(lauf * .2f + 1.1f * sinus(lauf * .083f + s.bogen) + s.bogen), weit = 99;
    for (auto& d : s.dinge) {
        const float dx = d.pos.x - s.pos.x;
        if (d.weg || dx < -s.r) continue;
        if (d.art == SkArt::Saeule && dx < 15 && dx < weit) weit = dx, spur = d.pos.z > m ? m - 2.f : m + 2.f;
        if (d.art == SkArt::Note && weit > 90 && dx > -.5f && dx < 6) weit = 90, spur = d.pos.z;
    }
    spur = std::clamp(spur, m - (SK_BREIT / 2 - s.r - .15f), m + (SK_BREIT / 2 - s.r - .15f));
    const float wild = skWild(s.pos.x);
    V2 will{(GRUND[int(stufe)] - .12f * milde(*this)) * (1 + .06f * float(spiel.runde - 1)) * (1 + FLINK[int(stufe)] * wild), std::clamp((spur - s.pos.z) * (1.3f + .5f * wild), -2.9f - 1.4f * wild, 2.9f + 1.4f * wild)};
    s.neigt += ((s.alle || s.fertig ? 0 : std::clamp(-s.v.z / 1.9f, -1.f, 1.f)) - s.neigt) * .07f;
    if (!oben || (!mitgemacht() && !s.fertig)) will = {};  // ohne jemanden darauf bleibt sie liegen, und auch, wenn alle die Steuerung weggelegt haben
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
            // Alles steckt wieder da. Wer es dreimal an derselben Stelle versucht hat, kommt auf Leicht und Mittel ohne sie vorbei
            for (auto& d : s.dinge)
                if (d.art == SkArt::Teil && d.pos.x > s.pos.x + 2) d.weg = d.nah = d.traf = d.gezaehlt = false, d.wer = 0, d.t = 0;
            if (s.hier >= 3 && int(stufe) < 2)
                for (auto& d : s.dinge) d.weg |= d.art == SkArt::Teil && std::fabs(d.pos.x - s.fiel) < s.r + 1;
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
            const V2 hin{1.7f, 1.1f * sinus(d.t * .07f + d.pos.x * .3f) + (ab_.z > 0 ? .12f : -.12f)};
            d.pos = d.pos + hin * DT, d.rennt = true;
            d.pos.z = std::clamp(d.pos.z, m - SK_BREIT / 2 + .7f, m + SK_BREIT / 2 - .7f);
        }
        if (d.art == SkArt::Teil && skDreht(d) < -PI - .05f) d.steckt = false;  // beim Zurückrollen steht die Wache wieder auf
        if (d.art == SkArt::Teil && !d.steckt && skDreht(d) > -PI) {
            d.steckt = true;
            if (d.rennt) melde(EA::SkWache, {d.pos.x - PI * s.r, s.pos.z}, float(std::count_if(s.dinge.begin(), s.dinge.end(), [&](auto& q) { return q.art == SkArt::Teil && std::fabs(q.pos.x - d.pos.x) < .1f; })));
        }
        if (s.alle) {  // beim Zurückrollen fällt um, was sie noch streift
            if (d.art == SkArt::Saeule && laenge(ab_) < s.r + SK_SAEULE) d.weg = true, d.t = 0, melde(EA::SkRums, d.pos, .4f);
            continue;
        }
        switch (d.art) {
            case SkArt::Teil: {
                const float dreht = skDreht(d);
                if (dreht > 1.65f) d.weg = true;
                if (dreht < -1.65f || d.weg) break;
                if (d.rennt && !d.nah) {  // ein Klonk gut eine Sekunde, bevor sie den Hintersten erreicht
                    float hinten = s.r;
                    for (int i = 0; i < MAX_SPIELER; i++)
                        if (sp[i].aktiv && !s.reiter[size_t(i)].faellt) hinten = std::min(hinten, s.reiter[size_t(i)].o.x);
                    if (ab_.x + hinten < std::max(1.f, s.v.x) * 1.1f) d.nah = true, melde(EA::SkBalken, d.pos);
                }
                const V2 teil = skTeilOrt(d);
                for (int i = 0; i < MAX_SPIELER; i++) {
                    auto& r = s.reiter[size_t(i)];
                    if (!sp[i].aktiv || r.faellt || r.schutz > 0 || s.fertig) continue;
                    const V2 zu = r.o - teil;
                    if (const float flach = std::max(.35f, kosinus(dreht)); laenge({zu.x / flach, zu.z}) > TRITT[int(stufe)]) continue;
                    if (sp[i].z == SZ::Luft && sp[i].y > HOCH[int(stufe)]) {
                        if (!(d.wer >> i & 1)) d.wer |= 1 << i, gutschrift(i, 2);
                        continue;
                    }
                    if (sp[i].vy > 0) continue;  // schon abgesprungen, das gilt
                    for (auto& q : s.dinge) q.traf |= q.art == SkArt::Teil && std::fabs(q.pos.x - d.pos.x) < .1f;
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
            if (sp[i].aktiv) sp[i].y += skHoehe(s.reiter[size_t(i)].o), sp[i].z = SZ::Luft, sp[i].vy = 0, sp[i].luft = 2, sp[i].kante = 0, sp[i].schlag = false, s.reiter[size_t(i)].faellt = 0;
        s.platzt = true;
    }
    if (s.fertig < FERTIG) return true;
    for (auto& p : sp) p.y = p.vy = 0, p.z = p.z == SZ::Luft ? SZ::Frei : p.z;
    s.da = false;
    return false;
}
// Computerfreunde: in der Mitte bleiben, gegen den Zug der Kurve halten, von weit unten hochrennen, über die Teile springen und notfalls noch einmal
bool Welt::skComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = steinkugel;
    if (spiel.art != SA::Kugel) return false;
    e = Eingabe{};
    const auto& r = s.reiter[size_t(i)];
    const auto& p = sp[i];
    if (spiel.t <= 0 || s.fertig || s.alle || r.faellt) return true;
    auto wuerfel = [&](int a, int b) {
        uint32_t h = uint32_t(a) * 73856093u ^ uint32_t(b) * 19349663u ^ uint32_t(i + 1) * 83492791u;
        h = (h ^ h >> 15) * 2654435761u, h ^= h >> 13;
        return float((h >> 7) % 1000) / 1000;
    };
    int welches = 0;
    const float bis = skTeil(i, -.15f, &welches), sicher = TRIFFT[int(stufe)][spielerzahl() > 1];  // jedes Teil ein neuer Versuch
    const bool passt = bis > -.15f && bis != -1.f && wuerfel(welches, 7 + s.patzer * 5) < sicher + (1 - sicher) * koennen;
    if (p.z == SZ::Luft)
        e.hoch = p.vy > 0 || (p.luft < 2 && p.y < .7f && passt && bis < .3f);
    else if (passt && bis > .2f && bis < .4f)
        e.hoch = takt % 2;
    const float tief = skTief(i);
    if (tief < .4f && wuerfel(takt / 20, 3) > .62f + .4f * koennen) return true;
    const V2 dort = skSteht(i), weg = (dort - r.o) * .9f - V2{0, (s.neigt * ZIEHT[int(stufe)] * (1 + ENG[int(stufe)] * skWild(s.pos.x)) + (laenge(r.o) > .01f ? norm(r.o).z : 0.f) * RUTSCH[int(stufe)] * tief) / LAUF};
    const V2 b = laenge(weg) > 1 ? norm(weg) : weg;
    e.weg = {b.z, -b.x / .8f}, e.renn = tief > .4f - .25f * koennen * skWild(s.pos.x);
    return true;
}
}  // namespace sim
