#include "campaign.hpp"
#include <algorithm>
#include <queue>
using namespace std;
using namespace borough;

namespace borough {
static bool adjacent(int a, int b) {
    return abs(a % width - b % width) + abs(a / width - b / width) == 1;
}
// All streets must have a path to the common gate. Other lots need a street on one side.
bool linked(const Ward& ward, int id) {
    if (id < 0 || id >= cells || ward.lots[gate].kind != Road)
        return false;
    array<bool, cells> seen{};
    queue<int> pending;
    pending.push(gate);
    seen[gate] = true;
    while (!pending.empty()) {
        int at = pending.front();
        pending.pop();
        if (at == id || adjacent(at, id))
            return true;
        for (int n : {at - 1, at + 1, at - width, at + width})
            if (n >= 0 && n < cells && !seen[n] && adjacent(n, at) && ward.lots[n].kind == Road) {
                seen[n] = true;
                pending.push(n);
            }
    }
    return false;
}
static int crews(const Ward& ward) {
    int total = 3;
    for (auto& lot : ward.lots)
        if (lot.kind == House && !lot.until)
            total += 2;
    return total;
}
static int busyCrews(const Ward& ward) {
    int busy = 0;
    for (auto& lot : ward.lots)
        busy += lot.staff;
    return busy;
}
bool valid(const Ward& ward, const vector<Plan>& plans) {
    int sites = 0;
    if (ward.lots[gate].kind != Road || ward.mood < 0 || ward.mood > 100 || ward.unrest < 0 ||
        ward.unrest > 2)
        return false;
    for (int qty : {ward.flour, ward.bread, ward.tools})
        if (qty < 0 || qty > 100)
            return false;
    for (int j = 0; j < cells; j++) {
        const auto& lot = ward.lots[j];
        if (lot.kind < Empty || lot.kind >= Count || lot.staff < 0 || lot.until < 0)
            return false;
        if (lot.kind == Empty) {
            if (lot.until || lot.staff)
                return false;
            continue;
        }
        if (lot.until && ++sites > 3)
            return false;
        if (!linked(ward, j) || lot.staff > plans[lot.kind].capacity ||
            (lot.until && (lot.staff || lot.kind == Road)))
            return false;
    }
    return busyCrews(ward) <= crews(ward);
}
} // namespace borough
void Campaign::foundWards() {
    for (auto& ward : wards) {
        ward = {};
        for (int j = 24; j <= gate; ++j)
            ward.lots[j].kind = Road;
        ward.lots[17].kind = House;
        ward.lots[31] = {Farm, 0, 1};
    }
}
string Campaign::checkBuild(const World& w, int side, int i, int id, int kind) const {
    if (i < 0 || i >= 60 || id < 0 || id >= cells || side < 0 || side >= 6 ||
        w.lands[i].owner != side)
        return "Чужая земля";
    auto& ward = wards[i];
    auto& place = ward.lots[id];
    auto& stock = towns[i].stock;
    if (kind == Empty) {
        if (id == gate || place.kind == Empty)
            return "Въезд должен остаться открытым";
        Ward copy = ward;
        copy.lots[id] = {};
        if (busyCrews(copy) > crews(copy))
            return "Сначала освободите бригады";
        if (!valid(copy, plans))
            return "Снос отрежет соседей от въезда";
        return {};
    }
    if (kind < 0 || kind >= Count || place.kind != Empty)
        return "Этот участок уже занят";
    if (!linked(ward, id))
        return "Нужна дорога по соседству со входом или другой дорогой";
    int sites = 0;
    for (auto& lot : ward.lots)
        sites += lot.until != 0;
    if (kind != Road && sites >= 3)
        return "Уже строятся три здания";
    const auto& plan = plans[kind];
    auto& gold = w.states[side].gold;
    if (gold < plan.gold || stock[1] < plan.wood || stock[2] < plan.iron)
        return "Недостаточно золота, дерева или железа";
    return {};
}
string Campaign::develop(World& w, int side, int i, int id, int kind) {
    auto error = checkBuild(w, side, i, id, kind);
    if (!error.empty())
        return error;
    auto& ward = wards[i];
    auto& place = ward.lots[id];
    if (kind == Empty) {
        place = {};
        return {};
    }
    auto& stock = towns[i].stock;
    auto& gold = w.states[side].gold;
    const auto& plan = plans[kind];
    gold -= plan.gold;
    stock[1] -= plan.wood;
    stock[2] -= plan.iron;
    int days = plan.days;
    if (days && ward.tools) {
        --ward.tools;
        days = (days + 1) / 2;
    }
    place = {kind, days ? w.elapsed + days : 0, 0};
    return {};
}
bool Campaign::staffSite(const World& w, int i, int id, int change) {
    if (i < 0 || i >= 60 || id < 0 || id >= cells || w.lands[i].owner != player ||
        (change != 1 && change != -1))
        return false;
    auto& ward = wards[i];
    auto& lot = ward.lots[id];
    if (lot.until || lot.kind < 0 || lot.staff + change < 0 ||
        lot.staff + change > plans[lot.kind].capacity || busyCrews(ward) + change > crews(ward))
        return false;
    lot.staff += change;
    return true;
}
void Campaign::workSites(World& w) {
    for (int i = 0; i < 60; i++) {
        auto& ward = wards[i];
        for (auto& lot : ward.lots)
            if (lot.until && lot.until <= w.elapsed) {
                lot.until = 0;
                if (plans[lot.kind].capacity && busyCrews(ward) < crews(ward))
                    lot.staff = 1;
                if (w.lands[i].owner == player)
                    note(w, towns[i].name + " • готово — " + plans[lot.kind].name);
            }
    }
}
bool Campaign::hasClinic(int i) const {
    for (auto& lot : wards[i].lots)
        if (lot.kind == Hospital && lot.staff && !lot.until)
            return true;
    return false;
}
// Preview and settlement use the same transaction. Each stage sees the preceding stage's output.
static Report produce(Ward& ward, array<int, 3>& stock, const Province& p, const Climate& sky,
                      bool isolated) {
    Report r;
    auto before = stock;
    r.crews = crews(ward);
    r.used = busyCrews(ward);
    r.families = clamp(3 + p.pop / 4000, 4, 12);
    r.homes = 4;
    r.water = 6;
    for (auto& lot : ward.lots)
        if (lot.kind > Road && !lot.until) {
            ++r.buildings;
            if (lot.kind == House)
                r.homes += 4;
            if (lot.kind == Well)
                r.water += 8;
        }
    int meals = 0;
    for (int kind = Farm; kind <= Inn; kind++) {
        if (kind == Market) {
            // Bread supplements the basic grain ration. Keep enough fuel for winter.
            meals = min(ward.bread, r.families);
            ward.bread -= meals;
            int grain = min(stock[0], (r.families - meals + 1) / 2);
            stock[0] -= grain;
            r.fed = min(r.families, meals + grain * 2);
            int fuel = sky.degrees <= 1 ? 3 : 1;
            r.heat = min(stock[1], fuel) * 100 / fuel;
            stock[1] = max(0, stock[1] - fuel);
        }
        for (int j = 0; j < cells; j++) {
            auto& lot = ward.lots[j];
            if (lot.kind != kind || lot.until)
                continue;
            for (int team = 0; team < lot.staff; team++) {
                switch (kind) {
                case Farm:
                    if (stock[0] >= 100)
                        continue;
                    stock[0] = min(100, stock[0] + (sky.snow >= 43 ? 2 : 5));
                    break;
                case Timber:
                    if (stock[1] >= 100)
                        continue;
                    stock[1] = min(100, stock[1] + (p.terrain == "Леса" ? 6 : 4));
                    break;
                case Mine:
                    if (stock[2] >= 100)
                        continue;
                    stock[2] = min(100, stock[2] + (p.terrain == "Горы" ? 5 : 3));
                    break;
                case Mill:
                    if (stock[0] < 3 || ward.flour > 96)
                        continue;
                    stock[0] -= 3;
                    ward.flour += 4;
                    break;
                case Bakery:
                    if (ward.flour < 4 || stock[1] < 1 || ward.bread > 92)
                        continue;
                    ward.flour -= 4;
                    stock[1]--;
                    ward.bread += 8;
                    break;
                case Smith:
                    if (stock[2] < 3 || stock[1] < 2 || ward.tools > 98)
                        continue;
                    stock[2] -= 3;
                    stock[1] -= 2;
                    ward.tools += 2;
                    break;
                case Market:
                    if (isolated)
                        continue;
                    if (ward.bread >= 4)
                        ward.bread -= 4;
                    else if (ward.tools)
                        ward.tools--;
                    else
                        continue;
                    r.profit += 14;
                    break;
                case Hospital:
                    r.clinic = true;
                    break;
                case Inn:
                    if (ward.bread < 2 || isolated)
                        continue;
                    ward.bread -= 2;
                    r.profit += 5;
                    r.comfort += 12;
                    break;
                default:
                    continue;
                }
                r.batches[j]++;
            }
        }
    }
    r.comfort += min(100, r.water * 100 / r.families) / 5 +
                 min(100, r.homes * 100 / r.families) / 5 + r.heat / 5 + r.fed * 32 / r.families +
                 meals * 8 / r.families;
    if (!r.fed || !r.heat)
        r.comfort -= 28;
    r.comfort = clamp(r.comfort - max(0, p.rate - 12) * 4, 0, 100);
    r.rank = r.buildings >= 10 && ward.mood >= 75 ? 2 : r.buildings >= 5 && ward.mood >= 55 ? 1 : 0;
    if (!isolated)
        r.profit += r.rank * 4;
    if ((ward.mood * 2 + r.comfort) / 3 < 40)
        r.profit = 0;
    for (int k = 0; k < 3; k++)
        r.delta[k] = stock[k] - before[k];
    return r;
}
Report Campaign::inspectWard(const World& w, int i) const {
    auto ward = wards.at(i);
    auto stock = towns.at(i).stock;
    for (int k = 0; k < 3; k++)
        stock[k] = clamp(stock[k] + flow(w, i, k), 0, 100);
    auto report = produce(ward, stock, w.lands[i], climate(w, i),
                          line.place[i].lockdown > w.elapsed || civic[i].revolt);
    if (civic[i].revolt)
        report.profit = 0;
    return report;
}
void Campaign::runWard(World& w, int i) {
    auto& p = w.lands[i];
    auto& ward = wards[i];
    auto& t = towns[i];
    auto prev = t.stock;
    auto report = produce(ward, t.stock, p, climate(w, i),
                          line.place[i].lockdown > w.elapsed || civic[i].revolt);
    for (int k = 0; k < 3; k++)
        t.net[k] += t.stock[k] - prev[k];
    ward.surplus = civic[i].revolt ? 0 : report.profit;
    bool strike = ward.mood < 40;
    ward.mood = clamp((ward.mood * 2 + report.comfort) / 3, 0, 100);
    if (ward.mood >= 80 && report.rank > 0) {
        ward.unrest = 0;
        p.loyalty = min(100, p.loyalty + 1);
        p.pop = min(10000000, p.pop + report.rank * 15);
    } else if (ward.mood < 40) {
        p.loyalty = max(0, p.loyalty - 4);
        p.pop = max(500, p.pop - max(1, p.pop / 150));
        ward.surplus = 0;
        if (++ward.unrest == 3) {
            t.ruin = max(2, t.ruin);
            ward.unrest = 0;
            if (p.owner == player)
                note(w, t.name + " • волнения • квартал разорён");
        }
    } else
        ward.unrest = 0;
    if (p.owner == player && strike != (ward.mood < 40))
        note(w, t.name + (strike ? " • жители успокоились" : " • жители покидают квартал"));
}
void Campaign::governor(World& w, int i) {
    int side = w.lands[i].owner;
    if (side == player || civic[i].revolt)
        return;
    auto& ward = wards[i];
    array<int, Count> count{};
    for (auto& lot : ward.lots)
        if (lot.kind >= 0) {
            count[lot.kind]++;
            if (!lot.until && !lot.staff && plans[lot.kind].capacity &&
                busyCrews(ward) < crews(ward))
                lot.staff = 1;
        }
    bool capital = w.states[side].capital == i + 1;
    bool needFood = towns[i].stock[0] < 10 || civic[i].hunger >= 25;
    if (w.states[side].gold < (busy(side) ? 620 : 420) ||
        (!needFood && !capital && (w.month + i) % 4))
        return;
    vector<int> wants;
    if (needFood && count[Farm] < 3)
        wants.push_back(Farm);
    if (line.place[i].illness >= 0 && !count[Hospital])
        wants.push_back(Hospital);
    if (towns[i].stock[1] < 10 && !count[Timber])
        wants.push_back(Timber);
    if (busyCrews(ward) == crews(ward) && count[House] < 3)
        wants.push_back(House);
    for (auto kind : {Well, Timber, Mill, Bakery, Market, House, Smith, Hospital, Inn, Mine})
        if (!count[kind])
            wants.push_back(kind);
    if (wants.empty())
        return;
    // Keep an east-west spine with a row of buildings on either side.
    for (int col = 6; col >= 0; --col) {
        int road = 21 + col;
        if (!count[Road])
            return;
        if (ward.lots[road].kind == Empty) {
            develop(w, side, i, road, Road);
            return;
        }
        if (ward.lots[road].kind != Road)
            continue;
        for (int id : {road - 7, road + 7})
            if (ward.lots[id].kind == Empty) {
                for (int kind : wants)
                    if (develop(w, side, i, id, kind).empty())
                        return;
                return;
            }
    }
}
