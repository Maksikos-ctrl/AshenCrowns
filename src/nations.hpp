#pragma once
#include <array>
#include <string>
#include <vector>
namespace diet {
using Pair = std::array<int, 2>;
using Seven = std::array<int, 7>;
using Label = std::array<std::string, 3>;
struct Law {
    Label name;
    int revenue, liberty, knowledge, order, arms, bloc;
};
const std::vector<Law>& code();
struct District {
    int identity = -1, integration = 60, school = 18, jobless = 9;
    Seven people{};
};
struct Year {
    int pop = 0, cash = 0, stability = 0;
};
struct Realm {
    std::array<int, 10> laws{2, 2, 2, 2, 2, 2, 2, 2, 2, 2};
    Seven trust{60, 58, 56, 52, 61, 55, 50}, seats{15, 15, 14, 14, 14, 14, 14};
    int form = 0, center = 45, stability = 65, mandate = 50, school = 25, unemployed = 5,
        crime = 10, venality = 6, pending = -1, due = 0, backing = 0, cool = 0, result = 0,
        ayes = 0, pressure = 0, calm = 0, patron = -1, status = 0, against = -1, capital = -1,
        treasury = 360, levy = 80, births = 0, deaths = 0, moved = 0, mobility = 0, net = 0,
        appeals = 0, visits = 0, chief = 0, successor = 1, spouse = -1, generation = 1, age = 35;
    long long population = 0;
    std::vector<Year> history;
};
enum Pact { Trade = 1, Defence, Vassal, Protectorate, Union };
struct Accord {
    int a, b, kind, end;
};
struct Relative {
    int country, name, born, parent = -1, partner = -1, died = -1, talent = 0;
};
struct Politics {
    std::vector<Relative> kin;
    std::array<int, 9> head{}, heir{};

    std::array<Realm, 16> realm{};
    std::array<District, 240> district{};
    std::vector<Accord> pacts;
    int months = 0, approved = 0, failed = 0, coups = 0, revolutions = 0, civil = 0, leagues = 0,
        deals = 0, dynasties = 0, visits = 0, founder = -1, flag = 0, banner = 0, pattern = 0,
        independence = 0;
    std::string name;
    bool valid() const;
    bool bound(int a, int b) const;
    int support(int side) const;
};
int majority(const Realm&, int proposal);
int votes(const Realm&, int proposal, int bloc);
int benefit(const Realm&, int bill, int bloc);
std::array<int, 5> effects(const Realm&);
} // namespace diet
