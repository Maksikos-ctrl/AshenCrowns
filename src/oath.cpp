#include "campaign.hpp"
#include <algorithm>
#include <fstream>
#include <json.hpp>
using namespace std;
using namespace oath;

bool Rules::read(const string& path) {
    try {
        auto j = nlohmann::json::parse(ifstream(path));
        Rules r;
        auto get = [](const auto& v, int a, int b) {
            if (!v.is_number_integer() || v < a || v > b)
                throw runtime_error("rule");
            return int(v);
        };
        r.bonus = get(j.at("bonus"), -100, 2000);
        r.truce = get(j.at("truce"), 0, 730);
        auto readSix = [&](const char* key, auto& a, int lo, int hi) {
            const auto& l = j.at(key);
            if (!l.is_array() || l.size() != 6)
                throw runtime_error(key);
            for (int i = 0; i < 6; i++)
                a[i] = get(l[i], lo, hi);
        };
        readSix("days", r.days, 1, 36500);
        readSix("goal", r.goal, 1, 1000);
        readSix("grant", r.grant, 0, 5000);
        if (r.goal[2] > 60)
            return false;
        *this = r;
        return true;
    } catch (const exception&) {
        return false;
    }
}
bool Record::valid() const {
    if (mode < 0 || mode > 7 || chapter < 0 || chapter > 6 || ending < 0 || ending > 3 ||
        (chapter == 6) != (ending > 0) || (mode != 1 && chapter) || lesson < 0 || lesson > 5 ||
        outcome < -1 || outcome > 1 || target < 0 || target > 1000 || deadline < 0 ||
        deadline > 36500 || (mode >= 2 && (!target || !deadline)) || grace < 0 || grace > 730)
        return false;
    for (int n : {journeys, projects, visits, highest})
        if (n < 0 || n > 100000000)
            return false;
    for (int i = 0; i < 6; i++)
        if (choices[i] < 0 || choices[i] > 2 || (i < chapter) != (choices[i] != 0))
            return false;
    for (int a : earned)
        if (a < 0 || a > 10000000)
            return false;
    for (auto h : houses)
        if (h.age < 0 || h.age > 90 || h.youth < 0 || h.youth > 90 || h.generation < 1 ||
            h.generation > 100000 || h.ally < -1 || h.ally >= 9 || h.levy < 0 || h.levy > 600 ||
            h.elder < 0 || h.elder >= 12 || h.heir < 0 || h.heir >= 12)
            return false;
    return true;
}
void Campaign::beginOath(World& w, int mode, const Rules& rules, int funds, int grace) {
    auto& o = oathbook;
    o = {};
    o.mode = clamp(mode, 0, 7);
    o.grace = truce = clamp(grace, 0, 730);
    auto& s = w.states[player];
    road.place = s.capital - 1;
    s.gold = max(0LL, s.gold + rules.bonus + clamp(funds, -150, 500));
    if (o.mode >= 2) {
        int i = o.mode - 2;
        o.target = rules.goal[i];
        o.deadline = rules.days[i];
        s.gold += rules.grant[i];
        if (i == 2)
            atlas.nation[player].points += 90;
        if (i == 3)
            ocean.charter = true;
        if (i == 5)
            o.grace = truce = 0;
    }
    for (int i = 0; i < 9; i++) {
        auto& h = o.houses[i];
        h.elder = (key + 5u * i) % 12;
        h.heir = (h.elder + 4) % 12;
        h.age = 31 + (key + i * 7u) % 25;
        h.youth = h.age - 23;
    }
    tally(w);
}
array<int, 10> Campaign::feats(const World& w) const {
    return {oathbook.chapter,
            oathbook.projects,
            oathbook.journeys,
            road.completed,
            atlas.nation[player].count(),
            exchangeHouse.banks[player].completed,
            ocean.fleets[player].wins,
            staff.victories[player],
            w.elapsed / 365,
            atlas.nation[player].returns};
}
int Campaign::objective(const World& w) const {
    auto& o = oathbook;
    if (o.mode >= 2) {
        const int group[] = {1, 2, 4, 9, 5, 7};
        return feats(w)[group[o.mode - 2]];
    }
    switch (o.chapter) {
    case 0:
        return 1;
    case 1:
        return o.projects;
    case 2:
        return o.journeys;
    case 3:
        return o.visits;
    case 4:
        return domain.armies[player].men / 50;
    case 5:
        return w.elapsed >= 30;
    default:
        return 0;
    }
}
void Campaign::tally(const World& w) {
    auto& o = oathbook;
    auto scores = feats(w);
    for (int i = 0; i < 50; i++)
        if (!o.earned[i] && scores[i / 5] >= thresholds[i / 5][i % 5])
            o.earned[i] = w.elapsed + 1;
    if (o.mode >= 2 && !o.outcome) {
        if (w.elapsed <= o.deadline && objective(w) >= o.target)
            o.outcome = 1;
        else if (w.elapsed >= o.deadline || finished)
            o.outcome = -1;
    }
    o.highest = max(o.highest, int(min(100000000LL, w.states[player].gold)));
    o.lesson = !o.projects                      ? 0
               : !o.journeys                    ? 1
               : !o.visits                      ? 2
               : domain.armies[player].men < 50 ? 3
               : w.elapsed < 30                 ? 4
                                                : 5;
}
bool Campaign::verdict(World& w, int vote) {
    auto& o = oathbook;
    if (o.mode != 1 || finished || !objective(w) || vote < 1 || vote > 2 ||
        !w.states[player].capital)
        return false;
    bool mercy = vote == 1;
    auto& s = w.states[player];
    auto& p = w.lands[s.capital - 1];
    switch (o.chapter) {
    case 0:
        s.gold += mercy ? 120 : 230;
        p.loyalty = clamp(p.loyalty + (mercy ? 8 : -10), 0, 100);
        break;
    case 1:
        if (mercy)
            p.pop += 120;
        else
            atlas.nation[player].points = min(2000, atlas.nation[player].points + 60);
        break;
    case 2:
        if (mercy)
            for (int a = 0; a < 6; a++) {
                if (a != player) {
                    auto& rel = link(a, player);
                    rel.opinion = min(100, rel.opinion + 12);
                }
            }
        else
            s.gold += 100;
        break;
    case 3:
        if (mercy)
            stress = max(0, stress - 15);
        else {
            s.gold += 80;
            stress = min(100, stress + 10);
        }
        break;
    case 4:
        if (mercy)
            truce = max(truce, w.elapsed + 90);
        else
            domain.armies[player].men = min(600, domain.armies[player].men + 50);
        break;
    case 5: {
        int council = std::count(o.choices.begin(), o.choices.end(), 1);
        o.ending = mercy ? (council >= 3 ? 1 : 2) : (council <= 2 ? 3 : 2);
        if (o.ending == 1)
            for (auto& t : trust)
                t = min(100, t + 10);
        if (o.ending == 2)
            s.gold += 150;
        if (o.ending == 3)
            glory += 30;
        break;
    }
    }
    o.choices[o.chapter++] = vote;
    note(w, "Клятва • " + to_string(o.chapter) + " / " + to_string(vote));
    tally(w);
    return true;
}
void Campaign::reign(World& w) {
    tally(w);
    if (w.day != 1 || w.month != 1)
        return;
    for (int i = 0; i < 9; i++) {
        auto& h = oathbook.houses[i];
        unsigned v = key + unsigned(i) * 97 + unsigned(w.year) * 73;
        ++h.youth;
        if (++h.age >= 62 + int(v % 17)) {
            h.age = h.youth;
            h.elder = h.heir;
            h.heir = (h.elder + 1 + v % 11) % 12;
            h.youth = 0;
            h.generation++;
            h.ally = -1;
        }
        if (h.youth >= 18 && h.ally < 0)
            h.ally = (i + (i < 6 ? 1 + v % 5 : 1 + v % 2)) % (i < 6 ? 6 : 3) + (i < 6 ? 0 : 6);
        if (i < 6) {
            int base = 0;
            for (auto& c : atlas.coast)
                base += c.master == i + 6;
            if (base) {
                auto& f = domain.armies[i + 6];
                f.men = min(400, f.men + int(h.elder % 3) + (h.ally >= 0 ? 3 : 0));
            }
            h.levy = domain.armies[i + 6].men;
        } else {
            int base = 0;
            for (auto& island : ocean.islands)
                base += island.owner == i;
            h.levy = min(base * 25, min(600, h.levy + base + (h.ally >= 0 ? 5 : 1)));
            auto& fleet = ocean.fleets[i];
            if (h.levy >= 20 && fleet.reserve < 15) {
                fleet.reserve += 5;
                h.levy -= 5;
            }
        }
    }
}
