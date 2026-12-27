#include "sim.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>
namespace sim {
float laenge(V2 a) { return std::sqrt(a.x * a.x + a.z * a.z); }
V2 norm(V2 a) {
    float l = laenge(a);
    return l > 1e-5f ? a * (1 / l) : V2{0, 1};
}
V2 drehe(V2 blick, V2 hin, float anteil, float hoechstens) {
    const float w = arctan2(blick.x * hin.z - blick.z * hin.x, blick.x * hin.x + blick.z * hin.z), a = std::clamp(w * anteil, -hoechstens, hoechstens), c = kosinus(a), s = sinus(a);
    return norm({blick.x * c - blick.z * s, blick.x * s + blick.z * c});
}
float punkt(V2 a, V2 b) { return a.x * b.x + a.z * b.z; }

int Welt::spielerzahl() const {
    int n = 0;
    for (auto& s : sp) n += s.aktiv;
    return n;
}
int Welt::mitspieler() const {
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) n += dabei(i);
    return std::max(1, n);
}
int Welt::gegnerzahl() const {
    int n = 0;
    for (auto& g : ge) n += g.lebt && !steht(g.art) && g.z != GZ::Schlaeft && !nurLuft(g);
    return n;
}

void Welt::starte(const Werte& werte, Stufe s, const std::array<int, MAX_SPIELER>& helden, uint32_t saat) {
    *this = Welt{};
    w = werte;
    stufe = s;
    zufall.s = saat ? saat : 1;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (helden[i] >= 0) {
            auto& p = sp[i];
            p.aktiv = true;
            p.held = Held(helden[i]);
            if (p.held == Held::Schnitzer) p.gelernt = true, p.herzVorrat = int(w.k.herz_vorrat);
            p.maxLeben = p.leben = w.held[helden[i]].leben;
            p.pos = {-3.f + i * 2.f, 4.f};
            p.blick = {0, -1};
            p.energie = 50;
        }
    welleStarten(0);
}

void Welt::warteschlangeFuellen(float mal) {
    float f = w.mehrAnzahl[size_t(mitspieler() - 1)] * w.stufe[int(stufe)].anzahl * arenaAnzahl() * mal;
    if (regel() == Rg::Riesen) f = std::sqrt(f);  // wenige, dafür groß
    if (hart() && amTor()) f *= .7f;  // Tor und Helden zugleich schützen ist schon schwer genug
    const auto& wl = wellen();
    for (int a = 0; a < ARTEN; a++) {
        int m = wl[size_t(welle)][a] ? std::max(1, int(std::lround(wl[size_t(welle)][a] * f))) : 0;
        if (Art(a) == Art::Trommelmaus) m = std::min(m, 2);  // mehr hört man nicht heraus
        if (Art(a) == Art::Loewe) m = std::min(m, 3);        // jeder braucht Platz für seinen Trichter
        if (Art(a) == Art::Kroko || Art(a) == Art::Kroete || Art(a) == Art::Schwarm || Art(a) == Art::Schnecke || Art(a) == Art::Maulwurf || Art(a) == Art::Igel || Art(a) == Art::Spinne) m = std::min(m, 4);
        if (Art(a) == Art::Knoten) m = std::min(m, 3);  // jede ist 13 m lang
        if (Art(a) == Art::Mumie) m = std::min(m, 4);        // sonst sieht man die Bänder nicht mehr auseinander
        warteschlange.insert(warteschlange.end(), m, Art(a));
    }
}
void Welt::nachschubStarten() {
    schub--;
    warteschlangeFuellen(.8f);
    for (size_t i = warteschlange.size(); i > 1; i--) std::swap(warteschlange[i - 1], warteschlange[zufall.n() % i]);
    for (auto& p : sp)
        if (p.aktiv && p.z != SZ::Blase) p.leben = std::min(p.maxLeben, p.leben + (stufe == Stufe::Leicht ? 1 : 2));
    melde(EA::Nachschub, feldMitte(), float(schuebe - schub), El::Kein, {float(schuebe), 0});
}
void Welt::welleStarten(int n) {
    welle = n;
    for (auto& p : sp) p.goldWeg = false;
    if (arenaDa()) torHeil();
    warteschlange.clear();
    wellenPause = plan.arena && n ? 180 : 120;
    warteschlangeFuellen(1);
    // Arena: Sind die meisten geschafft, kommt gleich die nächste Schar dazu. Mit einem Boss nur einmal
    schub = schuebe = !arenaDa() || plan.kampf[size_t(kampf)].spiel != SA::Keins ? 0 : bossHier() != BA::Keiner ? 1 : arenaWelle() < 3 ? 2 : 3;
    bool wind = false;  // zu jeder Welle pustet der Staubwind die Laternen aus
    for (auto& d : dinge)
        if (d.art == DA::Laterne && kampf >= 0 && d.platz == kampf)
            wind |= d.fertig, d.fertig = false, d.auf = 0, d.t = 0;
    if (wind) melde(EA::Wind, feldMitte());
    if (helfer)
        for (auto& p : sp)
            if (p.aktiv && p.z != SZ::Blase) p.leben = p.maxLeben;
    boss = Boss{};
    kugel = Kugel{}, parade = Parade{}, spiel = Spiel{}, nachschub = 0, kugelKam = false;
    for (auto& g : ge)
        if (g.art == Art::Berg || g.art == Art::Ball || g.art == Art::Wagen) g.lebt = false;
    for (auto& f : fahnen)  // nach einer Niederlage bleibt, was schon daheim steht
        if (f.z != FZ::Daheim) f = Fahne{};
    trugAlle(), trugStarten();
    starke.clear();
    if (arenaDa())  // die Starken: zu dritt und zu viert ist es öfter einer mehr
        for (int a = 0; a < ARTEN; a++)
            if (const int m = arenaDa()->grosse[size_t(a)]) {
                const bool einer = Art(a) == Art::Magus || Art(a) == Art::Hexe || Art(a) == Art::Schatz;  // zwei davon wären unübersichtlich
                starke.insert(starke.end(), einer ? 1 : size_t(std::max(1, int(std::lround(float(m) * (.7f + .2f * float(mitspieler())) + .2f * float(zyklus))))), Art(a));
            }
    if (bossHier() != BA::Keiner) return bossStarten(bossHier());
    if (kampf >= 0 && plan.kampf[kampf].spiel != SA::Keins)
        spielStarten(plan.kampf[kampf].spiel);
    else if (kampf >= 0 && plan.kampf[kampf].parade == n)
        paradeStarten();
    else if (kampf >= 0 && plan.kampf[kampf].kraft != Kr::Keine && plan.kampf[kampf].kraftWelle == n)
        kugelLegen(plan.kampf[kampf].kraft, plan.kampf[kampf].kraftOrt, false);
    for (size_t i = warteschlange.size(); i > 1; i--) std::swap(warteschlange[i - 1], warteschlange[zufall.n() % i]);
    if (kampf >= 0 && plan.kampf[kampf].neu >= 0)  // wer neu ist, kommt zuerst, solange sein Name noch dasteht
        std::stable_partition(warteschlange.begin(), warteschlange.end(),
                              [&](Art a) { return int(a) != plan.kampf[kampf].neu; });
    melde(EA::Welle, {}, float(n + 1));
}

