#define SDL_MAIN_HANDLED
#include "paths.hpp"
#include <sstream>
#include <ctime>
#ifndef _WIN32
#include <sys/resource.h>
#endif
#include "music.hpp"
#include <SDL.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include <stb_image.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "world.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <stb_truetype.h>
using namespace std;
using C = uint32_t;
constexpr int W = 1440, H = 930, M = 1080, N = 792, T = 82;
constexpr C bg = 0x10212b, mid = 0x213a45, gold = 0xf3c479, ink = 0xf6ecd6, dim = 0xb3bdb5,
            green = 0x9bd3a5, line = 0x465d61;
SDL_Renderer* r;
void pen(C c, int a = 255) {
    SDL_SetRenderDrawColor(r, c >> 16, c >> 8, c, a);
}
void box(int x, int y, int w, int h, C c, int a = 255, bool edge = false) {
    pen(c, a);
    SDL_Rect d{x, y, w, h};
    if (edge)
        SDL_RenderDrawRect(r, &d);
    else
        SDL_RenderFillRect(r, &d);
}
struct Font {
    vector<unsigned char> data;
    stbtt_fontinfo f{};
    struct Glyph {
        SDL_Texture* im;
        int w, h, x, y, advance;
    };
    map<pair<int, int>, Glyph> glyphs;
    Font(string path) {
        ifstream file(path, ios::binary);
        data.assign(istreambuf_iterator<char>(file), {});
        if (data.empty() || !stbtt_InitFont(&f, data.data(), 0))
            throw runtime_error(path);
    }
    ~Font() {
        for (auto& [k, g] : glyphs)
            SDL_DestroyTexture(g.im);
    }
    Glyph& get(int size, int code) {
        auto key = make_pair(size, code);
        if (glyphs.count(key))
            return glyphs.at(key);
        auto& g = glyphs[key];
        float scale = stbtt_ScaleForMappingEmToPixels(&f, size);
        int adv;
        stbtt_GetCodepointHMetrics(&f, code, &adv, nullptr);
        g.advance = lround(adv * scale);
        auto b = stbtt_GetCodepointBitmap(&f, scale, scale, code, &g.w, &g.h, &g.x, &g.y);
        if (b) {
            vector<C> pixels(g.w * g.h);
            for (int i = 0; i < g.w * g.h; i++)
                pixels[i] = 0xffffff | (C(b[i]) << 24);
            g.im =
                SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, g.w, g.h);
            SDL_UpdateTexture(g.im, nullptr, pixels.data(), 4 * g.w);
            SDL_SetTextureBlendMode(g.im, SDL_BLENDMODE_BLEND);
            stbtt_FreeBitmap(b, nullptr);
        }
        return g;
    }
};
struct Image {
    int w, h, n;
    unsigned char* data;
    Image(string file, int channels) {
        data = stbi_load(file.c_str(), &w, &h, &n, channels);
        if (!data || w != M || h != N)
            throw runtime_error(file);
    }
    ~Image() {
        stbi_image_free(data);
    }
};
#include "campaign.hpp"
#include "ashen.hpp"
#include "jobs.hpp"
#include "ocean_gl.hpp"
#include "mesh.hpp"
#include "field.hpp"
struct UI {
    Font sans{"assets/DejaVuSans.ttf"}, serif{"assets/DejaVuSerif-Bold.ttf"};
    Image mask{"assets/regions.png", 1}, political{"assets/political.png", 3},
        terrain{"assets/terrain.png", 3};
    World w;
    Clock timer;
    unsigned seed;
    SDL_Texture* atlas =
        SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, M, N);
    int sel = 7, hover = 0, mx = 0, my = 0, player = 0;
    bool menu = true, started = false, geo = false, dirty = true, quit = false, drag = false;
    double zoom = 1, ox = 0, oy = 0;
    struct Button {
        SDL_Rect d;
        function<void()> action;
    };
    vector<Button> buttons;
    UI(unsigned s) : w(s), seed(s) {
        SDL_RendererInfo inf{};
        if (!SDL_GetRendererInfo(r,&inf) && (inf.flags & SDL_RENDERER_SOFTWARE)) {
            SDL_SetTextureScaleMode(field.tex,SDL_ScaleModeNearest);
            if(oceanGL.layer)SDL_SetTextureScaleMode(oceanGL.layer,SDL_ScaleModeNearest);
        }
        read19();
        read20();
        if (!atlas)
            throw runtime_error(SDL_GetError());
        for (auto& p : w.lands)
            if (region(p.x, p.y) != p.id)
                throw runtime_error("Метка вне провинции " + p.name);
        for (int i = 0; i < M * N; i++)
            if (mask.data[i] > 60)
                throw runtime_error("Некорректная маска");
    }
    ~UI() {
        SDL_DestroyTexture(atlas);
    }
    void text(int x, int y, string s, int size = 18, C c = ink, int align = 0, bool title = false) {
        if (lang) {
            auto it = words19.find(s);
            if (it != words19.end())
                s = it->second[lang];
        }
        auto& f = title ? serif : sans;
        vector<Font::Glyph*> chars;
        int width = 0;
        for (size_t i = 0; i < s.size();) {
            int k = (unsigned char)s[i++];
            if (k >= 192) {
                int n = k >= 240 ? 3 : k >= 224 ? 2 : 1;
                k &= 127 >> (n + 1);
                while (n-- && i < s.size())
                    k = k * 64 + (s[i++] & 63);
            }
            auto& g = f.get(size, k);
            width += g.advance;
            chars.push_back(&g);
        }
        x -= width * align / 2;
        for (auto* g : chars) {
            if (g->im) {
                SDL_SetTextureColorMod(g->im, c >> 16, c >> 8, c);
                SDL_Rect d{x + g->x, y + size + g->y, g->w, g->h};
                SDL_RenderCopy(r, g->im, nullptr, &d);
            }
            x += g->advance;
        }
    }
    void button(int x, int y, int width, int h, string label, function<void()> fn,
                bool active = false, int size = 16) {
        SDL_Rect d{x, y, width, h};
        SDL_Point mouse{mx, my};
        bool over = SDL_PointInRect(&mouse, &d);
        buttons.push_back({d, fn});
        box(x, y, width, h, active ? (over ? 0xffdb94 : gold) : (over ? 0x415858 : mid));
        box(x, y, width, h, active ? gold : line, 255, true);
        if (active || over)
            box(x + 1, y + h - 3, width - 2, 2, active ? 0xbd8038 : gold);
        text(x + width / 2, y + (h - size) / 2 - 2, label, size, active ? bg : ink, 1);
    }
    int region(int x, int y) {
        return x >= 0 && x < M && y >= 0 && y < N ? mask.data[y * M + x] : 0;
    }
    int pick(int x, int y) {
        return x >= 0 && x < M && y >= T && y < T + N
                   ? region(int((x - ox) / zoom), int((y - T - oy) / zoom))
                   : 0;
    }
    void bake() {
        vector<C> pixels(M * N);
        Climate skies[61]{};
        for (int i = 1; i <= 60; i++)
            skies[i] = game.climate(w, i - 1);
        auto img = geo ? terrain.data : political.data;
        for (int y = 0; y < N; y++)
            for (int x = 0; x < M; x++) {
                int i = y * M + x, id = mask.data[i];
                C value = 0;
                bool front = false, edge = false, border = false, selected = false;
                if (id)
                    for (int delta : {-1, 1, -M, M}) {
                        int other =
                            (i + delta >= 0 && i + delta < M * N) ? mask.data[i + delta] : 0;
                        if (other != id) {
                            edge = true;
                            selected |= id == sel || other == sel;
                            if (other && game.war) {
                                int side = w.lands[id - 1].owner,
                                    otherSide = w.lands[other - 1].owner;
                                front |= (side == player && otherSide == game.enemy) ||
                                         (side == game.enemy && otherSide == player);
                            }
                            border |= other && w.lands[id - 1].owner != w.lands[other - 1].owner;
                        }
                    }
                if(!game.workshop.project) for (int j = 0; j < 3; j++) {
                    int k = img[i * 3 + j];
                    if (id) {
                        if (!geo) {
                            int dye = (w.states[w.lands[id - 1].owner].color >> (16 - 8 * j)) & 255;
                            k += int((dye - (j == 0   ? 206
                                             : j == 1 ? 183
                                                      : 140)) *
                                     .64 * min(1.0, k / 115.));
                        }
                        int snow = skies[id].snow;
                        if (snow > 0) {
                            int amount = clamp(snow + ((x * 13 + y * 11) % 23) - 11, 0, 100);
                            k += ((j == 2 ? 254 : 230) - k) * amount / (geo ? 145 : 225);
                        } else if (w.month >= 9 && w.month <= 11)
                            k += j == 0 ? 16 : j == 2 ? -16 : 0;
                        else if (skies[id].kind == 4)
                            k += j == 0 ? 22 : -7;
                        if (id == sel)
                            k += (j == 2 ? 4 : 37);
                        else if (id == hover)
                            k += 20;
                    }
                    value = value * 256 + clamp(k, 0, 255);
                }
                if(game.workshop.project){
                    int k=y/12*90+x/12;
                    value=cell26(*game.workshop.project,k,id?w.lands[id-1].owner:0,geo);
                    if(id&&(id==sel||id==hover))value=mix26(value,0xffdb94);
                }
                if (edge)
                    value = selected ? 0xffdf82 : border ? (front ? 0xa7251d : 0x33231e) : 0x59483b;
                pixels[i] = 0xff000000 | value;
            }
        SDL_UpdateTexture(atlas, nullptr, pixels.data(), 4 * M);
        dirty = false;
    }
    void castle(int x, int y, int owner, bool cap) {
        C color = w.states[owner].color;
        box(x - 14, y - 11, 28, 15, 0x382e27);
        box(x - 12, y - 10, 24, 12, 0xe9d5a5);
        for (int a : {-10, 0, 10}) {
            int h = a == 0 ? 21 : 15;
            box(x + a - 5, y - h, 10, h, 0x392d24);
            box(x + a - 4, y - h + 1, 8, h - 1, 0xf2dab0);
            box(x + a - 1, y - h + 4, 2, 4, 0x49362a);
            for (int k = 0; k < 6; k++)
                box(x + a - k, y - h - 5 + k, 1 + 2 * k, 1, color);
        }
        box(x - 3, y - 6, 6, 9, 0x493529);
        if (cap) {
            box(x, y - 42, 2, 17, 0x352e22);
            box(x + 2, y - 42, 23, 13, 0x382d21);
            box(x + 3, y - 41, 21, 11, color);
            if(game.workshop.project)flag26(game.workshop.project->realms[owner],x+3,y-41,1);
            else text(x + 13, y - 43, "✦", 12, gold, 1);
        }
    }
    void mapview() {
        if (dirty)
            bake();
        SDL_Rect clip{0, T, M, N};
        SDL_RenderSetClipRect(r, &clip);
        SDL_Rect d{int(ox), T + int(oy), int(M * zoom), int(N * zoom)};
        SDL_RenderCopy(r, atlas, nullptr, &d);
        for (auto& p : w.lands) {
            int x = ox + p.x * zoom, y = T + oy + p.y * zoom;
            bool cap = p.id == w.states[p.owner].capital;
            village(p);
            bool occupied = find(game.held.begin(), game.held.end(), p.id) != game.held.end() ||
                            find(game.lost.begin(), game.lost.end(), p.id) != game.lost.end();
            castle(x, y, occupied ? (p.owner == player ? game.enemy : player) : p.owner, cap);
            if (occupied) {
                box(x - 19, y - 22, 38, 28, gold, 255, true);
                text(x + 20, y - 25, "⚔", 15, gold);
            }
            if (game.line.place[p.id - 1].illness >= 0) {
                box(x - 32, y - 23, 19, 19, 0x972d35);
                box(x - 25, y - 20, 5, 13, ink);
                box(x - 29, y - 16, 13, 5, ink);
            }
            int size = zoom > 1.3 ? (cap ? 18 : 16) : (cap ? 14 : 12);
            auto label=game.workshop.project?clip26(p.name,zoom>1.3?19:14):p.name;
            text(x + 1, y + 9, label, size, 0xffe6bd, 1, true);
            text(x, y + 8, label, size, 0x261e19, 1, true);
        }
        routes();
        SDL_RenderSetClipRect(r, nullptr);
    }
    void reset() {
        ox = oy = 0;
        zoom = 1;
    }
    void move() {
        ox = clamp(ox, M * (1 - zoom), 0.);
        oy = clamp(oy, N * (1 - zoom), 0.);
    }
    void magnify(double factor, int x, int y) {
        double z = clamp(zoom * factor, 1., 3.);
        ox = x - (x - ox) * z / zoom;
        oy = y - (y - oy) * z / zoom;
        zoom = z;
        move();
    }
    Campaign game;
