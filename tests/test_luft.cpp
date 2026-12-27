// Springen: Höhe, Doppelsprung, kurz und lang, zu früh gedrückt, Sprungschlag, Ringwelle, Y rollt nicht
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "../src/sim/sim.h"
using namespace sim;
using E4 = std::array<Eingabe, 4>;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b, ...) (anzahl++, (b) ? 0 : (fehler++, printf("  FEHLER: " __VA_ARGS__), puts(""), 0))
static std::string lies(const char* p) {
    std::ifstream f(p);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
struct Flug {
    float hoch = 0;
    int dauer = 0;
};
int main() {
    const Werte w = Werte::lade(lies("data/werte.json"));
    const char* HN[] = {"Runa", "Pimm", "Finn", "Tamo", "Klapper"};
    auto neu = [&](Welt& x, int h) {
        x.starte(w, Stufe::Leicht, {h, -1, -1, -1}, 5);
        x.wellenPause = 9999;
        for (int t = 0; t < 5; t++) x.tick(E4{});
    };
    // B gedrückt für „lang“ Takte, ein zweites Mal ab „zwei“
    auto flug = [&](Welt& x, int lang, int zwei) {
        Flug f;
        for (int t = 0; t < 120; t++) {
            E4 e{};
            e[0].hoch = t < lang || (zwei > 0 && t >= zwei && t < zwei + 12);
            x.tick(e);
            f.hoch = std::max(f.hoch, x.sp[0].y);
            if (x.sp[0].z == SZ::Luft) f.dauer++;
        }
        return f;
    };
    for (int h = 0; h < HELDEN; h++) {
        Welt a, b, c;
        neu(a, h), neu(b, h), neu(c, h);
        const Flug kurz = flug(a, 3, 0), lang = flug(b, 40, 0), zwei = flug(c, 14, 20);
        printf("%-5s kurz %.2f m %2d Takte | lang %.2f m %2d | doppelt %.2f m %2d\n", HN[h], kurz.hoch, kurz.dauer, lang.hoch,
               lang.dauer, zwei.hoch, zwei.dauer);
        PRUEFE(kurz.hoch > .4f && kurz.hoch < lang.hoch - .2f, "%s: kurz tippen springt nicht niedriger", HN[h]);
        PRUEFE(lang.hoch > 1.05f && lang.hoch < 1.5f, "%s: Sprunghöhe %.2f", HN[h], lang.hoch);
        PRUEFE(zwei.hoch > lang.hoch + .6f && zwei.hoch < 2.7f, "%s: Doppelsprung nur %.2f", HN[h], zwei.hoch);
        PRUEFE(lang.dauer <= (h == 1 ? 90 : 45) && zwei.dauer <= 75 + (h == 1 ? 45 : 0), "%s: zu lange in der Luft", HN[h]);
        PRUEFE(a.sp[0].z == SZ::Frei && a.sp[0].y == 0, "%s: nicht gelandet", HN[h]);

        // Dauerdrücken: nie mehr als zweimal, er landet immer wieder
        Welt d;
        neu(d, h);
        float hoch = 0;
        int boden = 0;
        for (int t = 0; t < 600; t++) {
            E4 e{};
            e[0].hoch = t % 6 < 3;
            d.tick(e);
            hoch = std::max(hoch, d.sp[0].y);
            boden += d.sp[0].y <= 0;
        }
        PRUEFE(hoch < 2.7f && boden > 5, "%s: hämmern auf B hebt ab (%.2f m, %d am Boden)", HN[h], hoch, boden);

        // zu früh gedrückt, kurz vor dem Boden: der nächste Sprung kommt trotzdem
        Welt f;
        neu(f, h);
        int spruenge = 0;
        for (int t = 0; t < 110; t++) {
            E4 e{};
            e[0].hoch = t < 12 || (t >= 20 && t < 24) || (f.sp[0].z == SZ::Luft && f.sp[0].luft == 2 && f.sp[0].vy < 0 && f.sp[0].y < .3f);
            f.tick(e);
            for (auto& q : f.ereignisse) spruenge += q.art == EA::Sprung && q.nach.x == 0;
        }
        PRUEFE(spruenge >= 2, "%s: zu früh gedrückt, der Sprung ist weg", HN[h]);

        // Sprungschlag trifft unten, und nur einmal
        Welt g;
        neu(g, h);
        g.ge[0] = Gegner{};
        g.ge[0].lebt = true, g.ge[0].art = Art::Kobold, g.ge[0].leben = g.ge[0].maxLeben = 200;
        g.ge[0].pos = g.sp[0].pos + V2{.9f, 0};
        g.ge[0].z = GZ::Betaeubt, g.ge[0].dauer = 400;
        const int vor = g.ge[0].leben;
        int schlag = 0;
        for (int t = 0; t < 60; t++) {
            E4 e{};
            e[0].hoch = t < 12, e[0].angriff = (t >= 14 && t < 17) || (h == 2 && t >= 26 && t < 29);  // Finn schießt erst
            g.tick(e);
            for (auto& q : g.ereignisse) schlag += q.art == EA::Sprungschlag;
            if (schlag && g.sp[0].z == SZ::Frei) break;
        }
        PRUEFE(schlag == 1, "%s: %d Sprungschläge statt einem", HN[h], schlag);
        PRUEFE(g.ge[0].leben < vor, "%s: Sprungschlag trifft nicht", HN[h]);

        // Jeder kann in der Luft etwas anderes: Runas Sturzhieb wächst mit der Höhe, Finns Pfeilregen, Pimm schwebt, Klapper hüpft von Kopf zu Kopf
        {
            int sturz[2] = {}, hagel = 0, huepf = 0, lang2 = 0;
            float schaden[2] = {}, umkreis[2] = {};
            for (int hoch = 0; hoch < 2; hoch++) {
                Welt s;
                neu(s, h);
                for (int k = 0; k < 3; k++) {
                    auto& q = s.ge[k] = Gegner{};
                    q.lebt = true, q.art = Art::Kobold, q.leben = q.maxLeben = 500, q.z = GZ::Betaeubt, q.dauer = 900;
                    q.pos = s.sp[0].pos + V2{1.6f + 1.6f * k, 0};
                }
                s.sp[0].blick = {1, 0};
                bool war = false;
                for (int t = 0; t < 240; t++) {
                    E4 e{};
                    const auto& p = s.sp[0];
                    e[0].hoch = t < 14 || (hoch && t >= 20 && t < 34);
                    if (h == 4) e[0].weg = t < 130 ? V2{.75f, 0} : V2{}, e[0].angriff = p.z == SZ::Luft && p.vy < 0 && !war;
                    else e[0].angriff = t >= (hoch ? 36 : 15) && t < (hoch ? 39 : 18);
                    war = e[0].angriff;
                    s.tick(e);
                    for (auto& q : s.ereignisse) {
                        if (q.art == EA::Sturzhieb) sturz[hoch]++, umkreis[hoch] = q.wert;
                        hagel += q.art == EA::Hagel, huepf += q.art == EA::Huepfkopf;
                    }
                    PRUEFE(s.sp[0].y < 3.4f, "%s: hüpft davon, %.2f m", HN[h], s.sp[0].y);
                }
                for (int k = 0; k < 3; k++) schaden[hoch] += 500 - s.ge[k].leben;
                PRUEFE(s.sp[0].z == SZ::Frei && s.sp[0].y == 0, "%s: nach dem Luftangriff nicht gelandet", HN[h]);
            }
            {
                Welt s;
                neu(s, h);
                for (int t = 0; t < 200; t++) {
                    E4 e{};
                    e[0].hoch = t < 14 || t >= 20;
                    s.tick(e);
                    lang2 += s.sp[0].z == SZ::Luft && t < 150;
                    if (s.sp[0].z == SZ::Frei && t > 40) break;
                }
            }
            printf("%-5s Luft: Schaden %.0f, von oben %.0f | Sturz %d (%.1f/%.1f m) Pfeile %d Hüpfer %d, B gehalten %d Takte\n", HN[h], schaden[0], schaden[1], sturz[0] + sturz[1], umkreis[0], umkreis[1], hagel, huepf, lang2);
            PRUEFE(h == 0 ? sturz[0] == 1 && sturz[1] == 1 && umkreis[1] > umkreis[0] + .2f && schaden[1] > schaden[0] : !sturz[0] && !sturz[1], "%s: Sturzhieb", HN[h]);
            PRUEFE(hagel == (h == 2 ? 6 : 0), "%s: %d Pfeile aus der Luft", HN[h], hagel);
            PRUEFE(h == 4 ? huepf >= 3 : !huepf, "%s: %d Hüpfer", HN[h], huepf);
            PRUEFE(h == 1 ? lang2 > 85 && lang2 < 125 : lang2 <= 75, "%s: %d Takte in der Luft", HN[h], lang2);
        }

        // Luftsprint: R in der Luft saust in die gedrückte Richtung, einmal je Sprung, auch mit anvisiertem Gegner
        for (int mit = 0; mit < 2; mit++) {
            float weit[3] = {};
            int zahl = 0;
            for (int r = 0; r < 3; r++) {  // ohne, einmal, dreimal gedrückt
                Welt s;
                neu(s, h);
                s.sp[0].grabPause = 999;  // sonst gräbt Klapper sich ein, das prüft test_klapper
                if (mit) s.erzeuge(Art::Krieger, s.sp[0].pos + V2{0, -5});
                const V2 ab = s.sp[0].pos;
                float hoch = 0;
                zahl = 0;
                for (int t = 0; t < 70; t++) {
                    E4 e{};
                    e[0].hoch = t < 14, e[0].fix = mit > 0;
                    e[0].weg = t < 50 ? V2{-1, 0} : V2{};
                    e[0].renn = (r > 0 && t >= 16 && t < 19) || (r > 1 && ((t >= 22 && t < 24) || (t >= 27 && t < 29)));
                    s.tick(e);
                    hoch = std::max(hoch, s.sp[0].y);
                    for (auto& q : s.ereignisse) zahl += q.art == EA::Luftsprint;
                }
                weit[r] = ab.x - s.sp[0].pos.x;
                PRUEFE(std::fabs(s.sp[0].pos.z - ab.z) < .3f, "%s: Luftsprint läuft schief", HN[h]);
                PRUEFE(hoch < 1.6f, "%s: Luftsprint hebt ab, %.2f m", HN[h], hoch);
                PRUEFE(s.sp[0].z != SZ::Luft, "%s: nach dem Luftsprint nicht gelandet", HN[h]);
            }
            if (!mit) printf("%-5s Luftsprint: %.1f m statt %.1f m\n", HN[h], weit[1], weit[0]);
            PRUEFE(weit[1] > weit[0] + 1.8f && weit[1] < weit[0] + 4.5f, "%s: Luftsprint %.2f statt %.2f m", HN[h], weit[1], weit[0]);
            PRUEFE(zahl == 1, "%s: %d Luftsprints in einem Sprung", HN[h], zahl);
        }

        // Y am großen Controller hilft nur, R rollt
        Welt y;
        neu(y, h);
        const V2 wo = y.sp[0].pos;
        bool rolle = false;
        for (int t = 0; t < 40; t++) {
            E4 e{};
            e[0].hilf = t < 20;
            y.tick(e);
            rolle |= y.sp[0].z == SZ::Rolle || y.sp[0].rennt;
        }
        PRUEFE(!rolle && laenge(y.sp[0].pos - wo) < .2f, "%s: Y rollt noch", HN[h]);
    }
    // Runas Waffen beim Sturzhieb: Der Hammer wirft aus dem Doppelsprung alle davon, der Speer trifft einen besonders hart
    for (int wahl = 0; wahl < 3; wahl++)
        for (int zwei = 0; zwei < 2; zwei++) {
            Welt x;
            neu(x, 0);
            x.sp[0].gelernt = true, x.sp[0].wahl = wahl, x.sp[0].blick = {1, 0};
            const Art arten[4] = {Art::Kobold, Art::Kobold, Art::Krieger, Art::Schleim};
            for (int k = 0; k < 4; k++) {
                auto& q = x.ge[k] = Gegner{};
                q.lebt = true, q.art = arten[k], q.leben = q.maxLeben = 500, q.z = GZ::Betaeubt, q.dauer = 900;
                q.pos = x.sp[0].pos + V2{.9f + .9f * k, k == 2 ? .6f : -.3f};
            }
            V2 ab[4];
            for (int k = 0; k < 4; k++) ab[k] = x.ge[k].pos;
            int hoch = 0, wellen = 0;
            float r = 0;
            for (int t = 0; t < 130; t++) {
                E4 e{};
                e[0].hoch = t < 14 || (zwei && t >= 20 && t < 34);
                e[0].angriff = t >= (zwei ? 36 : 15) && t < (zwei ? 39 : 18);
                x.tick(e);
                for (auto& q : x.ereignisse)
                    if (q.art == EA::Sturzhieb) wellen += q.nach.z == 1, r = q.wert;
                int jetzt = 0;
                for (int k = 0; k < 4; k++) jetzt += x.ge[k].hops > 0;
                hoch = std::max(hoch, jetzt);
            }
            int meist = 0, summe = 0;
            for (int k = 0; k < 4; k++) meist = std::max(meist, 500 - x.ge[k].leben), summe += 500 - x.ge[k].leben;
            const float weit = laenge(x.ge[0].pos - ab[0]);
            printf("Waffe %d, %s: Umkreis %.1f m, %d hochgeworfen, der Nächste %.1f m weg, Schaden %d, höchstens %d\n", wahl, zwei ? "doppelt" : "einfach", r, hoch, weit, summe, meist);
            PRUEFE(wellen == (wahl == 1 && zwei) && (wahl == 1 && zwei ? hoch == 3 && weit > 3 && r > 4 : !hoch), "Waffe %d, %d: Druckwelle", wahl, zwei);
            PRUEFE(wahl != 2 || meist * 2 > summe, "der Speer trifft keinen besonders");
            PRUEFE(x.ge[2].hops == 0 && laenge(x.ge[2].pos - ab[2]) < 2.5f, "der Große fliegt davon");
        }
    // Eine Welle am Boden geht unter einem Springenden durch
    for (int springt = 0; springt < 2; springt++) {
        Welt x;
        neu(x, 0);
        auto& p = x.sp[0];
        p.schutz = 0;
        const int vor = p.leben;
        auto& f = x.gf[0];
        f = {};
        f.lebt = true, f.form = GF::Ring, f.pos = p.pos + V2{-4, 0}, f.r = 9, f.ansage = 5, f.dauer = 60, f.schaden = 10;
        int t0 = -1;
        for (int t = 0; t < 90; t++) {
            E4 e{};
            const float rest = 4 - f.ring();
            if (springt && f.lebt && f.wirkt() && rest < 1.6f && t0 < 0) t0 = t;
            e[0].hoch = t0 >= 0 && t < t0 + 14;
            x.tick(e);
        }
        PRUEFE(springt ? p.leben == vor : p.leben < vor, "Welle, %s: Leben %d von %d", springt ? "gesprungen" : "gestanden",
               p.leben, vor);
    }
    // Podeste: das niedrige mit einem Sprung, das hohe nur mit zweien. Zu Fuß geht keines, hinunter geht es einfach so
    const LevelPlan plan = LevelPlan::lade(lies("data/level-1-1.json"), "1-1");
    auto lauf = [&](int h, int nr, int spruenge, float& hoch, bool weiter) {
        Welt x;
        x.starteLevel(w, plan, Stufe::Leicht, {h, -1, -1, -1}, 3);
        Ding* d = nullptr;
        for (auto& q : x.dinge)
            if (q.art == DA::Podest && q.nr == nr) d = &q;
        x.torOffen = true;
        auto& p = x.sp[0];
        p.pos = d->pos + V2{-1.75f, 0}, p.energie = 0;
        hoch = 0;
        bool oben = false;
        for (int t = 0; t < 200; t++) {
            E4 e{};
            const float rest = d->pos.x - p.pos.x;
            e[0].weg = {t < 6 ? 0.f : weiter || rest > .3f ? 1.f : 0.f, 0};
            e[0].hoch = (spruenge > 0 && t > 5 && t < 19) || (spruenge > 1 && t > 24 && t < 38);
            x.tick(e);
            hoch = std::max(hoch, p.y);
            oben |= p.z == SZ::Frei && p.y > .5f;
            if (!weiter && t > 60 && oben) PRUEFE(std::fabs(p.y - PODEST_H[nr]) < .01f, "steht nicht ruhig auf dem Podest: %.2f", p.y);
        }
        if (weiter) PRUEFE(p.y == 0, "nicht wieder unten: %.2f", p.y);
        if (!weiter) PRUEFE(oben == d->fertig, "Belohnung %d, oben %d", int(d->fertig), int(oben));
        return oben;
    };
    for (int h = 0; h < HELDEN; h++) {
        float hoch;
        PRUEFE(!lauf(h, 1, 0, hoch, false) && hoch == 0, "%s läuft zu Fuß hinauf", HN[h]);
        PRUEFE(lauf(h, 1, 1, hoch, false), "%s: niedriges Podest nicht geschafft (%.2f)", HN[h], hoch);
        PRUEFE(!lauf(h, 2, 1, hoch, false), "%s: hohes Podest mit einem Sprung", HN[h]);
        PRUEFE(lauf(h, 2, 2, hoch, false), "%s: hohes Podest nicht geschafft (%.2f)", HN[h], hoch);
        lauf(h, 1, 1, hoch, true), lauf(h, 2, 2, hoch, true);
    }
    // Jedes Podest in jedem Level, aus zwölf Richtungen: Ein Computerfreund kommt daran vorbei (oder hat woanders zu tun)
    for (const char* nr : {"1-1", "1-2", "1-3", "1-4", "1-5", "2-1", "2-2", "2-3", "2-4", "2-5", "3-1", "3-2", "3-3", "3-4", "3-5", "4-1"}) {
        const LevelPlan l = LevelPlan::lade(lies((std::string("data/level-") + nr + ".json").c_str()), nr);
        int wege = 0, lang = 0;
        for (int welches : {1, 2})
            for (int r = 0; r < 12; r++) {
                Welt x;
                x.starteLevel(w, l, Stufe::Leicht, {r % 4, (r + 1) % 4, -1, -1}, 7 + r);
                const Ding* d = nullptr;
                for (auto& q : x.dinge)
                    if (q.art == DA::Podest && q.nr == welches) d = &q;
                if (!d) continue;
                const V2 o = d->pos, rich{sinf(r * .5236f), cosf(r * .5236f)}, von = o + rich * 2.6f, nach = o - rich * 5.f;
                x.sp[1].computer = true;
                if (!x.begehbar(von, .45f) || !x.begehbar(nach, .45f) || !x.begehbar(o - rich * 2.2f, .45f)) continue;
                x.sp[0].pos = nach, x.sp[1].pos = von, x.sp[1].blick = rich * -1.f;
                int t = 0;
                for (; t < 900 && punkt(x.sp[1].pos - o, rich) > -1.2f && laenge(x.sp[1].pos - o) < 4.5f; t++) {
                    E4 e{};
                    e[1] = computerspieler(x, 1, .7f);
                    x.tick(e);
                    x.sp[0].pos = nach, x.sp[0].leben = x.sp[0].maxLeben;
                }
                wege++, lang = std::max(lang, t);
                PRUEFE(t < 900, "%s Podest %d, Richtung %d: kommt nicht vorbei, steht bei %.1f %.1f", nr, welches, r, x.sp[1].pos.x, x.sp[1].pos.z);
            }
        printf("  %s: %d Wege um die Podeste, längster %.1f s\n", nr, wege, lang / 60.f);
        PRUEFE(wege > 4, "%s: nur %d Wege geprüft", nr, wege);
    }
    printf("Springen: %d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
