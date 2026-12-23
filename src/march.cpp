#include "campaign.hpp"
#include <algorithm>
#include <numeric>
#include <queue>
using namespace std;
void Campaign::deploy(const World& w) {
    for (int i = 0; i < 6; i++) {
        auto& f = ops.army[i];
        f.pos = w.states[i].capital;
        for (int j = 1; j < 5; j++)
            f.men[j] = troops[i] * (j == 1 ? 32 : j == 2 ? 22 : j == 3 ? 12 : 9) / 100;
        sync(i);
        for (int k = 1; k < 5; k++)
            if (f.men[k])
                f.xp[k] = 50;
    }
}
void Campaign::sync(int i) {
    auto& f = ops.army[i];
    int target = troops[i];
    if (i == player && second.pos) {
        if (fieldSize(i, true) > target) {
            int left = target;
            for (auto& n : second.men) {
                n = min(left, n);
                left -= n;
            }
            if (!target)
                dismissSecond();
        }
        target -= fieldSize(i, true);
    }
    int n = fieldSize(i);
    if (n < target)
        f.men[0] += target - n;
    else if (n > target) {
        int kept = 0;
        for (int j = 0; j < 5; j++) {
            kept += f.men[j];
            f.men[j] = kept * target / n - (kept - f.men[j]) * target / n;
        }
    }
    for (int j = 0; j < 5; j++)
        if (!f.men[j])
            f.xp[j] = 0;
}
int Campaign::quote(int k) const {
    return units[k].price * (hero == 4 ? 80 : 100) / 100;
}
int Campaign::wagesFor(int i) const {
    int n = 0;
    for (int k = 0; k < 5; k++)
        n += (ops.army[i].men[k] + (i == player ? second.men[k] : 0)) * units[k].wage;
    return (n + 9) / 10;
}
bool Campaign::moving(int i) const {
    for (auto& c : ops.columns)
        if (c.side == i && c.kind == 0 && !c.route.empty())
            return true;
    return false;
}
int Campaign::incoming(int side) const {
    if (side < 0)
        side = player;
    int n = 0;
    for (auto& c : ops.columns)
        if (c.kind == 1 && c.side == side)
            n += 10;
    return n;
}
vector<int> Campaign::path(const World& w, int side, int from, int end) const {
    if (from < 1 || from > 60 || end < 1 || end > 60)
        return {};
    int prev[61]{};
    queue<int> q;
    q.push(from);
    prev[from] = -1;
    while (!q.empty()) {
        int i = q.front();
        q.pop();
        if (i == end) {
            vector<int> r;
            while (i != from) {
                r.push_back(i);
                i = prev[i];
            }
            reverse(r.begin(), r.end());
            return r;
        }
        for (int j = 1; j <= 60; j++)
            if (near[i][j] && !prev[j] && (w.lands[j - 1].owner == side || j == end)) {
                prev[j] = i;
                q.push(j);
            }
    }
    return {};
}
int Campaign::travelDays(const World& w, int id) const {
    auto& p = w.lands[id - 1];
    auto sky = climate(w, id - 1);
    return (p.terrain == "Горы"   ? 7
            : p.terrain == "Леса" ? 5
                                  : 4) +
           (w.month <= 2 || w.month == 12 ? 2 : 0) +
           (sky.kind == 3   ? 2
            : sky.kind == 4 ? 1
                            : 0);
}
void Campaign::leg(const World& w, Column& c) const {
    c.duration = c.left = travelDays(w, c.route.front());
}
bool Campaign::march(World& w, int side, int id, bool extra) {
    if (b.land || side < 0 || side >= 6 || (extra && (side != player || !second.pos)))
        return false;
    auto& f = extra ? second : ops.army[side];
    if (id < 1 || id > 60 || (extra ? marchingSecond() : (incoming(side) || moving(side))) ||
        f.training >= 0 || !f.pos || id == f.pos)
        return false;
    bool attack = w.lands[id - 1].owner != side;
    auto& taken = side == player ? held : lost;
    if (attack && (taken.size() >= 3 || find(taken.begin(), taken.end(), id) != taken.end()))
        return false;
    if (attack &&
        (!war || offer >= 2 || fieldSize(side, extra) < 20 ||
         w.lands[id - 1].owner != (side == player ? enemy : player) || !border(w, side, id) ||
         w.states[side].gold < (side == player ? marchCost() : 45) ||
         (side == player && w.elapsed < ready)))
        return false;
    for (auto& march : ops.columns)
        if (attack && march.side == side && march.type && (march.kind == 0 || march.kind == 3) &&
            !march.route.empty() && march.route.back() == id)
            return false;
    Column c{side, extra ? 3 : 0, attack ? 1 : 0, f.pos};
    c.route = path(w, side, f.pos, id);
    if (c.route.empty())
        return false;
    leg(w, c);
    ops.columns.push_back(c);
    if (attack && side == player && !moving(enemy))
        march(w, enemy, id);
    if (side == player || attack)
        note(w, w.states[side].name + " • марш на " + w.lands[id - 1].name);
    return true;
}
bool Campaign::hire(World& w, int id, int k) {
    return muster(w, player, id, k);
}
bool Campaign::muster(World& w, int side, int id, int k) {
    auto& f = ops.army[side];
    if (id < 1 || id > 60 || k < 0 || k >= 5 || moving(side) || !f.pos ||
        w.lands[f.pos - 1].owner != side || troops[side] + incoming(side) + 10 > tactics::limit)
        return false;
    auto& p = w.lands[id - 1];
    int price = side == player ? quote(k) : units[k].price;
    if (p.owner != side || w.elapsed < ops.muster[id - 1] || w.states[side].gold < price ||
        p.pop < 600)
        return false;
    Column c{side, 1, k, id};
    c.route = path(w, side, id, f.pos);
    if (id != f.pos && c.route.empty())
        return false;
    // A first stationary leg represents assembly at the recruiting town.
    c.route.insert(c.route.begin(), id);
    c.duration = c.left = k ? 2 : 4;
    ops.columns.push_back(c);
    ops.muster[id - 1] = w.elapsed + 20;
    w.states[side].gold -= price;
    p.pop -= 10;
    if (side == player)
        note(w, p.name + " • сбор: " + units[k].name);
    return true;
}
bool Campaign::drill(World& w, int k) {
    auto& f = ops.army[player];
    if (k < 0 || k >= 5 || !f.men[k] || f.xp[k] >= 200 || moving(player) || f.training >= 0 ||
        w.states[player].gold < 25)
        return false;
    f.training = k;
    f.until = w.elapsed + 10;
    w.states[player].gold -= 25;
    return true;
}
bool Campaign::promote(World& w, int k) {
    auto& f = ops.army[player];
    int src = k <= 2 ? 0 : k == 3 ? 2 : 1;
    if (k < 1 || k > 4 || moving(player) || f.training >= 0 || f.men[src] < 10 ||
        f.xp[src] < (k > 2 ? 100 : 50) || w.states[player].gold < quote(k) / 2)
        return false;
    w.states[player].gold -= quote(k) / 2;
    f.men[src] -= 10;
    f.xp[k] = (f.xp[k] * f.men[k] + max(50, f.xp[src] - 50) * 10) / (f.men[k] + 10);
    f.men[k] += 10;
    sync(player);
    return true;
}
int Campaign::proceeds(const World& w, int id, int k) const {
    auto& p = w.lands[id - 1];
    auto& t = towns[id - 1];
    bool premium = (k == 0 && (p.terrain == "Горы" || p.terrain == "Леса")) ||
                   (k == 1 && p.terrain == "Степь") ||
                   (k == 2 && (p.building == "Крепость" || war));
    int n = clamp(100 - t.stock[k], 0, 10);
    return n * (price(w, id - 1, k) + (premium ? 2 : 0));
}
bool Campaign::caravan(World& w, int id, int k) {
    if (id < 1 || id > 60 || k < 0 || k > 2 || ops.cargo >= 0 || w.lands[id - 1].owner != player)
        return false;
    auto& f = w.states[player];
    int home = f.capital;
    if (!home || towns[id - 1].stock[k] > 90)
        return false;
    int cost = 10 * price(w, home - 1, k) + 4;
    if (f.gold < cost || towns[home - 1].stock[k] < 10 || home == id)
        return false;
    Column c{player, 2, k, home};
    c.route = path(w, player, home, id);
    if (c.route.empty())
        return false;
    towns[home - 1].stock[k] -= 10;
    f.gold -= cost;
    ops.cargo = cost;
    leg(w, c);
    ops.columns.push_back(c);
    return true;
}
void Campaign::advance(World& w) {
    for (int i = 0; i < 6; i++) {
        auto& f = ops.army[i];
        int home = w.states[i].capital;
        if (!home) {
            f.pos = 0;
            continue;
        }
        if (!f.pos || (w.lands[f.pos - 1].owner != i && !(war && (i == player || i == enemy))))
            f.pos = home;
        if (f.training >= 0 && w.elapsed >= f.until) {
            int k = f.training;
            f.training = -1;
            if (f.men[k])
                f.xp[k] = min(200, f.xp[k] + 50);
            note(w, "Обучение завершено • " + units[k].name);
        }
        if (!moving(i) && w.lands[f.pos - 1].owner == i && w.elapsed % 3 == 0 && f.food <= 55 &&
            towns[f.pos - 1].stock[0] > 4) {
            towns[f.pos - 1].stock[0]--;
            f.food += 5;
        }
    }
    if (second.pos && !marchingSecond() && w.lands[second.pos - 1].owner == player &&
        w.elapsed % 3 == 0 && second.food <= 55 && towns[second.pos - 1].stock[0] > 4) {
        towns[second.pos - 1].stock[0]--;
        second.food += 5;
    }
    for (int j = int(ops.columns.size()) - 1; j >= 0; j--) {
        auto& c = ops.columns[j];
        bool army = c.kind == 0 || c.kind == 3;
        auto& f = c.kind == 3 ? second : ops.army[c.side];
        if (!w.states[c.side].capital || c.route.empty()) {
            ops.columns.erase(ops.columns.begin() + j);
            continue;
        }
        if (army)
            f.food = max(0, f.food - (fieldSize(c.side, c.kind == 3) > 150 ? 2 : 1));
        if (--c.left > 0)
            continue;
        int id = c.route.front();
        c.route.erase(c.route.begin());
        bool done = c.route.empty();
        int a = c.side, k = c.type;
        if (w.lands[id - 1].owner != a && !(done && army && k)) {
            if (c.kind == 2)
                ops.cargo = -1;
            if (a == player)
                note(w, "Дорога перерезана у " + w.lands[id - 1].name);
            ops.columns.erase(ops.columns.begin() + j);
            continue;
        }
        c.from = id;
        if (army && (!done || !k))
            f.pos = id;
        if (!done) {
            leg(w, c);
            continue;
        }
        int kind = c.kind;
        ops.columns.erase(ops.columns.begin() + j);
        if (kind == 1) {
            if (f.pos != id) {
                auto route = path(w, a, id, f.pos);
                if (!route.empty() && w.lands[f.pos - 1].owner == a) {
                    Column next{a, 1, k, id};
                    next.route = route;
                    leg(w, next);
                    ops.columns.push_back(next);
                    continue;
                }
            }
            int add = min(10, tactics::limit - troops[a]);
            if (add) {
                f.xp[k] = (f.men[k] * f.xp[k] + add * (k ? 50 : 0)) / (f.men[k] + add);
                f.men[k] += add;
                troops[a] += add;
            }
            if (a == player)
                note(w, units[k].name + " • в строй вступило " + to_string(add));
        } else if (kind == 2) {
            auto& t = towns[id - 1];
            int gain = proceeds(w, id, k);
            t.stock[k] = min(100, t.stock[k] + 10);
            w.states[a].gold += gain;
            note(w, t.name + " • итог каравана: " + to_string(gain - ops.cargo) + " зол.");
            ops.cargo = -1;
        } else if (k) {
            if (invade(w, a, id, kind == 3 ? 1 : 0))
                return;
            note(w, "Штурм отменён • " + w.lands[id - 1].name);
        } else if (a == player)
            note(w, "Армия прибыла • " + w.lands[id - 1].name);
    }
}
void Campaign::aggression(World& w) {
    if (war || finished || w.elapsed < 90 || w.elapsed < truce)
        return;
    int pick = -1, best = 0;
    for (int a = 0; a < 6; a++) {
        auto& r = link(a, player);
        if (a == player || busy(a) || !w.states[a].capital || troops[a] < 80 ||
            w.states[a].gold < 105 || r.peace > w.elapsed || r.pact > w.elapsed || r.opinion >= 40)
            continue;
        for (auto& p : w.lands)
            if (p.owner == player && border(w, a, p.id)) {
                int s = troops[a] - troops[player] + leaders[ruler(a)].skills[1] * 3 +
                        (85 - p.loyalty) / 2 - r.opinion + min(60, (w.elapsed - truce) / 5);
                if (s > best) {
                    best = s;
                    pick = a;
                }
            }
    }
    if (pick >= 0 && best >= 40)
        declare(w, pick, true);
}
