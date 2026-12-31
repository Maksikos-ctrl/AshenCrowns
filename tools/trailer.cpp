#include "../tests/ruin_path.hpp"
#define main game_main
#include "../src/main.cpp"
#undef main
int main() {
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO))
        return 1;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    auto win = SDL_CreateWindow("Gameplay", 0, 0, W, H, SDL_WINDOW_HIDDEN);
    r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_RenderSetLogicalSize(r, W, H);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (!oceanGL.init())
        return 6;
    UI u(847);
    u.testing = true;
    if (!u.music.load())
        return 2;
    auto out = fopen("movie26.raw", "wb");
    vector<Sint16> samples(2100);
    vector<unsigned> pixels(W * H);
    int frame = 0;
    quest::Input control;
    double rudder = 0, throttle = 0, spin = 0;
    auto step = [&]() {
        if (u.panel == 33) {
            u.orbit24 += spin / 21;
            u.tick24(1. / 21, rudder, throttle);
        } else if (u.travel)
            u.tick21(1. / 21, control);
        else if (u.game.road.mode != quest::Map) {
            u.moment += 1. / 21;
            u.advanceHero(1. / 21, control);
        } else
            u.update(1. / 21);
        u.frame();
        if (SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888, pixels.data(), 4 * W))
            exit(2);
        fwrite(pixels.data(), 4, pixels.size(), stdout);
        u.music.mix(samples.data(), 1050);
        fwrite(samples.data(), 2, 2100, out);
        frame++;
    };
    auto hold = [&](double seconds) {
        cerr << "frame " << frame << " panel " << u.panel << " member " << u.member << " scene "
             << u.chapter << "\n";
        for (int i = 0; i < round(seconds * 21); i++)
            step();
    };
    auto click = [&](int x, int y, double seconds) {
        u.mx = x;
        u.my = y;
        for (int j = 0; j < 7; j++)
            step();
        u.click(x, y);
        u.mx = u.my = 0;
        hold(seconds);
    };
    auto shot = [&](string name) { snap((name + ".bmp").c_str()); };

    auto key = [&](int k) {
        SDL_Event e{};
        e.type = SDL_KEYDOWN;
        e.key.keysym.sym = k;
        u.event(e);
        hold(.4);
    };
    hold(1.45);
    shot("title26");
    key(SDLK_F9);
    auto pick = [&](bool add) {
        for (int i = 0; i < int(u.packs26.size()); i++)
            if ((u.packs26[i].name.front() == '+') == add) {
                click(234, 300 + 51 * i, 1.9);
                return;
            }
        cerr << "loader " << u.page26 << " count " << u.packs26.size() << " issue " << u.issue26
             << endl;
        exit(7);
    };
    pick(false);
    pick(true);
    if (!u.prepared26.project) {
        cerr << u.issue26 << endl;
        return 3;
    }
    shot("loader26");
    click(225, 826, 2);
    if (!u.game.workshop.project)
        return 4;
    shot("realm26");
    u.magnify(1.47, 315, 307);
    hold(1.45);
    key(SDLK_F10);
    if (u.page26 != 2)
        return 5;
    hold(2.4);
    shot("choice26");
    click(400, 655, 2.4);
    click(400, 655, 2);
    shot("ending26");
    click(1172, 790, 1);
    if (u.panel != 33)
        return 8;
    spin = .34;
    hold(2.2);
    shot("naval26");
    hold(4);
    fclose(out);
    cerr << "frames " << frame << endl;
    oceanGL.shutdown();
    return 0;
}
