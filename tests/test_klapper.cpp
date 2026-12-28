// Klapper, der Knochling: Arm, Kegeln, Haufen, Aufstehen, Computerspieler
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../src/sim/sim.h"
using namespace sim;
static int fehler = 0, anzahl = 0;
#define PRUEFE(b)                                                            \
    do {                                                                     \
        anzahl++;                                                            \
        if (!(b)) fehler++, printf("  FEHLER Zeile %d  %s\n", __LINE__, #b); \
    } while (0)
static Werte w;
static std::string lies(const std::string& n) {
    std::ifstream f(n);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
// Leere Arena, die Welle kommt nie
static Welt neu(std::array<int, 4> h = {0, -1, -1, -1}, Stufe st = Stufe::Mittel) {
    Welt x;
    x.starte(w, st, h, 7);
    x.keinerKommt();
    x.wellenPause = 1 << 28;
    for (auto& p : x.sp) p.leben = p.maxLeben = 200;
    return x;
}
static int setze(Welt& x, Art a, V2 p) {
    int i = x.erzeuge(a, p);
    for (auto& g : x.ge)
        if (g.lebt && g.z == GZ::Entsteht) g.z = GZ::Laeuft, g.t = 0;
    return i;
}
struct Zaehler {
    int e[2048] = {};
    int operator[](EA a) const { return e[int(a)]; }
};
template <class F>
static Zaehler lauf(Welt& x, int takte, F ein) {
    Zaehler z;
    for (int t = 0; t < takte; t++) {
        std::array<Eingabe, 4> e{};
        ein(t, e);
        x.tick(e);
        for (auto& q : x.ereignisse) z.e[int(q.art)]++;
    }
    return z;
}
static Zaehler ruhig(Welt& x, int takte) {
    return lauf(x, takte, [](int, auto&) {});
}
static void stelle(Welt& x, int i, V2 p, V2 blick) { x.sp[i].pos = p, x.sp[i].blick = norm(blick); }
// Ein Schlag oder Schuss in Blickrichtung
static Zaehler hau(Welt& x, int i, int takte = 30) {
    return lauf(x, takte, [&](int t, auto& e) { e[i].angriff = t == 0, e[i].fix = true; });
}
static void lerne(Welt& x, int i, int wahl) { x.sp[i].gelernt = true, x.sp[i].wahl = wahl; }
static int steif(Welt& x, V2 p, int leben = 60) {  // Knochling, der nur dasteht
    int g = setze(x, Art::Knochling, p);
    x.ge[g].leben = x.ge[g].maxLeben = leben, x.ge[g].z = GZ::Betaeubt, x.ge[g].dauer = 9999;
    return g;
}
static void kugel(Welt& x, int i, int schaden) {  // Feindliche Kugel genau auf den Helden, trifft im nächsten Takt
    for (auto& s : x.gs)
        if (!s.lebt) {
            s = {}, s.lebt = true, s.art = GA::Feind, s.pos = x.sp[i].pos + V2{.1f, 0}, s.v = {-.5f, 0}, s.ttl = 4, s.schaden = schaden, s.besitzer = -1;
            return;
        }
}
int main() {
    w = Werte::lade(lies("data/werte.json"));
    puts("Der Arm trifft auf dem Hinweg und auf dem Rückweg");
    {
        auto x = neu({4, -1, -1, -1});
        stelle(x, 0, {0, 0}, {0, 1});
        const int a = steif(x, {0, 3});
        auto z = hau(x, 0, 90);
        PRUEFE(z[EA::KnWirft] == 1 && z[EA::KnWende] == 1 && z[EA::KnFaengt] == 1);
        PRUEFE(z[EA::Treffer] == 2 && x.ge[a].leben <= 60 - 2 * w.held[4].schaden);
    }
    puts("Zwei Arme, nicht mehr. Wer schnell drückt, wirft weiter, sobald einer zurück ist");
    {
        auto x = neu({4, -1, -1, -1});
        stelle(x, 0, {0, 0}, {0, 1});
        int meist = 0, wuerfe = 0;
        for (int t = 0; t < 600; t++) {
            std::array<Eingabe, 4> e{};
            e[0].angriff = t % 8 < 3, e[0].fix = t > 0;
            x.tick(e);
            meist = std::max(meist, ARME - x.armeFrei(0));
            for (auto& q : x.ereignisse) wuerfe += q.art == EA::KnWirft;
        }
        PRUEFE(meist == 2);
        PRUEFE(wuerfe >= 16 && wuerfe <= 28);
        printf("  %d Würfe in 10 s\n", wuerfe);
        x.sp[0].z = SZ::Blase;
        ruhig(x, 3);
        PRUEFE(x.armeFrei(0) == 2);
    }
    puts("Voll geladen: Werfer mit beiden Armen, Schelm holt heran, Kegler rollt");
    for (int wahl = 0; wahl < 3; wahl++) {
        auto x = neu({4, -1, -1, -1});
        lerne(x, 0, wahl), stelle(x, 0, {0, 0}, {0, 1});
        const int a = steif(x, {0, 4.5f});
        auto z = lauf(x, 160, [&](int t, auto& e) { e[0].angriff = t < 60, e[0].fix = t > 0; });
        PRUEFE(z[EA::KnWirft] == (wahl == KEGLER ? 1 : 2));
        const float weit = laenge(x.ge[a].pos - x.sp[0].pos);
        if (wahl == SCHELM) PRUEFE(z[EA::KnHolt] == 1 && weit < 3.2f);
        if (wahl == KEGLER) PRUEFE(z[EA::KnKegelt] == 1 && z[EA::KnKegel] >= 1 && z[EA::KnZusammen] == 1);
        PRUEFE(x.ge[a].leben < 60);
        PRUEFE(x.sp[0].z == SZ::Frei);
    }
    puts("Kegeln: lenkbar, unverwundbar, hört von selbst auf oder mit X");
    for (bool frueh : {false, true}) {
        auto x = neu({4, -1, -1, -1});
        stelle(x, 0, {0, 0}, {0, 1});
        x.sp[0].energie = 100;
        std::array<int, 4> g{steif(x, {0, 4}, 200), steif(x, {4, 4}, 200), steif(x, {4, 0}, 200), steif(x, {-4, 0}, 200)};
        const int leben = x.sp[0].leben;
        int bis = 0;
        auto z = lauf(x, 330, [&](int t, auto& e) {
            e[0].spezial = t < 3 || (frueh && t > 60 && t < 63);
            const float w0 = std::max(0.f, float(t - 40)) * .035f;
            e[0].weg = {std::sin(w0), std::cos(w0)};
            if (t % 20 == 10) kugel(x, 0, 2);
            if (x.sp[0].z == SZ::Kegeln) bis = t;
        });
        PRUEFE(z[EA::KnKegelt] == 1 && z[EA::KnZusammen] == 1);
        PRUEFE(frueh ? bis < 66 : bis > 190 && bis < 215);
        PRUEFE(x.sp[0].leben >= leben - 2 * 3 * 4);
        if (!frueh) PRUEFE(z[EA::KnKegel] >= 1);
        PRUEFE(x.sp[0].energie < 100);
        (void)g;
    }
    puts("Kopf bleibt auf dem Platz, auch wenn er ständig gegen den Rand rollt");
    {
        auto x = neu({4, -1, -1, -1});
        stelle(x, 0, {FELD_X - 2, FELD_Z - 2}, {1, 0});
        x.sp[0].energie = 100;
        bool drin = true;
        lauf(x, 260, [&](int t, auto& e) { e[0].spezial = t < 3, e[0].weg = {1, 1}, drin &= x.begehbar(x.sp[0].pos, .2f); });
        PRUEFE(drin && x.sp[0].z == SZ::Frei);
    }
    puts("Kegeln: der Körper lockt, ZL beendet nur, Wurzeln halten den Kopf nicht, kurzes Kegeln schützt kaum");
    {
        auto x = neu({4, -1, -1, -1});
        stelle(x, 0, {-6, 0}, {1, 0}), x.sp[0].energie = 100;
        const int a = setze(x, Art::Knochling, {-6, 4});
        x.ge[a].leben = x.ge[a].maxLeben = 80;
        lauf(x, 150, [&](int t, auto& e) { e[0].spezial = t < 3, e[0].weg = {1, 0}; });
        PRUEFE(x.sp[0].z == SZ::Kegeln && laenge(x.ge[a].pos - x.sp[0].ziel) < 1.8f && laenge(x.ge[a].pos - V2{-6, 0}) < 1.8f);
        lauf(x, 6, [&](int t, auto& e) { e[0].abwehr = t < 3; });
        PRUEFE(x.sp[0].z == SZ::Frei);
        auto y = neu({4, -1, -1, -1});
        stelle(y, 0, {0, 0}, {1, 0}), y.sp[0].energie = 100, y.sp[0].fest = 180;
        lauf(y, 240, [&](int t, auto& e) { e[0].spezial = t < 3; });
        PRUEFE(y.sp[0].fest <= 0 && y.sp[0].z == SZ::Frei);
        auto k = neu({4, -1, -1, -1});
        lerne(k, 0, KEGLER), stelle(k, 0, {0, 0}, {1, 0});
        int frei = 0;
        lauf(k, 400, [&](int t, auto& e) { e[0].angriff = t % 70 < 60, frei += t > 100 && k.sp[0].schutz <= 0; });
        PRUEFE(frei > 100);  // wer nur lädt und rollt, ist den größeren Teil der Zeit zu treffen
        printf("  ungeschützt %d von 300\n", frei);
    }
    puts("Haufen: lockt Gegner vom Freund weg, tut nicht weh, schubst beim Aufspringen");
    for (int wahl : {-1, int(SCHELM)}) {
        auto x = neu({4, 1, -1, -1});
        if (wahl >= 0) lerne(x, 0, wahl);
        stelle(x, 0, {0, 0}, {0, 1}), stelle(x, 1, {5, 0}, {0, 1});
        const int a = setze(x, Art::Knochling, {3.2f, 0});  // steht näher am Magier
        x.ge[a].leben = x.ge[a].maxLeben = 80;
        const int leben = x.sp[0].leben, freund = x.sp[1].leben;
        auto z = lauf(x, 130, [&](int, auto& e) { e[0].abwehr = true; });
        PRUEFE(x.sp[0].z == SZ::Haufen && laenge(x.ge[a].pos - x.sp[0].pos) < 2.2f);
        PRUEFE(x.sp[0].leben == leben && x.sp[1].leben == freund);
        z = lauf(x, 60, [&](int, auto& e) { e[0].abwehr = true; });
        PRUEFE(z[EA::KnSpringt] == 1 && x.ge[a].leben < 80);  // länger als 2,5 Sekunden geht nicht
        PRUEFE(x.sp[0].abwehrPause > 100);
        if (wahl >= 0) PRUEFE(x.ge[a].z == GZ::Betaeubt);
        z = lauf(x, 30, [&](int t, auto& e) { e[0].abwehr = t % 6 < 3; });
        PRUEFE(x.sp[0].z != SZ::Haufen);
    }
    puts("Fällt er um, steht er einmal wieder auf. Auf Hardcore nicht");
    for (Stufe st : {Stufe::Leicht, Stufe::Schwer, Stufe::Hardcore}) {
        auto x = neu({4, 0, -1, -1}, st);
        auto& p = x.sp[0];
        p.leben = 1, p.schutz = 0, p.maxLeben = 11;
        auto umhauen = [&] {
            for (int k = 0; k < 40 && p.z != SZ::Blase && p.z != SZ::Haufen; k++) p.leben = 1, p.schutz = 0, kugel(x, 0, 6), ruhig(x, 1);
        };
        umhauen();
        if (st == Stufe::Hardcore) {
            PRUEFE(p.z == SZ::Blase);
            continue;
        }
        PRUEFE(p.z == SZ::Haufen && p.voll && x.lockt(0) == 0);
        auto z = ruhig(x, 130);
        PRUEFE(z[EA::KnSpringt] == 1 && p.z == SZ::Frei && p.leben >= 2);
        umhauen();
        PRUEFE(p.z == SZ::Blase);
    }
    puts("Graben");
    {
        auto halte = [](int bis, bool stick = true) { return [bis, stick](int t, std::array<Eingabe, 4>& e) { e[0].renn = t < bis; if (stick) e[0].weg = {1, 0}; }; };
        for (int lang : {2, 30, 200}) {  // kurz tippen, halten, viel zu lange halten
            Welt x = neu({4, -1, -1, -1});
            auto& p = x.sp[0];
            p.pos = {-6, 0}, p.blick = {1, 0};
            const int nah = setze(x, Art::Krieger, {-6 + 1.f, 0});
            x.ge[nah].leben = 300;  // unter ihm geht es durch
            const V2 ab = p.pos;
            int unten_ = 0, auf = 0;
            float weit = 0;
            bool heil = true;
            const int voll = p.leben;
            for (int t = 0; t < 110; t++) {
                std::array<Eingabe, 4> e{};
                halte(lang)(t, e);
                if (weit > 0) e[0].weg = {};
                x.tick(e);
                unten_ += p.graebt > 0;
                heil &= p.leben == voll;
                for (auto& q : x.ereignisse)
                    if (q.art == EA::KnGraebt && q.nach.x > 2.5f) auf++, weit = laenge(p.pos - ab);
            }
            printf("  %3d Takte R: %2d Takte unten, %.1f m weit\n", lang, unten_, weit);
            PRUEFE(auf == 1 && heil && p.graebt == 0 && p.z == SZ::Frei && p.y == 0);
            PRUEFE(unten_ >= 18 && unten_ <= 54);
            PRUEFE(lang > 100 ? weit > 6 && weit < 8.5f : lang < 10 ? weit > 1.8f && weit < 3.6f : weit > 3);
            PRUEFE(p.grabPause > 0);
        }
        {  // Umkreisschaden beim Auftauchen, Druckwelle beim Eintauchen, dann Pause: R ist wieder die Rolle
            Welt x = neu({4, -1, -1, -1});
            auto& p = x.sp[0];
            p.pos = {-6, 0}, p.blick = {1, 0};
            const int a = setze(x, Art::Krieger, {-6, 1.3f});
            x.ge[a].leben = 300;
            const int vor = x.ge[a].leben;
            auto zweimal = [](int t, auto& e) { e[0].hoch = t < 8 || (t > 11 && t < 16); };
            lauf(x, 16, zweimal);
            PRUEFE(p.z == SZ::Luft && p.luft == 2 && p.y > .4f);
            auto z = lauf(x, 18, [](int t, auto& e) { e[0].renn = t < 2; });
            const int welle = x.ge[a].leben;
            PRUEFE(z[EA::KnGraebt] >= 3 && z[EA::Luftsprint] == 0 && p.graebt > 0 && welle < vor);
            x.ge[a].schub = {};
            for (int t = 0; t < 60 && p.graebt; t++) x.ge[a].pos = p.pos + V2{0, 1.4f}, lauf(x, 1, [](int, auto&) {});
            PRUEFE(x.ge[a].leben < welle && p.graebt == 0);
            p.pos = {0, -4};
            z = lauf(x, 30, [](int t, auto& e) { e[0].renn = t < 2; });
            PRUEFE(z[EA::Rolle] == 1 && z[EA::KnGraebt] == 0);
            z = lauf(x, 60, [](int t, auto& e) { e[0].hoch = t < 8, e[0].renn = t > 9 && t < 12; });
            PRUEFE(z[EA::Luftsprint] == 1 && z[EA::KnGraebt] == 0);  // einmal B, dann R: der Luftsprint wie bei allen
            lauf(x, 16, zweimal);
            PRUEFE(p.luft == 2 && p.grabPause > 0);
            z = lauf(x, 60, [](int t, auto& e) { e[0].renn = t < 2; });
            PRUEFE(z[EA::Luftsprint] == 0 && z[EA::KnGraebt] >= 4 && p.graebt == 0);  // zweimal B, dann R: kopfüber hinein, auch in der Pause
            lauf(x, 180, [](int, auto&) {});
            z = lauf(x, 60, [](int t, auto& e) { e[0].hoch = t < 8, e[0].renn = t > 9 && t < 12; });
            PRUEFE(z[EA::Luftsprint] == 1 && z[EA::KnGraebt] == 0 && p.grabPause == 0);  // auch ohne Pause saust er nach einem B immer
            lauf(x, 16, [](int t, auto& e) { e[0].hoch = t < 8, e[0].renn = t > 9 && t < 12; });
            z = lauf(x, 60, [](int t, auto& e) { e[0].hoch = t < 3, e[0].renn = t > 4 && t < 7; });
            PRUEFE(z[EA::KnGraebt] >= 4 && p.graebt == 0);  // B, R, B, R: erst sausen, dann hinein
            lauf(x, 200, [](int, auto&) {});
            z = lauf(x, 30, [](int t, auto& e) { e[0].renn = t < 2; });
            PRUEFE(z[EA::KnGraebt] == 2 && z[EA::Rolle] == 0);
        }
        {  // Dauerfeuer auf R: höchstens ein Drittel der Zeit unter der Erde. X wartet, bis er draußen ist
            Welt x = neu({4, -1, -1, -1});
            int n = 0;
            for (int t = 0; t < 1200; t++) {
                std::array<Eingabe, 4> e{};
                e[0].renn = t % 60 < 58, e[0].weg = {t / 60 % 2 ? 1.f : -1.f, 0};
                x.tick(e), n += x.sp[0].graebt > 0;
            }
            printf("  Dauerfeuer: %d von 1200 Takten unten\n", n);
            PRUEFE(n > 100 && n < 400);
            Welt q = neu({4, -1, -1, -1});  // A unter der Erde: springt gleich heraus und wirft
            const auto z = lauf(q, 40, [](int t, auto& e) { e[0].renn = t < 40, e[0].angriff = t >= 12 && t < 15; });
            PRUEFE(z[EA::KnGraebt] == 2 && z[EA::KnWirft] == 1);
            for (int h : {0, 1, 2, 3}) {  // die anderen graben nie
                Welt y = neu({h, -1, -1, -1});
                PRUEFE(lauf(y, 120, [](int t, auto& e) { e[0].renn = t % 20 < 3; })[EA::KnGraebt] == 0);
            }
        }
    }
    puts("Computerspieler benutzt alles");
    {
        std::array<int, 4> n{};
        for (int wahl = 0; wahl < 3; wahl++) {
            Welt x;
            x.starte(w, Stufe::Mittel, {4, -1, -1, -1}, 11);
            lerne(x, 0, wahl);
            for (int t = 0; t < 90 * TAKT && !x.verloren && !x.gewonnen; t++) {
                std::array<Eingabe, 4> e{};
                e[0] = computerspieler(x, 0, .8f);
                x.tick(e);
                for (auto& q : x.ereignisse) n[0] += q.art == EA::KnWirft, n[1] += q.art == EA::KnKegelt && q.nach.x == 0, n[2] += q.art == EA::KnSpringt, n[3] += q.art == EA::KnKegel;
            }
        }
        printf("  %d Würfe, %d-mal Kegeln, %d-mal Haufen, %d umgeworfen\n", n[0], n[1], n[2], n[3]);
        PRUEFE(n[0] > 40 && n[1] >= 2 && n[2] >= 2 && n[3] >= 6);
    }
    printf("%d Prüfungen, %d Fehler\n", anzahl, fehler);
    return fehler ? 1 : 0;
}
