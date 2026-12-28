// Tastenringe, Antworten und kurze Wörter: Sie werden erst gesammelt und dann so verteilt, dass keins auf einer Figur oder auf einem
// anderen liegt. Dieselbe Taste mit demselben Wort steht an einer Stelle nur einmal, kleine Formen sagen, für wen. Nur für view.cpp
struct Ruf {
    Vector2 m;
    float voll;
    bool quer, laeuft, unten;
    std::string text;
    int takt, welche, wer;  // wer: welche Helden, je einer ein Bit
};
static std::vector<Ruf> rufe;
struct RufWar { Vector2 anker, ab; int welche, wer; std::string text; };  // damit ein Ring nicht hin- und herspringt
static std::vector<RufWar> rufWar;
static std::vector<Rectangle> belegt;        // hier steht schon etwas
static float rufMass() {  // zu viert ist weniger Platz
    const int n = ringWelt ? ringWelt->spielerzahl() : 1;
    return n > 2 ? .74f : n == 2 ? .88f : 1.f;
}
static Rectangle heldFlaeche(const Welt& w, int i) {  // so viel Bild nimmt er ein, mit seiner Nummer
    const Vector3 o = heldOrt[i];
    const float hoch = 2.05f * w.sp[size_t(i)].gross;
    const Vector2 u = bildOrt(o, kam), k = bildOrt({o.x, o.y + hoch, o.z}, kam);
    const float h = std::max(20.f, u.y - k.y), b = h * .72f, oben = zeichenR[i] > 1 ? std::min(k.y, zeichenOrt[i].y - zeichenR[i] - 2) : k.y;
    return {(u.x + k.x) / 2 - b / 2, oben, b, u.y - oben + 2};
}
static bool heldDa(const Welt& w, int i) { return w.sp[size_t(i)].aktiv && w.takt - heldTakt[i] <= 4 && w.takt >= heldTakt[i]; }
static bool heldImText(const Welt& w, Rectangle r) {
    for (int i = 0; i < 4; i++)
        if (heldDa(w, i) && CheckCollisionRecs(r, heldFlaeche(w, i))) return true;
    return false;
}
// Der nächste freie Fleck für eine Fläche, die sonst um den Anker stünde. war: der Versatz von vorhin, der bleibt nach Möglichkeit
static Vector2 freierFleck(Rectangle r, Vector2 war, float oben) {
    Vector2 best{};
    float wert = 1e9f;
    for (int y = -11; y <= 8; y++)
        for (int x = -12; x <= 12; x++) {
            const Vector2 ab{float(x) * 20, float(y) * 20};
            const Rectangle q{r.x + ab.x, r.y + ab.y, r.width, r.height};
            if ((x || y) && (q.x < 8 || q.x + q.width > 1272 || q.y < oben || q.y + q.height > 626)) continue;
            float k = sqrtf(ab.x * ab.x * 1.3f + ab.y * ab.y * (y > 0 ? 2.2f : 1.f)) - (fabsf(ab.x - war.x) + fabsf(ab.y - war.y) < 1 ? 34 : 0);
            if (q.y < oben) k += (oben - q.y) * 3;
            for (auto& b : belegt)
                if (const auto s = GetCollisionRec(q, b); s.width > 0 && s.height > 0) k += 120 + s.width * s.height * .15f;
            if (k < wert) wert = k, best = ab;
        }
    return best;
}
static void formReihe(int wer, float x, float y, float r, float a = 1) {
    int n = 0;
    for (int i = 0; i < 4; i++) n += wer >> i & 1;
    x -= float(n - 1) * r * 1.25f;
    for (int i = 0; i < 4; i++)
        if (wer >> i & 1) spielerForm(i, x, y, r, a), x += r * 2.5f;
}
// Wer eine Taste in dieser Runde dreimal gedrückt hat, als sie gefragt war, braucht das Zeichen nicht mehr. Steht er danach lange ratlos da, kommt es wieder
struct RufKennt { int mal = 0, letzter = -99, seit = 0, gefragt = -99; bool war = false; };
static std::array<std::array<RufKennt, 5>, 4> rufKennt;
static int rufRunde = -1;
static bool rufImmer = false;  // Freunde befreien zeigt es immer
static bool rufKann(const Welt& w, int i, int welche, bool drueckt) {
    const int runde = w.kampf * 100 + (w.spiel.art == SA::Keins ? 0 : w.spiel.runde);
    if (runde != rufRunde || w.takt < rufKennt[size_t(i)][size_t(welche)].gefragt) rufKennt = {}, rufRunde = runde;
    auto& k = rufKennt[size_t(i)][size_t(welche)];
    if (w.takt - k.gefragt > 20) k.seit = w.takt, k.war = false;
    k.gefragt = w.takt;
    if (drueckt && !k.war && w.takt - k.letzter > 25) k.mal++;
    if (drueckt) k.letzter = k.seit = w.takt;
    k.war = drueckt;
    return k.mal >= 3 && w.takt - k.seit < 240;
}
static bool rufDrueckt(const Welt& w, int i, int welche) {
    const auto& e = w.sp[size_t(i)].vorher;
    return welche == 4 ? e.renn || e.sprung : welche == 2 ? e.hoch : welche ? e.angriff : e.sprung;
}
// Größere kennen die Taste schnell: Derselbe Ruf steht insgesamt nur ein paar Sekunden da. Was den richtigen Moment zeigt, bleibt
static bool rufGelernt(const char* text, int welche, int takt) {
    if (!viewHilfen || rufImmer || !std::strcmp(text, "jetzt!") || std::strstr(text, "loslassen")) return false;
    struct Lang { int n = 0, takt = -1; };
    static std::map<std::string, Lang> lang;
    auto& l = lang[text + std::to_string(welche)];
    if (l.takt != takt) l.takt = takt, l.n++;
    return l.n > (viewHilfen == 2 ? 3 : 10) * TAKT;
}
// Taste mit rundem Balken: Blase befreien, Truhe öffnen. welche: 0 Y, 1 A, 2 B, 3 ZL, 4 R. Gezeichnet wird in ringeBild
static void tastenRing(Vector2 m, float voll, bool quer, const char* text, int takt, bool laeuft, int welche = 0) {
    int wer = -1;
    float weit = 260;
    for (int i = 0; ringWelt && i < 4; i++) {  // für wen? Der nächste, der diesen Ring noch nicht hat
        const auto& p = ringWelt->sp[size_t(i)];
        if (!p.aktiv || p.computer || !viewArt[i]) continue;
        const Vector2 o = bildOrt({p.pos.x, 2.6f, p.pos.z}, kam);
        float l = fabsf(o.x - m.x) + .5f * fabsf(o.y - m.y);
        for (auto& r : rufe) l += r.welche == welche && r.wer == 1 << i ? 120.f : 0.f;
        if (l < weit) weit = l, wer = i;
    }
    const bool unten = wer >= 0 && rufDrueckt(*ringWelt, wer, welche);
    if (wer >= 0 && !rufImmer && rufKann(*ringWelt, wer, welche, unten) && voll <= 0) return;  // der Balken bleibt, er zeigt, wie weit es ist
    if (voll <= 0 && !laeuft && rufGelernt(text, welche, takt)) return;
    rufe.push_back({m, std::min(1.f, voll), quer, laeuft, unten, text, takt, welche, wer < 0 ? 0 : 1 << wer});
}
static void ringFuer(int i, Vector2 m, float voll, bool quer, const char* text, int takt, bool laeuft, int welche) {  // hier steht fest, wer gemeint ist
    const size_t vor = rufe.size();
    tastenRing(m, voll, quer, text, takt, laeuft, welche);
    if (rufe.size() > vor) rufe.back().wer = 1 << i;
}
static void ringMalen(const Ruf& q, Vector2 m, float s, bool formen) {
    const float puls = q.unten ? .9f : q.laeuft ? 1.f : 1 + .08f * sinf(float(q.takt) * .2f), r = 34 * puls * s;
    DrawCircleV(m, r + 12 * s, q.unten ? Color{84, 170, 96, 245} : Color{40, 30, 62, 235});
    DrawRing(m, r, r + 9 * s, 0, 360, 40, {100, 92, 128, 255});
    DrawRing(m, r - 1, r + 10 * s, -90, -90 + 360 * q.voll, 40, {130, 255, 150, 255});
    if (q.welche == 3)  // Schultertaste
        viewText(q.quer ? "SR" : "ZL", m.x, m.y - 21 * s, 40 * s, WHITE, 1);
    else if (q.quer)
        punkte(m.x, m.y, q.welche == 4 ? 1 : q.welche == 2 ? 2 : 1 - q.welche, WHITE, 1.4f * s);
    else
        viewText(q.welche == 4 ? "R" : q.welche == 2 ? "B" : q.welche ? "A" : "Y", m.x, m.y - 24 * s, 48 * s, WHITE, 1);
    if (!q.text.empty()) viewText(q.text.c_str(), m.x, m.y - (34 + 12) * s - 34 * std::max(s, .8f), 32 * std::max(s, .8f), {190, 255, 200, 255}, 1);
    if (formen) formReihe(q.wer, m.x, m.y + (34 + 14) * s, 8);
}
static void belege(const Welt& w) {  // zuerst die Figuren: Auf ihnen steht nie etwas
    belegt.clear();
    for (int i = 0; i < 4; i++)
        if (heldDa(w, i)) belegt.push_back(heldFlaeche(w, i));
}
static void belegen(Rectangle r) { belegt.push_back(r); }
static float rufOben() { return ratZeigt ? 168.f : 112.f; }
static void ringeBild(const Welt& w) {
    const float s = rufMass(), g = 32 * std::max(s, .8f);
    std::vector<Ruf> da;
    for (auto& q : rufe) {
        bool drin = false;
        for (auto& r : da) {
            if (r.welche != q.welche || r.quer != q.quer || (r.text != q.text && !r.text.empty() && !q.text.empty()) || Vector2Distance(r.m, q.m) > 210) continue;
            if (r.text.empty()) r.text = q.text;
            const float n = float(__builtin_popcount(unsigned(r.wer)));
            r.m = {(r.m.x * n + q.m.x) / (n + 1), (r.m.y * n + q.m.y) / (n + 1)};
            r.voll = std::max(r.voll, q.voll), r.laeuft |= q.laeuft, r.unten |= q.unten, r.wer |= q.wer, drin = true;
            break;
        }
        if (!drin) da.push_back(q);
    }
    rufe.clear();
    std::vector<RufWar> neu;
    static int zuletzt = 0;
    const float zieht = 1 - powf(.72f, float(std::clamp(w.takt - zuletzt, 0, 60)));
    zuletzt = w.takt;
    for (auto& q : da) {
        const float br = std::max(2 * 46 * s, q.text.empty() ? 0.f : MeasureTextEx(schrift, q.text.c_str(), g, 0).x + 8), hoch = 46 * s + (q.text.empty() ? 0 : 34 * std::max(s, .8f) + 2);
        const bool formen = w.spielerzahl() > 1 && q.wer;
        q.m.x = std::clamp(q.m.x, br / 2 + 10, 1270 - br / 2), q.m.y = std::max(q.m.y, rufOben() + hoch);
        const Rectangle r{q.m.x - br / 2, q.m.y - hoch, br, hoch + 46 * s + (formen ? 12 : 0)};
        Vector2 war{}, jetzt{};
        bool kennt = false;
        for (auto& a : rufWar)
            if (!kennt && a.welche == q.welche && (a.text == q.text || a.wer == q.wer) && Vector2Distance(a.anker, q.m) < 130) war = a.ab, kennt = true;
        // auf dem Raster suchen, aber weich dorthin gleiten
        const Vector2 raster{roundf(war.x / 20) * 20, roundf(war.y / 20) * 20}, ab = freierFleck(r, kennt ? raster : Vector2{}, rufOben());
        jetzt = kennt ? Vector2{war.x + (ab.x - war.x) * zieht, war.y + (ab.y - war.y) * zieht} : ab;
        neu.push_back({q.m, jetzt, q.welche, q.wer, q.text});
        belegt.push_back({r.x + ab.x, r.y + ab.y, r.width, r.height});
        ringMalen(q, {q.m.x + jetzt.x, q.m.y + jetzt.y}, s, formen);
    }
    rufWar = std::move(neu);
}
struct FreiWort { const char* t; Vector2 m; float g; Color f; Vector2 ab; int takt; };
static std::vector<FreiWort> freiWorte;
static void freiText(const Welt& w, const char* t, Vector2 m, float g, Color f) {  // ein Wort an einem Ort, aber nie auf einer Figur
    for (auto& q : freiWorte)
        if (q.t == t) {
            q.m = m, q.f = f, q.takt = w.takt;
            return;
        }
    freiWorte.push_back({t, m, g, f, {}, w.takt});
}
static void freiBild(const Welt& w) {
    std::erase_if(freiWorte, [&](auto& q) { return q.takt != w.takt; });
    for (auto& q : freiWorte) {
        const float b = MeasureTextEx(schrift, q.t, q.g, 0).x;
        const Rectangle r{std::clamp(q.m.x, b / 2 + 10, 1270 - b / 2) - b / 2, std::max(q.m.y, rufOben()), b, q.g};
        q.ab = freierFleck(r, q.ab, rufOben());
        belegt.push_back({r.x + q.ab.x, r.y + q.ab.y, b, q.g});
        viewText(q.t, r.x + q.ab.x + b / 2, r.y + q.ab.y + 5 * sinf(float(w.takt) * .22f), q.g, q.f, 1);
    }
}
