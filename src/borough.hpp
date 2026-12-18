#pragma once
#include <array>
#include <vector>
#include <string>

namespace borough {
constexpr int width = 7, cells = width * width, gate = 27;
enum Kind {
    Empty = -1,
    Road,
    House,
    Farm,
    Timber,
    Mine,
    Mill,
    Bakery,
    Smith,
    Market,
    Well,
    Hospital,
    Inn,
    Count
};
struct Plan {
    std::string name, job;
    int gold, wood, iron, days, capacity;
    std::string effect;
};
struct Lot {
    int kind = Empty, until = 0, staff = 0;
};
struct Ward {
    std::array<Lot, cells> lots;
    int flour = 0, bread = 0, tools = 0, mood = 65, surplus = 0, unrest = 0;
};
struct Report {
    int crews = 0, used = 0, homes = 0, water = 0, heat = 0, fed = 0, families = 0, profit = 0,
        comfort = 0, buildings = 0, rank = 0;
    bool clinic = false;
    std::array<int, 3> delta{};
    std::array<int, cells> batches{};
};
bool linked(const Ward&, int);
bool valid(const Ward&, const std::vector<Plan>&);
} // namespace borough
