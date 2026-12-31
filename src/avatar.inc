relic::Mantle rig27;
// Hero meshes are loaded once, then shared by all districts.
relic::Mesh lantern{"assets/models/lantern.obj"};
relic::Mesh colours = [] {
    relic::Mesh m("assets/models/standard.gltf");
    int w, h, n;
    auto data = stbi_load(m.texture.c_str(), &w, &h, &n, 3);
    if (!data)
        throw runtime_error("Не загружена ткань штандарта");
    for (auto& f : m.faces) {
        int u = clamp(int((f.a.u + f.b.u + f.c.u) * w / 3), 0, w - 1);
        int v = clamp(int((f.a.v + f.b.v + f.c.v) * h / 3), 0, h - 1);
        auto p = data + (v * w + u) * 3;
        f.pigment = C(p[0]) * 65536 + p[1] * 256 + p[2];
    }
    stbi_image_free(data);
    return m;
}();
void relicAt(const relic::Mesh& mesh, double x, double y, double z, double s, double t,
             double light) {
    auto place = [&](relic::Vertex v) {
        double sway = &mesh == &colours ? .12 * (1.6 - v.y) * sin(t * 2.7 + v.y * 3 + v.x) : 0;
        return project({x + v.x * s, y + v.y * s, z + (v.z + sway) * s});
    };
    for (auto& f : mesh.faces)
        triangle(place(f.a), place(f.b), place(f.c), tint(f.pigment, light));
}
void quad3(V a, V b, V c, V d, C color) {
    a = project(a);
    b = project(b);
    c = project(c);
    d = project(d);
    triangle(a, b, c, color);
    triangle(a, c, d, color);
}
// Local joint coordinates. Each limb segment uses the two adjacent joints as endpoints.
void avatar(const quest::Body& pose, double ground, C cape, int item, int worn, double t,
            double hour, bool rival = false) {
    double s = sin(pose.yaw), c = cos(pose.yaw);
    auto point = [&](double x, double y, double z) {
        return V{pose.x + x * c + z * s, ground + pose.y + y, pose.z - x * s + z * c};
    };
    double shade = .62 + .38 * street::daylight(hour);
    auto linkBone = [&](V a, V b, double width, C color, double depth = 0.) {
        double dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
        double len = sqrt(dx * dx + dy * dy + dz * dz);
        if (len < .0001)
            return;
        dx /= len;
        dy /= len;
        dz /= len;
        V right{dy * c, -(dx * c - dz * s), -dy * s};
        double size = hypot(right.x, hypot(right.y, right.z));
        if (size < .01) {
            right = {s, 0, c};
            size = 1;
        }
        right = {right.x / size, right.y / size, right.z / size};
        V across{dy * right.z - dz * right.y, dz * right.x - dx * right.z,
                 dx * right.y - dy * right.x};
        V v[8];
        for (int j = 0; j < 8; j++) {
            auto p = j >= 4 ? b : a;
            double u = j & 1 ? width : -width, d = (j & 2 ? 1 : -1) * (depth ? depth : width);
            v[j] = {p.x + u * right.x + d * across.x, p.y + u * right.y + d * across.y,
                    p.z + u * right.z + d * across.z};
        }
        auto face = [&](int i, int j, int k, int l, double n) {
            quad3(v[i], v[j], v[k], v[l], tint(color, n * shade));
        };
        face(0, 1, 3, 2, .81);
        face(4, 5, 7, 6, 1.14);
        face(0, 2, 6, 4, .72);
        face(1, 3, 7, 5, .9);
        face(0, 1, 5, 4, .97);
        face(2, 3, 7, 6, .86);
    };
    double moving = min(1., pose.pace / 3), phase = pose.cycle, step = sin(phase) * moving;
    double bob = .043 * abs(step) + .012 * sin(t * 3), lift = pose.horse ? .69 : 0;
    double hit = pose.cool > 0 ? sin(min(1., pose.cool / .54) * 3.14159) : 0;
    C leather = 0x613720, iron = 0xa3b4be, brass = 0xfed07a, skin = 0xe7a977;
    skin = (cape & 3) == 2 ? 0xb97a54 : (cape & 3) == 1 ? 0xd8906b : skin;
    if (pose.struck > 0)
        cape = 0xf8583c;
    // Cast the moving silhouette along the sun's azimuth.
    if (hour > 5 && hour < 21) {
        double offset = cos(hour * .20) * 1.1;
        V a{pose.x, ground + .046, pose.z};
        V b{a.x + offset, a.y, a.z + .46};
        linkBone(a, b, .025, 0x645344, pose.horse ? .69 : .38);
    }
    if (pose.horse) {
        auto rump = point(0, 1.04 + bob, -.79), chest = point(0, 1.12 + bob, .64);
        linkBone(rump, chest, .37, 0x985434, .39);
        linkBone(point(0, 1.3 + bob, -.52), point(0, 1.3 + bob, .37), .42, leather, .21);
        linkBone(chest, point(0, 1.95 + bob, .91), .22, 0xae6338);
        linkBone(point(0, 1.94 + bob, .83), point(0, 1.6 + bob, 1.48), .19, 0x995132);
        linkBone(point(0, 1.33, .4), point(0, 2, .73), .15, 0x3c2823, .11);
        auto tail=point(step*.11,.72,-1.07);
        linkBone(rump,tail,.134,0x382526);
        linkBone(tail,point(step*.23+.065*sin(t*3),.31,-1.23),.084,0x271c19);
        for(int k:{-1,1}){
            linkBone(point(k*.34,1.24,-.49),point(k*.39,1.01,-.63),.14,leather);
            linkBone(point(k*.38,1.17,-.55),point(k*.4,1.05,-.65),.027,brass);
        }
        for (int k : {-1, 1}) {
            linkBone(point(.12 * k, 2, .92), point(.17 * k, 2.24, 1), .057, leather);
            for (int j : {-1, 1}) {
                if (j == 1) {
                    linkBone(point(.17 * k, 1.88, 1.05), point(.17 * k, 1.94, 1.11), .037,
                             0x251919);
                    linkBone(point(.18 * k, 1.68, 1.33), point(.235 * k, 1.44, .42), .023, brass);
                    linkBone(point(.36 * k, 1.09, -.45), point(.37 * k, .85, .29), .093, cape);
                }
                double swing = k * j * step;
                V hip = point(.24 * k, 1.05, .59 * j),
                  knee = point(.24 * k, .56 + .14 * abs(step), .59 * j + .21 * swing + .09);
                V hoof = point(.24 * k, .12 + .17 * max(0., -swing), .59 * j + .39 * swing);
                linkBone(hip, knee, .108, 0x995535);
                linkBone(knee, hoof, .08, 0x603622);
                linkBone(hoof, {hoof.x, hoof.y - .12, hoof.z + .04}, .087, 0x2d2627);
            }
        }
    }
    double hipY = .84 + lift + bob, shoulderY = hipY + .62;
    auto joint = [&](V a, double len, double angle, double left) {
        return V{a.x + left * c + len * sin(angle) * s, a.y - len * cos(angle),
                 a.z - left * s + len * sin(angle) * c};
    };
    V hips = point(0, hipY, 0), neck = point(0, shoulderY + .09, .045 + .07 * hit);
    for (int k : {-1, 1}) {
        linkBone(point(k * .18, shoulderY, 0), point(k * .35, shoulderY - .12, .015), .124,
                 worn & 256 ? brass : leather);
        linkBone(point(k * .121, shoulderY + .29, .176), point(k * .064, shoulderY + .29, .19),
                 .019, 0x33231e);
    }
    if (worn & 128)
        linkBone(point(0, shoulderY + .49, 0), point(0, shoulderY + .62, -.23 + .065 * sin(t * 4)),
                 .075, cape);
    linkBone(hips, neck, .251, worn & 256 ? iron : tint(cape, .9), .164);
    linkBone(hips, point(0, hipY + .11, 0), .268, leather, .19);
    linkBone(neck, point(0, shoulderY + .43, .05), .162, skin, .158);
    linkBone(point(0, shoulderY + .31, .04), point(0, shoulderY + .47, .04), .19,
             worn & 128 ? iron : 0x52332a);
    linkBone(point(0, shoulderY + .12, -.097), point(0, shoulderY + .36, -.097), .187,
             worn & 128 ? 0x71879a : 0x462d26, .09);
    if (!rival) {
        linkBone(point(0, shoulderY + .36, .04), point(0, shoulderY + .43, .04), .206, brass);
        for (int j = -1; j <= 1; j++)
            linkBone(point(.17 * j, shoulderY + .4, -.14), point(.17 * j, shoulderY + .525, -.14),
                     .036, brass);
    }
    if (worn & 256)
        for (int j = 0; j < 3; j++) {
            V a = point(-.248, hipY + .15 + j * .11, .17),
              b = point(.248, hipY + .15 + j * .11, .17);
            linkBone(a, b, .055, j == 0 ? brass : iron);
        }
    for (int k : {-1, 1}) {
        V hip = point(.136 * k, hipY, 0);
        V knee = joint(hip, .405, pose.horse ? .88 : k * step * .63 + .17 + pose.y * .42,
                       pose.horse ? .31 * k : 0);
        V ankle = joint(knee, .386, pose.horse ? -.18 : k * step * .56 - .18 - pose.y * .34, 0);
        linkBone(hip, knee, .106, 0x394252);
        linkBone(knee, ankle, .1, worn & 512 ? iron : leather);
        linkBone(ankle, joint(ankle, .216, 1.48, 0), .094, 0x382526);
        V shoulder = point(.316 * k, shoulderY, 0);
        double raise = k == 1 ? (pose.block ? 1.32 : hit * (pose.swing ? 1.46 : 1.99))
                              : (pose.block ? 1.52 : 0.);
        V elbow = joint(shoulder, .326, -k * .36 * step + .23 + raise, .07 * k);
        V hand = joint(elbow, .31, .89 + raise * .55, hit * k * .08 + pose.swing * hit * .57);
        linkBone(shoulder, elbow, .103, cape);
        linkBone(shoulder, joint(shoulder, .155, .1, .02 * k), .14, iron);
        linkBone(elbow, hand, .091, leather);
        if (k == -1 && (worn & 64) && item < 3) {
            V top = joint(hand, .4, 3.10, 0), bottom = joint(hand, .49, 0, 0);
            linkBone(top, bottom, .25, brass, .097);
            top.z -= .043 * c;
            bottom.z -= .043 * c;
            top.x -= .043 * s;
            bottom.x -= .043 * s;
            linkBone(top, bottom, .211, cape, .09);
            auto boss = point(-.38, shoulderY - .16, pose.block ? .68 : .38);
            linkBone(hand, boss, .092, brass);
        }
        if (k == 1 && item >= 0) {
            double angle = 2.93 - hit * 1.95;
            V tip = joint(hand,
                          item == 2   ? 2.16
                          : item == 5 ? 1.51
                                      : 1.04,
                          angle, .21 + pose.swing * hit * 1.20);
            if (item == 3 || item == 4) {
                for (int d : {-1, 1}) {
                    V end = joint(hand, .62, d > 0 ? 2.92 : .2, .16 * d);
                    if (item == 4)
                        end = joint(hand, .12, 1.55, d * .47);
                    linkBone(hand, end, .037, leather);
                    linkBone(end, joint(hand, .26, -1.47, 0), .009, 0xf2d6a5);
                }
            } else {
                linkBone(hand, tip, item == 2 ? .043 : .052,
                         item == 2 || item == 1 ? leather : 0xd9e6ef);
                if (item == 1)
                    linkBone(tip, joint(tip, .33, 1.4, .09), .12, iron);
                else if (item == 2)
                    linkBone(tip, joint(tip, .31, angle, 0), .066, iron);
                else
                    linkBone(joint(hand, .13, angle, -.17), joint(hand, .13, angle, .17), .043,
                             brass);
            }
        }
    }
    // A three-panel mantle follows the spine and flares on the run.
    V left = point(-.32, shoulderY + .065, -.191), right = point(.32, shoulderY + .065, -.191);
    auto angles=rig27.pose(t,moving);
    double y=shoulderY+.06,z=-.23;
    V centre{};
    for(int j=1;j<=3;j++){
        y-=.34*cos(angles[j-1]);
        z-=.34*sin(angles[j-1]);
        if(j==1)centre=point(step*.04,y,z-.015);
        V l = point(-.32 - .04 * j + step * .04, y, z),
          r1 = point(.32 + .04 * j + step * .04, y, z);
        quad3(left, right, r1, l, tint(cape, shade * (1. - j * .082)));
        left = l;
        right = r1;
        linkBone(l, r1, .012, brass);
    }

    linkBone({centre.x, centre.y + .15, centre.z}, {centre.x, centre.y - .16, centre.z - .09}, .037,
             brass);
}