int Welt::erzeuge(Art a, V2 pos, bool einzeln) {
    for (int i = 0; i < MAX_GEGNER; i++)
        if (!ge[i].lebt) {
            auto& g = ge[i];
            g = Gegner{};
            g.lebt = true;
            g.art = a;
            g.pos = pos;
            imFeld(g.pos, .5f);
            g.t = 0;
            if (a >= Art::Haufen) {  // Haufen: ein Schlag genügt. Beim Boss zählt seine eigene Leiste
                g.maxLeben = g.leben = a == Art::Baum ? 4 : a == Art::Wurzel ? 3 : 1;
                g.z = a == Art::Wurzel ? GZ::Entsteht : GZ::Pause;
                return i;
            }
            const Rg rg = regel();
            if (rg == Rg::Riesen) g.mal = 1.75f, g.dick = .4f;
            if (rg == Rg::Winzig) g.mal = .6f;
            g.maxLeben = g.leben = std::max(1, int(std::lround(w.gegner[int(a)].leben * w.stufe[int(stufe)].leben *
                                                               arenaStark(.6f) * pfadGegner() *
                                                               (rg == Rg::Riesen ? 2.6f : rg == Rg::Winzig ? .3f : 1.f) *
                                                               w.mehrLeben[size_t(mitspieler() - 1)] *
                                                               (amTor() ? std::max(.6f, 1 - .15f * pech) : 1.f))));
            melde(EA::Entsteht, g.pos);
            if (a == Art::Murmel) g.stapel = 3;
            if (a == Art::Kaefer) g.zahl = int(zufall.n() % 120);
            if (a == Art::Socke && !einzeln)
                if (int k = erzeuge(a, pos + V2{1.1f, 0}, true); k >= 0) g.paar = k, ge[k].paar = i;
            return i;
        }
    return -1;
}

int Welt::zielFuer(V2 pos, V2 blick, float weit, float kegel, bool haufen) const {  // sanfte Zielhilfe
    int b = -1;
    float best = 1e9f;
    for (int i = 0; i < MAX_GEGNER; i++) {
        auto& g = ge[i];
        if (!g.lebt || g.z == GZ::Entsteht || g.art == Art::Berg || (g.art == Art::Haufen && kampf >= 0 && !juLaeuft()) || g.flach ||
            g.gekickt || dahin(g) || (steht(g.art) && !haufen))
            continue;
        V2 d = g.pos - pos;
        float l = std::max(.1f, laenge(d) - g.dick);
        if (l > weit) continue;
        float c = punkt(norm(d), blick);
        if (c < kegel) continue;
        float s = l * (1.6f - c) + (g.art == Art::Baum ? 4 : 0);  // Gegner gehen vor
        if (s < best) best = s, b = i;
    }
    return b;
}

void Welt::schiesse(GA a, V2 pos, V2 v, int ttl, int schaden, int besitzer, int durch, El el, bool voll) {
    for (auto& g : gs)
        if (!g.lebt) {
            g = Geschoss{true, a, pos, v, ttl, schaden, besitzer, durch};
            g.el = el;
            g.voll = voll;
            return;
        }
}

