// 4-4: Die lange Tafel. Hier ist die Welt groß gebaut, damit die Helden winzig wirken. Nur für view.cpp
struct Kerze {
    V2 pos;
    float g;
};
static std::vector<Kerze> bKerzen;
// Tischtuch über allen Flächen der Tafel, dahinter ein Streifen für das riesige Gedeck. Unten liegt tief der Küchenboden
template <class Geh, class Ablage>
static void tafelBauen(const LevelPlan& plan, Geh geh, Ablage ablage) {
    bKerzen.clear();
    constexpr float Z = .5f, HINTEN = 4.f, VORN = .5f;
    std::vector<Flaeche> tuch;
    V2 a{1e9f, 1e9f}, b{-1e9f, -1e9f};
    for (auto& f : plan.boden)
        if (f.a.x >= plan.tischAb) {
            const bool koch = std::any_of(plan.kampf.begin(), plan.kampf.end(), [&](auto& k) { return k.spiel == SA::Teller && k.f.drin(f.mitte()); });
            const bool erste = f.a.x < plan.tischAb + .1f;
            tuch.push_back({{f.a.x - (erste ? 0 : VORN), f.a.z - (koch ? 1.f : HINTEN)}, {f.b.x + VORN, f.b.z + VORN}});
            a = {std::min(a.x, tuch.back().a.x), std::min(a.z, tuch.back().a.z)}, b = {std::max(b.x, tuch.back().b.x), std::max(b.z, tuch.back().b.z)};
        }
    if (tuch.empty()) return;
    auto auf = [&](float x, float z) { return std::any_of(tuch.begin(), tuch.end(), [&](auto& f) { return f.drin({x, z}); }); };
    const int nx = int((b.x - a.x) / Z + .5f), nz = int((b.z - a.z) / Z + .5f);
    auto farbe = [&](int i, int k) -> int {  // -1 nichts, 0/1 Tuch, 2 Streifen am Rand
        const float x = a.x + (i + .5f) * Z, z = a.z + (k + .5f) * Z;
        if (!auf(x, z)) return -1;
        if (!geh(x, z)) return geh(x + Z, z) || geh(x - Z, z) || geh(x, z + Z) || geh(x, z - Z) ? 2 : 3;
        return (int(floorf(x / 2)) + int(floorf(z / 2))) & 1;
    };
    static const Color TUCH[4] = {{62, 116, 128, 255}, {70, 125, 137, 255}, {250, 236, 206, 255}, {50, 96, 110, 255}};
    for (int k = 0; k < nz; k++)
        for (int i = 0; i < nx;) {
            const int c = farbe(i, k);
            int e = i + 1;
            while (e < nx && e - i < 32 && farbe(e, k) == c) e++;
            if (c >= 0) {
                const float x0 = a.x + i * Z, x1 = a.x + e * Z, z0 = a.z + k * Z, z1 = z0 + Z;
                auto& v = ablage(V2{x0, z0});
                for (auto [x, z] : {std::pair{x0, z0}, {x0, z1}, {x1, z1}, {x0, z0}, {x1, z1}, {x1, z0}}) v.push_back({{x, .02f, z}, {0, 1, 0}, {0, 0}, {TUCH[c].r, TUCH[c].g, TUCH[c].b, 255}});
            }
            i = e;
        }
    auto kante = [&](V2 m, float dreh, float l) { mauer(ablage(m), "ta_kante", m, dreh, l / 4); };
    for (int k = 0; k < nz; k++)  // vorn hängt das Tuch mit Fransen herunter
        for (int i = 0; i < nx;) {
            auto rand = [&](int q) { return farbe(q, k) >= 0 && (k + 1 >= nz || farbe(q, k + 1) < 0); };
            int e = i;
            while (e < nx && e - i < 8 && rand(e)) e++;
            if (e > i) kante({a.x + (i + e) * .5f * Z, a.z + (k + 1) * Z}, 0, (e - i) * Z);
            i = std::max(e, i + 1);
        }
    for (int i = 0; i < nx; i++)
        for (int s : {-1, 1})
            for (int k = 0; k < nz;) {
                auto rand = [&](int q) { const int n = i + s; return farbe(i, q) >= 0 && (n < 0 || n >= nx || farbe(n, q) < 0); };
                int e = k;
                while (e < nz && e - k < 8 && rand(e)) e++;
                if (e > k && a.x + i * Z > plan.tischAb + 1) kante({a.x + (i + (s > 0)) * Z, a.z + (k + e) * .5f * Z}, s * PI / 2, (e - k) * Z);
                k = std::max(e, k + 1);
            }
    static const struct { const char* n; float g, dreh, z; } WAS[] = {{"ta_becher", 1, .3f, 0}, {"ta_teller", .62f, 0, .1f}, {"ta_kerze", .85f, 0, 0}, {"ta_brot", .95f, .25f, 0}, {"ta_salz", 1.1f, .4f, 0}, {"ta_gabel", .8f, .1f, .5f}, {"ta_wuerfel", 1.6f, .5f, 0}, {"ta_becher", .85f, 2.2f, 0}, {"ta_kerze", 1, 0, 0}, {"ta_messer", .8f, -.1f, .5f}, {"ta_loeffel", .8f, .15f, .5f}};
    for (auto& g : plan.gedeck) {
        teil(ablage(g.pos), g.was.c_str(), g.pos.x, g.pos.z, g.dreh, g.groesse);
        if (g.was == "ta_kerze") bKerzen.push_back({g.pos, g.groesse});
    }
    int nr = 0;
    for (float x = plan.tischAb + 3; x < b.x - 2; x += 5.1f) {  // das Gedeck steht hinten wie eine Mauer
        float z = 1e9f;
        for (float q = a.z; q < b.z; q += Z)
            if (geh(x - 2, q) || geh(x, q) || geh(x + 2, q)) { z = q; break; }
        if (z > 1e8f || !auf(x - 2.4f, z - 3.f) || !auf(x + 2.4f, z - 3.f)) continue;
        const auto& t = WAS[nr++ % std::size(WAS)];
        const V2 o{x, z - 2.1f + t.z};
        teil(ablage(o), t.n, o.x, o.z, t.dreh, t.g);
        if (std::string(t.n) == "ta_kerze") bKerzen.push_back({o, t.g});
    }
}
static void tafelKerzen(V2 mitte, float T) {
    for (auto& q : bKerzen) {
        if (fabsf(q.pos.x - mitte.x) > 19) continue;
        flammeBild(q.pos, 3.95f * q.g, .6f * q.g, T + q.pos.x * 7, 1), leuchte(q.pos + V2{0, 1.6f}, 8, .8f);
    }
}
