#include "campaign.hpp"
#include <iostream>
#include <fstream>
#include <chrono>
#include <numeric>
#include <algorithm>
#include <stdexcept>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include <stb_image.h>
using namespace std;
#define check(x) verify((x), __LINE__)
void verify(bool ok, int line) {
    if (!ok)
        throw runtime_error("Century invariant " + to_string(line));
}
int main(int argc, char** argv) {
    unsigned seed = argc > 1 ? stoul(argv[1]) : 847;
    int hero = argc > 2 ? stoi(argv[2]) : 0;
    int years = argc > 4 ? stoi(argv[4]) : 100;
    World w(seed);
    Campaign g(seed);
    g.start(w, hero);
    g.beginOath(w, 0, {}, 0, 60);
    g.ocean.charter = true;
    int width, height, channels;
    auto pixels = stbi_load("assets/regions.png", &width, &height, &channels, 1);
    check(pixels != nullptr);
    for (int y = 1; y < height; y++)
        for (int x = 1; x < width; x++) {
            int i = y * width + x, a = pixels[i];
            check(a <= 60);
            for (int b : {pixels[i - width], pixels[i - 1]})
                if (a && b && b != a)
                    g.near[a][b] = g.near[b][a] = true;
        }
    stbi_image_free(pixels);
    if (argc > 6) {
        ifstream file(argv[6], ios::binary);
        auto s = studio::compile({string(istreambuf_iterator<char>(file), {})});
        studio::launch(g, w, s);
        check(g.key == seed && hero == g.hero);
        g.beginOath(w, 0, {}, 0, 60);
        g.ocean.charter = true;
        cout << "Custom world " << s.project->id << endl;
    }
    int entries = 0, champions = 0;
    int months = 0, battles = 0, hunger = 0, poverty = 0, wars = 0;
    long long births = 0, deaths = 0, moves = 0, upward = 0;
    long long peak = 0, cities = 0, active = 0;
    auto begin = chrono::steady_clock::now();
    while (w.year < 847 + years || w.month < 5 || (w.month == 5 && w.day < 12)) {
        if (g.finished) {
            check(!w.states[g.player].capital || g.count(w, g.player) == 60);
            cout << "Campaign concluded after days=" << w.elapsed
                 << " capital=" << w.states[g.player].capital << endl;
            return argc > 5 && string(argv[5]) == "allow-end" ? 0 : 2;
        }
        int d = w.elapsed;
        g.day(w);
        check(d + 1 == w.elapsed);
        auto& fleetBattle = g.ocean.clash;
        if (fleetBattle.active()) {
            while (fleetBattle.active())
                fleetBattle.tick(g.designs);
            g.finishSea(w, fleetBattle);
        }
        if (g.b.land) {
            g.resolve(w);
            battles++;
        }
        g.report.clear();
        g.ops.notice = 0;
        if (g.event >= 0)
            check(g.choose(w, 1) || g.choose(w, 0));
        if (g.war && !g.offer && w.elapsed - g.begin > 32 && w.states[g.player].gold > 350)
            g.sign(w, {});
        if (g.war && g.offer) {
            check(g.sign(w, {}));
            wars++;
        }
        if (w.day != 1)
            continue;
        ++months;
        check(g.council.valid() && g.passage.valid());
        long long districts = 0, realms = 0;
        for (const auto& area : g.council.district)
            districts += accumulate(area.people.begin(), area.people.end(), 0LL);
        for (const auto& realm : g.council.realm) {
            check(realm.moved >= 0 && realm.births >= 0 && realm.deaths >= 0);
            realms += realm.population;
            births += realm.births;
            deaths += realm.deaths;
            moves += realm.moved;
            upward += realm.mobility;
        }
        check(realms == districts);
        if (months % 1200 == 0) {
            auto& sea = g.passage;
            cout << "passage years=" << months / 12 << " founded24=" << sea.foundations
                 << " wars24=" << sea.aiWars
                 << " cash24=" << accumulate(sea.funds.begin(), sea.funds.end(), 0)
                 << " ships24=" << accumulate(sea.squad.begin(), sea.squad.end(), 0) << endl;
            cout << "census years=" << months / 12 << " governed=" << realms << " births=" << births
                 << " deaths=" << deaths << " moves=" << moves << " upward=" << upward << endl;
            auto& c = g.council;
            auto& a = c.realm[g.player];
            cout << "diet years=" << months / 12 << " passed=" << c.approved
                 << " rejected=" << c.failed << " coups=" << c.coups
                 << " revolutions=" << c.revolutions << " civil=" << c.civil
                 << " coalitions=" << c.leagues << " treaties=" << c.deals
                 << " successions=" << c.dynasties << " school=" << a.school
                 << " jobless=" << a.unemployed << " stability=" << a.stability << endl;
        }
        // A separate economic stress test: the reigning house enters two tournaments a year.
        if (argc > 3 && (w.month == 3 || w.month == 9) && w.states[g.player].gold >= 70) {
            int index = w.states[g.player].capital - 1;
            if (g.adventure(w, quest::Visit, index)) {
                auto& h = g.road;
                h.body.x = 2.7;
                h.body.z = 3;
                check(g.adventure(w, quest::Enter, 3));
                int before = h.duels;
                if (g.adventure(w, quest::Contest)) {
                    entries++;
                    g.adventure(w, quest::Equip, 3);
                    quest::Input attack;
                    attack.attack = true;
                    for (int t = 0; t < 600 && h.trial; t++)
                        g.stride(w, attack, .05);
                    check(!h.trial && h.valid());
                    champions += h.duels - before;
                }
                while (h.mode == quest::TownWalk)
                    check(g.adventure(w, quest::Leave));
            }
        }
        check(g.road.valid());
        check(g.oathbook.valid());
        check(g.validAtlas());
        g.exploreAI(w, g.player);
        g.merchants(w, g.player);
        g.faithAI(w, g.player);
        check(g.validFaith());
        if ((w.month + g.player) % 3 == 0)
            g.oceanAI(w, g.player);
        for (auto& p : g.ocean.islands)
            check(p.owner >= -1 && p.owner <= 8 && p.population >= 0 && p.population <= 1200);
        for (auto& f : g.ocean.fleets)
            check(f.boats.size() <= 8);
        if (g.troops[g.player] < 140)
            g.recruit(w, g.player);
        for (int a = 0; a < 6; a++) {
            auto& f = w.states[a];
            check(f.gold >= 0 && f.gold < 100000000);
            if (!f.capital)
                continue;
            peak = max(peak, f.gold);
            poverty += f.gold == 0;
            active++;
            hunger += g.starved[a];
            auto& b = g.exchangeHouse.banks[a];
            check(b.debt <= 900 && b.debt >= 0 && b.lines.size() <= 4);
        }
        for (int i = 0; i < 60; i++) {
            cities++;
            for (int k = 0; k < trade::Count; k++)
                check(g.stock(i, k) >= 0 && g.stock(i, k) <= 100 && g.price(w, i, k) > 0);
        }
        // Optional long-run save probe. Reload in a different campaign object.
        if (argc > 5 && string(argv[5]) == "roundtrip" && months % 600 == 0) {
            saveGame("soak20.json", w, g, {});
            World restored(0);
            Campaign loaded(0);
            ViewState v;
            loadGame("soak20.json", restored, loaded, v);
            check(restored.elapsed == w.elapsed && restored.rng == w.rng &&
                  loaded.oathbook.earned == g.oathbook.earned);
            check(loaded.court.size() == g.court.size() &&
                  loaded.domain.battles == g.domain.battles &&
                  loaded.council.deals == g.council.deals && loaded.council.months == months);
            if (argc > 6) {
                check(g.workshop.source == loaded.workshop.source &&
                      g.workshop.node == loaded.workshop.node);
                g = std::move(loaded);
                w = std::move(restored);
            }
            cout << "roundtrip " << months / 12 << " court=" << g.court.size() << endl;
        }
        if (months % 120 == 0) {
            cout << months / 12 << "y";
            for (auto& f : w.states)
                cout << " " << f.gold;
            cout << " pop=";
            long long pop = 0;
            for (auto& p : w.lands)
                pop += p.pop;
            cout << pop << " hunger=" << hunger << " elapsed=" << w.elapsed << endl;
        }
    }
    int runs = 0, raids = 0, failures = 0, loans = 0, alive = 0;
    for (int a = 0; a < 6; a++) {
        auto& b = g.exchangeHouse.banks[a];
        runs += b.completed;
        raids += b.attacks;
        failures += b.failures;
        loans += b.loans;
        alive += w.states[a].capital > 0;
    }
    int faiths[5]{}, cultures[6]{}, foreign = 0, universities = 0, studies = 0;
    for (int i = 0; i < 60; i++) {
        auto& p = g.church.places[i];
        faiths[p.rite]++;
        cultures[p.culture]++;
        foreign += p.culture != w.lands[i].owner;
        universities += p.university;
    }
    for (auto& c : g.church.synods)
        for (int j = 0; j < 9; j++)
            studies += c.knows(j);
    auto& h = g.church;
    cout << "faiths=";
    for (auto n : faiths)
        cout << n << "/";
    cout << " cultures=";
    for (auto n : cultures)
        cout << n << "/";
    cout << " foreign=" << foreign << " universities=" << universities << " studies=" << studies
         << " conversions=" << h.changes << " integrations=" << h.unions << " splits=" << h.splits
         << " healed=" << h.reconciled << " journeys=" << h.pilgrimages
         << " holidays=" << h.festivals << " holy=" << h.wars << " ";
    cout << "entered=" << entries << " champions=" << champions << " ";
    if (argc > 3)
        check(entries > 0 && champions > 0);
    cout << "seed=" << seed << " hero=" << hero << " days=" << w.elapsed << " months=" << months
         << " survivors=" << alive << " peak=" << peak << " runs=" << runs << " raids=" << raids
         << " defaults=" << failures << " loans=" << loans << " wars=" << wars
         << " battles=" << battles << " hunger=" << 100. * hunger / cities
         << "% zero=" << 100. * poverty / active << "% voyages=" << g.ocean.voyages
         << " naval=" << g.ocean.battles << " founded=" << g.ocean.settlements
         << " seconds=" << chrono::duration<double>(chrono::steady_clock::now() - begin).count()
         << endl;
    check(months == years * 12 && runs > 100);
    long long total = 0, budget = 0;
    for (auto& p : w.lands)
        total += p.pop;
    for (auto& f : w.states)
        if (f.capital)
            budget += f.gold;
    cout << "frontier=" << g.domain.battles << endl;
    check(g.domain.valid());
    cout << "progress years=" << years << " population=" << total << " treasury=" << budget
         << " surveys=" << g.atlas.surveys << " colonies=" << g.atlas.colonies
         << " migrants=" << g.atlas.migrants << " wonders="
         << count_if(g.atlas.wonders.begin(), g.atlas.wonders.end(), [](int a) { return a > 0; })
         << " powers=";
    for (int a = 0; a < 6; a++)
        if (w.states[a].capital)
            cout << a << ":" << g.atlas.nation[a].era + 1 << "/" << g.atlas.nation[a].count()
                 << " ";
    cout << endl;
}
