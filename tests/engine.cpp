#include "ashen.hpp"
#include "mesh.hpp"
#include "jobs.hpp"
#include <iostream>
using namespace std;
void test(bool ok) {
    if (!ok)
        throw runtime_error("Engine Reforged check failed");
}
int main(int argc, char** argv) {
    test(argc == 2);
    ashen::Scheduler pool(1);
    test(pool.submit([&] { return pool.submit([] { return 42; }).get(); }).get() == 42);
    bool caught = false;
    try {
        pool.submit([] { throw invalid_argument("expected"); }).get();
    } catch (const invalid_argument&) {
        caught = true;
    }
    test(caught);
    vector<future<int>> batch;
    for (int i = 0; i < 200; i++)
        batch.push_back(pool.submit([i] { return i * i; }));
    for (int i = 0; i < 200; i++)
        test(batch[i].get() == i * i);
    World w(847);
    Campaign g(847);
    ViewState v;
    loadGame(argv[1], w, g, v);
    test(g.workshop.project != nullptr);
    auto s = studio::rebuild(*g.workshop.project);
    test(g.workshop.source == s.source);
    auto draft = *s.project;
    draft.places[0].fort ^= 1;
    auto revised = studio::rebuild(draft);
    test(revised.source != s.source);
    studio::launch(g, w, revised);
    saveGame("reforge-test.json", w, g, v);
    loadGame("reforge-test.json", w, g, v);
    test(g.workshop.source == revised.source);
    draft.places[0].port = 5;
    caught = false;
    try {
        studio::rebuild(draft);
    } catch (const exception&) {
        caught = true;
    }
    test(caught);
    ashen::Streamer tiles(w, 847);
    for (int x : {0, 1, 0, 9, 16, 15, 12, 11, 10, 9, 10}) {
        tiles.update({x * 32., 0});
        test(tiles.settle() && tiles.visible.size() == 49 && tiles.cached() <= 32);
    }
    test(tiles.reused >= 7);
    // A worker must not walk through a lot built after the original route was calculated.
    ashen::Population crowd(847);
    auto& district = g.domain.towns[0];
    for (auto& lot : district.lots)
        lot.kind = 1;
    crowd.step(g, 0, 9., 0.);
    auto& nav = crowd.navigation[0];
    test(nav.desired == 5 && nav.destination == 5 && nav.revisions == 1);
    crowd.step(g, 0, 9., .01);
    test(nav.revisions == 1);
    district.lots[5].kind = 2;
    crowd.step(g, 0, 9., .01);
    test(nav.revisions == 2 && nav.destination != 5);
    for (auto lot : crowd.motion[0].path)
        test(district.lots[lot].kind <= 1);
    district.lots[5].kind = 1;
    crowd.step(g, 0, 9., .01);
    test(nav.revisions == 3 && nav.destination == 5);
    for (int i = 1; i <= 200; i++) {
        tiles.update({double(i % 32) * 32., double(i % 23) * 32.});
        test(tiles.cached() <= 32 && tiles.visible.size() <= 49);
    }
    test(tiles.settle() && tiles.visible.size() == 49);
    relic::Mantle rig;
    auto a = rig.pose(.23, 0), b = rig.pose(.23, 1), c = rig.pose(.23, .5);
    for (int j = 0; j < 3; j++) {
        test(b[j] > a[j] && abs(c[j] - (a[j] + b[j]) * .5) < 1e-6);
        test(abs(rig.pose(3.23, 0)[j] - a[j]) < 1e-6);
    }
    cout << "save v25, studio, jobs, rig, cache OK, chunk hits " << tiles.reused << endl;
}
