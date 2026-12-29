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
    auto out = fopen("movie24.raw", "wb");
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

    hold(1.6);
    u.start(0);
    hold(1.6);
    click(1032, 122, 1.5);
    if (u.panel != 33)
        return 10;
    auto& p = u.game.passage;
    spin = .22;
    hold(2.4);
    spin = 0;
    click(419, 118, 1.2);
    click(146, 410, 1.1);
    click(623, 116, 1.45);
    click(789, 117, 1.55);
    click(1215, 494, 1.05);
    click(100, 127, 1.);
    click(1188, 532, 1.);
    throttle = -1;
    hold(1.05);
    throttle = 0;
    u.order24(blue::Foot);
    hold(1.7);
    if (p.scene != blue::Cabin)
        return 11;
    u.order24(blue::Return);
    p.throttle = 0;
    // Steer to the unclaimed coast immediately east of the home port.
    auto target = p.sector(108);
    for (int f = 0; f < 250 && (p.cell() != 108 || p.shore() < 0); f++) {
        double delta = atan2(target.z - p.z, target.x - p.x) - p.heading;
        rudder = clamp(delta * 3., -1., 1.);
        throttle = abs(delta) < .5 ? 1 : 0;
        step();
    }
    rudder = throttle = p.throttle = 0;
    if (p.shore() != 108 || u.panel != 33)
        return 12;
    hold(1.25);
    u.order24(blue::Return);
    hold(.65);
    rudder = throttle = 1;
    hold(.76);
    rudder = throttle = 0;
    shot("chest24");
    u.order24(blue::Dig);
    hold(.81);
    u.order24(blue::Settle);
    hold(.97);
    if (p.land[108].owner != 6)
        return 13;
    click(969, 117, .8);
    click(858, 389, 1.4);
    click(102, 122, 1.2);
    u.order24(blue::Return);
    spin = -.26;
    hold(2.3);
    spin = 0;
    click(262, 123, 1.25);
    click(76, 120, .63);
    // Standalone naval drills use the same scene and commands, with a staged fleet.
    p.kind = 8;
    p.owned |= 1 << 8;
    p.hull = blue::fleet()[8].hp;
    p.guard = 4;
    p.muster(10);
    u.orbit24 = 0;
    u.order24(blue::Patrol, 1);
    for (int j = 0; j < 90 && p.scene == blue::Fight; j++) {
        step();
        if (j > 24 && p.act(u.game, u.w, blue::Hook))
            break;
    }
    if (p.scene == blue::Board) {
        throttle = 1;
        hold(.75);
        throttle = 0;
        shot("grapple24");
        for (int i = 0; i < 7 && p.scene == blue::Board; i++) {
            u.order24(blue::Strike);
            hold(.55);
        }
    }
    hold(.9);
    p.guard = 49;
    p.hull = blue::fleet()[8].hp;
    p.muster(100);
    spin = .029;
    hold(4.5);
    shot("line24");
    u.order24(blue::Retreat);
    p.clock = 75.1;
    p.throttle = .6;
    p.heading = -1.52;
    spin = .18;
    hold(3.3);
    shot("squall24");
    spin = 0;
    u.close24();
    hold(.9);
    u.openDiet();
    hold(1.1);
    u.panel = 0;
    u.start(0);
    u.walkOut();
    control.forward = 1;
    hold(2.5);
    if (u.travel)
        u.close21();
    u.menu = true;
    u.page20 = UI::Title;
    hold(1.5);
    fclose(out);
    cerr << "frames " << frame << endl;
    oceanGL.shutdown();
    return 0;
}
