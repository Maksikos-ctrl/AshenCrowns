#include "campaign.hpp"
#include <algorithm>
#include <fstream>
#include <json.hpp>
using namespace std;
using J = nlohmann::json;
Campaign::Campaign(unsigned seed) {
    key = seed;
    auto d18 = J::parse(ifstream("data/discovery.json"));
    d18.at("lands").get_to(names18);
    d18.at("nations").get_to(nations18);
    d18.at("wonders").get_to(wonders18);
    d18.at("jobs").get_to(jobs18);
    for (auto& d : d18.at("tech"))
        tree.push_back({d.at(0), d.at(1), d.at(2), d.at(3)});
    if (tree.size() != 60 || names18.size() != 120 || jobs18.size() != 16 ||
        nations18.size() != 6 || wonders18.size() != 8)
        throw runtime_error("Каталог открытий");
    initAtlas();
    auto heroData = J::parse(ifstream("data/hero.json"));
    heroData.at("skills").get_to(skillNames);
    heroData.at("equipment").get_to(gearNames);
    for (auto& d : heroData.at("weapons")) {
        weapons.push_back({d.at(0), d.at(1), d.at(2), d.at(3), d.at(4), d.at(5)});
        auto& item = weapons.back();
        if (item.skill < 0 || item.skill > 2 || item.damage <= 0 || item.damage > 200 ||
            item.range < 1 || item.range > 70 || item.energy < 1 || item.energy > 100 ||
            item.delay < .1 || item.delay > 10)
            throw runtime_error("Параметры оружия");
    }
    if (weapons.size() != 6 || skillNames.size() != 10 || gearNames.size() != 10)
        throw runtime_error("data/hero.json");
    auto faithData = J::parse(ifstream("data/faith.json"));
    for (auto& d : faithData.at("rites")) {
        creeds.push_back({d.at(0), d.at(1), d.at(2), d.at(3), d.at(4), d.at(5)});
        auto& f = creeds.back();
        if (f.site < 1 || f.site > 60 || f.month < 1 || f.month > 12)
            throw runtime_error("Место праздника");
    }
    for (auto& d : faithData.at("studies")) {
        studies.push_back({d.at(0), d.at(1), d.at(2), d.at(3)});
        auto& study = studies.back();
        if (study.parent < -1 || study.parent >= int(studies.size()) - 1 || study.price < 1 ||
            study.price > 1000)
            throw runtime_error("Ветвь знаний");
    }
    if (creeds.size() != 5 || studies.size() != 9)
        throw runtime_error("data/faith.json");
    auto tides = J::parse(ifstream("data/sea.json"));
    tides.at("names").get_to(islandNames);
    tides.at("kingdoms").get_to(kingdoms);
    for (auto& d : tides.at("designs")) {
        designs.push_back(
            {d.at(0), d.at(1), d.at(2), d.at(3), d.at(4), d.at(5), d.at(6), d.at(7), d.at(8)});
        auto& spec = designs.back();
        if (spec.hull < 1 || spec.hull > 1000 || spec.crew < 1 || spec.crew > 500 ||
            spec.guns < 1 || spec.guns > 200 || spec.speed < 0 || spec.speed > 30 ||
            spec.price < 0 || spec.wood < 0 || spec.iron < 0 || spec.days < 0)
            throw runtime_error("Параметры корабля");
    }
    if (designs.size() != 6 || kingdoms.size() != 3 || islandNames.size() != 60)
        throw runtime_error("Морская карта");
    auto tradeData = J::parse(ifstream("data/commerce.json"));
    for (auto& d : tradeData.at("goods")) {
        trade::Ware x{d.at(0), d.at(1)};
        if (x.base < 1 || x.base > 500)
            throw runtime_error("Цена товара");
        wares.push_back(x);
    }
    for (auto& d : tradeData.at("recipes")) {
        trade::Recipe x{d.at(0), d.at(1), d.at(2), d.at(3)};
        if (x.output < 0 || x.output >= trade::Count || x.amount < 1 || x.amount > 50)
            throw runtime_error("Продукт");
        for (auto a : x.inputs)
            if (a[0] < 0 || a[0] >= trade::Count || a[1] <= 0 || a[1] > 50)
                throw runtime_error("Сырьё");
        recipes.push_back(x);
    }
    if (wares.size() != trade::Count || recipes.size() < 15)
        throw runtime_error("Товары");
    auto traits = J::parse(ifstream("data/legacy.json"));
    traits.at("natures").get_to(natures);
    traits.at("goals").get_to(goals);
    traits.at("schools").get_to(schools);
    traits.at("rites").get_to(rites);
    if (natures.size() != 6 || goals.size() != 4 || schools.size() != 5 || rites.size() != 11)
        throw runtime_error("Проверьте правила двора");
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
    kinInit(w, false);
    openMarkets(w);
    chart(w);
    initFaith(w);
    initAtlas();
    census(w);
    passage.init(key);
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
    if (council.bound(player,target) || busy(target) || r.pact > w.elapsed || r.peace > w.elapsed)
        return false;
    int payer = incomingWar ? target : player;
    if (war || finished || w.elapsed < truce || w.states[payer].gold < 60)
        return false;
    w.states[payer].gold -= 60;
    enemy = target;
    war = true;
    record(w, player, blood::Pact, line.throne[player],
           "Началась война. Противник — " + w.states[target].name + ".");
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
    // A defender with reserves fortifies its most populous exposed town.
    if (!incomingWar && w.states[target].gold >= 225) {
        int chosen = 0;
        for (auto& p : w.lands)
            if (p.owner == target && border(w, player, p.id) && !fort(w, p.id) &&
                towns[p.id - 1].stock[1] >= 8 && (!chosen || p.pop > w.lands[chosen - 1].pop))
                chosen = p.id;
        if (chosen)
            fortify(w, chosen, target);
    }
    if (incomingWar)
        bless(w, target, player);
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
    if (ocean.clash.active() || b.land || event >= 0 || finished || !report.empty())
        return;
    w.tick();
    book.day(*this, w);
    if(workshop.project && w.elapsed==workshop.project->trigger && workshop.node>=0)workshop.alert=true;
    if (passage.order >= 0 && w.elapsed >= passage.ready) {passage.owned |= 1 << passage.order; passage.order=-1;}
    heroDay(w);
    progress(w);
    frontier(w);
    reign(w);
    workSites(w);
    daily(w);
    politics(w);
    family(w);
    seasons(w);
    kinDay(w);
    if (w.day == 1) {
        for (auto& o : staff.officers) {
            int i = o.soldier;
            if (!living(i)) {
                o.jailer = -1;
                continue;
            }
            if (o.jailer >= 0 && court[i].realm != player && o.jailer != player &&
                w.states[court[i].realm].gold > 240)
                ransom(w, court[i].realm, o.jailer, i);
        }
    }
    civicDay(w);
    traffic(w);
    if (ocean.charter)
        maritime(w);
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
        clearing(w);
        faithMonth(w);
        parliament(w);
        passage.month(*this,w);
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
    troops[player] = min(tactics::limit, troops[player] + c.troops);
    note(w, p.name + " • " + s.title + " — " + c.label);
    stress = clamp(stress + tension(c), 0, 100);
    glory += prestige(c);
    if (c.future)
        pending.push_back({w.elapsed + 60, site, c.future, s.title});
    sync(player);
    event = -1;
    return true;
}
void Campaign::finish(World& w, int winner) {
    if (!b.land)
        return;
    auto& p = w.lands[b.land - 1];
    int old = p.owner;
    oldOwner = old;
    captured = old != winner;
    for (int i : {player, enemy}) {
        auto& front = clash.sides[i];
        if (front.corps == 2) {
            p.pop = max(500, p.pop - (b.initial[i] - b.men[i]));
            continue;
        }
        auto& f = front.corps == 1 ? second : ops.army[i];
        troops[i] = max(0, troops[i] - (b.initial[i] - b.men[i]));
        f.men.fill(0);
        for (auto& wing : front.wings)
            for (int j = 0; j < 5; j++)
                f.men[j] += wing.ranks[j];
        if (front.corps == 1 && !b.men[i])
            dismissSecond();
        sync(i);
        for (int j = 0; j < 5; j++)
            if (f.men[j])
                f.xp[j] = min(200, f.xp[j] + (i == winner ? 42 : 19));
        f.food = max(0, f.food - 6);
        if (i == b.attacker && winner == i)
            f.pos = p.id;
        if (i != winner && f.pos == p.id)
            f.pos = w.states[i].capital;
    }
    battlefieldReward(w, winner == player);
    honours(w, winner);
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
