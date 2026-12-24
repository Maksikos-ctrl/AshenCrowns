#include "campaign.hpp"
#include <iostream>
#include <filesystem>
#include <set>
using namespace std;
namespace fs = std::filesystem;
using namespace age;
#define CHECK(test)                                                                                \
    do {                                                                                           \
        if (!(test)) {                                                                             \
            cerr << "Line " << __LINE__ << " " << #test << endl;                                   \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)
int main(int argc, char** argv) {
    CHECK(argc == 2);
    World w(847);
    Campaign g(847);
    g.start(w, 0);
    auto& a = g.atlas;
    auto& n = a.nation[0];
    auto& s = w.states[0];
    int cap = s.capital - 1;
    auto act = [&](Work op, int i = 0, int j = 0) { return g.discover(w, 0, op, i, j); };
    CHECK(g.validAtlas() && g.tree.size() == 60 && g.jobs18.size() == 16);
    set<string> names(g.names18.begin(), g.names18.end());
    CHECK(names.size() == 120);
    CHECK(w.lands.size() + g.ocean.islands.size() + names.size() == 240);
    CHECK(!act(Mission, 120) && !act(Mission, 60) && !act(Colony, 6));
    CHECK(!act(Ascend) && !act(Bridge, cap) && !act(Wonder, cap, 0));
    CHECK(act(Fund) && !act(Fund) && act(Focus, 2));
    int grain = g.stock(cap, trade::Grain);
    CHECK(act(Accompany, 6) && g.stock(cap, trade::Grain) == grain - 4);
    CHECK(!act(Mission, 7) && !g.adventure(w, quest::Visit, cap));
    int previous = n.due;
    CHECK(act(Course, 2) && n.due == previous + 15 && !act(Course, 1));
    ViewState v;
    saveGame("discovery.json", w, g, v);
    World copy(1);
    Campaign t(1);
    loadGame("discovery.json", copy, t, v);
    CHECK(t.atlas.course == 2 && t.atlas.nation[0].aboard && t.atlas.nation[0].voyage == 6);
    w.elapsed = n.due;
    g.progress(w);
    CHECK(!n.aboard && n.returns == 1 && n.voyage < 0 && a.coast[6].seen & 1);
    s.gold = 25000;
    CHECK(n.favor[0] == 32 && act(Gifts, 6) && act(Pact, 6) && act(Post, 6));
    int pop = w.lands[cap].pop;
    CHECK(act(Colony, 6) && !act(Colony, 6) && w.lands[cap].pop == pop - 120);
    CHECK(act(Road, cap) && act(Road, cap) && !act(Road, cap));
    for (int b = 0; b < 6; b++)
        for (int k = 0; k < 3; k++)
            n.known[b * 10 + k] = 1;
    CHECK(act(Ascend) && act(Mill, cap) && act(Water, cap) && act(Bridge, cap));
    auto& z = a.city[cap];
    for (int k : {trade::Silk, trade::Coal, trade::Ore, trade::Wood})
        g.stock(cap, k) = 20;
    CHECK(act(Wonder, cap, 3) && !act(Wonder, cap, 4));
    w.day = 1;
    for (int k = 0; k < 36; k++)
        g.progress(w);
    CHECK(g.owns(0, 3) && n.project < 0 && z.powder > 0 && z.made > 0);
    for (int b = 0; b < 6; b++)
        for (int j = 0; j < 6; j++)
            n.known[b * 10 + j] = 1;
    CHECK(act(Ascend) && act(Rangers) && !act(Battery));
    n.known[6] = 1;
    CHECK(act(Battery) && g.validAtlas());
    auto cls = g.classes(w, cap);
    CHECK(cls[0] + cls[1] + cls[2] == w.lands[cap].pop);
    CHECK(g.adventure(w, quest::Visit, cap));
    for (int room : {4, 5}) {
        auto& m = g.road.body;
        m.z = 13;
        m.x = room == 4 ? -2.8 : 2.8;
        CHECK(g.adventure(w, quest::Enter, room) && act(room == 4 ? Lecture : Treat));
        CHECK(g.adventure(w, quest::Leave) && m.z == 13);
    }
    CHECK(g.adventure(w, quest::Leave));
    CHECK(act(Camp, cap) && !act(Camp, cap) && act(Dig, cap) && !act(Dig, cap));
    CHECK(act(Journey, 0));
    w.elapsed = a.arrival;
    g.progress(w);
    CHECK(g.road.place == 0);
    a.coast[0].biome = 100;
    CHECK(!g.validAtlas());
    bool rejected = false;
    try {
        saveGame("invalid-age.json", w, g, v);
        loadGame("invalid-age.json", copy, t, v);
    } catch (const exception&) {
        rejected = true;
    }
    CHECK(rejected && t.validAtlas());
    fs::copy_file(argv[1], "rider16.json", fs::copy_options::overwrite_existing);
    fs::remove("rider16.json.v16");
    loadGame("rider16.json", copy, t, v);
    CHECK(t.road.mode == quest::Front && t.road.body.horse && t.road.kills > 0 && t.validAtlas());
    saveGame("rider16.json", copy, t, v);
    CHECK(fs::file_size("rider16.json.v16") == fs::file_size(argv[1]));
    loadGame("rider16.json", copy, t, v);
    CHECK(t.road.body.horse && t.road.mode == quest::Front);
    cout << "Discovery OK" << endl;
}
