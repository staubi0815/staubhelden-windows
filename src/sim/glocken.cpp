// „Glockenspiel": Acht Klangplatten liegen vor der großen Glocke vom Schellenberg, und die ist eingefroren. Ein Ring
// schließt sich über einer Platte: Wer im richtigen Augenblick darauf steht und A drückt, lässt sie klingen. Drei
// Strophen, jede schmilzt eine Schicht Eis. Das Lied ist der Refrain von „Jingle Bells" (James Pierpont, 1857,
// gemeinfrei). Was für so viele Helden zu weit auseinanderliegt, spielen die Wichte selbst
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int ZAEHLT = 4, RUHE = 110, FERTIG = 200;  // Schläge zum Einzählen, Pause zwischen den Strophen
constexpr float LAEUFT = 4.8f;                       // so schnell ist ein gedachter Held
constexpr int SCHLAG[STUFEN] = {36, 32, 30, 27}, VOR[STUFEN] = {118, 98, 82, 68}, FENSTER[STUFEN] = {26, 18, 14, 10},
              LUFT[STUFEN] = {44, 26, 14, 7}, DOPPELT[STUFEN] = {34, 20, 13, 11};
constexpr float QUOTE[STUFEN] = {.4f, .55f, .66f, .85f}, PUFFER[STUFEN] = {.4f, .15f, .12f, .05f};
struct Melodie {
    float schlag;
    int ton;
};
// 0 bis 7 sind c d e f g a h c
static const Melodie ANFANG[] = {{0, 2},    {1, 2},  {2, 2},    {4, 2},  {5, 2},  {6, 2},   {8, 2},
                                 {9, 4},    {10, 0}, {11.5, 1}, {12, 2}, {16, 3}, {17, 3},  {18, 3},
                                 {19.5, 3}, {20, 3}, {21, 2},   {22, 2}, {23, 2}, {23.5, 2}};
static const Melodie HALB[] = {{24, 2}, {25, 1}, {26, 1}, {27, 2}, {28, 1}, {30, 4}},
                     GANZ[] = {{24, 4}, {25, 4}, {26, 3}, {27, 1}, {28, 0}};
