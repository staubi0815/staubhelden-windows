// Kostüme: Namen und die Spur, die die besonderen hinter sich herziehen. Teil von view.cpp.
static const char* const KLEIDNAME[KOSTUEME + 1] = {"Wie immer", "Blumen und Tiere", "Abenteurer", "Sterne", "Gold", "Biene", "Eis", "Feuer", "Schattendrache", "Hofnarr", "Champion"};
static void kleidTakt(const Welt& w) {
    if (viewRuhig) return;
    for (int i = 0; i < MAX_SPIELER; i++) {
        const auto& p = w.sp[size_t(i)];
        const int k = viewKostuem[i];
        static V2 war[MAX_SPIELER];
        const bool laeuft = laenge(p.pos - war[i]) > .03f;
        war[i] = p.pos;
        if (!p.aktiv || k < 5 || p.z == SZ::Blase || !laeuft || (w.takt + i * 3) % (k == 7 ? 4 : 6)) continue;
        const V2 o = p.pos - p.blick * .35f + V2{(zf() - .5f) * .6f, (zf() - .5f) * .3f};
        const float y = p.y + .35f + .8f * zf();
        const int n = w.takt / 6 % 3;
        if (k == 5) plus(FA::Funke, o, y, .3f, 34, n ? Color{255, 214, 84, 255} : Color{255, 246, 190, 255}, {0, .012f, 0});
        else if (k == 6) plus(FA::Funke, o, y + .3f, .34f, 40, n ? Color{214, 242, 255, 255} : Color{130, 200, 255, 255}, {(zf() - .5f) * .02f, -.004f, 0});
        else if (k == 7) plus(FA::Funke, o, y, .42f, 26, n == 0 ? Color{255, 232, 110, 255} : n == 1 ? Color{255, 150, 50, 255} : Color{240, 80, 44, 255}, {0, .034f, 0});
        else if (k == 8) plus(n ? FA::Staub : FA::Funke, o, y - .1f, n ? .5f : .4f, 36, n ? Color{92, 60, 140, 150} : Color{255, 110, 214, 255}, {0, .012f, 0});
        else if (k == 9) plus(FA::Funke, o, y + .4f, .36f, 40, n == 0 ? Color{244, 84, 150, 255} : n == 1 ? Color{60, 206, 206, 255} : Color{255, 214, 84, 255}, {(zf() - .5f) * .05f, .03f, 0});
        else plus(FA::Stern, o, y, .26f, 34, {255, 220, 100, 255}, {0, .012f, 0});
    }
}