void Welt::gegner(int i) {
    auto& g = ge[i];
    if (!g.lebt) return;
    if (g.art == Art::Ball) return ballTakt(i);
    if (g.art == Art::Wagen) return wagenTakt(i);
    if (steht(g.art)) {
        if (g.blitz > 0) g.blitz--;
        return;
    }
    if (level && (!plan.eis.empty() || g.steckt || g.gleich)) {
        schneeTakt(i);
        if (!g.lebt) return;
    }
    if (g.steckt > 0 || g.gleich > 0) {
        g.t++;
        g.pos = g.pos + g.schub * DT, g.schub = g.schub * (aufEis(g.pos) ? .97f : .93f);
        imFeld(g.pos, g.gleich ? .5f : -1.3f);  // ein Schneehaufen darf am Rand liegen
        return;
    }
    if (g.flach) {  // Socke am Boden. Gibt es die andere nicht mehr, ist auch sie erlöst
        if (!hatPaar(i)) melde(EA::Staub, g.pos, 1), geschafft(i, -1);
        g.t++;
        return;
    }
    const auto& a = w.gegner[std::min(int(g.art), ARTEN - 1)];
    g.t++;
    if (g.blitz > 0) g.blitz--;
    if (g.frost > 0) g.frost--;
    if (g.stinkt > 0) g.stinkt--;
    if (g.munter > 0) {  // die Trommel verkürzt Pausen, aber nie die Ansage
        g.munter--;
        if (g.z == GZ::Pause && g.dauer > 30 && takt % 2) g.t++;
    }
    for (int* z : {&g.netz, &g.markiert, &g.kombiPause})
        if (*z > 0) --*z;
    if (g.brand > 0 && --g.brand % 40 == 0) {
        schadeGegner(i, 1, {}, 0, still(g.brandVon), Ha::Neben);
        if (!g.lebt) return;
    }
    if (g.platt > 0) {  // rappelt sich langsam wieder auf
        g.platt--;
        g.schub = g.schub * .86f;
        g.pos = g.pos + g.schub * DT;
        imFeld(g.pos, .5f);
        if (g.z == GZ::Ansage) g.z = GZ::Pause, g.t = 0, g.dauer = 20;
        return;
    }
    if (g.z == GZ::Schlaeft && (kampf >= 0 || bleibt())) return;  // schläft am Weg, weit weg vom Kampf
    if (g.art == Art::Teil) return;                               // den Boss bewegt boss.cpp
    if (g.art == Art::Wurzel) return wurzel(i);
    if (g.art == Art::Krabbe && krabbeHaelt(i)) return;
    if (g.spuelt > 0) return;
    if (g.sandRuhe > 0) g.sandRuhe--;
    if (g.sand > 0) {
        g.schub = {};
        if (g.z != GZ::Betaeubt) g.sand = 1;
        if (!--g.sand) g.sandRuhe = 260;
    }
    if (g.wurfRuhe > 0) g.wurfRuhe--;
    if (g.hops > 0 && --g.hops) {  // noch in der Luft. Nach der Druckwelle des Hammers fliegt er dabei davon
        g.schub = g.schub * .93f;
        if (g.wurfRuhe > 0) g.pos = g.pos + g.schub * DT, imFeld(g.pos, .5f);
        return;
    }
    bool starr = g.eis > 0;
    if (starr) g.eis--, g.t--;
    if (g.rutscht && (starr || g.z != GZ::Ansage || g.netz > 0)) {
        g.rutscht = g.eigen = false;
        if (g.z == GZ::Ansage) g.z = GZ::Pause, g.t = 0, g.dauer = 40;
    }
    if (kippLiegt(g) && (kippLiegtDa(i) || !g.lebt)) return;
    if (g.z == GZ::Laeuft) g.puste = false;
    else if (!g.puste && starkSchild(g)) g.puste = true, melde(EA::SchildAuf, g.pos, 1.f, El::Kein, {float(i), 0});
    if (riesig(g.art) && starkTakt(i)) return;
    const bool eis = !plan.eis.empty() && aufEis(g.pos);
    if (eis && laenge(g.schub) > 3 && g.z == GZ::Laeuft) starr = true;  // rutscht gerade weg
    if (zpLaeuft() && g.art == Art::Schleim && g.z == GZ::Laeuft && !starr) zpSchleim(i), starr = true;  // hat nur Zähne im Sinn
    int ziel = -1;
    float weit = 1e9f;
    bool nebel = false;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (sp[k].aktiv && sp[k].z != SZ::Blase) {
            if (versteckt(k)) {
                nebel = true;
                continue;
            }
            float d = laenge(sp[k].pos - g.pos);
            if (k == lichtTraegt()) d *= .6f;                       // sie haben es auf Funkel abgesehen
            if (d < lockt(k)) d *= .3f;                             // Klapper klappert
            if (ist(k, Held::Ritter, WAECHTER) && d < 6) d *= .5f;  // die Wächterin zieht Gegner auf sich
            if (d < weit) weit = d, ziel = k;
        }
    if (ziel >= 0) weit = laenge(sp[ziel].pos - g.pos);  // zuschlagen erst, wenn er wirklich nah genug ist
    if (!starr) switch (g.z) {
            case GZ::Entsteht:
                if (g.t > 45) {
                    g.z = GZ::Laeuft;
                    g.t = 0;
                }
                break;
            case GZ::Schlaeft:
                break;
            case GZ::Betaeubt:
                if (g.t > g.dauer) {
                    g.z = GZ::Laeuft;
                    g.t = 0;
                }
                break;
            case GZ::Pause:
                if (g.t > g.dauer) {
                    g.z = GZ::Laeuft;
                    g.t = 0;
                }
                break;
            case GZ::Ansage:
                if (g.art == Art::Schleim) {  // springt mit den letzten Takten der Ansage los und klebt dann kurz fest
                    const int flug = std::min(20, g.dauer - 6);
                    if (g.t >= g.dauer - flug)
                        g.pos = g.von + (g.nach - g.von) * std::min(1.f, float(g.t - g.dauer + flug) / flug);
                    if (g.t >= g.dauer) g.z = GZ::Pause, g.t = 0, g.dauer = a.pause;
                    break;
                }
                if (bandeSagtAn(i)) {
                    if (!g.lebt) return;
                    break;
                }
                if (g.riese) {  // die Fläche am Boden trifft
                    if (g.t >= g.dauer)
                        melde(EA::BossWirkt, g.pos + g.blick * 3.f, 2.f), g.z = GZ::Pause, g.t = 0, g.dauer = 90;
                    break;
                }
                if (g.t >= g.dauer) {
                    if (hatDeckel(g.art)) g.schub = g.schub + g.blick * 7.f;
                    if (g.art == Art::Zauberer) {
                        const bool leicht = stufe == Stufe::Leicht, gold = leicht || ++g.zahl % 3 == 2;
                        g.lauert = 0;
                        schiesse(GA::Feind, g.pos + g.blick * .6f,
                                 g.blick * (leicht ? 3.f
                                            : gold ? 3.5f
                                                   : 5.5f),
                                 gold ? 210 : 130, a.schaden, i, 0);
                        for (auto& s : gs)
                            if (gold && s.lebt && s.art == GA::Feind && s.ttl == 210 && s.besitzer == i) s.gold = true;
                        melde(EA::Zauber, g.pos);
                        if (gold) melde(EA::GoldKugel, g.pos);
                    } else {
                        melde(EA::Schwung, g.pos, arctan2(g.blick.x, g.blick.z));
                        for (int k = 0; k < MAX_SPIELER; k++)
                            if (sp[k].aktiv) {
                                V2 d = sp[k].pos - g.pos;
                                if (laenge(d) < a.reichweite + .45f && punkt(norm(d), g.blick) > .3f)
                                    schadeSpieler(k, a.schaden, g.pos, i);
                            }
                    }
                    if (g.z == GZ::Ansage) {
                        g.z = GZ::Pause;
                        g.t = 0;
                        g.dauer = a.pause;
                    }
                }
                break;
            case GZ::Laeuft: {
                if (hofGast(i, weit)) break;
                if (ziel < 0 && nebel) {  // niemand zu sehen: läuft suchend im Kreis
                    g.blick = norm(g.blick + V2{g.blick.z, -g.blick.x} * (.05f * sinus(g.t * .04f + i)));
                    g.pos = g.pos + g.blick * (lauftempo(g) * .4f * DT);
                }
                if (ziel < 0) break;
                if (g.riese) {
                    riesenKnochling(i, ziel);
                    break;
                }
                if (g.art == Art::Schleim) {
                    schleim(i, ziel, weit);
                    break;
                }
                if (bandeLaeuft(i, ziel, weit)) break;
                if (g.art == Art::Zauberer && deckung(i, ziel, weit)) break;
                float v = lauftempo(g);
                if (g.dieb == 4) {  // aus dem Rammwagen gepurzelt: nichts wie weg
                    const float raus = kampf >= 0 ? plan.kampf[kampf].f.b.x : g.pos.x;
                    g.blick = norm(g.blick + V2{1, 0} * .3f);
                    g.pos = g.pos + g.blick * (v * 1.5f * DT);
                    if (g.pos.x > raus - 1 || ++g.frist > 480) {  // hängt er irgendwo fest, macht er sich eben dünn
                        g.lebt = false;
                        return;
                    }
                    break;
                }
                if (g.art == Art::Kobold && kobold(i, v)) break;
                if (amTor() && torLaeufer(i, v, weit)) break;
                V2 d = norm((level && kampf < 0 ? wegZu(g.pos, sp[ziel].pos) : sp[ziel].pos) - g.pos);
                g.blick = norm(g.blick + d * .2f);
                if (weit < a.reichweite) {
                    if (darfAngreifen()) {
                        g.z = GZ::Ansage;
                        g.t = 0;
                        g.blick = d;
                        g.dauer = ansagezeit(a.ansage);
                    }
                } else
                    g.pos = g.pos + d * (v * DT);
                break;
            }
        }
    for (int k = 0; k < MAX_GEGNER; k++)
        if (k != i && ge[k].lebt && !ge[k].flach && !loeweSitzt(g) && !g.gekickt && !dahin(ge[k]) && !g.rutscht && !ge[k].rutscht &&
            g.dieb + ge[k].dieb != 11) {  // Tortendiebe auf dem Hin- und auf dem Rückweg (5 und 6) schieben sich sonst fest
            V2 d = g.pos - ge[k].pos;
            float l = laenge(d);
            float r = .95f + ge[k].dick;
            if (l < r) g.pos = g.pos + (l > 1e-3f ? norm(d) : V2{zufall.f(-1, 1), 1}) * ((r - l) * .25f);
        }
    g.pos = g.pos + g.schub * DT;
    g.schub = g.schub * (eis ? .958f : .86f);
    imFeld(g.pos, .5f);
}

// Zauberer stellen sich hinter den nächsten Topfling oder Krieger, solange der sie deckt
bool Welt::deckung(int i, int ziel, float weit) {
    auto& g = ge[i];
    if (stufe == Stufe::Leicht || weit > 11 || g.lauert > 150) return false;
    int wer = -1;
    float nah = 5;
    for (int k = 0; k < MAX_GEGNER; k++)
        if (ge[k].lebt && (hatDeckel(ge[k].art) || ge[k].art == Art::Krieger) && !ungedeckt(ge[k]) &&
            ge[k].z != GZ::Entsteht && laenge(ge[k].pos - g.pos) < nah)
            nah = laenge(ge[k].pos - g.pos), wer = k;
    if (wer < 0) return false;
    g.lauert++;
    V2 hin = ge[wer].pos + norm(ge[wer].pos - sp[ziel].pos) * 1.5f;
    imFeld(hin, .5f);
    const V2 d = hin - g.pos;
    g.blick = norm(g.blick + norm(sp[ziel].pos - g.pos) * .2f);
    if (laenge(d) < .5f) return false;  // steht gut: jetzt wird gezaubert
    g.pos = g.pos + norm(d) * (std::max(1.9f, lauftempo(g)) * DT);
    return true;
}
// Wer im richtigen Moment zuschlägt, schickt die goldene Kugel zu ihrem Zauberer zurück
bool Welt::goldZurueck(Geschoss& s) {
    const int fenster = stufe == Stufe::Leicht ? 26 : 16;
    for (int k = 0; k < MAX_SPIELER; k++) {
        auto& p = sp[k];
        const bool stampft = p.z == SZ::Stampf;  // ein Riese tritt sie einfach weg
        if (!p.aktiv || (p.z != SZ::Angriff && !stampft) || p.t > fenster + (stampft ? 14 : 0) ||
            laenge(p.pos - s.pos) > (stampft ? 3.2f : 2.1f) || (!stampft && punkt(norm(s.pos - p.pos), p.blick) < -.2f))
            continue;
        const int z = s.besitzer;
        const bool da = z >= 0 && z < MAX_GEGNER && ge[z].lebt && (ge[z].art == Art::Zauberer || ge[z].art == Art::Magus);
        s.art = GA::Zauber;
        
        s.v = (da ? norm(ge[z].pos - s.pos) : p.blick) * 10.f;
        s.besitzer = k, s.schaden *= 3, s.ttl = 120, s.durch = 2, s.getroffen = 0;
        sterneDazu(k, 10);
        gutschrift(k, 8);
        melde(EA::GoldZurueck, s.pos, float(k));
        return true;
    }
    return false;
}

