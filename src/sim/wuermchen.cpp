// „Glühwürmchen fangen": Die Laternen sind leer. Wer Glühwürmchen einfängt, zieht sie wie einen leuchtenden Schweif
// hinter sich her und bringt sie zu einer Laterne. Nachtfalter fliegen aufs Licht: Sie klauen vom längsten Schweif,
// bis ihnen jemand einen Klaps gibt. Sind alle Laternen voll, pustet der Staubwind sie aus, und es geht in die zweite,
// größere Runde. Weh tut hier nichts. Läuft die Zeit ab, wird es noch einmal etwas leichter
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int FERTIG = 170, FANGRUHE = 40, ZIELT = 34;
constexpr float SCHEU[STUFEN] = {2.4f, 3.7f, 4.3f, 4.9f}, FALTER[STUFEN] = {2.2f, 3.2f, 4.f, 5.f};
constexpr int SOLL[STUFEN] = {4, 6, 7, 8}, ZEIT[STUFEN] = {0, 30, 20, 17}, KOMMT[STUFEN] = {600, 330, 230, 150}, WIND = 110,
              VIELE[STUFEN] = {1, 2, 3, 4};
int Welt::wuSoll() const { return SOLL[int(stufe)] - (spiel.runde < 2 ? 2 : 0) + spielerzahl() / 2; }
int Welt::wuZeit() const { return frist() ? 0 : ZEIT[int(stufe)] * TAKT * (4 + wuerm.versuch + (helfer ? 1 : 0)) / 4; }
int Welt::wuSchweif(int wer) const {
    int n = 0;
    for (auto& q : wuerm.w) n += q.da && q.wer == wer;
    return n;
}
void Welt::wuNeu(bool rand) {
    for (auto& q : wuerm.w) {
        if (q.da) continue;
        const V2 m = feldMitte(), h = feldHalb();
        q = Wurm{};
        q.da = true, q.ph = zufall.f(0, 6.28f);
        for (int k = 0; k < 8; k++) {
            q.pos = m + V2{zufall.f(-1, 1) * (h.x - 1.5f), zufall.f(-1, 1) * (h.z - 1.5f)};
            if (rand) (zufall.n() & 1 ? q.pos.x : q.pos.z) = zufall.n() & 1 ? 1e4f : -1e4f, imFeld(q.pos, .8f);
            bool frei = true;
            for (auto& p : sp) frei &= !p.aktiv || laenge(p.pos - q.pos) > 4;
            if (frei) break;
        }
        return;
    }
}
void Welt::wuStarten() {
    auto& l = wuerm = Wuermchen{};
    for (size_t k = 0; k < dinge.size() && l.n < 4; k++)
        if (auto& d = dinge[k]; d.art == DA::Laterne && d.platz == kampf && gilt(d))
            d.fertig = false, d.auf = 0, l.lampe[size_t(l.n++)] = int(k);
    for (int k = 0; k < 5 + spielerzahl(); k++) wuNeu(false);
    l.kommt = 5 * TAKT;
    spiel.runde = 1, spiel.t = 0;
}
void Welt::wuFang(int i, Wurm& q) {
    if (q.wer >= 0 || q.ruhe > 0 || wuSchweif(i) >= WU_SCHWEIF) return;
    q.wer = i, q.nr = wuSchweif(i) - 1, q.t = 0;
    melde(EA::WuFang, q.pos, float(i), El::Kein, {float(q.nr + 1), 0});
}
void Welt::wuFrei(int wer) {  // alle Würmchen von jemandem fliegen wieder frei herum
    for (auto& q : wuerm.w)
        if (q.da && q.wer == wer) q.wer = -1, q.ruhe = FANGRUHE;
}
void Welt::wuKlaps(int k, int wer) {
    auto& f = wuerm.f[size_t(k)];
    if (f.z != 1 && f.z != 2) return;
    f.z = 3, f.t = 0;
    wuFrei(20 + k);
    if (wer >= 0) gutschrift(wer, 4);
    melde(EA::WuKlaps, f.pos, float(wer));
}
void Welt::wuHelden() {
    auto& l = wuerm;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[i];
        if (!p.aktiv || p.z == SZ::Blase) continue;
        const bool haut = (p.z == SZ::Angriff || p.z == SZ::Spezial || p.z == SZ::Stoss) && p.t < 16;
        auto trifft = [&](V2 o, float arm) {
            const V2 d = o - p.pos;
            const float w_ = laenge(d);
            return w_ < .85f || (haut && w_ < arm && (p.z == SZ::Spezial || punkt(norm(d), p.blick) > .3f));
        };
        const bool satt = wuSchweif(i) >= WU_SCHWEIF;
        for (auto& q : l.w)
            if (q.da && q.wer < 0 && trifft(q.pos, 2.1f)) {
                if (satt && p.z == SZ::Angriff && p.t == 4) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_SCHWEIF), 0});
                wuFang(i, q);
            }
        for (int k = 0; k < WU_FALTER; k++)
            if (haut && trifft(l.f[size_t(k)].pos, 2.4f)) wuKlaps(k, i);
        // In der Nähe einer Laterne fliegt eins nach dem anderen hinüber
        if (takt % 7) continue;
        for (int k = 0; k < l.n; k++) {
            const V2 o = dinge[size_t(l.lampe[size_t(k)])].pos;
            if (laenge(o - p.pos) > 2.3f || l.voll[size_t(k)] + wuSchweif(10 + k) >= wuSoll()) continue;
            Wurm* letzter = nullptr;
            for (auto& q : l.w)
                if (q.da && q.wer == i && (!letzter || q.nr > letzter->nr)) letzter = &q;
            if (letzter) letzter->wer = 10 + k, letzter->t = 0, gutschrift(i, 3);
        }
    }
    for (auto& s : gs) {  // Pfeile und Zauber fangen auch, und Falter mögen sie gar nicht
        if (!s.lebt || s.art == GA::Feind || s.besitzer < 0) continue;
        for (auto& q : l.w)
            if (q.da && q.wer < 0 && laenge(q.pos - s.pos) < .8f) wuFang(s.besitzer, q);
        for (int k = 0; k < WU_FALTER; k++)
            if (laenge(l.f[size_t(k)].pos - s.pos) < .9f) wuKlaps(k, s.besitzer);
    }
    for (size_t n = 0, viele = ereignisse.size(); n < viele; n++)
        if (const Ereignis e = ereignisse[n]; e.art == EA::Sprungschlag)
            for (int k = 0; k < WU_FALTER; k++)
                if (laenge(l.f[size_t(k)].pos - e.pos) < e.wert + .5f) wuKlaps(k, -1);
}
void Welt::wuSchwarm() {
    auto& l = wuerm;
    int frei = 0;
    for (auto& q : l.w) {
        if (!q.da) continue;
        q.t++;
        if (q.ruhe > 0) q.ruhe--;
        if (q.wer < 0) {  // schwirrt herum und weicht aus, vor allem, wenn jemand rennt
            frei++;
            V2 r = V2{sinus(q.ph + takt * .021f), kosinus(q.ph * 1.7f + takt * .017f)} * .9f;
            for (auto& p : sp) {
                if (!p.aktiv || p.z == SZ::Blase) continue;
                const V2 d = q.pos - p.pos;
                const float w_ = laenge(d), scheu = p.rennt || p.z == SZ::Rolle ? 3.4f : 2.3f;
                if (w_ < scheu && w_ > .01f) r = r + d * ((1.4f - w_ / scheu) * SCHEU[int(stufe)] / w_);
            }
            const V2 raus = q.pos - feldMitte(), h = feldHalb();  // am Rand biegt es zur Mitte ab
            if (std::fabs(raus.x) > h.x - 2) r.x -= raus.x > 0 ? 1.6f : -1.6f;
            if (std::fabs(raus.z) > h.z - 2) r.z -= raus.z > 0 ? 1.6f : -1.6f;
            const float w_ = laenge(r), top = SCHEU[int(stufe)] + .5f;
            q.v = q.v * .88f + (w_ > top ? r * (top / w_) : r) * .12f;
            q.pos = q.pos + q.v * DT;
            imFeld(q.pos, .7f);
            continue;
        }
        if (q.wer >= 10 && q.wer < 20) {  // in die Laterne hinein
            const int k = q.wer - 10;
            const V2 d = dinge[size_t(l.lampe[size_t(k)])].pos - q.pos;
            q.pos = q.pos + d * .16f;
            if (q.t < 16) continue;
            q.da = false;
            const int voll = ++l.voll[size_t(k)];
            melde(EA::WuLampe, dinge[size_t(l.lampe[size_t(k)])].pos, float(voll), El::Kein, {float(wuSoll()), float(k)});
            if (voll < wuSoll()) continue;
            for (auto& o : l.w)
                if (o.da && o.wer == q.wer) o.wer = -1;
            zuende(l.lampe[size_t(k)]);
            teamPunkte += anteil(Art::Knochling) * 3;
            continue;
        }
        // Im Schweif: jeder folgt dem vor ihm
        const V2 kopf = q.wer < 10 ? sp[q.wer].pos : l.f[size_t(q.wer - 20)].pos;
        V2 vor = kopf;
        for (auto& o : l.w)
            if (o.da && o.wer == q.wer && o.nr == q.nr - 1) vor = o.pos;
        const V2 d = vor - q.pos;
        const float w_ = laenge(d), will = q.nr == 0 ? .85f : .5f;
        if (w_ > will) q.pos = q.pos + d * ((w_ - will) * .3f / w_);
    }
    for (int wer = 0; wer < 20 + WU_FALTER; wer = wer == MAX_SPIELER - 1 ? 20 : wer + 1) {  // Lücken schließen
        if (wer < 10 && sp[wer].z == SZ::Blase) wuFrei(wer);
        int nr = 0;
        for (int alt = 0; alt < WU_MAX; alt++)
            for (auto& q : l.w)
                if (q.da && q.wer == wer && q.nr == alt) {
                    q.nr = nr++;
                    break;
                }
    }
    if (frei < 5 + spielerzahl() && takt % 26 == 0) wuNeu(true);
}
void Welt::wuFalter() {
    auto& l = wuerm;
    const int st = int(stufe);
    const float tempo = FALTER[st] * std::max(.6f, 1 - .1f * l.versuch);
    int da = 0;
    for (auto& f : l.f) da += f.z > 0;
    if (--l.kommt <= 0 && da < std::min(WU_FALTER, VIELE[st] + (spielerzahl() - 1) / 2)) {
        for (auto& f : l.f) {
            if (f.z) continue;
            f = Falter{};
            f.z = 1;
            const V2 m = feldMitte(), h = feldHalb();
            f.pos = m + V2{zufall.f(-1, 1) * h.x, zufall.n() & 1 ? h.z : -h.z};
            melde(EA::WuFalter, f.pos);
            break;
        }
        l.kommt = int(KOMMT[st] * zufall.f(.8f, 1.2f)) * 4 / (3 + spielerzahl());
    }
    for (int k = 0; k < WU_FALTER; k++) {
        auto& f = l.f[size_t(k)];
        if (!f.z) continue;
        f.t++;
        if (f.z == 3) {
            if (f.t > 40) f.z = 0;
            continue;
        }
        if (f.z == 2) {  // mit der Beute davon
            f.blick = f.weg, f.pos = f.pos + f.weg * (tempo * .8f * DT);
            if (const V2 d = f.pos - feldMitte(); std::fabs(d.x) > feldHalb().x + .5f || std::fabs(d.z) > feldHalb().z + .5f) {
                for (auto& q : l.w)
                    if (q.da && q.wer == 20 + k) q.da = false;
                f.z = 0;
            }
            continue;
        }
        int ziel = -1, lang = -1;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv && sp[i].z != SZ::Blase)
                if (const int n = wuSchweif(i) * 10 - int(laenge(sp[i].pos - f.pos)); ziel < 0 || n > lang) ziel = i, lang = n;
        if (ziel < 0) continue;
        const int n = wuSchweif(ziel);
        const V2 d = sp[ziel].pos - f.pos;
        const float w_ = std::max(.01f, laenge(d));
        f.blick = d * (1 / w_);
        if (n == 0 || w_ > 3.2f) {  // ohne Schweif in der Nähe kreist er nur
            f.zielt = 0;
            const V2 quer{f.blick.z, -f.blick.x};
            f.pos = f.pos + (w_ > 3 ? f.blick : quer) * (tempo * (n ? 1.f : .6f) * DT);
            continue;
        }
        if (++f.zielt < ZIELT) continue;  // steht in der Luft und zittert: jetzt draufhauen
        f.pos = f.pos + f.blick * (tempo * 2.1f * DT);
        if (w_ > .9f) continue;
        for (int m = 0; m < (stufe >= Stufe::Schwer ? 2 : 1); m++) {
            Wurm* letzter = nullptr;
            for (auto& q : l.w)
                if (q.da && q.wer == ziel && (!letzter || q.nr > letzter->nr)) letzter = &q;
            if (letzter) letzter->wer = 20 + k, letzter->nr = m;
        }
        f.z = 2, f.t = 0, f.zielt = 0, f.weg = {f.pos.x > feldMitte().x ? .55f : -.55f, f.pos.z > feldMitte().z ? .84f : -.84f};
        melde(EA::WuKlau, sp[ziel].pos, float(ziel));
    }
}
bool Welt::wuSpiel() {
    auto& l = wuerm;
    if (l.fertig) {
        wuSchwarm();
        for (auto& f : l.f)  // die letzten Falter trudeln davon
            if (f.z && ++f.t > 40) f.z = 0;
        return ++l.fertig < FERTIG;
    }
    l.uhr++;
    wuHelden();
    wuSchwarm();
    wuFalter();
    if (l.wind > 0 && --l.wind == 0) {  // alle noch einmal, und jetzt mehr
        for (int k = 0; k < l.n; k++) {
            auto& d = dinge[size_t(l.lampe[size_t(k)])];
            d.fertig = false, d.auf = 0, d.t = 0, l.voll[size_t(k)] = 0;
        }
        spiel.runde = 2, l.uhr = 0, l.kommt = 2 * TAKT;
        melde(EA::Wind, feldMitte()), melde(EA::WuWind, feldMitte());
    }
    if (l.wind > 0) return true;
    if (!dunkel() && (spiel.runde < 2 || frist())) {
        l.wind = WIND;
        return true;
    }
    if (!dunkel()) {
        l.fertig = 1;
        for (int k = 0; k < WU_FALTER; k++) wuKlaps(k, -1);
        melde(EA::WuFertig, feldMitte());
        return true;
    }
    if (const int z = wuZeit(); z > 0) {
        if (l.uhr == z - 10 * TAKT) melde(EA::WuKnapp, feldMitte());
        if (l.uhr >= z) {  // volle Laternen bleiben an, aus den anderen fliegt die Hälfte wieder davon
            l.uhr = 0, l.versuch += mitgemacht();
            for (int k = 0; k < l.n; k++)
                if (l.voll[size_t(k)] < wuSoll()) l.voll[size_t(k)] /= 2;
            melde(EA::WuNochmal, feldMitte(), float(l.versuch));
        }
    }
    return true;
}
// Fängt, was am nächsten ist, bringt einen ordentlichen Schweif heim und verjagt Falter
bool Welt::wuComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& l = wuerm;
    if (spiel.art != SA::Wuermchen || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (l.fertig) return true;
    auto geh = [&](V2 z, float genau) {
        const V2 d = z - p.pos;
        if (laenge(d) > genau) e.weg = norm(d) * std::min(1.f, laenge(d) + .3f);
    };
    const bool wach = (uint32_t(takt / 30) * 2654435761u ^ uint32_t(i + 1) * 40503u) % 100 < uint32_t(35 + 65 * koennen);
    const int habe = wuSchweif(i);
    for (auto& f : l.f)
        if (wach && (f.z == 2 || (f.zielt > 0 && habe)) && f.z < 3 && laenge(f.pos - p.pos) < 3 + 1.5f * koennen) {
            geh(f.pos, 1.2f);
            if (laenge(f.pos - p.pos) < 2.2f) e.weg = norm(f.pos - p.pos) * .5f, e.angriff = !p.vorher.angriff;
            return true;
        }
    int lampe = -1, fehlt = 0;
    float nah = 1e9f;
    for (int k = 0; k < l.n; k++) {
        const int rest = wuSoll() - l.voll[size_t(k)] - wuSchweif(10 + k);
        if (rest <= 0) continue;
        fehlt += rest;
        if (const float w_ = laenge(dinge[size_t(l.lampe[size_t(k)])].pos - p.pos) + ((k + i) % 3) * 2.f; w_ < nah) nah = w_, lampe = k;
    }
    float beute = 1e9f;  // liegt noch eins am Weg?
    for (auto& q : l.w)
        if (q.da && q.wer < 0 && q.ruhe <= 0) beute = std::min(beute, laenge(q.pos - p.pos));
    const int genug = beute < 5 * koennen ? 4 : 2;
    if (lampe >= 0 && habe && (habe >= std::min(fehlt, genug) || nah < 4)) {
        geh(dinge[size_t(l.lampe[size_t(lampe)])].pos, 1.7f);
        return true;
    }
    const Wurm* ziel = nullptr;
    float best = 1e9f;
    for (auto& q : l.w) {
        if (!q.da || q.wer >= 0 || q.ruhe > 20) continue;
        float w_ = laenge(q.pos - p.pos);
        for (int k = 0; k < MAX_SPIELER; k++)  // dort ist schon ein anderer dran
            if (k != i && sp[k].aktiv && laenge(q.pos - sp[k].pos) < w_) w_ += 3;
        if (w_ < best) best = w_, ziel = &q;
    }
    if (ziel) {
        geh(ziel->pos + ziel->v * .3f, .1f);
        if (laenge(ziel->pos - p.pos) < 1.9f && wach) e.angriff = !p.vorher.angriff;
    }
    return true;
}
}  // namespace sim
