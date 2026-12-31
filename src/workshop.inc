// Creation desk. Only validated snapshots ever reach the simulation.
int page26 = 0, offset26 = 0, entity26 = -1;
vector<unsigned char> original26;
vector<studio::Pack> packs26;
vector<int> stack26;
studio::Session prepared26;
string issue26, command26, response26;
bool profile26 = false, console26 = false;
array<double, 180> times26{};
unsigned samples26 = 0;
static constexpr C earth26[] = {0x254d60, 0xb4b36c, 0x538364, 0x887f73,
                                0xc79962, 0x5495ae, 0xe2c688};
C mix26(C a, C b) {
    return ((a & 0xfefefe) >> 1) + ((b & 0xfefefe) >> 1);
}
C cell26(const studio::Project& p, int k, int owner, bool natural) {
    int t = p.terrain[k];
    if (!t || t == 5 || natural)
        return earth26[t];
    C c = p.realms[owner].color;
    return mix26(c, mix26(c, earth26[t]));
}
void flag26(const studio::Nation& a, int x, int y, int k) {
    box(x, y, 20 * k, 12 * k, a.color);
    if (a.pattern == 0 || a.pattern == 2)
        box(x, y + 5 * k, 20 * k, 2 * k, a.accent);
    if (a.pattern == 1 || a.pattern == 2)
        box(x + 6 * k, y, 2 * k, 12 * k, a.accent);
    if (a.pattern == 3)
        for (int j = 0; j < 12 * k; j++)
            box(x + j, y + j, 7 * k, 1, a.accent);
    string s[] = {"✦", "◆", "✚", "●"};
    text(x + 13 * k, y - k, s[a.symbol], 12 * k, ink, 1);
    box(x, y, 20 * k, 12 * k, gold, 255, true);
}
void bind26() {
    auto& p = *game.workshop.project;
    if (original26.empty())
        original26.assign(mask.data, mask.data + M * N);
    for (int i = 0; i < M * N; i++)
        mask.data[i] = p.regions[(i / M / 12) * 90 + i % M / 12];
    for (int i = 0; i < 60; i++) {
        tx[i] = w.lands[i].x;
        ty[i] = w.lands[i].y - 26;
    }
    player = game.player;
    sel = w.states[player].capital;
    dirty = true;
    auto pcm = [](const string& src) {
        vector<Sint16> v(src.size() / 4);
        auto digit = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
        for (size_t j = 0; j < v.size(); j++) {
            auto b = src.data() + 4 * j;
            v[j] = Sint16(digit(b[0]) * 16 + digit(b[1]) + digit(b[2]) * 4096 + digit(b[3]) * 256);
        }
        return v;
    };
    auto track = pcm(p.music), cue = pcm(p.effect);
    music.change([&] {
        music.voices = {};
        music.loops[Music::Custom] = {};
        music.bank[Music::Custom].swap(track);
        music.bank[Music::Cue].swap(cue);
    });
}
void open26() {
    page26 = 1;
    issue26.clear();
    packs26.clear();
    stack26.clear();
    prepared26 = {};
    offset26 = 0;
    try {
        packs26 = studio::scan("mods");
    } catch (const exception&) {
        issue26 = "mods/ ?";
    }
}
void toggle26(int i) {
    auto it = find(stack26.begin(), stack26.end(), i);
    if (it == stack26.end())
        stack26.push_back(i);
    else
        stack26.erase(it);
    issue26.clear();
    prepared26 = {};
    if (stack26.empty())
        return;
    try {
        vector<string> files;
        for (int k : stack26)
            files.push_back(packs26[k].body);
        prepared26 = studio::compile(files);
    } catch (const exception& e) {
        issue26 = e.what();
    }
}
void run26() {
    if (!prepared26.project)
        return;
    seed = prepared26.project->seed;
    start(prepared26.project->player * 2);
    studio::launch(game, w, prepared26);
    bind26();
    page26 = 0;
    timer.paused = halt = true;
}
string clip26(string s, int n) {
    size_t i = 0;
    for (; i < s.size(); i++)
        if ((s[i] & 192) != 128 && !--n)
            return s.substr(0, i) + "…";
    return s;
}
void gallery26(const studio::Project& p) {
    for (int i = 0; i < 5940; i++) {
        int id = p.regions[i], x = 534 + i % 90 * 9, y = 150 + i / 90 * 9;
        C c = cell26(p, i, id ? p.places[id - 1].owner : 0, false);
        box(x, y, 9, 9, c);
        if (id && i % 90 && p.regions[i - 1] != id)
            box(x, y, 1, 9, bg, 150);
        if (id && i >= 90 && p.regions[i - 90] != id)
            box(x, y, 9, 1, bg, 150);
    }
    for (int j = 0; j < 6; j++) {
        int x = 542 + j % 3 * 276, y = 766 + j / 3 * 45;
        flag26(p.realms[j], x, y, 2);
        text(x + 52, y, clip26(p.realms[j].name, 18), 17, j == p.player ? gold : ink);
    }
}
void relic26(const studio::Project& p) {
    if (!p.texture.empty())
        for (int i = 0; i < 4096; i++)
            box(1100 + i % 64 * 3, 372 + i / 64 * 3, 3, 3,
                stoul(p.texture.substr(i * 6, 6), nullptr, 16));
    if (p.mesh.empty())
        return;
    pen(gold);
    double t = moment * .55;
    for (size_t i = 0; i < p.mesh.size(); i += 3) {
        SDL_Point path[4];
        for (int j = 0; j < 3; j++) {
            auto& a = p.mesh[i + j];
            path[j] = {1196 + int(.112 * (a[0] * cos(t) - a[2] * sin(t))), 468 - int(.112 * a[1])};
        }
        path[3] = path[0];
        SDL_RenderDrawLines(r, path, 4);
    }
}
void view26() {
    box(0, 0, 1440, 930, 0x0d1e26);
    box(48, 100, 1344, 1, line);
    text(54, 34, "ASHEN CROWNS    /    MASTER OF CREATION", 29, gold, 0, true);
    button(1190, 28, 193, 49, tr("Назад", "Back", "Späť") + "   Esc", [this] { page26 = 0; });
    if (page26 == 1) {
        text(65, 145, tr("Проекты", "Projects", "Projekty") + "   /   mods", 25, ink, 0, true);
        wrap25(65, 200,
               tr("Сначала выберите мир, затем дополнения со знаком +.",
                  "Select a world first, then add patches marked +.",
                  "Najprv vyber svet, potom doplnky označené +."),
               18, 38, dim);
        for (int j = 0; j < 8 && offset26 + j < int(packs26.size()); j++) {
            int i = j + offset26;
            auto it = find(stack26.begin(), stack26.end(), i);
            bool on = it != stack26.end();
            button(
                65, 282 + j * 51, 409, 44,
                (on ? to_string(it - stack26.begin() + 1) + "    " : "") +
                    clip26(packs26[i].name, 28),
                [this, i] { toggle26(i); }, on, 17);
        }
        button(65, 705, 64, 43, "‹", [this] { offset26 = max(0, offset26 - 8); });
        button(134, 705, 64, 43, "›", [this] {
            if (offset26 + 8 < int(packs26.size()))
                offset26 += 8;
        });
        button(207, 705, 267, 43, tr("Обновить", "Refresh", "Obnoviť"), [this] { open26(); });
        if (prepared26.project) {
            auto& p = *prepared26.project;
            gallery26(p);
            button(932,805,412,60,tr("Редактор мира","World editor","Editor sveta")+"   E",[this]{edit27();},true,20);
            text(64, 764, "Seed " + to_string(p.seed) + "    /    " + to_string(p.ships) + " ⚓",
                 17, green);
            button(
                65, 805, 408, 60,
                tr("Начать кампанию", "Start campaign", "Spustiť kampaň") + "   ↵",
                [this] { run26(); }, true, 21);
        } else {
            box(534, 150, 810, 594, 0x142d37);
            text(938, 352, "✦", 91, gold, 1);
            text(938, 485, "Studio.html   →   mods/*.json", 26, ink, 1, true);
        }
    } else {
        auto& s = game.workshop;
        auto& p = *s.project;
        box(971, 156, 407, 515, mid);
        flag26(p.realms[player], 1095, 202, 8);
        if (p.texture.empty() && p.mesh.empty()) {
            int kin = game.line.throne[player];
            if (kin >= 0 && kin < int(game.court.size())) {
                portrait(player * 2, 1075, 345, 200, kin);
                text(1175, 557, clip26(game.court[kin].name, 22), 22, ink, 1);
            }
        }
        relic26(p);
        text(1175, 605, clip26(p.realms[player].house, 20), 26, gold, 1, true);
        text(75, 157, clip26(p.name, 42) + "     /     " + to_string(w.elapsed), 21, green);
        if (s.node < 0 || w.elapsed < p.trigger) {
            text(75, 245,
                 s.node < 0 ? tr("История завершена", "The end", "Koniec")
                            : tr("Начало в день ", "Starts on day ", "Začína dňom ") +
                                  to_string(p.trigger),
                 33, gold, 0, true);
        } else {
            auto& n = p.nodes[s.node];
            text(75, 219, to_string(s.node + 1) + "   " + clip26(n.title, 38), 29, gold, 0, true);
            wrap25(75, 294, n.body, 19, 68);
            string q[] = {"—",
                          "F8 / " + tr("Контракты", "Contracts", "Zmluvy"),
                          "F8 / " + tr("Экспедиции", "Expeditions", "Výpravy"),
                          "F7 / " + tr("Продажи", "Sales", "Predaje"),
                          tr("Дуэли", "Duels", "Súboje"),
                          "F7 / " + tr("Морские победы", "Sea victories", "Námorné výhry")};
            int skill = game.road.skill[n.skill] + game.book.bonus(n.skill);
            if (n.quest)
                text(75, 548,
                     q[n.quest] + "  " + to_string(studio::progress(game, n.quest) - s.base) + "/" +
                         to_string(n.amount),
                     18, gold);
            text(75, 590,
                 string("A     ") + tr("Навык", "Skill", "Zručnosť") + " #" +
                     to_string(n.skill + 1) + "   " + to_string(skill) + "/" + to_string(n.need) +
                     "     •     " + tr("Казна", "Treasury", "Pokladnica") + "  " +
                     to_string(n.gold) + (n.script.empty() ? "" : " + Lua") + "    •    " +
                     tr("Лояльность", "Loyalty", "Vernosť") + "  " + to_string(n.loyalty),
                 17, green);
            for (int j : {0, 1})
                button(
                    75, 634 + j * 62, 843, 54,
                    (j ? "B    " : "A    ") + clip26(j ? n.right : n.left, 57),
                    [this, j] {
                        try {
                            if (!studio::choose(game, w, j))
                                issue26 = tr("Проверьте цель, навык и казну",
                                             "Check objective, skill and treasury",
                                             "Skontroluj cieľ, zručnosť a pokladnicu");
                            else {
                                issue26.clear();
                                music.play(game.workshop.project->effect.empty() ? Music::Click
                                                                                 : Music::Cue);
                            }
                        } catch (const exception& e) {
                            issue26 = e.what();
                        }
                    },
                    !j, 18);
        }
        button(970, 696, 410, 54,
               tr("Поход", "March", "Pochod") + "   /   " + to_string(p.army) + " × " +
                   to_string(p.foes),
               [this] {
                   if (studio::battle(game, w)) {
                       page26 = 0;
                       sel = game.b.land;
                       halt = true;
                       resetBattleCamera();
                   } else
                       issue26 = tr("Нужны общая граница и право войны",
                                    "Check border and war status", "Skontroluj hranicu a vojnu");
               });
        button(970, 763, 410, 54,
               tr("Морской бой", "Naval battle", "Námorná bitka") + "   /   " + to_string(p.ships),
               [this] {
                   voyage24();
                   if (panel == 33) {
                       page26 = 0;
                       game.passage.muster(game.workshop.project->ships);
                   } else
                       issue26 = "F7 unavailable";
               });
    }
    if (!issue26.empty())
        text(65, 877, clip26(issue26, 108), 17, 0xffaf87);
}
void overlays26() {
    if (game.workshop.project && !page26 && !menu && !travel && !modal() && !game.b.land &&
        game.road.mode == quest::Map) {
        button(
            845, 831, 221, 35,
            "F10   /   " + tr("Сценарий", "Scenario", "Scenár") +
                (game.workshop.alert ? "   ✦" : ""),
            [this] {
                page26 = 2;
                issue26.clear();
            },
            game.workshop.alert);
    }
    if (profile26) {
        auto t = times26;
        int count = min<unsigned>(samples26, t.size());
        sort(t.begin(), t.begin() + count);
#ifdef _WIN32
        string stat = "  clock " + to_string(int(1000. * clock() / CLOCKS_PER_SEC)) + " ms";
#else
        string stat = "  CPU " + to_string(int(1000. * clock() / CLOCKS_PER_SEC)) + " ms";
        struct rusage ru{};
        if (!getrusage(RUSAGE_SELF, &ru))
            stat += "   RSS peak " +
                    to_string(ru.ru_maxrss /
#ifdef __APPLE__
                              1048576
#else
                              1024
#endif
                              ) +
                    " MiB";
#endif
        box(10, 9, 1240, 33, bg, 245);
        text(18, 15,
             "F11    p50 / p95   " + to_string(int(t[count / 2])) + " / " +
                 to_string(int(t[count * 95 / 100])) + " ms    " + stat+"   p99 "+to_string(int(t[count*99/100]))+" ms   "+
                 (oceanGL.gpuMs>0?"GL "+to_string(oceanGL.gpuMs).substr(0,5)+" ms  "+to_string(oceanGL.uploadBytes/1024)+" KiB":""),
             16, green);
    }
    if (console26) {
        box(15, 748, 1410, 154, bg, 248);
        text(29, 760, "F11    /    fps    ·    inspect 0…719  (F3)    ·    status    ·    Esc", 17,
             gold);
        string result = response26;
        if (travel && entity26 >= 0) {
            auto& pop = travel->people;
            auto a = pop.identity[entity26];
            auto b = pop.needs[entity26];
            auto pos = pop.motion[entity26].p;
            result = "ECS #" + to_string(entity26) + "   Family " + to_string(a.family) + "  Age " +
                     to_string(a.age) + "  Job " + to_string(a.job) + "  Hunger " +
                     to_string(int(b.hunger)) + "  Fatigue " + to_string(int(b.fatigue)) +
                     "  X/Z " + to_string(pos.x) + " / " + to_string(pos.z);
        }
        text(29, 801, result, 18, green);
        text(29, 850, ">  " + command26 + "_", 20);
    }
}
bool input26(const SDL_Event& e) {
    if (e.type == SDL_QUIT)
        return false;
    if (e.type == SDL_KEYDOWN && !e.key.repeat) {
        auto k = e.key.keysym.sym;
        if (k == SDLK_F11) {
            profile26 = !profile26;
            return true;
        }
        if (k == SDLK_BACKQUOTE || (console26 && k == SDLK_ESCAPE)) {
            console26 = !console26;
            command26.clear();
            if (console26)
                SDL_StartTextInput();
            else
                SDL_StopTextInput();
            return true;
        }
        if (console26) {
            if (k == SDLK_BACKSPACE && !command26.empty())
                command26.pop_back();
            if (k == SDLK_RETURN) {
                istringstream words(command26);
                string op;
                words >> op;
                int id;
                entity26 = -1;
                response26 = "?";
                if (op == "fps") {
                    profile26 = !profile26;
                    response26 = "OK";
                }
                if (op == "status")
                    response26 = "Seed " + to_string(seed) + " / day " + to_string(w.elapsed) +
                                 " / " +
                                 (game.workshop.project ? game.workshop.project->name : "standard");
                if (op == "inspect" && words >> id && id >= 0 && id < ashen::residents) {
                    entity26 = id;
                    response26 = "F3 / ECS";
                }
                command26.clear();
            }
            return true;
        }
        if (page26 && k == SDLK_ESCAPE) {
            page26 = 0;
            buttons.clear();
            return true;
        }
        if (page26 == 1 && k == SDLK_RETURN) {
            run26();
            buttons.clear();
            return true;
        }
        if (!page26 && menu && (page20 == Title || page20 == Closed) && !settings19 && !panel &&
            k == SDLK_F9) {
            open26();
            buttons.clear();
            return true;
        }
        if (!page26 && !menu && game.workshop.project && !travel && !modal() && !game.b.land &&
            game.road.mode == quest::Map && k == SDLK_F10) {
            page26 = 2;
            buttons.clear();
            issue26.clear();
            return true;
        }
    }
    if (console26) {
        if (e.type == SDL_TEXTINPUT)
            for (char c : string(e.text.text))
                if (c >= 32 && c < 127 && c != '`' && command26.size() < 66)
                    command26 += c;
        return true;
    }
    if (!page26)
        return false;
    if (e.type == SDL_MOUSEMOTION) {
        mx = e.motion.x;
        my = e.motion.y;
    }
    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
        click(e.button.x, e.button.y);
    return true;
}
