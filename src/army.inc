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
            text(x, y - 10, kind == 3 ? "II" : kind ? "+" : a == player ? "I" : "⚔", 15, ink, 1);
        }
        if (a == player && (kind == 0 || kind == 3)) {
            box(x - 16, y + 13, 33, 16, bg);
            text(x, y + 12, to_string(game.fieldSize(a, kind == 3)), 12, gold, 1);
        }
    };
    for (auto& t : game.exchangeHouse.banks[player].lines) {
        auto a = point(t.from + 1), b = point(t.to + 1);
        C col = t.sea ? 0x83e2ff : gold;
        for (int k = 0; k < 60; k += 2) {
            double p = k / 60.;
            box(int(lerp(a.x, b.x, p)), int(lerp(a.y, b.y, p)), 5, 4, col);
        }
        double f = clamp(1. - (t.left - min(timer.fraction, 1.)) / t.days, 0., 1.);
        int x = int(lerp(a.x, b.x, f)), y = int(lerp(a.y, b.y, f));
        if (!t.sea)
            marker({x, y}, player, 2);
        else {
            box(x - 17, y - 18, 34, 36, bg);
            box(x - 17, y - 18, 34, 36, col, 255, true);
            box(x - 11, y + 6, 23, 4, gold);
            box(x - 5, y - 12, 2, 18, col);
            for (int j = 0; j < 14; j++)
                box(x - 2, y - 11 + j, j, 1, ink);
        }
    }
    for (auto& contest : game.bloodline.wars)
        if (contest.rival >= 0) {
            auto at = point(contest.land);
            box(at.x - 64, at.y - 15, 33, 30, 0x972939);
            box(at.x - 64, at.y - 15, 33, 30, gold, 255, true);
            text(at.x - 47, at.y - 14, "!", 20, ink, 1, true);
        }
    for (auto& f : game.freight) {
        auto start = point(f.from + 1), end = point(f.to + 1);
        double fraction = clamp(1. - (f.left - min(timer.fraction, 1.)) / f.days, 0., 1.);
        int x = int(lerp(start.x, end.x, fraction)) - 25,
            y = int(lerp(start.y, end.y, fraction)) + 32;
        box(x - 8, y - 6, 17, 11, bg);
        box(x - 6, y - 4, 13, 7, 0xd19346);
        box(x - 5, y - 7, 10, 5, 0xffe6bc);
        for (int k : {-6, 3})
            box(x + k, y + 3, 4, 4, bg);
    }
    for (int i = 0; i < 60; i++)
        if (game.civic[i].revolt || game.civic[i].hunger >= 50) {
            auto pos = point(i + 1);
            box(pos.x - 10, pos.y + 24, 21, 21, 0x923422);
            text(pos.x, pos.y + 24, game.civic[i].revolt ? "!" : "З", 16, ink, 1, true);
        }
    for (int a = 0; a < 6; a++)
        if (w.states[a].capital && game.ops.army[a].pos && !game.moving(a))
            marker(point(game.ops.army[a].pos), a, 0);
    if (game.second.pos && !game.marchingSecond()) {
        auto pos = point(game.second.pos);
        pos.x -= 39;
        marker(pos, player, 3);
    }
    for (auto& p : w.lands)
        if (game.palisades[p.id - 1]) {
            auto pos = point(p.id);
            int x = pos.x - 22, y = pos.y + 37;
            box(x - 8, y, 17, 7, 0x563826);
            for (int k = -1; k <= 1; k++)
                box(x + k * 6 - 2, y - 4, 4, 11, gold);
        }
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
            if (c.kind == 3) {
                int delta = cur.y < T + 96 ? 64 : -52;
                for (int k = 0; k < abs(delta); k += 5)
                    box(cur.x, cur.y + (delta < 0 ? -k : k), 2, 3, gold);
                cur.y += delta;
            }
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
    if (game.march(w, player, sel, game.commandSecond)) {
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
    text(146, 101, "Военный совет   /   I армия", 32, gold, 0, true);
    text(145, 155,
         w.lands[f.pos - 1].name + "    /    " + to_string(g.fieldSize(player)) +
             " в строю    +    " + to_string(g.incoming()) + " в пути",
         18);
    text(686, 110,
         "Запас  " + to_string(f.food) + " / 60     •     Казна  " + to_string(state.gold) +
             "     •     Расход  " + to_string(g.wagesFor(player)) + " / мес.",
         17, ink);
    button(
        835, 144, 302, 39, "Генералы и пленные",
        [this] {
            staffPage = 0;
            openPanel(21);
        },
        true);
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
    button(
        145, 644, 188, 47, "I   Главная",
        [this] {
            game.commandSecond = false;
            msg = "Приказы на карте получает I армия.";
        },
        !g.commandSecond);
    if (g.second.pos) {
        button(
            345, 644, 205, 47, "II   " + to_string(g.fieldSize(player, true)) + " воинов",
            [this] {
                game.commandSecond = true;
                msg = "Приказы на карте получает II армия.";
            },
            g.commandSecond);
        button(562, 644, 201, 47, "Объединить", [this] {
            msg = game.mergeArmy(w) ? "Армии объединены."
                                    : "Обе армии должны стоять в одной земле без учений.";
        });
        string location = w.lands[g.second.pos - 1].name;
        for (auto& c : g.ops.columns)
            if (c.kind == 3 && !c.route.empty())
                location = "→ " + w.lands[c.route.back() - 1].name;
        text(783, 650, "II   " + location + "    •    Провиант " + to_string(g.second.food), 16,
             ink);
        string roster;
        for (int k = 0; k < 5; k++)
            roster += to_string(g.second.men[k]) + (k == 4 ? "" : "  /  ");
        text(783, 674, "Состав по строкам    " + roster, 14, dim);
    } else {
        button(345, 644, 268, 47, "Разделить армию", [this] {
            msg = game.splitArmy(w)
                      ? "II армия выбрана для приказов на карте."
                      : "Нужно 40 бойцов на своей земле. Завершите марш, сбор и учения.";
        });
        text(639, 658, "Раздел поровну   •   наём и учения остаются в I армии", 16, dim);
    }
    text(147, 713,
         msg.empty() ? "Набирайте бойцов в разных землях. Каждый город даёт 10 "
                       "человек раз в 20 дней."
                     : msg,
         17, green);
    button(145, 775, 265, 50, "Найти армию", [this] {
        sel = game.commandSecond ? game.second.pos : game.ops.army[player].pos;
        reset();
        dirty = true;
        panel = 0;
    });
    button(422, 775, 175, 50, "Караваны", [this] { openPanel(11); });
    if (w.lands[sel - 1].owner == player && !g.fort(w, sel))
        button(611, 775, 385, 50, "Частокол    90 зол.  /  8 дерева", [this] {
            msg = game.fortify(w, sel) ? "На подступах к городу выстроен частокол."
                                       : "Нужны свободная земля, 90 монет и 8 дерева.";
        });
    else
        text(801, 789, g.fort(w, sel) ? "Укреплено   •   осада" : "Полевая битва", 17, gold, 1);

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
