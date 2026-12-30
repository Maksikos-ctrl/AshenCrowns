#include "ruin_path.hpp"
#include <iostream>
#include <set>
#include <fstream>
using namespace std;
using namespace lore;
#define CHECK(b)                                                                                   \
    do {                                                                                           \
        if (!(b))                                                                                  \
            throw runtime_error("legends line " + to_string(__LINE__));                            \
    } while (false)
// Play through both gates using only public commands, including a real voyage sale.
static void play(int tale, int policy) {
    World w(847);
    Campaign g(847);
    g.start(w, 0);
    auto& b = g.book;
    auto act = [&](Action a, int n = 0, int j = 0) { return b.perform(g, w, a, n, j); };
    for (int i : {6, 4, 5, tale == 4 ? 9 : 0})
        CHECK(act(Talk, i) && act(Invite, i));
    CHECK(act(Begin, tale) && act(Answer, policy == 0));
    if (tale == 2) {
        CHECK(g.passage.act(g, w, blue::Buy));
        CHECK(g.passage.act(g, w, blue::Sell, 0));
    } else {
        CHECK(act(Enter, 1, 1));
        auto& m = b.maze;
        for (int d : route25(m)) {
            CHECK(act(Move, d) && !m.tiles.empty());
            if (m.tiles[m.pos] == '?')
                CHECK(act(Interact, m.seed % 4));
        }
        for (int j = 0; j < 20 && m.hp; j++)
            CHECK(act(Interact, m.foe % 3));
        CHECK(!m.tiles.empty() && m.tiles[m.pos] == 'X' && act(Interact));
    }
    CHECK(b.ready(g) && act(Answer, policy != 2) && act(Accept, 0));
    auto& q = library().contracts.at(b.order.id);
    CHECK(q.type < 6);
    for (int i = 0; i < 20 && b.bag[q.item] < q.amount; i++) {
        int input = q.item == 2 ? 0 : q.item == 4 ? 1 : -1;
        CHECK(act(Craft, input >= 0 && !b.bag[input] ? input : q.item));
        g.day(w);
        if (g.event >= 0)
            CHECK(g.choose(w, 1) || g.choose(w, 0));
    }
    CHECK(act(Finish) && act(Answer, policy != 2) && b.valid() && b.act == 3);
    string path = "legends-flow.json";
    saveGame(path, w, g, {});
    int outcome = b.ending;
    ViewState v;
    loadGame(path, w, g, v);
    CHECK(outcome == policy && b.ending == outcome && b.outcomes[tale] == outcome + 1);
    cout << "tale " << tale << " policy " << policy << " ending " << outcome << endl;
}

