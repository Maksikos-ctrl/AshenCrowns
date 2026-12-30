#include "campaign.hpp"
#include <iostream>
#include <numeric>
#include <filesystem>
#include <chrono>
#include <cmath>
using namespace std;
using namespace blue;
#define CHECK(b)                                                                                   \
    do {                                                                                           \
        if (!(b))                                                                                  \
            throw runtime_error("passage line " + to_string(__LINE__));                            \
    } while (false)
int main(int argc, char** argv) {
    CHECK(argc == 2);
    World w(847);
    Campaign g(847);
    ViewState v;
    filesystem::copy_file(argv[1], "legacy22.json", filesystem::copy_options::overwrite_existing);
    filesystem::remove("legacy22.json.v22");
    loadGame("legacy22.json", w, g, v);
    auto& p = g.passage;
    CHECK(p.valid() && p.shore() == 107 && g.council.realm[0].pending == 27 &&
          fleet().size() == 12);
    saveGame("legacy22.json", w, g, v);
    CHECK(filesystem::file_size("legacy22.json.v22") == filesystem::file_size(argv[1]));
    auto& cash = w.states[0].gold;
    cash = 50000;
    CHECK(p.act(g, w, Buy) && p.hold[0] == 1);
    CHECK(!p.act(g, w, Build, 11));
    g.atlas.nation[0].era = 3;
    for (int k = 0; k < 12; k++) {
        if ((p.owned & (1 << k)) == 0) {
            CHECK(p.act(g, w, Build, k) && p.order == k);
            w.elapsed = p.ready;
            p.month(g, w);
        }
        CHECK(p.act(g, w, Build, k) && p.kind == k && p.valid());
    }
    CHECK(p.act(g, w, Foot));
    for (int j = 0; j < 10; j++)
        p.step(g, w, .1, 0, -1);
    CHECK(p.act(g, w, Foot) && p.scene == Cabin);
    CHECK(p.act(g, w, Return));
    auto start = chrono::steady_clock::now();
    for (int j = 0; j < 4800; j++) {
        int k = j * 97 % 240;
        auto s = p.sector(k);
        p.x = s.x;
        p.z = s.z - s.radius - 6;
        p.stream();
        CHECK(p.shore() == k && p.tiles.size() <= 49 && p.valid());
    }
    cout << "jumps=4800 tiles=" << p.loads
         << " seconds=" << chrono::duration<double>(chrono::steady_clock::now() - start).count()
         << endl;
    auto dest = p.sector(108);
    p.x = dest.x;
    p.z = dest.z - dest.radius - 4;
    p.stream();
    CHECK(p.act(g, w, Return) && p.scene == Shore && p.act(g, w, Settle));
    for (int i = 1; i < 5; i++)
        CHECK(p.act(g, w, Improve, i));
    for (int j = 0; j < 8; j++)
        p.step(g, w, .1, 1, 1);
    CHECK(p.act(g, w, Dig) && !p.act(g, w, Dig));
    CHECK(p.act(g, w, Return) && p.act(g, w, Fish) && !p.act(g, w, Fish));
    CHECK(p.act(g, w, Licence) && p.act(g, w, Recruit));
    auto& realm = g.council.realm[0];
    realm.stability = 20;
    realm.laws[0] = 5;
    realm.laws[6] = 0;
    for (int i = 1; i <= 180; i++) {
        g.council.months = i;
        p.month(g, w);
        CHECK(p.valid());
    }
    CHECK(p.independent == 1 && p.foundations > 1);
    CHECK(p.act(g, w, Recall));
    for (auto& c : p.crew)
        c.spirit = 0;
    for (int j = 0; j < 62; j++)
        p.step(g, w, .1, 0, 0);
    CHECK(p.mutinies == 1 && p.valid());
    p.muster(100);
    p.exchange(g, w);
    CHECK(p.valid());
    saveGame("at-sea.json", w, g, v);
    Campaign other(3);
    World w2(3);
    loadGame("at-sea.json", w2, other, v);
    CHECK(other.passage.battle.size() == 100);
    while (p.scene == Fight) {
        p.exchange(g, w);
        other.passage.exchange(other, w2);
    }
    CHECK(p.valid() && other.passage.valid() && p.hull == other.passage.hull &&
          p.wins == other.passage.wins);
    p.hull = fleet()[p.kind].hp;
    p.muster(2);
    p.battle[1].x = -13;
    p.exchange(g, w);
    CHECK(p.act(g, w, Hook));
    p.walkerZ = p.villain;
    for (int j = 0; j < 12 && p.scene == Board; j++) {
        p.rest = 0;
        CHECK(p.act(g, w, Strike));
    }
    CHECK(p.scene == Fight && p.valid());
    p.exchange(g, w);
    CHECK(p.scene == Helm);
    p.battle.resize(101);
    CHECK(!p.valid());
    cout << "22 to 24, 12 plans, voyage, 240 sectors, crew, mutiny, market, colony, secession, 100 "
            "ship replay, boarding OK"
         << endl;
}
