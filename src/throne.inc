void greatHall(const Campaign& g, const World& w, int realm, int selected, int entry, double t,
               double orbit, SDL_Rect area, int venue=-1) {
    using namespace blood;
    palette(w);
    const Entry* e = entry >= 0 ? &g.bloodline.book.at(entry) : nullptr;
    int leader = g.line.throne[realm], guest = e ? e->who : selected;
    int rite = e ? e->kind : -1;
    if (e) {
        leader = e->sovereign;
        if (leader == guest && (rite == Funeral || rite == Wedding))
            leader = -1;
    }
    C silk = rite == Funeral ? 0x34304b : rite == Wedding ? 0x557973 : 0x9b2e3e;
    C banner = w.states[realm].color, stone = 0x938577, oak = 0x583327, brass = 0xe6a854;
    if(venue>=0){silk=array<C,7>{0x216558,0x87293b,0x244a86,0x56527c,0x9f4d24,0x36434a,0x84334a}[venue];banner=silk;}
    auto saved = array<double, 8>{focusX, focusZ, focusHeight, dist, cs, sn, up, forward};
    focusX = 0;
    focusZ = 2;
    focusHeight = 2.8;
    dist = 15.8;
    cs = cos(orbit);
    sn = sin(orbit);
    up = .225;
    forward = sqrt(1 - up * up);
    fill(depth.begin(), depth.end(), 0);
    fill(pixels.begin(), pixels.end(), 0x251d25);
    lamps.clear();
    sunlight = .28;
    for (int col = -6; col <= 6; col++)
        for (int row = -6; row < 8; row++) {
            double x = col * 1.63, z = row * 1.63;
            block(x, -.2, z, 1.617, .2, 1.617, (row + col) % 2 ? 0x7f6a58 : 0x655449);
        }
    block(0, .01, 0, 4, .03, 18, silk);
    for (int k : {-1, 1}) {
        block(k * 1.82, .05, 0, .074, .02, 18, brass);
        block(k * 1.62, .05, 0, .032, .02, 18, brass);
    }
    for (int j = 0; j < 3; j++) {
        block(0, j * .31, 6 + j * .4, 9 - j * .86, .31, 5 - j * .8, stone);
        block(0, .03 + j * .31, 3.47 + j * .8, 3.9, .314, .11, silk);
        block(0, .31 + j * .31, 3.9 + j * .8, 3.92, .025, .78, silk);
    }
    block(0, 0, 10, 26, 17, .42, 0x453944);
    for (int j = -6; j <= 6; j++) {
        double x = 1.84 * j;
        block(x, 0, 9.71, 1.77, 14, .2, 0x675359);
        if (j % 2) {
            block(x, 3.3, 9.53, 1.34, 6.6, .24, 0x261d2a);
            block(x, 3.45, 9.36, 1.12, 5.75, .12, 0xffcb81);
            block(x, 9.15, 9.36, 1.12, 1.17, .12, 0xffce88, .08);
            for (int k = 0; k < 6; k++)
                block(x, 4.2 + k * .93, 9.24, 1.17, .055, .11, oak);
            block(x, 3.38, 9.24, .058, 6.42, .13, oak);
            glow(x, 6.7, 9.18, 3, .54);
        }
    }
    for (int k : {-1, 1}) {
        block(k * 8.15, 0, 1, .41, 13, 22, 0x523e39);
        for (int j = 0; j < 4; j++) {
            double z = 7.65 - 4.9 * j, x = k * 6.66;
            drum(x, .1, z, .91, .85, .58, stone);
            drum(x, .66, z, .56, .47, 8.35, 0xa88e75);
            for (double h : {.72, 1.05, 6.86, 7.37})
                drum(x, h, z, .69, .69, .16, brass);
            for (int q = 0; q < 7; q++)
                block(x - k * q * .25, 7.8 + q * .48, z, 1.72, .51, 1.47, 0x715649, .94, -k * .24);
            torch(x - k * .83, z - .34, t, .74);
        }
    }
    for (int k : {-1, 0, 1}) {
        double x = k * 4.05;
        block(x, 2.1, 8.94, 2.26, 7, .13, banner);
        block(x, 1.1, 8.92, .13, 1.05, .11, banner, 17);
        for (int d : {-1, 1})
            block(x + d * 1.04, 2.11, 8.83, .08, 6.97, .11, brass);
        block(x, 5.89, 8.79, .27, 2.47, .15, 0xffdb8e);
        for (int q = -3; q <= 3; q++)
            block(x, 7.02 + q * .23, 8.69, 1.46 - .36 * abs(q), .24, .08, brass);
        block(x, 7.06, 8.57, .51, .5, .1, silk);
    }
    block(0, .93, 6.32, 2.52, 1.04, 1.85, oak);
    block(0, 1.53, 7.07, 2.55, 3.53, .39, oak);
    block(0, 1.96, 6.82, 2.14, 2.91, .15, silk);
    for (int k : {-1, 1}) {
        for (int j = 0; j < 3; j++)
            block(k * (1.34 - .18 * j), 1, 6.88, .14, 4.26 + j * .24, .44, brass, .55);
        block(k * 1.05, 1.5, 6.09, .31, 1.05, 2, brass);
        torch(2.87 * k, 5.61, t, .96);
    }
    auto actor = [&](int i, double x, double y, double z, double size, bool crowned, double turn) {
        if (i < 0 || i >= int(g.court.size()))
            return;
        int years = e ? max(0, (e->day - g.court[i].born) / 365) : g.age(w, i);
        if (years < 16)
            size *= .72;
        C base = courtColors[g.court[i].realm];
        C c = crowned ? 0x84334a : g.court[i].house % 2 ? 0x365364 : base;
        double breath = .024 * sin(2.7 * t + i);
        block(x, y, z, 1.34 * size, 1.62 * size, 1.03 * size, c, .59);
        block(x, y + .13 * size, z, 1.31 * size, .08 * size, 1.026 * size, brass);
        block(x, y + 1.55 * size, z, 1.08 * size, .69 * size, .79 * size, c, 1.21);
        block(x, y + 1.47 * size, z, 1.04 * size, .115 * size, .99 * size, brass);
        block(x, y + 1.87 * size, z - .452 * size, .135 * size, .58 * size, .11 * size, brass);
        block(x, y + 2.01 * size, z - .54 * size, .18 * size, .18 * size, .075 * size,
              crowned ? 0x38afa9 : base);
        for (int k : {-1, 1}) {
            block(x + k * .5 * size, y + 1.87 * size, z, .37 * size, .26 * size, .86 * size,
                  crowned ? brass : base, .83);
            double bow = .25 * sin(t * 1.4 + i + k);
            bone(x + k * .54 * size, y + 2.01 * size, z - .15 * size, x + k * (.74 + bow) * size,
                 y + (1.27 + bow) * size, .18 * size, c);
            block(x + k * (.74 + bow) * size, y + (1.17 + bow) * size, z - .22 * size, .27 * size,
                  .28 * size, .28 * size, 0xeba970);
        }
        bust(g, i, years, crowned, turn + .07 * sin(t + i), x, y + (2.66 + breath) * size, z,
             .53 * size, false);
    };
    actor(leader, 0, .96, 5.96, 1.05, true, .05);
    int pos = 0;
    for (int j = 0; j < int(g.court.size()) && pos < 6; j++) {
        if (j == leader || j == guest || (rite == Wedding && j == e->other) ||
            (!g.living(j) && (!e || g.line.people[j].died <= e->day)) || g.court[j].realm != realm)
            continue;
        if (e && g.court[j].born > e->day)
            continue;
        int k = pos % 2 ? 1 : -1;
        double z = 2.95 - 2.41 * (pos / 2);
        actor(j, k * ((rite == Banquet ? 4.95 : 3.74) + .24 * (pos / 2)), .04, z, .83, false,
              -k * .64);
        pos++;
    }
    if (rite == Banquet) {
        for (int k : {-1, 1}) {
            block(k * 3.46, .06, -1, 1.12, 1.03, 7.6, oak);
            block(k * 3.46, 1.1, -1, 1.76, .17, 7.9, 0xc99459);
            for (int j = -3; j < 3; j++) {
                drum(k * 3.58, 1.29, j * 1.24, .38, .41, .09, 0xffe6c1);
                block(k * 3.58, 1.39, j * 1.24, .46, .31, .52, 0xc06628, .57);
                drum(k * 2.99, 1.29, j * 1.24, .09, .16, .4, brass);
            }
        }
    } else if (rite == Funeral) {
        block(0, .1, .56, 1.9, .73, 3.75, oak);
        block(0, .83, .56, 2.03, .22, 3.92, brass, .87);
        block(0, 1.05, .56, 1.67, .04, 3.6, 0x372645);
        for (int k : {-1, 1})
            torch(k * 1.51, -.84, t);
    } else if (rite == Wedding) {
        actor(guest, -.78, .07, .53, .9, false, .59);
        actor(e->other, .78, .07, .53, .9, false, -.59);
        for (int j = 0; j < 48; j++)
            block(2.6 * sin(j * 12.23 + t * .7), 6 - fmod(t * 1.4 + j * .73, 5.9),
                  2.3 * cos(j * 2.71), .115, .067, .083, j % 2 ? 0xffdb9c : 0xff9f9b);
    } else if (guest != leader && g.living(guest))
        actor(guest, 0, .09, .71, .97, false, .28);
    else if (rite == Crown) {
        for (int k : {-1, 1})
            torch(k * 1.53, 1.21, t);
        for (int j = 0; j < 30; j++)
            block(2.36 * sin(j * 8.66 + t), 5 - fmod(t + j * .45, 4.8), 3 * cos(j * .81), .071, .11,
                  .06, 0xffce59);
    }
    for (int k : {-1, 1})
        torch(k * 5.49, 2.28, t);
    if(venue>=0)fittings(venue,silk,brass,oak,t);
    illuminate();
    SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
    SDL_RenderCopy(r, tex, nullptr, &area);
    focusX = saved[0];
    focusZ = saved[1];
    focusHeight = saved[2];
    dist = saved[3];
    cs = saved[4];
    sn = saved[5];
    up = saved[6];
    forward = saved[7];
}
