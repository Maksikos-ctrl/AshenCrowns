static constexpr C red7 = 0xff9080;
void crown(int a, int x, int y, int size) {
    int i = game.line.throne[a];
    portrait(game.court[i].house, x, y, size, i);
}
void precipitation(const Climate& sky) {
    if (sky.kind == 4) {
        box(0, 0, W, H, 0xffac40, 23);
        for (int j = 0; j < 140; j++)
            box(int(fmod(j * 123.7 + moment * 54, W)),
                int(H * .42 + fmod(j * 27 + 12 * sin(moment + j) + 21, H * .58)), 3, 2, 0xffe6af,
                121);
        return;
    }
    if (sky.kind < 1 || sky.kind > 3)
        return;
    bool rain = sky.kind == 1;
    int count = sky.storm ? 747 : sky.kind == 3 ? 990 : 389;
    for (int i = 1; i <= count; i++) {
        double depth = .54 + (i % 13) * .062;
        double time = moment * depth;
        int x = int(fmod(i * 373 + time * (sky.wind * 6.4 + 16) + sin(i + time) * 15 + 21, W));
        int y = int(fmod(i * 991 + time * (rain ? 697 : 99), H));
        if (rain) {
            pen(0xc9dcec, int(91 * depth));
            SDL_RenderDrawLine(r, x, y, x + int(depth * sky.wind * .155), y + int(14 * depth));
        } else
            box(x, y, 1 + int(depth * 2), 1 + int(depth * 2), 0xf5ffff, int(166 * depth));
    }
    if (sky.storm) {
        double phase = fmod(moment, 12.);
        if (phase > 2 && phase < 2.31)
            box(0, 0, W, H, 0xe2edff, int(76 * sin((phase - 2) * 10)));
    }
}
string skyName(Climate s) {
    return s.name + "  " + num(s.degrees) + " °C";
}
int treePage = 0, plaguePage = 0;
void lineView() {
    auto& g = game;
    auto& l = g.line;
    auto& n = g.court[member];
    auto& s = l.people[member];
    buttons.clear();
    box(0, 0, W, H, 0x051216, 195);
    box(76, 53, 1288, 818, bg);
    box(86, 63, 1268, 798, 0x9f8052, 255, true);
    text(137, 101, "Королевский двор", 30, gold, 0, true);
    button(
        617, 102, 200, 45, "Родословная",
        [this] {
            panel = 13;
            msg.clear();
        },
        panel == 13);
    button(
        827, 102, 203, 45, "Совет и тайны",
        [this] {
            panel = 14;
            msg.clear();
        },
        panel == 14);
    button(1041, 102, 243, 45, "К списку двора", [this] {
        panel = 5;
        msg.clear();
    });
    box(138, 172, 1142, 1, line);
    auto selectKin = [this](int i) {
        member = i;
        realm = game.court[i].realm;
        scroll = treePage = 0;
        msg.clear();
    };
    auto card = [&](int i, int x, int y, int width, string role) {
        if (i < 0)
            return;
        auto& p = g.court[i];
        box(x, y, width, 103, mid);
        box(x, y, 4, 103, l.throne[p.realm] == i ? gold : w.states[p.realm].color);
        portrait(p.house, x + 11, y + 12, 78, i);
        text(x + 100, y + 12, role, 14, gold);
        text(x + 100, y + 36, p.name, 16, ink, 0, true);
        text(x + 100, y + 64,
             (g.living(i) ? string("") : "†  ") + to_string(g.age(w, i)) + " лет   •   " +
                 g.houses[p.house],
             14, dim);
        buttons.push_back({{x, y, width, 103}, [selectKin, i] { selectKin(i); }});
    };
    int h = l.throne[realm], heir = g.next(realm);
    if (panel == 13) {
        text(138, 193, w.states[realm].name, 21, gold, 0, true);
        text(540, 198,
             "На троне   " + g.court[h].name + "    /    Наследник   " +
                 (heir >= 0 ? g.court[heir].name : "боковая ветвь"),
             17);
        if (n.parent >= 0) {
            box(716, 314, 2, 122, line);
            box(505, 311, 421, 2, line);
            card(n.parent, 314, 250, 366, "Родитель");
            card(s.parent2, 748, 250, 366, "Родитель");
        } else
            text(720, 293, "Сведения о предках не сохранились", 18, dim, 1);
        box(716, 440, 2, 144, line);
        if (n.spouse >= 0) {
            box(553, 447, 333, 2, line);
            card(n.spouse, 748, 395, 366, "В браке");
        }
        card(member, n.spouse >= 0 ? 314 : 537, 395, 366,
             !g.living(member) ? s.cause
             : member == h     ? "На троне"
             : member == heir  ? "Наследник"
                               : "Член семьи");
        vector<int> kids;
        for (int j = 0; j < int(g.court.size()); j++)
            if (g.court[j].parent == member || l.people[j].parent2 == member)
                kids.push_back(j);
        if (kids.empty())
            text(720, 605, "Детей пока нет", 18, dim, 1);
        else {
            int count = min(3, int(kids.size()) - treePage);
            int left = 720 - (count * 383) / 2;
            box(left + 184, 560, 383 * (count - 1) + 1, 2, line);
            for (int j = 0; j < count; j++) {
                int x = left + j * 383;
                box(x + 184, 560, 2, 39, line);
                int child = kids[j + treePage];
                card(child, x, 590, 366,
                     child == heir        ? "Наследник"
                     : g.court[child].sex ? "Дочь"
                                          : "Сын");
            }
            if (kids.size() > 3)
                button(1040, 712, 220, 38, "Другие дети", [this, kids] {
                    treePage = treePage + 3 < int(kids.size()) ? treePage + 3 : 0;
                });
        }
        button(780, 712, 205, 38, "В зал 3D", [this] { dynTab(18, member); });
        text(140, 727, "Нажмите на портрет, чтобы перейти к этому родственнику.", 16, dim);
        if (realm == player && member != h && g.living(member))
            button(
                919, 776, 360, 48, member == heir ? "Первый в очереди" : "Назначить наследником",
                [this] {
                    msg = game.nominate(w, member) ? "Прежний наследник затаил обиду."
                                                   : "Уже первый в очереди.";
                },
                true);
        text(140, 786,
             msg.empty() ? "Без указа наследует старший живой ребёнок. Затем "
                           "очередь переходит к родне."
                         : msg,
             16, gold);
        return;
    }
    card(member, 139, 207, 423, w.states[realm].name);
    text(603, 211, "Лояльность   " + to_string(s.regard) + " / 100", 20,
         s.regard < 35 ? red7 : gold);
    text(603, 255, s.memory.empty() ? "Личных обид нет" : s.memory, 17, dim);
    text(1001, 211, "Казна   " + to_string(w.states[player].gold), 18, gold);
    if (!g.living(member)) {
        text(140, 374, "Запись в летописи   /   " + s.cause, 22);
        return;
    }
    string names[] = {"Маршал", "Казначей", "Канцлер", "Тайный советник", "Лекарь"};
    string bonuses[] = {"+2 к удару", "+2 с города", "+10 к переговорам", "Защита и интриги",
                        "Меньше смертей"};
    for (int k = 0; k < 5; k++) {
        int y = 345 + 65 * k, i = g.office(k);
        box(137, y, 607, 58, mid);
        text(152, y + 6, names[k], 17, gold);
        text(152, y + 30, bonuses[k], 14, dim);
        text(348, y + 16, i >= 0 ? g.court[i].name : "Вакансия", 16);
        button(
            570, y + 8, 158, 42, i == member ? "Снять" : "Назначить",
            [this, k] {
                msg = game.appointRole(w, member, k) ? "Состав совета изменён."
                                                     : "Нужен взрослый подданный без короны.";
            },
            i == member);
    }
    text(141, 686, "Каждая должность стоит 8 зол. в месяц. Снятие с поста обижает.", 15, dim);
    int id = s.land ? s.land : sel;
    if (!s.land &&
        (w.lands[id - 1].owner != player || id == w.states[player].capital || g.baron(id) >= 0)) {
        for (auto& p : w.lands)
            if (p.owner == player && p.id != w.states[player].capital && g.baron(p.id) < 0) {
                id = p.id;
                break;
            }
    }

    button(788, 346, 486, 44,
           (s.land ? "Отозвать лен   /   " : "Даровать лен   /   ") + w.lands[id - 1].name,
           [this, id] {
               msg = game.grant(w, member, id)
                         ? "Права на землю изменились."
                         : "Выберите свою свободную землю вне столицы и взрослого "
                           "подданного.";
           });
    button(788, 402, 486, 44, "Поднести дар   −50    /    лояльность +22", [this] {
        msg = game.scheme(w, member, 0) ? "Дар принят." : "Проверьте возраст, лояльность и казну.";
    });
    for (int k = 1; k <= 2; k++)
        button(788, 458 + (k - 1) * 56, 486, 44,
               k == 1 ? "Шантаж   −50" : "Подготовить покушение   −150", [this, k] {
                   msg = game.scheme(w, member, k)
                             ? "План запущен. Итог появится в летописи."
                             : "Нужна взрослая цель, свободные агенты и золото.";
               });
    text(790, 576,
         l.target >= 0 ? "Цель   " + g.court[l.target].name + "   /   осталось " +
                             to_string(l.due - w.elapsed) + " дн."
         : l.nextPlot > w.elapsed
             ? "Агенты вернутся через " + to_string(l.nextPlot - w.elapsed) + " дн."
             : "Шанс успеха " + to_string(g.plotChance()) + "%   /   60 дней подготовки",
         16, dim);
    if (l.conspirator >= 0) {
        button(
            788, 622, 486, 47,
            "Угроза " + to_string(l.threat) + "%   •   " + g.court[l.conspirator].name +
                "   /   Уладить −75",
            [this] {
                msg = game.scheme(w, game.line.conspirator, 3) ? "Заговор распущен."
                                                               : "Недостаточно золота.";
            },
            true);
    } else
        text(790, 639, "Явных угроз короне нет", 17, green);
    text(140, 731,
         "Вассал получает 15% налогов лена. При лояльности ниже 30 он удерживает "
         "45%. Заговор возможен ниже 35.",
         16, dim);
    text(140, 785,
         msg.empty() ? "Для смены персонажа откройте список двора. Провал "
                       "внешней интриги разрывает пакт."
                     : msg,
         17, gold);
}
void healthView() {
    auto& g = game;
    auto& l = g.line;
    buttons.clear();
    box(0, 0, W, H, bg, 190);
    box(110, 75, 1220, 780, bg);
    box(120, 85, 1200, 760, 0xaa8952, 255, true);
    text(167, 121, "Земская управа", 30, gold, 0, true);
    button(1108, 123, 155, 42, "К карте", [this] { panel = 0; });
    int h = l.throne[player];
    auto& s = l.people[h];
    portrait(g.court[h].house, 167, 197, 107, h);
    text(303, 196, g.court[h].name + "   /   " + to_string(g.age(w, h)) + " лет", 23, ink, 0, true);
    text(303, 239,
         s.illness < 0 ? "Здоровье в порядке"
                       : g.diseases[s.illness].name + "   •   исход через " +
                             to_string(s.recovery - w.elapsed) + " дн.",
         17, s.illness < 0 ? green : red7);
    text(303, 273,
         g.office(4) < 0 ? "Место лекаря свободно"
                         : "Лекарь при дворе   /   " + g.court[g.office(4)].name,
         16, dim);
    button(
        900, 211, 362, 49,
        l.medicine > w.elapsed ? "Лечение ещё " + to_string(l.medicine - w.elapsed) + " дн."
                               : "Лечить державу   •   −80",
        [this] {
            msg = game.cure(w) ? "На 90 дней снижена смертность среди жителей и при дворе."
                               : "Нужно 80 золота и завершённый курс лечения.";
        },
        l.medicine > w.elapsed);
    text(166, 341, "ОЧАГИ БОЛЕЗНЕЙ", 15, gold);
    text(650, 341, "ПОГИБЛО", 15, gold);
    text(795, 341, "ОСТАЛОСЬ", 15, gold);
    vector<int> ids;
    for (int a : {1, 0})
        for (int i = 0; i < 60; i++)
            if (l.place[i].illness >= 0 && int(w.lands[i].owner == player) == a)
                ids.push_back(i);
    if (ids.empty())
        text(167, 426, "Врачи не сообщают о новых очагах.", 21, green);
    if (plaguePage >= int(ids.size()))
        plaguePage = 0;
    for (int j = plaguePage; j < min(int(ids.size()), plaguePage + 5); j++) {
        int i = ids[j], y = 375 + (j - plaguePage) * 54;
        auto& d = l.place[i];
        auto& p = w.lands[i];
        box(160, y, 1102, 49, mid);
        text(173, y + 11, p.name + "    /    " + g.diseases[d.illness].name, 17,
             p.owner == player ? ink : dim);
        text(651, y + 11, to_string(d.toll), 17, red7);
        text(797, y + 11, to_string(d.until - w.elapsed) + " дн.", 17);
        if (p.owner == player)
            button(
                977, y + 5, 267, 39,
                d.lockdown > w.elapsed ? "Закрыто до выздоровления" : "Карантин   −30",
                [this, i] {
                    msg = game.contain(w, i) ? "Земля закрыта. Распространение остановлено."
                                             : "Проверьте казну и статус карантина.";
                },
                false, 15);
        else
            text(986, y + 11, w.states[p.owner].name, 15, dim);
    }
    if (ids.size() > 5)
        button(1030, 660, 230, 39, "Другие земли", [this] { plaguePage += 5; });
    text(166, 665,
         "Смерти в ваших землях за месяц   " + to_string(l.casualties) +
             "     /     за прошлый   " + to_string(l.lastLoss),
         18, gold);
    text(166, 718,
         "Карантин вдвое снижает потери, останавливает заражение соседей и "
         "лишает город пошлин.",
         17, dim);
    text(166, 772,
         msg.empty() ? "Лечение действует 90 дней. Лекаря можно назначить через "
                       "Дома → Совет и тайны."
                     : msg,
         17, green);
}
