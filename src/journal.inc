int tab25 = 0, friend25 = 0, job25 = 0, place25 = 0, leaf25 = 0;
bool paused25 = true;
double shot25 = 0, until25 = 0;
string tip25;
void open25() {
    if (menu || settings19 || cinema >= 0 || page20 != Closed || game.road.mode != quest::Map ||
        game.b.land || game.road.fallen || game.road.captive || game.atlas.nation[player].aboard ||
        game.ocean.clash.active() || game.atlas.destination >= 0 || modal())
        return;
    place25 = clamp(sel - 1, 0, 59);
    if (travel) {
        if (game.trek.meeting || speaker21 >= 0)
            return;
        place25 = clamp(game.trek.home, 0, 59);
        close21();
    }
    paused25 = timer.paused;
    openPanel(34);
    tab25 = game.book.maze.tiles.empty() ? 0 : 4;
    shot25 = moment;
    until25 = 0;
    leaf25 = 0;
    music.play(Music::Leaf, .55);
}
void close25() {
    panel = 0;
    timer.paused = paused25;
    dirty = true;
}
void hint25(string s) {
    tip25 = s;
    until25 = moment + 3.4;
}
void do25(lore::Action a, int n = 0, int j = 0) {
    auto& b = game.book;
    if (!b.perform(game, w, a, n, j)) {
        hint25(tr("Условия пока не выполнены", "Requirements not met", "Podmienky nie sú splnené"));
        return;
    }
    until25 = 0;
    if (a == lore::Move)
        return;
    music.play(a == lore::Interact ? Music::Gavel : Music::Leaf, .5);
    shot25 = moment;
    if (!b.pages.empty() && a != lore::Enter && a != lore::Flee && a != lore::Cancel &&
        a != lore::Craft && a != lore::Equip && a != lore::Interact)
        hint25(b.pages.back().line[lang]);
}
bool input25(const SDL_Event& e) {
    if (e.type == SDL_QUIT)
        return false;
    bool key = e.type == SDL_KEYDOWN && !e.key.repeat;
    int k = key ? e.key.keysym.sym : 0;
    if (panel != 34) {
        if (k == SDLK_F8) {
            open25();
            return true;
        }
        return false;
    }
    if (e.type == SDL_MOUSEMOTION) {
        mx = e.motion.x;
        my = e.motion.y;
    }
    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
        click(e.button.x, e.button.y);
    if (k == SDLK_F8 || k == SDLK_ESCAPE)
        close25();
    if (key && tab25 == 4 && !game.book.maze.tiles.empty()) {
        if (k == SDLK_w || k == SDLK_UP)
            do25(lore::Move, 0);
        if (k == SDLK_d || k == SDLK_RIGHT)
            do25(lore::Move, 1);
        if (k == SDLK_s || k == SDLK_DOWN)
            do25(lore::Move, 2);
        if (k == SDLK_a || k == SDLK_LEFT)
            do25(lore::Move, 3);
        if (k == SDLK_e)
            do25(lore::Interact);
    }
    return true;
}
void wrap25(int x, int y, string s, int size, int limit, C c = ink) {
    istringstream words(s);
    string row, word;
    int n = 0;
    while (words >> word) {
        int len =
            count_if(word.begin(), word.end(), [](unsigned char v) { return (v & 192) != 128; });
        if (n && n + len > limit) {
            text(x, y, row, size, c);
            y += size + 10;
            row.clear();
            n = 0;
        }
        if (n)
            row += " ";
        row += word;
        n += len + 1;
    }
    text(x, y, row, size, c);
}
void export25() {
    try {
        auto dir = utf8Path(file(1)).parent_path();
        filesystem::create_directories(dir);
        string name;
        for (int i = 1; i <= 10000; i++) {
            name = "chronicle-" + to_string(w.year) + "-" + to_string(i) + ".html";
            if (!filesystem::exists(dir / name))
                break;
            if (i == 10000)
                throw runtime_error("limit");
        }
        game.book.publish(game, w, dir / name, lang);
        hint25(tr("В папке сохранений — ", "Saved next to saves — ", "V priečinku hier — ") + name);
    } catch (const exception&) {
        hint25(tr("Ошибка записи", "Export failed", "Chyba zápisu"));
    }
}
void tale25() {
    auto& b = game.book;
    auto& lib = lore::library();
    if (b.tale < 0 || b.act == 3) {
        text(58, 205, tr("Книга судеб", "Book of fates", "Kniha osudov"), 41, gold, 0, true);
        wrap25(60, 285,
               tr("Выберите историю. Между главами вас ждут поручения и походы.",
                  "Choose a story. Travel and take contracts between chapters.",
                  "Vyber si príbeh. Medzi kapitolami ťa čakajú výpravy a úlohy."),
               21, 44, dim);
        for (int i = 0; i < 5; i++) {
            int y = 391 + i * 82;
            auto& t = lib.tales[i];
            if (!b.outcomes[i])
                button(
                    58, y, 555, 64, "0" + to_string(i + 1) + "     " + t.name[lang],
                    [this, i] { do25(lore::Begin, i); }, false, 23);
            else
                text(72, y + 12, t.name[lang] + "   •   " + to_string(b.outcomes[i]) + "/3", 22,
                     green);
        }
        if (b.tale >= 0) {
            box(716, 646, 670, 187, bg, 235);
            text(746, 666, lib.tales[b.tale].name[lang], 22, gold);
            wrap25(746, 708, lib.tales[b.tale].finale[b.ending][lang], 20, 53);
        }
        return;
    }
    auto& t = lib.tales[b.tale];
    auto& s = t.scenes[b.act];
    text(55, 196, t.name[lang] + "    /    " + to_string(b.act + 1) + " • 3", 20, dim);
    text(55, 256, s.title[lang], 31, gold, 0, true);
    wrap25(55, 330, s.prose[lang], 23, 42);
    if (!b.ready(game)) {
        bool sea = b.tale == 2 && b.act == 1;
        wrap25(55, 596,
               b.act == 2 ? tr("Завершите новый заказ и вернитесь к совету.",
                               "Finish a contract and return to the council.",
                               "Dokonči zákazku a vráť sa k rade.")
               : sea      ? tr("Проведите день в море или продайте груз. Откройте F7 на карте.",
                               "Spend a day at sea or sell cargo. Use F7 on the map.",
                               "Stráv deň na mori alebo predaj náklad. Na mape stlač F7.")
                          : tr("Добудьте реликвию в руинах.", "Recover a relic from the ruins.",
                               "Získaj relikviu v ruinách."),
               21, 44, gold);
        button(
            55, 736, 545, 57,
            sea          ? tr("К карте", "Return to map", "Mapa")
            : b.act == 1 ? tr("В руины", "To the ruins", "Do ruín")
                         : tr("К заказам", "Contracts", "Zákazky"),
            [this, sea] {
                if (sea)
                    close25();
                else
                    tab25 = game.book.act == 1 ? 4 : 1;
            },
            true, 20);
        return;
    }
    text(55, 574,
         game.skillNames[s.skill] + "   " + to_string(b.check(game)) + " / " +
             to_string(s.threshold),
         21, b.check(game) >= s.threshold ? green : gold);
    button(55, 626, 555, 64, s.left[lang], [this] { do25(lore::Answer); }, true, 20);
    button(
        55, 710, 555, 64, s.right[lang] + "   +18", [this] { do25(lore::Answer, 1); }, false, 19);
    text(55, 796,
         tr("Провал −3 к мандату   •   Сделка +2 к коррупции",
            "Failure −3 mandate   •   Deal +2 corruption",
            "Neúspech −3 mandát   •   Dohoda +2 korupcia"),
         17, dim);
}
void party25() {
    auto& b = game.book;
    auto& lib = lore::library();
    int i = friend25;
    auto& p = lib.people[i];
    auto& f = b.bonds[i];
    for (int j : {-1, 1})
        button(j < 0 ? 55 : 550, 192, 60, 48, j < 0 ? "<" : ">", [this, j] {
            friend25 = (friend25 + j + 24) % 24;
            shot25 = moment;
            until25 = 0;
        });
    text(330, 195, p.name + "    " + to_string(i + 1) + " / 24", 28, gold, 1, true);
    text(55, 275,
         lib.jobs[p.job][lang] + "    •    " +
             (f.romance        ? tr("Любовь", "Love", "Láska")
              : f.trust <= -10 ? tr("Соперник", "Rival", "Súper")
              : f.trust >= 35  ? tr("Друг", "Friend", "Priateľ")
                               : tr("Знакомство", "Acquaintance", "Známosť")) +
             "    " + to_string(f.trust),
         22, green);
    wrap25(55, 347, p.story[lang], 24, 41);
    wrap25(55, 454,
           f.sworn ? p.resolution[lang]
                   : tr("Личная просьба — ", "Personal request — ", "Osobná prosba — ") +
                         lib.goods[p.job][lang] + "   × " + to_string(b.bag[p.job]),
           21, 44, gold);
    button(
        55, 563, 268, 54, tr("Поддержать", "Encourage", "Povzbudiť") + "  +14",
        [this, i] { do25(lore::Talk, i); }, f.talk != w.elapsed, 18);
    button(
        336, 563, 274, 54, tr("Уязвить", "Insult", "Uraziť") + "  −18",
        [this, i] { do25(lore::Talk, i, 1); }, false, 18);
    button(
        55, 635, 555, 49,
        f.party ? tr("Исключить из отряда", "Dismiss", "Prepustiť")
                : tr("Принять в отряд · доверие 10", "Recruit · trust 10", "Prijať · dôvera 10"),
        [this, i] { do25(lore::Invite, i); }, f.party, 18);
    if (!f.sworn)
        button(
            55, 697, 555, 49,
            tr("Передать предмет спутнику", "Deliver to party member",
               "Odovzdať predmet členovi družiny"),
            [this, i] { do25(lore::Personal, i); }, false, 18);
    else
        button(
            55, 697, 555, 49,
            f.romance ? tr("Расстаться", "Part ways", "Rozísť sa")
                      : tr("Признаться · доверие 55", "Confess love · trust 55",
                           "Vyznať lásku · dôvera 55"),
            [this, i] { do25(lore::Court, i); }, false, 18);
    text(55, 781,
         tr("Один разговор в день с каждым спутником", "One conversation per person per day",
            "Jeden rozhovor denne s každou osobou"),
         18, dim);
    box(723, 730, 654, 98, bg, 235);
    text(750, 744, tr("Отряд", "Party", "Družina") + "   " + to_string(b.party()) + " / 4", 18,
         gold);
    string names;
    for (int j = 0; j < 24; j++)
        if (b.bonds[j].party)
            names += lib.people[j].name + "      ";
    text(750, 779, names, 22);
}
void orders25() {
    auto& b = game.book;
    auto& lib = lore::library();
    bool active = b.order.id >= 0;
    auto offers = b.offers(game, w);
    text(56, 189,
         active ? tr("Действующий договор", "Current contract", "Aktívna zmluva")
                : tr("Доска поручений", "Notice board", "Nástenka"),
         36, gold, 0, true);
    text(1375, 200, tr("Выполнено", "Completed", "Splnené") + "    " + to_string(b.completed), 20,
         green, 2);
    for (int i = 0; i < 4; i++) {
        auto v = active ? b.order : offers[i];
        auto& q = lib.contracts[v.id];
        int x = 54 + (i % 2) * 680, y = 267 + (i / 2) * 274;
        box(x, y, 650, 250, mid);
        box(x, y, 5, 250, i == 0 ? gold : line);
        text(x + 26, y + 19, w.lands[v.town].name + "    /    " + lib.groups[q.group][lang], 18,
             dim);
        text(x + 26, y + 60, q.name[lang], 23, gold);
        string target = q.type < 6 || q.type == 11 || q.type == 12 ? lib.goods[q.item][lang]
                        : q.type == 6  ? tr("Подземелье", "Dungeon", "Podzemie")
                        : q.type == 7  ? tr("Замок", "Castle", "Hrad")
                        : q.type == 14 ? tr("Сундук", "Chest", "Truhlica")
                        : q.type == 8  ? tr("Поединок", "Duel", "Súboj") + " (RPG)"
                        : q.type == 9
                            ? tr("Морская победа", "Naval victory", "Námorné víťazstvo") + " F7"
                        : q.type == 10 ? tr("Продажа", "Sale", "Predaj") + " F7"
                                       : tr("Улов", "Catch", "Úlovok") + " F7";
        text(x + 26, y + 109,
             target + "    " + to_string(max(0, b.taskValue(game, v.id) - v.base)) + " / " +
                 to_string(q.amount) + "     •     " + to_string(v.due - w.elapsed) +
                 tr(" дн.", " days", " dní") + "     •     +" + to_string(q.reward),
             20);
        if (active) {
            button(
                x + 26, y + 173, 280, 50, tr("Сдать", "Deliver", "Odovzdať"),
                [this] { do25(lore::Finish); }, true, 19);
            button(
                x + 325, y + 173, 280, 50, tr("Отказаться  −3", "Cancel  −3", "Zrušiť  −3"),
                [this] { do25(lore::Cancel); }, false, 18);
            text(753, 289, tr("Как выполнить", "How to complete", "Ako splniť"), 25, gold);
            wrap25(753, 356,
                   q.type < 6 ? tr("Заготовьте товары в разделе «Ремёсла». Сдача расходует запасы.",
                                   "Produce these goods under Trades. Delivery consumes them.",
                                   "Vyrob tovar v časti Remeslá. Pri odovzdaní sa spotrebuje.")
                              : tr("Засчитываются действия после принятия заказа. Для похода "
                                   "откройте руины, для плавания выйдите на карту и нажмите F7.",
                                   "Only new actions count. For an expedition go to Ruins. For "
                                   "sailing use F7 on the map.",
                                   "Počítajú sa iba nové činy. Pre výpravu otvor Ruiny. Na plavbu "
                                   "stlač F7 na mape."),
                   20, 49);
            break;
        }
        button(
            x + 26, y + 173, 260, 48, tr("Принять", "Accept", "Prijať"),
            [this, i] { do25(lore::Accept, i); }, i == 0, 18);
    }
    text(56, 833,
         tr("Первый заказ зависит от нужд державы. Список меняется каждую неделю.",
            "The first request reflects national needs. Offers refresh weekly.",
            "Prvá úloha závisí od potrieb ríše. Ponuka sa mení týždenne."),
         18, dim);
}
void trade25() {
    auto& b = game.book;
    auto& lib = lore::library();
    text(52, 189, tr("Мастерская", "Workshop", "Dielňa"), 34, gold, 0, true);
    for (int i = 0; i < 12; i++) {
        int x = 52 + (i % 2) * 315, y = 274 + (i / 2) * 88;
        button(
            x, y, 297, 68, lib.jobs[i][lang] + "    " + to_string(b.ranks[i]) + "/10",
            [this, i] { job25 = i; }, job25 == i, 18);
    }
    int j = job25, rank = b.ranks[j];
    box(711, 185, 670, 640, mid);
    text(746, 210, lib.goods[j][lang] + "    × " + to_string(b.bag[j]), 28, gold);
    int input = j == 2 ? 0 : j == 4 || j == 10 ? 1 : -1;
    string cost = to_string((input < 0 ? 6 : 3) - 2 * (rank >= 2) - (rank >= 5)) +
                  tr(" зол.", " gold", " zl.");
    if (input >= 0)
        cost += "  +  " + lib.goods[input][lang];
    text(746, 267, cost + "     /     " + tr("раз в день", "once per day", "raz denne"), 19);
    button(
        746, 315, 595, 56,
        b.lastWork == w.elapsed
            ? tr("Отдых до завтра", "Rest until tomorrow", "Odpočinok do zajtra")
            : tr("За работу", "Work", "Pracovať"),
        [this, j] { do25(lore::Craft, j); }, b.lastWork != w.elapsed, 20);
    string effects[] = {"+1", "−2", "+1 ×", "+18 XP", "−1", "+25 XP", "+1 ×", "+2", "+2 ♥", "+1 ×"};
    for (int i = 0; i < 10; i++) {
        int x = 746 + 297 * (i / 5), y = 411 + 53 * (i % 5);
        text(x, y, to_string(i + 1) + "  " + lib.methods[i][lang], 17, i < rank ? green : ink);
        text(x + 261, y, effects[i], 16, gold, 2);
    }
    button(
        746, 711, 595, 57,
        tr("Изучить    /    очков ", "Learn    /    points ", "Naučiť sa    /    body ") +
            to_string(b.points(game)),
        [this, j] { do25(lore::Train, j); }, b.points(game) > 0 && rank < 10, 19);
    text(53, 835,
         tr("На карте дайте времени пройти, чтобы снова работать и говорить со спутниками.",
            "Let time pass on the map before working or talking again.",
            "Pred ďalšou prácou či rozhovorom nechaj na mape plynúť čas."),
         18, dim);
}
void ruins25() {
    auto& b = game.book;
    auto& m = b.maze;
    auto& lib = lore::library();
    if (m.tiles.empty()) {
        text(78, 215, w.lands[place25].name, 42, gold, 0, true);
        string titles[] = {tr("Подземелье", "Dungeon", "Podzemie"),
                           tr("Заброшенный замок", "Abandoned castle", "Opustený hrad")};
        for (int i = 0; i < 2; i++) {
            int x = 78 + 660 * i;
            box(x, 338, 604, 364, mid);
            for (int a = 0; a < 15; a++)
                for (int k = 0; k < 6; k++) {
                    int h = i ? (a % 5 == 1 ? 6 : a % 2 + 3) : int(2 + 2 * cos(.78 * a) + 1);
                    if (k < h)
                        box(x + 126 + a * 24, 535 - k * 25, 22, 23, i ? 0x997c56 : 0x567475);
                }
            text(x + 302, 366,
                 tr("Побед", "Cleared", "Vyčistené") + "   " + to_string(b.history[i]), 18, ink, 1);
            button(
                x + 44, 598, 516, 61, titles[i], [this, i] { do25(lore::Enter, i, place25); },
                i == 0, 21);
        }
        text(78, 769,
             tr("Один трофей в день. Здоровье должно быть выше 10. Уйти можно в любой момент.",
                "One trophy per day. Health must exceed 10. You may retreat at any time.",
                "Jedna trofej denne. Zdravie musí byť nad 10. Ustúpiť môžeš kedykoľvek."),
             20, dim);
        return;
    }
    text(49, 184, w.lands[m.origin].name + "   /   " + lib.foes[m.foe][lang], 27, gold);
    for (int i = 0; i < 117; i++) {
        int x = 47 + 60 * (i % 13), y = 262 + 60 * (i / 13);
        char v = m.tiles[i];
        box(x, y, 58, 58, v == '#' ? 0x21353e : 0x49625e);
        if (i == m.pos) {
            box(x, y, 58, 58, gold, 255, true);
            box(x + 2, y + 2, 54, 54, gold, 255, true);
        }
        if (v != '#' && v != '.')
            text(x + 29, y + 11, string(1, v), 24, v == 'G' || v == '!' ? 0xffab8b : gold, 1);
        if (i == m.pos)
            box(x + 15, y + 45, 28, 5, ink);
    }
    text(47, 825,
         tr("! Ловушка      ? Загадка      $ Сундук      G Страж      * Осколок",
            "! Trap      ? Riddle      $ Chest      G Guard      * Shard",
            "! Pasca      ? Hádanka      $ Truhlica      G Stráž      * Úlomok"),
         18, dim);
    char v = m.tiles[m.pos];
    int seed = m.seed % 4;
    if (v == '?') {
        wrap25(880, 233, lib.questions[seed][lang], 21, 38);
        string a[] = {tr("Флейта", "Flute", "Flauta"), tr("Яма", "Hole", "Jama"),
                      tr("Огонь", "Fire", "Oheň"), tr("Река", "River", "Rieka")};
        for (int i = 0; i < 4; i++)
            button(
                880, 372 + 54 * i, 488, 46, a[i], [this, i] { do25(lore::Interact, i); }, false,
                18);
    } else if (v == 'G') {
        text(880, 263, lib.foes[m.foe][lang] + "   HP " + to_string(m.hp), 22, gold);
        string a[] = {tr("Выпад", "Lunge", "Výpad"), tr("Финт", "Feint", "Finta"),
                      tr("Удар щитом", "Shield bash", "Úder štítom")};
        for (int i = 0; i < 3; i++)
            button(
                880, 360 + 62 * i, 488, 50, a[i], [this, i] { do25(lore::Interact, i); },
                b.bonus(0) > 0 && i == m.foe % 3, 19);
    } else {
        text(880, 275, tr("Движение", "Move", "Pohyb") + "    WASD", 24, gold);
        wrap25(880, 343,
               tr("Найдите стража и заберите реликвию. После победы нажмите E.",
                  "Find the guardian. Claim the relic with E after the fight.",
                  "Nájdi strážcu. Po boji vezmi relikviu klávesom E."),
               21, 37);
        if (v == '$' || v == '*' || v == 'X')
            button(
                880, 486, 488, 52, tr("Забрать", "Take", "Vziať") + "    E",
                [this] { do25(lore::Interact); }, true, 20);
    }
    for (int i = 0; i < 4; i++)
        button(
            1065 + (i == 1   ? 115
                    : i == 3 ? -115
                             : 0),
            610 + (i == 0 ? 0 : 60), 108, 49, string(1, "WDSA"[i]),
            [this, i] { do25(lore::Move, i); }, false, 21);
    button(
        880, 758, 488, 50, tr("Отступить", "Retreat", "Ustúpiť"), [this] { do25(lore::Flee); },
        false, 18);
}
void relics25() {
    auto& b = game.book;
    auto& lib = lore::library();
    text(52, 176,
         tr("Сокровищница", "Treasures", "Poklady") + "    /    " + to_string(b.legacy) +
             tr(" памятников", " memorials", " pamätníkov"),
         30, gold, 0, true);
    for (int i = 0; i < 50; i++) {
        int x = 52 + (i % 5) * 269, y = 249 + (i / 5) * 54;
        if (!b.found[i]) {
            box(x, y, 254, 45, mid, 125);
            text(x + 126, y + 10, to_string(i + 1), 17, line, 1);
        } else if (b.found[i] == 2)
            text(x + 126, y + 12, lib.relics[i][lang], 16, green, 1);
        else
            button(
                x, y, 254, 45, lib.relics[i][lang], [this, i] { do25(lore::Equip, i); },
                b.relic == i, 15);
    }
    if (b.relic >= 0) {
        text(52, 814,
             lib.relics[b.relic][lang] + "    /    " + lib.jobs[b.relic % 12][lang] + "   +" +
                 to_string(2 + b.relic / 12),
             21, gold);
        button(
            813, 805, 569, 49,
            tr("Отдать реликвию для памятника  −40", "Dedicate relic to a monument  −40",
               "Venovať relikviu na pamätník  −40"),
            [this] { do25(lore::Monument, game.book.relic); }, false, 18);
    } else
        text(52, 815,
             tr("Побеждайте стражей в руинах, чтобы открыть реликвии.",
                "Defeat guardians in the ruins to find relics.",
                "Poraz strážcov v ruinách a získaj relikvie."),
             19, dim);
}
void log25() {
    auto& b = game.book;
    auto& lib = lore::library();
    int n = int(b.pages.size());
    leaf25 = clamp(leaf25, 0, max(0, (n - 1) / 7));
    text(50, 185, tr("Летопись", "Chronicle", "Kronika"), 33, gold, 0, true);
    for (int i = 0; i < 7 && n > leaf25 * 7 + i; i++) {
        auto& e = b.pages[n - 1 - leaf25 * 7 - i];
        int y = 265 + i * 74;
        text(50, y, to_string(e.year) + "  /  +" + to_string(e.day), 16, dim);
        wrap25(216, y, e.line[lang], 17, 70);
    }
    button(50, 807, 106, 46, "<", [this] { leaf25--; });
    button(168, 807, 106, 46, ">", [this] { leaf25++; });
    text(312, 816, to_string(leaf25 + 1) + " / " + to_string(max(1, (n + 6) / 7)), 19, dim);
    button(
        504, 807, 418, 46, tr("Сохранить в HTML", "Export HTML", "Export HTML"),
        [this] { export25(); }, true, 18);
    box(969, 182, 418, 669, mid);
    text(1000, 204, tr("Репутация", "Reputation", "Povesť"), 23, gold);
    for (int i = 0; i < 13; i++) {
        int y = 267 + i * 42 + (i >= 6 ? 19 : 0);
        int value = i < 6 ? b.favor[i] : b.social[i - 6];
        text(999, y, i < 6 ? w.states[i].name : lib.groups[i - 6][lang], 17);
        text(1355, y, to_string(value), 18, value < 0 ? gold : green, 2);
    }
}
void legendsView() {
    auto& b = game.book;
    if (tab25 == 0 || tab25 == 2) {
        field.audience25(moment, max(0., moment - shot25), tab25 == 2 ? friend25 : max(0, b.tale));
        box(0, 0, 670, H, bg, 247);
        box(669, 0, 2, H, gold, 165);
    } else
        box(0, 0, W, H, bg);
    box(0, 0, W, 147, bg);
    box(0, 146, W, 2, gold, 130);
    text(42, 19, tr("Легенды и хроники", "Legends & Chronicles", "Legendy a kroniky"), 32, gold, 0,
         true);
    text(1155, 28,
         tr("Уровень ", "Level ", "Úroveň ") + to_string(game.road.level) + "     /     HP " +
             to_string(game.road.health) + "     /     " + to_string(w.states[player].gold) +
             tr(" зол.", " gold", " zl."),
         19, ink, 2);
    button(
        1198, 20, 200, 43, tr("На карту", "Map", "Mapa") + "    Esc", [this] { close25(); }, false,
        17);
    string tabs[] = {tr("Истории", "Stories", "Príbehy"),     tr("Заказы", "Contracts", "Zákazky"),
                     tr("Спутники", "Companions", "Družina"), tr("Ремёсла", "Trades", "Remeslá"),
                     tr("Руины", "Ruins", "Ruiny"),           tr("Реликвии", "Relics", "Relikvie"),
                     tr("Хроника", "Chronicle", "Kronika")};
    for (int i = 0; i < 7; i++)
        button(
            42 + i * 195, 85, 186, 45, tabs[i],
            [this, i] {
                if (!game.book.maze.tiles.empty() && i != 4) {
                    hint25(tr("Сначала выйдите из руин", "Leave the ruins first",
                              "Najprv opusti ruiny"));
                    return;
                }
                tab25 = i;
                shot25 = moment;
                until25 = 0;
                music.play(Music::Leaf, .4);
            },
            tab25 == i, 18);
    switch (tab25) {
    case 0:
        tale25();
        break;
    case 1:
        orders25();
        break;
    case 2:
        party25();
        break;
    case 3:
        trade25();
        break;
    case 4:
        ruins25();
        break;
    case 5:
        relics25();
        break;
    case 6:
        log25();
        break;
    }
    box(0, 872, W, 58, 0x0b1920);
    text(720, 887,
         until25 > moment ? tip25
                          : tr("Время остановлено    •    F8 вернуться",
                               "Time paused    •    F8 return", "Čas stojí    •    F8 návrat"),
         18, until25 > moment ? gold : dim, 1);
}
