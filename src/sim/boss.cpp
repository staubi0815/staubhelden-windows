// Bosse und Gefahren am Boden. Aufbau und Zahlen: docs/BOSSE.md
#include "sim.h"
#include <algorithm>
#include <cmath>
#include <utility>
namespace sim {
// ---------- Gefahren ----------
// Rechteck von a nach b, wie es gezeichnet wird. laengs: Meter ab a
static bool imStreifen(V2 a, V2 b, V2 p, float breit, float rand, float& laengs) {
    V2 e = norm(b - a), d = p - a;
    laengs = punkt(d, e);
    return laengs > -rand && laengs < laenge(b - a) + rand && std::fabs(d.x * e.z - d.z * e.x) < breit + rand;
}
bool Gefahr::drin(V2 p, float rand) const {
    float laengs;
    switch (form) {
        case GF::Kreis:
        case GF::Ring:
            return laenge(p - pos) < r + rand;
        case GF::Bahn:
            return imStreifen(pos, nach, p, breit, rand, laengs);
        case GF::Faecher: {
            V2 d = p - pos;
            float l = laenge(d);
            return l < r + rand && (l < .8f || punkt(d * (1 / l), nach) > breit - rand / std::max(1.f, l));
        }
        case GF::Zeiger: {
            float a = winkel(t);
            V2 e{sinus(a), kosinus(a)}, d = p - pos;
            float l = punkt(d, e);
            return l > 0 && l < r && std::fabs(d.x * e.z - d.z * e.x) < breit + rand &&
                   std::fabs(l - loch) > LOCH - rand;
        }
    }
    return false;
}
float Gefahr::winkel(int wann) const {
    float f = std::clamp(float(wann - ansage) / dauer, 0.f, 1.f);
    if (wechselt) f = f < .5f ? f * 1.3f : f < .65f ? .65f - (f - .5f) * 2 : .35f + (f - .65f) * 1.858f;
    return nach.x + (nach.z - nach.x) * std::min(f, 1.f);
}
bool Gefahr::trifft(V2 p) const {
    if (!lebt || !wirkt()) return false;
    if (form == GF::Ring && luecke > 0 && punkt(norm(p - pos), nach) > kosinus(luecke)) return false;
    if (form == GF::Ring) return drin(p) && std::fabs(laenge(p - pos) - ring()) < .55f;
    float laengs;
    if (form == GF::Bahn && dauer > 1)  // der Läufer ist gerade hier
        return imStreifen(pos, nach, p, breit, 0, laengs) &&
               std::fabs(laengs - laenge(nach - pos) * std::min(1.f, float(t - ansage) / dauer)) < (lang > 0 ? lang : breit + .25f);
    return drin(p);
}
int Welt::ansagezeit(int grund) const {
    return std::max(1, int(grund * w.stufe[int(stufe)].ansage * (arenaDa() ? w.stufe[int(stufe)].arenaAnsage : 1.f) * (helfer ? 1.35f : 1.f)));
}
Gefahr* Welt::gefahr(GF form, V2 pos, V2 nach, float r, float breit, int ansage, int dauer, int schaden, int von) {
    for (auto& f : gf)
        if (!f.lebt) {
            f = Gefahr{};
            f.lebt = true, f.form = form, f.pos = pos, f.nach = nach, f.r = r, f.breit = breit;
            f.ansage = ansage, f.dauer = dauer, f.schaden = schaden, f.von = von, f.nr = ++gefahrNr;
            return &f;
        }
    return nullptr;
}
void Welt::gefahrenTakt() {
    for (auto& f : gf) {
        if (!f.lebt) continue;
        f.t++;
        const Art wer = f.von >= 0 ? ge[f.von].art : Art::Teil;
        if ((f.nass && wer == Art::Schleim) || wer == Art::Flatterling ||
            wer == Art::Murmel || wer == Art::Kaefer || (wer >= Art::Lunte && wer <= Art::Papierdrache)) {  // getroffen: fällt aus
            auto& g = ge[f.von];
            if (g.lebt && g.z == GZ::Ansage && g.eis > 0) g.z = GZ::Pause, g.t = 0, g.dauer = 30;
            if (wer == Art::Spinne && (g.eis > 0 || (f.haelt && f.getroffen))) f.lebt = false;  // eingefroren fesselt sie niemanden, sonst genau einen
            if (!f.lebt || !g.lebt || (wer == Art::Schnecke ? g.zahl != 1 && g.zahl != 2 : wer == Art::Spinne ? g.zahl != 1 && g.zahl != 4 : wer == Art::Kugelblitz ? g.zahl != 1 : wer == Art::Hagelritter ? g.zahl != 2 : wer == Art::Papierdrache ? g.zahl != 1 && g.zahl != 2 : g.z != GZ::Ansage)) {  // die Schnecke fällt, ohne auszuholen
                f.lebt = false;
                continue;
            }
        }
        if (f.von >= 0 && ge[f.von].art == Art::Wurzel && (!ge[f.von].lebt || ge[f.von].z != GZ::Ansage)) {
            f.lebt = false;
            continue;
        }
        if (f.zeigt && f.t >= f.ansage + f.dauer) f.lebt = false;
        if (f.freund || f.zeigt || !f.wirkt()) continue;
        if (f.t == f.ansage && f.form == GF::Kreis && !f.haelt) melde(f.nass ? EA::Platsch : EA::Einschlag, f.pos, f.r);
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase || (f.getroffen >> i & 1) || !f.trifft(p.pos)) continue;
            if (f.form == GF::Faecher && drSchutz(p.pos)) continue;  // hinter einem Felsen weht das Niesen vorbei
            if (p.y > .45f && (f.form == GF::Ring || f.form == GF::Zeiger || f.nass || f.haelt || f.sessel)) continue;  // darüber gesprungen
            f.getroffen |= 1 << i;
            if (f.haelt) {
                if (p.schutz > 0 || p.z == SZ::Rolle) continue;
                if (p.z == SZ::Schild) {
                    p.geblockt++;
                    melde(EA::Block, p.pos + p.blick * .7f);
                    continue;
                }
                p.fest = 180, p.ladung = 0, p.rennt = false;
                melde(EA::Fest, p.pos, float(i));
                if (wer == Art::Spinne) f.dauer = 0, f.getroffen = 255;
                continue;
            }
            // Was von oben kommt, hält ein erhobener Schild immer. Sonst zählt die Seite, von der es kommt.
            V2 von = f.apfel ? p.pos + p.blick : f.von >= 0 ? ge[f.von].pos : f.pos;
            if (laenge(von - p.pos) < .1f) von = p.pos + p.blick;
            const int vorher = p.leben;
            schadeSpieler(i, f.schaden, von, f.von);
            if (!plan.stapf.empty() && f.von < 0 && f.form == GF::Kreis && p.leben < vorher && p.z != SZ::Blase) melde(EA::StapfPlatt, p.pos, float(i));  // unter dem Riesenfuß: platt wie ein Pfannkuchen
        }
        if (f.apfel && f.t == f.ansage) {
            for (int g = 0; g < MAX_GEGNER; g++)  // Äpfel machen keinen Unterschied
                if (ge[g].lebt && int(ge[g].art) < ARTEN && laenge(ge[g].pos - f.pos) < f.r + .2f) {
                    schadeGegner(g, 3, ge[g].pos - f.pos, 4, -1, Ha::Neben);
                    betaeube(g, 70);
                }
            if (f.gold) {
                if (ballLegen(BS::Gold, f.pos) >= 0) melde(EA::GoldDa, f.pos);
            } else if (f.nr % 3 == 0)
                lege(f.pos);
        }
        if (f.t >= f.ansage + f.dauer) f.lebt = false;
    }
    for (auto& h : ha) {
        if (!h.lebt) continue;
        if (++h.t > (h.saft ? 60 : 15) * TAKT) h.lebt = false;
        for (int i = 0; i < MAX_SPIELER && h.lebt && h.t > 20; i++) {
            auto& p = sp[i];
            if (!p.aktiv || p.z == SZ::Blase || laenge(p.pos - h.pos) > (h.fund == Fund::Nichts ? 1.f : 1.4f)) continue;
            if (h.saft) {
                float r = w.k.saft_radius + .7f * (spielerzahl() - 1);
                bool noetig = false;
                for (auto& q : sp) noetig |= q.aktiv && q.z != SZ::Blase && q.leben < q.maxLeben && laenge(q.pos - h.pos) < r;
                if (!noetig) continue;
                melde(EA::Saft, h.pos, r);
                for (int k = 0; k < MAX_SPIELER; k++)
                    if (sp[k].aktiv && laenge(sp[k].pos - h.pos) < r) heile(k, int(w.k.saft_heilt), -1);
            } else if (h.fund == Fund::Stern) {
                if (p.energie >= 100) continue;
                p.energie = std::min(100, p.energie + int(w.k.bruch_kraft));
                melde(EA::Sternchen, p.pos, float(i));
            } else if (h.fund == Fund::Item) {  // wer keinen Platz hat, lässt es liegen
                if (!itemGeben(i, h.item)) continue;
            } else {
                if (p.leben >= p.maxLeben) continue;
                melde(EA::Imbiss, h.pos, float(i));
                heile(i, 2, -1);
            }
            h.lebt = false;
        }
    }
}
void Welt::lege(V2 pos, bool saft, Fund fund, It item) {
    Happen* n = nullptr;
    for (auto& h : ha)
        if (!h.lebt || (saft && !h.saft && !n)) {
            n = &h;
            if (!h.lebt) break;
        }
    if (!n) return;
    *n = Happen{true, saft, pos, 0, fund, item};
    imFeld(n->pos, .5f), bachRand(n->pos, .6f);
}

