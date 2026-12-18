#include "campaign.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
using namespace std;
#define CHECK(x)                                                                                   \
    if (!(x)) {                                                                                    \
        cerr << "Line " << __LINE__ << endl;                                                       \
        return 1;                                                                                  \
    }
int main() {
    World w(723);
    Campaign g(723);
    g.start(w, 0);
    for (auto& p : w.lands)
        for (auto& q : w.lands)
            if (p.id != q.id)
                g.near[p.id][q.id] = true;
    CHECK(g.declare(w, 1))
    CHECK(g.invade(w, 0, 9))
    g.b.men[1] = 15;
    g.finish(w, 0);
    g.report.clear();
    CHECK(g.offer == 2 && g.limit(w) == 1 && g.options(w).size() == 3 && w.lands[8].owner == 1)
    CHECK(!g.sign(w, {9, 9}) && !g.sign(w, {7}))
    auto id = g.options(w)[1];
    CHECK(g.sign(w, {id}) && w.lands[id - 1].owner == 0 && w.lands[8].owner == 1 &&
          !g.declare(w, 1))
    CHECK(g.court.size() == 36 && !g.marry(w, 2, 11) && g.train(w, 2, 0) && g.marry(w, 4, 11))
    CHECK(g.appoint(w, 5) && g.feast(w) && !g.feast(w))
    auto run = [](World& w, Campaign& g, int days) {
        for (int i = 0; i < days; i++) {
            g.day(w);
            if (g.event >= 0 && !g.choose(w, 1))
                g.choose(w, 0);
        }
    };
    run(w, g, 90);
    CHECK(!g.court[2].due && g.court[2].job == 0)
    run(w, g, 191);
    CHECK(g.court.size() >= 43 && g.court[4].spouse == 11)
    CHECK(g.revision > 1 && g.letters.size() > 4)
    ViewState v{3, 4, 2, -200, -500, .65, true};
    saveGame("test05.json", w, g, v);
    World a(0);
    Campaign c;
    ViewState vv;
    for (int i = 0; i < 61; i++)
        copy_n(g.near[i], 61, c.near[i]);
    loadGame("test05.json", a, c, vv);
    CHECK(vv.selected == 3 && vv.speed == 4 && c.letters == g.letters && a.rng == w.rng)
    run(w, g, 360);
    run(a, c, 360);
    saveGame("test05.json", w, g, v);
    saveGame("other05.json", a, c, vv);
    auto bytes = [](string name) {
        ifstream f(name);
        return string(istreambuf_iterator<char>(f), {});
    };
    CHECK(bytes("test05.json") == bytes("other05.json"))
    ofstream("other05.json") << "{";
    bool rejected = false;
    try {
        loadGame("other05.json", a, c, vv);
    } catch (...) {
        rejected = true;
    }
    CHECK(rejected && a.elapsed == w.elapsed)
    filesystem::remove("test05.json");
    filesystem::remove("other05.json");
    World z(1);
    Campaign x;
    x.start(z, 0);
    x.enemy = 1;
    x.war = true;
    x.held = {4, 5, 9};
    x.offer = 2;
    CHECK(x.limit(z) == 2 && !x.sign(z, {4, 5, 9}) && x.sign(z, {4, 9}) && z.lands[4].owner == 1)
    World y(1);
    Campaign h;
    h.start(y, 0);
    h.near[8][9] = h.near[9][8] = true;
    CHECK(h.declare(y, 1) && h.invade(y, 0, 9));
    h.fight(y, 5);
    saveGame("duel05.json", y, h, v);
    loadGame("duel05.json", a, c, vv);
    h.fight(y, 30);
    c.fight(a, 30);
    CHECK(h.report == c.report && h.troops == c.troops)
    filesystem::remove("duel05.json");
}
