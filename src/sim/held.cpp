// Helden: Eingaben, Angriffe, Abwehr, Kombis. Ablauf, Gegner und Geschosse stehen in sim.cpp.
#include "sim.h"
#include <algorithm>
#include <cmath>
#include <utility>
namespace sim {
static int mal(float a) { return std::max(1, int(std::lround(a))); }
constexpr int SERIE_ZEIT = 80, SERIE_VOLL = 5, MUERBE = 180, SCHILD_RUHE = 90;

// Runas Schild: schluckt eine Menge, dann zerplatzt er mit einer Druckwelle und kommt nach einer Weile wieder. In Ruhe heilt er
float Welt::schildHaelt(int i) const {
    constexpr float MEHR[STUFEN] = {1.7f, 1.3f, 1, .8f};
    return w.k.schild_haelt * MEHR[int(stufe)] * (ist(i, Held::Ritter, WAECHTER) ? 1.4f : 1.f);
}
void Welt::schildTraegt(int i, float schaden) {
    auto& p = sp[i];
    if (p.held != Held::Ritter || p.schildAus || p.schildKnallt) return;
    p.schildWeg += schaden, p.schildRuhe = SCHILD_RUHE;
    p.schildKnallt = p.schildWeg >= schildHaelt(i);  // geknallt wird erst, wenn er selbst an der Reihe ist
}
void Welt::schildTakt(int i) {
    auto& p = sp[i];
    if (p.held != Held::Ritter) return;
    if (p.schildAus > 0 && --p.schildAus == 0) p.schildWeg = 0, melde(EA::SchildHeil, p.pos, float(i));
    if (p.schildRuhe > 0) p.schildRuhe--;
    else if (!p.schildAus) p.schildWeg = std::max(0.f, p.schildWeg - schildHaelt(i) / 240);
    if (!p.schildKnallt) return;
    p.schildKnallt = false, p.schildAus = int(w.k.schild_aus);
    if (p.z == SZ::Schild) p.z = SZ::Frei, p.t = 0;
    p.schutz = std::max(p.schutz, 50);
    melde(EA::SchildPlatzt, p.pos, w.k.schild_weit, El::Kein, {float(i), 0});
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[g].lebt && ge[g].z != GZ::Entsteht && abstand(ge[g], p.pos) < w.k.schild_weit) {
            schadeGegner(g, mal(w.k.schild_knall), ge[g].pos - p.pos, 9, i, Ha::Nah);
            if (ge[g].lebt && ge[g].art != Art::Teil) betaeube(g, int(w.k.schild_betaeubt)), ge[g].haltVon = i;
        }
}
int Welt::ladezeit(int i) const {
    return int(ist(i, Held::Ritter, HAMMER) ? w.k.laden_hammer : w.k.laden);
}
int Welt::abwehrZeit(int i) const {
    float z = sp[i].held == Held::Ritter      ? w.k.stoss_pause
              : sp[i].held == Held::Magier    ? w.k.kuppel_pause
              : sp[i].held == Held::Schnitzer ? w.k.pfahl_pause
              : sp[i].held == Held::Klapper   ? w.k.haufen_pause
              : ist(i, Held::Schuetze, NETZ)  ? w.k.netz_pause
              : ist(i, Held::Schuetze, BOMBE) ? w.k.meister_pause
                                              : w.k.wurf_pause;
    return int(z);
}
float Welt::schutzRadius(int i) const {
    float r = ist(i, Held::Ritter, WAECHTER) ? w.k.waechter_schutz : w.k.schild_schutz;
    return r;
}
float Welt::wurfRadius(int i) const {
    float r = ist(i, Held::Schuetze, NETZ)    ? w.k.netz_radius
              : ist(i, Held::Schuetze, BOMBE) ? w.k.meister_radius
                                              : w.k.bombe_radius;
    return r;
}
V2 Welt::wurfZiel(int i) const { return sp[i].ziel; }

// ---------- Treffer und Zustände ----------
void Welt::betaeube(int i, int dauer) {
    auto& g = ge[i];
    if (!g.lebt || g.art == Art::Ball || g.z == GZ::Entsteht || dauer <= 0 || g.flach || g.gekickt || unten(g) || loeweSitzt(g) || (krokoFest(g) && g.zahl == 4) || knotenFest(g) || kroeteRund(g) || schneckeOben(g) || spinneOben(g) || wehrlos(g) || (g.art == Art::Igel && g.zahl == 1)) return;
    if (g.art == Art::Teil) {
        boss.treffer += 2;
        return bossWanken(dauer * w.br.wankBetaeubt);
    }
    if (g.z == GZ::Betaeubt && g.dauer - g.t > dauer) return;
    if (g.art == Art::Kroete && g.zahl >= 5) g.zahl = 0;  // mitten im Bauchklatscher
    g.z = GZ::Betaeubt;
    g.t = 0;
    g.dauer = dauer;
}

void Welt::einfrieren(int i, int von) {
    auto& g = ge[i];
    if (!g.lebt || g.eis > 0 || steht(g.art) || g.flach || g.gekickt || unten(g) || dahin(g) || loeweSitzt(g) || kroeteRund(g)) return;
    if (g.art == Art::Teil) {  // friert nicht ein, wankt aber und glitzert
        g.kaelte = 0;
        g.frost = 90;
        if (von >= 0 && sp[von].held == Held::Magier) g.muerbe = MUERBE;
        g.haltVon = von;
        boss.treffer += 3;
        bossWanken(w.br.wankEis);
        gutschrift(von, 2);
        melde(EA::Gefroren, g.pos);
        return;
    }
    g.kaelte = g.brand = 0;
    g.eis = int(g.art == Art::Krieger ? w.k.eis_dauer / 2 : w.k.eis_dauer);
    if (ksVoll && kann(von, Kann::Glut)) g.eis = g.eis * 3 / 2;
    if (von >= 0 && sp[von].held == Held::Magier) g.muerbe = g.eis + MUERBE;  // Pimms Eis macht mürbe: Danach tut ihm von allen alles mehr weh
    g.haltVon = von;
    if (g.z == GZ::Ansage) g.z = GZ::Pause, g.t = 0, g.dauer = 22;
    gutschrift(von, 2);
    melde(EA::Gefroren, g.pos);
}

void Welt::element(int i, El el, int von) {
    auto& g = ge[i];
    if (!g.lebt || steht(g.art) || g.flach || kugelt(g.art) || unten(g) || loeweSitzt(g)) return;
    if (el == El::Feuer && g.art == Art::Teil && panzerDa()) return;  // am Panzer brennt nichts, und Glut würde sein Gelb verdecken
    if (el == El::Feuer) {
        if (!g.brand) melde(EA::Brand, g.pos);
        g.brand = int(w.k.feuer_brand) * 40;
        g.brandVon = von, g.glut = false;
    } else if (el == El::Eis && g.eis <= 0) {
        g.brand = 0;
        g.frost = std::max(g.frost, int(w.k.eis_langsam));
        if (++g.kaelte >= w.k.eis_treffer) einfrieren(i, von);
    }
}

void Welt::kombiMelden(int i, Ko k, int vorbereitet, int von) {
    ge[i].kombiPause = int(w.k.kombi_pause);
    melde(EA::Kombi, ge[i].pos, float(k));
    for (int p : {vorbereitet, von}) {
        if (p < 0) continue;
        gutschrift(p, 5);
        sp[p].kombis++;
        sterneDazu(p, 6);
        if (vorbereitet == von) break;
    }
}

// Feste Tabelle: Zustand am Gegner + Art des Treffers. Liefert, mit wie viel der Schaden malgenommen wird.
float Welt::kombi(int i, int von, Ha art, El el) {
    auto& g = ge[i];
    if (art == Ha::Neben) return 1;
    int held = wer(von);
    float f = 1;
    if (g.markiert > 0 && held >= 0 && held != g.markVon) f = w.k.markiert_mehr;
    if (g.kombiPause > 0) return f;
    auto mehr = [&](float k) { f *= k; };
    auto ringsum = [&](float r, auto tu) {
        for (int k = 0; k < MAX_GEGNER; k++)
            if (k != i && ge[k].lebt && ge[k].z != GZ::Entsteht && abstand(ge[k], g.pos) < r) tu(k);
    };
    bool fest = g.eis > 0 || g.netz > 0 || g.z == GZ::Betaeubt;
    if (g.eis > 0 && (art == Ha::Nah || el == El::Feuer)) {
        g.eis = 0;
        mehr(art == Ha::Nah ? w.k.kombi_splittern : w.k.kombi_dampf);
        kombiMelden(i, art == Ha::Nah ? Ko::Splittern : Ko::Dampf, g.haltVon, held);
        melde(EA::Splittern, g.pos, 0, el);
        ringsum(2.4f, [&](int k) {  // Splitter treffen und bremsen die Nachbarn
            ge[k].frost = std::max(ge[k].frost, 60);
            schadeGegner(k, 2, ge[k].pos - g.pos, 3, still(von), Ha::Neben);
        });
    } else if (fest && art == Ha::Pfeil) {
        g.eis = 0;  // der Treffer sprengt das Eis, ein Netz hält weiter
        mehr(w.k.kombi_volltreffer);
        kombiMelden(i, Ko::Volltreffer, g.haltVon, held);
    } else if (g.brand > 0 && !(g.glut && held == g.brandVon) && (art == Ha::Nah || (art == Ha::Knall && el != El::Feuer))) {
        bool ball = art == Ha::Knall;
        mehr(ball ? w.k.kombi_feuerball : w.k.kombi_funkenflug);
        kombiMelden(i, ball ? Ko::Feuerball : Ko::Funkenflug, g.brandVon, held);
        g.brand = 0;
        ringsum(2.6f, [&](int k) { element(k, El::Feuer, g.brandVon); });
    }
    return f;
}

