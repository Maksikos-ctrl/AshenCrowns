#include "campaign.hpp"
#include "paths.hpp"
#include <filesystem>
#include <fstream>
#include <json.hpp>
#include <sstream>
using namespace std;
using J = nlohmann::json;
namespace lore {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Entry,day,year,line)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Bond,trust,talk,sworn,party,romance)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Venture,id,town,due,base)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Maze,seed,room,hp,foe,pos,origin,keep,tiles)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Book,tale,act,score,mask,gate,ending,active,expeditions,completed,relic,legacy,lastWork,claimed,serial,patron,outcomes,social,favor,ranks,bag,made,found,bonds,history,order,maze,pages)
}
namespace blue {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Haven,owner,pop,loyal,goods,stock,wares,works,seen,dug)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Mariner,name,job,health,spirit,xp)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Boat,x,z,course,kind,side,hp,canvas,mast,reload,target,flash)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Passage,land,funds,squad,holyUntil,crew,hold,battle,salt,scene,kind,food,hull,sails,mast,owned,order,ready,home,wins,renown,mutinies,raids,days,patent,catchDay,foundations,independent,revenue,merchants,aiWars,officer,foe,ticks,hooked,force,signals,harvest,guard,lastDuel,x,z,heading,throttle,clock,pace,walkerX,walkerZ,villain,rest,corsair)
}
namespace diet {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(District, identity, integration, school, jobless, people)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Year, pop, cash, stability)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Realm, laws, trust, seats, form, center, stability, mandate,
                                   school, unemployed, crime, venality, pending, due, backing, cool,
                                   result, ayes, pressure, calm, patron, status, against, capital,
                                   treasury, levy, births, deaths, moved, mobility, net, appeals,
                                   visits, chief, successor, spouse, generation, age, population,
                                   history)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Accord, a, b, kind, end)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Relative, country, name, born, parent, partner, died, talent)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Politics, kin, head, heir, realm, district, pacts, months,
                                   approved, failed, coups, revolutions, civil, leagues, deals,
                                   dynasties, visits, founder, flag, banner, pattern, independence,
                                   name)
} // namespace diet
namespace forge {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Agent, life, energy, nerve, action, target, forward, side)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(State, selected, durability, grade, wounds, merit, nextCamp,
                                   combo, lastDir, wind, zone, lastDamage, parries, counters, elite,
                                   chain, guard, riposte, impulse, momentum, line, masonry, fire,
                                   target)
} // namespace forge
namespace ashen {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Trek, x, z, yaw, clock, metres, next, campX, campZ, home, goal,
                                   incidents, meeting, camps, restUntil, days, mounted, affinity,
                                   lastHelp)
}
namespace oath {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(House, elder, age, heir, youth, generation, ally, levy)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Record, mode, chapter, ending, journeys, projects, visits,
                                   deadline, target, outcome, grace, lesson, highest, choices,
                                   earned, houses)
} // namespace oath
// Detect accidental edits or partial writes, including syntactically valid truncation.
static uint32_t fingerprint(const J& payload) {
    uint32_t sum = 2166136261u;
    for (unsigned char c : payload.dump())
        sum = (sum ^ c) * 16777619u;
    return sum;
}
static bool intact(J& doc) {
    if (!doc.is_object() || !doc.contains("seal") ||
        (doc.value("version", 0) != 19 && doc.value("version", 0) != 20 &&
         doc.value("version", 0) != 21 && doc.value("version", 0) != 22 && doc.value("version", 0) != 23 && doc.value("version", 0) != 24 && doc.value("version", 0) != 25))
        return false;
    auto seal = doc.at("seal");
    doc.erase("seal");
    return seal == fingerprint(doc);
}
namespace crown {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Lot, kind, ready)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(District, lots)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Regiment, men, target, due, peace, wins)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Domain, towns, armies, battles)
} // namespace crown
namespace age {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Nation, era, focus, points, plan, voyage, due, project, site,
                                   months, rifles, guns, funded, returns, invested, aboard, known,
                                   favor, treaty)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Coast, master, biome, people, seen, posts, yield)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Borough, road, water, bridge, mill, cloth, powder, made)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Atlas, nation, coast, city, wonders, migrants, surveys, colonies,
                                   agreements, destination, arrival, camped, digs, lastDig, books,
                                   thesis, course, news)
} // namespace age
namespace quest {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Body, x, z, y, vy, yaw, cycle, stamina, cool, struck, hit, pace,
                                   horse, block, swing)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Story, body, mode, place, room, gear, bag, worn, health, rep, xp,
                                   level, wound, captive, job, origin, target, deadline, reward,
                                   completed, nextJob, trial, round, duels, nextTrial, kills,
                                   trophies, arrows, foeHP, supplies, served, fallen, foeX, foeZ,
                                   foeTime, miles, clock, orderTime, notice, show, skill)
} // namespace quest
namespace faith {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Parish, rite, culture, level, literacy, division, host,
                                   unionProgress, teaching, university, integrate, convert)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Synod, rite, dogma, bishop, edict, support, devotion, schisms,
                                   pilgrim, arrival, rest, festival, council, concord, holy,
                                   learned, study, points, focus, graduates, balance)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Archive, places, synods, changes, unions, splits, reconciled,
                                   pilgrimages, festivals, wars)
} // namespace faith
namespace sea {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Hull, kind, hp, crew, xp)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Fleet, boats, target, eta, mission, build, ready, reserve,
                                   admiral, wins, balance, fame, purse)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Island, owner, population, fort, goods, resource, peace, seen)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Unit, boat, side, original, aim, order, fire, leak, reload,
                                   effect, victim, sunk, x, z, bearing, dx, dz)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Engagement, units, attacker, defender, place, steps, result,
                                   wind, hits, captured, rank, captain)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Ocean, islands, fleets, clash, settlements, battles, voyages,
                                   charter, bulletin)
} // namespace sea
namespace trade {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Market, stock, change, previous, shop, level, port, made)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Route, from, to, good, carrier, days, left, cost, units, duty,
                                   last, partner, sea, guard, repeat)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Bank, debt, arrears, banned, inflation, corruption, tariff,
                                   interest, leak, reserve, supply, customs, margin, earned,
                                   imports, exports, failures, attacks, completed, loans, patron,
                                   opening, history, lines)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Network, banks, markets, treaties, bans, blockades, share)
} // namespace trade
namespace tactics {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Band, x, z, fromX, fromZ, goalX, goalZ, mode, shape, target)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(FieldOrders, bands, machine, tower, movement, section, streets,
                                   terrain, width, relief, woods)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Service, soldier, xp, wins, wounded, jailer)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Record, land, winner, rounds, captured, streets, losses, leaders,
                                   survivors)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Staff, commander, cells, officers, last, victories, fallen)
} // namespace tactics
namespace blood {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Person, face, nature, goal, health, strain, school, graduation,
                                   contact, claim)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Contest, rival, land, rebels, loyal, turn, due, policy)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Bond, first, second, affection)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Entry, day, realm, kind, who, other, sovereign, date, text)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Legacy, people, bonds, book, wars, spy, feasts)
} // namespace blood
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Civic, hunger, crime, tension, revolt, watch, relief, rank)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Freight, from, to, good, units, days, left)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Force, men, xp, pos, food, training, until)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Wing, ranks, initial, order, fatigue, morale)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Front, wings, corps)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Engagement, sides, selected, wall, stores, method, watch,
                                   ladders, siege, clock)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Column, side, kind, type, from, duration, left, route)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Operations, army, columns, muster, cargo, notice)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Faction, id, name, culture, faith, law, capital, bonus, gold,
                                   last, color)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Province, name, resource, terrain, building, id, owner, x, y,
                                   pop, loyalty, rate, last)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Town, name, stock, level, net, project, due, ruin, revenue)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Promise, due, site, effect, title)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Noble, name, realm, house, born, sex, spouse, parent, job, due,
                                   birth)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Relations, opinion, pact, peace, conflict, offer)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Battle, land, attacker, order, step, enemyOrder, men, initial,
                                   spirit, time)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ViewState, selected, speed, zoom, x, y, fraction, terrain)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(World, states, lands, year, month, day, elapsed, weather)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Campaign, key, trust, banquet, court, letters, ties, held, lost,
                                   offer, deadline, begin, enemyStart, ownStart, victor, steward,
                                   revision, towns, pending, seen, goods, stress, glory, fees,
                                   wages, starved, log, hero, player, enemy, troops, truce,
                                   nextEvent, event, site, last, raid, ready, war, finished, b,
                                   report, captured, oldOwner)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Soul, died, illness, recovery, immune, regard, grudge, parent2,
                                   office, land, memory, cause)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(District, illness, until, immune, lockdown, toll)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Lineage, people, throne, choices, reign, place, nextPlague,
                                   medicine, nextPlot, target, due, plot, alarm, conspirator,
                                   threat, casualties, lastLoss, expenses, opening, history, herald)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Leader, name, title, power, gold, troops, age, trait, talent,
                                   skills)
