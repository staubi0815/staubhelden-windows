// S-2 „Das Staubgeschwader": Oben auf der Burgmauer, davor geht es tief hinunter ins Tal. Flatterlinge fliegen in Reihen hin und
// her und rücken immer näher. Die Helden laufen auf dem Wehrgang und schießen nach oben. Wer Staub abbekommt, muss niesen und kann
// kurz nicht schießen, sonst passiert nichts. Heuballen halten den Staub ab, bis sie zerbröselt sind. Kommt das Geschwader an die
// Mauer, beginnt die Runde noch einmal, etwas ruhiger. Kein echter Gegner, darum eigene, leichte Figuren
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float FLUG = .3f, TEMPO[STUFEN] = {.75f, 1.05f, 1.3f, 1.55f}, FAELLT[STUFEN] = {.045f, .06f, .072f, .085f}, SINKT[STUFEN] = {.45f, .75f, .92f, 1.1f}, HOCH[STUFEN] = {.18f, .24f, .3f, .36f};
constexpr float HILFT[STUFEN] = {1.f, .7f, .4f, .1f};  // so weit daneben lenkt der Schuss noch nach
constexpr int RUHT[STUFEN] = {24, 28, 30, 31}, NIEST[STUFEN] = {40, 65, 80, 95}, WIRFT[STUFEN] = {130, 74, 52, 40};
constexpr int KOMMT = 80, PAUSE = 105, ANSAGE = PAUSE - 20, VOLL_WARTET = GW_LAEDT + 50, ZUSAMMEN = 40, FERTIG = 170, GOLDZEIT = 13 * TAKT, STEHT = 3 * TAKT, DRAUF[STUFEN] = {0, 50, 42, 36};
constexpr float GROSS[3] = {.62f, 1.05f, 1.6f}, DICK = .45f, TIEFER = .03f;  // DICK: so viel breiter trifft der dicke Schuss
bool Welt::gwLaeuft() const { return spiel.art == SA::Geschwader && kampf >= 0 && !gewonnen; }
V2 Welt::gwHeu(int k) const { return {(float(k) - float(GW_HEUBALLEN - 1) / 2) * 6.6f, GW_HEU}; }
void Welt::gwStarten() {
    geschwader = Geschwader{};
    hopser.fliegt.fill(0);
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++)  // jeder an seinem Platz zwischen den Heuballen
        if (sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase) auftauchen(i, feldMitte() + V2{std::min(9.4f, std::max(-9.4f, float(nr - spielerzahl() / 2) * 6.6f + 3.3f)), .4f}, false), nr++;
    spiel.runde = haltepunkt + 1;
    gwRunde();
}
// Immer drei Wellen nacheinander: gerade Reihen, ein Pfeil mit Dicken vorn, der Anführer in seinen Ringen. Läuft die Uhr weiter, kommen
// andere: zwei Schwärme, Schlangen, der Anführer mit Leibwache, danach wieder von vorn und schneller. Alle passen ganz ins Bild
void Welt::gwRunde() {
    auto& s = geschwader;
    const int n = spielerzahl();
    s.flieger.clear(), s.bolzen.clear(), s.staub.clear();
    if (s.welle < spiel.runde) s.welle = spiel.runde;
    s.form = (s.welle - 1) % GW_FORMEN;
    s.richtung = zufall.n() % 2 ? 1.f : -1.f, s.dreht = 0, s.sinkt = 0;
    s.t = 0, s.wirft = WIRFT[int(stufe)], s.nah = false, s.goldDa = false, s.goldKommt = GOLDZEIT / 2 + int(zufall.n() % 200);
    s.heu.fill(GW_HEUVOLL), s.steht.fill(0), s.niest.fill(0);
    auto dazu = [&](V2 o, int art, int gruppe = 0) {
        GwFlieger f;
        f.platz = o, f.art = art, f.gruppe = gruppe, f.leben = art == 0 ? 1 : art == 1 ? 3 : 6 + 4 * n;
        s.flieger.push_back(f);
    };
    auto ring = [&](int nr, int wieviele, float r, int art) {  // Winkel und Abstand
        for (int k = 0; k < wieviele; k++) dazu({6.2832f * float(k) / float(wieviele), r}, art, nr);
    };
    if (s.form == 0) {
        const int breit = 5 + n / 2 + (n > 2), reihen = n > 2 ? 5 : 4;
        for (int r = 0; r < reihen; r++)
            for (int k = 0; k < breit; k++) dazu({(float(k) - float(breit - 1) / 2) * 1.75f, float(r - reihen + 1) * 1.4f}, 0);
    } else if (s.form == 1) {
        const int arm = 3 + n / 2;
        for (int r = 0; r < (n > 2 ? 4 : n > 1 ? 3 : 2); r++)
            for (int k = -arm; k <= arm; k++) dazu({float(k) * 1.6f, -std::fabs(float(k)) * .4f - float(r) * 1.25f - 1.9f}, 0);
        for (int k = 0; k < 1 + n; k++) dazu({(float(k) - float(n) / 2) * 3.1f, 0}, 1);
    } else if (s.form == 2) {
        dazu({0, 0}, 2);
        ring(1, 6 + n / 2, 3.1f, 0), ring(2, 7 + 2 * n, 4.7f, 0);
        if (n > 1) ring(3, 9 + 2 * n, 6.2f, 0);
    } else if (s.form == 3) {
        for (int g : {-1, 1})
            for (int r = 0; r < 3 + (n > 2); r++)
                for (int k = 0; k < 3 + n / 3; k++) dazu({float(g) * 3.9f + (float(k) - float(2 + n / 3) / 2) * 1.5f, float(r - 2) * 1.4f}, r == 2 && k == 1 ? 1 : 0, g);
    } else if (s.form == 4) {
        for (int r = 0; r < 2 + n / 2; r++)
            for (int k = 0; k < 11; k++) dazu({float(k - 5) * 1.2f, -float(r) * 1.6f}, 0, k + r * 2);
    } else {
        dazu({0, 0}, 2);
        ring(1, 3 + n / 2, 3.7f, 1), ring(2, 8 + 2 * n, 5.9f, 0);
    }
    s.alle = int(s.flieger.size());
    float oben = 0, unten = 0;
    for (auto& f : s.flieger) oben = std::min(oben, gwPlatz(f).z), unten = std::max(unten, gwPlatz(f).z);
    s.mitte = {0, GW_AB - 3 - unten};
    s.kommt = std::max(-10.2f, GW_AB - .4f - oben) - s.mitte.z;  // so weit fliegt sie herein, bis auch der Oberste zu sehen und zu treffen ist
}
V2 Welt::gwPlatz(const GwFlieger& f) const {
    const auto& s = geschwader;
    if ((s.form == 2 || s.form == 5) && f.gruppe) {
        const float a = f.platz.x + (f.gruppe == 3 ? .6f : f.gruppe == 2 ? -.7f : 1.f) * s.dreht;
        return {sinus(a) * f.platz.z, kosinus(a) * f.platz.z * .8f};
    }
    if (s.form == 3) return f.platz + V2{float(f.gruppe) * 1.2f * sinus(s.dreht * 1.5f), float(f.gruppe) * .9f * sinus(s.dreht * 2.1f)};  // aufeinander zu und auseinander
    if (s.form == 4) return f.platz + V2{0, 1.3f * sinus(float(f.gruppe) * .6f + s.dreht * 3)};
    return f.platz;
}
void Welt::gwWeg(GwFlieger& f, int wer) {
    if (f.z != 1) return;
    f.z = 2, f.t = 0;
    if (wer >= 0) gutschrift(wer, f.art ? 5 : 2);
    teamPunkte += f.art ? 4 : 1;
    melde(EA::GwTrifft, feldMitte() + f.o, float(wer), El::Kein, {float(f.art), 0});
}
bool Welt::gwTrifft(GwBolzen& b) {
    auto& s = geschwader;
    if (s.goldDa && std::fabs(b.o.x - s.gold) < 1 && std::fabs(b.o.z - GW_AB) < .8f) {
        s.goldDa = false, s.dreier = 7 * TAKT;
        gutschrift(b.wer, 8);
        melde(EA::GwGold, feldMitte() + b.o, float(b.wer));
        return true;
    }
    for (auto& f : s.flieger) {
        if (f.z != 1 || laenge(f.o - b.o) > GROSS[f.art] + .12f + (b.voll ? DICK : 0)) continue;
        if (!f.art) {
            gwWeg(f, b.wer);
            if (b.voll) continue;  // der dicke fliegt weiter und nimmt alle mit, die im Weg sind
            return true;
        }
        const bool zusammen = f.wer >= 0 && f.wer != b.wer && s.t - f.seit < ZUSAMMEN;
        f.leben -= (zusammen ? 2 : 1) + 2 * b.voll, f.wer = b.wer, f.seit = s.t;
        if (f.leben > 0) {
            melde(EA::GwTrifft, feldMitte() + b.o, float(b.wer), El::Kein, {float(f.art), 1});
            return true;
        }
        const V2 o = f.o;
        gwWeg(f, b.wer);
        melde(EA::GwPlatzt, feldMitte() + o, float(b.wer), El::Kein, {zusammen ? 1.f : 0.f, float(f.art)});
        for (auto& q : s.flieger)  // der ganze Staub fliegt auseinander und nimmt die Nachbarn mit
            if (q.z == 1 && !q.art && (f.art == 2 || laenge(q.o - o) < (zusammen ? 3.1f : 2.2f))) gwWeg(q, b.wer);
        return true;
    }
    return false;
}
void Welt::gwHeld(int i, Eingabe& e) {
    auto& s = geschwader;
    auto& p = sp[i];
    const bool will = e.angriff || e.spezial;
    e.angriff = e.spezial = e.abwehr = e.renn = e.sprung = false;
    if (p.z != SZ::Blase && laenge(e.weg) < .2f) p.blick = {0, -1};
    auto &r = s.ruht[size_t(i)], &laedt = s.laedt[size_t(i)], &wollte = s.will[size_t(i)];
    if (wellenPause > 0 || s.fertig || p.z == SZ::Blase) return void(laedt = wollte = 0);
    if (will) p.blick = {0, -1};
    if (will && !laedt) wollte = 14;  // zu früh gedrückt geht nicht verloren
    if (wollte > 0) wollte--;
    const bool niest = s.niest[size_t(i)] > 0, voll = laedt >= GW_LAEDT && (!niest || stufe == Stufe::Leicht);  // auf Leicht geht der dicke Schuss auch beim Niesen los
    auto schiesst = [&](bool dick) {
        const V2 o = p.pos - feldMitte();
        for (int k = s.dreier > 0 ? -1 : 0; k <= (s.dreier > 0 ? 1 : 0); k++) {
            GwBolzen b;
            b.o = {o.x, std::min(o.z, 0.f) - .9f}, b.quer = float(k) * .055f, b.wer = i, b.voll = dick;
            s.bolzen.push_back(b);
        }
        r = RUHT[int(stufe)] + 3 * (spielerzahl() - 1), wollte = 0;
        melde(EA::GwSchuss, p.pos, float(i), El::Kein, {s.dreier > 0 ? 1.f : 0.f, dick ? 1.f : 0.f});
    };
    // Kurz drücken schießt sofort. Weiter halten lädt auf, loslassen schickt den dicken Schuss los. Auf Leicht löst er sich irgendwann von selbst
    if (will) {
        if (++laedt == GW_LAEDT) melde(EA::Voll, p.pos + V2{0, -.6f}, float(i));
        if (stufe == Stufe::Leicht && laedt >= VOLL_WARTET && voll) schiesst(true), laedt = 1;
    } else {
        if (voll) schiesst(true);
        laedt = 0;
    }
    if (wollte > 0 && !r && !niest) schiesst(false);
}
bool Welt::gwSpiel() {
    auto& s = geschwader;
    const int st = int(stufe), n = spielerzahl();
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        s.ruht[size_t(i)] = std::max(0, s.ruht[size_t(i)] - 1), s.niest[size_t(i)] = std::max(st > 0 && s.steht[size_t(i)] > STEHT ? std::min(1, s.niest[size_t(i)]) : 0, s.niest[size_t(i)] - 1);  // wer im Staub stehen bleibt, niest weiter
        if (const float d = feldMitte().z + GW_VORN - p.pos.z; p.aktiv && d > 0) p.pos.z += std::min(d, .14f);  // sanft hinter die Heuballen
    }
    if (s.dreier > 0) s.dreier--;
    for (auto& f : s.flieger)
        if (f.z == 2) f.t++;
    // Bolzen. Fast getroffen zählt auf den leichten Stufen auch: Sie biegen ein wenig ab
    for (auto& b : s.bolzen) {
        float nah = st > 0 && s.steht[size_t(b.wer)] > STEHT ? 0 : HILFT[st], quer = b.quer;
        for (auto& f : s.flieger)
            if (f.z == 1 && f.o.z < b.o.z && b.o.z - f.o.z < 4)
                if (const float d = f.o.x - b.o.x; std::fabs(d) < nah) nah = std::fabs(d), quer = std::clamp(d, -.05f, .05f);
        b.o = b.o + V2{quer, -FLUG};
        if (gwTrifft(b) || b.o.z < GW_AB - 2) b.lebt = false;
    }
    std::erase_if(s.bolzen, [](auto& b) { return !b.lebt; });
    // Staub fällt: Heuballen halten ihn auf, wer springt oder den Schild hebt, bekommt nichts ab
    for (auto& q : s.staub) {
        q.z += FAELLT[st];
        for (int k = 0; k < GW_HEUBALLEN; k++)
            if (auto& h = s.heu[size_t(k)]; h > 0 && std::fabs(q.x - gwHeu(k).x) < 1.15f && std::fabs(q.z - GW_HEU) < .3f)
                h--, melde(EA::GwHeu, feldMitte() + q, float(k), El::Kein, {float(h), 0}), q.z = 99;
        for (int i = 0; i < MAX_SPIELER && q.z < 90; i++) {
            auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase || p.y > HOCH[st] || laenge(p.pos - feldMitte() - q) > .52f) continue;
            melde(EA::GwHatschi, p.pos, float(i), El::Kein, {s.niest[size_t(i)] && s.steht[size_t(i)] <= STEHT ? 0.f : 1.f, 0});
            s.niest[size_t(i)] = NIEST[st], q.z = 99;
            if (st > 0) s.laedt[size_t(i)] = std::min(s.laedt[size_t(i)], 1);  // vor Schreck ist die Armbrust wieder leer
        }
    }
    std::erase_if(s.staub, [](auto& q) { return q.z > 3; });
    if (s.fertig) return ++s.fertig < FERTIG;
    if (s.pause > 0) {
        if (--s.pause == ANSAGE) melde(EA::GwRunde, feldMitte(), float((s.welle - 1) % GW_FORMEN), El::Kein, {float(s.welle), 0});  // erst die Ansage, dann kommen sie: Sonst verdeckt sie den Himmel
        if (!s.pause) gwRunde();
        return true;
    }
    s.t++;
    int da = 0;
    for (auto& f : s.flieger) da += f.z == 1;
    if (!da) {
        s.staub.clear();
        if (letzteRunde(3)) {
            s.fertig = 1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) gutschrift(i, 10);
            melde(EA::GwFertig, feldMitte());
            return true;
        }
        haltepunkt = spiel.runde++, s.welle++, s.pause = PAUSE;
        return true;
    }
    // Die Formation: hin und her, am Rand ein Stück tiefer. Je weniger es sind, desto schneller
    const float sanft = 1 - .15f * float(std::min(s.versuch, 4)), rest = float(da) / float(std::max(1, s.alle));
    float l = 99, r = -99, tiefst = -99;
    for (auto& f : s.flieger) {
        if (f.z != 1) continue;
        f.o = s.mitte + gwPlatz(f) + V2{0, .12f * sinus(float(s.t) * .09f + f.platz.x * 2)};
        l = std::min(l, f.o.x), r = std::max(r, f.o.x), tiefst = std::max(tiefst, f.o.z + (f.art ? .4f : 0.f));
    }
    s.dreht += .011f * (1 + .3f * float(st));
    if (s.t < KOMMT) {  // sie kommen hinter den Bergen hervor
        s.mitte.z += s.kommt / KOMMT;
        return true;
    }
    s.mitte.x += s.richtung * TEMPO[st] * sanft * (1 + 1.5f * (1 - rest)) * (n > 2 ? 1.1f : 1.f) * (1 + .12f * float((s.welle - 1) / GW_FORMEN)) * DT;
    const float tiefer = std::min(s.sinkt, TIEFER);  // sie sinkt sanft, kein Ruck
    s.mitte.z += tiefer, s.sinkt -= tiefer;
    if ((s.richtung > 0 && r > GW_BREIT - .8f) || (s.richtung < 0 && l < -GW_BREIT + .8f)) {
        s.richtung = -s.richtung;
        if (stufe != Stufe::Leicht || tiefst < GW_WALL - 3.2f) s.sinkt += SINKT[st] * sanft * (s.form == 2 || s.form == 5 ? 1.3f : 1.f);
    }
    if (!s.nah && tiefst > GW_WALL - 1.6f) s.nah = true, melde(EA::GwNah, feldMitte());
    if (tiefst > GW_WALL - .3f) {  // an der Mauer: Sie drehen ab, und die Runde beginnt noch einmal
        s.versuch += mitgemacht(), spiel.t = 0;
        melde(EA::GwDurch, feldMitte(), float(s.versuch));
        gwRunde();
        s.pause = 90, s.flieger.clear();
        return true;
    }
    // Staub werfen: Wer es tut, wackelt vorher kurz. Nur wer niemanden unter sich hat
    if (--s.wirft <= 0) {
        s.wirft = int(float(WIRFT[st]) * zufall.f(.7f, 1.3f) / sanft) * 6 / (5 + n);
        const int k = int(zufall.n() % uint32_t(s.flieger.size()));
        for (size_t q = 0; q < s.flieger.size(); q++) {
            auto& f = s.flieger[(size_t(k) + q) % s.flieger.size()];
            if (f.z != 1 || f.wirft) continue;
            if (std::any_of(s.flieger.begin(), s.flieger.end(), [&](auto& u) { return u.z == 1 && u.o.z > f.o.z + .4f && std::fabs(u.o.x - f.o.x) < .7f; })) continue;
            f.wirft = 26;
            break;
        }
    }
    if (st > 0)  // ab Mittel: Wer wie angewurzelt steht, bekommt den Staub gezielt auf die Nase und muss ausweichen
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = sp[size_t(i)];
            auto &steht = s.steht[size_t(i)], &drauf = s.drauf[size_t(i)];
            steht = !p.aktiv || laenge(p.vorher.weg) > .2f ? 0 : steht + 1, drauf = std::max(0, drauf - 1);
            if (steht < STEHT || drauf) continue;
            const float x = p.pos.x - feldMitte().x - s.richtung * TEMPO[st] * .43f;
            for (auto& f : s.flieger) {
                if (f.z != 1 || f.wirft || std::fabs(f.o.x - x) > .45f) continue;
                f.wirft = 26, drauf = DRAUF[st];
                break;
            }
        }
    for (auto& f : s.flieger) {
        if (f.z != 1 || !f.wirft || --f.wirft) continue;
        for (int k = f.art == 2 ? -1 : 0; k <= (f.art == 2 ? 1 : 0); k++) s.staub.push_back(f.o + V2{float(k) * 1.3f, .6f});
        melde(EA::GwWirft, feldMitte() + f.o);
    }
    // Ab und zu fliegt oben ein goldener vorbei: Wer ihn trifft, schenkt allen den Dreierschuss
    if (s.goldDa) {
        s.gold += s.goldAb * 4.2f * DT;
        if (std::fabs(s.gold) > GW_BREIT + 3) s.goldDa = false;
    } else if (--s.goldKommt <= 0) {
        s.goldKommt = GOLDZEIT, s.goldDa = true, s.goldAb = zufall.n() % 2 ? 1.f : -1.f, s.gold = -s.goldAb * (GW_BREIT + 2.5f);
        melde(EA::GwGoldKommt, feldMitte() + V2{s.gold, GW_AB});
    }
    return true;
}
// Jeder nimmt den Tiefsten in seiner Gegend, zielt voraus und weicht dem Staub aus
bool Welt::gwComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = geschwader;
    const auto& p = sp[i];
    if (!gwLaeuft() || wellenPause > 0 || p.z == SZ::Blase) return false;
    e = Eingabe{};
    const int n = std::max(1, spielerzahl());
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    const V2 ich = p.pos - feldMitte();
    const float heim = (float(nr) - float(n - 1) / 2) * (2 * GW_BREIT / float(n)) * .8f;
    float hin = s.fertig || s.pause ? ich.x : heim, best = 1e9f;
    bool da = false;
    for (auto& f : s.flieger) {
        if (f.z != 1) continue;
        const float lauf = (ich.z - f.o.z) / FLUG, x = f.o.x + (!f.gruppe || s.form == 4 ? s.richtung * TEMPO[int(stufe)] * DT * lauf * 1.2f : 0.f);
        const float wert = std::fabs(x - ich.x) + (n > 2 ? 1.f : .5f) * std::fabs(x - heim) - .5f * f.o.z - (f.art == 1 ? 2.f : 0.f);
        if (wert < best) best = wert, hin = x, da = true;
    }
    if (s.goldDa && std::fabs(s.gold - ich.x) < 6) hin = s.gold + s.goldAb * 4.2f * DT * (ich.z - GW_AB) / FLUG, da = true;
    const float zittert = (1 - koennen) * 1.3f * sinus(float(takt) * .027f + float(i) * 1.9f);
    hin = std::clamp(hin + zittert, -GW_BREIT + .8f, GW_BREIT - .8f);
    const float d = hin - ich.x;
    // Er tippt. Stehen mehrere übereinander oder ist es ein Dicker, lädt er auf
    int drueber = 0;
    for (auto& f : s.flieger) drueber += f.z == 1 && std::fabs(f.o.x - ich.x) < 1.2f ? 1 + 2 * (f.art > 0) : 0;
    const int laedt = s.laedt[size_t(i)];
    const bool lohnt = drueber >= 3 && koennen > .4f;
    e.angriff = laedt ? lohnt && (laedt <= GW_LAEDT + 3 || std::fabs(d) > .8f) && laedt < 150 : da && std::fabs(d) < .8f && !s.ruht[size_t(i)];
    if (std::fabs(d) > .15f) e.weg = {std::clamp(d * 1.5f, -1.f, 1.f), 0};
    const uint32_t wuerfel = (uint32_t(takt / 50) * 2654435761u ^ uint32_t(i + 1) * 40503u) % 100;
    if (wuerfel < uint32_t(25 + 65 * koennen))
        for (auto& q : s.staub)
            if (q.z < ich.z + .4f && ich.z - q.z < 2.6f && std::fabs(q.x - ich.x) < 1) e.weg = {q.x > ich.x ? -1.f : 1.f, 0};
    return true;
}
}  // namespace sim