void Welt::schadeGegner(int i, int schaden, V2 richtung, float stoss, int von, Ha art, El el) {
    auto& g = ge[i];
    if (g.lebt && unten(g) && art == Ha::Knall) buddlerRaus(i, 140);  // eine Bombe holt ihn aus dem Sand
    if (!g.lebt || g.z == GZ::Entsteht || dahin(g)) return;
    if (g.z == GZ::Schlaeft && kampf >= 0 && !platz().drin(g.pos)) return;  // schläft im Versteck daneben: Geweckt stünde er draußen, und keiner käme an ihn heran
    if (nurLuft(g)) return trugPlatzt(i);
    if (schummel.stark) schaden *= 5;
    weck(i);
    int held = wer(von);
    if (el == El::Eis && gluehend(g)) kaeferKalt(i, 90);  // zisch!
    if (g.art == Art::Haufen && (juTreffer(i, held) || klangTreffer(i, held) || btGlockeTreffer(i, held))) return;
    if (g.art == Art::Haufen)
        for (size_t d = 0; d < dinge.size(); d++)
            if (dinge[d].art == DA::Bruch && dinge[d].wer == i && !dinge[d].fertig) return bruchTreffer(int(d), von);
    if (g.art == Art::Haufen) {  // zerfällt sofort, zählt für das dritte Levelziel, gibt aber keine Punkte
        g.lebt = false;
        gesammelt += plan.sammeln == DA::Haufen;
        for (auto& d : dinge)
            if (d.art == DA::Haufen && d.wer == i) d.fertig = true;
        if (von >= 0) sterneDazu(von, 3);
        melde(EA::Haufen, g.pos);
        return;
    }
    if (g.art == Art::Baum) {  // jeder Schlag klopft Staub heraus, egal wie stark
        if (art == Ha::Neben || g.blitz > 0) return;
        g.blitz = 10;
        melde(EA::Treffer, g.pos, 1);
        if (von >= 0) sterneDazu(von, 3);
        if (--g.leben > 0) return;
        g.lebt = false;
        gesammelt += plan.sammeln == DA::Baum;
        for (auto& d : dinge)
            if (d.art == DA::Baum && d.wer == i) d.fertig = true, d.t = 0;
        gutschrift(held, 5);
        lege(g.pos + V2{-.9f, 1.3f});
        lege(g.pos + V2{.9f, 1.3f});
        melde(EA::BaumFrei, g.pos);
        return;
    }
    if (g.art == Art::Kroete && (bsTreffer(i, schaden, richtung, held, art) || kroeteTreffer(i, held, richtung, art))) return;
    if (g.art == Art::Ball) return ballGetroffen(i, richtung, stoss, held, art);
    if (g.art == Art::Wagen) return wagenGetroffen(i, schaden, held, art);
    if (g.art == Art::Wurzel) {  // auch hier zählt jeder Schlag gleich
        if (art == Ha::Neben || g.blitz > 0) return;
        g.blitz = 9;
        if (aufgabe() == ZS::Wurzel && g.knoten < 0) {  // die soll sich verknoten, nicht zerhauen lassen
            zielPrallt(g.pos, held, richtung, true);
            return;
        }
        melde(EA::Treffer, g.pos, 1);
        if (von >= 0) sterneDazu(von, 3);
        if (--g.leben > 0) return;
        g.lebt = false;
        for (int k = 0; k < MAX_GEFAHREN; k++)
            if (gf[k].von == i || k == g.knoten) gf[k].lebt = false;
        if (g.quelle >= 0) dinge[g.quelle].fertig = true, gesammelt += plan.sammeln == DA::Wurzel;
        gutschrift(held, 5);
        melde(EA::WurzelWeg, g.pos, g.knoten >= 0 ? 1.f : 0.f);
        if (bossKampf()) bossWanken(g.knoten >= 0 ? .3f : .12f);
        return;
    }
    if (g.art == Art::Berg || g.riese) {  // nur ein Stampfer hilft
        if (g.blitz <= 0 && art != Ha::Neben) melde(EA::Abprall, g.pos), g.blitz = 5;
        return;
    }
    bool ganz = g.art == Art::Teil;
    // Nur ein Riese haut durch den Schild. Beim Verwandeln hilft auch das nicht
    if (((ganz && bossSchild()) || starkSchild(g)) && (boss.z == BZ::Wandel || held < 0 || sp[held].kraft != Kr::Riese)) {
        if (art == Ha::Neben) return;
        if (g.blitz <= 0) melde(EA::SchildKling, g.pos, float(held), El::Kein, richtung);
        g.blitz = 5;
        return;
    }
    if (ganz && (boss.z == BZ::Auftritt || boss.z == BZ::Wandel || boss.z == BZ::Zieht || boss.z == BZ::Befreit)) {
        if (g.blitz <= 0) melde(EA::Abprall, g.pos);
        g.blitz = 5;
        return;
    }
    if (ganz && panzerHaelt(i, held, art, richtung)) return;
    if (bandeGetroffen(i, richtung, stoss, held, art, schaden)) {
        if (el == El::Eis) element(i, el, held);  // Kälte kommt auch durch den Deckel
        return;
    }
    const bool geholt = art == Ha::Pfeil && fliegt(g);  // Pfeile holen den Flatterling aus der Luft
    if (geholt) schaden *= 2;
    bool taumel = art != Ha::Neben;
    const bool muerbe = g.muerbe > 0;  // vor dem Splittern nachsehen
    float f = kombi(i, von, art, el) * (muerbe ? w.k.muerbe_mehr : 1.f);
    if (g.art == Art::Golem) f *= schnauft(g) ? 1.5f : .7f;
    if (art != Ha::Neben) traumTreffer(i, f);  // Brennen weckt keinen und verschenkt den doppelten Schlag nicht
    if (igelNacktIst(g)) f *= 1.6f;
    if (g.art == Art::Maulwurf && g.zahl == 3) f *= 1.7f;  // sitzt neben seiner Karre
    if (g.art == Art::Hagelritter || g.art == Art::Papierdrache) f *= 1.5f;  // ohne Panzer, an der Schnur
    if (g.art == Art::Troll) f *= trollOffen(g) ? 1.4f : .8f;  // jetzt steckt seine Keule fest
    if (g.sand > 0 || stachelSteckt(g) || (g.art == Art::Loewe && g.zahl == 4) || (g.art == Art::Spinne && g.zahl == 2)) f *= 2;  // steckt fest oder liegt auf dem Rücken
    if (g.art == Art::Mumie) f *= mumieHaelt(g, richtung);
    if (g.art == Art::Kroko) f *= krokoHaelt(g);
    if (g.art == Art::Knoten) f *= knotenHaelt(g);
    if (g.art == Art::Kipp) f *= .5f;  // auf den Rücken springen hilft viel mehr
    if (taumel && f == 1 && (g.z == GZ::Betaeubt || g.eis > 0)) f = 1.5f;
    if (ganz && ritterTreffer(i, held, richtung, art, f)) {
        if (el == El::Eis) element(i, el, held);
        return;
    }
    if (ganz) dracheTreffer(i, f), koenigTreffer(i, f), ruedigerTreffer(i, f), kzTreffer(i, schaden, f), gmTreffer(f), btTreffer(f), grTreffer(f), eigenKling(i, held, art, richtung);
    if (ganz && boss.art == BA::Brummelyeti) f *= 1 - .45f * yeti.masse;  // der Schnee polstert
    if (ganz && boss.z == BZ::Wanken && boss.lohn) f *= 1.4f;             // Lohn fürs Mitdenken
    if (ganz && boss.z == BZ::Wanken && held >= 0 && art <= Ha::Zauber) f *= ruhigerSchlag(held, schaden);
    if (ganz ? boss.puste && !boss.lohn : g.puste && g.z == GZ::Pause && !riesig(g.art)) f *= ganz && boss.z == BZ::Wanken ? 1.25f : 1.5f;  // außer Atem nach der großen Attacke
    if (taumel && held >= 0 && sp[held].mut > 0) f *= sp[held].mutMal;
    ksGross = false;
    float rest = 0;
    if (held >= 0 && art == Ha::Pfeil && sp[held].held == Held::Schuetze) {  // Finn: Je mehr Pfeile nacheinander treffen, desto stärker
        auto& p = sp[held];
        rest = float(schaden) * f * w.k.serie_mehr * float(p.serie);
        if (p.serieZeit < SERIE_ZEIT - 3 && p.serie < SERIE_VOLL && ++p.serie == SERIE_VOLL) melde(EA::SerieVoll, p.pos, float(held));
        p.serieZeit = SERIE_ZEIT;
    }
    schaden = ksSchaden(von, mal(schaden * f), art);
    if (rest > 0) schaden += int(rest + zufall.f(0, 1));  // so kleine Zahlen ließen sich sonst nur wegrunden
    if (held >= 0 && gold(held, Gold::Waffe)) schaden += zufall.f(0, 1) < float(schaden) * (erwacht(held) ? VOLL_STARK : GOLD_STARK);  // so kleine Zahlen ließen sich sonst nur wegrunden
    const int chef = begleitet(held);
    if (chef >= 0) {  // der Mensch ist der Held: Seine Computerfreunde hauen sanfter zu, je mehr es sind. Der Rest hinter dem Komma ist Glück
        constexpr float HAUT[4] = {1, .8f, .54f, .36f};
        schaden = int(float(schaden) * HAUT[begleiter()] + zufall.f(0, 1));
    }
    if (chef >= 0 && (ganz || g.gross || riesig(g.art)) && laenge(sp[size_t(chef)].pos - g.pos) < 9 && zufall.n() % 12) schaden = std::min(schaden, (ganz ? boss.leben : g.leben) - 1);  // den letzten Schlag am Großen lassen sie meist ihm
    if ((art != Ha::Neben || von < 0) && schaden > 0) melde(EA::Zahl, g.pos, float(schaden), el, {float(i), ksGross ? 1.f : art == Ha::Neben ? 2.f : 0.f});
    if (!g.matt) gutschrift(held, std::min(schaden, ganz ? boss.leben : g.leben));
    if (held >= 0) sp[size_t(held)].haute += std::min(schaden, ganz ? boss.leben : g.leben);
    if (!ganz) g.leben -= schaden;
    if (ganz && taumel) boss.treffer++;
    if (g.dieb == 3 && held >= 0) g.dieb = 0, g.frist = 200;  // wendet sich vom Tor ab
    g.blitz = taumel ? 8 : 3;
    if (taumel) g.geschubst = held;
    if (!ganz) g.schub = g.schub + norm(richtung) * (schwer(g.art) ? stoss * .4f : stoss);
    melde(EA::Treffer, g.pos, float(schaden), el);
    if (von >= 0) sterneDazu(von, 3);
    // Weg des Angriffs: Aufgeladenes brennt nach. Mit dem Eisstab hält dafür das Eis länger, siehe einfrieren
    if ((ganz || g.leben > 0) && ksVoll && kann(held, Kann::Glut) && elementVon(sp[size_t(held)]) != El::Eis) element(i, El::Feuer, held), g.glut = true;
    if (ganz) {
        element(i, el, held);
        bossTreffer(schaden);
        return;
    }
    if (g.leben <= 0) {
        if (sockeFaellt(i, held)) return;
        if (g.art == Art::Wicht) {
            if (g.stapel > 1) {  // der unterste ist weg, die anderen stehen noch
                g.stapel--, g.leben = g.maxLeben;
                besiegt++, teamPunkte += g.matt ? 0 : anteil(g.art);
                melde(EA::Staub, g.pos, .8f);
                return;
            }
            g.leben = 1, g.gleich = 24, g.gleichVon = held;  // er saust noch ein Stück davon
            return;
        }
        if (g.art == Art::Kipp) return kippBricht(i, held);
        geschafft(i, held);
        if (g.art == Art::Murmel) {
            melde(EA::Staub, g.pos, .7f + .15f * float(g.stapel));
            return murmelTeilt(i, richtung);
        }
        if (g.gross) lege(g.pos + V2{-.6f, 0}, true), lege(g.pos + V2{.6f, 0}, false, Fund::Stern);  // die Starken lassen immer etwas liegen
        if (arenaDa() && !g.matt && zufall.n() % 18 == 0) lege(g.pos, false, zufall.n() % 3 ? Fund::Stern : Fund::Herz);
        melde(EA::Staub, g.pos, g.art == Art::Golem || g.art == Art::Troll ? 1.8f : g.art == Art::Krieger ? 1.4f : 1.f);
    } else if (geholt) {
        betaeube(i, 80);
    } else if (taumel && !schwer(g.art) && g.z != GZ::Betaeubt && !stachelSteckt(g) && !wehrlos(g) && !(g.art == Art::Topfling && ungedeckt(g))) {
        g.z = GZ::Pause;
        g.t = 0;
        g.dauer = 22;
        if (g.art == Art::Kobold && art == Ha::Nah && stufe > Stufe::Leicht && !g.dieb && !amTor()) {
            // zweimal kurz hintereinander getroffen: springt zurück und streckt die Zunge heraus
            if (takt - g.trefferTakt < 60 && takt > g.hakenRuhe && g.eis <= 0 && g.netz <= 0) {
                g.schub = norm(richtung) * 21.f;
                g.dauer = 50, g.hakenRuhe = takt + 200;
                melde(EA::Haken, g.pos, float(i));
            }
            g.trefferTakt = takt;
        }
        if (g.art == Art::Schuetz && takt > g.hakenRuhe && g.eis <= 0 && g.netz <= 0) {  // springt weg, sobald ihm jemand zu nahe kommt
            g.schub = fluchtweg(g) * 28.f;
            g.dauer = 40, g.hakenRuhe = takt + 280;
            melde(EA::Haken, g.pos, float(i));
        }
    }
    element(i, el, held);
}

void Welt::knall(V2 pos, float r, int schaden, El el, float stoss, int von) {
    melde(EA::Explosion, pos, r, el);
    ksQuelle = el == El::Bombe ? Quelle::Sonst : Quelle::A;  // sonst knallt nur Pimms geladene Kugel
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[g].lebt && abstand(ge[g], pos) < r + .3f)
            schadeGegner(g, schaden, ge[g].pos - pos, stoss, still(von), Ha::Knall, el);
    ksQuelle = Quelle::Raten;
    if (von >= 0) pfaehleTreffen(pos, r, von);
}

void Welt::heile(int i, int um, int von) {
    auto& p = sp[i];
    if (!p.aktiv || p.z == SZ::Blase || p.leben >= p.maxLeben) return;
    um = std::min(um, p.maxLeben - p.leben);
    p.leben += um;
    if (von >= 0) sp[von].geheilt += um;
    gutschrift(von, 4 * um);
    melde(EA::Heilung, p.pos);
    if (von >= 0 && ist(von, Held::Magier, LICHT)) melde(EA::LichtHeil, p.pos, float(i), El::Licht, {float(von), 0});
}