#include "court.inc"
    Field field;
    bool chronicle = false, halt = false;
    string num(int x) {
        return (x >= 0 ? "+" : "") + to_string(x);
    }
    bool modal() {
        return panel || chronicle || game.event >= 0 || !game.report.empty() || game.finished;
    }
    void start(int h) {
        if(!original26.empty())copy(original26.begin(),original26.end(),mask.data);
        travel.reset();
        page20 = Closed;
        heroClear();
        practice = false;
        island = 1;
        drill = false;
        field.cam = {};
        resumeWard = false;
        selecting = false;
        demands.clear();
        w = World(seed);
        game = Campaign(seed);
        cinema = -1;
        ledger = 0;
        game.start(w, h);
        for (int y = 1; y < N; y++)
            for (int x = 1; x < M; x++) {
                int a = region(x, y);
                for (int b : {region(x - 1, y), region(x, y - 1)})
                    if (a && b && a != b)
                        game.near[a][b] = game.near[b][a] = true;
            }
        panel = 0;
        for (auto& p : w.lands) {
            int i = p.id - 1;
            tx[i] = p.x + 36;
            ty[i] = p.y - 36;
            int best = -1;
            for (int dx : {-42, 42, 0, -34, 34, -53, 53})
                for (int dy : {-39, 52, -29, 46}) {
                    int x = p.x + dx, y = p.y + dy;
                    if (region(x, y) != p.id || (!dx && dy < 0))
                        continue;
                    int score = 0;
                    for (int a = -22; a <= 22; a += 4)
                        for (int b = -19; b <= 19; b += 4)
                            score += region(x + a, y + b) == p.id;
                    if (score > best) {
                        best = score;
                        tx[i] = x;
                        ty[i] = y;
                    }
                }
        }
        player = game.player;
        sel = w.states[player].capital;
        timer = {};
        timer.fraction = 8. / 24;
        hall = resumeStreet = false;
        pace = 1;
        decreeMessage.clear();
        menu = chronicle = halt = geo = drag = false;
        started = dirty = true;
        reset();
    }
    int page = 0, ledger = 0;
    Campaign preview{seed};
    double moment = 0, cinema = -1;
    string effect(int h) {
        static string names[] = {
            "−1 к потерям за раунд", "+3 пошлины с города",           "+3 к удару в атаке",
            "Поход за 25 монет",     "Наём дешевле на 20%",           "+3 дерева в месяц",
            "Мир дешевле на 35",     "Ответ врага на 2 раунда позже", "+4 к урону при натиске",
            "−6 стресса в месяц",    "−3 к потерям в обороне",        "Стройки дешевле на 25"};
        return names[h];
    }
