bool selecting = false, testing = false;
int realm = 0, member = 0, partner = -1, scroll = 0, confirm = -1;
vector<int> demands;
string status;
string titles[4];
string file(int n) {
    string dir = "check-slots/";
    if (!testing) {
        char* p = SDL_GetPrefPath("AshenCrowns", "Campaign");
        if (!p)
            throw runtime_error(SDL_GetError());
        dir = p;
        SDL_free(p);
    }
    return dir + "crown-" + to_string(n) + ".json";
}
void slots() {
    confirm = -1;
    status.clear();
    try {
        for (int i = 0; i < 4; i++)
            titles[i] = slotTitle(file(i));
    } catch (...) {
        status = "Хранилище недоступно";
    }
}
void saveSlot(int n) {
    try {
        saveGame(file(n), w, game, {sel, timer.speed, zoom, ox, oy, timer.fraction, geo});
        titles[n] = slotTitle(file(n));
        status = "Игра сохранена";
        confirm = -1;
    } catch (...) {
        status = "Не удалось записать игру";
    }
}
void restore(int n) {
    try {
        World a(1);
        Campaign c;
        ViewState v;
        bool recovery = false;
        try {
            loadGame(file(n), a, c, v);
        } catch (const exception&) {
            loadGame(file(n) + ".bak", a, c, v);
            recovery = true;
        }
        seed = c.key;
        start(c.hero);
        for (int i = 0; i < 61; i++)
            copy_n(game.near[i], 61, c.near[i]);
        w = std::move(a);
        game = std::move(c);
        if(game.workshop.project){studio::rebind(game,w);bind26();}
        if (recovery)
            game.note(w, tr("Загружена резервная копия", "Restored backup", "Načítaná záloha"));
        preview = Campaign(seed);
        sel = v.selected;
        zoom = v.zoom;
        ox = v.x;
        oy = v.y;
        geo = v.terrain;
        timer.speed = v.speed;
        timer.fraction = v.fraction;
        timer.paused = true;
        halt = true;
        if (game.b.land)
            resetBattleCamera();
        if (game.road.mode != quest::Map)
            roadPause = true;
        dirty = true;
        status.clear();
        selecting = false;
        if (game.offer >= 2 && game.report.empty() && game.event < 0 && !game.b.land)
            council(8);
        if (game.ocean.clash.active())
            seaBattle(false);
    } catch (...) {
        status = "Слот не прочитан. Партия не изменена.";
    }
}
void home() {
    box(0, 0, W, H, 0x071618, 148);
    button(91, 36, 320, 47, tr("Главное меню", "Main menu", "Hlavná ponuka"),
           [this] { page20 = Title; });
    box(89, 101, 1262, 728, 0x111f22, 251);
    box(100, 112, 1240, 706, 0x9b7c51, 255, true);
    for (int j : {0, 1})
        for (int k : {0, 1}) {
            int x = j ? 1339 : 100, y = k ? 817 : 112;
            box(x - 4, y - 4, 9, 9, gold);
            box(j ? x - 94 : x, y, 95, 2, gold);
            box(x, k ? y - 54 : y, 2, 55, gold);
        }
    text(154, 151, "Пепельные короны", 43, gold, 0, true);
    text(156, 221,
         tr("ЭЙРАВЕЛЬ     /     2.7     •     МАСТЕРСКАЯ",
            "EIRAVEL    /    2.7    •    WORKSHOP",
            "EIRAVEL    /    2.7    •    DIELŇA"),
         16, dim);
    if (!started) {
        button(720, 168, 263, 58, "Битва   •   5 000", [this] { exercise(false); }, true, 19);
        button(994, 168, 287, 58, "Осада   •   5 000", [this] { exercise(true); }, false, 19);
        text(1001, 237, "Учения без сохранения кампании", 14, dim, 1);
    }
    button(155, 483, 433, 46, tr("Настройки   F2", "Settings   F2", "Nastavenia   F2"),
           [this] { settings19 = true; });
    box(155, 268, 1130, 1, line);
    box(646, 300, 1, 461, line);
    if (started) {
        crown(player, 155, 311, 108);
        text(286, 316, game.leaders[game.hero].name, 21, ink, 0, true);
        text(286, 359, w.states[player].name, 18, dim);
        text(286, 390,
             to_string(w.day) + "." + to_string(w.month) + "." + to_string(w.year) + "    •    " +
                 to_string(game.count(w, player)) + " земель",
             17, gold);
    } else {
        for (int i = 0; i < 6; i++)
            portrait(2 * i + i % 2, 155 + 73 * i, 324, 67);
    }
    if (!started)
        button(155, 421, 433, 57, "Морской бой   •   3D", [this] { sampleSea(); }, false, 20);
    if (started && !game.finished)
        button(155, 414, 433, 57, "Продолжить", [this] { menu = false; }, true, 22);
    button(
        155, 546, 433, 59, "Новая кампания",
        [this] {
            selecting = true;
            confirm = -1;
        },
        !started, 21);
    button(155, 624, 433, 52, "Выйти из игры", [this] { quit = true; }, false, 18);
    button(155, 755, 212, 39, music.device ? "Музыка и звук" : "Настроить звук",
           [this] { soundMenu = true; });
    button(376, 755, 212, 39, "Атлас 3D", [this] { gallery = true; }, true);
    button(155, 693, 212, 42,
           string("Детали   ") + (field.detail == 0   ? "низкие"
                                  : field.detail == 1 ? "средние"
                                                      : "высокие"),
           [this] {
               field.detail = (field.detail + 1) % 3;
               graphics(true);
           });
    button(
        376, 693, 212, 42, showFPS ? "FPS   вкл." : "FPS   выкл.",
        [this] {
            showFPS = !showFPS;
            graphics(true);
        },
        showFPS);
    text(694, 303, "Сохранения", 26, ink, 0, true);
    for (int i = 0; i < 4; i++) {
        int y = 371 + i * 91;
        box(693, y, 594, 79, mid);
        text(710, y + 8,
             i ? (tr("ГЛАВА  0", "CHAPTER  0", "KAPITOLA  0") + to_string(i)) : "АВТОСОХРАНЕНИЕ",
             13, gold);
        text(710, y + 36, titles[i].empty() ? "Пустой слот" : titles[i], 16, ink);
        if (i && started && !game.finished)
            button(
                1032, y + 20, 115, 40, confirm == i ? "Заменить?" : "Записать",
                [this, i] {
                    if (!titles[i].empty() && confirm != i)
                        confirm = i;
                    else
                        saveSlot(i);
                },
                confirm == i, 15);
        if (!titles[i].empty())
            button(
                1155, y + 20, 117, 40, confirm == 10 + i ? "Открыть?" : "Загрузить",
                [this, i] {
                    if (started && confirm != 10 + i)
                        confirm = 10 + i;
                    else
                        restore(i);
                },
                confirm == 10 + i, 15);
    }
    text(694, 749, status.empty() ? "Автосохранение первого числа каждого месяца" : status, 16,
         gold);
}
void council(int tab) {
    openPanel(tab);
    realm = tab == 5 ? player
                     : (game.war ? game.enemy
                                 : (w.lands[sel - 1].owner == player ? (player + 1) % 6
                                                                     : w.lands[sel - 1].owner));
    member = game.line.throne[realm];
    scroll = 0;
    partner = -1;
    demands.clear();
}
void seal() {
    if (game.sign(w, demands)) {
        dirty = true;
        panel = 0;
        status.clear();
    } else
        msg = "Проверьте условия и казну.";
}
void accord() {
    auto& g = game;
    int a = g.enemy;
    crown(a, 167, 234, 130);
    text(335, 234, g.leaders[g.ruler(a)].name, 28, gold, 0, true);
    text(335, 291,
         g.offer == 2   ? "«Мы складываем оружие. Назовите города»."
         : g.offer == 3 ? "«Ваша дружина разбита. Мы требуем уступки»."
         : g.offer      ? "«Пора закончить войну. Обсудим границы»."
                        : "«Печати ещё не поставлены. Слушаю вас».",
         21);
    text(335, 338,
         "В строю    " + to_string(g.troops[a]) + " из " + to_string(g.enemyStart) +
             "     /     Ваши силы    " + to_string(g.troops[player]),
         17, dim);
    box(165, 394, 1106, 1, line);
    text(167, 420, g.offer == 2 ? "Города на выбор" : "Оккупированные города", 22, ink, 0, true);
    text(851, 420, "Условия договора", 22, ink, 0, true);
    int y = 474;
    for (int id : g.options(w)) {
        auto it = find(demands.begin(), demands.end(), id);
        bool on = it != demands.end();
        button(
            167, y, 605, 51,
            (on ? "✓   " : "") + g.towns[id - 1].name + "    /    " + w.lands[id - 1].name +
                (find(g.held.begin(), g.held.end(), id) != g.held.end() ? "    •    занят"
                                                                        : "    •    уступка"),
            [this, id] {
                auto i = find(demands.begin(), demands.end(), id);
                if (i != demands.end())
                    demands.erase(i);
                else if (int(demands.size()) < game.limit(w))
                    demands.push_back(id);
            },
            on, 18);
        y += 62;
    }
    if (g.held.empty())
        text(167, 486, "У вас нет занятых городов.", 18, dim);
    text(851, 479, "Выбрано  " + to_string(demands.size()) + "  из  " + to_string(g.limit(w)), 19,
         gold);
    text(851, 524, "Перемирие    •    180 дней", 18);
    text(851, 565,
         "Выплата    •    " + to_string(demands.empty() && !g.offer ? g.peaceCost() : 0) + " зол.",
         18);
    if (g.offer == 1)
        text(851, 608, "Осталось " + to_string(g.deadline - w.elapsed) + " дн.", 17, gold);
    if (g.offer == 3 && !g.lost.empty())
        text(851, 608, "Уступить городок " + g.towns[g.lost.front() - 1].name, 18, 0xffac86);
    text(167, 675,
         "Не выбранные земли возвращаются владельцам. Последнюю землю можно "
         "получить только в отдельной войне.",
         16, dim);
    button(167, 738, 405, 52, "Подписать мир", [this] { seal(); }, true, 19);
    if (g.offer < 2)
        button(
            588, 738, 306, 52, "Продолжить войну",
            [this] {
                if (game.offer == 1) {
                    game.offer = 0;
                    game.deadline = w.elapsed + 45;
                    game.letter(w, player, game.enemy, "Условия отклонены. Война продолжается.");
                }
                panel = 0;
            },
            false, 18);
    text(918, 750, msg, 15, gold);
}
void housesView() {
    auto& g = game;
    auto& n = g.court[member];
    string jobs[] = {"Земледелие", "Плотницкое дело", "Кузнечное дело"};
    vector<int> group;
    for (int i = 0; i < int(g.court.size()); i++)
        if (g.court[i].realm == realm)
            group.push_back(i);
    int row = 0;
    for (int i : group) {
        if (row++ < scroll)
            continue;
        if (row > scroll + 7)
            break;
        auto& x = g.court[i];
        button(
            154, 306 + 58 * (row - scroll - 1), 390, 47,
            x.name + "  /  " + to_string(g.age(w, i)) + " г.  " +
                (!g.living(i)                    ? "†"
                 : i == g.line.throne[realm]     ? "• корона"
                 : i == g.next(realm)            ? "• наследник"
                 : g.line.people[i].illness >= 0 ? "• болезнь"
                 : g.line.people[i].land         ? "• вассал"
                 : x.spouse >= 0                 ? "• брак"
                                                 : ""),
            [this, i] {
                member = i;
                partner = -1;
                msg.clear();
            },
            member == i, 16);
    }
    if (scroll > 0)
        button(154, 716, 170, 40, "Назад", [this] { scroll -= 7; });
    if (scroll + 7 < int(group.size()))
        button(350, 716, 190, 40, "Дальше", [this] { scroll += 7; });
    portrait(n.house, 586, 308, 113, member);
    text(724, 303, n.name, 25, ink, 0, true);
    text(724, 346, "Дом «" + g.houses[n.house] + "»    •    Доверие " + to_string(g.trust[n.house]),
         18, gold);
    text(724, 383,
         n.spouse >= 0 ? "В браке • " + g.court[n.spouse].name
         : n.parent >= 0
             ? "Родители • " + g.court[n.parent].name + " и " +
                   (g.line.people[member].parent2 < 0 ? string("—")
                                                      : g.court[g.line.people[member].parent2].name)
             : "Свободен для брака",
         17, dim);
    string training =
        n.job < 0 ? "Нет ремесла"
                  : jobs[n.job] + (n.due ? "    •    ещё " + to_string(n.due - w.elapsed) + " дн."
                                         : "    •    освоено");
    button(1032, 301, 238, 38, "Родословная", [this] {
        treePage = 0;
        openPanel(13);
    });
    button(1032, 348, 238, 38, "Совет и тайны", [this] { openPanel(14); });
    button(1032, 396, 238, 38, "В зал 3D", [this] { dynTab(18, member); });
    if (!g.living(member)) {
        text(586, 457, "Причина смерти   /   " + g.line.people[member].cause, 19, dim);
        return;
    }
    int sick = g.line.people[member].illness;
    text(586, 452, training, 18, gold);
    if (sick >= 0)
        text(1032, 452, g.diseases[sick].name, 17, red7);
    if (realm == player) {
        int age = (w.elapsed - n.born) / 365;
        if (!n.due && age >= 5 && member != g.steward)
            for (int j = 0; j < 3; j++)
                button(
                    585 + j * 232, 497, 222, 43, jobs[j],
                    [this, j] {
                        msg = game.train(w, member, j) ? "Ученик принят на 90 дней."
                                                       : "Проверьте ремесло и казну.";
                    },
                    false, 15);
        text(585, 553,
             "Учёба 40 зол.   /   Советник даёт +2 зерна, −15 к цене стройки или "
             "+2 к урону.",
             15, dim);
        button(920, 593, 346, 44,
               w.elapsed >= g.banquet ? "Устроить пир   •   95 зол."
                                      : "До пира " + to_string(g.banquet - w.elapsed) + " дн.",
               [this] {
                   msg = game.feast(w) ? "Доверие обоих домов +15, стресс −8."
                                       : "Проверьте казну и срок до пира.";
               });
        if (age >= 18 && !n.due && n.job >= 0)
            button(
                585, 593, 300, 44, member == g.steward ? "В совете" : "Назначить советником",
                [this] { game.appoint(w, member); }, member == g.steward);
        if (age >= 18 && n.spouse < 0) {
            vector<int> list;
            for (int i = 0; i < int(g.court.size()); i++) {
                auto& other = g.court[i];
                if (g.living(i) && !g.related(member, i) && other.realm != player &&
                    other.spouse < 0 && other.sex != n.sex && w.elapsed - other.born >= 18 * 365 &&
                    w.states[other.realm].capital && (!g.war || other.realm != g.enemy))
                    list.push_back(i);
            }
            if (!list.empty()) {
                if (find(list.begin(), list.end(), partner) == list.end())
                    partner = list.front();
                auto& other = g.court[partner];
                button(585, 662, 390, 45,
                       other.name + "   /   " + w.states[other.realm].name + "   ›", [this, list] {
                           partner =
                               list[(find(list.begin(), list.end(), partner) - list.begin() + 1) %
                                    list.size()];
                       });
                button(
                    987, 662, 285, 45, "Заключить брак   •   80",
                    [this] {
                        if (game.marry(w, member, partner)) {
                            dynTab(18, member);
                            chapter = int(game.bloodline.book.size()) - 1;
                            msg = "Брачный договор на год.";
                        } else
                            msg = "Проверьте родство и казну.";
                    },
                    true);
            } else
                text(585, 667, "Свободных кандидатов пока нет.", 17, dim);
        } else if (age < 18)
            text(585, 666, "Брак и место в совете доступны с 18 лет.", 17, dim);
    } else
        text(585, 505, "Распоряжаться можно только членами своего двора.", 17, dim);
    if (n.birth)
        text(585, 664, "Пополнение в доме через " + to_string(n.birth - w.elapsed) + " дн.", 17,
             green);
    text(585, 745,
         msg.empty() ? "Казна   " + to_string(w.states[player].gold) + "    /    Советник   " +
                           (g.steward < 0 ? string("не назначен") : g.court[g.steward].name)
                     : msg,
         17, gold);
}
void palace() {
    buttons.clear();
    box(0, 0, W, H, 0x061516, 177);
    box(95, 83, 1250, 764, bg);
    box(106, 94, 1228, 742, 0xa78654, 255, true);
    auto& g = game;
    if (panel == 8) {
        text(165, 131, "Мирный договор", 31, gold, 0, true);
        if (g.offer < 2)
            button(1108, 133, 164, 43, "К карте", [this] { panel = 0; });
        accord();
        return;
    }
    string names[] = {"Дома и кланы", "Дипломатия", "Письма", "Летопись"};
    for (int i = 0; i < 4; i++) {
        int tab = i == 3 ? 9 : i + 5;
        button(
            152 + 233 * i, 130, 220, 47, names[i], [this, tab] { council(tab); }, panel == tab, 18);
    }
    button(1110, 130, 172, 47, "К карте  Esc", [this] { panel = 0; });
    if (panel == 7 || panel == 9) {
        auto& list = panel == 7 ? g.letters : g.log;
        if (list.empty())
            text(170, 245, "Гонцы ещё в пути.", 20, dim);
        for (int i = 0; i < 9 && scroll + i < int(list.size()); i++) {
            box(157, 213 + i * 55, 1114, 48, i % 2 ? bg : mid);
            text(180, 224 + i * 55, list[scroll + i], 16, ink);
        }
        if (scroll > 0)
            button(163, 745, 203, 44, "Новые", [this] { scroll -= 9; });
        if (scroll + 9 < int(list.size()))
            button(382, 745, 203, 44, "Ранее", [this] { scroll += 9; });
        if (g.war)
            button(910, 745, 350, 44, "Обсудить мир", [this] { council(8); }, true);
        return;
    }
    for (int i = 0; i < 6; i++)
        button(
            152 + i * 190, 213, 181, 48, w.states[i].name,
            [this, i] {
                realm = i;
                member = game.line.throne[i];
                msg.clear();
                scroll = 0;
            },
            realm == i, 14);
    if (panel == 5) {
        housesView();
        return;
    }
    int a = realm;
    auto& r = g.link(player, a);
    crown(a, 166, 312, 169);
    text(374, 314, g.leaders[g.ruler(a)].name, 27, gold, 0, true);
    text(374, 368,
         w.states[a].law + "   •   " + to_string(g.count(w, a)) + " земель    /    " +
             to_string(g.troops[a]) + " воинов",
         18);
    text(374, 417,
         a == player
             ? "Ваш двор"
             : "Отношение   " + num(r.opinion) + "   •   " +
                   (r.pact > w.elapsed      ? "Пакт ещё " + to_string(r.pact - w.elapsed) + " дн."
                    : r.peace > w.elapsed   ? "Перемирие"
                    : g.war && a == g.enemy ? "Война"
                                            : "Нет договора"),
         18, dim);
    if (a != player && w.states[a].capital) {
        if (g.war && a == g.enemy)
            button(168, 539, 330, 49, "Переговоры о мире", [this] { council(8); }, true);
        else {
            button(168, 539, 269, 49, "Отправить дар   •   55", [this, a] {
                msg = game.message(w, a, 0) ? "Дар принят." : "Недостаточно золота.";
            });
            if (r.pact <= w.elapsed)
                button(
                    452, 539, 357, 49,
                    r.offer > w.elapsed ? "Принять предложение" : "Предложить пакт на год",
                    [this, a] {
                        game.message(w, a, 1);
                        msg = game.link(player, a).pact > w.elapsed
                                  ? "Пакт подписан."
                                  : "Посол отказал. Повысьте доверие.";
                    },
                    true);
        }
        if (g.busy(a))
            text(838, 550, "Держава ведёт войну", 17, gold);
    }
    text(168, 623, msg.empty() ? "Пакт закрывает границу для вторжения на 365 дней." : msg, 17,
         gold);
    int y = 678;
    for (int i = 0; i < 6; i++)
        for (int j = i + 1; j < 6; j++)
            if (g.link(i, j).conflict) {
                text(168, y, w.states[i].name + "   ⚔   " + w.states[j].name, 18);
                y += 39;
            }
}