void Welt::schadeSpieler(int i, int schaden, V2 von, int angreifer) {
    auto& p = sp[i];
    if (angreifer >= 0 && nurLuft(ge[angreifer])) return trugPlatzt(angreifer);  // tut nie weh
    if (p.aktiv && p.z == SZ::Haufen && !p.voll && p.fest <= 0 && angreifer >= 0) p.geblockt++, gutschrift(i, 2), melde(EA::Block, p.pos);  // sie hauen auf leere Knochen
    if (!p.aktiv || p.z == SZ::Blase || p.schutz > 0) return;
    V2 d = norm(von - p.pos);
    auto gehalten = [&](int wer, bool perfekt) {
        auto& r = sp[wer];
        r.geblockt++;
        if (!perfekt && r.z == SZ::Schild) schildTraegt(wer, float(schaden));  // im richtigen Augenblick gehoben kostet es nichts
        sterneDazu(int(&r - sp.data()), perfekt ? 15 : 4);
        r.wut = std::min(8, r.wut + (perfekt ? 2 : 1));
        gutschrift(wer, perfekt ? 6 : 3);
        if (angreifer >= 0 && ge[angreifer].lebt && kugelt(ge[angreifer].art))
            kick(angreifer, ge[angreifer].pos - r.pos, 8, wer);
        else if (angreifer >= 0 && ge[angreifer].lebt && ge[angreifer].art == Art::Ball)
            ballGetroffen(angreifer, r.blick, 6, wer, Ha::Nah);
        else if (angreifer >= 0 && ge[angreifer].lebt) {
            betaeube(angreifer, perfekt ? 110 : int(w.k.schild_betaeubt));
            ge[angreifer].haltVon = wer;
            ge[angreifer].schub = ge[angreifer].schub + norm(ge[angreifer].pos - r.pos) * 7.f;
        }
    };
    bool ansturm = p.held == Held::Ritter && p.z == SZ::Rolle;
    if (p.huelle && !(p.z == SZ::Schild && punkt(d, p.blick) > -.35f)) {  // die Seifenhülle platzt, und ihm ist nichts passiert
        p.huelle = false, p.huelleZeit = 0, p.schutz = 45, p.geblockt++;
        melde(EA::Pfad, p.pos, float(i), El::Kein, {float(Kann::Huelle), 0});
        return dornen(i, angreifer);
    }
    if ((p.z == SZ::Schild && punkt(d, p.blick) > -.35f) || (ansturm && punkt(d, p.rolle) > .1f)) {
        bool perfekt = !ansturm && p.t < w.k.schild_fenster;
        melde(perfekt ? EA::PerfekterBlock : EA::Block, p.pos + p.blick * .7f);
        p.schub = p.schub - d * (perfekt ? 0.f : 2.f);
        gehalten(i, perfekt);
        return;
    }
    for (int k = 0; k < MAX_SPIELER; k++)  // Freunde stehen im Schutz eines erhobenen Schilds
        if (k != i && sp[k].aktiv && sp[k].z == SZ::Schild && laenge(sp[k].pos - p.pos) < schutzRadius(k)) {
            p.schutz = 20;
            melde(EA::Block, p.pos + d * .6f);
            gehalten(k, false);
            return;
        }
    if (erwacht(i) && zufall.f(0, 1) < VOLL_PRALLT) {  // die erwachte Rüstung: jeder vierte Treffer prallt ab
        p.schutz = 40, p.geblockt++;
        melde(EA::GoldPrallt, p.pos + d * .5f, float(i));
        return dornen(i, angreifer);
    }
    float s = schaden * zielWucht() * w.stufe[int(stufe)].schaden * w.stufe[int(stufe)].team[std::max(0, spielerzahl() - 1)] *
              (1 - w.held[int(p.held)].ruestung) * (1 - w.k.pfad_schutz * float(p.pfad[size_t(Pf::Schutz)])) * (p.engel ? .5f : 1) *
              (helfer ? .6f : 1) * arenaStark(.4f) * arenaWucht() * wolkenWucht() *
              (p.kraft != Kr::Riese  ? 1
               : parade.z != PZ::Aus ? .35f
                                     : .5f);
    for (auto& z : zo)
        if (z.lebt && z.art == ZA::Kuppel && laenge(z.pos - p.pos) < z.r) {
            s *= 1 - w.k.kuppel_haelt;
            melde(EA::Block, p.pos + d * .6f);
            gutschrift(z.besitzer, 2);
            break;
        }
    int e = int(s);  // Rest als Glück: halber Schaden heißt, dass jeder zweite halbe Treffer nur schubst
    if (zufall.f(0, 1) < s - e) e++;
    if ((hart() || zielArt() == ZM::Voll) && p.leben == p.maxLeben) e = std::min(e, p.leben - 1);  // volle Herzen halten immer einen Treffer aus
    if (plan.arena) e = std::min(e, std::max(2, int(float(p.maxLeben) * (hart() ? .7f : .45f))));  // auch in Welle 30 wirft kein einziger Treffer um
    if (zielArt() == ZM::Voll && !hart()) {  // ein Boss nimmt nie fast alle Herzen auf einmal: sonst weiß niemand, was da war
        constexpr std::array TEIL{.25f, .34f, .5f};
        e = std::min(e, std::max(2, int(std::lround(float(p.maxLeben) * TEIL[size_t(stufe)]))));
    }
    if (e && !p.computer) schummel.treffer++;
    if (schummel.heil) e = 0;
    p.leben -= e;
    p.verloren += e;
    if (e) p.serie = p.serieZeit = 0;
    p.schutz = 60;
    p.schub = p.schub - d * (p.kraft == Kr::Riese ? 1.5f : 5.f) * (erwacht(i) ? VOLL_STEHT : 1.f);
    if (e) melde(EA::Schmerz, p.pos, float(e), El::Kein, von);
    dornen(i, angreifer);
    if (p.leben <= 0 && kann(i, Kann::Goldherz) && !p.goldWeg) {  // einmal je Welle steht er einfach wieder auf
        p.goldWeg = true, p.leben = std::max(2, p.maxLeben / 3), p.schutz = 150;
        melde(EA::Pfad, p.pos, float(i), El::Kein, {float(Kann::Goldherz), 3});
        return;
    }
    if (p.leben <= 0 && erwacht(i) && !p.funkeWeg) {  // Goldfunke: einmal je Kampf platzt die Blase von selbst, das kostet keine Feder
        p.funkeWeg = true, p.leben = p.maxLeben / 2, p.schutz = 150;
        melde(EA::GoldFunke, p.pos, float(i));
        return;
    }
    if (p.leben <= 0) {
        if (klapperFaellt(i)) return;
        p.leben = 0;
        p.z = SZ::Blase, schummel.blasen++, p.blasen++;
        p.t = p.ladung = 0, p.voll = false;
        p.anvisiert = p.rettet = p.oeffnet = -1;
        p.rettung = 0;
        melde(EA::Blase, p.pos, float(i));
    } else if (e && p.z != SZ::Spezial && p.kraft != Kr::Riese) {
        p.z = SZ::Getroffen;
        p.t = 0, p.voll = false;  // sonst wäre der nächste kurze Schlag geschenkt aufgeladen
    }
    if (p.z == SZ::Blase || p.z == SZ::Getroffen) lastFaellt(i);  // sofort, nicht erst im nächsten Takt
}

// Vorher hieß dort jeder zweite Treffer Blase, egal wie hart. Nur Pimms Kuppel half: Gruppen ohne ihn kamen auf 0 bis 30 %, mit ihm auf 60 bis 100 %
float Welt::wolkenWucht() const {
    return plan.wolke ? w.k.wolken_wucht : 1;
}

// ---------- Anvisieren ----------
// Einmal drücken: der nächste Gegner bleibt das Ziel, bis er besiegt ist, dann kommt der nächste. Noch einmal: einer
// weiter, gibt es keinen anderen: aus. Halten: aus.
// Hat ein Boss gerade einen wunden Punkt offen, kommt der zuerst. Schließt er sich, springt das Ziel auf den Boss.
// Staubhaufen zählen nicht, sonst hinge der Blick nach dem Kampf an einem Haufen in der Ferne.
bool Welt::ersterZiel(int i, float weit) {
    auto& p = sp[i];
    p.wund = false, p.fixWeg = 0;
    const int b = bossKampf() ? boss.vorn() : -1;
    float nah = weit;
    V2 q;
    for (int n = 0; b >= 0 && ge[b].lebt && zielpunkt(n, q); n++)
        if (const float l = laenge(q - p.pos); l < nah) nah = l, p.wund = true, p.wundOrt = q;
    p.anvisiert = p.wund ? b : zielFuer(p.pos, p.blick, weit, -1.1f, false);
    return p.anvisiert >= 0;
}
void Welt::anvisieren(int i, const Eingabe& e, bool neuF, bool neuN) {
    auto& p = sp[i];
    auto gut = [&](int g, float weit) {
        return ge[g].lebt && !steht(ge[g].art) && !ge[g].flach && !ge[g].gekickt && !unten(ge[g]) &&
               (ge[g].z != GZ::Entsteht || ge[g].art == Art::Teil) && abstand(ge[g], p.pos) < weit;
    };
    // Steigt jemand aus und der Computer übernimmt, lässt er los. Er drückt nie L und käme sonst nie von diesem Gegner weg
    if (p.computer && !e.fix && !neuN) p.anvisiert = -1, p.fixHalten = 0;
    if (p.anvisiert < 0) p.wund = false;
    int alt = p.anvisiert;
    const bool altWund = p.wund;
    const V2 altOrt = p.wundOrt;
    if (p.wund) {  // Er wandert mit, oder er ist zu
        float nah = 2.2f;
        V2 q, neu{};
        for (int n = 0; bossKampf() && zielpunkt(n, q); n++)
            if (const float l = laenge(q - altOrt); l < nah) nah = l, neu = q;
        p.wund = nah < 2.2f && ge[p.anvisiert].lebt && laenge(neu - p.pos) < 24;
        if (p.wund) p.wundOrt = neu, p.fixWeg = 0;
    }
    // Das Ziel bleibt, bis es besiegt oder weit weg ist. Wer kurz untertaucht oder in die Luft springt, bleibt es auch
    if (p.anvisiert >= 0 && !p.wund) {
        const auto& g = ge[p.anvisiert];
        p.fixWeg = gut(p.anvisiert, 24) ? 0 : p.fixWeg + 1;
        if (!g.lebt || steht(g.art) || g.flach || abstand(g, p.pos) > 24 || p.fixWeg > 150)
            ersterZiel(i, 11);
    }
    // Kurz getippt bleibt es an, der nächste Tipp nimmt den nächsten Gegner. Gehalten gilt es, bis man loslässt
    if (!e.fix && p.fixHalten >= FIX_HALTEN) p.anvisiert = -1, p.wund = false, alt = -1;
    p.fixHalten = e.fix ? p.fixHalten + 1 : 0;
    if (p.fixHalten >= FIX_HALTEN && p.anvisiert < 0) ersterZiel(i, 14);
    neuN |= neuF;
    if (neuN && p.anvisiert < 0)
        ersterZiel(i, 14);
    else if (neuN) {  // reihum im Uhrzeigersinn. Offene wunde Punkte: erst alle, dann alle Gegner, dann von vorn
        std::vector<V2> punkte;
        V2 q;
        for (int n = 0; bossKampf() && zielpunkt(n, q); n++)
            if (laenge(q - p.pos) < 14 && ge[boss.vorn()].lebt) punkte.push_back(q);
        size_t dran = punkte.size();  // welcher davon gerade
        for (size_t n = 0; n < punkte.size() && p.wund; n++)
            if (laenge(punkte[n] - p.wundOrt) < .01f) dran = n;
        const auto winkel = [&](int g) { return arctan2(ge[g].pos.x - p.pos.x, ge[g].pos.z - p.pos.z); };
        const auto belegt = [&](int g) { return std::any_of(punkte.begin(), punkte.end(), [&](V2 o) { return laenge(o - ge[g].pos) < .5f; }); };  // da ist der Punkt schon
        const float w0 = p.wund ? 4.f : winkel(p.anvisiert);
        float best = 99;
        int b = -1;
        for (int g = 0; g < MAX_GEGNER; g++)
            if ((g != p.anvisiert || p.wund) && gut(g, 14) && !belegt(g)) {
                float d = w0 - winkel(g);
                if (d <= 0) {
                    if (!punkte.empty()) continue;  // einmal herum
                    d += 6.2832f;
                }
                if (d < best) best = d, b = g;
            }
        const auto punkt = [&](size_t n) { p.wund = true, p.wundOrt = punkte[n], p.anvisiert = boss.vorn(); };
        if (p.wund && dran + 1 < punkte.size())
            punkt(dran + 1);
        else if (b >= 0)
            p.wund = false, p.anvisiert = b;
        else if (!punkte.empty() && !(p.wund && punkte.size() == 1))
            punkt(0);
        else
            p.anvisiert = -1, p.wund = false;
        p.fixWeg = 0;
    }
    if (p.anvisiert >= 0 && (p.anvisiert != alt || p.wund != altWund || (p.wund && laenge(p.wundOrt - altOrt) > 2.2f))) melde(EA::Anvisiert, zielOrt(i), float(i));
    bool zielt = laenge(e.ziel) > .4f;
    p.halten = p.anvisiert >= 0 || zielt || e.fix;
    if (p.z != SZ::Frei && p.z != SZ::Schild && p.z != SZ::Angriff && p.z != SZ::Rolle && p.z != SZ::Luft) return;
    if (zielt)
        p.blick = norm(e.ziel);
    else if (const int k = btGlockeNah(i); k >= 0 && p.z == SZ::Angriff)
        p.blick = norm(btGlocke(k) - p.pos);  // Bertas Glocke geht vor
    else if (p.anvisiert >= 0 && laenge(zielOrt(i) - p.pos) > .1f)  // auch beim Rennen, Rollen und Springen
        p.blick = norm(zielOrt(i) - p.pos);
}

