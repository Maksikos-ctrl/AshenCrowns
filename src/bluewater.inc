// Device-space tiles for distant sails, hulls and pennants share one GL draw call.
int drawn24 = 0, stamps24 = 0;
void tide24(const blue::Passage& p, double t, double orbit, double zoom) {
    using namespace blue;
    const bool fighting = p.scene == Fight, helm = p.scene == Helm, wet = p.storm();
    const double seaTime = p.clock;
    double yaw = helm ? 1.570796327 - p.heading + orbit : fighting ? orbit : .26;
    sn = sin(yaw);
    cs = cos(yaw);
    focusX = helm ? p.x : 0;
    focusZ = helm ? p.z : 0;
    focusHeight = helm ? 2.7 : fighting ? 0 : 1.2;
    up = fighting ? .78 : helm ? .305 : p.scene == Cabin ? .55 : .47;
    dist = fighting           ? (p.battle.size() <= 10 ? 88 : p.battle.size()<=50?159:201) * zoom
           : helm             ? 31 * zoom
           : p.scene == Cabin ? 11
                              : 17;
    focusX += cs*dist*.14;
    focusZ -= sn*dist*.14;
    forward = sqrt(1 - up * up);
    sunlight = wet ? .66 : 1.;
    beginBoard(wet ? 0x637787 : 0xb0d9de);
    drawn24 = stamps24 = 0;
    // Sample the water surface once per vertex in rows perpendicular to the view.
    auto seaY = [&](double x, double z) { return (wet ? 1.62 : .58) * swell(x, z, seaTime); };
    if (p.scene != Cabin) {
        // Keep the full field of view, with fewer subdivisions in the overhead view.
        const int halfColumns = fighting ? 23 : 32;
        const int rows = fighting ? 42 : 62;
        V last[65];
        double startZ = -dist * .69;
        for (int row = 0; row <= rows; row++) {
            double r0 = 84. * row / rows;
            double cz = startZ + (fighting ? r0 * 3.1 : r0 * .73 + .024 * r0 * r0);
            double half = max(10., (dist + cz * forward) * .69);
            V prev{}, corner{};
            for (int col = 0; col <= 2 * halfColumns; col++) {
                double cx = (col - halfColumns) * half / halfColumns;
                double x = focusX + cx * cs + cz * sn, z = focusZ - cx * sn + cz * cs,
                       y = seaY(x, z);
                // Ground level is the walking surface in the local scenes.
                // Keep even the highest storm crest below the planks and sand.
                double waterline = (helm || fighting) ? y : min(-.36, .34 * y - 1.1);
                V pt = project({x, waterline, z});
                if (row && col) {
                    double k = .89 + .23 * y + .05 * cos(z * .6 + seaTime);
                    C surface = tint(wet ? 0x29506a : 0x16677b, k);
                    if (helm && abs(cx + 9 + 2 * sin(z)) < 1.1 + cz * .015 && y > .08)
                        surface = wet ? 0x7696a2 : 0x559d9d;
                    triangle(corner, last[col], pt, surface);
                    triangle(pt, prev, corner, tint(surface, 1.04));
                }
                if (row)
                    corner = last[col];
                last[col] = pt;
                prev = pt;
            }
        }
    }
    auto flag = [&](double x, double z, int owner) {
        C colors[] = {0xf18a57, 0x33797d, 0x9e4557, 0xb38349,
                      0x67599a, 0x628952, 0x237779, 0x6a7284};
        block(x, 1, z, .1, 6, .1, 0x58402f);
        block(x + .85, 5.6, z, 1.7, 1.16, .11, colors[clamp(owner, 0, 7)]);
    };
    auto village = [&](const Haven& h, double x, double z) {
        for (int j = 0; j < min(8, 1 + h.pop / 180); j++) {
            double a = x + (j % 4 - 1.5) * 2.5, b = z + 3 * (j / 4);
            block(a, .7, b, 2, 1.86, 2, 0xe6cc9a);
            block(a, 2.56, b, 2.4, 1.44, 2.45, j % 2 ? 0xa24636 : 0x3a5964, .07);
            block(a, 1, b - 1.04, .55, 1.2, .09, 0x604433);
        }
        if (h.works & Light) {
            drum(x - 5, .6, z - 2, 1.45, .82, 6, 0xf5dfb2);
            drum(x - 5, 6.6, z - 2, 1.25, 1.25, 1.24, 0xffc752);
            drum(x - 5, 7.84, z - 2, 1.7, .1, 1.34, 0xb44f31);
        }
        if (h.works & Fort)
            for (int j : {-1, 1}) {
                block(x + 4 * j, .7, z + 4, 3.8, 5.5, 4, 0x827668, .82);
                for (int l = -1; l <= 1; l++)
                    block(x + 4 * j + l, 6.2, z + 2.55, .59, .78, .62, 0xbaa687);
            }
        if (h.works & Yard) {
            block(x + 4, 1, z - 2, .36, 5, .36, 0x613a28);
            block(x + 4.9, 5.5, z - 2, 3.5, .28, .32, 0xc48547);
            block(x + 6, 3, z - 2, .08, 2.6, .08, 0x53342c);
        }
        if (h.works & Mill) {
            drum(x + 1, .75, z + 3, 1.5, .95, 4, 0xb99163);
            for (int l = 0; l < 4; l++) {
                double a = t * .9 + l * 1.570796;
                bone(x + 1, 4.7, z + 1.9, x + 1 + 2.45 * cos(a), 4.7 + 2.45 * sin(a), .19,
                     0xffdb96);
            }
        }
        flag(x - 2, z - 2, h.owner);
    };
    if (helm) {
        for (auto& tile : p.tiles) {
            double x = tile.x, z = tile.z, R = tile.radius, dx = x - p.x, dz = z - p.z;
            if (dx * sn + dz * cs < -dist - R ||
                abs(dx * cs - dz * sn) > .8 * (dist + dx * sn + dz * cs) + R * 1.5)
                continue;
            bool close = hypot(dx, dz) < 90;
            int q = close ? 24 : 9;
            drum(x, -1, z, R + 1.8, R + 1.12, 1.16, 0x6fccc0, q);
            drum(x, -.45, z, R + 1, R, 1.15, 0xe6bf7c, q);
            drum(x, .7, z, R * .92, R * .78, .31, tile.id / 24 < 5 ? 0x67965a : 0x8eaa60, q);
            auto& h = p.land[tile.id];
            if (tile.reef > 1)
                for (int j = 0; j < 4; j++)
                    drum(x + 22 + j * .58, -.32, z - 17 + j * .25, 1, .28, 1 + j * .29, 0x394252,
                         5);
            if (!close || h.owner < 0)
                drum(x, .8, z + 1, R * .6, .55, R * .79, 0x496a59, 8);
            if (close) {
                if (h.works & Port) {
                    village(h, x, z);
                    block(x, .53, z - R + 1, 2.8, .34, 9, 0x98603f);
                }
                for (int j = 0; j < 14; j++) {
                    double a = j * 7.42;
                    pine19(x + cos(a) * R * .7, 1, z + sin(a) * R * .71, 1.4 + j % 3 * .34, t,
                           0x285843);
                }
            }
        }
    }
    auto render = [&](const Boat& b, int j, C paint) {
        if (b.hp == 0)
            return;
        V mid = project({b.x, 2, b.z});
        if (mid.z <= 0 || mid.x < -27 || mid.x > width + 27 || mid.y < -26 || mid.y > height + 40)
            return;
        drawn24++;
        if (fighting && j && mid.z < (detail==0?.011:detail==1?.008:.0063)) {
            double u = mid.z * 790;
            if (oceanGL.drawing) {
                auto stamp = [&](double x, double y, double w, double h, C c) {
                    oceanGL.stamp(mid.x + x * u, mid.y + y * u, mid.z, max(1., u * w),
                                  max(1., u * h), c);
                    stamps24++;
                };
                stamp(-3, .5, 6, 1.55, 0x4c3128);
                stamp(-2.8, 0, 5.6, .8, paint);
                stamp(-.16, -3, .34, 3, 0x442d1f);
                stamp(-1.6, -2.5, 3.2, 2.1, 0xffdb9c);
                stamp(0, -3.4, 1.5, .6, paint);
            } else {
                block(b.x, .12, b.z, 7, 1.8, 2.7, paint, .7);
                block(b.x, 1.9, b.z, .25, 5, .25, 0x673e24);
                block(b.x, 2.65, b.z, 2.6, 3, .43, 0xffdda1);
            }
        } else {
            sea::Unit ship;
            ship.x = b.x;
            ship.z = b.z;
            ship.bearing = b.course;
            ship.boat.kind = array<int, 12>{0, 1, 1, 0, 2, 4, 3, 2, 4, 3, 0, 3}[b.kind];
            if (helm)
                for (int i = 1; i <= 13; i++) {
                    double x = b.x - sn * (i * .52 + 1), z = b.z - cs * (i * .52 + 1),
                           x0 = x + .5 * sin(i + t * 2);
                    block(x0, seaY(x, z) + .04, z, 3.1 - i * .12, .028, .44,
                          i % 2 ? 0x408994 : 0x285e6e);
                }
            shipModel(ship, paint, seaTime, j, b.kind >= 5 ? 2 : 0, b.mast, b.canvas);
        }
        if (b.flash && b.target >= 0) {
            auto& e = p.battle[b.target];
            double a = 1. - b.flash * .25;
            block(b.x + (e.x - b.x) * a, 2 + 9 * a * (1 - a), b.z + (e.z - b.z) * a, 1.2, .9, 1,
                  0xffbd4e);
        }
    };
    if (fighting) {
        int id = 0;
        for (auto& b : p.battle) {
            render(b, id, b.side ? 0xba4537 : id ? 0x237f92 : 0xe8a543);
            id++;
        }
    } else if (helm)
        render({p.x, p.z, p.heading, p.kind, 0, p.hull, p.sails, p.mast}, 0, 0x167481);
    else {
        if (p.scene == Shore) {
            drum(0, -2, 0, 14, 11, 2, 0xe4bf7b, 32);
            drum(0, -.12, 9.3, 5.2, 5, .82, 0x7d9954, 24);
            if (p.land[p.cell()].works & Port)
                village(p.land[p.cell()], 0, 9);
            // Keep the near edge clear of occluders along the camera sightline.
            for (int j = 0; j < 12; ++j) {
                double x = (j % 2 ? 1. : -1.) * (6.6 + .6 * (j % 3));
                double z = -3.2 + 2. * (j / 2);
                pine19(x, 0, z, .8 + .26 * (j % 3), t, 0x2d7350);
            }
            for (int j = 0; j < 14; ++j) {
                double a = j * 2.4;
                drum(8.7 * cos(a), -.1, 7.8 * sin(a), .35, .19, .29, 0xb69b77, 6);
            }
            if (!p.land[p.cell()].dug) {
                block(3, 0, 3, 1.3, .83, .88, 0x7f4022);
                block(3, .8, 3, 1.34, .28, .92, 0xffc652, .77);
            }
        } else {
            bool cabin = p.scene == Cabin;
            block(0, -1.65, 0, 5.9, 1.2, cabin ? 6.4 : 12.9, 0x563321);
            for (int j = -7; j <= 7; j++)
                block(j * .42, -.42, 0, .412, .42, cabin ? 6.6 : 13, j % 2 ? 0xb97444 : 0xc6894e);
            for (int side : {-1, 1}) {
                double x = 3. * side;
                block(x, 0, 0, .26, cabin ? 4 : .88, cabin ? 6.6 : 13, 0x69402c);
                block(x, cabin ? 3.9 : .88, 0, .42, .19, cabin ? 6.6 : 13, 0xf3b24d);
            }
            if (cabin) {
                block(0, 0, 3.3, 6.1, 4.35, .2, 0x78432d);
                for (int j = -2; j <= 2; j++) {
                    block(j * 1.09, 1.5, 3.12, .87, 2, .1, 0xffcf73);
                    block(j * 1.09, 2.5, 3.04, .88, .12, .13, 0x45261a);
                }
                block(0, 0, 1.5, 2.8, 1, 1.58, 0x803b28);
                block(0, 1, 1.5, 2.56, .04, 1.39, 0xfed18c);
                for (int i = 0; i < 5; i++)
                    drum(-2, .04, -2 + i, .47, .47, 1.1, 0xb47634);
            } else {
                block(-1.4, 0, 1, .32, 8, .35, 0x5b3826);
                block(-1.4, 4.9, 1, 4.45, 3.2, .14, 0xffe6c6, .82);
                flag(1.86, 5.8, 0);
                if (p.scene == Deck)
                    for (int i = 0; i < 6; i++)
                        knight((i % 2 ? 1 : -1) * 2.49, -4 + 4 * (i / 2), i % 2 ? -1 : 1, 2, 0, t,
                               i, 0x2e7374, 0, 0, false);
                else
                    knight(0, p.villain, -1, 1, 0, t, 1, 0xbc422b, 1, .5 + .49 * sin(t * 7), false);
            }
        }
        knight(p.walkerX, p.walkerZ, 1, 0, 0, t, 0, 0x2e667c, .1, p.rest > 0 ? .85 : 0, false);
    }
    endBoard();
    if (wet && p.scene != Cabin) {
        pen(0xc9e4fa, 130);
        for (int i = 0; i < 330; i++) {
            int x = (i * 67 + int(fmod(t, 9.) * 330)) % W,
                y = (i * 89 + int(fmod(t, 9.) * 900)) % H;
            SDL_RenderDrawLine(r, x, y, x + 5, y + 18);
        }
        if (fmod(t, 6.2) < .09)
            box(0, 0, W, H, 0xe9f9ff, 82);
    }
}
