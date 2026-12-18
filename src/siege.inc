// Gate runs along the z axis, between the opposing armies.
void rampart(const Engagement& fight, int facing, C banner, bool timber, double t) {
    C stone = timber ? 0x997044 : 0xb6aca0;
    C dark = timber ? 0x533421 : 0x716957;
    for (int flank : {-1, 1}) {
        for (int j = 0; j < 10; j++) {
            double z = flank * (2.5 + j);
            block(0, 0, z, 1.58, 3.54, 1.01, stone);
            block(0, 3.48, z, 1.82, .22, 1.01, dark);
            block(0, 3.68, z, 1.52, timber ? .94 : .69, .58, stone, timber ? .05 : 1.);
            if (timber)
                block(-facing * .84, .03, z, .23, 3.63, .18, dark);
            else
                for (int k = 0; k < 4; k++)
                    block(0, .81 + k * .82, z, 1.62, .043, 1, dark);
        }
        for (int j : {3, 11}) {
            double z = flank * j;
            block(0, 0, z, 2.7, 5.75, 2.6, stone);
            for (int a : {-1, 1}) {
                block(a * 1.35, 3.38, z, .08, 1.1, .29, 0x302721);
                block(a * 1.38, 4.7, z, .14, .12, 2.62, dark);
            }
            block(0, 5.7, z, 3.07, .38, 3.02, dark);
            block(0, 6.08, z, 3.5, 2.35, 3.5, 0x754331, .065);
            block(0, 8.35, z, .084, 1.66, .084, 0x423e30);
            block(-facing * .77, 9.23, z + .09 * sin(t * 4), 1.6, .76, .11, banner);
        }
    }
    for (int plank = 0; plank < 10; plank++) {
        double z = (plank - 4.5) * .37;
        double h = 3.91 - max(0., (100 - fight.wall) * .032) * max(0., 1. - abs(z) * .62);
        block(0, .02, z, .83, h, .35, plank % 2 ? 0x6a3924 : 0x7d4928);
    }
    block(0, 3.9, 0, 1.78, .74, 4, stone);
    for (int j : {-1, 1})
        block(0, .68, j * .87, .89, .24, 1.6, 0x332e2b);
    if ((facing == 1 && fight.method == 0) || facing == -1 || fight.wall < 70) {
        double x = -facing * 3.48;
        for (int a : {-1, 1}) {
            block(x, .55, a * .86, 3.4, .33, .23, 0x624426);
            for (int j : {-1, 1}) {
                block(x + j * 1.23, .04, a, 1., 1., .24, 0x392920, .79);
                block(x + j * 1.13, .63, a * .86, .23, 1.61, .23, 0x774825);
            }
        }
        block(x, 2.18, 0, 4, .85, 2.36, 0x995634, .61);
        double swing = .52 * cos(t * 6.283);
        block(x + facing * swing, 1.02, 0, 4.49, .62, .62, 0x855937);
        block(x + facing * (2.23 + swing), .94, 0, .53, .78, .81, 0x464952);
    }
    if (fight.ladders || (facing == 1 && fight.method == 2)) {
        for (int j : {-1, 1}) {
            double z = j * 6.3;
            for (int k : {-1, 1})
                block(-facing * 3.2, 0, z + .52 * k, .14, 4.8, .14, 0x563821, 1, 2.6 * facing);
            for (int k = 1; k <= 10; k++)
                block(-facing * (3.2 - k * .24), .44 * k, z, .16, .11, 1.11, 0xdfb372);
        }
    }
    if (fight.wall < 65)
        for (int j = 0; j < 15; j++) {
            double phase = fmod(.5 * t + .143 * j, 1.);
            block(phase * 1.5 + .45 * sin(j * 4.), 3.5 + phase * 5, (j % 2 ? 1 : -1) * 1.3,
                  .23 + phase * .6, .34 + phase * .53, .34 + phase * .4,
                  j % 2 ? 0x73665e : 0x554f4e);
        }
}
