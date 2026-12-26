// Exercise the complete campaign through UI commands and simulated calendar time.
#define main gameEntry
#include "../src/main.cpp"
#undef main
int main() {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO))
        return 1;
    auto win = SDL_CreateWindow("Journey", 0, 0, W, H, SDL_WINDOW_HIDDEN);
    r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!r)
        return 2;
    SDL_RenderSetLogicalSize(r, W, H);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    {
        auto app = make_unique<UI>(847);
        auto& u = *app;
        u.testing = true;
        auto click = [&](int x, int y) {
            u.frame();
            SDL_Event event{};
            event.type = SDL_MOUSEBUTTONDOWN;
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = x;
            event.button.y = y;
            u.event(event);
        };
        auto key = [&](int code) {
            SDL_Event event{};
            event.type = SDL_KEYDOWN;
            event.key.keysym.sym = code;
            u.event(event);
        };
        auto next = [&]() {
            int c = u.game.oathbook.chapter;
            click(847, 636);
            require(u.game.oathbook.chapter == c + 1);
        };
        for (int lang = 0; lang < 3; lang++) {
            u.page20 = UI::Title;
            u.menu = true;
            click(1160 + 82 * lang, 60);
            require(u.lang == lang);
            click(180, 420);
            click(1132, 827);
            next();
            click(580, 533);
            click(1188, 708);
            key(SDLK_ESCAPE);
            key(SDLK_k);
            next();
            click(641, 533);
            require(u.game.atlas.destination >= 0);
            u.timer.speed = 5;
            for (int j = 0; j < 20 && u.page20 == UI::Closed; j++)
                u.update(.08);
            require(u.game.oathbook.journeys == 1 && u.page20 == UI::Journal);
            next();
            click(631, 535);
            require(u.view19 == 1);
            key(SDLK_ESCAPE);
            key(SDLK_ESCAPE);
            key(SDLK_k);
            next();
            click(642, 534);
            next();
            click(641, 531);
            for (int j = 0; j < 60 && u.w.elapsed < 30; j++) {
                if (u.game.event >= 0)
                    require(u.game.choose(u.w, 1) || u.game.choose(u.w, 0));
                u.timer.paused = false;
                u.update(.08);
            }
            key(SDLK_k);
            next();
            require(u.game.oathbook.ending == 1);
            u.frame();
            snap(("ending" + to_string(lang) + ".bmp").c_str());
            cout << "Completed campaign lang=" << lang << endl;
        }
    }
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(win);
    SDL_Quit();
}
