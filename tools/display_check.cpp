// Optional Linux SDL regression driver. Compile against the built simulation library.
// The hidden window uses the normal game event handlers and settings controls.
#define main ashen_crowns_entry
#include "../src/main.cpp"
#undef main
int main() {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        return 1;
    auto win = SDL_CreateWindow("Output", 0, 0, W, H, SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE);
    if (!win)
        return 2;
    r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!r)
        return 3;
    SDL_RenderSetLogicalSize(r, W, H);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    {
        auto app = make_unique<UI>(847);
        auto& u = *app;
        u.testing = true;
        u.settings19 = true;
        for (int k = 0; k < 3; k++) {
            u.frame();
            u.click(810, 303 + 61 * k);
            SDL_PumpEvents();
            int x, y;
            SDL_GetWindowSize(win, &x, &y);
            if (x != array<int, 3>{1920, 2560, 3840}[k] || y * 16 != x * 9)
                return 4;
            cout << "SDL window " << x << " x " << y << endl;
            u.frame();
            SDL_RenderPresent(r);
        }
        SDL_SetWindowSize(win, W, H);
        SDL_PumpEvents();
        u.settings19 = false;
        for (int j = 0; j < 20; j++) {
            u.start(0);
            u.walkOut();
            if (!u.travel || !u.travel->stream.settle())
                return 9;
            u.frame();
            u.close21();
            u.board19(false);
            u.frame();
            u.click(1200, 714);
            u.frame();
            if (u.game.domain.towns[u.zone19].lots[15].kind != 1)
                return 5;
            u.click(1200, 784);
            u.frame();
            if (!u.view19)
                return 6;
            u.back19();
            u.back19();
            u.board19(true);
            u.frame();
            u.back19();
            u.exercise(j % 2);
            u.frame();
            if (u.field.drawn.units != 5000)
                return 7;
            u.endExercise();
            u.frame();
            SDL_RenderPresent(r);
            ifstream stat("/proc/self/status");
            string l;
            while (getline(stat, l))
                if (l.starts_with("VmRSS:"))
                    cout << j + 1 << " " << l << endl;
        }
    }
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
