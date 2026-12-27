// S-5 „Nachts im Heckengarten": ein Labyrinth aus Hecken, darin leuchten Noten. Alle einsammeln, dann ist das Lied wieder ganz.
// Staubgeister gehen um, jeder läuft anders: Einer rennt einfach hinterher, einer schneidet den Weg ab, einer trödelt, einer ist frech
// und doch ein Hasenfuß. Wen sie erwischen, der sitzt in einer Blase, bis ein Freund sie öffnet (Y). Ein Schlag macht Geister kurz
// schwindlig, ein Sprung geht über sie hinweg. Die goldene Glocke dreht die Jagd um. Weh tut hier nichts
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
static const char* const KARTE[3][GA_Z] = {  // # Hecke, . Weg, G Geisterlaube, B Glocke. Reihe 6 ist immer frei, dort fangen die Helden an
    {"...............", ".##.##.#.##.##.", ".B...........B.", ".#.##.GGG.##.#.", ".#....GGG....#.", ".#.##.###.##.#.", "...............", ".##.##.#.##.##.", "..............."},
    {"...............", ".#.###.#.###.#.", ".#.....B.....#.", ".#.#.#GGG#.#.#.", "...#..GGG..#...", ".#.##.###.##.#.", "...............", ".#.##.#.#.##.#.", "......#B#......"},
    {"B......#......B", ".##.##...##.##.", "...............", ".#.#..GGG..#.#.", ".#.##.GGG.##.#.", "......###......", "...............", ".#.#.##.##.#.#.", "..............."}};
