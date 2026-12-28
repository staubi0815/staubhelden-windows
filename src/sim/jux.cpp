// Die Spaß-Level der Arena, nach Welle 10, 20 und 30: Krüge zerdeppern, Torten ins Gesicht, Hüpfburg. Nichts tut weh, niemand verliert, sie zählen
// nicht als Welle. Jedes braucht nur eine Taste, dauert eine knappe Minute und endet mit etwas Riesigem, das alle zusammen schaffen. Plan: docs/ARENA.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int RUHIG = 20 * TAKT;  // ab dann hilft die Zeit beim Riesen mit, damit niemand hängen bleibt
constexpr int KETTE_HAELT = 75, SCHNELL = 15, LAEDT = 40;
constexpr float SCHWER_ = 22, SPRUNG[3] = {8.2f, 11.2f, 14.f};
bool Welt::juLaeuft() const { return spiel.art == SA::Jux && kampf >= 0 && !gewonnen; }
int Welt::juStern(int n) const {  // so viele Punkte braucht der n-te Stern
    static const int S[3][3] = {{30, 75, 135}, {20, 55, 90}, {15, 45, 80}};
    return int(float(S[jux.art - 1][n - 1]) * (.15f + .85f * float(spielerzahl())));
}
int Welt::juSterne() const {
    int n = 1;  // einen gibt es immer
    while (n < 3 && jux.punkte >= juStern(n + 1)) n++;
    return n;
}
void Welt::juPunkte(int wer, int n, V2 o, float hoch) {
    auto& s = jux;
    const int vor = juSterne();
    s.punkte += n, s.kette++, s.ketteT = KETTE_HAELT, s.beste = std::max(s.beste, s.kette);
    if (wer >= 0 && wer < MAX_SPIELER) s.von[size_t(wer)] += n;
    melde(EA::JuPunkt, o, float(wer), El::Kein, {float(n), hoch});
    if (juSterne() > vor) melde(EA::JuStern, o, float(juSterne()));
}
void Welt::juStarten() {
    jux = Jux{};
    jux.art = plan.kampf[size_t(kampf)].jux;
    const V2 m = feldMitte();
    if (jux.art == JU_KRUEGE) juMuster();
    if (jux.art == JU_TORTEN)
        for (int k = 0, n = 7 + 3 * spielerzahl(); k < n; k++) {
            JuWicht q;
            const float a = float(k) * 2.4f;
            q.o = m + V2{sinus(a) * (5 + float(k % 3) * 3), kosinus(a) * (3 + float(k % 3) * 2)};
            q.nr = k, q.art = juArt(k);
            imFeld(q.o, 1), q.nach = q.o;
            jux.wicht.push_back(q);
        }
    melde(EA::JuLos, m, float(jux.art));
}
bool Welt::juSpiel() {
    auto& s = jux;
    s.t++;
    if (s.ketteT > 0 && --s.ketteT == 0) s.kette = 0;
    if (s.fertig) return juEnde();
    if (!s.finale && ++s.uhr >= JU_DAUER) {
        const int n = spielerzahl();
        s.finale = 1, s.maxHp = s.hp = s.art == JU_KRUEGE ? 14 + 12 * n : s.art == JU_TORTEN ? 6 + 5 * n : 6 + 4 * n;
        s.riese = feldMitte() + V2{0, s.art == JU_TORTEN ? -3.6f : 0};
        s.riesigH = 16, s.riesigV = 0;
        for (auto& q : s.krug)
            if (q.ge >= 0) juKrugWeg(q);
        s.krug.clear();
        for (int i = 0; i < MAX_SPIELER; i++)  // Platz machen, er plumpst vom Himmel
            if (sp[i].aktiv && laenge(sp[i].pos - s.riese) < 3) sp[i].schub = norm(sp[i].pos - s.riese + V2{.01f, 0}) * 14;
        melde(EA::JuRiese, s.riese, float(s.art));
    }
    if (s.finale) {
        s.finale++;
        const float tief = s.art == JU_HUEPFEN ? 3.1f : 0;
        if (s.riesigH > tief) {
            s.riesigV += 30 * DT, s.riesigH = std::max(tief, s.riesigH - s.riesigV * DT);
            if (s.riesigH <= tief) {
                melde(EA::JuPlumps, s.riese, float(s.art));
                if (s.art == JU_KRUEGE)
                    if (const int g = erzeuge(Art::Haufen, s.riese); g >= 0) ge[size_t(g)].dick = 1.25f, s.riesenGe = g;
            }
        } else if (s.finale > RUHIG && takt % 24 == 0)
            juRieseTreffer(-1, 1);
        if (s.fertig) return true;
    }
    if (s.art == JU_KRUEGE) juKruege();
    if (s.art == JU_TORTEN) juTorten();
    if (s.art == JU_HUEPFEN) juBallons();
    return true;
}
void Welt::juRieseTreffer(int wer, int n) {
    auto& s = jux;
    if (!s.finale || s.fertig || s.hp <= 0) return;
    s.hp -= n, s.ruck = 14;
    if (wer >= 0) juPunkte(wer, 1, s.riese, s.art == JU_HUEPFEN ? 3.5f : 2.5f);
    melde(EA::JuRieseTreffer, s.riese, float(wer), El::Kein, {float(std::max(0, s.hp)) / float(s.maxHp), float(s.art)});
    if (s.hp > 0) return;
    s.fertig = 1;
    if (s.riesenGe >= 0) ge[size_t(s.riesenGe)].lebt = false, s.riesenGe = -1;
    for (auto& t : s.torte) t.weg = true;  // juTorten läuft vielleicht gerade darüber und räumt danach selbst auf
    s.ballon.clear();
    if (s.art == JU_TORTEN)  // der Rülpser bläst alle durcheinander
        for (auto& p : sp)
            if (p.aktiv) p.schub = p.schub + norm(p.pos - s.riese + V2{.01f, .1f}) * 17;
    melde(EA::JuFertig, s.riese, float(s.art), El::Kein, {float(juSterne()), float(s.punkte)});
}
bool Welt::juEnde() {  // erst freuen, dann regnet es Geschenke
    auto& s = jux;
    s.fertig++;
    if (s.fertig == 70) {
        const int n = juSterne();
        for (int i = 0; i < MAX_SPIELER; i++) {
            auto& p = sp[size_t(i)];
            if (!p.aktiv) continue;
            p.leben = p.maxLeben, p.energie = 100;
            melde(EA::Heilung, p.pos);
        }
        std::vector<int> wer;
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[size_t(i)].aktiv && hatTasche(i)) wer.push_back(i);
        const int viele = wer.empty() ? 0 : n + (s.art == JU_HUEPFEN ? int(wer.size()) : 0);  // vor dem großen Endboss bekommt jeder etwas
        for (int k = 0; k < viele; k++)
            if (const int it = itemLos(wer[size_t(k) % wer.size()]); it >= 0) {
                const float a = float(k) * 6.283f / float(viele);
                lege(feldMitte() + V2{sinus(a) * 3.6f, 1.2f + kosinus(a) * 2.4f}, false, Fund::Item, It(it));
            }
        if (s.art == JU_HUEPFEN && plan.arena && !hart()) leben++, melde(EA::JuVersuch, feldMitte());
    }
    return s.fertig < 300;
}

