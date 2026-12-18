#include "campaign.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace std;
#define CHECK(x)                                                                                   \
    do {                                                                                           \
        if (!(x)) {                                                                                \
            cerr << "Line " << __LINE__ << ": " << #x << endl;                                     \
            return 1;                                                                              \
        }                                                                                          \
    } while (false)
static void run(World& w, Campaign& g, int days) {
    for (int i = 0; i < days; i++) {
        g.day(w);
        if (g.event >= 0 && !g.choose(w, 1))
            g.choose(w, 0);
    }
}
int main() {
    World w(847);
    Campaign g;
    g.start(w, 0);
    w.month = 1;
    auto cold = g.climate(w, 24);
    CHECK(cold.snow > g.climate(w, 44).snow);
    w.month = 7;
    CHECK(g.climate(w, 24).degrees > cold.degrees && g.climate(w, 44).snow == 0);
    w.month = 5;
    CHECK(g.next(0) == 2 && g.nominate(w, 3) && g.next(0) == 3);
    CHECK(!g.appointRole(w, 2, 4) && g.appointRole(w, 5, 4) && g.overhead() == 8);
    CHECK(!g.grant(w, 4, 7) && g.grant(w, 5, 8) && g.baron(8) == 5);
    CHECK(g.grant(w, 5, 8) && g.baron(8) < 0);
    CHECK(g.scheme(w, 11, 1) && !g.scheme(w, 10, 2));
    int pop = w.lands[6].pop, forecast = g.income(w);
    CHECK(g.outbreak(w, 6, 2) && !g.outbreak(w, 6, 1));
    g.refresh(w);
    CHECK(g.income(w) < forecast);
    World z = w;
    Campaign c = g;
    CHECK(g.contain(w, 6) && g.cure(w));
    run(w, g, 14);
    run(z, c, 14);
    CHECK(w.lands[6].pop < pop && w.lands[6].pop > z.lands[6].pop);
    CHECK(g.line.casualties > 0 && g.revenue(w, 6) == 0);
    long long start = g.line.opening;
    run(w, g, 6);
    CHECK(g.line.history.size() == 1 && w.states[0].gold - start == g.line.history[0] &&
          g.line.expenses == 8);
    g.demise(w, 0, "Старость");
    CHECK(!g.living(0) && g.line.throne[0] == 3 && g.leaders[g.hero].name == g.court[3].name &&
          g.line.people[2].parent2 == 1);
    CHECK(!g.train(w, 0, 1) && !g.appointRole(w, 0, 1) && !g.marry(w, 0, 11));
    CHECK(g.line.alarm == 1 && g.line.reign[0] == 1);
    ViewState v;
    saveGame("s7-test", w, g, v);
    loadGame("s7-test", z, c, v);
    CHECK(c.line.target == 11 && c.line.throne[0] == 3 && c.line.place[6].illness == 2);
    run(w, g, 800);
    run(z, c, 800);
    CHECK(g.line.target < 0 && g.line.history.size() == 12);
    saveGame("s7-test", w, g, v);
    saveGame("s7-copy", z, c, v);
    auto read = [](string file) {
        ifstream f(file);
        return string(istreambuf_iterator<char>(f), {});
    };
    CHECK(read("s7-test") == read("s7-copy"));
    filesystem::remove("s7-test");
    filesystem::remove("s7-copy");
    int deaths = 0, treated = 0;
    for (int key = 1; key <= 80; key++) {
        World a(key);
        Campaign f(key);
        f.start(a, 0);
        f.line.people[0].illness = 2;
        f.line.people[0].recovery = 21;
        auto r = f;
        auto b = a;
        CHECK(r.cure(b));
        run(a, f, 21);
        run(b, r, 21);
        deaths += !f.living(0);
        treated += !r.living(0);
    }
    CHECK(deaths > treated && deaths < 80);
    cout << "Severe illness, 80 seeded cases: " << deaths << " deaths, " << treated
         << " treated deaths\n";
    World x(7);
    Campaign y(7);
    y.start(x, 1);
    run(x, y, 365 * 105);
    CHECK(x.elapsed == 365 * 105 && y.line.reign[0] >= 2);
    for (int j = 0; j < 6; j++)
        CHECK(y.living(y.line.throne[j]));
    cout << "105 years, transfers of player crown: " << y.line.reign[0] << endl;
}
