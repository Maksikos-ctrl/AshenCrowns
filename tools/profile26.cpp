// Build with -I pointing at the unmodified 2.6 tree. Use the same reference
// scenes as the --lab option of 2.7 without altering archived source files.
#define main archived_game
#include <main.cpp>
#undef main
#include "../src/frame_lab.inc"
int main(int argc, char** argv) {
    if (argc != 6 && argc != 7)
        return 1;
    if (string(argv[1]) != "--lab" || string(argv[5]) != "--qhd")
        return 2;
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO))
        return 3;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    auto win = SDL_CreateWindow("Ashen Crowns 2.6 - Profile", SDL_WINDOWPOS_CENTERED,
                                SDL_WINDOWPOS_CENTERED, 2560, 1440,
                                SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!win)
        return 4;
    r = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!r)
        r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!r)
        return 5;
    SDL_RenderSetLogicalSize(r, W, H);
    if (argc == 7 && !oceanGL.init())
        return 6;
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    try {
        auto u = make_unique<UI>(847);
        u->testing = true;
        lab::run(*u, argv[2], stoi(argv[3]), argv[4]);
    } catch (const exception&) {
        return 7;
    }
    oceanGL.shutdown();
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
