#include "campaign.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;
#define VERIFY(x)                                                                                  \
    do {                                                                                           \
        if (!(x))                                                                                  \
            throw runtime_error("Crown test line " + to_string(__LINE__));                         \
    } while (false)
void step(World& w, Campaign& g) {
    int day = w.elapsed;
    g.day(w);
    VERIFY(day + 1 == w.elapsed);
    if (g.b.land)
        g.resolve(w);
    if (g.event >= 0)
        VERIFY(g.choose(w, 1) || g.choose(w, 0));
    g.report.clear();
}
int main(int argc, char** argv) {
    VERIFY(argc == 2);
    oath::Rules rules;
    VERIFY(rules.read("data/oath.json"));
    ofstream("broken-mod.json") << "{\"bonus\":9999999}";
    VERIFY(!rules.read("broken-mod.json") && rules.bonus == 0);
    World w(847);
    Campaign g;
    ViewState view;
    fs::copy_file(argv[1], "upgrade18.json", fs::copy_options::overwrite_existing);
    fs::remove("upgrade18.json.v18");
    loadGame("upgrade18.json", w, g, view);
    int town = w.states[0].capital - 1;
    VERIFY(g.domain.towns[town].lots[14].kind == 2 && g.oathbook.projects == 1);
    auto before = w.rng;
    saveGame("upgrade18.json", w, g, view);
    VERIFY(fs::file_size("upgrade18.json.v18") == fs::file_size(argv[1]));
    loadGame("upgrade18.json", w, g, view);
    VERIFY(w.rng == before && g.domain.towns[town].lots[15].kind == 1);
    saveGame("upgrade18.json", w, g, view);
    ifstream in("upgrade18.json");
    string s((istreambuf_iterator<char>(in)), {});
    auto index = s.find("\"chapter\":0");
    VERIFY(index != string::npos);
    s[index + 10] = '2';
    for (auto payload : {s, s.substr(0, 200)}) {
        ofstream("corruption.json") << payload;
        bool fail = false;
        try {
            loadGame("corruption.json", w, g, view);
        } catch (...) {
            fail = true;
        }
        VERIFY(fail && w.rng == before && g.oathbook.chapter == 0);
    }
    loadGame("upgrade18.json.bak", w, g, view);
    int endings[4]{};
    for (int path = 0; path < 64; path++) {
        w = World(847);
        g = Campaign();
        g.start(w, 0);
        g.beginOath(w, 1, rules, 0, 60);
        auto choose = [&]() {
            int c = g.oathbook.chapter;
            VERIFY(g.verdict(w, 1 + ((path >> c) & 1)));
        };
        VERIFY(!g.verdict(w, 3));
        choose();
        VERIFY(!g.verdict(w, 1));
        VERIFY(g.buildLot(w, town, 15, 2));
        choose();
        int dest = 0;
        while (w.lands[dest].owner || dest == town)
            dest++;
        VERIFY(g.discover(w, 0, age::Journey, dest));
        VERIFY(!g.adventure(w, quest::Visit, dest));
        while (g.atlas.destination >= 0)
            step(w, g);
        VERIFY(g.road.place == dest);
        choose();
        VERIFY(g.adventure(w, quest::Visit, dest));
        VERIFY(g.adventure(w, quest::Leave));
        choose();
        VERIFY(g.levyAbroad(w, 0));
        choose();
        while (w.elapsed < 30)
            step(w, g);
        choose();
        VERIFY(g.oathbook.valid() && g.oathbook.ending && !g.verdict(w, 1));
        endings[g.oathbook.ending]++;
        if (path % 8 == 0) {
            saveGame("story.json", w, g, view);
            auto record = g.oathbook;
            loadGame("story.json", w, g, view);
            VERIFY(g.oathbook.choices == record.choices && g.oathbook.earned == record.earned);
        }
    }
    VERIFY(endings[1] == 16 && endings[2] == 32 && endings[3] == 16);
    for (int m = 2; m <= 7; m++) {
        w = World(847);
        g = Campaign();
        g.start(w, 0);
        g.beginOath(w, m, rules, 0, 60);
        auto& o = g.oathbook;
        VERIFY(!o.outcome);
        w.elapsed = o.deadline;
        g.tally(w);
        VERIFY(o.outcome == -1);
        o.outcome = 0;
        o.projects = o.journeys = g.exchangeHouse.banks[0].completed = g.staff.victories[0] =
            g.atlas.nation[0].returns = 100;
        g.atlas.nation[0].known.fill(1);
        g.tally(w);
        VERIFY(o.outcome == 1);
        o.chapter = 6;
        g.road.completed = g.ocean.fleets[0].wins = 100;
        w.elapsed = 36500;
        g.tally(w);
        VERIFY(count(o.earned.begin(), o.earned.end(), 0) == 0);
    }
    cout << "All 64 narrative paths, endings 16/32/16, migration, corruption and scenario triggers "
            "OK\n";
}
