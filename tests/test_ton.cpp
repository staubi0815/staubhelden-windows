// Prüft Klänge und Musik ohne Lautsprecher. Mit einem Ordner als Aufruf werden zusätzlich WAV-Dateien geschrieben.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
#include "../src/ton/ton.h"
using namespace ton;
static int geprueft = 0, falsch = 0;
#define OK(b, ...) \
    (geprueft++, (b) ? 0 : (falsch++, printf("FEHLER Zeile %d: ", __LINE__), printf(__VA_ARGS__), puts("")))
static std::string ordner;
static void wav(const std::string& n, const std::vector<float>& d) {
    if (ordner.empty()) return;
    std::ofstream f(ordner + "/" + n + ".wav", std::ios::binary);
    auto w = [&](auto x) { f.write(reinterpret_cast<const char*>(&x), sizeof x); };
    int b = int(d.size()) * 2;
    f << "RIFF", w(36 + b), f << "WAVEfmt ", w(16), w(short(1)), w(short(2)), w(48000), w(192000), w(short(4)),
        w(short(16)), f << "data", w(b);
    for (float x : d) w(short(std::lround(std::fmax(-1.f, std::fmin(1.f, x)) * 32767)));
}
struct Mass {
    float spitze = 0, laut = 0, gleich = 0, sprung = 0;
};
static Mass miss(const std::vector<float>& d) {
    Mass m;
    double q = 0, s = 0;
    for (size_t i = 0; i < d.size(); i++) {
        m.spitze = std::fmax(m.spitze, std::fabs(d[i]));
        if (!std::isfinite(d[i])) m.spitze = 99;
        q += d[i] * d[i], s += d[i];
        if (i > 1) m.sprung = std::fmax(m.sprung, std::fabs(d[i] - d[i - 2]));
    }
    m.laut = 20 * std::log10(std::sqrt(q / d.size()) + 1e-9);
    m.gleich = float(s / d.size());
    return m;
}
static std::vector<float> nimm(float sek) {
    std::vector<float> d(size_t(sek * 48000) * 2);
    for (size_t i = 0; i < d.size(); i += 2048) mische(d.data() + i, int(std::min<size_t>(2048, d.size() - i)) / 2);
    return d;
}
int main(int c, char** v) {
    if (c > 1) ordner = v[1];
    std::ifstream f("data/musik.json");
    std::stringstream t;
    t << f.rdbuf();
    std::ifstream bf("assets/fertig/instrumente.bin", std::ios::binary);
    const std::string band((std::istreambuf_iterator<char>(bf)), {});
    auto a = std::chrono::steady_clock::now();
    start(t.str(), band);
    double bau = std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count();
    if (!ordner.empty()) puts("Klang            Sekunden  Spitze  dB");
    for (int k = 0; k < int(K::Zahl); k++) {
        auto& p = probe(K(k));
        OK(p.size() > 1000 && p.size() < 48000 * 6, "%s: Länge %zu", name(K(k)), p.size());
        spiel(K(k));
        auto d = nimm(p.size() / 48000.f + 1.2f);
        auto m = miss(d);
        if (!ordner.empty()) printf("%-16s %6.2f    %.2f  %5.1f\n", name(K(k)), p.size() / 48000.f, m.spitze, m.laut);
        OK(m.spitze > .1f && m.spitze < .95f, "%s: Spitze %.2f", name(K(k)), m.spitze);
        OK(std::fabs(m.gleich) < .004f, "%s: Gleichanteil %.4f", name(K(k)), m.gleich);
        OK(std::abs(p.front()) < 300 && std::abs(p.back()) < 300, "%s: knackt am Rand", name(K(k)));
        wav(std::string("klang-") + name(K(k)), d);
        nimm(1.5f);
    }
    auto stille = miss(nimm(1));
    OK(stille.spitze < .002f, "nach allen Klängen nicht still: %.4f", stille.spitze);
    musik(M::Schlaflied);
    OK(dauer(M::Schlaflied) > 45, "Schlaflied zu kurz");
    auto s = nimm(dauer(M::Schlaflied) + 4);  // samt Übergang in die Wiederholung
    auto ms = miss(s);
    printf("Schlaflied %.0f s, Spitze %.2f, %.1f dB\n", dauer(M::Schlaflied), ms.spitze, ms.laut);
    OK(ms.spitze > .15f && ms.spitze < .8f && ms.laut > -32 && ms.laut < -16, "Schlaflied: Pegel");
    wav("musik-schlaflied", s);
    musik(M::Aus, true);
    s = nimm(7);
    wav("musik-ausgeleiert", s);
    OK(miss({s.end() - 48000, s.end()}).spitze < .01f, "Spieluhr bleibt nicht stehen");
    musik(M::Schlaflied);  // mitten im Ausblenden zurück zum selben Lied: muss wieder voll da sein
    nimm(3);
    float voll = miss(nimm(6)).laut;
    musik(M::Aus);
    nimm(.55f);
    musik(M::Schlaflied);
    nimm(2);
    float danach = miss(nimm(6)).laut;
    OK(std::fabs(voll - danach) < 5, "Lied bleibt nach abgebrochenem Ausblenden leise: %.1f statt %.1f dB", danach,
       voll);
    musik(M::Weg);
    s = nimm(dauer(M::Weg) + 4);
    auto mw = miss(s);
    printf("Weg %.0f s, Spitze %.2f, %.1f dB\n", dauer(M::Weg), mw.spitze, mw.laut);
    OK(mw.spitze > .2f && mw.spitze < .85f && mw.laut > -30 && mw.laut < -14, "Weg: Pegel");
    wav("musik-weg", s);
    kampf(true);
    nimm(2);
    s = nimm(40);
    auto mk = miss(s);
    printf("Kampf, Spitze %.2f, %.1f dB\n", mk.spitze, mk.laut);
    OK(mk.spitze < .9f && mk.laut > mw.laut + .5f, "Kampf klingt nicht dichter als der Weg");
    wav("musik-kampf", s);
    kampf(false);
    musik(M::Nacht);
    nimm(3);
    s = nimm(dauer(M::Nacht));
    auto mn = miss(s);
    printf("Nacht %.0f s, Spitze %.2f, %.1f dB\n", dauer(M::Nacht), mn.spitze, mn.laut);
    OK(dauer(M::Nacht) > 90, "Nachtlied zu kurz");
    OK(mn.spitze > .2f && mn.spitze < .85f && std::fabs(mn.laut - mw.laut) < 4, "Nacht: Pegel");
    wav("musik-nacht", s);
    musik(M::Wald);
    nimm(1);
    s = nimm(dauer(M::Wald));
    auto mwa = miss(s);
    printf("Wald %.0f s, Spitze %.2f, %.1f dB\n", dauer(M::Wald), mwa.spitze, mwa.laut);
    OK(dauer(M::Wald) > 90, "Waldlied zu kurz");
    wav("musik-wald", s);
    OK(std::fabs(mwa.laut - mn.laut) < 4, "Waldlied deutlich lauter oder leiser als das Nachtlied");
    // Jedes Level hat sein eigenes Lied. Im Kampf wird es lauter und schneller, mit vielen Gegnern noch voller
    const char* LV[] = {"weg", "nacht", "apfel",  "karren", "schleim", "wald",       "fahnen",    "suche",
                        "tor", "riese", "schnee", "burg", "arena",  "boss",    "bosskoenig", "bossriese", "bossyeti", "turnier", "bossritter", "strand", "glut", "wueste", "hoehle", "wolken", "donner", "hagel", "vogelzug", "auge", "nimbus", "still"};
    for (const char* n : LV) {
        const M m = liedVon(n);
        OK(m != M::Aus, "%s: dieses Lied gibt es nicht", n);
        kampf(false), musik(m), nimm(2);
        auto a1 = nimm(30);
        kampf(true, 0), nimm(2);
        auto a2 = nimm(30);
        kampf(true, 1), nimm(3);
        auto a3 = nimm(30);
        auto w1 = miss(a1), w2 = miss(a2), w3 = miss(a3);
        printf("%-10s %4.0f s  Weg %.1f  Kampf %.1f  heiß %.1f dB, Spitze %.2f\n", n, dauer(m), w1.laut, w2.laut,
               w3.laut, w3.spitze);
        OK(dauer(m) > 55, "%s: zu kurz", n);
        OK(w1.laut > -25 && w1.laut < -18.5f, "%s: Pegel unterwegs", n);
        OK(w2.laut > w1.laut + 1.5f && w2.laut < -15, "%s: Pegel im Kampf", n);
        OK(w3.laut > w2.laut + .3f && w3.spitze < .97f, "%s: Pegel mit vielen Gegnern", n);
        a1.insert(a1.end(), a2.begin(), a2.end()), a1.insert(a1.end(), a3.begin(), a3.end());
        wav(std::string("lied-") + n, a1);
    }
    kampf(false);
    {  // im Finale kommt mit jedem Klangstein eine Gruppe dazu
        musik(M::Orchester), orchester(0), nimm(2);
        std::vector<float> ganz;
        float vorher = -99, leer = 0;
        for (int n = 0; n <= 6; n++) {
            orchester(n), nimm(2);
            auto d = nimm(17);
            auto o = miss(d);
            printf("Orchester %d: %.1f dB, Spitze %.2f\n", n, o.laut, o.spitze);
            OK(o.laut > vorher - .2f && o.spitze < .97f, "Orchester mit %d Gruppen leiser als vorher", n);  // eine Rassel macht kaum lauter
            leer = n ? leer : o.laut, vorher = o.laut, ganz.insert(ganz.end(), d.begin(), d.end());
        }
        OK(vorher > -20 && vorher < -12 && vorher > leer + 2, "Orchester: Pegel");
        wav("lied-orchester", ganz), orchester(0);
    }
    // Die Spieluhr noch einmal aufziehen, während sie ausleiert: beginnt wieder beim ersten Teil
    musik(M::Lied), vonVorn(), nimm(dauer(M::Lied) * .1f);
    musik(M::Dorf, true), nimm(1);
    musik(M::Lied), vonVorn();
    auto zweimal = nimm(4);
    musik(M::Aus), nimm(4), musik(M::Lied);
    auto erstes = nimm(4);
    double gleich = 0, alles = 0;
    for (size_t i = 0; i < erstes.size(); i++)
        gleich += double(erstes[i]) * zweimal[i], alles += double(erstes[i]) * erstes[i];
    OK(gleich / alles > .7, "Spieluhr beginnt nach dem Ausleiern nicht von vorn: %.2f", gleich / alles);
    musik(M::Dorf);
    nimm(1);
    s = nimm(dauer(M::Dorf));
    auto md = miss(s);
    printf("Dorf %.0f s, Spitze %.2f, %.1f dB\n", dauer(M::Dorf), md.spitze, md.laut);
    OK(dauer(M::Dorf) > 60 && std::fabs(md.laut - mw.laut) < 4, "Dorflied: Länge oder Pegel");
    wav("musik-dorf", s);
    for (M m : {M::Lied, M::Lied2}) {
        musik(m);
        nimm(1);
        const float teil = dauer(m) / LIEDTEILE;
        OK(teil > 4 && teil < 20, "Ein Teil des Spieluhrliedes ist zu kurz oder zu lang");
        s.clear();
        for (int i = 0; i < LIEDTEILE; i++) {  // in jedem Teil ist etwas zu hören
            auto d = nimm(teil);
            OK(miss(d).laut > mw.laut - 9, "Spieluhrlied: ein Teil ist zu leise");
            s.insert(s.end(), d.begin(), d.end());
        }
        auto ml = miss(s);
        printf("Spieluhrlied %.0f s, Spitze %.2f, %.1f dB\n", dauer(m), ml.spitze, ml.laut);
        OK(ml.spitze < .85f && std::fabs(ml.laut - md.laut) < 5, "Spieluhrlied: Pegel");
        wav(m == M::Lied ? "musik-lied" : "musik-glockenlied", s);
    }
    musik(M::Boss);
    kampf(true);
    nimm(3);
    s = nimm(dauer(M::Boss));
    auto mb = miss(s);
    printf("Boss %.0f s, Spitze %.2f, %.1f dB\n", dauer(M::Boss), mb.spitze, mb.laut);
    OK(dauer(M::Boss) > 60, "Bosslied zu kurz");
    OK(mb.spitze > .2f && mb.spitze < .9f && std::fabs(mb.laut - mk.laut) < 4, "Boss: Pegel");
    wav("musik-boss", s);
    kampf(true);
    // Volles Getümmel: vier Helden, viele Gegner
    s.clear();
    unsigned z = 5;
    a = std::chrono::steady_clock::now();
    for (int i = 0; i < 60 * 15; i++) {
        const K L[] = {K::Schwung, K::Treffer,   K::Treffer, K::Staub, K::Schuss, K::Zauber,
                       K::Block,   K::Explosion, K::Kombi,   K::Wucht, K::Schmerz};
        for (int n = 0; n < 2; n++) {
            z = z * 1103515245 + 12345;
            if ((z >> 16) % 6 == 0)
                spiel(L[(z >> 20) % std::size(L)], .9f, ((z >> 8) % 100) / 50.f - 1, .94f + ((z >> 12) % 100) * .0012f);
        }
        auto d = nimm(1 / 60.f);
        s.insert(s.end(), d.begin(), d.end());
    }
    double rechnen = std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count() / 15;
    auto mg = miss(s);
    printf("Getümmel, Spitze %.2f, %.1f dB. Aufbau %.2f s, Mischen %.1f %% eines Kerns\n", mg.spitze, mg.laut, bau,
           rechnen * 100);
    OK(mg.spitze < .985f && mg.laut < -8, "Getümmel übersteuert");
    wav("getuemmel", s);
    kampf(false);
    musikAn(false);
    nimm(3);
    OK(miss(nimm(1)).spitze < .01f, "Musik aus ist nicht still");
    spiel(K::Treffer);
    OK(miss(nimm(.3f)).spitze > .1f, "ohne Musik fehlen auch die Klänge");
    for (
        const char* q :
        {R"({"stile":STIL,"schlaflied":{"tempo":80,"takt":6,"stil":"wiege","stimme":"spieluhr","folge":"A","teile":{"A":{"melodie":"c5.5 |","akkorde":"C"}}}})",
         R"({"stile":STIL,"schlaflied":{"tempo":80,"takt":6,"stil":"wiege","stimme":"spieluhr","folge":"A","teile":{"A":{"melodie":"h5.6 |","akkorde":"C"}}}})"}) {
        bool klar = false;
        try {
            std::string noten = q;
            noten.replace(noten.find("STIL"), 4, R"({"wiege":{"takt":6,"spuren":[]}})");
            start(noten, band);
        } catch (const std::exception& e) {
            klar = std::string(e.what()).find("Schlaflied, Teil A") == 0;
        }
        OK(klar, "falsche Noten werden nicht klar gemeldet");
    }
    printf("Ton: %d Prüfungen, %d Fehler\n", geprueft, falsch);
    return falsch ? 1 : 0;
}
