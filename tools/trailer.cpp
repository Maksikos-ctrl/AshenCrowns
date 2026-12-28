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
    auto out = fopen("movie23.raw", "wb");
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
    click(966,121,2.4);
    if(u.panel!=32)return 7;
    click(286,146,1.35);
    click(125,463,1.16);
    click(502,498,1.4);
    click(1172,778,1.12);
    if(u.game.council.realm[0].pending!=27)return 8;
    click(532,777,1.08);
    click(1110,148,.94);
    u.orbit23=.17;
    click(1104,524,1.2);
    for(int j:{1,2,3,4,5,6}) {
        u.orbit23=-.15+.05*j;
        click(98+j*197,224,1.36);
    }
    click(484,145,1.55);
    click(708,146,1.1);
    click(224,433,1.1);
    click(1111,676,1.15);
    click(1306,54,.78);
    for(int day=0;day<3050&&!u.game.finished;day++){
        auto&g=u.game;
        g.day(u.w);
        if(g.b.land)g.resolve(u.w);
        g.report.clear();g.ops.notice=0;
        if(g.event>=0) if(!g.choose(u.w,1))g.choose(u.w,0);
        if(g.war&&g.offer)g.sign(u.w,{});
        if(day%60==0)step();
    }
    u.openDiet();
    if(u.panel!=32)return 10;
    hold(1.6);
    click(1306,151,2.15);
    shot("statistics");
    click(492,152,1.08);shot("people");
    u.start(0);
    u.walkOut();
    u.travel->stream.settle();
    u.game.trek.mounted=true;
    control.forward=1;
    hold(2.4);
    u.close21();
    control={};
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
