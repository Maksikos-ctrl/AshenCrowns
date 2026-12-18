#pragma once
#include <SDL.h>
#include <algorithm>
struct Music {
    SDL_AudioDeviceID device = 0;
    Uint8* audio = nullptr;
    Uint32 length = 0, offset = 0;
    bool playing = false;
    static void render(void* ctx, Uint8* dst, int bytes) {
        auto& m = *static_cast<Music*>(ctx);
        while (bytes > 0) {
            int n = std::min(bytes, int(m.length - m.offset));
            SDL_memcpy(dst, m.audio + m.offset, n);
            m.offset = (m.offset + n) % m.length;
            bytes -= n;
            dst += n;
        }
    }
    void open() {
        SDL_AudioSpec spec{};
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) ||
            !SDL_LoadWAV("assets/juniper.wav", &spec, &audio, &length) || !length)
            return;
        spec.samples = 1024;
        spec.callback = render;
        spec.userdata = this;
        device = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
        if (device)
            toggle();
    }
    void toggle() {
        if (device) {
            playing = !playing;
            SDL_PauseAudioDevice(device, !playing);
        }
    }
    ~Music() {
        if (device)
            SDL_CloseAudioDevice(device);
        if (audio)
            SDL_FreeWAV(audio);
    }
};
