#include "ashen.hpp"
#include <algorithm>
#include <random>
using namespace std;
namespace ashen {
bool Trek::valid() const {
    for (double n : {x, z, campX, campZ, yaw, metres, next, clock})
        if (!isfinite(n) || abs(n) > 1e8)
            return false;
    if (home < -1 || home >= 60 || goal < -1 || goal >= 60 || clock < 0 || clock >= 24 ||
        meeting < 0 || meeting > 3 || metres < 0 || next < 0 || abs(yaw) > 7)
        return false;
    if (x < 0 || x > 1080 || z < 0 || z > 792 || abs(campX) > 1080 || abs(campZ) > 792)
        return false;
    for (int n : {incidents, camps, restUntil, days})
        if (n < 0 || n > 10000000)
            return false;
    for (int n : affinity)
        if (n < -100 || n > 100)
            return false;
    for (int n : lastHelp)
        if (n < 0 || n > 10000000)
            return false;
    return true;
}
Population::Population(unsigned seed) {
    mt19937 gen(seed);
    for (int i = 0; i < residents; i++) {
        identity[i] = {i / 3, i % 6, int(gen() % 44) + 18, int(gen() % 12)};
        needs[i] = {double(gen() % 40), double(gen() % 30), 0};
    }
}
static Point lot(int i) {
    return {(i % 11 - 5) * 4., (i / 11 - 5) * 4.};
}
static int indexOf(Point p) {
    return clamp(int(round(p.z / 4)) + 5, 0, 10) * 11 + clamp(int(round(p.x / 4)) + 5, 0, 10);
}
deque<int> Population::route(const crown::District& district, int from, int to) {
    if (from < 0 || to < 0 || from >= 121 || to >= 121)
        return {};
    array<int, 121> prev;
    prev.fill(-1);
    prev[from] = from;
    deque<int> q{from};
    while (!q.empty()) {
        int i = q.front();
        q.pop_front();
        if (i == to)
            break;
        for (int d : {1, -1, 11, -11}) {
            int n = i + d;
            if (n < 0 || n >= 121 || prev[n] != -1 || abs(n % 11 - i % 11) > 1 ||
                district.lots[n].kind > 1)
                continue;
            prev[n] = i;
            q.push_back(n);
        }
    }
    deque<int> out;
    if (prev[to] != -1)
        for (int j = to; j != from; j = prev[j])
            out.push_front(j);
    return out;
}
void Population::step(const Campaign& g, int town, double hour, double dt) {
    auto& district = g.domain.towns[town];
    int first = town * perTown;
    bool rebuilt = active != town;
    occupied.fill(0);
    for (int k = 0; k < 121; k++) {
        if (layout[k] != district.lots[k].kind)
            rebuilt = true;
        layout[k] = district.lots[k].kind;
    }
    if (!rebuilt)
        for (int id = first; id < first + perTown; id++)
            occupied[indexOf(motion[id].p)]++;

    for (int id = first; id < first + perTown; id++) {
        auto& m = motion[id];
        auto& n = needs[id];
        auto who = identity[id];
        int i = id - first;
        int home = 5 + 11 * (1 + (i / 3) * 2);
        if (active != town) {
            m = {};
            m.p = lot(60 + (i % 5) * 11);
            m.p.x += .82 * (i / 5 - 1);
            n.fatigue = clamp((hour - 6) * 4., 0., 90.);
            n.hunger = 10 + fmod(hour * 7 + i, 54.);
        }
        int task = hour < 6 || hour >= 21 || n.fatigue > 82     ? 0
                   : (hour >= 12 && hour < 14) || n.hunger > 72 ? 2
                   : hour >= 18                                 ? 3
                                                                : 1;
        int goal = task == 0   ? home
                   : task == 2 ? 60
                   : task == 3 ? array<int, 4>{60, 71, 82, 93}[who.family % 4]
                               : array<int, 6>{5, 115, 55, 65, 38, 82}[who.job];
        auto& nav = navigation[id];
        int from = indexOf(m.p);
        if (district.lots[from].kind > 1) {
            m.p = lot(60);
            from = 60;
        }
        if (rebuilt || nav.desired != goal) {
            nav.desired = goal;
            // Flood accessible streets once on a task or layout change.
            // A blocked market is served from its nearest reachable entrance.
            array<bool, 121> seen{};
            array<int, 121> queue{};
            int dest = from;
            queue[0] = from;
            seen[from] = true;
            auto cost = [goal](int n) { return abs(n % 11 - goal % 11) + abs(n / 11 - goal / 11); };
            for (int j = 0, total = 1; j < total; ++j) {
                int tile = queue[j];
                if (cost(tile) < cost(dest))
                    dest = tile;
                if (dest == goal)
                    break;
                for (int d : {1, -1, 11, -11}) {
                    int next = tile + d;
                    if (next < 0 || next >= 121 || abs(next % 11 - tile % 11) > 1 || seen[next] ||
                        layout[next] > 1)
                        continue;
                    seen[next] = true;
                    queue[total++] = next;
                }
            }
            nav.destination = dest;
            ++nav.revisions;
            m.target = dest;
            m.path = route(district, from, dest);
        }
        goal = nav.destination;
        nav.traffic = m.path.empty() ? 0. : min(.35, .07 * occupied[m.path.front()]);
        m.task = task;
        if (!m.path.empty()) {
            Point d = lot(m.path.front());
            double len = distance(m.p, d);
            double move = min(len, dt * (1. - nav.traffic) * (1.15 + .09 * (i % 4)));
            if (len > .001) {
                m.yaw = atan2(d.x - m.p.x, d.z - m.p.z);
                m.p.x += (d.x - m.p.x) * move / len;
                m.p.z += (d.z - m.p.z) * move / len;
                m.phase += move * 4;
            }
            if (len <= move + .001)
                m.path.pop_front();
        }
        bool there = m.path.empty() && indexOf(m.p) == goal;
        n.hunger = clamp(n.hunger + dt * (there && task == 2 ? -8. : .68), 0., 100.);
        n.fatigue = clamp(n.fatigue + dt * (there && task == 0 ? -4. : .63), 0., 100.);
        n.social = 0;
        for (int j = first; j < first + perTown; j++)
            if (j != id && identity[j].family == who.family && distance(m.p, motion[j].p) < 4.5)
                n.social++;
        if (n.social)
            n.fatigue = max(0., n.fatigue - dt * .42);
    }
    active = town;
}
int Population::closest(Point p, double radius) const {
    int best = -1;
    if (active < 0)
        return best;
    for (int i = active * perTown; i < (active + 1) * perTown; i++) {
        double d = distance(motion[i].p, p);
        if (d < radius) {
            best = i;
            radius = d;
        }
    }
    return best;
}
void Travel::target(const World& w, Campaign& g, int sel) {
    auto& q = g.trek;
    if (sel >= 0 && sel < 60 && sel != q.home && w.lands[sel].owner == g.player) {
        q.goal = sel;
        return;
    }
    q.goal = -1;
    double best = 1e6;
    for (int i = 0; i < 60; i++)
        if (i != q.home && w.lands[i].owner == g.player) {
            double d = distance({q.x, q.z}, stream.map().towns[i]);
            if (d < best) {
                best = d;
                q.goal = i;
            }
        }
}
Travel::Travel(const World& w, Campaign& g, int sel) : stream(w, g.key), people(g.key) {
    auto& q = g.trek;
    int start = g.road.place < 0 ? w.states[g.player].capital - 1 : g.road.place;
    start = clamp(start, 0, 59);
    if (q.home != start || w.lands[start].owner != g.player) {
        q.home = w.lands[start].owner == g.player ? start : w.states[g.player].capital - 1;
        g.road.place = q.home;
        auto p = stream.map().towns[q.home];
        q.x = p.x;
        q.z = p.z + 5;
        q.yaw = 0;
        q.meeting = 0;
    }
    target(w, g, sel);
    stream.update({q.x, q.z});
    if (blocked(g, {q.x, q.z})) {
        auto s = stream.map().towns[q.home];
        q.x = s.x;
        q.z = s.z;
        stream.update(s);
    }
    near = stream.map().nearest({q.x, q.z});
    people.step(g, near, q.clock, 0);
    body.x = q.x;
    body.z = q.z;
    body.yaw = cam = q.yaw;
    body.horse = q.mounted;
    camY = stream.height({q.x, q.z});
}
bool Travel::blocked(const Campaign& g, Point p) const {
    if (p.x < 4 || p.x > 1076 || p.z < 4 || p.z > 788)
        return true;
    auto& geo = stream.map();
    int i = geo.nearest(p);
    auto c = geo.towns[i];
    double x = p.x - c.x, z = p.z - c.z;
    if (max(abs(x), abs(z)) < 22) {
        int n = indexOf({x, z});
        auto s = lot(n);
        return g.domain.towns[i].lots[n].kind >= 2 && abs(x - s.x) < 1.76 && abs(z - s.z) < 1.76;
    }
    if (auto cave = stream.nearby(p, Grotto, 7)) {
        double dx = abs(p.x - cave->p.x);
        if (dx > 1.36 && dx < 5.4 && abs(p.z - cave->p.z) < 3.6)
            return true;
    }
    for (int type : {Fir, Birch, Boulder}) {
        if (stream.nearby(p, type, type == Boulder ? .82 : .48))
            return true;
    }
    return false;
}
bool Travel::tick(World& w, Campaign& g, quest::Input in, double dt) {
    auto& q = g.trek;
    if (q.meeting)
        return false;
    dt = clamp(dt, 0., .1);
    q.clock += dt * .25;
    bool day = q.clock >= 24;
    if (day) {
        q.clock -= 24;
        q.days++;
    }
    q.yaw = remainder(q.yaw + in.turn * dt * 1.95, 6.28318530718);
    body.horse = q.mounted;
    body.yaw = q.yaw;
    double dir = sin(q.yaw), front = cos(q.yaw);
    double pace = (body.horse ? 10.5 + g.steel.protection(forge::Horse) * .085
                   : in.run   ? 6.
                              : 3.65) /
                  max(1., hypot(in.right, in.forward));
    if (stream.map().sample({q.x, q.z}).kind == Stream)
        pace *= .53;
    double k = 1 - exp(-11 * dt);
    velocityX = lerp(velocityX, (in.forward * dir + in.right * front) * pace, k);
    velocityZ = lerp(velocityZ, (in.forward * front - in.right * dir) * pace, k);
    if (in.jump && body.y == 0)
        body.vy = 5.1;
    body.vy -= 12 * dt;
    body.y = max(0., body.y + body.vy * dt);
    if (!body.y)
        body.vy = 0;
    Point prev{q.x, q.z};
    // Bound each sweep even on slow frames. Slide on the unblocked axis.
    int steps = clamp(int(ceil(hypot(velocityX, velocityZ) * dt / .20)), 1, 16);
    for (int j = 0; j < steps; j++) {
        Point a{q.x + velocityX * dt / steps, q.z};
        if (!blocked(g, a))
            q.x = a.x;
        else
            velocityX = 0;
        a = {q.x, q.z + velocityZ * dt / steps};
        if (!blocked(g, a))
            q.z = a.z;
        else
            velocityZ = 0;
    }
    Point pos{q.x, q.z};
    double moved = distance(prev, pos);
    stream.update(pos);
    cam += remainder(q.yaw - cam, 6.28318530718) * (1 - exp(-9 * dt));
    camY = lerp(camY, stream.height(pos), k);
    body.x = q.x;
    body.z = q.z;
    body.pace = moved / max(.001, dt);
    body.cycle += moved * (body.horse ? 1.7 : 2.7);
    foot += moved;
    q.metres += moved;
    near = stream.map().nearest(pos);
    double d = distance(pos, stream.map().towns[near]);
    people.step(g, near, q.clock, dt);
    if (d < 17 && q.home != near && w.lands[near].owner == g.player) {
        q.home = g.road.place = near;
        ++g.oathbook.journeys;
        g.road.learn(quest::Riding, 14);
        g.tally(w);
        target(w, g, -1);
    }
    if (!day && d > 28 && q.metres >= q.next) {
        mt19937 rng(g.key + unsigned(q.incidents) * 7831u);
        q.next = q.metres + 54 + rng() % 106;
        ++q.incidents;
        q.meeting = 1 + rng() % 3;
    }
    return day;
}
bool Travel::camp(World& w, Campaign& g) {
    auto& q = g.trek;
    int cost = stream.nearby({q.x, q.z}, Grotto, 2.4) ? 1 : 2;
    if (q.meeting || q.restUntil > w.elapsed || g.stock(q.home, trade::Grain) < cost ||
        stream.map().sample({q.x, q.z}).kind == Stream)
        return false;
    g.stock(q.home, trade::Grain) -= cost;
    q.campX = q.x;
    q.campZ = q.z;
    q.camps++;
    if (q.clock >= 18)
        ++q.days;
    q.clock = fmod(q.clock + 6, 24.);
    q.restUntil = w.elapsed + 1;
    g.road.health = min(100, g.road.health + 12);
    g.stress = max(0, g.stress - 4);
    return true;
}
bool Travel::resolve(World& w, Campaign& g, bool agree) {
    auto& q = g.trek;
    if (!q.meeting)
        return false;
    auto& money = w.states[g.player].gold;
    if (agree) {
        if (q.meeting == 1) {
            auto& food = g.stock(q.home, trade::Grain);
            if (money < 12 || food > 97)
                return false;
            money -= 12;
            food += 3;
        } else if (q.meeting == 2) {
            if (money < 8)
                return false;
            money -= 8;
            g.road.rep = min(100, g.road.rep + 2);
        } else {
            if (g.road.health <= 7)
                return false;
            g.road.health -= 7;
            money += 18;
            g.road.learn(quest::Blade, 12);
        }
    }
    q.meeting = 0;
    return true;
}
bool Travel::give(World& w, Campaign& g, int id) {
    auto& q = g.trek;
    if (id < 0 || id >= residents || id / perTown != near || q.lastHelp[id] > w.elapsed ||
        w.states[g.player].gold < 5)
        return false;
    auto c = stream.map().towns[near];
    if (distance({q.x - c.x, q.z - c.z}, people.motion[id].p) > 4)
        return false;
    q.lastHelp[id] = w.elapsed + 3;
    w.states[g.player].gold -= 5;
    for (int j = id / 3 * 3; j < id / 3 * 3 + 3; j++)
        q.affinity[j] = min(100, q.affinity[j] + (j == id ? 12 : 3));
    people.needs[id].hunger = 0;
    g.road.learn(quest::Speech, 4);
    return true;
}
} // namespace ashen
