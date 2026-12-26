// 7-5 „Die Rasselkönigin": Schlangenkorb und Königin Rasselina. Aufruf: test_rassel [messen [Runden [Stufe]] | spur [Saat [Stufe]]]
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
namespace sim {
struct Pruefer {
    static int neu(Welt& x, Art a, V2 o) { return x.erzeuge(a, o); }
};
}  // namespace sim
using E4 = std::array<Eingabe, 4>;
static Werte werte;
static LevelPlan plan;
static int anzahl = 0, fehler = 0;
#define PRUEFE(b, ...)                                                      \
    do {                                                                    \
        anzahl++;                                                           \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts(""); \
    } while (0)
static std::string lies(const std::string& p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
static LevelPlan lade(const std::string& n) { return LevelPlan::lade(lies("data/level-" + n + ".json"), n); }
static Welt neu(int n, Stufe st = Stufe::Mittel, uint32_t saat = 7) {
    Welt x;
    std::array<int, 4> h{-1, -1, -1, -1};
    for (int i = 0; i < n; i++) h[size_t(i)] = int((uint32_t(i) + saat) % HELDEN);
    x.starteLevel(werte, plan, st, h, saat);
    for (auto& p : x.sp) p.gelernt = p.aktiv, p.wahl = int(saat % 3);
    return x;
}
static int zaehl(const Welt& x, EA a) {
    int n = 0;
    for (auto& q : x.ereignisse) n += q.art == a;
    return n;
}
static void stelle(Welt& x, int wegNr, int kampf, V2 o) {
    x.wegNr = wegNr, x.kampfZahl = kampf;
    for (int i = 0; i < 4; i++)
        if (x.sp[size_t(i)].aktiv) x.sp[size_t(i)].pos = o + V2{0, float(i) * .9f - 1.f}, x.imFeld(x.sp[size_t(i)].pos, .5f);
}
static int wegBei(V2 o) {
    int b = 0;
    for (size_t k = 0; k < plan.weg.size(); k++)
        if (laenge(plan.weg[k] - o) < laenge(plan.weg[size_t(b)] - o)) b = int(k);
    return b;
}
static void vorKorb(Welt& x, int k) {
    const auto& q = plan.zwei[size_t(k)];
    const V2 d = norm(q.griff[1] - q.griff[0]);
    stelle(x, wegBei(q.griff[0]), k ? 3 : 1, q.griff[0] - d * 1.2f);
    for (int n = 0; n < k; n++) x.zwei[size_t(n)].offen = true;
}
static float laengs(int k, V2 p) {
    const auto& q = plan.zwei[size_t(k)];
    return punkt(p - q.ort, norm(q.griff[1] - q.griff[0]));
}
// ---------- Schlangenkorb ----------
static void korb(int k) {
    const auto& q = plan.zwei[size_t(k)];
    const V2 d = norm(q.griff[1] - q.griff[0]);
    for (int wie = 0; wie < 5; wie++)  // laufen, rennen, springen, Luftsprint, graben oder teleportieren
        for (int h = 0; h < HELDEN; h++) {
            Welt x = neu(2, Stufe::Mittel, uint32_t(h));
            vorKorb(x, k);
            int boing = 0;
            const int leben = x.sp[0].leben;
            for (int t = 0; t < 12 * TAKT; t++) {
                E4 e{};
                e[0].weg = d, e[0].renn = wie > 0 && (wie == 1 || t % 40 < 20), e[0].hoch = wie >= 2 && t % 50 < 8;
                if (wie == 3) e[0].renn = t % 50 > 12 && t % 50 < 20;
                x.tick(e), boing += zaehl(x, EA::KorbBoing);
            }
            PRUEFE(boing > 0 && laengs(k, x.sp[0].pos) < KORB_R && !x.zwei[size_t(k)].offen, "Korb %d, Held %d, Art %d: vorbei ohne Flöte (Boing %d, steht %.1f)", k, h, wie, boing, laengs(k, x.sp[0].pos));
            PRUEFE(x.sp[0].leben == leben, "Die Schlange tut weh");
        }
    // Einer flötet, der andere geht vorbei, dann umgekehrt
    Welt x = neu(2);
    vorKorb(x, k);
    int t = 0, boing = 0, vorbei = 0;
    for (; t < 20 * TAKT && !x.zwei[size_t(k)].offen; t++) {
        E4 e{};
        const bool drueben = x.zwei[size_t(k)].seite[1] > 0;
        auto hin = [&](int i, V2 o) {
            if (laenge(o - x.sp[size_t(i)].pos) > .3f) e[size_t(i)].weg = norm(o - x.sp[size_t(i)].pos);
            else return e[size_t(i)].sprung = true;
            return false;
        };
        if (!drueben) hin(0, q.griff[0]);
        else hin(1, q.griff[1]);
        if (!drueben && x.zwei[size_t(k)].auf > .8f) e[1].weg = d;
        if (drueben && x.zwei[size_t(k)].wer[1] == 1 && x.zwei[size_t(k)].auf > .8f) e[0].weg = d;
        x.tick(e), boing += zaehl(x, EA::KorbBoing), vorbei += zaehl(x, EA::KorbVorbei);
    }
    PRUEFE(x.zwei[size_t(k)].offen && t < 15 * TAKT && !boing && vorbei == 2, "Korb %d zu zweit: offen %d nach %.1f s, Boing %d, vorbei %d", k, x.zwei[size_t(k)].offen, float(t) / TAKT, boing, vorbei);
    // Hört die Flöte auf, solange einer mitten drin steht, landet er wieder vorn
    Welt y = neu(2);
    vorKorb(y, k);
    y.sp[0].pos = q.griff[0];
    for (int s = 0; s < 40; s++) {
        E4 e{};
        e[0].sprung = true;
        y.tick(e);
    }
    y.sp[1].pos = q.ort - d * 1.f;
    boing = 0;
    for (int s = 0; s < 120; s++) y.tick(E4{}), boing += zaehl(y, EA::KorbBoing);
    PRUEFE(boing == 1 && laengs(k, y.sp[1].pos) < -KORB_R, "ohne Flöte steht er %.1f, Boing %d", laengs(k, y.sp[1].pos), boing);
    // Nachgeholt: Wer weit hinter dem Korb landet, darf zurückkommen, ohne dass ihn die Schlange wegschubst
    for (float weit : {14.f, 9.5f}) {
        Welt v = neu(2);
        vorKorb(v, k);
        v.tick(E4{}), v.tick(E4{});
        v.sp[1].pos = q.ort + d * weit;
        v.tick(E4{});
        int schubs = 0;
        for (int s = 0; s < 60; s++) v.sp[1].pos = v.sp[1].pos - d * ((weit - 5) / 60), v.tick(E4{}), schubs += zaehl(v, EA::KorbBoing);
        PRUEFE(!schubs && laengs(k, v.sp[1].pos) > KORB_R, "Korb %d: Nachgeholter fliegt zurück (%.1f, Boing %d)", k, laengs(k, v.sp[1].pos), schubs);
    }
    // Niemand flötet: Nach einer Minute hilft das Glühwürmchen
    Welt z = neu(2);
    vorKorb(z, k);
    int wurm = 0;
    for (t = 0; t < 90 * TAKT && !z.zwei[size_t(k)].offen; t++) {
        E4 e{};
        e[0].weg = e[1].weg = z.zwei[size_t(k)].wurm ? d : V2{};
        z.tick(e), wurm += zaehl(z, EA::ZweiWurm);
    }
    PRUEFE(wurm == 1 && z.zwei[size_t(k)].offen && t > 59 * TAKT, "Glühwürmchen %d-mal, offen %d nach %d s", wurm, z.zwei[size_t(k)].offen, t / TAKT);
    // Computerfreunde: allein untereinander, und mit einem Menschen, der nur flötet oder nur läuft
    for (int n = 2; n <= 4; n++)
        for (int mensch = 0; mensch < 4; mensch++) {
            Welt c = neu(n);
            vorKorb(c, k);
            for (int i = mensch ? 1 : 0; i < n; i++) c.sp[size_t(i)].computer = true;
            for (t = 0; t < 40 * TAKT && !c.zwei[size_t(k)].offen; t++) {
                E4 e{};
                for (int i = 0; i < n; i++)
                    if (c.sp[size_t(i)].computer) e[size_t(i)] = computerspieler(c, i, .4f);
                const auto& zz = c.zwei[size_t(k)];
                const V2 p = c.sp[0].pos;
                if (mensch == 1 || (mensch == 3 && zz.seite[0] < 0 && zz.wer[1] < 0)) {  // flötet, bis drüben jemand flötet
                    if (zz.seite[0] < 0 && zz.wer[1] < 0) laenge(q.griff[0] - p) > .3f ? e[0].weg = norm(q.griff[0] - p), 0 : e[0].hilf = true;
                    else e[0].weg = zz.auf > .8f || std::fabs(laengs(k, p)) < KORB_R ? d : V2{};
                } else if (mensch >= 2)  // läuft nur
                    e[0].weg = zz.auf > .8f || std::fabs(laengs(k, p)) < KORB_R + .2f ? d : V2{};
                c.tick(e);
            }
            PRUEFE(c.zwei[size_t(k)].offen, "Korb %d, %d Helden, Mensch %d: nicht hinüber (%.1f %.1f %.1f %.1f, Flöte %d/%d)", k, n, mensch, laengs(k, c.sp[0].pos), laengs(k, c.sp[1].pos), laengs(k, c.sp[2].pos), laengs(k, c.sp[3].pos), c.zwei[size_t(k)].wer[0], c.zwei[size_t(k)].wer[1]);
        }
}
// ---------- Königin ----------
struct Lauf {
    int t = 0, stich = 0, staub = 0, blasen = 0, neu = 0, hilft = 0, kichert = 0, takte = 0;
    bool fertig = false;
};
static Lauf kampf(int n, int st, float k, uint32_t saat, int faul = 0, int minuten = 10) {
    Welt x = neu(n, Stufe(st), saat);
    const int platz = int(plan.kampf.size()) - 1;
    const V2 vor{plan.kampf[size_t(platz)].f.a.x - 4, plan.kampf[size_t(platz)].f.mitte().z};
    stelle(x, wegBei(vor), platz, vor);
    for (auto& z : x.zwei) z.offen = true;
    for (auto& p : x.sp) p.computer = p.aktiv;
    if (faul) x.sp[0].computer = false;
    Lauf l;
    const int vorher = x.versuche;
    for (; l.t < minuten * 60 * TAKT; l.t++) {
        E4 e{};
        for (int i = 0; i < n; i++)
            if (i || !faul || x.kampf < 0) e[size_t(i)] = computerspieler(x, i, k);
        x.tick(e);
        l.stich += zaehl(x, EA::RkSteckt), l.staub += zaehl(x, EA::RkStaub), l.blasen += zaehl(x, EA::Blase), l.hilft += zaehl(x, EA::RkHilft), l.kichert += zaehl(x, EA::RkKichert), l.takte += zaehl(x, EA::RkTakt);
        if (getenv("SPUR") && l.t % 30 == 0) printf("%.1f s: z %d ang %d t %d steckt %d opfer %d ruettel %.2f leben %d | z%d %.0f/%.0f | z%d %.0f/%.0f | boss %.0f/%.0f\n", double(l.t) / 60, int(x.boss.z), x.boss.angriff, x.boss.t, x.rassel.steckt, x.rassel.opfer, double(x.rassel.ruettel), x.boss.leben, int(x.sp[0].z), x.sp[0].pos.x, x.sp[0].pos.z, int(x.sp[1].z), x.sp[1].pos.x, x.sp[1].pos.z, x.boss.teil[0] >= 0 ? x.ge[size_t(x.boss.teil[0])].pos.x : 0.f, x.boss.teil[0] >= 0 ? x.ge[size_t(x.boss.teil[0])].pos.z : 0.f);
        if (x.verloren) break;
        if (x.kampfZahl > platz) {
            l.fertig = true;
            break;
        }
    }
    l.neu = x.versuche - vorher;
    return l;
}
static void messen(int runden, int nur) {
    for (int st = 0; st < STUFEN; st++)
        for (int n : {2, 3, 4})
            for (float k : {.4f, .7f}) {
                if (nur >= 0 && nur != st) continue;
                Lauf s;
                int gut = 0;
                for (int r = 0; r < runden; r++) {
                    const Lauf l = kampf(n, st, k, uint32_t(r * 13 + 3));
                    gut += l.fertig, s.t += l.t, s.stich += l.stich, s.staub += l.staub, s.blasen += l.blasen, s.neu += l.neu, s.hilft += l.hilft, s.kichert += l.kichert;
                }
                const float f = 1.f / float(runden);
                printf("Stufe %d zu %d k %.1f: fertig %d/%d, %4.0f s, Stiche %.1f, geschüttelt %.1f, Blasen %.1f, neu %.1f, Schlange %.1f, gekitzelt %.1f\n", st, n, k, gut, runden, float(s.t) * f / 60, float(s.stich) * f, float(s.staub) * f, float(s.blasen) * f, float(s.neu) * f, float(s.hilft) * f, float(s.kichert) * f);
            }
}
static Welt vorIhr(int n) {
    Welt x = neu(n);
    const int platz = int(plan.kampf.size()) - 1;
    stelle(x, wegBei(plan.kampf[size_t(platz)].f.mitte()), platz, plan.kampf[size_t(platz)].f.mitte() + V2{0, 5});
    for (auto& z : x.zwei) z.offen = true;
    for (int t = 0; t < 20 * TAKT && !(x.boss.art == BA::Rasselina && x.boss.z == BZ::Laeuft); t++) x.tick(E4{});
    return x;
}
static void koenigin() {
    // Der Angeschaute kann nicht rütteln, der andere schon
    for (int wer = 0; wer < 2; wer++) {
        Welt x = vorIhr(2);
        PRUEFE(x.boss.art == BA::Rasselina, "keine Königin");
        for (int t = 0; t < 60 * TAKT && !x.rkSteckt(); t++) {
            for (auto& p : x.sp) p.leben = 9;
            x.tick(E4{});
        }
        PRUEFE(x.rkSteckt(), "Die Rassel bleibt nie stecken");
        const int opfer = x.rassel.opfer, dran = wer ? 1 - opfer : opfer;
        int merkt = 0, staub = 0, wankt = 0, packt = 0, t = 0;
        for (; t < 4 * TAKT && !staub; t++) {
            for (auto& p : x.sp) p.leben = 9;
            x.sp[size_t(1 - dran)].pos = x.rassel.ort + V2{0, 6};
            if (!t) x.sp[size_t(dran)].pos = x.rassel.ort + V2{.9f, .3f}, x.sp[size_t(dran)].z = SZ::Frei;
            E4 e{};
            e[size_t(dran)].sprung = t % 40 > 3;
            if (wer) e[size_t(dran)].sprung = t > 1;
            x.tick(e), merkt += zaehl(x, EA::RkMerkt), staub += zaehl(x, EA::RkStaub), packt += zaehl(x, EA::RkPackt), wankt += x.boss.z == BZ::Wanken;
        }
        if (wer) PRUEFE(staub == 1 && x.boss.z == BZ::Wanken && !merkt && t > 40 && t < 130, "Der andere schüttelt: Staub %d nach %d Takten, wankt %d, merkt %d", staub, t, wankt, merkt);
        if (wer) PRUEFE(packt == 1, "Einmal festgehalten, aber %d-mal gemeldet", packt);
        else PRUEFE(!staub && merkt > 0, "Der Angeschaute durfte rütteln: Staub %d, gemerkt %d", staub, merkt);
    }
    // Niemand rüttelt: Die Schlange hilft
    Welt x = vorIhr(2);
    int hilft = 0, staub = 0;
    for (int t = 0; t < 120 * TAKT && !staub; t++) {
        for (auto& p : x.sp) p.leben = 9;
        x.tick(E4{}), hilft += zaehl(x, EA::RkHilft), staub += zaehl(x, EA::RkStaub);
    }
    PRUEFE(hilft == 1 && staub == 1, "Die Schlange hilft nicht: %d, Staub %d", hilft, staub);
    for (int st = 0; st < 3; st++) {
        const Lauf l = kampf(2, st, .6f, 5);
        PRUEFE(l.fertig && l.staub > 0, "Stufe %d: %d s, geschüttelt %d, neu %d", st, l.t / TAKT, l.staub, l.neu);
    }
    const Lauf f = kampf(2, 0, .6f, 9, 1);
    PRUEFE(f.fertig, "Einer tut nichts: %d s, geschüttelt %d, Schlange %d", f.t / TAKT, f.staub, f.hilft);
}
int main(int c, char** v) {
    werte = Werte::lade(lies("data/werte.json"));
    plan = lade("7-5");
    if (c > 1 && !strcmp(v[1], "spur")) return kampf(2, c > 3 ? atoi(v[3]) : 1, .5f, uint32_t(c > 2 ? atoi(v[2]) : 3)), 0;
    if (c > 1 && !strcmp(v[1], "messen")) return messen(c > 2 ? atoi(v[2]) : 4, c > 3 ? atoi(v[3]) : -1), 0;
    for (int k = 0; k < int(plan.zwei.size()); k++) korb(k);
    koenigin();
    printf("Rassel: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler > 0;
}