// ---------- Angriffe ----------
// Auf Leicht und Mittel: Liegt der Boss am Boden, zählt ein einfacher Schlag nach einer Pause mehr. So kommen auch Kinder voran, die langsam drücken,
// und schnelles Drücken bringt nie weniger. Aufgeladene Schläge brauchen das nicht
float Welt::ruhigerSchlag(int i, int schaden) {
    auto& p = sp[i];
    const auto& h = w.held[int(p.held)];
    if (p.computer || stufe > Stufe::Mittel || schaden > int(float(h.schaden) * 1.5f) + 1) return 1;
    const float pause = float(takt - std::exchange(p.koTakt, takt)) / (1.3f * float(h.takt));
    return std::clamp(pause, 1.f, stufe == Stufe::Leicht ? 2.5f : 1.8f);
}
// Wer dreimal hintereinander knapp vor einem Gegner ins Leere haut, soll es erfahren. Steht einer in Reichweite, lag es an etwas anderem
void Welt::knappDaneben(int i, bool traf, float weit) {
    auto& p = sp[i];
    float nah = 1e9f;
    for (auto& g : ge)
        if (g.lebt && g.z != GZ::Entsteht && g.z != GZ::Schlaeft && g.art != Art::Haufen && g.art != Art::Teil) nah = std::min(nah, abstand(g, p.pos));
    if (traf || nah < weit || kampf < 0) return void(p.knapp = 0);
    if (nah > weit + 1.8f || ++p.knapp < 3) return;
    p.knapp = 0;
    melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_NAEHER), 1});
}
// Ausrichtung schon beim Ausholen: anvisierter Gegner, sonst gedrückte Richtung, sonst der nächste Gegner rundum.
void Welt::angriffStarten(int i, V2 weg) {
    auto& p = sp[i];
    const auto& h = w.held[int(p.held)];
    const auto& a = w.waffe[p.wahl];
    bool nah = p.held == Held::Ritter || p.held == Held::Schnitzer, stick = laenge(weg) > 0 && !p.halten;
    p.z = SZ::Angriff;
    p.t = p.merken = 0;
    p.rennt = false;
    if (stick) p.blick = norm(weg);
    for (int k = 0; k < MAX_SPIELER; k++)  // ein Schlag daneben löst einen Freund aus den Wurzeln
        if (k != i && sp[k].aktiv && sp[k].fest > 0 && laenge(sp[k].pos - p.pos) < 2.6f) losreissen(k, i);
    if (spiel.art == SA::Tennis)  // im Apfel-Tennis dreht er sich von selbst zum heranfliegenden Apfel
        for (auto& g : ge)
            if (g.lebt && g.art == Art::Ball && g.z == GZ::Ansage && laenge(g.pos - p.pos) < 5)
                p.blick = norm(g.pos - p.pos), stick = false;
    if (spiel.art == SA::Wuermchen && !stick) {  // ohne Stick schnappt er nach dem nächsten Glühwürmchen
        float nah = 2.1f;
        for (auto& q : wuerm.w)
            if (const float l = laenge(q.pos - p.pos); q.da && q.wer < 0 && q.ruhe <= 0 && l < nah && l > .1f) nah = l, p.blick = norm(q.pos - p.pos);
    }
    const int glocke = btGlockeNah(i);
    int z = glocke >= 0 ? -1 : p.anvisiert;
    if (z < 0 && glocke < 0)
        z = zielFuer(p.pos, p.blick, (p.held == Held::Ritter ? a.reichweite + .8f : h.reichweite + (nah ? .6f : 0)) * (1 + ksWert(i, KS::Weit)),
                     p.halten ? .9f
                     : nah    ? (stick ? .1f : -1.1f)
                              : .9f);  // ohne Anvisieren nur ein kleines Stück, sonst fliegt der Schuss, wohin man schaut
    const V2 wo = z >= 0 ? z == p.anvisiert ? zielOrt(i) : ge[z].pos : p.pos;
    if (z >= 0) p.blick = norm(wo - p.pos);
    if (glocke >= 0) {  // mit einem Schritt zur Glocke
        const V2 d = btGlocke(glocke) - p.pos;
        p.blick = norm(d);
        if (nah) p.schub = p.schub + p.blick * (std::clamp(laenge(d) - 1.f, 0.f, 1.3f) / .119f);
    }
    if (p.held != Held::Ritter) return;
    p.kombo = p.voll ? 0 : p.komboZeit > 0 ? p.kombo % 3 + 1 : 1;
    p.komboZeit = a.takt + 24;
    float abstand = p.wahl == WAECHTER ? 1.7f : .15f + (z >= 0 ? p.wunder() ? .6f : koerper(ge[z]) : 0);  // Speer bleibt auf Abstand
    float schritt = z >= 0     ? std::clamp(laenge(wo - p.pos) - abstand, 0.f, p.anvisiert >= 0 ? 1.5f : .9f)
                    : p.halten || glocke >= 0 ? 0.f
                               : .3f;
    p.schub = p.schub + p.blick * (schritt / .119f);  // Ausfallschritt, Schub klingt nach dieser Strecke ab
}

// Aufgeladener Angriff, je Richtung anders
void Welt::kraftschlag(int i) {
    auto& p = sp[i];
    const auto& h = w.held[int(p.held)];
    const float st = ladKraft(i), fern = 1 + ksWert(i, KS::Weit), gr = fern;
    El el = elementVon(p);
    melde(EA::Kraftschlag, p.pos, float(i), el, p.blick);
    if (p.held == Held::Schnitzer) return trommeln(i);
    if (p.held == Held::Klapper) {
        if (ist(i, Held::Klapper, KEGLER)) return kegelStarten(i, p.blick, true);
        return armWerfen(i, true);
    }
    auto rund = [&](V2 m, float r, float schaden, float stoss, Ha art, int stumm) {
        for (int g = 0; g < MAX_GEGNER; g++)
            if (ge[g].lebt && ge[g].z != GZ::Entsteht && abstand(ge[g], m) < r + .3f) {
                schadeGegner(g, mal(schaden * st), ge[g].pos - m, stoss, i, art);
                if (stumm) betaeube(g, stumm), ge[g].haltVon = i;
            }
        melde(EA::Welle2, m, r, el);
        pfaehleTreffen(m, r, i);
    };
    if (p.held == Held::Ritter) {
        melde(EA::Wucht, p.pos + p.blick * 1.2f);
        if (!p.gelernt)
            rund(p.pos, w.k.kraft_radius * gr, w.k.kraft_schaden, 7, Ha::Nah, 0);
        else if (p.wahl == KLINGE)
            rund(p.pos, w.k.klinge_radius * gr, w.k.klinge_schaden, 7, Ha::Nah, 0);
        else if (p.wahl == HAMMER)
            rund(p.pos + p.blick * 1.3f, w.k.beben_radius * gr, w.k.beben_schaden, 9, Ha::Nah, int(w.k.beben_betaeubt));
        else {  // Speerstoß durch die ganze Reihe
            float weit = w.k.stich_weite * gr;
            for (int g = 0; g < MAX_GEGNER; g++) {
                V2 d = ge[g].pos - p.pos;
                float l = punkt(d, p.blick);
                if (ge[g].lebt && l > 0 && l - ge[g].dick < weit &&
                    std::fabs(d.x * p.blick.z - d.z * p.blick.x) < 1.f + ge[g].dick)
                    schadeGegner(g, mal(w.k.stich_schaden * st), p.blick, 11, i, Ha::Nah);
            }
            pfaehleTreffen(p.pos, weit, i, p.blick, .9f);
        }
    } else if (p.held == Held::Magier) {
        if (el == El::Licht) {  // Lichtwelle: heilt Freunde, stößt Gegner weg
            rund(p.pos, w.k.licht_radius * gr, 3, 9, Ha::Zauber, 0);
            for (int k = 0; k < MAX_SPIELER; k++)
                if (k != i && sp[k].aktiv && laenge(sp[k].pos - p.pos) < w.k.licht_radius * gr)
                    heile(k, mal(w.k.licht_heilt * st), i);
        }  // dazu eine dicke Kugel, die beim ersten Treffer oder am Ende platzt
        schiesse(GA::Zauber, p.pos + p.blick * .7f, p.blick * (ZAUBER_TEMPO * .9f), int(50 * fern),
                 mal((el == El::Feuer   ? w.k.feuer_schaden
                      : el == El::Eis   ? w.k.eis_schaden
                      : el == El::Licht ? w.k.licht_schaden
                                        : h.schaden * w.k.orb_kraft) *
                     st),
                 i, 0, el, true);
        melde(EA::Zauber, p.pos, 1, el);
    } else {
        bool scharf = ist(i, Held::Schuetze, SCHARF);
        schiesse(GA::Pfeil, p.pos + p.blick * .6f, p.blick * (scharf ? 27.f : 21.f), int((scharf ? 62 : 48) * fern),
                 mal(h.schaden * (scharf ? w.k.scharf_kraft : w.k.pfeil_kraft) * st), i, scharf ? 9 : 3, El::Kein,
                 true);
        const V2 quer{p.blick.z, -p.blick.x};
        for (int s : {-1, 1})  // Dreifachschuss
            if (!scharf)
                schiesse(GA::Pfeil, p.pos + p.blick * .6f, norm(p.blick + quer * (s * w.k.faecher_winkel)) * 21.f, int(44 * fern), mal(h.schaden * w.k.faecher_kraft * st), i, 1,
                         El::Kein, true);
        melde(EA::Schuss, p.pos, 1);
    }
}

// Schildstoß: A bei erhobenem Schild. Die Wächterin gibt gehaltene Schläge zurück.
void Welt::stoss(int i) {
    auto& p = sp[i];
    bool wacht = ist(i, Held::Ritter, WAECHTER);
    float r = wacht ? 2.6f : 1.4f;
    p.schutz = std::max(p.schutz, 2);
    p.pos = p.pos + p.blick * (11.f * DT);
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[g].lebt && ge[g].z != GZ::Entsteht && !(p.gestossen >> g & 1)) {
            V2 d = ge[g].pos - p.pos;
            if (abstand(ge[g], p.pos) > r || punkt(norm(d), p.blick) < .1f) continue;
            p.gestossen |= 1ull << g;
            schadeGegner(g, int(w.k.stoss_schaden) + (wacht ? p.wut : 0), p.blick, 11.f, i, Ha::Nah);
            betaeube(g, int(w.k.stoss_betaeubt));
            ge[g].haltVon = i;
            melde(EA::Stoss, p.pos + p.blick * .8f, wacht ? float(p.wut) : 0);
        }
    pfaehleTreffen(p.pos, r, i, p.blick, .1f);
    if (p.t < STOSS_ENDE) return;
    p.z = SZ::Frei;
    p.wut = 0;
}

void Welt::sprung(int i, V2 weg) {
    auto& p = sp[i];
    p.rolle = laenge(weg) > 0 ? norm(weg) : p.blick;
    if (!p.halten) p.blick = p.rolle;
    p.ladung = p.yFrisch = 0;
    spurtPause(i);
    if (darfGraben(i)) return eingraben(i, weg);
    if (p.held == Held::Magier) {
        melde(EA::Teleport, p.pos);
        const V2 von = p.pos;
        p.pos = p.pos + p.rolle * 3.8f;
        imFeld(p.pos, .5f);
        if (level && kampf < 0 && plan.blatt.empty() && plan.treibsand.empty())  // nicht durch die Mauer in einen Gang, aus dem niemand herausfindet
            for (int n = 9; n > 0 && fremd(von, p.pos); n--) p.pos = n > 1 ? von + p.rolle * (.38f * float(n)) : von, imFeld(p.pos, .5f);
        p.schutz = std::max(p.schutz, 20);
        if (p.anvisiert >= 0) p.blick = norm(zielOrt(i) - p.pos);
        melde(EA::Teleport, p.pos);
        return;
    }
    p.z = SZ::Rolle;
    p.t = 0;
    p.gestossen = 0;
    melde(EA::Rolle, p.pos);
}

// ---------- Bomben und Netze ----------
void Welt::werfen(int i) {
    auto& p = sp[i];
    for (auto& f : wu)
        if (!f.lebt) {
            f = Wurf{
                true, ist(i, Held::Schuetze, NETZ), false, p.pos, p.ziel, 0, 16 + int(laenge(p.ziel - p.pos) * 2.2f),
                i};
            break;
        }
    p.abwehrPause = abwehrZeit(i);
}

void Welt::netzWirft(V2 pos, int von) {
    melde(EA::Netz, pos, wurfRadius(von));
    for (int g = 0; g < MAX_GEGNER; g++) {
        if (!ge[g].lebt || ge[g].art == Art::Ball || ge[g].z == GZ::Entsteht || ge[g].flach || ge[g].gekickt ||
            abstand(ge[g], pos) > wurfRadius(von) + .3f)
            continue;
        int d = int(w.k.netz_dauer * (schwer(ge[g].art) ? .6f : 1.f));
        schadeGegner(g, int(w.k.netz_schaden), {}, 0, still(von), Ha::Neben);
        betaeube(g, d);
        if (ge[g].art != Art::Teil) ge[g].netz = d;
        ge[g].haltVon = von;
        sp[von].fallen++;
        gutschrift(von, 2);
    }
}

void Welt::wuerfeUndFallen() {
    for (auto& f : wu) {
        if (!f.lebt || ++f.t < f.dauer) continue;
        f.lebt = false;
        int i = f.besitzer;
        if (f.stinkt) {
            stinkwolke(f.nach, i);
            continue;
        }
        if (f.netz) {
            bool da = false;
            for (auto& g : ge)
                da |= g.lebt && g.art != Art::Ball && g.z != GZ::Entsteht && !g.flach && !g.gekickt &&
                      abstand(g, f.nach) < wurfRadius(i) * .8f;
            if (da) {
                netzWirft(f.nach, i);
                continue;
            }
            int n = 0, alt = -1, frei = -1;  // liegt als Falle, höchstens drei, die älteste verschwindet
            for (int k = 0; k < MAX_FALLEN; k++) {
                if (!fa[k].lebt) {
                    frei = k;
                    continue;
                }
                if (fa[k].besitzer != i) continue;
                n++;
                if (alt < 0 || fa[k].t > fa[alt].t) alt = k;
            }
            int k = n >= NETZE_JE ? alt : frei;
            if (k >= 0) fa[k] = Falle{true, f.nach, 0, i};
            melde(EA::Falle, f.nach);
            continue;
        }
        bool meister = ist(i, Held::Schuetze, BOMBE);
        int vorher = besiegt;
        if (f.klein)
            knall(f.nach, 1.3f, 2, El::Bombe, 4, i);
        else
            knall(f.nach, wurfRadius(i), int(meister ? w.k.meister_schaden : w.k.bombe_schaden), El::Bombe, 8, i);
        sp[i].fallen += besiegt - vorher;
        if (meister && !f.klein)
            for (int k = 0; k < 3; k++) {  // drei kleine Bomben springen heraus
                float a = k * 2.094f + f.nach.x;
                for (auto& n : wu)
                    if (!n.lebt && &n != &f) {
                        V2 z = f.nach + V2{sinus(a), kosinus(a)} * 2.f;
                        imFeld(z, .3f);
                        n = Wurf{true, false, true, f.nach, z, 0, 20, i};
                        break;
                    }
            }
    }
    for (auto& f : fa) {
        if (!f.lebt) continue;
        if (++f.t > 60 * 25) f.lebt = false;
        for (auto& g : ge)
            if (f.lebt && f.t > 10 && g.lebt && g.art != Art::Ball && g.z != GZ::Entsteht && !g.flach && !g.gekickt &&
                abstand(g, f.pos) < .9f) {
                f.lebt = false;
                netzWirft(f.pos, f.besitzer);
            }
    }
}

