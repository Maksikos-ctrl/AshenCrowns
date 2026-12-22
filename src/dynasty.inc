int chapter = -1, guestPage = 0, folio = 0, turnHead = 0, lesson = 0;
bool abdicate = false;
void dynTab(int n, int i) {
    openPanel(n);
    member = i;
    realm = game.court[i].realm;
    scroll = treePage = turnHead = guestPage = folio = 0;
    chapter = partner = -1;
    abdicate = false;
}
void palaceDoor() {
    dynTab(game.bloodline.wars[player].rival < 0 ? 18 : 20, game.line.throne[player]);
}
void holdFeast() {
    if (!game.feast(w)) {
        msg = "Проверьте казну и срок до пира.";
        return;
    }
    dynTab(18, game.line.throne[player]);
    chapter = int(game.bloodline.book.size()) - 1;
}
void dossier() {
    auto& g = game;
    auto& p = g.bloodline.people[member];
    auto& n = g.court[member];
    auto& s = g.line.people[member];
    int h = g.line.throne[realm], years = g.age(w, member), a = g.affection(h, member);
    bool alive = g.living(member);
    box(995, 102, 419, 805, mid);
    box(1002, 109, 405, 791, line, 255, true);
    text(1204, 125, n.name, 26, gold, 1, true);
    text(1204, 164,
         g.houses[n.house] + "   /   " + to_string(years) + " лет   /   " +
             (!alive                    ? "В памяти"
              : member == h             ? "На троне"
              : member == g.next(realm) ? "Наследник"
                                        : "Свита"),
         16, ink, 1);
    field.cameo(g, w, member, 1100, 199, 208, turnHead);
    button(1030, 279, 47, 45, "‹", [this] { turnHead = max(-12, turnHead - 4); }, false, 26);
    button(1330, 279, 47, 45, "›", [this] { turnHead = min(12, turnHead + 4); }, false, 26);
    auto row = [&](int y, string name, string value, C c = ink) {
        text(1026, y, name, 16, dim);
        text(1382, y, value, 16, c, 2);
    };
    row(423, "Характер", g.natures[p.nature]);
    row(452, "Мечта", g.goals[p.goal], gold);
    if (!alive) {
        row(498, "Кончина", s.cause);
        text(1204, 568, "Память дома хранит летопись", 17, gold, 1);
    } else {
        auto gauge = [&](int y, string name, int val, C color) {
            row(y, name, to_string(val), color);
            box(1027, y + 24, 354, 4, line);
            box(1027, y + 24, 354 * val / 100, 4, color);
        };
        gauge(486, "Здоровье", p.health, green);
        gauge(528, "Стресс", member == g.line.throne[player] ? g.stress : p.strain, red7);
        if (n.spouse >= 0 && n.spouse != h) {
            int love = g.affection(member, n.spouse);
            row(578,
                love >= 55    ? "Любовь"
                : love <= -40 ? "Вражда"
                              : "В браке",
                g.court[n.spouse].name + "   " + num(love), love >= 55 ? green : ink);
        } else if (member == h)
            row(578, "Статус", "Без супруга");
        else
            row(578, "С правителем",
                string(a <= -40                   ? "Соперничество"
                       : n.spouse == h && a >= 55 ? "Любовь"
                       : a >= 40                  ? "Дружба"
                                                  : "Знакомство") +
                    "   " + num(a),
                a < 0 ? red7 : green);
        if (p.school >= 0)
            row(610, g.schools[p.school],
                p.graduation ? to_string(max(0, p.graduation - w.elapsed)) + " дн." : "Освоено  +3",
                gold);
        else if (member != h)
            row(610, "Верность   " + to_string(s.regard), "Притязания   " + to_string(p.claim),
                p.claim >= 65 ? red7 : dim);
        else
            row(610, "Казна", to_string(w.states[realm].gold) + " зол.", gold);
        if (realm == player) {
            if (years >= 5 && years < 18 && p.school < 0) {
                text(1027, 650, "Курс на 180 дней   /   +3 к навыку", 16, gold);
                button(1026, 685, 218, 43, g.schools[lesson] + "  ›",
                       [this] { lesson = (lesson + 1) % 5; });
                button(
                    1253, 685, 129, 43, "Учить  45",
                    [this] {
                        msg = game.educate(w, player, member, lesson) ? "Обучение началось."
                                                                      : "Нужно 45 золотых.";
                    },
                    true);
            } else if (member == h) {
                button(
                    1026, 677, 356, 47,
                    g.banquet > w.elapsed ? "До пира " + to_string(g.banquet - w.elapsed) + " дн."
                                          : "Созвать пир   •   95 зол.",
                    [this] { holdFeast(); }, true);
            } else if (p.contact > w.elapsed)
                text(1204, 676, "До встречи " + to_string(p.contact - w.elapsed) + " дн.", 17, dim,
                     1);
            else {
                button(
                    1026, 680, 185, 44, "Аудиенция   20",
                    [this] {
                        msg = game.meet(w, member, 0) ? "Встреча укрепила ваши узы."
                                                      : "Нужно 20 золотых.";
                    },
                    true);
                if (years >= 18)
                    button(1220, 680, 162, 44, "Унизить", [this] {
                        if (game.meet(w, member, 1))
                            msg = "Притязания выросли на 38.";
                    });
            }
        } else
            text(1204, 678, "Приказы доступны в своём дворе", 16, dim, 1);
    }
    text(1204, 752, msg, 15, gold, 1);
    button(1026, 795, 356, 42, "Дома и браки", [this] { dynTab(5, member); });
    button(1026, 846, 356, 39, "Совет и тайны", [this] { dynTab(14, member); });
}
void audience() {
    auto& g = game;
    field.greatHall(g, w, realm, member, chapter, moment, .128 * sin(moment * .29),
                    {25, 102, 948, 612});
    box(25, 102, 948, 612, gold, 255, true);
    box(26, 647, 946, 66, 0x10191b, 231);
    if (chapter >= 0) {
        auto& e = g.bloodline.book[chapter];
        text(46, 657, g.rites[e.kind] + "    /    " + e.date, 17, gold);
        text(46, 682, e.text, 16, ink);
        button(818, 660, 132, 40, "Ко двору", [this] { chapter = -1; });
    } else {
        text(49, 665, "Тронный зал", 22, gold, 0, true);
        text(940, 669, "Выберите портрет для аудиенции", 17, ink, 2);
    }
    vector<int> guests{g.line.throne[realm]};
    for (int i = 0; i < int(g.court.size()); i++)
        if (g.living(i) && g.court[i].realm == realm && i != guests.front())
            guests.push_back(i);
    if (guestPage >= int(guests.size()))
        guestPage = 0;
    for (int k = 0; k < 8 && k + guestPage < int(guests.size()); k++) {
        int i = guests[k + guestPage], x = 26 + k * 111;
        box(x, 738, 103, 159, i == member ? 0x604731 : mid);
        field.cameo(g, w, i, x + 4, 744, 95);
        text(x + 51, 845, g.court[i].name.substr(0, g.court[i].name.find(' ')), 13, ink, 1);
        text(x + 51, 871, to_string(g.age(w, i)) + " лет", 13, gold, 1);
        box(x, 738, 103, 159, i == member ? gold : line, 255, true);
        buttons.push_back({{x, 738, 103, 159}, [this, i] {
                               int page = guestPage;
                               dynTab(18, i);
                               guestPage = page;
                           }});
    }
    if (guests.size() > 8)
        button(922, 739, 51, 157, "›", [this] { guestPage += 8; }, false, 25);
}
void annals() {
    auto& g = game;
    auto& log = g.bloodline.book;
    text(35, 111, "Летопись королевства", 28, gold, 0, true);
    text(964, 121, "Нажмите на запись, чтобы открыть зал", 16, dim, 2);
    int count = 0;
    for (int j = int(log.size()) - 1; j >= 0; j--) {
        auto& e = log[j];
        if (e.realm != realm)
            continue;
        int k = count++ - folio;
        if (k < 0)
            continue;
        if (k >= 9)
            break;
        int y = 167 + k * 74;
        bool scene = e.kind <= blood::Funeral;
        box(28, y, 945, 69, mid);
        box(28, y, 4, 69, scene ? gold : line);
        text(50, y + 11, e.date, 16, dim);
        text(205, y + 10, g.rites[e.kind], 18, gold, 0, true);
        text(50, y + 38, e.text, 16, ink);
        text(950, y + 11, scene ? "Сцена 3D  ›" : "Досье  ›", 15, scene ? gold : dim, 2);
        buttons.push_back({{28, y, 945, 69}, [this, j, scene] {
                               dynTab(18, game.bloodline.book[j].who);
                               if (scene)
                                   chapter = j;
                           }});
    }
    if (folio > 0)
        button(28, 852, 200, 45, "‹  Новее", [this] { folio -= 9; });
    if (count > folio + 9)
        button(773, 852, 200, 45, "Старше  ›", [this] { folio += 9; });
}
void struggle() {
    auto& g = game;
    auto& b = g.bloodline;
    auto& c = b.wars[realm];
    bool ours = realm == player;
    box(26, 102, 947, 325, mid);
    text(53, 122, c.rival < 0 ? "Тайный совет" : "Война за престол", 28, gold, 0, true);
    if (c.rival >= 0) {
        text(54, 174,
             g.court[c.rival].name + "   /   " + w.lands[c.land - 1].name +
                 "   /   до столкновения " + to_string(c.due - w.elapsed) + " дн.",
             19);
        text(54, 217, "Корона   " + to_string(c.loyal), 18, green);
        text(942, 217, "Мятежники   " + to_string(c.rebels), 18, red7, 2);
        box(54, 247, 888, 7, red7);
        box(54, 247, 888 * c.loyal / max(1, c.loyal + c.rebels), 7, green);
        text(54, 273,
             c.policy == 1   ? "Подкрепление отправлено"
             : c.policy == 2 ? "Послы в пути"
                             : "Оплот не платит налогов. Армия в провинции поможет короне.",
             17, dim);
        if (ours) {
            if (!c.policy) {
                button(53, 315, 285, 45, "Подкрепление  •  55", [this] {
                    abdicate = false;
                    msg = game.respond(w, player, 1) ? "Приказ отдан." : "Нужно 55 золотых.";
                });
                button(350, 315, 277, 45, "Переговоры  •  80", [this] {
                    abdicate = false;
                    msg = game.respond(w, player, 2) ? "Приказ отдан." : "Нужно 80 золотых.";
                });
            }
            button(
                642, 315, 300, 45, abdicate ? "Подтвердить отречение" : "Уступить трон",
                [this] {
                    if (!abdicate) {
                        abdicate = true;
                        msg = "Власть перейдёт к сопернику.";
                        return;
                    }
                    if (game.respond(w, player, 3)) {
                        game.line.alarm = 0;
                        dynTab(18, game.line.throne[player]);
                        chapter = int(game.bloodline.book.size()) - 1;
                    }
                },
                abdicate);
        }
        text(53, 383,
             "Раунд " + to_string(c.turn + 1) + " из 6   /   Вернитесь на карту и запустите время.",
             16, dim);
    } else {
        text(54, 181, "Корона в безопасности. Угроза мятежа растёт при низкой верности.", 19);
        text(54, 224, "При 85 очках притязаний взрослый придворный может поднять знамёна.", 18,
             dim);
        text(54, 268,
             "Сыщики снижают притязания самого опасного на 30 и следят за двором 120 дней.", 17,
             dim);
        if (ours)
            button(
                54, 333, 326, 47,
                b.spy[realm] > w.elapsed
                    ? "Дозор ещё " + to_string(b.spy[realm] - w.elapsed) + " дн."
                    : "Нанять сыщиков   •   55",
                [this] {
                    msg = game.spy(w, player) ? "Донесение в летописи."
                                              : "Проверьте казну и срок дозора.";
                },
                true);
    }
    text(27, 455, "Претенденты", 25, gold, 0, true);
    text(944, 463, "Верность               Притязания", 16, dim, 2);
    vector<int> v;
    for (int j = 0; j < int(g.court.size()); j++)
        if (g.court[j].realm == realm && j != g.line.throne[realm] && g.living(j) &&
            g.age(w, j) >= 18)
            v.push_back(j);
    stable_sort(v.begin(), v.end(),
                [&](int i, int j) { return b.people[i].claim > b.people[j].claim; });
    for (int k = 0; k < 5 && k < int(v.size()); k++) {
        int i = v[k], y = 503 + 76 * k;
        box(26, y, 947, 70, mid);
        field.cameo(g, w, i, 35, y + 4, 62);
        text(122, y + 20, g.court[i].name, 19, ink, 0, true);
        text(417, y + 22, g.goals[b.people[i].goal], 17, dim);
        text(737, y + 22, to_string(g.line.people[i].regard), 18, ink, 1);
        text(881, y + 22, to_string(b.people[i].claim), 18, b.people[i].claim >= 65 ? red7 : gold,
             1);
        buttons.push_back({{26, y, 947, 70}, [this, i] { dynTab(18, i); }});
    }
}
void dynastyView() {
    box(0, 0, W, H, bg);
    box(26, 85, 1388, 1, line);
    button(
        26, 21, 363, 48, w.states[realm].name + "   ›",
        [this] { dynTab(panel, game.line.throne[(realm + 1) % 6]); }, false, 18);
    button(420, 21, 153, 48, "Зал 3D", [this] { dynTab(18, member); }, panel == 18);
    button(583, 21, 202, 48, "Родословная", [this] { dynTab(13, member); });
    button(795, 21, 178, 48, "Летопись", [this] { dynTab(19, member); }, panel == 19);
    button(995, 21, 204, 48, "Престол", [this] { dynTab(20, member); }, panel == 20);
    button(1210, 21, 204, 48, "К карте   Esc", [this] { panel = 0; });
    if (panel == 18)
        audience();
    else if (panel == 19)
        annals();
    else
        struggle();
    dossier();
}
