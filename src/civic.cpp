#include "campaign.hpp"
#include <algorithm>
#include <cmath>
using namespace std;

static bool hasMarket(const borough::Ward& ward) {
    return any_of(ward.lots.begin(), ward.lots.end(), [](auto& lot) {
        return lot.kind == borough::Market && !lot.until && lot.staff > 0;
    });
}
bool Campaign::decree(World& w, int side, int i, Policy policy) {
    if (i < 0 || i >= 60 || side < 0 || side >= 6 || w.lands[i].owner != side)
        return false;
    auto& p = w.lands[i];
    auto& c = civic[i];
    auto& cash = w.states[side].gold;
    string msg;
    switch (policy) {
    case Bread:
        if (c.relief > w.elapsed || towns[i].stock[0] < 6)
            return false;
        towns[i].stock[0] -= 6;
        c.relief = w.elapsed + 28;
        c.hunger = max(0, c.hunger - 35);
        c.tension = max(0, c.tension - 16);
        p.loyalty = min(100, p.loyalty + 4);
        msg = "хлеб роздан семьям";
        break;
    case Watch:
        if (c.watch > w.elapsed || cash < 32)
            return false;
        cash -= 32;
        c.watch = w.elapsed + 42;
        c.crime = max(0, c.crime - 18);
        msg = "нанят дозор";
        break;
    case Amnesty:
        if (!c.revolt || cash < 85)
            return false;
        cash -= 85;
        c.revolt = 0;
        c.tension = 19;
        c.crime /= 2;
        p.loyalty = max(p.loyalty, 42);
        p.rate = min(9, p.rate);
        msg = "совет принял амнистию и снижение подати";
        break;
    default:
        return false;
    }
    if (side == player)
        note(w, towns[i].name + " • " + msg);
    refresh(w);
    return true;
}

// One independent merchant per realm. Reserve stock now and deliver after travel.
// Cross-border traffic stops at war or quarantine. A full store returns the excess.
void Campaign::dispatch(World& w) {
    bool reserved[60]{};
    for (auto& c : freight)
        reserved[c.to] = true;
    for (int a = 0; a < 6; a++) {
        if (any_of(freight.begin(), freight.end(),
                   [&](auto& c) { return w.lands[c.from].owner == a; }))
            continue;
        int best = 0;
        Freight pick{};
        for (int i = 0; i < 60; i++) {
            if (w.lands[i].owner != a || line.place[i].lockdown > w.elapsed || civic[i].revolt)
                continue;
            bool market = hasMarket(wards[i]);
            for (int j = 0; j < 60; j++) {
                if (i == j || !near[i + 1][j + 1] || reserved[j] ||
                    line.place[j].lockdown > w.elapsed || civic[j].revolt)
                    continue;
                int b = w.lands[j].owner;
                if (closed(w, a, b) ||
                    (a != b && (link(a, b).conflict || (war && ((a == player && b == enemy) ||
                                                                (b == player && a == enemy))))))
                    continue;
                for (int k = 0; k < 3; k++) {
                    int supply = towns[i].stock[k], need = towns[j].stock[k], gap = supply - need;
                    if (supply < (k ? 12 : 18) || gap < 8)
                        continue;
                    int priority = gap + 3 * (price(w, j, k) - price(w, i, k)) +
                                   (k ? 0 : civic[j].hunger + (need < 9 ? 24 : 0)) +
                                   (market ? 6 : 0) - civic[j].crime / 2 - travelDays(w, j + 1);
                    if (priority <= best)
                        continue;
                    int days = travelDays(w, j + 1);
                    best = priority;
                    pick = {i, j, k, min(market ? 8 : 5, gap / 2), days, days};
                }
            }
        }
        if (best > 0) {
            reserved[pick.to] = true;
            towns[pick.from].stock[pick.good] -= pick.units;
            freight.push_back(pick);
        }
    }
}

