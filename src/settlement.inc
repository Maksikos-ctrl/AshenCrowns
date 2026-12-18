double focusX = 0, focusZ = 0, tilt = .53;
void town(const Town& t, const Province& p, C flag, C old, double time, double capture, Climate sky,
          int month, const borough::Ward& ward, bool portraitView = false, bool palisade = false) {
    focusHeight = portraitView ? 4.25 : 0;
    bool winter = sky.snow >= 43;
    bool autumn = month >= 9 && month <= 11;
    fill(depth.begin(), depth.end(), 0);
    fill(pixels.begin(), pixels.end(), 0xc0d7dc);
    cs = cos(angle);
    sn = sin(angle);
    up = tilt;
    forward = sqrt(1 - up * up);
    mt19937 gen(913 + p.id * 37);
    auto quad = [&](V a, V b, V c, V d, C col) {
        a = project(a);
        b = project(b);
        c = project(c);
        d = project(d);
        triangle(a, b, c, col);
        triangle(a, c, d, col);
    };
    bool coast = p.y < 150 || p.x < 130, south = p.y > 650;
    C grass = autumn && !winter      ? 0xa78a47
              : sky.kind == 4        ? 0xb7a04e
              : winter               ? 0xcedcd9
              : south                ? 0xaaa04f
              : coast                ? 0x709472
              : p.terrain == "Степь" ? 0xaea361
              : p.terrain == "Горы"  ? 0x82926a
                                     : 0x82994b;
    for (int i = -18; i < 18; i++)
        for (int j = -18; j < 18; j++) {
            double x = i * 3, z = j * 3;
            C col =
                tint((int(gen() % 100) < sky.snow ? 0xe4eaee : grass), .94 + (gen() % 12) * .01);
            quad({x, 0, z}, {x + 3, 0, z}, {x + 3, 0, z + 3}, {x, 0, z + 3}, col);
        }
    auto slab = [&](double x, double z, double w, double d, C c, double y = .02) {
        quad({x - w / 2, y, z - d / 2}, {x + w / 2, y, z - d / 2}, {x + w / 2, y, z + d / 2},
             {x - w / 2, y, z + d / 2}, c);
    };
    slab(0, 0, 3.8, 96, 0xbe9d6c);
    slab(13.5, 0, 69, 3.6, 0xc0a276);
    slab(0, 0, 10, 9, 0xcbb488, .04);
    slab(0, 0, 3.1, 96, 0xd3b77f, .03);
    for (int j = 0; j < (p.terrain == "Леса" ? 390 : p.terrain == "Степь" ? 43 : 215); j++) {
        double x = int(gen() % 77) - 38, z = int(gen() % 76) - 38;
        if ((x < -18 && abs(z) < 17) || (coast && z >= 16) || (abs(x) < 19 && abs(z) < 16))
            continue;
        if (min(abs(x), abs(z)) < 3)
            continue;
        double h = 2 + gen() % 5;
        if (p.terrain == "Горы" && abs(z) > 26) {
            block(x, 0, z, 12, 2 * h + 3, 13, 0x768384, .06);
            continue;
        }
        slab(x + .55, z + .35, 2.4, 1.9, 0x566a45);
        block(x, 0, z, .32, 1.4, .32, 0x58402d);
        block(x, .55, z, 2.65, h * .73, 2.65, 0x275940, .06);
        block(x, h * .39, z, 2.1, h * .68, 2.1,
              winter   ? 0xd4e1df
              : autumn ? 0xb55226
                       : 0x43704b,
              .03);
    }
    // Coastline, landings and local landmarks in map coordinates.
    if (coast) {
        slab(0, 34, 105, 34, 0x347989, .18);
        for (int j = 0; j < 68; j++)
            slab(int(gen() % 68) - 34 + sin(time + j), 19 + gen() % 20, 1 + gen() % 4, .12,
                 0x72b5af, .22);
        for (int k = 0; k < 18; k++)
            block(0, .27, 16 + .58 * k, 3.8, .29, .55, 0x93603a);
        for (int j : {-1, 1})
            for (int k = 0; k < 4; k++)
                block(j * 1.77, .16, 17 + k * 2.9, .27, 1.02, .27, 0x583926);
        for (int j : {-1, 1}) {
            double x = j * 6.4, z = 21 + .56 * sin(time + j), y = .26 + .12 * sin(time * 2 + j);
            block(x, y, z, 6.1, 1.1, 1.58, 0x644025, 1.26);
            block(x, y + 1, z, .17, 6.6, .15, 0x523322);
            for (int q = -3; q <= 3; q++)
                block(x + q * .69, y + 2.38, z + .15 * sin(time + q), .69, 4.52, .11,
                      q % 2 ? flag : 0xffe6be);
        }
        block(-14, 0, 17.4, 3.8, 7.6, 3.8, 0xd2bf96, .63);
        block(-14, 7.61, 17.4, 3, .44, 3, 0x663827);
        block(-14, 8, 17.4, 1.9, 1.87, 1.9, 0xffcb53);
        block(-14, 9.87, 17.4, 3.25, 2.38, 3.25, 0x964132, .03);
    }
    if (south) {
        for (int k = 0; k < 6; k++) {
            double x = 5 + k * 1.85;
            block(x, 0, -13, .33, 1.7, .34, 0x715333);
            block(x, 1.15, -13, 1.58, 3.5, 1.58, 0x426140, .12);
            for (int j = 0; j < 7; j++)
                block(x, .24, -11 + j * .72, .57, .94, .64, 0x648033, .94);
        }
        block(-8, 0, 13, 4, 6, 4, 0xf4d096);
        block(-8, 6, 13, 4.5, 2.8, 4.5, 0xd98832, .34);
        block(-8, 8.8, 13, .24, 1.6, .24, 0xffce58);
        block(-8, 9.6, 13, 1, .21, .23, 0xffce58);
    }
    if (!south && p.terrain == "Степь") {
        for (int j = 0; j < 5; j++) {
            double x = 4 + j * 2, z = -12 + sin(time + j);
            for (int a : {-1, 1})
                for (int b : {-1, 1})
                    block(x + a * .54, 0, z + b * .21, .19, 1, .19, 0x533321);
            block(x, .83, z, 1.6, .8, .71, 0x926038);
            block(x + .64, 1.31, z, .48, .87, .49, 0x80522d, .77, .24);
            block(x + 1.01, 1.9, z, .71, .42, .42, 0x71412b);
        }
    }
    auto house = [&](double x, double z, double h, C roof, bool smoke) {
        C wood = 0x5d3925;
        slab(x + .5, z + .6, 5.4, 4.6, 0x636040, .055);
        block(x, 0, z, 4.35, .42, 3.75, 0x887b6a);
        block(x, .38, z, 4.2, h - .38, 3.6, 0xe3c597);
        for (int k : {-1, 1}) {
            for (int l : {-1, 1})
                block(x + k * 2.06, 0, z + l * 1.78, .17, h, .17, wood);
            block(x, h * .55, z + k * 1.83, 4.25, .12, .1, wood);
            block(x + k * 1.28, .92, z - 1.865, .67, .67, .09, wood);
            block(x + k * 1.28, 1, z - 1.92, .48, .48, .05, 0xfac26b);
            block(x + k * 2.13, 1, z, .1, .59, .65, 0x513824);
            block(x + k * 2.13, 1.31, z, .1, .06, .65, 0xc6a06a);
        }
        block(x, .03, z - 1.86, .94, 1.68, .16, wood);
        block(x + .26, .74, z - 1.96, .11, .11, .09, 0xf6c158);
        if (south)
            roof = 0xbd522d;
        else if (coast)
            roof = 0x465964;
        else if (p.terrain == "Горы")
            roof = 0x67636a;
        if (int(gen() % 100) < sky.snow || winter)
            roof = 0xdce5e1;
        for (int k : {-1, 1}) {
            double a = x + k * 2.55;
            quad({a, h - .1, z - 2.2}, {a, h - .1, z + 2.2}, {x, h + 1.85, z + 2.2},
                 {x, h + 1.85, z - 2.2}, tint(roof, k < 0 ? .79 : 1.13));
            double b = z + k * 1.81;
            triangle(project({x - 2.2, h - .12, b}), project({x + 2.2, h - .12, b}),
                     project({x, h + 1.85, b}), 0xb48758);
        }
        block(x, h + 1.76, z, .27, .15, 4.55, 0x6d3e2a);
        block(x + 1.22, h, z + .74, .56, 1.9, .55, 0x925941);
        if (smoke)
            for (int j = 0; j < 6; j++) {
                double f = fmod(time * .6 + j / 6., 1.);
                double q = .16 + .42 * f;
                block(x + 1.22 + f * f * (.64 + sky.wind * .061), h + 2 + f * 2.5, z + .74, q, q, q,
                      0xb7b5a5);
            }
    };
    if (p.building == "Крепость") {
        for (int j = -5; j <= 5; j++) {
            double x = j * 3.6;
            if (j != 0) {
                block(x, 0, 16.3, 3.6, 2.4, .85, 0x94897b);
                for (int k = -1; k <= 1; k++)
                    block(x + k * 1.2, 2.4, 16.3, .74, .5, .85, 0xbeb39b);
            }
            if (abs(j) == 1 || abs(j) == 5) {
                block(x, .1, 16.3, 3.15, 5.75, 3.15, 0xb4a892);
                block(x, 5.85, 16.3, 3.8, 3.1, 3.8, winter ? 0xebf1eb : flag, .04);
                block(x - .15, 3.6, 14.68, .37, 1.26, .15, 0x342926);
            }
        }
        block(0, 3.6, 16.3, 5.4, 1.12, 1, 0x665041);
    }
    if (p.terrain == "Степь") {
        for (int k = 0; k < 4; k++) {
            double x = -6 - 3.3 * k, z = -13;
            block(x, 0, z, 2.9, 1.38, 2.8, 0xe4ccab, .92);
            block(x, 1.38, z, 3.1, 1.4, 2.95, 0xe4cb96, .25);
            block(x, .92, z, 2.85, .22, 2.72, flag);
            block(x, .04, z - 1.42, .75, 1.2, .15, 0x604536);
        }
    }
    if (!south && p.terrain == "Горы") {
        for (int j = 0; j < 16; j++)
            block(11 + gen() % 7, 0, -12 - int(gen() % 4), 2, 1 + gen() % 3, 2, 0x70695c, .36);
        block(14, 0, -10, 3.1, 2.35, .8, 0x4a3121);
        block(14, 0, -10.51, 2.4, 2, .27, 0x201e21);
        for (int j : {-1, 1})
            block(14 + j * .76, .03, -13, .17, .1, 5, 0x60564a);
    }
    if (!south && p.terrain == "Леса")
        for (int j = 0; j < 18; j++)
            block(6 + j % 6 * .63, j / 6 * .54, -10, .6, .51, 3.6, 0x966538);
    if (!south && p.terrain == "Равнины") {
        // A fruit garden outside the forge.
        for (int i = 0; i < 8; i++) {
            double x = 5 + (i % 4) * 3.25, z = -14 + (i / 4) * 3;
            block(x, 0, z, .34, 1.52, .34, 0x76513b);
            block(x, 1.25, z, 2.38, 1.9, 2.25, winter ? 0xcad3ca : 0x507039, .68);
            if (!winter)
                for (int j = 0; j < 4; j++)
                    block(x + .97 * cos(j * 1.57), 1.75 + .28 * (j % 2), z + .97 * sin(j * 1.57),
                          .27, .28, .29, 0xc5582f);
        }
    }
    if (!south && p.terrain == "Леса") {
        for (int k = 0; k < 4; k++)
            block(12 + (k % 2) * 2.3, 0, -13 + (k / 2) * 2.3, .24, 4, .24, 0x775136);
        block(13.15, 3.8, -11.85, 3.36, .52, 3.36, 0x593e32);
        block(13.15, 4.27, -11.85, 3.28, .97, 3.28, 0x9b6837);
        block(13.15, 5.24, -11.85, 3.99, 2.2, 3.99, winter ? 0xfefdfa : 0x4c4943, .11);
        for (int j = 0; j < 7; j++)
            block(11.82, j * .5, -12, .18, .12, 1.1, 0x997445);
    }
    regional(p, flag, time, sky);
    if (palisade && p.building != "Крепость") {
        for (int k = -24; k <= 24; k++)
            if (abs(k) > 2) {
                double x = k * .78;
                block(x, .02, 15.77, .76, 2.52, .47, 0x78472a);
                block(x, 2.54, 15.77, .76, .58, .47, 0xb2804c, .03);
            }
        block(0, 2.15, 15.77, 38, .22, .59, 0x51321b);
    }
    for (double x : {-14., -8.})
        for (double z : {6., 12.}) {
            if (t.ruin && x == -8) {
                block(x, 0, z, 4, .6, 3, 0x51483e);
                continue;
            }
            if ((south && x == -8 && z == 12) ||
                ((int(x) + p.id) % 5 == 0 && z == 12 && p.pop < 13000))
                continue;
            house(x + .22 * ((p.id + int(z + x)) % 4 - 1), z + .18 * ((p.id + int(x)) % 3),
                  2.1 + (gen() % 5) * .28 + p.pop / 19000., gen() % 2 ? 0xa64b2c : 0x775142,
                  z == 6);
        }
    house(13, -6, 2.8, 0x805034, true);
    for (int j = 0; j < 1 + t.level[2]; j++)
        block(11 + j * .9, 0, -9, .82, .65, .8, 0x526174);
    for (int j = 0; j < 2 + 2 * t.level[1]; j++)
        block(6 + j % 4 * .66, j / 4 * .54, -6, .62, .56, 3, 0x805335);
    for (int i = 0; i < 2 + t.level[0]; i++) {
        double z = -4.5 - 2 * i;
        slab(-9, z, 11, 1.85, 0x906833, .05);
        for (int k = 0; k < 23; k++)
            block(-14 + k * .45, .09, z, .32, .5 + .08 * sin(time * 2 + k), 1.54,
                  winter ? 0xd6d2b9 : 0xe4b747, .74);
    }
    for (int k = 0; k < 12; k++)
        block(-14 + k, .03, -3.18, .13, 1, .13, 0x724b2f);
    block(-8.5, .7, -3.18, 11.4, .13, .12, 0x935e33);
    // Windmill with four canvas sails on the common rotating axle.
    block(-16, 0, -7, 3.1, 5.4, 3.1, 0xead6ac, .65);
    block(-16, 5.4, -7, 3.2, 2, 3.2, 0x894327, .04);
    for (int j = 0; j < 4; j++) {
        double a = time * (.48 + sky.wind * .026) + j * 1.570796327;
        auto sail = [&](double r, double w) {
            return V{-16 + r * cos(a) - w * sin(a), 4.6 + r * sin(a) + w * cos(a), -8.76};
        };
        quad(sail(0, -.08), sail(3.8, -.08), sail(3.8, .1), sail(0, .1), 0x6f3a25);
        quad(sail(.83, .1), sail(3.72, .1), sail(3.72, .89), sail(.83, .59), 0xffedbf);
    }
    block(-16, 4.4, -8.84, .46, .46, .46, 0x573821);
    // Market stalls and produce.
    for (int i : {-1, 1}) {
        double x = i * 3.65;
        for (int j : {-1, 1})
            block(x + j * .99, 0, -2, .11, 1.86, .15, 0x65402d);
        block(x, 0, -2, 2.2, .72, 1.12, 0x965636);
        for (int k = 0; k < 7; k++) {
            block(x - 1.05 + k * .35, 1.8, -2, .36, .15, 1.7, k % 2 ? flag : 0xffe6bc);
            if (k < t.stock[i == 1 ? 0 : 1] / 4)
                block(x - .9 + k * .3, .73, -2, .27, .27, .36, i == 1 ? 0xf9aa3b : 0x87a845);
        }
    }
    for (int j = 0; j < 6 + min(18, p.pop / 1400); j++) {
        double x = 12 * sin(time * .23 + j * 1.9), z = sin(j * 3.43) * 1.25;
        if (j % 2)
            swap(x, z);
        double stride = .19 * sin(time * 8 + j);
        for (int k : {-1, 1})
            block(x + k * stride, 0, z + k * .11, .14, .42, .14, 0x3f3832, 1, -k * stride);
        block(x, .38, z, .48, .54, .42, j % 3 ? flag : 0x90472c, .8);
        block(x, .92, z, .32, .34, .31, 0xecaf76);
        block(x, 1.18, z, .48, .13, .45, 0x67452b);
    }
    // A pair of sentries with spears and heraldic shields.
    for (int i : {-1, 1}) {
        double x = i * 2.35, z = 8 + 3.75 * sin(time * .45 + i);
        for (int j : {-1, 1})
            block(x + .14 * j, 0, z + j * .12 * sin(time * 6), .2, .51, .22, 0x544e42);
        block(x, .49, z, .64, .65, .41, flag, .88);
        block(x, 1.12, z, .36, .33, .32, 0xc88e58);
        block(x, 1.37, z, .51, .29, .45, 0x939fa1, .6);
        block(x + i * .49, .04, z, .064, 2.15, .064, 0x784c2c);
        block(x + i * .49, 2.19, z, .16, .28, .16, 0xccd0c2, .08);
        block(x - i * .37, .51, z, .13, .61, .49, flag, 1.21);
        block(x - i * .45, .68, z, .04, .16, .53, 0xffdc87);
    }
    block(0, 0, 2.9, 1.6, .65, 1.6, 0x98927f);
    block(0, .55, 2.9, .12, 6.6, .12, 0x4e3527);
    block(0, 7.15, 2.9, .36, .45, .36, 0xffcb65, .1);
    double height = capture < 0 ? 1 : abs(2 * capture - 1);
    for (int j = 0; j < 14; j++)
        block(.12 + j * .19, 1.1 + height * 4.32 + .08 * sin(j * .5 + time * 4),
              2.9 + .17 * sin(j * .46 + time * (2 + sky.wind * .18)), .22, 1.5, .095,
              j == 1 || j == 12              ? 0xffdb76
              : capture >= 0 && capture < .5 ? old
                                             : flag);
    quarterLots(ward, -35, time, flag, sky, -1, -1);
    atmosphere(sky, time);
    focusHeight = 0;
    SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
    SDL_RenderCopy(r, tex, nullptr, nullptr);
}
