// Modular interiors, lit and projected with the court renderer.
void fittings(int venue, C silk, C brass, C oak, double t) {
    const C marble = 0xe0d5b6, iron = 0x343646, cedar = 0xab6d3e;
    auto table = [&](double x, double z, double w, double d) {
        for (int s : {-1, 1})
            block(x + s * (w * .5 - .16), .04, z, .2, 1.02, d * .83, oak);
        block(x, 1.05, z, w, .16, d, cedar);
        block(x, 1.21, z, w * .94, .03, d * .83, silk);
    };
    if (venue == 0) {
        for (int side : {-1, 1})
            for (int row = 0; row < 3; row++) {
                double x = side * (2.5 + .33 * row), z = 2.9 - row * 2.35;
                table(x, z, 1.04, 1.94);
                block(x, 1.26, z, .59, .04, .84, marble);
                drum(x, 1.3, z, .11, .13, .04, brass);
            }
        table(0, 2.1, 2.1, 1.35);
        block(0, 1.26, 2, 1.4, .15, .78, marble);
    } else if (venue == 1) {
        table(0, 2.5, 6.1, 1.3);
        drum(0, 1.2, 2.4, .48, .12, .34, brass);
        block(0, 1.52, 2.4, .11, 1.68, .11, brass);
        block(0, 3.2, 2.4, 2.45, .09, .13, brass);
        for (int k : {-1, 1}) {
            block(k, 2.22, 2.4, .04, .99, .04, brass);
            drum(k, 2.1, 2.4, .25, .5, .13, brass);
        }
        for (int i = -5; i <= 5; i++)
            block(i * .39, .06, -1.3, .09, 1, .1, oak);
        block(0, 1.06, -1.3, 4.2, .1, .15, cedar);
    } else if (venue == 2) {
        table(0, 1.2, 4.2, 4.7);
        block(0, 1.25, 1.2, 3.55, .09, 3.94, marble);
        for (int j = 0; j < 20; j++)
            block(1.3 * sin(j), 1.35, 1.23 + 1.6 * cos(j * 3), .52, .04, .48,
                  j % 2 ? 0x467c73 : 0x9a8f5a);
        for (int k : {-1, 1}) {
            block(k * 2.35, 0, 3.65, .11, 4.85, .11, brass);
            block(k * 2.94, 2.53, 3.65, 1.13, 2.24, .12, k < 0 ? 0x9b3836 : 0x256d75, .93);
        }
    } else if (venue == 3) {
        for (int k : {-1, 1})
            for (int j = 0; j < 6; j++) {
                block(k * 4.2, j * .86, 4.98, 3.5, .18, 1, oak);
                for (int b = 0; b < 14; b++)
                    block(k * 4.2 + b * .24 - 1.6, j * .86 + .18, 4.94, .205, .44 + .06 * (b % 4),
                          .8, array<C, 4>{0x3e7973, 0x885149, 0xb28745, 0x334773}[(b + j) % 4]);
            }
        table(0, 1, 3.6, 1.7);
        for (int j = 0; j < 5; j++)
            block(-.95, 1.3 + .14 * j, 1.2, 1, .135, .68, j % 2 ? brass : oak);
        block(.5, 1.26, .9, 1.23, .08, 1.05, marble);
    } else if (venue == 4) {
        drum(0, .1, 1.2, 1.26, 1, 1, oak);
        drum(0, 1.1, 1.2, 3, 3, .18, cedar);
        for (int j = 0; j < 9; j++) {
            double x = 2.35 * sin(.698 * j), z = 1.2 + 2.35 * cos(.698 * j);
            drum(x, 1.3, z, .13, .2, .34, brass);
            block(x * .65, 1.3, 1.2 + (z - 1.2) * .65, .63, .03, .47, marble);
        }
    } else if (venue == 5) {
        for (int x = -10; x <= 10; x++)
            if (abs(x) > 1)
                block(x * .52, .03, -.12, .09, 5.25, .12, iron);
        for (int y : {0, 1, 5})
            block(0, y, -.12, 10.65, .16, .17, iron);
        block(1.07, 1.24, -.26, .56, .52, .25, brass);
        block(1.07, 1.35, -.4, .09, .24, .1, iron);
    } else if (venue == 6) {
        for (int n = 0; n < 3; n++)
            block(0, .1 + n * .4, 1.26, 3. - n * .55, .39, 2.26 - n * .35, marble);
        block(0, 1.26, 1.26, 1.87, .36, 1.32, silk);
        drum(0, 1.62, 1.26, .53, .53, .26, brass);
        for (int k = 0; k < 8; k++)
            block(.48 * sin(k * .785), 1.88, 1.26 + .48 * cos(k * .785), .23, .32, .2, brass, .05);
        for (int i = 0; i < 38; i++)
            block(3.3 * sin(i * 8.6 + t), 5 - fmod(t + i * .48, 4.8), 3 * cos(i * .81), .06, .12,
                  .08, brass);
    }
}
