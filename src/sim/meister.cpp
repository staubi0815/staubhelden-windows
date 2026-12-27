// Die Arena: 31 Wellen auf sieben Karten, besondere Regeln und die Meister mit ihren Waffen. Plan: docs/ARENA.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
const char* const BOSS_NAMEN[BOSSE] = {"schuettelbaum", "schleimkoenig", "anklopfer",  "baumriese",    "wichtelturm",
                                       "brummelyeti",   "knochenritter", "kanonengolems", "einsiedler", "drache", "staubkoenig", "kettenkarl",    "hammerhans", "bumerangbert", "goldritter", "klunkerkoenig", "ruediger", "rasselina", "knarz", "grossmaul", "berta", "granit"};
static V2 quer(V2 r) { return {r.z, -r.x}; }

// ---------- Arena ----------
int Welt::echteKarten(int bis) const {
    int n = 0;
    for (int k = 0; k < bis && k < int(plan.kampf.size()); k++) n += plan.kampf[size_t(k)].spiel == SA::Keins;
    return n;
}
int Welt::arenaWellen() const {
    int n = 0;
    for (auto& k : plan.kampf) n += int(k.arena.size());  // die Spaß-Level haben keine
    return n;
}
int Welt::arenaWelle() const {
    int n = arenaWellen() * zyklus + (arenaDa() ? welle + 1 : 0);
    for (int k = 0; k < (kampf >= 0 ? kampf : kampfZahl) && k < int(plan.kampf.size()); k++) n += int(plan.kampf[size_t(k)].arena.size());
    return n;
}
void Welt::arenaAb(int platz) {
    if (platz <= 0) return;
    const int alle = int(plan.kampf.size()), echt = echteKarten(alle), auf = std::min(echteKarten(platz), echt - 1);  // nach dem großen Endboss gibt es keinen Aufstieg mehr
    zyklus = platz / alle, platz %= alle;
    kampfZahl = passiert = platz;
    const auto& f = plan.kampf[size_t(platz)].f;
    wegNr = 0;
    while (wegNr < int(plan.weg.size()) - 1 && !f.drin(plan.weg[size_t(wegNr)])) wegNr++;
    const V2 o{f.a.x + 5, f.mitte().z};
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        p.pos = o + V2{(i / 2) * 1.6f, (i % 2) * 1.8f - .9f};
        imFeld(p.pos, .5f);
        if (p.aktiv) p.maxLeben += w.auf.herz * auf, p.leben = p.maxLeben;
    }
    teamStufe += auf, offen = 0, pfadWelle = arenaWelle();
    for (int i = 0; i < MAX_SPIELER; i++)  // main setzt danach, was sich jeder beim letzten Mal ausgesucht hat
        if (sp[size_t(i)].aktiv) pfadVerteilen(i, pfadWelle - zyklus);
}
void Welt::arenaWeiter() {
    const Welt alt = *this;
    std::array<int, MAX_SPIELER> h{};
    for (int i = 0; i < MAX_SPIELER; i++) h[size_t(i)] = alt.sp[size_t(i)].aktiv ? int(alt.sp[size_t(i)].held) : -1;
    starteLevel(alt.w, alt.plan, alt.stufe, h, alt.zufall.s | 1);
    zyklus = alt.zyklus + 1, leben = alt.leben, takt = alt.takt, besiegt = alt.besiegt, teamStufe = alt.teamStufe, taschen = alt.taschen, versuche = alt.versuche, pfadWelle = alt.pfadWelle;
    edel = alt.edel, beute = alt.diaKasse(), diaZahl = alt.diaZahl, diaNr = alt.diaNr, diaBesiegt = alt.diaBesiegt, diaBlau = alt.diaBlau, diaGruen = alt.diaGruen, diaKruege = alt.diaKruege;
    for (auto& d : alt.dia) diaZahl[size_t(d.art)] += d.lebt;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const V2 da = sp[size_t(i)].pos;
        sp[size_t(i)] = alt.sp[size_t(i)];
        auto& p = sp[size_t(i)];
        p.pos = da, p.z = SZ::Frei, p.leben = p.maxLeben, p.schub = p.gleit = {}, p.y = p.vy = 0, p.anvisiert = -1, p.schutz = 60, p.regt = takt;
    }
}
// Stehen alle im Portal, geht es sofort los. Steht einer lange allein darin, kommen die anderen nach
void Welt::portalTakt() {
    const V2 o = *portal();
    int drin = 0;
    for (auto& p : sp) drin += p.aktiv && laenge(p.pos - o) < 1.9f;
    portalZeit = drin ? portalZeit + 1 : std::max(0, portalZeit - 4);
    if (!drin || portalZeit < (drin == spielerzahl() ? 40 : PORTAL_WARTET)) return;
    portalZeit = 0, passiert = kampfZahl;
    const auto& f = plan.kampf[size_t(kampfZahl)].f;
    melde(EA::Portal, o, float(kampfZahl), El::Kein, {f.a.x + 6, f.mitte().z});
    for (auto& q : pf) q.lebt = false;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        p.pos = V2{f.a.x + 5 + float(i / 2) * 1.6f, f.mitte().z + float(i % 2) * 1.8f - .9f};
        p.schub = p.gleit = {}, p.schiebt = 0, p.schutz = std::max(p.schutz, 90), p.blick = {1, 0};
    }
    while (wegNr < int(plan.weg.size()) - 1 && !f.drin(plan.weg[size_t(wegNr)])) wegNr++;
}
void Welt::arenaTakt() {
    if (wellenPause > 0 || gewonnen || verloren) return;
    auto& b = boss;
    if (b.art != BA::Keiner && !warteschlange.empty() && b.z != BZ::Auftritt && b.z != BZ::Wandel && b.z != BZ::Befreit && takt % 50 == 0 &&
        gegnerzahl() < 3 + 2 * spielerzahl()) {
        const float a = zufall.f(0, 6.283f);
        const V2 h = feldHalb();
        erzeuge(warteschlange.back(), feldMitte() + V2{kosinus(a) * h.x * .9f, sinus(a) * h.z * .85f});
        warteschlange.pop_back();
    }
    if (b.art != BA::Keiner && schub > 0 && warteschlange.empty() && b.z == BZ::Laeuft && takt % 60 == 0 && gegnerzahl() <= 2) nachschubStarten();
    if (regel() == Rg::Sterne && takt % (hart() ? 24 : stufe == Stufe::Leicht ? 60 : 38) == 0) {
        // Sternschnuppen treffen alle, auch die Bande. Ab und zu bleibt etwas liegen
        const V2 m = feldMitte(), h = feldHalb();
        V2 q = m + V2{zufall.f(-h.x, h.x), zufall.f(-h.z, h.z)};
        const int i = int(zufall.n() % MAX_SPIELER);
        if (sp[i].aktiv && sp[i].z != SZ::Blase) q = sp[i].pos + V2{zufall.f(-2.f, 2.f), zufall.f(-2.f, 2.f)};
        imFeld(q, .6f);
        if (auto* f = gefahr(GF::Kreis, q, q + V2{5, -3}, 1.3f, 0, ansagezeit(w.br.gross), 1, 1, -1)) f->apfel = f->stern = true;
    }
}

