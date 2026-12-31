#include "steel.hpp"
#include "studio.hpp"
#pragma once
#include "living.hpp"
#include "reborn.hpp"
#include "world.hpp"
#include "discovery.hpp"
#include "borough.hpp"
#include "civic.hpp"
#include "blood.hpp"
#include "command.hpp"
#include "commerce.hpp"
#include "sea.hpp"
#include "faith.hpp"
#include "adventure.hpp"
#include <array>
struct Leader {
    std::string name, title;
    int power, gold, troops, age;
    std::string trait, talent;
    std::array<int, 5> skills;
};
struct Choice {
    std::string label;
    int gold, loyalty, troops, stress, future;
};
struct Story {
    std::string title, body;
    Choice options[2];
    std::vector<int> months;
};
struct Battle {
    int land = 0, attacker = 0, order = 0, step = 0, enemyOrder = 0;
    std::array<int, 6> men{}, initial{}, spirit{100, 100, 100, 100, 100, 100};
    double time = 0;
};
struct Town {
    std::string name;
    std::array<int, 3> stock, level{}, net{};
    int project = -1, due = 0, ruin = 0, revenue = 0;
};
struct Promise {
    int due, site, effect;
    std::string title;
};
struct Noble {
    std::string name;
    int realm, house, born, sex, spouse = -1, parent = -1, job = -1, due = 0, birth = 0;
};
struct Relations {
    int opinion = 0, pact = 0, peace = 0, conflict = 0, offer = 0;
};
struct Unit {
    std::string name;
    int price, wage, power;
};
struct Column {
    int side = 0, kind = 0, type = 0, from = 0, duration = 0, left = 0;
    std::vector<int> route;
};
struct Force {
    std::array<int, 5> men{}, xp{};
    int pos = 0, food = 40, training = -1, until = 0;
};
struct Wing {
    std::array<int, 5> ranks{};
    int initial = 0, order = 1, fatigue = 0, morale = 100;
    int count() const;
};
struct Front {
    std::array<Wing, 3> wings{};
    int corps = 0; // 0 main, 1 second, 2 town guard
};
struct Engagement {
    std::array<Front, 6> sides{};
    int selected = 3, wall = 0, stores = 0, method = 0, watch = 0, ladders = 0;
    bool siege = false;
    double clock = 0;
};
struct Operations {
    std::array<Force, 6> army{};
    std::vector<Column> columns;
    std::array<int, 60> muster{};
    int cargo = -1, notice = 0;
};
struct Illness {
    std::string name;
    int days, loss, fatal, spread, penalty;
};
struct Climate {
    int degrees = 0, snow = 0, kind = 0;
    std::string name;
    int wind = 0;
    bool storm = false, mist = false;
};
struct Soul {
    int died = -1, illness = -1, recovery = 0, immune = 0, regard = 55, grudge = 0, parent2 = -1,
        office = -1, land = 0;
    std::string memory, cause;
};
struct District {
    int illness = -1, until = 0, immune = 0, lockdown = 0, toll = 0;
};
struct Lineage {
    std::vector<Soul> people;
    std::array<int, 6> throne{}, choices{-1, -1, -1, -1, -1, -1}, reign{};
    std::array<District, 60> place{};
    int nextPlague = 0, medicine = 0, nextPlot = 0, target = -1, due = 0, plot = 0, alarm = 0,
        conspirator = -1, threat = 0;
    int casualties = 0, lastLoss = 0, expenses = 0;
    long long opening = 0;
    std::vector<long long> history;
    std::string herald;
};
#include "oath.hpp"
#include "nations.hpp"
#include "horizon.hpp"
#include "legends.hpp"
struct Campaign {
    studio::Session workshop;
    diet::Politics council;
    blue::Passage passage;
    lore::Book book;
    void census(const World&);
    void parliament(World&);
    bool introduce(World&,int,int);
    bool negotiate(World&,int,int,int);
    bool lobby(World&,int);
    bool audience(World&,int,int);
    bool charterState(World&,int,int,int,const std::string&);
    int sovereign(const World&,int)const;
    int inhabitants(const World&,int)const;
    std::string nationName(const World&,int)const;
    int acceptance(const World&,int,int,int)const;
    void upheaval(World&,int,int);
    oath::Record oathbook;
    ashen::Trek trek;
    forge::State steel;
    bool outfit(World&,int,int,int);
    bool muster(World&,bool);
    void duelLines();
    void beginOath(World&,int,const oath::Rules&,int,int);
    void tally(const World&);
    void reign(World&);
    bool verdict(World&,int);
    int objective(const World&) const;
    std::array<int,10> feats(const World&) const;
    age::Atlas atlas;
    crown::Domain domain;
    bool buildLot(World&,int,int,int);
    bool sortie(World&,int,int);
    bool levyAbroad(World&,int);
    void frontier(World&);
    std::vector<age::Tech> tree;
    std::vector<std::string> names18, nations18, wonders18, jobs18;
    void initAtlas();
    bool discover(World&, int, age::Work, int = 0, int = 0);
    void exploreAI(World&, int);
    void progress(World&);
    bool validAtlas() const;
    int urban(const World&, int) const;
    std::array<int, 3> classes(const World&, int) const;
    int science(const World&, int) const;
    std::string ageGate(const World&, int) const;
    bool knows(int a, int tech) const {
        return a >= 0 && a < 6 && atlas.nation[a].known[tech];
    }
    bool owns(int a, int k) const {
        return a >= 0 && a < 6 && atlas.wonders[k] == a + 1;
    }
    quest::Story road;
    std::vector<quest::Weapon> weapons;
    std::vector<std::string> gearNames, skillNames;
    bool adventure(World&, quest::Act, int arg = 0);
    int gearPrice(const World&, int) const;
    void stride(World&, quest::Input, double);
    void heroDay(World&);
    void battlefieldReward(World&, bool);
    void heroStep(World&, quest::Input, double);
    void formation(int, int, std::vector<quest::Fighter>&) const;
    int contact(const World&, double) const;
    int contract(const World&) const;
    faith::Archive church;
    std::vector<faith::Rite> creeds;
    std::vector<faith::Study> studies;
    void initFaith(World&);
    bool validFaith() const;
    int patron(const World&, int) const;
    int foundations(int, int) const;
    void faithMonth(World&);
    void faithAI(World&, int);
    void holyPeace(World&, int, bool);
    void bless(World&, int, int);
    bool ritual(World&, int, faith::Action, int value = 0);
    sea::Ocean ocean;
    std::vector<sea::Design> designs;
    std::vector<std::string> islandNames, kingdoms;
    void chart(const World&);
    int berth(const World&, int) const;
    long long& chest(World&, int);
    bool shipwright(World&, int, int);
    bool hands(World&, int, int, int);
    bool bastion(World&, int, int);
    bool sail(World&, int, int, int);
    void maritime(World&);
    void oceanAI(World&, int);
    sea::Engagement engage(int, int, int) const;
    void finishSea(World&, sea::Engagement&);
    void arrival(World&, int);
    int islandsOf(int) const;
    trade::Network exchangeHouse;
    std::vector<trade::Ware> wares;
    std::vector<trade::Recipe> recipes;
    void openMarkets(const World&);
    int stock(int i, int k) const;
    int& stock(int i, int k);
    bool coastal(const World&, int) const;
    bool closed(const World&, int, int, bool sea = false) const;
    bool treaty(World&, int, int, int);
    bool borrow(World&, int, bool);
    bool invest(World&, int, int, int);
    void craftGoods(World&, int);
    int localBid(const World&, int, int, int) const;
    trade::Estimate estimate(const World&, int, const trade::Route&) const;
    bool send(World&, int, trade::Route);
    void traffic(World&);
    void clearing(World&);
    void merchants(World&, int);
    int burden(const World&, int) const;

