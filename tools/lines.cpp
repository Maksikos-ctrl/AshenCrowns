#include "campaign.hpp"
#include <iostream>
#include <chrono>
#include <algorithm>
#include <vector>
#include <ctime>
using namespace std;
int main() {
    for (int count : {500, 1000, 2000, 5000}) {
        World w(847);
        Campaign g(847);
        g.start(w, 0);
        g.near[8][9] = g.near[9][8] = true;
        if (!g.declare(w, 1))
            return 1;
        for (int a : {0, 1}) {
            int n = count / 2;
            g.troops[a] = n;
            g.ops.army[a].men = {n / 10, n * 32 / 100, n * 24 / 100, n / 5, n * 14 / 100};
            g.sync(a);
        }
        g.palisades[8] = false;
        w.lands[8].building = "Мельница";
        w.lands[8].terrain = "Леса";
        if (!g.invade(w, 0, 9))
            return 2;
        auto initial = g.steel.line;
        vector<double> us;
        int checksum = 0;
        for (int i = -100; i < 1200; i++) {
            if (i % 30 == 0)
                g.steel.line = initial;
            g.b.step = i + 100;
            auto begin = chrono::steady_clock::now();
            g.duelLines();
            double elapsed =
                chrono::duration<double, micro>(chrono::steady_clock::now() - begin).count();
            if (i >= 0)
                us.push_back(elapsed);
            for (auto& agent : g.steel.line)
                checksum += agent.target + agent.life + agent.energy + agent.action;
        }
        sort(us.begin(), us.end());
        cout << count << "," << us[599] << "," << us[1139] << "," << us[1187] << "," << us.back()
             << "," << checksum << endl;
    }
}