void Welt::geschosseUndZonen() {
    const bool lahm = zeitlupe() && takt % 4;
    for (auto& s : gs) {
        if (!s.lebt || (lahm && s.art == GA::Feind)) continue;
        auto platzt = [&] {  // aufgeladene Zauberkugel. Eis friert ein, alles andere knallt
            if (s.el != El::Eis)
                knall(s.pos, (s.el == El::Feuer ? w.k.feuer_radius : s.el == El::Licht ? w.k.licht_kugel : w.k.kugel_radius), s.schaden, s.el, 5, s.besitzer);
            else {
                melde(EA::Explosion, s.pos, w.k.eis_radius, s.el);
                pfaehleTreffen(s.pos, w.k.eis_radius, s.besitzer);
                ksQuelle = Quelle::A;
                for (int g = 0; g < MAX_GEGNER; g++)
                    if (ge[g].lebt && ge[g].z != GZ::Entsteht && abstand(ge[g], s.pos) < w.k.eis_radius + .3f) {
                        schadeGegner(g, s.schaden, {}, 0, still(s.besitzer), Ha::Neben);
                        einfrieren(g, s.besitzer);
                    }
                ksQuelle = Quelle::Raten;
            }
            s.lebt = false;
        };
        ksVoll = s.voll && s.art != GA::Feind;
        bool stern = s.voll && s.art == GA::Zauber && !s.rollt;
        const float dick = s.klinge ? .8f : s.art == GA::Arm ? (s.voll ? .55f : .2f) : s.rollt ? .75f : stern ? .4f : s.voll ? .2f : s.art == GA::Zauber ? .14f : 0;  // Zauberkugeln treffen etwas breiter, seit sie nicht mehr suchen
        if (s.art == GA::Arm) {
            if (s.lebt = armFliegt(s); !s.lebt) continue;
        } else
            s.pos = s.pos + s.v * DT, s.hoch = std::max(0.f, s.hoch - 5 * DT);
        if (s.art != GA::Arm && (--s.ttl <= 0 || !begehbar(s.pos, -1))) {
            if (stern) platzt();
            s.lebt = false;
            continue;
        }
        if (s.art == GA::Feind) {
            for (auto& z : zo)
                if (z.lebt && z.art == ZA::Kuppel && laenge(z.pos - s.pos) < z.r) {
                    s.lebt = false;
                    sp[z.besitzer].geblockt++;
                    gutschrift(z.besitzer, 3);
                    melde(EA::Block, s.pos);
                    break;
                }
            if (s.gold && goldZurueck(s)) continue;
            for (int k = 0; k < MAX_SPIELER && s.lebt; k++) {
                auto& p = sp[k];
                if (!p.aktiv || p.z == SZ::Blase || p.y > 1 || laenge(p.pos - s.pos) >= .6f) continue;
                if (p.z == SZ::Schild && punkt(norm(s.v * -1.f), p.blick) > -.35f) {  // Schild wirft zurück
                    bool perfekt = p.t < w.k.schild_fenster;
                    s.art = GA::Zauber;
                    s.v = (p.anvisiert >= 0 ? norm(ge[p.anvisiert].pos - s.pos) : norm(s.v * -1.f)) * 10.f;
                    s.besitzer = k;
                    s.schaden *= perfekt ? 5 : 3;
                    s.ttl = 90;
                    p.geblockt++;
                    sterneDazu(int(&p - sp.data()), perfekt ? 15 : 6);
                    gutschrift(k, 6);
                    melde(perfekt ? EA::PerfekterBlock : EA::Block, s.pos);
                } else if (p.schutz <= 0) {
                    schadeSpieler(k, s.schaden, s.pos - norm(s.v), -1);
                    s.lebt = false;
                }
                break;
            }
            continue;
        }
        for (auto& z : zo)
            if (z.lebt && z.art == ZA::Zauberkreis && !s.magisch && laenge(z.pos - s.pos) < z.r &&
                z.besitzer != s.besitzer) {
                s.magisch = true;
                s.schaden *= 2;
            }  // Zusammenspiel: Schuss durch den Lichtkreis
        for (int g = 0; g < MAX_GEGNER; g++) {
            if (!ge[g].lebt || ge[g].z == GZ::Entsteht || ge[g].flach || dahin(ge[g]) || (s.getroffen >> g & 1) ||
                abstand(ge[g], s.pos) >= (ge[g].art == Art::Krieger ? .8f : .65f) + dick)
                continue;
            s.getroffen |= 1ull << g;
            if (stern) {
                platzt();
                break;
            }
            auto& p = sp[s.besitzer];
            if (s.voll && ist(s.besitzer, Held::Schuetze, SCHARF)) {
                ge[g].markiert = int(w.k.markiert_dauer);
                ge[g].markVon = s.besitzer;
            }
            schadeGegner(g, s.schaden, s.v, s.rollt ? 9.f : s.voll && ge[g].art == Art::Wicht ? 10.f : 3.f, s.besitzer,
                         s.art != GA::Zauber ? Ha::Pfeil : Ha::Zauber, s.el);
            if (s.rollt && ge[g].lebt && !schwer(ge[g].art) && !steht(ge[g].art)) betaeube(g, int(w.k.roll_betaeubt)), ge[g].haltVon = s.besitzer;
            if (s.art == GA::Arm) armGreift(s, g);
            if (s.gold && ge[g].art != Art::Teil) betaeube(g, 90);
            if (s.el == El::Feuer)
                for (int k = 0; k < MAX_GEGNER; k++)  // Feuer greift auf Nachbarn über
                    if (k != g && ge[k].lebt && ge[k].z != GZ::Entsteht && abstand(ge[k], s.pos) < 1.4f)
                        element(k, El::Feuer, s.besitzer);
            if (s.el == El::Licht && ++p.licht >= w.k.licht_treffer) {  // Treffer heilen, wer es am nötigsten hat
                int wen = -1;
                float arm = 1;
                for (int k = 0; k < MAX_SPIELER; k++)
                    if (sp[k].aktiv && sp[k].z != SZ::Blase && float(sp[k].leben) / sp[k].maxLeben < arm)
                        arm = float(sp[k].leben) / sp[k].maxLeben, wen = k;
                if (wen >= 0) {
                    p.licht = 0;
                    heile(wen, 1, s.besitzer);
                }
            }
            if (s.durch-- <= 0) {
                s.lebt = false;
                break;
            }
        }
    }
    ksVoll = false;  // was am Boden liegen bleibt, ist kein geladener Treffer mehr
    for (auto& z : zo) {
        if (!z.lebt) continue;
        if (++z.t > z.ttl) {
            z.lebt = false;
            continue;
        }
        auto drin = [&](V2 p) { return laenge(p - z.pos) < z.r; };
        auto gegnerDrin = [&](auto tu) {
            for (int g = 0; g < MAX_GEGNER; g++)
                if (ge[g].lebt && ge[g].z != GZ::Entsteht && abstand(ge[g], z.pos) < z.r) tu(g);
        };
        int von = still(z.besitzer);
        ksQuelle = z.art == ZA::Feuer || z.art == ZA::Pfeilregen ? Quelle::X : Quelle::Raten;
        switch (z.art) {
            case ZA::Kuppel:
                if (sp[z.besitzer].z == SZ::Blase) z.lebt = false;
                z.pos = sp[z.besitzer].pos;
                gegnerDrin([&](int g) { ge[g].frost = std::max(ge[g].frost, 5); });
                if (z.el == El::Licht && z.t % 75 == 0)
                    for (int k = 0; k < MAX_SPIELER; k++)
                        if (sp[k].aktiv && drin(sp[k].pos)) heile(k, 1, z.besitzer);
                break;
            case ZA::Zauberkreis:
                gegnerDrin([&](int g) { ge[g].frost = std::max(ge[g].frost, 10); });
                if (z.t % (z.el == El::Licht ? 60 : 75) == 0)
                    for (int k = 0; k < MAX_SPIELER; k++)
                        if (sp[k].aktiv && drin(sp[k].pos)) heile(k, 1, z.besitzer);
                break;
            case ZA::Feuer:
                if (z.t % 30 == 0)
                    gegnerDrin([&](int g) { schadeGegner(g, z.schaden, {}, 0, von, Ha::Neben, El::Feuer); });
                break;
            case ZA::Frost:
                gegnerDrin([&](int g) { ge[g].frost = std::max(ge[g].frost, 20); });
                if (z.t % 90 == 20)
                    gegnerDrin([&](int g) {
                        if (ge[g].eis <= 0) einfrieren(g, z.besitzer);
                    });
                break;
            case ZA::Heilwolke:  // alle drei Herzen bekommt nur, wer bis zum Schluss darin bleibt
                if (z.t % (z.ttl / std::max(1, int(w.k.item_herzen))) == 0)
                    for (int k = 0; k < MAX_SPIELER; k++)
                        if (sp[k].aktiv && drin(sp[k].pos)) heile(k, 1, -1);
                break;
            case ZA::Nebel:
                break;
            case ZA::Stink:
                gegnerDrin([&](int g) { ge[g].stinkt = std::max(ge[g].stinkt, 8); });
                if (z.t % int(w.k.stink_takt) == 0)
                    gegnerDrin([&](int g) {
                        if (!steht(ge[g].art) && ge[g].art != Art::Ball) schadeGegner(g, z.schaden, {}, 0, von, Ha::Neben);
                    });
                break;
            case ZA::Pfeilregen:
                if (z.t % 18 == 0) gegnerDrin([&](int g) { schadeGegner(g, z.schaden, {}, 0, von, Ha::Pfeil); });
                break;
        }
    }
    ksQuelle = Quelle::Raten;
}

