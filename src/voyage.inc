int tab24 = 0, chartTile = 107, plan24 = 1, merchant24 = 0, selected24 = 0;
double orbit24 = 0, zoom24 = 1, hint24 = 0;
bool stopped24 = false, paused24 = true;
string notice24;
void tell24(string s) {
    notice24 = s;
    hint24 = 3.1;
}
void voyage24() {
    if (menu || settings19 || cinema >= 0 || page20 != Closed || game.road.mode != quest::Map ||
        game.b.land || game.road.fallen || game.road.captive || game.atlas.nation[player].aboard ||
        game.ocean.clash.active() || game.atlas.destination >= 0)
        return;
    if (travel) {
        if (game.trek.meeting || speaker21 >= 0 || !game.coastal(w, travel->near)) {
            tell21(tr("Нужен прибрежный город", "Travel to a coastal town",
                      "Choď do pobrežného mesta"));
            return;
        }
        game.passage.home = travel->near;
        close21();
    }
    if (modal() || !w.states[player].capital)
        return;
    paused24 = timer.paused;
    openPanel(33);
    stopped24 = false;
    tab24 = 0;
    hint24 = 0;
    zoom24 = 1;
    orbit24 = game.passage.scene==blue::Helm ? -.49 : 0.;
    chartTile = game.passage.cell();
    game.passage.stream();
}
void close24() {
    panel = 0;
    timer.paused = paused24;
    dirty = true;
    if (game.b.land) {
        halt = true;
        sel = game.b.land;
        resetBattleCamera();
    } else if (game.ocean.clash.active())
        seaBattle(false);
    else if (!modal() && game.offer >= 2)
        council(8);
    else if (!modal() && game.line.alarm)
        openPanel(16);
}
void order24(blue::Action a, int n = 0) {
    using namespace blue;
    auto& p = game.passage;
    if (!p.act(game, w, a, n)) {
        tell24(a == Hook   ? tr("Сблизьтесь до 19 м", "Close within 19 m", "Priblíž sa na 19 m")
               : a == Foot ? tr("Идите к корме  •  S", "Walk aft  •  S", "Choď na kormu  •  S")
               : a == Dig  ? tr("Подойдите к сундуку", "Get closer to the chest", "Príď k truhlici")
               : a == Return ? tr("Подойдите к берегу", "Approach the coast", "Priblíž sa k brehu")
                             : tr("Проверьте порт, припасы и условия",
                                  "Check port, supplies and requirements",
                                  "Skontroluj prístav, zásoby a podmienky"));
        return;
    }
    if (a == Foot || a == Attack || a == Travel || a == Return || a == Recall || a == Retreat ||
        a == Hook) {
        tab24 = 0;
        orbit24 = 0;
        zoom24 = 1;
        stopped24 = false;
    }
    if (a != Strike)
        tell24(a == Fish ? tr("Улов  +", "Catch  +", "Úlovok  +") + to_string(p.harvest)
                         : tr("Приказ выполнен", "Order carried out", "Príkaz splnený"));
    music.play(a == Strike ? Music::Iron : a == Return ? Music::Landing : Music::Bell, .4);
}
void tick24(double dt, double turn, double ahead) {
    using namespace blue;
    moment += dt;
    hint24 -= dt;
    if (stopped24 || tab24)
        return;
    auto& p = game.passage;
    int before = p.scene, victory = p.wins, mutiny = p.mutinies;
    if (p.step(game, w, dt, turn, ahead)) {
        game.day(w);
        if (w.day == 1 && !testing)
            saveSlot(0);
        if (game.finished || game.b.land || game.event >= 0 || !game.report.empty() ||
            game.ocean.clash.active() || game.offer >= 2 || game.road.captive || game.line.alarm) {
            close24();
            return;
        }
    }
    if (before == Fight && p.scene == Helm) {
        tell24(victory != p.wins ? tr("Победа", "Victory", "Víťazstvo")
                                 : tr("Флот отступил", "Fleet withdrew", "Ústup flotily"));
        music.play(victory != p.wins ? Music::Victory : Music::Defeat, .6);
    }
    if (p.mutinies != mutiny)
        tell24(tr("Бунт! Груз потерян", "Mutiny! Cargo lost", "Vzbura! Strata nákladu"));
    if (p.scene == Fight && !p.battle.empty() && p.pace < dt){
        const auto& me=p.battle.front();
        int voices=3;
        for(auto& boat:p.battle)if(boat.flash==4){
            music.spatial(Music::Guns27,boat.x-me.x,boat.z-me.z,orbit24,.62f);
            if(!--voices)break;
        }
    }
}
void move24(double dt) {
    auto k = SDL_GetKeyboardState(nullptr);
    if (!tab24)
        orbit24 += (k[SDL_SCANCODE_Q] - k[SDL_SCANCODE_E]) * dt;
    tick24(min(.1, dt), (k[SDL_SCANCODE_D] - k[SDL_SCANCODE_A]) * (game.passage.scene == blue::Helm?-1:1),
           k[SDL_SCANCODE_W] - k[SDL_SCANCODE_S]);
}
bool input24(const SDL_Event& e) {
    using namespace blue;
    if (e.type == SDL_QUIT)
        return false;
    bool key = e.type == SDL_KEYDOWN && !e.key.repeat;
    if (panel != 33) {
        if (key && e.key.keysym.sym == SDLK_F7) {
            voyage24();
            return true;
        }
        return false;
    }
    auto& p = game.passage;
    if (e.type == SDL_MOUSEMOTION) {
        mx = e.motion.x;
        my = e.motion.y;
    }
    if (e.type == SDL_MOUSEWHEEL)
        zoom24 = clamp(zoom24 - e.wheel.y * .08, .68, 1.45);
    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
        int x = e.button.x, y = e.button.y;
        if (tab24 == 1 && x >= 48 && x < 1056 && y >= 258 && y < 678)
            chartTile = (x - 48) / 42 + 24 * ((y - 258) / 42);
        else if (!tab24 && p.scene == Board && x < 1070 && y > 147)
            order24(Strike);
        else
            click(x, y);
    }
    if (!key)
        return true;
    int c = e.key.keysym.sym;
    if (c == SDLK_ESCAPE || c == SDLK_F7) {
        if (tab24 && c == SDLK_ESCAPE)
            tab24 = 0;
        else
            close24();
        return true;
    }
    if(c==SDLK_F3 && p.scene==Helm && p.shore()==107){
     int k=p.home;
     if(k<0||w.lands[k].owner!=player){
       k=w.states[player].capital-1;
       for(int a=0;a<60;a++)if(w.lands[a].owner==player&&game.coastal(w,a)){k=a;break;}
     }
     close24();
     if(k>=0&&!modal()){sel=k+1;walkOut();}
     return true;
   }
   if (c == SDLK_m) {
        tab24 = tab24 == 1 ? 0 : 1;
        chartTile = p.cell();
    }
    if (tab24)
        return true;
    if (c == SDLK_SPACE)
        stopped24 = !stopped24;
    if (c == SDLK_f)
        order24(p.scene == Board   ? Strike
                : p.scene == Fight ? Hook
                : p.scene == Shore ? Dig
                                   : Return);
    if (c == SDLK_b)
        order24(Foot);
    if (c == SDLK_x)
        p.throttle = 0;
    return true;
}
void passageView() {
    using namespace blue;
    auto& p = game.passage;
    auto& h = p.land[p.cell()];
    auto label = [&](const Name& n) { return n[lang]; };
    static const Name tabs[] = {
        {"Море", "Sea", "More"},           {"Карта", "Chart", "Mapa"},
        {"Верфь", "Shipyard", "Lodenica"}, {"Команда", "Crew", "Posádka"},
        {"Торговля", "Trade", "Obchod"},   {"Колония", "Colony", "Kolónia"}};
    static const Name scenes[] = {{"У штурвала", "At the helm", "Pri kormidle"},
                                  {"Палуба", "Deck", "Paluba"},
                                  {"Каюта", "Cabin", "Kajuta"},
                                  {"Высадка", "Beach", "Pobrežie"},
                                  {"Сражение", "Fleet action", "Námorná bitka"},
                                  {"Абордаж", "Boarding", "Abordáž"}};
    static const Name nations[] = {{"Лотарры", "Lotarri", "Lotarri"},
                                   {"Дома Ассана", "Assani", "Assani"},
                                   {"Устья Реи", "Reian Delta", "Delta Rei"},
                                   {"Лига Варро", "Varro League", "Liga Varro"},
                                   {"Князья Сиоры", "Sioran Princes", "Kniežatá Siory"},
                                   {"Стражи Айлана", "Ailan Guard", "Stráž Ailanu"},
                                   {"Ваш флаг", "Your banner", "Tvoja vlajka"},
                                   {"Свободный порт", "Free port", "Slobodný prístav"}};
    static const Name goods[] = {{"Тростник → сахар", "Cane → sugar", "Trstina → cukor"},
                                 {"Бобы → какао", "Beans → cocoa", "Bôby → kakao"},
                                 {"Лист → чай", "Leaves → tea", "Listy → čaj"},
                                 {"Коконы → шёлк", "Cocoons → silk", "Kukly → hodváb"},
                                 {"Кора → корица", "Bark → cinnamon", "Kôra → škorica"},
                                 {"Зёрна → кофе", "Beans → coffee", "Zrná → káva"}};
    static const Name ranks[] = {{"Юнга", "Deckhand", "Plavčík"},
                                 {"Боцман", "Boatswain", "Lodník"},
                                 {"Капитан", "Captain", "Kapitán"},
                                 {"Коммодор", "Commodore", "Komodor"},
                                 {"Вице-адмирал", "Vice admiral", "Viceadmirál"},
                                 {"Адмирал", "Admiral", "Admirál"}};
    static const Name jobs[] = {
        {"Штурман", "Navigator", "Navigátor"}, {"Плотник", "Carpenter", "Tesár"},
        {"Лекарь", "Surgeon", "Lekár"},        {"Канонир", "Gunner", "Delostrelec"},
        {"Рыбак", "Fisher", "Rybár"},          {"Моряк", "Sailor", "Námorník"}};
    static const string names[] = {"Orin", "Lysa", "Toren", "Mae", "Kell", "Iven",
                                   "Mara", "Rook", "Neri",  "Hal", "Sava", "Fenn"};
    static constexpr C dye[] = {0xd3815f, 0x378886, 0xae5264, 0xba944e,
                                0x7261a7, 0x618e5c, 0x2da8a2, 0x8597ab};
    auto owner = [&](int a) {
        return a < 0 ? tr("Вольный берег", "Unclaimed coast", "Voľný breh") : label(nations[a]);
    };
    auto pane = [&](int x, int y, int width, int height) {
        box(x, y, width, height, 0x0d222c, 237);
        box(x, y, width, height, 0x526265, 255, true);
    };
    auto bar = [&](int x, int y, string title, int amount, int maxval) {
        text(x, y, title, 17, dim);
        text(x + 277, y, to_string(amount), 17, ink, 2);
        box(x, y + 30, 277, 5, 0x29414a);
        box(x, y + 30, clamp(amount * 277 / maxval, 0, 277), 5,
            amount * 4 < maxval ? 0xe1795c : 0x62c5b0);
    };
    auto action = [&](int y, string title, Action a, int v = 0, bool light = false) {
        button(1097, y, 295, 44, title, [this, a, v] { order24(a, v); }, light, 17);
    };
    auto info = [&](int y, string title, int n) {
        text(1102, y, title, 17, dim);
        text(1386, y, to_string(n), 18, gold, 2);
    };
    auto& model = fleet()[p.kind];
    if (!tab24)
        field.tide24(p, moment, orbit24, zoom24);
    else
        box(0, 0, W, H, 0x10232f);
    box(0, 0, W, 82, 0x0a1c26);
    box(0, 80, W, 2, 0xb38a51);
    // Wind rose
    for (int j = 0; j < 16; j++) {
        double a = j * .392699;
        pen(j % 4 ? 0x618685 : gold);
        SDL_RenderDrawLine(r, 51 + int(cos(a) * 19), 40 + int(sin(a) * 19),
                           51 + int(cos(a) * (j % 4 ? 23 : 29)),
                           40 + int(sin(a) * (j % 4 ? 23 : 29)));
    }
    pen(gold);
    SDL_RenderDrawLine(r, 51, 40, 51 + int(21 * cos(p.wind())), 40 - int(21 * sin(p.wind())));
    text(98, 13, tr("За горизонтом", "Beyond the Horizon", "Za obzorom"), 31, gold, 0, true);
    text(99, 51,
         label(ranks[p.rank()]) + "   /   " + to_string(p.renown) + "   •   " + label(model.name),
         16, dim);
    text(503, 16, tr("Казна", "Gold", "Zlato"), 16, dim);
    text(503, 40, to_string(w.states[player].gold), 23, gold);
    text(666, 16, tr("Припасы", "Food", "Zásoby"), 16, dim);
    text(666, 40, to_string(p.food), 23, ink);
    text(819, 16, tr("Мораль", "Morale", "Morálka"), 16, dim);
    text(819, 40, to_string(p.morale()) + "%", 23, ink);
    text(973, 16, to_string(w.day) + " / " + to_string(w.month) + " / " + to_string(w.year), 16,
         dim);
    text(973, 41,
         p.storm() ? tr("Шторм", "Storm", "Búrka")
                   : tr("Попутный ветер", "Sea breeze", "Morský vietor"),
         19, p.storm() ? 0xf59575 : green);
    button(1238, 19, 167, 45, tr("Назад   Esc", "Back   Esc", "Späť   Esc"), [this] {
        if (tab24)
            tab24 = 0;
        else
            close24();
    });
    for (int j = 0; j < 6; j++)
        button(
            26 + 174 * j, 100, 166, 43, label(tabs[j]),
            [this, j] {
                tab24 = j;
                chartTile = game.passage.cell();
            },
            tab24 == j, 17);
    pane(1076, 100, 336, 755);
    if (tab24)
        pane(26, 162, 1029, 693);
    int region = tab24 == 1 ? chartTile : p.cell();
    auto& site = p.land[region];
    text(1102, 125,
         "№ " + to_string(region + 241) + "   /   " +
             (region % 24 < 12 ? tr("Эрвена", "Ervena", "Ervena") : tr("Тайру", "Tairu", "Tairu")),
         18, gold);
    text(1102, 158, site.seen ? owner(site.owner) : tr("Неизвестно", "Uncharted", "Neznáme"), 22,
         ink, 0, true);
    box(1099, 203, 289, 1, line);
    if (tab24 == 0) {
        text(1101, 225, label(scenes[p.scene]), 26, gold, 0, true);
        bar(1102, 280, tr("Корпус", "Hull", "Trup"), p.hull, model.hp);
        bar(1102, 330, tr("Паруса", "Sails", "Plachty"), p.sails, 100);
        bar(1102, 380, tr("Мачты", "Masts", "Sťažne"), p.mast, 100);
        if (p.scene == Helm) {
            info(434, tr("Ход, %", "Throttle, %", "Výkon, %"), int(100 * p.throttle));
            info(469, tr("Эскорт", "Escort", "Eskorta"), p.guard);
            action(513, tr("На палубу   B", "Walk deck   B", "Na palubu   B"), Foot);
            action(566, tr("Высадиться   F", "Land   F", "Vylodiť sa   F"), Return, 0,
                   p.shore() >= 0);
            action(619, tr("Рыбалка", "Fish", "Loviť ryby"), Fish);
            action(672, tr("Охота на пиратов", "Hunt pirates", "Lov pirátov"), Attack);
            action(725,
                   p.patent > w.elapsed ? tr("Каперство", "Privateer", "Korzár")
                                        : tr("Пиратство", "Pillage", "Plieniť"),
                   Attack, 1);
            action(778, tr("Буксир домой  •  32", "Tow home  •  32", "Odťah domov  •  32"), Recall);
            // Relative course and the nine nearest soundings
            pane(26, 663, 187, 190);
            for (auto& d : p.tiles) {
                int a = 119 + int((d.x - p.x) * .89), b = 757 - int((d.z - p.z) * .89);
                if (abs(a - 119) > 76 || abs(b - 757) > 78)
                    continue;
                int s = int(.82 * d.radius);
                box(a - s, b - s, s * 2, s * 2,
                    p.land[d.id].owner < 0 ? 0xc7bb88 : dye[p.land[d.id].owner]);
            }
            box(115, 753, 9, 9, ink);
            pen(gold);
            SDL_RenderDrawLine(r, 119, 757, 119 + int(24 * cos(p.heading)),
                               757 - int(24 * sin(p.heading)));
        } else if (p.scene == Fight) {
            info(441, tr("В строю", "Afloat", "Na vode"),
                 count_if(p.battle.begin(), p.battle.end(), [](auto& b) { return b.hp > 0; }));
            action(491, tr("Сблизиться", "Close in", "Priblížiť sa"), Patrol, 1);
            action(544, tr("Держать дистанцию", "Hold range", "Udržať odstup"), Patrol, 0);
            action(597, tr("Отход", "Fall back", "Ustúpiť"), Patrol, 2);
            action(650, tr("Абордаж   F", "Board   F", "Abordáž   F"), Hook, 0, true);
            action(760, tr("Покинуть бой", "Withdraw", "Opustiť boj"), Retreat);
        } else if (p.scene == Board) {
            bar(1102, 442, tr("Противник", "Opponent", "Súper"), p.foe, 100);
            bar(1102, 498, tr("Герой", "Hero", "Hrdina"), game.road.health, 100);
            action(600, tr("Удар   F", "Strike   F", "Úder   F"), Strike, 0, true);
            action(760, tr("Отступить", "Retreat", "Ústup"), Retreat);
        } else {
            if (p.scene == Deck || p.scene == Cabin) {
                text(1102, 472,
                     tr("Каюта у кормы  •  S", "Cabin aft  •  S", "Kajuta na korme  •  S"), 18,
                     dim);
                action(541,
                       p.scene == Deck ? tr("В каюту   B", "Enter cabin   B", "Kajuta   B")
                                       : tr("На палубу   B", "Deck   B", "Paluba   B"),
                       Foot);
            } else {
                action(541, tr("Открыть сундук   F", "Open chest   F", "Otvoriť truhlicu   F"),
                       Dig);
                action(594, tr("Основать порт  •  100", "Settle  •  100", "Založiť osadu  •  100"),
                       Settle);
            }
            action(703, tr("К штурвалу", "Take the helm", "Ku kormidlu"), Return, 0, true);
        }
        button(
            861, 799, 192, 50,
            stopped24 ? tr("Продолжить", "Resume", "Pokračovať")
                      : tr("Пауза  •  Space", "Pause  •  Space", "Pauza  •  Space"),
            [this] { stopped24 = !stopped24; }, stopped24);
    }
    if (tab24 == 1) {
        text(53, 189, tr("Морской атлас", "Sea atlas", "Námorný atlas"), 29, gold, 0, true);
        text(1018, 199, tr("Земли 241 – 480", "Lands 241 – 480", "Územia 241 – 480"), 18, dim, 2);
        for (int i = 0; i < 240; i++) {
            auto& a = p.land[i];
            int x = 48 + i % 24 * 42, y = 258 + i / 24 * 42;
            box(x, y, 39, 39, a.seen ? 0x215564 : 0x1b3544);
            if (a.seen) {
                int q = int(p.sector(i).radius * .79);
                box(x + 19 - q, y + 19 - q, q * 2, q * 2, a.owner < 0 ? 0xc6bc8b : dye[a.owner]);
                if (a.works & Port)
                    box(x + 14, y + 14, 11, 11, ink, 255, true);
            }
            if (i == p.cell())
                box(x + 16, y + 16, 7, 7, gold);
            if (i == region)
                box(x, y, 39, 39, gold, 255, true);
        }
        for (int a = 0; a < 6; a++) {
            int x = 54 + 326 * (a % 3), y = 706 + 55 * (a / 3);
            box(x, y + 5, 14, 14, dye[a]);
            text(x + 27, y, label(nations[a]) + "  /  " + to_string(p.squad[a]), 17, ink);
        }
        if (site.seen) {
            info(241, tr("Население", "Population", "Obyvatelia"), site.pop);
            info(291, tr("Лояльность", "Loyalty", "Vernosť"), site.loyal);
            text(1102, 354, label(goods[site.goods]), 19, green);
            action(430, tr("Переход  •  4 припаса", "Passage  •  4 food", "Plavba  •  4 zásoby"),
                   Travel, region);
        }
        info(585, tr("Исследовано", "Charted", "Preskúmané"),
             count_if(p.land.begin(), p.land.end(), [](auto& a) { return a.seen; }));
        info(637, tr("Колонии мира", "Settlements founded", "Založené osady"), p.foundations);
        info(689, tr("Морские войны", "Naval wars", "Námorné vojny"), p.aiWars);
        text(1102, 776,
             tr("Переход между портами", "Travel between ports", "Plavba medzi prístavmi"), 17,
             dim);
    } else if (tab24 == 2) {
        text(56, 189, tr("Корабельный двор", "Shipwright", "Stavba lodí"), 30, gold, 0, true);
        for (int j = 0; j < 12; j++) {
            int x = 55 + j % 3 * 330, y = 254 + j / 3 * 141;
            auto& m = fleet()[j];
            box(x, y, 307, 125, 0x183541);
            button(x, y, 307, 43, label(m.name), [this, j] { plan24 = j; }, plan24 == j, 18);
            text(x + 18, y + 56,
                 to_string(m.hp) + "  /  " + to_string(m.speed) + "  /  " + to_string(m.guns) +
                     "  /  " + to_string(m.cargo),
                 17, ink);
            text(x + 18, y + 87,
                 (p.owned & (1 << j)) ? tr("В составе флота", "In service", "Vo flotile")
                                      : to_string(m.price) + tr(" монет", " gold", " zlata"),
                 17, gold);
        }
        auto& m = fleet()[plan24];
        text(1102, 231, label(m.name), 24, gold, 0, true);
        info(290, tr("Корпус", "Hull", "Trup"), m.hp);
        info(328, tr("Скорость", "Speed", "Rýchlosť"), m.speed);
        info(366, tr("Залп", "Volley", "Salva"), m.guns);
        info(404, tr("Трюм", "Hold", "Náklad"), m.cargo);
        info(442, tr("Эпоха", "Age", "Vek"), m.era + 1);
        info(480, tr("Срок, дни", "Days", "Dni"), m.days);
        action(547,
               p.owned & (1 << plan24) ? tr("Сменить флагман", "Use as flagship", "Vlajková loď")
                                       : tr("Заказать", "Commission", "Objednať"),
               Build, plan24, true);
        action(606, tr("Ремонт  •  22", "Repair  •  22", "Oprava  •  22"), Repair);
        action(665, tr("Эскорт  +1  •  48", "Escort  +1  •  48", "Eskorta  +1  •  48"), Recruit);
        if (p.order >= 0)
            info(742, label(fleet()[p.order].name), max(0, p.ready - w.elapsed));
        info(789, tr("Эскорт  /  49", "Escort  /  49", "Eskorta  /  49"), p.guard);
    } else if (tab24 == 3) {
        text(55, 193, tr("Судовая роль", "Crew manifest", "Zoznam posádky"), 29, gold, 0, true);
        text(1015, 203,
             tr("Здоровье  /  дух  /  опыт", "Health  /  morale  /  XP",
                "Zdravie  /  morálka  /  XP"),
             17, dim, 2);
        for (int i = 0; i < 12; i++) {
            auto& man = p.crew[i];
            int y = 255 + i * 47;
            button(
                56, y, 213, 40, names[man.name], [this, i] { selected24 = i; }, selected24 == i,
                17);
            text(312, y + 8, label(jobs[man.job]), 17, ink);
            for (int j = 0; j < 3; j++) {
                int x = 544 + j * 166, n = array{man.health, man.spirit, man.xp}[j];
                box(x, y + 18, 98, 6, line);
                box(x, y + 18, min(98, n), 6, j == 2 ? gold : green);
                text(x + 107, y + 8, to_string(n), 16, ink);
            }
        }
        text(1101, 245, names[p.crew[selected24].name], 25, gold, 0, true);
        action(302, tr("Лечить  •  8", "Treat  •  8", "Liečiť  •  8"), Treat, selected24);
        action(363, tr("Премия  •  18", "Pay bonus  •  18", "Prémia  •  18"), Salary);
        action(424,
               tr("Каперская грамота  •  45", "Letter of marque  •  45", "Korzársky list  •  45"),
               Licence);
        info(513, tr("Дней лицензии", "Licence days", "Dni licencie"),
             max(0, p.patent - w.elapsed));
        info(561, tr("Победы", "Wins", "Výhry"), p.wins);
        info(609, tr("Набеги", "Raids", "Nájazdy"), p.raids);
        info(657, tr("Бунты", "Mutinies", "Vzbury"), p.mutinies);
        info(705, tr("Плата за неделю", "Weekly wages", "Týždenný žold"), 6 + p.guard / 2);
    } else if (tab24 == 4) {
        text(56, 192, tr("Грузовая книга", "Cargo ledger", "Nákladná kniha"), 31, gold, 0, true);
        for (int j = 0; j < 6; j++) {
            int y = 266 + 89 * j;
            button(
                56, y, 419, 66, label(goods[j]), [this, j] { merchant24 = j; }, j == merchant24,
                20);
            text(541, y + 19,
                 to_string(p.hold[j]) + "   ×   " +
                     to_string(j == h.goods ? 3 : 12 + j * 2 + game.road.skill[quest::Barter] / 4),
                 21, ink);
            button(757, y + 9, 245, 48, tr("Продать", "Sell", "Predať"),
                   [this, j] { order24(blue::Sell, j); });
        }
        text(1102, 236, label(goods[h.goods]), 20, gold);
        info(290, tr("Сырьё", "Raw stock", "Suroviny"), h.stock);
        info(336, tr("Товары", "Goods", "Tovar"), h.wares);
        int cargo = 0;
        for (int n : p.hold)
            cargo += n;
        bar(1102, 390, tr("Груз", "Cargo", "Náklad") + " / " + to_string(model.cargo), cargo,
            model.cargo);
        action(472, tr("Купить  •  ", "Buy  •  ", "Kúpiť  •  ") + to_string(p.price(p.cell())), Buy,
               0, true);
        action(530, tr("Припасы  +25  •  12", "Food  +25  •  12", "Zásoby  +25  •  12"), Provision);
        info(636, tr("Продажи", "Sales", "Predaje"), p.merchants);
        info(682, tr("Выручка и дань", "Receipts and dues", "Tržby a dane"), p.revenue);
    } else if (tab24 == 5) {
        static const Name builds[] = {{"Порт", "Port", "Prístav"},
                                      {"Маяк", "Lighthouse", "Maják"},
                                      {"Верфь", "Shipyard", "Lodenica"},
                                      {"Форт", "Fort", "Pevnosť"},
                                      {"Мануфактура", "Mill", "Dielňa"}};
        text(57, 197, tr("Прибрежное управление", "Coastal administration", "Pobrežná správa"), 28,
             gold, 0, true);
        for (int i = 0; i < 5; i++) {
            int y = 272 + i * 98;
            bool made = h.works & (1 << i);
            text(70, y + 9, label(builds[i]), 21, ink);
            button(
                688, y, 316, 51,
                made ? tr("Построено", "Built", "Postavené")
                     : tr("Построить  •  55", "Build  •  55", "Postaviť  •  55"),
                [this, i] { order24(blue::Improve, i); }, made);
        }
        info(241, tr("Население", "Population", "Obyvatelia"), h.pop);
        bar(1102, 295, tr("Лояльность", "Loyalty", "Vernosť"), h.loyal, 100);
        info(371, tr("Налоговая ступень", "Tax tier", "Daňový stupeň"),
             game.council.realm[player].laws[0] + 1);
        info(431, tr("Отделилось", "Secessions", "Odtrhnutia"), p.independent);
        action(529, tr("Основать  •  100  /  12", "Found  •  100  /  12", "Založiť  •  100  /  12"),
               Settle);
        text(1102, 635,
             tr("Для основания высадитесь", "Land before founding", "Najprv vystúp na breh"), 17,
             dim);
    }
    box(0, 875, W, 55, 0x0b1c25);
    string help =
        tab24 ? tr("Esc   К морю     •     Время остановлено", "Esc   Sea     •     Time paused",
                    "Esc   More     •     Čas pozastavený")
               : tr("WASD   Ход     •     X   Стоп     •     Q / E   Камера     •     M   Карта    "
                    " •     F7   Выход",
                    "WASD   Move     •     X   Stop     •     Q / E   Camera     •     M   Chart   "
                    "  •     F7   Exit",
                    "WASD   Pohyb     •     X   Stop     •     Q / E   Kamera     •     M   Mapa   "
                    "  •     F7   Koniec");
    text(28, 891, hint24 > 0 ? notice24 : help, 18, hint24 > 0 ? gold : dim);
    text(1405, 891, "E I R A V E L     /     2.6", 15, dim, 2);
}
