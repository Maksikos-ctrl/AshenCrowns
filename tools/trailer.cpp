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
    auto out = fopen("movie21.raw", "wb");
    vector<Sint16> samples(2100);
    vector<unsigned> pixels(W * H);
    int frame = 0;
    quest::Input control;
    auto step = [&]() {
        if (u.travel)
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
    hold(2);
    u.start(0);
    hold(1.6);
    u.walkOut();
    if (!u.travel)
        return 5;
    auto& q = u.game.trek;
    auto& s = u.travel->stream;
    if (!s.settle())
        return 6;
    auto still = [&](string name) { snap(("" + name + ".bmp").c_str()); };
    hold(.45);
    u.speaker21 = u.local21();
    if (u.speaker21 >= 0) {
        hold(1.8);
        still("resident");
        u.travel->give(u.w, u.game, u.speaker21);
        hold(1.1);
        u.speaker21 = -1;
    }
    control.forward = 1;
    hold(2.1);
    q.mounted = true;
    hold(3.35);
    for (int j = 0; j < 38 && !q.meeting; j++)
        step();
    control = {};
    if (q.meeting) {
        hold(2.6);
        still("meet");
        u.reply21(true);
        if (q.meeting)
            u.reply21(false);
    }
    control.turn = .64;
    hold(1.42);
    control = {};
    hold(.5);
    auto cut = [&](ashen::Point p, double yaw, double hour) {
        q.x = p.x;
        q.z = p.z;
        q.yaw = u.travel->cam = yaw;
        q.clock = hour;
        q.meeting = 0;
        s.update(p);
        if (!s.settle())
            exit(9);
        u.travel->camY = s.height(p);
        u.travel->velocityX = u.travel->velocityZ = 0;
        control = {};
        step();
    };
    auto& land = s.map();
    q.mounted = false;
    auto town = land.towns[q.home];
    cut({town.x, town.z + 18}, 3.14, 18.86);
    control.forward = 1;
    hold(3.32);
    still("return21");
    for (int k = 0; k < 64; k++) {
        q.clock += .041;
        control.forward = 0;
        step();
    }
    still("night21");
    for (int z = 40; z < 720; z += 4)
        for (int x = 170; x < 910; x += 4) {
            ashen::Point p{double(x), double(z)};
            if (land.sample(p).kind == ashen::Stream &&
                land.sample({p.x, p.z + 4}).kind == ashen::Stream) {
                cut(p, .04, 13);
                control.forward = .6;
                hold(1.7);
                still("ford");
                control.turn = .34;
                hold(1.7);
                goto found;
            }
        }
found:
    for (int y = 3; y < 22; y++)
        for (int x = 4; x < 27; x++) {
            auto tile = land.generate({x, y});
            for (auto o : tile.props)
                if (o.kind == ashen::Grotto) {
                    cut({o.p.x, o.p.z - 9}, 0, 14.4);
                    hold(.52);
                    still("grotto");
                    control.forward = 1;
                    hold(2.42);
                    control = {};
                    hold(.5);
                    if (q.meeting)
                        u.reply21(false);
                    u.camp21();
                    hold(1.6);
                    goto camped;
                }
        }
camped:
    cut({q.campX, q.campZ - 4}, 0, 19.65);
    hold(2);
    still("watch");
    control.turn = -.27;
    hold(1.5);
    u.close21();
    u.start(0);
    u.exercise(false);
    hold(1.2);
    u.halt = false;
    for (int i = 0; i < 80; i++) {
        u.field.cam.yaw = .22 * sin(i * .028);
        u.field.cam.distance = 135 - 98. * i / 80;
        step();
    }
    u.endExercise();
    u.menu = true;
    u.page20 = UI::Title;
    hold(1.8);
    fclose(out);
    cerr << "frames " << frame << endl;
    oceanGL.shutdown();
    return 0;
}
