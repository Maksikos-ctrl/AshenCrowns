// Regional architecture stays with the land when sovereignty changes.
static int landmark(const Province& p) {
    if (p.building == "Крепость")
        return (p.id - 1) / 10;
    if (p.y < 150 || p.x < 130)
        return 6;
    if (p.terrain == "Степь")
        return 7;
    if (p.terrain == "Горы")
        return 8;
    if (p.terrain == "Леса")
        return 9;
    return (p.id % 2) ? 10 : 11;
}
static const char* landmarkTitle(const Province& p) {
    static const char* names[] = {"Вороний замок",  "Шатёр хана",        "Длинный дом",
                                  "Палата гильдий", "Собор Семи свечей", "Скальный донжон",
                                  "Судоверфь",      "Конный двор",       "Рудный подъёмник",
                                  "Лесная застава", "Каменная часовня",  "Крытый рынок"};
    return names[landmark(p)];
}
// Polygonal drums, conical roofs and dome sections share the same tapered shell.
void drum(double x, double y, double z, double r0, double r1, double h, C material,
          int sides = 12) {
    V a{}, b{};
    for (int j = 0; j <= sides; j++) {
        double phase = 6.283185307 * j / sides;
        V c = project({x + r0 * cos(phase), y, z + r0 * sin(phase)});
        V d = project({x + r1 * cos(phase), y + h, z + r1 * sin(phase)});
        if (j) {
            C col = tint(material, .83 + .17 * cos(phase + .68));
            triangle(a, b, c, col);
            triangle(c, b, d, col);
            if (r1 > 0)
                triangle(b, d, project({x, y + h, z}), tint(material, 1.08));
        }
        a = c;
        b = d;
    }
}
void regional(const Province& p, C flag, double t, Climate sky) {
    int kind = landmark(p);
    bool snow = sky.snow >= 43;
    C stone = kind == 5 ? 0x827974 : 0xc2b59b, wood = 0x663a23, slate = snow ? 0xe4eced : 0x394f68;
    C brass = 0xe7a542, light = 0xffd584;
    auto build = [&](double x, double y, double z, double w, double h, double d, C c,
                     double taper = 1., double lean = 0.) {
        if (c == light)
            glow(9 + x, y + h * .5, 9 + z, .91, .98);
        block(9 + x, y, 9 + z, w, h, d, c, taper, lean);
    };
    auto roof = [&](double x, double y, double z, double w, double h, double d, C c) {
        for (int j = 0; j < 12; j++)
            build(x, y + h * j / 12, z, w * (1. - j / 12.), h / 12 + .03, d,
                  snow ? 0xe6e9e9 : tint(c, j % 2 ? .91 : 1.));
    };
    auto pennant = [&](double x, double y, double z) {
        build(x, y, z, .1, 2.38, .1, wood);
        build(x, y + 2.32, z, .23, .27, .23, brass, .1);
        for (int j = 0; j < 9; j++) {
            double f = j * .25 - t * (3 + sky.wind * .085);
            build(x + .12 + j * .23, y + 1.1 + .08 * sin(f), z + .23 * sin(f * 1.1), .26,
                  1 - j * .048, .13, j == 3 || j == 8 ? brass : flag);
        }
    };
    auto tower = [&](double x, double z, double h, double r, C top) {
        drum(x + 9, 0, z + 9, r * 1.1, r, h, stone);
        for (double f : {.12, .64, .92})
            drum(x + 9, h * f, z + 9, r * 1.09, r * 1.09, .18, 0x928976);
        drum(x + 9, h, z + 9, r * 1.18, r * 1.22, .44, stone);
        for (int j = 0; j < 12; j++) {
            double a = j * .523599;
            if (j % 2 == 0)
                build(x + r * cos(a), h * .71, z + r * sin(a), .22, .87, .22, 0x352d2c);
            build(x + r * 1.03 * cos(a), h + .43, z + r * 1.03 * sin(a), .38, .45, .38, stone);
        }
        if (top) {
            drum(x + 9, h + .82, z + 9, 1.37 * r, .04, 2.12 * r, top);
            build(x, h + .8 + 2.12 * r, z, .21, .33, .21, brass, .28);
        }
    };
    auto portal = [&](double z, double h) {
        build(0, .1, z, 2.34, h, .36, wood);
        for (int k : {-1, 1}) {
            build(k * .53, .18, z - .21, .99, h - .11, .17, 0x884a28);
            for (int j = 1; j <= 2; j++)
                build(k * .56, j * h * .34, z - .32, .91, .12, .08, 0x352a29);
            build(k * 1.31, .1, z, .41, h + .28, .62, stone);
        }
        build(0, h, z, 3.33, .4, .75, stone);
    };
    build(.46, .018, .5, 11.86, .049, 11.3, snow ? 0xb6bdc2 : 0x636347);
    build(0, .07, 0, 11.25, .14, 10.8, snow ? 0xd4dddf : 0xbba27c);
    if (kind == 0 || kind == 5) {
        build(0, .21, 1, 6, 7.36, 5.9, stone);
        for (double level : {.42, 3.74, 7.19})
            build(0, level, 1, 6.37, .32, 6.3, 0x938776);
        for (int side : {-1, 1}) {
            for (int i = -2; i <= 2; i++) {
                build(i * 1.12, 5.12, 1 + side * 2.99, .53, 1.2, .14, wood);
                build(i * 1.12, 5.22, 1 + side * 3.07, .32, .94, .06, light);
            }
            build(side * 4.3, .16, 0, .8, 3.5, 8, stone);
            build(0, .16, side * 4, 8.6, 3.5, .75, stone);
            for (int j = -4; j <= 4; j++) {
                build(j, 3.62, side * 4, .58, .67, .68, stone);
                build(side * 4.3, 3.62, j, .65, .68, .53, stone);
            }
            tower(side * 4.3, -4, 5.1, 1.27, kind == 0 ? slate : 0);
            tower(side * 4.3, 4, 7.2, 1.49, slate);
            build(side * 2.14, 1.89, -4.47, .85, 1.92, .1, flag);
            build(side * 2.14, 2.47, -4.55, .63, .17, .1, brass);
        }
        portal(-4.39, 2.76);
        if (kind == 0)
            roof(0, 7.51, 1, 6.94, 3.4, 6.75, slate);
        else
            for (int j = 0; j < 3; j++)
                build(0, 7.43 + j * .9, 1, 6. - j * 1.5, .9, 6. - j * 1.5, 0x574e48);
        pennant(0, 10.58, .88);
    } else if (kind == 1 || kind == 7) {
        auto tent = [&](double x, double z, double radius) {
            drum(x, .2, z, radius, radius * .98, radius * .83, 0xead8b1, 16);
            for (double h : {.16, .71})
                drum(x, .2 + h * radius, z, radius * 1.01, radius * 1.01, .22, flag, 16);
            drum(x, .2 + .82 * radius, z, 1.11 * radius, .26 * radius, radius * .68,
                 snow ? 0xeeeeee : 0xd9ac68, 16);
            drum(x, .2 + 1.48 * radius, z, .29 * radius, .07 * radius, .62, flag);
            build(x - 9, .2, z - 9 - radius, 1.24, 1.74, .19, wood);
        };
        if (kind == 1) {
            tent(9, 9, 4.63);
            pennant(0, 7.5, 0);
        } else {
            tent(10, 11, 2.71);
            tent(5.73, 11.34, 1.76);
            for (int k = -5; k <= 5; k++) {
                build(k, .2, -4, .14, 1.42, .14, wood);
                build(k, 1.16, -4, 1.13, .14, .12, wood);
            }
            for (int j = 0; j < 4; j++) {
                double x = -3.48 + 2.2 * j, z = -1.85 + cos(t * .9 + j) * .31;
                for (int k : {-1, 1})
                    for (int l : {-1, 1})
                        build(x + k * .32, .18, z + l * .61, .18, 1.2, .18, wood);
                build(x, 1.21, z, .83, .76, 1.75, 0x945631);
                build(x, 1.73, z - .61, .5, .89, .54, wood, .82);
                build(x, 2.22 + .12 * cos(t + j), z - .98, .47, .45, .84, 0x905330);
            }
        }
    } else if (kind == 4 || kind == 10) {
        double h = kind == 4 ? 6.6 : 4.25;
        build(0, .15, 0, 5.4, h, 8.2, 0xe5cc98);
        roof(0, h + .1, 0, 6.15, 2.5, 8.75, 0x30726f);
        for (int k : {-1, 1}) {
            if (kind == 4)
                tower(k * 3.52, -2.74, 6.32, 1.22, snow ? slate : brass);
            for (int j = -3; j <= 3; j += 2) {
                build(k * 2.85, .2, j, .43, h, .5, stone);
                build(k * 1.73, h * .49, -4.16, .54, 1.98, .12, 0x356580);
            }
        }
        portal(-4.32, 2.95);
        if (kind == 4) {
            drum(9, 7, 10, 2.34, 2.34, 2.19, 0xf5dfaa);
            for (int k = 0; k < 8; k++) {
                double a = k * .19635;
                drum(9, 9.19 + sin(a) * 2.8, 10, 2.54 * cos(a), 2.54 * cos(a + .19635),
                     2.8 * (sin(a + .19635) - sin(a)), brass, 16);
            }
            build(0, 11.89, 1, .21, 1.38, .21, brass);
            build(0, 12.67, 1, 1.12, .19, .22, brass);
        } else {
            tower(0, -2.6, 7.87, 1.46, slate);
        }
    } else if (kind == 8 || kind == 6) {
        for (int i = -3; i <= 3; i++)
            build(0, .23, i * 1.25, 8.2, .18, 1.13, 0x966744);
        for (int a : {-1, 1})
            for (int b : {-1, 1})
                build(2.4 * a, .39, b * 1.6, .47, 7.2, .47, wood, 1, -1.03 * a);
        build(0, 7.31, 0, 4, .46, 4.25, wood);
        build(1.7, 7.81, 0, 9.25, .37, .45, 0x94582f);
        double rise = 3.12 + sin(t * .72) * 1.8;
        build(4.63, rise, 0, .08, 7.82 - rise, .08, 0x3e3029);
        build(4.63, rise - .42, 0, 1.32, .93, 1.42, 0x804428);
        for (int k : {-1, 1})
            build(4.63, rise + .24 * k, 0, 1.42, .13, 1.48, 0x382f28);
        for (int j = 0; j < 13; j++) {
            double a = j * .48332 + sin(t * .72) * 2;
            build(1.82 * cos(a), 3.37 + 1.82 * sin(a), -2.14, .65, .66, .29, wood);
            build(.97 * cos(a), 3.37 + .97 * sin(a), -2.14, .38, .38, .21, 0xc68a46);
        }
        for (int j = -3; j <= 3; j++)
            build(j * 1.28, .4 + abs(j) * .19, 3.5, 1.24, kind == 6 ? 1.18 : 1.8, 2,
                  kind == 6 ? 0x744323 : 0x697074, kind == 6 ? 1.3 : .34);
    } else {
        double h = kind == 3 ? 6. : 3.65;
        C color = kind == 2 ? 0x995a2f : kind == 9 ? 0xa57a45 : 0xffdc9d;
        build(0, .18, 0, 7.86, h, 7.5, color);
        for (int j = -3; j <= 3; j++) {
            build(j * 1.18, .18, -3.84, .16, h, .22, wood);
            if (j != 0)
                for (int level = 0; level < (kind == 3 ? 2 : 1); level++) {
                    build(j * 1.07, 1.35 + level * 2.88, -3.97, .65, 1.23, .11, wood);
                    build(j * 1.07, 1.49 + level * 2.88, -4.05, .44, .89, .11, light);
                }
        }
        for (int j : {-1, 1})
            for (int k = -3; k <= 3; k += 2)
                build(j * 3.97, .19, k, .27, h, .19, wood);
        roof(0, h + .16, 0, 8.9, kind == 2 ? 4. : 2.5, 8.51, kind == 2 ? 0x524038 : 0xb95334);
        portal(-4.02, 2.49);
        if (kind == 3 || kind == 9) {
            double x = kind == 3 ? 3.45 : -3.48;
            build(x, .17, 1, 3.42, 9.5, 3.35, kind == 9 ? wood : stone);
            build(x, 8.9, 1, 3.82, .33, 3.75, wood);
            build(x, 9.56, 1, 4, 3.52, 4, slate, .08);
            build(x, 7.13, -.71, 1.54, 1.54, .12, brass);
            build(x, 7.91, -.82, .94, .1, .07, wood);
            pennant(x, 12.88, 1);
        } else if (kind == 2) {
            for (int s : {-1, 1}) {
                build(0, 6.76, 4.16 * s, .32, 2.4, .4, brass, 1, s * .92);
                build(s * .92, 9.05, 4.16 * s, .65, .42, .49, brass);
            }
        } else
            for (int j = -5; j <= 5; j++)
                build(j * .88, 2.88, -4.36, .9, .22, 2.1, j % 2 ? flag : 0xffebc6);
    }
}
