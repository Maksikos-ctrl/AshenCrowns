#pragma once
#include <array>
#include <string>
#include <vector>
namespace quest {
enum Place { Map, TownWalk, Front };
enum Skill { Blade, Heavy, Shot, Riding, Stride, Command, Speech, Barter, Heal, Craft };
enum Act {
    Visit,
    Enlist,
    Leave,
    Enter,
    Mount,
    Equip,
    Buy,
    Accept,
    Submit,
    Contest,
    Rest,
    Rescue,
    Threat,
    Order,
    Decline
};
struct Weapon {
    std::string name;
    int skill, damage, energy;
    double range, delay;
};
struct Input {
    double forward = 0, right = 0, turn = 0;
    bool run = false, jump = false, attack = false, guard = false;
    int direction = 0;
};
struct Body {
    double x = 0, z = -12, y = 0, vy = 0, yaw = 0, cycle = 0, stamina = 100, cool = 0, struck = 0,
           hit = 0, pace = 0;
    bool horse = false, block = false;
    int swing = 0;
};
struct Story {
    Body body;
    int mode = 0, place = -1, room = -1, gear = 0, bag = 1 | 4 | 8 | 64, worn = 64, health = 100,
        rep = 0, xp = 0, level = 1, wound = 0, captive = 0, job = 0, origin = -1, target = -1,
        deadline = 0, reward = 0, completed = 0, nextJob = 0, trial = 0, round = 0, duels = 0,
        nextTrial = 0, kills = 0, trophies = 0, arrows = 24, foeHP = 0, supplies = 0;
    bool served = false, fallen = false;
    double foeX = 0, foeZ = 0, foeTime = 0, miles = 0, clock = 0, orderTime = 0;
    std::array<int, 10> skill{8, 5, 6, 8, 7, 5, 7, 4, 4, 3};
    std::string notice;
    double show = 0;
    void tell(std::string);
    void learn(int, int);
    bool valid() const;
};
struct House {
    double x, z, w, d;
    int type;
};
struct Walker {
    double x, z;
    int id;
};
std::vector<House> district(unsigned seed, int rank);
std::vector<Walker> walkers(int site, int rank, double hour);
struct Fighter {
    double x, z;
    int side, lane, kind, id, row;
};
} // namespace quest
