// Haze follows the camera-space depth buffer, keeping the near buildings readable.
void atmosphere(const Climate& sky, double time, double hour) {
    bool wet = sky.kind == 1;
    bool white = sky.kind == 3 || sky.kind == 2;
    int density = sky.mist        ? 159
                  : sky.kind == 3 ? 167
                  : sky.storm     ? 96
                  : wet           ? 72
                  : white         ? 63
                  : sky.kind == 4 ? 50
                                  : 34;
    C fog = sky.storm       ? 0x738399
            : sky.mist      ? 0xc1cfcd
            : white         ? 0xdae7ee
            : wet           ? 0x9eafb8
            : sky.kind == 4 ? 0xffdb9c
                            : 0xbad4db;
    int base = sky.storm ? 72 : wet ? 33 : sky.mist ? 14 : sky.kind == 3 ? 21 : 0;
    auto blend = [](C a, C b, unsigned k) {
        unsigned m = 256 - k;
        return ((((a & 0xff00ff) * m + (b & 0xff00ff) * k) >> 8) & 0xff00ff) |
               ((((a & 0xff00) * m + (b & 0xff00) * k) >> 8) & 0xff00);
    };
    // A small channel lookup table handles ambient light in the existing fog pass.
    C red[256], green[256], blue[256];
    double dusk = 4 * sunlight * (1 - sunlight);
    for (int j = 0; j < 256; j++) {
        red[j] = min(255, int(j * (.24 + .76 * sunlight + .28 * dusk) + 6 * (1 - sunlight))) << 16;
        green[j] = int(j * (.32 + .68 * sunlight) + 7 * (1 - sunlight)) << 8;
        blue[j] = int(j * (.54 + .46 * sunlight - .13 * dusk) + 13 * (1 - sunlight));
    }
    auto shade = [&](C c) { return red[(c >> 16) & 255] + green[(c >> 8) & 255] + blue[c & 255]; };
    // Range and density are constant for an entire frame.
    float falloff = density / 52.f;
    float offset = (18.f - float(dist)) * falloff;
    for (int y = 0; y < height; y++) {
        int sea = int(6 * sin(time * .45 + .052 * y));
        C skyColor = blend(fog, 0xffffff, min(104, 24 + y / 2));
        if (sunlight < 1) {
            auto horizon = hour < 12 ? 0xffbc8a : 0xfe8753;
            skyColor = blend(0x0d1838, 0x51628a, min(245, y));
            skyColor = blend(skyColor, horizon, int(238 * dusk));
        }
        for (int x = 0; x < width; x++) {
            int i = x + y * width;
            if (depth[i] <= 0) {
                pixels[i] = skyColor;
                continue;
            }
            float d = falloff / depth[i];
            int amount = clamp(int(d + offset) + (sky.mist ? sea : 0), 0, 219);
            C scene = pixels[i];
            if (base)
                scene = blend(scene, 0x1e3048, base);
            C result = blend(scene, fog, amount);
            pixels[i] = sunlight >= 1 ? result : shade(result);
        }
    }
}
