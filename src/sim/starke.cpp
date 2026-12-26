// Die Großen der Arena: Troll, Magier, Bogenschütze, Kesselhexe und Schatzkobold. Jeder stellt eine andere Frage, siehe docs/GEGNER.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
static V2 wendet(V2 von, V2 nach, float hoechstens) {
    float a = std::atan2(von.x, von.z), d = std::remainder(std::atan2(nach.x, nach.z) - a, 6.28319f);
    a += std::clamp(d, -hoechstens, hoechstens);
    return {std::sin(a), std::cos(a)};
}
// Bester Weg fort von allen Helden, ohne in einer Ecke zu landen
V2 Welt::fluchtweg(const Gegner& g) const {
    const V2 m = feldMitte(), h = feldHalb();
    V2 best = g.blick;
    float wert = -1e9f;
    for (int k = 0; k < 12; k++) {
        const V2 r{std::sin(k * .5236f), std::cos(k * .5236f)}, q = g.pos + r * 2.6f;
        float nah = 8;
        for (auto& p : sp)
            if (p.aktiv && p.z != SZ::Blase) nah = std::min(nah, std::min(laenge(p.pos - q), laenge(p.pos - (g.pos + r)) + .5f));
        const float rand = std::min(h.x - std::fabs(q.x - m.x), h.z - std::fabs(q.z - m.z));
        const float s = nah + 1.6f * std::min(rand, 2.5f) + .8f * punkt(r, g.blick);
        if (s > wert) wert = s, best = r;
    }
    return best;
}
// ---- Troll: haut mit der Keule zu, sie bleibt stecken. Lässt man ihn in Ruhe, nascht er Kekse und wird wieder munter
void Welt::troll(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 d = norm(sp[ziel].pos - g.pos);
    g.blick = wendet(g.blick, d, .04f);
    if (takt - g.trefferTakt > 260 && g.t > 100 && g.leben * 5 < g.maxLeben * 4 && weit > 3 && g.praller < 3) {
        g.z = GZ::Pause, g.t = 0, g.dauer = 130, g.zahl = 2, g.praller++;
        melde(EA::TrollNascht, g.pos, float(g.dauer));
        return;
    }
    if (weit < a.reichweite && punkt(d, g.blick) > .75f && darfAngreifen()) {
        const bool rund = g.hilfe++ % 3 == 2;
        g.z = GZ::Ansage, g.t = 0, g.zahl = rund;
        g.dauer = std::max(rund ? 64 : 50, ansagezeit(rund ? a.ansage * 5 / 4 : a.ansage));
        g.nach = rund ? g.pos : g.pos + g.blick * 2.1f;
        gefahr(GF::Kreis, g.nach, g.nach, rund ? TROLL_RUND : TROLL_HAUT, 0, g.dauer, 1, a.schaden, i);
        return;
    }
    if (g.t % 30 == 0) melde(EA::GolemTritt, g.pos);
    if (weit > 1.7f) g.pos = g.pos + g.blick * (lauftempo(g) * DT);
}
// ---- Magier: zaubert sich weg und stellt Trugbilder auf. Nur der echte kann etwas
int Welt::trugbilder(int i) const {
    int n = 0;
    for (auto& g : ge) n += g.lebt && g.trug && g.quelle == i;
    return n;
}
void Welt::trugWeg(int i) {
    for (auto& g : ge)
        if (g.lebt && g.trug && g.quelle == i) g.lebt = false, melde(EA::TrugPlatzt, g.pos);
}
void Welt::magusSpringt(int i) {
    const V2 m = feldMitte(), h = feldHalb();
    const float w0 = zufall.f(0, 6.283f);
    const int echt = int(zufall.n() % 3);
    auto ort = [&](int k) {
        const float a0 = w0 + 2.0944f * float(k);
        return m + V2{std::cos(a0) * h.x * .62f, std::sin(a0) * h.z * .62f};
    };
    int da = trugbilder(i);
    if (!da && ge[i].frist % 2 == 0)
        for (int k = 0; k < 2; k++) {
            const int t = erzeuge(Art::Magus, ge[i].pos);
            if (t < 0) break;
            auto& q = ge[size_t(t)];
            q.trug = q.matt = true, q.quelle = i, q.z = GZ::Laeuft, q.leben = q.maxLeben = 1, q.gross = ge[i].gross, q.mal = ge[i].mal, da++;
        }
    melde(EA::MagusWeg, ge[i].pos);
    int k = echt;
    for (int n = 0; n < MAX_GEGNER; n++) {
        auto& g = ge[n];
        if (n != i && !(g.lebt && g.trug && g.quelle == i)) continue;
        if (n != i) k = k == 2 ? 0 : k + 1;
        g.pos = ort(n == i ? echt : k), imFeld(g.pos, .8f);
        g.z = GZ::Laeuft, g.t = 2;
        g.blick = norm(m - g.pos);
        melde(EA::MagusDa, g.pos, float(n));
    }
}
void Welt::magus(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 d = norm(sp[ziel].pos - g.pos);
    g.blick = wendet(g.blick, d, .09f);
    if (g.trug) {
        if (g.quelle < 0 || !ge[g.quelle].lebt || ge[g.quelle].art != Art::Magus) g.lebt = false, melde(EA::TrugPlatzt, g.pos);
        return;
    }
    if (g.t == 1 && g.frist++ > 0) return magusSpringt(i);
    if (g.t < 55 || !darfAngreifen()) {
        if (weit < 4) g.pos = g.pos - d * (lauftempo(g) * DT);
        return;
    }
    g.z = GZ::Ansage, g.t = 0, g.zahl = 1 - g.zahl, g.dauer = std::max(58, ansagezeit(a.ansage));
    if (!g.zahl) {  // Sterne fallen auf die Helden und irgendwo daneben
        const V2 m = feldMitte(), h = feldHalb();
        for (auto& p : sp)
            if (p.aktiv && p.z != SZ::Blase)
                if (auto* f = gefahr(GF::Kreis, p.pos, p.pos, MAGUS_KREIS, 0, g.dauer, 1, a.schaden, i)) f->stern = true;
        for (int k = 0; k < 2 + int(stufe); k++) {
            V2 q = k % 2 ? sp[ziel].pos + V2{zufall.f(-3.5f, 3.5f), zufall.f(-3, 3)} : m + V2{zufall.f(-.8f, .8f) * h.x, zufall.f(-.8f, .8f) * h.z};
            imFeld(q, .5f);
            if (auto* f = gefahr(GF::Kreis, q, q, MAGUS_KREIS, 0, g.dauer, 1, a.schaden, i)) f->stern = true;
        }
    }
    melde(EA::MagusZaubert, g.pos, float(g.zahl));
    for (auto& q : ge)  // die Trugbilder machen alles nach
        if (q.lebt && q.trug && q.quelle == i) q.z = GZ::Ansage, q.t = 0, q.dauer = g.dauer, q.zahl = g.zahl;
}
// ---- Bogenschütze: der lange Pfeil trifft jeden auf der Linie, auch seine eigenen Leute
void Welt::schuetz1(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 d = norm(sp[ziel].pos - g.pos);
    g.blick = wendet(g.blick, d, .09f);
    if (g.t > 40 && weit < a.reichweite && darfAngreifen()) {
        g.z = GZ::Ansage, g.t = 0, g.zahl = g.hilfe++ % 3 == 2, g.jagt = ziel;
        g.dauer = g.zahl ? 46 : std::max(68, ansagezeit(a.ansage));
        if (!g.zahl) gefahr(GF::Bahn, g.pos, g.pos + g.blick * STRICH_WEIT, 1, STRICH_BREIT, g.dauer, 1, a.schaden, i);
        melde(EA::SchuetzSpannt, g.pos, float(g.zahl));
        return;
    }
    const V2 r = weit < 5.5f ? fluchtweg(g) : weit > 10 ? d : V2{d.z, -d.x} * (std::sin(float(g.t) * .02f + float(i)) > 0 ? 1.f : -1.f);
    g.pos = g.pos + r * (lauftempo(g) * (weit < 5.5f ? 1.f : .6f) * DT);
}
bool Welt::schuetzZielt(int i) {
    auto& g = ge[i];
    if (!g.zahl && g.t < g.dauer - STRICH_FEST && g.jagt >= 0) {  // danach steht die Linie fest
        g.blick = wendet(g.blick, norm(sp[g.jagt].pos - g.pos), .045f);
        for (auto& f : gf)
            if (f.lebt && f.von == i) f.pos = g.pos, f.nach = g.pos + g.blick * STRICH_WEIT;
    }
    if (g.t < g.dauer) return true;
    if (g.zahl) {  // Pfeilregen
        int n = 0;
        auto faellt = [&](V2 q) {
            imFeld(q, .5f);
            const int an = std::max(56, ansagezeit(70)) + 7 * n++;
            gefahr(GF::Kreis, q, q, 1.1f, 0, an, 1, 1, -1);
            melde(EA::SchuetzRegen, g.pos, float(an), El::Kein, q);
        };
        for (auto& p : sp)
            if (p.aktiv && p.z != SZ::Blase) {
                faellt(p.pos);
                for (int k = 0; k < 1 + int(stufe); k++) faellt(p.pos + V2{zufall.f(-2.8f, 2.8f), zufall.f(-2.4f, 2.4f)});
            }
    } else {
        const V2 ende = g.pos + g.blick * STRICH_WEIT;
        melde(EA::SchuetzSchuss, g.pos, 0, El::Kein, ende);
        for (int k = 0; k < MAX_GEGNER; k++) {
            auto& o = ge[k];
            if (k == i || !o.lebt || o.trug || steht(o.art) || int(o.art) >= ARTEN || o.flach || o.z == GZ::Entsteht) continue;
            const V2 v = o.pos - g.pos;
            const float laengs = punkt(v, g.blick);
            if (laengs < 0 || laengs > STRICH_WEIT || laenge(v - g.blick * laengs) > STRICH_BREIT + .45f + o.dick) continue;
            melde(EA::SchuetzOha, o.pos, float(k));
            schadeGegner(k, 3 + o.maxLeben / 3, g.blick, 9, still(g.jagt), Ha::Knall);
            if (o.lebt) betaeube(k, 60);
        }
    }
    g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[int(g.art)].pause;
    return true;
}
// ---- Kesselhexe: solange ihr Kessel steht, hüpfen Schleime heraus
int Welt::kesselVon(int i) const {
    const int k = ge[size_t(i)].quelle;
    return k >= 0 && ge[size_t(k)].lebt && ge[size_t(k)].art == Art::Kessel && ge[size_t(k)].quelle == i ? k : -1;
}
void Welt::hexe1(int i, int ziel, float weit) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    const V2 d = norm(sp[ziel].pos - g.pos);
    g.blick = wendet(g.blick, d, .1f);
    const int k = kesselVon(i);
    if (k < 0 && takt > g.hakenRuhe) {
        g.z = GZ::Ansage, g.t = 0, g.zahl = 0, g.dauer = 60;
        melde(EA::HexeStellt, g.pos);
        return;
    }
    if (weit < a.reichweite && g.t > 90 && darfAngreifen()) {
        g.z = GZ::Ansage, g.t = 0, g.zahl = 1, g.jagt = ziel, g.dauer = std::max(32, ansagezeit(a.ansage));
        return;
    }
    if (k >= 0) {  // versteckt sich hinter ihm
        V2 dort = ge[size_t(k)].pos + norm(ge[size_t(k)].pos - sp[ziel].pos) * 2.1f;
        imFeld(dort, .6f);
        if (const V2 v = dort - g.pos; laenge(v) > .3f) g.pos = g.pos + norm(v) * (lauftempo(g) * DT);
    } else if (weit < 5)
        g.pos = g.pos + fluchtweg(g) * (lauftempo(g) * DT);
}
bool Welt::hexeZaubert(int i) {
    auto& g = ge[i];
    if (g.t < g.dauer) return true;
    if (!g.zahl) {
        const int k = erzeuge(Art::Kessel, g.pos + g.blick * 1.6f);
        if (k >= 0) ge[size_t(k)].quelle = i, g.quelle = k, melde(EA::KesselDa, ge[size_t(k)].pos);
        g.hakenRuhe = takt + 600;
    } else if (g.jagt >= 0) {
        const int an = std::max(50, ansagezeit(66));
        const V2 q = sp[g.jagt].pos;
        gefahr(GF::Kreis, q, q, HEXE_KLECKS, 0, an, 1, w.gegner[int(g.art)].schaden, -1);
        melde(EA::HexeWirft, g.pos, float(an), El::Kein, q);
    }
    g.z = GZ::Pause, g.t = 0, g.dauer = w.gegner[int(g.art)].pause;
    return true;
}
void Welt::kesselTakt(int i) {
    auto& g = ge[i];
    g.schub = {};
    if (g.z != GZ::Laeuft) {
        if (g.t > (g.z == GZ::Entsteht ? 45 : g.dauer)) g.z = GZ::Laeuft, g.t = 0;
        return;
    }
    if (g.eis > 0) return;
    const int voll = KESSEL_KOCHT[int(stufe)];
    if (g.t == voll - 50) melde(EA::KesselBrodelt, g.pos);
    if (g.t < voll) return;
    g.t = 0;
    int eigene = 0;
    for (auto& q : ge) eigene += q.lebt && q.art == Art::Schleim && q.quelle == i;
    if (eigene >= 2 + spielerzahl() || gegnerzahl() > 16) return;
    const float w0 = zufall.f(0, 6.283f);
    if (const int k = erzeuge(Art::Schleim, g.pos + V2{std::cos(w0), std::sin(w0)} * 1.7f); k >= 0) {
        ge[size_t(k)].matt = true, ge[size_t(k)].quelle = i;
        melde(EA::KesselSpuckt, g.pos, 0, El::Kein, ge[size_t(k)].pos);
    }
}
// ---- Schatzkobold: tut niemandem etwas und rennt mit seinem Sack davon. Alle paar Schritte muss er verschnaufen
void Welt::schatz1(int i, float weit) {
    auto& g = ge[i];
    if (++g.frist > SCHATZ_BLEIBT) {
        g.z = GZ::Ansage, g.t = 0, g.dauer = 100;
        melde(EA::SchatzGraebt, g.pos);
        return;
    }
    if (g.t > 170) {
        g.z = GZ::Pause, g.t = 0, g.dauer = 55;
        melde(EA::SchatzPuste, g.pos);
        return;
    }
    if (g.t % 8 == 1) g.nach = fluchtweg(g);
    g.blick = wendet(g.blick, g.nach, .13f);
    g.pos = g.pos + g.blick * (lauftempo(g) * (weit < 5 ? 1.f : .6f) * DT);
}
// Was die Großen in jedem Takt tun, egal in welchem Zustand. Wahr: sonst ist nichts mehr zu tun
bool Welt::starkTakt(int i) {
    auto& g = ge[i];
    if (g.art == Art::Kessel) return kesselTakt(i), true;
    if (g.art == Art::Troll && nascht(g) && g.t >= g.dauer) {
        g.leben = std::min(g.maxLeben, g.leben + g.maxLeben * 3 / 10);
        g.z = GZ::Laeuft, g.t = 0, g.zahl = 0, g.trefferTakt = takt;
        melde(EA::TrollSatt, g.pos);
    }
    return false;
}
// Während der Ansage. Wahr: erledigt
bool Welt::starkSagtAn(int i) {
    auto& g = ge[i];
    const auto& a = w.gegner[int(g.art)];
    switch (g.art) {
        case Art::Troll:
            if (g.t < g.dauer) return true;
            melde(EA::TrollHaut, g.nach, float(g.zahl));
            g.z = GZ::Pause, g.t = 0, g.dauer = g.zahl ? a.pause * 2 / 3 : a.pause;
            return true;
        case Art::Magus:
            if (g.t < g.dauer) return true;
            if (!g.trug && g.zahl) {
                const int n = stufe == Stufe::Leicht ? 1 : 2;
                const float v = stufe == Stufe::Leicht ? 3.2f : 4.6f, w0 = std::atan2(g.blick.x, g.blick.z);
                for (int k = -n; k <= n; k++) {
                    const V2 r{std::sin(w0 + .3f * float(k)), std::cos(w0 + .3f * float(k))};
                    schiesse(GA::Feind, g.pos + r * .8f, r * v, k ? 150 : 210, a.schaden, i, 0);
                }
                for (auto& s : gs)  // die mittlere ist golden, die schlägt man zurück
                    if (s.lebt && s.art == GA::Feind && s.ttl == 210 && s.besitzer == i) s.gold = true;
                melde(EA::GoldKugel, g.pos);
            }
            melde(g.trug ? EA::MagusKonfetti : EA::MagusWirkt, g.pos, float(g.zahl));
            g.z = GZ::Pause, g.t = 0, g.dauer = a.pause + (g.trug ? 30 : 0);
            return true;
        case Art::Schuetz: return schuetzZielt(i);
        case Art::Hexe: return hexeZaubert(i);
        case Art::Schatz:
            if (g.t >= g.dauer) g.lebt = false, melde(EA::SchatzWeg, g.pos);
            return true;
        default: return false;
    }
}
// Ein Treffer kommt an. Wahr: er ist damit erledigt
bool Welt::starkGetroffen(int i, int held, Ha art) {
    auto& g = ge[i];
    if (g.trug) {
        g.lebt = false;
        gutschrift(held, 2), melde(EA::TrugPlatzt, g.pos, 1);
        return true;
    }
    if (art == Ha::Neben) return false;
    g.trefferTakt = takt;
    if (g.art == Art::Magus) trugWeg(i);  // jetzt wissen alle, welcher der echte ist
    if (g.art == Art::Troll && nascht(g)) {  // vor Schreck fällt ihm der Keks herunter
        g.zahl = 0, g.t = 0, g.dauer = 70;
        lege(g.pos + g.blick * 1.6f, false);
        melde(EA::TrollKeks, g.pos);
    }
    if (g.art == Art::Schatz && g.blitz <= 0 && held >= 0 && ++g.hilfe % 2 == 0 && g.hilfe <= 8) {
        lege(g.pos, false, g.hilfe % 4 ? Fund::Stern : Fund::Herz);
        melde(EA::SchatzVerliert, g.pos);
    }
    return false;
}
void Welt::starkFort(int i, int held) {  // er ist besiegt: was bleibt übrig?
    const Gegner g = ge[i];
    if (g.art == Art::Magus) trugWeg(i);
    if (g.art == Art::Hexe)
        if (const int k = kesselVon(i); k >= 0) geschafft(k, held);
    if (g.art == Art::Kessel) {
        melde(EA::KesselUm, g.pos);
        lege(g.pos, false, Fund::Herz);
        if (g.quelle >= 0 && ge[size_t(g.quelle)].lebt && ge[size_t(g.quelle)].art == Art::Hexe) {
            auto& h = ge[size_t(g.quelle)];
            h.hakenRuhe = takt + 720;
            betaeube(g.quelle, 160);
        }
    }
    if (g.art == Art::Schatz) {
        static constexpr It BEUTE[4] = {It::Herztrank, It::Heilwolke, It::Stinkbombe, It::Nebelkugel};
        melde(EA::SchatzGefangen, g.pos, float(held));
        lege(g.pos + V2{0, 1.1f}, false, Fund::Item, BEUTE[zufall.n() % 4]);
        lege(g.pos + V2{-1.1f, -.3f}, false, Fund::Herz), lege(g.pos + V2{1.1f, -.3f}, false, Fund::Stern);
    }
}
}  // namespace sim
