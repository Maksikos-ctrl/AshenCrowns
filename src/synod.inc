int parish = 0, faithTab = 0, shrine = 0, envoy = 0, confirmRite = -1;
bool insideNave = false, wideNave = false;
double naveYaw = 0, naveScale = 1;
void faithDoor() {
    openPanel(25);
    faithTab = 0;
    parish = sel - 1;
    shrine = game.church.synods[player].rite;
    envoy = (player + 1) % 6;
    insideNave = wideNave = false;
    naveYaw = 0;
    naveScale = 1;
    confirmRite = -1;
    music.play(Music::Pages, .68f);
}
void resolveRite(faith::Action act, int value) {
    using namespace faith;
    int confirm = int(act) * 200 + value;
    if ((act == Adopt || act == Reform || act == Crusade) && confirmRite != confirm) {
        confirmRite = confirm;
        msg = act == Crusade ? "Повторите выбор, чтобы объявить войну."
                             : "Повторите выбор, чтобы созвать собор. Возможен раскол.";
        return;
    }
    confirmRite = -1;
    bool ok = game.ritual(w, player, act, value);
    if (ok) {
        msg = "Решение принято";
        if (act == Adopt || act == Reform)
            msg = game.church.synods[player].schisms
                      ? "Объявлен раскол. Примирите общины в приходах."
                      : "Собор признал перемены.";
        if (act == Feast)
            msg = "Праздничная процессия уже в храме.";
        if (act == Journey)
            msg = "Паломники отправились в путь.";
        if (act == Crusade)
            msg = "Начался священный поход.";
        music.play(act == Feast || act == Heal || act == Reform || act == Adopt ? Music::Chime
                                                                                : Music::Pages,
                   .71f);
    } else {
        msg = "Решение недоступно. Проверьте стоимость и условия.";
        if (act == Journey)
            msg = "Нужны мир, доступ к святыне, отдых и 45 золотых.";
        if (act == Research)
            msg = "Выберите неизученную тему с открытой предыдущей ступенью.";
        if (act == Crusade)
            msg = "Нужны общая граница, разные веры, единый собор и отсутствие договоров.";
        if (act == Treaty)
            msg = "Проверьте отношения, срок договора и состояние войны.";
    }
}
void synodView() {
    using namespace faith;
    auto& g = game;
    auto& c = g.church.synods[player];
    auto& creed = g.creeds[c.rite];
    auto& p = g.church.places[parish];
    int a = g.patron(w, parish);
    bool mine = a == player;
    static const string titles[] = {"Приходы", "Духовенство", "Святыни", "Посольства",
                                    "Университет"};
    static const string buildings[] = {"Площадь", "Храм", "Монастырь", "Собор"};
    static const string months[] = {"",        "январь", "февраль", "март",   "апрель",
                                    "май",     "июнь",   "июль",    "август", "сентябрь",
                                    "октябрь", "ноябрь", "декабрь"};
    string place = parish < 60 ? w.lands[parish].name : g.islandNames[parish - 60];
    auto cooldown = [&](int d) {
        return d <= w.elapsed ? string("доступно") : to_string(d - w.elapsed) + " дн.";
    };
    auto action = [&](int x, int y, int width, string label, Action k, int value, bool on = false) {
        button(x, y, width, 44, label, [this, k, value] { resolveRite(k, value); }, on);
    };
    bool service = mine && c.festival > w.elapsed + 300;
    if (wideNave) {
        field.sanctuary(p, moment, naveYaw, naveScale, insideNave, service, {0, 0, W, H});
        box(0, 0, W, 74, 0x0b161a, 219);
        text(32, 17, place + "   /   " + buildings[p.level], 29, gold, 0, true);
        text(700, 26, "Поворот  Q / E      •      Масштаб  колесом", 17, ink);
        button(1190, 15, 212, 44, "Назад   Esc", [this] { wideNave = false; });
        return;
    }
    box(0, 0, W, 156, 0x101d20);
    box(0, 155, W, 1, 0x957953);
    text(35, 21, "Вера и культура", 36, gold, 0, true);
    text(449, 33, creed.name, 21, ink);
    text(730, 33, "Вера   " + to_string(c.devotion) + " / 250", 18, gold);
    text(929, 33, "Казна   " + to_string(w.states[player].gold), 18, green);
    button(1192, 22, 212, 46, "На карту   Esc", [this] { panel = 0; });
    for (int j = 0; j < 5; j++)
        button(
            35 + 276 * j, 91, 265, 46, titles[j],
            [this, j] {
                faithTab = j;
                confirmRite = -1;
                msg.clear();
                music.play(Music::Pages, .42f);
            },
            faithTab == j, 18);
    box(34, 851, 1370, 1, line);
    text(36, 874,
         msg.empty() ? "Время остановлено   •   " + months[w.month] + " " + to_string(w.year) +
                           "   •   " + w.states[player].name
                     : msg,
         18, msg.empty() ? dim : gold);
    text(1400, 875, "Сальдо приходов за месяц   " + num(c.balance), 17,
         c.balance < 0 ? red7 : green, 2);
    if (faithTab == 0) {
        auto stepParish = [this](int dir) {
            for (int j = 0; j < 120; j++) {
                parish = (parish + dir + 120) % 120;
                if (game.patron(w, parish) == player)
                    break;
            }
            insideNave = false;
            naveScale = 1;
            naveYaw = 0;
            msg.clear();
        };
        button(35, 185, 52, 43, "<", [=] { stepParish(-1); });
        button(787, 185, 52, 43, ">", [=] { stepParish(1); });
        text(440, 185, place + "   /   " + buildings[p.level], 29, ink, 1, true);
        field.sanctuary(p, moment, naveYaw, naveScale, insideNave, service, {35, 248, 804, 520});
        box(35, 248, 804, 520, 0xc0a573, 255, true);
        button(35, 785, 222, 44, "Панорама", [this] { wideNave = true; });
        if (p.level)
            button(
                267, 785, 245, 44, insideNave ? "К фасаду" : "Войти в здание",
                [this] {
                    insideNave = !insideNave;
                    naveScale = 1;
                    naveYaw = 0;
                    music.play(Music::Chime, .47f);
                },
                insideNave);
        text(836, 797, "Q / E   •   колесо мыши", 16, dim, 2);
        box(865, 184, 539, 647, 0x1e2e31);
        box(865, 184, 539, 5, w.states[p.culture].color);
        int x = 892;
        text(x, 209, w.states[p.culture].culture + " культура", 26, gold, 0, true);
        text(x, 257, g.creeds[p.rite].name + "    /    грамотность " + to_string(p.literacy) + "%",
             18);
        text(x, 302,
             p.division     ? "Раскол   •   напряжение " + to_string(p.division)
             : p.university ? "Действует университет"
                            : "Община едина",
             18, p.division ? red7 : green);
        if (!mine) {
            text(x, 375, "Эти земли принадлежат другой державе.", 18, dim);
            text(x, 420, "Стрелки переключают ваши приходы.", 17, dim);
            return;
        }
        auto cost = [&](int n) { return to_string(n * (c.knows(8) ? 2 : 3) / 3) + " зол."; };
        if (p.level < 3)
            action(x, 353, 485,
                   "Построить   •   " + buildings[p.level + 1] + "   /   " +
                       cost(75 + 60 * p.level),
                   Build, parish);
        else
            text(x, 365, "Собор   •   высший уровень", 19, gold);
        if (p.level && !p.university)
            action(x, 408, 485, "Университет   /   " + cost(180), College, parish);
        else
            text(x, 419,
                 p.university ? "Выпускники служат при дворе" : "Для университета нужен храм", 17,
                 dim);
        if (p.culture != player)
            action(x, 477, 485,
                   string(p.integrate ? "Приостановить" : "Интеграция") + "   •   " +
                       to_string(p.unionProgress) + "%   /   2 зол. в мес.",
                   Outreach, parish, p.integrate);
        else
            text(x, 490, "Культура державы", 18, green);
        if (p.rite != c.rite && p.level)
            action(x, 534, 485,
                   string(p.convert ? "Приостановить" : "Обращение") + "   •   " +
                       to_string(p.teaching) + "%   /   1 зол. в мес.",
                   Mission, parish, p.convert);
        else
            text(x, 545, p.rite == c.rite ? "Общая вера с правителем" : "Для обращения нужен храм",
                 18, dim);
        if (p.division)
            action(x, 602, 485,
                   c.knows(5) ? "Примирить   /   35 зол. и 12 веры"
                              : "Примирить   /   35 зол. и 25 веры",
                   Heal, parish, true);
        text(x, 686, "Доход прихода   " + num(g.foundations(player, parish)) + " зол. в месяц", 17,
             dim);
        text(x, 729, creed.festival + "   •   " + months[creed.month] + "   ×2", 17, gold);
        action(x, 769, 485, "Церемония   /   60 зол.   •   " + cooldown(c.festival), Feast, 0,
               service);
    } else if (faithTab == 1) {
        text(42, 186, "Собор державы", 33, gold, 0, true);
        text(42, 245, creed.vow, 20);
        text(1397, 203,
             "Поддержка   " + to_string(c.support) + "%     •     Расколы   " +
                 to_string(c.schisms),
             20, c.schisms ? red7 : green, 2);
        static const string heads[] = {"Духовный наставник", "Политика короны", "Догмат веры"};
        static const string names[] = {"Миротворец", "Книжник",    "Проповедник",
                                       "Обычай",     "Терпимость", "Единоверие",
                                       "Согласие",   "Познание",   "Рвение"};
        static const string desc[] = {
            "Примирение и поддержка", "Наука +1 в месяц",        "Обращение +1 в месяц",
            "Без особых мер",         "Интеграция и примирение", "Быстрое обращение, недовольство",
            "Интеграция +1 в месяц",  "Наука +1 в месяц",        "Вера +1 в месяц"};
        for (int i = 0; i < 3; i++) {
            int y = 303 + i * 155;
            text(43, y, heads[i], 22, gold);
            text(1398, y,
                 i == 0   ? "Назначение   /   35 зол."
                 : i == 1 ? "Указ бесплатен"
                          : "Реформа   /   45 веры    •    " + cooldown(c.council),
                 17, dim, 2);
            for (int j = 0; j < 3; j++) {
                int x = 43 + j * 459;
                action(x, y + 40, 438, names[i * 3 + j],
                       i == 0   ? Cleric
                       : i == 1 ? Edict
                                : Reform,
                       j,
                       j == (i == 0   ? c.bishop
                             : i == 1 ? c.edict
                                      : c.dogma));
                text(x + 219, y + 98, desc[i * 3 + j], 17, dim, 1);
            }
        }
        text(43, 792,
             "При поддержке ниже 75% реформа ведёт к расколу. Сначала проведите церемонию или "
             "паломничество.",
             18, c.support < 75 ? gold : dim);
    } else if (faithTab == 2) {
        auto& f = g.creeds[shrine];
        int owner = g.patron(w, f.site - 1);
        for (int j = 0; j < 5; j++) {
            int y = 201 + 123 * j;
            button(
                38, y, 443, 65, g.creeds[j].name,
                [this, j] {
                    shrine = j;
                    confirmRite = -1;
                    msg.clear();
                },
                j == shrine, 22);
            text(50, y + 78, g.creeds[j].sanctuary, 17, j == c.rite ? gold : dim);
        }
        box(518, 200, 880, 602, mid);
        text(563, 239, f.sanctuary, 33, gold, 0, true);
        text(563, 302, w.lands[f.site - 1].name + "    /    " + w.states[owner].name, 20);
        text(563, 365, f.vow, 19);
        text(563, 406, f.festival + "    •    " + months[f.month], 19);
        text(563, 479, "За рубежом нужен мир и общая вера либо договор.", 18, dim);
        text(563, 513, "Возвращение в начале месяца. Награда 25–40 веры и −12 стресса.", 17, dim);
        text(563, 571,
             c.pilgrim < 0 ? "Паломничество   •   " + cooldown(c.rest)
                           : "В пути   •   " + g.creeds[c.pilgrim].sanctuary + "   /   " +
                                 cooldown(c.arrival),
             18, green);
        action(563, 620, 370, "Отправиться   /   45 зол.", Journey, shrine);
        if (shrine != c.rite)
            action(948, 620, 407, "Принять веру   /   45 веры", Adopt, shrine);
        button(563, 694, 370, 44, "Открыть приход", [this, id = f.site - 1] {
            parish = id;
            faithTab = 0;
            insideNave = false;
            msg.clear();
        });
        text(948, 707, "Смена веры вызовет раскол в храмах.", 16, dim);
    } else if (faithTab == 3) {
        text(42, 193, "Посольства веры", 32, gold, 0, true);
        auto& other = g.church.synods[envoy];
        auto& rel = g.link(player, envoy);
        int row = 0;
        for (int j = 0; j < 6; j++)
            if (j != player) {
                int y = 266 + row++ * 111;
                button(
                    42, y, 432, 60, w.states[j].name,
                    [this, j] {
                        envoy = j;
                        confirmRite = -1;
                        msg.clear();
                    },
                    envoy == j, 19);
                text(55, y + 71, w.states[j].capital ? w.states[j].faith : "Держава пала", 16, dim);
            }
        text(549, 278, w.states[envoy].name, 29, ink, 0, true);
        text(550, 340, g.creeds[other.rite].name + "    /    Отношения   " + num(rel.opinion), 20);
        text(550, 399,
             rel.pact > w.elapsed ? "Доступ паломников   •   " + cooldown(rel.pact)
                                  : "Договор не заключён",
             18, green);
        action(550, 452, 590, "Мир и проход паломников   /   30 веры", Treaty, envoy);
        text(550, 516, "Отношения от −30. Новое посольство   •   " + cooldown(c.concord), 17, dim);
        action(550, 606, 590, "Священная война   /   55 веры и 60 зол.", Crusade, envoy);
        text(550, 678, "Только против соседа другой веры. Расколы и договоры блокируют поход.", 17,
             dim);
        text(550, 714, "Бонус в бою +9%. Мир без приобретений снижает поддержку на 15.", 17, dim);
        if (c.holy >= 0)
            text(550, 779, "Идёт поход   •   " + w.states[c.holy].name, 20, gold);
    } else {
        text(40, 183, "Древо знаний", 31, gold, 0, true);
        text(1396, 193,
             c.study < 0 ? "Выберите доступную тему"
                         : g.studies[c.study].name + "    /    " + to_string(c.points) + " из " +
                               to_string(g.studies[c.study].price),
             20, green, 2);
        int xx[] = {41, 510, 510, 510, 983, 983, 983, 983, 983},
            yy[] = {422, 292, 422, 554, 250, 341, 432, 523, 614};
        pen(0x9e8453);
        for (int j = 1; j < 9; j++) {
            int k = g.studies[j].parent, midX = xx[k] + 439;
            SDL_Point path[] = {{xx[k] + 411, yy[k] + 24},
                                {midX, yy[k] + 24},
                                {midX, yy[j] + 24},
                                {xx[j], yy[j] + 24}};
            SDL_RenderDrawLines(r, path, 4);
        }
        for (int j = 0; j < 9; j++) {
            auto& tech = g.studies[j];
            bool ready = !j || c.knows(tech.parent);
            action(xx[j], yy[j], 411,
                   tech.name + (c.knows(j) ? "   •   открыто" : "   /   " + to_string(tech.price)),
                   Research, j, c.study == j);
            text(xx[j] + 205, yy[j] + 51, tech.effect, 16,
                 c.knows(j) ? green
                 : ready    ? ink
                            : dim,
                 1);
        }
        int count = 0;
        for (int j = 0; j < 120; j++)
            count += g.patron(w, j) == player && g.church.places[j].university;
        text(42, 705,
             "Университеты   " + to_string(count) + "      •      До выпуска   " +
                 to_string(100 - c.graduates) +
                 "%      •      Выпуск даёт +1 к навыку правителя до 20",
             18, gold);
        for (int j = 0; j < 3; j++)
            action(41 + 460 * j, 758, 437,
                   j == 0   ? "Дипломатия"
                   : j == 1 ? "Военное дело"
                            : "Управление",
                   Teach, j, c.focus == j);
    }
}
