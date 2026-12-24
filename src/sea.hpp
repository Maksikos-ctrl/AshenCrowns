#pragma once
#include <array>
#include <string>
#include <vector>

namespace sea {
enum Order { Hunt, Move, Ram, Board, Douse, Hold };
enum Mission { Scout, Settle, Conquer, Freight };
struct Design {
    std::string name;
    int hull, crew, guns, speed, price, wood, iron, days;
};
struct Hull {
    int kind = 0, hp = 0, crew = 0, xp = 0;
};
struct Island {
    int owner = -1, population = 0, fort = 0, goods = 0, resource = 0, peace = 0;
    bool seen = false;
};
struct Fleet {
    std::vector<Hull> boats;
    int target = -1, eta = 0, mission = 0, build = -1, ready = 0, reserve = 15, admiral = 0,
        wins = 0, balance = 0;
    std::array<int, 2> fame{};
    long long purse = 500;
};
struct Unit {
    Hull boat;
    int side = 0, original = 0, aim = -1, order = Hunt, fire = 0, leak = 0, reload = 0, effect = 0,
        victim = -1, sunk = 0;
    double x = 0, z = 0, bearing = 0, dx = 0, dz = 0;
};
struct Engagement {
    std::vector<Unit> units;
    int attacker = 0, defender = 1, place = -1, steps = 0, result = -1, wind = 0, hits = 0,
        captured = 0;
    std::array<int, 2> rank{}, captain{};
    bool active() const {
        return place >= 0 && result < 0;
    }
    bool issue(int side, int i, int order, int target, double x = 0, double z = 0);
    void tick(const std::vector<Design>&);
};
struct Ocean {
    std::array<Island, 60> islands{};
    std::array<Fleet, 9> fleets{};
    Engagement clash;
    int settlements = 0, battles = 0, voyages = 0;
    bool charter = false;
    std::string bulletin;
};
int dist(int a, int b);
} // namespace sea
