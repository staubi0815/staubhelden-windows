// Boss mit Ziel: die Punkte unter der Bossleiste, die Zeichen der Farbsprache (signal.h) an den Dingen der Aufgabe, Worte und Funken. Teil von view.cpp
// Neue Aufgabe: eine Zeile hier. Anleitung: docs/BOSSBAUSTEIN.md
struct ZielWorte {
    char taste;         // S: laufen
    const char* nein;   // Schlag auf den Panzer
    const char* ja;     // ein Stück ist erledigt
};
static const ZielWorte ZIELWORTE[ZIELARTEN] = {  // in der Reihenfolge von ZS in sim.h
    {'S', "Zu hart!", ""},
    {'A', "Zu hart! Erst die Goldäpfel!", "Treffer!"},
    {'S', "Zu hart! Lock ihn an einen Baum!", "Rums!"},
    {'A', "Zu hart! Erst die Äste!", "Ast ab!"},
    {'S', "Zu hart! Erst die Wurzeln!", "Verknotet!"},
    {'Y', "Zu hart! Hol ein Knallfass!", "Rums!"},
    {'Y', "Funkenfass, wenn er fliegt!", "Bzzt!"},
    {'A', "Zu hart! Erst die Kristalle!", "Klirr!"},
    {'Y', "Zu hart! Weckt den Klangstein!", "Er klingt!"},
    {'Y', "Zu hart! Erst die Rassel!", "Ausgeschüttelt!"},
    {'A', "Zu hart! Erst der Helm!", "Helm ab!"},
    {'A', "Zu hart! Erst die Torte!", "Platsch!"},
    {'A', "Zu hart! Erst die Klunker!", "Klirr!"},
    {'A', "Zu hart! Schieß Pilze auf ihn!", "Puff!"},
    {'S', "Zu hart! Hol die Krone!", "Bonk!"},
    {'Y', "Zu hart! Zieh am Seil!", "Ins Heu!"},
    {'Y', "Zu hart! Spann das Seil!", "Gestolpert!"},
    {'S', "Zu hart! Roll die Schneekugel!", "Rums!"},
    {'S', "Zu hart! Lock ihn ins Feuer!", "Aufgetaut!"},
    {'S', "Zu hart! Lock ihn unter den Zapfen!", "Klirr!"},
    {'A', "Zu hart! Lock ihn unter einen Leuchter!", "Volltreffer!"},
    {'A', "Zu hart! Hau auf seinen Kopf!", "Bonk!"},
    {'A', "Zu hart! Schlag ihre Kugeln zurück!", "Umgehauen!"},
    {'A', "Zu hart! Schlag die Kugeln zurück!", "Einer ist raus!"},
    {'S', "Zu hart! Lass dich aufs Dach werfen!", "Rums aufs Dach!"},
    {'A', "Zu hart! Hau die Schlösser ab!", "Klack!"},
    {'A', "Zu hart! Pack den Anker und zieh!", "Ratsch!"},
    {'Y', "Zu hart! Halt ihm einen Windsack hin!", "Eingetütet!"},
    {'Y', "Zu hart! Ein Kissen in den Mund!", "Hatschi!"},
    {'Y', "Zu hart! Haltet das Band fest!", "Aufgedreht!"},
    {'Y', "Zu fest! Haltet euch alle an den Seilen fest!", "Hicks steckt!"},
    {'Y', "Zu hart! Er will trinken!", "Gluck!"},
    {'S', "Dein eigener Schatten! Tauscht!", "Puff!"},
};
// Erwachsene erfahren nur, dass es nicht geht. Warum, finden sie selbst heraus
static std::string zielNein(int art) {
    const std::string t = ZIELWORTE[size_t(std::clamp(art, 0, ZIELARTEN - 1))].nein;
    return viewHilfen == 2 ? t.substr(0, t.find('!') + 1) : t;
}
static float zielGross = 0;  // wer lange nicht weiterkommt, bekommt größere Ringe und einen Pfeil
static bool zielZeigt(const Welt& w) { return (w.hatZiel() || w.eigenerBoss()) && bossDa(w) && !w.wahlZeit && !w.gewonnen && !w.verloren; }
// Gelb atmet nur, was gerade dran ist. Zu einem Baum läuft man schon hin, bevor er losrennt
static bool zielWichtig(const Welt& w, const ZielOrt& o) { return o.jetzt || w.aufgabe() == ZS::Baum; }
SigTon zielTon(const Welt& w, V2 ort) {
    if (zielZeigt(w))
        for (auto& o : w.zielOrte())
            if (zielWichtig(w, o) && laenge(o.ort - ort) < .3f) return sigNutzenTon(float(w.takt));
    return {};
}
// Für Bosse, die ihre Farbe selbst mischen: Panzer oder offen, sonst bleibt t
static Toenung zielHaut(const Welt& w, Toenung t) {
    ZielOrt o;
    if (t.s > 0 || !zielZeigt(w)) return t;
    const SigTon s = w.eigenOffen(o) ? sigOffenTon(float(w.takt)) : w.eigenPanzer() ? sigPanzerTon(zielPrallt) : SigTon{};
    return {s.c, s.s};
}
struct Astflug {  // ein abgehauener Ast segelt davon
    V2 p;
    float dreh = 0, t = 99, seite = 1;
};
static std::array<Astflug, 2> astflug;
static void zielTaktBild(const Welt& w) {
    for (auto& a : astflug) a.t = bossDa(w) ? std::min(99.f, a.t + 1) : 99;
    zielPrallt = std::max(0.f, zielPrallt - 1.f / 24), zielSchaut = std::max(0, zielSchaut - 1);
    static int offen = 0;
    if (!zielZeigt(w)) return void(offen = zielSchaut = 0);
    const auto orte = w.zielOrte();
    int n = 0;
    for (auto& o : orte)
        if (o.jetzt && ++n > offen) zielSchaut = 40, zielSchautHin = o.ort;  // da liegt etwas offen: Er zuckt und schaut hin
    offen = n;
    zielGross += (((w.aufgabe() != ZS::Keine && w.boss.panzer.seit > 25 * TAKT) || w.eigenRatlos() > 25 * TAKT ? 1.f : 0.f) - zielGross) * .08f;
}
static void zielFunken(const Welt& w) {
    if (!zielZeigt(w)) return;
    for (auto& o : w.zielOrte())
        if (zielWichtig(w, o)) sigNutzenFunken(o.ort, o.gross, o.hoch, int(w.takt));
}
// Goldene Winkel laufen am Boden vom Ding zum Boss: Dorthin muss es
static void zielWinkel(V2 von, V2 nach, float T) {
    const float l = laenge(nach - von);
    const V2 e = norm(nach - von), q{-e.z, e.x};
    for (float x = 1.5f + fmodf(T * .06f, 1.5f); x < l; x += 1.5f)
        for (int k = 0; k < 2; k++)
            for (float s : {-1.f, 1.f}) {
                const V2 o = von + e * x, a = q * s;
                const float d = k ? 0 : .09f;
                viereck(o + e * (.1f + d), o - e * (.34f + d), o + a * (.62f + d) - e * (.86f + d), o + a * (.62f + d) - e * (.42f - d), .062f + .004f * float(k), k ? sigHell(SIG_GELB, .95f) : sigHell(SIG_SAUM, .5f));
            }
}
static bool zielZwei(const Welt& w) { return (w.boss.art == BA::Schleimkoenig || w.boss.art == BA::Wichtelturm) && w.boss.teil[1] >= 0; }  // zwei Körper
static V2 zielLiegt(const Welt& w) { return w.ge[size_t(w.boss.teil[3] >= 0 ? w.boss.teil[3] : w.boss.vorn())].pos; }
static void zielBoden(const Welt& w) {
    if (!zielZeigt(w)) return;
    const float t = float(w.takt);
    for (auto& o : w.zielOrte())
        if (zielWichtig(w, o)) sigNutzenBoden(o.ort, o.gross * (1 + .25f * zielGross), t);
        else sigBaldBoden(o.ort, o.gross);
    if (w.eigenerBoss()) {
        const auto& g = w.ge[size_t(w.boss.vorn())];
        if (w.eigenPanzer() && !w.boss.luft && w.gross.tief < .3f && w.berta.tief < .3f) sigPanzerBoden(g.pos, w.boss.art == BA::Knarz ? 3.3f : g.dick + .75f);
        if (ZielOrt o; w.eigenOffen(o)) sigOffenBoden(o.ort, o.gross, t);
        return;
    }
    if (w.aufgabe() == ZS::Wurzel) {  // die beiden nächsten zeigen aufeinander: Da sollen sie zusammenstoßen
        const auto orte = w.zielOrte();
        const ZielOrt *a = nullptr, *b = nullptr;
        for (auto& p : orte)
            for (auto& q : orte)
                if (&p < &q && p.jetzt && q.jetzt && (!a || laenge(p.ort - q.ort) < laenge(a->ort - b->ort))) a = &p, b = &q;
        if (a && laenge(a->ort - b->ort) > 3.5f) {
            const V2 m = (a->ort + b->ort) * .5f;
            zielWinkel(a->ort, m, t), zielWinkel(b->ort, m, t);
        }
    }
    if (w.aufgabe() == ZS::Pilz)
        for (auto& o : w.zielOrte())
            if (const V2 b = w.ge[size_t(w.boss.vorn())].pos, e = norm(b - o.ort); laenge(b - o.ort) > 5) zielWinkel(o.ort, o.ort + e * std::min(4.2f, laenge(b - o.ort) - 2.4f), t);
    if (w.boss.art == BA::DreiWinde || w.boss.art == BA::Nimbus) return;  // siehe wiBoden, niBoden
    for (int k = 0; k < (zielZwei(w) ? 2 : 1); k++) {
        const auto& g = w.ge[size_t(zielZwei(w) ? w.boss.teil[size_t(k)] : w.boss.vorn())];
        if (w.panzerDa()) sigPanzerBoden(g.pos, g.dick + .75f);
        if (w.boss.z == BZ::Wanken) sigOffenBoden(zielZwei(w) ? g.pos : zielLiegt(w), w.boss.teil[3] >= 0 ? 1.9f : g.dick + 1.3f, t);
    }
}
static void zielPfeile(const Welt& w) {
    if (!zielZeigt(w)) return;
    const float t = float(w.takt);
    for (auto& o : w.zielOrte()) {
        if (!zielWichtig(w, o)) continue;
        const Vector2 b = bildOrt({o.ort.x, .5f, o.ort.z}, kam);  // ein Pfeil nur, wenn das Ding nicht im Bild ist oder lange niemand weiterkommt
        if ((zielGross > .5f && viewHilfen < 2) || b.x < 30 || b.x > 1250 || b.y < 120 || b.y > 700) hinPfeil(o.ort, o.hoch + .3f, SIG_GELB, t * 1.4f);
    }
    if (ZielOrt o; w.eigenOffen(o)) sigOffenSterne(o.ort, o.hoch, .8f * o.gross, t);
    else if (w.boss.z == BZ::Wanken) sigOffenSterne(zielLiegt(w), w.boss.teil[3] >= 0 ? 3.f : 2.2f, w.boss.teil[3] >= 0 ? 1.7f : 1.1f, t);
    if (w.boss.z == BZ::Wanken && zielZwei(w)) sigOffenSterne(w.ge[size_t(w.boss.teil[size_t(w.boss.krone ^ 1)])].pos, 2.2f, 1.1f, t);
    const auto& g = w.ge[size_t(w.boss.vorn())];
    if (w.panzerDa() || w.eigenPanzer()) sigPanzerSchild(g.pos, 3.4f + 2 * g.dick, zielPrallt, 170 + 45 * zielGross);
}
// Unter der Bossleiste: nur ein Punkt je Stück, im K.O. die ablaufende Zeit. Worte stehen dort nie: Geht lange nichts voran, zeigt ein Pfeil auf das, was hilft
static void zielZeile(const Welt& w) {
    const auto& b = w.boss;
    const ZS a = w.aufgabe();
    const float Y = 88;
    if (b.z == BZ::Wanken) {
        if (viewHilfen == 2) return;  // Erwachsene sehen selbst, wann er aufsteht
        const float v = std::clamp(1 - float(b.t) / float(std::max(1, b.dauer)), 0.f, 1.f), B = 320, x = 640 - B / 2;
        DrawRectangleRounded({x - 4, Y - 10, B + 8, 20}, 1, 8, {40, 30, 62, 235});
        if (v > .03f) DrawRectangleRounded({x, Y - 6, std::max(12.f, B * v), 12}, 1, 8, v < .25f && int(w.takt) / 6 % 2 ? WHITE : SIG_GRUEN);
        DrawTexturePro(tZeichen, zei(3), {x - 40, Y - 18, 36, 36}, {}, 0, WHITE);
        return;
    }
    const bool eigen = w.eigenerBoss();
    const int n = eigen ? w.eigenStuecke() : a == ZS::Keine ? 0 : w.zielStuecke(), fertig = eigen ? w.eigenFertig() : w.zielFertig();
    if (!n) return;
    const float bp = 30.f * float(n);
    DrawRectangleRounded({640 - bp / 2 - 6, Y - 15, bp + 12, 30}, 1, 10, {40, 30, 62, 235});
    for (int k = 0; k < n; k++) {
        const Vector2 m{640 - bp / 2 + 15 + 30 * float(k), Y};
        DrawCircleV(m, 11, k < fertig ? SIG_GELB : Color{104, 92, 134, 255});
        if (k >= fertig) DrawCircleV(m, 7, {58, 46, 84, 255});
    }
}
// Dauernde Hinweise gibt es hier nicht: Farbe und Bewegung sagen es. Nur wer gefangen ist, bekommt seine Taste
static Rat zielRat(const Welt& w) {
    if (w.boss.art == BA::Baumriese)
        for (auto& p : w.sp)
            if (p.aktiv && p.fest > 0) return w.spielerzahl() > 1 ? rBei(rTrick("Freund freihauen!", "A"), p.pos, 2.6f) : rTrick("Schnell drücken!", "A");
    return {};
}
// Wer hilft, wenn lange niemand weiterkommt
static void zielHelfer(const Welt& w) {
    const auto& p = w.boss.panzer;
    if (!w.hatZiel() || !w.panzerDa() || p.hilfe <= 0) return;
    const float f = std::min(1.f, (110 - float(p.hilfe)) / 70), t = float(w.takt);
    const V2 her = p.hilfeOrt + V2{p.hilfeOrt.x < w.feldMitte().x ? -9.f : 9.f, 1.5f}, vor{p.hilfeOrt.x < w.feldMitte().x ? -1.3f : 1.3f, .7f};
    const V2 o = her + (p.hilfeOrt + vor - her) * f;
    const float dreh = p.hilfeOrt.x < w.feldMitte().x ? 1.2f : -1.2f;
    dorfBild(w.boss.art == BA::Baumriese ? "schuettelbaum" : "oma", f < 1 ? "jubelt" : "winkt", o, dreh, t / 60);
}
static void astflugBild() {
    for (auto& a : astflug) {
        if (a.t > 70) continue;
        const float f = a.t / 40, y = .4f + 5.f * f * std::max(0.f, 1.1f - f), liegt = std::min(1.f, f);
        auto& l = stelle(T_BR_ARM, a.p + V2{a.seite * 2.6f * liegt, .4f * liegt}, std::max(.25f, y), a.dreh + 4.5f * liegt * a.seite, a.t > 56 ? (70 - a.t) / 14 : 1, .1f + 6.1f * liegt);
        l.form[2] = .75f;
    }
}
static bool zielEreignis(const Welt& w, const Ereignis& e) {
    const V2 o = e.pos;
    const Color HOLZ{170, 122, 80, 255}, SPAN{238, 206, 150, 255};
    auto ruft = [&](const char* t, Color c) { if (worte.size() < 5) worte.push_back({t, o, 0, c}); };
    switch (e.art) {
        case EA::PanzerAb:
            wackel = std::max(wackel, .7f);
            plus(FA::Funke, o, 1.4f, 4.5f, 14, {255, 246, 200, 255});
            for (int k = 0; k < 2; k++) plus(FA::Ring, o, .07f, 3.f + 1.6f * float(k), 24 + 8 * float(k), SIG_GELB);
            ringsum(FA::Stern, o, 1.2f, 12, .5f, 44, WHITE, .11f, .1f);
            return true;
        case EA::PanzerKling:
            zielPrallt = 1;
            plus(FA::Ring, o + norm(e.nach) * -1.f, 1.3f, 1.4f, 12, SIG_GRAU);
            ringsum(FA::Funke, o + norm(e.nach) * -1.f, 1.3f, 6, .32f, 14, WHITE, .1f, .05f);
            return true;
        case EA::ZielNein: return true;  // rotes X: antwort.h
        case EA::ZielHilfe: ruft("Ich helfe euch!", {150, 240, 160, 255}); return true;
        case EA::BossKo:
            wackel = 1;
            plus(FA::Funke, o, 1.5f, 9, 22, WHITE);
            for (int k = 0; k < 3; k++) plus(FA::Ring, o, .07f, 4.f + 2.4f * float(k), 26 + 8 * float(k), SIG_GRUEN);
            if (w.boss.art == BA::DreiWinde || w.boss.art == BA::Nimbus) ringsum(FA::Staub, o, .3f, 14, .8f, 30, WHITE, .2f, .02f);  // klein: Eine dicke Wolke würde sie verdecken
            else
                for (int k = 0; k < 2; k++) ringsum(FA::Staub, o, .3f, 16, 1.7f, 46, {232, 216, 200, 255}, .13f + .05f * float(k), .03f);
            ringsum(FA::Stern, o, 2.2f, 16, .7f, 56, WHITE, .12f, .12f);
            return true;
        case EA::BossRappelt:
            ringsum(FA::Staub, o, .3f, 14, 1.2f, 30, {255, 250, 232, 255}, .09f, .03f);
            return true;
        case EA::AstHieb:
            wackel = std::max(wackel, .25f);
            ringsum(FA::Funke, o, .8f, 7, .35f, 24, SPAN, .09f, .1f);
            ringsum(FA::Funke, o, .8f, 4, .5f, 26, HOLZ, .06f, .12f);
            return true;
        case EA::AstAb: {
            wackel = std::max(wackel, .8f);
            for (int k = 0; k < 2; k++) ringsum(FA::Funke, o, .8f, 14, .6f, 40, k ? SPAN : HOLZ, .1f + .05f * float(k), .13f);
            auto& a = astflug[e.wert > .5f ? 1 : 0];
            a = {o, .4f, 0, e.wert > .5f ? 1.f : -1.f};
            ruft("Knack!", GOLDGELB);
            return true;
        }
        default: return false;
    }
}