void Campaign::civicDay(World& w) {
    for (auto& c : freight) {
        if (--c.left)
            continue;
        int a = w.lands[c.from].owner, b = w.lands[c.to].owner;
        bool blocked =
            closed(w, a, b) || civic[c.to].revolt || line.place[c.to].lockdown > w.elapsed ||
            (a != b && (link(a, b).conflict ||
                        (war && ((a == player && b == enemy) || (b == player && a == enemy)))));
        int& stock = towns[c.to].stock[c.good];
        int delivered = blocked ? 0 : min(c.units, 100 - stock);
        int theft = delivered * civic[c.to].crime / 200;
        stock += delivered - theft;
        int& home = towns[c.from].stock[c.good];
        home = min(100, home + c.units - delivered);
        if (delivered && hasMarket(wards[c.to]))
            w.states[b].gold += delivered - theft;
        if (theft && b == player)
            note(w, towns[c.to].name + " • налёт на обоз, потеряно " + to_string(theft));
    }
    erase_if(freight, [](auto& c) { return !c.left; });
    if (w.elapsed % 7)
        return;
    for (int i = 0; i < 60; i++) {
        auto& p = w.lands[i];
        auto& c = civic[i];
        auto& t = towns[i];
        auto& ward = wards[i];
        int a = p.owner;
        auto log = [&](string text) {
            if (a == player)
                note(w, t.name + " • " + text);
        };
        auto state = inspectWard(w, i);
        if (c.rank != state.rank) {
            c.rank = state.rank;
            log(c.rank == 2   ? "получен статус города"
                : c.rank == 1 ? "теперь посад"
                              : "снова деревня");
        }
        if (a != player) {
            // Each governor pays for the same orders as the player, with a wartime reserve.
            int reserve = busy(a) ? 155 : 70;
            if (c.revolt && w.states[a].gold >= 85)
                decree(w, a, i, Amnesty);
            else if ((c.hunger >= 30 || c.tension >= 55) && t.stock[0] >= 9)
                decree(w, a, i, Bread);
            if (c.crime >= 37 && w.states[a].gold >= reserve + 32)
                decree(w, a, i, Watch);
            if (c.tension >= 48 || p.loyalty < 32)
                w.set_rate(a, i + 1, 8);
            else if (p.loyalty > 72 && c.crime < 18 && p.rate < 11)
                w.set_rate(a, i + 1, 11);
        }
        bool guard =
            c.watch > w.elapsed || (!moving(a) && ops.army[a].pos == p.id && troops[a] >= 20) ||
            (a == player && second.pos == p.id && !marchingSecond() && fieldSize(a, true) >= 20);
        bool hungry = c.hunger >= 50;
        int food = t.stock[0] * 2 + ward.bread;
        c.hunger = clamp(c.hunger + (c.relief > w.elapsed    ? -22
                                     : food == 0             ? 21
                                     : food < state.families ? 9
                                                             : -13),
                         0, 100);
        if (hungry != (c.hunger >= 50))
            log(hungry ? "голод отступил" : "голод • нужна помощь");
        if (c.hunger >= 50) {
            p.pop = max(500, p.pop - p.pop / 250);
            p.loyalty = max(0, p.loyalty - 2);
        }
        int risk = c.hunger / 10 + (t.ruin ? 5 : 0) + (p.loyalty < 35 ? 4 : 0) +
                   max(0, p.rate - 14) + (ward.mood < 40 ? 4 : 0);
        c.crime = clamp(c.crime + risk - 3 - (guard ? 12 : 0), 0, 100);
        c.tension = clamp(
            c.tension + risk + c.crime / 9 - 6 - (guard ? 8 : 0) - (p.rate <= 8 ? 4 : 0), 0, 100);
        if (!c.revolt && c.tension >= 85) {
            c.revolt = 1;
            log("восстание • сбор податей остановлен");
        } else if (c.revolt) {
            if (c.tension <= 35) {
                c.revolt = 0;
                log("восстание прекращено");
            } else {
                c.revolt = min(100, c.revolt + 1);
                if (c.revolt % 3 == 0 || c.revolt == 100 && (w.elapsed / 7) % 3 == 0) {
                    t.ruin = max(2, t.ruin);
                    p.pop = max(500, p.pop - p.pop / 100);
                    log("мятежники разграбили склады");
                    t.stock[1] = max(0, t.stock[1] - 5);
                }
            }
        }
    }
    dispatch(w);
    refresh(w);
}

