int rpgMenu = 0;
bool roadPause = false, slash = false, tapped = false, brace = false, leap = false;
double chase = 1, footTimer = 0;
string answer;
void heroClear() {
    rpgMenu = 0;
    roadPause = tapped = slash = brace = leap = false;
    chase = 1;
    footTimer = 0;
    answer.clear();
}
void takeRoad() {
    heroClear();
    timer.paused = true;
    if (game.atlas.nation[player].aboard || game.atlas.destination >= 0) {
        game.note(w, "Герой в пути");
        return;
    }
    if (game.road.captive) {
        openPanel(26);
        return;
    }
    if (game.b.land) {
        if (game.adventure(w, quest::Enlist))
            halt = false;
        return;
    }
    int where = sel - 1;
    if (w.lands[where].owner != player)
        where = w.states[player].capital - 1;
    if (where != (game.road.place < 0 ? w.states[player].capital - 1 : game.road.place)) {
        road20(where);
        if (timer.paused)
            game.note(w, warning20);
        return;
    }
    if (game.adventure(w, quest::Visit, where))
        sel = where + 1;
    else
        game.note(w, "Для поездки нужно 6 золотых и своё владение.");
}
void roadAction(quest::Act act, int value = 0) {
    auto& h = game.road;
    if (!game.adventure(w, act, value)) {
        answer = "Недоступно. Проверьте стоимость, запасы и сроки.";
        h.tell(answer);
        return;
    }
    answer.clear();
    if (act == quest::Equip || act == quest::Buy) {
        if (act == quest::Buy)
            answer = "Куплено • " + game.gearNames[value];
        else
            answer = "Снаряжение изменено";
        music.play(Music::Iron, .55f);
        return;
    }
    rpgMenu = 0;
    if (act == quest::Rescue)
        panel = 0;
    if (act == quest::Leave && h.mode == quest::Map) {
        field.cam = {};
        halt = true;
        dirty = true;
    }
    if (act == quest::Enter || act == quest::Leave)
        music.play(Music::Boot);
    if (act == quest::Contest || h.trial)
        music.play(Music::Signal, .5f);
    if (act == quest::Accept || act == quest::Threat || act == quest::Submit || act == quest::Rest)
        h.tell(act == quest::Accept   ? "Поручение принято"
               : act == quest::Threat ? "Поборы • доверие падает"
               : act == quest::Rest   ? "Силы восстановлены"
               : h.trial              ? "Защитите поселение"
                                      : "Поручение исполнено");
}
string taskName(int j) {
    return game.jobs18.at(j);
}
void interact() {
    auto& h = game.road;
    if (h.mode != quest::TownWalk || h.trial)
        return;
    int n = game.contact(w, hour());
    if (n == 99) {
        roadAction(quest::Leave);
        return;
    }
    if (h.room < 0 && n >= 4 && n < 10) {
        if (h.body.horse) {
            h.tell("Спешьтесь клавишей H");
            return;
        }
        roadAction(quest::Enter, n - 4);
        return;
    }
    if (n >= 0) {
        rpgMenu = n == 1 ? 3 : 2;
        answer.clear();
        return;
    }
    h.tell(h.room >= 0 ? "Подойдите к стойке или к выходу"
                       : "Подойдите к жителю или входу под навесом");
}
void roadEvent(const SDL_Event& e) {
    auto& h = game.road;
    if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
        tapped = slash = brace = leap = false;
        roadPause = true;
    }
    if (e.type == SDL_MOUSEWHEEL)
        chase = clamp(chase - .06 * e.wheel.y, .84, 1.58);
    if (e.type == SDL_MOUSEMOTION) {
        mx = e.motion.x;
        my = e.motion.y;
        if (!rpgMenu && !roadPause && (e.motion.state & SDL_BUTTON_MMASK))
            h.body.yaw = remainder(h.body.yaw + e.motion.xrel * .006, 6.283185307);
    }
    if (e.type == SDL_MOUSEBUTTONUP) {
        if (e.button.button == SDL_BUTTON_LEFT)
            slash = false;
        if (e.button.button == SDL_BUTTON_RIGHT)
            brace = false;
    }
    if (e.type == SDL_MOUSEBUTTONDOWN) {
        if (rpgMenu) {
            if (e.button.button == SDL_BUTTON_LEFT)
                click(e.button.x, e.button.y);
            return;
        }
        if (e.button.button == SDL_BUTTON_LEFT)
            tapped = slash = true;
        if (e.button.button == SDL_BUTTON_RIGHT)
            brace = true;
    }
    if (e.type != SDL_KEYDOWN || e.key.repeat)
        return;
    auto k = e.key.keysym.sym;
    if (k == SDLK_F5 && !drill) {
        saveSlot(1);
        h.tell(status);
        return;
    }
    if (k == SDLK_F9 && !drill) {
        restore(1);
        return;
    }
    if (k == SDLK_m) {
        music.toggle();
        return;
    }
    if (rpgMenu) {
        if (k == SDLK_ESCAPE || k == SDLK_i || k == SDLK_f) {
            rpgMenu = 0;
            answer.clear();
        }
        return;
    }
    if (k == SDLK_p) {
        roadPause = !roadPause;
        tapped = slash = brace = leap = false;
        return;
    }
    if (k == SDLK_ESCAPE || k == SDLK_r) {
        if (h.trial) {
            rpgMenu = 4;
            return;
        }
        roadAction(quest::Leave);
        return;
    }
    if (k == SDLK_i) {
        rpgMenu = 1;
        answer.clear();
        tapped = slash = brace = false;
        return;
    }
    if (roadPause)
        return;
    if (k == SDLK_h)
        roadAction(quest::Mount);
    if (k == SDLK_SPACE)
        leap = true;
    if (k == SDLK_f)
        interact();
    if (h.mode == quest::Front) {
        if (k == SDLK_TAB)
            game.clash.selected = (game.clash.selected + 1) % 4;
        if (k >= SDLK_1 && k <= SDLK_3)
            roadAction(quest::Order, k - SDLK_1);
    }
}
void advanceHero(double dt, quest::Input in) {
    auto& h = game.road;
    if (roadPause || rpgMenu)
        return;
    auto& m = h.body;
    double cd = m.cool, struck = m.struck;
    bool front = h.mode == quest::Front;
    game.stride(w, in, dt);
    if (m.cool > cd)
        music.play(h.gear == 3 || h.gear == 4 ? Music::Arrow : Music::Steel, .75f);
    if (m.struck > struck) {
        double bearing = atan2(h.foeX - m.x, h.foeZ - m.z) - m.yaw;
        music.play(game.steel.riposte ? Music::Chime : Music::Iron2, .72f,
                   front ? 0 : .85 * sin(bearing));
    }
    if (m.pace > .3 && m.y <= 0 && (footTimer -= dt) <= 0) {
        music.variation(m.horse ? Music::Hoof27 : Music::Step27, m.horse ? .58f : .38f);
        footTimer = m.horse ? .76 : clamp(1.7 / m.pace, .28, .54);
    }
    if (front) {
        if (game.b.land)
            game.fight(w, dt * .35);
        if (h.mode == quest::Map) {
            halt = true;
            field.cam = {};
            timer.paused = true;
            if (!game.b.land) {
                beginCapture();
                dirty = true;
            }
        }
    } else if (h.captive)
        openPanel(26);
    else if (!h.trial) {
        timer.fraction += dt / 180.;
        if (timer.fraction >= 1) {
            timer.fraction -= 1;
            game.day(w);
            dirty = true;
            if (h.mode == quest::Map || w.lands[h.place].owner != player || game.offer ||
                game.ops.notice || game.event >= 0 || game.b.land || game.ocean.clash.active() ||
                !game.report.empty() || game.line.alarm || game.finished) {
                h.room = -1;
                h.mode = quest::Map;
                if (game.ocean.clash.active())
                    seaBattle(false);
                else if (game.ops.notice) {
                    game.ops.notice = 0;
                    openPanel(12);
                } else if (game.line.alarm)
                    openPanel(16);
            }
        }
    }
}
void heroUpdate(double dt) {
    auto keys = SDL_GetKeyboardState(nullptr);
    quest::Input in;
    in.forward = keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S];
    in.direction = in.right = keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A];
    in.turn = 2. * (keys[SDL_SCANCODE_E] + keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_Q] -
                    keys[SDL_SCANCODE_LEFT]);
    in.run = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];
    in.attack = tapped || slash || keys[SDL_SCANCODE_J];
    if (keys[SDL_SCANCODE_Z])
        in.direction = -1;
    if (keys[SDL_SCANCODE_X])
        in.direction = 0;
    if (keys[SDL_SCANCODE_C])
        in.direction = 1;
    in.guard = brace || keys[SDL_SCANCODE_K];
    in.jump = leap;
    tapped = leap = false;
    advanceHero(dt, in);
}
void roadButton(int x, int y, int width, string name, quest::Act act, int v = 0,
                bool active = false) {
    button(x, y, width, 45, name, [this, act, v] { roadAction(act, v); }, active, 17);
}
void rescueView() {
    auto& h = game.road;
    text(720, 243, "Пленение", 43, gold, 1, true);
    text(720, 332,
         "До побега " + to_string(max(0, h.captive - w.elapsed)) + " дней    •    В казне " +
             to_string(w.states[player].gold),
         21, ink, 1);
    roadButton(397, 410, 646,
               "Выкуп   /   " + to_string(max(25, 90 - h.skill[quest::Speech] / 2 - h.rep / 5)) +
                   " золота",
               quest::Rescue);
    roadButton(397, 475, 646, "Спасение   /   −10 воинов из армии от 60", quest::Rescue, 1);
    text(720, 566, answer, 17, gold, 1);
    button(397, 628, 646, 45, "Вернуться на карту и ждать", [this] { panel = 0; });
}
void satchel() {
    auto& g = game;
    auto& h = g.road;
    bool shop = rpgMenu == 3;
    box(78, 66, 1284, 798, 0x101e23, 247);
    box(89, 77, 1262, 776, 0xc0a270, 255, true);
    text(129, 109, shop ? "Кузница" : "Снаряжение", 36, gold, 0, true);
    text(560, 119,
         "Уровень " + to_string(h.level) + "    •    Опыт " + to_string(h.xp) + " / " +
             to_string(80 + 20 * h.level),
         18);
    text(1298, 119, "Казна   " + to_string(w.states[player].gold), 19, gold, 2);
    box(129, 173, 1172, 1, line);
    text(134, 191, shop ? "Покупка и экипировка" : "Выберите предмет", 21, dim);
    for (int j = 0; j < 10; j++) {
        bool have = h.bag & (1 << j), on = j < 6 ? h.gear == j : h.worn & (1 << j);
        int y = 234 + 48 * j;
        string label = g.gearNames[j];
        if (!have)
            label += shop ? "   /   " + to_string(g.gearPrice(w, j)) + " зол." : "   /   нет";
        if (have || shop)
            button(
                130, y, 333, 41, label,
                [this, have, j] { roadAction(have ? quest::Equip : quest::Buy, j); }, on);
        else
            text(145, y + 9, label, 16, dim);
        if (j < 6)
            text(485, y + 10, to_string(g.weapons[j].damage) + " урона", 16, dim);
        int x = 715;
        text(x, y + 5, g.skillNames[j], 18, ink);
        text(1293, y + 5, to_string(h.skill[j]), 17, gold, 2);
        box(x, y + 32, 577, 4, line);
        box(x, y + 32, 577 * h.skill[j] / 100, 4, gold);
    }
    text(715, 191, "Навыки    /    100", 21, dim);
    text(130, 724,
         shop ? "На складе  •  оружие " + to_string(g.stock(h.place, trade::Arms)) + "   броня " +
                    to_string(g.stock(h.place, trade::Armour)) + "   железо " +
                    to_string(g.stock(h.place, trade::Iron)) + "   дерево " +
                    to_string(g.stock(h.place, trade::Wood))
              : "Трофеи " + to_string(h.trophies) + "    •    Выиграно турниров " +
                    to_string(h.duels) + "    •    Выполнено поручений " + to_string(h.completed),
         17, green);
    text(130, 790,
         answer.empty() ? "Щит действует с мечом, топором и копьём. Навыки растут с практикой."
                        : answer,
         17, gold);
    button(1070, 776, 230, 46, "Закрыть   Esc", [this] { rpgMenu = 0; });
}
void parley() {
    using namespace quest;
    auto& h = game.road;
    int n = game.contact(w, hour());
    static const string names[] = {"Ивар",  "Лисса", "Ранор", "Сенна",
                                   "Мирен", "Вирна", "Олин",  "Кира"};
    string person = n == 0   ? "Трактирщик"
                    : n == 2 ? "Староста"
                    : n == 4 ? "Учитель"
                    : n == 5 ? "Лекарь"
                    : n == 3 ? "Распорядитель"
                             : names[(h.place + max(0, n)) % 8];
    box(180, 300, 1080, 554, 0x102126, 250);
    box(192, 312, 1056, 530, gold, 255, true);
    text(231, 344, person + "    /    " + w.lands[h.place].name, 28, gold, 0, true);
    text(231, 404,
         h.rep < -40  ? "Здесь помнят ваши поборы. Восстановите доброе имя на турнире."
         : h.rep > 12 ? "Вас здесь знают. Купцы готовы уступить в цене."
                      : "Давайте обсудим дела нашей общины.",
         19);
    if (n == 4 || n == 5)
        button(230, 455, 975, 46,
               n == 4 ? "Изучать карты   /   18 монет"
                      : "Помочь лекарю и вылечиться   /   18 монет",
               [this, n] { decree(n == 4 ? age::Lecture : age::Treat); });
    else if (n == 0)
        roadButton(230, 455, 975, "Перевязка и пополнение стрел   /   14 золота", Rest);
    else if (n == 3)
        roadButton(230, 455, 975,
                   "Турнир   •   3 раунда   /   взнос 12   /   приз 90   •   ожидание " +
                       to_string(max(0, h.nextTrial - w.elapsed)) + " дн.",
                   Contest);
    else
        text(230, 464,
             "Лояльность   " + to_string(w.lands[h.place].loyalty) + "%      Преступность   " +
                 to_string(game.civic[h.place].crime) + "%",
             19, dim);
    int task = h.job ? h.job : game.contract(w);
    string label = h.job ? "Выполнить   •   " : "Взять поручение   •   ";
    label += taskName(task);
    if (h.job)
        label += "     /     " + w.lands[h.target].name + "    +" + to_string(h.reward);
    if (h.job || h.nextJob <= w.elapsed)
        roadButton(230, 524, 975, label, h.job ? Submit : Accept);
    else
        text(230, 536, "Новое поручение через " + to_string(h.nextJob - w.elapsed) + " дн.", 18,
             dim);
    if (h.job)
        roadButton(230, 588, 975, "Отказаться от поручения   /   −4 репутации", Decline);
    else
        roadButton(230, 588, 975, "Взыскать поборы   /   +25 золотых, −12 репутации", Threat);
    text(230, 679,
         answer.empty()
             ? "За пределы города можно выйти через карту. Хлеб берётся из торгового обоза."
             : answer,
         17, gold);
    button(230, 752, 975, 46, "Попрощаться   Esc", [this] { rpgMenu = 0; });
}
void heroView() {
    auto& g = game;
    auto& h = g.road;
    auto& m = h.body;
    bool front = h.mode == quest::Front;
    static const string sites[] = {"Таверна", "Кузница", "Рынок", "Ристалище", "Школа", "Лазарет"};
    if (front) {
        field.cam.x = m.x;
        field.cam.z = m.z;
        field.cam.yaw = m.yaw;
        field.cam.pitch = .28;
        field.cam.distance = (m.horse ? 8.2 : 6.7) * chase;
        field.draw(g.b, player, g.enemy, w, g, hour());
    } else
        field.roam(g, w, moment, hour(), chase);
    if (rpgMenu == 1 || rpgMenu == 3) {
        satchel();
        return;
    }
    if (rpgMenu == 2) {
        parley();
        return;
    }
    if (rpgMenu == 4) {
        box(355, 297, 730, 305, bg, 247);
        text(720, 341, "Покинуть поединок?", 26, gold, 1, true);
        button(412, 427, 616, 46, "Продолжить", [this] { rpgMenu = 0; });
        button(412, 495, 616, 46, "Сдаться   /   потерять 5 репутации", [this] {
            auto& h = game.road;
            h.trial = 0;
            h.rep = max(-100, h.rep - 5);
            h.body = {};
            rpgMenu = 0;
        });
        return;
    }
    box(0, 0, W, 82, 0x112025, 237);
    box(0, 81, W, 1, gold);
    text(27, 10, g.leaders[g.hero].name + "   /   " + to_string(h.level), 21, ink, 0, true);
    box(28, 48, 248, 9, line);
    box(28, 48, 248 * h.health / 100, 9, 0xc75048);
    box(28, 63, 248, 6, line);
    box(28, 63, int(2.48 * m.stamina), 6, green);
    text(720, 8,
         front          ? "Личный бой"
         : h.trial == 1 ? "Турнир   /   раунд " + to_string(h.round)
         : h.trial      ? "Поединок"
         : h.room >= 0  ? sites[h.room]
                        : w.lands[h.place].name,
         25, gold, 1, true);
    if (h.trial) {
        box(568, 55, 304, 8, line);
        box(568, 55, 304 * h.foeHP / (45 + 17 * h.round), 8, 0xda6651);
    } else
        text(720, 49,
             front ? "Свои   " + to_string(g.b.men[player]) + "    /    Враг   " +
                         to_string(g.b.men[g.enemy]) + "    •    Лично   " + to_string(h.kills)
                   : dial(hour()) + "    •    Репутация   " + num(h.rep),
             16, ink, 1);
    text(1406, 11,
         g.gearNames[h.gear] + ((h.gear == 3 || h.gear == 4) ? "   × " + to_string(h.arrows) : ""),
         21, gold, 2);
    text(1406, 47, m.block ? "Защита" : m.horse ? "В седле" : "Пешком", 16, ink, 2);
    if (front || h.trial) {
        auto& du = g.steel;
        box(28, 114, 329, 139, bg, 226);
        text(45, 126, du.title() + "   /   " + to_string(du.merit), 17, gold, 0, true);
        text(45, 160,
             "Серия   " + to_string(du.combo) + " / 3     Парирования   " + to_string(du.parries),
             16, ink);
        string side[] = {"Z   слева", "X   центр", "C   справа"};
        text(45, 192, du.riposte ? "Контрудар   ЛКМ" : "Удар врага    " + side[du.wind], 18,
             du.riposte         ? green
             : h.foeTime <= .24 ? red7
                                : gold);
        box(45, 228, 288, 5, line);
        box(45, 228, int(288 * clamp(h.foeTime / 1.27, 0., 1.)), 5, h.foeTime <= .21 ? red7 : gold);
        if (m.struck > 0)
            text(720, 350,
                 du.riposte      ? "ПАРИРОВАНО"
                 : du.lastDamage ? "−" + to_string(du.lastDamage)
                                 : "БЛОК",
                 22, gold, 1, true);
        if (du.combo >= 2 && m.hit > 0)
            text(720, 470, "×" + to_string(du.combo), 24, gold, 1, true);
        C cross = m.hit > 0 ? red7 : gold;
        box(709, 430, 23, 2, cross);
        box(720, 419, 2, 23, cross);
        if (m.struck > 0)
            box(0, 82, W, 9, red7);
    } else if (h.room < 0) {
        box(23, 105, 347, 109, bg, 218);
        text(40, 119, "Улица мастеров", 18, gold);
        text(40, 151, "Слева   Таверна / Рынок / Школа", 16);
        text(40, 179, "Справа  Кузница / Турнир / Лазарет", 16);
        if (h.job) {
            box(838, 105, 578, 84, bg, 222);
            text(1398, 118, taskName(h.job) + "   •   " + w.lands[h.target].name, 17, gold, 2);
            text(1398, 153,
                 "Осталось " + to_string(h.deadline - w.elapsed) + " дн.    /    " +
                     to_string(h.reward) + " зол.",
                 16, ink, 2);
        }
    }
    int n = g.contact(w, hour());
    string prompt = front                  ? "Tab   Отряд " + to_string(g.clash.selected + 1) +
                                                 "     1   Охват     2   Щиты     3   Натиск"
                    : h.trial              ? "ЛКМ  Атака      ПКМ  Блок      Z X C  Направление"
                    : n >= 10 && n != 99   ? "F    Заговорить"
                    : n == 99              ? "F    Выйти"
                    : h.room < 0 && n >= 4 ? "F    " + sites[n - 4]
                    : n >= 0               ? "F    Поговорить"
                    : h.room >= 0          ? "Подойдите к стойке    /    Esc  Выход"
                                           : "F    Взаимодействие";
    if (roadPause)
        prompt = "Пауза    /    P  Продолжить";
    else if (h.show > 0)
        prompt = h.notice;
    box(365, 796, 710, 51, 0x111f22, 231);
    box(365, 796, 710, 1, gold);
    text(720, 809, prompt, 18, gold, 1);
    box(0, 872, W, 58, 0x101d20, 240);
    text(720, 890,
         "WASD   Ходьба      Q / E   Поворот      Shift   Бег      Пробел   Прыжок      H   Конь   "
         "   I   Вещи      P   Пауза      Esc   Назад",
         17, ink, 1);
}
