// 9-5 „Dorf in Not". Bauplan in docs/LEVEL-9-5.md
// Der Platz ist Opa Granits flacher Kopf, darauf stehen die Häuser von Lichtental. Er wackelt, und alles rutscht. Eine Regel: Lauft dorthin, wo es hochgeht, dann steht er wieder gerade
// Gezählt wird jedes Wackeln, bei dem kein Haus herunterfällt. Fällt eins, fängt er es auf und stellt es zurück
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int SAGT[STUFEN] = {84, 70, 58, 50}, HAELT[STUFEN] = {150, 160, 170, 180}, RUHE = 62, FORT = 130, HILFE = 9;
constexpr int SOLL_WACKLER[3] = {3, 4, 4};
constexpr float RUECKT[STUFEN] = {.12f, .25f, .38f, .42f}, STARK[STUFEN] = {.79f, .86f, .98f, 1.1f}, RUTSCHT = 2.5f, ZAEH = .982f, KLEBT = .13f, GEWICHT = 1.02f, GEGEN[STUFEN] = {.15f, .25f, .35f, .4f};
constexpr int STEMMT[STUFEN] = {10, 45, 55, 60};  // so viele Takte muss ihr Gewicht wirklich dagegenhalten
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
float kante(V2 d) { return std::sqrt(d.x * d.x / (DN_RX * DN_RX) + d.z * d.z / (DN_RZ * DN_RZ)); }  // 1: genau an der Kante
}  // namespace
bool Welt::dnLaeuft() const { return spiel.art == SA::Dorfnot && kampf >= 0 && !gewonnen; }
int Welt::dnSoll() const { return SOLL_WACKLER[size_t(std::clamp(spiel.runde, 1, 3) - 1)] + (stufe >= Stufe::Schwer); }
void Welt::dnStarten() {
    dorfnot = Dorfnot{};
    hopser.fliegt.fill(0);
    auto& s = dorfnot;
    for (int k = 0; k < DN_HAEUSER; k++) {
        const float a = float(k) * 6.2832f / DN_HAEUSER + .3f;
        s.haus[size_t(k)].pos = {sinus(a) * DN_RX * .45f, kosinus(a) * DN_RZ * .45f};
    }
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) auftauchen(i, feldMitte() + V2{(float(nr++) - float(spielerzahl() - 1) / 2) * 1.4f, 0}, false);
    spiel.runde = std::min(haltepunkt, 2) + 1;
    dnRunde();
}
void Welt::dnRunde() {
    auto& s = dorfnot;
    s.geschafft = s.versuche = 0, s.z = DN_RUHE, s.t = 0, s.dauer = 110, s.neigt = {}, s.fiel = false;
    melde(EA::DnRunde, feldMitte(), float(spiel.runde), El::Kein, {float(dnSoll()), 0});
}
bool Welt::dnSpiel() {
    auto& s = dorfnot;
    const V2 o = feldMitte();
    const int st = int(stufe), r = spiel.runde;
    s.takt++;
    if (s.fertig) {
        s.kipp = s.kipp * .94f;
        return ++s.fertig < DN_FERTIG;
    }
    if (++s.t >= s.dauer) {
        s.t = 0;
        if (s.z == DN_RUHE) {
            s.z = DN_SAGT, s.dauer = SAGT[st], s.fiel = false, s.gegen = 0;
            const V2 vorher = s.dort;
            for (int k = 0; k < 6; k++) {  // nie zweimal dieselbe Seite. Ab der zweiten Runde auch nach vorn und hinten
                const int a = int(zufall.n() % (r > 1 ? 4u : 2u));
                s.dort = a == 0 ? V2{1, 0} : a == 1 ? V2{-1, 0} : a == 2 ? V2{0, 1} : V2{0, -1};
                if (laenge(s.dort - vorher) > .1f) break;
            }
            s.niest = r > 2 && s.versuche % 2 == 1;
            melde(EA::DnSagt, o + s.dort * 6.f, s.niest, El::Kein, s.dort);
        } else if (s.z == DN_SAGT) {
            s.z = DN_KIPPT, s.dauer = HAELT[st];
            melde(EA::DnKippt, o + s.dort * 6.f, s.niest, El::Kein, s.dort);
            if (s.niest) {  // Hatschi! Alle Häuser machen einen Satz
                s.kipp = s.kipp + s.dort * .35f;
                for (auto& h : s.haus) h.v = h.v + s.dort * 1.5f, h.hoch = 1;
            }
        } else {
            s.z = DN_RUHE, s.dauer = RUHE, s.versuche++;
            const bool hilft = s.versuche - s.geschafft > HILFE;  // so lange lässt er niemanden zappeln
            const bool stemmt = s.gegen >= STEMMT[st], hielt = stemmt && (!s.fiel || hilft);  // Bleibt alles von selbst stehen, zählt es nicht
            if (hielt) s.geschafft++;
            melde(hielt ? EA::DnHaelt : EA::DnWeiter, o, float(s.geschafft), El::Kein, {stemmt ? 1.f : 0.f, s.fiel ? 1.f : 0.f});
            if (s.geschafft >= dnSoll()) {
                for (auto& p : sp)
                    if (p.aktiv) p.leben = std::min(p.maxLeben, p.leben + 2);
                if (r >= 3 && letzteRunde(3)) {
                    s.fertig = 1;
                    for (int i = 0; i < MAX_SPIELER; i++)
                        if (sp[size_t(i)].aktiv) gutschrift(i, 8);
                    return melde(EA::DnFertig, o), true;
                }
                haltepunkt = std::min(2, spiel.runde), spiel.runde++;
                dnRunde();
            }
        }
    }
    // Die Neigung: So weit lehnt er sich, und die Helden halten mit ihrem Gewicht dagegen. Wer nur herumsteht, wiegt wenig
    const float stark = STARK[st] * (r == 1 ? .85f : r == 2 ? 1.f : 1.06f);
    const V2 lehnt = s.z == DN_KIPPT ? s.dort * stark : s.z == DN_SAGT ? s.dort * (stark * .22f * float(s.t) / float(s.dauer)) : V2{};
    V2 zug{};
    const float munter = float(std::max(1, nbMunter()));
    for (int i = 0; i < MAX_SPIELER; i++)
        if (const auto& p = sp[size_t(i)]; da(p) && !hopser.fliegt[size_t(i)]) zug = zug + V2{(p.pos.x - o.x) / DN_RX, (p.pos.z - o.z) / DN_RZ} * (takt - p.regt < 8 * TAKT ? 1.f : .15f);
    s.neigt = lehnt;
    s.gegen += s.z == DN_KIPPT && nbMunter() && -punkt(zug, s.dort) > GEGEN[st] * munter;
    V2 soll = lehnt + zug * (GEWICHT / munter);
    if (laenge(soll) > 1.2f) soll = norm(soll) * 1.2f;
    s.kipp = s.kipp + (soll - s.kipp) * .05f;
    const float k = laenge(s.kipp);
    for (int a = 0; a < DN_HAEUSER; a++) {
        auto& h = s.haus[size_t(a)];
        h.hoch *= .9f;
        if (h.weg) {  // Opa Granit stellt es zurück
            if (--h.weg == 30) {
                V2 best{};
                float gut = -1;
                for (int q = 0; q < 6; q++) {
                    const V2 hin{zufall.f(-.35f, .35f) * DN_RX, zufall.f(-.35f, .35f) * DN_RZ};
                    float l = 9;
                    for (auto& x : s.haus)
                        if (&x != &h && !x.weg) l = std::min(l, laenge(x.pos - hin));
                    if (l > gut) gut = l, best = hin;
                }
                h.pos = best, h.v = {};
                melde(EA::DnStellt, o + best, float(a));
            }
            continue;
        }
        if (k > KLEBT) h.v = h.v + s.kipp * (RUTSCHT * (k - KLEBT) / k * DT);
        h.v = h.v * (k > KLEBT ? ZAEH : .93f);
        if (s.z == DN_RUHE && k < KLEBT && kante(h.pos) > .3f) h.pos = h.pos * (1 - RUECKT[st] * DT);  // Sitzt er gerade, rückt er sie wieder ein Stück zur Mitte
        h.pos = h.pos + h.v * DT;
        for (int b = 0; b < DN_HAEUSER; b++)
            if (auto& x = s.haus[size_t(b)]; b != a && !x.weg) {
                const V2 d = h.pos - x.pos;
                const float l = laenge(d);
                if (l < 2 * DN_R && l > .01f) h.pos = h.pos + d * ((2 * DN_R - l) * .5f / l), x.pos = x.pos - d * ((2 * DN_R - l) * .5f / l), std::swap(h.v, x.v);
            }
        for (int i = 0; i < MAX_SPIELER; i++) {  // wer davorsteht, bremst es. Wer dagegenläuft, schiebt es
            auto& p = sp[size_t(i)];
            if (!da(p) || p.y > .8f || hopser.fliegt[size_t(i)]) continue;
            const V2 d = h.pos + o - p.pos;
            const float l = laenge(d), eng = DN_R + .4f;
            if (l >= eng || l < .01f) continue;
            const V2 n = d * (1 / l);
            h.pos = h.pos + n * ((eng - l) * .55f), p.pos = p.pos - n * ((eng - l) * .45f);
            if (const float v = punkt(h.v, n); v < 0) h.v = h.v - n * (v * .5f);
            if (takt % 20 == 0) melde(EA::DnSchiebt, p.pos, float(i));
        }
        if (kante(h.pos) > 1) {
            h.weg = FORT, h.nach = norm(h.pos), s.fiel = true, s.gefallen++;
            melde(EA::DnFaellt, o + h.pos, float(a));
        }
    }
    for (int i = 0; i < MAX_SPIELER; i++) {  // die Helden rutschen nur ein wenig, und herunter fällt niemand
        auto& p = sp[size_t(i)];
        if (!p.aktiv || hopser.fliegt[size_t(i)]) continue;
        if (k > KLEBT && p.y < .1f) p.pos = p.pos + s.kipp * (.75f * DT);
        const V2 d = p.pos - o;
        if (const float w = kante(d); w > .97f) p.pos = o + d * (.97f / w);
    }
    return true;
}
bool Welt::dnComputer(int i, float koennen, Eingabe& e) const {
    if (!dnLaeuft()) return false;
    const auto& s = dorfnot;
    const auto& p = sp[size_t(i)];
    e = Eingabe{};
    if (s.fertig || wellenPause > 0 || hopser.fliegt[size_t(i)]) return true;
    const uint32_t h = (uint32_t(s.takt - s.t) * 2654435761u + uint32_t(i) * 40503u) >> 16;
    const int merkt = int(6 + float(h % 40) * (1.4f - koennen));
    const bool los = s.z == DN_KIPPT || (s.z == DN_SAGT && s.t > merkt);
    const float weit = los ? .55f + .4f * koennen : 0, breit = (float(i) - 1.5f) * .38f;
    // Er schaut auch auf die Neigung: Ist es schon gerade, geht er nicht weiter hinaus
    const float gegen = std::clamp(weit - (s.z == DN_KIPPT ? std::max(0.f, -punkt(s.kipp, s.dort)) * 1.5f : 0.f), 0.f, 1.f);
    const V2 q{s.dort.z, s.dort.x}, hin = feldMitte() + V2{(-s.dort.x * gegen + q.x * breit) * DN_RX, (-s.dort.z * gegen + q.z * breit) * DN_RZ}, d = hin - p.pos;
    if (laenge(d) > .35f) e.weg = norm(d), e.renn = koennen > .5f && laenge(d) > 4;
    return true;
}
}  // namespace sim
