unique_ptr<ashen::Travel> travel;
double zoom21 = 7, notice21 = 0;
string tip21;
int speaker21 = -1;
bool jump21 = false;
void tell21(string msg) {
    tip21 = msg;
    notice21 = 3.6;
}
void walkOut() {
    if (game.road.mode != quest::Map || game.road.captive || game.road.fallen ||
        game.atlas.destination >= 0 || game.atlas.nation[player].aboard || game.b.land || modal() ||
        !w.states[player].capital) {
        game.note(w, tr("Герой недоступен", "Hero unavailable", "Hrdina chýba"));
        return;
    }
    openPanel(30);
    travel = make_unique<ashen::Travel>(w, game, sel - 1);
    notice21 = 0;
    speaker21 = -1;
    jump21 = false;
}
void close21() {
    travel.reset();
    panel = 0;
    timer.paused = true;
    dirty = true;
    if (game.trek.home >= 0)
        sel = game.trek.home + 1;
}
void night21() {
    game.day(w);
    if (w.day == 1)
        saveSlot(0);
    if (game.finished || game.b.land || game.event >= 0 || !game.report.empty() ||
        game.ocean.clash.active() || w.lands[game.trek.home].owner != player || game.offer >= 2 ||
        game.road.captive || game.line.alarm) {
        close21();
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
}
void tick21(double dt, quest::Input in) {
    moment += dt;
    notice21 -= dt;
    if (speaker21 >= 0 || game.trek.meeting)
        return;
    int start = game.trek.home;
    bool day = travel->tick(w, game, in, dt);
    if (start != game.trek.home) {
        sel = game.trek.home + 1;
        tell21(tr("Прибытие", "Arrival", "Príchod") + "   /   " + w.lands[sel - 1].name);
        music.play(Music::Ribbon, .45f);
    }
    if (travel->foot > (game.trek.mounted ? 2.75 : 1.55)) {
        travel->foot = 0;
        music.variation(game.trek.mounted ? Music::Hoof27 : Music::Step27, .32f);
    }
    if (day)
        night21();
}
void move21(double dt) {
    auto keys = SDL_GetKeyboardState(nullptr);
    quest::Input in;
    in.turn = keys[SDL_SCANCODE_E] - keys[SDL_SCANCODE_Q];
    in.forward = keys[SDL_SCANCODE_W] - keys[SDL_SCANCODE_S];
    in.right = keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A];
    in.run = keys[SDL_SCANCODE_LSHIFT];
    in.jump = jump21;
    jump21 = false;
    tick21(dt, in);
}
int local21() {
    auto& q = game.trek;
    auto p = travel->stream.map().towns[travel->near];
    return travel->people.closest({q.x - p.x, q.z - p.z}, 3.6);
}
void stepIn21() {
    auto& q = game.trek;
    int i = travel->near;
    auto p = travel->stream.map().towns[i];
    if (ashen::distance({q.x, q.z}, p) > 17 || i != q.home || w.lands[i].owner != player)
        return;
    double x = q.x - p.x, z = q.z - p.z;
    close21();
    board19(false);
    walk20();
    walker19.x = x;
    walker19.z = z;
    walker19.yaw = q.yaw;
    walker19.horse = q.mounted;
    clock19 = q.clock;
}
void camp21() {
    double hour = game.trek.clock;
    if (!travel->camp(w, game)) {
        tell21(tr("Нужно 2 зерна, суша и день между ночёвками",
                  "Needs 2 grain, dry ground and a day between camps",
                  "Treba 2 obilia, súš a deň medzi tábormi"));
        return;
    }
    music.play(Music::Joinery, .6);
    tell21(tr("Лагерь   +6 ч   +12 здоровья   −4 стресса", "Camp   +6h   +12 health   −4 stress",
              "Tábor   +6 h   +12 zdravia   −4 stresu"));
    if (hour >= 18)
        night21();
}
void reply21(bool yes) {
    if (!travel->resolve(w, game, yes))
        tell21(tr("Проверьте запасы и здоровье", "Check supplies and health",
                  "Skontroluj zásoby a zdravie"));
    else {
        notice21 = 0;
        music.play(Music::Pages, .55);
    }
}
bool input21(const SDL_Event& e) {
    if (e.type == SDL_QUIT || settings19 || page20 != Closed || menu)
        return false;
    bool down = e.type == SDL_KEYDOWN && !e.key.repeat;
    auto key = down ? e.key.keysym.sym : 0;
    if (!travel) {
        if (key == SDLK_F3 && !modal() && game.road.mode == quest::Map && !game.b.land &&
            cinema < 0) {
            walkOut();
            return true;
        }
        return false;
    }
    if (e.type == SDL_MOUSEMOTION) {
        mx = e.motion.x;
        my = e.motion.y;
    }
    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT) {
        click(e.button.x, e.button.y);
        return true;
    }
    if (e.type == SDL_MOUSEWHEEL)
        zoom21 = clamp(zoom21 - e.wheel.y * .55, 4.5, 12.);
    if (!down)
        return true;
    if (speaker21 >= 0) {
        if (key == SDLK_ESCAPE || key == SDLK_f)
            speaker21 = -1;
        return true;
    }
    if (game.trek.meeting) {
        if (key == SDLK_1 || key == SDLK_2 || key == SDLK_ESCAPE)
            reply21(key == SDLK_1);
        return true;
    }
    if (key == SDLK_ESCAPE) {
        close21();
        return true;
    }
    if (key == SDLK_h)
        game.trek.mounted = !game.trek.mounted;
    if (key == SDLK_SPACE)
        jump21 = true;
    if (key == SDLK_f)
        speaker21 = local21();
    if (key == SDLK_b)
        stepIn21();
    if (key == SDLK_l)
        camp21();
    if (key == SDLK_F5) {
        saveSlot(1);
        tell21(status);
    }
    if (key == SDLK_g && game.trek.goal >= 0) {
        auto p = travel->stream.map().towns[game.trek.goal];
        game.trek.yaw = atan2(p.x - game.trek.x, p.z - game.trek.z);
    }
    if (key == SDLK_TAB) {
        auto& q = game.trek;
        for (int j = 1; j <= 60; j++) {
            int i = (q.goal + j) % 60;
            if (i != q.home && w.lands[i].owner == player) {
                q.goal = i;
                break;
            }
        }
    }
    return true;
}
void landscape21() {
    auto& q = game.trek;
    int i = travel->near;
    auto& geo = travel->stream.map();
    auto p = geo.towns[i];
    field.valley21(game, w, *travel, moment, zoom21);
    auto climate = game.climate(w, i);
    precipitation(climate);
    box(25, 26, 351, 90, bg, 222);
    text(46, 37, w.lands[i].name, 23, gold, 0, true);
    text(46, 75,
         dial(q.clock) + "   /   " + to_string(climate.degrees) + " °C    •    " +
             to_string(int(q.metres)) + tr(" м", " m", " m"),
         17);
    if (q.goal >= 0) {
        auto target = geo.towns[q.goal];
        double angle = atan2(target.x - q.x, target.z - q.z) - travel->cam;
        box(502, 26, 436, 70, bg, 219);
        text(720, 37,
             w.lands[q.goal].name + "    /    " +
                 to_string(int(ashen::distance({q.x, q.z}, target))) + " m",
             18, ink, 1, true);
        box(529, 79, 382, 1, line);
        int px = 720 + int(remainder(angle, 6.28318530718) * 59);
        for (int j = 0; j < 9; j++)
            box(px - j, 73 + j, 2 * j + 1, 1, gold);
    }
    if (!q.meeting && speaker21 < 0) {
        button(1215, 26, 199, 47, line20(77) + "   Esc", [this] { close21(); });
        if (ashen::distance({q.x, q.z}, p) < 17 && i == q.home)
            button(1130, 89, 284, 44,
                   tr("Дворы и дома   B", "Enter district   B", "Vstúpiť do štvrte   B"),
                   [this] { stepIn21(); });
        if (travel->stream.nearby({q.x, q.z}, ashen::Grotto, 2.4))
            text(720, 737,
                 tr("Грот   /   лагерь за 1 зерно   L", "Grotto   /   camp for 1 grain   L",
                    "Jaskyňa   /   tábor za 1 obilie   L"),
                 21, gold, 1, true);
        if (local21() >= 0)
            button(
                537, 738, 365, 45, tr("Поговорить   F", "Talk   F", "Rozhovor   F"),
                [this] { speaker21 = local21(); }, true);
        box(25, 852, 1390, 56, bg, 227);
        text(720, 867,
             tr("WASD  шаг    Q/E  поворот    H  конь    Tab  цель    G  курс    L  лагерь    "
                "Пробел  прыжок    Shift  бег",
                "WASD  move    Q/E  turn    H  mount    Tab  target    G  face target    L  camp   "
                " Space  jump    Shift  run",
                "WASD  pohyb    Q/E  otáčanie    H  kôň    Tab  cieľ    G  smer    L  tábor    "
                "Medzera  skok    Shift  beh"),
             18, ink, 1);
    } else {
        box(318, 438, 804, 342, 0x0b1c25, 249);
        box(328, 448, 784, 322, 0xa8804d, 255, true);
        if (q.meeting) {
            int n = q.meeting - 1;
            text(720, 480,
                 array<string, 3>{
                     tr("Обоз на переправе", "A passing wagon", "Voz na ceste"),
                     tr("Беженцы у дороги", "Displaced families", "Utečenci pri ceste"),
                     tr("Засада на тракте", "Ambush on the trail", "Prepadnutie na ceste")}[n],
                 30, gold, 1, true);
            text(720, 552,
                 array<string, 3>{tr("Купить для поселения 3 зерна за 12 золотых?",
                                     "Buy 3 grain for the town for 12 gold?",
                                     "Kúpiť mestu 3 obilia za 12 zlata?"),
                                  tr("Помочь семьям за 8 золотых? Репутация +2.",
                                     "Give 8 gold to the families? Reputation +2.",
                                     "Darovať rodinám 8 zlata? Povesť +2."),
                                  tr("Защитить возницу? −7 здоровья, +18 золота.",
                                     "Defend the driver? −7 health, +18 gold.",
                                     "Ochrániť furmana? −7 zdravia, +18 zlata.")}[n],
                 20, ink, 1);
            button(
                373, 666, 332, 58, tr("1   Согласиться", "1   Accept", "1   Súhlasiť"),
                [this] { reply21(true); }, true);
            button(734, 666, 332, 58, tr("2   Проехать мимо", "2   Pass by", "2   Pokračovať"),
                   [this] { reply21(false); });
        } else {
            int id = speaker21;
            auto who = travel->people.identity[id];
            auto& n = travel->people.needs[id];
            string name =
                array<string, 12>{"Elias", "Marek", "Jana",  "Ota", "Kira",  "Len",
                                  "Silva", "Eden",  "Tomas", "Lea", "Sanna", "Arto"}[who.name];
            string family = array<string, 8>{"Moran", "Kell", "Valen", "Toren",
                                             "Selas", "Roen", "Astra", "Lind"}[who.family % 8];
            string job = array<string, 6>{
                tr("Мельник", "Miller", "Mlynár"), tr("Лесник", "Forester", "Lesník"),
                tr("Кузнец", "Smith", "Kováč"),    tr("Гончар", "Potter", "Hrnčiar"),
                tr("Ткач", "Weaver", "Tkáč"),      tr("Купец", "Trader", "Kupec")}[who.job];
            string duty = array<string, 4>{
                tr("Отдых", "Rest", "Oddych"), tr("Работа", "Work", "Práca"),
                tr("Обед", "Meal", "Obed"),
                tr("Встреча", "Socialising", "Stretnutie")}[travel->people.motion[id].task];
            text(720, 471, name + " " + family + "   /   " + to_string(who.age) + "   •   " + job,
                 25, gold, 1, true);
            text(720, 535,
                 duty + "    /    " + tr("Голод", "Hunger", "Hlad") + " " +
                     to_string(int(n.hunger)) + "     " + tr("Усталость", "Fatigue", "Únava") +
                     " " + to_string(int(n.fatigue)),
                 19, ink, 1);
            text(720, 581,
                 tr("Отношение", "Affinity", "Vzťah") + "    " + to_string(q.affinity[id]) +
                     "    •    " + tr("Родных рядом", "Family nearby", "Rodina nablízku") + "    " +
                     to_string(n.social),
                 18, green, 1);
            if (q.lastHelp[id] <= w.elapsed)
                button(
                    373, 666, 332, 58,
                    tr("Угостить   /   5 золота", "Offer food   /   5 gold",
                       "Ponúknuť jedlo   /   5 zlata"),
                    [this, id] {
                        if (travel->give(w, game, id))
                            music.play(Music::Bell, .4);
                    },
                    true);
            button(734, 666, 332, 58, tr("Назад", "Back", "Späť"), [this] { speaker21 = -1; });
        }
    }
    if (notice21 > 0) {
        box(310, 792, 820, 49, bg, 224);
        text(720, 804, tip21, 18, gold, 1);
    }
}
