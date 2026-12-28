// Die Staubbande: Topfling, Trommelmaus, Flatterling, Pustepilz und Sockenpaar. Jeder verlangt eine andere Antwort,
// siehe docs/GEGNER.md
#include "sim.h"
#include <algorithm>
#include <cmath>
#include <utility>
namespace sim {
const char* const GEGNER_NAMEN[ARTEN] = {"knochling", "krieger",  "zauberer",    "schleim",
                                         "kobold",    "topfling", "trommelmaus", "flatterling",
                                         "pustepilz", "socken",   "rutschrobbe", "schneewicht", "guckguck", "schnappkrabbe", "buddler", "magmurmel", "glutkaefer", "bombentraeger", "kippstein", "golem", "troll", "grossmagier", "grossschuetze", "kesselhexe", "kessel", "schatzkobold", "rollskorpion", "ameisenloewe", "wickelmumie", "stammkrokodil", "knotenschlange", "nebelgeist", "zungenkroete", "schwarm", "tropfschnecke", "karrenmaulwurf", "kristalligel", "ballonspinne", "kugelblitz", "hagelritter", "papierdrache"};

float Welt::lauftempo(const Gegner& g) const {
    return w.gegner[int(g.art)].tempo * w.stufe[int(stufe)].tempo * (g.frost > 0 || g.stinkt > 0 ? .4f : 1.f) *
           (g.munter > 0 ? 1.35f : 1.f) * (regel() == Rg::Eilig ? 1.35f : regel() == Rg::Riesen ? .8f : 1.f);
}
bool Welt::gesehen(const Gegner& g, int wer) const {  // schaut der Held, den sie jagt, gerade zu ihr hin? Die anderen zählen nicht: Zu dritt schaut immer jemand, und dann stand sie nur herum
    const V2 d = g.pos - sp[size_t(wer)].pos;
    return laenge(d) < GUCK_WEIT && punkt(norm(d), sp[size_t(wer)].blick) > .5f;
}
constexpr int GUCK_MUT[STUFEN] = {100, 75, 55, 40};  // so lange hält sie das Anstarren aus, dann kommt sie trotzdem, bis sie einmal zugestoßen hat
bool Welt::darfAngreifen() const {  // nur wenige greifen gleichzeitig an, die anderen warten
    int n = 0;
    for (auto& o : ge) n += o.lebt && (o.z == GZ::Ansage || ((o.art == Art::Schnecke || o.art == Art::Spinne || o.art == Art::Kugelblitz) && o.zahl == 1) || (o.art == Art::Hagelritter && o.zahl > 0) || (o.art == Art::Papierdrache && (o.zahl == 1 || o.zahl == 2))) && !o.gekickt && !o.trug && o.art != Art::Schatz;
    const auto& s = w.stufe[int(stufe)];
    return n < (arenaDa() && s.arenaAngreifer ? s.arenaAngreifer : s.angreifer) * spielerzahl();
}
void Welt::geschafft(int i, int held) {  // zerfällt zu Staub und zählt
    auto& g = ge[i];
    g.lebt = false;
    if (g.art == Art::Krabbe && g.jagt >= 0) krabbeLos(i, held);
    kuchenZurueck(g);
    besiegt++, diaGegner(i);
    if (held >= 0) sp[held].besiegt++;
    // Punkte zählen im Verhältnis zur Gegnermenge, damit vier Spieler nicht schneller aufsteigen als einer
    if (!g.matt) teamPunkte += anteil(g.art);
    if (riesig(g.art)) starkFort(i, held);
}
// Dreht höchstens so weit, wie erlaubt ist
static V2 drehe(V2 von, V2 nach, float hoechstens) {
    float a = arctan2(von.x, von.z), d = arctan2(nach.x, nach.z) - a;
    while (d > 3.14159f) d -= 6.28319f;
    while (d < -3.14159f) d += 6.28319f;
    a += std::clamp(d, -hoechstens, hoechstens);
    return {sinus(a), kosinus(a)};
}
// Läuft einer aus der Bande gerade frei herum, entscheidet er hier, was er tut
bool Welt::bandeLaeuft(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 dort = sp[ziel].pos;
    const float v = lauftempo(g);
    auto hin = [&](V2 q) { return norm((level && kampf < 0 ? wegZu(g.pos, q) : q) - g.pos); };
    switch (g.art) {
        case Art::Topfling: {  // dreht sich langsam, deshalb kommt man um ihn herum
            V2 d = hin(dort);
            g.blick = drehe(g.blick, d, .024f);
            if (weit >= a.reichweite)
                g.pos = g.pos + d * (v * std::max(.35f, punkt(d, g.blick)) * DT);
            else if (punkt(d, g.blick) > .8f && darfAngreifen())
                g.z = GZ::Ansage, g.t = 0, g.dauer = ansagezeit(a.ansage);
            return true;
        }
        case Art::Guckguck: {  // schleicht nur, solange er nicht hinsieht. Dreht sich dabei auch
            if (g.lauert < GUCK_MUT[int(stufe)] && gesehen(g, ziel)) {
                if (++g.lauert == GUCK_MUT[int(stufe)]) return g.starr = g.frist = 0, true;
                if (g.starr <= 0 && g.frist > 24) melde(EA::GuckStarr, g.pos);
                g.starr = 10, g.frist = 0;
                return true;
            }
            if (g.starr > 0 && --g.starr > 0) return true;
            if (g.frist++ == 24) melde(EA::GuckLos, g.pos);
            const V2 d = hin(dort);
            g.blick = drehe(g.blick, d, .12f);
            if (weit >= a.reichweite)
                g.pos = g.pos + d * (v * std::max(.3f, punkt(d, g.blick)) * DT);
            else if (punkt(d, g.blick) > .8f && darfAngreifen())
                g.z = GZ::Ansage, g.t = 0, g.frist = 0, g.lauert = 0, g.dauer = ansagezeit(a.ansage);
            return true;
        }
        case Art::Trommelmaus: {
            int freund = -1;
            float nah = 1e9f;
            for (int k = 0; k < MAX_GEGNER; k++) {
                auto& o = ge[k];
                if (k == i || !o.lebt || steht(o.art) || o.z == GZ::Schlaeft || o.art == Art::Trommelmaus) continue;
                if (float d = laenge(o.pos - g.pos); d < nah) nah = d, freund = k;
            }
            g.bange = freund < 0 && !kommtNoch();
            if (g.bange) return true;  // niemand mehr da, für den sie trommeln könnte: sie bibbert nur noch
            if (weit < 4.4f) {
                V2 fort = norm(g.pos - dort), best = fort;
                float gut = -9;
                for (int n = 0; n < 12; n++) {
                    V2 r{sinus(n * .5236f), kosinus(n * .5236f)};
                    float platz = 0;
                    while (platz < 3 && begehbar(g.pos + r * (platz + .8f), .5f)) platz += .8f;
                    if (float wert = punkt(r, fort) * 1.2f + platz * .5f + punkt(r, g.blick) * .3f; wert > gut)
                        gut = wert, best = r;
                }
                g.blick = norm(g.blick + best * .3f);
                g.pos = g.pos + g.blick * (v * DT);
                g.frist = 0;
                return true;
            }
            if (freund >= 0 && nah > TROMMEL_WEIT - 2) {
                V2 d = hin(ge[freund].pos);
                g.blick = norm(g.blick + d * .2f);
                g.pos = g.pos + d * (v * DT);
                return true;
            }
            g.blick = norm(g.blick + norm(dort - g.pos) * .1f);
            if (g.frist++ % TROMMEL_TAKT == 0) {
                melde(EA::Trommel, g.pos, TROMMEL_WEIT);
                for (auto& o : ge)
                    if (o.lebt && int(o.art) < ARTEN && o.art != Art::Trommelmaus &&
                        laenge(o.pos - g.pos) < TROMMEL_WEIT)
                        o.munter = TROMMEL_TAKT + 20;
            }
            return true;
        }
        case Art::Flatterling: {  // kreist um einen Helden und stürzt sich dann auf die Stelle, an der er gerade steht
            const float seite = i % 2 ? 1.f : -1.f;
            float w0 = arctan2(g.pos.x - dort.x, g.pos.z - dort.z) + .55f * seite;
            V2 q = dort + V2{sinus(w0), kosinus(w0)} * 3.5f;
            if (weit > 6 || !begehbar(q, .5f)) q = dort;
            V2 d = weit > 6 ? hin(q) : norm(q - g.pos);
            g.blick = norm(g.blick + norm(dort - g.pos) * .2f);
            g.pos = g.pos + d * (v * DT);
            if (++g.frist > 80 + i * 13 % 50 && weit < a.reichweite && darfAngreifen()) {
                g.frist = 0, g.z = GZ::Ansage, g.t = 0;
                g.dauer = std::max(34, ansagezeit(a.ansage));
                g.von = g.pos, g.nach = dort;
                g.blick = norm(g.nach - g.pos);
                gefahr(GF::Kreis, g.nach, g.nach, 1.f, 0, g.dauer, 1, a.schaden, i);
            }
            return true;
        }
        case Art::Pustepilz: {
            V2 d = hin(dort);
            g.blick = norm(g.blick + d * .15f);
            if (weit < a.reichweite) {
                g.z = GZ::Ansage, g.t = 0, g.dauer = std::max(50, ansagezeit(a.ansage));
                gefahr(GF::Kreis, g.pos, g.pos, PUFF, 0, g.dauer, 1, a.schaden, i);
            } else
                g.pos = g.pos + d * (v * DT);
            return true;
        }
        case Art::Robbe:
            return robbe(i, ziel), true;
        case Art::Wicht:
            return wicht(i, ziel, weit);
        case Art::Krabbe:
            return krabbe(i, ziel, weit), true;
        case Art::Buddler:
            return buddler(i, ziel, weit), true;
        case Art::Murmel:
            return murmel(i, ziel, weit), true;
        case Art::Kaefer:
            return kaefer(i, ziel, weit), true;
        case Art::Skorpion:
            return skorpion(i, ziel, weit), true;
        case Art::Loewe:
            return loewe(i, ziel, weit), true;
        case Art::Mumie:
            return mumie(i, ziel, weit), true;
        case Art::Kroko:
            return kroko(i, ziel, weit), true;
        case Art::Knoten:
            return knoten(i, ziel, weit), true;
        case Art::Nebelgeist:
            return nebelgeist(i, ziel, weit), true;
        case Art::Kroete:
            return kroete(i, ziel, weit), true;
        case Art::Schwarm:
            return schwarm(i, ziel, weit), true;
        case Art::Schnecke:
            return schnecke(i, ziel, weit), true;
        case Art::Igel:
            return igel(i, ziel, weit), true;
        case Art::Spinne:
            return spinne(i, ziel, weit), true;
        case Art::Kugelblitz:
            return kugelblitz(i, ziel, weit), true;
        case Art::Hagelritter:
            return hagelritter(i, ziel, weit), true;
        case Art::Papierdrache:
            return papierdrache(i, ziel, weit), true;
        case Art::Maulwurf:
            return maulwurf(i, ziel, weit), true;
        case Art::Lunte:
            return lunte(i, ziel, weit), true;
        case Art::Kipp:
            return kippstein(i, ziel, weit), true;
        case Art::Golem:
            return golem1(i, ziel, weit), true;
        case Art::Troll:
            return troll(i, ziel, weit), true;
        case Art::Magus:
            return magus(i, ziel, weit), true;
        case Art::Schuetz:
            return schuetz1(i, ziel, weit), true;
        case Art::Hexe:
            return hexe1(i, ziel, weit), true;
        case Art::Schatz:
            return schatz1(i, weit), true;
        case Art::Socke: {
            if (!hatPaar(i) || !ge[g.paar].flach) return false;
            auto& p = ge[g.paar];  // der anderen aufhelfen geht vor
            V2 d = p.pos - g.pos;
            g.blick = norm(g.blick + norm(d) * .3f);
            if (laenge(d) > 1.15f)
                g.pos = g.pos + hin(p.pos) * (v * DT);
            else if (++p.hilfe >= SOCKE_HILFT[int(stufe)]) {
                p.flach = false, p.hilfe = 0;
                p.leben = std::max(1, p.maxLeben / 2);
                p.z = GZ::Pause, p.t = 0, p.dauer = 40;
                melde(EA::SockeHoch, p.pos, float(g.paar));
            }
            return true;
        }
        default:
            return false;
    }
}
// Während der Ansage. Wahr: hier ist alles erledigt
bool Welt::bandeSagtAn(int i) {
    auto& g = ge[i];
    if (g.art == Art::Flatterling) {
        const int flug = std::min(14, g.dauer - 6);
        if (g.t >= g.dauer - flug) g.pos = g.von + (g.nach - g.von) * std::min(1.f, float(g.t - g.dauer + flug) / flug);
        if (g.t >= g.dauer) g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[int(g.art)].pause;  // sitzt benommen am Boden
        return true;
    }
    if (g.art == Art::Krabbe) return krabbeSchnappt(i), true;
    if (g.art == Art::Skorpion) return skorpionSagtAn(i), true;
    if (g.art == Art::Loewe) return loeweSagtAn(i), true;
    if (g.art == Art::Mumie) return mumieSagtAn(i), true;
    if (g.art == Art::Kroko) return krokoSagtAn(i), true;
    if (g.art == Art::Knoten) return knotenSagtAn(i), true;
    if (g.art == Art::Nebelgeist) return nebelSagtAn(i), true;
    if (g.art == Art::Kroete) return kroeteSagtAn(i), true;
    if (g.art == Art::Maulwurf) return maulwurfSagtAn(i), true;
    if (g.art == Art::Igel) return igelSagtAn(i), true;
    if (g.art == Art::Murmel) {  // springt mit den letzten Takten auf den Kreis
        const int flug = std::min(18, g.dauer - 6);
        if (g.t >= g.dauer - flug) g.pos = g.von + (g.nach - g.von) * std::min(1.f, float(g.t - g.dauer + flug) / flug), imFeld(g.pos, .5f);
        if (g.t >= g.dauer) g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[int(g.art)].pause;
        return true;
    }
    if (g.art == Art::Kaefer) {  // lässt die Hitze ab, danach ist er schwarz und offen
        if (g.t >= g.dauer) melde(EA::KaeferWelle, g.pos, KAEFER_WELLE), kaeferKalt(i, 0), g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[int(g.art)].pause;
        return true;
    }
    if (g.art == Art::Buddler) {
        if (g.t >= g.dauer) g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[int(g.art)].pause, melde(EA::BuddlerHoch, g.pos);
        return true;
    }
    if (g.art == Art::Robbe) {
        if (g.rutscht) return robbeRutscht(i), true;
        if (g.t < g.dauer) return true;
        g.rutscht = true, g.eigen = false, g.praller = g.zahl = g.frist = 0;
        g.von = g.blick * (ROBBE_TEMPO * std::min(1.35f, w.stufe[int(stufe)].tempo));
        melde(EA::RobbeLos, g.pos);
        return true;
    }
    if (g.art == Art::Wicht) {
        if (g.t < g.dauer) return true;
        int wen = -1;
        for (int k = 0; k < MAX_SPIELER; k++)
            if (sp[k].aktiv && sp[k].z != SZ::Blase &&
                (wen < 0 || laenge(sp[k].pos - g.pos) < laenge(sp[wen].pos - g.pos)))
                wen = k;
        for (int n = 0; n < g.stapel && wen >= 0; n++) {  // der erste zielt genau, die anderen daneben
            const float a = zufall.f(0, 6.283f), ab = n ? zufall.f(1.8f, 2.8f) : 0;
            V2 hin = sp[wen].pos + V2{sinus(a), kosinus(a)} * ab;
            imFeld(hin, .5f);
            const int flug = std::max(34, ansagezeit(50)) + n * 9;
            if (auto* f = gefahr(GF::Kreis, hin, g.pos, .95f, 0, flug, 1, w.gegner[int(g.art)].schaden, -1))
                f->schnee = true;
            melde(EA::Schneeball, g.pos, float(n), El::Kein, hin);
        }
        g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[int(g.art)].pause;
        return true;
    }
    if (wildeSagtAn(i)) return true;
    if (!kugelt(g.art)) return false;
    if (g.gekickt) {
        g.pos = g.pos + g.von * DT;
        const bool weit = aufgabe() == ZS::Pilz;  // zum Schleimkönig rollt er weiter, und kleine halten ihn nicht auf
        g.von = g.von * (weit ? .985f : .965f);
        for (int k = 0; k < MAX_GEGNER; k++)  // rollt er in jemanden hinein, pufft es sofort
            if (k != i && ge[k].lebt && (!weit || ge[k].art == Art::Teil) && !steht(ge[k].art) && !ge[k].flach && ge[k].z != GZ::Entsteht && g.t > 5 &&
                !ge[k].gekickt && abstand(ge[k], g.pos) < .95f)
                g.t = g.dauer;
        imFeld(g.pos, .5f);
    }
    for (auto& f : gf)  // der Ring bleibt bei ihm, auch wenn ihn jemand wegschiebt
        if (f.lebt && f.von == i) f.pos = f.nach = g.pos;
    if (g.t >= g.dauer) puff(i);
    return true;
}
// Ein Treffer schießt den Pilz davon wie einen Ball. Ab dann schadet er nur noch der Bande
void Welt::kick(int i, V2 richtung, float stoss, int held) {
    auto& g = ge[i];
    if (laenge(richtung) < .01f) richtung = held >= 0 ? g.pos - sp[held].pos : g.blick * -1.f;
    const bool rollt = g.gekickt;
    g.gekickt = true, g.haltVon = held;
    g.eis = g.netz = g.brand = g.kaelte = 0;
    g.platt = 0;
    richtung = norm(richtung);
    const float pilz[STUFEN] = {-2, .2f, .6f, .86f}, knapp = aufgabe() == ZS::Pilz ? pilz[int(stufe)] : stufe == Stufe::Leicht ? .7f : .86f;
    if (bossKampf())  // sanfte Hilfe: ungefähr zum Boss heißt genau zum Boss, auf Leicht hilft jeder Schlag
        for (int k : boss.teil)
            if (k >= 0 && ge[k].lebt &&
                punkt(norm(ge[k].pos - g.pos), richtung) > knapp) {
                richtung = norm(ge[k].pos - g.pos);
                break;
            }
    g.von = richtung * std::min(13.f, (aufgabe() == ZS::Pilz ? 10.f : 7.5f) + stoss * .5f);
    g.blick = norm(richtung) * -1.f;
    g.blitz = 8;
    melde(EA::Kick, g.pos, float(held));
    if (rollt) return;  // weitere Schläge lenken ihn nur um. Sonst pufft er nie, solange jemand draufhaut
    g.z = GZ::Ansage, g.t = 0, g.dauer = aufgabe() == ZS::Pilz ? 74 : 58;
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    if (auto* f = gefahr(GF::Kreis, g.pos, g.pos, g.art == Art::Lunte ? LUNTE_R : PUFF, 0, g.dauer, 1, 0, i)) f->freund = true;
}
void Welt::puff(int i) {
    auto& g = ge[i];
    const int held = g.gekickt ? g.haltVon : -1;
    const V2 p = g.pos;
    const bool bombe = g.art == Art::Lunte;
    const float weite = bombe ? LUNTE_R : PUFF;
    geschafft(i, held);
    for (auto& f : gf)
        if (f.von == i) f.lebt = false;
    if (bombe) melde(EA::Explosion, p, weite, El::Bombe);
    else melde(EA::Puff, p, weite);
    int n = 0;
    const bool pilz = aufgabe() == ZS::Pilz;
    bool boss1 = false;  // trifft er beide Schleimkönige, zählt das nur einmal
    for (int k = 0; k < MAX_GEGNER; k++) {
        auto& o = ge[k];
        if (k == i || !o.lebt || steht(o.art) || o.flach || o.z == GZ::Entsteht || abstand(o, p) > weite + .3f) continue;
        n++;
        if (kugelt(o.art)) {  // Kettenreaktion
            if (!o.gekickt) kick(k, o.pos - p, 4, held);
            continue;
        }
        const bool echt = int(o.art) < ARTEN;
        if (!echt && pilz) {
            if (g.gekickt && !std::exchange(boss1, true)) panzerAb(ZS::Pilz, p, held);
            continue;
        }
        schadeGegner(k, echt ? 2 + o.maxLeben * (hart() ? 7 : bombe ? 14 : 11) / 20 : bombe ? 12 : 4, o.pos - p, 8, still(held), Ha::Knall);
        if (echt && ge[k].lebt) betaeube(k, 70);
        if (!echt && g.gekickt && o.art == Art::Teil && !boss1) boss1 = true, bossAufgabe(.34f);
    }
    gutschrift(held, 3 * n);
}
// Wahr: der Treffer ist damit erledigt
bool Welt::bandeGetroffen(int i, V2 richtung, float stoss, int held, Ha art, int schaden) {
    auto& g = ge[i];
    if (g.art == Art::Wicht) return wichtGetroffen(i, richtung, stoss, held, art, schaden);
    if (g.art == Art::Krabbe && g.jagt >= 0 && held >= 0 && held != g.jagt) krabbeLos(i, held);  // ein Freund hilft, auch aus der Ferne
    if (g.art == Art::Robbe && g.rutscht && art != Ha::Neben) {  // im Sausen getroffen: jetzt saust sie für uns
        if (g.blitz > 0) return true;
        if (laenge(richtung) < .01f) richtung = g.von * -1.f;
        g.von = norm(richtung) * std::max(ROBBE_TEMPO, laenge(g.von));
        g.eigen = true, g.geschubst = held, g.blitz = 8;
        g.zahl = g.frist = g.praller = 0;
        gutschrift(held, 4);
        melde(EA::Kick, g.pos, float(held));
        return true;
    }
    if (g.art == Art::Skorpion && skorpionGetroffen(i, stoss, held, art)) return true;
    if (g.art == Art::Loewe && loeweGetroffen(i, held, art)) return true;
    if (g.art == Art::Igel && igelTreffer(i, held, art)) return true;
    if (g.art == Art::Spinne && spinneTreffer(i, held, art)) return true;
    if (g.art == Art::Kugelblitz && kugelblitzTreffer(i, richtung, stoss, held, art)) return true;
    if (g.art == Art::Hagelritter && ritterTrifft(i, held, art)) return true;
    if (g.art == Art::Papierdrache && drachenTrifft(i, held, art)) return true;
    if (g.art == Art::Maulwurf && maulwurfTreffer(i, held, richtung, art)) return true;
    if (riesig(g.art) && starkGetroffen(i, held, art)) return true;
    if (g.art == Art::Kipp && !kippLiegt(g)) {  // im Stehen ist er steinhart
        if (g.z == GZ::Entsteht || art == Ha::Neben || g.eis > 0) return g.eis <= 0;
        if (art == Ha::Knall) {
            for (auto& f : gf)
                if (f.von == i) f.lebt = false;
            kippFaellt(i);
            return true;
        }
        if (g.blitz <= 0) g.blitz = 6, melde(EA::KippKlonk, g.pos + V2{0, .3f}, float(held));
        return true;
    }
    if (kugelt(g.art)) {
        if (art != Ha::Neben && g.blitz <= 0) kick(i, richtung, stoss, held);
        return true;
    }
    if (gluehend(g) && art == Ha::Nah) {  // viel zu heiß zum Anfassen
        if (held >= 0 && g.blitz <= 0) {
            auto& p = sp[held];
            if (p.kraft != Kr::Riese) p.schub = p.schub + norm(p.pos - g.pos) * 8.f;
            melde(EA::KaeferHeiss, p.pos, float(held));
        }
        g.blitz = 5;
        return true;
    }
    if (g.art == Art::Socke) {
        if (g.flach) return true;
        if (hatPaar(i)) ge[g.paar].hilfe = 0;  // beim Aufhelfen gestört
        return false;
    }
    if (!hatDeckel(g.art) || ungedeckt(g) || art == Ha::Neben || laenge(richtung) < .01f) return false;
    if (art == Ha::Knall) {  // eine Druckwelle wirft ihn um
        g.zahl = 0;
        betaeube(i, 130);
        return false;
    }
    if (punkt(norm(richtung) * -1.f, g.blick) < .2f) return false;  // von der Seite oder von hinten
    if (g.blitz <= 0) {
        melde(EA::Abprall, g.pos + g.blick * .6f);
        g.zahl++;
    }
    g.blitz = 5;
    g.schub = g.schub + norm(richtung) * (stoss * .35f);
    if (g.zahl >= DECKEL_HAELT) {  // wer nur draufhaut, kommt auch ans Ziel, es dauert nur länger
        g.zahl = 0;
        betaeube(i, 110);
    }
    return true;
}
bool Welt::hatPaar(int i) const {
    const auto& g = ge[i];
    return g.art == Art::Socke && g.paar >= 0 && ge[g.paar].lebt && ge[g.paar].art == Art::Socke &&
           ge[g.paar].paar == i;
}
// Der letzte Lebenspunkt einer Socke ist weg. Wahr: sie bleibt liegen und wartet auf die andere
bool Welt::sockeFaellt(int i, int held) {
    auto& g = ge[i];
    if (!hatPaar(i)) return false;
    if (ge[g.paar].flach) {
        melde(EA::Staub, ge[g.paar].pos, 1);
        geschafft(g.paar, held);
        return false;
    }
    g.flach = true, g.leben = 1, g.hilfe = 0;
    g.z = GZ::Pause, g.t = 0, g.dauer = 30;
    g.brand = g.eis = g.netz = g.markiert = g.kaelte = g.frost = g.muerbe = 0;
    g.schub = {}, g.blitz = 0;
    kuchenZurueck(g);
    melde(EA::SockeFaellt, g.pos);
    return true;
}
}  // namespace sim
