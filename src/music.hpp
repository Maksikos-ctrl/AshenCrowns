#pragma once
#include "paths.hpp"
#include <SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

// The device always requests a stereo stream from this mixer. SDL converts
// to the endpoint's sample format, rate and channel layout when necessary.
struct Music {
    enum Sound {
        Road,
        Hearth,
        Frost,
        Banners,
        Breach,
        Standards,
        Guild,
        Charts,
        Minster,
        Journey,
        Horizon,
        Reign,
        Crown,
        Wilds,
        Honor,
        Council,
        Tides,
        Quill,
        Vault,
        Studio,
        Custom,
        Dawn,
        Foundry,
        Moss,
        Harbor,
        Tidebreak,
        Stone,
        Lamps,
        IronBanner,
        Measured,
        Stars,
        Rain,
        Wind,
        Birds,
        Surf,
        Quay,
        Brook,
        Rigging,
        Spray,
        Signal,
        Victory,
        Defeat,
        Iron,
        Iron2,
        Iron3,
        Ram,
        Arrow,
        Step,
        Click,
        Thunder,
        Hooves,
        Masonry,
        Rally,
        Bell,
        Chime,
        Pages,
        Boot,
        Gallop,
        Steel,
        Seal,
        Landing,
        Joinery,
        Ribbon,
        Gavel,
        Leaf,
        Cue,
        Step27,
        Hoof27 = Step27 + 10,
        Blades27 = Step27 + 20,
        Guns27 = Step27 + 30,
        Click27 = Step27 + 40,
        Count = Step27 + 50
    };
    static constexpr int rate = 22050;
    static constexpr const char* names[] = {
        "juniper",   "hearth",    "frost",     "banners",   "breach",    "standards", "guild",
        "charts",    "minster",   "journey",   "horizon",   "reign",     "crown",     "wilds",
        "honor",     "council",   "tides",     "quill",     "vault",     "studio",    "studio",
        "reforge00", "reforge01", "reforge02", "reforge03", "reforge04", "reforge05", "reforge06",
        "reforge07", "reforge08", "reforge09", "rain",      "wind",      "birds",     "surf",
        "quay",      "brook",     "rigging",   "spray",     "signal",    "victory",   "defeat",
        "iron0",     "iron1",     "iron2",     "ram",       "arrow",     "step",      "click",
        "thunder",   "hooves",    "masonry",   "rally",     "bell",      "chime",     "pages",
        "boot",      "gallop",    "steel",     "seal",      "survey",    "joinery",   "ribbon",
        "gavel",     "leaf",      "leaf",      "reforge10", "reforge11", "reforge12", "reforge13",
        "reforge14", "reforge15", "reforge16", "reforge17", "reforge18", "reforge19", "reforge20",
        "reforge21", "reforge22", "reforge23", "reforge24", "reforge25", "reforge26", "reforge27",
        "reforge28", "reforge29", "reforge30", "reforge31", "reforge32", "reforge33", "reforge34",
        "reforge35", "reforge36", "reforge37", "reforge38", "reforge39", "reforge40", "reforge41",
        "reforge42", "reforge43", "reforge44", "reforge45", "reforge46", "reforge47", "reforge48",
        "reforge49", "reforge50", "reforge51", "reforge52", "reforge53", "reforge54", "reforge55",
        "reforge56", "reforge57", "reforge58", "reforge59"};
    struct Voice {
        int sound = -1;
        size_t cursor = 0;
        float left = 0, right = 0;
    };
    struct Loop {
        size_t cursor = 0;
        float gain = 0;
    };
    std::array<std::vector<Sint16>, Count> bank;
    std::array<Voice, 24> voices{};
    std::array<Loop, Signal> loops{};
    std::array<int, 3> level{60, 80, 55};
    int track = Road, ambient = -1;
    unsigned slot = 0;
    bool playing = true;
    SDL_AudioDeviceID device = 0;
    std::filesystem::path settings;
    std::string error;
    Music() = default;
    Music(const Music&) = delete;
    Music& operator=(const Music&) = delete;
    ~Music() {
        close();
    }
    void close() {
        if (device)
            SDL_CloseAudioDevice(device);
        device = 0;
    }
    bool load() {
        for (int i = 0; i < Count; i++) {
            std::string path = std::string(i ? "assets/sound/" : "assets/") + names[i] + ".wav";
            SDL_AudioSpec format{};
            Uint8* bytes = nullptr;
            Uint32 size = 0;
            if (!SDL_LoadWAV(path.c_str(), &format, &bytes, &size)) {
                error = path;
                return false;
            }
            bool ok = format.freq == rate && format.format == AUDIO_S16SYS &&
                      format.channels == 1 && size > 0;
            if (ok) {
                auto samples = reinterpret_cast<const Sint16*>(bytes);
                bank[i].assign(samples, samples + size / 2);
            }
            SDL_FreeWAV(bytes);
            if (!ok) {
                error = path;
                return false;
            }
        }
        return true;
    }
    void open(bool remember = true) {
        close();
        error.clear();
        if (remember && settings.empty()) {
            if (char* dir = SDL_GetPrefPath("AshenCrowns", "Campaign")) {
                settings = utf8Path(dir) / "sound.cfg";
                SDL_free(dir);
                std::ifstream in(settings);
                int a, b, c;
                bool enabled;
                if (in >> a >> b >> c >> enabled && std::min({a, b, c}) >= 0 &&
                    std::max({a, b, c}) <= 100) {
                    level = {a, b, c};
                    playing = enabled;
                }
            }
        }
        if (bank[Count - 1].empty() && !load())
            return;
        if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            error = SDL_GetError();
            return;
        }
        SDL_AudioSpec spec{};
        spec.freq = rate;
        spec.format = AUDIO_S16SYS;
        spec.channels = 2;
        spec.samples = 512;
        spec.callback = callback;
        spec.userdata = this;
        device = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
        if (!device) {
            error = SDL_GetError();
            return;
        }
        SDL_PauseAudioDevice(device, 0);
    }
    void save() const {
        if (!settings.empty())
            std::ofstream(settings)
                << level[0] << ' ' << level[1] << ' ' << level[2] << ' ' << playing;
    }
    template <class Fn> void change(Fn fn) {
        if (device)
            SDL_LockAudioDevice(device);
        fn();
        if (device)
            SDL_UnlockAudioDevice(device);
    }
    void adjust(int bus, int delta) {
        change([&] { level.at(bus) = std::clamp(level.at(bus) + delta, 0, 100); });
        save();
    }
    void toggle() {
        change([&] { playing = !playing; });
        save();
    }
    void scene(int song, int ambience) {
        if (song == track && ambient == ambience)
            return;
        change([&] {
            track = song;
            ambient = ambience;
        });
    }
    static_assert(sizeof(names) / sizeof(names[0]) == Count);
    unsigned takes[5]{};
    void variation(int group, float gain = 1, float pan = 0) {
        if (group < Step27 || group > Click27 || (group - Step27) % 10)
            return;
        auto& n = takes[(group - Step27) / 10];
        play(group + (n++) % 10, gain, pan);
    }
    void spatial(int group, double dx, double dz, double yaw, float gain) {
        double d = std::hypot(dx, dz);
        variation(group, gain / (1 + d * .032),
                  (dx * std::cos(yaw) - dz * std::sin(yaw)) / (3 + d));
    }
    void play(int sound, float gain = 1, float pan = 0) {
        if (sound < Signal || sound >= Count || bank[sound].empty())
            return;
        change([&] {
            voices[slot++ % voices.size()] = {sound, 0, gain * std::min(1.f, 1 - pan),
                                              gain * std::min(1.f, 1 + pan)};
        });
    }
    static void SDLCALL callback(void* ctx, Uint8* stream, int size) {
        static_cast<Music*>(ctx)->mix(reinterpret_cast<Sint16*>(stream), size / 4);
    }
    // No locks, file I/O or allocations inside the audio callback.
    void mix(Sint16* out, int frames) {
        for (int frame = 0; frame < frames; frame++) {
            float center = 0;
            for (int i = 0; i < Signal; i++) {
                auto& loop = loops[i];
                float target = (i == track && playing ? level[0]
                                : i == ambient        ? level[2]
                                                      : 0) *
                               .01f;
                if (loop.gain == 0 && target == 0)
                    continue;
                loop.gain += std::clamp(target - loop.gain, -.000043f, .000043f);
                if (bank[i].empty())
                    continue;
                center += bank[i][loop.cursor] * loop.gain;
                if (++loop.cursor == bank[i].size())
                    loop.cursor = 0;
            }
            float l = center, r = center;
            for (auto& v : voices)
                if (v.sound >= 0) {
                    auto& clip = bank[v.sound];
                    float value = clip[v.cursor++] * level[v.sound == Thunder ? 2 : 1] * .01f;
                    l += v.left * value;
                    r += v.right * value;
                    if (v.cursor == clip.size())
                        v.sound = -1;
                }
            auto limit = [](float sample) {
                return Sint16(sample / (1.f + std::abs(sample) / 32767.f));
            };
            *out++ = limit(l);
            *out++ = limit(r);
        }
    }
};
