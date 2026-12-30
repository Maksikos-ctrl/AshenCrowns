#include "campaign.hpp"
#include <json.hpp>
#include <algorithm>
#include <fstream>
#include <numeric>
#include <random>
#include <stdexcept>
using namespace std;
namespace lore {
using J = nlohmann::json;
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Scene, title, prose, left, right, skill, threshold)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Tale, name, scenes, finale)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Companion, name, story, resolution, job, ideal)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Order, name, type, item, amount, reward, days, group)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Library, tales, people, contracts, jobs, skills, methods, foes,
                                   relics, goods, groups, questions)
const Library& library() {
    static const Library lib = []() {
        Library d = J::parse(ifstream("data/legends.json")).get<Library>();
        if (d.tales.size() != 5 || d.people.size() != 24 || d.contracts.size() != 150 ||
            d.jobs.size() != 12 || d.methods.size() != 10 || d.skills.size() != 120 ||
            d.relics.size() != 50 || d.foes.size() != 20 || d.groups.size() != 7 ||
            d.questions.size() != 4 || d.goods.size() != 12)
            throw runtime_error("Bad catalogue size");
        for (auto& q : d.contracts)
            if (q.type < 0 || q.type >= 15 || q.item < 0 || q.item >= 12 || q.group < 0 ||
                q.group >= 7 || q.amount < 1 || q.amount > 100 || q.reward < 0 || q.reward > 500 ||
                q.days < 1 || q.days > 365)
                throw runtime_error("Contract");
        for (auto& t : d.tales)
            for (auto& s : t.scenes)
                if (s.skill < 0 || s.skill >= 10)
                    throw runtime_error("Dialogue skill");
        for (auto& c : d.people)
            if (c.job < 0 || c.job >= 12)
                throw runtime_error("Companion job");
        return d;
    }();
    return lib;
}
static Text join(Text a, const Text& b) {
    for (int i = 0; i < 3; i++)
        a[i] += b[i];
    return a;
}
static Text same(string s) {
    return {s, s, s};
}
static int bound(int x) {
    return clamp(x, 0, 100);
}
int Book::party() const {
    return count_if(bonds.begin(), bonds.end(), [](auto& b) { return b.party; });
}
int Book::points(const Campaign& g) const {
    return 2 + g.road.level - 1 + g.road.level / 4 - accumulate(ranks.begin(), ranks.end(), 0);
}
int Book::bonus(int j) const {
    int n =
        (ranks[j] > 0) + (ranks[j] >= 8) * 2 + (relic >= 0 && relic % 12 == j ? 2 + relic / 12 : 0);
    for (int i : {j, j + 12})
        if (bonds[i].party)
            n += 1 + bonds[i].sworn + bonds[i].romance;
    return n;
}
bool Book::valid() const {
    auto all = [](auto& v, int a, int b) {
        return all_of(v.begin(), v.end(), [&](int n) { return n >= a && n <= b; });
    };
    if (!all(ranks, 0, 10) || !all(bag, 0, 999) || !all(found, 0, 2) || !all(outcomes, 0, 3) ||
        !all(social, -100, 100) || !all(favor, -100, 100) || !all(made, 0, 10000000) ||
        !all(history, 0, 10000000))
        return false;
    if (tale < -1 || tale >= 5 || act < 0 || act > 3 || score < 0 || score > 3 || mask < 0 ||
        mask > 7 || ending < -1 || ending > 2 || active < 0 || active >= 12 || relic < -1 ||
        relic >= 50 || (relic >= 0 && found[relic] != 1) || party() > 4 || pages.size() > 512 ||
        order.id < -1 || order.id >= 150 || order.town < 0 || order.town >= 60 || serial < 0 ||
        serial > 10000000 || expeditions < 0 || expeditions > 10000000 || completed < 0 ||
        completed > 10000000 || order.base < 0 || order.base > 100000000 || legacy < 0 ||
        legacy > 50)
        return false;
    if ((tale == -1 && act != 0) || (act == 3) != (ending >= 0) ||
        (act == 3 && outcomes[tale] != ending + 1) || score > act || gate < 0 ||
        legacy != count(found.begin(), found.end(), 2))
        return false;
    int pair = 0;
    for (auto& b : bonds) {
        pair += b.romance;
        if (b.trust < -100 || b.trust > 100 || (b.romance && !b.sworn))
            return false;
    }
    if (pair > 1)
        return false;
    if (!maze.tiles.empty() &&
        (maze.tiles.size() != 117 || maze.pos < 0 || maze.pos >= 117 ||
         maze.tiles[maze.pos] == '#' || maze.foe < 0 || maze.foe >= 20 || maze.hp < 0 ||
         maze.hp > 200 || maze.origin < 0 || maze.origin >= 60 || maze.seed < 0 ||
         maze.tiles.find_first_not_of("#.X!?$G*") != string::npos))
        return false;
    return true;
}
void Book::note(const World& w, Text t) {
    if (pages.size() >= 512)
        pages.erase(pages.begin() + 1, pages.begin() + 33);
    pages.push_back({w.elapsed, w.year, std::move(t)});
}
void Book::day(Campaign& g, World& w) {
    if (order.id >= 0 && w.elapsed > order.due) {
        int k = library().contracts[order.id].group;
        social[k] = max(-100, social[k] - 5);
        note(w, join({"Срок истёк · ", "Missed deadline · ", "Po termíne · "},
                     library().contracts[order.id].name));
        order = {};
    }
    if (w.day != 1)
        return;
    int next = g.line.throne[g.player];
    if (patron != next) {
        patron = next;
        if (next >= 0 && next < int(g.court.size()))
            note(w,
                 join({"На престоле · ", "Crowned · ", "Na tróne · "}, same(g.court[next].name)));
    }
    if (history[2] != int(g.war)) {
        history[2] = g.war;
        note(w, g.war ? Text{"Началась война", "War declared", "Vypukla vojna"}
                      : Text{"Заключён мир", "Peace signed", "Mier uzavretý"});
    }
    if (w.month == 1 && w.year % 10 == 0)
        note(w, join({"Казна · ", "Treasury · ", "Pokladnica · "},
                     same(to_string(w.states[g.player].gold))));
    if (w.month == 1)
        for (auto& b : bonds)
            if (b.party && b.trust > 0 && !b.sworn)
                --b.trust;
}
int Book::taskValue(const Campaign& g, int id) const {
    auto& q = library().contracts.at(id);
    switch (q.type) {
    case 6:
        return history[0];
    case 7:
        return history[1];
    case 8:
        return g.road.duels;
    case 9:
        return g.passage.wins;
    case 10:
        return g.passage.merchants;
    case 11:
    case 12:
        return made[q.item];
    case 13:
        return g.passage.catchDay >= 0 ? g.passage.catchDay + 1 : 0;
    case 14:
        return history[3];
    default:
        return bag[q.item];
    }
}
array<Venture, 4> Book::offers(const Campaign& g, const World& w) const {
    // Stable within a week. Emergency work takes precedence over routine supplies.
    array<Venture, 4> out;
    unsigned k = g.key + unsigned(w.elapsed / 7) * 157u + unsigned(completed) * 31u;
    int local = max(0, w.states[g.player].capital - 1);
    if (g.trek.home >= 0 && g.trek.home < 60)
        local = g.trek.home;
    int emergency = g.starved[g.player]                        ? 0
                    : g.war                                    ? 1
                    : g.council.realm[g.player].stability < 45 ? 3
                    : g.road.wound                             ? 2
                                                               : 4;
    for (int i = 0; i < 4; i++) {
        int type = i == 0   ? emergency
                   : i == 1 ? int((k % 6))
                   : i == 2 ? array<int, 4>{6, 7, 14, 8}[(k / 7) % 4]
                            : array<int, 5>{9, 10, 11, 12, 13}[(k / 11) % 5];
        if (i == 1 && type == emergency)
            type = (type + 1) % 6;
        if (i == 3 && g.passage.storm())
            type = 9;
        int id = 10 * type + int((k / 131 + i * 7) % 10);
        auto& q = library().contracts.at(id);
        int town = i == 0 ? local : int((k + i * 17) % 60);
        out[i] = {id, town, w.elapsed + q.days, type < 6 ? 0 : taskValue(g, id)};
    }
    return out;
}
static int progress(const Book& b, const Campaign& g) {
    if (b.act == 1)
        return b.tale == 2 ? g.passage.days + g.passage.merchants : b.expeditions;
    return b.completed;
}
bool Book::ready(const Campaign& g) const {
    return act == 0 || progress(*this, g) > gate;
}
int Book::check(const Campaign& g) const {
    if (tale < 0 || act >= 3)
        return 0;
    int id = library().tales[tale].scenes[act].skill;
    return g.road.skill[id] + bonus(id) + party() + legacy / 3 + min(3, score);
}
static Maze generate(unsigned key, int town, bool keep) {
    Maze m;
    m.origin = town;
    m.seed = int(key & 0x7fffffffu);
    m.keep = keep;
    mt19937 rng(key);
    m.tiles.assign(117, '#');
    vector<int> path{14}, free;
    m.tiles[14] = '.';
    while (!path.empty()) {
        int a = path.back();
        vector<int> choices;
        for (int n : {a - 2, a + 2, a - 26, a + 26})
            if (n > 13 && n < 104 && abs(n % 13 - a % 13) <= 2 && m.tiles[n] == '#')
                choices.push_back(n);
        if (choices.empty()) {
            path.pop_back();
            continue;
        }
        int b = choices[rng() % choices.size()];
        m.tiles[b] = m.tiles[(a + b) / 2] = '.';
        path.push_back(b);
    }
    if (keep)
        for (int y : {2, 4, 6})
            for (int x = 1; x < 12; x++)
                m.tiles[y * 13 + x] = '.';
    for (int i = 15; i < 102; i++)
        if (m.tiles[i] == '.')
            free.push_back(i);
    for (char s : string("!?!$**")) {
        auto n = rng() % free.size();
        m.tiles[free[n]] = s;
        free.erase(free.begin() + n);
    }
    m.tiles[102] = 'G';
    m.foe = rng() % 20;
    m.hp = 32 + 3 * m.foe + int(keep) * 12;
    return m;
}
bool Book::perform(Campaign& g, World& w, Action action, int arg, int arg2) {
    auto& l = library();
    auto& h = g.road;
    auto& state = g.council.realm[g.player];
    auto& cash = w.states[g.player].gold;
    if (arg < 0 || arg2 < 0 || g.finished || h.captive || h.fallen)
        return false;
    if (!maze.tiles.empty() && action != Move && action != Interact && action != Flee)
        return false;
    auto rep = [&](int who, int n) { social[who] = clamp(social[who] + n, -100, 100); };
    auto hurt = [&](int n) {
        h.health = max(1, h.health - n);
        if (h.health <= 10) {
            h.wound = max(h.wound, 4);
            maze = {};
            note(w, {"Ранение в руинах", "Wounded in the ruins", "Zranenie v ruinách"});
        }
    };
    switch (action) {
    case Begin:
        if (arg >= 5 || (tale != -1 && act < 3) || outcomes[arg])
            return false;
        tale = arg;
        score = act = mask = 0;
        ending = -1;
        note(w, l.tales[arg].name);
        return true;
    case Answer: {
        if (arg > 1 || tale < 0 || act >= 3 || !ready(g))
            return false;
        // Each earlier decision has a spoken response for success, failure and compromise.
        using Responses = array<array<array<Text, 3>, 2>, 5>;
        static const Responses replies = J::parse(ifstream("data/replies.json")).get<Responses>();
        auto& branch = l.tales[tale];
        auto& s = branch.scenes[act];
        bool pass = !arg && check(g) >= s.threshold;
        if (pass) {
            score++;
            mask |= 1 << act;
            state.stability = bound(state.stability + 2);
            rep(1, 5);
            h.learn(s.skill, 105);
        } else if (arg) {
            cash += 18;
            rep(0, 6);
            rep(1, -3);
            state.venality = bound(state.venality + 2);
        } else {
            rep(1, 2);
            state.mandate = bound(state.mandate - 3);
            h.learn(s.skill, 55);
        }
        for (int i = 0; i < 24; i++)
            if (bonds[i].party) {
                auto& b = bonds[i];
                b.trust = clamp(b.trust + (arg == l.people[i].ideal ? 6 : -9), -100, 100);
                if (b.trust < -10) {
                    b.party = b.romance = false;
                    note(w, join(same(l.people[i].name), {" уходит", " leaves", " odchádza"}));
                }
            }
        note(w,
             join(arg ? s.right : s.left, pass  ? Text{" · успех", " · success", " · úspech"}
                                          : arg ? Text{" · сделка", " · bargain", " · dohoda"}
                                                : Text{" · провал", " · failed", " · neúspech"}));
        if (act < 2) {
            note(w, replies[tale][act][arg ? 2 : pass ? 0 : 1]);
            auto& capital = g.towns.at(max(0, w.states[g.player].capital - 1));
            if (tale == 0 && !act && arg)
                capital.stock[0] = max(0, capital.stock[0] - 12);
            if (tale == 1 && act == 1 && pass)
                g.troops[g.player] = min(int(tactics::limit), g.troops[g.player] + 4);
            if (tale == 2 && !act && pass)
                g.passage.food = min(120, g.passage.food + 10);
            if (tale == 3 && !act && pass)
                capital.stock[0] = min(100, capital.stock[0] + 8);
            if (tale == 4 && act == 1 && pass)
                state.venality = bound(state.venality - 4);
        }
        ++act;
        gate = progress(*this, g);
        if (act == 3) {
            ending = score == 0 ? 0 : score == 3 ? 2 : 1;
            outcomes[tale] = ending + 1;
            state.stability = bound(state.stability + (ending - 1) * 6);
            if (tale == 0)
                state.mandate = bound(state.mandate + 8 * (ending - 1));
            if (tale == 1)
                g.troops[g.player] =
                    clamp(g.troops[g.player] + (ending - 1) * 8, 1, int(tactics::limit));
            if (tale == 2)
                g.passage.renown += 10 * ending;
            if (tale == 3)
                state.trust[2] = bound(state.trust[2] + 10 * (ending - 1));
            if (tale == 4)
                state.crime = bound(state.crime - 8 * (ending - 1));
            note(w, branch.finale[ending]);
            h.learn(quest::Speech, 250);
        }
        return true;
    }
    case Accept:
        if (order.id != -1 || arg >= 4)
            return false;
        order = offers(g, w)[arg];
        note(w, l.contracts[order.id].name);
        return true;
    case Cancel:
        if (order.id < 0)
            return false;
        rep(l.contracts[order.id].group, -3);
        order = {};
        return true;
    case Finish: {
        if (order.id < 0 || order.due < w.elapsed)
            return false;
        auto& q = l.contracts[order.id];
        if (taskValue(g, order.id) - order.base < q.amount)
            return false;
        if (q.type < 6)
            bag[q.item] -= q.amount;
        auto& province = w.lands.at(order.town);
        int a = province.owner;
        int payout = q.reward + bonus(7) + max(0, favor[a]) / 10 + max(0, social[q.group]) / 8;
        cash += payout;
        if (q.type == 0)
            g.towns.at(order.town).stock[0] = min(100, g.towns[order.town].stock[0] + q.amount * 4);
        province.loyalty = bound(province.loyalty + 4);
        state.trust[q.group] = bound(state.trust[q.group] + 3);
        if (a != g.player) {
            auto& rel = g.link(a, g.player);
            rel.opinion = clamp(rel.opinion + 2, -100, 100);
        }
        favor[a] = min(100, favor[a] + 5);
        rep(q.group, 6);
        h.learn(quest::Barter, 120);
        h.rep = min(100, h.rep + 2);
        completed++;
        note(w, join(q.name, same(" · " + province.name + " +" + to_string(payout))));
        order = {};
        return true;
    }
    case Talk:
    case Invite:
    case Court:
    case Personal: {
        if (arg >= 24)
            return false;
        auto& b = bonds[arg];
        auto& person = l.people[arg];
        int j = person.job;
        if (action == Talk) {
            if (b.talk == w.elapsed || arg2 > 1)
                return false;
            b.talk = w.elapsed;
            b.trust = clamp(b.trust + (arg2 ? -18 : 14 + h.skill[6] / 4), -100, 100);
            if (arg2) {
                if (b.trust <= -10)
                    b.romance = b.party = false;
                rep(j % 7, -1);
            }
        } else if (action == Invite) {
            if (!b.party && (b.trust < 10 || party() >= 4))
                return false;
            b.party = !b.party;
        } else if (action == Personal) {
            if (!b.party || b.sworn || !bag[j])
                return false;
            bag[j]--;
            b.sworn = true;
            b.trust = min(100, b.trust + 30);
            h.learn(j % 10, 125);
            note(w, join(same(person.name + " · "), person.resolution));
            return true;
        } else {
            if (!b.sworn || b.trust < 55 || !b.party)
                return false;
            if (!b.romance && any_of(bonds.begin(), bonds.end(), [](auto& f) { return f.romance; }))
                return false;
            b.romance = !b.romance;
            note(w, join(same(person.name),
                         b.romance ? Text{" · признание", " · declaration", " · vyznanie"}
                                   : Text{" · разлука", " · farewell", " · rozchod"}));
            return true;
        }
        note(w, join(same(person.name + " · "), same(to_string(b.trust))));
        return true;
    }
    case Train:
        if (arg >= 12 || points(g) < 1 || ranks[arg] >= 10)
            return false;
        note(w, l.skills[arg * 10 + ranks[arg]++]);
        return true;
    case Craft: {
        if (arg >= 12 || lastWork == w.elapsed)
            return false;
        int input = array<int, 12>{-1, -1, 0, -1, 1, -1, -1, -1, -1, -1, 1, -1}[arg];
        int rank = ranks[arg], cost = (input < 0 ? 6 : 3) - (rank >= 2) * 2 - (rank >= 5);
        if (cash < cost || (input >= 0 && !bag[input]) || bag[arg] >= 995)
            return false;
        cash -= cost;
        if (input >= 0)
            --bag[input];
        lastWork = w.elapsed;
        active = arg;
        int yield = 1 + (rank >= 3) + (rank >= 7) + (rank >= 10) + (bonus(arg) >= 3);
        bag[arg] += yield;
        made[arg] += yield;
        h.learn(arg % 10, 42 + 18 * (rank >= 4) + 25 * (rank >= 6));
        if (rank >= 9)
            rep(arg % 7, 2);
        if (arg == 2)
            g.passage.food = min(120, g.passage.food + 5);
        if (arg == 4)
            h.wound = max(0, h.wound - 2);
        if (arg == 10)
            h.health = bound(h.health + 18);
        if (arg == 11)
            state.stability = bound(state.stability + 1);
        return true;
    }
    case Enter:
        if (arg >= 2 || arg2 >= 60 || h.health <= 10 || claimed == w.elapsed)
            return false;
        maze = generate(g.key + unsigned(++serial) * 109u + arg2 * 17u, arg2, arg != 0);
        return true;
    case Flee:
        if (maze.tiles.empty())
            return false;
        maze = {};
        return true;
    case Move: {
        if (maze.tiles.empty() || arg > 3 || maze.tiles[maze.pos] == '?' ||
            maze.tiles[maze.pos] == 'G')
            return false;
        int n = maze.pos + array<int, 4>{-13, 1, 13, -1}[arg];
        if (n < 0 || n >= 117 || maze.tiles[n] == '#' || abs(n % 13 - maze.pos % 13) > 1)
            return false;
        maze.pos = n;
        if (maze.tiles[n] == '!') {
            maze.tiles[n] = '.';
            hurt(max(1, 11 - bonus(6) - h.skill[4] / 5));
        }
        return true;
    }
    case Interact: {
        if (maze.tiles.empty() || arg > 3)
            return false;
        auto& v = maze.tiles[maze.pos];
        if (v == '?') {
            bool ok = arg == maze.seed % 4;
            v = '.';
            if (ok) {
                cash += 22;
                h.learn(6, 46);
            } else
                hurt(13);
            return true;
        }
        if (v == 'G') {
            if (arg >= 3)
                return false;
            maze.hp = max(0, maze.hp - 14 - h.skill[0] / 3 - bonus(0) - bonus(3) -
                                 (arg == maze.foe % 3 ? 7 : 0));
            if (maze.hp) {
                hurt(max(1, 6 + maze.foe % 7 - bonus(4) - 2 * (arg == maze.foe % 3)));
                return true;
            }
            v = 'X';
            h.learn(0, 96);
            h.trophies++;
            return true;
        }
        if (v == '$' || v == '*') {
            if (v == '$') {
                cash += 18;
                history[3]++;
            } else {
                bag[9] = min(999, bag[9] + 1);
            }
            v = '.';
            return true;
        }
        if (v != 'X')
            return false;
        int k = maze.seed % 50;
        for (int n = 0; n < 50 && found[k]; n++)
            k = (k + 1) % 50;
        if (found[k]) {
            cash += 45;
            note(w, {"Клад из руин · +45", "Hoard · +45", "Poklad · +45"});
        } else {
            found[k] = 1;
            relic = k;
            note(w, join(same(w.lands[maze.origin].name + " · "), l.relics[k]));
        }
        ++history[int(maze.keep)];
        ++expeditions;
        claimed = w.elapsed;
        maze = {};
        return true;
    }
    case Equip:
        if (arg >= 50 || found[arg] != 1)
            return false;
        relic = arg;
        return true;
    case Monument:
        if (arg >= 50 || found[arg] != 1 || cash < 40)
            return false;
        cash -= 40;
        found[arg] = 2;
        if (relic == arg)
            relic = -1;
        legacy++;
        note(w, join({"Памятник · ", "Memorial · ", "Pamätník · "}, l.relics[arg]));
        state.mandate = bound(state.mandate + 4);
        return true;
    }
    return false;
}
static string escape(string_view input) {
    string out;
    for (char c : input)
        switch (c) {
        case '&':
            out += "&amp;";
            break;
        case '<':
            out += "&lt;";
            break;
        case '>':
            out += "&gt;";
            break;
        case '"':
            out += "&quot;";
            break;
        default:
            out += c;
        }
    return out;
}
void Book::publish(const Campaign& g, const World& w, const filesystem::path& path,
                   int lang) const {
    auto& lib = library();
    int i = clamp(lang, 0, 2);
    ofstream f;
    f.exceptions(ios::failbit | ios::badbit);
    f.open(path, ios::binary);
    f << "<!doctype html><html lang='" << array{"ru", "en", "sk"}[i]
      << "'><meta charset='utf-8'><title>Ashen Crowns · " << w.year
      << "</title><style>body{margin:4em auto;padding:0 6%;max-width:48rem;font:19px/1.6 "
         "Georgia,serif;background:#fcf4e3;color:#23373a}h1,h2{color:#7a4225}li{margin:9px "
         "0}article{border-left:3px solid "
         "#c09d64;padding-left:1rem}time{color:#9e5130}</style><h1>Ashen Crowns · "
      << w.year << "</h1><p>" << escape(g.nationName(w, g.player)) << " · "
      << escape(g.leaders[g.hero].name) << " · " << array{"Уровень", "Level", "Úroveň"}[i] << " "
      << g.road.level << "</p>";
    for (int n = 0; n < 5; n++)
        if (outcomes[n])
            f << "<h2>" << escape(lib.tales[n].name[i]) << "</h2><p>"
              << escape(lib.tales[n].finale[outcomes[n] - 1][i]) << "</p>";
    f << "<h2>" << array{"Люди", "People", "Ľudia"}[i] << "</h2>";
    for (int j = 0; j < 24; j++)
        if (bonds[j].talk >= 0) {
            auto& p = lib.people[j];
            f << "<article><b>" << escape(p.name) << " · " << escape(lib.jobs[p.job][i])
              << "</b><p>" << escape(p.story[i]) << " "
              << (bonds[j].sworn ? escape(p.resolution[i]) : "") << "</p></article>";
        }
    f << "<h2>" << array{"Хроника", "Chronicle", "Kronika"}[i] << "</h2><ol>";
    for (auto& e : pages)
        f << "<li><time>" << e.year << " · +" << e.day << "</time> &nbsp;" << escape(e.line[i])
          << "</li>";
    f << "</ol></html>";
    f.close();
}
} // namespace lore
