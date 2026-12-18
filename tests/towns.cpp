#include "campaign.hpp"
#include <algorithm>
#include <iostream>
#include <set>
#define CHECK(x)                                                                                   \
    if (!(x)) {                                                                                    \
        std::cerr << "Failure " << __LINE__ << std::endl;                                          \
        return 1;                                                                                  \
    }
int main() {
    World w(847);
    Campaign g;
    g.start(w, 1);
    CHECK(g.towns.size() == 60 && g.stories.size() == 50)
    auto& f = w.states[0];
    auto& t = g.towns[6];
    auto gold = f.gold;
    CHECK(!g.trade(w, 13, 0, true) && !g.trade(w, 6, 0, false))
    CHECK(g.trade(w, 6, 0, true) && g.trade(w, 6, 0, false) && f.gold < gold)
    int wood = t.stock[1];
    CHECK(g.build(w, 6, 0) && !g.build(w, 6, 2) && t.stock[1] == wood - 5)
    std::set<int> used;
    for (int d = 1; d <= 2300; d++) {
        g.day(w);
        if (d == 29)
            CHECK(t.level[0] == 0)
        if (d == 30)
            CHECK(t.level[0] == 1)
        if (g.event >= 0) {
            auto& s = g.stories[g.event];
            CHECK(s.months.empty() ||
                  std::find(s.months.begin(), s.months.end(), w.month) != s.months.end())
            if (used.size() < 50)
                CHECK(used.insert(g.event).second)
            CHECK(g.choose(w, 1) || g.choose(w, 0))
            CHECK(g.pending.back().due == d + 60)
        }
        for (auto& q : g.towns)
            for (auto n : q.stock)
                CHECK(n >= 0 && n <= 100)
    }
    CHECK(used.size() == 50)
    w.month = 1;
    t.stock[0] = 0;
    t.level[0] = 0;
    int old = w.lands[6].pop;
    g.settle(w);
    CHECK(w.lands[6].pop < old && g.starved[0] > 0)
    w.lands[6].loyalty = 50;
    g.pending = {{w.elapsed, 6, 7, "test"}};
    g.daily(w);
    CHECK(g.pending.empty() && w.lands[6].loyalty == 57)
}
