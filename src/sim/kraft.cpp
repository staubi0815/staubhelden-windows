// Superkräfte zum Einsammeln und die Riesenparade. Idee und Zahlen: docs/RECHERCHE-SPIELIDEEN.md, Abschnitt B
#include "sim.h"
#include <algorithm>
#include <cmath>
namespace sim {
bool Welt::darfKugel(int i) const {
    const auto& p = sp[i];
    if (!p.aktiv || p.z == SZ::Blase || p.kraft != Kr::Keine) return false;
    if (kugel.alle) return true;
    int menschen = 0, andere = 0;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != i && sp[k].aktiv && sp[k].z != SZ::Blase) andere++, menschen += !sp[k].computer;
    if (p.computer && menschen && kugel.t < 900) return false;
    // Wer die letzte hatte, lässt kurz den anderen den Vortritt
    return i != kraftWer || (p.computer ? !andere : !menschen) || kugel.t > 300;
}
void Welt::kugelLegen(Kr k, V2 wo, bool alle) {
    kugel = Kugel{true, alle, k, wo, 0};
    imFeld(kugel.pos, 1);
    kugelKam = true;
    melde(EA::KugelDa, kugel.pos, float(int(k)));
}
void Welt::kraftGeben(int i, Kr k, int zeit, bool geliehen) {
    auto& p = sp[i];
    p.kraft = k;
    p.kraftZeit = p.kraftVoll = zeit;
    p.geliehen = geliehen;
    if (k == Kr::Riese) {  // der Glanz lässt jeden zu Ende bringen, was er gerade tut
        p.ladung = p.fest = 0;
        p.voll = p.rennt = false;
        if (p.z != SZ::Frei && p.z != SZ::Blase) p.z = SZ::Frei, p.t = 0;
    }
    melde(EA::Kraft, p.pos, float(i), El::Kein, {float(int(k)), geliehen ? 1.f : 0.f});
}
bool Welt::zeitlupe() const {
    for (auto& p : sp)
        if (p.aktiv && p.kraft == Kr::Zeit) return true;
    return false;
}
void Welt::kraftWeg(int i) {
    auto& p = sp[i];
    if (p.kraft == Kr::Keine) return;
    p.kraft = Kr::Keine;
    p.kraftZeit = 0;
    if (p.z == SZ::Stampf) p.z = SZ::Frei, p.t = 0;
    if (p.z != SZ::Blase) p.schutz = std::max(p.schutz, 60);
    melde(EA::KraftAus, p.pos, float(i));
}
void Welt::kraftTakt() {
    if (kugel.lebt) {
        kugel.t++;
        if (kugel.t > (kugel.alle ? 480 : 1500)) {  // niemand traut sich: sie kommt von selbst
            int wen = -1;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (darfKugel(i) && (wen < 0 || laenge(sp[i].pos - kugel.pos) < laenge(sp[wen].pos - kugel.pos)))
                    wen = i;
            if (wen >= 0) kugel.pos = kugel.pos + norm(sp[wen].pos - kugel.pos) * (4.f * DT);
        }
        for (int i = 0; i < MAX_SPIELER && kugel.lebt && kugel.t > 40 && wellenPause <= 0; i++) {
            if (!darfKugel(i) || laenge(sp[i].pos - kugel.pos) > 1.3f) continue;
            kugel.lebt = false;
            const int zeit =
                kugel.art == Kr::Zeit ? 540 : int(kugel.art == Kr::Riese ? w.k.riese_zeit : w.k.stern_zeit);
            if (kugel.alle) {
                for (int k = 0; k < MAX_SPIELER; k++)
                    if (sp[k].aktiv) {
                        if (sp[k].z == SZ::Blase) befreie(k, -1);
                        sp[k].leben = std::max(sp[k].leben, sp[k].maxLeben / 2);
                        kraftGeben(k, kugel.art, zeit, false);
                    }
                break;
            }
            kraftWer = i;
            kraftGeben(i, kugel.art, zeit, false);
            if (boss.art == BA::Keiner && kugel.art != Kr::Zeit)  // die Zeitlupe braucht kein Futter
                nachschub = int(std::lround(
                    (amTor() ? (stufe < Stufe::Schwer ? 1.f + spielerzahl() : 0.f) : 4.f + 4 * spielerzahl()) *
                    std::min(1.3f, w.stufe[int(stufe)].anzahl)));
            if (amTor() && !torKaputt) {  // der Glanz flickt auch das Tor
                torHalt = std::min(torVoll, torHalt + torVoll / 3);
                melde(EA::TorHeil, plan.kampf[kampf].tor);
            }
        }
    }
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv) continue;
        const float soll = p.kraft == Kr::Riese ? w.k.riese_gross : 1.f;
        p.gross += std::clamp(soll - p.gross, -.07f, .05f);
        if (p.hopps > 0 && --p.hopps == 0 && p.z != SZ::Blase) {  // landet mit einer eigenen kleinen Welle
            melde(EA::Welle2, p.pos, 1.5f);
            for (int g = 0; g < MAX_GEGNER; g++)
                if (ge[g].lebt && !steht(ge[g].art) && abstand(ge[g], p.pos) < 1.8f)
                    schadeGegner(g, 2, ge[g].pos - p.pos, 6, still(i), Ha::Neben);
        }
        if (p.kraft == Kr::Keine) continue;
        if (p.z == SZ::Blase) {
            kraftWeg(i);
            continue;
        }
        const bool parade_ = parade.z >= PZ::Berge;
        if (parade_ && p.kraft == Kr::Riese)
            p.kraftZeit = std::max(p.kraftZeit, KRAFT_BALD + 30);
        else if (--p.kraftZeit == KRAFT_BALD)
            melde(EA::KraftBald, p.pos, float(i));
        if (p.kraftZeit <= 0) {
            kraftWeg(i);
            continue;
        }
        if (p.kraft == Kr::Riese)
            trampeln(i);
        else if (p.kraft == Kr::Stern)
            sternBeruehrt(i);
    }
    bool wer = false;
    for (auto& p : sp) wer |= p.aktiv && p.kraft != Kr::Keine;
    if (!wer) nachschub = 0;
}

