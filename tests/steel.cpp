#include "campaign.hpp"
#include <iostream>
#include <filesystem>
#include <set>
#include <cmath>
#include <stdexcept>
using namespace std;
namespace fs = std::filesystem;
#define VERIFY(x)                                                                                  \
    do {                                                                                           \
        if (!(x))                                                                                  \
            throw runtime_error("steel line " + to_string(__LINE__) + " " #x);                     \
    } while (false)
int main(int argc, char** argv) {
    VERIFY(argc == 2);
    World w(847);
    Campaign g(847);
    ViewState v;
    fs::copy_file(argv[1], "legacy20.json", fs::copy_options::overwrite_existing);
    fs::remove("legacy20.json.v20");
    loadGame("legacy20.json", w, g, v);
    auto& s = g.steel;
    VERIFY(g.trek.affinity[33] == 14 && g.trek.mounted && g.oathbook.chapter == 2 && s.valid() &&
           s.merit == 0);
    w.states[0].gold = 50000;
    set<string> names;
    for (int k = 0; k < 5; k++) {
        for (int i = 0; i < forge::sizes[k]; i++) {
            auto item = forge::design(k, i);
            auto cash = w.states[0].gold;
            VERIFY(names.insert(item.name).second);
            VERIFY(g.outfit(w, k, i, 0) && cash - w.states[0].gold == item.cost &&
                   s.protection(k) == item.power);
            VERIFY(g.outfit(w, k, i, 0) && cash - w.states[0].gold == item.cost);
        }
        VERIFY(!g.outfit(w, k, forge::sizes[k], 0));
    }
    VERIFY(names.size() == 143 && s.valid());
    s.wear(0, 100);
    VERIFY(!s.protection(0) && !g.outfit(w, 0, 59, 2));
    VERIFY(g.outfit(w, 0, 59, 1) && g.outfit(w, 0, 59, 2) && s.grade[59] == 2);
    s.defend(true, .1);
    VERIFY(!s.receive(28, 0, -1, true, 0) && s.parries == 1);
    int rip = s.strike(5, -1, 50, 5);
    VERIFY(s.counters == 1 && s.combo == 1 && s.riposte == 0);
    int two = s.strike(5, 1, 50, 5), three = s.strike(5, 0, 50, 5);
    VERIFY(s.combo == 3 && three > two && rip > three);
    s.defend(true, .4);
    VERIFY(s.receive(45, 2, 1, true, 0) > 0 && s.wounds[2] && s.parries == 1);
    s.defend(false, 2);
    VERIFY(!s.combo);
    s.merit = 900;
    VERIFY(s.rank() == 9);
    int town = w.states[0].capital - 1;
    g.stock(town, trade::Grain) = 12;
    g.ops.army[0].food = 20;
    VERIFY(g.muster(w, false) && !g.muster(w, false) && g.ops.army[0].food == 39 &&
           g.stock(town, trade::Grain) == 8);
    saveGame("legacy20.json", w, g, v);
    VERIFY(fs::file_size("legacy20.json.v20") == fs::file_size(argv[1]));
    Campaign h;
    World other(72);
    loadGame("legacy20.json", other, h, v);
    VERIFY(h.steel.grade == s.grade && h.steel.counters == 1 && h.steel.rank() == 9 &&
           h.trek.affinity[33] == 14);
    h.steel.elite = true;
    VERIFY(h.muster(other, true) && h.road.body.horse && h.road.trial);
    h.road.foeZ = h.road.body.z + 1.3;
    h.road.foeTime = .08;
    h.road.gear = 0;
    quest::Input block;
    block.guard = true;
    block.direction = h.steel.wind - 1;
    h.stride(other, block, .11);
    VERIFY(h.steel.parries == 2);
    quest::Input swing;
    swing.attack = true;
    h.stride(other, swing, .05);
    VERIFY(h.steel.counters == 2);
    forge::State wall;
    wall.target = 1;
    wall.bombard(tactics::Firepot, 10, 1);
    for (int j = 2; j <= 4; j++)
        wall.bombard(tactics::Ballista, 1, j);
    VERIFY(wall.masonry[1] < 87 && (wall.fire[0] || wall.fire[2]));
    for (int j = 5; j < 15; j++)
        wall.bombard(tactics::Ballista, 15, j);
    VERIFY(wall.masonry[1] == 0 && wall.valid());
    s.line[0].action = 100;
    VERIFY(!s.valid());
    s.line[0] = {};
    w=World(847);g=Campaign(847);g.start(w,0);
    g.near[8][9] = g.near[9][8] = true;
    VERIFY(g.declare(w, 1));
    for (int a : {0, 1}) {
        g.troops[a] = 2500;
        g.ops.army[a].men = {250, 800, 600, 500, 350};
        g.sync(a);
    }
    g.palisades[8] = false;
    w.lands[8].building = "Мельница";
    w.lands[8].terrain = "Леса";
    VERIFY(g.invade(w, 0, 9));
    g.fight(w, 6.);
    VERIFY(g.b.land && g.steel.line[0].target >= 96);
    saveGame("lines.json", w, g, v);
    loadGame("lines.json", other, h, v);
    VERIFY(h.steel.line[0].target == s.line[0].target);
    g.resolve(w);
    h.resolve(other);
    VERIFY(g.staff.last.losses == h.staff.last.losses && g.victor == h.victor);
    cout << "143 designs, migration, parry, riposte, camp, tournament, fire, parallel replay "
            "passed\n";
    for (int type = 0; type < 6; type++) {
        double light = 0, heavy = 0, low = 1e6, high = 0;
        for (int i = type * 10; i < type * 10 + 10; i++) {
            auto item = forge::design(0, i);
            forge::State set;
            set.selected[0] = i;
            set.grade[i] = 1;
            set.durability[i] = 100;
            auto& base = g.weapons[type];
            double cd = base.delay * (.9 + .028 * item.weight);
            double a = set.strike(type, 0, base.damage, 4) / cd;
            double b = set.strike(type, 0, base.damage, 20) / cd;
            VERIFY(a >= b && b > 0 && a < 150);
            light += a;
            heavy += b;
            low = min(low, b);
            high = max(high, b);
        }
        cout << g.weapons[type].name << " light=" << light / 10 << " heavy=" << heavy / 10
             << " min=" << low << " max=" << high << endl;
    }
}
