#include "campaign.hpp"
#include <algorithm>
#include <cmath>
using namespace std;
using namespace sea;

int sea::dist(int a, int b) {
    return abs(a / 10 - b / 10) + abs(a % 10 - b % 10);
}
bool sea::Engagement::issue(int side, int i, int cmd, int j, double x, double z) {
    if (!active() || i < 0 || i >= int(units.size()) || cmd < Hunt || cmd > Hold)
        return false;
    auto& u = units[i];
    if (u.side != side || !u.boat.hp || u.boat.kind == 5)
        return false;
    if (cmd == Board || cmd == Ram || (cmd == Hunt && j != -1)) {
        if (j < 0 || j >= int(units.size()) || units[j].side == side || !units[j].boat.hp ||
            (cmd == Board && units[j].boat.kind == 5))
            return false;
    } else
        j = -1;
    u.aim = j;
    u.order = cmd;
    u.dx = clamp(x, -37., 37.);
    u.dz = clamp(z, -23., 23.);
    return true;
}
// Fixed 100 ms ticks. Ship identifiers remain stable even after boarding or sinking.
void sea::Engagement::tick(const vector<Design>& specs) {
    if (!active())
        return;
    ++steps;
    for (int i = 0; i < int(units.size()); ++i) {
        auto& u = units[i];
        auto& h = u.boat;
        if (u.effect)
            --u.effect;
        if (!h.hp) {
            u.sunk = min(u.sunk + 1, 36);
            continue;
        }
        bool tower = h.kind == 5;
        if (u.reload)
            --u.reload;
        if (steps % 10 == 0) {
            if (u.fire) {
                h.hp = max(0, h.hp - 3);
                --u.fire;
            }
            if (u.leak) {
                h.hp = max(0, h.hp - 2);
                --u.leak;
            }
            if (!h.hp)
                continue;
        }
        if (u.order == Douse) {
            if (!(steps % 3)) {
                u.fire = max(0, u.fire - 2);
                u.leak = max(0, u.leak - 1);
            }
            if (!(u.fire + u.leak))
                u.order = Hunt;
            continue;
        }
        if (u.aim >= 0 && (!units[u.aim].boat.hp || units[u.aim].side == u.side)) {
            u.aim = -1;
            u.order = Hunt;
        }
        int j = u.aim;
        if (j < 0) {
            double best = 1e5;
            for (int k = 0; k < int(units.size()); ++k) {
                auto& v = units[k];
                if (!v.boat.hp || v.side == u.side)
                    continue;
                double score =
                    hypot(v.x - u.x, v.z - u.z) + .037 * v.boat.hp + (v.boat.kind == 5 ? 4 : 0);
                if (score < best) {
                    best = score;
                    j = k;
                }
            }
        }
        if (j < 0)
            continue;
        auto& v = units[j];
        auto& enemy = v.boat;
        const auto& d = specs[h.kind];
        double range = tower ? 31 : 12 + d.guns * .48;
        double gap = hypot(v.x - u.x, v.z - u.z);
        bool moving = u.order == Move;
        double dx = (moving ? u.dx : v.x) - u.x, dz = (moving ? u.dz : v.z) - u.z;
        double length = hypot(dx, dz);
        bool board =
            u.order == Board || (u.order == Hunt && !tower && v.original == v.side &&
                                 enemy.kind != 5 && h.crew > enemy.crew + 6 && enemy.hp < 85);
        bool ram = u.order == Ram ||
                   (u.order == Hunt && h.kind == 1 && h.hp > 60 && enemy.kind != 5 && !board);
        if (u.order == Hunt && !tower && u.fire + u.leak >= 9) {
            u.order = Douse;
            continue;
        }
        if (!tower && u.order != Hold &&
            length > (moving ? .5 : (ram || board ? 5.9 : range * .78))) {
            double want = atan2(dz, dx), turn = want - u.bearing;
            u.bearing += clamp(atan2(sin(turn), cos(turn)), -.22, .22);
            double speed = .047 * d.speed * (1 + .18 * cos(u.bearing - wind * .7854)) *
                           (.5 + .5 * h.crew / d.crew);
            if (u.leak)
                speed *= .63;
            u.x = clamp(u.x + cos(u.bearing) * speed, -38., 38.);
            u.z = clamp(u.z + sin(u.bearing) * speed, -24., 24.);
        } else if (moving)
            u.order = Hold;
        if (u.reload || gap > range || ((ram || board) && gap > 6.7))
            continue;
        u.victim = j;
        u.effect = 6;
        u.reload = tower ? 24 : 18;
        ++hits;
        int skill = rank[u.side] + h.xp / 40;
        int damage = max(1, d.guns * (d.crew + h.crew) / (d.crew * 2) + skill);
        if (board && enemy.kind != 5) {
            int force = h.crew + skill * 2 + (captain[u.side] == 1 ? 7 : 0);
            if (force >= enemy.crew + enemy.hp / 12 && h.crew >= 6) {
                int crew = min({specs[enemy.kind].crew, h.crew / 3, 12});
                h.crew -= crew;
                enemy.crew = crew;
                v.side = u.side;
                v.aim = -1;
                v.order = Hunt;
                v.reload = 28;
                v.fire = v.leak = 0;
                ++captured;
                u.order = Hunt;
                u.aim = -1;
                continue;
            }
            h.crew = max(1, h.crew - 4);
            enemy.crew = max(1, enemy.crew - 6);
            damage = 5;
        } else if (ram) {
            damage += 20 + d.speed;
            h.hp = max(0, h.hp - 10);
            v.leak = 7;
            u.order = Hunt;
            u.aim = -1;
        } else if ((steps + i * 7 + j * 3 + wind) % 5 == 0)
            v.fire = 7;
        enemy.hp = max(0, enemy.hp - damage);
        enemy.crew = max(1, enemy.crew - damage / 8);
        if (enemy.hp < 35 && enemy.kind != 5)
            v.leak = max(v.leak, 4);
    }
    // Soft separation prevents friendly hulls converging on the same spot.
    int strength[2] = {};
    for (auto& u : units)
        if (u.boat.hp) {
            strength[u.side] += u.boat.hp;
            if (u.boat.kind == 5)
                continue;
            for (auto& v : units)
                if (&v != &u && v.boat.hp) {
                    double x = u.x - v.x, z = u.z - v.z, l = hypot(x, z);
                    if (l < 6.4 && l > .001) {
                        u.x += x / l * (6.4 - l) * .23;
                        u.z += z / l * (6.4 - l) * .23;
                    }
                }
        }
    if (!strength[0] || !strength[1] || steps >= 1200)
        result = strength[0] > strength[1] ? 0 : 1;
}

