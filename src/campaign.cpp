#include "campaign.hpp"
#include <algorithm>
#include <fstream>
#include <json.hpp>
using namespace std;
using J = nlohmann::json;
Campaign::Campaign(unsigned seed) {
    key = seed;
    for (auto& d : J::parse(ifstream("data/buildings.json"))) {
        borough::Plan p{d.at("name"), d.at("job"),  d.at("gold"),     d.at("wood"),
                        d.at("iron"), d.at("days"), d.at("capacity"), d.at("effect")};
        if (p.gold < 0 || p.wood < 0 || p.iron < 0 || p.days < 0 ||
            (plans.empty() != (p.days == 0)) || p.capacity < 0 || p.capacity > 2)
            throw runtime_error("Проверьте параметры строительства");
        plans.push_back(p);
    }
    if (plans.size() != borough::Count)
        throw runtime_error("Проверьте перечень построек");
    foundWards();
    for (auto& d : J::parse(ifstream("data/diseases.json")))
        diseases.push_back({d.at("name"), d.at("days"), d.at("loss"), d.at("fatal"), d.at("spread"),
                            d.at("penalty")});
    if (diseases.size() != 3)
        throw runtime_error("Нужны три болезни");
    for (auto& u : J::parse(ifstream("data/units.json")))
        units.push_back({u.at("name"), u.at("price"), u.at("wage"), u.at("power")});
    if (units.size() != 5)
        throw runtime_error("Нужны пять типов войск");
    houses = J::parse(ifstream("data/houses.json")).get<vector<string>>();
    if (houses.size() != 12)
        throw runtime_error("Дома");
    for (auto& j : J::parse(ifstream("data/rulers.json")))
        leaders.push_back({j.at("name"), j.at("title"), j.at("power"), j.at("gold"), j.at("troops"),
                           j.at("age"), j.at("trait"), j.at("talent"), j.at("skills")});
    mt19937 gen(seed ^ 0x40a71u);
    for (auto& l : leaders)
        for (auto& skill : l.skills)
            skill = clamp(skill + int(gen() % 7) - 3, 1, 20);
    for (auto& j : J::parse(ifstream("data/towns.json")))
        towns.push_back({j.at("name"), {j.at("grain"), j.at("wood"), j.at("iron")}});
    if (towns.size() != 60)
        throw runtime_error("Нужно 60 городков");
    for (auto& j : J::parse(ifstream("data/events.json"))) {
        Story s{j.at(0), j.at(1), {}, j.at(4)};
        for (int i : {0, 1}) {
            auto& a = j.at(i + 2);
            s.options[i] = {a.at(0), a.at(1), a.at(2), a.at(3), a.at(4), a.at(5)};
        }
        stories.push_back(s);
    }
    if (leaders.size() != 12 || stories.size() < 2)
        throw runtime_error("Проверьте правителей и события");
}
void Campaign::note(const World& w, string s) {
    log.insert(log.begin(),
               to_string(w.day) + "." + to_string(w.month) + "." + to_string(w.year) + "    " + s);
    if (log.size() > 90)
        log.pop_back();
}
void Campaign::start(World& w, int h) {
    hero = h;
    player = h / 2;
    enemy = player ? 0 : 1;
    founding();
    auto& l = leaders.at(h);
    troops[player] += l.troops;
    w.states[player].gold += l.gold;
    deploy(w);
    initLine(w);
    note(w, l.name + " принимает присягу дружины.");
}
bool Campaign::border(const World& w, int side, int id) const {
    if (id < 1 || id > 60 || w.lands[id - 1].owner == side)
        return false;
    for (auto& p : w.lands)
        if (p.owner == side && near[id][p.id])
            return true;
    return false;
}
bool Campaign::declare(World& w, int target, bool incomingWar) {
    if (target == -1)
        target = enemy;
    if (target < 0 || target >= 6 || target == player || !w.states[target].capital)
        return false;
    bool possible = false;
    for (auto& p : w.lands)
        if (p.owner == target && border(w, player, p.id))
            possible = true;
    if (!possible)
        return false;
    auto& r = link(player, target);
    if (busy(target) || r.pact > w.elapsed || r.peace > w.elapsed)
        return false;
    int payer = incomingWar ? target : player;
    if (war || finished || w.elapsed < truce || w.states[payer].gold < 60)
        return false;
    w.states[payer].gold -= 60;
    enemy = target;
    war = true;
    held.clear();
    lost.clear();
    offer = deadline = 0;
    begin = w.elapsed;
    enemyStart = troops[enemy];
    ownStart = troops[player];
    r.opinion = -60;
    r.offer = 0;
    letter(w, payer, incomingWar ? player : enemy, "Мы вступаем в войну. Решение за мечом.");
    raid = w.elapsed + (incomingWar ? 10 : 28);
    if (incomingWar)
        ops.notice = 1;
    note(w, "Началась война • " + w.states[target].name);
    return true;
}
bool Campaign::recruit(World& w, int side) {
    int pos = ops.army[side].pos;
    if (!pos || incoming(side) || w.states[side].gold < 110)
        return false;
    int k = (side + w.month) % 4 + 1;
    if (w.states[side].gold < units[k].price + 100)
        k = 0;
    bool hired = muster(w, side, pos, k);
    if (!war || side != enemy || troops[side] < 90)
        for (auto& p : w.lands)
            if (p.owner == side && p.id != pos && muster(w, side, p.id, 0)) {
                hired = true;
                break;
            }
    return hired;
}
void Campaign::day(World& w) {
    if (b.land || event >= 0 || finished || !report.empty())
        return;
    w.tick();
    workSites(w);
    daily(w);
    politics(w);
    family(w);
    seasons(w);
    int ai = enemy;
    if (w.day == 1) {
        settle(w);
        for (int i = 0; i < 6; i++) {
            auto& f = w.states[i];
            int cost = wagesFor(i);
            wages[i] = int(min(f.gold, (long long)cost));
            if (f.gold < cost)
                troops[i] = max(0, troops[i] - 15);
            f.gold = max(0LL, f.gold - cost);
        }
        account(w);
        if (war && !offer && troops[ai] < 165 && recruit(w, ai))
            note(w, w.states[ai].name + " собирает подкрепление.");
    }
    for (int i = 0; i < 6; i++)
        sync(i);
    advance(w);
    if (b.land || ops.notice)
        return;
    if (war && !offer && !moving(ai) && w.elapsed >= raid) {
        int target = 0, score = 1000;
        for (auto& p : w.lands)
            if (p.owner == player && find(lost.begin(), lost.end(), p.id) == lost.end() &&
                border(w, ai, p.id)) {
                int s = p.loyalty + (p.building == "Крепость" ? 35 : 0) +
                        (ops.army[player].pos == p.id ? 18 : 0);
                if (s < score) {
                    score = s;
                    target = p.id;
                }
            }
        raid = w.elapsed + (incoming(ai) ? 4 : 36);
        if (target && troops[ai] >= max(40, troops[player] * 2 / 3) && march(w, ai, target))
            return;
    }
    if (w.elapsed >= nextEvent) {
        if (seen.size() >= stories.size())
            seen.clear();
        vector<int> pool;
        for (int n = 0; n < int(stories.size()); ++n) {
            auto& m = stories[n].months;
            if (n != last && find(seen.begin(), seen.end(), n) == seen.end() &&
                (m.empty() || find(m.begin(), m.end(), w.month) != m.end()))
                pool.push_back(n);
        }
        if (pool.empty()) {
            nextEvent = w.elapsed + 7;
            return;
        }
        event = pool[w.rng() % pool.size()];
        seen.push_back(event);
        last = event;
        do {
            site = w.rng() % 60;
        } while (w.lands[site].owner != player);
        nextEvent = w.elapsed + 24 + w.rng() % 23;
    }
}
bool Campaign::choose(World& w, int which) {
    if (event < 0 || which < 0 || which > 1)
        return false;
    auto& s = stories[event];
    auto& c = s.options[which];
    auto& p = w.lands[site];
    if (w.states[player].gold + c.gold < 0 || troops[player] + c.troops < 0)
        return false;
    w.states[player].gold += c.gold;
    p.loyalty = clamp(p.loyalty + c.loyalty, 0, 100);
    troops[player] = min(240, troops[player] + c.troops);
    note(w, p.name + " • " + s.title + " — " + c.label);
    stress = clamp(stress + tension(c), 0, 100);
    glory += prestige(c);
    if (c.future)
        pending.push_back({w.elapsed + 60, site, c.future, s.title});
    sync(player);
    event = -1;
    return true;
}
bool Campaign::invade(World& w, int a, int id) {
    auto& claimed = a == player ? held : lost;
    if (offer >= 2 || claimed.size() >= 3 ||
        find(claimed.begin(), claimed.end(), id) != claimed.end())
        return false;
    int cost = a == player ? marchCost() : 45;
    if ((a != player && a != enemy) || !war || b.land || event >= 0 || !report.empty() ||
        !border(w, a, id) || w.lands[id - 1].owner != (a == player ? enemy : player) ||
        troops[a] < 20 || w.states[a].gold < cost || (a == player && w.elapsed < ready))
        return false;
    w.states[a].gold -= cost;
    captured = false;
    b = {};
    b.land = id;
    b.attacker = a;
    for (int i : {player, enemy})
        b.initial[i] = b.men[i] = troops[i];
    for (int i : {player, enemy}) {
        sync(i);
        auto& f = ops.army[i];
        b.spirit[i] = f.food ? 100 : 68;
        if (i != a && f.pos != id)
            b.spirit[i] -= 12;
    }
    note(w, w.states[a].name + " • битва за " + w.lands[id - 1].name);
    return true;
}
void Campaign::fight(World& w, double dt) {
    if (!b.land)
        return;
    b.time += dt;
    while (b.land && b.time >= 4 + (b.step + 1) * .8) {
        ++b.step;
        int dmg[6]{};
        auto& p = w.lands[b.land - 1];
        for (int i : {player, enemy}) {
            int tactic = i == player ? b.order : b.enemyOrder;
            int other = i == player ? b.enemyOrder : b.order;
            int terrain = i == b.attacker            ? 0
                          : p.building == "Крепость" ? 5
                          : p.terrain == "Горы"      ? 3
                                                     : 1;
            int advantage = (tactic - other + 3) % 3 == 1 ? 5 : 0;
            dmg[i] =
                1 + quality(i, p, tactic) + b.men[i] / 26 + int(w.rng() % 5) + terrain + advantage +
                (i == player ? (leaders[hero].power + (office(0) >= 0 ? 2 : 0) +
                                (job() == 2 ? 2 : 0) + (hero == 2 && b.attacker == player ? 3 : 0) +
                                (hero == 8 && b.order == 2 ? 4 : 0) + leaders[hero].skills[4] / 8 -
                                stress / 40)
                             : 3);
        }
        for (int i : {player, enemy}) {
            int loss =
                min(b.men[i],
                    max(1, dmg[i == player ? enemy : player] -
                               (i == player ? leaders[hero].skills[1] / 8 + (hero == 0 ? 1 : 0) +
                                                  (hero == 10 && b.attacker != player ? 3 : 0)
                                            : 1)));
            b.men[i] -= loss;
            b.spirit[i] = max(0, b.spirit[i] - loss * 105 / max(1, b.initial[i]) - 2);
        }
        int ai = enemy;
        if (b.step % response() == 0)
            b.enemyOrder = (b.order + 1) % 3;
        if (!b.men[player] || !b.spirit[player])
            finish(w, ai);
        else if (!b.men[ai] || !b.spirit[ai])
            finish(w, player);
    }
}
void Campaign::finish(World& w, int winner) {
    if (!b.land)
        return;
    auto& p = w.lands[b.land - 1];
    int old = p.owner;
    oldOwner = old;
    captured = old != winner;
    for (int i : {player, enemy})
        troops[i] = b.men[i];
    for (int i : {player, enemy}) {
        sync(i);
        auto& f = ops.army[i];
        for (int j = 0; j < 5; j++)
            if (f.men[j])
                f.xp[j] = min(200, f.xp[j] + (i == winner ? 42 : 19));
        f.food = max(0, f.food - 6);
        if (i == b.attacker && winner == i)
            f.pos = p.id;
        if (i != winner && f.pos == p.id)
            f.pos = w.states[i].capital;
    }
    glory += winner == player ? 12 : -6;
    if (winner != old) {
        auto& t = towns[p.id - 1];
        t.ruin = 4;
        for (auto& n : t.stock)
            n /= 2;

        (winner == player ? held : lost).push_back(p.id);
        p.pop = max(500, p.pop * 96 / 100);
    }
    victor = winner;
    report = p.name + (winner == old ? " • оборона устояла" : " • временная оккупация");
    note(w, report);
    ready = w.elapsed + 10;
    b.land = 0;
    terms(w);
}