// Dieselbe Welle noch einmal, mit vollen Herzen und heilem Tor
// Es wird nur leichter, wenn jemand mitspielt. Liegen alle Steuerungen auf dem Sofa, bleibt es, wie es ist
bool Welt::mitgemacht() const {
    bool mensch = false;
    for (auto& p : sp) {
        if (!p.aktiv || p.computer) continue;
        mensch = true;
        if (takt - p.regt < 20 * TAKT) return true;
    }
    return !mensch;
}
bool Welt::keinerDa() const {
    return std::none_of(sp.begin(), sp.end(), [&](auto& p) { return p.aktiv && (p.computer || takt - p.regt < 10 * TAKT); });
}
bool Welt::gelenkt() const {
    return mitgemacht() || std::any_of(sp.begin(), sp.end(), [](auto& p) { return p.aktiv && p.computer; });
}
void Welt::neuerVersuch() {
    versuche++;
    if ((hart() && !frist() && !(plan.wolke && federn > 0)) || (plan.arena && --leben < 0)) {  // Hardcore verzeiht nichts: das ganze Level beginnt von vorn. In der Arena sind die Versuche gezählt
        verloren = true;
        melde(EA::Neustart, {});
        return;
    }
    pech += mitgemacht();
    for (auto& g : ge)
        if (g.lebt && !steht(g.art) && g.z != GZ::Schlaeft) kuchenZurueck(g), g.lebt = false;
    karren.kuchen = std::max(karren.kuchen, karren.vorher);  // neuer Versuch, volle Zahl
    ruhe();
    for (auto& h : ha) h.lebt = false;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) {
            sp[i].z = SZ::Frei, sp[i].voll = false, sp[i].ladung = 0, sp[i].wiederAuf = 0;
            sp[i].rettung = 0, sp[i].rettet = sp[i].oeffnet = -1;
            sp[i].leben = sp[i].maxLeben, sp[i].herzVorrat = int(w.k.herz_vorrat), sp[i].herzUhr = 0;
            sp[i].schutz = 120, sp[i].gleit = {};
            sp[i].pos = feldMitte() + V2{-3.f + i * 2.f, 4.f};
        }
    torHeil();
    melde(EA::Neustart, {});
    welleStarten(welle);
}

