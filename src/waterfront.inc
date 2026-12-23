int detail = 1;
void merchantShip(double x, double z, double t, C colour) {
    const C oak = 0x613720, canvas = 0xffefca;
    double y = -.69 + .12 * sin(2 * t + x * .25);
    block(x, y, z, 8.8, 1.05, 2.52, oak, 1.22);
    block(x, y + .94, z, 10.6, .19, 3.04, 0xdd9750);
    for (int k : {-1, 1}) {
        block(x, y + 1, z + 1.47 * k, 10.52, .46, .12, oak);
        block(x + 4.41 * k, y + 1, z, 1.75, .85, 2.98, 0x854125, .96);
        for (int j = -4; j <= 4; j++)
            block(x + j, y + .69, z + 1.42 * k, .43, .43, .11, j % 2 ? colour : 0xe9b061);
    }
    block(x, y, z, .19, 8.8, .19, oak);
    block(x, y + 7.61, z, 6.12, .13, .19, oak);
    for (int j = 0; j < 10; j++) {
        double a = (j + .5) / 10.;
        for (int k = 0; k < 8; k++)
            block(x + (k - 3.5) * .695, y + 2.55 + j * .50,
                  z - (.72 + .1 * sin(t * 3 + k * .32)) * sin(a * 3.14159), .704, .54, .12,
                  k % 2 ? canvas : colour);
    }
    for (int k = 0; k < 8; k++)
        block(x + k * .23, y + 8.22 + .04 * sin(t * 5 + k), z + .11 * cos(t * 4 + k * .55), .24,
              .56, .09, colour);
}
void waterfront(const Campaign& g, const World& w, int i, double t, double yaw, double zoom) {
    auto& m = g.exchangeHouse.markets[i];
    auto& p = w.lands[i];
    C flag = w.states[p.owner].color;
    blueprint = false;
    focusHeight = 2;
    focusX = 0;
    focusZ = m.port ? -2 : 1;
    cs = cos(yaw);
    sn = sin(yaw);
    up = .54;
    forward = sqrt(1 - up * up);
    dist = zoom;
    lamps.clear();
    sunlight = 1;
    fill(depth.begin(), depth.end(), 0);
    fill(pixels.begin(), pixels.end(), 0xbdd7df);
    C oak = 0x653a23;
    // Broad stone embankment with a recessed waterline.
    block(0, -2, 23, 106, 2, 58, 0xb79c79);
    for (int k = -24; k <= 24; k++) {
        block(2 * k, -1.45, -6, 1.96, 1.58, .65, 0x948679);
        block(2 * k, 0, -6, 1.99, .18, .84, 0xe3c398);
    }
    if (m.port) {
        block(0, -1.54, -36, 135, .33, 62, 0x277284);
        for (int k = 0; k < (detail == 0 ? 130 : 380); k++) {
            double x = (k * 43 % 670) * .1 - 33 + sin(t * .72 + k * 2) * .65,
                   z = -7 - (k * 29 % 231) * .1;
            block(x, -1.19 + .03 * sin(t + x), z, .42 + .23 * cos(t + k), .02, .08,
                  k % 4 ? 0x398b95 : 0x91c2bc);
        }
        for (int a : {-1, 1}) {
            double x = 11 * a;
            for (int j = 0; j < 24; j++)
                block(x, -.48, -6 - j * .38, 3.24, .49, .35, j % 2 ? 0xa66940 : 0xaf7c4c);
            for (int j = 0; j < 4; j++)
                for (int k : {-1, 1})
                    block(x + k * 1.52, -1.6, -7 - j * 2.35, .27, 2.18, .27, oak);
            for (int j = 0; j < 3; j++)
                block(x + .52 * j, -.01, -8 - j * 1.25, 1.03, 1.04, 1.05, 0xc28341);
        }
        merchantShip(2.5, -11, t, flag);
        if (m.port == 2)
            merchantShip(-16, -9, t, 0xa14334);
        if (!g.closed(w, p.owner, p.owner, true))
            merchantShip(fmod(t * 1.6 + 21, 66.) - 33, -19, t, 0x275779);
    } else {
        block(0, -2, -27, 110, 2, 42, 0x889552);
        for (int k = -8; k <= 8; k++) {
            block(k * 3.7, 0, -13, .5, 2, .48, oak);
            block(k * 3.7, 1, -13, 3, 4, 3, 0x486642, .15);
        }
        block(0, 0, -7, 4, .64, 4, 0x92867c);
        block(0, .64, -7, 3.61, .12, 3.61, 0x498fa2);
        block(0, .75, -7, .88, 2, .88, 0xe4cca5, .6);
        block(0, 2.75, -7, 2.43, .47, 2.43, 0xc0ad8e, 1.22);
    }
    for (int row = 0; row < 2; row++)
        for (int k = -7; k <= 7; k++) {
            int seed = (p.id * 17 + 7 * k + row * 37 + 200);
            double x = k * 5.25 + row * 1.62, z = 8 + row * 6, h = 3.35 + .72 * (seed % 5);
            C roof[] = {0x94462b, 0x5d4950, 0x994f36, 0x524559};
            block(x, 0, z, 4.78, h, 4.67, seed % 2 ? 0xe5c797 : 0xc2aa8b);
            block(x, h, z, 5.25, 2.16, 5.32, roof[seed % 4], .17);
            block(x + 1.34, h + .31, z + .66, .71, 2.28, .73, 0x8c6954);
            for (int j : {-1, 1}) {
                block(x + j * 2.18, 0, z - 2.36, .16, h, .14, oak);
                block(x + j * 1.28, h - 1.6, z - 2.38, .8, 1.13, .14, 0x413730);
                block(x + j * 1.28, h - 1.04, z - 2.47, .85, .08, .08, 0xf7cd80);
            }
            block(x, h - .41, z - 2.37, 4.81, .16, .12, oak);
            block(x, 0, z - 2.4, 1.27, 2.19, .16, oak);
        }
    for (int j = -3; j <= 3; j++) {
        double x = j * 4.4, z = 3;
        C colours[] = {0xa7422a, 0x276876, 0xc18932, flag};
        for (int a : {-1, 1})
            for (int b : {-1, 1})
                block(x + a * 1.65, 0, z + b * .92, .13, 2.83, .13, oak);
        block(x, 0, z, 3.43, .88, 1.64, 0x9a5d36);
        for (int k = 0; k < 8; k++) {
            C dye = k % 2 ? colours[(j + 3) % 4] : 0xffe6b5;
            block(x - 1.68 + k * .48, 2.76, z, .49, .22, 2.96, dye);
            block(x - 1.68 + k * .48, 2.46, z - 1.46, .49, .43, .12, dye, .76);
            if (g.stock(i, (j + 3) % trade::Count) > k)
                for (int a : {-1, 1})
                    block(x - 1.46 + k * .41, .89, z + .38 * a, .39, .4, .52,
                          k % 2 ? 0xcc5128 : 0xeeb049, .82);
        }
    }
    // A guild hall, hoist and stacked cargo identify the working district.
    for (int j : {-1, 1}) {
        double x = j * 17;
        block(x, 0, -2, 4.6, 5.6, 5, 0xc89b6e);
        block(x, 5.6, -2, 5.3, 3.64, 5.8, 0x415761, .08);
        block(x, 0, -4.55, 2.31, 2.95, .18, oak);
        block(x, 3.6, -4.65, 1.47, 1.87, .13, flag);
        block(x, 4.2, -4.75, .9, .12, .08, gold);
        for (int n = 0; n < 6; n++)
            block(x - j * (3.25 + n % 3), 0, -3.6 + n / 3, 1, 1 + (n % 2) * .6, 1, 0x965933);
    }
    if (m.port) {
        block(-9, 0, -5, .46, 7, .46, oak);
        block(-9, 6.5, -6.7, .37, .31, 5.47, oak);
        double h = 2 + sin(t);
        block(-9, h, -9, .06, 6.5 - h, .06, oak);
        block(-9, h - 1, -9, 1, 1, 1, 0xc0874b);
    }
    for (int k = 0; k < (detail == 0 ? 12 : 26); k++) {
        int a = k % 2 ? 1 : -1;
        double x = a * (fmod(17 + k * 4.25 + t * (.65 + .19 * (k % 5)), 30.) - 15),
               z = .82 - (k % 4) * 1.59;
        double sway = sin(t * 6 + k);
        C cloth[] = {flag, 0x557265, 0xb36236, 0x42495b, 0x8e4243};
        for (int q : {-1, 1})
            block(x + .14 * sway * q, 0, z + .12 * q, .18, .63, .18, 0x423734, 1, -.13 * sway * q);
        block(x, .49, z, .55, .72, .44, cloth[k % 5], .78);
        block(x, 1.21, z, .39, .4, .39, 0xe0aa79);
        block(x, 1.54, z, .51, .22, .52, k % 2 ? oak : 0xc18049, .68);
    }
    cart(fmod(t * 1.7 + 14, 34.) - 17, -2.31, t * 4, 1);
    SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
    SDL_RenderCopy(r, tex, nullptr, nullptr);
}
