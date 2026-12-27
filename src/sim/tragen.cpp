// Aufheben und werfen: Y nimmt Krug, Kiste oder Fass hoch, A wirft, Y stellt wieder ab. Was drin ist, liegt dann dort, wo es zerbricht
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr float HEB_WEIT = 1.55f;
static float staerke(const KampfWerte& k, int nr) {  // je schwerer, desto kräftiger
    return nr == int(BR::Fass) ? k.last_fass : nr == int(BR::Kiste) || nr >= int(BR::Sandball) ? k.last_kiste : k.last_krug;
}
int Welt::lastBei(int i) const {  // was er gerade hochheben kann, sonst -1
    const auto& p = sp[i];
    if (!level || p.last >= 0 || p.stein || p.z == SZ::Blase || p.fest > 0 || p.kraft == Kr::Riese || traegt(i) >= 0 || lichtTraegt() == i ||
        kroneTraegt() == i || (spiel.art != SA::Keins && kampf >= 0))
        return -1;
    int b = -1;
    float nah = HEB_WEIT;
    for (size_t k = 0; k < dinge.size(); k++) {
        const auto& d = dinge[k];
        if (d.art != DA::Bruch || d.fertig || d.nr == int(BR::Strauch)) continue;
        const V2 hin = d.pos - p.pos;
        // Was vor ihm steht, geht vor. Ganz nah reicht auch von der Seite
        const float l = laenge(hin) + (laenge(hin) > .1f && punkt(norm(hin), p.blick) < .2f ? .4f : 0);
        if (l < nah) nah = l, b = int(k);
    }
    return b;
}
void Welt::hebeAuf(int i, int k) {
    auto& p = sp[i];
    auto& d = dinge[k];
    if (d.wer >= 0) ge[d.wer].lebt = false;
    d.wer = -1, d.fertig = true, d.t = 0;  // steht nicht mehr da, ist aber noch heil
    p.last = k, p.lastT = p.hebT = p.zielt = 0;
    p.ladung = p.kombo = p.merken = 0, p.voll = p.rennt = false;
    if (laenge(d.pos - p.pos) > .1f) p.blick = norm(d.pos - p.pos);
    melde(EA::Gehoben, d.pos, float(i), El::Kein, {float(d.nr), 0});
}
void Welt::lastFaellt(int i) {  // vor Schreck fallen gelassen, zerbricht zu seinen Füßen
    auto& p = sp[i];
    if (p.last < 0) return;
    const int k = p.last;
    p.last = -1, p.zielt = 0;
    dinge[k].pos = p.pos + p.blick * .7f;
    imFeld(dinge[k].pos, .3f);
    bruchTreffer(k, -1);
}
// ---------- Zielring ----------
// Für alles, was man aufhebt und wirft: A halten, der Held steht, Stick oder Steuerkreuz schieben den Ring frei über den Boden, Loslassen wirft
// genau dorthin. Kurz getippt fliegt es ein Stück nach vorn. Wer jemanden anvisiert hat, dessen Ring sitzt auf ihm. Plan: docs/WERFEN.md
constexpr float RING_TEMPO = 9, ZIEHT = .6f;
V2 Welt::zielOrt(int i) const {
    const auto& p = sp[i];
    return p.wunder() ? p.wundOrt : p.anvisiert >= 0 ? ge[p.anvisiert].pos : p.pos + p.blick * WURF_KURZ;
}
float Welt::wurfWeite(int i) const {
    const auto& p = sp[i];
    if (p.z == SZ::Wurf) return w.k.wurf_weite;
    if (p.last < 0) return w.k.last_weit;  // Torte, Stinkbombe
    const int nr = dinge[size_t(p.last)].nr;
    return w.k.last_weit * (nr == int(BR::Fass) ? .8f : nr == int(BR::Krug) ? 1.f : .93f);
}
static bool treffbar(const Gegner& g) { return g.lebt && g.z != GZ::Entsteht && !g.flach && !steht(g.art) && !unten(g) && !g.gekickt; }
bool Welt::trifftDort(V2 o, float r) const {
    for (auto& g : ge)
        if (treffbar(g) && abstand(g, o) < r + .3f) return true;
    V2 q;
    for (int n = 0; zielpunkt(n, q); n++)
        if (laenge(q - o) < r) return true;
    return false;
}
// Nur auf Leicht rutscht der Wurf noch ein kleines Stück zum nächsten Ziel, sonst zieht ihn nichts
V2 Welt::wurfZieht(V2 o) const {
    if (stufe != Stufe::Leicht) return o;
    float nah = 2.4f;
    V2 hin{};
    auto pruef = [&](V2 q, float l) {
        if (l < nah) nah = l, hin = q - o;
    };
    for (auto& g : ge)
        if (treffbar(g)) pruef(g.pos, std::max(0.f, abstand(g, o)));
    V2 q;
    for (int n = 0; zielpunkt(n, q); n++) pruef(q, laenge(q - o));
    const float l = laenge(hin);
    return l < .05f ? o : o + hin * (std::min(ZIEHT, l) / l);
}
V2 Welt::lastZiel(int i) const {
    const auto& p = sp[i];
    const float weit = wurfWeite(i);
    V2 nach = ringAn(i) ? p.ziel : zielOrt(i);
    if (const V2 d = nach - p.pos; laenge(d) > weit) nach = p.pos + norm(d) * weit;
    if (!p.wunder()) imFeld(nach, .3f);
    return nach;
}
void Welt::ringSchieben(int i, Eingabe& e, float weit) {
    static constexpr V2 KREUZ[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    auto& p = sp[i];
    V2 s = e.weg + e.ziel;
    if (e.kreuz >= 0) s = s + KREUZ[e.kreuz % 4];
    if (laenge(s) > 1) s = norm(s);
    if (p.anvisiert >= 0) p.ziel = zielOrt(i);  // geht mit
    else p.ziel = p.ziel + s * (laenge(s) * RING_TEMPO * DT);  // sachte gedrückt wandert er langsam
    if (const V2 d = p.ziel - p.pos; laenge(d) > weit) p.ziel = p.pos + norm(d) * weit;
    if (const V2 d = p.ziel - p.pos; laenge(d) > .3f) p.blick = norm(d);
    e.weg = e.ziel = {}, e.kreuz = -1;
}
// neu: gerade gedrückt, haelt: noch gedrückt, weicht: springt oder rollt weg. Wahr: losgelassen, jetzt fliegt es
bool Welt::zielen(int i, Eingabe& e, bool neu, bool haelt, bool weicht) {
    auto& p = sp[i];
    if (p.zielt < 0 && !haelt) p.zielt = 0;
    if (neu && !p.zielt) p.zielt = 1;
    if (p.zielt <= 0) return false;
    if (weicht) return p.zielt = -1, false;
    if (!haelt) {
        const V2 nach = lastZiel(i);
        return p.ziel = wurfZieht(nach), p.zielt = 0, true;
    }
    if (p.z != SZ::Frei) return p.zielt = 1, false;  // in der Luft lenkt der Stick den Sprung
    if (++p.zielt <= WURF_TIPP) return p.ziel = zielOrt(i), false;
    ringSchieben(i, e, wurfWeite(i));
    return false;
}
// Computerfreund: schiebt wie ein Mensch und lässt los, wenn der Ring sitzt. Je nach Können liegt er etwas daneben
bool Welt::ringComputer(int i, float koennen, V2 wohin, Eingabe& e) const {
    const auto& p = sp[i];
    const uint32_t h = (uint32_t(takt / 70) * 73856093u ^ uint32_t(i + 1) * 83492791u) * 2654435761u;
    const float a = float(h >> 8 & 1023) * .00614f, weit = wurfWeite(i), daneben = (.25f + 3.f * std::max(0.f, 1 - koennen)) * float(h >> 20 & 255) / 255;
    V2 soll = wohin + V2{sinus(a), kosinus(a)} * daneben;
    if (const V2 d = soll - p.pos; laenge(d) > weit) soll = p.pos + norm(d) * weit;
    e.weg = e.ziel = {};
    const bool finn = p.z == SZ::Wurf, an = finn || ringAn(i);
    bool los = false;
    if (an) {
        const V2 d = soll - p.ziel;
        const int schon = finn ? p.t : p.zielt;
        los = laenge(d) < .3f || schon > 80;
        if (!los) e.weg = norm(d) * std::clamp(std::sqrt(laenge(d) / (RING_TEMPO * DT)) * .5f, .3f, 1.f);
    }
    (finn ? e.abwehr : e.angriff) = finn ? !los : p.zielt > 0 ? !los : p.zielt == 0 && !p.vorher.angriff;
    return true;
}
// Beide Hände voll: nur laufen, springen, werfen, abstellen. Beim Zielen auch wegrollen
void Welt::lastHeld(int i, Eingabe& e, bool& neuA, bool neuY, bool weicht) {
    auto& p = sp[i];
    p.lastT++;
    if (p.z == SZ::Getroffen || p.z == SZ::Blase || p.kraft == Kr::Riese || (spiel.art != SA::Keins && kampf >= 0)) return lastFaellt(i);
    const bool zielte = p.zielt > 0;
    if (zielen(i, e, neuA, e.angriff, weicht)) {
        auto f = std::find_if(lf.begin(), lf.end(), [](auto& q) { return !q.lebt; });
        if (f != lf.end()) {
            const V2 nach = p.ziel;
            if (laenge(nach - p.pos) > .2f) p.blick = norm(nach - p.pos);
            *f = Last{true, p.last, i, 0, 14 + int(laenge(nach - p.pos) * 3), p.pos + p.blick * std::min(.4f, laenge(nach - p.pos)), nach, p.y, p.wunder()};
            melde(EA::Geworfen, p.pos, float(i), El::Kein, {float(dinge[p.last].nr), 0});
            p.last = -1, p.lastT = 0;
            p.abwehrPause = std::max(p.abwehrPause, 8), p.sprungPause = std::max(p.sprungPause, 8);
        }
    } else if (neuY && !zielte && p.lastT > 10 && p.z == SZ::Frei && blaseBei(i) < 0 && dingBei(i) < 0) {  // abstellen, wo Platz ist
        V2 o = p.pos + p.blick * .95f;
        const V2 soll = o;
        imFeld(o, .45f);
        if (laenge(o - soll) < .1f && laenge(o - p.pos) > .6f && p.y < .1f) {
            auto& d = dinge[p.last];
            d.pos = o, d.fertig = false, d.wer = -1, d.t = 0;
            melde(EA::Abgestellt, o, float(i), El::Kein, {float(d.nr), 0});
            p.last = -1, p.lastT = 0;
        }
    }
    neuA = e.angriff = false;
}
void Welt::lastTakt() {
    for (auto& f : lf) {
        if (!f.lebt) continue;
        f.t++;
        auto& d = dinge[f.ding];
        d.pos = f.wo();
        if (f.t > 3 && ruFrisst(f.ding, f.wer, d.pos)) {
            f.lebt = false;
            continue;
        }
        bool knallt = f.t >= f.dauer;
        if (f.t > 3)
            for (auto& g : ge)
                knallt |= g.lebt && g.z != GZ::Entsteht && !g.flach && !steht(g.art) && g.art != Art::Ball && f.hoehe() < (f.flach() ? 1.9f : 1.2f + 1.5f * g.dick) && abstand(g, d.pos) < .5f;
        for (int k = 0; k < MAX_PFAEHLE && f.t > 3; k++) knallt |= pf[k].lebt && f.hoehe() < 1.9f && laenge(pf[k].pos - d.pos) < .6f;
        if (!knallt) continue;
        f.lebt = false;
        const V2 dort = d.pos;
        imFeld(d.pos, .3f);
        const V2 o = f.punkt ? dort : d.pos;
        const int nr = d.nr;
        bruchTreffer(f.ding, f.wer);
        melde(EA::LastKracht, o, w.k.last_radius, El::Kein, {float(nr), 0});
        const float st = staerke(w.k, nr);
        int zahl = 0;
        for (int g = 0; g < MAX_GEGNER; g++) {
            if (!ge[g].lebt || ge[g].z == GZ::Entsteht || ge[g].flach || abstand(ge[g], o) > w.k.last_radius + .3f) continue;
            zahl += !steht(ge[g].art);
            schadeGegner(g, int(st), ge[g].pos - o, 8, f.wer, Ha::Knall);
            if (ge[g].lebt && !steht(ge[g].art)) betaeube(g, int(w.k.last_betaeubt * (schwer(ge[g].art) ? .5f : 1.f)));
        }
        if (zahl) gutschrift(f.wer, 1);
        pfaehleTreffen(o, w.k.last_radius, f.wer);
    }
}
}  // namespace sim
