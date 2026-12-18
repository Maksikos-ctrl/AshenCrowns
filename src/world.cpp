#include "world.hpp"
#include <algorithm>
#include <fstream>
#include <json.hpp>
#include <stdexcept>
using J = nlohmann::json;
static J read(const std::string& f) {
    std::ifstream in(f);
    if (!in)
        throw std::runtime_error("Не найден " + f);
    return J::parse(in);
}
World::World(unsigned seed, const std::string& path) : rng(seed) {
    for (const auto& j : read(path + "factions.json")) {
        states.push_back({j.at("id"), j.at("name"), j.at("culture"), j.at("faith"), j.at("law"),
                          j.at("capital"), j.at("bonus"), j.at("gold"), 0,
                          (uint32_t)std::stoul(j.at("color").get<std::string>(), nullptr, 16)});
    }
    if (states.size() != 6 || states[0].id == states[1].id)
        throw std::runtime_error("Нужны шесть разных державы");
    for (const auto& j : read(path + "provinces.json")) {
        int owner = 0;
        while (owner < 5 && states[owner].id != j.at("owner").get<std::string>())
            ++owner;
        if (states[owner].id != j.at("owner").get<std::string>())
            throw std::runtime_error("Неизвестный владелец");
        Province p{j.at("name"),     j.at("resource"), j.at("terrain"),
                   j.at("building"), j.at("id"),       owner,
                   j.at("x"),        j.at("y"),        j.at("population"),
                   j.at("loyalty"),  j.at("rate")};
        if (p.id != int(lands.size() + 1) || p.rate < 5 || p.rate > 20 || p.pop < 1 ||
            p.pop > 10000000 || p.loyalty < 0 || p.loyalty > 100)
            throw std::runtime_error("Ошибка параметров провинции");
        lands.push_back(p);
    }
    if (lands.size() != 60)
        throw std::runtime_error("Для этой карты требуется 60 провинций");
    for (int i = 0; i < 6; ++i)
        if (lands.at(states[i].capital - 1).owner != i || states[i].bonus < 0 ||
            states[i].bonus > 100)
            throw std::runtime_error("Ошибка столицы или бонуса");
}
int World::tax(const Province& p) const {
    return int((1LL * p.pop * p.rate * (50 + p.loyalty) * (100 + states[p.owner].bonus) * weather *
                p.yieldPct) /
               1000000000000LL);
}
int World::forecast(int owner) const {
    int sum = 0;
    for (auto& p : lands)
        if (p.owner == owner)
            sum += tax(p);
    return sum;
}
bool World::set_rate(int actor, int id, int rate) {
    if (id < 1 || id > int(lands.size()) || rate < 5 || rate > 20 || lands[id - 1].owner != actor)
        return false;
    lands[id - 1].rate = rate;
    return true;
}
int World::days() const {
    static constexpr int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return lengths[month - 1] +
           (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
}
void World::tick() {
    ++elapsed;
    if (++day <= days())
        return;
    day = 1;
    if (++month > 12) {
        month = 1;
        ++year;
    }
    for (auto& f : states)
        f.last = 0;
    for (auto& p : lands) {
        p.last = tax(p);
        auto& f = states[p.owner];
        f.last += p.last;
        f.gold += p.last;
        p.loyalty = std::clamp(p.loyalty + (p.rate <= 8    ? 2
                                            : p.rate <= 11 ? 1
                                            : p.rate <= 15 ? -1
                                                           : -3),
                               0, 100);
        p.pop = std::clamp(p.pop + (p.loyalty >= 50 ? 1 : -1) * std::max(1, p.pop / 800) +
                               int(rng() % 9) - 4,
                           500, 10000000);
    }
    weather = 90 + int(rng() % 21);
}