// ---------- Riese ----------
// Laufen tritt Kleine platt. Krieger und Bosse sind zu groß dafür
void Welt::trampeln(int i) {
    auto& p = sp[i];
    if (!p.laeuft || p.gross < 1.6f) return;
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& q = ge[g];
        if (!q.lebt || q.z == GZ::Entsteht || steht(q.art) || schwer(q.art) || q.platt > 0 || q.riese || q.flach ||
            q.gekickt || fliegt(q) || laenge(q.pos - p.pos) > 1.35f)
            continue;
        q.platt = 34;
        melde(EA::Platt, q.pos, float(i));
        schadeGegner(g, int(w.k.riese_tritt), {}, 0, still(i), Ha::Neben);
    }
}
void Welt::stampf(int i) {
    auto& p = sp[i];
    const float r = w.k.riese_radius;
    bool zusammen = false;
    for (int k = 0; k < MAX_SPIELER; k++)
        zusammen |= k != i && sp[k].aktiv && sp[k].kraft == Kr::Riese && takt - sp[k].stampfte < STAMPF_ZUSAMMEN;
    p.stampfte = takt;
    melde(EA::Stampf, p.pos, r);
    if (zusammen) {  // im selben Takt gestampft: die ganze Erde bebt
        melde(EA::Erdbeben, p.pos, 9);
        for (int g = 0; g < MAX_GEGNER; g++)
            if (ge[g].lebt && int(ge[g].art) < ARTEN && !ge[g].riese && !ge[g].flach && laenge(ge[g].pos - p.pos) < 9)
                betaeube(g, 60);
    }
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& q = ge[g];
        if (!q.lebt || q.z == GZ::Entsteht || q.flach || abstand(q, p.pos) > r) continue;
        if (q.art == Art::Berg) {
            q.blitz = 10;
            q.leben -= zusammen ? 2 : 1;
            melde(EA::BergTreffer, q.pos, float(std::max(0, q.leben)) / q.maxLeben);
            if (q.leben > 0) continue;
            q.lebt = false;
            teamPunkte += 3;
            gutschrift(i, 8);
            melde(EA::BergPlatt, q.pos);
            continue;
        }
        if (q.riese) {
            const int vorher = q.leben;
            q.blitz = 10;
            q.leben -= zusammen ? 3 : 1;
            gutschrift(i, 3);
            melde(EA::Treffer, q.pos, 3);
            if (q.leben > 0) {
                if (vorher / 8 != q.leben / 8) {  // immer wieder plumpst er auf den Po
                    betaeube(g, 100);
                    for (auto& f : gf)
                        if (f.von == g) f.lebt = false;
                    melde(EA::RiesePlumpst, q.pos);
                }
                continue;
            }
            for (auto& f : gf)
                if (f.von == g) f.lebt = false;
            melde(EA::RiesePlumpst, q.pos, 1);
            melde(EA::Staub, q.pos, 3);
            geschafft(g, i);
            continue;
        }
        if (q.art == Art::Teil) {
            schadeGegner(g, int(w.k.riese_schaden), q.pos - p.pos, 0, still(i), Ha::Nah);
            bossWanken(w.k.riese_wankt);
            continue;
        }
        const V2 weg = q.pos - p.pos;
        schadeGegner(g, q.art == Art::Krieger ? q.maxLeben / 3 + 1 : int(w.k.riese_schaden), {}, 0, still(i), Ha::Nah);
        if (!ge[g].lebt || steht(q.art)) continue;
        q.schub = q.schub + norm(weg) * (schwer(q.art) ? 3.f : 7.f);
        if (!q.gekickt && !schwer(q.art)) q.platt = std::max(q.platt, 30);
    }
    pfaehleTreffen(p.pos, r, i);
    for (int k = 0; k < MAX_SPIELER; k++)  // Freunde hopst es in die Luft
        if (k != i && sp[k].aktiv && sp[k].kraft == Kr::Keine && sp[k].z != SZ::Blase && sp[k].hopps <= 0 &&
            laenge(sp[k].pos - p.pos) < r + .6f)
            sp[k].hopps = 26, sp[k].schutz = std::max(sp[k].schutz, 30);
}

