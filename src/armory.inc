int rack = 0, piece = 0;
string forgeNote;
void openForge() {
    if (!menu && !modal() && !game.b.land && game.road.mode == quest::Map && page20 == Closed &&
        !settings19 && cinema < 0) {
        openPanel(31);
        forgeNote.clear();
    }
}
bool forgeInput(const SDL_Event& e) {
    if (e.type == SDL_QUIT)
        return false;
    if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym == SDLK_F4 && panel != 31) {
        openForge();
        return true;
    }
    if (panel != 31)
        return false;
    if (e.type == SDL_MOUSEMOTION) {
        mx = e.motion.x;
        my = e.motion.y;
    }
    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
        click(e.button.x, e.button.y);
    if (e.type == SDL_KEYDOWN) {
        auto k = e.key.keysym.sym;
        if (k == SDLK_ESCAPE || k == SDLK_F4)
            panel = 0;
        if (k == SDLK_UP || k == SDLK_DOWN)
            piece = clamp(piece + (k == SDLK_UP ? -1 : 1), 0, forge::sizes[rack] - 1);
    }
    return true;
}
void forgeView() {
    auto& s = game.steel;
    const auto item = forge::design(rack, piece);
    int key = forge::offset[rack] + piece, level = s.grade[key], life = s.durability[key];
    auto cash = w.states[player].gold;
    box(0, 0, W, H, 0x0b1821);
    box(0, 0, W, 108, 0x172b35);
    box(0, 107, W, 1, 0x99774d);
    text(48, 22, "Сталь и честь", 37, gold, 0, true);
    text(49, 72, "ОРУЖЕЙНАЯ     /     ВОЕННАЯ СЛУЖБА", 14, dim);
    text(562, 26, s.title(), 24, ink, 0, true);
    text(563, 64,
         to_string(s.merit) + " заслуг    •    Звание " + to_string(s.rank() + 1) + " / 10", 17,
         dim);
    text(1168, 42, to_string(cash) + " зол.", 22, gold, 2, true);
    button(1201, 30, 190, 49, "На карту   Esc", [this] { panel = 0; });
    string tabs[]{"Оружие", "Доспехи", "Щиты", "Шлемы", "Лошади"};
    for (int i = 0; i < 5; i++)
        button(
            47 + i * 169, 136, 158, 45, tabs[i],
            [this, i] {
                rack = i;
                piece = max(0, game.steel.selected[i]);
                forgeNote.clear();
            },
            rack == i);
    int page = piece / 10;
    for (int j = 0; j < 10; j++) {
        int n = page * 10 + j;
        if (n >= forge::sizes[rack])
            break;
        auto d = forge::design(rack, n);
        string mark = s.selected[rack] == n ? "◆  " : s.grade[forge::offset[rack] + n] ? "•  " : "";
        button(
            47, 207 + j * 49, 337, 43, mark + d.name,
            [this, n] {
                piece = n;
                forgeNote.clear();
            },
            n == piece, 17);
    }
    button(47, 711, 83, 42, "<", [this] { piece = max(0, piece - 10); });
    button(301, 711, 83, 42, ">",
           [this] { piece = min(forge::sizes[rack] - 1, (piece / 10 + 1) * 10); });
    text(216, 721, to_string(piece + 1) + " / " + to_string(forge::sizes[rack]), 18, gold, 1);
    box(408, 206, 468, 549, 0x142932);
    box(408, 206, 468, 549, 0x465954, 255, true);
    // Forge seal with a silver blade and an amber guard.
    for (int i = 0; i < 134; i++) {
        int half = i < 23 ? i / 2 : 10;
        box(641 - half, 228 + i, half + 1, 1, 0xdbe3df);
        box(642, 228 + i, half, 1, 0x758e97);
    }
    box(596, 355, 92, 7, gold);
    box(637, 362, 10, 26, 0xa56439);
    box(633, 387, 18, 8, gold);
    for (int j : {-1, 1})
        for (int i = 0; i < 5; i++)
            box(641 + j * (64 + i * 16), 304, 6, 6, i < level ? gold : line);
    text(642, 412, item.name, 25, ink, 1, true);
    text(642, 456,
         rack == 4
             ? "Скорость +" + to_string(item.power) + "%    Натиск +" + to_string(item.penetration)
         : rack == 0 ? "Урон +" + to_string(item.power) + "    Пробитие " +
                           to_string(item.penetration) + "    Вес " + to_string(item.weight)
                     : "Защита " + to_string(item.power) + "    Вес " + to_string(item.weight),
         17, dim, 1);
    if (rack != 4) {
        text(441, 506, level ? "Ступень " + to_string(level) + " / 4" : "Нет в снаряжении", 17);
        text(841, 506, to_string(life) + "%", 17, life > 49 ? green : gold, 2);
        box(441, 541, 400, 6, line);
        box(441, 541, 4 * life, 6, green);
    }
    auto action = [this](int op) {
        if (game.outfit(w, rack, piece, op)) {
            forgeNote = op == 0   ? "Снаряжение выбрано"
                        : op == 1 ? "Ремонт завершён"
                                  : "Снаряжение улучшено";
            music.play(Music::Iron, .55);
        } else
            forgeNote = "Проверьте золото, ступень и износ. Для улучшения нужно 50% прочности.";
    };
    button(
        440, 579, 402, 52,
        level
            ? "Выбрать"
            : (rack == 4 ? "Купить   /   " : "Изготовить   /   ") + to_string(item.cost) + " зол.",
        [action] { action(0); }, true);
    if (level && rack != 4) {
        if (life < 100)
            button(440, 649, 192, 50, "Ремонт   " + to_string((105 - life) / 6),
                   [action] { action(1); });
        if (level < 4)
            button(644, 649, 198, 50, "Закалка   " + to_string(level * 22),
                   [action] { action(2); });
    }
    text(918, 139, "Полевой лагерь", 26, gold, 0, true);
    auto& army = game.ops.army[player];
    text(919, 194,
         "Запасы армии   " + to_string(army.food) + " / 60     •     Здоровье   " +
             to_string(game.road.health),
         17);
    text(919, 230, "Травмы", 16, dim);
    string zones[]{"Голова", "Руки", "Ноги", "Корпус"};
    for (int i = 0; i < 4; i++) {
        int x = 919 + 234 * (i % 2), y = 266 + 44 * (i / 2);
        text(x, y, zones[i], 16);
        box(x + 97, y + 8, 100, 6, line);
        box(x + 97, y + 8, s.wounds[i], 6, 0xc45c44);
    }
    text(919, 368, "Лечение и снабжение раз в неделю за 4 зерна.", 16, dim);
    text(919, 396,
         "Жалование   +" + to_string(2 * s.rank()) + " зол.     •     Провиант   +" +
             to_string(10 + s.rank()),
         16, dim);
    button(919, 443, 471, 53,
           s.nextCamp > w.elapsed ? "До отдыха   " + to_string(s.nextCamp - w.elapsed) + " дн."
                                  : "Разбить лагерь",
           [this] {
               forgeNote =
                   game.muster(w, false)
                       ? "Лагерь разбит. Воины получили припасы."
                       : "Нужны зерно, семь дней между стоянками и армия в одном городе с героем.";
           });
    text(918, 540, "Ристалище", 26, gold, 0, true);
    button(919, 601, 229, 47, "Открытый кубок", [this] { game.steel.elite = false; }, !s.elite, 17);
    button(1161, 601, 229, 47, "Конные мастера", [this] { game.steel.elite = true; }, s.elite, 17);
    text(919, 664,
         s.elite ? "Мастера   •   Взнос 32    Приз 160    Заслуги 42"
                 : "Кубок   •   Взнос 12    Приз 90    Заслуги 25",
         16, dim);
    button(
        919, 709, 471, 48,
        game.road.nextTrial > w.elapsed
            ? "До турнира   " + to_string(game.road.nextTrial - w.elapsed) + " дн."
            : "Выйти на арену",
        [this] {
            if (game.muster(w, true)) {
                panel = 0;
                heroClear();
                timer.paused = true;
                music.play(Music::Signal, .5);
            } else
                forgeNote = "Проверьте ранения, дату, владение и деньги на взнос.";
        },
        true);
    box(47, 794, 1343, 1, line);
    text(49, 818,
         forgeNote.empty() ? "Смените направление между ударами для серии. Парируйте в последние "
                             "0,2 секунды и отвечайте сразу."
                           : forgeNote,
         18, gold);
    text(49, 866,
         "Z / X / C   направление     •     ЛКМ   удар     •     ПКМ   защита     •     H   конь   "
         "  •     P   пауза     •     Esc   выход",
         17, dim);
}
