bool occlusion21 = true;
int range21 = 1;
// Estimate the proximity of nearby silhouettes in view space at half resolution.
void shade21() {
    auto stripe=[this](int lo,int hi){
    for (int y = lo; y < hi; y += 2)
        for (int x = 8; x < width - 9; x += 2) {
            int i = x + y * width;
            float z = depth[i];
            if (z < .024f)
                continue;
            float amount = 0, inv = 1.f / (z * z);
            for (int d : {-7, 7, -7 * width, 7 * width, -3 * width + 3, 3 * width - 3,
                          3 * width + 3, -3 * width - 3}) {
                if (depth[i + d] <= z) continue;
                float delta = (depth[i + d] - z) * inv;
                if (delta > .025f && delta < .75f)
                    amount += min(1.f, delta * 12) * (1 - delta / .75f);
            }
            if (amount > .3)
                for (int j : {0, 1, width, width + 1})
                    pixels[i + j] = tint(pixels[i + j], 1. - amount * .047);
        }
};
    auto a=ashen::jobs().submit([stripe]{stripe(8,208);});
    auto b=ashen::jobs().submit([stripe]{stripe(208,408);});
    stripe(408,height-9);
    a.get(); b.get();
}
void valley21(const Campaign& g, const World& w, ashen::Travel& trip, double t, double zoom) {
    using namespace ashen;
    auto& q = g.trek;
    auto& m = trip.stream;
    auto& geo = m.map();
    auto sky = g.climate(w, trip.near);
    bool snow = sky.snow > 40;
    sunlight = street::daylight(q.clock);
    focusX = q.x;
    focusZ = q.z;
    focusHeight = trip.camY + 1.35;
    sn = sin(trip.cam);
    cs = cos(trip.cam);
    up = .205 + .018 * (zoom - 6);
    forward = sqrt(1 - up * up);
    dist = zoom;
    beginBoard(0x99bdd3);
    Point pos{q.x, q.z};
    double limit = 52 + range21 * 19;
    auto inView = [&](Point p, double margin) {
        double x = p.x - q.x, z = p.z - q.z;
        double d = x * sn + z * cs + dist;
        return d > -.6 - margin && d < limit + margin &&
               abs(x * cs - z * sn) < max(0., d) * .76 + margin;
    };
    auto shadow = [&](Point p, double h, double radius, double tall) {
        if (!detail || sunlight < .29)
            return;
        double a = cos(q.clock * .26) * tall * .82, b = .36 * tall;
        quad3({p.x - radius, h + .035, p.z - .4}, {p.x + radius, h + .035, p.z - .4},
              {p.x + a + radius, h + .034, p.z + b}, {p.x + a - radius, h + .034, p.z + b},
              0x505c42);
    };
    for (auto& [key, chunk] : m.visible) {
        double bx = key.first * 32., bz = key.second * 32.;
        if (!inView({bx + 16, bz + 16}, 34))
            continue;
        V grid[81];
        for (int i = 0; i < 81; i++)
            grid[i] = project({bx + 4 * (i % 9), chunk.land[i].y, bz + 4 * (i / 9)});
        for (int j = 0; j < 72; j++) {
            if (j % 9 == 8)
                continue;
            double x = bx + j % 9 * 4, z = bz + j / 9 * 4;
            if (!inView({x, z}, 9))
                continue;
            auto& s = chunk.land[j];
            bool wet = s.kind == Stream;
            C c = wet                      ? 0x387f92
                  : s.kind == Track        ? 0xb59769
                  : snow || s.kind == Snow ? 0xd9e1df
                  : s.kind == Grain        ? 0xb59a50
                  : s.kind == Rock         ? 0x807d72
                                           : 0x789354;
            double shade =
                clamp(1 + .06 * sin(x * 43 + z * 7) + .095 * (s.y - chunk.land[j + 1].y), .65, 1.3);
            if (wet) {
                c = tint(0x418695, .86 + .22 * min(1., distance(pos, {x, z}) / 30.));
                shade += .12 * sin(z * 1.12 + t * 1.6) + .08 * cos(t * 2 + x);
            }
            triangle(grid[j], grid[j + 1], grid[j + 10], tint(c, shade));
            triangle(grid[j], grid[j + 10], grid[j + 9], tint(c, shade * .972));
            if (wet && detail && distance(pos, {x, z}) < 24) {
                for (int l = 0; l < 5; l++) {
                    double sx = x + .61 * l + .3 * sin(t + z + l) + .4, sz = z + .62 * l + .55;
                    double h = m.height({sx, sz});
                    block(sx, h + .026, sz, .59, .017, .065, l % 2 ? 0x81b3b0 : 0x4a979f);
                }
            }
        }
        for (auto& o : chunk.props) {
            auto p = o.p;
            double x = p.x, z = p.z;
            if (!inView(p, 4))
                continue;
            double d = distance(pos, p), s = o.size;
            if ((d < 1.6 && o.kind != Grotto) || d > limit)
                continue;
            if (o.kind == Wheat && (d > 31 || !detail || snow)) continue;
            double h = m.height(p);
            if (o.kind == Wheat) {

                for (int i = -2; i < 3; i++)
                    block(x + i * .23, h, z + sin(i) * .27, .14, .56, .14, 0xe3bd5c, .48,
                          .12 * sin(t * 2 + x + i * .31));
            } else if (o.kind == Grotto) {
                for (int l : {-1, 1}) {
                    for (int j = -1; j < 2; j++)
                        block(x + l * 3.35, h - 1.6, z + j * 2, 3.36, 5.8 + .5 * cos(j + x), 2.3,
                              0x646263, .38);
                    for (int j = -2; j < 3; j++)
                        block(x + l * 1.59, h - .25, z + j * .6, .27, .87 + .4 * cos(j * 2.4), .28,
                              0x6bb2b4, .44, .17 * l);
                }
                if (d > 5) {
                    block(x, h + 3.46, z, 8, 2.2, 6.1, 0x89857b, .52);
                    block(x, h + 5.52, z, 5, 1.3, 4, 0x777367, .32);
                }
            } else if (o.kind == Boulder)
                block(x, h - .39, z, 1.3 * s, s * .82, 1.36 * s, 0x807f75, .61, .23);
            else {
                C leaf = snow ? 0xd4e7e4 : o.kind == Fir ? 0x306247 : 0x86a346;
                if (d < 32)
                    shadow(p, h, .47, 2.8 * s);
                if (d > 32 || !detail)
                    block(x, h - .2, z, 1.8 * s, 3.8 * s, 1.8 * s, leaf, .1);
                else if (o.kind == Fir)
                    pine19(x, h, z, 1.65 * s, t, leaf);
                else {
                    block(x, h - .4, z, .24, 2.5 * s, .24, 0xdac6a0, .67);
                    for (int i = -1; i <= 1; i++)
                        block(x + i * .54 * s, h + 1.48 * s, z + .2 * i, s * 1.39,
                              (i ? 1.5 : 2.2) * s, s * 1.48, tint(leaf, 1 + .11 * i), .57,
                              .14 * sin(t + x + i));
                }
            }
        }
    }
    for (int i = 0; i < 60; i++) {
        auto c = geo.towns[i];
        if (distance(pos, c) > limit + 30)
            continue;
        auto& land = w.lands[i];
        auto& lots = g.domain.towns[i].lots;
        auto flag = w.states[land.owner].color;
        for (int j = 0; j < 121; j++) {
            auto l = lots[j];
            if (!l.kind)
                continue;
            Point p{c.x + (j % 11 - 5) * 4, c.z + (j / 11 - 5) * 4};
            if (!inView(p, 6))
                continue;
            double x = p.x, z = p.z;
            if (l.kind == 1) {
                block(x, .013, z, 4, .02, 4, snow ? 0xd4cabc : 0xbba172);
                if (detail && distance(pos, p) < 23) {
                    for (int b : {-1, 1})
                        block(x + b * .82, .04, z, .17, .012, 4, 0xa58b61);
                }
                continue;
            }
            double d = distance(pos, p);
            if ((x - q.x) * sn + (z - q.z) * cs < 0 && abs((x - q.x) * cs - (z - q.z) * sn) < 1.9)
                continue;
            double fraction =
                l.ready <= w.elapsed
                    ? 1.
                    : max(.14, 1. - double(l.ready - w.elapsed) / crown::days(l.kind));
            shadow(p, 0, 1.4, 4 * fraction);
            if (d < 35 + 12 * detail) {
                shop19(l.kind, x, z, t, sunlight, snow, fraction, detail && d < 26, flag);
                if (d < 24 && detail && fraction >= 1) {
                    block(x - 1, .04, z - 1.63, .67, .41, .42, 0x835634);
                    for (int a = -1; a <= 1; a++)
                        block(x - 1 + a * .18, .45, z - 1.63, .16, .24, .17,
                              a ? 0xe5914e : 0xffe6a1, .7);
                }
            } else {
                block(x, 0, z, 2.82, 2.92 * fraction, 2.82, 0xdfc79c);
                block(x, 2.91 * fraction, z, 3.21, 1.52 * fraction, 3.21,
                      snow ? 0xd6e3ec : 0x924936, .21);
            }
        }
        if (i == trip.near)
            for (int j = i * perTown; j < (i + 1) * perTown; j++) {
                auto& n = trip.people.motion[j];
                quest::Body b;
                b.x = c.x + n.p.x + .25 * ((j % 3) - 1);
                b.z = c.z + n.p.z + .16 * ((j / 3) % 3 - 1);
                b.yaw = n.yaw;
                b.pace = n.path.empty() ? 0 : 2;
                b.cycle = n.phase;
                if (!inView({b.x, b.z}, 2) || distance(pos, {b.x, b.z}) < .74)
                    continue;
                C cloth =
                    array<C, 6>{0x965034, 0x365985, 0x795589, 0x31695c, 0xa37940, 0x774546}[j % 6];
                if (detail && distance(pos, {b.x, b.z}) < 18)
                    avatar(b, .05, cloth, 0, 0, t, q.clock, true);
                else {
                    block(b.x, .05, b.z, .55, 1.14, .46, cloth, .75);
                    block(b.x, 1.19, b.z, .4, .42, .4, 0xe2b283);
                }
            }
    }
    if (q.camps && distance(pos, {q.campX, q.campZ}) < limit) {
        double x = q.campX, z = q.campZ, h = m.height({x, z});
        block(x - 2, h, z, 2.5, 1.95, 3, 0xbb8957, .08);
        block(x - 2, h, z - 1.5, .9, 1.24, .15, 0x453544, .2);
        for (int i = 0; i < 8; i++)
            block(x + .48 * sin(.785 * i), h, z + .48 * cos(.785 * i), .29, .19, .3, 0x65594d);
        for (int i = 0; i < 5; i++)
            block(x + .19 * sin(i * 7.), h, z + .17 * cos(i * 3.), .3, .54 + .23 * sin(5 * t + i),
                  .29, i % 2 ? 0xffbe53 : 0xe65722, .06);
    }
    int escorts = 0;
    for (int j = 0; j < 24; ++j) if (g.book.bonds[j].party) {
        double lateral = (escorts % 2 ? 1 : -1) * (1.55 + .72*(escorts/2));
        double gap = .7 + .57*(escorts/2);
        auto copy = trip.body;
        copy.x += lateral * cs - gap * sn;
        copy.z -= lateral * sn + gap * cs;
        copy.cycle += j*.71;
        copy.horse = false;
        avatar(copy, m.height({copy.x,copy.z})+.04, w.states[j%6].color, j%6, 0, t, q.clock,true);
        ++escorts;
    }
    avatar(trip.body, m.height(pos) + .044, w.states[g.player].color, g.road.gear, g.road.worn, t,
           q.clock);
    oceanGL.material = 0;
    if (oceanGL.drawing)
        oceanGL.finish(depth.data(), pixels.data());
    atmosphere(sky, t, q.clock);
    if (occlusion21)
        shade21();
    SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
    SDL_RenderCopy(r, tex, nullptr, nullptr);
}
