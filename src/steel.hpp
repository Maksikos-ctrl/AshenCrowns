#pragma once
#include <array>
#include <string>
namespace forge {
constexpr std::array<int, 5> sizes{60, 40, 15, 20, 8};
constexpr std::array<int, 5> offset{0, 60, 100, 115, 135};
enum Slot { Weapon, Coat, Shield, Helm, Horse };
struct Item {
    std::string name;
    int power, penetration, weight, cost;
};
Item design(int slot, int id);
struct Agent {
    int life = 100, energy = 100, nerve = 100, action = 0, target = -1;
    double forward = 0, side = 0;
};
struct State {
    std::array<int, 5> selected{-1, -1, -1, -1, -1};
    // zero durability with no grade is an unowned design. Broken weapons retain their grade.
    std::array<int, 143> durability{}, grade{};
    std::array<int, 4> wounds{};
    int merit = 0, nextCamp = 0, combo = 0, lastDir = 0, wind = 0, zone = 0, lastDamage = 0,
        parries = 0, counters = 0;
    bool elite = false;
    double chain = 0, guard = 0, riposte = 0, impulse = 0, momentum = 0;
    std::array<Agent, 192> line{};
    std::array<int, 7> masonry{100, 100, 100, 100, 100, 100, 100}, fire{};
    int target = 3;
    int rank() const;
    std::string title() const;
    bool valid() const;
    int index(int slot) const;
    int protection(int slot) const;
    void wear(int slot, int loss);
    void defend(bool block, double dt);
    int receive(int hit, int incoming, int stance, bool block, int armor);
    int strike(int gear, int dir, int base, int resistance);
    void bombard(int engine, int damage, int watch);
};
} // namespace forge
