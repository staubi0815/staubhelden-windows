// Verbindet das Spielgeschehen mit den Klängen.
#include "ereignis.h"
#include <algorithm>
#include <cmath>
#include "ton.h"
using namespace sim;
using ton::K;
static float zufall() {  // gleiche Klänge kommen in leicht verschiedener Höhe
    static uint32_t s = 9;
    return s = s * 1664525u + 1013904223u, .95f + float(s >> 8) / 16777216.f * .10f;
}
static int buTakt = -1;  // je Takt klingt eine Gruppe im Buddelschacht nur einmal
void tonEreignisse(const Welt& w, float mitteX) {
    for (auto& e : w.ereignisse) {
        float x = (e.pos.x - mitteX) / 14;
        auto s = [&](K k, float laut = 1, float hoehe = 1) { ton::spiel(k, laut, x, hoehe); };
        // Fallen laufen im ganzen Level im Takt: nur die in der Nähe sind zu hören
        const float nah = std::clamp(1.6f - std::fabs(e.pos.x - mitteX) / 11, 0.f, 1.f);
        const float z = zufall();
        const float klang[4] = {1, 1.2599f, 1.4983f, 2};  // c e g c
        const bool schleimig = w.boss.art == BA::Schleimkoenig;
        switch (e.art) {
            case EA::BallTritt:  // jeder Pass klingt ein bisschen höher
                s(K::Kick, .7f, .8f * std::pow(1.06f, std::min(e.nach.x, 12.f)));
                if (e.nach.x > 0 && int(e.nach.x) % 5 == 0) s(K::Bluete, .9f);
                break;
            case EA::BallTippt:
                s(K::Plopp, std::min(.5f, e.wert * .09f), .7f);
                break;
            case EA::Treffer:
                s(K::Treffer, std::min(1.f, .55f + e.wert * .03f), z);
                break;
            case EA::Staub:
                s(K::Staub, .8f, z);
                break;
            case EA::Schwung:
                s(K::Schwung, .7f, z);
                break;
            case EA::Wirbel:
                s(K::SchwungGross, .9f, z);
                break;
            case EA::Block:
                s(K::Block, .8f, z);
                break;
            case EA::GoldKugel:
                s(K::Bereit, .6f, .8f);
                break;
            case EA::GoldZurueck:
                s(K::Kick, 1, 1.1f), s(K::PerfekterBlock, .8f, 1.2f);
                break;
            case EA::Haken:
                s(K::Rolle, .6f, 1.4f), s(K::Klappern, .5f, 1.4f);
                break;
            case EA::PerfekterBlock:
                s(K::PerfekterBlock);
                break;
            case EA::SchildPlatzt: s(K::SchwungGross, 1, .7f), s(K::PerfekterBlock, .9f, .7f), s(K::Klappern, .7f, .8f); break;
            case EA::SchildHeil: s(K::PerfekterBlock, .6f, 1.5f); break;
            case EA::SerieVoll: s(K::PerfekterBlock, .4f, 1.8f); break;
            case EA::Schmerz:
                s(K::Schmerz, .9f, z);
                break;
            case EA::Blase:
                s(K::Blase);
                break;
            case EA::Befreit:
                s(K::Befreit);
                break;
            case EA::Heilung:
                s(K::Heilung, .45f);
                break;
            case EA::Schuss:
                s(K::Schuss, .75f, z);
                break;
            case EA::Zauber:
                s(K::Zauber, .7f, z);
                break;
            case EA::Entsteht:
                s(K::Entsteht, .5f, z);
                break;
            case EA::Welle:
                ton::spiel(K::Welle, .9f);
                break;
            case EA::Sieg:
                ton::spiel(K::Sieg);
                break;
            case EA::Neustart:
                ton::spiel(K::Neustart);
                break;
            case EA::Teleport:
                s(K::Teleport, .9f, z);
                break;
            case EA::Wucht:
                s(K::Wucht, .9f, z);
                break;
            case EA::Bereit:
                s(K::Bereit, .7f);
                break;
            case EA::Leer:
                s(K::Leer);
                break;
            case EA::Wechsel:
                s(K::Wechsel);
                break;
            case EA::LichtHeil:
                s(K::Kette, .55f, z);
                break;
            case EA::Explosion:
                s(K::Explosion, .95f, z);
                break;
            case EA::Gefroren:
                s(K::Gefroren, .7f, z);
                break;
            case EA::Splittern:
                s(K::Splittern, 1, z);
                break;
            case EA::Brand:
                s(K::Brand, .6f, z);
                break;
            case EA::Falle:
            case EA::Netz:
                s(K::Netz, .9f, z);
                break;
            case EA::Stoss:
                s(K::Stoss, .9f, z);
                break;
            case EA::Welle2:
                s(K::Ring, .8f, z);
                break;
            case EA::Sprung:
                s(K::Hopp, .8f, (e.nach.x > 0 ? 1.35f : 1.f) * z);
                break;
            case EA::Landet:
                s(K::Tapp, .55f, z);
                break;
            case EA::Sprungschlag:
                s(K::Rums, .7f, 1.25f);
                break;
            case EA::Sturzhieb:
                s(K::Wucht, 1.f, .7f), s(K::Explosion, .45f + .12f * std::min(3.f, e.nach.x), .8f);
                if (e.nach.z == 1) s(K::Rums, 1.f, .6f);
                break;
            case EA::Hagel:
                s(K::Schuss, .8f, 1.f + .1f * e.nach.x);
                break;
            case EA::Huepfkopf:  // jeder Hüpfer klingt etwas höher
                s(K::Block, .6f, .9f + .12f * e.nach.x), s(K::Rolle, .5f, 1.2f);
                break;
            case EA::Kraftschlag:  // der eigene Klang des Schlags kommt dazu
                s(K::Wucht, .7f, .75f);
                if (e.el != El::Kein || w.sp[int(e.wert)].held == Held::Magier) s(K::Zauber, .9f, .6f);
                break;
            case EA::Luftsprint:
                s(K::Schwung, .9f, z * 1.2f);
                break;
            case EA::Rolle:
                s(K::Rolle, .9f, z);
                break;
            case EA::Aufstieg:
                ton::spiel(K::Aufstieg);
                break;
            case EA::Auswahl:
                break;
            case EA::Pfad:
                switch (Kann(int(e.nach.x))) {
                    case Kann::Meister: s(K::Wucht, .8f, .7f); break;
                    case Kann::Echo: s(K::Zauber, .8f, .75f); break;
                    case Kann::Rueckenwind: s(K::Schwung, .8f, .7f); break;
                    case Kann::Huelle: e.nach.z > 0 ? s(K::Bereit, .35f, 1.3f) : s(K::Befreit, .7f, 1.4f); break;
                    case Kann::Goldherz: s(K::Voll, 1.f, .8f); break;
                    case Kann::Geschenkt: s(K::Voll, .6f, 1.3f); break;
                    case Kann::Dritter: s(K::Schwung, .5f, 1.2f); break;
                    default: break;
                }
                break;
            case EA::Gewaehlt:
                ton::spiel(K::Gewaehlt, 1, 0, 1 + .12f * e.wert);
                break;
            case EA::Kombi:
                s(K::Kombi, .9f);
                break;
            case EA::Voll:
                s(K::Voll, .8f);
                break;
            case EA::Trommelschlag:
                s(e.nach.x > 0 ? K::FellGross : K::Fell, e.nach.x > 0 ? .85f : .6f, z);
                break;
            case EA::PfahlSteht:
                s(K::Pfahl, e.nach.x > 0 ? 1.f : .8f, e.nach.x > 0 ? .7f : z);
                if (e.nach.x > 0) s(K::FellGross, .9f, .8f);
                break;
            case EA::PfahlWelle:
                s(e.nach.x == DONNER ? K::Donner
                  : e.nach.x == HERZ ? K::Heilung : K::Mut,
                  e.nach.x == HERZ ? .4f : .75f, z);
                break;
            case EA::Kuppel:
                s(K::Kuppel, .8f);
                break;
            case EA::Anvisiert:
                s(K::Anvisiert);
                break;
            case EA::Bruch:
                s(e.wert == 0   ? K::KrugBricht
                  : e.wert == 3 ? K::Rascheln
                                : K::HolzBricht,
                  .9f, z);
                if (e.nach.x > 0) s(K::Plopp, .7f, 1.2f);
                break;
            case EA::Gehoben:
                s(K::Plopp, .7f, .8f * z), s(K::Schwung, .4f, 1.2f);
                break;
            case EA::Abgestellt:
                s(K::Klonk, .5f, 1.1f * z);
                break;
            case EA::Geworfen:
                s(K::Schwung, .8f, .85f * z);
                break;
            case EA::PiekserKlickt:
                if (nah > 0) s(K::Tick, .5f * nah, .7f);
                break;
            case EA::PiekserHoch:
                if (nah > 0) s(K::Knack, .7f * nah, 1.25f);
                break;
            case EA::Gepiekst:
                s(e.wert < 0 ? K::Plopp : K::Hopp, .8f, 1.2f);
                break;
            case EA::MaulKnurrt:
                if (nah > 0) s(K::Brummen, .45f * nah, 1.3f);
                break;
            case EA::SteinRollt:
                if (nah > 0) s(K::Rums, .5f * nah, 1.1f);
                break;
            case EA::GuckStarr:
                s(K::Klonk, .55f, 1.5f);
                break;
            case EA::GuckLos:
                s(K::Tick, .6f, 1.3f);
                break;
            case EA::SteinBricht:
                s(K::KrugBricht, .9f, .6f);
                break;
            case EA::LastKracht:
                s(K::Klonk, .8f, e.nach.x == float(int(BR::Fass)) ? .6f : .9f);
                break;
            case EA::Podest:
                s(K::Sternchen, .9f, .85f);
                s(K::Sternchen, .7f, 1.27f);
                break;
            case EA::Item: {
                static const K WAS[ITEMS] = {K::Saft, K::Puff, K::Puff, K::Schwung, K::Plopp, K::Mut};
                const int it = std::clamp(int(e.nach.x), 0, ITEMS - 1);
                s(WAS[it], .9f, it == int(It::Heilwolke) ? 1.25f : it == int(It::Nebelkugel) ? .85f : 1.f);
                if (it == int(It::Helfertier)) s(K::Hopp, .7f, 1.3f);
                break;
            }
            case EA::ItemDa:
                s(K::Stueck, .8f, 1.12f);
                break;
            case EA::ItemWahl:
                s(K::Tick, .8f);
                break;
            case EA::ItemNein:
                s(K::Leer);
                break;
            case EA::Stinkt:
                s(K::Puff, .8f, .75f);
                s(K::Pfft, .9f, .7f);
                break;
            case EA::HelferStupst:
                s(K::Kick, .7f, 1.3f);
                break;
            case EA::HelferWeg:
                s(K::Plopp, .6f, .8f);
                break;
            case EA::Sternchen:
                s(K::Sternchen, .8f);
                break;
            case EA::Haufen:
                s(K::Haufen, 1, z);
                break;
            case EA::Platz:
                ton::spiel(K::Platz);
                break;
            case EA::PlatzFrei:
                ton::spiel(K::PlatzFrei);
                break;
            case EA::Truhe:
                s(K::Truhe);
                break;
            case EA::Stueck:
                s(e.nach.x > .5f ? K::Herz : K::Stueck);
                break;
            case EA::Klang:
                ton::spiel(K::Klangkiste);
                break;
            case EA::Saft:
                s(K::Saft);
                break;
            case EA::Keks:
                s(K::Bereit);
                s(K::Stueck, .8f);
                break;
            case EA::Laterne:
                s(K::Laterne, e.wert > 0 ? 1.f : .8f, e.wert > 0 ? 1.f : 1.12f);
                break;
            case EA::AlleHell:
                ton::spiel(K::Motiv, .9f);
                break;
            case EA::Wind:
                ton::spiel(K::Wind);
                break;
            case EA::Platte:
                s(K::Platte, 1, klang[int(e.wert) & 3]);
                break;
            case EA::Tor:
                s(K::Tor);
                break;
            case EA::WiederDa:
                s(K::Plopp, .7f, 1.2f * z);
                break;
            case EA::Geholt:
                s(K::Geholt);
                break;
            case EA::Zusammen:
                s(K::Anvisiert, .8f, .7f);
                break;
            case EA::BossDa:
                ton::spiel(K::Brummen);
                break;
            case EA::BossAnsage:
                s(schleimig ? K::Blubber : w.boss.art == BA::Anklopfer ? K::Eimer : K::Knarren, .9f, z - .08f * e.wert);
                break;
            case EA::BossWirkt:
            case EA::BossPrallt:
                s(K::Rums, 1, z);
                if (schleimig) s(K::Platsch, 1, .7f);
                break;
            case EA::BossWankt:
                break;  // klingt mit dem Hinsetzen, siehe tonTakt
            // Boss mit Ziel. Für alle dieselben Klänge, damit man sie wiedererkennt
            case EA::PanzerAb: s(K::Splittern, .9f, .8f), s(K::Kombi, .9f, .9f + .12f * float(int(e.nach.x) % 10)); break;
            case EA::PanzerKling: s(K::Kling, .55f, z * .85f); break;
            case EA::ZielNein: s(K::Leer, .8f); break;
            case EA::ZielHilfe: s(K::Befreit, .9f, 1.1f); break;
            case EA::BossKo: s(K::Rums, 1, .6f), ton::spiel(K::Voll); break;
            case EA::BossRappelt: s(K::Brummen, 1, 1.1f); break;
            case EA::AstHieb: s(K::Wucht, .8f, 1.2f), s(K::Knarren, .5f, 1.5f); break;
            case EA::AstAb: s(K::Knarren, 1, .8f), s(K::Splittern, 1, .6f); break;
            // Fässer zum Werfen
            case EA::FassRollt: s(K::Rutsch, .5f, .8f); break;
            case EA::FassDa: s(K::Klonk, .5f, .8f), s(K::Bimm, .3f, 1.3f); break;
            case EA::FassZuendet: s(K::Pfft, .7f, 1.3f); break;
            case EA::FassTickt: s(K::Tick, .7f, 1.2f + .5f * std::max(0.f, 1 - e.nach.x / 120)); break;
            case EA::FassKnall: e.wert > .5f ? s(K::Donner, .7f, 1.3f) : s(K::Explosion, .8f, .9f * z); break;
            case EA::FassFort: s(K::Puff, .4f); break;
            case EA::FassTrifft: s(K::Rums, 1, .9f), s(K::Splittern, .6f); break;
            case EA::DrSchwebt: ton::spiel(K::Wind, .8f, 0, .8f), ton::spiel(K::SchwungGross, .7f, 0, .6f); break;
            case EA::BossWandel:
                ton::spiel(K::Wandel);
                break;
            case EA::BossFrei:
                ton::spiel(K::Erloest);
                break;
            case EA::Einschlag:
                s(K::Plopp, .8f, z);
                break;
            case EA::Abprall:
                s(K::Klonk, .7f, z);
                break;
            case EA::Trommel:
                s(K::Trommeln, .6f, z);
                break;
            case EA::Kick:
                s(K::Kick, .9f, z);
                break;
            case EA::Puff:
                s(K::Puff, .9f, z);
                break;
            case EA::SockeFaellt:
                s(K::Plopp, .8f, .8f);
                break;
            case EA::SockeHoch:
                s(K::Los, .8f, 1.15f);
                break;
            case EA::BaumFrei:
                s(K::Bluete);
                break;
            case EA::Imbiss:
                s(K::Mampf);
                break;
            case EA::Platsch:
                s(K::Platsch, e.wert > 1.5f ? 1.f : .55f, e.wert > 1.5f ? .72f * z : 1.15f * z);
                break;
            case EA::Busch:
                s(K::Rascheln, 1, z);
                break;
            case EA::Geklaut:
                s(K::Geklaut);
                break;
            case EA::KuchenHeim:
                s(K::Gerettet);
                break;
            case EA::KuchenWeg:
                s(K::Mampf, .9f, .8f);
                break;
            case EA::Krone:
                s(K::Krone);
                break;
            case EA::Glocke:
                s(K::Glocke);
                break;
            case EA::Wach:
                s(K::Anvisiert, .7f, 1.3f * z);
                break;
            case EA::TorTreffer:
                if (e.wert <= 0) {
                    s(K::Klonk, .5f, 1.6f * z);
                    break;
                }
                s(K::TorSchlag, e.wert > 3 ? 1.f : .75f, e.wert > 3 ? .72f : z);
                if (e.wert > 3) s(K::Rums, 1, .85f);
                break;
            case EA::TorHeil:
                s(K::TorHeil);
                break;
            case EA::TorBricht:
                ton::spiel(K::TorBricht);
                break;
            case EA::WurzelBricht:
                s(K::Wurzel, .9f, z);
                break;
            case EA::WurzelWeg:
                s(K::Bluete, .9f, e.wert > 0 ? 1.12f : 1);
                break;
            case EA::Fest:
                s(K::Fest);
                break;
            case EA::Los:
                s(K::Los);
                break;
            case EA::Gefunden:
                s(K::Gefunden, .9f, int(e.wert) == int(DA::Wimpel) ? 1.12f : 1);
                break;
            case EA::Fehlt:
                s(K::Frage);
                break;
            case EA::FahneHoch:
                s(K::FahneHoch);
                break;
            case EA::FahneFaellt:
                s(K::Klonk, .8f, .8f);
                break;
            case EA::FahneRaub:
                s(K::Geklaut);
                break;
            case EA::FahneWeg:
                s(K::Geklaut, .7f, .8f);
                break;
            case EA::FahneHeim:
                s(K::Daheim);
                break;
            case EA::KugelDa:
                ton::spiel(K::Bereit);
                s(K::Gefunden, .8f, .8f);
                break;
            case EA::Kraft:
                if (e.nach.z > 0)
                    s(K::Bereit, .9f, 1.25f);
                else
                    s(K::Mut), ton::spiel(K::Aufstieg, .8f, 0, 1.12f);
                break;
            case EA::KraftBald:
                s(K::Anvisiert, .9f, .8f);
                break;
            case EA::KraftAus:
                s(K::Geholt, .6f, .8f);
                break;
            case EA::Stampf:
                s(K::Rums, 1, .9f * z);
                break;
            case EA::Erdbeben:
                ton::spiel(K::Rums, 1, 0, .65f);
                ton::spiel(K::Donner, .9f, 0, .7f);
                break;
            case EA::Platt:
                s(K::Plopp, .9f, 1.3f * z);
                break;
            case EA::Fliegt:
                s(K::Kick, .9f, 1.2f * z);
                break;
            case EA::SpielRunde:
                if (e.wert > 1) ton::spiel(K::Welle, .8f, 0, 1.12f);
                break;
            case EA::BallSchuss: {  // je länger der Riesenapfel fliegt, desto höher
                const BS b = BS(int(e.nach.x));
                s(K::Kick, 1, b == BS::Dick ? .7f : b == BS::Riesig ? .8f + .06f * std::min(8.f, e.nach.z) : z);
                if (b == BS::Riesig || b == BS::Gold) s(K::Wucht, .7f, 1.1f);
                break;
            }
            case EA::BallPrallt:
                s(K::Plopp, .7f, 1.25f * z);
                break;
            case EA::BallKlackt:
                s(K::Klonk, .8f, 1.35f * z);
                break;
            case EA::BallPlatzt:
                s(K::Platsch, 1, .8f), s(K::Puff, .8f, 1.2f);
                break;
            case EA::Eingelocht:
                s(K::Platsch, .9f, z), s(K::Gefunden, .9f, .9f + .12f * std::min(4.f, e.nach.x));
                break;
            case EA::ApfelWurf:
                s(K::Rascheln, e.wert > 0 ? 1.f : .7f, e.wert > 0 ? .8f : 1.1f * z);
                break;
            case EA::BaumTreffer:
                s(K::Haufen, .9f, z), s(K::Knarren, .7f, 1.2f);
                break;
            case EA::GoldDa:
                s(K::Bereit, .8f, 1.12f);
                break;
            case EA::GoldTrifft:
                s(K::Rums, .9f, 1.15f), s(K::Kombi, .9f);
                break;
            case EA::BaumKracht:
                s(K::Rums, 1, .75f), s(K::Rascheln, 1, .8f), s(K::Bluete, .8f);
                break;
            case EA::Knoten:
                s(K::Wurzel, 1, .8f), s(K::Kombi, .9f, 1.12f);
                break;
            case EA::KarrenHuepft:
                s(K::Kick, .9f, e.wert < 0 ? .8f : 1.2f);
                if (e.wert < 0) s(K::SchwungGross, 1, .6f), s(K::Kombi, 1);
                if (e.nach.x > 0) s(K::Schwung, .6f, 1.3f);
                break;
            case EA::KarrenKuchenrad: s(K::Klonk, .7f, 1.3f), s(K::Gefunden, .9f); break;
            case EA::KarrenJubelt: s(K::Kombi, .7f, 1.1f + .12f * e.wert); break;
            case EA::KarrenLandet:
                s(K::Klonk, .9f, e.wert > 0 ? .6f : .9f * z);
                if (e.wert > 0) s(K::Rums, 1, .8f), s(K::Gefunden, 1);
                break;
            case EA::KarrenRumst:
                s(K::Rums, 1, .95f), s(K::Knarren, .8f, 1.3f);
                break;
            case EA::KarrenKratzt:
                s(K::Knarren, .5f, 1.5f * z);
                break;
            case EA::KarrenKippt:
                s(K::Rums, 1, .7f), s(K::TorBricht, .8f), s(K::Schwindel, .8f);
                break;
            case EA::KarrenPlatsch:
                s(K::Platsch, .9f, 1 + .1f * e.wert);
                break;
            case EA::SternDa:  // jeder klingt ein bisschen höher als der letzte
                s(K::Stueck, .6f, .9f + .05f * float(int(e.wert) % 9));
                break;
            case EA::KuchenFang:
                s(K::Gefunden, .9f, 1.1f);
                break;
            case EA::RittHops:
                s(K::Plopp,
                  e.wert < 0     ? .4f
                  : e.nach.x > 0 ? .9f
                                 : .5f,
                  (e.wert < -1    ? .5f
                   : e.nach.x > 0 ? .8f
                                  : 1.25f) *
                      z);
                if (e.nach.x > 0) s(K::SchwungGross, .5f, .9f);
                if (e.nach.x > 1) s(K::Sieg, .9f);
                break;
            case EA::RittLandet:
                s(K::Platsch, e.nach.x > 0 ? .7f : .28f, (e.nach.x > 0 ? .9f : 1.4f) * z);
                break;
            case EA::RittFang:
                s(K::Platsch, .8f, 1.1f), s(K::FahneHoch, 1);
                break;
            case EA::RittFeder:
                s(K::Kick, 1, 1.3f), s(K::Kombi, .7f);
                break;
            case EA::RittSchreck:
                s(K::Anvisiert, .6f, 1.4f * z);
                break;
            case EA::RittMuede:
                s(K::Puff, .6f, e.wert > 0 ? .6f : 1.3f * z);
                break;
            case EA::RittAnsage:
                s(K::Brummen, .7f, 1.2f);
                break;
            case EA::RittBums:
                s(K::Rums, 1, .8f), s(K::Platsch, 1, .7f);
                break;
            case EA::RittChef:
                if (e.wert < 0)
                    s(K::Kick, .9f, .9f);
                else
                    s(K::Puff, 1, .8f), s(K::Blubber, .9f), s(K::Kombi, .9f);
                break;
            case EA::RittUmgeworfen:
                s(K::Schwindel, .7f, 1.2f);
                break;
            case EA::RittGeschafft:
                s(K::Daheim, 1);
                break;
            case EA::GsTakt: {  // Die Band: große Trommel und Bass auf 1 und 3, kleine Trommel auf 2 und 4
                const int k = int(e.wert) - 4;
                if (k < 0) {
                    ton::spiel(K::Fell, .8f, 0, k == -4 ? 1.3f : 1.05f);
                    break;
                }
                const int takt = k / 4 % 8;
                const bool ganz = e.nach.x > 2.5f ? k >= 32 : e.nach.x > 1.5f;
                const int grund = takt == 4 ? 5 : takt == 6 || (takt == 7 && !ganz) ? 7 : 0;
                if (k % 2)
                    ton::spiel(K::Fell, .5f, 0, 1);
                else
                    ton::spiel(K::FellGross, .7f, 0, .9f),
                        ton::spiel(K::Klangstab, .55f, 0, std::pow(2.f, float(grund - (k % 4 ? 17 : 24)) / 12));
                ton::spiel(K::Schelle, .16f, .3f, 1.1f);
                break;
            }
            case EA::GsTon: {
                static const int HALBTON[] = {0, 2, 4, 5, 7, 9, 11, 12};
                const float h = std::pow(2.f, float(HALBTON[std::clamp(int(e.wert), 0, 7)]) / 12);
                s(K::Klangstab, e.nach.x > 3.5f ? .45f : 1.f, h);
                if (e.nach.x > 1.5f && e.nach.x < 3) s(K::Klangstab, .3f, h * 2);
                if (e.nach.z > 0 && int(e.nach.z) % 10 == 0) s(K::Bluete, .7f);
                break;
            }
            case EA::GsKlonk:
                s(K::Klonk, .35f, .8f);
                break;
            case EA::GsVerpasst:
                s(K::Klonk, .3f, .6f);
                break;
            case EA::GsSchmilzt:
                ton::spiel(K::Splittern, .9f, 0, .8f), ton::spiel(K::Tauen, .9f), ton::spiel(K::Kombi, .8f);
                if (e.wert < .5f) ton::spiel(K::Bimm, 1);
                break;
            case EA::FussAnstoss:
                ton::spiel(K::Pfiff, .7f);
                break;
            case EA::FussTritt:
                if (e.nach.x > 8)
                    s(e.nach.z > .5f ? K::SchwungGross : K::Kick, .9f, e.nach.z > .5f ? 1.f : z), s(K::Kick, .7f, .8f);
                else
                    s(K::Plopp, .28f, z);
                break;
            case EA::FussPurzelt:
                s(K::Klappern, .6f, 1.2f * z), s(K::Treffer, .5f, z);
                break;
            case EA::FussGehalten:
                s(K::Klonk, .6f), s(K::Kichern, .5f);
                break;
            case EA::FussTor:
                ton::spiel(K::Pfiff, .6f);
                if (e.wert > .5f)
                    ton::spiel(K::Kombi, .9f), ton::spiel(K::Troete, .6f);
                else
                    ton::spiel(K::Kichern, .7f);
                break;
            case EA::FussNochmal:
                ton::spiel(K::Frage, .8f);
                break;
            case EA::DsTon: {  // zehn Töne, zusammen ein kleines Lied
                static const int LIED[10] = {0, 4, 7, 9, 7, 12, 7, 9, 11, 12};
                const float h = std::pow(2.f, float(LIED[std::clamp(int(e.wert) - 1, 0, 9)]) / 12);
                ton::spiel(K::Klangstab, .9f, h), ton::spiel(K::Bimm, .5f, h);
                break;
            }
            case EA::DsLicht:
                ton::spiel(K::Sternchen, .5f);
                break;
            case EA::DsRunde:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Knirsch, .5f, .7f);
                break;
            case EA::DsWechsel:
                ton::spiel(K::Knarren, .9f), ton::spiel(K::Tick, .8f);
                break;
            case EA::DsFass:
                s(K::Rums, .4f, 1.5f);
                break;
            case EA::DsBums:
                s(K::Pluff, .9f), s(K::Treffer, .5f, z);
                break;
            case EA::DsKrach:
                s(K::HolzBricht, .9f);
                break;
            case EA::DsKnapp:
                ton::spiel(K::Tick, .9f);
                break;
            case EA::DsNochmal:
                ton::spiel(K::Frage, .8f), ton::spiel(K::Knarren, .8f);
                break;
            case EA::DsFertig:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Glocke, .7f);
                break;
            case EA::Winzig:
                s(K::Plopp, .7f, 1.5f), s(K::Pfiff, .35f, 1.4f);
                if (e.nach.x > .5f) ton::spiel(K::Schwindel, .8f);
                break;
            case EA::SuNimmt:
            case EA::SuFaengt:
                s(K::Hopp, .5f, 1.1f * z);
                break;
            case EA::SuWirft:
            case EA::TeWirft:
                s(K::Schwung, .55f, (e.art == EA::TeWirft ? .8f : 1.1f) * z);
                break;
            case EA::SuLegt:
                s(K::Tapp, .5f, .8f * z);
                break;
            case EA::SuPlatsch:  // je weniger fehlt, desto höher
                s(K::Platsch, .8f, z), s(K::Klangstab, .7f, std::pow(2.f, float(9 - 2 * std::clamp(int(e.nach.z), 0, 5)) / 12));
                break;
            case EA::SuFalsch:
                s(K::Blubber, 1, .6f), s(K::Brummen, .5f, 1.3f);
                break;
            case EA::SuRuehrt:
                s(K::Blubber, .4f, 1.2f * z), s(K::Knarren, .25f, 1.4f * z);
                break;
            case EA::SuUeber:
                ton::spiel(K::Pfft, .9f), ton::spiel(K::Blubber, .9f, 0, .8f);
                break;
            case EA::SuMausKommt:
                s(K::Rascheln, .6f, 1.4f), s(K::Quak, .3f, 2.2f);
                break;
            case EA::SuMausHat:
                s(K::Geklaut, .8f);
                break;
            case EA::SuMausFort:
                s(K::Kichern, .5f, 1.4f);
                break;
            case EA::SuGerettet:
                s(K::Gerettet, .8f);
                break;
            case EA::SuAlles:
            case EA::SuRunde:
            case EA::TeRunde:
                ton::spiel(K::Kombi, .8f);
                break;
            case EA::SuRegale:
                s(K::Rolle, .8f, .8f), s(K::Klappern, .5f);
                break;
            case EA::SuKnapp:
                ton::spiel(K::Tick, .9f), ton::spiel(K::Troete, .4f);
                break;
            case EA::SuNochmal:
            case EA::TeNochmal:
                ton::spiel(K::Frage, .8f);
                break;
            case EA::SuGekocht:
            case EA::TeLacht:
                ton::spiel(K::Glocke, .7f), ton::spiel(K::Mampf, .6f);
                break;
            case EA::SuFertig:
            case EA::TeFertig:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Glocke, .7f);
                if (e.art == EA::TeFertig) ton::spiel(K::Niesen, 1, 0, .6f);
                break;
            case EA::TeFaengt:
                s(K::Klonk, .5f, 1.5f * z);
                if (e.nach.x > .5f) ton::spiel(K::Kombi, .7f);
                break;
            case EA::TeStapelt:  // der Stapel wächst, der Ton steigt mit
                s(K::Klangstab, .6f, std::pow(2.f, float(int(e.nach.x) % 13) / 12)), s(K::Klonk, .25f, 1.8f);
                break;
            case EA::TeScherben:
                s(K::KrugBricht, .8f, 1.3f * z);
                break;
            case EA::TeHeiss:
                s(K::Pfft, .7f), s(K::Hopp, e.wert > .5f ? .9f : .3f, 1.3f);
                break;
            case EA::TeVoll:
                s(K::Leer, .6f);
                break;
            case EA::TeTorte:
                ton::spiel(K::Gefunden, .9f), ton::spiel(K::Trommeln, .6f);
                break;
            // ----- Welt 5: Strand, Planken, Floß
            case EA::FlutWarnt:  // das Wasser zieht sich zurück
                ton::spiel(K::Sog, .5f, 0, .7f), ton::spiel(K::Glocke, .5f, 0, 1.3f);
                break;
            case EA::FlutKommt:
                ton::spiel(K::Welle, .9f, 0, .7f), ton::spiel(K::Platsch, .6f, 0, .6f);
                break;
            case EA::FlutTrifft:
                s(K::Platsch, .8f, .8f * z);
                break;
            case EA::FlutGehuepft:
                s(K::Klangstab, .5f, 1.25f * z);
                break;
            case EA::KrabbeHebt:
                s(K::Knarren, .5f, 1.6f * z);
                break;
            case EA::KrabbeSchnappt:
                s(K::Klappern, .7f, 1.4f * z), s(K::Leer, .4f);
                break;
            case EA::KrabbePackt:
                s(K::Klonk, .8f, 1.3f * z), s(K::Kichern, .5f, .8f);
                break;
            case EA::BuddlerWarnt:
                s(K::Rascheln, .8f, .7f * z), s(K::Knirsch, .6f, .8f);
                break;
            case EA::BuddlerHoch:
                s(e.wert > 0 ? K::Plopp : K::Haufen, .9f, (e.wert > 0 ? .8f : 1.3f) * z);
                if (e.wert > 0) s(K::Schwindel, .5f);
                break;
            case EA::BuddlerBums:
                s(K::Klonk, .9f, .8f * z), s(K::Schwindel, .6f);
                break;
            case EA::PlPlatsch:
                s(K::Platsch, .9f, z);
                break;
            case EA::PlMuschel:  // je mehr, desto höher
                s(K::Klangstab, .8f, std::pow(2.f, std::min(12.f, e.nach.x) / 12));
                break;
            case EA::PlKnarrt:
                s(K::Knarren, .45f, 1.3f * z);
                break;
            case EA::PlSinkt:
                s(K::Blubber, .6f, .9f * z);
                break;
            case EA::PlAuf:
                s(K::Plopp, .35f, .7f * z);
                break;
            case EA::PlRunde:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Motiv, .6f);
                break;
            case EA::PlKnapp:
                ton::spiel(K::Tick, 1), ton::spiel(K::Glocke, .6f);
                break;
            case EA::PlNochmal:
            case EA::FlNochmal:
                ton::spiel(K::Blubber, .8f, 0, .7f), ton::spiel(K::Pfeife, .6f, 0, .8f);
                break;
            case EA::PlFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.2f);
                break;
            case EA::FlRumst:
                s(K::Rums, .8f, 1.1f * z), s(K::Knarren, .7f, .8f);
                break;
            case EA::FlGlocke:  // je mehr, desto höher
                s(K::Glocke, .8f, std::min(1.8f, 1 + .08f * e.wert)), s(K::Sternchen, .4f);
                break;
            case EA::FlStrudel:
                s(K::Sog, .8f, .8f), s(K::Schwindel, .5f);
                break;
            case EA::FlKrabbe:
                s(K::Platsch, .7f, 1.2f), s(K::Klappern, .7f, 1.4f);
                break;
            case EA::FlKrabbeKlaut:
                s(K::Glocke, .5f, .7f), s(K::Platsch, .5f, 1.2f);
                break;
            case EA::FlKrabbeWeg:
                s(K::Stoss, .7f, 1.2f * z), s(K::Platsch, .7f, z);
                break;
            case EA::FlSinkt:
                s(K::Blubber, 1, .6f), s(K::Knarren, .8f, .6f);
                break;
            case EA::FlRunde:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Pfeife, .5f);
                break;
            case EA::FlWelle:
                ton::spiel(K::Welle, 1, 0, .6f), ton::spiel(K::Kombi, 1);
                break;
            case EA::FlLandet:
                s(K::Rutsch, .9f, .7f), ton::spiel(K::Troete, .8f, 0, 1.1f);
                break;
            // ----- 5-2: Strandgut und Tauchen
            case EA::SgNimmt:
            case EA::SgFaengt:
                s(K::Hopp, .5f, (e.nach.x >= 3 ? .75f : 1.1f) * z);
                break;
            case EA::SgWirft:
                s(K::Schwung, .55f, 1.05f * z);
                break;
            case EA::SgLegt:
                s(K::Tapp, .5f, .8f * z);
                break;
            case EA::SgDrin:  // je weniger fehlt, desto höher
                s(K::Klonk, .6f, (e.nach.x >= 3 ? .7f : 1.1f) * z), s(K::Klangstab, .7f, std::pow(2.f, float(9 - std::clamp(int(e.nach.z), 0, 9)) / 12));
                break;
            case EA::SgSpuelt:
                s(K::Platsch, .5f, .8f * z);
                break;
            case EA::SgAnspuelt:
                s(K::Platsch, .35f, 1.3f * z);
                break;
            case EA::SgKrabbe:
                s(K::Klappern, .7f, 1.4f);
                break;
            case EA::SgKrabbeHat:
                s(K::Geklaut, .7f);
                break;
            case EA::SgKrabbeWeg:
                s(K::Stoss, .7f, 1.2f * z), s(K::Kichern, .4f, 1.3f);
                break;
            case EA::SgRunde:
            case EA::TaRunde:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Pfeife, .5f);
                break;
            case EA::SgKnapp:
            case EA::TaEile:
                ton::spiel(K::Tick, 1), ton::spiel(K::Glocke, .6f);
                break;
            case EA::SgNochmal:
            case EA::TaNochmal:
                ton::spiel(K::Blubber, .8f, 0, .7f), ton::spiel(K::Frage, .7f);
                break;
            case EA::SgFertig:
            case EA::TaFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.2f);
                break;
            case EA::TaStoss:
                s(K::Blubber, .45f, 1.5f * z), s(K::Schwung, .25f, .7f);
                break;
            case EA::TaStupst:
                s(K::Plopp, .6f, .9f * z);
                break;
            case EA::TaBlase:
                s(K::Blubber, .3f, 1.1f * z);
                break;
            case EA::TaAtmet:
                s(K::Plopp, .8f, 1.4f * z), s(K::Klangstab, .5f, 1.2f);
                break;
            case EA::TaGerettet:
                s(K::Gerettet, .9f), s(K::Plopp, .7f, 1.2f);
                break;
            case EA::TaKnapp:
                s(K::Tick, .8f, 1.2f);
                break;
            case EA::TaSchlapp:
                s(K::Blubber, 1, .6f);
                break;
            case EA::TaAuf:
                s(K::Knarren, .22f, 1.6f * z);
                break;
            case EA::TaSchnapp:
                s(K::Klappern, .7f, .8f), s(K::Klonk, .4f, .8f);
                break;
            case EA::TaNimmt:
                s(K::Sternchen, .7f, z), s(K::Klangstab, .6f, e.nach.x >= 3 ? .8f : 1.3f);
                break;
            case EA::TaFaellt:
                s(K::Tapp, .6f, .7f);
                break;
            case EA::TaKitzelt:
                s(K::Kichern, .8f, 1.2f * z);
                break;
            case EA::TaDrin:  // je weniger fehlt, desto höher
                s(K::Klonk, .5f, 1.5f * z), s(K::Klangstab, .8f, std::pow(2.f, float(9 - std::clamp(int(e.nach.z), 0, 9)) / 12));
                break;
            case EA::TaGeschafft:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Glocke, .6f);
                break;
            // ----- 5-4: Schiffsfahrt und Kanonengolems
            case EA::LfPosten:
            case EA::SfPosten:
            case EA::SfNimmt:
                s(K::Klonk, .45f, 1.2f * z);
                break;
            case EA::SfLaedt:
                s(K::Klonk, .6f, .8f * z), s(K::Tick, .5f, .8f);
                break;
            case EA::SfLeer:
                s(K::Leer, .5f, 1);
                break;
            case EA::SfSchuss:
                s(K::Explosion, .5f, 1.35f * z), s(K::Stoss, .5f, .7f);
                break;
            case EA::SfTrifft:
                s(K::Rums, .6f, 1.2f * z), s(K::Staub, .5f, 1);
                break;
            case EA::SfTurmWeg:
                s(K::Haufen, .8f, .9f * z), s(K::Platsch, .5f, .8f), s(K::Kombi, .4f, 1.2f);
                break;
            case EA::SfFestungWeg:
                ton::spiel(K::Haufen, .9f, 0, .7f), ton::spiel(K::Platsch, .7f, 0, .6f), ton::spiel(K::Kombi, .8f);
                break;
            case EA::SfZielt:
                s(K::Brummen, .4f, 1.4f * z);
                break;
            case EA::SfEinschlag:
                s(K::Explosion, .45f, .9f * z), s(K::Platsch, .5f, 1);
                break;
            case EA::SfPurzelt:
                s(K::Schwindel, .5f, 1.1f * z);
                break;
            case EA::SfLeck:
                s(K::Splittern, .3f, .7f * z), s(K::Blubber, .7f, .9f);
                break;
            case EA::SfFlickt:
                s(K::Klonk, .6f, 1.5f * z);
                break;
            case EA::SfDicht:
                s(K::Klangstab, .7f, 1.2f), s(K::Sternchen, .4f, 1);
                break;
            case EA::SfRumst:
                ton::spiel(K::Rums, .8f, 0, .7f), ton::spiel(K::Platsch, .6f, 0, .8f), ton::spiel(K::Knarren, .4f, 0, .6f);
                break;
            case EA::SfSchatz:
                s(K::Platsch, .4f, 1.2f), s(K::Stueck, .8f, 1);
                break;
            case EA::SfFestung:
                ton::spiel(K::Troete, .6f, 0, .7f), ton::spiel(K::Brummen, .5f, 0, .7f);
                break;
            case EA::SfKnapp:
                ton::spiel(K::Blubber, .8f, 0, .6f), ton::spiel(K::Glocke, .5f, 0, .9f);
                break;
            case EA::SfVoll:
                ton::spiel(K::Blubber, .9f, 0, .5f), ton::spiel(K::Platsch, .7f, 0, .6f);
                break;
            case EA::SfNochmal:
                ton::spiel(K::Frage, .7f);
                break;
            case EA::SfRunde:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Glocke, .5f, 0, 1.2f);
                break;
            case EA::SfGeschafft:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Glocke, .6f);
                break;
            case EA::SfFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.1f);
                break;
            case EA::GoZielt:
                s(K::Brand, .4f, 1.3f * z), s(K::Knarren, .3f, 1.2f);
                break;
            case EA::GoSchuss:
                s(K::Explosion, .6f, 1.2f * z), s(K::Plopp, .5f, .6f);
                break;
            case EA::GoBleibt:
                s(K::Klonk, .5f, .7f * z), s(K::Brand, .5f, 1.6f);
                break;
            case EA::GoKnall:
                s(K::Explosion, .8f, .9f * z);
                break;
            case EA::GoZurueck:
                s(K::Klonk, .8f, 1.4f), s(K::SchwungGross, .6f, 1.2f * z);
                break;
            case EA::GoTrifft:
                s(K::Rums, .8f, 1), s(K::Klangstab, .5f, .8f);
                break;
            case EA::GoFaellt:
                s(K::Rums, .6f, 1.2f * z), s(K::Schwindel, .5f, 1);
                break;
            case EA::GoAuf:
                s(K::Klonk, .4f, .8f * z);
                break;
            case EA::GoRumst:
                s(K::Rums, .7f, .9f * z);
                break;
            case EA::GoTurm:
                ton::spiel(K::Troete, .6f, 0, .8f), ton::spiel(K::Kichern, .5f);
                break;
            case EA::GoRing:
                s(K::Rums, .6f, .7f), s(K::Welle, .5f, 1);
                break;
            case EA::GoKippt:
                ton::spiel(K::Haufen, .9f, 0, .8f), ton::spiel(K::Rums, .8f, 0, .8f), ton::spiel(K::Schwindel, .6f);
                break;
            case EA::GoWuetend:
                s(K::Brummen, .8f, .8f);
                break;
            // ----- 6-2: Eimerkette und Kalte Füße
            case EA::EiBruecke:
            case EA::FrKalt:
                ton::spiel(K::Tor, .7f), ton::spiel(K::Kombi, .8f);
                break;
            case EA::EiFertig:
            case EA::FrFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.1f);
                break;
            case EA::KrHeiss:
                s(K::Brand, .7f, 1.4f * z), s(K::Welle, .5f, 1.6f);
                break;
            case EA::KrLandet:
                s(K::Staub, .6f, .9f * z);
                break;
            case EA::EiNimmt:
                s(K::Klonk, .35f, 1.5f * z);
                break;
            case EA::EiSteht:
                s(K::Klonk, .4f, 1.1f * z);
                break;
            case EA::EiVoll:
                s(K::Blubber, .6f, 1.5f), s(K::Klangstab, .5f, 1.2f);
                break;
            case EA::EiWirft:
                s(K::Welle, .5f, 1.2f * z);
                break;
            case EA::EiFaengt:  // in der Kette klingt jeder Fang höher
                s(K::Block, .4f, 1.3f * z), s(K::Klangstab, .5f, 1 + .12f * float(w.eimer.kette % 8));
                break;
            case EA::EiLandet:
                s(K::Haufen, .6f, 1.1f * z);
                break;
            case EA::EiPlatsch:
                s(K::Platsch, .8f, z);
                break;
            case EA::EiWeg:
                s(K::Brand, .6f, 1.1f * z), s(K::Blubber, .5f, .7f);
                break;
            case EA::EiGiesst:
                s(K::Platsch, .6f, 1.1f * z), s(K::Pfft, .9f, .7f * z), s(K::Knirsch, .4f, .7f);
                break;
            case EA::EiSchwer:
                s(K::Block, .3f, .6f);
                break;
            case EA::EiBlase:
                s(K::Blubber, .8f, .6f);
                break;
            case EA::EiBlasePlatzt:
                s(K::Plopp, .8f, .6f), s(K::Explosion, .4f, 1.2f * z);
                break;
            case EA::EiBlaseFest:
                s(K::Pfft, .9f, .9f), s(K::Klangstab, .6f, 1.5f);
                break;
            case EA::EiRunde:
            case EA::FrRunde:
                ton::spiel(K::Brummen, .8f, 0, .7f), ton::spiel(K::Rums, .6f, 0, .7f);
                break;
            case EA::FrKuehlt:
                s(K::Pfft, .8f, 1.2f - .5f * std::min(1.f, e.nach.x / 160)), s(K::Klangstab, .5f, .8f + .7f * std::min(1.f, e.nach.x / 160)), s(K::Knirsch, .3f, 1.4f * z);
                break;
            case EA::FrFang:
                s(K::Klangstab, .7f, 1.6f), s(K::Kichern, .4f, .8f);
                break;
            case EA::FrSchmilzt:
                s(K::Brand, .6f, 1.3f * z);
                break;
            case EA::FrWarm:
                s(K::Pfft, .8f, 1.4f);
                break;
            case EA::FrPustet:
                s(K::Puff, .5f, 1.3f * z), s(K::Welle, .4f, .8f * z);
                break;
            case EA::FrStarr:
                s(K::Klangstab, .5f, 2.f * z), s(K::Knirsch, .4f, 1.6f);
                break;
            case EA::FrKnabbert:
                s(K::Knirsch, .3f, .8f * z);
                break;
            // ----- 6-3: Feuerwerk und Alles auf einmal
            case EA::FwNiest:
                s(K::Niesen, .8f, .55f), s(K::Wind, .4f, .8f);
                break;
            case EA::FwRiese:
                ton::spiel(K::Brummen, .8f, 0, .6f), s(K::Niesen, .8f, .45f);
                break;
            case EA::FwSchuss:
                s(K::Puff, .6f, 1.2f * z), s(K::Welle, .5f, 1.7f * z);
                break;
            case EA::FwLeer:
                s(K::Leer, .5f);
                break;
            case EA::FwGoldLos:
                s(K::Puff, .8f, .8f), s(K::Welle, .7f, 1.3f);
                break;
            case EA::FwKnall:  // in der Kette klingt jeder Knall höher
                s(K::Plopp, .7f, (.8f + .1f * std::min(8.f, e.nach.z)) * z), s(K::Klangstab, .5f, .9f + .14f * std::min(8.f, e.nach.z));
                break;
            case EA::FwGold:
                s(K::Explosion, .6f, 1.2f), ton::spiel(K::Kombi, .8f);
                break;
            case EA::FwTeilt:
                s(K::Knirsch, .7f, 1.1f * z), s(K::Plopp, .5f, .7f);
                break;
            case EA::FwTrifft:
                s(K::Wucht, .7f, .8f * z);
                break;
            case EA::FwHaus:
                s(K::Splittern, .5f, .8f), s(K::Kichern, .3f, 1.8f), s(K::Brand, .6f, .8f);
                break;
            case EA::FwDaneben:
                s(K::Pfft, .4f, .9f * z);
                break;
            case EA::FwLicht:
                s(K::Laterne, .8f);
                break;
            case EA::FwTopf:
                ton::spiel(K::Bereit, .9f);
                break;
            case EA::FwDunkel:
                ton::spiel(K::Schwindel, .7f);
                break;
            case EA::FwNochmal:
                ton::spiel(K::Laterne, .9f);
                break;
            case EA::FwRunde:
            case EA::ZgRunde:
                ton::spiel(K::Brummen, .8f, 0, .7f), ton::spiel(K::Wind, .5f, 0, .8f);
                break;
            case EA::FwFreund:
                ton::spiel(K::Troete, .7f, 0, 1.2f);
                break;
            case EA::FwFertig:
            case EA::ZgFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.1f);
                break;
            case EA::ZgNimmt:
                s(K::Klonk, .35f, (e.nach.x > 2.5f ? .9f : 1.5f) * z);
                break;
            case EA::ZgLegt:
            case EA::ZgLandet:
                s(K::Haufen, .4f, 1.3f * z);
                break;
            case EA::ZgWirft:
                s(K::Welle, .5f, 1.2f * z);
                break;
            case EA::ZgFaengt:
                s(K::Block, .4f, 1.3f * z), s(K::Klangstab, .5f, 1.3f);
                break;
            case EA::ZgSpuckt:
                s(K::Blubber, .6f, .8f * z);
                break;
            case EA::ZgSchmilzt:
                s(K::Platsch, .5f, 1.3f * z);
                break;
            case EA::ZgAutsch:
                s(K::Brand, .6f, 1.4f * z);
                break;
            case EA::ZgAuf:
                s(K::Plopp, .5f, 1.2f);
                break;
            case EA::ZgDruckt:
                s(K::Plopp, .35f, e.nach.x > .5f ? 1.7f : 1.3f);
                break;
            case EA::ZgHuepft:  // im Takt klingt es heller
                s(K::Blubber, .6f, .8f * z), s(K::Plopp, .6f, e.nach.x > 1.5f ? 1.5f : 1.f);
                if (e.nach.x > 1.5f) s(K::Klangstab, .4f, 1.1f + .04f * float(w.zg.freund[ZG_SCHLEIM].hat % 16));
                break;
            case EA::ZgGibt:
                if (e.nach.x < .5f) break;
                s(e.nach.x > 2.5f ? K::Klappern : e.nach.x > 1.5f ? K::Mampf : K::Gefroren, .7f, z), s(K::Klangstab, .5f, 1.f + .15f * e.nach.z);
                break;
            case EA::ZgBereit:
                ton::spiel(K::Bereit, .9f), s(K::Klangstab, .6f, 1.6f);
                break;
            case EA::ZgMuede:
                s(K::Schwindel, .6f);
                break;
            case EA::ZgKopfAb:
                s(K::Plopp, .8f, .8f), s(K::Klappern, .6f);
                break;
            case EA::ZgHa:
                ton::spiel(K::Wind, .9f, 0, .6f), ton::spiel(K::Brummen, .5f, 0, .9f);
                break;
            case EA::ZgHatschi:
                ton::spiel(K::Niesen, 1, 0, .45f), ton::spiel(K::Wind, .9f, 0, 1.2f);
                break;
            case EA::ZgPurzelt:
                s(K::Rolle, .7f, z);
                break;
            case EA::ZgTat:
                ton::spiel(K::Troete, .8f, 0, .9f);
                break;
            case EA::ZgKnall:
                ton::spiel(K::Explosion, .8f, 0, .8f), ton::spiel(K::Rums, .9f, 0, .7f), ton::spiel(K::Splittern, .6f, 0, .6f);
                break;
            // ----- Diamanten: je wertvoller, desto tiefer und voller. Viele Blaue hintereinander klettern die Tonleiter hoch
            case EA::DiaDa:
                s(K::Klangstab, .3f, 1.9f - .3f * e.wert);
                break;
            case EA::DiaGeholt: {
                static int reihe = 0, war = 0;
                reihe = w.takt >= war && w.takt - war < 90 ? std::min(reihe + 1, 7) : 0, war = w.takt;
                static const float T[8] = {1, 1.122f, 1.26f, 1.335f, 1.498f, 1.682f, 1.888f, 2};
                s(K::Klangstab, .55f, (e.nach.x > 1.5f ? .75f : 1.2f) * T[reihe]);
                if (e.nach.x > .5f) s(K::Stueck, .7f, e.nach.x > 1.5f ? .9f : 1.1f);
                break;
            }
            // ----- 7-3: schweres Tor, Schnarchwind und Rüdiger. Der Wind klingt nach einem, der schläft
            case EA::ZweiFasst:
                s(e.nach.z > .5f ? K::Platte : K::Knarren, .7f, e.nach.x > 1.5f ? 1.2f : 1);
                break;
            case EA::ZweiWurm:
                s(K::Bimm, .6f, 1.5f), s(K::Kichern, .4f, 1.4f);
                break;
            case EA::ZweiOffen:
                if (e.nach.x > 2.5f && e.nach.x < 3.5f) {  // die Schlange schläft ein, pssst
                    s(K::Pfft, .5f, .7f), s(K::Bimm, .5f, .9f);
                    break;
                }
                if (e.nach.x > 7.5f && e.nach.x < 8.5f) {  // zugedeckt: Er brummt zufrieden
                    ton::spiel(K::Brummen, .6f, 0, .9f), ton::spiel(K::Kombi, .5f);
                    break;
                }
                ton::spiel(K::Tor, .9f, 0, .8f), ton::spiel(K::Rums, .7f, 0, .8f), ton::spiel(K::Kombi, .6f);
                break;
            case EA::SturmZieht:
                ton::spiel(K::Sog, .5f, 0, .55f), ton::spiel(K::Brummen, .5f, 0, .7f);
                break;
            case EA::SturmPustet:
                ton::spiel(K::Sturm, .7f, 0, .8f), ton::spiel(K::Pust, .7f, 0, .6f);
                break;
            case EA::SturmAus:
                break;
            case EA::SturmHaelt:
                s(K::Fest, .6f, 1.1f * z);
                break;
            case EA::SturmWeg:
                s(K::Pust, .6f, 1.2f), s(K::Rolle, .5f, z);
                break;
            case EA::SturmBumm:
                s(K::Klonk, .6f, .9f * z), s(K::Schwindel, .3f, 1.2f);
                break;
            case EA::LaeuferLos:
                s(K::Rascheln, .35f, .8f * z);
                break;
            case EA::LaeuferWeg:
                s(K::Knack, .5f, 1.2f * z), s(K::Rascheln, .6f, 1.1f * z);
                break;
            case EA::RuTapp:
                s(K::Tapp, .8f, .8f + .15f * std::min(e.nach.x, 4.f));
                break;
            case EA::RuGraebt:
                s(K::Rascheln, .8f, .5f * z), s(K::Brummen, .4f, .7f);
                break;
            case EA::RuSpringt:
                s(K::Rums, .9f, .8f), s(K::Plopp, .7f, .5f), s(K::Haufen, .6f, .7f);
                break;
            case EA::RuWelle:
                s(K::Rums, .5f, .9f * z), s(K::Rascheln, .7f, .6f * z);
                break;
            case EA::RuKern:
                s(K::Plopp, .7f, 1.5f * z);
                break;
            case EA::RuSaugt:
                s(K::Sog, .9f, .6f), s(K::Brummen, .6f, .6f);
                break;
            case EA::RuPfui:
                s(K::Quak, .7f, .7f * z), s(K::Platsch, .5f, 1.2f);
                break;
            case EA::RuPustet:
                s(K::Sturm, .8f, .9f), s(K::Pust, .8f, .6f);
                break;
            case EA::RuSchwanz:
                s(K::Rascheln, .8f, .6f * z), s(K::SchwungGross, .5f, .5f);
                break;
            case EA::RuPatsch:
                s(K::Rums, 1, .7f), s(K::Haufen, .7f, .7f);
                break;
            case EA::RuSchaut:
                s(K::Plopp, .8f, .6f), s(K::Frage, .7f, .8f);
                break;
            case EA::RuGelangweilt:
                s(K::Pfft, .6f, .5f), s(K::Brummen, .4f, .9f);
                break;
            case EA::RuHapps:
                s(K::Mampf, 1, .7f), s(K::Platsch, .5f, 1.1f), s(K::Bimm, .6f, 1 + .15f * float(w.ruediger.satt));
                break;
            case EA::RuBaeh:
                s(K::Quak, .7f, .6f);
                break;
            case EA::RuSatt:
                ton::spiel(K::Rums, .8f, 0, .7f), ton::spiel(K::Kombi, .7f), s(K::Schwindel, .7f, .8f);
                break;
            case EA::RuMelone:
                s(K::Bluete, .5f, 1.1f * z);
                break;
            case EA::RuTrudi:
                s(e.wert > .5f ? K::SchwungGross : K::Hopp, .7f, .8f), s(K::Kichern, .5f, .8f);
                break;
            // ----- 7-2: Trugbilder, Ameisenlöwe und Hütchenspiel
            case EA::LuftWeg:
                s(K::Pfft, .8f, 1.1f * z), s(K::Wind, .25f, 1.6f);
                break;
            case EA::OaseLuft:
                s(K::Pfft, .9f, .7f), s(K::Schwindel, .5f, .9f);
                break;
            case EA::OaseEcht:
                ton::spiel(K::Heilung, .8f), ton::spiel(K::Kombi, .6f, 0, 1.1f), s(K::Blubber, .6f, 1.2f);
                break;
            case EA::LoeweGraebt:
                s(K::Rascheln, .7f, .6f * z), s(K::Staub, .5f, .8f);
                break;
            case EA::SogAnsage:
                s(K::Fauchen, .5f, .8f), s(K::Rascheln, .6f, .8f * z);
                break;
            case EA::SogZieht:
                s(K::Sog, .9f, .7f), s(K::Wind, .4f, .7f);
                break;
            case EA::Schnapp:
                s(K::Klappern, .8f, .8f), s(K::Plopp, .8f, .8f * z);
                break;
            case EA::KlumpenWurf:
                s(K::SchwungGross, .5f, .8f * z);
                break;
            case EA::KlumpenDa:
                s(K::Haufen, .7f, .9f * z), s(K::Staub, .4f, .9f);
                break;
            case EA::LoeweKlonk:
                s(K::Klonk, .6f, 1.1f * z);
                break;
            case EA::LoeweRaus:
                s(K::Plopp, .9f, .6f), s(K::Rums, .6f, 1.2f), s(K::Schwindel, .6f, 1.2f);
                break;
            case EA::HuDeckel:
                s(K::Klonk, .6f, .8f), s(K::Bereit, .5f);
                break;
            case EA::HuTausch:
                s(K::Schwung, .55f, 1.2f * z), s(K::Rascheln, .35f, 1.3f * z);
                break;
            case EA::HuWahl:
                ton::spiel(K::Frage, .7f, 0, 1.2f);
                break;
            case EA::HuWaehlt:
                s(K::Klangstab, .6f, 1 + .12f * e.wert);
                break;
            case EA::HuHoch:
                s(K::SchwungGross, .5f, 1.4f);
                break;
            case EA::HuRichtig:
                s(K::Bimm, .8f, 1 + .1f * e.wert), s(K::Klangstab, .5f, 1.4f);
                break;
            case EA::HuFalsch:
                s(K::Quak, .4f, 1.8f * z), s(K::Pfft, .4f, 1.5f);
                break;
            case EA::HuVoll:
                ton::spiel(K::Kombi, .7f);
                break;
            case EA::HuNochmal:
                ton::spiel(K::Frage, .6f);
                break;
            case EA::HuRunde:
                ton::spiel(K::Glocke, .6f, 0, 1.1f);
                break;
            case EA::HuFertig:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Glocke, .7f, 0, 1.2f);
                break;
            // ----- 8-3: Riesenfüße, Knarz und Rappel
            case EA::StapfTritt:
            case EA::KzStampft:
                s(K::Rums, .8f, (e.wert < .5f ? .7f : .8f) * z), s(K::Platsch, .5f, .7f * z);
                break;
            case EA::StapfPlatt:
                s(K::Plopp, .7f, .6f * z), s(K::Stoss, .4f, .8f);
                break;
            case EA::StapfKommt:
            case EA::StapfGaehnt:
                ton::spiel(K::Knarren, .6f, 0, .6f), ton::spiel(K::Brummen, .5f, 0, .8f);
                break;
            case EA::KzHebt:
                s(K::Knarren, .4f, 1.f * z);
                break;
            case EA::KzSteckt:
                s(K::Platsch, .6f, .6f), s(K::Frage, .6f, .9f);
                break;
            case EA::KzMuede:
                s(K::Glocke, .35f, .8f + .5f * e.wert);
                break;
            case EA::KzSchlaeft:
                s(K::Klangstab, .7f, .7f), s(K::Richtig, .7f, .9f);
                break;
            case EA::KzLos:
                s(K::Plopp, .8f, .6f * z);
                break;
            case EA::KzWackelt:
                s(K::Knarren, .9f, .7f), ton::spiel(K::Frage, .6f);
                break;
            case EA::KzFasst:
                s(K::Netz, .5f, 1.1f * z);
                break;
            case EA::KzBeide:
                s(K::Bereit, .7f, 1.1f), s(K::Trommel, .5f);
                break;
            case EA::KzZieht:
                s(K::Knarren, .7f, .7f + .4f * e.wert);
                break;
            case EA::KzHilft:
                s(K::Gerettet, .6f, 1.1f);
                break;
            case EA::KzWach:
                s(K::Hopp, .6f, .7f), s(K::Leer, .5f);
                break;
            case EA::KzSitzt:
                s(K::Rums, 1, .5f), s(K::Pust, .9f, .5f), ton::spiel(K::Kombi, .7f);
                break;
            case EA::KzWecker:
            case EA::KzHoch:
                s(K::Schelle, .9f, 1.7f), s(K::Glocke, .7f, 1.9f);
                break;
            case EA::KzHinein:
                ton::spiel(K::Tor, .7f, 0, 1.2f), ton::spiel(K::Schelle, .7f, 0, 1.6f);
                break;
            case EA::KzSchuettelt:
                s(K::Klappern, .8f, .7f * z), s(K::Knarren, .5f, 1.2f);
                break;
            case EA::KzGeht:
                s(K::Brummen, .6f, .7f);
                break;
            case EA::KzTapp:
                s(K::Rums, .6f, (e.wert < .5f ? .8f : .95f) * z);
                break;
            case EA::KzHuepft:
                s(K::Hopp, .7f, .9f * z), s(K::Schelle, .4f, 1.4f);
                break;
            case EA::KzPlumps:
                s(K::Rums, .7f, 1.2f * z), s(K::Glocke, .5f, 1.4f * z);
                break;
            case EA::KzRuecken:
                s(K::Klappern, .7f, 1.2f), s(K::Schwindel, .6f);
                break;
            case EA::KzZeiger:
                s(K::SchwungGross, .7f, .7f), s(K::Knirsch, .4f, 1.2f);
                break;
            case EA::KzTick:
                s(K::Tick, .8f, e.wert < .5f ? 1.1f : .85f);
                break;
            case EA::KzKippt:
                ton::spiel(K::Knarren, .8f, 0, .55f), ton::spiel(K::Brummen, .5f, 0, .7f);
                break;
            case EA::KzSessel:
                s(K::Rutsch, .8f, .7f * z), s(K::Rolle, .5f, .7f);
                break;
            case EA::KzRuht:
                s(K::Rums, .8f, .5f), ton::spiel(K::Klangstab, .7f, 0, .6f);
                break;
            // ----- 7-5: Schlangenkörbe und Königin Rasselina
            case EA::KorbFloete: {
                static constexpr float LEITER[8] = {1, 1.122f, 1.26f, 1.122f, 1.498f, 1.26f, 1.122f, .944f};
                s(K::Pfeife, .4f, .75f * LEITER[int(e.nach.x) & 7]);
                break;
            }
            case EA::KorbBoing:
                s(K::Hopp, .8f, .7f * z), s(K::Fauchen, .35f, 1.5f), s(K::Plopp, .6f, .7f);
                break;
            case EA::KorbVorbei:
                s(K::Kichern, .5f, 1.1f * z);
                break;
            case EA::RkSticht:
                s(K::SchwungGross, .7f, 1.2f), s(K::Rums, .6f, 1.4f * z), s(K::Schelle, .6f, .8f);
                break;
            case EA::RkSteckt:
                s(K::Knirsch, .6f, .8f), s(K::Frage, .7f, .9f);
                break;
            case EA::RkLos:
                s(K::Plopp, .8f, .8f), s(K::Schelle, .5f, 1.1f);
                break;
            case EA::RkMerkt:
                s(K::Fauchen, .5f, 1.4f);
                break;
            case EA::RkRuettelt:
                s(K::Schelle, .8f, .7f + .4f * e.nach.x), s(K::Rascheln, .5f, 1.3f * z);
                break;
            case EA::RkStaub:
                s(K::Haufen, .9f, .8f), ton::spiel(K::Schelle, .9f, 0, 1.4f), ton::spiel(K::Kombi, .7f);
                break;
            case EA::RkHilft:
                s(K::Gerettet, .6f, 1.1f);
                break;
            case EA::RkRollt:
                s(K::Rolle, .9f, .6f), s(K::Rutsch, .5f, .7f);
                break;
            case EA::RkPrallt:
                if (e.wert > .5f) s(K::Tapp, .3f, 1.5f * z);
                else s(K::Rums, .8f, .9f * z);
                break;
            case EA::RkSchere:
                s(K::Knack, .8f, .8f * z), s(K::Schwung, .6f, .8f);
                break;
            case EA::RkTakt:
                s(K::Schelle, 1, int(e.wert) % 2 ? 1.f : .8f), s(K::Trommel, .6f, .9f);
                break;
            case EA::RkKind:
                s(K::Kichern, .5f, 1.35f * z);
                break;
            case EA::RkKindAutsch:
                s(K::Plopp, .5f, 1.4f * z);
                break;
            case EA::RkKichert:
                s(K::Kichern, .8f, 1.2f * z), s(K::Sternchen, .5f);
                break;
            // ----- 7-4: Wickelmumien, der Freundeswurf, Kegeln und das Gedächtnis der Sphinx
            // ----- 8-2: Irrlichter, Knotenschlange, Laterne
            // ----- 8-5: König Großmaul und das Zähneputzen
            case EA::GmBlubbert:
                s(K::Platsch, .5f, .6f * z), s(K::Brummen, .4f, .7f);
                break;
            case EA::GmTaucht:
                s(K::Platsch, .8f, .6f * z), s(K::Rums, .4f, .7f);
                break;
            case EA::GmNimmt:
                s(K::Klonk, .5f, .9f * z);
                break;
            case EA::GmLegt:
                s(K::Klonk, .4f, .7f * z);
                break;
            case EA::GmBalkenDa:
                s(K::Platsch, .4f, 1.2f), s(K::Klonk, .4f, .8f);
                break;
            case EA::GmAuf:
                s(K::Brummen, .8f, 1.3f * z), s(K::Knarren, .4f, .7f);
                break;
            case EA::GmFrueh:
                s(K::Klonk, .5f, .6f);
                break;
            case EA::GmKlemmt:
                s(K::Klonk, .8f, .7f), s(K::Richtig, .6f), s(K::Brummen, .5f, 1.6f);
                break;
            case EA::GmKnackt:
                s(K::Knarren, .7f, 1.2f);
                break;
            case EA::GmSchnapp:
            case EA::GmHaps:
                s(K::Klonk, .8f, .5f * z), s(K::Rums, .6f, 1.f * z);
                break;
            case EA::GmHilft:
                s(K::Sternchen, .7f, 1.1f);
                break;
            case EA::GmKaut:
                s(K::Mampf, .9f, .7f), s(K::Pfft, .5f, .8f);
                break;
            case EA::GmRollt:
                ton::spiel(K::Rolle, .8f, 0, .7f);
                break;
            case EA::GmRumpelt:
                s(K::Rums, .8f, .7f * z), s(K::Platsch, .7f, .7f);
                break;
            case EA::GmHebt:
                s(K::Schwung, .6f, .5f * z);
                break;
            case EA::GmFegt:
                s(K::Schwung, .9f, .7f * z), s(K::Platsch, .6f, .8f);
                break;
            case EA::GmHicks:
                s(K::Quak, .7f, .7f * z), s(K::Plopp, .6f, .7f * z);
                break;
            case EA::GmGurgelt:
            case EA::ZpSpuelt:
                ton::spiel(K::Brummen, .6f, 0, 1.5f), ton::spiel(K::Platsch, .4f, 0, 1.4f);
                break;
            case EA::GmSpritzt:
                s(K::Pfft, .9f, .7f), s(K::Platsch, .5f, 1.1f);
                break;
            case EA::ZpRunde:
                ton::spiel(K::Glocke, .6f, 0, 1.1f);
                break;
            case EA::ZpPutzt:
                s(K::Pfft, .22f, 1.7f * z);
                break;
            case EA::ZpBlank:
                s(K::Sternchen, .7f, 1.f + .05f * e.nach.x), s(K::Klangstab, .5f, 1.f + .08f * e.nach.x);
                break;
            case EA::ZpKlebt:
                s(K::Plopp, .6f, .6f * z), s(K::Pfft, .4f, .8f);
                break;
            case EA::ZpNass:
                s(K::Platsch, .7f, 1.1f * z);
                break;
            case EA::ZpAaa:
                ton::spiel(K::Brummen, .8f, 0, 1.7f), ton::spiel(K::Bereit, .5f, 0, 1.2f);
                break;
            case EA::ZpMmm:
                ton::spiel(K::Brummen, .6f, 0, .9f);
                break;
            case EA::ZpZieht:
                s(K::Knarren, .5f, 1.4f * z), s(K::Troete, .3f, .5f + .3f * e.wert);
                break;
            case EA::ZpKneift:
                s(K::Klonk, .6f, .6f), s(K::Kichern, .5f, 1.2f);
                break;
            case EA::ZpPlopp:
                ton::spiel(K::Plopp, .9f, 0, .5f), ton::spiel(K::Troete, .9f, 0, .5f), ton::spiel(K::Kombi, .8f);
                break;
            // ----- 9-1: Klingkristalle, Fledermausschwarm, Buddelschacht
            case EA::Klingt: {  // jede Brücke hat ihren eigenen Ton
                static const float TON[5] = {1.f, 1.26f, 1.5f, 1.888f, 1.122f};
                const int b = e.wert >= 0 && size_t(e.wert) < w.plan.klang.size() ? w.plan.klang[size_t(e.wert)].bruecke : -1;
                s(K::Glocke, .6f, 1.5f * TON[b < 0 ? 4 : b % 4]), s(K::Klangstab, .8f, TON[b < 0 ? 4 : b % 4]);
                break;
            }
            case EA::KlangFlackert:
                s(K::Tick, .7f, 1.4f), s(K::Klangstab, .3f, .8f);
                break;
            case EA::KlangAus:
                s(K::Erloest, .3f, .8f);
                break;
            case EA::SchwarmPackt:
                s(K::Rascheln, .7f, 1.5f * z), s(K::Kichern, .3f, 1.8f);
                break;
            case EA::SchwarmZaust:
                s(K::Rascheln, .6f, 1.3f * z);
                break;
            case EA::SchwarmLos:
                s(K::Schwung, .4f, 1.4f * z);
                break;
            case EA::SchwarmFaellt:
                s(K::Schwindel, .6f, 1.4f), s(K::Tapp, .7f, .9f * z), s(K::Plopp, .5f, .8f);
                break;
            case EA::SchwarmHoch:
                s(K::Rascheln, .6f, 1.7f * z), s(K::Bereit, .3f, 1.5f);
                break;
            // ----- 9-4: Schäfchen, Kristalligel, Decke, Opa Granit
            case EA::SchafLos:
                s(K::Maeh, .3f, 1.1f + .1f * float(int(e.wert) % 3)), s(K::Platsch, .2f, 1.4f);
                break;
            case EA::HerdeKlingelt:
                s(K::Schelle, .6f, 1.f), s(K::Bimm, .4f, 1.5f);
                break;
            case EA::HerdeLos:
                s(K::Maeh, .6f, 1.2f), s(K::Hopp, .5f, 1.2f);
                break;
            case EA::TraumSchlaeft:
                s(K::Bimm, .4f, 1.2f * z), s(K::Pfft, .4f, .6f);
                break;
            case EA::TraumWach:
                s(K::Frage, .35f, 1.5f);
                break;
            case EA::IgelRollt:
                s(K::Rolle, .5f, 1.4f), s(K::Klappern, .5f, 1.5f);
                break;
            case EA::IgelSchiesst:
                s(K::Splittern, .7f, 1.3f * z), s(K::Schwung, .6f, 1.4f);
                break;
            case EA::IgelKahl:
                s(K::Splittern, .7f, 1.1f), s(K::Kichern, .4f, 1.3f);
                break;
            case EA::IgelPieks:
                s(K::Klonk, .5f, 1.8f * z), s(K::Tick, .5f, 1.4f);
                break;
            case EA::WaageLos:
                s(K::Klangstab, .5f, .9f), s(K::Schwung, .4f, .8f);
                break;
            case EA::WaageHopp:
                s(K::Klangstab, .5f, 1.4f * z);
                break;
            case EA::WaageSchwung:
                s(K::Klangstab, .7f, 1.f + .25f * e.nach.x), s(K::Schwung, .6f, 1.1f);
                break;
            case EA::WaageFalsch:
                s(K::Frage, .4f, .6f);
                break;
            case EA::WaageKippt:
                s(K::Pfft, .7f, .7f), s(K::Kichern, .3f, 1.f);
                break;
            case EA::SpinneSinkt:
                s(K::Frage, .3f, .8f), s(K::Rascheln, .35f, 1.5f);
                break;
            case EA::SpinnePlumpst:
                s(K::Pfft, .6f, 1.2f), s(K::Kichern, .4f, 1.5f * z);
                break;
            case EA::SpinneSteigt:
                s(K::Schwung, .35f, 1.5f);
                break;
            case EA::SpinneZuHoch:
                s(K::Schwung, .3f, 1.8f);
                break;
            case EA::WindTraegt:
                s(K::Schwung, .4f, .7f), s(K::Klangstab, .25f, 1.2f * z);
                break;
            case EA::FederWeg:
                s(K::Frage, .5f, .7f), s(K::Rascheln, .5f, 1.1f);
                break;
            case EA::FederDa:
                s(K::Klangstab, .6f, 1.5f), s(K::Kichern, .3f, 1.4f);
                break;
            case EA::DonnerTick:  // eins, zwei, drei, und die Vier kommt vom Blitz selbst
                if (e.wert < 3.5f) s(K::Klangstab, .34f + .06f * e.wert, .5f + .125f * e.wert), s(K::Tick, .4f, .8f + .1f * e.wert);
                break;
            case EA::BlitzSchlag:
                s(K::Donner, .75f, 1.f * z), s(K::Splittern, .25f, 1.6f);
                break;
            case EA::KbKnistert:
                s(K::Splittern, .35f, 2.f * z), s(K::Frage, .3f, 1.4f + .15f * e.nach.z);
                break;
            case EA::KbFliegt:
                s(K::Plopp, .5f, 1.2f * z), s(K::Schwung, .4f, 1.5f);
                break;
            case EA::KbEntlaedt:
                s(K::Klangstab, .9f, 1.f), s(K::Klangstab, .5f, 2.f), s(K::Donner, .4f, 1.6f);
                break;
            case EA::KbLaedt:
                s(K::Frage, .35f, 1.2f), s(K::Splittern, .3f, 1.5f);
                break;
            case EA::KetteGut:
                s(K::Donner, .5f, 1.4f), s(K::Klangstab, .8f, .75f + .25f * e.wert), s(K::Klangstab, .5f, 1.5f + .5f * e.wert);
                break;
            case EA::KetteReisst:
                s(K::Donner, .45f, 1.2f);
                if (e.wert > 0) s(K::Frage, .5f, .6f);
                break;
            case EA::VzAlleDa: s(K::Troete, .4f, 1.3f), s(K::Los, .4f, 1.2f); break;
            case EA::VzAb: s(K::Troete, .6f, .9f), s(K::Sturm, .4f, 1.3f), s(K::Schwung, .6f, .7f); break;
            case EA::VzDa: s(K::Troete, .6f, 1.f), s(K::Gerettet, .6f), s(K::Puff, .6f, .8f); break;
            case EA::VzVorn:
                if (e.nach.x > .5f) s(K::Richtig, .7f, 1.1f), s(K::Troete, .3f, 1.5f * z);
                else s(K::Schwung, .3f, 1.3f * z);
                break;
            case EA::VzMatt: s(K::Puuuh, .7f, 1.f * z), s(K::Troete, .4f, .6f); break;
            case EA::VzRolle: s(K::Schwung, .5f, 1.5f * z); break;
            case EA::VzNein: s(K::Klonk, .35f, .7f); break;
            case EA::VzBums: s(K::Puff, .7f, .8f * z), s(K::Troete, .35f, .8f * z); break;
            case EA::VzSchuss: s(K::Schwung, .3f, 1.8f * z); break;
            case EA::VzTrifft: s(K::Puff, .5f, 1.3f * z), s(K::Klangstab, .3f, 1.5f * z); break;
            case EA::VzStern: s(K::Sternchen, .5f, 1.f * z); break;
            case EA::VzBoeSagt: s(K::Pfeife, .4f, .7f), s(K::Wind, .5f, 1.4f); break;
            case EA::VzBoe: s(K::Sturm, .8f, 1.1f), s(K::Wind, .7f, .8f); break;
            case EA::VzNah: s(K::Donner, .5f, .8f), s(K::Frage, .5f, .6f); break;
            case EA::VzBlitz: s(K::Donner, .8f, 1.2f * z), s(K::Splittern, .3f, 1.5f); break;
            case EA::VzBefreit: s(K::Plopp, .7f, 1.1f), s(K::Gerettet, .5f); break;
            case EA::VzDraKommt: s(K::Rascheln, .7f, .7f), s(K::Frage, .6f, .7f), s(K::Schwung, .5f, .6f); break;
            case EA::PdFasst:
            case EA::VzDraFasst: s(K::Knarren, .4f, 1.5f), s(e.nach.x > .5f ? K::Richtig : K::Klangstab, .6f, 1.2f); break;
            case EA::PdLos:
            case EA::VzDraLos: s(K::Pfft, .5f, 1.2f), s(K::Schwung, .3f, .8f); break;
            case EA::PdTraf:
            case EA::VzDraTrifft: s(K::Rascheln, .6f, 1.4f * z), s(K::Kick, .4f, 1.3f * z); break;
            case EA::VzSchleife: s(K::Plopp, .9f, .8f), s(K::Klangstab, .7f, 2.f - .25f * e.wert), s(K::Rascheln, .6f, .8f); break;
            case EA::WalKommt: ton::spiel(K::Pfeife, .9f, 0, .75f), ton::spiel(K::Pfeife, .6f, 0, 1.12f), ton::spiel(K::Wind, .7f, 0, .5f); break;
            case EA::WalWirkt: ton::spiel(K::Voll, 1.f, 0, .8f), ton::spiel(K::Sturm, .6f, 0, .7f), ton::spiel(K::Bluete, .8f); break;
            case EA::GoldPrallt: s(K::Klangstab, .5f, 1.7f * z), s(K::Block, .5f, 1.4f); break;
            case EA::GoldFunke: s(K::Voll, 1.f, .7f), s(K::Aufstieg, .7f, 1.2f); break;
            // Die Zugabe: Jeder Platz hat seinen eigenen Klang, dazu spielt die Band, in jedem Teil etwas mehr
            case EA::ChTakt: {
                const int k = int(e.wert), teil = int(e.nach.x), grund = k / 4 % 4 == 2 ? 5 : 0;
                if (k < 0) {
                    ton::spiel(K::Fell, .7f, 0, k == -4 ? 1.3f : 1.05f);
                    break;
                }
                if (k % 2 == 0) ton::spiel(K::Klangstab, .5f, 0, std::pow(2.f, float(grund - (k % 4 ? 17 : 24)) / 12));
                if (teil > 1) ton::spiel(k % 2 ? K::Fell : K::FellGross, k % 2 ? .4f : .6f, 0, k % 2 ? 1.f : .9f);
                if (teil > 2) {
                    ton::spiel(K::Schelle, .2f, .3f, 1.1f);
                    if (k % 4 == 0) ton::spiel(K::Pfeife, .3f, 0, std::pow(2.f, float(grund - 12) / 12)), ton::spiel(K::Pfeife, .22f, 0, std::pow(2.f, float(grund - 5) / 12));  // Nimbus singt mit
                }
                break;
            }
            case EA::ChTon: {
                const float h = std::pow(2.f, e.wert / 12);
                const int n = int(e.nach.x);
                if (n == 0) s(K::Klangstab, 1.f, h);
                if (n == 1) s(K::Pfeife, .8f, h);
                if (n == 2) s(K::Klangstab, .6f, h), s(K::Bimm, .3f, 2 * h);
                if (n == 3) s(K::Klangstab, .9f, h * .5f), s(K::Pfeife, .4f, h * .5f), s(K::Trommel, .4f);
                if (e.nach.z > 0) s(K::Klangstab, .25f, h * 2);
                break;
            }
            case EA::ChKlonk: s(K::Klonk, .3f, .8f); break;
            case EA::ChStill: break;
            case EA::ChTeil: ton::spiel(K::Kombi, .7f); break;
            case EA::ChFertig: ton::spiel(K::Bimm, 1.f), ton::spiel(K::Bluete, .8f), ton::spiel(K::Daheim, .9f); break;
            case EA::NiHolt: s(K::Wind, .6f, .5f), s(K::Frage, .6f, .55f); break;
            case EA::NiFest: s(K::Knarren, .4f, 1.4f), s(K::Klangstab, .6f, 1.f + .2f * e.wert); break;
            case EA::NiHicks: s(K::Sturm, 1.f, .6f), s(K::Kick, 1.f, .6f), s(K::Plopp, 1.f, .5f); break;
            case EA::NiSteckt: s(K::Plopp, .9f, .6f), s(K::Richtig, .8f), s(K::Puuuh, .6f, .7f); break;
            case EA::NiFliegt: s(K::Schwung, .7f, .8f * z); break;
            case EA::NiKlein: s(K::Plopp, .6f, .7f * z), s(K::Frage, .3f, .8f); break;
            case EA::NiRegen: s(K::Pfft, .6f, .7f), s(K::Schwung, .4f, .7f); break;
            case EA::NiReihen: s(K::Wind, .6f, .8f), s(K::Frage, .4f, .7f); break;
            case EA::NiSaugt: s(K::Wind, .8f, .5f), s(K::Frage, .5f, .6f); break;
            case EA::NiPrustet: s(K::Sturm, 1.f, .7f), s(K::Pfft, .8f, .5f); break;
            case EA::NiSchluck: s(K::Plopp, .9f, .55f), s(K::Richtig, .6f), s(K::Plopp, .6f, .8f); break;
            case EA::NiSchatten: s(K::Puff, .8f, .7f), s(K::Frage, .5f, .6f); break;
            case EA::NiHoltAus: s(K::Schwung, .35f, .7f * z); break;
            case EA::NiTrifft: s(K::Kick, .5f, 1.2f * z), s(K::Puff, .35f, 1.3f * z); break;
            case EA::NiZerplatzt: s(K::Puff, .9f, 1.1f), s(K::Klangstab, .7f, 1.3f), s(K::Plopp, .5f); break;
            case EA::NiFlackert: s(K::Frage, .6f, 1.3f), s(K::Rascheln, .5f, 1.3f); break;
            case EA::NiTausch: s(K::Puff, .5f, 1.4f * z); break;
            case EA::VzDraZielt:
            case EA::PdZielt: s(K::Rascheln, .5f, .6f), s(K::Frage, .4f, .8f); break;
            case EA::VzDraFegt: s(K::Sturm, .7f, 1.4f), s(K::Schwung, .7f, .6f); break;
            case EA::PdSaust: s(K::Schwung, .6f, .7f * z), s(K::Rascheln, .4f, 1.2f); break;
            case EA::VzDraWirft: s(K::Rascheln, .4f, 1.7f), s(K::Schwung, .3f, 1.6f); break;
            case EA::WiMuede: s(K::Puuuh, .8f, 1.3f - .25f * e.wert), s(K::Richtig, .6f), s(K::Klangstab, .5f, 1.f); break;
            case EA::WiWach: s(K::Schwung, .6f, 1.3f), s(K::Frage, .5f, .8f); break;
            case EA::WiGleich: s(K::Frage, .35f, 1.2f); break;
            case EA::WiKnufft: s(K::Plopp, .4f, 1.2f * z), s(K::Puuuh, .2f, 1.5f * z); break;
            case EA::WiSack: s(K::Rascheln, .5f, 1.1f), s(K::Knarren, .3f, 1.6f); break;
            case EA::WiAnlauf: s(K::Wind, .5f, 1.5f), s(K::Frage, .4f, 1.1f); break;
            case EA::WiSaust: s(K::Sturm, .6f, 1.6f), s(K::Schwung, .8f, .9f * z); break;
            case EA::WiFaengt: s(K::Plopp, .9f, .7f), s(K::Rascheln, .7f, .8f), s(K::Fest, .5f, 1.2f); break;
            case EA::WiSaugt: s(K::Wind, .7f, .6f), s(K::Frage, .4f, .7f); break;
            case EA::WiPustet: s(K::Sturm, .9f, .8f), s(K::Pfft, .6f, .6f); break;
            case EA::WiKissen: s(K::Plopp, .25f, 1.4f); break;
            case EA::WiNimmt: s(K::Plopp, .5f, 1.1f * z), s(K::Rascheln, .3f, 1.4f); break;
            case EA::WiWirft: s(K::Schwung, .5f, 1.1f * z); break;
            case EA::WiPuff: s(K::Puff, .4f, 1.3f * z); break;
            case EA::WiHatschi: s(K::Pfft, .9f, .8f), s(K::Puff, .8f, 1.2f), s(K::Plopp, .7f, .8f); break;
            case EA::WiDreht: s(K::Wind, .6f, 1.2f), s(K::Frage, .4f, .9f); break;
            case EA::WiPrallt: s(K::Kick, .5f, 1.1f * z), s(K::Schwung, .4f, 1.2f * z); break;
            case EA::WiBand: s(K::Knarren, .5f, 1.3f), s(K::Klangstab, .5f, 1.2f); break;
            case EA::WiRutscht: s(K::Pfft, .5f, 1.2f), s(K::Schwung, .3f, .8f); break;
            case EA::WiAuf: s(K::Schwung, .8f, .6f), s(K::Richtig, .7f), s(K::Plopp, .6f, .8f); break;
            case EA::WiHose: s(K::Sturm, .5f, 1.4f), s(K::Frage, .5f, .6f); break;
            case EA::VzDraMeint: s(K::Frage, .3f, 1.3f); break;
            case EA::VzDraWeg: s(K::Fest, .6f), s(K::Rascheln, .5f, .7f); break;
            case EA::PdZuHoch: s(K::Schwung, .35f, 1.7f * z); break;
            case EA::HagelSagt:
                s(K::Knarren, .4f, 1.3f), s(K::Frage, .3f, .9f);
                break;
            case EA::HagelWirft:
                s(K::Puff, .6f, .8f * z), s(K::Schwung, .4f, .7f);
                break;
            case EA::HagelZurueck:
                s(K::Klangstab, .6f, 1.25f), s(K::Kick, .6f, 1.2f * z), s(K::Schwung, .4f, 1.5f);
                break;
            case EA::HagelPlatzt:
                s(K::Splittern, .4f, 1.3f * z);
                break;
            case EA::TurmRiss:
                s(K::Knack, .8f, .8f), s(K::Klonk, .5f, .7f), s(K::Klangstab, .4f, 1.f);
                break;
            case EA::TurmFaellt:
                s(K::Rums, .7f, .9f), s(K::Splittern, .5f, .7f), s(K::Klangstab, .6f, 1.5f);
                break;
            case EA::RitterHebt:
                s(K::Brummen, .4f, 1.4f * z), s(K::Knarren, .3f, 1.5f);
                break;
            case EA::RitterKlonk:
                s(K::Klonk, .55f, 1.3f * z);
                break;
            case EA::RitterKnackt:
                s(K::Splittern, .8f, .9f), s(K::Knack, .7f, 1.1f), s(K::Kichern, .4f, 1.5f), s(K::Klangstab, .5f, 1.25f);
                break;
            case EA::RitterZu:
                s(K::Gefroren, .5f, 1.2f);
                break;
            case EA::KornLiegt:
                s(K::Knirsch, .35f, 1.2f * z);
                break;
            case EA::KornNimmt:
                s(K::Plopp, .4f, 1.4f);
                break;
            case EA::KornLaedt:
                s(K::Plopp, .7f, .7f), s(K::Klangstab, .4f, 1.f);
                break;
            case EA::KanoneKlack:
                s(K::Klonk, .4f, .6f), s(K::Frage, .35f, .6f);
                break;
            case EA::KanoneBumm:
                s(K::Explosion, .6f, 1.2f), s(K::Rums, .5f, 1.2f);
                break;
            case EA::KanoneTrifft:
                s(K::Rums, .7f, 1.f), s(K::Klangstab, .8f, .75f + .25f * e.wert), s(K::Klangstab, .5f, 1.5f + .5f * e.wert);
                break;
            case EA::KanoneDaneben:
                s(K::Pfft, .5f, .8f);
                break;
            case EA::LukeAuf:
                s(K::Knarren, .5f, 1.f), s(K::Glocke, .35f, 1.5f);
                break;
            case EA::LukeZu:
                s(K::Klonk, .5f, .8f), s(K::Frage, .5f, .7f);
                break;
            case EA::IgelWieder:
                s(K::Klangstab, .35f, 1.6f);
                break;
            case EA::DeckeFasst:
                s(K::Rascheln, .6f, .8f), s(K::Knopf, .4f, 1.1f);
                break;
            case EA::DeckeLos:
                s(K::Rascheln, .4f, .6f);
                break;
            case EA::DeckeSpannt:
                s(K::Knarren, .6f, 1.2f);
                break;
            case EA::PsRunde:
                ton::spiel(K::Bimm, .5f, 0, 1.1f);
                break;
            case EA::PsGleich:
                ton::spiel(K::Bereit, .5f, 0, .8f), ton::spiel(K::Tick, .5f, 0, .9f);
                break;
            case EA::PsStill:
                ton::spiel(K::Anvisiert, .8f, 0, .7f), ton::spiel(K::Tick, .7f, 0, .6f);
                break;
            case EA::PsSchnarcht:
                ton::spiel(K::Tapp, .4f, 0, 1.4f);
                break;
            case EA::PsErwischt:
                s(K::Pust, .9f, .7f), s(K::Hopp, .5f, .7f);
                break;
            case EA::PsBringt:
                s(K::Plopp, .6f, .8f), s(K::Gefunden, .5f, 1.1f);
                break;
            case EA::PsTeddy:
                ton::spiel(K::Kombi, .6f), ton::spiel(K::Brummen, .4f, 0, 1.6f);
                break;
            case EA::PsFertig:
                ton::spiel(K::Sieg, .7f), ton::spiel(K::Mampf, .7f, 0, .7f);
                break;
            // ----- 9-5: Opa Granit und das Dorf in Not
            case EA::GrDroht:
                s(K::Schelle, .7f, .9f * z), s(K::Brummen, .6f, .8f);
                break;
            case EA::GrSperrt:
                s(K::Anvisiert, .6f, .8f);
                break;
            case EA::GrSaust:
                s(K::Rums, e.wert >= 0 ? .5f : 1.f, .6f * z), s(e.wert >= 0 ? K::Pluff : K::Knirsch, .8f, .6f);
                break;
            case EA::GrDaneben:
                s(K::Splittern, .4f, .6f);
                break;
            case EA::GrSteckt:
                s(K::Richtig, .7f), s(K::Brummen, .6f, 1.5f);
                break;
            case EA::GrKichert:
                s(K::Kichern, .9f, .55f * z);
                break;
            case EA::GrHoch:
                s(K::Hopp, .6f, .9f * z);
                break;
            case EA::GrOben:
                s(K::Gefunden, .6f, 1.1f);
                break;
            case EA::GrHaut:
                s(K::Pluff, .8f, .9f * z), s(K::Schelle, .6f, 1.3f * z);
                break;
            case EA::GrKiesel:
                s(K::Rolle, .4f, 1.2f * z);
                break;
            case EA::GrDrueber:
                s(K::Sternchen, .5f, 1.2f);
                break;
            case EA::GrStolpert:
                s(K::Klonk, .6f, .8f * z), s(K::Rutsch, .5f, 1.2f);
                break;
            case EA::GrLocker:
                s(K::Bereit, .6f, .7f);
                break;
            case EA::GrHebt:
                s(K::Plopp, .9f, .5f), s(K::Brummen, .5f, 1.2f);
                break;
            case EA::GrRutscht:
                s(K::Rutsch, .7f, 1.1f * z);
                break;
            case EA::GrMoos:
                s(K::Bluete, .4f);
                break;
            case EA::GrHilft:
                s(K::Sternchen, .7f, 1.1f);
                break;
            case EA::GrWischt:
                s(K::Knirsch, .6f, .6f);
                break;
            case EA::GrWischtLos:
                s(K::Schwung, .9f, .5f * z), s(K::Knirsch, .5f, .8f);
                break;
            case EA::GrHolt:
                s(K::Schwung, .5f, .6f * z);
                break;
            case EA::GrKlatscht:
                s(K::Donner, .6f, 1.4f), s(K::Rums, .8f, .9f);
                break;
            case EA::GrHaa:
                ton::spiel(K::Pust, .8f, 0, .5f), ton::spiel(K::Brummen, .5f, 0, 1.8f);
                break;
            case EA::GrTschi:
                ton::spiel(K::Niesen, 1.f, 0, .5f), ton::spiel(K::Rums, .7f, 0, .7f);
                break;
            case EA::DnRunde:
                ton::spiel(K::Glocke, .6f, 0, 1.1f);
                break;
            case EA::DnSagt:
                ton::spiel(K::Knarren, .7f, 0, .7f), ton::spiel(K::Bereit, .5f, 0, .9f);
                break;
            case EA::DnKippt:
                ton::spiel(e.wert > 0 ? K::Niesen : K::Brummen, .9f, 0, e.wert > 0 ? .5f : .9f);
                break;
            case EA::DnHaelt:
                ton::spiel(K::Richtig, .8f);
                break;
            case EA::DnWeiter:
                ton::spiel(K::Klonk, .5f, 0, .7f);
                break;
            case EA::DnFaellt:
                s(K::Rutsch, .8f, .8f), s(K::Hopp, .5f, .7f);
                break;
            case EA::DnStellt:
                s(K::Klonk, .7f, 1.1f * z), s(K::Pluff, .4f);
                break;
            case EA::DnSchiebt:
                s(K::Knirsch, .3f, 1.3f * z);
                break;
            case EA::DnFertig:
                ton::spiel(K::Sieg, .7f), ton::spiel(K::Glocke, .6f, 0, .9f);
                break;
            // ----- 9-3: Loren, Fracht, Karrenmaulwürfe, Berta
            case EA::LoreKlingelt:
                s(K::Bimm, .7f, 1.3f), s(K::Schelle, .5f, 1.1f);
                break;
            case EA::LoreRollt:
                s(K::Rutsch, .7f, .6f * z), s(K::Knarren, .5f, .7f);
                break;
            case EA::LorePlatt:
                s(K::Rums, .6f, 1.2f * z), s(K::Schwindel, .5f);
                break;
            case EA::WeicheKlackt:
                s(K::Klonk, .7f, e.nach.x > .5f ? 1.3f : 1.f), s(K::Tick, .5f);
                break;
            case EA::FrachtRein:
                s(K::Tapp, .7f, .8f), s(K::Knarren, .4f, 1.3f);
                break;
            case EA::FrachtRaus:
                s(K::Hopp, .6f);
                break;
            case EA::FrachtFasst:
                s(K::Klonk, .5f, 1.4f), s(K::Knarren, .3f, 1.5f);
                break;
            case EA::FrachtLos:
                s(K::Pfeife, .7f, 1.1f), s(K::Rutsch, .5f, .7f);
                break;
            case EA::FrachtRichtig:
                s(K::Richtig, .8f, 1.f + .12f * e.nach.x);
                break;
            case EA::FrachtFalsch:
                s(K::Daneben, .7f), s(K::Knarren, .5f, .8f);
                break;
            case EA::FrachtHeu:
                s(K::Pluff, .9f, .7f), s(K::Rascheln, .7f), s(K::Kichern, .4f, 1.2f);
                break;
            case EA::FrachtRums:
                s(K::Explosion, .7f, .8f), s(K::Rums, 1, .7f), s(K::Kombi, .7f);
                break;
            case EA::KarreScharrt:
                s(K::Knarren, .5f, 1.6f * z), s(K::Rascheln, .4f, .8f);
                break;
            case EA::KarreLos:
                s(K::Rutsch, .6f, 1.2f * z);
                break;
            case EA::KarreKippt:
                s(K::Haufen, .6f, .9f * z), s(K::Klonk, .5f, .7f), s(K::Schwindel, .4f, 1.3f);
                break;
            case EA::KarreHoch:
                s(K::Bereit, .3f, .9f * z);
                break;
            case EA::KarreKlonk:
                s(K::Klonk, .6f, 1.1f * z);
                break;
            case EA::BtKlingt:
                s(K::Glocke, 1, .8f + .12f * e.nach.x), s(K::Bimm, .5f, .7f + .1f * e.nach.x);
                break;
            case EA::BtDumpf:
                s(K::Klonk, .7f, .5f);
                break;
            case EA::BtGanz:
                s(K::Bimm, .5f, 1.2f);
                break;
            case EA::BtHilft:
                s(K::Sternchen, .7f, 1.1f);
                break;
            case EA::BtHorcht:
                s(K::Frage, .4f, .7f);
                break;
            case EA::BtHoert:
                s(K::Brummen, .6f, 1.2f);
                break;
            case EA::BtZielt:
                s(K::Brummen, .7f, .8f), s(K::Knarren, .4f, .8f);
                break;
            case EA::BtLos:
                s(K::Pfeife, .9f, .7f), s(K::Donner, .5f, 1.2f);
                break;
            case EA::BtTrifft:
                s(K::Wucht, .7f, .8f);
                break;
            case EA::BtRums:
                s(K::Rums, 1, .7f * z), s(K::Schwindel, .5f, .7f);
                break;
            case EA::BtSteckt:
                s(K::Rums, 1, .6f), s(K::Knirsch, .8f, .7f), s(K::Glocke, .5f, .5f);
                break;
            case EA::BtRuckelt:
                s(K::Knirsch, .6f, 1.1f), s(K::Brummen, .5f, 1.4f);
                break;
            case EA::BtFrei:
                s(K::Plopp, .9f, .5f), s(K::Pfeife, .5f, 1.2f);
                break;
            case EA::BtRattert:
                s(K::Trommeln, .6f, 1.4f), s(K::Knirsch, .6f, 1.2f * z);
                break;
            case EA::BtDreht:
                if (e.wert > .5f) s(K::SchwungGross, .9f, .6f), s(K::Rutsch, .5f, .7f);
                else s(K::Brummen, .6f, 1.1f);
                break;
            case EA::BtSchicht:
                s(K::Pfeife, .8f, .9f), s(K::Glocke, .6f, 1.2f);
                break;
            case EA::BtTaucht:
                s(K::Knirsch, .8f, .6f), s(K::Rascheln, .6f, .6f);
                break;
            case EA::BtBebt:
                s(K::Donner, .5f, .9f);
                break;
            case EA::BtHoch:
                s(K::Rums, .9f, .8f), s(K::Haufen, .6f, .7f), s(K::Pfeife, .5f);
                break;
            // ----- 9-2: Leuchtpilze, Riesenpilz, Tropfsteinschnecke, Glühkinder
            case EA::PilzHuepf:
                s(K::Hopp, e.nach.x > .5f ? .8f : .5f, (e.nach.x > .5f ? .72f : .95f) * z), s(K::Pluff, .4f, e.nach.x > .5f ? 1.5f : 1.2f);
                if (e.nach.x > .5f) s(K::Sternchen, .4f, 1.4f);
                break;
            case EA::RiesenDruck:
                s(K::Tick, .6f, e.nach.x > .5f ? 1.5f : .7f);
                break;
            case EA::RiesenLandet:  // der Takt zum Mitzählen
                s(K::Trommel, .7f, .8f), s(K::Hopp, .5f, .6f);
                break;
            case EA::RiesenAllein:
                s(K::Pfft, .5f, .9f);
                break;
            case EA::RiesenFliegt:
                s(K::Hopp, 1, .5f), s(K::Pfiff, .7f, .8f), s(K::Kombi, .7f);
                break;
            case EA::SchneckeLos:
                s(K::Knarren, .6f, 1.5f * z), s(K::Platsch, .2f, 1.8f);
                break;
            case EA::SchneckeFaellt:
                s(K::Rums, .7f, 1.1f * z), s(K::Knirsch, .5f), s(K::Schwindel, .5f, 1.2f);
                break;
            case EA::SchneckePlatt:
                s(K::Klonk, .7f, .8f), s(K::Schwindel, .5f);
                break;
            case EA::SchneckeHoch:
                s(K::Plopp, .7f, .7f * z);
                break;
            case EA::GkRunde:
                ton::spiel(K::Glocke, .5f, 0, 1.2f);
                break;
            case EA::GkRaus:
                s(K::Kichern, .4f, 1.7f * z);
                break;
            case EA::GkHops:
                s(K::Hopp, .6f, 1.1f * z), s(K::Klangstab, .4f, e.wert < .5f ? 1.f : e.wert < 1.5f ? 1.26f : e.wert < 2.5f ? 1.5f : 2.f);
                break;
            case EA::GkMoos:
                s(K::Pluff, .8f, .9f * z), s(K::Rascheln, .4f, 1.2f);
                break;
            case EA::GkBett:
                s(K::Sternchen, .6f, 1.f), s(K::Bimm, .5f, 1.2f);
                break;
            case EA::GkZuDick:
                s(K::Pfft, .7f, .7f), s(K::Klonk, .5f, .7f);
                break;
            case EA::GkHilft:
                s(K::Bereit, .7f, 1.4f);
                break;
            case EA::GkFertig:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Klangstab, .8f, 0, 2.f);
                break;
            case EA::BuRunde:
                ton::spiel(K::Glocke, .5f, 0, 1.1f);
                break;
            case EA::BuGraebt:
                s(K::Knirsch, .3f, 1.3f * z);
                break;
            case EA::BuLuft:
                s(K::Schwung, .45f, 1.2f * z);
                break;
            case EA::BuWeg:  // eine ganze Gruppe: der Ton gehört zur Farbe, und er klingt nur einmal
                if (e.nach.z < 1.5f || w.takt != buTakt) s(K::Splittern, e.nach.z > 4 ? .55f : .3f, 1.2f * z), s(K::Klangstab, .3f + .03f * std::min(10.f, e.nach.z), e.wert < 1.5f ? 1.f : e.wert < 2.5f ? 1.26f : e.wert < 3.5f ? 1.5f : 2.f);
                buTakt = w.takt;
                break;
            case EA::BuFund:
                s(K::Sternchen, .7f, 1.1f * z);
                break;
            case EA::BuKlonk:
                s(K::Klonk, .5f, .9f * z);
                break;
            case EA::BuWackelt:
                s(K::Knirsch, .2f, .7f * z);
                break;
            case EA::BuRums:
                s(K::Rums, e.wert > 3 ? .45f : .25f, 1.3f * z);
                break;
            case EA::BuPlatt:
                s(K::Klonk, .7f, .7f), s(K::Schwindel, .6f, 1.2f);
                break;
            case EA::BuStampft:
                s(K::TorSchlag, .5f, e.nach.z < .5f ? 1.5f : 1.1f);
                break;
            case EA::BuBricht:
                ton::spiel(K::HolzBricht, .8f), ton::spiel(K::Rums, .6f), ton::spiel(K::Kombi, .7f);
                break;
            case EA::BuHopp:
                s(K::Hopp, .35f, 1.1f * z);
                break;
            case EA::BuLandet:
                s(K::Tapp, .3f, z);
                break;
            case EA::BuHolt:
                s(K::Teleport, .5f, 1.2f);
                break;
            case EA::BuFertig:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Klangstab, .8f, 0, 2.f);
                break;
            // ----- 8-4: Quak-Echo, Zungenkröte, Blattsumo
            case EA::EchoBeginnt:
                s(K::Klonk, .4f, 1.6f), ton::spiel(K::Klonk, .4f, 0, 1.6f);
                break;
            case EA::EchoVor:
                s(K::Quak, .95f, e.wert < .5f ? 1.5f : .78f), s(K::Klangstab, .55f, e.wert < .5f ? 1.5f : .75f);
                break;
            case EA::EchoIhr:
                s(K::Glocke, .35f, 1.3f);
                break;
            case EA::EchoJa:
                s(K::Quak, .8f, e.nach.x < .5f ? 1.5f : .78f), s(K::Klangstab, .7f, e.nach.x < .5f ? 1.5f : .75f);
                break;
            case EA::EchoNein:
                s(K::Troete, .5f, .7f), s(K::Kichern, .6f, 1.4f);
                break;
            case EA::EchoHoer:
                s(K::Pfft, .5f, 1.4f);
                break;
            case EA::EchoRunde:
                s(K::Richtig, .7f), s(K::Kichern, .3f, 1.2f);
                break;
            case EA::EchoHilft:
                s(K::Quak, .7f, 1.1f), s(K::Platsch, .4f, 1.3f);
                break;
            case EA::KroeteBlaeht:
                s(K::Quak, .45f, .6f * z), s(K::Bereit, .35f, .7f);
                break;
            case EA::KroeteZunge:
                s(K::Schwung, .6f, 1.5f * z), s(K::Plopp, .5f, 1.4f * z);
                break;
            case EA::KroeteSchluckt:
                s(K::Mampf, .8f, .8f), s(K::Richtig, .5f);
                break;
            case EA::KroeteZieht:
                s(K::Netz, .6f, .9f * z);
                break;
            case EA::KroeteKegelt:
                s(K::Stoss, .8f, .9f), s(K::Rolle, .7f, 1.1f * z);
                break;
            case EA::KroeteRuelpst:
                s(K::Brummen, .8f, 1.1f * z), s(K::Quak, .5f, .5f);
                break;
            case EA::BsRunde:
                ton::spiel(K::Glocke, .6f, 0, 1.f);
                break;
            case EA::BsKommt:
                s(K::Platsch, .35f, e.wert > 2.5f ? .6f : 1.3f * z), s(K::Quak, .4f, e.wert > 2.5f ? .5f : e.wert > 1.5f ? .75f : 1.1f * z);
                break;
            case EA::BsSchubst:
                s(K::Plopp, .45f, (e.nach.z > 1.5f ? .7f : 1.1f) * z);
                break;
            case EA::BsDuckt:
                s(K::Knarren, .3f, 1.4f * z);
                break;
            case EA::BsHuepft:
                s(K::Schwung, .5f, .7f * z);
                break;
            case EA::BsLandet:
                s(K::Rums, e.nach.x > 2.5f ? .7f : .3f, (e.nach.x > 2.5f ? .8f : 1.3f) * z);
                break;
            case EA::BsRums:
                e.nach.x > .5f ? s(K::Block, .7f) : s(K::Stoss, .7f, 1.1f * z);
                break;
            case EA::BsKippt:
                s(K::Knarren, .6f, .7f);
                break;
            case EA::BsRutscht:
                s(K::Knirsch, .4f, .8f * z);
                break;
            case EA::BsPlatsch:
                s(K::Platsch, .9f, e.nach.x > 2.5f ? .6f : 1.1f * z), s(K::Blubber, .4f);
                if (e.nach.x > 2.5f) ton::spiel(K::Kombi, .7f);
                break;
            case EA::BsFertig:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Quak, .6f, 0, .9f);
                break;
            case EA::IrrNah:
                s(K::Klangstab, .5f, 1.3f), s(K::Kichern, .4f, 1.6f);
                break;
            case EA::IrrFalsch:
                s(K::Pfft, .7f, .8f), s(K::Kichern, .6f, 1.5f * z);
                break;
            case EA::IrrRichtig:
                ton::spiel(K::Kombi, .8f), s(K::Klangstab, .6f, 1.5f);
                break;
            case EA::KnJagt:
                s(K::Fauchen, .35f, 1.5f * z);
                break;
            case EA::KnZischt:
                s(K::Fauchen, .6f, 1.3f * z);
                break;
            case EA::KnBeisst:
                s(K::Schwung, .6f, .8f * z), s(K::Knack, .5f, 1.2f);
                break;
            case EA::KnKnoten:
                s(K::Netz, .8f, .8f * z), s(K::Knarren, .6f, 1.3f), s(K::Richtig, .6f);
                break;
            case EA::KnLos:
                s(K::Plopp, .7f, .7f * z), s(K::Los, .4f, .9f);
                break;
            case EA::NbRunde:
                ton::spiel(K::Glocke, .6f, 0, .8f);
                break;
            case EA::NbKommt:
                s(K::Pust, e.wert > .5f ? .7f : .3f, e.wert > .5f ? .5f : .8f * z);
                break;
            case EA::NbDa:
                s(K::Klangstab, .3f, 1.7f * z);
                break;
            case EA::NbHat:
                s(K::Bereit, .6f, 1.1f), s(K::Klangstab, .4f, 1.2f);
                break;
            case EA::NbAb:
                s(K::Klonk, .4f, 1.2f * z);
                break;
            case EA::NbBlitz:
                s(K::Zauber, .7f, 1.4f), s(K::Klangstab, .6f, e.nach.x > .5f ? 1.8f : .8f);
                break;
            case EA::NbLeer:
                s(K::Leer, .6f);
                break;
            case EA::NbHolt:
                s(K::Pust, .5f, .6f * z);
                break;
            case EA::NbBuh:
                s(K::Troete, .5f, .6f * z), s(K::Stoss, .5f, .9f);
                break;
            case EA::NbHusch:
                s(K::Pfft, .7f, .7f), s(K::Kichern, .6f, .7f);
                break;
            case EA::NbFertig:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Kichern, .5f, 0, .8f);
                break;
            // ----- 8-1: Seerosen, Blattwippe, Stammkrokodile, Froschmaul
            case EA::TeichPlumps:
                s(K::Platsch, .8f, 1.1f * z), s(K::Blubber, .5f);
                break;
            case EA::BlattWackelt:
                s(K::Blubber, .3f, 1.4f * z);
                break;
            case EA::BlattTaucht:
                s(K::Blubber, .55f, .9f * z);
                break;
            case EA::BlattHoch:
                s(K::Plopp, .3f, 1.2f * z);
                break;
            case EA::WippeFliegt:
                s(K::Hopp, .7f, 1.1f), s(K::SchwungGross, .6f, 1.2f), s(K::Quak, .4f, 1.4f);
                break;
            case EA::WippeLeer:
                s(K::Klonk, .5f, .8f * z);
                break;
            case EA::KrokoStamm:
                s(K::Knarren, .4f, .7f * z);
                break;
            case EA::KrokoRollt:
                s(K::Rolle, .7f, .7f), s(K::Knirsch, .4f, .8f * z);
                break;
            case EA::KrokoSteht:
                s(K::Rums, .4f, 1.1f * z);
                break;
            case EA::KrokoAuf:
                s(K::Fauchen, .55f, .8f * z);
                break;
            case EA::KrokoSchnapp:
                s(K::Klonk, .9f, .7f * z), s(K::Knack, .7f, .9f);
                break;
            case EA::KrokoZu:
                s(K::Bereit, .4f, 1.1f);
                break;
            case EA::KrokoHaelt:
                s(K::Richtig, .7f), s(K::Netz, .4f, 1.1f * z);
                break;
            case EA::KrokoLos:
                s(K::Los, .5f, .9f), s(K::Brummen, .4f, 1.2f * z);
                break;
            case EA::KrokoFrueh:
                s(K::Leer, .7f);
                break;
            case EA::FmRunde:
                ton::spiel(K::Glocke, .6f, 0, 1.1f);
                break;
            case EA::FmSchnappt:
                s(K::Schwung, .45f, 1.6f * z);
                break;
            case EA::FmHapps:
                s(K::Mampf, .55f, e.nach.x > .5f ? 1.f : 1.3f * z), s(K::Klangstab, .4f, e.nach.x > .5f ? 1.5f : 1.1f * z);
                break;
            case EA::FmDaneben:
                s(K::Pfft, .3f, 1.4f * z);
                break;
            case EA::FmKlebt:
                s(K::Netz, .7f, .8f), s(K::Brummen, .5f, 1.5f);
                break;
            case EA::FmPlumps:
                s(K::Platsch, .9f, .8f), ton::spiel(K::Kombi, .7f);
                break;
            case EA::FmRutscht:
                s(K::Plopp, .7f, .7f), s(K::Brummen, .4f, 1.6f);
                break;
            case EA::FmSatt:
                s(K::Quak, .7f, .8f * z);
                break;
            case EA::FmFertig:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Quak, .7f, 0, .7f);
                break;
            // ----- noch einmal 7-4
            case EA::MumieHolt:
                s(K::Rascheln, .5f, 1.2f * z);
                break;
            case EA::MumieBand:
                s(K::Schwung, .6f, 1.1f * z), s(K::Netz, .35f, 1.3f);
                break;
            case EA::MumieArme:
                s(K::Brummen, .5f, 1.4f * z);
                break;
            case EA::MumieRennt:
                s(K::Rascheln, .6f, .8f * z), s(K::Trommeln, .3f, 1.3f);
                break;
            case EA::MumieStolpert:
                s(K::Rums, .5f, 1.3f * z), s(K::Schwindel, .5f, 1.2f);
                break;
            case EA::MumieZieht:
                s(K::Rascheln, .6f, 1.5f * z);
                break;
            case EA::MumieDreht:
                s(K::Wind, .6f, 1.5f), s(K::Schwindel, .7f, 1.4f * z);
                break;
            case EA::MumieFrei:
                s(K::Plopp, .7f, 1.2f * z), s(K::Kichern, .5f, 1.2f);
                break;
            case EA::MumieWickelt:
                s(K::Rascheln, .5f, .9f * z);
                break;
            case EA::WurfHebt:
                s(K::Hopp, .6f, .9f * z);
                break;
            case EA::WurfFliegt:
                s(K::SchwungGross, .6f, 1.2f), s(K::Pfiff, .4f, 1.2f * z);
                break;
            case EA::WurfAb:
                s(K::Hopp, .5f, 1.2f * z);
                break;
            case EA::KurbelDreht:
                s(K::Knarren, .6f, 1.2f * z), s(K::Kette, .4f, .9f);
                break;
            case EA::KeRollt:
                s(K::Brummen, .5f, 1.1f - .25f * e.nach.x), s(K::Rolle, .6f, .8f * z);
                break;
            case EA::KeTrifft:
                s(K::HolzBricht, .55f, 1.3f * z), s(K::Klangstab, .45f, 1.1f * z);
                break;
            case EA::KeWackelt:
                s(K::Klonk, .6f, .7f * z);
                break;
            case EA::KeAlle:
                ton::spiel(K::Kombi, .8f);
                break;
            case EA::KeWelle:
                s(K::Knirsch, .5f, .8f * z);
                break;
            case EA::KeAuf:
                s(K::Knirsch, .5f, 1.2f * z);
                break;
            case EA::KeDrueckt:
                s(K::Quak, .4f, 1.5f * z), s(K::Rascheln, .5f, .8f);
                break;
            case EA::KeRunde:
                ton::spiel(K::Glocke, .6f, 0, 1.1f);
                break;
            case EA::KeFertig:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Glocke, .7f, 0, 1.2f);
                break;
            case EA::SxTafel:
                s(K::Knarren, .5f, 1.3f), s(K::Klangstab, .4f, 1.3f);
                break;
            case EA::SxZu:
                s(K::Knarren, .45f, .9f), s(K::Klonk, .4f, .8f);
                break;
            case EA::SxDreht:
                s(K::Knirsch, .5f, 1.2f), s(K::Klangstab, .5f, .9f + .1f * e.nach.z);
                break;
            case EA::SxFast:
                ton::spiel(K::Frage, .8f, 0, .7f), ton::spiel(K::Brummen, .5f, 0, .9f);
                break;
            case EA::SxRichtig:
                ton::spiel(K::Richtig, .8f), ton::spiel(K::Kombi, .6f);
                break;
            case EA::SxDieb:
                s(K::Kichern, .6f, 1.4f * z);
                break;
            case EA::SxVerdreht:
                s(K::Knirsch, .5f, 1.4f * z), s(K::Kichern, .4f, 1.5f);
                break;
            case EA::SxDiebWeg:
                s(K::Quak, .5f, 1.6f * z);
                break;
            case EA::SxFertig:
                ton::spiel(K::Sieg, .7f), ton::spiel(K::Rums, .5f, 0, .7f);
                break;
            // ----- 7-1: Treibsand, Skorpione und der fliegende Teppich
            case EA::SandZieht:
                s(K::Rascheln, .7f, .7f * z), s(K::Blubber, .5f, .6f);
                break;
            case EA::SandSinkt:
                s(K::Sog, .7f, .8f), s(K::Plopp, .6f, .5f);
                break;
            case EA::SandRaus:
                s(K::Plopp, .8f, 1.2f * z), s(K::Staub, .5f, 1.1f);
                break;
            case EA::SandSteckt:
                s(K::Plopp, .7f, .7f * z), s(K::Rascheln, .5f, .8f);
                break;
            case EA::StichAnsage:
                s(K::Klappern, .6f, 1.5f * z);
                break;
            case EA::StichSitzt:
                s(K::Stoss, .8f, 1.3f * z), s(K::Pfft, .4f, 1.4f);
                break;
            case EA::StichSteckt:
                s(K::Stoss, .6f, .8f), s(K::Klangstab, .5f, .7f * z);
                break;
            case EA::RadAnsage:
                s(K::Klappern, .7f, .9f * z), s(K::Fauchen, .3f, 1.5f);
                break;
            case EA::RadRollt:
                s(K::Rolle, .9f, .7f), s(K::Knirsch, .5f, .9f * z);
                break;
            case EA::RadKippt:
                s(K::Klonk, .7f, .7f * z), s(K::Schwindel, .7f, 1.1f);
                break;
            case EA::RadSteht:
                s(K::Staub, .6f, z);
                break;
            case EA::RadKlonk:
                s(K::Klonk, .7f, 1.2f * z);
                break;
            case EA::TpLos:
                ton::spiel(K::Wind, .8f), ton::spiel(K::Motiv, .5f, 0, 1.2f);
                break;
            case EA::TpSchwung:  // wer mit Schwung hüpft, klingt höher, wer hängt, zappelt nur
                s(K::SchwungGross, .5f, (e.nach.x > 0 ? 1.7f : 1.15f) * z);
                break;
            case EA::TpSchlag:
                s(K::Schwung, .5f, 1.1f * z);
                break;
            case EA::TpKristall:
                s(K::Klangstab, .45f, 1 + .07f * float(int(e.nach.x) % 12));
                break;
            case EA::TpRing:
                s(K::Bimm, .8f, 1.1f), s(K::Heilung, .4f, 1.2f);
                break;
            case EA::TpRumst:
                s(K::Rums, .7f, 1.1f * z), s(K::Splittern, .3f, .6f);
                break;
            case EA::TpHaengt:
                s(K::Schwindel, .4f, 1.4f);
                break;
            case EA::TpHoch:
                s(K::Plopp, .6f, 1.4f * z);
                break;
            case EA::TpStreift:
                s(K::Staub, .4f + .3f * e.wert, 1.3f * z);
                if (e.wert > .5f) s(K::Splittern, .3f, .7f);
                break;
            case EA::TpGeier:
                s(K::Quak, .5f, .7f * z);
                break;
            case EA::TpGeierWeg:
                s(K::Treffer, .6f, 1.2f * z), s(K::Quak, .5f, 1.4f);
                break;
            case EA::TpKlaut:
                s(K::Geklaut, .8f, 1);
                break;
            case EA::TpRunde:
                ton::spiel(K::Glocke, .6f, 0, 1.1f);
                break;
            case EA::TpNochmal:
                ton::spiel(K::Frage, .7f);
                break;
            case EA::TpSprung:
                ton::spiel(K::Wind, .9f, 0, 1.2f), ton::spiel(K::Kombi, .7f);
                break;
            case EA::TpFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.1f);
                break;
            // ----- 6-1: Glutberg, Flucht und Lorenfahrt
            case EA::SchlotBlubbert:
                s(K::Blubber, .5f, .8f * z);
                break;
            case EA::SchlotPufft:
                s(K::Puff, .8f, .7f * z), s(K::Pfft, .6f, .8f);
                break;
            case EA::SchlotHebt:
                if (e.wert >= 0) s(K::Welle, .5f, 1.5f * z);
                break;
            case EA::MurmelTeilt:
                s(K::Plopp, .8f, (e.wert > 1.5f ? .6f : .9f) * z), s(K::Platsch, .4f, .7f);
                break;
            case EA::MurmelKlebt:
                s(K::Blubber, .6f, .6f), s(K::Plopp, .4f, .5f);
                break;
            case EA::KaeferGlueht:
                s(K::Brand, .6f, 1.2f * z);
                break;
            case EA::KaeferKalt:
                s(K::Pfft, .6f, 1.1f * z);
                break;
            case EA::KaeferHeiss:
                s(K::Brand, .5f, 1.7f), s(K::Block, .4f, .8f);
                break;
            case EA::KaeferWelle:
                s(K::Explosion, .5f, 1.1f * z), s(K::Welle, .5f, .7f);
                break;
            case EA::FuLos:
                ton::spiel(K::Brummen, .9f, 0, .6f), ton::spiel(K::Rums, .8f, 0, .6f);
                break;
            case EA::FuHaut:
                s(K::Klonk, .6f, .8f * z);
                break;
            case EA::FuBricht:
                s(K::Haufen, .8f, .9f * z), s(K::Knack, .5f, .8f);
                break;
            case EA::FuMaus:
                s(K::Klangstab, .7f, 1.4f), s(K::Kichern, .4f, 1.7f * z);
                break;
            case EA::FuFaellt:
            case EA::FuHeiss:
                s(K::Brand, .7f, 1.4f * z), s(K::Welle, .5f, 1.6f);
                break;
            case EA::FuStein:
                s(K::Knirsch, .3f, .8f * z);
                break;
            case EA::FuTrifft:
                s(K::Rums, e.wert < 0 ? .5f : .3f, 1.2f * z);
                break;
            case EA::FuKnapp:
                ton::spiel(K::Brummen, .7f, 0, .8f), ton::spiel(K::Glocke, .5f, 0, .9f);
                break;
            case EA::FuRunde:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Glocke, .5f, 0, 1.2f);
                break;
            case EA::FuNochmal:
            case EA::LrNochmal:
                ton::spiel(K::Frage, .7f);
                break;
            case EA::FuFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.1f);
                break;
            case EA::LrWechselt:
                s(K::Klonk, .35f, 1.5f * z);
                break;
            case EA::LrHuepft:
                s(K::SchwungGross, .5f, 1.3f * z);
                break;
            case EA::LrLandet:
                s(K::Klonk, .5f, .9f * z);
                break;
            case EA::LrSchlag:
                s(K::Schwung, .5f, z);
                break;
            case EA::LrBricht:
                s(K::Haufen, .6f, 1.1f * z);
                break;
            case EA::LrStein:  // bis zum Tor klingt jeder höher
                s(K::Klangstab, .7f, 1 + std::min(1.f, e.nach.x / std::max(1.f, e.nach.z)));
                if (int(e.nach.x) == int(e.nach.z)) ton::spiel(K::Kombi, .8f);
                break;
            case EA::LrRumst:
                s(K::Rums, .8f, .9f * z), s(K::Klonk, .6f, .6f);
                break;
            case EA::LrZerfaellt:
                s(K::HolzBricht, .9f, .8f), s(K::Schwindel, .5f, 1);
                break;
            case EA::LrNeu:
                s(K::Gefunden, .7f, 1.1f);
                break;
            case EA::LrFledermaus:
                s(K::Kichern, .6f, 1.5f * z);
                break;
            case EA::LrKlaut:
                s(K::Geklaut, .8f, 1);
                break;
            case EA::LrMausWeg:
                s(K::Treffer, .6f, 1.3f * z);
                break;
            case EA::LrSchleife:
                ton::spiel(K::Tor, .7f, 0, .7f), ton::spiel(K::Frage, .6f);
                break;
            case EA::LrRunde:
                ton::spiel(K::Glocke, .6f, 0, 1.1f);
                break;
            case EA::LrSprung:
                ton::spiel(K::Tor, .8f), ton::spiel(K::Welle, .8f, 0, .8f), ton::spiel(K::Kombi, .7f);
                break;
            case EA::LrFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Welle, .8f, 0, .7f), ton::spiel(K::Troete, .7f, 0, 1.1f);
                break;
            // ----- 6-5: der Staubkönig
            case EA::StkSog:
                ton::spiel(K::Wind, .9f, 0, .6f);
                break;
            case EA::StkHustet:
                s(K::Niesen, .7f, .8f), s(K::Staub, .8f, .8f);
                break;
            case EA::StkHaende:
                s(K::SchwungGross, .5f, .8f * z);
                break;
            case EA::StkKlatscht:
                s(K::Block, .8f, .8f * z), s(K::Staub, .6f, 1.1f);
                break;
            case EA::StkSinkt:
                s(K::Teleport, .8f, .6f);
                break;
            case EA::StkTaucht:
                s(K::Teleport, .8f, .9f), s(K::Rums, .7f, .8f);
                break;
            case EA::StkWaechst:
                ton::spiel(K::Rums, 1, 0, .5f), ton::spiel(K::Wind, 1, 0, .5f), ton::spiel(K::Haufen, 1, 0, .5f);
                break;
            case EA::StkZielt:
                s(K::Bereit, .4f, .6f);
                break;
            case EA::StkPatscht:
                ton::spiel(K::Rums, 1, 0, .6f), s(K::Haufen, .7f, .7f);
                break;
            case EA::KlHieb:
            case EA::StkHieb: s(K::Kling, .8f, 1.5f), s(K::Splittern, .3f, 1.7f); break;
            case EA::KlSplittert:
            case EA::StkSplittert: s(K::Splittern, 1, 1.2f); break;
            case EA::StkFaust: s(K::Splittern, .9f, .7f), s(K::Kombi, .8f, 1.3f); break;
            case EA::StkErinnert:
                s(K::Entsteht, .9f, .6f), s(K::Haufen, .7f, .8f);
                break;
            case EA::StkPlumpst:
                s(K::Plopp, .9f, .5f), s(K::Rums, .6f, .9f);
                break;
            case EA::StkLaedt:
                s(K::Knirsch, .5f, .7f);
                break;
            case EA::StkSchuss:
                s(K::Explosion, .7f, .8f);
                break;
            case EA::StkLuft:
                ton::spiel(K::Wind, .9f, 0, 1.1f), ton::spiel(K::Bereit, .7f);
                break;
            case EA::StkDecke:
                ton::spiel(K::Haufen, 1, 0, .5f), ton::spiel(K::Wind, .9f, 0, .6f);
                break;
            case EA::StkSturm:
                ton::spiel(K::Haufen, 1, 0, .45f), ton::spiel(K::Wind, 1, 0, .8f);
                break;
            case EA::StkSpielt:  // jeder Stein hat seinen eigenen Ton
                s(K::Klangstab, .7f, .75f + .15f * e.wert);
                break;
            case EA::StkKlingt:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Klangstab, 1, 0, .75f + .15f * e.wert), ton::spiel(K::Klangstab, .8f, 0, 1.5f * (.75f + .15f * e.wert));
                break;
            case EA::StkRing:
                ton::spiel(K::Welle, .4f, 0, .7f);
                break;
            case EA::StkUmarmt:
                ton::spiel(K::Klangstab, .6f, 0, .6f);
                break;
            case EA::Portal:
                ton::spiel(K::Teleport, 1, 0, .7f), ton::spiel(K::Klangstab, .8f, 0, 1.3f);
                break;
            case EA::LunteZischt: s(K::Brand, .35f, 1.8f); break;
            case EA::KippHopst: s(K::Rums, .3f, 1.5f * z); break;
            case EA::KippFaellt: s(K::Rums, 1, .8f * z), s(K::Plopp, .5f, .6f); break;
            case EA::KippTritt: s(K::Hopp, .8f), s(K::Kick, .8f, 1.2f), s(K::Kombi, .7f, 1.2f); break;
            case EA::KippBricht: s(K::KrugBricht, 1, .6f), s(K::Rums, .7f, 1.2f); break;
            case EA::KippKlonk: s(K::Klonk, .8f, 1.2f * z); break;
            case EA::KippHoch: s(K::Plopp, .7f, .7f); break;
            case EA::GolemTritt: s(K::Rums, .22f, .8f * z); break;
            case EA::GolemHebt: s(K::Brummen, .7f, .8f); break;
            case EA::GolemStampft:
            case EA::GolemFels: s(K::Rums, 1, .6f * z), s(K::Klappern, .5f, .6f); break;
            case EA::TrollHaut: s(K::SchwungGross, .9f, .7f), s(K::Rums, e.wert ? .5f : 1.f, .7f * z); break;
            case EA::TrollNascht: s(K::Mampf, .9f, .7f); break;
            case EA::TrollSatt: s(K::Heilung, .7f, .7f); break;
            case EA::TrollKeks: s(K::Knack, .9f), s(K::Brummen, .7f, 1.2f), s(K::Kombi, .6f, .9f); break;
            case EA::MagusWeg: s(K::Pluff, .8f, 1.2f); break;
            case EA::MagusDa: s(K::Plopp, .5f, 1.4f * z); break;
            case EA::MagusZaubert: s(K::Bereit, .6f, .7f); break;
            case EA::MagusWirkt: s(K::Zauber, .9f, .7f); break;
            case EA::MagusKonfetti: s(K::Plopp, .5f, 1.8f * z); break;
            case EA::TrugPlatzt: s(K::Pluff, .8f, 1.5f * z), s(K::Kichern, e.wert ? .7f : 0.f, 1.1f); break;
            case EA::SchuetzSpannt: s(K::Knarren, .7f, 1.2f); break;
            case EA::SchuetzSchuss: s(K::Schuss, 1, .6f), s(K::Kick, .8f, .7f); break;
            case EA::SchuetzOha: s(K::Kombi, .8f, 1.1f); break;
            case EA::SchuetzRegen: s(K::Schwung, .4f, 1.5f * z); break;
            case EA::HexeStellt: s(K::Kichern, .8f, .8f); break;
            case EA::HexeWirft: s(K::Schwung, .7f, .8f); break;
            case EA::KesselDa: s(K::Klonk, .8f, .6f); break;
            case EA::KesselBrodelt: s(K::Blubber, .9f, .8f * z); break;
            case EA::KesselSpuckt: s(K::Plopp, .9f, .6f), s(K::Pluff, .6f, 1.2f); break;
            case EA::KesselUm: s(K::Klonk, 1, .5f), s(K::Platsch, .9f), s(K::Rums, .8f, .9f), s(K::Kombi, .6f, 1); break;
            case EA::SchatzGraebt: s(K::Rolle, .7f, .8f); break;
            case EA::SchatzPuste: s(K::Pluff, .4f, 1.7f); break;
            case EA::SchatzVerliert: s(K::Sternchen, .8f, z); break;
            case EA::SchatzWeg: s(K::Pluff, .8f, .8f), s(K::Kichern, .8f, 1.2f); break;
            case EA::SchatzGefangen: s(K::Bluete, 1), s(K::Kombi, .9f, 1.3f); break;
            case EA::SchildAuf: e.wert >= 2 ? s(K::SchildAuf, .9f, z) : s(K::SchildAuf, .4f, 1.3f); break;
            case EA::SchildKling: s(K::Kling, .6f, z); break;
            case EA::SchildWeg: s(K::Sternchen, .4f, 1.4f); break;
            case EA::Eile:
                if (e.nach.x > 0) {
                    s(K::Wind, .3f, 1.5f);
                    break;
                }
                s(K::Rolle, .7f, 1.5f), s(K::Pluff, .4f, 1.6f); break;
            case EA::BossPuste: s(K::Puuuh, .8f, z); break;
            case EA::SchubWarnt:
                if (e.nach.z) break;
                e.wert > 0 ? ton::spiel(K::Welle, .8f, 0, .85f) : s(K::Rums, .35f, .7f * z);
                break;
            case EA::Countdown: ton::spiel(e.wert ? K::Bereit : K::Welle, .9f, 0, e.wert ? 1 : 1.2f); break;
            case EA::SperreZu: s(K::Rums, .8f, .8f * z), s(K::Staub, .5f, z); break;
            case EA::SperreAuf: s(K::Rums, .5f, 1.2f * z), s(K::PlatzFrei, .8f); break;
            case EA::Starker:
                s(K::Rums, .9f, .6f * z), ton::spiel(K::Welle, .7f, 0, .7f);
                break;
            case EA::StkGeschafft:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Aufstieg, .9f), ton::spiel(K::Heilung, .8f);
                break;
            // ----- 6-4: der Drache und der Flug auf seinem Rücken
            case EA::DrFelsLiegt:
                s(K::Rums, .6f, 1.1f * z);
                break;
            case EA::DrFelsKnackt:
                s(K::Knirsch, .6f, .9f * z);
                break;
            case EA::DrFelsWeg:
                s(K::Splittern, .6f, .7f * z);
                break;
            case EA::DrHa:  // jedes Mal lauter und höher
                ton::spiel(K::Wind, .5f + .2f * e.wert, 0, .6f + .16f * e.wert), ton::spiel(K::Brummen, .6f, 0, .8f + .2f * e.wert);
                break;
            case EA::DrHatschi:
                ton::spiel(K::Niesen, 1, 0, .42f), ton::spiel(K::Wind, .9f, 0, 1.2f), ton::spiel(K::Explosion, .5f, 0, .7f);
                break;
            case EA::DrPlumps:
                s(K::Rums, .8f, .7f), s(K::Schwindel, .5f);
                break;
            case EA::DrRichtet:
                ton::spiel(K::Brummen, .8f, 0, .7f);
                break;
            case EA::DrWind:
                ton::spiel(K::Wind, 1, 0, .8f);
                break;
            case EA::DrKlopft:
                s(K::Rums, .5f, 1.2f), s(K::Klonk, .5f, .7f);
                break;
            case EA::DrFegt:
                ton::spiel(K::Welle, .9f, 0, .7f), ton::spiel(K::SchwungGross, .8f, 0, .6f);
                break;
            case EA::DrHebt:
                ton::spiel(K::Wind, .8f, 0, .7f), ton::spiel(K::SchwungGross, .7f, 0, .5f);
                break;
            case EA::DrFliegt:
                ton::spiel(K::Welle, 1, 0, .6f);
                break;
            case EA::DrLandet:
                ton::spiel(K::Rums, 1, 0, .6f), ton::spiel(K::Haufen, .8f, 0, .7f);
                break;
            case EA::DrHicks:
                s(K::Plopp, .9f, .6f), s(K::Blubber, .6f, 1.4f);
                break;
            case EA::DrTuch:
                ton::spiel(K::Bereit, .8f), ton::spiel(K::Niesen, .5f, 0, .7f);
                break;
            case EA::DrPackt:
            case EA::DfPackt:
                s(K::Klonk, .35f, 1.2f * z);
                break;
            case EA::DrZieht:  // je näher, desto höher
                s(K::Knirsch, .4f, .8f + .6f * e.wert), s(K::Klangstab, .4f, .8f + .7f * e.wert);
                break;
            case EA::DrTroet:
                ton::spiel(K::Troete, 1, 0, .5f), ton::spiel(K::Niesen, .8f, 0, .4f), ton::spiel(K::Troete, .6f, 0, .7f);
                break;
            case EA::DfLos:
                ton::spiel(K::Welle, .7f, 0, .7f), ton::spiel(K::Wind, .7f, 0, .9f);
                break;
            case EA::DfAnsage:
                ton::spiel(e.wert < 1.5f ? K::Blubber : K::Wind, .7f, 0, e.wert < 1.5f ? 1.3f : .9f), ton::spiel(K::Bereit, .5f);
                break;
            case EA::DfHicks:
                ton::spiel(K::Plopp, 1, 0, .6f), ton::spiel(K::Blubber, .7f, 0, 1.4f);
                break;
            case EA::DfDrueber:
                s(K::Klangstab, .5f, 1.4f);
                break;
            case EA::DfKurve:
                ton::spiel(K::Wind, .8f, 0, 1.f);
                break;
            case EA::DfSturz:
                ton::spiel(K::Welle, .8f, 0, .8f), ton::spiel(K::Wind, 1, 0, 1.3f);
                break;
            case EA::DfSetzt:
                s(K::Haufen, .25f, 1.6f * z);
                break;
            case EA::DfKlopft:
                s(K::Staub, .6f, 1.2f * z);
                break;
            case EA::DfFluse:
                if (e.wert >= 0) s(K::Plopp, .6f, 1.2f * z), s(K::Staub, .5f, z);
                break;
            case EA::DfWirbelt:
                s(K::SchwungGross, .6f, 1.2f);
                break;
            case EA::DfFaellt:
                s(K::Welle, .6f, 1.3f * z);
                break;
            case EA::DfZurueck:
                s(K::Plopp, .5f, 1.3f);
                break;
            case EA::DfHa:
                ton::spiel(K::Wind, .8f, 0, .6f), ton::spiel(K::Brummen, .6f, 0, 1.f);
                break;
            case EA::DfHatschi:
                ton::spiel(K::Niesen, 1, 0, e.wert > .5f ? .36f : .5f), ton::spiel(K::Wind, 1, 0, 1.1f);
                if (e.wert > .5f) ton::spiel(K::Explosion, .8f, 0, .7f);
                break;
            case EA::DfWand:
                ton::spiel(K::Brummen, .8f, 0, .6f), ton::spiel(K::Bereit, .7f);
                break;
            case EA::DfKitzelt:  // er kichert immer höher
                s(K::Kichern, .5f, .5f + .35f * e.nach.x), s(K::Klangstab, .35f, .8f + .9f * e.nach.x);
                break;
            case EA::WertPunkt:  // nur die eingesammelten Kristalle klingen, alles andere hat schon seinen Klang
                if (e.nach.x > 0) s(K::Stueck, .6f, (e.wert > 1 ? 1.35f : 1.1f) + .03f * float(w.wertung.punkte % 7)), e.wert > 1 ? s(K::Gefunden, .6f, 1.2f) : void();
                break;
            case EA::WertKnapp:
                ton::spiel(K::Glocke, .7f, 0, 1.3f);
                break;
            case EA::WertEnde:
                ton::spiel(K::Glocke, .9f, 0, .8f), ton::spiel(K::Troete, .6f, 0, 1.f);
                break;
            case EA::DfRunde:
                ton::spiel(K::Glocke, .6f, 0, 1.1f);
                break;
            case EA::DfFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.1f);
                break;
            // ----- 5-5: Sandburg und Einsiedler
            case EA::WlKommt:
                ton::spiel(K::Welle, .5f, 0, .8f);
                break;
            case EA::WlSchaufelt:
                s(K::Staub, .7f, (.9f + .12f * e.nach.x) * z);
                break;
            case EA::WlVoll:
                s(K::Klonk, .5f, 1.3f * z);
                break;
            case EA::WlBaut:  // jede Schicht klingt höher
                s(K::Plopp, .6f, .8f * z), s(K::Klangstab, .5f, .8f + .2f * e.nach.x);
                break;
            case EA::WlReicht:
                s(K::Leer, .4f, 1.1f);
                break;
            case EA::WlKlopft:
                s(K::Klonk, .5f, (.8f + .1f * e.nach.x) * z);
                break;
            case EA::WlFest:
                s(K::Klangstab, .7f, 1.3f), s(K::Sternchen, .4f, 1);
                break;
            case EA::WlGleich:
                ton::spiel(K::Welle, .6f, 0, .6f), ton::spiel(K::Glocke, .5f, 0, .9f);
                break;
            case EA::WlRollt:
                ton::spiel(K::Welle, .9f, 0, .7f);
                break;
            case EA::WlHaelt:
                s(K::Platsch, .5f, 1.1f * z);
                if (e.nach.x > .5f) s(K::Stueck, .6f, 1.2f);
                break;
            case EA::WlBricht:
                s(K::Haufen, .7f, .9f * z), s(K::Platsch, .8f, .7f);
                break;
            case EA::WlPurzelt:
                s(K::Schwindel, .5f, 1.2f * z);
                break;
            case EA::WlSpuelt:
                s(K::Kichern, .5f, 1.5f * z), s(K::Blubber, .5f, 1.2f);
                break;
            case EA::WlDa:
                if (e.wert < .5f) ton::spiel(K::Kombi, .6f, 0, 1.1f);
                break;
            case EA::WlNimmt:
                s(K::Kichern, .5f, 1.7f * z);
                break;
            case EA::WlDaheim:
                s(K::Klangstab, .8f, 1.5f), s(K::Kichern, .4f, 1.6f * z);
                break;
            case EA::WlNochmal:
                ton::spiel(K::Frage, .7f);
                break;
            case EA::WlGeschafft:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Glocke, .6f);
                break;
            case EA::WlFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.1f);
                break;
            case EA::EsTee:
                s(K::Blubber, .6f, 1.4f * z), s(K::Brand, .3f, 1.6f);
                break;
            case EA::EsHolt:
                s(K::Knarren, .4f, 1.5f * z);
                break;
            case EA::EsSchnapp:
                s(K::Klonk, .8f, .9f * z), s(K::SchwungGross, .6f, 1.1f);
                break;
            case EA::EsZu:
            case EA::EsKlappe:
                s(K::Rums, .7f, 1.1f * z), s(K::Klonk, .6f, .6f);
                break;
            case EA::EsRutscht:
                s(K::SchwungGross, .7f, .7f * z), s(K::Knarren, .4f, .7f);
                break;
            case EA::EsPrallt:
                s(K::Rums, .8f, .8f * z);
                break;
            case EA::EsSalve:
                s(K::Explosion, .7f, 1.1f * z), s(K::Plopp, .5f, .6f);
                break;
            case EA::EsKette:
                s(K::Klonk, .5f, 1.6f), s(K::Block, .4f, 1.8f * z);
                break;
            case EA::EsWirbel:
                s(K::SchwungGross, .8f, .6f);
                break;
            case EA::EsSchloss:
                s(K::Klonk, .8f, 1.3f * z);
                break;
            case EA::EsSchlossAb:
                s(K::Klangstab, .8f, 1.2f), s(K::Klonk, .8f, 1.6f), s(K::Splittern, .5f, 1.2f);
                break;
            case EA::EsLos:
                s(K::SchwungGross, .8f, .7f), s(K::Klonk, .5f, 1.7f);
                break;
            case EA::EsAnker:
                s(K::Rums, .8f, .9f), s(K::Klonk, .7f, .7f);
                break;
            case EA::EsPackt:
                s(K::Klonk, .7f, 1.5f * z);
                break;
            case EA::EsZerrt:
                s(K::Knarren, .7f, .9f * z), s(K::Klonk, .4f, 1.8f);
                break;
            case EA::EsPlanke:
                ton::spiel(K::Splittern, .8f, 0, .8f), ton::spiel(K::Haufen, .7f);
                break;
            case EA::EsArm:
                ton::spiel(K::Platsch, .6f, 0, .7f), ton::spiel(K::Blubber, .6f, 0, .8f);
                break;
            case EA::EsWurf:
                s(K::Welle, .4f, 1.6f), s(K::SchwungGross, .7f, 1.2f * z);
                break;
            case EA::EsDach:
                s(K::Rums, .8f, 1.1f), s(K::Klangstab, .6f, .8f + .15f * e.nach.x);
                break;
            case EA::EsHausWeg:
                ton::spiel(K::Splittern, .7f, 0, .8f), ton::spiel(K::Haufen, .7f);
                break;
            case EA::EsHausNeu:
                ton::spiel(K::Rums, .7f, 0, .9f), ton::spiel(K::Plopp, .7f, 0, .7f);
                break;
            // ----- 5-3: Spiegel und Leuchtfeuer
            case EA::SpDreht:
                s(K::Tick, .6f, (e.nach.z > 0 ? 1.3f : 1.f) * z), s(K::Knarren, .16f, 1.8f);
                break;
            case EA::SpSchiebt:
                s(K::Knarren, .6f, .8f * z), s(K::Klonk, .5f, .8f);
                break;
            case EA::SpPutzt:
            case EA::LfBlank:
                s(K::Sternchen, .7f, 1.2f * z), s(K::Klangstab, .5f, 1.5f);
                break;
            case EA::SpMotte:
                s(K::Kichern, .35f, .8f * z);
                break;
            case EA::SpSetzt:
                s(K::Tapp, .5f, 1.4f * z), s(K::Frage, .4f, .8f);
                break;
            case EA::SpMotteWeg:
                s(K::Staub, .6f, 1.3f * z);
                break;
            case EA::SpGlas:
                s(K::Klangstab, .8f, 1.f + .26f * e.wert), s(K::Sternchen, .5f, 1.2f);
                break;
            case EA::SpRunde:
            case EA::LfRunde:
                ton::spiel(K::Kombi, .8f), ton::spiel(K::Glocke, .5f, 0, 1.2f);
                break;
            case EA::SpGeschafft:
            case EA::LfGeschafft:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Glocke, .6f);
                break;
            case EA::SpFertig:
            case EA::LfFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.1f);
                break;
            case EA::LfBoot:
                s(K::Glocke, .5f, 1.4f);
                break;
            case EA::LfSchiff:
                s(K::Knarren, .3f, .6f * z);
                break;
            case EA::LfTrifft:
                s(K::Staub, .9f, .8f * z), s(K::Sternchen, .4f, .9f);
                break;
            case EA::LfDaheim:  // je weniger fehlen, desto höher
                s(K::Troete, .5f, 1.3f), s(K::Klangstab, .8f, std::pow(2.f, float(6 - std::clamp(int(e.wert), 0, 6)) / 12));
                break;
            case EA::LfPustet:
                ton::spiel(K::Schwung, .9f, 0, .5f), ton::spiel(K::Staub, .9f, 0, .7f);
                break;
            case EA::LfWischt:
                s(K::Schwung, .4f, 1.5f * z);
                break;
            case EA::LfNimmt:
                s(K::Hopp, .5f, 1.2f * z);
                break;
            case EA::LfFutter:
                s(K::Sternchen, .7f, z), s(K::Glocke, .5f, 1.1f);
                break;
            case EA::LfDunkel:
                ton::spiel(K::Frage, .8f, 0, .8f);
                break;
            case EA::LfNochmal:
                ton::spiel(K::Blubber, .6f, 0, .7f), ton::spiel(K::Frage, .7f);
                break;
            case EA::PjLos:
                ton::spiel(K::Troete, .8f), ton::spiel(K::Trommeln, .6f);
                break;
            case EA::PjHuepft:
                s(K::Hopp, .7f, .9f * z);
                break;
            case EA::PjLandet:
                s(K::Tapp, .8f, .7f * z);
                break;
            case EA::PjHieb:
                s(K::Schwung, .5f, .9f * z);
                break;
            case EA::PjMoehre:  // je näher sie sind, desto höher
                s(K::Klangstab, .5f, std::pow(2.f, std::round(e.nach.x * 14) / 12));
                break;
            case EA::PjDran:
                ton::spiel(K::Troete, .7f, 0, 1.3f);
                break;
            case EA::PjVoll:
                s(K::Troete, .55f, 1.35f * z), s(K::Aufstieg, .5f, 1.2f);
                break;
            case EA::PjDurch:
                s(K::HolzBricht, .8f, z), s(K::Rums, .35f, 1.5f);
                break;
            case EA::PjSchanze:
                s(K::Hopp, .8f, .75f * z), s(K::Wind, .5f, 1.4f);
                break;
            case EA::PjZurueck:
                s(K::Klonk, .8f, .8f * z), s(K::SchwungGross, .6f);
                break;
            case EA::PjBumm:
                ton::spiel(K::Glocke, .5f, 0, 1.5f), ton::spiel(K::Rums, .6f, 0, 1.2f), ton::spiel(K::Klappern, .6f);
                break;
            case EA::PjZielt:
                ton::spiel(K::Tick, .9f), ton::spiel(K::Kichern, .5f, 0, .7f);
                break;
            case EA::PjWirft:
                s(K::SchwungGross, .6f, .8f), s(K::Brummen, .4f, 1.3f);
                break;
            case EA::PjRumpelt:
                s(K::Klonk, .8f, .7f * z), s(K::Klappern, .5f);
                break;
            case EA::PjPlumps:
                s(K::Plopp, .8f, .7f), s(K::Rums, .5f, 1.4f);
                break;
            case EA::PjTrifft:  // mit jedem Hieb ein Ton höher
                s(K::Klonk, .75f, std::min(1.5f, 1.35f - .05f * e.nach.x));
                break;
            case EA::PjKracht:
                ton::spiel(K::Rums, .9f), ton::spiel(K::KrugBricht, .8f, 0, .7f), ton::spiel(K::Kombi, .8f), ton::spiel(K::Klappern, .8f);
                break;
            case EA::PjEntwischt:
                ton::spiel(K::Kichern, .7f, 0, .7f);
                break;
            case EA::PjFertig:
                ton::spiel(K::Kombi, 1), ton::spiel(K::Troete, .7f, 0, 1.2f);
                break;
            case EA::KnWirft:
                s(e.nach.x > .5f ? K::SchwungGross : K::Schwung, .6f, (e.nach.x > .5f ? 1.f : 1.35f) * z);
                break;
            case EA::KnWende:
                s(K::Schwung, .3f, 1.7f * z);
                break;
            case EA::KnFaengt:
                s(K::Klappern, .28f, 1.5f * z);
                break;
            case EA::KnHolt:
                s(K::Plopp, .7f, .8f), s(K::Schwung, .6f, .8f);
                break;
            case EA::KnKegelt:
                s(K::Plopp, .9f, .75f), s(K::Rolle, .7f, .8f);
                break;
            case EA::KnKegel:  // mit jedem Kegel ein Stück höher
                s(K::Klonk, .8f, std::min(1.9f, .9f + .1f * e.nach.x));
                break;
            case EA::KnZusammen:
                s(K::Klappern, .6f, 1.2f), s(K::Plopp, .7f, 1.2f);
                break;
            case EA::KnKlappert:
                s(K::Klappern, e.nach.x > .5f ? .8f : .45f, (e.nach.x > .5f ? .9f : 1.25f) * z);
                break;
            case EA::KnSpringt:
                s(K::Klappern, .6f, 1.3f), s(e.nach.x > 1.5f ? K::Befreit : K::Stoss, .7f, e.nach.x > .5f ? .8f : 1.1f);
                if (e.nach.x > .5f && e.nach.x < 1.5f) s(K::Kichern, .6f, .8f);
                break;
            case EA::KraftLauf:  // los, Knochen, fertig
                if (e.nach.x < .5f) {
                    static const float HOCH[5] = {1, 1.4f, 1.2f, .7f, .85f};
                    const float h = HOCH[std::clamp(int(w.sp[size_t(std::clamp(int(e.wert), 0, 3))].held), 0, 4)];
                    s(K::SchwungGross, .9f, h), s(K::Bereit, .7f, h), s(K::Rolle, .7f, .8f * h);
                } else if (e.nach.x < 1.5f) s(K::Klappern, .6f, 1.2f), s(K::Plopp, .5f, 1.2f);
                else s(K::Wucht, .5f, 1.2f);
                break;
            case EA::KnGraebt:  // hinein, kopfüber, Aufprall, heraus
                if (e.nach.x < .5f) s(K::Rolle, .8f, .7f), s(K::Plopp, .5f, .7f);
                else if (e.nach.x < 1.5f) s(K::Schwung, .7f, 1.4f);
                else if (e.nach.x < 2.5f) s(K::Rums, .6f, 1.2f);
                else s(K::Plopp, .9f, 1.1f), s(K::Stoss, .7f, 1.1f), s(K::Klappern, .4f, 1.4f);
                break;
            case EA::KnFaellt:
                s(K::Klappern, 1, .75f), s(K::Plopp, .6f, .7f);
                break;
            case EA::RiHieb:
                s(K::SchwungGross, .7f, e.wert > 1.5f ? .7f : 1.1f), s(e.wert > 1.5f ? K::Rums : K::Klonk, e.wert > 1.5f ? .9f : .4f, e.wert > 1.5f ? .9f : .7f);
                break;
            case EA::RiWache:
                s(K::Klonk, .7f, .5f), s(K::Knarren, .4f);
                break;
            case EA::RiKling:
                s(K::Block, e.nach.x > .5f ? .7f : .4f, 1.2f * z);
                break;
            case EA::RiStoss:
                s(K::Stoss, .9f, .7f), s(K::Klonk, .6f, .6f);
                break;
            case EA::RiWirft:
                s(K::SchwungGross, .8f, 1.2f * z);
                break;
            case EA::RiZurueck:
                s(K::Schwung, .6f, .8f);
                break;
            case EA::RiFaengt:
                s(K::Klonk, .5f, 1.4f * z);
                break;
            case EA::RiKopfAb:
                s(K::Plopp, 1, .6f), s(K::Kombi, .7f);
                break;
            case EA::RiKopf:
                s(K::Klonk, .8f, 1.1f * z), s(K::Plopp, .5f, 1.2f * z);
                break;
            case EA::RiStolpert:
                s(K::Klappern, .9f), s(K::Rums, .8f, .9f), ton::spiel(K::Kombi, .8f);
                break;
            case EA::RiSeil:
                s(K::Knarren, .8f, 1.3f), s(K::Schwung, .5f, 1.4f);
                break;
            case EA::RiSeilAb:
                s(K::SchwungGross, .8f, 1.4f), s(K::Frage, .7f, .7f);
                break;
            case EA::RiLeuchter:
                s(K::Rums, 1, .7f), s(K::Klappern, .9f, 1.2f), s(K::Klonk, .8f, .6f);
                break;
            case EA::RiPose:
                s(K::Klonk, .5f, 1.2f), s(K::Frage, .6f, 1.2f);
                break;
            case EA::RiRuft:
                s(K::Frage, .7f, .75f + .06f * e.wert);
                break;
            case EA::RiWirbelt:
                s(K::Wind, .8f, 1.3f), s(K::SchwungGross, .8f, .8f);
                break;
            case EA::GwSchuss:
                s(K::Schuss, e.nach.z > 0 ? .7f : .3f, (e.nach.z > 0 ? .75f : 1.15f) * z);
                break;
            case EA::GwTrifft:
                if (e.nach.x < .5f)
                    s(K::Pluff, .55f, 1.2f * z);
                else
                    s(K::Treffer, .5f, .8f * z);
                break;
            case EA::GwPlatzt:
                s(K::Haufen, .8f, .8f), s(K::Kichern, .5f);
                if (e.nach.x > .5f) ton::spiel(K::Kombi, .8f);
                break;
            case EA::GwWirft:
                s(K::Pust, .3f, 1.3f * z);
                break;
            case EA::GwHatschi:
                if (e.nach.x > .5f) s(K::Niesen, .9f, z);
                break;
            case EA::GwHeu:
                s(K::Rascheln, e.nach.x > 0 ? .5f : .9f, z);
                break;
            case EA::GwDurch:
            case EA::LoNochmal:
            case EA::MbNochmal:
                ton::spiel(K::Frage, .8f);
                break;
            case EA::GwNah:
            case EA::LoKnapp:
                ton::spiel(K::Tick, .9f), ton::spiel(K::Troete, .4f);
                break;
            case EA::GwGold:
                ton::spiel(K::Gefunden, .9f);
                break;
            case EA::GwGoldKommt:
                ton::spiel(K::Sternchen, .7f);
                break;
            case EA::GwRunde:
            case EA::LoRunde:
            case EA::MbRunde:
                ton::spiel(K::Kombi, .8f);
                break;
            case EA::GwFertig:
            case EA::LoFertig:
            case EA::MbFertig:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Glocke, .7f);
                break;
            case EA::GaNote: {  // jede Note ein Ton, zusammen wird es ein Lied. Passt zur Musik in a-Moll
                static const int LIED[] = {0, 3, 5, 7, 10, 7, 5, 3, 5, 7, 10, 12, 15, 12, 10, 7};
                const float h = std::pow(2.f, float(LIED[size_t(std::max(0.f, e.nach.x)) % 16] - 3) / 12);
                s(K::Klangstab, .75f, h), s(K::Klangstab, .25f, h * 2);
                break;
            }
            case EA::GaGlocke:
                ton::spiel(K::Glocke, 1), ton::spiel(K::Kombi, .5f);
                break;
            case EA::GaGlockeNeu:
                s(K::Sternchen, .5f);
                break;
            case EA::GaMutig:
                ton::spiel(K::Tick, .6f);
                break;
            case EA::GaKommt:
                s(K::Kichern, .5f, .7f + .15f * e.wert);
                break;
            case EA::GaWirr:
                s(K::Klonk, .6f, 1.2f * z), s(K::Pluff, .6f, z);
                break;
            case EA::GaPuff:
                s(K::Pluff, 1, z), s(K::Sternchen, .7f);
                break;
            case EA::GaErwischt:
                s(K::Kichern, .9f, .8f), ton::spiel(K::Frage, .5f);
                break;
            case EA::GaStrophe:
            case EA::GaRunde:
                ton::spiel(K::Kombi, .8f);
                break;
            case EA::GaGeschafft:
                ton::spiel(K::Gefunden, .9f), ton::spiel(K::Rascheln, .8f);
                break;
            case EA::GaFertig:
                ton::spiel(K::Kombi, .9f), ton::spiel(K::Glocke, .7f);
                break;
            case EA::LoRaus:  // am Klang zu erkennen: Kobold, Huhn oder Dicker
                if (int(e.nach.x) == 1)
                    s(K::Quak, .5f, 1.6f * z);
                else
                    s(K::Plopp, .7f, e.nach.x > 1.5f ? .6f : z);
                break;
            case EA::LoTreffer:
                s(K::Klonk, .7f, (e.nach.x > 1.5f ? .7f : 1.1f) * z), s(K::Pluff, .8f, z);
                if (e.nach.z > .5f) ton::spiel(K::Kombi, .7f);
                break;
            case EA::LoHalb:
                s(K::Klonk, .8f, .7f * z);
                break;
            case EA::LoHuhn:
                s(K::Quak, .9f, 1.5f), s(K::Rascheln, .7f), s(K::Quak, .7f, 1.8f);
                break;
            case EA::LoLeer:
                s(K::Staub, .4f, .8f * z);
                break;
            case EA::LoAetsch:
                s(K::Kichern, .45f, 1.1f * z);
                break;
            case EA::MbSchlag:
                s(K::Kick, e.nach.x > .5f ? .9f : .5f, e.nach.x > .5f ? 1 : 1.2f);
                break;
            case EA::MbPrallt:
                s(K::Plopp, .35f, .8f * z);
                break;
            case EA::MbStein:  // jeder Stein ohne Bodenberührung klingt höher
                s(K::KrugBricht, .5f, z), s(K::Klangstab, .7f, std::pow(2.f, std::min(12.f, 2 * e.nach.x) / 12));
                break;
            case EA::MbHart:
                s(K::Klonk, .7f, 1.2f * z);
                break;
            case EA::MbKugelFrei:
                ton::spiel(K::Gefunden, .9f);
                break;
            case EA::MbFaellt:
                s(K::Rutsch, .6f, .8f), s(K::Pluff, .6f);
                break;
            case EA::MbNeu:
                ton::spiel(K::Pfiff, .4f);
                break;
            case EA::KrTon: {  // d e f g
                static const int HALBTON[] = {2, 4, 5, 7};
                const float h = std::pow(2.f, float(HALBTON[std::clamp(int(e.wert), 0, 3)]) / 12);
                s(K::Klangstab, 1, h), s(K::Klangstab, .35f, h * 2);
                break;
            }
            case EA::KrKlonk:
                s(K::Klonk, .35f, .8f);
                break;
            case EA::KrFalsch:
                s(K::Klonk, .7f, .6f), ton::spiel(K::Frage, .7f);
                break;
            case EA::KrRichtig:
                ton::spiel(K::Kombi, .9f);
                break;
            case EA::KrDran:
                ton::spiel(K::Tick, .8f, 0, 1.3f);
                break;
            case EA::KrNochmal:
                ton::spiel(K::Frage, .5f);
                break;
            case EA::OgTritt:
                s(K::Klonk, .16f, 1.25f);
                break;
            case EA::OgTakt: {  // vier Schläge zählen ein, danach läuft die Trommel mit
                const int k = int(e.wert);
                if (k < 0)
                    ton::spiel(K::Fell, k < -4 ? .3f : .7f, 0, k == -4 ? 1.3f : 1.05f);
                else if (k % 2)
                    ton::spiel(K::Fell, .4f), ton::spiel(K::Schelle, .16f, .3f, 1.1f);
                else
                    ton::spiel(K::FellGross, .6f, 0, .9f);
                break;
            }
            case EA::OgTon: {  // g a h c d e f g
                static const int HALBTON[] = {-5, -3, -1, 0, 2, 4, 5, 7};
                const float h = std::pow(2.f, float(HALBTON[std::clamp(int(e.wert), 0, 7)]) / 12);
                s(K::Pfeife, e.nach.x < 0 ? .5f : 1.f, h);
                if (e.nach.x > .5f) s(K::Pfeife, .35f, h * 2);
                if (e.nach.x > 1.5f && e.nach.x < 2.5f) s(K::Pfeife, .7f, h * 1.26f), s(K::Pluff, .6f);
                if (e.nach.x >= 0) s(K::Puff, .3f, 1.2f);
                if (e.nach.z > 0 && int(e.nach.z) % 10 == 0) s(K::Bluete, .6f);
                break;
            }
            case EA::OgKlaut:
                s(K::Kichern, .7f), s(K::Geklaut, .5f);
                break;
            case EA::OgTeil:
                ton::spiel(e.nach.z > .5f ? K::Frage : K::Kombi, .8f);
                break;
            case EA::OgFinale:
                ton::spiel(K::Trommeln, .9f);
                break;
            case EA::OgFertig:
                for (float h : {.5f, 1.f, 1.26f, 1.5f, 2.f}) ton::spiel(K::Pfeife, .8f, 0, h);
                ton::spiel(K::Daheim, .8f);
                break;
            case EA::HofKarren:
                s(K::Knarren, .8f), ton::spiel(K::Pfiff, .5f);
                break;
            case EA::HofNimmt:
                s(K::Hopp, .7f);
                break;
            case EA::HofLegt:
                s(K::Klonk, .5f, .8f);
                break;
            case EA::HofVoll:
                s(K::Frage, .6f);
                break;
            case EA::HofBaut:
                s(K::Pfahl, .9f), s(K::Kombi, .7f, e.nach.z > 1 ? 1.26f : 1.f);
                break;
            case EA::HofSchuss:
                s(K::Schuss, .35f, 1.1f);
                break;
            case EA::HofPlatsch:
                s(K::Kling, .22f, 1.5f);
                break;
            case EA::HofBumm:
                s(K::Wucht, .55f, .9f), s(K::FellGross, .35f, .7f);
                break;
            case EA::HofFeuer:
                if (w.takt % 4 == 0) s(K::Fauchen, .14f, 1.3f);
                break;
            case EA::HofNoch:
                s(K::Glocke, .35f, .8f), s(K::Frage, .5f);
                break;
            case EA::HofLaeutet:
                ton::spiel(K::Glocke, .9f);
                break;
            case EA::HofKlonk:
                s(K::Klonk, .35f, 1.2f);
                break;
            case EA::HofKlaut:
                s(K::Geklaut, .8f), s(K::Kichern, .5f);
                break;
            case EA::HofFort:
                s(K::Kichern, .8f, .9f);
                break;
            case EA::HofHeim:
                s(K::Gerettet, .8f);
                break;
            case EA::HofGlocke:
                ton::spiel(K::Glocke, .5f, 0, 1.2f);
                break;
            case EA::HofLos:
                ton::spiel(K::Troete, .7f), ton::spiel(K::Los, .7f);
                break;
            case EA::HofDicker:
                s(K::Rums, .8f), s(K::Brummen, .6f);
                break;
            case EA::HofLeer:
                ton::spiel(K::Frage, .8f, 0, .8f);
                break;
            case EA::HofGeschafft:
                ton::spiel(K::Fest, .8f);
                break;
            case EA::AbSchuss:
                s(K::Schuss, .7f, laenge(e.nach) > 1.5f ? .8f : 1.2f);
                if (laenge(e.nach) > 1.5f) s(K::Wucht, .5f, 1.2f);
                break;
            case EA::AbVoll:
                s(K::Bimm, .5f, 1.5f);
                break;
            case EA::AbTrifft:  // wie Kegel: jeder klingt etwas höher
                s(K::Klappern, .6f, std::min(2.f, .9f + .12f * e.nach.x)), s(K::Klonk, .35f, std::min(2.f, .8f + .12f * e.nach.x));
                break;
            case EA::AbKlonk:
                s(K::Klonk, .6f, .7f);
                break;
            case EA::AbFass:
                s(K::Explosion, .7f, 1.1f), s(K::HolzBricht, .5f);
                break;
            case EA::AbStreich:
                ton::spiel(K::Kombi, .8f);
                break;
            case EA::AbStein:
                s(K::Knack, .8f), s(K::Kichern, .6f);
                break;
            case EA::AbHeim:
                s(K::Gerettet, .7f);
                break;
            case EA::AbFort:
                s(K::Kichern, .5f, .9f);
                break;
            case EA::AbTurm:
                ton::spiel(K::Rums, .8f), ton::spiel(K::Knarren, .8f, 0, .7f);
                break;
            case EA::AbSchloss:
                s(K::Glocke, .7f, e.nach.x < 1 ? 1.5f : 1.f), s(K::Klonk, .4f);
                break;
            case EA::AbZu:
                s(K::Klappern, .5f, .8f);
                break;
            case EA::AbEtage:
                ton::spiel(K::HolzBricht, 1.f, 0, .7f), ton::spiel(K::Donner, .6f), ton::spiel(K::Kombi, .8f);
                break;
            case EA::AbRammt:
                ton::spiel(K::Rums, 1.f), ton::spiel(K::HolzBricht, .6f, 0, .8f);
                break;
            case EA::AbLeer:
                ton::spiel(K::Frage, .8f, 0, .8f);
                break;
            case EA::AbTeil:
                ton::spiel(K::Fest, .8f);
                break;
            case EA::SkFaellt:
                s(K::Blase, .8f), s(K::Rutsch, .5f, 1.2f);
                break;
            case EA::SkZurueck:
                s(K::Plopp, .9f, 1.1f);
                break;
            case EA::SkAlle:
                ton::spiel(K::Frage, .8f), ton::spiel(K::Rums, .6f, .7f);
                break;
            case EA::SkWache:
                s(K::Klonk, .8f, 1.2f), s(K::Rums, .5f, 1.2f), s(K::Pluff, .5f);
                break;
            case EA::SkBalken:
                ton::spiel(K::Klonk, .5f, 1.4f);
                break;
            case EA::SkBumm:
                s(K::Klonk, .9f, .8f), s(K::Pluff, .6f);
                break;
            case EA::SkAlleDrueber:
                ton::spiel(K::Sternchen, .7f, 1.1f);
                break;
            case EA::SkRums:
                s(K::Rums, e.wert > .5f ? 1.f : .5f, e.wert > .5f ? .75f : 1.f);
                if (e.wert > .5f) s(K::KrugBricht, .8f, .5f);
                break;
            case EA::SkPlatt:
                s(K::Pfft, .7f, 1.1f), s(K::Kichern, .5f, z + .2f);
                break;
            case EA::SkNote: {  // eine Tonleiter, die mit jeder Note weiterläuft
                static const int LEITER[8] = {0, 2, 4, 7, 9, 12, 14, 16};
                ton::spiel(K::Klangstab, .8f, std::pow(2.f, float(LEITER[(int(e.wert) - 1) % 8]) / 12));
                break;
            }
            case EA::SkZiel:
                ton::spiel(K::Kombi, .8f);
                break;
            case EA::SkKegel:
                s(K::Klappern, .7f, .8f + .05f * std::min(e.wert, 10.f)), s(K::Klonk, .6f, .8f + .06f * std::min(e.wert, 10.f));
                break;
            case EA::SkPlatzt:
                ton::spiel(K::Rums, 1, .6f), ton::spiel(K::KrugBricht, 1, .5f), ton::spiel(K::Kombi, .8f);
                break;
            case EA::WuFang:  // jedes Würmchen im Schweif klingt ein bisschen höher
                s(K::Sternchen, .6f, .8f * std::pow(1.12f, std::min(e.nach.x, 7.f)));
                break;
            case EA::WuLampe:
                s(K::Klangstab, .7f, std::pow(2.f, float(int(e.wert) * 2 - 2) / 12));
                break;
            case EA::WuFalter:
                s(K::Puff, .4f, 1.3f);
                break;
            case EA::WuKlau:
                s(K::Geklaut, 1.2f);
                break;
            case EA::WuKlaps:
                s(K::Pluff, .8f), s(K::Treffer, .5f, z);
                break;
            case EA::WuKnapp:
                ton::spiel(K::Tick, .9f);
                break;
            case EA::WuNochmal:
                ton::spiel(K::Frage, .8f);
                break;
            case EA::WuFertig:
                ton::spiel(K::Kombi, .9f);
                break;
            case EA::GsNochmal:
                ton::spiel(K::Frage, .8f);
                break;
            case EA::KetteSaust:
                s(K::SchwungGross, e.wert == 2 ? 1.f : .35f + .35f * std::min(1.f, e.wert), e.wert == 2 ? .7f : .8f + .25f * std::min(1.f, e.wert));
                if (e.wert == 2) s(K::Kette, .8f, .7f);
                break;
            case EA::MeisterWaffe:
                s(K::Wechsel, 1), s(K::Klonk, .5f, 1.4f);
                break;
            case EA::MeisterStuermt:
                s(K::SchwungGross, .9f, 1.2f);
                break;
            case EA::ErdRiss:
                s(K::Donner, .7f, .8f), s(K::Knirsch, 1, .7f), s(K::Rums, 1, .7f);
                break;
            case EA::BumerangWirft:
                s(K::Schwung, 1, .8f);
                break;
            case EA::BumerangFang:
                s(K::Platte, .6f, 1.2f);
                break;
            case EA::BumerangZurueck:
                s(K::PerfekterBlock, .9f), s(K::SchwungGross, .8f, 1.3f);
                break;
            // Spaß-Level: jede Kette klettert die Tonleiter hoch
            case EA::JuLos: s(K::Troete, .8f); break;
            case EA::JuPunkt: {
                static const int LEITER[8] = {0, 2, 4, 7, 9, 12, 14, 16};
                s(K::Sternchen, .34f, std::pow(1.0595f, float(LEITER[std::min(7, w.jux.kette / 3)])));
                break;
            }
            case EA::JuStern: s(K::Fest, .8f, 1.1f); break;
            case EA::JuRiese: s(K::Pfiff, .9f, .7f); break;
            case EA::JuPlumps: s(K::Rums, 1, .8f), s(K::Wucht, .8f, .7f); break;
            case EA::JuRieseTreffer:
                if (e.nach.z == JU_KRUEGE) s(K::Klonk, .8f, 1.3f - .5f * e.nach.x), s(K::KrugBricht, .3f, .8f);
                if (e.nach.z == JU_HUEPFEN) s(K::Trommel, .8f, z), s(K::Rascheln, .5f, 1.3f);
                break;
            case EA::JuFertig:
                s(K::Sieg, .9f);
                if (e.wert == JU_KRUEGE) s(K::KrugBricht, 1, .7f), s(K::Splittern, .8f, .8f), s(K::Kichern, .7f, .8f);
                if (e.wert == JU_TORTEN) s(K::Quak, 1, .45f), s(K::Brummen, 1, .8f);
                if (e.wert == JU_HUEPFEN) s(K::Bluete, 1), s(K::Puff, .9f, .8f);
                break;
            case EA::JuMuster:
                if (e.wert > 1) s(K::Pfiff, .6f, 1.2f);
                break;
            case EA::JuBricht:
                s(K::KrugBricht, .75f, (e.nach.x == 1 ? 1.35f : 1) * z);
                if (e.nach.x == 1) s(K::Stueck, .7f);
                if (e.nach.x == 2) s(K::Explosion, .7f, 1.4f);
                if (e.nach.x == 3) s(K::Kichern, .7f), s(K::HolzBricht, .7f);
                break;
            case EA::JuLandet: s(K::Klonk, .22f, 1.4f * z); break;
            case EA::JuWirft: s(K::Schwung, e.nach.x > 0 ? .9f : .5f, e.nach.x > 0 ? .75f : 1.2f * z); break;
            case EA::JuSahne: s(K::Platsch, .7f, 1.15f * z), s(K::Kichern, .3f, 1.1f * z); break;
            case EA::JuHeldSahne: s(K::Platsch, .8f, z), s(K::Mampf, .7f); break;
            case EA::JuMampf: s(K::Mampf, .9f, .8f); break;
            case EA::JuBauch: s(K::Plopp, .8f, .6f); break;
            case EA::JuPling: s(K::Glocke, .5f, 1.6f); break;
            case EA::JuPlatsch: s(K::Pluff, e.nach.x > 0 ? 1.f : .4f, e.nach.x > 0 ? .8f : z); break;
            case EA::JuBums: s(K::Klonk, .8f, 1.2f), s(K::Schwindel, .5f, 1.2f); break;
            case EA::JuTritt: s(K::SchwungGross, .5f, 1.3f * z); break;
            case EA::JuHopst: s(K::Hopp, .4f + .15f * e.nach.x, .85f + .2f * e.nach.x); break;
            case EA::JuFedert: s(K::Plopp, .3f, .55f + .06f * e.nach.x); break;
            case EA::JuPeng: s(K::Puff, .8f, e.nach.x == 1 ? 1.4f : 1.1f * z), s(K::Knack, .7f, 1.2f * z); break;
            case EA::JuVersuch: s(K::Gerettet, .9f); break;
            case EA::KlGlanz: s(K::Schelle, 1, .8f), s(K::Bereit, .9f, .7f); break;
            case EA::KlMatt: s(e.wert >= 0 ? K::PerfekterBlock : K::Pfft, .9f); break;
            case EA::KlTorte: s(K::Pfiff, .7f, 1.1f); break;
            case EA::KlLiegt: s(K::Pluff, .6f); break;
            case EA::KlNimmt: s(K::Gewaehlt, .7f, 1.2f); break;
            case EA::KlWirft: s(K::SchwungGross, .7f, 1.1f); break;
            case EA::KlPlatsch: s(K::Platsch, 1, .8f), s(K::Pluff, .8f, .8f); break;
            case EA::KlSprung: s(K::Hopp, 1, .55f), s(K::SchwungGross, .7f, .7f); break;
            case EA::KlLandet: s(K::Rums, 1, .75f), s(K::Donner, .5f); break;
            case EA::KlRegen: s(K::Klangstab, .9f, 1.2f), s(K::Schelle, .8f, 1.3f); break;
            case EA::BumerangBonk:
                s(K::Klonk, 1, 1.1f), s(K::Kombi, .8f);
                break;
            case EA::YetiRollt:
                s(K::Rums, .6f, 1.3f), s(K::Knirsch, 1, .8f);
                break;
            case EA::YetiSchmilzt:
                s(K::Fauchen, .9f, .8f), s(K::Tauen, 1), s(K::Kombi, .9f);
                break;
            case EA::YetiFeuer:
                s(K::Brand, .5f, .9f);
                break;
            case EA::YetiAus:
                s(K::Pfft, .8f);
                break;
            case EA::YetiBrummt:
                s(K::Brummen, 1, .7f), s(K::Sturm, .5f, 1.4f);
                break;
            case EA::YetiPatscht:
                s(K::Rums, e.wert > 1.5f ? 1.f : .7f, e.wert > 1.5f ? .8f : 1.1f), s(K::Pluff, .8f, .8f);
                break;
            case EA::YetiStampft:
                s(K::Rums, .9f, .7f), s(K::Donner, .3f + .1f * std::min(e.wert, 4.f), .8f);
                break;
            case EA::YetiZapfen:
                s(K::Splittern, 1, .7f), s(K::Rums, .9f, .9f);
                break;
            case EA::YetiLawine:
                s(K::Donner, 1, .6f), s(K::Sturm, .9f, .7f);
                break;
            case EA::KrakeDa:
                s(K::Blubber, 1, .6f), s(K::Brummen, 1, .7f), s(K::Platsch, .9f, .7f);
                break;
            case EA::KrakeHolt:
                s(e.wert > 0 ? K::Schwindel : K::Brummen, .5f, e.wert > 0 ? .8f : 1.1f);
                break;
            case EA::KrakeKlatscht:
                s(K::Rums, .9f, 1.1f), s(K::Platsch, .8f, .8f);
                break;
            case EA::KrakeZieht:
                s(K::Klonk, .5f, .8f);
                break;
            case EA::KrakeHaelt:
                s(K::Fest, 1, .9f);
                break;
            case EA::KrakeMaul:
                s(K::Plopp, 1, .6f), s(K::Kombi, .9f), s(K::Blubber, .8f, 1.3f);
                break;
            case EA::KrakeSchnapp:
                s(K::Puff, .7f, .8f);
                break;
            case EA::KrakeHappen:
                s(K::Plopp, 1, .8f), s(K::Stueck, .9f, 1.f);
                break;
            case EA::KrakeZu:
                s(K::Puff, .8f, 1.2f);
                break;
            case EA::KrakeKitzel:
                s(K::Blubber, .7f, 1.6f * z);
                break;
            case EA::KrakeSpuckt:
                s(K::Puff, .9f, .7f), s(K::Platsch, .5f, 1.4f);
                break;
            case EA::KrakeLuft:
                s(K::SchwungGross, .9f, .5f);
                break;
            case EA::KrakeNiest:
                s(K::Niesen, 1, .7f), s(K::Rums, .7f, .8f), s(K::Kombi, .9f);
                break;
            case EA::KrakeFrei:
                s(K::Gefunden, 1);
                break;
            case EA::EuleDreht:
                s(K::Eule, 1, 1);
                break;
            case EA::EuleSchaut:
                s(K::Eule, .5f, .8f), ton::spiel(K::Anvisiert, .7f, 0, .7f);
                break;
            case EA::EuleFinte:
                s(K::Geholt, .8f, 1.3f);
                break;
            case EA::EuleWeg:
                s(K::Rascheln, .4f, 1.3f);
                break;
            case EA::BuschNascht:
                s(K::Mampf, .9f, int(e.wert) >= HP_TORTE ? .8f : 1.1f);
                if (int(e.wert) >= HP_TORTE) s(K::Kombi, .6f);
                break;
            case EA::WaechterStutzt:
                s(K::Frage, .7f, .8f);
                break;
            case EA::BuschRuft: {
                static const K TIER[HELDEN] = {K::Muh, K::Quak, K::Miau, K::Maeh, K::Wuff};
                s(TIER[size_t(w.sp[size_t(e.wert)].held)], 1);
                break;
            }
            case EA::EuleGlaubt:
                s(K::Eule, .7f, 1.4f), s(K::Kichern, .9f), ton::spiel(K::Richtig, .7f);
                break;
            case EA::BuschNiest:
                ton::spiel(K::Niesen, 1), ton::spiel(K::Niesen, .8f, .3f, 1.4f), s(K::Rums, .7f, 1.2f), s(K::Rascheln, 1, .7f);
                break;
            case EA::BuschErwischt:
                s(K::Eule, 1, 1.5f), s(K::Rascheln, 1, .8f), ton::spiel(K::Geklaut, .8f);
                break;
            case EA::KroneKullert:
                s(K::Krone, 1, 1.2f), s(K::Klonk, .8f, 1.3f);
                break;
            case EA::KroneHat:
                s(K::Krone, 1, 1.f), s(K::Kombi, .7f);
                break;
            case EA::KroneWurf:
                s(K::SchwungGross, .6f, 1.4f);
                break;
            case EA::KroneWeg:
                s(K::Plopp, 1, .8f), s(K::Krone, .8f, .8f);
                break;
            case EA::KroneBonk:
                s(K::Rums, 1, .8f), s(K::Klonk, 1, .6f), s(K::Plopp, .8f, .6f);
                if (e.wert < 1) s(K::Gefunden, .9f);
                break;
            case EA::TauDa:
                s(K::SchwungGross, 1, .6f), s(K::Rums, .7f, .8f);
                break;
            case EA::TauPackt:
                s(K::Klonk, .6f, 1.1f * z);
                break;
            case EA::TauStemmt:
                s(K::Donner, .6f, .7f);
                break;
            case EA::TauSchnauft:
                s(K::Eule, .8f, .6f), s(K::Anvisiert, .8f, 1.2f);
                break;
            case EA::TauRuck:
                s(K::Klonk, e.nach.x > 0 ? .4f : .7f, (e.nach.x > 0 ? 1.f : .8f) * z);
                if (e.nach.x <= 0) s(K::SchwungGross, .5f, 1.1f * z);
                break;
            case EA::TauGemeinsam:
                s(K::Kombi, .9f), s(K::Trommel, .7f, 1.2f);
                break;
            case EA::TauRutscht:
                s(K::Plopp, .9f, .7f);
                break;
            case EA::TauGewonnen:
                s(K::Rums, 1, .6f), s(K::Gefunden, .9f);
                break;
            case EA::TauVerloren:
                s(K::SchwungGross, 1, .7f), s(K::Leer, .8f, .7f);
                break;
            case EA::BrueckeLiegt:
                s(K::Rums, .7f, 1.3f), s(K::Platsch, .8f, 1.1f), s(K::Klonk, .8f, .8f * z);
                break;
            case EA::BrueckeFang:
                s(K::Plopp, 1, 1.2f), s(K::Block, .5f, 1.3f);
                break;
            case EA::BrueckePlatsch:
                s(K::Platsch, .9f, .9f);
                break;
            case EA::BrueckeFertig:
                s(K::Kombi, 1), s(K::Gefunden, 1);
                if (e.wert > 2) s(K::Rums, 1, .7f), s(K::Platsch, 1, .6f);
                break;
            case EA::BrueckeRollt:
                s(K::Rums, .45f, .7f * z);
                break;
            case EA::BrueckeBald:
                ton::spiel(K::Platsch, .8f, 0, .5f), ton::spiel(K::Anvisiert, .7f, 0, .7f);
                break;
            case EA::BrueckeFlut:
                s(K::Platsch, 1, .45f), s(K::SchwungGross, 1, .5f), s(K::Rums, .7f, .6f);
                break;
            case EA::FroschDa:
                s(K::Platsch, .7f, 1.3f), s(K::Quak, 1, z);
                break;
            case EA::FroschWeg:
                s(K::Quak, .8f, 1.25f), s(K::Platsch, .6f, 1.4f);
                break;
            case EA::BuschFertig:
                s(K::Kombi, 1), s(K::Rascheln, 1);
                break;
            case EA::RittAus:
                s(K::Geklaut, 1, .8f);
                break;
            case EA::SteinDa:
                s(K::Klonk, .7f, .75f * z);
                break;
            case EA::SteinLiegt:
                s(K::Klonk, .9f, .6f), s(K::Fest, .7f, .9f);
                break;
            case EA::SteinWurf:
                s(K::Schwung, .8f, .8f);
                break;
            case EA::KatapultSpannt:
                s(K::Knarren, .9f, 1.25f);
                break;
            case EA::KatapultSchuss:
                s(K::SchwungGross, 1, .8f), s(K::Kick, 1, .65f);
                break;
            case EA::SteinTrifft:
                s(K::Rums, e.nach.x > 2 ? 1.f : .6f, (e.nach.x > 2 ? .85f : 1.2f) * z);
                if (e.wert > 0 && e.nach.x > 2) s(K::Kombi, .7f, .95f + .12f * std::min(3.f, e.wert));
                break;
            case EA::WagenRammt:
                s(K::TorSchlag, 1, .8f * z);
                break;
            case EA::WagenBricht:
                s(K::TorBricht, .7f, 1.3f * z), s(K::Haufen, 1, .85f);
                break;
            case EA::SeilZug:
                s(K::Knarren, .9f, .8f), s(K::Glocke, .7f, 1.2f);
                break;
            case EA::InsHeu:
                s(K::Rascheln, 1, .7f), s(K::Rums, 1, .8f);
                break;
            case EA::AusHeu:
                s(K::Niesen, 1, .7f);
                break;
            case EA::BergTreffer:
                s(K::Haufen, .7f, (1.15f - .3f * e.wert) * z);  // je kleiner der Berg, desto höher
                break;
            case EA::BergPlatt:
                s(K::Haufen, 1, .7f), s(K::Rums, .9f, .8f);
                break;
            case EA::RieseDa:
                ton::spiel(K::Brummen, 1, 0, .85f);
                break;
            case EA::RiesePlumpst:
                s(K::Rums, 1, .7f), s(K::Schwindel, .9f);
                break;
            case EA::RobbeAnsage:
                s(K::Robbe, .9f, z);
                break;
            case EA::RobbeLos:
                s(K::Rutsch, 1, 1);
                break;
            case EA::RobbePrallt:
                s(K::Plopp, .6f, 1.1f * z);
                break;
            case EA::RobbeBumm:
                s(K::Klonk, 1, .8f), s(K::Splittern, .5f, 1.3f), s(K::Robbe, .7f, .7f);
                break;
            case EA::WichtHoch:
                s(K::Plopp, .8f, .9f + .2f * std::min(3.f, e.wert));
                break;
            case EA::WichtPurzelt:
                s(K::Pluff, .8f, 1.3f), s(K::Kombi, .6f, 1.1f);
                break;
            case EA::Schneeball:
                s(K::Schwung, .7f, 1.2f * z);
                break;
            case EA::Plumps:
                s(K::Pluff, 1, 1), s(K::Stueck, .8f, 1.1f);
                break;
            case EA::SchlTorJa:
                s(K::Schelle, 1, 1);
                if (e.wert > 0) s(K::Kombi, .9f);
                break;
            case EA::SchlTorNein:
                s(K::Leer, .5f, 1);
                break;
            case EA::SchlHuepft:
                s(e.nach.x > 0 ? K::SchwungGross : K::Schwung, .8f, 1.3f * z);
                break;
            case EA::SchlLandet:
                s(K::Pluff, .5f, 1.4f * z);
                break;
            case EA::SchlRumst:
                s(K::Rums, .8f, 1.2f), s(K::Pluff, .8f, 1);
                break;
            case EA::SchlRast:
                s(K::Rolle, .7f, 1.5f), s(K::Pluff, .4f, 1.6f);
                break;
            case EA::SchlRobbe:
                s(K::Robbe, 1, 1.2f), s(K::Kick, .8f);
                break;
            case EA::SchlKugel:
                s(K::Pluff, 1, .7f), s(K::Geklaut, .7f);
                break;
            case EA::SchlRaus:
                s(K::Plopp, 1, .8f), s(K::Kombi, .6f);
                break;
            case EA::SchlBald:
                ton::spiel(K::Donner, .8f, 0, .7f), ton::spiel(K::Anvisiert, .7f, 0, .7f);
                break;
            case EA::SchlAlle:
                s(K::Pluff, 1, .5f), s(K::Rums, 1, .6f);
                break;
            case EA::SchlPlatzt:
                s(K::Explosion, .8f, .8f), s(K::Pluff, 1, .6f), s(K::Gefunden, 1);
                break;
            case EA::LichtHat:
                s(e.nach.x > 0 ? K::Plopp : K::Laterne, .8f, 1.25f);
                break;
            case EA::LichtWurf:
                s(K::Schwung, .9f, 1.2f), s(K::Pust, .5f, 1.4f);
                break;
            case EA::LichtFaellt:
                s(K::Plopp, .8f, .7f), s(K::Pfft, .5f, 1.4f);
                break;
            case EA::LichtStoss:
                s(K::Fauchen, 1, z);
                break;
            case EA::LichtSchwach:
                s(K::Leer, .8f, 1.3f);
                break;
            case EA::LichtAus:
                s(K::Pfft, 1);
                if (e.wert < 0) s(K::Leer, .8f, .7f);
                break;
            case EA::SchaleAn:
                s(K::Laterne, 1, e.wert > 0 ? .84f : 1.f), s(K::Fauchen, e.wert > 0 ? .8f : .45f, 1.2f);
                if (e.wert > 0) s(K::Kombi, .9f), s(K::Tauen, 1);
                break;
            case EA::WindKommt:
                ton::spiel(K::Sog, .8f, 0, .7f);
                break;
            case EA::WindWeht:
                ton::spiel(K::Sturm, 1, 0, z);
                break;
            case EA::WindAus:
                break;
            case EA::EisWeg:
                s(K::Splittern, .9f, .8f);
                break;
            case EA::LichtPust:
                s(K::Pust, .8f, 1 + .5f * w.licht.glut);
                break;
            case EA::LichtFertig:
                s(K::Fauchen, 1, .7f), s(K::Gefunden, 1), s(K::Rums, .5f, .8f);
                break;
            case EA::Gloeckchen:
                s(K::Schelle, 1, 1 + .06f * ((int(e.wert) - 1) % 5));
                break;
            case EA::RollSchiebt:
                s(K::Knirsch, .8f, 1.2f - .2f * std::min(2.f, e.wert));
                break;
            case EA::RollHappen:
                s(K::Plopp, .9f, z + .04f * float(w.roll.gefangen % 6)), s(K::Pluff, .5f, 1.4f);
                break;
            case EA::RollKlein:
                s(K::Klonk, .8f, .8f), s(K::Kichern, 1, z);
                break;
            case EA::RollBricht:
                s(K::Explosion, 1, .8f - .1f * e.wert), s(K::Pluff, 1, .6f), s(K::Gefunden, .9f);
                break;
            case EA::RollRumst:
                s(K::Pluff, .9f, 1.2f), s(K::Klonk, .5f, .9f);
                break;
            case EA::RollHeld:
                s(K::Pluff, 1, .8f), s(K::Geklaut, .6f);
                break;
            case EA::RollRaus:
                s(K::Plopp, 1, .8f);
                break;
            case EA::RollPasst:
                s(K::Kombi, 1);
                break;
            case EA::RollSonne:
                s(K::Anvisiert, .8f, .8f), s(K::Tauen, .9f);
                break;
            case EA::RollWeg:
                s(K::Platsch, 1, .9f), s(K::Leer, .7f, .8f);
                break;
            case EA::RollDanke:
                s(K::Stueck, .7f, 1.2f);
                break;
            case EA::RollNeu:
                if (w.takt > 5) s(K::Pluff, .6f, 1.3f);
                break;
            case EA::RollTurm:
                s(K::Rums, 1, .8f), s(K::Pluff, 1, .7f), s(K::Kombi, .9f);
                break;
            case EA::SbTeilt:
                s(K::Kombi, .8f, 1.1f);
                break;
            case EA::SbWurf:
                s(K::Schwung, e.nach.x > 0 ? 1.f : .7f, e.nach.x > 0 ? .75f : z + .1f);
                break;
            case EA::SbVoll:
                s(K::Anvisiert, .7f, 1.3f);
                break;
            case EA::SbPaff:
                s(e.wert == 2 ? K::Klonk : K::Pluff, e.wert == 0 ? .5f : .8f, z + (e.wert == 3 ? .2f : 0));
                if (e.wert == 4) s(K::Leer, .7f);
                break;
            case EA::SbWicht:
                s(K::Pluff, .8f, 1.1f), s(K::Kichern, .9f, z);
                break;
            case EA::SbScheibe:
                s(K::Klonk, .9f, 1.1f), s(K::Schelle, 1, .9f + .1f * e.wert);
                break;
            case EA::SbLeuchtet:
                s(K::Klonk, .8f, 1.2f), s(K::Schelle, 1, 1.3f);
                break;
            case EA::SbZusammen:
                s(K::Schelle, 1, 1.2f), s(K::Kombi, 1);
                break;
            case EA::SbTor:
                s(K::Rums, .9f, .8f), s(K::Splittern, .8f, .8f), s(K::Gefunden, .8f);
                break;
            case EA::SbSchicht:
                s(K::Pluff, 1, 1.f + .1f * e.nach.x);
                break;
            case EA::SbMann:
                s(K::Pluff, 1, .6f), s(K::Geklaut, .6f, .9f);
                break;
            case EA::SbFrei:
                s(K::Splittern, .8f, 1.2f), s(K::Plopp, 1, .9f);
                break;
            case EA::SbAlle:
                s(K::Leer, .8f, .8f);
                break;
            case EA::SbFlocke:
                s(K::Schelle, 1, 1 + .06f * ((int(e.wert) - 1) % 5));
                break;
            case EA::SbGeschafft:
                s(K::Kombi, 1), s(K::Gefunden, .9f, .9f);
                break;
            case EA::TurmKippt:
                s(K::Rums, 1, .9f), s(K::Pluff, .9f, .8f);
                break;
            case EA::TurmTanz:
                s(K::Troete, 1);
                break;
            case EA::TurmTeilt:
                s(K::Kichern, 1, .9f), s(K::Pluff, .9f, .9f);
                break;
            case EA::Halt:
                if (int(e.wert) == int(KH::Staub) || int(e.wert) == int(KH::Allein)) s(K::Anvisiert, .7f, .6f);
                break;
        }
    }
}
void tonTakt(const Welt& w, float mitteX) {
    if (w.bossKampf() && w.boss.z == BZ::Wanken && w.boss.t == 1) ton::spiel(K::Schwindel);
    static int offen = 0;  // geht am Boss etwas Neues auf, klingelt es leise
    int jetzt = 0;
    if (w.hatZiel() || w.eigenerBoss())
        for (auto& o : w.zielOrte()) jetzt += o.jetzt;
    if (jetzt > offen) ton::spiel(K::Bereit, .45f, 0, 1.3f);
    offen = jetzt;
    if (w.bossKampf() && w.boss.art == BA::Anklopfer && w.boss.z == BZ::Auftritt && w.boss.t > 56 && w.boss.t % 15 == 0)
        ton::spiel(K::Eimer, .8f, .3f);  // klopft sich auf den eigenen Eimer
    if (w.steinkugel.da && !w.steinkugel.platzt && w.wellenPause <= 0 && laenge(w.steinkugel.v) > .8f && w.takt % 22 == 0)  // sie rumpelt
        ton::spiel(K::Knirsch, std::min(.6f, .2f + .08f * laenge(w.steinkugel.v)), 0, .55f + .03f * laenge(w.steinkugel.v));
    if (w.roll.da && !w.roll.weg && w.wellenPause <= 0 && laenge(w.roll.v) > .8f && w.takt % 18 == 0)  // sie knirscht
        ton::spiel(K::Knirsch, .3f + .12f * w.roll.r, std::clamp((w.roll.pos.x - mitteX) / 14, -1.f, 1.f),
                   1.35f - .25f * w.roll.r);
    if (w.pjLaeuft() && w.jagd.tempo > 2) {  // Hufgetrappel: tacka-dam, tacka-dam. Im Vollgalopp dichter und kräftiger
        bool voll = false;
        for (auto& r : w.jagd.r) voll |= r.voll > 0;
        const int je = voll ? 4 : 5, h = w.takt % (voll ? 18 : 24);
        if (h % je == 0 && h <= 2 * je) ton::spiel(K::Tapp, (voll ? .42f : .28f) + .012f * w.jagd.tempo, h ? .15f : -.15f, h == 2 * je ? .62f : .8f);
    }
    if (w.pjLaeuft() && w.jagd.z && w.jagd.z < 3 && w.takt % 24 % 6 == 2 && w.takt % 24 < 15)  // der Knochengaul klappert
        ton::spiel(K::Klonk, .12f, std::clamp((w.pjRitter().x - mitteX) / 14, -1.f, 1.f), 1.9f);
    if (w.yeti.rollt && w.bossKampf() && w.takt % 16 == 0)
        ton::spiel(K::Knirsch, .5f + .4f * w.yeti.masse,
                   std::clamp((w.ge[size_t(w.boss.vorn())].pos.x - mitteX) / 14, -1.f, 1.f), 1.1f - .3f * w.yeti.masse);
    if (w.spiel.art == SA::Glocken && w.glocken.pause == 0 && !w.glocken.fertig && w.glocken.t > 0 &&
        w.glocken.t < w.glocken.lang * w.glocken.schlag) {  // Schlittenschellen zwischen den Schlägen
        const auto& l = w.glocken;
        if (int((l.t - 1) / l.schlag + .5f) != int(l.t / l.schlag + .5f)) ton::spiel(K::Schelle, .1f, -.3f, 1.35f);
    }
    if (w.psLaeuft() && w.wellenPause <= 0) {  // Er schnarcht laut, dann leiser, dann gar nicht mehr: So hört man, wann es kippt
        const auto& q = w.pst;
        if (q.fertig ? q.fertig % 80 == 30 : q.z == PS_SCHNARCHT && q.zt % 74 == 3 && q.dauer - q.zt > 30) ton::spiel(K::Schnarch, .9f, .1f);
        else if (!q.fertig && q.z == PS_GLEICH && q.zt == 2) ton::spiel(K::Schnarch, .35f, .1f, 1.2f);
    } else if (w.plan.schafe && w.kampf < 0 && !w.gewonnen && w.takt % 150 == 20 && !w.zwei.empty() && std::fabs(w.plan.zwei[0].ort.x - mitteX) < 22) ton::spiel(K::Schnarch, .5f, std::clamp((w.plan.zwei[0].ort.x - mitteX) / 14, -1.f, 1.f), 1.05f);
    if (w.turm.laeuft && w.takt % 25 == 0) ton::spiel(K::Trommel, .5f, 0, w.takt % 50 ? 1.2f : 1.f);  // Polonaise
    if (w.bossKampf() && w.boss.art == BA::Wichtelturm && w.boss.z == BZ::Auftritt && w.boss.t % 9 == 6)
        ton::spiel(K::Plopp, .7f, 0, .8f + w.boss.t * .006f);
    // Je mehr Gegner, desto mehr Bläser und Trommeln. Bosse drehen ab der zweiten Phase auf
    const int n = w.gegnerzahl();
    const bool kampf = !w.gewonnen && (w.level ? w.kampf >= 0 || n > 0 : w.wellenPause <= 0 || n > 0);
    bool kraft = false;
    for (auto& p : w.sp) kraft |= p.aktiv && p.kraft != Kr::Keine;
    ton::superkraft((kraft || (w.spiel.art >= SA::Talfahrt && w.spiel.art != SA::Busch && w.spiel.art != SA::Licht &&
                               w.wellenPause <= 0)) &&
                    !w.gewonnen);
    ton::kampf(kampf && w.spiel.art != SA::Busch, w.bossKampf()                       ? .45f + .4f * w.boss.phase
                                                  : w.spiel.art == SA::Licht && n < 5 ? .3f + .2f * w.licht.nr
                                                                                      : (n - 2) / 5.f);
    if (w.level && w.kampf < 0 && !w.gewonnen && w.takt % 170 == 0) {  // wer sich verlaufen hat, ruft
        const Ding* wer = w.fehlender();                               // am Ende hört man den Nächsten überall
        float nah = wer ? 1e9f : 30.f;
        for (auto& d : w.dinge)
            if (d.art == DA::Bewohner && !d.fertig)
                for (auto& p : w.sp)
                    if (p.aktiv && laenge(p.pos - d.pos) < nah) nah = laenge(p.pos - d.pos), wer = &d;
        if (wer)
            ton::spiel(K::Ruf, std::clamp(1.1f - nah / 40, .4f, .9f),
                       std::clamp((wer->pos.x - mitteX) / 14, -1.f, 1.f));
    }
    // Truhe und Blase: es tickt immer höher, bis es so weit ist
    if (w.takt % 7 == 0) {
        for (auto& p : w.sp)
            if (p.aktiv && p.hilfe > 0) ton::spiel(K::Tick, .9f, (p.pos.x - mitteX) / 14, .8f + p.rettung);
        for (auto& d : w.dinge)
            if (!d.fertig && d.auf > 0 && d.auf < 1) ton::spiel(K::Tick, .9f, (d.pos.x - mitteX) / 14, .8f + d.auf);
    }
    // Die Klangkiste summt das Lichtental-Motiv. Je näher, desto lauter, und die Musik nimmt sich zurück.
    float nah = 0, x = 0;
    if (w.level && w.kampf < 0)
        for (auto& d : w.dinge)
            if (d.art == DA::Klangkiste && !d.fertig)
                for (auto& p : w.sp)
                    if (p.aktiv && !p.computer) {
                        float n = std::clamp(1.15f - laenge(p.pos - d.pos) / 17, 0.f, 1.f);
                        if (n > nah) nah = n, x = (d.pos.x - mitteX) / 14;
                    }
    const float M[4] = {2, 2.5198f, 2.9966f, 4};
    if (nah > 0 && w.takt % 24 == 0 && w.takt / 24 % 7 < 4)
        ton::spiel(K::Platte, .75f * nah * nah + .06f, x, M[w.takt / 24 % 7]);
    ton::leiser(w.gewonnen || w.wahlZeit ? .4f : 1 - .75f * nah);
}
void tonSeite(const std::string& klang) {
    ton::kampf(false);
    ton::leiser(1);
    ton::spiel(K::Blatt);
    if (klang == "uhr" || klang == "froh") ton::musik(ton::M::Schlaflied);
    if (klang == "still") ton::musik(ton::M::Aus, true);
    if (klang == "niesen" || klang == "los") ton::musik(ton::M::Aus);
    if (klang == "klappern") ton::musik(ton::M::Aus), ton::spiel(K::Klappern, .9f, .5f);
    if (klang == "glocke") ton::spiel(K::Glocke, .9f);
    if (klang == "klopfen") ton::musik(ton::M::Aus), ton::spiel(K::TorSchlag, 1, 0, .72f), ton::spiel(K::Rums, .8f);
    if (klang == "trommel") ton::musik(ton::M::Aus), ton::spiel(K::Trommel);
    if (klang == "schreck") ton::musik(ton::M::Aus), ton::spiel(K::Brummen, 1, 0, .6f), ton::spiel(K::Rums, .7f, 0, .7f);
    if (klang == "los") ton::spiel(K::Motiv);
    if (klang == "frage") ton::musik(ton::M::Aus), ton::spiel(K::Frage), ton::spiel(K::Klappern, .8f, .6f);
}
