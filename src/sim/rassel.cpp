// 7-5 „Die Rasselkönigin". Bauplan in docs/LEVEL-7-5.md
// Schlangenkorb: Flötet einer (Y halten), tanzt die Schlange, und der andere kommt vorbei. Drüben liegt die zweite Flöte, so tauschen die Rollen von selbst.
// Königin Rasselina: Ihr Schwanz ist eine Babyrassel voller Staub. Sticht sie nach dem einen, bleibt die Rassel im Boden stecken, und ein anderer schüttelt sie aus.
// Ist sie ausgeschüttelt, liegt sie K.O. (ziel.cpp). Ab Runde 2 kugeln dabei ihre Kinder über den Platz, in Runde 3 stampft sie im Takt (springen)
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float KORB_NAH = 9, KORB_QUER = 5, KIND_R = .8f;
constexpr int KORB_MERKT = 11, KORB_GEDULD = 60 * TAKT, KORB_DRUEBEN = 30 * TAKT, KORB_MUEDE = 14 * TAKT, STECKT[STUFEN] = {260, 200, 165, 140}, RUETTELT[STUFEN] = {55, 70, 82, 94}, RK_GEDULD = 35 * TAKT, KIND_LANG = 8 * TAKT;
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
}  // namespace

// ---------- Schlangenkorb ----------
void Welt::korbTakt(int k) {
    auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    const V2 d = norm(q.griff[1] - q.griff[0]), quer{-d.z, d.x};
    z.schnapp = std::max(0, z.schnapp - 1);
    z.wer = {-1, -1};
    bool nah = false;
    for (int g = 0; g < 2; g++)
        for (int i = 0; i < MAX_SPIELER && z.wer[size_t(g)] < 0; i++)
            if (const auto& p = sp[size_t(i)]; da(p) && p.stemmt > 0 && laenge(p.pos - q.griff[g]) < 1.6f) z.wer[size_t(g)] = i;
    const bool spielt = z.wer[0] >= 0 || z.wer[1] >= 0 || z.wurm;
    if (spielt && z.t % 24 == 0)
        for (int g = 0; g < 2; g++)
            if (z.wer[size_t(g)] >= 0 || (z.wurm && !g)) melde(EA::KorbFloete, q.griff[g], float(z.wer[size_t(g)]), El::Kein, {float(z.t / 24 % 8), float(g)});
    z.auf = std::clamp(z.auf + (spielt ? .06f : -.035f), 0.f, 1.f);
    const bool tanzt = z.auf > .5f;
    int alle = 0, drueben = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        const size_t n = size_t(i);
        if (!da(p)) continue;
        const float l = punkt(p.pos - q.ort, d), s = punkt(p.pos - q.ort, quer), vor = z.eben[n];
        z.eben[n] = l;
        alle++;
        if (std::fabs(l) > KORB_NAH - 1 && std::fabs(s) < 14) z.seite[n] = l > 0 ? 1 : -1;  // so weit weg kommt nur, wer vorbei ist oder nachgeholt wurde
        if (std::fabs(s) > KORB_QUER || std::fabs(l) > KORB_NAH + 3) {
            drueben += z.seite[n] > 0;
            continue;
        }
        nah = true;
        if (hopser.fliegt[n]) {
            drueben += z.seite[n] > 0;
            continue;
        }
        bool zurueck = false;
        if (std::fabs(l) < KORB_R) {
            z.rein[n] = tanzt ? 0 : z.rein[n] + 1;
            zurueck = z.rein[n] > KORB_MERKT;
        } else {
            z.rein[n] = 0;
            if (const int hier = l > 0 ? 1 : -1; hier != z.seite[n]) {
                if (tanzt || std::fabs(l - vor) > 7) {  // vorbei. Wer nachgeholt wurde, darf bleiben
                    z.seite[n] = hier, z.geduld = 0;
                    if (hier > 0) {
                        gutschrift(i, 3);
                        for (int f : z.wer)
                            if (f >= 0 && f != i) gutschrift(f, 5);
                        melde(EA::KorbVorbei, p.pos, float(i));
                    }
                } else
                    zurueck = true;
            }
        }
        if (zurueck) {  // Boing! Das tut nicht weh
            z.rein[n] = 0, z.schnapp = 34, z.wen = i;
            melde(EA::KorbBoing, q.ort, float(i));
            hopsen(i, q.ort + d * (float(z.seite[n]) * (KORB_R + 1.7f)) + quer * std::clamp(s, -1.6f, 1.6f), 34);
            p.blick = d * float(z.seite[n]);
        }
        drueben += z.seite[n] > 0;
    }
    if (nah) z.geduld++;
    if (!z.wurm && z.geduld > (drueben ? KORB_DRUEBEN : KORB_GEDULD)) z.wurm = true, z.geduld = 0, melde(EA::ZweiWurm, q.griff[0]);  // ein Glühwürmchen flötet
    const bool muede = z.wurm && drueben && z.geduld > KORB_MUEDE;  // irgendwann schläft sie davon ein. Wer nur zuschaut, hält so niemanden auf
    if (!alle || (drueben < alle && !muede)) return;
    z.offen = true, z.t = 0;
    teamPunkte += 2;
    melde(EA::ZweiOffen, q.ort, float(k), El::Kein, {3, 0});
}
// Der Mensch bestimmt: Läuft er los, flötet der Computerfreund. Flötet er, läuft der Computerfreund
bool Welt::korbComputer(int i, int k, Eingabe& e) const {
    const auto& z = zwei[size_t(k)];
    const auto& q = plan.zwei[size_t(k)];
    const auto& p = sp[size_t(i)];
    const V2 d = norm(q.griff[1] - q.griff[0]), quer{-d.z, d.x};
    e = Eingabe{};
    auto lauf = [&](V2 hin, float reicht) {
        const V2 l = hin - p.pos;
        if (laenge(l) > reicht) e.weg = norm(l) * std::min(1.f, .35f + laenge(l));
        return laenge(l) <= reicht;
    };
    const bool hier = z.seite[size_t(i)] < 0;
    const V2 warte = q.griff[hier ? 0 : 1] + d * (hier ? -1.9f : 1.9f) + quer * (float(i) * .9f - 1.3f);
    int vorn = 0, hinten = 0, mensch = -1;  // andere auf meiner Seite, andere drüben. mensch: steht hier und könnte flöten
    bool erster = true;                     // der erste Computer auf dieser Seite
    for (int s = 0; s < MAX_SPIELER; s++) {
        const auto& o = sp[size_t(s)];
        if (s == i || !da(o)) continue;
        const bool gleich = (z.seite[size_t(s)] < 0) == hier;
        (gleich ? vorn : hinten)++;
        if (gleich && o.computer && s < i) erster = false;
        if (gleich && !o.computer && laenge(o.pos - q.griff[hier ? 0 : 1]) < 1.7f) mensch = s;
    }
    auto floete = [&] {
        if (lauf(q.griff[hier ? 0 : 1], .8f)) e.hilf = true;
        return true;
    };
    const int hierFloetet = z.wer[hier ? 0 : 1], dortFloetet = z.wer[hier ? 1 : 0];
    if (!hier) {  // drüben: für die anderen flöten
        if (!hinten || (hierFloetet >= 0 && hierFloetet != i) || !erster || (mensch >= 0 && z.geduld < 5 * TAKT)) return lauf(warte, .6f), true;
        return floete();
    }
    const bool andere = dortFloetet >= 0 || z.wurm || (hierFloetet >= 0 && hierFloetet != i);
    if (andere) return z.auf > .7f || std::fabs(punkt(p.pos - q.ort, d)) < KORB_R ? lauf(q.griff[1] + d * 1.2f, .5f) : lauf(q.ort - d * (KORB_R + .7f) + quer * .4f, .4f), true;
    if (!vorn) {  // allein auf dieser Seite: Drüben muss jemand flöten
        return lauf(q.ort - d * (KORB_R + 1.f), .5f), true;
    }
    if (mensch >= 0 && takt - sp[size_t(mensch)].regt < 150 && !sp[size_t(mensch)].laeuft) return lauf(q.ort - d * (KORB_R + .8f) + quer * .6f, .5f), true;  // steht an der Flöte
    return erster ? floete() : (lauf(q.ort - d * (KORB_R + .8f) + quer * (float(i) * .7f - 1.f), .5f), true);
}

