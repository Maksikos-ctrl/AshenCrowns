int dietTab = 0, category = 0, proposal23 = 1, partner23 = 1, region23 = 0, room23 = 0, dye = 2, badge23 = 0,
    kind23 = 1;
string charterName, notice23;
bool editName = false, priorPause = true;
double orbit23 = 0;
static constexpr C heraldry[] = {0x953953, 0x457a88, 0x38694f, 0x944021,
                                 0x483e82, 0x344962, 0x216d72, 0x70435a};
void banner23(int x, int y, int size, int tint, int motif) {
    int u = size / 10;
    C c = heraldry[tint];
    box(x, y, 10 * u, 11 * u, c);
    for (int j = 0; j < 5 * u; j++)
        box(x + j, y + 11 * u + j, 10 * u - 2 * j, 1, c);
    if (motif == 0 || motif == 3)
        box(x + 4 * u, y, 2 * u, 12 * u, gold);
    if (motif == 1 || motif == 3)
        box(x, y + 4 * u, 10 * u, 2 * u, gold);
    if (motif == 2)
        for (int j = 0; j < 10 * u; j++)
            box(x + j, y + j, 1, 2 * u, gold);
    box(x - u, y - u, 12 * u, u, gold);
    box(x + 3 * u, y + 3 * u, 4 * u, 4 * u, bg);
    box(x + 4 * u, y + 4 * u, 2 * u, 2 * u, gold);
}
void openDiet() {
    if (menu || modal() || travel || game.b.land || game.road.mode != quest::Map || settings19 ||
        cinema >= 0 || page20 != Closed)
        return;
    priorPause = timer.paused;
    openPanel(32);
    dietTab = 0;
    category = 0;
    proposal23 = 1;
    partner23 = (player + 1) % 6;
    region23 = max(0, w.states[player].capital - 1);
    notice23.clear();
    editName = false;
    charterName = tr("Новая Заря", "New Dawn", "Nové Zore");
}
void affirm23(bool ok) {
    notice23 = ok ? tr("Решение принято", "Action completed", "Rozhodnutie prijaté")
                  : tr("Условия не выполнены", "Requirements not met", "Podmienky nesplnené");
    if (ok)
        music.play(Music::Gavel, .74);
}
void switch23(int k) {
    editName = false;
    SDL_StopTextInput();
    notice23.clear();
    dietTab = k;
    if (k == 4) {
        region23 = 120;
        for (int i = 120; i < 240; i++)
            if (game.sovereign(w, i) == player) {
                region23 = i;
                break;
            }
    }
}
bool stateInput(const SDL_Event& e) {
    if (e.type == SDL_QUIT)
        return false;
    if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym == SDLK_F6 && panel != 32) {
        openDiet();
        return true;
    }
    if (panel != 32)
        return false;
    if (e.type == SDL_MOUSEMOTION) {
        mx = e.motion.x;
        my = e.motion.y;
    }
    if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
        click(e.button.x, e.button.y);
    if (editName && e.type == SDL_TEXTINPUT && charterName.size() + strlen(e.text.text) <= 36)
        charterName += e.text.text;
    if (e.type == SDL_KEYDOWN) {
        int k = e.key.keysym.sym;
        if (editName) {
            if (k == SDLK_BACKSPACE && !charterName.empty()) {
                auto last = charterName.size() - 1;
                while (last && (charterName[last] & 192) == 128)
                    --last;
                charterName.resize(last);
            }
            if (k == SDLK_RETURN || k == SDLK_ESCAPE) {
                editName = false;
                SDL_StopTextInput();
            }
            return true;
        }
        if (k == SDLK_ESCAPE || k == SDLK_F6) {
            panel = 0;
            timer.paused = priorPause;
        }
        if (k == SDLK_LEFT || k == SDLK_RIGHT)
            switch23((dietTab + (k == SDLK_RIGHT ? 1 : 6)) % 7);
        if (k == SDLK_q || k == SDLK_e)
            orbit23 = clamp(orbit23 + (k == SDLK_q ? -.09 : .09), -.51, .51);
    }
    return true;
}
void stateView() {
    auto& c = game.council;
    auto& state = c.realm[player];
    auto label = [&](const diet::Label& v) { return v[lang]; };
    static const diet::Label forms[] = {
        {"Феодальная монархия", "Feudal monarchy", "Feudálna monarchia"},
        {"Абсолютная монархия", "Absolute monarchy", "Absolútna monarchia"},
        {"Выборная монархия", "Elective monarchy", "Volebná monarchia"},
        {"Конституционная монархия", "Constitutional monarchy", "Ústavná monarchia"},
        {"Торговая республика", "Merchant republic", "Obchodná republika"},
        {"Теократия", "Theocracy", "Teokracia"},
        {"Племенной союз", "Tribal union", "Kmeňový zväz"},
        {"Империя", "Empire", "Ríša"}};
    static const diet::Label bloc[] = {{"Знать", "Nobles", "Šľachta"},
                                       {"Купцы", "Merchants", "Kupci"},
                                       {"Духовенство", "Clergy", "Duchovní"},
                                       {"Армия", "Military", "Vojsko"},
                                       {"Реформаторы", "Reformers", "Reformátori"},
                                       {"Традиционалисты", "Traditionalists", "Tradicionalisti"},
                                       {"Общины", "Commons", "Obce"}};
    static const diet::Label tabs[] = {
        {"Парламент", "Assembly", "Snem"},     {"Законы", "Laws", "Zákony"},
        {"Перепись", "Census", "Sčítanie"},    {"Державы", "Diplomacy", "Diplomacia"},
        {"Новая земля", "Charter", "Listina"}, {"Аудиенции", "Audiences", "Audiencie"},
        {"Летопись", "Trends", "Vývoj"}};
    static const diet::Label cats[] = {{"Налоги", "Taxes", "Dane"},
                                       {"Служба", "Military", "Služba"},
                                       {"Вера", "Religion", "Viera"},
                                       {"Торговля", "Commerce", "Obchod"},
                                       {"Образование", "Education", "Vzdelanie"},
                                       {"Земля", "Land", "Pôda"},
                                       {"Свободы", "Rights", "Práva"},
                                       {"Суд", "Justice", "Súdy"},
                                       {"Власть", "Authority", "Moc"},
                                       {"Наследование", "Succession", "Nástupníctvo"},
                                       {"Конституция", "Constitution", "Ústava"}};
    static const diet::Label accords[] = {{"Торговля", "Trade", "Obchod"},
                                          {"Оборона", "Defence", "Obrana"},
                                          {"Вассалитет", "Vassalage", "Vazalstvo"},
                                          {"Протекторат", "Protectorate", "Protektorát"},
                                          {"Личная уния", "Personal union", "Personálna únia"}};
    auto title = [&](int n) {
        return n >= 60 ? label(forms[n - 60]) : label(diet::code()[n].name);
    };
    auto name = [&](int a) { return game.nationName(w, a); };
    auto issue = [&](int id) {
        int n = 0;
        for (int b = 0; b < 7; b++)
            n += diet::votes(state, id, b);
        return n;
    };
    auto stat = [&](int x, int y, string a, long long b, C color = ink) {
        text(x, y, a, 16, dim);
        text(x, y + 24, to_string(b), 28, color, 0, true);
    };
    auto plate = [&](int x, int y, int ww, int hh) {
        box(x, y, ww, hh, 0x162f3a);
        box(x, y, ww, hh, 0x38505a, 255, true);
        box(x, y, ww, 2, 0x766346);
    };
    auto meter = [&](int x, int y, int v, int len) {
        box(x, y, len, 7, 0x091b25);
        box(x, y, len * clamp(v, 0, 100) / 100, 7, v < 40 ? red7 : green);
    };
    box(0, 0, W, H, 0x0b1c26);
    box(0, 0, W, 106, 0x142d38);
    banner23(48, 21, 50, player, player % 4);
    text(125, 14, tr("Государственный совет", "Council of state", "Štátna rada"), 33, gold, 0,
         true);
    text(125, 62,
         label(forms[state.form]) + "    /    " + to_string(w.month) + " · " + to_string(w.year),
         18, ink);
    stat(628, 20, tr("Казна", "Treasury", "Pokladnica"), w.states[player].gold, gold);
    stat(811, 20, tr("Стабильность", "Stability", "Stabilita"), state.stability, green);
    stat(983, 20, tr("Мандат", "Mandate", "Mandát"), state.mandate);
    stat(1110, 20, tr("Власть", "Authority", "Moc"), state.center);
    button(1243, 27, 162, 49, tr("Карта   Esc", "Map   Esc", "Mapa   Esc"), [this] {
        SDL_StopTextInput();
        panel = 0;
        editName = false;
        timer.paused = priorPause;
    });
    for (int j = 0; j < 7; j++)
        button(
            34 + j * 197, 122, 189, 49, label(tabs[j]), [this, j] { switch23(j); }, dietTab == j, 18);
    int motion = state.pending >= 0 ? state.pending : proposal23;
    if (dietTab == 0) {
        plate(34, 199, 803, 635);
        plate(859, 199, 546, 635);
        text(72, 226, tr("Палата  ста", "Chamber of a hundred", "Snem stovky"), 30, gold, 0, true);
        text(72, 275,
             (state.pending < 0 ? tr("Прогноз", "Forecast", "Odhad")
                                : tr("На голосовании", "On the floor", "Hlasovanie")) +
                 "    /    " + title(motion),
             20);
        int yes = issue(motion), seat = 0;
        for (int row = 0; row < 5; row++) {
            int qty = 12 + row * 4;
            for (int j = 0; j < qty; j++, seat++) {
                double t = .09 + (3.14159 - .18) * j / (qty - 1), rr = 155 + row * 44;
                int x = 430 + int(cos(t) * rr), y = 667 - int(sin(t) * rr);
                C tone = seat < yes ? 0x81d0af : 0xc57968;
                for (int b = -11; b <= 11; b++) {
                    int v = int(sqrt(121 - b * b));
                    box(x - v, y + b, 2 * v + 1, 1, tone);
                }
                box(x - 6, y - 5, 12, 2, ink, 96);
            }
        }
        text(430, 582, to_string(yes) + " / 100", 38,
             yes >= diet::majority(state, motion) ? green : red7, 1, true);
        text(430, 642,
             tr("Порог   ", "Threshold   ", "Hranica   ") +
                 to_string(diet::majority(state, motion)),
             18, ink, 1);
        text(83, 708,
             state.pending >= 0
                 ? tr("До голосования, мес.  ", "Months to vote  ", "Mesiace do hlasovania  ") +
                       to_string(state.due - c.months)
             : state.result == 0
                 ? tr("Выберите проект во вкладке законов", "Select a bill under Laws",
                      "Vyberte návrh v zákonoch")
                 : (state.result > 0 ? tr("Принято ", "Passed ", "Schválené ")
                                     : tr("Отклонено ", "Rejected ", "Zamietnuté ")) +
                       to_string(state.ayes) + "/100",
             19);
        button(81, 757, 316, 47, label(tabs[1]), [this] { switch23(1); }, true, 18);
        button(411, 757, 379, 47,
               tr("Переговоры   ·   35 зол.", "Canvass   ·   35 gold", "Rokovanie   ·   35 zl."),
               [this] { affirm23(game.lobby(w, player)); });
        text(887, 228, tr("Влияние фракций", "Political blocs", "Politické skupiny"), 26, gold, 0,
             true);
        text(887, 274,
             tr("Доверие                                    За / мест",
                "Trust                                     For / seats",
                "Dôvera                                Za / miesta"),
             16, dim);
        for (int j = 0; j < 7; j++) {
            int y = 316 + 61 * j;
            text(890, y, label(bloc[j]), 17);
            meter(891, y + 29, state.trust[j], 269);
            text(1187, y + 6, to_string(state.trust[j]) + "%", 17, dim);
            text(1370, y + 6,
                 to_string(diet::votes(state, motion, j)) + " / " + to_string(state.seats[j]), 19,
                 gold, 2);
        }
        text(890, 763,
             tr("Напряжение", "Unrest", "Napätie") + "    " + to_string(state.pressure) + " / 100",
             18);
        meter(890, 798, state.pressure, 479);
    } else if (dietTab == 1) {
        plate(34, 199, 300, 643);
        plate(351, 199, 554, 643);
        plate(922, 199, 483, 643);
        for (int j = 0; j < 11; j++)
            button(
                53, 216 + j * 56, 262, 47, label(cats[j]),
                [this, j] {
                    category = j;
                    proposal23 = j == 10 ? 60 + (game.council.realm[player].form + 1) % 8
                                    : j * 6 + (game.council.realm[player].laws[j] + 1) % 6;
                    notice23.clear();
                },
                category == j, 17);
        int active = category == 10 ? 60 + state.form : category * 6 + state.laws[category];
        text(378, 226, label(cats[category]), 27, gold, 0, true);
        for (int i = 0; i < (category == 10 ? 8 : 6); i++) {
            int id = category * 6 + i;
            button(
                376, 283 + i * 63, 500, 54, (id == active ? "◆  " : "") + title(id),
                [this, id] {
                    proposal23 = id;
                    notice23.clear();
                },
                id == proposal23, 19);
        }
        text(946, 226, tr("Проект", "Bill", "Návrh"), 27, gold, 0, true);
        text(946, 272, title(proposal23), 20);
        if (category < 10) {
            auto before = diet::effects(state);
            auto copy = state;
            copy.laws[category] = proposal23 % 6;
            auto after = diet::effects(copy);
            string stats[] = {
                tr("Казна в месяц", "Treasury / month", "Zlato mesačne"),
                tr("Свободы", "Liberties", "Slobody"), tr("Знания", "Knowledge", "Vedomosti"),
                tr("Порядок", "Order", "Poriadok"), tr("Снабжение", "Supply", "Zásoby")};
            for (int i = 0; i < 5; i++) {
                int delta = after[i] - before[i];
                text(949, 334 + 45 * i, stats[i], 18, dim);
                text(1362, 334 + 45 * i, num(delta), 20,
                     delta > 0   ? green
                     : delta < 0 ? red7
                                 : ink,
                     2);
            }
        } else {
            stat(949, 337, tr("Порог обычного закона", "Ordinary majority", "Bežná väčšina"),
                 diet::majority(
                     [&] {
                         auto cp = state;
                         cp.form = proposal23 - 60;
                         return cp;
                     }(),
                     1));
            text(949, 445,
                 tr("Империя от 50 000 жителей", "Empire requires 50,000 people",
                    "Ríša od 50 000 obyvateľov"),
                 17, dim);
        }
        stat(949, 565, tr("За", "In favour", "Za"), issue(proposal23), green);
        stat(1163, 565, tr("Порог", "Threshold", "Hranica"), diet::majority(state, proposal23));
        text(949, 651,
             tr("Мандат   −10", "Mandate   −10", "Mandát   −10") + "   /   " +
                 to_string(category == 10 ? 4 : 2) + tr(" мес.", " months", " mes."),
             18, dim);
        text(949, 693,
             state.pending >= 0
                 ? tr("Другой проект на рассмотрении", "A bill is pending", "Prebieha hlasovanie")
             : state.cool > c.months
                 ? tr("Перерыв, мес. ", "Recess in months ", "Prestávka ") +
                       to_string(state.cool - c.months)
                 : tr("◆   Действующий закон", "◆   Current law", "◆   Platný zákon"),
             16, gold);
        button(
            945, 748, 434, 62,
            tr("Внести на голосование", "Submit to vote", "Predložiť na hlasovanie"),
            [this] {
                bool ok = game.introduce(w, player, proposal23);
                if (ok)
                    dietTab = 0;
                affirm23(ok);
            },
            true, 19);
    } else if (dietTab == 2 || dietTab == 4) {
        bool grant = dietTab == 4;
        int i = region23;
        int owner = game.sovereign(w, i);
        auto& district = c.district[i];
        string place = i < 60    ? w.lands[i].name
                       : i < 120 ? game.islandNames[i - 60]
                                 : game.names18[i - 120];
        plate(34, 199, 621, 638);
        plate(674, 199, 731, 638);
        button(58, 226, 60, 45, "<", [this, grant] {
            if (--region23 < (grant ? 120 : 0))
                region23 = 239;
        });
        button(571, 226, 60, 45, ">", [this, grant] {
            if (++region23 >= 240)
                region23 = grant ? 120 : 0;
        });
        text(345, 230, to_string(i + 1) + "   " + place, 22, gold, 1, true);
        text(345, 295, name(owner), 19, ink, 1);
        if (!grant) {
            for (int j = 0; j < 240; j++) {
                int a = game.sovereign(w, j);
                int x = 68 + j % 20 * 28, y = 363 + j / 20 * 31;
                box(x, y, 23, 26, a < 0 ? 0x263e47 : heraldry[a % 8]);
                if (j == i)
                    box(x - 2, y - 2, 27, 30, gold, 255, true);
                buttons.push_back({{x, y, 27, 30}, [this, j] { region23 = j; }});
            }
            text(68, 756,
                 tr("Выберите любую из 240 провинций", "Select one of 240 provinces",
                    "Vyberte jednu z 240 provincií"),
                 18, dim);
            string cls[] = {tr("Крестьяне", "Farmers", "Roľníci"),
                            tr("Ремесленники", "Artisans", "Remeselníci"),
                            tr("Купцы", "Merchants", "Obchodníci"),
                            tr("Рабочие", "Workers", "Robotníci"),
                            tr("Военные", "Soldiers", "Vojaci"),
                            tr("Духовенство", "Clergy", "Duchovní"),
                            tr("Знать", "Nobility", "Šľachta")};
            int pop = game.inhabitants(w, i);
            stat(704, 228, tr("Жителей", "Residents", "Obyvatelia"), pop, gold);
            stat(925, 228, tr("Образование %", "Education %", "Vzdelanie %"), district.school);
            stat(1167, 228, tr("Безработица %", "Jobless %", "Bez práce %"), district.jobless);
            for (int j = 0; j < 7; j++) {
                int y = 332 + 50 * j;
                text(705, y, cls[j], 18);
                box(928, y + 7, 297, 9, bg);
                box(928, y + 7, int(297LL * district.people[j] / max(1, pop)), 9, green);
                text(1369, y, to_string(district.people[j]), 18, gold, 2);
            }
            text(705, 692,
                 tr("Культура", "Culture", "Kultúra") + "   /   " + name(district.identity), 18);
            text(705, 734,
                 tr("Интеграция", "Integration", "Integrácia") + "   " +
                     to_string(district.integration) + "%",
                 18);
            meter(705, 780, district.integration, 659);
        } else {
            banner23(268, 377, 150, c.founder >= 0 ? c.flag : dye,
                     c.founder >= 0 ? c.pattern : badge23);
            text(345, 694, c.founder >= 0 ? c.name : charterName, 24, gold, 1, true);
            text(706, 230, tr("Хартия автономии", "Autonomy charter", "Listina autonómie"), 29,
                 gold, 0, true);
            text(706, 289,
                 tr("Нужна своя заморская колония и 100 золотых",
                    "Requires an overseas colony and 100 gold",
                    "Potrebujete zámorskú kolóniu a 100 zl."),
                 18);
            button(706, 350, 658, 58, editName ? charterName + "_" : charterName, [this] {
                editName = true;
                SDL_StartTextInput();
            });
            for (int k = 0; k < 8; k++) {
                int x = 706 + 82 * k;
                box(x, 440, 72, 48, heraldry[k]);
                if (k == dye)
                    box(x, 440, 72, 48, gold, 255, true);
                buttons.push_back({{x, 440, 72, 48}, [this, k] { dye = k; }});
            }
            for (int k = 0; k < 4; k++) {
                int x = 754 + 157 * k;
                banner23(x, 530, 50, dye, k);
                buttons.push_back({{x - 15, 520, 80, 100}, [this, k] { badge23 = k; }});
            }
            button(
                706, 688, 658, 67,
                c.founder >= 0
                    ? c.name
                    : tr("Учредить протекторат", "Found protectorate", "Založiť protektorát"),
                [this] {
                    editName = false;
                    SDL_StopTextInput();
                    affirm23(game.charterState(w, region23, dye, badge23, charterName));
                },
                true, 19);
        }
    } else if (dietTab == 3) {
        plate(34, 199, 395, 639);
        plate(447, 199, 958, 639);
        auto& ruler = c.realm[partner23];
        int row = 0;
        for (int a = 0; a < (c.founder >= 0 ? 16 : 15); a++)
            if (a != player) {
                button(
                    53, 214 + row++ * 41, 356, 37, name(a),
                    [this, a] {
                        partner23 = a;
                        notice23.clear();
                    },
                    a == partner23, 16);
            }
        banner23(488, 235, 60, partner23 == 15 ? c.flag : partner23 % 8,
                 partner23 == 15 ? c.pattern : partner23 % 4);
        text(583, 226, name(partner23), 27, gold, 0, true);
        text(583, 274, label(forms[ruler.form]), 18);
        string royals[] = {"Eran",  "Alva", "Harek", "Sila", "Thoren", "Elis",
                           "Zoran", "Vela", "Orin",  "Esra", "Arol",   "Asta"};
        auto person = [&](int id) -> string {
            return partner23 < 6 ? (game.living(id) ? game.court[id].name : "—") : royals[id % 12];
        };
        text(478, 341,
             tr("Правитель", "Ruler", "Vládca") + "   /   " + person(ruler.chief) + "   ·   " +
                 to_string(ruler.age),
             18, ink);
        text(955, 341, tr("Наследник", "Heir", "Dedič") + "   /   " + person(ruler.successor), 17,
             gold);
        stat(478, 389, tr("Поколение", "Generation", "Generácia"), ruler.generation);
        stat(668, 389, tr("Армия", "Army", "Armáda"), ruler.levy);
        stat(858, 389, tr("Казна", "Treasury", "Zlato"), ruler.treasury);
        stat(1048, 389, tr("Население", "Population", "Obyvatelia"), ruler.population);
        text(478, 469,
             tr("Противовес", "Coalition target", "Cieľ koalície") + "   /   " +
                 name(ruler.against),
             17, dim);
        text(478, 504, tr("Сюзерен", "Overlord", "Suzerén") + "   /   " + name(ruler.patron), 17,
             dim);
        if (partner23 >= 6 && partner23 < 15) {
            int idx = c.head[partner23 - 6], kids = 0;
            auto& family = c.kin;
            for (auto& child : family)
                if (child.parent == idx && child.died < 0)
                    kids++;
            text(954, 469,
                 tr("Дети", "Children", "Deti") + "   " + to_string(kids) + "    /    " +
                     tr("Супруг", "Spouse", "Partner") + "   " +
                     (family[idx].partner >= 0 ? person(family[family[idx].partner].name) : "—"),
                 17, ink);
        }
        for (int k = 0; k < 5; k++)
            button(
                477 + 180 * k, 565, 173, 51, label(accords[k]),
                [this, k] {
                    kind23 = k + 1;
                    notice23.clear();
                },
                kind23 == k + 1, 15);
        int score = game.acceptance(w, player, partner23, kind23);
        string answer = ruler.capital < 0 ? tr("Нет столицы", "No capital", "Bez hlavného mesta")
                        : score == -100
                            ? tr("Недоступно", "Unavailable", "Nedostupné")
                            : tr("Готовность", "Acceptance", "Súhlas") + "   " + num(score);
        for (auto t : c.pacts)
            if ((t.a == player && t.b == partner23) || (t.a == partner23 && t.b == player))
                answer = label(accords[t.kind - 1]) + "   /   " + to_string(t.end - c.months) +
                         tr(" мес.", " months", " mes.");
        text(479, 664, answer, 21, score >= 0 ? green : gold);
        button(
            951, 643, 414, 62,
            tr("Предложить   ·   25 зол.", "Propose   ·   25 gold", "Navrhnúť   ·   25 zl."),
            [this] { affirm23(game.negotiate(w, player, partner23, kind23)); }, score >= 0, 18);
        text(480, 754,
             tr("При согласии от 0 договор вступает в силу сразу.",
                "A score of 0 or higher ratifies the pact.",
                "Pri skóre 0 alebo vyššom zmluva platí ihneď."),
             17, dim);
    } else if (dietTab == 5) {
        static const diet::Label halls[] = {{"Парламент", "Parliament", "Parlament"},
                                            {"Королевский суд", "High court", "Kráľovský súd"},
                                            {"Посольство", "Embassy", "Veľvyslanectvo"},
                                            {"Университет", "University", "Univerzita"},
                                            {"Ратуша", "Town hall", "Radnica"},
                                            {"Темница", "Prison", "Žalár"},
                                            {"Зал коронации", "Coronation", "Korunovácia"}};
        static const diet::Label choices[] = {
            {"Созвать депутатов", "Convene delegates", "Zvolať snem"},
            {"Разобрать жалобы", "Hear appeals", "Riešiť odvolania"},
            {"Принять послов", "Host envoys", "Prijať poslov"},
            {"Оплатить обучение", "Fund students", "Podporiť študentov"},
            {"Помочь горожанам", "Give relief", "Pomôcť mestu"},
            {"Нанять стражу", "Hire wardens", "Najať stráž"},
            {"Принести клятву", "Swear an oath", "Zložiť prísahu"}};
        static const diet::Label freeActs[] = {
            {"Потребовать голосов", "Demand votes", "Žiadať hlasy"},
            {"Издать указ", "Issue decree", "Vydať výnos"},
            {"Отправить письма", "Send letters", "Poslať listy"},
            {"Назначить ректора", "Name a rector", "Menovať rektora"},
            {"Объявить сбор", "Order a levy", "Nariadiť zbierku"},
            {"Провести обыск", "Order a search", "Nariadiť prehliadku"},
            {"Утвердить титул", "Claim title", "Potvrdiť titul"}};
        for (int j = 0; j < 7; j++)
            button(
                34 + j * 197, 202, 189, 42, label(halls[j]),
                [this, j] {
                    room23 = j;
                    notice23.clear();
                },
                room23 == j, 16);
        SDL_Rect area{34, 266, 893, 576};
        field.greatHall(game, w, player, game.line.throne[player], -1, moment,
                        orbit23 + sin(moment * .4) * .08, area, room23);
        box(34, 266, 893, 576, gold, 255, true);
        plate(950, 266, 455, 576);
        text(980, 297, label(halls[room23]), 26, gold, 0, true);
        text(980, 358, game.leaders[game.hero].name, 20);
        text(980, 404, tr("Поворот камеры   Q / E", "Orbit camera   Q / E", "Kamera   Q / E"), 16,
             dim);
        text(980, 446,
             tr("Влияние", "Influence", "Vplyv") + "   /   " +
                 label(bloc[array{4, 5, 1, 4, 6, 3, 0}[room23]]),
             16, gold);
        button(
            978, 501, 398, 58, label(choices[room23]),
            [this] { affirm23(game.audience(w, room23, 0)); }, true, 18);
        text(981, 573, tr("−24 зол.    Доверие +7", "−24 gold    Trust +7", "−24 zl.    Dôvera +7"),
             17, green);
        button(
            978, 626, 398, 58, label(freeActs[room23]),
            [this] { affirm23(game.audience(w, room23, 1)); }, false, 18);
        text(981, 699,
             tr("Мандат +7    Доверие −6", "Mandate +7    Trust −6", "Mandát +7    Dôvera −6"), 17,
             dim);
        text(981, 777,
             tr("До приёма, мес.  ", "Wait in months  ", "Čakanie v mesiacoch  ") +
                 to_string(max(0, state.visits - c.months)),
             17, gold);
    } else {
        for (int k = 0; k < 3; k++) {
            int x = 34 + 464 * k;
            plate(x, 199, 442, 353);
            auto& h = state.history;
            string chart[] = {tr("Население", "Population", "Obyvatelia"),
                              tr("Казна", "Treasury", "Zlato"),
                              tr("Стабильность", "Stability", "Stabilita")};
            auto get = [k](diet::Year p) { return k == 0 ? p.pop : k == 1 ? p.cash : p.stability; };
            int peak = 1;
            for (auto p : h)
                peak = max(peak, get(p));
            text(x + 24, 224, chart[k], 23, gold, 0, true);
            text(x + 26, 271,
                 to_string(k == 0   ? state.population
                           : k == 1 ? w.states[player].gold
                                    : state.stability),
                 29, ink);
            for (int j = 0; j < 5; j++)
                box(x + 27, 353 + 39 * j, 389, 1, line);
            for (int j = 0; j < (int)h.size(); j++) {
                int val = int(155LL * get(h[j]) / peak);
                box(x + 28 + 11 * j, 509 - val, 8, val, k == 0 ? green : k == 1 ? gold : 0x84b7d1);
            }
        }
        plate(34, 573, 1371, 263);
        string items[] = {tr("Родились", "Births", "Narodení"),
                          tr("Умерли", "Deaths", "Úmrtia"),
                          tr("Переселились", "Migrated", "Migranti"),
                          tr("Смена сословия", "Mobility", "Mobilita"),
                          tr("Преступность", "Crime", "Zločin"),
                          tr("Коррупция", "Corruption", "Korupcia"),
                          tr("Реформы", "Reforms", "Reformy"),
                          tr("Перевороты", "Coups", "Prevraty"),
                          tr("Революции", "Revolutions", "Revolúcie"),
                          tr("Усобицы", "Civil wars", "Občianske vojny"),
                          tr("Коалиции", "Coalition entries", "Vstupy do koalície"),
                          tr("Договоры", "Treaties", "Zmluvy")};
        int values[] = {state.births,  state.deaths,   state.moved, state.mobility,
                        state.crime,   state.venality, c.approved,  c.coups,
                        c.revolutions, c.civil,        c.leagues,   c.deals};
        for (int j = 0; j < 12; j++)
            stat(63 + (j % 6) * 222, 602 + 104 * (j / 6), items[j], values[j], j < 6 ? ink : gold);
        text(63, 789,
             tr("Сверху — свои земли за месяц. Снизу — мир за кампанию. Графики по кварталам.",
                "Top row shows local monthly data. Bottom row covers the world since start. "
                "Quarterly charts.",
                "Hore mesačné údaje krajiny. Dole svet od začiatku. Štvrťročné grafy."),
             16, dim);
    }
    text(38, 873,
         notice23.empty() ? tr("Время остановлено. Вернитесь на карту, чтобы продолжить.",
                               "Time paused. Return to the map to continue.",
                               "Čas stojí. Pokračujte návratom na mapu.")
                          : notice23,
         18, gold);
    text(1405, 873, "E I R A V E L     /     2.7", 15, dim, 2);
}