// ---------- Krüge zerdeppern: draufhauen, was das Zeug hält ----------
void Welt::juMuster() {  // immer ein anderes Bild. Sie regnen nacheinander herab
    auto& s = jux;
    std::erase_if(s.krug, [](auto& q) { return q.weg; });
    const V2 m = feldMitte();
    const int n = std::min(38, 15 + 5 * spielerzahl() + 2 * s.muster), art = s.muster % 5;
    for (int k = 0; k < n; k++) {
        const float u = (float(k) + .5f) / float(n);
        JuKrug q;
        if (art == 0) {  // Ringe
            const int innen = n / 3;
            const float a = k < innen ? float(k) * 6.283f / float(innen) : float(k - innen) * 6.283f / float(n - innen), r = k < innen ? 2.7f : 5.6f;
            q.o = V2{sinus(a) * r * 1.35f, kosinus(a) * r};
        } else if (art == 1) {  // Schnecke
            const float a = 2.2f + 11 * u;
            q.o = V2{sinus(a) * 1.5f, kosinus(a)} * (1.2f + 5.4f * u);
        } else if (art == 2) {  // Schlangenlinien
            const int reihe = k % 3;
            q.o = {-11 + 22 * u, -4.6f + 4.6f * float(reihe) + 1.1f * sinus(u * 12 + float(reihe))};
        } else if (art == 3) {  // Kegel
            int r = 0, i = k;
            while (i > r) i -= ++r;
            q.o = {-7.5f + 2.f * float(r), (float(i) - float(r) / 2) * 1.7f};
        } else  // Durcheinander
            q.o = V2{sinus(float(k) * 2.4f) * 1.55f, kosinus(float(k) * 2.4f)} * (1.3f + 1.05f * std::sqrt(float(k)) );
        q.o = m + q.o;
        imFeld(q.o, 1.1f);
        q.h = 11 + .5f * float(k), q.nr = k;
        q.art = k % 9 == 4 ? 2 : k % 7 == 3 ? 1 : 0;
        s.krug.push_back(q);
    }
    for (int k = 0; k < 1 + (spielerzahl() > 2); k++) {  // einer rennt mit einem ganzen Stapel vorbei
        JuKrug q;
        const float seit = (s.muster + k) % 2 ? 1.f : -1.f;
        q.art = 3, q.o = m + V2{seit * 13, -6.f + 12 * zufall.f(0, 1)}, q.v = {-seit, 0}, q.nr = 50 + k;
        s.krug.push_back(q);
    }
    s.soll = int(s.krug.size()), s.muster++, s.pause = 60;
    melde(EA::JuMuster, m, float(s.muster));
}
void Welt::juKrugWeg(JuKrug& q) {
    if (q.ge >= 0) ge[size_t(q.ge)].lebt = false;
    q.ge = -1, q.weg = true;
}
void Welt::juBricht(JuKrug& q, int wer) {
    if (q.weg) return;
    const int art = q.art;
    const V2 o = q.o;
    juKrugWeg(q);
    if (wer >= 0) sp[size_t(wer)].energie = std::min(100, sp[size_t(wer)].energie + 3);
    melde(EA::JuBricht, o, float(wer), El::Kein, {float(art), float(jux.kette)});
    juPunkte(wer, art == 3 ? 5 : art == 1 ? 3 : 1, o, 1.4f);
    if (art != 2) return;
    for (auto& a : jux.krug)  // der Knallkrug reißt die Nachbarn mit, einen nach dem anderen
        if (!a.weg && a.h <= 0 && !a.zuend)
            if (const float d = laenge(a.o - o); d < 3.1f) a.zuend = 4 + int(d * 5), a.von = wer;
    for (auto& p : sp)
        if (p.aktiv && laenge(p.pos - o) < 2.4f) p.schub = p.schub + norm(p.pos - o + V2{.01f, 0}) * 6;
}
bool Welt::juTreffer(int g, int wer) {  // schadeGegner fragt hier nach: War das ein Krug?
    if (!juLaeuft()) return false;
    auto& s = jux;
    if (g == s.riesenGe) {
        if (wer < 0 || s.takt[size_t(wer)] <= takt) {
            if (wer >= 0) s.takt[size_t(wer)] = takt + 9, sp[size_t(wer)].energie = std::min(100, sp[size_t(wer)].energie + 2);
            juRieseTreffer(wer, 1);
        }
        return true;
    }
    for (auto& q : s.krug)
        if (q.ge == g && !q.weg) return juBricht(q, wer), true;
    return false;
}
void Welt::juKruege() {
    auto& s = jux;
    const V2 m = feldMitte(), h = feldHalb();
    int da = 0;
    for (size_t k = 0; k < s.krug.size(); k++) {
        auto& q = s.krug[k];
        if (q.weg) continue;
        da++, q.t++;
        if (q.art == 3) {  // rennt quer durch und weicht den Helden aus
            V2 r = q.v;
            for (auto& p : sp)
                if (p.aktiv)
                    if (const V2 d = q.o - p.pos; laenge(d) < 3.2f) r = r + V2{0, d.z > 0 ? 1.f : -1.f} * (1.1f - laenge(d) / 3.2f);
            q.blick = norm(r), q.o = q.o + q.blick * (4.4f * DT);
            if (std::fabs(q.o.x - m.x) > h.x - 1 && (q.o.x - m.x) * q.v.x > 0) q.v.x = -q.v.x;
            q.o.z = std::clamp(q.o.z, m.z - h.z + 1, m.z + h.z - 1);
        } else if (q.h > 0) {
            q.fall += 34 * DT, q.h -= q.fall * DT;
            if (q.h > 0) continue;
            q.h = 0, q.t = 0;
            melde(EA::JuLandet, q.o, float(q.nr));
        }
        if (q.zuend && --q.zuend == 0) {
            juBricht(q, q.von);
            continue;
        }
        if (q.ge < 0) {
            if (q.ge = erzeuge(Art::Haufen, q.o); q.ge < 0) continue;
            ge[size_t(q.ge)].dick = q.art == 3 ? .1f : -.2f;
        }
        ge[size_t(q.ge)].pos = q.o;
        bool drauf = false;  // Rollen, Ansturm und Rempeln mit Schwung reichen auch
        for (int i = 0; i < MAX_SPIELER && !drauf; i++)
            if (sp[size_t(i)].aktiv && sp[size_t(i)].z == SZ::Rolle && sp[size_t(i)].y < .8f && laenge(sp[size_t(i)].pos - q.o) < .95f) juBricht(q, i), drauf = true;
    }
    if (s.pause > 0) s.pause--;
    if (!s.finale && !s.pause && da * 5 <= s.soll) juMuster();
}

