// „Ohne Bremse!": Omas Karren saust bergab. Alle fahren mit, lenken mit ihrem Gewicht und hüpfen zusammen
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
constexpr float FAHRT_AB = 6, SPUR = 2.8f;               // hier geht es los, so weit liegen die drei Spuren auseinander
static float rampeAb(int teile) { return FAHRT_AB + float(teile) * FAHRT_RUNDE + 3; }  // Kante der Rampe
constexpr int FLUG = 92, KUCHEN_LUFT = 80;
constexpr float FELS_HOCH = 1.9f;  // höher als ein einfacher Hüpfer
static V2 sitz(int i) { return {i < 2 ? 1.15f : -1.15f, i % 2 ? 1.f : -1.f}; }
int Welt::fahrtDauer() const { return fahrt.flug ? FLUG : fahrt.zwei ? int(float(fahrtHops()) * (.5f + std::sqrt(.25f + fahrt.ab / 7))) : fahrtHops(); }  // aus der Höhe fällt er länger
float Welt::fahrtHoehe() const {  // so hoch ist der Karren gerade
    if (fahrt.hops < 0) {         // unten auf der Wiese oder schon auf der Rampe
        const float u = (karren.pos.x - plan.kampf[kampf].f.a.x - rampeAb(teile())) / FAHRT_RAMPE + 1;
        return fahrt.aus || u < 0 ? 0 : FAHRT_KANTE * std::min(1.f, u * u);
    }
    const float f = float(fahrt.hops) / float(fahrt.flug ? FLUG : fahrtHops());
    return fahrt.flug ? FAHRT_KANTE * (1 - f) + 13.6f * f * (1 - f) : flacher(std::max(0.f, (fahrt.zwei ? fahrt.ab : 0) + 7 * f * (1 - f)));
}
V2 Welt::fahrtSitz(int i) const {
    int nr = 0;  // wer mitfährt, verteilt sich. Allein in der Mitte vorn
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    V2 s = spielerzahl() == 1 ? V2{1.15f, 0} : sitz(nr);
    s.z += .4f * fahrt.lehnt[i];
    const V2 b = karren.blick;
    return karren.pos + b * s.x + V2{-b.z, b.x} * s.z;
}
void Welt::fahrtStarten() {
    fahrt = Fahrt{};
    karren.rad = 0;
    fahrt.strecke.reserve(160);
    const auto& f = plan.kampf[kampf].f;
    const float mitte = f.mitte().z;
    if (haltepunkt || laenge(karren.pos - V2{f.a.x + FAHRT_AB, mitte}) > 1.6f)  // beim ersten Mal steht er schon da
        karren.pos = {f.a.x + FAHRT_AB + haltepunkt * FAHRT_RUNDE, mitte};
    karren.blick = {1, 0};
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && laenge(sp[i].pos - karren.pos) > 6) sp[i].pos = fahrtSitz(i);
    const float takt[STUFEN] = {1.8f, 1.42f, 1.04f, .92f};  // Sekunden zwischen zwei Aufgaben
    auto lege = [&](FD a, float x, float z) { fahrt.strecke.push_back({a, {x, z}}); };
    auto spur = [&](int n) { return mitte + (n - 1) * SPUR; };
    float x = f.a.x + FAHRT_AB + haltepunkt * FAHRT_RUNDE + 15;
    int zuletzt = 1;  // freie Spur davor
    const int ende = teile() - 1;  // auf dem letzten Stück fehlt ein Rad
    for (int r = haltepunkt; r <= ende; r++) {
        const float x0 = f.a.x + FAHRT_AB + r * FAHRT_RUNDE, je = fahrtTempo(r) * takt[int(stufe)];
        int letzte = -1, nr = 0;
        // Was hinten übersteht, schiebt den Anfang des nächsten Abschnitts weiter. Vor der Rampe bleibt es frei
        const float bis = x0 + FAHRT_RUNDE - (r < ende ? 5 : 18);
        if (r > haltepunkt)
            x += (fahrtTempo(r) - fahrtTempo(r - 1)) * takt[int(stufe)] * 1.4f;  // jetzt ist er schneller
        for (x = std::max(x, x0 + 5); x < bis; nr++) {
            // Zuerst ein Tor, dann ein Stamm. Danach gemischt, nie zweimal dasselbe
            int was = nr == 0 ? 0 : nr == 1 ? 2 : int(zufall.n() % (r ? 5 : 4));
            if (was == letzte) was = (was + 1) % (r ? 5 : 4);
            if (r == ende && x + (was == 4 ? je : was == 1 ? je * .6f : was == 3 ? 3.2f : 0) > bis) was = 2;
            letzte = was;
            int frei = int(zufall.n() % 3);
            if (stufe != Stufe::Leicht && frei == 1 && zuletzt == 1) frei = int(zufall.n() % 2) * 2;  // nur geradeaus reicht nicht
            if (r == ende && std::abs(frei - zuletzt) == 2) frei = 1;  // mit drei Rädern nicht ganz hinüber
            zuletzt = frei;
            const int neben = (frei + 1 + int(zufall.n() % 2)) % 3, rest = 3 - frei - neben;
            if (was == 0 || was == 4) {  // nur eine Spur ist frei, die Sterne zeigen welche
                if (was == 4) lege(FD::Stamm, x, mitte), x += je;
                lege(FD::Fels, x, spur(neben)), lege(FD::Fels, x + .6f, spur(rest));
                for (int k = 0; k < 3; k++) lege(FD::Stern, x - 1.5f + k * 1.5f, spur(frei));
            } else if (was == 1) {  // Slalom
                lege(FD::Fels, x, spur(neben)), lege(FD::Fels, x + je * .6f, spur(rest));
                lege(FD::Stern, x, spur(rest)), lege(FD::Stern, x + je * .6f, spur(neben));
                x += je * .6f;
            } else if (was == 2) {
                lege(FD::Stamm, x, mitte);
                for (int k = 0; k < 3; k++) lege(FD::Stern, x + 3 + k * 1.5f, spur(frei));
            } else {  // Schleime mitten auf dem Weg: hinein, das gibt Schwung
                for (int k = 0; k < 3; k++) lege(FD::Schleim, x + k * 1.6f, spur(frei) + zufall.f(-.5f, .5f));
                lege(FD::Fels, x + 1, spur(neben));
                x += 3;
            }
            x += je;
        }
    }
}
float Welt::fahrtTempo(int runde) const {
    const float basis[3] = {7.6f, 9.f, 9.8f}, mal[STUFEN] = {.82f, 1.06f, 1.38f, 1.5f};
    return basis[std::clamp(runde, 0, 2)] * mal[int(stufe)];
}
// Lehnen mit dem Stick, hüpfen mit A, B oder Y, in der Luft noch einmal wie zu Fuß. Mehr gibt es unterwegs nicht zu tun
void Welt::fahrtHeld(int i, const Eingabe& e, bool huepft) {
    auto& p = sp[i];
    p.z = SZ::Frei;
    p.schub = {}, p.ladung = 0, p.laeuft = p.rennt = p.stein = false;
    p.blick = karren.blick;
    fahrt.lehnt[i] += (std::clamp(e.weg.z * 1.3f, -1.f, 1.f) - fahrt.lehnt[i]) * .2f;
    const V2 s = fahrtSitz(i);
    if (spiel.t == 0 && laenge(s - p.pos) > .3f)
        p.pos = p.pos + norm(s - p.pos) * std::min(laenge(s - p.pos), .12f);  // aufsteigen
    else
        p.pos = s;
    p.schutz = 0, p.halten = false;
    if (fahrt.jubelt[size_t(i)] > 0) fahrt.jubelt[size_t(i)]--;
    if (huepft && fahrt.flug && !fahrt.jubelt[size_t(i)]) fahrt.jubelt[size_t(i)] = 14, melde(EA::KarrenJubelt, p.pos, float(i));  // Juhu!
    if (!huepft || fahrt.umgekippt || fahrt.aus || spiel.t <= 0) return;
    fahrt.bereit = i, fahrt.merkt = 18;  // springt sofort, in talfahrt()
}
// Kommt gleich ein Stamm? Solange das so ist, kommt er mit einem Sprung hinüber
bool Welt::fahrtStamm() const {
    const float weit = std::max(4.f, fahrt.tempo) * float(fahrtHops()) * .9f * DT - 1.1f;
    for (auto& h : fahrt.strecke)
        if (const float dx = h.pos.x - karren.pos.x; h.art == FD::Stamm && !h.weg && dx > 1.3f && dx < weit)
            return true;
    return false;
}
void Welt::fahrtRumst() {
    auto& r = fahrt;
    auto& k = karren;
    const float mitte = feldMitte().z;
    const bool wieder = stufe >= Stufe::Mittel && r.seit < 5 * TAKT;  // schon wieder: Da fallen gleich zwei Kuchen herunter
    r.wackelt = 80, r.schwung = 0, r.seit = 0, r.tempo *= stufe == Stufe::Leicht ? .55f : .2f;
    melde(EA::KarrenRumst, k.pos + V2{1.4f, 0}, float(k.kuchen));
    if (k.kuchen > 0) {  // ein Kuchen fliegt voraus. Wer unter ihm durchfährt, fängt ihn wieder
        k.kuchen--;
        if (wieder && k.kuchen > 0) k.kuchen--, melde(EA::KuchenWeg, k.pos - k.blick * 1.6f);
        V2 hin{k.pos.x + fahrtTempo(spiel.runde - 1) * 1.3f, mitte};
        float best = 1e9f;
        const bool rampe = hin.x > feldMitte().x - feldHalb().x + rampeAb(teile()) - 16;  // dort hält er sich in der Mitte
        for (int n = 0; n < 3 && !rampe; n++) {
            const float z = mitte + (n - 1) * SPUR;
            float wert = std::fabs(z - k.pos.z) + (std::fabs(z - k.pos.z) < 1 ? 3 : 0);  // etwas lenken muss man schon
            for (auto& h : r.strecke)
                if (!h.weg && h.art == FD::Fels && std::fabs(h.pos.x - hin.x) < 5 && std::fabs(h.pos.z - z) < 1.5f)
                    wert += 20;
            if (wert < best) best = wert, hin.z = z;
        }
        r.strecke.push_back({FD::Kuchen, hin, false, -KUCHEN_LUFT, k.pos});
        return;
    }
    const int puffer[STUFEN] = {6, 0, 0, 0};
    if (++r.patzer > (gelenkt() ? puffer[int(stufe)] + pech : 0)) {
        r.umgekippt = 1, r.tempo = 0, r.hops = -1;
        melde(EA::KarrenKippt, k.pos);
    }
}
bool Welt::talfahrt() {
    auto& s = spiel;
    auto& r = fahrt;
    auto& k = karren;
    const auto& f = plan.kampf[kampf].f;
    const float mitte = f.mitte().z, xe = f.b.x - 4, rampe = f.a.x + rampeAb(teile());
    if (r.umgekippt) {
        if (++r.umgekippt > 110) r.umgekippt = 0, neuerVersuch();
        return true;
    }
    if (s.runde <= haltepunkt) s.runde = haltepunkt + 1, melde(EA::SpielRunde, k.pos, float(s.runde));
    if (r.wackelt > 0) r.wackelt--;
    r.seit++;
    if (r.ruhe > 0) r.ruhe--;
    r.schwung = std::max(0.f, r.schwung - .012f);
    if (s.runde == teile() && !k.rad) k.rad = 1;
    if (k.rad == 1 && k.pos.x > f.a.x + FAHRT_AB + (float(s.runde) - .5f) * FAHRT_RUNDE) k.rad = 2, melde(EA::KarrenKuchenrad, k.pos);  // auf halbem Weg hat Oma eine Idee
    // Tempo und Lenkung
    float soll = (fahrtTempo(s.runde - 1) + r.schwung) * eilig() * (r.wackelt > 30 ? stufe == Stufe::Leicht ? .6f : .35f : 1.f), lenk = 0;
    if (r.merkt > 0 && r.hops < 0 && r.ruhe <= 0 && !r.aus) melde(EA::KarrenHuepft, k.pos, float(r.bereit)), r.hops = 0, r.merkt = 0, r.zwei = false;
    // In der Luft noch einmal. Dicht über dem Boden ist schon der nächste Sprung gemeint
    if (r.merkt > 0 && r.hops > 3 && !r.zwei && !r.flug && (r.hops < fahrtHops() / 2 || fahrtHoehe() > .5f)) {
        r.ab = fahrtHoehe(), r.zwei = true, r.hops = 0, r.merkt = 0;
        melde(EA::KarrenHuepft, k.pos, float(r.bereit), El::Kein, {1, 0});
    }
    if (r.merkt > 0 && --r.merkt == 0) r.bereit = -1;
    float summe = 0;  // Wer nicht lenkt, bremst die anderen nicht aus. Gegeneinander hebt es sich auf
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) lenk += r.lehnt[i], summe += std::fabs(r.lehnt[i]);
    lenk /= std::max(1.f, summe);
    if (r.aus && r.hops < 0) soll = std::max(1.6f, (xe - k.pos.x) * 1.1f);
    r.tempo += std::clamp(soll - r.tempo, r.aus ? -.4f : -.2f, .11f);
    float hin =
        lenk * 6.8f + (s.runde == teile() ? (stufe == Stufe::Leicht ? 1.f : 1.7f) * (k.rad == 2 ? .5f : 1.f) : 0);  // ein Rad fehlt: es zieht zur Seite, mit dem Kuchenrad nur noch halb so stark
    if (r.aus || k.pos.x > rampe - 13)
        hin = (mitte - k.pos.z) * (r.aus ? 1.6f : 2.6f);  // die Rampe fängt den Karren ein
    r.quer += (hin - r.quer) * (r.hops >= 0 && !r.aus ? .05f : .11f);
    const float vorher = k.pos.x;
    k.pos = k.pos + V2{r.tempo, r.quer} * DT;
    const float rand = 1.9f;
    if (k.pos.z < f.a.z + rand || k.pos.z > f.b.z - rand) {
        k.pos.z = std::clamp(k.pos.z, f.a.z + rand, f.b.z - rand);
        if (std::fabs(r.quer) > 2.5f) melde(EA::KarrenKratzt, k.pos + V2{0, k.pos.z < mitte ? -1.2f : 1.2f});
        r.quer = 0;
    }
    k.tempo = r.tempo, k.strecke += r.tempo * DT;
    k.blick = norm(k.blick + (norm({std::max(4.f, r.tempo), r.quer * .7f}) - k.blick) * .2f);
    if (r.hops >= 0 && ++r.hops > fahrtDauer()) {
        melde(EA::KarrenLandet, k.pos, r.flug ? 1.f : 0.f);
        r.hops = -1, r.ruhe = 8, r.flug = r.zwei = false;
    }
    if (!r.aus && vorher < rampe && k.pos.x >= rampe) {  // zum Schluss der große Sprung
        r.aus = r.flug = true, r.zwei = false, r.hops = 0, r.wackelt = 0;
        r.tempo = std::max(r.tempo, 8.5f);
        melde(EA::KarrenHuepft, k.pos, -1);
    }
    // Abschnitt geschafft: Von hier geht es nach einem Unfall weiter
    if (s.runde < teile() && k.pos.x > f.a.x + FAHRT_AB + s.runde * FAHRT_RUNDE) {
        if (gelenkt()) haltepunkt = s.runde;
        s.runde++;
        k.vorher = std::max(k.kuchen, std::min(k.vorher, 1));
        melde(EA::SpielRunde, k.pos, float(s.runde));
    }
    const float hoch = fahrtHoehe(), fang[STUFEN] = {2.f, 1.7f, 1.4f, 1.2f};
    for (size_t n = 0; n < r.strecke.size(); n++) {  // ein Rums hängt hinten einen Kuchen an
        auto& h = r.strecke[n];
        if (h.weg) continue;
        h.t++;
        const float dx = h.pos.x - k.pos.x, dz = std::fabs(h.pos.z - k.pos.z);
        if (dx < -4) {
            h.weg = true;
            if (h.art == FD::Kuchen) melde(EA::KuchenWeg, h.pos);
            continue;
        }
        switch (h.art) {
            case FD::Fels:
                if (r.aus || std::fabs(dx) > 2.f || dz > 1.75f || hoch > FELS_HOCH) break;  // mit dem Doppelsprung geht es darüber
                h.weg = true;
                melde(EA::Splittern, h.pos);
                if (r.wackelt > 0) {  // tut nicht noch einmal weh, aber durch nichts fährt man einfach hindurch
                    r.quer = k.pos.z < h.pos.z ? -3.f : 3.f;
                    melde(EA::KarrenKratzt, h.pos);
                    break;
                }
                fahrtRumst();
                return true;
            case FD::Stamm:
                if (r.wackelt > 0 && !r.aus && r.hops < 0 && dx > 0 && dx < 1.6f)  // er holpert darüber
                    h.t = -300, r.hops = 0, r.zwei = false, melde(EA::KarrenKratzt, h.pos);
                if (r.wackelt > 0 || h.t < 0 || r.aus || std::fabs(dx) > 1.f || hoch > .35f) break;
                h.weg = true;
                fahrtRumst();
                return true;
            case FD::Schleim:
                if (std::fabs(dx) > 2.f || dz > 1.8f || hoch > .8f) break;
                h.weg = true;
                r.schwung = std::min(2.4f, r.schwung + .7f);
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (sp[i].aktiv) gutschrift(i, 1);
                melde(EA::KarrenPlatsch, h.pos, float(n % 3));
                break;
            case FD::Stern:
                if (std::fabs(dx) > 1.8f || dz > 1.7f) break;
                h.weg = true;
                r.sterne++;
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (sp[i].aktiv) gutschrift(i, 1);
                melde(EA::SternDa, h.pos, float(r.sterne));
                break;
            case FD::Kuchen:
                if (h.t < -14 || std::fabs(dx) > 2.f || dz > fang[int(stufe)]) break;
                h.weg = true;
                k.kuchen++;
                melde(EA::KuchenHeim, h.pos, 0, El::Kein, k.pos);
                melde(EA::KuchenFang, h.pos);
                break;
        }
    }
    if (k.pos.x < xe - .05f) return true;
    for (int n = 0; n < int(plan.weg.size()); n++)
        if (laenge(plan.weg[n] - V2{xe, mitte}) < 1.1f) k.nr = n, k.pos = plan.weg[n];
    k.tempo = 0;
    return false;
}
// Computerfreunde: Für jede Stelle quer zum Weg abwägen, was dort kommt
Eingabe Welt::fahrtComputer(int i, float koennen) const {
    Eingabe e;
    if (fahrt.flug) return e.hoch = (takt + i * 13) % 52 < 3, e;  // Juhu!
    const auto& k = karren;
    const auto& f = plan.kampf[kampf].f;
    const float weit = std::max(6.f, fahrt.tempo) * (.8f + .7f * koennen);
    const int runde = takt / 24;  // wer wenig kann, sieht manchmal nicht hin
    auto wuerfel = [&](int a, int b) {
        const uint32_t h = uint32_t(a) * 73856093u ^ uint32_t(b) * 19349663u ^ uint32_t(i + 1) * 83492791u;
        return float((h >> 7) % 1000) / 1000;
    };
    float best = 1e9f, hin = k.pos.z;
    for (float z = f.a.z + 2; z <= f.b.z - 2; z += .6f) {
        float wert = std::fabs(z - k.pos.z) * .5f;
        for (auto& h : fahrt.strecke) {
            const float dx = h.pos.x - k.pos.x, dz = std::fabs(h.pos.z - z);
            if (h.weg || dx < -1.5f || dx > weit) continue;
            if (h.art == FD::Fels && dz < 2.4f) wert += (2.6f - dz) * 40 * (1.3f - dx / weit);
            if (h.art == FD::Kuchen && dz < 1.5f) wert -= 25;
            if ((h.art == FD::Stern || h.art == FD::Schleim) && dz < 1.4f) wert -= 2.5f;
        }
        if (wert < best) best = wert, hin = z;
    }
    if (wuerfel(runde, 1) > .45f + .6f * koennen) return e;
    const float d = hin - k.pos.z;
    e.weg.z = std::clamp(d * 1.1f + (spiel.runde == teile() ? -.22f : 0.f), -1.f, 1.f);
    for (size_t n = 0; n < fahrt.strecke.size(); n++) {
        auto& h = fahrt.strecke[n];
        const float dx = h.pos.x - k.pos.x;
        if (h.art == FD::Stamm && !h.weg && dx > 1 && dx < fahrt.tempo * .24f + 1.5f && fahrt.hops < 0 && fahrt.merkt <= 0 &&
            wuerfel(int(h.pos.x), 7) < .35f + .7f * koennen)
            e.angriff = takt % 2;
    }
    return e;
}
}  // namespace sim
