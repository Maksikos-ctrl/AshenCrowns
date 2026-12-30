// Long campaign with annual chapter/party activity. Reload the live campaign every 50 years.
#include "../tests/ruin_path.hpp"
#include <iostream>
#include <chrono>
#include <stdexcept>
using namespace std;
void ensure(bool ok) {
    if (!ok)
        throw runtime_error("Chronicle endurance invariant");
}
int main(int argc, char** argv) {
    int limit = argc > 1 ? stoi(argv[1]) : 500;
    unsigned seed = argc > 2 ? stoul(argv[2]) : 847;
    World w(seed);
    Campaign g(seed);
    g.start(w, 0);
    auto& b = g.book;
    auto act = [&](lore::Action a, int n = 0, int j = 0) { return b.perform(g, w, a, n, j); };
    auto play = [&]() {
        using namespace lore;
        if (b.tale == -1 || b.act == 3) {
            for (int i = 0; i < 5; i++)
                if (!b.outcomes[i]) {
                    act(Begin, i);
                    break;
                }
        }
        if (b.act < 3 && b.tale >= 0 && b.ready(g))
            act(Answer);
        if (b.act == 1 && !b.ready(g) && b.tale == 2 && g.passage.act(g, w, blue::Buy))
            g.passage.act(g, w, blue::Sell, 0);
        if (b.act == 1 && b.tale != 2 && !b.ready(g) && act(Enter, 1, 1)) {
            for (int d : route25(b.maze)) {
                if (!act(Move, d) || b.maze.tiles.empty())
                    break;
                if (b.maze.tiles[b.maze.pos] == '?')
                    act(Interact, b.maze.seed % 4);
            }
            while (!b.maze.tiles.empty() && b.maze.hp && b.maze.tiles[b.maze.pos] == 'G')
                ensure(act(Interact, b.maze.foe % 3));
            if (!b.maze.tiles.empty() && b.maze.tiles[b.maze.pos] == 'X')
                ensure(act(Interact));
            if (!b.maze.tiles.empty())
                ensure(act(Flee));
        }
        if (b.order.id < 0 && w.month == 1 && w.day == 1)
            act(Accept, 0);
        if (b.order.id >= 0) {
            auto& q = library().contracts.at(b.order.id);
            int input = q.item == 2 ? 0 : q.item == 4 ? 1 : -1;
            if (!act(Finish))
                act(Craft, input >= 0 && !b.bag[input] ? input : q.item);
        }
    };
    int loads = 0, steps = 0;
    for (int i : {4, 5, 6, 9}) {
        act(lore::Talk, i);
        act(lore::Invite, i);
    }
    while (w.year < 847 + limit || w.month < 5 || (w.month == 5 && w.day < 12)) {
        if (g.finished) {
            cout << "campaign finished early at " << w.elapsed << " days\n";
            return 2;
        }
        if (w.day <= 15)
            play();
        g.day(w);
        steps++;
        if (g.ocean.clash.active()) {
            while (g.ocean.clash.active())
                g.ocean.clash.tick(g.designs);
            g.finishSea(w, g.ocean.clash);
        }
        if (g.b.land)
            g.resolve(w);
        g.report.clear();
        g.ops.notice = 0;
        if (g.event >= 0)
            ensure(g.choose(w, 1) || g.choose(w, 0));
        if (g.war && g.offer)
            g.sign(w, {});
        if (g.war && w.elapsed - g.begin > 32 && w.states[0].gold > 350)
            g.sign(w, {});
        if (w.day != 1)
            continue;
        ensure(b.valid() && g.road.valid() && g.passage.valid() && g.council.valid());
        if (g.troops[g.player] < 140)
            g.recruit(w, g.player);
        g.merchants(w, g.player);
        g.exploreAI(w, g.player);
        g.faithAI(w, g.player);
        if (w.month == 5 && (w.year - 847) > 0 && (w.year - 847) % 50 == 0) {
            auto old = b;
            auto rng = w.rng;
            saveGame("chronicles-long.json", w, g, {});
            ViewState view;
            loadGame("chronicles-long.json", w, g, view);
            ensure(old.pages.size() == b.pages.size() && old.completed == b.completed &&
                   old.outcomes == b.outcomes && old.order.id == b.order.id && rng == w.rng);
            loads++;
            cout << "year=" << w.year - 847 << " pages=" << b.pages.size()
                 << " orders=" << b.completed << " party=" << b.party()
                 << " gold=" << w.states[0].gold << " endings=";
            for (int f : b.outcomes)
                cout << f;
            cout << endl;
        }
    }
    cout << "ticks=" << steps << " loads=" << loads << " level=" << g.road.level
         << " orders=" << b.completed << endl;
}
