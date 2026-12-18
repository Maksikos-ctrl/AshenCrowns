#pragma once
#include <cstdint>
#include <random>
#include <string>
#include <vector>
struct Faction {
    std::string id, name, culture, faith, law;
    int capital, bonus;
    long long gold, last = 0;
    uint32_t color;
};
struct Province {
    std::string name, resource, terrain, building;
    int id, owner, x, y, pop, loyalty, rate, last = 0, yieldPct = 100;
};
struct World {
    std::vector<Faction> states;
    std::vector<Province> lands;
    std::mt19937 rng;
    int year = 847, month = 5, day = 12, elapsed = 0;
    int weather = 100;
    explicit World(unsigned seed, const std::string& path = "data/");
    int tax(const Province&) const;
    int forecast(int owner) const;
    bool set_rate(int actor, int id, int rate);
    void tick();
    int days() const;
};
struct Clock {
    bool paused = true;
    int speed = 1;
    double fraction = 0;
    void advance(World& w, double seconds) {
        if (paused)
            return;
        fraction += seconds * (1 << (speed - 1));
        while (fraction >= 1) {
            w.tick();
            fraction -= 1;
        }
    }
};
