#include "campaign.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <numeric>
#include <stdexcept>

namespace {
void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}

// Repeat each fleet exercise with different crew rolls, opponents and weather.
void drills() {
    using namespace blue;
    for (int count : {10, 25, 50, 100}) {
        int wins = 0, hits = 0, lostMasts = 0, sailDamage = 0, longest = 0;
        for (int seed = 0; seed < 48; ++seed) {
            World w(seed);
            Campaign game(seed);
            game.start(w, 0);
            auto& p = game.passage;
            p.kind = seed % 12;
            p.owned |= 1 << p.kind;
            p.hull = fleet()[p.kind].hp;
            p.guard = count / 2 - 1;
            p.clock = seed % 2 ? 80. : 0.;
            p.muster(count);
            require(int(p.battle.size()) == count, "size");
            require(p.act(game, w, Patrol, seed / 12 % 2), "signal");
            while (p.scene == Fight) {
                p.exchange(game, w);
                require(p.valid() && p.ticks <= 1501, "invalid simulation");
            }
            hits += p.hull != fleet()[p.kind].hp;
            lostMasts += p.mast == 0;
            sailDamage += p.sails < 100;
            wins += p.wins;
            longest = std::max(longest, p.ticks);
        }
        require(hits && sailDamage, "missing battle damage");
        std::cout << "size=" << count << " drills=48 wins=" << wins << " hullDamage=" << hits
                  << " brokenMasts=" << lostMasts << " sailDamage=" << sailDamage
                  << " maxTicks=" << longest << '\n';
    }
}

void customs() {
    using namespace blue;
    for (bool licensed : {false, true}) {
        World w(77);
        Campaign game(77);
        game.start(w, 0);
        auto& p = game.passage;
        auto& realm = game.council.realm[0];
        auto& gold = w.states[0].gold;
        gold = 1000;
        int available = p.land[107].wares;
        require(p.act(game, w, Buy), "trade");
        require(p.land[107].wares == available - 1, "debit");
        auto pricePaid = 1000 - gold;
        require(p.act(game, w, Sell, 0) && !p.act(game, w, Sell, 0), "double sale");
        require(pricePaid > 3 && gold < 1000, "local arbitrage");
        if (licensed)
            require(p.act(game, w, Licence), "patent");
        game.road.rep = realm.mandate = realm.crime = 50;
        require(p.act(game, w, Attack, 1), "raid");
        // Isolate rewards from weapon balance and hit order.
        p.battle.back().hp = 0;
        p.exchange(game, w);
        require(p.raids == 1 && p.scene == Helm, "raid result");
        require(game.road.rep == (licensed ? 53 : 41), "reputation");
        require(realm.crime == (licensed ? 50 : 56), "crime");
        require(realm.mandate == (licensed ? 50 : 46), "mandate");
        require(!p.act(game, w, Attack), "daily cooldown");
    }
}
} // namespace

int main() {
    customs();
    drills();
    std::cout << "Trade, piracy, patents and 192 exercises OK\n";
}
