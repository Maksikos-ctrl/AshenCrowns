#define main field_entry
#include "../src/main.cpp"
#undef main
int main(int argc, char** argv) {
    if (argc < 2)
        return 1;
    int n = stoi(argv[1]);
    if (n < 500 || n > 5000 || n % 100)
        return 2;
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
        return 3;
    auto win = SDL_CreateWindow("Field", 0, 0, W, H, SDL_WINDOW_HIDDEN);
    r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!r)
        return 4;
    SDL_RenderSetLogicalSize(r, W, H);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (argc > 2 && !oceanGL.init())
        return 5;
    {
        auto app = make_unique<UI>(847);
        auto& u = *app;
        u.testing = true;
        u.exercise(false, n / 2);
        // Integer rank proportions can lose one person on 250-unit flanks.
        if (u.game.b.men[0] + u.game.b.men[1] != n)
            return 6;
        u.field.cam.distance = 135;
        vector<double> frames;
        int drawn = 0, visible = 0, active = 0;
        double total = 0;
        for (int f = -10; f < 120; f++) {
            auto start = SDL_GetPerformanceCounter();
            u.field.cam.yaw = .20 * sin(f * .043);
            u.halt = f < 0;
            u.update(1. / 16);
            u.frame();
            SDL_RenderPresent(r);
            double dt =
                1000. * (SDL_GetPerformanceCounter() - start) / SDL_GetPerformanceFrequency();
            if (f < 0)
                continue;
            if (!u.game.b.land)
                return 7;
            frames.push_back(dt);
            total += dt;
            drawn = max(drawn, u.field.drawn.units);
            visible = max(visible, u.field.drawn.visible);
            active = max(active, int(count_if(u.game.steel.line.begin(), u.game.steel.line.end(),
                                              [](auto& a) { return a.target >= 0; })));
        }
        sort(frames.begin(), frames.end());
        cout << "field start=" << n << " peak=" << drawn << " visible=" << visible
             << " end=" << u.field.drawn.units << " agents=" << active << " fps=" << 120000 / total
             << " median=" << frames[59] << " p95=" << frames[113] << " p99=" << frames[118]
             << " worst=" << frames.back() << endl;
        if (drawn != n || active == 0)
            return 8;
    }
    oceanGL.shutdown();
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