// ---------- Verstaubte Apfelbäume: werfen, bis jemand den Staub herausklopft ----------
void Welt::baeumeTakt() {
    if (gewonnen || (kampf >= 0 && (wellenPause > 0 || boss.z == BZ::Befreit))) return;
    const int takte[STUFEN] = {260, 200, 160, 130};
    for (auto& d : dinge) {
        if (d.art != DA::Baum || d.fertig) continue;
        d.nr++;
        if (bossKampf() && boss.phase == 0) continue;  // erst zeigt der Boss allein, was er kann
        if (kampf >= 0 && !plan.kampf[kampf].f.drin(d.pos, -1)) continue;
        int wen = -1;
        float nah = kampf >= 0 ? 13.f : 8.5f;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].z != SZ::Blase && laenge(sp[i].pos - d.pos) < nah)
                nah = laenge(sp[i].pos - d.pos), wen = i;
        if (wen < 0) {
            d.t = std::min(d.t, takte[int(stufe)] - 60);
            continue;
        }
        if (++d.t < takte[int(stufe)]) continue;
        d.t = int(zufall.n() % 50);
        d.nr = 0;
        V2 z = sp[wen].pos + V2{zufall.f(-.8f, .8f), zufall.f(-.8f, .8f)};
        imFeld(z, .6f);
        if (auto* f = gefahr(GF::Kreis, z, d.pos, 1.15f, 0, ansagezeit(w.br.gross), 1, 1, -1)) f->apfel = true;
    }
}

