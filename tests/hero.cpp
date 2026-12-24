#include "campaign.hpp"
#include "mesh.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <cmath>

using namespace std;
namespace fs = std::filesystem;
using namespace quest;
#define CHECK(test)                                                                                \
    do {                                                                                           \
        if (!(test)) {                                                                             \
            cerr << "Hero invariant " << __LINE__ << " " << #test << endl;                         \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)
int main(int argc, char** argv) {
    CHECK(argc == 2);
    World w(847);
    Campaign g(847);
    g.start(w, 0);
    auto& h = g.road;
    auto& m = h.body;
    auto act = [&](Act a, int n = 0) { return g.adventure(w, a, n); };
    CHECK(g.weapons.size() == 6 && h.skill.size() == 10 && h.valid());
    CHECK(walkers(6, 2, 12).size() > walkers(6, 2, 1).size());
    CHECK(!act(Visit, 60) && !act(Visit, 8) && act(Visit, 6));
    CHECK(!act(Enter, 1) && !act(Buy, 1));
    Input move;
    move.forward = 1;
    move.jump = true;
    g.stride(w, move, .1);
    CHECK(m.y > 0 && m.stamina < 100 && !act(Mount));
    move.jump = false;
    for (int j = 0; j < 11; j++)
        g.stride(w, move, .1);
    CHECK(m.y == 0 && abs(m.z + 7) < .3);
    move.forward = 0;
    move.right = 1;
    for (int j = 0; j < 20; j++)
        g.stride(w, move, .1);
    CHECK(m.x > 3.5 && m.x < 3.62 && !act(Mount));
    CHECK(act(Enter, 1) && !act(Mount));
    g.stock(6, trade::Arms) = 0;
    g.stock(6, trade::Iron) = g.stock(6, trade::Wood) = 2;
    auto& gold = w.states[0].gold;
    gold = 1000;
    int price = g.gearPrice(w, 1);
    CHECK(act(Buy, 1) && gold == 1000 - price && !act(Buy, 1));
    CHECK(h.skill[Craft] == 4 && g.stock(6, trade::Iron) == 1);
    g.stock(6, trade::Arms) = 5;
    g.stock(6, trade::Armour) = 5;
    for (int i : {4, 5, 7, 8, 9})
        CHECK(act(Buy, i));
    for (int i = 0; i < 6; i++)
        CHECK(act(Equip, i) && h.gear == i);
    CHECK(act(Equip, 8) && (h.worn & 256) && act(Leave));
    CHECK(act(Mount));
    move.right = 0;
    move.forward = 1;
    g.stride(w, move, .2);
    CHECK(m.pace > 7 && act(Mount));
    m.z = 3;
    CHECK(act(Enter, 3) && act(Contest) && act(Equip, 2));
    int purse = gold;
    Input thrust;
    thrust.attack = true;
    for (int i = 0; i < 600 && h.trial; i++)
        g.stride(w, thrust, .05);
    CHECK(!h.trial && h.duels == 1 && h.level > 1 && h.trophies == 1 && gold == purse + 90);
    m.x = 2.7;
    m.z = 3;
    CHECK(act(Enter, 3) && !act(Contest) && act(Leave));
    g.towns[6].ruin = 0;
    g.civic[6].crime = 0;
    g.towns[6].stock[0] = 1;
    g.goods[0] = 4;
    CHECK(act(Accept) && h.job == 2 && !act(Submit));
    g.goods[0] = 5;
    CHECK(act(Submit) && g.goods[0] == 0 && h.completed == 1 && !act(Submit));
    int rep = h.rep;
    h.nextJob = 0;
    CHECK(act(Threat) && h.rep == rep - 12 && !act(Threat));
    g.civic[6].crime = 65;
    h.nextJob = 0;
    CHECK(act(Accept) && h.job == 3 && act(Submit) && h.trial == 2);
    for (int i = 0; i < 200 && h.trial; i++)
        g.stride(w, {}, .1);
    CHECK(h.captive && h.wound && h.mode == Map && !act(Visit, 6));
    CHECK(act(Rescue, 0) && !h.captive && act(Visit, 6));
    m.x = -2.7;
    m.z = -7;
    CHECK(act(Enter, 0) && act(Rest) && !h.wound);
    CHECK(act(Leave) && act(Leave));

    World field(847);
    Campaign a(847);
    a.start(field, 0);
    a.near[8][9] = a.near[9][8] = true;
    CHECK(a.declare(field, 1));
    for (int side : {0, 1}) {
        a.troops[side] = 1000;
        a.ops.army[side].men = {100, 320, 240, 200, 140};
        a.sync(side);
    }
    a.palisades[8] = false;
    field.lands[8].building = "Мельница";
    field.lands[8].terrain = "Леса";
    CHECK(a.invade(field, 0, 9) && a.adventure(field, Enlist));
    vector<Fighter> men;
    for (int side : {0, 1})
        for (int lane = 0; lane < 3; lane++)
            a.formation(side, lane, men);
    CHECK(men.size() == 2000 && a.adventure(field, Order, 2));
    CHECK(a.adventure(field, Equip, 3) && a.adventure(field, Mount));
    a.stride(field, thrust, .1);
    CHECK(a.road.kills > 0 && a.b.men[1] == 1000 - a.road.kills && a.road.arrows == 23);
    CHECK(a.adventure(field, Leave) && a.adventure(field, Enlist) && a.road.arrows == 23);
    {
        World copy(1);
        Campaign battle(1);
        ViewState view;
        saveGame("horseman.json", field, a, view);
        loadGame("horseman.json", copy, battle, view);
        CHECK(battle.road.mode == quest::Front && battle.road.body.horse);
        CHECK(battle.road.kills == a.road.kills && battle.road.arrows == 23);
        CHECK(battle.b.men[1] == a.b.men[1]);
        battle.finish(copy, battle.player);
        CHECK(battle.road.trophies == 1 && battle.road.mode == Map);
    }
    a.road.health = 1;
    men.clear();
    a.formation(a.enemy, 1, men);
    a.road.body.x = men.back().x;
    a.road.body.z = men.back().z;
    a.stride(field, {}, .2);
    CHECK(a.road.fallen && a.road.wound && !a.adventure(field, Enlist));
    a.finish(field, a.enemy);
    CHECK(a.road.captive && a.adventure(field, Rescue, 1));

    World fresh(1);
    Campaign t(1);
    ViewState v;
    fs::copy_file(argv[1], "convoy-copy.json", fs::copy_options::overwrite_existing);
    fs::remove("convoy-copy.json.v15");
    loadGame("convoy-copy.json", fresh, t, v);
    CHECK(t.ocean.clash.active() && t.ocean.clash.units.at(2).fire == 5 && t.road.valid());
    saveGame("convoy-copy.json", fresh, t, v);
    CHECK(fs::file_size("convoy-copy.json.v15") == fs::file_size(argv[1]));
    CHECK(act(Visit, 6) && act(Mount));
    saveGame("journey.json", w, g, v);
    loadGame("journey.json", fresh, t, v);
    CHECK(t.road.body.horse && t.road.mode == TownWalk && t.road.skill == h.skill &&
          t.road.duels == 1);
    bool rejected = false;
    try {
        h.gear = 100;
        saveGame("bad-hero.json", w, g, v);
        loadGame("bad-hero.json", fresh, t, v);
    } catch (const exception&) {
        rejected = true;
    }
    CHECK(rejected && t.road.valid());
    relic::Mesh lantern("assets/models/lantern.obj"), standard("assets/models/standard.gltf");
    CHECK(lantern.faces.size() == 64 && standard.faces.size() == 768 && !standard.texture.empty());
    ofstream("broken.obj") << "v 0 0 0\nf 1 2 3\n";
    rejected = false;
    try {
        relic::Mesh invalid("broken.obj");
    } catch (const exception&) {
        rejected = true;
    }
    CHECK(rejected);
    cout << "Hero OK\n";
}
