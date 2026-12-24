#pragma once
#include <array>
#include <string>
#include <vector>
namespace age {
enum Work {
    Focus,
    Fund,
    Ascend,
    Road,
    Bridge,
    Water,
    Mill,
    Wonder,
    Mission,
    Accompany,
    Gifts,
    Pact,
    Post,
    Colony,
    Rangers,
    Battery,
    Journey,
    Camp,
    Dig,
    Lecture,
    Treat,
    Course
};
struct Tech {
    std::string title;
    int cost, era, also;
};
struct Nation {
    int era = 0, focus = 0, points = 0, plan = 0, voyage = -1, due = 0, project = -1, site = -1,
        months = 0, rifles = 0, guns = 0, funded = 0, returns = 0, invested = 0;
    bool aboard = false;
    std::array<int, 60> known{};
    std::array<int, 6> favor{}, treaty{};
    int count(int branch = -1) const;
    int next(int branch) const;
};
struct Coast {
    int master = -1, biome = 0, people = 0, seen = 0, posts = 0, yield = 0;
};
struct Borough {
    int road = 0, water = 0, bridge = 0, mill = 0, cloth = 0, powder = 0, made = 0;
};
struct Atlas {
    std::array<Nation, 6> nation{};
    std::array<Coast, 120> coast{};
    std::array<Borough, 60> city{};
    std::array<int, 8> wonders{};
    int migrants = 0, surveys = 0, colonies = 0, agreements = 0, destination = -1, arrival = 0,
        camped = 0, digs = 0, lastDig = -1, books = 0, thesis = 0, course = 0;
    std::string news;
};
} // namespace age
