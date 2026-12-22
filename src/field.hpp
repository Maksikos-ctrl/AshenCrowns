// Perspective software rasterizer. Depth stores reciprocal camera distance.
#pragma once
#include <cmath>
struct Field {
    static constexpr int width = 960, height = 620;
    struct V {
        double x, y, z;
    };
    vector<C> pixels = vector<C>(width * height);
    vector<float> depth = vector<float>(width * height);
    SDL_Texture* tex =
        SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    double angle = .44, dist = 36, cs, sn, up, forward;
    ~Field() {
        for (auto& m : medals)
            SDL_DestroyTexture(m.image);
        if (tex)
            SDL_DestroyTexture(tex);
    }
    C tint(C c, double k) {
        auto f = [&](int n) { return min(255, int((n & 255) * k)); };
        return f(c >> 16) * 65536 + f(c >> 8) * 256 + f(c);
    }
    double focusHeight = 0;
    bool blueprint = false;
    V project(V a) {
        if (blueprint) {
            double x = a.x * cs - a.z * sn, z = a.x * sn + a.z * cs;
            return {(districtX + scale * x) * width / W,
                    (districtY - scale * (up * z + forward * a.y)) * height / H,
                    100. - forward * z + up * a.y};
        }
        a.y -= focusHeight;
        a.x -= focusX;
        a.z -= focusZ;
        double x = a.x * cs - a.z * sn, z = a.x * sn + a.z * cs;
        double d = dist + forward * z - up * a.y;
        if (d < .15)
            return {0, 0, -1};
        return {480 + 790 * x / d, 320 - 790 * (up * z + forward * a.y) / d, 1 / d};
    }
    void triangle(V a, V b, V c, C color) {
        if (min({a.z, b.z, c.z}) <= 0)
            return;
        double bx = b.x - a.x, by = b.y - a.y, cx = c.x - a.x, cy = c.y - a.y,
               det = bx * cy - by * cx;
        if (abs(det) < .01)
            return;
        int l = max(0, int(min({a.x, b.x, c.x}))), h = min(width - 1, int(max({a.x, b.x, c.x})));
        int top = max(0, int(min({a.y, b.y, c.y}))),
            bottom = min(height - 1, int(max({a.y, b.y, c.y})));
        if (l > h || top > bottom)
            return;
        double dx = cy / det, dy = -by / det;
        // Bound each scanline by its edge intersections. Avoid almost-empty
        // bounding boxes when long roads cross the near plane at a diagonal.
        V low = a, mid = b, high = c;
        bool span = (h - l) > 22;
        if (span) {
            if (low.y > mid.y)
                swap(low, mid);
            if (mid.y > high.y)
                swap(mid, high);
            if (low.y > mid.y)
                swap(low, mid);
        }
        for (int y = top; y <= bottom; y++) {
            int left = l, right = h;
            if (span) {
                if (y < low.y || y > high.y)
                    continue;
                auto edge = [y](V p, V q) { return p.x + (q.x - p.x) * (y - p.y) / (q.y - p.y); };
                double x1 = edge(low, high),
                       x2 = (y < mid.y || high.y == mid.y) ? edge(low, mid) : edge(mid, high);
                left = max(l, int(min(x1, x2)) - 1);
                right = min(h, int(max(x1, x2)) + 1);
            }
            double u = ((left - a.x) * cy - (y - a.y) * cx) / det,
                   v = ((y - a.y) * bx - (left - a.x) * by) / det;
            for (int x = left; x <= right; x++, u += dx, v += dy)
                if (u >= 0 && v >= 0 && u + v <= 1) {
                    float z = a.z + u * (b.z - a.z) + v * (c.z - a.z);
                    int idx = y * width + x;
                    if (depth[idx] < z) {
                        pixels[idx] = color;
                        depth[idx] = z;
                    }
                }
        }
    }
    void block(double x, double y, double z, double w, double h, double d, C col, double taper = 1,
               double lean = 0) {
        V p[8];
        for (int i = 0; i < 8; i++) {
            double t = i >= 4 ? taper : 1;
            p[i] = project({x + (i & 1 ? 1 : -1) * w * t / 2 + (i >= 4 ? lean : 0),
                            y + (i >= 4 ? h : 0), z + (i & 2 ? 1 : -1) * d * t / 2});
        }
        auto face = [&](int a, int b, int c, int d, double k) {
            // The five convex faces have fixed winding in screen space.
            double area =
                (p[b].x - p[a].x) * (p[c].y - p[a].y) - (p[b].y - p[a].y) * (p[c].x - p[a].x);
            if (p[a].z > 0 && p[b].z > 0 && p[c].z > 0 && p[d].z > 0 &&
                ((a == 2 || b == 2) ? area <= 0 : area >= 0))
                return;
            C color = tint(col, k);
            triangle(p[a], p[b], p[c], color);
            triangle(p[c], p[d], p[a], color);
        };
        face(0, 1, 5, 4, .83);
        face(2, 3, 7, 6, .68);
        face(0, 2, 6, 4, .64);
        face(1, 3, 7, 5, .96);
        face(4, 5, 7, 6, 1.18);
    }
    // Oriented prism between two joints in a vertical plane.
    void bone(double x, double y, double z, double endX, double endY, double radius, C color) {
        double dx = endX - x, dy = endY - y, length = hypot(dx, dy);
        if (length < .00001)
            return;
        double a = -dy * radius / length, b = dx * radius / length;
        V q[8];
        for (int j = 0; j < 8; j++) {
            double side = (j & 1) ? 1 : -1;
            q[j] = project({(j < 4 ? x : endX) + side * a, (j < 4 ? y : endY) + side * b,
                            z + ((j & 2) ? radius : -radius)});
        }
        auto face = [&](int a, int b, int c, int d, double k) {
            C shade = tint(color, k);
            triangle(q[a], q[b], q[c], shade);
            triangle(q[a], q[c], q[d], shade);
        };
        face(0, 1, 5, 4, .86);
        face(2, 3, 7, 6, .68);
        face(0, 2, 6, 4, .76);
        face(1, 3, 7, 5, 1.14);
        face(4, 5, 7, 6, 1.);
        face(0, 1, 3, 2, .75);
    }
#include "lanterns.inc"
#include "quarter.inc"
#include "siege.inc"
#include "landmarks.inc"
#include "weather.inc"
#include "streets.inc"
#include "settlement.inc"
#include "effigy.inc"
#include "throne.inc"
    void draw(const Battle& b, int player, int enemy, const World& w, const Campaign& g,
              double hour = 12) {
        sunlight = street::daylight(hour);
        lamps.clear();
        auto& land = w.lands.at(b.land - 1);
        auto sky = g.climate(w, land.id - 1);
        bool snow = sky.snow >= 43;
        C ground = sky.kind == 4             ? 0xbba054
                   : snow                    ? 0xcad4d9
                   : land.terrain == "Степь" ? 0xc0a354
                   : land.terrain == "Леса"  ? 0x597447
                   : land.terrain == "Горы"  ? 0x777e70
                                             : 0x889954;
        focusX = focusZ = 0;
        dist = clamp(dist, 22., 54.);
        if (!tex)
            throw runtime_error(SDL_GetError());
        fill(depth.begin(), depth.end(), 0);
        fill(pixels.begin(), pixels.end(), 0xadc2bb);
        cs = cos(angle);
        sn = sin(angle);
        up = .44;
        forward = sqrt(1 - up * up);
        for (int j = -12; j < 28; j++)
            for (int i = -24; i < 24; i++) {
                double x = i * 3, z = j * 3;
                auto a = project({x, 0, z}), e = project({x + 3, 0, z}),
                     c = project({x + 3, 0, z + 3}), d = project({x, 0, z + 3});
                C color = tint(abs(j) < 2 ? 0xa89865 : ground,
                               .93 + .013 * ((i * i + 17 * j * j + 31 * i * j + 100000) % 11));
                triangle(a, e, c, color);
                triangle(a, c, d, tint(color, 1.018));
            }
        mt19937 gen(753 + land.id);
        for (int i = 0; i < (land.terrain == "Степь"  ? 45
                             : land.terrain == "Леса" ? 340
                                                      : 190);
             i++) {
            double x = int(gen() % 70) - 35, z = int(gen() % 40) - 13;
            if (abs(x) < 17 && z < 11)
                continue;
            if (z > 19 && land.terrain == "Горы") {
                block(x, 0, z, 12, 5 + gen() % 11, 12, 0x697f78, .13);
                continue;
            }
            double h = 2 + gen() % 4;
            block(x, 0, z, .35, 1, .35, 0x604331);
            block(x, .6, z, 2, h * .75, 2, 0x305947, .04);
            block(x, h * .38, z, 1.6, h * .68, 1.6, snow ? 0xdbe4ec : 0x467250, .04);
        }
        auto& engagement = g.clash;
        bool siege = engagement.siege;
        double clock = siege ? engagement.clock + engagement.watch : b.time;
        if (siege) {
            rampart(engagement, b.attacker == player ? 1 : -1, w.states[land.owner].color,
                    g.palisades[b.land - 1], clock);
        } else if (land.building == "Крепость" || land.terrain == "Горы") {
            for (int i = -3; i <= 3; i++) {
                double x = i * 3;
                bool tower = abs(i) == 3 || abs(i) == 1;
                double h = tower ? 6 : 3;
                block(x, 0, 17, 3, h, 2, 0xb7ad94);
                if (tower) {
                    block(x, h, 17, 3.8, 3, 3.8, 0x764239, .02);
                    block(x - .15, h - 2, 15.95, .32, 1, .1, 0x292f33);
                } else
                    for (int k = -1; k <= 1; k++)
                        block(x + k, h, 17, .6, .7, 2, 0xc0b297);
            }
            block(0, 0, 15.95, 1.6, 2.7, .1, 0x513827);
        } else {
            for (int i = -3; i <= 3; i++) {
                double x = i * 4;
                block(x, 0, 15, 3, 2, 2.7, 0xdcbf97);
                block(x, 2, 15, 3.8, 2, 3.3, snow ? 0xe1e6e8 : 0x984932, .09);
                block(x, 0, 13.55, .85, 1.45, .16, 0x533522);
            }
        }
        for (int side : {player, enemy}) {
            int s = side == enemy ? -1 : 1, order = side == player ? b.order : b.enemyOrder;
            C cloth = w.states[side].color;
            double march = siege ? 0 : max(0., 1 - b.time / 4),
                   front = siege ? (b.attacker == side ? 6.65 : 3.1) : .94 + 10 * march;

            for (int k = 0; k < b.initial[side] - b.men[side]; ++k) {
                double x = -s * (1.9 + (k / 14) * .82), z = (k % 14 - 6.5) * 1.1;
                block(x, .035, z, .88, .13, .41, tint(cloth, .72));
                block(x + s * .5, .04, z, .25, .22, .27, 0x849397);
            }
            for (int k = 0; k < b.men[side]; k++) {
                auto& wings = engagement.sides[side].wings;
                int lane = 0, local = k;
                while (lane < 2 && local >= wings[lane].count()) {
                    local -= wings[lane].count();
                    ++lane;
                }
                auto& wing = wings[lane];
                int type = 0, index = local;
                for (int j : {1, 4, 0, 2, 3})
                    if ((index -= wing.ranks[j]) < 0) {
                        type = j;
                        break;
                    }
                order = wing.order;
                int file = local % 5, row = local / 5;
                double t = clock * 9 + k * .67, step = sin(t),
                       z = (1 - lane) * 6.15 + (file - 2) * (order == 1 ? .91 : 1.08);
                double x =
                    -s * (front + row * 1.15 + (order == 2 ? abs(file - 2) * .35 : 0)) + .09 * step;
                if (!wing.morale)
                    x -= s * 8;
                if (!siege && order == 0 && lane != 1) {
                    x += s * .51 * (1 - march);
                    z += (1 - lane) * .78 * (1 - march);
                }
                if (!siege && side == player && lane == engagement.selected && row == 0)
                    block(x, .028, z, 1.28, .031, 1.02, 0xffd36d);
                double swing =
                    !siege && march == 0
                        ? pow(max(0., sin(clock * 7.854 + .16 * (k % 5) + row * .43)), 3.)
                        : 0;
                double lunge = swing * (order == 2 ? .39 : .18);
                if (row == 0 && !siege && march > .05 && k % 3 == 0) {
                    double a = fmod(clock * 2.35 + k * .41, 1.);
                    block(x - s * (.4 + 1.1 * a), a * .42, z, .18 + a * .35, .13 + .27 * a,
                          .22 + a * .24, snow ? 0xe4eff7 : 0xaf9667);
                }
                x += s * lunge;
                if (row == 0 && march == 0 && swing > .63) {
                    for (int spark = 0; spark < 3; spark++)
                        block(.23 * s * spark * (1 - swing), 1.2 + .65 * spark * (1 - swing),
                              z + .11 * spark, .083, .125, .09, spark % 2 ? 0xffbe48 : 0xffec94);
                }
                double bob = .045 * abs(step), stride = step * (march > .01 ? .23 : .07);
                block(x + .18, .012, z + .09, .98, .014, .61, 0x605e40);

                bool mounted = type == 3 || (type == 4 && side <= 1),
                     bow = type == 2 || (type == 4 && (side == 1 || side == 5));
                C trim[] = {0xffd468, 0xf6d598, 0xf2f0db, 0x563027, 0xffdb51, 0xd4e0ea};
                C helm[] = {0xb9c2ca, 0x844b30, 0x82919e, 0x65342b, 0xf2bc59, 0x65727a};
                double lift = mounted ? .68 : 0;
                if (mounted) {
                    x -= s * (row * .29 + .26);
                    z *= 1.14;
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
                            double hip = x + j * .49,
                                   knee = hip + .52 * gait + s * (.09 + .28 * hoof);
                            bone(hip, .91 + bob, z + l * .18, knee, .47 + hoof * .44, .088, horse);
                            bone(knee, .47 + hoof * .44, z + l * .18, hip + gait, hoof, .062,
                                 horse);
                            block(hip + gait, hoof - .079, z + l * .18, .21, .115, .16, 0x382820);
                        }
                }
                for (int j : {-1, 1}) {
                    double lz = z + j * (mounted ? .34 : .139);
                    double rise =
                        mounted ? .21
                                : lift + .08 + (march > .01 ? .15 : .04) * max(0., j * cos(t));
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
                        block(x, 1.65 + bob + lift, z, .36, .25, .11,
                              side == 0 ? cloth : trim[side], .44, -s * .2);
                    if (side == 2 || side == 5)
                        block(x, 1.16 + bob + lift, z, .63, .18, .72,
                              side == 2 ? 0x78583c : 0x879aab);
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
                            block(bx + (l < 0 ? 0 : s * .22), by + (l < 0 ? -.63 : 0), z, .072, .63,
                                  .066, 0xd49d59, 1, -s * l * .22);
                        for (int arm : {-1, 1})
                            bone(bx, by + arm * .63, z, bx - s * draw * .5, by, .018, 0xefdfbc);
                    }
                    block(bx + s * (.43 - .5 * draw), by, z, .88, .036, .036, 0xeccba3);
                } else if (type) {
                    double shield = side == 3 ? 1.13 : side == 5 ? .92 : .74;
                    double sx = x + s * .31, sy = .55 + bob + lift, sz = z - s * .31;
                    block(sx, sy, sz, .14, shield, .55, side == 2 ? 0x6a4633 : cloth,
                          side == 0 ? 1.36 : 1);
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
                    bone(handX - dx * .29, handY - dy * .29, z + s * .34, tipX, tipY, .042,
                         0x623720);
                    bone(tipX, tipY, z + s * .34, tipX + .26 * dx, tipY + .26 * dy,
                         type == 0 || side == 2 ? .128 : .069, 0xe5e5dc);
                }
            }
            if (clock > 1 && b.men[side] > 15 &&
                any_of(engagement.sides[side].wings.begin(), engagement.sides[side].wings.end(),
                       [side](auto& wing) {
                           return wing.ranks[2] || ((side == 5 || side == 1) && wing.ranks[4]);
                       }))
                for (int arrow = 0; arrow < 13; arrow++) {
                    double t = fmod(.56 * clock + arrow * .018, 1.);
                    double x = s * (2 * t - 1) * (front + 4), z = arrow - 6;
                    double y = 1.28 + 18 * t * (1 - t), vx = 2 * s * (front + 4),
                           vy = 18 * (1 - 2 * t);
                    double len = hypot(vx, vy);
                    bone(x, y, z, x + .92 * vx / len, y + .92 * vy / len, .04, 0x462c21);
                }
            for (int file : {-1, 1})
                if (b.men[side]) {
                    double x = -s * (front + 2.6), z = file * 5.5;
                    block(x, 0, z, .09, 4.35, .09, 0x413221);
                    block(x, 4.3, z, .21, .33, .21, 0xfbc45d, 0);
                    for (int j = 0; j < 10; j++) {
                        double dz = .15 * sin(clock * 4 + j * .44);
                        block(x - s * (.1 + j * .21), 3.02 + .03 * j, z + dz, .23, 1.14 - .03 * j,
                              .085, j == 1 || j == 8 ? 0xffcc63 : cloth);
                        if (j >= 3 && j <= 6)
                            block(x - s * (.1 + j * .21), 3.6 - abs(4.5 - j) * -.08, z + dz - .055,
                                  .24, .63 - abs(4.5 - j) * .27, .05, 0xffe6a3);
                    }
                }
        }
        atmosphere(sky, clock, hour);
        SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
        SDL_RenderCopy(r, tex, nullptr, nullptr);
    }
};
