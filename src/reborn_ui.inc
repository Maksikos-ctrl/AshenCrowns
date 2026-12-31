int lang = 0, bind = -1, view19 = 0, zone19 = 0, tile19 = 15, plan19 = 1, room19 = -1,
    catalog19 = 0, filter19 = 0;
bool settings19 = false;
double yaw19 = .42, zoom19 = 69, goal19 = 69, px19 = 0, pz19 = 0, clock19 = 11.2;
quest::Body walker19{}, outside19{};
string news19;
array<int, 7> key19{SDLK_b, SDLK_j, SDLK_u, SDLK_n, SDLK_t, SDLK_c, SDLK_r};
map<string, array<string, 3>> words19;
vector<array<string, 3>> names19;
string tr(string a, string b, string c) const {
    return lang == 1 ? b : lang == 2 ? c : a;
}
void read19() {
    ifstream in("data/reborn.txt");
    string l;
    while (getline(in, l)) {
        if (!l.empty() && l.back() == '\r')
            l.pop_back();
        size_t a = l.find('|'), b = l.rfind('|');
        if (a >= b)
            continue;
        array<string, 3> row{l.substr(0, a), l.substr(a + 1, b - a - 1), l.substr(b + 1)};
        names19.push_back(row);
        words19[row[0]] = row;
    }
    if (names19.size() < 45)
        throw runtime_error("data/reborn.txt");
}
void preferences19(bool save) {
    if (testing || music.settings.empty())
        return;
    auto path = music.settings.parent_path() / "controls.cfg";
    if (save) {
        ofstream file(path);
        file << lang;
        for (auto k : key19)
            file << " " << k;
        return;
    }
    ifstream file(path);
    int a;
    auto keys = key19;
    if (!(file >> a) || a < 0 || a > 2)
        return;
    for (auto& k : keys)
        if (!(file >> k) || k < 'a' || k > 'z' || k == 'm' || k == 'k')
            return;
    for (auto k : keys)
        if (count(keys.begin(), keys.end(), k) != 1)
            return;
    lang = a;
    key19 = keys;
}
string hot19(int i) {
    return string(SDL_GetKeyName(key19[i]));
}
void controls19() {
    box(0, 0, W, H, 0x0d1b25);
    box(106, 79, 1228, 772, 0x192f38);
    box(116, 89, 1208, 752, 0x977846, 255, true);
    text(164, 130, tr("Настройки", "Preferences", "Nastavenia"), 39, gold, 0, true);
    for (int j = 0; j < 3; j++)
        button(
            688 + j * 194, 133, 179, 49, array<string, 3>{"Русский", "English", "Slovenčina"}[j],
            [this, j] {
                lang = j;
                preferences19(true);
            },
            lang == j, 18);
    text(164, 232,
         tr("На карте  /  выберите букву A–Z", "Map shortcuts  /  press A–Z",
            "Skratky na mape  /  stlačte A–Z"),
         19, gold);
    array<string, 7> actions = {tr("Строительство", "Construction", "Výstavba"),
                                tr("Мир", "World", "Svet"),
                                "Наука",
                                tr("Флот", "Fleet", "Flotila"),
                                "Торговля",
                                tr("Двор", "Court", "Dvor"),
                                "Путь героя"};
    for (int j = 0; j < 7; j++) {
        text(168, 292 + j * 63, actions[j], 20);
        button(
            534, 284 + j * 63, 105, 46, j == bind ? "…" : hot19(j), [this, j] { bind = j; },
            bind == j, 20);
    }
    text(706, 230, tr("Размер окна", "Window size", "Veľkosť okna"), 20, gold);
    for (int j = 0; j < 3; j++)
        button(706, 283 + j * 61, 504, 44,
               array<string, 3>{"1920 × 1080   /   FHD", "2560 × 1440   /   QHD",
                                "3840 × 2160   /   UHD"}[j],
               [j] {
                   auto win = SDL_RenderGetWindow(r);
                   if (win) {
                       int x = array<int, 3>{1920, 2560, 3840}[j];
                       SDL_SetWindowSize(win, x, x * 9 / 16);
                       SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
                   }
               });
    button(706, 478, 504, 50,
           tr("Детализация", "Detail", "Podrobnosti") + "   " + to_string(field.detail + 1) +
               " / 3",
           [this] {
               field.detail = (field.detail + 1) % 3;
               graphics(true);
           });
    button(
        706, 546, 504, 50, "FPS",
        [this] {
            showFPS = !showFPS;
            graphics(true);
        },
        showFPS);
    button(165,750,325,48,tr("Дальность","View range","Dohľad")+"   "+to_string(field.range21+1)+" / 3",[this]{field.range21=(field.range21+1)%3;graphics(true);});
    button(506,750,320,48,"SSAO   /   F3",[this]{field.occlusion21=!field.occlusion21;graphics(true);},field.occlusion21);
    text(710, 634, oceanGL.available ? "OpenGL Core  /  GLSL 330" : "SDL2", 19, green);
    for(int i=0;i<4;i++){
        int d=min(i,2),view=max(i-1,0);bool ao=i>=2;
        button(704+128*i,672,121,43,array<string,4>{"Low","Medium","High","Ultra"}[i],
            [this,d,view,ao]{field.detail=d;field.range21=view;field.occlusion21=ao;graphics(true);},
            field.detail==d&&field.range21==view&&field.occlusion21==ao,16);
    }
    button(
        940, 750, 299, 48, tr("Назад", "Back", "Späť") + "   Esc",
        [this] {
            settings19 = false;
            bind = -1;
        },
        true, 18);
}
void board19(bool atlas) {
    openPanel(atlas ? 28 : 29);
    view19 = 0;
    room19 = -1;
    zone19 = sel - 1;
    if (!atlas && w.lands[zone19].owner != player)
        zone19 = max(0, w.states[player].capital - 1);
    yaw19 = atlas ? 0 : .46;
    px19 = pz19 = 0;
    goal19 = zoom19 = atlas ? 155 : 69;
    clock19 = 11.2;
    tile19 = 15;
    plan19 = 1;
    catalog19 = 0;
    news19.clear();
}
int door19() const {
    int n = -1;
    double best = 3.45;
    auto& d = game.domain.towns[zone19];
    for (int i = 0; i < 121; i++)
        if (d.lots[i].kind >= 2 && d.lots[i].ready <= w.elapsed) {
            double q = hypot(walker19.x - (i % 11 - 5) * 4, walker19.z - (i / 11 - 5) * 4);
            if (q < best) {
                best = q;
                n = i;
            }
        }
    return n;
}
void enter19() {
    if (room19 >= 0) {
        room19 = -1;
        walker19 = outside19;
        return;
    }
    int n = door19();
    if (n < 0 || walker19.horse)
        return;
    room19 = n;
    outside19 = walker19;
    walker19 = {};
    walker19.z = -1.98;
    music.play(Music::Joinery, .36f);
}
void step19(double dt) {
    auto k = SDL_GetKeyboardState(nullptr);
    double turn = (k[SDL_SCANCODE_E] - k[SDL_SCANCODE_Q]) * dt * 1.52;
    zoom19 = lerp(zoom19, goal19, min(1., dt * 8));
    double x = k[SDL_SCANCODE_D] - k[SDL_SCANCODE_A], z = k[SDL_SCANCODE_W] - k[SDL_SCANCODE_S];
    if (!view19) {
        yaw19 += turn;
        if (panel == 28) {
            px19 = clamp(px19 + x * dt * 24, -50., 50.);
            pz19 = clamp(pz19 + z * dt * 24, -32., 32.);
        }
        return;
    }
    clock19 = fmod(clock19 + dt * .14, 24.);
    auto& b = walker19;
    b.yaw += turn;
    double cs = cos(b.yaw), sn = sin(b.yaw),
           step = dt * (b.horse ? 7. : 3.65) / max(1., hypot(x, z));
    auto pass = [&](double X, double Z) {
        if (room19 >= 0)
            return abs(X) < 3.7 && Z > -3.2 && Z < .92;
        if (max(abs(X), abs(Z)) > 20.92)
            return false;
        int col = int(round(X / 4)), row = int(round(Z / 4));
        return game.domain.towns[zone19].lots[(row + 5) * 11 + col + 5].kind <= 1 ||
               max(abs(X - col * 4), abs(Z - row * 4)) > 1.75;
    };
    double X = b.x + (x * cs + z * sn) * step, Z = b.z + (z * cs - x * sn) * step;
    double bx = b.x, bz = b.z;
    if (pass(X, b.z))
        b.x = X;
    if (pass(b.x, Z))
        b.z = Z;
    double v = hypot(b.x - bx, b.z - bz);
    b.pace = lerp(b.pace, v / max(.001, dt), min(1., dt * 10));
    double old = b.cycle;
    b.cycle += v * 2.7;
    if (int(b.cycle / 3.14) != int(old / 3.14))
        music.variation(b.horse ? Music::Hoof27 : Music::Step27, .41f, sin(b.cycle * .51) * .37);
}
void back19() {
    if (room19 >= 0) {
        enter19();
        return;
    }
    if (view19) {
        view19 = 0;
        return;
    }
    panel = 0;
    dirty = true;
}
void point19(int x, int y) {
    if (view19 || x >= 1090 || y < 85 || y > 856)
        return;
    double best = 1e6;
    int select = -1;
    for (int j = 0; j < (panel == 28 ? 240 : 121); j++) {
        auto p = field.marks[j];
        if (p.z <= 0)
            continue;
        double d = hypot(p.x * 1.5 - x, p.y * 1.5 - y);
        if (d < best && d < 4250 * p.z) {
            select = j;
            best = d;
        }
    }
    if (select < 0)
        return;
    if (panel == 28)
        zone19 = select;
    else
        tile19 = select;
    news19.clear();
}
bool input19(const SDL_Event& e) {
    bool press = e.type == SDL_KEYDOWN && !e.key.repeat;
    auto sym = press ? e.key.keysym.sym : 0;
    if (!settings19 && panel != 28 && panel != 29) {
        if (press && sym == SDLK_F2 && menu) {
            settings19 = true;
            return true;
        }
        if (press && !menu && !modal() && !game.b.land && cinema < 0 &&
            game.road.mode == quest::Map) {
            for (int i = 0; i < 7; i++)
                if (sym == key19[i]) {
                    switch (i) {
                    case 0:
                        board19(false);
                        break;
                    case 1:
                        board19(true);
                        break;
                    case 2:
                        chartDoor();
                        break;
                    case 3:
                        seaDoor();
                        break;
                    case 4:
                        marketDoor();
                        break;
                    case 5:
                        palaceDoor();
                        break;
                    case 6:
                        takeRoad();
                        break;
                    }
                    return true;
                }
            if (sym == SDLK_u || sym == SDLK_r || sym == SDLK_t || sym == SDLK_n || sym == SDLK_c)
                return true;
        }
        return false;
    }
    if (e.type == SDL_QUIT) {
        quit = true;
        return true;
    }
    if (e.type == SDL_MOUSEMOTION) {
        mx = e.motion.x;
        my = e.motion.y;
    }
    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
        click(e.button.x, e.button.y);
    if (settings19) {
        if (sym == SDLK_ESCAPE) {
            if (bind >= 0)
                bind = -1;
            else
                settings19 = false;
        } else if (bind >= 0 && sym >= 'a' && sym <= 'z' && sym != 'm' && sym != 'k') {
            auto it = find(key19.begin(), key19.end(), sym);
            if (it != key19.end())
                swap(*it, key19[bind]);
            else
                key19[bind] = sym;
            bind = -1;
            preferences19(true);
        }
        return true;
    }
    if (sym == SDLK_ESCAPE)
        back19();
    if (e.type == SDL_MOUSEWHEEL)
        goal19 = clamp(goal19 - e.wheel.y * 6., panel == 28 ? 55. : 36., panel == 28 ? 203. : 94.);
    if (view19 && sym == SDLK_f)
        enter19();
    if (view19 && sym == SDLK_h && room19 < 0)
        walker19.horse = !walker19.horse;
    return true;
}
void boardView19() {
    bool globe = panel == 28;
    auto& d = game.domain;
    auto& s = w.states[player];
    if (globe)
        field.globe19(game, w, zone19, filter19, moment, zoom19, yaw19, px19, pz19);
    else
        field.quarter19(game, w, zone19, tile19, moment, clock19, view19 ? walker19.yaw : yaw19,
                        zoom19, view19 ? &walker19 : nullptr, room19);
    if (view19) {
        box(0, 878, 1440, 52, bg, 202);
        int site = room19 >= 0 ? room19 : door19();
        box(16, 16, 374, 81, bg, 225);
        text(36, 26, w.lands[zone19].name, 22, gold, 0, true);
        text(36, 61,
             dial(clock19) + "    /    " + to_string(s.gold) + "  •  " +
                 to_string(game.road.health) + " HP",
             17);
        if (site >= 0) {
            auto id = d.towns[zone19].lots[site].kind;
            box(450, 755, 540, 119, bg, 232);
            text(720, 769, names19[id - 1][lang], 22, gold, 1, true);
            button(
                465, 812, 246, 43,
                room19 < 0 ? (walker19.horse ? tr("Спешиться  H", "Dismount  H", "Zosadnúť  H")
                                             : tr("Войти   F", "Enter   F", "Vstúpiť   F"))
                           : tr("На улицу   F", "Leave   F", "Odísť   F"),
                [this] {
                    if (walker19.horse)
                        walker19.horse = false;
                    else
                        enter19();
                },
                true);
            if (room19 >= 0) {
                int group = (id - 2) / 6;
                button(
                    724, 812, 252, 43,
                    group == 5 ? tr("Урок +5   /   16", "Study +5   /   16", "Výuka +5   /   16")
                    : group == 1 || group == 3
                        ? tr("Зерно +2   /   14", "Grain +2   /   14", "Obilie +2   /   14")
                        : tr("Здоровье +15   /   12", "Heal +15   /   12", "Zdravie +15   /   12"),
                    [this, group] {
                        auto& gold19 = w.states[player].gold;
                        auto& points = game.atlas.nation[player].points;
                        auto& wheat = game.stock(zone19, trade::Grain);
                        bool grain = group == 1 || group == 3;
                        int cost = group == 5 ? 16 : grain ? 14 : 12;
                        if (gold19 < cost || (group == 5 ? points > 1995
                                              : grain    ? wheat > 98
                                                         : game.road.health >= 100))
                            return;
                        gold19 -= cost;
                        if (group == 5)
                            points += 5;
                        else if (grain)
                            wheat += 2;
                        else
                            game.road.health = min(100, game.road.health + 15);
                        music.play(Music::Seal);
                    });
            } else
                text(835, 820, "WASD    /    Q E", 18, dim, 1);
        }
        if (room19 < 0)
            button(975, 24, 235, 43, tr("Улица заданий", "Quest street", "Ulica úloh"), [this] {
                sel = zone19 + 1;
                panel = 0;
                view19 = 0;
                takeRoad();
            });
        button(1225, 24, 185, 43, tr("Назад", "Back", "Späť") + "   Esc", [this] { back19(); });
        text(24, 888,
             tr("WASD   движение    Q / E   поворот    H   конь    F   дверь",
                "WASD   move    Q / E   turn    H   horse    F   door",
                "WASD   pohyb    Q / E   otočiť    H   kôň    F   dvere"),
             17);
        return;
    }
    box(0, 0, W, 83, 0x10212b, 249);
    box(0, 81, W, 2, 0xbc9556);
    box(1087, 83, 353, 847, 0x11232a, 249);
    box(1087, 82, 1, 848, 0x9b7c4c);
    text(30, 18, globe ? tr("Атлас мира", "World atlas", "Atlas sveta") : w.lands[zone19].name, 32,
         gold, 0, true);
    text(472, 29,
         globe ? "240  /  " + tr("ПРОВИНЦИЙ", "PROVINCES", "PROVINCIÍ")
               : tr("СТРОИТЕЛЬСТВО", "CONSTRUCTION", "VÝSTAVBA"),
         16, dim);
    text(1036, 26, to_string(s.gold) + "  " + tr("зол.", "gold", "zl."), 21, gold, 2);
    button(1110, 18, 307, 47, tr("К кампании    Esc", "Campaign    Esc", "Kampaň    Esc"),
           [this] { back19(); });
    box(0, 859, 1087, 71, bg, 241);
    text(28, 883,
         globe ? tr("Колесо   масштаб    /    WASD   сдвиг    /    Q E   поворот",
                    "Wheel   zoom    /    WASD   pan    /    Q E   turn",
                    "Koliesko   mierka    /    WASD   posun    /    Q E   otočiť")
               : tr("Участок у дороги   /   Q E   поворот   /   Колесо   масштаб",
                    "Pick a roadside lot   /   Q E   turn   /   Wheel   zoom",
                    "Pozemok pri ceste   /   Q E   otočiť   /   Koliesko   mierka"),
         16, ink);
    if (globe) {
        for (int j = 0; j < 3; j++)
            button(
                24 + 170 * j, 103, 159, 40,
                j == 0   ? tr("Рельеф", "Relief", "Reliéf")
                : j == 1 ? "Владения"
                         : "Население",
                [this, j] { filter19 = j; }, filter19 == j);
        int i = zone19 % 60;
        bool mainland = zone19 < 60, isle = zone19 >= 60 && zone19 < 120;
        auto& coast = game.atlas.coast[max(0, zone19 - 120)];
        auto& l = game.ocean.islands[i];
        bool seen = mainland || (isle ? l.seen : (coast.seen & (1 << player)) != 0);
        int owner = mainland ? w.lands[i].owner : isle ? l.owner : coast.master;
        string title = mainland ? w.lands[i].name
                       : isle   ? game.islandNames[i]
                                : game.names18[zone19 - 120];
        text(1111, 124,
             tr("ЗЕМЛЯ", "LAND", "ÚZEMIE") + "   " + to_string(zone19 + 1) + "   /   240", 16, dim);
        text(1111, 169, seen ? title : tr("Туман войны", "Uncharted", "Neznáma zem"), 23, gold, 0,
             true);
        if (seen) {
            text(1111, 224, owner < 6 || isle ? house(owner) : game.nations18[owner - 6], 17);
            text(1111, 267,
                 to_string(mainland ? w.lands[i].pop
                           : isle   ? l.population
                                    : coast.people) +
                     "   " + tr("жителей", "people", "obyvateľov"),
                 18, green);
        }
        button(
            1110, 342, 305, 49,
            mainland ? tr("К провинции", "Select province", "Vybrať provinciu")
            : isle   ? tr("К флоту", "Fleet", "Flotila")
                     : "Экспедиции",
            [this, i, mainland, isle] {
                if (mainland) {
                    panel = 0;
                    sel = i + 1;
                    dirty = true;
                } else if (isle) {
                    seaDoor();
                    island = i;
                } else {
                    chartDoor();
                    shore = zone19 - 120;
                    desk = 1;
                }
            },
            true, 18);
        if (mainland && owner == player)
            button(1110, 411, 305, 48, tr("Застройка", "Town planning", "Výstavba"), [this, i] {
                sel = i + 1;
                board19(false);
            });
        if (zone19 >= 120) {
            auto& f = d.armies[player];
            text(1110, 438, tr("Экспедиционный корпус", "Overseas army", "Zámorská armáda"), 19,
                 gold, 0, true);
            text(1110, 491,
                 to_string(f.men) + " / 600     •     " + to_string(f.wins) +
                     tr(" побед", " wins", " víťazstiev"),
                 18);
            if (f.target >= 0)
                text(1110, 535,
                     "→ " + to_string(f.target + 121) + "   /   " + to_string(f.due - w.elapsed) +
                         tr(" дн.", " days", " dní"),
                     16, green);
            else if (f.peace > w.elapsed)
                text(1110, 535,
                     tr("Перемирие", "Truce", "Prímerie") + "  " + to_string(f.peace - w.elapsed),
                     17, dim);
            else if (seen && owner >= 6)
                text(1110, 535,
                     tr("Войска соперника", "Enemy troops", "Súper") + "   " +
                         to_string(d.armies[owner].men),
                     16);
            button(
                1110, 594, 305, 46,
                tr("Нанять 50   /   60 зол.", "Recruit 50   /   60 gold", "Najať 50   /   60 zl."),
                [this] {
                    news19 = game.levyAbroad(w, player)
                                 ? "+50"
                                 : tr("Недоступно", "Unavailable", "Nedostupné");
                });
            if (seen && owner >= 6) {
                text(1110, 671,
                     tr("Поход разрывает договор", "Attack ends the treaty", "Útok ukončí dohodu"),
                     16, dim);
                button(1110, 708, 305, 45,
                       tr("В поход   /   35 зол.", "Attack   /   35 gold", "Útok   /   35 zl."),
                       [this] {
                           news19 = game.sortie(w, player, zone19 - 120)
                                        ? tr("Войска в пути", "Marching", "Na pochode")
                                        : tr("Недоступно", "Unavailable", "Nedostupné");
                       });
            }
        }
        auto mark = field.marks[zone19];
        int x = mark.x * 1.5, y = mark.y * 1.5;
        if (x > 30 && x < 1053 && y > 155 && y < 835) {
            box(x - 23, y - 13, 46, 26, bg);
            text(x, y - 11, to_string(zone19 + 1), 16, gold, 1);
        }
    } else {
        auto& town = d.towns[zone19];
        auto pin = field.marks[tile19];
        int sx = int(pin.x * 1.5), sy = int(pin.y * 1.5);
        if (sx > 20 && sx < 1057 && sy > 160 && sy < 853) {
            box(sx - 20, sy - 54, 40, 26, bg);
            box(sx - 1, sy - 28, 2, 23, gold);
            text(sx, sy - 53, to_string(tile19 + 1), 16, gold, 1);
        }

        auto l = town.lots[tile19];
        text(1111, 112,
             tr("УЧАСТОК", "LOT", "PARCELA") + "   " + to_string(tile19 + 1) + "    /    " +
                 to_string(game.stock(zone19, trade::Wood)) + tr(" древес.", " wood", " dreva"),
             15, dim);
        text(1111, 149, l.kind ? names19[l.kind - 1][lang] : tr("Свободен", "Empty", "Voľná"), 21,
             gold, 0, true);
        if (l.ready > w.elapsed)
            text(1411, 151, to_string(l.ready - w.elapsed) + tr(" дн.", " d.", " d."), 16, green,
                 2);
        for (int j = 0; j < 9; j++) {
            int id = catalog19 * 9 + j + 1;
            button(
                1110, 198 + j * 42, 305, 37, names19[id - 1][lang],
                [this, id] {
                    plan19 = id;
                    news19.clear();
                },
                plan19 == id, 16);
        }
        for (int j = 0; j < 5; j++)
            button(
                1111 + j * 63, 587, 53, 35, to_string(j + 1),
                [this, j] {
                    catalog19 = j;
                    plan19 = j * 9 + 1;
                    news19.clear();
                },
                j == catalog19);
        const int group = (plan19 - 2) / 6;
        auto effect =
            plan19 == 1  ? tr("Открывает соседние участки", "Connects adjacent lots",
                              "Pripojí susedné parcely")
            : group == 0 ? tr("+2 жителя в месяц", "+2 people monthly", "+2 obyvatelia mesačne")
            : group <= 2 ? tr("+1 золота в месяц", "+1 gold monthly", "+1 zlato mesačne")
            : group == 3 ? tr("+1 зерна за квартал", "+1 grain quarterly", "+1 obilie za štvrťrok")
            : group == 4 ? tr("+1 лояльности в год", "+1 loyalty yearly", "+1 vernosť ročne")
            : group == 5 ? tr("+3 знания в год", "+3 knowledge yearly", "+3 znalosti ročne")
                         : tr("+1 оружие в год", "+1 arms yearly", "+1 zbraň ročne");
        text(1110, 625, effect, 15, green);
        text(1110, 651,
             to_string(crown::cost(plan19)) + tr(" зол.   /   ", " gold   /   ", " zl.   /   ") +
                 to_string((plan19 + 2) / 7) + tr(" дер.   /   ", " wood   /   ", " dreva   /   ") +
                 to_string(crown::days(plan19)) + tr(" дн.", " days", " dní"),
             16, dim);
        button(
            1110, 696, 305, 51, tr("Строить", "Build", "Stavať"),
            [this] {
                bool ok = game.buildLot(w, zone19, tile19, plan19);
                news19 = ok ? tr("Готово к работам", "Order placed", "Objednané")
                            : tr("Проверьте участок и ресурсы", "Check the lot and resources",
                                 "Skontroluj parcelu a zásoby");
                if (ok)
                    music.play(Music::Joinery, .83f,
                               clamp(float(field.marks[tile19].x / 480 - 1), -.94f, .94f));
            },
            true, 18);
        button(1110, 763, 305, 47,
               ((game.road.place < 0 ? w.states[player].capital - 1 : game.road.place) == zone19
                    ? tr("Прогулка", "Walk the streets", "Prechádzka")
                    : tr("В путь   /   4", "Travel   /   4", "Cestovať   /   4")),
               [this] { walk20(); });
        button(826, 875, 228, 40, dial(clock19) + "     + 4 h",
               [this] { clock19 = fmod(clock19 + 4, 24.); });
    }
    text(1110, 854, news19, 15, gold);
}
