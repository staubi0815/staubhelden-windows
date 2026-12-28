// Antwort auf eine Taste: Hat es geklappt, leuchtet sie grün auf und macht Bling. Hat es nicht geklappt, kommt ein rotes X. Darunter steht, was daraus wird.
// Für Bosse und besondere Aufgaben, nicht für Truhen und Krüge. Teil von view.cpp
int viewAntwort = 0;  // 1: Bling, 2: rotes X, für den Klang
struct Antwort {
    bool gut = true;
    char taste = 'A';  // 'S': ohne Taste, nur Haken oder X
    std::string folge;
    V2 ort;
    float hoch = 2.6f;
    int t = 0;
};
static float rufMass(), rufOben();  // ringe.h
static Vector2 freierFleck(Rectangle r, Vector2 war, float oben);
static void formReihe(int wer, float x, float y, float r, float a);
static void belegen(Rectangle r);
static int antwortLang(const Antwort& a) {  // so lange bleibt sie stehen: lange genug zum Lesen, ohne Wort nur kurz
    if (a.folge.empty()) return rufMass() < .8f ? 48 : 70;
    return std::max(80, 14 + 16 * (1 + int(std::count(a.folge.begin(), a.folge.end(), ' '))));
}
static std::array<Antwort, 5> antwort;  // je Held eine, die letzte über dem Boss
static std::array<bool, 5> antwortDa{};
static std::array<int, 4> antwortWartet{}, sprungWartet{};  // gedrückt, aber noch ist nichts passiert
static std::array<char, 4> antwortTaste{};
static std::array<Eingabe, 4> antwortVorher{};
static std::array<bool, 4> sprungOben{};
static std::array<int, 4> hartRuhe{};  // „zu hart" sagt er nicht bei jedem Schlag
static int antwortZuletzt = 0, bandGut = 0, bandT = 0;  // Zeichen am Hinweisband: 1 ausgewichen, -1 getroffen
static bool bossSchlug = false, bossTraf = false;
static void antwortLeer() { antwortDa.fill(false), antwortWartet.fill(0), sprungWartet.fill(0), hartRuhe.fill(0), bandT = 0, bossSchlug = bossTraf = false; }
static void antworte(int wer, bool gut, char taste, std::string folge, V2 ort, float hoch = 2.6f) {
    const size_t k = wer >= 0 && wer < 4 ? size_t(wer) : 4;
    auto& a = antwort[k];
    if (antwortDa[k] && a.t < 24 && a.gut && !gut) return;  // ein Erfolg wird nicht gleich wieder überdeckt
    if (antwortDa[k] && a.t < 50 && !gut && !a.gut && a.folge == folge) return;
    a = {gut, taste, std::move(folge), ort, hoch, 0}, antwortDa[k] = true;
    if (k < 4) antwortWartet[k] = 0;
    viewAntwort |= gut ? 1 : 2;
}
static bool antwortMensch(const Welt& w, int i) { return i >= 0 && i < 4 && w.sp[size_t(i)].aktiv && !w.sp[size_t(i)].computer && viewArt[i]; }
static int antwortNah(const Welt& w, V2 o, float weit) {  // wer dort steht
    int best = -1;
    for (int i = 0; i < 4; i++)
        if (antwortMensch(w, i) && laenge(w.sp[size_t(i)].pos - o) < weit) weit = laenge(w.sp[size_t(i)].pos - o), best = i;
    return best;
}
struct WinkWort {
    char taste;
    const char* text;
};
static const WinkWort WINKWORT[WINKE] = {  // in der Reihenfolge von Wink in sim.h
    {'B', "Eine Lücke! Hüpfen!"}, {'A', "Hau den Fels weg!"}, {'A', "Zu hoch zum Hüpfen! Hau ihn weg"}, {'S', "Balken! Gleis wechseln"},
    {'B', "Erst ganz am Rand springen!"}, {'S', "Schneller! Die Lava kommt"}, {'S', "Aus dem roten Kreis!"},
    {'Y', "Erst zuschauen!"}, {'Y', "Der ist schon vergeben!"}, {'Y', "Näher an einen Krug!"}, {'A', "Erst Luft holen!"},
    {'Y', "Hol dir einen Eimer!"}, {'X', "Der Topf ist noch nicht voll!"}, {'Y', "Hier liegt nichts!"}, {'A', "Das mag er nicht!"},
    {'B', "Zu schwer zum Springen!"}, {'A', "Geh ans Steuer, an die Kanone oder zum Leck!"}, {'A', "Erst Sand holen!"}, {'A', "Hier ist es schon fest!"},
    {'A', "Erst den Eimer ausleeren!"}, {'S', "Hoch und runter lenken!"}, {'A', "Bring die Kugel zur Kanone!"}, {'Y', "Geh zu einer Säule!"}, {'A', "Schütt ihn am Wall aus!"}, {'A', "Länger halten, dann loslassen!"},
    {'A', "Zu früh!"}, {'A', "Schweif voll! Zur Laterne!"}, {'S', "Mit Funkel nur gehen!"}, {'Y', "Y länger halten!"}, {'A', "Näher an den Bach!"}, {'B', "Damit kannst du nicht springen!"},
    {'A', "Pst! Nur schleichen!"}, {'B', "Pst! Nicht hüpfen!"}, {'A', "Nicht hauen, dagegenlaufen!"}, {'A', "Erst ganz hinauf!"}, {'A', "Beide Hände voll!"},
    {'Y', "Noch näher heran!"}, {'S', "Lauf zum Krebskind hin!"}, {'Y', "Nimm einen Glutbrocken daneben!"}, {'S', "Erst das Krebskind ins Nest!"},
    {'S', "Bleib an der Quelle, bis er voll ist!"}, {'A', "Er ist satt! Jetzt draufhauen!"}, {'A', "Sein Maul ist zu! Warte noch"}
};
static void antwortEreignis(const Welt& w, const Ereignis& e) {
    if (!w.level || viewRuhig) return;
    const int wer = int(e.wert);
    auto ja = [&](char taste, std::string t) { if (antwortMensch(w, wer)) antworte(wer, true, taste, std::move(t), w.sp[size_t(wer)].pos); };
    auto nein = [&](char taste, std::string t) { if (antwortMensch(w, wer)) antworte(wer, false, taste, std::move(t), w.sp[size_t(wer)].pos); };
    auto alle = [&](std::string t, float hoch = 3.4f) { antworte(-1, true, 'S', std::move(t), e.pos, hoch), antwortZuletzt = int(w.takt), antwortWartet.fill(0); };
    const bool dran = w.boss.z != BZ::Auftritt && w.boss.z != BZ::Wandel && w.boss.z != BZ::Befreit;
    auto hart = [&](int i, const char* t) {
        if (!antwortMensch(w, i) || (w.bossKampf() && !dran) || hartRuhe[size_t(i)] > 0) return;
        hartRuhe[size_t(i)] = 240, antworte(i, false, 'A', t, w.sp[size_t(i)].pos);
    };
    switch (e.art) {
        case EA::Schmerz:
            if (const int i = antwortNah(w, e.pos, .6f); i >= 0) {
                bossTraf = true;
                if (sprungWartet[size_t(i)] > 0) sprungWartet[size_t(i)] = 0, antworte(i, false, 'B', sprungOben[size_t(i)] ? "Zu früh gesprungen!" : "Nicht gesprungen!", w.sp[size_t(i)].pos);
            }
            break;
        case EA::BossWirkt: bossSchlug = w.bossKampf(); break;
        case EA::Abprall:
            if (const int i = antwortNah(w, e.pos, 3.2f); i >= 0 && w.bossKampf() && w.sp[size_t(i)].z == SZ::Angriff) hart(i, "Prallt ab!");
            break;
        case EA::SchildKling: if (!w.zielFest()) hart(int(e.wert), "Schild! Kurz warten!"); break;
        case EA::HagelZurueck: ja('A', "Zurückgeschlagen!"); break;
        case EA::RitterKlonk: hart(int(e.wert), "Prallt ab! Korn zurückschlagen!"); break;
        case EA::RitterKnackt:
            if (const int i = int(e.nach.x); antwortMensch(w, i)) antworte(i, true, 'A', "Geknackt! Draufhauen!", w.sp[size_t(i)].pos);
            break;
        case EA::KornLaedt: ja('S', "Geladen!"); break;
        case EA::KanoneKlack: nein('Y', e.nach.x < 1.5f ? "Erst laden!" : "Keiner zielt!"); break;
        case EA::KanoneTrifft:
            if (const int i = int(e.nach.x); antwortMensch(w, i)) antworte(i, true, 'Y', "Treffer!", w.sp[size_t(i)].pos);
            break;
        case EA::KanoneDaneben: nein('Y', "Daneben! Auf die offene Luke!"); break;
        case EA::GoldZurueck: ja('A', "Zurückgeschlagen!"); break;
        case EA::BaumTreffer: alle(e.wert > 0 ? TextFormat("Treffer! Noch %d", int(e.wert)) : "Treffer! Geschafft!"); break;
        case EA::PanzerAb: {
            const auto& z = ZIELWORTE[size_t(std::clamp(int(e.nach.x) / 10, 0, ZIELARTEN - 1))];
            const int n = int(e.nach.x) % 10, soll = int(e.nach.z);
            const auto t = std::string(z.ja) + (n < soll ? TextFormat(" Noch %d", soll - n) : "");
            z.taste == 'A' && antwortMensch(w, wer) ? ja('A', t) : alle(t);
            break;
        }
        case EA::ZielNein: nein('A', e.nach.z > 0 ? "Nicht hauen! Zusammenlocken" : zielNein(int(e.nach.x))); break;
        case EA::SchlRumst: if (e.nach.x > 0) nein('B', "Drüberspringen!"); break;
        case EA::SeilZug: ja('Y', e.nach.x > .5f ? "Das Seil ist stramm!" : "Das Tor geht auf!"); break;
        case EA::InsHeu: alle("Er steckt im Heu!"); break;
        case EA::Los: {
            const int freund = int(e.nach.x);
            if (freund >= 0 && antwortMensch(w, freund)) antworte(freund, true, 'A', "Befreit!", w.sp[size_t(freund)].pos);
            else ja('A', "Frei!");
            break;
        }
        case EA::MumieDreht:
            if (const int i = antwortNah(w, e.pos, 3.4f); i >= 0) antworte(i, true, 'Y', "Sie dreht sich!", w.sp[size_t(i)].pos);
            break;
        case EA::WurfFliegt:
            if (const int i = int(e.nach.x); antwortMensch(w, i)) antworte(i, true, 'Y', "Guter Wurf!", w.sp[size_t(i)].pos);
            break;
        case EA::WippeFliegt: ja('S', "Und hoch!"); break;
        case EA::WippeLeer: nein('S', "Da sitzt noch keiner!"); break;
        case EA::IrrRichtig:
            if (const int i = int(e.nach.x); antwortMensch(w, i)) antworte(i, true, 'S', "Richtig!", w.sp[size_t(i)].pos);
            break;
        case EA::IrrFalsch:
            if (const int i = int(e.nach.x); antwortMensch(w, i)) antworte(i, false, 'S', "Geflunkert!", w.sp[size_t(i)].pos);
            break;
        case EA::KnKnoten: ja('S', "Verknotet! Draufhauen!"); break;
        case EA::EchoJa: ja('Y', "Richtig!"); break;
        case EA::EchoNein: nein('Y', "Der war nicht dran!"); break;
        case EA::KroeteKegelt: ja('A', "Weggekegelt!"); break;
        case EA::BsPlatsch: ja('A', e.nach.x > 2.5f ? "Oma Unk ist baden!" : "Platsch!"); break;
        case EA::NbHat: ja('Y', "Du leuchtest! Dreh dich zu den Geistern"); break;
        case EA::NbBlitz: e.nach.x > 0 ? ja('A', TextFormat("%d geblendet!", int(e.nach.x))) : nein('A', "Kein Geist im Licht"); break;
        case EA::NbLeer: nein('A', "Sie glimmt noch!"); break;
        case EA::KrokoHaelt: ja('Y', "Festgehalten! Jetzt draufhauen!"); break;
        case EA::KrokoFrueh: nein('Y', "Zu früh! Erst zuschnappen lassen"); break;
        case EA::KrokoLos: nein('Y', "Losgezappelt!"); break;
        case EA::GwHatschi:
            if (e.nach.x > 0) nein('S', "Lauf unter dem Staub weg!");
            break;
        case EA::LoLeer: nein('A', "Leer!"); break;
        case EA::FmHapps: ja('A', e.nach.x == 1 ? "Zählt dreifach!" : ""); break;
        case EA::FmDaneben: nein('A', "Daneben!"); break;
        case EA::FmPlumps: alle("Plumps! Das reicht für alle!"); break;
        case EA::FmRutscht: nein('A', "Abgerutscht! Trefft ihn zusammen"); break;
        case EA::KeWackelt: ja('A', "Sie wackelt! Gleich noch eine!"); break;
        case EA::SxFast:
        case EA::SxRichtig: {
            const int i = int(e.nach.x);  // nach.z: so viele Säulen gibt es
            if (antwortMensch(w, i)) antworte(i, e.art == EA::SxRichtig, 'Y', e.art == EA::SxRichtig ? "Richtig!" : std::string(TextFormat(wer == 1 ? "%d von %d stimmt" : "%d von %d stimmen", wer, int(e.nach.z))), w.sp[size_t(i)].pos);
            break;
        }
        case EA::BuBricht: antwortDa.fill(false), alle("Krach! Die Platte ist durch!"); break;
        case EA::BuStampft:
            if (e.nach.z < .5f) nein('A', "Erst noch Edelsteine sammeln!");
            else if (e.nach.z < 1.5f && w.spielerzahl() > 1) ja('A', "Jetzt noch ein Freund!");
            break;
        case EA::RiesenDruck:
            if (e.nach.x < .5f) nein('B', "Erst beim Landen!");
            break;
        case EA::RiesenAllein:
            if (e.nach.x > 1.5f) nein('B', "Nur einer! Alle beide zugleich");
            else nein('B', "Dazu braucht es zwei!");
            break;
        case EA::RiesenFliegt: alle("Zusammen! Huiiii!"); break;
        case EA::SchneckeFaellt:
            if (const int i = antwortNah(w, e.pos, 4); i >= 0 && laenge(w.sp[size_t(i)].pos - e.pos) > SN_R + .4f) antworte(i, true, 'A', "Sie steckt fest: draufhauen!", w.sp[size_t(i)].pos);
            break;
        case EA::FrachtRichtig:
            if (wer >= 0) ja('Y', "Richtig gestellt!");
            break;
        case EA::FrachtFalsch: antworte(-1, false, 'Y', "Diese Weiche hat keiner gehalten!", e.pos, 3.2f); break;
        case EA::FrachtRums: alle("Der Felsen ist weg!"); break;
        case EA::KarreKippt:
            if (const int i = antwortNah(w, e.pos, 4); i >= 0) antworte(i, true, 'A', "Umgekippt: draufhauen!", w.sp[size_t(i)].pos);
            break;
        case EA::KarreKlonk: hart(wer, "Prallt an der Karre ab!"); break;
        case EA::BtKlingt:
            if (e.nach.z > .5f) ja('A', "Sie hat es gehört! Lauf weg!");
            break;
        case EA::LfNimmt: ja('S', "Eine Glühmuschel! Bring sie zur Lampe"); break;
        case EA::LfFutter: ja('S', "Die Lampe leuchtet wieder heller!"); break;
        case EA::BtDumpf: nein('A', "Die ist verbogen. Nimm eine andere!"); break;
        case EA::BtTrifft:
            if (e.nach.x > .5f) nein('S', "Nach dem Läuten schneller weg!");
            break;
        case EA::BtSteckt: alle("Sie steckt fest! Hinten draufhauen!"); break;
        case EA::PsErwischt:
            if (wer < 0) antworte(-1, false, 'S', "Einer hat gewackelt! Alle stillstehen", e.pos, 3.4f);
            else nein('S', "Erwischt! Früher loslassen");
            break;
        case EA::PsBringt: ja('S', "Weich! Das gefällt ihm"); break;
        case EA::PsFertig: alle("Er schmatzt und lächelt!"); break;
        case EA::DeckeFasst: ja('Y', "Festhalten und zusammen ziehen!"); break;
        case EA::DeckeSpannt: nein('Y', "Straff! Erst muss der andere nach"); break;
        case EA::WinkNein:
            if (const int k = int(e.nach.x); k >= 0 && k < WINKE) nein(e.nach.z > 0 ? 'A' : WINKWORT[k].taste, WINKWORT[k].text);
            break;
        case EA::TpStreift: {  // alle zusammen hängen zu tief
            bool mensch = false;
            for (int i = 0; i < 4; i++) mensch |= antwortMensch(w, i);
            if (mensch) antworte(-1, false, 'S', e.wert > .5f ? "Zu tief! Der Sand zupft einen Faden heraus" : "Zu tief! Mit B Schwung holen", e.pos, w.teppich.y + 3);
            break;
        }
        case EA::EiSchwer: nein('B', "Zu schwer zum Springen!"); break;
        case EA::DfFaellt: {  // warum er herunterfiel
            const int art = w.flug.art;
            nein(art == DF_HICKS ? 'B' : art == DF_KURVE ? 'S' : 'Y', art == DF_HICKS ? "Über die Welle springen!" : art == DF_KURVE ? "Lauf gegen die Kurve!" : art == DF_STURZ ? "An einer Zacke festhalten!" : "Festhalten, wenn er niest!");
            break;
        }
        case EA::FwLeer: nein('A', "Die Rakete lädt noch!"); break;
        case EA::HuRichtig:
        case EA::HuFalsch:  // das Wort steht schon am Krug
            if (antwortMensch(w, wer)) viewAntwort |= e.art == EA::HuRichtig ? 1 : 2;
            break;
        case EA::IgelPieks: hart(wer, "Pieks! Erst müssen die Stacheln weg"); break;
        case EA::IgelSchiesst:
            if (const int i = antwortNah(w, e.pos, 5.5f); i >= 0 && w.sp[size_t(i)].y > .3f) antworte(i, true, 'B', "Drübergesprungen!", w.sp[size_t(i)].pos);
            break;
        case EA::GkZuDick: nein('S', "Zu schwer! Noch ein Hut daneben"); break;
        case EA::SchwarmFaellt: alle("Sie liegen! Draufhauen!"); break;
        case EA::KroneHat: ja('S', "Krone! Jetzt zwischen die beiden!"); break;
        case EA::KroneWeg: nein('S', "Die Krone ist weg!"); break;
        case EA::KroneBonk: alle(e.wert < 1 ? "Beide schwindlig: draufhauen!" : TextFormat("Bonk! Noch %d-mal", int(e.wert))); break;
        case EA::YetiSchmilzt:
            if (!w.zielFest()) alle("Sein Pelz schmilzt: draufhauen!"); break;
        case EA::YetiFeuer:
            if (const int i = antwortNah(w, e.pos, 3); i >= 0) antworte(i, true, 'Y', "Das Feuer brennt!", w.sp[size_t(i)].pos);
            break;
        case EA::RiKopf: ja('A', "Kopf getroffen!"); break;
        case EA::RiStolpert: if (!w.zielFest()) alle("Er stolpert: draufhauen!"); break;
        case EA::RiKling: hart(wer, "Harte Rüstung! Von hinten!"); break;
        case EA::GoZurueck: ja('A', "Zurückgeschlagen!"); break;
        case EA::FassTrifft: ja('A', "Volltreffer!"); break;
        case EA::BumerangZurueck: ja('A', "Zurückgeschlagen!"); break;
        case EA::BumerangBonk: alle("Bonk! Draufhauen!"); break;
        case EA::KlPlatsch: e.nach.x > 0 ? ja('A', "Mitten ins Gesicht!") : nein('A', "Daneben!"); break;
        case EA::RuHapps: ja('A', TextFormat("Happs! %d von %d", int(e.nach.x), int(e.nach.z))); break;
        case EA::EiGiesst:
            if (e.nach.z > 0) nein('A', "Weiter vorn gießen, am Ende vom Steg!");
            break;
        case EA::RuBaeh: nein('A', "Bäh! Er will Melonen"); break;
        case EA::RuSatt: alle("Satt und müde: draufhauen!"); break;
        case EA::RkPackt: ja('Y', "Gepackt! Weiter rütteln"); break;
        case EA::RkMerkt: nein('Y', "Sie sieht dich! Ein anderer muss ran"); break;
        case EA::RkStaub: ja('Y', "Ausgeschüttelt!"); break;
        case EA::RkKichert: ja('A', "Gekitzelt!"); break;
        case EA::KzFasst: ja('Y', "Festhalten!"); break;
        case EA::KzSchlaeft: alle(e.nach.x < e.nach.z ? "Eingeschlafen!" : "Knarz wackelt: an die Kordeln!"); break;
        case EA::GrSteckt: e.wert >= 0 && antwortMensch(w, wer) ? ja('S', "Super gelockt! Sie steckt fest") : alle("Die Faust steckt fest!"); break;
        case EA::GrDaneben: antworte(antwortMensch(w, wer) ? wer : -1, false, 'S', "Auf Stein! Lockt sie aufs Moos", antwortMensch(w, wer) ? w.sp[size_t(wer)].pos : e.pos); break;
        case EA::GrKichert: ja('Y', "Hihihi! Weiter kitzeln!"); break;
        case EA::GrDrueber: ja('B', "Drüber!"); break;
        case EA::GrStolpert: nein('B', "Nicht gesprungen!"); break;
        case EA::DnHaelt: alle(e.nach.z > 0 ? "Fast alle stehen noch. Das gilt!" : "Gehalten!", 1.5f); break;
        case EA::DnWeiter: antworte(-1, false, 'S', e.nach.x > 0 ? "Ein Haus ist gerutscht. Noch einmal!" : "Lauft dorthin, wo es hochgeht!", e.pos, 1.5f); break;
        case EA::GmKlemmt: e.wert >= 0 ? ja('Y', "Festhalten!") : alle("Das Maul klemmt: draufhauen!"); break;
        case EA::GmFrueh: nein('Y', "Zu früh! Erst wenn er Haaa macht"); break;
        case EA::GmKaut: nein('Y', "Haps! Zu spät"); break;
        case EA::ZpKneift: nein('Y', "Er macht zu! Erst loslassen"); break;
        case EA::KzRuecken: alle("Umgekippt: draufhauen!"); break;
        case EA::RollTurm: alle("Der Turm kippt!"); break;
        case EA::LoeweKlonk:
        case EA::RadKlonk: hart(wer, "Jetzt ist er zu hart!"); break;
        case EA::SteinLiegt: ja('Y', "Geladen!"); break;
        case EA::SteinTrifft: {
            const int i = int(e.nach.z);
            if (w.spiel.art != SA::Katapult || e.nach.x <= 2 || !antwortMensch(w, i)) break;
            antworte(i, e.wert > 0, 'Y', e.wert > 1 ? TextFormat("%d getroffen!", int(e.wert)) : e.wert > 0 ? "Getroffen!" : "Daneben!", w.sp[size_t(i)].pos);
            break;
        }
        case EA::TauRuck: if (e.nach.x <= 0) ja('A', "Zieh!"); break;
        case EA::TauRutscht: nein('A', "Zu früh! Warte auf Grün"); break;
        case EA::BossWankt:
            if (int(w.takt) - antwortZuletzt > 40 || int(w.takt) < antwortZuletzt) alle("Geschafft! Jetzt draufhauen!", w.boss.art == BA::Baumriese || w.boss.art == BA::Staubkoenig ? 4 : 3.6f);
            break;
        default: break;
    }
}
static void antwortTakt(const Welt& w) {
    for (size_t k = 0; k < 5; k++)
        if (antwortDa[k] && ++antwort[k].t > antwortLang(antwort[k])) antwortDa[k] = false;
    if (bandT > 0) bandT--;
    for (int& q : hartRuhe) q = std::max(0, q - 1);
    static BZ zuletzt = BZ::Auftritt;
    if (!w.bossKampf()) bossSchlug = bossTraf = false;
    else if (zuletzt == BZ::Angriff && w.boss.z != BZ::Angriff) {  // sein Angriff ist vorbei: Haken oder X am Hinweisband
        if (bossSchlug || bossTraf) bandGut = bossTraf ? -1 : 1, bandT = 60;
        bossSchlug = bossTraf = false;
    }
    if (zuletzt == BZ::Wanken && w.boss.z != BZ::Wanken) antwortDa[4] = false;  // er steht wieder: „draufhauen" gilt nicht mehr
    zuletzt = w.boss.z;
    const Rat r = w.bossKampf() ? bossRat(w) : Rat{};
    for (int i = 0; i < 4; i++) {
        const size_t k = size_t(i);
        const auto& p = w.sp[k];
        const Eingabe jetzt = p.vorher, vor = std::exchange(antwortVorher[k], jetzt);
        const bool neu = (jetzt.angriff && !vor.angriff) || (jetzt.sprung && !vor.sprung) || (jetzt.hoch && !vor.hoch) || (jetzt.spezial && !vor.spezial);
        if (neu && antwortDa[k] && !antwort[k].gut && antwort[k].t >= 50) antwortDa[k] = false;  // er versucht es neu: Das alte X gilt nicht mehr
        if (!antwortMensch(w, i) || p.z == SZ::Blase || !w.bossKampf()) {
            antwortWartet[k] = sprungWartet[k] = 0;
            continue;
        }
        if (antwortWartet[k] > 0 && --antwortWartet[k] == 0) antworte(i, false, antwortTaste[k], antwortTaste[k] == 'Y' ? "Zu weit weg!" : "Daneben!", p.pos);
        if (r.art == RA::Trick && r.taste[0] != 'S' && !antwortWartet[k] && !(antwortDa[k] && antwort[k].t < 40)) {
            const char c = r.taste[0];
            const bool traegt = w.boss.art != BA::Klunkerkoenig && w.boss.art != BA::Berta && w.boss.art != BA::Granit && w.boss.art != BA::Ruediger && ((w.boss.art != BA::Rasselina && w.boss.art != BA::Knarz && w.boss.art != BA::Grossmaul) || c == 'Y');  // Würfe melden sich selbst
            const bool gedrueckt = c == 'A' ? jetzt.angriff && !vor.angriff : c == 'Y' ? jetzt.sprung && !vor.sprung : false;
            const bool schaut = (w.boss.art == BA::Rasselina && !w.rkDarf(i)) || (w.boss.art == BA::Grossmaul && w.gmTraegt(i) < 0);  // er soll ablenken, nicht hinlaufen
            if (gedrueckt && traegt && !schaut) antwortTaste[k] = c, antwortWartet[k] = c == 'Y' ? 70 : 36;
        }
        const float s = ratSprung(w, i);  // Ring oder Kette: Kommt er heil darüber?
        if (sprungWartet[k] > 0) {
            sprungOben[k] = sprungOben[k] || p.y > .25f;
            if (--sprungWartet[k] == 0 && sprungOben[k]) antworte(i, true, 'B', "Drüber!", p.pos, 2.9f);
        } else if (s < 9) sprungWartet[k] = 20, sprungOben[k] = p.y > .25f;
    }
}
static void haken(Vector2 m, float g, Color c) {
    const Vector2 a{m.x - .5f * g, m.y + .02f * g}, b{m.x - .12f * g, m.y + .4f * g}, d{m.x + .56f * g, m.y - .42f * g};
    DrawLineEx(a, b, .26f * g, c), DrawLineEx(b, d, .26f * g, c), DrawCircleV(b, .13f * g, c), DrawCircleV(a, .13f * g, c), DrawCircleV(d, .13f * g, c);
}
static void kreuz(Vector2 m, float g, float breit, Color c) {
    for (float s : {-1.f, 1.f}) {
        const Vector2 a{m.x - g, m.y - g * s}, b{m.x + g, m.y + g * s};
        DrawLineEx(a, b, breit, c), DrawCircleV(a, breit / 2, c), DrawCircleV(b, breit / 2, c);
    }
}
static int ratUrteil(int& gut) { return gut = bandGut, bandT; }
static std::array<Vector2, 5> antwortOrt{};
static bool antwortDeckt(Vector2 m) {  // dort steht schon eine Antwort, ein zweites Wort daneben liest niemand
    for (size_t k = 0; k < 5; k++)
        if (antwortDa[k] && fabsf(antwortOrt[k].x - m.x) < 190 && fabsf(antwortOrt[k].y - m.y) < 100) return true;
    return false;
}
static std::array<Vector2, 5> antwortAb{};
static std::array<int, 5> antwortWer{};  // für wen: Dieselbe Antwort für zwei nebeneinander steht nur einmal
static void antwortPlatz(const Welt& w) {  // nie auf einer Figur, nie auf einer anderen Antwort
    if (viewRuhig) return;
    const float s = rufMass();
    antwortWer.fill(0);
    for (size_t k : {4, 0, 1, 2, 3}) {
        if (!antwortDa[k]) continue;
        const auto& a = antwort[k];
        const V2 o = k < 4 ? w.sp[k].pos : a.ort;
        Vector2 m = bildOrt({o.x, a.hoch + (k < 4 ? w.sp[k].y : 0), o.z}, kam);
        m = {std::clamp(m.x, 130.f, 1150.f), std::clamp(m.y - 30, 212.f, 600.f)};
        bool schon = false;
        for (size_t n = 0; n < k && k < 4 && !schon; n++)
            if (antwortWer[n] && antwort[n].gut == a.gut && antwort[n].taste == a.taste && antwort[n].folge == a.folge && abs(antwort[n].t - a.t) < 30 && fabsf(antwortOrt[n].x - m.x) < 200 && fabsf(antwortOrt[n].y - m.y) < 160) antwortWer[n] |= 1 << k, schon = true;
        if (schon) continue;
        antwortWer[k] = k < 4 ? 1 << k : 16;
        const float mass = k < 4 ? s : 1, gr = (k < 4 ? 30 : 38) * std::max(mass, .8f), g = 42 * mass, halb = std::max(g, a.folge.empty() ? 0.f : MeasureTextEx(schrift, a.folge.c_str(), gr, 0).x / 2 + 4);
        m.x = std::clamp(m.x, std::min(halb + 10, 640.f), std::max(1270 - halb, 640.f));
        const Rectangle r{m.x - halb, m.y - g - 6, 2 * halb, 2 * g + 6 + (a.folge.empty() ? 0 : gr + 4)};
        if (a.t <= 1) antwortAb[k] = {};
        const Vector2 ab = freierFleck(r, antwortAb[k], rufOben());
        antwortAb[k] = ab, antwortOrt[k] = {m.x + ab.x, m.y + ab.y};
        belegen({r.x + ab.x, r.y + ab.y, r.width, r.height});
    }
}
static void antwortBild(const Welt& w) {
    if (viewRuhig) return;
    for (size_t k = 0; k < 5; k++) {
        if (!antwortDa[k] || !antwortWer[k]) continue;
        const auto& a = antwort[k];
        const float s = k < 4 ? rufMass() : 1, t = float(a.t), ein = std::min(1.f, t / 7), weg = std::clamp((float(antwortLang(a)) - t) / 14.f, 0.f, 1.f);
        const Vector2 m{antwortOrt[k].x + (a.gut ? 0.f : 5 * sinf(t * 1.1f) * std::max(0.f, 1 - t / 18)), antwortOrt[k].y};
        const float g = (1 + .5f * (1 - ein) + (a.gut ? .12f * sinf(std::min(t, 24.f) / 24 * PI) : 0.f)) * 36 * s;
        const Color dunkel{40, 30, 62, 240}, gruen{70, 196, 96, 255}, rot{232, 62, 62, 255};
        if (a.gut && t < 26) {  // Bling
            const float u = t / 26;
            DrawRing(m, g + 70 * s * u, g + 70 * s * u + 9 * (1 - u), 0, 360, 48, mitA({190, 255, 170, 255}, 1 - u));
            for (int n = 0; n < 8; n++) {
                const float q = float(n) * PI / 4 + .3f, l = g + 12 + 62 * s * u;
                DrawPoly({m.x + cosf(q) * l, m.y + sinf(q) * l}, 4, 11 * (1 - u), n * 45.f, mitA(n % 2 ? GOLDGELB : WHITE, 1 - u));
            }
        }
        DrawCircleV(m, g + 6 * s, mitA(dunkel, weg)), DrawCircleV(m, g, mitA(a.gut ? gruen : Color{112, 104, 128, 255}, weg));
        if (a.taste == 'S') a.gut ? haken(m, g * 1.1f, mitA(WHITE, weg)) : kreuz(m, g * .45f, 11 * s, mitA(rot, weg));
        else {
            const char text[2] = {a.taste, 0};
            if (!a.gut) kreuz(m, g * .82f, 11 * s, mitA(rot, weg));  // dahinter, damit die Taste lesbar bleibt
            if (k < 4 && viewArt[k] == 2) punkte(m.x, m.y, a.taste == 'B' ? 2 : a.taste == 'A' ? 0 : 1, WHITE, 1.4f * s);
            else viewText(text, m.x, m.y - 25 * s, 50 * s, mitA(WHITE, weg), 1);
            if (a.gut) {
                const Vector2 e{m.x + g * .8f, m.y - g * .75f};
                DrawCircleV(e, 17 * s, mitA(dunkel, weg)), haken(e, 19 * s, mitA({170, 255, 160, 255}, weg));
            }
        }
        if (const int n = antwortWer[k]; n & (n - 1)) formReihe(n, m.x, m.y - g - 12, 8, weg);
        const float gr = (k < 4 ? 30 : 38) * std::max(s, .8f);
        if (!a.folge.empty()) viewText(a.folge.c_str(), m.x, m.y + 36 * s + 6, gr, mitA(a.gut ? Color{190, 255, 180, 255} : Color{255, 150, 140, 255}, weg), 1);
    }
}