constexpr float GEIST[STUFEN] = {2.1f, 3.1f, 3.9f, 4.5f}, NAH = 1.05f, SAMMELT = .95f;
constexpr int JAGD[STUFEN] = {5 * TAKT, 7 * TAKT, 9 * TAKT, 13 * TAKT}, LUFT[STUFEN] = {5 * TAKT, 4 * TAKT, 3 * TAKT, 2 * TAKT};  // so lange jagen sie, so lange bummeln sie
constexpr int ANGST[STUFEN] = {10 * TAKT, 8 * TAKT, 7 * TAKT, 6 * TAKT}, WIRR[STUFEN] = {100, 80, 60, 48}, FEST[STUFEN] = {140, 180, 230, 280};
constexpr int DARF[STUFEN] = {0, 5, 4, 3}, FERTIG = 190, PAUSE = 130, GLOCKE = 22 * TAKT;  // DARF: So oft darf man allein erwischt werden, 0: egal
static const int ECKE[4] = {14, 0, 8 * GA_X, 8 * GA_X + 14};
static const int DX[4] = {0, -1, 0, 1}, DZ[4] = {-1, 0, 1, 0};
char Welt::gaFeld(int x, int z) const {
    if (x < 0 || z < 0 || x >= GA_X || z >= GA_Z) return '#';
    return KARTE[std::clamp(garten.karte, 0, 2)][z][x];
}
V2 Welt::gaOrt(int k) const { return feldMitte() + V2{float(k % GA_X - GA_X / 2), float(k / GA_X - GA_Z / 2)} * GA_MASS; }
int Welt::gaZelle(V2 p) const {
    const V2 o = (p - feldMitte()) * (1 / GA_MASS);
    return std::clamp(int(std::lround(o.z)) + GA_Z / 2, 0, GA_Z - 1) * GA_X + std::clamp(int(std::lround(o.x)) + GA_X / 2, 0, GA_X - 1);
}
bool Welt::gaLaeuft() const { return spiel.art == SA::Garten && kampf >= 0 && !gewonnen; }
int Welt::gaDarf() const { return spielerzahl() == 1 ? DARF[int(stufe)] : 0; }
// Hält p außerhalb der Hecken. Wer mitten in einer landet (Zaubersprung), rutscht in den nächsten Gang
void Welt::gaRand(V2& p, float r) const {
    if (plan.kampf.empty() || plan.kampf[0].spiel != SA::Garten || kampfZahl > 0) return;  // am Ende versinken die Hecken
    const V2 m = plan.kampf[0].f.mitte();
    const float H = GA_MASS / 2;
    auto zu = [&](int x, int z) { const char c = gaFeld(x, z); return c == '#' || c == 'G'; };
    auto ort = [&](int x, int z) { return m + V2{float(x - GA_X / 2), float(z - GA_Z / 2)} * GA_MASS; };
    p = {std::clamp(p.x, m.x - GA_X * H + r, m.x + GA_X * H - r), std::clamp(p.z, m.z - GA_Z * H + r, m.z + GA_Z * H - r)};
    const int cx = std::clamp(int(std::lround((p.x - m.x) / GA_MASS)) + GA_X / 2, 0, GA_X - 1), cz = std::clamp(int(std::lround((p.z - m.z) / GA_MASS)) + GA_Z / 2, 0, GA_Z - 1);
    if (zu(cx, cz)) {
        float nah = 1e9f;
        V2 hin = p;
        for (int z = 0; z < GA_Z; z++)
            for (int x = 0; x < GA_X; x++) {
                if (zu(x, z)) continue;
                const V2 o = ort(x, z), q{std::clamp(p.x, o.x - H + r, o.x + H - r), std::clamp(p.z, o.z - H + r, o.z + H - r)};
                if (const float d = laenge(q - p); d < nah) nah = d, hin = q;
            }
        p = hin;
        return;
    }
    for (int dz = -1; dz <= 1; dz++)
        for (int dx = -1; dx <= 1; dx++) {
            if (!zu(cx + dx, cz + dz)) continue;
            const V2 o = ort(cx + dx, cz + dz), q{std::clamp(p.x, o.x - H, o.x + H), std::clamp(p.z, o.z - H, o.z + H)}, d = p - q;
            if (const float l = laenge(d); l < r) p = l > 1e-4f ? q + d * (r / l) : q + norm(p - o) * r;
        }
}
// Schritte von überall bis hin, -1: kommt man nicht. gefahr: Geister in der Nähe machen einen Weg teuer
void Welt::gaWeite(int hin, std::array<int, GA_ZELLEN>& weit, bool geist) const {
    weit.fill(-1);
    std::array<int, GA_ZELLEN> reihe;
    int a = 0, b = 0;
    weit[size_t(hin)] = 0, reihe[size_t(b++)] = hin;
    while (a < b) {
        const int k = reihe[size_t(a++)];
        for (int r = 0; r < 4; r++) {
            const int x = k % GA_X + DX[r], z = k / GA_X + DZ[r];
            const char c = gaFeld(x, z);
            if (c == '#' || (c == 'G' && !geist)) continue;
            if (int& w_ = weit[size_t(z * GA_X + x)]; w_ < 0) w_ = weit[size_t(k)] + 1, reihe[size_t(b++)] = z * GA_X + x;
        }
    }
}
bool Welt::gaSieht(V2 a, V2 b) const {  // keine Hecke dazwischen
    const int n = int(laenge(b - a) / .3f) + 1;
    for (int k = 0; k <= n; k++) {
        const int c = gaZelle(a + (b - a) * (float(k) / float(n)));
        if (gaFeld(c % GA_X, c / GA_X) == '#') return false;
    }
    return true;
}
void Welt::gaStarten() {
    const int runde = std::min(haltepunkt, 2) + 1;
    const bool weiter = garten.da && garten.karte == runde - 1 && !hart();  // nach einem Neustart bleiben die gesammelten Noten gesammelt
    if (!weiter) garten = Garten{};
    garten.da = true, garten.pause = garten.fertig = 0;
    spiel.runde = runde;
    gaRunde(weiter);
}
void Welt::gaNoten() {
    auto& s = garten;
    s.rest = 0;
    for (int k = 0; k < GA_ZELLEN; k++) s.note[size_t(k)] = gaFeld(k % GA_X, k / GA_X) == '.' && (k % GA_X + k / GA_X) % 2 == 0, s.rest += s.note[size_t(k)];
}
void Welt::gaRunde(bool weiter) {
    auto& s = garten;
    const int st = int(stufe), n = spielerzahl(), r = spiel.runde;
    s.karte = r - 1;
    if (!weiter || !s.rest) {
        s.strophe = 0, s.strophen = n > 2 ? 2 : 1;
        gaNoten(), s.soll = s.rest * s.strophen;
    }
    s.uhr = s.angst = s.erwischt = 0, s.ruhe = 3 * TAKT;
    s.glocke.fill(0);
    s.geist.clear();
    const int viele = std::clamp(r + (n > 1) + (st > 1) - (st == 0) - (n == 1 && st == 1 && r == 3), 1, 4);
    for (int k = 0; k < viele; k++) {
        GaGeist g;
        g.art = k, g.von = g.nach = 3 * GA_X + 6 + k % 3, g.o = gaOrt(g.von) - feldMitte(), g.t = -60 - k * 100;
        s.geist.push_back(g);
    }
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) {
            if (sp[i].z == SZ::Blase) befreie(i, -1);
            sp[i].pos = feldMitte() + V2{-3.f + float(i) * 2.f, 4}, sp[i].schub = sp[i].gleit = {}, sp[i].schutz = 90;
        }
}
void Welt::gaHeim(GaGeist& g, int wer) {  // Puff! Der Staub ist weg, ein weißes Tüchlein flattert heim
    g.z = 3, g.t = 0;
    if (wer >= 0) gutschrift(wer, 5);
    teamPunkte += 3;
    melde(EA::GaPuff, feldMitte() + g.o, float(wer), El::Kein, {float(g.art), 0});
}
void Welt::gaWirr(GaGeist& g, int wer) {
    if (g.z != 1) return;
    if (garten.angst > 0) return gaHeim(g, wer);
    if (g.fest > 0) return;
    g.z = 2, g.t = 0;
    gutschrift(wer, 2);
    melde(EA::GaWirr, feldMitte() + g.o, float(wer), El::Kein, {float(g.art), 0});
}
bool Welt::gaErwischt(int i) {  // wahr: Alles beginnt von vorn
    auto& s = garten;
    auto& p = sp[i];
    s.ruhe = std::max(s.ruhe, 4 * TAKT);  // danach lassen sie einen Moment locker
    melde(EA::GaErwischt, p.pos, float(i));
    if (spielerzahl() == 1) {  // allein hilft einem keiner heraus: zurück zum Anfang
        s.erwischt++;
        p.pos = feldMitte() + V2{0, 4}, p.schub = p.gleit = {}, p.schutz = 150, p.z = SZ::Frei, p.t = 0;
        if (!gaDarf() || s.erwischt < gaDarf()) return false;
        neuerVersuch();
        return true;
    }
    if (schummel.heil) return false;
    schummel.blasen++;
    p.leben = 0, p.z = SZ::Blase, p.t = p.ladung = 0, p.rettung = 0;
    p.anvisiert = p.rettet = p.oeffnet = -1;
    melde(EA::Blase, p.pos, float(i));
    return false;
}
// Wohin will er? Jeder Geist hat seinen eigenen Kopf
int Welt::gaZiel(const GaGeist& g) {
    const auto& s = garten;
    const V2 m = feldMitte(), o = m + g.o;
    const int takt_ = JAGD[int(stufe)] + LUFT[int(stufe)];
    int wer = -1;
    float nah = 1e9f;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && sp[i].z != SZ::Blase)
            if (const float d = laenge(sp[i].pos - o); d < nah) nah = d, wer = i;
    if (wer < 0 || s.ruhe > 0 || s.uhr % takt_ >= JAGD[int(stufe)]) return ECKE[g.art];
    const V2 p = sp[wer].pos;
    if (g.art == 1) return gaZelle(p + sp[wer].blick * (4 * GA_MASS));
    if (g.art == 2) return int(zufall.n() % GA_ZELLEN);
    if (g.art == 3 && nah < 4 * GA_MASS) return ECKE[3];
    return gaZelle(p);
}
void Welt::gaGeist(GaGeist& g) {
    auto& s = garten;
    const V2 m = feldMitte();
    const int st = int(stufe);
    g.t++, g.fest = std::max(0, g.fest - 1);
    if (!g.z) {  // wartet in der Laube
        if (g.t > 0) g.z = 1, g.t = 0, melde(EA::GaKommt, m + g.o, float(g.art));
        return;
    }
    if (g.z == 2) {
        if (g.t > WIRR[st]) g.z = 1, g.t = 0, g.fest = FEST[st];
        return;
    }
    const float ruhiger = (1 - .07f * float(std::min(pech, 4))) * (helfer ? .85f : 1.f);
    if (g.z == 3) {  // fliegt über die Hecken heim
        const int heim = 3 * GA_X + 6 + g.art % 3;
        const V2 d = gaOrt(heim) - m - g.o;
        if (const float l = laenge(d); l > .15f)
            g.o = g.o + d * std::min(1.f, 8.f * DT / l);
        else
            g.von = g.nach = heim, g.z = 0, g.t = -4 * TAKT;
        return;
    }
    float weg = GEIST[st] * ruhiger * (g.art == 2 ? .8f : 1.f) * (s.angst > 0 ? .55f : 1.f) * (spiel.runde == 3 ? 1.08f : 1.f) * DT;
    for (int mal = 0; mal < 3 && weg > 1e-5f; mal++) {
        const V2 d = gaOrt(g.nach) - m - g.o;
        const float l = laenge(d);
        if (l > weg) {
            g.o = g.o + d * (weg / l);
            break;
        }
        g.o = gaOrt(g.nach) - m, weg -= l;
        std::array<int, GA_ZELLEN> weit;
        V2 wen = m;
        float naechster = 1e9f;
        for (auto& p : sp)
            if (p.aktiv && p.z != SZ::Blase && laenge(p.pos - m - g.o) < naechster) naechster = laenge(p.pos - m - g.o), wen = p.pos;
        const bool raus = gaFeld(g.nach % GA_X, g.nach / GA_X) == 'G';
        int ziel = raus ? 2 * GA_X + 7 : s.angst > 0 ? -1 : gaZiel(g);
        if (ziel >= 0) {  // kein Weg? Dann zum nächsten freien Feld daneben
            if (gaFeld(ziel % GA_X, ziel / GA_X) != '.' && gaFeld(ziel % GA_X, ziel / GA_X) != 'B') {
                V2 q = gaOrt(ziel);
                gaRand(q, .3f), ziel = gaZelle(q);
            }
            gaWeite(ziel, weit, true);
        }
        int best = -1;
        float wert = 1e9f;
        for (int r = 0; r < 4; r++) {
            const int x = g.nach % GA_X + DX[r], z = g.nach / GA_X + DZ[r], k = z * GA_X + x;
            const char c = gaFeld(x, z);
            if (c == '#' || (c == 'G' && !raus)) continue;
            float q;
            if (ziel >= 0)
                q = weit[size_t(k)] < 0 ? 900.f : float(weit[size_t(k)]) + (naechster < 3 ? .1f * laenge(gaOrt(k) - wen) : 0.f);  // ist er schon da, dann genau zu ihm hin
            else {  // bloß weg von allen Helden
                q = 0;
                for (auto& p : sp)
                    if (p.aktiv && p.z != SZ::Blase) q = std::max(q, 60 - laenge(p.pos - gaOrt(k)));
            }
            if (k == g.von) q += ziel >= 0 ? 500.f : 4.f;  // umkehren nur, wenn es nicht anders geht
            if (q < wert) wert = q, best = k;
        }
        if (best < 0) break;
        g.von = g.nach, g.nach = best;
        g.blick = norm(gaOrt(best) - gaOrt(g.von));
    }
}
bool Welt::gaSpiel() {
    auto& s = garten;
    const V2 m = feldMitte();
    const int st = int(stufe);
    if (s.fertig) return ++s.fertig < FERTIG;
    if (s.pause > 0) {
        if (const float war = float(s.geist.size()); --s.pause == 0) gaRunde(false), melde(EA::GaRunde, m, float(spiel.runde), El::Kein, {float(s.geist.size()) - war, 0});
        return true;
    }
    s.uhr++, s.ruhe = std::max(0, s.ruhe - 1);
    if (s.angst > 0 && --s.angst == 0) melde(EA::GaMutig, m);
    // Noten und Glocken: hinlaufen genügt
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv || sp[i].z == SZ::Blase) continue;
        const int c = gaZelle(sp[i].pos);
        if (s.note[size_t(c)] && laenge(sp[i].pos - gaOrt(c)) < SAMMELT) {
            s.note[size_t(c)] = 0, s.rest--, s.hat++;
            gutschrift(i, 1);
            if (s.hat % 4 == 0) teamPunkte++;
            melde(EA::GaNote, gaOrt(c), float(i), El::Kein, {float(s.hat - 1), float(s.rest)});
        }
        if (gaFeld(c % GA_X, c / GA_X) == 'B' && !s.glocke[size_t(c)] && laenge(sp[i].pos - gaOrt(c)) < 1.1f) {
            s.glocke[size_t(c)] = GLOCKE, s.angst = ANGST[st];
            for (auto& g : s.geist)
                if (g.z == 1 || g.z == 2) g.z = 1, std::swap(g.von, g.nach);  // Schreck: kehrt!
            gutschrift(i, 4);
            melde(EA::GaGlocke, gaOrt(c), float(i));
        }
    }
    for (int k = 0; k < GA_ZELLEN; k++)
        if (int& g = s.glocke[size_t(k)]; g > 0 && s.angst <= 0 && --g == 0) melde(EA::GaGlockeNeu, gaOrt(k));
    // Schläge, Pfeile und Zauber machen Geister schwindlig. Durch Hecken geht nichts
    for (auto& g : s.geist) {
        if (g.z != 1) continue;
        const V2 o = m + g.o;
        for (int i = 0; i < MAX_SPIELER && g.z == 1; i++) {
            const auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase) continue;
            const V2 d = o - p.pos;
            const float l = laenge(d);
            const bool schlag = (p.z == SZ::Angriff || p.z == SZ::Spezial || p.z == SZ::Stoss) && p.t < 16 && l < 2.5f && (p.z == SZ::Spezial || l < 1.2f || punkt(norm(d), p.blick) > .4f);
            const bool schild = p.z == SZ::Schild && l < 1.4f && punkt(norm(d), p.blick) > 0;
            if ((schlag || schild || kegelt(p, l)) && gaSieht(p.pos, o)) gaWirr(g, i);
        }
        for (auto& z : zo)
            if (z.lebt && z.art != ZA::Heilwolke && z.art != ZA::Nebel && g.z == 1 && laenge(z.pos - o) < z.r && gaSieht(z.pos, o)) gaWirr(g, z.besitzer);
        for (auto& q : gs)
            if (q.lebt && q.art != GA::Feind && g.z == 1 && laenge(q.pos - o) < .8f) gaWirr(g, q.besitzer), q.lebt = false;
    }
    for (auto& q : gs)
        if (const int c = gaZelle(q.pos); q.lebt && gaFeld(c % GA_X, c / GA_X) == '#') q.lebt = false;
    for (auto& g : s.geist) gaGeist(g);
    for (auto& g : s.geist)
        for (int i = 0; i < MAX_SPIELER && g.z == 1; i++) {
            auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase || laenge(p.pos - m - g.o) > NAH || (!s.angst && g.fest > FEST[st] - 24)) continue;  // gerade aufgewacht: ein Augenblick zum Weglaufen
            if (s.angst > 0)
                gaHeim(g, i);
            else if (p.y > .15f)
                p.schutz = std::max(p.schutz, 24);  // drüber weg, auch die Landung zählt noch. So gelingt es auch aus dem Stand
            else if (p.schutz <= 0 && p.z != SZ::Rolle && p.z != SZ::Schild && s.rest > 0) {
                if (gaErwischt(i)) return true;
            }
        }
    if (s.rest > 0) return true;
    if (++s.strophe < s.strophen) {  // mit dreien und vieren kommt noch eine Strophe
        gaNoten();
        melde(EA::GaStrophe, m);
        return true;
    }
    s.angst = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && sp[i].z == SZ::Blase) befreie(i, -1);
    if (letzteRunde(3)) {
        s.fertig = 1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, 10);
        melde(EA::GaFertig, m);
        return true;
    }
    haltepunkt = spiel.runde++, s.pause = PAUSE;
    melde(EA::GaGeschafft, m);
    return true;
}
// Befreien geht vor, dann die nächste Note, die nicht schon ein Freund holt. Um Geister wird ein Bogen gemacht
bool Welt::gaComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& s = garten;
    if (!gaLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause) return true;
    const V2 m = feldMitte();
    const int hier = gaZelle(p.pos);
    const float sicht = 3.2f + 3 * koennen;
    auto boese = [&](const GaGeist& g) { return g.z == 1 && s.angst < 30; };
    if (p.rettet >= 0) return e.sprung = true, true;
    if (const int f = rettbar(i); f >= 0) {
        bool ruhig = true;
        for (auto& g : s.geist) ruhig &= !boese(g) || laenge(m + g.o - p.pos) > 3.2f;
        if (ruhig) return e.sprung = p.rettet >= 0 || takt % 8 < 4, true;
    }
    for (auto& g : s.geist)  // direkt vor der Nase: draufhauen
        if (g.z == 1 && laenge(m + g.o - p.pos) < 2.3f && g.fest < 5 && gaSieht(p.pos, m + g.o)) {
            e.weg = norm(m + g.o - p.pos) * (s.angst > 0 ? 1.f : .25f);
            const uint32_t h = uint32_t(takt / 40 * 7919 + i * 104729) * 2654435761u;
            e.angriff = takt % 14 < 5 && float(h >> 8 & 1023) / 1023 < .3f + .65f * koennen;
            return true;
        }
    // Wege kosten mehr, wo Geister sind
    std::array<float, GA_ZELLEN> teuer{}, weit;
    for (auto& g : s.geist)
        if (boese(g)) {
            std::array<int, GA_ZELLEN> d;
            gaWeite(g.nach, d, true);
            for (int k = 0; k < GA_ZELLEN; k++)
                if (d[size_t(k)] >= 0 && float(d[size_t(k)]) < sicht) teuer[size_t(k)] += 5 * (sicht - float(d[size_t(k)]));
        }
    std::array<int, GA_ZELLEN> davor;
    weit.fill(1e9f), davor.fill(-1), weit[size_t(hier)] = 0;
    for (bool neu = true; neu;) {
        neu = false;
        for (int k = 0; k < GA_ZELLEN; k++) {
            if (weit[size_t(k)] > 1e8f) continue;
            for (int r = 0; r < 4; r++) {
                const int x = k % GA_X + DX[r], z = k / GA_X + DZ[r], q = z * GA_X + x;
                const char c = gaFeld(x, z);
                if (c == '#' || c == 'G') continue;
                if (const float w_ = weit[size_t(k)] + 1 + teuer[size_t(q)]; w_ < weit[size_t(q)] - 1e-4f) weit[size_t(q)] = w_, davor[size_t(q)] = k, neu = true;
            }
        }
    }
    int ziel = -1;
    float best = 1e9f;
    auto pruef = [&](int k, float wert) {
        if (wert < best) best = wert, ziel = k;
    };
    for (int k = 0; k < GA_ZELLEN; k++) {
        const bool glocke = gaFeld(k % GA_X, k / GA_X) == 'B' && !s.glocke[size_t(k)] && !s.angst;
        if (weit[size_t(k)] > 1e8f || (!s.note[size_t(k)] && !glocke)) continue;
        float w_ = weit[size_t(k)] + (glocke ? teuer[size_t(hier)] > 4 ? -4.f : 9.f : 0.f);
        for (int f = 0; f < MAX_SPIELER; f++)  // die holt schon ein Freund
            if (f != i && sp[f].aktiv && sp[f].z != SZ::Blase && laenge(sp[f].pos - gaOrt(k)) + .1f * float(f) < laenge(p.pos - gaOrt(k)) + .1f * float(i)) w_ += 7;
        pruef(k, w_);
    }
    for (int f = 0; f < MAX_SPIELER; f++) {  // einer geht befreien, der nächste
        if (f == i || !sp[f].aktiv || sp[f].z != SZ::Blase) continue;
        bool naeher = false;
        for (int q = 0; q < MAX_SPIELER; q++) naeher |= q != i && sp[q].aktiv && sp[q].computer && sp[q].z != SZ::Blase && laenge(sp[q].pos - sp[f].pos) + .1f * float(q) < laenge(p.pos - sp[f].pos) + .1f * float(i);
        if (!naeher) pruef(gaZelle(sp[f].pos), weit[size_t(gaZelle(sp[f].pos))] * .5f - 6);
    }
    if (ziel < 0) return true;
    int k = ziel;
    while (davor[size_t(k)] >= 0 && davor[size_t(k)] != hier) k = davor[size_t(k)];
    const V2 d = gaOrt(k) - p.pos;
    if (laenge(d) > .15f) e.weg = norm(d);
    return true;
}
}  // namespace sim
