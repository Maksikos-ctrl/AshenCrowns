// The title, setup and journal share a single keyboard and mouse focus.
enum Page20 { Closed, Title, Setup, Journal };
Page20 page20 = Title;
int mode20 = 1, hero20 = 0, tab20 = 0, funds20 = 1, peace20 = 1;
unsigned seed20 = 847;
oath::Rules rules20;
vector<array<string, 3>> script20;
bool rulesOK = true;
string warning20;
void read20() {
    ifstream in("data/crown.txt");
    string s;
    while (getline(in, s)) {
        if (!s.empty() && s.back() == '\r')
            s.pop_back();
        auto a = s.find('|'), b = s.rfind('|');
        if (a >= b || !a || b + 1 >= s.size())
            throw runtime_error("data/crown.txt");
        script20.push_back({s.substr(0, a), s.substr(a + 1, b - a - 1), s.substr(b + 1)});
    }
    if (script20.size() != 80)
        throw runtime_error("data/crown.txt");
    rulesOK = rules20.read("data/oath.json");
    if (ifstream("data/oath.mod.json"))
        rulesOK = rules20.read("data/oath.mod.json");
    seed20 = seed;
}
string line20(int id) const {
    return script20.at(id)[lang];
}
string goal20(int mode) {
    int groups[] = {1, 2, 4, 9, 5, 7};
    return line20(16 + groups[mode - 2]);
}
string name20(int mode) {
    return line20(mode < 2 ? 1 - mode : mode + 4);
}
void book20(int pageNo = 0) {
    tab20 = pageNo;
    page20 = Journal;
    drag = false;
    warning20.clear();
    game.tally(w);
}
void embark20() {
    seed = seed20;
    preview = Campaign(seed);
    start(hero20);
    game.beginOath(w, mode20, rules20, (funds20 - 1) * 100,
                   peace20 == 0   ? 0
                   : peace20 == 1 ? rules20.truce
                                  : 365);
    book20();
}
void seal20(int x, int y, int size) {
    pen(gold);
    for (int i = 0; i < 5; i++) {
        int dx = x + (i - 2) * size / 2, tip = y + abs(2 - i) * size / 6;
        for (int j = 0; j < size / 2; j++) {
            int side = (j + 1) / 3 + 1;
            SDL_RenderDrawLine(r, dx - side, tip + j, dx + side, tip + j);
        }
        box(dx - 2, tip - 6, 5, 5, gold);
    }
    box(x - size, y + size * 2 / 3, size * 2, 4, gold);
    box(x - size, y + size * 2 / 3 + 8, size * 2, 1, gold);
}
void title20() {
    field.quarter19(game, w, 6, -1, moment, 17.1, -.62 + .17 * sin(moment * .16), 51, nullptr, -1);
    box(0, 0, W, H, 0x151c29, 46);
    box(0, 0, 490, H, 0x091a21, 251);
    for (int i = 0; i < 190; i++)
        box(490 + i, 0, 1, H, 0x091a21, 251 - i * 251 / 190);
    box(55, 74, 1, 786, 0xc3a369, 106);
    seal20(116, 93, 30);
    text(90, 148, "Ashen", 61, ink, 0, true);
    text(86, 210, "Crowns", 74, gold, 0, true);
    text(93, 317, "M A S T E R   O F   C R E A T I O N", 17, ink);
    box(92, 367, 358, 1, 0xc3a369);
    for (int i = 0; i < 6; i++) {
        string label = i == 4 ? tr("Настройки", "Settings", "Nastavenia") : line20(i == 5 ? 4 : i);
        int y = 402 + i * 60;
        bool over = mx >= 82 && mx < 487 && my >= y && my < y + 54;
        buttons.push_back({{82, y, 405, 54}, [this, i] {
                               if (i < 3) {
                                   mode20 = i == 0 ? 1 : i == 1 ? 0 : 2;
                                   page20 = Setup;
                               }
                               if (i == 3) {
                                   page20 = Closed;
                                   slots();
                               }
                               if (i == 4)
                                   settings19 = true;
                               if (i == 5)
                                   quit = true;
                           }});
        if (over)
            box(80, y, 398, 54, 0x3e5556, 142);
        if (over || i == 0)
            box(56, y + 14, 4, 28, gold);
        text(94, y + 9, label, 22, over || !i ? gold : ink, 0, i == 0);
    }
    button(85,766,365,45,tr("Мастерская   F9","Workshop   F9","Dielňa   F9"),[this]{open26();},false,20);
    text(94, 825, "E I R A V E L     /     2.6    •    PREVIEW", 14, dim);
    for (int j = 0; j < 3; j++)
        button(
            1145 + 82 * j, 44, 72, 41, array<string, 3>{"RU", "EN", "SK"}[j],
            [this, j] {
                lang = j;
                preferences19(true);
            },
            lang == j);
}
void setup20() {
    text(72, 49, "ASHEN CROWNS    /    02", 16, gold);
    text(69, 91, mode20 > 1 ? line20(2) : name20(mode20), 42, ink, 0, true);
    button(1125, 73, 239, 50, tr("Назад", "Back", "Späť"), [this] { page20 = Title; });
    for (int i = 0; i < 6; i++) {
        int x = 72 + i * 217;
        button(
            x, 185, 208, 55, mode20 >= 2 ? name20(i + 2) : w.states[i].name,
            [this, i] {
                if (mode20 >= 2)
                    mode20 = 2 + i;
                else
                    hero20 = 2 * i;
            },
            mode20 >= 2 ? mode20 == 2 + i : hero20 / 2 == i, 15);
    }
    if (mode20 > 1) {
        int i = mode20 - 2;
        text(74, 264,
             goal20(mode20) + "   × " + to_string(rules20.goal[i]) + "     /     " +
                 to_string(rules20.days[i]) + tr(" дней", " days", " dní") + "      •      +" +
                 to_string(rules20.grant[i]) + tr(" золота", " gold", " zlata"),
             21, gold);
    } else
        text(74, 264,
             mode20 ? tr("6 глав   /   3 финала   /   после развязки игра продолжается",
                         "6 chapters   /   3 endings   /   play on after the finale",
                         "6 kapitol   /   3 konce   /   po závere hra pokračuje")
                    : tr("Выберите правителя и условия старта",
                         "Choose a ruler and starting conditions", "Vyber panovníka a podmienky"),
             20, gold);
    box(72, 334, 820, 420, 0x172f38);
    for (int i = 0; i < 12; i++) {
        int x = 92 + 132 * (i / 2), y = 359 + 184 * (i % 2);
        portrait(i, x, y, 116);
        button(
            x, y + 122, 116, 43, preview.leaders[i].name, [this, i] { hero20 = i; }, hero20 == i,
            14);
    }
    box(912, 334, 453, 420, 0x172f38);
    text(944, 360, w.states[hero20 / 2].name, 22, gold, 0, true);
    text(944, 400, preview.leaders[hero20].name, 20);
    text(944, 471, tr("Ключ мира", "World seed", "Kľúč sveta"), 16, dim);
    button(944, 503, 387, 48, to_string(seed20) + "    ↻",
           [this] { seed20 = (seed20 * 1664525u + 1013904223u) % 1000000; });
    text(944, 574, tr("Казна", "Treasury", "Pokladnica"), 16, dim);
    text(1146, 574, tr("Перемирие", "Truce", "Prímerie"), 16, dim);
    button(944, 608, 185, 50, array<string, 3>{"−100", "+0", "+100"}[funds20],
           [this] { funds20 = (funds20 + 1) % 3; });
    button(1146, 608, 185, 50,
           to_string(mode20 == 7    ? 0
                     : peace20 == 0 ? 0
                     : peace20 == 1 ? rules20.truce
                                    : 365) +
               tr(" дней", " days", " dní"),
           [this] {
               if (mode20 != 7)
                   peace20 = (peace20 + 1) % 3;
           });
    if (!rulesOK)
        text(944, 692,
             tr("Ошибка oath.json • стандартные правила", "Invalid oath.json • defaults",
                "Chyba oath.json • predvolené"),
             15, red7);
    text(72, 818,
         tr("В игре откройте журнал клавишей K", "In game, press K to open the journal",
            "V hre stlač K pre denník"),
         18, dim);
    button(
        912, 797, 453, 67, tr("Начать правление", "Begin reign", "Začať vládu"),
        [this] { embark20(); }, true, 22);
}
void road20(int where) {
    if (game.discover(w, player, age::Journey, where)) {
        sel = where + 1;
        panel = 0;
        page20 = Closed;
        timer.paused = false;
        dirty = true;
    } else
        warning20 = tr("Проверьте казну и доступность героя", "Check funds and hero availability",
                       "Skontroluj zlato a dostupnosť hrdinu");
}
void lesson20(int stage) {
    text(480, 428, line20(67 + stage), 20, ink);
    if (stage == 0)
        button(
            480, 510, 460, 58, line20(73),
            [this] {
                page20 = Closed;
                board19(false);
                plan19 = 2;
            },
            true, 18);
    if (stage == 1) {
        int dest = game.atlas.destination;
        if (dest >= 0) {
            text(480, 494,
                 w.lands[dest].name + "    /    " + to_string(game.atlas.arrival - w.elapsed) +
                     tr(" дн.", " days", " dní"),
                 21, gold);
            button(
                480, 566, 410, 58, line20(76),
                [this] {
                    timer.paused = false;
                    page20 = Closed;
                },
                true);
        } else {
            int from = game.road.place < 0 ? w.states[player].capital - 1 : game.road.place;
            int to = sel - 1;
            if (w.lands[to].owner != player || to == from) {
                to = -1;
                for (auto& land : w.lands)
                    if (land.owner == player && land.id != from + 1) {
                        to = land.id - 1;
                        break;
                    }
            }
            if (to >= 0)
                button(
                    480, 510, 540, 58,
                    w.lands[from].name + "   →   " + w.lands[to].name + "    /    4",
                    [this, to] { road20(to); }, true, 18);
            else
                text(480, 510,
                     tr("Нужно второе владение", "A second holding is required",
                        "Potrebuješ druhé územie"),
                     18, red7);
        }
    }
    if (stage == 2)
        button(
            480, 510, 460, 58, line20(74),
            [this] {
                page20 = Closed;
                if (game.road.place >= 0)
                    sel = game.road.place + 1;
                board19(false);
                walk20();
            },
            true, 18);
    if (stage == 3)
        button(
            480, 510, 460, 58, line20(75),
            [this] {
                if (!game.levyAbroad(w, player))
                    warning20 =
                        tr("Нужны золото и жители в столице", "Check gold and capital population",
                           "Skontroluj zlato a počet obyvateľov");
                else {
                    music.play(Music::Rally, .5);
                    warning20.clear();
                    game.tally(w);
                }
            },
            true, 18);
    if (stage >= 4)
        button(
            480, 510, 460, 58, line20(stage == 4 ? 76 : 77),
            [this, stage] {
                page20 = Closed;
                timer.paused = stage != 4;
            },
            true, 18);
    text(480, 662, warning20, 18, red7);
}
void story20() {
    auto& o = game.oathbook;
    int c = o.chapter;
    if (o.mode >= 2) {
        text(480, 314,
             goal20(o.mode) + "     " + to_string(game.objective(w)) + " / " + to_string(o.target),
             29, gold, 0, true);
        text(480, 370,
             to_string(w.elapsed) + " / " + to_string(o.deadline) + tr(" дней", " days", " dní"),
             21);
        if (o.outcome)
            text(480, 439,
                 o.outcome > 0 ? tr("Цель достигнута", "Objective achieved", "Cieľ splnený")
                               : tr("Срок истёк", "Deadline passed", "Čas vypršal"),
                 24, o.outcome > 0 ? green : red7);
        else if (o.mode == 2 || o.mode == 3)
            lesson20(o.mode - 2);
        else
            text(480, 450,
                 array<string, 4>{tr("U   •   Вложите золото в исследования",
                                     "U   •   Invest in research", "U   •   Investuj do výskumu"),
                                  tr("U   •   Отправьте разведчиков", "U   •   Send explorers",
                                     "U   •   Vyšli prieskumníkov"),
                                  tr("T   •   Назначьте рейсы купцов", "T   •   Set trade routes",
                                     "T   •   Zadaj obchodné trasy"),
                                  tr("Победите в боях армий на материке",
                                     "Win field battles on the mainland",
                                     "Vyhraj bitky na pevnine")}[o.mode - 4],
                 21);
        return;
    }
    if (o.mode == 0 || tab20 == 3) {
        lesson20(o.lesson);
        return;
    }
    if (o.ending) {
        text(480, 340, line20(59 + 2 * o.ending), 34, gold, 0, true);
        text(480, 424, line20(60 + 2 * o.ending), 21);
        button(480, 532, 480, 63, line20(79), [this] { page20 = Closed; }, true, 19);
        return;
    }
    text(480, 302, "0" + to_string(c + 1) + "    /    " + line20(26 + c), 30, gold, 0, true);
    if (!game.objective(w)) {
        lesson20(c - 1);
        return;
    }
    int first = c == 5 ? 56 : 32 + 5 * c;
    portrait(array<int, 6>{3, 0, 5, 2, 8, 3}[c], 480, 393, 144, -1, true);
    text(658, 386, line20(c == 5 ? 32 : first), 18, gold);
    for (int i = 1; i <= 2; i++)
        text(658, 417 + 32 * i, line20(first + i), 19);
    for (int i = 1; i <= 2; i++)
        button(
            480, 521 + 81 * i, 823, 64, line20(first + 2 + i),
            [this, i] {
                if (game.verdict(w, i))
                    music.play(Music::Ribbon, .64f);
            },
            i == 1, 19);
}
void journal20() {
    auto& o = game.oathbook;
    box(0, 0, W, H, 0x0b1c25);
    box(64, 58, 1312, 815, 0x152d37);
    box(64, 58, 1312, 815, 0x966e3c, 235, true);
    text(110, 101,
         "ASHEN CROWNS    /    " + to_string(w.day) + "." + to_string(w.month) + "." +
             to_string(w.year),
         16, gold);
    text(108, 149, name20(o.mode), 38, ink, 0, true);
    button(1097, 116, 226, 56, line20(77) + "    Esc", [this] { page20 = Closed; });
    box(110, 239, 1214, 1, line);
    for (int i = 0; i < 4; i++)
        button(
            110, 287 + 68 * i, 296, 54, line20(i + 12),
            [this, i] {
                tab20 = i;
                warning20.clear();
            },
            tab20 == i, 18);
    if (o.mode == 1)
        for (int j = 0; j < 6; j++) {
            text(116, 594 + 34 * j, to_string(j + 1) + "   " + line20(26 + j), 16,
                 j == o.chapter  ? gold
                 : j < o.chapter ? green
                                 : dim);
            if (o.choices[j])
                text(380, 594 + 34 * j, o.choices[j] == 1 ? "I" : "II", 16, gold);
        }
    else {
        crown(player, 114, 604, 125);
        text(112, 747, w.states[player].name, 19, gold);
    }
    box(444, 280, 1, 527, line);
    if (tab20 == 1) {
        int n = count_if(o.earned.begin(), o.earned.end(), [](int k) { return k > 0; });
        text(483, 275, line20(13) + "     " + to_string(n) + " / 50", 24, gold, 0, true);
        auto scores = game.feats(w);
        for (int i = 0; i < 10; i++) {
            int y = 342 + i * 46;
            text(483, y, line20(16 + i) + "   /   " + to_string(scores[i]), 17, ink);
            for (int j = 0; j < 5; j++) {
                int day = o.earned[5 * i + j];
                int x = 860 + j * 91;
                box(x, y - 5, 81, 35, day ? gold : mid);
                text(x + 40, y, to_string(oath::thresholds[i][j]), 17, day ? bg : dim, 1);
            }
        }
    } else if (tab20 == 2) {
        text(480, 275,
             tr("Дней у власти", "Days ruled", "Dní vlády") + "   " + to_string(w.elapsed) +
                 "      /      " + tr("Пик казны", "Peak gold", "Maximum zlata") + "   " +
                 to_string(o.highest),
             20, gold);
        text(480, 330,
             tr("Дом     /     Правитель и наследник", "House     /     Ruler and heir",
                "Rod     /     Vládca a dedič"),
             16, dim);
        text(1026, 330,
             tr("Поколение       Воины", "Generation        Levy", "Generácia        Vojsko"), 16,
             dim);
        const char* names[] = {"Eran",  "Alva", "Harek", "Sila", "Thoren", "Elis",
                               "Zoran", "Vela", "Orin",  "Esra", "Arol",   "Asta"};
        for (int i = 0; i < 9; i++) {
            auto h = o.houses[i];
            int y = 370 + 39 * i;
            text(480, y, i < 6 ? game.nations18[i] : house(i), 17, gold);
            text(718, y,
                 string(names[h.elder]) + "  " + to_string(h.age) + "    /    " + names[h.heir] +
                     "  " + to_string(h.youth),
                 17);
            text(1076, y, to_string(h.generation), 17, ink, 1);
            text(1229, y, to_string(i < 6 ? game.domain.armies[i + 6].men : h.levy), 17, ink, 1);
        }
        button(481, 748, 411, 51, line20(78), [this] {
            page20 = Closed;
            palaceDoor();
        });
    } else if (tab20 == 3)
        lesson20(o.lesson);
    else
        story20();
}
void walk20() {
    if (game.road.captive || game.road.fallen || game.atlas.destination >= 0 ||
        game.atlas.nation[player].aboard) {
        news19 = tr("Герой недоступен", "Hero unavailable", "Hrdina chýba");
        return;
    }
    int from = game.road.place < 0 ? w.states[player].capital - 1 : game.road.place;
    if (from != zone19) {
        road20(zone19);
        news19 = warning20;
        return;
    }
    game.road.place = zone19;
    ++game.oathbook.visits;
    game.tally(w);
    walker19 = {};
    walker19.z = -14;
    room19 = -1;
    view19 = 1;
}
bool input20(const SDL_Event& e) {
    if (settings19 || e.type == SDL_QUIT)
        return false;
    bool key = e.type == SDL_KEYDOWN && !e.key.repeat;
    if (page20 == Closed) {
        if (key && e.key.keysym.sym == SDLK_k && !menu && !modal() && !game.b.land && cinema < 0 &&
            game.road.mode == quest::Map) {
            book20();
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
    if (key) {
        auto k = e.key.keysym.sym;
        if (page20 == Title && k == SDLK_F2)
            settings19 = true;
        if (k == SDLK_ESCAPE || (k == SDLK_k && page20 == Journal))
            page20 = page20 == Setup ? Title : Closed;
    }
    return true;
}
