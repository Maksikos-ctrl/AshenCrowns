#pragma once
#include <array>
#include <filesystem>
#include <string>
#include <vector>
struct World;
struct Campaign;
namespace lore {
using Text = std::array<std::string, 3>;
struct Scene {
    Text title, prose, left, right;
    int skill, threshold;
};
struct Tale {
    Text name;
    std::array<Scene, 3> scenes;
    std::array<Text, 3> finale;
};
struct Companion {
    std::string name;
    Text story, resolution;
    int job, ideal;
};
struct Order {
    Text name;
    int type, item, amount, reward, days, group;
};
struct Library {
    std::vector<Tale> tales;
    std::vector<Companion> people;
    std::vector<Order> contracts;
    std::vector<Text> jobs, skills, methods, foes, relics, goods, groups, questions;
};
const Library& library();
struct Entry {
    int day, year;
    Text line;
};
struct Bond {
    int trust = 0, talk = -1;
    bool sworn = false, party = false, romance = false;
};
struct Venture {
    int id = -1, town = 0, due = 0, base = 0;
};
struct Maze {
    int seed = 0, room = 0, hp = 0, foe = 0, pos = 14, origin = 0;
    bool keep = false;
    std::string tiles;
};
enum Action {
    Begin,
    Answer,
    Accept,
    Finish,
    Cancel,
    Talk,
    Invite,
    Court,
    Personal,
    Craft,
    Train,
    Enter,
    Move,
    Interact,
    Flee,
    Equip,
    Monument,
};
struct Book {
    int tale = -1, act = 0, score = 0, mask = 0, gate = 0, ending = -1, active = 0, expeditions = 0,
        completed = 0, relic = -1, legacy = 0, lastWork = -1, claimed = -1, serial = 0, patron = -1;
    std::array<int, 5> outcomes{};
    std::array<int, 7> social{};
    std::array<int, 6> favor{};
    std::array<int, 12> ranks{}, bag{}, made{};
    std::array<int, 50> found{};
    std::array<Bond, 24> bonds{};
    std::array<int, 4> history{};
    Venture order;
    Maze maze;
    std::vector<Entry> pages;
    bool valid() const;
    int bonus(int job) const;
    int points(const Campaign&) const;
    int taskValue(const Campaign&, int id) const;
    int check(const Campaign&) const;
    int party() const;
    bool ready(const Campaign&) const;
    std::array<Venture, 4> offers(const Campaign&, const World&) const;
    void note(const World&, Text);
    void day(Campaign&, World&);
    bool perform(Campaign&, World&, Action, int arg = 0, int arg2 = 0);
    void publish(const Campaign&, const World&, const std::filesystem::path&, int lang) const;
};
} // namespace lore
