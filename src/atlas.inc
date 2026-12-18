bool gallery = false, tourRuns = true;
double tourHour = 11;
int demoRank = 2;
bool square = false;
int tour = 0, forecast = 0;
double orbit = .56, tourZoom = 36;
static constexpr int places[] = {7, 14, 25, 35, 45, 55, 22, 9, 54, 8, 37, 6};
Climate tourWeather() const {
    static const Climate presets[] = {
        {20, 0, 0, "Ясно", 8},       {12, 0, 1, "Гроза", 39, true},
        {-6, 88, 2, "Снег", 7},      {8, 0, 0, "Туман", 4, false, true},
        {-14, 100, 3, "Метель", 47}, {31, 0, 4, "Зной", 16}};
    return presets[forecast];
}
void tourView() {
    int id = places[tour];
    auto& land = w.lands.at(id - 1);
    auto sky = tourWeather();
    // The atlas borrows the renderer without changing campaign camera settings.
    auto saved = array<double, 5>{field.focusX, field.focusZ, field.angle, field.dist, field.tilt};
    field.focusX = 9;
    field.focusZ = 9;
    field.angle = orbit;
    field.dist = tourZoom;
    field.tilt = .45;
    if (square) {
        field.focusX = field.focusZ = 0;
        field.dist = tourZoom * .81;
        field.tilt = .53;
    }
    street::Scene scene;
    scene.hour = tourHour;
    scene.rank = demoRank;
    scene.stalls = 2 + demoRank;
    scene.cargo = tour % 3;
    field.town(game.towns[id - 1], land, w.states[land.owner].color, 0, moment, -1, sky,
               forecast == 2 || forecast == 4 ? 1 : 6, game.wards[id - 1], !square, false, scene);
    field.focusX = saved[0];
    field.focusZ = saved[1];
    field.angle = saved[2];
    field.dist = saved[3];
    field.tilt = saved[4];
    precipitation(sky);
    box(0, 0, W, 100, bg, 247);
    box(0, 99, W, 2, gold);
    text(33, 13, Field::landmarkTitle(land), 29, gold, 0, true);
    text(34, 59, land.name + "   /   " + w.states[land.owner].name, 17, dim);
    text(722, 22, "АТЛАС   /   " + to_string(tour + 1) + " ИЗ 12", 16, dim, 1);
    text(722, 53, skyName(sky) + "    •    Ветер " + to_string(sky.wind) + " км/ч", 16, ink, 1);
    button(1180, 25, 222, 48, "В меню   Esc", [this] { gallery = false; });
    box(0, 811, W, 119, bg, 248);
    box(0, 811, W, 2, 0xa18255);
    button(36, 830, 166, 45, "←  Назад", [this] { tour = (tour + 11) % 12; });
    button(1236, 830, 166, 45, "Далее  →", [this] { tour = (tour + 1) % 12; }, true);
    string names[] = {"Ясно", "Гроза", "Снег", "Туман", "Метель", "Зной"};
    for (int j = 0; j < 6; j++)
        button(229 + j * 165, 830, 155, 45, names[j], [this, j] { forecast = j; }, forecast == j);
    text(36, 892, dial(tourHour), 18, gold);
    button(
        120, 884, 125, 37, tourRuns ? "Пауза" : "Пуск", [this] { tourRuns = !tourRuns; }, false,
        15);
    button(255, 884, 110, 37, "День", [this] { tourHour = 12; }, false, 15);
    button(375, 884, 110, 37, "Ночь", [this] { tourHour = 22; }, false, 15);
    button(
        500, 884, 158, 37, square ? "К зданию" : "На площадь", [this] { square = !square; }, square,
        15);
    string ranks[] = {"Деревня", "Посад", "Город"};
    button(
        670, 884, 168, 37, ranks[demoRank] + "  →", [this] { demoRank = (demoRank + 1) % 3; }, true,
        15);
    text(1405, 894, "Q / E   поворот     •     Колесо   масштаб     •     ← / →   поселение", 15,
         dim, 2);
}