// ---------- Sternenglanz ----------
void Welt::sternBeruehrt(int i) {
    auto& p = sp[i];
    p.schutz = std::max(p.schutz, 2);
    for (int g = 0; g < MAX_GEGNER; g++) {
        auto& q = ge[g];
        if (!q.lebt || q.z == GZ::Entsteht || steht(q.art) || q.flach || q.gekickt || fliegt(q) || q.blitz > 0 ||
            laenge(q.pos - p.pos) > koerper(q) + .25f)
            continue;
        const V2 weg = laenge(q.pos - p.pos) > .01f ? q.pos - p.pos : p.blick;
        if (q.art == Art::Teil) {
            schadeGegner(g, int(w.k.stern_schaden), weg, 0, still(i), Ha::Nah);
            ge[g].blitz = 26;
            bossWanken(w.k.stern_wankt);
        } else {
            schadeGegner(g, schwer(q.art) ? 2 : int(w.k.stern_schaden), {}, 0, still(i), Ha::Nah);
            if (!ge[g].lebt) {
                melde(EA::Fliegt, p.pos, float(i), El::Kein, weg);
                continue;
            }
            betaeube(g, 70);
            q.schub = q.schub + norm(weg) * (schwer(q.art) ? 15.f : 19.f);
            q.blitz = 24;
        }
        melde(EA::Fliegt, p.pos, float(i), El::Kein, weg);
    }
    if (p.geliehen || p.kraft != Kr::Stern) return;  // der letzte Treffer kann den Kampf beendet haben
    for (int k = 0; k < MAX_SPIELER; k++)            // abklatschen
        if (k != i && sp[k].aktiv && sp[k].kraft == Kr::Keine && sp[k].z != SZ::Blase &&
            laenge(sp[k].pos - p.pos) < 1.2f)
            kraftGeben(k, Kr::Stern, int(w.k.stern_leihen), true);
}

