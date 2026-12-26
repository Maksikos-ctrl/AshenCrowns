#pragma once
#include <string>
#include <array>
namespace oath {
struct House {
    int elder = 0, age = 38, heir = 1, youth = 12, generation = 1, ally = -1, levy = 50;
};
struct Record {
    // 0 sandbox, 1 narrative, 2..7 timed scenarios
    int mode = 0, chapter = 0, ending = 0, journeys = 0, projects = 0, visits = 0, deadline = 0,
        target = 0, outcome = 0, grace = 0, lesson = 0, highest = 0;
    std::array<int, 6> choices{};
    std::array<int, 50> earned{};
    std::array<House, 9> houses{};
    bool valid() const;
};
struct Rules {
    int bonus = 0, truce = 60;
    std::array<int, 6> goal{5, 4, 3, 2, 4, 2}, days{180, 120, 730, 1095, 730, 1460},
        grant{180, 40, 120, 200, 90, 160};
    bool read(const std::string&);
};
inline constexpr int thresholds[10][5] = {
    {1, 2, 3, 4, 6},     {1, 3, 5, 10, 25},   {1, 2, 5, 10, 20}, {1, 3, 5, 10, 20},
    {1, 5, 10, 30, 60},  {1, 3, 10, 30, 100}, {1, 2, 5, 10, 20}, {1, 5, 20, 50, 100},
    {1, 5, 10, 50, 100}, {1, 3, 5, 10, 25}};
} // namespace oath
