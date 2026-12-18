#include "campaign.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
using namespace std;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            cerr << "Line " << __LINE__ << " " << #x << endl;                                      \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)

int main() {
    World w(158);
    Campaign g(158);
    g.start(w, 0);
    g.nextEvent = 2000;
    for (auto p : {pair{7, 8}, pair{8, 9}, pair{7, 6}, pair{14, 9}})
        g.near[p.first][p.second] = g.near[p.second][p.first] = true;
    auto original = g.ops.army[0];
    int wages = g.wagesFor(0);
    CHECK(g.splitArmy(w) && !g.splitArmy(w) && g.commandSecond);
    CHECK(g.wagesFor(0) == wages && g.second.food + g.ops.army[0].food == original.food);
    CHECK(g.mergeArmy(w) && !g.commandSecond && g.ops.army[0].men == original.men);
    CHECK(g.splitArmy(w) && g.march(w, 0, 8, true) && g.march(w, 0, 6));
    CHECK(!g.mergeArmy(w) && !g.march(w, 0, 8, true));
    g.day(w);
    saveGame("march09.json", w, g, {});
    auto copy = g;
    World other(89);
    ViewState v;
    loadGame("march09.json", other, copy, v);
    filesystem::remove("march09.json");
    for (int k = 0; k < 8; k++) {
        g.day(w);
        copy.day(other);
    }
    CHECK(g.second.pos == 8 && g.ops.army[0].pos == 6 && copy.second.pos == 8 &&
          copy.ops.army[0].pos == 6);
    CHECK(g.second.food == copy.second.food && g.wagesFor(0) == wages);
    CHECK(!g.mergeArmy(w) && !g.fortify(w, 9));
    auto gold = w.states[0].gold;
    int wood = g.towns[7].stock[1];
    CHECK(g.fortify(w, 8) && !g.fortify(w, 8) && w.states[0].gold == gold - 90 &&
          g.towns[7].stock[1] == wood - 8);
    CHECK(g.declare(w, 1) && g.fort(w, 9));
    auto defense = g;
    auto dw = w;
    CHECK(defense.invade(dw, 1, 8, 0) && defense.clash.siege && defense.clash.sides[0].corps == 1);
    auto enemyFood = defense.ops.army[1].food;
    defense.issue(1);
    defense.fight(dw, 1);
    CHECK(defense.ops.army[1].food == enemyFood - 3);
    defense.resolve(dw);
    CHECK(!defense.b.land && defense.ops.army[0].men == g.ops.army[0].men);
    auto first = g.ops.army[0].men;
    CHECK(g.march(w, 0, 9, true));
    for (int i = 0; i < 10 && !g.b.land; i++)
        g.day(w);
    CHECK(g.b.land == 9 && g.clash.sides[0].corps == 1 && g.b.men[0] == 70);
    auto blockade = g;
    auto bw = w;
    blockade.issue(1);
    blockade.resolve(bw);
    CHECK(!blockade.b.land && blockade.held.size() == 1 && blockade.clash.stores == 0);
    CHECK(blockade.ops.army[0].men == first && blockade.second.pos == 9 &&
          blockade.report.find("капитуляция") != string::npos);
    g.issue(2);
    g.fight(w, 2.4);
    CHECK(g.clash.ladders > 0);
    saveGame("siege09.json", w, g, {});
    loadGame("siege09.json", other, copy, v);
    filesystem::remove("siege09.json");
    CHECK(copy.clash.clock == g.clash.clock && copy.clash.siege && copy.clash.method == 2 &&
          copy.palisades == g.palisades);
    copy.resolve(other);
    for (int i = 0; i < 600 && g.b.land; i++)
        g.fight(w, .1);
    CHECK(!g.b.land && g.report == copy.report && g.troops == copy.troops && w.rng == other.rng &&
          g.ops.army[0].men == first);
    CHECK(g.fieldSize(0) + g.fieldSize(0, true) == g.troops[0]);
    auto guards = defense;
    auto gw = dw;
    guards.report.clear();
    guards.lost.clear();
    guards.offer = 0;
    guards.ops.army[0].pos = 6;
    guards.second.pos = 7;
    CHECK(guards.invade(gw, 1, 8, 0) && guards.clash.sides[0].corps == 2);
    auto pop = gw.lands[7].pop;
    int total = guards.troops[0];
    guards.resolve(gw);
    CHECK(guards.troops[0] == total && gw.lands[7].pop <= pop);
    for (int seed = 1; seed <= 36; seed++) {
        World z(seed);
        Campaign h(seed);
        h.start(z, 0);
        h.near[8][9] = h.near[9][8] = 1;
        CHECK(h.declare(z, 1));
        h.palisades[8] = false;
        CHECK(h.invade(z, 0, 9));
        h.clash.selected = 0;
        h.issue(2);
        h.clash.selected = 1;
        h.issue(1);
        auto& line = h.clash.sides[0].wings;
        CHECK(line[2].order == 0 && line[1].order == 1 && line[0].order == 2);
        h.fight(z, 5);
        CHECK(line[0].fatigue > line[1].fatigue);
        if (seed == 1) {
            line[0].morale = 0;
            int morale = line[1].morale;
            h.fight(z, .8);
            CHECK(line[1].morale <= morale - 12);
        }
        auto autoGame = h;
        auto world = z;
        h.resolve(z);
        for (int j = 0; j < 800 && autoGame.b.land; j++)
            autoGame.fight(world, .1);
        CHECK(!h.b.land && !autoGame.b.land && autoGame.troops == h.troops &&
              h.report == autoGame.report && world.rng == z.rng);
    }
    cout << "Two armies, local defense, sieges and three-wing combat passed\n";
}