void Welt::ablauf() {
    int da = gegnerzahl();
    if (dauerbetrieb) {
        while (da < zielGegner) {
            float x = zufall.f(-FELD_X, FELD_X), z = zufall.f(-FELD_Z, FELD_Z);
            if (erzeuge(Art(zufall.n() % 5 < 3 ? 0 : 1 + zufall.n() % 2), {x, z}) < 0) break;
            da++;
        }
        for (auto& p : sp) p.leben = p.maxLeben;
        return;
    }
    if (gewonnen || verloren) return;
    // Helden mit Schutzengel sind nie lange weg. Befreien sie die anderen aber nicht, geht es irgendwann von vorn los.
    bool andere = false, alleWeg = true, engel = false, rettet = false;
    int juengste = 1 << 30;
    for (auto& p : sp) {
        if (!p.aktiv) continue;
        if (p.engel) {
            engel = true;
            continue;
        }
        andere = true;
        alleWeg &= p.z == SZ::Blase;
        rettet |= p.rettung > 0;
        juengste = std::min(juengste, p.t);
    }
    if (andere && alleWeg && (!engel || (juengste > ENGEL_WARTEN && !rettet))) {
        const bool frei = boss.art != BA::Keiner && boss.z == BZ::Befreit;  // schon gewonnen
        if (frei || (juengste > 100 && level && kampf < 0 && !hart())) {    // unterwegs geht es einfach weiter
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && sp[i].z == SZ::Blase) befreie(i, -1);
        } else if (juengste > 100) {
            neuerVersuch();
        } else if (level && kampf < 0)
            zusammen();  // auch lauter Blasen treiben nicht auseinander
        return;
    }
    if (torKaputt > 0 && (boss.art == BA::Keiner || boss.z != BZ::Befreit)) {
        if (++torKaputt > 110) neuerVersuch();
        return;  // bis dahin endet keine Welle, auch wenn gerade der letzte Gegner zerfällt
    }
    if (level && kampf < 0) {
        unterwegs();
        return;
    }
    if (!plan.arena && parade.z == PZ::Aus && spiel.art == SA::Keins && teamPunkte >= teamZiel() &&
        (boss.art == BA::Keiner || boss.z != BZ::Befreit))
        aufstieg();
    if (wellenPause > 0) {
        wellenPause--;
        return;
    }
    spielTakte++;
    if (paradeAblauf() || spielAblauf()) return;
    if (nachschub > 0 && takt % 13 == 0 && da < 10 + 3 * spielerzahl()) {  // Futter für die Superkraft
        float w0 = zufall.f(0, 6.283f);
        V2 h = feldHalb();
        // am Tor nur welche, die zu den Helden laufen: Die Belohnung soll das Tor nicht kosten
        int g =
            erzeuge(Art::Knochling, feldMitte() + (amTor() ? V2{h.x - 1, sinus(w0) * h.z * .8f}
                                                           : V2{kosinus(w0) * h.x * .9f, sinus(w0) * h.z * .85f}));
        nachschub--;
        if (g >= 0) ge[g].matt = true, da++;
    }
    if (!starke.empty() && takt % 80 == 0 && (!schuebe || schub < schuebe) && (boss.art == BA::Keiner || (boss.z != BZ::Auftritt && boss.z != BZ::Wandel && boss.z != BZ::Befreit)) && int(warteschlange.size()) <= 3 + 2 * spielerzahl()) {
        const float a = zufall.f(0, 6.283f);  // erst die Kleinen, dann stapft einer von den Starken herein
        const V2 h = feldHalb();
        if (const int g = erzeuge(starke.back(), feldMitte() + V2{kosinus(a) * h.x * .9f, sinus(a) * h.z * .85f}); g >= 0) {
            auto& q = ge[size_t(g)];
            const bool golem = riesig(q.art);  // die sind schon groß
            q.gross = true, q.mal *= golem ? 1.f : 1.5f, q.dick = golem ? 0 : .32f, q.leben = q.maxLeben = golem ? q.maxLeben : q.maxLeben * 5 / 2;
            melde(EA::Starker, q.pos, float(int(q.art)));
            starke.pop_back(), da++;
        }
    }
    if (boss.art != BA::Keiner) {
        if (boss.z != BZ::Befreit || boss.t < (arenaDa() && arenaDa()->danach != BA::Keiner && !zweiter ? 150 : 210)) return;  // erst noch freuen
        if (arenaDa() && arenaDa()->danach != BA::Keiner && !zweiter) {
            zweiter = true, haltepunkt = 0;
            return bossStarten(arenaDa()->danach);
        }
    }
    if (fahnenZahl()) {
        if (daheim() < fahnenZahl()) {  // solange noch eine fehlt, kommen immer neue Kobolde aus dem Lager
            // wer lange braucht, hat es mit immer weniger Kobolden zu tun
            const int voll = std::max(1, int(std::lround(((spielerzahl() > 1 ? .8f : .3f) + 1.3f * spielerzahl()) *
                                                         w.stufe[int(stufe)].anzahl)) -
                                             (hart() ? 0 : std::max(0, fahnenZeit / (30 * TAKT) - 1)));
            const int mehr = hart() ? voll * (spielerzahl() + 1) / 2 : voll;  // Hardcore: das Lager wird nie leer
            if (da < mehr && takt % (hart() ? 45 / spielerzahl() : 45) == 0) {
                Art a = Art::Kobold;
                bool neu = !warteschlange.empty();
                if (neu) a = warteschlange.back(), warteschlange.pop_back();
                float w0 = zufall.f(0, 6.283f);
                int g = erzeuge(a, plan.kampf[kampf].lager + V2{kosinus(w0), sinus(w0)} * 2.4f);
                if (g >= 0) ge[g].matt = !neu;
            }
            return;
        }
        for (Art a : warteschlange) teamPunkte += anteil(a);
        warteschlange.clear();
        for (auto& g : ge)  // alle Fahnen daheim: die Kobolde geben auf
            if (g.lebt && !steht(g.art) && g.z != GZ::Schlaeft) melde(EA::Staub, g.pos, 1), g.lebt = false;
        da = 0;
    }
    if (!warteschlange.empty()) {
        if (da < (dunkel() ? 5 + 4 * spielerzahl() : 14 + 2 * spielerzahl()) &&
            takt % (dunkel() ? 14 : 24) == 0) {  // aus den Löchern geht es schnell
            float w0 = zufall.f(0, 6.283f);
            Art a = warteschlange.back();
            warteschlange.pop_back();
            V2 h = feldHalb();
            const Ding* loch = dunkel() ? offenesLoch() : nullptr;
            if (amTor()) {  // sie kommen alle von rechts, das Tor steht links
                erzeuge(a, feldMitte() + V2{h.x - 1, sinus(w0) * h.z * .8f});
                return;
            }
            erzeuge(a, loch ? loch->loch + V2{kosinus(w0), sinus(w0)} * .6f
                            : feldMitte() + V2{kosinus(w0) * h.x * .85f, sinus(w0) * h.z * .8f});
        }
        return;
    }
    if (dunkel()) {  // solange ein Loch offen ist, kommen einzelne Nachzügler
        if (da < 1 + spielerzahl() && takt % 200 == 0)
            if (int g = erzeuge(Art::Knochling, offenesLoch()->loch); g >= 0) ge[g].matt = true;
        return;
    }
    trugTakt();
    if (schub > 0 && da <= 1 + spielerzahl()) return nachschubStarten();
    if (da == 0 && starke.empty()) {
        trugAlle();
        bool mehr = welle + 1 < int(wellen().size());
        const bool weiter = nurPlatz < 0 && (mehr || (level && kampf + 1 < int(plan.kampf.size())));
        // Arena: nach jeder geschafften Welle ein Punkt für jeden, nach dem Boss dazu ein Herz
        if (weiter && arenaDa() && pfadWelle < arenaWelle()) {
            if (!mehr) teamPunkte = teamZiel(), aufstieg();
            pfadWelle = arenaWelle(), offen = 1;
        }
        if (offen > 0 && weiter) {
            auswahlStarten();
            return;
        }
        if (mehr) {
            if (arenaDa()) haltepunkt = pech = 0, zweiter = false;
            for (auto& p : sp)
                if (p.aktiv && p.z != SZ::Blase) p.leben = std::min(p.maxLeben, p.leben + 2);
            torHalt = std::min(torVoll, torHalt + w.tor.repariert);
            welleStarten(welle + 1);
        } else if (level) {  // Platz geschafft: der Staub fliegt davon, der Weg ist frei
            melde(EA::PlatzFrei, feldMitte(), float(kampf));
            zweiter = false;
            if (plan.arena) haltepunkt = pech = 0;
            ruhe();
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && sp[i].z == SZ::Blase) befreie(i, -1);
            const V2 hier = feldMitte();
            kampf = -1;
            kampfZahl++;
            federDazu(hier);  // in den Wolken
            if (nurPlatz >= 0 || (plan.arena && kampfZahl >= int(plan.kampf.size()))) {  // in der Arena zählt der letzte Boss, nicht der Weg danach
                gewonnen = true;
                melde(EA::Sieg, hier);
                return;
            }
            if (kampfZahl < int(plan.kampf.size()) && laenge(plan.kampf[kampfZahl].f.mitte() - hier) < .1f) {
                atem = 200;  // gleich geht es hier weiter
                for (auto& p : sp)
                    if (p.aktiv) p.leben = std::min(p.maxLeben, p.leben + 4);
            }
            welle = imPlatz = ohneWeiter = pech = haltepunkt = torKaputt = 0;
        } else {
            gewonnen = true;
            melde(EA::Sieg, {});
        }
    }
}

bool Welt::gegnerBei(V2 p, float weit, bool sichtbar) const {
    return std::any_of(ge.begin(), ge.end(), [&](auto& g) {
        return g.lebt && !steht(g.art) && g.z != GZ::Schlaeft && laenge(g.pos - p) < weit &&
               (!sichtbar || gerade(p, g.pos));
    });
}

// Die Herzleiste ist voll: Alle bekommen ein Herz dazu, sind wieder gesund und aus ihren Blasen befreit. Der Kampf läuft weiter.
void Welt::aufstieg() {
    teamPunkte -= teamZiel();
    teamStufe++;
    melde(EA::Aufstieg, {}, float(teamStufe));
    for (auto& p : sp)
        if (p.aktiv) {
            if (!p.gelernt && !plan.arena) p.gelernt = true, p.wahl = 0, melde(EA::Wechsel, p.pos, float(&p - sp.data()), elementVon(p));  // beim ersten Mal kommt die Waffe dazu
            p.maxLeben += w.auf.herz;
            p.leben = p.maxLeben;
            p.schutz = std::max(p.schutz, 90);
            if (p.z == SZ::Blase) befreie(int(&p - sp.data()), -1), p.leben = p.maxLeben;
            melde(EA::Heilung, p.pos);
        }
}

