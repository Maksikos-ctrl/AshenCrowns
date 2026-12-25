#include "campaign.hpp"
#include <filesystem>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;
#define VERIFY(x)                                                                                  \
    if (!(x))                                                                                      \
    throw runtime_error("Reborn check at " + to_string(__LINE__))
int main(int argc, char** argv) {
    VERIFY(argc == 2);
    World w(847);
    Campaign g(847);
    ViewState v;
    fs::copy_file(argv[1], "route.json", fs::copy_options::overwrite_existing);
    fs::remove("route.json.v17");
    loadGame("route.json", w, g, v);
    VERIFY(g.atlas.nation[0].aboard && g.atlas.course == 2 && g.domain.valid());
    int capital = w.states[0].capital - 1;
    VERIFY(!g.buildLot(w, capital, 0, 1) && !g.buildLot(w, capital, 60, 2));
    auto cash = w.states[0].gold;
    VERIFY(g.buildLot(w, capital, 15, 1) && w.states[0].gold == cash - 4);
    VERIFY(g.buildLot(w, capital, 14, 2) && !g.buildLot(w, capital, 14, 3));
    VERIFY(!g.buildLot(w, -1, 32, 1) && !g.buildLot(w, capital, 121, 1));
    saveGame("route.json", w, g, v);
    VERIFY(fs::file_size("route.json.v17") == fs::file_size(argv[1]));
    loadGame("route.json", w, g, v);
    VERIFY(g.domain.towns[capital].lots[14].ready == w.elapsed + crown::days(2));
    VERIFY(g.atlas.course == 2);
    w.elapsed = g.atlas.nation[0].due;
    g.progress(w);
    VERIFY(!g.atlas.nation[0].aboard && g.atlas.coast[6].seen);
    g.atlas.coast[0].seen = 1;
    w.states[0].gold = 500;
    for (int j = 0; j < 7; j++) {
        VERIFY(g.levyAbroad(w, 0));
    }
    VERIFY(g.sortie(w, 0, 0) && !g.levyAbroad(w, 0));
    saveGame("armies.json", w, g, v);
    loadGame("armies.json", w, g, v);
    w.elapsed += 35;
    g.frontier(w);
    VERIFY(g.domain.battles == 1 && g.atlas.coast[0].master == 0 && !g.sortie(w, 6, 0));
    w.elapsed += 721;
    g.domain.armies[6].men = 540;
    VERIFY(g.sortie(w, 6, 0));
    w.elapsed += 35;
    g.frontier(w);
    VERIFY(g.domain.battles == 2 && g.atlas.coast[0].master == 6);
    g.domain.armies[0].target = 120;
    saveGame("bad-corps.json", w, g, v);
    bool fail = false;
    try {
        loadGame("bad-corps.json", w, g, v);
    } catch (const exception&) {
        fail = true;
    }
    VERIFY(fail);
    cout << "Migrated voyage, city and overseas war OK\n";
}
