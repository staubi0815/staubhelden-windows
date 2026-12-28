// 4-4 „Teller fangen": Die Helden sind winzig und stehen auf der langen Tafel, hinten ragt der Küchenmeister auf und wirft Teller. Ein
// Ring zeigt, wo der nächste landet. Wer darin steht, fängt ihn auf dem Kopf, höchstens drei, und bringt sie zum Stapel, dort hüpfen sie
// von selbst hinüber. Riesenteller (goldener Ring) brauchen zwei, vor heißen Kartoffeln (roter Ring) läuft man weg. In der dritten Runde
// rutscht das Tischtuch mit dem Stapel, zum Schluss kommt die Torte: alle in den Ring. Weh tut hier nichts
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
constexpr int FLIEGT[STUFEN] = {170, 130, 108, 92}, KOMMT[STUFEN] = {120, 88, 72, 60}, FERTIG = 200, PAUSE = 130, HOLTAUS = 34;
constexpr float RING[STUFEN] = {1.7f, 1.4f, 1.2f, 1.05f};
constexpr int DARF[STUFEN] = {0, 9, 7, 5};  // so viele Scherben je Runde, auf Leicht egal
constexpr float STAPEL_NAH = 2.1f;
bool Welt::teLaeuft() const { return spiel.art == SA::Teller && kampf >= 0 && !gewonnen; }
V2 Welt::teStapel() const { return feldMitte() + teller.stapel; }
void Welt::teRand(V2& p, float r) const {
    if (!teLaeuft()) return;
    const V2 d = p - teStapel();
    if (const float l = laenge(d); l < .9f + r) p = teStapel() + (l > .01f ? norm(d) : V2{0, 1}) * (.9f + r);
}
int Welt::teWach() const {
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) n += sp[i].aktiv && teller.steht[size_t(i)] < 20 * TAKT;
    return std::max(1, n);
}
void Welt::teStarten() {
    teller = Teller{};
    spiel.runde = std::min(haltepunkt, 2) + 1;
    teRunde();
}
void Welt::teRunde() {
    auto& s = teller;
    const int n = teWach(), r = spiel.runde;  // wer nur zuschaut, macht es den anderen nicht schwerer
    s.wurf.clear(), s.traegt.fill(0), s.heiss.fill(0);
    s.hat = s.geworfen = s.scherben = s.t = s.letzt = 0, s.kommt = 50, s.holtAus = 0, s.stapel = {0, 2.6f};
    s.soll = (r == 1 ? 6 : r == 2 ? 8 : 9) + (n - 1) * (r == 1 ? 3 : 4);
    s.darf = DARF[int(stufe)] ? DARF[int(stufe)] + 2 * n + 3 * std::min(s.versuch, 4) : 0;
}
void Welt::teWirft() {  // wohin? Nicht auf den Stapel und nicht dorthin, wo gleich schon einer landet
    auto& s = teller;
    const int st = int(stufe), n = spielerzahl(), r = spiel.runde;
    const float ruhiger = 1 + .15f * float(std::min(s.versuch, 4)) + (helfer ? .2f : 0);
    TeWurf q;
    const uint32_t wuerfel = zufall.n() % 100;
    const bool viel = std::any_of(s.wurf.begin(), s.wurf.end(), [](auto& w_) { return w_.art > 0; });
    if (s.hat >= s.soll)
        q.art = 3;
    else if (s.geworfen > 2 && !viel)
        q.art = r > 1 && wuerfel < 20 ? 1 : wuerfel > 82 ? 2 : 0;
    q.r = (q.art == 3 ? 2.5f : q.art == 1 ? 2.f : q.art == 2 ? 1.6f : RING[st]) * std::min(1.35f, .5f + .5f * ruhiger);
    q.dauer = int(float(FLIEGT[st]) * ruhiger * (q.art == 3 ? 2.1f : q.art == 1 ? 1.6f : 1.f) * (n == 1 ? 1.1f : 1.f));
    q.von = {sinus(float(s.t) * .013f) * 4, -8.5f};
    float best = -1;
    for (int k = 0; k < 8; k++) {
        const V2 o{zufall.f(-1, 1) * (TE_LANG / 2 - 2.2f), zufall.f(-TE_QUER / 2 + 2.4f, TE_QUER / 2 - 1.8f)};
        float frei = std::min(6.f, laenge(o - s.stapel) - q.r - .6f);
        for (auto& w_ : s.wurf) frei = std::min(frei, laenge(o - w_.nach) - 1);
        if (frei > best) best = frei, q.nach = o;
        if (frei > 2) break;
    }
    if (q.art == 3) q.nach = {s.stapel.x > 0 ? -4.5f : 4.5f, .5f};
    if (q.art == 2)  // Kartoffeln zielen auf jemanden, sonst merkt sie keiner
        for (int k = 0, i = int(zufall.n() % 4); k < MAX_SPIELER; k++, i = (i + 1) % MAX_SPIELER)
            if (sp[i].aktiv) {
                const V2 o = sp[i].pos - feldMitte();
                if (laenge(o - s.stapel) > 3) q.nach = {std::clamp(o.x, -8.f, 8.f), std::clamp(o.z, -4.f, 4.6f)};
                break;
            }
    s.geworfen++, s.wurf.push_back(q);
    melde(EA::TeWirft, feldMitte() + q.von, float(q.dauer), El::Kein, {float(q.art), 0});
}
void Welt::teLandet(TeWurf& q) {
    auto& s = teller;
    const V2 o = feldMitte() + q.nach;
    std::vector<int> da;
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv && sp[i].z != SZ::Blase && laenge(sp[i].pos - o) < q.r + .35f) da.push_back(i);
    std::stable_sort(da.begin(), da.end(), [&](int a, int b) { return laenge(sp[a].pos - o) < laenge(sp[b].pos - o); });
    if (q.art == 2) {  // heiß! Alle hüpfen und lassen einen Teller fallen
        for (int i : da) {
            sp[i].schub = norm(sp[i].pos - o + V2{0, .01f}) * 8, s.heiss[size_t(i)] = 70;
            if (s.traegt[size_t(i)] > 0) s.traegt[size_t(i)]--, s.scherben++;
        }
        melde(EA::TeHeiss, o, float(da.size()));
        return;
    }
    if (q.art == 3) {
        int fehlen = 0;  // wer sich seit Langem nicht rührt, hält die anderen nicht auf
        for (int i = 0; i < MAX_SPIELER; i++)
            fehlen += sp[i].aktiv && s.steht[size_t(i)] < 8 * TAKT && std::find(da.begin(), da.end(), i) == da.end();
        if (!da.empty() && !fehlen) {
            s.fertig = 1, s.torte = q.nach;
            for (int i : da) gutschrift(i, 10);
            melde(EA::TeFertig, o);
        } else
            s.versuch += mitgemacht(), s.kommt = 60, melde(EA::TeScherben, o, 0, El::Kein, {3, float(da.size())});
        return;
    }
    if (q.art == 1) {
        const int braucht = std::min(2, teWach());
        if (int(da.size()) < braucht) {
            s.scherben += 2, melde(EA::TeScherben, o, 0, El::Kein, {1, float(da.size())});
            return;
        }
        s.hat += 3;  // den tragen sie nicht, der rollt von selbst zum Stapel
        for (int k = 0; k < braucht; k++) gutschrift(da[size_t(k)], 4);
        melde(EA::TeFaengt, o, float(da[0]), El::Kein, {1, 0});
        melde(EA::TeStapelt, teStapel(), float(da[0]), El::Kein, {float(s.hat), 0});
        return;
    }
    for (int i : da)
        if (s.traegt[size_t(i)] < TE_VOLL && !s.heiss[size_t(i)]) {
            s.traegt[size_t(i)]++, s.seit[size_t(i)] = 0;
            gutschrift(i, 2);
            melde(EA::TeFaengt, sp[i].pos, float(i), El::Kein, {0, float(s.traegt[size_t(i)])});
            return;
        }
    if (!da.empty()) melde(EA::TeVoll, sp[da[0]].pos, float(da[0]), El::Kein, {s.traegt[size_t(da[0])] < TE_VOLL ? 1.f : 0.f, 0});  // 1: Er pustet noch auf seine Finger
    s.scherben++;
    melde(EA::TeScherben, o, 0, El::Kein, {0, float(da.size())});
}
bool Welt::teSpiel() {
    auto& s = teller;
    const int st = int(stufe), n = spielerzahl();
    s.t++;
    for (int i = 0; i < MAX_SPIELER; i++) s.heiss[size_t(i)] = std::max(0, s.heiss[size_t(i)] - 1), s.seit[size_t(i)]++, s.steht[size_t(i)] = sp[i].laeuft ? 0 : s.steht[size_t(i)] + 1;
    if (s.fertig) {
        if (++s.fertig < FERTIG) return true;
        if (letzteRunde(3)) return false;
        s.fertig = 0, s.wurf.clear(), haltepunkt = spiel.runde++, s.pause = PAUSE;  // auf Zeit: Die nächste Riesentorte kommt bestimmt
        return true;
    }
    if (s.pause > 0) {
        if (--s.pause == 0) teRunde(), melde(EA::TeRunde, feldMitte(), float(spiel.runde));
        return true;
    }
    if (spiel.runde == 3) s.stapel = {5.5f * sinus(float(s.t) * .0055f), 2.6f};
    for (size_t k = 0; k < s.wurf.size(); k++)
        if (++s.wurf[k].t >= s.wurf[k].dauer) {
            TeWurf q = s.wurf[k];
            s.wurf.erase(s.wurf.begin() + int(k)), k--;
            teLandet(q);
            if (s.fertig) return s.wurf.clear(), true;
        }
    for (int i = 0; i < MAX_SPIELER; i++) {  // am Stapel hüpfen die Teller von selbst hinüber, einer nach dem anderen
        if (!sp[i].aktiv || sp[i].z == SZ::Blase || !s.traegt[size_t(i)] || s.seit[size_t(i)] < 9 || laenge(sp[i].pos - teStapel()) > STAPEL_NAH) continue;
        s.traegt[size_t(i)]--, s.seit[size_t(i)] = 0, s.hat++;
        gutschrift(i, 1), teamPunkte++;
        melde(EA::TeStapelt, teStapel(), float(i), El::Kein, {float(s.hat), 1});
    }
    const bool genug = s.hat >= s.soll;
    if (genug && spiel.runde < 3) {
        s.wurf.clear(), s.versuch = 0, s.traegt.fill(0);
        haltepunkt = spiel.runde++, s.pause = PAUSE;
        melde(EA::TeLacht, feldMitte(), 1);
        return true;
    }
    if (s.darf && !genug && s.scherben > s.darf) {
        s.versuch += mitgemacht(), spiel.t = 0, teRunde(), s.kommt = 110;
        melde(EA::TeNochmal, feldMitte(), float(s.versuch));
        return true;
    }
    if (genug && !s.letzt) {  // jetzt die Torte
        s.letzt = 1, s.wurf.clear(), s.kommt = 100;
        melde(EA::TeTorte, feldMitte());
    }
    if (--s.kommt == HOLTAUS) s.holtAus = HOLTAUS;
    s.holtAus = std::max(0, s.holtAus - 1);
    if (s.kommt > 0 || int(s.wurf.size()) > (genug ? 0 : n + 1)) return true;
    teWirft();
    const float ruhiger = 1 + .15f * float(std::min(s.versuch, 4));
    s.kommt = genug ? 1 << 20 : int(float(KOMMT[st]) * zufall.f(.8f, 1.2f) * ruhiger * 2.2f / (1.2f + float(n) * .8f));
    return true;
}
// Jeder läuft zum nächsten Ring, den er noch erreicht und der noch keinem gehört. Mit vollen Händen oder ohne Ring zum Stapel
bool Welt::teComputer(int i, float koennen, Eingabe& e) const {
    const auto& p = sp[i];
    const auto& s = teller;
    if (!teLaeuft() || p.z == SZ::Blase || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause) return true;
    const V2 ich = p.pos - feldMitte();
    const float tempo = w.held[int(p.held)].tempo * .92f * DT;
    auto lauf = [&](V2 hin, float reicht) {
        const V2 d = hin - ich, a = s.stapel - ich;
        if (laenge(d) <= reicht) return;
        e.weg = norm(d) * std::min(1.f, .3f + laenge(d));
        const float vorn = punkt(a, norm(d)), quer = norm(d).x * a.z - norm(d).z * a.x;
        if (vorn > 0 && vorn < 2.4f && vorn < laenge(d) && std::fabs(quer) < 1.5f) e.weg = norm(norm(d) + V2{norm(d).z, -norm(d).x} * (quer > 0 ? 1.2f : -1.2f));
    };
    for (auto& q : s.wurf)  // weg von der Kartoffel
        if (q.art == 2 && q.t > int(25 + 30 * (1 - koennen)) && laenge(ich - q.nach) < q.r + .9f) return lauf(ich + norm(ich - q.nach + V2{.01f, 0}) * 3, .1f), true;
    std::vector<int> rest(s.wurf.size());
    for (size_t k = 0; k < rest.size(); k++) rest[k] = s.wurf[k].art == 3 ? 4 : s.wurf[k].art == 2 ? 0 : s.wurf[k].art == 1 ? std::min(2, spielerzahl()) : 1;
    std::array<int, 4> ziel{-1, -1, -1, -1};
    for (int runde = 0; runde < MAX_SPIELER; runde++) {
        float best = 1e9f;
        int wer = -1, wo = -1;
        for (int h = 0; h < MAX_SPIELER; h++) {
            if (!sp[h].aktiv || sp[h].z == SZ::Blase || ziel[size_t(h)] >= 0) continue;
            for (size_t k = 0; k < rest.size(); k++) {
                const auto& q = s.wurf[k];
                if (!rest[k] || (!q.art && s.traegt[size_t(h)] >= TE_VOLL)) continue;
                const float weit = std::max(0.f, laenge(sp[h].pos - feldMitte() - q.nach) - q.r * .6f), zeit = float(q.dauer - q.t);
                if (weit / tempo > zeit + 12) continue;
                if (const float wert = weit * (sp[h].computer || !spieltMit(h) ? 1.f : .45f) + zeit * .02f; wert < best)
                    best = wert, wer = h, wo = int(k);  // ein Mensch in der Nähe geht vor
            }
        }
        if (wer < 0) break;
        ziel[size_t(wer)] = wo, rest[size_t(wo)]--;
    }
    const int z = ziel[size_t(i)];
    if (z >= 0) {
        const auto& q = s.wurf[size_t(z)];
        // Ist noch Zeit, erst schnell abladen
        const float um = laenge(ich - s.stapel) + laenge(s.stapel - q.nach);
        if (s.traegt[size_t(i)] && um / tempo + 30 < float(q.dauer - q.t)) return lauf(s.stapel, STAPEL_NAH - .4f), true;
        const V2 daneben = V2{sinus(float(i) * 2.1f), kosinus(float(i) * 2.1f)} * (q.art ? .9f : (1 - koennen) * .9f);
        return lauf(q.nach + daneben, .25f), true;
    }
    if (s.traegt[size_t(i)]) return lauf(s.stapel, STAPEL_NAH - .4f), true;
    lauf({(float(i) - 1.5f) * 4, -1}, .6f);
    return true;
}
}  // namespace sim
