// 8-3 „Das Haus auf Beinen". Bauplan in docs/LEVEL-8-3.md
// Riesenfüße: Knarz läuft im Schlaf über alle hinweg. Ein Schatten wächst, dann kommt der Fuß. Er trifft Helden und Gegner
// Knarz, draußen: Ein Fuß bleibt im Matsch stecken, alle hauen drauf, bis er einschläft. Schlafen genug Füße, ziehen zwei gleichzeitig an den Kordeln, und Knarz setzt sich
// Knarz, drinnen (ab der Hälfte): In der Stube hüpft Rappel, der Wecker. Sein Zeiger fegt herum, und wenn Knarz sich umdreht, rutscht alles
#include <algorithm>
#include <cmath>
#include "sim.h"
namespace sim {
namespace {
constexpr int SCHRITT[STUFEN] = {48, 40, 35, 31}, SCHATTEN[STUFEN] = {62, 52, 45, 39}, FUSS_STEHT = 24, GAEHNT = 100;
constexpr float SCHRITT_WEIT = 3.3f, FUSS_R = 1.75f, SPUR_HALB = 1.9f;
constexpr int STECKT[STUFEN] = {290, 235, 195, 170}, SCHLAFEN[STUFEN] = {2, 2, 3, 3}, WACHT_AUF[STUFEN] = {1800, 1200, 960, 840}, SITZT[STUFEN] = {250, 215, 190, 170}, RUECKEN[STUFEN] = {170, 135, 115, 100};
constexpr int ZUG_LANG = 75, KN_GEDULD = 40 * TAKT, WECKT = 30;
constexpr float FUSS_BRAUCHT = .05f, HOLZ[STUFEN] = {.45f, .35f, .3f, .26f}, HAPPS = .08f, STAMPF_R = 1.65f, RUTSCHT = 2.7f;
bool da(const Spieler& p) { return p.aktiv && p.z != SZ::Blase; }
}  // namespace

// ---------- Riesenfüße ----------
int Welt::stapfZone() const {  // in welchem Abschnitt läuft er gerade. Vor und nach einem Kampf ist er still
    if (gewonnen || wahlZeit || boss.art != BA::Keiner || (kampf >= 0 && wellenPause > 0)) return -1;
    for (size_t k = 0; k < plan.stapf.size(); k++) {
        const auto& f = plan.stapf[k];
        if (kampf >= 0) {
            if (f.drin(feldMitte())) return int(k);
            continue;
        }
        if (const V2 m = f.mitte(); std::any_of(plan.kampf.begin(), plan.kampf.end(), [&](auto& q) { return q.f.drin(m); })) continue;  // nur, solange dort gekämpft wird
        for (auto& p : sp)
            if (p.aktiv && p.pos.x > f.a.x - 4 && p.pos.x < f.b.x + 1 && p.pos.z > f.a.z - 1 && p.pos.z < f.b.z + 1) return int(k);
    }
    return -1;
}
void Welt::stapfTakt() {
    if (plan.stapf.empty()) return;
    auto& s = stapf;
    const int st = int(stufe), zone = stapfZone();
    for (auto& q : s.tritt) {
        if (q.t < 0) continue;
        q.t++;
        if (q.t == q.ansage) {  // da ist er
            melde(EA::StapfTritt, q.ort, q.links ? 0.f : 1.f);
            for (int g = 0; g < MAX_GEGNER; g++)
                if (auto& e = ge[size_t(g)]; e.lebt && !steht(e.art) && int(e.art) < ARTEN && e.z != GZ::Entsteht && !dahin(e) && laenge(e.pos - q.ort) < FUSS_R + e.dick) {
                    melde(EA::StapfPlatt, e.pos, -1);
                    schadeGegner(g, 7, e.pos - q.ort, 4, -1, Ha::Neben);
                    if (e.lebt) betaeube(g, 70);
                }
        }
        if (q.t > q.ansage + FUSS_STEHT + 14) q.t = -1;
    }
    if (zone < 0) {
        s.zone = -1;
        return;
    }
    const auto& f = plan.stapf[size_t(zone)];
    if (zone != s.zone) s.zone = zone, s.x = f.b.x + 2, s.richtung = -1, s.wartet = 50, s.n = 0, s.mitte = f.mitte().z, melde(EA::StapfKommt, f.mitte(), float(zone));
    if (--s.wartet > 0) return;
    s.wartet = SCHRITT[st];
    s.x += float(s.richtung) * SCHRITT_WEIT;
    if (s.x < f.a.x || s.x > f.b.x) {  // am Ende gähnt er und kehrt um
        s.x = std::clamp(s.x, f.a.x, f.b.x), s.richtung = -s.richtung, s.wartet = GAEHNT;
        return melde(EA::StapfGaehnt, {s.x, s.mitte}, float(s.richtung));
    }
    float zu = 0;
    int n = 0;
    for (auto& p : sp)
        if (da(p) && std::fabs(p.pos.x - s.x) < 14) zu += p.pos.z, n++;
    if (n) s.mitte += std::clamp(zu / float(n) - s.mitte, -1.3f, 1.3f);  // er torkelt dorthin, wo die Leute sind
    s.mitte = std::clamp(s.mitte, f.a.z + SPUR_HALB + .6f, f.b.z - SPUR_HALB - .6f);
    s.n++;
    const bool links = s.n % 2;
    for (auto& q : s.tritt)
        if (q.t < 0) {
            q = Tritt{};
            q.t = 0, q.links = links, q.ansage = SCHATTEN[st], q.richtung = s.richtung, q.ort = {s.x, s.mitte + (links ? -SPUR_HALB : SPUR_HALB)};
            gefahr(GF::Kreis, q.ort, q.ort, FUSS_R, 0, q.ansage, 1, 1, -1);
            break;
        }
}

// ---------- Knarz ----------
V2 Welt::kzHeim(int k) const { return ge[size_t(boss.teil[0])].pos + V2{k % 2 ? 1.9f : -1.9f, k < 2 ? 1.5f : -.9f}; }
V2 Welt::kzKordel(int s) const { return ge[size_t(boss.teil[0])].pos + V2{s ? 4.1f : -4.1f, 1.3f}; }
int Welt::kzSchlafen() const { return int(std::count_if(knarz.fuss.begin(), knarz.fuss.end(), [](auto& f) { return f.z == KZF_SCHLAEFT; })); }
int Welt::kzSoll() const { return SCHLAFEN[int(stufe)]; }
void Welt::kzStarten() {
    knarz = {};
    for (int k = 0; k < 4; k++) knarz.fuss[size_t(k)].ort = kzHeim(k);
    if (haltepunkt) kzHinein();
}
void Welt::kzHinein() {  // die Tür geht auf, alle purzeln in die Stube
    auto& z = knarz;
    auto& g = ge[size_t(boss.teil[0])];
    kzFussFrei();
    z.innen = true, z.seit = 0;
    g.pos = feldMitte() + V2{0, -2.4f}, g.dick = .55f, g.blick = {0, 1};
    for (auto& f : gf) f.lebt = false;
    for (auto& h : ha) h.lebt = false;
    for (int i = 0; i < MAX_SPIELER; i++) {
        auto& p = sp[size_t(i)];
        if (!p.aktiv) continue;
        const V2 hin = feldMitte() + V2{(float(i) - 1.5f) * 1.9f, 2.6f};
        if (p.z == SZ::Blase) p.pos = hin;
        else hopsen(i, hin, 36);
    }
    melde(EA::KzHinein, feldMitte());
}
void Welt::kzFussFrei() {  // der Körper des steckenden Fußes verschwindet aus der Gegnerliste
    if (boss.teil[1] >= 0) ge[size_t(boss.teil[1])].lebt = false, boss.teil[1] = -1;
}
// Holz klingt nur. Der Fuß wird vom Hauen müde, in der Stube zählt vor allem der strampelnde Wecker
void Welt::kzTreffer(int i, int schaden, float& f) {
    if (boss.art != BA::Knarz) return;
    auto& z = knarz;
    if (z.innen) {
        if (z.ruecken) f *= 1.5f;
        return;
    }
    if (i == boss.teil[1] && i >= 0) {
        auto& u = z.fuss[size_t(z.dran)];
        if (u.z == KZF_STECKT) {
            const float vor = u.muede;
            u.muede += float(schaden) * f / (float(boss.maxLeben) * FUSS_BRAUCHT);
            if (int(vor * 4) != int(u.muede * 4)) melde(EA::KzMuede, u.ort, std::min(1.f, u.muede));
        }
        f *= .1f;
        return;
    }
    if (boss.z != BZ::Wanken) f *= HOLZ[int(stufe)];
}
bool Welt::kzHeld(int i, const Eingabe& e) {  // Y halten: an der Kordel ziehen
    auto& p = sp[size_t(i)];
    if (!kzWackelt() || p.z != SZ::Frei || !(e.sprung || e.hilf) || p.last >= 0 || p.y > .3f || blaseBei(i) >= 0) return false;
    for (int s = 0; s < 2; s++) {
        const V2 o = kzKordel(s);
        auto& wer = knarz.zieht[size_t(s)];
        if (laenge(p.pos - o) > KZ_GREIFT || (wer >= 0 && wer != i)) continue;
        if (knarz.hielt[size_t(s)] != i) melde(EA::KzFasst, o, float(i), El::Kein, {float(s), 0});
        wer = i;
        p.schutz = std::max(0, p.schutz - 1);
        p.rennt = p.laeuft = false, p.ladung = 0, p.schub = p.gleit = {}, p.rettet = p.oeffnet = -1;
        p.pos = p.pos + (o + V2{0, .35f} - p.pos) * .2f, p.blick = {0, -1}, p.stemmt = 2;
        return true;
    }
    return false;
}
void Welt::kzTakt() {  // läuft immer mit
    auto& b = boss;
    auto& z = knarz;
    auto& g = ge[size_t(b.teil[0])];
    z.seit++;
    if (b.z == BZ::Befreit) {  // „Klick." Alle stehen wieder draußen, und Knarz sinkt ins Moos
        if (b.t == 80 && z.innen) {
            z.innen = false, z.kipp = 0, b.von = feldMitte() + V2{0, -4.4f};
            for (int i = 0; i < MAX_SPIELER; i++)  // niemand steht plötzlich im Haus
                if (auto& p = sp[size_t(i)]; p.aktiv && p.pos.z < feldMitte().z) p.pos = feldMitte() + V2{(float(i) - 1.5f) * 1.6f, 1.2f}, p.schub = p.gleit = {};
            for (auto& d : dia)
                if (d.lebt && d.nach.z < feldMitte().z) d.nach.z = feldMitte().z + 1.5f, d.pos.z = std::max(d.pos.z, d.nach.z);
            melde(EA::KzRuht, b.von);
        }
        return;
    }
    if (z.innen) {
        if (b.z != BZ::Angriff) z.kipp *= .94f, z.ruecken = false;
        if (std::fabs(z.kipp) > .05f)
            for (int i = 0; i < MAX_SPIELER; i++) {
                auto& p = sp[size_t(i)];
                if (!da(p) || p.y > .1f || p.z == SZ::Schild || p.z == SZ::Haufen || p.graebt || p.rettet >= 0 || hopser.fliegt[size_t(i)]) continue;
                const V2 o = p.pos + V2{z.kipp * RUTSCHT * DT, 0};
                if (begehbar(o, .45f)) p.pos = o;
            }
        return;
    }
    if (b.z == BZ::Wandel) {
        if (b.t == 1) kzFussFrei();
        if (b.t == 90) kzHinein();
        return;
    }
    if (b.z == BZ::Wanken && b.t == b.dauer - WECKT) melde(EA::KzWecker, g.pos);  // „Rrring!" Gleich steht es wieder auf
    for (int k = 0; k < 4; k++) {
        auto& u = z.fuss[size_t(k)];
        u.t++;
        if (u.z == KZF_DA) {
            u.ort = u.ort + (kzHeim(k) - u.ort) * .3f;
            continue;
        }
        if (u.z == KZF_SCHLAEFT) {  // wird hinterhergezogen
            if (const V2 d = kzHeim(k) - u.ort; laenge(d) > .1f) u.ort = u.ort + d * .06f;
            if (b.z == BZ::Wanken && b.t >= b.dauer - 1) u = KzFuss{}, u.ort = kzHeim(k);
            continue;
        }
        if (u.z != KZF_STECKT) continue;
        if (b.teil[1] >= 0) ge[size_t(b.teil[1])].pos = u.ort, ge[size_t(b.teil[1])].z = GZ::Pause;
        if (u.muede >= 1) {
            u.z = KZF_SCHLAEFT, u.t = 0, kzFussFrei();
            teamPunkte++;
            melde(EA::KzSchlaeft, u.ort, float(k), El::Kein, {float(kzSchlafen()), float(kzSoll())});
        } else if (--z.steckt <= 0)
            u.z = KZF_DA, u.t = 0, kzFussFrei(), melde(EA::KzLos, u.ort, float(k));
    }
    if (b.z == BZ::Zieht) kzZiehen();
    z.hielt = z.zieht, z.zieht = {-1, -1};
}
void Welt::kzZiehen() {
    auto& b = boss;
    auto& z = knarz;
    auto& g = ge[size_t(b.teil[0])];
    const V2 hin = feldMitte() + V2{0, -2.f} - g.pos;  // wankt in die Mitte, damit beide Kordeln zu erreichen sind
    if (laenge(hin) > .1f) g.pos = g.pos + norm(hin) * std::min(laenge(hin), 3.f * DT);
    const int n = (z.zieht[0] >= 0) + (z.zieht[1] >= 0), vor = (z.hielt[0] >= 0) + (z.hielt[1] >= 0);
    if (++z.geduld > KN_GEDULD && !z.wurm) z.wurm = true, melde(EA::KzHilft, kzKordel(z.zieht[0] >= 0 ? 1 : 0));
    if (n > vor && n == 2) melde(EA::KzBeide, g.pos);
    if (n == 2 || (n && z.wurm)) {
        const float alt = z.zug;
        z.zug += 1.f / float(ZUG_LANG);
        if (int(alt * 5) != int(z.zug * 5)) melde(EA::KzZieht, g.pos, std::min(1.f, z.zug));
    } else
        z.zug += std::clamp((n ? .25f : 0.f) - z.zug, -.012f, .012f);  // einer allein bekommt es nur ein Stück herunter
    if (z.zug < 1) {
        if (b.t % 110 == 60 && int(stufe) > 0)  // dabei bröckelt das Dach
            if (const int wer = bossZiel(); wer >= 0) gefahr(GF::Kreis, sp[size_t(wer)].pos, sp[size_t(wer)].pos, 1.1f, 0, std::max(ansagezeit(w.br.klein), 40), 1, bossWerte().schaden, b.teil[0]);
        if (b.t < WACHT_AUF[int(stufe)] || n == 2 || (n && z.wurm)) return;
        for (auto& u : z.fuss)
            if (u.z == KZF_SCHLAEFT) {
                u.z = KZF_DA, u.t = 0, u.muede = .35f;
                melde(EA::KzWach, u.ort);
                break;
            }
        z.zug = 0;
        return bossZustand(BZ::Laeuft, 40);
    }
    for (int k : z.hielt)
        if (k >= 0) gutschrift(k, 10);
    z.zug = 0, z.geduld = 0, z.wurm = false, z.sass++;
    teamPunkte += 2;
    melde(EA::KzSitzt, g.pos, float(z.sass));
    b.z = BZ::Laeuft;  // im Zustand „Zieht" zählen keine Treffer
    bossTreffer(std::max(1, int(float(b.maxLeben) * HAPPS)));
    if (b.z != BZ::Laeuft) return;
    for (auto& f : gf)
        if (f.von >= 0) f.lebt = false;
    b.wanken = 0, b.folge = -1;
    bossZustand(BZ::Wanken, SITZT[int(stufe)]);
    b.lohn = true;
}
// Draußen 0 Stampfer, 1 Ziegelregen, 2 Rundgang. Drinnen 3 Hüpfer, 4 Zeiger, 5 Schieflage
bool Welt::kzAngriff() {
    auto& b = boss;
    auto& z = knarz;
    const int nr = b.teil[0], schaden = bossWerte().schaden, st = int(stufe), klein = std::max(ansagezeit(w.br.klein), 34), n = spielerzahl();
    auto& g = ge[size_t(nr)];
    auto ort = [&](int wer) { return wer >= 0 ? sp[size_t(wer)].pos : feldMitte(); };
    if (b.angriff == 0) {
        const int male = 1 + (st > 0) + (st > 1), je = klein + 26, m = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        auto& u = z.fuss[size_t(z.dran)];
        if (z.steckt > 0 && u.z == KZF_STECKT) return false;
        if (b.t > 1 && (u.z == KZF_SCHLAEFT || (z.steckt <= 0 && m >= male))) {
            if (kzSchlafen() >= kzSoll()) {
                b.folge = -1, z.zug = 0;
                for (auto& f : gf)
                    if (f.von >= 0) f.lebt = false;
                melde(EA::KzWackelt, g.pos);
                return bossZustand(BZ::Zieht), true;
            }
            return b.schritt = -1, true;
        }
        if (t == 1) {
            if (b.ziel < 0 || !da(sp[size_t(b.ziel)]) || m) bossZiel();
            V2 hin = ort(b.ziel);
            imFeld(hin, .8f);
            int k = -1;  // der nächste wache Fuß
            for (int q = 0; q < 4; q++)
                if (z.fuss[size_t(q)].z != KZF_SCHLAEFT && (k < 0 || laenge(kzHeim(q) - hin) < laenge(kzHeim(k) - hin))) k = q;
            z.dran = std::max(0, k), z.steckt = 0;
            auto& v = z.fuss[size_t(z.dran)];
            v.z = KZF_HEBT, v.t = 0, v.von = v.ort, v.nach = hin;
            gefahr(GF::Kreis, hin, hin, STAMPF_R, 0, klein, 1, schaden, nr);
            melde(EA::KzHebt, v.ort, float(z.dran));
        }
        auto& v = z.fuss[size_t(z.dran)];
        const V2 d = v.nach - g.pos;  // rückt nach, bis das Bein reicht
        const float l = laenge(d), soll = std::clamp(l, g.dick + 2.f, 5.2f);
        if (t < klein && l > .2f && std::fabs(l - soll) > .1f) g.pos = g.pos + norm(d) * ((l > soll ? 5.5f : -3.5f) * DT), imFeld(g.pos, .5f + g.dick);
        if (t <= klein) v.ort = v.von + (v.nach - v.von) * std::min(1.f, float(t) / (float(klein) * .75f));
        if (t == klein) {
            melde(EA::KzStampft, v.nach, float(m));
            v.ort = v.nach, v.t = 0;
            if (m < male - 1) v.z = KZF_DA;
            else {
                v.z = KZF_STECKT, z.steckt = z.lang = STECKT[st];
                b.teil[1] = teil(v.ort, .55f);
                melde(EA::KzSteckt, v.ort, float(z.dran));
            }
        }
        return false;
    }
    if (b.angriff == 1) {  // schüttelt sich
        const int male = 2 + (st > 1), je = klein + 30, m = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (m >= male) return true;
        if (t == 1) {
            melde(EA::KzSchuettelt, g.pos, float(m));
            for (int i = 0; i < MAX_SPIELER; i++)
                if (da(sp[size_t(i)])) gefahr(GF::Kreis, sp[size_t(i)].pos, sp[size_t(i)].pos, 1.15f, 0, klein, 1, schaden, nr);
            for (int k = 0; k < 2 + st + n; k++) {
                const float a = zufall.f(0, 6.283f), r = zufall.f(3.4f, 8.f);
                V2 q = g.pos + V2{std::sin(a), std::cos(a)} * r;
                imFeld(q, .8f);
                gefahr(GF::Kreis, q, q, 1.15f, 0, klein + int(zufall.n() % 14), 1, schaden, nr);
            }
        }
        return false;
    }
    if (b.angriff == 2) {  // Tapp, tapp, quer über den Platz und über alle hinweg
        const int je = std::max(17, 25 - 2 * st);
        if (b.t == 1) {
            V2 d = ort(b.ziel) - g.pos;
            d = laenge(d) > .5f ? norm(d) : V2{1, 0};
            b.von = g.pos, b.nach = rand(g.pos, d, .8f + g.dick);
            if (laenge(b.nach - b.von) < 9) d = norm(feldMitte() - g.pos + V2{.4f, .1f}), b.nach = rand(g.pos, d, .8f + g.dick);
            z.wege = std::max(3, int(laenge(b.nach - b.von) / 2.7f));
            b.luft = true, g.z = GZ::Entsteht;
            melde(EA::KzGeht, g.pos);
        }
        const V2 d = b.nach - b.von, q = norm(V2{d.z, -d.x});
        const float weg = std::clamp(float(b.t - klein) / float(je * z.wege), 0.f, 1.f);
        g.pos = b.von + d * weg;
        if ((b.t - 1) % je == 0)
            if (const int k = (b.t - 1) / je; k < z.wege) {
                V2 o = b.von + d * ((float(k) + .8f) / float(z.wege)) + q * (k % 2 ? 1.5f : -1.5f);
                imFeld(o, .6f);
                gefahr(GF::Kreis, o, o, 1.45f, 0, klein, 1, schaden, -1);
            }
        if (b.t > klein && (b.t - klein) % je == 0) melde(EA::KzTapp, g.pos, float((b.t - klein) / je % 2));
        if (weg < 1) return false;
        b.luft = false, g.z = GZ::Pause;
        return b.schritt = -1, true;
    }
    if (b.angriff == 3) {  // Boing, boing, boing. Zuletzt auf den Rücken
        const int male = 2 + (st > 0) + (st > 2), je = klein + 16, m = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (m >= male) {
            const int seit = b.t - male * je;
            if (seit == 1) z.ruecken = true, melde(EA::KzRuecken, g.pos);
            if (seit < RUECKEN[st]) return false;
            z.ruecken = false, melde(EA::KzHoch, g.pos);
            return true;
        }
        if (t == 1) {
            if (m) bossZiel();
            b.von = g.pos, b.nach = ort(b.ziel), imFeld(b.nach, .9f);
            b.luft = true, g.z = GZ::Entsteht;
            gefahr(GF::Kreis, b.nach, b.nach, 1.5f, 0, klein, 1, schaden, nr);
            melde(EA::KzHuepft, g.pos, float(m));
        }
        const float u = std::min(1.f, float(t) / float(klein));
        if (t <= klein) g.pos = b.von + (b.nach - b.von) * u;
        if (const V2 d = b.nach - b.von; laenge(d) > .3f) g.blick = norm(d);
        if (t == klein) b.luft = false, g.z = GZ::Pause, melde(EA::KzPlumps, g.pos, float(m));
        return false;
    }
    if (b.angriff == 4) {  // der große Zeiger geht einmal herum
        const int lang = std::max(110, 190 - 24 * st);
        if (b.t == 1) {
            const float ab = std::atan2(ort(b.ziel).x - g.pos.x, ort(b.ziel).z - g.pos.z) + (zufall.n() % 2 ? 1.9f : -1.9f), dreh = zufall.n() % 2 ? 6.6f : -6.6f;
            gefahr(GF::Zeiger, g.pos, {ab, ab + dreh}, 13, .4f, b.ansage, lang, schaden, nr);
            if (st > 1) gefahr(GF::Zeiger, g.pos, {ab + PI_KZ, ab + PI_KZ + dreh}, 13, .4f, b.ansage, lang, schaden, nr);  // ab Schwer auch der kleine
        }
        if (b.t == b.ansage) melde(EA::KzZeiger, g.pos);
        if (b.t > b.ansage && b.t % 20 == 0) melde(EA::KzTick, g.pos, float(b.t / 20 % 2));
        if (b.t < b.ansage + lang + 10) return false;
        return b.schritt = -1, true;
    }
    if (b.angriff == 5) {  // Knarz dreht sich um: Die Stube kippt, Sessel rutschen
        const int male = 2 + (st > 1), je = 170 - 10 * st, m = (b.t - 1) / je, t = (b.t - 1) % je + 1;
        if (m >= male) return b.schritt = -1, true;
        const float seite = (m % 2 ? -1.f : 1.f) * z.seite;
        if (b.t == 1) z.seite = zufall.n() % 2 ? 1.f : -1.f;
        if (t == 1) melde(EA::KzKippt, g.pos, (m % 2 ? -1.f : 1.f) * z.seite);
        const float soll = t < 30 ? 0.f : t > je - 24 ? 0.f : seite;
        z.kipp += std::clamp(soll - z.kipp, -.05f, .05f);
        if (t == 26 || (t == 26 + klein + 24 && st > 0)) {
            const int frei = int(zufall.n() % 4), auch = st < 2 ? (frei + 1 + int(zufall.n() % 3)) % 4 : -1;  // hier kommt keiner
            for (int k = 0; k < 4; k++) {
                if (k == frei || k == auch) continue;
                const float zz = feldMitte().z + (float(k) - 1.5f) * 2.75f, h = feldHalb().x - .4f;
                if (auto* f = gefahr(GF::Bahn, {feldMitte().x - seite * h, zz}, {feldMitte().x + seite * h, zz}, 1, .95f, klein + 12, 46 - 3 * st, schaden, -1)) f->sessel = true;
            }
            melde(EA::KzSessel, {feldMitte().x - seite * feldHalb().x, feldMitte().z}, seite);
        }
        return false;
    }
    return true;
}
bool Welt::kzComputer(int i, float k, Eingabe& e) const {
    const auto& p = sp[size_t(i)];
    const auto& z = knarz;
    if (boss.art != BA::Knarz || !bossKampf() || !da(p) || p.z == SZ::Luft || wellenPause > 0 || hopser.fliegt[size_t(i)]) return false;
    const int wurf = int((uint32_t(takt / 70) * 73856093u ^ uint32_t(i + 1) * 83492791u) >> 9) % 100;
    if (z.innen) {  // über Zeiger und Sessel hüpfen
        for (auto& f : gf) {
            if (!f.lebt || (f.getroffen >> i & 1) || float(((f.nr * 2654435761u + uint32_t(i) * 40503u) >> 16) % 100) >= 25 + 70 * k) continue;
            const V2 d = p.pos - f.pos;
            if (f.form == GF::Zeiger && f.t > f.ansage - 6 && laenge(d) > 1.3f) {
                const float dreh = (f.nach.z - f.nach.x) / float(f.dauer), hier = std::atan2(d.x, d.z);
                float weg = std::remainder(hier - f.winkel(f.t), 6.2832f);
                if (dreh < 0) weg = -weg;
                const float bald = weg / std::fabs(dreh);
                if (weg > 0 && bald < 13 && bald > 3) return e = Eingabe{}, e.hoch = true, true;
            }
            if (f.sessel && f.wirkt() && std::fabs(d.z) < f.breit + .5f) {
                const float sagt = (f.nach.x - f.pos.x) * float(f.t - f.ansage) / float(f.dauer), vor = (p.pos.x - f.pos.x - sagt) * (f.nach.x > f.pos.x ? 1.f : -1.f);
                if (vor > .5f && vor < 4.2f) return e = Eingabe{}, e.hoch = true, true;
            }
        }
        return false;
    }
    if (einerInBlase()) return false;
    if (kzWackelt()) {
        std::array<int, 2> wem{-1, -1};
        for (int runde = 0; runde < 2; runde++)  // erst die Menschen, dann die Computer der Reihe nach
            for (int s = 0; s < MAX_SPIELER; s++) {
                const auto& o = sp[size_t(s)];
                if (!da(o) || o.computer != (runde == 1) || wem[0] == s || wem[1] == s) continue;
                const float a = laenge(o.pos - kzKordel(0)), b = laenge(o.pos - kzKordel(1));
                if (!runde && std::min(a, b) > 3.4f) continue;
                int q = a <= b ? 0 : 1;
                if (wem[size_t(q)] >= 0) q = 1 - q;
                if (wem[size_t(q)] < 0) wem[size_t(q)] = s;
            }
        for (int s = 0; s < 2; s++)
            if (wem[size_t(s)] == i) {
                if (wurf < int(30 - 30 * k)) return false;
                const V2 d = kzKordel(s) - p.pos;
                e = Eingabe{};
                if (laenge(d) < KZ_GREIFT - .3f) return e.hilf = true, true;
                e.weg = norm(d);
                const V2 h = ge[size_t(boss.teil[0])].pos - p.pos;  // um das Haus herum
                if (laenge(h) < ge[size_t(boss.teil[0])].dick + 1.5f && punkt(norm(h), norm(d)) > .4f) e.weg = norm(V2{d.x > 0 ? .4f : -.4f, 1});
                return true;
            }
        return false;
    }
    const auto& u = z.fuss[size_t(z.dran)];
    if (u.z != KZF_STECKT || wurf >= int(50 + 50 * k)) return false;
    const V2 d = u.ort - p.pos;  // auf den Fuß
    const bool fern = p.held == Held::Magier || p.held == Held::Schuetze;
    e = Eingabe{};
    if (laenge(d) > (fern ? 5.5f : 1.55f)) return e.weg = norm(d), e.renn = laenge(d) > 5, true;
    e.weg = norm(d) * .3f, e.angriff = takt % 12 < 4, e.spezial = p.energie >= 100 && takt % 50 < 3;
    return true;
}
}  // namespace sim
