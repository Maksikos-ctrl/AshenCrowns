using Fighter = quest::Fighter;
vector<Fighter> group;
struct Viewport {
    double yaw = .31, distance = 70, pitch = .61, x = 0, z = 0;
    bool orbit = false, clean = false;
} cam;
struct RenderCount {
    int units = 0, visible = 0, full = 0, blocks = 0, tiles = 0;
};
RenderCount drawn;
array<array<SDL_Point, 3>, 6> flags;
array<vector<Fighter>, 16 * 16> sectors;
double mixStep(const Campaign& g) const {
    return clamp(g.b.time / .8 - g.orders.movement, 0., 1.);
}
// The picking ray is intersected with the same height function used by combat.
pair<double, double> pickGround(int sx, int sy, const tactics::FieldOrders& f) {
    double y = 0, x = 0, z = 0;
    for (int k = 0; k < 6; k++) {
        double v = (320 - sy * double(height) / H) / 790;
        double den = up - forward * v;
        if (den < .025)
            return {1000, 1000};
        double rz = (v * dist - (forward + up * v) * (y - focusHeight)) / den;
        double rx =
            (sx * double(width) / W - 480) * (dist + forward * rz - up * (y - focusHeight)) / 790;
        x = focusX + rx * cs + rz * sn;
        z = focusZ - rx * sn + rz * cs;
        y = f.elevation(x, z);
    }
    return {x, z};
}
void divide(const Campaign& g) {
    for (auto& bin : sectors)
        bin.clear();
    auto& f = g.orders;
    for (int a : {g.player, g.enemy})
        for (int j = 0; j < 3; j++) {
            auto& u = f.bands[a][j];
            auto& r = g.clash.sides[a].wings[j];
            double x = lerp(u.fromX, u.x, mixStep(g)), z = lerp(u.fromZ, u.z, mixStep(g));
            auto flag = project({x, f.elevation(x, z) + 3.6, z});
            flags[a][j] = flag.z > 0 && r.count()
                              ? SDL_Point{int(flag.x * W / width), int(flag.y * H / height)}
                              : SDL_Point{-900, -900};
            group.clear();
            g.formation(a, j, group);
            for (auto& man : group) {
                int bx = clamp(int((man.x + 80) / 10), 0, 15),
                    bz = clamp(int((man.z + 80) / 10), 0, 15);
                sectors[bz * 16 + bx].push_back(man);
                ++drawn.units;
            }
        }
}
void distant(V p, int side, int type, int dir, double phase, C cloth, bool active) {
    double q = 790 * p.z;
    int h = max(3, int(q * (type == 3 ? 2.36 : 1.78) * max(.59, forward)));
    int x = int(p.x), y = int(p.y);
    int r = max(1, int(q * .34));
    auto rect = [&](int cx, int cy, int a, int b, C color, float offset = 0) {
        if (oceanGL.drawing) {
            if (a <= 0 || b <= 0)
                return;
            oceanGL.stamp(cx, cy, p.z + offset, a, b, color);
            return;
        }
        int l = max(0, cx), hi = min(width, cx + a);
        for (int yy = max(0, cy); yy < min(height, cy + b); yy++) {
            int k = yy * width + l;
            for (int i = l; i < hi; i++, k++)
                if (depth[k] < p.z + offset) {
                    depth[k] = p.z + offset;
                    pixels[k] = color;
                }
        }
    };
    float dz = float(p.z * p.z * .27);
    if (p.z < 1. / 104.) {
        rect(x - r, y - h + 1, 2 * r + 1, h - 1, cloth, dz);
        rect(x - r, y - h, 2 * r + 1, 2, type == 4 ? 0xf9cb61 : 0xc2b7a4, dz * 2);
        if (type == 3)
            rect(x - 2 * r, y - h / 2, 4 * r, h / 3, 0x71412c, dz * 3);
        return;
    }
    int bob = active ? int(sin(phase) * max(1, r / 2)) : 0;
    rect(x - r, y - 1, r * 2 + 2, 2, 0x514735, -dz);
    rect(x - r, y - h / 3, r, h / 3 + bob, 0x3c302c, dz);
    rect(x + r / 2, y - h / 3, r, h / 3 - bob, 0x352c2c, dz);
    if (type == 3)
        rect(x - 2 * r, y - h / 2, 4 * r, h / 3, 0x73402b, dz * 2);
    rect(x - r, y - h + 1, 2 * r + 1, h * 2 / 3, type ? cloth : 0x9b724d, dz * 3);
    rect(x - r, y - h, 2 * r + 1, max(2, h / 4),
         type == 4   ? 0xf9cb61
         : side == 1 ? 0x744932
                     : 0xd9d8c8,
         dz * 4);
    rect(x + dir * r, y - h - bob, 1, h / 2, type == 2 ? 0x724224 : 0xead8ac, dz * 5);
    rect(x - r, y - h / 2, r + 1, max(1, h / 7), 0xffcf76, dz * 6);
}
void soldier(const Fighter& man, const Campaign& g, const World& w, double t) {
    int a = man.side, j = man.lane, dir = a == g.player ? 1 : -1;
    double x = man.x, z = man.z, y = g.orders.elevation(x, z);
    auto p = project({x, y, z});
    if (g.road.mode == quest::Front && p.z > 1. / (dist - .45) && abs(p.x - 480) < 145)
        return;
    if (p.z <= 0 || p.x < -40 || p.x > width + 40 || p.y < -20 || p.y > height + 115)
        return;
    ++drawn.visible;
    auto& u = g.orders.bands[a][j];
    bool march = abs(u.x - u.fromX) + abs(u.z - u.fromZ) > .04;
    double phase = t * 9 + man.id * .67;
    C cloth = w.states[a].color;
    if (p.z < 1. / 68. || (drawn.blocks > (detail == 0   ? 120
                                           : detail == 1 ? 280
                                                         : 480) &&
                           p.z < 1. / 40.)) {
        distant(p, a, man.kind, dir, phase, cloth, march || g.b.step);
        return;
    }
    modelY = y;
    int kind = man.kind;
    int foe = a == g.player ? g.enemy : g.player;
    bool melee = false;
    for (auto& target : g.orders.bands[foe])
        if (abs(target.x - u.x) < 6 && abs(target.z - u.z) < 6)
            melee = true;
    double swing = (melee && g.b.step && man.row < 3) ? pow(max(0., sin(phase * .86)), 3.) : 0.;
    if (man.id < 32 && g.b.step) {
        auto& agent = g.steel.line[(a == g.player ? 0 : 96) + j * 32 + man.id];
        if (agent.action == 2) {
            swing = 0;
            modelY -= .14;
        }
        if (agent.action == 3)
            dir = -dir;
        if (agent.action == 1)
            swing = max(swing, .5 + .49 * sin(phase));
    }
    if (u.mode == tactics::Withdraw || !g.clash.sides[a].wings[j].morale)
        dir = -dir;
    // Foot planting and a short recoil on the return stroke.
    const double recoil = melee && g.b.step && man.row < 3 ? max(0., -sin(phase * .86)) : 0.;
    x += dir * (swing * .26 - recoil * .12);
    if (march)
        modelY += .044 * abs(sin(phase));
    if ((p.z > 1. / 32. || (!man.row && p.z > 1. / 47.)) && drawn.full < (detail == 0   ? 32
                                                                          : detail == 1 ? 100
                                                                                        : 180)) {
        ++drawn.full;
        knight(x, z, dir, a, kind, t, man.id, cloth, march, swing, g.clash.siege);
        if (kind == 4 || (kind == 1 && !man.row)) {
            for (int flap = 0; flap < 3; flap++)
                block(x - dir * (.31 + flap * .067), 1.21 - flap * .23,
                      z + .05 * sin(phase * .6 + flap), .081, .27, .54 + .054 * flap,
                      flap == 2 ? 0xd4ae61 : tint(cloth, .72));
        }
        if (kind == 2 && g.atlas.nation[a].rifles > j)
            block(x + dir * .63, 1.28, z, 1.74, .116, .13, 0x332e27);
        if (swing > .84 && man.row == 0) {
            for (int k = 1; k < 4; k++)
                block(x + dir * 1.03, 1.3 + (1 - swing) * k, z + .09 * k, .07, .16, .08, 0xffcb69);
        }
    } else {
        ++drawn.blocks;
        double step = march ? .19 * sin(phase) : 0, lift = kind == 3 ? .62 : 0;
        block(x, .012, z, 1.04, .02, .72, 0x4b4c39);
        if (kind == 3) {
            block(x, .53, z, 1.58, .65, .63, 0x70412a);
            block(x + dir * .62, 1.12, z, .47, .74, .39, 0x985e3a, .7, dir * .24);
        }
        for (int k : {-1, 1})
            block(x + k * step, .03, z + .16 * k, .23, .69 + lift, .21, 0x342c28, 1, -k * step);
        block(x, .55 + lift, z, .68, .77, .66, kind ? cloth : 0x91694c, .75);
        block(x, 1.27 + lift, z, .54, .49, .5, kind == 4 ? 0xffce61 : 0xc2bbb0, .73);
        block(x + dir * .32, .64 + lift, z - .23, .16, .75, .67, tint(cloth, .75));
        block(x + dir * .42, .97 + lift, z - .23, .1, .11, .58, 0xffce75);
        bone(x + dir * .28, 1 + lift, z + .29, x + dir * (.55 + swing), lift + 2.42 - swing, .046,
             kind == 2 ? 0x895430 : 0xdfdbca);
    }
    modelY = 0;
}
void draw(const Battle& b, int player, int enemy, const World& w, const Campaign& g,
          double hour = 12) {
    auto& f = g.orders;
    auto& land = w.lands.at(b.land - 1);
    auto sky = g.climate(w, b.land - 1);
    double t = g.clash.siege ? g.clash.watch + g.clash.clock : b.time;
    bool snow = sky.snow >= 43;
    C grass = snow                      ? 0xcad3db
              : land.terrain == "Степь" ? 0xc1a761
              : land.terrain == "Горы"  ? 0x88906c
                                        : 0x879a54;
    sunlight = max(.37, street::daylight(hour));
    lamps.clear();
    drawn = {};
    focusX = cam.x;
    focusZ = cam.z;
    focusHeight = f.elevation(cam.x, cam.z) + 1.55;
    dist = cam.distance;
    cs = cos(cam.yaw);
    sn = sin(cam.yaw);
    up = cam.pitch;
    forward = sqrt(1 - up * up);
    if (oceanGL.available)
        box(0, 0, W, H, 0xafc9db);
    const bool gpu = oceanGL.start(r,0xafc9db);
    if (!gpu) {
        fill(depth.begin(), depth.end(), 0);
        fill(pixels.begin(), pixels.end(), 0xafc9db);
    }
    for (int j = -23; j < 23; j++)
        for (int i = -23; i < 23; i++) {
            double x = i * 4, z = j * 4;
            auto node = [&](double dx, double dz) {
                return project({x + dx, f.elevation(x + dx, z + dz), z + dz});
            };
            V a = node(0, 0), b1 = node(4, 0), c = node(4, 4), d = node(0, 4);
            bool road = f.streets || g.clash.siege;
            C soil = road ? 0xac916f : f.forest(x, z) ? 0x516746 : grass;
            C col = tint(soil, .91 + .014 * ((i * i + j * j * 7 + i * j + 11231) % 10) +
                                   .041 * (f.elevation(x, z) - f.elevation(x + 4, z + 4)));
            triangle(a, b1, c, col);
            triangle(a, c, d, tint(col, 1.019));
        }
    if (g.clash.siege || f.streets)
        citadel(g, w, t);
    else {
        mt19937 gen(f.terrain);
        for (int i = 0; i < (detail == 0 ? 650 : detail == 1 ? 1200 : 1600); i++) {
            double x = int(gen() % 145) - 72, z = int(gen() % 135) - 67;
            bool edge = abs(x) > 51 || abs(z) > 40;
            if (!edge && !f.forest(x, z))
                continue;
            double y = f.elevation(x, z);
            V v = project({x, y, z});
            if (v.z <= 0 || v.x < -90 || v.x > width + 90 || v.y < -40 || v.y > height + 250)
                continue;
            double size = 1. + ((i * 73) % 41) * .017;
            if (edge && i % 7 == 0) {
                block(x, 0, z, 9, 4 + size * 5, 10, 0x747767, .16);
                continue;
            }
            block(x, y, z, .39, 1.33, .4, 0x624326);
            block(x, y + .95, z, 1.52 * size, 2.63 * size, 1.52 * size, 0x305646, .08);
            block(x, y + 2 * size, z, 1.21 * size, 1.88 * size, 1.21 * size,
                  snow ? 0xe5e4d7 : 0x417456, .05);
        }
    }
    divide(g);
    // Spend the articulated-model budget on cells nearest the camera focus.
    array<pair<double, int>, 256> visibleCells;
    int cells = 0;
    for (int i = 0; i < 256; i++) {
        if (sectors[i].empty())
            continue;
        double x = i % 16 * 10 - 75, z = i / 16 * 10 - 75;
        auto p = project({x, 3, z});
        if (p.z > 0 && p.z < .065) {
            double span = 10500 * p.z;
            if (p.x < -span || p.x > width + span || p.y < -span || p.y > height + span)
                continue;
        }
        visibleCells[cells++] = {(x - cam.x) * (x - cam.x) + (z - cam.z) * (z - cam.z), i};
    }
    sort(visibleCells.begin(), visibleCells.begin() + cells);
    for (int q = 0; q < cells; q++) {
        int i = visibleCells[q].second;
        ++drawn.tiles;
        for (auto& m : sectors[i])
            soldier(m, g, w, t);
    }
    for (int a : {player, enemy})
        for (int j = 0; j < 3; j++) {
            auto& u = f.bands[a][j];
            auto& wing = g.clash.sides[a].wings[j];
            if (!wing.count())
                continue;
            int s = a == player ? 1 : -1;
            double x = lerp(u.fromX, u.x, mixStep(g)), z = lerp(u.fromZ, u.z, mixStep(g)),
                   y = f.elevation(x, z);
            if (g.atlas.nation[a].guns > j) {
                double bx = x - 4 * s, bz = z + 4;
                block(bx, y, bz, 2, .61, 1.5, 0x563521);
                for (int k : {-1, 1})
                    block(bx, y, bz + k * .88, 1.2, 1.16, .19, 0x332a1e);
                block(bx + s * .91, y + .79, bz, 3.1, .53, .63, 0x374242);
                if (fmod(t + j, 2.7) < .21)
                    block(bx + 2.7 * s, y + 1, bz, .78, .93, .97, 0xffcc68);
            }
            bool picked = a == player && (g.clash.selected == 3 || g.clash.selected == j);
            if (g.road.mode != quest::Front ||
                hypot(x - g.road.body.x, z - g.road.body.z) > dist + 2) {
                block(x, y, z, .11, 4.7, .11, 0x49271a);
                block(x, y + 4.7, z, .26, .56, .27, 0xffca50, .03);
                for (int k = 0; k < 9; k++) {
                    block(x - s * (.138 + k * .29), y + 3.26 + .1 * sin(t * 4 + .52 * k),
                          z + .21 * cos(t * 4 + k * .63), .327, 1.41, .093,
                          k == 0 || k == 8 ? 0xffcd6b : w.states[a].color);
                }
            }
            if (picked && !cam.clean)
                for (int k = -5; k <= 5; k++)
                    block(x, y + .08, z + k * .66, .23, .085, .48, 0xffdc60);
            int other = a == player ? enemy : player;
            int facing = g.opponent(a, j);
            if (wing.ranks[2] && t > 1 && facing >= 0) {
                auto& v = f.bands[other][facing];
                double endX = lerp(v.fromX, v.x, mixStep(g)), endZ = lerp(v.fromZ, v.z, mixStep(g));
                if (hypot(endX - x, endZ - z) < 6)
                    continue;
                for (int k = 0; k < 9; k++) {
                    double r = fmod(t * .62 + .023 * k, 1.);
                    double h = lerp(y, f.elevation(endX, endZ), r) + 1.6 + 17 * r * (1 - r);
                    bone(lerp(x, endX, r), h, lerp(z, endZ, r) + k - 4, lerp(x, endX, r) + s * .74,
                         h + .27 - r * .54, .047, 0x472d1d);
                }
            }
            if (mixStep(g) > 0 && abs(u.x - u.fromX) > .28)
                for (int k = 0; k < 7; k++) {
                    double phase = fmod(t + k * .21, 1.);
                    block(x - s * (3 + phase), y + phase * .6, z + sin(k * 5.) * 3,
                          .27 + phase * .2, .21, .38, snow ? 0xe5e2dd : 0xbda270, .43);
                }
        }
    if (g.road.mode == quest::Front) {
        auto& h = g.road;
        modelY = 0;
        avatar(h.body, f.elevation(h.body.x, h.body.z), w.states[player].color, h.gear, h.worn, t,
               hour);
    }
    if (gpu) {
        oceanGL.finish();
        if (sunlight < .98)
            box(0, 0, W, H, 0x1b2440, int(180 * (1 - sunlight)));
        if (sky.mist)
            box(0, 0, W, H, 0xc0caca, 48);
        return;
    }
    atmosphere(sky, t, hour);
    SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
    SDL_RenderCopy(r, tex, nullptr, nullptr);
}
