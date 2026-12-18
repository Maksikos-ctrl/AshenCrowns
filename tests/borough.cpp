#include "campaign.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
using namespace borough;
using namespace std;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            cerr << "Failure " << __LINE__ << "  " << #x << endl;                                  \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)
int main() {
    World w(158);
    Campaign g(158);
    g.start(w, 0);
    g.nextEvent = 2000;
    int i = 6;
    auto& ward = g.wards[i];
    auto& town = g.towns[i];
    auto& gold = w.states[0].gold;
    gold = 4000;
    town.stock = {80, 80, 80};
    auto build = [&](int j, int kind) { return g.develop(w, 0, i, j, kind).empty(); };
    CHECK(!build(0, Farm) && !build(17, Farm) && !build(gate, Empty) && gold == 4000);
    gold = 0;
    auto held = town.stock;
    CHECK(!build(18, Well) && town.stock == held);
    gold = 4000;
    CHECK(!g.develop(w, 1, 6, 18, Farm).empty());
    CHECK(build(23, Road) && build(16, Timber) && !build(23, Empty));
    CHECK(build(18, Mill) && build(19, Bakery) && !build(20, Smith));
    CHECK(gold == 4000 - 4 - 50 - 55 - 60 && town.stock[1] == 71);
    CHECK(!g.staffSite(w, i, 18, 1));
    for (int d = 0; d < 13; d++)
        g.day(w);
    CHECK(ward.lots[18].until == 14 && ward.lots[19].staff == 1);
    saveGame("borough-test.json", w, g, {});
    auto copy = g;
    World loaded(9);
    ViewState view;
    loadGame("borough-test.json", loaded, copy, view);
    for (int d = 0; d < 7; d++) {
        g.day(w);
        copy.day(loaded);
    }
    CHECK(ward.lots[18].staff == 1 && ward.flour == 0 && ward.bread > 0);
    CHECK(ward.bread == copy.wards[i].bread && town.stock == copy.towns[i].stock);
    auto crowded = ward;
    crowded.lots[18].staff = 2;
    crowded.lots[19].staff = 2;
    crowded.lots[31].staff = 2;
    CHECK(!valid(crowded, g.plans));
    CHECK(build(20, Smith));
    for (int d = 0; d < 18; d++)
        g.day(w);
    CHECK(ward.lots[20].staff == 1 && !g.staffSite(w, i, 18, 1));
    CHECK(!build(17, Empty) && g.staffSite(w, i, 18, -1) && g.staffSite(w, i, 31, 1));
    CHECK(g.staffSite(w, i, 31, -1) && g.staffSite(w, i, 18, 1));
    town.stock = {70, 50, 50};
    g.runWard(w, i);
    CHECK(ward.tools == 2);
    CHECK(build(32, House) && ward.tools == 1 && ward.lots[32].until - w.elapsed == 5);
    CHECK(build(33, Market) && build(34, Hospital));
    for (int d = 0; d < 21; d++)
        g.day(w);
    CHECK(g.hasClinic(i) && ward.lots[33].staff == 1);
    g.runWard(w, i);
    CHECK(ward.surplus >= 14);
    auto clone = g;
    auto world = w;
    clone.line.place[i].lockdown = w.elapsed + 100;
    clone.runWard(world, i);
    CHECK(clone.wards[i].surplus == 0);
    clone = g;
    world = w;
    clone.staffSite(world, i, 34, -1);
    CHECK(!clone.hasClinic(i));
    CHECK(g.outbreak(w, i, 2) && clone.outbreak(world, i, 2));
    for (int d = 0; d < 7; d++) {
        g.day(w);
        clone.day(world);
    }
    CHECK(g.line.place[i].toll < clone.line.place[i].toll);
    auto& poor = clone.wards[i];
    poor.mood = 10;
    for (auto& lot : poor.lots)
        lot.staff = 0;
    for (int k = 0; k < 3; k++) {
        clone.towns[i].stock = {0, 0, 0};
        clone.runWard(world, i);
    }
    CHECK(poor.unrest == 0 && clone.towns[i].ruin > 0);
    CHECK(valid(ward, g.plans));
    auto bad = ward;
    bad.lots[gate] = {};
    CHECK(!valid(bad, g.plans));
    CHECK(!g.develop(w, 0, i, 0, Count).empty());
    filesystem::remove("borough-test.json");
    cout << "Production, staffing, road connectivity, supply, health and migration OK\n";
}
