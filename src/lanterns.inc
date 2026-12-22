// Project each flame once. Light spills onto nearby geometry, but not through walls.
struct Lamp {
    V pos;
    double size, energy;
};
vector<Lamp> lamps;
double sunlight = 1;
void glow(double x, double y, double z, double size, double energy = 1) {
    if (sunlight > .985 || blueprint)
        return;
    auto a = project({x, y, z});
    if (a.z > 0 && a.z < .7)
        lamps.push_back({a, size, energy});
}
void torch(double x, double z, double t, double base = 0) {
    block(x, base, z, .13, 2.2, .13, 0x523620);
    block(x, base + 2, z, .24, .29, .24, 0x402c28, 1.63);
    if (sunlight > .94)
        return;
    double flame = .54 + .095 * sin(t * 9 + x) + .064 * cos(t * 17 + z);
    block(x, base + 2.27, z, .35, flame, .35, 0xff6823, .08, .08 * sin(t * 6 + x));
    block(x, base + 2.26, z, .24, flame * .55, .36, 0xffeaaa, .4);
    glow(x, base + 2.41, z, 2.15, flame * 2.18);
    glow(x, base + .08, z, 3.8, .34);
}
void illuminate() {
    for (auto& lamp : lamps) {
        auto a = lamp.pos;
        double radius = clamp(790 * a.z * lamp.size, 2., 155.);
        if (a.x + radius < 0 || a.x - radius >= width || a.y + radius < 0 || a.y - radius >= height)
            continue;
        float inv = 1.f / float(radius * radius);
        float factor = lamp.energy * (1 - sunlight);
        float minDepth = 1. / (1. / a.z + lamp.size * 1.35),
              maxDepth = 1. / max(.1, 1. / a.z - lamp.size * .6);
        for (int y = max(0, int(a.y - radius)); y <= min(height - 1, int(a.y + radius)); y++) {
            float row = 1 - (y - a.y) * (y - a.y) * inv;
            for (int x = max(0, int(a.x - radius)); x <= min(width - 1, int(a.x + radius)); x++) {
                int i = y * width + x;
                if (depth[i] < minDepth || depth[i] > maxDepth)
                    continue;
                float depthOffset = (1.f / depth[i] - 1. / a.z) / lamp.size;
                float f = row - (x - a.x) * (x - a.x) * inv -
                          depthOffset * depthOffset * (depthOffset < 0 ? 2.78f : .55f);
                if (f <= 0)
                    continue;
                float light = factor * f * f * f;
                C c = pixels[i];
                pixels[i] =
                    min(255, int(c >> 16) + int(221 * light)) * 65536 +
                    min(255, int((c >> 8) & 255) + int(120 * light * light + 26 * light)) * 256 +
                    min(255, int(c & 255) + int(46 * light));
            }
        }
    }
}
