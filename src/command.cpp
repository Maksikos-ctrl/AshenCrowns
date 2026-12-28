#include "campaign.hpp"
#include <algorithm>
#include <cmath>
using namespace std;
using namespace tactics;

double FieldOrders::elevation(double x, double z) const {
    if (!relief)
        return 0;
    double a = x - (int(terrain % 29) - 14), b = z - (int(terrain / 29 % 35) - 17);
    double c = x + (int(terrain % 21) - 10), d = z + ((terrain & 1) ? 19 : -19);
    return relief *
           (max(0., 1 - (a * a + b * b) / 450.) + .66 * max(0., 1 - (c * c + d * d) / 242.));
}
bool FieldOrders::forest(double x, double z) const {
    if (!woods)
        return false;
    double a = x + int(terrain % 15) - 7, b = abs(z) - (11 + int(terrain % 9));
    return (a * a + 2 * b * b < woods * woods && z * ((terrain & 2) ? 1 : -1) > 0) ||
           ((x - 15) * (x - 15) + (abs(z) - 26) * (abs(z) - 26) < woods * woods * .58);
}
string Service::title() const {
    return wins >= 6 ? "Маршал" : wins >= 3 ? "Полководец" : wins >= 1 ? "Знаменосец" : "Капитан";
}
void Campaign::rollCall() {
    while (staff.officers.size() < court.size())
        staff.officers.push_back({int(staff.officers.size())});
}
bool Campaign::available(const World& w, int a, int i) const {
    return living(i) && court[i].realm == a && age(w, i) >= 18 && i < int(staff.officers.size()) &&
           staff.officers[i].jailer < 0 && staff.officers[i].wounded <= w.elapsed;
}
bool Campaign::appointGeneral(const World& w, int a, int i) {
    if (b.land || !available(w, a, i))
        return false;
    staff.commander[a] = i;
    return true;
}
void Campaign::summon(const World& w, int a) {
    rollCall();
    int& c = staff.commander[a];
    if (a == player && available(w, a, c))
        return;
    c = -1;
    int best = -1;
    for (auto& o : staff.officers) {
        int i = o.soldier;
        if (!available(w, a, i))
            continue;
        int score = o.xp + (line.throne[a] == i ? 15 : 0) + (line.people[i].office == 0 ? 25 : 0) +
                    (bloodline.people[i].nature == 2 ? 10 : 0) + bloodline.people[i].health / 10;
        if (score > best) {
            best = score;
            c = i;
        }
    }
}
int Campaign::lead(int a) const {
    int i = staff.commander[a];
    if (i < 0 || i >= int(staff.officers.size()))
        return 0;
    auto& p = bloodline.people[i];
    auto& captain = staff.officers[i];
    return captain.xp / 14 + (p.nature == 2 ? 5 : 1) + (p.school == 1 && !p.graduation ? 5 : 0) -
           p.strain / 24;
}
// Captives are part of the losses already deducted by finish(). Returning
// them can never push a kingdom above its muster limit, including columns.
bool Campaign::ransom(World& w, int owner, int jailer, int officer) {
    if (b.land || owner < 0 || owner >= 6 || jailer < 0 || jailer >= 6 || owner == jailer)
        return false;
    int& pool = staff.cells[jailer][owner];
    int n = min({pool, 20, tactics::limit - troops[owner] - incoming(owner)});
    int cost = 0;
    if (officer >= 0) {
        if (!living(officer) || court[officer].realm != owner ||
            staff.officers[officer].jailer != jailer)
            return false;
        cost = 80 + staff.officers[officer].wins * 10;
    } else {
        if (n <= 0)
            return false;
        cost = 3 * n;
    }
    if (w.states[owner].gold < cost)
        return false;
    w.states[owner].gold -= cost;
    w.states[jailer].gold += cost;
    if (officer >= 0)
        staff.officers[officer].jailer = -1;
    else {
        pool -= n;
        troops[owner] += n;
        sync(owner);
    }
    int a = owner == player ? owner : jailer;
    record(w, a, blood::Pact, line.throne[a],
           (officer >= 0 ? court[officer].name + " возвращается из плена"
                         : "Выкуплено бойцов • " + to_string(n)) +
               ". Цена " + to_string(cost) + " зол.");
    return true;
}
void Campaign::honours(World& w, int winner) {
    rollCall();
    auto& r = staff.last;
    r = {};
    r.winner = winner;
    r.land = b.land;
    r.rounds = b.step + clash.watch;
    r.streets = orders.streets;
    int loser = winner == player ? enemy : player;
    for (int a : {winner, loser}) {
        int h = staff.commander[a];
        r.leaders[a] = h;
        r.survivors[a] = b.men[a];
        r.losses[a] = b.initial[a] - b.men[a];
        if (a == winner)
            staff.victories[a]++;
        else if (clash.sides[a].corps != 2) {
            r.captured = r.losses[a] / 4;
            staff.cells[winner][a] += r.captured;
        }
        staff.fallen[a] += r.losses[a] - (a == loser ? r.captured : 0);
        if (!living(h))
            continue;
        auto& o = staff.officers[h];
        o.xp = min(210, o.xp + (winner == a ? 32 : 12));
        if (a == winner) {
            ++o.wins;
            if (o.wins == 1 || o.wins == 3 || o.wins == 6)
                record(w, a, blood::Battle, h,
                       court[h].name + " получает титул «" + o.title() + "».");
            if (o.wins >= 3 && h != line.throne[a] && bloodline.people[h].goal == 1)
                bloodline.people[h].claim = min(100, bloodline.people[h].claim + 18);
        }
        unsigned roll = (key + 71u * w.elapsed + b.land * 23u + h * 37u + b.step * 11u) % 100;
        int rate = 100 * r.losses[a] / max(1, b.initial[a]);
        if (a == loser && (!b.men[a] || roll < unsigned(rate / 2))) {
            o.jailer = winner;
            record(w, player, blood::Battle, line.throne[player],
                   "В плен попадает " + court[h].name + ".", h);
            staff.commander[a] = -1;
        } else if (rate > 15 && roll < unsigned(rate)) {
            o.wounded = w.elapsed + 45;
            auto& hp = bloodline.people[h].health;
            hp = max(1, hp - 18);
            record(w, a, blood::Battle, h, court[h].name + " ранен. Отдых на 45 дней.");
            staff.commander[a] = -1;
        }
    }
    for (int a : {winner, loser})
        record(w, a, blood::Battle, r.leaders[a] >= 0 ? r.leaders[a] : line.throne[a],
               w.lands[b.land - 1].name + (a == winner ? " • победа" : " • поражение") +
                   ". Потери " + to_string(r.losses[a]) + ", в строю " + to_string(b.men[a]) + ".");
}
void Campaign::setField(const World& w) {
    orders = {};
    steel.line = {};
    steel.masonry.fill(100);
    steel.fire = {};
    steel.target = 3;
    auto& p = w.lands.at(b.land - 1);
    orders.terrain = key * 73u + p.id * 1709u + w.month * 17u;
    bool urban = clash.siege || clash.watch > 0;
    orders.streets = urban && !clash.siege;
    orders.relief = urban ? 0 : p.terrain == "Горы" ? 5.5 : p.terrain == "Степь" ? 1.5 : 3.4;
    orders.woods = urban ? 0 : p.terrain == "Леса" ? 15 : 8;
    orders.width = clamp(sqrt(max(b.initial[player], b.initial[enemy]) * .36) + 2, 9., 22.);
    for (int a : {player, enemy}) {
        summon(w, a);
        for (int j = 0; j < 3; j++) {
            auto& u = orders.bands[a][j];
            u.fromX = u.x = (a == player ? -1 : 1) * (clash.siege ? (a == b.attacker ? 10. : 5.)
                                                      : b.step    ? 1.2
                                                                  : 13.);
            u.fromZ = u.z = (1 - j) * orders.width;
        }
    }
}
bool Campaign::direct(int j, int mode, double x, double z, int target) {
    if (!b.land || j < 0 || j >= 3 || mode < 0 || mode > Withdraw || target < -1 || target > 2 ||
        !isfinite(x) || !isfinite(z))
        return false;
    auto& u = orders.bands[player][j];
    if (!clash.sides[player].wings[j].count())
        return false;
    if (mode == March && !b.time && !orders.movement && !orders.streets) {
        if (x > -4 || x < -32 || abs(z) > 31)
            return false;
        u.fromX = u.x = x;
        u.fromZ = u.z = z;
        u.mode = Advance;
        u.target = -1;
        return true;
    }
    u.mode = mode;
    u.target = target;
    u.goalX = clamp(x, -37., 37.);
    u.goalZ = clamp(z, -32., 32.);
    return true;
}
int Campaign::opponent(int a, int k) const {
    int foe = a == player ? enemy : player;
    auto& u = orders.bands[a][k];
    auto& line = clash.sides[foe].wings;
    double best = 1e9;
    int result = -1;
    for (int j = 0; j < 3; j++) {
        if (!line[j].count() || !line[j].morale)
            continue;
        if (u.mode == Pursue && u.target == j)
            return j;
        auto& v = orders.bands[foe][j];
        double cost = hypot(u.x - v.x, u.z - v.z) - (j == k ? 3 : 0);
        if (a == enemy)
            cost += line[j].morale * .048 - line[j].fatigue * .031;
        if (cost < best) {
            best = cost;
            result = j;
        }
    }
    return result;
}
void Campaign::advanceFront() {
    // Both armies read the same positions. Fixed steps also drive auto-resolution.
    auto next = orders.bands;
    for (int a : {player, enemy})
        for (int j = 0; j < 3; j++) {
            int d = a == player ? enemy : player, t = opponent(a, j);
            auto& u = next[a][j];
            auto& wing = clash.sides[a].wings[j];
            u.fromX = u.x;
            u.fromZ = u.z;
            if (t < 0 || !wing.count())
                continue;
            auto& v = orders.bands[d][t];
            if (a == enemy && orders.movement % response() == 0) {
                auto& foe = clash.sides[d].wings[t];
                u.shape =
                    (b.initial[player] + b.initial[enemy] >= 500 || road.served) && wing.morale < 30
                        ? Shields
                    : orders.streets                      ? Shields
                    : foe.ranks[3] * 6 > foe.count()      ? Box
                    : wing.fatigue > 48 || foe.order == 2 ? Shields
                    : j == 1                              ? Line
                                                          : Wedge;
            }
            int sign = a == player ? 1 : -1;
            if (u.mode == Hold && wing.morale)
                continue;
            double x = v.x, z = v.z;
            if (a == enemy && (b.initial[player] + b.initial[enemy] >= 500 || road.served) &&
                j != 1 && wing.ranks[3] * 6 > wing.count() && !orders.streets && abs(x - u.x) > 9 &&
                wing.fatigue < 45)
                z += j == 0 ? -4. : 4.;
            if (u.mode == March) {
                x = u.goalX;
                z = u.goalZ;
            }
            if (!wing.morale || u.mode == Withdraw) {
                x = -sign * 37;
                z = u.z;
            }
            double len = hypot(x - u.x, z - u.z);
            double speed = (wing.order == 2 ? 3.9 : 3.25) * (u.shape == Shields ? .83
                                                             : u.shape == Wedge ? 1.1
                                                                                : 1);
            if (orders.forest(u.x, u.z))
                speed *= .76;
            if (orders.streets)
                speed *= .8;
            double dist = min(speed, len);
            if ((u.mode == Advance || u.mode == Pursue) && wing.morale)
                dist = min(dist, max(0., (len - 2.) * .5));
            if (len > .01) {
                u.x += (x - u.x) * dist / len;
                u.z += (z - u.z) * dist / len;
            }
            if (len <= speed && u.mode == March)
                u.mode = Hold;
        }
    orders.bands = next;
    ++orders.movement;
}
