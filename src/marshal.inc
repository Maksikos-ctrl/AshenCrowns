bool drill = false;
int staffPage = 0;
void resetBattleCamera() {
    field.cam = {};
    field.cam.distance = game.orders.width * 4.85 + 20;
    field.cam.z = -game.orders.width * .52;
    if (game.clash.siege)
        field.cam.distance = max(57., game.orders.width * 5.35);
}
void exercise(bool siege, int size = 2500) {
    start(0);
    drill = true;
    sel = 9;
    game.near[8][9] = game.near[9][8] = true;
    if (!game.declare(w, 1))
        throw runtime_error("Не удалось открыть учения");
    for (int a : {0, 1}) {
        game.troops[a] = size;
        auto& f = game.ops.army[a];
        f.men = {size / 10, size * 32 / 100, size * 24 / 100, size / 5, size * 14 / 100};
        game.sync(a);
    }
    game.palisades[8] = siege;
    if (!siege) {
        w.lands[8].building = "Мельница";
        w.lands[8].terrain = "Леса";
    } else
        game.towns[8].stock[0] = 64;
    if (!game.invade(w, 0, 9))
        throw runtime_error("Проверьте поле боя");
    halt = true;
    resetBattleCamera();
}
void endExercise() {
    menu = true;
    started = drill = false;
    game = Campaign(seed);
    w = World(seed);
    panel = 0;
    cinema = -1;
    dirty = true;
    slots();
}
void fieldCamera(double dt) {
    auto& c = field.cam;
    auto k = SDL_GetKeyboardState(nullptr);
    c.yaw += dt * (1.2 * (k[SDL_SCANCODE_E] - k[SDL_SCANCODE_Q]) + (c.orbit ? .19 : 0.));
    c.pitch = clamp(c.pitch + dt * .56 * (k[SDL_SCANCODE_UP] - k[SDL_SCANCODE_DOWN]), .13, .955);
    double speed = dt * (8 + c.distance * .27);
    double x = speed * (k[SDL_SCANCODE_D] - k[SDL_SCANCODE_A]);
    double z = speed * (k[SDL_SCANCODE_W] - k[SDL_SCANCODE_S]);
    c.x = clamp(c.x + x * cos(c.yaw) + z * sin(c.yaw), -49., 49.);
    c.z = clamp(c.z - x * sin(c.yaw) + z * cos(c.yaw), -39., 39.);
}
void shapeOrder(int shape) {
    for (int i = 0; i < 3; i++)
        if (game.clash.selected == 3 || game.clash.selected == i)
            game.orders.bands[player][i].shape = shape;
}
void moveOrder(int mode, double x = 0, double z = 0, int target = -1) {
    for (int i = 0; i < 3; i++)
        if (game.clash.selected == 3 || game.clash.selected == i)
            game.direct(i, mode, x,
                        z + (game.clash.selected == 3 ? (1 - i) * game.orders.width : 0), target);
}
bool pointOrder(int x, int y, bool right) {
    if ((right && game.clash.siege && (game.clash.watch || game.clash.clock > 0)) ||
        field.cam.clean || y < 115 || y > 650)
        return false;
    int lane = -1;
    double best = 48;
    int a = right ? game.enemy : player;
    for (int j = 0; j < 3; j++) {
        auto pt = field.flags[a][j];
        double d = hypot(x - pt.x, y - pt.y);
        if (d < best) {
            best = d;
            lane = j;
        }
    }
    if (lane >= 0) {
        if (right)
            moveOrder(tactics::Pursue, 0, 0, lane);
        else
            game.clash.selected = lane;
        music.play(Music::Click);
        return true;
    }
    auto [u, v] = field.pickGround(x, y, game.orders);
    if (abs(u) > 58 || abs(v) > 43)
        return false;
    if (!right) {
        // Soldiers are indexed in world-space cells. Pick the nearest real rank.
        double dist = 3.4;
        for (auto& bin : field.sectors)
            for (auto& f : bin)
                if (f.side == player) {
                    double d = hypot(f.x - u, f.z - v);
                    if (d < dist) {
                        dist = d;
                        lane = f.lane;
                    }
                }
        if (lane >= 0)
            game.clash.selected = lane;
    } else {
        if (!game.b.time && !game.orders.movement && !game.orders.streets && u > -4)
            return true;
        moveOrder(tactics::March, u, v);
    }
    music.play(Music::Click);
    return true;
}
void flagsView() {
    for (int a : {player, game.enemy})
        for (int j = 0; j < 3; j++) {
            SDL_Point p = field.flags[a][j];
            if (p.y < 138 || p.y > 632 || p.x < 40 || p.x > W - 40)
                continue;
            bool selected = a == player && (game.clash.selected == 3 || game.clash.selected == j);
            box(p.x - 38, p.y - 17, 76, 31, 0x141d20, 228);
            box(p.x - 38, p.y - 17, 76, 31,
                selected      ? gold
                : a == player ? green
                              : red7,
                255, true);
            text(p.x, p.y - 11,
                 string(j == 0   ? "Л"
                        : j == 1 ? "Ц"
                                 : "П") +
                     "  " + to_string(game.clash.sides[a].wings[j].count()),
                 14, a == player ? gold : red7, 1);
        }
    auto& g = game;
    for (int j = 0; j < 3; j++) {
        auto& u = g.orders.bands[player][j];
        if (u.mode != tactics::March)
            continue;
        auto p = field.project({u.goalX, g.orders.elevation(u.goalX, u.goalZ), u.goalZ});
        int x = int(p.x * W / Field::width), y = int(p.y * H / Field::height);
        if (p.z <= 0 || y < 128 || y > 635)
            continue;
        box(x - 9, y, 19, 3, gold);
        box(x, y - 8, 3, 19, gold);
    }
}
void orderBar() {
    auto& c = game.clash;
    int k = min(2, c.selected);
    auto& u = game.orders.bands[player][k];
    box(0, 649, W, 56, bg, 238);
    string machines[] = {"Таран", "Требушет", "Катапульта", "Башня", "Баллиста", "Огнемёт"};
    string forms[] = {"Линия", "Клин", "Каре", "Стена щитов"};
    if (c.siege) {
        if (game.b.attacker == player) {
            for (int i = 0; i < 6; i++)
                button(
                    24 + 143 * i, 658, 137, 36, machines[i], [this, i] { game.orders.machine = i; },
                    game.orders.machine == i);
        } else
            text(36, 665, "Противник   /   " + machines[game.orders.machine], 17, gold);
        string info[] = {"Ворота",       "−28 / 3 хода",
                         "−5 и −3 духа", "Подход " + to_string(game.orders.tower) + "%",
                         "−5 духа",      "Поджог"};
        auto& d = game.steel;
        if (game.b.attacker == player) {
            int n = game.orders.machine ? d.target : 3;
            button(
                895, 658, 240, 36,
                "Секция " + to_string(n + 1) + "   /   " + to_string(d.masonry[n]) + "%",
                [this] {
                    if (game.orders.machine)
                        game.steel.target = (game.steel.target + 1) % 7;
                },
                false, 16);
        }
        text(1212, 665, info[game.orders.machine], 14, ink, 1);
    } else {
        for (int i = 0; i < 4; i++)
            button(
                24 + 148 * i, 658, 140, 36, forms[i], [this, i] { shapeOrder(i); }, u.shape == i);
        string commands[] = {"Вперёд", "Держать", "Отвести"};
        int ids[] = {tactics::Advance, tactics::Hold, tactics::Withdraw};
        for (int i = 0; i < 3; i++)
            button(
                650 + i * 141, 658, 133, 36, commands[i], [this, id = ids[i]] { moveOrder(id); },
                u.mode == ids[i]);
        string terrain = game.orders.streets ? "Улицы"
                         : game.orders.forest(u.x, u.z)
                             ? "Лес"
                             : "Высота " + to_string(int(game.orders.elevation(u.x, u.z))) + " м";
        text(1178, 665, terrain, 15, gold, 1);
    }
    button(1290, 658, 126, 36, "Камера  V", [this] {
        field.cam.clean = true;
        field.cam.orbit = true;
    });
}
void marshalView() {
    auto& g = game;
    auto& s = g.staff;
    box(0, 0, W, H, bg);
    text(58, 36, "Военный двор", 32, gold, 0, true);
    text(58, 94,
         "Победы   " + to_string(s.victories[player]) + "      /      Погибли   " +
             to_string(s.fallen[player]) + "      /      Казна   " +
             to_string(w.states[player].gold),
         17);
    button(1138, 46, 242, 47, "К войскам", [this] { openPanel(10); });
    box(58, 137, 1322, 1, line);
    text(58, 173, "Командующие", 24, gold, 0, true);
    text(796, 173, "Обмен пленными", 24, gold, 0, true);
    vector<int> v;
    for (int i = 0; i < int(g.court.size()); i++)
        if (g.living(i) && g.court[i].realm == player && g.age(w, i) >= 18)
            v.push_back(i);
    if (staffPage >= int(v.size()))
        staffPage = 0;
    for (int j = 0; j < 5 && j + staffPage < int(v.size()); j++) {
        int i = v[staffPage + j], y = 231 + 111 * j;
        auto& o = s.officers[i];
        box(58, y, 687, 101, mid);
        field.cameo(g, w, i, 68, y + 6, 89);
        text(179, y + 11, g.court[i].name, 19, ink, 0, true);
        text(179, y + 43,
             o.title() + "   /   Опыт " + to_string(o.xp) + "   /   Победы " + to_string(o.wins),
             15, gold);
        text(179, y + 70,
             o.jailer >= 0 ? "В плену"
             : o.wounded > w.elapsed
                 ? "До выздоровления " + to_string(o.wounded - w.elapsed) + " дн."
                 : "Готов к походу",
             15, g.available(w, player, i) ? green : red7);
        if (g.available(w, player, i))
            button(
                560, y + 28, 164, 43, s.commander[player] == i ? "Командует" : "Назначить",
                [this, i] { game.appointGeneral(w, player, i); }, s.commander[player] == i);
    }
    if (v.size() > 5)
        button(58, 813, 207, 44, "Другие офицеры", [this] { staffPage += 5; });
    int y = 231;
    for (int a = 0; a < 6; a++)
        if (a != player) {
            int held = s.cells[player][a], ours = s.cells[a][player];
            int prisoner = -1, foreign = -1;
            for (auto& o : s.officers)
                if (g.living(o.soldier)) {
                    if (o.jailer == a && g.court[o.soldier].realm == player)
                        prisoner = o.soldier;
                    if (o.jailer == player && g.court[o.soldier].realm == a)
                        foreign = o.soldier;
                }
            if (!held && !ours && prisoner < 0 && foreign < 0)
                continue;
            box(790, y, 590, 104, mid);
            text(802, y + 9,
                 w.states[a].name + "   /   У них " + to_string(ours) + "   •   У нас " +
                     to_string(held),
                 15, ink);
            for (int j = 0; j < 2; j++) {
                int owner = j ? a : player, jailer = j ? player : a, h = j ? foreign : prisoner,
                    n = j ? held : ours;
                if (h < 0 && !n)
                    continue;
                int amount =
                    h >= 0
                        ? 80 + s.officers[h].wins * 10
                        : 3 * max(0, min({20, n,
                                          tactics::limit - g.troops[owner] - g.incoming(owner)}));
                string quote = h >= 0 ? g.court[h].name : "Солдаты ×" + to_string(amount / 3);
                button(
                    803 + j * 282, y + 46, 271, 43, quote + (j ? "  +" : "  −") + to_string(amount),
                    [this, owner, jailer, h] {
                        msg = game.ransom(w, owner, jailer, h)
                                  ? "Обмен состоялся."
                                  : "Не хватает золота или мест в войске.";
                    },
                    false, 15);
            }
            y += 112;
        }
    if (y == 231)
        text(790, 253, "Пленных пока нет.", 18, dim);
    text(790, 805, "Сначала выкупают офицеров, затем до 20 бойцов за раз.", 16, dim);
    text(790, 850, msg, 17, gold);
    text(58, 887, "Офицера могут ранить или захватить. Победы приносят титулы.  Esc  •  карта", 16,
         dim);
}
