// The scene uses the same perspective and depth buffer as the town. A cutaway
// interior keeps the nave open to the camera without alpha-sorting the roof.
void sanctuary(const faith::Parish& p, double t, double yaw, double zoom, bool inside, bool service,
               SDL_Rect target) {
    blueprint = false;
    modelY = 0;
    focusX = focusZ = 0;
    dist = (inside ? 16. : p.level == 3 ? 36. : 30.) * zoom;
    focusHeight = inside ? 3.5 : p.level == 3 ? 5. : 3.5;
    yaw = inside ? yaw * .32 + .045 * sin(t * .4) : yaw + .36 + .14 * sin(t * .24);
    cs = cos(yaw);
    sn = sin(yaw);
    up = inside ? .145 : .38;
    forward = sqrt(1 - up * up);
    fill(depth.begin(), depth.end(), 0);
    for (int y = 0; y < height; y++)
        fill_n(pixels.begin() + y * width, width,
               inside ? 0x201c26 : tint(0xa6cee3, .72 + .5 * y / height));
    constexpr C roofs[] = {0x385676, 0x31776b, 0x924e39, 0xad4932, 0x307581, 0x504764};
    constexpr C stone[] = {0xe9d8b8, 0xd4a365, 0xb68756, 0xffdcab, 0xecc47c, 0xa5adbc};
    constexpr C dyes[] = {0xb72d43, 0x288e82, 0x366aba, 0xb67c1a, 0x954692, 0x745d54};
    constexpr C jewel[] = {0xffb74e, 0x76dee1, 0x95c6ff, 0xffda49, 0xc0adff};
    C tile = roofs[p.culture], rock = stone[p.culture], cloth = dyes[p.culture],
      glass = jewel[p.rite];
    const C trim = 0xe6b663, oak = 0x5c3329;
    auto rose = [&](double y, double z, double scale) {
        for (int j = 0; j < 24; j++) {
            double a = j * 3.14159265 / 12, b = a + 3.14159265 / 12;
            auto at = [&](double r, double q) {
                return project({r * scale * cos(q), y + r * scale * sin(q), z});
            };
            triangle(at(0, 0), at(1, a), at(1, b),
                     j % 3 == 0 ? 0xffdc81
                     : j % 2    ? glass
                                : 0x568cb6);
            bone(scale * cos(a), y + scale * sin(a), z - .05, scale * cos(b), y + scale * sin(b),
                 .085, trim);
            if (j % 2 == 0)
                bone(0, y, z - .04, scale * cos(a), y + scale * sin(a), .038, 0x4c3541);
        }
        block(0, y - .22 * scale, z - .12, .44 * scale, .44 * scale, .18, 0xfff1b1, .7);
    };
    auto arch = [&](double x, double y, double z, double width) {
        for (int side : {-1, 1}) {
            bone(x + side * width, y, z, x + side * width * .7, y + width * .69, .14, rock);
            bone(x + side * width * .7, y + width * .69, z, x, y + width * 1.14, .14, rock);
        }
    };
    auto candle = [&](double x, double y, double z) {
        block(x, y, z, .12, .43, .12, 0xffdb94);
        block(x, y + .43, z, .16, .22 + .06 * sin(t * 8 + x * 13 + z), .16, 0xffbc3d, .04);
    };
    auto devotee = [&](double x, double z, int j, bool priest) {
        double size = priest ? 1.13 : .93 + .06 * (j % 3), sw = .055 * sin(t * 3 + j),
               arm = service ? .58 + .23 * sin(t * 2 + j) : .1;
        double h = size + (service ? sw : 0);
        C dress = priest ? 0xffe6bc : j % 3 == 0 ? 0x38435b : j % 3 == 1 ? cloth : 0x9d6943;
        block(x, 0, z, .68, h, .51, dress, .64);
        block(x, h * .61, z, .51, .08, .42, trim);
        block(x, h * .86, z, .56, .18, .5, priest ? cloth : tile, .88);
        block(x, h, z, .33, .36, .33, 0xe9ac7a);
        block(x, h + .28, z, .44, priest ? .52 : .16 + .06 * (p.culture % 3), .44,
              priest ? trim : tile, p.culture % 2 ? .32 : .83);
        for (int k : {-1, 1})
            bone(x + k * .22, h - .08, z, x + k * (.34 + arm * .34), h - .4 + arm, .095, dress);
        if (service && j % 2)
            candle(x - .55, h - .37 + arm, z);
    };
    if (inside) {
        block(0, -.4, 0, 20, .4, 25, 0x665950);
        for (int k = -8; k < 9; k++)
            for (int j = -7; j < 8; j++)
                block(k * 1.15, 0, j * 1.25, 1.14, .026, 1.24, (k + j) % 2 ? 0xa78a71 : 0x947963);
        block(0, .035, .1, 3.55, .03, 18, trim);
        block(0, .068, .1, 3.31, .02, 18, cloth);
        for (int j = -8; j <= 8; j++)
            for (int k : {-1, 1})
                block(1.43 * k, .09, j, .09, .04, .5, trim);
        block(0, 0, 9.3, 18, 13, 1, 0x514046);
        rose(6.6, 8.52, 1.23 + .43 * p.level);
        if (p.level == 2 || p.university) {
            for (int side : {-1, 1})
                for (int z = -1; z <= 1; z++) {
                    block(side * 6.2, 0, z * 3, 1.3, 3.8, 2.8, oak);
                    for (int level = 0; level < 5; level++) {
                        block(side * 6.2, .72 * level + .21, z * 3, 1.5, .09, 2.8, trim);
                        for (int j = -4; j <= 4; j++)
                            block(side * 5.56, .72 * level + .31, z * 3 + .27 * j, .28, .45, .21,
                                  j % 2 ? cloth : tile);
                    }
                }
        }
        for (int k : {-1, 1}) {
            block(k * 8, 0, 0, .7, 12, 22, 0x4e3e3b);
            block(k * 4.85, 2.5, 8.6, 1.55, 7, .13, cloth);
            block(k * 4.85, 4, 8.46, .21, 4.7, .16, trim);
            if (p.level == 3)
                for (int j = -2; j <= 2; j++) {
                    double z = j * 3.75;
                    bone(4.05 * k, 6.6, z, 0, 9.3, .085, trim);
                    candle(3.35 * k, 2.2, z);
                    block(3.35 * k, 2.07, z, .57, .16, .48, trim);
                    block(3.65 * k, 2., z, .51, .22, .38, oak);
                }
            for (int j = -2; j <= 2; j++) {
                double z = j * 3.75, x = k * 4.05;
                block(x, 0, z, 1.13, .48, 1.13, rock, .78);
                block(x, .48, z, .71, 5.55, .71, rock, .8);
                for (double y : {.53, 1.1, 5.71, 6.})
                    block(x, y, z, .84, .13, .84, trim);
                block(x, 6, z, .82, .59, .82, rock, 1.55);
                block(k * 7.52, 1.9, z, .22, 6, 1.89, glass);
                for (int l = -1; l <= 1; l++)
                    block(k * 7.32, 1.9, z + l * .61, .18, 6, .11, oak);
                block(k * 5.7, 0, z, .15, 2, .15, trim);
                candle(k * 5.7, 2, z);
                if (k == 1)
                    arch(0, 6.58, z, 4.05);
            }
            for (int j = 0; j < 5; j++) {
                double z = j * 1.8 - 5.8;
                block(3 * k, 0, z, 2.21, .56, .37, oak);
                block(3 * k, .52, z - .2, 2.21, .42, .13, 0x81432b);
                devotee(k * (2.48 + (j % 2) * .61), z + .68, j, false);
            }
            for (int j = 0; j < 5; j++)
                candle(k * (1.85 + j * .34), .75, 4.85 + .22 * j);
        }
        for (int j = 0; j < 3; j++)
            block(0, j * .22, 6.4, 7. - j * .56, .23, 4.2 - .46 * j, rock);
        block(0, .69, 6.5, 2.8, .94, 1.38, oak);
        block(0, 1.62, 6.5, 3.3, .16, 1.7, trim);
        for (int j = -4; j <= 4; j++)
            candle(j * .32, 1.78, 6.34);
        devotee(0, 3.48, 1, true);
        if (service)
            for (int j = 0; j < 4; j++)
                devotee(j % 2 ? .83 : -.83, -7 + fmod(j * 2.35 + t * .62, 9.4), j, false);
    } else {
        // Small patches stay in front of the near plane as the camera turns.
        for (int i = -6; i <= 6; i++)
            for (int j = -6; j <= 6; j++)
                block(i * 7, -.6, j * 7, 7.01, .57, 7.01,
                      tint(0x758749, .98 + .018 * sin(i * 7 + j)));
        for (int j = 0; j < 68; j++) {
            double a = 6.283 * j / 68;
            block(cos(a) * 31, -.5, sin(a) * 31, 10, 6 + sin(j * 3.1) * 2.6, 10, 0x869d99, .04);
        }
        for (int j = 0; j < 31; j++) {
            double x = j * 2 - 30, z = 19 + sin(j * 3.1) * 5;
            block(x, -.3, z, 14, 6 + cos(j * 1.3) * 3, 12, j % 2 ? 0x788f93 : 0x708786, .02);
        }
        for (int j = 0; j < 79; j++) {
            double x = 18 * sin(j * 13.47), z = 18 * cos(j * 4.23);
            if (abs(x) < 11 && z < 10)
                continue;
            double h = 2 + cos(j * 1.8);
            for (int k = 0; k < 3; k++)
                block(x, k * h * .45, z, 2.1 - .39 * k, h, 2.1 - .39 * k,
                      j % 2 ? 0x375c45 : 0x4b7045, .04);
        }
        block(0, -.02, 0, 18, .05, 16, 0xb09d80);
        block(0, 0, -13, 4, .08, 12, 0xc0aa8d);
        for (int side : {-1, 1})
            for (int j = -6; j <= 6; j += 3) {
                block(8.5 * side, 0, j, .9, .57, .9, rock);
                block(8.5 * side, .55, j, 1.3, 2.2, 1.3, 0x37684d, .08);
            }
        auto tower = [&](double x, double z, double h) {
            block(x, 0, z, 2.6, h, 2.6, rock, .91);
            for (double y : {.3, h - 2, h - .2})
                block(x, y, z, 2.75, .24, 2.75, trim);
            for (int a : {-1, 1}) {
                block(x + .42 * a, h - 1.72, z - 1.22, .54, 1.35, .1, 0x473431);
                block(x - 1.22, h - 1.72, z + .42 * a, .1, 1.35, .54, 0x473431);
            }
            double spire = p.culture == 5 ? 1.25 : p.culture == 1 ? 2.45 : 3.85;
            block(x, h, z, 3.26, spire, 3.26, tile, .055);
            block(x, h + spire, z, .12, .93, .12, trim);
            block(x, h + spire + .45, z, .3, .3, .3, trim);
        };
        if (p.level) {
            double h = p.level == 3 ? 8 : 5.5;
            block(0, 0, 0, 8, h, 10, rock);
            block(0, h, 0, 8.8, 2.5, 10.8, tile, p.culture == 5 ? .7 : .33);
            block(0, h + 2.5, 0, 3.1, .2, 3.91, trim);
            block(0, 0, -5, 2.44, 2.8, .32, oak);
            block(0, 0, -5.22, .065, 2.77, .08, trim);
            for (int j : {-1, 1}) {
                for (double y : {.49, 2.19})
                    block(.65 * j, y, -5.22, 1., .11, .12, 0x392927);
                block(.22 * j, 1.22, -5.24, .12, .19, .09, trim);
                double z = p.level == 3 ? -5.75 : -5.11;
                block(j * 3.43, 2.1, z, .91, 2.91, .12, cloth);
                block(j * 3.43, 2.98, z - .1, .22, 1.55, .09, trim);
                block(j * 3.43, 4.99, z - .06, 1.21, .13, .17, trim);
                for (int l = 0; l < 3; l++)
                    block(j * (2.2 + l * 1.6), .04, -6.8, .65, .49, .65, rock, .8);
            }
            for (int j : {-1, 1}) {
                block(j * 1.26, 0, -5.24, .23, 2.42, .34, trim);
                for (int z = -4; z <= 4; z += 2) {
                    block(j * 4.04, 1.51, z, .13, 2.58, .81, 0x40343b);
                    block(j * 4.12, 1.63, z, .11, 2.31, .51, glass);
                    block(j * 4.17, 0, z + .86, .57, h - .31, .4, rock, .54);
                }
            }
            arch(0, 2.42, -5.27, 1.26);
            rose(p.level == 3 ? 5.86 : 4.71, -5.14, p.level == 3 ? 1.48 : .64);
            if (p.level == 3)
                for (int k : {-1, 1})
                    tower(k * 3.47, -4.38, 10.);
            else
                tower(2.94, 1.86, 8.1);
            if (p.level == 2 || p.university)
                for (int k : {-1, 1}) {
                    block(k * 6.38, 0, 1, 3.58, 2.32, 8, rock);
                    block(k * 6.38, 2.31, 1, 4, 1.36, 8.31, tile, .39);
                    for (int j = -1; j <= 1; j++)
                        block(k * 6.38 + j, 1, -3.04, .45, .86, .12, glass);
                }
        }
        for (int j = 0; j < (service ? 18 : 6); j++)
            devotee((j % 2 ? 1 : -1) * (.87 + .6 * sin(3 * j)), -14 + fmod(t * .64 + j * .97, 8.18),
                    j, j == 1);
    }
    SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
    SDL_RenderCopy(r, tex, nullptr, &target);
    focusHeight = 0;
    dist = 36;
}
