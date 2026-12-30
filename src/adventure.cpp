#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
using namespace std;
using namespace quest;
void quest::Story::tell(string s) {
    notice = std::move(s);
    show = 3;
}
void quest::Story::learn(int k, int amount) {
    skill.at(k) = min(100, skill[k] + 1);
    xp += amount;
    while (level < 100 && xp >= 80 + 20 * level) {
        xp -= 80 + 20 * level;
        level++;
        health = min(100, health + 15);
    }
    xp = min(2100, xp);
}
bool quest::Story::valid() const {
    const auto& p = body;
    return (!trial || (mode == TownWalk && round >= 1 && foeHP > 0 && (trial != 2 || job == 3))) &&
           (!captive || mode == Map) && captive >= 0 && wound >= 0 && completed >= 0 &&
           duels >= 0 && kills >= 0 && trophies >= 0 && mode >= Map && mode <= quest::Front &&
           place >= -1 && place < 60 && (mode == Map || place >= 0) && room >= -1 && room < 6 &&
           (room < 0 || (mode == TownWalk && !trial && !p.horse)) && bag > 0 && bag < 1024 &&
           gear >= 0 && gear < 6 && (bag & (1 << gear)) && (worn & ~bag) == 0 && !(worn & 63) &&
           health >= 0 && health <= 100 && abs(double(rep)) <= 100 && xp >= 0 && xp <= 2100 &&
           level > 0 && level <= 100 && job >= 0 && job <= 15 && origin >= -1 && origin < 60 &&
           target >= -1 && target < 60 && (!job || (origin >= 0 && target >= 0)) && reward >= 0 &&
           reward <= 500 && trial >= 0 && trial <= 2 && round >= 0 && round <= 3 && arrows >= 0 &&
           arrows <= 24 && foeHP >= 0 && foeHP <= 300 && abs(foeX) < 80 && abs(foeZ) < 80 &&
           abs(foeTime) < 50 && abs(p.x) < 90 && abs(p.z) < 90 && p.y >= 0 && p.y < 10 &&
           abs(p.vy) < 20 && abs(p.yaw) < 7 && abs(p.cycle) < 100000 && p.stamina >= 0 &&
           p.stamina <= 100 && abs(p.cool) < 20 && abs(p.hit) < 10 && abs(p.struck) < 10 &&
           abs(p.pace) < 20 && p.swing >= -1 && p.swing <= 1 && abs(clock) < 24.01 &&
           abs(miles) < 101 && abs(show) < 10 && abs(orderTime) < 30 &&
           all_of(skill.begin(), skill.end(), [](int n) { return n >= 0 && n <= 100; });
}
vector<House> quest::district(unsigned seed, int rank) {
    vector<House> h;
    for (int row = 0; row < 3; row++)
        for (int k : {-1, 1}) {
            double width = 5 + ((seed + row) % 3) * .65;
            h.push_back({k * (4 + width / 2), -7. + row * 10, width, 6.6, row * 2 + (k > 0)});
        }
    for (int j = 0; j < 2 + rank; j++)
        for (int k : {-1, 1})
            h.push_back({k * 16., -12. + j * 7, 4.7, 5.25, 6 + j % 2});
    return h;
}
vector<Walker> quest::walkers(int site, int rank, double hour) {
    vector<Walker> out;
    for (int j = 0; j < 8 + rank * 3; j++) {
        bool guard = j % 5 == 0;
        if (!guard && (hour < 6 || hour > 21))
            continue;
        double phase = hour * (guard ? 1.8 : 1.04) + j * 2.39 + site;
        double x = (j % 2 ? 1 : -1) * (1.95 + .59 * sin(phase));
        double z = guard       ? 13 * sin(phase)
                   : hour < 9  ? -7 + sin(phase)
                   : hour < 17 ? 3 + 7 * sin(phase)
                               : -7 + 3 * sin(phase);
        out.push_back({x, z, j});
    }
    return out;
}
int Campaign::contact(const World&, double hour) const {
    auto& h = road;
    auto& m = h.body;
    if (h.mode != TownWalk || h.trial)
        return -1;
    if (h.room >= 0)
        return m.z > 1 ? h.room : (m.z < -3 ? 99 : -1);
    int id = -1;
    double best = 2.65;
    for (auto& d : district(key + h.place, civic[h.place].rank)) {
        double distance = hypot(m.x - copysign(3.9, d.x), m.z - d.z);
        if (d.type < 6 && distance < best) {
            best = distance;
            id = 4 + d.type;
        }
    }
    if (id != -1)
        return id;
    for (auto n : walkers(h.place, civic[h.place].rank, hour)) {
        double distance = hypot(n.x - m.x, n.z - m.z);
        if (distance < best) {
            id = 10 + n.id;
            best = distance;
        }
    }
    return id;
}
int Campaign::contract(const World& w) const {
    int i = road.place;
    if (i < 0)
        return 0;
    if (civic[i].crime >= 48 || towns[i].ruin)
        return 3;
    if (towns[i].stock[0] < 10)
        return 2;
    int kind = 1 + (key + i + w.elapsed / 10 + road.completed) % 15;
    if (kind == 13) {
        for (int k = 0; k < (knows(player, 22) ? 120 : 60); k++)
            if (!(atlas.coast[k].seen & (1 << player)))
                return 13;
        return 12;
    }
    return kind;
}
int Campaign::gearPrice(const World& w, int k) const {
    if (road.place < 0 || k < 0 || k > 9)
        return 0;
    int good = k < 6 ? trade::Arms : trade::Armour;
    return max(8, price(w, road.place, good) + 24 + 4 * k - road.skill[Barter] / 3 - road.rep / 5);
}
static void enemyRound(quest::Story& h) {
    h.foeX = 0;
    h.foeZ = 5;
    h.foeHP = 45 + 17 * h.round;
    h.foeTime = 1.2;
    bool rider = h.body.horse;
    h.body = {};
    h.body.horse = rider;
    h.body.z = -5;
    h.arrows = 24;
}
bool Campaign::adventure(World& w, Act action, int v) {
    auto& h = road;
    auto& m = h.body;
    auto& gold = w.states[player].gold;
    int d = w.elapsed;
    auto reputation = [&](int n) { h.rep = clamp(h.rep + n, -100, 100); };
    if (action == Rescue) {
        if (!h.captive)
            return false;
        int cost = max(25, 90 - h.skill[Speech] / 2 - h.rep / 5);
        if (v == 0 && gold >= cost)
            gold -= cost;
        else if (v == 1 && troops[player] >= 60) {
            troops[player] -= 10;
            sync(player);
        } else
            return false;
        h.captive = 0;
        h.health = 50;
        h.wound = d + 3;
        note(w, "Правитель освобождён");
        return true;
    }
    if (action == Leave) {
        if (h.trial || h.mode == Map)
            return false;
        if (h.room >= 0) {
            int k = h.room;
            h.room = -1;
            m = {};
            m.x = k % 2 ? 2.75 : -2.75;
            m.z = k < 2 ? -7 : k < 4 ? 3 : 13;
        } else
            h.mode = Map;
        return true;
    }
    if (h.captive || h.fallen)
        return false;
    if ((action == Visit || action == Enlist) &&
        (atlas.nation[player].aboard || atlas.destination >= 0))
        return false;
    if (action == Visit) {
        if (h.mode != Map || b.land || event >= 0 || finished || ocean.clash.active() || v < 0 ||
            v >= 60 || w.lands[v].owner != player)
            return false;
        if (h.place != v && h.place != -1) {
            if (gold < 6)
                return false;
            gold -= 6;
        }
        h.place = v;
        h.mode = TownWalk;
        ++oathbook.visits;
        h.room = -1;
        m = {};
        h.show = 0;
        return true;
    }
    if (action == Enlist) {
        if (!b.land || clash.siege || h.mode != Map || h.wound > d)
            return false;
        if (!h.served) {
            m = {};
            m.x = orders.bands[player][1].x + 1.9;
            m.z = orders.bands[player][1].z;
            m.yaw = numbers::pi * .5;
            h.arrows = 24;
            h.served = true;
            h.kills = 0;
        }
        h.place = b.land - 1;
        h.mode = quest::Front;
        return true;
    }
    if (h.mode == Map)
        return false;
    if (action == Mount) {
        if (h.room >= 0 || m.y > .01 || h.wound > d)
            return false;
        if (!m.horse && h.mode == TownWalk && !h.trial)
            for (auto& house : district(key + h.place, civic[h.place].rank))
                if (abs(house.x - m.x) < house.w * .5 + .72 &&
                    abs(house.z - m.z) < house.d * .5 + .72)
                    return false;
        m.horse = !m.horse;
        return true;
    }
    if (action == Equip) {
        if (v < 0 || v >= 10 || !(h.bag & (1 << v)))
            return false;
        if (v < 6)
            h.gear = v;
        else
            h.worn ^= 1 << v;
        if (v >= 6 && v <= 8 && !(h.worn & (1 << v)))
            steel.selected[v == 6 ? forge::Shield : v == 7 ? forge::Helm : forge::Coat] = -1;
        return true;
    }
    if (action == Order) {
        if (h.mode != quest::Front || v < 0 || v > 2)
            return false;
        issue(v);
        if (h.orderTime <= 0) {
            h.learn(Command, 6);
            h.orderTime = 5;
            for (auto& wing : clash.sides[player].wings)
                if (wing.morale)
                    wing.morale =
                        min(100, wing.morale + 1 + steel.rank() / 3 + h.skill[Command] / 25);
        }
        h.tell(v == 0 ? "Приказ • охват" : v == 1 ? "Приказ • щиты" : "Приказ • натиск");
        return true;
    }
    if (h.mode != TownWalk || h.trial)
        return false;
    int i = h.place;
    auto& land = w.lands[i];
    if (action == Enter) {
        if (v < 0 || v >= 6 || h.room >= 0 || contact(w, 12) != 4 + v || m.horse)
            return false;
        h.room = v;
        m = {};
        m.z = -2.6;
        return true;
    }
    if (action == Buy) {
        if (v < 0 || v >= 10 || h.room != 1 || (h.bag & (1 << v)))
            return false;
        int cost = gearPrice(w, v);
        int& goods = stock(i, v < 6 ? trade::Arms : trade::Armour);
        bool forge = goods == 0;
        if (forge && (stock(i, trade::Iron) < 1 || stock(i, trade::Wood) < 1))
            return false;
        if (gold < cost)
            return false;
        gold -= cost;
        if (forge) {
            stock(i, trade::Iron)--;
            stock(i, trade::Wood)--;
            h.learn(Craft, 19);
        } else
            goods--;
        h.bag |= 1 << v;
        h.learn(Barter, 14);
        return true;
    }
    if (action == Rest) {
        if (h.room != 0 || gold < 14 || (h.health == 100 && !h.wound && h.arrows == 24))
            return false;
        gold -= 14;
        h.health = min(100, h.health + 36 + h.skill[Heal]);
        h.wound = 0;
        h.arrows = 24;
        h.learn(Heal, 12);
        return true;
    }
    if (action == Contest) {
        if (h.room != 3 || h.wound > d || d < h.nextTrial || gold < (steel.elite ? 32 : 12))
            return false;
        gold -= steel.elite ? 32 : 12;
        h.nextTrial = d + 90;
        h.room = -1;
        h.trial = 1;
        h.round = 1;
        enemyRound(h);
        return true;
    }
    if (action == Decline && h.job) {
        h.job = 0;
        h.nextJob = d + 3;
        reputation(-4);
        return true;
    }
    if (action == Threat) {
        if (d < h.nextJob || h.job)
            return false;
        h.nextJob = d + 20;
        gold += 25;
        land.loyalty = max(0, land.loyalty - 8);
        reputation(-12);
        return true;
    }
    auto mark = [&](int job) {
        switch (job) {
        case 10:
            return h.duels;
        case 11:
            return atlas.camped;
        case 12:
            return atlas.digs;
        case 13:
            return atlas.nation[player].returns;
        case 14:
            return atlas.books;
        case 15:
            return atlas.thesis;
        default:
            return 0;
        }
    };
    if (action == Accept) {
        if (h.job || d < h.nextJob || h.rep < -40)
            return false;
        h.job = contract(w);
        h.origin = h.target = i;
        h.deadline = d + (h.job >= 10 ? 160 : 22);
        h.supplies = mark(h.job);
        if (h.job == 1)
            for (int j = 1; j < 60; j++) {
                int next = (i + j) % 60;
                if (w.lands[next].owner == player) {
                    h.target = next;
                    break;
                }
            }
        h.reward = 35 + 5 * h.job + civic[i].crime / 5 + h.skill[Speech] / 4;
        h.learn(Speech, 8);
        note(w, "Новое поручение • " + w.lands[h.target].name);
        return true;
    }
    if (action == Submit) {
        if (!h.job || i != h.target || d > h.deadline)
            return false;
        if (h.job >= 10 && mark(h.job) <= h.supplies)
            return false;
        if (h.job >= 4 && h.job < 10) {
            int good = array<int, 6>{trade::Wood,   trade::Iron, trade::Tools,
                                     trade::Horses, trade::Salt, trade::Wine}[h.job - 4];
            int qty = array<int, 6>{3, 2, 2, 1, 2, 1}[h.job - 4];
            if (stock(i, good) < qty)
                return false;
            stock(i, good) -= qty;
            h.learn(Craft, 10);
            if (h.job == 4 || h.job == 5)
                atlas.city[i].road = min(2, atlas.city[i].road + 1);
            if (h.job == 8)
                civic[i].hunger = max(0, civic[i].hunger - 8);
        }
        if (h.job == 2) {
            if (goods[0] < 5)
                return false;
            goods[0] -= 5;
            towns[i].stock[0] = min(100, towns[i].stock[0] + 5);
            civic[i].hunger = max(0, civic[i].hunger - 10);
            h.learn(Barter, 12);
        }
        if (h.job == 3) {
            if (h.wound > d)
                return false;
            h.room = -1;
            h.trial = 2;
            h.round = 2;
            enemyRound(h);
            return true;
        }
        gold += h.reward;
        land.loyalty = min(100, land.loyalty + 6);
        reputation(7);
        h.job = 0;
        h.completed++;
        h.nextJob = d + 4;
        h.learn(Speech, 55);
        note(w, "Поручение исполнено • " + land.name);
        return true;
    }
    return false;
}
void Campaign::heroDay(World& w) {
    auto& h = road;
    if (h.job && (h.deadline < w.elapsed || w.lands[h.target].owner != player)) {
        h.job = 0;
        h.rep = max(-100, h.rep - 4);
        note(w, "Поручение сорвано.");
    }
    if (h.captive && h.captive <= w.elapsed) {
        h.captive = 0;
        h.health = 40;
        note(w, "Побег из плена");
    }
    if (!h.captive)
        h.health = min(100, h.health + 2 + h.skill[Heal] / 20);
    if (h.wound <= w.elapsed)
        h.wound = 0;
}
static void prize(quest::Story& h, unsigned roll) {
    for (int j = 0; j < 10; j++) {
        int k = (roll + j) % 10;
        if (!(h.bag & (1 << k))) {
            h.bag |= 1 << k;
            break;
        }
    }
    h.trophies++;
}
void Campaign::battlefieldReward(World& w, bool win) {
    auto& h = road;
    if (!h.served)
        return;
    h.mode = Map;
    h.served = false;
    if (win) {
        prize(h, key + w.elapsed + b.land);
        h.learn(Command, 50);
        h.rep = min(100, h.rep + 5);
        note(w, "Добыча передана в снаряжение героя.");
    } else if (h.fallen) {
        h.captive = w.elapsed + 35;
        note(w, "Правитель в плену. Откройте путь героя для освобождения.");
    }
    h.fallen = false;
}

