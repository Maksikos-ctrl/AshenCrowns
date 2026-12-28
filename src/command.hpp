#pragma once
#include <array>
#include <vector>
#include <string>
namespace tactics {
constexpr int limit = 2500;
enum Shape { Line, Wedge, Box, Shields };
enum Mode { Advance, March, Hold, Pursue, Withdraw };
enum Machine { Ram, Trebuchet, Catapult, Tower, Ballista, Firepot };
struct Band {
    double x = 0, z = 0, fromX = 0, fromZ = 0, goalX = 0, goalZ = 0;
    int mode = Advance, shape = Line, target = -1;
};
struct Service {
    int soldier = -1, xp = 0, wins = 0, wounded = 0, jailer = -1;
    std::string title() const;
};
struct Record {
    int land = 0, winner = -1, rounds = 0, captured = 0;
    bool streets = false;
    std::array<int, 6> losses{}, leaders{}, survivors{};
};
struct Staff {
    std::array<int, 6> commander{-1, -1, -1, -1, -1, -1};
    std::array<std::array<int, 6>, 6> cells{};
    std::vector<Service> officers;
    Record last;
    std::array<int, 6> victories{}, fallen{};
};
struct FieldOrders {
    std::array<std::array<Band, 3>, 6> bands{};
    int machine = Ram, tower = 0, movement = 0, section = 0;
    bool streets = false;
    unsigned terrain = 0;
    double width = 0, relief = 0, woods = 0;
    double elevation(double x, double z) const;
    bool forest(double x, double z) const;
};
} // namespace tactics
