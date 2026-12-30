// Stage a conversation at the long window. The camera eases in on each reply.
void audience25(double t, double shot, int speaker) {
    double pan = .09 * sin(t * .4);
    sn = sin(pan);
    cs = cos(pan);
    up = .17;
    forward = sqrt(1 - up * up);
    dist = 5.55 + 1.6 * exp(-1.6 * shot);
    focusX = -cs * dist * .267;
    focusZ = sn * dist * .267;
    focusHeight = .97;
    sunlight = 1;
    beginBoard(0xd2a468);
    C cloth[] = {0xb74436, 0x297970, 0x4768a6, 0xb38333, 0x893e68, 0x567146};
    C dye = cloth[speaker % 6];
    block(0, -.17, 0, 20, .32, 13, 0x77614e);
    block(0, .002, 0, 3.8, .01, 9, 0xc49848);
    block(0, .016, 0, 3.64, .01, 9, tint(dye, .65));
    for (int k = -6; k <= 6; k++) {
        if (abs(k) > 1)
            block(k * 1.35, 1.9, 3.4, 1.34, 4, .34, 0x62544b);
        block(k * 1.35, .35, 3.19, 1.35, .7, .56, 0x75624f);
        block(k * 1.35, 2.1, 3.45, .09, 3, .1, 0x47372f);
    }
    for (int i = -4; i <= 4; i++)
        block(1.7 * i, .41, 5, .9, 1.1 + .6 * sin(i * 3.4), 1, 0x987862);
    block(0, 1.89, 3.4, 8, .09, .13, 0x534332);
    for (int s : {-1, 1}) {
        double x = s * 1.96;
        block(x, 1.9, 2.2, .51, 4, .48, 0xb19068, .8);
        for (double y : {.16, .5, 2.89, 3.13})
            block(x, y, 2.2, .65, .16, .61, 0xd1ae70);
        block(x, 2.4, 1.88, .5, 2, .04, dye);
        block(x, 1.46, 1.84, .5, .06, .04, 0xffcf6e);
        block(x, 1.89, 1.83, .13, .43, .04, 0xffcf6e);
        block(x, 1.91, 1.82, .31, .1, .04, 0xffcf6e);
        for (int i = 0; i < 3; i++) {
            double h = .83 + .24 * i, f = .04 * sin(t * 9 + i + s);
            block(x - s * .14 * i, h / 2, 1.13, .052, h, .05, 0xe6b76b);
            block(x - s * .14 * i, h + .09, 1.13, .092, .17 + f, .1, 0xffda73, .17, f);
        }
    }
    auto actor = [&](double x, int s, int id, C coat) {
        double speaking = max(0., s * sin(t * 2.7)), nod = .032 * sin(4 * t + id) + .043 * speaking;
        C skin = id % 3 == 0 ? 0xc58559 : id % 3 == 1 ? 0xe1ad82 : 0x9b6343;
        C hair = id % 3 == 1 ? 0x68351b : id % 3 == 2 ? 0x362b25 : 0x4c3226;
        for (int j : {-1, 1}) {
            double z = j * .145;
            block(x, .25, z, .174, .50, .17, 0x44332f);
            block(x + s * .045, .015, z, .28, .13, .20, 0x372825);
            double f = j < 0 ? speaking : 0;
            double elbow = x + s * .14, hand = x + s * (.29 + f * .23);
            bone(x, 1.14 + nod, z * 2, elbow, .88 + nod, .109, coat);
            bone(elbow, .88 + nod, z * 2, hand, .93 + f * .32, .076, tint(coat, 1.25));
            block(hand, .90 + f * .32, z * 2, .15, .13, .14, skin, 1., s * .28);
        }
        block(x, .48, 0, .54, .8 + nod, .57, coat, .77);
        block(x, .51, 0, .555, .043, .58, 0xf6b851);
        block(x, .78, 0, .51, .096, .545, 0x48271a);
        block(x + s * .256, .79, -.08, .055, .07, .124, 0xe6b559);
        block(x - s * .22, .44, 0, .135, .82 + nod, .65, tint(coat, .6), .84, -s * .21);
        block(x, 1.22 + nod, 0, .48, .07, .52, 0xd8ae6d);
        double h = 1.30 + nod;
        block(x, h, 0, .378, .42, .394, skin, .94);
        block(x - s * .16, h + .045, 0, .145, .42, .441, hair);
        block(x + s * .19, h + .14, 0, .092, .09, .078, skin, .84);
        block(x, h + .332, 0, .465, .143, .456, hair, .81);
        block(x + s * .168, h + .215, -.112, .065, .037, .081, 0x211c1a);
        block(x + s * .179, h + .072, -.035, .037, .017 + .034 * speaking * abs(sin(t * 13)), .127,
              0x7a3a29);
        block(x - s * .015, h + .117, -.201, .077, .109, .057, skin);
        if (id % 2 == 0)
            block(x + s * .095, h - .032, 0, .239, .088, .337, hair);
        if (s > 0) {
            block(x, h + .386, 0, .48, .088, .47, 0xe9aa40);
            for (double n : {-.2, 0., .2})
                block(x + n, h + .47, -.201, .08, .105, .068, 0xfed983, .36);
        }
    };
    actor(-.73, 1, 7, 0x284767);
    actor(.77, -1, speaker, dye);
    endBoard();
}
