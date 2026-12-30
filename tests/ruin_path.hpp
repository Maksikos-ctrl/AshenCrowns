#pragma once
#include "campaign.hpp"
#include <algorithm>
#include <queue>
#include <stdexcept>
inline std::vector<int> route25(const lore::Maze& m) {
    std::array<int, 117> via;
    via.fill(-1);
    std::array<int, 4> delta{-13, 1, 13, -1};
    std::queue<int> todo;
    todo.push(m.pos);
    via[m.pos] = 4;
    while (!todo.empty()) {
        int n = todo.front();
        todo.pop();
        for (int d = 0; d < 4; d++) {
            int j = n + delta[d];
            if (j < 0 || j >= 117 || abs(n % 13 - j % 13) > 1 || m.tiles[j] == '#' || via[j] != -1)
                continue;
            via[j] = d;
            todo.push(j);
        }
    }
    std::vector<int> path;
    for (int k = 102; k != m.pos;) {
        int d = via.at(k);
        if (d < 0 || d >= 4)
            throw std::runtime_error("No route to the guardian");
        path.push_back(d);
        k -= delta[d];
    }
    std::reverse(path.begin(), path.end());
    return path;
}
