// Rucksack: sechs Items für Notfälle. Steuerkreuz links und rechts wählt, ZR benutzt. Regeln und Gründe: docs/RUCKSACK.md
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
const char* const ITEM_NAMEN[ITEMS] = {"Herztrank", "Heilwolke", "Nebelkugel", "Stinkbombe", "Helfertier", "Schutztrank"};
constexpr int STICK_LANG = 26;  // halber Controller: Stick so lange eindrücken wählt das nächste

bool Welt::taschenGehen(int i) const {
    return hatTasche(i) && !imDorf() && !gewonnen && !verloren && spiel.art == SA::Keins && !roll.da;
}
bool Welt::versteckt(int i) const {
    for (auto& z : zo)
        if (z.lebt && z.art == ZA::Nebel && laenge(z.pos - sp[i].pos) < z.r) return true;
    return false;
}
// wahr: Es liegt jetzt im Rucksack
bool Welt::itemGeben(int i, It it) {
    auto& p = sp[i];
    if (!hatTasche(i)) return false;
    int& n = p.tasche[int(it)];
    if (n >= ITEM_VOLL[int(it)]) return false;
    if (!p.traegtItem(int(it))) {  // Platz ist, wo nichts eingepackt oder alles verbraucht ist. Sonst wartet eine dritte Sorte in der Truhe der Rüstkammer
        int* frei = nullptr;
        for (int& q : p.mit)
            if (q == -2 && !frei) frei = &q;
        for (int& q : p.mit)
            if (q >= 0 && !p.tasche[size_t(q)] && !frei) frei = &q;
        if (frei) *frei = int(it);
    }
    const bool dabei = p.traegtItem(int(it));
    if (dabei && (p.item == WALPFEIFE || !p.tasche[p.item] || !p.traegtItem(p.item))) p.item = int(it);
    n++;
    melde(EA::ItemDa, p.pos, float(i), El::Kein, {float(int(it)), dabei ? 0.f : 1.f});
    return true;
}
// Häufiges öfter, Volles nie. -1: Alles ist voll
int Welt::itemLos(int i) {
    static const int OFT[ITEMS] = {5, 3, 3, 3, 2, 1};
    int summe = 0;
    for (int k = 0; k < ITEMS; k++) summe += sp[i].tasche[k] < ITEM_VOLL[k] ? OFT[k] : 0;
    if (!summe) return -1;
    int z = int(zufall.n() % uint32_t(summe));
    for (int k = 0; k < ITEMS; k++)
        if (sp[i].tasche[k] < ITEM_VOLL[k] && (z -= OFT[k]) < 0) return k;
    return -1;
}
void Welt::itemFuerAlle() {
    for (int i = 0; i < MAX_SPIELER; i++)
        if (hatTasche(i)) {
            if (int k = itemLos(i); k >= 0)
                itemGeben(i, It(k));
            else
                gutschrift(i, 10);
        }
}
// Leere Plätze werden übersprungen. Die Walpfeife rückt nur von selbst nach, wenn sonst nichts mehr da ist: Sie soll niemand aus Versehen verpusten
void Welt::itemWaehlen(int i, int um, bool selbst) {
    auto& p = sp[i];
    constexpr int N = ITEMS + 1;
    for (int n = 1; n <= 2 * N; n++) {
        const int k = (p.item + um * n + 2 * N * n) % N;
        if (!itemZahl(i, k) || (k == WALPFEIFE ? !selbst && n <= N : !p.traegtItem(k))) continue;
        if (k != p.item) p.item = k, melde(EA::ItemWahl, p.pos, float(i), El::Kein, {float(k), 0});
        return;
    }
}
void Welt::taschenTasten(int i, const Eingabe& e, const Eingabe& v) {
    auto& p = sp[i];
    if (p.itemPause > 0) p.itemPause--;
    if (p.trank > 0) p.trank--, p.schutz = std::max(p.schutz, 2);
    if (!hatTasche(i)) return;
    if (p.zielt <= 0 && p.z != SZ::Wurf && e.kreuz != v.kreuz && (e.kreuz == 1 || e.kreuz == 3)) itemWaehlen(i, e.kreuz == 1 ? 1 : -1, true);
    bool los = e.item && !v.item;
    if (e.stick) {
        if (++p.stickTakte == STICK_LANG) itemWaehlen(i, 1, true);
    } else {
        los |= p.stickTakte > 0 && p.stickTakte < STICK_LANG;
        p.stickTakte = 0;
    }
    if (los && e.item && p.item == int(It::Stinkbombe) && p.tasche[p.item] && p.traegtItem(p.item) && taschenGehen(i) && p.itemPause <= 0 && p.z == SZ::Frei && p.last < 0 &&
        klTraegt(i) < 0 && wiTraegt(i) < 0 && (!ruhig() || bossKampf())) {  // ZR halten: Zielring wie bei allem, was man wirft. Loslassen wirft
        p.itemZielt = true, p.zielt = 1, p.ladung = 0;
        return;
    }
    if (los && !itemBenutzen(i)) melde(EA::ItemNein, p.pos, float(i));
}
bool Welt::itemBenutzen(int i) {
    auto& p = sp[i];
    if (!itemZahl(i, p.item) || (p.item != WALPFEIFE && !p.traegtItem(p.item))) itemWaehlen(i, 1);
    if (!taschenGehen(i) || !itemZahl(i, p.item) || p.itemPause > 0 || p.z == SZ::Blase) return false;
    if (p.item == WALPFEIFE) {
        if (!walPfeifen(i)) return false;
        p.itemPause = int(hart() ? w.k.item_pause_hart : w.k.item_pause);
        itemWaehlen(i, 1);
        for (int k = 0; k < MAX_SPIELER; k++)  // sie ist für alle weg
            if (k != i && sp[size_t(k)].aktiv && sp[size_t(k)].item == WALPFEIFE && !itemZahl(k, WALPFEIFE)) itemWaehlen(k, 1);
        return true;
    }
    if (!p.traegtItem(p.item)) return false;
    const It it = It(p.item);
    const bool kampfDa = !ruhig() || bossKampf();
    int krank = 0;  // so vielen in der Nähe fehlt ein Herz
    for (auto& q : sp) krank += q.aktiv && q.z != SZ::Blase && q.leben < q.maxLeben && laenge(q.pos - p.pos) < w.k.item_wolke + 2;
    auto wolke = [&](ZA art, V2 wo, float r) {
        Zone* n = &zo[0];
        for (auto& z : zo) {
            if (!z.lebt) {
                n = &z;
                break;
            }
            if (z.t > n->t) n = &z;
        }
        *n = Zone{true, art, wo, r, 0, int(w.k.item_zeit), i, 1, El::Kein};
    };
    switch (it) {  // Was gerade nichts nützt, bleibt im Rucksack
        case It::Herztrank:
            if (p.leben >= p.maxLeben) return false;
            heile(i, int(w.k.item_herzen), -1);
            break;
        case It::Heilwolke:
            if (!krank) return false;
            wolke(ZA::Heilwolke, p.pos, w.k.item_wolke);
            break;
        case It::Nebelkugel:
            if (!kampfDa) return false;
            wolke(ZA::Nebel, p.pos, w.k.item_wolke + .3f);
            break;
        case It::Stinkbombe: {
            if (!kampfDa) return false;
            const V2 nach = p.itemZielt ? p.ziel : wurfZieht(lastZiel(i));
            Wurf* frei = nullptr;
            for (auto& f : wu)
                if (!f.lebt) frei = &f;
            if (!frei) return false;
            *frei = Wurf{true, false, false, p.pos, nach, 0, 18 + int(laenge(nach - p.pos) * 2.2f), i};
            frei->stinkt = true;
            break;
        }
        case It::Helfertier: {
            if (!kampfDa) return false;
            auto& h = helfertier[i];
            h = Helfertier{};
            h.t = int(w.k.helfer_zeit), h.pos = h.von = h.nach = p.pos - p.blick * 1.1f;
            imFeld(h.pos, .4f);
            h.von = h.nach = h.pos;
            break;
        }
        case It::Schutztrank:
            if (!kampfDa) return false;
            p.trank = int(w.k.trank_zeit);
            p.fest = 0;
            break;
    }
    if (!schummel.items) p.tasche[p.item]--;
    p.itemPause = int(hart() ? w.k.item_pause_hart : w.k.item_pause);
    melde(EA::Item, p.pos, float(i), El::Kein, {float(int(it)), 0});
    if (!p.tasche[p.item]) itemWaehlen(i, 1);
    return true;
}
void Welt::itemZielen(int i, Eingabe& e, bool weicht) {
    auto& p = sp[i];
    if (p.z != SZ::Frei || !taschenGehen(i)) return void(p.itemZielt = false);  // getroffen: Sie bleibt im Rucksack
    if (zielen(i, e, false, e.item, weicht)) {
        if (!itemBenutzen(i)) melde(EA::ItemNein, p.pos, float(i));
        p.itemZielt = false;
    } else if (p.zielt < 0)
        p.itemZielt = false, p.zielt = 0;
}
void Welt::stinkwolke(V2 wo, int von) {
    for (auto& z : zo)
        if (!z.lebt) {
            z = Zone{true, ZA::Stink, wo, w.k.item_wolke, 0, int(w.k.item_zeit), von, 1, El::Kein};
            break;
        }
    melde(EA::Stinkt, wo, w.k.item_wolke);
}
// Der kleine goldene Schleim hüpft seinem Helden nach und stupst um, wer ihm zu nahe kommt
void Welt::helfertierTakt() {
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& h = helfertier[i];
        if (h.t <= 0) continue;
        h.t--;
        const bool ende = !sp[i].aktiv || gewonnen || spiel.art != SA::Keins || roll.da;
        if (ende || h.t == 0) {
            h.t = 0;
            melde(EA::HelferWeg, h.pos, float(i));
            continue;
        }
        const V2 daheim = sp[i].pos - sp[i].blick * 1.2f;
        if (h.hops > 0) {
            const float a = 1 - --h.hops / float(HELFER_HOPS);
            h.pos = h.von + (h.nach - h.von) * a;
            if (h.hops) continue;
            imFeld(h.pos, .4f);
            h.pause = 12;
            for (int g = 0; g < MAX_GEGNER; g++) {
                auto& o = ge[g];
                if (!o.lebt || steht(o.art) || o.art == Art::Ball || o.art == Art::Wagen || o.z == GZ::Entsteht ||
                    o.z == GZ::Schlaeft || o.flach || abstand(o, h.pos) > 1.1f)
                    continue;
                schadeGegner(g, int(w.k.helfer_schaden), o.pos - h.pos, 5, still(i), Ha::Neben);
                if (o.lebt && !schwer(o.art)) betaeube(g, 40);
                h.pause = int(w.k.helfer_pause);
                melde(EA::HelferStupst, h.pos, float(i));
                break;
            }
            continue;
        }
        if (h.pause > 0) {
            h.pause--;
            continue;
        }
        int z = -1;
        float nah = 1e9f;
        for (int g = 0; g < MAX_GEGNER; g++) {
            auto& o = ge[g];
            if (!o.lebt || steht(o.art) || o.art == Art::Ball || o.art == Art::Wagen || o.z == GZ::Entsteht ||
                o.z == GZ::Schlaeft || o.flach || o.gekickt || laenge(o.pos - sp[i].pos) > 7)
                continue;
            if (abstand(o, h.pos) < nah) nah = abstand(o, h.pos), z = g;
        }
        V2 hin = z >= 0 ? ge[z].pos : daheim;
        if (z < 0 && laenge(hin - h.pos) < 1.2f) continue;
        V2 d = hin - h.pos;
        if (laenge(d) > 16) h.pos = daheim, imFeld(h.pos, .4f), d = {};  // zu weit weg: ist gleich wieder da
        if (laenge(d) < .05f) d = sp[i].blick * .05f;
        h.blick = norm(d);
        h.von = h.pos, h.nach = h.pos + h.blick * std::min(laenge(d), 2.1f);
        imFeld(h.nach, .4f);
        h.hops = HELFER_HOPS;
    }
}
}  // namespace sim
