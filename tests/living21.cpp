#include "ashen.hpp"
#include <iostream>
#include <filesystem>
#include <chrono>
#include <fstream>
using namespace std;
using namespace ashen;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x))                                                                                  \
            throw runtime_error("World check " + to_string(__LINE__));                             \
    } while (false)
int main(int argc, char** argv) {
    CHECK(argc == 2);
    Campaign g(847);
    World w(847);
    ViewState view;
    filesystem::copy_file(argv[1], "upgrade19.json", filesystem::copy_options::overwrite_existing);
    filesystem::remove("upgrade19.json.v19");
    loadGame("upgrade19.json", w, g, view);
    CHECK(g.oathbook.chapter == 2 && g.trek.home == -1);
    auto start = chrono::steady_clock::now();
    Travel a(w, g, 5);
    int home = g.trek.home;
    CHECK(home == 6 && a.stream.settle() && a.stream.visible.size() == 49);
    CHECK(g.domain.towns[home].lots[15].kind == 2);
    auto center = a.stream.map().towns[home];
    CHECK(a.blocked(g, {center.x - 4, center.z - 16}));
    CHECK(!a.blocked(g, {center.x, center.z - 16}));
    CHECK(!Population::route(g.domain.towns[home], 60, 115).empty());
    CHECK(Population::route(g.domain.towns[home], 60, 15).empty());
    for (int h : {3, 9, 13, 19}) {
        a.people.step(g, home, h, .032);
        CHECK(a.people.motion[home * perTown].task == (h == 3 ? 0 : h == 9 ? 1 : h == 13 ? 2 : 3));
    }
    int id = home * perTown;
    auto& q = g.trek;
    q.x = center.x + a.people.motion[id].p.x;
    q.z = center.z + a.people.motion[id].p.z;
    CHECK(a.give(w, g, id) && !a.give(w, g, id) && q.affinity[id + 1] == 3);
    q.x = center.x;
    q.z = center.z + 5;
    g.stock(home, trade::Grain) = 10;
    auto clock = q.clock;
    CHECK(a.camp(w, g) && !a.camp(w, g) && q.clock == clock + 6 &&
          g.stock(home, trade::Grain) == 8);
    quest::Input ride;
    ride.jump = true;
    ride.forward = 1;
    q.mounted = true;
    a.tick(w, g, ride, .04);
    CHECK(a.body.y > 0);
    ride.jump = false;
    for (int j = 0; j < 90; j++)
        a.tick(w, g, ride, .05);
    CHECK(a.body.y == 0 && q.metres > 30);
    q.next = 1;
    a.tick(w, g, ride, .05);
    CHECK(q.meeting && q.valid());
    saveGame("upgrade19.json", w, g, view);
    CHECK(filesystem::file_size("upgrade19.json.v19") == filesystem::file_size(argv[1]));
    World copy(1);
    Campaign c(1);
    loadGame("upgrade19.json", copy, c, view);
    CHECK(c.trek.x == q.x && c.trek.z == q.z && c.trek.affinity == q.affinity &&
          c.trek.meeting == q.meeting && c.trek.camps == 1);
    for (int i = 1; i <= 3; i++) {
        q.meeting = i;
        CHECK(a.resolve(w, g, true) && !q.meeting);
    }
    q.home = 6;
    q.x = w.lands[5].x;
    q.z = w.lands[5].y;
    a.tick(w, g, {}, .01);
    CHECK(q.home == 5 && g.road.place == 5 && g.oathbook.journeys == 1);
    CHECK(!a.tick(w, g, {}, .01) && g.oathbook.journeys == 1);
    int completed = 0, peak = 0;
    for (int t = 0; t < 1200; t++) {
        int i = t * 17 % 60;
        auto p = a.stream.map().towns[i];
        a.stream.update(p);
        if (t % 10 == 0) {
            CHECK(a.stream.settle());
            completed++;
            CHECK(a.stream.height(p) == 0);
        }
        CHECK(a.stream.visible.size() >= 9 && a.stream.visible.size() <= 49);
        peak = max(peak, int(a.stream.visible.size()));
        auto tile = cell(p.x, p.z);
        auto next = a.stream.map().generate(tile);
        auto& current = a.stream.visible.at(tile);
        CHECK(current.props.size() == next.props.size());
        for (int j = 0; j < 81; j++)
            CHECK(current.land[j].y == next.land[j].y);
    }
    for (int k = 0; k < 40; k++) {
        Streamer test(w, k);
        test.update(center);
    }
    cout << "1200 relocations, settled=" << completed << " peak=" << peak
         << " synced=" << a.stream.generated << " streamed=" << a.stream.loaded
         << " seconds=" << chrono::duration<double>(chrono::steady_clock::now() - start).count()
         << endl;
}
