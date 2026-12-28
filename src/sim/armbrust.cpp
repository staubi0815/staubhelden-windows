// 4-3 „Die Riesenarmbrust": Jeder Held steht hinter der Mauer an seiner eigenen Armbrust, das Bild schaut von hinten über die Zinnen.
// Der Stick schiebt ein Fadenkreuz frei über den Platz, A halten spannt, loslassen schießt genau dorthin. Ein kurzer Schuss wirft einen um, ein voll gespannter die ganze Reihe
// dahinter. Schilde und die Schlösser am Rollturm gehen nur mit voller Kraft auf. Wer an der Mauer ankommt, klaut einen Stein und
// läuft damit zurück: Wer ihn trifft, bekommt den Stein wieder. Die Figuren sind leicht wie bei der Orgel, keine echten Gegner
#include <algorithm>
#include <cmath>
#include <utility>
#include "sim.h"
namespace sim {
constexpr float FLUG = .8f, ZEIT = 30;                                     // m je Takt. Bis hierher läuft ein Bolzen, ab der Armbrust
constexpr float LAUF[STUFEN] = {1.8f, 2.5f, 2.85f, 2.95f}, VIEL[STUFEN] = {.8f, 1.15f, 1.3f, 1.35f};
constexpr int SPANN[STUFEN] = {26, 32, 36, 40}, STEINE[STUFEN] = {10, 8, 7, 7}, OFFEN[STUFEN] = {1 << 28, 420, 320, 240};
constexpr float DICK[STUFEN] = {.45f, .22f, .06f, 0};  // Hilfe beim Treffen: Der Bolzen ist so viel dicker. Er fliegt nie woandershin, als das Fadenkreuz zeigt
constexpr float ROLLT[STUFEN] = {.5f, .72f, .85f, 1.f};
constexpr int PAUSE = 100, KLOPFT = 40;
bool Welt::abLaeuft() const { return spiel.art == SA::Armbrust && kampf >= 0 && !gewonnen; }
int Welt::abSpann() const { return SPANN[int(stufe)]; }
V2 Welt::abPlatz(int i) const {  // hier steht er: gleichmäßig verteilt, allein in der Mitte
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    const int n = std::max(1, spielerzahl());
    return {plan.kampf[size_t(std::max(0, kampf))].f.a.x + AB_HELD, feldMitte().z + (float(nr) - float(n - 1) / 2) * (n > 2 ? 4.4f : 6)};
}
V2 Welt::abOrt(V2 o) const { return {plan.kampf[size_t(std::max(0, kampf))].f.a.x + o.x, feldMitte().z + o.z}; }
int Welt::abSchloesser() const { return spielerzahl() == 1 ? 2 : spielerzahl(); }
V2 Welt::abSchloss(int k) const { return {schanze.turm.x - 1.7f, (float(k) - float(abSchloesser() - 1) / 2) * 1.75f}; }
void Welt::abTeil() {  // wer in diesem Abschnitt kommt, trupp für trupp
    auto& s = schanze;
    const int n = spielerzahl(), st = int(stufe), teil = spiel.runde;
    s.mann.clear(), s.bolzen.clear(), s.t = 0, s.turm = {};
    const float v = LAUF[st] * (1 + .07f * float(n - 1));
    auto dazu = [&](float wann, float z, AM art, bool schild = false) {
        AbMann m;
        m.wann = int(std::lround(wann)), m.o = {AB_WEIT, std::clamp(z, -9.6f, 9.6f)}, m.art = art, m.schild = schild;
        m.v = v * (art == AM::Kobold ? 1.3f : art == AM::Fass ? .9f : 1.f) / TAKT, m.saat = zufall.f(0, 6.28f);
        s.mann.push_back(m);
    };
    const float ruhig = hart() ? 1.f : std::max(.6f, 1 - .13f * pech);
    const float MEHR[4] = {.85f, 1.7f, 2.4f, 3}, DA[3] = {7, 9, 7};
    const int trupps = std::max(3, int(std::lround(DA[teil - 1] * MEHR[n - 1] * VIEL[st] * ruhig)));
    const float ganz = (teil == 1 ? 19.f : teil == 2 ? 24.f : 30.f) * TAKT, takt1 = 1.5f / v * TAKT;  // takt1: so viele Takte für anderthalb Meter
    int zuletzt = -1;
    for (int k = 0; k < trupps; k++) {
        const float wann = ganz * float(k) / float(trupps) + 10;
        // Reihum links, Mitte, rechts, damit jeder etwas zu tun hat. Neben dem Rollturm bleibt die Mitte frei
        const float seite = float((k * 2 + 1) % 5 - 2) / 2, z = teil == 3 ? (k % 2 ? 1.f : -1.f) * zufall.f(6.2f, 8.4f) : seite * 7 + zufall.f(-1, 1);
        int form = int(zufall.n() % 4);
        if (form == zuletzt) form = (form + 1) % 4;
        if (k == 0) form = 0;  // zuerst einer hinter dem anderen: So sieht man, was der große Schuss kann
        zuletzt = form;
        if (teil == 2 && k % 3 == 1) {  // ein Fass in der Mitte, vier ringsum
            dazu(wann + takt1, z, AM::Fass);
            for (int q = 0; q < 4; q++) dazu(wann + takt1 * (q < 2 ? 0.f : 2.f), z + (q % 2 ? 1.3f : -1.3f), AM::Knochling);
            continue;
        }
        const bool schilde = teil > 1 && k % 3 == (teil == 2 ? 2 : 1);
        if (form == 3 && teil > 1) {  // drei flinke Kobolde
            for (int q = 0; q < 3; q++) dazu(wann + float(q) * 24, z + float(q - 1) * 1.6f, AM::Kobold);
            continue;
        }
        const int wie = st == 0 ? 4 : 5;
        const float schraeg = form == 0 ? 0 : form == 1 ? 1.15f : form == 2 ? -1.15f : 0;
        for (int q = 0; q < wie; q++) {
            const float quer = form == 3 ? float(q % 3 - 1) * 1.5f : schraeg * (float(q) - float(wie - 1) / 2);
            dazu(wann + takt1 * (form == 3 ? float(q / 3) : float(q)), z + quer, AM::Knochling, schilde && (q == 0 || form == 3));
        }
    }
    if (teil == 3) s.turm.da = true, s.turm.x = AB_WEIT + 3.5f, s.turm.etagen = 2;
    if (teil == 3) melde(EA::AbTurm, abOrt({AB_WEIT, 0}));
}
void Welt::abStarten() {
    schanze = Schanze{};
    auto& s = schanze;
    s.da = true, s.pause = 60;
    s.stein = s.voll = STEINE[int(stufe)] + (hart() ? 0 : 2 * std::min(3, pech)) + (spielerzahl() == 1 ? 1 : 0);
}
void Welt::abFaellt(AbMann& m, int wer, V2 d) {
    if (m.z == 4) schanze.stein = std::min(schanze.voll, schanze.stein + 1), melde(EA::AbHeim, abOrt(m.o), float(wer));
    m.z = 2, m.t = 0, m.wurf = d, m.schild = false;
    schanze.gefallen++;
    if (wer >= 0) gutschrift(wer, 1);
}
int Welt::abKnall(V2 o, float weit, int wer) {  // Fass oder Stockwerk: Alles ringsum purzelt mit
    int zahl = 0;
    for (auto& m : schanze.mann)
        if ((m.z == 1 || m.z == 3 || m.z == 4) && laenge(m.o - o) < weit) {
            const bool fass = m.art == AM::Fass;
            abFaellt(m, wer, laenge(m.o - o) > .1f ? norm(m.o - o) : V2{1, 0});
            zahl++;
            if (fass) melde(EA::AbFass, abOrt(m.o), float(wer)), zahl += abKnall(m.o, 3.2f, wer);
        }
    return zahl;
}
// Ein Turmschloss oder die Wand des Turms. Wahr: Hier ist der Bolzen zu Ende
bool Welt::abTurmTrifft(AbBolzen& b) {
    auto& s = schanze;
    auto& u = s.turm;
    if (!u.da || u.faellt || u.x > AB_WEIT - 1 || b.pos.x < u.x - 1.7f || b.pos.x > u.x + 1.5f || std::fabs(b.pos.z) > AB_TURM) return false;
    int best = -1;
    float nah = 1.05f;
    for (int k = 0; k < abSchloesser(); k++)
        if (const float d = std::fabs(abSchloss(k).z - b.pos.z); d < nah) nah = d, best = k;
    // Wer nur kurz tippt, soll nicht für immer festhängen: Klappt es lange nicht, reicht auch ein kurzer Schuss
    const bool reicht = b.voll || (stufe == Stufe::Leicht && u.gerammt > 1) || (!hart() && pech > 2);
    if (best < 0 || !reicht) {
        melde(EA::AbKlonk, abOrt(b.pos), float(b.wer), El::Kein, {best < 0 ? 1.f : 3.f, 0});
        return true;
    }
    auto& z = u.schloss[size_t(best)];
    if (z) {
        z = OFFEN[int(stufe)];
        melde(EA::AbKlonk, abOrt(b.pos), float(b.wer));
        return true;
    }
    z = OFFEN[int(stufe)] * (spielerzahl() == 1 && stufe != Stufe::Leicht ? 2 : 1), u.wer[size_t(best)] = b.wer;
    int noch = 0;
    for (int k = 0; k < abSchloesser(); k++) noch += !u.schloss[size_t(k)];
    gutschrift(b.wer, 3);
    melde(EA::AbSchloss, abOrt(abSchloss(best)), float(best), El::Kein, {float(noch), float(b.wer)});
    if (noch) return true;
    bool zusammen = false;
    for (int k = 1; k < abSchloesser(); k++) zusammen |= u.wer[size_t(k)] != u.wer[0];
    u.schloss.fill(0), u.etagen--, u.ruck = 40;
    melde(EA::AbEtage, abOrt({u.x, 0}), float(u.etagen), El::Kein, {zusammen ? 1.f : 0.f, 0});
    abKnall({u.x, 0}, 9, b.wer);
    if (u.etagen <= 0) u.faellt = 1;
    return true;
}
bool Welt::abSpiel() {
    auto& s = schanze;
    if (helfer && !s.engel) s.engel = true, s.voll += 3, s.stein += 3;  // der Schutzengel bringt neue Steine mit
    for (int i = 0; i < MAX_SPIELER; i++) s.ruht[size_t(i)] = std::max(0, s.ruht[size_t(i)] - 1);
    // Bolzen
    for (auto& b : s.bolzen) {
        if (!b.lebt) continue;
        b.pos = b.pos + b.d * FLUG, b.t++;
        for (auto& m : s.mann) {
            if (!b.lebt || !(m.z == 1 || m.z == 3 || m.z == 4) || laenge(m.o - b.pos) > (m.art == AM::Fass ? 1.05f : .85f) + DICK[int(stufe)]) continue;
            if (m.schild && !b.voll) {  // das hält der Schild zweimal aus, er rutscht nur ein Stück zurück
                b.lebt = false, m.stockt = 16, m.o.x = std::min(AB_WEIT, m.o.x + .7f);
                if (++m.klopfer > 2) m.schild = false;  // beim dritten Mal zerbricht er
                melde(EA::AbKlonk, abOrt(b.pos), float(b.wer), El::Kein, {2, 0});
                continue;
            }
            const bool fass = m.art == AM::Fass;
            b.zahl++;
            melde(EA::AbTrifft, abOrt(m.o), float(b.wer), El::Kein, {float(b.zahl), m.schild ? 1.f : 0.f});
            abFaellt(m, b.wer, b.d);
            if (fass) {
                melde(EA::AbFass, abOrt(m.o), float(b.wer));
                b.zahl += abKnall(m.o, 3.2f, b.wer);
            }
            if (!b.voll) b.lebt = false;
        }
        if (b.lebt && abTurmTrifft(b)) b.lebt = false;
        if (b.t * FLUG > ZEIT || std::fabs(b.pos.z) > 14) b.lebt = false;
        if (!b.lebt && b.zahl > 2) {
            s.best = std::max(s.best, b.zahl);
            gutschrift(b.wer, b.zahl);
            melde(EA::AbStreich, abOrt(b.pos), float(b.wer), El::Kein, {float(b.zahl), 0});
        }
    }
    s.bolzen.erase(std::remove_if(s.bolzen.begin(), s.bolzen.end(), [](auto& b) { return !b.lebt; }), s.bolzen.end());
    if (s.fertig) return ++s.fertig < AB_FERTIG;
    if (s.pause > 0) {
        if (--s.pause) return true;
        spiel.runde = haltepunkt + 1;
        abTeil();
        melde(EA::SpielRunde, feldMitte(), float(spiel.runde));
    }
    s.t++;
    // der Rollturm
    auto& u = s.turm;
    if (u.da) {
        if (u.faellt) {
            if (++u.faellt == 2)
                for (auto& m : s.mann)
                    if (m.z == 1 || m.z == 3 || m.z == 4) abFaellt(m, -1, {1, 0});  // ohne Turm geben alle auf
        } else if (u.ruck > 0) {
            u.ruck--, u.x = std::min(AB_WEIT - 1, u.x + .14f);
        } else {
            u.x -= ROLLT[int(stufe)] / TAKT * (hart() ? 1.f : 1 - .1f * float(std::min(3, pech)));
            for (int k = 0; k < abSchloesser(); k++)
                if (auto& z = u.schloss[size_t(k)]; z > 0 && --z == 0) melde(EA::AbZu, abOrt(abSchloss(k)), float(k));
            if (u.x < AB_MAUER + 2.6f) {  // rumms: drei Steine auf einmal
                u.ruck = 60, u.gerammt++;
                for (int k = 0; k < 3 && s.stein > 0; k++) s.stein--;
                melde(EA::AbRammt, abOrt({AB_MAUER, 0}), float(s.stein));
            }
        }
    }
    bool offen = u.da && u.faellt < 70;
    for (auto& m : s.mann) {
        m.t++;
        if (m.z == 0) {
            if (u.faellt) continue;
            offen = true;
            if (s.t >= m.wann) m.z = 1, m.t = 0;
        } else if (m.z == 1) {
            offen = true;
            if (m.stockt > 0) {
                m.stockt--;
                continue;
            }
            m.o.x -= m.v;
            if (m.art == AM::Kobold) m.o.z = std::clamp(m.o.z + kosinus(float(m.t) * .07f + m.saat) * .07f, -9.8f, 9.8f);
            if (m.o.x < AB_MAUER + 1) m.o.x = AB_MAUER + 1, m.z = 3, m.t = 0;
        } else if (m.z == 3) {
            offen = true;
            if (m.t < KLOPFT) continue;
            if (m.art == AM::Fass) {  // das Fass knallt an der Mauer
                m.z = 2, m.t = 0, m.wurf = {1, 0}, s.stein--;
                melde(EA::AbFass, abOrt(m.o), -1);
            } else
                m.z = 4, m.t = 0, m.schild = false, s.stein--;
            melde(EA::AbStein, abOrt(m.o), float(s.stein));
        } else if (m.z == 4) {
            offen = true;
            m.o.x += m.v * 1.15f;
            if (m.o.x > AB_WEIT) m.z = 5, melde(EA::AbFort, abOrt(m.o));
        }
    }
    if (s.stein <= 0) {
        if (stufe == Stufe::Leicht)
            s.stein = 1;  // auf Leicht hält der letzte Stein immer
        else {
            melde(EA::AbLeer, feldMitte());
            neuerVersuch();
            return true;
        }
    }
    if (offen) return true;
    melde(EA::AbTeil, feldMitte(), float(spiel.runde), El::Kein, {float(s.stein), float(s.voll)});
    if (letzteRunde(AB_TEILE)) {
        for (int i = 0; i < MAX_SPIELER; i++)
            if (sp[i].aktiv) gutschrift(i, 10);
        s.fertig = 1;
        return true;
    }
    haltepunkt = spiel.runde;
    s.pause = PAUSE, s.stein = std::min(s.voll, s.stein + 2);
    return true;
}
float Welt::abDreh(int i) const {  // immer genau aufs Fadenkreuz
    const V2 d = schanze.ziel[size_t(i)] - (abPlatz(i) - abOrt({}));
    return schanze.ziel[size_t(i)].x > 0 ? arctan2(d.z, d.x) : 0;
}
void Welt::abHeld(int i, Eingabe& e) {
    auto& s = schanze;
    auto& p = sp[i];
    const V2 stick = laenge(e.ziel) > laenge(e.weg) ? e.ziel : e.weg;
    const bool haelt = e.angriff;
    e = Eingabe{};
    if (s.fertig > 40) return;
    const V2 weg = abPlatz(i) - p.pos;  // von selbst an die Armbrust
    if (laenge(weg) > .2f)
        e.weg = laenge(weg) > .7f ? norm(weg) : weg * 1.2f;
    else
        p.pos = abPlatz(i);
    auto& kreuz = s.ziel[size_t(i)];
    auto& tempo = s.tempo[size_t(i)];
    if (kreuz.x <= 0) kreuz = abPlatz(i) - abOrt({}) + V2{11, 0};
    if (s.fertig || wellenPause > 0) return;
    if (const float stark = std::min(1.f, laenge(stick)); stark > .2f) {  // Das Bild schaut von hinten: rechts ist +z, oben +x. Erst langsam, dann schneller
        tempo = std::min(1.f, tempo + .05f);
        float v = stark * (.08f + .24f * tempo);
        // Über einem Gegner gleitet es etwas langsamer: So bleibt man leichter auf ihm. Gezogen wird nichts
        if (!hart() && std::any_of(s.mann.begin(), s.mann.end(), [&](auto& m) { return (m.z == 1 || m.z == 3 || m.z == 4) && laenge(m.o - kreuz) < 1.2f; })) v *= .65f;
        kreuz = kreuz + V2{-stick.z, stick.x} * (v / std::max(.2f, laenge(stick)));
        kreuz = {std::clamp(kreuz.x, AB_MAUER + 1.5f, AB_WEIT - .5f), std::clamp(kreuz.z, -10.3f, 10.3f)};
    } else
        tempo = 0;
    const float dreh = abDreh(i);
    if (laenge(weg) <= .2f) p.blick = {kosinus(dreh), sinus(dreh)};
    auto& laed = s.laed[size_t(i)];
    auto& will = s.will[size_t(i)];  // kurz getippt, während sie noch ruht: Der Schuss kommt gleich danach
    if (s.ruht[size_t(i)]) will = will || haelt;
    else if (std::exchange(will, false) && !haelt && !laed) laed = 1;
    if (haelt && !s.ruht[size_t(i)] && laenge(weg) < 1) {
        if (++laed == abSpann()) melde(EA::AbVoll, p.pos, float(i));
        return;
    }
    if (haelt || !laed) return;
    AbBolzen b;
    b.voll = laed >= abSpann(), b.wer = i, b.pos = abPlatz(i) - abOrt({});
    b.d = {kosinus(dreh), sinus(dreh)};
    b.pos = b.pos + b.d * 1.4f;
    s.bolzen.push_back(b);
    laed = 0, s.ruht[size_t(i)] = (b.voll ? 14 : stufe == Stufe::Leicht || p.computer ? 9 : 18) + (p.computer ? 26 : 0);  // Computerfreunde lassen den anderen etwas übrig
    melde(EA::AbSchuss, p.pos, float(i), El::Kein, b.d * (b.voll ? 2.f : 1.f));
}
// Jeder nimmt den Nächsten in seiner Gegend, am Rollturm hat jeder sein eigenes Schloss
bool Welt::abComputer(int i, float koennen, Eingabe& e) const {
    const auto& s = schanze;
    if (!abLaeuft() || wellenPause > 0) return false;
    e = Eingabe{};
    if (s.fertig || s.pause > 0) return true;
    const V2 ich = abPlatz(i) - abOrt({});
    int nr = 0;
    for (int k = 0; k < i; k++) nr += sp[k].aktiv;
    const AbMann* z = nullptr;
    float best = 1e9f;
    for (auto& m : s.mann) {
        if (!(m.z == 1 || m.z == 3 || m.z == 4) || m.o.x > AB_WEIT - 6) continue;  // erst herankommen lassen
        float wert = m.o.x + (m.z == 4 ? 4.f : 0.f);
        for (int k = 0; k < MAX_SPIELER; k++)
            if (k != i && sp[k].aktiv && std::fabs(abPlatz(k).z - feldMitte().z - m.o.z) + .1f < std::fabs(ich.z - m.o.z)) wert += 9;
        if (wert < best) best = wert, z = &m;
    }
    V2 hin{};
    float v = 0;
    bool voll = true, da = false;
    if (s.turm.da && !s.turm.faellt && s.turm.x < AB_WEIT - 5 && (!z || best > 12 || s.turm.x < 15)) {
        for (int q = 0; q < abSchloesser() && !da; q++)
            if (const int k = (nr + q) % abSchloesser(); !s.turm.schloss[size_t(k)] && (q == 0 || spielerzahl() == 1 || s.t % 240 > 120)) hin = abSchloss(k), da = true;
    }
    if (!da && z) hin = z->o, v = z->z == 1 ? z->v : z->z == 4 ? -z->v * 1.15f : 0, da = true, voll = z->schild || z->o.x > 14;
    if (!da) return e.angriff = s.laed[size_t(i)] > 0, true;
    hin.x -= v * laenge(hin - ich) / FLUG;
    const float zittert = (1 - koennen) * .2f * sinus(float(takt) * .021f + float(i) * 2.1f);
    const V2 zu = hin - ich, dort = {std::clamp(hin.x - zu.z * zittert, AB_MAUER + 1.5f, AB_WEIT - .5f), std::clamp(hin.z + zu.x * zittert, -10.3f, 10.3f)}, d2 = dort - s.ziel[size_t(i)];
    if (const float weit = laenge(d2); weit > .3f) e.weg = V2{d2.z, -d2.x} * (std::clamp(weit * .45f, .25f, 1.f) / weit);
    const float d = arctan2(dort.z - ich.z, dort.x - ich.x) - abDreh(i);
    const bool passt = std::fabs(d) < .04f + .03f * (1 - koennen), fertig = s.laed[size_t(i)] >= (voll ? abSpann() + int(14 * (1 - koennen)) : 5);
    e.angriff = !(passt && fertig) || !s.laed[size_t(i)];
    return true;
}
}  // namespace sim
