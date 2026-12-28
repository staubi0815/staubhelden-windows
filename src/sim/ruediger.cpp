// 7-3 Rüdiger, der Riesenwurm: Er wandert als Hügel unter dem Sand. Hüpft jemand, kommt er heraus, macht das Maul auf und schaut zu, solange weitergehüpft wird.
// Dann wirft ein anderer eine Melone hinein. Ist er satt, plumpst er um. Der Hüpfer selbst kann nicht werfen: Sobald er etwas in der Hand hat, ist die Vorstellung vorbei
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int SOLL[STUFEN] = {2, 3, 3, 4}, HUEPF_ZAHL = 2, HUEPF_LANG = 72, SCHAUT_AB = 58, SCHAUT_MAX = 11 * TAKT, SCHAUT_RUHE[STUFEN] = {80, 110, 130, 150}, WACHST = 3 * TAKT, KAUT = 34, SAUGT = 120, GEDULD = 50 * TAKT, TRUDI = 4, TRUDI_WIRFT = 40;
constexpr float KOPF[STUFEN] = {.6f, .45f, .4f, .34f}, HAPPS = .07f, HOERT = 15, SAUGT_TEMPO[STUFEN] = {2.6f, 3.3f, 3.7f, 4.1f};
bool melone(const Ding& d) { return d.art == DA::Bruch && d.nr == int(BR::Melone); }
}  // namespace
int Welt::ruSoll() const { return SOLL[int(stufe)]; }
bool Welt::ruOffen() const { return boss.art == BA::Ruediger && boss.z == BZ::Angriff && !boss.luft && ((boss.angriff == 5 && boss.t > SCHAUT_AB) || (boss.angriff == 3 && boss.t > boss.ansage && boss.t < boss.ansage + SAUGT)); }
void Welt::ruedigerStarten() {
    ruediger = {};
    ruediger.letzt.fill(-999);
    ruediger.ruhe = 4 * TAKT;
    std::erase_if(warteschlange, [](Art) { return true; });
    for (auto& d : dinge)  // von einem früheren Versuch
        if (melone(d)) d.fertig = true, d.t = 0;
}
V2 Welt::ruMelonenOrt(int k) const {  // sie wachsen am Rand
    static constexpr float X[6] = {-.86f, .86f, -.86f, .86f, -.3f, .3f}, Z[6] = {-.7f, -.7f, .72f, .72f, .86f, .86f};
    const V2 h = feldHalb();
    return feldMitte() + V2{X[k % 6] * h.x, Z[k % 6] * h.z};
}
void Welt::ruMelonen() {
    auto& r = ruediger;
    const int soll = std::min(6, spielerzahl() + 2);
    for (int k = 0; k < soll; k++) {
        int& n = r.melone[size_t(k)];
        if (n < 0) {
            for (size_t q = 0; q < dinge.size() && n < 0; q++)
                if (melone(dinge[q]) && std::find(r.melone.begin(), r.melone.end(), int(q)) == r.melone.end()) n = int(q);
            if (n < 0) n = int(dinge.size()), dinge.push_back({}), dinge.back().art = DA::Bruch, dinge.back().nr = int(BR::Melone);
            dinge[size_t(n)].fertig = true, dinge[size_t(n)].t = WACHST - 30 - 12 * k;
        }
        auto& d = dinge[size_t(n)];
        const bool fort = d.fertig && std::none_of(sp.begin(), sp.end(), [&](auto& p) { return p.last == n; }) && std::none_of(lf.begin(), lf.end(), [&](auto& f) { return f.lebt && f.ding == n; });
        if (!fort) {
            if (d.fertig) d.t = 0;
            continue;
        }
        if (d.t < WACHST) continue;
        d = Ding{};
        d.art = DA::Bruch, d.nr = int(BR::Melone), d.fund = Fund::Nichts, d.pos = ruMelonenOrt(k);
        melde(EA::RuMelone, d.pos);
    }
}
// Fliegt etwas ins offene Maul? Wahr: geschluckt
bool Welt::ruFrisst(int ding, int wer, V2 o) {
    auto& b = boss;
    if (b.art != BA::Ruediger || b.teil[0] < 0) return false;
    auto& r = ruediger;
    const V2 kopf = ge[size_t(b.teil[0])].pos;
    if (laenge(o - kopf) > ge[size_t(b.teil[0])].dick + 1.5f) return false;
    if (!ruOffen()) {  // die Melone prallt ab. Warum, sagt ihm das Spiel
        if (wer >= 0 && melone(dinge[size_t(ding)]) && !b.luft && b.z != BZ::Befreit && b.z != BZ::Auftritt) melde(EA::WinkNein, sp[size_t(wer)].pos, float(wer), El::Kein, {float(b.z == BZ::Wanken ? WK_SATT : WK_MAULZU), 0});
        return false;
    }
    dinge[size_t(ding)].fertig = true, dinge[size_t(ding)].t = 0;
    if (!melone(dinge[size_t(ding)])) return melde(EA::RuBaeh, kopf, float(wer)), true;  // Krüge spuckt er aus
    r.geduld = 0;
    ruSchluckt(wer);
    return true;
}
void Welt::ruSchluckt(int wer) {  // wer: -1 ist Trudi
    auto& b = boss;
    auto& r = ruediger;
    const V2 kopf = ge[size_t(b.teil[0])].pos;
    r.satt++, r.kaut = KAUT;
    if (wer >= 0) gutschrift(wer, 10);
    if (r.hoerer >= 0 && r.hoerer < TRUDI && b.angriff == 5) gutschrift(r.hoerer, 10);  // der Hüpfer hat genauso viel dazu getan
    teamPunkte += 2;
    melde(EA::RuHapps, kopf, float(wer), El::Kein, {float(r.satt), float(ruSoll())});
    const bool satt = r.satt >= ruSoll();
    const auto davor = b.z;
    bossTreffer(std::max(1, int(float(b.maxLeben) * HAPPS)));
    if (b.z != davor && b.z != BZ::Wanken) return void(r.satt = 0);  // vor Schreck wieder hungrig
    if (satt) {
        r.satt = 0, r.hoerer = -1;
        for (auto& f : gf)
            if (f.von >= 0) f.lebt = false;
        melde(EA::RuSatt, kopf, float(wer)), melde(EA::BossWankt, kopf);
        b.wanken = 0, b.folge = -1, b.lohn = true;
        bossZustand(BZ::Wanken, w.br.wanken);
    }
}
void Welt::ruedigerTreffer(int i, float& f) {
    if (boss.art == BA::Ruediger && boss.teil[0] == i && boss.z != BZ::Wanken) f *= KOPF[int(stufe)];  // dicke Haut
}
// Läuft immer mit: wer hüpft, die Melonen, und ob er gerade unter dem Sand ist
void Welt::ruedigerTakt() {
    auto& b = boss;
    auto& r = ruediger;
    auto& g = ge[size_t(b.teil[0])];
    r.ruhe = std::max(0, r.ruhe - 1), r.kaut = std::max(0, r.kaut - 1);
    if (b.z == BZ::Laeuft || b.z == BZ::Angriff) r.geduld++;
    r.trudi = feldMitte() + V2{-feldHalb().x * .4f, -feldHalb().z - .9f};
    if (b.z != BZ::Befreit) ruMelonen();
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = sp[size_t(i)];
        const bool luft = p.aktiv && p.z == SZ::Luft && p.y > .3f;
        auto& war = r.luft[size_t(i)];
        if (war && !luft && p.aktiv && p.z != SZ::Blase && p.last < 0) {  // Tapp!
            auto& l = r.letzt[size_t(i)];
            r.zaehlt[size_t(i)] = takt - l < HUEPF_LANG ? r.zaehlt[size_t(i)] + 1 : 1;
            l = takt;
            melde(EA::RuTapp, p.pos, float(i), El::Kein, {float(r.zaehlt[size_t(i)]), 0});
        }
        war = luft;
    }
    if (b.z == BZ::Laeuft && b.t > 1) {
        b.luft = true, g.z = GZ::Entsteht;
        if (r.ruhe <= 0)  // Tapp? Er spitzt die Ohren und wartet, ob noch eins kommt. Sonst käme auf Hardcore nie jemand zum Hüpfen
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv && takt - r.letzt[size_t(i)] < 50 && laenge(sp[size_t(i)].pos - g.pos) < HOERT) b.t = std::min(b.t, 20);
        if (r.ruhe <= 0 && b.t > 12)
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[size_t(i)].aktiv && r.zaehlt[size_t(i)] >= HUEPF_ZAHL && takt - r.letzt[size_t(i)] < 12 && laenge(sp[size_t(i)].pos - g.pos) < HOERT) {
                    r.hoerer = i, b.folge = -1, b.zuletzt = -1;
                    b.zahl--;  // zählt nicht als Angriff
                    bossAnsage(5, w.br.klein);
                    return;
                }
        if (r.geduld > GEDULD && r.ruhe <= 0 && b.t > 12) {  // keiner hüpft: Trudi macht es vor
            r.hoerer = TRUDI, b.folge = -1, b.zuletzt = -1, b.zahl--;
            bossAnsage(5, w.br.klein);
            melde(EA::RuTrudi, r.trudi, 0);
            return;
        }
    } else if (b.z == BZ::Luecke || b.z == BZ::Wanken || b.z == BZ::Wandel || b.z == BZ::Befreit || b.z == BZ::Auftritt)
        b.luft = false, g.z = b.z == BZ::Wanken ? GZ::Betaeubt : GZ::Pause;
    if (b.z != BZ::Angriff) r.saugt = 0, r.schwanzT = 0;
    if (b.z == BZ::Wanken || b.z == BZ::Wandel) r.hoerer = -1;
}
// 0 Happs, 1 Buckelwelle, 2 Kernspucken, 3 Schnarcher, 4 Kopf und Schwanz, 5 schaut zu
bool Welt::ruedigerAngriff() {
    auto& b = boss;
    auto& r = ruediger;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe);
    auto& g = ge[size_t(nr)];
    auto unten = [&](bool ja) { b.luft = ja, g.z = ja ? GZ::Entsteht : GZ::Pause; };
    auto zu = [&](int wer) {
        const V2 d = (wer >= 0 ? sp[size_t(wer)].pos : feldMitte()) - g.pos;
        return laenge(d) > .3f ? norm(d) : V2{0, 1};
    };
    const int klein = std::max(ansagezeit(w.br.klein), 30);
    if (b.angriff == 0) {  // unter dem Sand hin, Kreis, heraus
        const int male = 1 + (st > 0) + (st > 2 || b.phase > 0), je = klein + 30;
        const int n = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (n >= male) return unten(false), b.schritt = -1, true;
        if (t == 1) {
            const int wer = n ? bossZiel() : b.ziel;
            unten(true);
            b.von = g.pos, b.nach = wer >= 0 ? sp[size_t(wer)].pos : feldMitte();
            imFeld(b.nach, .8f + g.dick);
            gefahr(GF::Kreis, b.nach, b.nach, 1.75f, 0, klein, 1, schaden, nr);
            melde(EA::RuGraebt, g.pos, float(n), El::Kein, b.nach);
        }
        const float f = std::min(1.f, float(t) / (float(klein) * .75f));
        g.pos = b.von + (b.nach - b.von) * (f * f * (3 - 2 * f));
        if (t == klein) unten(false), g.blick = zu(bossZiel()), melde(EA::RuSpringt, g.pos, float(n));
        return false;
    }
    if (b.angriff == 1) {  // quer über den Platz, in Bögen
        const int male = 1 + (st > 1) + (b.phase > 0), rast = 16;
        if (b.t == 1) r.lauf = 0, r.laufT = 0;
        if (r.lauf >= male) return unten(false), b.schritt = -1, true;
        if (++r.laufT == 1) {
            const V2 d = zu(r.lauf ? bossZiel() : b.ziel);
            unten(true), g.blick = d;
            b.von = g.pos, b.nach = rand(g.pos, d, .8f + g.dick);
            if (laenge(b.nach - b.von) < 5) b.nach = rand(g.pos, norm(feldMitte() - g.pos + V2{.1f, 0}), .8f + g.dick), g.blick = norm(b.nach - b.von);
            r.laufLang = std::max(20, int(laenge(b.nach - b.von) / (8.f + .7f * float(st)) * TAKT));
            gefahr(GF::Bahn, b.von, b.nach, 1, 1.05f, klein, r.laufLang, schaden, nr);
            melde(EA::RuGraebt, g.pos, float(r.lauf), El::Kein, b.nach);
        }
        if (r.laufT == klein) melde(EA::RuWelle, g.pos);
        if (r.laufT > klein) g.pos = b.von + (b.nach - b.von) * std::min(1.f, float(r.laufT - klein) / float(r.laufLang));
        if (r.laufT > klein + r.laufLang + rast) r.lauf++, r.laufT = 0;
        return false;
    }
    if (b.angriff == 2) {  // Kerne spucken, jeder in einen Kreis
        const int kerne = 4 + st + 2 * (b.phase > 0), je = 13;
        if (b.t == 1) unten(false), g.blick = zu(b.ziel), melde(EA::RuSpringt, g.pos, -1);
        for (int k = 0; k < kerne; k++)
            if (b.t == 14 + k * je) {
                const int wer = bossZiel();
                V2 o = wer >= 0 ? sp[size_t(wer)].pos : feldMitte();
                if (k % 3 == 2) o = o + V2{zufall.f(-2.2f, 2.2f), zufall.f(-2.2f, 2.2f)};
                imFeld(o, .7f);
                g.blick = zu(wer);
                gefahr(GF::Kreis, o, o, 1.2f, 0, std::max(klein, 40), 1, schaden, nr);
                melde(EA::RuKern, g.pos + g.blick * g.dick, float(std::max(klein, 40)), El::Kein, o);
            }
        if (b.t < 14 + kerne * je + klein + 6) return false;
        return b.schritt = -1, true;
    }
    if (b.angriff == 3) {  // Chrrr: Alles zieht es zu ihm. Danach Püüüh
        if (b.t == 1) {
            b.von = g.pos, b.nach = feldMitte() + V2{0, -feldHalb().z * .35f};
            unten(true), melde(EA::RuGraebt, g.pos, 0, El::Kein, b.nach);
        }
        if (b.t <= 40) g.pos = b.von + (b.nach - b.von) * (float(b.t) / 40);
        if (b.t == 40) unten(false), g.blick = {0, 1}, melde(EA::RuSpringt, g.pos, -1);
        const int an = std::max(b.ansage, 60), t = b.t - an;
        b.ansage = an;
        if (t == 0) melde(EA::RuSaugt, g.pos, float(SAUGT));
        r.saugt = t > 0 && t < SAUGT ? std::min({1.f, float(t) / 20, float(SAUGT - t) / 12}) : 0;
        if (r.saugt > 0)
            for (int i = 0; i < MAX_SPIELER; i++) {
                auto& p = sp[size_t(i)];
                if (!p.aktiv || p.z == SZ::Blase || p.z == SZ::Schild || p.z == SZ::Haufen) continue;
                const V2 d = g.pos - p.pos;
                const float l = laenge(d);
                if (l < g.dick + 1.35f) {  // geschluckt und gleich wieder ausgespuckt
                    if (p.schutz > 0) continue;
                    schadeSpieler(i, schaden, g.pos, -1);
                    p.schub = norm(d * -1.f + V2{.01f, .02f}) * 16.f;
                    melde(EA::RuPfui, g.pos, float(i));
                } else
                    p.pos = p.pos + d * (SAUGT_TEMPO[st] * r.saugt * DT / l), imFeld(p.pos, .5f);
            }
        if (t == SAUGT - 40) gefahr(GF::Ring, g.pos, g.pos, 9, g.dick + .8f, 46, 52 - 3 * st, schaden, nr);
        if (t == SAUGT + 6) melde(EA::RuPustet, g.pos);
        if (t < SAUGT + 62) return false;
        return b.schritt = -1, true;
    }
    if (b.angriff == 4) {  // der Kopf ist unten, der Schwanz klatscht
        const int male = 2 + (st > 0) + (st > 2), je = klein + 34, n = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (n >= male) return r.schwanzT = 0, unten(false), b.schritt = -1, true;
        unten(true);
        if (t == 1) {
            const int wer = n ? bossZiel() : b.ziel;
            const V2 o = wer >= 0 ? sp[size_t(wer)].pos : feldMitte();
            const float a = zufall.f(0, 6.283f);
            V2 s = o + V2{sinus(a), kosinus(a)} * 3.4f;
            imFeld(s, .8f);
            if (laenge(s - o) < 1.5f) s = o + norm(feldMitte() - o + V2{.1f, 0}) * 3.2f;
            r.schwanz = s, r.schwanzZu = norm(o - s), r.schwanzLang = klein;
            gefahr(GF::Bahn, s, s + r.schwanzZu * 6.f, 1, .85f, klein, 1, schaden, nr);
            melde(EA::RuSchwanz, s, float(klein), El::Kein, r.schwanzZu);
            b.von = g.pos, b.nach = s;
        }
        r.schwanzT = t;
        g.pos = b.von + (b.nach - b.von) * std::min(1.f, float(t) / float(klein));
        if (t == klein) melde(EA::RuPatsch, r.schwanz + r.schwanzZu * 3.f);
        return false;
    }
    if (b.angriff == 5) {  // Wer hüpft denn da?
        const int h = r.hoerer;
        auto geht = [&](int i) { return i >= 0 && i < TRUDI && sp[size_t(i)].aktiv && sp[size_t(i)].z != SZ::Blase && sp[size_t(i)].last < 0; };
        if (b.t == 1) {
            const V2 o = h == TRUDI ? r.trudi : sp[size_t(std::max(0, h))].pos, d = laenge(feldMitte() - o) > 1 ? norm(feldMitte() - o) : V2{0, -1};
            unten(true);
            b.von = g.pos, b.nach = o + d * 3.8f, r.trudiT = 0;
            imFeld(b.nach, .8f + g.dick);
            gefahr(GF::Kreis, b.nach, b.nach, 1.6f, 0, SCHAUT_AB - 6, 1, schaden, nr);
            melde(EA::RuGraebt, g.pos, 9, El::Kein, b.nach);
        }
        if (b.t < SCHAUT_AB) {
            const float f = std::min(1.f, float(b.t) / 44);
            g.pos = b.von + (b.nach - b.von) * (f * f * (3 - 2 * f));
            if (b.t == SCHAUT_AB - 6) unten(false), melde(EA::RuSchaut, g.pos, float(h));
            return false;
        }
        if (h != TRUDI && r.geduld > GEDULD && b.t > SCHAUT_AB + 90 && !r.trudiT) r.trudiT = 1, melde(EA::RuTrudi, r.trudi, 1, El::Kein, g.pos);  // keiner wirft: Dann eben sie
        if (r.trudiT && ++r.trudiT > TRUDI_WIRFT) return r.trudiT = 0, r.geduld = GEDULD - 18 * TAKT, ruSchluckt(-1), false;
        if (h == TRUDI) {
            g.blick = norm(g.blick + norm(r.trudi - g.pos) * .15f);
            if (b.t < SCHAUT_MAX) return false;
            r.ruhe = SCHAUT_RUHE[st], r.hoerer = -1, r.geduld = GEDULD - 18 * TAKT;
            return b.schritt = -1, true;
        }
        if (!geht(r.hoerer) || takt - r.letzt[size_t(r.hoerer)] > HUEPF_LANG) {  // vielleicht hüpft schon der Nächste
            const int alt = r.hoerer;
            r.hoerer = -1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (i != alt && geht(i) && takt - r.letzt[size_t(i)] < HUEPF_LANG && r.zaehlt[size_t(i)] >= HUEPF_ZAHL) r.hoerer = i;
            if (r.hoerer < 0 && b.t > SCHAUT_AB + 50) {
                r.ruhe = SCHAUT_RUHE[st];
                melde(EA::RuGelangweilt, g.pos, float(alt));
                return b.schritt = -1, true;
            }
            if (r.hoerer < 0) r.hoerer = alt;
        }
        g.blick = norm(g.blick + zu(r.hoerer) * .15f);
        if (b.t < SCHAUT_MAX) return false;
        r.ruhe = SCHAUT_RUHE[st], r.hoerer = -1;
        melde(EA::RuGelangweilt, g.pos, -1);
        return b.schritt = -1, true;
    }
    return true;
}
// Rollen: Hüpft ein Mensch, holt der Computerfreund die Melone. Trägt ein Mensch eine, hüpft er. Tut der Mensch keins von beiden, hüpft er auch
int Welt::ruRolle(int i) const {  // 0 kämpft, 1 hüpft, 2 trägt
    const auto& r = ruediger;
    bool huepft = false, traegt = false;
    int nr = 0;
    for (int s = 0; s < MAX_SPIELER; s++) {
        const auto& p = sp[size_t(s)];
        if (!p.aktiv || p.z == SZ::Blase) continue;
        if (!p.computer)
            traegt |= p.last >= 0, huepft |= p.last < 0 && takt - r.letzt[size_t(s)] < 150 && r.zaehlt[size_t(s)] >= HUEPF_ZAHL;
        else
            nr += s < i;
    }
    if (huepft) return nr == 0 || nr == 2 ? 2 : 0;
    if (traegt) return nr == 0 ? 1 : 0;
    return nr == 0 ? 1 : nr == 1 || nr == 3 ? 2 : 0;
}
bool Welt::ruedigerComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& b = boss;
    const auto& r = ruediger;
    if (b.art != BA::Ruediger || !bossKampf() || p.z == SZ::Blase || wellenPause > 0 || b.z == BZ::Wandel || b.z == BZ::Auftritt) return false;
    const V2 kopf = ge[size_t(b.teil[0])].pos, d = kopf - p.pos;
    const uint32_t h = uint32_t(takt / 50) * 73856093u ^ uint32_t(i + 1) * 83492791u;
    const float wurf = float((h >> 7) % 1000) / 1000;
    if (b.z == BZ::Wanken) {
        if (p.last >= 0) return e = Eingabe{}, e.angriff = takt % 10 < 3, true;  // Hände frei zum Hauen
        return false;
    }
    const int rolle = ruRolle(i);
    const bool schaut = b.z == BZ::Angriff && b.angriff == 5;
    if (rolle == 1 && p.last < 0 && (schaut || (b.z == BZ::Laeuft && r.ruhe <= 0))) {
        if (wurf > .45f + .55f * k) return false;
        e = Eingabe{};
        if (laenge(d) < 2.6f && !b.luft) e.weg = norm(d) * -1.f;
        else if (laenge(d) > 11) e.weg = norm(d);
        e.hoch = takt % 6 < 3 && p.z == SZ::Frei;
        return true;
    }
    if (rolle != 2 && p.last < 0) return false;
    if (p.last < 0) {
        if (!schaut && wurf > .3f + .6f * k) return false;
        int wo = -1;
        for (size_t n = 0; n < dinge.size(); n++)
            if (melone(dinge[n]) && !dinge[n].fertig && (wo < 0 || laenge(dinge[n].pos - p.pos) < laenge(dinge[size_t(wo)].pos - p.pos))) wo = int(n);
        if (wo < 0) return false;
        const V2 z = dinge[size_t(wo)].pos - p.pos;
        e = Eingabe{};
        if (laenge(z) > 1.1f) e.weg = norm(z);
        else e.weg = norm(z) * .25f, e.hilf = takt % 8 < 4;
        return true;
    }
    e = Eingabe{};  // hat eine
    if (ruOffen() && r.hoerer != i) {
        if (laenge(d) > 5.f) return e.weg = norm(d), true;
        return ringComputer(i, .5f + .5f * k, kopf, e);  // das Maul ist groß und hält still
    }
    if (laenge(d) > 6.5f) e.weg = norm(d);
    else if (laenge(d) < 4.5f) e.weg = norm(norm(d) * -1.f + norm(feldMitte() - p.pos) * .4f);
    return true;
}
}  // namespace sim