// ---------- Riesenparade ----------
int Welt::berge() const {
    int n = 0;
    for (auto& g : ge) n += g.lebt && g.art == Art::Berg;
    return n;
}
void Welt::paradeStarten() {
    const auto& k = plan.kampf[kampf];
    parade = Parade{};
    parade.z = PZ::Kugel;
    warteschlange.clear();
    bergeStellen();
    kugelLegen(Kr::Riese, k.kraftOrt, true);
}
void Welt::bergeStellen() {  // in der zweiten Runde wachsen sie an den anderen Stellen und sind höher
    const auto& orte = plan.kampf[kampf].berge;
    const int alle = int(orte.size()), n = std::min(alle, 3 + spielerzahl());
    for (int b = 0; b < n; b++) {
        int g = erzeuge(Art::Berg, orte[parade.runde ? alle - 1 - b : b]);
        if (g < 0) continue;
        const int hoehe[4] = {3, 5, 8, 11};
        ge[g].leben = ge[g].maxLeben = hoehe[std::max(0, spielerzahl() - 1)] + parade.runde;
        for (auto& p : sp)  // niemand steckt darin fest
            if (p.aktiv && laenge(p.pos - ge[g].pos) < 1.6f) p.schub = p.schub + norm(p.pos - ge[g].pos) * 9.f;
    }
}
bool Welt::paradeAblauf() {
    auto& q = parade;
    if (q.z == PZ::Aus) return false;
    q.t++;
    auto weiter = [&](PZ z) { q.z = z, q.t = 0; };
    const int n = spielerzahl(), da = gegnerzahl();
    auto kleine = [&](int hoechstens, int alle) {  // sie strömen aus den Bergen
        if (da >= hoechstens || takt % alle) return;
        const auto& schar = plan.kampf[kampf].wellen[welle];
        int summe = 0, wahl = 0;
        for (int a : schar) summe += a;
        int z = int(zufall.n() % uint32_t(std::max(1, summe)));
        while (wahl < ARTEN - 1 && (z -= schar[wahl]) >= 0) wahl++;
        V2 wo = feldMitte() + V2{zufall.f(-.9f, .9f) * feldHalb().x, zufall.f(-.9f, .9f) * feldHalb().z};
        if (int b = berge(); b > 0) {
            int k = int(zufall.n() % uint32_t(b));
            for (auto& g : ge)
                if (g.lebt && g.art == Art::Berg && k-- == 0) {
                    float a = zufall.f(0, 6.283f);
                    wo = g.pos + V2{std::sin(a), std::cos(a)} * 2.f;
                }
        }
        if (int g = erzeuge(Art(wahl), wo); g >= 0) ge[g].matt = true;
    };
    // Wer unterwegs in einer Blase war, wird danach wieder groß
    if (q.z != PZ::Kugel)
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].z != SZ::Blase && sp[i].kraft == Kr::Keine)
                kraftGeben(i, Kr::Riese, int(w.k.riese_zeit), false);
    switch (q.z) {
        case PZ::Kugel:
            if (!kugel.lebt) weiter(PZ::Berge);
            break;
        case PZ::Berge:
            kleine(5 + 4 * n, n > 1 ? 15 : 24);
            if (!berge()) weiter(PZ::Pause), q.runde++;
            break;
        case PZ::Pause:
            if (q.t < 80) break;
            if (q.runde < PARADE_RUNDEN) {
                bergeStellen();
                weiter(PZ::Berge);
                break;
            }
            q.riese = erzeuge(Art::Knochling, feldMitte() + V2{0, -feldHalb().z * .1f}, true);
            if (q.riese >= 0) {
                auto& g = ge[q.riese];
                g.riese = true, g.dick = 1.3f, g.blick = {0, 1};
                g.leben = g.maxLeben = 4 + 12 * n;
                melde(EA::RieseDa, g.pos);
            }
            weiter(PZ::Riese);
            break;
        case PZ::Riese:
            kleine(2 + 2 * n, 50);
            if (q.riese >= 0 && ge[q.riese].lebt && ge[q.riese].riese) break;
            for (auto& g : ge)
                if (g.lebt && !steht(g.art) && g.z != GZ::Schlaeft) melde(EA::Staub, g.pos, 1), g.lebt = false;
            q = Parade{};
            return false;
        default:
            break;
    }
    return true;
}
// Er haut mit der Faust dorthin, wo ein Held steht. Langsam und gut zu sehen
void Welt::riesenKnochling(int i, int ziel) {
    auto& g = ge[i];
    V2 d = sp[ziel].pos - g.pos;
    g.blick = norm(g.blick + norm(d) * .08f);
    if (laenge(d) > 4.2f || g.t < 40) {
        if (laenge(d) > 2.8f) g.pos = g.pos + norm(d) * (2.1f * w.stufe[int(stufe)].tempo * DT);
        return;
    }
    g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(44, ansagezeit(w.br.gross));
    g.blick = norm(d);
    V2 wo = sp[ziel].pos;
    if (laenge(d) < g.dick + 1.4f) wo = g.pos + norm(d) * (g.dick + 1.4f);
    imFeld(wo, .6f);
    gefahr(GF::Kreis, wo, wo, 2.1f, 0, g.dauer, 1, 2, i);
}
}  // namespace sim
