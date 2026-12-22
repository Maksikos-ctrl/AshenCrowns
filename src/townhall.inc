bool hall = false, resumeStreet = false;
int pace = 1;
string decreeMessage;
double hour() const {
    return 24 * fmod(timer.fraction, 1.);
}
string dial(double time) const {
    auto digits = [](int n) { return (n < 10 ? "0" : "") + to_string(n); };
    int minutes = int(time * 60);
    return digits(minutes / 60) + ":" + digits(minutes % 60);
}
void townHall(const street::Scene& scene) {
    int i = sel - 1;
    auto& c = game.civic[i];
    auto& land = w.lands[i];
    auto& t = game.towns[i];
    auto rep = game.inspectWard(w, i);
    bool own = land.owner == player;
    bool open = street::marketOpen(scene.hour) && !scene.revolt;
    const string rank[] = {"Деревня", "Посад", "Город"};
    box(0, 787, W, 68, bg, 241);
    text(28, 800, dial(scene.hour), 26, gold, 0, true);
    text(28, 831, to_string(w.day) + "." + to_string(w.month) + "." + to_string(w.year), 13, dim);
    button(
        144, 799, 154, 42, timer.paused ? "Пустить время" : "Пауза",
        [this] { timer.paused = !timer.paused; }, timer.paused, 16);
    for (int j = 0; j < 3; j++) {
        int mult = 1 << (j * 2);
        button(
            306 + 56 * j, 799, 50, 42, "×" + to_string(mult),
            [this, mult] {
                pace = mult;
                timer.paused = false;
            },
            pace == mult, 15);
    }
    text(502, 799,
         rank[scene.rank] + "   /   " +
             (scene.revolt ? "Восстание"
              : open       ? "Рынок открыт"
                           : "Рынок закрыт"),
         18, scene.revolt ? red7 : ink);
    text(502, 826,
         "Голод " + to_string(c.hunger) + "%    •    Преступность " + to_string(c.crime) +
             "%    •    Протест " + to_string(c.tension) + "%",
         15, dim);
    button(
        1012, 799, 170, 42, "На площадь",
        [this] {
            field.focusX = field.focusZ = 0;
            field.angle = .36;
            field.dist = 25;
            field.tilt = .49;
        },
        false, 16);
    button(
        1194, 799, 212, 42, hall ? "Скрыть совет" : "Совет города",
        [this] {
            hall = !hall;
            decreeMessage.clear();
        },
        hall || c.revolt, 17);
    if (!hall)
        return;
    box(24, 118, 407, 640, bg, 244);
    box(24, 118, 407, 2, gold);
    text(46, 140, "Совет города", 23, gold, 0, true);
    text(408, 144, to_string(w.states[land.owner].gold) + " зол.", 16, gold, 2);
    text(46, 186,
         "Зерно " + to_string(t.stock[0]) + "    •    Хлеб " + to_string(game.wards[i].bread) +
             "    •    Настрой " + to_string(game.wards[i].mood) + "%",
         16);
    text(46, 218, "Построек " + to_string(rep.buildings) + "    /    " + rank[rep.rank], 17);
    text(46, 247,
         rep.rank == 2 ? "Высший статус достигнут"
         : rep.rank    ? "Город от 10 зданий и 75% настроения"
                       : "Посад от 5 зданий и 55% настроения",
         15, dim);
    box(46, 284, 362, 1, line);
    text(46, 303,
         c.revolt         ? "Мятежники перекрыли торговлю"
         : c.hunger >= 50 ? "Голод снижает население"
                          : "Обстановка в поселении",
         18, c.revolt || c.hunger >= 50 ? red7 : gold);
    text(46, 338,
         c.revolt ? "Снизьте протест до 35% или дайте амнистию."
                  : "При 85% протеста начнётся восстание.",
         14);
    text(46, 365, "Низкая подать и гарнизон снижают риск.", 15, dim);
    auto act = [&](int y, Campaign::Policy policy, string title, bool ok, string reason) {
        if (own && ok)
            button(
                46, y, 362, 40, title,
                [this, i, policy] {
                    if (game.decree(w, player, i, policy)) {
                        decreeMessage = policy == Campaign::Watch   ? "Стража вышла на улицы"
                                        : policy == Campaign::Bread ? "Раздача продлится 28 дней"
                                                                    : "Восстание прекращено";
                        dirty = true;
                    }
                },
                false, 16);
        else
            text(46, y + 8, own ? reason : title, 15, dim);
    };
    act(409, Campaign::Bread, "Раздать хлеб   •   6 зерна",
        c.relief <= w.elapsed && t.stock[0] >= 6,
        c.relief > w.elapsed ? "Раздача ещё " + to_string(c.relief - w.elapsed) + " дн."
                             : "Для раздачи нужно 6 зерна");
    act(459, Campaign::Watch, "Нанять дозор на 42 дня   •   32 зол.",
        c.watch <= w.elapsed && w.states[player].gold >= 32,
        c.watch > w.elapsed ? "Дозор ещё " + to_string(c.watch - w.elapsed) + " дн."
                            : "Для дозора нужно 32 зол.");
    act(509, Campaign::Amnesty, "Амнистия и подать до 9%   •   85 зол.",
        c.revolt && w.states[player].gold >= 85,
        c.revolt ? "Для амнистии нужно 85 зол." : "Амнистия доступна при восстании");
    text(46, 563, own ? decreeMessage : "Чужое владение", 15, green);
    box(46, 598, 362, 1, line);
    text(46, 615, "Купеческие обозы", 18, gold);
    int n = 0;
    for (auto& f : game.freight)
        if (f.to == i || f.from == i) {
            const string goods[] = {"зерно", "лес", "руда"};
            string route = (f.to == i ? "Из " : "В ") + game.towns[f.to == i ? f.from : f.to].name;
            text(46, 654 + 28 * n,
                 route + "   •   " + goods[f.good] + " ×" + to_string(f.units) + "   •   " +
                     to_string(f.left) + " дн.",
                 15);
            if (++n == 3)
                break;
        }
    if (!n)
        text(46, 654, "Свободных рейсов сейчас нет", 15, dim);
}
