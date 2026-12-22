int blueprintKind = -1, selectedLot = -1, dismantle = -1;
bool resumeWard = false;
double yaw = .51;
void openWard() {
    openPanel(17);
    blueprintKind = selectedLot = dismantle = -1;
    resumeWard = false;
    yaw = .51;
}
void selectLot(int id) {
    using namespace borough;
    if (id < 0)
        return;
    int i = sel - 1;
    auto& lot = game.wards[i].lots[id];
    selectedLot = id;
    dismantle = -1;
    msg.clear();
    if (blueprintKind < 0 || lot.kind != Empty) {
        blueprintKind = -1;
        return;
    }
    msg = game.develop(w, player, i, id, blueprintKind);
    if (!msg.empty())
        return;
    if (blueprintKind == Road) {
        msg = "Дорога готова. Продолжайте укладку или нажмите ПКМ.";
        return;
    }
    msg.clear();
    blueprintKind = -1;
}
void planningView() {
    using namespace borough;
    int i = sel - 1;
    auto& ward = game.wards[i];
    auto& land = w.lands[i];
    auto& town = game.towns[i];
    auto rep = game.inspectWard(w, i);
    bool mine = land.owner == player;
    auto sky = game.climate(w, i);
    int hoverCell = mx < 1020 && my >= 90 && my < 755 ? Field::lotAt(mx, my, yaw) : -1;
    string hint = msg;
    if (hint.empty() && selectedLot >= 0 && blueprintKind < 0) {
        const auto& lot = ward.lots[selectedLot];
        if (lot.until)
            hint = timer.paused
                       ? "Стройка на паузе. Нажмите пробел, чтобы продолжить."
                       : "Стройка идёт. До завершения " + to_string(lot.until - w.elapsed) + " дн.";
        else if (lot.staff && !rep.batches[selectedLot]) {
            if ((lot.kind == Inn || lot.kind == Market) && game.line.place[i].lockdown > w.elapsed)
                hint = "Карантин. Торговля приостановлена.";
            else
                hint = "Простой. Проверьте запас сырья и свободное место на складе.";
        }
    }
    bool denied = false;
    if (blueprintKind >= 0 && hoverCell >= 0 && ward.lots[hoverCell].kind == Empty) {
        hint = game.checkBuild(w, player, i, hoverCell, blueprintKind);
        denied = !hint.empty();
        if (!denied)
            hint = "ЛКМ — построить. ПКМ — отменить выбор.";
    }
    field.quarter(ward, land, yaw, moment, w.states[land.owner].color, sky, hoverCell, selectedLot,
                  denied);
    precipitation(sky);
    box(0, 0, 1020, 91, bg, 247);
    box(0, 90, 1020, 2, 0xa98b58);
    static const string titles[] = {"Деревня", "Посад", "Город"};
    text(26, 12, town.name, 25, gold, 0, true);
    text(26, 52, titles[rep.rank] + "   /   " + skyName(sky), 15);
    text(326, 14, "КАЗНА", 13, dim);
    text(326, 38, to_string(w.states[player].gold), 21, gold, 0, true);
    text(449, 14, "БРИГАДЫ", 13, dim);
    text(449, 38, to_string(rep.used) + " / " + to_string(rep.crews), 20, ink);
    text(605, 14, "НАСТРОЕНИЕ", 13, dim);
    text(605, 38, to_string(ward.mood) + "%  →  " + to_string(rep.comfort) + "%", 18,
         ward.mood < 40 ? red7 : green);
    button(810, 22, 182, 46, "К карте  Esc", [this] {
        timer.paused = true;
        panel = 0;
        dirty = true;
    });
    // Keep the construction timer visible without covering neighboring plots.
    for (int j = 0; j < cells; j++)
        if (ward.lots[j].until) {
            auto pt = Field::lotCenter(j, yaw);
            box(pt.x - 27, pt.y - 39, 54, 22, bg, 230);
            text(pt.x, pt.y - 37, to_string(ward.lots[j].until - w.elapsed) + " дн.", 14, gold, 1);
        }
    box(0, 754, 1020, 176, bg, 249);
    box(0, 754, 1020, 2, 0x927951);
    text(25, 774, "СКЛАД", 14, gold);
    string goods[] = {"Зерно", "Дерево", "Железо", "Мука", "Хлеб", "Инструм."};
    int qty[] = {town.stock[0], town.stock[1], town.stock[2], ward.flour, ward.bread, ward.tools};
    for (int k = 0; k < 6; k++) {
        int x = 136 + k * 146;
        text(x, 774, goods[k], 15, dim);
        text(x + 82, 771, to_string(qty[k]), 18, ink);
    }
    text(25, 811,
         hint.empty() ? mine ? "Выберите постройку и участок у дороги. ПКМ отменяет выбор. Q и E "
                               "поворачивают камеру."
                             : "Просмотр чужих владений. Управлять можно только своим кварталом."
                      : hint,
         16,
         hint.empty() ? dim
         : denied     ? red7
                      : gold);
    button(24, 856, 150, 46, "К рынку", [this] { openPanel(1); });
    button(182, 856, 152, 46, "Осмотр 3D", [this] {
        openPanel(4);
        hall = false;
        decreeMessage.clear();
        timer.paused = false;
        field.dist = 40;
        field.focusX = -35;
        field.focusZ = 0;
        field.angle = .51;
        field.tilt = .64;
    });
    button(349, 856, 54, 46, "Q", [this] { yaw -= .392699; });
    button(411, 856, 54, 46, "E", [this] { yaw += .392699; });
    text(485, 868, to_string(w.day) + "." + to_string(w.month) + "." + to_string(w.year), 18);
    button(
        605, 856, 154, 46, timer.paused ? "Запустить" : "Пауза",
        [this] { timer.paused = !timer.paused; }, timer.paused);
    for (int k = 0; k < 3; k++)
        button(
            771 + 75 * k, 856, 68, 46, "×" + to_string(1 << (2 * k)),
            [this, k] {
                timer.speed = 1 + 2 * k;
                timer.paused = false;
            },
            timer.speed == 1 + 2 * k);
    box(1020, 0, 420, 930, bg);
    box(1020, 0, 2, 930, 0xb38b55);
    text(1046, 19, "Застройка", 25, gold, 0, true);
    text(1410, 26, "7 × 7", 17, dim, 2);
    for (int k = 0; k < Count; k++) {
        int x = 1045 + (k % 2) * 189, y = 68 + (k / 2) * 49;
        auto& plan = game.plans[k];
        button(
            x, y, 180, 41, plan.name + "   " + to_string(plan.gold),
            [this, k] {
                if (w.lands[sel - 1].owner != player) {
                    msg = "Строить можно только в своих владениях.";
                    return;
                }
                blueprintKind = blueprintKind == k ? -1 : k;
                selectedLot = dismantle = -1;
                msg.clear();
            },
            blueprintKind == k, 16);
    }
    box(1045, 374, 371, 188, mid);
    int id = selectedLot;
    bool occupied = id >= 0 && ward.lots[id].kind >= 0 && blueprintKind < 0;
    int kind = occupied ? ward.lots[id].kind : blueprintKind;
    if (kind >= 0) {
        auto& plan = game.plans[kind];
        text(1060, 388, plan.name, 21, gold, 0, true);
        text(1060, 426, plan.effect, 14, ink);
        if (occupied) {
            auto& lot = ward.lots[id];
            if (lot.until)
                text(1060, 462, "Готово через " + to_string(lot.until - w.elapsed) + " дн.", 16);
            else if (plan.capacity) {
                text(1060, 459,
                     plan.job + "   " + to_string(lot.staff) + " / " + to_string(plan.capacity),
                     16);
                if (mine)
                    button(1304, 452, 42, 36, "−", [this, id] {
                        msg = game.staffSite(w, sel - 1, id, -1) ? "Бригада освобождена."
                                                                 : "Нет доступных работников.";
                    });
                if (mine)
                    button(1352, 452, 42, 36, "+", [this, id] {
                        msg = game.staffSite(w, sel - 1, id, 1)
                                  ? "Бригада назначена."
                                  : "Проверьте свободные места и бригады.";
                    });
                text(1060, 507,
                     lot.staff ? (rep.batches[id] ? "В работе" : "Простой") : "Нет бригад", 15,
                     rep.batches[id] ? green : red7);
            } else
                text(1060, 462, id == gate ? "Въезд в квартал" : "Бригады не нужны", 16, dim);
            if (mine && id != gate)
                button(1200, 501, 197, 40, dismantle == id ? "Подтвердить снос" : "Снести",
                       [this, id] {
                           if (dismantle != id) {
                               dismantle = id;
                               msg = "Материалы не возвращаются. Нажмите ещё раз для сноса.";
                               return;
                           }
                           msg = game.develop(w, player, sel - 1, id, -1);
                           if (msg.empty()) {
                               selectedLot = -1;
                               msg = "Участок освобождён.";
                           }
                           dismantle = -1;
                       });
        } else {
            text(1060, 458,
                 "Золото " + to_string(plan.gold) + "   Дерево " + to_string(plan.wood) +
                     "   Железо " + to_string(plan.iron),
                 16);
            text(1060, 496,
                 kind == Road ? "Укладка сразу"
                              : to_string(ward.tools ? (plan.days + 1) / 2 : plan.days) + " дн." +
                                    (ward.tools ? "   •   расход 1 инструмента" : ""),
                 16, gold);
            text(1060, 526, "Нужна соседняя дорога по стороне.", 14, dim);
        }
    } else {
        text(1060, 393, "Путь к городу", 21, gold, 0, true);
        text(1060, 435, "Посад   •   5 зданий и настроение 55%", 16);
        text(1060, 466, "Город    •   10 зданий и настроение 75%", 16);
        text(1060, 511, "Завершено зданий   " + to_string(rep.buildings), 16, green);
    }
    text(1046, 586, "Семьи и снабжение", 21, gold, 0, true);
    string needs[] = {"Жильё", "Вода", "Питание", "Тепло"};
    int levels[] = {rep.homes, rep.water, rep.fed, rep.heat};
    for (int k = 0; k < 4; k++) {
        int y = 632 + k * 41, limit = k == 3 ? 100 : rep.families;
        text(1046, y, needs[k], 16, dim);
        box(1150, y + 7, 157, 8, 0x344946);
        box(1150, y + 7, min(levels[k], limit) * 157 / limit, 8, levels[k] >= limit ? green : red7);
        text(1410, y, to_string(levels[k]) + (k == 3 ? "%" : " / " + to_string(limit)), 15, ink, 2);
    }
    box(1045, 803, 368, 1, line);
    text(1046, 820, "Доход квартала за месяц", 16, dim);
    text(1410, 819, num(ward.surplus), 18, green, 2);
    text(1046, 857, "Прогноз на следующий", 16, dim);
    text(1410, 857, num(rep.profit), 18, gold, 2);
    text(1046, 899,
         ward.mood < 40 ? "Отток жителей   •   бунт через " + to_string(3 - ward.unrest) + " мес."
                        : "Показатели обновляются 1-го числа",
         15, ward.mood < 40 ? red7 : dim);
}
