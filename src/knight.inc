void knight(double x, double z, int s, int side, int type, double clock, int k, C cloth,
            double march, double swing, bool siege) {
    double t = clock * 9 + k * .67, step = sin(t);
    double bob = .045 * abs(step), stride = step * (march > .01 ? .23 : .07);
    block(x + .18, .012, z + .09, .98, .014, .61, 0x605e40);

    bool mounted = type == 3 || (type == 4 && side <= 1),
         bow = type == 2 || (type == 4 && (side == 1 || side == 5));
    C trim[] = {0xffd468, 0xf6d598, 0xf2f0db, 0x563027, 0xffdb51, 0xd4e0ea};
    C helm[] = {0xb9c2ca, 0x844b30, 0x82919e, 0x65342b, 0xf2bc59, 0x65727a};
    double lift = mounted ? .68 : 0;
    if (type == 4 || mounted) {
        double flow = .1 * sin(t * .4);
        block(x - s * .32, .8 + lift + bob, z, .13, .61, .55, tint(cloth, .68), .85,
              s * (.14 + flow));
        block(x - s * (.4 + flow), .47 + lift + bob, z, .17, .4, .59, tint(cloth, .81), .9,
              s * (.16 + flow));
    }
    if (mounted) {
        x -= s * .16;

        C horse = k % 3 ? 0x70442c : 0xb18a61;
        block(x, .72 + bob, z, 1.42, .61, .57, horse, .9);
        block(x, 1.2 + bob, z, .75, .19, .68, cloth);
        block(x + s * .62, 1.04 + bob, z, .45, .72, .44, horse, .71, s * .26);
        block(x + s * .96, 1.52 + bob, z, .61, .37, .36, horse, .86);
        block(x + s * 1.14, 1.47 + bob, z, .12, .43, .39, 0x352421);
        block(x - s * .68, .56, z, .14, .56, .14, 0x32221b, 1, s * .19);
        for (int j : {-1, 1})
            for (int l : {-1, 1}) {
                double phase = t + j * 1.55 + l * 1.43;
                double gait = sin(phase) * (march > .01 ? .39 : .09);
                double hoof = .08 + max(0., cos(phase)) * (march > .01 ? .28 : .06);
                double hip = x + j * .49, knee = hip + .52 * gait + s * (.09 + .28 * hoof);
                bone(hip, .91 + bob, z + l * .18, knee, .47 + hoof * .44, .088, horse);
                bone(knee, .47 + hoof * .44, z + l * .18, hip + gait, hoof, .062, horse);
                block(hip + gait, hoof - .079, z + l * .18, .21, .115, .16, 0x382820);
            }
    }
    for (int j : {-1, 1}) {
        double lz = z + j * (mounted ? .34 : .139);
        double rise = mounted ? .21 : lift + .08 + (march > .01 ? .15 : .04) * max(0., j * cos(t));
        double footX = x + (mounted ? 0 : j * stride);
        double knee = x + s * (mounted ? .24 : .098 + rise * .36) + j * .46 * stride;
        bone(x, .65 + bob + lift, lz, knee, .31 + lift + rise * .46, .103, 0x544235);
        bone(knee, .31 + lift + rise * .46, lz, footX, rise + lift, .082, 0x3e3029);
        block(footX + s * .048, rise + lift - .08, lz, .254, .13, .18, 0x352620);
    }
    C tunic = type == 0 ? 0x947652 : type == 4 ? tint(cloth, 1.3) : cloth;
    block(x, .53 + bob + lift, z, .54, .73, .61, tunic, .83);
    block(x, .76 + bob + lift, z, .57, .10, .62, type == 4 ? trim[side] : 0x553321);
    block(x, 1.23 + bob + lift, z, .43, .32, .4, 0xc59069);
    block(x, 1.42 + bob + lift, z, .52, .27, .5, type == 0 ? 0x603824 : helm[side],
          side == 1 ? .09 : .74);
    if (type != 0) {
        if (side == 0 || side == 4)
            block(x, 1.65 + bob + lift, z, .36, .25, .11, side == 0 ? cloth : trim[side], .44,
                  -s * .2);
        if (side == 2 || side == 5)
            block(x, 1.16 + bob + lift, z, .63, .18, .72, side == 2 ? 0x78583c : 0x879aab);
        if (side == 3 || side == 1)
            block(x, 1.45 + bob + lift, z, .67, .085, .65, trim[side]);
        block(x + s * .22, 1.28 + bob + lift, z, .075, .15, .41, 0x333943);
    }
    double draw = bow ? max(0., sin(clock * 3.518 + k * .09)) : 0;
    double handX = x + s * (bow ? .48 - draw * .49 : .25 + swing * .29);
    double handY = lift + bob + 1.08 + (bow ? .07 : .18 * swing);
    double elbow = x + s * (.09 - .15 * draw);
    bone(x, 1.13 + lift + bob, z + s * .34, elbow, .89 + lift, .117, tunic);
    bone(elbow, .89 + lift, z + s * .34, handX, handY, .093, tunic);
    block(handX, handY - .08, z + s * .34, .16, .17, .16, 0xc58e65);
    if (bow) {
        double bx = x + s * .54, by = 1.08 + lift + bob;
        if (side == 5) {
            block(bx, by, z, .86, .12, .12, 0x623b22);
            block(bx + s * .22, by, z, .10, .095, .81, 0xd2c7af);
        } else {
            for (int l : {-1, 1})
                block(bx + (l < 0 ? 0 : s * .22), by + (l < 0 ? -.63 : 0), z, .072, .63, .066,
                      0xd49d59, 1, -s * l * .22);
            for (int arm : {-1, 1})
                bone(bx, by + arm * .63, z, bx - s * draw * .5, by, .018, 0xefdfbc);
        }
        block(bx + s * (.43 - .5 * draw), by, z, .88, .036, .036, 0xeccba3);
    } else if (type) {
        double shield = side == 3 ? 1.13 : side == 5 ? .92 : .74;
        double sx = x + s * .31, sy = .55 + bob + lift, sz = z - s * .31;
        block(sx, sy, sz, .14, shield, .55, side == 2 ? 0x6a4633 : cloth, side == 0 ? 1.36 : 1);
        block(sx + s * .08, sy + .14, sz, .06, shield - .23, .095, trim[side]);
        block(sx + s * .08, sy + shield * .54, sz, .06, .085, .5, trim[side]);
        if (side == 2)
            block(sx + s * .12, sy + .27, sz, .13, .24, .24, 0xb5c4c6);
    }
    if (!bow) {
        double rotation = march > .01 || siege ? .23 + step * .086 : .46 + swing * 1.14;
        double range = side == 2 || type == 0 ? .93 : 1.41;
        double dx = s * sin(rotation), dy = cos(rotation);
        double tipX = handX + dx * range, tipY = handY + dy * range;
        bone(handX - dx * .29, handY - dy * .29, z + s * .34, tipX, tipY, .042, 0x623720);
        bone(tipX, tipY, z + s * .34, tipX + .26 * dx, tipY + .26 * dy,
             type == 0 || side == 2 ? .128 : .069, 0xe5e5dc);
    }

    if (type == 4) {
        block(x, 1.14 + lift + bob, z, .58, .13, .75, 0xe6b656, .8);
        block(x, 1.67 + lift + bob, z, .12, .33, .13, cloth, .52, -s * .2);
    }
}