// Dreiklang je Takt, daraus kommen die anderen Stimmen
static const int KLANG[3][3] = {{4, 7, 0}, {5, 7, 3}, {4, 6, 1}};  // C, F, G
static int klangIm(int takt, bool ganz) {
    const int k = takt % 8;
    return k == 4 ? 1 : k == 6 || (k == 7 && !ganz) ? 2 : 0;
}
V2 Welt::glockenOrt(int k) const {
    return glocken.mitte + V2{(k % 4 - 1.5f) * GS_WEIT, k < 4 ? GS_WEIT * .5f : -GS_WEIT * .5f};
}
void Welt::glockenStarten() {
    const Glocken alt = glocken;
    glocken = Glocken{};
    auto& l = glocken;
    l.mitte = feldMitte() + V2{0, GS_TIEFER};
    l.eis = 3 - std::min(haltepunkt, 2);
    l.versuch = haltepunkt ? alt.versuch : 0;
    l.pause = 60;
    spiel.runde = 0;
}
// Schreibt die Noten einer Strophe und verteilt sie auf gedachte Helden: Nur was die schaffen, müssen Kinder spielen
void Welt::glockenStrophe() {
    auto& l = glocken;
    const int st = int(stufe), n = std::max(1, spielerzahl()), nr = 3 - l.eis;
    l.schlag = nr == 2 ? SCHLAG[st] * .88f : float(SCHLAG[st]);
    l.vor = VOR[st], l.fenster = FENSTER[st];
    l.note.clear();
    l.t = -int(ZAEHLT * l.schlag) - 1;
    l.lang = nr == 2 ? 64 : 32, l.kette = 0;
    for (int teil = 0; teil < l.lang / 32; teil++) {
        const bool ganz = nr == 1 || teil == 1;
        const float ab = teil * 32.f;
        auto dazu = [&](float s, int ton, bool stimme) {
            Klangnote k;
            k.wann = int(std::lround((ab + s) * l.schlag)), k.ton = int8_t(ton), k.stimme = stimme;
            l.note.push_back(k);
        };
        for (auto& m : ANFANG) dazu(m.schlag, m.ton, false);
        if (ganz)
            for (auto& m : GANZ) dazu(m.schlag, m.ton, false);
        else
            for (auto& m : HALB) dazu(m.schlag, m.ton, false);
        if (nr)  // die Lücke nach „all the way" füllen Glöckchen
            for (int k = 0; k < 3; k++) dazu(13.f + k, k == 1 ? 7 : 4, true);
        const int stimmen = std::min(3, n - 1 + (nr > 0));
        for (int h = 0; h < 16; h++)
            for (int v = 0; v < stimmen; v++) {
                const float s = h * 2.f;
                const int* klang = KLANG[klangIm(h / 2, ganz)];
                const int ton = klang[(v + h) % 3];
                bool frei = true;
                for (auto& k : l.note) frei &= k.ton != ton || std::abs(k.wann - (ab + s) * l.schlag) > l.schlag * 1.4f;
                if (frei) dazu(s, ton, true);
            }
    }
    std::stable_sort(l.note.begin(), l.note.end(), [](const Klangnote& a, const Klangnote& b) {
        return a.wann != b.wann ? a.wann < b.wann : a.stimme < b.stimme;
    });
    struct Gedacht {
        int ton = -1, frei = -100000, viel = 0;
    } g[MAX_SPIELER];
    std::vector<Klangnote> bleibt;
    l.soll = 0;
    for (auto k : l.note) {
        int best = -1;
        float wert = 1e9f;
        int wenig = 1 << 20;
        for (int i = 0; i < n; i++) wenig = std::min(wenig, g[i].viel);
        for (int i = 0; i < n; i++) {
            const float weit = g[i].ton < 0 ? 0.f : laenge(glockenOrt(g[i].ton) - glockenOrt(k.ton));
            const int braucht = weit < .1f ? DOPPELT[st] : int(weit / LAEUFT * TAKT) + LUFT[st];
            if (k.wann - g[i].frei < braucht) continue;
            if (const float w = weit + .5f * float(g[i].viel - wenig); w < wert) wert = w, best = i;
        }
        if (best < 0 && k.stimme) continue;  // zweite Stimme nur, wenn jemand Zeit hat
        k.wer = int8_t(best);
        if (best >= 0) g[best] = {k.ton, k.wann, g[best].viel + 1}, l.soll++;
        bleibt.push_back(k);
    }
    l.note.swap(bleibt);
    l.getroffen = 0;
}
// A auf einer Platte: Die Note, die gerade dran ist, klingt. Sonst macht es nur leise Klonk
void Welt::glockenSchlag(int i) {
    auto& l = glocken;
    auto& p = sp[i];
    l.schlug[i] = 14;
    int auf = -1;
    for (int k = 0; k < GS_TOENE; k++)
        if (laenge(p.pos - glockenOrt(k)) < GS_R + .15f) auf = k;
    Klangnote* wen = nullptr;
    for (auto& k : l.note)
        if (auf == k.ton && k.wer >= 0 && !k.z && std::abs(l.t - k.wann) <= l.fenster &&
            (!wen || std::abs(l.t - k.wann) < std::abs(l.t - wen->wann)))
            wen = &k;
    if (!wen) {  // sagen, woran es lag: 1 zu früh, 2 zu spät, 0 die falsche Platte, -1 gar keine
        int woran = auf < 0 ? -1 : 0;
        for (auto& k : l.note)
            if (auf == k.ton && k.wer >= 0) {
                if (!k.z && k.wann > l.t && k.wann - l.t <= l.vor) woran = 1;
                if (k.z == 3 && l.t - k.wann < l.fenster + 25 && !woran) woran = 2;
            }
        return melde(EA::GsKlonk, p.pos, float(auf), El::Kein, {float(i), float(woran)});
    }
    glockenTon(*wen, i, std::abs(l.t - wen->wann) <= (hart() ? 4 : 7));
}
void Welt::glockenTon(Klangnote& k, int wer, bool genau) {
    auto& l = glocken;
    k.z = wer < 0 ? 4 : genau ? 2 : 1;
    l.klingt[size_t(k.ton)] = 18;
    if (wer >= 0) l.getroffen++, l.kette++, gutschrift(wer, genau ? 3 : 2);
    melde(EA::GsTon, glockenOrt(k.ton), float(k.ton), El::Kein, {float(k.z), float(l.kette)});
}
bool Welt::glockenSpiel() {
    auto& l = glocken;
    auto& s = spiel;
    for (int& k : l.schlug) k = std::max(0, k - 1);
    for (int& k : l.klingt) k = std::max(0, k - 1);
    if (l.fertig) return ++l.fertig < FERTIG;
    if (l.pause > 0) {
        if (--l.pause) return true;
        s.runde = 4 - l.eis, s.t = 0;
        glockenStrophe();
        melde(EA::SpielRunde, feldMitte(), float(s.runde));
    }
    l.t++;
    // Der Takt läuft immer mit: So hört man auch ohne Hinsehen, wann es weitergeht
    const int vorher = int(std::floor((l.t - 1) / l.schlag)), jetzt = int(std::floor(l.t / l.schlag));
    if (jetzt != vorher && jetzt < l.lang)
        melde(EA::GsTakt, feldMitte(), float(jetzt + ZAEHLT), El::Kein, {float(s.runde), 0});
    for (auto& k : l.note) {
        if (k.z) continue;
        if (k.wer < 0) {
            if (l.t >= k.wann) glockenTon(k, -1, false);
            continue;
        }
        // Auf Leicht genügt es, rechtzeitig darauf zu stehen
        if (stufe == Stufe::Leicht && l.t == k.wann + 6)
            for (int i = 0; i < MAX_SPIELER && !k.z; i++)
                if (sp[i].aktiv && sp[i].z != SZ::Blase && laenge(sp[i].pos - glockenOrt(k.ton)) < GS_R)
                    glockenTon(k, i, false);
        if (!k.z && l.t > k.wann + l.fenster) k.z = 3, l.kette = 0, melde(EA::GsVerpasst, glockenOrt(k.ton), k.ton);
    }
    if (l.t < l.lang * l.schlag + l.fenster + 20) return true;
    const float gut = l.soll ? float(l.getroffen) / l.soll : 1;
    if (gut < glockenQuote()) {
        l.versuch += mitgemacht(), l.pause = RUHE, l.gelang = 0;
        melde(EA::GsNochmal, feldMitte(), gut);
        return true;
    }
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) gutschrift(i, 10);
    l.versuch = 0;
    if (l.eis == 1 && !letzteRunde(3)) {  // aus dem Menü auf den höheren Stufen: noch eine lange Strophe
        melde(EA::GsSchmilzt, grosseGlocke(), 1, El::Kein, {gut, 1});
        l.pause = RUHE, l.gelang = 1;
        return true;
    }
    l.gelang = 2;
    melde(EA::GsSchmilzt, grosseGlocke(), float(--l.eis), El::Kein, {gut, 0});
    if (l.eis == 0) {
        l.fertig = 1;
        return true;
    }
    haltepunkt = 3 - l.eis;
    l.pause = RUHE;
    return true;
}
float Welt::glockenQuote() const {
    return std::max(.1f, QUOTE[int(stufe)] - PUFFER[int(stufe)] * glocken.versuch - (helfer ? .1f : 0));
}
// Jeder spielt die Noten, die für ihn gedacht sind. Steht dort schon ein Mensch, bleibt er weg
bool Welt::glockenComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& l = glocken;
    if (spiel.art != SA::Glocken || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (l.fertig || l.pause > 0) return true;
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    for (size_t k = 0; k < l.note.size(); k++) {
        const auto& q = l.note[k];
        if (q.z || q.wer != nr) continue;
        const uint32_t h = (uint32_t(k) * 2654435761u ^ uint32_t(i + 1) * 40503u) * 2246822519u;
        const float a = float(h >> 8 & 1023) / 1023, b = float(h >> 18 & 1023) / 1023;
        if (a > .55f + .45f * koennen) continue;  // übersehen
        const V2 d = glockenOrt(q.ton) - p.pos;
        if (laenge(d) > .5f) e.weg = norm(d) * std::min(1.f, laenge(d));
        const int daneben = int((b - .5f) * 2 * (5 + 26 * (1 - koennen)));
        e.angriff = laenge(d) < GS_R && l.t >= q.wann + daneben && l.t < q.wann + daneben + 3 && !p.vorher.angriff;
        return true;
    }
    return true;
}
}  // namespace sim
