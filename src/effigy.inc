// Busts share one articulated model with the hall. Cards only redraw when their
// subject, age, title, or viewing angle changes.
struct Medal {
    unsigned face;
    int years, house, sex, turn;
    bool crown;
    SDL_Texture* image;
};
vector<Medal> medals;
static constexpr int medallion = 224;
void bust(const Campaign& g, int i, int age, bool royal, double yaw, double x, double y, double z,
          double size, bool close) {
    unsigned face = g.bloodline.people[i].face;
    auto gene = [&](int n) { return int(face >> (4 * n) & 15); };
    C complexion[] = {0xf4c090, 0xe7a673, 0xce8761, 0x985938, 0xf2bc95, 0xba7954};
    C mane[] = {0x3d2927, 0x7d4230, 0x382526, 0x221f29, 0xbb7843, 0xe1b566, 0x744431, 0x4c3021};
    C eyes[] = {0x316764, 0x684331, 0x3e6089, 0x5e733f};
    C skin = complexion[gene(0) % 6], hair = mane[gene(1) % 8];
    if (age >= 60)
        hair = 0xdad7ca;
    else if (age >= 48)
        hair = 0x938883;
    C robe = tint(g.court[i].house % 2 ? 0x365364 : 0x922e43, 1.04);
    C house = 0x366373;
    if (!courtColors.empty())
        house = courtColors.at(g.court[i].realm);
    bool child = age < 16, lady = g.court[i].sex;
    double wide = .88 + gene(2) * .013, cheek = child ? .92 : .82 + gene(3) * .008;
    double cosY = cos(yaw), sinY = sin(yaw);
    auto pos = [&](double u, double v, double d) {
        double hx = (u * cosY - d * sinY), hz = u * sinY + d * cosY;
        if (close) {
            double scale = 62. / (1 + hz * .09);
            return V{112 + scale * hx, 111 - scale * (v - .04), 1. / (9. + hz)};
        }
        return project({x + size * hx, y + size * v, z + size * hz});
    };
    // Elliptical frusta: flat-shaded facets pick up light from the upper left.
    auto ring = [&](double u, double v, double d, double rx, double rz, double top, double ratio,
                    C col, int count = 12, double lean = 0.) {
        V bottom = pos(u, v, d), cap = pos(u + lean, v + top, d), a{}, b{};
        for (int k = 0; k <= count; k++) {
            double phase = (k + .5) * 6.283185307 / count;
            double dx = rx * sin(phase), dz = -rz * cos(phase);
            V c = pos(u + dx, v, d + dz), e = pos(u + dx * ratio + lean, v + top, d + dz * ratio);
            if (k) {
                C color = tint(col, .75 + .27 * cos(phase + yaw + .32));
                triangle(a, b, c, color);
                triangle(b, c, e, color);
                triangle(bottom, a, c, tint(col, .58));
                triangle(cap, b, e, tint(col, 1.13));
            }
            a = c;
            b = e;
        }
    };
    ring(0, -2.25, 0, child ? 1.31 : 1.9, .87, 1.08, .56, house);
    ring(0, -1.19, 0, 1.05, .57, .34, .52, robe);
    ring(0, -1.33, 0, .49, .5, .75, .93, tint(skin, .75));
    ring(0, -1.08, 0, .66, .55, .18, .94, 0xecbd6a);
    ring(0, -.87, 0, wide * .51, .6, .51, cheek / .51, skin);
    ring(0, -.36, 0, wide * cheek, .6 * cheek / .51, .91, 1, skin);
    ring(0, .55, 0, wide * cheek, .97, .53, .78, skin);
    if (!royal && (gene(6) % 3 == 1 || child && lady))
        ring(.13, .52, -.81, .65, .27, .54, .79, hair, 11, -.27);
    ring(0, .82, .04, wide * .93, 1.11, .42, .71, hair);
    ring(0, 1.24, .04, wide * .67, .81, .19, .41, hair);
    double front = .6 * cheek / .51;
    for (int k : {-1, 1}) {
        ring(k * wide * cheek, -.18, .03, .155, .235, .45, .9, skin, 8);
        ring(k * wide * (cheek - .036), lady ? -.97 : .32, .22, .21, .6, lady ? 1.98 : .7, 1.14,
             hair, 8);
        if (lady && !child)
            ring(k * wide * (cheek - .07), -1.42, .24, .207, .45, .95, 1.3, hair, 8);
        if (lady)
            ring(k * wide * cheek, -.43, -.14, .067, .08, .23, .7, 0xf8c569, 6);

        double ex = k * wide * (.345 + gene(4) * .005), ez = -front * .91;
        ring(ex, .016, ez, .215, .11, .14, .95, 0xffeed3, 8);
        ring(ex, .014, ez - .096, .083, .05, .145, .94, eyes[gene(5) % 4], 8);
        ring(ex, .033, ez - .138, .038, .025, .108, 1, 0x2d2526, 6);
        ring(ex, .245 + .006 * gene(6), ez, .25, .14, .075, .94, age >= 60 ? 0x7a7064 : hair, 8,
             k * .02);
        if (age >= 48)
            ring(ex, -.06, ez, .155, .068, .025, 1, tint(skin, .72), 8);
        if (!royal)
            ring(k * .39, .69, -.74, .44, .28, .41, .8, hair, 8, -.1);
    }
    ring(0, -.263, -front, .122, .17 + .005 * gene(3), .52, .47, tint(skin, .94), 6);
    ring(0, -.55, -front * .878, .207, .086, .073, .96, 0x983f3c, 8);
    if (!lady && !child && age >= 19 && gene(7) % 4) {
        ring(0, -1. - gene(7) * .014, -.15, wide * .32, .52, .56 + gene(7) * .014, 2.0, hair);
        for (int k : {-1, 1})
            ring(k * .19, -.49, -front * .947, .195, .112, .105, .9, hair, 8, -k * .03);
    }
    if (royal) {
        ring(0, .92, 0, wide * 1.03, 1.15, .24, 1.04, 0xf0b337);
        for (int k = 0; k < 8; k++) {
            double a = k * .785398;
            ring(sin(a) * wide, 1.12, -cos(a) * 1.13, .14, .14, k % 2 ? .24 : .42, .12, 0xffd671,
                 6);
        }
        ring(0, .97, -1.13, .11, .075, .17, .9, 0x4cb6ad, 6);
    }
    if (close)
        for (int j = -4; j <= 4; j++)
            ring(j * .197, -1.56 + .021 * j * j, -.83, .069, .076, .114, 1, 0xfcc96c, 6);
}
vector<C> courtColors;
void palette(const World& w) {
    if (courtColors.empty())
        for (auto& f : w.states)
            courtColors.push_back(f.color);
}
void cameo(const Campaign& g, const World& w, int i, int x, int y, int side, int turn = 0) {
    if (i < 0 || i >= int(g.court.size()))
        return;
    palette(w);
    int years = g.age(w, i);
    auto& n = g.court[i];
    unsigned face = g.bloodline.people[i].face;
    bool royal = g.line.throne[n.realm] == i;
    SDL_Rect dst{x, y, side, side};
    for (auto& m : medals)
        if (m.face == face && m.years == years && m.turn == turn && m.crown == royal &&
            m.house == n.house && m.sex == n.sex) {
            SDL_RenderCopy(r, m.image, nullptr, &dst);
            return;
        }
    for (int row = 0; row < medallion; row++)
        for (int col = 0; col < medallion; col++) {
            int j = row * width + col;
            depth[j] = 0;
            int d = (row - 112) * (row - 112) + (col - 112) * (col - 112);
            pixels[j] = d > 111 * 111   ? 0x19282b
                        : d > 108 * 108 ? 0xb18855
                                        : tint(0x466268, 1.25 - d * .00005);
        }
    bust(g, i, years, royal, turn * .055, 0, 0, 0, 1, true);
    auto image = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, medallion,
                                   medallion);
    if (!image)
        throw runtime_error(SDL_GetError());
    SDL_UpdateTexture(image, nullptr, pixels.data(), width * 4);
    if (medals.size() >= 48) {
        SDL_DestroyTexture(medals.front().image);
        medals.erase(medals.begin());
    }
    medals.push_back({face, years, n.house, n.sex, turn, royal, image});
    SDL_RenderCopy(r, image, nullptr, &dst);
}
