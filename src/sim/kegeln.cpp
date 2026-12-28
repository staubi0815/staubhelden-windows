// 7-4 Mumienkegeln: Hinter der Linie stehen die Helden und rollen Steinkugeln, vorn stehen die Mumien wie Kegel. Wer getroffen wird, dreht sich aus seinen Binden
// und reißt andere mit. Drei Runden: erst stehen sie still, dann schieben sich die Reihen hin und her, zuletzt kommen sie näher und wollen kuscheln.
// Die Dicken brauchen zwei Kugeln kurz hintereinander
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float KUGEL[STUFEN] = {.68f, .58f, .54f, .5f}, SCHIEBT[STUFEN] = {.9f, 1.4f, 1.8f, 2.3f}, KOMMT[STUFEN] = {.42f, .62f, .78f, .95f};
constexpr int NEUE = 55, LAEDT = 50, WACKELT[STUFEN] = {150, 110, 90, 72}, DRUECKT = 110, WELLEN[3] = {2, 2, 2}, FERTIG = 200;

float Welt::keKugelR() const { return KUGEL[int(stufe)]; }
bool Welt::keLaeuft() const { return spiel.art == SA::Kegeln && kampf >= 0; }
int Welt::keSteht() const { return int(std::count_if(bahn.m.begin(), bahn.m.end(), [](auto& q) { return q.z == KM_STEHT || q.z == KM_DRUECKT; })); }
void Welt::keStarten() {
    bahn = Kegeln{};
    spiel.runde = std::min(haltepunkt, 2) + 1;
    keWelle();
}
void Welt::keWelle() {
    auto& s = bahn;
    const V2 o = feldMitte();
    const int n = spielerzahl(), r = spiel.runde;
    s.m.clear(), s.t = 0, s.um = 0, s.warf.fill(0);
    auto dazu = [&](float x, float z, int reihe, bool dick) {
        KeMumie q;
        q.heim = q.pos = o + V2{x, z}, q.reihe = reihe, q.dick = dick, q.t = int(s.m.size()) * 7;
        s.m.push_back(q);
    };
    if (r == 1) {  // ein Dreieck wie beim echten Kegeln
        const int reihen = n > 2 ? 4 : 3;
        for (int k = 0; k < reihen; k++)
            for (int i = 0; i <= k; i++) dazu(3.f + 2.f * float(k), (float(i) - float(k) / 2) * 2.3f, k, s.welle && k == 2 && i == 1);
        if (n > 1) dazu(5, -5.2f, 1, false), dazu(5, 5.2f, 1, false);
    } else if (r == 2) {  // Reihen, die gegeneinander rutschen
        const int je = 3 + (n > 2);
        for (int k = 0; k < 2 + s.welle; k++)
            for (int i = 0; i < je; i++) dazu(1.5f + 3.6f * float(k), (float(i) - float(je - 1) / 2) * 2.5f, k, s.welle && k == 1 && i == 1);
    } else {
        const int je = 2 + n / 2;
        for (int k = 0; k < 3; k++)
            for (int i = 0; i < je; i++) dazu(6.f + 2.8f * float(k), (float(i) - float(je - 1) / 2) * 11.f / float(je) + (k % 2 ? .9f : -.9f), k, k == 1 && (i == 0 || (s.welle && i == je - 1)));
    }
    melde(EA::KeWelle, o, float(r), El::Kein, {float(s.welle), float(s.m.size())});
}
void Welt::keTrifft(int m, V2 v, int wer) {
    auto& s = bahn;
    auto& q = s.m[size_t(m)];
    if (q.dick && !q.wackelt) {
        const auto kegelt = std::count_if(s.warf.begin(), s.warf.end(), [&](int x) { return x && s.t - x < 10 * TAKT; });
        q.wackelt = q.voll = int(float(WACKELT[int(stufe)]) * (kegelt > 1 ? 1.f : 2.4f));  // kegelt nur einer, muss erst seine nächste Kugel her
        return melde(EA::KeWackelt, q.pos, float(wer), El::Kein, {float(m), 0});
    }
    if (q.wen >= 0 && q.z == KM_DRUECKT) sp[size_t(q.wen)].fest = 0;
    q.z = KM_DREHT, q.t = 0, q.wer = wer, q.wen = -1;
    q.v = norm(v + V2{0, (zufall.f(0, 1) - .5f) * laenge(v) * .7f}) * std::clamp(laenge(v) * .8f, 5.f, 12.f);
    s.um++;
    gutschrift(wer, q.dick ? 4 : 2);
    melde(EA::KeTrifft, q.pos, float(wer), El::Kein, {q.dick ? 1.f : 0.f, float(m)});
}
bool Welt::keHeld(int i, const Eingabe& e, bool neu, bool los) {
    auto& s = bahn;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    if (p.fest > 0 || s.fertig || s.pause || wellenPause > 0 || p.z != SZ::Frei) return s.laed[n] = 0, false;
    if (neu && s.ruht[n]) s.vor[n] = s.ruht[n] <= 18;  // knapp zu früh getippt: Er rollt, sobald die neue Kugel da ist
    if (!s.laed[n] && !s.ruht[n] && (neu || e.angriff || s.vor[n])) s.laed[n] = 1, s.vor[n] = 0;  // wer A schon hält, holt gleich aus
    if (!s.laed[n]) return false;
    // Beim Ausholen steht er fest, der Stick zielt
    p.laeuft = p.rennt = false, p.schub = p.gleit = {}, p.ladung = 0;
    p.blick = norm(p.blick + V2{1, std::clamp(e.weg.z, -1.f, 1.f) * .42f} * .22f);
    if (e.angriff && !los && s.laed[n] < 3 * TAKT) return s.laed[n]++, true;
    auto k = std::find_if(s.k.begin(), s.k.end(), [](auto& q) { return !q.lebt; });
    const float voll = std::min(1.f, float(s.laed[n]) / LAEDT);
    s.laed[n] = 0;
    if (k == s.k.end()) return true;
    V2 d = p.blick;
    if (d.x < .8f) d = norm(V2{.8f, std::clamp(d.z, -.45f, .45f)});
    const bool matt = voll < .2f && stufe >= Stufe::Mittel;  // nur angetippt: Sie kullert aus, bevor sie hinten ist
    *k = KeKugel{true, p.pos + d * .8f, d * (matt ? 5.f : 9.5f + 6.5f * voll), i, matt ? 140 : 0, 0, 0};
    if (matt) melde(EA::WinkNein, p.pos, float(i), El::Kein, {float(WK_HALTEN), 0});
    s.ruht[n] = NEUE + int(float(LAEDT) * (1 - voll)), s.warf[n] = s.t, s.wurf++;  // Drauflosdrücken bringt nicht mehr Kugeln als Ausholen
    melde(EA::KeRollt, k->pos, float(i), El::Kein, {voll, 0});
    return true;
}
bool Welt::keSpiel() {
    auto& s = bahn;
    const V2 o = feldMitte();
    const int st = int(stufe), r = spiel.runde;
    s.t++;
    for (int& x : s.ruht) x = std::max(0, x - 1);
    for (int i = 0; i < MAX_SPIELER; i++)
        if (auto& p = sp[size_t(i)]; p.aktiv && p.pos.x > o.x + KE_LINIE - .3f) p.pos.x = std::max(o.x + KE_LINIE - .3f, p.pos.x - .2f);  // die Bahn gehört den Kugeln
    // Mumien
    for (int m = 0; m < int(s.m.size()); m++) {
        auto& q = s.m[size_t(m)];
        if (q.z == KM_WEG) continue;
        q.t++, q.wackelt = std::max(0, q.wackelt - 1);
        if (q.z == KM_DREHT) {
            q.pos = q.pos + q.v * DT, q.v = q.v * .972f, q.dreh += .55f;
            if (std::fabs(q.pos.z - o.z) > KE_QUER / 2 - .5f) q.v.z = -q.v.z, q.pos.z = std::clamp(q.pos.z, o.z - KE_QUER / 2 + .5f, o.z + KE_QUER / 2 - .5f);
            for (int k = 0; k < int(s.m.size()); k++)
                if (auto& a = s.m[size_t(k)]; k != m && a.z == KM_STEHT && laenge(a.pos - q.pos) < (a.dick ? KE_DICKE : KE_MUMIE) + KE_MUMIE + .1f && laenge(q.v) > 1.6f) {
                    const V2 stoss = norm(a.pos - q.pos) * laenge(q.v);
                    if (a.dick && a.wackelt > a.voll - 20) continue;  // derselbe Stoß zählt nicht zweimal
                    keTrifft(k, stoss, q.wer), q.v = q.v * .75f;
                }
            if (q.t > 70) q.z = KM_WEG;
            continue;
        }
        if (q.z == KM_DRUECKT) {
            if (q.t < DRUECKT) continue;
            q.z = KM_STEHT, q.pos.x = o.x + 9, q.wen = -1;  // tapst zufrieden wieder nach hinten
            if (stufe >= Stufe::Mittel && !s.pause)  // und weckt dabei eine, die schon lag
                for (auto& a : s.m)
                    if (a.z == KM_WEG) {
                        a.z = KM_STEHT, a.t = a.wackelt = 0, a.pos = a.heim, a.v = {}, a.dreh = 0, a.wer = -1;
                        melde(EA::KeAuf, a.pos);
                        break;
                    }
            continue;
        }
        if (s.pause) continue;
        if (r == 2) {
            const float a = SCHIEBT[st] * float(s.t) / 60 * .8f + float(q.reihe) * 1.7f;
            q.pos.z = q.heim.z + 1.9f * sinus(a) * (q.reihe % 2 ? -1.f : 1.f);
        } else if (r == 3 && !q.wackelt && s.t > 80) {
            q.pos.x -= KOMMT[st] * (q.dick ? .7f : 1.f) * DT;
            q.pos.z = q.heim.z + .5f * sinus(float(q.t) * .03f);
            if (q.pos.x > o.x + KE_LINIE + .9f) continue;
            int wen = -1;
            float nah = 1e9f;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (const auto& p = sp[size_t(i)]; p.aktiv && p.z != SZ::Blase && p.fest <= 0 && laenge(p.pos - q.pos) < nah) nah = laenge(p.pos - q.pos), wen = i;
            q.z = KM_DRUECKT, q.t = 0, q.wen = wen;
            if (wen < 0) continue;
            auto& p = sp[size_t(wen)];  // eine lange, feste Umarmung. Weh tut sie nicht
            p.fest = DRUECKT, s.laed[size_t(wen)] = 0, q.pos = p.pos + V2{.7f, 0};
            melde(EA::KeDrueckt, p.pos, float(wen));
        }
    }
    // Kugeln
    for (auto& k : s.k) {
        if (!k.lebt) continue;
        k.t++, k.pos = k.pos + k.v * DT, k.rollt += laenge(k.v) * DT / KUGEL[st];
        if (const float rand = KE_QUER / 2 - KUGEL[st]; std::fabs(k.pos.z - o.z) > rand) k.v.z = -k.v.z, k.pos.z = std::clamp(k.pos.z, o.z - rand, o.z + rand);  // Bande
        for (int m = 0; m < int(s.m.size()) && k.lebt; m++) {
            auto& q = s.m[size_t(m)];
            if (q.z != KM_STEHT || laenge(q.pos - k.pos) > KUGEL[st] + (q.dick ? KE_DICKE : KE_MUMIE)) continue;
            const bool prallt = q.dick;
            keTrifft(m, norm(norm(k.v) * 1.2f + norm(q.pos - k.pos)) * laenge(k.v), k.wer);
            k.zahl++, k.v = k.v * .8f;
            if (prallt || k.zahl > 3 || laenge(k.v) < 4) k.lebt = false;
        }
        if (k.pos.x > o.x + KE_ENDE || k.t > 200) k.lebt = false;
    }
    if (s.fertig) return ++s.fertig < FERTIG;
    if (keSteht()) return true;
    if (!s.pause) {
        s.pause = 1, teamPunkte++;
        return melde(EA::KeAlle, o + V2{4, 0}, float(r)), true;
    }
    if (++s.pause < 100) return true;
    s.pause = 0;
    if (++s.welle < WELLEN[r - 1]) return keWelle(), true;
    s.welle = 0;
    if (letzteRunde(3)) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv) gutschrift(i, 6);
        teamPunkte += 2 * anteil(Art::Knochling);
        s.fertig = 1;
        return melde(EA::KeFertig, o), true;
    }
    haltepunkt = spiel.runde++;
    keWelle();
    return melde(EA::KeRunde, o, float(spiel.runde)), true;
}
bool Welt::keComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = bahn;
    const auto& p = sp[size_t(i)];
    if (!keLaeuft() || p.z == SZ::Blase) return false;
    e = Eingabe{};
    if (s.fertig || wellenPause > 0) return true;
    if (p.fest > 0) return e.angriff = takt % 12 < 3, true;  // zappeln
    const V2 o = feldMitte();
    if (s.laed[size_t(i)]) return e.angriff = s.laed[size_t(i)] < int(12 + 38 * koennen), true;
    // Jeder hat sein Stück Bahn. Wackelt eine Dicke, helfen alle, die nah dran sind
    int ziel = -1;
    float gut = 1e9f;
    const float mein = o.z + (float(i) - 1.5f) * 3.f;
    for (int m = 0; m < int(s.m.size()); m++) {
        const auto& q = s.m[size_t(m)];
        if (q.z != KM_STEHT) continue;
        const float w = std::fabs(q.pos.z - mein) + (q.pos.x - o.x) * .35f - (q.wackelt ? 6.f : 0.f);
        if (w < gut) gut = w, ziel = m;
    }
    const auto* q = ziel >= 0 ? &s.m[size_t(ziel)] : nullptr;
    const float weit = q ? q->pos.x - p.pos.x : 10, flug = weit / (9.5f + 6 * koennen) * 60 + 12 + 38 * koennen;
    float z = q ? q->pos.z : mein;
    if (q && spiel.runde == 2) z += (q->heim.z + 1.9f * sinus(SCHIEBT[int(stufe)] * (float(s.t) + flug) / 60 * .8f + float(q->reihe) * 1.7f) * (q->reihe % 2 ? -1.f : 1.f) - q->pos.z) * koennen;
    const uint32_t h = (uint32_t(s.wurf * 31 + i * 977 + spiel.runde * 71) * 2654435761u) >> 16;
    z += (float(h % 200) / 100 - 1) * (1.3f - koennen) * 1.1f;  // zielt mal besser, mal schlechter
    z = std::clamp(z, o.z - KE_QUER / 2 + .7f, o.z + KE_QUER / 2 - .7f);
    const V2 d = V2{o.x + KE_LINIE - 1.6f - .8f * float(i), z} - p.pos;
    if (laenge(d) > .35f) return e.weg = norm(d) * std::min(1.f, .3f + laenge(d)), true;
    if (q && !s.pause && !s.ruht[size_t(i)] && takt % 6 < 2) e.angriff = true;
    return true;
}
}  // namespace sim