void Campaign::chart(const World& w) {
    ocean = {};
    for (int i = 0; i < 60; ++i) {
        auto& p = ocean.islands[i];
        p.seen = i % 10 < 3;
        p.resource = array<int, 6>{trade::Wood, trade::Gold,  trade::Silk,
                                   trade::Iron, trade::Spice, trade::Fish}[(i + key) % 6];
        for (int j = 0; j < 3; j++) {
            int home = array<int, 3>{12, 38, 53}[j];
            if (sea::dist(i, home) <= 1) {
                p.owner = 6 + j;
                p.population = i == home ? 850 : 230;
                p.fort = i == home ? 1 : 0;
            }
        }
    }
    for (int a = 0; a < 9; ++a) {
        auto& f = ocean.fleets[a];
        for (int k : {1, 2, 4}) {
            auto& d = designs[k];
            f.boats.push_back({k, d.hull, d.crew, 0});
        }
    }
    ocean.bulletin = "Совет флота ждёт приказа. В западных водах известны первые гавани.";
}
int Campaign::islandsOf(int a) const {
    return count_if(ocean.islands.begin(), ocean.islands.end(),
                    [a](auto& p) { return p.owner == a; });
}
long long& Campaign::chest(World& w, int a) {
    return a < 6 ? w.states[a].gold : ocean.fleets[a].purse;
}
int Campaign::berth(const World& w, int a) const {
    for (int i = 0; i < 60; i++)
        if (w.lands[i].owner == a && exchangeHouse.markets[i].port)
            return i;
    return -1;
}
bool Campaign::shipwright(World& w, int a, int k) {
    if (a < 0 || a >= 9 || k < 0 || k >= 5)
        return false;
    auto& f = ocean.fleets[a];
    auto& d = designs[k];
    auto& gold = chest(w, a);
    if (f.build >= 0 || f.boats.size() >= 8)
        return false;
    int port = berth(w, a);
    int cost = d.price + (a < 6 && port < 0 ? 40 : 0);
    if (gold < cost)
        return false;
    if (port >= 0) {
        if (stock(port, trade::Wood) < d.wood || stock(port, trade::Iron) < d.iron)
            return false;
        stock(port, trade::Wood) -= d.wood;
        stock(port, trade::Iron) -= d.iron;
    }
    gold -= cost;
    f.build = k;
    f.ready = w.elapsed + max(1, d.days - 2 * int(owns(a, 7)));
    return true;
}
bool Campaign::hands(World& w, int a, int i, int action) {
    if (a < 0 || a >= 9)
        return false;
    auto& f = ocean.fleets[a];
    auto& gold = chest(w, a);
    if (f.target >= 0 || ocean.clash.active())
        return false;
    if (action == 2 && gold >= 15 && f.reserve <= 190) {
        gold -= 15;
        f.reserve += 10;
        return true;
    }
    if (i < 0 || i >= int(f.boats.size()))
        return false;
    auto& h = f.boats[i];
    auto& d = designs[h.kind];
    if (action == 0 && h.hp < d.hull && gold >= 20) {
        h.hp = min(d.hull, h.hp + 55);
        gold -= 20;
        return true;
    }
    int n = action == 1    ? min({5, f.reserve, d.crew - h.crew})
            : action == -1 ? -min({5, h.crew - 1, 200 - f.reserve})
                           : 0;
    h.crew += n;
    f.reserve -= n;
    return n != 0;
}
bool Campaign::bastion(World& w, int a, int i) {
    if (a < 0 || a >= 9 || i < 0 || i >= 60)
        return false;
    auto& p = ocean.islands[i];
    auto& g = chest(w, a);
    if (p.owner != a || p.fort >= 3 || g < 95)
        return false;
    ++p.fort;
    g -= 95;
    return true;
}
bool Campaign::sail(World& w, int a, int i, int mission) {
    if (a < 0 || a >= 9 || i < 0 || i >= 60 || mission < 0 || mission > 3 || ocean.clash.active())
        return false;
    auto& p = ocean.islands[i];
    auto& f = ocean.fleets[a];
    if (f.target >= 0 || f.boats.empty() || (a < 6 && closed(w, a, a, true)))
        return false;
    bool transport = false, cog = false;
    int speed = 12;
    for (auto& h : f.boats) {
        transport |= h.kind == 4;
        cog |= h.kind == 0;
        speed = min(speed, designs[h.kind].speed);
        if (h.crew * 4 < designs[h.kind].crew)
            return false;
    }
    if (a == player && !p.seen && mission != Scout)
        return false;
    if (mission == Scout && a == player && !p.seen) {
        bool near = false;
        for (int j = 0; j < 60; ++j)
            if (ocean.islands[j].seen && sea::dist(i, j) == 1)
                near = true;
        if (!near)
            return false;
    }
    if (mission == Settle && (p.owner != -1 || !transport))
        return false;
    if (mission == sea::Freight && (p.owner != a || !cog || p.goods == 0))
        return false;
    if (mission == Conquer && (council.bound(a<6?a:a+6,p.owner<6?p.owner:p.owner+6) || p.owner < 0 || p.owner == a || p.peace > w.elapsed))
        return false;
    auto& gold = chest(w, a);
    int cost = array<int, 4>{12, 110, 45, 6}[mission];
    if (gold < cost)
        return false;
    gold -= cost;
    f.target = i;
    f.mission = mission;
    f.eta = w.elapsed + 4 + (5 + i % 10) * 6 / max(1, speed);
    return true;
}
sea::Engagement Campaign::engage(int a, int d, int place) const {
    sea::Engagement b;
    b.attacker = a;
    b.defender = d;
    b.place = place;
    b.wind = (place + key + ocean.battles) % 8;
    for (int side : {0, 1}) {
        auto& f = ocean.fleets[side ? d : a];
        int n = f.boats.size();
        b.captain[side] = f.admiral;
        int realm = side ? d : a;
        b.rank[side] =
            min(4, f.fame[f.admiral] / 50 + (realm < 6 ? atlas.nation[realm].count(2) / 3 : 0));
        for (int i = 0; i < n; ++i) {
            sea::Unit u;
            u.boat = f.boats[i];
            u.side = u.original = side;
            u.x = side ? 21 : -21;
            u.z = (i - (n - 1) * .5) * min(10., 40. / max(1, n - 1));
            u.bearing = side ? 3.14159265 : 0;
            if (!f.admiral)
                u.boat.hp = min(designs[u.boat.kind].hull, u.boat.hp + 6);
            b.units.push_back(u);
        }
    }
    int fort = ocean.islands[place].fort;
    if (fort) {
        sea::Unit t;
        t.side = t.original = 1;
        t.x = 33;
        t.boat = {5, designs[5].hull * fort, designs[5].crew, 20 * fort};
        b.units.push_back(t);
    }
    return b;
}
void Campaign::finishSea(World& w, sea::Engagement& b) {
    if (b.result < 0)
        return;
    auto& p = ocean.islands[b.place];
    ++ocean.battles;
    for (int side : {0, 1}) {
        auto& f = ocean.fleets[side ? b.defender : b.attacker];
        f.boats.clear();
        for (auto& u : b.units)
            if (u.side == side && u.boat.kind != 5 && u.boat.hp) {
                if (f.boats.size() >= 8) {
                    chest(w, side ? b.defender : b.attacker) += designs[u.boat.kind].price / 3;
                    continue;
                }
                auto ship = u.boat;
                ship.xp = min(160, ship.xp + (b.result == side ? 12 : 5));
                f.boats.push_back(ship);
            }
        f.wins += side == b.result;
        f.fame[f.admiral] = min(250, f.fame[f.admiral] + (side == b.result ? 25 : 5));
    }
    if (b.attacker == player || b.defender == player)
        p.seen = true;
    if (!b.result) {
        p.owner = b.attacker;
        p.fort = max(0, p.fort - 1);
        p.population = max(120, p.population - 45);
    }
    p.peace = w.elapsed + 120;
    if (b.attacker == player || b.defender == player) {
        ocean.bulletin =
            string((b.result ? b.defender : b.attacker) == player ? "Победа" : "Поражение") +
            " у острова " + islandNames[b.place] + " • абордажей " + to_string(b.captured);
        note(w, ocean.bulletin);
    }
}
void Campaign::arrival(World& w, int a) {
    auto& f = ocean.fleets[a];
    int i = f.target;
    f.target = -1;
    auto& p = ocean.islands[i];
    int d = p.owner;
    ++ocean.voyages;
    string msg = "Курс изменён, флот вернулся";
    if (f.boats.empty())
        msg = "Экспедиция потеряна";
    else if (f.mission == Scout) {
        if (a == player)
            for (int j = 0; j < 60; ++j)
                if (sea::dist(i, j) <= 1)
                    ocean.islands[j].seen = true;
        msg = "Составлена карта вод у острова " + islandNames[i];
    } else if (f.mission == Settle && d < 0) {
        p.owner = a;
        p.population = 180;
        p.peace = w.elapsed + 240;
        ++ocean.settlements;
        msg = "Основано поселение • " + islandNames[i];
    } else if (f.mission == sea::Freight && d == a) {
        int n = min(12, p.goods);
        p.goods -= n;
        int port = berth(w, a);
        if (port >= 0)
            stock(port, p.resource) = min(100, stock(port, p.resource) + n);
        chest(w, a) += n * 3;
        msg = "Доставлено • " + wares[p.resource].name + " × " + to_string(n);
    } else if (f.mission == Conquer && d >= 0 && d != a && p.peace <= w.elapsed) {
        auto battle = engage(a, d, i);
        if (a == player || d == player) {
            ocean.clash = std::move(battle);
            return;
        }
        while (battle.active())
            battle.tick(designs);
        finishSea(w, battle);
        return;
    }
    if (a == player) {
        ocean.bulletin = msg;
        note(w, msg);
    }
}
void Campaign::oceanAI(World& w, int a) {
    auto& f = ocean.fleets[a];
    auto& g = chest(w, a);
    int own = islandsOf(a);
    if ((a < 6 && !w.states[a].capital) || (a >= 6 && !own) || f.target >= 0)
        return;
    bool cog = false, transport = false;
    for (auto& h : f.boats) {
        cog |= h.kind == 0;
        transport |= h.kind == 4;
    }
    if (f.boats.size() < 5 && g > 230)
        shipwright(w, a, f.boats.empty() ? 1 : !transport ? 4 : !cog ? 0 : 2);
    for (auto& h : f.boats) {
        if (h.hp < designs[h.kind].hull && g > 100) {
            g -= 10;
            h.hp = min(designs[h.kind].hull, h.hp + 25);
        }
        if (h.crew < designs[h.kind].crew && g > 120) {
            g -= 5;
            h.crew = min(designs[h.kind].crew, h.crew + 4);
        }
    }
    if (f.boats.empty() || g < 60)
        return;
    int pick = -1, score = 0, mode = 0;
    bool campaignSeason = (w.month + a) % 12 == 0;
    bool challenge = (w.year + a) % 5 == 0;
    for (int i = 0; i < 60; i++) {
        auto& p = ocean.islands[i];
        if (a == player && !p.seen)
            continue;
        if (p.owner == a) {
            if (cog && p.goods >= 12 && score < 8) {
                score = 8;
                pick = i;
                mode = sea::Freight;
            }
            if (g > 500 && p.fort < 1 && p.population >= 300)
                bastion(w, a, i);
            continue;
        }
        if (!campaignSeason || g < 250 || p.peace > w.elapsed ||
            (p.owner < 0 && i % 10 > 3 + w.elapsed / 650))
            continue;
        if (p.owner < 0 &&
            none_of(f.boats.begin(), f.boats.end(), [](auto& h) { return h.kind == 4; }))
            continue;
        if (p.owner >= 0 && (f.boats.size() < 3 || (own > 9 && !challenge)))
            continue;
        int allies = 0;
        for (int j = 0; j < 60; j++)
            if (ocean.islands[j].owner == a && sea::dist(j, i) == 1)
                allies++;
        int value = (p.owner < 0 ? 36 : 20) + allies * 13 + (p.resource == trade::Gold ? 9 : 0) -
                    p.fort * 14;
        if (p.owner >= 0)
            value -= int(ocean.fleets[p.owner].boats.size()) * 4;
        if (p.owner >= 0 && challenge && islandsOf(p.owner) >= own)
            value += 16;
        if (value > score) {
            pick = i;
            score = value;
            mode = p.owner < 0 ? Settle : Conquer;
        }
    }
    if (pick >= 0)
        sail(w, a, pick, mode);
}
void Campaign::maritime(World& w) {
    for (int a = 0; a < 9; ++a) {
        auto& f = ocean.fleets[a];
        if (a < 6 && !w.states[a].capital) {
            // A fallen crown cannot keep taxing or dispatching a distant fleet.
            for (auto& p : ocean.islands)
                if (p.owner == a) {
                    p.owner = -1;
                    p.fort = 0;
                    p.peace = 0;
                }
            f.target = -1;
            f.build = -1;
            f.balance = 0;
            continue;
        }
        if (f.build >= 0 && f.ready <= w.elapsed && f.target < 0) {
            int k = f.build;
            auto& d = designs[k];
            if (f.boats.size() < 8)
                f.boats.push_back({k, d.hull, d.crew, 0});
            else
                chest(w, a) += d.price;
            f.build = -1;
            if (a == player)
                note(w, "Спущен на воду • " + d.name);
        }
        if (w.day == 1) {
            long long& g = chest(w, a);
            int revenue = 0;
            for (auto& p : ocean.islands)
                if (p.owner == a) {
                    p.population = min(1200, p.population + 7);
                    p.goods = min(60, p.goods + 4);
                    revenue += 3 + p.population / 180 - 2 * p.fort;
                }
            int wages = 0;
            for (auto& h : f.boats)
                wages += 1 + h.crew / 25;
            int n = islandsOf(a);
            f.balance = revenue - wages - max(0, n - 5) * 7;
            g = clamp(g + f.balance, 0LL, a < 6 ? 1000000000LL : 3000LL);
            if (a != player && ((w.month + a) % 3 == 0))
                oceanAI(w, a);
        }
    }
    for (int a = 0; a < 9; ++a) {
        auto& f = ocean.fleets[a];
        if (f.target >= 0 && f.eta <= w.elapsed)
            arrival(w, a);
        if (ocean.clash.active())
            break;
    }
}
