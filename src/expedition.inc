int desk = 0, shore = 0, homeland = 0, blueprintId = 0, studyLine = 0, studyNode = 0, journal = 8;
void chartDoor() {
    openPanel(27);
    desk = 0;
    shore = max(0, game.atlas.nation[player].voyage);
    homeland = w.lands[sel - 1].owner == player ? sel - 1 : max(0, w.states[player].capital - 1);
    studyLine = game.atlas.nation[player].focus;
    studyNode = max(0, game.atlas.nation[player].next(studyLine));
}
void decree(age::Work op, int i = 0, int j = 0) {
    using namespace age;
    if (game.discover(w, player, op, i, j)) {
        music.play(op == Mission || op == Accompany ? Music::Landing : Music::Seal);
        msg = "Решение принято";
        if (op == Mission || op == Accompany || op == Journey)
            msg = "Путь начат. Вернитесь на карту и пустите время.";
        if (op == Dig)
            msg = game.atlas.news;
        if (op == Camp)
            msg = "Запасы пополнены. Здоровье +25.";
        if (op == Focus)
            studyLine = i;
        if (op == Lecture || op == Treat) {
            game.road.tell(op == Lecture ? "Урок завершён   •   +10 науки"
                                         : "Пациенты получили помощь");
            rpgMenu = 0;
        }
        dirty = true;
    } else {
        msg = "Проверьте казну и условия. Повторное действие недоступно.";
        if (op == Ascend)
            msg = game.ageGate(w, player);
        if (op == Mission || op == Accompany)
            msg = "Проверьте карты, занятость героя, хлеб и золото. Выберите неизученную землю.";
        if (op == Wonder)
            msg = "Нужна вторая эпоха, 300 монет, 3 дерева, 1200 жителей и свободный проект.";
        if (op == Dig || op == Camp)
            msg = "Сначала посетите эту землю с героем. Проверьте сроки и запасы.";
        if (op == Lecture || op == Treat)
            answer = "Для этого нужно 18 монет.";
    }
}
void discoveryView() {
    using namespace age;
    static const string tabs[] = {"Наука", "Экспедиции", "Города", "Чудеса", "Путь героя"};
    static const string ages[] = {"Раннее Средневековье", "Высокое Средневековье",
                                  "Позднее Средневековье", "Возрождение"};
    static const string subjects[] = {"Войско",    "Торговля", "Море",
                                      "Инженерия", "Наука",    "Держава"};
    static const string weather[] = {"Ледяное нагорье", "Речные леса",   "Сухая степь",
                                     "Солончаки",       "Дождевые леса", "Острова лавы"};
    static const string stages[] = {"Деревня", "Посёлок", "Город", "Большой город", "Метрополия"};
    static const string benefits[] = {
        "Усиление войск, аркебузы и пушки",  "Ежегодная казна и мануфактуры",
        "Быстрые рейсы и корабельный огонь", "Водоводы, мосты и рост городов",
        "Больше очков исследований",         "Доверие, лояльность и посольства"};
    static const string bonus[] = {
        "Путь короче на 10 дней",     "Казна +2 ежемесячно",
        "Наука +1 каждый месяц",      "Наука +1 каждый месяц",
        "Лояльность +1 ежегодно",     "Сила полевых войск +4%",
        "Каждая земля даёт +1 в год", "Корабли на 2 дня быстрее, +2 в месяц"};
    auto& g = game;
    auto& a = g.atlas;
    auto& n = a.nation[player];
    auto& s = w.states[player];
    int cap = max(0, s.capital - 1);
    int bit = 1 << player;
    auto label = [&](int x, int y, string z) { text(x, y, z, 17, dim); };
    auto action = [&](int x, int y, int width, string name, age::Work op, int target = 0,
                      int id = 0, bool lit = false) {
        button(x, y, width, 46, name, [this, op, target, id] { decree(op, target, id); }, lit, 17);
    };
    auto heading = [&](int x, int y, string name) { text(x, y, name, 24, gold, 0, true); };
    box(0, 0, W, H, 0x101c22);
    box(0, 0, W, 84, 0x172b32);
    text(34, 17, "Эпоха открытий", 34, gold, 0, true);
    text(441, 26, ages[n.era], 22, ink);
    text(874, 27, "Казна   " + to_string(s.gold), 19, green);
    button(1187, 20, 217, 44, "На карту   Esc", [this] { panel = 0; });
    for (int j = 0; j < 5; j++)
        button(
            34 + j * 277, 97, 262, 47, tabs[j],
            [this, j] {
                desk = j;
                msg.clear();
            },
            desk == j, 19);
    box(35, 161, 1370, 1, 0x72583b);
    auto& city = a.city[homeland];
    auto& p = w.lands[homeland];
    if (desk == 2 || desk == 3 || desk == 4) {
        button(36, 182, 58, 43, "<", [this] { cycleHome(-1); });
        button(103, 182, 320, 43, p.name, [this, cap] {
            homeland = cap;
            msg.clear();
        });
        button(432, 182, 58, 43, ">", [this] { cycleHome(1); });
        label(522, 193, stages[g.urban(w, homeland)] + "    /    " + to_string(p.pop) + " жителей");
        label(960, 193,
              "Склад    •    хлеб " + to_string(g.stock(homeland, trade::Grain)) + "     дерево " +
                  to_string(g.stock(homeland, trade::Wood)));
    }
    if (desk == 0) {
        heading(36, 182, "Исследования   /   " + to_string(n.count()) + " из 60");
        text(580, 190,
             "Знания   " + to_string(n.points) + "     +" + to_string(g.science(w, player)) +
                 " в месяц",
             18, green);
        for (int b = 0; b < 6; b++) {
            int y = 256 + 79 * b;
            int next = n.next(b);
            text(39, y + 6, subjects[b], 19, b == n.focus ? gold : ink, 0, true);
            box(198, y + 21, 649, 2, line);
            for (int k = 0; k < 10; k++) {
                int j = b * 10 + k;
                int x = 190 + 67 * k;
                bool open = next == j && g.tree[j].era <= n.era &&
                            (g.tree[j].also < 0 || n.known[g.tree[j].also]);
                C fill = n.known[j] ? 0x327862 : open ? 0xae7033 : 0x26373e;
                box(x, y, 52, 48, fill);
                box(x, y, 52, 48, j == studyNode ? gold : line, 255, true);
                if (j == studyNode)
                    box(x + 2, y + 2, 48, 44, gold, 255, true);
                text(x + 26, y + 10, to_string(k + 1), 18, open || n.known[j] ? ink : dim, 1);
                buttons.push_back({{x, y, 52, 48}, [this, j, b] {
                                       studyLine = b;
                                       studyNode = j;
                                       msg.clear();
                                   }});
            }
        }
        label(36, 740, "Зелёный • изучено       Охра • доступно       Рамка • выбор");
        text(36, 790,
             "В работе    " +
                 (n.next(n.focus) >= 0 ? g.tree[n.next(n.focus)].title : "Ветка завершена"),
             21, gold);
        box(888, 185, 512, 649, 0x1b2e34);
        auto& tech = g.tree[studyNode];
        heading(914, 207, tech.title);
        label(914, 252, benefits[studyLine]);
        text(914, 299,
             "Эпоха " + to_string(tech.era + 1) + "     •     " + to_string(tech.cost) + " знаний",
             19, ink);
        label(914, 338,
              studyNode % 10 ? "После • " + g.tree[studyNode - 1].title : "Первая ступень");
        label(914, 372,
              tech.also >= 0 ? "Также • " + g.tree[tech.also].title : "Без смежных требований");
        action(914, 417, 454, "Исследовать ветвь   •   " + subjects[studyLine], Focus, studyLine, 0,
               studyLine == n.focus);
        action(914, 475, 454,
               "+30 знаний   /   60 монет   •   " + to_string(max(0, n.funded - w.elapsed)) +
                   " дн.",
               Fund);
        box(914, 552, 451, 1, line);
        heading(914, 582, n.era == 3 ? "Возрождение" : "Следующая эпоха");
        auto gate = g.ageGate(w, player);
        text(914, 627, gate.empty() ? "Держава готова" : gate, 18, gate.empty() ? green : dim);
        if (n.era < 3)
            action(914, 684, 454, "Перейти    /    " + to_string(100 + 75 * n.era) + " золотых",
                   Ascend, 0, 0, gate.empty());
        label(914, 760, "Нажмите на ступень для просмотра.");
        label(914, 790, "В ветви действует порядок слева направо.");
    } else if (desk == 1) {
        int page = shore / 60;
        for (int k = 0; k < 2; k++)
            button(
                36 + k * 414, 183, 400, 44, k ? "II    •    Южная Эшайя" : "I    •    Земли Ирвена",
                [this, k] {
                    shore = k * 60;
                    msg.clear();
                },
                k == page, 18);
        box(36, 243, 815, 516, 0x153844);
        for (int l = 0; l < 160; l++)
            box(45 + (l * 29) % 780, 254 + ((l * 97) % 492), 11, 1, 0x306171);
        C terrain[] = {0x90b9be, 0x518475, 0xaba35b, 0xc29866, 0x467c4b, 0x81514a};
        for (int j = 0; j < 60; j++) {
            int k = page * 60 + j, row = j / 10, col = j % 10;
            auto& c = a.coast[k];
            bool seen = c.seen & bit;
            int x = 54 + col * 75 + (row % 2) * 18 + int(9 * sin(row * 1.6)),
                y = 264 + row * 79 + int(10 * cos(col * .87));
            C tone = seen ? terrain[c.biome] : 0x30515b;
            for (int h = 0; h < 68; h++) {
                int cut = max(0, abs(h - 34) - 20);
                box(x + cut, y + h, 70 - cut * 2, 1, k == shore ? gold : h < 4 ? 0x597781 : tone);
            }
            text(x + 35, y + 17, to_string(121 + k), 17, k == shore ? bg : ink, 1, true);
            text(x + 35, y + 39,
                 n.voyage == k        ? "~~~"
                 : !seen              ? "?"
                 : c.master == player ? "Дом"
                 : c.posts & bit      ? "Порт"
                 : c.master >= 6      ? "Град"
                                      : "Берег",
                 13, k == shore ? bg : ink, 1);
            buttons.push_back({{x, y, 70, 68}, [this, k] {
                                   shore = k;
                                   msg.clear();
                               }});
        }
        text(38, 780,
             n.voyage >= 0
                 ? string(n.aboard ? "С героем" : "Разведка") + "    •    " + g.names18[n.voyage] +
                       "    /    ещё " + to_string(n.due - w.elapsed) + " дн."
                 : "Флот экспедиции свободен",
             20, gold);
        label(38, 818,
              "Хлеб в столице   " + to_string(g.stock(cap, trade::Grain)) +
                  "    •    Для южного пути нужна астролябия");
        auto& c = a.coast[shore];
        int f = shore / 20;
        box(875, 184, 528, 660, 0x1b2e34);
        heading(900, 205,
                "№ " + to_string(121 + shore) + "    " +
                    ((c.seen & bit) ? g.names18[shore] : string("Белое пятно")));
        if (!(c.seen & bit)) {
            field.monument(10, moment, {902, 264, 474, 289}, s.color);
            if (n.aboard && n.voyage == shore) {
                if (!a.course) {
                    text(902, 581, "Капитан ждёт решения", 20, gold);
                    action(902, 632, 474, "Срезать путь   /   −12 дн.   −10 здоровья", Course, 1);
                    action(902, 692, 474, "Составить карты   /   +15 дней", Course, 2);
                    label(902, 766, "Карты дают +35 знаний и +12 доверия.");
                    label(902, 799, "Без приказа корабль идёт обычным путём.");
                } else {
                    heading(902, 600, a.course == 1 ? "Идём через рифы" : "Снимаем берега");
                    label(902, 665, "Возвращайтесь на карту. Пробел — ход времени.");
                }
            } else {
                text(902, 581,
                     "Цена   " + to_string(35 + 15 * page) + " золотых и " +
                         to_string(4 + 3 * page) + " хлеба",
                     19, ink);
                action(902, 632, 474, "Отправить экспедицию", Mission, shore);
                action(902, 692, 474, "Возглавить лично   /   +55 опыта", Accompany, shore, 0,
                       true);
                label(902, 766, "Герой недоступен до возвращения.");
                label(902, 799, "Личное участие ускоряет рейс на 9 дней.");
            }
        } else {
            label(903, 261, weather[c.biome] + "     /     " + to_string(c.people) + " жителей");
            text(903, 305,
                 c.master < 0   ? "Свободная земля"
                 : c.master < 6 ? w.states[c.master].name
                                : g.nations18[c.master - 6],
                 21, ink);
            heading(902, 371, g.nations18[f]);
            label(902, 411,
                  "Доверие   " + to_string(n.favor[f]) + " / " + to_string(30 + 3 * f) +
                      "     •     " + (n.treaty[f] ? "Договор заключён" : "Нет договора"));
            action(902, 461, 474, "Дары   /   24", Gifts, shore);
            action(902, 516, 474, "Торговый договор   /   40", Pact, shore, 0, n.treaty[f]);
            action(902, 587, 474, c.posts & bit ? "Фактория открыта" : "Фактория   /   80", Post,
                   shore);
            action(902, 642, 474, "Основать колонию   /   145", Colony, shore);
            label(902, 714, "Фактория требует договора с народом.");
            label(902, 747, "Для колонии нужны свободный берег,");
            label(902, 780, "фактория и 120 переселенцев из столицы.");
        }
    } else if (desk == 2) {
        auto groups = g.classes(w, homeland);
        heading(36, 270, "Население");
        heading(524, 270, "Городские работы");
        heading(990, 270, "Военный двор");
        string people[] = {"Земледельцы", "Ремесленники", "Горожане"};
        for (int j = 0; j < 3; j++) {
            int y = 339 + j * 84;
            text(37, y, people[j], 19, ink);
            text(454, y, to_string(groups[j]), 19, gold, 2);
            box(37, y + 37, 420, 9, line);
            box(37, y + 37, 420 * groups[j] / max(1, p.pop), 9, 0x599888);
        }
        label(37, 612, "Переселений в мире   " + to_string(a.migrants));
        label(37, 662, "Рост при 2 500, 7 500, 14 000");
        label(37, 692, "и 23 000 жителей.");
        action(524, 330, 406, "Дорога " + to_string(city.road) + "/2    •    45", Road, homeland);
        action(524, 388, 406, "Мост    •    75", Bridge, homeland, 0, city.bridge);
        action(524, 446, 406, "Водовод    •    80", Water, homeland, 0, city.water);
        action(524, 504, 406, "Мануфактура    •    115", Mill, homeland, 0, city.mill);
        label(524, 599, "Шёлк + дерево → ткань → доспехи");
        label(524, 637, "Руда + уголь → порох");
        label(524, 688,
              "Ткань   " + to_string(city.cloth) + "      Порох   " + to_string(city.powder));
        label(524, 723, "Выпуск   " + to_string(city.made));
        label(990, 337, "Полки в столице    •    порох " + to_string(a.city[cap].powder));
        action(990, 389, 407, "Аркебузиры " + to_string(n.rifles) + "/3    •    85", Rangers);
        action(990, 447, 407, "Батареи " + to_string(n.guns) + "/3    •    130", Battery);
        label(990, 546, "Нужна технология оружия");
        label(990, 578, "и порох из столичной мануфактуры.");
        label(990, 642, "Стрелки усиливают лучников.");
        label(990, 674, "Пушки пробивают стены.");
        label(36, 802,
              "Для моста нужны дорога и каменные опоры. Водовод и мастерские открываются на "
              "третьей ступени своих ветвей.");
    } else if (desk == 3) {
        for (int j = 0; j < 8; j++) {
            string status = a.wonders[j] ? "  •  готово" : n.project == j ? "  •  строится" : "";
            button(
                36, 268 + j * 64, 396, 52, g.wonders18[j] + status,
                [this, j] {
                    blueprintId = j;
                    msg.clear();
                },
                blueprintId == j, 18);
        }
        field.monument(blueprintId, moment, {466, 265, 685, 457}, s.color);
        int owner = a.wonders[blueprintId];
        label(1171, 285, "Рабочих");
        text(1171, 316, to_string(g.classes(w, homeland)[1]) + " / 80", 19, ink);
        label(1171, 401, "Длительность");
        text(1171, 432, to_string(36 + 6 * (blueprintId % 3)) + " мес.", 20, ink);
        label(1171, 520, "Требуется");
        text(1171, 556, "Эпоха II", 20, ink);
        text(1171, 598, "3 дерева", 20, ink);
        text(1171, 640, "1 200 жителей", 20, ink);
        heading(467, 746, bonus[blueprintId]);
        if (owner)
            label(467, 800, "Построено    /    " + w.states[owner - 1].name);
        else if (n.project >= 0)
            label(467, 800,
                  g.wonders18[n.project] + "    /    осталось " + to_string(n.months) + " мес.");
        else
            action(1031, 777, 360, "Начать стройку    /    300", Wonder, homeland, blueprintId,
                   true);
    } else {
        heading(38, 282, "Походный журнал");
        auto& h = g.road;
        text(38, 343,
             h.place >= 0 ? "Последняя стоянка    •    " + w.lands[h.place].name
                          : "Герой ещё не выходил в город",
             19, ink);
        label(38, 393,
              "Пройдено руин   " + to_string(a.digs) + "      Морских походов   " +
                  to_string(n.returns));
        label(38, 431,
              "Уроков   " + to_string(a.books) + "      Помощь в лазарете   " +
                  to_string(a.thesis));
        label(38, 485,
              a.destination >= 0 ? "До прибытия   " + to_string(a.arrival - w.elapsed) + " дн."
              : n.aboard         ? "В море"
                                 : "Можно отправиться в путь");
        action(38, 557, 529, "Поехать в выбранную землю   /   4", Journey, homeland);
        action(38, 616, 529,
               "Лагерь   /   2 хлеба    •    " + to_string(max(0, a.camped - w.elapsed)) + " дн.",
               Camp, homeland);
        action(38, 675, 529,
               "Обыскать руины   /   12    •    " + to_string(max(0, a.lastDig - w.elapsed)) +
                   " дн.",
               Dig, homeland);
        label(38, 755, "Для лагеря и руин посетите землю через R.");
        field.monument(journal, moment, {626, 270, 755, 490}, s.color);
        for (int j = 0; j < 3; j++)
            button(
                626 + j * 254, 778, 242, 46, array<string, 3>{"Стоянка", "Руины", "Корабль"}[j],
                [this, j] { journal = j + 8; }, journal == j + 8, 18);
    }
    box(0, 864, W, 66, 0x1b3037);
    text(37, 882,
         !msg.empty() ? msg
         : !a.news.empty()
             ? a.news
             : "Время остановлено. Вернитесь на карту и нажмите пробел, чтобы продолжить.",
         18, ink);
}
void cycleHome(int delta) {
    for (int j = 1; j <= 60; j++) {
        int i = (homeland + j * delta + 60) % 60;
        if (w.lands[i].owner == player) {
            homeland = i;
            break;
        }
    }
    msg.clear();
}