// ---------- Königin Rasselina ----------
void Welt::rkStarten() {
    rassel = {};
    std::erase_if(warteschlange, [](Art) { return true; });
}
// Stich, ein kurzer anderer Angriff, Stich … In Runde 2 und 3 rollt sie auch, und dabei bleibt die Rassel ebenso stecken
int Welt::rkZieht() {
    if (!boss.zahl || boss.zuletzt) return 0;
    return boss.phase ? 1 + int(zufall.n() % 2) : 2;
}
void Welt::rkFest() {
    rassel.steckt = rassel.lang = STECKT[int(stufe)], rassel.ruettel = 0, rassel.fest = 0, rassel.schon = zielFertig();
    melde(EA::RkSteckt, rassel.ort, float(rassel.opfer));
}
// Reihum: Wen sie zuletzt angeschaut hat, der darf beim nächsten Mal schütteln
int Welt::rkOpfer() {
    auto& r = rassel;
    for (int k = 1; k <= MAX_SPIELER; k++)
        if (const int i = (r.war + k + MAX_SPIELER) % MAX_SPIELER; da(sp[size_t(i)]) && sp[size_t(i)].rettet < 0) return r.war = i;
    return bossZiel();
}
bool Welt::rkDarf(int i) const {
    if (i != rassel.opfer) return true;
    for (int s = 0; s < MAX_SPIELER; s++)
        if (s != i && da(sp[size_t(s)])) return false;
    return true;
}
bool Welt::rkHeld(int i, const Eingabe& e, bool neuY) {  // Y halten: an der Rassel rütteln
    auto& r = rassel;
    auto& p = sp[size_t(i)];
    if (!rkSteckt() || p.z != SZ::Frei || !(e.sprung || e.hilf || neuY) || p.last >= 0 || p.y > .3f || blaseBei(i) >= 0 || laenge(p.pos - r.ort) > RK_GREIFT) return false;
    if (!rkDarf(i)) {  // sie schaut genau hin
        if (neuY) r.merkt[size_t(i)] = true, melde(EA::RkMerkt, r.ort, float(i));
        return false;
    }
    if (!(e.sprung || e.hilf)) return false;
    if (!r.hielt[size_t(i)]) melde(EA::RkPackt, r.ort, float(i));
    r.packt[size_t(i)] = true;
    p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1;
    V2 ab = p.pos - r.ort;
    ab = laenge(ab) > .1f ? norm(ab) : V2{0, 1};
    p.pos = p.pos + (r.ort + ab * .85f - p.pos) * .2f + V2{ab.z, -ab.x} * (sinus(float(takt) * .45f) * .035f);  // wackelt mit
    p.blick = ab * -1.f, p.stemmt = 2;
    return true;
}
void Welt::rkGeschuettelt() {
    auto& b = boss;
    auto& r = rassel;
    r.geschafft++, r.geduld = 0, r.steckt = 0, r.ruettel = 0, r.hilft = false;
    int wer = -1;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (r.packt[size_t(i)]) gutschrift(i, 10), wer = i;
    if (r.opfer >= 0) gutschrift(r.opfer, 10);  // wer sie ablenkt, hat genauso viel dazu getan
    teamPunkte += 2;
    melde(EA::RkStaub, r.ort, float(wer), El::Kein, {float(r.geschafft), 0});
    for (auto& k : r.kind)
        if (k.z == RK_HUEPFT || k.z == RK_KUGEL) k.z = RK_HEIM, k.t = 0;
    r.opfer = -1;
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    panzerAb(ZS::Rassel, r.ort, wer);
    if (b.z == BZ::Angriff) b.t = 1 << 20;  // noch nicht genug: Sie zieht die Rassel heraus
}
void Welt::rkTakt() {  // läuft immer mit
    auto& b = boss;
    auto& r = rassel;
    if (b.z == BZ::Laeuft) b.dauer = std::min(b.dauer, 12);  // nie lange ohne Gelegenheit
    if (b.z == BZ::Laeuft || b.z == BZ::Angriff) r.geduld++;
    rkKinder();
    if (b.z != BZ::Angriff || b.angriff) r.steckt = 0, r.ruettel = 0;
    if (r.steckt > 0) {
        const int st = int(stufe), n = int(std::count(r.packt.begin(), r.packt.end(), true));
        if (r.schon != zielFertig()) return void(r.steckt = 0), void(b.t = 1 << 20);  // jemand aus der Welt hat geholfen
        r.fest++;
        if (n) b.panzer.seit = 0;
        if (b.phase && r.fest == 20) rkKinderLos();  // „Mama, wir auch!"
        if (const int je = std::max(ansagezeit(w.br.gross), 60) + 74 - 6 * st; b.phase > 1 && r.fest % je == 80) {  // in der letzten Runde stampft sie dabei im Takt: springen
            gefahr(GF::Ring, ge[size_t(b.teil[0])].pos, ge[size_t(b.teil[0])].pos, 10.5f, ge[size_t(b.teil[0])].dick + .8f, ansagezeit(w.br.gross), 62 - 3 * st, bossWerte().schaden, b.teil[0]);
            melde(EA::RkTakt, ge[size_t(b.teil[0])].pos, float(r.fest / je));
        }
        if (r.geduld > RK_GEDULD && stufe <= Stufe::Mittel && !r.hilft && r.lang - r.steckt > 40) r.hilft = true, melde(EA::RkHilft, r.ort);
        if (r.opfer >= 0 && !da(sp[size_t(r.opfer)])) r.opfer = -1;  // steckt in der Blase: Jetzt sieht sie keinen
        if (n || r.hilft) {
            const float vor = r.ruettel;
            r.ruettel += ((n > 1 ? 1.6f : n ? 1.f : 0.f) + (r.hilft ? .8f : 0.f)) / float(RUETTELT[st]);
            if (int(vor * 4) != int(r.ruettel * 4)) melde(EA::RkRuettelt, r.ort, float(n), El::Kein, {std::min(1.f, r.ruettel), 0});
            if (st && r.opfer >= 0 && r.fest % (64 - 8 * st) == 0) {  // dabei stäubt es auf den, der vorn steht
                const V2 o = sp[size_t(r.opfer)].pos;
                if (laenge(o - r.ort) > 2.4f) gefahr(GF::Kreis, o, o, 1.15f, 0, std::max(ansagezeit(w.br.klein), 34), 1, bossWerte().schaden, b.teil[0]);
            }
        } else
            r.ruettel = std::max(0.f, r.ruettel - .002f), r.steckt--;
        if (r.ruettel >= 1) rkGeschuettelt();
    }
    r.hielt = r.packt, r.packt = {}, r.merkt = {};
}
// Skorpionkinder: Purzeln als Kugeln über den Platz und prallen von den Wänden ab. Wer sie kitzelt (A), schickt sie kichernd nach Hause
void Welt::rkKinder() {
    const V2 mama = ge[size_t(boss.teil[0])].pos;
    for (auto& k : rassel.kind) {
        k.t++;
        if (k.z == RK_HUCKE) {
            k.pos = mama, k.y = 0;
            continue;
        }
        if (k.z == RK_HUEPFT || k.z == RK_HEIM) {
            const int lang = k.z == RK_HEIM ? 40 : 30;
            if (k.t == 1) k.von = k.pos;
            const float u = std::min(1.f, float(k.t) / float(lang));
            const V2 nach = k.z == RK_HEIM ? mama : k.nach;
            k.pos = k.von + (nach - k.von) * u, k.y = 1.6f * (k.z == RK_HEIM ? u : 1 - u) + 3.4f * u * (1 - u);
            if (k.t < lang) continue;
            k.z = k.z == RK_HEIM ? RK_HUCKE : RK_KUGEL, k.t = 0, k.y = 0;
            continue;
        }
        if (k.z == RK_KICHERT) {
            if (k.t > 45) k.z = RK_HEIM, k.t = 0;
            continue;
        }
        const V2 vor = k.pos + k.v * DT, m = feldMitte(), h = feldHalb() - V2{.6f, .6f};
        if (std::fabs(vor.x - m.x) > h.x) k.v.x = std::copysign(k.v.x, m.x - vor.x), melde(EA::RkPrallt, k.pos, 1);
        if (std::fabs(vor.z - m.z) > h.z) k.v.z = std::copysign(k.v.z, m.z - vor.z), melde(EA::RkPrallt, k.pos, 1);
        k.pos = k.pos + k.v * DT, k.y = std::fabs(sinus(float(k.t) * .13f)) * .3f;
        if (k.t > KIND_LANG || boss.z == BZ::Befreit || boss.z == BZ::Wandel) {
            k.z = RK_HEIM, k.t = 0;
            continue;
        }
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!da(p)) continue;
            const V2 d = p.pos - k.pos;
            const float l = laenge(d);
            if (p.z == SZ::Angriff && l < KIND_R + .95f && punkt(p.blick, d) < 0) {
                k.z = RK_KICHERT, k.t = 0, k.y = 0, gutschrift(i, 2);
                melde(EA::RkKichert, k.pos, float(i));
                break;
            }
            if (l > KIND_R || p.y > .8f || p.schutz > 0) continue;
            schadeSpieler(i, 1, k.pos, -1);
            k.v = norm(d * -1.f + V2{.01f, .02f}) * laenge(k.v);
            melde(EA::RkKindAutsch, k.pos, float(i));
            break;
        }
    }
}
void Welt::rkKinderLos() {  // die Kinder kugeln los, während sie feststeckt
    auto& r = rassel;
    const auto& g = ge[size_t(boss.teil[0])];
    const int st = int(stufe), zahl = std::min(RK_KINDER, 1 + st + spielerzahl() / 2);
    for (int k = 0; k < zahl; k++)
        if (auto& q = r.kind[size_t(k)]; q.z == RK_HUCKE) {
            const float a = 6.283f * float(k) / float(zahl) + zufall.f(-.3f, .3f);
            q.v = V2{sinus(a), kosinus(a)} * (3.9f + .5f * float(st));
            q.pos = g.pos, q.nach = g.pos + norm(q.v) * (g.dick + 2.2f), imFeld(q.nach, .7f), q.z = RK_HUEPFT, q.t = 0;
            melde(EA::RkKind, g.pos, float(k), El::Kein, q.nach);
        }
}
// 0 Stich, 1 Rolle, 2 Scheren
bool Welt::rkAngriff() {
    auto& b = boss;
    auto& r = rassel;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe), klein = std::max(ansagezeit(w.br.klein), 32);
    auto& g = ge[size_t(nr)];
    auto zu = [&](int wer) {
        const V2 d = (wer >= 0 ? sp[size_t(wer)].pos : feldMitte()) - g.pos;
        return laenge(d) > .3f ? norm(d) : V2{0, 1};
    };
    auto weit = [&](V2 p) { return laenge(p - g.pos); };
    if (b.angriff == 0) {  // ein paar Stiche nach demselben Helden, der letzte bleibt stecken
        const int male = 1 + (st > 0) + (st > 2), je = klein + 24, n = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (b.t == 1) r.opfer = b.ziel = rkOpfer(), r.steckt = 0, r.ruettel = 0, r.hilft = false;
        if (r.steckt > 0) {  // schaut den an, nach dem sie gestochen hat
            if (r.opfer >= 0) g.blick = norm(g.blick + zu(r.opfer) * .05f);
            return false;
        }
        if (n >= male) return r.opfer = -1, melde(EA::RkLos, r.ort), b.schritt = -1, true;  // wieder frei
        if (t == 1) {
            if (r.opfer < 0 || !da(sp[size_t(r.opfer)])) r.opfer = b.ziel = rkOpfer();
            r.ort = r.opfer >= 0 ? sp[size_t(r.opfer)].pos : feldMitte();
            imFeld(r.ort, .7f);
            gefahr(GF::Kreis, r.ort, r.ort, 1.35f, 0, klein, 1, schaden, nr);
        }
        const V2 hin = r.ort - g.pos;  // sie rückt nach, bis der Schwanz hinreicht
        const float soll = g.dick + 3.1f, l = laenge(hin);
        if (l > .2f && t < klein) g.blick = norm(g.blick + norm(hin) * .25f);
        if (t < klein - 6 && std::fabs(l - soll) > .4f && l > .2f) g.pos = g.pos + norm(hin) * ((l > soll ? 6.5f : -4.f) * DT), imFeld(g.pos, .5f + g.dick);
        if (t == klein) {
            melde(EA::RkSticht, r.ort, float(n));
            if (n == male - 1) rkFest();
        }
        return false;
    }
    if (b.angriff == 1) {  // von Wand zu Wand. Die nächste Bahn sieht man schon, während sie noch rollt
        if (b.t == 1) {
            const float tempo = 8.5f + .8f * float(st);
            V2 o = g.pos, d = zu(b.ziel);
            r.ecken = 1 + (st > 2), r.ecke = 0, r.rollT = 0, r.bahn[0] = o;
            for (int k = 0; k < r.ecken; k++) {
                V2 bis = rand(o, d, .7f + g.dick);
                if (laenge(bis - o) < 4) d = norm(feldMitte() - o + V2{.3f, .1f}), bis = rand(o, d, .7f + g.dick);
                r.bahn[size_t(k + 1)] = bis, r.bahnLang[size_t(k)] = std::max(24, int(laenge(bis - o) / tempo * TAKT));
                const V2 m = feldMitte(), h = feldHalb();  // prallt ab wie eine Billardkugel
                const bool seite = h.x - std::fabs(bis.x - m.x) < h.z - std::fabs(bis.z - m.z);
                d = seite ? V2{-d.x, d.z} : V2{d.x, -d.z};
                o = bis;
            }
            gefahr(GF::Bahn, r.bahn[0], r.bahn[1], 1, g.dick + .15f, b.ansage, r.bahnLang[0], schaden, nr);
            g.blick = zu(b.ziel);
        }
        if (b.t < b.ansage) return false;
        if (b.t == b.ansage) b.luft = true, g.z = GZ::Entsteht, melde(EA::RkRollt, g.pos);
        if (r.ecke >= r.ecken) {
            if (++r.rollT < 14) return false;
            r.ort = g.pos + norm(feldMitte() - g.pos) * (g.dick + 3.1f), r.opfer = b.ziel = rkOpfer();  // rollt sich auf, und der Schwanz saust in den Boden
            imFeld(r.ort, .7f);
            b.angriff = 0, b.t = 1 << 20, r.hilft = false;
            melde(EA::RkSticht, r.ort, 0), rkFest();
            return false;
        }
        const int lang = r.bahnLang[size_t(r.ecke)], rast = 9;
        if (r.rollT == 0 && r.ecke + 1 < r.ecken) gefahr(GF::Bahn, r.bahn[size_t(r.ecke + 1)], r.bahn[size_t(r.ecke + 2)], 1, g.dick + .15f, lang + rast, r.bahnLang[size_t(r.ecke + 1)], schaden, nr);
        const V2 von = r.bahn[size_t(r.ecke)], bis = r.bahn[size_t(r.ecke + 1)];
        r.rollT++;
        g.pos = von + (bis - von) * std::min(1.f, float(r.rollT) / float(lang)), g.blick = norm(bis - von);
        if (r.rollT == lang) melde(EA::RkPrallt, g.pos);
        if (r.rollT >= lang + (r.ecke + 1 < r.ecken ? rast : 0)) {
            r.ecke++, r.rollT = 0;
            if (r.ecke >= r.ecken) b.luft = false, g.z = GZ::Pause;
        }
        return false;
    }
    if (b.angriff == 2) {  // links, rechts, beide
        const int male = 1 + (st > 0), je = klein + 14, n = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (n >= male) return b.schritt = -1, true;
        const bool beide = n == male - 1 && st > 0;
        if (t == 1) {
            if (b.ziel < 0 || !da(sp[size_t(b.ziel)])) bossZiel();
            g.blick = zu(b.ziel), r.schnitt = beide ? 0 : n % 2 ? 1 : -1;
            const V2 hin = beide ? g.blick : dreht(g.blick, .5f * float(r.schnitt));
            if (b.ziel >= 0 && weit(sp[size_t(b.ziel)].pos) > g.dick + 2.6f) {
                const V2 vor = g.pos + g.blick * std::min(2.4f, weit(sp[size_t(b.ziel)].pos) - g.dick - 2.f);
                b.von = g.pos, b.nach = vor, imFeld(b.nach, .5f + g.dick);
            } else
                b.von = b.nach = g.pos;
            gefahr(GF::Faecher, b.nach, hin, (beide ? 3.7f : 3.3f) + g.dick, beide ? .1f : .5f, klein, 1, schaden, nr);
        }
        g.pos = b.von + (b.nach - b.von) * std::min(1.f, float(t) / (float(klein) * .6f));
        if (t == klein) melde(EA::RkSchere, g.pos + g.blick * (g.dick + 1.6f), float(r.schnitt));
        return false;
    }
    return true;
}
bool Welt::rkComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& r = rassel;
    if (boss.art != BA::Rasselina || !bossKampf() || !da(p) || p.z == SZ::Luft || wellenPause > 0) return false;
    const int wurf = int((uint32_t(takt / 70) * 73856093u ^ uint32_t(i + 1) * 83492791u) >> 9) % 100;
    for (auto& q : r.kind)  // kitzeln
        if (q.z == RK_KUGEL && laenge(q.pos - p.pos) < 2.3f && wurf < int(30 + 60 * k)) return e = Eingabe{}, e.weg = norm(q.pos - p.pos) * .4f, e.angriff = takt % 10 < 4, true;
    if (!rkSteckt() || !rkDarf(i) || (r.ruettel <= 0 && zielLaesst(i)) || p.last >= 0 || einerInBlase()) return false;
    if (wurf >= int(45 + 55 * k)) return false;
    int davor = 0;  // zwei genügen
    for (int s = 0; s < MAX_SPIELER; s++)
        if (s != i && s != r.opfer && da(sp[size_t(s)]) && laenge(sp[size_t(s)].pos - r.ort) < laenge(p.pos - r.ort)) davor++;
    if (davor > 1) return false;
    const V2 d = r.ort - p.pos;
    e = Eingabe{};
    if (laenge(d) < 1.6f) return e.hilf = true, true;
    e.weg = norm(d), e.renn = laenge(d) > 4, e.eilig = true;  // die Rassel steckt nicht lange
    const V2 mama = ge[size_t(boss.teil[0])].pos;  // um sie herum
    if (const V2 m = mama - p.pos; laenge(m) < ge[size_t(boss.teil[0])].dick + 1.6f && punkt(norm(m), norm(d)) > .5f) {
        const V2 quer{m.z, -m.x};
        e.weg = norm(punkt(quer, d) >= 0 ? quer : quer * -1.f);
    }
    return true;
}
}  // namespace sim
