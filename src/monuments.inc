// Tabletop view for the building commission and the hero's travel journal.
void monument(int type, double time, SDL_Rect target, C cloth) {
    blueprint = false;
    modelY = 0;
    focusX = focusZ = 0;
    focusHeight = 3.0;
    dist = 26;
    sunlight = 1;
    double yaw = .48 + time * .13;
    cs = cos(yaw);
    sn = sin(yaw);
    up = .44;
    forward = sqrt(1 - up * up);
    fill(depth.begin(), depth.end(), 0);
    for (int y = 0; y < height; y++)
        fill_n(pixels.begin() + y * width, width, tint(0x22485b, .50 + y * .00096));
    C sand = 0xe6cf9b, slate = 0x304353, bronze = 0xebad50, tile = 0x286263, oak = 0x8a5237;
    bool water = type == 0 || type == 6 || type == 7 || type == 10;
    block(0, -1.1, 0, 20, .75, 16, 0x172b32, .94);
    block(0, -.4, 0, 18.9, .4, 15, water ? 0x286485 : 0x708059);
    if (water)
        for (int j = 0; j < 68; j++)
            block(8 * sin(j * 4.4), .02, 6.6 * cos(j * 2.7), .7 + .25 * sin(time * 2 + j), .025,
                  .063, 0x5ca4ac);
    auto tower = [&](double x, double z, double h, double side, bool spire) {
        block(x, 0, z, side + .35, .6, side + .35, slate);
        block(x, .55, z, side, h - .55, side, sand, .89);
        block(x, h, z, side + .14, .33, side + .14, bronze);
        for (int k : {-1, 1})
            for (double y = 1.1; y < h - .9; y += 1.75) {
                block(x + side * .48 * k, y, z, .17, .81, .35, slate);
                block(x, y, z + side * .48 * k, .35, .81, .17, slate);
            }
        if (spire)
            block(x, h + .33, z, side + .38, side * 1.04, side + .38, tile, .04);
        else
            for (int k : {-1, 1})
                for (int l : {-1, 1})
                    block(x + k * side * .38, h + .3, z + l * side * .38, .44, .55, .44, slate);
    };
    auto hall = [&](double x, double z, double d, double h, C roof) {
        block(x, 0, z, d, h, 4.4, sand);
        block(x, h, z, d + .7, 2.1, 5, roof, .36);
        for (int j = -int(d / 2) + 1; j < d / 2; j++)
            block(x + j, .65, z - 2.23, .52, h - 1, .16, slate);
    };
    if (type == 0) {
        for (int i = 0; i < 16; i++)
            block(2.7 * cos(i * .4), 0, 2.7 * sin(i * .4), 2.5, 1.2, 2.5, slate);
        tower(0, 0, 9, 3.8, false);
        for (int j = 0; j < 3; j++)
            block(0, 2 + j * 2, 0, 3.89, .44, 3.89, cloth);
        block(0, 9.3, 0, 2, 1.47, 2, 0xffe691);
        block(0, 10.8, 0, 3, 1.55, 3, tile, .1);
        for (int j = 0; j < 9; j++)
            block(cos(time) * j, 10, sin(time) * j, .33, .15, .33, bronze);
    } else if (type == 1 || type == 4 || type == 5) {
        hall(0, 0, 10, 4, type == 1 ? cloth : tile);
        for (int k : {-1, 1})
            for (int l : {-1, 1})
                tower(k * 5, l * 2.25, type == 4 ? 7 : 5, 2.5, type != 5);
        tower(0, .8, type == 4 ? 8 : 6, 3.5, type != 5);
        if (type == 4)
            for (int j = -3; j <= 3; j++)
                block(j, 1, -2.36, .41, 2.6, .16, j % 2 ? 0x4487be : 0xb34b40);
        if (type == 5)
            for (int j = -4; j <= 4; j++)
                block(j, 4, -2.4, .51, 1.1, .7, slate);
    } else if (type == 2) {
        for (int i = 0; i < 4; i++)
            block(0, i * .22, 0, 13 - i * .8, .25, 9 - i * .7, sand);
        for (int k : {-1, 1})
            for (int j = -4; j <= 4; j += 2)
                block(j, .9, k * 3, .74, 4, .74, sand);
        block(0, 1, 0, 8, 3.8, 4, oak);
        block(0, 4.9, 0, 11, .59, 7.8, bronze);
        block(0, 5.5, 0, 11.3, 2.42, 8, tile, .13);
    } else if (type == 3) {
        tower(0, 0, 3, 6, false);
        for (int j = 0; j < 64; j++) {
            double p = j * .098175;
            block(4 * cos(p), 6.5 + 4 * sin(p), 0, .41, .42, .3, bronze);
            block(4 * cos(p), 6.5 + 2 * sin(p), 3 * sin(p), .42, .4, .4, sand);
        }
        block(0, 6, 0, 1.7, 1.7, 1.7, bronze);
        block(4 * cos(time), 6.5 + 2 * sin(time), 3 * sin(time), .77, .77, .77, cloth);
    } else if (type == 6) {
        for (int j = -8; j <= 8; j++) {
            double h = 2 + 1.55 * cos(j * .2);
            block(j, h, 0, 1.06, .53, 3.4, sand);
            if (j % 4 == 0)
                block(j, 0, 0, 1.24, h, 3.08, slate);
            for (int k : {-1, 1})
                block(j, h + .5, k * 1.53, .84, .57, .27, bronze);
        }
        for (int k : {-1, 1})
            tower(k * 6, 0, 4.4, 2.1, true);
    } else if (type == 7 || type == 10) {
        if (type == 7) {
            hall(0, 4.7, 11, 3.3, cloth);
            for (int j : {-1, 1})
                block(j * 4, 0, 0, 2.4, .71, 12, oak);
        }
        for (int k = -5; k <= 5; k++)
            block(0, .42 + .14 * cos(time + k * .09), k, 3.8 - k * k * .12, 1.68, 1.12, oak);
        block(0, 1, 0, .26, 8, .27, slate);
        for (int j = 0; j < 12; j++)
            block(0, 3 + j * .44, -.7 * sin(j * .26), 5 - j * .19, .48, .12,
                  j % 4 ? 0xf9e0ac : cloth);
    } else if (type == 8) {
        for (int k : {-1, 1}) {
            block(4 * k, 0, 1, 5, 4, 4, cloth, .05);
            block(4 * k, 0, -1.1, 1.55, 2, .15, slate, .1);
        }
        for (int j = 0; j < 10; j++)
            block(1.3 * cos(j * .63), 0, 1.3 * sin(j * .63), .65, .43, .65, slate);
        for (int k = 0; k < 6; k++)
            block(.5 * cos(k), 0, .5 * sin(k), .72, 1.4 + .73 * cos(k + time * 7), .71,
                  k % 2 ? 0xffbe55 : 0xd54d28, .04);
    } else {
        for (int k : {-1, 1})
            for (int j = -5; j <= 5; j += 2)
                tower(j, k * 3, 2.4 + 1.51 * (j % 3 + 2), 1.1, false);
        block(0, 0, 0, 2.3, 1, 1.46, oak);
        block(0, 1, 0, 2.35, .49, 1.53, bronze);
    }
    SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
    SDL_RenderCopy(r, tex, nullptr, &target);
    focusHeight = 0;
    dist = 36;
}
