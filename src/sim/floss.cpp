// 5-1 „Floßfahrt": Alle stehen auf einem Floß, und es fährt dorthin, wohin sie den Stick drücken. Felsen umfahren, Glocken einsammeln.
// Ab der zweiten Strecke klettern Krabben an Bord und klauen Glocken: hinunterhauen. In der dritten ziehen Strudel. Am Ende trägt eine große Welle alle an den
// Strand. Ein Rums kostet kein Herz. Orte: x vom linken Rand des Platzes aus, z von seiner Mitte
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr float TEMPO[3] = {3.3f, 3.9f, 4.5f}, SCHNELL[STUFEN] = {.85f, 1.f, 1.16f, 1.3f}, LENKT = 4.2f, FREI = FL_QUER / 2 - .4f;
constexpr float LUECKE[STUFEN] = {3.f, 2.4f, 1.7f, 1.3f}, WEIT[STUFEN] = {1.f, 1.4f, 2.f, 2.4f};  // so viel Platz ist neben dem Weg bis zum Felsen. WEIT: so viel weiter muss man hinüber
constexpr float DENKT[STUFEN] = {1.5f, 1.1f, .7f, .4f}, DENKT_MEHR[STUFEN] = {.4f, .3f, .2f, .12f};     // Sekunden zum Schauen, dazu für jeden weiteren Helden
constexpr float DRUCK[STUFEN] = {.45f, .55f, .7f, .85f}, FELS_X = FL_HX + .75f;                        // mit so viel Druck am Stick reicht es
constexpr float HOLT[STUFEN] = {1.7f, 1.5f, 1.35f, 1.2f}, HOLT_Y = .4f;                                 // so nah unter der Glocke am Ballon, so hoch im Sprung
constexpr int PUFFER[STUFEN] = {3, 2, 1, 1}, RUMST = 60, SINKT = 110, WELLE = 150, FERTIG = 120;
constexpr int KRABBE_KLAUT[STUFEN] = {8, 6, 5, 4};  // Sekunden, dann nimmt sie eine Glocke mit
constexpr float FOLGT_NEIGT = .11f, FOLGT_QUER = .11f, SIEHT = 25;  // so weit vor dem Floß, noch außerhalb des Bildes, kommt ein Fels in den Weg
}  // namespace
bool Welt::flLaeuft() const { return spiel.art == SA::Floss && kampf >= 0 && !gewonnen; }
V2 Welt::flOrt(V2 o) const { return V2{plan.kampf[size_t(kampf)].f.a.x, feldMitte().z} + o; }
float Welt::flTempo() const { return TEMPO[std::clamp(spiel.runde, 1, 3) - 1] * SCHNELL[int(stufe)]; }
int Welt::flNoch() const { return std::max(0, PUFFER[int(stufe)] + std::max(0, floss.versuch - 1) + 1 - floss.stoesse); }
// Zuerst entsteht der Weg, dann alles andere: Glocken liegen auf ihm, Felsen daneben. Von einer Lücke zur nächsten bleibt genug Zeit zum Hinüberlenken.
// Zu mehreren dauert es länger, bis alle in dieselbe Richtung drücken, also liegen die Felsen dann weiter auseinander
void Welt::flStrecke() {
    auto& s = floss;
    s.dinge.clear(), s.spur = {{0, 0}}, s.gab0 = s.gab;
    const int st = int(stufe), ende = teile() - 1;
    const float ruhe = (1 + .15f * float(std::min(s.versuch, 4))) * (helfer ? 1.15f : 1.f), zeit = (DENKT[st] + DENKT_MEHR[st] * float(spielerzahl() - 1)) * ruhe;
    float seite = zufall.n() % 2 ? 1.f : -1.f, war = 0, x = FL_AB + haltepunkt * FL_RUNDE;
    int gruppe = 0, luft = 0;
    bool frei = true;
    for (int r = haltepunkt; r <= ende; r++) {
        const float ab = FL_AB + r * FL_RUNDE, bis = ab + FL_RUNDE - (r == ende ? 14 : 6), tempo = TEMPO[r] * SCHNELL[st];
        for (int nr = 0;; nr++) {
            const int art = nr % 2 == 0 ? 0 : nr == 1 && r ? 3 : int(zufall.n() % 3) ? 0 : r > 1 ? 2 : 1;  // jede zweite Lücke ist sicher ein Fels
            const float z = seite * (LUECKE[st] + zufall.f(.3f, WEIT[st])), quer = std::max(0.f, std::fabs(z - war) - 2 * LUECKE[st]);
            const float hin = (frei ? 1 : 2) * FELS_X + tempo * (zeit + quer / (LENKT * DRUCK[st]));  // so weit bis zur nächsten Lücke
            const float neu = std::max(x + hin, ab + 11);
            if (neu > bis) break;
            auto lege = [&](int was, float dx, float dz) {
                FlDing d;
                d.art = was, d.o = {neu + dx, std::clamp(dz, -FREI, FREI)}, d.gruppe = gruppe;
                s.dinge.push_back(d);
            };
            gruppe++;
            const float weg = neu - x - (frei ? 1 : 2) * FELS_X;  // unterwegs zeigt eine Glocke, wohin es geht. Ab und zu hängt sie hoch
            if (weg > 3.5f) lege(nr && art != 3 && luft++ % 2 == 0 ? 3 : 1, -FELS_X - weg * .5f, (war + z) / 2);
            s.spur.push_back({x + (frei ? 0 : FELS_X), war}), s.spur.push_back({neu - FELS_X, z});
            if (art == 0) {  // Felsen quer im Wasser. Dort, wo die Glocken hängen, geht es durch
                const float weit = LUECKE[st] + FL_HZ + .7f, f = z - seite * weit;
                lege(0, 0, f), s.dinge.back().sucht = true;
                if (std::fabs(f) + FL_HZ + .7f < FREI - 1.2f || r) lege(0, .8f, f - seite * 2.7f);
                for (int k = 0; k < 3; k++) lege(1, -1.4f + k * 1.4f, z);
            } else if (art == 1)
                for (int k = 0; k < 4; k++) lege(1, k * 1.5f - 2.2f, z);
            else if (art == 2)  // der Strudel zieht vom Weg fort: dagegenlenken
                lege(2, 0, z - seite * 4.8f), lege(1, -.8f, z), lege(1, .8f, z);
            else
                lege(3, -.5f * tempo, z - .6f), lege(3, .5f * tempo, z + .6f);  // eine Sekunde dazwischen: landen und noch einmal springen
            war = z, x = neu, seite = -seite, frei = false;
        }
    }
    s.spur.push_back({x + FELS_X, war}), s.spur.push_back({2 * feldHalb().x, war});
    s.alle = s.gab + int(std::count_if(s.dinge.begin(), s.dinge.end(), [](auto& d) { return d.art == 1 || d.art == 3; }));
    for (auto& k : wertung.k) k.pos.z = flOrt({0, flSpur(k.pos.x - flOrt({}).x)}).z;
}
float Welt::flSpur(float x) const {
    const auto& s = floss.spur;
    for (size_t k = 1; k < s.size(); k++)
        if (x < s[k].x) return s[k - 1].z + (s[k].z - s[k - 1].z) * std::clamp((x - s[k - 1].x) / std::max(.01f, s[k].x - s[k - 1].x), 0.f, 1.f);
    return s.empty() ? 0 : s.back().z;
}
void Welt::flStarten() {
    floss = Floss{};
    spiel.runde = std::min(haltepunkt, teile() - 1) + 1;
    floss.o = {FL_AB + haltepunkt * FL_RUNDE, 0};
    flStrecke();
    int nr = 0;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) {
            sp[i].pos = flOrt(floss.o + V2{nr % 2 ? -1.4f : 1.2f, spielerzahl() == 1 ? 0.f : nr < 2 ? -1.1f : 1.1f}), nr++;
            sp[i].y = 0, sp[i].schub = {};
        }
    floss.krabbeIn = 5 * TAKT;
}
void Welt::flRand(V2& p, float r) const {
    if (!plan.strand) return;
    if (!flLaeuft()) {  // vorher und nachher ist das Wasser tief: niemand geht hinein
        for (auto& k : plan.kampf) {
            const V2 a{k.f.a.x, k.f.mitte().z};
            const float x = p.x - a.x;
            if (k.spiel == SA::Planken && !plLaeuft() && x > PL_UFER - r && x < float(k.teile()) * PL_RUNDE + r) p.x = a.x + (x < k.f.halb().x ? PL_UFER - r : float(k.teile()) * PL_RUNDE + r);
            const float lang = k.f.b.x - k.f.a.x;
            if (k.spiel == SA::Floss && x > 2 && x < lang - FL_HX) {  // auf dem Floß darf man noch stehen
                const bool vorn = x < lang / 2, neben = std::fabs(p.z - a.z) > FL_HZ - r;
                if (neben && x < 3) { p.x = a.x + std::min(x, 2.6f); continue; }  // neben dem Floß ist das Ufer zu Ende
                if (neben && x > lang - FL_HX - .5f) { p.x = a.x + lang - FL_HX; continue; }
                p.x = a.x + (vorn ? std::min(x, FL_AB + FL_HX - r) : std::max(x, lang - 7 - FL_HX + r));
                p.z = std::clamp(p.z, a.z - FL_HZ + r, a.z + FL_HZ - r);
            }
        }
        return;
    }
    if (floss.fertig > WELLE) return;
    const V2 m = flOrt(floss.o);
    p = {std::clamp(p.x, m.x - FL_HX + r, m.x + FL_HX - r), std::clamp(p.z, m.z - FL_HZ + r, m.z + FL_HZ - r)};
}
void Welt::flRumst(FlDing& d) {
    auto& s = floss;
    for (auto& q : s.dinge)
        if (q.art == 0 && q.gruppe == d.gruppe && !q.weg) q.weg = true, q.t = 0;
    s.rumst = RUMST, s.stoesse += !gelenkt() ? 4 : 1;  // lenkt niemand, hält es nichts aus
    s.tempo *= .3f, s.quer = (s.o.z > d.o.z ? 1.f : -1.f) * 3.2f;
    for (int i = 0; i < MAX_SPIELER; i++)  // alle rutschen quer übers Deck
        if (sp[i].aktiv && sp[i].y < .3f) sp[i].schub = {5.5f, zufall.f(-3, 3)}, sp[i].rennt = false;
    melde(EA::FlRumst, flOrt(d.o), float(s.stoesse));
    if (!flNoch()) {
        s.sinkt = 1;
        melde(EA::FlSinkt, flOrt(s.o));
    }
}
void Welt::flKrabben() {
    auto& s = floss;
    if (spiel.runde > 1 && !s.fertig && --s.krabbeIn <= 0) {
        const int darf = std::min(FL_KRABBEN, 1 + (spielerzahl() > 1) + (stufe >= Stufe::Schwer) + (spielerzahl() > 2));
        int da = 0;
        for (auto& k : s.krabbe) da += k.z > 0;
        s.krabbeIn = int(zufall.f(4.5f, 7.f) * TAKT * (stufe == Stufe::Leicht ? 1.5f : stufe == Stufe::Hardcore ? .7f : 1.f));
        for (auto& k : s.krabbe)
            if (!k.z && da < darf && s.o.x < 2 * feldHalb().x - 26) {
                k = FlKrabbe{};
                k.z = 1, k.o = {zufall.f(-2.4f, 2.4f), (zufall.n() % 2 ? 1.f : -1.f) * (FL_HZ - .45f)};
                melde(EA::FlKrabbe, flOrt(s.o + k.o));
                break;
            }
    }
    for (auto& k : s.krabbe) {
        if (!k.z) continue;
        k.t++;
        if (k.z == 1 && k.t > 40) k.z = 2, k.t = 0;  // oben
        if (k.z == 3) {
            if (k.t > 40) k.z = 0;
            continue;
        }
        const V2 o = flOrt(s.o + k.o);
        if (k.z == 2 && k.t > KRABBE_KLAUT[int(stufe)] * TAKT) {
            k.z = 3, k.t = 0, k.klaut = s.glocken > 0;
            s.glocken = std::max(0, s.glocken - 1);
            melde(EA::FlKrabbeKlaut, o, float(k.klaut));
            continue;
        }
        auto fort = [&](int wer) {
            k.z = 3, k.t = 0;
            if (wer >= 0) gutschrift(wer, 3);
            teamPunkte++;
            melde(EA::FlKrabbeWeg, o, float(wer));
        };
        for (int i = 0; i < MAX_SPIELER && k.z < 3; i++) {
            const auto& p = sp[i];
            if (!p.aktiv) continue;
            const V2 d = o - p.pos;
            const float l = laenge(d);
            if (p.z == SZ::Angriff && p.t < 16 && l < 2.3f && (l < 1.2f || punkt(norm(d), p.blick) > .3f)) fort(i);
        }
        for (auto& g : gs)
            if (g.lebt && k.z < 3 && g.art != GA::Feind && laenge(g.pos - o) < .8f) g.lebt = false, fort(g.besitzer);
        for (size_t n = 0, viele = ereignisse.size(); n < viele && k.z < 3; n++)
            if (const Ereignis e = ereignisse[n]; e.art == EA::Sprungschlag && laenge(e.pos - o) < e.wert + .3f) fort(-1);
    }
}
// Wohin drücken sie? Es zählen nur die, die drücken, und ein Mensch geht den Computerfreunden vor. Wer gerade zuhaut, lenkt nicht
bool Welt::flMensch() const {
    for (auto& p : sp)
        if (p.aktiv && !p.computer && takt - p.regt < 5 * TAKT) return true;
    return false;
}
float Welt::flStick() const {
    const bool mensch = flMensch();
    float g = 0;
    int n = 0;
    for (auto& p : sp) {
        if (!p.aktiv || p.z == SZ::Angriff || (mensch && p.computer) || std::fabs(p.vorher.weg.z) < .25f) continue;
        g += std::clamp(p.vorher.weg.z * 1.25f, -1.f, 1.f), n++;
    }
    return n ? g / float(n) : 0;
}
// Dort ist das Floß in so vielen Sekunden, wenn alle weiter so drücken
V2 Welt::flWeg(float sek) const {
    const auto& s = floss;
    const float g = flStick();
    V2 o = s.o;
    float quer = s.quer, neigt = s.neigt;
    for (float t = 0; t < sek; t += .05f) {
        neigt += (g - neigt) * std::min(1.f, 3 * FOLGT_NEIGT), quer += (neigt * LENKT - quer) * std::min(1.f, 3 * FOLGT_QUER);
        o = o + V2{s.tempo, quer} * .05f;
        o.z = std::clamp(o.z, -FREI + 1.4f, FREI - 1.4f);
    }
    return o;
}
bool Welt::flFels(V2 o) const {
    return std::any_of(floss.dinge.begin(), floss.dinge.end(), [&](auto& d) { return d.art == 0 && !d.weg && std::fabs(d.o.x - o.x) < FL_HX + .75f && std::fabs(d.o.z - o.z) < FL_HZ + .7f; });
}
bool Welt::flSpiel() {
    auto& s = floss;
    const V2 vor = s.o;
    s.t++;
    s.rumst = std::max(0, s.rumst - 1);
    if (s.sinkt) {  // zu viele Rumser: Der Abschnitt beginnt noch einmal, mit mehr Platz
        if (++s.sinkt > SINKT) {
            const int v = s.versuch + mitgemacht(), hatte = s.hatte, gab = s.gab;
            flStarten(), floss.versuch = v, floss.glocken = floss.hatte = hatte, floss.gab = gab, flStrecke();
            melde(EA::FlNochmal, flOrt(floss.o), float(v));
        }
        return true;
    }
    if (s.fertig) {  // die große Welle hebt das Floß und setzt es auf den Sand
        if (++s.fertig > WELLE + FERTIG) return false;
        if (s.fertig <= WELLE) {
            const float f = float(s.fertig) / WELLE;
            s.o = {s.endeAb + (2 * feldHalb().x - 7 - s.endeAb) * f, s.o.z * .97f};
            s.hoch = 7.2f * f * (1 - f), s.neigt *= .95f;
            if (s.fertig == WELLE) s.hoch = 0, melde(EA::FlLandet, flOrt(s.o));
        }
    } else {
        const float g = flStick();
        s.neigt += (g - s.neigt) * FOLGT_NEIGT;
        float zieht = 0, bremst = 1;
        for (auto& d : s.dinge)
            if (d.art == 2 && std::fabs(d.o.x - s.o.x) < 5.5f)
                if (const float l = laenge(d.o - s.o); l < 5.5f) zieht += (d.o.z > s.o.z ? 1.f : -1.f) * 1.7f * (1 - l / 5.5f) * std::min(1.f, std::fabs(d.o.z - s.o.z)), bremst = std::min(bremst, .55f + .45f * l / 5.5f);
        s.quer += (s.neigt * LENKT + zieht - s.quer) * (s.rumst > 30 ? .02f : FOLGT_QUER);
        s.tempo += (flTempo() * bremst - s.tempo) * .03f;
        s.o = s.o + V2{s.tempo, s.quer} * DT;
        if (std::fabs(s.o.z) > FREI - 1.4f) s.o.z = std::clamp(s.o.z, -FREI + 1.4f, FREI - 1.4f), s.quer *= .5f;
        for (auto& d : s.dinge)
            if (d.sucht && d.o.x < s.o.x + SIEHT)
                if (d.sucht = false; !gelenkt()) d.o.z = std::clamp(s.o.z + zufall.f(-.9f, .9f), -FREI, FREI);
        auto geholt = [&](FlDing& d) {
            d.weg = true, d.t = 0, s.glocken++;
            if (s.glocken % 4 == 0) teamPunkte++;
            melde(EA::FlGlocke, flOrt(d.o), float(s.glocken), El::Kein, {float(d.art == 3), 0});
        };
        for (auto& d : s.dinge) {
            if (d.weg) {
                d.t++;
                continue;
            }
            const V2 q = d.o - s.o;
            if (d.art == 0 && std::fabs(q.x) < FL_HX + .75f && std::fabs(q.z) < FL_HZ + .7f && !s.rumst) {
                flRumst(d);
                if (s.sinkt) break;
            } else if (d.art == 1 && std::fabs(q.x) < FL_HX + .5f && std::fabs(q.z) < FL_HZ + .6f) {
                for (int i = 0; i < MAX_SPIELER; i++)
                    if (sp[i].aktiv) gutschrift(i, 1);
                geholt(d);
            } else if (d.art == 3 && std::fabs(q.x) < FL_HX + 1.5f) {  // die hängt hoch: Einer springt darunter
                const V2 o = flOrt(d.o);
                for (int i = 0; i < MAX_SPIELER && !d.weg; i++)
                    if (sp[i].aktiv && sp[i].z != SZ::Blase && sp[i].y > HOLT_Y && laenge(sp[i].pos - o) < HOLT[int(stufe)]) gutschrift(i, 3), geholt(d);
            } else if (d.art == 2 && laenge(q) < 3.6f && d.t++ % 90 == 0)
                melde(EA::FlStrudel, flOrt(d.o));
        }
        if (spiel.runde < teile() && s.o.x > FL_AB + spiel.runde * FL_RUNDE) {
            haltepunkt = spiel.runde++, s.stoesse = s.versuch = 0, s.hatte = s.glocken;
            s.gab = int(std::count_if(s.dinge.begin(), s.dinge.end(), [&](auto& d) { return (d.art == 1 || d.art == 3) && d.o.x < FL_AB + float(haltepunkt) * FL_RUNDE; })) + s.gab0;
            melde(EA::FlRunde, flOrt(s.o), float(spiel.runde));
        }
        if (s.o.x > 2 * feldHalb().x - 24) {
            s.fertig = 1, s.endeAb = s.o.x;
            for (auto& k : s.krabbe)
                if (k.z) k.z = 3, k.t = 0;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) gutschrift(i, 8);
            teamPunkte += 4 * anteil(Art::Knochling);
            melde(EA::FlWelle, flOrt(s.o), float(s.glocken));
        }
    }
    flKrabben();
    for (int i = 0; i < MAX_SPIELER; i++)
        if (auto& p = sp[i]; p.aktiv) p.pos = p.pos + (s.o - vor), flRand(p.pos, .45f);
    for (auto& g : gs)
        if (g.lebt) g.pos = g.pos + (s.o - vor);
    return true;
}
// Diese Glocke am Ballon holt er: die nächste über dem Deck, wenn kein anderer Computerfreund näher ist. Ein Mensch darf zuerst
const FlDing* Welt::flBallon(int i) const {
    const V2 m = flOrt(floss.o);
    for (auto& d : floss.dinge) {
        const V2 q = d.o - floss.o;
        if (d.art != 3 || d.weg || std::fabs(q.z) > FL_HZ + .4f || q.x < -FL_HX - .3f || q.x > (flMensch() ? -.8f : FL_HX + 1.f)) continue;
        const float l = laenge(sp[size_t(i)].pos - m - q);
        bool naeher = false;
        for (int k = 0; k < MAX_SPIELER; k++) naeher |= k != i && sp[k].aktiv && sp[k].computer && laenge(sp[k].pos - m - q) + (k > i ? .01f : 0) < l;
        if (!naeher) return &d;
    }
    return nullptr;
}
// Wohin soll das Floß? Alle schauen auf dieselbe Strecke und drücken in dieselbe Richtung. Mit einem Menschen an Bord geht er vor
bool Welt::flComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = floss;
    const auto& p = sp[i];
    if (!flLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.sinkt) return true;
    const V2 m = flOrt(s.o), o = p.pos - m;
    float nah = 1e9f;
    const FlKrabbe* wen = nullptr;
    for (auto& k : s.krabbe)
        if (k.z == 1 || k.z == 2) {
            const float l = laenge(k.o - o);
            bool naeher = mitMensch() && (k.z == 1 || k.t < 3 * TAKT);  // einer genügt, und der Mensch darf zuerst
            for (int q = 0; q < MAX_SPIELER; q++) naeher |= q != i && sp[q].aktiv && sp[q].computer && laenge(sp[q].pos - m - k.o) + (q > i ? .01f : 0) < l;
            if (!naeher && l < nah) nah = l, wen = &k;
        }
    if (wen) {
        const V2 d = wen->o - o;
        if (nah > 1.7f) e.weg = norm(d);
        else e.ziel = norm(d), e.weg = norm(d) * .3f, e.angriff = (s.t + i * 5) % 26 < 3;
        return true;
    }
    if (const FlDing* d = flBallon(i)) {  // Glocke am Ballon: darunter laufen und springen
        const V2 q = flOrt(d->o) - p.pos, hin = q - V2{s.tempo * .3f, 0};  // er kommt entgegen
        e.weg = laenge(hin) > .35f ? norm(hin) * std::min(1.f, laenge(hin)) : V2{};
        e.hoch = p.y > .02f ? p.vy > 0 : laenge(q) < 1.1f;
        return true;
    }
    // Jede Spur in Gedanken abfahren: Wo rumst es, wo klingelt es?
    const float sek = 1.8f + 2.2f * koennen;
    std::vector<const FlDing*> nah2;
    for (auto& d : s.dinge)
        if (!d.weg && d.o.x > s.o.x - FL_HX - 1 && d.o.x < s.o.x + s.tempo * sek + FL_HX + 2) nah2.push_back(&d);
    float best = 1e9f, hin = s.o.z;
    for (float z = -FREI + 1.5f; z < FREI - 1.4f; z += .8f) {
        float wert = std::fabs(z - s.o.z) * .15f + std::fabs(z) * .06f, quer = s.quer, neigt = s.neigt;
        V2 q = s.o;
        uint32_t war = 0;
        for (float t = 0; t < sek; t += .1f) {
            neigt += (std::clamp((z - q.z) * .9f - quer * .25f, -1.f, 1.f) - neigt) * .5f;
            quer += (neigt * LENKT - quer) * .5f, q = q + V2{std::max(s.tempo, 2.5f), quer} * .1f;
            for (size_t k = 0; k < nah2.size() && k < 32; k++) {
                const auto& d = *nah2[k];
                const float dx = std::fabs(d.o.x - q.x), dz = std::fabs(d.o.z - q.z);
                if (d.art == 2 && dx < 4 && dz < 4.5f) wert += .12f * (4.5f - dz);
                if (war >> k & 1 || dx > FL_HX + .8f) continue;
                if (d.art == 0 && dz < FL_HZ + .95f) wert += 30 - 5 * t, war |= 1u << k;
                if (d.art == 1 && dz < FL_HZ + .5f) wert -= 1, war |= 1u << k;
                if (d.art == 3 && dz < FL_HZ - .2f) wert -= 1, war |= 1u << k;
            }
        }
        if (wert < best) best = wert, hin = z;
    }
    const uint32_t h = (uint32_t(s.t / 45) * 2654435761u + uint32_t(i + 1) * 40503u) >> 16;
    float soll = std::clamp((hin - s.o.z) * .9f - s.quer * .25f, -1.f, 1.f);
    if (float(h % 100) > 40 + 65 * koennen) soll *= .3f;
    if (std::fabs(soll) < .25f) soll = 0;
    const float x = spielerzahl() > 2 ? (float(i) - 1.5f) * 1.5f : i % 2 ? -1.4f : 1.3f;
    e.weg = {std::clamp((x - o.x) * .8f, -.6f, .6f), soll * .8f};
    if (flMensch()) e.weg.z = std::fabs(o.z) > 1.4f ? (o.z > 0 ? -.3f : .3f) : 0;  // der Mensch lenkt, er bleibt in der Mitte
    if (laenge(e.weg) < .2f) e.weg = {};
    return true;
}
}  // namespace sim
