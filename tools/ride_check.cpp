// Standalone integration and frame-time driver for the travel panel.
#define main ashen_crowns_entry
#include "../src/main.cpp"
#undef main
int main(int argc, char**) {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO))
        return 1;
    auto win = SDL_CreateWindow("Ride", 0, 0, W, H, SDL_WINDOW_HIDDEN);
    if (!win)
        return 2;
    r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!r)
        return 3;
    SDL_RenderSetLogicalSize(r, W, H);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (argc > 1 && !oceanGL.init())
        return 4;
    {
        auto app = make_unique<UI>(847);
        auto& u = *app;
        u.testing = true;
        auto key = [&](int code) {
            SDL_Event event{};
            event.type = SDL_KEYDOWN;
            event.key.keysym.sym = code;
            u.event(event);
        };
        for (int lang = 0; lang < 3; lang++) {
            u.start(0);
            u.lang = lang;
            u.frame();
            key(SDLK_F3);
            if (!u.travel || !u.travel->stream.settle())
                return 5;
            u.frame();
            key(SDLK_f);
            if (u.speaker21 < 0)
                return 6;
            u.frame();
            key(SDLK_ESCAPE);
            key(SDLK_b);
            if (u.travel || u.panel != 29 || u.view19 != 1 || abs(u.walker19.z - 5) > .01)
                return 7;
            u.frame();
        }
        u.start(0);
        u.frame();
        key(SDLK_F3);
        if (!u.travel || !u.travel->stream.settle())
            return 8;
        key(SDLK_h);
        if (!u.game.trek.mounted)
            return 9;
        vector<double> frames;
        quest::Input ride;
        ride.forward = 1;
        auto& q = u.game.trek;
        double sum = 0;
        int meetings = 0;
        for (int i = -10; i < 360; i++) {
            auto before = SDL_GetPerformanceCounter();
            if (q.meeting) {
                key(SDLK_2);
                meetings++;
            }
            u.tick21(.05, ride);
            if (!u.travel)
                return 10;
            u.frame();
            SDL_RenderPresent(r);
            auto ms =
                1000. * (SDL_GetPerformanceCounter() - before) / SDL_GetPerformanceFrequency();
            if (i >= 0) {
                frames.push_back(ms);
                sum += ms;
            }
        }
        sort(frames.begin(), frames.end());
        cout << "ride frames=360 fps=" << 360000 / sum << " p95_ms=" << frames[341]
             << " worst_ms=" << frames.back() << " path=" << q.metres << " encounters=" << meetings
             << " loaded=" << u.travel->stream.loaded << endl;
        if (q.metres < 65 || !meetings)
            return 11;
        if (q.meeting)
            key(SDLK_2);
        key(SDLK_ESCAPE);
        if (u.travel || u.panel)
            return 12;
    }
    oceanGL.shutdown();
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
