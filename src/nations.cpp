#include "campaign.hpp"
#include <json.hpp>
#include <algorithm>
#include <numeric>
#include <fstream>
#include <stdexcept>
using namespace std;
namespace diet {
const vector<Law>& code() {
    static const auto data = [] {
        vector<Law> v;
        auto file = nlohmann::json::parse(ifstream("data/laws.json"));
        for (auto& d : file) {
            Law law{d.at("name").get<Label>(),
                    d.at("revenue"),
                    d.at("liberty"),
                    d.at("knowledge"),
                    d.at("order"),
                    d.at("arms"),
                    d.at("bloc")};
            if (law.bloc < 0 || law.bloc > 6)
                throw runtime_error("law bloc");
            for (auto n : {law.revenue, law.liberty, law.knowledge, law.order, law.arms})
                if (n < -15 || n > 15)
                    throw runtime_error("law effect");
            v.push_back(law);
        }
        if (v.size() != 60)
            throw runtime_error("laws.json size");
        return v;
    }();
    return data;
}
static constexpr int powers[] = {45, 85, 40, 52, 36, 64, 18, 74};
static constexpr int baseVotes[] = {51, 38, 56, 60, 55, 47, 63, 45};
static int pct(int x) {
    return clamp(x, 0, 100);
}
array<int, 5> effects(const Realm& r) {
    array<int, 5> e{};
    for (int i = 0; i < 10; i++) {
        auto& l = code()[6 * i + r.laws[i]];
        e[0] += l.revenue;
        e[1] += l.liberty;
        e[2] += l.knowledge;
        e[3] += l.order;
        e[4] += l.arms;
    }
    return e;
}
int majority(const Realm& r, int id) {
    return (id >= 60 || id / 6 >= 8) ? 67 : baseVotes[r.form];
}
// Marginal support relative to current policy. Delegates vote as separate groups.
int benefit(const Realm& r, int id, int bloc) {
    static constexpr int ideal[][10] = {
        {1, 2, 2, 1, 1, 0, 0, 0, 1, 2}, {2, 1, 3, 5, 3, 3, 4, 4, 3, 4},
        {1, 1, 0, 2, 1, 2, 1, 2, 3, 1}, {5, 5, 2, 1, 2, 1, 1, 3, 5, 3},
        {2, 1, 5, 4, 5, 4, 5, 5, 3, 5}, {2, 2, 1, 1, 1, 1, 1, 1, 0, 1},
        {0, 0, 4, 3, 4, 5, 5, 4, 2, 5}};
    if (id >= 60) {
        int goal = ideal[bloc][8] * 18;
        return (abs(r.center - goal) - abs(powers[id - 60] - goal)) / 3;
    }
    int cat = id / 6, target = ideal[bloc][cat];
    return (abs(r.laws[cat] - target) - abs(id % 6 - target)) * (code()[id].bloc == bloc ? 10 : 6);
}
int votes(const Realm& r, int id, int bloc) {
    int p = pct(r.trust[bloc] + benefit(r, id, bloc) + (r.mandate - 50) / 5 +
                (r.pending == id ? r.backing : 0));
    if (r.form == 5 && bloc == 2)
        p = pct(p + 10);
    return (p * r.seats[bloc] + 50) / 100;
}
bool Politics::bound(int a, int b) const {
    for (auto& t : pacts)
        if (t.kind >= Defence && ((t.a == a && t.b == b) || (t.a == b && t.b == a)))
            return true;
    return false;
}
int Politics::support(int side) const {
    int n = 0;
    for (auto& p : pacts)
        if (p.kind != Trade && (p.a == side || p.b == side))
            n += p.kind == Union ? 26 : 14;
    if (realm[side].against >= 0)
        for (auto& r : realm)
            if (r.against == realm[side].against)
                n += 6;
    return min(n, 60);
}
bool Politics::valid() const {
    if (months < 0 || months > 1000000 || founder < -1 || founder > 5 || flag < 0 || flag > 7 ||
        pattern < 0 || pattern > 3 || name.size() > 48)
        return false;
    for (int n : {approved, failed, coups, revolutions, civil, leagues, deals, dynasties, visits,
                  independence})
        if (n < 0 || n > 100000000)
            return false;
    for (int k = 0; k < int(kin.size()); k++) {
        auto& f = kin[k];
        if (f.country < 6 || f.country >= 15 || f.name < 0 || f.name >= 12 || f.parent >= k ||
            f.parent < -1 || f.partner < -1 || f.partner >= int(kin.size()) || f.born < 0 ||
            f.born > 1000000 || f.talent < 0 || f.talent > 9)
            return false;
        if (f.partner >= 0 && kin[f.partner].partner != k)
            return false;
    }
    for (int i = 0; i < 9; i++)
        for (int k : {head[i], heir[i]})
            if (k < 0 || k >= int(kin.size()) || kin[k].country != i + 6)
                return false;
    for (auto& d : district) {
        if (d.identity < -1 || d.identity > 15 || d.integration != pct(d.integration) ||
            d.jobless != pct(d.jobless) || d.school != pct(d.school))
            return false;
        for (int n : d.people)
            if (n < 0 || n > 10000000)
                return false;
    }
    for (int i = 0; i < 16; i++) {
        auto& r = realm[i];
        if (r.form < 0 || r.form > 7 || r.pending < -1 || r.pending > 67 || r.capital < -1 ||
            r.capital >= 240 || r.population < 0 || r.population > 605000000 ||
            r.history.size() > 36 || r.status < 0 || r.status > 5 || r.age < 0 || r.age > 500 ||
            r.generation < 0 || r.generation > 1000000)
            return false;
        for (auto n : {r.against, r.spouse, r.patron})
            if (n < -1 || n >= 16 || n == i)
                return false;
        for (auto n : {r.center, r.stability, r.mandate, r.school, r.unemployed, r.crime,
                       r.venality, r.pressure, r.backing, r.ayes})
            if (n != pct(n))
                return false;
        for (auto n :
             {r.appeals, r.visits, r.treasury, r.levy, r.due, r.cool, r.calm, r.chief, r.successor})
            if (n < 0 || n > 1000000000)
                return false;
        for (int n : r.laws)
            if (n < 0 || n > 5)
                return false;
        for (int n : r.trust)
            if (pct(n) != n)
                return false;
        for (int n : r.seats)
            if (pct(n) != n)
                return false;
        if (accumulate(r.seats.begin(), r.seats.end(), 0) != 100)
            return false;
        for (auto y : r.history)
            if (y.pop < 0 || y.cash < 0 || y.stability != pct(y.stability))
                return false;
    }
    for (auto p : pacts)
        if (p.a < 0 || p.b < 0 || p.a >= 16 || p.b >= 16 || p.a == p.b || p.kind < 1 ||
            p.kind > 5 || p.end < 0)
            return false;
    return true;
}
} // namespace diet
using namespace diet;
int Campaign::sovereign(const World& w, int i) const {
    if (i < 0 || i >= 240)
        return -1;
    if (i < 60)
        return w.lands[i].owner;
    if (i < 120) {
        int id = ocean.islands[i - 60].owner;
        return id < 6 ? id : id + 6;
    }
    auto a = atlas.coast[i - 120].master;
    return council.founder >= 0 && i == council.realm[15].capital && a == council.founder ? 15 : a;
}
int Campaign::inhabitants(const World& w, int i) const {
    return i < 60    ? w.lands[i].pop
           : i < 120 ? ocean.islands[i - 60].population
                     : atlas.coast[i - 120].people;
}
string Campaign::nationName(const World& w, int a) const {
    if (a < 0 || a > 15)
        return "—";
    return a < 6    ? w.states[a].name
           : a < 12 ? nations18.at(a - 6)
           : a < 15 ? kingdoms.at(a - 12)
                    : council.name;
}
static Seven groups(int pop, const diet::District& d, const Realm& r) {
    int educated = d.school / 10;
    Seven pc{
        0, 10 + educated, 6 + r.laws[3], 7 + educated, 4 + r.laws[1], 7 - r.laws[2], 6 - r.laws[5]};
    Seven out{pop};
    for (int i = 1; i < 7; i++) {
        out[i] = pop * pc[i] / 100;
        out[0] -= out[i];
    }
    return out;
}
void Campaign::census(const World& w) {
    council = {};
    code();
    for (int i = 0; i < 9; i++) {
        auto& h = oathbook.houses[i];
        int n = council.kin.size();
        council.head[i] = n;
        council.heir[i] = n + 2;
        council.kin.push_back({6 + i, h.elder, w.year - h.age, -1, n + 1, -1, int((key + i) % 10)});
        council.kin.push_back(
            {6 + i, (h.elder + 2) % 12, w.year - max(20, h.age - 2), -1, n, -1, 5});
        council.kin.push_back(
            {6 + i, h.heir, w.year - h.youth, n, -1, -1, int((key + i * 7) % 10)});
    }
    for (int i = 0; i < 16; i++) {
        auto& r = council.realm[i];
        r.form = array{0, 6, 2, 4, 5, 3, 7, 0, 3, 6, 1, 2, 4, 6, 2, 3}[i];
        r.center = powers[r.form];
        r.chief = i * 2;
        r.successor = i * 2 + 1;
        if (i < 6) {
            r.capital = w.states[i].capital - 1;
            r.treasury = int(min(w.states[i].gold, 999999999LL));
        }
    }
    for (int i = 0; i < 240; i++) {
        int a = sovereign(w, i);
        if (a < 0)
            continue;
        auto& r = council.realm[a];
        auto& d = council.district[i];
        if (r.capital < 0)
            r.capital = i;
        d.identity = a;
        d.integration = 90;
        d.school = 15 + (i * 11 + a) % 27;
        int n = inhabitants(w, i);
        d.people = groups(n, d, r);
        r.population += n;
    }
}
bool Campaign::introduce(World& w, int a, int bill) {
    if (a < 0 || a >= 16 || bill < 0 || bill >= 68)
        return false;
    auto& r = council.realm[a];
    if (r.capital < 0 || r.mandate < 10 || r.pending >= 0 || r.cool > council.months)
        return false;
    if (bill < 60 ? r.laws[bill / 6] == bill % 6 : r.form == bill - 60)
        return false;
    if (bill == 67 && r.population < 50000)
        return false;
    r.pending = bill;
    r.due = council.months + (bill >= 60 ? 4 : 2);
    r.backing = 0;
    r.mandate -= 10;
    r.result = 0;
    return true;
}
bool Campaign::lobby(World& w, int a) {
    if (a < 0 || a >= 6)
        return false;
    auto& r = council.realm[a];
    if (r.pending < 0 || r.backing >= 24 || w.states[a].gold < 35)
        return false;
    w.states[a].gold -= 35;
    r.backing = min(24, r.backing + 8);
    r.venality = pct(r.venality + 3);
    return true;
}
static void transferGold(Campaign& g, World& w, int a, int amount) {
    auto& r = g.council.realm[a];
    if (a < 6) {
        auto& f = w.states[a];
        f.gold = clamp(f.gold + amount, 0LL, 999999999LL);
        r.treasury = int(f.gold);
    } else if (a >= 12 && a < 15) {
        auto& cash = g.ocean.fleets[a - 6].purse;
        cash = clamp(cash + amount, 0LL, 99999999LL);
        r.treasury = int(cash);
    } else
        r.treasury = clamp(r.treasury + amount, 0, 99999999);
}
int Campaign::acceptance(const World& w, int a, int b, int kind) const {
    if (a < 0 || a >= 16 || b < 0 || b >= 16 || a == b || kind < 1 || kind > 5)
        return -100;
    auto& x = council.realm[a];
    auto& y = council.realm[b];
    if (x.capital < 0 || y.capital < 0 || x.treasury < 25)
        return -100;
    for (auto t : council.pacts)
        if ((t.a == a && t.b == b) || (t.b == a && t.a == b))
            return -100;
    int relation = 0;
    if (a < 6 && b < 6) {
        auto& l = ties[min(a, b) * 6 + max(a, b)];
        if (l.conflict || (war && ((player == a && enemy == b) || (player == b && enemy == a))))
            return -100;
        relation = l.opinion / 2;
    }
    if (a < 6 && b >= 6 && b < 12)
        relation = atlas.nation[a].favor[b - 6] / 3;
    if (kind >= Vassal && (x.patron >= 0 || y.patron >= 0 || x.spouse >= 0 || y.spouse >= 0))
        return -100;
    if (kind >= Vassal)
        for (auto& p : council.pacts)
            if (p.kind >= Vassal && p.a == b)
                return -100;
    if (kind == Union && (x.form == 4 || y.form == 4 || x.form == 5 || y.form == 5))
        return -100;
    int score = relation + x.mandate / 3 + (x.form == y.form ? 9 : 0) +
                (x.against >= 0 && x.against == y.against ? 16 : 0);
    int lead = clamp((x.levy - y.levy) / 8, -30, 30) +
               clamp(int((x.population - y.population) / 5000), -16, 16);
    return clamp(score + (kind == Trade     ? 10
                          : kind == Defence ? -12
                          : kind == Union
                              ? -29
                              : lead + max(0, 55 - y.stability) - (kind == Vassal ? 48 : 32)),
                 -99, 99);
}
bool Campaign::negotiate(World& w, int a, int b, int kind) {
    if (acceptance(w, a, b, kind) < 0 || (a < 6 && w.states[a].gold < 25))
        return false;
    auto& x = council.realm[a];
    auto& y = council.realm[b];
    transferGold(*this, w, a, -25);
    council.pacts.push_back({a, b, kind, council.months + (kind >= 3 ? 120 : 36)});
    council.deals++;
    if (kind >= Vassal) {
        y.patron = a;
        y.status = kind;
    }
    if (kind == Union) {
        x.spouse = b;
        y.spouse = a;
    }
    if (a < 6 && b < 6) {
        auto& r = link(a, b);
        r.opinion = min(100, r.opinion + 12);
        if (kind == Trade)
            exchangeHouse.treaties[a * 6 + b] = exchangeHouse.treaties[b * 6 + a] =
                w.elapsed + 1080;
        else
            r.pact = max(r.pact, w.elapsed + 1080);
    }
    if (a < 6 && b >= 6 && b < 12)
        atlas.nation[a].favor[b - 6] = min(100, atlas.nation[a].favor[b - 6] + 12);
    return true;
}
bool Campaign::charterState(World& w, int id, int color, int pattern, const string& name) {
    if (id < 120 || id >= 240 || color < 0 || color > 7 || pattern < 0 || pattern > 3 ||
        name.empty() || name.size() > 48 || council.founder != -1 || w.states[player].gold < 100 ||
        atlas.coast[id - 120].master != player)
        return false;
    w.states[player].gold -= 100;
    council.founder = player;
    council.name = name;
    council.flag = color;
    council.pattern = pattern;
    auto& r = council.realm[15];
    r.capital = id;
    r.treasury = 100;
    r.population = inhabitants(w, id);
    r.patron = player;
    r.status = Protectorate;
    council.pacts.push_back({player, 15, Protectorate, council.months + 120});
    council.deals++;
    note(w, "Новая хартия • " + name);
    return true;
}
bool Campaign::audience(World& w, int room, int choice) {
    auto& r = council.realm[player];
    if (room < 0 || room >= 7 || choice < 0 || choice > 1 || r.visits > council.months ||
        road.captive || road.fallen || road.mode != quest::Map || b.land ||
        atlas.nation[player].aboard || w.states[player].gold < (choice ? 0 : 24))
        return false;
    if (!choice)
        transferGold(*this, w, player, -24);
    r.visits = council.months + 2;
    council.visits++;
    int k = array{4, 5, 1, 4, 6, 3, 0}[room];
    r.trust[k] = pct(r.trust[k] + (choice ? -6 : 7));
    r.mandate = pct(r.mandate + (choice ? 7 : 3));
    switch (room) {
    case 0:
        r.backing = r.pending < 0 ? 0 : min(26, r.backing + (choice ? 5 : 12));
        break;
    case 1:
        r.appeals++;
        r.venality = pct(r.venality - (choice ? 2 : 10));
        r.crime = max(0, r.crime - 6);
        break;
    case 2:
        for (int a = 0; a < 6; a++)
            if (a != player) {
                auto& l = link(player, a);
                l.opinion = pct((l.opinion + 100) / 2 + (choice ? 1 : 4)) * 2 - 100;
            }
        break;
    case 3:
        for (int i = 0; i < 240; i++)
            if (sovereign(w, i) == player)
                council.district[i].school = pct(council.district[i].school + (choice ? 1 : 4));
        break;
    case 4:
        for (auto& p : w.lands)
            if (p.owner == player)
                p.loyalty = pct(p.loyalty + (choice ? 1 : 5));
        break;
    case 5:
        r.crime = max(0, r.crime - (choice ? 5 : 12));
        r.pressure = max(0, r.pressure - 10);
        break;
    case 6:
        r.stability = pct(r.stability + (choice ? 4 : 9));
        r.pressure = max(0, r.pressure - 14);
        break;
    }
    road.rep = pct(road.rep + (choice ? 1 : 3));
    road.learn(quest::Command, 7);
    return true;
}
void Campaign::upheaval(World& w, int a, int kind) {
    if (a < 0 || a >= 16 || kind < 0 || kind > 2)
        return;
    auto& r = council.realm[a];
    if (r.capital < 0)
        return;
    int rival = -1;
    if (a < 6)
        for (int i = 0; i < int(court.size()); i++)
            if (living(i) && court[i].realm == a && line.throne[a] != i && age(w, i) >= 18 &&
                (rival < 0 || bloodline.people[i].claim > bloodline.people[rival].claim))
                rival = i;
    if (kind == 2 && a < 6 && (rival < 0 || !challenge(w, a, rival)))
        kind = 0;
    if (kind == 1 && a < 6 && rival < 0)
        kind = 0;
    if (kind == 0) {
        r.form = r.form == 4 ? 3 : 4;
        r.center = powers[r.form];
        r.laws[6] = 5;
        r.laws[0] = 1;
        r.laws[9] = 5;
        council.revolutions++;
    } else if (kind == 1) {
        if (a < 6)
            enthrone(w, a, rival);
        else if (a < 15) {
            auto& h = oathbook.houses[a - 6];
            swap(h.elder, h.heir);
            h.age = max(18, h.youth);
            h.youth = 0;
            h.generation++;
        } else {
            r.chief = r.successor;
            r.successor = (r.chief + 3) % 12;
            r.generation++;
        }
        r.form = 1;
        r.center = 85;
        council.coups++;
    } else {
        council.civil++;
        if (a >= 6) {
            transferGold(*this, w, a, -r.treasury / 3);
            if (a < 12)
                domain.armies[a].men /= 2;
            else if (a < 15)
                oathbook.houses[a - 6].levy /= 2;
            else
                r.levy /= 2;
        }
    }
    r.stability = 48;
    r.pressure = 0;
    r.calm = council.months + 60;
    r.mandate = 40;
    r.pending = -1;
    r.backing = 0;
    r.trust.fill(47);
    note(w, nationName(w, a) +
                array<string, 3>{" • революция", " • переворот", " • гражданская война"}[kind]);
}
namespace {
void allocate(Realm& r, const array<long long, 7>& totals) {
    // Estate shares and constitutional privileges yield exactly 100 parliamentary seats.
    const int map[]{6, 4, 1, 5, 3, 2, 0};
    Seven weight{7, 7, 7, 7, 7, 7, 7};
    for (int j = 0; j < 7; j++)
        weight[map[j]] += int(totals[j] * 68 / max(1LL, r.population));
    weight[array{0, 3, 0, 4, 1, 2, 5, 3}[r.form]] += 18;
    weight[0] += r.center / 8;
    int sum = accumulate(weight.begin(), weight.end(), 0), left = 100;
    for (int k = 0; k < 7; k++) {
        r.seats[k] = weight[k] * 100 / sum;
        left -= r.seats[k];
        weight[k] = weight[k] * 100 % sum;
    }
    while (left--) {
        int k = max_element(weight.begin(), weight.end()) - weight.begin();
        r.seats[k]++;
        weight[k] = -1;
    }
}
void decide(Campaign& g, World& w, int a) {
    auto& c = g.council;
    auto& r = c.realm[a];
    int id = r.pending;
    if (id < 0 || r.due > c.months)
        return;
    int n = 0;
    for (int k = 0; k < 7; k++)
        n += votes(r, id, k);
    r.ayes = n;
    r.result = n >= majority(r, id) ? 1 : -1;
    if (r.result > 0) {
        for (int k = 0; k < 7; k++)
            r.trust[k] = pct(r.trust[k] + benefit(r, id, k) / 2);
        if (id >= 60)
            r.form = id - 60;
        else
            r.laws[id / 6] = id % 6;
        r.center = pct(powers[r.form] + (r.laws[8] - 2) * 7);
        c.approved++;
        r.mandate = pct(r.mandate + 4);
    } else {
        r.stability = pct(r.stability - 4);
        r.mandate = pct(r.mandate - 6);
        c.failed++;
    }
    if (a == g.player)
        g.note(w, string(r.result > 0 ? "Сейм одобрил • " : "Сейм отклонил • ") +
                      (id >= 60 ? "Новая конституция" : code()[id].name[0]) + " • " + to_string(n) +
                      "/100");
    r.pending = -1;
    r.cool = c.months + 2;
    r.backing = 0;
}
void govern(Campaign& g, World& w, int a) {
    auto& c = g.council;
    auto& r = c.realm[a];
    if (r.pending >= 0 || r.cool > c.months || r.mandate < 14)
        return;
    int best = -1, value = 0;
    bool threatened = r.against >= 0 || r.stability < 50;
    for (int id = 0; id < 60; id++) {
        int cat = id / 6;
        if (r.laws[cat] == id % 6)
            continue;
        int yes = 0;
        for (int k = 0; k < 7; k++)
            yes += votes(r, id, k);
        if (yes < majority(r, id) - 4)
            continue;
        auto score = [&](const Law& l) {
            return l.revenue * (r.treasury < 200 ? 5 : 1) + l.liberty * (r.pressure > 30 ? 4 : 1) +
                   l.knowledge * (r.school < 44 ? 3 : 1) + l.order * (r.crime > 20 ? 4 : 1) +
                   l.arms * (threatened ? 3 : 1);
        };
        int gain = score(code()[id]) - score(code()[cat * 6 + r.laws[cat]]) + (yes - 55) / 6;
        if (gain > value) {
            best = id;
            value = gain;
        }
    }
    if (r.stability < 46 && r.form != 3 && r.mandate > 60)
        best = 63;
    if (best >= 0)
        g.introduce(w, a, best);
}
} // namespace
// Keep the original expedition and island houses as a view of the same family.
static void succession(Campaign& g, const World& w, int i) {
    auto& c = g.council;
    auto& r = c.realm[i + 6];
    auto& h = g.oathbook.houses[i];
    auto& kin = c.kin;
    int& head = c.head[i];
    int& heir = c.heir[i];
    if (h.generation > r.generation) {
        int best = heir;
        if (r.laws[9] >= 4 || r.form == 2 || r.form == 4)
            for (int k = 0; k < int(kin.size()); k++)
                if (kin[k].parent == head && kin[k].died < 0 && w.year - kin[k].born >= 18 &&
                    kin[k].talent > kin[best].talent)
                    best = k;
        kin[head].died = w.year;
        head = best;
        h.elder = kin[head].name;
        h.age = clamp(w.year - kin[head].born, 18, 75);
        int spouse = kin.size();
        kin[head].partner = spouse;
        kin.push_back({i + 6, (h.elder + 7) % 12, w.year - 25, -1, head, -1, 4});
        heir = kin.size();
        kin.push_back({i + 6, h.heir, w.year, head, -1, -1, int((g.key + w.year + i) % 10)});
        h.youth = 0;
        r.mandate = pct(r.mandate + kin[head].talent - 4);
    }
    if (w.month != 1)
        return;
    for (auto& f : kin)
        if (f.country == i + 6 && f.died < 0 && w.year - f.born > 74 && &f != &kin[head] &&
            &f != &kin[heir])
            f.died = w.year;
    if ((h.youth == 3 || h.youth == 7) && h.age >= 21 && h.age < 53)
        kin.push_back({i + 6, (h.heir + h.youth) % 12, w.year, head, -1, -1,
                       int((g.key + w.year * 7 + i) % 10)});
}
void Campaign::parliament(World& w) {
    auto& c = council;
    int m = ++c.months;
    array<array<long long, 7>, 16> totals{};
    array<int, 16> count{}, schools{}, jobless{}, foreign{}, crime{}, first{}, last{};
    first.fill(-1);
    last.fill(-1);
    array<array<int, 5>, 16> eff;
    for (int a = 0; a < 16; a++) {
        auto& r = c.realm[a];
        eff[a] = effects(r);
        r.population = 0;
        r.births = r.deaths = r.moved = r.mobility = 0;
        if (a < 6)
            r.capital = w.states[a].capital - 1;
        if (a >= 6 && a < 15)
            r.capital = -1;
    }
    if (c.founder >= 0 && sovereign(w, c.realm[15].capital) != 15) {
        c.realm[15].capital = -1;
        c.founder = -1;
    }
    auto pop = [&](int i) -> int& {
        if (i < 60)
            return w.lands[i].pop;
        if (i < 120)
            return ocean.islands[i - 60].population;
        return atlas.coast[i - 120].people;
    };
    auto cap = [](int i) { return i < 60 ? 10000000 : i < 120 ? 1200 : 5000; };
    // Migration is a transfer between provinces. Complete transfers before counting residents.
    for (int i = 0; i < 240; i++) {
        int a = sovereign(w, i);
        if (a < 0 || !pop(i))
            continue;
        auto& d = c.district[i];
        auto& r = c.realm[a];
        if (d.identity < 0) {
            d.identity = a;
            d.integration = 55;
        }
        if (d.identity != a && d.integration >= 90) {
            d.integration = 15;
        }
        if (d.identity != a && m % 3 == 0) {
            d.integration += 1 + (r.laws[2] >= 3) + (r.laws[6] >= 4);
            if (d.integration >= 90) {
                d.identity = a;
                d.integration = 90;
            }
        }
        if (d.identity == a)
            d.integration = min(100, d.integration + 1);
        if (m % 6 == 0) {
            int target =
                clamp(22 + r.laws[4] * 6 + eff[a][2] + (i < 60 ? civic[i].rank * 3 : 0), 8, 97);
            d.school += (target > d.school) - (target < d.school);
        }
        d.jobless = clamp(15 + pop(i) / (i < 60 ? 3200 : 350) - d.school / 6 - r.laws[3] +
                              (i < 60 ? civic[i].hunger / 10 : 0),
                          1, 55);
        if (first[a] < 0 || d.jobless > c.district[first[a]].jobless)
            first[a] = i;
        if (last[a] < 0 || d.jobless < c.district[last[a]].jobless)
            last[a] = i;
        // Underlying world growth, epidemics and war remain independent flows.
        int base = pop(i), salt = (m * 31 + i * 167 + int(key % 997)) % 10000;
        int b = int((1LL * base * (18 + r.laws[5]) + salt) / 10000);
        int death = int((1LL * base *
                             (14 + d.jobless / 2 + (i < 60 ? civic[i].hunger / 6 : 0) +
                              (r.stability < 40 ? 5 : 0)) +
                         9999 - salt) /
                        10000);
        int next = clamp(base + b - death, min(base, i < 60 ? 500 : 1), cap(i));
        r.births += min(b, next - base + death);
        r.deaths += min(death, base + b - next);
        pop(i) = next;
    }
    for (int a = 0; a < 16; a++) {
        int from = first[a], to = last[a];
        if (from < 0 || from == to)
            continue;
        int delta = c.district[from].jobless - c.district[to].jobless;
        int n = min({max(0, pop(from) - (from < 60 ? 500 : 1)), cap(to) - pop(to),
                     delta * (1 + c.realm[a].laws[6]) / 3});
        pop(from) -= n;
        pop(to) += n;
        c.realm[a].moved = n;
    }
    for (int i = 0; i < 240; i++) {
        int a = sovereign(w, i);
        auto& d = c.district[i];
        if (a < 0 || !pop(i)) {
            d.people = {};
            continue;
        }
        auto& r = c.realm[a];
        if (r.capital < 0 && a >= 6)
            r.capital = i;
        auto split = groups(pop(i), d, r);
        int before = accumulate(d.people.begin(), d.people.end(), 0);
        if (before > 0)
            r.mobility += max(0, int(1LL * d.people[0] * pop(i) / before) - split[0]);
        d.people = split;
        for (int k = 0; k < 7; k++)
            totals[a][k] += split[k];
        r.population += pop(i);
        schools[a] += d.school;
        jobless[a] += d.jobless;
        foreign[a] += 100 - d.integration;
        crime[a] += i < 60 ? civic[i].crime : 10;
        count[a]++;
    }
    for (int a = 0; a < 16; a++) {
        auto& r = c.realm[a];
        if (!count[a] || r.capital < 0) {
            r.against = -1;
            continue;
        }
        auto [revenue, liberty, knowledge, order, arms] = eff[a];
        r.school = schools[a] / count[a];
        r.unemployed = jobless[a] / count[a];
        allocate(r, totals[a]);
        if (a < 6) {
            auto& bank = exchangeHouse.banks[a];
            r.levy = troops[a];
            r.venality =
                pct((r.venality * 4 + bank.corruption + max(0, r.center / 10 - r.laws[7] * 2)) / 5);
            if (m % 6 == 0 && r.laws[7] >= 3)
                bank.corruption = max(0, bank.corruption - 1);
            auto id = line.throne[a];
            if (id >= 0 && living(id)) {
                if (r.chief != id && m > 1) {
                    c.dynasties++;
                    r.generation++;
                }
                r.chief = id;
                r.age = clamp(age(w, id), 0, 500);
                r.successor = max(0, next(a));
            }
        } else if (a < 15) {
            succession(*this, w, a - 6);
            auto& h = oathbook.houses[a - 6];
            if (r.generation < h.generation)
                c.dynasties++;
            r.generation = h.generation;
            r.age = h.age;
            r.chief = h.elder;
            r.successor = h.heir;
            r.levy = a < 12 ? domain.armies[a].men : h.levy;
        } else if (w.month == 1 && ++r.age >= 67) {
            r.age = 24;
            r.chief = r.successor;
            r.successor = (r.chief + 5) % 12;
            r.generation++;
            c.dynasties++;
        }
        r.crime = pct(crime[a] / count[a] + r.unemployed + r.venality / 4 - order - r.laws[7] * 2);
        int hunger = a < 6 ? starved[a] * 4 : 0;
        int mood = clamp(68 + liberty / 2 - r.crime / 3 - r.venality / 3 - hunger -
                             foreign[a] / count[a] / 5 - (r.treasury < 40 ? 15 : 0),
                         5, 90);
        for (int k = 0; k < 7; k++) {
            int want = clamp(mood + array{r.center / 6 - 8, r.laws[3] * 3 - 5, 8 - r.laws[2] * 4,
                                          arms, knowledge, -liberty, liberty - r.unemployed / 2}[k],
                             0, 98);
            if (m % 2 == 0)
                r.trust[k] += (want > r.trust[k]) - (want < r.trust[k]);
        }
        int desire = accumulate(r.trust.begin(), r.trust.end(), 0) / 7 + order / 2 -
                     (a < 6 && bloodline.wars[a].rival >= 0 ? 15 : 0);
        r.stability = pct(r.stability + (desire > r.stability) - (desire < r.stability));
        r.mandate = pct(r.mandate + (r.stability >= 55 ? 2 : 1));
        r.pressure = pct(r.pressure +
                         (r.stability < 38   ? 6
                          : r.stability < 48 ? 2
                                             : -3) +
                         (r.crime > 48 ? 4 : 0));
        if (r.pressure >= 88 && m >= r.calm)
            upheaval(w, a, r.trust[3] < 42 ? 1 : r.trust[0] < 45 ? 2 : 0);
        decide(*this, w, a);
        if (a != player && m % 6 == a % 6)
            govern(*this, w, a);
        r.net = revenue - r.venality / 10 - max(0, r.crime - 20) / 8;
        if (a >= 6)
            r.net += int(r.population / 1300) + 2 - r.levy / 45 - r.treasury / 350;
        if (a < 6 && w.month == 1) {
            auto& spot = civic[r.capital];
            spot.crime = clamp(spot.crime - order / 2, 0, 100);
            auto& army = ops.army[a];
            army.food = clamp(army.food + arms / 2, 0, 60);
        }
        transferGold(*this, w, a, r.net);
        if (a >= 6 && a < 12) {
            auto& f = domain.armies[a];
            if (r.treasury < 20)
                f.men = max(0, f.men - 12);
            else if (f.men < 250 + arms * 3 && r.treasury > 70) {
                f.men = min(400, f.men + 5);
                transferGold(*this, w, a, -3);
            }
        }
        if (a == 15)
            r.levy = clamp(r.levy + (r.treasury >= 45 ? 2 : -4), 0, 200);
        if (m % 3 == 0 || r.history.empty()) {
            if (r.history.size() >= 36)
                r.history.erase(r.history.begin());
            r.history.push_back({int(r.population), r.treasury, r.stability});
        }
    }
    erase_if(c.pacts, [&](auto t) {
        auto& x = c.realm[t.a];
        auto& y = c.realm[t.b];
        if (t.end <= m || x.capital < 0 || y.capital < 0 || (t.kind >= 3 && y.pressure > 72)) {
            if (t.kind >= 3) {
                y.patron = -1;
                y.status = 0;
                c.independence++;
            }
            if (t.kind == Union) {
                x.spouse = y.spouse = -1;
            }
            return true;
        }
        if (t.kind == Trade) {
            transferGold(*this, w, t.a, 2);
            transferGold(*this, w, t.b, 2);
        } else if (t.kind >= 3) {
            int n = min(y.treasury, t.kind == Vassal ? 6 : t.kind == Union ? 3 : 1);
            transferGold(*this, w, t.b, -n);
            transferGold(*this, w, t.a, n);
        }
        return false;
    });
    if (m % 12 == 1) {
        int leader = -1, peak = 0, total = 0;
        for (int a = 0; a < 6; a++)
            if (w.states[a].capital) {
                int power = troops[a] + count[a] * 28;
                total += power;
                if (power > peak) {
                    peak = power;
                    leader = a;
                }
            }
        for (int a = 0; a < 6; a++) {
            auto& r = c.realm[a];
            int target = -1;
            if (leader >= 0 && leader != a && w.states[a].capital && peak * 100 >= total * 29 &&
                !c.bound(a, leader) && r.patron != leader)
                target = leader;
            if (target >= 0 && target != r.against)
                c.leagues++;
            r.against = target;
        }
        for (int a = 0; a < 15; a++)
            if (a != player && c.realm[a].capital >= 0 && c.realm[a].treasury > 120) {
                int select = -1, top = 0, type = 0;
                for (int b = 0; b < 15; b++)
                    if (b != player && b != a) {
                        int kind =
                            c.realm[a].against >= 0 && c.realm[b].against == c.realm[a].against
                                ? Defence
                            : c.realm[b].stability < 40 ? Protectorate
                            : (a + m / 12) % 4 == 0     ? Union
                                                        : Trade;
                        int score = acceptance(w, a, b, kind) + (kind == Defence ? 24 : 0);
                        if (score > top && acceptance(w, a, b, kind) >= 0) {
                            select = b;
                            top = score;
                            type = kind;
                        }
                    }
                if (select >= 0)
                    negotiate(w, a, select, type);
            }
    }
}