namespace borough {
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Lot, kind, until, staff)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Ward, lots, flour, bread, tools, mood, surplus, unrest)
} // namespace borough
void saveGame(const string& file, const World& w, const Campaign& g, const ViewState& v) {
    auto dir = utf8Path(file).parent_path();
    if (!dir.empty())
        filesystem::create_directories(dir);
    ostringstream gen;
    gen << w.rng;
    string title = g.leaders.at(g.hero).name + "    /    " + to_string(w.day) + "." +
                   to_string(w.month) + "." + to_string(w.year);
    J data = {{"version", 25},{"creation",g.workshop.source},{"chapter26",g.workshop.node},{"base26",g.workshop.base},{"event26",g.workshop.alert},
              {"legends",g.book},
              {"passage",g.passage},
              {"council", g.council},
              {"steel", g.steel},
              {"trek", g.trek},
              {"oath", g.oathbook},
              {"domain", g.domain},
              {"discovery", g.atlas},
              {"adventure", g.road},
              {"faith", g.church},
              {"ocean", g.ocean},
              {"commerce", g.exchangeHouse},
              {"staff", g.staff},
              {"orders", g.orders},
              {"bloodline", g.bloodline},
              {"civic", g.civic},
              {"freight", g.freight},
              {"second", g.second},
              {"commandSecond", g.commandSecond},
              {"clash", g.clash},
              {"palisades", g.palisades},
              {"wards", g.wards},
              {"line", g.line},
              {"leaders", g.leaders},
              {"operations", g.ops},
              {"title", title},
              {"world", w},
              {"campaign", g},
              {"view", v},
              {"rng", gen.str()}};
    data["seal"] = fingerprint(data);
    string tmp = file + ".tmp";
    ofstream out(utf8Path(tmp));
    out.exceptions(ios::badbit | ios::failbit);
    out << data;
    out.close();
    if (filesystem::exists(utf8Path(file))) {
        auto old = J::parse(ifstream(utf8Path(file)), nullptr, false);
        if (old.is_object() && old.contains("version") &&
            (old["version"] == 5 || old["version"] == 6 || old["version"] == 7 ||
             old["version"] == 8 || old["version"] == 9 || old["version"] == 10 ||
             old["version"] == 11 || old["version"] == 12 || old["version"] == 13 ||
             old["version"] == 14 || old["version"] == 15 || old["version"] == 16 ||
             old["version"] == 17 || old["version"] == 18 || old["version"] == 19 ||
             old["version"] == 20 || old["version"] == 21 || old["version"] == 22 || old["version"] == 23 || old["version"] == 24)) {
            auto name = file + ".v" + old["version"].dump();
            if (!filesystem::exists(utf8Path(name)))
                filesystem::copy_file(utf8Path(file), utf8Path(name));
        }
        if (intact(old)) {
            auto backup = utf8Path(file + ".bak.tmp");
            filesystem::copy_file(utf8Path(file), backup,
                                  filesystem::copy_options::overwrite_existing);
            filesystem::rename(backup, utf8Path(file + ".bak"));
        }
    }
    filesystem::rename(utf8Path(tmp), utf8Path(file));
}
string slotTitle(const string& file) {
    ifstream in(utf8Path(file));
    if (!in)
        return "";
    try {
        return J::parse(in).at("title").get<string>();
    } catch (...) {
        return "Ошибка чтения";
    }
}
void loadGame(const string& file, World& w, Campaign& g, ViewState& v) {
    auto data = J::parse(ifstream(utf8Path(file)));
    auto check = [](bool pass) {
        if (!pass)
            throw runtime_error("Сохранение повреждено");
    };
    check(data.at("version") == 5 || data.at("version") == 6 || data.at("version") == 7 ||
          data.at("version") == 8 || data.at("version") == 9 || data.at("version") == 10 ||
          data.at("version") == 11 || data.at("version") == 12 || data.at("version") == 13 ||
          data.at("version") == 14 || data.at("version") == 15 || data.at("version") == 16 ||
          data.at("version") == 17 || data.at("version") == 18 || data.at("version") == 19 ||
          data.at("version") == 20 || data.at("version") == 21 || data.at("version") == 22 || data.at("version") == 23 || data.at("version") == 24 || data.at("version") == 25);
    if (data.contains("seal") || data.at("version") >= 19)
        check(intact(data));
    unsigned key = data.at("campaign").at("key");
    Campaign temp(key);
    World world(key);
    data.at("world").get_to(world);
    data.at("campaign").get_to(temp);
    if (data.at("version") >= 6) {
        data.at("operations").get_to(temp.ops);
        for (auto& f : temp.ops.army) {
            check(f.pos >= 0 && f.pos <= 60 && f.training >= -1 && f.training < 5);
            for (int n : f.men)
                check(n >= 0 && n <= tactics::limit);
            for (int x : f.xp)
                check(x >= 0 && x <= 200);
        }
        for (auto& c : temp.ops.columns) {
            check(c.side >= 0 && c.side < 6 && c.kind >= 0 &&
                  c.kind <= (data.at("version") >= 9 ? 3 : 2) && c.from > 0 && c.from <= 60 &&
                  c.duration > 0 && c.type >= 0 && c.type < (c.kind == 2 ? 3 : 5));
            for (int id : c.route)
                check(id > 0 && id <= 60);
        }
    }
    if (data.at("version") >= 6)
        for (int i = 0; i < 6; i++) {
            auto& f = temp.ops.army[i];
            check(f.food >= 0 && f.food <= 60 && (!world.states.at(i).capital || f.pos > 0));
        }
    auto view = data.at("view").get<ViewState>();
    istringstream gen(data.at("rng").get<string>());
    gen >> world.rng;
    check(!gen.fail());
    check(world.states.size() == 6 && world.lands.size() == 60 && temp.towns.size() == 60 &&
          world.month >= 1 && world.month <= 12 && world.day >= 1 && world.day <= world.days());
    check(view.selected >= 1 && view.selected <= 60 && view.speed >= 1 && view.speed <= 5 &&
          view.zoom >= 1 && view.zoom <= 3 && abs(view.x) < 4000 && abs(view.y) < 4000 &&
          view.fraction >= 0 && view.fraction < 10);
    check(temp.hero >= 0 && temp.hero < 12 && temp.hero / 2 == temp.player && temp.enemy >= 0 &&
          temp.enemy < 6 && temp.enemy != temp.player && temp.site >= 0 && temp.site < 60 &&
          temp.event >= -1 && temp.event < int(temp.stories.size()));
    check(temp.court.size() >= 36 && temp.steward >= -1 && temp.steward < int(temp.court.size()) &&
          temp.b.land >= 0 && temp.b.land <= 60 && temp.b.order >= 0 && temp.b.order < 3 &&
          temp.b.enemyOrder >= 0 && temp.b.enemyOrder < 3);
    for (auto& n : temp.court)
        check(n.house >= 0 && n.house < 12 && n.realm >= 0 && n.realm < 6 && n.spouse >= -1 &&
              n.spouse < int(temp.court.size()) && n.parent >= -1 &&
              n.parent < int(temp.court.size()) && n.job >= -1 && n.job < 3);
    for (auto& f : world.states)
        check(f.capital >= 0 && f.capital <= 60);
    for (auto id : temp.held)
        check(id > 0 && id <= 60);
    for (auto id : temp.lost)
        check(id > 0 && id <= 60);
    for (auto& e : temp.pending)
        check(e.site >= 0 && e.site < 60);
    for (int i = 0; i < 60; i++) {
        auto& p = world.lands[i];
        check(p.owner >= 0 && p.owner < 6 && p.id == i + 1 && temp.towns[i].project >= -1 &&
              temp.towns[i].project < 3);
    }
    for (int i = 0; i < 61; i++)
        copy_n(g.near[i], 61, temp.near[i]);
    if (data.at("version") == 5)
        temp.deploy(world);
    if (data.at("version") >= 7) {
        data.at("line").get_to(temp.line);
        data.at("leaders").get_to(temp.leaders);
        auto& z = temp.line;
        int n = temp.court.size();
        check(temp.leaders.size() == 12 && z.people.size() == temp.court.size() &&
              z.history.size() <= 12);
        check(z.target >= -1 && z.target < n && z.conspirator >= -1 && z.conspirator < n);
        for (int a = 0; a < 6; a++)
            check(temp.living(z.throne[a]) && temp.court[z.throne[a]].realm == a &&
                  z.choices[a] >= -1 && z.choices[a] < n);
        for (auto& s : z.people)
            check(s.land >= 0 && s.land <= 60 && s.illness >= -1 && s.illness < 3 &&
                  s.parent2 >= -1 && s.parent2 < n && s.office >= -1 && s.office < 5);
        for (auto& d : z.place)
            check(d.illness >= -1 && d.illness < 3);
        temp.refresh(world);
    } else
        temp.initLine(world);
    if (data.at("version") >= 8) {
        check(data.at("wards").is_array() && data.at("wards").size() == 60);
        for (const auto& ward : data.at("wards"))
            check(ward.at("lots").is_array() && ward.at("lots").size() == borough::cells);
        data.at("wards").get_to(temp.wards);
        for (auto& ward : temp.wards)
            check(borough::valid(ward, temp.plans));
    }
    if (data.at("version") >= 9) {
        data.at("second").get_to(temp.second);
        data.at("commandSecond").get_to(temp.commandSecond);
        data.at("clash").get_to(temp.clash);
        check(data.at("palisades").size() == 60);
        data.at("palisades").get_to(temp.palisades);
        auto& f = temp.second;
        auto& state = temp.clash;
        check(f.pos >= 0 && f.pos <= 60 && f.food >= 0 && f.food <= 60 && f.training == -1);
        for (int n : f.men)
            check(n >= 0 && n <= tactics::limit);
        for (int n : f.xp)
            check(n >= 0 && n <= 200);
        check((f.pos > 0) == (temp.fieldSize(temp.player, true) > 0) &&
              (!temp.commandSecond || f.pos));
        int count = 0;
        for (auto& c : temp.ops.columns)
            if (c.kind == 3)
                check(f.pos && c.side == temp.player && c.type <= 1 &&
                      (c.route.empty() || ++count == 1));
        check(state.selected >= 0 && state.selected <= 3 && state.method >= 0 &&
              state.method <= 2 && state.wall >= 0 && state.wall <= 100 && state.stores >= 0 &&
              state.stores <= 19 && state.clock >= 0 && state.clock < 1 && state.ladders >= 0 &&
              state.ladders <= 120 && state.watch >= 0 && state.watch < 100);
        if (temp.b.land) {
            check(temp.b.step >= 0 && temp.b.step <= 100 && temp.b.time >= 0 && temp.b.time < 120);
            check(temp.b.attacker == temp.player || temp.b.attacker == temp.enemy);
            for (int i : {temp.player, temp.enemy}) {
                auto& side = state.sides[i];
                check(side.corps >= 0 && side.corps <= 2 &&
                      (side.corps != 1 || (i == temp.player && f.pos)));
                int alive = 0;
                for (auto& wing : side.wings) {
                    check(wing.order >= 0 && wing.order < 3 && wing.fatigue >= 0 &&
                          wing.fatigue <= 100 && wing.morale >= 0 && wing.morale <= 100 &&
                          wing.initial >= 0 && wing.initial <= tactics::limit);
                    for (int n : wing.ranks)
                        check(n >= 0 && n <= tactics::limit);
                    check(wing.count() <= wing.initial);
                    alive += wing.count();
                }
                check(alive == temp.b.men[i] && alive <= temp.b.initial[i] &&
                      temp.b.initial[i] <= tactics::limit && temp.b.spirit[i] >= 0 &&
                      temp.b.spirit[i] <= 100);
            }
        }
    } else if (temp.b.land) {
        for (int i : {temp.player, temp.enemy})
            temp.deployWings(i);
    }
    if (data.at("version") >= 10) {
        check(data.at("civic").is_array() && data.at("civic").size() == 60);
        data.at("civic").get_to(temp.civic);
        for (auto& c : temp.civic) {
            for (int value : {c.hunger, c.crime, c.tension, c.revolt})
                check(value >= 0 && value <= 100);
            check(c.watch >= 0 && c.relief >= 0 && c.rank >= 0 && c.rank <= 2);
        }
        check(data.at("freight").is_array() && data.at("freight").size() <= 60);
        data.at("freight").get_to(temp.freight);
        for (auto& f : temp.freight)
            check(f.from >= 0 && f.from < 60 && f.to >= 0 && f.to < 60 && f.from != f.to &&
                  f.good >= 0 && f.good < 3 && f.units > 0 && f.units <= 8 && f.left > 0 &&
                  f.left <= f.days && f.days <= 11);
        temp.refresh(world);
    }
    if (data.at("version") >= 11) {
        auto& b = temp.bloodline;
        auto& src = data.at("bloodline");
        for (auto name : {"wars", "spy", "feasts"})
            check(src.at(name).size() == 6);
        src.get_to(b);
        int n = temp.court.size();
        check(b.people.size() == temp.court.size());
        for (auto& p : b.people)
            check(p.school >= -1 && p.school < 5 && p.nature >= 0 && p.nature < 6 && p.goal >= 0 &&
                  p.goal < 4 && p.health >= 0 && p.health <= 100 && p.strain >= 0 &&
                  p.strain <= 100 && p.claim >= 0 && p.claim <= 100 && p.graduation >= 0 &&
                  (p.graduation == 0 || p.school >= 0));
        for (auto& c : b.wars)
            check(c.rival >= -1 && c.rival < n && c.land >= 0 && c.land <= 60 &&
                  (c.rival < 0 || c.land > 0) && c.policy >= 0 && c.policy <= 2);
        for (auto& pair : b.bonds)
            check(pair.first >= 0 && pair.first < pair.second && pair.second < n &&
                  abs(pair.affection) <= 100);
        for (auto& e : b.book)
            check(e.kind >= 0 && e.kind < int(temp.rites.size()) && e.realm >= 0 && e.realm < 6 &&
                  e.who >= 0 && e.who < n && e.other >= -1 && e.other < n && e.sovereign >= 0 &&
                  e.sovereign < n);
        temp.refresh(world);
    } else
        temp.kinInit(world, true);
    if (data.at("version") >= 12) {
        auto& m = temp.orders;
        auto& staff = temp.staff;
        data.at("orders").get_to(m);
        data.at("staff").get_to(staff);
        check(staff.officers.size() == temp.court.size() && m.machine >= 0 && m.machine <= 5 &&
              m.tower >= 0 && m.tower <= 100 && m.movement >= 0 && m.movement <= 160 &&
              m.width >= 0 && m.width <= 24 && m.relief >= 0 && m.relief <= 6 && m.woods >= 0 &&
              m.woods <= 20 && (!temp.b.land || m.width >= 8));
        for (int i = 0; i < int(staff.officers.size()); ++i) {
            auto& v = staff.officers[i];
            check(v.soldier == i && v.jailer >= -1 && v.jailer < 6 && v.xp >= 0 && v.xp <= 210 &&
                  v.wins >= 0 && v.wins < 100000);
        }
        for (int a = 0; a < 6; ++a) {
            int j = staff.commander[a];
            check(j >= -1 && j < int(temp.court.size()) && (j < 0 || temp.court[j].realm == a));
            check(temp.troops[a] >= 0 && temp.troops[a] <= tactics::limit);
            for (int n : staff.cells[a])
                check(n >= 0 && n < 10000000);
            for (auto& u : m.bands[a])
                check(abs(u.x) <= 40 && abs(u.z) <= 40 && abs(u.fromX) <= 40 &&
                      abs(u.fromZ) <= 40 && abs(u.goalX) <= 40 && abs(u.goalZ) <= 40 &&
                      u.mode >= 0 && u.mode <= 4 && u.shape >= 0 && u.shape <= 3 &&
                      u.target >= -1 && u.target <= 2);
        }
    } else {
        temp.rollCall();
        if (temp.b.land) {
            temp.setField(world);
            temp.orders.movement = int(temp.b.time / .8 + 1e-8);
        }
    }
    if (data.at("version") >= 13) {
        auto& net = temp.exchangeHouse;
        data.at("commerce").get_to(net);
        for (auto& m : net.markets) {
            check(m.shop >= -1 && m.shop < int(temp.recipes.size()) && m.port >= 0 && m.port <= 2 &&
                  m.level >= 0 && m.level <= 3);
            for (int n : m.stock)
                check(n >= 0 && n <= 100);
        }
        for (auto& a : net.banks) {
            check(a.debt >= 0 && a.debt <= 900 && a.arrears >= 0 && a.arrears <= 3 &&
                  a.tariff >= 0 && a.tariff <= 20 && a.inflation >= 0 && a.inflation <= 60 &&
                  a.corruption >= 0 && a.corruption <= 40 && a.patron >= 0 && a.patron < 3);
            check(a.lines.size() <= 4 && a.history.size() <= 24 && a.opening >= 0 &&
                  a.opening < 1000000000000LL);
            for (auto& t : a.lines)
                check(t.from >= 0 && t.from < 60 && t.to >= 0 && t.to < 60 && t.to != t.from &&
                      t.partner >= 0 && t.partner < 6 && t.good >= 0 && t.good < trade::Count &&
                      t.carrier >= 0 && t.carrier < 3 && t.left > 0 && t.left <= t.days &&
                      t.days <= 180 && t.units > 0 && t.units <= 16 && t.cost >= 0 &&
                      t.cost < 100000 && t.duty >= 0 && t.duty <= t.cost);
        }
        for (int n : net.share)
            check(n > 0 && n < 10000000);
    } else
        temp.openMarkets(world);
    if (data.at("version") >= 25) {
        auto body = data.at("creation").get<string>();
        if (!body.empty()) {
            auto& current = temp.workshop;
            current = studio::compile({body});
            current.node = data.at("chapter26");
            current.base = data.at("base26");
            current.alert = data.at("event26");
            check(current.node >= -1 && current.node < int(current.project->nodes.size()) &&
                  current.base >= 0 && current.base <= 100000000);
            studio::rebind(temp,world);
        }
    }
    if (data.at("version") >= 14) {
        data.at("ocean").get_to(temp.ocean);
        auto& net = temp.ocean;
        auto& b = net.clash;
        auto hull = [&](auto& h, bool combat) {
            check(h.kind >= 0 && h.kind < (combat ? 6 : 5));
            auto& d = temp.designs[h.kind];
            check(h.hp >= (combat ? 0 : 1) && h.hp <= d.hull * (h.kind == 5 ? 3 : 1) &&
                  h.crew >= 1 && h.crew <= d.crew && h.xp >= 0 && h.xp <= 160);
        };
        for (auto& p : net.islands)
            check(p.owner >= -1 && p.owner <= 8 && p.population >= 0 && p.population <= 1200 &&
                  p.goods >= 0 && p.goods <= 60 && p.fort >= 0 && p.fort <= 3 && p.resource >= 0 &&
                  p.resource < trade::Count);
        for (auto& f : net.fleets) {
            check(f.boats.size() <= 8 && f.admiral >= 0 && f.admiral <= 1 && f.target >= -1 &&
                  f.target < 60 && f.build >= -1 && f.build < 5 && f.reserve >= 0 &&
                  f.reserve <= 200 && f.mission >= 0 && f.mission <= 3);
            for (auto& h : f.boats)
                hull(h, false);
            for (int n : f.fame)
                check(n >= 0 && n <= 250);
        }
        check(b.place >= -1 && b.place < 60 && b.attacker >= 0 && b.attacker < 9 &&
              b.defender >= 0 && b.defender < 9 && b.attacker != b.defender && b.steps >= 0 &&
              b.steps <= 1200 && b.units.size() <= 17 && b.result >= -1 && b.result <= 1);
        if (b.active())
            check(!b.units.empty() && (b.attacker == temp.player || b.defender == temp.player));
        for (auto& u : b.units) {
            hull(u.boat, true);
            check(u.side >= 0 && u.side <= 1 && u.aim >= -1 && u.aim < int(b.units.size()) &&
                  u.victim >= -1 && u.victim < int(b.units.size()) && abs(u.x) < 100 &&
                  abs(u.z) < 100 && abs(u.dx) < 100 && abs(u.dz) < 100 && abs(u.bearing) < 10000 &&
                  u.order >= 0 && u.order <= sea::Hold && u.effect >= 0 && u.effect <= 6);
        }
    } else
        temp.chart(world);
    if (data.at("version") >= 15) {
        auto& faith = data.at("faith");
        check(faith.at("places").size() == 120 && faith.at("synods").size() == 6);
        faith.get_to(temp.church);
        check(temp.validFaith());
        for (int i = 0; i < 6; i++)
            world.states[i].faith = temp.creeds[temp.church.synods[i].rite].name;
    } else
        temp.initFaith(world);
    temp.initAtlas();
    if (data.at("version") >= 18) {
        data.at("domain").get_to(temp.domain);
        check(temp.domain.valid());
    }
    if (data.at("version") >= 17) {
        data.at("discovery").get_to(temp.atlas);
        check(temp.validAtlas());
    }
    if (data.at("version") >= 16) {
        data.at("adventure").get_to(temp.road);
        auto& h = temp.road;
        check(h.valid() && (!h.served || temp.b.land) && (!h.trial || h.mode == quest::TownWalk));
        if (h.mode == quest::Front)
            check(h.served && temp.b.land && !temp.clash.siege && h.place == temp.b.land - 1);
        if (h.mode == quest::TownWalk)
            check(!temp.b.land && !temp.ocean.clash.active());
    }
    if (data.at("version") >= 19) {
        auto& o = data.at("oath");
        check(o.at("houses").size() == 9 && o.at("choices").size() == 6 &&
              o.at("earned").size() == 50);
        o.get_to(temp.oathbook);
        check(temp.oathbook.valid());
    } else {
        for (auto& d : temp.domain.towns)
            for (auto& b : d.lots)
                if (b.kind > 1 && b.ready)
                    temp.oathbook.projects++;
    }
    if (data.at("version") >= 21) {
        auto& s = data.at("steel");
        check(s.at("selected").size() == 5 && s.at("line").size() == 192 &&
              s.at("fire").size() == 7 && s.at("masonry").size() == 7 &&
              s.at("durability").size() == 143 && s.at("grade").size() == 143 &&
              s.at("wounds").size() == 4);
        s.get_to(temp.steel);
        check(temp.steel.valid());
    } else if (temp.clash.siege)
        temp.steel.masonry[3] = temp.clash.wall;
    if (data.at("version") >= 20) {
        auto& trek = data.at("trek");
        check(trek.at("affinity").size() == ashen::residents &&
              trek.at("lastHelp").size() == ashen::residents);
        trek.get_to(temp.trek);
        check(temp.trek.valid());
    }
    if (data.at("version") >= 22) {
        auto& table = data.at("council");
        check(table.at("kin").size() <= 100000 && table.at("head").size() == 9 &&
              table.at("heir").size() == 9 && table.at("realm").size() == 16 &&
              table.at("district").size() == 240 && table.at("pacts").size() <= 120);
        for (auto& c : table.at("realm"))
            check(c.at("laws").size() == 10 && c.at("seats").size() == 7 &&
                  c.at("trust").size() == 7 && c.at("history").size() <= 36);
        for (auto& d : table.at("district"))
            check(d.at("people").size() == 7);
        table.get_to(temp.council);
        check(temp.council.valid());
    } else
        temp.census(world);
    if (data.at("version") >= 23) {
        auto& p = data.at("passage");
        check(p.at("land").size()==240 && p.at("battle").size()<=100 && p.at("crew").size()==12);
        for (auto k : {"funds","hold","holyUntil","squad"}) check(p.at(k).size()==6);
        p.get_to(temp.passage);
        check(temp.passage.valid());
        temp.passage.stream();
    } else temp.passage.init(key);
    if (data.at("version") >= 24) {
        auto& book = data.at("legends");
        check(book.at("pages").size() <= 512 && book.at("bonds").size()==24 &&
              book.at("outcomes").size()==5 && book.at("social").size()==7 &&
              book.at("favor").size()==6 && book.at("ranks").size()==12 &&
              book.at("made").size()==12 && book.at("found").size()==50 &&
              book.at("history").size()==4 && book.at("bag").size()==12);
        book.get_to(temp.book);
        check(temp.book.valid());
    }
    if(temp.workshop.project) studio::rebind(temp,world);
    w = std::move(world);
    g = std::move(temp);
    v = view;
}