// ---------- Tortenschlacht: A wirft, halten macht die Torte größer ----------
int Welt::juArt(int nr) {  // 0 Kobold, 1 Flitzer, 2 mit Topfdeckel, 3 goldener
    const uint32_t z = zufall.n() % 100;
    return nr % 11 == 10 ? 3 : z < 22 ? 1 : z < 45 && jux.uhr + jux.t > 8 * TAKT ? 2 : 0;
}
void Welt::juHeld(int i, const Eingabe& e, bool neuA) {
    auto& s = jux;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    if (s.sahne[n] > 0) s.sahne[n]--;
    if (s.warte[n] > 0) s.warte[n]--;
    if (s.fertig || wellenPause > 0 || p.z == SZ::Blase) return void(s.laedt[n] = 0);
    if (s.sahne[n] > 60) return void(s.laedt[n] = 0);  // erst muss er sich das Gesicht abwischen
    const bool voll = s.laedt[n] >= LAEDT;
    if ((neuA || (e.angriff && !s.laedt[n])) && !s.warte[n]) juWirft(i, false), s.laedt[n] = 1;
    else if (e.angriff && s.laedt[n]) {
        if (++s.laedt[n] == LAEDT) melde(EA::Voll, p.pos, float(i));
    } else if (!e.angriff) {
        if (voll) juWirft(i, true);
        s.laedt[n] = 0;
    }
}
void Welt::juWirft(int i, bool gross) {  // zielt beim Loslassen, danach fliegt sie gerade
    auto& s = jux;
    auto& p = sp[size_t(i)];
    const float tempo = gross ? 12.5f : 15.f;
    V2 r = p.blick;
    float best = 1e9f;
    auto ziel = [&](V2 o, V2 v, float mehr) {
        const V2 d = o + v * (laenge(o - p.pos) / tempo) - p.pos;
        const float l = laenge(d), w = punkt(norm(d), p.blick);
        if (l < 12 && l > .3f && w > .8f && l * (2 - w) - mehr < best) best = l * (2 - w) - mehr, r = norm(d);
    };
    for (auto& q : s.wicht) ziel(q.o, q.v, q.z ? -4.f : 0.f);
    if (s.finale) ziel(s.riese, {}, 20);
    p.blick = r, s.warte[size_t(i)] = SCHNELL, s.wurf[size_t(i)] = takt;
    JuTorte q;
    q.o = p.pos + r * .6f, q.v = r * tempo, q.h = 1.35f + p.y, q.vh = 2.4f, q.wer = i, q.gross = gross;
    s.torte.push_back(q);
    melde(EA::JuWirft, p.pos, float(i), El::Kein, {gross ? 1.f : 0.f, 0});
}
void Welt::juSahne(JuWicht& q, int wer, V2 r) {
    const int n = q.art == 3 ? 5 : q.art == 1 ? 2 : 1;
    q.z = 1, q.t = 0, q.blick = norm(r + V2{.01f, 0}), q.creme++;
    melde(EA::JuSahne, q.o, float(wer), El::Kein, {float(q.art), float(q.nr)});
    juPunkte(wer, n, q.o, 1.7f);
}
void Welt::juTorten() {
    auto& s = jux;
    const V2 m = feldMitte(), h = feldHalb();
    const bool offen = juMund();
    for (auto& t : s.torte) {
        if (t.weg) continue;
        t.t++, t.o = t.o + t.v * DT, t.vh -= 7 * DT, t.h += t.vh * DT;
        bool platsch = t.h <= .1f;
        if (t.wer < 0) {  // von einem Kobold: Springen und Rollen helfen
            for (int i = 0; i < MAX_SPIELER && !platsch; i++) {
                auto& p = sp[size_t(i)];
                if (!p.aktiv || p.z == SZ::Blase || p.z == SZ::Rolle || p.y > 1 || laenge(p.pos - t.o) > .7f) continue;
                platsch = true, s.sahne[size_t(i)] = 110, p.schub = norm(t.v) * 5;
                melde(EA::JuHeldSahne, p.pos, float(i));
            }
        } else {
            if (s.finale && s.riesigH <= 0 && laenge(t.o - s.riese) < 1.9f) {
                platsch = true;
                if (offen) juRieseTreffer(t.wer, t.gross ? 3 : 1), melde(EA::JuMampf, s.riese, float(t.wer));
                else melde(EA::JuBauch, t.o, float(t.wer)), s.ruck = 10;
            }
            for (auto& q : s.wicht) {
                if (platsch) break;
                if (laenge(q.o - t.o) > (t.gross ? 1.1f : .85f)) continue;
                if (q.art == 2 && !t.gross && !q.z && punkt(q.blick, norm(t.v)) < -.25f) {  // pling! Der Topfdeckel hält zweimal
                    t.v = t.v * -.25f, t.vh = 4, t.wer = 9, q.ruck = 12;
                    if (++q.deckel >= 2) q.art = 0;
                    melde(EA::JuPling, q.o, float(q.art == 0));
                    break;
                }
                platsch = true;
                if (!t.gross) juSahne(q, t.wer, t.v);
            }
        }
        if (!platsch) continue;
        t.weg = true;
        if (t.gross && t.wer < 9)
            for (auto& q : s.wicht)
                if (laenge(q.o - t.o) < 2.5f) {
                    if (q.art == 2) q.art = 0;
                    juSahne(q, t.wer, q.o - t.o);
                }
        melde(EA::JuPlatsch, t.o, float(t.wer), El::Kein, {t.gross ? 1.f : 0.f, t.h});
    }
    std::erase_if(s.torte, [](auto& t) { return t.weg || t.t > 200; });
    for (auto& q : s.wicht) {
        q.t++, q.ruck = std::max(0, q.ruck - 1);
        const V2 war = q.o;
        float tempo = 0;
        V2 r{};
        if (q.z == 1) {  // blind im Zickzack, wer angerempelt wird, setzt sich mit hin
            const float a = arctan2(q.blick.x, q.blick.z) + 1.5f * sinus(float(q.t) * .16f + float(q.nr));
            r = {sinus(a), kosinus(a)}, tempo = 3.6f;
            for (auto& x : s.wicht)
                if (&x != &q && x.z != 2 && laenge(x.o - q.o) < .85f) {
                    for (auto* y : {&q, &x}) y->z = 2, y->t = 0;
                    juPunkte(-1, 2, q.o, 1.6f), melde(EA::JuBums, (q.o + x.o) * .5f);
                    break;
                }
            if (q.t > 130) q.z = 2, q.t = 0;
        } else if (q.z == 2) {  // sitzt da, lacht und schleckt sich ab
            if (q.t > 85) {
                q.z = !s.finale && zufall.n() % 100 < 45 ? 3 : 0, q.t = 0, q.creme = 0;
                if (!q.z) q.art = juArt(q.nr);
            }
        } else if (q.z == 3) {  // jetzt ist er dran: holt aus und wirft zurück
            float nah = 11;
            V2 zu{};
            for (auto& p : sp)
                if (p.aktiv && laenge(p.pos - q.o) < nah) nah = laenge(p.pos - q.o), zu = p.pos - q.o;
            if (nah >= 11) q.z = 0;
            else if (q.t < 34) q.blick = norm(zu + V2{.01f, 0});
            else if (q.t == 46) {
                JuTorte t;
                t.o = q.o + q.blick * .6f, t.v = q.blick * 8.5f, t.h = 1.1f, t.vh = 3.2f, t.wer = -1;
                s.torte.push_back(t), melde(EA::JuWirft, q.o, -1);
            } else if (q.t > 60)
                q.z = 0, q.art = juArt(q.nr);
        } else {
            if (laenge(q.nach - q.o) < .6f || q.t > 260) {
                q.nach = m + V2{zufall.f(-1, 1) * (h.x - 1.5f), zufall.f(-1, 1) * (h.z - 1.2f)}, q.t = 0;
                if (s.finale) q.nach = m + V2{(q.nr % 2 ? 1.f : -1.f) * (h.x - 1.5f - float(q.nr % 3)), -h.z + 1.5f + float(q.nr % 7) * 2.2f};  // sie schauen von der Seite zu
            }
            r = norm(q.nach - q.o), tempo = laenge(q.nach - q.o) < .5f ? 0.f : q.art == 1 ? 5.2f : q.art == 3 ? 4.4f : 2.5f;
            if (q.art == 2) {  // dreht den Deckel dem Nächsten zu
                float nah = 6;
                for (auto& p : sp)
                    if (p.aktiv && laenge(p.pos - q.o) < nah) nah = laenge(p.pos - q.o), q.blick = norm(p.pos - q.o + V2{.01f, 0});
                if (nah >= 6) q.blick = r;
                tempo *= .7f;
            } else if (tempo > 0)
                q.blick = norm(q.blick + r * .25f);
        }
        q.o = q.o + r * (tempo * DT);
        for (auto& x : s.wicht)
            if (&x != &q && q.z != 1 && laenge(x.o - q.o) < .7f) q.o = q.o + norm(q.o - x.o + V2{.01f, 0}) * .02f;
        for (auto& p : sp)
            if (p.aktiv && p.y < 1 && laenge(p.pos - q.o) < .8f) q.o = q.o + norm(q.o - p.pos + V2{.01f, 0}) * .06f;
        if (s.finale && laenge(q.o - s.riese) < 2.6f) q.o = s.riese + norm(q.o - s.riese + V2{.01f, 0}) * 2.6f;
        imFeld(q.o, .5f);
        q.v = (q.o - war) * float(TAKT);
    }
    if (s.finale)
        for (auto& p : sp)
            if (const float l = laenge(p.pos - s.riese); p.aktiv && l < 2.4f)  // er plumpst herunter und schiebt alle sanft beiseite
                p.pos = s.riese + norm(p.pos - s.riese + V2{.01f, .1f}) * std::min(2.4f, l + .3f), imFeld(p.pos, .5f);
    s.ruck = std::max(0, s.ruck - 1);
}
bool Welt::juMund() const { return jux.finale && jux.riesigH <= 0 && !jux.fertig && jux.finale % 170 < 120; }  // Mund auf, dann kaut er