int main(int argc, char** argv) {
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 3; j++)
            play(i, j);
    CHECK(argc == 2);
    World w(847);
    Campaign g(847);
    ViewState v;
    string path = "migration23.json";
    filesystem::copy_file(argv[1], path, filesystem::copy_options::overwrite_existing);
    filesystem::remove(path + ".v23");
    loadGame(path, w, g, v);
    auto& b = g.book;
    auto act = [&](Action a, int n = 0, int j = 0) { return b.perform(g, w, a, n, j); };
    CHECK(g.passage.hold[0] == 1 && g.council.realm[0].pending == 27 && b.valid() &&
          b.pages.empty());
    CHECK(act(Begin, 1) && act(Talk, 0) && act(Invite, 0) && act(Accept, 0) && act(Enter, 1, 7));
    auto maze = b.maze.tiles;
    int q = b.order.id;
    saveGame(path, w, g, v);
    CHECK(filesystem::file_size(path + ".v23") == filesystem::file_size(argv[1]));
    b = {};
    loadGame(path, w, g, v);
    CHECK(b.bonds[0].party && b.order.id == q && b.maze.tiles == maze && b.tale == 1 && act(Flee));
    b.relic = 51;
    CHECK(!b.valid());
    b.relic = -1;
    b.note(w, {"<bad&>", "<bad&>", "<bad&>"});
    for (int lang = 0; lang < 3; lang++) {
        b.publish(g, w, "chronicle-test.html", lang);
        ifstream h("chronicle-test.html");
        string html((istreambuf_iterator<char>(h)), {});
        CHECK(html.find("&lt;bad&amp;&gt;") != string::npos && html.find("<bad&>") == string::npos);
    }
    b = {};
    g.road.skill.fill(0);
    auto& gov = g.council.realm[g.player];
    gov.mandate = 56;
    CHECK(act(Begin, 0) && act(Answer, 0) && b.score == 0 && gov.mandate == 53);
    CHECK(!act(Answer, 1) && !act(Begin, 2));
    set<int> finals;
    for (int tale = 0; tale < 5; tale++)
        for (int mask = 0; mask < 8; mask++) {
            b = {};
            g.road.skill.fill(40);
            CHECK(act(Begin, tale));
            for (int i = 0; i < 3; i++) {
                if (i) {
                    CHECK(!b.ready(g));
                    if (i == 2)
                        b.completed++;
                    else if (tale == 2)
                        g.passage.days++;
                    else
                        b.expeditions++;
                }
                CHECK(b.ready(g) && act(Answer, (mask >> i) & 1));
            }
            CHECK(b.valid() &&
                  b.ending == (mask == 0   ? 2
                               : mask == 7 ? 0
                                           : 1) &&
                  !act(Answer) && !act(Begin, tale));
            finals.insert(tale * 3 + b.ending);
        }
    CHECK(finals.size() == 15);
    b = {};
    set<int> ids;
    for (int week = 0; week < 5000; week++) {
        w.elapsed = week * 7;
        auto list = b.offers(g, w);
        for (int i = 0; i < 4; i++) {
            CHECK(list[i].id == b.offers(g, w)[i].id && list[i].due > w.elapsed);
            ids.insert(list[i].id);
        }
    }
    cout << "templates " << ids.size() << endl;
    CHECK(ids.size() == 150);
    w.elapsed = 0;
    g.starved[g.player] = true;
    CHECK(act(Accept, 0) && !act(Accept, 1) && !act(Finish));
    auto& job = library().contracts[b.order.id];
    CHECK(job.type == 0);
    b.bag[job.item] = job.amount;
    int before = w.states[0].gold;
    CHECK(act(Finish) && w.states[0].gold > before && b.bag[job.item] == 0 && b.completed == 1 &&
          !act(Finish));
    CHECK(act(Accept, 2));
    w.elapsed = b.order.due + 1;
    b.day(g, w);
    CHECK(b.order.id == -1);
    b = {};
    g.road.skill.fill(1);
    for (int i = 0; i < 24; i++) {
        CHECK(act(Talk, i) && !act(Talk, i));
        if (i < 4)
            CHECK(act(Invite, i));
        else
            CHECK(!act(Invite, i));
    }
    CHECK(b.party() == 4 && !act(Court, 0) && !act(Personal, 0));
    b.bag[0] = b.bag[1] = 1;
    CHECK(act(Personal, 0) && !act(Personal, 0) && act(Personal, 1));
    ++w.elapsed;
    CHECK(act(Talk, 0) && act(Talk, 1) && act(Court, 0) && !act(Court, 1));
    for (int j = 0; j < 4; j++) {
        w.elapsed++;
        CHECK(act(Talk, 0, 1));
    }
    CHECK(!b.bonds[0].party && !b.bonds[0].romance && b.bonds[0].trust <= -10 && act(Court, 1));
    g.road.learn(0, 200000);
    CHECK(g.road.level == 100 && g.road.valid());
    w.states[0].gold = 50000;
    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 10; j++)
            CHECK(act(Train, i));
        CHECK(!act(Train, i));
        w.elapsed++;
        CHECK(act(Craft, i) && !act(Craft, i) && b.made[i] >= 4);
    }
    set<int> opponents;
    int solved = 0;
    for (int i = 0; i < 250; i++) {
        g.road.health = 100;
        w.elapsed++;
        CHECK(act(Enter, i % 2, i % 60));
        auto& m = b.maze;
        opponents.insert(m.foe);
        CHECK(!act(Talk, 0));
        for (int step : route25(m)) {
            CHECK(act(Move, step) && !m.tiles.empty());
            if (m.tiles[m.pos] == '?') {
                CHECK(!act(Move, 0) && act(Interact, m.seed % 4));
                solved++;
            }
            if (m.tiles[m.pos] == '$' || m.tiles[m.pos] == '*')
                CHECK(act(Interact));
        }
        for (int j = 0; j < 15 && m.hp; j++)
            CHECK(act(Interact, m.foe % 3));
        CHECK(!m.tiles.empty() && m.tiles[m.pos] == 'X' && act(Interact) && !act(Enter));
        if (i < 50)
            CHECK(act(Monument, b.relic));
        CHECK(b.valid());
    }
    CHECK(opponents.size() == 20 && b.legacy == 50 && solved && b.history[0] == 125 &&
          b.history[1] == 125);
    for (int j = 0; j < 600; j++)
        b.note(w, {"a", "b", "c"});
    CHECK(b.pages.size() > 480 && b.pages.size() <= 512 && b.pages.back().line[0] == "a" &&
          b.valid());
    cout << "40 story paths, 15 endings, failure, 24 bonds, migration 23 to 24, 120 ranks, 250 "
            "expeditions, 20 guards, 50 monuments, "
         << solved << " riddles OK\n";
}
