// Lautsprecher über SDL2, überall gleich.
#include <SDL2/SDL.h>
#include "ton.h"
static SDL_AudioDeviceID geraet = 0;
bool tonGeraet() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
    SDL_AudioSpec will{}, hat{};
    will.freq = 48000;
    will.format = AUDIO_F32SYS;
    will.channels = 2;
    will.samples = 1024;
    will.callback = [](void*, Uint8* d, int n) { ton::mische(reinterpret_cast<float*>(d), n / 8); };
    geraet = SDL_OpenAudioDevice(nullptr, 0, &will, &hat, 0);  // 0: SDL rechnet selbst um, falls das Gerät anders will
    if (geraet) SDL_PauseAudioDevice(geraet, 0);
    return geraet;
}
void tonEnde() {
    if (geraet) SDL_CloseAudioDevice(geraet);
    geraet = 0;
}
