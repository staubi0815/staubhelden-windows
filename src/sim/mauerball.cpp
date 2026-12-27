// S-4 „Mauerball": Hinten im Burghof steht eine Mauer aus Staubsteinen vor einer Schatztruhe. Die Helden schlagen eine Kugel dagegen,
// bis die Mauer weg ist. Schon im Weg stehen lässt sie abprallen, mit A geschlagen fliegt sie schneller und bricht durch zwei Steine.
// In manchen Steinen steckt eine zweite Kugel. Fällt eine hinten hinunter, kommt nach kurzer Pause die nächste
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float TEMPO[STUFEN] = {6.6f, 8.2f, 9.6f, 11.f}, HILFT[STUFEN] = {.6f, .42f, .26f, .1f};  // Zielhilfe in rad
constexpr int VORRAT[STUFEN] = {99, 5, 4, 3}, FERTIG = 180, PAUSE = 120, NEU = 60;
constexpr float NAH = 1.02f, REICHT = 2.15f;
// # Staubstein, H harter, O mit Kugel. Jede Runde eine andere Mauer
constexpr const char* BILD[3][5] = {
    {"...........", "...........", ".#########.", "..##.O.##..", "...#####..."},
    {"...........", "##..###..##", "##..#O#..##", "HH..###..HH", "..........."},
    {"...##.##...", "..#######..", "..###O###..", "...H###H...", ".....#....."},
};
bool Welt::mbLaeuft() const { return spiel.art == SA::Mauer && kampf >= 0 && !gewonnen; }
int Welt::mbSteine() const {
    return int(std::count_if(mauerball.stein.begin(), mauerball.stein.end(), [](auto& s) { return s.leben > 0; }));
}
void Welt::mbRand(V2& p, float r) const {
    if (plan.kampf.empty() || plan.kampf[0].spiel != SA::Mauer) return;
    const V2 m = plan.kampf[0].f.mitte();
    p.x = std::clamp(p.x, m.x - MB_BREIT + r, m.x + MB_BREIT - r), p.z = std::clamp(p.z, m.z + MB_LINIE + r, m.z + MB_UNTEN - .5f);
}
void Welt::mbStarten() {
    mauerball = Mauerball{};
    spiel.runde = haltepunkt + 1;
    mbRunde();
}
void Welt::mbRunde() {
    auto& s = mauerball;
    const int n = spielerzahl();
    s.stein.clear();
    for (auto& k : s.kugel) k = MbKugel{};
    for (int r = 0; r < 5; r++)
        for (int k = 0; k < 11; k++) {
            const char c = BILD[spiel.runde - 1][r][k];
            if (c == '.') continue;
            MbStein q;
            q.o = {(float(k) - 5) * MB_SX * 2, -6.6f + float(r) * MB_SZ * 2};
            q.art = c == 'H' ? 1 : c == 'O' ? 2 : n > 2 && r == 2 && k % 3 == 0 ? 1 : 0;
            q.leben = q.art == 1 ? 2 : 1;
            s.stein.push_back(q);
        }
    s.alle = int(s.stein.size()), s.uhr = 0;
    s.vorrat = VORRAT[int(stufe)] + std::min(s.versuch, 4) * 2 + (helfer ? 2 : 0), s.neu = 30;
}
// Eine neue Kugel rollt langsam von der Mauer herunter auf einen Helden zu, reihum
void Welt::mbNeu() {
    auto& s = mauerball;
    for (int k = 1; k <= MAX_SPIELER; k++)
        if (const int w = (s.wen + k + MAX_SPIELER) % MAX_SPIELER; sp[w].aktiv) {
            s.wen = w;
            break;
        }
    for (auto& k : s.kugel) {
        if (k.lebt) continue;
        k = MbKugel{};
        k.lebt = true, k.o = {zufall.f(-4, 4), -1.4f};
        const V2 ziel = sp[std::max(0, s.wen)].pos - feldMitte();
        k.v = norm(ziel - k.o) * (TEMPO[int(stufe)] * .5f);
        melde(EA::MbNeu, feldMitte() + k.o, float(s.wen));
        return;
    }
}
void Welt::mbStein(MbStein& q, MbKugel& k) {
    auto& s = mauerball;
    q.leben--, q.t = 0, s.uhr = 0;
    const V2 o = feldMitte() + q.o;
    if (q.leben > 0) {
        melde(EA::MbHart, o, float(k.wer));
        return;
    }
    s.kette++;
    if (k.wer >= 0) gutschrift(k.wer, 1);
    teamPunkte += 1;
    melde(EA::MbStein, o, float(k.wer), El::Kein, {float(s.kette), float(q.art)});
    if (q.art != 2) return;
    for (auto& neu : s.kugel)
        if (!neu.lebt) {
            neu = MbKugel{};
            neu.lebt = true, neu.o = q.o, neu.v = V2{zufall.f(-.3f, .3f), 1} * (TEMPO[int(stufe)] * .55f), neu.frei = 40;
            melde(EA::MbKugelFrei, o);
            return;
        }
}
void Welt::mbKugelTakt(MbKugel& k) {
    auto& s = mauerball;
    const int st = int(stufe);
    const V2 m = feldMitte();
    if (k.frei > 0) k.frei--;
    const int schritte = 2;
    for (int q = 0; q < schritte && k.lebt; q++) {
        k.o = k.o + k.v * (DT / float(schritte));
        k.rollt += laenge(k.v) * DT / float(schritte) / MB_R;
        bool prallt = false;
        if (std::fabs(k.o.x) > MB_BREIT - MB_R) k.o.x = std::copysign(MB_BREIT - MB_R, k.o.x), k.v.x = -std::copysign(std::fabs(k.v.x), k.o.x), prallt = true;
        if (k.o.z < MB_OBEN + MB_R) k.o.z = MB_OBEN + MB_R, k.v.z = std::fabs(k.v.z), prallt = true;
        if (prallt) melde(EA::MbPrallt, m + k.o);
        for (auto& b : s.stein) {
            if (b.leben <= 0 || k.frei > 20) continue;
            const V2 d = k.o - b.o, nah{std::clamp(d.x, -MB_SX, MB_SX), std::clamp(d.z, -MB_SZ, MB_SZ)}, ab = d - nah;
            if (laenge(ab) > MB_R) continue;
            mbStein(b, k);
            if (k.feuer > 0) {
                k.feuer--;
                continue;
            }
            if (std::fabs(ab.x) > std::fabs(ab.z))
                k.v.x = std::copysign(std::fabs(k.v.x), ab.x);
            else
                k.v.z = std::copysign(std::fabs(k.v.z), std::fabs(ab.z) > 1e-4f ? ab.z : -k.v.z);
            break;
        }
    }
    // Die Helden: mit A geschlagen fliegt sie dorthin, wohin er schaut, sonst prallt sie einfach ab
    for (int i = 0; i < MAX_SPIELER && !k.frei; i++) {
        auto& p = sp[i];
        if (!p.aktiv || p.z == SZ::Blase || p.y > 1.2f) continue;
        const V2 d = k.o - (p.pos - m);
        const float l = laenge(d);
        const bool haut = (p.z == SZ::Angriff || p.z == SZ::Spezial || p.z == SZ::Stoss) && p.t < 16;
        if (l > (haut ? REICHT : NAH) || (k.v.z < 0 && l > NAH)) continue;
        if (k.v.z < 0 && !haut) continue;  // fliegt schon nach oben weg
        V2 r = haut ? norm(V2{p.blick.x * .85f, std::min(-.55f, p.blick.z)}) : norm(V2{std::clamp(d.x / NAH, -.8f, .8f), -1});
        const float w = std::atan2(r.x, -r.z);
        float best = HILFT[st] * (haut ? 1.f : .6f) * (mbSteine() < 6 ? 1.8f : 1.f), soll = w;
        for (auto& b : s.stein)
            if (b.leben > 0)
                if (const float a = std::atan2(b.o.x - k.o.x, k.o.z - b.o.z); std::fabs(a - w) < best) best = std::fabs(a - w), soll = a;
        const float tempo = TEMPO[st] * (haut ? 1.25f : 1.f) * (1 - .06f * float(std::min(s.versuch, 4)));
        k.v = V2{std::sin(soll), -std::cos(soll)} * tempo;
        k.frei = 14, k.wer = i, k.feuer = haut ? 1 : 0;
        s.kette = 0;
        melde(EA::MbSchlag, m + k.o, float(i), El::Kein, {haut ? 1.f : 0.f, 0});
        break;
    }
    // nie ganz flach: sonst rollt sie ewig hin und her
    if (const float t = laenge(k.v); std::fabs(k.v.z) < t * .38f) k.v.z = std::copysign(t * .38f, k.v.z), k.v = norm(k.v) * t;
    if (k.o.z > MB_UNTEN + .3f) {
        k.lebt = false;
        melde(EA::MbFaellt, m + k.o, float(s.vorrat));
    }
}
bool Welt::mbSpiel() {
    auto& s = mauerball;
    for (auto& q : s.stein) q.t++;
    for (auto& g : gs)  // Pfeile und Zauber zerstäuben an der Linie: hier zählt nur die Kugel
        if (g.lebt && g.art != GA::Feind && g.pos.z < feldMitte().z - .5f) g.lebt = false;
    if (s.fertig) return ++s.fertig < FERTIG;
    if (s.pause > 0) {
        if (--s.pause == 0) mbRunde(), melde(EA::MbRunde, feldMitte(), float(spiel.runde));
        return true;
    }
    s.uhr++;
    for (auto& k : s.kugel)
        if (k.lebt) mbKugelTakt(k);
    if (s.uhr > 9 * TAKT && mbSteine() < 6)  // die letzten sind schwer zu treffen: Einer zerbröselt von selbst
        for (auto& q : s.stein)
            if (q.leben > 0) {
                MbKugel keine;
                q.leben = 1, mbStein(q, keine);
                break;
            }
    if (!mbSteine()) {
        for (auto& k : s.kugel) k.lebt = false;
        if (spiel.runde == 3) {
            s.fertig = 1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) gutschrift(i, 10);
            melde(EA::MbFertig, feldMitte());
            return true;
        }
        haltepunkt = spiel.runde++, s.pause = PAUSE;
        return true;
    }
    if (std::none_of(s.kugel.begin(), s.kugel.end(), [](auto& k) { return k.lebt; })) {
        if (s.neu <= 0) {  // die letzte ist weg
            if (stufe != Stufe::Leicht && --s.vorrat <= 0) {
                s.versuch += mitgemacht(), spiel.t = 0;
                mbRunde();
                s.neu = 120;
                melde(EA::MbNochmal, feldMitte(), float(s.versuch));
                return true;
            }
            s.neu = NEU;
        }
        if (--s.neu <= 0) {
            mbNeu();
            if (spielerzahl() > 2) mbNeu();  // zu dritt und zu viert rollen gleich zwei
        }
    }
    return true;
}
// Wer am nächsten dran ist, läuft hin, die anderen decken ihr Stück
bool Welt::mbComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = mauerball;
    const auto& p = sp[i];
    if (!mbLaeuft() || wellenPause > 0 || p.z == SZ::Blase) return false;
    e = Eingabe{};
    if (s.fertig || s.pause) return true;
    const int n = std::max(1, spielerzahl());
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    const V2 ich = p.pos - feldMitte();
    V2 hin{(float(nr) - float(n - 1) / 2) * (2 * MB_BREIT / float(n)) * .85f, 5.1f};
    float bald = 1e9f;
    const MbKugel* meine = nullptr;
    for (auto& k : s.kugel) {
        if (!k.lebt || k.v.z <= 0) continue;
        const float t = (hin.z - k.o.z) / k.v.z;
        if (t < 0 || t > bald) continue;
        float x = k.o.x + k.v.x * t;  // an den Seiten abprallen lassen
        const float b = MB_BREIT - MB_R;
        for (int q = 0; q < 3 && std::fabs(x) > b; q++) x = std::copysign(2 * b, x) - x;
        bool naeher = false;
        for (int h = 0; h < MAX_SPIELER; h++)
            if (h != i && sp[h].aktiv && sp[h].z != SZ::Blase) naeher |= std::fabs(sp[h].pos.x - feldMitte().x - x) + (h < i ? 0.f : .01f) < std::fabs(ich.x - x);
        if (naeher) continue;
        bald = t, meine = &k, hin.x = x;
    }
    hin.x += (1 - koennen) * 2.2f * std::sin(float(takt) * .019f + float(i) * 2.3f);
    const V2 d = hin - ich;
    if (laenge(d) > (p.laeuft ? .15f : .6f)) e.weg = laenge(d) > 1 ? norm(d) : d;
    if (meine && laenge(meine->o - ich) < 2.6f) {
        const uint32_t wuerfel = (uint32_t(takt / 45) * 2654435761u ^ uint32_t(i + 1) * 40503u) % 100;
        e.weg = V2{e.weg.x, -.35f};  // nach vorn schauen
        e.angriff = wuerfel < uint32_t(30 + 65 * koennen) && takt % 14 < 7;
    }
    return true;
}
}  // namespace sim
