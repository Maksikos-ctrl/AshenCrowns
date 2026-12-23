#pragma once
#include <array>
#include <string>
#include <vector>
namespace blood {
enum Rite {
    Crown,
    Wedding,
    Banquet,
    Funeral,
    Birth,
    Education,
    Pact,
    Secrets,
    Rebellion,
    Peace,
    Battle
};
struct Entry {
    int day, realm, kind, who, other, sovereign;
    std::string date, text;
};
struct Person {
    unsigned face = 0;
    int nature = 0, goal = 0, health = 90, strain = 10, school = -1, graduation = 0, contact = 0,
        claim = 0;
};
struct Bond {
    int first, second, affection;
};
struct Contest {
    int rival = -1, land = 0, rebels = 0, loyal = 0, turn = 0, due = 0, policy = 0;
};
struct Legacy {
    std::vector<Person> people;
    std::vector<Bond> bonds;
    std::vector<Entry> book;
    std::array<Contest, 6> wars{};
    std::array<int, 6> spy{}, feasts{};
};
} // namespace blood
