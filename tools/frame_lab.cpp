// Can be compiled with -I pointing at either release.
#define main archived_game
#include <main.cpp>
#undef main
#ifndef REFORGED
#include "../src/frame_lab.inc"
#endif
int main(int argc, char** argv) {
    SDL_SetMainReady();
    if (argc < 3 || SDL_Init(SDL_INIT_VIDEO))
        return 1;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    auto win = SDL_CreateWindow("Lab", 0, 0, W, H, SDL_WINDOW_HIDDEN);
    r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!r)
        return 2;
    SDL_RenderSetLogicalSize(r, W, H);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (argc >= 4 && !oceanGL.init())
        return 3;
    {
        auto u = make_unique<UI>(847);
        u->testing = true;
        lab::run(*u, argv[1], stoi(argv[2]), "");
    }
    oceanGL.shutdown();
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
