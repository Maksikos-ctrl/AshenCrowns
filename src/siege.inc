// The breach and the subsequent streets share the same gate axis.
void citadel(const Campaign& g, const World& w, double t) {
    auto& f = g.orders;
    bool urban = f.streets;
    int s = g.b.attacker == g.player ? 1 : -1;
    C stone = g.palisades[g.b.land - 1] ? 0xa57949 : 0xbba994, dark = tint(stone, .68);
    C brass = 0xe7b657, wood = 0x6a3924;
    double wallX = urban ? -9 * s : 0;
    for (int k = -21; k <= 21; k++) {
        double z = k * 2.;
        int segment = abs(k) < 2 ? 3
                      : k < 0    ? (k < -12  ? 0
                                    : k < -5 ? 1
                                             : 2)
                                 : (k > 12  ? 6
                                    : k > 5 ? 5
                                            : 4);
        int hp = g.steel.masonry[segment];
        if (g.steel.fire[segment] && hp) {
            for (int j = 0; j < 4; j++)
                block(wallX - .9 * s, 1.3 + .38 * j, z + .5 * sin(t * 4 + j), .68,
                      1.5 + .81 * sin(j + t * 8 + k), .69, j % 2 ? 0xffbe47 : 0xf45822, .1);
            block(wallX + .9 * sin(z), 5.2 + fmod(t * 1.6 + abs(k), 3.), z, 1.13, 1.72, 1.06,
                  0x514b49, .25);
        }
        if (!hp && abs(k) >= 2) {
            for (int j = 0; j < 5; j++) {
                double q = urban ? 1. : min(1., g.clash.clock * 1.25);
                double y = max(0., 3.2 + 1.6 * q - 5.8 * q * q);
                block(wallX + sin(k * 79 + j) * q * 2.7, .02 + y, z + .48 * cos(j * 2.1), .87,
                      .36 + .17 * j, .98, dark, .72, q * j);
            }
            continue;
        }
        if (abs(k) < 2) {
            double gate = g.clash.wall * .045;
            if (gate > 0)
                block(wallX, 0, z, 1.47, gate, 2, wood);
            else
                for (int j = 0; j < 4; j++)
                    block(wallX + sin(k * 71 + j) * 1.57, .01, z + j * .37 - .65, .88,
                          .17 + j * .11, .65, dark, .7);
            continue;
        }
        bool tower = abs(k) == 2 || abs(k) % 8 == 0;
        double h = (tower ? 7 : 4.7) * (.48 + .0052 * hp);
        double damage = (100 - g.clash.wall) * .032 * max(0., 1. - abs(k) / 6.);
        if (abs(k) < 6)
            h = max(1.2, h - damage);
        double width = tower ? 3.8 : 1.9;
        block(wallX, 0, z, width, h, tower ? 3.7 : 2, stone);
        block(wallX, h - .29, z, width + .25, .32, tower ? 4 : 2, dark);
        for (int a : {-1, 1})
            block(wallX + a * (width * .5 - .19), h, z, .51, .73, tower ? 2.45 : 1.03, stone);
        if (tower) {
            block(wallX - s * 1.95, h - 2, z, .17, 1.19, .3, 0x423734);
            block(wallX, h, z, .1, 3.8, .12, wood);
            block(wallX, h + 2, z + .9, .14, 1.49, 1.84,
                  w.states[w.lands[g.b.land - 1].owner].color);
        }
    }
    for (int lane : {-3, -1, 1, 3})
        for (int j = 0; j < 7; j++) {
            double x = s * ((urban ? 12 : 6) + j * 5.8), z = lane * f.width * .5;
            double h = (urban && !cam.clean ? 1.65 : 3.) + ((j * 7 + lane + 18) % 4) * .64;
            block(x, 0, z, 4.7, h, 4.4, j % 3 ? 0xe0c596 : 0xc2b09a);
            block(x, h, z, 5.25, 2.4, 5.06, j % 2 ? 0xa14831 : 0x614d53, .12);
            block(x, h - .41, z, 4.82, .21, 4.48, wood);
            for (int k : {-1, 1}) {
                block(x + 1.23 * k, 1.56, z, 1.03, 1.06, 4.46, 0x503b30);
                block(x, 0, z + k * 2.22, 1.11, 2, .07, wood);
            }
            block(x + 1.1, h + .25, z + .6, .75, 2.65, .83, stone);
            if ((urban || g.clash.wall < 57) && j == 0) {
                for (int k = 0; k < 12; k++) {
                    double a = fmod(t * .55 + k / 12., 1.);
                    block(x + .88 * sin(t * 4 + k) + a * 2, h + 6 * a, z + .8 * cos(t * 2 + k),
                          .43 + a, .62 + a, .43 + a,
                          a < .26   ? 0xff9928
                          : a < .44 ? 0xee5922
                                    : 0x62544b,
                          .65);
                }
            }
        }
    if (urban)
        return;
    int m = f.machine;
    double phase = fmod(t, m == tactics::Trebuchet ? 3. : 1.) / (m == tactics::Trebuchet ? 3. : 1.);
    for (int k : {-1, 1}) {
        double x = -s * (m == tactics::Tower ? 9. - f.tower * .066 : m == tactics::Ram ? 3.2 : 7.);
        double z = k * (m == tactics::Tower ? 8. : m == tactics::Ram ? 1.32 : 6.);
        block(x, .6, z, 3.66, .35, 2.31, wood);
        for (int j : {-1, 1})
            for (int l : {-1, 1}) {
                block(x + j * 1.2, .03, z + l * 1.17, 1.08, 1.06, .31, 0x492f20, .81);
                block(x + j * 1.2, .43, z + l * 1.33, .33, .29, .12, brass);
            }
        if (m == tactics::Ballista || m == tactics::Firepot) {
            block(x, .92, z, .54, 1.32, .54, wood);
            block(x, 2.1, z, 3.8, .4, .51, brass);
            double zz = (g.steel.target - 3) * 11.;
            if (m == tactics::Ballista) {
                block(x + s, 2.22, z, .23, .24, 4.14, wood);
                block(x * (1 - phase), 2.56 + phase * .7, z + (zz - z) * phase, 2., .16, .19,
                      0xf5edd6);
            } else {
                block(x, 2.3, z, 1.78, .7, 1.19, 0x584239);
                for (int a = 0; a < 8; a++) {
                    double u = fmod(phase + .02 * a, 1.);
                    block(x * (1 - u), 2.94 + 6 * u * (1 - u), z + (zz - z) * u, .75, .9, .72,
                          a % 2 ? 0xff6a21 : 0xffc15c, .36);
                }
            }
        } else if (m == tactics::Tower) {
            for (int j : {-1, 1})
                for (int l : {-1, 1})
                    block(x + j * 1.48, .9, z + l * .91, .3, 6, .29, wood);
            for (int j = 0; j < 10; j++)
                block(x, 1 + j * .56, z, 3.14, .47, 2.1, j % 2 ? 0x98633c : 0x82502f);
            for (int j : {-1, 1})
                block(x, 6.51, z + j * .97, 3.28, 1.03, .22, wood);
            block(x + s * 1.92, 6.41, z, 2.1, .19, 2, 0xd39858);
        } else if (m == tactics::Ram) {
            for (int a : {-1, 1})
                block(x + .8 * a, .92, z, .27, 1.7, 1.86, wood);
            block(x, 2.35, z, 4.22, .84, 2.33, 0x794329, .52);
            double end = x + s * (2.5 + .7 * cos(t * 6.28));
            block(end - s * 2.5, 1.31, z, 5.12, .47, .47, 0xb67940);
            block(end, 1.24, z, .77, .71, .67, 0x555568);
        } else {
            bool heavy = m == tactics::Trebuchet;
            double h = heavy ? 4. : 2.1, L = heavy ? 3.86 : 2.2;
            for (int j : {-1, 1})
                bone(x + j * 1.37, .91, z, x, h, .24, wood);
            double a = .25 + min(1., phase * 4.) * (1 - phase) * 2.46;
            double dx = s * L * cos(a), dy = L * sin(a);
            bone(x + dx * .44, h - dy * .44, z, x - dx, h + dy, .16, 0xc1894b);
            block(x + dx * .44, h - dy * .44, z, .84, heavy ? 1.12 : .45, 1.36, wood);
            block(x - dx, h + dy, z, .87, .29, .91, 0x4c3129);
            if (phase > .22) {
                double u = (phase - .22) / .78;
                block(x * (1 - u), h + L + (3 - h - L) * u + 4 * u * (1 - u) * (heavy ? 6 : 3),
                      z * (1 - u), .64, .7, .66, 0x463c36, .74);
                if (u > .82)
                    for (int j = 0; j < 7; j++)
                        block(-s * (u - .82) * j * 3, 2 + j * .24, (j - 3) * .51, .33, .42, .49,
                              j % 2 ? brass : dark);
            }
        }
    }
    if (g.clash.ladders > 0)
        for (int k : {-1, 1}) {
            double z = k * 11.;
            for (int l : {-1, 1})
                bone(-s * 3, 0, z + l * .48, -s * .82, 5.6, .094, wood);
            for (int i = 1; i <= 9; i++)
                block(-s * (3 - i * .212), i * .54, z, .15, .13, 1.08, 0xbf8546);
        }
}
