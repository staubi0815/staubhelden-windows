// 4-5 „Lanzenstechen": Die Helden reiten auf Ponys vor der Schranke, dahinter kommt der Knochenritter entgegen. Goldene Ringe geben Schwung für
// alle, über Hürden wird gesprungen (B), und wenn der Ritter da ist, senkt A im richtigen Augenblick die Lanze. Gezählt wird, was alle zusammen
// schaffen. Vier Anritte, jeder nimmt ihm ein Stück Rüstung ab, nach jedem wird gewendet. Reicht es nicht, kommt derselbe noch einmal
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
constexpr float TEMPO[STUFEN] = {8.2f, 9.2f, 10.2f, 11.2f}, BRAUCHT[STUFEN] = {.8f, 1.25f, 1.6f, 1.95f};
constexpr int GUT[STUFEN] = {24, 17, 13, 10}, GENAU[STUFEN] = {10, 7, 5, 4};  // Takte neben dem richtigen Augenblick
constexpr float RAND = LZ_LANG / 2 - 4, VORN = 14, RUTSCHT = 7.2f;
constexpr float NAH = 10, RUHIG = .55f, ROT_AB = 25;  // eins nach dem anderen: erst Ringe, dann die rote Bahn, und die letzten Meter zum Stoß gehen langsam
constexpr int ZAEHLT = 78;                            // ab so vielen Takten vorher gilt A als Stoß, so lange ist auch der Ring zu sehen
bool Welt::lzLaeuft() const { return spiel.art == SA::Lanze && kampf >= 0 && !gewonnen; }
int Welt::lzBis() const {  // so viele Takte bis zum Treffen
    const auto& s = lanze;
    return s.z == 1 ? int((s.richtung * VORN - s.x) * s.richtung / std::max(4.f, s.tempo) * TAKT) : 9999;
}
int Welt::lzReiter() const {  // wer gerade gar nicht mitspielt, macht es den anderen nicht schwerer
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) n += spieltMit(i);
    return std::max(1, n);
}
float Welt::lzSoll() const {
    return std::max(.7f, float(lzReiter()) * BRAUCHT[int(stufe)] * (1 - .12f * float(std::min(lanze.versuch, 4))) * (helfer ? .8f : 1.f));
}
int Welt::lzFenster(bool genau) const { return int(float(genau ? GENAU[int(stufe)] : GUT[int(stufe)]) * (1 + .15f * float(std::min(lanze.versuch, 4)))); }
bool Welt::lzRot(float z) const { return lanze.spurDa && std::fabs(z - lanze.spur) < LZ_SPUR; }
void Welt::lzStarten() {
    lanze = Lanze{};
    lanze.saat = zufall.n() % 1000;
    spiel.runde = std::min(haltepunkt, LZ_RUNDEN - 1) + 1;
    auto& s = lanze;
    s.richtung = spiel.runde % 2 ? 1 : -1;
    int k = 0;
    const int n = spielerzahl();
    for (int i = 0; i < MAX_SPIELER; i++) {
        s.r[size_t(i)] = LzReiter{};
        if (!sp[i].aktiv) continue;
        s.r[size_t(i)].z = LZ_OBEN + 1 + (LZ_UNTEN - LZ_OBEN - 2) * (n > 1 ? float(k) / float(n - 1) : .5f), k++;
    }
    lzAnritt();
}
// Ringe, Hürden und die rote Bahn für diesen Anritt
void Welt::lzAnritt() {
    auto& s = lanze;
    const int r = spiel.runde, n = spielerzahl(), st = int(stufe);
    s.z = 0, s.t = 0, s.x = -float(s.richtung) * RAND, s.tempo = 0, s.ritter = float(s.richtung) * RAND;
    s.dinge.clear(), s.spurDa = false, s.wechselt = 0, s.traf = 0, s.wert = 0;
    for (auto& q : s.r) q.hops = -1, q.zwei = false, q.wackelt = q.raus = 0, q.stoss = -1, q.gab = 0;
    const float d = float(s.richtung);
    auto stelle = [&](int art, float weit, float z) { s.dinge.push_back({art, {-d * RAND + d * weit, std::clamp(z, LZ_OBEN + .4f, LZ_UNTEN - .4f)}}); };
    const float mitte = (LZ_OBEN + LZ_UNTEN) / 2, halb = (LZ_UNTEN - LZ_OBEN) / 2;
    const bool huerden = r == 2 || r == 4;
    float vorher = mitte;
    int nr = 0;
    for (float weit = 11; weit < RAND + VORN - 9; weit += huerden ? 6.2f : 5.4f, nr++) {
        if (huerden && nr % 2 == 1) {  // eine Hürde über einen Teil der Bahn, auf Schwer über die ganze
            const float z = zufall.f(-1, 1) * (halb - LZ_HUERDE);
            stelle(1, weit, mitte + z);
            if (st > 1 || n > 2) stelle(1, weit, mitte + (z > 0 ? z - 2 * LZ_HUERDE : z + 2 * LZ_HUERDE));
            continue;
        }
        const int viele = std::min(3, n);
        float z = mitte + zufall.f(-1, 1) * (halb - .7f);
        if (std::fabs(z - vorher) > 4) z = vorher + (z > vorher ? 4.f : -4.f);  // immer zu erreichen
        vorher = z;
        for (int k = 0; k < viele; k++) {
            stelle(0, weit + float(k % 2) * .8f, z);
            z += halb * 2 / float(viele);
            if (z > LZ_UNTEN - .5f) z -= halb * 2 - 1;
        }
    }
    if (r > 2) s.spur = mitte + (zufall.n() % 2 ? 1.f : -1.f) * (halb - LZ_SPUR * .8f);
}
void Welt::lzHeld(int i, const Eingabe& e, bool neuA, bool neuB) {
    auto& p = sp[i];
    auto& s = lanze;
    auto& r = s.r[size_t(i)];
    const V2 m = feldMitte();
    p.z = SZ::Frei;
    p.schub = p.gleit = {}, p.ladung = 0, p.laeuft = p.rennt = p.stein = p.halten = false;
    p.schutz = 0, p.leben = std::max(p.leben, 1);
    p.y = p.vy = 0;  // wer beim Start gerade sprang, schwebte sonst über dem Pony
    if (spiel.t == 0) {  // aufsteigen
        const V2 da = m + V2{s.x + lzVersatz(i), r.z}, d = da - p.pos;
        p.laeuft = laenge(d) > .15f;
        p.pos = p.laeuft ? p.pos + norm(d) * .13f : da;
        p.blick = p.laeuft ? norm(d) : V2{float(s.richtung), 0};
        return;
    }
    const bool los = s.z == 1 || s.z == 2 || s.z == 4;
    const float will = !los || r.raus ? 0 : e.weg.z * RUTSCHT;
    r.v += (will - r.v) * (r.hops >= 0 ? .04f : .14f);
    r.z = std::clamp(r.z + r.v * DT, LZ_OBEN, LZ_UNTEN);
    if (r.wackelt > 0) r.wackelt--;
    if (r.raus > 0) r.raus--;
    if (r.stoss >= 0 && ++r.stoss > LZ_SENKT + 14 && s.z != 1) r.stoss = -1;
    if (r.hops >= 0 && ++r.hops > r.dauer()) r.hops = -1, r.zwei = false, melde(EA::LzLandet, m + V2{s.x, r.z}, float(i), El::Kein, {std::exchange(r.drueber, false) ? 1.f : 0.f, 0});
    if (neuB) r.merkt = 18;  // springt sofort. Kurz vor dem Landen ist schon der nächste Sprung gemeint
    if (r.merkt > 0) r.merkt--;
    if (los && r.merkt && r.hops < 0 && !r.wackelt && !r.raus) r.hops = 0, r.merkt = 0, r.zwei = false, melde(EA::LzHuepft, m + V2{s.x, r.z}, float(i));
    else if (neuB && los && r.hops > 3 && !r.zwei && !r.raus && (r.hops < LZ_HOPS / 2 || r.hoch() > .5f))  // in der Luft noch einmal, wie zu Fuß
        r.ab = r.hoch(), r.zwei = true, r.hops = 0, r.merkt = 0, melde(EA::LzHuepft, m + V2{s.x, r.z}, float(i), El::Kein, {1, 0});
    // A senkt die Lanze. Kurz vor dem Ritter zählt es, und zwar nur einmal. Auf Leicht darf man danach noch einmal
    if (neuA && los && r.stoss < 0 && !r.raus) {
        const int bis = lzBis();
        r.stoss = 0;
        if (s.z == 1 && bis < ZAEHLT) r.gab = 1, r.neben = std::abs(bis - LZ_IDEAL);
        melde(EA::LzSenkt, m + V2{s.x, r.z}, float(i), El::Kein, {s.z != 1 || bis - LZ_IDEAL <= lzFenster(false) ? 0.f : bis < ZAEHLT ? 1.f : 2.f, 0});
    }
    if (r.stoss > LZ_SENKT && (!r.gab || (stufe == Stufe::Leicht && s.z == 1 && r.neben > lzFenster(false)))) r.stoss = -1, r.gab = 0;  // zu früh: Die Lanze geht wieder hoch
    const float hinten = r.raus ? 3.2f * sinus(3.14159f * float(r.raus) / LZ_PLUMPS) : r.wackelt ? 1.1f * float(r.wackelt) / 40 : 0;
    p.pos = m + V2{s.x + lzVersatz(i) - float(s.richtung) * hinten, r.z};
    p.blick = {float(s.richtung), 0};
    if (const float a = 3.14159f * std::min(1.f, float(s.t) / LZ_WENDE); s.z == 3) p.blick = {float(s.richtung) * kosinus(a), sinus(a)};  // wendet, zur Kamera hin
}
void Welt::lzTreffen() {  // Klonk! Jetzt wird zusammengezählt
    auto& s = lanze;
    const V2 m = feldMitte();
    const int n = spielerzahl();
    float wert = 0;
    int trafen = 0;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& r = s.r[size_t(i)];
        if (!sp[i].aktiv) continue;
        if (lzRot(r.z)) {  // vom Pony geplumpst
            r.raus = LZ_PLUMPS, r.gab = 0, r.stoss = -1;
            melde(EA::LzPlumps, sp[i].pos, float(i));
            continue;
        }
        const int woran = !r.gab ? 1 : r.wackelt ? 2 : 0;  // gar nicht gestoßen, gerade gestolpert
        const int wie = !r.gab || r.wackelt ? 0 : r.neben <= lzFenster(true) ? 2 : r.neben <= lzFenster(false) ? 1 : 0;
        r.gab = wie + 1;
        if (wie) wert += float(wie), trafen++, gutschrift(i, 4 * wie);
        melde(EA::LzTrifft, sp[i].pos, float(i), El::Kein, {float(wie), float(woran)});
    }
    s.wert = wert + (trafen ? s.schwung * .8f * float(lzReiter()) : 0);
    s.traf = trafen && s.wert >= lzSoll() ? 1 : -1;
    s.z = 2, s.t = 0;
    const V2 o = m + V2{float(s.richtung) * VORN, LZ_RITTER};
    if (s.traf > 0) {
        teamPunkte += 6;
        s.schwung = 0, s.versuch = 0;
        melde(EA::LzKracht, o, float(spiel.runde), El::Kein, {trafen == n ? 1.f : 0.f, 0});
        if (letzteRunde(LZ_RUNDEN)) {
            s.fertig = 1, s.seite = s.richtung;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv) gutschrift(i, 10);
            melde(EA::LzFertig, o);
            return;
        }
        haltepunkt = spiel.runde;
    } else {
        s.schwung *= .5f, s.versuch += mitgemacht(), s.mal++;
        melde(EA::LzFast, o, s.wert / lzSoll());
    }
}
bool Welt::lzSpiel() {
    auto& s = lanze;
    const V2 m = feldMitte();
    const float d = float(s.richtung);
    s.t++;
    if (s.fertig && ++s.fertig > LZ_FERTIG && nurPlatz >= 0) return false;
    for (int i = 0; i < MAX_SPIELER; i++)  // Ponys schubsen sich sanft auseinander
        for (int k = i + 1; k < MAX_SPIELER; k++) {
            if (!sp[i].aktiv || !sp[k].aktiv) continue;
            auto &a = s.r[size_t(i)], &b = s.r[size_t(k)];
            const float ab = b.z - a.z, eng = 1.35f - std::fabs(ab);
            if (eng <= 0) continue;
            const float w3 = (ab >= 0 ? 1.f : -1.f) * std::min(eng * .5f, .05f);
            a.z = std::clamp(a.z - w3, LZ_OBEN, LZ_UNTEN), b.z = std::clamp(b.z + w3, LZ_OBEN, LZ_UNTEN);
        }
    if (s.z == 0) {  // stehen bereit, der Ritter klappt das Visier zu
        s.x = -d * RAND, s.ritter = d * RAND;
        if (s.t < 70) return true;
        s.z = 1, s.t = 0;
        melde(EA::LzLos, m, float(spiel.runde));
        return true;
    }
    if (s.z == 3) {  // wenden
        s.tempo = 0;
        if (s.t < LZ_WENDE) return true;
        s.richtung = -s.richtung;
        if (s.fertig) {  // Ehrenrunde zurück zur anderen Seite, mit lauter Ringen
            s.z = 4, s.t = 0, s.dinge.clear();
            const float mitte = (LZ_OBEN + LZ_UNTEN) / 2;
            for (int k = 0; k < 24; k++) s.dinge.push_back({0, {float(s.richtung) * (-RAND + 8 + float(k) * 2.8f), mitte + 2.6f * sinus(float(k) * .55f)}});
            melde(EA::LzLos, m, 5);
            return true;
        }
        if (s.traf > 0) spiel.runde = haltepunkt + 1, melde(EA::SpielRunde, m, float(spiel.runde));
        lzAnritt();
        return true;
    }
    const float ende = (d * RAND - s.x) * d;  // so weit noch bis zur Wende
    const float soll = std::min(s.z == 4 ? 15.f : TEMPO[int(stufe)] * (1 + .04f * float(spiel.runde)) * eilig(), 1.5f + std::max(0.f, ende) * 1.3f) * (s.z == 1 && (d * VORN - s.x) * d < NAH ? RUHIG : 1.f);
    s.tempo += std::clamp(soll - s.tempo, -.25f, .13f);
    const float vorher = s.x;
    s.x += d * s.tempo * DT;
    if (s.z == 1) {
        const float weg = (d * VORN - s.x) * d;
        s.ritter = d * std::min(RAND, VORN + weg);
        if (spiel.runde > 2 && weg < ROT_AB && !s.spurDa) s.spurDa = true, melde(EA::LzSpur, m + V2{d * VORN, s.spur});
        if (spiel.runde == LZ_RUNDEN && stufe >= Stufe::Schwer && s.spurDa && !s.wechselt && weg < 14) {
            s.wechselt = 1, s.spur = LZ_OBEN + LZ_UNTEN - s.spur;
            melde(EA::LzSpur, m + V2{d * VORN, s.spur}, 1);
        }
        if (weg <= 0) lzTreffen();
    } else if (s.z == 4) {
        if (ende < .4f) return false;
    } else {
        s.ritter = std::clamp(s.ritter - d * TEMPO[int(stufe)] * DT * (s.fertig ? 0.f : 1.f), -RAND, RAND);
        s.spurDa = s.spurDa && s.t < 20;
        if (ende < .4f && s.fertig && s.richtung > 0) return false;  // schon am Ausgang
        if (ende < .4f) s.z = 3, s.t = 0, melde(EA::LzWende, m + V2{s.x, 0});
    }
    // Ringe und Hürden
    int ringe = 0;
    for (auto& q : s.dinge) ringe += q.art == 0;
    for (auto& q : s.dinge) {
        if (q.weg) {
            q.t++;
            continue;
        }
        const bool vorbei = (q.pos.x - vorher) * d > 0 && (q.pos.x - s.x) * d <= 0;
        if (!vorbei) continue;
        for (int i = 0; i < MAX_SPIELER && !q.weg; i++) {
            auto& r = s.r[size_t(i)];
            if (!sp[i].aktiv || r.raus) continue;
            const float ab = std::fabs(r.z - q.pos.z);
            if (q.art == 0 && ab < .95f) {
                q.weg = true, q.wer = i;
                s.schwung = std::min(1.f, s.schwung + 1.35f / float(std::max(3, ringe)));
                gutschrift(i, 1);
                melde(EA::LzRing, m + q.pos, float(i), El::Kein, {s.schwung, 0});
            } else if (q.art == 1 && ab < LZ_HUERDE + .15f && (r.zwei ? r.hoch() > .37f : r.hops > 3 && r.hops < LZ_HOPS - 2)) {
                r.drueber = true;
            } else if (q.art == 1 && ab < LZ_HUERDE + .15f) {
                q.weg = true, r.wackelt = 40;
                s.schwung = std::max(0.f, s.schwung - .08f);
                melde(EA::LzRumpelt, m + V2{q.pos.x, r.z}, float(i), El::Kein, {r.hops >= 0 ? 1.f : 0.f, 0});
            }
        }
    }
    return true;
}
// Zum nächsten Ring, den kein Freund näher hat. Vor der roten Bahn weg, über Hürden hüpfen und im richtigen Augenblick A
Eingabe Welt::lzComputer(int i, float koennen) const {
    Eingabe e;
    const auto& s = lanze;
    const auto& r = s.r[size_t(i)];
    if (!lzLaeuft() || spiel.t == 0 || s.z == 0 || s.z == 3) return e;
    const float d = float(s.richtung);
    float ziel = r.z, best = 1e9f;
    for (auto& q : s.dinge) {
        const float dx = (q.pos.x - s.x) * d;
        if (q.weg || dx < .2f || dx > 13) continue;
        if (q.art == 1) {
            if (std::fabs(q.pos.z - r.z) < LZ_HUERDE + .3f && dx < s.tempo * (.22f + .12f * koennen) && (int(q.pos.x * 7) + i * 31 + 700) % 100 < 45 + int(60 * koennen)) e.hoch = !sp[i].vorher.hoch;
            continue;
        }
        const float ab = std::fabs(q.pos.z - r.z);
        bool naeher = false;
        for (int k = 0; k < MAX_SPIELER; k++)
            naeher |= k != i && sp[k].aktiv && !s.r[size_t(k)].raus && (std::fabs(s.r[size_t(k)].z - q.pos.z) < ab - .01f || (std::fabs(s.r[size_t(k)].z - q.pos.z) < ab + .01f && k < i));
        if (const float w3 = ab + dx * .5f + (naeher ? 9.f : 0.f); w3 < best) best = w3, ziel = q.pos.z;
    }
    if (s.spurDa && std::fabs(r.z - s.spur) < LZ_SPUR + .5f) {
        const float mitte = (LZ_OBEN + LZ_UNTEN) / 2;
        ziel = s.spur > mitte ? LZ_OBEN + .6f + .3f * float(i) : LZ_UNTEN - .6f - .3f * float(i);
    } else if (s.spurDa)
        ziel = r.z;
    if (const float ab = ziel - r.z; std::fabs(ab) > .15f) e.weg = {0, std::clamp(ab * 1.2f, -1.f, 1.f)};
    const uint32_t h = uint32_t(spiel.runde * 7 + s.mal * 13 + i * 5 + int(s.saat)) * 2654435761u;
    const int daneben = int((float((h >> 8) % 1000) / 500 - 1) * (1.05f - koennen) * 46);
    if (const int bis = lzBis(); r.stoss < 0 && bis < 55 && bis <= std::max(1, LZ_IDEAL + daneben)) e.angriff = !sp[i].vorher.angriff;
    return e;
}
}  // namespace sim