void Campaign::formation(int a, int j, vector<quest::Fighter>& group) const {
    auto& f = orders;
    auto& u = f.bands[a][j];
    auto& r = clash.sides[a].wings[j];
    double alpha = clamp(b.time / .8 - orders.movement, 0., 1.);
    double x = lerp(u.fromX, u.x, alpha), z = lerp(u.fromZ, u.z, alpha);
    int dir = a == player ? 1 : -1, n = r.count(), shape = u.shape;
    int cols = clamp(int(ceil(sqrt(n) * (shape == tactics::Box    ? 1
                                         : shape == tactics::Line ? 1.39
                                                                  : 1.13))),
                     3, 34);
    if (f.streets)
        cols = min(cols, max(4, int(f.width) - 5));
    int k = 0;
    for (int type : {1, 4, 0, 2, 3})
        for (int i = 0; i < r.ranks[type]; i++, k++) {
            int row = k / cols;
            double file = k % cols - (min(cols, n - row * cols) - 1) * .5;
            double d = shape == tactics::Shields ? .71 : .92;
            double dx = (row * (shape == tactics::Shields ? .83 : 1.08) +
                         (shape == tactics::Wedge ? abs(file) * .83 : 0));
            double xx = x - dir * dx, zz = z + file * d;
            if (n > 500) {
                zz = z + file * min(d, (f.width - 1.) / cols);
                xx = x - dir * dx * .84;
            }
            if (f.streets) {
                // Houses bound three parallel roads. Funnel the rear ranks through the
                // gate.
                zz = round(z / f.width) * f.width + file * d;
                if (abs(xx + (b.attacker == player ? 9 : -9)) < 1.6)
                    zz = clamp(zz, -2.36, 2.36);
            }
            if (k < 32 && b.step) {
                auto& agent = steel.line[(a == player ? 0 : 96) + j * 32 + k];
                xx += dir * agent.forward;
                zz += agent.side;
            }
            group.push_back({xx, zz, a, j, type, k, row});
        }
}
void Campaign::stride(World& w, Input input, double dt) {
    if (!isfinite(dt) || dt <= 0)
        return;
    for (double left = min(.25, dt); left > 1e-8 && road.mode != Map; left -= 1. / 60) {
        heroStep(w, input, min(left, 1. / 60));
        input.jump = false;
    }
}
void Campaign::heroStep(World& w, Input in, double dt) {
    auto& h = road;
    auto& m = h.body;
    bool field = h.mode == quest::Front;
    h.show = max(0., h.show - dt);
    h.orderTime = max(0., h.orderTime - dt);
    m.cool = max(0., m.cool - dt);
    m.struck = max(0., m.struck - dt);
    m.hit = max(0., m.hit - dt);
    m.yaw = remainder(m.yaw + in.turn * dt, 2 * numbers::pi);
    double sn = sin(m.yaw), cs = cos(m.yaw);
    bool running = in.run && m.stamina > 4 && in.forward != 0;
    m.block = in.guard && m.stamina >= 5 && m.cool < .2 && h.gear != 3 && h.gear != 4;
    steel.defend(m.block, dt);
    double speed = (m.horse ? 7.1 + h.skill[Riding] * .034
                            : 3.85 + .023 * h.skill[Stride] + .45 * !!(h.worn & 512)) *
                   (running ? 1.67 : 1) * (m.block ? .53 : 1) * (h.wound > w.elapsed ? .72 : 1);
    if (m.horse) {
        speed *= 1 + steel.protection(forge::Horse) * .01;
        if (in.forward < 0)
            speed *= .55;
        steel.momentum =
            lerp(steel.momentum, in.forward > 0 ? min(18., speed) : 0., 1 - exp(-dt * 3.2));
        if (in.forward > 0 && steel.selected[forge::Horse] >= 0)
            speed = min(18., max(speed * .35, steel.momentum));
    } else {
        steel.momentum = 0;
        int plate = steel.selected[forge::Coat];
        speed *= 1. - steel.wounds[2] * .0025 -
                 (plate >= 0 ? forge::design(forge::Coat, plate).weight * .007 : 0);
    }
    double norm = max(1., hypot(in.right, in.forward));
    auto free = [&](double x, double z) {
        if (field)
            return abs(x) < 48 && abs(z) < 48;
        if (h.trial)
            return abs(x) < 9 && abs(z) < 9;
        if (h.room >= 0)
            return abs(x) < 4.4 && abs(z) < 4.8 && !(z > 2.58 && abs(x) < 3.15);
        if (abs(x) > 20 || abs(z) > 19)
            return false;
        for (auto& d : district(key + h.place, civic[h.place].rank))
            if (abs(x - d.x) < d.w * .5 + (m.horse ? .72 : .39) &&
                abs(z - d.z) < d.d * .5 + (m.horse ? .72 : .39))
                return false;
        return true;
    };
    double x = m.x + (cs * in.right + sn * in.forward) * speed * dt / norm;
    double z = m.z + (cs * in.forward - sn * in.right) * speed * dt / norm;
    if (steel.impulse > 0) {
        x -= sn * steel.impulse * dt;
        z -= cs * steel.impulse * dt;
        steel.impulse = max(0., steel.impulse - 19 * dt);
    }
    if (!free(x, m.z))
        x = m.x;
    if (!free(x, z))
        z = m.z;
    double travel = hypot(m.x - x, m.z - z);
    m.x = x;
    m.z = z;
    m.pace = min(19., travel / dt);
    m.cycle = fmod(m.cycle + travel * (m.horse ? 1.55 : 2.33), 2 * numbers::pi);
    h.miles += travel;
    if (h.miles > 90) {
        h.miles -= 90;
        h.learn(m.horse ? Riding : Stride, 10);
    }
    if (in.jump && m.y <= 0 && m.stamina >= 15) {
        m.vy = m.horse ? 6.6 : 5.7;
        m.stamina -= 15;
    }
    m.vy -= 15 * dt;
    m.y = max(0., m.y + dt * m.vy);
    if (!m.y)
        m.vy = 0;
    m.stamina = clamp(m.stamina + dt * (running      ? -9
                                        : m.block    ? -3
                                        : m.cool > 0 ? 1
                                                     : 16),
                      0., 100.);
    bool arena = h.trial > 0;
    auto& weapon = weapons[h.gear];
    bool ranged = weapon.skill == Shot;
    bool attack =
        in.attack && !m.block && !m.cool && m.stamina >= weapon.energy && (!ranged || h.arrows);
    if (attack) {
        m.swing = clamp(in.direction, -1, 1);
        m.stamina -= weapon.energy;
        m.cool = weapon.delay * (1. + steel.wounds[3] * .002);
        if (steel.selected[0] / 10 == h.gear && steel.selected[0] >= 0)
            m.cool *= .90 + .028 * forge::design(0, steel.selected[0]).weight;
        if (ranged)
            h.arrows--;
    }
    if (!field && !arena)
        return;
    double distance = 1e6, targetDist = 1e6;
    int lane = -1, kind = -1;
    auto aim = [&](double tx, double tz, int j, int type) {
        double dx = tx - m.x, dz = tz - m.z, d = hypot(dx, dz);
        distance = min(d, distance);
        if (!attack || d >= targetDist || d > weapon.range + .4 * m.horse)
            return;
        double facing = dx * sn + dz * cs, side = dx * cs - dz * sn;
        if (facing < 0 ||
            (ranged ? abs(side) > .65 + d * .065 : facing + .28 * m.swing * side < .37 * d))
            return;
        targetDist = d;
        lane = j;
        kind = type;
    };
    if (arena) {
        double d = hypot(h.foeX - m.x, h.foeZ - m.z);
        if (d > 1.55) {
            double step = (2.25 + .3 * h.round + (steel.elite && h.trial == 1 ? .95 : 0.)) * dt / d;
            // Veterans circle a drawn bow. The approach depends on the date and seed.
            int style = (key + w.elapsed + h.round) % 4;
            double flank = ranged && style == 0 && d > 2.65 ? (h.round % 2 ? .85 : -.85) : 0.;
            double dx = m.x - h.foeX, dz = m.z - h.foeZ;
            h.foeX = clamp(h.foeX + step * (dx + flank * dz), -8.85, 8.85);
            h.foeZ = clamp(h.foeZ + step * (dz - flank * dx), -8.85, 8.85);
        }
        aim(h.foeX, h.foeZ, 0, 0);
    } else if (attack || h.foeTime <= dt) {
        vector<quest::Fighter> soldiers;
        soldiers.reserve(1000);
        for (int j = 0; j < 3; j++)
            formation(enemy, j, soldiers);
        for (auto& f : soldiers)
            aim(f.x, f.z, f.lane, f.kind);
    }
    if (lane >= 0) {
        int damage = weapon.damage + 2 * atlas.nation[player].era +
                     atlas.nation[player].count(0) / 2 + h.skill[weapon.skill] / 3 + min(50,h.level) + (max(0,h.level-50)/3) + book.bonus(0) +
                     (m.horse ? int(m.pace * (h.gear == 2 ? 4 : 2)) : 0);
        int mount = steel.selected[forge::Horse];
        if (m.horse && mount >= 0 && m.pace > 5 && in.forward > 0)
            damage += forge::design(forge::Horse, mount).penetration;
        bool counter = !ranged && steel.riposte > 0;
        damage = steel.strike(h.gear, m.swing, damage,
                              field ? 6 + kind * 3
                                    : 4 + 3 * h.round + (steel.elite && h.trial == 1 ? 10 : 0));
        // A master shelters behind a shield while closing. The wind-up exposes the guard.
        if (h.trial == 1 && steel.elite && !counter && (targetDist > 2.32 || h.foeTime > .30)) {
            int percent = h.gear == 3 ? (targetDist > 2.32 ? 72 : 90)
                          : ranged ? (targetDist > 2.32 ? 41 : 78)
                                 : m.swing == steel.wind - 1 ? 28 : h.gear == 5 ? 58 : 70;
            damage = max(1, damage * percent / 100);
        }
        m.hit = .23;
        h.learn(weapon.skill, 9);
        if (field) {
            auto& wing = clash.sides[enemy].wings[lane];
            int hits = min({wing.ranks[kind], 1 + damage / 65, b.men[enemy]});
            wing.ranks[kind] -= hits;
            b.men[enemy] -= hits;
            h.kills += hits;
            steel.merit += hits * 3;
            wing.morale = max(0, wing.morale - hits * 3);
            if (!b.men[enemy]) {
                finish(w, player);
                return;
            }
        } else {
            double push = min(1., damage * .009);
            h.foeX = clamp(h.foeX + push * sn, -8.8, 8.8);
            h.foeZ = clamp(h.foeZ + push * cs, -8.8, 8.8);
            h.foeHP = max(0, h.foeHP - damage);
            if (!h.foeHP) {
                if (h.trial == 1 && h.round < 3) {
                    h.round++;
                    enemyRound(h);
                    h.tell("Победа в раунде");
                    return;
                }
                auto& land = w.lands[h.place];
                if (h.trial == 1) {
                    h.duels++;
                    w.states[player].gold += steel.elite ? 160 : 90;
                    steel.merit += steel.elite ? 42 : 25;
                    prize(h, key + h.duels);
                    glory += 8;
                    h.tell(steel.elite ? "Мастер арены  •  +160 золота"
                                       : "Чемпион турнира  •  +90 золота");
                } else {
                    civic[h.place].crime = max(0, civic[h.place].crime - 18);
                    land.loyalty = min(100, land.loyalty + 6);
                    w.states[player].gold += h.reward;
                    h.job = 0;
                    h.completed++;
                    h.nextJob = w.elapsed + 5;
                    h.tell("Разбойник побеждён  •  +" + to_string(h.reward) + " золота");
                }
                note(w, h.notice);
                h.rep = min(100, h.rep + 10);
                h.learn(weapon.skill, 65);
                h.trial = 0;
                m = {};
                return;
            }
        }
    }
    h.foeTime -= dt;
    if (h.foeTime <= 0) {
        h.foeTime = .11;
        if (distance < 2.32 && m.y < 1.1) {
            int damage = arena ? 10 + 3 * h.round + (steel.elite && h.trial == 1 ? 6 : 0) : 17;
            if ((h.worn & 128) && steel.index(forge::Helm) < 0)
                damage -= 3;
            if ((h.worn & 256) && steel.index(forge::Coat) < 0)
                damage -= 5;
            bool parry = m.block && steel.guard <= .205 && in.direction == steel.wind - 1;
            if (m.block) {
                if ((h.worn & 64) && h.gear != 5 && steel.index(forge::Shield) < 0)
                    damage /= 2;
                m.stamina = max(0., m.stamina - (parry ? 2 : 7));
            }
            damage = steel.receive(max(0, damage), steel.wind, in.direction, m.block, 0);
            if (damage) {
                steel.impulse = (m.horse ? 1.4 : 3.1);
                steel.wounds[3] = min(100, steel.wounds[3] + damage / 3);
            }
            steel.wind = (steel.wind + 1 + (int(key % 2) + h.round) % 2) % 3;
            h.health = max(0, h.health - damage);
            m.struck = .28;
            h.foeTime = parry ? 1.78 : arena ? (steel.elite && h.trial == 1 ? .96 : 1.27) : .94;
            if (!h.health) {
                h.wound = w.elapsed + 10;
                h.health = 18;
                if (field) {
                    h.fallen = true;
                    h.mode = Map;
                    note(w, "Герой ранен и вынесен из боя");
                } else {
                    if (h.trial == 2) {
                        h.captive = w.elapsed + 21;
                        h.job = 0;
                        h.mode = Map;
                    }
                    h.trial = 0;
                    m = {};
                    h.tell("Поражение • лечение в таверне");
                }
            }
        }
    }
}
