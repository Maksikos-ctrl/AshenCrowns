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
    auto out = fopen("movie27.raw", "wb");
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
    shot("title27");
    key(SDLK_F9);
    auto pick = [&](bool add) {
        for (int i = 0; i < int(u.packs26.size()); i++)
            if ((u.packs26[i].name.front() == '+') == add) {
                click(234, 300 + 51 * i, 1.1);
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
    key(SDLK_e);
    if (!u.editing27)
        return 7;
    hold(1.0);
    shot("atelier27");
    SDL_Event e{};
    e.type = SDL_MOUSEBUTTONDOWN;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.x = 418;
    e.button.y = 420;
    u.event(e);
    for (int i = 1; i <= 27; i++) {
        e.type = SDL_MOUSEMOTION;
        e.motion.x = 418 + i * 4;
        e.motion.y = 420 + int(sin(i * .23) * 31);
        u.event(e);
        step();
    }
    e.type = SDL_MOUSEBUTTONUP;
    u.event(e);
    click(1110, 174, 1.35);
    click(1130, 562, .6);
    click(1160, 760, 1.6);
    if (!u.game.workshop.project || u.editing27)
        return 4;
    shot("realm27");
    u.start(0);
    u.frame();
    key(SDLK_F3);
    if (!u.travel || !u.travel->stream.settle())
        return 9;
    control.forward = 1;
    hold(1.15);
    shot("walk27");
    key(SDLK_h);
    hold(1.6);
    shot("ride27");
    u.start(0);
    u.board19(false);
    for (int i = 0; i < 62; i++) {
        u.yaw19 = .32 + i * .014;
        step();
    }
    shot("city27");
    u.start(0);
    u.exercise(false, 2500);
    u.field.cam.distance = 135;
    for (int i = 0; i < 59; i++) {
        u.field.cam.yaw = .12 * sin(i * .045);
        step();
    }
    shot("army27");
    u.start(0);
    u.voyage24();
    auto& p = u.game.passage;
    p.kind = 11;
    p.owned |= 1 << 11;
    p.hull = blue::fleet()[11].hp;
    p.muster(100);
    spin = .06;
    hold(1.4);
    shot("naval27");
    hold(1.6);
    fclose(out);
    cerr << "frames " << frame << endl;
    oceanGL.shutdown();
    return 0;
}
