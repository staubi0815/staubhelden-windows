// Der Schleimkönig in 1-5 und seine Krone: Sind es zwei, kullert sie davon. Wer sie trägt, wird von beiden gejagt und lockt sie
// ineinander. Jeder Bonk schlägt ein Stück vom Panzer. Dazu die Pustepilze, die er spuckt
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float SATZ = 4.6f;      // so weit hüpfen sie bei der Jagd
constexpr int WARTET[STUFEN] = {260, 200, 170, 140};  // so lange ist ihnen schwindlig, und die Krone liegt frei da
constexpr int PRALLT = 34;
int Welt::kroneTraegt() const { return bossKampf() && krone.z == KZ::Kopf ? krone.wer : -1; }
int Welt::kroneFreund(int i) const {  // wem könnte ich sie zuwerfen
    int best = -1;
    float nah = 10;
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& q = sp[k];
        if (k == i || !q.aktiv || q.z != SZ::Frei || q.fest > 0 || q.kraft == Kr::Riese) continue;
        if (const float l = laenge(q.pos - sp[i].pos); l < nah) nah = l, best = k;
    }
    return best;
}
void Welt::kroneFaellt(V2 wo) {
    imFeld(wo, 1);
    krone.von = krone.ort, krone.ort = wo, krone.z = KZ::Liegt, krone.t = 0, krone.wer = -1;
}
// Sie verlieren die Krone
void Welt::kroneLos() {
    krone.ort = ge[boss.vorn()].pos;
    const V2 weg = feldMitte() + V2{0, 1.5f} - krone.ort;
    kroneFaellt(krone.ort + (laenge(weg) > .5f ? norm(weg) : V2{0, 1}) * 4.2f);
    melde(EA::KroneKullert, krone.ort);
    boss.zuletzt = KRONE_LOS, boss.zahl++, boss.gezeigt[KRONE_LOS]++;
    bossZustand(BZ::Klau);
}
// Solange er Pustepilze braucht, spuckt er sie aus. Nach dem Bonk der letzten Runde kleben die beiden zusammen
void Welt::koenigSpuckt() {
    auto& b = boss;
    const ZS a = aufgabe();
    if (a == ZS::Krone && b.teil[1] < 0) koenigTeilen();
    if (b.phase == 2 && a == ZS::Pilz && b.teil[1] >= 0 && b.z != BZ::Klau) koenigEins();
    if (a != ZS::Pilz || b.luft || krone.ruhe > 0) return;
    krone.ruhe = 90;
    constexpr int SOLL[4] = {1, 2, 2, 3};
    int da = 0;
    for (auto& g : ge) da += g.lebt && g.art == Art::Pustepilz && !g.gekickt;
    if (da >= SOLL[size_t(std::max(0, spielerzahl() - 1))]) return;
    const auto& g = ge[size_t(b.vorn())];
    const V2 d = (b.ziel >= 0 ? sp[size_t(b.ziel)].pos : feldMitte()) - g.pos;
    const float a0 = arctan2(d.x, d.z) + zufall.f(-1, 1);
    V2 o = g.pos + V2{sinus(a0), kosinus(a0)} * (g.dick + 3);
    imFeld(o, .8f);
    if (const int n = erzeuge(Art::Pustepilz, o); n >= 0) ge[size_t(n)].matt = true, melde(EA::Platsch, o, 1);
}
void Welt::koenigEins() {
    auto& b = boss;
    auto &x = ge[size_t(b.teil[0])], &y = ge[size_t(b.teil[1])];
    x.pos = (x.pos + y.pos) * .5f, x.dick = 1.15f;
    imFeld(x.pos, .5f + x.dick);
    y.lebt = false, b.teil[1] = -1, b.krone = 0;
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    bossZustand(BZ::Laeuft, 40);
    melde(EA::BossWirkt, x.pos, 3);
}
void Welt::kroneHeim() {
    if (krone.z == KZ::Sitzt) return;
    melde(EA::Krone, krone.ort, 0, El::Kein, ge[boss.vorn()].pos);
    krone.z = KZ::Sitzt, krone.wer = -1, krone.ruhe = 40;
}
void Welt::kroneWurf(int i) {
    const int k = kroneFreund(i);
    if (k < 0) return;
    sp[i].blick = norm(sp[k].pos - sp[i].pos);
    krone.z = KZ::Fliegt, krone.von = sp[i].pos, krone.ort = sp[k].pos, krone.wer = k, krone.t = 0;
    gutschrift(i, 2);
    melde(EA::KroneWurf, sp[i].pos, float(i));
}
void Welt::kroneTakt() {
    auto& k = krone;
    auto& b = boss;
    if (b.art != BA::Schleimkoenig || b.z == BZ::Befreit) return;
    if (k.ruhe > 0) k.ruhe--;
    k.t++;
    if (k.z == KZ::Sitzt) return;
    if (k.z == KZ::Liegt) {
        for (int i = 0; i < MAX_SPIELER && k.t > 26; i++) {
            auto& p = sp[i];
            if (!p.aktiv || (p.z != SZ::Frei && p.z != SZ::Angriff) || p.fest > 0 || p.kraft == Kr::Riese || laenge(p.pos - k.ort) > 1.5f)
                continue;
            k.z = KZ::Kopf, k.wer = i, k.t = 0;
            melde(EA::KroneHat, p.pos, float(i));
            break;
        }
    } else if (k.z == KZ::Kopf) {
        auto& p = sp[k.wer];
        k.ort = p.pos;
        if (!p.aktiv || laesstLos(p) || p.fest > 0 || p.kraft == Kr::Riese) {
            melde(EA::KroneWeg, p.pos, float(k.wer));
            kroneFaellt(p.pos + norm(feldMitte() - p.pos) * 2.2f);
        }
    } else if (k.z == KZ::Fliegt) {
        if (k.t < 24) return;
        auto& p = sp[k.wer];
        if (p.aktiv && p.z != SZ::Blase && p.fest <= 0 && p.kraft != Kr::Riese) {
            k.z = KZ::Kopf, k.t = 0, k.ort = p.pos, k.zeit = std::max(k.zeit, 300);
            melde(EA::KroneHat, p.pos, float(k.wer));
        } else
            kroneFaellt(k.ort);
    }
}
int Welt::kroneSprung() const {
    return std::max(34, ansagezeit(w.br.klein + (spielerzahl() < 2 ? 12 : 4)) - 3 * krone.bonk);
}
int Welt::kroneRast() const { return 36 - 4 * int(stufe); }
// Beide hüpfen im selben Takt dorthin, wo die Krone gerade ist. Landen sie auf einem Fleck, macht es Bonk, und sie
// prallen weit auseinander. Ab Mittel springt der zweite dorthin, wohin der Held gerade läuft: Erst stehen, dann weg
void Welt::kroneJagd() {
    auto& k = krone;
    auto& b = boss;
    auto zurueck = [&] { kroneHeim(), bossZustand(BZ::Laeuft, 20); };
    if (k.z == KZ::Sitzt || b.teil[1] < 0) return zurueck();
    auto &x = ge[b.teil[0]], &y = ge[b.teil[1]];
    auto auseinander = [&] {
        const V2 m = (x.pos + y.pos) * .5f, d = norm(y.pos - x.pos);
        const float a = arctan2(d.x, d.z) + zufall.f(-.9f, .9f);
        const V2 weg{sinus(a) * 6, kosinus(a) * 6};
        x.von = x.pos, y.von = y.pos, x.nach = m - weg, y.nach = m + weg;
        imFeld(x.nach, .5f + x.dick), imFeld(y.nach, .5f + y.dick);
        k.satz = -PRALLT;
    };
    if (b.t == 1) {
        k.zeit = 1200, k.bonk = 0;
        auseinander();
    }
    k.zeit--;
    if (k.satz < 0) {
        const float f = 1 + float(++k.satz) / PRALLT, g = f * (2 - f);
        x.pos = x.von + (x.nach - x.von) * g, y.pos = y.von + (y.nach - y.von) * g;
        return;
    }
    const int sprung = kroneSprung(), rast = kroneRast();
    if (!k.satz && k.z == KZ::Kopf && k.t < 50) return;  // wer sie gerade nahm, darf erst einmal los
    if (k.z == KZ::Liegt && k.t < WARTET[int(stufe)] && (!k.satz || k.satz > sprung)) {
        k.satz = 0;
        return;
    }
    if (++k.satz > sprung + rast) k.satz = 1;
    if (k.satz == 1) {
        if (k.zeit <= 0) {  // außer Puste. Die Krone springt von selbst heim
            if (k.wer >= 0 && k.z == KZ::Kopf) gutschrift(k.wer, 6);
            return zurueck();
        }
        k.vor = {};
        if (k.z == KZ::Kopf && stufe != Stufe::Leicht && sp[k.wer].laeuft) {
            k.vor = sp[k.wer].vorher.weg;
            if (laenge(k.vor) > 1) k.vor = norm(k.vor);
            k.vor = k.vor * 2.4f;
        }
    }
    if (k.satz > sprung) return;
    koenigHuepft(b.teil[0], k.satz, k.ort, SATZ, sprung);
    if (!koenigHuepft(b.teil[1], k.satz, k.ort + k.vor, SATZ, sprung)) return;
    melde(EA::Platsch, x.pos, 1.2f), melde(EA::Platsch, y.pos, 1.2f);
    if (k.z == KZ::Liegt && k.t > 60 && std::min(laenge(x.pos - k.ort), laenge(y.pos - k.ort)) < 1.7f) return zurueck();
    if (laenge(x.nach - y.nach) > 1.5f) return;
    k.bonk++;
    if (k.wer >= 0) gutschrift(k.wer, 7);
    melde(EA::KroneBonk, (x.pos + y.pos) * .5f, float(zielStuecke() - zielFertig() - 1), El::Kein, {float(k.wer), 0});
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    panzerAb(ZS::Krone, (x.pos + y.pos) * .5f, k.wer);
    if (b.z != BZ::Klau) return;  // K.O.
    aufgabe() == ZS::Krone ? auseinander() : zurueck();
}
bool Welt::kroneComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& k = krone;
    if (!bossKampf() || k.z == KZ::Sitzt || p.z != SZ::Frei || p.fest > 0 || p.kraft == Kr::Riese) return false;
    if (k.z == KZ::Liegt) {  // einer holt sie. Menschen lässt er den Vortritt
        bool mensch = false, naeher = false;
        for (int q = 0; q < MAX_SPIELER; q++) {
            if (q == i || !sp[q].aktiv || sp[q].z == SZ::Blase || sp[q].kraft == Kr::Riese) continue;
            if (!sp[q].computer && !zielLaesst(i)) continue;  // steht nur herum
            mensch |= !sp[q].computer;
            naeher |= laenge(sp[q].pos - k.ort) + (q < i ? 0.f : .01f) < laenge(p.pos - k.ort);
        }
        if (naeher || k.t < (mensch ? 9999 : 40 + int(60 * (1 - koennen)))) return false;
        e = Eingabe{};
        e.weg = norm(k.ort - p.pos);
        return true;
    }
    if (k.z != KZ::Kopf || k.wer != i) return false;
    e = Eingabe{};
    const auto &x = ge[boss.teil[0]], &y = ge[boss.teil[1]];
    const V2 m = (x.pos + y.pos) * .5f, d = norm(y.pos - x.pos);
    const int merkt = 3 + int(16 * (1 - koennen));
    if (k.satz > 0 && k.satz <= kroneSprung()) {  // sie kommen: quer hinaus, dorthin, wo mehr Platz ist, und warten
        const float weit = std::min(laenge(p.pos - x.nach), laenge(p.pos - y.nach));
        V2 quer{-d.z, d.x};
        if (punkt(feldMitte() - p.pos, quer) < 0) quer = quer * -1;
        if (k.satz > merkt && weit < 2.5f) e.weg = quer;
        return true;
    }
    // zurück in die Mitte, aber zum Absprung hin stehen bleiben
    if (laenge(m - p.pos) > .5f && (k.satz < 0 || kroneSprung() + kroneRast() - k.satz > 7 * koennen))
        e.weg = norm(m - p.pos);
    return true;
}
}  // namespace sim
