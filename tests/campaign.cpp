#include "campaign.hpp"
#include <iostream>
#define CHECK(x)                                                                                   \
    if (!(x)) {                                                                                    \
        std::cerr << "Failure " << __LINE__ << std::endl;                                          \
        return 1;                                                                                  \
    }
int main() {
    Campaign one(11), same(11), other(12);
    CHECK(one.leaders.size() == 12)
    for (int i = 0; i < 12; i++) {
        CHECK(one.leaders[i].skills == same.leaders[i].skills)
        CHECK(one.leaders[i].skills != other.leaders[i].skills)
        for (int j = 0; j < i; j++)
            CHECK(one.leaders[j].talent != one.leaders[i].talent)
    }
    for (int h = 0; h < 4; h++) {
        World w(847);
        Campaign g;
        g.start(w, h);
        int a = h / 2, t = a ? 8 : 9;
        g.near[8][9] = g.near[9][8] = true;
        CHECK(g.player == a && g.border(w, a, t))
        CHECK(!g.invade(w, a, t) && g.declare(w) && !g.declare(w))
        CHECK(!g.invade(w, a, a ? 7 : 14) && g.invade(w, a, t))
        g.finish(w, a);
        CHECK(w.lands[t - 1].owner != a && g.held.size() == 1)
        g.report.clear();
        CHECK(g.sign(w, {t}) && w.lands[t - 1].owner == a && !g.declare(w))
        g.near[10][9] = g.near[9][10] = g.near[7][8] = g.near[8][7] = true;
        for (int d = 0; d < 180; d++) {
            g.day(w);
            if (g.event >= 0) {
                int i = g.site;
                CHECK(g.choose(w, 0) || g.choose(w, 1)) CHECK(w.lands[i].loyalty <= 100)
            }
        }
        CHECK((g.war && g.enemy == 1 - a) || g.declare(w))
    }
    World w(9);
    Campaign g;
    g.start(w, 0);
    g.near[8][9] = g.near[9][8] = true;
    g.near[14][9] = g.near[9][14] = true;
    CHECK(g.declare(w))
    for (int d = 0; d < 45; d++) {
        g.day(w);
        if (g.event >= 0)
            CHECK(g.choose(w, 1))
    }
    CHECK(g.b.land == 8 && g.b.attacker == 1)
    auto g2 = g;
    auto w2 = w;
    g.fight(w, 50);
    for (int i = 0; i < 500; i++)
        g2.fight(w2, .1);
    CHECK(!g.b.land && g.report == g2.report && g.troops[0] == g2.troops[0])
    for (auto& p : w.lands)
        p.owner = p.id == 7 ? 0 : 1;
    g.report.clear();
    g.offer = 0;
    g.held.clear();
    g.lost.clear();
    g.troops[0] = 0;
    g.ownStart = 120;
    g.troops[1] = 100;
    g.near[7][8] = true;
    CHECK(g.invade(w, 1, 7))
    g.finish(w, 1);
    g.report.clear();
    CHECK(g.sign(w, {})) CHECK(g.finished && !g.war)
}
