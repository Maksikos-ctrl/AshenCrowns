// Edit a detached copy. Only a successful round trip through the mod validator may launch.
bool editing27 = false, drawing27 = false, borders27 = false;
studio::Project draft27;
deque<studio::Project> history27;
int brush27 = 2, province27 = 0;
string note27;
void edit27() {
    if (!prepared26.project)
        return;
    draft27 = *prepared26.project;
    province27 = draft27.realms[draft27.player].capital;
    editing27 = true;
    drawing27 = false;
    history27.clear();
    note27.clear();
}
void remember27() {
    if (history27.size() == 12)
        history27.pop_front();
    history27.push_back(draft27);
    note27.clear();
}
void undo27() {
    if (history27.empty())
        return;
    draft27 = std::move(history27.back());
    history27.pop_back();
    note27.clear();
}
void commit27(bool play) {
    try {
        auto s = studio::rebuild(draft27);
        if (play) {
            prepared26 = std::move(s);
            editing27 = false;
            run26();
            return;
        }
        // Open a new file exclusively. Never truncate another mod.
        for (int i = 1; i <= 999; i++) {
            string fn = "mods/atelier-" + to_string(i) + ".json";
            if (filesystem::exists(fn))
                continue;
            FILE* f = fopen(fn.c_str(), "wbx");
            if (!f)
                break;
            bool ok = fwrite(s.source.data(), 1, s.source.size(), f) == s.source.size();
            if (fclose(f) || !ok) {
                remove(fn.c_str());
                break;
            }
            note27 = fn;
            return;
        }
        note27 = tr("Ошибка записи", "Write failed", "Chyba zápisu");
    } catch (const exception& e) {
        note27 = clip26(e.what(), 40);
    }
}
void desk27() {
    auto& p = draft27;
    box(0, 0, W, H, 0x0b1c25);
    text(64, 39, tr("Атлас владений", "Atlas of realms", "Atlas ríš"), 36, gold, 0, true);
    text(64, 92, clip26(p.name, 50) + "    /    " + to_string(p.seed), 17, dim);
    button(1190, 38, 190, 49, tr("Назад", "Back", "Späť") + "   Esc",
           [this] { editing27 = false; });
    C colors[] = {0x1d485b, 0x98b478, 0x39725c, 0x968d83, 0xc0a363, 0x4ea2be, 0xe4cc94};
    box(60, 140, 910, 670, line);
    for (int i = 0; i < studio::cells; i++) {
        int id = p.regions[i], x = 65 + i % 90 * 10, y = 145 + i / 90 * 10;
        C c = colors[p.terrain[i]];
        if (borders27 && id)
            c = p.realms[p.places[id - 1].owner].color;
        box(x, y, 10, 10, c);
        if (id) {
            C edge = id == province27 + 1 ? gold : 0x10232e;
            if (i % 90 == 0 || id != p.regions[i - 1])
                box(x, y, 1, 10, edge);
            if (i < 90 || id != p.regions[i - 90])
                box(x, y, 10, 1, edge);
            if (id == province27 + 1)
                box(x, y, 10, 10, gold, 60);
        }
    }
    text(64, 834,
         tr("ЛКМ рисовать   /   ПКМ выбрать провинцию   /   Z отменить",
            "Paint with LMB   /   Pick province with RMB   /   Z undo",
            "Ľavé tlačidlo kreslí   /   Pravé vyberá   /   Z späť"),
         19, ink);
    box(1000, 137, 383, 673, 0x132d37);
    button(1020, 157, 342, 43,
           borders27 ? tr("Границы", "Borders", "Hranice") : tr("Рельеф", "Terrain", "Terén"),
           [this] { borders27 = !borders27; });
    string labels[] = {tr("Море", "Sea", "More"),        tr("Луга", "Meadow", "Lúka"),
                       tr("Лес", "Wood", "Les"),         tr("Горы", "Peak", "Hory"),
                       tr("Степь", "Steppe", "Step"),    tr("Река", "River", "Rieka"),
                       tr("Берег", "Coast", "Pobrežie"), tr("Земля", "Claim", "Územie")};
    for (int j = 0; j < 8; j++) {
        int x = 1020 + 175 * (j % 2), y = 219 + 52 * (j / 2);
        button(x, y, 167, 43, labels[j], [this, j] { brush27 = j; }, brush27 == j, 17);
        box(x + 9, y + 12, 6, 19, j == 7 ? gold : colors[j]);
    }
    auto& a = p.places[province27];
    text(1022, 443, clip26(a.name, 21), 24, gold, 0, true);
    button(1020, 490, 342, 42, clip26(p.realms[a.owner].name, 22) + "   ›", [this] {
        for (auto& n : draft27.realms)
            if (n.capital == province27) {
                note27 = tr("Столица", "Capital", "Hlavné mesto");
                return;
            }
        remember27();
        auto& owner = draft27.places[province27].owner;
        owner = (owner + 1) % 6;
    });
    button(
        1020, 543, 167, 43, tr("Форт", "Fort", "Pevnosť"),
        [this] {
            remember27();
            draft27.places[province27].fort ^= 1;
        },
        a.fort);
    button(
        1195, 543, 167, 43, tr("Порт", "Port", "Prístav") + "  " + to_string(a.port),
        [this] {
            remember27();
            auto& port = draft27.places[province27].port;
            port = (port + 1) % 3;
        },
        a.port);
    button(1020, 618, 342, 43,
           tr("Отменить", "Undo", "Vrátiť") + "  /  " + to_string(history27.size()),
           [this] { undo27(); });
    button(1020, 677, 342, 43, tr("Сохранить копию", "Save copy", "Uložiť kópiu") + "  JSON",
           [this] { commit27(false); });
    button(
        1020, 736, 342, 52, tr("Начать кампанию", "Start campaign", "Spustiť kampaň"),
        [this] { commit27(true); }, true, 19);
    text(1020, 834, note27, 15, gold);
}
bool input27(const SDL_Event& e) {
    if (!editing27) {
        if (page26 != 1 || e.type != SDL_KEYDOWN || e.key.keysym.sym != SDLK_e)
            return false;
        edit27();
        return true;
    }
    if (e.type == SDL_QUIT)
        quit = true;
    if (e.type == SDL_KEYDOWN) {
        drawing27 = false;
        if (e.key.keysym.sym == SDLK_ESCAPE)
            editing27 = false;
        if (e.key.keysym.sym == SDLK_z)
            undo27();
    }
    if (e.type == SDL_MOUSEBUTTONUP || e.type == SDL_WINDOWEVENT)
        drawing27 = false;
    bool down = e.type == SDL_MOUSEBUTTONDOWN;
    if (down || e.type == SDL_MOUSEMOTION) {
        mx = down ? e.button.x : e.motion.x;
        my = down ? e.button.y : e.motion.y;
        if (mx >= 65 && mx < 965 && my >= 145 && my < 805) {
            int i = (mx - 65) / 10 + 90 * ((my - 145) / 10);
            int& id = draft27.regions[i];
            auto& tile = draft27.terrain[i];
            if (down && e.button.button == SDL_BUTTON_RIGHT) {
                if (id)
                    province27 = id - 1;
                return true;
            }
            if (down && e.button.button == SDL_BUTTON_LEFT) {
                remember27();
                drawing27 = true;
            }
            if (drawing27) {
                if (brush27 == 7) {
                    id = province27 + 1;
                    if (!tile)
                        tile = 1;
                } else {
                    tile = brush27;
                    if (!tile)
                        id = 0;
                    else if (!id)
                        id = province27 + 1;
                }
            }
        } else if (down && e.button.button == SDL_BUTTON_LEFT)
            click(mx, my);
    }
    return true;
}
