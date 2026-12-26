// „Das wandernde Gebüsch": Alle stecken unter einem Busch und schleichen an den Eulen vorbei. Schaut eine, heißt es
// stillhalten
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
constexpr int EULE_DREHT[STUFEN] = {76, 48, 44, 32};
constexpr float SPUR = 3.2f;
static bool schleicht(const Busch& b) { return laenge(b.v) > BUSCH_STILL; }
void Welt::buschStarten() {
    busch = Busch{};
    spiel.runde = 0;
    auto& b = busch;
    const auto& f = plan.kampf[kampf].f;
    const float mitte = f.mitte().z;
    const int st = int(stufe);
    b.pos = {f.a.x + BUSCH_AB + haltepunkt * BUSCH_RUNDE, mitte};
    const int blaetter[STUFEN] = {5, 4, 3, 2};
    b.voll = b.blaetter = blaetter[st] + (helfer ? 1 : 0) + std::min(pech, 3);
    b.t = b.dauer = 0;
    b.niesPause = 260;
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
    int zuletzt = 1;
    for (int r = haltepunkt; r < 3; r++) {
        const float x0 = f.a.x + BUSCH_AB + r * BUSCH_RUNDE;
        const float je = r + st > 2 ? 5.4f : 7.f;
        for (float x = x0 + 5; x < x0 + BUSCH_RUNDE - 2; x += je) {  // trockene Äste, eine Spur bleibt frei
            int frei = int(zufall.n() % 3);
            if (frei == zuletzt) frei = (frei + 1) % 3;
            if (std::abs(frei - zuletzt) == 2 && je < 6) frei = 1;
            zuletzt = frei;
            for (int n = 0; n < 3; n++)
                if (n != frei && (r || n == (frei + 1) % 3))
                    b.zweige.push_back({{x + zufall.f(-.4f, .4f), mitte + (n - 1) * SPUR + zufall.f(-.3f, .3f)}});
        }
        const int zahl = r == 0 ? 0 : st == 0 ? r - 1 : r;
        for (int n = 0; n < zahl; n++) {
            Waechter q;
            const float x = x0 + (zahl == 1 ? 15.f : 9.f + 11.f * n);
            q.von = {x, f.a.z + 1.2f}, q.nach = {x, f.b.z - 1.2f};
            if (n) std::swap(q.von, q.nach);
            q.pos = q.von;
            b.waechter.push_back(q);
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
    if (b.fertig > 0) {  // draußen! Alle hüpfen heraus
        const V2 hin = s + V2{2.6f, 0} + (s - b.pos) * 1.2f;
        p.pos = p.pos + (hin - p.pos) * .09f;
        p.blick = {1, 0};
        return;
    }
    p.laeuft = schleicht(b);
    if (spiel.t == 0 && laenge(s - p.pos) > .3f) {  // schnell drunter
        p.blick = norm(s - p.pos), p.laeuft = true;
        p.pos = p.pos + p.blick * std::min(laenge(s - p.pos), .11f);
        return;
    }
    p.pos = s;
    b.schiebt[i] = laenge(e.weg) > .3f ? e.weg : V2{};
    if (laenge(b.schiebt[i]) > 0) p.blick = norm(p.blick + norm(e.weg) * .3f);
    if (b.nies[i] > 0 && neuA) b.nies[i] = 0, melde(EA::NaseZu, p.pos, float(i)), gutschrift(i, 3);
}
// Zu mehreren zählt immer der Langsamste, und nach einem Neustart darf es leichter gehen: Die Eule dreht sich träger
int Welt::buschLuft() const { return stufe == Stufe::Hardcore ? 0 : (spielerzahl() - 1) * 5 + std::min(pech, 4) * 6; }
// Krach! Die Eule fährt herum
void Welt::buschLaerm() {
    auto& b = busch;
    if (b.eule == EU::Schaut) {
        b.t = std::min(b.t, b.dauer - 40);
        return;
    }
    if (b.eule == EU::Ansage && !b.finte) return;
    const int ansage[STUFEN] = {60, 44, 40, 26};
    b.eule = EU::Ansage, b.finte = false, b.t = 0, b.dauer = ansagezeit(ansage[int(stufe)]) + buschLuft();
    melde(EA::EuleDreht, buschEule(b.wo), float(b.dauer));
}
void Welt::buschErwischt(V2 wer) {
    auto& b = busch;
    b.patzer++, b.erwischt = 1, b.gesehen = 0;
    b.v = {};
    if (b.blaetter > 1 || stufe != Stufe::Leicht) b.blaetter--;
    b.nies = {};
    melde(EA::BuschErwischt, b.pos, float(b.blaetter), El::Kein, wer);
}
bool Welt::buschSpiel() {
    auto& s = spiel;
    auto& b = busch;
    const auto& f = plan.kampf[kampf].f;
    const int st = int(stufe);
    if (b.fertig > 0) return ++b.fertig < 100;
    if (s.runde == 0) {
        s.runde = haltepunkt + 1;
        b.eule = EU::Weg, b.t = 0, b.dauer = 200;
        melde(EA::SpielRunde, b.pos, float(s.runde));
    }
    if (b.erwischt > 0) {  // alle rütteln am Busch, dann ziehen sie kopfschüttelnd ab
        // ... und tragen ihn ein Stück zurück. Einfach durchrennen lohnt sich also nicht
        const float ab = f.a.x + BUSCH_AB + (s.runde - 1) * BUSCH_RUNDE, zurueck = st ? 6 : 10;
        if (b.erwischt > 40 && b.erwischt < 110) b.pos.x = std::max(ab, b.pos.x - zurueck / 69);
        if (++b.erwischt < (st ? 130 : 160)) return true;  // auf Leicht gibt es kaum Neustarts, dafür dauert es
        for (auto& q : b.zweige) q.weg |= std::fabs(q.pos.x - b.pos.x) < 1.3f && std::fabs(q.pos.z - b.pos.z) < 2;
        b.erwischt = 0;
        if (b.blaetter <= 0) {
            neuerVersuch();
            return true;
        }
        b.eule = EU::Weg, b.finte = false, b.t = 0, b.dauer = 150;
        for (auto& q : b.waechter) q.gaehnt = 260;  // der hat genug gesehen
        return true;
    }
    // Schieben: der Durchschnitt aller, die gerade noch geschoben haben. Hört zu viert einer zu spät auf, halten
    // die anderen den Busch fest. Schieben Menschen mit, halten sich die Computerfreunde heraus
    bool mensch = false;
    for (auto& p : sp) mensch |= p.aktiv && !p.computer;
    V2 hin{};
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv || (mensch && sp[i].computer)) continue;
        if (laenge(b.schiebt[i]) > 0) hin = hin + b.schiebt[i], b.dabei[i] = 50;
        if (b.dabei[i] > 0) b.dabei[i]--, n++;
    }
    if (n) hin = hin * (1.f / n);
    const float tempo[STUFEN] = {3.7f, 3.5f, 3.3f, 3.2f};
    const bool los = laenge(hin) > laenge(b.v) / tempo[st];
    b.v = b.v + (hin * tempo[st] - b.v) * (los ? .12f : .22f);
    if (laenge(hin) < .01f && laenge(b.v) < .05f) b.v = {};
    b.pos = b.pos + b.v * DT;
    const float ab =
        f.a.x + BUSCH_AB + (s.runde - 1) * BUSCH_RUNDE;  // zurück geht es nur bis zum Anfang des Abschnitts
    b.pos = {std::clamp(b.pos.x, ab, f.b.x - 2), std::clamp(b.pos.z, f.a.z + 1.6f, f.b.z - 1.6f)};
    b.weg += laenge(b.v) * DT;
    for (auto& q : b.zweige) {
        if (q.weg || std::fabs(q.pos.x - b.pos.x) > .9f || std::fabs(q.pos.z - b.pos.z) > 1.7f || !schleicht(b))
            continue;
        q.weg = true;
        melde(EA::ZweigKnackt, q.pos);
        buschLaerm();
    }
    // Die Eule
    b.t++;
    if (b.eule == EU::Weg) {
        int nah = 0;  // immer die nächste vor uns passt auf
        for (int k = 1; k < BUSCH_EULEN; k++)
            if (std::fabs(buschEule(k).x - b.pos.x - 4) < std::fabs(buschEule(nah).x - b.pos.x - 4)) nah = k;
        b.wo = nah;
        if (b.t >= b.dauer) {
            b.finte = st > 0 && s.runde > 1 && !b.getaeuscht && zufall.n() % 3 == 0;
            b.getaeuscht = b.finte;
            b.eule = EU::Ansage, b.t = 0, b.dauer = ansagezeit(EULE_DREHT[st]) + buschLuft();
            melde(EA::EuleDreht, buschEule(b.wo), float(b.dauer));
        }
    } else if (b.eule == EU::Ansage) {
        if (b.finte && b.t > b.dauer * 6 / 10) {  // reingelegt!
            b.eule = EU::Weg, b.t = 0, b.dauer = 40 + int(zufall.n() % 50), b.finte = false;
            melde(EA::EuleFinte, buschEule(b.wo));
        } else if (b.t >= b.dauer) {
            const int schaut[STUFEN] = {70, 80, 95, 110};
            b.eule = EU::Schaut, b.t = 0, b.dauer = schaut[st] + int(zufall.n() % 50), b.gesehen = 0;
            melde(EA::EuleSchaut, buschEule(b.wo));
        }
    } else {
        const int nachsicht[STUFEN] = {22, 12, 8, 5};
        if (schleicht(b) && ++b.gesehen > nachsicht[st]) {
            buschErwischt(buschEule(b.wo));
            return true;
        }
        if (b.t >= b.dauer) {
            const int ruhe[STUFEN] = {170, 135, 105, 85};
            b.eule = EU::Weg, b.t = 0, b.dauer = ruhe[st] + int(zufall.n() % 90);
            melde(EA::EuleWeg, buschEule(b.wo));
        }
    }
    // Nachtwächter kreuzen den Weg. Steht der Busch still, ist er nur ein Busch
    for (auto& q : b.waechter) {
        if (q.gaehnt > 0) q.gaehnt--;
        const float weit = laenge(q.pos - b.pos);
        if (q.stutzt > 0) {
            if (--q.stutzt == 0) std::swap(q.von, q.nach), q.gaehnt = 170;  // nur ein Busch. Er schaut erst einmal weg
        } else {
            const V2 d = q.nach - q.pos;
            if (weit < 2.1f && punkt(norm(b.pos - q.pos), norm(d)) > .2f)
                q.stutzt = 60, melde(EA::WaechterStutzt, q.pos);
            else if (laenge(d) < .1f)
                std::swap(q.von, q.nach);
            else
                q.pos = q.pos + norm(d) * ((1.3f + .15f * st) * DT);
        }
        const int nachsicht[STUFEN] = {30, 18, 11, 7};
        if (q.gaehnt == 0 && weit < WAECHTER_WEIT && schleicht(b)) {
            if (++q.sieht > nachsicht[st]) {
                q.sieht = 0;
                buschErwischt(q.pos);
                return true;
            }
        } else
            q.sieht = std::max(0, q.sieht - 1);
    }
    // Blätter kitzeln in der Nase
    if (s.runde >= (st ? 2 : 3)) {
        bool kitzelt = false;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (b.nies[i] > 0) {
                kitzelt = true;
                if (--b.nies[i] == 0) melde(EA::NaseNiest, sp[i].pos, float(i)), buschLaerm();
            }
        if (!kitzelt && --b.niesPause <= 0) {
            const int zeit[STUFEN] = {190, 140, 105, 75};
            for (int k = 1; k <= MAX_SPIELER; k++) {  // reihum
                const int i = (b.niest + k) % MAX_SPIELER;
                if (!sp[i].aktiv) continue;
                b.niest = i, b.nies[i] = zeit[st];
                melde(EA::NaseKitzelt, sp[i].pos, float(i));
                break;
            }
            b.niesPause = 230 + int(zufall.n() % 160);
        }
    }
    const float da = b.pos.x - f.a.x - BUSCH_AB;
    if (da >= s.runde * BUSCH_RUNDE) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, 14);
        if (s.runde == 3) {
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
    if (b.nies[i] > 0) {
        const int merkt = int(24 + 50 * (1 - koennen));
        const int zeit[STUFEN] = {190, 140, 105, 75};
        if (zeit[int(stufe)] - b.nies[i] > merkt && w1 < .5f + .5f * koennen) e.angriff = takt % 6 < 3;
    }
    const int merkt =
        int((12 + 34 * (1 - koennen)) * (.7f + .9f * w1 * w1));  // so lange dauert es, bis er stehen bleibt
    if (b.eule != EU::Weg && b.t + (b.eule == EU::Schaut ? EULE_DREHT[int(stufe)] : 0) > merkt) return e;
    for (auto& q : b.waechter)
        if (q.gaehnt < 30 && laenge(q.pos - b.pos) < WAECHTER_WEIT + .3f + .9f * koennen) return e;
    // die Spur ohne Äste
    const float mitte = feldMitte().z;
    float best = 1e9f, z = mitte;
    for (int n = 0; n < 3; n++) {
        const float q = mitte + (n - 1) * SPUR;
        float wert = std::fabs(q - b.pos.z);
        for (auto& a : b.zweige)
            if (const float dx = a.pos.x - b.pos.x; !a.weg && dx > -.8f && dx < 5 && std::fabs(a.pos.z - q) < 1.9f)
                wert += (w1 < .35f + .65f * koennen ? 12 : 0) * (dx < 3.5f ? 1.f : .5f);
        if (wert < best) best = wert, z = q;
    }
    bool davor = false;  // erst hinüber, dann weiter
    for (auto& a : b.zweige)
        if (const float dx = a.pos.x - b.pos.x; !a.weg && dx > .5f && dx < 2.2f && std::fabs(a.pos.z - b.pos.z) < 1.9f)
            davor = true;
    const float dz = z - b.pos.z;
    e.weg = {davor && std::fabs(dz) > .4f ? 0.f : 1.f, std::clamp(dz, -1.f, 1.f)};
    if (laenge(e.weg) > 1) e.weg = norm(e.weg);
    return e;
}
}  // namespace sim