// ---------- Bosse: gemeinsamer Teil ----------
int Welt::teil(V2 pos, float dick) {
    int g = erzeuge(Art::Teil, pos);
    for (int i = 0; i < MAX_GEGNER && g < 0; i++)  // kein Platz mehr in der Liste: der Boss geht vor
        if (ge[i].lebt && ge[i].art != Art::Teil && !steht(ge[i].art)) ge[i].lebt = false, g = erzeuge(Art::Teil, pos);
    if (g >= 0) ge[g].dick = dick, ge[g].blick = {0, 1};
    return g;
}
V2 Welt::rand(V2 von, V2 r, float rand) const {
    V2 m = feldMitte(), h = feldHalb() - V2{rand, rand};
    float s = 60;
    if (std::fabs(r.x) > 1e-3f) s = std::min(s, ((r.x > 0 ? m.x + h.x : m.x - h.x) - von.x) / r.x);
    if (std::fabs(r.z) > 1e-3f) s = std::min(s, ((r.z > 0 ? m.z + h.z : m.z - h.z) - von.z) / r.z);
    return von + r * std::max(0.f, s);
}
void Welt::bossStarten(BA a) {
    boss = Boss{};
    boss.art = a;
    const auto& b = bossWerte();
    int n = zielArt() == ZM::Voll ? zielGruppe() : std::max(0, spielerzahl() - 1);
    float magier = 1;  // allein braucht Pimm am längsten, also hält der Boss bei ihm weniger aus
    for (auto& p : sp)
        if (p.aktiv && (p.held == Held::Magier || (zielArt() == ZM::Voll && p.held == Held::Klapper)) && spielerzahl() == 1) magier = w.br.magierAllein;
    boss.maxLeben = std::max(2, int(std::lround(b.leben * w.stufe[int(stufe)].leben * w.br.stufe[int(stufe)] *
                                                (stufe == Stufe::Leicht ? w.br.mehrLeicht : w.br.mehrLeben)[n] *
                                                (helfer ? .75f : 1.f) * magier * zielLeben() * arenaStark(1) * pfadGegner() *
                                                (arenaDa() && !hart() ? std::max(.5f, 1 - .1f * pech) : 1.f) * (arenaDa() ? 1.35f : 1.f))));  // im Wellenmodus soll auch der Meister eine Weile halten
    if (a == BA::Granit) boss.maxLeben = int(float(boss.maxLeben) * std::array{1.f, .62f, .72f, .8f}[size_t(n)]);  // einer kitzelt immer und haut nicht mit
    if (a == BA::DreiWinde && plan.kampf[size_t(kampf)].winde.size() == 1) boss.maxLeben = std::max(2, boss.maxLeben / 8);  // einer allein ist nur zum Üben da
    boss.leute = n;
    boss.leben = boss.maxLeben * (bossRunden() - haltepunkt) / bossRunden();
    boss.phase = haltepunkt;
    tau = Tau{}, krone = Krone{};
    V2 wo = feldMitte() + V2{0, -feldHalb().z * .3f};
    if (a == BA::Anklopfer) wo = feldMitte() + V2{feldHalb().x - 5, 0};
    if (a == BA::Baumriese) wo = feldMitte() + V2{0, 2.4f - feldHalb().z};
    boss.teil[0] = teil(wo, b.dick);
    warteschlange.clear();
    wellenPause = 0;
    if (a == BA::Schleimkoenig && haltepunkt) koenigTeilen();
    if (a == BA::Wichtelturm) {
        turm = Wichtelturm{};
        rollNeu(hatZiel() ? turmPlatz() : feldMitte() + V2{-feldHalb().x * .55f, feldHalb().z * .4f}, RO_KLEIN);
        if (haltepunkt) turmTeilen();
    }
    if (a == BA::Brummelyeti) yetiStarten();
    if (a == BA::Knochenritter) ritterStarten();
    if (a == BA::Kanonengolems) golemStarten();
    if (a == BA::Einsiedler) einsiedlerStarten();
    if (a == BA::Ruediger) ruedigerStarten();
    if (a == BA::Rasselina) rkStarten();
    if (a == BA::Knarz) kzStarten();
    if (a == BA::Grossmaul) gmStarten();
    if (a == BA::Berta) btStarten();
    if (a == BA::Granit) grStarten();
    if (a == BA::DreiWinde) windeStarten();
    if (a == BA::Nimbus) nimbusStarten();
    if (a == BA::Drache) dracheStarten();
    if (a == BA::Staubkoenig) koenigStarten();
    if (arenaDa()) {  // sein Gefolge kommt nach und nach
        Schub a, b;
        for (int k = 0; k < ARTEN; k++) {
            const int m = wellen()[size_t(welle)][size_t(k)];
            a.wer.insert(a.wer.end(), size_t(m ? std::max(1, int(std::lround(float(m) * w.mehrAnzahl[size_t(n)] * .7f))) : 0), Art(k));
        }
        schuebe.assign(1, a), schub = schubUhr = schubLeer = schubWarnt = 0;
        schuebe[0].seite = seiteWaehlen(-1);
        if (!zweiter) b.wer = schar(welle, .8f), b.nach = 40 * TAKT, b.seite = seiteWaehlen(schuebe[0].seite), schuebe.push_back(b);
    }
    if (istMeister(a)) meisterStarten();
    if (hatZiel()) zielRunde();
    else boss.panzer.ast.fill(astHerzen());  // ohne Aufgabe hat der Baumriese immer beide Äste
    melde(EA::BossDa, ge[boss.teil[0]].pos, float(int(a)));
}
// Während seiner größten Attacke und beim Verwandeln schützt ihn ein Schild, danach ist er außer Atem. Ausgenommen sind Angriffe,
// bei denen man ihn gerade treffen soll, und Bosse, an die man ohnehin nur über eine Aufgabe herankommt.
static int schildAb(BA a, int angriff, bool ganz) {  // je Angriff ein Bit. ganz: bis zum Ende, sonst nur, solange er ausholt
    static const struct { BA art; int vorher, alles; } S[] = {
        {BA::Schuettelbaum, 0, 1 << 1}, {BA::Schleimkoenig, 1 << 2, 1 << 3}, {BA::Anklopfer, 0, 1 << 2}, {BA::Baumriese, 1 << 3, 0},
        {BA::Wichtelturm, 0, 1 << 3}, {BA::Brummelyeti, 0, 1 << 3}, {BA::Knochenritter, 1 << 2, 0}, {BA::Kanonengolems, 1 << 1, 0},
        {BA::Einsiedler, 0, 1 << 3 | 1 << 5}, {BA::Drache, 0, 1 << 0}, {BA::Staubkoenig, 0, 1 << 0 | 1 << 5}, {BA::Kettenkarl, 0, 1 << 2},
        {BA::Hammerhans, 0, 1 << 2}, {BA::BumerangBert, 1 << 1, 0}, {BA::Goldritter, 0, 1 << 3 | 1 << 5}, {BA::Ruediger, 1 << 2, 1 << 4},
        {BA::Rasselina, 0, 1 << 3}, {BA::Knarz, 0, 1 << 4}};
    if (angriff >= 0)
        for (auto& s : S)
            if (s.art == a) return (ganz ? s.alles : s.vorher) >> angriff & 1;
    return 0;
}
static bool schildDabei(const Boss& b, bool fest) { return !fest && (schildAb(b.art, b.angriff, true) || schildAb(b.art, b.angriff, false)); }
void Welt::bossZustand(BZ z, int dauer) {
    // Auch wer danach feststeckt oder taumelt, ist außer Atem
    boss.puste = (z == BZ::Luecke || z == BZ::Wanken) && boss.z == BZ::Angriff && boss.folge < 0 && (boss.t >= boss.ansage || boss.schritt) && schildDabei(boss, zielFest());
    boss.z = z;
    boss.t = 0;
    boss.dauer = dauer;
    boss.luft = boss.offen = false;
    if (z != BZ::Wanken) boss.lohn = false;
    for (int g : boss.teil)
        if (g >= 0) ge[g].z = z == BZ::Wanken ? GZ::Betaeubt : GZ::Pause, ge[g].t = 0, ge[g].dauer = std::max(1, dauer);
}
void Welt::bossSitzt(int dauer) { zielFest() ? bossZustand(BZ::Luecke, std::min(dauer, 45)) : bossZustand(BZ::Wanken, dauer); }
void Welt::bossWanken(float um) {
    if (boss.art == BA::Grossmaul) return;  // ihn hält nur der Balken auf
    if (boss.art == BA::Berta) return;      // sie hält nur der Fels auf
    if (boss.art == BA::Granit) return;     // ihn hält nur das Moos auf
    if (boss.art == BA::Knarz && !knarz.innen) return;  // ein Haus setzt sich nur, wenn zwei ziehen
    if (zielFest()) return;                 // K.O. geht er nur durch seine Aufgabe
    if (boss.wankRuhe > 0 || boss.luft || boss.z == BZ::Auftritt || boss.z == BZ::Wanken || boss.z == BZ::Wandel ||
        boss.z == BZ::Zieht || boss.z == BZ::Klau || boss.z == BZ::Befreit)
        return;
    boss.wanken += um;
    if (boss.wanken < 1) return;
    boss.wanken = 0;
    boss.folge = -1;
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    wurzelnWeg();
    melde(EA::BossWankt, ge[boss.vorn()].pos);
    bossZustand(BZ::Wanken, w.br.wanken);
}
// Die gerade offenen wunden Punkte zum Anvisieren und Werfen. Falsch: Einen mit dieser Nummer gibt es gerade nicht
bool Welt::zielpunkt(int nr, V2& ort) const {
    if (nr < 0 || !bossKampf() || boss.teil[0] < 0) return false;
    std::vector<V2> v;
    if (eigenerBoss())
        eigenZiele(v);
    else if (boss.art == BA::DreiWinde && panzerDa())
        wiPunkte(v);
    else if (boss.art == BA::Nimbus && panzerDa())
        niPunkte(v);
    else if (panzerDa()) {
        const ZS a = aufgabe();  // Nur was man trifft. Torten und Fässer hebt man auf, Krone, Seil und Feuer sind zum Hinlaufen
        const bool holen = a == ZS::Torte || a == ZS::Helm || a == ZS::Knallfass || a == ZS::Funkenfass || a == ZS::Krone || a == ZS::Seil || a == ZS::Falle || a == ZS::Schneekugel || a == ZS::Feuer || a == ZS::Zapfen || a == ZS::Baum || a == ZS::Dach;
        for (auto& o : zielOrte())
            if (o.jetzt && (!holen || laenge(o.ort - ge[size_t(boss.vorn())].pos) < .1f)) v.push_back(o.ort);
    } else if (boss.z == BZ::Wanken || (!zielFest() && boss.z == BZ::Luecke && boss.puste)) {  // er liegt oder ist außer Puste
        const int k = boss.teil[3] >= 0 ? boss.teil[3] : boss.vorn();
        if (ge[size_t(k)].lebt) v.push_back(ge[size_t(k)].pos);
    } else if (!hatZiel() && boss.z != BZ::Auftritt && boss.z != BZ::Wandel && boss.z != BZ::Befreit) {  // Bosse ohne Aufgabenplan
        const auto& g = ge[size_t(boss.vorn())];
        const V2 vorn = g.pos + g.blick * (.4f + g.dick), hinten = g.pos - g.blick * (.4f + g.dick);
        switch (boss.art) {
            case BA::Rasselina:  // die Rassel steckt im Boden
                if (rkSteckt()) v.push_back(rassel.ort);
                break;
            case BA::Drache:  // am Boden ist die Nase weich
                if (drache.liegt) v.push_back(vorn);
                break;
            case BA::Granit:  // sein Ohr, solange die Faust im Moos steckt
                if (grSteckt()) v.push_back(grSchulter());
                break;
            case BA::Grossmaul:  // der Zahn, solange der Balken hält
                if (gross.maul == GM_KLEMMT) v.push_back(vorn);
                break;
            case BA::Knochenritter:
                if (ritter.ab && boss.teil[1] >= 0) v.push_back(ritter.kopf);
                if (ritter.wache || (boss.z == BZ::Luecke && ritter.luecke)) v.push_back(hinten);
                break;
            case BA::Kanonengolems:
                for (size_t k = 0; k < 3; k++)
                    if (const int t = boss.teil[k]; t >= 0 && golem.liegt[k] && ge[size_t(t)].lebt) v.push_back(ge[size_t(t)].pos);
                break;
            case BA::Berta:
                if (btSteckt()) v.push_back(hinten);
                break;
            case BA::Ruediger:  // das offene Maul
                if (ruOffen()) v.push_back(g.pos);
                break;
            case BA::Klunkerkoenig:  // mitten ins Gesicht
                if (meister.panzer) v.push_back(g.pos);
                break;
            default: break;
        }
    }
    if (nr >= int(v.size())) return false;
    return ort = v[size_t(nr)], true;
}
void Welt::bossTreffer(int schaden) {
    if (zielFest() && boss.z != BZ::Wanken && !drache.geputzt) return;  // auch Glut und Gift warten auf das K.O.
    boss.leben -= schaden;
    const int haelften = bossRunden(), halb = boss.maxLeben * (haelften - 1 - std::min(boss.phase, haelften - 1)) / haelften;  // er zieht zweimal um
    if (boss.phase < haelften - 1 && boss.leben <= halb) {  // was darüber hinausgeht, verfällt
        boss.leben = halb;
        boss.phase = haltepunkt = boss.phase + 1;
        boss.zahl = 0, boss.folge = -1;
        boss.beutel.clear();
        boss.wanken = 0;
        ruhe();
        if (hatZiel() && boss.z == BZ::Wanken) return boss.panzer.neu = true, bossRappelt();  // erst aufstehen, dann verwandeln
        if (hatZiel()) zielRunde();
        melde(EA::BossWandel, ge[boss.vorn()].pos);
        bossZustand(BZ::Wandel, 180);
        return;
    }
    if (boss.leben <= 0 && boss.art == BA::Drache && !drache.geputzt) return drTuch();  // zum Schluss wird geschnäuzt
    if (boss.leben <= 0 && boss.art == BA::Staubkoenig && !koenig.frei) return stkSturm();  // übrig bleibt ein kleiner Junge
    if (boss.leben > 0) return bossWanken(schaden * w.br.wankSchaden / boss.maxLeben);
    boss.leben = 0;
    besiegt++;
    teamPunkte += bossWerte().punkte;
    ruhe();
    boss.von = ge[boss.vorn()].pos;
    boss.nach = ge[boss.vorn()].blick;
    diaLegen(boss.von, plan.arena && arenaWelle() % 10 ? Dia::Gruen : Dia::Rot);  // in der Arena kommen viel mehr Bosse, Rot gibt es nur bei jeder zehnten Welle
    for (auto& g : ge)  // mit dem Boss zerfällt auch sein Gefolge
        if (g.lebt && !steht(g.art)) {
            if (g.art != Art::Teil) melde(EA::Staub, g.pos, 1);
            g.lebt = false;
        }
    warteschlange.clear(), starke.clear(), schuebe.clear(), schub = 0;
    melde(EA::BossFrei, boss.von, float(int(boss.art)));
    bossZustand(BZ::Befreit);
    itemFuerAlle();
}
// Reihum, damit niemand die ganze Zeit gejagt wird. Wer rettet oder in der Blase steckt, hat Ruhe.
int Welt::bossZiel() {
    for (int i = 0; i < MAX_SPIELER; i++)  // wer klappert, lockt auch ihn
        if (sp[i].aktiv && boss.teil[0] >= 0 && laenge(sp[i].pos - ge[boss.teil[0]].pos) < lockt(i)) return boss.ziel = i;
    for (int runde = 0; runde < 2; runde++)
        for (int k = 1; k <= MAX_SPIELER; k++) {
            int i = (boss.ziel + k + MAX_SPIELER) % MAX_SPIELER;
            if (!sp[i].aktiv || sp[i].z == SZ::Blase || (runde == 0 && (sp[i].rettet >= 0 || versteckt(i)))) continue;
            return boss.ziel = i;
        }
    return boss.ziel = -1;
}
int Welt::kennenlernen() const { return std::max(0, 2 - int(stufe)); }
void Welt::bossAnsage(int angriff, int grund) {
    boss.angriff = angriff;
    boss.zahl++;
    boss.schritt = 0;
    // Zum Kennenlernen kommt jeder Angriff erst so langsam wie auf Leicht
    boss.ansage = boss.gezeigt[angriff]++ < kennenlernen() ? std::max(ansagezeit(grund), int(grund * w.stufe[0].ansage))
                                                           : ansagezeit(grund);
    bossZustand(BZ::Angriff);
    melde(EA::BossAnsage, ge[boss.vorn()].pos, float(angriff));
}
bool Welt::bossSchild() const {
    const auto& b = boss;
    if (b.art == BA::Keiner || b.luft) return false;
    if (b.z == BZ::Wandel || b.z == BZ::Rappelt) return true;
    if (zielFest()) return false;  // sonst hält ihn schon sein Panzer
    return b.z == BZ::Angriff && (schildAb(b.art, b.angriff, true) ? b.schritt != -1 : schildAb(b.art, b.angriff, false) && b.t < b.ansage && b.schritt <= 0);
}
// Auch von den Gegnern haben das einige, aber nur die großen: die Starken der Arena, der Troll beim Rundschlag und der Golem beim Stampfen
bool Welt::starkSchild(const Gegner& g) const {
    if (!g.lebt || g.z != GZ::Ansage || g.trug || g.eis > 0 || g.netz > 0) return false;
    if (g.art == Art::Troll) return g.zahl == 1;
    if (g.art == Art::Golem) return g.zahl == 0;
    return plan.arena && g.gross && !riesig(g.art);
}
void Welt::bossTakt() {
    auto& b = boss;
    if (const bool s = bossSchild(); s != b.schild) {
        b.schild = s;
        melde(s ? EA::SchildAuf : EA::SchildWeg, ge[b.vorn()].pos, 2.f + ge[b.vorn()].dick);
    }
    if (b.puste && b.t == 0) melde(EA::BossPuste, ge[b.vorn()].pos);
    b.t++;
    if (b.wankRuhe > 0) b.wankRuhe--;
    kroneTakt();
    if (hatZiel()) {
        const auto vorher = b.z;
        zielTakt();
        if (b.z != vorher) return;
    }
    if (b.art == BA::DreiWinde) windeTakt();
    if (b.art == BA::Nimbus) nimbusTakt();
    if (b.art == BA::Wichtelturm) turmTakt();
    if (b.art == BA::Brummelyeti) yetiTakt();
    if (b.art == BA::Knochenritter) ritterTakt();
    if (b.art == BA::Kanonengolems) {
        const auto vorher = b.z;
        golemTakt();
        if (b.z != vorher) return;  // eine Kugel hat gerade etwas verändert
    }
    if (b.art == BA::Einsiedler) {
        const auto vorher = b.z;
        einsiedlerTakt();
        if (b.z != vorher) return;  // jemand ist auf dem Dach gelandet
    }
    if (b.art == BA::Ruediger) {
        const auto vorher = b.z;
        ruedigerTakt();
        if (b.z != vorher) return;  // jemand hat ihn herausgelockt
    }
    if (b.art == BA::Rasselina) {
        const auto vorher = b.z;
        rkTakt();
        if (b.z != vorher) return;  // die Rassel ist geschüttelt
    }
    if (b.art == BA::Knarz) {
        const auto vorher = b.z;
        kzTakt();
        if (b.z != vorher) return;  // es sitzt, oder ein Fuß ist aufgewacht
    }
    if (b.art == BA::Grossmaul) {
        const auto vorher = b.z;
        gmTakt();
        if (b.z != vorher) return;
    }
    if (b.art == BA::Granit) {
        const auto vorher = b.z;
        grTakt();
        if (b.z != vorher) return;
    }
    if (b.art == BA::Berta) {
        const auto vorher = b.z;
        btTakt();
        if (b.z != vorher) return;
        if (b.z == BZ::Laeuft && berta.klang >= 0 && b.t > 8) return bossZiel(), bossWeg();  // es hat geklingelt!
    }
    if (b.art == BA::Drache) {
        const auto vorher = b.z;
        dracheTakt();
        if (b.z != vorher) return;
    }
    if (b.art == BA::Staubkoenig) {
        const auto vorher = b.z;
        koenigTakt();
        if (b.z != vorher) return;
    }
    if (istMeister(b.art)) {
        meisterTakt();
        if (b.z == BZ::Wanken && b.t == 0) return;  // sein eigener Bumerang hat ihn gerade getroffen
    }
    if (kampf >= 0 && b.z != BZ::Befreit && b.phase && b.zahl >= 2 && !kugelKam && !arenaDa() && plan.kampf[kampf].kraft != Kr::Keine)
        kugelLegen(plan.kampf[kampf].kraft, plan.kampf[kampf].kraftOrt, false);
    auto& g = ge[b.vorn()];
    const int pause = int(float(w.br.pause[int(stufe)] * (zielFest() ? 2 : b.phase ? 3 : 4) / 4) / zielEile()), luecke = zielFest() ? 24 : w.br.luecke[int(stufe)];  // am Panzer nützt eine Lücke niemandem
    switch (b.z) {
        case BZ::Auftritt:
            if (b.t > 110) bossZustand(BZ::Laeuft, 60);
            break;
        case BZ::Laeuft: {
            if (b.ziel < 0 || !sp[b.ziel].aktiv || sp[b.ziel].z == SZ::Blase) bossZiel();
            if (b.art == BA::Grossmaul) gmLauert();
            if (b.ziel < 0) break;
            if (b.art == BA::Grossmaul || b.art == BA::Granit || b.art == BA::DreiWinde || b.art == BA::Nimbus) {  // er liegt fest im Moor, und Opa Granit sitzt
                if (b.t >= b.dauer) bossZiel(), bossWeg();
                break;
            }
            V2 d = sp[b.ziel].pos - g.pos;
            g.blick = norm(g.blick + norm(d) * (b.art == BA::Knochenritter ? .045f : .12f));  // der Ritter ist steif
            if (laenge(d) > b.phase + 2.6f + g.dick && !(b.art == BA::Staubkoenig && b.phase))
                g.pos =
                    g.pos + g.blick * (bossWerte().tempo * w.stufe[int(stufe)].tempo * (g.frost > 0 ? .5f : 1.f) * DT);
            imFeld(g.pos, .5f + g.dick);
            if (b.t >= b.dauer) {  // stehen alle im Nebel, sucht er eine Weile
                bossZiel();
                if (b.ziel < 0 || !versteckt(b.ziel) || b.t > b.dauer + 150) bossWeg();
            }
            break;
        }
        case BZ::Angriff: {
            bool fertig = true;
            switch (b.art) {
                case BA::Schuettelbaum:
                    fertig = schuettelbaum();
                    break;
                case BA::Schleimkoenig:
                    fertig = schleimkoenig();
                    break;
                case BA::Anklopfer:
                    fertig = anklopfer();
                    break;
                case BA::Baumriese:
                    fertig = baumriese();
                    break;
                case BA::Wichtelturm:
                    fertig = wichtelturm();
                    break;
                case BA::Brummelyeti:
                    fertig = brummelyeti();
                    break;
                case BA::Knochenritter:
                    fertig = knochenritter();
                    break;
                case BA::Kanonengolems:
                    fertig = kanonengolems();
                    break;
                case BA::Einsiedler:
                    fertig = einsiedler();
                    break;
                case BA::Ruediger:
                    fertig = ruedigerAngriff();
                    break;
                case BA::Rasselina:
                    fertig = rkAngriff();
                    break;
                case BA::Knarz:
                    fertig = kzAngriff();
                    break;
                case BA::Grossmaul:
                    fertig = gmAngriff();
                    break;
                case BA::Berta:
                    fertig = btAngriff();
                    break;
                case BA::Granit:
                    fertig = grAngriff();
                    break;
                case BA::DreiWinde:
                    fertig = windeAngriff();
                    break;
                case BA::Nimbus:
                    fertig = nimbusAngriff();
                    break;
                case BA::Drache:
                    fertig = dracheAngriff();
                    break;
                case BA::Staubkoenig:
                    fertig = koenigAngriff();
                    break;
                case BA::Kettenkarl:
                case BA::Hammerhans:
                case BA::BumerangBert:
                case BA::Goldritter:
                case BA::Klunkerkoenig:
                    fertig = meisterAngriff();
                    break;
                default:
                    break;
            }
            if (fertig && b.z == BZ::Angriff) {
                bossZustand(BZ::Luecke, zielFest() ? luecke : b.folge >= 0 ? 24 : schildDabei(b, zielFest()) ? std::max(100, luecke * 3 / 2) : b.schritt != -1 ? 24 : b.kette ? luecke * 13 / 10 : luecke);
            }
            break;
        }
        case BZ::Luecke:
            if (b.t < b.dauer) break;
            if (b.folge >= 0) {  // zweiter Teil der Kette kommt sofort
                bossZiel(), bossWeg();
                break;
            }
            bossZustand(BZ::Laeuft, pause);
            break;
        case BZ::Wanken:
            if (b.t < b.dauer) break;
            if (zielFest()) {
                bossRappelt();
                break;
            }
            b.wankRuhe = b.art == BA::Knochenritter && std::exchange(ritter.luecke, false) ? 30 : w.br.wankRuhe;  // nur sein Schwert steckte: Danach zählt der Rücken gleich wieder
            bossZustand(BZ::Laeuft, pause / 2);
            break;
        case BZ::Klau:
            kroneJagd();
            break;
        case BZ::Wandel:
            if (b.t == 90 && b.art == BA::Schleimkoenig && b.teil[1] < 0) koenigTeilen();
            if (b.t == 90 && b.art == BA::Wichtelturm) turmTeilen();
            if (b.t == 90 && b.art == BA::Brummelyeti) yetiPustet();
            if (b.t == 90 && b.art == BA::Knochenritter && !ritter.ab) ritterKopfAb();
            if (b.t == 130) lege(feldMitte() + V2{-3, 2}, true), lege(feldMitte() + V2{3, 2}, true);
            if (b.t < b.dauer) break;
            bossZustand(BZ::Laeuft, 40);
            break;
        case BZ::Zieht:
            if (b.art != BA::Drache && b.art != BA::Staubkoenig && b.art != BA::Knarz) tauSpiel();  // sonst: drTuchTakt
            break;
        case BZ::Befreit:
        case BZ::Rappelt:  // siehe zielTakt
            break;
    }
    if (b.art == BA::Baumriese && b.z != BZ::Luecke && !(b.z == BZ::Angriff && b.angriff == 1))
        for (int k : {1, 2})  // die Arme gehen wieder hoch
            if (b.teil[k] >= 0) ge[b.teil[k]].lebt = false, b.teil[k] = -1;
    if ((b.art == BA::Schleimkoenig || b.art == BA::Wichtelturm) && b.teil[1] >= 0 && b.z != BZ::Befreit &&
        b.schritt < 2 && !turm.laeuft) {  // zwei Körper stehen nie ineinander
        auto &x = ge[b.teil[0]], &y = ge[b.teil[1]];
        V2 d = y.pos - x.pos;
        float l = laenge(d), r = 1.8f + x.dick + y.dick;
        if (l < r && x.z != GZ::Entsteht && y.z != GZ::Entsteht) {
            V2 n = l > 1e-3f ? norm(d) : V2{1, 0};
            x.pos = x.pos - n * ((r - l) * .15f), y.pos = y.pos + n * ((r - l) * .15f);
            imFeld(x.pos, .5f + x.dick), imFeld(y.pos, .5f + y.dick);
        }
    }
}
// Was jeder Boss je Hälfte kann, was davon aus der Nähe kommt und welche zwei er verbindet
struct Repertoire {
    std::vector<int> kann[2];
    int nah;
    int erst, dann;
};
static const Repertoire& repertoire(BA a) {
    static const Repertoire r[BOSSE] = {{{{0, 1}, {2, 1}}, 1, 1, 2},
                                        {{{0, 1, 2}, {0, 2, 3, 1}}, 2, 1, 2},
                                        {{{0, 1, 2}, {0, 2, 1}}, 1, 2, 1},
                                        {{{0, 1, 2}, {3, 1, 0, 2}}, -1, 2, 1},
                                        {{{1, 0, 2}, {3, 1, 2, 0}}, 1, 0, 1},
                                        {{{2, 0, 1}, {3, 0, 2, 1}}, 2, 1, 2},
                                        {{{0, 1, 2}, {3, 0, 2, 1}}, 0, 2, 0},
                                        {{{0, 1}, {2, 0, 1}}, 1, 1, 0},
                                        {{{0, 1}, {2, 3, 1}}, 1, 3, 1},  // Einsiedler: siehe bossZieht
                                        {{{0, 2, 1}, {3, 0, 4, 1, 2}}, 2, 4, 0},  // Drache
                                        {{{1, 0, 2}, {3, 4, 5, 4}}, 2, 4, 3},  // Staubkönig: zuletzt die Hand, dann bleibt sie lange liegen
                                        {{{1, 0}, {2, 1, 0}}, 0, 0, 1},
                                        {{{1, 0}, {2, 0, 1}}, 1, 1, 0},
                                        {{{0, 1}, {0, 1}}, 1, 1, 0},
                                        {{{0, 1, 2}, {4, 3, 5, 0, 1, 2}}, 0, 0, 2},
                                        {{{6, 0, 1, 2}, {7, 4, 6, 5}}, 2, 6, 0},  // Klunkerkönig: siehe bossZieht
                                        {{{0, 1, 2}, {3, 4, 0, 1, 2}}, 0, 0, 2},
                                        {{{0, 2, 1}, {4, 0, 3, 2, 1}}, 2, 1, 2},  // Rasselina: siehe bossWeg
                                        {{{0, 1, 2}, {3, 4, 5}}, 0, 5, 3},      // Knarz: siehe bossWeg
                                        {{{0, 2, 1}, {3, 0, 4, 1, 2}}, -1, 3, 0},  // Großmaul: siehe bossWeg
                                        {{{0, 2, 1}, {3, 0, 4, 1, 2}}, 2, 1, 0},  // Berta: siehe bossWeg
                                        {{{0, 1, 2}, {3, 0, 1, 2}}, -1, 1, 0},  // Opa Granit: siehe bossWeg
                                        {{{0, 1, 2}, {0, 1, 2}}, -1, -1, -1}};  // Die drei Winde: siehe wiWahl
     // Opa Granit: siehe bossWeg
    return r[int(a) - 1];
}
// Zuerst zeigt er jeden Angriff einmal, danach zieht er sie gemischt. Steht jemand nah, eher den für die Nähe.
int Welt::bossZieht(bool nah) {
    auto& b = boss;
    const auto& r = repertoire(b.art);
    static const std::vector<int> schiff{4, 5, 1};  // das dritte Haus des Einsiedlers
    static const std::vector<int> alles{6, 7, 3, 5, 4, 0};  // die letzte Runde des Klunkerkönigs
    const auto& kann = b.art == BA::Einsiedler && b.phase > 1 ? schiff : b.art == BA::Klunkerkoenig && b.phase > 1 ? alles : r.kann[b.phase ? 1 : 0];
    if (b.zahl < int(kann.size())) return kann[b.zahl];
    if (b.beutel.empty()) {
        b.beutel = kann;
        if (kann.size() < 3)
            b.beutel.insert(b.beutel.end(), kann.begin(), kann.end());  // sonst wäre es ein Hin und Her
    }
    int wahl = -1, lose = 0;
    for (size_t k = 0; k < b.beutel.size(); k++) {
        if ((kann.size() > 2 || b.doppelt) && b.beutel[k] == b.zuletzt) continue;  // bei zweien höchstens doppelt
        int los = nah && b.beutel[k] == r.nah ? 2 : 1;
        lose += los;
        if (int(zufall.n() % uint32_t(lose)) < los) wahl = int(k);
    }
    if (wahl < 0) {  // nur noch derselbe drin: neu füllen
        b.beutel = kann;
        std::erase(b.beutel, b.zuletzt);
        wahl = int(zufall.n() % uint32_t(b.beutel.size()));
    }
    int a = b.beutel[wahl];
    b.doppelt = a == b.zuletzt;
    b.beutel.erase(b.beutel.begin() + wahl);
    return a;
}
void Welt::bossWeg() {
    auto& b = boss;
    const auto& r = repertoire(b.art);
    const bool nah = b.ziel >= 0 && abstand(ge[b.vorn()], sp[b.ziel].pos) < 2.6f;
    const bool zweiter = b.folge >= 0;
    int a = zielFest() ? zielAngriff() : zweiter ? b.folge : bossZieht(nah);
    if (b.art == BA::Rasselina) a = rkZieht();
    if (b.art == BA::Knarz && !knarz.innen) {  // spätestens jeder zweite Angriff ist ein Stampfer
        if (b.zuletzt != 0 && b.zahl) a = 0;
    }
    if (b.art == BA::Grossmaul) {  // spätestens jeder dritte Angriff ist Haaaps, trägt schon jemand einen Balken, jeder zweite
        const bool bereit = std::any_of(gross.balken.begin(), gross.balken.end(), [](auto& q) { return q.wer >= 0; });
        if (gross.seit >= (bereit ? 1 : 2)) a = 0;
        gross.seit = a ? gross.seit + 1 : 0;
    }
    if (b.art == BA::Granit) {  // spätestens jeder dritte Angriff ist die Faust
        if (granit.seit >= 2) a = 0;
        granit.seit = a ? granit.seit + 1 : 0;
    }
    if (b.art == BA::Berta) {  // klingelt es, fährt sie hin. Sonst spätestens jeder dritte Angriff
        if (berta.klang >= 0 || berta.seit >= 2) a = 0;
        berta.seit = a ? berta.seit + 1 : 0;
    }
    if (b.art == BA::Schleimkoenig && a == KRONE_LOS) return kroneLos();
    b.folge = -1;
    b.kette = zweiter;
    // Kette: zwei bekannte Angriffe gleich hintereinander. Nicht auf Leicht und erst in der zweiten Hälfte
    if (!zielFest() && !zweiter && a == r.erst && b.phase && stufe != Stufe::Leicht && b.gezeigt[r.erst] > 0 &&
        b.gezeigt[r.dann] > 0 && zufall.n() % 100 < (stufe == Stufe::Mittel ? 50u : 70u))
        b.folge = r.dann;
    if (b.art == BA::Schleimkoenig && b.phase && a != 3 && b.zahl && !zweiter && b.teil[1] >= 0 &&
        krone.z == KZ::Sitzt) {  // die Krone springt zum anderen
        V2 alt = ge[b.vorn()].pos;
        b.krone ^= 1;
        melde(EA::Krone, alt, 0, El::Kein, ge[b.vorn()].pos);
    }
    b.zuletzt = a;
    bossAnsage(a, w.br.gross);
    b.treffer = 0;
}

