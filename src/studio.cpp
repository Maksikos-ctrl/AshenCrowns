#include <climits>
#include "campaign.hpp"
#include <json.hpp>
#include <algorithm>
#include <set>
#include <fstream>
#include <cstdlib>
#include <limits>
extern "C" {
#include <lua/lua.h>
#include <lua/lauxlib.h>
}
namespace studio {
using namespace std;
namespace fs = std::filesystem;
using J = nlohmann::json;
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Nation, name, culture, house, ruler, child, capital, color,
                                   accent, symbol, pattern, form, rite, age, face, gold, laws,
                                   skills)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Node, title, body, left, right, script, next, other, skill, need,
                                   quest, amount, gold, loyalty)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Province, name, owner, pop, resource, port, fort, lots)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Item, name, power, price)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Recipe, name, input, cost, output, amount)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Project, id, name, texture, music, effect, seed, player, ships,
                                   enemy, army, foes, trigger, regions, terrain, realms, places,
                                   faiths, units, boats, arms, goods, recipes, nodes, mesh)
static void require(bool test, const string& reason) {
    if (!test)
        throw runtime_error(reason);
}
// The host never registers libraries. Only the three numeric inputs enter each fresh VM.
static void* allocate(void* ud, void* p, size_t old, size_t bytes) {
    auto& used = *static_cast<size_t*>(ud);
    if (!p)
        old = 0;
    if (!bytes) {
        used -= old;
        free(p);
        return nullptr;
    }
    if (bytes > 262144 - used + old)
        return nullptr;
    void* q = realloc(p, bytes);
    if (q)
        used = used - old + bytes;
    return q;
}
static void stop(lua_State* l, lua_Debug*) {
    luaL_error(l, "instruction budget");
}
int evaluate(const string& code, int gold, int level, int day) {
    if (code.empty())
        return 0;
    require(code.size() <= 2048 && code.find('\0') == string::npos, "Lua size");
    size_t used = 0;
    unique_ptr<lua_State, decltype(&lua_close)> vm(lua_newstate(allocate, &used), lua_close);
    auto* L = vm.get();
    require(L, "Lua VM");
    for (auto [key, v] : {pair{"gold", gold}, pair{"level", level}, pair{"day", day}}) {
        lua_pushinteger(L, v);
        lua_setglobal(L, key);
    }
    lua_sethook(L, stop, LUA_MASKCOUNT, 20000);
    require(luaL_loadbufferx(L, code.data(), code.size(), "rule", "t") == LUA_OK, "Lua syntax");
    require(lua_pcall(L, 0, 1, 0) == LUA_OK && lua_isinteger(L, -1), "Lua result / limit");
    auto v = lua_tointeger(L, -1);
    require(v >= -300 && v <= 300, "Lua reward");
    return int(v);
}
static J parse(const string& raw) {
    require(!raw.empty() && raw.size() <= 2097152, "JSON size");
    int count = 0;
    vector<set<string>> keys;
    auto j = J::parse(raw, [&](int depth, J::parse_event_t ev, J& item) {
        require(depth <= 15 && ++count <= 65000, "JSON complexity");
        if (ev == J::parse_event_t::object_start)
            keys.emplace_back();
        if (ev == J::parse_event_t::key)
            require(keys.back().insert(item.get<string>()).second, "duplicate key");
        if (ev == J::parse_event_t::object_end)
            keys.pop_back();
        if (ev == J::parse_event_t::value && item.is_number())
            require(item.is_number_integer() && abs(item.get<double>()) <= 2000000000.,
                    "integer expected");
        return true;
    });
    require(j.is_object() && j.at("schema") == 1, "schema");
    return j;
}
static void label(const string& s, size_t len = 66) {
    require(!s.empty() && s.size() <= len &&
                none_of(s.begin(), s.end(), [](unsigned char c) { return c < 32 || c == 127; }),
            "text size / control");
}
static void range(int x, int a, int b) {
    require(a <= x && x <= b, "range " + to_string(x));
}
static void list(const vector<int>& v, int size, int a, int b) {
    require(int(v.size()) == size, "array size");
    for (int x : v)
        range(x, a, b);
}
static void asset(const string& hex, size_t limit, size_t div) {
    require(hex.size() <= limit && hex.size() % div == 0 &&
                hex.find_first_not_of("0123456789abcdef") == string::npos,
            "media");
}
static void validate(const Project& p) {
    label(p.name, 100);
    range(p.seed, 1, 1999999999);
    range(p.player, 0, 5);
    range(p.enemy, 0, 5);
    require(p.enemy != p.player, "opponent");
    range(p.ships, 2, 100);
    range(p.army, 40, 1200);
    range(p.foes, 40, 1200);
    range(p.trigger, 0, 36500);
    list(p.regions, cells, 0, 60);
    list(p.terrain, cells, 0, 6);
    require(p.realms.size() == 6 && p.places.size() == 60 && p.faiths.size() == 5, "world size");
    for (auto& f : p.faiths)
        label(f);
    int counts[61] = {};
    for (int i = 0; i < cells; i++) {
        require((p.regions[i] == 0) == (p.terrain[i] == 0), "ocean");
        counts[p.regions[i]]++;
    }
    for (int i = 0; i < 60; i++) {
        auto& a = p.places[i];
        label(a.name);
        range(a.owner, 0, 5);
        range(a.pop, 1000, 80000);
        range(a.port, 0, 2);
        range(a.fort, 0, 1);
        range(a.resource, 0, 18);
        require(counts[i + 1] >= 4, "missing province " + to_string(i + 1));
        list(a.lots, 121, 0, 45);
        require(a.lots[60] == 1, "central road");
    }
    for (int i = 0; i < 6; i++) {
        auto& a = p.realms[i];
        for (auto* s : {&a.name, &a.house, &a.ruler, &a.child, &a.culture})
            label(*s, 52);
        range(a.capital, 0, 59);
        require(p.places[a.capital].owner == i, "capital " + to_string(i + 1));
        range(a.color, 0, 0xffffff);
        range(a.accent, 0, 0xffffff);
        range(a.symbol, 0, 3);
        range(a.pattern, 0, 3);
        range(a.form, 0, 7);
        range(a.rite, 0, 4);
        range(a.age, 26, 70);
        range(a.face, 1, 999999);
        range(a.gold, 150, 50000);
        list(a.laws, 10, 0, 5);
        list(a.skills, 5, 1, 20);
    }
    auto items = [](auto& v, size_t n, int power) {
        require(v.size() == n, "catalog size");
        for (auto& x : v) {
            label(x.name);
            range(x.price, 1, 500);
            range(x.power, 1, power);
        }
    };
    items(p.units, 5, 50);
    items(p.boats, 5, 80);
    items(p.arms, 6, 150);
    items(p.goods, 19, 100);
    require(p.recipes.size() == 15, "production");
    for (auto& a : p.recipes) {
        label(a.name);
        range(a.input, -1, 18);
        range(a.output, 0, 18);
        range(a.amount, 1, 40);
        range(a.cost, 1, 40);
        require(a.input != a.output, "circular recipe");
    }
    range(int(p.nodes.size()), 1, 48);
    vector<bool> seen(p.nodes.size());
    seen[0] = true;
    for (int i = 0; i < int(p.nodes.size()); i++) {
        auto& a = p.nodes[i];
        label(a.title, 110);
        label(a.body, 560);
        label(a.left, 94);
        label(a.right, 94);
        require(seen[i], "unreachable node " + to_string(i + 1));
        for (int j : {a.next, a.other})
            if (j != -1) {
                range(j, i + 1, int(p.nodes.size()) - 1);
                seen[j] = true;
            }
        range(a.quest, 0, 5);
        range(a.amount, 0, 100);
        range(a.gold, -300, 300);
        range(a.loyalty, -20, 20);
        range(a.skill, 0, 9);
        range(a.need, 0, 100);
        evaluate(a.script, p.realms[p.player].gold, 1, 0);
    }
    asset(p.texture, 24576, 6);
    require(p.texture.empty() || p.texture.size() == 24576, "texture 64");
    asset(p.music, 1323000, 4);
    asset(p.effect, 176400, 4);
    require(p.mesh.size() <= 900 && p.mesh.size() % 3 == 0, "mesh");
    for (auto& a : p.mesh)
        list(a, 3, -1000, 1000);
}
Session rebuild(const Project& p) {
    J doc=p;
    doc["schema"]=1;
    doc["needs"]=J::array();
    return compile({doc.dump()});
}
Session compile(const vector<string>& stack) {
    require(!stack.empty() && stack.size() <= 16, "select world");
    set<string> ids, writes;
    J merged;
    for (auto& raw : stack) {
        auto m = parse(raw);
        string id = m.at("id");
        label(id, 40);
        require(!ids.count(id), "duplicate id");
        require(m.at("needs").is_array() && m.at("needs").size() <= 15, "dependencies");
        for (auto& k : m.at("needs"))
            require(ids.count(k.get<string>()), "dependency / order");
        ids.insert(id);
        if (!merged.is_object()) {
            require(m.at("needs").empty() && !m.contains("patch"), "world first");
            merged = m;
        } else {
            auto& edits = m.at("patch");
            require(edits.is_object() && !edits.empty(), "patch");
            for (auto& [key, v] : edits.items()) {
                require(merged.contains(key) && key != "schema" && key != "id" && key != "needs",
                        "unknown section");
                require(writes.insert(key).second, "conflict " + key.substr(0, 30));
                merged[key] = v;
            }
        }
    }
    auto project = make_shared<Project>(merged.get<Project>());
    validate(*project);
    J clean = *project;
    clean["schema"] = 1;
    clean["needs"] = J::array();
    Session s;
    s.project = project;
    s.source = clean.dump();
    require(s.source.size() <= 2097152, "merged size");
    return s;
}
vector<Pack> scan(const fs::path& dir) {
    vector<Pack> files;
    if (!fs::is_directory(dir) || fs::is_symlink(dir))
        return files;
    size_t budget = 16777216;
    for (auto& f : fs::directory_iterator(dir)) {
        if (files.size() >= 32)
            break;
        if (f.path().extension() != ".json" || f.is_symlink() || !f.is_regular_file())
            continue;
        Pack o;
        try {
            auto len = f.file_size();
            require(len <= 2097152 && len > 0 && len <= budget, "size");
            budget -= len;
            o.body.resize(len);
            ifstream in(f.path(), ios::binary);
            require(bool(in.read(o.body.data(), len)), "read");
            auto data = parse(o.body);
            string id = data.at("id");
            label(id, 40);
            string name = data.value("name", id);
            label(name, 100);
            o.name = (data.contains("patch") ? "+ " : "") + name;
        } catch (...) {
            o.error = "Invalid JSON";
            o.name = "! Invalid JSON #" + to_string(files.size() + 1);
            o.body.clear();
        }
        files.push_back(std::move(o));
    }
    sort(files.begin(), files.end(), [](auto& a, auto& b) { return a.name < b.name; });
    return files;
}
static void catalogs(Campaign& g, const Project& p) {
    for (int i = 0; i < 5; i++) {
        g.units[i].name = p.units[i].name;
        g.units[i].price = p.units[i].price;
        g.units[i].power = p.units[i].power;
        g.designs[i].name = p.boats[i].name;
        g.designs[i].price = p.boats[i].price;
        g.designs[i].guns = p.boats[i].power;
        g.creeds[i].name = p.faiths[i];
    }
    for (int i = 0; i < 6; i++) {
        g.weapons[i].name = p.arms[i].name;
        g.weapons[i].damage = p.arms[i].power;
    }
    for (int i = 0; i < 19; i++)
        g.wares[i] = {p.goods[i].name, p.goods[i].price};
    for (int i = 0; i < 15; i++) {
        auto& a = p.recipes[i];
        g.recipes[i] = {a.name, a.output, a.amount, {}};
        if (a.input >= 0)
            g.recipes[i].inputs.push_back({a.input, a.cost});
    }
}
void rebind(Campaign& g, World& w) {
    auto& p = *g.workshop.project;
    catalogs(g, p);
    for (int i = 0; i < 6; ++i)
        g.houses.at(2 * i) = p.realms[i].house;
    for (auto& row : g.near)
        fill_n(row, 61, false);
    for (int i = 0; i < cells; i++) {
        int a = p.regions[i];
        if (!a)
            continue;
        for (int k : {1, width})
            if (i + k < cells && (k != 1 || i % width < width - 1)) {
                int b = p.regions[i + k];
                if (b && a != b)
                    g.near[a][b] = g.near[b][a] = true;
            }
    }
    for (int i = 0; i < 6; i++)
        w.states[i].faith = p.faiths[g.church.synods[i].rite];
}
void launch(Campaign& g, World& w, const Session& s) {
    require(bool(s.project), "empty");
    auto& p = *s.project;
    g = Campaign(p.seed);
    w = World(p.seed);
    g.workshop = s;
    catalogs(g, p);
    for (int i = 0; i < 6; i++) {
        auto& a = p.realms[i];
        auto& r = w.states[i];
        r.name = a.name;
        r.culture = a.culture;
        r.faith = p.faiths[a.rite];
        r.capital = a.capital + 1;
        r.color = a.color;
        g.houses[2 * i] = a.house;
        auto& k = g.leaders[2 * i];
        k.name = a.ruler;
        k.age = a.age;
        copy_n(a.skills.begin(), 5, k.skills.begin());
    }
    const string terrain[] = {"", "Луга", "Лес", "Горы", "Степь", "Река", "Побережье"};
    for (int i = 0; i < 60; i++) {
        auto& a = p.places[i];
        auto& r = w.lands[i];
        r.name = a.name;
        r.owner = a.owner;
        r.pop = a.pop;
        r.resource = p.goods[a.resource].name;
        int x = 0, y = 0, n = 0, best = INT_MAX, cell = 0;
        for (int k = 0; k < cells; k++)
            if (p.regions[k] == i + 1) {
                x += k % width;
                y += k / width;
                n++;
            }
        for (int k = 0; k < cells; k++)
            if (p.regions[k] == i + 1) {
                int d = abs(x - (k % width) * n) + abs(y - (k / width) * n);
                if (d < best) {
                    best = d;
                    cell = k;
                }
            }
        r.x = cell % width * 12 + 6;
        r.y = cell / width * 12 + 6;
        r.terrain = terrain[p.terrain[cell]];
        g.towns[i].name = a.name;
    }
    g.start(w, p.player * 2);
    g.workshop = s;
    for (int i = 0; i < 6; i++) {
        auto& a = p.realms[i];
        auto& state = g.council.realm[i];
        copy_n(a.laws.begin(), 10, state.laws.begin());
        state.form = a.form;
        w.states[i].gold = a.gold;
        g.church.synods[i].rite = a.rite;
        g.court[6 * i + 2].name = a.child;
        g.bloodline.people[6 * i].face = a.face;
        if (i == p.player || i == p.enemy) {
            g.troops[i] = i == p.player ? p.army : p.foes;
            g.ops.army[i].men.fill(0);
        }
    }
    for (auto& army : g.ops.army)
        army.men.fill(0);
    g.deploy(w);
    for (int i = 0; i < 60; i++) {
        auto& a = p.places[i];
        auto& m = g.exchangeHouse.markets[i];
        m.port = a.port;
        g.stock(i, a.resource) = min(100, g.stock(i, a.resource) + 16);
        g.palisades[i] = a.fort;
        g.church.places[i].rite = p.realms[a.owner].rite;
        g.church.places[i].culture = a.owner;
        for (int j = 0; j < 121; j++)
            g.domain.towns[i].lots[j] = {a.lots[j], a.lots[j] > 1 ? 1 : 0};
        if (a.lots.end() != find(a.lots.begin(), a.lots.end(), 5)) {
            m.shop = i % 15;
            m.level = 1;
        }
    }
    rebind(g, w);
    g.workshop.alert = p.trigger == 0;
    g.note(w, p.name);
}
int progress(const Campaign& g, int q) {
    switch (q) {
    case 1:
        return g.book.completed;
    case 2:
        return g.book.expeditions;
    case 3:
        return g.passage.merchants;
    case 4:
        return g.road.duels;
    case 5:
        return g.passage.wins;
    default:
        return 0;
    }
}
bool choose(Campaign& g, World& w, int which) {
    auto& s = g.workshop;
    if (!s.project || s.node < 0 || which < 0 || which > 1 || g.finished ||
        w.elapsed < s.project->trigger)
        return false;
    auto& a = s.project->nodes.at(s.node);
    if (a.quest && progress(g, a.quest) - s.base < a.amount)
        return false;
    if (!which && g.road.skill[a.skill] + g.book.bonus(a.skill) < a.need)
        return false;
    auto& state = w.states[g.player];
    int delta = 0;
    if (!which)
        delta =
            a.gold + evaluate(a.script, int(min(10000000LL, state.gold)), g.road.level, w.elapsed);
    if (state.gold + delta < 0)
        return false;
    state.gold += delta;
    if (!which) {
        g.road.learn(a.skill, 75);
        for (auto& r : w.lands)
            if (r.owner == g.player)
                r.loyalty = clamp(r.loyalty + a.loyalty, 0, 100);
    }
    string text = a.title + " · " + (which ? a.right : a.left);
    g.note(w, text);
    g.book.note(w, {text, text, text});
    s.node = which ? a.other : a.next;
    s.base = s.node < 0 ? 0 : progress(g, s.project->nodes[s.node].quest);
    s.alert = false;
    return true;
}
bool battle(Campaign& g, World& w) {
    if (!g.workshop.project || g.b.land || g.war || g.event >= 0 || !g.report.empty())
        return false;
    int target = g.workshop.project->enemy;
    for (auto& land : w.lands)
        if (land.owner == target && g.border(w, g.player, land.id)) {
            auto draft = make_unique<Campaign>(g);
            World trial = w;
            if (!draft->declare(trial, target) || !draft->invade(trial, g.player, land.id))
                return false;
            w = std::move(trial);
            g = std::move(*draft);
            return true;
        }
    return false;
}
} // namespace studio
