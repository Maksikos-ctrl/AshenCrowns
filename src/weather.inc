// Haze follows the camera-space depth buffer, keeping the near buildings readable.
void atmosphere(const Climate& sky, double time) {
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
    for (int y = 0; y < height; y++) {
        int sea = int(6 * sin(time * .45 + .052 * y));
        C skyColor = blend(fog, 0xffffff, min(104, 24 + y / 2));
        for (int x = 0; x < width; x++) {
            int i = x + y * width;
            if (depth[i] <= 0) {
                pixels[i] = skyColor;
                continue;
            }
            float d = 1.f / depth[i];
            int amount = clamp(int((d - dist + 18) * density / 52) + (sky.mist ? sea : 0), 0, 219);
            C scene = pixels[i];
            if (base)
                scene = blend(scene, 0x1e3048, base);
            pixels[i] = blend(scene, fog, amount);
        }
    }
}