street::Scene Campaign::streetView(const World& w, int i, double hour) const {
    auto& c = civic[i];
    street::Scene s;
    s.hour = hour;
    s.rank = inspectWard(w, i).rank;
    s.stalls = 1 + s.rank + int(hasMarket(wards[i]));
    s.watch = c.watch > w.elapsed ? 2 : 0;
    s.revolt = c.revolt > 0;
    s.shortage = c.hunger >= 50;
    for (auto& f : freight)
        if (f.to == i || f.from == i)
            s.cargo = f.good;
    for (auto& col : ops.columns)
        if (col.kind == 2 &&
            (col.from == i + 1 || (!col.route.empty() && col.route.front() == i + 1)))
            s.cargo = col.type;
    return s;
}
namespace street {
double daylight(double hour) {
    double t = clamp((min(hour - 5., 21. - hour)) / 2.5, 0., 1.);
    return t * t * (3 - 2 * t);
}
bool marketOpen(double hour) {
    return hour >= 7 && hour < 19;
}

// Routes follow the two main streets. A household has the same shift every day.
vector<Citizen> residents(const Scene& s, int seed) {
    vector<Citizen> people;
    int count = 14 + 6 * s.rank + 2 * s.stalls;
    people.reserve(count + 6);
    for (int i = 0; i < count; i++) {
        Job job = i < s.stalls ? Vendor : i % 4 == 0 ? Smith : i % 3 ? Grower : Porter;
        double lane = ((seed + i * 17) % 9 - 4) * .23;
        if (s.cargo >= 0 || s.hour < 9 || s.hour >= 16)
            lane = (i % 2 ? 1. : -1.) * (1.04 + .13 * (i % 4));
        double delay = ((i * 43 + seed) % 29) / 20.;
        double time = s.hour - delay;
        if (time < 5 || time >= 20)
            continue;
        double home = i % 2 ? -14. : -8., work = job == Smith    ? 13.
                                                 : job == Grower ? -15.
                                                 : job == Porter ? 17.
                                                                 : (i % 2 ? 3.7 : -3.7);
        double x = home, z = 4.1;
        bool walk = true;
        if (time < 6)
            z = 4.1 - (time - 5) * (4.1 - lane);
        else if (time < 8) {
            x = lerp(home, work, (time - 6) / 2);
            z = lane;
        } else if (time < 17) {
            double progress = clamp(min(time - 8., 17. - time), 0., 1.);
            double target = (i % 2 ? 1. : -1.) * (1.5 + (i % 7) * .79);
            if (job == Vendor) {
                x = work;
                z = lerp(lane, i < 2 ? -2.94 : 3.98, progress);
                walk = false;
            } else {
                double lunch = clamp(min((time - 10.) * .7, (15. - time) * .7), 0., 1.);
                double spot = work + ((i * 7) % 11 - 5) * .51;
                x = lerp(lerp(work, spot, progress), target, lunch) + .17 * sin(time * 3 + i);
                z = lane;
                walk = lunch > 0 && lunch < 1;
            }
        } else if (time < 19) {
            x = lerp(work, home, (time - 17) / 2);
            z = lane;
        } else
            z = lane + (4.1 - lane) * (time - 19);
        people.push_back({x, z, job, walk});
    }
    for (int i = 0; i < 2 + s.watch; i++)
        people.push_back(
            {i % 2 ? 1.14 : -1.14, 12 * sin(s.hour * 3.14159265359 / 3 + i * 1.6), Guard, true});
    return people;
}
} // namespace street