// ---------- 1-3 Der Schüttelbaum ----------
// 0 Apfelwurf, 1 Rundschütteln, 2 Kreisel (erst ohne Äpfel). schritt -1: danach kommt eine große Lücke.
bool Welt::schuettelbaum() {
    auto& b = boss;
    int nr = b.teil[0], schaden = bossWerte().schaden;
    auto& g = ge[nr];
    if (b.angriff == 0) {
        if (b.t == 1)
            for (int n = 0; n < zugleich(); n++) {
                int z = n ? bossZiel() : b.ziel;
                if (z < 0) break;
                if (!n) g.blick = norm(sp[z].pos - g.pos);
                float dreh = zufall.f(0, 6.28f);
                for (int k = 0; k < (zugleich() > 1 ? 2 : 3); k++) {  // einer genau, die anderen daneben
                    V2 q = sp[z].pos;
                    if (k) q = q + V2{sinus(dreh + k * 2.6f), kosinus(dreh + k * 2.6f)} * 2.3f;
                    imFeld(q, .6f);
                    if (auto* f = gefahr(GF::Kreis, q, g.pos, 1.2f, 0, b.ansage + k * 12, 1, schaden, -1))
                        f->apfel = true, f->gold = k == 1 && n < (spielerzahl() > 2 ? 2 : 1) && baelle(BS::Gold) + n < zielStuecke() - zielFertig();
                }
            }
        return b.t > b.ansage + 30;
    }
    if (b.angriff == 1) {
        float r = g.dick + (b.phase ? 3.4f : 3.f);
        if (b.t == 1) gefahr(GF::Kreis, g.pos, g.pos, r, 0, b.ansage, 1, schaden + 1, nr);
        if (b.t == b.ansage) melde(EA::BossWirkt, g.pos, r);
        if (b.t < b.ansage + 10) return false;
        b.schritt = -1;
        return true;
    }
    // Kreisel: Bahn bis zum Zaun, dort prallt er ab und nimmt sich den Nächsten vor. Danach ist ihm schwindlig.
    if (b.t == 1) {
        int z = b.schritt ? bossZiel() : b.ziel;
        V2 r = z >= 0 ? norm(sp[z].pos - g.pos) : V2{0, 1};
        b.von = g.pos;
        b.nach = rand(g.pos, r, .5f + g.dick);
        if (laenge(b.nach - b.von) < 2) b.nach = rand(g.pos, norm(feldMitte() - g.pos), .5f + g.dick);
        b.baum = -1;  // steht ein Baum in der Bahn, kracht er hinein
        for (size_t k = 0; k < dinge.size(); k++) {
            auto& d = dinge[k];
            const V2 e = norm(b.nach - b.von), q = d.pos - b.von;
            const float l = punkt(q, e), quer = std::fabs(q.x * e.z - q.z * e.x);
            if (d.art != DA::Baum || takt < d.prall || !begehbar(d.pos, 1) || quer > (stufe == Stufe::Leicht ? 1.3f : .9f) + g.dick || l < 2.5f ||
                l > laenge(b.nach - b.von) + 1.5f)
                continue;
            b.nach = b.von + e * std::max(1.f, l - .7f - g.dick), b.baum = int(k);
        }
        g.blick = norm(b.nach - b.von);
        b.dauer = std::max(12, int(laenge(b.nach - b.von) / (9.f * DT)));
        if (b.schritt) b.ansage = std::max(ansagezeit(w.br.klein), 32);
        gefahr(GF::Bahn, b.von, b.nach, 1, .75f + g.dick, b.ansage, b.dauer, schaden + 1, nr);
    }
    if (b.t <= b.ansage) return false;
    float f = std::min(1.f, float(b.t - b.ansage) / b.dauer);
    g.pos = b.von + (b.nach - b.von) * f;
    if (f < 1) return false;
    if (b.baum >= 0) {
        auto& d = dinge[b.baum];
        d.prall = takt + 20 * TAKT;
        if (!d.fertig && d.wer >= 0 && ge[d.wer].lebt) {  // der Staub fliegt gleich mit heraus
            ge[d.wer].lebt = false, d.fertig = true, d.t = 0;
            gesammelt += plan.sammeln == DA::Baum;
        }
        lege(d.pos + V2{-1, 1.3f}), lege(d.pos + V2{1, 1.3f});
        melde(EA::BaumKracht, d.pos, 1.5f);
        b.baum = -1;
        panzerAb(ZS::Baum, d.pos, b.ziel);
        return true;
    }
    melde(EA::BossPrallt, g.pos, 1.5f);
    if (++b.schritt < (stufe >= Stufe::Schwer ? 4 : 3)) {
        b.t = 0;
        return false;
    }
    return true;
}

