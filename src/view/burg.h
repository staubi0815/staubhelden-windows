// Die Staubburg (Welt 4): Mauern, Bogenfenster, Banner und Fackeln rings um die begehbaren Flächen. Hinten stehen hohe Mauern, vorn und an den
// Seiten niedrige Brüstungen, damit nichts die Sicht verdeckt. Wird nur von view.cpp eingebunden.
struct Fackel {
    V2 pos;
    float y;
};
static std::vector<Fackel> bFackeln;
struct Zierde {  // Pyramide: 0 bis 4 Zeichen an der Wand, 5 Sarkophag, 6 Katze
    int art;
    V2 pos;
    float y, dreh;
};
static std::vector<Zierde> bZier;
// Mauerstück mit gestreckter Breite: So passt es genau in jede Lücke
static void mauer(std::vector<FV>& z, const char* name, V2 m, float dreh, float breit, float s = 1, float hoch = 0) {
    const float a = sinf(dreh), b = cosf(dreh);
    for (FV v : teilDatei(name)) {
        const float px = v.p[0] * breit, pz = v.p[2] * s, nx = v.n[0], nz = v.n[2];
        v.p[0] = b * px + a * pz + m.x, v.p[1] = v.p[1] * s + hoch, v.p[2] = -a * px + b * pz + m.z;
        v.n[0] = b * nx + a * nz, v.n[2] = -a * nx + b * nz;
        z.push_back(v);
    }
}
// frei(x, z): dort geht es weiter. ablage(p): Liste der Kachel, in die das Teil gehört
template <class Frei, class Ablage>
static void burgBauen(const LevelPlan& plan, Frei frei, Ablage ablage) {
    bFackeln.clear(), bZier.clear();
    int nr = 0;
    const bool sand = plan.pyramide;
    auto faerben = [&](std::vector<FV>& z, size_t ab) {  // aus grauem Stein wird warmer Sandstein
        for (; sand && ab < z.size(); ab++) z[ab].c[1] = (unsigned char)(float(z[ab].c[1]) * (plan.gruft ? .68f : .76f)), z[ab].c[2] = (unsigned char)(float(z[ab].c[2]) * (plan.gruft ? .96f : .48f));  // in der Gruft lila
    };
    for (auto& f : plan.boden)
        for (int s = 0; s < 4; s++) {
            const bool quer = s < 2;  // 0 hinten, 1 vorn, 2 links, 3 rechts
            const float von = quer ? f.a.x : f.a.z, bis = quer ? f.b.x : f.b.z;
            const float rand = s == 0 ? f.a.z : s == 1 ? f.b.z : s == 2 ? f.a.x : f.b.x, weg = s % 2 ? 1.f : -1.f;
            auto ort = [&](float t, float ab) { return quer ? V2{t, rand + weg * ab} : V2{rand + weg * ab, t}; };
            for (float t = von; t < bis - .4f;) {
                if (const V2 p = ort(t + .5f, .5f); frei(p.x, p.z)) {
                    t += 1;
                    continue;
                }
                float ende = t;
                while (ende < bis - .1f) {
                    const V2 p = ort(ende + .5f, .5f);
                    if (frei(p.x, p.z)) break;
                    ende = std::min(bis, ende + 1);
                }
                const int n = std::max(1, int((ende - t) / 4 + .5f));
                const float l = (ende - t) / n;
                for (int k = 0; k < n; k++, nr++) {
                    const V2 m = ort(t + (k + .5f) * l, s == 0 ? .5f : .28f);
                    auto& z = ablage(m);
                    const size_t ab = z.size();
                    if (s) {
                        mauer(z, "barrier", m, quer ? 0 : PI / 2, l / 4, s == 1 ? .62f : .8f), faerben(z, ab);
                        continue;
                    }
                    static const char* ART[5] = {"wall", "wall_archedwindow_gated", "wall", "wall_arched", "wall"};
                    mauer(z, l < 3 || sand ? "wall" : ART[nr % 5], m, 0, l / 4, .92f), faerben(z, ab);
                    if (l < 3) continue;
                    if (sand && nr % 5 != 2) {
                        if (nr % 5 == 0 || nr % 5 == 3) bZier.push_back({nr / 2 % 5, m + V2{0, .55f}, 2.05f, 0});
                        else bZier.push_back({nr % 5 == 4 ? 5 : 6, m + V2{0, .82f}, 0, nr % 5 == 4 ? 0 : .3f});
                        continue;
                    }
                    if (nr % 5 == 0) mauer(z, "banner_shield_yellow", m, 0, .9f, .9f);
                    if (nr % 5 == 2) bFackeln.push_back({m + V2{0, .95f}, 2.15f}), mauer(z, "torch_mounted", m + V2{0, .46f}, 0, 1.15f, 1.15f, 1.75f);
                    if (nr % 5 == 4) mauer(z, "banner_patternB_red", m, 0, .9f, .9f);
                }
                t = ende;
            }
        }
}
static void burgFackeln(V2 mitte, float T) {  // Flammen und Licht, nur im Bild
    for (auto& f : bFackeln) {
        if (const float x = f.pos.x - mitte.x; x < -17 || x > 17 + 18 * kSchwenk || fabsf(f.pos.z - mitte.z) > 15) continue;
        flammeBild(f.pos, f.y, .42f, T + f.pos.x * 7, 1);
        leuchte(f.pos + V2{0, 1.4f}, 7.5f, .8f);
    }
}
