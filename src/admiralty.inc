int island = 1, seaTab = 0, flagship = 0, vessel = 0, navalOrder = sea::Hunt;
bool practice = false, freezeSea = true;
double seaTime = 0, seaYaw = 0, seaZoom = 85, seaX = 0, seaZ = 0;
string admiralTitle(int n) {
    return array<string, 5>{"Шкипер", "Капитан", "Коммодор", "Адмирал",
                            "Владыка морей"}[min(4, n / 50)];
}
string house(int i) {
    return i < 0 ? "Свободная земля" : i < 6 ? w.states[i].name : game.kingdoms[i - 6];
}
C ensign(int a) {
    return a < 0   ? 0x78a883
           : a < 6 ? w.states[a].color
                   : array<C, 3>{0xe59269, 0xb097ca, 0x55c6b3}[a - 6];
}
void seaDoor() {
    openPanel(23);
    seaTab = 0;
    vessel = 0;
}
void seaBattle(bool demo) {
    practice = demo;
    openPanel(24);
    freezeSea = true;
    seaTime = seaYaw = seaX = seaZ = 0;
    seaZoom = 85;
    navalOrder = sea::Hunt;
    auto& b = game.ocean.clash;
    flagship = 0;
    for (int i = 0; i < int(b.units.size()); ++i)
        if (b.units[i].side == (player == b.defender) && b.units[i].boat.kind != 5) {
            flagship = i;
            break;
        }
}
void sampleSea() {
    start(4);
    auto& o = game.ocean;
    for (int a : {player, 6}) {
        auto& f = o.fleets[a];
        f.boats.clear();
        for (int k : {1, 2, 3, 1, 0, 4}) {
            auto& d = game.designs[k];
            f.boats.push_back({k, d.hull, d.crew, 0});
        }
    }
    o.clash = game.engage(player, 6, 12);
    seaBattle(true);
}
void seaMsg(bool ok, string success, string why) {
    msg = ok ? success : why;
    if (ok)
        music.play(Music::Bell, .55f);
}
void atlasSea() {
    auto& o = game.ocean;
    auto& f = o.fleets[player];
    box(26, 144, 963, 661, 0x113a4a);
    for (int n = 0; n < 560; n++) {
        int x = 38 + n * 7919 % 931, y = 156 + (n * 677 % 636);
        box(x, y, 3 + n % 9, 1, n % 4 ? 0x1a4d5e : 0x295a6a);
    }
    for (int i = 0; i < 60; ++i) {
        auto& p = o.islands[i];
        int x = 76 + i % 10 * 94 + (i * 3 % 13) - 5, y = 192 + i / 10 * 108 + (i * 7 % 11) - 5;
        SDL_Rect area{x - 44, y - 40, 89, 96};
        buttons.push_back({area, [this, i] {
                               island = i;
                               msg.clear();
                           }});
        if (p.seen) {
            for (int a = 2; a >= 0; a--) {
                C shade = a == 2 ? 0x287782 : a ? 0xedca85 : ensign(p.owner);
                for (int j = -17 - a * 3; j <= 17 + a * 3; ++j) {
                    double t = double(j) / (18 + a * 3);
                    int w = int((23 + a * 5 + 4 * sin(j * .36 + i * 4.) + 4 * cos(i * 3.)) *
                                sqrt(1 - t * t));
                    box(x - w + int(4 * sin(i + j * .21)), y + j, w * 2 + 1, 1, shade);
                }
            }
            if (p.owner >= 0) {
                box(x - 6, y - 9, 13, 16, 0x43332a);
                box(x - 4, y - 8, 9, 13, 0xe6d6a5);
                box(x - 1, y - 22, 2, 14, ink);
                box(x, y - 22, 13, 8, ensign(p.owner));
                if (p.fort)
                    for (int s : {-1, 1})
                        box(x - 3 + s * 8, y - 5, 6, 13, 0xffeed3);
            }
            text(x, y + 30, game.islandNames[i], 14, ink, 1, true);
        } else {
            for (int j = -21; j < 22; j++) {
                int w = 33 + int(6 * cos(j * .24 + i * .85));
                box(x - w, y + j, 2 * w, 1, 0x224957);
            }
            text(x, y - 13, "?", 20, 0x74939d, 1);
        }
        SDL_Point cursor{mx, my};
        if (i == island || SDL_PointInRect(&cursor, &area))
            box(x - 43, y - 38, 87, 92, i == island ? gold : dim, 255, true);
        if (i == f.target) {
            box(x - 34, y - 35, 67, 18, gold);
            text(x, y - 35, to_string(f.eta - w.elapsed) + " дн.", 13, bg, 1);
        }
    }
    auto& p = o.islands[island];
    int X = 1020;
    box(1002, 144, 411, 661, 0x1e3135);
    text(X, 164, "ЗЕМЛЯ   " + to_string(61 + island) + "  /  120", 15, dim);
    text(X, 198, p.seen ? game.islandNames[island] : "Неизвестные воды", 27, gold, 0, true);
    if (p.seen) {
        text(X, 250, house(p.owner), 19, ink);
        text(X, 289, game.wares[p.resource].name + "    × " + to_string(p.goods), 18, green);
        text(X, 324, "Жители   " + to_string(p.population) + "     Форт   " + to_string(p.fort),
             17);
        if (p.owner >= 0)
            text(X, 360, "Кораблей у державы   " + to_string(o.fleets[p.owner].boats.size()), 16,
                 dim);
        if (p.peace > w.elapsed)
            text(X, 387, "Перемирие ещё " + to_string(p.peace - w.elapsed) + " дн.", 15, gold);
    } else
        text(X, 268, "Исследуйте соседний с открытым остров.", 15, dim);
    string caption[] = {"Разведать воды    −12", "Основать колонию    −110",
                        "Атаковать остров    −45", "Забрать товары    −6"};
    for (int m = 0; m < 4; ++m)
        button(
            X, 432 + 54 * m, 374, 44, caption[m],
            [this, m] {
                string why[] = {"Выберите соседнюю область, проверьте экипаж и казну.",
                                "Нужны свободный остров, транспорт и 110 золотых.",
                                "Нужна чужая земля без перемирия и 45 золотых.",
                                "Нужен когг и товар в своей колонии."};
                auto& f = game.ocean.fleets[player];
                string cause = f.target >= 0                          ? "Флот уже в море."
                               : game.closed(w, player, player, true) ? "Выход закрыт блокадой."
                                                                      : why[m];
                seaMsg(game.sail(w, player, island, m),
                       "Флот вышел. Вернитесь на карту и нажмите пробел.", cause);
            },
            m == (!p.seen             ? 0
                  : p.owner < 0       ? 1
                  : p.owner == player ? 3
                                      : 2));
    button(X, 650, 374, 44, "Укрепить гавань    −95", [this] {
        seaMsg(game.bastion(w, player, island), "Береговые орудия готовы.",
               "Нужна своя колония, 95 золотых и уровень ниже 3.");
    });
    text(X, 715, "Транспорт перевозит поселенцев.", 16, dim);
    text(X, 749, "Когг вывозит до 12 ед. товара.", 16, dim);
}
void dockyard() {
    auto& f = game.ocean.fleets[player];
    int berth = game.berth(w, player);
    box(25, 145, 680, 662, 0x203337);
    box(718, 145, 697, 662, 0x1b2d32);
    text(50, 169, "Верфь", 27, gold, 0, true);
    text(50, 218,
         berth < 0 ? "Наёмная верфь   /   +40 за материалы"
                   : game.towns[berth].name + "    •    Дерево " + to_string(game.stock(berth, 1)) +
                         "    •    Железо " + to_string(game.stock(berth, 2)),
         18);
    for (int i = 0; i < 5; i++) {
        int y = 270 + i * 91;
        auto& d = game.designs[i];
        text(51, y, d.name, 21, ink, 0, true);
        text(235, y + 3, "Корпус " + to_string(d.hull) + "     Урон " + to_string(d.guns), 16);
        text(52, y + 34,
             "Дерево " + to_string(d.wood) + "    Железо " + to_string(d.iron) + "    Ход " +
                 to_string(d.speed) + "    Срок " + to_string(d.days) + " дн.",
             15, dim);
        button(
            500, y + 1, 181, 54, "Строить   −" + to_string(d.price + (berth < 0 ? 40 : 0)),
            [this, i] {
                seaMsg(game.shipwright(w, player, i), "Заказ принят на верфи.",
                       "Проверьте ресурсы, очередь и лимит флота.");
            },
            i == f.build);
    }
    text(51, 746,
         f.build < 0 ? "Стапель свободен"
                     : game.designs[f.build].name + "   /   " +
                           (f.ready <= w.elapsed ? string("Ждёт возвращения флота")
                                                 : to_string(f.ready - w.elapsed) + " дн."),
         19, gold);
    text(748, 170, "Эскадра    " + to_string(f.boats.size()) + " / 8", 24, gold, 0, true);
    text(1383, 177, "Резерв   " + to_string(f.reserve), 18, ink, 2);
    for (int i = 0; i < int(f.boats.size()); i++) {
        auto& h = f.boats[i];
        auto& d = game.designs[h.kind];
        int y = 220 + 48 * i;
        button(746, y, 175, 40, d.name, [this, i] { vessel = i; }, i == vessel);
        text(940, y + 9,
             "Корпус " + to_string(h.hp) + "/" + to_string(d.hull) + "    Люди " +
                 to_string(h.crew) + "/" + to_string(d.crew) + "    Опыт " + to_string(h.xp),
             16);
    }
    int actions[] = {-1, 1, 0, 2};
    string titles[] = {"Снять 5", "Назначить 5", "Ремонт −20", "Нанять 10  −15"};
    for (int j = 0; j < 4; j++)
        button(744 + j * 163, 613, 154, 44, titles[j], [this, n = actions[j]] {
            seaMsg(game.hands(w, player, vessel, n), "Приказ выполнен.",
                   "Проверьте резерв, прочность, деньги и возвращение флота.");
        });
    for (int j = 0; j < 2; j++) {
        string name = j ? "Ирса • абордаж +7" : "Роэн • ремонт +6";
        button(
            744 + j * 326, 681, 316, 45, name,
            [this, j] {
                auto& f = game.ocean.fleets[player];
                if (f.target < 0)
                    f.admiral = j;
            },
            j == f.admiral);
        text(750 + j * 326, 744,
             admiralTitle(f.fame[j]) + "   /   " + to_string(f.fame[j]) + " опыта", 16);
    }
}
void navalOffice() {
    auto& o = game.ocean;
    auto& f = o.fleets[player];
    box(0, 0, W, H, 0x101e23);
    text(36, 21, "Морской совет", 32, gold, 0, true);
    text(432, 32,
         "Острова   " + to_string(game.islandsOf(player)) + "     •     Доход в месяц   " +
             num(f.balance) + "     •     Казна   " + to_string(w.states[player].gold),
         18);
    button(1190, 20, 220, 46, "На карту   Esc", [this] { panel = 0; });
    for (int j = 0; j < 2; j++)
        button(
            30 + 305 * j, 85, 294, 43, j ? "Верфь и адмиралы" : "Морская карта",
            [this, j] {
                seaTab = j;
                msg.clear();
            },
            j == seaTab);
    text(661, 97,
         f.target < 0 ? "Флот в гавани" : "В пути   /   " + to_string(f.eta - w.elapsed) + " дн.",
         17, green);
    text(1395, 97, "Таласса     •     Орден Волн     •     Семь Гаваней", 16, dim, 2);
    if (seaTab)
        dockyard();
    else
        atlasSea();
    text(31, 830, msg.empty() ? o.bulletin : msg, 18, gold);
    text(31, 873,
         "Время остановлено. Вернитесь на материк, чтобы продолжить поход. Клавиша N открывает "
         "морской совет.",
         17, dim);
    if (!o.charter) {
        buttons.clear();
        box(0, 0, W, H, 0x081519, 187);
        box(323, 261, 794, 391, 0x18272a);
        box(323, 261, 794, 391, gold, 255, true);
        text(720, 303, "Хартия дальних морей", 32, gold, 1, true);
        text(720, 391, "60 островов, три морские державы и собственная эскадра.", 20, ink, 1);
        text(720, 436, "После подписания начнутся походы и выплаты экипажам.", 19, dim, 1);
        text(720, 473, "Расходы стартового флота составят 5 монет в месяц.", 17, dim, 1);
        button(395, 544, 268, 53, "Назад", [this] { panel = 0; });
        button(
            677, 544, 354, 53, "Подписать хартию",
            [this] {
                game.ocean.charter = true;
                music.play(Music::Bell);
            },
            true, 19);
    }
}
void navalStep(double dt) {
    auto keys = SDL_GetKeyboardState(nullptr);
    seaYaw += dt * (keys[SDL_SCANCODE_E] - keys[SDL_SCANCODE_Q]);
    seaX = clamp(seaX + dt * 21 * (keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A]), -38., 38.);
    seaZ = clamp(seaZ + dt * 21 * (keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S]), -22., 22.);
    auto& b = game.ocean.clash;
    if (freezeSea || !b.active())
        return;
    seaTime += dt;
    while (seaTime >= .1 && b.active()) {
        int n = b.hits, c = b.captured;
        b.tick(game.designs);
        seaTime -= .1;
        if (b.hits != n)
            music.play(Music::Masonry, .46f);
        if (c != b.captured)
            music.play(Music::Bell);
        if (b.result >= 0) {
            if (!practice)
                game.finishSea(w, b);
            music.play((b.result ? b.defender : b.attacker) == player ? Music::Victory
                                                                      : Music::Defeat);
        }
    }
}
void navalScene() {
    auto& b = game.ocean.clash;
    int side = b.defender == player;
    field.seascape(b, moment, seaYaw, seaZoom, seaX, seaZ, side);
    box(0, 0, W, 91, bg, 235);
    text(29, 16, practice ? "Учения у Нериса" : "Бой у острова " + game.islandNames[b.place], 25,
         gold, 0, true);
    text(30, 57,
         "Ветер " + array<string, 8>{"В", "СВ", "С", "СЗ", "З", "ЮЗ", "Ю", "ЮВ"}[b.wind] +
             "    /    " + to_string(b.steps / 10) + " с     •     Захвачено " +
             to_string(b.captured),
         16);
    button(938, 23, 178, 45, "Общий вид", [this] {
        seaZoom = 85;
        seaX = seaZ = seaYaw = 0;
    });
    button(
        1125, 23, 165, 45, freezeSea ? "Продолжить" : "Пауза", [this] { freezeSea = !freezeSea; },
        freezeSea);
    button(1298, 23, 116, 45, "Автобой", [this] {
        freezeSea = false;
        navalStep(121);
    });
    box(0, 769, W, 161, bg, 236);
    if (msg == "retreat")
        text(720, 110, "Esc ещё раз — отступить и уступить остров", 22, gold, 1, true);
    int count = 0;
    int survivors = count_if(b.units.begin(), b.units.end(), [side](auto& u) {
        return u.side == side && u.boat.hp && u.boat.kind != 5;
    });
    int stride = 1400 / max(8, survivors);
    if (flagship >= 0 && flagship < int(b.units.size())) {
        auto& sel = b.units[flagship];
        if (sel.side == side && sel.boat.hp && sel.boat.kind != 5) {
            static const string commands[] = {
                "Обстрел", "Курс", "Таран", "Абордаж", "Борьба за живучесть", "Удержание"};
            text(632, 36, game.designs[sel.boat.kind].name + "   /   " + commands[sel.order], 18,
                 gold, 1);
            if (sel.order == sea::Move) {
                auto p = field.project({sel.dx, 0, sel.dz});
                int x = p.x * 1.5, y = p.y * 1.5;
                box(x - 11, y - 1, 22, 3, gold);
                box(x - 1, y - 11, 3, 22, gold);
            }
        }
    }
    for (int i = 0; i < int(b.units.size()); ++i) {
        auto& u = b.units[i];
        auto& h = u.boat;
        if (!h.hp)
            continue;
        auto p = field.project({u.x, 0, u.z});
        int x = int(p.x * 1.5), y = int(p.y * 1.5);
        bool mine = u.side == side;
        C c = mine ? 0x59d5da : 0xf58a68;
        if (p.z > 0 && y >= 119 && y < 736 && x > 0 && x < W) {
            if (i == flagship && mine)
                box(x - 42, y - 27, 84, 59, gold, 255, true);
            box(x - 32, y + 21, 64, 7, bg);
            box(x - 31, y + 22, min(62, 62 * h.hp / game.designs[h.kind].hull), 5, c);
            if (u.fire || u.leak)
                text(x, y + 30, u.fire ? "Огонь" : "Течь", 15, ink, 1);
        }
        if (mine && h.kind != 5) {
            int px = 22 + count++ * stride;
            button(
                px, 772, stride - 6, 42,
                stride < 134 ? game.designs[h.kind].name.substr(0, 8) : game.designs[h.kind].name,
                [this, i] { flagship = i; }, i == flagship);
            text(px + stride / 2, 821,
                 stride < 160 ? to_string(h.hp) + " / " + to_string(h.crew)
                              : to_string(h.hp) + " ед.  /  " + to_string(h.crew) + " чел.",
                 15, ink, 1);
        }
    }
    box(0, 744, W, 25, bg, 222);
    text(720, 747,
         "ЛКМ — свой корабль     ПКМ — курс или цель     Пробел — пауза     WASD / Q E / колесо — "
         "камера     Esc — выход",
         15, ink, 1);
    string orders[] = {"Обстрел", "Таран", "Абордаж", "Тушить и латать", "Держать позицию"};
    int modes[] = {sea::Hunt, sea::Ram, sea::Board, sea::Douse, sea::Hold};
    for (int k = 0; k < 5; k++)
        button(
            23 + k * 201, 860, 192, 48, orders[k],
            [this, cmd = modes[k], side] {
                navalOrder = cmd;
                if (cmd >= sea::Douse || cmd == sea::Hunt)
                    game.ocean.clash.issue(side, flagship, cmd, -1);
            },
            navalOrder == modes[k]);
    text(1228, 873,
         navalOrder == sea::Board || navalOrder == sea::Ram ? "ПКМ по противнику"
                                                            : "Приказ выбранному кораблю",
         16, ink, 1);
    if (!b.active()) {
        buttons.clear();
        box(357, 256, 726, 365, bg, 242);
        box(357, 256, 726, 365, gold, 255, true);
        text(720, 309, b.result == side ? "Победа на море" : "Флот отступил", 34, gold, 1, true);
        text(720, 388,
             "Уцелело кораблей   " + to_string(count) + "    •    Ударов   " + to_string(b.hits),
             20, ink, 1);
        text(720, 433, "Успешных абордажей обеих сторон   " + to_string(b.captured), 18, dim, 1);
        button(
            522, 509, 396, 59, practice ? "В главное меню" : "К кампании", [this] { leaveSea(); },
            true);
    }
}
void leaveSea() {
    auto& b = game.ocean.clash;
    if (practice) {
        menu = true;
        started = false;
        practice = false;
        panel = 0;
        b = {};
        return;
    }
    if (b.active()) {
        b.result = b.attacker == player ? 1 : 0;
        game.finishSea(w, b);
    }
    panel = 0;
    timer.paused = true;
    dirty = true;
}
void seaClick(int x, int y, bool right) {
    auto& b = game.ocean.clash;
    if (!right) {
        SDL_Point pt{x, y};
        for (auto& btn : buttons)
            if (SDL_PointInRect(&pt, &btn.d)) {
                click(x, y);
                return;
            }
    }
    if (!b.active() || y < 93 || y > 744)
        return;
    int side = player == b.defender;
    int j = -1;
    double best = 62;
    for (int i = 0; i < int(b.units.size()); ++i) {
        auto& u = b.units[i];
        if (!u.boat.hp || right == (u.side == side))
            continue;
        auto p = field.project({u.x, 1, u.z});
        double d = hypot(x - p.x * 1.5, y - p.y * 1.5);
        if (d < best && p.z > 0) {
            best = d;
            j = i;
        }
    }
    if (!right) {
        if (j >= 0 && b.units[j].boat.kind != 5)
            flagship = j;
        return;
    }
    if (j >= 0) {
        b.issue(side, flagship,
                navalOrder == sea::Ram || navalOrder == sea::Board ? navalOrder : sea::Hunt, j);
        return;
    }
    double v = (320 - y / 1.5) / 790;
    double z = (v * (field.dist + field.up) + field.forward) / (field.up - v * field.forward);
    double a = (x / 1.5 - 480) * (field.dist + field.forward * z + field.up) / 790;
    b.issue(side, flagship, sea::Move, -1, seaX + field.cs * a + field.sn * z,
            seaZ - field.sn * a + field.cs * z);
}
