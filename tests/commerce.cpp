#include "campaign.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace std;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            cerr << "Line " << __LINE__ << ": " << #x << endl;                                     \
            return 1;                                                                              \
        }                                                                                          \
    } while (false);
using namespace trade;
int main(int argc, char** argv) {
    CHECK(argc == 2)
    World w(847);
    Campaign g(847);
    g.start(w, 4);
    auto& b = g.exchangeHouse.banks[2];
    auto& f = w.states[2];
    f.gold = 4000;
    CHECK(g.wares.size() == 19 && g.recipes.size() == 15)
    CHECK(g.exchangeHouse.markets[24].port && g.exchangeHouse.markets[34].port)
    int p = g.price(w, 24, Fish);
    g.stock(24, Fish) = 1;
    CHECK(g.price(w, 24, Fish) > p)
    g.stock(24, Fish) = 57;
    g.stock(34, Fish) = 0;
    Route t;
    t.from = 24;
    t.to = 34;
    t.good = Fish;
    t.sea = true;
    auto q = g.estimate(w, 2, t);
    CHECK(q.reason.empty() && q.units == 12)
    CHECK(g.treaty(w, 2, 3, 0) && !g.treaty(w, 2, 3, 0))
    CHECK(g.estimate(w, 2, t).duty < q.duty)
    t.guard = true;
    CHECK(g.estimate(w, 2, t).risk < q.risk)
    CHECK(g.send(w, 2, t) && g.stock(24, Fish) == 45)
    CHECK(g.borrow(w, 2, false) && b.debt == 300)
    saveGame("freight13.json", w, g, {});
    World w2(22);
    Campaign other(22);
    ViewState v;
    loadGame("freight13.json", w2, other, v);
    CHECK(other.exchangeHouse.banks[2].lines[0].guard && other.exchangeHouse.banks[2].debt == 300)
    for (int i = 0; i < q.days; i++) {
        ++w.elapsed;
        ++w2.elapsed;
        g.traffic(w);
        other.traffic(w2);
    }
    CHECK(g.stock(34, Fish) > 0 && b.completed == 1 && b.lines.empty())
    CHECK(g.stock(34, Fish) == other.stock(34, Fish) && w.states[2].gold == w2.states[2].gold)
    CHECK(g.send(w, 2, t) && g.treaty(w, 2, 3, 1) && !g.send(w, 2, t))
    for (int i = 0; i < q.days; i++)
        g.traffic(w);
    CHECK(g.stock(24, Fish) == 45 && b.completed == 1)
    CHECK(g.treaty(w, 2, 3, 1) && g.treaty(w, 2, 3, 2) && !g.send(w, 2, t))
    t.sea = false;
    CHECK(g.send(w, 2, t))
    CHECK(g.borrow(w, 2, true) && !g.borrow(w, 2, true))
    CHECK(g.borrow(w, 2, false))
    for (int n = 0; n < 3; n++) {
        f.gold = 0;
        g.clearing(w);
    }
    CHECK(b.banned > w.elapsed && b.failures == 1 && !b.debt && !g.borrow(w, 2, false))
    f.gold = 10000;
    g.stock(24, Stone) = 50;
    g.stock(24, Wood) = 60;
    CHECK(g.invest(w, 2, 24, 2))
    g.stock(24, Ore) = 0;
    g.stock(24, Iron) = 0;
    g.craftGoods(w, 24);
    CHECK(!g.exchangeHouse.markets[24].made)
    g.stock(24, Ore) = 20;
    g.stock(24, Coal) = 12;
    g.craftGoods(w, 24);
    CHECK(g.stock(24, Iron) == 6 && g.stock(24, Ore) < 20)
    CHECK(g.invest(w, 2, 24, 4))
    g.stock(24, Tools) = 3;
    g.craftGoods(w, 24);
    CHECK(g.stock(24, Iron) == 3 && g.exchangeHouse.markets[24].made == 4)
    CHECK(!g.invest(w, 1, 24, 0))
    CHECK(g.invest(w, 2, 24, -1) && !g.invest(w, 2, 24, -1))
    filesystem::copy_file(argv[1], "case12.json", filesystem::copy_options::overwrite_existing);
    filesystem::remove("case12.json.v12");
    loadGame("case12.json", w2, other, v);
    CHECK(other.b.land && other.orders.bands[0][1].target == 2 && other.stock(24, Fish) > 0)
    saveGame("case12.json", w2, other, v);
    CHECK(filesystem::file_size("case12.json.v12") == filesystem::file_size(argv[1]))
    other.resolve(w2);
    CHECK(!other.b.land)
    cout << "Supply, production, tariffs, ships, sanctions, insolvency, active route and v12 "
            "migration OK\n";
}
