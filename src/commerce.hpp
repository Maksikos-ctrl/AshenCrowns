#pragma once
#include <array>
#include <string>
#include <vector>
namespace trade {
enum Good {
    Grain,
    Wood,
    Iron,
    Ore,
    Coal,
    Tools,
    Arms,
    Armour,
    Horses,
    Fish,
    Salt,
    Meat,
    Cheese,
    Wine,
    Silk,
    Spice,
    Jewels,
    Gold,
    Stone,
    Count
};
struct Ware {
    std::string name;
    int base;
};
using Basket = std::array<int, Count>;
struct Recipe {
    std::string name;
    int output, amount;
    std::vector<std::array<int, 2>> inputs;
};
struct Market {
    Basket stock{}, change{}, previous{};
    int shop = -1, level = 0, port = 0, made = 0;
};
struct Route {
    int from = 0, to = 0, good = 0, carrier = 0, days = 0, left = 0, cost = 0, units = 0, duty = 0,
        last = 0, partner = -1;
    bool sea = false, guard = false, repeat = false;
};
struct Estimate {
    int days = 0, risk = 0, duty = 0, cost = 0, sale = 0, units = 0;
    std::string reason;
};
struct Bank {
    int debt = 0, arrears = 0, banned = 0, inflation = 0, corruption = 3, tariff = 8;
    int interest = 0, leak = 0, reserve = 0, supply = 0, customs = 0, margin = 0, earned = 0,
        imports = 0, exports = 0;
    int failures = 0, attacks = 0, completed = 0, loans = 0, patron = 0;
    long long opening = 0;
    std::vector<int> history;
    std::vector<Route> lines;
};
struct Network {
    std::array<Bank, 6> banks{};
    std::array<Market, 60> markets{};
    std::array<int, 36> treaties{}, bans{}, blockades{};
    std::array<int, 3> share{30, 30, 30};
};
} // namespace trade
