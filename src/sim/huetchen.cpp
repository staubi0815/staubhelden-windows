// 7-2 Hütchenspiel auf dem Basar: Wüstenfuchs Fips versteckt für jeden Mitspieler eine Dattel und schiebt die Krüge durcheinander.
// Jeder passt nur auf seinen eigenen auf. Bauplan in docs/LEVEL-7-2.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int ZUG[STUFEN] = {62, 48, 38, 30}, ZUEGE[STUFEN] = {3, 4, 5, 6}, LEER[STUFEN] = {1, 2, 3, 4}, WAEHLT[STUFEN] = {16 * TAKT, 13 * TAKT, 11 * TAKT, 9 * TAKT};
constexpr int ZWISCHEN = 9, SICHER = 45, FERTIG = 210;
constexpr float GREIFT = 1.75f, WEG = 2.7f;

bool Welt::huLaeuft() const { return spiel.art == SA::Huetchen && kampf >= 0; }
V2 Welt::huPlatz(int platz) const {  // nebeneinander, in der dritten Runde im Bogen
    const int n = int(huetchen.k.size());
    const float x = (float(platz) - float(n - 1) / 2) * std::min(2.7f, 20.f / float(std::max(1, n)));
    return feldMitte() + V2{x, HU_REIHE - (spiel.runde > 2 ? 1.6f * kosinus(x * .15f) - 1.2f : 0.f)};
}
V2 Welt::huOrt(int k) const {  // mitten im Zug auf einem Bogen, der eine vorn, der andere hinten herum
    const auto& q = huetchen.k[size_t(k)];
    const V2 b = huPlatz(q.platz);
    if (huetchen.phase != HU_MISCHT || q.von == q.platz) return b;
    const float u = std::clamp(float(huetchen.t) / float(huetchen.dauer), 0.f, 1.f), f = u * u * (3 - 2 * u);
    const V2 a = huPlatz(q.von);
    return a + (b - a) * f + V2{0, q.bogen * sinus(3.14159f * f)};
}
int Welt::huWach() const {  // wer sich lange nicht rührt, hält die anderen nicht auf
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) n += huDabei(i);
    return n;
}
bool Welt::huDabei(int i) const { return sp[size_t(i)].aktiv && huetchen.steht[size_t(i)] < 14 * TAKT; }
void Welt::huRunde() {
    auto& s = huetchen;
    const int st = int(stufe);
    s.k.clear(), s.wahl.fill(-1), s.gut.fill(0);
    std::vector<int> wer;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) wer.push_back(i);
    const int n = int(wer.size()) + LEER[st] + (spiel.runde > 2);
    for (int k = 0; k < n; k++) s.k.push_back({k, k, k < int(wer.size()) ? wer[size_t(k)] : -1, 0});
    for (int k = n - 1; k > 0; k--) std::swap(s.k[size_t(k)].dattel, s.k[size_t(zufall.n() % uint32_t(k + 1))].dattel);
    s.phase = HU_ZEIGT, s.t = s.zug = 0, s.los = zufall.n();
    s.zuege = ZUEGE[st] + (spiel.runde - 1) * 2;
    s.dauer = int(float(ZUG[st]) * (1.12f - .08f * float(spiel.runde)) * (1 + .25f * float(std::min(s.versuch, 4))) * (helfer ? 1.2f : 1.f));
}
void Welt::huStarten() {
    huetchen = Huetchen{};
    spiel.runde = std::min(haltepunkt, 2) + 1;
    huRunde();
}
void Welt::huZug() {  // tauschen, zwei Paare zugleich, drei im Kreis. Meistens ist eine volle Dattel dabei
    auto& s = huetchen;
    const int n = int(s.k.size());
    for (auto& q : s.k) q.von = q.platz, q.bogen = 0;
    auto auf = [&](int platz) { return size_t(std::find_if(s.k.begin(), s.k.end(), [&](auto& q) { return q.platz == platz; }) - s.k.begin()); };
    auto tausch = [&](size_t a, size_t b, float bogen) {
        std::swap(s.k[a].platz, s.k[b].platz);
        s.k[a].bogen = bogen, s.k[b].bogen = -bogen;
    };
    std::vector<size_t> voll;
    for (size_t k = 0; k < s.k.size(); k++)
        if (s.k[k].dattel >= 0) voll.push_back(k);
    const size_t a = voll[zufall.n() % voll.size()];
    const int pa = s.k[a].platz, r = spiel.runde;
    const int weit = n > 3 && r > 1 && zufall.n() % 3 == 0 ? 2 : 1;
    int pb = pa + (zufall.n() % 2 ? weit : -weit);
    if (pb < 0 || pb >= n) pb = pa + (pb < 0 ? weit : -weit);
    pb = std::clamp(pb, 0, n - 1);
    if (r > 2 && n > 3 && s.zug % 3 == 2) {  // drei im Kreis
        const int links = std::clamp(pa - 1, 0, n - 3);
        const size_t x = auf(links), y = auf(links + 1), z = auf(links + 2);
        s.k[x].platz = links + 1, s.k[y].platz = links + 2, s.k[z].platz = links;
        s.k[x].bogen = s.k[y].bogen = -.7f, s.k[z].bogen = 1.7f;
    } else {
        const size_t b = auf(pb);
        tausch(a, b, 1.25f);
        if (r > 1 && n > 4 && zufall.n() % 2)  // dazu noch ein zweites Paar
            for (int p = 0; p + 1 < n; p++)
                if (const size_t c = auf(p), d = auf(p + 1); c != a && c != b && d != a && d != b) {
                    if (std::min(pa, pb) < p && p < std::max(pa, pb)) continue;
                    tausch(c, d, -1.25f);
                    break;
                }
    }
    melde(EA::HuTausch, feldMitte() + V2{0, HU_REIHE}, float(s.dauer));
}
// Wahr: Die Taste ist verbraucht
bool Welt::huHeld(int i, bool neu) {
    auto& s = huetchen;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    auto nein = [&](Wink w) { s.vor[n] = 0, melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(w), 0}); };
    if (neu && !s.fertig && (s.phase == HU_ZEIGT || s.phase == HU_MISCHT)) return nein(WK_ZUSCHAUEN), true;
    if (neu) s.vor[n] = 18;
    if (s.phase != HU_WAEHLT || !s.vor[n] || p.z == SZ::Blase) return s.vor[n] = 0, true;
    int b = -1;
    float nah = GREIFT;
    bool vergeben = false, meiner = false;
    for (int k = 0; k < int(s.k.size()); k++)
        if (const float d = laenge(huOrt(k) - p.pos); d < nah) {
            const auto wer = std::find(s.wahl.begin(), s.wahl.end(), k);
            if (wer == s.wahl.end() || wer - s.wahl.begin() == i) nah = d, b = k, meiner = wer != s.wahl.end();
            else vergeben = true;
        }
    if (meiner) return s.vor[n] = 0, melde(EA::HuWaehlt, huOrt(b), float(i), El::Kein, {float(b), 0}), true;  // der nächste ist schon seiner
    if (b < 0) {  // im Laufen gedrückt: Gleich ist er da
        if (--s.vor[n] == 0) nein(vergeben ? WK_VERGEBEN : WK_KRUG);
        return true;
    }
    s.vor[n] = 0;
    s.wahl[size_t(i)] = b, s.sicher = 0;
    melde(EA::HuWaehlt, huOrt(b), float(i), El::Kein, {float(b), 0});
    return true;
}
bool Welt::huSpiel() {
    auto& s = huetchen;
    const V2 m = feldMitte();
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (!p.aktiv) continue;
        if (p.laeuft) s.steht[size_t(i)] = 0;
        else s.steht[size_t(i)] += s.phase == HU_WAEHLT;  // nur beim Wählen zählt das Herumstehen
        // Beim Mischen bleiben alle hinter dem Teppichrand, sonst steht einer im Weg
        if ((s.phase == HU_ZEIGT || s.phase == HU_MISCHT) && p.pos.z < m.z + HU_LINIE) p.pos.z = std::min(m.z + HU_LINIE, p.pos.z + .14f);
        else
            for (int k = 0; k < int(s.k.size()); k++)  // die Krüge sind groß und schwer
                if (const V2 d = p.pos - huOrt(k); p.y < .9f && laenge(d) < .85f) p.pos = p.pos + (laenge(d) > .05f ? norm(d) : V2{0, 1}) * std::min(.12f, .85f - laenge(d));
    }
    if (s.fertig) return ++s.fertig < FERTIG;
    s.t++;
    if (s.phase == HU_ZEIGT) {
        if (s.t == HU_DECKEL) melde(EA::HuDeckel, m + V2{0, HU_REIHE});
        if (s.t >= HU_DECKEL + 34) s.phase = HU_MISCHT, s.t = 0, huZug();
        return true;
    }
    if (s.phase == HU_MISCHT) {
        if (s.t < s.dauer + ZWISCHEN) return true;
        for (auto& q : s.k) q.von = q.platz;
        s.t = 0;
        if (++s.zug < s.zuege) return huZug(), true;
        s.phase = HU_WAEHLT, s.rest = s.voll = WAEHLT[int(stufe)], s.sicher = 0;
        melde(EA::HuWahl, m + V2{0, HU_REIHE});
        return true;
    }
    if (s.phase == HU_WAEHLT) {
        int fehlen = 0;
        for (int i = 0; i < MAX_SPIELER; i++) {
            if (s.wahl[size_t(i)] >= 0 && (!sp[size_t(i)].aktiv || laenge(sp[size_t(i)].pos - huOrt(s.wahl[size_t(i)])) > WEG)) s.wahl[size_t(i)] = -1;  // wieder weggegangen
            fehlen += huDabei(i) && s.wahl[size_t(i)] < 0;
        }
        s.sicher = fehlen || !huWach() ? 0 : s.sicher + 1;
        if (--s.rest > 0 && s.sicher < SICHER) return true;
        s.phase = HU_HOCH, s.t = 0;
        melde(EA::HuHoch, m + V2{0, HU_REIHE});
        return true;
    }
    // Aufdecken: einer nach dem anderen, dann das Ergebnis
    int nr = 0, richtig = 0, wach = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[size_t(i)].aktiv) continue;
        const int k = s.wahl[size_t(i)];
        const bool gut = k >= 0 && s.k[size_t(k)].dattel == i;
        if (s.t == 24 + 20 * nr) {
            s.gut[size_t(i)] = gut ? 1 : -1;
            if (gut) gutschrift(i, 4), teamPunkte++, s.datteln++;
            melde(gut ? EA::HuRichtig : EA::HuFalsch, k >= 0 ? huOrt(k) : sp[size_t(i)].pos, float(i), El::Kein, {k >= 0 ? float(s.k[size_t(k)].dattel) : -2.f, 0});
        }
        nr++, wach += huDabei(i), richtig += gut && huDabei(i);
    }
    if (s.t < 24 + 20 * nr + 50) return true;
    const bool geschafft = (wach && richtig == wach) || s.versuch > (stufe == Stufe::Leicht ? 4 : 7);  // irgendwann ist auch Fips müde
    if (!geschafft) {
        s.versuch += mitgemacht(), huRunde();
        return melde(EA::HuNochmal, m, float(s.versuch), El::Kein, {wach ? 0.f : 1.f, 0}), true;
    }
    if (wach && richtig == wach) melde(EA::HuVoll, m + V2{0, HU_REIHE}, float(richtig));
    s.versuch = 0;
    if (letzteRunde(3)) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) gutschrift(i, 6);
        teamPunkte += 2 * anteil(Art::Knochling);
        s.fertig = 1;
        return melde(EA::HuFertig, m), true;
    }
    haltepunkt = spiel.runde++, huRunde();
    return melde(EA::HuRunde, m, float(spiel.runde)), true;
}
// Sie passen unterschiedlich gut auf. Wer danebenliegt, nimmt einen leeren Krug, nie den eines Freundes
bool Welt::huComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = huetchen;
    const auto& p = sp[size_t(i)];
    if (!huLaeuft() || p.z == SZ::Blase) return false;
    e = Eingabe{};
    const V2 m = feldMitte();
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - p.pos;
        if (laenge(d) > reicht) e.weg = norm(d) * std::min(1.f, .3f + laenge(d));
    };
    if (s.fertig || s.phase == HU_HOCH) return true;
    if (s.phase != HU_WAEHLT || wellenPause > 0) return lauf({m.x + (float(i) - 1.5f) * 2.6f, m.z + HU_LINIE + 1.2f}, .4f), true;
    const int vorbei = WAEHLT[int(stufe)] - s.rest;
    if (vorbei < 25 + i * 14) return true;
    const uint32_t h = (s.los ^ uint32_t(i * 7919 + 13)) * 2654435761u;
    const bool weiss = float((h >> 12) % 100) < 100 * (.55f + .45f * koennen - .1f * float(int(stufe)) + .15f * float(s.versuch));
    int ziel = -1, leer = 0;
    for (int k = 0; k < int(s.k.size()); k++) leer += s.k[size_t(k)].dattel < 0;
    int welcher = int((h >> 4) % uint32_t(std::max(1, leer)));
    for (int k = 0; k < int(s.k.size()); k++) {
        const bool frei = s.wahl[size_t(i)] == k || std::find(s.wahl.begin(), s.wahl.end(), k) == s.wahl.end();
        if (weiss ? s.k[size_t(k)].dattel == i : s.k[size_t(k)].dattel < 0 && welcher-- == 0 && frei) ziel = k;
    }
    if (ziel < 0)  // der steht schon jemand anderem zu: irgendein freier
        for (int k = 0; k < int(s.k.size()); k++)
            if (s.k[size_t(k)].dattel < 0 && std::find(s.wahl.begin(), s.wahl.end(), k) == s.wahl.end()) ziel = k;
    if (ziel < 0) return true;
    const V2 davor = huOrt(ziel) + V2{0, 1.05f};
    lauf(davor, .3f);
    if (s.wahl[size_t(i)] != ziel && laenge(p.pos - davor) < .6f) e.sprung = takt % 14 < 3;
    return true;
}
}  // namespace sim