bool Welt::tausche(int i, int wahl) {
    auto& p = sp[size_t(i)];
    if (!p.aktiv || !p.gelernt || p.held == Held::Schnitzer || wahl == p.wahl || wahl < 0 || wahl >= p.waffen) return false;
    if (!waffenRuhe() && std::exchange(p.getauscht, true)) return false;
    p.wahl = wahl, p.kombo = p.ladung = p.wut = 0, p.voll = p.halten = false;
    melde(EA::Wechsel, p.pos, float(i), elementVon(p));
    return true;
}
// Arena, nach jeder Welle: Jeder wählt einen der drei Wege
void Welt::auswahlStarten() {
    ruhe();
    wahlZeit = 1;
    melde(EA::Auswahl, {});
    for (auto& p : sp) {
        if (!p.aktiv) continue;
        p.gewaehlt = pfadRat(int(&p - sp.data())) < 0, p.zeiger = 0;
        while (p.zeiger < PFADE - 1 && p.pfad[size_t(p.zeiger)] >= PFAD_STUFEN) p.zeiger++;
        p.laeuft = p.halten = p.rennt = p.voll = false;
        p.ladung = p.graebt = p.kraftlauf = 0;
        p.anvisiert = -1;
        p.schub = p.gleit = {};
        if (p.z == SZ::Blase) befreie(int(&p - sp.data()), -1);
        p.rettet = p.oeffnet = -1;
        p.z = SZ::Frei;
        p.t = 0;
    }
}

void Welt::ruhe() {
    for (auto& s : gs) s.lebt = false;
    for (auto& z : zo) z.lebt = false;
    for (auto& f : fa) f.lebt = false;
    for (auto& q : pf) q.lebt = false;
    for (auto& p : sp) p.mut = 0;
    kugel.lebt = false, nachschub = 0;
    for (int i = 0; i < MAX_SPIELER; i++) kraftWeg(i);
    for (auto& f : wu) f.lebt = false;
    for (auto& f : gf) f.lebt = false;
    for (auto& g : ge)
        if (g.art == Art::Wurzel || g.art == Art::Ball) g.lebt = false;
    for (auto& s : steine) s.t = -1;
    for (auto& p : sp) p.stein = false, p.schuetze = -1;
    for (auto& d : dinge)
        if (d.art == DA::Katapult) d.wer = -1, d.spannt = 0;
    for (auto& p : sp) p.fest = 0;
}

void Welt::auswahl(const std::array<Eingabe, MAX_SPIELER>& ein) {
    wahlZeit++;
    bool fertig = true;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv) continue;
        const auto& e = ein[i];
        auto hoch = [](const Eingabe& q) { return q.weg.z < -.5f || q.kreuz == 0; };
        auto runter = [](const Eingabe& q) { return q.weg.z > .5f || q.kreuz == 2; };
        if (!p.gewaehlt) {
            if (hoch(e) && !hoch(p.vorher)) p.zeiger = (p.zeiger + 2) % 3;
            if (runter(e) && !runter(p.vorher)) p.zeiger = (p.zeiger + 1) % 3;
            // Kurz gesperrt, damit niemand aus Versehen wählt. Nach einer Minute gilt, was markiert ist.
            if ((e.ok && !p.vorher.ok && wahlZeit > wahlSperre()) || wahlZeit > 60 * TAKT) {
                if (p.pfad[size_t(p.zeiger)] >= PFAD_STUFEN) {  // der ist schon ganz fertig
                    if (wahlZeit > 60 * TAKT) p.gewaehlt = true;
                    p.vorher = e, fertig = false;
                    continue;
                }
                p.gewaehlt = true;
                pfadPlus(i, p.zeiger);
                melde(EA::Gewaehlt, p.pos, float(i));
            }
        }
        p.vorher = e;
        fertig &= p.gewaehlt;
    }
    if (!fertig) return;
    wahlZeit = 0;
    if (--offen > 0) auswahlStarten();
}

std::array<int, MAX_SPIELER> auszeichnungen(const Welt& w) {
    std::array<int, MAX_SPIELER> r;
    r.fill(-1);
    auto wert = [&](const Spieler& p, int a) {
        const int v[7] = {p.geblockt, p.befreit * 3, p.geheilt, p.besiegt, p.kombis * 2, p.fallen * 2, p.pfahl / 2};
        return v[a];
    };
    // Immer die deutlichste Leistung zuerst: Anteil am Team, mal einem kleinen Bonus für viel davon
    bool weg[7]{};
    for (int runde = 0; runde < w.spielerzahl(); runde++) {
        float best = 0;
        int bi = -1, ba = 0;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (w.sp[i].aktiv && r[i] < 0)
                for (int a = 0; a < 7; a++) {
                    if (weg[a] || !wert(w.sp[i], a)) continue;
                    float alle = 0;
                    for (auto& q : w.sp)
                        if (q.aktiv) alle += wert(q, a);
                    float x = wert(w.sp[i], a) / alle * std::min(1.f, .3f + wert(w.sp[i], a) / 12.f);
                    if (x > best) best = x, bi = i, ba = a;
                }
        if (bi < 0) break;
        r[bi] = ba == 6 ? 8 : ba;  // 6 und 7 sind die Orden für alle, die nichts davon haben
        weg[ba] = true;
    }
    for (int i = 0; i < MAX_SPIELER; i++)
        if (w.sp[i].aktiv && r[i] < 0) r[i] = w.sp[i].verloren < 4 ? 6 : 7;
    return r;
}

// Niemand läuft durch Gegner. Rolle und Sprungzauber führen hindurch, danach schiebt es den Helden sanft heraus.
void Welt::koerperTrennen() {
    for (auto& p : sp) {
        if (p.aktiv && p.z == SZ::Blase)
            moorRand(p.pos, .6f), bachRand(p.pos, .6f), lichtRand(p.pos, .6f), rollRand(p.pos, .6f), schlachtRand(p.pos, .6f), dsRand(p.pos, .6f), loRand(p.pos, .6f), mbRand(p.pos, .6f), gaRand(p.pos, .6f), suRand(p.pos, .6f), teRand(p.pos, .6f), sgRand(p.pos, .6f), spRand(p.pos, .6f), lfRand(p.pos, .6f), sfRand(p.pos, .6f), wlRand(p.pos, .6f), fuRand(p.pos, .6f), lrRand(p.pos, .6f), eiRand(p.pos, .6f), frRand(p.pos, .6f), zgRand(p.pos, .6f), drRand(p.pos, .6f), dfRand(p.pos, .6f);  // Freunde müssen herankommen
        if (!p.aktiv || p.z == SZ::Blase) continue;
        if (wurfFliegt(int(&p - sp.data()))) continue;  // über dem Graben gibt es keinen Boden
        if (p.z == SZ::Rolle) {  // durch Gegner ja, durch Teiche, Bäume und Geräte nicht
            dingeFest(p.pos, .45f, norm(p.pos - stand[int(&p - sp.data())]), p.y), bachRand(p.pos, .45f),
                lichtRand(p.pos, .45f), rollRand(p.pos, .45f), schlachtRand(p.pos, .45f), dsRand(p.pos, .45f), loRand(p.pos, .45f), mbRand(p.pos, .45f), gaRand(p.pos, .45f), suRand(p.pos, .45f), teRand(p.pos, .45f), flRand(p.pos, .45f), sgRand(p.pos, .45f), spRand(p.pos, .45f), lfRand(p.pos, .45f), sfRand(p.pos, .45f), wlRand(p.pos, .45f), fuRand(p.pos, .45f), lrRand(p.pos, .45f), eiRand(p.pos, .45f), frRand(p.pos, .45f), fwRand(p.pos, .45f), zgRand(p.pos, .45f), drRand(p.pos, .45f), dfRand(p.pos, .45f);
            continue;
        }
        for (auto& g : ge) {
            if (!g.lebt || g.z == GZ::Entsteht || g.art == Art::Wurzel || g.flach || g.gekickt || fliegt(g) ||
                dahin(g) || g.rutscht)
                continue;
            if (g.art == Art::Ball && (g.sorte == BS::Apfel || g.sorte == BS::Riesig || g.z == GZ::Ansage)) continue;
            if (p.y > .9f && (!schwer(g.art) || g.art == Art::Kipp) && !g.riese) continue;  // über kleine Gegner hinweg
            V2 d = p.pos - g.pos;
            float l = laenge(d), r = koerper(g) + (g.riese ? .9f : 0);  // zwei Riesen brauchen mehr Platz
            if (l >= r || g.platt > 0) continue;
            if (p.kraft == Kr::Riese && !steht(g.art) && !schwer(g.art) && !g.riese) continue;  // da tritt er drauf
            V2 n = l > 1e-3f ? norm(d) : p.blick;
            p.pos = p.pos + n * std::min(r - l, .15f);
            if (steht(g.art) || g.art == Art::Teil) continue;
            if (l < r - .12f) weck(int(&g - ge.data()));  // nur streifen weckt noch niemanden
            g.pos = g.pos - n * (std::min(r - l, .15f) * (schwer(g.art) ? .05f : .2f));
            imFeld(g.pos, .5f);
        }
        imFeld(p.pos, .5f);
        dingeFest(p.pos, .45f, norm(p.pos - stand[int(&p - sp.data())]), p.y), bachRand(p.pos, .45f), lichtRand(p.pos, .45f), rollRand(p.pos, .45f), schlachtRand(p.pos, .45f), dsRand(p.pos, .45f), loRand(p.pos, .45f), mbRand(p.pos, .45f), gaRand(p.pos, .45f), suRand(p.pos, .45f), teRand(p.pos, .45f), flRand(p.pos, .45f), sgRand(p.pos, .45f), spRand(p.pos, .45f), lfRand(p.pos, .45f), sfRand(p.pos, .45f), wlRand(p.pos, .45f), fuRand(p.pos, .45f), lrRand(p.pos, .45f), eiRand(p.pos, .45f), frRand(p.pos, .45f), fwRand(p.pos, .45f), zgRand(p.pos, .45f), drRand(p.pos, .45f), dfRand(p.pos, .45f);
        imFeld(p.pos, .3f);  // ein Schneehaufen oder Podest am Rand schiebt niemanden vom Weg
    }
    if (level)
        for (auto& g : ge)
            if (g.lebt && !steht(g.art) && g.art != Art::Wurzel && g.art != Art::Teil && !fliegt(g) && !g.steckt)
                if (dingeFest(g.pos, .4f, g.blick); !g.frosch) bachRand(g.pos, .4f), lichtRand(g.pos, .4f), rollRand(g.pos, .4f), schlachtRand(g.pos, .4f), suRand(g.pos, .4f);
}

