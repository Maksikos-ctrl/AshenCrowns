#pragma once
#include "campaign.hpp"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <map>
#include <memory>
#include <set>
#include <cmath>

namespace ashen {
struct Point {
    double x = 0, z = 0;
};
inline double distance(Point a, Point b) {
    return std::hypot(a.x - b.x, a.z - b.z);
}
using Key = std::pair<int, int>;
inline Key cell(double x, double z) {
    return {int(std::floor(x / 32)), int(std::floor(z / 32))};
}
enum Feature { Grass, Track, Stream, Grain, Rock, Snow };
enum Prop { Fir, Birch, Boulder, Wheat, Grotto };
struct Sample {
    double y = 0;
    int kind = 0;
};
struct Object {
    Point p;
    int kind;
    double size;
};
struct Chunk {
    Key key;
    std::array<Sample, 81> land;
    std::vector<Object> props;
};
struct Geography {
    unsigned seed;
    std::array<Point, 60> towns;
    std::array<int, 60> biome{};
    std::vector<Key> links;
    struct RoadVector {
        double x, z, width;
    };
    std::array<std::vector<RoadVector>, 60> approaches;
    Geography(const World&, unsigned);
    int nearest(Point) const;
    Sample sample(Point) const;
    Chunk generate(Key) const;
};
class Streamer {
    Geography geo;
    std::mutex guard;
    std::condition_variable signal;
    std::deque<Key> jobs;
    std::map<Key, Chunk> ready;
    std::set<Key> wanted;
    std::map<Key, Chunk> dormant;
    std::deque<Key> age;
    Key active{-100, -100};
    bool stop = false;
    std::thread worker;
    void run();

  public:
    explicit Streamer(const World&, unsigned);
    ~Streamer();
    const Geography& map() const {
        return geo;
    }
    std::map<Key, Chunk> visible;
    unsigned reused = 0;
    size_t cached() const {
        return dormant.size();
    }
    unsigned generated = 0, loaded = 0;
    void update(Point);
    bool settle(int timeout = 3000);
    double height(Point) const;
    const Object* nearby(Point, int kind, double radius) const;
};

struct Person {
    int family, job, age, name;
};
struct Needs {
    double hunger = 15, fatigue = 15;
    int social = 0;
};
struct Motion {
    Point p;
    double phase = 0, yaw = 0;
    int task = -1, target = -1;
    std::deque<int> path;
};
struct Navigation {
    int desired = -1, destination = -1, revisions = 0;
    double traffic = 0.;
};
struct Population {
    std::array<Navigation, residents> navigation{};
    std::array<int, 121> layout{};
    std::array<int, 121> occupied{};

    // Dense component stores use the same persistent resident identifier.
    std::array<Person, residents> identity;
    std::array<Needs, residents> needs;
    std::array<Motion, residents> motion;
    int active = -1;
    explicit Population(unsigned);
    static std::deque<int> route(const crown::District&, int, int);
    void step(const Campaign&, int, double, double);
    int closest(Point, double) const;
};
struct Travel {
    Streamer stream;
    Population people;
    quest::Body body;
    double velocityX = 0, velocityZ = 0, cam = 0, camY = 0, foot = 0;
    int near = 0;
    Travel(const World&, Campaign&, int);
    bool blocked(const Campaign&, Point) const;
    bool tick(World&, Campaign&, quest::Input, double);
    bool camp(World&, Campaign&);
    bool resolve(World&, Campaign&, bool);
    bool give(World&, Campaign&, int);
    void target(const World&, Campaign&, int);
};
} // namespace ashen