    tactics::FieldOrders orders;
    tactics::Staff staff;
    void rollCall();
    void summon(const World&, int);
    bool available(const World&, int, int) const;
    bool appointGeneral(const World&, int, int);
    int lead(int) const;
    bool ransom(World&, int, int, int officer = -1);
    void honours(World&, int);
    void setField(const World&);
    bool direct(int, int, double = 0, double = 0, int = -1);
    void advanceFront();
    int opponent(int, int) const;
    blood::Legacy bloodline;
    std::vector<std::string> natures, goals, schools, rites;
    void kinInit(const World&, bool);
    void kinGrow();
    void kinDay(World&);
    int affection(int, int) const;
    void bond(int, int, int);
    void record(const World&, int, int, int, std::string, int other = -1);
    bool educate(World&, int, int, int);
    bool meet(World&, int, int);
    bool spy(World&, int);
    bool challenge(World&, int, int);
    bool respond(World&, int, int);
    void civilDay(World&, int);
    bool related(int, int) const;
    void wedding(const World&, int, int);
    std::array<Civic, 60> civic{};
    std::vector<Freight> freight;
    enum Policy { Bread, Watch, Amnesty };
    bool decree(World&, int side, int index, Policy);
    void civicDay(World&);
    void dispatch(World&);
    street::Scene streetView(const World&, int index, double hour) const;
    std::vector<borough::Plan> plans;
    std::array<borough::Ward, 60> wards;
    void foundWards();
    void workSites(World&);
    void runWard(World&, int);
    borough::Report inspectWard(const World&, int) const;
    std::string checkBuild(const World&, int, int, int, int) const;
    std::string develop(World&, int, int, int, int);
    bool staffSite(const World&, int, int, int);
    bool hasClinic(int) const;
    void governor(World&, int);

    Lineage line;
    std::vector<Illness> diseases;
    void initLine(World&);
    void growLine();
    void refresh(World&);
    void seasons(World&);
    Climate climate(const World&, int) const;
    int age(const World&, int) const;
    int next(int) const;
    int office(int) const;
    int overhead() const;
    int income(const World&) const;
    int revenue(const World&, int) const;
    int plotChance() const;
    bool scheme(World&, int, int);
    bool appointRole(World&, int, int);
    bool grant(World&, int, int);
    bool nominate(World&, int);
    void remember(int, int, std::string);
    bool contain(World&, int);
    bool cure(World&);
    bool outbreak(World&, int, int);
    void demise(World&, int, std::string);
    void enthrone(World&, int, int);
    void account(World&);
    int baron(int) const;
    bool living(int i) const {
        return i >= 0 && i < int(line.people.size()) && line.people[i].died < 0;
    }

