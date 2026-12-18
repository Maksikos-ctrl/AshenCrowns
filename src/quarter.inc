// Orthographic view of the same western lots visible from the town square.
static constexpr double districtX = 510, districtY = 414, scale = 22.6, slope = .69;
static SDL_Point lotCenter(int id, double yaw) {
    double x = (id % 7 - 3) * 4, z = (id / 7 - 3) * 4;
    return {int(districtX + scale * (x * cos(yaw) - z * sin(yaw))),
            int(districtY - scale * slope * (x * sin(yaw) + z * cos(yaw)))};
}
static int lotAt(int x, int y, double yaw) {
    double u = (x - districtX) / scale, v = (districtY - y) / (scale * slope);
    int col = int(floor(3.5 + (u * cos(yaw) + v * sin(yaw)) / 4));
    int row = int(floor(3.5 + (v * cos(yaw) - u * sin(yaw)) / 4));
    return row < 0 || row >= 7 || col < 0 || col >= 7 ? -1 : row * 7 + col;
}
void frontage(double x, double z, double h, C roof, C wall, bool winter, bool smoke, double time) {
    block(x, 0, z, 2.96, .29, 2.5, 0x948773);
    block(x, .28, z, 2.76, h, 2.28, wall);
    for (int j : {-1, 1}) {
        for (int k : {-1, 1})
            block(x + j * 1.34, .26, z + k * 1.12, .15, h, .15, 0x603829);
        block(x + .84 * j, .91, z - 1.16, .47, .51, .1, 0x533527);
        block(x + .84 * j, .96, z - 1.24, .32, .35, .08, 0xffd989);
        glow(x + .84 * j, 1.11, z - 1.32, .93);
        block(x + j * 1.4, .91, z, .08, .54, .56, 0x5c4235);
    }
    block(x, .27, z - 1.18, .66, 1.31, .1, 0x633f2c);
    block(x, h + .23, z, 3.18, .14, 2.78, 0x422c1e);
    for (int j = 0; j < 9; j++)
        block(x, h + .36 + j * .119, z, 3.22 - j * .34, .13, 2.8,
              winter ? 0xd4e3ec : tint(roof, 1 - .08 * (j % 2)));
    block(x + .83, h + .75, z + .58, .42, 1.1, .42, 0x8c644f);
    if (smoke)
        for (int j = 0; j < 5; j++) {
            double a = fmod(j * .2 + time * .52, 1.), q = .13 + .33 * a;
            block(x + .83 + a * a, h + 1.85 + 1.62 * a, z + .58, q, q, q, 0xbfb8aa);
        }
}
void quarterLots(const borough::Ward& ward, double shift, double time, C flag, Climate sky,
                 int hover, int pick, bool denied = false) {
    using namespace borough;
    bool winter = sky.snow >= 43;
    for (int id = 0; id < cells; id++) {
        const auto& lot = ward.lots[id];
        double x = shift + (id % 7 - 3) * 4, z = (id / 7 - 3) * 4;
        C soil = winter ? 0xc2d1d6 : sky.kind == 4 ? 0xb7a057 : 0x829956;
        C base = lot.kind == Empty ? soil : winter ? 0xb5b3a5 : 0xb39970;
        if (blueprint || lot.kind != Empty) {
            block(x, .045, z, 4, .055, 4,
                  hover == id  ? 0xffdc83
                  : pick == id ? 0xe4aa51
                  : winter     ? 0x879a94
                               : 0x596e3c);
            double span = id == hover || id == pick ? 3.62 : 3.93;
            block(x, .102, z, span, .021, span, tint(base, .88 + (id * 47 % 13) * .009));
        }
        if (lot.kind == Empty) {
            if (hover == id)
                block(x, .134, z, 3.5, .04, 3.5, denied ? 0xc57158 : 0xbadf82);
            continue;
        }
        if (lot.kind == Road) {
            block(x, .13, z, 2, .045, 2, 0xcfa872);
            for (auto [dx, dz] : {pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) {
                int nx = id % 7 + dx, nz = id / 7 + dz;
                if ((nx >= 0 && nx < 7 && nz >= 0 && nz < 7 &&
                     ward.lots[nx + nz * 7].kind != Empty) ||
                    (id == gate && dx == 1))
                    block(x + dx * 1.48, .133, z + dz * 1.48, dx ? 1.12 : 2, .05, dx ? 2 : 1.12,
                          0xcfa872);
            }
            if (id == gate) {
                for (int k : {-1, 1})
                    block(x + .8, .1, z + k * 1.34, .31, 3.6, .32, 0x68432e);
                block(x + .8, 3.22, z, .42, .4, 3.32, 0x563926);
                block(x + .8, 3.63, z, .86, .48, 3.71, 0x93492d, .5);
                block(x + .81, 3.9, z - 1.33, .11, 1.8, .11, 0x563926);
                block(x + .11, 4.76, z - 1.33, 1.42, .84, .13, flag);
            }
            continue;
        }
        block(x + .25, .13, z + .16, 3.3, .014, 2.84, winter ? 0x969da3 : 0x927951);
        if (lot.until) {
            for (int a : {-1, 1})
                for (int b : {-1, 1})
                    block(x + 1.38 * a, .12, z + 1.28 * b, .16, 2.65, .16, 0x65462f);
            for (int a : {-1, 1})
                for (double y : {.38, 1.35, 2.33}) {
                    block(x, y, z + a * 1.29, 3.05, .17, .13, 0x9a6b45);
                    block(x + a * 1.4, y, z, .16, .17, 2.86, 0x9a6b45);
                }
            for (int j = 0; j < 4; j++)
                block(x, .2 + j * .24, z, 2.25, .21, 1.1, 0xc0915d);
            continue;
        }
        bool active = lot.staff > 0;
        switch (lot.kind) {
        case Farm:
            for (int j = 0; j < 7; j++) {
                block(x - 1.47 + .49 * j, .14, z, .46, .08, 3.31, 0x896242);
                for (int q = 0; q < 7; q++)
                    block(x - 1.47 + .49 * j, .22, z - 1.43 + .47 * q, .32,
                          (active ? .6 : .19) + .047 * sin(q + j + time * 2), .36,
                          winter ? 0xe5e7db : ((j + q) % 3 ? 0xe7b549 : 0xceb053), .8);
            }
            for (int k : {-1, 1}) {
                block(x, .62, z + 1.73 * k, 3.65, .1, .11, 0x79502c);
                for (int j = -1; j < 2; j++)
                    block(x + j * 1.72, .1, z + 1.73 * k, .14, .86, .13, 0x624625);
            }
            break;
        case Mill: {
            block(x, .12, z, 2.33, 3.47, 2.31, 0xd7c8a4, .72);
            block(x, 3.58, z, 2.51, 1.36, 2.51, winter ? 0xe4e9e9 : 0x6a4940, .06);
            block(x, 2.51, z - 1.2, .37, .38, .9, 0x664a31);
            for (int k = 0; k < 4; k++) {
                double rad = k * 1.570796327 + (active ? time * 1.12 : 0) + .34;
                for (int j = 1; j <= 11; j++) {
                    double a = .17 * j;
                    block(x + cos(rad) * a, 2.54 + sin(rad) * a, z - 1.6, .22, .21, .17, 0x7d5531);
                    if (j > 4)
                        block(x + cos(rad) * a - sin(rad) * .218,
                              2.55 + sin(rad) * a + cos(rad) * .218, z - 1.62, .32, .29, .12,
                              0xffe6aa);
                }
            }
            break;
        }
        case Timber:
            for (int k : {-1, 1})
                for (int j : {-1, 1})
                    block(x + k * 1.36, .1, z + j * .96, .17, 2, .17, 0x66472e);
            block(x, 2.1, z, 3.41, .63, 2.62, winter ? 0xdce9ed : 0x77482d, .66);
            for (int j = 0; j < 8; j++)
                block(x, .2 + j / 3 * .42, z - 1 + (j % 3) * .51, 2.9, .38, .4, 0xab7247);
            break;
        case Mine:
            for (int j = 0; j < 6; j++)
                block(x + (j % 3 - 1) * 1.01, .14, z + .38 + (j / 3) * .86, 1.8,
                      1.9 + (j * 7 % 5) * .37, 1.76, 0x787777, .28);
            block(x, .15, z - .54, 1.3, 1.45, .32, 0x28272a);
            for (int k : {-1, 1}) {
                block(x + k * .71, .16, z - .75, .21, 1.75, .22, 0x75442a);
                block(x + k * .41, .16, z - 1.23, .1, .095, 1.31, 0x434047);
            }
            block(x, 1.88, z - .76, 1.93, .21, .32, 0x885738);
            break;
        case Market:
        case Well: {
            bool well = lot.kind == Well;
            if (well) {
                block(x, .17, z, 1.73, .8, 1.67, 0x958572);
                block(x, .98, z, 1.3, .02, 1.28, 0x3f8499);
            } else {
                block(x, .18, z - .46, 3, .68, 1.2, 0x93603c);
                for (int j = 0; j < 6; j++)
                    block(x - 1.2 + j * .48, .86, z - .52, .4, .32, .7,
                          j < 3 ? 0xda9533 : 0xa8442e);
            }
            for (int k : {-1, 1})
                block(x + k * (well ? .93 : 1.51), .17, z, .14, 2.4, .16, 0x694327);
            for (int j = -3; j <= 3; j++)
                block(x + j * (well ? .32 : .51), 2.48, z, well ? .33 : .52, .2, well ? 1.77 : 2.22,
                      well    ? 0x563831
                      : j % 2 ? flag
                              : 0xffe2ad);
            break;
        }
        default: {
            C roof = lot.kind == Hospital ? 0xf2e5cf
                     : lot.kind == Smith  ? 0x435569
                     : lot.kind == Bakery ? 0xc86928
                     : lot.kind == Inn    ? flag
                                          : 0x9a432c;
            frontage(x, z, lot.kind == Inn ? 2.74 : 1.91, roof, 0xe5c392, winter,
                     active || lot.kind == House, time + id);
            if (lot.kind == Hospital) {
                block(x, 1.8, z - 1.32, .81, .19, .09, 0xb33b32);
                block(x, 1.5, z - 1.32, .19, .82, .1, 0xb33b32);
            }
            if (lot.kind == Smith) {
                block(x - .9, .2, z - 1.58, .65, .56, .52, 0x433d3a);
                block(x - .9, .76, z - 1.58, .85, .16, .47, 0x565662);
            }
            if (lot.kind == Bakery)
                for (int k = 0; k < 4; k++)
                    block(x + .32 + k * .34, .31, z - 1.47, .31, .32, .48, 0xce7c36);
        }
        }
        if (active) {
            double px = x + sin(id + time * .88) * 1.32;
            for (int j : {-1, 1})
                block(px + j * .1, .15, z - 1.66 + j * .09 * sin(time * 6), .14, .36, .15,
                      0x46382f);
            block(px, .51, z - 1.66, .35, .41, .32, flag);
            block(px, .92, z - 1.66, .29, .29, .31, 0xf5c583);
            block(px, 1.2, z - 1.66, .43, .12, .43, 0x644127);
        }
    }
}
void quarter(const borough::Ward& ward, const Province& p, double yaw, double time, C flag,
             Climate sky, int hover, int pick, bool denied = false) {
    blueprint = true;
    cs = cos(yaw);
    sn = sin(yaw);
    up = slope;
    forward = sqrt(1 - up * up);
    bool snow = sky.snow >= 43;
    C grass = snow ? 0xc2d3dc : p.terrain == "Степь" ? 0xab935a : 0x687c46;
    fill(depth.begin(), depth.end(), 0);
    fill(pixels.begin(), pixels.end(), grass);
    block(0, -.55, 0, 86, .49, 86, grass);
    mt19937 gen(p.id * 891);
    for (int j = 0; j < 255; j++) {
        double x = int(gen() % 64) - 32, z = int(gen() % 58) - 29;
        if ((abs(x) < 16 && abs(z) < 16) || abs(z) < 2.2 || p.terrain == "Степь" && j % 3)
            continue;
        double h = 2 + gen() % 4;
        block(x, .01, z, .29, 1.2, .27, 0x65442e);
        block(x, .58, z, 2.2, h * .75, 2.18, 0x2d5239, .06);
        block(x, h * .41, z, 1.8, h * .64, 1.8, snow ? 0xdadfe2 : 0x416642, .04);
    }
    block(24, 0, 0, 20, .14, 2.06, 0xc29969);
    quarterLots(ward, 0, time, flag, sky, hover, pick, denied);
    SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
    SDL_RenderCopy(r, tex, nullptr, nullptr);
    blueprint = false;
}
