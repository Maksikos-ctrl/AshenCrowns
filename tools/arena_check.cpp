#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
using namespace std;
// A fixed controller. No parrying or added armour. Both tests use the same
// starting hero.
int main() {
    for (bool elite : {false, true})
        for (int type = 0; type < 6; type++) {
            int victories = 0, timedOut = 0;
            double time = 0, hp = 0;
            for (int seed = 845; seed <= 848; seed++) {
                World orig(seed);
                Campaign base(seed);
                base.start(orig, 0);
                for (int id = 10 * type; id < 10 * (type + 1); id++) {
                    World w = orig;
                    Campaign g = base;
                    w.states[0].gold = 500;
                    g.steel.elite = elite;
                    if (!g.outfit(w, 0, id, 0) || !g.muster(w, true))
                        return 1;
                    auto& h = g.road;
                    int tick = 0;
                    for (; h.trial && tick < 3600; tick++) {
                        quest::Input q;
                        const double dx = h.foeX - h.body.x, dz = h.foeZ - h.body.z;
                        double d = hypot(dx, dz);
                        q.turn = clamp(remainder(atan2(dx, dz) - h.body.yaw, 2 * acos(-1.)) * 60.,
                                       -3., 3.);
                        q.forward = d > 1.65 && type != 3 && type != 4;
                        q.attack = d < g.weapons[type].range + .3 * h.body.horse;
                        q.direction = g.steel.lastDir <= 0 ? 1 : -1;
                        g.stride(w, q, 1. / 60);
                    }
                    timedOut += !!h.trial;
                    victories += h.duels;
                    if (h.duels) {
                        time += tick / 60.;
                        hp += h.health;
                    }
                }
            }
            cout << "elite=" << elite << " type=" << type << " wins=" << victories
                 << "/40 timeout=" << timedOut;
            if (victories)
                cout << " win_s=" << time / victories << " hp=" << hp / victories;
            cout << endl;
        }
}
