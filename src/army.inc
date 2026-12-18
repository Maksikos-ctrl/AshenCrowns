Music music;
string troopName(int k) {
    static const string guard[] = {"Рыцари",    "Стрелки степи", "Секирники",
                                   "Павезники", "Солнценосцы",   "Арбалетчики"};
    return k == 4 ? guard[player] : game.units[k].name;
}
void routes() {
    auto point = [&](int id) {
        auto& p = w.lands.at(id - 1);
        return SDL_Point{int(ox + p.x * zoom) + 21, int(T + oy + p.y * zoom) - 22};
    };
    auto marker = [&](SDL_Point pos, int a, int kind) {
        int x = pos.x, y = pos.y;
        C c = w.states[a].color;
        box(x - 13, y - 12, 27, 26, bg);
        box(x - 12, y - 11, 25, 24, a == player ? gold : ink, 255, true);
        if (kind == 2) {
            box(x - 8, y - 6, 16, 9, 0xd18e41);
            box(x - 6, y - 9, 12, 4, ink);
            for (int j : {-6, 3})
                box(x + j, y + 3, 4, 4, gold);
        } else {
            box(x - 9, y - 8, 19, 17, c);
            text(x, y - 10, kind ? "+" : "⚔", 15, ink, 1);
        }
        if (a == player && !kind) {
            box(x - 16, y + 13, 33, 16, bg);
            text(x, y + 12, to_string(game.troops[a]), 12, gold, 1);
        }
    };
    for (int a = 0; a < 6; a++)
        if (w.states[a].capital && game.ops.army[a].pos && !game.moving(a))
            marker(point(game.ops.army[a].pos), a, 0);
    for (auto& c : game.ops.columns)
        if (!c.route.empty()) {
            auto last = point(c.from), dest = point(c.route.front());
            double f = clamp(1. - (c.left - min(timer.fraction, 1.)) / c.duration, 0., 1.);
            SDL_Point cur{int(last.x + (dest.x - last.x) * f), int(last.y + (dest.y - last.y) * f)};
            last = cur;
            for (int id : c.route) {
                auto next = point(id);
                int n = int(hypot(next.x - last.x, next.y - last.y) / 9);
                for (int j = 0; j < n; j++) {
                    int x = last.x + (next.x - last.x) * j / n,
                        y = last.y + (next.y - last.y) * j / n;
                    box(x - 2, y - 2, 5, 5, bg);
                    box(x - 1, y - 1, 3, 3, c.side == player ? gold : 0xff7655);
                }
                last = next;
            }
            if (c.kind == 1) {
                cur.x += 21;
                cur.y += 17;
            }
            if (c.kind == 2)
                cur.x -= 23;
            marker(cur, c.side, c.kind);
            if (c.side == player || (!c.kind && c.type && game.war && c.side == game.enemy)) {
                int days = c.left;
                for (size_t j = 1; j < c.route.size(); j++) {
                    days += game.travelDays(w, c.route[j]);
                }
                box(cur.x - 17, cur.y - 30, 36, 17, bg);
                text(cur.x, cur.y - 30, to_string(days) + " д.", 12,
                     c.side == player ? gold : 0xff9876, 1);
            }
        }
}
void marchOrder() {
    if (game.march(w, player, sel)) {
        timer.paused = false;
        panel = 0;
        drag = false;
    } else {
        openPanel(10);
        msg = "Нет пути, идёт обучение или армия уже в походе.";
    }
}
void barracks() {
    buttons.clear();
    box(0, 0, W, H, 0x071518, 184);
    box(87, 58, 1266, 813, bg);
    box(99, 70, 1242, 789, 0x96784f, 255, true);
    auto& g = game;
    auto& f = g.ops.army[player];
    auto& state = w.states[player];
    text(146, 101, "Военный совет", 32, gold, 0, true);
    text(145, 155,
         w.lands[f.pos - 1].name + "    /    " + to_string(g.troops[player]) + " в строю    +    " +
             to_string(g.incoming()) + " в пути",
         18);
    text(686, 110,
         "Запас  " + to_string(f.food) + " / 60     •     Казна  " + to_string(state.gold) +
             "     •     Расход  " + to_string(g.wagesFor(player)) + " / мес.",
         17, ink);
    button(1150, 144, 139, 39, "Назад", [this] { panel = 0; });
    text(146, 211, "ОТРЯД", 14, dim);
    text(380, 211, "БОЙЦЫ", 14, dim);
    text(475, 211, "ОПЫТ", 14, dim);
    text(675, 211, "НАЁМ  × 10", 14, dim);
    text(875, 211, "10 ДНЕЙ", 14, dim);
    text(1040, 211, "ПОВЫСИТЬ  × 10", 14, dim);
    for (int k = 0; k < 5; k++) {
        int y = 243 + k * 68;
        box(140, y, 1155, 60, k % 2 ? 0x213032 : mid);
        box(140, y, 5, 60, k == 4 ? gold : state.color);
        text(160, y + 14, troopName(k), 19, ink, 0, true);
        text(393, y + 14, to_string(f.men[k]), 19);
        text(473, y + 6,
             "Ур. " + to_string(1 + f.xp[k] / 50) + "    " + to_string(f.xp[k]) + " / 200", 15,
             gold);
        box(474, y + 37, 149, 5, line);
        box(474, y + 37, f.xp[k] * 149 / 200, 5, gold);
        button(666, y + 9, 157, 42, "Нанять  −" + to_string(g.quote(k)), [this, k] {
            msg = game.hire(w, sel, k) ? "Набор начался. Подкрепление отмечено знаком +."
                                       : "Проверьте доступность набора, свободные места и золото.";
        });
        button(
            840, y + 9, 167, 42,
            f.training == k ? "Ещё " + to_string(f.until - w.elapsed) + " дн." : "Учить   −25",
            [this, k] {
                msg = game.drill(w, k) ? "Начаты учения на 10 дней."
                                       : "Нужны бойцы, 25 золота и свободный лагерь.";
            },
            f.training == k);
        if (k)
            button(1024, y + 9, 255, 42,
                   (k <= 2   ? string("Селяне  II")
                    : k == 3 ? string("Лучники  III")
                             : string("Копейщики  III")) +
                       "  −" + to_string(g.quote(k) / 2),
                   [this, k] {
                       msg = game.promote(w, k)
                                 ? "Десять бойцов повышены."
                                 : "Нужно 10 бойцов, золото и свободный лагерь. Селяне "
                                   "от ур. 2, остальные от ур. 3.";
                   });
    }
    int wait = g.ops.muster[sel - 1] - w.elapsed;
    text(147, 596,
         "Набор  /  " + g.towns[sel - 1].name + "     •     " +
             (w.lands[sel - 1].owner != player     ? string("чужая земля")
              : w.lands[f.pos - 1].owner != player ? string("верните армию домой")
              : g.moving(player)                   ? string("дождитесь остановки")
              : wait > 0                           ? "ещё " + to_string(wait) + " дн."
                                                   : string("доступен")),
         18, gold);
    text(146, 635,
         "Селяне начинают с уровня 1, профессионалы с уровня 2. Учения дают 50 "
         "опыта. После боя опыт получают выжившие.",
         16, dim);
    text(146, 667,
         "Щиты усиливают копья, охват — конницу, натиск — гвардию. Лучники "
         "сильнее в лесах. Римские цифры — нужный уровень.",
         16, dim);
    text(147, 713,
         msg.empty() ? "Набирайте бойцов в разных землях. Каждый город даёт 10 "
                       "человек раз в 20 дней."
                     : msg,
         17, green);
    button(145, 775, 265, 50, "Найти армию", [this] {
        sel = game.ops.army[player].pos;
        reset();
        dirty = true;
        panel = 0;
    });
    button(422, 775, 266, 50, "Караваны", [this] { openPanel(11); });
    button(
        1012, 775, 280, 50, "К карте и ходу времени",
        [this] {
            panel = 0;
            timer.paused = false;
        },
        true);
}
void tradeView() {
    buttons.clear();
    box(0, 0, W, H, bg, 190);
    box(190, 148, 1060, 640, bg);
    box(200, 158, 1040, 620, gold, 255, true);
    auto& g = game;
    int from = w.states[player].capital;
    text(246, 192, "Купеческий обоз", 29, gold, 0, true);
    text(245, 253,
         g.towns[from - 1].name + "   →   " + g.towns[sel - 1].name +
             "     •     10 ед. со столичного рынка",
         19);
    string goods[] = {"Зерно", "Древесина", "Железо"};
    for (int k = 0; k < 3; k++) {
        int cost = g.price(w, from - 1, k) * 10 + 4, profit = g.proceeds(w, sel, k) - cost;
        int y = 323 + k * 82;
        text(248, y, goods[k], 20);
        text(478, y, "Затраты  " + to_string(cost), 17, dim);
        text(690, y, "Прогноз  " + num(profit), 17, profit > 0 ? green : gold);
        button(927, y - 6, 221, 45, "Отправить", [this, k] {
            if (game.caravan(w, sel, k)) {
                panel = 0;
                timer.paused = false;
            } else
                msg = "Нужен свободный обоз, путь, товар и золото.";
        });
    }
    button(507, 700, 400, 43, "Найти лучший рынок", [this, from] {
        int best = -100000, bestK = -1;
        for (auto& p : w.lands)
            if (p.id != from && p.owner == player && !game.path(w, player, from, p.id).empty())
                for (int k = 0; k < 3; k++) {
                    int cost = game.price(w, from - 1, k) * 10 + 4;
                    if (game.towns[from - 1].stock[k] < 10 || game.towns[p.id - 1].stock[k] > 90 ||
                        w.states[player].gold < cost)
                        continue;
                    int profit = game.proceeds(w, p.id, k) - cost;
                    if (profit > best) {
                        best = profit;
                        sel = p.id;
                        dirty = true;
                        bestK = k;
                    }
                }
        string names[] = {"Зерно", "Древесина", "Железо"};
        msg = bestK < 0 ? "Нет доступных маршрутов."
                        : names[bestK] + "   •   лучший прогноз " + num(best);
    });
    text(248, 559,
         "Надбавки    •    зерно в горах и лесах    /    дерево в степи    /    "
         "железо в крепостях и на войне",
         16, gold);
    text(248, 589,
         "Цена продажи определяется по прибытии. Выберите свою провинцию вне "
         "столицы.",
         17, dim);
    text(248, 633, g.ops.cargo >= 0 ? "Обоз в пути. Расходы: " + to_string(g.ops.cargo) : msg, 17,
         gold);
    button(246, 700, 245, 43, "К армии", [this] { openPanel(10); });
    button(925, 700, 226, 43, "К карте", [this] { panel = 0; }, true);
}
