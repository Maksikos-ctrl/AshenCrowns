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

int main(int argc, char** argv) {
    CHECK(argc == 2);
    World w(847);
    Campaign g(847);
    g.start(w, 0);
    g.near[8][9] = g.near[9][8] = true;
    CHECK(g.declare(w, 1));
    for (int a : {0, 1}) {
        g.troops[a] = 1000;
        g.ops.army[a].men = {100, 320, 240, 200, 140};
        g.sync(a);
    }
    CHECK(!g.hire(w, g.ops.army[0].pos, 0));
    CHECK(g.appointGeneral(w, 0, 4));
    g.palisades[8] = false;
    w.lands[8].building = "Мельница";
    w.lands[8].terrain = "Леса";
    auto siege = g;
    auto sw = w;
    CHECK(g.invade(w, 0, 9));
    CHECK(!g.clash.siege && g.b.men[0] + g.b.men[1] == 2000);
    CHECK(!g.appointGeneral(w, 0, 0));
    int forests = 0, hills = 0;
    for (int z = -32; z < 33; z++)
        for (int x = -37; x < 38; x++) {
            forests += g.orders.forest(x, z);
            hills += g.orders.elevation(x, z) > 1;
        }
    CHECK(forests > 0 && hills > 0 && hills < 4800);
    CHECK(!g.direct(1, tactics::March, 4, 0));
    CHECK(g.direct(1, tactics::March, -23, 4));
    CHECK(g.orders.bands[0][1].x == -23);
    CHECK(g.direct(0, tactics::Hold));
    const auto startX = g.orders.bands[0][0].x;
    g.orders.bands[0][1].shape = tactics::Wedge;
    g.fight(w, 1.1);
    CHECK(g.orders.bands[0][0].x == startX && g.orders.bands[0][1].x > -23);
    CHECK(g.direct(1, tactics::Pursue, 0, 0, 2) && g.opponent(0, 1) == 2);
    CHECK(g.direct(2, tactics::March, 3, 7));
    saveGame("orders12.json", w, g, {});
    World w2(51);
    Campaign g2(51);
    ViewState v;
    loadGame("orders12.json", w2, g2, v);
    CHECK(g2.orders.bands[0][1].target == 2 && g2.orders.bands[0][1].shape == tactics::Wedge &&
          g2.orders.bands[0][2].goalZ == 7);
    CHECK(g2.staff.commander[0] == 4);
    auto loss = g;
    auto lw = w;
    g.resolve(w);
    for (int i = 0; i < 1200 && g2.b.land; i++)
        g2.fight(w2, .1);
    CHECK(!g2.b.land && g2.victor == g.victor && g2.staff.last.losses == g.staff.last.losses);
    CHECK(g.staff.victories[g.victor] == 1);
    CHECK(g.bloodline.book.back().kind == blood::Battle);
    saveGame("battle12.json", w, g, {});
    loadGame("battle12.json", w2, g2, v);
    CHECK(g2.staff.last.losses == g.staff.last.losses && g2.staff.last.winner == g.victor);
    CHECK(g2.bloodline.book.back().kind == blood::Battle);
    // Vary the length of the battle to exercise the deterministic wound roll.
    bool wounded = false;
    for (int tick = 1; tick <= 24 && !wounded; ++tick) {
        auto result = loss;
        auto map = lw;
        result.b.step = tick;
        result.b.men[0] = 450;
        auto hp = result.bloodline.people[4].health;
        result.honours(map, 0);
        if (result.staff.officers[4].wounded) {
            wounded = true;
            CHECK(result.bloodline.people[4].health == max(1, hp - 18));
            map.elapsed += 44;
            CHECK(!result.available(map, 0, 4));
            ++map.elapsed;
            CHECK(result.available(map, 0, 4));
        }
    }
    CHECK(wounded);
    loss.b.men[0] = 0;
    for (auto& flank : loss.clash.sides[0].wings)
        flank.ranks.fill(0);
    int h = loss.staff.commander[1];
    CHECK(h >= 0);
    loss.finish(lw, 1);
    CHECK(loss.staff.officers[4].jailer == 1 && loss.staff.cells[1][0] == 250);
    CHECK(loss.staff.officers[h].title() == "Знаменосец" && loss.staff.officers[h].xp == 32);
    CHECK(!loss.appointGeneral(lw, 0, 4));
    lw.states[0].gold = 0;
    CHECK(!loss.ransom(lw, 0, 1, 4));
    lw.states[0].gold = 1000;
    CHECK(loss.ransom(lw, 0, 1, 4) && loss.ransom(lw, 0, 1));
    CHECK(loss.staff.cells[1][0] == 230 && loss.troops[0] == 20 && lw.states[0].gold == 860);
    CHECK(loss.appointGeneral(lw, 0, 4));
    siege.palisades[8] = true;
    siege.towns[8].stock[0] = 64;
    CHECK(siege.invade(sw, 0, 9) && siege.clash.siege);
    int wall[4]{};
    for (int engine = 0; engine < 4; ++engine) {
        auto s = siege;
        auto map = sw;
        s.orders.machine = engine;
        s.fight(map, 3.05);
        wall[engine] = s.clash.wall;
        if (engine == tactics::Tower) {
            CHECK(s.orders.tower == 51);
            s.fight(map, 4.);
            CHECK(s.orders.streets && s.orders.section == 1);
        } else if (engine == tactics::Trebuchet) {
            s.fight(map, 2.);
            CHECK(s.orders.streets && !s.clash.wall);
        }
    }
    CHECK(wall[1] < wall[2] && wall[2] < wall[0] && wall[0] < wall[3]);
    filesystem::copy_file(argv[1], "case11.json", filesystem::copy_options::overwrite_existing);
    filesystem::remove("case11.json.v11");
    loadGame("case11.json", w2, g2, v);
    CHECK(g2.b.land && g2.clash.siege && g2.orders.width > 0);
    saveGame("case11.json", w2, g2, v);
    CHECK(filesystem::file_size("case11.json.v11") == filesystem::file_size(argv[1]));
    g2.resolve(w2);
    CHECK(!g2.b.land && g2.staff.last.land);
    cout << "Command, 2000 soldiers, siege engines, captives and v11 migration OK\n";
}
