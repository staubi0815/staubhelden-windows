// „Der Moorkrake": Seine Arme klatschen auf den Boden. Wer daran zieht, lässt ihn das Maul aufreißen, dann fliegt
// Pfeffer hinein. Nach drei Portionen niest er den ganzen Staub aus und ist wieder freundlich
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
constexpr float ARM_NAH = 6.8f, ARM_WEIT = 22.f;
constexpr int PFEFFER_FLUG = 32;
constexpr int BITS[16] = {0, 1, 1, 2, 1, 2, 2, 3, 1, 2, 2, 3, 2, 3, 3, 4};
const Ding* Welt::krakeDing() const {
    for (auto& d : dinge)
        if (d.art == DA::Krake) return &d;
    return nullptr;
}
bool Welt::imMoor(V2 p, float rand) const {
    const Ding* d = krakeDing();
    if (!d) return false;
    const V2 q{(p.x - d->pos.x) / (MOOR_X + rand), (p.z - d->pos.z) / (MOOR_Z + rand)};
    return q.x * q.x + q.z * q.z < 1;
}
// In den Tümpel steigt niemand: Wer hineinläuft, gleitet am Ufer entlang
void Welt::moorRand(V2& p, float r) const {
    const Ding* d = krakeDing();
    if (!d) return;
    const V2 q = p - d->pos;
    const float X = MOOR_X + r, Z = MOOR_Z + r, l = std::sqrt(q.x * q.x / (X * X) + q.z * q.z / (Z * Z));
    if (l >= 1) return;
    p = l < 1e-3f ? d->pos + V2{0, Z} : d->pos + q * (1 / l);
}
V2 Welt::armPunkt(const KrakeArm& a, V2 p, float ab) const {  // der Punkt am Arm, der p am nächsten ist
    const V2 d = a.spitze - a.fuss;
    const float l2 = std::max(.01f, punkt(d, d));
    return a.fuss + d * std::clamp(punkt(p - a.fuss, d) / l2, ab, 1.f);
}
int Welt::armBei(V2 p) const {  // hier kann man ziehen
    int k = -1;
    float nah = 2.1f;  // liegen zwei beieinander, geht es an dem weiter, der schon fast nachgibt
    for (int n = 0; n < int(krake.arm.size()); n++) {
        auto& a = krake.arm[n];
        if (a.z != AZ::Liegt) continue;
        if (const float l = laenge(armPunkt(a, p, .5f) - p); l < 2.1f && l - 2 * a.zug < nah)
            nah = l - 2 * a.zug, k = n;
    }
    return k;
}
void Welt::krakeStarten() {
    krake = Krake{};
    if (const Ding* d = krakeDing()) krake.ort = d->pos;
    krake.pause = 60;
    spiel.runde = 0;  // taucht nach einem Neustart erst wieder auf
    int frei = 0;
    for (auto& d : plan.dinge) frei += d.gefangen;
    for (auto& d : dinge) frei -= d.gefangen;
    for (auto& d : dinge) {
        if (d.art == DA::Steine && katapultHier(d)) d.nr = 3;
        if (d.gefangen && frei < haltepunkt) krakeGibtFrei(d), frei++;
    }
}
void Welt::krakeGibtFrei(Ding& d) {
    int nr = 0;
    for (auto& q : dinge) nr += &q < &d && q.art == DA::Bewohner;
    d.gefangen = false, d.fertig = true, d.t = 0, d.wer = 0;
    d.nr = gesammelt++;
    d.pos = krake.ort + V2{nr % 2 ? 4.5f : -4.5f, MOOR_Z + 2.6f};
    imFeld(d.pos, 1);
    melde(EA::KrakeFrei, d.pos, float(nr));
}
// Wahr: Der Held zieht gerade
bool Welt::krakeHeld(int i, const Eingabe& e) {
    if (spiel.art != SA::Krake || kampf < 0 || wellenPause > 0 || !e.sprung) return false;
    auto& p = sp[i];
    if (p.z != SZ::Frei || p.fest > 0) return false;
    const int k = armBei(p.pos);
    if (k < 0) return false;
    auto& a = krake.arm[k];
    a.zerrt |= 1 << i;
    p.blick = norm(a.fuss - p.pos);
    p.schub = {}, p.laeuft = p.rennt = false, p.ladung = 0;
    return true;
}
void Welt::krakeWurf(int i) {
    auto& p = sp[i];
    p.stein = false;
    p.blick = norm(krake.ort - p.pos);
    const bool offen = krake.maul > 0;
    // bei geschlossenem Maul platzt der Sack an der Backe
    steinLos(p.pos,
             krake.ort + V2{offen                   ? 0.f
                            : p.pos.x < krake.ort.x ? -1.1f
                                                    : 1.1f,
                            1.f},
             PFEFFER_FLUG, offen ? -1.f : -2.f, i);
    melde(EA::SteinWurf, p.pos, float(i));
}
void Welt::krakeHappen(int wer, bool rein) {
    auto& k = krake;
    if (spiel.art != SA::Krake || k.niest > 0) return;
    if (!rein) {
        k.kitzel = 40;
        melde(EA::KrakeZu, k.ort, float(wer));
        return;
    }
    k.mampft = 30;
    if (k.happen < k.soll) k.happen++;
    gutschrift(wer, 12);
    melde(EA::KrakeHappen, k.ort, float(k.soll - k.happen));
}
void Welt::armLos(int nr, bool greift) {
    auto& a = krake.arm[nr];
    int wen = -1;
    for (int k = 1; k <= MAX_SPIELER && wen < 0; k++) {  // reihum
        const int z = (krake.wen + k + MAX_SPIELER) % MAX_SPIELER;
        if (sp[z].aktiv && sp[z].z != SZ::Blase && sp[z].fest <= 0) wen = z;
    }
    if (wen < 0) return;
    krake.wen = wen;
    V2 d = sp[wen].pos - krake.ort;
    if (d.z < .5f) d.z = .5f;
    a = KrakeArm{};
    a.spitze = krake.ort + norm(d) * std::clamp(laenge(d) + (greift ? 0.f : .7f), ARM_NAH, ARM_WEIT);
    imFeld(a.spitze, .8f);
    const V2 r = norm(a.spitze - krake.ort);
    // jeder Arm kommt an seiner eigenen Stelle aus dem Wasser
    a.fuss = krake.ort + V2{r.x * MOOR_X * .62f + (nr - 1) * 1.1f, std::max(.45f, r.z) * MOOR_Z * .8f};
    a.z = greift ? AZ::Greift : AZ::Ansage;
    a.dauer = ansagezeit(greift ? 84 : 78);
    const int schaden = 2;
    if (greift) {
        if (auto* f = gefahr(GF::Kreis, a.spitze, a.spitze, 1.3f, 0, a.dauer, 1, 1, -1)) f->haelt = true;
    } else
        gefahr(GF::Bahn, a.fuss, a.spitze, 1, .85f, a.dauer, 4, schaden, -1);
    melde(EA::KrakeHolt, a.spitze, greift ? 1.f : 0.f);
}
void Welt::krakeTinte() {
    const int n = spielerzahl(), viele = 2 + (n > 2) + (stufe >= Stufe::Schwer);
    krake.spuckt = 40;
    for (int k = 0; k < viele + n - 1; k++) {
        V2 q = feldMitte() + V2{zufall.f(-1, 1) * feldHalb().x * .8f, zufall.f(-.1f, .9f) * feldHalb().z};
        if (k < n)
            for (int i = 0, m = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && m++ == k && sp[i].fest <= 0) q = sp[i].pos;  // wer festhängt, kann nicht weg
        imFeld(q, .8f), moorRand(q, 1.4f);
        if (auto* f = gefahr(GF::Kreis, q, krake.ort + V2{0, 1}, 1.45f, 0, ansagezeit(86) + k * 9, 1, 2, -1))
            f->tinte = true;
    }
    melde(EA::KrakeSpuckt, krake.ort);
}
void Welt::armTakt(int nr) {
    auto& a = krake.arm[nr];
    a.t++;
    const int st = int(stufe);
    const int liegt[STUFEN] = {520, 360, spielerzahl() > 1 ? 270 : 360, 210};
    switch (a.z) {
        case AZ::Weg:
            break;
        case AZ::Ansage:
            if (a.t < a.dauer) break;
            a.z = AZ::Liegt, a.t = 0;
            melde(EA::KrakeKlatscht, a.spitze, 0, El::Kein, a.fuss);
            break;
        case AZ::Greift: {
            if (a.t < a.dauer + 1) break;
            a.wen = -1;
            for (int i = 0; i < MAX_SPIELER; i++) {
                bool schon = false;  // hält ihn ein anderer Arm?
                for (auto& b : krake.arm) schon |= b.z == AZ::Haelt && b.wen == i;
                if (sp[i].aktiv && sp[i].fest > 0 && !schon && laenge(sp[i].pos - a.spitze) < 1.9f) a.wen = i;
            }
            a.z = a.wen >= 0 ? AZ::Haelt : AZ::Zurueck, a.t = 0;
            if (a.wen >= 0) melde(EA::KrakeHaelt, a.spitze, float(a.wen));
            break;
        }
        case AZ::Haelt:
            if (!sp[a.wen].aktiv || sp[a.wen].fest <= 0) a.z = AZ::Zurueck, a.t = 0;
            break;
        case AZ::Zurueck:
            if (a.t > 40) a.z = AZ::Weg, a.t = 0;
            break;
        case AZ::Liegt: {
            const int wie = BITS[a.zerrt & 15];
            if (wie) {
                if (a.zug <= 0) melde(EA::KrakeZieht, a.spitze, float(wie));
                a.t = std::min(a.t, liegt[st] - 40);  // solange jemand zieht, bleibt er liegen
                a.zug += (1 + .8f * float(wie - 1)) / (st == 0 ? 95.f : spielerzahl() > 1 ? 125.f : 105.f);
            } else
                a.zug = std::max(0.f, a.zug - (spielerzahl() > 1 ? .003f : .0015f));
            if (a.zug >= 1) {
                const int offen[STUFEN] = {660, 480, 390, 320};
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (a.zerrt >> i & 1) gutschrift(i, 10);
                krake.maul = krake.maulZeit = offen[st] + (spielerzahl() == 1 ? 120 : 0);
                melde(EA::KrakeMaul, a.spitze, float(wie));
                for (auto& b : krake.arm)
                    if (b.z != AZ::Weg && b.z != AZ::Haelt) b.z = AZ::Zurueck, b.t = 0, b.zug = 0;
                for (auto& f : gf) f.lebt = false;
            } else if (a.t > liegt[st])
                a.z = AZ::Zurueck, a.t = 0;
            break;
        }
    }
    a.zieht = a.zerrt, a.zerrt = 0;
}
bool Welt::krakeSpiel() {
    auto& s = spiel;
    auto& k = krake;
    const int st = int(stufe), n = spielerzahl();
    for (int* z : {&k.kitzel, &k.mampft, &k.spuckt})
        if (*z > 0) --*z;
    if (s.runde == 0 || k.niest > 0) {  // taucht auf, oder holt gerade Luft
        for (int a = 0; a < int(k.arm.size()); a++)
            if (k.arm[a].z == AZ::Zurueck) armTakt(a);
        if (k.niest > 0) {
            if (++k.niest == 80) {
                k.frei = s.runde == 3 && letzteRunde(3);  // im Minispiel-Menü kommt vielleicht noch eine Runde
                melde(EA::KrakeNiest, k.ort, k.frei ? 3.f : float(std::min(s.runde, 2)));
                for (auto& p : sp)
                    if (p.aktiv && p.z != SZ::Blase) p.schub = p.schub + norm(p.pos - k.ort) * 9.f;
                for (auto& d : dinge)
                    if (d.art == DA::Bewohner && d.gefangen) {
                        krakeGibtFrei(d);
                        break;
                    }
                for (float x : {-2.5f, 2.5f}) lege(k.ort + V2{x, MOOR_Z + 2});
            }
            if (k.niest < (k.frei ? 260 : 130)) return true;
            if (k.frei) return false;
        } else {
            if (s.t == 1) melde(EA::KrakeDa, k.ort);
            if (s.t < 100) return true;
        }
        s.runde = s.runde ? s.runde + 1 : haltepunkt + 1;
        haltepunkt = s.runde - 1, s.t = 0;
        const int soll[3][4] = {{1, 2, 3, 4}, {2, 4, 5, 7}, {2, 5, 8, 9}};
        k.niest = k.happen = k.maul = 0, k.soll = soll[s.runde - 1][n - 1], k.pause = 40, k.zug = 0;
        melde(EA::SpielRunde, k.ort, float(s.runde));
        return true;
    }
    for (int a = 0; a < int(k.arm.size()); a++) armTakt(a);
    // Hauen kitzelt nur
    if (k.kitzel == 0) {
        bool haut = false;
        for (auto& p : sp) {
            if (!p.aktiv || p.z != SZ::Angriff || p.t != 7) continue;
            const V2 o = p.pos + p.blick * 1.2f;
            haut |= imMoor(o, .8f);
            for (auto& a : k.arm) haut |= a.z == AZ::Liegt && laenge(armPunkt(a, o, 0) - o) < 1.3f;
        }
        for (auto& q : gs)
            if (q.lebt && q.art != GA::Feind && laenge(q.pos - k.ort) < 2.6f) q.lebt = false, haut = true;
        if (haut) k.kitzel = 50, melde(EA::KrakeKitzel, k.ort);
    }
    for (auto& p : sp) {  // über den dicken Arm steigt man nicht hinweg
        if (!p.aktiv || p.z == SZ::Rolle) continue;
        for (auto& a : k.arm)
            if (a.z == AZ::Liegt)
                if (const V2 d = p.pos - armPunkt(a, p.pos, 0); laenge(d) < .8f)
                    p.pos = p.pos + (laenge(d) > .02f ? norm(d) : V2{0, 1}) * .07f;
    }
    if (k.happen >= k.soll && k.mampft == 0) {
        k.niest = 1, k.maul = 0;
        for (auto& a : k.arm)
            if (a.z != AZ::Weg) a.z = AZ::Zurueck, a.t = 0;
        for (auto& f : gf) f.lebt = false;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].fest > 0) losreissen(i, -1);
        melde(EA::KrakeLuft, k.ort, float(s.runde));
        return true;
    }
    if (k.maul > 0) {
        if (--k.maul == 0) k.pause = 30, melde(EA::KrakeSchnapp, k.ort);
        return true;
    }
    if (k.pause > 0) {
        k.pause--;
        return true;
    }
    int da = 0, liegt = 0, frei = -1;
    for (int a = int(k.arm.size()) - 1; a >= 0; a--) {
        da += k.arm[a].z != AZ::Weg && k.arm[a].z != AZ::Zurueck, liegt += k.arm[a].z == AZ::Liegt;
        if (k.arm[a].z == AZ::Weg) frei = a;
    }
    const int zugleich = std::min(n > 1 || st > 2 ? 3 : 2, 1 + (n > 2) + (st > 1) + (s.runde > 1 && st > 0));
    if (frei < 0 || da >= zugleich) return true;
    const int was = k.zug++ % (s.runde > 2 ? 4 : s.runde > 1 ? 3 : 1);
    if (was == 1 && liegt == 0 && da > 0)
        k.zug--, armLos(frei, false);  // liegt noch keiner, kommt erst ein Arm zum Ziehen
    else if (was == 2 && s.runde > 2)
        krakeTinte();
    else
        armLos(frei, was == 1);
    const int pause[STUFEN] = {150, 95, 70, 48};
    k.pause = pause[st] - (n - 1) * 8 + (n == 1 && st == 2 ? 30 : 0);
    return true;
}
// Wahr: Der Computer hat etwas zu tun
bool Welt::krakeComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& k = krake;
    if (p.z == SZ::Blase || p.fest > 0) return false;
    auto naeher = [&](V2 o, bool ohneSack) {
        for (int q = 0; q < MAX_SPIELER; q++)
            if (q != i && sp[q].aktiv && sp[q].z != SZ::Blase && sp[q].fest <= 0 && !(ohneSack && sp[q].stein) &&
                laenge(sp[q].pos - o) + (q < i ? 0.f : .01f) < laenge(p.pos - o))
                return true;
        return false;
    };
    auto geh = [&](V2 o) {  // um den Tümpel herum
        V2 d = norm(o - p.pos);
        const V2 weg = p.pos - k.ort, quer{weg.z, -weg.x};
        if (const bool nass = imMoor(p.pos + d * 1.2f, .7f); nass || imMoor(p.pos + d * 1.7f, .9f)) {  // schon vorher sanft abbiegen
            float seite = punkt(norm(quer), d);
            if (std::fabs(seite) < .35f && laenge(p.gleit) > .5f) seite = punkt(quer, p.gleit);  // einmal entschieden, dabei bleiben
            const V2 herum = norm(norm(quer) * (seite > 0 ? 1.f : -1.f) + norm(weg) * .4f);
            d = nass ? herum : norm(d + herum);
        }
        e.weg = d;
        return true;
    };
    e.angriff = e.abwehr = e.sprung = false;
    for (int q = 0; q < MAX_SPIELER; q++)  // Freund in der Klemme
        if (q != i && sp[q].aktiv && sp[q].fest > 0 && !naeher(sp[q].pos, false) && !p.stein) {
            if (laenge(sp[q].pos - p.pos) < 2.2f)
                e.angriff = takt % 12 < 4;
            else
                geh(sp[q].pos);
            return true;
        }
    int menschen = 0;  // die letzten Würfe überlässt ein Computerfreund den Menschen und springt erst ein, wenn das Maul gleich zugeht
    for (auto& q : sp) menschen += q.aktiv && !q.computer && q.z != SZ::Blase;
    const bool laesst = p.computer && menschen > 0 && k.happen + menschen >= k.soll;
    if (p.stein && laesst && k.maul > PFEFFER_FLUG + TAKT) {
        if (laenge(p.pos - k.ort) > PFEFFER_WEIT - 1) geh(k.ort + V2{0, 6});
        return true;
    }
    if (p.stein && k.maul > PFEFFER_FLUG / 2 && k.happen < k.soll) {
        if (laenge(p.pos - k.ort) > PFEFFER_WEIT - 1)
            geh(k.ort + V2{0, 6});
        else
            e.angriff = takt % 8 < 4;
        return true;
    }
    const Ding* haufen = nullptr;
    for (auto& d : dinge)
        if (d.art == DA::Steine && d.nr > 0 && katapultHier(d) &&
            (!haufen || laenge(d.pos - p.pos) < laenge(haufen->pos - p.pos)))
            haufen = &d;
    int arm = -1;
    float nah = 1e9f;
    for (int a = 0; a < int(k.arm.size()); a++)
        if (k.arm[a].z == AZ::Liegt)
            if (const float l = laenge(armPunkt(k.arm[a], p.pos, .7f) - p.pos) - 4 * k.arm[a].zug; l < nah)
                nah = l, arm = a;
    int saecke = 0;
    for (auto& q : sp) saecke += q.aktiv && q.stein;
    const bool holen = !p.stein && haufen && saecke < std::max(1, k.soll - k.happen) && k.niest == 0;
    // Zu mehreren zieht, wer am nächsten steht, die anderen holen Pfeffer. Allein erst den Sack, dann den Arm
    const bool zieher = arm >= 0 && (spielerzahl() < 2 || !naeher(armPunkt(k.arm[arm], p.pos, .7f), false) || !holen);
    if (holen && !(zieher && spielerzahl() > 1)) {
        const int b = dingBei(i);
        if (b >= 0 && &dinge[b] == haufen)
            e.sprung = p.oeffnet >= 0 || takt % 2;
        else
            geh(haufen->pos);
        return true;
    }
    if (arm >= 0) {
        if (armBei(p.pos) >= 0)
            e.sprung = (takt / 45 * 7 + i * 13) % 100 < 45 + int(55 * koennen);
        else
            geh(armPunkt(k.arm[arm], p.pos, .8f));
        return true;
    }
    int nr = 0;
    for (int q = 0; q < i; q++) nr += sp[q].aktiv;
    const V2 warte = k.ort + V2{(nr - (spielerzahl() - 1) * .5f) * 4.2f + .5f, MOOR_Z + 4.6f};
    if (laenge(warte - p.pos) > 1) geh(warte);
    return true;
}
}  // namespace sim
