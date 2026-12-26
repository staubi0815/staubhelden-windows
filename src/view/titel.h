// Startbild und Schriftzug „STAUBHELDEN“. Bilder und Breiten kommen aus tools/titel_backen.py. Nur für view.cpp
static Texture2D tTitel;
static void titelLaden() {
    tTitel = LoadTexture((ordner + "titel.png").c_str());
    GenTextureMipmaps(&tTitel);
    SetTextureFilter(tTitel, TEXTURE_FILTER_TRILINEAR);
}
constexpr float TI_BREIT[11] = {127, 150, 162, 157, 142, 152, 141, 131, 153, 141, 156};
constexpr float TI_MITTE = 157;  // so weit unter dem oberen Rand des Feldes liegt die Mitte der Buchstaben
constexpr float TI_GOLD = 1.35f, TI_FEGT = 2.05f;  // ab hier fallen die goldenen Buchstaben, ab hier fliegt der Staub weg
// Buchstaben von bis (ohne bis) um die Mitte m. ab: Sekunde, in der der erste fällt. bogen: äußere tiefer und geneigt
static void titelReihe(int von, int bis, Vector2 m, float g, float bogen, float zeit, float ab) {
    float halb = 0, x = 0;
    for (int i = von; i < bis; i++) halb += TI_BREIT[i] * g / 2;
    for (int i = von; i < bis; i++) {
        const float b = TI_BREIT[i] * g, q = (x + b / 2 - halb) / halb, t = zeit - ab - (i - von) * .09f;
        const float mx = m.x + x + b / 2 - halb;
        x += b;
        if (t <= 0) continue;
        const float faellt = 1 - std::min(1.f, t / .26f), nach = std::clamp((t - .26f) / .3f, 0.f, 1.f);
        const float platt = faellt > 0 ? 1.08f : 1 - .22f * sinf(nach * PI) * (1 - nach * .5f);  // beim Aufkommen kurz gestaucht
        const float my = m.y + q * q * halb * bogen * .5f - faellt * faellt * 420 +
                         (nach >= 1 ? 2.2f * g * sinf(zeit * 1.9f + i * .7f) : 0) + (1 - platt) * 80 * g;
        const Rectangle feld{i % 6 * 256.f, i / 6 * 320.f, 256, 320};
        const Rectangle ziel{mx, my, 256 * g * (2 - platt), 320 * g * platt};
        const Vector2 dreh{ziel.width / 2, TI_MITTE * g * platt};
        const float w = q * bogen * RAD2DEG;
        DrawTexturePro(tTitel, feld, ziel, dreh, w, mitA(WHITE, t * 8));
        // Alle paar Sekunden läuft ein Glanz von links nach rechts
        const float glanz = 1 - fabsf(fmodf(zeit + 1.2f, 5.f) * 9 - i - 1) * .7f;
        if (glanz > 0 && nach >= 1) {
            BeginBlendMode(BLEND_ADDITIVE);
            DrawTexturePro(tTitel, feld, ziel, dreh, w, mitA({255, 240, 210, 255}, glanz * .34f));
            EndBlendMode();
        }
    }
}
// Das Startbild erzählt das Spiel in drei Sekunden: Alles liegt unter Staub, dann holt Runa aus, das Gold fällt herein
// und die Wiese wird wieder bunt. Zwei Knochlinge stehen im Weg und zerfallen
void viewTitel(const Einstellung& e, float zeit, int art) {
    static float war = 0;
    static bool gefegt = false;
    static Bild kn[2];
    if (zeit < war || zeit < .05f) gefegt = false, eff.clear();
    const int takte = std::clamp(int((zeit - war) * 60 + .5f), 1, 6);
    war = zeit;
    auf.clear(), baender.clear(), worte.clear(), lagen.clear();
    kam.up = {0, 1, 0};
    const float nah = std::min(1.f, zeit / 3.2f), sanft = nah * nah * (3 - 2 * nah);
    kam.target = {0, 2.9f, 1};
    kam.position = {0, 3.1f, 9.8f - .7f * sanft};  // näher dran als sonst: Weiter hinten stehen schon Büsche im Bild
    kam.fovy = 50;
    if (art == 2) kam.target = {0, 1.15f, 1.4f}, kam.position = {0, 2.2f, 9.2f}, kam.fovy = 30;  // Bild fürs Symbol: Gesichter oben, unten kommt der Schriftzug hin
    const float seit = zeit - TI_FEGT;
    // Pimm, Runa, Finn, Tamo
    struct Steht { int held; float x, z, blick; };
    static const Steht REIHE[4] = {{1, -3.3f, .9f, .22f}, {0, -1.15f, 1.7f, .08f}, {2, 1.15f, 1.7f, -.08f}, {3, 3.3f, .9f, -.22f}};
    static const Steht ENG[4] = {{1, -1.25f, .4f, .16f}, {0, 0, 2, 0}, {2, 1.25f, .4f, -.16f}, {3, 30, 0, 0}};
    for (auto& s : art == 2 ? ENG : REIHE) {
        auto& f = figurVon(s.held);
        const float holt = zeit - (TI_FEGT - .35f);
        const char* tut = seit > 1 ? "Cheer" : "Idle";
        float bild = zeit * 24 + s.held * 7;
        bool rund = true;
        if (s.held == 0 && holt > 0 && holt < 1.1f) tut = "2H_Melee_Attack_Spin", bild = holt * 34, rund = false;
        if (s.held == 1 && holt > 0 && holt < 1.1f) tut = "Spellcast_Raise", bild = holt * 26, rund = false;
        const float hops = seit > 1 ? .22f * std::max(0.f, sinf((zeit * 5 + s.held * 1.7f))) : 0;
        pose(f, bSp[s.held], f.finde(tut), bild, rund);
        ein(f, bSp[s.held], {s.x, s.z}, hops, {sinf(s.blick), cosf(s.blick)}, 1.2f, WHITE, 0, 0);
    }
    for (int k = 0; k < 2; k++) {
        const V2 p{k ? 5.6f : -5.6f, -.4f};
        if (seit < .22f) {
            auto& f = fig[3];
            pose(f, kn[k], f.finde(seit > -.3f ? "Hit_A" : "Taunt"), seit > -.3f ? (seit + .3f) * 24 : zeit * 24 + k * 9, seit <= -.3f);
            ein(f, kn[k], p, 0, {k ? -.6f : .6f, .8f}, 1.15f, WHITE, 0);
        }
    }
    if (seit > 0 && !gefegt) {
        gefegt = true;
        for (int r = 0; r < 3; r++) plus(FA::Ring, {0, 1.6f}, .3f, 5.f + r * 4, 34 + r * 8.f, {255, 226, 130, 255});
        for (int n = 0; n < 34; n++) {
            const float a = zf() * 2 * PI, v = .07f + zf() * .1f;
            plus(FA::Staub, V2{sinf(a), cosf(a)} * 1.4f + V2{0, 1.4f}, .3f + zf(), .6f + zf() * .7f, 40 + zf() * 26, {206, 176, 246, 255}, {sinf(a) * v, .02f + zf() * .03f, cosf(a) * v}, zf() * 360);
        }
        for (float s : {-5.6f, 5.6f})
            for (int n = 0; n < 16; n++)
                plus(FA::Staub, {s + zf() - .5f, zf() * .6f - .5f}, .3f + zf() * 1.5f, .5f + zf() * .5f, 34 + zf() * 24, {226, 208, 248, 255}, {(s > 0 ? .04f : -.04f) * zf(), .01f + zf() * .03f, zf() * .03f - .015f}, zf() * 360);
    }
    if (seit > 0 && int(zeit * 60) % 9 < takte)  // danach glitzert es noch hier und da
        plus(FA::Funke, {zf() * 15 - 7.5f, zf() * 5 - 1.5f}, .3f + zf() * 2.4f, .16f + zf() * .14f, 46, {255, 236, 150, 255}, {0, .012f, 0});
    for (int n = 0; n < takte; n++)
        for (auto& q : eff) q.t++, q.p = Vector3Add(q.p, q.v), q.v = Vector3Scale(q.v, .96f);
    eff.erase(std::remove_if(eff.begin(), eff.end(), [](auto& q) { return q.t >= q.dauer; }), eff.end());
    uhr();
    lampenZahl = 0;
    const float alt = front[SCHLEIER - 1];
    front[SCHLEIER - 1] = std::clamp(seit * 17, 0.f, 60.f);
    szene(nullptr, e);
    front[SCHLEIER - 1] = alt;
    kMitte = {};
    kam.fovy = 30;
    if (art == 2) return;
    titelReihe(0, 5, {640, 116}, .74f, .1f, zeit, .35f);
    titelReihe(5, 11, {640, 262}, .84f, .1f, zeit, TI_GOLD);
    if (zeit > 3) {
        const float a = .72f + .28f * sinf(zeit * 3.4f);
        DrawRectangleRounded({640 - 150, 652, 300, 50}, .5f, 8, mitA({40, 30, 62, 200}, std::min(1.f, zeit - 3)));
        viewTasten(art ? "A drücken" : "Controller verbinden", 640, 661, 32, mitA(WHITE, std::min(a, zeit - 3)), 1);
    }
}
