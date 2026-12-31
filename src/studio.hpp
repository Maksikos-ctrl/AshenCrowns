#pragma once
#include <array>
#include <string>
#include <vector>
#include <memory>
#include <filesystem>
struct Campaign;
struct World;
namespace studio {
using std::string;
constexpr int width = 90, height = 66, cells = width * height;
struct Nation {
    string name, culture, house, ruler, child;
    int capital, color, accent, symbol, pattern, form, rite, age, face, gold;
    std::vector<int> laws, skills;
};
struct Node {
    string title, body, left, right, script;
    int next, other, skill, need, quest, amount, gold, loyalty;
};
struct Province {
    string name;
    int owner, pop, resource, port, fort;
    std::vector<int> lots;
};
struct Item {
    string name;
    int power, price;
};
struct Recipe {
    string name;
    int input, cost, output, amount;
};
struct Project {
    string id, name, texture, music, effect;
    int seed, player, ships, enemy, army, foes, trigger;
    std::vector<int> regions, terrain;
    std::vector<Nation> realms;
    std::vector<Province> places;
    std::vector<string> faiths;
    std::vector<Item> units, boats, arms, goods;
    std::vector<Recipe> recipes;
    std::vector<Node> nodes;
    std::vector<std::vector<int>> mesh;
};
struct Pack {
    string name, body, error;
    bool selected = false;
};
struct Session {
    std::shared_ptr<const Project> project;
    string source;
    int node = 0, base = 0;
    bool alert = false;
};
Session rebuild(const Project&);
Session compile(const std::vector<string>&);
std::vector<Pack> scan(const std::filesystem::path&);
void launch(Campaign&, World&, const Session&);
void rebind(Campaign&, World&);
int progress(const Campaign&, int);
bool choose(Campaign&, World&, int);
bool battle(Campaign&, World&);
int evaluate(const string&, int, int, int);
} // namespace studio