void Welt::tick(const std::array<Eingabe, MAX_SPIELER>& ein) {
    ereignisse.clear();
    takt++;
    if (wahlZeit > 0) {
        auswahl(ein);
        return;
    }
    std::array<int, MAX_SPIELER> geladen;
    for (int i = 0; i < MAX_SPIELER; i++) geladen[i] = sp[i].energie / 50;
    for (int i = 0; i < MAX_SPIELER; i++) stand[i] = sp[i].pos;
    for (int i = 0; i < MAX_SPIELER; i++) spieler(i, ein[i]);
    const bool viele = spielerzahl() > 2;  // dann etwas mehr Abstand, sonst sieht man sich nicht mehr. Wer untätig dasteht, macht sich nicht breit
    for (int i = 0; i < MAX_SPIELER; i++)  // Helden stehen nie ineinander
        for (int k = i + 1; k < MAX_SPIELER; k++) {
            auto &p = sp[i], &q = sp[k];
            if (!p.aktiv || !q.aktiv || p.z == SZ::Blase || q.z == SZ::Blase || wurfTraegt(i) == k || wurfTraegt(k) == i || wurfFliegt(i) || wurfFliegt(k)) continue;
            V2 d = q.pos - p.pos;
            float l = laenge(d);
            const float nah = (viele && spiel.art != SA::Licht && (p.computer || takt - p.regt < 90) && (q.computer || takt - q.regt < 90) ? 1.1f : .9f) + .72f * (p.gross + q.gross - 2);
            if (l >= nah) continue;
            V2 r = l > 1e-3f ? norm(d) : V2{1, 0};
            p.pos = p.pos - r * ((nah - l) * .2f);
            q.pos = q.pos + r * ((nah - l) * .2f);
            imFeld(p.pos, .5f);
            imFeld(q.pos, .5f);
        }
    const bool lahm = zeitlupe() && takt % 4;
    // Während Klappers Kopf kegelt, laufen die Gegner dem Körper nach. Der ist leer, da tut ihm nichts weh
    const auto tausch = [&] {
        for (auto& p : sp)
            if (p.aktiv && p.z == SZ::Kegeln) std::swap(p.pos, p.ziel);
    };
    tausch();
    for (int i = 0; i < MAX_GEGNER && !lahm; i++) gegner(i);
    tausch();
    koerperTrennen();
    geschosseUndZonen();
    ksVoll = false;
    wuerfeUndFallen();
    pfaehleTakt();
    wegeTakt();
    kraftTakt();
    if (taschen) helfertierTakt();
    if (edel) diaTakt();
    if (roll.da) rollPhysik();
    if (level) bruchTakt(), lastTakt(), fallenTakt(), flutTakt(), schlotTakt(), sandTakt(), schafTakt(), pilzTakt(), teichTakt(), wolkeTakt(), klangTakt(), zweiTakt(), mumienTakt(), krokoTakt(), irrTakt(), knotenTakt(), gleisTakt(), herdeTakt(), stachelTakt(), stapfTakt(), sturmTakt(), oasenTakt(), podestTakt(), dingeTakt(), baeumeTakt(), bueschelTakt(), karrenTakt(), waldTakt(), torTakt(), katapultTakt();
    if (boss.art != BA::Keiner && wellenPause <= 0 && (!zeitlupe() || takt % 2 == 0)) bossTakt();
    if (boss.art != BA::Keiner ? !zeitlupe() || takt % 2 == 0 : !lahm) gefahrenTakt();
    for (auto& p : sp)  // Netz für seltene Fälle: getroffen und im selben Takt versunken, verschluckt oder geworfen
        if (p.aktiv && p.leben <= 0 && p.z != SZ::Blase) p.leben = 0, p.z = SZ::Blase, p.t = p.ladung = 0, p.sinkt = 0, melde(EA::Blase, p.pos, float(&p - sp.data()));
    federnTakt();
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && sp[i].energie / 50 > geladen[i]) melde(EA::Bereit, sp[i].pos, float(i));
    if (arenaDa()) arenaTakt();
    ablauf();
    wertungTakt();
    if (imDorf()) dorfTakt();  // zuletzt, damit niemand in ein Hindernis gezogen wird
}

uint32_t pruefsumme(const Welt& w, uint32_t h) {
    const auto dazu = [&](uint32_t n) { h = (h ^ n) * 16777619u, h ^= h >> 15; };
    const auto zahl = [&](float f) { dazu(std::bit_cast<uint32_t>(f)); };
    dazu(w.zufall.s), dazu(uint32_t(w.takt)), dazu(uint32_t(w.kampf + 1)), dazu(uint32_t(w.kampfZahl)), dazu(uint32_t(w.versuche)), dazu(uint32_t(w.spiel.t)), dazu(uint32_t(w.spiel.runde));
    for (auto& p : w.sp)
        if (p.aktiv) zahl(p.pos.x), zahl(p.pos.z), zahl(p.y), zahl(p.blick.x), zahl(p.blick.z), dazu(uint32_t(p.leben)), dazu(uint32_t(p.z)), dazu(uint32_t(p.energie)), dazu(uint32_t(p.punkte));
    for (auto& g : w.ge)
        if (g.lebt) zahl(g.pos.x), zahl(g.pos.z), dazu(uint32_t(g.leben)), dazu(uint32_t(g.art));
    if (w.boss.art != BA::Keiner) dazu(uint32_t(w.boss.leben)), dazu(uint32_t(w.boss.t)), dazu(uint32_t(w.boss.angriff + 1));
    return h;
}

}  // namespace sim
