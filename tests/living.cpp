#include "campaign.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
using namespace std;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            cerr << "Line " << __LINE__ << " failed: " << #x << endl;                              \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)

int main(int argc, char** argv) {
    World w(847);
    Campaign g(847);
    g.start(w, 0);
    ViewState v;
    if (argc > 1) {
        loadGame(argv[1], w, g, v);
        CHECK(g.clash.siege);
        g.resolve(w);
        CHECK(!g.report.empty());
        const string slot = "migration-v9-test.json";
        CHECK(!filesystem::exists(slot + ".v9") && !filesystem::exists(slot + ".tmp"));
        CHECK(filesystem::copy_file(argv[1], slot));
        saveGame(slot, w, g, v);
        CHECK(filesystem::exists(slot + ".v9"));
        loadGame(slot, w, g, v);
        filesystem::remove(slot);
        filesystem::remove(slot + ".v9");
        cout << "Migrated active siege, preserved v9 backup\n";
        return 0;
    }
    using namespace street;
    CHECK(street::daylight(1) == 0 && street::daylight(6) > 0 && street::daylight(12) == 1 &&
          street::daylight(20) < 1);
    CHECK(marketOpen(8) && !marketOpen(19));
    Scene scene;
    scene.hour = 2;
    CHECK(residents(scene, 7).size() == 2);
    scene.hour = 12;
    auto day = residents(scene, 7);
    CHECK(day.size() > 10);
    scene.hour = 13;
    CHECK(residents(scene, 7).back().z != day.back().z);
    scene.rank = 2;
    CHECK(residents(scene, 7).size() > day.size());
    g.near[7][8] = g.near[8][7] = true;
    g.towns[6].stock = {65, 20, 20};
    g.towns[7].stock = {3, 20, 20};
    g.dispatch(w);
    CHECK(g.freight.size() == 1 && g.freight.front().from == 6 && g.freight.front().to == 7);
    CHECK(g.towns[6].stock[0] == 60 && g.towns[7].stock[0] == 3);
    CHECK(g.streetView(w, 6, 12).cargo == 0);
    {
        auto blocked = g;
        auto map = w;
        blocked.line.place[7].lockdown = 100;
        while (!blocked.freight.empty()) {
            ++map.elapsed;
            blocked.civicDay(map);
        }
        CHECK(blocked.towns[6].stock[0] == 65 && blocked.towns[7].stock[0] == 3);
        auto raid = g;
        map = w;
        raid.civic[7].crime = 80;
        while (!raid.freight.empty()) {
            ++map.elapsed;
            raid.civicDay(map);
        }
        CHECK(raid.towns[7].stock[0] == 6);
    }
    auto& c = g.civic[7];
    c.tension = 43;
    c.hunger = 48;
    CHECK(g.decree(w, 0, 7, Campaign::Watch) && !g.decree(w, 0, 7, Campaign::Watch));
    v.fraction = .86;
    saveGame("living.json", w, g, v);
    World w2(25);
    Campaign h(25);
    h.near[7][8] = h.near[8][7] = true;
    ViewState vv;
    loadGame("living.json", w2, h, vv);
    filesystem::remove("living.json");
    CHECK(h.freight == g.freight && vv.fraction == .86 && h.civic[7].watch == 42 &&
          h.civic[7].tension == 43);
    int days = g.freight.front().days;
    for (int k = 0; k < days; k++) {
        w.tick();
        w2.tick();
        g.civicDay(w);
        h.civicDay(w2);
    }
    CHECK(g.towns[7].stock[0] == 8 && g.towns[7].stock == h.towns[7].stock &&
          g.freight == h.freight);
    g.near[7][8] = g.near[8][7] = false;
    g.freight.clear();
    auto& p = w.lands[7];
    c = {};
    p.rate = 20;
    p.loyalty = 18;
    g.towns[7].stock[0] = 0;
    for (int j = 1; j <= 12; j++) {
        w.elapsed = j * 7;
        g.civicDay(w);
    }
    CHECK(c.hunger == 100 && c.crime > 50 && c.revolt && w.tax(p) == 0 && g.revenue(w, 7) == 0);
    CHECK(!g.decree(w, 1, 7, Campaign::Amnesty) && !g.decree(w, 0, 7, Campaign::Bread));
    g.towns[7].stock[0] = 15;
    w.states[0].gold = 500;
    CHECK(g.decree(w, 0, 7, Campaign::Bread) && g.towns[7].stock[0] == 9 &&
          !g.decree(w, 0, 7, Campaign::Bread));
    CHECK(g.decree(w, 0, 7, Campaign::Amnesty) && !c.revolt && p.rate == 9 &&
          w.states[0].gold == 415);
    int i = w.states[1].capital - 1;
    w.states[1].gold = 1000;
    g.civic[i].crime = 67;
    g.civic[i].tension = 75;
    g.towns[i].stock = {30, 50, 50};
    w.elapsed += 7;
    g.civicDay(w);
    CHECK(g.civic[i].watch > w.elapsed && w.states[1].gold == 968 && w.lands[i].rate == 8);
    g.towns[i].stock[0] = 1;
    g.governor(w, i);
    CHECK(count_if(g.wards[i].lots.begin(), g.wards[i].lots.end(),
                   [](auto& l) { return l.kind == borough::Farm; }) == 2);
    auto& ward = g.wards[6];
    ward.mood = 90;
    CHECK(g.streetView(w, 6, 11).rank == 0);
    for (int id : {18, 19, 20})
        ward.lots[id] = {borough::House, 0, 0};
    CHECK(g.streetView(w, 6, 11).rank == 1);
    for (int id : {32, 33, 34, 16, 30})
        ward.lots[id] = {borough::House, 0, 0};
    CHECK(g.streetView(w, 6, 11).rank == 2);
    cout << "Schedules, lighting, trade, unrest, relief, AI and growth OK\n";
}
