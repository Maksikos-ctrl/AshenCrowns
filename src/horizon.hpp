#pragma once
#include <array>
#include <string>
#include <vector>
struct Campaign;
struct World;
namespace blue {
using Name = std::array<std::string, 3>;
struct Plan {
    Name name;
    int hp, speed, guns, price, days, cargo, era;
};
const std::array<Plan, 12>& fleet();
struct Haven {
    int owner = -1, pop = 0, loyal = 75, goods = 0, stock = 0, wares = 0, works = 0;
    bool seen = false, dug = false;
};
enum Works { Port = 1, Light = 2, Yard = 4, Fort = 8, Mill = 16 };
enum Scene { Helm, Deck, Cabin, Shore, Fight, Board };
enum Action {
    Build,
    Travel,
    Foot,
    Return,
    Fish,
    Settle,
    Improve,
    Buy,
    Sell,
    Provision,
    Licence,
    Dig,
    Attack,
    Hook,
    Strike,
    Repair,
    Treat,
    Retreat,
    Recall,
    Salary,
    Recruit,
    Patrol
};
struct Mariner {
    int name = 0, job = 0, health = 100, spirit = 80, xp = 0;
};
struct Boat {
    double x = 0, z = 0, course = 0;
    int kind = 0, side = 0, hp = 0, canvas = 100, mast = 100, reload = 0, target = -1, flash = 0;
};
struct Sector {
    int id = -1;
    double x = 0, z = 0, radius = 0, reef = 0;
};
struct Passage {
    std::array<Haven, 240> land{};
    std::array<int, 6> funds{}, squad{}, holyUntil{};
    std::array<Mariner, 12> crew{};
    std::array<int, 6> hold{};
    std::vector<Boat> battle;
    unsigned salt = 0;
    int scene = Helm, kind = 1, food = 48, hull = 100, sails = 100, mast = 100, owned = 2,
        order = -1, ready = 0, home = -1, wins = 0, renown = 0, mutinies = 0, raids = 0, days = 0,
        patent = 0, catchDay = -1, foundations = 0, independent = 0, revenue = 0, merchants = 0,
        aiWars = 0, officer = 0, foe = 0, ticks = 0, hooked = -1, force = 0, signals = 0,
        harvest = 0, guard = 0, lastDuel = -1;
    double x = 0, z = 0, heading = 0, throttle = 0, clock = 0, pace = 0, walkerX = 0, walkerZ = 0,
           villain = 0, rest = 0;
    bool corsair = false;
    // Derived local terrain. Excluded from the save format.
    std::vector<Sector> tiles;
    int center = -1, loads = 0;
    void init(unsigned);
    void stream();
    Sector sector(int) const;
    int cell() const;
    int shore() const;
    int hands(int) const;
    int morale() const;
    int rank() const;
    int price(int) const;
    double wind() const;
    bool storm() const;
    bool valid() const;
    void month(Campaign&, World&);
    void muster(int);
    void exchange(Campaign&, World&);
    bool act(Campaign&, World&, Action, int arg = 0);
    bool step(Campaign&, World&, double dt, double turn, double ahead);
};
} // namespace blue
