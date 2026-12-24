auto& c = game.clash;
int enemy = game.enemy;
bool attack = b.attacker == player;
string orders[] = {"Охват", "Щиты", "Натиск"};
string lanes[] = {"Левый фланг", "Центр", "Правый фланг", "Весь фронт"};
string roles[] = {"I армия", "II армия", "Гарнизон"};
box(0, 0, W, 115, bg, 247);
box(0, 114, W, 2, gold);
text(720, 15, w.lands[b.land - 1].name, 26, gold, 1, true);
text(720, 58,
     c.siege               ? "ОСАДА   /   РАУНД " + to_string(c.watch + 1)
     : game.orders.streets ? "БОЙ НА УЛИЦАХ"
     : halt && !b.time     ? "РАССТАНОВКА"
     : attack              ? "ВТОРЖЕНИЕ"
                           : "ОБОРОНА",
     16, ink, 1);
text(720, 85, skyName(game.climate(w, b.land - 1)), 14, dim, 1);
if (!c.siege && !game.road.fallen && !game.road.captive && game.road.wound <= w.elapsed)
    button(824, 41, 154, 40, "В бой   G", [this] { takeRoad(); });
for (int i : {player, enemy}) {
    int x = i == player ? 32 : 1008;
    text(x, 12, w.states[i].name, 19, ink, 0, true);
    text(x, 48,
         roles[c.sides[i].corps] + "    •    " + to_string(b.men[i]) + " бойцов    •    дух " +
             to_string(b.spirit[i]) + "%",
         16);
    int general = game.staff.commander[i];
    text(x, 94,
         general < 0 ? "Без командира"
                     : game.court[general].name + "   /   " + game.staff.officers[general].title(),
         14, gold);
    box(x, 84, 396, 8, line);
    box(x, 84, 396 * b.spirit[i] / 100, 8, i == player ? green : 0xe08163);
}
box(0, 704, W, 226, bg, 248);
box(0, 704, W, 2, 0xb38b55);
if (c.siege) {
    string attackNames[] = {"Обстрел ворот", "Блокада", "Лестницы"};
    string defenseNames[] = {"Чинить ворота", "Вылазка", "Паёк"};
    string hintsA[] = {"Разбить ворота и ворваться на улицы",
                       "Запасы города −2 за раунд   •   расход провианта осады +3",
                       "Взойти на стены быстрее ценой потерь"};
    string hintsD[] = {"Задержать таран у ворот",
                       "Бить по припасам врага и сбивать лестницы ценой потерь",
                       "Растянуть запасы еды ценой боевого духа"};
    string labels[] = {"Прочность ворот", "Запасы города", "Подъём на стены", "Провиант осады"};
    int values[] = {c.wall, c.stores, min(100, c.ladders), game.participant(b.attacker).food};
    int maxima[] = {100, 19, 100, 60};
    for (int j = 0; j < 4; j++) {
        int x = 38 + j * 350;
        text(x, 724, labels[j], 17);
        text(x + 300, 722, to_string(values[j]), 18, gold, 2);
        box(x, 756, 300, 8, line);
        box(x, 756, values[j] * 300 / maxima[j], 8, j % 2 ? green : gold);
    }
    for (int j = 0; j < 3; j++)
        orders[j] = attack ? attackNames[j] : defenseNames[j];
    text(720, 794, attack ? hintsA[c.method] : hintsD[c.method], 17, gold, 1);
} else {
    for (int k = 0; k < 3; k++) {
        auto& wing = c.sides[player].wings[k];
        auto& foe = c.sides[enemy].wings[k];
        int x = 24 + k * 371;
        button(
            x, 719, 359, 43,
            lanes[k] + "    " + to_string(wing.count()) + "   /   " +
                (wing.morale ? orders[wing.order] : "Отход"),
            [this, k] { game.clash.selected = k; }, c.selected == k, 16);
        text(x + 6, 771,
             "Дух " + to_string(wing.morale) + "   •   Усталость " + to_string(wing.fatigue) +
                 "   •   Враг " + to_string(foe.count()),
             15, dim);
        box(x + 5, 796, 343, 5, line);
        box(x + 5, 796, 343 * wing.morale / 100, 5, green);
        text(x + 6, 806, "Противник   /   " + (foe.morale ? orders[foe.order] : "Отход"), 14,
             0xf5a18a);
    }
    button(1141, 719, 272, 43, lanes[3], [this] { game.clash.selected = 3; }, c.selected == 3, 16);
    text(1277, 775, "Tab   /   выбор участка", 15, dim, 1);
    text(1277, 803, "Приказ   •   " + lanes[c.selected], 15, gold, 1);
}
button(
    24, 840, 164, 45, halt ? (!b.time && !c.watch ? "Начать" : "Продолжить") : "Пауза",
    [this] { halt = !halt; }, halt, 17);
button(
    199, 840, 139, 45, "Автобой",
    [this] {
        game.resolve(w);
        beginCapture();
        dirty = true;
    },
    false, 17);
for (int i = 0; i < 3; i++) {
    bool active = c.siege ? c.method == i
                  : c.selected == 3
                      ? all_of(c.sides[player].wings.begin(), c.sides[player].wings.end(),
                               [i](auto& wing) { return wing.order == i; })
                      : c.sides[player].wings[c.selected].order == i;
    button(
        357 + i * 257, 840, 244, 45, to_string(i + 1) + "   " + orders[i],
        [this, i] { game.issue(i); }, active, 18);
}
button(
    1150, 840, 263, 45, "Отступить",
    [this] {
        game.finish(w, game.enemy);
        beginCapture();
        dirty = true;
    },
    false, 17);
text(720, 896,
     "ЛКМ  выбор   /   ПКМ  позиция или знамя врага   /   Пробел  пауза   /   WASD  камера   /   Q "
     "E  поворот   /   ↑ ↓  наклон   /   V  кино   /   R  сброс",
     15, dim, 1);