// ---------- Befreien ----------
int Welt::blaseBei(int i) const {
    int b = -1;
    float nah = w.k.retten_weite;
    for (int k = 0; k < MAX_SPIELER; k++)
        if (k != i && sp[k].aktiv && sp[k].z == SZ::Blase && laenge(sp[k].pos - sp[i].pos) < nah)
            nah = laenge(sp[k].pos - sp[i].pos), b = k;
    return b;
}

float Welt::rettzeit(int i) const {
    float f = sp[i].held == Held::Magier ? w.k.retten_magier : 1.f;
    if (ist(i, Held::Magier, LICHT)) f *= w.k.retten_licht;
    if (gold(i, Gold::Handschuhe)) f *= erwacht(i) ? VOLL_WECKT : GOLD_WECKT;
    return w.k.retten / f;
}

// Sonst weckt sich eine Gruppe endlos gegenseitig auf, und härtere Schläge ändern nichts. Über den Wolken kostet jede Blase schon eine Feder, die Arena hat ihren eigenen Ausgleich
float Welt::blaseDick(int i) const {
    constexpr std::array JE{0.f, 0.f, .35f, .8f};
    if (!level || kampf < 0 || plan.arena || plan.wolke || spiel.art != SA::Keins) return 1;
    return 1 + JE[size_t(stufe)] * float(std::clamp(sp[size_t(i)].blasen - 1, 0, 6));
}
// Die Blase platzt: halbe Herzen, kurz geschützt, und die Druckwelle macht Platz.
void Welt::befreie(int i, int retter) {
    auto& p = sp[i];
    p.z = SZ::Frei;
    p.t = p.ladung = 0;
    p.rettung = 0;
    p.hilfe = 0;
    p.leben = p.maxLeben / 2;
    p.schutz = 120;
    for (int g = 0; g < MAX_GEGNER; g++)
        if (ge[g].lebt && abstand(ge[g], p.pos) < 2.6f) {
            ge[g].schub = ge[g].schub + norm(ge[g].pos - p.pos) * (schwer(ge[g].art) ? 6.f : 12.f);
            betaeube(g, 40);
        }
    if (gaLaeuft()) {  // auch die Staubgeister weichen zurück, sonst sitzt gleich der Retter in der Blase
        garten.ruhe = std::max(garten.ruhe, 2 * TAKT);
        if (retter >= 0) sp[retter].schutz = std::max(sp[retter].schutz, 60);
    }
    if (retter >= 0) {
        sp[retter].befreit++;
        gutschrift(retter, 10);
    }
    melde(EA::Befreit, p.pos, float(i), El::Kein, {float(retter), 0});
}