    Operations ops;
    Force second;
    std::array<bool, 60> palisades{};
    bool fortify(World&, int, int side = -1);
    bool commandSecond = false;
    Engagement clash;
    int fieldSize(int side, bool extra = false) const;
    bool splitArmy(World&);
    bool mergeArmy(World&);
    bool marchingSecond() const;
    void issue(int);
    void deployWings(int);
    void siegeTick(World&);
    void exchange(World&);
    void resolve(World&);
    void dismissSecond();
    bool fort(const World&, int) const;
    const Force& participant(int) const;

    std::vector<Unit> units;
    void deploy(const World&);
    void sync(int);
    int wagesFor(int) const;
    int quote(int) const;

    bool moving(int) const;
    int incoming(int side = -1) const;
    bool muster(World&, int, int, int);
    int proceeds(const World&, int, int) const;
    std::vector<int> path(const World&, int, int, int) const;
    bool march(World&, int, int, bool extra = false);
    int travelDays(const World&, int) const;
    void leg(const World&, Column&) const;
    bool hire(World&, int, int);
    bool drill(World&, int);
    bool promote(World&, int);
    bool caravan(World&, int, int);
    void advance(World&);
    void aggression(World&);

    unsigned key = 0;
    std::vector<Noble> court;
    std::vector<std::string> houses, letters;
    std::array<Relations, 36> ties{};
    Relations& link(int a, int b) {
        return ties[std::min(a, b) * 6 + std::max(a, b)];
    }
    std::vector<int> held, lost;
    int offer = 0, deadline = 0, begin = 0, enemyStart = 0, ownStart = 0, victor = 0, steward = -1,
        revision = 0;
    int count(const World&, int) const;
    std::vector<int> options(const World&) const;
    int limit(const World&) const;
    std::array<int, 12> trust{};
    int banquet = 0;
    bool feast(World&);
    bool sign(World&, std::vector<int>);
    void transfer(World&, int, int);
    void politics(World&);
    void terms(World&);
    void letter(const World&, int, int, std::string);
    bool message(World&, int, int);
    bool train(World&, int, int);
    bool marry(World&, int, int);
    bool appoint(World&, int);
    void family(World&);
    void founding();
    bool busy(int) const;
    int ruler(int a) const {
        return a == player ? hero : a * 2;
    }
    int job() const {
        return steward < 0 || trust[court[steward].house] < 30 ? -1 : court[steward].job;
    }

    std::vector<Town> towns;
    std::vector<Promise> pending;
    std::vector<int> seen;
    std::array<int, 3> goods{};
    int stress = 0, glory = 0;
    std::array<int, 6> fees{}, wages{}, starved{};
    int price(const World&, int, int, int extra = 0) const;
    int flow(const World&, int, int) const;
    bool trade(World&, int, int, bool);
    bool build(World&, int, int);
    void settle(World&);
    void daily(World&);
    int tension(const Choice&) const;
    int prestige(const Choice&) const;

    std::vector<Leader> leaders;
    std::vector<Story> stories;
    std::vector<std::string> log;
    bool near[61][61]{};
    int hero = 0, player = 0, enemy = 1;
    std::array<int, 6> troops{120, 120, 120, 120, 120, 120};
    int truce = 0, nextEvent = 12, event = -1, site = 0, last = -1, raid = 0, ready = 0;
    bool war = false, finished = false;
    Battle b;
    std::string report;
    Campaign(unsigned seed = 847);

    int marchCost() const {
        return hero == 3 ? 25 : 45;
    }
    int buildCost(int level, int side) const {
        return 75 + 45 * level - (side == player && job() == 1 ? 15 : 0) -
               (side == player && hero == 11 ? 25 : 0);
    }
    int response() const {
        return 3 + leaders[hero].skills[3] / 5 + (hero == 7 ? 2 : 0);
    }
    bool captured = false;
    int oldOwner = -1;

    int peaceCost() const {
        return 116 - (hero == 6 ? 35 : 0) - 2 * leaders[hero].skills[0];
    }
    void start(World&, int);
    void note(const World&, std::string);
    bool border(const World&, int, int) const;
    bool declare(World&, int target = -1, bool incomingWar = false);

    bool recruit(World&, int);
    void day(World&);
    bool choose(World&, int);
    bool invade(World&, int, int, int corps = -1);
    void fight(World&, double);
    void finish(World&, int);
};

struct ViewState {
    int selected = 1, speed = 1;
    double zoom = 1, x = 0, y = 0, fraction = 0;
    bool terrain = false;
};
void saveGame(const std::string&, const World&, const Campaign&, const ViewState&);
void loadGame(const std::string&, World&, Campaign&, ViewState&);
std::string slotTitle(const std::string&);
