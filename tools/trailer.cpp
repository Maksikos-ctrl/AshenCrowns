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
    auto out = fopen("movie25.raw", "wb");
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

    hold(1.45);
    u.start(0);
    hold(1.25);
    shot("desk25");
    click(345, 122, 1.25);
    if (u.panel != 34)
        return 11;
    shot("stories25");
    click(258, 420, 2.4);
    auto& b = u.game.book;
    if (b.tale != 0)
        return 12;
    shot("cradle25");
    click(206, 740, 1.45);
    click(496, 107, 1.35);
    click(160, 595, .7);
    click(185, 655, .9);
    if (!b.bonds[0].party)
        return 13;
    click(712, 107, 1);
    click(941, 739, .71);
    click(949, 343, .84);
    shot("trade25");
    click(496, 107, .7);
    click(265, 719, 1.68);
    if (!b.bonds[0].sworn)
        return 14;
    shot("alrik25");
    click(907, 106, .86);
    click(263, 630, 1.15);
    if (b.maze.tiles.empty())
        return 15;
    shot("maze25");
    for (int n : route25(b.maze)) {
        u.do25(lore::Move, n);
        for (int k = 0; k < 4; k++)
            step();
        auto& m = b.maze;
        if (m.tiles[m.pos] == '?') {
            hold(.66);
            u.do25(lore::Interact, m.seed % 4);
        }
        if (m.tiles[m.pos] == '$' || m.tiles[m.pos] == '*')
            u.do25(lore::Interact);
    }
    hold(1);
    shot("guardian25");
    for (int i = 0; i < 10 && !b.maze.tiles.empty() && b.maze.hp; i++)
        click(1031, 380 + 62 * (b.maze.foe % 3), .24);
    u.do25(lore::Interact);
    hold(.4);
    if (!b.expeditions)
        return 16;
    click(1108, 106, 1.22);
    shot("relics25");
    click(140, 106, 1.95);
    if (!b.ready(u.game))
        return 17;
    click(280, 655, 1.1);
    click(332, 105, 1.55);
    shot("contracts25");
    click(205, 460, 1.2);
    if (b.order.id < 0)
        return 18;
    click(1320, 106, 1.59);
    shot("chronicle25");
    u.lang = 1;
    u.tab25 = 1;
    hold(1);
    shot("contract_en25");
    u.lang = 2;
    u.tab25 = 2;
    hold(1.12);
    shot("alrik_sk25");
    u.lang = 0;
    u.close25();
    hold(.66);
    u.voyage24();
    spin = .18;
    hold(2.4);
    shot("sail25");
    fclose(out);
    cerr << "frames " << frame << endl;
    oceanGL.shutdown();
    return 0;
}
