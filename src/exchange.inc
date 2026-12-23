trade::Route draft;
int tabTrade = 0, choosing = 0, plan = 0;
double portYaw = .36, portZoom = 43;
static constexpr const char* guilds[] = {"Вольный воз", "Белый щит", "Вестники"};
void marketDoor() {
    openPanel(22);
    choosing = 0;
    tabTrade = 0;
    draft = {};
    draft.from = sel - 1;
    draft.to = w.states[player].capital - 1;
    if (draft.to == draft.from || draft.to < 0)
        draft.to = (draft.from + 1) % 60;
    plan = max(0, game.exchangeHouse.markets[draft.from].shop);
}
void tradeAction(bool ok, string success) {
    msg = ok ? success : "Действие недоступно. Проверьте условия и казну.";
}
void cityChoice() {
    buttons.clear();
    box(0, 0, W, H, bg);
    text(42, 34, choosing == 1 ? "Выберите город отправления" : "Выберите город назначения", 34,
         gold, 0, true);
    text(43, 93,
         "Слева указан номер земли. Золотом отмечены порты. Справа указана цена за единицу.", 17,
         dim);
    text(1386, 53, game.wares[draft.good].name, 22, ink, 2, true);
    for (int i = 0; i < 60; i++) {
        int x = 38 + 273 * (i / 12), y = 144 + 57 * (i % 12);
        button(x, y, 262, 49, "", [this, i] {
            if (choosing == 1) {
                draft.from = i;
                plan = max(0, game.exchangeHouse.markets[i].shop);
            } else
                draft.to = i;
            choosing = 0;
            msg.clear();
        });
        box(x, y, 6, 49, w.states[w.lands[i].owner].color);
        text(x + 13, y + 15, to_string(i + 1), 14, dim);
        text(x + 44, y + 12, game.towns[i].name, 16,
             game.exchangeHouse.markets[i].port ? gold : ink);
        text(x + 250, y + 12, to_string(game.price(w, i, draft.good)), 17, green, 2);
    }
    button(38, 851, 196, 45, "Отмена", [this] { choosing = 0; });
}
void compareMarket() {
    auto& g = game;
    auto& t = draft;
    int i = t.from, j = t.to;
    box(36, 238, 792, 622, 0x1d2c2e);
    string labels[] = {"Товар", "Запас", "Цена", "Сдвиг", "Запас", "Цена", "Разница"};
    int xs[] = {67, 301, 386, 475, 581, 665, 765};
    for (int k = 0; k < 7; k++)
        text(xs[k], 252, labels[k], 15, dim, k ? 1 : 0);
    for (int k = 0; k < trade::Count; k++) {
        int y = 284 + k * 30;
        int p = g.price(w, i, k), q = g.price(w, j, k),
            delta = p - g.exchangeHouse.markets[i].previous[k];
        bool active = t.good == k;
        SDL_Rect d = {37, y, 790, 30};
        buttons.push_back({d, [this, k] {
                               draft.good = k;
                               msg.clear();
                           }});
        if (active || (mx >= 37 && mx < 828 && my >= y && my < y + 30))
            box(37, y, 790, 30, active ? 0x53472f : 0x344244);
        else if (k % 2)
            box(37, y, 790, 30, mid);
        box(49, y + 10, 7, 10, k < 3 ? gold : k < 9 ? 0xa9bbc5 : k < 14 ? green : 0xdd9372);
        text(67, y + 4, g.wares[k].name, 16, active ? gold : ink);
        text(301, y + 4, to_string(g.stock(i, k)), 16, dim, 1);
        text(386, y + 4, to_string(p), 16, gold, 1);
        text(475, y + 4, num(delta), 16, delta == 0 ? dim : delta > 0 ? green : red7, 1);
        text(581, y + 4, to_string(g.stock(j, k)), 16, dim, 1);
        text(665, y + 4, to_string(q), 16, gold, 1);
        text(765, y + 4, num(q - p), 16, q > p ? green : q == p ? dim : red7, 1);
    }
    box(850, 238, 552, 622, mid);
    box(850, 238, 552, 3, gold);
    auto q = g.estimate(w, player, t);
    text(875, 262, g.wares[t.good].name, 28, gold, 0, true);
    text(1378, 270,
         (w.lands[i].owner == w.lands[j].owner ? "Внутренний рейс"
          : w.lands[i].owner == player         ? "Экспорт"
                                               : "Импорт"),
         17, ink, 2);
    for (int k = 0; k < 2; k++)
        button(
            876 + 256 * k, 322, 245, 43, k ? "Морем" : "По суше",
            [this, k] {
                draft.sea = k;
                msg.clear();
            },
            t.sea == k);
    text(875, 385, "ГИЛЬДИЯ   /   перевозчик", 15, dim);
    for (int k = 0; k < 3; k++)
        button(
            876 + k * 171, 417, 160, 40, guilds[k],
            [this, k] {
                draft.carrier = k;
                msg.clear();
            },
            t.carrier == k);
    button(
        876, 475, 245, 41, t.guard ? "С охраной   −7" : "Без охраны",
        [this] {
            draft.guard = !draft.guard;
            msg.clear();
        },
        t.guard);
    button(
        1132, 475, 245, 41, t.repeat ? "Повторять рейс" : "Один рейс",
        [this] {
            draft.repeat = !draft.repeat;
            msg.clear();
        },
        t.repeat);
    text(875, 540, "Партия   " + to_string(q.units) + "    /    " + to_string(q.days) + " дн.", 19);
    text(1378, 540, "Риск налёта   " + to_string(q.risk) + "%", 17, q.risk > 15 ? red7 : green, 2);
    text(875, 587, "Закупка и путь   /   пошлина " + to_string(q.duty), 17, dim);
    text(1378, 587, to_string(q.cost), 19, ink, 2);
    text(875, 626, "Продажа после доставки", 17, dim);
    text(1378, 626, to_string(q.sale), 19, ink, 2);
    box(875, 670, 502, 1, line);
    text(875, 685, "Ожидаемая прибыль", 20);
    text(1378, 681, num(q.sale - q.cost), 24, q.sale >= q.cost ? green : red7, 2, true);
    text(875, 733, q.reason.empty() ? "Цена изменится, если изменится запас." : q.reason, 16,
         q.reason.empty() ? dim : red7);
    button(
        876, 779, 501, 53, "Отправить груз",
        [this] {
            auto q = game.estimate(w, player, draft);
            if (game.send(w, player, draft)) {
                msg = "Груз в пути. Вернитесь на карту и запустите время.";
                tabTrade = 2;
            } else
                msg = q.reason;
        },
        q.reason.empty(), 20);
}
void works() {
    int i = draft.from;
    auto& m = game.exchangeHouse.markets[i];
    auto& r = game.recipes[plan];
    text(53, 255, "Предприятия", 25, gold, 0, true);
    for (int k = 0; k < int(game.recipes.size()); k++) {
        int x = 51 + k / 8 * 286, y = 318 + 62 * (k % 8);
        button(
            x, y, 269, 51, game.recipes[k].name,
            [this, k] {
                plan = k;
                msg.clear();
            },
            plan == k, 18);
    }
    box(657, 250, 740, 601, mid);
    text(686, 280,
         game.towns[i].name + "    /    " +
             (m.shop < 0 ? "Пустой участок"
                         : game.recipes[m.shop].name + "   " + to_string(m.level) + " ур."),
         24, gold, 0, true);
    text(687, 331,
         "За прошлый месяц произведено   " + to_string(m.made) + "      •      Порт   " +
             to_string(m.port) + " ур.",
         17, dim);
    box(687, 384, 671, 1, line);
    text(687, 406, r.name + "    /    1 цикл за каждый уровень в месяц", 18);
    int y = 456;
    if (r.inputs.empty())
        text(687, y, "Добыча местного сырья", 17, dim);
    for (auto x : r.inputs) {
        text(687, y,
             game.wares[x[0]].name + "   × " + to_string(x[1]) + "      /      запас  " +
                 to_string(game.stock(i, x[0])),
             18, game.stock(i, x[0]) < x[1] ? red7 : ink);
        y += 32;
    }
    text(687, 541,
         "Выпуск    " + game.wares[r.output].name + "  × " + to_string(r.amount) +
             "     /     запас  " + to_string(game.stock(i, r.output)),
         20, green);
    text(687, 608,
         "Стройка    5 дерева и 3 камня    /    в наличии " + to_string(game.stock(i, 1)) + " и " +
             to_string(game.stock(i, trade::Stone)),
         17, dim);
    button(
        686, 665, 335, 55,
        m.shop != plan ? "Заменить участок   −90"
        : m.level == 3 ? "Предельный уровень"
                       : "Улучшить   −120",
        [this, i] { tradeAction(game.invest(w, player, i, plan), "Предприятие готово к работе."); },
        w.lands[i].owner == player);
    button(1037, 665, 329, 55,
           !game.coastal(w, i) ? "Нет выхода к морю"
           : m.port == 2       ? "Крупный порт"
                               : "Развить порт   −150",
           [this, i] { tradeAction(game.invest(w, player, i, -1), "Порт принимает корабли."); });
    text(687, 758, "Один участок на город. Замена снимает прежнее производство.", 16, dim);
    text(687, 792, "Улучшение сохраняет профиль. Строить можно в своих землях.", 16, dim);
}
void cargoBoard() {
    auto& net = game.exchangeHouse;
    auto& b = net.banks[player];
    text(48, 260, "Торговый флот и караваны", 26, gold, 0, true);
    text(1380, 266,
         "Завершено   " + to_string(b.completed) + "    /    Налёты   " + to_string(b.attacks), 18,
         dim, 2);
    if (b.lines.empty())
        text(55, 370, "Рейсов в пути нет. Выберите товар и города на вкладке «Цены».", 20);
    for (int k = 0; k < int(b.lines.size()); k++) {
        auto& t = b.lines[k];
        int y = 319 + 83 * k;
        box(44, y, 1350, 73, mid);
        text(57, y + 10,
             string(t.sea ? "Корабль" : "Обоз") + "    " + game.towns[t.from].name + "   →   " +
                 game.towns[t.to].name,
             19, gold);
        text(58, y + 40,
             game.wares[t.good].name + " × " + to_string(t.units) + "   /   " + guilds[t.carrier] +
                 (t.guard ? "   /   охрана" : ""),
             16, dim);
        text(628, y + 10,
             "В пути ещё   " + to_string(t.left) + " дн.    •    Вложено   " + to_string(t.cost),
             17);
        box(628, y + 48, 409, 6, line);
        box(628, y + 48, 409 * (t.days - t.left) / t.days, 6, t.sea ? 0x82c9dc : gold);
        button(
            1102, y + 14, 269, 46, t.repeat ? "Завершить после рейса" : "Повторять маршрут",
            [this, k] {
                auto& t = game.exchangeHouse.banks[player].lines[k];
                t.repeat = !t.repeat;
            },
            t.repeat);
    }
    string traits[] = {"Низкая комиссия", "Риск ниже на 7 п. п.", "Путь короче на треть"};
    int sum = net.share[0] + net.share[1] + net.share[2];
    for (int k = 0; k < 3; k++) {
        int x = 45 + k * 455;
        box(x, 679, 439, 171, mid);
        text(x + 20, 697, guilds[k], 22, gold, 0, true);
        text(x + 415, 699, to_string(100 * net.share[k] / sum) + "%", 22, ink, 2);
        text(x + 20, 739, traits[k], 16, dim);
        button(
            x + 20, 783, 397, 45,
            b.patron == k ? "Ваш патронат   /   скидка 2" : "Сменить патронат   −35",
            [this, k] {
                auto& f = w.states[player];
                auto& b = game.exchangeHouse.banks[player];
                if (b.patron != k && f.gold >= 35) {
                    b.patron = k;
                    f.gold -= 35;
                    msg = "Гильдия снизила комиссию.";
                }
            },
            b.patron == k);
    }
}
void bankView() {
    auto& b = game.exchangeHouse.banks[player];
    auto& f = w.states[player];
    box(40, 245, 773, 608, mid);
    text(64, 268, "Казначейство", 28, gold, 0, true);
    text(785, 274, "Итог месяца   /   до 24 месяцев", 16, dim, 2);
    int peak = 1;
    for (int n : b.history)
        peak = max(peak, abs(n));
    box(70, 443, 710, 1, line);
    int x = 779 - 29 * int(b.history.size());
    for (int n : b.history) {
        int h = max(1, int(103. * abs(n) / peak));
        box(x, n >= 0 ? 443 - h : 444, 22, h, n >= 0 ? green : 0xce7460);
        if (mx >= x && mx < x + 28 && my >= 318 && my < 551)
            text(x + 9, 310, num(n), 14, ink, 1);
        x += 29;
    }
    if (b.history.empty())
        text(420, 381, "График появится в начале следующего месяца", 17, dim, 1);
    text(68, 562, "Остаток   " + to_string(f.gold), 20);
    if (!b.history.empty())
        text(780, 562, "Изменение   " + num(b.history.back()), 20,
             b.history.back() >= 0 ? green : red7, 2);
    int rows[] = {int(f.last), game.fees[player], b.earned,   -game.wages[player],
                  -b.leak,     -b.supply,         -b.reserve, -b.interest};
    string titles[] = {"Подати",    "Доход городов", "Рейсы и пошлины", "Жалованье",
                       "Коррупция", "Снабжение",     "Порты и земли",   "Проценты"};
    for (int k = 0; k < 8; k++) {
        int u = 67 + 364 * (k / 4), y = 623 + 49 * (k % 4);
        text(u, y, titles[k], 17, dim);
        text(u + 320, y, num(rows[k]), 18, rows[k] < 0 ? red7 : green, 2);
    }
    box(835, 245, 564, 608, mid);
    text(865, 268, "Банк и сборы", 28, gold, 0, true);
    text(865, 329, "Кредит   " + to_string(b.debt) + " / 900     •     2% в месяц", 20);
    text(865, 370,
         b.banned > w.elapsed ? "До снятия запрета   " + to_string(b.banned - w.elapsed) + " дн."
                              : "Просрочки   " + to_string(b.arrears) + " / 3      Банкротств   " +
                                    to_string(b.failures),
         16, dim);
    for (int j : {0, 1})
        button(
            865 + 258 * j, 415, 243, 48, j ? "Погасить 300" : "Занять 300",
            [this, j] {
                tradeAction(game.borrow(w, player, j),
                            j ? "Долг уменьшен." : "Казна пополнена. Инфляция выросла.");
            },
            j == 0);
    text(865, 491,
         "Инфляция   " + to_string(b.inflation) + "%       Коррупция   " + to_string(b.corruption) +
             "%",
         18);
    for (int k = 0; k < 2; k++) {
        int y = 552 + k * 72;
        int value = k ? b.tariff : w.lands[draft.from].rate;
        text(865, y + 10, k ? "Пошлина на импорт" : "Подать города", 17);
        text(1237, y + 10, to_string(value) + "%", 19, gold, 1);
        for (int n : {-1, 1})
            button(1206 + n * 91, y, 60, 44, n > 0 ? "+" : "−", [this, k, n] {
                auto& b = game.exchangeHouse.banks[player];
                if (k)
                    b.tariff = clamp(b.tariff + n, 0, 20);
                else
                    tradeAction(w.set_rate(player, draft.from + 1, w.lands[draft.from].rate + n),
                                "Подать изменена.");
            });
    }
    button(
        863, 704, 507, 49, "Проверить сборщиков   −50",
        [this] {
            auto& f = w.states[player];
            auto& b = game.exchangeHouse.banks[player];
            if (f.gold >= 50 && b.corruption > 0) {
                f.gold -= 50;
                b.corruption = max(0, b.corruption - 8);
                msg = "Проверка снижает утечку до следующего роста коррупции.";
            }
        },
        false, 18);
    text(865, 784, "Три просрочки подряд приводят к банкротству.", 16, dim);
    text(865, 808, "Кредит закрывается на 730 дней. Лояльность −18.", 16, dim);
}
void charters() {
    auto& net = game.exchangeHouse;
    text(49, 252, "Торговые отношения", 26, gold, 0, true);
    text(1386, 261, "Сроки в днях     /     стоимость в золотых", 16, dim, 2);
    int y = 311;
    for (int a = 0; a < 6; a++)
        if (a != player) {
            int i = player * 6 + a, j = a * 6 + player;
            box(46, y, 1349, 85, mid);
            box(46, y, 7, 85, w.states[a].color);
            text(70, y + 10, w.states[a].name, 19, ink, 0, true);
            int pact = max(0, net.treaties[i] - w.elapsed);
            string status = game.closed(w, player, a) ? "Граница закрыта" : "Торговля открыта";
            if (net.bans[j] > w.elapsed)
                status = "Их эмбарго  " + to_string(net.bans[j] - w.elapsed);
            if (net.blockades[j] > w.elapsed)
                status += "   /   Их блокада " + to_string(net.blockades[j] - w.elapsed);
            text(70, y + 47, status + "    •    Мнение  " + num(game.link(player, a).opinion), 15,
                 dim);
            for (int k = 0; k < 3; k++) {
                string label = k == 0 ? (pact ? "Договор   " + to_string(pact) : "Договор   −40")
                               : k == 1
                                   ? (net.bans[i] > w.elapsed ? "Снять эмбарго" : "Ввести эмбарго")
                                   : (net.blockades[i] > w.elapsed
                                          ? "Блокада   " + to_string(net.blockades[i] - w.elapsed)
                                          : "Блокада   −85");
                button(
                    600 + 263 * k, y + 18, 244, 49, label,
                    [this, a, k] {
                        tradeAction(game.treaty(w, player, a, k),
                                    "Решение принято. Письмо добавлено в летопись.");
                    },
                    k == 0   ? pact > 0
                    : k == 1 ? net.bans[i] > w.elapsed
                             : net.blockades[i] > w.elapsed);
            }
            y += 98;
        }
    text(51, 810,
         "Договор на год снижает пошлины вдвое при мнении от −20. Эмбарго действует 180 дней.", 16,
         dim);
    text(51, 836,
         "Блокада перекрывает море на 60 дней. Обеим сторонам нужен порт, инициатору — 60 бойцов.",
         16, dim);
}
void exchangeView() {
    if (choosing) {
        cityChoice();
        return;
    }
    auto& g = game;
    auto i = draft.from;
    if (tabTrade == 5)
        field.waterfront(g, w, i, moment, portYaw, portZoom);
    box(0, 0, W, 149, 0x101d20, 249);
    text(39, 16, "Торговая палата", 32, gold, 0, true);
    text(426, 31,
         w.states[player].name + "    /    " + to_string(w.day) + "." + to_string(w.month) + "." +
             to_string(w.year),
         18, dim);
    text(1151, 26, to_string(w.states[player].gold) + " зол.", 22, gold, 2, true);
    button(1185, 19, 214, 44, "На карту   Esc", [this] { panel = 0; });
    string tabs[] = {"Цены", "Производство", "Маршруты", "Казна", "Договоры", "Рынок 3D"};
    for (int k = 0; k < 6; k++)
        button(
            39 + 228 * k, 88, 219, 43, tabs[k],
            [this, k] {
                tabTrade = k;
                msg.clear();
            },
            tabTrade == k, 18);
    if (tabTrade == 5) {
        box(0, 847, W, 83, bg, 236);
        text(41, 871,
             g.towns[i].name +
                 (g.exchangeHouse.markets[i].port ? "    /    Порт" : "    /    Торговая площадь"),
             23, gold, 0, true);
        text(1380, 876, "Q / E   поворот     •     колесо   масштаб", 17, ink, 2);
        return;
    }
    for (int n : {0, 1}) {
        int j = n ? draft.to : i, x = n ? 853 : 39;
        auto& land = w.lands[j];
        button(x, 167, 546, 49, "", [this, n] { choosing = n + 1; });
        box(x, 167, 6, 49, w.states[land.owner].color);
        text(x + 18, 181,
             string(n ? "Куда   /   " : "Откуда   /   ") + g.towns[j].name + "   •   " +
                 w.states[land.owner].name,
             16, ink);
        text(x + 526, 177, "+", 22, gold, 2);
    }
    button(611, 167, 213, 49, "Поменять местами", [this] {
        swap(draft.from, draft.to);
        plan = max(0, game.exchangeHouse.markets[draft.from].shop);
        msg.clear();
    });
    switch (tabTrade) {
    case 0:
        compareMarket();
        break;
    case 1:
        works();
        break;
    case 2:
        cargoBoard();
        break;
    case 3:
        bankView();
        break;
    case 4:
        charters();
        break;
    }
    box(38, 873, 1362, 1, line);
    text(44, 887,
         msg.empty() ? "Нажмите на название города, чтобы выбрать другой. Время остановлено." : msg,
         17, msg.empty() ? dim : gold);
}
