// Schlittenfahrt in 3-1: Jeder sitzt auf seinem eigenen Schlitten. Hinter allen rollt eine riesige Schneekugel her.
// Jedes Fahnentor, durch das einer fährt, bringt Vorsprung, alle zusammen noch mehr. Wen die Kugel erwischt, der klebt
// darin und purzelt nach einer Weile vorn wieder heraus
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float ZURUECK = 6.5f;   // so weit fällt zurück, wer gegen einen Fels fährt
constexpr float MAX_AB = 13;      // größerer Vorsprung bringt nichts
constexpr int KLEBT = 170;
constexpr float SCHWUNG_WEG = 1 / 2.f, SCHWUNG_NEU = 1 / 5.f;  // R: So schnell ist der Vorrat leer und wieder voll, je Sekunde
float Welt::schlTempo(int runde) const {
    const float basis[3] = {8.4f, 9.8f, 11.f}, mal[STUFEN] = {.8f, 1.f, 1.17f, 1.3f};
    return basis[std::clamp(runde, 0, 2)] * mal[int(stufe)];
}
float Welt::schlSitz(int i) const {
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    return 1.6f - nr * 1.5f + (spielerzahl() == 1 ? -.6f : 0);
}
void Welt::schlStarten() {
    auto& s = schlitten;
    s = Schlitten{};
    s.tore.reserve(64), s.strecke.reserve(256);
    const auto& f = plan.kampf[kampf].f;
    const float mitte = f.mitte().z, halb = SCHL_BREIT / 2 - 1.2f;
    s.x = f.a.x + SCHL_AB + haltepunkt * SCHL_RUNDE;
    const int n = spielerzahl();
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        if (!sp[i].aktiv) continue;
        auto& r = s.r[i];
        r.pos = {s.x + schlSitz(i), mitte + (nr++ - (n - 1) * .5f) * 2.6f};
        if (laenge(sp[i].pos - r.pos) > 7) sp[i].pos = r.pos;
    }
    // Die Strecke: von Tor zu Tor, dazwischen etwas zum Ausweichen
    const float takt[STUFEN] = {1.9f, 1.5f, 1.25f, 1.05f}, breit[STUFEN] = {2.9f, 2.4f, 2.f, 1.7f};
    auto lege = [&](SD a, float x, float z, float v = 0) { s.strecke.push_back({a, {x, z}, v}); };
    for (int q = haltepunkt; q < teile(); q++) {
        const float x0 = f.a.x + SCHL_AB + q * SCHL_RUNDE, bis = x0 + SCHL_RUNDE - 6;
        const float je = schlTempo(q) * takt[int(stufe)];
        float z = mitte;
        int nummer = 0, letzte = -1;
        for (float x = x0 + 14; x < bis; x += je, nummer++) {
            // das nächste Tor liegt auf der anderen Seite, aber immer erreichbar
            const float weit = std::min(halb, 3.2f + takt[int(stufe)] * 2.2f) * zufall.f(.55f, 1);
            const float seite = z > mitte + 1 ? -1.f : z < mitte - 1 ? 1.f : zufall.n() % 2 ? 1.f : -1.f;
            const float vorher = z;
            z = std::clamp(z + seite * weit, mitte - halb + .8f, mitte + halb - .8f);
            s.tore.push_back({x, z, breit[int(stufe)]});
            if (!nummer) continue;
            const float m = x - je * .5f, dort = (vorher + z) * .5f;
            int was = int(zufall.n() % uint32_t(3 + std::min(q, 2)));
            if (was == letzte) was = (was + 1) % (3 + std::min(q, 2));
            letzte = was;
            if (was == 0) {  // Felsen neben dem Weg, einer genau dort, wo man abkürzen möchte
                lege(SD::Fels, m, dort + (z > vorher ? 2.9f : -2.9f)),
                    lege(SD::Fels, m + 1, dort + (z > vorher ? -3.4f : 3.4f));
                lege(SD::Stern, m, dort);
            } else if (was == 1) {
                for (int k = 0; k < 3; k++) lege(SD::Stern, m - 1.5f + k * 1.5f, dort + (k - 1) * (z - vorher) * .15f);
            } else if (was == 2) {
                lege(SD::Stamm, m, mitte);
                lege(SD::Stern, m + 2, dort);
            } else if (was == 3)
                lege(SD::Robbe, m, mitte + halb * (zufall.n() % 2 ? 1.f : -1.f), 2.6f + .5f * int(stufe));
            else {  // Schanze: Wer sie nimmt, fliegt über alles hinweg und sammelt Sterne in der Luft
                lege(SD::Schanze, m - 1, dort);
                for (int k = 0; k < 3; k++) lege(SD::Stern, m + 2.2f + k * 1.6f, dort);
                lege(SD::Fels, m + 1, dort + 3.4f), lege(SD::Fels, m + 1, dort - 3.4f);
            }
        }
    }
    const float drin = 1.4f;  // nichts ragt aus der Bahn
    std::erase_if(s.strecke, [&](auto& d) { return std::fabs(d.pos.z - mitte) > SCHL_BREIT / 2 - drin + .3f; });
}
// Kommt gleich ein Stamm? So weit ist er noch weg, 0: in der nächsten Sekunde keiner
float Welt::schlStamm(int i) const {
    const float weit = std::max(4.f, schlitten.tempo);
    float nah = 0;
    for (auto& d : schlitten.strecke)
        if (const float dx = d.pos.x - schlitten.r[i].pos.x;
            d.art == SD::Stamm && !d.weg && dx > .8f && dx < weit && (nah <= 0 || dx < nah))
            nah = dx;
    return nah;
}
// Samt Schlitten in die Luft geworfen: von der Schanze, aus der Kugel, oder er holpert über einen Stamm
void Welt::schlSatz(int i, float hoch) {
    auto& p = sp[i];
    p.z = SZ::Luft, p.t = 0, p.luft = 1, p.vy = hoch, p.kante = 0;
    p.schlag = p.gesaust = p.gehagelt = false, p.saust = p.hagel = p.huepf = p.schwebt = p.traegt = 0, p.sturz = 0;
    p.puff = true;  // kürzer wird dieser Satz nicht, auch wenn niemand B hält
    schlitten.r[i].flug = hoch >= SCHL_FLUG;
}
// Stick nach oben und unten lenkt, auch in der Luft. A oder B springt wie zu Fuß, kurz, lang und doppelt. R halten macht schneller, bis der Schwung alle ist
void Welt::schlHeld(int i, const Eingabe& e, bool huepft) {
    auto& p = sp[i];
    auto& s = schlitten;
    auto& r = s.r[i];
    if (p.z != SZ::Luft || spiel.t == 0 || r.kugel > 0) p.z = SZ::Frei, p.y = p.vy = 0, r.flug = false;
    p.schub = p.gleit = {}, p.ladung = 0, p.laeuft = p.rennt = p.stein = p.halten = false;
    p.schutz = 0, p.leben = std::max(p.leben, 1);
    if (p.hMerken > 0) p.hMerken--;
    if (r.kugel > 0) {  // steckt in der Kugel und dreht sich mit
        p.pos = {s.kugelX(spiel.runde), r.pos.z};
        imFeld(p.pos, .5f);
        return;
    }
    if (spiel.t == 0) {  // aufsteigen
        const V2 d = r.pos - p.pos;
        p.pos = laenge(d) > .15f ? p.pos + norm(d) * .13f : r.pos;
        p.laeuft = laenge(d) > .15f;
        p.blick = p.laeuft ? norm(d) : V2{1, 0};
        return;
    }
    const bool luft = p.z == SZ::Luft, will = e.renn || e.sprung;
    if (!will) r.leer = false;
    if (const bool vorher = r.rast; (r.rast = will && !r.leer && r.schwung > 0 && r.wackelt <= 0 && !s.aus && !s.alle)) {
        if (!vorher) melde(EA::SchlRast, r.pos, float(i));
        r.schwung -= SCHWUNG_WEG * DT;
        if (r.schwung <= 0) r.schwung = 0, r.leer = true;
    } else
        r.schwung = std::min(1.f, r.schwung + SCHWUNG_NEU * DT);
    const float hin = s.aus ? (feldMitte().z + (i - 1.5f) * 1.6f - r.pos.z) * 1.2f : e.weg.z * 8.2f;
    r.v.z += (hin - r.v.z) * (luft ? .035f : .06f);
    if (r.wackelt > 0) r.wackelt--;
    if (r.schutz > 0) r.schutz--;
    const bool darf = !s.aus && r.wackelt < 40;
    if (luft) {
        Eingabe f = e;
        f.hoch |= f.angriff;
        inDerLuft(i, f, false, huepft && darf);
        if (p.z != SZ::Luft) r.flug = false, melde(EA::SchlLandet, r.pos, float(i));
    } else if ((huepft || p.hMerken > 0) && darf)
        springen(i);
    const float soll = s.x + schlSitz(i) + (s.aus ? 0 : e.weg.x * 2.6f + (r.rast ? 2.6f : 0)) - (r.wackelt > 30 ? ZURUECK : 0);
    const float schnell = r.wackelt > 30 ? .05f : .035f;
    r.v.x = (soll - r.pos.x) * schnell * TAKT;
    r.pos.x += s.tempo * DT + (soll - r.pos.x) * schnell;
    r.pos.z += r.v.z * DT;
    const auto& f = plan.kampf[kampf].f;
    // Vor dem Ziel stehen links und rechts die großen Felsen: Dort wird die Bahn schmal, sonst führe man mitten hindurch
    const float ziel = f.a.x + SCHL_AB + float(teile()) * SCHL_RUNDE;
    if (const float rand = 1 + 3.3f * std::clamp((r.pos.x - ziel + 14) / 12, 0.f, 1.f); r.pos.z < f.a.z + rand || r.pos.z > f.b.z - rand) {
        r.pos.z = std::clamp(r.pos.z, f.a.z + rand, f.b.z - rand);
        r.v.z *= -.4f;
    }
    p.pos = r.pos;
    p.blick = norm({std::max(5.f, s.tempo), r.v.z});
}
void Welt::schlRaus(int i, float vor) {
    auto& r = schlitten.r[i];
    r.kugel = 0, r.wackelt = 0, r.schutz = 110;
    r.pos.x = schlitten.x - schlitten.abstand + 1, sp[i].y = 0, schlSatz(i, SCHL_FLUG);
    r.pos.z = std::clamp(r.pos.z, feldMitte().z - 4, feldMitte().z + 4), r.v = {0, vor};
    sp[i].pos = r.pos;
    melde(EA::SchlRaus, r.pos, float(i));
}
bool Welt::schlSpiel() {
    auto& s = schlitten;
    auto& q = spiel;
    const auto& f = plan.kampf[kampf].f;
    const float ziel = f.a.x + SCHL_AB + float(teile()) * SCHL_RUNDE;
    const int n = spielerzahl();
    if (q.runde <= haltepunkt) q.runde = haltepunkt + 1, melde(EA::SpielRunde, {s.x, f.mitte().z}, float(q.runde));
    if (s.alle > 0) {  // alle kleben in der Kugel
        s.tempo *= .985f;
        s.x += s.tempo * DT, s.dreht += s.tempo * DT / s.kugelR(q.runde);
        if (++s.alle < 100) return true;
        s.alle = 0;
        const int puffer[STUFEN] = {6, 0, 0, 0};
        if (++s.patzer > (gelenkt() ? puffer[int(stufe)] + (hart() ? 0 : pech) : 0)) {
            neuerVersuch();
            return true;
        }
        s.mehr = std::max(0.f, 13 - s.abstand);
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) schlRaus(i, (i - 1.5f) * 2);
        return true;
    }
    // Tempo. Nach dem Ziel gleiten alle aus
    if (!s.aus && s.x > ziel) s.aus = 1;
    if (s.aus) s.aus++;
    float rast = 0;  // dieser Teil der Gruppe hält R
    for (int i = 0; i < MAX_SPIELER; i++) rast += sp[i].aktiv && !s.r[i].kugel && s.r[i].rast ? 1.f / n : 0;
    const float soll = s.aus ? std::max(0.f, (f.b.x - 7 - s.x) * .75f) : schlTempo(q.runde - 1) * (1 + .4f * rast);
    s.tempo += std::clamp(soll - s.tempo, -.16f, .1f);
    s.x += s.tempo * DT;
    if (q.runde < teile() && s.x > f.a.x + SCHL_AB + q.runde * SCHL_RUNDE) {
        if (gelenkt()) haltepunkt = q.runde;
        q.runde++;
        melde(EA::SpielRunde, {s.x, f.mitte().z}, float(q.runde));
    }
    // Die Kugel kommt langsam, aber sicher näher
    const float druck[STUFEN] = {.75f, 1.65f, 2.2f, 2.5f};
    if (!s.geplatzt) {
        const float vorher = s.abstand;
        s.abstand -= s.aus ? std::min(0.f, s.tempo - 8) * DT * -1 : druck[int(stufe)] * (.9f + .1f * float(std::min(q.runde, 3))) * DT;
        if (rast > 0 && !s.aus) s.abstand = std::max(s.abstand, std::min(MAX_AB, s.abstand + .7f * std::max(0.f, s.tempo - schlTempo(q.runde - 1)) * DT));
        const float zurueck = std::min(s.mehr, std::max(.05f, s.mehr * .05f));  // nie mit einem Ruck
        s.mehr -= zurueck, s.abstand += zurueck;
        s.dreht += std::max(4.f, s.tempo) * DT / s.kugelR(q.runde);
        if (vorher > 5 && s.abstand <= 5) melde(EA::SchlBald, {s.x - s.abstand, f.mitte().z});
        if (s.kugelX(q.runde) > ziel - 1) {  // zwischen den beiden großen Felsen ist für sie Schluss
            s.geplatzt = 1;
            melde(EA::SchlPlatzt, {s.kugelX(q.runde), f.mitte().z}, s.kugelR(q.runde));
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && s.r[i].kugel > 0) schlRaus(i, 0);
        }
    } else
        s.geplatzt++, s.abstand += s.tempo * DT;
    for (int i = 0; i < MAX_SPIELER; i++)  // Schlitten rempeln sanft
        for (int k = i + 1; k < MAX_SPIELER; k++) {
            auto &a = s.r[i], &b = s.r[k];
            if (!sp[i].aktiv || !sp[k].aktiv || a.kugel || b.kugel || sp[i].z == SZ::Luft || sp[k].z == SZ::Luft) continue;
            const V2 d = b.pos - a.pos;
            if (std::fabs(d.x) > 1.5f || std::fabs(d.z) > 1.15f) continue;
            const float um = (d.z >= 0 ? 1.f : -1.f) * .35f;
            a.v.z -= um, b.v.z += um;
        }
    auto rumst = [&](int i, V2 wo, bool stamm = false) {
        auto& r = s.r[i];
        r.wackelt = 80, r.v.z *= -.3f, sp[i].vy = std::min(0.f, sp[i].vy);
        s.abstand -= .9f / n, s.tempo *= 1 - .4f / n;
        r.rast = false;
        melde(EA::SchlRumst, wo, float(i), El::Kein, {stamm ? 1.f : 0.f, 0});
    };
    for (auto& d : s.strecke) {
        if (d.art == SD::Robbe && !d.weg) {  // saust quer hin und her
            d.pos.z += d.v * DT;
            if (std::fabs(d.pos.z - f.mitte().z) > SCHL_BREIT / 2 - 1.3f)
                d.v = std::fabs(d.v) * (d.pos.z > f.mitte().z ? -1.f : 1.f);
        }
        if (d.weg) continue;
        if (d.pos.x < s.kugelX(q.runde) + s.kugelR(q.runde) * .7f && !s.geplatzt) {
            d.weg = true;  // alles klebt an der Kugel fest
            continue;
        }
        for (int i = 0; i < MAX_SPIELER && !d.weg; i++) {
            auto& r = s.r[i];
            if (!sp[i].aktiv || r.kugel) continue;
            const float dx = std::fabs(d.pos.x - r.pos.x), dz = std::fabs(d.pos.z - r.pos.z), hoch = sp[i].y;
            const bool heil = r.wackelt > 0 || s.aus || r.schutz > 60;  // tut nicht noch einmal weh, aber durch nichts fährt man einfach hindurch
            switch (d.art) {
                case SD::Fels:
                    if (dx > 1.4f || dz > 1.4f || hoch > 1.5f) break;
                    d.weg = true;
                    melde(EA::Splittern, d.pos);
                    if (heil)
                        r.v.z += r.pos.z < d.pos.z ? -2.f : 2.f;
                    else
                        rumst(i, d.pos);
                    break;
                case SD::Stamm:
                    if (heil && dx < 1.6f && sp[i].z != SZ::Luft) schlSatz(i, 6.8f);  // er holpert darüber
                    if (heil || dx > .7f || hoch > .3f || (sp[i].z == SZ::Luft && sp[i].vy > 0)) break;  // gerade abgesprungen gilt schon
                    rumst(i, {d.pos.x, r.pos.z}, true);
                    break;
                case SD::Robbe:
                    if (dx > 1.1f || dz > 1.1f || hoch > .8f) break;
                    d.weg = true;
                    melde(EA::SchlRobbe, d.pos, float(i));
                    if (!heil) rumst(i, d.pos);
                    break;
                case SD::Stern:
                    if (dx > 1.1f || dz > 1.35f) break;
                    d.weg = true, s.sterne++, r.schwung = std::min(1.f, r.schwung + .15f);
                    gutschrift(i, 1);
                    s.mehr = std::min(std::max(0.f, MAX_AB - s.abstand), s.mehr + .12f);
                    melde(EA::SternDa, d.pos, float(s.sterne));
                    break;
                case SD::Schanze:
                    if (dx > .8f || dz > 1.7f || hoch > .3f || r.wackelt > 0) break;
                    schlSatz(i, SCHL_FLUG);
                    melde(EA::SchlHuepft, r.pos, float(i), El::Kein, {1, 0});
                    break;
            }
        }
    }
    int frei = 0;
    for (int i = 0; i < MAX_SPIELER; i++) frei += sp[i].aktiv && !s.r[i].kugel;
    for (auto& t : s.tore) {
        if (t.stand) {
            t.t++;
            continue;
        }
        bool vorbei = true;
        int wie = 0;
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& r = s.r[i];
            if (!sp[i].aktiv) continue;
            if (std::fabs(r.pos.x - t.x) < .3f && std::fabs(r.pos.z - t.z) < t.halb && !r.kugel) t.wer |= 1 << i;
            vorbei &= r.kugel || r.pos.x > t.x + .4f || r.wackelt > 30;
            wie += t.wer >> i & 1;
        }
        if (!vorbei || s.x < t.x - 4) continue;
        t.t = 0;
        if (!wie) {
            t.stand = 3;
            melde(EA::SchlTorNein, {t.x, t.z});
            continue;
        }
        const bool alle = n > 1 && wie == n;
        t.stand = alle ? 2 : 1;
        s.zusammen += alle;
        // Zu mehreren trifft immer irgendwer. Den vollen Schub gibt es darum nur, wenn die meisten durchfahren
        const float schub = n > 1 ? .3f + 1.9f * float(wie) / n : 2.4f;
        s.mehr = std::min(std::max(0.f, MAX_AB - s.abstand), s.mehr + schub);
        for (int i = 0; i < MAX_SPIELER; i++)
            if (t.wer >> i & 1) gutschrift(i, alle ? 3 : 2), s.r[size_t(i)].schwung = std::min(1.f, s.r[size_t(i)].schwung + .25f);
        for (auto& r : s.r)  // jedes Tor holt die Festgeklebten schneller heraus
            if (r.kugel > 1) r.kugel = std::max(1, r.kugel - 45);
        melde(EA::SchlTorJa, {t.x, t.z}, alle ? 1.f : 0.f, El::Kein, {float(wie), float(n)});
    }
    for (int i = 0; i < MAX_SPIELER && !s.geplatzt; i++) {
        auto& r = s.r[i];
        if (!sp[i].aktiv) continue;
        if (r.kugel > 0) {
            if (r.kugel > 1 || nbMunter()) r.kugel--;  // tut gar keiner etwas, bleiben sie kleben
            if (!r.kugel) schlRaus(i, i % 2 ? 2.f : -2.f), frei++;
            continue;
        }
        if (s.aus || r.schutz > 0 || r.pos.x > s.x - s.abstand + .4f || sp[i].y > 2) continue;
        r.kugel = KLEBT, r.klebt = 6.283f - std::fmod(s.dreht, 6.283f);
        s.mehr = std::min(std::max(0.f, MAX_AB - s.abstand), s.mehr + 3.5f);  // sie verschluckt sich
        frei--;
        sp[i].pos = {s.kugelX(q.runde), r.pos.z}, imFeld(sp[i].pos, .5f);
        melde(EA::SchlKugel, r.pos, float(i));
    }
    if (frei <= 0 && !s.geplatzt) {
        s.alle = 1;
        melde(EA::SchlAlle, {s.kugelX(q.runde), f.mitte().z});
        return true;
    }
    return !(s.geplatzt > 60 && s.aus && s.tempo < 1.2f);
}
// Computerfreunde: zum nächsten Tor, um Felsen herum, rechtzeitig hüpfen
Eingabe Welt::schlComputer(int i, float koennen) const {
    Eingabe e;
    const auto& s = schlitten;
    const auto& r = s.r[i];
    const auto& p = sp[i];
    if (r.kugel || s.aus || s.alle || spiel.t <= 0) return e;
    auto wuerfel = [&](int a, int b) {
        uint32_t h = uint32_t(a) * 73856093u ^ uint32_t(b) * 19349663u ^ uint32_t(i + 1) * 83492791u;
        h = (h ^ h >> 15) * 2654435761u, h ^= h >> 13;
        return float(h % 1000) / 1000;
    };
    const float weit = std::max(6.f, s.tempo) * (.9f + .8f * koennen), mitte = feldMitte().z;
    const SchlTor* tor = nullptr;
    for (auto& t : s.tore)
        if (!t.stand && t.x > r.pos.x + .2f && (!tor || t.x < tor->x)) tor = &t;
    const float neben =
        (i - 1.5f) * (spielerzahl() > 1 ? .5f : 0) + (wuerfel(tor ? int(tor->x) : 0, 5) - .5f) * 5 * (1 - koennen);
    float best = 1e9f, hin = r.pos.z;
    for (float z = mitte - SCHL_BREIT / 2 + 1.2f; z < mitte + SCHL_BREIT / 2 - 1; z += .5f) {
        float wert = std::fabs(z - r.pos.z) * .3f;
        if (tor) wert += std::fabs(z - tor->z - neben) * 2;
        for (auto& d : s.strecke) {
            const float dx = d.pos.x - r.pos.x, dz = std::fabs(d.pos.z - z);
            if (d.weg || dx < -.8f || dx > weit) continue;
            if ((d.art == SD::Fels || d.art == SD::Robbe) && dz < 1.9f) wert += (2.2f - dz) * 26 * (1.2f - dx / weit);
            if (d.art == SD::Stern && dz < 1) wert -= 1;
        }
        if (wert < best) best = wert, hin = z;
    }
    if (wuerfel(takt / 24, 1) > .5f + .55f * koennen) return e;
    e.weg.z = std::clamp((hin - r.pos.z) * .7f - r.v.z * .09f, -1.f, 1.f);
    for (size_t k = 0; k < s.strecke.size(); k++) {
        auto& d = s.strecke[k];
        const float dx = d.pos.x - r.pos.x;
        const bool nah = d.art == SD::Stamm || (d.art == SD::Robbe && std::fabs(d.pos.z - r.pos.z) < 1.3f);
        if (!nah || d.weg || dx < -.8f || dx > s.tempo * .2f + 1 || wuerfel(int(k), 7) > .4f + .65f * koennen) continue;
        if (p.z != SZ::Luft) e.hoch = dx > .8f && !p.vorher.hoch;
        else if (p.vy < 0 && p.y < .7f && p.luft < 2) e.hoch = !p.vorher.hoch;  // er käme genau darauf herunter: noch einmal
    }
    if (p.z == SZ::Luft && p.vy > 0) e.hoch = true;  // gehalten springt er hoch
    if (s.abstand < 6) e.weg.x = 1;
    e.renn = r.schwung > .1f && (s.abstand < 7 || (r.rast && r.schwung > .3f) || (r.schwung > .95f && wuerfel(takt / 60, 11) < .3f * koennen));
    return e;
}
}  // namespace sim
