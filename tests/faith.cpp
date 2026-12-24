#include "campaign.hpp"
#include <iostream>
#include <filesystem>
#include <stdexcept>
using namespace faith;
#define check(x)                                                                                   \
    do {                                                                                           \
        if (!(x))                                                                                  \
            throw std::runtime_error("Faith test line " + std::to_string(__LINE__));               \
    } while (false)
int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    World w(847);
    Campaign g(847);
    g.start(w, 0);
    auto& c = g.church.synods[0];
    auto& seat = g.church.places[6];
    check(g.creeds.size() == 5 && g.studies.size() == 9 && g.validFaith());
    check(!g.ritual(w, 0, Build, 13) && !g.ritual(w, 0, Build, 120) &&
          !g.ritual(w, 0, Research, 4));
    w.states[0].gold = 5000;
    check(g.ritual(w, 0, Build, 6) && g.ritual(w, 0, Build, 6) && !g.ritual(w, 0, Build, 6));
    check(g.ritual(w, 0, College, 6) && !g.ritual(w, 0, College, 6));
    check(g.ritual(w, 0, Reform, 2) && c.schisms > 0 && seat.division);
    check(!g.ritual(w, 0, Crusade, 1) && !g.ritual(w, 0, Reform, 1));
    check(g.ritual(w, 0, Heal, 6) && !seat.division);
    check(g.ritual(w, 0, Feast) && !g.ritual(w, 0, Feast));
    check(g.ritual(w, 0, Journey, 0) && !g.ritual(w, 0, Journey, 0));
    check(g.ritual(w, 0, Teach, 2) && g.ritual(w, 0, Edict, 1));
    int skill = g.leaders[0].skills[2];
    auto& border = g.church.places[0];
    check(g.ritual(w, 0, Outreach, 0) && g.ritual(w, 0, Build, 1) && g.ritual(w, 0, Mission, 1));
    for (int j = 0; j < 52; j++) {
        w.elapsed += 30;
        g.faithMonth(w);
        check(g.validFaith());
    }
    check(g.leaders[0].skills[2] > skill && c.knows(0) && g.ritual(w, 0, Research, 2));
    check(g.church.pilgrimages && c.pilgrim == -1 && border.culture == 0 && !border.integrate);
    check(g.church.places[1].rite == 0 && !g.church.places[1].convert);
    check(g.ritual(w, 0, Treaty, 1) && g.ritual(w, 0, Journey, 1));
    check(g.ritual(w, 0, Adopt, 4) && w.states[0].faith == g.creeds[4].name);
    auto& island = g.ocean.islands[3];
    island.owner = 0;
    check(g.ritual(w, 0, Build, 63));
    g.church.places[63].integrate = true;
    island.owner = 1;
    g.faithMonth(w);
    check(g.church.places[63].host == 1 && g.church.places[63].unionProgress == 0);
    World w2(12);
    Campaign other(12);
    other.start(w2, 0);
    other.near[14][7] = other.near[7][14] = true;
    check(other.ritual(w2, 0, Crusade, 1) && other.war && other.church.synods[0].holy == 1);
    check(other.sign(w2, {}) && other.church.synods[0].holy == -1);
    ViewState view;
    fs::copy_file(argv[1], "old14.json", fs::copy_options::overwrite_existing);
    fs::remove("old14.json.v14");
    loadGame("old14.json", w2, other, view);
    check(other.ocean.clash.active() && other.ocean.clash.units.at(2).fire == 5 &&
          other.validFaith());
    auto& synod = other.church.synods[other.player];
    synod.devotion = 201;
    synod.points = 12;
    saveGame("old14.json", w2, other, view);
    check(fs::file_size("old14.json.v14") == fs::file_size(argv[1]));
    loadGame("old14.json", w, g, view);
    check(g.church.synods[g.player].devotion == 201 && g.church.synods[g.player].points == 12);
    g.church.places[4].culture = 6;
    saveGame("invalid15.json", w, g, view);
    bool rejected = false;
    try {
        loadGame("invalid15.json", w2, other, view);
    } catch (const std::exception&) {
        rejected = true;
    }
    check(rejected && other.validFaith() && other.ocean.clash.active());
    std::cout << "Faith, synods, culture, teaching, treaties, holy war, migration from v14 OK\n";
}
