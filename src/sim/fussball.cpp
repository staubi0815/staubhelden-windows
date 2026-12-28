// „Fußball": Die Knochlinge haben einen Ball gefunden und lassen niemanden vorbei. Drei Tore, dann ist der Weg frei.
// Laufen führt den Ball, A schießt, aufgeladen wird es ein Feuerschuss, der den Hüter mitnimmt. Wer einen Knochling
// haut, lässt ihn purzeln. Weh tut hier nichts. Zu viele Gegentore: noch einmal von vorn, und sie werden etwas müder
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int ANSTOSS = 70, JUBEL = 130, FERTIG = 210;
constexpr float LAUF[STUFEN] = {2.6f, 3.6f, 4.f, 4.7f}, HUETER[STUFEN] = {1.7f, 2.9f, 3.4f, 4.4f},
                SCHUSS[STUFEN] = {7.5f, 9.f, 10.5f, 12.5f}, ZIELT[STUFEN] = {.5f, .72f, .84f, .93f};
constexpr int HOLT[STUFEN] = {36, 27, 20, 13}, GRENZE[STUFEN] = {99, 4, 4, 2};
V2 Welt::fussTor(bool ihres) const {
    return feldMitte() + V2{(feldHalb().x - FB_LINIE) * (ihres ? 1.f : -1.f), 0};
}
float Welt::fussMuede() const { return std::max(.45f, 1 - .1f * fuss.versuch - (helfer ? .1f : 0)); }
void Welt::fussStarten() {
    fuss = Fussball{};
    fuss.n = std::min(FB_MAX, 2 + spielerzahl() + (stufe == Stufe::Schwer ? 1 : hart() ? 2 : 0));
    fussAnstoss();
}
void Welt::fussAnstoss() {
    auto& f = fuss;
    f.ort = feldMitte(), f.v = {}, f.y = 5, f.vy = 0, f.pause = ANSTOSS, f.wer = -1, f.feuer = f.ruhe = f.jubel = 0;
    for (int i = 0; i < f.n; i++) {
        auto& k = f.k[size_t(i)];
        const bool neu = k.pos.x == 0 && k.pos.z == 0;
        k.huete = i == 0;
        k.platz = i == 0 ? fussTor(true) + V2{-1.1f, 0}
                         : feldMitte() + V2{3.2f + (i % 3) * 2.3f, ((i * 2) % 5 - 2.f) * 2.1f};
        if (neu) k.pos = k.platz;
        k.purzel = k.holt = 0;
    }
    spiel.runde = f.tore + 1, spiel.t = 0;
    melde(EA::FussAnstoss, f.ort, float(f.tore), El::Kein, {float(f.gegen), 0});
}
void Welt::fussTritt(V2 r, float kraft, float hoch, int wer, bool feuer) {
    auto& f = fuss;
    f.v = norm(r) * kraft, f.vy = hoch, f.wer = wer, f.ruhe = kraft > 8 ? 14 : 8, f.feuer = feuer ? 70 : 0;
    melde(EA::FussTritt, f.ort, float(wer), El::Kein, {kraft, feuer ? 1.f : 0.f});
}
void Welt::fussPurzelt(int i, V2 r, int dauer) {
    auto& k = fuss.k[size_t(i)];
    if (k.purzel != 0) return;  // unter null: gerade erst wieder aufgestanden
    k.purzel = k.huete ? dauer * 2 / 3 : dauer, k.holt = 0, k.v = norm(r) * 4.5f;
    melde(EA::FussPurzelt, k.pos, float(i));
}
// Am Ball schießt A beim Loslassen: kurz gedrückt ein Schuss, gehalten ein Feuerschuss, der geht dann von selbst los
void Welt::fussHeld(int i, Eingabe& e, bool& neuA, bool& losA) {
    auto& f = fuss;
    const auto& p = sp[size_t(i)];
    const uint8_t bit = uint8_t(1 << i);
    if (p.z != SZ::Frei) return void(f.holt &= uint8_t(~bit));
    if (neuA && f.pause <= 0 && f.y < 2.1f && laenge(f.ort - p.pos) < 2.2f) f.holt |= bit, neuA = false;
    if (!(f.holt & bit)) return;
    const bool voll = p.ladung >= ladezeit(i);
    if (e.angriff && !voll) {  // solange bleibt der Ball am Fuß
        const V2 hin = p.pos + p.blick * .9f - f.ort;
        if (f.pause <= 0 && f.y < 1.1f && laenge(hin) < 2.6f) f.v = hin * 6, f.wer = i;
        return;
    }
    f.holt &= uint8_t(~bit);
    if (voll) losA = true, e.angriff = false;
    else neuA = true, losA = false;
}
void Welt::fussHelden() {
    auto& f = fuss;
    const int st = int(stufe);
    const V2 tor = fussTor(true);
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || p.z == SZ::Blase) continue;
        const bool haut = (p.z == SZ::Angriff || p.z == SZ::Spezial || p.z == SZ::Stoss) && p.t < 16;
        for (int k = 0; k < f.n; k++) {  // niemand läuft durch den anderen. Ein Schlag oder Ansturm lässt sie purzeln
            auto& g = f.k[size_t(k)];
            const V2 d = g.pos - p.pos;
            const float l = std::max(.01f, laenge(d));
            if ((haut && l < 2.1f && punkt(d * (1 / l), p.blick) > .4f) || (p.z == SZ::Spezial && l < 3.2f) || kegelt(p, l) ||
                (p.z == SZ::Rolle && p.held == Held::Ritter && l < 1.1f)) {
                if (g.purzel == 0) gutschrift(i, 1);
                fussPurzelt(k, d, 75);
            }
            if (l < .85f && g.purzel <= 0 && p.y < .8f && p.z != SZ::Rolle)
                p.pos = p.pos - d * ((.85f - l) * .5f / l), g.pos = g.pos + d * ((.85f - l) * .5f / l);
        }
        const V2 d = f.ort - p.pos;
        const float l = laenge(d);
        const V2 r = l > 1e-3f ? norm(d) : p.blick;
        const bool kopf = p.y > .3f && f.y > .7f && f.y < p.y + 2.2f && l < 1.2f,
                   schuss = (haut && l < 2.2f && f.y < 2.1f) || kopf || (kegelt(p, l) && f.y < 1.1f),
                   fuehrt = l < .9f && f.y < 1.1f && (p.laeuft || p.z == SZ::Rolle);
        if ((!schuss && !fuehrt) || f.pause > 0 || (f.ruhe > 0 && (f.wer == i || !schuss))) continue;
        if (!schuss) {
            fussTritt(r + p.blick * 1.1f, p.ladung > 8 ? 4.4f : p.rennt || p.z == SZ::Rolle ? 8.f : 6.2f, 0, i, false);
            continue;
        }
        const bool voll = p.voll || p.z == SZ::Spezial || p.kraft != Kr::Keine;
        V2 ziel = norm(r * .5f + p.blick);
        // Wer grob aufs Tor schaut, trifft auch hin, und zwar neben den Hüter
        const V2 ecke = tor + V2{1, (f.k[0].pos.z > tor.z ? -1.f : 1.f) * FB_TOR * .55f} - f.ort;
        if (punkt(ziel, norm(ecke)) > ZIELT[st] - .1f * f.versuch)
            ziel = stufe <= Stufe::Mittel ? norm(ecke) : norm(ziel + norm(ecke) * 1.5f);
        fussTritt(ziel, voll ? 17.f : 12.f, voll ? 2.2f : 2.8f, i, voll);
        gutschrift(i, 1);
    }
    for (auto& s : gs) {  // Pfeile und Zauber: schubsen den Ball, werfen Knochlinge um
        if (!s.lebt || s.art == GA::Feind) continue;
        if (f.pause == 0 && f.ruhe == 0 && f.y < 1.7f && laenge(s.pos - f.ort) < .75f)
            fussTritt(s.v, s.voll ? 14.f : 9.5f, 2.2f, s.besitzer, s.voll), s.lebt = false;
        for (int k = 0; k < f.n && s.lebt; k++)
            if (f.k[size_t(k)].purzel == 0 && laenge(s.pos - f.k[size_t(k)].pos) < .7f)
                fussPurzelt(k, s.v, 60), s.lebt = false;
    }
    for (size_t n = 0, viele = ereignisse.size(); n < viele; n++)
        if (const Ereignis q = ereignisse[n]; q.art == EA::Sprungschlag) {
            for (int k = 0; k < f.n; k++)
                if (laenge(f.k[size_t(k)].pos - q.pos) < q.wert + .4f) fussPurzelt(k, f.k[size_t(k)].pos - q.pos, 75);
            if (f.pause == 0 && laenge(f.ort - q.pos) < q.wert + .4f) fussTritt(f.ort - q.pos + V2{.3f, 0}, 7, 6, -1, false);
        }
}
void Welt::fussKicker() {
    auto& f = fuss;
    const int st = int(stufe);
    const float zaeh = fussMuede();
    const V2 unser = fussTor(false), ihr = fussTor(true);
    int jagd = -1, zweiter = -1;
    float nah = 1e9f, naechst = 1e9f;
    for (int i = 1; i < f.n; i++) {
        if (f.k[size_t(i)].purzel > 0) continue;
        const float l = laenge(f.k[size_t(i)].pos - f.ort) - (f.letzter == i ? .8f : 0);
        if (l < nah)
            naechst = nah, zweiter = jagd, nah = l, jagd = i;
        else if (l < naechst)
            naechst = l, zweiter = i;
    }
    f.letzter = jagd;
    for (int i = 0; i < f.n; i++) {
        auto& k = f.k[size_t(i)];
        if (k.purzel) {
            k.purzel += k.purzel > 0 ? -1 : 1;
            if (k.purzel > 0) {
                k.v = k.v * .92f, k.pos = k.pos + k.v * DT;
                if (k.purzel == 1) k.purzel = -50;  // jetzt hat er kurz Ruhe
                imFeld(k.pos, .6f);
                continue;
            }
        }
        V2 ziel = k.platz;
        float tempo = LAUF[st] * zaeh;
        if (f.pause == 0 && k.huete) {  // Hüter: bleibt vor dem Tor und geht mit dem Ball mit
            tempo = HUETER[st] * zaeh;
            const float t = std::clamp((ihr.x - f.ort.x) / std::max(4.f, f.v.x), 0.f, .8f);
            ziel = {ihr.x - 1.1f, std::clamp(f.ort.z + (f.v.x > 5 ? f.v.z * t : 0), ihr.z - FB_TOR + .4f, ihr.z + FB_TOR - .4f)};
        } else if (f.pause == 0 && (i == jagd || (i == zweiter && stufe >= Stufe::Schwer)))
            ziel = f.ort + f.v * .15f + V2{i == jagd ? .5f : 1.6f, 0};
        else if (f.pause == 0) {  // die anderen stellen sich zwischen Ball und Tor
            const float quer = (i % 2 ? 1.f : -1.f) * (1.6f + i * .5f);
            ziel = {std::min(ihr.x - 2.5f, f.ort.x + 3.f + (i % 3) * 2.2f), feldMitte().z + quer * .7f + (f.ort.z - feldMitte().z) * .45f};
        }
        if (k.holt > 0) {  // Ausholen: Wer ihm jetzt den Ball wegschnappt, lässt ihn ausrutschen
            k.v = k.v * .8f;
            k.blick = norm(f.ort - k.pos);
            if (--k.holt == 0) {
                if (laenge(f.ort - k.pos) < 1.45f && f.y < 1.2f && f.pause == 0) {
                    const float weit = laenge(unser - f.ort);
                    fussTritt(unser + V2{0, zufall.f(-1, 1) * FB_TOR * (weit > 9 ? 1.7f : 1.05f)} - f.ort, SCHUSS[st] * zaeh, 2.f, 10 + i, false);
                } else
                    fussPurzelt(i, k.blick, 55);
            }
        } else if (!k.huete && i == jagd && f.pause == 0 && f.ruhe == 0 && laenge(f.ort - k.pos) < 1.05f && f.y < 1) {
            k.holt = HOLT[st];
            melde(EA::FussHolt, k.pos, float(i));
        }
        const V2 d = ziel - k.pos;
        const float l = laenge(d);
        if (k.holt == 0) k.v = k.v * .82f + (l > .15f ? norm(d) * (std::min(1.f, l) * tempo * .18f) : V2{});
        k.pos = k.pos + k.v * DT;
        if (laenge(k.v) > .6f) k.blick = norm(k.blick * .8f + norm(k.v) * .2f);
        if (k.huete || laenge(k.v) <= .6f) k.blick = norm(k.blick * .9f + norm(f.ort - k.pos) * .1f);
        for (int q = 0; q < i; q++) {
            const V2 a = k.pos - f.k[size_t(q)].pos;
            const float w_ = laenge(a);
            if (w_ < .95f && w_ > .01f) k.pos = k.pos + a * ((.95f - w_) * .5f / w_);
        }
        imFeld(k.pos, .6f);
        if (f.pause > 0 || k.purzel > 0) continue;
        const V2 b = f.ort - k.pos;
        const float weg = laenge(b), schnell = laenge(f.v);
        const float arm = k.huete ? .95f : .6f;
        if (weg >= arm || f.y > 1.7f || f.wer >= 10 || schnell < 4.5f || punkt(f.v, b) > 0) continue;
        if (f.feuer > 0) {  // den hält niemand
            fussPurzelt(i, f.v, 90), f.v = f.v * .9f;
            continue;
        }
        if (k.huete) {
            fussTritt({-1, zufall.f(-.9f, .9f)}, 8.5f, 4, 10 + i, false);
            melde(EA::FussGehalten, k.pos, float(i));
        } else {
            const V2 n = norm(b);
            f.v = (f.v - n * (2 * punkt(f.v, n))) * .5f;
            f.ruhe = 6;
        }
    }
}
bool Welt::fussBall() {  // true: Tor
    auto& f = fuss;
    if (f.ruhe > 0) f.ruhe--;
    if (f.feuer > 0) f.feuer--;
    f.ort = f.ort + f.v * DT;
    f.y += f.vy * DT, f.vy -= 15 * DT;
    if (f.y <= 0) {
        f.y = 0;
        if (f.vy < -1.6f) melde(EA::BallTippt, f.ort, -f.vy);
        f.vy = f.vy < -1.6f ? f.vy * -.55f : 0;
        f.v = f.v * (f.feuer > 0 ? .995f : .978f);
    }
    const V2 m = feldMitte(), h = feldHalb();
    const float linie = h.x - FB_LINIE, quer = std::fabs(f.ort.z - m.z);
    if (std::fabs(f.ort.x - m.x) > linie) {
        if (quer < FB_TOR && f.y < 2.4f) return true;
        const float s = f.ort.x > m.x ? 1.f : -1.f;
        f.ort.x = m.x + s * linie, f.v.x = -s * std::fabs(f.v.x) * .75f;
        melde(EA::BallTippt, f.ort, 3);
    }
    if (quer > h.z - FB_R) {
        const float s = f.ort.z > m.z ? 1.f : -1.f;
        f.ort.z = m.z + s * (h.z - FB_R), f.v.z = -s * std::fabs(f.v.z) * .8f;
    }
    // Liegt er lange still in einer Ecke, rollt er von selbst wieder zur Mitte
    f.still = laenge(f.v) < .4f ? f.still + 1 : 0;
    if (f.still > 5 * TAKT) f.still = 0, fussTritt(m - f.ort, 5, 4, -1, false);
    // Drängeln sich am Rand mehrere um ihn, zappelt er nur noch. Dann gibt es Einwurf: im hohen Bogen zurück zur Mitte
    f.klemmt = laenge(f.ort - f.fleck) < 2.2f ? f.klemmt + 1 : 0;
    if (!f.klemmt) f.fleck = f.ort;
    if (f.klemmt > 8 * TAKT) f.klemmt = 0, fussTritt(m - f.ort, 7, 8, -1, false), f.ruhe = 40;
    return false;
}
bool Welt::fussSpiel() {
    auto& f = fuss;
    if (f.fertig) {
        for (int i = 0; i < f.n; i++) f.k[size_t(i)].v = {};
        f.v = f.v * .9f, f.y = std::max(0.f, f.y - 4 * DT), f.ort = f.ort + f.v * DT;
        return ++f.fertig < FERTIG;
    }
    if (f.jubel) {
        f.v = f.v * .9f, f.y = std::max(0.f, f.y - 4 * DT), f.ort = f.ort + f.v * DT;
        f.jubel += f.jubel > 0 ? -1 : 1;
        if (f.jubel == 0) fussAnstoss();
        return true;
    }
    if (f.pause > 0) {  // der Ball fällt vom Himmel, sobald er springt, geht es los
        f.pause--;
        f.y = std::max(0.f, f.y - 5.f / ANSTOSS);
        if (f.pause == 0) f.vy = 3.5f, melde(EA::BallTippt, f.ort, 5);
    }
    fussHelden();
    fussKicker();
    if (f.pause > 0 || !fussBall()) return true;
    const bool uns = f.ort.x > feldMitte().x;
    if (uns) {
        f.tore++;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, i == f.wer ? 14 : 8);
        teamPunkte += anteil(Art::Knochling) * (3 + spielerzahl());
    } else
        f.gegen++;
    melde(EA::FussTor, f.ort, uns ? 1.f : 0.f, El::Kein, {float(f.tore), float(f.gegen)});
    f.jubel = uns ? JUBEL : -JUBEL;
    if (f.tore >= FB_SOLL && !frist()) {
        f.fertig = 1, f.jubel = 0;
        for (int i = 0; i < f.n; i++) f.k[size_t(i)].purzel = 0;
        return true;
    }
    if (f.gegen >= GRENZE[int(stufe)] && !frist()) {
        f.versuch += mitgemacht(), f.tore = f.gegen = 0;
        melde(EA::FussNochmal, feldMitte(), float(f.versuch));
    }
    return true;
}
// Wer am nächsten ist, holt den Ball und schießt. Menschen gehen vor, die anderen stehen für den Abpraller bereit
bool Welt::fussComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& f = fuss;
    if (spiel.art != SA::Fussball || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (f.fertig || f.jubel) return true;
    auto geh = [&](V2 z, float genau) {
        const V2 d = z - p.pos;
        if (laenge(d) > genau) e.weg = norm(d) * std::min(1.f, laenge(d) + .3f);
    };
    int erster = -1, nr = 0;
    float best = 1e9f;
    for (int k = 0; k < MAX_SPIELER; k++) {
        if (!sp[k].aktiv || sp[k].z == SZ::Blase) continue;
        nr += k < i;
        const float l = laenge(sp[k].pos - f.ort) - (sp[k].computer ? 0.f : 3.f);
        if (l < best) best = l, erster = k;
    }
    const V2 tor = fussTor(true), zum = norm(tor - f.ort);
    if (f.pause > 0) {
        geh(feldMitte() + V2{-2.f - nr, (nr - 1.f) * 2.2f}, .4f);
        return true;
    }
    if (erster == i) {
        const V2 d = f.ort - p.pos;
        const bool dahinter = punkt(norm(d), zum) > .55f;
        const uint32_t w_ = uint32_t(takt / 40) * 2654435761u ^ uint32_t(i + 1) * 40503u;
        if (laenge(d) > 1.3f || !dahinter) {
            V2 z = f.ort + f.v * .2f - zum * .9f;
            if (!dahinter && laenge(d) < 2) {  // außen herum
                const V2 q{-zum.z, zum.x};
                z = f.ort - zum * 1.2f + q * (punkt(p.pos - f.ort, q) >= 0 ? 1.5f : -1.5f);
            }
            geh(z, .1f), e.renn = laenge(d) > 5;
            return true;
        }
        e.weg = norm(d);
        const bool nah = laenge(tor - f.ort) < 11 + 4 * koennen;
        if (float(w_ >> 16 & 255) / 255 < .35f + .6f * koennen && (nah || (w_ >> 8 & 3) == 0)) e.angriff = !p.vorher.angriff;
        return true;
    }
    for (int k = 1; k < f.n; k++)  // holt einer zum Schuss aus, wird er gestört
        if (f.k[size_t(k)].holt > 0 && laenge(f.k[size_t(k)].pos - p.pos) < 5) {
            geh(f.k[size_t(k)].pos, 1.f);
            e.angriff = laenge(f.k[size_t(k)].pos - p.pos) < 1.8f && !p.vorher.angriff && takt % 30 < 30 * koennen;
            return true;
        }
    int hinten = -1;  // der letzte Computerfreund bleibt hinten, die anderen laufen links und rechts mit
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != erster && sp[k].aktiv && sp[k].computer && sp[k].z != SZ::Blase) hinten = k;
    if (hinten == i && spielerzahl() > 2)
        geh(fussTor(false) + V2{3.5f, std::clamp(f.ort.z - feldMitte().z, -2.f, 2.f)}, .5f);
    else
        geh(f.ort + V2{f.ort.x < feldMitte().x ? 5.f : 1.5f, i % 2 ? 3.2f : -3.2f}, .6f);
    return true;
}
}  // namespace sim
