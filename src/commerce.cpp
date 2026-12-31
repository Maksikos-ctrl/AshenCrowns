#include "campaign.hpp"
#include <algorithm>
#include <cmath>
using namespace std;
using namespace trade;

int Campaign::stock(int i, int k) const {
    return k < 3 ? towns.at(i).stock.at(k) : exchangeHouse.markets.at(i).stock.at(k);
}
int& Campaign::stock(int i, int k) {
    return k < 3 ? towns.at(i).stock.at(k) : exchangeHouse.markets.at(i).stock.at(k);
}
bool Campaign::coastal(const World& w, int i) const {
    if(workshop.project)return workshop.project->places.at(i).port>0;
    auto& p = w.lands.at(i);
    return p.y < 150 || p.y > 640 || p.x < 135 || p.x > 937;
}
void Campaign::openMarkets(const World& w) {
    exchangeHouse = {};
    array<int, 6> index{};
    for (auto& p : w.lands) {
        int i = p.id - 1, a = p.owner, n = index[a]++;
        auto& m = exchangeHouse.markets[i];
        m.port = coastal(w, i) && (n % 2 == 0 || w.states[a].capital == p.id);
        // Each realm starts with a small metallurgical chain and two local specialities.
        m.shop = n < 6    ? n
                 : n == 6 ? (a == 1   ? 6
                             : a == 3 ? 13
                             : a == 5 ? 12
                                      : 8)
                 : n == 7 ? (a == 2   ? 10
                             : a == 4 ? 14
                                      : 7)
                          : -1;
        m.level = m.shop < 0 ? 0 : 1;
        for (int k = 3; k < Count; k++) {
            stock(i, k) = 4 + int((key + 37u * i + 17u * k) % 14);
            if (k == Fish && m.port)
                stock(i, k) += 25;
            if ((k == Ore && p.terrain == "Горы") || (k == Horses && a == 1) ||
                (k == Silk && a == 3) || (k == Spice && a == 4))
                stock(i, k) += 22;
        }
    }
    for (int a = 0; a < 6; a++)
        exchangeHouse.banks[a].opening = w.states[a].gold;
    for (int i = 0; i < 60; i++)
        for (int k = 0; k < Count; k++)
            exchangeHouse.markets[i].previous[k] = price(w, i, k);
}
bool Campaign::closed(const World& w, int a, int b, bool sea) const {
    auto& net = exchangeHouse;
    if (sea)
        for (int c = 0; c < 6; c++)
            if (net.blockades[c * 6 + a] > w.elapsed || net.blockades[c * 6 + b] > w.elapsed)
                return true;
    if (a == b)
        return false;
    return !w.states[a].capital || !w.states[b].capital || net.bans[a * 6 + b] > w.elapsed ||
           net.bans[b * 6 + a] > w.elapsed || ties[min(a, b) * 6 + max(a, b)].conflict ||
           (war && ((a == player && b == enemy) || (b == player && a == enemy)));
}
bool Campaign::treaty(World& w, int a, int b, int action) {
    if (a < 0 || b < 0 || a >= 6 || b >= 6 || a == b || !w.states[b].capital)
        return false;
    auto& net = exchangeHouse;
    auto& f = w.states[a];
    auto& r = link(a, b);
    int i = 6 * a + b, j = 6 * b + a;
    string msg;
    if (action == 0) {
        if (net.treaties[i] > w.elapsed || closed(w, a, b) || r.opinion < -20 || f.gold < 40)
            return false;
        f.gold -= 40;
        net.treaties[i] = net.treaties[j] = w.elapsed + 365;
        r.opinion = min(100, r.opinion + 8);
        msg = "Торговая грамота на год • пошлины снижены вдвое";
    } else if (action == 1) {
        if (net.bans[i] > w.elapsed) {
            net.bans[i] = 0;
            msg = "Эмбарго снято";
        } else {
            net.treaties[i] = net.treaties[j] = 0;
            net.bans[i] = w.elapsed + 180;
            r.opinion = max(-100, r.opinion - 16);
            msg = "Объявлено эмбарго на 180 дней";
        }
    } else if (action == 2) {
        bool portA = false, portB = false;
        for (auto& p : w.lands)
            if (net.markets[p.id - 1].port) {
                portA |= p.owner == a;
                portB |= p.owner == b;
            }
        if (!portA || !portB || f.gold < 85 || net.blockades[i] > w.elapsed || troops[a] < 60)
            return false;
        f.gold -= 85;
        net.blockades[i] = w.elapsed + 60;
        r.opinion = max(-100, r.opinion - 25);
        msg = "Морская блокада на 60 дней";
    } else
        return false;
    if (a == player || b == player)
        letter(w, a, b, msg);
    return true;
}
bool Campaign::borrow(World& w, int a, bool pay) {
    if (a < 0 || a >= 6)
        return false;
    auto& b = exchangeHouse.banks[a];
    auto& gold = w.states[a].gold;
    if (pay) {
        int n = min(300, b.debt);
        if (!n || gold < n)
            return false;
        gold -= n;
        b.debt -= n;
        if (!b.debt)
            b.arrears = 0;
    } else {
        if (b.banned > w.elapsed || b.debt > 600 || b.arrears)
            return false;
        gold += 300;
        b.debt += 300;
        b.loans++;
        b.inflation = min(60, b.inflation + 4);
    }
    return true;
}
bool Campaign::invest(World& w, int a, int i, int plan) {
    if (i < 0 || i >= 60 || w.lands[i].owner != a || civic[i].revolt || plan < -1 ||
        plan >= int(recipes.size()))
        return false;
    auto& m = exchangeHouse.markets[i];
    auto& gold = w.states[a].gold;
    int cost = plan < 0 ? 150 : m.shop == plan ? 120 : 90;
    if (gold < cost || stock(i, Wood) < 5 || stock(i, Stone) < 3)
        return false;
    if (plan < 0) {
        if (!coastal(w, i) || m.port >= 2)
            return false;
        ++m.port;
    } else {
        if (m.shop == plan && m.level >= 3)
            return false;
        m.level = m.shop == plan ? m.level + 1 : 1;
        m.shop = plan;
        m.made = 0;
    }
    gold -= cost;
    stock(i, Wood) -= 5;
    stock(i, Stone) -= 3;
    return true;
}
void Campaign::craftGoods(World& w, int i) {
    auto& p = w.lands[i];
    auto& m = exchangeHouse.markets[i];
    Basket start;
    for (int k = 0; k < Count; k++) {
        start[k] = stock(i, k);
        m.previous[k] = price(w, i, k);
    }
    auto add = [&](int k, int n) { stock(i, k) = clamp(stock(i, k) + n, 0, 100); };
    m.made = 0;
    if (!civic[i].revolt && !towns[i].ruin && line.place[i].lockdown <= w.elapsed) {
        if (coastal(w, i) && !closed(w, p.owner, p.owner, true))
            add(Fish, 3 + 3 * m.port);
        add(Ore, p.resource == "Железо" ? 6 : 1);
        add(Coal, p.terrain == "Леса" ? 3 : 1);
        add(Stone, p.resource == "Камень" ? 6 : 1);
        add(Meat, p.terrain == "Степь" ? 6 : 3);
        add(Horses, p.resource == "Кони" || p.owner == 1 ? 4 : 1);
        add(Salt, coastal(w, i) ? 4 : 1);
        if (p.owner == 3)
            add(Silk, 2);
        if (p.owner == 4)
            add(Spice, 2);
        if (p.terrain == "Горы")
            add(Gold, 2);
        if (m.shop >= 0) {
            auto& recipe = recipes[m.shop];
            for (int batch = 0; batch < m.level; batch++) {
                if (stock(i, recipe.output) + recipe.amount > 100)
                    break;
                bool ok = true;
                for (auto q : recipe.inputs)
                    if (stock(i, q[0]) < q[1])
                        ok = false;
                if (!ok)
                    break;
                for (auto q : recipe.inputs)
                    add(q[0], -q[1]);
                add(recipe.output, recipe.amount);
                m.made += recipe.amount;
            }
        }
    }
    // Food substitutes can replenish the shared granary, including army supplies.
    for (int k : {Fish, Meat, Cheese})
        if (stock(i, Grain) < 14 && stock(i, k) >= 3) {
            add(k, -3);
            add(Grain, 3);
        }
    for (int k = 3; k < Count; k++) {
        bool luxury = k >= Wine && k <= Gold;
        int need = luxury ? (w.month + i + k) % 3 == 0 : 1;
        if (stock(i, k) > 45)
            need += 2;
        if (k == Arms || k == Armour || k == Horses)
            need = (w.month + i + k) % 4 == 0;
        add(k, -need);
    }
    for (int k = 0; k < Count; k++)
        m.change[k] = stock(i, k) - start[k];
}
// One parcel clears against a private local market. Quote the price after
// delivery to prevent instant buy-back profit. Duties belong to the importing crown.
int Campaign::localBid(const World& w, int i, int k, int n) const {
    return max(1, price(w, i, k, n) - 1);
}
Estimate Campaign::estimate(const World& w, int a, const Route& t) const {
    Estimate q;
    if (a < 0 || a >= 6 || t.from < 0 || t.to < 0 || t.from >= 60 || t.to >= 60 || t.from == t.to ||
        t.good < 0 || t.good >= Count || t.carrier < 0 || t.carrier >= 3) {
        q.reason = "Выберите разные города";
        return q;
    }
    auto& x = w.lands[t.from];
    auto& y = w.lands[t.to];
    auto& net = exchangeHouse;
    if (a != x.owner && a != y.owner) {
        q.reason = "Нужен свой город";
        return q;
    }
    if (closed(w, x.owner, y.owner, t.sea)) {
        q.reason = "Война, эмбарго или блокада";
        return q;
    }
    if (civic[t.from].revolt || civic[t.to].revolt || line.place[t.from].lockdown > w.elapsed ||
        line.place[t.to].lockdown > w.elapsed) {
        q.reason = "Мятеж или карантин";
        return q;
    }
    int port = min(net.markets[t.from].port, net.markets[t.to].port);
    if (t.sea && !port) {
        q.reason = "Нужны два порта";
        return q;
    }
    q.units = t.sea ? 8 + 4 * port : 6;
    int dist = int(hypot(x.x - y.x, x.y - y.y));
    q.days = 3 + dist / (t.sea ? 85 : 44);
    int share = net.share[t.carrier] * 100 / (net.share[0] + net.share[1] + net.share[2] + 1);
    int commission = (t.carrier == 0 ? 2 : 5) + (share > 42 ? 4 : 0);
    if (t.carrier == net.banks[a].patron)
        commission = max(1, commission - 2);
    if (t.carrier == 2)
        q.days = max(2, q.days * 2 / 3);
    q.risk = clamp((t.sea ? 22 : 9) + (civic[t.from].crime + civic[t.to].crime) / 5 -
                       (t.guard ? 18 : 0) - (t.carrier == 1 ? 7 : 0),
                   1, 80);
    int goods = q.units * price(w, t.from, t.good);
    int tax = x.owner == y.owner ? 0 : net.banks[y.owner].tariff;
    if (net.treaties[x.owner * 6 + y.owner] > w.elapsed)
        tax /= 2;
    q.duty = (goods * tax + 99) / 100;
    q.cost = goods + q.duty + commission + q.days / 3 + (t.guard ? 7 : 0);
    q.sale = localBid(w, t.to, t.good, q.units) * q.units;
    if (stock(t.from, t.good) < q.units)
        q.reason = "Мало товара на складе";
    else if (stock(t.to, t.good) + q.units > 100)
        q.reason = "Склад получателя полон";
    else if (w.states[a].gold < q.cost)
        q.reason = "Не хватает золота";
    else if (net.banks[a].lines.size() >= 4)
        q.reason = "Заняты все четыре маршрута";
    return q;
}
bool Campaign::send(World& w, int a, Route t) {
    auto q = estimate(w, a, t);
    if (!q.reason.empty())
        return false;
    auto& b = exchangeHouse.banks[a];
    stock(t.from, t.good) -= q.units;
    w.states[a].gold -= q.cost;
    t.cost = q.cost;
    t.days = t.left = q.days;
    t.duty = q.duty;
    t.units = q.units;
    t.partner = w.lands[t.from].owner == a ? w.lands[t.to].owner : w.lands[t.from].owner;
    b.lines.push_back(t);
    return true;
}
void Campaign::traffic(World& w) {
    auto& net = exchangeHouse;
    for (int a = 0; a < 6; a++) {
        auto& b = net.banks[a];
        vector<Route> again;
        for (auto& t : b.lines) {
            if (--t.left > 0)
                continue;
            int x = w.lands[t.from].owner, y = w.lands[t.to].owner;
            bool stop = closed(w, x, y, t.sea) || civic[t.to].revolt ||
                        line.place[t.to].lockdown > w.elapsed ||
                        !((x == a && y == t.partner) || (x == t.partner && y == a));
            int n = stop ? 0 : min(t.units, 100 - stock(t.to, t.good));
            int back = t.units - n;
            int risk = estimate(w, a, t).risk;
            unsigned roll = (key * 79u + w.elapsed * 109u + t.from * 19u + t.to * 313u +
                             t.good * 17u + a * 61u) %
                            101;
            bool attack = n > 0 && int(roll) < risk;
            if (attack) {
                b.attacks++;
                n -= max(1, n / 2);
            }
            int take = n * localBid(w, t.to, t.good, n);
            stock(t.to, t.good) += n;
            stock(t.from, t.good) = min(100, stock(t.from, t.good) + back);
            int refund = back * max(0, t.cost - t.duty - 10) / t.units;
            int toll = stop ? 0 : t.duty;
            w.states[y].gold += toll;
            net.banks[y].customs += toll;
            w.states[a].gold += take + refund;
            b.margin += take + refund - t.cost;
            if (n) {
                b.completed++;
                net.share[t.carrier] += n;
                if (x != y) {
                    net.banks[x].exports += n;
                    net.banks[y].imports += n;
                }
            }
            if (a == player)
                note(w, (stop     ? string("Возврат груза")
                         : attack ? string(t.sea ? "Пираты" : "Разбойники")
                                  : string(t.sea ? "Корабль" : "Караван")) +
                            " • " + towns[t.to].name + " • " + wares[t.good].name + " ×" +
                            to_string(n) + " • итог " + to_string(take + refund - t.cost));
            if (!stop && t.repeat)
                again.push_back(t);
        }
        erase_if(b.lines, [](auto& t) { return !t.left; });
        for (auto& t : again)
            if (!send(w, a, t) && a == player)
                note(w, "Маршрут остановлен • " + estimate(w, a, t).reason);
    }
}
// Fixed costs are also used by the campaign's monthly forecast.
int Campaign::burden(const World& w, int a) const {
    auto& b = exchangeHouse.banks[a];
    auto& f = w.states[a];
    return (b.debt * 2 + 99) / 100 + int(max(0LL, f.gold - 2500) / 12) +
           max(0, count(w, a) - 10) * 25 + max(0, w.forecast(a) + fees[a]) * b.corruption / 100 +
           b.supply;
}
void Campaign::merchants(World& w, int a) {
    auto& f = w.states[a];
    auto& net = exchangeHouse;
    auto& b = net.banks[a];
    if (!f.capital)
        return;
    bool fighting = busy(a) || (war && (player == a || enemy == a));
    if (f.gold < 75 && fighting && !b.debt)
        borrow(w, a, false);
    else if (f.gold > 800 && b.debt)
        borrow(w, a, true);
    b.tariff = f.gold < 180 ? 14 : fighting ? 10 : 6;
    if (f.gold > 430 && w.month % 3 == 0) {
        for (auto& p : w.lands)
            if (p.owner == a) {
                int i = p.id - 1;
                auto& m = net.markets[i];
                if (coastal(w, i) && m.port < 1 && invest(w, a, i, -1))
                    break;
                if (m.shop < 0 && invest(w, a, i, fighting ? 4 : 8))
                    break;
                if (m.shop >= 0 && m.made && stock(i, recipes[m.shop].output) < 35 &&
                    invest(w, a, i, m.shop))
                    break;
            }
    }
    int best = 2;
    Route plan;
    // Search both imports and exports. Limit the search to one commodity
    // per city per month, cycling through the whole catalogue.
    for (int i = 0; i < 60; i++)
        if (w.lands[i].owner == a) {
            int k = (i * 11 + w.year * 12 + w.month) % Count;
            if (stock(i, Grain) < 8)
                k = Grain;
            auto& m = net.markets[i];
            if (m.shop >= 0 && !m.made && stock(i, Grain) > 8)
                for (auto x : recipes[m.shop].inputs)
                    if (stock(i, x[0]) < x[1]) {
                        k = x[0];
                        break;
                    }
            for (int j = 0; j < 60; j++) {
                if (i == j)
                    continue;
                Route t;
                bool take = stock(i, k) < 8;
                t.from = take ? j : i;
                t.to = take ? i : j;
                t.good = k;
                if (stock(t.from, k) < 8 || stock(t.from, k) < stock(t.to, k) + 4)
                    continue;
                t.sea = m.port && net.markets[j].port && stock(t.from, k) >= 16;
                t.guard = wares[k].base >= 14;
                t.carrier = t.guard ? 1 : (t.sea ? 2 : 0);
                Estimate q = estimate(w, a, t);
                if (!q.reason.empty() || q.cost + 60 > f.gold)
                    continue;
                int gain = q.sale - q.cost - q.sale * q.risk / 200;
                if (take && k == Grain)
                    gain += 40;
                if (gain > best) {
                    best = gain;
                    plan = t;
                }
            }
        }
    if (best > 2 && send(w, a, plan)) {
        int p = net.banks[a].lines.back().partner;
        if (p != a && p != player && net.treaties[a * 6 + p] <= w.elapsed && f.gold > 480 &&
            best > 16)
            treaty(w, a, p, 0);
    }
    if (fighting && f.gold > 600 && w.month % 3 == 0)
        for (int p = 0; p < 6; p++)
            if (a != p && (link(a, p).conflict || (war && a == enemy && p == player))) {
                if (net.bans[a * 6 + p] <= w.elapsed)
                    treaty(w, a, p, 1);
                treaty(w, a, p, 2);
                break;
            }
}
void Campaign::clearing(World& w) {
    auto& net = exchangeHouse;
    for (int& n : net.share)
        n = max(10, n * 9 / 10);
    for (int a = 0; a < 6; a++) {
        auto& b = net.banks[a];
        auto& f = w.states[a];
        auto& gold = f.gold;
        if (!f.capital)
            continue;
        bool fighting = busy(a) || (war && (a == player || a == enemy));
        int crime = 0, cities = 0, ports = 0;
        for (auto& p : w.lands)
            if (p.owner == a) {
                crime += civic[p.id - 1].crime;
                cities++;
                ports += net.markets[p.id - 1].port;
            }
        int target = 2 + crime / max(1, cities) / 6 + b.tariff / 4 + (fighting ? 3 : 0);
        b.corruption =
            clamp(b.corruption + (target > b.corruption) - (target < b.corruption), 0, 40);
        int pressure =
            starved[a] * 2 + (fighting ? 4 : 0) + b.debt / 100 + int(min(25LL, gold / 1000));
        b.inflation = clamp(b.inflation + clamp(pressure - b.inflation, -2, 3), 0, 60);
        auto debit = [&](int cost) {
            int paid = int(min<long long>(gold, max(0, cost)));
            gold -= paid;
            return paid;
        };
        b.leak = debit(int((f.last + fees[a]) * b.corruption / 100));
        // Upkeep of public works scales with an accumulated surplus.
        int works = int(max(0LL, gold - 2500) / 12) + ports * 2 + max(0, cities - 10) * 25;
        b.reserve = debit(min(works, int(max(0LL, gold - 120))));
        int need = troops[a] / 125 + (fighting ? troops[a] / 55 + 1 : 0), missing = 0;
        for (int k : {Arms, Armour, Horses}) {
            int required = k == Arms ? need : k == Armour ? need / 2 : ops.army[a].men[3] / 40;
            for (auto& p : w.lands)
                if (p.owner == a && required) {
                    int n = min(stock(p.id - 1, k), required);
                    stock(p.id - 1, k) -= n;
                    required -= n;
                }
            missing += required;
        }
        int cost = missing * 6 + wagesFor(a) * b.inflation / 100;
        b.supply = debit(cost);
        if (b.supply < cost)
            ops.army[a].food = max(0, ops.army[a].food - 3);
        int due = (b.debt * 2 + 99) / 100;
        b.interest = debit(due);
        if (b.interest < due)
            b.arrears++;
        else
            b.arrears = 0;
        if (b.arrears >= 3) {
            b.failures++;
            b.banned = w.elapsed + 730;
            b.arrears = b.debt = 0;
            b.inflation = min(60, b.inflation + 20);
            for (auto& p : w.lands)
                if (p.owner == a)
                    p.loyalty = max(0, p.loyalty - 18);
            note(w, f.name + " • банкротство, кредит закрыт на 730 дней");
        }
        if (a != player)
            merchants(w, a);
        b.earned = b.customs + b.margin;
        b.margin = b.customs = 0;
        b.history.push_back(int(clamp(max(0LL, gold - (a == player ? overhead() : 0)) - b.opening,
                                      -100000000LL, 100000000LL)));
        if (b.history.size() > 24)
            b.history.erase(b.history.begin());
        b.opening = max(0LL, gold - (a == player ? overhead() : 0));
    }
}
