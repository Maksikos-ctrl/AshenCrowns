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
    auto out = fopen("movie20.raw", "wb");
    vector<Sint16> samples(2100);
    vector<unsigned> pixels(W * H);
    int frame = 0;
    quest::Input control;
    auto step = [&]() {
        if (u.game.road.mode != quest::Map) {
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
    hold(2.2);
    click(171, 428, 1.7);
    click(1097, 832, 4.0);
    click(762, 634, 1.4);
    click(171, 391, 1.52);
    click(195, 439, 1.5);
    click(1212, 137, 1.2);
    click(96, 122, 1.4);
    if (u.panel != 28)
        return 5;
    click(233, 122, .9);
    u.goal19 = 111;
    for (int i = 0; i < 53; i++) {
        u.px19 -= .33;
        u.pz19 += .217;
        u.yaw19 += .004;
        step();
    }
    click(422, 125, 1.65);
    click(113, 131, 1.25);
    click(1220, 433, 1.32);
    if (u.panel != 29)
        return 7;
    for (int i = 0; i < 51; i++) {
        u.yaw19 += .007;
        step();
    }
    click(1172, 717, 1.3);
    auto pos = u.field.marks[14];
    click(int(pos.x * 1.5), int(pos.y * 1.5), .64);
    click(1241, 257, 1.);
    click(1254, 718, 1.35);
    cerr << "placed " << u.game.domain.towns[u.zone19].lots[14].kind << "\n";
    u.goal19 = 53;
    for (int i = 0; i < 73; i++) {
        u.yaw19 -= .005;
        u.clock19 += .128;
        step();
    }
    click(922, 896, 1.);
    u.clock19 = 11.2;
    click(1270, 789, 1.42);
    if (!u.view19)
        return 8;
    auto walk = [&](int count, double x, double z) {
        for (int i = 0; i < count; i++) {
            u.walker19.z += z;
            u.walker19.x += x;
            u.walker19.cycle += .39;
            step();
        }
    };
    walk(20, -.074, .095);
    hold(.62);
    u.enter19();
    if (u.room19 < 0)
        return 9;
    hold(1.6);
    walk(18, 0, .098);
    click(850, 832, 1.49);
    u.back19();
    walk(19, .078, .117);
    u.walker19.horse = true;
    walk(67, 0, .217);
    u.walker19.horse = false;
    hold(.64);
    u.back19();
    for (int i = 0; i < 42; i++) {
        u.yaw19 += .013;
        step();
    }
    click(1246, 47, 1.25);
    click(445, 117, 2.1);
    if (u.page20 != UI::Journal || u.game.oathbook.chapter != 1)
        return 10;
    click(819, 717, 1.6);
    click(1194, 148, .7);
    u.timer.paused = false;
    u.timer.speed = 5;
    hold(1.5);
    u.timer.paused = true;
    u.exercise(false);
    hold(1.52);
    u.halt = false;
    for (int i = 0; i < 136; i++) {
        u.field.cam.yaw = .22 * sin(i * .028);
        u.field.cam.distance = 135 - 98. * i / 136;
        step();
    }
    cerr << "army " << u.field.drawn.units << endl;
    u.endExercise();
    u.sampleSea();
    u.freezeSea = false;
    for (int i = 0; i < 94; i++) {
        u.seaYaw = .28 * sin(i * .053);
        u.seaZoom = 72 - i * .24;
        step();
    }
    u.leaveSea();
    u.menu = true;
    u.page20 = UI::Title;
    hold(2.4);
    fclose(out);
    cerr << "frames " << frame << endl;
    oceanGL.shutdown();
    return 0;
}
