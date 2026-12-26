// Pixel portraits on a 48 by 48 canvas. All coordinates are local to the frame.
void portrait(int id, int X, int Y, int size, int kin = -1, bool civilian = false) {
    if (kin >= 0 && kin < int(game.bloodline.people.size())) {
        field.cameo(game, w, kin, X, Y, size);
        return;
    }
    bool lady = kin < 0 ? id % 2 : game.court[kin].sex, east = id / 2 == 1 || id / 2 == 4;
    C hair[] = {0x593224, 0x923521, 0x221f28, 0x30202a, 0xc3ac77, 0xefd591,
                0x322826, 0x67391c, 0x382425, 0x1b2029, 0x87513d, 0x512915};
    C dark = 0x291e23, h = hair[kin >= 0 ? (kin * 7 + id) % 12 : id],
      skin = east ? 0xd29058 : 0xf0af76, lit = east ? 0xe6a66f : 0xffcd93,
      shade = east ? 0xad6242 : 0xc2724f;
    C robe = w.states[id / 2].color, trim = 0xffcf68;
    auto rect = [&](int x, int y, int a, int b, C c) {
        int x0 = x * size / 48, y0 = y * size / 48;
        box(X + x0, Y + y0, (x + a) * size / 48 - x0, (y + b) * size / 48 - y0, c);
    };
    rect(0, 0, 48, 48, 0x142125);
    for (int j = 0; j < 39; j++) {
        int n = int(sqrt(380 - (j - 19) * (j - 19)));
        rect(24 - n, j + 3, 2 * n, 1, east ? 0x366865 : 0x70483b);
    }
    rect(11, 11, 26, 27, dark);
    rect(12, 13, 24, 24, h);
    rect(18, 30, 12, 10, shade);
    for (int i = 0; i < 12; i++) {
        int a = min(23, 9 + 2 * i);
        rect(24 - a, 36 + i, a * 2, 1, dark);
        rect(25 - a, 36 + i, a * 2 - 2, 1, robe);
    }
    for (int i = 0; i < 10; i++) {
        rect(10 + i, 37 + i, 5, 1, 0x514041);
        rect(33 - i, 37 + i, 5, 1, 0x514041);
        rect(12 + i, 37 + i, 2, 1, trim);
        rect(34 - i, 37 + i, 2, 1, trim);
    }
    rect(22, 42, 5, 5, trim);
    rect(23, 43, 3, 3, east ? 0xb92f21 : 0x147889);
    rect(11, 20, 26, 6, shade);
    rect(14, 12, 20, 17, skin);
    rect(16, 26, 16, 5, skin);
    rect(19, 31, 10, 3, skin);
    rect(15, 13, 10, 15, lit);
    rect(31, 14, 3, 15, shade);
    rect(29, 28, 3, 3, shade);
    rect(16, 19, 6, 1, h);
    rect(26, 19, 6, 1, h);
    for (int x : {16, 26}) {
        rect(x, 21, 5, 2, 0xffe6c6);
        rect(x + 1, 21, 2, 2, dark);
        rect(x, 20, 5, 1, dark);
    }
    rect(24, 22, 1, 4, shade);
    rect(22, 26, 4, 1, shade);
    rect(21, 29, 6, 1, 0x863633);
    bool young = kin >= 0 && game.age(w, kin) < 18;
    if (!lady && !young) {
        for (int i = 0; i < 8; i++) {
            int a = 10 - i / 2;
            rect(24 - a, 28 + i, 2 * a, 1, h);
        }
        rect(20, 29, 8, 2, dark);
        rect(22, 30, 4, 1, shade);
        rect(17, 27, 6, 2, h);
        rect(25, 27, 6, 2, h);
        rect(14, 23, 2, 7, h);
        rect(32, 23, 2, 7, h);
        rect(19, 31, 2, 3, 0x885038);
    } else {
        rect(11, 13, 5, 27, h);
        rect(32, 13, 5, 27, h);
        for (int y = 26; y < 41; y += 4) {
            rect(12, y, 2, 2, trim);
            rect(34, y, 2, 2, trim);
        }
        rect(13, 15, 6, 3, h);
        rect(14, 14, 9, 2, h);
        rect(26, 14, 7, 2, h);
    }
    if (civilian || (kin >= 0 && kin != game.line.throne[game.court[kin].realm])) {
        rect(12, 9, 24, 7, h);
        rect(15, 7, 18, 3, h);
        rect(11, 14, 7, 4, h);
        rect(27, 14, 7, 3, h);
        if (young) {
            rect(15, 25, 4, 2, 0xe68c69);
            rect(28, 25, 3, 2, 0xe68c69);
            rect(22, 30, 4, 1, 0x9e4337);
        } else {
            rect(10, 9, 28, 4, robe);
            rect(12, 7, 24, 3, robe);
        }
        box(X, Y, size, size, gold, 255, true);
        return;
    }
    if (id == 2) {
        rect(12, 7, 24, 7, robe);
        rect(16, 4, 16, 5, robe);
        rect(21, 2, 6, 4, gold);
        rect(9, 11, 30, 5, 0x49332b);
        rect(10, 12, 28, 2, 0x855840);
    } else {
        rect(11, 9, 26, 6, 0xc2833b);
        for (int i : {11, 17, 23, 29, 35}) {
            int y = i == 23 ? 2 : 5;
            rect(i, y, 2, 6, trim);
            rect(i - 1, y + 1, 4, 2, trim);
        }
        rect(11, 12, 26, 2, trim);
    }
    rect(21, 9, 6, 6, trim);
    rect(22, 10, 4, 4, east ? 0xba273e : 0x167771);
    rect(22, 10, 1, 1, ink);
    box(X, Y, size, size, gold, 255, true);
}
int panel = 0;
string msg;
int tx[60]{}, ty[60]{};
void openPanel(int n) {
    panel = n;
    msg.clear();
    timer.paused = true;
    drag = false;
}
void village(Province& p) {
    int i = p.id - 1, x = ox + tx[i] * zoom, y = T + oy + ty[i] * zoom;
    if (x < 12 || x > M - 12 || y < T + 12 || y > T + N - 13)
        return;
    for (int k : {-1, 1, 0}) {
        int a = x + k * 9, b = y - (k == 0 ? 6 : 0);
        box(a - 5, b - 1, 11, 10, 0x483225);
        box(a - 4, b, 9, 8, 0xffe1ad);
        box(a - 1, b + 3, 3, 5, 0x633f31);
        for (int j = 0; j < 7; j++)
            box(a - j, b - 7 + j, 1 + j * 2, 1, k ? 0x8d4226 : 0xbb5c2d);
    }
    if (zoom > 1.45 || (abs(x - mx) < 15 && abs(y - my) < 14)) {
        box(x - 53, y + 11, 106, 23, bg);
        text(x, y + 12, game.towns[i].name, 14, gold, 1);
    }
    buttons.push_back({{x - 15, y - 14, 31, 25}, [this, i] {
                           sel = i + 1;
                           dirty = true;
                           openPanel(1);
                       }});
}
void dashboard() {
    buttons.clear();
    box(0, 0, W, H, 0x071518, 185);
    box(146, 88, 1148, 750, bg);
    box(156, 98, 1128, 730, 0xaa8952, 255, true);
    auto& g = game;
    auto& l = g.leaders[g.hero];
    auto& f = w.states[player];
    int i = sel - 1;
    auto& t = g.towns[i];
    auto& p = w.lands[i];
    bool mine = p.owner == player;
    button(192, 124, 182, 43, "Городок", [this] { openPanel(1); }, panel == 1);
    button(384, 124, 182, 43, "Правитель", [this] { openPanel(2); }, panel == 2);
    button(576, 124, 182, 43, "Бюджет", [this] { openPanel(3); }, panel == 3);
    text(950, 131, "Казна   " + to_string(f.gold), 19, gold, 1);
    button(1092, 124, 155, 43, "Закрыть  Esc", [this] { panel = 0; });
    box(192, 185, 1055, 1, line);
    if (panel == 2) {
        crown(player, 197, 225, 288);
        text(520, 219, l.name, 34, gold, 0, true);
        text(520, 274,
             l.title + "   •   Возраст " + to_string(g.age(w, g.line.throne[player])) + "   •   " +
                 l.trait,
             20);
        string skills[] = {"Дипломатия", "Военное дело", "Управление", "Интрига", "Личный бой"};
        for (int j = 0; j < 5; j++) {
            int y = 333 + 37 * j;
            text(520, y, skills[j], 17);
            box(710, y + 7, 410, 9, line);
            box(710, y + 7, l.skills[j] * 20, 9, gold);
            text(1160, y, to_string(l.skills[j]), 18, ink);
        }
        text(197, 544,
             "Слава   " + to_string(g.glory) + "     •     Стресс   " + to_string(g.stress) +
                 " / 100",
             21, gold, 0, true);
        text(197, 588,
             "При стрессе 40 и 80 сила удара падает на 1. С 70 городские доходы "
             "уменьшаются вдвое.",
             17, dim);
        text(197, 616, l.talent + "   •   " + effect(g.hero), 16, gold);
        text(197, 645, "Отложенные последствия", 21, gold, 0, true);
        button(835, 536, 367, 43, "Династия и наследник", [this] {
            council(5);
            treePage = 0;
            panel = 13;
        });
        if (g.pending.empty())
            text(197, 699, "При дворе спокойно.", 18, dim);
        int y = 693;
        for (auto& a : g.pending) {
            text(197, y,
                 a.title + "    •    " + w.lands[a.site].name + "    •    через " +
                     to_string(a.due - w.elapsed) + " дн.    •    лояльность " + num(a.effect),
                 17);
            y += 32;
        }
    } else if (panel == 3) {
        text(195, 215, "Счета державы", 30, gold, 0, true);
        text(195, 269, "Последний месячный расчёт   /   " + f.name, 19, dim);
        auto row = [&](int y, string name, string val) {
            text(195, y, name, 20);
            text(752, y, val, 20, gold, 2);
        };
        auto& l = g.line;
        auto amount = [&](int y, string what, long long val) {
            text(195, y, what, 17);
            text(750, y, (val >= 0 ? "+" : "") + to_string(val), 18, val < 0 ? red7 : green, 2,
                 true);
        };
        amount(315, "Налоги и пошлины", f.last + g.fees[player]);
        amount(350, "Армия и королевский совет", -g.wages[player] - l.expenses);
        long long net = f.last + g.fees[player] - g.wages[player] - l.expenses;
        long long actual = l.history.empty() ? 0 : l.history.back();
        if (!l.history.empty())
            amount(385, "Прочие поступления и траты", actual - net);
        box(195, 421, 560, 1, line);
        amount(433, "Изменение казны за прошлый период", actual);
        amount(475, "С начала текущего периода", f.gold - l.opening);
        amount(518, "Прогноз регулярного баланса", g.income(w));
        text(196, 571, "Движение казны за последние 12 расчётов", 16, gold);
        long long peak = 1;
        for (auto val : l.history)
            peak = max(peak, abs(val));
        box(195, 653, 559, 1, line);
        for (int j = 0; j < int(l.history.size()); j++) {
            auto val = l.history[j];
            int h = abs(val) * 52 / peak;
            box(198 + (12 - int(l.history.size()) + j) * 46, val < 0 ? 654 : 653 - h, 36, max(1, h),
                val < 0 ? red7 : green);
        }
        if (l.history.empty())
            text(198, 605, "Первый расчёт состоится 1-го числа.", 16, dim);
        text(195, 738, "В прогноз не входят разовые траты. Факт учитывает все операции.", 15, dim);
        button(810, 213, 411, 43, "Здоровье и болезни", [this] { openPanel(15); });
        text(810, 274, "Городки по запасам зерна", 18, gold);
        vector<int> ids;
        for (int n = 0; n < 60; n++)
            if (w.lands[n].owner == player)
                ids.push_back(n);
        sort(ids.begin(), ids.end(),
             [&](int a, int b) { return g.towns[a].stock[0] < g.towns[b].stock[0]; });
        ledger = min(ledger, int(ids.size() - 1) / 20);
        if (ledger > 0)
            button(810, 760, 190, 39, "Назад", [this] { ledger--; });
        if ((ledger + 1) * 20 < int(ids.size()))
            button(1020, 760, 190, 39, "Дальше", [this] { ledger++; });
        int j = 0;
        for (int z = ledger * 20; z < min(int(ids.size()), ledger * 20 + 20); z++) {
            int n = ids[z];
            button(
                810 + 210 * (j / 10), 320 + 43 * (j % 10), 198, 37,
                g.towns[n].name + "   " + to_string(g.towns[n].stock[0]),
                [this, n] {
                    sel = n + 1;
                    dirty = true;
                    openPanel(1);
                },
                false, 15);
            j++;
        }

    } else {
        button(
            600, 214, 278, 50, "Осмотреть в 3D",
            [this] {
                panel = 4;
                hall = false;
                decreeMessage.clear();
                timer.paused = false;
                field.angle = .36;
                field.dist = 42;
                field.tilt = .54;
                field.focusX = field.focusZ = 0;
                auto& loc = w.lands[sel - 1];
                if (loc.y < 150 || loc.x < 130) {
                    field.angle = 2.79;
                    field.focusZ = 12;
                } else if (loc.y > 650) {
                    field.angle = -.38;
                    field.focusZ = -4;
                } else if (loc.terrain == "Степь" || loc.terrain == "Леса") {
                    field.angle = -.62;
                    field.focusZ = -6;
                }
            },
            true, 19);
        text(194, 204, t.name, 30, gold, 0, true);
        text(194, 252, p.name + "   /   " + w.states[p.owner].name, 17, dim);
        text(1242, 217,
             t.ruin ? "Разорение ещё " + to_string(t.ruin) + " мес."
                    : "Пошлины за месяц   " + to_string(t.revenue),
             18, t.ruin ? 0xff9273 : green, 2);
        string goods[] = {"Зерно", "Дерево", "Железо"},
               builds[] = {"Поля", "Лесной двор", "Кузница"};
        text(195, 302, "ТОВАР", 14, dim);
        text(370, 302, "ЗАПАС", 14, dim);
        text(485, 302, "БАЛАНС / МЕС.", 14, dim);
        text(680, 302, "ОБОЗ", 14, dim);
        text(1024, 302, mine ? "СДЕЛКИ ПО 5 ЕДИНИЦ" : "ЦЕНА ЗА ЕДИНИЦУ", 14, dim, 1);
        for (int k = 0; k < 3; k++) {
            int y = 340 + k * 56;
            int net = g.flow(w, i, k) + g.inspectWard(w, i).delta[k];
            text(195, y, goods[k], 19);
            text(376, y, to_string(t.stock[k]), 19);
            text(520, y, num(net), 19, net < 0 ? 0xffa884 : green);
            text(691, y, to_string(g.goods[k]), 19);
            if (mine) {
                for (int d : {0, 1}) {
                    int price = g.price(w, i, k, d * 5) - d;
                    button(815 + 218 * d, y - 6, 205, 40,
                           (d ? string("Продать  +") : string("Купить  −")) + to_string(5 * price),
                           [this, i, k, d] {
                               msg = game.civic[i].revolt
                                         ? "Мятежники закрыли рынок. Откройте совет города в 3D."
                                     : game.trade(w, i, k, !d) ? "Сделка заключена."
                                     : d ? "В обозе мало товара или склад полон."
                                         : "Проверьте казну, запасы и вместимость обоза.";
                           });
                }
            } else
                text(1024, y, to_string(g.price(w, i, k)) + " зол.", 18, ink, 1);
        }
        box(195, 508, 1050, 1, line);
        button(
            195, 521, 327, 48, mine ? "Квартал   •   Строить в 3D" : "Квартал   •   Осмотреть",
            [this] { openWard(); }, true, 18);
        text(1242, 536, "30 дней   •   5 дерева и 3 железа со склада", 16, dim, 2);
        for (int k = 0; k < 3; k++) {
            int x = 195 + 355 * k;
            text(x, 590, builds[k] + "    " + to_string(t.level[k]) + " / 3", 19);
            if (mine && t.project < 0 && t.level[k] < 3)
                button(x, 631, 330, 47,
                       "Улучшить   •   " + to_string(g.buildCost(t.level[k], p.owner)) + " зол.",
                       [this, i, k] {
                           msg = game.build(w, i, k) ? "Работы начались."
                                                     : "Не хватает золота, дерева или железа.";
                       });
            else
                text(x, 639,
                     t.project == k    ? "Готово через " + to_string(t.due - w.elapsed) + " дн."
                     : t.level[k] == 3 ? "Предел развития"
                     : mine            ? "Строители заняты"
                                       : "Чужие земли",
                     17, dim);
        }
        text(195, 709,
             msg.empty() ? "Обоз вмещает 60 единиц. Покупайте в одном городе и "
                           "продавайте в другом."
                         : msg,
             17, gold);
        text(195, 756,
             "Зимой зерна нужно больше. При голоде население сокращается на 1%, "
             "лояльность падает на 8.",
             16, dim);
    }
}