// ---------- Ein Takt je Held ----------
void Welt::spieler(int i, const Eingabe& roh) {
    auto& p = sp[i];
    if (!p.aktiv) return;
    if (p.z != SZ::Rolle) p.graebt = p.kraftlauf = 0;  // gleich hier: Viele Minispiele kehren weiter unten vorher um
    const auto& h = w.held[int(p.held)];
    Eingabe e = roh;
    if (p.computer && spiel.art != SA::Keins && spiel.art != SA::Fussball && spiel.art != SA::Ritt && spiel.art != SA::Billard && !gewonnen) {  // Computerfreunde entscheiden jeden Takt neu. Im Minispiel wird ihr Stick geglättet, sonst zappeln sie. Beim Fußball, beim Billard und beim Ritt kämen sie damit zu spät
        const auto sanft = [](V2& alt, V2 neu) { return laenge(alt = alt * .75f + neu * .25f) < .02f ? alt = {} : alt; };
        const float will = laenge(e.weg);
        e.weg = sanft(p.ruhigWeg, e.weg);
        if (!p.laeuft && laenge(e.weg) < std::min(.4f, .9f * will)) e.weg = {};  // erst loslaufen, wenn er wirklich weg will
        e.ziel = laenge(e.ziel) < .02f ? p.ruhigZiel = {} : norm(sanft(p.ruhigZiel, e.ziel));
    } else
        p.ruhigWeg = p.ruhigZiel = {};
    if (p.computer && (spiel.art == SA::Keins || spiel.art == SA::Billard || spiel.art == SA::Schiff) && !gewonnen) {
        // Im Kampf wird nichts geglättet, sonst weichen sie zu spät aus. Wer aber eben erst umgekehrt ist und schon wieder zurück will, wartet
        // einen Augenblick, ob er es ernst meint, und länger, wenn es zuletzt nur ein Schrittchen war. Am Rand seines Abstands stünde er sonst nie still
        if (laenge(e.weg) < .2f) p.willKehren = 0;
        else if (const V2 hin = norm(e.weg); !e.eilig && takt - p.gewichen < 6 && punkt(hin, p.richtung) < .5f) e.weg = {};  // eben erst aus der roten Fläche, nicht gleich wieder hinein
        else if (punkt(hin, p.richtung) > -.3f) p.richtung = hin, p.willKehren = 0, p.schritte++;
        else if (e.eilig || takt - p.gekehrt >= 24 || ++p.willKehren > (p.schritte > 5 ? 7 : 16)) p.richtung = hin, p.gekehrt = takt, p.willKehren = p.schritte = 0;
        else {
            if (p.z == SZ::Frei && laenge(e.ziel) < .4f && laenge(e.weg) < .5f) p.blick = hin;  // hinschauen darf er
            e.weg = {};
        }
        if (e.eilig) {  // nach dem Ausweichen kurz draußen bleiben. Bei kleinen Schritten schaut er weiter nach vorn
            p.gekehrt = p.gewichen = takt, p.schritte = 0, p.weicht++;
        } else
            p.weicht = 0;
    } else
        p.weicht = 0;
    const bool nurHilfe = e.hilf && !e.sprung;  // Y am großen Controller rollt und rennt nicht
    e.sprung |= e.hilf;
    float l = laenge(e.weg);
    if (l > 1) e.weg = e.weg * (1 / l);
    if (l < .2f) e.weg = {};
    if (l >= .2f || roh.angriff || roh.abwehr || roh.spezial || roh.sprung || roh.hilf || roh.renn || roh.hoch || roh.fix || roh.item || roh.ok || roh.kreuz >= 0) p.regt = takt;
    const Eingabe v = p.vorher;
    bool neuA = e.angriff && !v.angriff, losA = !e.angriff && v.angriff, neuB = e.abwehr && !v.abwehr,
         neuS = e.spezial && !v.spezial, neuY = e.sprung && !v.sprung, neuR = e.renn && !v.renn,
         neuN = e.naechster && !v.naechster, neuH = e.hoch && !v.hoch;
    p.vorher = e;
    taschenTasten(i, e, v);
    if (p.z != SZ::Luft) {  // getroffen fällt er schnell, über die Kante gelaufen in Ruhe
        const float boden = unter(p.pos, p.y);
        p.vy = 0, p.luft = 0, p.dampf = 0;
        if (p.z == SZ::Frei && p.y > boden + .3f)
            p.eilt = p.rennt, p.rennt = false, p.z = SZ::Luft, p.luft = 1, p.kante = 6, p.schlag = p.gesaust = false, p.saust = 0, p.nochSaus = mehrSpurts(i);
        else
            p.y = std::max(boden, p.y - 9 * DT);
    }
    if (p.rettet >= 0 && sp[size_t(p.rettet)].z != SZ::Blase) p.rettet = -1;  // der Freund ist schon frei, sonst wartet ein Computerfreund ewig
    if (p.last < 0 && klTraegt(i) < 0 && wiTraegt(i) < 0 && !p.itemZielt) p.zielt = 0;
    if (p.itemZielt) {  // rucksack.cpp
        itemZielen(i, e, neuR || neuH || neuY);
        neuA = losA = neuB = neuS = e.angriff = e.abwehr = e.spezial = false;
        if (p.itemZielt) neuY = e.sprung = e.hilf = false;
    }
    if (p.last >= 0 && !p.sinkt && !nass[size_t(i)]) {  // tragen.cpp. Freunden helfen und Truhen öffnen geht weiter
        const bool frei = blaseBei(i) < 0 && dingBei(i) < 0, weicht = p.zielt > 0 && (neuR || neuH || (neuY && frei));
        lastHeld(i, e, neuA, neuY, weicht);
        neuR = weicht && (neuR || (neuY && !nurHilfe));  // Wer gerade zielt, darf wegrollen und behält es in der Hand
        neuB = neuS = losA = e.renn = e.abwehr = e.spezial = false;
        if (blaseBei(i) < 0 && dingBei(i) < 0) neuY = e.sprung = false;
    }
    if (hopser.fliegt[size_t(i)] && hopser.weg[size_t(i)] && hopsHeld(i)) return;  // verschwunden und gleich blinkend wieder da, in jedem Spiel
    if (spiel.art == SA::Ritt && !gewonnen) return e.angriff |= e.hoch, rittHeld(i, e);
    if (spiel.art == SA::Busch && !gewonnen) return buschHeld(i, e, neuA);
    if (spiel.art == SA::Schlitten && !gewonnen) return schlHeld(i, e, neuA || neuH);
    if (esFliegt(i)) return;
    if (vzFliegt() && vzHeld(i, e, neuB || neuH || neuR, neuY)) return;
    if (sandHeld(i) || teichHeld(i)) return;
    if ((!plan.zwei.empty() || !plan.gabel.empty() || !plan.blatt.empty() || !plan.stapf.empty() || boss.art == BA::Grossmaul || boss.art == BA::Granit || hopser.weg[size_t(i)]) && (spiel.art == SA::Keins || bsLaeuft() || zpLaeuft()) && hopsHeld(i)) return;
    if (plan.wolke && drachenHeld(i, e, neuY)) return;
    if (boss.art == BA::DreiWinde && wiHeld(i, e, neuY)) return;
    if (boss.art == BA::Nimbus && niHeld(i, e, neuY)) return;
    if (!zwei.empty() && riesenHeld(i, e, neuH)) return;
    if (!zwei.empty() && (deckeHeld(i, e) || waageHeld(i, e) || ketteHeld(i, e) || kanoneHeld(i, e, neuY))) return;
    if ((!zwei.empty() && frachtHeld(i, e, neuY, neuH)) || hebelHeld(i, neuY)) return;
    if (!zwei.empty() && echoHeld(i, neuY)) neuY = e.sprung = false;
    if (!zwei.empty() && wurfHeld(i, e, neuY, neuH)) return;
    if (sturmHeld(i, e) || zweiHeld(i, e) || mumieHeld(i, e) || krokoHeld(i, e, neuY) || rkHeld(i, e, neuY) || kzHeld(i, e) || gmHeld(i, e, neuY) || grHeld(i, e, neuA, neuH) || (zpLaeuft() && zpHeld(i, e))) return;
    if (gmTraegt(i) >= 0 && neuA) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_HAENDE), 0});
    if (gmTraegt(i) >= 0) neuA = losA = neuS = neuB = neuR = neuY = e.angriff = e.spezial = e.abwehr = e.renn = e.sprung = false, p.ladung = 0;  // beide Hände voll
    if (fmHeld(i, e, neuA)) return;
    if (plan.sturm && seilBei(p.pos) >= 0) {  // gegen diesen Wind rennt niemand
        neuR = e.renn = false;
        if (!e.hilf && blaseBei(i) < 0) neuY = e.sprung = false;
    }
    if (tpLaeuft() && tpHeld(i, neuA, neuH)) return;
    if (buLaeuft() && buHeld(i, e, neuA || neuS || neuY, neuH)) return;
    if (gkLaeuft() && gkHeld(i, e, neuA || neuS || neuY || neuH)) return;
    if (psLaeuft() && (neuA || neuH) && !pst.fertig && wellenPause <= 0) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(neuA ? WK_PST : WK_PSTB), 0});
    if (psLaeuft() && psHeld(i, e)) return;
    if (dnLaeuft()) {  // laufen, rennen, springen, mehr braucht es nicht
        if (hopsHeld(i)) return;
        if (neuA) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_DAGEGEN), 0});
        if (!nurHilfe) neuR |= neuY, e.renn |= e.sprung;  // am kleinen Controller rennt man mit Y
        neuA = losA = neuS = neuB = neuY = e.angriff = e.spezial = e.abwehr = e.sprung = false;
    }
    if (juLaeuft() && jux.art == JU_HUEPFEN && juHuepft(i, e, neuH, neuA)) return;
    if (juLaeuft() && jux.art == JU_TORTEN) {  // A wirft Torten, sonst wird nur gelaufen, gesprungen und gerollt
        juHeld(i, e, neuA);
        if (jux.sahne[size_t(i)] > 60) e.weg = e.weg * .45f;
        neuA = losA = neuS = neuB = neuY = e.angriff = e.spezial = e.abwehr = e.sprung = false;
    }
    if (lrLaeuft() && lrHeld(i, e, neuA, neuH)) return;
    if (fuLaeuft() && fuHeld(i)) return;
    if ((eiLaeuft() || frLaeuft() || fwLaeuft() || zgLaeuft() || dfLaeuft()) && hopsHeld(i)) return;
    if (fwLaeuft()) return fwHeld(i, e, neuA, neuS);
    if (pjLaeuft()) return pjHeld(i, e, neuA, neuH);
    if (plLaeuft() && plHeld(i)) return;
    if (taLaeuft()) return taHeld(i, e, neuA || neuY, neuH || neuR);
    if (spiel.art == SA::Kugel && !gewonnen) return e.renn |= e.sprung && !nurHilfe, skHeld(i, e, neuA || neuH);  // am kleinen Controller rennt man mit Y
    if (spiel.art == SA::Talfahrt && !gewonnen) return fahrtHeld(i, e, neuA || neuY || neuH);
    if (klTraegt(i) >= 0) {  // eine Torte in der Hand: A wirft sie
        if (zielen(i, e, neuA, e.angriff, neuR || neuH || neuY)) klWirft(i);
        neuA = losA = neuS = e.angriff = e.spezial = false;
    }
    if (wiTraegt(i) >= 0) {  // ein Federkissen, ebenso
        if (zielen(i, e, neuA, e.angriff, neuR || neuH || neuY)) wiWirft(i);
        neuA = losA = neuS = e.angriff = e.spezial = false;
    }
    const bool riese = p.kraft == Kr::Riese;  // stampft mit A, alles andere ruht. Y hilft weiter Freunden
    if (riese) neuB = neuS = neuH = e.abwehr = losA = false;
    if (kroneTraegt() == i) {  // mit der Krone auf dem Kopf kann niemand schlagen, nur werfen
        if (neuA && p.z == SZ::Frei) kroneWurf(i);
        neuA = losA = neuS = e.angriff = e.spezial = false;
    }
    if (spiel.art == SA::Licht && licht.pusten && p.z == SZ::Frei) {
        if (neuA) lichtPust(i);
        neuA = losA = neuS = e.angriff = e.spezial = false;
    }
    if (roll.da && rollHeld(i, e, neuA, neuR, neuY)) return;
    if (spiel.art == SA::Tennis && !gewonnen) tennisHeld(i, e, neuA, losA);
    if (spiel.art == SA::Fussball && !gewonnen) fussHeld(i, e, neuA, losA);
    if (spiel.art == SA::Schlacht && spiel.runde && !gewonnen) {  // hier fliegen nur Schneebälle
        if (schlachtHeld(i, e, neuA)) return;
        neuA = losA = neuS = e.angriff = e.spezial = false;
        if (p.held != Held::Ritter) neuB = e.abwehr = false;
    }
    if (spiel.art == SA::Glocken && p.z != SZ::Blase) {  // A schlägt die Platte an
        if (neuA && (p.z == SZ::Frei || p.z == SZ::Luft || p.z == SZ::Rolle) && !glocken.pause && !glocken.fertig) glockenSchlag(i);  // auch mitten im Sprung
        neuA = losA = neuS = neuB = e.angriff = e.spezial = e.abwehr = false;
    }
    if (chorLaeuft()) {  // jeder auf seiner Platte, A lässt seine Stimme klingen
        if (neuA && p.z != SZ::Blase && !chor.pause && !chor.fertig && wellenPause <= 0) chorSchlag(i);
        neuA = losA = neuS = neuB = neuR = neuY = e.angriff = e.spezial = e.abwehr = e.sprung = e.renn = false;
        chorEingabe(i, e);
    }
    if (krLaeuft() && p.z != SZ::Blase && krHeld(i, neuA)) {  // A schlägt den Kristall an, gekämpft wird hier nicht
        neuA = losA = neuS = neuB = e.angriff = e.spezial = e.abwehr = false;
    }
    if (hofLaeuft()) {  // Kisten tragen, an die Glocke hauen. Gekämpft wird wie sonst auch
        const bool trug = hofTraegt(i) >= 0;
        if (hofHeld(i, neuA, neuY) || trug) {
            neuA = losA = neuS = neuB = neuR = e.angriff = e.spezial = e.abwehr = false;
            if (blaseBei(i) < 0) neuY = e.sprung = false;
        } else if (neuA && p.z != SZ::Blase && hofGlocke(i))
            neuA = losA = e.angriff = false;
    }
    if (suLaeuft()) {  // Zutaten tragen und werfen, rühren, Mäuse verscheuchen
        const bool trug = suppe.traegt[size_t(i)] >= 0;
        if (suHeld(i, neuA, neuY, neuY && nurHilfe) || trug) {
            neuA = losA = neuB = neuR = e.angriff = e.abwehr = false;
            if (blaseBei(i) < 0) neuY = e.sprung = false;
        }
        neuS = e.spezial = false;
    }
    if (sgLaeuft()) {  // Strandgut tragen und werfen, Krabben verscheuchen
        const bool trug = strandgut.traegt[size_t(i)] >= 0;
        if (sgHeld(i, neuA, neuY, neuY && nurHilfe) || trug) {
            if (const int t = strandgut.traegt[size_t(i)]; t >= 0 && strandgut.st[size_t(t)].art >= SG_SCHWER) {  // mit Schwerem springt keiner
                if (neuH) melde(EA::EiSchwer, p.pos, float(i));
                neuH = e.hoch = false;
            }
            neuA = losA = neuB = neuR = e.angriff = e.abwehr = false;
            if (blaseBei(i) < 0) neuY = e.sprung = false;
        }
        neuS = e.spezial = false;
    }
    if (spLaeuft()) {  // Spiegel drehen, Motten verscheuchen
        if (spHeld(i, neuY, neuY && nurHilfe)) neuY = e.sprung = false;
        if (spBei(i) >= 0 && blaseBei(i) < 0) neuR = false;
        neuS = e.spezial = false;
    }
    if (lfLaeuft()) {  // die Lampe drehen, Linse wischen
        const bool sass = feuer.sitzt[size_t(i)];
        if (lfHeld(i, e, neuA, neuY, neuH)) neuA = losA = e.angriff = false;
        if (sass || feuer.sitzt[size_t(i)]) neuY = neuH = neuR = e.sprung = e.hoch = e.renn = false;
        neuS = neuB = e.spezial = e.abwehr = false;
    }
    if (wlLaeuft()) {  // schaufeln, bauen, klopfen
        if (wlHeld(i, e, neuA)) neuA = losA = e.angriff = false;
        neuS = neuB = e.spezial = e.abwehr = false;
    }
    if (eiLaeuft()) {  // Eimer füllen, werfen, gießen
        eiHeld(i, neuA, neuY);
        if (const int k = eiTraegt(i); k >= 0) {
            if (eimer.e[size_t(k)].voll) {  // zu schwer zum Springen und Rollen
                if (neuH || neuR) melde(EA::EiSchwer, p.pos, float(i));
                neuH = e.hoch = neuR = e.renn = false;
            }
            neuR = false;
        }
        neuA = losA = neuS = neuB = neuY = e.angriff = e.spezial = e.abwehr = e.sprung = false;
    }
    if (frLaeuft()) {  // nur laufen und pusten, das geht mit jeder Taste
        frPusten(i, neuA || neuY || neuH);
        neuA = losA = neuS = neuB = neuY = neuR = neuH = e.angriff = e.spezial = e.abwehr = e.sprung = e.hoch = false;
    }
    if (zgLaeuft()) {  // tragen, werfen, auf dem Schleimkönig hüpfen
        zgHeld(i, e, neuA, neuY, neuH);
        if (zg.auf[size_t(i)] || hopser.fliegt[size_t(i)]) return;
        if (zgTraegt(i) >= 0) {
            if (neuH) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_SCHWER), 0});
            neuH = e.hoch = neuR = false;
        }
        neuA = losA = neuS = neuB = neuY = e.angriff = e.spezial = e.abwehr = e.sprung = false;
    }
    if (dfLaeuft()) {  // auf dem Drachen: laufen, springen, klopfen, festhalten
        if (dfHeld(i, e, neuA, neuS)) return;
        neuS = neuB = neuY = e.spezial = e.abwehr = e.sprung = false;
    }
    if (fuLaeuft() && neuA) fuSchlag(i);  // Geröll weghauen, der Schlag selbst läuft weiter
    if (sfLaeuft()) {  // Steuerrad, Kanonen, Lecks
        const bool sass = schiff.posten[size_t(i)] >= 0;
        if (sfHeld(i, e, neuA, neuY, neuH)) neuA = losA = e.angriff = false;
        if (sass || schiff.posten[size_t(i)] >= 0) neuY = neuH = neuR = neuB = e.sprung = e.hoch = e.renn = e.abwehr = false;  // am Platz wird weder gesprungen noch gerollt
        neuS = e.spezial = false;
        if (p.held != Held::Ritter) neuB = e.abwehr = false;
    }
    if (sxLaeuft()) {  // Säulen drehen und antworten mit Y. A haut die kleinen Mumien weg
        if (sxHeld(i, neuA, neuY) && blaseBei(i) < 0) neuY = e.sprung = false;
    }
    if (keLaeuft() && p.z != SZ::Blase) {  // A rollt eine Steinkugel, halten macht sie schneller
        if (keHeld(i, e, neuA, losA)) return;
        if (p.fest <= 0) neuA = false;  // wer gedrückt wird, zappelt sich mit A frei
        losA = neuS = neuB = e.angriff = e.spezial = e.abwehr = false;
    }
    if (huLaeuft()) {  // laufen und springen, beim Wählen Y oder A
        huHeld(i, neuA || neuY);
        neuA = losA = neuS = neuB = neuY = e.angriff = e.spezial = e.abwehr = e.sprung = false;
    }
    if (teLaeuft()) neuH = neuH || neuA || neuY;  // jede Taste springt
    if (teLaeuft())  // nur laufen und springen, gefangen wird von selbst
        neuA = losA = neuS = neuB = neuY = e.angriff = e.spezial = e.abwehr = e.sprung = false;
    if (plLaeuft()) neuH = neuH || neuA || neuY;  // jede Taste springt
    if (plLaeuft()) neuA = losA = neuS = neuB = neuY = e.angriff = e.spezial = e.abwehr = e.sprung = false;  // laufen, springen, rollen
    if (flLaeuft()) neuS = neuB = neuY = e.spezial = e.abwehr = e.sprung = false;                            // dazu A gegen die Krabben
    if (ogLaeuft()) {  // nur laufen und springen, der Schritt auf die Taste ist der Ton
        neuH = neuH || neuA || neuY;
        neuA = losA = neuS = neuB = neuR = neuY = e.angriff = e.spezial = e.abwehr = e.sprung = false;
        ogEingabe(i, e);
    }
    if (gwLaeuft()) {  // nur laufen, springen und schießen
        if (hopsHeld(i)) return;
        gwHeld(i, e);
        neuA = losA = neuS = neuB = neuR = neuY = false;
    }
    if (abLaeuft()) {  // jeder an seiner Armbrust: nur drehen und spannen
        neuH = neuA = losA = neuS = neuB = neuR = neuY = false;
        abHeld(i, e);
    }
    if (krLaeuft()) neuS = e.spezial = false;
    if (nbLaeuft() && hopsHeld(i)) return;
    if (nbHeld(i, e, neuA, neuS, neuY)) {  // die Laterne im Nebel
        if (blaseBei(i) < 0) neuY = e.sprung = false;  // befreien geht auch mit der Laterne
        if (nbTraegt() == i) neuA = losA = neuS = neuB = neuR = neuH = e.angriff = e.spezial = e.renn = e.abwehr = e.hoch = false;
    }
    if (lichtTraegt() == i) {
        lichtHeld(i, e, neuA, neuS);
        if ((neuR || neuH) && p.z == SZ::Frei) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_FUNKEL), 0});
        neuA = losA = neuS = neuB = neuR = neuH = e.angriff = e.spezial = e.renn = e.abwehr = false;
        if (blaseBei(i) < 0) neuY = e.sprung = false;  // mit Funkel rennt und rollt niemand
    }
    p.t++;
    if (p.fest > 0) {
        p.fest -= neuA ? 26 : 1;
        if (p.z == SZ::Blase)
            p.fest = 0;
        else if (p.fest <= 0)
            losreissen(i, -1);
        else
            e.weg = p.schub = {}, e.sprung = e.renn = neuY = neuR = neuH = false;
    }
    for (int* z : {&p.schutz, &p.abwehrPause, &p.sprungPause, &p.merken, &p.xMerken, &p.yMerken, &p.bMerken, &p.grabPause, &p.spurtZeit})
        if (*z > 0) --*z;
    if (!p.spurtZeit) p.spurt = 0;
    if (p.graebt && p.z != SZ::Rolle) p.graebt = 0;
    if (p.kraftlauf && p.z != SZ::Rolle) p.kraftlauf = 0;
    if (p.taucht && p.z != SZ::Luft) p.taucht = false;
    if (p.hMerken > 0) p.hMerken--;
    if (neuH && p.stein && spiel.art != SA::Keins && p.z != SZ::Blase) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_STEIN), 0});
    if (p.stein || p.z == SZ::Blase) neuH = false;
    if (neuH && p.z != SZ::Luft) p.hMerken = MERKT;
    p.yFrisch = neuY ? 30 : e.sprung ? std::max(0, p.yFrisch - 1) : 0;
    // Kurz antippen reicht, auch mitten im Schlag. Am halben Controller rollt dieselbe Taste, deshalb dort nur, wenn schon etwas dasteht
    p.hebT = p.last >= 0 || p.z == SZ::Blase ? 0 : neuY && (nurHilfe || lastBei(i) >= 0 || hofKisteBei(i) >= 0 || suRegalBei(i) >= 0 || suBodenBei(i) >= 0 || sgBei(i) >= 0) ? 24 : std::max(0, p.hebT - 1);
    schildTakt(i);
    if (p.serieZeit > 0 ? --p.serieZeit == 0 : p.serie > 0) p.serie = 0;
    if (p.komboZeit > 0)
        p.komboZeit--;
    else
        p.kombo = 0;
    if (takt % 30 == 0 && p.energie < 100) sterneDazu(i, 1);
    const bool tamo = p.held == Held::Schnitzer;  // seine Totems wechselt er jederzeit, auch mitten im Kampf
    const bool totem = tamo && p.gelernt && neuN && p.last < 0 && klTraegt(i) < 0 && wiTraegt(i) < 0 && !p.itemZielt;  // quer gehalten wechselt dieselbe Taste sein Totem. Hat er etwas zum Werfen, visiert sie an
    if (p.gelernt && waffeFrei(i)) {
        const int n = tamo ? RICHTUNGEN : std::clamp(p.waffen, 1, RICHTUNGEN);
        int neu = totem || (neuN && !tamo) || (e.kreuz == 2 && v.kreuz != 2 && p.z != SZ::Wurf)  ? (p.wahl + 1) % n
                  : e.kreuz == 0 && v.kreuz != 0 && p.z != SZ::Wurf ? (p.wahl + n - 1) % n
                                                 : p.wahl;
        if (neu != p.wahl) {
            p.wahl = neu;
            if (!tamo) p.kombo = p.ladung = p.wut = 0;
            melde(EA::Wechsel, p.pos, float(i), elementVon(p));
        }
    }
    if (p.z != SZ::Blase) anvisieren(i, e, e.fix && !v.fix && !totem, neuN && !totem);
    if (neuS && p.energie < 50 && p.z != SZ::Blase && p.z != SZ::Kegeln) melde(EA::Leer, p.pos, float(i));
    float tempo = h.tempo * (erwacht(i) ? VOLL_SCHNELLER : gold(i, Gold::Schuhe) ? GOLD_SCHNELLER : 1.f) * (regel() == Rg::Eilig ? 1.25f : 1.f) * (p.wind > 0 ? 1.2f : 1.f) * (traegt(i) >= 0 || p.stein || lichtTraegt() == i || nbTraegt() == i || hofTraegt(i) >= 0 ? .84f : gmTraegt(i) >= 0 ? .88f : p.last >= 0 ? w.k.last_tempo : 1.f) * suTempo(i) * sgTempo(i) * sturmTempo(i) *
                  (p.mut > 0 ? 1 + (w.k.mut_tempo - 1) * std::min(1.35f, (p.mutMal - 1) / (w.k.mut_kraft - 1)) : 1.f) *  // mit Fahne geht es langsamer
                  (riese                  ? w.k.riese_tempo
                   : p.kraft == Kr::Stern ? w.k.stern_tempo
                                          : 1.f);
    bool drehen = true;
    if (p.z != SZ::Frei) p.rennt = false;
    if (!e.angriff && !(losA && p.z == SZ::Frei)) p.ladung = 0;
    int blase = p.z == SZ::Frei && e.sprung ? blaseBei(i) : -1;
    if (const int r = p.rettet; blase >= 0 && r >= 0 && sp[size_t(r)].aktiv && sp[size_t(r)].z == SZ::Blase && laenge(sp[size_t(r)].pos - p.pos) < w.k.retten_weite) blase = r;  // wer angefangen hat, bleibt dabei, auch wenn eine zweite näher treibt
    if (blase >= 0 && (p.yFrisch > 0 || p.rettet == blase)) {  // Y halten: jeder Helfer füllt den Ring weiter
        p.rettet = blase;
        p.ladung = 0;
        p.rennt = p.laeuft = false;
        p.blick = norm(sp[blase].pos - p.pos);
        p.schub = p.gleit = {};
        auto& b = sp[blase];
        b.hilfe = 2;
        b.retter = i;
        b.rettung += 1 / rettzeit(i) / blaseDick(blase);
        if (b.rettung >= 1) befreie(blase, i), p.rettet = -1;
        return;
    }
    p.rettet = -1;
    if (neuY && p.z == SZ::Frei && leuchterZug(i)) neuY = e.sprung = false, p.yMerken = 0;
    if (tauHeld(i, e, neuA) || drTuchHeld(i, e) || koenigHeld(i, e)) return;
    if (brueckeHeld(i, e)) return;
    if (krakeHeld(i, e)) return;  // treibt eine Blase heran, zieht er weiter. Neu drücken befreit
    if ((blase < 0 || p.schuetze >= 0) && katapultHeld(i, e, neuA, neuB, neuS)) return;  // wer schon zielt, zielt weiter
    int kiste = blase < 0 && p.z == SZ::Frei && e.sprung ? dingBei(i) : -1;
    const DA vor =
        kiste >= 0 ? dinge[kiste].art : DA::Truhe;  // bei Steinen und Katapult reicht es, Y gedrückt zu lassen
    if (kiste >= 0 &&
        (p.yFrisch > 0 || p.oeffnet == kiste || bossKampf() || vor == DA::Steine || vor == DA::Katapult || vor == DA::Seil)) {
        p.oeffnet = kiste;  // dieselbe Taste öffnet Truhen
        if (vor == DA::Seil) p.stein = false;
        p.ladung = 0;
        p.rennt = p.laeuft = false;
        p.blick = norm(dinge[kiste].pos - p.pos);
        p.schub = p.gleit = {};
        dinge[kiste].wer = i;
        dinge[kiste].auf += vor == DA::Steine || vor == DA::Katapult ? 1.f / 10
                            : vor == DA::Seil                        ? 1.f / 24
                            : dinge[kiste].platz >= 0 || dinge[kiste].art == DA::Burgtor
                                ? 1.f / rettzeit(i)
                                : 1.f / OEFFNEN;  // im Kampf wie beim Befreien
        if (dinge[kiste].auf >= 1) oeffne(kiste), p.oeffnet = -1;
        return;
    }
    p.oeffnet = -1;
    if (blase < 0 && kiste < 0 && p.z == SZ::Frei && p.hebT > 0)
        if (const int k = lastBei(i); k >= 0) return hebeAuf(i, k);
    // X ist der Rettungsknopf, wenn es eng wird: Es bricht Schlag, Schild und Taumeln ab. Bei allem anderen wartet es
    // kurz
    if (neuS && p.energie >= 50 && p.z != SZ::Blase && p.z != SZ::Spezial && p.z != SZ::Kegeln) p.xMerken = 40;
    if (p.xMerken > 0 && p.energie >= 50 && p.fest <= 0 &&
        (p.z == SZ::Angriff || p.z == SZ::Schild || p.z == SZ::Getroffen || p.z == SZ::Luft || (p.z == SZ::Rolle && p.t > 8 && !p.graebt && !p.kraftlauf)))
        p.z = SZ::Frei, p.voll = false;
    // Kein Druck geht verloren: Was gerade nicht geht, kommt gleich danach. Rolle und Schild brechen den Ausklang eines
    // Schlages ab, die Rolle auch den einer Spezialattacke
    if (p.z != SZ::Frei && p.z != SZ::Blase && p.fest <= 0) {
        const bool nah = p.held == Held::Ritter, trommler = p.held == Held::Schnitzer;
        if (neuA && p.z != SZ::Angriff && !(p.z == SZ::Luft && p.y - unter(p.pos, p.y) > .25f) && p.z != SZ::Schild && p.z != SZ::Stampf && (p.z != SZ::Wurf || p.voll))
            p.merken = MERKT;
        // An einer Truhe oder Blase heißt Y helfen, nicht rollen: Dann endet nur der Schlag früher
        const bool hilft = (e.sprung && p.yFrisch > 0 && (blaseBei(i) >= 0 || dingBei(i) >= 0)) || (p.hebT > 0 && (lastBei(i) >= 0 || hofKisteBei(i) >= 0 || suRegalBei(i) >= 0 || suBodenBei(i) >= 0 || sgBei(i) >= 0));
        if (hilft) p.yMerken = 0, neuY = false;
        if (((neuY && !nurHilfe) || neuR) && p.z != SZ::Schild && (p.z != SZ::Luft || p.gesaust)) p.yMerken = MERKT;
        if (p.hMerken > 0 && p.z == SZ::Schild) p.z = SZ::Frei;  // aus der Deckung heraus springen
        if (neuB && !nah && p.z != SZ::Wurf) p.bMerken = MERKT;
        const int wirk = !nah ? WIRK_FERN : w.waffe[p.wahl].wirk;
        if (p.z == SZ::Angriff && !p.voll && p.t > wirk + 1 &&
            (p.yMerken > 0 || p.hMerken > 0 || hilft || p.bMerken > 0 || (e.abwehr && nah)))
            p.z = SZ::Frei;
        if (p.z == SZ::Spezial && p.t > (nah || trommler ? 18 : SPEZIAL_WIRK + 1) && (p.yMerken > 0 || p.hMerken > 0 || hilft))
            p.z = SZ::Frei;
    }
    auto lade = [&] {
        if (++p.ladung == ladezeit(i)) melde(EA::Voll, p.pos, float(i));
    };
    switch (p.z) {
        case SZ::Blase:
            tempo = p.hilfe > 0 ? 0 : 2.4f;
            if (p.hilfe > 0)
                p.hilfe--;
            else
                p.rettung = p.engel ? p.rettung + 1.f / ENGEL : std::max(0.f, p.rettung - .5f / w.k.retten);
            if (p.rettung >= 1) return befreie(i, -1);
            break;
        case SZ::Getroffen:
            if (p.t > 14) p.z = SZ::Frei;
            break;
        case SZ::Schild: {
            tempo *= w.k.schild_tempo;
            if (!e.abwehr) {
                p.z = SZ::Frei;
                break;
            }
            if (neuA && p.abwehrPause == 0) {
                p.z = SZ::Stoss;
                p.t = 0;
                p.gestossen = 0;
                p.abwehrPause = abwehrZeit(i);
                int z = p.anvisiert >= 0 ? p.anvisiert : zielFuer(p.pos, p.blick, 4.f, -.2f);
                if (z >= 0) p.blick = norm((z == p.anvisiert ? zielOrt(i) : ge[z].pos) - p.pos);
                break;
            }
            if (p.halten || p.laeuft) break;  // ohne Stick dreht sich der Schild von selbst zur Gefahr
            float nah = 3.f;
            V2 zu{};
            for (auto& g : ge)
                if (g.lebt && g.z == GZ::Ansage && g.art != Art::Zauberer && !g.gekickt && laenge(g.pos - p.pos) < nah)
                    nah = laenge(g.pos - p.pos), zu = g.pos - p.pos;
            for (auto& s : gs)
                if (s.lebt && s.art == GA::Feind && laenge(s.pos - p.pos) < nah)
                    nah = laenge(s.pos - p.pos), zu = s.pos - p.pos;
            for (auto& f : gf)  // auch große Angriffe hält der Schild, wenn er zum Boss zeigt
                if (f.lebt && !f.freund && f.von >= 0 && f.t > f.ansage / 2 && f.drin(p.pos, .3f))
                    zu = ge[f.von].pos - p.pos;
            if (laenge(zu) > .1f) p.blick = norm(p.blick + norm(zu) * .5f);
            break;
        }
        case SZ::Stoss:
            tempo = 0;
            drehen = false;
            stoss(i);
            break;
        case SZ::Rolle: {
            tempo = 0;
            drehen = false;
            if (p.kraftlauf) {
                kraftlaufen(i, e);
                break;
            }
            if (p.graebt) {
                graben(i, e);
                break;
            }
            bool ritter = p.held == Held::Ritter;
            p.pos = p.pos + p.rolle * ((ritter ? 13.f : 12.f) * DT);
            if (!ritter)
                p.schutz = std::max(p.schutz, 2);
            else  // Ansturm schiebt kleine Gegner aus dem Weg
                for (int g = 0; g < MAX_GEGNER; g++)
                    if (ge[g].lebt && !(p.gestossen >> g & 1) && abstand(ge[g], p.pos) < 1.2f) {
                        p.gestossen |= 1ull << g;
                        V2 q{-p.rolle.z, p.rolle.x};
                        float seite = punkt(ge[g].pos - p.pos, q) < 0 ? -1.f : 1.f;
                        schadeGegner(g, 1, q * seite + p.rolle, 8, still(i), Ha::Neben);
                        if (!schwer(ge[g].art)) betaeube(g, 25);
                    }
            if (p.t > (ritter ? ANSTURM : 18)) p.z = SZ::Frei;
            break;
        }
        case SZ::Angriff: {
            const auto& a = w.waffe[p.wahl];
            bool ritter = p.held == Held::Ritter;
            int wirk = !ritter ? WIRK_FERN : p.wahl == HAMMER ? a.wirk : p.voll ? WIRK_KRAFT : a.wirk;
            int ende = p.held == Held::Schnitzer && p.voll ? h.takt + 10
                       : !ritter                           ? h.takt
                       : p.voll                            ? wirk + 22
                                                           : a.takt;
            tempo *= ritter ? .35f : p.halten ? .8f : .5f;
            drehen = false;
            if (neuA) p.merken = MERKT;
            if (e.angriff && p.t > wirk && !p.voll) lade();
            const int vorher = p.haute;
            if (p.t == wirk && !p.voll) dritterSchlag(i);
            if (p.t == wirk && p.voll)
                ksVoll = true, meisterschlag(i), kraftschlag(i), ksVoll = false;
            else if (p.t == wirk && ritter) {
                bool letzter = p.kombo == 3;
                const float weit = a.reichweite * (1 + ksWert(i, KS::Weit));
                melde(EA::Schwung, p.pos, arctan2(p.blick.x, p.blick.z));
                if (letzter || p.wahl == HAMMER) melde(EA::Wucht, p.pos + p.blick * 1.3f);
                for (int g = 0; g < MAX_GEGNER; g++) {
                    V2 d = ge[g].pos - p.pos;
                    if (!ge[g].lebt || abstand(ge[g], p.pos) >= weit + .35f ||
                        punkt(norm(d), p.blick) <= a.kegel)
                        continue;
                    schadeGegner(g, a.schaden + (letzter ? a.letzter : 0), d, letzter ? a.stoss + 5 : a.stoss, i,
                                 Ha::Nah);
                    if (a.betaeubt) betaeube(g, a.betaeubt), ge[g].haltVon = i;
                }
                pfaehleTreffen(p.pos, weit, i, p.blick, a.kegel);
            } else if (p.t == wirk && p.held == Held::Schnitzer)
                trommeln(i);
            else if (p.t == wirk && p.held == Held::Klapper)
                armWerfen(i, false);
            else if (p.t == wirk) {
                bool m = p.held == Held::Magier;
                schiesse(m ? GA::Zauber : GA::Pfeil, p.pos + p.blick * .6f, p.blick * (m ? ZAUBER_TEMPO : 20.f), int((m ? 48 : 43) * (1 + ksWert(i, KS::Weit))),
                         h.schaden, i, 0, elementVon(p));
                melde(m ? EA::Zauber : EA::Schuss, p.pos, 0, elementVon(p));
            }
            if (p.t == wirk && !p.computer && (ritter || p.held == Held::Schnitzer)) knappDaneben(i, p.haute > vorher, (ritter ? a.reichweite : h.reichweite) * (1 + ksWert(i, KS::Weit)) + .35f);
            if (p.z != SZ::Angriff) break;  // der Kegler ist schon losgerollt
            if (p.t >= (ritter && !p.voll ? a.folge : ende) && p.merken > 0 && (p.held != Held::Klapper || armeFrei(i))) {
                p.voll = false;
                p.ladung = 0;
                angriffStarten(i, e.weg);
            } else if (p.t >= ende)
                p.z = SZ::Frei, p.voll = false;
            break;
        }
        case SZ::Wurf:  // B halten: Landepunkt mit dem Stick verschieben, loslassen wirft
            tempo = 0;
            drehen = false;
            if (p.voll) {
                if (p.t == 5) werfen(i);
                if (p.t >= WURF_ENDE) p.z = SZ::Frei, p.voll = false;
                break;
            }
            if (neuR || neuH || (neuY && !nurHilfe)) {  // lieber weg hier: Die Bombe bleibt in der Tasche
                p.z = SZ::Frei;
                if (!neuH && p.sprungPause == 0) sprung(i, e.weg);
                break;
            }
            ringSchieben(i, e, w.k.wurf_weite);
            if (!p.wunder()) imFeld(p.ziel, .4f);
            if (!e.abwehr) p.ziel = wurfZieht(p.ziel), p.voll = true, p.t = 0;
            break;
        case SZ::Kuppel:
            tempo *= .4f;
            if (p.t == 5) {
                bool licht = ist(i, Held::Magier, LICHT);
                float r = w.k.kuppel_radius * (licht ? w.k.kuppel_licht : 1);
                int dauer = int(w.k.kuppel_dauer * (licht ? w.k.kuppel_licht : 1));
                for (auto& n : zo)
                    if (!n.lebt) {
                        n = Zone{true, ZA::Kuppel, p.pos, r, 0, dauer, i, 0, elementVon(p)};
                        break;
                    }
                melde(EA::Kuppel, p.pos, r, elementVon(p));
                for (auto& g : ge)
                    if (g.lebt && abstand(g, p.pos) < r + .6f)
                        g.schub = g.schub + norm(g.pos - p.pos) * (schwer(g.art) ? 6.f : 12.f);
            }
            if (p.t >= KUPPEL_ENDE) p.z = SZ::Frei;
            break;
        case SZ::Haufen:
            tempo = 0;
            drehen = false;
            haufen(i, e.abwehr);
            break;
        case SZ::Kegeln:
            tempo = 0;
            drehen = false;
            kegeln(i, e, neuS || neuB);
            break;
        case SZ::Setzen:
            tempo *= .3f;
            drehen = false;
            if (p.t == SETZ_WIRK) setzePfahl(i);
            if (p.t >= SETZ_ENDE) p.z = SZ::Frei;
            break;
        case SZ::Spezial:
            tempo = 0;
            drehen = false;
            if (p.held == Held::Schnitzer) {
                tempo = h.tempo * .55f;
                riesentotem(i);
                break;
            }
            if (p.held == Held::Ritter) {
                if (p.t >= WIRBEL_AB && p.t <= WIRBEL_BIS) tempo = h.tempo * .8f;
                if (p.t >= WIRBEL_AB && p.t < WIRBEL_BIS && (p.t - WIRBEL_AB) % 12 == 5) {
                    bool letzter = p.t + 12 >= WIRBEL_BIS;
                    melde(EA::Wirbel, p.pos, xRadius(i));
                    for (int g = 0; g < MAX_GEGNER; g++)
                        if (ge[g].lebt && abstand(ge[g], p.pos) < xRadius(i))
                            schadeGegner(g, h.spezialSchaden, ge[g].pos - p.pos, letzter ? 10.f : 2.f, still(i),
                                         Ha::Nah);
                    pfaehleTreffen(p.pos, xRadius(i), i);
                }
                p.schutz = std::max(p.schutz, 2);
                if (p.t >= WIRBEL_ENDE) p.z = SZ::Frei;
                break;
            }
            if (p.t < SPEZIAL_WIRK) p.schutz = std::max(p.schutz, 2);
            if (p.t == SPEZIAL_WIRK) {
                El el = elementVon(p);
                bool jaeger = p.held == Held::Schuetze;
                ZA art = jaeger            ? ZA::Pfeilregen
                         : el == El::Feuer ? ZA::Feuer
                         : el == El::Eis   ? ZA::Frost
                                           : ZA::Zauberkreis;
                for (auto& n : zo)
                    if (!n.lebt) {
                        n = Zone{true,   art,
                                 p.ziel, xRadius(i),
                                 0,      jaeger ? 90 : int(w.k.kreis_dauer),
                                 i,      h.spezialSchaden,
                                 el};
                        break;
                    }
            }
            if (p.t > 28) p.z = SZ::Frei;
            break;
        case SZ::Luft:
            if (const bool drueckt = neuR || (neuY && !nurHilfe) || (p.gesaust && p.yMerken > 0), kopf = p.luft > 1 && kannGraben(i); drueckt && !p.taucht && !p.schlag && (kopf || !p.gesaust || (p.nochSaus > 0 && p.saust <= 0))) {
                if (kopf) {  // Klapper, zweimal B und dann R: kopfüber hinein. Nach nur einem B saust er wie alle
                    p.taucht = p.gesaust = true, p.kante = p.yMerken = 0, p.saust = 0;
                    p.rolle = laenge(e.weg) > 0 ? norm(e.weg) : p.blick;
                    melde(EA::KnGraebt, p.pos, float(i), El::Kein, {1, 0});
                } else
                    luftsprint(i, e.weg);
            }
            if (p.eilt && laenge(e.weg) > .5f && !p.schlag) tempo *= w.k.rennen;
            if (p.taucht) tempo *= .3f, neuA = neuH = false;
            if (p.saust > 0) tempo = 0, drehen = false;
            else if (p.hagel > 0) tempo *= .25f;
            else if (p.schlag && p.held != Held::Klapper) tempo *= .3f;  // Klapper zielt auf den nächsten Kopf
            else if (p.puff) tempo *= 1.25f;  // vom Dampf getragen kommt er weiter
            tempo *= 1 + .6f * ksWert(i, KS::Feder);
            inDerLuft(i, e, neuA, neuH);
            break;
        case SZ::Stampf:
            tempo *= .35f;
            drehen = false;
            if (neuA && p.t > 2) p.merken = STAMPF_ENDE + 2;
            if (p.t == STAMPF_WIRK) stampf(i);
            if (p.t >= STAMPF_ENDE) {
                p.z = SZ::Frei;
                if (p.merken > 0) p.z = SZ::Stampf, p.t = p.merken = 0;
            }
            break;
        case SZ::Frei:
            if (riese) {
                if (neuA) p.z = SZ::Stampf, p.t = p.merken = 0;
                break;
            }
            if (p.xMerken > 0 && p.energie >= 50) {
                p.xMerken = 0;
                p.energie -= 50;
                p.z = SZ::Spezial;
                p.t = p.ladung = 0;
                if (laenge(e.weg) > 0 && !p.halten) p.blick = norm(e.weg);
                p.ziel = p.pos;
                if (p.held == Held::Klapper) {
                    nachSpezial(i, p.pos);
                    kegelStarten(i, e.weg, false);
                    break;
                }
                El el = elementVon(p);
                if (p.held == Held::Schuetze || el == El::Feuer ||
                    el == El::Eis) {  // Ziel steht fest und ist am Boden zu sehen
                    int z = p.anvisiert >= 0 ? p.anvisiert : zielFuer(p.pos, p.blick, h.reichweite, -.2f);
                    p.ziel = z < 0 ? p.pos + p.blick * 5.f : z == p.anvisiert ? zielOrt(i) : ge[z].pos;
                    imFeld(p.ziel, 1.f);
                    p.blick = norm(p.ziel - p.pos);
                }
                nachSpezial(i, p.ziel);
            } else if (p.hMerken > 0)
                springen(i);
            else if ((neuR || (neuY && !nurHilfe)) && darfKraftlauf(i))
                kraftlaufStarten(i, e.weg);
            else if (((neuY && !nurHilfe) || neuR || p.yMerken > 0) && p.sprungPause == 0)
                p.yMerken = 0, sprung(i, e.weg);
            else if (p.held == Held::Ritter && e.abwehr && !p.schildAus) {
                p.z = SZ::Schild;
                p.t = p.ladung = 0;
            } else if ((neuB || p.bMerken > 0) && p.held != Held::Ritter && p.abwehrPause == 0) {
                p.bMerken = 0;
                p.z = p.held == Held::Magier ? SZ::Kuppel : p.held == Held::Schnitzer ? SZ::Setzen : p.held == Held::Klapper ? SZ::Haufen : SZ::Wurf;
                p.t = p.ladung = 0;
                p.voll = false;
                if (p.held == Held::Klapper)
                    melde(EA::KnKlappert, p.pos, float(i), El::Kein, {1, 0});
                else if (p.held != Held::Schuetze)
                    p.abwehrPause = abwehrZeit(i);
                else {
                    p.ziel = p.anvisiert >= 0 ? zielOrt(i) : p.pos + p.blick * 4.f;
                    imFeld(p.ziel, .4f);
                }
            } else if ((neuA || p.merken > 0) && p.held == Held::Klapper && !armeFrei(i))
                p.merken = std::max(p.merken, neuA ? MERKT : 0);  // erst muss ein Arm zurück sein
            else if (neuA || p.merken > 0)
                angriffStarten(i, e.weg);
            else if (e.angriff)
                lade();
            else if (losA) {
                p.voll = p.ladung >= ladezeit(i);
                p.ladung = 0;
                if (p.voll) angriffStarten(i, e.weg);
            }
            if (p.z == SZ::Frei) {
                p.rennt = ((e.sprung && !nurHilfe) || e.renn) && !e.angriff && laenge(e.weg) > .5f;
                if (p.rennt) tempo *= w.k.rennen;
                if (p.ladung > 8) tempo *= w.k.laden_tempo;
            }
            break;
    }
    p.laeuft = laenge(e.weg) > 0 && tempo > 0;
    const V2 v0 = e.weg * tempo;
    if (aufEis(p.pos) && p.z != SZ::Blase) {  // auf Eis kommt jeder nur langsam in Fahrt und wieder zum Stehen
        p.gleit = p.gleit + (v0 - p.gleit) * (laenge(v0) > .1f ? .065f : .035f) * (erwacht(i) ? 2.5f : 1.f);
    } else
        p.gleit = v0;
    const bool rollt = p.z == SZ::Rolle && aufEis(p.pos);  // erst danach rutscht er noch ein Stück weiter
    if (rollt) p.gleit = p.rolle * 3.5f;
    const V2 dort = rollt ? p.pos : p.pos + p.gleit * DT;
    p.pos = dort + p.schub * DT;
    p.schub = p.schub * .86f;
    if (drehen && p.laeuft && (!p.weicht || p.weicht >= 12 || p.rennt) && !(gwLaeuft() && (roh.angriff || roh.spezial)) && (!p.halten || (p.rennt && p.anvisiert < 0)) && p.z != SZ::Schild) p.blick = norm(e.weg);
    if (p.z == SZ::Schild && p.laeuft && !p.halten) p.blick = norm(p.blick + norm(e.weg) * .2f);
    const V2 wollte = p.pos, alt = stand[size_t(i)];
    imFeld(p.pos, .5f);
    // An einer Ecke, an der zwei Flächen aneinanderstoßen, bliebe sonst hängen, wer genau geradeaus drückt: um die Ecke gleiten
    if (level && kampf < 0 && p.laeuft && laenge(p.gleit) > 1 && laenge(p.pos - alt) < .25f * laenge(p.gleit) * DT) {
        const V2 hin = norm(e.weg);
        for (float q : {.1f, -.1f, .22f, -.22f, .36f, -.36f})
            if (const V2 seit = alt + V2{-hin.z, hin.x} * q; begehbar(seit, .5f) ? begehbar(seit + hin * .3f, .5f) : false) {
                p.pos = alt + V2{-hin.z, hin.x} * std::clamp(q, -.06f, .06f), imFeld(p.pos, .5f);
                break;
            }
    }
    if (laenge(wollte - p.pos) > .02f) p.gleit = p.gleit * .8f;  // an der Wand entlang
}
}  // namespace sim
