#include "ruettel.h"
#include <algorithm>
#include <cmath>
using namespace sim;
namespace ruettel {
struct Stoss {
    float tief = 0, hoch = 0;
    int rest = 0, dauer = 1;
    Kraft kraft() const {  // klingt zum Ende hin aus
        const float a = rest > 0 ? std::min(1.f, 1.6f * float(rest) / float(dauer)) : 0;
        return {tief * a, hoch * a};
    }
};
static std::array<Stoss, 4> st;
static std::array<int, 4> leben{-1, -1, -1, -1}, puls{};
static std::array<bool, 4> blase{};
void still() {
    st = {}, leben.fill(-1), puls.fill(0), blase.fill(false);
}
void stoss(int i, float tief, float hoch, int takte) {
    if (i < 0 || i > 3 || takte < 1) return;
    const Kraft k = st[size_t(i)].kraft();
    if (std::max(tief, hoch) < std::max(k.tief, k.hoch)) return;
    st[size_t(i)] = {std::clamp(tief, 0.f, 1.f), std::clamp(hoch, 0.f, 1.f), takte, takte};
}
void ruhe(float sekunden) {
    static float offen = 0;
    for (offen = std::min(.1f, offen + sekunden); offen >= 1.f / 60; offen -= 1.f / 60)
        for (auto& s : st) s.rest = std::max(0, s.rest - 1);
}
std::array<Kraft, 4> werte() {
    std::array<Kraft, 4> r;
    for (size_t i = 0; i < 4; i++) r[i] = st[i].kraft();
    return r;
}
void takt(const Welt& w) {
    for (auto& s : st) s.rest = std::max(0, s.rest - 1);
    auto echt = [&](int i) { return i >= 0 && i < 4 && w.sp[i].aktiv && !w.sp[i].computer; };
    auto nur = [&](float wer, float tief, float hoch, int takte) {
        if (const int i = int(wer); wer >= 0 && echt(i)) stoss(i, tief, hoch, takte);
    };
    auto alle = [&](float tief, float hoch, int takte) {
        for (int i = 0; i < 4; i++)
            if (echt(i)) stoss(i, tief, hoch, takte);
    };
    auto rings = [&](V2 o, float weit, float tief, float hoch, int takte) {  // je näher, desto stärker
        for (int i = 0; i < 4; i++)
            if (const float a = echt(i) ? 1.3f - laenge(w.sp[i].pos - o) / std::max(.1f, weit) : 0; a > .15f)
                stoss(i, tief * std::min(1.f, a), hoch * std::min(1.f, a), takte);
    };
    auto dort = [&](V2 o, float tief, float hoch, int takte) {  // wer es getan hat, steht am nächsten
        int wer = -1;
        for (int i = 0; i < 4; i++)
            if (w.sp[i].aktiv && laenge(w.sp[i].pos - o) < (wer < 0 ? 2.4f : laenge(w.sp[wer].pos - o))) wer = i;
        if (wer >= 0) nur(float(wer), tief, hoch, takte);
    };
    for (int i = 0; i < 4; i++) {
        auto& p = w.sp[i];
        const size_t n = size_t(i);
        const bool drin = p.z == SZ::Blase;
        if (!echt(i)) {
            leben[n] = -1, blase[n] = drin;
            continue;
        }
        if (drin && !blase[n])
            stoss(i, .5f, .3f, 26);
        else if (leben[n] >= 0 && p.leben < leben[n] && !drin)
            stoss(i, .45f, .2f, 11);
        leben[n] = p.leben, blase[n] = drin;
        if (drin && p.hilfe > 0) {  // Befreien: wird stärker, bei beiden
            const float k = .06f + .2f * std::clamp(p.rettung, 0.f, 1.f);
            stoss(i, k, k * .5f, 4), nur(float(p.retter), k, k * .5f, 4);
        }
        if (puls[n] > 0) puls[n]--;
        if (w.level && w.kampf < 0 && !puls[n])
            for (auto& d : w.dinge)
                if (const float ab = laenge(p.pos - d.pos); d.art == DA::Klangkiste && !d.fertig && ab < 9) {  // Suchhilfe
                    stoss(i, 0, .24f - .014f * ab, 4), puls[n] = 16 + int(ab * 6);
                    break;
                }
    }
    for (auto& e : w.ereignisse) switch (e.art) {
            // Der Held selbst
            case EA::GoldPrallt: nur(e.wert, .1f, .4f, 6); break;
            case EA::GoldFunke: nur(e.wert, .3f, .5f, 20); break;
            case EA::SchildPlatzt: nur(int(e.nach.x), .5f, .6f, 14); break;
            case EA::PerfekterBlock: dort(e.pos, .25f, .5f, 7); break;
            case EA::Block: dort(e.pos, .2f, .1f, 5); break;
            case EA::SperreZu: alle(.3f, .2f, 9); break;
            case EA::Countdown: alle(0, e.wert ? .16f : .4f, e.wert ? 3 : 9); break;
            case EA::Voll: nur(e.wert, 0, .28f, 4); break;
            case EA::Bereit: nur(e.wert, 0, .32f, 5); break;
            case EA::Sturzhieb: dort(e.pos, e.nach.z == 1 ? .8f : .5f, .25f, e.nach.z == 1 ? 18 : 11); break;
            case EA::Huepfkopf: nur(e.wert, .15f, .3f, 5); break;
            case EA::Kraftschlag: nur(e.wert, .34f, .3f, 9); break;
            case EA::KraftLauf: nur(e.wert, e.nach.x < .5f ? .3f : .15f, e.nach.x < .5f ? .45f : .2f, e.nach.x < .5f ? 14 : 6); break;
            case EA::Luftsprint: nur(e.wert, .06f, .2f, 5); break;
            case EA::Pfad:
                if (const auto k = Kann(int(e.nach.x)); k == Kann::Meister) nur(e.wert, .45f, .25f, 12);
                else if (k == Kann::Goldherz) nur(e.wert, .3f, .5f, 20);
                else if (k == Kann::Huelle && e.nach.z == 0) nur(e.wert, .1f, .4f, 8);
                break;
            case EA::Wucht: dort(e.pos, .36f, .16f, 7); break;
            case EA::Sprungschlag: dort(e.pos, .36f, .12f, 8); break;
            case EA::Befreit: nur(e.wert, .2f, .5f, 9), nur(e.nach.x, .15f, .4f, 8); break;
            case EA::Gepiekst: nur(e.wert, .45f, .3f, 10); break;
            case EA::Trommelschlag:
                if (e.nach.x > 0) dort(e.pos, .3f, .15f, 8);
                break;
            case EA::BallSchuss: nur(e.wert, .28f, .2f, 6); break;
            case EA::TauRuck: nur(e.wert, .34f, .1f, 8); break;
            case EA::KatapultSchuss: nur(e.wert, .5f, .3f, 12); break;
            case EA::AbVoll: dort(e.pos, 0, .28f, 4); break;
            case EA::AbSchuss: nur(e.wert, .18f + .16f * std::min(2.f, laenge(e.nach)), .2f, 9); break;
            case EA::SchlRumst: nur(e.wert, .75f, .4f, 18); break;
            case EA::KarrenKratzt: alle(.25f, .15f, 8); break;
            case EA::Eile:
                if (e.nach.x > 0) break;
                [[fallthrough]];
            case EA::SchlRast: nur(e.wert, .15f, .3f, 10); break;
            case EA::KrakeHaelt: nur(e.wert, .4f, .3f, 18); break;
            case EA::MbSchlag: nur(e.wert, .3f * std::max(.5f, e.nach.x), .15f, 6); break;
            case EA::SuPlatsch: nur(e.wert, .2f, .15f, 6); break;
            case EA::SuFaengt: nur(e.wert, .14f, .2f, 5); break;
            case EA::SuRuehrt: nur(e.wert, .22f, .06f, 5); break;
            case EA::SuUeber: rings(e.pos, 7, .4f, .15f, 14); break;
            case EA::TeFaengt: nur(e.wert, .26f, .16f, 7); break;
            case EA::TeHeiss: rings(e.pos, 2.2f, .35f, .3f, 12); break;
            case EA::PjLandet: nur(e.wert, .16f, .05f, 5); break;
            case EA::PjVoll: nur(e.wert, .15f, .4f, 14); break;
            case EA::PjDurch: nur(e.wert, .5f, .3f, 9); break;
            case EA::PjZurueck: nur(e.wert, .45f, .35f, 9); break;
            case EA::PjRumpelt: nur(e.wert, .36f, .15f, 9); break;
            case EA::PjPlumps: nur(e.wert, .5f, .25f, 16); break;
            case EA::PjTrifft: nur(e.wert, .3f, .3f, 9); break;
            case EA::PjMoehre: nur(e.wert, .06f, .14f, 4); break;
            case EA::GsKlonk: nur(e.nach.x, .12f, .04f, 5); break;
            case EA::GsTon:
                if (e.nach.x < 3.5f) dort(e.pos, .05f, .2f, 5);
                break;
            case EA::HofBaut: dort(e.pos, .22f, .16f, 7); break;
            case EA::HofLaeutet: alle(.2f, .3f, 12); break;
            case EA::HofVoll: nur(e.wert, .12f, .04f, 5); break;
            case EA::HofBumm:
                dort(e.pos, .14f, .06f, 5);
                break;
            case EA::KrFalsch: nur(e.nach.x, .3f, .1f, 9); break;
            case EA::PjKracht: alle(.45f, .3f, 16); break;
            case EA::KnFaengt: nur(e.wert, .05f, .16f, 4); break;
            case EA::KnKegelt: nur(e.wert, .15f, .25f, 8); break;
            case EA::KnKegel: nur(e.wert, .3f, .2f, 7); break;
            case EA::KnZusammen: nur(e.wert, .1f, .25f, 7); break;
            case EA::KnKlappert: nur(e.wert, .04f, .18f, 5); break;
            case EA::KnGraebt: nur(e.wert, e.nach.x > 1.5f ? .4f : .12f, e.nach.x > 1.5f ? .3f : .2f, e.nach.x > 1.5f ? 10 : 7); break;
            case EA::KnFaellt: nur(e.wert, .45f, .3f, 16); break;
            case EA::KnSpringt: nur(e.nach.x > 1.5f ? e.wert : e.nach.z, .3f, .2f, 9); break;
            case EA::RiKling:
                if (e.nach.x > .5f) dort(e.pos, .12f, .3f, 5);
                break;
            case EA::RiHieb:
                if (e.wert > 1.5f) rings(e.pos, 9, .4f, .1f, 11);
                break;
            case EA::RiSeil: dort(e.pos, .15f, .2f, 6); break;
            case EA::RiSeilAb: dort(e.pos, .25f, .35f, 9); break;
            case EA::RiLeuchter: rings(e.pos, 14, .6f, .2f, 16); break;
            case EA::RiKopf: dort(e.pos, .3f, .15f, 6); break;
            case EA::RiStolpert: rings(e.pos, 12, .45f, .15f, 14); break;
            case EA::GwPlatzt:
            case EA::GaErwischt: nur(e.wert, .45f, .2f, 14); break;
            case EA::GaWirr: nur(e.wert, .28f, .1f, 6); break;
            case EA::GaGlocke: nur(e.wert, .3f, .15f, 12); break;
            case EA::GaPuff: nur(e.wert, .34f, .12f, 8); break;
            case EA::LoTreffer: nur(e.wert, .3f, .12f, 6); break;
            case EA::LoHalb: nur(e.wert, .36f, .1f, 7); break;
            case EA::GwHatschi:
                if (e.nach.x > .5f) nur(e.wert, .4f, .25f, 14);
                break;
            case EA::FlutTrifft: nur(e.wert, .36f, .15f, 12); break;
            case EA::KrabbePackt: nur(e.wert, .3f, .4f, 14); break;
            case EA::BuddlerWarnt: rings(e.pos, 3.5f, .2f, .05f, 16); break;
            case EA::PlPlatsch: nur(e.wert, .4f, .2f, 14); break;
            case EA::PlMuschel: nur(e.wert, 0, .2f, 4); break;
            case EA::FlRumst: alle(.45f, .2f, 16); break;
            case EA::FlSinkt: alle(.4f, .1f, 26); break;
            case EA::FlWelle: alle(.3f, .2f, 40); break;
            case EA::FlLandet: alle(.42f, .15f, 16); break;
            case EA::SgDrin: nur(e.wert, .22f, .16f, 6); break;
            case EA::SgFaengt: nur(e.wert, .16f, .2f, 5); break;
            case EA::SgKrabbeWeg: nur(e.wert, .3f, .15f, 7); break;
            case EA::TaStoss: nur(e.wert, .12f, .05f, 7); break;
            case EA::TaAtmet: nur(e.wert, .1f, .2f, 6); break;
            case EA::TaKnapp: nur(e.wert, .3f, .1f, 10); break;
            case EA::TaSchlapp: nur(e.wert, .4f, .1f, 20); break;
            case EA::TaSchnapp: nur(e.wert, .3f, .3f, 8); break;
            case EA::TaKitzelt: nur(e.wert, .08f, .32f, 16); break;
            case EA::TaDrin: nur(e.wert, .2f, .18f, 6); break;
            case EA::SpDreht: nur(e.wert, .05f, e.nach.z > 0 ? .22f : .12f, 4); break;
            case EA::SpSchiebt: nur(e.wert, .3f, .1f, 10); break;
            case EA::SpPutzt: nur(e.wert, .06f, .2f, 6); break;
            case EA::LfWischt: nur(e.wert, .05f, .18f, 5); break;
            case EA::LfFutter: nur(e.wert, .2f, .2f, 8); break;
            case EA::SfLaedt: nur(e.wert, .16f, .06f, 5); break;
            case EA::SfSchuss: nur(e.wert, .5f, .25f, 10); break;
            case EA::SfEinschlag: rings(e.pos, 4, .36f, .15f, 10); break;
            case EA::SfPurzelt: nur(e.wert, .4f, .2f, 14); break;
            case EA::SfFlickt: nur(e.wert, .2f, .16f, 5); break;
            case EA::SfRumst: alle(.45f, .2f, 16); break;
            case EA::SfVoll: alle(.4f, .1f, 26); break;
            case EA::GoZurueck: nur(e.wert, .36f, .25f, 8); break;
            case EA::GoKnall: rings(e.pos, 4, .45f, .2f, 12); break;
            case EA::GoRumst: rings(e.pos, 7, .34f, .08f, 9); break;
            case EA::GoRing: rings(e.pos, 8, .24f, .06f, 7); break;
            case EA::GoKippt: rings(e.pos, 14, .45f, .15f, 18); break;
            case EA::SchlotHebt:
                if (e.wert >= 0) nur(e.wert, .4f, .25f, 12);
                break;
            case EA::KaeferHeiss: nur(e.wert, .2f, .35f, 8); break;
            case EA::KaeferWelle: rings(e.pos, 3.5f, .3f, .15f, 10); break;
            case EA::FuLos: alle(.35f, .05f, 40); break;
            case EA::FuKnapp: alle(.2f, .04f, 24); break;
            case EA::FuHaut: nur(e.wert, .22f, .12f, 5); break;
            case EA::FuBricht: nur(e.wert, .42f, .2f, 11); break;
            case EA::FuFaellt:
            case EA::FuHeiss: nur(e.wert, .4f, .3f, 14); break;
            case EA::WiederDa: nur(e.wert, .3f, .08f, 7); break;
            case EA::FuTrifft: rings(e.pos, 3, .3f, .12f, 8); break;
            case EA::KrHeiss: nur(e.wert, .4f, .3f, 14); break;
            case EA::KrLandet: nur(e.wert, .3f, .08f, 7); break;
            case EA::EiNimmt: nur(e.wert, .1f, .12f, 4); break;
            case EA::EiVoll: nur(e.wert, .08f, .25f, 7); break;
            case EA::EiFaengt: nur(e.wert, .3f, .15f, 7); break;
            case EA::EiGiesst: nur(e.wert, .2f, .3f, 12); break;
            case EA::EiSchwer: nur(e.wert, .2f, .02f, 5); break;
            case EA::EiBlasePlatzt: rings(e.pos, 5, .4f, .15f, 12); break;
            case EA::EiBruecke:
            case EA::EiFertig:
            case EA::FrKalt:
            case EA::FrFertig: alle(.3f, .12f, 18); break;
            case EA::FrKuehlt: nur(e.wert, .15f + .2f * std::min(1.f, e.nach.x / 160), .2f, 9); break;
            case EA::FrFang: alle(.2f, .25f, 12); break;
            case EA::FrPustet: nur(e.wert, .05f, .2f, 7); break;
            case EA::FrWarm: nur(e.wert, .3f, .3f, 12); break;
            case EA::FwSchuss: nur(e.wert, .22f, .1f, 6); break;
            case EA::FwKnall:
                if (e.nach.z < .5f) nur(e.wert, .1f, .2f, 6);
                break;
            case EA::FwGold: alle(.35f, .3f, 20); break;
            case EA::FwTrifft: nur(e.wert, .3f, .2f, 9); break;
            case EA::FwHaus: alle(.3f, .05f, 9); break;
            case EA::ZgNimmt: nur(e.wert, .1f, .12f, 4); break;
            case EA::ZgFaengt: nur(e.wert, .3f, .15f, 7); break;
            case EA::ZgHuepft: nur(e.wert, e.nach.x > 1.5f ? .3f : .15f, .12f, 6); break;
            case EA::ZgAutsch: nur(e.wert, .3f, .35f, 12); break;
            case EA::ZgHatschi: alle(.5f, .4f, 24); break;
            case EA::ZgPurzelt: nur(e.wert, .45f, .2f, 16); break;
            case EA::ZgKnall: alle(.6f, .4f, 26); break;
            case EA::FwFertig:
            case EA::ZgFertig: alle(.3f, .12f, 18); break;
            case EA::StkKlatscht: alle(.25f, .2f, 7); break;
            case EA::StkTaucht: alle(.35f, .2f, 10); break;
            case EA::StkWaechst: alle(.6f, .3f, 40); break;
            case EA::StkPatscht: alle(.6f, .3f, 16); break;
            case EA::KlSplittert:
            case EA::StkSplittert: alle(.35f, .3f, 9); break;
            case EA::StkFaust: alle(.6f, .3f, 16); break;
            case EA::StkPlumpst: alle(.4f, .2f, 11); break;
            case EA::StkSchuss: alle(.35f, .3f, 10); break;
            case EA::StkDecke: alle(.45f, .2f, 24); break;
            case EA::StkSturm: alle(.6f, .4f, 34); break;
            case EA::StkKlingt: alle(.2f, .3f, 14); break;
            case EA::JuPlumps: alle(.8f, .2f, 20); break;
            case EA::JuBricht: nur(e.wert, e.nach.x == 2 ? .5f : .18f, .2f, e.nach.x == 2 ? 10 : 5); break;
            case EA::JuRieseTreffer: nur(e.wert, .3f, .15f, 5); break;
            case EA::JuFertig: alle(.6f, .4f, 26); break;
            case EA::JuHeldSahne: nur(e.wert, .35f, .1f, 10); break;
            case EA::JuSahne: nur(e.wert, .1f, .2f, 5); break;
            case EA::JuPeng: nur(e.wert, .1f, .35f, 5); break;
            case EA::JuHopst:
                if (e.nach.z > 0) nur(e.wert, .16f, .05f, 5);
                break;
            case EA::KlNimmt: nur(e.wert, .1f, .25f, 6); break;
            case EA::KlPlatsch: nur(e.wert, .4f, .3f, 12); break;
            case EA::KlLandet: rings(e.pos, 14, .7f, .15f, 16); break;
            case EA::Portal: alle(.3f, .3f, 22); break;
            case EA::KippFaellt: rings(e.pos, 7, .5f, .1f, 14); break;
            case EA::KippTritt: nur(e.wert, .35f, .25f, 10); break;
            case EA::GolemStampft:
            case EA::GolemFels: rings(e.pos, 8, .6f, .15f, 16); break;
            case EA::TrollHaut: rings(e.pos, 7, .6f, .15f, 15); break;
            case EA::SchuetzSchuss: rings(e.pos, 9, .3f, .2f, 9); break;
            case EA::KesselUm: rings(e.pos, 6, .4f, .2f, 14); break;
            case EA::SchatzGefangen: rings(e.pos, 7, .25f, .35f, 16); break;
            case EA::Starker: rings(e.pos, 16, .5f, .1f, 16); break;
            case EA::StkGeschafft: alle(.35f, .15f, 30); break;
            case EA::DrHatschi: alle(.6f, .5f, 26); break;
            case EA::DrPlumps: alle(.4f, .1f, 12); break;
            case EA::DrFegt: alle(.3f, .2f, 14); break;
            case EA::DrLandet: alle(.6f, .3f, 20); break;
            case EA::DrHicks: alle(.3f, .2f, 8); break;
            case EA::DrZieht: alle(.15f, .1f, 6); break;
            case EA::DrTroet: alle(.45f, .5f, 50); break;
            case EA::DfHicks: alle(.3f, .2f, 9); break;
            case EA::DfFluse:
                if (e.wert >= 0) nur(e.wert, .2f, .15f, 6);
                break;
            case EA::DfFaellt: nur(e.wert, .35f, .25f, 12); break;
            case EA::DfHatschi: alle(.6f, .5f, 26); break;
            case EA::DfKitzelt: nur(e.wert, .08f, .16f, 4); break;
            case EA::DfFertig: alle(.3f, .12f, 18); break;
            case EA::LrLandet: nur(e.wert, .26f, .12f, 7); break;
            case EA::LrBricht: nur(e.wert, .34f, .18f, 8); break;
            case EA::LrStein: nur(e.wert, .05f, .18f, 4); break;
            case EA::LrRumst: nur(e.wert, .5f, .25f, 14); break;
            case EA::LrZerfaellt: nur(e.wert, .55f, .3f, 22); break;
            case EA::LrSprung:
            case EA::LrFertig: alle(.3f, .12f, 18); break;
            case EA::SandZieht: nur(e.wert, .3f, .05f, 18); break;
            case EA::SandSinkt: nur(e.wert, .4f, .1f, 16); break;
            case EA::SandRaus: nur(e.wert, .1f, .3f, 7); break;
            case EA::RadKlonk: nur(e.wert, .2f, .35f, 6); break;
            case EA::RadKippt: rings(e.pos, 3.5f, .3f, .15f, 9); break;
            case EA::ZweiOffen: alle(.35f, .15f, 20); break;
            case EA::ZweiFasst: dort(e.pos, .2f, .15f, 9); break;
            case EA::SturmPustet: alle(.12f, .06f, 24); break;
            case EA::SturmHaelt: nur(e.wert, .15f, .3f, 7); break;
            case EA::SturmWeg: nur(e.wert, .35f, .15f, 16); break;
            case EA::RuTapp: nur(e.wert, .05f, .15f, 4); break;
            case EA::RuSpringt: rings(e.pos, 7, .55f, .2f, 16); break;
            case EA::RuWelle: rings(e.pos, 5, .35f, .1f, 12); break;
            case EA::RuPatsch: rings(e.pos, 7, .6f, .2f, 16); break;
            case EA::RuPustet: alle(.25f, .1f, 20); break;
            case EA::RuHapps: alle(.15f, .3f, 14); break;
            case EA::RuSatt: alle(.4f, .2f, 24); break;
            case EA::OaseEcht: alle(.1f, .25f, 14); break;
            case EA::DiaGeholt: nur(e.wert, e.nach.x > .5f ? .12f : 0, e.nach.x > .5f ? .3f : .08f, e.nach.x > .5f ? 8 : 2); break;
            case EA::SogZieht: rings(e.pos, 5, .22f, .05f, 26); break;
            case EA::Schnapp: nur(e.wert, .5f, .3f, 12); break;
            case EA::KlumpenDa: rings(e.pos, 2.4f, .25f, .08f, 7); break;
            case EA::LoeweKlonk: nur(e.wert, .2f, .35f, 6); break;
            case EA::LoeweRaus: rings(e.pos, 5, .35f, .2f, 12); break;
            case EA::HuWaehlt: nur(e.wert, .05f, .2f, 5); break;
            case EA::HuRichtig: nur(e.wert, .1f, .35f, 10); break;
            case EA::HuFalsch: nur(e.wert, .3f, .05f, 14); break;
            case EA::HuFertig: alle(.3f, .12f, 18); break;
            case EA::KorbBoing: nur(e.wert, .3f, .25f, 12); break;
            case EA::RkSticht: rings(e.pos, 5, .45f, .15f, 12); break;
            case EA::RkPackt: nur(e.wert, .1f, .25f, 6); break;
            case EA::RkRuettelt: rings(e.pos, 2.2f, .15f, .45f, 10); break;
            case EA::RkStaub: alle(.4f, .3f, 24); break;
            case EA::RkMerkt: nur(e.wert, .3f, .05f, 14); break;
            case EA::RkPrallt:
                if (e.wert < .5f) rings(e.pos, 7, .5f, .15f, 14);
                break;
            case EA::RkTakt: alle(.22f, .12f, 9); break;
            case EA::RkSchere: rings(e.pos, 4, .3f, .2f, 9); break;
            case EA::RkKichert: nur(e.wert, .05f, .25f, 7); break;
            case EA::StapfTritt:
            case EA::KzStampft: rings(e.pos, 7, .5f, .12f, 12); break;
            case EA::StapfPlatt:
                if (e.wert >= 0) nur(e.wert, .5f, .2f, 16);
                break;
            case EA::KzFasst: nur(e.wert, .1f, .2f, 6); break;
            case EA::KzZieht: alle(.15f, .25f, 9); break;
            case EA::KzSchlaeft: rings(e.pos, 6, .1f, .35f, 12); break;
            case EA::KzSitzt: alle(.55f, .2f, 26); break;
            case EA::KzWecker:
            case EA::KzHoch: rings(e.pos, 7, .05f, .4f, 16); break;
            case EA::KzTapp: rings(e.pos, 6, .35f, .08f, 8); break;
            case EA::KzPlumps: rings(e.pos, 5, .35f, .15f, 9); break;
            case EA::KzTick: alle(.04f, .1f, 3); break;
            case EA::KzKippt: alle(.3f, .05f, 24); break;
            case EA::KzRuht: alle(.4f, .1f, 22); break;
            case EA::GmTaucht: rings(e.pos, 9, .25f, .05f, 14); break;
            case EA::GmKlemmt: nur(e.wert, .5f, .3f, 14), rings(e.pos, 7, .2f, .15f, 8); break;
            case EA::GmKnackt: nur(e.wert, .15f, .5f, 10); break;
            case EA::GmSchnapp:
            case EA::GmHaps: rings(e.pos, 7, .5f, .15f, 10); break;
            case EA::GmKaut: nur(e.wert, .5f, .4f, 26); break;
            case EA::GmRumpelt: alle(.4f, .1f, 26); break;
            case EA::GmFegt: alle(.35f, .15f, 12); break;
            case EA::GmHicks: rings(e.pos, 9, .1f, .3f, 6); break;
            case EA::Klingt: rings(e.pos, 5, .05f, .3f, 9); break;
            case EA::SchwarmZaust: nur(e.wert, .12f, .3f, 8); break;
            case EA::SchwarmFaellt: rings(e.pos, 8, .3f, .15f, 10); break;
            case EA::PilzHuepf: nur(e.wert, .08f, e.nach.x > .5f ? .35f : .18f, e.nach.x > .5f ? 9 : 6); break;
            case EA::RiesenLandet: rings(e.pos, 3.5f, .25f, .05f, 7); break;
            case EA::RiesenFliegt: alle(.35f, .2f, 18); break;
            case EA::SchneckeFaellt: rings(e.pos, 5, .4f, .1f, 12); break;
            case EA::HerdeLos: rings(e.pos, 10, .05f, .15f, 12); break;
            case EA::IgelRollt: rings(e.pos, 5, .05f, .25f, 20); break;
            case EA::IgelSchiesst: rings(e.pos, 6, .2f, .3f, 9); break;
            case EA::IgelPieks: nur(e.wert, .1f, .4f, 5); break;
            case EA::DeckeFasst: nur(e.wert, .2f, .15f, 5); break;
            case EA::DeckeSpannt: nur(e.wert, .35f, .1f, 10); break;
            case EA::GrSaust: rings(e.pos, 12, e.wert >= 0 ? .4f : .7f, .15f, 14); break;
            case EA::GrSteckt: alle(.3f, .25f, 14); break;
            case EA::GrKichert: nur(e.wert, .1f, .3f, 12); break;
            case EA::GrHaut: nur(e.wert, .3f, .25f, 7); break;
            case EA::GrStolpert: nur(e.wert, .45f, .2f, 12); break;
            case EA::GrKlatscht: rings(e.pos, 12, .6f, .3f, 12); break;
            case EA::GrWischtLos: alle(.3f, .1f, 30); break;
            case EA::GrTschi: alle(.7f, .3f, 24); break;
            case EA::DnKippt: alle(e.wert > 0 ? .6f : .25f, .1f, e.wert > 0 ? 22 : 30); break;
            case EA::DnFaellt: alle(.35f, .2f, 12); break;
            case EA::DnHaelt: alle(.1f, .3f, 10); break;
            case EA::DnFertig: alle(.3f, .25f, 26); break;
            case EA::PsStill: alle(.25f, .1f, 8); break;
            case EA::PsErwischt: e.wert < 0 ? alle(.5f, .2f, 16) : nur(e.wert, .5f, .2f, 16); break;
            case EA::PsBringt: nur(e.wert, .1f, .3f, 9); break;
            case EA::PsFertig: alle(.3f, .25f, 26); break;
            case EA::LoreKlingelt: rings(e.pos, 9, .04f, .2f, 10); break;
            case EA::LoreRollt: rings(e.pos, 12, .22f, .05f, 40); break;
            case EA::LorePlatt: nur(e.wert, .6f, .2f, 16); break;
            case EA::WeicheKlackt: nur(e.wert, .3f, .25f, 6); break;
            case EA::FrachtFasst: nur(e.wert, .2f, .2f, 5); break;
            case EA::FrachtRichtig: nur(e.wert, .15f, .35f, 8); break;
            case EA::FrachtHeu: nur(e.wert, .4f, .2f, 14); break;
            case EA::FrachtRums: alle(.6f, .25f, 24); break;
            case EA::KarreKippt: rings(e.pos, 5, .3f, .15f, 10); break;
            case EA::KarreKlonk: nur(e.wert, .25f, .3f, 5); break;
            case EA::BtKlingt: nur(e.wert, .1f, .45f, 14); break;
            case EA::BtDumpf: nur(e.wert, .25f, .05f, 7); break;
            case EA::BtLos: rings(e.pos, 14, .35f, .1f, 30); break;
            case EA::BtTrifft: nur(e.wert, .65f, .3f, 18); break;
            case EA::BtSteckt: alle(.55f, .3f, 20); break;
            case EA::BtRums: alle(.4f, .1f, 14); break;
            case EA::BtRattert: alle(.18f, .25f, 26); break;
            case EA::BtDreht:
                if (e.wert > .5f) alle(.35f, .15f, 12);
                break;
            case EA::BtTaucht: rings(e.pos, 12, .3f, .1f, 24); break;
            case EA::BtBebt: rings(e.pos, 7, .3f, .2f, 20); break;
            case EA::BtHoch: alle(.5f, .2f, 18); break;
            case EA::GkHops: nur(e.wert, .06f, .25f, 6); break;
            case EA::GkZuDick: nur(e.wert, .45f, .15f, 16); break;
            case EA::GkFertig: alle(.3f, .15f, 18); break;
            case EA::BuGraebt: case EA::BuLuft: case EA::ZgDruckt: nur(e.wert, .04f, .12f, 4); break;
            case EA::BuFund: nur(e.wert, .08f, .35f, 7); break;
            case EA::BuKlonk: nur(e.wert, .3f, .1f, 6); break;
            case EA::BuPlatt: nur(e.wert, .5f, .2f, 18); break;
            case EA::WuKlau: nur(e.wert, .45f, .25f, 16); break;
            case EA::BuStampft: nur(e.wert, .35f, .05f, 8); break;
            case EA::BuBricht: alle(.5f, .15f, 20); break;
            case EA::BuFertig: alle(.3f, .15f, 18); break;
            case EA::ZpPutzt: nur(e.wert, .03f, .14f, 5); break;
            case EA::ZpBlank: nur(e.wert, .1f, .4f, 8); break;
            case EA::ZpNass: nur(e.wert, .35f, .2f, 12); break;
            case EA::ZpAaa: alle(.08f, .2f, 10); break;
            case EA::ZpZieht: alle(.25f, .12f, 8); break;
            case EA::ZpKneift: nur(e.wert, .5f, .2f, 14); break;
            case EA::ZpPlopp: alle(.6f, .4f, 26); break;
            case EA::EchoVor: rings(e.pos, 14, .04f, e.wert < .5f ? .16f : .06f, 5); break;
            case EA::EchoJa: nur(e.wert, .06f, .3f, 7); break;
            case EA::EchoNein: nur(e.wert, .35f, .05f, 14); break;
            case EA::KroeteZieht: nur(e.wert, .4f, .2f, 14); break;
            case EA::KroeteKegelt: nur(e.wert, .3f, .35f, 9); break;
            case EA::KroeteRuelpst: rings(e.pos, 6, .3f, .05f, 16); break;
            case EA::BsLandet: rings(e.pos, e.nach.x > 2.5f ? 9.f : 2.5f, e.nach.x > 2.5f ? .35f : .15f, .05f, 8); break;
            case EA::BsRums: nur(e.wert, .4f, .25f, 12); break;
            case EA::BsKippt: alle(.1f, .15f, 10); break;
            case EA::BsPlatsch: nur(e.wert, .15f, .35f, 9); break;
            case EA::BsFertig: alle(.3f, .12f, 18); break;
            case EA::IrrFalsch: nur(e.nach.x, .25f, .1f, 16); break;
            case EA::IrrRichtig: alle(.2f, .3f, 14); break;
            case EA::KnBeisst: rings(e.pos, 2.4f, .3f, .1f, 7); break;
            case EA::KnKnoten: rings(e.pos, 7, .3f, .3f, 16); break;
            case EA::KnLos: rings(e.pos, 4, .3f, .1f, 9); break;
            case EA::NbHat: nur(e.wert, .1f, .25f, 8); break;
            case EA::NbBlitz: nur(e.wert, .15f, e.nach.x > .5f ? .4f : .15f, 8); break;
            case EA::NbLeer: nur(e.wert, .05f, .1f, 4); break;
            case EA::NbBuh: rings(e.pos, 3, .4f, .1f, 14); break;
            case EA::NbHusch: alle(.1f, .2f, 10); break;
            case EA::NbFertig: alle(.3f, .12f, 18); break;
            case EA::TeichPlumps: nur(e.wert, .35f, .15f, 14); break;
            case EA::WindTraegt: nur(e.wert, .04f, .15f, 14); break;
            case EA::WaageHopp: nur(e.wert, .15f, .15f, 8); break;
            case EA::WaageFalsch: nur(e.wert, .3f, .05f, 10); break;
            case EA::WaageSchwung: alle(.15f, .3f, 12); break;
            case EA::WaageKippt: alle(.4f, .1f, 16); break;
            case EA::BlitzSchlag: rings(e.pos, 5.f, .45f, .2f, 9); break;
            case EA::KbEntlaedt: rings(e.pos, 5.f, .2f, .4f, 14); break;
            case EA::KetteGut: alle(.3f, .4f, 16); break;
            case EA::KetteReisst: if (e.wert > 0) alle(.4f, .1f, 12); break;
            case EA::VzAb: case EA::VzDa: alle(.25f, .2f, 16); break;
            case EA::VzVorn: if (e.nach.x > .5f) nur(e.wert, .1f, .3f, 10), nur(e.nach.z, .1f, .3f, 10); break;
            case EA::VzMatt: nur(e.wert, .35f, .05f, 16); break;
            case EA::VzRolle: nur(e.wert, .05f, .2f, 6); break;
            case EA::VzBums: nur(e.wert, .4f, .15f, 10); break;
            case EA::VzBlitz: nur(e.wert, .5f, .3f, 14); break;
            case EA::VzBoe: alle(.2f, .1f, 24); break;
            case EA::VzDraFasst: case EA::PdFasst: nur(e.wert, .1f, .3f, 10); break;
            case EA::VzSchleife: alle(.3f, .3f, 14); break;
            case EA::WiFaengt: nur(e.wert, .5f, .4f, 16); break;
            case EA::WiHatschi: nur(e.wert, .2f, .4f, 14); break;
            case EA::WiBand: nur(e.wert, .1f, .3f, 10); break;
            case EA::WiRutscht: nur(e.wert, .3f, .05f, 12); break;
            case EA::WiAuf: alle(.3f, .3f, 14); break;
            case EA::WiPustet: alle(.3f, .15f, 20); break;
            case EA::ChTon: dort(e.pos, .08f, .22f, 6); break;
            case EA::ChFertig: alle(.3f, .3f, 30); break;
            case EA::WalKommt: alle(.15f, .1f, 50); break;
            case EA::WalWirkt: alle(.6f, .4f, 26); break;
            case EA::NiHicks: alle(.8f, .4f, 26); break;
            case EA::NiSteckt: alle(.35f, .35f, 18); break;
            case EA::NiFest: nur(e.wert, .1f, .4f, 8); break;
            case EA::NiSchluck: nur(e.wert, .4f, .3f, 14); break;
            case EA::NiPrustet: alle(.35f, .15f, 22); break;
            case EA::NiTrifft: rings(e.pos, 2.4f, .1f, .2f, 5); break;
            case EA::NiZerplatzt: rings(e.pos, 7.f, .35f, .35f, 14); break;
            case EA::WiKnufft: nur(e.wert, .05f, .15f, 5); break;
            case EA::WiSaust: rings(e.pos, 6.f, .25f, .1f, 10); break;
            case EA::VzDraFegt: alle(.35f, .1f, 14); break;
            case EA::HagelZurueck: nur(e.wert, .3f, .3f, 9); break;
            case EA::TurmRiss: rings(e.pos, 16.f, .25f, .15f, 9); break;
            case EA::TurmFaellt: rings(e.pos, 18.f, .45f, .2f, 16); break;
            case EA::RitterKlonk: nur(e.wert, .1f, .3f, 5); break;
            case EA::RitterKnackt: rings(e.pos, 9.f, .4f, .35f, 12); break;
            case EA::KornNimmt: nur(e.wert, .05f, .2f, 6); break;
            case EA::KornLaedt: nur(e.wert, .2f, .25f, 9); break;
            case EA::KanoneKlack: nur(e.wert, .05f, .12f, 5); break;
            case EA::KanoneBumm: rings(e.pos, 7.f, .5f, .2f, 12); break;
            case EA::KanoneTrifft: alle(.3f, .3f, 14); break;
            case EA::LukeZu: alle(.2f, .1f, 9); break;
            case EA::SpinnePlumpst: rings(e.pos, 3.5f, .3f, .15f, 9); break;
            case EA::FederWeg: alle(.3f, .1f, 12); break;
            case EA::WippeFliegt: nur(e.wert, .35f, .3f, 14); break;
            case EA::WippeLeer: nur(e.wert, .1f, .03f, 8); break;
            case EA::KrokoSchnapp: rings(e.pos, 3.4f, .4f, .15f, 9); break;
            case EA::KrokoHaelt: nur(e.wert, .2f, .35f, 16); break;
            case EA::KrokoLos: nur(e.wert, .35f, .1f, 12); break;
            case EA::KrokoFrueh: nur(e.wert, .05f, .15f, 6); break;
            case EA::FmSchnappt: nur(e.wert, .03f, .12f, 3); break;
            case EA::FmHapps: nur(e.wert, .1f, .25f, 5); break;
            case EA::FmKlebt: nur(e.wert, .25f, .1f, 24); break;
            case EA::FmPlumps: alle(.4f, .25f, 16); break;
            case EA::FmRutscht: nur(e.wert, .05f, .3f, 6); break;
            case EA::FmFertig: alle(.3f, .12f, 18); break;
            case EA::MumieStolpert: rings(e.pos, 3, .25f, .1f, 8); break;
            case EA::MumieZieht: nur(e.wert, .15f, .3f, 24); break;
            case EA::MumieDreht: rings(e.pos, 4, .3f, .2f, 16); break;
            case EA::WurfHebt: nur(e.wert, .25f, .1f, 8), nur(e.nach.x, .1f, .2f, 8); break;
            case EA::WurfFliegt: nur(e.wert, .3f, .25f, 14), nur(e.nach.x, .3f, .1f, 8); break;
            case EA::KurbelDreht: nur(e.wert, .15f, .15f, 20); break;
            case EA::KeRollt: nur(e.wert, .2f + .15f * e.nach.x, .1f, 9); break;
            case EA::KeTrifft: nur(e.wert, .1f, .3f, 7); break;
            case EA::KeAlle: alle(.2f, .3f, 14); break;
            case EA::KeDrueckt: nur(e.wert, .35f, .1f, 14); break;
            case EA::KeFertig:
            case EA::SxFertig: alle(.3f, .12f, 18); break;
            case EA::SxDreht: nur(e.wert, .15f, .15f, 5); break;
            case EA::SxFast: alle(.25f, .03f, 16); break;
            case EA::SxRichtig: alle(.12f, .35f, 14); break;
            case EA::SxDiebWeg: nur(e.wert, .1f, .25f, 6); break;
            case EA::TpLos: alle(.12f, .2f, 40); break;
            case EA::TpKristall: alle(0, .08f, 2); break;
            case EA::TpRing: alle(.08f, .25f, 8); break;
            case EA::TpRumst: alle(.45f, .2f, 14); break;
            case EA::TpStreift: alle(.2f + .2f * e.wert, .05f, 6 + int(6 * e.wert)); break;
            case EA::WinkNein: nur(e.wert, .1f, .3f, 6); break;
            case EA::TpKlaut: alle(.2f, .25f, 10); break;
            case EA::TpFertig: alle(.3f, .12f, 18); break;
            case EA::WlSchaufelt: nur(e.wert, .14f, .08f, 4); break;
            case EA::WlBaut: nur(e.wert, .25f, .1f, 7); break;
            case EA::WlKlopft: nur(e.wert, .18f, .14f, 4); break;
            case EA::WlRollt: alle(.22f, .04f, 24); break;
            case EA::WlHaelt: rings(e.pos, 2.6f, .32f, .1f, 10); break;
            case EA::WlBricht: rings(e.pos, 5, .45f, .2f, 16); break;
            case EA::EsSchnapp: rings(e.pos, 4, .3f, .15f, 7); break;
            case EA::EsPrallt: rings(e.pos, 7, .4f, .1f, 10); break;
            case EA::EsKlappe: rings(e.pos, 8, .32f, .08f, 9); break;
            case EA::EsSalve: rings(e.pos, 9, .36f, .12f, 10); break;
            case EA::EsWurf: nur(e.wert, .3f, .2f, 12); break;
            case EA::EsDach: nur(e.wert, .5f, .25f, 12); break;
            case EA::EsSchloss: nur(e.wert, .3f, .2f, 7); break;
            case EA::EsAnker: rings(e.pos, 7, .35f, .1f, 10); break;
            case EA::EsPackt: nur(e.wert, .25f, .15f, 8); break;
            case EA::EsZerrt: rings(e.pos, 8, .22f, .22f, 14); break;
            case EA::EsPlanke: rings(e.pos, 14, .45f, .2f, 16); break;
            case EA::EsHausNeu: rings(e.pos, 9, .35f, .1f, 12); break;
            // In der Nähe
            case EA::Explosion: rings(e.pos, 2.5f + e.wert, .5f, .25f, 12); break;
            case EA::KrakeKlatscht: rings(e.pos, 6, .42f, .1f, 12); break;
            case EA::LastKracht: rings(e.pos, 2 + e.wert, .3f, .15f, 7); break;
            case EA::Stampf: rings(e.pos, 3 + e.wert, .42f, .08f, 10); break;
            case EA::YetiStampft: rings(e.pos, 14, .4f, .05f, 12); break;
            // Für alle
            case EA::BossWirkt:
            case EA::BossPrallt: rings(e.pos, 12, .42f, .1f, 13); break;
            case EA::SchildKling:
                if (e.wert >= 0) rings(e.pos, 2.6f, .16f, .3f, 4);
                break;
            case EA::BossWandel: alle(.4f, .3f, 34); break;
            case EA::PanzerAb: alle(.4f, .25f, 14); break;
            case EA::PanzerKling: nur(e.wert, .05f, .35f, 4); break;
            case EA::ZielNein: nur(e.wert, .1f, .3f, 6); break;
            case EA::BossKo: alle(.7f, .4f, 34); break;
            case EA::BossRappelt: alle(.3f, .12f, 26); break;
            case EA::FassKnall: rings(e.pos, 5, .45f, .2f, 12); break;
            case EA::FassTickt:
                if (e.wert >= 0) nur(e.wert, .05f, .2f, 3);
                break;
            case EA::AstHieb: rings(e.pos, 3, .25f, .2f, 5); break;
            case EA::AstAb: rings(e.pos, 12, .5f, .3f, 14); break;
            case EA::BossFrei: alle(.5f, .4f, 50); break;
            case EA::Erdbeben: alle(.5f, .1f, 26); break;
            case EA::YetiLawine: alle(.42f, .1f, 45); break;
            case EA::SkWache: alle(.25f, .1f, 9); break;
            case EA::RittBums:
            case EA::WagenRammt:
            case EA::AbRammt:
            case EA::SkBumm:
            case EA::SkRums:
            case EA::KarrenRumst: alle(.42f, .12f, 13); break;
            case EA::KarrenLandet:
                if (e.wert > 0) alle(.42f, .1f, 13);
                break;
            case EA::TauGemeinsam: alle(.42f, .2f, 14); break;
            case EA::KrakeNiest: alle(.45f, .25f, 24); break;
            case EA::Aufstieg: alle(.12f, .32f, 16); break;
            default: break;
        }
}
}  // namespace ruettel
