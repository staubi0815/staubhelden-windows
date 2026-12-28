// Computerspieler für Tests, Messung und als Mitspieler
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
// Rote Fläche unter den Füßen: zum nächsten sicheren Punkt laufen. Schwache Spieler merken es später oder gar nicht.
static bool gefahrBei(const Welt& w, int i, float k, V2 q, float rand) {
    const bool balken = w.gmTraegt(i) >= 0;  // Großmaul: Wer den Balken hat, muss ja gerade ins Maul
    for (auto& f : w.gf) {
        if (!f.lebt || f.freund || f.ball || f.form == GF::Zeiger) continue;
        if (balken && f.form == GF::Bahn && f.von >= 0 && float(f.ansage - f.t) > laenge(w.sp[i].pos - w.gmMund()) * 9) continue;
        uint32_t h = (f.nr * 2654435761u + i * 40503u) >> 16;
        bool merkt = h % 100 < 45 + 55 * k;
        if (f.t < (merkt ? (1 - k) * .45f : .75f) * f.ansage) continue;
        if (f.form == GF::Ring && f.wirkt() && laenge(q - f.pos) < f.ring() - .6f) continue;  // schon vorbei
        if (f.drin(q, rand)) return true;
    }
    return false;
}
static bool ausweichen(const Welt& w, int i, float k, Eingabe& e) {
    const auto& p = w.sp[i];
    auto gefaehrlich = [&](V2 q, float rand) { return gefahrBei(w, i, k, q, rand); };
    if (p.z == SZ::Frei || p.z == SZ::Luft)
        for (auto f : w.gf) {  // eine Welle läuft heran: im richtigen Moment hüpfen
            if (!f.lebt || f.freund || f.form != GF::Ring || !f.wirkt() || f.getroffen >> i & 1) continue;
            const float l = laenge(p.pos - f.pos);
            if (l > f.r || float(((f.nr * 2654435761u + i * 40503u) >> 16) % 100) >= 30 + 65 * k) continue;
            const bool noch = f.ring() < l - .55f;
            f.t += 9;
            if (!noch || f.ring() < l - .9f) continue;
            e = Eingabe{}, e.hoch = true;
            return true;
        }
    if (!gefaehrlich(p.pos, .35f)) return false;
    for (float r = .8f; r < 8; r += .8f)
        for (int a = 0; a < 16; a++) {
            float x = a * .3927f + i;
            V2 q = p.pos + V2{sinus(x), kosinus(x)} * r;
            if (!w.begehbar(q, .5f) || gefaehrlich(q, .5f)) continue;
            e = Eingabe{};
            e.weg = norm(q - p.pos), e.eilig = true;
            e.sprung = r > 2.4f && k > .4f && w.takt % 40 < 4;
            return true;
        }
    return false;
}
// Der Uhrzeiger kommt: rechtzeitig dorthin, wo die Lücke vorbeistreicht, und dort warten, bis er durch ist
static bool zumLoch(const Welt& w, int i, float k, Eingabe& e) {
    const auto& p = w.sp[i];
    for (auto& f : w.gf) {
        if (!f.lebt || f.form != GF::Zeiger || f.loch <= 0 || f.t < f.ansage * .3f) continue;
        if (float(((f.nr * 2654435761u + i * 40503u) >> 16) % 100) >= 45 + 55 * k) continue;
        V2 d = p.pos - f.pos;
        float l = laenge(d), a = arctan2(d.x, d.z), jetzt = f.winkel(f.t);
        const int vor = int(70 + 60 * k);
        float lo = jetzt, hi = jetzt;
        for (int t = 0; t <= vor; t += 10) lo = std::min(lo, f.winkel(f.t + t)), hi = std::max(hi, f.winkel(f.t + t));
        float rand = 1.f / std::max(2.f, l);
        if (a < lo - rand || a > hi + rand) continue;
        e = Eingabe{};
        if (std::fabs(l - f.loch) > .5f) e.weg = norm(d) * (l < f.loch ? 1.f : -1.f), e.eilig = true;
        if (std::fabs(a - jetzt) * l < 3 && std::fabs(l - f.loch) > LOCH && k > .5f) e.sprung = w.takt % 20 < 4;
        return true;
    }
    return false;
}
// Bälle: fliegende Äpfel im richtigen Moment zurückschlagen, liegende Kugeln von hinten zum Ziel schießen
// Steine holen, laden, zielen. Wahr: er ist beschäftigt
static bool katapultspiel(const Welt& w, int i, float k, Eingabe& e) {
    const auto& p = w.sp[i];
    if (w.kampf < 0 || p.z == SZ::Blase || p.kraft != Kr::Keine || w.wellenPause > 0) return false;
    auto naeher = [&](V2 o, auto&& zaehlt) {  // ist jemand anderes, der dafür in Frage kommt, näher dran?
        for (int s = 0; s < MAX_SPIELER; s++)
            if (s != i && w.sp[s].aktiv && w.sp[s].z != SZ::Blase && w.sp[s].schuetze < 0 && zaehlt(s) &&
                laenge(w.sp[s].pos - o) + (s < i ? 0.f : .01f) < laenge(p.pos - o))
                return true;
        return false;
    };
    auto alle = [](int) { return true; };
    auto ohneStein = [&](int s) { return !w.sp[s].stein; };
    for (auto& d : w.dinge)  // das Seil am Tor
        if (d.art == DA::Seil && !d.nr && w.seilFrei(d) && !(w.zielFest() && w.zielLaesst(i)) && !naeher(d.pos, alle) && w.boss.zahl * 37 % 100 < 30 + 60 * k) {
            if (w.dingBei(i) >= 0 && w.dinge[w.dingBei(i)].art == DA::Seil)
                e.sprung = p.oeffnet >= 0 || w.takt % 2;
            else
                e.weg = norm(d.pos - p.pos);
            return true;
        }
    const bool spiel = w.spiel.art == SA::Katapult;
    if (p.schuetze >= 0) {
        const auto& d = w.dinge[p.schuetze];
        const V2 z = w.katapultZiel(d);
        const Gegner* hin = nullptr;
        for (auto& g : w.ge)  // wer am nächsten am Tor ist
            if (g.lebt && g.z != GZ::Entsteht && (g.art == Art::Wagen || g.art == Art::Teil || (!spiel && !steht(g.art))) && (!hin || g.pos.x < hin->pos.x)) hin = &g;
        e.sprung = true;
        if (!hin) {
            e.sprung = d.spannt < 50;
            return true;
        }
        const float vor = hin->art == Art::Wagen && hin->z == GZ::Laeuft && hin->frist <= 0 ? hin->von.x * .75f : 0;
        const V2 ab{hin->pos.x - vor - z.x, hin->pos.z - z.z};
        const float genau = .8f + (1 - k) * 2.2f;
        if (laenge(ab) > .3f) e.weg = norm(ab) * std::min(1.f, laenge(ab) * .5f + .1f) * (.5f + .5f * k);
        if (laenge(ab) < genau && d.spannt > 20 + int(50 * (1 - k))) e.sprung = false;
        return true;
    }
    int nahe = 0;
    for (auto& g : w.ge) nahe += g.lebt && !steht(g.art) && g.z != GZ::Entsteht && !g.flach && abstand(g, p.pos) < 3;
    const Ding *leer = nullptr, *voll = nullptr, *haufen = nullptr;
    int leere = 0, traeger = 0;
    auto naechst = [&](const Ding*& b, const Ding& d) {
        if (!b || laenge(d.pos - p.pos) < laenge(b->pos - p.pos)) b = &d;
    };
    for (auto& d : w.dinge) {
        if ((d.art != DA::Katapult && d.art != DA::Steine) || !w.katapultHier(d)) continue;
        if (d.art == DA::Steine && d.nr > 0) naechst(haufen, d);
        if (d.art == DA::Katapult && !d.nr) leere++, naechst(leer, d);
        if (d.art == DA::Katapult && d.nr && d.wer < 0 && !naeher(d.pos, ohneStein)) naechst(voll, d);
    }
    for (auto& q : w.sp) traeger += q.aktiv && q.stein;
    auto benutze = [&](const Ding& d) {
        const int b = w.dingBei(i);
        if (b >= 0 && &w.dinge[b] == &d)
            e.sprung = p.oeffnet >= 0 || w.takt % 2;
        else
            e.weg = norm(d.pos - p.pos);
        return true;
    };
    if (p.stein) {
        if (leer) return benutze(*leer);
        e.angriff = w.takt % 20 < 3;  // schon alles geladen: dann wird er geworfen
        return true;
    }
    if (spiel && w.spiel.wurf <= 0 && !w.rammwagen() && w.gegnerzahl()) return false;  // nur noch aufräumen
    // Für einen einzelnen Gegner lohnt sich kein Katapult, der weicht nur aus
    if (nahe || (!spiel && !w.bossKampf() && w.gegnerzahl() < 2)) return false;
    bool lohnt = false;
    for (auto& g : w.ge)
        lohnt |= g.lebt && (g.art == Art::Wagen || (g.art == Art::Teil && !w.boss.luft) || (!spiel && !steht(g.art))) && voll;
    if (voll && lohnt) {
        if (laenge(voll->pos - p.pos) < KAT_R - .3f)
            e.sprung = w.takt % 4 < 2;
        else
            e.weg = norm(voll->pos - p.pos);
        return true;
    }
    if (haufen && leere > traeger && !naeher(haufen->pos, ohneStein)) return benutze(*haufen);
    if (spiel)  // sonst zieht er bei einem Freund mit
        for (auto& d : w.dinge)
            if (d.art == DA::Katapult && d.wer >= 0 && d.wer != i && w.katapultHier(d) && (d.hilfT <= 0 || d.hilft == i) && laenge(d.pos - p.pos) < 9 && int((w.takt / 90 + i) % 10) < int(10 * k)) {
                if (laenge(d.pos - p.pos) < KAT_R - .3f)
                    e.sprung = true;
                else
                    e.weg = norm(d.pos - p.pos);
                return true;
            }
    return false;
}
static bool ballspiel(const Welt& w, int i, float k, Eingabe& e) {
    const auto& p = w.sp[i];
    if (p.z == SZ::Blase) return false;
    const bool nahkampf = p.held == Held::Ritter || p.held == Held::Schnitzer;
    auto naeher = [&](V2 o) {  // ist jemand anderes näher dran?
        for (int s = 0; s < MAX_SPIELER; s++)
            if (s != i && w.sp[s].aktiv && w.sp[s].z != SZ::Blase &&
                laenge(w.sp[s].pos - o) + (s < i ? 0.f : .01f) < laenge(p.pos - o))
                return true;
        return false;
    };
    int z = -1, rest = 1 << 20;
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& q = w.ge[g];
        if (!q.lebt || q.art != Art::Ball || (q.sorte != BS::Apfel && q.sorte != BS::Riesig) || q.z != GZ::Ansage)
            continue;
        if (q.dauer - q.t < rest && !naeher(q.nach)) rest = q.dauer - q.t, z = g;
    }
    if (z >= 0) {
        const auto& q = w.ge[z];
        const V2 dort = q.nach + norm(q.nach - q.von) * .3f, d = q.pos - p.pos;
        if (laenge(dort - p.pos) > .45f) e.weg = norm(dort - p.pos);
        e.ziel = norm(d);
        // je besser, desto öfter trifft er den Augenblick
        const bool klappt = float(((uint32_t(q.zahl) * 2654435761u + i * 40503u) >> 16) % 100) < 45 + 55 * k;
        if (laenge(d) < (nahkampf ? 2.1f : 4.5f) && q.t > 14 && klappt && (w.stufe == Stufe::Leicht || q.dauer - q.t <= w.apfelHaengt() + 8)) e.angriff = w.takt % 6 < 3;
        return true;
    }
    if (w.spiel.art == SA::Tennis) {  // verteilt auf die nächsten Würfe warten
        int nr = 0;
        for (int s = 0; s < i; s++) nr += w.sp[s].aktiv;
        const V2 m = w.feldMitte() + V2{(nr - (w.spielerzahl() - 1) * .5f) * 3.6f, 1.5f};
        if (w.gegnerzahl() > 0) return false;  // erst die Störer
        if (laenge(m - p.pos) > .8f) e.weg = norm(m - p.pos);
        return true;
    }
    for (auto& g : w.ge)  // wer bedrängt wird, wehrt sich erst
        if (g.lebt && !steht(g.art) && g.z != GZ::Entsteht && !g.flach && !g.gekickt && w.spiel.art != SA::Keins &&
            abstand(g, p.pos) < 4)
            return false;
    // liegende Kugel. Wer schon zu ihr unterwegs ist, behält sie. Stehen zwei dicht an ihr, nimmt sie immer derselbe
    auto weg = [&](int s, V2 o) {
        const auto& q = w.sp[size_t(s)];
        const V2 d = o - q.pos;
        const float l = laenge(d), v = laenge(q.gleit);
        return l < 3.2f ? 2.4f : l - (v > .5f ? .8f * std::max(0.f, punkt(q.gleit, d) / (v * l)) : 0.f);
    };
    auto vergeben = [&](V2 o) {
        for (int s = 0; s < MAX_SPIELER; s++)
            if (s != i && w.sp[size_t(s)].aktiv && w.sp[size_t(s)].z != SZ::Blase && weg(s, o) + (s < i ? 0.f : .01f) < weg(i, o)) return true;
        return false;
    };
    float best = 1e9f;
    V2 hin;
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& q = w.ge[g];
        if (!q.lebt || q.art != Art::Ball || q.z == GZ::Ansage || laenge(q.schub) > 2.5f || vergeben(q.pos)) continue;
        V2 ziel = w.feldMitte();
        if (q.sorte == BS::Gold) {
            if (!w.bossKampf() || w.boss.luft || w.boss.z == BZ::Wandel || w.boss.z == BZ::Zieht ||
                w.boss.z == BZ::Auftritt || (w.zielFest() && (w.aufgabe() != ZS::Apfel || w.zielLaesst(i))))
                continue;
            ziel = w.ge[w.boss.vorn()].pos;
        } else {
            float nah = 1e9f;
            for (auto& d : w.dinge)
                if (d.art == DA::Brunnen && w.begehbar(d.pos) && laenge(d.pos - q.pos) < nah)
                    nah = laenge(d.pos - q.pos), ziel = d.pos;
        }
        const float s = weg(i, q.pos) - (q.sorte == BS::Gold ? 3 : 0);
        if (s < best) best = s, z = g, hin = ziel;
    }
    if (z < 0) {
        if (w.spiel.art != SA::Billard || w.gegnerzahl() > 0) return false;
        // alle Kugeln haben jemanden: der nächsten entgegengehen, aber Platz lassen
        for (auto& q : w.ge)
            if (q.lebt && q.art == Art::Ball && laenge(q.pos - p.pos) < best) best = laenge(q.pos - p.pos), hin = q.pos;
        if (best < 1e8f && best > 4) e.weg = norm(hin - p.pos) * .8f;
        return true;
    }
    if (best > 9 && w.spiel.art == SA::Keins && !w.zielFest()) return false;
    const auto& q = w.ge[z];
    const float r = BALL_R[int(q.sorte)] + 1.f;
    V2 zu = norm(hin - q.pos), dort = q.pos - zu * r;
    float gut = -9;
    for (int n = 0; n < 16; n++) {  // ist hinter der Kugel kein Platz, dann von der nächstbesten Seite
        const V2 s{sinus(n * .3927f), kosinus(n * .3927f)}, o = q.pos - s * r;
        bool frei = w.begehbar(o, .5f);
        for (auto& f : w.dinge)
            frei &= (f.art != DA::Brunnen && f.art != DA::Bande) || laenge(f.pos - o) > DING_R + .8f;
        if (const float wert = punkt(s, norm(hin - q.pos)); frei && wert > gut) gut = wert, zu = s, dort = o;
    }
    if (gut > .9f) zu = norm(hin - q.pos), dort = q.pos - zu * r;
    const V2 d = dort - p.pos;
    const V2 b = q.pos - p.pos;
    V2 innen = q.pos;
    w.imFeld(innen, BALL_RAND - .3f);
    if (laenge(innen - q.pos) > .05f && w.takt / 60 % 8) {  // kullert gleich vom Rand weg: Platz machen
        if (laenge(b) < 3) e.weg = norm(b) * -.6f;
        return true;
    }
    if (laenge(d) > .4f && !(laenge(b) < r + .6f && punkt(norm(b), zu) > .93f)) {
        // nicht durch die Kugel hindurch, sondern in weichem Bogen um sie herum, notfalls auch einmal andersherum
        const float l = std::max(.01f, laenge(b));
        const V2 quer{b.z / l, -b.x / l}, ab = norm(d);
        const bool anders = w.takt / 150 % 3 == 2 && laenge(d) > .9f;
        const float bogen = std::clamp((r + 1.2f - l) / .5f, 0.f, 1.f) * std::clamp((.93f - punkt(b, zu) / l) / .3f, 0.f, 1.f) * (anders ? 1.f : std::clamp((punkt(b, ab) / l - .1f) / .4f, 0.f, 1.f));
        float seite = punkt(quer, ab);
        if (std::fabs(seite) < .35f) seite = punkt(quer, p.blick);  // einmal entschieden, dabei bleiben
        const V2 herum = quer * ((anders ? i % 2 == 0 : seite >= 0) ? 1.f : -1.f) - b * (l < r ? .35f / l : 0.f);
        e.weg = norm(ab * (1 - bogen) + herum * bogen);
        return true;
    }
    e.ziel = zu;
    e.weg = zu * .2f;
    e.angriff = w.takt % 10 < 4 && float((uint32_t(w.takt / 24) * 7919u + i * 104729u) % 100) < 12 + 60 * k;
    return true;
}
// Unterwegs im Level: beim Menschen bleiben und helfen. Sind nur Computer dabei, gehen sie den Weg selbst.
static Eingabe laufen(const Welt& w, int i) {
    Eingabe e;
    const auto& p = w.sp[i];
    auto weit = [&](V2 q) { return laenge(q - p.pos); };
    const int blatt = w.blattBei(p.pos);
    auto hin = [&](V2 q, float nah) {
        if (blatt >= 0 && !w.plan.blatt[size_t(blatt)].bluete) nah = .3f;  // hier bleibt keiner stehen
        if (p.z != SZ::Luft && weit(q) <= nah) return;
        if (w.irrWeg(i, q, e) || w.teichWeg(i, q, e)) return;
        if (weit(q) <= nah) return;
        e.weg = norm(w.wegZu(p.pos, q) - p.pos);
        if (!w.plan.treibsand.empty()) {
            bool geht;
            w.trocken(p.pos, q, geht), e.taucht = !geht;
        }
    };
    int mensch = -1;
    float md = 1e9f, spread = 0;
    for (int s = 0; s < MAX_SPIELER; s++) {
        if (s == i || !w.sp[s].aktiv) continue;
        spread = std::max(spread, weit(w.sp[s].pos));
        if (!w.sp[s].computer && weit(w.sp[s].pos) < md) md = weit(w.sp[s].pos), mensch = s;
    }
    int blase = -1;  // steckt jemand fest, geht das allem anderen vor, egal wie weit er weg ist
    for (int s = 0; s < MAX_SPIELER; s++)
        if (s != i && w.sp[s].aktiv && w.sp[s].z == SZ::Blase &&
            (blase < 0 || weit(w.sp[s].pos) < weit(w.sp[blase].pos)))
            blase = s;
    if (blase >= 0) return hin(w.sp[blase].pos, .9f), e;
    for (auto& s : w.stuecke)
        if (s.lebt && s.fuer == i && s.t > 40 && s.t < STUECK_WARTET && weit(s.pos) < 9) {
            hin(s.pos, .3f);
            return e;
        }
    if (!w.torOffen && w.oasenDa()) {  // zur nächsten Oase, ob sie echt ist, wissen sie auch nicht. Mit einem Menschen dabei sucht der
        const Ding* o = nullptr;
        for (auto& d : w.dinge)
            if (d.art == DA::Oase && !d.fertig && (!o || weit(d.pos) < weit(o->pos))) o = &d;
        if (o && weit(o->pos) < 30 && mensch < 0) return hin(o->pos, .5f), e;
    }
    if (!w.torOffen) {  // jeder auf eine Klangplatte, auf der noch niemand steht
        int nr = 0;
        const Ding* frei = nullptr;
        for (auto& d : w.dinge) {
            if (d.art != DA::Platte || nr++ >= w.platten()) continue;
            if (d.wer == i) return hin(d.pos, .5f), e;
            bool besetzt = d.wer >= 0;
            for (int s = 0; s < i; s++)  // wer weiter vorn in der Liste steht und näher ist, hat Vorrang
                besetzt |= w.sp[s].aktiv && laenge(w.sp[s].pos - d.pos) < std::min(3.f, weit(d.pos));
            if (!besetzt && weit(d.pos) < 14 && (!frei || weit(d.pos) < weit(frei->pos))) frei = &d;
        }
        if (frei && (mensch < 0 || laenge(w.sp[mensch].pos - frei->pos) < 9)) return hin(frei->pos, .4f), e;
    }
    for (auto& d : w.dinge) {
        if (d.fertig || !w.beimKarren(d.pos)) continue;
        if (((d.art == DA::Saft && p.leben < p.maxLeben) || (d.art == DA::Keks && p.energie < 50)) && weit(d.pos) < 9 &&
            w.begehbar(d.pos) && (mensch < 0 || md < 8))
            return hin(d.pos, .2f), e;
        if (((d.art == DA::Haufen && weit(d.pos) < 3.6f) || (d.art == DA::Baum && weit(d.pos) < 7.5f)) &&
            (mensch < 0 || md < 9) && w.begehbar(d.pos)) {
            hin(d.pos, .6f);
            e.weg = e.weg * (weit(d.pos) < 1.7f ? .3f : 1.f);
            e.angriff = w.takt % 12 < 4 && (p.held != Held::Schnitzer || weit(d.pos) < 1.7f);
            return e;
        }
        if (mensch < 0 && w.kampf < 0 && w.begehbar(d.pos) &&
            ((d.art == DA::Bewohner && weit(d.pos) < 17) ||
             ((d.art == DA::Blume || d.art == DA::Wimpel || d.art == DA::Brett || d.art == DA::Muetze ||
               d.art == DA::Flocke) &&
              weit(d.pos) < 6)))
            return hin(d.pos, .5f), e;
        bool lampe = d.art == DA::Laterne && d.platz < 0;
        if (mensch < 0 && (lampe || d.art == DA::Truhe || d.art == DA::Goldtruhe) && weit(d.pos) < (lampe ? 7 : 11) &&
            w.begehbar(d.pos) && (w.dingBei(i) >= 0 || w.gerade(p.pos, d.pos))) {  // nicht durch die Wand
            if (w.dingBei(i) >= 0)
                e.sprung = p.oeffnet >= 0 || w.takt % 8 < 4;
            else
                hin(d.pos, 1.5f);
            return e;
        }
    }
    // Herzen aus Krügen hebt ein Helfer nur auf, wenn kein Mensch sie braucht. Zerschlagen dürfen die Menschen selbst
    bool braucht = false;
    for (auto& q : w.sp) braucht |= q.aktiv && !q.computer && q.leben < q.maxLeben;
    for (auto& h : w.ha)
        if (h.lebt && h.t > 20 && h.fund != Fund::Nichts && weit(h.pos) < 7 && w.begehbar(h.pos, .1f) && (mensch < 0 || md < 8) &&
            (h.fund == Fund::Herz ? p.leben < p.maxLeben && !braucht : p.energie < 70))
            return hin(h.pos, .2f), e;
    if (mensch < 0 && w.kampf < 0)
        for (auto& d : w.dinge)
            if (d.art == DA::Bruch && !d.fertig && d.wer >= 0 && weit(d.pos) < 4.5f && w.beimKarren(d.pos) && w.begehbar(d.pos, .1f)) {  // hinter einer geschlossenen Wand nicht
                hin(d.pos, .6f);
                e.weg = e.weg * (weit(d.pos) < 1.5f ? .3f : 1.f);
                e.angriff = w.takt % 12 < 4 && (p.held != Held::Schnitzer || weit(d.pos) < 1.6f);  // beim Trommeln steht er, also erst hin
                return e;
            }
    if (w.karren.da) {  // Staub vor dem Karren wegfegen, sonst nebenher laufen und schieben
        const Ding* im = nullptr;
        if (w.karren.halt == KH::Staub)
            for (auto& d : w.dinge)
                if (d.art == DA::Haufen && !d.fertig &&
                    (!im || laenge(d.pos - w.karren.pos) < laenge(im->pos - w.karren.pos)))
                    im = &d;
        if (im && (mensch < 0 || laenge(w.sp[mensch].pos - im->pos) < 9)) {
            hin(im->pos, 1.6f);
            e.angriff = weit(im->pos) < 2.4f && w.takt % 12 < 4;
            if (weit(im->pos) < 1.8f) e.weg = norm(im->pos - p.pos) * .3f;
            return e;
        }
        if (mensch < 0) {
            V2 b = w.karren.blick;
            hin(w.karren.pos - b * (i / 2 * 1.2f) + V2{b.z, -b.x} * (i % 2 ? 1.8f : -1.8f), .5f);
            return e;
        }
    }
    if (mensch < 0 && w.gesammelt < w.plan.mindestens && w.wegNr + 1 >= int(w.plan.weg.size())) {  // noch einmal zurück
        if (auto* wen = w.fehlender()) return hin(wen->pos, .5f), e;
    }
    if (mensch >= 0)
        hin(w.sp[mensch].pos, 2.6f + i * .4f);
    else if (!w.plan.weg.empty()) {
        int nr = std::min(w.wegNr, int(w.plan.weg.size()) - 1);
        // vor dem verschlossenen Tor warten, auch wer noch einmal weit zurückgelaufen ist
        auto fuehrtHin = [&](V2 q) {
            bool geht;
            w.trocken(p.pos, q, geht);
            return geht || laenge(w.wegZu(p.pos, q) - q) > .01f;  // auch durch den Treibsand
        };
        while (nr > 0 && !w.torOffen && !fuehrtHin(w.plan.weg[size_t(nr)])) nr--;
        const V2 z = w.plan.weg[size_t(nr)];
        // vorn warten, bis alle da sind, aber nicht auf einem Blatt oder Schäfchen
        float hinten = 0;
        for (auto& q : w.sp)
            if (q.aktiv) hinten = std::max(hinten, laenge(q.pos - z));
        V2 da = z + V2{(i - 1.5f) * .5f, (i % 2) * .8f - .4f};
        if (!fuehrtHin(da)) da = z;  // neben dem Wegpunkt ist schon das geschlossene Tor
        if (spread < 11 || (!w.plan.blatt.empty() && w.plan.uferBei(p.pos) < 0) || hinten < weit(z) + 4) hin(da, .4f);
    }
    return e;
}
static Eingabe spieler(const Welt& w, int i, float k) {
    Eingabe e;
    const auto& p = w.sp[i];
    if (!p.aktiv) return e;
    if (w.wahlZeit > 0) {  // sucht sich nach kurzem Überlegen irgendetwas aus
        int will = w.plan.arena ? std::max(0, w.pfadRat(i)) : (w.takt / 600 + w.welle * 7 + i * 5 + w.besiegt) % 3;
        if (w.wahlZeit % 20 < 10 && p.zeiger != will) e.kreuz = 2;
        e.ok = p.zeiger == will && w.wahlZeit % 20 >= 10;
        return e;
    }
    const V2 mitte = w.level && w.kampf < 0 ? p.pos : w.feldMitte();
    uint32_t r = uint32_t(w.takt / 12 * 7919 + i * 104729 + 13);
    r ^= r << 13;
    r ^= r >> 17;
    r ^= r << 5;
    float zf = float(r % 1000) / 1000.f;
    for (int s = 0; s < MAX_SPIELER; s++)
        if (s != i && w.sp[s].aktiv && (w.sp[s].z == SZ::Blase) != (p.z == SZ::Blase) && zf < .4f + k * .6f && !(w.gaLaeuft() && p.z != SZ::Blase)) {  // im Labyrinth sucht gaComputer den Weg
            // unterwegs auch um die Ecke, aus einer Nische geht es nicht geradeaus
            e.weg = norm((w.level && w.kampf < 0 ? w.wegZu(p.pos, w.sp[s].pos) : w.sp[s].pos) - p.pos);
            if (p.z != SZ::Blase && w.rettbar(i) == s) {  // hingehen und Y halten
                if (p.z != SZ::Luft || laenge(w.sp[s].pos - p.pos) < .6f) e.weg = {};  // auf einem Hüpfpilz hinunter, in der Luft rettet niemand
                e.sprung = p.rettet >= 0 || w.takt % 8 < 4;
                return e;
            }
            if (p.z == SZ::Blase || laenge(w.sp[s].pos - p.pos) < 9) return e;
        }
    if (p.rettet >= 0) {  // angefangenes Befreien zu Ende bringen
        e.sprung = true;
        return e;
    }
    if (p.fest > 0) {  // losschlagen
        e.angriff = zf < .4f + k * .6f && w.takt % 10 < 5;
        return e;
    }
    // Superkraft holen und benutzen
    if (w.kugel.lebt && w.kugel.t > 40 && w.wellenPause <= 0 && p.z != SZ::Blase && w.darfKugel(i) &&
        !(w.kugel.t < 120 && zf > k)) {
        bool naeher = false;
        for (int s = 0; s < MAX_SPIELER; s++)
            naeher |= s != i && w.sp[s].computer && w.darfKugel(s) &&
                      laenge(w.sp[s].pos - w.kugel.pos) + (s < i ? 0.f : .01f) < laenge(p.pos - w.kugel.pos);
        if (!naeher) {
            if (!ausweichen(w, i, k, e)) e.weg = norm(w.kugel.pos - p.pos);
            return e;
        }
    }
    if (p.kraft == Kr::Stern && p.z == SZ::Frei) {  // unverwundbar: mitten hinein
        int z = -1;
        for (int g = 0; g < MAX_GEGNER; g++) {
            auto& q = w.ge[g];
            if (q.lebt && q.z != GZ::Entsteht && !steht(q.art) && !q.flach && !q.gekickt && !fliegt(q) &&
                q.blitz <= 0 && q.z != GZ::Schlaeft && (z < 0 || abstand(q, p.pos) < abstand(w.ge[z], p.pos)))
                z = g;
        }
        if (z >= 0) return e.weg = norm(w.ge[z].pos - p.pos), e;
    }
    if (p.kraft == Kr::Riese && p.z != SZ::Blase) {
        if (ausweichen(w, i, k, e)) return e.sprung = false, e;
        int z = -1;
        float best = 1e9f;
        for (int g = 0; g < MAX_GEGNER; g++) {
            auto& q = w.ge[g];
            if (!q.lebt || q.z == GZ::Entsteht || q.z == GZ::Schlaeft || q.flach ||
                (steht(q.art) && q.art != Art::Berg && q.art != Art::Wagen))
                continue;
            float d = abstand(q, p.pos) - (q.art == Art::Berg || q.riese || q.art == Art::Teil ? 5 : 0);
            if (q.art == Art::Berg)  // verteilen
                for (int s = 0; s < i; s++) d += w.sp[s].aktiv && laenge(w.sp[s].pos - q.pos) < 4 ? 5.f : 0.f;
            if (d < best) best = d, z = g;
        }
        if (z >= 0) {
            const float d = abstand(w.ge[z], p.pos);
            if (d > 1.6f) e.weg = norm(w.ge[z].pos - p.pos);
            e.angriff = d < 2.5f && w.takt % 10 < 5 && zf < .35f + k * .65f;
        }
        return e;
    }
    const bool wirft = w.wiTraegt(i) >= 0 && w.wiAn() == WI_PUSTA && w.boss.t < w.boss.ansage - 30;
    const bool niWeg = w.boss.art == BA::Nimbus && !w.niHolt() && !(w.wiTraegt(i) >= 0 && w.niSaugt() && w.boss.t < w.boss.ansage - 30) && gefahrBei(w, i, k, p.pos, .2f);
    const bool weg = !wirft && w.wiAn() > 0 && w.wiHaelt(i) < 0 && gefahrBei(w, i, k, p.pos, .2f);  // bei den Winden erst aus dem Roten, dann ans Band oder werfen
    if ((!weg && w.wiComputer(i, k, e)) || (!niWeg && w.niComputer(i, k, e)) || w.meisterComputer(i, k, e) || w.dracheComputer(i, k, e)) return e;
    if (p.z != SZ::Blase && p.z != SZ::Schild && (zumLoch(w, i, k, e) || ausweichen(w, i, k, e))) return e;
    if (w.juComputer(i, k, e) || w.klComputer(i, k, e) || w.koenigComputer(i, k, e)) return e;
    if (w.sturmComputer(i, k, e)) return e;
    if (w.spiel.art == SA::Keins && w.klangComputer(i, k, e)) return e;
    if (w.vzFliegt()) return w.vzComputer(i, k, e), e;
    if (w.plan.wolke && w.drachenComputer(i, k, e)) return e;
    if (w.level && w.kampf < 0 && p.z != SZ::Blase && !w.gegnerBei(p.pos, 11, true)) return w.zweiComputer(i, k, e) ? e : laufen(w, i);
    if (w.spiel.art == SA::Krake && w.wellenPause <= 0 && !w.gegnerBei(p.pos, 3.2f, true) && w.krakeComputer(i, k, e))
        return e;
    if (w.spiel.art == SA::Bruecke && w.wellenPause <= 0 && !w.gegnerBei(p.pos, 3.2f, true) &&
        w.brueckeComputer(i, k, e))
        return e;
    if (w.chorComputer(i, k, e) || w.dnComputer(i, k, e) || w.psComputer(i, k, e) || w.gkComputer(i, k, e) || w.buComputer(i, k, e) || w.tpComputer(i, k, e) || w.huComputer(i, k, e) || w.keComputer(i, k, e) || w.sxComputer(i, k, e) || w.loeweComputer(i, k, e) || w.mumieComputer(i, k, e) || w.krokoComputer(i, k, e) || w.knotenComputer(i, k, e) || w.maulwurfComputer(i, k, e) || w.nbComputer(i, k, e) || w.zpComputer(i, k, e) || w.bsComputer(i, k, e) || w.fmComputer(i, k, e)) return e;
    if (w.lichtComputer(i, k, e) || w.rollComputer(i, k, e) || w.schlachtComputer(i, k, e) ||
        w.glockenComputer(i, k, e) || w.fussComputer(i, k, e) || w.wuComputer(i, k, e) || w.dsComputer(i, k, e) || w.gwComputer(i, k, e) || w.loComputer(i, k, e) || w.mbComputer(i, k, e) || w.gaComputer(i, k, e) || w.plComputer(i, k, e) || w.flComputer(i, k, e) || w.sgComputer(i, k, e) || w.taComputer(i, k, e) || w.spComputer(i, k, e) || w.lfComputer(i, k, e) || w.sfComputer(i, k, e) || w.wlComputer(i, k, e) || w.fuComputer(i, k, e) || w.lrComputer(i, k, e) || w.eiComputer(i, k, e) || w.frComputer(i, k, e) || w.fwComputer(i, k, e) || w.zgComputer(i, k, e) || w.dfComputer(i, k, e) || w.suComputer(i, k, e) || w.teComputer(i, k, e) || w.skComputer(i, k, e) ||
        w.krComputer(i, k, e) || w.ogComputer(i, k, e) || w.hofComputer(i, k, e) || w.abComputer(i, k, e))
        return e;
    if (w.yetiComputer(i, k, e) || w.ritterComputer(i, k, e) || w.golemComputer(i, k, e) || w.einsiedlerComputer(i, k, e) || w.ruedigerComputer(i, k, e) || w.rkComputer(i, k, e) || w.kzComputer(i, k, e) || w.gmComputer(i, k, e) || w.grComputer(i, k, e) || w.btComputer(i, k, e)) return e;
    if (w.tauComputer(i, k, e) || w.kroneComputer(i, k, e) || w.zielComputer(i, k, e)) return e;
    if (katapultspiel(w, i, k, e)) return e;
    if (ballspiel(w, i, k, e)) return e;
    if (p.oeffnet >= 0) {  // angefangene Laterne zu Ende bringen
        e.sprung = true;
        return e;
    }
    if (w.dunkel() && w.wellenPause == 0) {  // Laterne anzünden: wer am nächsten ist und etwas Luft hat
        const Ding* hin = nullptr;
        bool vorrang = w.takt / 300 % 3 < 2;  // Menschen zuerst, aber nicht ewig warten, falls keiner Y hält
        for (auto& d : w.dinge) {
            if (d.art != DA::Laterne || d.platz != w.kampf || d.fertig || !w.gilt(d)) continue;
            bool naeher = false;
            for (int s = 0; s < MAX_SPIELER; s++)
                naeher |= s != i && w.sp[s].aktiv && w.sp[s].z != SZ::Blase &&
                          (vorrang || w.sp[s].computer || w.sp[s].oeffnet >= 0) &&
                          laenge(w.sp[s].pos - d.pos) + (s < i ? 0.f : .01f) < laenge(p.pos - d.pos);
            if (!naeher && (!hin || laenge(d.pos - p.pos) < laenge(hin->pos - p.pos))) hin = &d;
        }
        int eng = 0;
        for (auto& g : w.ge) eng += g.lebt && !steht(g.art) && abstand(g, p.pos) < 2.6f && g.z != GZ::Betaeubt;
        if (hin && eng <= (w.gegnerzahl() < 4 ? 1 : 0) && zf < .5f + k * .5f) {
            if (w.dingBei(i) >= 0)
                e.sprung = w.takt % 8 < 4;
            else
                e.weg = norm(hin->pos - p.pos);
            return e;
        }
    }
    if (w.amTor() && w.torHalt * 10 < w.torVoll * 7 && w.torPause < 60 && w.wellenPause == 0 && zf < .5f + k * .5f) {
        V2 t = w.plan.kampf[w.kampf].tor + V2{1.3f, 0};  // Tor flicken: wer am nächsten ist und etwas Luft hat
        bool naeher = false;
        for (int s = 0; s < MAX_SPIELER; s++)
            naeher |= s != i && w.sp[s].aktiv && w.sp[s].z != SZ::Blase &&
                      laenge(w.sp[s].pos - t) + (s < i ? 0.f : .01f) < laenge(p.pos - t);
        if (!naeher && laenge(t - p.pos) < (w.spielerzahl() > 1 ? 14 : 8)) {
            if (w.dingBei(i) >= 0)
                e.sprung = w.takt % 8 < 4;
            else
                e.weg = norm(t - p.pos);
            return e;
        }
    }
    if (w.fahnenZahl() && w.wellenPause == 0) {  // Fahne tragen, oder holen, wenn gerade Luft ist
        const auto& platz = w.plan.kampf[w.kampf];
        const bool vorrang = w.takt / 300 % 3 < 2;  // Menschen zuerst, aber nicht ewig warten
        if (w.traegt(i) >= 0) {
            e.weg = norm(platz.heim - p.pos);
            return e;
        }
        int eng = 0, hin = -1, traeger = 0;
        for (auto& g : w.ge) eng += g.lebt && !steht(g.art) && abstand(g, p.pos) < 2.4f && g.z != GZ::Betaeubt;
        for (int f = 0; f < w.fahnenZahl(); f++) {
            auto& q = w.fahnen[f];
            const bool klemmt = q.z == FZ::Held && q.steht > FAHNE_STEHT;  // der Träger geht nicht heim
            traeger += q.z == FZ::Held && !klemmt;
            if ((q.z != FZ::Lager && q.z != FZ::Liegt && !klemmt) || w.fahneRuhe[i] > 0) continue;
            bool naeher = false;
            for (int s = 0; s < MAX_SPIELER; s++)
                naeher |= s != i && w.sp[s].aktiv && w.sp[s].z != SZ::Blase && w.traegt(s) < 0 &&
                          (vorrang || w.sp[s].computer) &&
                          laenge(w.sp[s].pos - q.pos) + (s < i ? 0.f : .01f) < laenge(p.pos - q.pos);
            if (!naeher && (hin < 0 || laenge(q.pos - p.pos) < laenge(w.fahnen[hin].pos - p.pos))) hin = f;
        }
        // je länger es dauert, desto mutiger
        if (hin >= 0 && eng <= (w.spielerzahl() > 1 ? 1 : 2) + w.fahnenZeit / (60 * TAKT) &&
            traeger * 2 < std::max(2, w.spielerzahl()) && zf < .45f + k * .5f) {
            e.weg = norm(w.fahnen[hin].pos - p.pos);
            return e;
        }
    }
    bool ritter = p.held == Held::Ritter, magier = p.held == Held::Magier, tamo = p.held == Held::Schnitzer, klapper = p.held == Held::Klapper;
    if (tamo && k > .25f && !w.ruhig()) {  // erst Donner, dann Kraft daneben. Ist jemand angeschlagen, das Herz
        bool weh = false, da[3] = {};
        for (auto& q : w.sp) weh |= q.aktiv && q.z != SZ::Blase && q.leben * 10 <= q.maxLeben * 6 && laenge(q.pos - p.pos) < 8;
        for (auto& q : w.pf)
            if (q.lebt && q.besitzer == i && laenge(q.pos - p.pos) < w.w.k.pfahl_weit) da[q.sorte] = true;
        const int will = weh && p.herzVorrat > 1 ? HERZ : !da[DONNER] || w.spielerzahl() < 2 ? DONNER : !da[KRAFT] ? KRAFT : p.wahl == HERZ ? DONNER : p.wahl;
        if (p.wahl != will && w.takt % 12 < 3) e.kreuz = 2;
    }
    // Neben einem Menschen (Arena): in seiner Nähe bleiben, aber auf andere losgehen als er und die anderen Freunde
    const int chef = w.begleitet(i);
    int seiner = -1;
    if (chef >= 0) {
        const auto& c = w.sp[size_t(chef)];
        float nah = 4.5f;
        for (int g = 0; g < MAX_GEGNER; g++)
            if (const auto& q = w.ge[size_t(g)]; q.lebt && !steht(q.art) && !dahin(q))
                if (const float d = abstand(q, c.pos) - punkt(norm(q.pos - c.pos), c.blick); d < nah) nah = d, seiner = g;
        if (c.anvisiert >= 0) seiner = c.anvisiert;
    }
    // Ziel: das nächste, wer besser spielt, nimmt vorbereitete Gegner zuerst
    int z = -1;
    float best = 1e9f, weit = 0;
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& q = w.ge[g];
        if (!q.lebt || q.z == GZ::Entsteht || q.z == GZ::Schlaeft || q.art == Art::Haufen || q.art == Art::Ball ||
            q.flach || q.gekickt || dahin(q))
            continue;
        if (w.level && w.kampf < 0 && !w.gerade(p.pos, q.pos)) continue;  // steht hinter der Hecke
        const bool panzer = w.panzerDa(), dran = panzer && w.zielTeil(g);
        if (panzer && ((q.art == Art::Teil && !dran) || (q.art == Art::Wurzel && w.aufgabe() == ZS::Wurzel))) continue;  // da prallt alles ab
        if (dran && w.boss.panzer.ast[size_t(g == w.boss.teil[2])] * 2 <= w.astHerzen() && w.zielLaesst(i)) continue;   // den Rest darf ein Mensch
        if (dran && w.stkRest(g) && w.zielLaesst(i)) continue;
        float d = abstand(q, p.pos), s = d + (q.art == Art::Baum ? 5 : 0);
        if (dran || (w.hatZiel() && w.boss.z == BZ::Wanken && q.art == Art::Teil)) s -= 7;  // jetzt alle drauf
        if (k > .4f &&
            ((ritter && (q.eis > 0 || q.brand > 0)) || (p.held == Held::Schuetze && (q.eis > 0 || q.netz > 0))))
            s -= 2.f * k;
        s -= q.dieb == 4 ? -6.f : q.dieb * 3.f;  // den Kuchendieb zuerst, wer flieht, darf laufen
        if (q.art == Art::Kipp) s += kippLiegt(q) ? -2.f * k : 4.f;  // im Stehen lohnt es sich nicht
        if (loeweSitzt(q)) s += 40;  // prallt alles ab
        if (w.starkSchild(q)) s += 3.f * k;
        if (q.art == Art::Hagelritter) s += imPanzer(q) ? 6.f * k : -4.f * k;  // ohne Panzer gleich drauf
        if (q.art == Art::Papierdrache) s += drachenHaengt(q) ? -5.f * k : 9.f;  // oben trifft ihn keiner
        if (q.art == Art::Kessel) s -= 3.f * k;  // erst die Quelle
        if (q.art == Art::Schuetz || q.art == Art::Schatz) s -= 2.f * k;
        if (q.art == Art::Trommelmaus) s += q.bange ? 3.f : -4.f * k;
        if (hatDeckel(q.art) && !ungedeckt(q) && punkt(norm(p.pos - q.pos), q.blick) > .2f) s += 2.5f * k;
        if (chef >= 0) {
            s += .5f * std::max(0.f, laenge(q.pos - w.sp[size_t(chef)].pos) - 5) + (g == seiner ? 5.f : 0) + (q.gross || riesig(q.art) ? 3.f : 0);
            for (int k = 0; k < MAX_SPIELER; k++)
                if (k != i && w.sp[size_t(k)].aktiv && w.sp[size_t(k)].computer && abstand(q, w.sp[size_t(k)].pos) < d - .5f) s += 1.5f;
        }
        if (s < best) best = s, z = g, weit = d;
    }
    bool gefahr = false;
    V2 von;
    for (auto& g : w.ge)
        if (g.lebt && g.z == GZ::Ansage && g.eis <= 0 && g.art != Art::Zauberer && !g.gekickt && !g.trug && g.art != Art::Schatz &&
            laenge(g.pos - p.pos) < 2.4f && g.t > g.dauer - 16)
            gefahr = true, von = g.pos;
    for (auto& s : w.gs)
        if (s.lebt && s.art == GA::Feind && laenge(s.pos - p.pos) < 2.f) gefahr = true, von = s.pos;
    int dicht = 0, nahe = 0;
    for (auto& g : w.ge)
        if (g.lebt && g.z != GZ::Entsteht && !steht(g.art) && !g.flach) {
            int zaehlt = g.art == Art::Teil ? 3 : 1;  // gegen einen Boss lohnt sich alles
            dicht += abstand(g, p.pos) < 2.8f, nahe += abstand(g, p.pos) < (ritter || tamo ? 3.2f : klapper ? 6.f : 8.f) ? zaehlt : 0;
        }
    if (p.z == SZ::Kegeln) {  // von einem zum nächsten, die gerade erst umfielen lässt er aus
        float bq = 1e9f;
        for (int g = 0; g < MAX_GEGNER; g++)
            if (const auto& q = w.ge[g]; q.lebt && q.z != GZ::Entsteht && q.z != GZ::Schlaeft && !steht(q.art) && !q.flach && !(p.gestossen >> g & 1))
                if (const float d = laenge(q.pos - p.pos) - 2 * punkt(norm(q.pos - p.pos), p.rolle); d < bq) bq = d, e.weg = norm(q.pos - p.pos);
        if (bq > 1e8f) e.weg = norm(mitte - p.pos);
        if (zf > .35f + k * .65f) e.weg = {};
        return e;
    }
    if (p.z == SZ::Haufen) {  // locken, bis genug da sind
        e.abwehr = p.t < 40 || (p.t < 110 && dicht < 3 && zf < .5f + k * .5f);
        return e;
    }
    if (gefahr && zf < k) {
        if (ritter && !p.schildAus) {
            e.abwehr = true;
            e.weg = norm(von - p.pos) * .3f;
            e.angriff = dicht >= 1 && p.z == SZ::Schild && p.t > 24 && w.takt % 8 < 4;
        } else if (((magier && dicht >= 2) || klapper) && p.abwehrPause == 0)
            e.abwehr = w.takt % 2;
        else {
            V2 d = norm(p.pos - von);
            e.weg = norm(V2{d.x - d.z * .7f, d.z + d.x * .7f} + norm(mitte - p.pos) * .5f), e.eilig = true;
            e.sprung = w.takt % 2;
        }
        return e;
    }
    if (z < 0) {
        e.weg = norm(mitte + V2{0, 1.5f} - p.pos) * (laenge(p.pos - mitte) > 4 ? .8f : 0);
        if (gefahrBei(w, i, k, p.pos + e.weg * .5f, .35f)) e.weg = {};  // nicht mitten hinein, dann müsste er gleich wieder heraus
        return e;
    }
    V2 d = w.ge[z].pos - p.pos;
    float reich = w.w.waffe[p.wahl].reichweite, nah = ritter ? reich - .3f : tamo ? 3.f : klapper ? 4.f : 5.5f;
    if (weit > nah)
        e.weg = norm(d);
    else if (!ritter && !tamo && weit < (klapper ? 2.f : 3.2f))
        e.weg = norm(norm(p.pos - w.ge[z].pos) + norm(mitte - p.pos) * .8f);
    else if (ritter || tamo || weit > (klapper ? 3.f : 4.4f) || p.laeuft)
        e.weg = norm(d) * .25f;
    else  // im richtigen Abstand stehen bleiben und hinschauen
        e.ziel = norm(d);
    if (laenge(e.weg) > .3f && gefahrBei(w, i, k, p.pos + e.weg * .5f, .35f)) e.weg = {}, e.ziel = norm(d);  // wartet am Rand der roten Fläche
    const auto& q = w.ge[z];
    if (kippLiegt(q) && q.t < q.dauer - 20 && weit < 3.4f && zf < .25f + k) {  // hinauf auf den Rücken
        const float l = laenge(d);
        e.weg = norm(d) * std::min(1.f, l * .8f), e.hoch = l < 2.4f && (p.z == SZ::Luft || w.takt % 14 < 3);
        return e;
    }
    if (q.art == Art::Kipp && !kippLiegt(q) && weit < 3.2f && q.z != GZ::Ansage) {  // herauslocken, nicht draufhauen
        e.weg = norm(d) * (weit > 2.f ? .4f : -.6f);
        return e;
    }
    if (hatDeckel(q.art) && !ungedeckt(q) && punkt(norm(d) * -1.f, q.blick) > .2f && zf < .25f + k) {
        V2 quer{d.z, -d.x};  // um den Deckel herum
        e.weg = norm(norm(quer) * (punkt(quer, mitte - p.pos) > 0 ? 1.f : -1.f) + norm(d) * (weit > 2.2f ? .5f : -.2f));
    }
    if (spinneOben(q) && (ritter || tamo || klapper) && weit < 2.4f && zf < .25f + k) {  // zu hoch: springen und in der Luft zuschlagen
        e.weg = norm(d) * std::min(1.f, laenge(d)), e.hoch = p.z == SZ::Frei && w.takt % 10 < 3;
        e.angriff = p.z == SZ::Luft && p.y > .6f && w.takt % 6 < 3;
        return e;
    }
    if (q.art == Art::Kugelblitz && q.zahl != 3 && zf < .3f + .7f * k)  // von der richtigen Seite hauen, dann fliegt er zum Ableiter
        if (const int ab = w.ableiterBei(q.pos, 16); ab >= 0) {
            const V2 hin = norm(w.plan.ableiter[size_t(ab)] - q.pos), platz = q.pos - hin * (ritter || tamo || klapper ? 1.25f : 3.6f), l = platz - p.pos;
            if (laenge(l) > .5f && punkt(norm(q.pos - p.pos), hin) < .86f) e.weg = norm(l) * std::min(1.f, .3f + laenge(l));
            else e.weg = hin * .25f, e.angriff = w.takt % 12 < 3;
            return e;
        }
    if (imPanzer(q) && zf < .3f + .7f * k) {  // Abstand halten, hinschauen und auf sein Korn warten. Den Schlag macht computerspieler()
        e.weg = weit < 4.6f ? norm(norm(p.pos - q.pos) + norm(mitte - p.pos) * .7f) : weit > 7.5f ? norm(d) : V2{};
        e.ziel = norm(d);
        return e;
    }
    // Pfähle: bereit und mit Gegnern drumherum? Dann hin und draufhauen, egal wem er gehört
    int pfahl = -1, beim = 0;
    float hin = 1e9f;
    for (int n = 0; n < MAX_PFAEHLE; n++) {
        auto& t = w.pf[n];
        if (!t.lebt || t.ruhe > 10) continue;
        int um = 0;
        bool schlaf = false;
        for (auto& g : w.ge)
            if (g.lebt && g.z != GZ::Entsteht && !steht(g.art) && !g.flach &&
                abstand(g, t.pos) < w.totemRadius(t))
                g.z == GZ::Schlaeft ? schlaf = true : bool(um++);
        if (schlaf) continue;  // wer schläft, soll weiterschlafen
        float d = laenge(t.pos - p.pos);
        const bool meins = tamo && t.besitzer == i;
        if (um && d < (meins ? w.w.k.pfahl_weit : 5.f) && um * 4 - d > beim * 4 - hin) pfahl = n, beim = um, hin = d;
    }
    if (pfahl >= 0 && zf < .2f + k * .8f && (tamo || beim >= 2)) {
        V2 zu = w.pf[pfahl].pos - p.pos;
        const float greift = ritter ? reich : tamo && w.pf[pfahl].besitzer == i ? w.w.k.pfahl_weit : tamo ? w.w.held[int(p.held)].reichweite : 8.f;
        if (hin > greift - .2f) e.weg = norm(zu);
        if (ritter || !tamo) e.ziel = norm(zu);
        if (hin < greift + .2f && p.ladung <= 8) {
            e.angriff = w.takt % 6 < 3;
            e.spezial = p.energie >= 50 && tamo && beim >= 2 && w.takt % 8 < 4;
            if (tamo && p.abwehrPause == 0 && weit < 4.5f && hin > 4 && zf < k) e.abwehr = true;  // das nächste näher heran
            return e;
        }
    }
    if (!ritter && !tamo && zf < k) e.ziel = norm(d);  // rückwärts gehen und weiter schießen
    if (p.z == SZ::Wurf) {                             // Landepunkt passt, also loslassen
        w.ringComputer(i, k, w.ge[z].pos, e);
        return e;
    }
    // Aufladen: gute Spieler halten A, wenn mehrere da sind. Wer lädt, hält durch, bis der Schlag voll ist.
    uint32_t lang = uint32_t(w.takt / 150 * 31 + i * 17) % 100;
    bool laden = p.ladung > 8 || (lang < 25 + 45 * k && nahe >= 2);
    if (weit < (ritter ? reich + .4f : tamo ? 2.3f : klapper ? 5.4f : 9.f) || p.ladung > 8) {
        if (laden) {
            e.angriff = p.ladung <= w.ladezeit(i) + int((1 - k) * 25);
            // Voll geladen und eine ganze Reihe vor sich: Kraft-Sprint mitten hindurch
            if (e.angriff && w.kampf >= 0 && k > .3f && nahe >= 3 && weit < 6.5f && lang % 3 == 0 && w.darfKraftlauf(i)) e.weg = norm(d), e.renn = !p.vorher.renn;
        } else
            e.angriff = zf < .35f + k * .65f && w.takt % 6 < 3;
    }
    e.spezial = nahe >= 3 && zf < k && w.takt % 8 < 4;
    if (!ritter && !tamo)  // ein Klingkristall in der Schusslinie schluckt alles: zur Seite
        for (auto& f : w.plan.klang) {
            const V2 n = norm(d), o = f.pos - p.pos;
            const float quer = o.x * n.z - o.z * n.x;
            if (punkt(o, n) > 0 && punkt(o, n) < weit && std::fabs(quer) < 1) return e.weg = V2{n.z, -n.x} * (quer > 0 ? -1.f : 1.f), e;
        }
    if (((q.art == Art::Teil && w.bossSchild()) || w.starkSchild(q)) && zf < .3f + k * .7f) {  // Schild: Abstand halten und aufladen
        if (weit < 3) e.weg = norm(norm(p.pos - q.pos) + norm(mitte - p.pos) * .6f);
        e.spezial = false, e.angriff = k > .4f;
        return e;
    }
    if (tamo && p.abwehrPause == 0 && weit < 4.5f && p.ladung <= 8 && zf < .3f + k * .7f) {  // steht hier noch keiner?
        bool schon = false;
        for (auto& t : w.pf) schon |= t.lebt && t.besitzer == i && laenge(t.pos - w.ge[z].pos) < 3.2f;
        if (!schon) e.abwehr = w.takt % 6 < 3, e.angriff = false;
    }
    if (p.held == Held::Schuetze && p.abwehrPause == 0 && nahe >= 2 && weit < w.w.k.wurf_weite && zf < k * .7f)
        e.abwehr = true;
    if (klapper && p.abwehrPause == 0 && zf < k * .6f)  // einem Freund in Not die Gegner abnehmen
        for (auto& q : w.sp) e.abwehr |= &q != &p && q.aktiv && q.z != SZ::Blase && q.leben * 3 < q.maxLeben && laenge(q.pos - p.pos) < 5 && dicht >= 1;
    if (magier && p.gelernt && p.wahl == LICHT && p.abwehrPause == 0 && zf < k * .5f)  // Licht hilft auch vorbeugend
        for (auto& q : w.sp)
            if (q.aktiv && q.leben * 2 < q.maxLeben && laenge(q.pos - p.pos) < 3) e.abwehr = true;
    return e;
}
Eingabe computerspieler(const Welt& w, int i, float k) {
    if (w.spiel.art == SA::Talfahrt) return w.fahrtComputer(i, k);
    if (w.spiel.art == SA::Ritt) return w.rittComputer(i, k);
    if (w.spiel.art == SA::Busch) return w.buschComputer(i, k);
    if (w.spiel.art == SA::Schlitten) return w.schlComputer(i, k);
    if (w.pjLaeuft()) return w.pjComputer(i, k);
    Eingabe e = spieler(w, i, k);
    const V2 p = w.sp[i].pos;
    if (w.wertung.an && laenge(e.weg) < .15f && !e.angriff && !e.abwehr && w.sp[i].z == SZ::Frei) {  // wer gerade nichts zu tun hat, holt einen Staubkristall
        float nah = w.spiel.art == SA::Scheibe ? 2.2f : 7.f;
        for (auto& q : w.wertung.k)
            if (const float l = laenge(q.pos - p); l < nah) nah = l, e.weg = norm(q.pos - p);
    }
    for (auto& s : w.gs)  // goldene Kugel: hinschauen und im richtigen Moment zuschlagen
        if (s.lebt && (s.gold || s.korn) && s.art == GA::Feind && laenge(s.pos - p) < 2.6f &&
            punkt(norm(p - s.pos), norm(s.v)) > .3f &&
            float((s.besitzer * 37 + i * 61 + int(s.v.x * 50)) % 100 + 100) / 200 < .45f + .6f * k) {
            e.weg = norm(s.pos - p) * .4f;
            e.angriff = !w.sp[i].vorher.angriff, e.sprung = e.abwehr = false;
        }
    if (const auto h = w.sp[i].held; h != Held::Magier && h != Held::Schuetze)  // Glutkäfer: Glüht er, Abstand halten und warten
        for (auto& g : w.ge)
            if (g.lebt && gluehend(g) && g.z != GZ::Schlaeft && laenge(g.pos - p) < 3.4f && float((w.takt / 90 * 37 + i * 61) % 100) < 30 + 75 * k) {
                e.angriff = e.spezial = false;
                V2 weg = norm(p - g.pos);
                if (!w.begehbar(p + weg, .5f)) weg = {-weg.z, weg.x};
                if (!w.begehbar(p + weg, .5f)) weg = weg * -1.f;
                e.weg = weg;
            }
    for (auto& g : w.ge)  // ein Skorpion rollt heran: weg von seinem Bogen
        if (g.lebt && g.art == Art::Skorpion && g.z == GZ::Ansage && g.zahl == 3 && (g.rutscht || g.t > g.dauer / 2) && w.sp[i].z == SZ::Frei && float((w.takt / 80 * 37 + i * 61) % 100) < 25 + 75 * k)
            for (float s = g.rad; s < std::min(radLang(g), g.rad + 6); s += .5f)
                if (const V2 q = radOrt(g, s), weg = p - q; laenge(weg) < 1.7f) {
                    e.weg = laenge(weg) > .05f ? norm(weg) : V2{0, 1}, e.angriff = false;
                    if (!w.begehbar(p + e.weg, .5f)) e.weg = {-e.weg.z, e.weg.x};
                    break;
                }
    for (auto& d : w.dinge)  // steht ein Krug im Weg, wird er zerschlagen
        if (d.art == DA::Bruch && d.wer >= 0 && !d.fertig && laenge(d.pos - p) < 1.35f &&
            punkt(norm(e.weg), norm(d.pos - p)) > .6f && laenge(e.weg) > .3f && !e.sprung)
            e.weg = norm(d.pos - p) * .4f, e.ziel = norm(d.pos - p), e.angriff = w.takt % 12 < 4;  // ziel: auch wer gerade jemand anderen anvisiert
    if ((w.takt / 60 + i) % 4 == 0 && w.sp[i].y < .3f && !e.hoch)  // ein Staubhaufen auch, aber nur eine von vier Sekunden: An manche kommt niemand heran
        for (auto& g : w.ge)
            if (g.lebt && g.art == Art::Haufen && laenge(g.pos - p) < 1.5f && laenge(e.weg) > .3f && !e.sprung && punkt(norm(e.weg), norm(g.pos - p)) > .6f)
                e.ziel = norm(g.pos - p), e.angriff = w.takt % 12 < 4;
    if (w.kampf < 0 && w.sp[i].z == SZ::Luft && w.imTeich(p)) e.angriff = e.spezial = e.renn = false;  // über dem Wasser wird nicht gehauen, ein Sprungschlag plumpst hinein
    for (auto& d : w.dinge)  // um Brunnen und Federpilze herumlaufen
        if ((d.art == DA::Brunnen || d.art == DA::Bande || d.art == DA::Schneehaufen || d.art == DA::Eisfels ||
             (d.art == DA::Podest && w.sp[i].y < .5f)) &&
            laenge(d.pos - p) < DING_R + 1.1f && punkt(e.weg, norm(d.pos - p)) > .5f) {
            const V2 n = norm(d.pos - p), quer{n.z, -n.x};
            float seite = punkt(e.weg, quer) >= 0 ? 1.f : -1.f;
            if (d.art == DA::Podest) {  // wer schon herumläuft, bleibt bei seiner Seite, bis es dort nicht weitergeht
                if (const float q = punkt(w.sp[i].blick, quer); std::fabs(q) > .5f) seite = q > 0 ? 1.f : -1.f;
                // Ist der Bogen um das Podest auf einer Seite zu eng, dann gleich anders herum, sonst pendelt er ewig
                // Geprüft wird an festen Stellen, damit er unterwegs nicht seine Meinung ändert
                const V2 hin = norm(e.weg);
                auto platz = [&](float q) {
                    for (int a = 0; a < 24; a++) {
                        const V2 r{kosinus(a * .2618f), sinus(a * .2618f)};
                        if (punkt(r, quer) * q > .05f && punkt(r, hin) < .5f && !w.begehbar(d.pos + r * (DING_R + .65f), .6f)) return false;
                    }
                    return true;
                };
                const bool r1 = platz(1), r2 = platz(-1);
                if (r1 != r2)
                    seite = r1 ? 1.f : -1.f;
                else if (!r1 && !w.begehbar(p + quer * (seite * .5f), .4f))
                    seite = -seite;
                // ein Bogen in festem Abstand, sonst treibt er nach außen in die Hecke
                e.weg = norm(d.pos + (quer * (seite * .6f) - n * .8f) * (DING_R + .65f) - p);
                continue;
            }
            e.weg = norm(quer * seite - n * .15f);
        }
    if (w.plan.burg) w.fallenComputer(i, k, e);
    w.knotenHopp(i, e);
    if (!w.plan.treibsand.empty()) w.sandComputer(i, e);
    w.flutComputer(i, k, e);
    return e;
}
}  // namespace sim