// ---------- Die Meister ----------
void Welt::meisterStarten() {
    auto& m = meister;
    const auto& g = ge[boss.teil[0]];
    m = Meister{};
    m.waffe = boss.art == BA::Hammerhans ? 1 : boss.art == BA::BumerangBert ? 2 : boss.art >= BA::Goldritter ? 3 : 0;
    m.kugel = g.pos + V2{-1.2f - g.dick, .3f};
}
// Läuft in jedem Takt: Gefolge, Kette, fliegende Bumerangs
void Welt::meisterTakt() {
    auto& b = boss;
    auto& m = meister;
    auto& g = ge[b.teil[0]];
    if (b.art == BA::Klunkerkoenig) {
        const auto vorher = b.z;
        klTakt();
        if (b.z != vorher) return;  // eine Torte mitten ins Gesicht
    }
    if (b.art == BA::Hammerhans) {
        const auto vorher = b.z;
        hhHelm();
        if (b.z != vorher) return;  // Helm ab
    }
    if (b.z == BZ::Laeuft || b.z == BZ::Luecke || b.z == BZ::Wandel || b.z == BZ::Befreit) m.los = false;
    if (b.z != BZ::Angriff)
        for (auto& f : m.flug) f.lebt = false;
    if (b.z == BZ::Wanken) m.hoch *= .85f;  // ihm ist schwindlig, die Kugel plumpst hin
    if (!m.los) {  // liegt neben ihm und wird nachgezogen
        const V2 da = g.pos - quer(g.blick) * (1.1f + g.dick) - g.blick * .3f;
        m.kugel = m.kugel + (da - m.kugel) * .16f, m.hoch *= .85f;
    }
    for (int k = 0; k < BUMERANGS; k++) {
        auto& f = m.flug[k];
        if (!f.lebt) continue;
        f.t++;
        if (f.t < 0) {
            f.pos = g.pos;
            continue;
        }
        if (f.eigen) {  // zurück an den Absender
            const V2 d = g.pos - f.pos;
            f.pos = f.pos + norm(d) * std::min(laenge(d), 15.f * DT);
            if (laenge(d) > .8f + g.dick) continue;
            for (auto& x : m.flug) x.lebt = false;
            for (auto& x : gf)
                if (x.von >= 0) x.lebt = false;
            if (f.wer >= 0) gutschrift(f.wer, 8);
            m.los = false;
            b.wanken = 0, b.folge = -1, b.lohn = true;
            melde(EA::BumerangBonk, g.pos, float(f.wer));
            melde(EA::BossWankt, g.pos);
            bossZustand(BZ::Wanken, w.br.wanken);
            b.lohn = true;
            return;
        }
        const float l1 = laenge(f.aus - f.ab), l2 = laenge(f.quer - f.aus), l3 = laenge(f.ab - f.quer);
        float s = f.t * BUMERANG_TEMPO * DT;
        if (s >= l1 + l2 + l3) {
            f.lebt = false;
            melde(EA::BumerangFang, g.pos);
            continue;
        }
        const bool heim = s > l1 + l2;
        f.pos = s < l1 ? f.ab + norm(f.aus - f.ab) * s : heim ? f.quer + norm(f.ab - f.quer) * (s - l1 - l2)
                                                              : f.aus + norm(f.quer - f.aus) * (s - l1);
        if (s < l1) continue;  // auf dem Hinweg ist er noch zu schnell
        for (int i = 0; i < MAX_SPIELER; i++) {
            const auto& p = sp[i];
            if (!p.aktiv || (p.z != SZ::Angriff && p.z != SZ::Stampf) || p.t > (stufe == Stufe::Leicht ? 26 : 16) ||
                laenge(p.pos - f.pos) > (p.held == Held::Ritter ? 2.3f : 2.6f) || punkt(norm(f.pos - p.pos), p.blick) < -.2f)
                continue;
            f.eigen = true, f.wer = i;
            for (auto& x : gf)  // seine Bahnen sind frei
                if (x.lebt && x.von == b.teil[0] && x.form == GF::Bahn && int(x.loch) == k + 1) x.lebt = false;
            melde(EA::BumerangZurueck, f.pos, float(i));
            break;
        }
    }
}
bool Welt::meisterAngriff() {
    auto& m = meister;
    switch (boss.art) {
        case BA::Kettenkarl:
            return kettenkarl(boss.angriff);
        case BA::Hammerhans:
            return hammerhans(boss.angriff);
        case BA::BumerangBert:
            return bumerangBert(boss.angriff);
        default:
            break;
    }
    // Der Goldritter kann alles: 0 Schwertsturm, 1 Kettenwurf, 2 Riesenschlag, 3 Erdriss, 4 Bumerang, 5 Kette fegt. Der Klunkerkönig dazu 6 und 7
    const int waffe[8] = {3, 0, 1, 1, 2, 0, 1, 3};
    if (boss.t == 1 && m.waffe != waffe[boss.angriff]) {
        m.waffe = waffe[boss.angriff];
        melde(EA::MeisterWaffe, ge[boss.teil[0]].pos, float(m.waffe));
    }
    switch (boss.angriff) {
        case 1:
            return kettenkarl(1);
        case 2:
            return hammerhans(0);
        case 3:
            return hammerhans(2);
        case 4:
            return bumerangBert(0);
        case 5:
            return kettenkarl(2);
        case 6:
        case 7:
            return klunker(boss.angriff);
        default:
            return schwertsturm();
    }
}
// Außer Puste: Dann ist er offen. Solange er noch gepanzert ist, verschnauft er nur kurz
void Welt::meisterMatt(int dauer) {
    boss.lohn = false;
    bossZustand(panzerDa() ? BZ::Luecke : BZ::Wanken, zielFest() ? 24 : dauer);
}
// Hammerhans, Welle 20: Sein Helm ist hart. Von der Seite rollen Knallfässer herein, und nach einem Treffer fliegt der Helm davon (knallfass.cpp)
void Welt::hhHelm() {
    auto& m = meister;
    const V2 o = ge[size_t(boss.teil[0])].pos;
    if (aufgabe() != ZS::Helm) {
        m.uhr = 0;
        if (fassZahl(false)) fassWeg();
        return;
    }
    if (++m.uhr > 0 && fassZahl(false) < (spielerzahl() > 2 ? 3 : 2)) {
        m.uhr = -80;
        if (V2 q; fassPlatz(o, q)) fassRein({feldMitte().x + (q.x > feldMitte().x ? 1.f : -1.f) * (feldHalb().x - .5f), q.z}, q, false);
    }
    const auto t = fassTakt(o, 1.3f + ge[size_t(boss.teil[0])].dick);
    if (!t.da) return;
    melde(EA::FassTrifft, o, float(t.wer));
    panzerAb(ZS::Helm, o, t.wer);
}
// 0 Kreisen, 1 Wurf, danach steckt die Kugel fest, 2 Fegen: über die Kette springen
bool Welt::kettenkarl(int a) {
    auto& b = boss;
    auto& m = meister;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe);
    auto& g = ge[nr];
    if (a == 0) {
        const float weit = 2.5f + g.dick;
        const int lang = 130 + 25 * st;
        if (b.t == 1) {
            m.los = true, m.getroffen = 0, m.weit = 1.1f + g.dick;
            const V2 d = m.kugel - g.pos;
            m.dreh = arctan2(d.x, d.z);
            if (auto* f = gefahr(GF::Kreis, g.pos, g.pos, weit + .8f, 0, b.ansage, lang, 0, nr)) f->zeigt = true;
        }
        const int nun = b.t - b.ansage;
        const float voll = std::min(1.f, float(b.t) / b.ansage);
        m.dreh += (.06f + .11f * voll) * (g.frost > 0 ? .6f : 1.f);
        m.weit += (weit * (.55f + .45f * voll) - m.weit) * .08f, m.hoch = .5f * voll;
        if (nun > 0) {
            if (nun % 60 == 0) bossZiel();
            if (b.ziel >= 0) {
                const V2 d = sp[b.ziel].pos - g.pos;
                g.blick = norm(g.blick + norm(d) * .1f);
                if (laenge(d) > 1.2f + g.dick) g.pos = g.pos + norm(d) * ((1.5f + .3f * st) * DT);
                imFeld(g.pos, .5f + g.dick);
            }
            for (auto& f : gf)
                if (f.lebt && f.zeigt && f.von == nr) f.pos = f.nach = g.pos;
        }
        m.kugel = g.pos + V2{sinus(m.dreh), kosinus(m.dreh)} * m.weit;
        if (nun % 34 == 0) m.getroffen = 0, melde(EA::KetteSaust, m.kugel, voll);
        if (nun > 0)
            for (int i = 0; i < MAX_SPIELER; i++) {
                const auto& p = sp[i];
                if (!p.aktiv || p.z == SZ::Blase || (m.getroffen >> i & 1) || p.y > .75f || laenge(p.pos - m.kugel) > .95f)
                    continue;
                m.getroffen |= 1 << i;
                schadeSpieler(i, schaden, m.kugel, -1);
            }
        if (nun < lang) return false;
        meisterMatt(w.br.luecke[st] * 3 / 4);  // jetzt ist ihm selbst schwindlig
        return true;
    }
    if (a == 1) {
        const bool nochmal = b.phase && stufe != Stufe::Leicht;  // zieht sie gleich zurück und wirft noch einmal
        const int je = b.schritt ? std::max(ansagezeit(w.br.klein), 34) + 10 : b.ansage, flug = 13;
        if (b.t == 1) {
            if (b.schritt) bossZiel();
            g.blick = b.ziel >= 0 ? norm(sp[b.ziel].pos - g.pos) : V2{0, 1};
            b.von = g.pos + g.blick * (.4f + g.dick), b.nach = rand(g.pos, g.blick, .7f);
            if (laenge(b.nach - b.von) > 9.5f) b.nach = b.von + g.blick * 9.5f;
            m.los = true;
            gefahr(GF::Bahn, b.von, b.nach, 1, .8f, je, flug, schaden + 1, nr);
        }
        if (b.t <= je) {  // schwingt sie über dem Kopf
            m.dreh += .1f + .12f * b.t / je;
            const V2 oben = g.pos + V2{sinus(m.dreh), kosinus(m.dreh)} * .9f;
            m.kugel = m.kugel + (oben - m.kugel) * .25f, m.hoch += (2.6f + g.dick - m.hoch) * .12f;
            if (b.t == je) melde(EA::KetteSaust, g.pos, 2);
            return false;
        }
        const float f = std::min(1.f, float(b.t - je) / flug);
        m.kugel = b.von + (b.nach - b.von) * f, m.hoch = (2.6f + g.dick) * (1 - f);
        if (f < 1) return false;
        if (b.t == je + flug) melde(EA::BossPrallt, b.nach, 1.1f);
        if (nochmal && !b.schritt) {
            if (b.t < je + flug + 16) return false;
            b.schritt = 1, b.t = 0;
            return false;
        }
        meisterMatt(w.br.luecke[st] * 5 / 4);  // sie steckt fest
        m.los = true;
        return true;
    }
    // Fegen: einmal ganz herum, in der zweiten Hälfte auch wieder zurück
    const float lang = 7.5f;
    const int runde = std::max(66, 104 - 12 * st);
    if (b.t == 1) {
        if (b.ziel >= 0) g.blick = norm(sp[b.ziel].pos - g.pos);
        const float ab = arctan2(g.blick.x, g.blick.z) + 3.1416f, rum = b.schritt ? -6.283f : 6.283f;
        if (b.schritt) b.ansage = std::max(ansagezeit(w.br.klein), 34);
        gefahr(GF::Zeiger, g.pos, {ab, ab + rum}, lang, .45f, b.ansage, runde, schaden, nr);
        m.los = true, m.dreh = ab, m.weit = b.schritt ? lang : 1.2f + g.dick;
    }
    const float f = std::clamp(float(b.t - b.ansage) / runde, 0.f, 1.f), ab = m.dreh;
    const float w0 = ab + (b.schritt ? -6.283f : 6.283f) * f;
    m.weit += (lang - .4f - m.weit) * .07f, m.hoch *= .8f;
    m.kugel = g.pos + V2{sinus(w0), kosinus(w0)} * m.weit;
    imFeld(m.kugel, .4f);
    if (b.t > b.ansage) {
        g.blick = {sinus(w0), kosinus(w0)};
        if (b.t % 26 == 0) melde(EA::KetteSaust, m.kugel, 1);
    }
    if (b.t < b.ansage + runde + 6) return false;
    if (b.phase && !b.schritt && stufe != Stufe::Leicht) {
        b.schritt = 1, b.t = 0;
        return false;
    }
    meisterMatt(w.br.luecke[st]);
    m.los = true;
    return true;
}
// 0 Riesenschlag: Welle über den Boden, 1 Klopf, klopf, klopf, 2 Erdriss
bool Welt::hammerhans(int a) {
    auto& b = boss;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe);
    auto& g = ge[nr];
    if (a == 0) {
        if (b.t == 1) {
            const V2 ziel = b.ziel >= 0 ? sp[b.ziel].pos : feldMitte(), d = ziel - g.pos;
            g.blick = norm(d);
            g.von = g.pos, g.nach = g.pos + g.blick * std::clamp(laenge(d) - 1.6f - g.dick, 0.f, 6.f);
            imFeld(g.nach, .5f + g.dick);
            b.nach = g.nach + g.blick * (1.6f + g.dick);
            imFeld(b.nach, .4f);
            gefahr(GF::Kreis, b.nach, b.nach, 1.9f, 0, b.ansage, 1, schaden + 1, nr);
            const int wellen = b.phase && st > 0 ? 2 : 1;
            for (int k = 0; k < wellen; k++) gefahr(GF::Ring, b.nach, b.nach, 7.5f, 1.4f, b.ansage + 1 + k * 34, 46, schaden, nr);
        }
        const int flug = std::min(26, b.ansage - 4);
        if (b.t > b.ansage - flug) g.pos = g.von + (g.nach - g.von) * std::min(1.f, float(b.t - b.ansage + flug) / flug);
        if (b.t == b.ansage) melde(EA::BossWirkt, b.nach, 3.6f);
        if (b.t < b.ansage + 12) return false;
        meisterMatt(w.br.luecke[st] * 6 / 5);  // der Hammer steckt im Boden
        return true;
    }
    if (a == 1) {
        const int je = b.schritt ? std::max(ansagezeit(w.br.klein), 30) : b.ansage;
        if (b.t == 1) {
            if (b.schritt) bossZiel();
            const V2 d = (b.ziel >= 0 ? sp[b.ziel].pos : feldMitte()) - g.pos;
            g.blick = norm(d);
            g.von = g.pos, g.nach = g.pos + g.blick * std::clamp(laenge(d) - 1.4f - g.dick, 0.f, 2.6f);
            imFeld(g.nach, .5f + g.dick);
            b.nach = g.nach + g.blick * (1.4f + g.dick);
            gefahr(GF::Kreis, b.nach, b.nach, 1.4f, 0, je, 1, schaden, nr);
        }
        g.pos = g.von + (g.nach - g.von) * std::min(1.f, b.t / std::max(1.f, je * .7f));
        if (b.t < je + 8) return false;
        if (++b.schritt < 3 + (b.phase && st > 1)) {
            b.t = 0;
            return false;
        }
        b.schritt = -1;
        return true;
    }
    // Erdriss: Spalten laufen sternförmig weg, dann noch einmal dazwischen
    const int spalten = 6, je = b.schritt ? std::max(ansagezeit(w.br.klein), 38) : b.ansage;
    if (b.t == 1) {
        if (!b.schritt) b.von = {zufall.f(0, 6.283f), 0};
        for (int k = 0; k < spalten; k++) {
            const float w0 = b.von.x + (k + .5f * (b.schritt % 2)) * 6.2832f / spalten;
            const V2 r{sinus(w0), kosinus(w0)};
            const V2 bis = rand(g.pos, r, .2f);
            const float l = std::min(11.f, laenge(bis - g.pos));
            if (l > 2) gefahr(GF::Bahn, g.pos + r * (.5f + g.dick), g.pos + r * l, 1, .72f, je, 1, schaden, nr);
        }
    }
    if (b.t == je) melde(EA::ErdRiss, g.pos, b.von.x + .5f * (b.schritt % 2) * 6.2832f / spalten);
    if (b.t < je + 14) return false;
    if (++b.schritt < 2 + (st > 1)) {
        b.t = 0;
        return false;
    }
    meisterMatt(w.br.luecke[st]);
    return true;
}
// Drei Bahnen: hin, hinüber, heim. seite: auf welcher Seite er zurückkommt
void Welt::bumerangWirft(int k, int wen, float seite, int ansage) {
    auto& f = meister.flug[k];
    const int nr = boss.teil[0];
    const auto& g = ge[nr];
    const V2 r = wen >= 0 ? norm(sp[wen].pos - g.pos) : V2{0, 1};
    f = Meister::Flug{};
    f.lebt = true, f.t = -ansage, f.ab = f.pos = g.pos;
    const float weit = std::clamp(wen >= 0 ? laenge(sp[wen].pos - g.pos) + 2.5f : 8.f, 7.f, 11.f);
    auto innen = [&](V2 q) {
        imFeld(q, .8f);
        return q;
    };
    f.aus = innen(g.pos + r * weit);
    f.quer = innen(g.pos + r * (weit * .62f) + quer(r) * (seite * 5.2f));
    if (laenge(f.quer - f.aus) < 2.5f) f.quer = innen(g.pos + r * (weit * .62f) - quer(r) * (seite * 5.2f));
    const V2 e[4] = {f.ab, f.aus, f.quer, f.ab};
    float vorher = 0;
    for (int s = 0; s < 3; s++) {
        const float l = laenge(e[s + 1] - e[s]);
        if (auto* b = gefahr(GF::Bahn, e[s], e[s + 1], 1, .62f, ansage + int(vorher / (BUMERANG_TEMPO * DT)),
                             std::max(2, int(l / (BUMERANG_TEMPO * DT))), bossWerte().schaden, nr))
            b->loch = float(k + 1);  // gehört zu diesem Bumerang
        vorher += l;
    }
}
// 0 Bumerang: Wer ihn auf dem Rückweg trifft, schickt ihn Bert an den Hut. 1 Flitzen
bool Welt::bumerangBert(int a) {
    if (a == 1) return schwertsturm();
    auto& b = boss;
    auto& g = ge[b.teil[0]];
    if (b.t == 1) {
        const float seite = zufall.n() % 2 ? 1.f : -1.f;
        g.blick = b.ziel >= 0 ? norm(sp[b.ziel].pos - g.pos) : V2{0, 1};
        bumerangWirft(0, b.ziel, seite, b.ansage);
        if (b.phase) {
            const int alt = b.ziel, neu = bossZiel();
            bumerangWirft(1, neu, alt == neu ? -seite : seite, b.ansage + 40);
        }
    }
    if (b.t == b.ansage || (b.phase && b.t == b.ansage + 40)) melde(EA::BumerangWirft, g.pos);
    if (meister.fliegen()) return false;
    b.schritt = -1;
    return true;
}
// Drei Sprints hintereinander, danach ist er außer Puste
bool Welt::schwertsturm() {
    auto& b = boss;
    const int nr = b.teil[0], st = int(stufe);
    auto& g = ge[nr];
    if (b.t == 1) {
        const int z = b.schritt ? bossZiel() : b.ziel;
        const V2 r = z >= 0 ? norm(sp[z].pos - g.pos) : V2{0, 1};
        b.von = g.pos, b.nach = rand(g.pos, r, .5f + g.dick);
        if (laenge(b.nach - b.von) < 2) b.nach = rand(g.pos, norm(feldMitte() - g.pos), .5f + g.dick);
        const float weit = std::min(laenge(b.nach - b.von), z >= 0 ? laenge(sp[z].pos - g.pos) + 2.5f : 6.f);
        g.blick = norm(b.nach - b.von), b.nach = b.von + g.blick * weit;
        b.dauer = std::max(10, int(weit / (11.f * DT)));
        if (b.schritt) b.ansage = std::max(ansagezeit(w.br.klein), 32);
        gefahr(GF::Bahn, b.von, b.nach, 1, .6f + g.dick, b.ansage, b.dauer, bossWerte().schaden, nr);
    }
    if (b.t <= b.ansage) return false;
    if (b.t == b.ansage + 1) melde(EA::MeisterStuermt, g.pos);
    const float f = std::min(1.f, float(b.t - b.ansage) / b.dauer);
    g.pos = b.von + (b.nach - b.von) * f;
    if (f < 1) return false;
    if (++b.schritt < (stufe >= Stufe::Schwer ? 4 : 3)) {
        b.t = 0;
        return false;
    }
    meisterMatt(w.br.luecke[st]);
    return true;
}
// Über die fegende Kette springen, den heimkehrenden Bumerang treffen
bool Welt::meisterComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    if (!istMeister(boss.art) || !bossKampf() || p.z == SZ::Blase || p.z == SZ::Schild || wellenPause > 0) return false;
    const auto& g = ge[boss.teil[0]];
    auto merkt = [&](uint32_t nr) { return float(((nr * 2654435761u + uint32_t(i) * 40503u) >> 16) % 100) < 30 + 65 * koennen; };
    for (auto& f : gf) {
        if (!f.lebt || f.form != GF::Zeiger || f.t < f.ansage - 10 || !merkt(f.nr) || (f.getroffen >> i & 1)) continue;
        const V2 d = p.pos - f.pos;
        const float l = laenge(d), a = std::remainder(arctan2(d.x, d.z) - f.winkel(f.t + 9), 6.2832f);
        if (l > f.r + .6f || std::fabs(a) * l > 1.1f) continue;
        e = Eingabe{}, e.hoch = true;
        return true;
    }
    for (int k = 0; k < BUMERANGS; k++) {
        const auto& f = meister.flug[k];
        if (!f.lebt || f.eigen || f.t < 0 || !merkt(gefahrNr / 3 + uint32_t(k))) continue;
        const float weg = f.t * BUMERANG_TEMPO * DT, l1 = laenge(f.aus - f.ab), l2 = laenge(f.quer - f.aus);
        if (weg < l1) continue;
        const float d = laenge(f.pos - p.pos);
        if (d < 2.2f) {
            e = Eingabe{};
            e.ziel = norm(f.pos - p.pos), e.weg = e.ziel * .2f;
            e.angriff = takt % 8 < 4;
            return true;
        }
        // neben seinem Heimweg auf ihn warten, höchstens einer
        const V2 heim = norm(f.ab - f.quer);
        V2 dort = f.quer + heim * (laenge(f.ab - f.quer) * .6f) + quer(heim) * 1.5f;
        imFeld(dort, .5f);
        for (int s = 0; s < MAX_SPIELER; s++)
            if (s != i && sp[s].aktiv && sp[s].z != SZ::Blase && laenge(sp[s].pos - dort) < laenge(p.pos - dort)) return false;
        if (weg > l1 + l2 * .5f && laenge(p.pos - dort) < 5 && laenge(p.pos - dort) > .5f) {
            e.weg = norm(dort - p.pos);
            return true;
        }
    }
    (void)g;
    return false;
}
}  // namespace sim
