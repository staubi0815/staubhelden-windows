// PC: Tastatur für Spieler 1, Gamepads für alle.
#include "platform.h"
#include <cmath>
#include <cstdlib>
#include <raylib.h>
#include <SDL2/SDL.h>
#include "raylib_kern.h"
const char *PF_DATEN = "assets/fertig/", *PF_AUSGABE = "ausgabe/", *PF_NAME = "pc", *PF_WERTE = "data/werte.json",
           *PF_LEVEL = "data/level-", *PF_KARTE = "data/karte.json", *PF_DORF = "data/dorf.json",
           *PF_MUSIK = "data/musik.json", *PF_HALBE = "", *PF_BRUMMT = "";
extern const bool PF_KONSOLE = false;
void pfStart() {
    if (!DirectoryExists(PF_DATEN)) ChangeDirectory(GetApplicationDirectory());  // aus einem anderen Ordner gestartet
    pfOrdner("ausgabe");
}
bool pfOrdner(const std::string& p) { return DirectoryExists(p.c_str()) || !MakeDirectory(p.c_str()); }
std::vector<Konto> pfKonten() { return {{"eins", "Spielstand 1"}, {"zwei", "Spielstand 2"}, {"drei", "Spielstand 3"}}; }
void pfLies(std::array<Knoepfe, 4>& k) {
    if (IsKeyPressed(KEY_F11)) kernVollbild(!kernVoll());
    for (int i = 0; i < 4; i++) {
        Knoepfe n;
        static bool amPad = false;  // Spieler 1 spielt gerade mit dem Controller. Fällt der aus, macht das Spiel Pause, bis eine Taste kommt
        if (i == 0) {
            bool taste = false;
            for (int q = KEY_SPACE; q < KEY_KB_MENU && !taste; q++) taste = IsKeyDown(q);
            if (taste) amPad = false;
        }
        n.da = IsGamepadAvailable(i) || (i == 0 && !amPad);
        n.geraet = IsGamepadAvailable(i) ? 6 : 5;
        if (IsGamepadAvailable(i)) {
            n.spiel.weg = {GetGamepadAxisMovement(i, 0), GetGamepadAxisMovement(i, 1)};
            // Nach Beschriftung, nicht nach Ort: Unten sitzt je nach Hersteller A oder B, gemeldet wird immer der Buchstabe
            auto t = [&](int b) { return IsGamepadButtonDown(i, b); };
            n.spiel.hilf = t(GAMEPAD_BUTTON_RIGHT_FACE_UP);
            n.spiel.hoch = n.zurueck = t(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
            n.spiel.abwehr = t(GAMEPAD_BUTTON_LEFT_TRIGGER_2);
            n.spiel.item = t(GAMEPAD_BUTTON_RIGHT_TRIGGER_2);
            n.spiel.spezial = t(GAMEPAD_BUTTON_RIGHT_FACE_LEFT);
            n.spiel.angriff = n.ok = t(GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
            n.spiel.angriff |= t(GAMEPAD_BUTTON_LEFT_THUMB) || t(GAMEPAD_BUTTON_RIGHT_THUMB);
            const int K[4] = {GAMEPAD_BUTTON_LEFT_FACE_UP, GAMEPAD_BUTTON_LEFT_FACE_RIGHT,
                              GAMEPAD_BUTTON_LEFT_FACE_DOWN, GAMEPAD_BUTTON_LEFT_FACE_LEFT};
            for (int q = 0; q < 4; q++)
                if (t(K[q])) n.spiel.kreuz = q;
            n.spiel.fix = t(GAMEPAD_BUTTON_LEFT_TRIGGER_1);
            n.spiel.renn = t(GAMEPAD_BUTTON_RIGHT_TRIGGER_1);
            n.schulterL = n.spiel.fix || n.spiel.abwehr;
            n.schulterR = n.spiel.renn || t(GAMEPAD_BUTTON_RIGHT_TRIGGER_2);
            n.spiel.ziel = {GetGamepadAxisMovement(i, 2), GetGamepadAxisMovement(i, 3)};
            n.zusatz = t(GAMEPAD_BUTTON_RIGHT_FACE_UP);
            n.start = t(GAMEPAD_BUTTON_MIDDLE_RIGHT);
            n.minus = t(GAMEPAD_BUTTON_MIDDLE_LEFT);
            if (i == 0) {
                bool knopf = std::fabs(n.spiel.weg.x) + std::fabs(n.spiel.weg.z) > .5f;
                for (int q = GAMEPAD_BUTTON_LEFT_FACE_UP; q <= GAMEPAD_BUTTON_RIGHT_THUMB && !knopf; q++) knopf = t(q);
                if (knopf) amPad = true;
            }
        }
        if (i == 0) {
            if (IsKeyDown(KEY_LEFT)) n.spiel.weg.x = -1;
            if (IsKeyDown(KEY_RIGHT)) n.spiel.weg.x = 1;
            if (IsKeyDown(KEY_UP)) n.spiel.weg.z = -1;
            if (IsKeyDown(KEY_DOWN)) n.spiel.weg.z = 1;
            n.spiel.angriff |= IsKeyDown(KEY_X);
            n.spiel.abwehr |= IsKeyDown(KEY_C), n.zurueck |= IsKeyDown(KEY_C);
            n.spiel.spezial |= IsKeyDown(KEY_V);
            n.spiel.item |= IsKeyDown(KEY_R);
            n.spiel.sprung |= IsKeyDown(KEY_S), n.spiel.renn |= IsKeyDown(KEY_F), n.schulterR |= IsKeyDown(KEY_F);
            n.spiel.hoch |= IsKeyDown(KEY_SPACE);
            n.spiel.naechster |= IsKeyDown(KEY_D), n.schulterR |= IsKeyDown(KEY_D);
            for (int q = 0; q < 4; q++)
                if (IsKeyDown(KEY_ONE + q)) n.spiel.kreuz = q;
            n.ok |= IsKeyDown(KEY_X);
            n.spiel.fix |= IsKeyDown(KEY_LEFT_SHIFT), n.schulterL |= IsKeyDown(KEY_LEFT_SHIFT);
            n.zusatz |= IsKeyDown(KEY_B) || IsKeyDown(KEY_S);
            n.start |= IsKeyDown(KEY_ENTER);
            n.minus |= IsKeyDown(KEY_M);
        }
        n.spiel.ok = n.ok;
        k[i] = n;
    }
}
bool pfGedockt() { return true; }
int pfFein() {  // STAUB_FEIN=1080 zeigt am PC, was am Fernseher zu sehen ist
    static const int z = getenv("STAUB_FEIN") ? atoi(getenv("STAUB_FEIN")) : 720;
    static const bool gross = !getenv("STAUB_FEIN") && GetMonitorHeight(GetCurrentMonitor()) > 1150;  // Platz für ein großes Fenster
    return z >= 1080 || gross || kernVoll() ? 1080 : 720;
}
void pfVsync(bool an) { SDL_GL_SetSwapInterval(an ? 1 : 0); }
void pfHaelften() {}
void pfRuettel(int i, float tief, float hoch) {
    static bool an[4] = {};
    const bool will = tief > 0 || hoch > 0;
    if ((will || an[i]) && IsGamepadAvailable(i)) SetGamepadVibration(i, tief, hoch, will ? .25f : 0);  // läuft aus, falls nichts mehr kommt
    an[i] = will;
}
void pfSpur(const char* was) { fprintf(stderr, "Start: %s\n", was); }
bool pfTakt(int) { return false; }
