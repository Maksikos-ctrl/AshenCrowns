#include "campaign.hpp"
#include <algorithm>
#include <numeric>
using namespace std;

int Wing::count() const {
    return accumulate(ranks.begin(), ranks.end(), 0);
}
int Campaign::fieldSize(int side, bool extra) const {
    const auto& f = extra ? second : ops.army[side];
    return accumulate(f.men.begin(), f.men.end(), 0);
}
bool Campaign::marchingSecond() const {
    return any_of(ops.columns.begin(), ops.columns.end(),
                  [](auto& c) { return c.kind == 3 && !c.route.empty(); });
}
void Campaign::dismissSecond() {
    second = {};
    commandSecond = false;
    erase_if(ops.columns, [](auto& c) { return c.kind == 3; });
}
bool Campaign::splitArmy(World& w) {
    auto& f = ops.army[player];
    if (b.land || !f.pos || second.pos || moving(player) || incoming() || f.training >= 0 ||
        fieldSize(player) < 40 || w.lands[f.pos - 1].owner != player)
        return false;
    second = f;
    int carry = 0;
    for (int k = 0; k < 5; k++) {
        int n = f.men[k] + carry;
        second.men[k] = n / 2;
        carry = n % 2;
        f.men[k] -= second.men[k];
        if (!second.men[k])
            second.xp[k] = 0;
    }
    second.food /= 2;
    f.food -= second.food;
    commandSecond = true;
    note(w, "Сформирована II армия • " + to_string(fieldSize(player, true)) + " бойцов");
    return true;
}
bool Campaign::mergeArmy(World& w) {
    auto& f = ops.army[player];
    if (!second.pos || f.pos != second.pos || b.land || marchingSecond() || moving(player) ||
        f.training >= 0)
        return false;
    for (int k = 0; k < 5; k++) {
        int sum = f.men[k] + second.men[k];
        f.xp[k] = (f.xp[k] * f.men[k] + second.xp[k] * second.men[k]) / max(1, sum);
        f.men[k] = sum;
    }
    f.food = min(60, f.food + second.food);
    dismissSecond();
    note(w, "Армии объединились • " + w.lands[f.pos - 1].name);
    return true;
}
bool Campaign::fort(const World& w, int id) const {
    auto& p = w.lands.at(id - 1);
    return p.building == "Крепость" || palisades[id - 1] || w.states[p.owner].capital == id ||
           inspectWard(w, id - 1).rank == 2;
}
bool Campaign::fortify(World& w, int id, int side) {
    if (side == -1)
        side = player;
    if (side < 0 || side >= 6)
        return false;
    auto& occupied = side == player ? lost : held;
    if (id < 1 || id > 60 || b.land || w.lands[id - 1].owner != side || fort(w, id) ||
        w.states[side].gold < 90 || towns[id - 1].stock[1] < 8 ||
        find(occupied.begin(), occupied.end(), id) != occupied.end())
        return false;
    w.states[side].gold -= 90;
    towns[id - 1].stock[1] -= 8;
    palisades[id - 1] = true;
    note(w, w.lands[id - 1].name + " • возведён частокол");
    return true;
}
const Force& Campaign::participant(int i) const {
    return clash.sides[i].corps == 1 ? second : ops.army[i];
}
// Allocate cavalry to the flanks, concentrating spearmen and guards in the middle.
void Campaign::deployWings(int i) {
    auto& side = clash.sides[i];
    auto& f = participant(i);
    int total = b.men[i], left = total;
    int pool = side.corps == 2 ? total : fieldSize(i, side.corps == 1);
    for (int k = 4; k >= 0; k--) {
        int count = side.corps == 2 ? (k == 2   ? total / 3
                                       : k == 1 ? total / 2
                                                : 0)
                                    : f.men[k] * total / max(1, pool);
        if (!k)
            count = left;
        left -= count;
        for (int j = 0; j < count; j++) {
            int lane = k == 3 ? (j % 2) * 2 : ((k == 1 || k == 4) && j % 4 == 3 ? 1 : (j + k) % 3);
            side.wings[lane].ranks[k]++;
        }
    }
    for (auto& wing : side.wings) {
        wing.initial = wing.count();
        wing.morale = b.spirit[i];
        wing.order = i == player ? b.order : b.enemyOrder;
    }
}
bool Campaign::invade(World& w, int a, int id, int corps) {
    if (id < 1 || id > 60 || (a != player && a != enemy) || !war || b.land || event >= 0 ||
        !report.empty() || offer >= 2 || corps > 1 || (corps == 1 && a != player))
        return false;
    int d = a == player ? enemy : player;
    auto& claimed = a == player ? held : lost;
    int cost = a == player ? marchCost() : 45;
    if (claimed.size() >= 3 || find(claimed.begin(), claimed.end(), id) != claimed.end() ||
        !border(w, a, id) || w.lands[id - 1].owner != d || w.states[a].gold < cost ||
        (a == player && w.elapsed < ready && corps < 0))
        return false;
    sync(a);
    sync(d);
    if (fieldSize(a, corps == 1) < 20)
        return false;
    w.states[a].gold -= cost;
    captured = false;
    b = {};
    clash = {};
    b.land = id;
    b.attacker = a;
    clash.sides[a].corps = max(0, corps);
    // A marching column attacks whoever is physically at the destination.
    if (corps >= 0) {
        bool first = ops.army[d].pos == id && !moving(d) && fieldSize(d) > 0;
        bool other = d == player && second.pos == id && !marchingSecond();
        if (other && (!first || fieldSize(d, true) > fieldSize(d)))
            clash.sides[d].corps = 1;
        else if (!first)
            clash.sides[d].corps = 2;
    }
    clash.siege = fort(w, id);
    if (clash.siege) {
        clash.wall = palisades[id - 1] ? 72 : 100;
        clash.stores = clamp(4 + towns[id - 1].stock[0] / 4, 4, 19);
    }
    for (int i : {a, d}) {
        int source = clash.sides[i].corps;
        b.initial[i] = b.men[i] =
            source == 2 ? clamp(w.lands[id - 1].pop / 500 + (clash.siege ? 24 : 8), 20, 85)
                        : fieldSize(i, source == 1);
        b.spirit[i] = (source == 2 || participant(i).food) ? 100 : 68;
        deployWings(i);
    }
    note(w,
         w.states[a].name + (clash.siege ? " • осада • " : " • битва • ") + w.lands[id - 1].name);
    return true;
}
void Campaign::issue(int order) {
    if (!b.land || order < 0 || order > 2)
        return;
    if (clash.siege) {
        clash.method = order;
        return;
    }
    b.order = order;
    for (int k = 0; k < 3; k++)
        if (clash.selected == 3 || clash.selected == k)
            clash.sides[player].wings[k].order = order;
}
static void casualty(Wing& wing, int n) {
    int count = wing.count();
    while (n-- > 0 && count > 0) {
        // The largest remaining troop group bears the next casualty.
        auto it = max_element(wing.ranks.begin(), wing.ranks.end());
        --*it;
        --count;
    }
}
void Campaign::siegeTick(World& w) {
    auto& s = clash;
    int a = b.attacker, d = a == player ? enemy : player;
    ++s.watch;
    auto& food = (s.sides[a].corps == 1 ? second : ops.army[a]).food;
    auto& stock = towns[b.land - 1].stock[0];
    int attack = a == player ? s.method : (s.stores < 4 ? 1 : food < 9 ? 2 : 0);
    int defense = d == player ? s.method : (s.watch % 4 == 0 ? 1 : s.stores < 5 ? 2 : 0);
    int breach = attack == 0 ? 14 : attack == 1 ? 0 : 4;
    if (defense == 0)
        breach = max(0, breach - 4);
    if (defense == 1)
        breach = max(0, breach - 7);
    s.wall = max(0, s.wall - breach);
    if (attack == 2)
        s.ladders += defense == 1 ? 12 : 21;
    food = max(0, food - (defense == 1 ? 3 : 1) - (attack == 1 ? 3 : 0));
    int spent = attack == 1 ? 2 : 1;
    if (defense == 2 && s.watch % 2 == 0)
        spent--;
    stock = max(0, stock - spent * 3);
    s.stores = max(0, s.stores - spent);
    for (int i : {a, d}) {
        int loss = i == a ? ((attack == 2   ? 2
                              : attack == 0 ? 1
                                            : 0) +
                             (defense == 1 ? 1 : 0) + (!food ? 3 : 0))
                          : (defense == 1                      ? 2
                             : attack == 0 && s.watch % 2 == 0 ? 1
                                                               : 0);
        int shock = i == a ? (!food ? 9 : 0) : (defense == 2 ? 2 : 0);
        b.spirit[i] = max(0, b.spirit[i] - shock);
        auto& line = s.sides[i].wings;
        for (auto& wing : line)
            wing.morale = b.spirit[i];
        for (int k = 0; k < loss && b.men[i] > 0; k++) {
            auto it = max_element(line.begin(), line.end(),
                                  [](auto& x, auto& y) { return x.count() < y.count(); });
            casualty(*it, 1);
            --b.men[i];
        }
    }
    if (!b.men[a] || !b.spirit[a]) {
        finish(w, d);
        return;
    }
    if (!b.men[d] || !b.spirit[d] || !s.stores) {
        finish(w, a);
        report += " • капитуляция";
        return;
    }
    if (!s.wall || s.ladders >= 100) {
        s.siege = false;
        b.time = 0;
        s.selected = 3;
        note(w, s.wall ? "Лестницы на стенах • штурм" : "Ворота разбиты • штурм");
    }
}
void Campaign::exchange(World& w) {
    ++b.step;
    int loss[2][3]{}, shock[2][3]{};
    const int sides[2] = {player, enemy};
    auto& p = w.lands[b.land - 1];
    auto sky = climate(w, b.land - 1);
    auto& ai = clash.sides[enemy].wings;
    if (b.step % response() == 0) {
        for (int j = 0; j < 3; j++)
            ai[j].order = ai[j].fatigue > 75 ? 1 : (clash.sides[player].wings[j].order + 1) % 3;
        b.enemyOrder = ai[1].order;
    }
    // Resolve both sides from the same pre-impact state.
    for (int index : {0, 1}) {
        int i = sides[index];
        auto& front = clash.sides[i];
        auto& targets = clash.sides[sides[1 - index]].wings;
        for (int k = 0; k < 3; k++) {
            auto& wing = front.wings[k];
            int n = wing.count();
            if (!n || !wing.morale)
                continue;
            int t = k;
            if (!targets[t].count() || !targets[t].morale) {
                t = -1;
                for (int q = 0; q < 3; q++)
                    if (targets[q].count() && targets[q].morale &&
                        (t < 0 || abs(k - q) < abs(k - t)))
                        t = q;
                if (t < 0)
                    continue;
            }
            auto& foe = targets[t];
            int o = wing.order;
            int strength = 0;
            for (int j = 0; j < 5; j++) {
                int skill = units[j].power + (front.corps == 2 ? 0 : participant(i).xp[j] / 25);
                if (j == 3)
                    skill += (k != 1 && o == 0 ? 6 : 0) +
                             (p.terrain == "Горы" || p.terrain == "Леса" ? -4 : 2);
                if (j == 1 && o == 1)
                    skill += 4;
                if (j == 2)
                    skill += (p.terrain == "Леса" ? 4 : 1) - (sky.storm                        ? 5
                                                              : sky.kind == 1 || sky.kind == 3 ? 3
                                                              : sky.mist                       ? 2
                                                                                               : 0);
                if (j == 4 && o == 2)
                    skill += 4;
                if ((i == 0 && j == 3) || (i == 1 && j == 2) || (i == 2 && j == 4) ||
                    (i == 3 && j == 1) || (i == 4 && j == 4) || (i == 5 && j == 2))
                    skill += 3;
                strength += skill * wing.ranks[j];
            }
            int bonus = i == player ? leaders[hero].power + leaders[hero].skills[1] / 4 +
                                          leaders[hero].skills[4] / 8 + (office(0) >= 0 ? 2 : 0) +
                                          (job() == 2 ? 2 : 0) - stress / 40
                                    : leaders[ruler(i)].skills[1] / 3;
            if (i == player && hero == 2 && b.attacker == player)
                bonus += 3;
            int modifier = 100 + bonus * 3 + (k != t ? 46 : 0) +
                           ((o - foe.order + 3) % 3 == 1 ? 31 : 0) + (o == 2 ? 15 : 0) -
                           (foe.order == 1 ? 16 : 0) - wing.fatigue / 2;
            if (i != b.attacker)
                modifier += (p.terrain == "Горы" ? 12 : 0) + (clash.wall > 0 ? 16 : 0);
            int hits = max(1, (strength * max(30, modifier)) / 11500 + int(w.rng() % 3));
            if (i == player && hero == 8 && o == 2)
                hits += k == 1 ? 2 : 1;
            loss[1 - index][t] += hits;
            shock[1 - index][t] += k == t ? 2 : 12;
        }
    }
    // Flat casualty prevention applies once to the whole line.
    int saved = hero == 0 ? 1 : hero == 10 && b.attacker != player ? 3 : 0;
    while (saved-- > 0) {
        auto worst = max_element(loss[0], loss[0] + 3);
        if (*worst > 0)
            --*worst;
    }
    for (int index : {0, 1}) {
        int i = sides[index], morale = 0, standing = 0;
        b.men[i] = 0;
        for (int k = 0; k < 3; k++) {
            auto& wing = clash.sides[i].wings[k];
            int n = wing.count();
            casualty(wing, loss[index][k]);
            int remaining = wing.count();
            wing.fatigue = clamp(wing.fatigue + (wing.order == 2   ? 14
                                                 : wing.order == 0 ? 7
                                                                   : -4),
                                 0, 100);
            wing.morale = remaining ? max(0, wing.morale - shock[index][k] -
                                                 (n - remaining) * 86 / max(1, wing.initial) -
                                                 (wing.fatigue >= 85 ? 4 : 0))
                                    : 0;
            b.men[i] += remaining;
            morale += wing.morale * remaining;
            if (wing.morale)
                standing += remaining;
        }
        b.spirit[i] = standing ? max(1, morale / max(1, b.men[i])) : 0;
    }
    if (!b.spirit[player] || !b.spirit[enemy]) {
        int victor = b.spirit[player]  ? player
                     : b.spirit[enemy] ? enemy
                                       : (b.attacker == player ? enemy : player);
        finish(w, victor);
    }
}
void Campaign::fight(World& w, double dt) {
    if (!b.land || dt <= 0)
        return;
    while (clash.siege && b.land) {
        double left = 1. - clash.clock;
        if (dt + 1e-9 < left) {
            clash.clock += dt;
            return;
        }
        dt = max(0., dt - left);
        clash.clock = 0;
        siegeTick(w);
    }
    if (!b.land)
        return;
    b.time += dt;
    while (b.land && b.time + 1e-9 >= 4 + (b.step + 1) * .8)
        exchange(w);
}
void Campaign::resolve(World& w) {
    for (int i = 0; i < 120 && b.land; i++)
        fight(w, 1.);
}
