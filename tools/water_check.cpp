// One renderer and one process per sample. No recorded game state is changed.
#define main ashen_crowns_main
#include "../src/main.cpp"
#undef main
int main(int argc, char** argv) {
    SDL_SetMainReady();
    if (argc < 2 || SDL_Init(SDL_INIT_VIDEO) != 0)
        return 1;
    int n = atoi(argv[1]);
    SDL_Window* window = SDL_CreateWindow("Horizon", 0, 0, W, H, SDL_WINDOW_HIDDEN);
    r = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!r)
        return 2;
    SDL_RenderSetLogicalSize(r, W, H);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (argc >= 3 && !oceanGL.init())
        return 3;
    {
        auto ui = make_unique<UI>(847);
        auto& u = *ui;
        u.testing = true;
        u.start(0);
        u.voyage24();
        auto& p = u.game.passage;
        if (n) {
            p.kind = 11;
            p.owned |= 1 << 11;
            p.hull = blue::fleet()[11].hp;
            p.muster(n);
            u.orbit24 = 0;
            if (p.battle.size() != size_t(n))
                return 4;
        } else {
            p.heading = 0;
            p.throttle = 1;
            p.z = 258;
        }
        vector<double> frames;
        double sum = 0;
        int peak = 0, stamps = 0, active = 0;
        for (int j = -12; j < 180; j++) {
            auto start = SDL_GetPerformanceCounter();
            if (j >= 0) {
                u.orbit24 = .085 * sin(j * .04);
                u.tick24(1. / 30, 0, 0);
            }
            if (u.panel != 33 || (n && p.scene != blue::Fight))
                return 5;
            u.frame();
            SDL_RenderPresent(r);
            double dt =
                1000. * (SDL_GetPerformanceCounter() - start) / SDL_GetPerformanceFrequency();
            if (j < 0)
                continue;
            frames.push_back(dt);
            sum += dt;
            peak = max(peak, u.field.drawn24);
            stamps = max(stamps, u.field.stamps24);
            active = count_if(p.battle.begin(), p.battle.end(), [](auto& b) { return b.hp > 0; });
        }
        sort(frames.begin(), frames.end());
        cout << "count=" << n << " drawn=" << peak << " afloat=" << active
             << " instances=" << stamps << " fps=" << 180000 / sum << " p50=" << frames[89]
             << " p95=" << frames[170] << " p99=" << frames[178] << " max=" << frames[179]
             << " loaded=" << p.loads << " cache=" << p.tiles.size() << " ticks=" << p.ticks
             << endl;
        if ((n && peak != n) || !p.valid())
            return 6;
    }
    oceanGL.shutdown();
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
