#include "music.hpp"
#include <iostream>
#include <numeric>
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            std::cerr << "Sound test failed on line " << __LINE__ << std::endl;                    \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)
int main() {
    Music mixer;
    CHECK(mixer.load());
    for (const auto& clip : mixer.bank) {
        CHECK(clip.size() > 1000);
        CHECK(*std::max_element(clip.begin(), clip.end()) > 2000);
    }
    std::vector<Sint16> samples(Music::rate * 4);
    auto energy = [&](int side) {
        long long total = 0;
        for (size_t n = side; n < samples.size(); n += 2)
            total += std::abs(int(samples[n]));
        return total;
    };
    auto render = [&]() { mixer.mix(samples.data(), samples.size() / 2); };
    for (int song = 0; song < Music::Rain; song++) {
        mixer.scene(song, -1);
        render();
        CHECK(energy(0) > 0 && energy(1) == energy(0));
    }
    mixer.toggle();
    render();
    render();
    CHECK(energy(0) == 0);
    mixer.play(Music::Iron, 1, -1);
    render();
    CHECK(energy(0) > 0 && energy(1) == 0);
    mixer.adjust(1, -100);
    mixer.play(Music::Ram);
    render();
    CHECK(energy(0) == 0);
    mixer.scene(0, Music::Wind);
    render();
    CHECK(energy(0) > 0);
    mixer.adjust(2, -100);
    render();
    render();
    CHECK(energy(0) == 0);
    mixer.adjust(1, 80);
    mixer.play(Music::Thunder);
    render();
    CHECK(energy(0) == 0);
    mixer.toggle();
    mixer.loops[0].cursor = mixer.bank[0].size() - 5;
    mixer.mix(samples.data(), 10);
    CHECK(mixer.loops[0].cursor == 5);
    if (SDL_getenv("SDL_AUDIODRIVER")) {
        mixer.open(false);
        CHECK(mixer.device);
        mixer.play(Music::Arrow);
        SDL_Delay(100);
        CHECK(SDL_GetAudioDeviceStatus(mixer.device) == SDL_AUDIO_PLAYING);
        mixer.open(false);
        CHECK(mixer.device);
        mixer.close();
    }
    std::cout << "Audio bank, crossfades, buses, panning, looping and reconnect OK\n";
}
