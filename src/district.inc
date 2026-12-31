// The same lot coordinates feed the planning table, collision checks and the walking camera.
array<V, 240> marks{};
void beginBoard(C sky) {
    modelY = 0;
    blueprint = false;
    lamps.clear();
    if (!oceanGL.start(r,sky)) {
        fill(depth.begin(), depth.end(), 0);
        fill(pixels.begin(), pixels.end(), sky);
    }
}
void endBoard() {
    oceanGL.material = 0;
    if (oceanGL.drawing)
        oceanGL.finish();
    else {
        SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
        SDL_RenderCopy(r, tex, nullptr, nullptr);
    }
}
void pine19(double x, double y, double z, double s, double t, C leaves) {
    double bend = (.12+.044*sin(.42*t+x*.12))*sin(t*1.6+x+z);
    if (!blueprint && dist+forward*((x-focusX)*sn+(z-focusZ)*cs)>48+detail*14) {
        block(x,y,z,1.35*s,2.95*s,1.35*s,leaves,.04,bend);return;
    }
    block(x, y, z, .17 * s, .76 * s, .17 * s, 0x553826);
    for (int j = 0; j < 3; j++) {
        double r = (1.34 - j * .24) * s;
        block(x + bend * j * .33, y + (.5 + .47 * j) * s, z, r, 1.24 * s, r,
              tint(leaves, .84 + .14 * j), .045, bend);
    }
}
void shop19(int id, double x, double z, double t, double sun, bool snow, double build, bool close,
            C banner) {
    int style = (id - 2) % 6, group = (id - 2) / 6;
    double h = (1.9 + .44 * (style % 3) + .19 * group + (style == 5 ? 1.52 : 0)) * build;
    double a = 1.19 + .075 * (style % 3), d = 1.21 + .08 * (group % 3);
    C timber = 0x613928, trim = 0xe6b66e, plaster = group >= 4 ? 0xc2b7a3 : 0xf1d3a1;
    C roof = snow ? 0xe3eeee
                  : array<C, 6>{0xa5482b, 0x974229, 0x52667c, 0x975133, 0x567475, 0x3e516b}[style];
    block(x, .01, z, a * 2 + .18, .29, 2 * d + .18, 0x817865);
    oceanGL.material = 1;
    block(x, .24, z, a * 2, h, 2 * d, plaster);
    oceanGL.material = 3;
    for (int k : {-1, 1})
        for (int j : {-1, 1})
            block(x + k * a, .25, z + j * d, .14, h, .14, timber);
    block(x, .24 + h * .54, z, a * 2 + .16, .12, d * 2 + .18, timber);
    block(x, .25, z - d - .04, .57, min(h, 1.48), .17, 0x613929);
    if (build < 1) {
        for (int s : {-1, 1}) {
            block(x + s * 1.57, .02, z - 1.6, .12, h + 1, .12, timber);
            block(x, h + .56, z - 1.6, 3.4, .15, .25, trim);
        }
        double lift = .34 + .41 * (1 + sin(t * 3));
        block(x, lift, z - 1.7, .76, .35, .4, timber);
        oceanGL.material = 0;
        return;
    }
    C glass = sun < .55 ? 0xffcc66 : 0x364454;
    oceanGL.material = 0;
    if (close) {
        for (int s : {-1, 1})
            for (int k : {-1, 1}) {
                block(x + k * .76, h * .68, z + s * (d + .044), .39, .6, .1, glass);
                block(x + k * .76, h * .68 + .27, z + s * (d + .11), .5, .075, .09, timber);
                block(x + k * .76, h * .68, z + s * (d + .11), .045, .58, .04, trim);
                block(x + s * (a + .04), h * .66, z + k * .68, .1, .51, .46, glass);
            }
        if (sun < .55)
            glow(x, h * .64, z - d - .3, 2.4);
    }
    double e = .25 + h;
    oceanGL.material = 2;
    if (style >= 4) {
        block(x, e, z, 2 * a + .46, style == 5 ? 2.45 : 1.55, 2 * d + .46, roof, .035);
        if (style == 5) {
            block(x, e + 2.35, z, .05, 1.13, .05, timber);
            block(x + .4, e + 3, z, .77, .44, .06, banner, .91, .15 * sin(t * 3));
        }
    } else {
        for (int k : {-1, 1}) {
            double u = x + k * (a + .29), l = z - d - .25, b = z + d + .25;
            quad3({u, e, l}, {x, e + 1.57, l}, {x, e + 1.57, b}, {u, e, b},
                  tint(roof, k < 0 ? .84 : 1.16));
            double zz = z + k * d;
            triangle(project({x - a, e, zz}), project({x + a, e, zz}), project({x, e + 1.57, zz}),
                     plaster);
        }
        block(x, e + 1.51, z, .15, .14, d * 2 + .62, timber);
        block(x + .84, e + .35, z + .66, .41, 1.38, .42, 0x937360);
        block(x + .84, e + 1.68, z + .66, .51, .16, .51, 0x65443b);
    }
    oceanGL.material = 0;
    if (group == 1 || group == 2)
        for (int j = -3; j <= 3; j++)
            block(x + j * .33, 1.4, z - d - .37, .33, .13, .8, j % 2 ? banner : 0xffe6bc);
    if (group == 3)
        for (int k : {-1, 1})
            block(x + k * 1.24, .32, z - 1.62, .56, .52, .52, 0xc79542);
    if (group == 6)
        for (int j = -2; j <= 2; j++)
            block(x + j * .56, e, z - d, .33, .49, .42, 0xbfb8a7);
    if (group == 7)
        for (int j = 0; j < 4; j++) {
            double v = t * .95 + j * 1.570796;
            bone(x, e, z - d - .32, x + 1.66 * cos(v), e + 1.66 * sin(v), .103, 0xffe2b8);
        }
}
void quarter19(const Campaign& g, const World& w, int i, int tile, double t, double hour,
               double rot, double distance, const quest::Body* man, int inside) {
    auto& l = g.domain.towns[i].lots;
    auto sky = g.climate(w, i);
    bool snow = sky.snow > 40;
    sunlight = inside >= 0 ? 1 : street::daylight(hour);
    focusHeight = man ? 1.4 : 0;
    focusX = man ? man->x : cos(rot) * 5.6;
    focusZ = man ? man->z : -sin(rot) * 5.6;
    cs = cos(rot);
    sn = sin(rot);
    dist = man ? (inside >= 0 ? 4.8 : 6.7) : distance;
    up = man ? .235 : .69;
    forward = sqrt(1 - up * up);
    beginBoard(tint(0xa6d7f0, .24 + .76 * sunlight));
    C flag = w.states[w.lands[i].owner].color;
    double camX = focusX - sn * forward * dist, camZ = focusZ - cs * forward * dist;
    if (inside >= 0) {
        int id = l[inside].kind;
        for (int j = -9; j < 10; j++)
            block(j * .51, -.14, 0, .511, .13, 10, tint(0xa06d49, 1 + .11 * sin(j * 6.6)));
        for (int j : {-1, 1}) {
            if (j * camX < 4.64)
                block(j * 5, 0, 0, .2, 6, 10, 0xc9ac83);
            if (j * camZ < 4.64)
                block(0, 0, j * 5, 10, 6, .2, 0xd7b993);
            for (int k = -2; k <= 2; k++) {
                if (j * camX < 4.64)
                    block(j * 4.77, 0, k * 2, .24, 5.9, .27, 0x68402b);
                if (j * camZ < 4.64)
                    block(k * 2, 0, j * 4.78, .26, 6, .23, 0x674428);
            }
            block(j * 2.7, .02, 3.8, 1.75, 2.8, .72, 0x674231);
            for (int k = 0; k < 4; k++) {
                block(j * 2.7, .38 + k * .61, 3.4, 1.87, .11, .5, 0xb18050);
                for (int q = -2; q <= 2; q++)
                    block(j * 2.7 + q * .29, .44 + k * .61, 3.38, .23,
                          .27 + abs(sin(q + id + k)) * .19, .28, tint(flag, .68 + .15 * (q + 2)));
            }
            block(j * 1.17, 0, 1.67, .17, 1, .65, 0x684130);
            block(j * 2, 0, 2.33, .16, 2, .15, 0x37281c);
            block(j * 2, 2, 2.33, .3, .43 + .09 * cos(t * 8), .3, 0xffba39, .1);
        }
        block(0, 1, 1.67, 3.42, .15, 1.13, 0x9c5d31);
        block(0, 1.17, 1.68, .64, .04, .5, 0xf5df9b);
        block(0, .01, 0, 2.8, .03, 8.5, flag);
        block(0, 1.9, 4.62, 1.64, 2.45, .09, flag);
        for (int k = -1; k <= 1; k++) {
            block(k * .32, 2.86, 4.52, .23, .53 - .12 * abs(k), .075, 0xffd47c);
            block(k * .32, 2.71, 4.52, .34, .15, .075, 0xffd47c);
        }
        int group = (id - 2) / 6;
        if (group == 5)
            relicAt(lantern, 1.1, 1.18, 1.73, .54, t, 1.);
        if (group == 1 || group == 3)
            for (int k = 0; k < 6; k++)
                block(.67 + .34 * sin(k * 2.), 1.16 + .1 * (k % 2), 1.71 + cos(k * 2.) * .23, .21,
                      .23, .22, k % 2 ? 0xa02816 : 0xdfa447, .7);
        if (group >= 6)
            for (int k = -1; k <= 1; k++)
                bone(k * 1.1, 1.4, 4.24, k * 1.1 + .36, 3.54, .085, 0xbbc5c6);
    } else {
        for (int gx = -6; gx <= 6; gx++)
            for (int gz = -2; gz <= 6; gz++) {
                if (gx >= -1 && gx <= 1 && gz >= -1 && gz <= 1)
                    continue;
                block(gx * 9., -1, gz * 9., 9.1, .81, 9.1, snow ? 0xcbd6d6 : 0x718548);
            }
        for (int j = 0; j < 121; j++) {
            double x = (j % 11 - 5) * 4., z = (j / 11 - 5) * 4.;
            auto p = project({x, .06, z});
            marks[j] = p;
            auto& b = l[j];
            C color = b.kind == 1 ? 0xbea172 : snow ? 0xe8e8da : 0x89a457;
            if (!man && tile == j)
                color = 0xffce68;
            block(x, -.29, z, 3.97, .29, 3.97, tint(color, 1 + .057 * cos(j * 71.)));
            if (b.kind == 1 && detail && p.z > .014)
                for (int k = 0; k < 15; k++)
                    block(x + sin(j + k * 62.) * 1.68, .006, z + cos(j * 3 + k * 8.) * 1.87, .34,
                          .012, .22, tint(color, .85 + .25 * abs(sin(k))));
            if (b.kind >= 2) {
                double progress =
                    b.ready <= w.elapsed
                        ? 1.
                        : max(.14, 1. - double(b.ready - w.elapsed) / crown::days(b.kind));
                double off = 2.7 * progress * cos(hour * .22);
                quad3({x - 1.35, .025, z - 1.35}, {x + 1.35, .025, z - 1.35},
                      {x + 1.35 + off, .025, z + 1.77}, {x - 1.35 + off, .025, z + 1.77},
                      snow ? 0x9aaabe : 0x53643b);
                double back = (man ? (man->x - x) * sn + (man->z - z) * cs : 0.);
                double lateral = abs((x - focusX) * cs - (z - focusZ) * sn);
                if (!man || (p.z > 0 && !(back > .2 && lateral < 1.78)))
                    shop19(b.kind, x, z, t, sunlight, snow, progress, detail > 0 && p.z > .013,
                           flag);
            } else if (!b.kind && detail)
                for (int k = 0; k < 8; k++)
                    block(x + 1.53 * sin(k * 13. + j), 0, z + 1.56 * cos(k * 8. + j), .15, .095,
                          .15, snow ? 0xffffff : 0x729344, .25);
        }
        mt19937 gen(i * 79 + 971);
        for (int j = 0; j < 370; j++) {
            double x = int(gen() % 100) - 50, z = int(gen() % 100) - 50;
            if (abs(x) < 22 && abs(z) < 22)
                continue;
            if (z < -22)
                continue;
            block(x, -1, z, 7, .85, 7, snow ? 0xcbd6d6 : 0x718548);
            pine19(x, -.15, z, .68 + gen() % 19 * .069, t,
                   snow    ? 0xe9f1fb
                   : j % 3 ? 0x346448
                           : 0x578052);
        }
        for (int j = 0; j < 35; j++) {
            double x = 68 * sin(j * 2.4), z = 68 * cos(j * 2.4);
            double h = 11 + j % 9;
            block(x, -2, z, 24, h, 27, 0x668495, .07);
            block(x, h * .68, z, 7, h * .28, 8, 0xeaf0ed, .05);
        }
        // Mirrored banks beneath the waterline, broken up by moving ripples.
        // Strips converge at the bank. Reflections remain above the surface.
        for (int k = 0; k < 32; k++) {
            double swell = .08 * sin(t * 1.6 + k * .55);
            block(0, -1.47 + swell, -23.25 - k * 2.5, 145, 1, 2.52,
                  tint(k < 4 ? 0x388798 : 0x296784, 1 + .065 * cos(k * .69 + t)));
        }
        for (int j = -20; j <= 20; j++) {
            double x = j * 2.13, h = 1.2 + .65 * cos(j * 3.);
            pine19(x, .02, -21.7, h, t, 0x396748);
            block(x, -2.36 * h, -21.7, .05, 2.36 * h, .05, 0x337481);
            for (int k = 0; k < 6; k++) {
                double y = (k + 1) * -.34 * h;
                block(x + .16 * sin(k * 5 + t * 2), y, -21.76, (6 - k) * .25 * h, .32 * h, .06,
                      0x305c62);
            }
        }
        for (int j = 0; j < 300; j++)
            block(47 * sin(j * 7.3) + .47 * sin(t + j), -.31 + .075 * sin(t + j),
                  -22 - 34 * abs(sin(j * .75)), .72 + sin(j) * .41, .03, .067,
                  tint(0x9bdacb, .76 + .19 * sin(t * 2 + j)));
        for (int k = 0; k < (detail ? 25 : 10); k++) {
            double q = fmod(t * (.7 + k % 3 * .45) + k * 7.3, 80.);
            double x = (q < 40 ? q : 80 - q) - 20;
            double z = .6 * sin(k * 77.);
            if (k % 2)
                swap(x, z);
            block(x, .33, z, .39, .69, .36, k % 3 ? 0x965034 : flag, .74);
            double bob = .028 * sin(t * 14 + k * 2);
            block(x, 1.02 + bob, z, .29, .28, .28, 0xedb081);
            if (detail && project({x, 1, z}).z > .013) {
                C cap = k % 4 == 0   ? flag
                        : k % 4 == 1 ? 0x613720
                        : k % 4 == 2 ? 0xa35e2a
                                     : 0x384353;
                block(x, 1.22 + bob, z, .34, .15, .34, cap, .66);
                if (k % 3 == 1)
                    block(x, 1.21 + bob, z, .51, .041, .51, 0xd4a557);
                block(x, .59, z, .42, .092, .4, 0x482d23);
                for (int d : {-1, 1}) {
                    double stride = d * .17 * sin(7 * t + k) * (q < 40 ? 1 : -1);
                    block(x + (k % 2 ? d * .237 : stride), .53 + bob,
                          z + (k % 2 ? stride : d * .237), .115, .42, .12, cap);
                }
            }
            for (int d : {-1, 1})
                block(x + .12 * d * (k % 2 ? 1 : sin(t * 7 + k)), 0,
                      z + .12 * d * (k % 2 ? sin(t * 7 + k) : 1), .14, .36, .15, 0x44332f);
        }
    }
    if (man)
        avatar(*man, 0, flag, g.road.gear, g.road.worn, t, hour);
    endBoard();
    if (sunlight < .98)
        box(0, 0, W, H, 0x0b1638, int(184 * (1 - sunlight)));
    if (sunlight < .64 && !man) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        for (int k = 0; k < 121; k++)
            if (l[k].kind >= 2 && l[k].ready <= w.elapsed) {
                auto a = project({(k % 11 - 5) * 4., 1.62, (k / 11 - 5) * 4. - 1.44});
                if (a.z <= 0)
                    continue;
                for (int j = 16; j >= 2; j -= 2)
                    box(int(a.x * 1.5) - j, int(a.y * 1.5) - j, j * 2, j * 2, 0xffac41,
                        int((.65 - sunlight) * 32));
            }
    }
    if (inside < 0 && sky.kind >= 1 && sky.kind <= 3) {
        pen(sky.kind == 1 ? 0xc9dfed : 0xffffff, 124);
        for (int n = 0; n < 460; n++) {
            int x = int(720 + 720 * sin(n * 71.) + t * 24) % W,
                y = int(n * 191 + t * (sky.kind == 1 ? 560 : 71)) % H;
            SDL_RenderDrawLine(r, x, y, x - 2, y + (sky.kind == 1 ? 10 : 2));
        }
    }
    focusHeight = 0;
    focusX = focusZ = 0;
    dist = 36;
}
// Planar Voronoi cells clipped to an irregular coastline. Mainland seeds
// are the same province centroids used by the political map.
array<vector<V>, 240> outline19;
array<V, 240> sites19{};
void coast19(const World& w) {
    if (!outline19[0].empty())
        return;
    for (int id = 0; id < 240; id++) {
        int zone = id / 60, k = id % 60;
        auto& p = w.lands[k];
        double x = (k % 10 - 4.5) * 4.35 + sin(id * 35.) * 1.41 + sin(k / 10 * 2.) * 1.87;
        double z = (k / 10 - 2.5) * 4.57 + cos(id * 145.) * 1.05 + cos(k % 10 * .55) * 1.61;
        if (!zone) {
            x = (p.x - 540) * .045;
            z = (396 - p.y) * .042;
        }
        sites19[id] = {x + (zone % 2 ? 25 : -25), 0, z + (zone < 2 ? 17 : -17)};
    }
    for (int id = 0; id < 240; id++) {
        auto& poly = outline19[id];
        auto s = sites19[id];
        for (int j = 0; j < 12; j++) {
            double a = j * 6.283185 / 12;
            double radius = (id / 60 == 1 ? 1.54 : 4.34) * (.86 + .14 * cos(id * 37 + j * 76.));
            poly.push_back({s.x + radius * cos(a), 0, s.z + radius * sin(a)});
        }
        for (int i = 0; i < 240; i++) {
            if (i == id)
                continue;
            double x = sites19[i].x - s.x, z = sites19[i].z - s.z;
            double d = x * x + z * z;
            if (d > 81)
                continue;
            auto side = [&](V v) { return (v.x - s.x) * x + (v.z - s.z) * z - .487 * d; };
            vector<V> next;
            for (size_t j = 0; j < poly.size(); j++) {
                V p = poly[j], q = poly[(j + 1) % poly.size()];
                double a = side(p), b = side(q);
                if (a <= 0)
                    next.push_back(p);
                if ((a <= 0) != (b <= 0))
                    next.push_back({lerp(p.x, q.x, a / (a - b)), 0, lerp(p.z, q.z, a / (a - b))});
            }
            poly = move(next);
        }
    }
}

