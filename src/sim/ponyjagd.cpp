// 4-5 „Ponyjagd": Der Knochenritter flieht auf seinem Gaul, die Helden galoppieren hinterher. Möhren machen die Ponys schnell und bringen alle näher heran,
// Hürden (B) und die Fässer, die er nach hinten wirft, kosten Vorsprung. Sind sie dran, wird draufgehauen (A), bis ein Stück Rüstung fliegt. Dann reißt er
// wieder aus. Beim vierten Mal fällt er vom Gaul. Die Bahn ist endlos: Verlieren kann man nicht, es dauert nur länger
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
constexpr float TEMPO[STUFEN] = {7.6f, 8.8f, 9.8f, 10.8f}, HOLT_AUF[STUFEN] = {.5f, .3f, .2f, .12f};  // Meter je Sekunde, auch ohne eine einzige Möhre
constexpr float MOEHREN[STUFEN] = {14, 19, 24, 28}, STOLPERT[STUFEN] = {.9f, 1.3f, 1.7f, 2.1f};     // so viele braucht jeder für die ganze Strecke, so viele Meter kostet ein Stolperer
constexpr float ABSTAND[STUFEN] = {8.6f, 8, 7.8f, 7.6f}, FASS_ROLLT = -2.4f, RUTSCHT = 7.2f, VOR_ZURUECK = 5.4f;
constexpr int HIEBE[STUFEN] = {3, 4, 5, 6}, ANSAGE[STUFEN] = {80, 66, 54, 46}, WURF_ALLE[STUFEN] = {210, 170, 130, 105}, REISST_LOS[STUFEN] = {0, 0, 540, 400}, HIEB_SITZT = 6;
bool Welt::pjLaeuft() const { return spiel.art == SA::Ponyjagd && kampf >= 0 && !gewonnen; }
int Welt::pjReiter() const {  // wer gerade gar nicht mitspielt, macht es den anderen nicht schwerer
    int n = 0;
    for (int i = 0; i < MAX_SPIELER; i++) n += spieltMit(i);
    return std::max(1, n);
}
int Welt::pjSoll() const { return HIEBE[int(stufe)] + 2 * (pjReiter() - 1); }
V2 Welt::pjRitter() const { return feldMitte() + V2{jagd.x + PJ_NAH + jagd.fern, jagd.ritter}; }
int Welt::pjAnsage() const { return ANSAGE[int(stufe)]; }
bool Welt::pjReicht(int i) const {
    const V2 d = pjRitter() - sp[size_t(i)].pos;
    return d.x > -1.4f && d.x < PJ_REICHT && std::fabs(d.z) < 2;
}
void Welt::pjStarten() {
    jagd = Ponyjagd{};
    spiel.runde = std::min(haltepunkt, PJ_RUNDEN - 1) + 1;
    auto& s = jagd;
    int k = 0;
    const int n = spielerzahl();
    for (int i = 0; i < MAX_SPIELER; i++)
        if (sp[i].aktiv) s.r[size_t(i)].z = PJ_OBEN + 1 + (PJ_UNTEN - PJ_OBEN - 2) * (n > 1 ? float(k) / float(n - 1) : .5f), k++;
    s.x = -PJ_RAND, s.ritter = s.hin = (PJ_OBEN + PJ_UNTEN) / 2, s.naechst = 24, s.wurfIn = 3 * TAKT;
}
// Was vor ihnen auf der Bahn liegt. Möhren immer zu dritt hintereinander, damit man eine Spur sieht
void Welt::pjLegen() {
    auto& s = jagd;
    const int n = spielerzahl(), r = spiel.runde;
    const float mitte = (PJ_OBEN + PJ_UNTEN) / 2, halb = (PJ_UNTEN - PJ_OBEN) / 2;
    while (s.naechst < s.fahrt + 30) {
        const float x = s.naechst;
        s.naechst += ABSTAND[int(stufe)], s.nr++;
        const bool huerde = (r == 2 && s.nr % 2 == 0) || (r > 3 && s.nr % 3 == 0);
        if (huerde) {  // über einen Teil der Bahn, zu mehreren über mehr
            const float z = zufall.f(-1, 1) * (halb - PJ_HUERDE);
            s.dinge.push_back({1, {x, mitte + z}});
            if (stufe >= Stufe::Schwer || n > 2) s.dinge.push_back({1, {x, mitte + (z > 0 ? z - 2 * PJ_HUERDE : z + 2 * PJ_HUERDE)}});
            continue;
        }
        const int viele = std::min(3, n);
        float z = mitte + zufall.f(-1, 1) * (halb - .7f);
        for (int k = 0; k < viele; k++) {
            for (int q = 0; q < 3; q++) s.dinge.push_back({0, {x + float(q) * 1.15f, z}});
            z += halb * 2 / float(viele);
            if (z > PJ_UNTEN - .5f) z -= halb * 2 - 1;
        }
    }
    std::erase_if(s.dinge, [&](auto& q) { return q.pos.x < s.fahrt - 24 || (q.weg && q.t > 40); });
}
void Welt::pjHeld(int i, const Eingabe& e, bool neuA, bool neuB) {
    auto& p = sp[i];
    auto& s = jagd;
    auto& r = s.r[size_t(i)];
    const V2 m = feldMitte();
    p.z = SZ::Frei;
    p.schub = p.gleit = {}, p.ladung = 0, p.laeuft = p.rennt = p.stein = p.halten = false;
    p.schutz = 0, p.leben = std::max(p.leben, 1);
    p.y = p.vy = 0;  // wer beim Start gerade sprang, schwebte sonst über dem Pony
    if (spiel.t == 0) {  // aufsteigen
        const V2 da = m + V2{s.x + pjVersatz(i), r.z}, d = da - p.pos;
        p.laeuft = laenge(d) > .15f;
        p.pos = p.laeuft ? p.pos + norm(d) * .13f : da;
        p.blick = p.laeuft ? norm(d) : V2{1, 0};
        return;
    }
    const bool los = s.z > 0;
    const V2 will = !los || r.raus ? V2{-r.x, 0} : V2{e.weg.x * VOR_ZURUECK, e.weg.z * RUTSCHT};
    r.v += (will.z - r.v) * (r.hops >= 0 ? .06f : .16f), r.vx += (will.x - r.vx) * (r.hops >= 0 ? .06f : .16f);
    r.z = std::clamp(r.z + r.v * DT, PJ_OBEN, PJ_UNTEN), r.x = std::clamp(r.x + r.vx * DT, -PJ_VORN, PJ_VORN);
    if (s.z < 3 && std::fabs(r.z - s.ritter) < 1.1f) r.x = std::min(r.x, std::max(-PJ_VORN, PJ_NAH + s.fern - 1.7f - pjVersatz(i)));  // nicht in den Gaul hinein
    r.wackelt = std::max(0, r.wackelt - 1), r.raus = std::max(0, r.raus - 1), r.friss = std::max(0, r.friss - 1);
    if (r.hops >= 0 && ++r.hops > r.dauer()) r.hops = -1, r.zwei = false, melde(EA::PjLandet, p.pos, float(i), El::Kein, {std::exchange(r.drueber, false) ? 1.f : 0.f, 0});
    if (neuB) r.merkt = 18;  // springt sofort. Kurz vor dem Landen ist schon der nächste Sprung gemeint
    if (r.merkt > 0) r.merkt--;
    if (los && r.merkt && r.hops < 0 && !r.wackelt && !r.raus) r.hops = 0, r.merkt = 0, r.zwei = false, melde(EA::PjHuepft, p.pos, float(i));
    else if (neuB && los && r.hops > 3 && !r.zwei && !r.raus && (r.hops < PJ_HOPS / 2 || r.hoch() > .5f))  // in der Luft noch einmal, wie zu Fuß
        r.ab = r.hoch(), r.zwei = true, r.hops = 0, r.merkt = 0, melde(EA::PjHuepft, p.pos, float(i), El::Kein, {1, 0});
    const float hinten = r.raus ? 3.2f * sinus(3.14159f * float(r.raus) / PJ_PLUMPS) : r.wackelt ? 1.1f * float(r.wackelt) / 40 : 0;
    p.pos = m + V2{s.x + pjVersatz(i) + r.x - hinten, r.z};
    p.blick = {1, 0};
    // A haut zu, so oft man will. Es trifft, wer nah genug ist
    if (r.hieb >= 0 && ++r.hieb >= PJ_HIEB) r.hieb = -1;
    if (r.raus) r.hieb = -1;
    else if (neuA && los && r.hieb < 0) r.hieb = 0, melde(EA::PjHieb, p.pos, float(i));
    if (r.hieb == HIEB_SITZT && s.z == 1 && pjReicht(i)) pjTrifft(i);
}
void Welt::pjTrifft(int i) {
    auto& s = jagd;
    s.treffer++, s.autsch = 16;
    const int noch = std::max(0, pjSoll() - s.treffer);
    gutschrift(i, 3);
    melde(EA::PjTrifft, pjRitter(), float(i), El::Kein, {float(noch), 0});
    if (noch) return;
    teamPunkte += 6;
    s.treffer = 0, s.dran = 0, s.wirft = -1, s.wurfIn = 2 * TAKT, s.t = 0;
    melde(EA::PjKracht, pjRitter(), float(spiel.runde));
    if (letzteRunde(PJ_RUNDEN)) {  // vom Gaul geworfen. Sie bremsen dort, wo die Kulisse wieder genau auf den Platz passt
        s.z = 3, s.fertig = 1;
        s.halt = PJ_RAND + PJ_BAHN * std::ceil(std::max(0.f, s.fahrt + 9 - PJ_RAND) / PJ_BAHN);
        for (auto& q : s.dinge) q.weg = q.weg || q.pos.x > s.fahrt + 3;
        for (int k = 0; k < 11; k++) s.dinge.push_back({0, {s.halt + 9 + float(k) * 2.2f, (PJ_OBEN + PJ_UNTEN) / 2 + 2.4f * sinus(float(k) * .6f)}});
        for (int k = 0; k < MAX_SPIELER; k++)
            if (sp[k].aktiv) gutschrift(k, 10);
        melde(EA::PjFertig, pjRitter());
        return;
    }
    s.z = 2, haltepunkt = spiel.runde++;
    std::erase_if(s.dinge, [&](auto& q) { return q.pos.x > s.fahrt + 16; });  // die neue Runde fängt sofort an, nicht erst nach dem, was schon dalag
    s.naechst = std::max(s.fahrt + 17, 24.f), s.nr = 0;
    melde(EA::SpielRunde, feldMitte(), float(spiel.runde));
}
void Welt::pjDinge(float vorher) {
    auto& s = jagd;
    const float kostet = STOLPERT[int(stufe)] / float(pjReiter());
    for (auto& q : s.dinge) {
        const float war = q.pos.x - vorher;
        q.pos.x += q.v * DT;
        if (q.weg) {
            q.t++;
            continue;
        }
        const float jetzt = q.pos.x - s.fahrt;
        for (int i = 0; i < MAX_SPIELER && !q.weg; i++) {
            auto& r = s.r[size_t(i)];
            if (!sp[i].aktiv || r.raus) continue;
            const float x = pjVersatz(i) + r.x, dz = std::fabs(r.z - q.pos.z);
            if (q.art == 0) {
                if (std::fabs(jetzt - x) > 1 || dz > .95f || r.hoch() > 1.5f) continue;
                q.weg = true, q.wer = i, r.friss = 16;
                if (s.z < 3) s.fern = std::max(0.f, s.fern - PJ_FERN / (MOEHREN[int(stufe)] * float(pjReiter())) * (helfer ? 1.3f : 1.f));
                gutschrift(i, 1);
                melde(EA::PjMoehre, pjOrt(q), float(i), El::Kein, {1 - std::min(1.f, s.fern / PJ_FERN), 0});
                continue;
            }
            const float ab = q.art == 1 ? PJ_HUERDE + .15f : PJ_SPUR;
            if (war <= x - r.vx * DT || jetzt > x || dz > ab) continue;  // genau jetzt kommt es unter ihm an
            if (q.art == 1 ? r.zwei ? r.hoch() > .37f : r.hops > 3 && r.hops < PJ_HOPS - 2 : r.hoch() > .6f) {
                r.drueber = true;
                continue;
            }
            q.weg = true;
            if (s.z < 3) s.fern = std::min(PJ_FERN + 1.5f, s.fern + kostet * (q.art == 1 ? 1.f : 1.5f));
            if (q.art == 1) r.wackelt = 40, melde(EA::PjRumpelt, sp[i].pos, float(i), El::Kein, {r.hops >= 0 ? 1.f : 0.f, 0});
            else r.raus = PJ_PLUMPS, r.hops = -1, melde(EA::PjPlumps, sp[i].pos, float(i));
        }
    }
}
bool Welt::pjSpiel() {
    auto& s = jagd;
    const V2 m = feldMitte();
    s.t++, s.autsch = std::max(0, s.autsch - 1);
    if (s.fertig && ++s.fertig > PJ_FERTIG && nurPlatz >= 0) return false;
    for (int i = 0; i < MAX_SPIELER; i++)  // Ponys schubsen sich sanft auseinander
        for (int k = i + 1; k < MAX_SPIELER; k++) {
            if (!sp[i].aktiv || !sp[k].aktiv) continue;
            auto &a = s.r[size_t(i)], &b = s.r[size_t(k)];
            const float ab = b.z - a.z, eng = 1.35f - std::fabs(ab);
            if (eng <= 0 || std::fabs(pjVersatz(i) + a.x - pjVersatz(k) - b.x) > 2.4f) continue;
            const float w3 = (ab >= 0 ? 1.f : -1.f) * std::min(eng * .5f, .05f);
            a.z = std::clamp(a.z - w3, PJ_OBEN, PJ_UNTEN), b.z = std::clamp(b.z + w3, PJ_OBEN, PJ_UNTEN);
        }
    if (s.z == 0) {  // stehen bereit, er dreht sich um und lacht
        if (s.t < 70) return true;
        s.z = 2, s.t = 0;
        melde(EA::PjLos, m, float(spiel.runde));
    }
    const float vorher = s.fahrt;
    if (s.z < 3) {
        s.tempo += std::clamp(TEMPO[int(stufe)] * (1 + .04f * float(spiel.runde)) * eilig() - s.tempo, -.25f, .13f);
        s.fahrt += s.tempo * DT, s.x = std::min(0.f, s.fahrt - PJ_RAND);
        pjLegen();
    } else if (s.z == 3) {  // er liegt im Sand, die Ponys bremsen
        const float rest = s.halt - s.fahrt;
        s.tempo = std::min(s.tempo, 1 + 1.4f * rest), s.fahrt = std::min(s.halt, s.fahrt + s.tempo * DT), s.x = std::min(0.f, s.fahrt - PJ_RAND);
        s.ritter += (PJ_OBEN - 1.2f - s.ritter) * .05f, s.fern += (1.6f - s.fern) * .05f;
        if (rest < .02f) s.tempo = 0;
        if (rest < .02f && s.t > 130) s.z = 4, s.t = 0;
    } else {  // hinaus zum Ausgang, mit lauter Möhren. Er bleibt sitzen
        const float ende = PJ_RAND - s.x;
        if (ende < .4f) return false;
        s.tempo += std::clamp(std::min(13.f, 1.5f + ende * 1.3f) - s.tempo, -.25f, .16f);
        s.fahrt += s.tempo * DT, s.fern -= s.tempo * DT, s.x += s.tempo * DT;
    }
    if (s.z == 2) {  // reißt aus
        s.fern += .17f;
        if (s.fern >= PJ_FERN) s.fern = PJ_FERN, s.z = 1, s.t = 0;
    } else if (s.z == 1) {
        s.fern = std::max(0.f, s.fern - (HOLT_AUF[int(stufe)] + 1.6f * (eilig() - 1)) * (helfer ? 1.4f : 1.f) * DT);
        bool nah = s.fern < .05f;
        for (int i = 0; i < MAX_SPIELER; i++) nah |= sp[i].aktiv && !s.r[size_t(i)].raus && pjReicht(i);
        if (nah && !s.dran++) melde(EA::PjDran, pjRitter());
        if (const int los = REISST_LOS[int(stufe)]; los && s.dran > los) s.dran = 0, s.fern = PJ_FERN * .4f, melde(EA::PjEntwischt, pjRitter());
        if (s.t % (stufe >= Stufe::Schwer ? 80 : 130) == 0 && s.wirft < 0 && spiel.runde > 1) s.hin = zufall.f(PJ_OBEN + .6f, PJ_UNTEN - .6f);
        // Fässer: Erst reitet er in die Bahn, die rot wird, dann wirft er
        if (spiel.runde > 2 && s.wirft < 0 && s.fern > 3 && --s.wurfIn <= 0) {
            int wen = -1, viele = 0;
            for (int i = 0; i < MAX_SPIELER; i++)
                if (sp[i].aktiv && !s.r[size_t(i)].raus && zufall.n() % uint32_t(++viele) == 0) wen = i;
            s.spur = s.hin = wen < 0 ? (PJ_OBEN + PJ_UNTEN) / 2 : std::clamp(s.r[size_t(wen)].z, PJ_OBEN + .5f, PJ_UNTEN - .5f), s.wirft = 0;
            melde(EA::PjZielt, m + V2{s.x + PJ_NAH, s.spur});
        }
        if (s.wirft >= 0 && s.wirft < ANSAGE[int(stufe)] && s.fern < 1.5f) s.wirft = -1, s.wurfIn = 2 * TAKT;  // sie sind schon da, zum Werfen ist es zu spät
        if (s.wirft >= 0 && ++s.wirft == ANSAGE[int(stufe)]) {
            s.dinge.push_back({2, {s.fahrt + PJ_NAH + s.fern - 1, s.spur}, FASS_ROLLT});
            melde(EA::PjWirft, pjRitter());
        }
        if (s.wirft > ANSAGE[int(stufe)] && std::none_of(s.dinge.begin(), s.dinge.end(), [&](auto& q) { return q.art == 2 && !q.weg && q.pos.x > s.fahrt - 3; }))
            s.wirft = -1, s.wurfIn = int(float(WURF_ALLE[int(stufe)]) * zufall.f(.8f, 1.2f));
    }
    if (s.z < 3) s.ritter += std::clamp(s.hin - s.ritter, -1.f, 1.f) * (s.wirft >= 0 ? .09f : s.fern < .5f ? .02f : .04f);
    pjDinge(vorher);
    return true;
}
// Zu den nächsten Möhren, die kein Freund näher hat. Aus der roten Bahn, über Hürden, und wenn er nah ist: hin und draufhauen
Eingabe Welt::pjComputer(int i, float koennen) const {
    Eingabe e;
    const auto& s = jagd;
    const auto& r = s.r[size_t(i)];
    if (!pjLaeuft() || spiel.t == 0 || s.z == 0 || s.z == 3) return e;
    const float hier = pjVersatz(i) + r.x;
    float ziel = r.z, best = 1e9f, vorn = 0;
    for (auto& q : s.dinge) {
        const float dx = q.pos.x - s.fahrt - hier, ab = std::fabs(q.pos.z - r.z);
        if (q.weg || dx < .2f || dx > 14) continue;
        if (q.art) {
            if (ab < (q.art == 1 ? PJ_HUERDE + .3f : PJ_SPUR + .1f) && dx < (s.tempo - q.v) * (.22f + .12f * koennen) && (int(q.pos.z * 97) + int(q.pos.x) * (q.art == 1) + i * 31 + 700) % 100 < 45 + int(60 * koennen)) e.hoch = !sp[i].vorher.hoch;
            continue;
        }
        bool naeher = false;
        for (int k = 0; k < MAX_SPIELER; k++)
            naeher |= k != i && sp[k].aktiv && !s.r[size_t(k)].raus && (std::fabs(s.r[size_t(k)].z - q.pos.z) < ab - .01f || (std::fabs(s.r[size_t(k)].z - q.pos.z) < ab + .01f && k < i));
        if (const float w3 = ab + dx * .5f + (naeher ? 9.f : 0.f); w3 < best) best = w3, ziel = q.pos.z;
    }
    if (s.z == 1 && s.fern < 1.2f) {  // jetzt!
        ziel = s.ritter + (float(i) - 1.5f) * (spielerzahl() > 1 ? .9f : 0.f), vorn = 1;
        if (pjReicht(i)) e.angriff = !sp[i].vorher.angriff && (s.t + i * 7) % 60 < int(60 * (.35f + .65f * koennen));
    }
    if (s.wirft >= 0 && std::fabs(r.z - s.spur) < PJ_SPUR + .5f && s.wirft > int(40 * (1 - koennen)))
        ziel = r.z > s.spur ? s.spur + PJ_SPUR + .8f : s.spur - PJ_SPUR - .8f, ziel = ziel > PJ_UNTEN ? s.spur - PJ_SPUR - .8f : ziel < PJ_OBEN ? s.spur + PJ_SPUR + .8f : ziel;
    if (const float ab = ziel - r.z; std::fabs(ab) > .15f) e.weg.z = std::clamp(ab * 1.2f, -1.f, 1.f) * (.55f + .45f * koennen);
    if (const float ab = vorn * PJ_VORN - r.x; std::fabs(ab) > .3f) e.weg.x = std::clamp(ab, -1.f, 1.f);
    return e;
}
}  // namespace sim