#include "army.inc"
#include "legacy.inc"
#include "palace.inc"
#include "planner.inc"
#include "townhall.inc"
#include "atlas.inc"
#include "sound.inc"
#include "dynasty.inc"
#include "marshal.inc"
#include "exchange.inc"
#include "admiralty.inc"
#include "synod.inc"
#include "expedition.inc"
#include "hero_ui.inc"
#include "reborn_ui.inc"
#include "crown.inc"
#include "trek.inc"
#include "armory.inc"
#include "diet.inc"
#include "voyage.inc"
#include "journal.inc"
#include "workshop.inc"
#include "reforge.inc"
    bool showFPS = false;
    void graphics(bool save) {
        if (testing || music.settings.empty())
            return;
        auto path = music.settings.parent_path() / "graphics.cfg";
        if (save)
            ofstream(path) << field.detail << " " << showFPS<<" "<<field.range21<<" "<<field.occlusion21;
        else {
            int k;
            bool v;
            ifstream file(path);if (file >> k >> v) {
                field.detail = clamp(k, 0, 2);
                showFPS = v;
                if(file>>k>>v){field.range21=clamp(k,0,2);field.occlusion21=v;}
            }
        }
    }
    void menuview() {
        if (gallery) {
            tourView();
            return;
        }
        if (soundMenu) {
            audioPanel();
            return;
        }
        if (!selecting) {
            home();
            return;
        }
        box(0, 0, W, H, 0x081518, 178);
        box(90, 53, 1260, 820, bg);
        box(101, 64, 1238, 798, 0x94744c, 255, true);
        text(720, 86, "Пепельные короны", 40, gold, 1, true);
        text(720, 153, "ЭЙРАВЕЛЬ    /    847 ГОД      •      ШЕСТЬ ДЕРЖАВ", 16, dim, 1);
        for (int i = 0; i < 6; i++) {
            int x = 133 + (i % 3) * 396, y = 205 + i / 3 * 66;
            button(x, y, 380, 55, w.states[i].name, [this, i] { page = i; }, i == page, 19);
            box(x, y, 9, 55, w.states[i].color);
        }
        auto& f = w.states[page];
        text(720, 353,
             f.law + "    •    Налоги +" + to_string(f.bonus) + "%    •    Вера: " + f.faith, 18,
             gold, 1);
        for (int k : {0, 1}) {
            int h = 2 * page + k, x = 138 + 592 * k;
            auto& l = preview.leaders[h];
            box(x, 404, 572, 287, mid);
            portrait(h, x + 18, 423, 128);
            text(x + 165, 421, l.name, 25, ink, 0, true);
            text(x + 165, 465, l.talent, 19, gold);
            text(x + 165, 499, effect(h), 17, dim);
            text(x + 20, 574,
                 "Дипл.  " + to_string(l.skills[0]) + "      Война  " + to_string(l.skills[1]) +
                     "      Казна  " + to_string(l.skills[2]) + "      Тайны  " +
                     to_string(l.skills[3]) + "      Бой  " + to_string(l.skills[4]),
                 16);
            button(
                x + 18, 622, 536, 49,
                "Играть   •   " + to_string(120 + l.troops) + " воинов   /   " +
                    to_string((page == 0   ? 480
                               : page == 1 ? 390
                                           : 420 + page * 15) +
                              l.gold) +
                    " зол.",
                [this, h] { start(h); }, true, 18);
        }
        button(
            149, 736, 367, 50, "Перебросить навыки",
            [this] {
                seed = seed * 1664525u + 1013904223u;
                preview = Campaign(seed);
            },
            false, 18);
        text(719, 746, "Мир " + to_string(seed), 17, dim, 1);
        button(918, 736, 365, 50, "В главное меню", [this] { selecting = false; }, false, 18);
        text(720, 811, "При выборе правителя начнётся новая партия", 15, dim, 1);
    }
    void showTown(bool capture) {
        auto& p = w.lands[sel - 1];
        auto& t = game.towns[sel - 1];
        auto scene = game.streetView(w, sel - 1, hour());
        field.town(t, p, w.states[capture ? game.victor : p.owner].color,
                   capture ? w.states[game.oldOwner].color : 0, moment,
                   capture ? min(1., cinema / 4.) : -1, game.climate(w, sel - 1), w.month,
                   game.wards[sel - 1], false, game.palisades[sel - 1], scene);
        precipitation(game.climate(w, sel - 1));
        box(0, 0, W, 92, bg, 243);
        box(0, 92, W, 2, gold);
        text(34, 17, t.name, 30, gold, 0, true);
        text(1021, 34, skyName(game.climate(w, sel - 1)), 18, ink, 1);
        text(36, 58, p.name + "   /   " + p.terrain, 16, dim);
        text(685, 15, capture ? "Смена знамени" : Field::landmarkTitle(p), 22, ink, 1, true);
        text(685, 53,
             w.states[p.owner].name + "   •   Ветер " + to_string(game.climate(w, sel - 1).wind) +
                 " км/ч",
             15, dim, 1);
        button(
            1198, 24, 202, 45, capture ? "К итогам" : "К рынку  Esc",
            [this, capture] {
                if (capture)
                    cinema = -1;
                else
                    openPanel(1);
            },
            true);
        box(0, 855, W, 75, bg, 240);
        if (capture) {
            text(720, 874, w.states[game.victor].name + "    •    Временная оккупация", 22, gold,
                 1);
            box(0, 855, int(W * min(1., cinema / 4.)), 3, gold);
        } else {
            townHall(scene);
            text(32, 874,
                 "WASD — движение    •    Q / E — поворот    •    Колесо — масштаб   "
                 " •    ↑ ↓ — наклон",
                 17, ink);
            button(856, 866, 199, 46, "Квартал", [this] { openWard(); });
            text(1405, 874,
                 "Поля " + to_string(t.level[0]) + "    Лес " + to_string(t.level[1]) +
                     "    Кузница " + to_string(t.level[2]),
                 17, gold, 2);
        }
    }
    void beginCapture() {
        if (game.captured) {
            cinema = 0;
            field.angle = -.6;
            field.dist = 32;
            field.tilt = .45;
            field.focusX = 0;
            field.focusZ = 2.9;
        }
    }
    void update(double dt) {
        if(page26||console26){moment+=dt;return;}
        if(panel==34){moment+=dt;return;}
        if(panel==33){move24(dt);return;}
        if(travel){move21(dt);return;}
        if (page20 != Closed) {
            moment += dt;
            return;
        }
        if (settings19 || page20 != Closed)
            return;
        if (!menu && (panel == 28 || panel == 29)) {
            moment += dt;
            step19(dt);
            return;
        }
        if (menu) {
            if (gallery) {
                moment += dt;
                if (tourRuns)
                    tourHour = fmod(tourHour + dt * .44, 24.);
                auto keys = SDL_GetKeyboardState(nullptr);
                orbit += dt * (.068 + keys[SDL_SCANCODE_Q] - keys[SDL_SCANCODE_E]);
            }
            return;
        }
        moment += dt;
        if (game.road.mode != quest::Map) {
            heroUpdate(dt);
            return;
        }
        if (panel == 24) {
            navalStep(dt);
            return;
        }
        if (cinema >= 0) {
            cinema += dt;
            field.angle += dt * .32;
            if (cinema >= 4.5)
                cinema = -1;
            return;
        }
        if (panel == 22 && tabTrade == 5) {
            auto keys = SDL_GetKeyboardState(nullptr);
            portYaw += dt * (.037 + keys[SDL_SCANCODE_E] - keys[SDL_SCANCODE_Q]);
        }
        if (panel == 4) {
            auto keys = SDL_GetKeyboardState(nullptr);
            field.angle += (keys[SDL_SCANCODE_E] - keys[SDL_SCANCODE_Q]) * dt * 1.4;
            field.tilt = clamp(
                field.tilt + (keys[SDL_SCANCODE_UP] - keys[SDL_SCANCODE_DOWN]) * dt * .5, .29, .86);
            double v = dt * 13, dx = v * (keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A]),
                   dz = v * (keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S]);
            field.focusX =
                clamp(field.focusX + cos(field.angle) * dx + sin(field.angle) * dz, -46., 19.);
            field.focusZ =
                clamp(field.focusZ - sin(field.angle) * dx + cos(field.angle) * dz, -17., 17.);
        }
        if (menu || (modal() && panel != 17 && panel != 4))
            return;
        if (game.b.land) {
            fieldCamera(dt);
            if (!halt)
                game.fight(w, dt);
            if (!game.b.land) {
                beginCapture();
                dirty = true;
                timer.paused = true;
            }
            return;
        }
        if (timer.paused)
            return;
        int visiting = panel == 17 || panel == 4 ? panel : 0;
        if (visiting)
            panel = 0;
        timer.fraction += dt * (visiting == 4 ? pace / 96. : double(1 << (timer.speed - 1)));
        while (timer.fraction >= 1) {
            timer.fraction--;
            int revision = game.revision, offer = game.offer;
            int destination = game.atlas.destination, outcome = game.oathbook.outcome;
            game.day(w);
            if (game.ocean.clash.active()) {
                seaBattle(false);
                timer.fraction = 0;
                return;
            }
            if (game.ops.notice) {
                game.ops.notice = 0;
                dirty = true;
                openPanel(12);
            }
            if (game.revision != revision || w.elapsed % 7 == 0 || w.day == 1)
                dirty = true;
            if (w.day == 1)
                saveSlot(0);
            if (!game.b.land && game.event < 0 && game.offer > offer)
                council(8);
            if (game.line.alarm && !modal() && !game.b.land)
                openPanel(16);
            if (!visiting && !modal() && !game.b.land &&
                ((destination >= 0 && game.atlas.destination < 0) ||
                 outcome != game.oathbook.outcome)) {
                if (destination >= 0)
                    sel = destination + 1;
                timer.paused = true;
                timer.fraction = 0;
                dirty = true;
                if (game.oathbook.mode > 0)
                    book20();
                music.play(Music::Ribbon, .45f);
                return;
            }
            if (game.b.land || modal()) {
                // Marches finish during the last day's travel, at a repeatable hour.
                timer.fraction = game.b.land ? (6 + (w.elapsed + game.b.land) % 15) / 24. : 0;
                timer.paused = true;
                drag = false;
                halt = game.b.land != 0;
                if (halt)
                    resetBattleCamera();
                if (game.b.land) {
                    sel = game.b.land;
                    dirty = true;
                }
                break;
            }
        }
        if (visiting) {
            if (game.event >= 0) {
                resumeWard = visiting == 17;
                resumeStreet = visiting == 4;
            } else if (!modal() && !game.b.land)
                panel = visiting;
        }
    }
    void battleview() {
        auto& b = game.b;
        field.draw(b, player, game.enemy, w, game, hour());
        precipitation(game.climate(w, b.land - 1));
        if (field.cam.clean)
            return;
        flagsView();
        orderBar();
#include "tactical.inc"
    }
    void popup() {
        buttons.clear();
        box(0, 0, W, H, 0x051216, 167);
        box(245, 193, 950, 543, bg);
        box(254, 202, 932, 525, gold, 255, true);
        auto& g = game;
        if (g.event >= 0) {
            auto& s = g.stories[g.event];
            auto& p = w.lands[g.site];
            text(720, 235, "ВЕСТИ ИЗ ПРОВИНЦИИ    /    " + p.name, 18, dim, 1);
            text(720, 284, s.title, 35, gold, 1, true);
            text(720, 350, s.body, 20, ink, 1);
            crown(player, 279, 218, 87);
            for (int i : {0, 1}) {
                auto& c = s.options[i];
                int y = 411 + i * 135;
                bool ok = w.states[player].gold + c.gold >= 0 && g.troops[player] + c.troops >= 0;
                if (ok)
                    button(
                        337, y, 766, 54, c.label,
                        [this, i] {
                            if (game.choose(w, i)) {
                                if (resumeStreet) {
                                    panel = 4;
                                    resumeStreet = false;
                                }
                                if (resumeWard) {
                                    panel = 17;
                                    resumeWard = false;
                                }
                                timer.paused = false;
                                if (game.offer >= 2)
                                    council(8);
                            }
                        },
                        false, 20);
                else
                    text(720, y + 10, c.label + " • недостаточно ресурсов", 18, dim, 1);
                text(720, y + 62,
                     "Казна " + num(c.gold) + "     •     Лояльность " + num(c.loyalty) +
                         "     •     Воины " + num(c.troops),
                     16, gold, 1);
                text(720, y + 87,
                     "Стресс " + num(g.tension(c)) + "    •    Слава " + num(g.prestige(c)) +
                         "    •    Через 60 дней лояльность " + num(c.future),
                     15, dim, 1);
            }
            text(720, 683, "После решения время продолжит идти", 16, dim, 1);
        } else if (chronicle) {
            text(720, 227, "Летопись", 29, gold, 1, true);
            int y = 288;
            for (auto& s : g.log) {
                text(298, y, s, 17);
                y += 36;
            }
            button(540, 648, 360, 48, "К карте", [this] { chronicle = false; }, true);
        } else {
            auto& b = g.b;
            bool won = g.finished ? w.states[player].capital != 0 : g.victor == player;
            text(720, 262,
                 g.finished ? (won ? "Континент объединён" : "Держава пала")
                            : (won ? "Победа" : "Поражение"),
                 38, gold, 1, true);
            text(720, 340, g.report, 24, ink, 1);
            if (g.staff.last.land) {
                auto& v = g.staff.last;
                text(720, 389,
                     "Раунды  " + to_string(v.rounds) + "    •    Взято в плен  " +
                         to_string(v.captured) + "    •    Победы короны  " +
                         to_string(g.staff.victories[player]),
                     16, gold, 1);
            }
            for (int i : {player, g.enemy})
                text(720, 435 + 52 * (i != player),
                     w.states[i].name + "    •    потери " + to_string(b.initial[i] - b.men[i]) +
                         "    •    в строю " + to_string(b.men[i]),
                     20, ink, 1);
            if (!g.finished && g.clash.sides[player].wings[1].initial > 0) {
                string names[] = {"Левый фланг", "Центр", "Правый фланг"};
                for (int j = 0; j < 3; j++) {
                    auto& wing = g.clash.sides[player].wings[j];
                    int x = 465 + 255 * j;
                    text(x, 547,
                         names[j] + "    " + to_string(wing.count()) + " / " +
                             to_string(wing.initial),
                         16, wing.morale ? green : 0xe08163, 1);
                    box(x - 97, 575, 194, 5, line);
                    box(x - 97, 575, 194 * wing.count() / max(1, wing.initial), 5,
                        wing.morale ? green : 0xe08163);
                }
            }
            button(
                528, 616, 384, 52,
                (drill || g.finished) ? "Главное меню"
                : g.offer             ? "Обсудить договор"
                                      : "Вернуться на карту",
                [this] {
                    if (drill) {
                        endExercise();
                        return;
                    }
                    game.report.clear();
                    if (game.finished) {
                        menu = true;
                        slots();
                    } else if (game.offer)
                        council(8);
                },
                true);
        }
    }
    void cabinet(Province& p) {
        auto& g = game;
        int a = g.war ? g.enemy : p.owner;
        box(1108, 495, 303, 1, line);
        text(1108, 512,
             string(g.commandSecond ? "II" : "I") + " армия   " +
                 to_string(g.fieldSize(player, g.commandSecond)) + " из " +
                 to_string(g.troops[player]),
             16, gold, 0, true);
        if (g.second.pos)
            button(
                1350, 505, 60, 36, g.commandSecond ? "→ I" : "→ II",
                [this] { game.commandSecond = !game.commandSecond; }, false, 15);
        text(1108, 548,
             "Жалованье " + to_string(g.wagesFor(player)) + "   •   Провиант " +
                 to_string(g.commandSecond ? g.second.food : g.ops.army[player].food),
             16, dim);
        button(1108, 584, 184, 40, "Армия и набор", [this] { openPanel(10); }, false, 17);
        button(1299, 584, 112, 40, "Обоз", [this] { openPanel(11); });
        for (auto& c : g.ops.columns)
            if (g.war && c.side == g.enemy && !c.kind && c.type && !c.route.empty()) {
                text(1108, 664, "Враг идёт на " + w.lands[c.route.back() - 1].name, 15, 0xff9070);
            }
        text(1108, 642,
             g.war ? "Война   /   " + w.states[a].name
                   : (a == player ? "Выберите соседа на карте"
                                  : "Войска соседа    " + to_string(g.troops[a])),
             15);
        if (!g.war) {
            if (a == player || !g.border(w, player, sel))
                text(1108, 699, "Нужна земля на вашей границе", 16, dim);
            else if (g.busy(a))
                text(1108, 699, "Держава уже ведёт войну", 16, dim);
            else if (g.link(player, a).pact > w.elapsed)
                text(1108, 699, "Действует пакт о ненападении", 16, dim);
            else if (w.elapsed < g.truce)
                text(1108, 699, "Перемирие ещё " + to_string(g.truce - w.elapsed) + " дн.", 17,
                     gold);
            else if (w.states[player].gold >= 60)
                button(
                    1108, 688, 303, 44, "Объявить войну   •   60 зол.",
                    [this] {
                        game.declare(w, w.lands[sel - 1].owner);
                        dirty = true;
                        timer.paused = true;
                    },
                    true);
            else
                text(1108, 701, "Для войны нужно 60 зол.", 16, dim);
        } else {
            button(
                1108, 688, 303, 40, g.offer ? "Предложение мира" : "Мирный договор",
                [this] { council(8); }, g.offer > 0);
        }
        auto& f = g.commandSecond ? g.second : g.ops.army[player];
        string hint = "Выберите землю для похода";
        if (g.commandSecond ? g.marchingSecond() : g.moving(player)) {
            for (auto& c : g.ops.columns)
                if (c.kind == (g.commandSecond ? 3 : 0) && c.side == player && !c.route.empty())
                    hint = "Марш • " + w.lands[c.route.back() - 1].name;
        } else if (f.training >= 0)
            hint = "Учения • ещё " + to_string(f.until - w.elapsed) + " дн.";
        else if (sel == f.pos)
            hint = "Армия здесь • " + p.name;
        else if (!g.commandSecond && g.incoming())
            hint = "Ждём ещё " + to_string(g.incoming()) + " бойцов";
        else if (p.owner == player || (g.war && p.owner == g.enemy)) {
            if (p.owner != player && find(g.held.begin(), g.held.end(), p.id) != g.held.end())
                hint = "Земля уже занята";
            else if (p.owner != player && w.elapsed < g.ready)
                hint = "Отдых ещё " + to_string(g.ready - w.elapsed) + " дн.";
            else if (p.owner != player && !g.border(w, player, sel))
                hint = "Нет общей границы";
            else {
                button(
                    1108, 751, 303, 49,
                    p.owner == player
                        ? "Переместить армию"
                        : string(g.fort(w, sel) ? "В осаду   •   " : "В поход   •   ") +
                              to_string(g.marchCost()) + " зол.",
                    [this] { marchOrder(); }, true, 17);
                hint = "";
            }
        }
        text(1108, 761, hint, 15, gold);
        button(1108, 817, 145, 39, "Письма " + to_string(g.letters.size()), [this] { council(7); });
        button(1261, 817, 150, 39, "Летопись", [this] { council(9); });
    }
    void frame() {
        drawScreen();
        overlays26();
        if (showFPS) {
            static Uint64 since = SDL_GetPerformanceCounter();
            static int n = 0, fps = 0;
            ++n;
            auto elapsed =
                double(SDL_GetPerformanceCounter() - since) / SDL_GetPerformanceFrequency();
            if (elapsed >= .6) {
                fps = int(n / elapsed + .5);
                n = 0;
                since = SDL_GetPerformanceCounter();
            }
            box(1354, 0, 86, 20, 0x101819, 225);
            text(1397, 1, to_string(fps) + " FPS", 13, green, 1);
        }
    }
    void drawScreen() {
        soundscape();
        buttons.clear();
        pen(bg);
        SDL_RenderClear(r);
        if(editing27){desk27();return;}
        if(page26){view26();return;}
        if(panel==34){legendsView();return;}
        if(panel==33){passageView();return;}
        if(panel==32){stateView();return;}
        if(panel==31){forgeView();return;}
        if(travel){landscape21();return;}
        if (settings19) {
            controls19();
            return;
        }
        if (page20 == Title) {
            title20();
            return;
        }
        if (page20 == Setup) {
            setup20();
            return;
        }
        if (page20 == Journal) {
            journal20();
            return;
        }
        if (!menu && (panel == 28 || panel == 29)) {
            boardView19();
            return;
        }
        if (menu) {
            if (dirty)
                bake();
            SDL_RenderCopy(r, atlas, nullptr, nullptr);
            menuview();
            return;
        }
        if (panel == 27) {
            discoveryView();
            return;
        }
        if (panel == 26) {
            rescueView();
            return;
        }
        if (game.road.mode != quest::Map) {
            heroView();
            return;
        }
        if (panel == 16 && game.line.alarm == 4) {
            game.line.alarm = 0;
            palaceDoor();
        }
        if (panel == 25) {
            synodView();
            return;
        }
        if (panel == 23) {
            navalOffice();
            return;
        }
        if (panel == 24) {
            navalScene();
            return;
        }
        if (panel == 22) {
            exchangeView();
            return;
        }
        if (panel == 21) {
            marshalView();
            return;
        }
        if (panel >= 18) {
            dynastyView();
            return;
        }
        if (panel == 17) {
            planningView();
            return;
        }
        if (panel == 4 || cinema >= 0) {
            showTown(cinema >= 0);
            return;
        }
        if (game.b.land) {
            battleview();
            return;
        }
        mapview();
        if (!modal()) {
            auto& o = game.oathbook;
            string label = tr("Журнал", "Journal", "Denník") + "   K";
            if (o.mode == 1)
                label += "   /   " + to_string(o.chapter) + " • 6";
            if (o.mode >= 2)
                label += "   /   " + to_string(game.objective(w)) + " • " + to_string(o.target);
            button(
                425, 101, 194, 41, label, [this] { book20(); },
                o.mode == 1 && game.objective(w) > 0, 16);
            button(300,101,118,41,tr("Легенды   F8","Legends   F8","Legendy   F8"),[this]{open25();},false,16);
            button(761,101,111,41,tr("Арсенал   F4","Armoury   F4","Zbrojnica   F4"),[this]{openForge();},false,17);
            button(878,101,110,41,tr("Совет   F6","Council   F6","Rada   F6"),[this]{openDiet();},false,17);
            button(994,101,79,41,tr("Море F7","Sea F7","More F7"),[this]{voyage24();},false,15);
            if(game.atlas.destination<0)button(628,101,126,41,tr("В путь    F3","Explore    F3","Na cestu    F3"),[this]{walkOut();},false,17);
            if (game.atlas.destination >= 0)
                text(633, 111,
                     "→ " + w.lands[game.atlas.destination].name + "   " +
                         to_string(game.atlas.arrival - w.elapsed),
                     17, ink);
            button(
                12, 101, 102, 41, tr("Мир", "World", "Svet") + "   " + hot19(1),
                [this] { board19(true); }, true, 17);
            button(
                121, 101, 172, 41, tr("Строительство", "Build", "Výstavba") + "   " + hot19(0),
                [this] { board19(false); }, false, 16);
        }
        auto& f = w.states[player];
        auto& p = w.lands.at(sel - 1);
        auto& own = w.states[p.owner];
        static const string months[] = {"января",   "февраля", "марта",  "апреля",
                                        "мая",      "июня",    "июля",   "августа",
                                        "сентября", "октября", "ноября", "декабря"};
        box(0, T - 2, W, 2, 0xa38a5b);
        box(0, T + N, W, 1, line);
        button(14, 18, 146, 45, "Дома", [this] { council(5); });
        button(168, 18, 166, 45, "Дипломатия", [this] { council(6); });
        box(350, 16, 1, 48, line);
        crown(player, 359, 9, 62);
        buttons.push_back({{356, 5, 316, 68}, [this] { openPanel(2); }});
        text(431, 10, game.leaders[game.hero].name, 20);
        text(431, 40, f.name, 15, dim);
        text(686, 10, "КАЗНА", 14, dim);
        text(686, 32, to_string(f.gold), 23, gold, 0, true);
        int net = game.income(w);
        text(825, 6, "ПРОГНОЗ / МЕС.", 14, dim);
        text(825, 23, num(net), 23, net < 0 ? red7 : green, 0, true);
        if (!game.line.history.empty()) {
            auto actual = game.line.history.back();
            text(825, 53, string("Было  ") + (actual >= 0 ? "+" : "") + to_string(actual), 14,
                 actual < 0 ? red7 : green);
        }
        buttons.push_back({{683, 4, 270, 66}, [this] { openPanel(3); }});
        text(1111, 48, dial(hour()), 15, dim, 1);
        text(1111, 16, to_string(w.day) + " " + months[w.month - 1] + " " + to_string(w.year), 20,
             ink, 1);
        button(
            1243, 18, 170, 45, timer.paused ? "Продолжить" : "Пауза",
            [this] { timer.paused = !timer.paused; }, timer.paused, 18);
        box(M, T, 1, N, line);
        box(1108, 116, 7, 55, own.color);
        button(1204, 94, 101, 35,
               game.road.captive ? "Плен  R" : tr("Герой ", "Hero ", "Hrdina ") + hot19(6),
               [this] { takeRoad(); });
        button(1311, 94, 100, 35, tr("Вера   F", "Faith  F", "Viera  F"), [this] { faithDoor(); });
        button(
            1108, 94, 90, 35, tr("Эпохи ", "Ages ", "Vek ") + hot19(2), [this] { chartDoor(); },
            true, 15);
        text(1128, 134, p.name, 26, ink, 0, true);
        button(
            1108, 182, 303, 41, "Городок  •  " + game.towns[sel - 1].name, [this] { openPanel(1); },
            false, 17);
        box(1108, 234, 300, 1, line);
        auto row = [&](int y, string name, string val, C c = ink) {
            text(1108, y, name, 17, dim);
            text(1411, y, val, 17, c, 2);
        };
        auto sky = game.climate(w, sel - 1);
        row(246, p.terrain, skyName(sky));
        int sick = game.line.place[sel - 1].illness;
        button(
            1108, 462, 303, 29,
            sick >= 0 ? game.diseases[sick].name + " • Управа"
                      : "Здоровье   /   Снег " + to_string(sky.snow) + "%",
            [this] { openPanel(15); }, sick >= 0, 15);
        row(283, "Население", to_string(p.pop));
        row(315, "Лояльность", to_string(p.loyalty) + "%", green);
        row(347, p.resource, p.building);
        if (player == p.owner) {
            button(1108, 391, 45, 38, "−", [this] { rate(-1); });
            button(1366, 391, 45, 38, "+", [this] { rate(1); });
        }
        text(1258, 395, "Подать " + to_string(p.rate) + "%", 18, gold, 1);
        row(434, "Сбор в месяц", "+" + to_string(w.tax(p)) + " зол.");
        cabinet(p);
        button(
            20, 888, 144, 31, "Владения",
            [this] {
                geo = false;
                dirty = true;
            },
            !geo);
        button(
            171, 888, 142, 31, "Местность",
            [this] {
                geo = true;
                dirty = true;
            },
            geo);
        button(341, 888, 40, 31, "−", [this] { magnify(.8, 540, 396); });
        button(386, 888, 82, 31, to_string(int(zoom * 100)) + "%", [this] { reset(); });
        button(473, 888, 40, 31, "+", [this] { magnify(1.25, 540, 396); });
        button(
            529, 888, 148, 31,
            game.bloodline.wars[player].rival < 0
                ? tr("Двор 3D   ", "Court   ", "Dvor   ") + hot19(5)
                : "Мятеж   C",
            [this] { palaceDoor(); }, game.bloodline.wars[player].rival >= 0);
        button(684, 888, 118, 31, "Торговля", [this] { marketDoor(); }, true);
        button(811, 888, 100, 31, tr("Флот  ", "Fleet  ", "Flotila ") + hot19(3),
               [this] { seaDoor(); });
        text(945, 892, timer.paused ? "Пауза" : "×" + to_string(1 << (timer.speed - 1)), 14, gold,
             1);
        for (int i = 1; i <= 5; i++)
            button(
                930 + i * 50, 887, 44, 33, to_string(i), [this, i] { timer.speed = i; },
                timer.speed == i);
        button(1282, 887, 130, 33, "Меню  Esc", [this] {
            menu = true;
            slots();
        });
        if (panel == 13 || panel == 14)
            lineView();
        else if (panel == 15)
            healthView();
        else if (panel == 16) {
            bool succession = game.line.alarm == 1, intrigue = game.line.alarm == 3;
            buttons.clear();
            box(0, 0, W, H, bg, 190);
            box(231, 237, 978, 456, bg);
            box(241, 247, 958, 436, gold, 255, true);
            crown(player, 300, 322, 153);
            text(492, 326,
                 succession ? "Смена правителя"
                 : intrigue ? "Угроза короне"
                            : "Вести лекарей",
                 30, gold, 0, true);
            text(492, 392, game.line.herald, 17);
            text(492, 443,
                 succession ? "Земли и войска перешли преемнику."
                 : intrigue ? "Заручитесь поддержкой знати или начните расследование."
                            : "Проверьте здоровье двора и заражённые земли.",
                 17, dim);
            button(309, 552, 401, 52,
                   succession ? "К родословной"
                   : intrigue ? "В совет"
                              : "Открыть управу",
                   [this, succession, intrigue] {
                       game.line.alarm = 0;
                       if (intrigue) {
                           council(5);
                           member = max(0, game.line.conspirator);
                           panel = 14;
                       } else if (succession) {
                           council(5);
                           panel = 13;
                           treePage = 0;
                       } else
                           openPanel(15);
                   });
            button(
                739, 552, 382, 52, "Продолжить",
                [this] {
                    game.line.alarm = 0;
                    panel = 0;
                    timer.paused = false;
                },
                true);
        } else if (panel == 10)
            barracks();
        else if (panel == 11)
            tradeView();
        else if (panel == 12) {
            buttons.clear();
            box(0, 0, W, H, bg, 180);
            box(270, 241, 900, 450, bg);
            box(280, 251, 880, 430, gold, 255, true);
            crown(game.enemy, 351, 323, 149);
            text(540, 328, "Объявлена война", 32, gold, 0, true);
            text(540, 389,
                 w.states[game.enemy].name + "   •   " + to_string(game.troops[game.enemy]) +
                     " воинов",
                 22);
            text(540, 443, "Враг готовит поход. Проверьте границы.", 18, dim);
            button(
                380, 550, 322, 54, "Открыть карту",
                [this] {
                    panel = 0;
                    game.ops.notice = 0;
                },
                true, 19);
            button(736, 550, 322, 54, "Военный совет", [this] {
                game.ops.notice = 0;
                openPanel(10);
            });
        } else if (panel >= 5)
            palace();
        else if (panel)
            dashboard();
        else if (modal())
            popup();
    }
    void rate(int d) {
        w.set_rate(player, sel, w.lands[sel - 1].rate + d);
    }
    void click(int x, int y) {
        SDL_Point pt{x, y};
        for (auto& b : buttons)
            if (SDL_PointInRect(&pt, &b.d)) {
                music.variation(Music::Click27, .37f);
                auto fn = b.action;
                buttons.clear();
                fn();
                return;
            }
        if (settings19 || page20 != Closed)
            return;
        if (!menu && (panel == 28 || panel == 29)) {
            point19(x, y);
            return;
        }
        if (!menu && panel == 17 && x < 1020 && y >= 90 && y < 754) {
            selectLot(Field::lotAt(x, y, yaw));
            return;
        }
        if (!menu && !modal() && !game.b.land && pick(x, y)) {
            sel = pick(x, y);
            dirty = true;
        }
    }
    void event(const SDL_Event& e) {
        if (e.type == SDL_AUDIODEVICEREMOVED && !e.adevice.iscapture &&
            e.adevice.which == music.device) {
            music.open(!testing);
            return;
        }
        if (e.type == SDL_AUDIODEVICEADDED && !e.adevice.iscapture && !music.device) {
            music.open(!testing);
            return;
        }
        if(input27(e)||input26(e))return;
        if(input25(e)||input24(e)||stateInput(e)||forgeInput(e)||input21(e))return;
        if (input20(e))
            return;
        if (input19(e))
            return;
        if (!menu && game.road.mode != quest::Map && e.type != SDL_QUIT) {
            roadEvent(e);
            return;
        }
        if (!menu && e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym == SDLK_r &&
            !modal() && !game.b.land && cinema < 0) {
            takeRoad();
            return;
        }
        if (!menu && game.b.land && !game.clash.siege && e.type == SDL_KEYDOWN && !e.key.repeat &&
            e.key.keysym.sym == SDLK_g) {
            takeRoad();
            return;
        }
        if (!menu && e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym == SDLK_u &&
            !modal() && !game.b.land && cinema < 0) {
            chartDoor();
            return;
        }
        if (!menu && panel == 25) {
            if (e.type == SDL_MOUSEWHEEL)
                naveScale = clamp(naveScale - e.wheel.y * .06, .75, 1.35);
            if (e.type == SDL_KEYDOWN) {
                auto key = e.key.keysym.sym;
                if (key == SDLK_ESCAPE && wideNave) {
                    wideNave = false;
                    return;
                }
                if (key == SDLK_q || key == SDLK_e)
                    naveYaw = clamp(naveYaw + (key == SDLK_q ? -.12 : .12), -1.6, 1.6);
            }
        }
        if (!menu && panel == 24) {
            if (e.type == SDL_MOUSEBUTTONDOWN ||
                (e.type == SDL_KEYDOWN && e.key.keysym.sym != SDLK_ESCAPE))
                msg.clear();
            if (e.type == SDL_MOUSEWHEEL)
                seaZoom = clamp(seaZoom - 4 * e.wheel.y, 28., 110.);
            if (e.type == SDL_MOUSEMOTION) {
                mx = e.motion.x;
                my = e.motion.y;
            }
            if (e.type == SDL_MOUSEBUTTONDOWN)
                seaClick(e.button.x, e.button.y, e.button.button == SDL_BUTTON_RIGHT);
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                auto k = e.key.keysym.sym;
                if (k == SDLK_SPACE)
                    freezeSea = !freezeSea;
                if (k == SDLK_m)
                    music.toggle();
                if (k == SDLK_ESCAPE) {
                    if (practice || !game.ocean.clash.active() || msg == "retreat")
                        leaveSea();
                    else {
                        freezeSea = true;
                        msg = "retreat";
                    }
                }
                if (k == SDLK_F5 && !practice)
                    saveSlot(1);
                if (k == SDLK_F9 && !practice)
                    restore(1);
            }
            return;
        }
        if (!menu && panel == 23 && e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
            panel = 0;
            return;
        }
        if (!menu && panel == 22) {
            if (e.type == SDL_MOUSEWHEEL && tabTrade == 5)
                portZoom = clamp(portZoom - e.wheel.y * 2, 24., 57.);
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE && choosing) {
                choosing = 0;
                return;
            }
        }
        if (menu && soundMenu && e.type == SDL_KEYDOWN && e.key.keysym.sym != SDLK_m) {
            if (e.key.keysym.sym == SDLK_ESCAPE) {
                soundMenu = false;
                previewSong = -1;
            }
            return;
        }
        if (menu && gallery) {
            if (e.type == SDL_MOUSEWHEEL)
                tourZoom = clamp(tourZoom - e.wheel.y * 2, 22., 58.);
            if (e.type == SDL_KEYDOWN) {
                auto k = e.key.keysym.sym;
                if (k == SDLK_ESCAPE)
                    gallery = false;
                if (k == SDLK_RIGHT || k == SDLK_LEFT)
                    tour = (tour + (k == SDLK_RIGHT ? 1 : 11)) % 12;
                if (k >= SDLK_1 && k <= SDLK_6)
                    forecast = k - SDLK_1;
                if (k == SDLK_m)
                    music.toggle();
                return;
            }
        }
        if (e.type == SDL_QUIT)
            quit = true;
        if (e.type == SDL_KEYDOWN && !e.key.repeat) {
            auto k = e.key.keysym.sym;
            if (k == SDLK_m) {
                if (!e.key.repeat)
                    music.toggle();
                return;
            }
            if (k == SDLK_f && !menu && !modal() && !game.b.land && cinema < 0) {
                faithDoor();
                return;
            }
            if (k == SDLK_n && !menu && !modal() && !game.b.land && cinema < 0) {
                seaDoor();
                return;
            }
            if (k == SDLK_t && !menu && !modal() && !game.b.land && cinema < 0) {
                marketDoor();
                return;
            }
            if (k == SDLK_c && !menu && !modal() && !game.b.land && cinema < 0) {
                palaceDoor();
                return;
            }
            if (drill && k == SDLK_F5)
                return;
            if (k == SDLK_F5 && started && !game.finished) {
                saveSlot(1);
                if (status == "Игра сохранена")
                    game.note(w, "Быстрое сохранение • глава 01");
                return;
            }
            if (k == SDLK_F9) {
                restore(1);
                return;
            }
            if (k == SDLK_ESCAPE && menu && selecting) {
                selecting = false;
                return;
            }
            if (k == SDLK_ESCAPE && !menu && game.b.land) {
                if (field.cam.clean) {
                    field.cam.clean = field.cam.orbit = false;
                    return;
                }
                if (drill) {
                    endExercise();
                    return;
                }
                menu = true;
                slots();
                return;
            }
            if (k == SDLK_ESCAPE && panel == 8 && game.offer >= 2)
                return;
        }
        if (!menu && panel == 17) {
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_RIGHT) {
                blueprintKind = dismantle = selectedLot = -1;
                msg.clear();
            }
            if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                auto k = e.key.keysym.sym;
                if (k == SDLK_SPACE)
                    timer.paused = !timer.paused;
                if (k == SDLK_q || k == SDLK_e)
                    yaw += k == SDLK_q ? -.392699 : .392699;
                if (k == SDLK_ESCAPE)
                    timer.paused = true;
            }
        }
        if (cinema >= 0 || panel == 4) {
            if (panel == 4 && e.type == SDL_KEYDOWN && !e.key.repeat &&
                e.key.keysym.sym == SDLK_SPACE)
                timer.paused = !timer.paused;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
                if (cinema >= 0)
                    cinema = -1;
                else
                    openPanel(1);
            }
            if (e.type == SDL_MOUSEWHEEL)
                field.dist = clamp(field.dist - e.wheel.y * 2, 12., 69.);
            if (e.type == SDL_MOUSEMOTION) {
                mx = e.motion.x;
                my = e.motion.y;
            }
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
                click(e.button.x, e.button.y);
            return;
        }
        if (!menu && game.b.land && e.type == SDL_MOUSEBUTTONDOWN &&
            (e.button.button == SDL_BUTTON_LEFT || e.button.button == SDL_BUTTON_RIGHT) &&
            pointOrder(e.button.x, e.button.y, e.button.button == SDL_BUTTON_RIGHT))
            return;
        if (!menu && (game.b.land || modal())) {
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
                click(e.button.x, e.button.y);
            if (e.type == SDL_MOUSEMOTION) {
                mx = e.motion.x;
                my = e.motion.y;
            }
            if (game.b.land) {
                if (e.type == SDL_MOUSEWHEEL)
                    field.cam.distance = clamp(field.cam.distance - e.wheel.y * 4, 11., 168.);
                if (e.type == SDL_KEYDOWN) {
                    auto k = e.key.keysym.sym;
                    if (k == SDLK_SPACE && !e.key.repeat)
                        halt = !halt;
                    if (k >= SDLK_1 && k <= SDLK_3)
                        game.issue(k - SDLK_1);
                    if (!game.clash.siege && k == SDLK_TAB && !e.key.repeat)
                        game.clash.selected = (game.clash.selected + 1) % 4;
                    if (k == SDLK_v && !e.key.repeat) {
                        field.cam.clean = !field.cam.clean;
                        field.cam.orbit = field.cam.clean;
                    }
                    if (k == SDLK_r)
                        resetBattleCamera();
                    if (k == SDLK_o && !e.key.repeat)
                        field.cam.orbit = !field.cam.orbit;
                    if (k >= SDLK_4 && k <= SDLK_7)
                        shapeOrder(k - SDLK_4);
                }
            } else if ((chronicle || panel) && e.type == SDL_KEYDOWN &&
                       e.key.keysym.sym == SDLK_ESCAPE) {
                chronicle = false;
                if (panel == 16)
                    game.line.alarm = 0;
                panel = 0;
            }
            return;
        }
        if (e.type == SDL_KEYDOWN && !e.key.repeat) {
            auto k = e.key.keysym.sym;
            if (k == SDLK_ESCAPE) {
                if (menu && (!started || game.finished))
                    quit = true;
                else {
                    menu = !menu;
                    if (menu)
                        slots();
                }
                drag = false;
            } else if (menu && k == SDLK_RETURN) {
                if (started && !game.finished)
                    menu = false;
                else {
                    if (selecting)
                        start(page * 2);
                    else
                        selecting = true;
                }
            } else if (!menu) {
                if (k == SDLK_SPACE)
                    timer.paused = !timer.paused;
                if (k >= SDLK_1 && k <= SDLK_5)
                    timer.speed = k - SDLK_0;
                if (k == SDLK_TAB) {
                    geo = !geo;
                    dirty = true;
                }
                if (k == SDLK_HOME)
                    reset();
            }
        }
        if (e.type == SDL_MOUSEMOTION) {
            mx = e.motion.x;
            my = e.motion.y;
            if (drag && !menu) {
                ox += e.motion.xrel;
                oy += e.motion.yrel;
                move();
            }
            int id = pick(mx, my);
            if (id != hover) {
                dirty = true;
                hover = id;
            }
        }
        if (e.type == SDL_MOUSEBUTTONDOWN) {
            if (e.button.button == SDL_BUTTON_LEFT)
                click(e.button.x, e.button.y);
            else if (e.button.button == SDL_BUTTON_RIGHT && e.button.x < M)
                drag = true;
        }
        if (e.type == SDL_MOUSEBUTTONUP && e.button.button == SDL_BUTTON_RIGHT)
            drag = false;
        if (e.type == SDL_MOUSEWHEEL && !menu && mx < M && my >= T && my < T + N)
            magnify(e.wheel.y > 0 ? 1.2 : 1 / 1.2, mx, my - T);
    }
};
#define require(x) checkUI((x), __LINE__)
void checkUI(bool ok, int lineNumber) {
    if (!ok)
        throw runtime_error("Ошибка проверки интерфейса " + to_string(lineNumber));
}
void snap(const char* name) {
    auto s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    require(s && SDL_RenderReadPixels(r, nullptr, s->format->format, s->pixels, s->pitch) == 0 &&
            SDL_SaveBMP(s, name) == 0);
    SDL_FreeSurface(s);
}
void test_ui(UI& u) {
    u.frame();
    snap("menu.bmp");
    u.click(220, 425);
    require(u.page20 == UI::Setup);
    u.frame();
    snap("setup.bmp");
    u.click(1122, 827);
    require(u.page20 == UI::Journal && u.game.oathbook.mode == 1);
    u.frame();
    snap("oath.bmp");
    u.click(915, 634);
    require(u.game.oathbook.chapter == 1);
    u.frame();
    u.click(760, 538);
    require(u.panel == 29 && u.plan19 == 2);
    u.frame();
    u.click(1210, 714);
    require(u.game.oathbook.projects == 1);
    u.back19();
    u.book20(1);
    u.frame();
    snap("honours.bmp");
    u.tab20 = 2;
    u.frame();
    snap("lineage.bmp");
    u.page20 = UI::Title;
    u.menu = true;
    u.started = false;
    u.frame();
    u.click(120, 544);
    u.frame();
    snap("challenge.bmp");
    u.page20 = UI::Title;
    u.frame();
    u.click(188, 601);
    u.frame();
    u.click(487, 768);
    require(u.gallery);
    for (int j = 0; j < 12; j++) {
        u.forecast = j == 2 ? 2 : j == 5 ? 3 : j == 8 ? 1 : 0;
        u.orbit = .56;
        u.update(.15);
        u.frame();
        require(Field::landmark(u.w.lands[u.places[j] - 1]) == j);
        snap(("atlas" + to_string(j) + ".bmp").c_str());
        u.click(1301, 850);
    }
    u.tourHour = 8.67;
    u.square = true;
    u.tourZoom = 31;
    u.orbit = .26;
    u.frame();
    snap("fair.bmp");
    u.click(420, 899);
    require(u.tourHour == 22);
    u.frame();
    snap("square-night.bmp");
    u.click(770, 898);
    require(u.demoRank == 0);
    u.frame();
    u.click(290, 901);
    require(u.tourHour == 12);
    u.frame();
    snap("hamlet.bmp");
    u.square = false;
    u.demoRank = 2;
    u.orbit = .56;
    u.tourZoom = 36;
    u.tourHour = 22;
    u.frame();
    snap("lanterns.bmp");
    u.tourHour = 12;
    u.forecast = 1;
    u.frame();
    snap("tempest.bmp");
    u.click(1280, 52);
    require(!u.gallery);
    u.frame();
    u.click(320, 768);
    u.frame();
    require(u.soundMenu);
    u.click(969, 240);
    u.frame();
    require(u.music.level[0] == 70);
    u.click(810, 598);
    u.frame();
    require(u.music.track == Music::Banners);
    snap("audio.bmp");
    u.click(953, 772);
    u.frame();
    require(!u.soundMenu);
    u.selecting = true;
    u.frame();
    snap("start.bmp");
    u.click(490, 646);
    require(!u.menu && u.player == 0);
    u.frame();
    snap("map.bmp");
    for (auto& p : u.w.lands) {
        u.click(p.x, T + p.y);
        require(u.sel == p.id);
    }
    auto cap = u.w.lands[6];
    u.click(cap.x, T + cap.y);
    u.frame();
    u.click(1380, 404);
    require(u.w.lands[6].rate == 11);
    u.frame();
    u.click(240, 901);
    require(u.geo);
    u.frame();
    snap("terrain.bmp");
    u.click(1310, 40);
    u.frame();
    u.click(1195, 900);
    u.timer.advance(u.w, 2);
    require(u.w.elapsed == 32);
    u.magnify(2, cap.x, cap.y);
    require(u.pick(cap.x, T + cap.y) == 7);
    u.frame();
    u.menu = true;
    u.selecting = true;
    u.frame();
    u.click(610, 225);
    u.frame();
    u.click(490, 646);
    require(u.player == 1 && u.sel == 14);
    u.frame();
    u.start(0);
    for (int i = 0; i < 60; i++)
        require(u.region(u.tx[i], u.ty[i]) == i + 1);
    u.frame();
    u.click(u.w.lands[8].x, T + u.w.lands[8].y);
    u.frame();
    u.click(1150, 705);
    require(u.game.war);

    u.frame();
    require(u.sel == 9);
    snap("war.bmp");
    u.click(1180, 774);
    require(u.game.moving(0) && !u.game.b.land);
    u.update(2);
    u.frame();
    snap("march.bmp");
    for (int k = 0; k < 30 && !u.game.b.land; k++) {
        if (u.game.event >= 0)
            u.game.choose(u.w, 1);
        u.timer.paused = false;
        u.update(1);
    }
    require(u.game.b.land == 9);
    u.halt = false;
    u.update(2.5);
    u.frame();
    snap("battle.bmp");
    u.click(660, 863);
    require((u.game.clash.siege ? u.game.clash.method : u.game.b.order) == 1);
    u.update(3);
    u.frame();
    snap("melee.bmp");
    u.update(45);
    require(!u.game.b.land && !u.game.report.empty());
    u.frame();
    if (u.cinema >= 0) {
        u.update(3.2);
        u.frame();
        snap("capture.bmp");
        u.update(2);
        u.frame();
    }
    u.click(660, 638);
    if (u.panel != 8)
        u.council(8);
    u.frame();
    if (u.game.limit(u.w) > 0) {
        u.click(360, 489);
        u.frame();
    }
    snap("treaty.bmp");
    u.click(260, 754);
    require(!u.game.war);
    u.start(0);
    u.timer.paused = false;
    u.update(20);
    require(u.game.event >= 0 && u.w.elapsed == 12);
    u.frame();
    snap("event.bmp");
    u.click(660, 452);
    require(u.game.event < 0 && !u.timer.paused);
    u.update(1);
    require(u.w.elapsed == 13);
    u.start(1);
    u.frame();
    u.click(385, 40);
    require(u.panel == 2);
    u.frame();
    snap("ruler.bmp");
    u.click(245, 140);
    require(u.panel == 1);
    u.frame();
    snap("town.bmp");
    u.click(718, 235);
    require(u.panel == 4);
    u.update(1);
    u.frame();
    snap("village.bmp");
    {
        double held = u.timer.fraction;
        u.timer.paused = true;
        u.update(1);
        require(u.timer.fraction == held);
        u.frame();
        u.click(1301, 819);
        require(u.hall);
        u.frame();
        snap("hall.bmp");
        u.click(1301, 819);
        u.frame();
        u.click(1090, 820);
        u.timer.fraction = .925;
        u.frame();
        snap("night.bmp");
        u.click(225, 820);
        require(!u.timer.paused);
        u.update(1);
        require(u.timer.fraction > .925);
        u.timer.fraction = held;
        u.timer.paused = true;
        u.frame();
    }
    u.click(1290, 45);
    u.frame();
    u.click(850, 350);
    require(u.game.goods[0] == 5);
    u.frame();
    u.click(220, 650);
    require(u.game.towns[6].project == 0);
    u.frame();
    u.click(640, 150);
    require(u.panel == 3);
    u.frame();
    snap("budget.bmp");
    u.click(1150, 144);
    require(!u.panel);
    u.frame();
    u.click(u.tx[6], T + u.ty[6]);
    require(u.panel == 1);
    for (int h = 0; h < 12; h++) {
        u.start(h);
        u.frame();
        require(u.player == h / 2);
        bool valid = false;
        for (auto& p : u.w.lands)
            if (u.game.border(u.w, u.player, p.id)) {
                require(u.game.declare(u.w, p.owner));
                u.sel = p.id;
                require(u.game.invade(u.w, u.player, p.id));
                u.frame();
                u.update(50);
                require(u.game.b.land == 0);
                valid = true;
                break;
            }
        require(valid);
    }
    u.start(4);
    u.sel = 4;
    u.panel = 4;
    u.frame();
    snap("steppe.bmp");
    u.sel = 55;
    u.w.month = 1;
    u.frame();
    snap("winter.bmp");
    u.start(0);
    u.council(5);
    u.member = 2;
    u.frame();
    snap("houses.bmp");
    u.click(480, 149);
    u.frame();
    snap("foreign.bmp");
    for (int day = 0; day < 100; day++) {
        u.game.day(u.w);
        if (u.game.event >= 0)
            u.game.choose(u.w, 1);
    }
    u.game.message(u.w, 1, 0);
    u.council(7);
    u.frame();
    snap("letters.bmp");
    u.panel = 0;
    u.saveSlot(2);
    u.menu = true;
    u.slots();
    u.frame();
    snap("home.bmp");
    u.restore(2);
    require(!u.menu && u.game.letters.size() >= 2);
    u.start(0);
    u.sel = 8;
    u.frame();
    u.click(1150, 600);
    require(u.panel == 10);
    u.frame();
    snap("army.bmp");
    u.click(748, 267);
    require(u.game.incoming() == 10);
    u.panel = 11;
    u.frame();
    u.click(614, 725);
    u.frame();
    snap("caravan.bmp");
    u.start(2);
    u.sel = 25;
    u.panel = 4;
    u.field.focusZ = 15;
    u.field.dist = 36;
    u.field.angle = 2.79;
    u.frame();
    snap("coast.bmp");
    u.sel = 45;
    u.field.angle = -.38;
    u.field.focusZ = -4;
    u.frame();
    snap("south.bmp");
    if (SDL_getenv("SDL_AUDIODRIVER") && string(SDL_getenv("SDL_AUDIODRIVER")) == "dummy") {
        require(u.music.device && u.music.playing);
        u.music.toggle();
        require(!u.music.playing);
        u.music.toggle();
    }
    int attacked = 0;
    for (int h = 0; h < 12; h++) {
        u.start(h);
        for (int days = 0; days < 540 && !u.game.war; days++) {
            u.game.day(u.w);
            if (u.game.event >= 0 && !u.game.choose(u.w, 1))
                u.game.choose(u.w, 0);
        }
        if (u.game.war && u.game.ops.notice) {
            attacked++;
            if (attacked == 1) {
                u.panel = 12;
                u.frame();
                snap("attack.bmp");
                u.click(490, 576);
                require(!u.panel && !u.game.ops.notice);
                for (int i = 0; i < 100 && !u.game.moving(u.game.enemy); i++) {
                    u.game.day(u.w);
                    if (u.game.event >= 0)
                        u.game.choose(u.w, 1);
                }
                require(u.game.moving(u.game.enemy));
                u.frame();
                snap("incoming.bmp");
            }
        }
    }
    cout << "Invasions on real map in 540 days: " << attacked << "/12" << endl;
    require(attacked >= 6);
    for (int a = 0; a < 6; a++) {
        u.start(a * 2);
        int target = 0;
        for (auto& p : u.w.lands)
            if (u.game.border(u.w, a, p.id)) {
                target = p.id;
                break;
            }
        require(target && u.game.declare(u.w, u.w.lands[target - 1].owner) &&
                u.game.invade(u.w, a, target));
        u.sel = target;
        u.field.angle = 2.2;
        u.field.dist = 25;
        u.update(3);
        u.frame();
        auto name = "troops" + to_string(a) + ".bmp";
        snap(name.c_str());
    }
    u.start(0);
    u.council(5);
    u.frame();
    u.click(1120, 319);
    require(u.panel == 13);
    u.frame();
    snap("family.bmp");
    u.click(911, 639);
    u.frame();
    u.click(900, 120);
    require(u.panel == 14);
    u.member = 5;
    u.frame();
    u.click(650, 628);
    require(u.game.office(4) == 5);
    u.frame();
    snap("council.bmp");
    u.game.outbreak(u.w, 6, 2);
    u.game.outbreak(u.w, 7, 0);
    u.game.refresh(u.w);
    u.panel = 15;
    u.frame();
    u.click(1070, 396);
    require(u.game.line.place[6].lockdown);
    u.frame();
    snap("health.bmp");
    u.game.demise(u.w, 0, "Серый мор");
    u.panel = 16;
    u.frame();
    snap("succession.bmp");
    u.click(864, 583);
    require(u.timer.paused == false && u.game.line.throne[0] == 2);
    u.w.month = 1;
    u.dirty = true;
    u.frame();
    snap("frost.bmp");
    u.sel = 25;
    u.panel = 4;
    u.field.angle = .53;
    u.field.focusZ = 0;
    u.field.dist = 39;
    for (int k = 0; k < 200 && u.game.climate(u.w, 24).kind != 3; k++)
        u.w.elapsed += 7;
    u.frame();
    snap("blizzard.bmp");
    u.start(0);
    for (int i = 0; i < 285; i++) {
        if (i % 90 == 0) {
            u.game.hire(u.w, 7, 4);
            u.game.feast(u.w);
        }
        u.game.day(u.w);
        if (u.game.event >= 0 && !u.game.choose(u.w, 1))
            u.game.choose(u.w, 0);
        if (u.game.b.land) {
            u.game.fight(u.w, 100);
            u.game.report.clear();
        }
    }
    require(u.game.line.history.size() >= 8);
    u.panel = 3;
    u.frame();
    snap("accounts.bmp");
    u.start(0);
    u.sel = 7;
    u.openPanel(1);
    u.frame();
    u.click(285, 545);
    require(u.panel == 17);
    auto place = [&](int kind, int id) {
        u.frame();
        u.click(1110 + (kind % 2) * 189, 88 + (kind / 2) * 49);
        u.frame();
        auto pos = Field::lotCenter(id, u.yaw);
        u.click(pos.x, pos.y);
        require(u.game.wards[6].lots[id].kind == kind);
    };
    for (double a : {0., .51, 1.52, 2.4, 4.7})
        for (int j = 0; j < 49; j++) {
            auto pt = Field::lotCenter(j, a);
            require(Field::lotAt(pt.x, pt.y, a) == j);
        }
    place(borough::Mill, 18);
    place(borough::Bakery, 32);
    place(borough::Well, 19);
    u.frame();
    snap("sites.bmp");
    u.click(937, 880);
    u.update(.75);
    require(u.game.event >= 0 && u.panel == 0);
    u.frame();
    u.click(660, 452);
    require(u.panel == 17 && !u.timer.paused);
    u.update(.5);
    require(u.game.wards[6].lots[18].staff == 1);
    u.frame();
    snap("quarter.bmp");
    u.game.nextEvent = 2000;
    u.w.states[0].gold = 5000;
    u.game.towns[6].stock = {90, 90, 90};
    place(borough::Road, 23);
    place(borough::House, 16);
    place(borough::Smith, 33);
    place(borough::Market, 30);
    u.update(1.25);
    place(borough::Timber, 20);
    place(borough::Hospital, 34);
    place(borough::Road, 22);
    place(borough::House, 15);
    u.update(1.45);
    u.timer.paused = true;
    u.selectedLot = 18;
    u.frame();
    snap("borough.bmp");
    u.click(1320, 470);
    require(u.game.wards[6].lots[18].staff == 0);
    u.frame();
    u.click(1368, 470);
    require(u.game.wards[6].lots[18].staff == 1);
    u.frame();
    u.click(230, 875);
    require(u.panel == 4);
    u.frame();
    snap("extension.bmp");
    u.frame();
    u.click(931, 890);
    require(u.panel == 17);
    u.saveSlot(3);
    u.restore(3);
    require(u.game.wards[6].lots[34].kind == borough::Hospital);
    u.start(0);
    u.sel = 8;
    u.openPanel(10);
    u.frame();
    u.click(405, 666);
    require(u.game.second.pos == 7 && u.game.commandSecond);
    u.frame();
    u.click(785, 800);
    require(u.game.palisades[7]);
    u.frame();
    snap("council09.bmp");
    u.click(1200, 164);
    u.frame();
    u.click(1180, 772);
    require(u.game.marchingSecond() && !u.game.moving(0));
    u.update(2);
    u.frame();
    snap("armies.bmp");
    u.start(0);
    u.sel = 9;
    require(u.game.declare(u.w, 1));
    u.game.palisades[8] = true;
    u.game.towns[8].stock[0] = 58;
    require(u.game.invade(u.w, 0, 9) && u.game.clash.siege);
    u.field.angle = .86;
    u.field.dist = 46;
    u.update(3.2);
    u.frame();
    u.click(922, 860);
    require(u.game.clash.method == 2);
    u.update(2.2);
    u.frame();
    snap("siege.bmp");
    require(u.music.track == Music::Breach);
    u.saveSlot(2);
    u.restore(2);
    require(u.game.clash.siege && u.game.clash.method == 2 && u.halt);
    u.frame();
    u.click(101, 856);
    require(!u.halt);
    for (int j = 0; j < 20 && u.game.clash.siege; j++)
        u.update(1);
    require(u.game.b.land && !u.game.clash.siege);
    u.frame();
    u.click(528, 735);
    u.frame();
    u.click(680, 860);
    require(u.game.clash.sides[0].wings[1].order == 1 && u.game.clash.sides[0].wings[2].order == 0);
    u.update(5.7);
    u.frame();
    snap("front.bmp");
    require(u.music.track == Music::Banners);
    u.click(248, 858);
    require(!u.game.b.land && !u.game.report.empty());
    u.update(6);
    u.frame();
    snap("losses.bmp");
    u.start(0);
    u.sel = 7;
    u.panel = 4;
    u.game.nextEvent = 1;
    u.timer.paused = false;
    u.timer.fraction = .999;
    u.update(.2);
    require(u.w.elapsed == 1 && u.game.event >= 0 && u.panel == 0 && u.resumeStreet);
    u.frame();
    u.click(700, 433);
    require(u.panel == 4 && !u.timer.paused);
    u.game.civic[6].revolt = 1;
    u.game.civic[6].tension = 93;
    u.hall = true;
    u.timer.fraction = .45;
    u.frame();
    snap("unrest.bmp");
    auto funds = u.w.states[0].gold;
    u.click(191, 528);
    require(!u.game.civic[6].revolt && u.w.states[0].gold == funds - 85);
    u.start(0);
    u.frame();
    u.click(599, 903);
    require(u.panel == 18);
    u.frame();
    snap("throne.bmp");
    u.click(1343, 295);
    require(u.turnHead == 4);
    u.frame();
    u.click(675, 46);
    require(u.panel == 13);
    u.frame();
    snap("genealogy.bmp");
    u.click(858, 728);
    require(u.panel == 18);
    u.frame();
    u.click(1200, 702);
    require(u.chapter >= 0);
    u.frame();
    snap("banquet.bmp");
    require(u.game.marry(u.w, 4, 11));
    u.dynTab(18, 4);
    u.chapter = int(u.game.bloodline.book.size()) - 1;
    u.frame();
    snap("wedding.bmp");
    u.click(875, 45);
    require(u.panel == 19);
    u.frame();
    snap("annals.bmp");
    u.click(230, 194);
    require(u.chapter >= 0 && u.panel == 18);
    require(u.game.challenge(u.w, 0, 4));
    u.openPanel(16);
    u.frame();
    require(u.panel == 20);
    snap("contest.bmp");
    u.click(122, 335);
    require(u.game.bloodline.wars[0].policy == 1);
    u.frame();
    u.click(790, 338);
    require(u.abdicate);
    u.frame();
    u.click(790, 338);
    require(u.game.line.throne[0] == 4 && u.panel == 18);
    u.frame();
    snap("coronation.bmp");
    u.endExercise();
    u.frame();
    u.click(805, 191);
    require(u.drill && u.halt && u.game.b.land && !u.game.clash.siege);
    u.frame();
    require(u.field.drawn.units == 5000);
    snap("mass.bmp");
    auto flag = u.field.flags[0][1];
    require(u.pointOrder(flag.x, flag.y, false) && u.game.clash.selected == 1);
    u.click(208, 675);
    require(u.game.orders.bands[0][1].shape == tactics::Wedge);
    auto dest = u.field.project({-21, u.game.orders.elevation(-21, 0), 0});
    require(u.pointOrder(int(dest.x * 1.5), int(dest.y * 1.5), true));
    require(abs(u.game.orders.bands[0][1].x + 21) < .5);
    u.halt = false;
    for (int i = 0; i < 45; i++)
        u.update(.1);
    u.field.cam.distance = 32;
    u.frame();
    snap("ranks.bmp");
    u.exercise(true);
    u.frame();
    u.click(260, 674);
    require(u.game.orders.machine == tactics::Trebuchet);
    u.frame();
    snap("engine.bmp");
    u.halt = false;
    for (int i = 0; i < 32; i++)
        u.update(.1);
    require(u.game.clash.watch >= 3);
    u.start(0);
    u.game.summon(u.w, 0);
    u.openPanel(21);
    u.frame();
    snap("staff.bmp");
    u.start(4);
    u.frame();
    u.click(740, 900);
    require(u.panel == 22);
    u.frame();
    snap("markets.bmp");
    u.click(170, 183);
    u.frame();
    require(u.choosing == 1);
    snap("cities.bmp");
    u.click(620, 167);
    require(u.draft.from == 24);
    u.frame();
    u.draft.to = 34;
    u.draft.good = trade::Fish;
    u.draft.sea = true;
    u.frame();
    u.click(1020, 803);
    require(u.tabTrade == 2 && !u.game.exchangeHouse.banks[u.player].lines.empty());
    u.frame();
    snap("cargo.bmp");
    u.click(371, 110);
    u.frame();
    snap("industry.bmp");
    u.click(1040, 112);
    u.frame();
    snap("charters.bmp");
    u.click(1250, 110);
    u.frame();
    snap("quay.bmp");
    require(u.music.track == Music::Guild && u.music.ambient == Music::Quay);
    u.draft.from = 6;
    u.frame();
    snap("square.bmp");
    u.click(832, 105);
    u.frame();
    u.click(925, 435);
    require(u.game.exchangeHouse.banks[u.player].debt == 300);
    u.frame();
    snap("treasury.bmp");
    u.start(4);
    u.frame();
    u.click(860, 901);
    u.frame();
    require(u.panel == 23 && !u.game.ocean.charter);
    u.click(798, 565);
    u.frame();
    require(u.game.ocean.charter);
    snap("archipelago.bmp");
    u.click(451, 106);
    u.frame();
    snap("dock.bmp");
    u.click(578, 286);
    require(u.game.ocean.fleets[2].build == 0);
    u.sampleSea();
    u.frame();
    snap("armada.bmp");
    u.seaClick(264, 793, false);
    require(u.flagship == 1);
    auto& battle = u.game.ocean.clash;
    u.seaClick(641, 450, true);
    require(battle.units[1].order == sea::Move);
    u.frame();
    u.seaClick(266, 882, false);
    auto vSea = u.field.project({battle.units[7].x, 1, battle.units[7].z});
    u.seaClick(int(vSea.x * 1.5), int(vSea.y * 1.5), true);
    require(battle.units[1].order == sea::Ram);
    u.freezeSea = false;
    u.navalStep(7.5);
    u.seaZoom = 53;
    u.frame();
    snap("broadside.bmp");
    u.navalStep(122);
    require(!battle.active());
    u.frame();
    snap("aftermath.bmp");
    u.leaveSea();
    require(u.menu && !u.started);
    u.start(0);
    u.frame();
    auto act = [&](int x, int y) {
        u.click(x, y);
        u.frame();
    };
    act(1330, 107);
    require(u.panel == 25 && u.parish == 6);
    snap("parish.bmp");
    act(1010, 370);
    act(1010, 370);
    require(u.game.church.places[6].level == 3);
    snap("cathedral.bmp");
    act(1010, 789);
    act(387, 809);
    require(u.insideNave && u.game.church.festivals == 1);
    act(155, 808);
    snap("nave.bmp");
    act(1260, 40);
    act(390, 110);
    require(u.faithTab == 1);
    snap("clergy.bmp");
    act(627, 110);
    require(u.faithTab == 2);
    snap("pilgrim.bmp");
    act(927, 110);
    require(u.faithTab == 3);
    snap("mission.bmp");
    act(1214, 110);
    require(u.faithTab == 4);
    snap("knowledge.bmp");
    u.start(0);
    u.frame();
    act(1248, 107);
    require(u.game.road.mode == quest::TownWalk);
    snap("hero.bmp");
    u.roadAction(quest::Mount);
    u.frame();
    snap("rider.bmp");
    u.roadAction(quest::Mount);
    u.rpgMenu = 1;
    u.frame();
    snap("satchel.bmp");
    u.rpgMenu = 0;
    u.game.road.body.x = -2.7;
    u.game.road.body.z = -7;
    u.interact();
    require(u.game.road.room == 0);
    u.frame();
    snap("inn.bmp");
    u.game.road.body.z = 1.7;
    u.interact();
    u.frame();
    snap("talk.bmp");
    u.rpgMenu = 0;
    u.roadAction(quest::Leave);
    u.game.road.body.x = 2.7;
    u.game.road.body.z = 3;
    u.interact();
    u.game.road.body.z = 1.7;
    u.interact();
    u.frame();
    act(735, 473);
    require(u.game.road.trial == 1);
    u.frame();
    snap("lists.bmp");
    u.exercise(false);
    u.frame();
    u.takeRoad();
    u.frame();
    require(u.game.road.mode == quest::Front);
    snap("front.bmp");
    u.roadAction(quest::Order, 2);
    u.roadAction(quest::Leave);
    require(u.halt && u.game.b.land);
    u.frame();
    u.start(0);
    u.frame();
    act(1142, 110);
    require(u.panel == 27);
    snap("science.bmp");
    act(431, 115);
    require(u.desk == 1);
    snap("newlands.bmp");
    act(535, 313);
    require(u.shore == 6);
    act(1051, 716);
    require(u.game.atlas.nation[0].aboard);
    act(1000, 715);
    require(u.game.atlas.course == 2);
    int arrival = u.game.atlas.nation[0].due;
    u.msg.clear();
    u.w.elapsed = arrival;
    u.game.progress(u.w);
    u.frame();
    require(u.game.atlas.coast[6].seen & 1);
    snap("contact.bmp");
    act(706, 119);
    act(692, 351);
    require(u.game.atlas.city[6].road == 1);
    snap("growth.bmp");
    act(980, 118);
    for (int j = 0; j < 8; j++) {
        act(162, 290 + j * 64);
        snap(("wonder" + to_string(j) + ".bmp").c_str());
    }
    act(1270, 115);
    snap("camp.bmp");
    u.start(0);
    u.settings19 = true;
    u.lang = 2;
    SDL_Event remap{};
    remap.type = SDL_KEYDOWN;
    remap.key.keysym.sym = SDLK_x;
    u.bind = 0;
    u.event(remap);
    require(u.key19[0] == SDLK_x);
    u.key19[0] = SDLK_b;
    u.frame();
    snap("settings.bmp");
    u.settings19 = false;
    u.lang = 1;
    u.board19(true);
    u.frame();
    snap("global.bmp");
    for (int id = 0; id < 240; id++) {
        auto p = u.field.marks[id];
        require(p.z > 0);
        if (p.x * 1.5 < 1080 && p.y * 1.5 > 86 && p.y * 1.5 < 850) {
            u.point19(int(p.x * 1.5), int(p.y * 1.5));
            require(u.zone19 == id);
        }
    }
    u.lang = 0;
    u.board19(false);
    u.frame();
    snap("plan.bmp");
    auto plot = u.field.marks[15];
    u.point19(int(plot.x * 1.5), int(plot.y * 1.5));
    require(u.tile19 == 15);
    u.click(1200, 714);
    u.frame();
    require(u.game.domain.towns[u.zone19].lots[15].kind == 1);
    u.click(1170, 251);
    u.frame();
    u.tile19 = 14;
    u.click(1200, 715);
    u.frame();
    require(u.game.domain.towns[u.zone19].lots[14].kind == 2);
    u.clock19 = 20.6;
    u.frame();
    snap("evening.bmp");
    u.clock19 = 12;
    u.click(1200, 784);
    u.frame();
    require(u.view19 == 1);
    snap("avenue.bmp");
    u.walker19.z = -12;
    u.walker19.x = -1.38;
    u.enter19();
    require(u.room19 >= 0);
    u.frame();
    snap("workshop.bmp");
    vector<C> seen19(W * H);
    require(!SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_ARGB8888, seen19.data(), W * 4));
    int edges19 = 0;
    for (int y = 180; y < 670; y += 4)
        for (int x = 373; x < 1066; x += 4)
            edges19 += seen19[y * W + x] != seen19[y * W + x + 4];
    require(edges19 > 250);
    u.back19();
    require(u.room19 == -1);
    u.back19();
    u.back19();
    require(!u.panel);
    u.start(0); u.walkOut();require(u.travel&&u.travel->stream.settle());
    u.frame();snap("valley.bmp");
    u.game.trek.clock=19.5;u.frame();snap("dusk.bmp");u.game.trek.clock=9;
    u.game.trek.mounted=true;quest::Input ride;ride.forward=1;
    for(int k=0;k<88;k++){if(u.game.trek.meeting)u.reply21(false);u.tick21(.05,ride);}
    require(u.travel && u.game.trek.metres>20 && u.travel->stream.settle());
    u.frame();snap("ride21.bmp");u.camp21();u.frame();snap("tent.bmp");u.close21();
    u.start(0);
    SDL_Event chamberKey{};chamberKey.type=SDL_KEYDOWN;chamberKey.key.keysym.sym=SDLK_F6;
    u.event(chamberKey);require(u.panel==32);
    u.frame();snap("assembly.bmp");
    u.click(280,142);u.frame();require(u.dietTab==1);
    u.click(120,452);u.frame();u.click(490,493);u.frame();snap("schools.bmp");
    u.click(1106,774);u.frame();require(u.game.council.realm[0].pending==27);
    u.click(568,782);u.frame();require(u.game.council.realm[0].backing==8);
    u.click(498,151);u.frame();snap("census.bmp");
    u.click(698,148);u.frame();snap("treaty.bmp");
    u.click(841,154);u.frame();snap("charter.bmp");
    u.click(1090,145);u.frame();
    for(int j=0;j<7;j++){
        u.click(87+j*197,225);u.frame();require(u.room23==j);
        snap(("hall"+to_string(j)+".bmp").c_str());
    }
    u.click(1098,666);u.frame();require(u.game.council.visits==1);
    u.click(1301,144);u.frame();snap("indicators.bmp");
    u.lang=1;u.switch23(1);u.frame();snap("laws_en.bmp");
    u.lang=2;u.switch23(0);u.frame();snap("diet_sk.bmp");u.lang=0;
    u.event(chamberKey);require(u.panel==0);
    u.start(0);
    u.frame();
    SDL_Event shipKey{};shipKey.type=SDL_KEYDOWN;shipKey.key.keysym.sym=SDLK_F7;
    u.event(shipKey);require(u.panel==33);
    u.frame();snap("wind.bmp");
    for(int k=1;k<=5;k++){u.click(98+k*174,123);u.frame();require(u.tab24==k);snap(("ocean"+to_string(k)+".bmp").c_str());}
    u.tab24=0;u.frame();u.click(1140,535);u.frame();require(u.game.passage.scene==blue::Deck);snap("deck.bmp");
    for(int j=0;j<10;j++)u.tick24(.1,0,-1);
    u.order24(blue::Foot);u.frame();require(u.game.passage.scene==blue::Cabin);snap("cabin.bmp");
    u.order24(blue::Return);u.order24(blue::Return);u.frame();snap("beach.bmp");
    u.order24(blue::Return);u.game.passage.muster(100);u.frame();snap("ships100.bmp");require(u.field.drawn24>80);
    u.order24(blue::Retreat);u.lang=2;u.tab24=2;u.frame();snap("yardsk.bmp");
    u.lang=1;u.tab24=3;u.frame();snap("crewen.bmp");u.lang=0;
    u.event(shipKey);require(u.panel==0);u.start(0);u.frame();
    SDL_Event forgeKey{};forgeKey.type=SDL_KEYDOWN;forgeKey.key.keysym.sym=SDLK_F4;
    u.event(forgeKey);require(u.panel==31);u.frame();
    u.click(184,420);u.frame();u.click(614,600);u.frame();
    require(u.game.steel.selected[0]==4);
    snap("armory.bmp");
    u.click(1250,625);u.frame();u.click(1085,729);
    require(!u.panel&&u.game.road.trial==1&&u.game.road.body.horse);
    u.frame();snap("riders22.bmp");
    u.start(0);u.exercise(true);u.frame();u.click(785,678);u.frame();
    require(u.game.orders.machine==tactics::Firepot);
    u.click(965,674);u.halt=false;
    for(int i=0;i<35;i++)u.update(.1);
    require(u.game.steel.target==4&&u.game.steel.fire[4]>0);
    u.field.cam.distance=42;u.frame();snap("siege22.bmp");
    cout << "Interface OK\n";
}
void measure(UI& u) {
    auto now = []() { return 1000. * SDL_GetPerformanceCounter() / SDL_GetPerformanceFrequency(); };
    auto profile = [&](string name) {
        vector<double> frames;
        double total = 0;
        for (int i = -10; i < 120; i++) {
            double begin = now();
            if (u.game.road.mode != quest::Map) {
                quest::Input movement;
                movement.forward = i < 45 ? 1 : 0;
                movement.turn = i < 45 ? 0 : .35;
                u.moment += 1. / 30;
                u.advanceHero(1. / 30, movement);
            } else
                u.update(1. / 30);
            u.frame();
            SDL_RenderPresent(r);
            if (i >= 0) {
                frames.push_back(now() - begin);
                total += frames.back();
            }
        }
        sort(frames.begin(), frames.end());
        cout << name << " fps=" << 120000 / total << " avg_ms=" << total / 120
             << " p95_ms=" << frames[113] << endl;
    };
    u.start(0);
    profile("strategy");
    u.walkOut();u.travel->stream.settle();
    profile("trail21");u.close21();
    u.start(0);
    u.board19(true);
    profile("world240");
    u.board19(false);
    profile("district");
    u.view19 = 1;
    u.walker19 = {};
    profile("walk19");
    u.view19 = 0;
    u.panel = 0;
    u.chartDoor();
    u.desk = 1;
    profile("discovery");
    u.start(0);
    u.openPanel(4);
    profile("town");
    u.start(0);
    u.takeRoad();
    profile("hero");
    u.exercise(false);
    u.takeRoad();
    profile("personal");
    u.start(0);
    u.faithDoor();
    u.wideNave = u.insideNave = true;
    u.game.ritual(u.w, 0, faith::Build, 6);
    u.game.ritual(u.w, 0, faith::Build, 6);
    u.game.ritual(u.w, 0, faith::Feast, 0);
    vector<double> nave;
    double churchMs = 0;
    for (int k = -10; k < 120; k++) {
        double start = now();
        u.update(1. / 30);
        u.frame();
        SDL_RenderPresent(r);
        if (k >= 0) {
            nave.push_back(now() - start);
            churchMs += nave.back();
        }
    }
    sort(nave.begin(), nave.end());
    cout << "cathedral fps=" << 120000 / churchMs << " avg_ms=" << churchMs / 120
         << " p95_ms=" << nave[113] << endl;
    u.start(4);
    u.marketDoor();
    u.draft.from = 24;
    u.draft.to = 34;
    for (int view : {0, 5}) {
        u.tabTrade = view;
        vector<double> frames;
        double total = 0;
        for (int i = -10; i < 120; i++) {
            double begin = now();
            u.update(1. / 30);
            u.frame();
            SDL_RenderPresent(r);
            double ms = now() - begin;
            if (i >= 0) {
                frames.push_back(ms);
                total += ms;
            }
        }
        sort(frames.begin(), frames.end());
        cout << (view ? "harbour" : "market") << " fps=" << 120000 / total
             << " avg_ms=" << total / 120 << " median_ms=" << frames[60]
             << " p95_ms=" << frames[113] << endl;
    }
    u.sampleSea();
    u.freezeSea = false;
    vector<double> navy;
    for (int i = -10; i < 240; i++) {
        u.seaYaw = .27 * sin(i * .04);
        u.seaZoom = 85 - max(0, i) * .15;
        double start = now();
        u.update(1. / 15);
        u.frame();
        SDL_RenderPresent(r);
        if (i >= 0)
            navy.push_back(now() - start);
    }
    sort(navy.begin(), navy.end());
    double sum = 0;
    for (auto ms : navy)
        sum += ms;
    cout << "naval ships=12 fort=1 fps=" << 240000 / sum << " avg_ms=" << sum / 240
         << " p95_ms=" << navy[227] << " hits=" << u.game.ocean.clash.hits << endl;
    u.leaveSea();
    for (bool siege : {false, true}) {
        u.exercise(siege);
        u.field.cam.distance = 135;
        vector<double> frames;
        int visible = 0, checksum = 0;
        for (int i = -10; i < 150; i++) {
            u.field.cam.yaw = .20 * sin(i * .043);
            u.moment += .04;
            double begin = now();
            u.frame();
            SDL_RenderPresent(r);
            double ms = now() - begin;
            require(u.field.drawn.units == 5000);
            if (i >= 0) {
                frames.push_back(ms);
                visible += u.field.drawn.visible;
            }
        }
        double mean = 0, sim = 0;
        for (double t : frames)
            mean += t / frames.size();
        sort(frames.begin(), frames.end());
        for (int n = 0; n < 500; n++) {
            Campaign g = u.game;
            World w = u.w;
            double begin = now();
            g.resolve(w);
            sim += now() - begin;
            require(!g.b.land);
            checksum += g.staff.last.rounds;
        }
        cout << (siege ? "siege" : "field") << " units=5000 visible=" << visible / 150.
             << " fps=" << 1000 / mean << " avg_ms=" << mean << " median_ms=" << frames[75]
             << " p95_ms=" << frames[142] << " simulation_ms=" << sim / 500
             << " rounds=" << checksum / 500. << endl;
    }
    // A real-time sample from deployment to first melee, including input update and LOD changes.
    u.exercise(false);
    u.halt = false;
    vector<double> frames;
    double total = 0;
    int peak = 0;
    for (int i = 0; i < 180; i++) {
        double t = i / 179.;
        double begin = now();
        u.field.cam.distance = 125 - 106 * t;
        u.field.cam.z = -11 * (1 - t);
        u.field.cam.pitch = .65 - .28 * t;
        u.update(1. / 30);
        u.frame();
        SDL_RenderPresent(r);
        frames.push_back(now() - begin);
        total += frames.back();
        peak = max(peak, u.field.drawn.full);
    }
    sort(frames.begin(), frames.end());
    require(peak > 0 && u.game.b.step > 0);
    cout << "advance start=5000 end=" << u.field.drawn.units << " peak_full=" << peak
         << " fps=" << 180000 / total << " avg_ms=" << total / 180 << " median_ms=" << frames[90]
         << " p95_ms=" << frames[170] << endl;
}
#define REFORGED 1
#include "frame_lab.inc"
int main(int argc, char** argv) {
    string scene,output;
    int samples=0,targetWidth=1152;
    bool test = false, benchmark = false, gl = false;
    unsigned seed = random_device{}();
    try {
        for (int i = 1; i < argc; i++) {
            string arg = argv[i];
            if(arg=="--lab"&&i+3<argc){
                scene=argv[++i]; samples=stoi(argv[++i]); output=argv[++i];
            }
            if(arg=="--qhd")targetWidth=2560;
            if(arg=="--uhd")targetWidth=3840;
            if (arg == "--opengl")
                gl = true;
            if (arg == "--benchmark")
                test = benchmark = true;
            else if (arg == "--test")
                test = true;
            else if (arg == "--seed" && i + 1 < argc)
                seed = stoul(argv[++i]);
        }
        SDL_SetMainReady();
        if (SDL_Init(SDL_INIT_VIDEO) != 0)
            throw runtime_error(SDL_GetError());
        if (!filesystem::exists("data/factions.json")) {
            char* dir = SDL_GetBasePath();
            if (dir) {
                filesystem::current_path(utf8Path(dir));
                SDL_free(dir);
            }
        }
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
        auto win = SDL_CreateWindow("Ashen Crowns 2.7  •  Engine Reforged", SDL_WINDOWPOS_CENTERED,
                                    SDL_WINDOWPOS_CENTERED, test ? W : targetWidth, test ? H : targetWidth==1152?744:targetWidth*9/16,
                                    test ? SDL_WINDOW_HIDDEN
                                         : SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
        if (!win)
            throw runtime_error(SDL_GetError());
        if (!r)
            r = SDL_CreateRenderer(win, -1,
                                   test ? SDL_RENDERER_SOFTWARE
                                        : SDL_RENDERER_ACCELERATED | (scene.empty()?SDL_RENDERER_PRESENTVSYNC:0));
        if (!r)
            r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
        if (!r)
            throw runtime_error(SDL_GetError());
        SDL_RenderSetLogicalSize(r, W, H);
        if (gl)
            cerr << (oceanGL.init() ? "OpenGL Core" : "SDL fallback") << endl;
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        {
            auto app = std::make_unique<UI>(test||!scene.empty() ? 847 : seed);
            auto& u = *app;
            if(!scene.empty()){
                if(gl&&!oceanGL.available)throw runtime_error("OpenGL unavailable");
                u.testing=true;
                lab::run(u,scene,samples,output);
            }else{
            u.music.open(!test);
            u.testing = test;
            u.graphics(false);
            u.preferences19(false);
            u.slots();
            if (benchmark)
                measure(u);
            else if (test)
                test_ui(u);
            else {
                auto prev = SDL_GetPerformanceCounter();
                while (!u.quit) {
                    auto now = SDL_GetPerformanceCounter();
                    double dt = double(now - prev) / SDL_GetPerformanceFrequency();
                    prev = now;
                    u.times26[u.samples26++%u.times26.size()]=dt*1000;
                    u.update(min(dt, .25));
                    u.frame();
                    SDL_RenderPresent(r);
                    SDL_Event e;
                    while (SDL_PollEvent(&e))
                        u.event(e);
                    SDL_RendererInfo info{};
                    if(!SDL_GetRendererInfo(r,&info)&&!(info.flags&SDL_RENDERER_PRESENTVSYNC))SDL_Delay(1);
                }
                }
            }
        }
        oceanGL.shutdown();
        SDL_DestroyRenderer(r);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 0;
    } catch (exception& e) {
        cerr << e.what() << "\n";
#ifdef _WIN32
        if (!test)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Пепельные короны", e.what(), nullptr);
#endif
        SDL_Quit();
        return 1;
    }
}
