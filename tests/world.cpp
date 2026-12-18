#include "world.hpp"
#include <iostream>
#define CHECK(x)                                                                                   \
    if (!(x)) {                                                                                    \
        std::cerr << "Failed line " << __LINE__ << "\n";                                           \
        return 1;                                                                                  \
    }
int main() {
    World a(42), b(42), c(43);
    Clock clock;
    clock.advance(a, 100);
    CHECK(a.elapsed == 0)
    clock.paused = false;
    for (int s = 1; s <= 5; s++) {
        int before = a.elapsed;
        clock.speed = s;
        clock.advance(a, 1);
        CHECK(a.elapsed - before == (1 << (s - 1)))
    }
    a = World(42);
    CHECK(!a.set_rate(0, 14, 15) && !a.set_rate(1, 7, 10) && !a.set_rate(0, 7, 21))
    CHECK(a.set_rate(0, 7, 20) && a.set_rate(1, 14, 5))
    auto gold = a.states[0].gold;
    int tax = a.forecast(0);
    int loy = a.lands[6].loyalty;
    for (int i = 0; i < 19; i++)
        a.tick();
    CHECK(a.day == 31 && a.states[0].gold == gold)
    a.tick();
    CHECK(a.day == 1 && a.month == 6 && a.states[0].gold == gold + tax &&
          a.lands[6].loyalty == loy - 3)
    a = World(42);
    for (int i = 0; i < 36525; i++) {
        a.tick();
        b.tick();
        c.tick();
    }
    CHECK(a.states[1].gold == b.states[1].gold && a.lands[0].pop == b.lands[0].pop &&
          a.states[0].gold != c.states[0].gold)
    a.year = 848;
    a.month = 2;
    a.day = 28;
    a.tick();
    CHECK(a.day == 29)
    a.tick();
    CHECK(a.month == 3 && a.day == 1)
    std::cout << "100 years + calendar + rates + reproducibility OK\n";
}
