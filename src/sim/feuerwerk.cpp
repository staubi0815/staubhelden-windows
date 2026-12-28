// 6-3 „Feuerwerk“: Der Drache niest Funken, sie rollen den Hang herunter auf sechs Mäusehäuser zu. Die drei Kanonengolems schießen Raketen dorthin,
// wohin die Helden zielen, und eine Leuchtkugel fängt alles, was hineingerät. Gefangene Funken platzen selbst und fangen ihre Nachbarn.
// Prinzip: vor die fallenden Geschosse zielen, wie im Klassiker Missile Command (1980). Orte: x vom linken Rand des Platzes, z von seiner Mitte
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float WEIT[STUFEN] = {3.f, 2.7f, 2.45f, 2.2f}, SCHNELL[STUFEN] = {1.7f, 2.1f, 2.5f, 2.9f};  // Leuchtkugel, Funken
constexpr int LADEN[STUFEN] = {46, 54, 62, 70}, PAUSE = 230, DUNKEL = 170;
constexpr int MENGE[STUFEN][FW_RUNDEN] = {{14, 17, 20}, {19, 24, 28}, {25, 31, 36}, {32, 39, 46}};
constexpr int SALVE[STUFEN] = {270, 225, 195, 170};
bool Welt::fwLaeuft() const { return spiel.art == SA::Feuerwerk && kampf >= 0; }
float fwPlatz(int k) { return 2.4f + 3.9f * float(k); }  // neun Plätze unten: Haus, Golem, Haus, Haus, Golem …
float fwHaus(int k) { return fwPlatz(k / 2 * 3 + (k % 2 ? 2 : 0)); }
float fwGolem(int k) { return fwPlatz(k * 3 + 1); }
int Welt::fwGolemVon(int i) const {  // jeder an dem in seiner Farbe, der vierte teilt sich die Mitte. Wer allein ist, steht in der Mitte
    if (spielerzahl() == 1) return 1;
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[size_t(k)].aktiv;
    return std::array{0, 1, 2, 1}[size_t(nr)];
}
V2 Welt::fwPosten(int i) const {
    int gleich = 0, meiner = 0;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (sp[size_t(k)].aktiv && fwGolemVon(k) == fwGolemVon(i)) meiner = k < i ? gleich + 1 : meiner, gleich++;
    return {fwGolem(fwGolemVon(i)) + (gleich > 1 ? (meiner ? 1.f : -1.f) : 0), FW_HAUS + 2.4f};
}
float Welt::fwWeit() const { return WEIT[int(stufe)] * (spielerzahl() == 1 ? 1.12f : 1.f) * (helfer ? 1.2f : 1.f); }  // so groß wird eine Leuchtkugel
int Welt::fwTopfVoll() const { return 7 + 3 * spielerzahl(); }
int fwDauer(V2 von, V2 nach) { return 14 + int(laenge(nach - von) * 1.5f); }  // so lange fliegt eine Rakete
float FwKnall::weit() const {
    const float auf = std::min(1.f, float(t) / 12), zu = std::clamp(float(FW_KNALL + (gold ? 60 : 0) - t) / 12, 0.f, 1.f);
    return r * auf * (2 - auf) * zu;
}
void Welt::fwWelle() {
    auto& s = feuerwerk;
    const float mal = std::array{1.f, 1.35f, 1.65f, 1.95f}[size_t(spielerzahl() - 1)] * (helfer ? .75f : 1.f) * std::max(.45f, 1 - .22f * float(s.versuch));
    s.kommt = std::max(6, int(float(MENGE[int(stufe)][spiel.runde - 1]) * mal));
    s.riesen = spiel.runde == 3 ? 1 + (spielerzahl() > 2) : 0;
    s.funken.clear(), s.uhr = 0, s.warte = 50, s.steht = s.dunkel = 0, s.vor.fill(0);
    s.ganz = s.kommt + s.riesen;
}
void Welt::fwStarten() {
    feuerwerk = Feuerwerk{}, hopser = Hopser{};
    auto& s = feuerwerk;
    spiel.runde = std::min(haltepunkt, FW_RUNDEN - 1) + 1;
    s.freunde = spiel.runde - 1;
    s.licht.fill(true), s.vorrat.fill(FW_VORRAT);
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[size_t(i)].aktiv) continue;
        s.ziel[size_t(i)] = {fwGolem(fwGolemVon(i)) + (fwPosten(i).x - fwGolem(fwGolemVon(i))) * 2, -1};
        if (sp[size_t(i)].z == SZ::Blase) befreie(i, -1);  // von seinem Platz aus könnte ihn niemand holen
        auftauchen(i, lavaOrt(fwPosten(i)), false);
    }
    fwWelle();
    melde(EA::FwLos, lavaOrt({FW_LANG / 2, 0}), float(spiel.runde));
}
void Welt::fwSalve() {
    auto& s = feuerwerk;
    const int st = int(stufe);
    std::array<int, FW_HAEUSER> wo{};
    int n = 0;
    for (int k = 0; k < FW_HAEUSER; k++)
        if (s.licht[size_t(k)]) wo[size_t(n++)] = k;
    if (!n) return;
    const float tempo = SCHNELL[st] * (1 + .08f * float(spiel.runde - 1)) * (helfer ? .85f : 1.f);
    auto neu = [&](int art, float x, float z, float v) {
        FwFunke f;
        f.art = art, f.leben = art == 2 ? 3 : 1, f.haus = wo[zufall.n() % uint32_t(n)];
        f.o = {std::clamp(x, 1.f, FW_LANG - 1), z}, f.v = norm(V2{fwHaus(f.haus), FW_HAUS} - f.o) * v;
        if (art == 1) f.teilt = zufall.f(-5.5f, -3.f);
        s.funken.push_back(f);
    };
    const float mitte = zufall.f(5, FW_LANG - 5);
    if (s.riesen && s.kommt * 20 < s.ganz * (s.riesen > 1 ? 15 : 8)) {
        s.riesen--, neu(2, mitte, -12.5f, tempo * .6f);
        melde(EA::FwRiese, lavaOrt(s.funken.back().o));
        return;
    }
    const int k = std::min(s.kommt, 2 + spielerzahl() / 2 + int(zufall.n() % uint32_t(2 + st / 2)));
    for (int q = 0; q < k; q++) {
        const bool dick = spiel.runde > 1 && s.kommt >= 3 && zufall.f(0, 1) < (spiel.runde == 2 ? .3f : .22f);
        s.kommt -= dick ? 3 : 1;
        const float x = zufall.f(-4.5f, 4.5f), y = zufall.f(0, 2.6f), v = zufall.f(.88f, 1.1f);
        neu(dick, mitte + x, -12 - y, tempo * v);
        if (s.kommt <= 0) break;
    }
    melde(EA::FwNiest, lavaOrt({mitte, -11}));
}
void Welt::fwKnallt(V2 o, float r, int wer, int kette, bool gold) {
    FwKnall k;
    k.o = o, k.r = r, k.wer = wer, k.nr = ++feuerwerk.nr, k.kette = kette, k.gold = gold;
    feuerwerk.knalle.push_back(k);
    melde(gold ? EA::FwGold : EA::FwKnall, lavaOrt(o), float(wer), El::Kein, {r, float(kette)});
}
// Stick bewegt den Zielkreis, A schießt, X den Goldregen
void Welt::fwHeld(int i, const Eingabe& e, bool neuA, bool neuX) {
    auto& s = feuerwerk;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    p.z = SZ::Frei, p.y = p.vy = 0, p.t = 0, p.laeuft = p.rennt = false, p.ladung = 0, p.schub = p.gleit = {}, p.leben = std::max(p.leben, 1);
    const V2 o = lavaO(i);
    auto& z = s.ziel[n];
    s.tempo[n] = s.tempo[n] + (e.weg * 15.f - s.tempo[n]) * .3f;
    z = z + s.tempo[n] * DT;
    z.x = std::clamp(z.x, .8f, FW_LANG - .8f), z.z = std::clamp(z.z, -11.5f, FW_HAUS - 1.6f);
    p.blick = norm(z - o);
    if (s.fertig || s.steht || s.dunkel || wellenPause > 0) return;
    const V2 von{fwGolem(fwGolemVon(i)), FW_HAUS};
    if (neuX && s.topf >= fwTopfVoll()) {
        s.topf = 0;
        s.raketen.push_back({von, z, 0, fwDauer(von, z) + 14, i, true});
        return void(melde(EA::FwGoldLos, lavaOrt(von), float(i)));
    }
    if (neuX) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_TOPF), 0});
    if (!neuA && !(s.vor[n] && s.vorrat[n] >= 1)) return;
    if (s.vorrat[n] < 1) {
        if (s.vorrat[n] > .6f) s.vor[n] = 1;  // knapp zu früh: Er schießt, sobald sie geladen ist
        else melde(EA::FwLeer, p.pos, float(i));
        return;
    }
    s.vor[n] = 0;
    s.vorrat[n] -= 1;
    s.raketen.push_back({von, z, 0, fwDauer(von, z), i, false});
    s.schoss[size_t(fwGolemVon(i))] = s.lang;
    melde(EA::FwSchuss, lavaOrt(von), float(i), El::Kein, z);
}
bool Welt::fwSpiel() {
    auto& s = feuerwerk;
    const int st = int(stufe);
    s.lang++;
    for (size_t k = 0; k < s.raketen.size();) {
        auto& q = s.raketen[k];
        if (++q.t < q.dauer) {
            k++;
            continue;
        }
        const FwRakete r = q;
        s.raketen.erase(s.raketen.begin() + long(k));
        fwKnallt(r.nach, r.gold ? 6.4f : fwWeit(), r.wer, 0, r.gold);
    }
    for (auto& k : s.knalle) k.t++;
    std::erase_if(s.knalle, [](auto& k) { return k.t > FW_KNALL + (k.gold ? 60 : 0); });
    if (s.fertig) return ++s.fertig < FW_FERTIG;
    for (int i = 0; i < MAX_SPIELER; i++) s.vorrat[size_t(i)] = std::min(float(FW_VORRAT), s.vorrat[size_t(i)] + 1.f / float(LADEN[st]));
    if (s.dunkel) {  // alle Lichter aus: noch einmal von vorn, mit weniger Funken
        if (++s.dunkel < DUNKEL) return true;
        s.versuch += mitgemacht(), s.licht.fill(true);
        fwWelle();
        melde(EA::FwNochmal, lavaOrt({FW_LANG / 2, 0}), float(spiel.runde));
        return true;
    }
    if (s.steht) {
        if (++s.steht < PAUSE) return true;
        spiel.runde++, s.versuch = 0;
        fwWelle();
        melde(EA::FwRunde, lavaOrt({FW_LANG / 2, 0}), float(spiel.runde));
        return true;
    }
    s.uhr++;
    if (--s.warte <= 0 && (s.kommt > 0 || s.riesen)) fwSalve(), s.warte = SALVE[st] - 25 * (spiel.runde - 1);
    if (s.funken.empty()) s.warte = std::min(s.warte, 40);  // nicht auf leeren Hang warten
    std::vector<FwFunke> dazu;
    for (auto& f : s.funken) {
        f.t++, f.o = f.o + f.v * DT;
        if (f.art == 1 && f.o.z > f.teilt) {  // zerfällt in drei
            const float v = laenge(f.v);
            for (int k = -1; k <= 1; k++) {
                FwFunke q;
                q.haus = std::clamp(f.haus + k, 0, FW_HAEUSER - 1), q.o = f.o + V2{.5f * float(k), 0};
                q.v = norm(V2{fwHaus(q.haus) + (q.haus == f.haus && k ? float(k) : 0), FW_HAUS} - q.o) * v;
                dazu.push_back(q);
            }
            f.leben = 0;
            melde(EA::FwTeilt, lavaOrt(f.o));
            continue;
        }
        for (size_t k = 0; k < s.knalle.size(); k++) {
            const FwKnall q = s.knalle[k];
            if ((f.art == 2 && q.traf) || laenge(f.o - q.o) > q.weit() + (f.art == 2 ? .9f : f.art ? .5f : .3f)) continue;
            if (f.art == 2) s.knalle[k].traf = true;  // jede Kugel zählt beim Riesen nur einmal
            f.leben -= f.art == 2 && q.gold ? 2 : 1;
            if (f.leben > 0) {
                melde(EA::FwTrifft, lavaOrt(f.o), float(q.wer), El::Kein, {float(f.leben), 0});
                break;
            }
            const int kette = q.kette + 1;
            s.gefangen++, s.kette = std::max(s.kette, kette);
            if (s.topf < fwTopfVoll() && ++s.topf == fwTopfVoll()) melde(EA::FwTopf, lavaOrt({FW_LANG / 2, FW_HAUS}));
            if (q.wer >= 0) gutschrift(q.wer, 2);
            melde(EA::FwFaengt, lavaOrt(f.o), float(q.wer), El::Kein, {float(kette), float(f.art)});
            fwKnallt(f.o, f.art == 2 ? 4.2f : WEIT[st] * (f.art ? .85f : .62f), q.wer, kette, false);
            break;
        }
        if (f.leben > 0 && f.o.z >= FW_HAUS - .4f) {
            f.leben = 0;
            if (s.licht[size_t(f.haus)]) s.licht[size_t(f.haus)] = false, melde(EA::FwHaus, lavaOrt({fwHaus(f.haus), FW_HAUS}), float(f.haus));
            else melde(EA::FwDaneben, lavaOrt(f.o));
        }
    }
    std::erase_if(s.funken, [](auto& f) { return f.leben <= 0; });
    s.funken.insert(s.funken.end(), dazu.begin(), dazu.end());
    if (std::none_of(s.licht.begin(), s.licht.end(), [](bool b) { return b; })) {
        s.dunkel = 1, s.funken.clear();
        melde(EA::FwDunkel, lavaOrt({FW_LANG / 2, FW_HAUS}));
        return true;
    }
    if (s.kommt > 0 || s.riesen || !s.funken.empty()) return true;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv) gutschrift(i, 6);
    teamPunkte += 2 * anteil(Art::Knochling);
    for (int k = 0, an = 0; k < FW_HAEUSER; k++)  // die Mäuse zünden wieder an: eines, am Ende alle
        if (!s.licht[size_t(k)] && (an++ < 1 || (spiel.runde == FW_RUNDEN && wertung.zugabe <= 0))) s.licht[size_t(k)] = true, melde(EA::FwLicht, lavaOrt({fwHaus(k), FW_HAUS}));
    if (s.freunde < FW_RUNDEN - (spiel.runde == FW_RUNDEN && wertung.zugabe > 0)) {  // jemand hat das Feuerwerk gesehen, der Letzte kommt erst ganz am Schluss
        s.freunde++;
        melde(EA::FwFreund, lavaOrt(fwFreund(s.freunde - 1)), float(s.freunde - 1));
    }
    if (!letzteRunde(FW_RUNDEN)) return haltepunkt = spiel.runde, s.steht = 1, true;
    s.fertig = 1;
    melde(EA::FwFertig, lavaOrt({FW_LANG / 2, 0}));
    return true;
}
V2 fwFreund(int k) { return {std::array{fwPlatz(2) + 1.95f, fwPlatz(5) + 1.95f, fwPlatz(8) - .6f}[size_t(k)], FW_HAUS + 2.7f}; }
void Welt::fwRand(V2& p, float r) const {  // Häuser und Golems stehen auch vorher und nachher da
    for (auto& k : plan.kampf) {
        if (k.spiel != SA::Feuerwerk || !k.f.drin(p, 1) || fwLaeuft()) continue;
        for (int q = 0; q < 9; q++) {
            const V2 m = V2{k.f.a.x + fwPlatz(q), k.f.mitte().z + FW_HAUS}, d = p - m;
            if (const float weit = 1.25f + r; laenge(d) < weit) p = m + (laenge(d) > .01f ? norm(d) : V2{0, -1}) * weit;
        }
    }
}
// Zielt vor den Funken, der am meisten lohnt: bald unten oder viele beieinander
bool Welt::fwComputer(int i, float koennen, Eingabe& e) const {
    if (!fwLaeuft()) return false;
    e = Eingabe{};
    const auto& s = feuerwerk;
    const size_t n = size_t(i);
    if (hopser.fliegt[n] || s.fertig || s.steht || s.dunkel || wellenPause > 0) return true;
    const uint32_t h = (uint32_t(s.uhr / 40) * 2654435761u + uint32_t(i + 3) * 40503u) >> 16;
    const bool mensch = mitMensch();
    if (float(h % 100) > (50 + 55 * koennen) * (mensch ? .6f : 1.f)) return true;  // träumt kurz, neben einem Menschen öfter
    const V2 von{fwGolem(fwGolemVon(i)), FW_HAUS}, z = s.ziel[n];
    auto spaeter = [](const FwFunke& f, int t) { return f.o + f.v * (float(t) * DT); };
    float best = -1e9f;
    V2 wo = z;
    for (auto& f : s.funken) {
        int t = 30;
        V2 q = f.o;
        for (int k = 0; k < 3; k++) q = spaeter(f, t), t = fwDauer(von, q) + 9 + int(laenge(q - z) * 3);
        if (q.z > FW_HAUS - 2 || q.z < -8.5f) continue;  // lässt sie erst etwas herunterkommen
        bool schon = false;
        for (auto& r : s.raketen) schon |= laenge(r.nach - q) < 2.2f && f.art < 2;
        for (auto& r : s.knalle) schon |= laenge(r.o - q) < 1.6f && r.t < 20 && f.art < 2;
        for (int j = 0; j < MAX_SPIELER; j++) schon |= j < i && sp[size_t(j)].aktiv && f.art < 2 && laenge(s.ziel[size_t(j)] - q) < 1.6f;
        if (schon) continue;
        float w = 1.1f * q.z - .22f * laenge(q - z);
        for (auto& g : s.funken) w += 1.6f * float(laenge(spaeter(g, t) - q) < 2.6f);
        if (w > best) best = w, wo = q;
    }
    if (best < -1e8f) return true;
    const float a = float(h % 628) * .01f, daneben = (1 - koennen) * 3.2f;
    wo = wo + V2{sinus(a), kosinus(a)} * daneben;
    const V2 d = wo - z;
    e.weg = laenge(d) > 1.6f ? norm(d) : d * .55f;
    if (s.topf >= fwTopfVoll() && s.funken.size() >= 4 && laenge(d) < 2 && (!mensch || s.uhr % (12 * TAKT) < TAKT)) return e.spezial = !sp[n].vorher.spezial, true;
    if (laenge(d) < .75f && s.vorrat[n] >= 1 && s.uhr % 6 == 0) e.angriff = !sp[n].vorher.angriff;
    return true;
}
}  // namespace sim
