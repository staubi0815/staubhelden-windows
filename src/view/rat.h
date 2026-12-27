// Boss-Hinweis: sagt im Kampf immer an derselben Stelle, was gerade zu tun ist. Rot: ausweichen, Gold: der Trick, Grün: draufhauen.
// Dazu ein Pfeil auf die Stelle und ein B über jedem, der gleich springen muss. Abschaltbar unter „Erklärungen". Teil von view.cpp
bool viewRat = true;
bool viewSpringt = false;
enum class RA : uint8_t { Nichts, Weg, Trick, Drauf };
struct Rat {
    RA art = RA::Nichts;
    const char *taste = "S", *text = "";
    bool pfeil = false;
    V2 ort;
    float hoch = 2;
};
static const Color RATFARBE[4] = {{0, 0, 0, 0}, {206, 62, 66, 240}, {186, 124, 22, 240}, {46, 140, 74, 240}};
static Rat rWeg(const char* t, const char* taste = "S") { return {RA::Weg, taste, t, false, {}, 2}; }
static Rat rTrick(const char* t, const char* taste = "S") { return {RA::Trick, taste, t, false, {}, 2}; }
static Rat rDrauf(const char* t) { return {RA::Drauf, "A", t, false, {}, 2}; }
static Rat rBei(Rat r, V2 o, float hoch) { return r.pfeil = true, r.ort = o, r.hoch = hoch, r; }
static const Ding* ratDing(const Welt& w, DA a, int nr, V2 bei) {  // das nächste dieser Art auf dem Platz. nr -1: egal
    const Ding* best = nullptr;
    const V2 m = w.feldMitte(), h = w.feldHalb();
    for (auto& d : w.dinge)
        if (d.art == a && (nr < 0 || !d.nr == !nr) && fabsf(d.pos.x - m.x) < h.x + 1 && fabsf(d.pos.z - m.z) < h.z + 1 && (!best || laenge(d.pos - bei) < laenge(best->pos - bei))) best = &d;
    return best;
}
// Die Waffen der Meister, auch in den Händen von Goldritter und Klunkerkönig. was: 0 bis 2 Kette, 10 bis 12 Hammer, 20 Bumerang
static Rat ratMeister(const Welt& w, int was) {
    switch (was) {
        case 0: return rWeg("Abstand halten!");
        case 1: return rWeg("Raus aus der Bahn!");
        case 2: return rWeg("Über die Kette springen!", "B");
        case 10: return rWeg("Weg, dann über die Welle springen!", "B");
        case 11: return rWeg("Dreimal ausweichen!");
        case 12: return rWeg("Zwischen die Streifen!");
        default: return w.meister.fliegen() && w.meister.flug[0].t > 40 ? rTrick("Bumerang zurückschlagen!", "A") : rWeg("Raus aus der Bahn!");
    }
}
static Rat bossRat(const Welt& w) {
    const auto& b = w.boss;
    if (!bossDa(w) || w.wahlZeit || w.gewonnen || w.verloren || w.wellenPause > 0 || b.teil[0] < 0) return {};
    if (b.z == BZ::Auftritt || b.z == BZ::Wandel || (b.z == BZ::Zieht && b.art != BA::Knarz) || b.z == BZ::Befreit) return {};
    const V2 o = w.ge[size_t(b.vorn())].pos;
    const float kopf = 2.4f + 2.2f * w.ge[size_t(b.vorn())].dick;
    const bool an = b.z == BZ::Angriff, warnt = an && b.t < b.ansage;
    const int a = an ? b.angriff : -1;
    // Aufgaben, die über allem anderen stehen
    if (b.art == BA::Schleimkoenig && w.krone.z != KZ::Sitzt) {
        const auto& k = w.krone;
        if (k.z == KZ::Liegt) return rTrick("Krone holen!");
        if (b.z == BZ::Klau && k.z == KZ::Kopf) return k.satz > 6 && k.satz <= w.kroneSprung() ? rWeg("Schnell weg da!") : rTrick("Mit der Krone zwischen die beiden!");
    }
    if (b.art == BA::Klunkerkoenig && w.meister.panzer && b.z != BZ::Wanken)
        for (int z : {3, 2})
            for (auto& t : w.meister.torte)
                if (t.z == z) return z == 3 ? rTrick("Torte in sein Gesicht werfen!", "A") : rBei(rTrick("Torte holen!"), t.o, 1.6f);
    if (b.z == BZ::Wanken && b.art == BA::Berta && w.btSteckt()) return rBei(rDrauf("Hinten auf den Kessel hauen!"), o - w.btWand(w.berta.steckt) * 1.6f, 2.8f);
    if (b.z == BZ::Wanken && b.art == BA::Granit) {  // unten kitzeln, oben hauen
        const bool oben = std::any_of(w.granit.auf.begin(), w.granit.auf.end(), [](float u) { return u >= 1; }), kitzelt = w.granit.wurm || std::any_of(w.granit.kitzelt.begin(), w.granit.kitzelt.end(), [](int k) { return k > 0; });
        return oben ? rDrauf("Auf den Staub im Ohr hauen!") : kitzelt || w.spielerzahl() < 2 ? rBei(rTrick("Den Arm hinauflaufen!"), w.grGelenk(), 1.6f) : rBei(rTrick("Einer kitzelt den Daumen!", "Y"), w.grDaumen(), 1.8f);
    }
    if (b.z == BZ::Wanken) return rBei(rDrauf(b.art == BA::Grossmaul ? (w.gross.klemmt >= 0 ? "Einer hält, alle anderen hauen!" : "Auf den wehen Zahn hauen!") : "Jetzt draufhauen!"), o, b.art == BA::Baumriese || b.art == BA::Staubkoenig ? 3.f : kopf);
    if (b.art == BA::Baumriese) {
        for (auto& p : w.sp)
            if (p.aktiv && p.fest > 0) return w.spielerzahl() > 1 ? rBei(rTrick("Freund freihauen!", "A"), p.pos, 2.6f) : rTrick("Schnell drücken!", "A");
        if (b.teil[1] >= 0 && w.ge[size_t(b.teil[1])].lebt) return rBei(rDrauf("Auf den Arm hauen!"), w.ge[size_t(b.teil[1])].pos, 1.7f);
    }
    if (b.art == BA::Kanonengolems)
        for (auto& q : w.golem.kugel)
            if (q.z == 2) return rTrick("Kugel zurückschlagen!", "A");
    if (b.art == BA::Einsiedler && (w.krebs.arm == 1 || w.krebs.arm == 2) && !(an && (a == 3 || a == 5))) return w.krebs.arm == 1 ? rBei(rTrick("Auf den Krakenarm stellen!"), w.krebs.armOrt, 1.5f) : rTrick("Auf den Krakenarm stellen!");
    if (b.art == BA::Drache && w.drache.liegt) return rBei(rDrauf("Auf die Nase hauen!"), o, 3);
    if (b.art == BA::Staubkoenig && b.z == BZ::Luecke) {
        if (b.teil[1] >= 0 && w.ge[size_t(b.teil[1])].lebt) return rBei(rDrauf("Auf die Hand hauen!"), w.ge[size_t(b.teil[1])].pos, 2.2f);
        if (b.angriff == 0) return rBei(rDrauf("Er hustet: draufhauen!"), o, 4.2f);
    }
    if (b.puste && b.z == BZ::Luecke && !(b.art == BA::Knochenritter && !b.phase)) return rBei(rDrauf("Außer Puste: draufhauen!"), o, kopf);
    switch (b.art) {
        case BA::Schuettelbaum:
            if (a == 0 && warnt) return rWeg("Raus aus den Kreisen!");
            if (a == 1) return rWeg("Weg von ihm!");
            if (a == 2) {
                const Ding* d = ratDing(w, DA::Baum, -1, o);
                return !d ? rWeg("Raus aus der Bahn!") : b.baum >= 0 ? rWeg("Jetzt zur Seite!") : rBei(rTrick("Vor einen Baum locken!"), d->pos, 4);
            }
            if (w.baelle(BS::Gold)) return rTrick("Goldenen Apfel zurückschlagen!", "A");
            return rDrauf("Draufhauen!");
        case BA::Schleimkoenig:
            if (a == 0) return rWeg("Weg vom Schatten!");
            if (a == 1) return rWeg("Dreimal ausweichen!");
            if (a == 2) return rWeg("Raus aus dem Kreis!");
            if (a == 3) return rWeg("Raus aus der Mitte!");
            return rDrauf("Draufhauen!");
        case BA::Anklopfer: {
            if (a == 1) return rWeg("Weg von ihm!");
            if (a == 2) return rWeg("Weg vom Hammer!");
            if (a == 0) {
                if (b.offen) return rTrick("Das Tor ist auf: Platz machen!");
                if (seilJetzt(w)) return rTrick("Am Seil neben dem Tor ziehen!", "Y");
                return rDrauf("Draufhauen, dann kippt er um!");
            }
            return rDrauf("Draufhauen!");
        }
        case BA::Baumriese:
            if (a == 0) return rTrick("Weglaufen, Wurzeln zusammenlocken!");
            if (a == 1) return rWeg("Raus aus dem Streifen!");
            if (a == 2) return rWeg("Raus aus dem Kreis!");
            if (a == 3) return rWeg("Durch die goldene Lücke!");
            return rDrauf("Draufhauen!");
        case BA::Wichtelturm:
            if (a == 0) return rWeg("In die Lücken stellen!");
            if (a == 1) return rWeg("Raus aus dem Streifen!");
            if (a == 2) {
                const Ding* d = ratDing(w, DA::Eisfels, -1, o);
                return d ? rBei(rTrick("Gegen einen Eisfelsen locken!"), d->pos, 3) : rWeg("Weglaufen!");
            }
            if (a == 3) return rWeg("Raus aus der Mitte!");
            if (!w.roll.da) return rDrauf("Draufhauen!");
            return w.roll.r < RO_KLEIN + .35f ? rBei(rTrick("Schneekugel groß rollen!"), w.roll.pos, 2.6f) : rBei(rTrick("Kugel unter den Turm rollen!"), o, 4.4f);
        case BA::Brummelyeti: {
            int brennt = 0;
            for (auto& d : w.dinge) brennt += d.art == DA::Feuerschale && !d.nr;
            if (a == 0) return warnt ? rWeg("Zur Seite, er rollt!") : brennt ? rTrick("Hinter ein Feuer stellen!") : rWeg("Weglaufen!");
            if (a == 1) return rWeg(warnt ? "Raus da, er brummt!" : "Eiszapfen fallen: weg da!");
            if (a == 2) return rWeg("Weg von seinen Händen!");
            if (a == 3) return rWeg("In die Lücken stellen!");
            return b.phase && brennt < 2 ? rTrick("Feuer wieder anzünden!", "Y") : rDrauf("Draufhauen!");
        }
        case BA::Knochenritter:
            if (a == 0) return rWeg("Dreimal ausweichen!");
            if (a == 1) return rTrick("Hinter ihn laufen!");
            if (a == 2) return rWeg("Raus aus der Bahn, es kommt zurück!");
            if (a == 3) return rTrick("Auf den Kopf hauen!", "A");
            return b.phase ? rDrauf("Draufhauen!") : rTrick("Von hinten draufhauen!", "A");
        case BA::Kanonengolems:
            if (a == 0) return rWeg("Raus aus der Bahn!");
            if (a == 1) return rWeg("Weg von den Kreisen!");
            if (a == 2) return rDrauf("Turm umhauen!");
            return rDrauf("Von der Seite draufhauen!");
        case BA::Einsiedler:
            if (a == 0) return rWeg("Raus aus den Kreisen!");
            if (a == 1) return rWeg("Weg von der Schere!");
            if (a == 2) return rWeg("Raus aus der Bahn!");
            if (a == 3) return rWeg("Über die Ringe springen!", "B");
            if (a == 4) return rWeg("Zwischen die Streifen!");
            if (a == 5) return rWeg("Über den Anker springen!", "B");
            return rDrauf("Von vorn draufhauen!");
        case BA::Drache: {
            if (a == 0) {
                const DrFels* f = nullptr;
                for (auto& q : w.drache.fels)
                    if (q.z == 2 && (!f || laenge(q.o - w.drache.weht * 6 - o) < laenge(f->o - w.drache.weht * 6 - o))) f = &q;
                return f && warnt ? rBei(rWeg("Hinter einen Felsen!"), f->o, 3) : warnt ? rWeg("Zur Seite!") : Rat{};
            }
            if (a == 1) return rWeg("Gegen den Wind laufen!");
            if (a == 2 || a == 3) return rWeg("Raus aus dem Streifen!");
            if (a == 4) return rWeg("Über die Ringe springen!", "B");
            return rTrick("Nah bei einem Felsen bleiben!");
        }
        case BA::Staubkoenig:
            if (a == 0) return rWeg("Weglaufen, er zieht euch an!");
            if (a == 1) return rWeg("Raus zwischen den Händen!");
            if (a == 2) return rWeg("Weg vom Schatten!");
            if (a == 3) return rWeg("Weg von der Hand!");
            if (a == 4) return rWeg(w.koenig.wer == 0 ? "Weg vom Schleimkönig!" : w.koenig.wer == 1 ? "In die freie Bahn!" : "Durch die goldene Lücke!");
            if (a == 5) return w.koenig.lichter ? rBei(rTrick("Ins goldene Licht!"), w.koenig.licht[0], 2) : rTrick("Ins goldene Licht!");
            return rDrauf("Draufhauen!");
        case BA::Ruediger: {
            if (a == 5) {
                for (auto& p : w.sp)
                    if (p.aktiv && !p.computer && p.last >= 0) return rBei(rTrick("Melone ins Maul werfen!", "A"), o, 4);
                return rTrick(w.ruediger.hoerer == 4 ? "Trudi hüpft! Holt eine Melone!" : "Weiterhüpfen! Ein anderer holt die Melone", w.ruediger.hoerer == 4 ? "Y" : "B");
            }
            if (a == 0) return rWeg("Raus aus dem Kreis!");
            if (a == 1) return rWeg("Raus aus der Bahn!");
            if (a == 2) return rWeg("Weg von den Kreisen!");
            if (a == 3) return rWeg(b.t < b.ansage + 80 ? "Weglaufen, er zieht euch an!" : "Gleich über den Ring springen!");
            if (a == 4) return rWeg("Weg vom Schwanz!");
            return w.ruediger.ruhe <= 0 ? rTrick("Einer hüpft!", "B") : Rat{};
        }
        case BA::Knarz: {
            const auto& z = w.knarz;
            if (z.innen) {
                if (z.ruecken) return rDrauf("Umgekippt: draufhauen!");
                if (a == 3) return rWeg("Boing! Raus aus dem Kreis!");
                if (a == 4) return rWeg("Über den Zeiger springen!", "B");
                if (a == 5) return rWeg("Zwischen die Bahnen stellen!");
                return Rat{};
            }
            if (w.kzWackelt()) return rTrick(z.wurm ? "Funzel hilft: an der Kordel ziehen!" : w.spielerzahl() > 1 ? "Zwei halten gleichzeitig Y!" : "An der Kordel Y halten!", "Y");
            if (const auto& u = z.fuss[size_t(z.dran)]; u.z == KZF_STECKT) return rBei(rTrick("Auf den Fuß hauen, bis er schläft!", "A"), u.ort, 1.6f);
            if (a == 0) return rWeg("Raus aus dem Kreis!");
            if (a == 1) return rWeg("Dachziegel! Weg von den Kreisen!");
            if (a == 2) return rWeg("Tapp, tapp! Weg von den Kreisen!");
            return Rat{};
        }
        case BA::Grossmaul: {
            const auto& z = w.gross;
            if (a == 0) return z.maul == GM_AUF || b.t < 14 ? rTrick("Haaaa! Balken ins Maul!", "Y") : rWeg("Haps! Weg vom Maul!");
            if (a == 1) return rWeg("Er rollt: drüberspringen!", "B");
            if (a == 2) return rWeg("Auf die andere Hälfte!");
            if (a == 3) return rWeg("Hicks! Raus aus den Kreisen!");
            if (a == 4) return rWeg("Über den Strahl springen!", "B");
            return Rat{};
        }
        case BA::Granit:
            if (a == 0) return w.granit.gesperrt ? rWeg("Weg von der Faust!") : rTrick("Lockt die Faust aufs Moos!");
            if (a == 1) return rWeg("Über den Arm springen!", "B");
            if (a == 2) return rWeg("Er klatscht: raus aus dem Streifen!");
            if (a == 3) return rWeg("Hatschi! Weg von den Kreisen!");
            return Rat{};
        case BA::Berta: {
            const auto& z = w.berta;
            const bool hoert = z.klang >= 0 || z.zielK >= 0;
            if (a == 1) return rWeg("Brocken! Weg von den Kreisen!");
            if (a == 2) return rWeg("Sie dreht sich: Abstand halten!");
            if (a == 3) return rWeg("Karrenmaulwürfe! Zur Seite gehen!");
            for (auto& f : w.gf)
                if (a == 4 && f.lebt && f.von == b.teil[0]) return rWeg("Raus aus dem Kreis!");
            if (hoert) return rWeg("Sie hört die Glocke: weg da!");
            if (a == 0 && (z.faehrt || z.schritt > 60)) return rWeg("Raus aus der Bahn!");
            return rTrick("Glocke läuten, dann weglaufen!", "A");
        }
        case BA::Rasselina: {
            const auto& r = w.rassel;
            if (w.rkSteckt()) return rBei(r.hilft ? rTrick("Zischel zieht mit!") : rTrick("Einer lenkt ab, ein anderer rüttelt!", "Y"), r.ort, 1.6f);
            if (a == 0) return rWeg("Raus aus dem Kreis!");
            if (a == 1) return rWeg("Raus aus der Bahn!");
            if (a == 2) return rWeg("Weg von den Scheren!");
            if (a == 3) return rWeg("Tschk! Über die Ringe springen!", "B");
            if (a == 4) return rTrick("Kitzelt die Kinder!", "A");
            return Rat{};
        }
        case BA::Kettenkarl: return a < 0 ? rDrauf("Draufhauen!") : ratMeister(w, a);
        case BA::Hammerhans: return a < 0 ? rDrauf("Draufhauen!") : ratMeister(w, 10 + a);
        case BA::BumerangBert: return a < 0 && !w.meister.fliegen() ? rDrauf("Draufhauen!") : ratMeister(w, 20);
        case BA::Goldritter:
        case BA::Klunkerkoenig: {
            static const int WAS[8] = {-1, 1, 10, 12, 20, 2, -2, -3};
            if (a < 0 || a > 7) return rDrauf("Draufhauen!");
            return a == 0 ? rWeg("Dem Schwert ausweichen!") : a == 6 ? ratMeister(w, 10) : a == 7 ? rWeg("Raus aus den Kreisen!") : ratMeister(w, WAS[a]);
        }
        default: return {};
    }
}
// Gleich rollt eine Welle oder ein Zeiger über diesen Helden: so viele Takte noch. 99: nichts in Sicht
static float ratSprung(const Welt& w, int i) {
    const auto& p = w.sp[size_t(i)];
    float best = 99;
    for (auto& f : w.gf) {
        if (!f.lebt || f.freund || f.zeigt || (f.getroffen >> i & 1)) continue;
        const V2 d = p.pos - f.pos;
        const float l = laenge(d);
        if (f.form == GF::Ring && f.wirkt() && f.dauer > 0) {
            if (f.luecke > 0 && punkt(norm(d), f.nach) > cosf(f.luecke)) continue;
            if (const float r = (l - f.ring()) / std::max(.01f, (f.r - f.breit) / float(f.dauer)); l < f.r + .3f && r > -3) best = std::min(best, std::max(0.f, r));
        } else if (f.form == GF::Zeiger && l < f.r + .4f && l > .8f && !(f.loch > 0 && fabsf(l - f.loch) < 1.1f)) {
            const float a = atan2f(d.x, d.z);
            float vor = 0;
            for (int k = 0; k <= 60; k += 3) {
                if (f.t + k < f.ansage || f.t + k > f.ansage + f.dauer) continue;
                const float o = remainderf(a - f.winkel(f.t + k), 2 * PI);
                if (vor != 0 && o * vor <= 0 && fabsf(o) < .6f) { best = std::min(best, float(k)); break; }
                vor = o;
            }
        }
    }
    return best;
}
std::string viewRatNun(const Welt& w) {
    viewSpringt = false;
    for (int i = 0; i < 4; i++) viewSpringt |= w.sp[size_t(i)].aktiv && w.sp[size_t(i)].y < .1f && ratSprung(w, i) < 24;
    return bossRat(w).text;
}
static Rat ratIst;
static int ratSeit = 0;
static bool ratZeigt = false;  // andere Meldungen rücken dann tiefer
static void ratZeichen(const Welt& w) {
    static int letzter = -1;
    Rat& ist = ratIst;
    int& seit = ratSeit;
    bool ring = false;
    ratZeigt = false;
    if (!viewRat || viewRuhig || w.dauerbetrieb) return;
    if (w.spiel.art == SA::Keins && w.kampf >= 0 && !w.wahlZeit && !w.gewonnen)
        for (int i = 0; i < 4; i++) {
            const auto& p = w.sp[size_t(i)];
            if (!p.aktiv || p.computer || !viewArt[i] || p.y > .1f || (p.z != SZ::Frei && p.z != SZ::Angriff)) continue;
            const float r = ratSprung(w, i);
            if (r > 50) continue;
            ring = true;
            const Vector2 m = bildOrt({p.pos.x, 3.1f, p.pos.z}, kam);  // der Ring füllt sich. Voll und grün: jetzt!
            tastenRing({std::clamp(m.x, 90.f, 1190.f), std::clamp(m.y - 20, 236.f, 600.f)}, r < 24 ? 1.f : (50 - r) / 26, viewArt[i] == 2, r < 24 ? "Spring!" : "", int(w.takt) * 2, r >= 24, 2);
        }
    Rat r = bossRat(w);
    if (ring && r.art != RA::Nichts && r.taste[0] != 'B') r = rWeg("Über den Ring springen!", "B");
    const bool neu = strcmp(r.text, ist.text) != 0, folgt = letzter >= 0 && w.takt >= letzter && w.takt - letzter < 8;
    if (!folgt) ist = r, seit = w.takt - 20;
    else if (neu && (r.art != RA::Nichts || w.takt - seit > 24)) ist = r, seit = w.takt;
    else if (!neu) ist = r;
    letzter = w.takt;
    if (ist.art == RA::Nichts) return;
    ratZeigt = true;
    if (ist.pfeil) hinPfeil(ist.ort, ist.hoch, ist.art == RA::Weg ? Color{255, 120, 110, 255} : ist.art == RA::Trick ? GOLDGELB : Color{130, 240, 140, 255}, w.takt * 1.4f);
}
static void haken(Vector2 m, float g, Color c);
static void kreuz(Vector2 m, float g, float breit, Color c);
extern int viewAntwort;
static int ratUrteil(int& gut);
static void ratBand(const Welt& w) {  // zuletzt, damit nichts darüberliegt
    if (!ratZeigt) return;
    const Rat& ist = ratIst;
    const int seit = ratSeit;
    int arten = 0;
    for (int v : viewArt) arten |= v;
    const float zwei = ist.taste[0] != 'S' && arten == 3 ? 38.f : 0;  // zwei Arten Controller: zwei Tastenbilder
    const float g = 1 + .16f * std::max(0.f, 1 - float(w.takt - seit) / 10), gr = 32 * g, tb = MeasureTextEx(schrift, ist.text, gr, 0).x;
    const float b = tb + (92 + zwei) * g, h = 44 * g, x = 640 - b / 2, y = 118 - h / 2;
    DrawRectangleRounded({x - 4, y - 4, b + 8, h + 8}, .6f, 10, {40, 30, 62, 235});
    DrawRectangleRounded({x, y, b, h}, .6f, 10, RATFARBE[int(ist.art)]);
    if (ist.taste[0] == 'S') stickBild(x + 32 * g, 118, 15 * g, float(w.takt) / 60);
    else viewTasten(ist.taste, x + (34 + zwei / 2) * g, 118 - 16 * g, 32 * g, WHITE, 1);
    viewText(ist.text, x + (64 + zwei) * g, 118 - 17 * g, gr, WHITE);
    int gut = 0;
    if (const int t = ratUrteil(gut); t > 0) {  // so ging sein letzter Angriff aus: Haken heißt ausgewichen
        const Vector2 m{x + b + 34, 118};
        const float s = 24 * (1 + .6f * std::max(0.f, float(t - 52) / 8));
        DrawCircleV(m, s + 5, {40, 30, 62, 235}), DrawCircleV(m, s, gut > 0 ? Color{70, 196, 96, 255} : Color{246, 236, 236, 255});
        gut > 0 ? haken(m, s, WHITE) : kreuz(m, s * .42f, 8, {232, 62, 62, 255});
    }
}
