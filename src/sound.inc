bool soundMenu = false;
int previewSong = -1, lastLand = 0, lastHit = 0, lastWatch = 0, lastVolley = 0, lastFoot = 0;
int stormBeat = -1;
bool wasSiege = false;
static constexpr const char* titlesMusic[] = {
    "Можжевеловый путь", "Танец у очага", "Первый иней",   "Под знамёнами", "У ворот",
    "Стяг рассвета",     "Золотая мера",  "Линия прилива", "Песнь сводов",  "Дорога на юг",
    "За горизонт",       "Под кровлей",   "Клятва пепла",  "Перевал",       "Сталь и честь","Палата печатей","Карта ветров"};
void soundscape() {
    if(page26){music.scene(page26==2&&!game.workshop.project->music.empty()?Music::Custom:editing27?Music::Foundry:Music::Studio,-1);return;}
    if(panel==34){music.scene(tab25==4?Music::Vault:Music::Quill,-1);return;}
    if(panel==33){music.scene(game.passage.scene==blue::Fight?Music::Tidebreak:Music::Harbor,Music::Spray);return;}
    if(panel==32){music.scene(Music::Council,-1);return;}
    using S = Music;
    if (travel) {
        auto& q = game.trek;
        int wet = game.climate(w, travel->near).kind;
        int ambient = travel->stream.map().sample({q.x, q.z}).kind == ashen::Stream ? S::Brook
                      : wet == 1                                                    ? S::Rain
                      : q.clock >= 20 || q.clock < 6                                ? S::Wind
                                                                                    : S::Birds;
        music.scene(wet==1?S::Stone:q.clock>=20||q.clock<6?S::Stars:S::Moss, ambient);
        return;
    }
    if (page20 != Closed) {
        music.scene(page20==Title?S::Dawn:S::Crown, -1);
        return;
    }
    auto& battle = game.b;
    int id = gallery ? places[tour] : battle.land ? battle.land : sel;
    auto sky = gallery ? tourWeather() : game.climate(w, id - 1);
    auto& p = w.lands[id - 1];
    bool village = panel == 4 || panel == 17 || cinema >= 0;
    int song = gallery       ? (sky.snow ? S::Frost : S::Hearth)
               : menu        ? (soundMenu && previewSong >= 0 ? previewSong : S::Road)
               : battle.land ? (game.clash.siege                ? S::Breach
                                : battle.initial[player] >= 500 ? S::IronBanner
                                                                : S::Banners)
               : panel == 20 && game.bloodline.wars[realm].rival >= 0 ? S::Banners
               : panel == 18 && chapter >= 0 && game.bloodline.book[chapter].kind == blood::Funeral
                   ? S::Frost
               : panel == 22    ? S::Guild
               : panel >= 18    ? S::Hearth
               : village        ? S::Hearth
               : sky.snow >= 43 ? S::Frost
                                : S::Road;
    int ambient = menu && !gallery                                  ? -1
                  : panel == 22 && tabTrade == 5                    ? S::Quay
                  : sky.kind == 1                                   ? S::Rain
                  : sky.kind == 3 || sky.wind > 18 || sky.snow > 40 ? S::Wind
                  : (p.y < 150 || p.x < 130)                        ? S::Surf
                  : battle.land                                     ? -1
                  : (gallery ? tourHour : hour()) < 6 || (gallery ? tourHour : hour()) >= 20
                      ? S::Wind
                      : S::Birds;
    if (!menu && panel == 27) {
        music.scene(S::Horizon, desk == 1 ? S::Surf : -1);
        return;
    }
    if (!menu && game.road.mode != quest::Map) {
        music.scene(game.road.mode == quest::Front || game.road.trial ? S::Honor : S::Journey,
                    game.road.room < 0 ? S::Birds : -1);
        return;
    }
    if (!menu && panel == 25) {
        music.scene(S::Minster, -1);
        return;
    }
    if (!menu && (panel == 23 || panel == 24)) {
        music.scene(panel == 23 ? S::Charts : S::Standards, S::Rigging);
        return;
    }
    music.scene(panel == 28 || panel == 29 ? S::Lamps : song==S::Road&&!menu ? S::Measured:song, ambient);
    if (menu && !gallery)
        return;
    int beat = int(moment / 12);
    if (sky.storm && beat != stormBeat && fmod(moment, 12.) >= 2.45) {
        music.play(S::Thunder, .73f);
        stormBeat = beat;
    }
    if (gallery)
        return;
    if (lastLand != battle.land) {
        if (battle.land)
            music.play(S::Signal, .76f);
        else if (lastLand && !game.report.empty())
            music.play(game.victor == player ? S::Victory : S::Defeat);
        lastLand = battle.land;
        lastHit = lastWatch = lastFoot = lastVolley = 0;
    }
    if (!battle.land) {
        wasSiege = false;
        return;
    }
    if (wasSiege && !game.clash.siege)
        music.play(S::Ram, 1.15f);
    wasSiege = game.clash.siege;
    if (halt)
        return;
    if (game.clash.siege) {
        int tick = game.clash.watch;
        if (tick != lastWatch) {
            lastWatch = tick;
            if (tick % 3 == 0 && game.clash.wall < 100)
                music.play(S::Masonry, .72f);
            bool ram = battle.attacker == player
                           ? game.clash.method == 0
                           : game.clash.stores >= 4 && game.participant(game.enemy).food >= 9;
            music.play(ram ? S::Ram : S::Step, ram ? .96f : .65f);
            if (game.clash.ladders > 0)
                music.play(S::Iron2, .74f, .43f);
        }
    } else {
        int foot = int(6 * battle.time);
        if (battle.time < 4 && foot != lastFoot) {
            lastFoot = foot;
            music.play(S::Step, .64f, foot % 2 ? .33f : -.33f);
        }
        if (battle.step != lastHit) {
            lastHit = battle.step;
            if (lastHit == 1)
                music.play(S::Rally, .88f);
            if (lastHit % 2 && !game.orders.streets)
                for (auto& flank : game.clash.sides[player].wings)
                    if (flank.ranks[3]) {
                        music.play(S::Hooves, .66f, -.2f);
                        break;
                    }
            auto impact = game.orders.bands[game.enemy][lastHit % 3];
            double dx = impact.x - field.cam.x, dz = impact.z - field.cam.z;
            float pan = clamp((dx * cos(field.cam.yaw) - dz * sin(field.cam.yaw)) / 27., -.95, .95);
            music.variation(S::Blades27, .95 / (1 + hypot(dx, dz) * .021), pan);
            music.play(S::Step, .55f);
        }
    }
    double t = game.clash.siege ? game.clash.watch + game.clash.clock : battle.time;
    int volley = int((t + .2) * .56);
    if (volley != lastVolley) {
        lastVolley = volley;
        for (int i : {player, game.enemy})
            for (auto& wing : game.clash.sides[i].wings)
                if (wing.ranks[2] && wing.morale) {
                    music.play(S::Arrow, .57f, i == player ? -.5f : .5f);
                    break;
                }
    }
}
void audioPanel() {
    box(0, 0, W, H, 0x081518, 197);
    box(219, 70, 1002, 790, bg);
    box(230, 81, 980, 768, 0xb38b55, 255, true);
    text(285, 117, "Музыка и звук", 34, gold, 0, true);
    text(1150, 136,
         music.device ? string("SDL2   /   ") + SDL_GetCurrentAudioDriver() : "Нет подключения", 17,
         music.device ? green : red7, 2);
    box(285, 185, 870, 1, line);
    string labels[] = {"Музыка", "Звуки боя и меню", "Окружение"};
    for (int i = 0; i < 3; i++) {
        int y = 218 + 70 * i;
        text(285, y + 9, labels[i], 20);
        button(560, y, 48, 44, "−", [this, i] { music.adjust(i, -10); });
        box(631, y + 18, 294, 8, line);
        box(631, y + 18, 294 * music.level[i] / 100, 8, i == 1 ? gold : green);
        button(948, y, 48, 44, "+", [this, i] { music.adjust(i, 10); });
        text(1144, y + 9, to_string(music.level[i]) + "%", 20, ink, 2);
    }
    button(
        285, 447, 257, 50, music.playing ? "Музыка вкл.   M" : "Музыка выкл.   M",
        [this] { music.toggle(); }, music.playing);
    button(556, 447, 281, 50, "Проверить звук", [this] { music.play(Music::Signal); });
    button(851, 447, 303, 50, "Переподключить", [this] {
        music.open(!testing);
        if (music.device)
            music.play(Music::Signal);
    });
    text(285, 532, "Мелодии", 22, gold, 0, true);
    for (int j = 0; j < 12; j++)
        button(
            285 + 146 * (j % 6), j < 6 ? 581 : 641, 142, 47, titlesMusic[j],
            [this, j] {
                previewSong = j;
                if (!music.playing)
                    music.toggle();
            },
            (previewSong < 0 ? 0 : previewSong) == j, j < 5 ? 15 : 14);
    text(285, 709,
         music.device ? "Мелодия меняется при переходе между картой, городом и боем."
                      : "Проверьте устройство вывода и файлы assets/sound.",
         17, dim);
    button(
        851, 751, 303, 50, "Вернуться   Esc",
        [this] {
            soundMenu = false;
            previewSong = -1;
        },
        true);
    if (!music.device)
        text(285, 764, music.error.substr(0, 52), 14, red7);
}
