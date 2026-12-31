double swell(double x, double z, double t) {
    return .22 * sin(.37 * x + .19 * z + t * 1.6) + .14 * cos(.48 * z - t * 2);
}
void shipModel(const sea::Unit& u, C paint, double time, int index, int grade,int mast=100,int canvas=100) {
    auto& h = u.boat;
    double x = u.x, z = u.z, y = swell(x, z, time) - u.sunk * .28;
    if (h.kind == 5) {
        block(x, -1, z, 10, 1.9, 10, 0x948362, .8);
        block(x, .9, z, 7, 6, 6, 0xbeb39b, .8);
        for (int s : {-1, 1})
            for (int j : {-1, 1}) {
                block(x + 3 * s, 1, z + j * 2.6, 2.4, 7, 2.4, 0xd4c196);
                block(x + 3 * s, 8, z + j * 2.6, 2.9, 2.3, 2.9, paint, .05);
            }
        block(x, 6, z, .16, 6, .16, 0x5d3925);
        block(x + 1.4, 10, z, 3, 1.9, .18, paint);
        return;
    }
    if (u.sunk >= 35)
        return;
    double a = cos(u.bearing), b = sin(u.bearing),
           pitch = .04 * cos(time * 1.4 + index) + u.sunk * .018;
    double length = array<double, 5>{4.5, 5, 5.6, 6, 4.8}[h.kind], beam = h.kind == 1   ? 1.12
                                                                          : h.kind == 3 ? 2.16
                                                                                        : 1.75;
    auto pt = [&](double l, double v, double d) {
        return project(
            {x + l * a - d * b, y + v + pitch * l + .08 * d * sin(time * 1.6), z + l * b + d * a});
    };
    auto quad = [&](V A, V B, V D, V E, C col) {
        triangle(A, B, D, col);
        triangle(D, E, A, col);
    };
    auto point = [&](int i, int s, int row) {
        double q = (i - 4) / 4.;
        double end = 1 - q * q * .88;
        return pt(q * length * (row ? 1 : .9), -.5 + row * .88 + q * q * .6,
                  beam * s * end * (row ? 1 : .64));
    };
    for (int i = 0; i < 8; i++) {
        for (int s : {-1, 1}) {
            for (int k = 0; k < 2; k++)
                quad(point(i, s, k), point(i + 1, s, k), point(i + 1, s, k + 1), point(i, s, k + 1),
                     k ? paint : 0x75452e);
            if ((h.kind == 1 || h.kind == 2) && i > 0 && i < 7) {
                double l = (i - 4) * 1.12, stroke = 1.6 + .7 * sin(time * 4);
                quad(pt(l, 1, s * .84), pt(l + .17, 1, s * .84), pt(l + .17 - stroke, .05, s * 3.1),
                     pt(l - stroke, .05, s * 3.1), 0xd6aa6a);
            }
        }
        quad(point(i, -1, 2), point(i + 1, -1, 2), point(i + 1, 1, 2), point(i, 1, 2),
             i % 2 ? 0xb8824e : 0xd19a60);
    }
    for (int s : {-1, 1})
        quad(pt(-1, .03, s * beam), pt(-2, .07, s * (beam + .25)), pt(-length - 3, .12, s * 2.9),
             pt(-length, .05, s * 2), 0x92d8d1);
    for (int m = 0; m < (h.kind == 3 || h.kind == 2 || grade >= 2 ? 2 : 1); m++) {
        double l = m ? -2.8 : .9, H = (m ? 5.8 : h.kind == 3 ? 9 : 7)*(.3+.007*mast);
        quad(pt(l - .12, 1, 0), pt(l + .12, 1, 0), pt(l + .1, H + 1, 0), pt(l - .1, H + 1, 0),
             0x59351e);
        quad(pt(l, 1, -.12), pt(l, 1, .12), pt(l, H + 1, .12), pt(l, H + 1, -.12), 0x60381c);
        double width = (m ? 1.6 : 2.4)*(.15+.0085*canvas);
        auto sail = [&](int k, int j) {
            double t = j / 5., side = (k - 3.) / 3.;
            return pt(l + .79 * sin(t * 3.14159) + .12 * sin(time * 2 + k * .5 + t),
                      2 + t * (H - 2), side * width * (h.kind == 2 ? 1 - t * .87 : 1));
        };
        for (int k = 0; k < 6; k++)
            for (int j = 0; j < 5; j++)
                quad(sail(k, j), sail(k + 1, j), sail(k + 1, j + 1), sail(k, j + 1),
                     tint(k % 2 && h.kind != 4 ? paint : 0xffe6bc, .85 + .037 * j));
        double flap = sin(time * 4) * .36;
        quad(pt(l, H, 0), pt(l, H + 1, 0), pt(l - 2.6, H + 1 + flap, .45),
             pt(l - 2.6, H + flap, .45), paint);
    }
    if (h.kind == 0 || h.kind == 4)
        for (int j : {-1, 1})
            block(x + j * 2 * a, y + 1.15, z + j * 2 * b, 1.35, 1.12, 1.35, 0x905325);
    if (u.fire)
        for (int n = 0; n < 10; n++) {
            double rise = fmod(time * 2 + n * .32, 3.);
            block(x + sin(n * 5.) + rise * .35, y + 1.6 + rise * 1.6, z + cos(n * 4.), .87, .98,
                  .89,
                  rise > 1.7 ? 0x635b58
                  : n % 2    ? 0xff8222
                             : 0xffdb56,
                  .53);
        }
}
void seascape(const sea::Engagement& b, double t, double yaw, double zoom, double fx, double fz,
              int own) {
    blueprint = false;
    modelY = 0;
    focusHeight = 1;
    focusX = fx;
    focusZ = fz;
    cs = cos(yaw);
    sn = sin(yaw);
    up = .66;
    forward = sqrt(1 - up * up);
    dist = zoom;
    lamps.clear();
    sunlight = 1;
    bool gpu = oceanGL.start(r,0x225673);
    if (!gpu) {
        fill(depth.begin(), depth.end(), 0);
        fill(pixels.begin(), pixels.end(), 0x225673);
    }
    int step = detail == 0 ? 6 : detail == 1 ? 3 : 2;
    // Keep the horizon beyond the visible frustum even when zoomed out.
    for (int i = -150; i < 150; i += step)
        for (int j = -150; j < 150; j += step) {
            auto surface = [&](double x, double z) { return project({x, swell(x, z, t), z}); };
            V A = surface(i, j), B = surface(i + step, j), D = surface(i + step, j + step),
              E = surface(i, j + step);
            if (min({A.x, B.x, D.x, E.x}) > width || max({A.x, B.x, D.x, E.x}) < 0 ||
                min({A.y, B.y, D.y, E.y}) > height || max({A.y, B.y, D.y, E.y}) < 0)
                continue;
            double near = clamp((abs(i) + abs(j) - 28) / 60., 0., 1.);
            double k = .95 + .32 * swell(i, j, t) - near * .25;
            C col = i > 26 && abs(j) < 15 ? 0x349694 : 0x216c80;
            triangle(A, B, D, tint(col, k));
            triangle(A, D, E, tint(col, k + .045));
        }
    for (int i = 0; i < (detail ? 480 : 155); i++) {
        double x = (i * 1171 % 1733) * .075 - 65 + sin(t + i) * .75,
               z = (i * 571 % 1451) * .067 - 48;
        auto p = project({x, swell(x, z, t) + .12, z});
        triangle(p, project({x + 1.18, swell(x, z, t) + .12, z}),
                 project({x + .65, swell(x, z, t) + .13, z + .16}), 0x70c0c3);
    }
    for (int k : {-1, 1})
        for (int i = 0; i < 11; i++) {
            double x = k * (41 + i * .92), z = k * (15 + cos(i * 3) * 4 + i * 1.3);
            block(x, -2, z, 7, 3.2, 6, 0xd8bc85, .77);
            block(x, 1, z, 5.4, 1.6 + i % 3, 4.5, 0x648667, .52);
            block(x, 2, z, 2, 4.7, 2, 0x2d594d, .03);
        }
    for (int i = 0; i < int(b.units.size()); ++i) {
        auto& u = b.units[i];
        shipModel(u, u.side == own ? 0x2264a6 : 0xb1382a, t, i, b.rank[u.side]);
        if (u.effect && u.victim >= 0) {
            auto& v = b.units[u.victim];
            double p = 1 - u.effect / 6.;
            for (int j = 0; j < 4; j++)
                block(u.x + (v.x - u.x) * p, 2 + 14 * p * (1 - p), u.z + (v.z - u.z) * p + j * .32,
                      .75, .22, .21, 0xffcb71);
        }
    }
    if (gpu)
        oceanGL.finish();
    else {
        SDL_UpdateTexture(tex, nullptr, pixels.data(), width * 4);
        SDL_RenderCopy(r, tex, nullptr, nullptr);
    }
}