// ---------- Hüpfburg: alle hüpfen von selbst, B beim Aufkommen macht es höher ----------
bool Welt::juHuepft(int i, const Eingabe& e, bool neuH, bool neuA) {
    auto& s = jux;
    auto& p = sp[size_t(i)];
    const size_t n = size_t(i);
    if (p.z == SZ::Blase) return false;
    if (p.z != SZ::Luft) p.z = SZ::Luft, p.t = 0, p.y = std::max(0.f, p.y), s.steht[n] = 5;
    p.schlag = p.gesaust = p.puff = p.gehagelt = p.voll = p.rennt = false, p.saust = p.hagel = p.ladung = p.kante = 0, p.sturz = 0, p.schub = p.schub * .9f;
    if (neuH) s.druck[n] = 15;
    if (s.druck[n] > 0) s.druck[n]--;
    if (s.tritt[n] > 0) s.tritt[n]--;
    if (neuA && s.tritt[n] == 0) s.tritt[n] = 24, melde(EA::JuTritt, p.pos, float(i), El::Kein, {0, p.y});
    p.laeuft = laenge(e.weg) > 0;
    if (p.laeuft) p.blick = norm(e.weg);
    p.gleit = p.gleit + (e.weg * 6.4f - p.gleit) * .12f;
    p.pos = p.pos + (p.gleit + p.schub) * DT;
    imFeld(p.pos, .5f);
    if (s.steht[n] > 0) {  // der Boden gibt nach und schnellt zurück
        if (--s.steht[n]) return true;
        const bool gut = s.druck[n] > 0;
        s.stufe[n] = std::clamp(s.stufe[n] + (gut ? 1 : -1), 0, 2), s.druck[n] = 0;
        p.vy = SPRUNG[s.stufe[n]];
        melde(EA::JuHopst, p.pos, float(i), El::Kein, {float(s.stufe[n]), gut ? 1.f : 0.f});
        return true;
    }
    p.vy -= SCHWER_ * DT, p.y += p.vy * DT;
    if (p.y <= 0) p.y = 0, p.vy = 0, s.steht[n] = 5, melde(EA::JuFedert, p.pos, float(i), El::Kein, {float(s.stufe[n]), 0});
    return true;
}
void Welt::juPeng(size_t k, int wer) {
    auto& s = jux;
    if (s.ballon[k].weg) return;
    s.ballon[k].weg = true;
    const JuBallon q = s.ballon[k];
    melde(EA::JuPeng, q.o, float(wer), El::Kein, {float(q.art), q.h});
    juPunkte(wer, q.art == 1 ? 5 : 1 + (q.h > 3.4f), q.o, q.h);
    if (q.art == 2)
        for (size_t j = 0; j < s.ballon.size(); j++)
            if (!s.ballon[j].weg && laenge(s.ballon[j].o - q.o) < 3.4f && !s.ballon[j].zuend) s.ballon[j].zuend = 5 + int(laenge(s.ballon[j].o - q.o) * 4), s.ballon[j].von = wer;
}
void Welt::juBallons() {
    auto& s = jux;
    const V2 m = feldMitte(), h = feldHalb();
    const int voll = 9 + 4 * spielerzahl();
    if (!s.finale && int(s.ballon.size()) < voll && takt % 9 == 0) {
        JuBallon q;
        const uint32_t z = zufall.n() % 100;
        q.art = z < 10 ? 1 : z < 22 ? 2 : 0, q.nr = int(zufall.n() % 5);
        q.o = m + V2{zufall.f(-1, 1) * (h.x - 1.5f), zufall.f(-1, 1) * (h.z - 1.5f)}, q.h = -.6f;
        q.soll = q.art == 1 ? 4.7f : std::array{1.9f, 3.1f, 4.3f}[zufall.n() % 3];
        s.ballon.push_back(q);
    }
    auto nah = [&](int i, V2 o, float hoch, float weit, float hoehe) {
        const auto& p = sp[size_t(i)];
        return p.aktiv && p.z != SZ::Blase && laenge(p.pos - o) < weit && std::fabs(p.y + 1.f - hoch) < hoehe;
    };
    for (size_t k = 0; k < s.ballon.size(); k++) {
        auto& q = s.ballon[k];
        q.t++;
        if (q.weg) continue;
        if (q.zuend && --q.zuend == 0) {
            juPeng(k, q.von);
            continue;
        }
        const float hin = q.t > 12 * TAKT || s.finale ? 14.f : q.soll;  // wen keiner will, der fliegt davon
        q.h += std::clamp(hin - q.h, -1.f, 1.f) * (s.finale ? 5.f : 1.7f) * DT;
        q.o = q.o + V2{sinus(float(q.t) * .02f + float(k)), kosinus(float(q.t) * .017f + float(k))} * (.5f * DT);
        if (q.h > 11) q.weg = true;
        for (int i = 0; i < MAX_SPIELER && !q.weg; i++)
            if (q.t > 20 && nah(i, q.o, q.h, s.tritt[size_t(i)] > 4 ? 1.75f : 1.05f, s.tritt[size_t(i)] > 4 ? 1.35f : 1.05f)) juPeng(k, i);
    }
    std::erase_if(s.ballon, [](auto& q) { return q.weg; });
    s.ruck = std::max(0, s.ruck - 1);
    if (!s.finale || s.riesigH > 3.1f) return;
    s.pendelV += (-9.f * s.pendel - .8f * s.pendelV) * DT, s.pendel += s.pendelV * DT;  // die Piñata schaukelt an ihrem Seil
    for (int i = 0; i < MAX_SPIELER && !s.fertig; i++)
        if (s.takt[size_t(i)] <= takt && nah(i, s.riese + V2{s.pendel * 2, 0}, s.riesigH + .9f, s.tritt[size_t(i)] > 4 ? 2.3f : 1.7f, 1.7f)) {
            auto& p = sp[size_t(i)];
            const bool tritt = s.tritt[size_t(i)] > 4;
            const V2 r = norm(p.pos - s.riese + V2{.01f, 0});
            s.takt[size_t(i)] = takt + 26, p.schub = r * 8, s.pendelV -= r.x * 1.6f;
            juRieseTreffer(i, tritt ? 2 : 1);
        }
}

