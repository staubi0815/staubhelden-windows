// 6-4 Der Drache: Böse ist er nicht, nur die Nase ist voll Staub. Er liegt quer am Rand, nur Hals und Kopf reichen auf den Platz.
// Niest er, hilft bloß ein Felsen als Deckung. Seine Schuppen sind hart: Knallfässer an die Nase, dann liegt er K.O. (ziel.cpp, knallfass.cpp).
// In der zweiten Runde schwebt er über dem Platz, da hilft nur ein Funkenfass, in der dritten braucht es beides. Zum Schluss ziehen alle ein riesiges Taschentuch zur Nase
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float WEICH = 1.6f, HALB[STUFEN] = {.6f, .68f, .74f, .78f}, BLAEST[STUFEN] = {1.4f, 1.9f, 2.3f, 2.6f};
constexpr int HAELT[STUFEN] = {3, 2, 1, 1}, SCHWEBT[STUFEN] = {500, 440, 400, 370}, RUSST = 46;
constexpr V2 LIEGT[4] = {{-6.5f, 1.2f}, {6.5f, 1.8f}, {.4f, 3.2f}, {-.6f, -2.4f}};  // hier fallen die Felsen
}  // namespace
V2 Welt::drVor() const { return drache.seite == 0 ? V2{0, 1} : V2{drache.seite == 1 ? -1.f : 1.f, 0}; }  // dorthin schaut er
V2 Welt::drQuer() const { return drache.seite == 0 ? V2{1, 0} : V2{0, 1}; }
float Welt::drTief() const { return 2 * (drache.seite ? feldHalb().x : feldHalb().z); }
float Welt::drBreit() const { return drache.seite ? feldHalb().z : feldHalb().x; }
V2 Welt::drWurzel() const { return feldMitte() - drVor() * (drTief() / 2); }  // hier kommt der Hals herein
V2 Welt::drTuchOrt() const { return ge[size_t(boss.teil[0])].pos + drVor() * 3.5f; }
void Welt::drFelsen(bool sofort) {  // so viele, wie noch fehlen
    auto& s = drache;
    const int soll = spielerzahl() > 2 ? 4 : 3;
    for (int k = 0; k < soll; k++) {
        auto& f = s.fels[size_t(k)];
        if (f.z) continue;
        f = DrFels{};
        f.o = feldMitte() + LIEGT[k] + V2{zufall.f(-1, 1), zufall.f(-.8f, .8f)};
        f.halt = HAELT[int(stufe)], f.z = sofort ? 2 : 1;
        if (sofort) continue;
        gefahr(GF::Kreis, f.o, f.o, 1.35f, 0, DR_FAELLT, 1, 1, -1);
        melde(EA::DrFelsFaellt, f.o, float(k));
    }
}
void Welt::dracheStarten() {
    const int schon = drache.lang;  // die Müdigkeit bleibt auch nach einem neuen Versuch
    drache = Drache{}, drache.lang = schon;
    ge[size_t(boss.teil[0])].pos = drWurzel() + drVor() * DR_RAGT;
    drFelsen(true);
    fassWeg();
}
// Im Schatten eines Felsens weht das Niesen vorbei
bool Welt::drSchatten(int k, V2 p) const {
    const auto& f = drache.fels[size_t(k)];
    if (f.z != 2) return false;
    const V2 kopf = ge[size_t(boss.teil[0])].pos, e = norm(f.o - kopf), d = p - kopf;
    const float l = punkt(d, e) - laenge(f.o - kopf), quer = std::fabs(d.x * e.z - d.z * e.x);
    return l > -.2f && l < DR_SCHATTEN && quer < 1.25f + .1f * l;
}
bool Welt::drSchutz(V2 p) const {
    if (boss.art != BA::Drache) return false;
    for (int k = 0; k < 4; k++)
        if (drSchatten(k, p)) return true;
    return false;
}
void Welt::drRand(V2& p, float r) const {
    if (boss.art != BA::Drache || kampf < 0) return;
    for (auto& f : drache.fels)
        if (f.z == 2)
            if (const V2 d = p - f.o; laenge(d) < .95f + r)  // landet er auf einem, der gerade nichts abbekommt, schiebt er ihn in ein paar Takten beiseite und nicht mit einem Ruck
                p = p + (laenge(d) > .01f ? norm(d) : V2{0, 1}) * std::min(.4f, .95f + r - laenge(d));
}
// Läuft immer mit: Kopf, Felsen, Taschentuch
void Welt::dracheTakt() {
    auto& b = boss;
    auto& s = drache;
    auto& g = ge[size_t(b.teil[0])];
    for (int k = 0; k < 4; k++)
        if (auto& f = s.fels[size_t(k)]; f.z == 1 && ++f.t >= DR_FAELLT) f.z = 2, f.t = 0, melde(EA::DrFelsLiegt, f.o, float(k));
    s.lang++;
    s.liegt = b.z == BZ::Wanken ? s.liegt + 1 : 0;
    if (b.z != BZ::Angriff) s.wind = 0, s.hoch = 0;
    if (panzerDa()) {
        const auto davor = b.z;
        drFaesser();
        if (b.z != davor) return;
    }
    if (b.z == BZ::Zieht) drTuchTakt();
    if (b.z == BZ::Befreit) return;
    if (b.z == BZ::Angriff && b.angriff == 3) return;  // er fliegt
    const bool schwebt = b.z == BZ::Angriff && b.angriff == 5;
    if (b.z == BZ::Laeuft && b.t == 1) {
        int da = 0;
        for (auto& f : s.fels) da += f.z > 0;
        if (da < 2 + (spielerzahl() > 2)) drFelsen(false);
    }
    const float weit = drBreit() - 4.5f;
    float hin = s.quer;
    if (b.z == BZ::Laeuft && b.ziel >= 0) hin = punkt(sp[size_t(b.ziel)].pos - feldMitte(), drQuer());
    if (b.z == BZ::Wandel) hin = 0;
    if (schwebt) hin = weit * sinus(float(takt) * .019f);
    hin = std::clamp(hin, -weit, weit);
    s.quer += std::clamp(hin - s.quer, -2.4f * DT, 2.4f * DT) * (g.frost > 0 ? .5f : 1.f);
    const V2 soll = drWurzel() + drVor() * (DR_RAGT + (s.liegt ? .9f : 0.f)) + drQuer() * s.quer;
    g.pos = g.pos + (soll - g.pos) * .2f;
    if (b.z != BZ::Laeuft && b.z != BZ::Angriff) g.blick = norm(g.blick + (drVor() - g.blick) * .1f);
}
V2 Welt::drNase() const { return ge[size_t(boss.teil[0])].pos + drVor() * .9f; }
// Hoch genug für ein Funkenfass: Er schwebt, hebt gerade ab oder setzt gerade auf
bool Welt::drFliegt() const {
    if (boss.art != BA::Drache || boss.z != BZ::Angriff) return false;
    const int an = boss.t - boss.ansage;
    return (boss.angriff == 5 && boss.t > 12 && an < SCHWEBT[int(stufe)] - 6) || (boss.angriff == 3 && ((boss.t > 12 && an < 0) || (an > DR_FLUG + 10 && an < DR_FLUG + drache.sinkt - 4)));
}
// Fässer rollen herein, und eines trifft vielleicht die Nase
void Welt::drFaesser() {
    auto& b = boss;
    auto& s = drache;
    const bool funke = aufgabe() == ZS::Funkenfass, fliegt = drFliegt();
    const V2 nase = drNase();
    for (auto& f : faesser)  // die falschen von vorhin
        if (f.z == FZ_LIEGT && f.funke != funke) melde(EA::FassFort, dinge[size_t(f.ding)].pos), fassFort(f);
    if (++s.fassUhr >= 0 && fassZahl(funke) < (spielerzahl() > 2 ? 3 : 2)) {
        s.fassUhr = -70;
        if (V2 o; fassPlatz(nase, o)) {
            const V2 m = feldMitte(), h = feldHalb();
            const bool lang = s.seite == 0;  // vom Rand neben oder gegenüber von ihm, nie unter ihm hervor
            fassRein(lang ? V2{m.x + (o.x > m.x ? 1.f : -1.f) * (h.x - .5f), o.z} : V2{o.x, m.z + (o.z > m.z ? 1.f : -1.f) * (h.z - .5f)}, o, funke);
        }
    }
    const bool luft = b.z == BZ::Angriff && b.angriff == 0 && b.t < b.ansage;  // holt er Luft, saugt er es noch von weiter weg an
    const auto t = fassTakt(nase, luft ? 3.2f : 2.4f);
    if (!t.da) return;
    if (t.funke != fliegt || t.funke != funke) return zielPrallt(nase, -1, drVor(), true), melde(EA::ZielNein, t.wer >= 0 ? sp[size_t(t.wer)].pos : nase, float(t.wer), El::Kein, {float(int(aufgabe())), 0});
    s.russ = takt;
    melde(EA::FassTrifft, nase, float(t.wer), El::Kein, {float(t.funke), 0});
    if (t.funke) melde(EA::DrPlumps, nase);
    for (auto& f : gf)
        if (f.von == b.teil[0]) f.lebt = false;
    if (b.angriff == 3 && b.z == BZ::Angriff && b.t > b.ansage) ge[size_t(b.teil[0])].pos = drWurzel() + drVor() * DR_RAGT;
    b.luft = false, s.hoch = 0, s.wind = 0;
    if (!panzerAb(t.funke ? ZS::Funkenfass : ZS::Knallfass, nase, t.wer) || !panzerDa()) return;
    bossZustand(BZ::Luecke, RUSST);  // hustet Ruß
}
// Am Boden ist die Nase weich
void Welt::dracheTreffer(int i, float& f) {
    if (boss.art != BA::Drache || boss.teil[0] != i) return;
    if (stufe != Stufe::Hardcore) f *= 1 + .08f * float(std::max(0, boss.zahl - 10)) + (helfer ? .3f : 0.f) + .2f * float(std::min(pech, 4)) + float(std::max(0, drache.lang - 150 * TAKT)) / (60 * TAKT);  // mit der Zeit wird er müde
    f *= WEICH;
}
// Der letzte Staub sitzt fest: Jetzt hilft nur noch Schnäuzen
void Welt::drTuch() {
    auto& s = drache;
    s.tuch = 1, s.zieht = 0, s.troet = 0, s.haelt.fill(false);
    boss.leben = 1, boss.wanken = 0, boss.folge = -1;
    ruhe();
    fassWeg();  // sonst knallt noch eines zwischen den Helden
    const V2 tuch = drWurzel() + drVor() * (DR_RAGT + 3.5f) + drQuer() * s.quer;
    for (int k = 0; k < 4; k++)  // vor der Nase muss Platz für alle sein
        if (auto& f = s.fels[size_t(k)]; f.z == 1) f.z = 0;
        else if (f.z && laenge(f.o - tuch) < DR_TUCH + 1.f) f.z = 0, melde(EA::DrFelsWeg, f.o, float(k));
    bossZustand(BZ::Zieht);
    melde(EA::DrTuch, drTuchOrt());
}
bool Welt::drTuchHeld(int i, const Eingabe& e) {
    if (boss.art != BA::Drache || boss.z != BZ::Zieht || drache.troet) return false;
    auto& p = sp[size_t(i)];
    auto& h = drache.haelt[size_t(i)];
    const bool nun = drache.tuch > 60 && p.z == SZ::Frei && e.sprung && laenge(p.pos - drTuchOrt()) < DR_TUCH;
    if (nun && !h) melde(EA::DrPackt, p.pos, float(i));
    if (h = nun; !h) return false;
    p.laeuft = p.rennt = false, p.schub = p.gleit = {}, p.ladung = 0;
    p.blick = norm(ge[size_t(boss.teil[0])].pos - p.pos);
    return true;
}
void Welt::drTuchTakt() {
    auto& s = drache;
    s.tuch++;
    for (int i = 0; i < MAX_SPIELER; i++)  // beim Schnäuzen sind alle dabei, auch wer gerade noch umfiel: Hier greift niemand mehr an, sonst käme keiner wieder hoch
        if (sp[size_t(i)].aktiv && sp[size_t(i)].z == SZ::Blase) befreie(i, -1);
    if (s.troet) {
        if (++s.troet < DR_TROET) return;
        for (int k = 0; k < 4; k++)
            if (auto& f = s.fels[size_t(k)]; f.z) f.z = 0, melde(EA::DrFelsWeg, f.o, float(k));
        s.geputzt = true;
        return bossTreffer(boss.leben);
    }
    int zieht = 0, alle = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase) alle++, zieht += s.haelt[size_t(i)];
        else s.haelt[size_t(i)] = false;
    if (zieht) s.zieht += float(zieht) / float(std::max(1, alle)) * (zieht == alle ? 1.f : .75f) / 170;
    if (zieht && s.tuch % 30 == 0) melde(EA::DrZieht, drTuchOrt(), s.zieht);
    if (s.zieht < 1) return;
    s.troet = 1;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (s.haelt[size_t(i)]) gutschrift(i, 6), s.haelt[size_t(i)] = false;
    melde(EA::DrTroet, drTuchOrt());
}
// 0 Hatschi, 1 Flügelwind, 2 Schwanzfeger, 3 Überflug, 4 Schluckauf, 5 Schweben
bool Welt::dracheAngriff() {
    auto& b = boss;
    auto& s = drache;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe);
    auto& g = ge[size_t(nr)];
    const V2 vor = drVor(), quer = drQuer();
    if (b.angriff == 5 && b.t == 1 && b.zahl % 3 == 0) b.angriff = 3;  // jedes dritte Mal fliegt er hinüber auf eine andere Seite
    if (b.angriff == 0) {
        if (b.t == 1) {
            b.ansage = std::max(100, b.ansage * 3 / 2);
            const V2 d = b.ziel >= 0 ? norm(sp[size_t(b.ziel)].pos - g.pos) : vor;
            const float w = std::clamp(arctan2(punkt(d, quer), std::max(.1f, punkt(d, vor))), -.4f, .4f);
            s.weht = vor * kosinus(w) + quer * sinus(w), g.blick = s.weht;
            gefahr(GF::Faecher, g.pos, s.weht, 34, kosinus(HALB[st]), b.ansage, 1, schaden, nr);
        }
        g.blick = s.weht;
        for (int k = 0; k < 3; k++)
            if (b.t == std::max(2, b.ansage * k * 3 / 10)) melde(EA::DrHa, g.pos, float(k));
        if (b.t == b.ansage) {
            melde(EA::DrHatschi, g.pos, 0, El::Kein, s.weht);
            for (int i = 0; i < MAX_SPIELER; i++) {
                auto& p = sp[size_t(i)];
                if (!p.aktiv || p.z == SZ::Blase || p.z == SZ::Schild || punkt(norm(p.pos - g.pos), s.weht) < kosinus(HALB[st]) || drSchutz(p.pos)) continue;
                p.schub = p.schub + s.weht * 11.f;
            }
        }
        if (b.t == b.ansage + 2)
            for (int k = 0; k < 4; k++) {
                auto& f = s.fels[size_t(k)];
                if (f.z != 2 || punkt(norm(f.o - g.pos), s.weht) < kosinus(HALB[st] + .1f)) continue;
                f.t = 0;
                if (--f.halt > 0) melde(EA::DrFelsKnackt, f.o, float(k));
                else f.z = 0, melde(EA::DrFelsWeg, f.o, float(k));
            }
        if (b.t < b.ansage + 40) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 1) {
        const int je = 52 - 6 * st - 3 * spielerzahl(), klein = std::max(ansagezeit(w.br.klein), 28), t = b.t - b.ansage;
        g.blick = norm(g.blick + (vor - g.blick) * .1f);
        if (b.t == 1) melde(EA::DrRichtet, g.pos);
        if (t == 0) melde(EA::DrWind, g.pos, 0, El::Kein, vor);
        s.wind = t > 0 && t < DR_WIND ? std::min({1.f, float(t) / 30, float(DR_WIND - t) / 30}) : 0;
        if (s.wind > 0)
            for (auto& p : sp)
                if (p.aktiv && p.z != SZ::Blase && p.z != SZ::Schild && p.z != SZ::Haufen && !drSchutz(p.pos)) p.pos = p.pos + vor * (BLAEST[st] * s.wind * DT);
        if (t >= 0 && t < DR_WIND - 40 && t % je == 0) {
            const int wer = bossZiel();
            const float weit = drBreit() - 1.2f, q = std::clamp((t / je % 3 == 2 ? zufall.f(-weit, weit) : wer >= 0 ? punkt(sp[size_t(wer)].pos - feldMitte(), quer) : 0.f), -weit, weit);
            const V2 ab = drWurzel() + quer * q + vor * .4f;
            gefahr(GF::Bahn, ab, ab + vor * (drTief() - .8f), 1, .85f, klein, drache.seite ? 74 : 52, schaden, nr);
        }
        if (t < DR_WIND + 6) return false;
        s.wind = 0, b.schritt = -1;
        return true;
    }
    if (b.angriff == 2) {
        const int male = st ? 2 : 1, wischt = drache.seite ? 34 : 46, je = b.ansage + wischt + DR_PAUSE;
        const float halb = drache.seite ? 3.1f : 3.4f, tief = drTief();
        for (int k = 0; k < male; k++) {
            const int ab = 1 + k * je;
            if (b.t == ab) {
                const float t0 = s.seite ? tief * (k ? .3f : .56f) : tief * (k ? .36f : .7f), v = (b.zahl + k) % 2 ? 1.f : -1.f;
                const V2 m = drWurzel() + vor * t0;
                s.feger = m, s.fegt = quer * v;
                gefahr(GF::Bahn, m - quer * (v * drBreit()), m + quer * (v * drBreit()), 1, halb, b.ansage, wischt, schaden, nr);
                melde(EA::DrKlopft, m - quer * (v * (drBreit() - 1)), float(k));
            }
            if (b.t == ab + b.ansage) melde(EA::DrFegt, s.feger, float(k), El::Kein, s.fegt);
        }
        if (b.t < (male - 1) * je + b.ansage + wischt + 6) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 3) {
        const int an = b.t - b.ansage, unten = DR_FLUG + s.sinkt;
        if (b.t == 1) {
            s.sinkt = std::max(DR_SINKT, ansagezeit(75));
            s.neu = (s.seite + 1 + int(zufall.n() % 2)) % 3;
            const V2 ab = drWurzel() + quer * s.quer;
            b.von = ab, b.nach = ab + vor * drTief();
            gefahr(GF::Bahn, b.von, b.nach, 1, 2.7f, b.ansage, DR_FLUG, schaden, nr);
            melde(EA::DrHebt, g.pos);
        }
        b.luft = b.t > 16 && an < unten;
        g.z = b.luft ? GZ::Entsteht : GZ::Pause;
        if (an == 0) melde(EA::DrFliegt, b.von, 0, El::Kein, b.nach);
        if (an > 0 && an <= DR_FLUG) g.pos = b.von + (b.nach - b.von) * (float(an) / DR_FLUG), imFeld(g.pos, 1);
        if (an == DR_FLUG) {
            s.seite = s.neu, s.quer = 0;
            drFelsen(false);
            gefahr(GF::Kreis, drWurzel() + drVor() * DR_RAGT, {}, 3.3f, 0, s.sinkt, 1, schaden, nr);
        }
        if (an > DR_FLUG) g.pos = g.pos + (drWurzel() + drVor() * DR_RAGT - g.pos) * .1f, g.blick = drVor();
        if (an == unten) g.pos = drWurzel() + drVor() * DR_RAGT, melde(EA::DrLandet, g.pos);
        if (an < unten + 16) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 5) {  // schwebt am Rand hin und her und schüttelt Staub herunter
        const int an = b.t - b.ansage, lang = SCHWEBT[st], je = 74 - 8 * st - 4 * spielerzahl(), klein = std::max(ansagezeit(w.br.klein), 32);
        if (b.t == 1) melde(EA::DrSchwebt, g.pos);
        b.luft = b.t > 12 && an < lang;
        g.z = b.luft ? GZ::Entsteht : GZ::Pause;
        s.hoch = std::clamp(float(b.t - 8) / float(std::max(1, b.ansage - 8)), 0.f, 1.f) * std::clamp(float(lang + 14 - an) / 28, 0.f, 1.f);
        g.blick = norm(g.blick + (vor - g.blick) * .1f);
        if (an > 0 && an < lang - 40 && an % je == 0) {
            const int wer = bossZiel();
            V2 o = wer >= 0 ? sp[size_t(wer)].pos : feldMitte();
            if (an / je % 3 == 2) o = o + V2{zufall.f(-2, 2), 0};
            imFeld(o, .8f);
            gefahr(GF::Kreis, o, g.pos, 1.35f, 0, klein, 1, schaden, nr);
        }
        if (an == lang + 14) melde(EA::DrLandet, g.pos);
        if (an < lang + 22) return false;
        b.schritt = -1;
        return true;
    }
    const int hicks = 2 + (st > 0) + (st > 2), je = std::max(50, b.ansage * 4 / 5);
    const float reicht = s.seite ? 20.f : 15.f;
    for (int k = 0; k < hicks; k++) {
        if (b.t == 1 + k * je) gefahr(GF::Ring, g.pos, g.pos, reicht, g.dick + .8f, b.ansage, int(reicht * (5.7f - .3f * float(st))), schaden, nr);
        if (b.t == k * je + b.ansage) melde(EA::DrHicks, g.pos, float(k));
    }
    if (b.t < b.ansage + (hicks - 1) * je + 40) return false;
    b.schritt = -1;
    return true;
}
bool Welt::dracheComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& b = boss;
    if (b.art != BA::Drache || !bossKampf() || p.z == SZ::Blase || wellenPause > 0) return false;
    auto hin = [&](V2 z) {  // um die Felsen herum
        const V2 d = z - p.pos;
        V2 r = norm(d);
        for (auto& f : drache.fels) {
            const V2 q = f.o - p.pos;
            const float vor = punkt(q, r), quer = q.x * r.z - q.z * r.x;
            if (f.z == 2 && vor > 0 && vor < std::min(laenge(d), 3.f) && std::fabs(quer) < 1.5f) r = norm(r + V2{-r.z, r.x} * (quer > 0 ? 1.2f : -1.2f));
        }
        e.weg = laenge(d) > .3f ? r : d;
    };
    if (b.z == BZ::Zieht) {
        e = Eingabe{};
        const V2 o = drTuchOrt() + drQuer() * (1.1f * (float(i) - 1.5f)) + drVor() * .5f;
        if (laenge(p.pos - o) > .8f) hin(o);
        else e.sprung = drache.tuch > 60;
        return true;
    }
    const ZS was = aufgabe();
    const bool funke = was == ZS::Funkenfass, niest = b.z == BZ::Angriff && b.angriff == 0 && b.t <= b.ansage + 1;
    auto fass = [&] {
        if ((was != ZS::Knallfass && !funke) || !fassComputer(i, koennen, drNase(), !funke || drFliegt(), funke, e)) return false;
        if (laenge(e.weg) > .9f) hin(p.pos + e.weg * 4);
        return true;
    };
    if (p.last >= 0 && fass()) return true;  // hat eines: Das geht vor, ein Treffer hält auch das Niesen auf
    if (!niest) return fass();
    const uint32_t h = (uint32_t(b.zahl) * 2654435761u + uint32_t(i + 3) * 40503u) >> 16;
    if (float(h % 100) > 40 + 58 * koennen || float(b.t) < (1 - koennen) * .5f * float(b.ansage)) return false;
    const V2 kopf = ge[size_t(b.teil[0])].pos;
    e = Eingabe{};
    if (drSchutz(p.pos) || punkt(norm(p.pos - kopf), drache.weht) < kosinus(HALB[int(stufe)] + .08f)) return true;
    float best = 1e9f;
    V2 wo;
    for (auto& f : drache.fels)
        if (f.z == 2)
            if (const V2 q = f.o + norm(f.o - kopf) * 2.f; begehbar(q, .4f) && laenge(q - p.pos) < best) best = laenge(q - p.pos), wo = q;
    if (best > 1e8f) return false;
    hin(wo);
    e.renn = best > 4;
    return true;
}
}  // namespace sim