void globe19(const Campaign& g, const World& w, int chosen, int layer, double t, double distance,
             double rot, double px, double pz) {
    cs = cos(rot);
    sn = sin(rot);
    up = .814;
    forward = sqrt(1 - up * up);
    dist = distance;
    focusX = px + distance * .124 * cs;
    focusZ = pz - distance * .124 * sn;
    focusHeight = 0;
    beginBoard(0x103347);
    coast19(w);
    for (int j = 0; j < 620; j++) {
        double x = 92 * sin(j * 77.) + sin(t * .72 + j) * .58, z = 70 * cos(j * 94.);
        block(x, -.1, z, 1.3 + .64 * sin(j), .13, .089, 0x235361);
    }
    for (int id = 0; id < 240; id++) {
        int zone = id / 60, k = id % 60;
        double x = sites19[id].x;
        double z = sites19[id].z;
        bool small = zone == 1;
        auto& c = g.atlas.coast[max(0, id - 120)];
        auto& p = w.lands[k];
        auto& l = g.ocean.islands[k];
        int owner = zone == 0 ? p.owner : small ? l.owner : c.master;
        int pop = zone == 0 ? p.pop : small ? l.population : c.people;
        bool known = !zone || (small ? l.seen : (c.seen & (1 << g.player)) != 0);
        int biome = zone >= 2 ? c.biome : (k / 10 + (zone == 0 ? 1 : 0)) % 6;
        if (zone == 0)
            biome = p.terrain == "Горы"    ? 3
                    : p.terrain == "Леса"  ? 2
                    : p.terrain == "Степь" ? 0
                    : p.y < 156            ? 5
                                           : 1;
        C flag = owner < 0   ? 0xc6b884
                 : owner < 6 ? w.states[owner].color
                             : array<C, 6>{0xd6844f, 0x9d8acd, 0x3fba99,
                                           0xb5b353, 0x6bb2cb, 0xea9d9a}[owner - 6];
        C land = array<C, 6>{0xddae64, 0x88af60, 0x507b62, 0x7d8f6c, 0x9ebfb3, 0xe2e3cd}[biome];
        C color = !known       ? 0x476774
                  : layer == 1 ? flag
                  : layer == 2 ? (pop >= 10000  ? 0xdf8a41
                                  : pop >= 3500 ? 0xd4b658
                                  : pop >= 500  ? 0x68ad96
                                                : 0x436a7a)
                               : land;
        double h = .48 + .24 * sin(id * 77.) + .39 * (biome == 3);
        auto& poly = outline19[id];
        V center = project({x, h, z});
        for (size_t j = 0; j < poly.size(); j++) {
            auto a = poly[j], b = poly[(j + 1) % poly.size()];
            triangle(center, project({a.x, h, a.z}), project({b.x, h, b.z}),
                     id == chosen ? 0xf9cb73 : tint(color, .98 + .029 * sin(id + j)));
            quad3(a, b, {b.x, h, b.z}, {a.x, h, a.z}, tint(color, .63));
        }
        marks[id] = project({x, h, z});
        if (!known)
            continue;
        if (layer == 0 && biome == 3) {
            block(x - .59, h - .2, z, 2.1, 2.4, 2.05, 0x848682, .06);
            block(x - .59, h + 1.24, z, .91, 1, .92, 0xe1e7e5, .02);
        }
        if (layer == 0 && (biome == 1 || biome == 2) && !small)
            for (int q = 0; q < 3; q++)
                pine19(x - 1.42 + .54 * q, h - .21, z + .71 * sin(q * 9 + id),
                       .53 + .15 * cos(q * 72.), t, 0x30573e);
        if (owner >= 0) {
            double ht = layer == 2 ? .4 + min(4., pop * .00018)
                        : zone == 0 && w.states[owner].capital == id + 1 ? 1.9
                                                                         : .72;
            block(x + .46, h - .15, z, .9, ht, .92, 0xf2dda7);
            block(x + .46, h + ht - .15, z, 1.14, .69, 1.07, flag, .06);
            if (ht > 1.3 || id == chosen) {
                block(x + .46, h + ht, z, .086, 1.74, .086, 0xefe3b6);
                block(x + 1.09, h + ht + 1.1, z, 1.17, .54, .07, flag, .83, .14 * sin(t * 4));
            }
        }
    }
    endBoard();
    dist = 36;
    focusX = focusZ = 0;
}
