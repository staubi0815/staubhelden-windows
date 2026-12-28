#include "ton.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include "json.hpp"
namespace ton {
constexpr int HZ = 48000;
constexpr float PI2 = 6.2831853f;
using Probe = std::vector<short>;
static uint32_t saat = 77;
static float zf() { return saat = saat * 1664525u + 1013904223u, float(saat >> 8) / 16777216.f; }
static float freq(float midi) { return 440 * std::pow(2.f, (midi - 69) / 12); }

// --- Klänge bauen: Töne, Rauschen und Glocken übereinanderlegen
struct Bau {
    std::vector<float> d;
    float& an(int i) {
        if (i >= int(d.size())) d.resize(i + 1);
        return d[i];
    }
    // Ton von f0 nach f1. form 0 Sinus, 1 weich mit Obertönen, 2 rau. an: Einschwingzeit
    Bau& tonn(float ab, float dauer, float f0, float f1, float laut, int form = 0, float an_ = .004f,
              float zittern = 0) {
        float ph = 0;
        int n = int(dauer * HZ), o = int(ab * HZ);
        for (int i = 0; i < n; i++) {
            float q = float(i) / n, t = float(i) / HZ,
                  f = f0 * std::pow(f1 / f0, q) * (1 + zittern * std::sin(PI2 * 9 * t));
            ph += f / HZ;
            float s = std::sin(PI2 * ph);
            if (form >= 1) s += .28f * std::sin(PI2 * 2 * ph) + .16f * std::sin(PI2 * 3 * ph);
            if (form >= 2)
                s += .2f * std::sin(PI2 * 4 * ph) + .2f * std::sin(PI2 * 5 * ph) + .14f * std::sin(PI2 * 7 * ph);
            an(o + i) += s * laut * std::min(1.f, t / an_) * (1 - q) * (1 - q);
        }
        return *this;
    }
    // Rauschen durch ein wanderndes Filter. spitze: wann es am lautesten ist (0 bis 1)
    Bau& rausch(float ab, float dauer, float f0, float f1, float enge, float laut, float spitze = .02f) {
        float tief = 0, band = 0;
        int n = int(dauer * HZ), o = int(ab * HZ);
        for (int i = 0; i < n; i++) {
            float q = float(i) / n, f = 2 * std::sin(PI2 * .5f * std::min(9000.f, f0 * std::pow(f1 / f0, q)) / HZ);
            float hoch = zf() * 2 - 1 - tief - enge * band;
            band += f * hoch;
            tief += f * band;
            float h = q < spitze ? q / spitze : 1 - (q - spitze) / (1 - spitze);
            an(o + i) += band * laut * h * h * std::sqrt(enge);
        }
        return *this;
    }
    // Zunge einer Spieluhr: Grundton, Schimmer daneben, kurze hohe Teiltöne beim Anzupfen
    Bau& glocke(float ab, float midi, float laut, float lang = 1) {
        float f = freq(midi), t60 = lang * .95f * std::pow(523 / f, .55f);
        const float v[6] = {1, 1.0025f, 2.003f, 3.01f, 6.27f, 9.1f}, l[6] = {.72f, .28f, .16f, .10f, .10f, .03f},
                    z[6] = {1, .8f, .5f, .3f, .1f, .05f};
        int n = int(std::min(2.6f, t60 * 4.6f) * HZ), o = int(ab * HZ);
        an(o + n);
        for (int k = 0; k < 6; k++) {
            if (f * v[k] > 17000) continue;
            float w = PI2 * f * v[k] / HZ, r = std::exp(-1.f / (t60 * z[k] * HZ)), c = std::cos(w) * r,
                  s = std::sin(w) * r, x = 1, y = 0;
            for (int i = 0; i < n; i++) {
                float an_ = std::min(1.f, i / 70.f), aus = std::min(1.f, (n - i) / 1500.f);
                d[o + i] += y * laut * l[k] * an_ * aus;
                float nx = x * c - y * s;
                y = x * s + y * c;
                x = nx;
            }
        }
        return *this;
    }
    Bau& glocken(float ab, float abstand, std::initializer_list<int> m, float laut, float lang = .6f) {
        for (int k : m) glocke(ab, float(k), laut, lang), ab += abstand;
        return *this;
    }
    // Auf eine feste Spitze bringen, Gleichanteil weg, Enden weich
    Probe fertig(float spitze) {
        float g = 0, m = 0, w = 0;
        for (float& x : d) w += .0012f * (x - w), x -= w;  // sehr tiefe Anteile helfen auf kleinen Lautsprechern nicht
        int n = int(d.size());
        for (int i = 0; i < n; i++) d[i] *= std::min(1.f, (n - 1 - i) / 480.f) * std::min(1.f, i / 24.f);
        for (float x : d) m = std::max(m, std::fabs(x));
        g = m > 0 ? spitze / m : 0;
        Probe p(d.size());
        for (int i = 0; i < n; i++) p[i] = short(std::lround(d[i] * g * 32000));
        return p;
    }
};
static const char* NAMEN[] = {
    "schwung",   "schwung-gross", "treffer",    "wucht",     "staub",    "haufen",     "block",     "perfekter-block",
    "schmerz",   "blase",         "befreit",    "heilung",   "schuss",   "zauber",     "entsteht",  "welle",
    "neustart",  "teleport",      "bereit",     "leer",      "wechsel",  "kette",      "explosion", "gefroren",
    "splittern", "brand",         "netz",       "stoss",     "ring",     "rolle",      "aufstieg",  "gewaehlt",
    "kombi",     "voll",          "kuppel",     "anvisiert", "platz",    "platz-frei", "truhe",     "stueck",
    "herz",      "klangkiste",    "saft",       "platte",    "tor",      "geholt",     "tick",      "knopf",
    "blatt",     "niesen",        "klappern",   "sieg",      "motiv",    "frage",      "laterne",   "wind",
    "brummen",   "knarren",       "rums",       "schwindel", "wandel",   "erloest",    "plopp",     "klonk",
    "bluete",    "mampf",         "platsch",    "blubber",   "rascheln", "geklaut",    "gerettet",  "krone",
    "glocke",    "gefunden",      "fahne-hoch", "daheim",    "ruf",      "tor-schlag", "tor-heil",  "tor-bricht",
    "eimer",     "wurzel",        "fest",       "los",       "trommel",  "trommeln",   "kick",      "puff",
    "fell",      "fell-gross",    "pfahl",      "donner",    "sog",      "mut",        "eule",      "knack",
    "quak",      "robbe",         "pluff",      "rutsch",    "schelle",  "sturm",      "fauchen",   "pfft",
    "pust",      "tauen",         "knirsch",    "kichern",   "troete",   "klangstab",  "bimm",      "krug-bricht", "holz-bricht", "sternchen",
    "hopp",      "tapp", "pfiff", "pfeife", "miau", "muh", "maeh", "wuff", "schnarch", "richtig", "daneben", "schild-auf", "kling", "puuuh"};
static_assert(std::size(NAMEN) == size_t(K::Zahl));
const char* name(K k) { return NAMEN[int(k)]; }

static Probe baue(K k) {
    Bau b;
    switch (k) {
        case K::Schwung:
            return b.rausch(0, .17f, 700, 2300, .5f, 1, .45f).fertig(.34f);
        case K::SchwungGross:
            return b.rausch(0, .30f, 350, 1700, .45f, 1, .5f).rausch(.05f, .22f, 1400, 3000, .6f, .4f, .5f).fertig(.5f);
        case K::Treffer:
            return b.tonn(0, .13f, 230, 85, 1, 1).rausch(0, .07f, 1900, 700, .8f, .7f).fertig(.62f);
        case K::Wucht:
            return b.tonn(0, .28f, 170, 52, 1, 1)
                .rausch(0, .16f, 1200, 260, .8f, .8f)
                .tonn(.01f, .1f, 420, 150, .3f, 1)
                .fertig(.8f);
        case K::Staub:
            return b.rausch(0, .42f, 1500, 280, 1, 1, .08f).glocken(.07f, .05f, {84, 88, 91}, .10f, .25f).fertig(.5f);
        case K::Haufen:
            return b.rausch(0, .5f, 1100, 220, 1, 1, .06f)
                .tonn(0, .12f, 190, 90, .35f)
                .glocken(.10f, .06f, {79, 84}, .12f, .3f)
                .fertig(.6f);
        case K::KrugBricht:  // Ton klirrt, ein paar Scherben hüpfen nach
            return b.rausch(0, .07f, 3600, 1500, .9f, .6f)
                .tonn(0, .06f, 520, 240, .6f, 1)
                .glocken(.02f, .035f, {93, 88, 96, 90}, .16f, .12f)
                .rausch(.09f, .05f, 4200, 2600, .3f, .5f)
                .rausch(.17f, .04f, 4600, 3000, .2f, .5f)
                .fertig(.6f);
        case K::HolzBricht:
            return b.tonn(0, .1f, 260, 110, 1, 1)
                .rausch(0, .06f, 1700, 700, .9f, .8f)
                .tonn(.05f, .05f, 640, 420, .4f, 1)
                .tonn(.11f, .04f, 560, 380, .3f, 1)
                .tonn(.18f, .04f, 720, 460, .2f, 1)
                .fertig(.6f);
        case K::Sternchen:
            return b.glocken(0, .055f, {84, 88, 91, 96}, .3f, .4f).fertig(.5f);
        case K::Hopp:  // kurzer Schwung nach oben
            return b.tonn(0, .13f, 300, 640, .8f, 1).rausch(0, .1f, 900, 2400, .25f, .8f, .3f).fertig(.42f);
        case K::Tapp:
            return b.tonn(0, .07f, 170, 80, 1, 1).rausch(0, .05f, 900, 400, .6f, .7f).fertig(.42f);
        case K::Block:
            return b.glocke(0, 71, .5f, .10f)
                .glocke(0, 78.4f, .4f, .08f)
                .tonn(0, .07f, 320, 170, .7f, 1)
                .rausch(0, .03f, 3200, 2000, .7f, .5f)
                .fertig(.55f);
        case K::PerfekterBlock:
            return b.glocke(0, 83, .7f, .5f)
                .glocke(.0f, 90, .5f, .4f)
                .glocke(.05f, 95, .4f, .4f)
                .tonn(0, .07f, 380, 170, .5f, 1)
                .fertig(.6f);
        case K::Schmerz:
            return b.tonn(0, .2f, 400, 235, 1, 1, .008f, .02f).rausch(0, .05f, 900, 500, 1, .3f).fertig(.42f);
        case K::Blase:
            return b.tonn(0, .4f, 240, 700, 1, 0, .02f, .06f)
                .tonn(.12f, .34f, 330, 980, .5f, 0, .02f, .05f)
                .tonn(.36f, .10f, 900, 1500, .5f)
                .fertig(.5f);
        case K::Befreit:
            return b.tonn(0, .05f, 500, 1700, 1)
                .rausch(0, .06f, 2600, 1200, .7f, .5f)
                .glocken(.05f, .075f, {72, 76, 79, 84, 88}, .55f, .7f)
                .fertig(.66f);
        case K::Heilung:
            return b.glocken(0, .07f, {76, 79, 84}, .6f, .7f).tonn(0, .4f, 523, 784, .15f, 0, .1f).fertig(.42f);
        case K::Schuss:
            return b.tonn(0, .12f, 520, 250, 1, 1, .002f, .03f)
                .rausch(.01f, .16f, 1500, 3800, .5f, .6f, .2f)
                .fertig(.38f);
        case K::Zauber:
            return b.tonn(0, .22f, 620, 1250, .5f, 0, .01f, .03f)
                .rausch(0, .24f, 2200, 5200, .4f, .5f, .3f)
                .glocke(.03f, 91, .22f, .25f)
                .fertig(.38f);
        case K::Entsteht:
            return b.rausch(0, .4f, 260, 900, .9f, 1, .6f).tonn(.05f, .3f, 150, 260, .4f, 1, .1f).fertig(.36f);
        case K::Welle:
            return b.tonn(0, .34f, 150, 92, 1, 1)
                .tonn(.22f, .42f, 150, 84, 1, 1)
                .rausch(0, .06f, 900, 400, 1, .3f)
                .rausch(.22f, .06f, 900, 400, 1, .3f)
                .fertig(.62f);
        case K::Neustart:
            return b.glocken(0, .17f, {76, 72, 67}, .6f, .8f).glocken(.62f, .11f, {67, 72, 76}, .6f, .8f).fertig(.55f);
        case K::Teleport:
            return b.tonn(0, .13f, 480, 1700, .7f, 0, .01f)
                .tonn(.12f, .16f, 1700, 620, .6f, 0, .01f)
                .rausch(0, .26f, 1500, 4800, .4f, .5f, .4f)
                .fertig(.42f);
        case K::Bereit:
            return b.glocken(0, .09f, {84, 91}, .6f, .7f).fertig(.46f);
        case K::Leer:
            return b.tonn(0, .09f, 250, 190, 1, 1).tonn(.11f, .1f, 210, 160, .8f, 1).fertig(.36f);
        case K::Wechsel:
            return b.tonn(0, .035f, 1300, 900, .8f).glocke(.03f, 79, .5f, .25f).fertig(.4f);
        case K::Kette:
            return b.tonn(0, .26f, 1500, 520, .7f, 2, .004f, .10f).rausch(0, .2f, 4600, 2300, .4f, .5f).fertig(.42f);
        case K::Explosion:
            return b.tonn(0, .5f, 125, 42, 1, 1)
                .rausch(0, .6f, 1500, 130, 1, 1.5f, .02f)
                .tonn(0, .12f, 300, 90, .6f, 1)
                .fertig(.88f);
        case K::Gefroren:
            return b.glocken(0, .035f, {96, 91, 98, 93, 100}, .5f, .35f)
                .rausch(0, .25f, 5200, 7400, .3f, .35f, .3f)
                .fertig(.44f);
        case K::Splittern:
            b.rausch(0, .22f, 6000, 3000, .4f, .8f);
            for (int i = 0; i < 11; i++) b.glocke(zf() * .22f, 88 + zf() * 18, .4f, .16f);
            return b.fertig(.55f);
        case K::Brand:
            for (int i = 0; i < 9; i++)
                b.rausch(zf() * .3f, .02f + zf() * .05f, 1000 + zf() * 2400, 700, .5f, .4f + zf() * .6f);
            return b.rausch(0, .4f, 500, 900, 1, .5f, .3f).fertig(.42f);
        case K::Netz:
            return b.tonn(0, .2f, 210, 330, 1, 2, .003f, .12f).rausch(0, .2f, 900, 2300, .6f, .6f, .3f).fertig(.44f);
        case K::Stoss:
            return b.tonn(0, .16f, 260, 80, 1, 1)
                .glocke(0, 66, .35f, .10f)
                .rausch(0, .09f, 1500, 500, .8f, .7f)
                .fertig(.66f);
        case K::Ring:
            return b.rausch(0, .45f, 300, 1500, .8f, 1, .15f).tonn(0, .3f, 130, 70, .7f, 1).fertig(.55f);
        case K::Rolle:
            return b.rausch(0, .12f, 500, 1100, .8f, 1, .5f).rausch(.12f, .16f, 900, 380, .8f, .8f, .3f).fertig(.32f);
        case K::Aufstieg:
            return b.glocken(0, .09f, {72, 76, 79, 84}, .6f, .8f)
                .glocken(.42f, .0f, {76, 79, 84, 88}, .42f, 1.2f)
                .fertig(.68f);
        case K::Gewaehlt:
            return b.glocken(0, .07f, {79, 86}, .6f, .6f).fertig(.5f);
        case K::Kombi:
            return b.glocken(0, .045f, {79, 84, 91}, .6f, .5f).rausch(0, .1f, 3000, 5000, .4f, .3f).fertig(.5f);
        case K::Voll:
            return b.tonn(0, .14f, 700, 1050, .5f, 0, .02f).glocke(.08f, 84, .5f, .4f).fertig(.36f);
        case K::Kuppel:
            return b.tonn(0, .6f, 392, 398, .5f, 1, .12f)
                .tonn(0, .6f, 587, 591, .4f, 0, .12f)
                .glocke(0, 86, .4f, .6f)
                .fertig(.42f);
        case K::Anvisiert:
            return b.tonn(0, .05f, 980, 980, .7f).tonn(.06f, .06f, 1300, 1300, .7f).fertig(.26f);
        case K::Platz:
            for (int i = 0; i < 12; i++) b.tonn(i * .065f, .16f, 135, 85, .35f + i * .055f, 1);
            return b.tonn(.8f, .5f, 125, 55, 1.3f, 1).rausch(.8f, .3f, 1600, 400, 1, .4f).fertig(.72f);
        case K::PlatzFrei:
            return b.rausch(0, 1.5f, 350, 2600, .7f, .9f, .4f)
                .glocken(.25f, .11f, {67, 72, 76, 79, 84, 88}, .55f, 1)
                .fertig(.66f);
        case K::Truhe:
            for (int i = 0; i < 9; i++) b.tonn(.03f * i, .05f, 170 + i * 16, 240 + i * 16, .5f, 2);
            return b.tonn(.3f, .12f, 180, 100, .8f, 1)
                .glocken(.36f, .06f, {79, 84, 88, 91, 96}, .45f, .8f)
                .fertig(.62f);
        case K::Stueck:
            return b.glocken(0, .08f, {84, 88}, .6f, .6f).fertig(.5f);
        case K::Herz:
            return b.glocken(0, .1f, {72, 79, 84, 88}, .6f, .9f).tonn(0, .6f, 262, 330, .2f, 1, .1f).fertig(.58f);
        case K::Klangkiste:
            return b.glocken(0, .19f, {72, 76, 79, 84}, .7f, 1.2f)
                .glocken(.8f, .10f, {88, 86, 84, 91}, .5f, 1.2f)
                .fertig(.66f);
        case K::Saft:
            return b.tonn(0, .07f, 300, 520, .8f)
                .tonn(.09f, .07f, 330, 600, .8f)
                .tonn(.18f, .09f, 360, 700, .8f)
                .glocken(.28f, .06f, {76, 79, 84}, .5f, .7f)
                .fertig(.5f);
        case K::Platte:
            return b.glocke(0, 72, .8f, 1.3f).tonn(0, .06f, 160, 110, .4f, 1).fertig(.62f);
        case K::Tor:
            return b.rausch(0, 1.f, 150, 210, 1, 1.4f, .3f)
                .tonn(.85f, .3f, 110, 55, 1, 1)
                .glocken(1.05f, 0, {60, 67, 72, 76}, .3f, 1.3f)
                .fertig(.72f);
        case K::Geholt:
            return b.tonn(0, .3f, 380, 1100, .6f, 0, .03f).glocke(.24f, 84, .5f, .4f).fertig(.4f);
        case K::Tick:
            return b.tonn(0, .03f, 1500, 1100, .8f).rausch(0, .012f, 4000, 3000, .5f, .5f).fertig(.3f);
        case K::Knopf:
            return b.glocke(0, 84, .6f, .22f).fertig(.36f);
        case K::Blatt:
            return b.rausch(0, .16f, 2600, 5200, .4f, .6f, .6f).rausch(.14f, .2f, 4200, 1700, .5f, 1, .2f).fertig(.34f);
        case K::Niesen:
            return b.tonn(0, .3f, 330, 520, .5f, 1, .1f)
                .rausch(0, .3f, 1300, 2300, .5f, .25f, .8f)
                .rausch(.42f, .32f, 3600, 1300, .6f, 1, .04f)
                .tonn(.42f, .16f, 700, 300, .8f, 1)
                .fertig(.5f);
        case K::Klappern:
            for (float t : {.0f, .13f, .19f, .42f, .53f, .6f})
                b.tonn(t, .05f, 760 + zf() * 420, 520, .7f, 1).glocke(t, 80 + zf() * 9, .12f, .05f);
            return b.fertig(.42f);
        case K::Sieg:
            return b.glocken(0, .13f, {67, 72, 76, 79}, .6f, .8f)
                .glocken(.55f, .0f, {72, 76, 79, 84}, .5f, 1.4f)
                .glocken(.95f, .13f, {81, 83}, .5f, .7f)
                .glocken(1.22f, 0, {72, 79, 84, 88}, .55f, 1.8f)
                .fertig(.74f);
        case K::Motiv:
            return b.glocken(0, .2f, {72, 76, 79, 84}, .7f, 1.2f).fertig(.55f);
        case K::Frage:
            return b.glocken(0, .32f, {72, 76, 78}, .7f, 1.5f).fertig(.5f);
        case K::Laterne:  // Funke, dann ein warmer Akkord
            return b.rausch(0, .05f, 5200, 3600, .6f, .7f)
                .rausch(.04f, .4f, 500, 1300, .5f, .8f, .3f)
                .glocken(.07f, .05f, {64, 71, 76, 80}, .5f, .9f)
                .fertig(.56f);
        case K::Wind:
            return b.rausch(0, 1.f, 500, 1900, .6f, 1.3f, .35f)
                .rausch(.55f, .9f, 1700, 350, .6f, 1.1f, .2f)
                .tonn(.9f, .1f, 520, 300, .4f, 1)
                .tonn(1.05f, .14f, 420, 220, .4f, 1)
                .fertig(.6f);
        case K::Brummen:  // ein großer Kerl wacht auf
            return b.tonn(0, 1.1f, 96, 132, 1, 2, .15f, .05f)
                .tonn(.1f, 1.f, 145, 190, .5f, 1, .2f, .04f)
                .rausch(0, 1.f, 300, 700, .8f, .5f, .5f)
                .tonn(1.f, .35f, 150, 58, 1.3f, 1)
                .rausch(1.f, .3f, 1500, 300, 1, .6f)
                .fertig(.76f);
        case K::Knarren:  // Ansage: Holz spannt sich, die Tonhöhe steigt
            for (int i = 0; i < 9; i++) b.tonn(i * .045f, .06f, 150 + i * 22, 200 + i * 26, .5f + i * .04f, 2);
            return b.rausch(0, .45f, 900, 2300, .5f, .4f, .8f).fertig(.5f);
        case K::Rums:
            return b.tonn(0, .5f, 140, 44, 1.2f, 1)
                .rausch(0, .4f, 1100, 160, 1, 1.1f, .02f)
                .rausch(.03f, .45f, 3600, 5200, .4f, .5f, .2f)
                .fertig(.86f);
        case K::Schwindel:  // eiert auf und ab
            for (int i = 0; i < 5; i++) b.tonn(i * .17f, .2f, i % 2 ? 520 : 390, i % 2 ? 390 : 520, .7f, 0, .03f, .02f);
            return b.glocken(.05f, .17f, {88, 84, 88, 84, 81}, .3f, .4f).fertig(.5f);
        case K::Wandel:  // Trommelwirbel, dann fällt alles auf einmal
            for (int i = 0; i < 20; i++) b.tonn(i * .066f, .12f, 120 + i * 5, 80, .3f + i * .03f, 1);
            return b.rausch(.2f, 1.1f, 500, 2600, .7f, .7f, .9f)
                .tonn(1.33f, .6f, 130, 44, 1.6f, 1)
                .rausch(1.33f, .8f, 3000, 600, .7f, 1.1f, .02f)
                .glocken(1.36f, .05f, {60, 63, 66, 69}, .5f, .8f)
                .fertig(.82f);
        case K::Erloest:  // der Staub ist weg: großer heller Akkord aus dem Lichtental-Motiv
            return b.rausch(0, 1.6f, 400, 4200, .6f, .8f, .3f)
                .glocken(.12f, .1f, {60, 64, 67, 72, 76, 79, 84}, .55f, 1.4f)
                .glocken(.95f, 0, {60, 67, 72, 76, 79, 84, 88}, .42f, 1.9f)
                .fertig(.78f);
        case K::Plopp:
            return b.tonn(0, .08f, 420, 130, 1).rausch(.01f, .12f, 1300, 500, .8f, .6f).fertig(.46f);
        case K::Klonk:
            return b.glocke(0, 62, .6f, .12f).tonn(0, .08f, 260, 210, .7f, 1).fertig(.36f);
        case K::Bluete:
            return b.rausch(0, .4f, 1800, 4600, .5f, .7f, .3f)
                .glocken(.08f, .06f, {76, 81, 83, 88}, .55f, .8f)
                .fertig(.55f);
        case K::Mampf:
            return b.rausch(0, .07f, 2600, 1400, .5f, 1)
                .rausch(.13f, .07f, 2300, 1200, .5f, 1)
                .rausch(.25f, .09f, 2000, 900, .5f, .9f)
                .glocke(.3f, 84, .4f, .4f)
                .fertig(.42f);
        case K::Platsch:  // weich und nass
            return b.tonn(0, .1f, 210, 95, .9f, 1)
                .rausch(0, .16f, 1500, 420, 1, .9f, .02f)
                .tonn(.09f, .08f, 340, 760, .5f)
                .tonn(.17f, .06f, 480, 1000, .3f)
                .fertig(.5f);
        case K::Blubber:  // Ansage des Schleimkönigs: Blasen steigen, immer höher
            for (int i = 0; i < 7; i++) b.tonn(i * .065f, .07f, 190 + i * 34, 330 + i * 58, .5f + i * .05f, 0, .008f);
            return b.tonn(0, .45f, 90, 150, .5f, 1, .1f, .05f).fertig(.5f);
        case K::Rascheln:
            for (int i = 0; i < 5; i++) b.rausch(i * .085f, .09f, 2600 + zf() * 1800, 1600, .7f, .5f + zf() * .5f, .3f);
            return b.tonn(.42f, .08f, 260, 640, .6f).fertig(.42f);
        case K::Geklaut:  // frech, abwärts
            return b.tonn(0, .1f, 700, 880, .7f, 1, .01f)
                .tonn(.12f, .1f, 620, 780, .7f, 1, .01f)
                .tonn(.24f, .26f, 560, 250, .8f, 1, .01f, .04f)
                .fertig(.46f);
        case K::Gerettet:
            return b.tonn(0, .16f, 300, 900, .5f, 0, .01f).glocken(.1f, .07f, {72, 79, 84, 88}, .55f, .7f).fertig(.56f);
        case K::Krone:  // fliegt klirrend herum
            return b.tonn(0, .3f, 500, 1500, .4f, 0, .02f, .05f)
                .glocken(.0f, .09f, {91, 95, 91, 98}, .4f, .35f)
                .glocken(.45f, .05f, {86, 93}, .5f, .5f)
                .fertig(.48f);
        case K::Glocke:  // hell und aufgeregt, damit man gleich weiß, was passiert ist
            for (int i = 0; i < 6; i++) b.glocke(i * .085f, i % 2 ? 88 : 91, .8f - i * .07f, .5f);
            return b.fertig(.56f);
        case K::Gefunden:
            return b.glocken(0, .08f, {76, 79, 84, 91}, .5f, .7f)
                .rausch(.05f, .2f, 3200, 5200, .15f, .7f, .3f)
                .fertig(.5f);
        case K::FahneHoch:  // Stoff schlägt im Wind
            return b.rausch(0, .12f, 700, 1500, .8f, .8f, .2f)
                .rausch(.13f, .1f, 900, 1700, .6f, .8f, .2f)
                .glocken(.08f, .08f, {74, 81}, .5f, .4f)
                .fertig(.52f);
        case K::Ruf:  // „Hal-lo!“ von weit her
            return b.tonn(0, .15f, 480, 540, .7f, 0, .03f).tonn(.2f, .42f, 720, 560, .8f, 0, .04f, .012f).fertig(.42f);
        case K::TorSchlag:  // dumpf auf dickes Holz
            return b.tonn(0, .16f, 190, 88, 1.2f, 1).rausch(0, .08f, 1300, 380, .9f, .8f, .01f).fertig(.62f);
        case K::TorHeil:  // drei Hammerschläge, dann ist es wieder fest
            for (int i = 0; i < 3; i++) {
                b.tonn(i * .13f, .07f, 420 + i * 60, 300 + i * 50, .8f, 1);
                b.rausch(i * .13f, .04f, 3000, 1500, .6f, .7f);
            }
            return b.glocken(.42f, .06f, {72, 79, 84}, .5f, .8f).fertig(.55f);
        case K::TorBricht:
            b.tonn(0, .7f, 150, 40, 1.4f, 1);
            for (int i = 0; i < 8; i++) b.rausch(.03f + i * .07f, .1f, 2200 - i * 180, 500, .9f - i * .08f, .8f);
            return b.rausch(0, .9f, 1500, 200, 1, 1.f, .02f).fertig(.86f);
        case K::Eimer:  // Blech: „Dong“
            return b.glocke(0, 50, .9f, .5f)
                .glocke(.0f, 57, .6f, .35f)
                .glocke(.004f, 69, .35f, .2f)
                .tonn(0, .09f, 330, 210, .8f, 1)
                .fertig(.58f);
        case K::Wurzel:  // Erde reißt auf
            return b.tonn(0, .22f, 90, 210, 1, 1)
                .rausch(0, .3f, 500, 1700, 1, .9f, .05f)
                .rausch(.1f, .25f, 2600, 1300, .4f, .7f, .1f)
                .fertig(.6f);
        case K::Fest:  // schnürt sich zu
            for (int i = 0; i < 4; i++) b.tonn(i * .07f, .09f, 330 - i * 45, 240 - i * 35, .8f, 2);
            return b.rausch(0, .3f, 1400, 500, .6f, .6f, .1f).fertig(.5f);
        case K::Los:
            return b.rausch(0, .06f, 2800, 1600, 1, .8f)
                .rausch(.07f, .06f, 3200, 1800, .8f, .8f)
                .tonn(.05f, .16f, 330, 900, .6f, 0, .01f)
                .glocke(.16f, 84, .4f, .4f)
                .fertig(.52f);
        case K::Trommeln:  // kleine Trommel, zwei schnelle Schläge
            for (float t : {0.f, .12f})
                b.tonn(t, .12f, 260, 150, t ? 1.f : .7f, 1).rausch(t, .06f, 2400, 1100, .7f, .8f);
            return b.fertig(.5f);
        case K::Kick:  // Plopp mit hohem Pfiff
            return b.tonn(0, .1f, 260, 120, 1, 1).tonn(.02f, .24f, 420, 1250, .5f, 0, .01f, .05f).fertig(.6f);
        case K::Puff:  // dicke weiche Wolke
            return b.tonn(0, .22f, 200, 60, 1, 1)
                .rausch(0, .5f, 1300, 200, 1, .9f, .03f)
                .tonn(.03f, .12f, 620, 260, .35f)
                .fertig(.7f);
        case K::Fell:  // Tamos Trommel, kurz und hell
            return b.tonn(0, .13f, 210, 118, 1, 1).rausch(0, .035f, 2600, 1000, .5f, .8f).fertig(.5f);
        case K::FellGross:
            return b.tonn(0, .34f, 165, 62, 1.2f, 1)
                .rausch(0, .06f, 1800, 500, .7f, .8f)
                .tonn(.02f, .2f, 330, 190, .3f)
                .fertig(.66f);
        case K::Pfahl:  // in den Boden gerammt: Holz und ein tiefer Tock
            return b.tonn(0, .09f, 420, 260, .8f, 1)
                .tonn(.01f, .16f, 120, 70, 1, 1)
                .rausch(0, .1f, 900, 300, .6f, .7f)
                .fertig(.55f);
        case K::Donner:  // Schlag, dann rollt es kurz nach
            b.tonn(0, .26f, 130, 48, 1.3f, 1).rausch(0, .05f, 5200, 1600, .8f, .5f);
            for (int i = 0; i < 4; i++) b.rausch(.05f + i * .07f, .14f, 420, 130, .8f - i * .17f, .9f, .01f);
            return b.fertig(.62f);
        case K::Sog:  // Wind, der nach innen zieht
            return b.tonn(0, .16f, 170, 90, .9f, 1)
                .rausch(.02f, .34f, 500, 2600, .8f, .5f, .16f)
                .tonn(.05f, .28f, 260, 620, .3f, 0, .1f)
                .fertig(.52f);
        case K::Mut:  // zwei warme Hornstöße
            return b.tonn(0, .13f, 180, 100, .8f, 1)
                .tonn(.02f, .12f, 392, 392, .5f, 1, .02f)
                .tonn(.12f, .28f, 587, 587, .6f, 1, .02f)
                .glocke(.12f, 86, .3f, .5f)
                .fertig(.5f);
        case K::Eule:  // „Hu-huuu“
            return b.tonn(0, .13f, 330, 350, .8f, 0, .03f)
                .tonn(.2f, .5f, 372, 322, 1, 0, .05f, .014f)
                .rausch(.2f, .4f, 700, 500, .12f, .4f, .2f)
                .fertig(.55f);
        case K::Knack:
            return b.rausch(0, .03f, 3400, 1500, 1, .8f, .002f)
                .rausch(.05f, .05f, 2400, 700, .9f, .8f, .002f)
                .tonn(0, .05f, 620, 200, .5f, 1)
                .fertig(.6f);
        case K::Quak:  // zweimal kurz aus dicken Backen
            for (float t : {0.f, .15f})
                b.tonn(t, .11f, 210, 290, 1, 1, .012f, .05f).rausch(t, .1f, 900, 1500, .3f, .5f, .02f);
            return b.fertig(.55f);
        case K::Miau:
            return b.tonn(0, .16f, 420, 720, .8f, 1, .03f).tonn(.14f, .34f, 720, 430, .9f, 1, .02f, .01f).tonn(.05f, .36f, 1300, 900, .2f, 0, .05f).fertig(.5f);
        case K::Muh:
            return b.tonn(0, .7f, 150, 118, 1, 1, .12f, .012f).tonn(.04f, .6f, 300, 238, .5f, 1, .12f, .012f).rausch(.05f, .5f, 500, 300, .15f, .4f, .2f).fertig(.6f);
        case K::Maeh:
            for (float t : {0.f, .09f, .18f, .27f, .36f}) b.tonn(t, .1f, 370 - t * 90, 330 - t * 90, .9f, 1, .015f).tonn(t, .09f, 740, 640, .35f, 1, .015f);
            return b.fertig(.5f);
        case K::Wuff:
            for (float t : {0.f, .24f}) b.tonn(t, .14f, 340, 170, 1, 1, .008f).rausch(t, .1f, 1200, 500, .45f, .6f, .008f);
            return b.fertig(.55f);
        case K::Schnarch:  // sägt tief ein und pfeift hoch wieder aus
            for (int i = 0; i < 13; i++) b.tonn(i * .042f, .05f, 74 + i * 2.4f, 66 + i * 2.4f, .55f + .035f * i, 2, .006f).rausch(i * .042f, .04f, 420 + i * 26, 300 + i * 20, .5f, .8f, .1f);
            return b.tonn(.68f, .5f, 780, 420, .3f, 0, .12f, .02f).rausch(.66f, .5f, 1500, 700, .35f, .5f, .4f).fertig(.62f);
        case K::Richtig:
            return b.glocke(0, 88, .5f, .3f).glocke(.07f, 95, .7f, .5f).fertig(.42f);
        case K::SchildAuf:
            return b.rausch(0, .35f, 900, 4200, .25f, .8f, .3f).glocken(0, .055f, {67, 74, 79, 86, 91}, .5f, 1.f).fertig(.55f);
        case K::Kling:
            return b.glocke(0, 93, .7f, .35f).glocke(.004f, 100, .45f, .25f).tonn(0, .05f, 620, 480, .5f, 1).fertig(.42f);
        case K::Puuuh:
            return b.rausch(0, .55f, 1500, 380, .8f, .7f, .15f).tonn(.02f, .4f, 260, 130, .35f, 1, .02f).fertig(.5f);
        case K::Daneben:
            return b.tonn(0, .11f, 230, 200, .8f, 1, .006f).tonn(.13f, .2f, 175, 140, .9f, 1, .006f).fertig(.38f);
        case K::Robbe:  // „Öh! Öh!“
            for (float t : {0.f, .19f})
                b.tonn(t, .15f, 330, 235, 1, 1, .015f, .03f)
                    .tonn(t, .14f, 660, 480, .45f, 1, .015f, .03f)
                    .rausch(t, .13f, 1100, 700, .3f, .5f, .02f);
            return b.fertig(.55f);
        case K::Pluff:  // etwas Schweres fällt weich in tiefen Schnee
            return b.tonn(0, .2f, 150, 55, 1.1f, 1)
                .rausch(0, .34f, 2600, 500, .9f, .9f, .012f)
                .rausch(.1f, .26f, 5200, 3000, .22f, .5f, .06f)
                .fertig(.62f);
        case K::Rutsch:  // Bauch auf Eis
            return b.rausch(0, .55f, 1700, 3600, .55f, .35f, .08f)
                .tonn(.02f, .4f, 900, 1500, .16f, 0, .1f)
                .fertig(.42f);
        case K::Schelle:  // durch das Tor: heller Zweiklang mit Schellen
            return b.glocken(0, .055f, {84, 91}, .7f, .7f)
                .rausch(0, .07f, 7600, 6400, .35f, .3f, .004f)
                .rausch(.09f, .06f, 7600, 6400, .25f, .3f, .004f)
                .fertig(.5f);
        case K::Sturm:  // eine Böe: schwillt an, pfeift um die Ecke, ebbt ab
            return b.rausch(0, 1.5f, 420, 1500, .8f, 1.2f, .5f)
                .rausch(.9f, 1.3f, 1700, 380, .7f, 1.f, .25f)
                .tonn(.35f, .9f, 620, 860, .13f, 0, .4f, .02f)
                .tonn(1.15f, .8f, 850, 560, .11f, 0, .2f, .02f)
                .fertig(.62f);
        case K::Fauchen:  // Stichflamme
            return b.tonn(0, .22f, 190, 80, .9f, 1)
                .rausch(0, .42f, 900, 2600, .9f, .8f, .05f)
                .rausch(.08f, .4f, 3200, 900, .5f, .8f, .06f)
                .fertig(.62f);
        case K::Pfft:  // Flamme geht aus, ganz leise zischt es
            return b.rausch(0, .1f, 1500, 900, .8f, .6f, .01f)
                .rausch(.08f, .6f, 5600, 3800, .35f, .7f, .03f)
                .tonn(.05f, .35f, 520, 210, .3f, 0, .03f)
                .fertig(.5f);
        case K::Pust:
            return b.rausch(0, .2f, 900, 1700, .8f, .6f, .06f).fertig(.42f);
        case K::Tauen:  // Tropfen und ein langes Knistern
            return b.rausch(0, .9f, 4200, 2200, .3f, .9f, .2f)
                .tonn(.05f, .06f, 900, 1500, .4f, 0, .005f)
                .tonn(.28f, .06f, 1100, 1800, .4f, 0, .005f)
                .tonn(.43f, .06f, 820, 1400, .4f, 0, .005f)
                .tonn(.7f, .06f, 1250, 2000, .4f, 0, .005f)
                .fertig(.45f);
        case K::Knirsch:  // schwer durch tiefen Schnee gerollt
            b.tonn(0, .3f, 74, 52, .7f, 1, .06f);
            for (int i = 0; i < 4; i++) b.rausch(.02f + i * .062f, .07f, 2300 - i * 180.f, 900, .5f, .8f, .015f);
            return b.fertig(.4f);
        case K::Kichern:  // „Hihihi!“ mit hoher Stimme
            for (int i = 0; i < 5; i++)
                b.tonn(i * .085f, .06f, 760 - i * 40.f, 980 - i * 50.f, .8f, 0, .008f, .02f)
                    .rausch(i * .085f, .03f, 4200, 2600, .2f, .4f, .004f);
            return b.fertig(.42f);
        case K::Troete:  // das Sprachrohr des Oberwichts: „Tä-täää!“
            return b.tonn(0, .11f, 392, 392, .8f, 1, .012f)
                .tonn(0, .11f, 787, 787, .4f, 1, .012f)
                .tonn(.14f, .4f, 523, 519, 1, 1, .015f, .012f)
                .tonn(.14f, .4f, 1049, 1038, .45f, 1, .015f, .012f)
                .fertig(.55f);
        case K::Klangstab:  // Platte im Glockenspiel, das c. Die anderen Töne macht ereignis.cpp höher
            return b.glocke(0, 72, 1, 1.1f)
                .glocke(0, 84, .35f, .5f)
                .rausch(0, .02f, 4200, 2600, .25f, .4f, .002f)
                .fertig(.6f);
        case K::Pfeife:  // Orgelpfeife, das c. Drei Lagen übereinander, sie setzen nacheinander ein, so bleibt der Ton stehen
            for (int i = 0; i < 4; i++) {
                const float ab = i * .13f, an_ = i ? .13f : .02f, lang = .85f - i * .1f;
                b.tonn(ab, lang, 262, 262, .8f, 1, an_, .002f).tonn(ab, lang, 524.6f, 524.6f, .5f, 1, an_, .002f).tonn(ab, lang, 1049, 1049, .16f, 0, an_).tonn(ab, lang, 786, 786, .14f, 0, an_);
            }
            return b.rausch(0, .06f, 1800, 2600, .35f, .5f, .01f).fertig(.5f);
        case K::Pfiff:  // Trillerpfeife: zwei Töne dicht beieinander, die Kugel darin lässt sie flattern
            return b.tonn(0, .3f, 2350, 2420, .32f, 0, .012f, .03f)
                .tonn(0, .3f, 2480, 2540, .24f, 0, .012f, .03f)
                .rausch(0, .28f, 2600, 2500, .3f, .16f, .02f)
                .fertig(.34f);
        case K::Bimm:  // die große Glocke vom Schellenberg
            return b.glocken(0, 0, {48, 60, 64, 67}, .8f, 2.6f).glocke(.75f, 55, .7f, 2.2f).fertig(.8f);
        case K::Trommel:  // Bumm-ba-bumm
            for (float t : {0.f, .28f, .42f})
                b.tonn(t, .3f, 150, 72, t == .28f ? .8f : 1.3f, 1).rausch(t, .05f, 900, 300, .5f, .9f);
            return b.fertig(.75f);
        case K::Daheim:
            return b.rausch(0, .1f, 800, 1600, .4f, .8f, .2f)
                .glocken(.0f, .1f, {72, 76, 79, 84}, .6f, .8f)
                .glocken(.4f, .0f, {76, 79, 84}, .4f, 1.1f)
                .fertig(.6f);
        case K::Zahl:
            break;
    }
    return {};
}

// --- Musik: aus Noten werden Anschläge auf einer Zeitachse
// IMMER spielt durch, WEG nur ohne Gegner, KAMPF und HITZE kommen dazu, KRAFT gehört zu den Superkräften
// O1 bis O6: das Orchester im Finale, je Klangstein eine Gruppe mehr
enum Lage { IMMER, WEG, KAMPF, HITZE, KRAFT, O1, O6 = O1 + 5, LAGEN };
struct Instrument {
    std::string name;
    float hall = .2f, kraft = 1;  // Anteil im Hallraum, Lautstärke gegenüber den anderen
    bool ducken = false;          // macht der großen Trommel kurz Platz
    bool trommel = false;
    struct Aufnahme {
        float hoehe;  // MIDI, bei Trommeln 1 laut und 0 leise
        Probe p;
    };
    std::vector<Aufnahme> a;
};
struct Anschlag {
    int wann;
    const Probe* p;
    const Instrument* i;
    float laut, seite;
    Lage lage;
    float schritt = 1;
    int lang = 0;  // so lange klingt ein Bläser oder Streicher, 0 = von selbst aus
    int takt = 0;
};
struct Lied {
    std::vector<Anschlag> a;
    int lang = 0;
    float eile = .08f;  // so viel schneller läuft das Lied im Kampf
    float pegel = 1;
};
constexpr float AUFNAHME = 32000.f / HZ;  // mit so vielen Werten je Sekunde liegen die Aufnahmen vor
static std::array<Probe, int(K::Zahl)> klaenge;
static std::map<std::string, Instrument> band;
static std::map<int, std::unique_ptr<Probe>> uhrwerk;
static Lied lied[int(M::Zahl)];
static const char* const LIEDER[] = {"",      "schlaflied", "dorf",    "lied", "glockenlied", "weg",       "nacht",
                                     "apfel", "karren",     "schleim", "wald", "fahnen",      "suche",     "tor",
                                     "riese", "schnee",     "burg",    "arena", "boss", "bosskoenig",  "bossriese", "bossyeti", "turnier", "bossritter", "strand", "glut", "wueste", "hoehle", "wolken", "donner", "hagel", "vogelzug", "auge", "nimbus", "still", "orchester", "jux"};
static_assert(std::size(LIEDER) == size_t(M::Zahl));
M liedVon(const std::string& name) {
    for (int i = 1; i < int(M::Zahl); i++)
        if (name == LIEDER[i]) return M(i);
    return M::Aus;
}
// Die Aufnahmen aus assets/fertig/instrumente.bin, gebaut von tools/instrumente_backen.py
static void bandLesen(const std::string& d) {
    band.clear();
    size_t o = 8;
    int n = 0;
    if (d.size() < 8 || d.compare(0, 4, "HVLI") != 0) throw std::runtime_error("instrumente.bin fehlt oder ist kaputt");
    std::memcpy(&n, d.data() + 4, 4);
    for (int k = 0; k < n; k++) {
        if (o + 16 > d.size()) throw std::runtime_error("instrumente.bin ist zu kurz");
        float hoehe;
        int lang;
        std::string name(d.data() + o, strnlen(d.data() + o, 8));
        std::memcpy(&hoehe, d.data() + o + 8, 4), std::memcpy(&lang, d.data() + o + 12, 4), o += 16;
        if (!std::isfinite(hoehe) || lang < 100 || o + size_t(lang) * 2 > d.size())
            throw std::runtime_error("instrumente.bin ist zu kurz");
        auto& i = band[name];
        i.name = name, i.trommel = hoehe < 2;
        i.a.push_back({hoehe, Probe(size_t(lang))});
        std::memcpy(i.a.back().p.data(), d.data() + o, size_t(lang) * 2), o += size_t(lang) * 2;
    }
    for (const char* n : {"kick", "crash"})
        if (!band.count(n)) throw std::runtime_error(std::string("instrumente.bin: es fehlt ") + n);
    band["spieluhr"] = {"spieluhr", .5f, 1.1f, false, false, {}};  // die einzige berechnete Stimme
    const struct {
        const char* wer;
        float hall, kraft;
        bool ducken;
    } A[] = {{"kick", .0f, 1, false},      {"bass", .0f, 1, true},         {"zupf", .03f, 1, true},
             {"funk", .0f, .9f, true},     {"tuba", .06f, 1, true},        {"hut", .04f, 1, false},
             {"hutauf", .05f, 1, false},   {"ride", .08f, 1, false},       {"rassel", .05f, 1, false},
             {"schellen", .15f, 1, false}, {"glockspl", .35f, .8f, false}, {"snare", .12f, 1, false},
             {"rand", .15f, 1, false},     {"crash", .2f, 1, false},       {"kraft", .08f, 1, true},
             {"chug", .05f, 1, true},      {"gitarre", .12f, 1, true},     {"banjo", .12f, 1, false},
             {"geigen", .3f, 1, false},    {"geigenl", .35f, .9f, true},   {"celli", .22f, 1, true},
             {"fiedel", .3f, .95f, false}, {"horn", .35f, 1, true},        {"floete", .35f, .9f, false},
             {"pikkolo", .3f, .7f, false}, {"akkord", .2f, .85f, false},   {"xylo", .25f, .9f, false},
             {"marimba", .25f, 1, false},  {"pauke", .25f, 1, false}};
    for (auto& a : A)
        if (auto i = band.find(a.wer); i != band.end())
            i->second.hall = a.hall, i->second.kraft = a.kraft, i->second.ducken = a.ducken;
}
static const Probe* zunge(int midi) {  // Ton der Spieluhr
    auto& p = uhrwerk[midi];
    if (!p) p = std::make_unique<Probe>(Bau().glocke(0, float(midi), 1).fertig(.8f));
    return p.get();
}
static int note(const std::string& s, const std::string& wo) {  // c5, f#4, bb4
    const std::string N = "c d ef g a b";
    size_t k = s.empty() ? std::string::npos : N.find(s[0]);
    if (k == std::string::npos || s[0] == ' ' || s.size() < 2)
        throw std::runtime_error(wo + ": unbekannte Note \"" + s + "\"");
    int h = 0;
    size_t i = 1;
    if (s[i] == '#')
        h = 1, i++;
    else if (s[i] == 'b')
        h = -1, i++;
    if (i + 1 != s.size() || s[i] < '2' || s[i] > '7') throw std::runtime_error(wo + ": unbekannte Note \"" + s + "\"");
    return int(k) + h + 12 * (s[i] - '0' + 1);
}
struct Akkord {
    int grund, terz, quinte;  // Quinte ist bei Septakkorden die Septime
    bool moll, sept;
};
static Akkord akkord(const std::string& s, const std::string& wo) {
    size_t v = s.size() > 1 && (s[1] == 'b' || s[1] == '#') ? 1 : 0;  // Vorzeichen
    int g = note(std::string(1, char(std::tolower(s[0]))) + s.substr(1, v) + "4", wo);
    bool moll = s.size() > 1 + v && s[1 + v] == 'm', sept = s.back() == '7';
    if (s.size() > 1 + v && !moll && !sept) throw std::runtime_error(wo + ": unbekannter Akkord \"" + s + "\"");
    return {g, g + (moll ? 3 : 4), g + (sept ? 10 : 7), moll, sept};
}
// Eine Spur eines Rhythmus. Ein Zeichen ist ein Sechzehntel, | trennt Takte, _ hält den Ton.
// Trommel: x laut, o leise, O offenes Becken, h m t Tomtoms. Töne: 0 bis 2 Akkordtöne, 3 bis 5 eine Oktave höher,
// x alle drei. Bass: 0 Grundton, 3 4 5 6 7 Stufen der Tonleiter, 8 Oktave, n Halbton unter dem nächsten Grundton
struct Spur {
    const Instrument* i;
    Lage lage;
    float laut, seite;
    std::vector<std::string> takte, f4, f8;  // f4, f8: Wirbel in jedem vierten und achten Takt
    std::string teile;                       // spielt nur in diesen Teilen, leer = immer
    int ab = 0;                              // tiefster Ton
    bool bass = false, still = false;        // still: spielt auch in den leeren Teilen
};
struct Stil {
    int takt = 8;
    float schwung8 = .5f, schwung16 = .5f;
    bool becken = true;  // jeder Teil beginnt mit dem großen Becken
    std::vector<Spur> spuren;
};
static const Instrument* wer(const std::string& name, const std::string& wo) {
    auto i = band.find(name);
    if (i == band.end()) throw std::runtime_error(wo + ": unbekanntes Instrument \"" + name + "\"");
    return &i->second;
}
static Stil liesStil(const nlohmann::json& j, const std::string& wo) {
    Stil s;
    s.takt = j.at("takt");
    if (s.takt < 1) throw std::runtime_error(wo + ": der Takt ist leer");
    s.schwung8 = j.value("schwung8", .5f), s.schwung16 = j.value("schwung16", .5f), s.becken = j.value("becken", true);
    auto teile = [&](const std::string& m) {
        std::vector<std::string> r;
        std::istringstream f(m);
        for (std::string t; std::getline(f, t, '|');) {
            if (int(t.size()) != s.takt * 2)
                throw std::runtime_error(wo + ": \"" + t + "\" hat nicht " + std::to_string(s.takt * 2) + " Zeichen");
            r.push_back(t);
        }
        return r;
    };
    for (auto& q : j.at("spuren")) {
        Spur p;
        p.i = wer(q.at(0), wo);
        const std::string l = q.at(1);
        const char* const L[] = {"immer", "weg", "kampf", "hitze", "kraft", "o1", "o2", "o3", "o4", "o5", "o6"};
        int k = 0;
        while (k < LAGEN && l != L[k]) k++;
        if (k == LAGEN) throw std::runtime_error(wo + ": unbekannte Lage \"" + l + "\"");
        p.lage = Lage(k), p.laut = q.at(2), p.seite = q.at(3), p.takte = teile(q.at(4));
        if (p.takte.empty() || !(std::fabs(p.seite) <= 1))
            throw std::runtime_error(wo + ": eine Spur ist leer oder schief");
        if (q.size() > 5) {
            auto& o = q.at(5);
            p.f4 = teile(o.value("f4", "")), p.f8 = teile(o.value("f8", "")), p.teile = o.value("teile", "");
            p.ab = o.value("ab", 0), p.bass = o.value("bass", false), p.still = o.value("still", false);
        }
        s.spuren.push_back(p);
    }
    return s;
}
static Lied lies(const nlohmann::json& j, const nlohmann::json& stile, const std::string& titel) {
    Lied l;
    const int takt = j.at("takt");  // Achtel je Takt
    const int tonart = j.value("tonart", 0);
    if (!(double(j.at("tempo")) >= 20)) throw std::runtime_error(titel + ": das Tempo fehlt oder ist zu klein");
    const double achtel = 30. / double(j.at("tempo")) * HZ;
    l.eile = j.value("eile", .08f), l.pegel = j.value("pegel", 1.f);
    const std::string stilname = j.at("stil");
    if (!stile.contains(stilname)) throw std::runtime_error(titel + ": diesen Stil gibt es nicht");
    const Stil stil = liesStil(stile.at(stilname), "Stil " + stilname);
    if (stil.takt != takt) throw std::runtime_error(titel + ": der Stil hat einen anderen Takt");
    struct Stimmlage {
        const Instrument* i;
        int hoch;
    };
    auto arten = [&](const char* feld) {  // „trompl-12 xylo": Instrumente, auf Wunsch versetzt
        std::vector<Stimmlage> r;
        std::istringstream f(j.value(feld, std::string()));
        for (std::string w; f >> w;) {
            const size_t p = w.find_first_of("+-");
            r.push_back({wer(w.substr(0, p), titel), p == std::string::npos ? 0 : std::stoi(w.substr(p))});
        }
        return r;
    };
    const auto melodie = arten("stimme"), dazu = arten("kampfstimme"), zweite = arten("gegenstimme");
    const float melodieLaut = j.value("laut", 1.f);
    auto schwung = [&](double t) {  // zweites Achtel oder Sechzehntel etwas später
        if (stil.schwung8 > .5f) {
            const double v = std::floor(t / 2) * 2, x = (t - v) / 2, s = stil.schwung8;
            t = v + 2 * (x < .5 ? x * 2 * s : s + (x - .5) * 2 * (1 - s));
        }
        if (stil.schwung16 > .5f) {
            const double v = std::floor(t), x = t - v, s = stil.schwung16;
            t = v + (x < .5 ? x * 2 * s : s + (x - .5) * 2 * (1 - s));
        }
        return t;
    };
    std::map<const Instrument*, int> reihum;
    auto ab = [&](double wann, const Instrument* i, const Instrument::Aufnahme* a, const Probe* p, float laut,
                  float seite, Lage lage, float schritt, double lang) {
        (void)a;
        const double t = schwung(wann), ende = lang > 0 ? schwung(wann + lang) - t : 0;
        l.a.push_back({int(t * achtel), p, i, laut * i->kraft, seite, lage, schritt, int(ende * achtel),
                       int(wann / takt + 1e-6)});
    };
    auto ton = [&](double wann, const Instrument* i, int midi, float laut, float seite, Lage lage, double lang) {
        if (i->a.empty()) return ab(wann, i, nullptr, zunge(midi), laut, seite, lage, 1, 0);
        const Instrument::Aufnahme* b = &i->a[0];
        for (auto& a : i->a)
            if (std::fabs(a.hoehe - midi) < std::fabs(b->hoehe - midi)) b = &a;
        ab(wann, i, b, &b->p, laut, seite, lage, AUFNAHME * std::pow(2.f, (midi - b->hoehe) / 12), lang);
    };
    auto schlag = [&](double wann, const Instrument* i, bool kraeftig, float laut, float seite, Lage lage) {
        std::vector<const Instrument::Aufnahme*> da;
        for (auto& a : i->a)
            if ((a.hoehe > .5f) == kraeftig) da.push_back(&a);
        if (da.empty())
            for (auto& a : i->a) da.push_back(&a);
        auto* a = da[size_t(reihum[i]++) % da.size()];
        ab(wann, i, a, &a->p, laut * (.92f + .16f * zf()), seite, lage, AUFNAHME * (.99f + .02f * zf()), 0);
    };
    struct Teil {
        std::string name;
        int hoch = 0;
        bool leer = false;
    };
    std::vector<Teil> folge;
    std::istringstream folgeText(j.at("folge").get<std::string>());
    for (std::string w; folgeText >> w;) {  // „A+2" zwei Halbtöne höher, „C*" ohne die volle Band
        Teil t;
        if (w.back() == '*') t.leer = true, w.pop_back();
        const size_t p = w.find('+');
        t.name = w.substr(0, p);
        if (p != std::string::npos) t.hoch = std::stoi(w.substr(p + 1));
        folge.push_back(t);
    }
    int t0 = 0;  // in Achteln
    auto stimmen = [&](const std::string& noten, const std::string& wo, int hoch, const std::vector<Stimmlage>& erste,
                       const std::vector<Stimmlage>& kampf, float laut0, Lage lage = IMMER) {
        std::istringstream m(noten);
        double t = 0;
        int nr = 1;
        struct Note {
            double wann, lang;
            int midi;
        };
        std::vector<Note> n;
        bool klingt = false;
        for (std::string w; m >> w;) {
            if (w == "|") {
                if (std::fabs(t - nr * takt) > .001)
                    throw std::runtime_error(wo + ", Takt " + std::to_string(nr) + ": falsche Länge");
                nr++;
                continue;
            }
            const size_t p = w.find('.');
            const double lang = p == std::string::npos ? 1 : std::stod(w.substr(p + 1));
            const std::string s = w.substr(0, p);
            if (s == "~") {  // der letzte Ton klingt weiter
                if (!klingt) throw std::runtime_error(wo + ", Takt " + std::to_string(nr) + ": ~ ohne Ton davor");
                n.back().lang += lang;
            } else if (s != "-")
                n.push_back({t, lang, note(s, wo) + tonart + hoch});
            klingt = s != "-";
            t += lang;
        }
        for (auto& q : n) {  // Schwerpunkte und vorgezogene lange Töne kräftiger
            const bool schwer = std::fmod(q.wann, takt == 6 ? 3 : 4) < .01, vorgezogen = !schwer && q.lang >= 2;
            const float laut = laut0 * (schwer || vorgezogen ? 1.f : .84f) * (.95f + zf() * .1f);
            const double halten = q.lang <= 1 ? q.lang * .8 : q.lang - .25;
            for (size_t i = 0; i < erste.size(); i++)
                ton(t0 + q.wann, erste[i].i, q.midi + erste[i].hoch, laut * (erste.size() > 1 ? .74f : 1),
                    .1f - .26f * float(i), lage, halten);
            for (auto& a : kampf) ton(t0 + q.wann, a.i, q.midi + a.hoch, laut * .62f, -.12f, KAMPF, halten);
        }
        return t;
    };
    const Instrument* crash = wer("crash", titel);
    const Instrument* tom[3] = {wer("tomh", titel), wer("tomm", titel), wer("tomt", titel)};
    const Instrument* hutauf = wer("hutauf", titel);
    for (size_t f = 0; f < folge.size(); f++) {
        auto& T = folge[f];
        if (!j.at("teile").contains(T.name)) throw std::runtime_error(titel + ": Teil " + T.name + " fehlt");
        auto& q = j.at("teile").at(T.name);
        const std::string wo = titel + ", Teil " + T.name;
        const double t = stimmen(q.at("melodie"), wo, T.hoch, melodie, dazu, .80f * melodieLaut);
        for (auto& x : j.value("schichten", nlohmann::json::array())) {  // [Instrument, Gruppe 1 bis 6, versetzt, Lautstärke]: spielt die Melodie mit
            const int g = x.at(1);
            if (g < 1 || g > 6) throw std::runtime_error(titel + ": Schicht 1 bis 6");
            stimmen(q.at("melodie"), wo, T.hoch + int(x.at(2)), {{wer(x.at(0), titel), 0}}, {}, float(x.at(3)) * melodieLaut, Lage(O1 + g - 1));
        }
        if (q.contains("gegen")) stimmen(q.at("gegen"), wo + " (gegen)", T.hoch, zweite, {}, .55f * melodieLaut);
        std::vector<Akkord> ak;
        std::istringstream h(q.at("akkorde").get<std::string>());
        for (std::string w; h >> w;) ak.push_back(akkord(w, wo));
        const int takte = int(ak.size());
        if (std::fabs(t - takte * takt) > .001)
            throw std::runtime_error(wo + ": Melodie hat " + std::to_string(t / takt) + " Takte, Akkorde " +
                                     std::to_string(takte));
        auto rein = [](int x, int von) { return von + ((x - von) % 12 + 12) % 12; };
        for (int k = 0; k < takte; k++) {
            const double a = t0 + k * takt;
            const Akkord c = ak[size_t(k)];
            // Grundton des nächsten Taktes, auch über das Ende des Teils hinaus
            int danach = ak[size_t((k + 1) % takte)].grund + T.hoch;
            if (k + 1 == takte) {
                auto& n = folge[(f + 1) % folge.size()];
                std::string erster;
                std::istringstream(j.at("teile").at(n.name).at("akkorde").get<std::string>()) >> erster;
                danach = akkord(erster, wo).grund + n.hoch;
            }
            for (auto& s : stil.spuren) {
                if (!s.teile.empty() && s.teile.find(T.name[0]) == std::string::npos) continue;
                if (T.leer && !s.still) continue;
                const bool acht = k % 8 == 7 || k + 1 == takte;
                const auto& satz = acht && !s.f8.empty() ? s.f8 : k % 4 == 3 && !s.f4.empty() ? s.f4 : s.takte;
                const std::string& m = satz[size_t(k) % satz.size()];
                for (size_t x = 0; x < m.size(); x++) {
                    const char z = m[x];
                    if (z == '.' || z == '_') continue;
                    double lang = 1;
                    for (size_t y = x + 1; y < m.size() && m[y] == '_'; y++) lang++;
                    lang = lang * .5 - .06;
                    const double wann = a + x * .5;
                    const float laut = s.laut * (x % 4 == 0 ? 1.f : .86f) *
                                       (s.lage == KAMPF   ? 1.15f
                                        : s.lage == HITZE ? 1.9f
                                                          : 1.f);
                    if (s.i->trommel) {
                        if (z == 'h' || z == 'm' || z == 't') {
                            const int nr = z == 'h' ? 0 : z == 'm' ? 1 : 2;
                            schlag(wann, tom[nr], true, laut, -.35f + nr * .35f, s.lage);
                        } else if (z == 'O')
                            schlag(wann, hutauf, true, laut * .8f, s.seite, s.lage);
                        else
                            schlag(wann, s.i, z == 'x', laut * (z == 'x' ? 1 : .5f), s.seite, s.lage);
                        continue;
                    }
                    const int ton0 = tonart + T.hoch;
                    const double klang = s.i->a.empty() || s.i->a[0].p.size() > 26000 ? lang : 0;
                    if (s.bass) {
                        const int g = rein(c.grund + ton0, s.ab);
                        const int hoch = z == '3'   ? (c.moll ? 3 : 4)
                                         : z == '4' ? 5
                                         : z == '5' ? 7
                                         : z == '6' ? 9
                                         : z == '7' ? 10
                                         : z == '8' ? 12
                                                    : 0;
                        const int naechst = rein(danach + tonart, s.ab - 1) - 1;
                        ton(wann, s.i, z == 'n' ? naechst : g + hoch, laut, s.seite, s.lage, std::max(klang, lang));
                        continue;
                    }
                    const int stufen[3] = {c.grund, c.terz, c.quinte};
                    if (z == 'x')
                        for (int n = 0; n < 3; n++)
                            ton(wann, s.i, rein(stufen[n] + ton0, s.ab), laut * .7f, s.seite + (n - 1) * .22f, s.lage,
                                klang);
                    else if (z == 'g')  // nur der Grundton, für die verzerrte Gitarre
                        ton(wann, s.i, rein(c.grund + ton0, s.ab), laut, s.seite, s.lage, std::max(klang, lang));
                    else if (z >= '0' && z <= '5')
                        ton(wann, s.i, rein(stufen[(z - '0') % 3] + ton0, s.ab) + (z > '2' ? 12 : 0), laut, s.seite,
                            s.lage, klang);
                    else
                        throw std::runtime_error("Stil " + stilname + ": unbekanntes Zeichen " + z);
                }
            }
            if (k == 0 && !stil.spuren.empty() && stil.becken && stilname != "wiege") {  // jeder Teil beginnt mit dem großen Becken
                schlag(a, crash, true, T.leer ? .16f : .26f, .25f, IMMER);
                if (!T.leer) schlag(a, crash, true, .2f, -.3f, KAMPF);
            }
        }
        t0 += takte * takt;
    }
    std::stable_sort(l.a.begin(), l.a.end(), [](auto& a, auto& b) { return a.wann < b.wann; });
    l.lang = int(t0 * achtel);
    return l;
}

// --- Mischer
struct Stimme {
    const Probe* p = nullptr;
    double ort = 0, schritt = 1;
    float l = 0, r = 0;
    int lage = -1;  // -1 Geräusch, sonst Lage der Musik
    int klang = -1, alter = 0;
    int lang = 0;  // danach klingt ein gehaltener Ton aus
    float hall = 0;
    bool ducken = false;
};
static std::mutex sperre;
static std::array<Stimme, 28> geraeusche;
static std::array<Stimme, 80> musikstimmen;
static std::array<long long, int(K::Zahl)> zuletzt;
static long long uhr = 0;
static M laeuft = M::Aus, naechste = M::Aus;
static double liedOrt = 0;
static size_t liedNr = 0;
static float blende = 1, tempo = 1, leise = 1, lagen[LAGEN] = {1, 1, 0, 0, 0}, eifer = 0, ducke = 0;
static int duckeAuf = 0;                 // so viele Abtastwerte lang wird die Band noch leiser
static int liedTakt = -1, rueckung = 0;  // Im heißen Kampf spielt alles einen Halbton höher
static std::atomic<float> leiseZiel{1}, hitzeZiel{0}, musikLaut{1}, klangLaut{1};
static std::atomic<int> gruppen{0};
static std::atomic<bool> imKampf{false}, mitKraft{false}, mitMusik{true}, neuAnfang{false};
static bool warKampf = false;
static bool leiert = false;
static float an = 1;
struct Hall {  // kleiner Raum aus Echos, damit die Glocken nicht trocken klingen
    std::vector<float> k[4], g[2];
    int i[6] = {};
    float d[4] = {};
    void neu(int versatz) {
        const int K[4] = {1687, 1601, 2053, 2251}, G[2] = {347, 113};
        for (int n = 0; n < 4; n++) k[n].assign(K[n] + versatz, 0), d[n] = 0;
        for (int n = 0; n < 2; n++) g[n].assign(G[n] + versatz, 0);
        for (int& x : i) x = 0;
    }
    float rechne(float e) {
        float s = 0;
        for (int n = 0; n < 4; n++) {
            float x = k[n][i[n]];
            d[n] += (x - d[n]) * .55f;
            k[n][i[n]] = e + d[n] * .76f;
            if (++i[n] >= int(k[n].size())) i[n] = 0;
            s += x;
        }
        for (int n = 0; n < 2; n++) {
            float x = g[n][i[4 + n]], y = x - .5f * s;
            g[n][i[4 + n]] = s + .5f * y;
            if (++i[4 + n] >= int(g[n].size())) i[4 + n] = 0;
            s = y;
        }
        return s * .25f;
    }
};
static Hall hall[2];

void start(const std::string& noten, const std::string& instrumente) {
    auto j = nlohmann::json::parse(noten);
    std::lock_guard<std::mutex> s(sperre);
    for (auto& m : musikstimmen) m.p = nullptr;
    bandLesen(instrumente);
    for (int k = 0; k < int(K::Zahl); k++) klaenge[k] = baue(K(k));
    for (int m = 1; m < int(M::Zahl); m++) {
        std::string n = LIEDER[m], titel = n;
        titel[0] = char(std::toupper(titel[0]));
        lied[m] = lies(j.at(n), j.at("stile"), titel);
    }
    zuletzt.fill(-HZ);
    hall[0].neu(0);
    hall[1].neu(29);
}
void (*hoert)(K) = nullptr;
void spiel(K k, float laut, float seite, float hoehe) {
    if (hoert && laut >= .02f) hoert(k);
    std::lock_guard<std::mutex> s(sperre);
    auto& p = klaenge[int(k)];
    if (p.empty() || laut < .02f || uhr - zuletzt[int(k)] < HZ / 22)
        return;  // zehn gleiche Klänge auf einmal wären nur Lärm
    int gleiche = 0, wo = 0;
    for (int i = 0; i < int(geraeusche.size()); i++) {
        auto& g = geraeusche[i];
        gleiche += g.p && g.klang == int(k) && g.alter < HZ / 3;
        if (!g.p) {
            if (geraeusche[wo].p) wo = i;
        } else if (geraeusche[wo].p && g.alter > geraeusche[wo].alter)
            wo = i;
    }
    if (gleiche >= 3) return;
    zuletzt[int(k)] = uhr;
    laut *= 1.f / (1 + gleiche * .5f);
    seite = std::clamp(seite, -1.f, 1.f) * .7f;
    geraeusche[wo] = {&p,     0, hoehe, laut * std::sqrt((1 - seite) * .5f), laut * std::sqrt((1 + seite) * .5f), -1,
                      int(k), 0, 0};
}
void musik(M m, bool ausleiern) {
    std::lock_guard<std::mutex> s(sperre);
    naechste = m;
    leiert = ausleiern && laeuft != M::Aus;
}
void vonVorn() { neuAnfang = true; }
void superkraft(bool an_) { mitKraft = an_; }
void kampf(bool an_, float hitze) { imKampf = an_, hitzeZiel = an_ ? std::clamp(hitze, 0.f, 1.f) : 0.f; }
void orchester(int n) { gruppen = std::clamp(n, 0, 6); }
void leiser(float f) { leiseZiel = f; }
void musikAn(bool an_) { mitMusik = an_; }
bool musikAn() { return mitMusik; }
const Probe& probe(K k) { return klaenge[int(k)]; }
float dauer(M m) { return float(lied[int(m)].lang) / HZ; }

constexpr float AUSKLANG = HZ * .07f;
static bool stark(M m) { return m > M::Lied2; }  // Schlaflied, Dorf und Spieluhr bleiben friedlich
static void musikton(const Anschlag& a, float schritt, int lang) {
    int wo = 0;
    for (int i = 0; i < int(musikstimmen.size()); i++) {
        if (!musikstimmen[i].p) {
            wo = i;
            break;
        }
        if (musikstimmen[i].alter > musikstimmen[wo].alter) wo = i;
    }
    musikstimmen[wo] = {a.p,
                        0,
                        schritt,
                        a.laut * std::sqrt((1 - a.seite) * .5f),
                        a.laut * std::sqrt((1 + a.seite) * .5f),
                        a.lage,
                        -1,
                        0,
                        lang,
                        a.i->hall,
                        a.i->ducken};
}
void lautstaerke(float m, float k) {  // quadratisch, so klingt jeder Schritt gleich groß
    musikLaut = m * m, klangLaut = k * k;
}
void mische(float* aus, int bilder) {
    std::lock_guard<std::mutex> s(sperre);
    const float zeit = 1.f / HZ;
    for (int n = 0; n < bilder; n++, uhr++) {
        if (laeuft != naechste) {
            if (leiert) {
                tempo = std::max(.22f, tempo - zeit * .32f);
                if (tempo < .3f) blende -= zeit * .8f;
            } else
                blende -= zeit * 1.6f;
            if (laeuft == M::Aus || blende <= 0) {
                laeuft = naechste, liedOrt = 0, liedNr = 0, blende = 1, tempo = 1, leiert = false;
                for (auto& m : musikstimmen)  // Ausklang der alten Töne ist schon verstummt
                    m.p = nullptr;
                lagen[KAMPF] = lagen[HITZE] = lagen[KRAFT] = eifer = ducke = 0, duckeAuf = 0, warKampf = false;
                liedTakt = -1, rueckung = 0;
            }
        } else if (blende < 1 || tempo < 1)  // das Lied wird doch weiter gebraucht: wieder hochholen
            blende = std::min(1.f, blende + zeit * 1.6f), tempo = std::min(1.f, tempo + zeit * 1.6f), leiert = false;
        if (neuAnfang) {
            neuAnfang = false;
            if (laeuft == naechste) {
                liedOrt = 0, liedNr = 0, blende = tempo = 1, leiert = false;
                for (auto& m : musikstimmen) m.p = nullptr;
            }
        }
        const Lied& L = lied[int(laeuft)];
        if (L.lang) {
            const float eile = tempo * (1 + L.eile * eifer);
            while (liedNr < L.a.size() && L.a[liedNr].wann <= liedOrt) {
                auto& a = L.a[liedNr++];
                if (a.takt != liedTakt) {  // die Tonart wechselt nur am Taktanfang
                    liedTakt = a.takt;
                    if (!imKampf)
                        rueckung = 0;
                    else if (hitzeZiel > .7f)
                        rueckung = 1;
                }
                const bool kommt = a.lage == IMMER || lagen[a.lage] > .01f ||
                                   (a.lage == WEG     ? !imKampf.load()
                                    : a.lage == KAMPF ? imKampf.load()
                                    : a.lage == HITZE ? hitzeZiel > 0
                                    : a.lage >= O1    ? gruppen > a.lage - O1
                                                      : mitKraft.load());
                if (!kommt) continue;
                if (a.i->name[0] == 'k' && a.i->name == "kick" && a.laut * lagen[a.lage] > .2f) duckeAuf = HZ / 200;
                musikton(a, a.i->trommel || !rueckung ? a.schritt : a.schritt * 1.0594631f, int(a.lang / eile));
            }
            liedOrt += eile;
            if (liedOrt >= L.lang) liedOrt -= L.lang, liedNr = 0;
        }
        const bool k = imKampf;
        if (k && !warKampf && L.lang && stark(laeuft)) {  // der Kampf beginnt mit einem Schlag
            for (const char* n : {"crash", "kick"}) {
                auto& i = band[n];
                musikton({0, &i.a[0].p, &i, n[0] == 'c' ? .4f : .8f, 0, IMMER}, AUFNAHME, 0);
            }
        }
        warKampf = k;
        lagen[KAMPF] += ((k ? 1.f : 0.f) - lagen[KAMPF]) * zeit * (k ? 9 : 1.6f);
        lagen[HITZE] += (hitzeZiel - lagen[HITZE]) * zeit * 1.5f;
        lagen[KRAFT] += ((mitKraft ? 1.f : 0.f) - lagen[KRAFT]) * zeit * 5;
        lagen[WEG] = 1 - lagen[KAMPF];
        for (int q = O1; q < LAGEN; q++) lagen[q] += ((gruppen > q - O1 ? 1.f : 0.f) - lagen[q]) * zeit * 2.5f;
        lagen[IMMER] = 1 + .12f * lagen[KAMPF];
        if (duckeAuf > 0)  // in 5 ms leiser, sonst knackt es
            duckeAuf--, ducke += (1 - ducke) * zeit * 900;
        else
            ducke -= ducke * zeit * 14;
        eifer += ((k ? 1.f : 0.f) - eifer) * zeit * 2;
        leise += (leiseZiel - leise) * zeit * 4;
        an += ((mitMusik || laeuft == M::Lied || laeuft == M::Lied2 ? 1.f : 0.f) - an) * zeit * 8;
        float ml = 0, mr = 0, gl = 0, gr = 0, rl = 0, rr = 0;
        const float platz = 1 - .24f * ducke;
        for (auto& v : musikstimmen)
            if (v.p) {
                size_t i = size_t(v.ort);
                float q = float(v.ort - i),
                      x = ((*v.p)[i] * (1 - q) + (*v.p)[i + 1] * q) * (1 / 32768.f) * lagen[v.lage];
                if (v.lang && v.alter > v.lang) x *= std::max(0.f, 1 - (v.alter - v.lang) / AUSKLANG);
                if (v.ducken) x *= platz;
                ml += x * v.l, mr += x * v.r;
                rl += x * v.l * v.hall, rr += x * v.r * v.hall;
                v.alter++;
                if ((v.ort += v.schritt) >= v.p->size() - 1 || (v.lang && v.alter > v.lang + AUSKLANG)) v.p = nullptr;
            }
        for (auto& v : geraeusche)
            if (v.p) {
                size_t i = size_t(v.ort);
                float q = float(v.ort - i), x = ((*v.p)[i] * (1 - q) + (*v.p)[i + 1] * q) * (1 / 32768.f);
                gl += x * v.l, gr += x * v.r;
                v.alter++;
                if ((v.ort += v.schritt) >= v.p->size() - 1) v.p = nullptr;
            }
        float g = blende * leise * an * .68f * L.pegel * musikLaut;
        gl *= klangLaut, gr *= klangLaut;
        ml *= g, mr *= g;
        float hl = hall[0].rechne(rl * g + gl * .16f), hr = hall[1].rechne(rr * g + gr * .16f);
        for (int c = 0; c < 2; c++) {
            float x = c ? mr + gr * .95f + hr : ml + gl * .95f + hl, b = std::fabs(x);
            if (b > .7f) x = std::copysign(.7f + .28f * std::tanh((b - .7f) / .28f), x);  // Spitzen weich abfangen
            aus[n * 2 + c] = x;
        }
    }
}
}  // namespace ton