// ---------- Computerfreunde ----------
bool Welt::juComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& s = jux;
    if (!juLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig) return true;
    V2 hin = feldMitte();
    float best = 1e9f;
    auto wert = [&](V2 o, float mehr) {
        float w = laenge(o - p.pos) + mehr;
        for (int j = 0; j < i; j++)
            if (sp[size_t(j)].aktiv && laenge(sp[size_t(j)].pos - o) < laenge(o - p.pos)) w += 3;  // da ist schon jemand
        if (w < best) best = w, hin = o;
    };
    if (s.art == JU_KRUEGE) {
        if (s.finale && s.riesigH > 0) return true;
        if (s.finale) wert(s.riese, 0);
        else
            for (auto& q : s.krug)
                if (!q.weg && q.h <= 0) wert(q.o, q.art == 2 ? -1.5f : 0);
        if (best > 1e8f) return true;
        const float weit = laenge(hin - p.pos), reicht = (p.held == Held::Magier || p.held == Held::Schuetze ? 4.5f : 1.3f) + (s.finale ? 1.2f : 0);
        e.weg = norm(hin - p.pos) * (weit > reicht ? 1.f : .3f);
        e.angriff = weit < reicht + .4f && (takt + i * 5) % 20 < 4;
        if (p.held == Held::Schnitzer) e.angriff = weit < 3 && (takt + i * 5) % 24 < 4;
        e.spezial = p.energie >= 50 && weit < 3 && takt % 60 == i;
        return true;
    }
    if (s.art == JU_TORTEN) {
        for (auto& t : s.torte)  // ausweichen
            if (t.wer < 0 && laenge(t.o - p.pos) < 2.6f && punkt(norm(p.pos - t.o), norm(t.v)) > .8f && float((i * 37 + t.t / 40 * 61) % 100) < 80 * k) return e.weg = {-norm(t.v).z, norm(t.v).x}, e.hoch = true, true;
        if (s.finale) hin = s.riese, best = laenge(hin - p.pos);
        else
            for (auto& q : s.wicht)
                if (!q.z) wert(q.o, q.art == 2 ? 3.f : 0);
        if (best > 1e8f) return true;
        const float weit = laenge(hin - p.pos);
        e.weg = norm(hin - p.pos) * (weit > 6.5f ? 1.f : weit < 2.8f ? -.7f : .25f);
        if (s.finale && !juMund()) return true;
        e.angriff = weit < 9 && (takt + i * 7) % int(44 - 22 * k) < 3;
        return true;
    }
    if (s.finale) hin = s.riese, best = 0;
    else
        for (auto& q : s.ballon)
            if (q.t > 20) wert(q.o, std::fabs(q.h - 1 - SPRUNG[s.stufe[size_t(i)]] * SPRUNG[s.stufe[size_t(i)]] / 44));
    const V2 d = hin - p.pos;
    e.weg = laenge(d) > .4f && best < 1e8f ? norm(d) * std::min(1.f, laenge(d)) : V2{};
    e.hoch = p.vy < 0 && p.y < 1.f && !p.vorher.hoch && float((takt / 40 * 37 + i * 61) % 100) < 45 + 50 * k;
    e.angriff = !p.vorher.angriff && laenge(d) < 2 && p.y > 1 && takt % 5 == i;
    return true;
}
}  // namespace sim
