// Controlled experiment. Set laws and initial stability and advance only
// the ocean. Full integrated games run separately via check_century.
#include "campaign.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <stdexcept>

using namespace blue;

void check(bool value) {
    if (!value)
        throw std::runtime_error("port policy regression");
}

void run(int tax, bool infrastructure) {
    World world(847);
    Campaign game(847);
    game.start(world, 0);
    auto& p = game.passage;
    auto& policy = game.council.realm[0];
    policy.laws[0] = tax;
    policy.laws[6] = 0;
    policy.stability = 60;
    auto& cash = world.states[0].gold;
    cash = 10000;
    // Place 12 settlements in the central straits. Only travel time and supply
    // are bypassed. All construction, costs and production use campaign code.
    int founded = 0;
    for (int i = 0; i < 240 && founded < 12; ++i) {
        if (p.land[i].owner != -1)
            continue;
        auto area = p.sector(i);
        p.x = area.x;
        p.z = area.z - area.radius - 6;
        p.stream();
        p.food = 48;
        check(p.act(game, world, Return));
        check(p.act(game, world, Settle));
        if (infrastructure) {
            for (int k : {1, 3, 4})
                check(p.act(game, world, Improve, k));
        }
        check(p.act(game, world, Return));
        ++founded;
    }
    check(founded == 12);
    int firstLoss = 0;
    for (int m = 1; m <= 6000; ++m) {
        game.council.months = m;
        p.month(game, world);
        check(p.valid());
        if (!firstLoss && p.independent)
            firstLoss = m;
        if (m == 12 || m == 1200 || m == 3600 || m == 6000) {
            int held = 0;
            for (auto& h : p.land)
                held += h.owner == 6;
            check(held + p.independent == 13);
            std::cout << "tax=" << tax << " works=" << infrastructure << " month=" << m
                      << " held=" << held - 1 << " firstLoss=" << firstLoss
                      << " netGold=" << cash - 10000 << " stability=" << policy.stability
                      << " aiPortsFounded=" << p.foundations - founded << '\n';
        }
    }
    if (!infrastructure && tax == 1)
        check(cash > 10000);
    if (tax <= 2)
        check(!p.independent);
    if (tax == 5)
        check(p.independent == 12);
}

int main() {
    for (int tax : {1, 2, 3, 4, 5})
        for (bool works : {false, true})
            run(tax, works);
}
