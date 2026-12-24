#include "campaign.hpp"
#include <iostream>
#include <filesystem>
#include <stdexcept>
#define CHECK(e)                                                                                   \
    do {                                                                                           \
        if (!(e))                                                                                  \
            throw std::runtime_error("Naval check " + std::to_string(__LINE__));                   \
    } while (false)
int main(int argc, char** argv) {
    CHECK(argc == 2);
    World w(847);
    Campaign g(847);
    g.start(w, 4);
    auto& o = g.ocean;
    auto& f = o.fleets[2];
    o.charter = true;
    CHECK(w.lands.size() + o.islands.size() == 120 && g.kingdoms.size() == 3);
    CHECK(!g.sail(w, 2, 59, sea::Scout) && !g.sail(w, 2, 3, sea::Settle));
    CHECK(g.sail(w, 2, 3, sea::Scout));
    CHECK(!g.hands(w, 2, 0, -1));
    w.elapsed = f.eta;
    g.maritime(w);
    CHECK(o.islands[3].seen && o.islands[4].seen && !o.islands[5].seen);
    CHECK(g.sail(w, 2, 3, sea::Settle));
    w.elapsed = f.eta;
    g.maritime(w);
    CHECK(o.islands[3].owner == 2 && g.bastion(w, 2, 3) && !g.bastion(w, 1, 3));
    CHECK(g.hands(w, 2, 0, -1) && g.hands(w, 2, 0, 1) && g.hands(w, 2, 1, 2));
    int port = g.berth(w, 2);
    CHECK(port >= 0);
    g.stock(port, 1) = g.stock(port, 2) = 100;
    w.states[2].gold = 5000;
    for (int k = 0; k < 5; k++) {
        CHECK(g.shipwright(w, 2, k) && !g.shipwright(w, 2, k));
        w.elapsed = f.ready;
        g.maritime(w);
        CHECK(f.boats.back().kind == k);
    }
    CHECK(f.boats.size() == 8 && !g.shipwright(w, 2, 2));
    o.islands[3].goods = 24;
    CHECK(g.sail(w, 2, 3, sea::Freight));
    w.elapsed = f.eta;
    g.maritime(w);
    CHECK(o.islands[3].goods == 12);
    auto& b = o.clash;
    b = g.engage(2, 6, 12);
    CHECK(b.units.size() == 12 && b.units.back().boat.kind == 5);
    CHECK(!b.issue(1, 0, sea::Move, -1) && b.issue(0, 0, sea::Move, -1, -11, 11));
    CHECK(!b.issue(0, 0, sea::Board, 11));
    b.tick(g.designs);
    CHECK(b.units[0].x > -21);
    b.units[8].boat.crew = 2;
    b.units[8].x = b.units[0].x + 3;
    b.units[8].z = b.units[0].z;
    CHECK(b.issue(0, 0, sea::Board, 8));
    b.tick(g.designs);
    CHECK(b.captured == 1 && b.units[8].side == 0);
    auto& t = b.units[9];
    t.x = b.units[1].x + 3;
    t.z = b.units[1].z;
    int hp = t.boat.hp;
    CHECK(b.issue(0, 1, sea::Ram, 9));
    b.tick(g.designs);
    CHECK(t.boat.hp < hp && t.leak > 0);
    b.units[2].fire = 5;
    CHECK(b.issue(0, 2, sea::Douse, -1));
    saveGame("convoy14.json", w, g, {});
    World w2(4);
    Campaign g2(4);
    ViewState v;
    loadGame("convoy14.json", w2, g2, v);
    auto& c = g2.ocean.clash;
    CHECK(c.units[2].fire == 5 && c.units[9].leak > 0);
    while (b.active()) {
        b.tick(g.designs);
        c.tick(g2.designs);
    }
    CHECK(b.result == c.result && b.hits == c.hits && b.steps == c.steps && b.steps <= 1200);
    g.finishSea(w, b);
    CHECK(o.battles == 1 && f.fame[0] > 0);
    for (int n = 0; n < 40; n++) {
        auto clash = g.engage(2, 7, 38);
        clash.wind = n % 8;
        if (!clash.units.empty())
            clash.units[0].boat.hp = 1;
        while (clash.active())
            clash.tick(g.designs);
        CHECK(clash.steps <= 1200 && clash.result >= 0);
    }
    namespace fs = std::filesystem;
    fs::copy_file(argv[1], "legacy13.json", fs::copy_options::overwrite_existing);
    fs::remove("legacy13.json.v13");
    loadGame("legacy13.json", w2, g2, v);
    CHECK(g2.exchangeHouse.banks[2].debt == 300 && g2.exchangeHouse.banks[2].lines.size() == 1);
    CHECK(!g2.ocean.charter && g2.islandsOf(6) == 5);
    saveGame("legacy13.json", w2, g2, v);
    CHECK(fs::file_size("legacy13.json.v13") == fs::file_size(argv[1]));
    std::cout << "Fleet, orders, archipelago, save v14 and migration v13 OK\n";
}
