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
    auto out = fopen("movie22.raw", "wb");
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
    auto shot = [&](string name) { snap((name + ".bmp").c_str()); };
    hold(1.7);
    u.start(0);
    hold(1.3);
    click(945, 120, 1.3);
    if (u.panel != 31)
        return 7;
    click(164, 421, .35);
    click(645, 608, .5);
    click(724, 671, .7);
    shot("forge");
    click(337, 159, .6);
    click(136, 312, .6);
    click(541, 602, .5);
    click(1046, 735, 1.0);
    if (!u.game.road.trial)
        return 8;
    bool caught = false, duo = false;
    for (int f = 0; f < 250 && u.game.road.trial; f++) {
        auto& h = u.game.road;
        auto& s = u.game.steel;
        control = {};
        control.direction = s.wind - 1;
        control.guard = h.foeTime < .161 && h.foeZ - h.body.z < 2.32 && !s.riposte;
        if (caught && !control.guard) {
            control.attack = true;
            control.direction = (s.lastDir + 2) % 3 - 1;
        }
        step();
        if (!caught && s.riposte > 0) {
            caught = true;
            shot("parry");
        }
        if (!duo && s.combo == 2) {
            duo = true;
            shot("combo");
        }
    }
    cerr << "parry " << caught << " combo " << duo << "\n";
    control = {};
    u.start(0);
    u.openForge();
    u.game.steel.elite = true;
    u.rack = 4;
    u.piece = 2;
    hold(.6);
    click(645, 608, .6);
    click(1046, 735, .4);
    if (!u.game.road.trial)
        return 9;
    control.attack = true;
    for (int i = 0; i < 80; i++) {
        control.direction = i % 32 < 16 ? -1 : 1;
        control.forward = i < 14 ? 1 : 0;
        step();
        if (i == 17)
            shot("joust");
    }
    control = {};
    u.start(0);
    u.walkOut();
    u.travel->stream.settle();
    u.game.trek.mounted = true;
    control.forward = 1;
    hold(3.2);
    u.close21();
    control = {};
    u.exercise(false);
    u.field.cam.distance = 134;
    u.halt = false;
    for (int i = 0; i < 162; i++) {
        u.field.cam.distance = 134 - 109. * i / 162;
        u.field.cam.yaw = .20 * sin(i * .031);
        step();
        if (i == 18)
            shot("army22");
        if (i == 145)
            shot("melee22");
    }
    u.exercise(true);
    u.game.orders.machine = tactics::Firepot;
    u.game.steel.target = 4;
    u.halt = false;
    u.field.cam.distance = 39;
    for (int i = 0; i < 248 && u.game.b.land; i++) {
        u.field.cam.yaw = -.48 + .85 * i / 248.;
        if (i == 78)
            u.game.orders.machine = tactics::Ballista;
        if (i == 114)
            u.game.orders.machine = tactics::Trebuchet;
        step();
        if (i == 61)
            shot("flame");
        if (i == 97)
            shot("bolts");
        if (i == 211)
            shot("streets22");
    }
    cerr << "streets " << u.game.orders.streets << endl;
    u.endExercise();
    u.page20 = UI::Title;
    hold(1.65);
    fclose(out);
    cerr << "frames " << frame << endl;
    oceanGL.shutdown();
    return 0;
}
