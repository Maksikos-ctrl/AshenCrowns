#include "campaign.hpp"
#include <algorithm>
using namespace std;
// Zero-based province indexes. One order moves five units at the quoted price.
int Campaign::price(const World& w, int i, int k, int extra) const {
    auto& p = w.lands.at(i);
    auto& bank = exchangeHouse.banks[p.owner];
    bool conflict = busy(p.owner) || (war && (p.owner == player || p.owner == enemy));
    int demand = 26 + min(25, p.pop / 1400) + towns[i].ruin * 4;
    if (conflict)
        demand += k == 0 || k == 2 || (k >= 6 && k <= 8) ? 20 : 5;
    if ((k == 0 || k == 1 || k == 9 || k == 11 || k == 12) && (w.month < 3 || w.month == 12))
        demand += 11;
    auto& m = exchangeHouse.markets[i];
    if (m.shop >= 0)
        for (auto x : recipes[m.shop].inputs)
            if (x[0] == k)
                demand += 9;
    if (k == 0)
        demand += civic[i].hunger / 4;
    if (k >= 13 && p.building == "Рынок")
        demand += 6;
    int pivot = k < 3 ? 12 : 21;
    return clamp(wares.at(k).base * demand * (100 + bank.inflation) /
                     ((pivot + stock(i, k) + max(0, extra)) * 100),
                 2, wares[k].base * 3);
}
int Campaign::flow(const World& w, int i, int k) const {
    auto& p = w.lands[i];
    auto& t = towns[i];
    bool winter = w.month <= 2 || w.month == 12;
    int made = 0, used = 0;
    if (k == 0) {
        made = (winter         ? 5
                : w.month == 9 ? 21
                               : 13) +
               (p.terrain == "Равнины" ? 4 : 0) + t.level[0] * 4;
        auto sky = climate(w, i);
        made = made * w.weather / 100;
        made = made * (sky.kind == 4 ? 60 : sky.kind == 1 ? 115 : sky.snow >= 70 ? 75 : 100) / 100;
        used = 6 + p.pop / 2000 + (w.states[p.owner].capital == p.id ? troops[p.owner] / 30 : 0);
    }
    if (k == 1) {
        made = (p.terrain == "Леса" ? 10 : 4) + t.level[1] * 3;
        used = (winter ? 6 : 3) + t.level[2];
    }
    if (k == 2) {
        made = (p.terrain == "Горы" ? 6 : 2) + t.level[2] * 2;
        used = war ? 4 : 2;
    }
    if (p.owner == player && hero == 5 && k == 1)
        made += 3;
    if (p.owner == player && k == 0 && job() == 0)
        made += 2;
    return made * (t.ruin ? 55 : 100) / 100 * (line.place[i].illness >= 0 ? 75 : 100) / 100 - used;
}
bool Campaign::trade(World& w, int i, int k, bool buy) {
    if (i < 0 || i >= 60 || k < 0 || k > 2 || w.lands[i].owner != player || civic[i].revolt)
        return false;
    auto& t = towns[i];
    auto& gold = w.states[player].gold;
    int cost = 5 * price(w, i, k);
    if (buy) {
        if (gold < cost || t.stock[k] < 5 || goods[0] + goods[1] + goods[2] >= 60)
            return false;
        gold -= cost;
        t.stock[k] -= 5;
        goods[k] += 5;
    } else {
        if (goods[k] < 5 || t.stock[k] > 95)
            return false;
        t.stock[k] += 5;
        goods[k] -= 5;
        gold += 5 * (price(w, i, k) - 1);
    }
    return true;
}
bool Campaign::build(World& w, int i, int k) {
    if (i < 0 || i >= 60 || k < 0 || k > 2)
        return false;
    auto& t = towns[i];
    int side = w.lands[i].owner;
    auto& gold = w.states[side].gold;
    int cost = buildCost(t.level[k], side);
    if (t.project >= 0 || t.level[k] >= 3 || gold < cost || t.stock[1] < 5 || t.stock[2] < 3)
        return false;
    gold -= cost;
    t.stock[1] -= 5;
    t.stock[2] -= 3;
    t.project = k;
    t.due = w.elapsed + 30;
    return true;
}
int Campaign::tension(const Choice& c) const {
    int extra = hero == 0 && c.troops < 0    ? 5
                : hero == 1 && c.gold < 0    ? 6
                : hero == 2 && c.loyalty > 0 ? 4
                : hero == 3 && c.loyalty < 0 ? 7
                                             : 0;
    return c.stress + extra;
}
int Campaign::prestige(const Choice& c) const {
    return c.loyalty > 0 ? 3 : c.loyalty < 0 ? -2 : 1;
}
void Campaign::daily(World& w) {
    for (auto& t : towns)
        if (t.project >= 0 && w.elapsed >= t.due) {
            t.level[t.project]++;
            t.project = -1;
            note(w, t.name + " • строительство завершено");
        }
    for (auto it = pending.begin(); it != pending.end();) {
        if (it->due > w.elapsed) {
            ++it;
            continue;
        }
        auto& p = w.lands[it->site];
        int v = it->effect;
        p.loyalty = clamp(p.loyalty + v, 0, 100);
        note(w, it->title + " • " + p.name + " • лояльность " + (v > 0 ? "+" : "") + to_string(v));
        it = pending.erase(it);
    }
}
void Campaign::settle(World& w) {
    stress = max(0, stress - (hero == 9 ? 6 : 2));
    for (int a = 0; a < 6; ++a)
        fees[a] = starved[a] = 0;
    for (int i = 0; i < 60; i++) {
        auto& t = towns[i];
        auto& p = w.lands[i];
        int a = p.owner;
        for (int k = 0; k < 3; k++) {
            t.net[k] = flow(w, i, k);
            int amount = t.stock[k] + t.net[k];
            // Emergency grain from a surplus in the same realm, with one unit lost in transit.
            if (amount < 0 && k == 0 && w.states[a].gold >= 3 && council.realm[a].stability < 60) {
                for (int j = 0; j < 60; ++j) {
                    if (w.lands[j].owner == a && towns[j].stock[0] >= 55 - amount) {
                        towns[j].stock[0] += amount - 1;
                        amount = 0;
                        w.states[a].gold -= 3;
                        break;
                    }
                }
            }
            if (amount < 0 && k == 0) {
                starved[a]++;
                p.loyalty = max(0, p.loyalty - 8);
                p.pop = max(500, p.pop - p.pop / 100);
                if (a == player)
                    note(w, t.name + " • голод, лояльность −8");
            }
            t.stock[k] = clamp(amount, 0, 100);
        }
        runWard(w, i);
        craftGoods(w, i);
        t.revenue = revenue(w, i) + wards[i].surplus;
        fees[a] += t.revenue;
        w.states[a].gold += t.revenue;
        if (t.ruin)
            t.ruin--;
        governor(w, i);
        if (a != player && w.states[a].gold > 350 && w.month % 2 == 0)
            build(w, i, t.stock[0] < 15 ? 0 : (i + w.month / 2) % 3);
    }
}