// ---------- 1-5 Der Schleimkönig ----------
void Welt::koenigTeilen() {
    auto& b = boss;
    auto& g = ge[b.teil[0]];
    V2 m = g.pos;
    g.dick = .45f;
    b.teil[1] = teil(m + V2{1.6f, 0}, g.dick);
    b.krone = 0;
    if (b.teil[1] < 0) return;
    ge[b.teil[1]].z = g.z, ge[b.teil[1]].dauer = g.dauer;
    g.pos = m - V2{1.6f, 0};
    imFeld(g.pos, .5f + g.dick), imFeld(ge[b.teil[1]].pos, .5f + g.dick);
}
// Ein Hüpfer: rote Fläche am Landeplatz, mit den letzten Takten der Ansage springt er. t zählt ab 1.
bool Welt::koenigHuepft(int nr, int t, V2 ziel, float weit, int ansage) {
    auto& g = ge[nr];
    if (t == 1) {
        V2 d = ziel - g.pos;
        g.von = g.pos;
        g.nach = g.pos + norm(d) * std::min(weit, laenge(d));
        imFeld(g.nach, .5f + g.dick);
        g.blick = norm(d);
        if (auto* f = gefahr(GF::Kreis, g.nach, g.nach, 1.2f + g.dick, 0, ansage, 1, bossWerte().schaden, nr))
            f->nass = true;
    }
    const int flug = std::min(24, ansage - 4);
    if (t > ansage - flug) g.pos = g.von + (g.nach - g.von) * std::min(1.f, float(t - ansage + flug) / flug);
    return t >= ansage;
}
// 0 Großer Hüpfer, 1 Dreierhüpfer, 2 Pfannkuchen, 3 Zusammenrollen (erst zu zweit)
bool Welt::schleimkoenig() {
    auto& b = boss;
    int nr = b.vorn(), schaden = bossWerte().schaden, klein = std::max(ansagezeit(w.br.klein), 32);
    if (b.gezeigt[b.angriff] <= kennenlernen())
        klein = std::max(klein, int(w.br.klein * w.stufe[0].ansage));  // zum Kennenlernen
    auto& g = ge[nr];
    auto anvisiert = [&](int wer) { return wer >= 0 ? sp[wer].pos : feldMitte(); };
    // Zu mehreren hüpft auch der ohne Krone, versetzt zum anderen. Allein döst er.
    const bool zuZweit = b.phase && spielerzahl() > 1;
    if (zuZweit && b.angriff != 3) {
        int o = b.teil[b.krone ^ 1], ab = 12, je = klein + 24, t = b.t - ab;
        int ende = b.angriff == 1 ? (b.schritt == 2 ? klein * 21 / 10 + 28 : klein + 13)
                   : b.angriff    ? b.ansage
                                  : b.ansage * 45 / 100 + 60 + std::max(b.ansage / 2, 36),
            k = (t - 1) / je;
        if (o >= 0 && t > 0 && k < spielerzahl() - 1 && ab + k * je + klein < ende && (t - 1) % je < klein) {
            if ((t - 1) % je == 0) bossZiel();
            koenigHuepft(o, (t - 1) % je + 1, anvisiert(b.ziel), 4, klein);
        }
    }
    if (b.angriff == 0) {  // hoch hinauf, der Schatten folgt, bleibt stehen, dann rumst es
        const int ab = b.ansage * 45 / 100, fest = ab + 60, tief = std::max(b.ansage / 2, 36);
        if (b.t == 1) b.nach = {float(b.ziel), 0};
        int z = int(b.nach.x);
        if (b.t == ab) b.luft = true, g.z = GZ::Entsteht, melde(EA::Rolle, g.pos, float(nr));
        if (b.t > ab && b.t < fest && z >= 0 && sp[z].aktiv) {
            V2 d = sp[z].pos - g.pos;
            g.pos = g.pos + norm(d) * std::min(laenge(d), 7.f * DT);
            imFeld(g.pos, .5f + g.dick);
            if (laenge(d) > .3f) g.blick = norm(d);
        }
        if (b.t == fest) {
            if (auto* f = gefahr(GF::Kreis, g.pos, g.pos, 1.4f + g.dick, 0, tief + 1, 1, schaden, nr)) f->nass = true;
            gefahr(GF::Ring, g.pos, g.pos, 3.f + g.dick, 1.4f + g.dick, tief + 2, 26, schaden, nr);
        }
        if (b.t == fest + tief) {
            b.luft = false, g.z = GZ::Pause;
            melde(EA::BossWirkt, g.pos, 3.f + g.dick);
        }
        if (b.t < fest + tief + 30) return false;
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 1) {
        if (b.t == 1 && b.schritt) bossZiel();
        const bool lang = b.schritt == 2;  // kurz, kurz, laaang, und der letzte schlägt Wellen
        const int je = lang ? klein * 21 / 10 : klein;
        const bool da = koenigHuepft(nr, b.t, anvisiert(b.ziel), lang ? 6.f : 3.6f, je);
        if (b.t == 1 && lang) gefahr(GF::Ring, g.nach, g.nach, 2.4f + g.dick, 1.2f + g.dick, je + 1, 26, schaden, nr);
        if (!da) return false;
        if (b.t == je && lang) melde(EA::BossWirkt, g.pos, 2.4f + g.dick);
        if (b.t < je + (lang ? 28 : zuZweit ? 12 : 8)) return false;  // der zweite landet noch
        if (++b.schritt < 3) {
            b.t = 0;
            return false;
        }
        b.schritt = -1;
        return true;
    }
    if (b.angriff == 2) {  // macht sich platt und klebt danach fest
        float r = g.dick + 2.9f;
        if (b.t == 1) {
            if (auto* f = gefahr(GF::Kreis, g.pos, g.pos, r, 0, b.ansage, 1, schaden, nr)) f->nass = true;
        }
        if (b.t < b.ansage) return false;
        melde(EA::BossWirkt, g.pos, r);
        lege(g.pos + V2{0, g.dick + 1.6f});  // dabei plumpst ein Stück Kuchen heraus
        if (stufe >= Stufe::Schwer && gegnerzahl() < 6)
            for (float x : {-1.f, 1.f})
                if (int k =
                        x > 0 && spielerzahl() < 2 ? -1 : erzeuge(Art::Schleim, g.pos + V2{x * (g.dick + 1.6f), .8f});
                    k >= 0)
                    ge[k].matt = true;
        {  // aus der Pfütze ploppen Pustepilze. Wer sie in den König schießt, bringt ihn ins Wanken
            const int wie[4] = {1, 1, 2, 3};
            int da = 0;
            for (auto& o : ge) da += o.lebt && o.art == Art::Pustepilz;
            for (int k = da; k < wie[std::max(0, spielerzahl() - 1)]; k++) {
                const float a = zufall.f(0, 6.283f);
                if (int n = erzeuge(Art::Pustepilz, g.pos + V2{sinus(a), kosinus(a)} * (g.dick + 3.2f)); n >= 0)
                    ge[n].matt = true;
            }
        }
        b.lohn = false;
        bossSitzt(w.br.luecke[int(stufe)] * 6 / 5);
        return true;
    }
    // Zusammenrollen: beide nehmen einen Helden in die Mitte, dann rollen sie aufeinander zu
    auto &x = ge[b.teil[0]], &y = ge[b.teil[1]];
    if (b.schritt < 2) {
        b.schritt = 2;
        V2 m = anvisiert(b.ziel), h = feldHalb();
        V2 c = feldMitte();
        m.x = std::clamp(m.x, c.x - h.x + 6.5f, c.x + h.x - 6.5f);
        bool links = x.pos.x <= y.pos.x;
        x.von = x.pos, y.von = y.pos;
        x.nach = m + V2{links ? -5.f : 5.f, 0}, y.nach = m + V2{links ? 5.f : -5.f, 0};
        imFeld(x.nach, .5f + x.dick), imFeld(y.nach, .5f + y.dick);
        x.blick = norm(y.nach - x.nach), y.blick = norm(x.nach - y.nach);
    }
    if (b.schritt == 2) {  // Anlauf nehmen, tut niemandem weh
        float f = std::min(1.f, b.t / 44.f);
        x.pos = x.von + (x.nach - x.von) * f, y.pos = y.von + (y.nach - y.von) * f;
        if (b.t < 50) return false;
        b.schritt = 3, b.t = 0;
        V2 m = (x.pos + y.pos) * .5f;
        for (auto* k : {&x, &y}) {
            k->von = k->pos, k->nach = m + norm(k->pos - m) * (.75f + k->dick);
            gefahr(GF::Bahn, k->von, m + norm(m - k->von) * .4f, 1, .7f + k->dick, b.ansage, 34, schaden + 1,
                   int(k - ge.data()));
        }
        return false;
    }
    if (b.t <= b.ansage) return false;
    float f = std::min(1.f, float(b.t - b.ansage) / 34);
    x.pos = x.von + (x.nach - x.von) * f, y.pos = y.von + (y.nach - y.von) * f;
    if (f < 1) return false;
    melde(EA::BossPrallt, (x.pos + y.pos) * .5f, 2.f);
    b.schritt = 0;
    bossSitzt(w.br.luecke[int(stufe)]);
    return true;
}
}  // namespace sim
