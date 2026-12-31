void roam(const Campaign& g, const World& w, double time, double hour, double zoom) {
    const auto& h = g.road;
    auto& m = h.body;
    int i = h.place;
    bool indoor = h.room >= 0, arena = h.trial > 0;
    int rank = g.civic[i].rank;
    int era = g.atlas.nation[g.player].era;
    modelY = 0;
    blueprint = false;
    lamps.clear();
    sunlight = indoor ? .67 : street::daylight(hour);
    focusX = m.x;
    focusZ = m.z;
    focusHeight = 1.38 + .51 * m.horse + m.y * .45;
    cs = cos(m.yaw);
    sn = sin(m.yaw);
    up = arena ? .26 : indoor ? .24 : .19;
    forward = sqrt(1 - up * up);
    dist = (indoor ? 5.4 : 6.25) * zoom + (m.horse ? 1.64 : 0);
    C sky = tint(0x9dd8fa, .29 + .69 * sunlight);
    if (oceanGL.available)
        box(0, 0, W, H, sky);
    bool gl = oceanGL.start(r,sky);
    if (!gl) {
        fill(depth.begin(), depth.end(), 0);
        for (int y = 0; y < height; y++)
            fill_n(pixels.begin() + y * width, width,
                   indoor ? 0x50362c : tint(0x8bc4e0, .91 + y * .0018));
    }
    C cloth = w.states[g.player].color;
    auto climate = g.climate(w, i);
    bool snow = climate.snow > 40;
    const C oak = 0x663922, brass = 0xeaba61, wood = 0x98603b;
    auto shade = [&](double x, double z, double ww, double dd, double ht) {
        if (indoor || sunlight < .3)
            return;
        double dx = ht * .8 * cos(hour * .22), dz = ht * .33;
        quad3({x - ww, .017, z - dd}, {x + ww, .017, z - dd}, {x + ww + dx, .017, z + dd + dz},
              {x - ww + dx, .017, z + dd + dz}, snow ? 0x8c939a : 0x88755a);
    };
    int radius = indoor ? 4 : arena ? 7 : 14;
    for (int a = -radius; a < radius; a++)
        for (int b = -radius; b < radius; b++) {
            double x = a * 2, z = b * 2;
            C ground = indoor                                  ? 0x986044
                       : arena                                 ? 0xc99a62
                       : snow                                  ? 0xe1e7e9
                       : abs(x + 1) < 4 || abs(b + 1) % 5 == 0 ? 0xc3a479
                                                               : 0x83a35e;
            ground = tint(ground, 1. + .04 * sin(73 * a + 19 * b));
            quad3({x, 0, z}, {x + 2, 0, z}, {x + 2, 0, z + 2}, {x, 0, z + 2}, ground);
        }
    if (!indoor) {
        for (int j = 0; j < 52; j++) {
            double a = 6.283 * j / 52, x = 36 * sin(a), z = 36 * cos(a);
            block(x, -.1, z, 11, 7 + 5 * abs(cos(j * 1.38)), 12, j % 2 ? 0x74939b : 0x83989d, .035);
            for (double d : {.64, .75}) {
                double k = 2 + cos(j * 3.);
                block(x * d, 0, z * d, .51, 2, .51, oak);
                block(x * d, 1, z * d, 2 + k, 3 + k, 2 + k, snow ? 0xb7cdd0 : 0x37644d, .06);
            }
        }
        // A stockade and gate frame the end of the main street.
        double edge = arena ? 10 : 21;
        for (int side : {-1, 1}) {
            bool behind = side * cs < 0 && side * (m.z - cs * dist) > edge - 2.5;
            for (int j = -int(edge); j <= edge; j++) {
                if (!behind && (abs(j) > 2 || arena)) {
                    block(j, 0, edge * side, .97, arena ? 1.44 : 3.1, .4, wood);
                    block(j, arena ? 1.44 : 3.1, edge * side, .96, .58, .48, oak, .04);
                }
                block(edge * side, 0, j, .38, arena ? 1.3 : 2.9, 1, wood);
            }
            if (behind)
                continue;
            if (!arena) {
                for (int d : {-1, 1}) {
                    block(4 * d, 0, 21 * side, 3.8, 7.1, 4, 0xbca992);
                    block(4 * d, 7.1, 21 * side, 4.7, 3.9, 4.7, 0x354c61, .06);
                    for (int j = 0; j < 3; j++)
                        block(4 * d + j - 1, 5, 18.97 * side, .37, 1.3, .15, 0x423629);
                }
                block(0, 4.7, 21 * side, 5, 1.73, 2, oak);
                relicAt(colours, 0, 3.4, 19.5 * side, 2., time, 1.);
            } else {
                for (int k = -3; k <= 3; k++) {
                    block(k * 3, 0, 9.82 * side, .13, 4.3, .13, oak);
                    block(k * 3 + .68, 3.4, 9.82 * side, 1.42, .84, .16, k % 2 ? cloth : brass);
                }
                relicAt(colours, 0, 1.42, 9.45 * side, 2, time, 1);
            }
        }
    }
    if (!indoor && !arena) {
        const C roofs[] = {0x924431, 0x2d6368, 0x4c5d6e, 0xb95a37, 0x4b7f96, 0x574b5d};
        int culture = g.church.places[i].culture;
        if (g.atlas.city[i].road)
            for (int j = -18; j <= 18; j++)
                block(0, .012, j, 6, .02, .94, j % 2 ? 0xa49b8b : 0xafaa98);
        if (era >= 1)
            for (int k : {-1, 1})
                for (int z = -12; z <= 12; z += 8) {
                    block(3 * k, 0, z, .14, 3, .14, oak);
                    block(3 * k, 2.7, z, .51, .51, .51, 0xffcb70);
                    if (era == 3)
                        block(3 * k, 3.2, z, .79, .54, .79, 0x446366, .04);
                }
        for (auto house : quest::district(g.key + i, rank)) {
            auto [x, z, width, depth_, kind] = house;
            int k = x < 0 ? -1 : 1;
            double front = x - k * width * .5,
                   height_ = 2.85 + .45 * era + .26 * g.urban(w, i) + rank * .8 + (kind % 2) * .62;
            // Cut away any building between the camera and hero.
            bool cut = false;
            for (int q = 1; q <= 10; q++)
                if (abs(m.x - sn * dist * q * .1 - x) < width * .5 + .15 &&
                    abs(m.z - cs * dist * q * .1 - z) < depth_ * .5 + .15)
                    cut = true;
            if (cut)
                continue;
            C pigment = era >= 2    ? 0xc2b7a4
                        : kind == 1 ? 0xb6a08b
                        : kind == 3 ? 0xddb879
                                    : 0xe9ce99;
            shade(x, z, width * .51, depth_ * .51, height_);
            block(x, 0, z, width, height_, depth_, pigment);
            block(x, 0, z, width + .17, .52, depth_ + .15, 0x83796b);
            block(x, height_, z, width + .85, 2.13, depth_ + .91, snow ? 0xd4e3df : roofs[culture],
                  .32);
            block(x + k, height_ + .9, z + .97, .62, 2.34, .66, 0x846557);
            for (double y : {2.68, height_ - .14})
                block(x, y, z, width + .26, .21, depth_ + .27, oak);
            for (int l = -3; l <= 3; l++) {
                if (l % 2) {
                    block(front, 0, z + l, .23, height_, .19, oak);
                    block(x - k * .48 * l, 0, z - depth_ * .5, .16, height_, .17, oak);
                } else if (l) {
                    for (int j = 0; j <= (height_ >= 4.5); j++) {
                        block(front - .09 * k, 1.05 + 2.25 * j, z + l, .2, 1.16, 1.21, oak);
                        block(front - .19 * k, 1.16 + 2.25 * j, z + l, .13, .93, 1.,
                              sunlight < .67 ? 0xffba57 : 0x5c8795);
                        block(front - .28 * k, 1.18 + 2.25 * j, z + l, .1, .97, .11, oak);
                    }
                }
            }
            block(front - .11 * k, 0, z, .22, 2.47, 1.58, oak);
            block(front - .24 * k, 0, z, .14, 2.22, 1.26, kind == 0 ? 0x794329 : 0x365660);
            block(front - .33 * k, 1.06, z + .39, .13, .16, .17, brass);
            relicAt(lantern, front - .36 * k, 1.73, z - 1.11, .76, time, 1.07 + .1 * sin(time * 6));
            glow(front - .44 * k, 2, z - 1.11, 2.7, .8);
            if (kind < 6) {
                for (int j = -4; j <= 4; j++)
                    block(front - .76 * k, 2.46 + .03 * cos(time + j), z + j * .58, 1.74, .19, .59,
                          j % 2       ? 0xffdea3
                          : kind == 1 ? 0x446772
                                      : cloth);
                block(front - .12 * k, 0, z - 2.67, .9, .72, .95, wood);
                block(front - .12 * k, .65, z - 2.67, .93, .12, .98, oak);
            }
        }
        for (int j = 0; j < 3; j++) {
            double z = -4 + 9 * j;
            if ((z - m.z) * cs < 0 && abs(z - m.z) < dist)
                continue;
            for (int k : {-1, 1})
                block(3.55 * k, 0, z, .12, 4.4, .15, oak);
            bone(-3.55, 4.34, z, 3.55, 4.34, .032, oak);
            for (int k = -5; k <= 5; k++)
                block(k * .63, 3.6 + .1 * cos(k + 2 * time), z, .54, .75, .07,
                      k % 2 ? cloth : brass, 1.08);
        }
        for (auto n : quest::walkers(i, rank, hour)) {
            auto q = project({n.x, 1, n.z});
            if (q.z < 0 || q.z > .32 || abs(q.x - 480) > 680)
                continue;
            quest::Body npc;
            npc.x = n.x;
            npc.z = n.z;
            npc.pace = 1.9;
            npc.cycle = time * 2 + n.id;
            npc.yaw = n.id % 2 ? 2.97 : .16;
            C colors[] = {0x385676, 0x8b5644, 0x508079, 0xac8335, 0x772e41};
            avatar(npc, 0, colors[n.id % 5], n.id % 5 == 0 ? 2 : -1, n.id % 5 == 0 ? 128 : 0, time,
                   hour, true);
        }
    } else if (indoor) {
        for (int k : {-1, 1}) {
            if ((m.x - sn * dist) * k < 5)
                block(5.1 * k, 0, 0, .26, 6, 12, 0xd3a678);
            if ((m.z - cs * dist) * k < 5.4)
                block(0, 0, 5.61 * k, 10.52, 6, .22, 0xc79962);
            for (int j = -2; j <= 2; j++) {
                block(4.87 * k, 0, j * 2.5, .28, 5.3, .25, oak);
                if ((m.z - cs * dist) * k < 5.4)
                    block(j * 2.4, 0, k * 5.4, .34, 5.3, .25, oak);
                block(0, 4.76, j * 2.5, 10, .37, .31, oak);
            }
            if ((m.z - cs * dist) * k < 5.4)
                relicAt(colours, 0, 2.12, k * 5.24, 1.61, time, 1);
            for (int j = 0; j < 3; j++) {
                relicAt(lantern, k * 3.83, 1.75, 3 - j * 3, 1, time, 1. + .12 * sin(j + time * 5));
                glow(k * 3.83, 2, 3 - j * 3, 3, .8);
            }
        }
        block(0, 0, 3.58, 6., 1.02, 1.27, oak);
        block(0, 1.02, 3.58, 6.37, .11, 1.47, wood);
        for (int j = -4; j <= 4; j++) {
            if (h.room == 1)
                block(j * .6, 1.15, 3.48, .115, .09, 1.07, 0xc4d8db);
            else
                block(j * .59, 1.15, 3.5, .32, .28 + .26 * abs(sin(j)), .36,
                      h.room == 2   ? 0xdd8f38
                      : h.room == 3 ? brass
                                    : 0x83532e,
                      .63);
        }
        quest::Body host;
        host.z = 4.75;
        host.yaw = 3.14;
        if (h.room == 4)
            for (int k = 0; k < 8; k++) {
                block(-3.9, .45 + k * .32, 1, 1, .26, 2, k % 2 ? 0xa64129 : 0x26485a);
                block(2.8, .4 + k * .21, 3.2, 1.3, .19, 1, oak);
            }
        if (h.room == 5)
            for (int k : {-1, 1}) {
                block(3.5 * k, .37, .45, 1.58, .47, 3.82, 0xddd4bd);
                block(3.5 * k, .85, 1.82, 1.32, .24, .68, 0x8caaa0);
            }
        avatar(host, 0, cloth, -1, 0, time, 12, true);
        block(0, 0, -1.2, 3.21, .04, 7.1, cloth);
    }
    if (arena) {
        quest::Body rival;
        rival.x = h.foeX;
        rival.z = h.foeZ;
        rival.yaw = atan2(m.x - h.foeX, m.z - h.foeZ);
        rival.pace = 2;
        rival.swing=g.steel.wind-1;
        rival.horse = g.steel.elite && h.trial == 1;
        rival.block = rival.horse && (h.foeTime > .30 || hypot(m.x - h.foeX, m.z - h.foeZ) > 2.32);
        rival.cycle = time * 5;
        rival.cool = h.foeTime < .5 ? h.foeTime : 0;
        avatar(rival, 0, 0x254981, 1, rival.horse ? 192 : 128, time, hour, true);
    }
    avatar(m, 0, cloth, h.gear, h.worn, time, indoor ? 13 : hour);
    if (gl) {
        oceanGL.finish();
        if (sunlight < .95)
            box(0, 0, W, H, 0x15213c, int((1 - sunlight) * 144));
    } else {
        if (!indoor)
            atmosphere(climate, time, hour);
        else
            illuminate();
        SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
        SDL_RenderCopy(r, tex, nullptr, nullptr);
    }
    focusHeight = 0;
    dist = 36;
}
