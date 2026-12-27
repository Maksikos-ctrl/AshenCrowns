#include "campaign.hpp"
#include <algorithm>
#include <numeric>
using namespace std;
using namespace age;

int Nation::count(int b) const {
    if (b < 0)
        return accumulate(known.begin(), known.end(), 0);
    return accumulate(known.begin() + b * 10, known.begin() + b * 10 + 10, 0);
}
int Nation::next(int b) const {
    for (int i = b * 10; i < b * 10 + 10; i++)
        if (!known[i])
            return i;
    return -1;
}
void Campaign::initAtlas() {
    atlas = {};
    domain.seed();
    for (int a = 0; a < 6; a++) {
        auto& n = atlas.nation[a];
        n.focus = n.plan = array<int, 6>{0, 2, 3, 1, 4, 5}[a];
    }
    for (int i = 0; i < 120; i++) {
        auto& c = atlas.coast[i];
        unsigned v = (key + i * 151u) * 2654435761u;
        c.biome = (i / 60 * 3 + (i % 60) / 20 + ((v >> 19) % 4 == 0)) % 6;
        c.master = i % 20 < 6 ? 6 + i / 20 : -1;
        c.people = c.master < 0 ? 0 : 600 + v % 2100;
        c.yield = 1 + (v >> 10) % 5;
    }
}
int Campaign::urban(const World& w, int i) const {
    int p = w.lands[i].pop;
    return (p >= 2500) + (p >= 7500) + (p >= 14000) + (p >= 23000);
}
array<int, 3> Campaign::classes(const World& w, int i) const {
    int p = w.lands[i].pop;
    auto& c = atlas.city[i];
    int u = urban(w, i);
    int masters = p * (6 + 4 * u + 6 * c.mill) / 100,
        citizens = p * (2 + u + 2 * c.road + 3 * c.bridge) / 100;
    return {p - masters - citizens, masters, citizens};
}
int Campaign::science(const World& w, int a) const {
    int campuses = 0;
    for (int i = 0; i < 60; i++)
        if (w.lands[i].owner == a && church.places[i].university)
            campuses++;
    return 3 + min(2, campuses) + atlas.nation[a].count(4) / 4 + owns(a, 2) + owns(a, 3);
}
string Campaign::ageGate(const World& w, int a) const {
    auto& n = atlas.nation[a];
    int e = n.era;
    if (e == 3)
        return "Достигнута последняя эпоха";
    int required = 10 + 16 * e;
    if (n.count() < required)
        return "Открытий нужно " + to_string(required);
    for (int j = 0; j < 6; j++)
        if (n.count(j) < 1 + 2 * e)
            return "Каждая ветвь от " + to_string(1 + 2 * e) + " ступ.";
    int cap = w.states[a].capital - 1;
    if (cap < 0)
        return "Нет столицы";
    if (!atlas.city[cap].road)
        return "Проложите дорогу в столице";
    if (e >= 1 && !atlas.city[cap].water)
        return "Нужен водовод в столице";
    if (e == 2 && !atlas.city[cap].mill)
        return "Постройте мануфактуру в столице";
    if (w.states[a].gold < 100 + e * 75)
        return "Не хватает золота";
    return "";
}
static bool reachable(const Nation& n, const vector<Tech>& catalog, int k) {
    return k >= 0 && n.era >= catalog[k].era && (catalog[k].also < 0 || n.known[catalog[k].also]);
}
bool Campaign::discover(World& w, int a, Work act, int i, int k) {
    if (a < 0 || a >= 6 || !w.states[a].capital || finished)
        return false;
    auto& n = atlas.nation[a];
    auto& gold = w.states[a].gold;
    int cap = w.states[a].capital - 1;
    auto pay = [&](int price) {
        if (gold < price)
            return false;
        gold -= price;
        return true;
    };
    if (act == Course) {
        if (a != player || !n.aboard || n.voyage < 0 || atlas.course || i < 1 || i > 2 ||
            w.elapsed >= n.due)
            return false;
        if (i == 1) {
            if (road.health <= 10)
                return false;
            n.due = max(w.elapsed + 1, n.due - 12);
            road.health -= 10;
        } else
            n.due += 15;
        atlas.course = i;
        return true;
    }
    if (act == Focus) {
        if (i < 0 || i > 5 || !reachable(n, tree, n.next(i)))
            return false;
        n.focus = i;
        return true;
    }
    if (act == Fund) {
        if (n.funded > w.elapsed || n.count() == 60 || !pay(60))
            return false;
        n.funded = w.elapsed + 150;
        n.points = min(2000, n.points + 30);
        n.invested++;
        return true;
    }
    if (act == Ascend) {
        if (!ageGate(w, a).empty() || !pay(100 + n.era * 75))
            return false;
        n.era++;
        note(w, w.states[a].name + " • новая эпоха " + to_string(n.era + 1));
        return true;
    }
    if (act >= Mission && act <= Colony) {
        if (i < 0 || i >= 120)
            return false;
        auto& c = atlas.coast[i];
        int bit = 1 << a, id = i / 20;
        if (act == Mission || act == Accompany) {
            bool hero = act == Accompany;
            if (n.voyage >= 0 || (c.seen & bit) || (i >= 60 && !knows(a, 22)) ||
                (hero && (a != player || road.mode != quest::Map || road.captive ||
                          road.wound > w.elapsed || atlas.destination >= 0 || b.land ||
                          ocean.clash.active())))
                return false;
            int grain = 4 + i / 60 * 3;
            if (stock(cap, trade::Grain) < grain || !pay(35 + 15 * (i / 60)))
                return false;
            stock(cap, trade::Grain) -= grain;
            if (a == player)
                atlas.course = 0;
            n.voyage = i;
            n.aboard = hero;
            n.due = w.elapsed + max(14, 48 + i / 60 * 38 + i % 10 * 2 - n.count(2) * 3 +
                                            c.biome * 3 - 10 * owns(a, 0) - int(hero) * 9);
            return true;
        }
        if (!(c.seen & bit))
            return false;
        if (act == Gifts) {
            if (n.favor[id] >= 100 || !pay(24))
                return false;
            n.favor[id] = min(100, n.favor[id] + 15 + n.count(5));
            return true;
        }
        if (act == Pact) {
            if (n.treaty[id] || n.favor[id] < (30 + id * 3) || !pay(40))
                return false;
            n.treaty[id] = 1;
            atlas.agreements++;
            return true;
        }
        if (!n.treaty[id])
            return false;
        if (act == Post) {
            if (c.posts & bit || !pay(80))
                return false;
            c.posts |= bit;
            return true;
        }
        if (c.master != -1 || !(c.posts & bit) || w.lands[cap].pop < 900 || !pay(145))
            return false;
        c.master = a;
        c.people = 120;
        w.lands[cap].pop -= 120;
        atlas.colonies++;
        return true;
    }
    if (act == Rangers || act == Battery) {
        bool gun = act == Battery;
        auto& z = atlas.city[cap];
        int& group = gun ? n.guns : n.rifles;
        if (group >= 3 || !knows(a, gun ? 6 : 5) || z.powder < 1 || !pay(gun ? 130 : 85))
            return false;
        group++;
        z.powder--;
        return true;
    }
    if (act == Lecture || act == Treat) {
        bool lesson = act == Lecture;
        if (a != player || road.mode != quest::TownWalk || road.room != (lesson ? 4 : 5) ||
            road.trial || !pay(18))
            return false;
        if (lesson) {
            n.points = min(2000, n.points + 10);
            atlas.books++;
            road.learn(quest::Speech, 15);
        } else {
            atlas.thesis++;
            road.learn(quest::Heal, 15);
            road.health = 100;
            road.wound = 0;
            civic[road.place].hunger = max(0, civic[road.place].hunger - 6);
        }
        return true;
    }
    if (i < 0 || i >= 60 || w.lands[i].owner != a)
        return false;
    auto& town = atlas.city[i];
    if (act == Journey || act == Camp || act == Dig) {
        if (a != player || road.mode != quest::Map || road.captive || n.aboard ||
            atlas.destination >= 0 || b.land || ocean.clash.active())
            return false;
        if (act == Journey) {
            int from = road.place < 0 ? cap : road.place;
            if (i == from || !pay(4))
                return false;
            atlas.destination = i;
            atlas.arrival = w.elapsed + max(1, 4 + abs(i - from) / 5 - town.road - town.bridge);
            return true;
        }
        if (road.place != i)
            return false;
        if (act == Camp) {
            if (atlas.camped > w.elapsed || stock(i, trade::Grain) < 2)
                return false;
            stock(i, trade::Grain) -= 2;
            atlas.camped = w.elapsed + 7;
            road.health = min(100, road.health + 25);
            road.arrows = 24;
            road.learn(quest::Heal, 12);
            return true;
        }
        if (atlas.lastDig > w.elapsed || !pay(12))
            return false;
        atlas.lastDig = w.elapsed + 30;
        atlas.digs++;
        road.learn(quest::Craft, 20);
        if ((key + i + atlas.digs) % 4) {
            n.points = min(2000, n.points + 18);
            gold += 18;
            atlas.news = "Из руин доставлены карты и 18 монет";
        } else {
            road.wound = w.elapsed + 4;
            atlas.news = "Обвал в руинах • ранение на 4 дня";
        }
        return true;
    }
    if (act == Road) {
        if (town.road >= 2 || !pay(45))
            return false;
        town.road++;
        return true;
    }
    if (act == Bridge) {
        if (!town.road || !knows(a, 31) || town.bridge || !pay(75))
            return false;
        town.bridge = 1;
        return true;
    }
    if (act == Water) {
        if (!knows(a, 32) || town.water || !pay(80))
            return false;
        town.water = 1;
        return true;
    }
    if (act == Mill) {
        if (!knows(a, 12) || town.mill || !pay(115))
            return false;
        town.mill = 1;
        return true;
    }
    if (act == Wonder) {
        if (k < 0 || k >= 8 || n.era < 1 || atlas.wonders[k] || n.project >= 0 ||
            w.lands[i].pop < 1200)
            return false;
        for (auto& q : atlas.nation)
            if (q.project == k)
                return false;
        if (stock(i, trade::Wood) < 3 || !pay(300))
            return false;
        stock(i, trade::Wood) -= 3;
        n.project = k;
        n.site = i;
        n.months = 36 + 6 * (k % 3);
        return true;
    }
    return false;
}
void Campaign::exploreAI(World& w, int a) {
    auto& n = atlas.nation[a];
    auto& s = w.states[a];
    int i = s.capital - 1;
    if (i < 0)
        return;
    int branch = -1, best = -100;
    for (int b = 0; b < 6; b++) {
        if (!reachable(n, tree, n.next(b)))
            continue;
        int score = (b == n.plan ? 3 : 0) + (war && b == 0 ? 2 : 0) +
                    (b == 3 && !atlas.city[i].water ? 3 : 0) - n.count(b) * 2;
        if (score > best) {
            branch = b;
            best = score;
        }
    }
    if (branch >= 0)
        discover(w, a, Focus, branch);
    if (s.gold < 160)
        return;
    if (discover(w, a, Ascend))
        return;
    auto& z = atlas.city[i];
    if (!z.road && discover(w, a, Road, i))
        return;
    if (discover(w, a, Water, i) || discover(w, a, Mill, i))
        return;
    if (s.gold < 350)
        return;
    if (w.month == 3 || w.month == 9) {
        if (n.plan == 0 || war || w.year % 5 == 0) {
            if (discover(w, a, Battery) || discover(w, a, Rangers))
                return;
        }
        if ((n.plan == 4 || n.plan == 5) && w.month == 3 && w.year % 3 == 0)
            discover(w, a, Fund);
        if (s.gold > 650 && (w.year + a) % 5 == 0)
            for (int j = 0; j < 8; j++)
                if (discover(w, a, Wonder, i, (j + a) % 8))
                    return;
    }
    if (w.month == 7 || ((n.plan == 1 || n.plan == 2) && w.month == 1)) {
        for (int j = 0; j < 120; j++) {
            int k = (a * 20 + j) % 120;
            if (!(atlas.coast[k].seen & (1 << a)) && discover(w, a, Mission, k))
                break;
        }
        for (int j = 0; j < 120; j++) {
            int k = (a * 20 + j) % 120, id = k / 20;
            auto& c = atlas.coast[k];
            if (!(c.seen & (1 << a)))
                continue;
            if (!n.treaty[id]) {
                discover(w, a, n.favor[id] < (30 + id * 3) ? Gifts : Pact, k);
                break;
            }
            if (!(c.posts & (1 << a))) {
                discover(w, a, Post, k);
                break;
            }
            if (c.master < 0 && s.gold > 650 && (w.year + a) % (n.plan == 2 ? 4 : 7) == 0 &&
                w.month == 7 && discover(w, a, Colony, k))
                break;
        }
    }
    if (w.month == 5 && s.gold > 500)
        for (int k = 0; k < 60; k++)
            if (w.lands[k].owner == a &&
                (discover(w, a, Road, k) || discover(w, a, Bridge, k) || discover(w, a, Water, k)))
                break;
}
void Campaign::progress(World& w) {
    if (atlas.destination >= 0 && w.elapsed >= atlas.arrival) {
        int i = atlas.destination;
        atlas.destination = -1;
        if (w.lands[i].owner == player) {
            road.place = i; trek.home=-1;trek.meeting=0;
            ++oathbook.journeys;
            road.learn(quest::Riding, 14);
            note(w, "Прибытие • " + w.lands[i].name);
        } else
            note(w, "Дорога закрыта из-за смены власти");
    }
    for (int a = 0; a < 6; a++) {
        auto& n = atlas.nation[a];
        auto& s = w.states[a];
        int cap = s.capital - 1;
        if (cap < 0) {
            n.voyage = n.project = -1;
            n.aboard = false;
            continue;
        }
        if (n.voyage >= 0 && w.elapsed >= n.due) {
            int i = n.voyage;
            auto& c = atlas.coast[i];
            int id = i / 20;
            c.seen |= 1 << a;
            atlas.surveys++;
            n.favor[id] = min(100, n.favor[id] + (n.aboard ? 20 : 5));
            n.points = min(2000, n.points + 10 + c.yield);
            if (n.aboard) {
                road.learn(quest::Command, 55);
                road.rep = min(100, road.rep + 3);
                if (atlas.course == 2) {
                    n.points = min(2000, n.points + 35);
                    n.favor[id] = min(100, n.favor[id] + 12);
                }
                atlas.course = 0;
                n.returns++;
            }
            if (a == player) {
                atlas.news = names18[i] + " • открыт путь к народу " + nations18[id];
                note(w, atlas.news);
            }
            n.voyage = -1;
            n.aboard = false;
        }
        if (w.day != 1)
            continue;
        if (a != player)
            exploreAI(w, a);
        if (n.project >= 0) {
            if (w.lands[n.site].owner != a)
                n.project = -1;
            else if (classes(w, n.site)[1] >= 80 && --n.months <= 0) {
                atlas.wonders[n.project] = a + 1;
                note(w, s.name + " • " + wonders18[n.project]);
                n.project = -1;
            }
        }
        int next = n.next(n.focus);
        if (n.count() < 60)
            n.points = min(2000, n.points + science(w, a));
        if (reachable(n, tree, next) && n.points >= tree[next].cost) {
            n.points -= tree[next].cost;
            n.known[next] = 1;
            if (a == player)
                note(w, "Открытие • " + tree[next].title);
            if (!reachable(n, tree, n.next(n.focus)))
                for (int j = 0; j < 6; j++)
                    if (reachable(n, tree, n.next(j))) {
                        n.focus = j;
                        break;
                    }
        }
        int revenue = 0;
        for (int k = 0; k < 120; k++) {
            auto& c = atlas.coast[k];
            if (c.master == a) {
                c.people = min(3500, c.people + 1 + int(n.era) + int(c.biome == 1 || c.biome == 4));
                revenue += 1 + c.people / 800;
            }
            if (c.posts & (1 << a)) {
                revenue += c.yield;
                if (w.month == 7) {
                    auto& good = stock(cap, trade::Salt + c.biome);
                    good = min(100, good + 1);
                }
            }
        }
        s.gold += min(40, revenue / 4 + (revenue > 0)) + 2 * owns(a, 1) + 2 * owns(a, 7);
        if (w.month == 1)
            s.gold += n.count(1) * 4;
    }
    if (w.day != 1)
        return;
    for (auto& c : atlas.coast)
        if (c.master >= 0 && c.master < 6 && !w.states[c.master].capital)
            c.master = 6 + int(&c - atlas.coast.data()) / 20;
        else if (c.master >= 6)
            c.people = min(5000, c.people + c.yield);
    for (int i = 0; i < 60; i++) {
        auto& p = w.lands[i];
        int a = p.owner;
        auto& n = atlas.nation[a];
        auto& z = atlas.city[i];
        int u = urban(w, i);
        auto cl = classes(w, i);
        if (z.water && p.pop < 32000)
            p.pop += 3 + n.count(3);
        if (p.pop > 36000)
            p.pop -= min(p.pop - 36000, p.pop / 230);
        if (w.month == 1) {
            w.states[a].gold += z.road + z.bridge * 3 + min(5, cl[2] / 650) + owns(a, 6);
            p.loyalty = min(100, p.loyalty + z.water + owns(a, 4) + n.count(5) / 4);
        }
        if (z.mill && cl[1] >= 80) {
            auto& wool = stock(i, trade::Silk);
            auto& wood = stock(i, trade::Wood);
            auto& arms = stock(i, trade::Armour);
            if (wool && wood && z.cloth < 15) {
                --wool;
                --wood;
                z.cloth += 1 + knows(a, 15);
            }
            if (z.cloth >= 2 && arms < 100) {
                z.cloth -= 2;
                arms++;
                z.made++;
            }
            auto& coal = stock(i, trade::Coal);
            auto& ore = stock(i, trade::Ore);
            if (coal && ore && z.powder < 12) {
                coal--;
                ore--;
                z.powder++;
                z.made++;
            }
        }
        if (w.month != 4 || p.pop < 1250)
            continue;
        int to = i, best = p.loyalty + 5 * (z.water + z.road) + u * 2;
        for (int j = 0; j < 60; j++)
            if (j != i && w.lands[j].owner == a && w.lands[j].pop < 32000) {
                auto& d = atlas.city[j];
                int score =
                    w.lands[j].loyalty + 5 * (d.water + d.road) + urban(w, j) * 2 - abs(i - j) / 3;
                if (score > best + 3) {
                    best = score;
                    to = j;
                }
            }
        if (to != i) {
            int amount = min(36, cl[0] / 300);
            p.pop -= amount;
            w.lands[to].pop += amount;
            atlas.migrants += amount;
        }
    }
}
bool Campaign::validAtlas() const {
    auto between = [](int k, int n) { return k >= 0 && k <= n; };
    if (!between(atlas.course, 2) || atlas.destination < -1 || atlas.destination >= 60 ||
        atlas.digs < 0 || atlas.migrants < 0 || atlas.books < 0 || atlas.thesis < 0)
        return false;
    for (int owner : atlas.wonders)
        if (!between(owner, 6))
            return false;
    for (const auto& n : atlas.nation) {
        if (!between(n.era, 3) || !between(n.focus, 5) || !between(n.plan, 5) || n.project < -1 ||
            n.project >= 8 ||
            (n.project >= 0 && (!between(n.site, 59) || n.months < 1 || n.months > 48)) ||
            n.voyage < -1 || n.voyage >= 120 || (n.aboard && n.voyage < 0) ||
            !between(n.points, 2030) || !between(n.guns, 3) || !between(n.rifles, 3))
            return false;
        for (int i = 0; i < 60; i++)
            if (n.known[i] &&
                (n.known[i] != 1 || tree[i].era > n.era || (i % 10 && !n.known[i - 1]) ||
                 (tree[i].also >= 0 && !n.known[tree[i].also])))
                return false;
        for (int i = 0; i < 6; i++)
            if (!between(n.favor[i], 100) || !between(n.treaty[i], 1))
                return false;
    }
    for (auto& c : atlas.coast)
        if (c.master < -1 || c.master > 11 || !between(c.biome, 5) || !between(c.people, 5000) ||
            !between(c.seen, 63) || !between(c.posts, 63) || (c.posts & ~c.seen) || c.yield < 1 ||
            c.yield > 5)
            return false;
    for (auto& z : atlas.city)
        if (!between(z.road, 2) || !between(z.mill, 1) || !between(z.bridge, 1) ||
            !between(z.water, 1) || !between(z.cloth, 16) || !between(z.powder, 12))
            return false;
    return true;
}
