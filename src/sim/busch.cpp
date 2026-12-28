// „Das wandernde Gebüsch": Alle stecken unter einem Busch, schleichen an den Eulen vorbei und holen sich geklaute Leckereien
// zurück. Schaut eine Eule her, heißt es stillhalten. Wer an eine Glocke stößt, weckt ihre Neugier sofort. R schiebt schneller, aber das
// raschelt, und sie dreht sich eher um. Mehr muss niemand können. Mit A miaut oder quakt man, wenn man mag: Dann schaut sie eher weg
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
constexpr int EULE_DREHT[STUFEN] = {110, 78, 56, 44};  // so lange kündigt sie sich an
constexpr int EULE_RUHE[STUFEN] = {330, 270, 215, 165};  // und so lange lässt sie alle in Ruhe
constexpr int RUF = 45;
constexpr float RENNT = .55f;  // so viel schneller mit R
V2 Busch::glocke(const BuschGlocke& g, int takt) const {
    return g.laeuft() ? g.a + (g.b - g.a) * (.5f - .5f * kosinus((float(takt) + g.a.x * 40) * 6.2832f / 260)) : g.a;
}
static bool schleicht(const Busch& b) { return laenge(b.v) > BUSCH_STILL; }
void Welt::buschStarten() {
    busch = Busch{};
    spiel.runde = 0;
    auto& b = busch;
    const auto& f = plan.kampf[kampf].f;
    const float mitte = f.mitte().z;
    const int st = int(stufe);
    b.pos = {f.a.x + BUSCH_AB + haltepunkt * BUSCH_RUNDE, mitte};
    const int blaetter[STUFEN] = {5, 3, 2, 2};
    b.voll = b.blaetter = blaetter[st] + (helfer ? 1 : 0) + std::min(pech, 3);
    b.t = b.dauer = 0;
    for (auto& g : ge)  // wer bis hierher hinterherlief, findet nur einen Busch
        if (g.lebt && (f.drin(g.pos) || (g.z != GZ::Schlaeft && !steht(g.art)))) {
            kuchenZurueck(g);
            melde(EA::Staub, g.pos, 1);
            g.lebt = false;
        }
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        if (sp[i].z == SZ::Blase) befreie(i, -1);
        if (laenge(sp[i].pos - b.pos) > 7) holen(i, b.pos + V2{-2.f, 0});
    }
    for (int r = haltepunkt; r < teile(); r++) {
        const float x0 = f.a.x + BUSCH_AB + r * BUSCH_RUNDE;
        const float quer = f.halb().z - 2.8f;  // seine Torte liegt weit abseits, der Umweg lohnt sich
        const int zahl = st < 2 ? 1 : 2;
        for (int n = 0; n < zahl; n++) {
            const float v = (r + n) % 2 ? -1.f : 1.f;
            const V2 o{x0 + (zahl == 1 ? 15.f : 9.f + 11.f * float(n)), mitte + v * quer};
            b.waechter.push_back({o + V2{1.9f, .3f * v}});
            b.happen.push_back({o, HP_TORTE});
        }
        // Glocken am Stock, nie so, dass man nicht vorbeikommt. Erst ab Schwer trägt auch ein Käfer eine quer über den Weg
        const int laufen = st < 2 ? 0 : r, stehen = st > 1 ? (r == 1 ? 1 : 2) : st + 1 + (r == 2);
        for (int k = 0, n = stehen + laufen; k < n; k++) {
            const float x = x0 + 8 + 17.f * (n > 1 ? float(k) / float(n - 1) : .35f);
            if (k % 2 && k / 2 < laufen) b.glocken.push_back({{x, mitte - 3.6f}, {x, mitte + 3.6f}});
            else {
                float z = zufall.f(-1.6f, 1.6f);
                for (auto& q : b.happen)  // die Torte bleibt erreichbar, ohne dass es klingelt
                    if (q.art == HP_TORTE && std::fabs(q.pos.x - x) < BG_R + 1.5f) z = q.pos.z > mitte ? -std::fabs(z) : std::fabs(z);
                b.glocken.push_back({{x, mitte + z}, {x, mitte + z}});
            }
        }
        float seite = r % 2 ? 1.f : -1.f;  // Leckereien im Zickzack
        for (float x = x0 + 4; x < x0 + BUSCH_RUNDE - 2; x += 5.2f, seite = -seite) {
            const V2 o{x, mitte + seite * zufall.f(.8f, 3.2f)};
            if (std::any_of(b.glocken.begin(), b.glocken.end(), [&](auto& g) { return !g.laeuft() && laenge(g.a - o) < BG_R + 1.5f; })) continue;
            if (std::none_of(b.happen.begin(), b.happen.end(), [&](auto& q) { return laenge(q.pos - o) < 2.6f; })) b.happen.push_back({o, int(zufall.n() % HP_TORTE)});
        }
    }
}
V2 Welt::buschSitz(int i) const {
    const int n = spielerzahl();
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    if (n == 1) return busch.pos;
    if (n == 2) return busch.pos + V2{nr ? -.55f : .55f, nr ? -.1f : .1f};
    return busch.pos + V2{nr < 2 ? .6f : -.6f, nr % 2 ? .5f : -.5f};
}
V2 Welt::buschEule(int nr) const { return eulenOrt(plan.kampf[kampf].f, nr); }
void Welt::buschHeld(int i, const Eingabe& e, bool neuA) {
    auto& p = sp[i];
    auto& b = busch;
    p.z = SZ::Frei;
    p.schub = {}, p.ladung = 0, p.laeuft = p.rennt = p.stein = p.halten = false, p.schutz = 0;
    const V2 s = buschSitz(i);
    if (b.fertig > 0 && b.fertig <= BUSCH_HATSCHI) return void(p.pos = s);  // Haaa … haaa …
    if (b.fertig > 0) {  // draußen! Alle hüpfen heraus
        const V2 hin = s + V2{2.6f, 0} + (s - b.pos) * 1.2f;
        p.pos = p.pos + (hin - p.pos) * .09f;
        p.blick = {1, 0};
        return;
    }
    p.laeuft = schleicht(b);
    if (spiel.t == 0 && laenge(s - p.pos) > .3f) {  // schnell drunter. Wer weit weg steht, läuft schneller, damit er zum Start da ist
        p.blick = norm(s - p.pos), p.laeuft = true;
        p.pos = p.pos + p.blick * std::min(laenge(s - p.pos), std::max(.11f, laenge(s - p.pos) / float(std::max(6, wellenPause - 4))));
        return;
    }
    p.pos = s;
    b.schiebt[i] = laenge(e.weg) > .3f ? e.weg : V2{};
    if (laenge(b.schiebt[i]) > 0) p.blick = norm(p.blick + norm(e.weg) * .3f);
    if (!neuA || b.ruft[i] > 0 || b.erwischt || spiel.runde == 0) return;
    b.ruft[i] = RUF;  // Miau! Quak! Muh!
    melde(EA::BuschRuft, p.pos, float(i));
    if (b.eule != EU::Weg) b.gerufen = true;  // auch schon, während sie sich umdreht
}
// Zu mehreren zählt immer der Langsamste, und nach einem Neustart darf es leichter gehen: Die Eule dreht sich träger
int Welt::buschLuft() const { return stufe == Stufe::Hardcore ? 0 : (spielerzahl() - 1) * 5 + std::min(pech, 4) * 6; }
void Welt::buschErwischt(V2 wer) {
    auto& b = busch;
    b.patzer++, b.erwischt = 1, b.gesehen = 0;
    b.v = {};
    if (b.blaetter > 1 || stufe != Stufe::Leicht) b.blaetter--;
    melde(EA::BuschErwischt, b.pos, float(b.blaetter), El::Kein, wer);
}
bool Welt::buschSpiel() {
    auto& s = spiel;
    auto& b = busch;
    const auto& f = plan.kampf[kampf].f;
    const int st = int(stufe);
    if (b.fertig > 0) {
        if (b.fertig == BUSCH_HATSCHI) melde(EA::BuschNiest, b.pos);
        return ++b.fertig < 170;
    }
    if (s.runde == 0) {
        s.runde = haltepunkt + 1;
        b.eule = EU::Weg, b.t = 0, b.dauer = EULE_RUHE[st];
        melde(EA::SpielRunde, b.pos, float(s.runde));
    }
    if (b.erwischt > 0) {  // alle rütteln am Busch, dann ziehen sie kopfschüttelnd ab
        // ... und tragen ihn ein Stück zurück. Einfach durchrennen lohnt sich also nicht
        const float ab = f.a.x + BUSCH_AB + (s.runde - 1) * BUSCH_RUNDE, zurueck = st ? 7 : 14;
        if (b.erwischt > 40 && b.erwischt < 110) b.pos.x = std::max(ab, b.pos.x - zurueck / 69);
        if (++b.erwischt < 130) return true;  // auf Leicht gibt es kaum Neustarts, dafür dauert es
        b.erwischt = 0;
        if (b.blaetter <= 0) {
            neuerVersuch();
            return true;
        }
        b.eule = EU::Weg, b.finte = false, b.t = 0, b.dauer = EULE_RUHE[st] / 2;
        return true;
    }
    // Schieben: der Durchschnitt aller, die gerade noch geschoben haben. Hört zu viert einer zu spät auf, halten
    // die anderen den Busch fest. Schieben Menschen mit, halten sich die Computerfreunde heraus
    bool mensch = false;
    for (int i = 0; i < MAX_SPIELER; i++) mensch |= !sp[i].computer && dabei(i);  // wer lange nichts tut, zählt nicht
    V2 hin{};
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv || (mensch && sp[i].computer)) continue;
        if (laenge(b.schiebt[i]) > 0) hin = hin + b.schiebt[i], b.dabei[i] = 50;
        if (b.dabei[i] > 0) b.dabei[i]--, n++;
    }
    if (n) hin = hin * (1.f / n);
    const float tempo[STUFEN] = {3.7f, 3.5f, 3.3f, 3.2f};
    const float schnell = tempo[st] * (1 + RENNT * spiel.eile);
    const bool los = laenge(hin) > laenge(b.v) / schnell;
    b.v = b.v + (hin * schnell - b.v) * (los ? .12f : .22f);
    if (laenge(hin) < .01f && laenge(b.v) < .05f) b.v = {};
    b.pos = b.pos + b.v * DT;
    const float ab =
        f.a.x + BUSCH_AB + (s.runde - 1) * BUSCH_RUNDE;  // zurück geht es nur bis zum Anfang des Abschnitts
    b.pos = {std::clamp(b.pos.x, ab, f.b.x - 2), std::clamp(b.pos.z, f.a.z + 1.6f, f.b.z - 1.6f)};
    b.weg += laenge(b.v) * DT;
    for (auto& q : b.happen) {
        if (q.weg || laenge(q.pos - b.pos) > 1.9f) continue;
        q.weg = true, b.satt++;
        melde(EA::BuschNascht, q.pos, float(q.art));
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, q.art == HP_TORTE ? 4 : 2);
        for (auto& v : b.waechter)  // „Mmm … Torte …"
            if (q.art == HP_TORTE && laenge(v.pos - q.pos) < 3) v.murmelt = 150, melde(EA::WaechterStutzt, v.pos);
    }
    for (int& q : b.ruft) q = std::max(0, q - 1);
    for (auto& g : b.glocken) {
        if (g.ruht > 0 && g.ruht--) continue;
        if (b.eule == EU::Schaut || laenge(b.glocke(g, takt) - b.pos) > BG_R) continue;  // wer schon stillhält, dem tut der Käfer nichts
        g.ruht = 150, b.geklingelt++;
        melde(EA::Glocke, b.glocke(g, takt), 0);
        if (b.eule != EU::Weg) continue;
        b.finte = b.gerufen = b.getaeuscht = false;  // „Hu? Was war das?“
        b.eule = EU::Ansage, b.t = 0, b.dauer = std::max(28, ansagezeit(EULE_DREHT[st]) * 3 / 4) + buschLuft();
        melde(EA::EuleDreht, buschEule(b.wo), float(b.dauer));
    }
    // Die Eule
    b.t++;
    if (b.eule == EU::Weg) {
        if (spiel.eile > .3f && schleicht(b) && takt % 4 == 0) b.t++;  // es raschelt
        int nah = 0;  // immer die nächste passt auf, ob davor oder dahinter
        for (int k = 1; k < 2 * teile(); k++)
            if (std::fabs(buschEule(k).x - b.pos.x) < std::fabs(buschEule(nah).x - b.pos.x)) nah = k;
        b.wo = nah;
        if (b.t >= b.dauer) {
            b.finte = st > 1 && s.runde > 1 && !b.getaeuscht && zufall.n() % 4 == 0;
            b.gerufen = false;
            b.getaeuscht = b.finte;
            b.eule = EU::Ansage, b.t = 0, b.dauer = ansagezeit(EULE_DREHT[st]) + buschLuft();
            melde(EA::EuleDreht, buschEule(b.wo), float(b.dauer));
        }
    } else if (b.eule == EU::Ansage) {
        if (b.finte && b.t > b.dauer * 6 / 10) {  // reingelegt!
            b.eule = EU::Weg, b.t = 0, b.dauer = EULE_RUHE[st] / 2, b.finte = false;
            melde(EA::EuleFinte, buschEule(b.wo));
        } else if (b.t >= b.dauer) {
            const int schaut[STUFEN] = {130, 130, 135, 140};
            b.eule = EU::Schaut, b.t = 0, b.dauer = schaut[st] + int(zufall.n() % 50), b.gesehen = 0;
            melde(EA::EuleSchaut, buschEule(b.wo));
        }
    } else {
        const int nachsicht[STUFEN] = {22, 12, 8, 5};
        if (schleicht(b) && ++b.gesehen > nachsicht[st]) {
            buschErwischt(buschEule(b.wo));
            return true;
        }
        if (b.t > 45 && b.gerufen) {  // ach, nur ein Tier
            b.eule = EU::Weg, b.t = 0, b.dauer = EULE_RUHE[st] + int(zufall.n() % 90);
            melde(EA::EuleGlaubt, buschEule(b.wo), float(spielerzahl()));
        } else if (b.t >= b.dauer) {
            b.eule = EU::Weg, b.t = 0, b.dauer = EULE_RUHE[st] + int(zufall.n() % 90);
            melde(EA::EuleWeg, buschEule(b.wo));
        }
    }
    for (auto& q : b.waechter) q.murmelt = std::max(0, q.murmelt - 1);
    const float da = b.pos.x - f.a.x - BUSCH_AB;
    if (da >= s.runde * BUSCH_RUNDE) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, 14);
        if (s.runde == teile()) {
            b.fertig = 1;
            for (auto& p : sp) p.z = p.aktiv ? SZ::Frei : p.z;
            melde(EA::BuschFertig, b.pos, float(b.patzer));
            return true;
        }
        haltepunkt = s.runde++;
        b.blaetter = std::min(b.voll, b.blaetter + 1);
        melde(EA::SpielRunde, b.pos, float(s.runde));
    }
    return true;
}
Eingabe Welt::buschComputer(int i, float koennen) const {
    Eingabe e;
    const auto& b = busch;
    if (b.erwischt || b.fertig || spiel.runde == 0) return e;
    const uint32_t h = uint32_t(takt / 50) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const float w1 = float((h >> 7) % 1000) / 1000;
    if (b.eule == EU::Schaut && !b.gerufen && b.ruft[i] == 0 && b.t > 30 + i * 9 + int(40 * (1 - koennen)) && w1 < .1f + .4f * koennen) e.angriff = takt % 6 < 3;  // Miau!
    const int merkt =
        int((12 + 34 * (1 - koennen)) * (.7f + .9f * w1 * w1));  // so lange dauert es, bis er stehen bleibt
    if (b.eule != EU::Weg && b.t + (b.eule == EU::Schaut ? EULE_DREHT[int(stufe)] : 0) > merkt) return e;
    // die nächste Leckerei vor uns
    e.weg = {1, 0};
    const Leckerei* best = nullptr;
    for (auto& q : b.happen)
        if (!q.weg && q.pos.x > b.pos.x - 1 && q.pos.x < b.pos.x + 9 && (!best || q.pos.x < best->pos.x)) best = &q;
    if (best && float(int(best->pos.x * 13) % 100) < 35 + 65 * koennen) e.weg = norm(best->pos - b.pos);
    else e.weg.z = std::clamp(feldMitte().z - b.pos.z, -.4f, .4f);
    for (auto& g : b.glocken) {  // im Bogen um die Glocke, meistens
        const V2 d = b.glocke(g, takt + 25) - b.pos;
        if (g.ruht || d.x < -1 || d.x > 4.5f || std::fabs(d.z) > BG_R + .8f || float((h >> 17) % 1000) / 1000 > .5f + .6f * koennen) continue;
        const float hin = feldMitte().z - b.glocke(g, takt + 25).z, seite = std::fabs(d.z) > .5f ? (d.z > 0 ? -1.f : 1.f) : hin > 0 ? 1.f : -1.f;
        e.weg = norm(V2{d.x > 2.4f ? .8f : .25f, seite});
    }
    return e;
}
}  // namespace sim
