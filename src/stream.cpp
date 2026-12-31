#include "ashen.hpp"
#include <algorithm>
#include <chrono>
#include <random>
using namespace std;
namespace ashen {
Geography::Geography(const World& w, unsigned k) : seed(k) {
    for (int i = 0; i < 60; i++) {
        auto& p = w.lands.at(i);
        towns[i] = {double(p.x), double(p.y)};
        biome[i] = p.terrain == "Горы" ? 2 : p.terrain == "Леса" ? 1 : 0;
    }
    for (int i = 0; i < 60; i++)
        for (int j = 0; j < i; j++)
            if (distance(towns[i], towns[j]) < 151)
                links.emplace_back(i, j);
    for (auto [i, j] : links) {
        double x = towns[j].x - towns[i].x, z = towns[j].z - towns[i].z;
        double width = 2.9 * hypot(x, z);
        approaches[i].push_back({x, z, width});
        approaches[j].push_back({-x, -z, width});
    }
}
int Geography::nearest(Point p) const {
    int best = 0;
    double d = 1e15;
    for (int i = 0; i < 60; i++) {
        double x = p.x - towns[i].x, z = p.z - towns[i].z;
        if (x * x + z * z < d) {
            best = i;
            d = x * x + z * z;
        }
    }
    return best;
}
Sample Geography::sample(Point p) const {
    int a = nearest(p);
    auto c = towns[a];
    double x = p.x, z = p.z;
    double edge = max(abs(x - c.x), abs(z - c.z));
    if (edge < 23)
        return {0, min(abs(x - c.x), abs(z - c.z)) < 2.1 ? Track : Grass};
    double off = seed % 233;
    double river = abs(remainder(x - 20 * sin(z * .042 + off) - 76, 179.));
    bool road = false;
    for (const auto& [dx, dz, width] : approaches[a]) {
        if ((x - c.x) * dx + (z - c.z) * dz > 0 && abs(dx * (z - c.z) - dz * (x - c.x)) < width) {
            road = true;
            break;
        }
    }
    double weight = clamp((edge - 23) / 22., 0., 1.);
    double ridge = .5 + .5 * sin(x * .047 + off) * cos(z * .063);
    double high = 1.05 + 1.6 * ridge + .6 * sin(x * .21) * sin(z * .22);
    if (biome[a] == 2)
        high += 13 * ridge * ridge;
    if (road)
        high *= .35;
    double y = weight * high * clamp((river - 4) / 12., 0., 1.);
    if (river < 5.4 && edge > 26)
        return {road ? .22 : -.32, road ? Track : Stream};
    return {y, road                                                      ? Track
               : y > 10                                                  ? Snow
               : y > 5                                                   ? Rock
               : biome[a] == 0 && sin(z * .13 + off) + cos(x * .08) > .6 ? Grain
                                                                         : Grass};
}
Chunk Geography::generate(Key k) const {
    Chunk c{};
    c.key = k;
    mt19937 gen(seed ^ unsigned(k.first) * 17431u ^ unsigned(k.second) * 923151u);
    for (int j = 0; j < 81; j++)
        c.land[j] = sample({k.first * 32. + (j % 9) * 4, k.second * 32. + (j / 9) * 4});
    for (int j = 0; j < 27; j++) {
        Point p{k.first * 32. + 2. + (gen() % 280) / 10.,
                k.second * 32. + 2. + (gen() % 280) / 10.};
        auto q = sample(p);
        int a = nearest(p);
        if (q.kind == Stream || q.kind == Track || distance(p, towns[a]) < 32)
            continue;
        int kind = q.kind == Grain                    ? Wheat
                   : q.kind == Snow || q.kind == Rock ? Boulder
                   : gen() % 3                        ? Fir
                                                      : Birch;
        if (kind != Wheat && biome[a] == 0 && gen() % 3)
            continue;
        c.props.push_back({p, kind, .78 + (gen() % 130) / 100.});
    }
    if (gen() % 4 == 0) {
        Point p{k.first * 32. + 16, k.second * 32. + 16};
        if (distance(p, towns[nearest(p)]) > 37 && sample(p).kind == Grass) {
            erase_if(c.props, [&](auto& o) { return distance(o.p, p) < 6.5; });
            c.props.push_back({p, Grotto, 2.4});
        }
    }
    return c;
}
Streamer::Streamer(const World& w, unsigned k) : geo(w, k), worker(&Streamer::run, this) {
}
Streamer::~Streamer() {
    {
        lock_guard lock(guard);
        stop = true;
    }
    signal.notify_all();
    worker.join();
}
void Streamer::run() {
    for (;;) {
        unique_lock lock(guard);
        signal.wait(lock, [&] { return stop || !jobs.empty(); });
        if (stop)
            return;
        auto k = jobs.front();
        jobs.pop_front();
        lock.unlock();
        auto tile = geo.generate(k);
        lock.lock();
        if (wanted.count(k))
            ready.emplace(k, std::move(tile));
        signal.notify_all();
    }
}
void Streamer::update(Point p) {
    auto center = cell(p.x, p.z);
    if (center == active && visible.size() == 49)
        return;
    unique_lock lock(guard);
    bool moved = center != active;
    if (!moved && ready.empty())
        return;
    if (moved) {
        active = center;
        // The small return cache belongs only to the foreground thread.
        for (auto it = visible.begin(); it != visible.end();) {
            auto [x, z] = it->first;
            if (std::max(abs(x - center.first), abs(z - center.second)) <= 3) {
                ++it;
                continue;
            }
            age.push_back(it->first);
            dormant.insert(visible.extract(it++));
            if (age.size() > 32) {
                dormant.erase(age.front());
                age.pop_front();
            }
        }
        jobs.clear();
        wanted.clear();
        for (int d = 0; d <= 3; d++)
            for (int z = -d; z <= d; z++)
                for (int x = -d; x <= d; x++)
                    if (max(abs(x), abs(z)) == d) {
                        Key key{center.first + x, center.second + z};
                        wanted.insert(key);
                        if (auto node = dormant.extract(key); !node.empty()) {
                            visible.insert(std::move(node));
                            std::erase(age, key);
                            reused++;
                        }
                        if (!visible.count(key) && !ready.count(key) && d > 1)
                            jobs.push_back(key);
                    }

        signal.notify_all();
    }
    for (auto& [key, chunk] : ready)
        if (wanted.count(key) && visible.emplace(key, std::move(chunk)).second)
            loaded++;
    ready.clear();
    lock.unlock();
    if (!moved)
        return;
    // Never let physics cross into an unbuilt tile, including on teleports.
    for (int z = -1; z <= 1; z++)
        for (int x = -1; x <= 1; x++) {
            Key key{center.first + x, center.second + z};
            if (!visible.count(key)) {
                visible.emplace(key, geo.generate(key));
                generated++;
            }
        }
}
bool Streamer::settle(int timeout) {
    auto until = chrono::steady_clock::now() + chrono::milliseconds(timeout);
    while (visible.size() < 49) {
        unique_lock lock(guard);
        if (!signal.wait_until(lock, until, [&] { return !ready.empty(); }))
            return false;
        lock.unlock();
        update({active.first * 32. + 8, active.second * 32. + 8});
    }
    return true;
}
double Streamer::height(Point p) const {
    auto k = cell(p.x, p.z);
    auto it = visible.find(k);
    if (it == visible.end())
        return geo.sample(p).y;
    double x = p.x * .25 - k.first * 8, z = p.z * .25 - k.second * 8;
    int a = min(7, int(x)), b = min(7, int(z));
    x -= a;
    z -= b;
    auto h = &it->second.land[a + b * 9];
    return x >= z ? h->y * (1 - x) + h[1].y * (x - z) + h[10].y * z
                  : h->y * (1 - z) + h[9].y * (z - x) + h[10].y * x;
}
const Object* Streamer::nearby(Point p, int kind, double radius) const {
    auto k = cell(p.x, p.z);
    for (int i = -1; i <= 1; i++)
        for (int j = -1; j <= 1; j++) {
            auto it = visible.find({k.first + i, k.second + j});
            if (it == visible.end())
                continue;
            for (auto& o : it->second.props)
                if (o.kind == kind && distance(o.p, p) < radius)
                    return &o;
        }
    return nullptr;
}
} // namespace ashen
