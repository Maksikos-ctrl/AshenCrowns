#include "campaign.hpp"
#include <filesystem>
#include <iostream>
#include <numeric>
using namespace std;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            cerr << "Line " << __LINE__ << ": " << #x << endl;                                     \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)
int main() {
    World w(40);
    Campaign g(40);
    g.start(w, 0);
    auto road = [&](int a, int b) { g.near[a][b] = g.near[b][a] = true; };
    road(7, 8);
    road(8, 9);
    road(14, 9);
    w.states[0].gold = 5000;
    auto& army = g.ops.army[0];
    CHECK(g.path(w, 0, 7, 9) == vector<int>({8, 9}) && g.path(w, 0, 7, 14).empty());
    CHECK(!g.march(w, 0, 9) && !g.hire(w, 9, 1));
    auto pop = w.lands[7].pop;
    int n = g.troops[0], levies = army.men[0], guards = army.men[4];
    CHECK(g.hire(w, 8, 0) && !g.hire(w, 8, 4) && !g.march(w, 0, 8));
    CHECK(w.lands[7].pop == pop - 10 && g.incoming() == 10 && g.troops[0] == n);
    CHECK(g.hire(w, 7, 4) && g.incoming() == 20 && g.quote(4) > g.quote(0));
    g.nextEvent = 200;
    for (int d = 0; d < 8; d++)
        g.day(w);
    CHECK(army.men[0] == levies + 10 && army.men[4] == guards + 10 && army.xp[4] >= 50);
    CHECK(!g.promote(w, 1) && g.drill(w, 0) && !g.drill(w, 2) && !g.march(w, 0, 8));
    for (int d = 0; d < 10; d++)
        g.day(w);
    CHECK(army.xp[0] == 50 && g.promote(w, 1) && army.men[0] == levies);
    CHECK(!g.promote(w, 3) && !g.promote(w, 4));
    for (int k : {2, 1}) {
        CHECK(g.drill(w, k));
        for (int d = 0; d < 10; d++)
            g.day(w);
        CHECK(g.promote(w, k == 2 ? 3 : 4));
    }
    CHECK(!g.promote(w, 0) && army.xp[4] >= 50);
    CHECK(accumulate(army.men.begin(), army.men.end(), 0) == n + 20);
    g.towns[6].stock[2] = 80;
    g.towns[7].stock[2] = 0;
    long long gold = w.states[0].gold;
    int profit = g.proceeds(w, 8, 2) - 10 * g.price(w, 6, 2) - 4;
    CHECK(profit > 0 && g.caravan(w, 8, 2) && !g.caravan(w, 8, 2));
    CHECK(g.march(w, 0, 8) && g.moving(0) && !g.hire(w, 7, 0));
    g.day(w);
    CHECK(army.pos == 7);
    saveGame("march-test.json", w, g, {});
    auto copy = g;
    World loaded(9);
    ViewState v;
    copy.ops = {};
    loadGame("march-test.json", loaded, copy, v);
    filesystem::remove("march-test.json");
    CHECK(copy.moving(0) && copy.ops.columns[0].left == g.ops.columns[0].left);
    for (int i = 0; i < 6; i++) {
        g.day(w);
        copy.day(loaded);
    }
    CHECK(army.pos == 8 && copy.ops.army[0].pos == 8 && g.ops.cargo < 0 && copy.ops.cargo < 0);
    CHECK(w.states[0].gold == gold + profit && w.states[0].gold == loaded.states[0].gold);
    CHECK(copy.ops.army[0].food == army.food && army.food <= 60 && g.log == copy.log);
    World y(50);
    Campaign h(50);
    h.start(y, 0);
    h.near[8][9] = h.near[9][8] = h.near[14][9] = h.near[9][14] = true;
    h.troops[0] = 75;
    h.sync(0);
    auto& r = h.link(1, 0);
    r.opinion = -50;
    y.elapsed = 89;
    h.aggression(y);
    CHECK(!h.war);
    y.elapsed = 90;
    r.pact = 110;
    h.aggression(y);
    CHECK(!h.war);
    y.elapsed = 120;
    r.peace = 140;
    h.aggression(y);
    CHECK(!h.war);
    y.elapsed = 150;
    auto before = y.states[1].gold;
    h.aggression(y);
    CHECK(h.war && h.enemy == 1 && h.ops.notice && before - y.states[1].gold == 60);
    h.ops.notice = 0;
    h.nextEvent = 300;
    for (int i = 0; i < 10; i++)
        h.day(y);
    CHECK(!h.b.land && h.moving(1));
    for (int i = 0; i < 22 && !h.b.land; i++)
        h.day(y);
    CHECK(h.b.land == 8 && h.b.attacker == 1);
    h.fight(y, 80);
    CHECK(!h.b.land && !h.report.empty());
}
