void cart(double x, double z, double clock, int good) {
    const C goods[] = {0xe9b657, 0x96603b, 0x959a98};
    const C oak = 0x663e2c;
    for (int k : {-1, 1}) {
        block(x + .84, .64, z + k * .46, 3.8, .12, .09, oak);
        block(x, .92, z + k * .65, 2.1, .41, .09, 0x9b6949);
        for (double axle : {-.68, .68}) {
            double side = z + k * .76;
            block(x + axle, .51, side, .18, .18, .23, oak);
            for (int j = 0; j < 12; j++) {
                double a = j * .523599 - clock;
                block(x + axle + cos(a) * .38, .51 + sin(a) * .38, side, .2, .2, .12, 0x452e26);
                if (j % 3 == 0)
                    bone(x + axle, .51, side, x + axle + cos(a) * .36, .51 + sin(a) * .36, .043,
                         0xbf8953);
            }
        }
    }
    block(x, .66, z, 2.18, .27, 1.35, 0x98603b);
    for (int j = -1; j < 2; j++)
        block(x + j * .56, .88, z, .54, .69, 1.08, goods[good], .8);
    block(x + .81, 1.11, z, .41, .56, .45, 0x4c7280);
    block(x + .81, 1.65, z, .32, .32, .32, 0xdaaa76);
    block(x + .81, 1.94, z, .52, .11, .52, 0xbd8b48);
    double hx = x + 2.32;
    for (int a : {-1, 1})
        for (int b : {-1, 1}) {
            double leg = hx + a * .54, step = sin(clock * 1.6 + a * 2 + b * 1.7);
            bone(leg, 1, z + b * .21, leg + .21 * step, .53, .095, 0x72432d);
            bone(leg + .21 * step, .53, z + b * .21, leg + .35 * step, .11 + .14 * max(0., step),
                 .081, 0x462e23);
        }
    block(hx, .85, z, 1.61, .71, .75, 0x80462c);
    block(hx + .57, 1.3, z, .52, .81, .45, 0x805032, .68, .26);
    block(hx + .97, 1.85, z, .69, .38, .44, 0x915036);
    block(hx - .26, .83, z, .14, .77, .84, 0x3e2d27);
}
void streets(const street::Scene& life, double time, C flag, int id, const Town& t) {
    using namespace street;
    bool open = marketOpen(life.hour) && !life.revolt;
    for (int i = 0; i < life.stalls; i++) {
        double x = i % 2 ? 3.92 : -3.92, z = i < 2 ? -2.41 : 3.05;
        C dye = i % 2 ? 0xa73b2b : i ? 0x307b6b : flag;
        for (int j : {-1, 1})
            block(x + j * 1.18, 0, z, .11, 2.2, .15, 0x65402d);
        block(x, 0, z, 2.57, .79, 1.11, 0x865635);
        for (int k = 0; k < 8; k++) {
            block(x - 1.26 + k * .36, 2.05, z, .364, .24, open ? 1.86 : .53,
                  k % 2 ? dye : 0xffe6bc);
            if (open && (!life.shortage || i != 0) && k < t.stock[i % 3] / 3)
                for (int q : {-1, 1})
                    block(x - 1.09 + k * .31, .81, z + q * .17, .29, .26, .31,
                          i == 2  ? 0xa6abad
                          : k % 3 ? 0xffb746
                                  : 0x91aa43,
                          .7);
        }
        if (!open)
            block(x, .8, z, 2.62, .25, 1.24, 0x6a4836);
    }
    for (int k : {-1, 1}) {
        torch(2.57 * k, -3.39, time);
        torch(2.57 * k, 5.23, time);
        torch(9 + 2.15 * k, 3.18, time);
        torch(k * 10, 1.84, time);
    }
    if (life.shortage && !life.revolt) {
        for (int k = 0; k < 4; k++) {
            block(-5.3 - k * .73, .06, -1.47, .38, .77, .41, 0x855742);
            block(-5.3 - k * .73, .84, -1.47, .33, .32, .31, 0xc18a6b);
        }
    }
    if (life.revolt) {
        for (int i = -4; i <= 4; i++)
            block(i * .68, .03, -5, .64, 1.4 + .22 * (i % 2), .73, 0x754229, 1, .28);
        for (int i : {-1, 1}) {
            torch(i * 2, -5, time, 1);
            block(i * 2, 2.05, -5, 1.5, .87, .09, 0xd53527);
        }
    }
    if (open && (life.cargo >= 0 || life.hour < 9 || life.hour >= 16)) {
        double x = -25 + fmod((life.hour - 7) * 10 + id, 51.);
        cart(x, -.1, x / .39, life.cargo < 0 ? 0 : life.cargo);
    }
    int n = 0;
    for (auto person : residents(life, id)) {
        auto [x, z, job, walk] = person;
        if (job == Vendor && life.revolt)
            continue;
        double stride = walk ? .21 * sin(life.hour * 32 + n) : .02;
        double sway = .042 * abs(sin(life.hour * 32 + n));
        ++n;
        bool guard = job == Guard;
        C coat = guard           ? flag
                 : life.revolt   ? 0xb83124
                 : job == Smith  ? 0x514b44
                 : job == Vendor ? 0xba6935
                 : job == Grower ? 0x59744b
                                 : 0x347284;
        C head = guard ? 0x969da0 : job == Grower ? 0xe1b861 : job == Vendor ? 0xb82d22 : 0x513121;
        for (int k : {-1, 1}) {
            bone(x, .53, z + k * .105, x + k * stride, .13, .087, 0x493734);
            bone(x, .86 + sway, z + k * .25, x - k * stride, .57 + sway, .07, coat);
        }
        block(x, .41 + sway, z, .45, .58, .44, coat, .83);
        block(x, .59 + sway, z, .46, .085, .45, 0x563624);
        block(x, .99 + sway, z, .32, .34, .31, 0xecaf76);
        block(x, 1.29 + sway, z, job == Grower ? .65 : .42, .12, job == Grower ? .65 : .42, head);
        block(x, 1.39 + sway, z, .34, .18, .34, head, .56);
        if (guard) {
            block(x + .36, 0, z, .06, 2, .06, 0x5e3b2b);
            block(x + .36, 2, z, .17, .35, .17, 0xcacdd1, .1);
            block(x - .29, .54, z, .14, .62, .47, flag);
            if (life.hour < 6 || life.hour >= 19)
                glow(x + .36, 1.92, z, 1.09);
        } else if (job == Porter)
            block(x + .29, .57, z, .46, .44, .63, 0x92613e);
    }
}
