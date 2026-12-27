// Zähneputzen, 8-5: im Maul von König Großmaul. Bauplan in docs/LEVEL-8-5.md
// Eine Regel: Putzt jeden Zahn blank (Y halten). Dann kommen Zuckerschleime und kleistern Zähne wieder zu. Zuletzt sitzt hinten die Tuba:
// Alle ziehen, solange der König „Aaaa" macht. Zwischendurch spült er, dann läuft eine Welle durch
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int PUTZT[STUFEN] = {95, 120, 140, 155}, WELLE_AB = 70, WELLE_LANG[STUFEN] = {150, 128, 110, 96}, ZIEHT[STUFEN] = {330, 420, 500, 580};
constexpr int OFFEN[STUFEN] = {220, 180, 150, 125}, ZU[STUFEN] = {85, 95, 105, 110}, GNADE[STUFEN] = {45, 34, 26, 20}, ZP_FERTIG = 230;
constexpr float ZP_MEHR[STUFEN] = {.8f, 1, 1.3f, 1.6f};
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
}  // namespace

bool Welt::zpLaeuft() const { return spiel.art == SA::Zaehne && kampf >= 0; }
V2 Welt::zpZahn(int k) const { return feldMitte() + V2{(float(k % 5) - 2) * 3.7f - .6f, (k < 5 ? -1.f : 1.f) * (feldHalb().z - .55f)}; }
V2 Welt::zpTuba() const { return feldMitte() + V2{feldHalb().x - 1.8f, 0}; }
float Welt::zpWelle() const {  // hier läuft das Wasser gerade, sonst weit weg
    const auto& s = zaehne;
    if (s.welle <= WELLE_AB) return 1e9f;
    return feldMitte().x + feldHalb().x + 1 - (2 * feldHalb().x + 2) * float(s.welle - WELLE_AB) / float(WELLE_LANG[int(stufe)]);
}
int Welt::zpStaubig() const { return int(std::count_if(zaehne.schmutz.begin(), zaehne.schmutz.end(), [](float f) { return f > 0; })); }
bool Welt::zpGleichZu() const { return zpTubaRunde() && zaehne.offen && zaehne.lang - zaehne.takt < 45; }
bool Welt::zpTubaRunde() const { return zpLaeuft() && spiel.runde > 2; }
void Welt::zpStarten() {
    const int fort = zaehne.gesehen;
    zaehne = Zahnputz{};
    zaehne.gesehen = fort;
    hopser.fliegt.fill(0);
    spiel.runde = std::min(haltepunkt, 2) + 1;
    zpRunde();
}
void Welt::zpRunde() {
    auto& s = zaehne;
    const int n = spielerzahl(), st = int(stufe), r = spiel.runde;
    s.t = s.da = s.soll = 0, s.neu = 60, s.welle = r > 1, s.nass.fill(false), s.zug = 0, s.offen = false, s.takt = 0, s.lang = ZU[st];
    if (!zpTubaRunde()) {
        const int voll = std::min(ZP_ZAEHNE, r == 1 ? 4 + n + st : 3 + n + st / 2);
        std::array<int, ZP_ZAEHNE> f{};
        for (int k = 0; k < ZP_ZAEHNE; k++) f[size_t(k)] = k;
        for (int k = ZP_ZAEHNE - 1; k > 0; k--) std::swap(f[size_t(k)], f[size_t(zufall.n() % uint32_t(k + 1))]);
        for (int k = 0; k < voll; k++) s.schmutz[size_t(f[size_t(k)])] = 1;
        if (r > 1) s.soll = int(std::lround(float(2 + 2 * n) * ZP_MEHR[st]));
    } else
        s.schmutz.fill(0);
    melde(EA::ZpRunde, feldMitte(), float(r), El::Kein, {zpTubaRunde() ? 1.f : 0.f, 0});
}
bool Welt::zpHeld(int i, const Eingabe& e) {  // Y halten: schrubben oder ziehen
    auto& s = zaehne;
    auto& p = sp[size_t(i)];
    s.putzt[size_t(i)] = -1, s.zieht[size_t(i)] = false;
    if (!(e.sprung || e.hilf) || p.z != SZ::Frei || p.y > .3f || s.fertig || blaseBei(i) >= 0) return false;
    V2 zu;
    if (zpTubaRunde()) {
        if (laenge(p.pos - zpTuba()) > ZP_ZIEHT || s.welle) return false;
        s.zieht[size_t(i)] = true;
        zu = zpTuba() + V2{-1.5f - .35f * float(i % 2), (float(i) - 1.5f) * 1.25f};
    } else {
        int b = -1;
        float nah = ZP_GREIFT;
        for (int k = 0; k < ZP_ZAEHNE; k++)
            if (s.schmutz[size_t(k)] > 0 && laenge(p.pos - zpZahn(k)) < nah) nah = laenge(p.pos - zpZahn(k)), b = k;
        if (b < 0) return false;
        s.putzt[size_t(i)] = b;
        const float quer = sinus(float(takt) * .35f + float(i)) * .45f;  // schrubbt hin und her
        zu = zpZahn(b) + V2{quer + (float(i) - 1.5f) * .2f, b < 5 ? 1.05f : -1.05f};
        if (takt % 18 == i * 4) melde(EA::ZpPutzt, zpZahn(b), float(i));
    }
    p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1;
    p.blick = s.putzt[size_t(i)] >= 0 ? V2{0, s.putzt[size_t(i)] < 5 ? -1.f : 1.f} : V2{1, 0};
    p.pos = p.pos + (zu - p.pos) * .2f, p.stemmt = 2;
    return true;
}
void Welt::zpSchleim(int i) {  // will nur eins: auf einen sauberen Zahn hüpfen
    auto& s = zaehne;
    auto& g = ge[size_t(i)];
    if (g.z == GZ::Entsteht || g.z == GZ::Betaeubt || g.eis > 0) return;
    int b = g.jagt >= 0 && g.jagt < ZP_ZAEHNE && s.schmutz[size_t(g.jagt)] <= 0 ? g.jagt : -1;
    float nah = 1e9f;
    for (int k = 0; b < 0 && k < ZP_ZAEHNE; k++) {
        if (s.schmutz[size_t(k)] > 0) continue;
        const float l = laenge(zpZahn(k) - g.pos) + float((k * 7 + i * 3) % 5);
        if (l < nah) nah = l, g.jagt = k;
    }
    b = g.jagt;
    const bool frei = b >= 0 && b < ZP_ZAEHNE && s.schmutz[size_t(b)] <= 0;
    const V2 zu = frei ? zpZahn(b) : feldMitte(), d = zu - g.pos;
    if (laenge(d) > .05f) g.blick = norm(g.blick + norm(d) * .15f);
    if (laenge(d) > .9f) g.pos = g.pos + norm(d) * ((1.9f + .25f * float(int(stufe))) * DT);
    else if (frei) {
        s.schmutz[size_t(b)] = 1, g.lebt = false;
        melde(EA::ZpKlebt, zpZahn(b), float(b));
    }
}
bool Welt::zpSpiel() {
    auto& s = zaehne;
    const V2 m = feldMitte();
    const int st = int(stufe), n = std::max(1, spielerzahl());
    s.t++;
    if (s.fertig) return ++s.fertig < ZP_FERTIG;
    if (s.welle) {  // er spült
        if (++s.welle == WELLE_AB - 40) melde(EA::ZpSpuelt, m + V2{feldHalb().x, 0});
        const float x = zpWelle();
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!da(p) || p.y > .4f || p.z == SZ::Luft || hopser.fliegt[size_t(i)] || s.nass[size_t(i)] || std::fabs(p.pos.x - x) > .45f) continue;
            s.nass[size_t(i)] = true, s.putzt[size_t(i)] = -1;  // jede Welle erwischt ihn nur einmal
            V2 hin = p.pos + V2{-4, 0};
            imFeld(hin, .7f);
            melde(EA::ZpNass, p.pos, float(i));
            hopsen(i, hin, 30);
        }
        if (s.welle >= WELLE_AB + WELLE_LANG[st]) s.welle = 0;
        else if (zpTubaRunde()) return true;
    }
    if (zpTubaRunde()) {
        s.takt++;
        int zieht = 0;
        for (int i = 0; i < MAX_SPIELER; i++) zieht += (s.zieht[size_t(i)] = s.zieht[size_t(i)] && da(sp[size_t(i)]) && !hopser.fliegt[size_t(i)]);
        if (s.offen) {
            const float alt = s.zug;
            s.zug += float(zieht) / float(n) / float(ZIEHT[st]);
            if (zieht && int(alt * 8) != int(s.zug * 8)) melde(EA::ZpZieht, zpTuba(), s.zug);
            if (s.zug >= 1) {
                s.zug = 1, s.fertig = 1;
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (sp[size_t(i)].aktiv) gutschrift(i, 8);
                teamPunkte += 2 * anteil(Art::Knochling);
                return melde(EA::ZpPlopp, zpTuba()), true;
            }
        } else if (zieht && s.takt >= GNADE[st] && (s.takt - GNADE[st]) % 20 == 0) {  // „Mmmh!" Er kneift zu
            for (int i = 0; i < MAX_SPIELER; i++) {
                if (!s.zieht[size_t(i)]) continue;
                V2 hin = zpTuba() + V2{-6, (float(i) - 1.5f) * 1.6f};
                imFeld(hin, .7f);
                hopsen(i, hin, 28), s.zieht[size_t(i)] = false;  // im Flug zieht keiner mehr
                melde(EA::ZpKneift, zpTuba(), float(i));
            }
            s.zug = std::max(0.f, s.zug - .1f);
        }
        if (s.takt < s.lang) return true;
        s.offen = !s.offen, s.takt = 0, s.lang = s.offen ? OFFEN[st] + int(zufall.n() % 50) : ZU[st] + int(zufall.n() % 60);
        return melde(s.offen ? EA::ZpAaa : EA::ZpMmm, zpTuba()), true;
    }
    for (int k = 0; k < ZP_ZAEHNE; k++) {
        auto& f = s.schmutz[size_t(k)];
        if (f <= 0) continue;
        int wer = -1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (s.putzt[size_t(i)] == k && da(sp[size_t(i)]) && !hopser.fliegt[size_t(i)]) f -= 1.f / float(PUTZT[st]), wer = i;
        if (f > 0) continue;
        f = 0;
        if (wer >= 0) gutschrift(wer, 3);
        melde(EA::ZpBlank, zpZahn(k), float(wer), El::Kein, {float(k), 0});
    }
    int lebt = 0;
    for (auto& g : ge) lebt += g.lebt && g.art == Art::Schleim;
    if (s.da < s.soll && !s.welle && lebt < 1 + n + st / 2 && --s.neu <= 0) {
        if (const int k = erzeuge(Art::Schleim, m + V2{feldHalb().x - 1.2f, zufall.f(-2.2f, 2.2f)}); k >= 0) ge[size_t(k)].leben = ge[size_t(k)].maxLeben = 1, ge[size_t(k)].jagt = -1, lebt++;
        s.da++, s.neu = 80 * (6 - st) / 6;
    }
    if (zpStaubig() || lebt || s.da < s.soll || s.welle) return true;
    for (auto& p : sp)
        if (da(p)) p.leben = std::min(p.maxLeben, p.leben + 2);
    if (spiel.runde == 2) letzteRunde(2);  // im Menü kommen auf Schwer noch mehr Runden mit Schleimen, die Tuba bleibt der Schluss
    haltepunkt = spiel.runde++;
    zpRunde();
    return true;
}
bool Welt::zpComputer(int i, float k, Eingabe& e) const {
    const auto& s = zaehne;
    const auto& p = sp[size_t(i)];
    if (!zpLaeuft() || !da(p) || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || hopser.fliegt[size_t(i)]) return true;
    const uint32_t h = (uint32_t(takt / 60 * 31 + i * 977) * 2654435761u) >> 16;
    const bool wach = int(h % 100) < 25 + int(72 * k);
    if (const float vor = p.pos.x - zpWelle(); s.welle > WELLE_AB && vor < -.9f && vor > -2.6f && int((uint32_t(spiel.runde * 131 + i * 977) * 2654435761u >> 16) % 100) < 30 + int(68 * k)) return e.hoch = true, true;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - p.pos;
        if (laenge(d) <= reicht) return true;
        return e.weg = norm(d) * std::min(1.f, .3f + laenge(d) * .7f), false;
    };
    if (zpTubaRunde()) {
        const int spaet = int((1 - k) * 30);
        if (!lauf(zpTuba() + V2{-1.35f - .95f * float(i % 2), (float(i) - 1.5f) * 1.1f}, .5f)) return true;
        e.hilf = s.offen ? s.takt > 8 + spaet / 2 : s.takt < int(h % 40) * spaet / 30;  // wer langsam schaut, zieht einen Moment zu lang
        return true;
    }
    const Gegner* g = nullptr;
    for (auto& q : ge)
        if (q.lebt && q.art == Art::Schleim && q.z != GZ::Entsteht && (!g || laenge(q.pos - p.pos) < laenge(g->pos - p.pos))) g = &q;
    if (g && wach && (i % 2 == 0 || laenge(g->pos - p.pos) < 3 || !zpStaubig())) {
        const bool fern = p.held == Held::Magier || p.held == Held::Schuetze;
        const V2 d = g->pos - p.pos;
        if (laenge(d) > (fern ? 4.5f : 1.3f)) return e.weg = norm(d), true;
        return e.weg = norm(d) * .3f, e.ziel = norm(d), e.angriff = takt % 14 < 5, true;
    }
    int b = -1;
    float nah = 1e9f;
    for (int q = 0; q < ZP_ZAEHNE; q++) {
        if (s.schmutz[size_t(q)] <= 0) continue;
        float l = laenge(zpZahn(q) - p.pos);
        for (int o = 0; o < MAX_SPIELER; o++) l += o != i && s.putzt[size_t(o)] == q ? 5.f : 0.f;
        if (s.putzt[size_t(i)] == q) l -= 6;
        if (l < nah) nah = l, b = q;
    }
    if (b < 0) return lauf(feldMitte() + V2{-1, (float(i) - 1.5f) * 1.5f}, .6f), true;
    if (lauf(zpZahn(b) + V2{spielerzahl() > 2 ? (float(i) - 1.5f) * .5f : 0.f, b < 5 ? 1.1f : -1.1f}, laenge(zpZahn(b) - p.pos) < ZP_GREIFT - .05f ? .6f : .1f)) e.hilf = wach || s.putzt[size_t(i)] >= 0;
    return true;
}
}  // namespace sim
